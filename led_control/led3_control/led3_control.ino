#include <WiFiManager.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <WebSocketsClient.h>

WebSocketsClient webSocket;
HTTPClient http;
#define LED1_PIN 25
#define LED2_PIN 26
#define LED3_PIN 27

const char* websocket_server = "192.168.31.33";
const uint16_t websocket_port = 8080;
const char* websocket_path = "/";

bool led1_status = false;
bool led2_status = false;
bool led2_timer_active = false;
bool led3_status = false;

unsigned long led2_timer = 0;
unsigned long led3_blink_timer = 0;
bool led3_blink_state = false;

int ledNum = 0;
String action = "";
String apiUrl = "http://192.168.1.100/api/api.php";

void webSocketEvent(WStype_t type, uint8_t* payload, size_t length) {
  if (type == WStype_CONNECTED) {
    Serial.println("WebSocket Connected");

    StaticJsonDocument<200> docOut;
    docOut["type"] = "register";
    docOut["clientId"] = "esp32-fiw";

    String jsonString;
    serializeJson(docOut, jsonString);
    webSocket.sendTXT(jsonString);
  } else if (type == WStype_TEXT) {
    String jsonStr = String((char*)payload);
    Serial.print(jsonStr);

    StaticJsonDocument<200> docIn;
    DeserializationError error = deserializeJson(docIn, payload);

    if (!error) {
      // Extract state from JSON
      ledNum = docIn["led"].as<int>();
      action = docIn["action"].as<String>();
      Serial.println("Current LED: " + ledNum);
      Serial.println("Current Action: " + action);
      if (ledNum == 1) {
        // LED1 - Normal
        if (action == "ON") {
          led1_status = true;
          digitalWrite(LED1_PIN, HIGH);
          sendData(1, "ON");
        } else if (action == "OFF") {
          led1_status = false;
          digitalWrite(LED1_PIN, LOW);
          sendData(1, "OFF");
        }
      } else if (ledNum == 2) {
        // LED2 - Timer
        if (action == "ON") {
          led2_timer_active = true;
          led2_status = true;
          led2_timer = millis();
          digitalWrite(LED2_PIN, HIGH);
          sendData(2, "ON");
        } else if (action == "OFF") {
          led2_timer_active = false;
          led2_status = false;
          digitalWrite(LED2_PIN, LOW);
          sendData(2, "OFF");
        }
      } else if (ledNum == 3) {
        // LED3 - Blink
        if (action == "ON") {
          led3_status = true;
          led3_blink_timer = millis();
          sendData(3, "ON");
        } else if (action == "OFF") {
          led3_status = false;
          digitalWrite(LED3_PIN, LOW);
          sendData(3, "OFF");
        }
      }
    } else {
      Serial.println("JSON Parse Error");
    }
  }
}

void sendData(int ledId, String status) {
  http.begin(apiUrl + "?request=update");
  http.addHeader("Content-Type", "application/json");
  StaticJsonDocument<200> doc;
  doc["led_id"] = ledId;
  doc["status"] = status;

  String jsonData;
  serializeJson(doc, jsonData);

  int httpCode = http.POST(jsonData);

  if (httpCode > 0) {
    String response = http.getString();
    Serial.println("API Response: " + response);
  } else {
    Serial.println("Error sending log to API");
  }

  http.end();
}

void setup() {
  Serial.begin(115200);

  // ตั้งค่า LED pins
  pinMode(LED1_PIN, OUTPUT);
  pinMode(LED2_PIN, OUTPUT);
  pinMode(LED3_PIN, OUTPUT);

  // ปิด LED ทั้งหมดตอนเริ่มต้น
  digitalWrite(LED1_PIN, LOW);
  digitalWrite(LED2_PIN, LOW);
  digitalWrite(LED3_PIN, LOW);
  WiFi.mode(WIFI_STA);
  Serial.begin(115200);
  delay(2000);  // Wait for Serial Monitor to be ready

  // Connect to WiFi using WiFiManager
  WiFiManager wm;
  bool res = wm.autoConnect("AutoConnectAP", "password");

  if (!res) {
    Serial.println("Failed to connect to WiFi");
    // ESP.restart();
  } else {
    Serial.println("WiFi connected successfully!");
  }
  webSocket.begin(websocket_server, websocket_port, websocket_path);
  webSocket.onEvent(webSocketEvent);
  webSocket.setReconnectInterval(5000);
}
void loop() {
  webSocket.loop();
  if (led2_timer_active) {
    if (millis() - led2_timer >= 120000) {  // 2 นาที
      led2_status = !led2_status;
      digitalWrite(LED2_PIN, led2_status);
      led2_timer = millis();
      sendData(2, led2_status ? "ON" : "OFF");
    }
  }

  // LED3 - Blink mode (กระพริบทุก 500ms เมื่อเปิด)
  if (led3_status) {
    if (millis() - led3_blink_timer >= 500) {
      led3_blink_state = !led3_blink_state;
      digitalWrite(LED3_PIN, led3_blink_state);
      led3_blink_timer = millis();
    }
  }
}