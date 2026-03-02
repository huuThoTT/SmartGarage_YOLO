#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <HTTPClient.h>
#include <esp32cam.h>
#include <ArduinoJson.h>
#include "time.h"

// Wi-Fi credentials
const char* WIFI_SSID = "BaoLong";
const char* WIFI_PASS = "110904Book";

// MQTT credentials
const char* mqtt_server = "aeec373576624ac8acb0dd3fdd429fee.s1.eu.hivemq.cloud";
const int mqtt_port = 8883;
const char* mqtt_username = "nblong22";
const char* mqtt_password = "110904Book";
const char* rfidSwipeTopic = "/MQTT/RFID_Swipe";
const char* plateMatchAllowTopic = "/MQTT/PlateMatchAllow";
const char* plateEntryAllowTopic = "/MQTT/PlateEntryAllow";

// Gemini AI API Key
const char* GEMINI_API_KEY = "AIzaSyA12EQm0IlJQZ7ecycl64G34pAOwUCyDwY";

// Firebase URL
const char* FIREBASE_URL = "https://esp32project-edb14-default-rtdb.firebaseio.com";

// NTP Server for Date and Time
const char* ntpServer = "pool.ntp.org";
const long gmtOffset_sec = 0;
const int daylightOffset_sec = 0;

struct PlateInfo {
  String uid;
  String entryPlate;
  String exitPlate;
  String entryTime;
  String exitTime;
};
PlateInfo plateInfos[10];
int plateInfoCount = 0;

WiFiClientSecure espClient;
PubSubClient client(espClient);

static auto midRes = esp32cam::Resolution::find(640, 480);
static auto hiRes = esp32cam::Resolution::find(800, 600);

const char base64_table[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
String base64_encode(const uint8_t* data, size_t length) {
    String encoded = "";
    int i = 0;
    uint8_t array_3[3], array_4[4];
    while (length--) {
        array_3[i++] = *(data++);
        if (i == 3) {
            array_4[0] = (array_3[0] & 0xfc) >> 2;
            array_4[1] = ((array_3[0] & 0x03) << 4) + ((array_3[1] & 0xf0) >> 4);
            array_4[2] = ((array_3[1] & 0x0f) << 2) + ((array_3[2] & 0xc0) >> 6);
            array_4[3] = array_3[2] & 0x3f;
            for (i = 0; i < 4; i++) encoded += base64_table[array_4[i]];
            i = 0;
        }
    }
    if (i) {
        for (int j = i; j < 3; j++) array_3[j] = 0;
        array_4[0] = (array_3[0] & 0xfc) >> 2;
        array_4[1] = ((array_3[0] & 0x03) << 4) + ((array_3[1] & 0xf0) >> 4);
        array_4[2] = ((array_3[1] & 0x0f) << 2) + ((array_3[2] & 0xc0) >> 6);
        array_4[3] = array_3[2] & 0x3f;
        for (int j = 0; j < i + 1; j++) encoded += base64_table[array_4[j]];
        while (i++ < 3) encoded += '=';
    }
    return encoded;
}

PlateInfo* getPlateInfo(String uid) {
  for (int i = 0; i < plateInfoCount; i++) {
    if (plateInfos[i].uid == uid) return &plateInfos[i];
  }
  if (plateInfoCount < 10) {
    plateInfos[plateInfoCount].uid = uid;
    return &plateInfos[plateInfoCount++];
  }
  return nullptr;
}

String getCurrentTime() {
    struct tm timeinfo;
    int retryCount = 0;
    const int maxRetries = 5;
    while (!getLocalTime(&timeinfo) && retryCount < maxRetries) {
        Serial.println("Failed to obtain time, retrying...");
        configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
        delay(2000);
        retryCount++;
    }
    if (!getLocalTime(&timeinfo)) {
        Serial.println("[-] Failed to obtain time after retries");
        return "Time Error";
    }
    char buffer[30];
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &timeinfo);
    return String(buffer);
}

void sendTransactionToFirebase(String uid, String eventType, String plate, String dateTime, String base64Image) {
    String safeTime = dateTime;
    safeTime.replace(" ", "_"); safeTime.replace(":", "-");
    String transactionId = uid + "_" + eventType + "_" + safeTime;
    String url = String(FIREBASE_URL) + "/parking_transactions/" + transactionId + ".json";
    HTTPClient http;
    http.begin(url);
    http.addHeader("Content-Type", "application/json");
    String payload = "{";
    payload += "\"license_plate\":\"" + plate + "\",";
    if (eventType == "entry") {
        payload += "\"entry_time\":\"" + dateTime + "\",";
        payload += "\"entry_image\":\"" + base64Image + "\"";
    } else {
        payload += "\"exit_time\":\"" + dateTime + "\",";
        payload += "\"exit_image\":\"" + base64Image + "\"";
    }
    payload += "}";
    int code = (eventType == "entry") ? http.PUT(payload) : http.PATCH(payload);
    if (code > 0) {
        Serial.println("[+] Firebase Transaction Response: " + http.getString());
    } else {
        Serial.println("[-] Firebase HTTP Request Failed: " + String(code));
    }
    http.end();
}

String detectNumberPlate(String base64Image) {
    HTTPClient http;
    String url = "https://generativelanguage.googleapis.com/v1beta/models/gemini-1.5-flash:generateContent?key=" + String(GEMINI_API_KEY);
    http.begin(url);
    http.addHeader("Content-Type", "application/json");
    DynamicJsonDocument doc(8192);
    JsonArray contents = doc.createNestedArray("contents");
    JsonObject content = contents.createNestedObject();
    JsonArray parts = content.createNestedArray("parts");
    JsonObject inlineData = parts.createNestedObject();
    inlineData["inlineData"]["mime_type"] = "image/jpeg";
    inlineData["inlineData"]["data"] = base64Image;
    JsonObject textPart = parts.createNestedObject();
    textPart["text"] = "Detect and extract the vehicle number plate text from this image. Return only the plate number in plain text. If no plate is found, return 'No Plate'.";
    String payload;
    serializeJson(doc, payload);
    int httpCode = http.POST(payload);
    String plateNumber = "";
    if (httpCode > 0) {
        String response = http.getString();
        Serial.println("[+] Gemini AI Response: " + response);
        DynamicJsonDocument responseDoc(4096);
        DeserializationError error = deserializeJson(responseDoc, response);
        if (error) {
            Serial.println("[-] JSON Parse Error: " + String(error.c_str()));
            http.end();
            return "";
        }
        const char* aiText = responseDoc["candidates"][0]["content"]["parts"][0]["text"];
        if (!aiText) {
            Serial.println("[-] No text in Gemini response");
            http.end();
            return "";
        }
        plateNumber = String(aiText);
        plateNumber.trim();
        if (plateNumber == "No Plate" || plateNumber.length() < 3) {
            Serial.println("[!] No valid number plate detected");
            http.end();
            return "";
        }
    } else {
        Serial.println("[-] HTTP Request Failed: " + String(httpCode));
    }
    http.end();
    return plateNumber;
}

void callback(char* topic, byte* payload, unsigned int length) {
  String message = "";
  for (unsigned int i = 0; i < length; i++) message += (char)payload[i];
  Serial.println("Message arrived [" + String(topic) + "] " + message);

  if (strcmp(topic, rfidSwipeTopic) == 0) {
    DynamicJsonDocument doc(256);
    DeserializationError error = deserializeJson(doc, message);
    if (error) {
      Serial.println("[-] JSON Parse Error: " + String(error.c_str()));
      return;
    }
    String uid = doc["uid"] | "";
    String action = doc["action"] | "";
    if (uid == "" || action == "") {
      Serial.println("[-] Missing uid or action in payload");
      return;
    }
    Serial.println("[+] RFID swipe detected, capturing image...");
    if (action == "entry") {
      String plateNumber = "";
      String base64Image = "";
      String dateTime = "";
      while (plateNumber.length() == 0) {
        esp32cam::Camera.changeResolution(hiRes);
        auto frame = esp32cam::capture();
        if (frame == nullptr) {
          Serial.println("[-] Capture failed");
          delay(1000);
          continue;
        }
        base64Image = base64_encode(frame->data(), frame->size());
        dateTime = getCurrentTime();
        if (dateTime == "Time Error") {
          Serial.println("[-] Skipping processing due to time sync failure");
          delay(1000);
          continue;
        }
        plateNumber = detectNumberPlate(base64Image);
        if (plateNumber.length() == 0) {
          Serial.println("[-] No plate detected, retrying...");
          delay(1500);
        }
      }
      if (plateNumber.length() > 0) {
        PlateInfo* info = getPlateInfo(uid);
        if (!info) {
          Serial.println("[-] Too many vehicles in memory!");
          return;
        }
        info->entryPlate = plateNumber;
        info->entryTime = dateTime;
        Serial.println("[+] Saved entry plate: " + plateNumber);
        client.publish(plateEntryAllowTopic, uid.c_str());
        Serial.println("[+] Published PlateEntryAllow for UID: " + uid);
        sendTransactionToFirebase(uid, "entry", plateNumber, dateTime, base64Image);
        esp32cam::Camera.changeResolution(midRes);
      }
    }
    else if (action == "exit") {
      String plateNumber = "";
      String base64Image = "";
      String dateTime = "";
      while (plateNumber.length() == 0) {
        esp32cam::Camera.changeResolution(hiRes);
        auto frame = esp32cam::capture();
        if (frame == nullptr) {
          Serial.println("[-] Capture failed");
          delay(1000);
          continue;
        }
        base64Image = base64_encode(frame->data(), frame->size());
        dateTime = getCurrentTime();
        if (dateTime == "Time Error") {
          Serial.println("[-] Skipping processing due to time sync failure");
          delay(1000);
          continue;
        }
        plateNumber = detectNumberPlate(base64Image);
        if (plateNumber.length() == 0) {
          Serial.println("[-] No plate detected, retrying...");
          delay(1500);
        }
      }
      if (plateNumber.length() > 0) {
        PlateInfo* info = getPlateInfo(uid);
        if (!info) {
          Serial.println("[-] Too many vehicles in memory!");
          return;
        }
        info->exitPlate = plateNumber;
        info->exitTime = dateTime;
        Serial.println("[+] Saved exit plate: " + plateNumber);
        // So sánh khi đã có cả entry và exit
        if (info->entryPlate.length() > 0 && info->exitPlate.length() > 0) {
          if (info->entryPlate == info->exitPlate) {
            Serial.println("[MATCH] Plate matched! Sending unlock signal to ESP32-RFID.");
            client.publish(plateMatchAllowTopic, uid.c_str());
            // Xóa dữ liệu sau khi MATCH thành công
            info->entryPlate = "";
            info->exitPlate = "";
            info->entryTime = "";
            info->exitTime = "";
          } else {
            Serial.println("[UNMATCH] Plate not matched! Waiting for next swipe...");
            // KHÔNG xóa entryPlate, chỉ xóa exitPlate để cho phép quẹt lại
            info->exitPlate = "";
            info->exitTime = "";
          }
        }
        sendTransactionToFirebase(uid, "exit", plateNumber, dateTime, base64Image);
        esp32cam::Camera.changeResolution(midRes);
      }
    }
  }
}

void setup_wifi() {
    delay(10);
    Serial.println();
    Serial.print("Connecting to ");
    Serial.println(WIFI_SSID);
    WiFi.begin(WIFI_SSID, WIFI_PASS);
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }
    Serial.println("");
    Serial.println("WiFi connected");
    Serial.println("IP address: ");
    Serial.println(WiFi.localIP());
}

void reconnect() {
    while (!client.connected()) {
        Serial.print("Attempting MQTT connection...");
        String clientID = "ESP32CAMClient-" + String(random(0xffff), HEX);
        if (client.connect(clientID.c_str(), mqtt_username, mqtt_password)) {
            Serial.println("connected");
            client.subscribe(rfidSwipeTopic);
        } else {
            Serial.print("failed, rc=");
            Serial.print(client.state());
            Serial.println(" try again in 5 seconds");
            delay(5000);
        }
    }
}

void setup() {
    Serial.begin(115200);
    delay(1000);
    setup_wifi();
    configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
    espClient.setInsecure();
    client.setServer(mqtt_server, mqtt_port);
    client.setCallback(callback);
    {
        using namespace esp32cam;
        Config cfg;
        cfg.setPins(pins::AiThinker);
        cfg.setResolution(midRes);
        cfg.setBufferCount(2);
        cfg.setJpeg(80);
        bool ok = Camera.begin(cfg);
        Serial.println(ok ? "CAMERA OK" : "CAMERA FAIL");
        if (!ok) {
            while (true) delay(1000);
        }
    }
    Serial.println("MQTT Client started");
}

void loop() {
    if (!client.connected()) {
        reconnect();
    }
    client.loop();
}