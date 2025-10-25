#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <HardwareSerial.h>

#define OLED_WIDTH 128
#define OLED_HEIGHT 64
#define OLED_RESET    -1
#define SCREEN_ADDRESS 0x3C  // I2C Address ของ OLED

Adafruit_SSD1306 display(OLED_WIDTH, OLED_HEIGHT, &Wire, OLED_RESET);
HardwareSerial scanner(2);  // ใช้ UART2

void setup() {
    Serial.begin(115200);  // Serial Monitor
    scanner.begin(9600, SERIAL_8N1, 16, 17);  // TX = 17, RX = 16

    // ตรวจสอบว่า OLED ทำงานหรือไม่
    if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
        Serial.println(F("OLED initialization failed"));
        for (;;);
    }

  //แสดงข้อความเริ่มต้นที่ OLED
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(WHITE);
    display.setCursor(0, 10);
    display.println("Waiting for scan...");
    display.display();
}

void loop() {
    if (scanner.available()) {
        String barcode = scanner.readStringUntil('\n');  // อ่านค่าบาร์โค้ดที่สแกน
        barcode.trim();  // ลบช่องว่างหรืออักขระพิเศษด้านหน้า/หลัง

        if (barcode.length() == 14) {  // ตรวจสอบว่าข้อมูลมี 14 หลัก
            String extracted = barcode.substring(3, 13); // ตัดเลขหน้า 3 ตัว และเลขท้าย 1 ตัว
            Serial.print("ID Barcode: ");
            Serial.println(extracted);

            // แสดงค่าบน OLED
            display.clearDisplay();
            display.setTextSize(1);
            display.setCursor(0, 10);
            display.println("Scanned ID:");
            display.setCursor(0, 30);
            display.setTextSize(2);
            display.println(extracted);
            display.display();
        } else {
            Serial.println("Invalid Barcode Length!");
        }
    }
}
