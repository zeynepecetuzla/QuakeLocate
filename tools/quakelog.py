#!/usr/bin/env python3
"""
QuakeLocate kayit ve olcum araci
================================

Ne yapar:
  1) Bilgisayara USB ile bagli butun kartlarin (AP, Node 1, Node 2, Pager)
     seri ciktisini AYNI ANDA okur, her satira bilgisayarin saatini (ms) ekler
     ve hepsini tek bir log dosyasina yazar.
  2) (Istege bagli) AP'nin ciktisini MQTT ile dashboard'a gonderir.
  3) Ctrl+C ile durdurunca her deprem uyarisi icin sureleri hesaplar ve
     tabloya yapistirilacak bir CSV dosyasi uretir.

Kurulum (bir kez):
  pip install pyserial
  pip install paho-mqtt        (sadece dashboard'a gondereceksen)

Calistirma (Arduino IDE'deki Serial Monitor'lerin HEPSI KAPALI olmali):
  python quakelog.py AP=COM7 NODE1=COM5 PAGER=COM6
  python quakelog.py AP=COM7 NODE1=COM5 NODE2=COM8 PAGER=COM6 --mqtt 127.0.0.1

Sonradan bir log dosyasini yeniden analiz etmek icin:
  python quakelog.py --analiz loglar/oturum_20261223_101500.txt
"""

import argparse
import csv
import datetime as dt
import json
import os
import queue
import re
import sys
import threading

BAUD = 115200


# ----------------------------------------------------------------------
# Seri portlari okuma
# ----------------------------------------------------------------------
def okuyucu(ad, port, q, dur):
    import serial
    try:
        s = serial.Serial(port, BAUD, timeout=0.2)
    except Exception as e:
        q.put((dt.datetime.now(), "SISTEM", f"{ad} ({port}) acilamadi: {e}"))
        return
    q.put((dt.datetime.now(), "SISTEM", f"{ad} ({port}) baglandi"))
    tampon = b""
    while not dur.is_set():
        try:
            veri = s.read(256)
        except Exception as e:
            q.put((dt.datetime.now(), "SISTEM", f"{ad} ({port}) baglanti koptu: {e}"))
            return
        if not veri:
            continue
        tampon += veri
        while b"\n" in tampon:
            satir, tampon = tampon.split(b"\n", 1)
            metin = satir.decode("utf-8", errors="replace").strip()
            if metin:
                q.put((dt.datetime.now(), ad, metin))
    s.close()


# ----------------------------------------------------------------------
# AP satirlarini dashboard'a (MQTT) cevirme
# ----------------------------------------------------------------------
def mqtt_mesajlari(cihaz, metin):
    """Bir satirdan dashboard'a gidecek (topic, json) listesi uretir."""
    out = []
    if cihaz == "AP":
        m = re.search(r"EARTHQUAKE ALERT seq=(\d+) peak=([\d.]+)", metin)
        if m:
            out.append(("quakelocate/alert",
                        {"status": "detected", "seq": int(m.group(1)), "peak_g": float(m.group(2))}))
        m = re.search(r"<<< NODE(\d+) (?:also )?received the ALERT", metin)
        if m:
            out.append((f"quakelocate/node/{int(m.group(1)):02d}", {"status": "acknowledged"}))
        m = re.search(r"<<< (P\d+) STATUS: (\w+)\s+via (\w+)", metin)
        if m:
            num = int(m.group(1)[1:])
            out.append((f"quakelocate/pager/{num:02d}",
                        {"status": "acknowledged", "state": m.group(2), "via": m.group(3)}))
        m = re.search(r"NODE POSITION: (MOVE|BACK),NODE(\d+)", metin)
        if m:
            out.append((f"quakelocate/node/{int(m.group(2)):02d}",
                        {"status": "moved" if m.group(1) == "MOVE" else "in_place"}))
        m = re.match(r"dyn:([\d.]+)", metin)
        if m:
            out.append(("quakelocate/seismic", {"acceleration": float(m.group(1))}))
    elif cihaz.startswith("NODE"):
        # AP sadece ilk node'un cevabini yazdigi icin node'un kendi ciktisindan da bakiyoruz
        if re.search(r"Gelen mesaj: ALERT,AP,", metin):
            out.append((f"quakelocate/node/{int(cihaz[4:]):02d}", {"status": "acknowledged"}))
    return out


# ----------------------------------------------------------------------
# Log dosyasini analiz etme
# ----------------------------------------------------------------------
RAPOR = "AP'ye rapor saati"
SATIR = re.compile(r"^(\d\d:\d\d:\d\d\.\d{3}) \| (\S+)\s*\| (.*)$")


def oku_log(yol):
    olaylar = []
    with open(yol, encoding="utf-8") as f:
        for ln in f:
            m = SATIR.match(ln.rstrip("\n"))
            if m:
                t = dt.datetime.strptime(m.group(1), "%H:%M:%S.%f")
                olaylar.append((t, m.group(2), m.group(3)))
    return olaylar


def saat(t):
    return t.strftime("%H:%M:%S.") + f"{t.microsecond // 1000:03d}" if t else ""


def sn(a, b):
    return round((b - a).total_seconds(), 2) if a and b else ""


def analiz(yol):
    olaylar = oku_log(yol)
    uyarilar = []
    for i, (t, cihaz, metin) in enumerate(olaylar):
        if cihaz == "AP" and "EARTHQUAKE ALERT" in metin:
            uyarilar.append(i)

    satirlar = []
    for n, bas in enumerate(uyarilar):
        bit = uyarilar[n + 1] if n + 1 < len(uyarilar) else len(olaylar)
        t0 = olaylar[bas][0]
        r = {"Deneme": n + 1, "AP uyari saati": t0, "Node 1 aldi mi": "Hayir", "Node 2 aldi mi": "",
             "Pager titresim saati": None, "Buton saati": None, "AP'ye rapor saati": None,
             "Rapor yolu": "", "Dashboard saati": None, "AP gonderim sayisi": 0}
        for t, cihaz, metin in olaylar[bas:bit]:
            if cihaz == "AP" and re.search(r">>> ALERT,AP,", metin):
                r["AP gonderim sayisi"] += 1
            if re.search(r"NODE1 (?:also )?received the ALERT", metin) or \
               (cihaz == "NODE1" and "Gelen mesaj: ALERT,AP," in metin):
                r["Node 1 aldi mi"] = "Evet"
            if re.search(r"NODE2 (?:also )?received the ALERT", metin) or \
               (cihaz == "NODE2" and "Gelen mesaj: ALERT,AP," in metin):
                r["Node 2 aldi mi"] = "Evet"
            if cihaz == "PAGER" and "Deprem sinyali alindi" in metin and not r["Pager titresim saati"]:
                r["Pager titresim saati"] = t
            if cihaz == "PAGER" and "Deprem uyarisi onaylandi" in metin and not r["Buton saati"]:
                r["Buton saati"] = t
            m = re.search(r"<<< P\d+ STATUS: \w+\s+via (\w+)", metin)
            if cihaz == "AP" and m and not r["AP'ye rapor saati"]:
                r["AP'ye rapor saati"] = t
                r["Rapor yolu"] = "Dogrudan" if m.group(1) == "direct" else m.group(1)
            if cihaz == "MQTT" and "pager/" in metin and not r["Dashboard saati"]:
                r["Dashboard saati"] = t
        # Node 2 hic gorunmediyse ve logda NODE2 yoksa bos birak
        if r["Node 2 aldi mi"] == "" and any(c == "NODE2" for _, c, _ in olaylar):
            r["Node 2 aldi mi"] = "Hayir"
        satirlar.append(r)

    # ---- CSV: tablodaki 'Tam zincir' sekmesinin sutun sirasiyla ----
    csv_yol = os.path.splitext(yol)[0] + "_tam_zincir.csv"
    with open(csv_yol, "w", newline="", encoding="utf-8-sig") as f:
        w = csv.writer(f, delimiter=";")
        w.writerow(["Deneme", "Pager'in kati", "Sallama baslangici", "AP uyari saati",
                    "Pager titresim saati", "Buton saati", "AP'ye rapor saati", "Dashboard saati",
                    "Node 1 aldi mi", "Node 2 aldi mi"])
        for r in satirlar:
            w.writerow([r["Deneme"], "", "", saat(r["AP uyari saati"]), saat(r["Pager titresim saati"]),
                        saat(r["Buton saati"]), saat(r["AP'ye rapor saati"]), saat(r["Dashboard saati"]),
                        r["Node 1 aldi mi"], r["Node 2 aldi mi"]])

    # ---- Ekrana ozet ----
    print("\n================ OLCUM SONUCLARI ================")
    print(f"Log: {yol}")
    print(f"{'#':>2}  {'AP uyari':>12}  {'uyari sn':>8}  {'rapor sn':>8}  {'N1':>5} {'N2':>5}  {'yol':>9}  gonderim")
    for r in satirlar:
        print(f"{r['Deneme']:>2}  {saat(r['AP uyari saati']):>12}  "
              f"{str(sn(r['AP uyari saati'], r['Pager titresim saati'])):>8}  "
              f"{str(sn(r['Buton saati'], r[RAPOR])):>8}  "
              f"{r['Node 1 aldi mi']:>5} {r['Node 2 aldi mi'] or '-':>5}  {r['Rapor yolu'] or '-':>9}  "
              f"{r['AP gonderim sayisi']}")
    hareket = sum(1 for _, c, m in olaylar if c == "AP" and "NODE POSITION: MOVE" in m)
    print(f"\nToplam deprem uyarisi : {len(satirlar)}")
    print(f"Hareket (MOVE) satiri : {hareket}")
    print(f"CSV (tabloya yapistir): {csv_yol}")
    print("Not: 'Pager'in kati' sutununu sen doldur; sureleri tablo kendisi hesaplar.")
    return csv_yol


# ----------------------------------------------------------------------
# Ana program
# ----------------------------------------------------------------------
def main():
    p = argparse.ArgumentParser(description="QuakeLocate kayit ve olcum araci")
    p.add_argument("kartlar", nargs="*", help="AD=PORT, or. AP=COM7 NODE1=COM5 NODE2=COM8 PAGER=COM6")
    p.add_argument("--mqtt", help="MQTT sunucu adresi (or. 127.0.0.1). Verilmezse dashboard'a gonderilmez.")
    p.add_argument("--analiz", help="Var olan bir log dosyasini analiz et")
    a = p.parse_args()

    if a.analiz:
        analiz(a.analiz)
        return
    if not a.kartlar:
        p.print_help()
        return

    mqttc = None
    if a.mqtt:
        try:
            import paho.mqtt.client as mqtt
            try:
                mqttc = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
            except AttributeError:
                mqttc = mqtt.Client()
            mqttc.connect(a.mqtt, 1883, 60)
            mqttc.loop_start()
        except Exception as e:
            print(f"MQTT baglanamadi ({e}); dashboard'a gonderilmeden devam ediliyor.")
            mqttc = None

    os.makedirs("loglar", exist_ok=True)
    yol = os.path.join("loglar", dt.datetime.now().strftime("oturum_%Y%m%d_%H%M%S.txt"))
    q, dur = queue.Queue(), threading.Event()
    for k in a.kartlar:
        ad, port = k.split("=", 1)
        threading.Thread(target=okuyucu, args=(ad.upper(), port, q, dur), daemon=True).start()

    print(f"Kayit basladi -> {yol}   (durdurmak icin Ctrl+C)\n")
    with open(yol, "w", encoding="utf-8") as f:
        try:
            while True:
                try:
                    t, cihaz, metin = q.get(timeout=0.5)
                except queue.Empty:
                    continue
                satir = f"{saat(t)} | {cihaz:<6}| {metin}"
                print(satir)
                f.write(satir + "\n")
                f.flush()
                if mqttc:
                    for topic, govde in mqtt_mesajlari(cihaz, metin):
                        mqttc.publish(topic, json.dumps(govde))
                        if topic.startswith("quakelocate/seismic"):
                            continue  # her saniye geldigi icin loga yazmiyoruz
                        t2 = dt.datetime.now()
                        s2 = f"{saat(t2)} | MQTT  | {topic.replace('quakelocate/', '')} {json.dumps(govde)}"
                        print(s2)
                        f.write(s2 + "\n")
        except KeyboardInterrupt:
            dur.set()
            print("\nKayit durduruldu.")
    if mqttc:
        mqttc.loop_stop()
    analiz(yol)


if __name__ == "__main__":
    main()
