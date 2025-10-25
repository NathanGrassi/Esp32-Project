#include <HardwareSerial.h>

HardwareSerial scanner(2);  // ใช้ UART2

void setup() {
    Serial.begin(115200);  // Serial Monitor
    scanner.begin(9600, SERIAL_8N1, 16, 17);  // TX = 17, RX = 16
}

void loop() {
    if (scanner.available()) {
        String barcode = scanner.readString();  // อ่านค่าบาร์โค้ดที่สแกน
        barcode.trim();  // ลบช่องว่างหรืออักขระพิเศษด้านหน้า/หลัง

        if (barcode.length() == 14) {  // ตรวจสอบว่าข้อมูลมี 14 หลัก
            String extracted = barcode.substring(3, 13); // ตัดเลขหน้า 3 ตัว และเลขท้าย 1 ตัว
            Serial.print("Processed Barcode: ");
            Serial.println(extracted);
        } else {
            Serial.println("Invalid Barcode Length!");
        }
    }
}