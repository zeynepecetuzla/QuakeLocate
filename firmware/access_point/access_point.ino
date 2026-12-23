/*
 * ACCESS POINT -> NODE -> PAGER   (ESP32 + Ra-02 + MPU6050)
 *
 * Tasks:
 *   1) Detect shaking with the IMU
 *   2) Send ALERT; resend every 2 s until a node replies RECV
 *   3) Receive STATUS (relayed by the node) when the person presses the pager button, reply with ACK
 *
 * Protocol (plain text, comma-separated):
 *   AP    -> all   : ALERT,AP,<seq>,<peak_mg>
 *   node  -> AP    : RECV,<nodeId>,<seq>               (sent automatically on ALERT)
 *   node  -> pager : <nodeId> DEPREM #<seq>            (node forwards the alert, repeats up to 5 times)
 *   pager -> node  : STATUS,<pagerId>,<seq>,OK         (sent when the button is pressed)
 *   node  -> AP    : STATUS,<pagerId>,<seq>,OK,<nodeId> (node relays STATUS)
 *   AP    -> node  : ACK,<pagerId>,<seq>               (STATUS received)
 *   node  -> pager : ACK,<pagerId>,<seq>,<nodeId>      (node relays ACK)
 *
 *   (old protocol: AP -> pager directly)
 *   AP    -> pager : ALERT,AP,<seq>,<peak_mg>
 *   pager -> AP    : RECV,<pagerId>,<seq>
 *   pager -> AP    : STATUS,<pagerId>,<seq>,OK
 *   AP    -> pager : ACK,<pagerId>,<seq>
 *
 * Library: "LoRa" by Sandeep Mistry
 *
 * Wiring (board pins may be labelled P/IO/D + number, all the same):
 *   Ra-02 : 3.3V 3V3, GND GND, NSS 5, SCK 18, MOSI 23, MISO 19, RST 14, DIO0 4
 *   MPU6050 (GY-521): VCC 5V, GND GND, SDA 21, SCL 22, AD0 not connected
 */

#include <SPI.h>
#include <LoRa.h>
#include <Wire.h>

// ---------- Pins ----------
#define LORA_NSS   5
#define LORA_RST   14
#define LORA_DIO0  4
#define I2C_SDA    21
#define I2C_SCL    22
#define MPU_ADDR   0x68

// ---------- Detection settings ----------
const uint32_t SAMPLE_US    = 10000;        // 100 Hz
const float    G_ALPHA      = 0.995f;
const float    STA_ALPHA    = 1.0f / 50;    // ~0.5 s
const float    LTA_ALPHA    = 1.0f / 1000;  // ~10 s
const float    RATIO_TH     = 4.0f;
const float    STA_MIN_G    = 0.02f;
const float    LTA_MAX_G    = 0.05f;        // upper limit so continuous shaking is never learned as "background"
const uint16_t HOLD_SAMPLES = 100;          // ~1 s
const uint32_t COOLDOWN_MS  = 30000;
const uint16_t WARMUP       = 1000;         // 10 s learning period at start-up

// ---------- Pager settings ----------
const uint32_t RESEND_MS  = 2000;           // resend ALERT if no RECV arrives
const int      MAX_SENDS  = 10;             // try for at most ~20 s

// Test: assume the pager cannot reach the AP directly
// (STATUS is accepted only when relayed by a node)
const bool ONLY_VIA_NODE = true;

// ---------- State ----------
float gX, gY, gZ;
float sta = 0, lta = 0.001f, peakG = 0;
uint16_t over = 0, sampleCount = 0;
uint32_t lastSample = 0, lastAlert = 0;

unsigned long seqNo = 0;
int alertPeakMg = 0;
bool waitingRecv = false;      // has a node received the ALERT?
int sendCount = 0;
uint32_t lastSend = 0, alertStart = 0;

// ---------- MPU6050 ----------
void mpuWrite(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

bool mpuRead(float &ax, float &ay, float &az) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((uint8_t)MPU_ADDR, (uint8_t)6) != 6) return false;
  int16_t x = (Wire.read() << 8) | Wire.read();
  int16_t y = (Wire.read() << 8) | Wire.read();
  int16_t z = (Wire.read() << 8) | Wire.read();
  ax = x / 8192.0f;
  ay = y / 8192.0f;
  az = z / 8192.0f;
  return true;
}

// ---------- LoRa ----------
void sendText(const char *msg) {
  LoRa.beginPacket();
  LoRa.print(msg);
  LoRa.endPacket();
}

void sendAlertPacket() {
  char msg[40];
  snprintf(msg, sizeof(msg), "ALERT,AP,%lu,%d", seqNo, alertPeakMg);
  sendText(msg);
  sendCount++;
  lastSend = millis();
  Serial.printf(">>> %s  (send %d/%d)\n", msg, sendCount, MAX_SENDS);
}

void startAlert(float peak) {
  seqNo++;
  alertPeakMg = (int)(peak * 1000);
  sendCount = 0;
  waitingRecv = true;
  alertStart = millis();
  lastAlert = millis();
  Serial.printf("\n===== EARTHQUAKE ALERT seq=%lu peak=%.3f g =====\n", seqNo, peak);
  sendAlertPacket();
}

void handleResend() {
  if (!waitingRecv) return;
  if (millis() - lastSend < RESEND_MS) return;
  if (sendCount >= MAX_SENDS) {
    waitingRecv = false;
    // Serial.println("!!! No reply from pager (RECV not received)");
    Serial.println("!!! No reply from node (RECV not received)");
    return;
  }
  sendAlertPacket();
}

void handleLoRa() {
  int size = LoRa.parsePacket();
  if (size == 0) return;

  char buf[64];
  int n = 0;
  while (LoRa.available()) {
    char c = LoRa.read();
    if (n < 63) buf[n++] = c;
  }
  buf[n] = 0;
  int rssi = LoRa.packetRssi();
  float snr = LoRa.packetSnr();

  char id[8], state[8];
  char via[8] = "";              // node that relayed the STATUS (empty = direct)
  unsigned long seq;

  if (sscanf(buf, "RECV,%7[^,],%lu", id, &seq) == 2) {
    if (seq == seqNo && waitingRecv) {
      waitingRecv = false;
      Serial.printf("<<< %s received the ALERT  (%lu ms)  RSSI=%d dBm SNR=%.1f\n",
                    id, (unsigned long)(millis() - alertStart), rssi, snr);
    }
  // } else if (sscanf(buf, "STATUS,%7[^,],%lu,%7s", id, &seq, state) == 3) {
  } else if (sscanf(buf, "STATUS,%7[^,],%lu,%7[^,],%7s", id, &seq, state, via) >= 3) {
    if (ONLY_VIA_NODE && via[0] == 0) {
      Serial.printf("  (direct STATUS from %s ignored - test mode)\n", id);
      return;
    }
    char ack[24];
    snprintf(ack, sizeof(ack), "ACK,%s,%lu", id, seq);
    sendText(ack);                           // ACK every STATUS (the first ACK may have been lost)
    waitingRecv = false;                     // if STATUS arrived, the ALERT was delivered too
    // Serial.printf("<<< %s STATUS: %s  (%lu ms)  RSSI=%d dBm  -> ACK sent\n",
    //               id, state, (unsigned long)(millis() - alertStart), rssi);
    Serial.printf("<<< %s STATUS: %s  via %s  (%lu ms)  RSSI=%d dBm  -> ACK sent\n",
                  id, state, via[0] ? via : "direct",
                  (unsigned long)(millis() - alertStart), rssi);
   } else if (strncmp(buf, "ACK,", 4) == 0 || strstr(buf, "DEPREM") != NULL) {
    // node's relays to the pager (ACK / DEPREM) - not for the AP, ignore quietly
  } else if (strncmp(buf, "MOVE,", 5) == 0 || strncmp(buf, "BACK,", 5) == 0) {
    Serial.printf("<<< NODE POSITION: %s  RSSI=%d dBm\n", buf, rssi);
  } else if (strncmp(buf, "PING,", 5) == 0) {
    Serial.printf("  PING %s RSSI=%d SNR=%.1f\n", buf + 5, rssi, snr);
  } else {
    Serial.printf("  Unknown packet: \"%s\" RSSI=%d\n", buf, rssi);
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);

  // IMU
  Wire.begin(I2C_SDA, I2C_SCL, 400000);
  mpuWrite(0x6B, 0x00);   // wake up
  mpuWrite(0x1C, 0x08);   // accelerometer range +/-4 g
  mpuWrite(0x1A, 0x03);   // digital low-pass filter
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x75);
  Wire.endTransmission(false);
  Wire.requestFrom((uint8_t)MPU_ADDR, (uint8_t)1);
  Serial.printf("IMU WHO_AM_I = 0x%02X (0x68 = MPU-6050, 0x70 = MPU-6500 compatible)\n", Wire.read());

  float sx = 0, sy = 0, sz = 0, ax, ay, az;
  for (int i = 0; i < 200; i++) {
    if (mpuRead(ax, ay, az)) { sx += ax; sy += ay; sz += az; }
    delay(5);
  }
  gX = sx / 200; gY = sy / 200; gZ = sz / 200;

  // LoRa (same frequency / SF / sync word as the pager)
  LoRa.setPins(LORA_NSS, LORA_RST, LORA_DIO0);
  if (!LoRa.begin(433E6)) {
    Serial.println("LoRa init failed!");
    while (true) delay(1000);
  }
  // same radio settings as the pager
  LoRa.setSpreadingFactor(7);
  LoRa.setSignalBandwidth(125E3);
  LoRa.setCodingRate4(5);
  LoRa.enableCrc();

  Serial.println("Access Point is ready. 10 s learning, keep the device still...");
  lastSample = micros();
}

void loop() {
  handleLoRa();
  handleResend();

  if (micros() - lastSample < SAMPLE_US) return;
  lastSample += SAMPLE_US;

  float ax, ay, az;
  if (!mpuRead(ax, ay, az)) return;

  // remove gravity, compute dynamic acceleration magnitude
  gX = G_ALPHA * gX + (1 - G_ALPHA) * ax;
  gY = G_ALPHA * gY + (1 - G_ALPHA) * ay;
  gZ = G_ALPHA * gZ + (1 - G_ALPHA) * az;
  float dx = ax - gX, dy = ay - gY, dz = az - gZ;
  float dyn = sqrtf(dx * dx + dy * dy + dz * dz);

  // STA/LTA trigger
  sta += STA_ALPHA * (dyn - sta);
  bool armed = sampleCount >= WARMUP;
  if (!armed) sampleCount++;
  float ratio = sta / lta;
  bool trig = armed && ratio > RATIO_TH && sta > STA_MIN_G;

  if (trig) {
    over++;
    if (dyn > peakG) peakG = dyn;
  } else {
    if (over > 0) over--;
    lta += LTA_ALPHA * (dyn - lta);          // LTA is frozen while triggered
    if (lta < 0.001f) lta = 0.001f;
    if (lta > LTA_MAX_G) lta = LTA_MAX_G;
    if (over == 0) peakG = 0;
  }

    // bekleme suresinde sarsinti sayaci birikmesin
  if (lastAlert != 0 && millis() - lastAlert <= COOLDOWN_MS) over = 0;
  
  // first alert is allowed immediately; later alerts need a 30 s cooldown
  if (over >= HOLD_SAMPLES && (lastAlert == 0 || millis() - lastAlert > COOLDOWN_MS)) {
    startAlert(peakG);
    over = 0;
  }

  static uint8_t p = 0;
  if (!waitingRecv && ++p >= 100) {          // 1 Hz status line
    p = 0;
    Serial.printf("dyn:%.4f sta:%.4f ratio:%.2f\n", dyn, sta, ratio);
  }
}
