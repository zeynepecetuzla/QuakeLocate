#include <SPI.h>
#include <LoRa.h>

// Node information
const String NODE_ID = "NODE1";

// LoRa RA-02 pins
const int LORA_SCK  = 18;
const int LORA_MISO = 19;
const int LORA_MOSI = 23;
const int LORA_SS   = 5;
const int LORA_RST  = 14;
const int LORA_DIO0 = 27;

const long LORA_FREQUENCY = 433E6;

// Automatic transmission interval: 10 seconds
const unsigned long SEND_INTERVAL = 10000;

unsigned long lastSendTime = 0;
unsigned long messageNumber = 1;
// Last alert number handled (a repeated ALERT is forwarded to the pager only once)
unsigned long lastAlertSeq = 0;
// Pager'a uyariyi tekrar gonderme
unsigned long forwardSeq = 0;        // pager'a iletilen son uyari
bool pagerConfirmed = true;          // pager STATUS gonderdi mi?
int forwardCount = 0;
unsigned long lastForward = 0;
const unsigned long FORWARD_INTERVAL = 3000;
const int MAX_FORWARDS = 5;

void sendLoRaMessage(String message) {
  LoRa.beginPacket();
  LoRa.print(message);

  int result = LoRa.endPacket();

  if (result == 1) {
    Serial.print("Mesaj gonderildi: ");
    Serial.println(message);
  } else {
    Serial.println("Mesaj gonderilemedi!");
  }
}

int countCommas(const String &s) {
  int c = 0;
  for (unsigned int i = 0; i < s.length(); i++) if (s[i] == ',') c++;
  return c;
}

void handleForward() {
  if (pagerConfirmed || forwardSeq == 0) return;
  if (millis() - lastForward < FORWARD_INTERVAL) return;
  if (forwardCount >= MAX_FORWARDS) {
    pagerConfirmed = true;
    Serial.println("Pager cevap vermedi!");
    return;
  }
  forwardCount++;
  lastForward = millis();
  sendLoRaMessage(NODE_ID + " DEPREM #" + String(forwardSeq));
}


void initializeLoRa() {
  Serial.println("LoRa baslatiliyor...");

  SPI.begin(
    LORA_SCK,
    LORA_MISO,
    LORA_MOSI,
    LORA_SS
  );

  LoRa.setPins(
    LORA_SS,
    LORA_RST,
    LORA_DIO0
  );

  if (!LoRa.begin(LORA_FREQUENCY)) {
    Serial.println("LoRa baslatilamadi!");
    Serial.println("VCC, GND ve kablolari kontrol edin.");

    while (true) {
      delay(1000);
    }
  }

  // Radio settings matching the pager
  LoRa.setTxPower(8);
  LoRa.setSpreadingFactor(7);
  LoRa.setSignalBandwidth(125E3);
  LoRa.setCodingRate4(5);
  LoRa.enableCrc();

  Serial.println("LoRa hazir.");
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println("========================");
  Serial.println("QuakeLocate NODE1");
  Serial.println("========================");

  initializeLoRa();

  Serial.println("Node hazir.");

 // String firstMessage =
 // NODE_ID + " DEPREM #" + String(messageNumber);

 // sendLoRaMessage(firstMessage);

 // messageNumber++;
// lastSendTime = millis();
 }

/* Old test loop: sent DEPREM automatically every 10 seconds
void loop() {
  if (millis() - lastSendTime >= SEND_INTERVAL) {
    lastSendTime = millis();

    String message =
      NODE_ID + " DEPREM #" + String(messageNumber);

    sendLoRaMessage(message);

    messageNumber++;
  }
}
  */

void loop() {
  handleForward();
  int packetSize = LoRa.parsePacket();
  if (packetSize == 0) return;

  String msg = "";
  while (LoRa.available()) msg += (char)LoRa.read();
  msg.trim();

  Serial.print("Gelen mesaj: ");
  Serial.println(msg);

  // Alert from the access point: ALERT,AP,<seq>,<peak>
  if (msg.startsWith("ALERT,AP,")) {
    unsigned long seq = msg.substring(9, msg.indexOf(',', 9)).toInt();

    // Tell the AP "received" (the AP keeps resending until it gets this)
    sendLoRaMessage("RECV," + NODE_ID + "," + String(seq));

    // Forward to the pager (each alert only once)
      if (seq != lastAlertSeq) {
      lastAlertSeq = seq;
      // sendLoRaMessage(NODE_ID + " DEPREM #" + String(seq));
      forwardSeq = seq;
      pagerConfirmed = false;
      forwardCount = 0;
      lastForward = 0;   // ilk gonderim hemen
    }
      // Pager -> AP : STATUS,P1,<seq>,OK  (3 virgul = pager'dan direkt gelen)
  else if (msg.startsWith("STATUS,") && countCommas(msg) == 3) {
    pagerConfirmed = true;
    sendLoRaMessage(msg + "," + NODE_ID);
  }
  // AP -> Pager : ACK,P1,<seq>  (2 virgul = AP'den direkt gelen)
  else if (msg.startsWith("ACK,") && countCommas(msg) == 2) {
    sendLoRaMessage(msg + "," + NODE_ID);
  }
  }
}

