
import serial
import paho.mqtt.client as mqtt
import json
import re
from datetime import datetime

SERIAL_PORT = "COM5"
BAUD_RATE = 115200

MQTT_HOST = "127.0.0.1"
MQTT_PORT = 1883

client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
client.connect(MQTT_HOST, MQTT_PORT, 60)
client.loop_start()

def publish(topic, data):
    data["source"] = "hardware"
    data["timestamp"] = datetime.now().astimezone().isoformat()

    client.publish(
        "quakelocate/" + topic,
        json.dumps(data),
        qos=1
    )

    print("MQTT:", topic, data)

print("MQTT connection started.")

try:
    with serial.Serial(
        SERIAL_PORT,
        BAUD_RATE,
        timeout=1
    ) as esp32:

        print("Access Point connected:", SERIAL_PORT)

        ap_seen = False
        sequence = None

        while True:
            line = esp32.readline().decode(
                "utf-8", errors="replace"
            ).strip()

            if not line:
                continue

            print("ESP32:", line)

            telemetry = re.search(
                r"dyn:([\d.]+)\s+sta:([\d.]+)\s+ratio:([\d.]+)",
                line
            )

            if telemetry:
                dyn, sta, ratio = map(float, telemetry.groups())

                if not ap_seen:
                    publish("node/03", {"status": "online"})
                    ap_seen = True

                publish("seismic", {
                    "acceleration": dyn,
                    "sta": sta,
                    "ratio": ratio
                })

            alarm = re.search(
                r"EARTHQUAKE ALERT seq=(\d+) peak=([\d.]+)",
                line
            )

            if alarm:
                sequence = int(alarm.group(1))
                peak = float(alarm.group(2))

                publish("alert", {
                    "status": "detected",
                    "sequence": sequence,
                    "peak": peak
                })

                publish("node/03", {"status": "alert"})

            if "No reply from node" in line:
                publish("communication", {
                    "status": "no_response",
                    "sequence": sequence,
                    "message": "No node acknowledgment received"
                })

except KeyboardInterrupt:
    print("Bridge stopped.")

except serial.SerialException as error:
    print("Serial error:", error)

finally:
    client.disconnect()
    client.loop_stop()
