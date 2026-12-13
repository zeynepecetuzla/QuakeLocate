#include <SPI.h>
#include <LoRa.h>
#include <LiquidCrystal.h>

// ==================================================
// LCD1602 BAĞLANTILARI
// RS  -> GPIO13
// E   -> GPIO16
// D4  -> GPIO17
// D5  -> GPIO21
// D6  -> GPIO32
// D7  -> GPIO22
// ==================================================

LiquidCrystal lcd(13, 16, 17, 21, 32, 22);

// ==================================================
// TİTREŞİM MOTORU VE DEPREM LED'İ
// ==================================================

const int MOTOR_PIN = 25;
const int EARTHQUAKE_LED_PIN = 26;

// ==================================================
// BUTONLAR
//
// GPIO33: Önceki mesaj
// GPIO34: Sonraki mesaj
// GPIO35: Onayla
//
// GPIO34 ve GPIO35 için harici 10 kΩ pull-up gerekir.
// ==================================================

const int BUTTON_PREVIOUS = 33;
const int BUTTON_NEXT = 34;
const int BUTTON_CONFIRM = 35;

// ==================================================
// LoRa RA-02 BAĞLANTILARI
//
// SCK  -> GPIO18
// MISO -> GPIO19
// MOSI -> GPIO23
// NSS  -> GPIO5
// RST  -> GPIO14
// DIO0 -> GPIO27
// ==================================================

const int LORA_SCK = 18;
const int LORA_MISO = 19;
const int LORA_MOSI = 23;
const int LORA_SS = 5;
const int LORA_RST = 14;
const int LORA_DIO0 = 27;

// SX1278 Ra-02 için 433 MHz
const long LORA_FREQUENCY = 433E6;

// ==================================================
// MESAJ HAFIZASI
// ==================================================

const int MAX_MESSAGES = 10;

String messages[MAX_MESSAGES];

int messageCount = 0;
int currentMessage = 0;

// ==================================================
// BUTON DEBOUNCE
// ==================================================

unsigned long lastButtonTime = 0;
const unsigned long debounceTime = 250;

// ==================================================
// MOTOR ZAMANLAMASI
// ==================================================

bool motorActive = false;
unsigned long motorStartTime = 0;

// Motor, onay verilmezse 10 saniye sonra durur.
// LED ise onay butonuna kadar yanmaya devam eder.
const unsigned long maximumMotorTime = 10000;

// ==================================================
// LCD SATIRINA YAZI YAZDIRMA
// ==================================================

void printLCDLine(int row, String text) {
  lcd.setCursor(0, row);
  lcd.print("                ");

  lcd.setCursor(0, row);

  if (text.length() > 16) {
    text = text.substring(0, 16);
  }

  lcd.print(text);
}

// ==================================================
// MOTORU ÇALIŞTIR
// ==================================================

void startMotor() {
  digitalWrite(MOTOR_PIN, HIGH);

  motorActive = true;
  motorStartTime = millis();
}

// ==================================================
// MOTORU DURDUR
// ==================================================

void stopMotor() {
  digitalWrite(MOTOR_PIN, LOW);
  motorActive = false;
}

// ==================================================
// SEÇİLİ MESAJI LCD'DE GÖSTER
// ==================================================

void displayCurrentMessage() {
  lcd.clear();

  if (messageCount == 0) {
    printLCDLine(0, "Mesaj bekleniyor");
    printLCDLine(1, "AfetNet hazir");
    return;
  }

  String messageNumber =
    String(currentMessage + 1) + "/" + String(messageCount);

  String message = messages[currentMessage];

  if (message.length() <= 12) {
    printLCDLine(0, messageNumber + " " + message);
    printLCDLine(1, "Onay: Buton 3");
  } else {
    String firstPart = message.substring(0, 12);

    String secondPart = message.substring(
      12,
      min(28, (int)message.length())
    );

    printLCDLine(0, messageNumber + " " + firstPart);
    printLCDLine(1, secondPart);
  }
}

// ==================================================
// YENİ MESAJI HAFIZAYA EKLE
// ==================================================

void addMessage(String newMessage) {
  if (messageCount < MAX_MESSAGES) {
    messages[messageCount] = newMessage;

    messageCount++;
    currentMessage = messageCount - 1;
  } else {
    // Hafıza dolduğunda en eski mesaj silinir.
    for (int i = 0; i < MAX_MESSAGES - 1; i++) {
      messages[i] = messages[i + 1];
    }

    messages[MAX_MESSAGES - 1] = newMessage;
    currentMessage = MAX_MESSAGES - 1;
  }

  displayCurrentMessage();
}

// ==================================================
// LoRa'DAN GELEN MESAJI KONTROL ET
// ==================================================

void checkLoRaMessage() {
  int packetSize = LoRa.parsePacket();

  if (packetSize == 0) {
    return;
  }

  String receivedMessage = "";

  while (LoRa.available()) {
    receivedMessage += (char)LoRa.read();
  }

  receivedMessage.trim();

  if (receivedMessage.length() == 0) {
    return;
  }
  // AP <-> node arasındaki mesajlar pager'ı ilgilendirmiyor
  // (ALERT,AP,... ve RECV,NODE1,... hafızayı doldurmasın)
  if (receivedMessage.startsWith("ALERT,") || receivedMessage.startsWith("RECV,")) {
    return;
  }

  Serial.println("--------------------------");

  Serial.print("Gelen mesaj: ");
  Serial.println(receivedMessage);

  Serial.print("RSSI: ");
  Serial.println(LoRa.packetRssi());

  // Gelen bütün mesajları hafızaya ekle
  addMessage(receivedMessage);

  /*
    Göndericiden gelen mesajın içinde "DEPREM"
    kelimesi varsa LED yanar ve motor titreşir.

    Örnek gönderici mesajı:
    LoRa.print("DEPREM");
    veya
    LoRa.print("DEPREM OLDU");
  */

  if (receivedMessage.indexOf("DEPREM") >= 0) {
    digitalWrite(EARTHQUAKE_LED_PIN, HIGH);

    startMotor();

    Serial.println("Deprem sinyali alindi!");
  }
}

// ==================================================
// BUTONLARI KONTROL ET
// ==================================================

void checkButtons() {
  // Buton sıçramasını engeller
  if (millis() - lastButtonTime < debounceTime) {
    return;
  }

  // ------------------------------------------------
  // 1. BUTON: ÖNCEKİ MESAJ
  // ------------------------------------------------

  if (digitalRead(BUTTON_PREVIOUS) == LOW) {
    lastButtonTime = millis();

    if (messageCount > 0) {
      currentMessage--;

      if (currentMessage < 0) {
        currentMessage = messageCount - 1;
      }

      displayCurrentMessage();
    }
  }

  // ------------------------------------------------
  // 2. BUTON: SONRAKİ MESAJ
  // ------------------------------------------------

  if (digitalRead(BUTTON_NEXT) == LOW) {
    lastButtonTime = millis();

    if (messageCount > 0) {
      currentMessage++;

      if (currentMessage >= messageCount) {
        currentMessage = 0;
      }

      displayCurrentMessage();
    }
  }

  // ------------------------------------------------
  // 3. BUTON: UYARIYI ONAYLA
  // ------------------------------------------------

  if (digitalRead(BUTTON_CONFIRM) == LOW) {
    lastButtonTime = millis();

    // Titreşim motorunu durdur
    stopMotor();

    // Deprem LED'ini söndür
    digitalWrite(EARTHQUAKE_LED_PIN, LOW);

    lcd.clear();

    printLCDLine(0, "Uyari onaylandi");

    if (messageCount > 0) {
      printLCDLine(
        1,
        String(currentMessage + 1) + ". mesaj"
      );
    } else {
      printLCDLine(1, "Mesaj bulunamadi");
    }

    Serial.println("Deprem uyarisi onaylandi.");

    delay(1000);

    displayCurrentMessage();
  }
}

// ==================================================
// SETUP
// ==================================================

void setup() {
  Serial.begin(115200);

  // ------------------------------------------------
  // MOTOR
  // ------------------------------------------------

  pinMode(MOTOR_PIN, OUTPUT);
  digitalWrite(MOTOR_PIN, LOW);

  // ------------------------------------------------
  // DEPREM LED'İ
  // ------------------------------------------------

  pinMode(EARTHQUAKE_LED_PIN, OUTPUT);
  digitalWrite(EARTHQUAKE_LED_PIN, LOW);

  // ------------------------------------------------
  // BUTONLAR
  // ------------------------------------------------

  // GPIO33 dahili pull-up kullanabilir.
  pinMode(BUTTON_PREVIOUS, INPUT_PULLUP);

  /*
    GPIO34 ve GPIO35'in dahili pull-up direnci yoktur.

    GPIO34 ile 3.3 V arasına 10 kΩ direnç,
    GPIO35 ile 3.3 V arasına 10 kΩ direnç bağlanmalıdır.
  */

  pinMode(BUTTON_NEXT, INPUT);
  pinMode(BUTTON_CONFIRM, INPUT);

  // ------------------------------------------------
  // LCD
  // ------------------------------------------------

  lcd.begin(16, 2);
  lcd.clear();

  printLCDLine(0, "AfetNet Pager");
  printLCDLine(1, "Baslatiliyor");

  // ------------------------------------------------
  // LoRa SPI BAŞLATMA
  // ------------------------------------------------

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

    lcd.clear();

    printLCDLine(0, "LoRa hatasi");
    printLCDLine(1, "Kablo kontrol");

    // LoRa başlamazsa burada bekler.
    while (true) {
      digitalWrite(EARTHQUAKE_LED_PIN, HIGH);
      delay(300);

      digitalWrite(EARTHQUAKE_LED_PIN, LOW);
      delay(300);
    }
  }

  // ------------------------------------------------
  // LoRa AYARLARI
  // Göndericide de aynı değerler kullanılmalıdır.
  // ------------------------------------------------

  LoRa.setTxPower(8);
  LoRa.setSpreadingFactor(7);
  LoRa.setSignalBandwidth(125E3);
  LoRa.setCodingRate4(5);
  LoRa.enableCrc();

  Serial.println("AfetNet pager hazir.");

  delay(1500);

  displayCurrentMessage();
}

// ==================================================
// LOOP
// ==================================================

void loop() {
  // Yeni LoRa mesajı var mı kontrol et
  checkLoRaMessage();

  // Butonları kontrol et
  checkButtons();

  /*
    Kullanıcı onaylamazsa motor 10 saniye sonra durur.
    Deprem LED'i ise onay butonuna basılıncaya kadar
    yanmaya devam eder.
  */

  if (
    motorActive &&
    millis() - motorStartTime >= maximumMotorTime
  ) {
    stopMotor();
  }
}
// void setup() {
//   // put your setup code here, to run once:

// }

// void loop() {
//   // put your main code here, to run repeatedly:

// }
