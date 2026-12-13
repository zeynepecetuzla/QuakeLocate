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

  String firstMessage =
    NODE_ID + " DEPREM #" + String(messageNumber);

  sendLoRaMessage(firstMessage);

  messageNumber++;
  lastSendTime = millis();
}

void loop() {
  if (millis() - lastSendTime >= SEND_INTERVAL) {
    lastSendTime = millis();

    String message =
      NODE_ID + " DEPREM #" + String(messageNumber);

    sendLoRaMessage(message);

    messageNumber++;
  }
}
