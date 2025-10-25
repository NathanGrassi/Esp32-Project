#include <WiFiManager.h>
WiFiManager wm;

void setup() {
  Serial.begin(115200);  // Serial Monitor communication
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
  // put your main code here, to run repeatedly:

}
