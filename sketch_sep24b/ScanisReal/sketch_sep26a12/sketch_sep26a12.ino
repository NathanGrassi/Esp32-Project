#include <HardwareSerial.h>
#include <stdio.h>
#include <WiFiManager.h>

HardwareSerial Scanner(1);  // Using UART1 for communication
WiFiManager wm;

void setup() {
  Serial.begin(115200);  // Serial Monitor communication
  Scanner.begin(9600, SERIAL_8N1, 16, 17);  // UART communication with scanner (TX=17, RX=16)
  
  if(wm.autoConnect("@WiFi to IoT")) {
    Serial.println("");
    Serial.println("Connected already WiFi :) ");
    Serial.println("IP Address : ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("failed to connect and hit timeout");
    delay(1000);  // Stabilization delay
    ESP.restart();
  }
  
}

void loop() {
  if (Scanner.available()) {
    String scannedData = Scanner.readString();  // Read the scanned data from the scanner
    Serial.println("Scanned Data: " + scannedData);  // Print the scanned data to Serial Monitor
  }
  delay(100);
}
