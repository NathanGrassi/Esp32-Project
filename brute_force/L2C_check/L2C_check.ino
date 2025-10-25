#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// กำหนดที่อยู่ I2C ของจอ LCD (ส่วนมากจะเป็น 0x27 หรือ 0x3F)
// ถ้าไม่แน่ใจสามารถใช้ I2C Scanner หา address ก่อน
LiquidCrystal_I2C lcd(0x27, 16, 2);

void setup() {
  // เริ่มต้นใช้งาน LCD
  lcd.init();
  lcd.backlight();   // เปิดไฟ backlight

  // แสดงข้อความทดสอบ
  lcd.setCursor(0, 0);
  lcd.print("Hello ESP32");
  lcd.setCursor(0, 1);
  lcd.print("I2C LCD Test");
}

void loop() {
  // ไม่ทำอะไร
}