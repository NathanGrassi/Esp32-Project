#include <WiFi.h>
#include <WiFiManager.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

const int LED_PIN = 2;
const char* API_URL = "http://192.168.31.12/api.php";
unsigned long lastCheckTime = 0;
const long CHECK_INTERVAL = 2000; // เช็ค API ทุก 2 วินาที
bool isBlinking = false;
unsigned long blinkTimer = 0;

void setup() {
    Serial.begin(115200);
    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, LOW);
    
    // ตั้งค่า WiFiManager
    WiFiManager wm;
    wm.autoConnect("ESP32_LED");
    
    Serial.println("WiFi Connected!");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
}

void loop() {
    if (WiFi.status() == WL_CONNECTED) {
        unsigned long now = millis();
        
        // เช็คสถานะจาก API ทุก 2 วินาที
        if (now - lastCheckTime >= CHECK_INTERVAL) {
            lastCheckTime = now;
            checkAPIStatus();
        }
        
        // จัดการการกระพริบ
        if (isBlinking) {
            if (now - blinkTimer >= 500) {
                blinkTimer = now;
                digitalWrite(LED_PIN, !digitalRead(LED_PIN));
            }
        }
    }
    delay(100);
}

void checkAPIStatus() {
    HTTPClient http;
    String url = String(API_URL) + "?action=getStatus";
    
    http.begin(url);
    int httpCode = http.GET();
    
    if (httpCode == 200) {
        String payload = http.getString();
        DynamicJsonDocument doc(200);
        deserializeJson(doc, payload);
        
        String status = doc["status"];
        String blinkStatus = doc["blink_status"];
        
        if (blinkStatus == "on") {
            isBlinking = true;
        } else {
            isBlinking = false;
            if (status == "on") {
                digitalWrite(LED_PIN, HIGH);
            } else {
                digitalWrite(LED_PIN, LOW);
            }
        }
        
        Serial.print("Status: ");
        Serial.print(status);
        Serial.print(" | Blink: ");
        Serial.println(blinkStatus);
    } else {
        Serial.print("HTTP Error: ");
        Serial.println(httpCode);
    }
    
    http.end();
}