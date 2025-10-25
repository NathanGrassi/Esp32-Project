#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiManager.h>
#include <HardwareSerial.h>

HardwareSerial Scanner(2);  // ใช้ UART2 สำหรับสแกนเนอร์ (TX=GPIO 17, RX=GPIO 16)
WiFiManager wm;

// URL ของ Google Apps Script Web App
const String url = "https://script.google.com/macros/s/AKfycbyS1BsoGdB-h0X6Oj_ZzWcu5z1BuYpjk2sZRJZ229FzAE6piqI4Bx3TfTau5a2A5cur3g/exec";

void setup() {
  Serial.begin(115200);  // เริ่มต้น Serial สำหรับการ debug
  Scanner.begin(9600, SERIAL_8N1, 17, 16);  // เริ่มต้นการเชื่อมต่อกับเครื่องสแกนบาร์โค้ด

  // เชื่อมต่อ WiFi โดยใช้ WiFiManager
  if (wm.autoConnect("@WiFi to IoT")) {
    Serial.println("Connected to WiFi");
    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("Failed to connect to WiFi");
    delay(1000);
    ESP.restart();  // ถ้าไม่สำเร็จ ให้รีสตาร์ท
  }
}

void loop() {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;

    // อ่านข้อมูลบาร์โค้ดจากตัวสแกน
    if (Scanner.available()) {
      String scannedData = Scanner.readString();  // อ่านข้อมูลจากสแกนเนอร์
      scannedData.trim();  // ลบช่องว่างและ newline characters
      Serial.println("Scanned Data: " + scannedData);  // แสดงข้อมูลที่ถูกสแกน

      // สร้าง URL ที่มี parameter 'barcode' โดยใช้ฟังก์ชัน urlencode
      String fullUrl = url + "?barcode=" + urlencode(scannedData);
      Serial.println("Full URL: " + fullUrl);  // Debug URL
      
      // เริ่มการเชื่อมต่อ HTTP
      http.begin(fullUrl);  // ใช้ https จะเรียกผ่าน SSL
      
      // ส่งคำขอ GET ไปยัง Google Apps Script
      int httpCode = http.GET();
      Serial.print("HTTP Response code: ");
      Serial.println(httpCode);  // ตรวจสอบรหัสตอบกลับ
      
      // ถ้าเชื่อมต่อสำเร็จและได้รับคำตอบ
      if (httpCode > 0) {
        String payload = http.getString();
        Serial.println("Response: " + payload);  // พิมพ์ข้อความตอบกลับจาก Google Apps Script
      } else {
        Serial.println("Error on HTTP request");
      }
      
      // จบการเชื่อมต่อ HTTP
      http.end();
    }
  } else {
    Serial.println("WiFi not connected");
  }

  delay(500);  // เพิ่ม delay เล็กน้อยใน loop เพื่อความเสถียร
}
// ฟังก์ชันสำหรับ URL encoding
String urlencode(String str) {
  String encodedString = "";
  char c;
  char code0;
  char code1;
  char code2;
  for (int i = 0; i < str.length(); i++) {
    c = str.charAt(i);
    if (c == ' ') {
      encodedString += '+';
    } else if (isalnum(c)) {
      encodedString += c;
    } else {
      code1 = (c & 0xf) + '0';
      if ((c & 0xf) > 9) {
        code1 = (c & 0xf) - 10 + 'A';
      }
      code0 = ((c >> 4) & 0xf) + '0';
      if (((c >> 4) & 0xf) > 9) {
        code0 = ((c >> 4) & 0xf) - 10 + 'A';
      }
      code2 = '\0';
      encodedString += '%';
      encodedString += code0;
      encodedString += code1;
    }
  }
  return encodedString;
}
