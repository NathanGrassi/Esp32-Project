// Define Serial2 for ESP32, which uses hardware serial
#define RXD2 16 // You can choose any suitable GPIO pin
#define TXD2 17 // You can choose any suitable GPIO pin

char i = '0';
char a[15] = {'0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0'};
int k = 0;

void setup() {
  // Initialize both Serial and Serial2
  Serial.begin(115200); // Increase baud rate for faster communication
  while (!Serial);

  // Initialize Serial2 with defined RX and TX pins
  Serial2.begin(31250,SERIAL_8N1, RXD2, TXD2);
}

void loop() {
  if (Serial2.available()) {
    i = Serial2.read();
    a[k] = i;
    k++;

    if (k == 15) {
      Serial.print("ID : ");
      for (int j = 0; j < 13; j++) {
        Serial.print(a[j]);
      }
      Serial.println();

      
      k = 0;
    }
  }
}
