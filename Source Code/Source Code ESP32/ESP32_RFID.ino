#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <SPI.h>
#include <MFRC522.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <ESP32Servo.h>
#include <ArduinoJson.h>

// Wi-Fi & MQTT credentials
const char* ssid = "BaoLong";
const char* password = "110904Book";
const char* mqtt_server = "aeec373576624ac8acb0dd3fdd429fee.s1.eu.hivemq.cloud";
const int mqtt_port = 8883;
const char* mqtt_username = "nblong22";
const char* mqtt_password = "110904Book";
const char* rfidSwipeTopic = "/MQTT/RFID_Swipe";
const char* slotTopic = "/MQTT/Slot";
const char* fireTopic = "/MQTT/FireAlert";
const char* servoTopic = "/MQTT/Servo";
const char* faceTopic = "/MQTT/FaceDetection";
const char* plateMatchAllowTopic = "/MQTT/PlateMatchAllow";
const char* plateEntryAllowTopic = "/MQTT/PlateEntryAllow";

// State variables
String pendingEntryUID = "";
String pendingExitUID = "";
String lastExitUID = "";

// Hardware pins
#define SS_PIN 5
#define RST_PIN 2
#define SERVO_PIN 25
#define SERVO_PIN2 32
#define IR_ENTRY_PIN 27
#define IR_ENTRY_PIN2 13
#define IR_SLOT_1_PIN 4
#define IR_SLOT_2_PIN 17
#define GREEN_LED_1_PIN 14
#define RED_LED_1_PIN 16
#define GREEN_LED_2_PIN 15
#define RED_LED_2_PIN 12
#define FIRE_SENSOR_PIN 33
#define BUZZER_PIN 26

Servo gateServo;
Servo gateServo2;
MFRC522 rfid(SS_PIN, RST_PIN);
LiquidCrystal_I2C lcd(0x27, 16, 2);

const int totalSlots = 2;
int availableSlots = 2;
const int parkingSlots = 2;
bool slotStatus[parkingSlots] = {false, false};
byte registeredCards[10][4];
bool entryStatus[10];
int registeredCount = 0;
bool faceDetected = false;
unsigned long lastFaceUpdate = 0;

WiFiClientSecure espClient;
PubSubClient client(espClient);

void setup_wifi() {
  Serial.println("Connecting to WiFi: " + String(ssid));
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected, IP: " + WiFi.localIP().toString());
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    String clientID = "ESP32RFIDClient-" + String(random(0xffff), HEX);
    if (client.connect(clientID.c_str(), mqtt_username, mqtt_password)) {
      Serial.println("connected");
      client.subscribe(servoTopic);
      client.subscribe(faceTopic);
      client.subscribe(plateMatchAllowTopic);
      client.subscribe(plateEntryAllowTopic); 
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" try again in 5 seconds");
      delay(5000);
    }
  }
}

void openExitGate() {
  gateServo2.write(90);
  unsigned long startTime = millis();
  while (millis() - startTime < 5000) {
    if (digitalRead(IR_ENTRY_PIN2) == LOW) {
      while (digitalRead(IR_ENTRY_PIN2) == LOW) delay(10);
      delay(2000);
      break;
    }
    delay(10);
  }
  gateServo2.write(0);
}

void openGate() {
  gateServo.write(90);
  unsigned long startTime = millis();
  while (millis() - startTime < 5000) {
    if (digitalRead(IR_ENTRY_PIN) == LOW) {
      while (digitalRead(IR_ENTRY_PIN) == LOW) delay(10);
      delay(2000);
      break;
    }
    delay(10);
  }
  gateServo.write(0);
}

void callback(char* topic, byte* payload, unsigned int length) {
  String message;
  message.reserve(length + 1);
  for (unsigned int i = 0; i < length; i++) {
    message += (char)payload[i];
  }
  Serial.print("[MQTT] Topic: ");
  Serial.print(topic);
  Serial.print(" | Payload: ");
  Serial.println(message);

  if (strcmp(topic, faceTopic) == 0) {
    if (message == "face_detected") {
      faceDetected = true;
      lastFaceUpdate = millis();
      Serial.println("[MQTT] Face detected: TRUE");
    } else {
      faceDetected = false;
      lastFaceUpdate = millis();
      Serial.println("[MQTT] Face detected: FALSE");
    }
  } else if (strcmp(topic, plateMatchAllowTopic) == 0) {
    Serial.println("[MQTT] ĐÃ NHẬN ĐƯỢC PLATEMATCHALLOW!");
    String uidToOpen = pendingExitUID.length() > 0 ? pendingExitUID : lastExitUID;
    if (uidToOpen.length() > 0 && message == uidToOpen) {
      Serial.println("[MQTT] UID khớp, mở cửa ra!");
      openExitGate();
      for (int i = 0; i < registeredCount; i++) {
        String uidCheck = getHexString(registeredCards[i], 4);
        if (uidCheck == uidToOpen) {
          entryStatus[i] = false;
          break;
        }
      }
      pendingExitUID = "";
      lastExitUID = "";
      lcd.setCursor(0, 1);
      lcd.print("EXIT ALLOWED!");
      delay(2000);
      lcd.clear();
      updateParkingStatus();
    } else {
      Serial.println("[MQTT] UID không khớp hoặc không có pendingExitUID!");
      lcd.setCursor(0, 1);
      lcd.print("PLATE UNMATCH!");
      delay(2000);
      lcd.clear();
      updateParkingStatus();
    }
  } else if (strcmp(topic, plateEntryAllowTopic) == 0) {
    if (pendingEntryUID.length() > 0 && message == pendingEntryUID) {
      Serial.println("[MQTT] ĐÃ NHẬN ĐƯỢC PLATEENTRYALLOW, mở cổng vào!");
      openGate();
      for (int i = 0; i < registeredCount; i++) {
        String uidCheck = getHexString(registeredCards[i], 4);
        if (uidCheck == pendingEntryUID) {
          entryStatus[i] = true;
          break;
        }
      }
      pendingEntryUID = "";
      lcd.setCursor(0, 1);
      lcd.print("ENTRY ALLOWED!");
      delay(2000);
      lcd.clear();
      updateParkingStatus();
    } else {
      Serial.println("[MQTT] UID không khớp hoặc không có pendingEntryUID!");
      lcd.setCursor(0, 1);
      lcd.print("PLATE UNMATCH!");
      delay(2000);
      lcd.clear();
      updateParkingStatus();
    }
  } else if (strcmp(topic, servoTopic) == 0) {
    if (!faceDetected && digitalRead(FIRE_SENSOR_PIN) != LOW) {
      Serial.println("[MQTT] Servo command ignored: Face detection required!");
      lcd.setCursor(0, 1);
      lcd.print("UNDETECTED FACE!");
      delay(2000);
      lcd.clear();
      updateParkingStatus();
      return;
    }
    if (message == "open_servo1") openGateFire1();
    else if (message == "close_servo1") closeGateFire1();
    else if (message == "open_servo2") openGateFire2();
    else if (message == "close_servo2") closeGateFire2();
  }
}

void setup() {
  Serial.begin(9600);
  while (!Serial) delay(1);
  setup_wifi();
  espClient.setInsecure();
  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback);
  SPI.begin();
  rfid.PCD_Init();
  lcd.init();
  lcd.backlight();
  pinMode(IR_ENTRY_PIN, INPUT);
  pinMode(IR_ENTRY_PIN2, INPUT);
  pinMode(IR_SLOT_1_PIN, INPUT);
  pinMode(IR_SLOT_2_PIN, INPUT);
  pinMode(GREEN_LED_1_PIN, OUTPUT);
  pinMode(RED_LED_1_PIN, OUTPUT);
  pinMode(GREEN_LED_2_PIN, OUTPUT);
  pinMode(RED_LED_2_PIN, OUTPUT);
  pinMode(FIRE_SENSOR_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  gateServo.attach(SERVO_PIN);
  gateServo.write(0);
  gateServo2.attach(SERVO_PIN2);
  gateServo2.write(0);
  lcd.print("WELCOME TO S-PARKING!");
  delay(2000);
  lcd.clear();
  updateParkingStatus();
}

String getHexString(byte* buffer, byte bufferSize) {
  String hexString;
  hexString.reserve(bufferSize * 2);
  for (byte i = 0; i < bufferSize; i++) {
    if (buffer[i] < 0x10) hexString += "0";
    hexString += String(buffer[i], HEX);
  }
  return hexString;
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi disconnected, reconnecting...");
    setup_wifi();
  }
  if (!client.connected()) {
    reconnect();
  }
  client.loop();
  if (digitalRead(FIRE_SENSOR_PIN) == LOW) {
    handleFireAlarm();
    return;
  }
  if (!faceDetected) {
    if (rfid.PICC_IsNewCardPresent() && rfid.PICC_ReadCardSerial()) {
      lcd.setCursor(0, 1);
      lcd.print("UNDETECTED FACE!");
      Serial.println("[RFID] Face detection required! Scan ignored.");
      delay(2000);
      lcd.clear();
      updateParkingStatus();
      rfid.PICC_HaltA();
    }
    return;
  }
  // Cho phép quét lại cho cả entry và exit nếu chưa nhận được tín hiệu từ ESP32-CAM
  if (rfid.PICC_IsNewCardPresent() && rfid.PICC_ReadCardSerial()) {
    byte scannedUID[4];
    for (byte i = 0; i < 4; i++) {
      scannedUID[i] = rfid.uid.uidByte[i];
    }
    String uidStr = getHexString(scannedUID, 4);
    Serial.println("RFID UID: " + uidStr);
    int cardIndex = findRegisteredCard(scannedUID);
    if (cardIndex == -1) {
      if (registeredCount < 10 && availableSlots > 0) {
        registerNewCard(scannedUID);
        lcd.setCursor(0, 1);
        lcd.print("Card Registered!");
        Serial.println("[RFID] Card Registered!");
      } else {
        lcd.setCursor(0, 1);
        lcd.print(availableSlots == 0 ? "SORRY FULL SLOTS!" : "Register Full");
        Serial.println("[RFID] Register Full or No Slot!");
      }
    } else {
      bool isExit = entryStatus[cardIndex];
      if (isExit) {
        if (digitalRead(IR_SLOT_1_PIN) == LOW || digitalRead(IR_SLOT_2_PIN) == LOW) {
          lcd.setCursor(0, 1);
          lcd.print("VEHICLE STILL PARKED!");
          Serial.println("[RFID] Exit denied: Vehicle still parked!");
          delay(2000);
          lcd.clear();
          updateParkingStatus();
          rfid.PICC_HaltA();
          return;
        }
      }
      String action = isExit ? "exit" : "entry";
      lcd.setCursor(0, 1);
      lcd.print(isExit ? "Goodbye!" : "Welcome!");
      DynamicJsonDocument doc(128);
      doc["uid"] = uidStr;
      doc["action"] = action;
      String payload;
      serializeJson(doc, payload);
      client.publish(rfidSwipeTopic, payload.c_str());
      Serial.println("Published: " + payload);
      if (!isExit) {
        pendingEntryUID = uidStr;
        lcd.setCursor(0, 1);
        lcd.print("WAIT PLATE ENTRY");
        Serial.println("Waiting for plate entry confirmation for UID: " + uidStr);
      } else {
        pendingExitUID = uidStr;
        lastExitUID = uidStr;
        lcd.setCursor(0, 1);
        lcd.print("WAIT PLATE MATCH");
        Serial.println("Waiting for plate match confirmation for UID: " + uidStr);
      }
    }
    delay(2000);
    lcd.clear();
    updateParkingStatus();
    rfid.PICC_HaltA();
  }
  updateParkingStatus();
  delay(100);
}

void updateParkingStatus() {
  int slot1State = digitalRead(IR_SLOT_1_PIN);
  int slot2State = digitalRead(IR_SLOT_2_PIN);

  availableSlots = totalSlots;
  if (slot1State == LOW) {
    if (!slotStatus[0]) {
      slotStatus[0] = true;
      client.publish(slotTopic, "slot1_in");
    }
    availableSlots--;
    digitalWrite(GREEN_LED_1_PIN, LOW);
    digitalWrite(RED_LED_1_PIN, HIGH);
  } else {
    if (slotStatus[0]) {
      slotStatus[0] = false;
      client.publish(slotTopic, "slot1_out");
    }
    digitalWrite(GREEN_LED_1_PIN, HIGH);
    digitalWrite(RED_LED_1_PIN, LOW);
  }

  if (slot2State == LOW) {
    if (!slotStatus[1]) {
      slotStatus[1] = true;
      client.publish(slotTopic, "slot2_in");
    }
    availableSlots--;
    digitalWrite(GREEN_LED_2_PIN, LOW);
    digitalWrite(RED_LED_2_PIN, HIGH);
  } else {
    if (slotStatus[1]) {
      slotStatus[1] = false;
      client.publish(slotTopic, "slot2_out");
    }
    digitalWrite(GREEN_LED_2_PIN, HIGH);
    digitalWrite(RED_LED_2_PIN, LOW);
  }

  lcd.setCursor(0, 0);
  lcd.print("WELCOME TO S-PARKING!");
  lcd.setCursor(0, 1);
  lcd.print("SPARE LOTS: ");
  lcd.print(availableSlots);
}

void registerNewCard(byte uid[4]) {
  for (int i = 0; i < 4; i++) {
    registeredCards[registeredCount][i] = uid[i];
  }
  entryStatus[registeredCount] = false;
  registeredCount++;
}

int findRegisteredCard(byte uid[4]) {
  for (int i = 0; i < registeredCount; i++) {
    bool match = true;
    for (int j = 0; j < 4; j++) {
      if (registeredCards[i][j] != uid[j]) {
        match = false;
        break;
      }
    }
    if (match) return i;
  }
  return -1;
}

void closeGate() {
  gateServo2.write(90);
  unsigned long startTime = millis();
  while (millis() - startTime < 5000) {
    if (digitalRead(IR_ENTRY_PIN2) == LOW) {
      while (digitalRead(IR_ENTRY_PIN2) == LOW) delay(10);
      delay(2000);
      break;
    }
    delay(10);
  }
  gateServo2.write(0);
}

void openGateFire1() {
  gateServo.write(90);
}

void openGateFire2() {
  gateServo2.write(90);
}

void closeGateFire1() {
  gateServo.write(0);
}

void closeGateFire2() {
  gateServo2.write(0);
}

void handleFireAlarm() {
  lcd.clear();
  lcd.print("WARNING: FIRE!");
  openGateFire1();
  openGateFire2();
  client.publish(fireTopic, "FIRE!");
  unsigned long startTime = millis();
  while (millis() - startTime < 7000) {
    for (int freq = 1000; freq <= 2000; freq += 50) {
      tone(BUZZER_PIN, freq);
      delay(10);
    }
    for (int freq = 2000; freq >= 1000; freq -= 50) {
      tone(BUZZER_PIN, freq);
      delay(10);
    }
  }
  noTone(BUZZER_PIN);
  delay(5000);
  closeGateFire1();
  closeGateFire2();
  lcd.clear();
  updateParkingStatus();
}