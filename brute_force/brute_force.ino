#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#define BUZZER_PIN 5
#define POT_PIN 34   // ต่อ potentiometer มาที่ GPIO34 (ADC)

// 🔹 LED 3 ดวง
#define LED1 26
#define LED2 27
#define LED3 14

// 🔹 ปุ่ม Reset
#define RESET_BUTTON 12   // ต่อปุ่มระหว่าง GPIO12 ↔ GND

LiquidCrystal_I2C lcd(0x27, 16, 2);

String correctCode = "6784"; // รหัสจริง
String inputCode = "";

int failCount = 0;   // จำนวนครั้งที่ผิด
bool running = true; // สถานะการทำงาน
int life = 3;        // จำนวนชีวิต (ไฟ LED)

int buzzerDelay = 1000; // หน่วงเวลาเสียง buzzer เริ่มต้น (ms)

// ===== PWM Config (ใช้ API ใหม่) =====
int freq = 2000;        // ความถี่เสียง buzzer (Hz)
int resolution = 8;     // 8-bit → ค่า duty 0–255
int buzzerVolume = 128; // ค่าเริ่มต้น (กลางๆ)

// ===== ฟังก์ชันควบคุม LED =====
void ledOnAll() {
  digitalWrite(LED1, HIGH);
  digitalWrite(LED2, HIGH);
  digitalWrite(LED3, HIGH);
}

void ledOffAll() {
  digitalWrite(LED1, LOW);
  digitalWrite(LED2, LOW);
  digitalWrite(LED3, LOW);
}

// แสดง LED ตามจำนวน life ที่เหลือ
void ledShowLife(int lifeCount) {
  ledOffAll();
  if (lifeCount >= 1) digitalWrite(LED1, HIGH);
  if (lifeCount >= 2) digitalWrite(LED2, HIGH);
  if (lifeCount >= 3) digitalWrite(LED3, HIGH);
}

// ===== ฟังก์ชัน Buzzer + LED =====
void beepDouble(int lifeCount) {
  for (int i = 0; i < 2; i++) {
    ledcWrite(BUZZER_PIN, buzzerVolume);
    ledShowLife(lifeCount);
    delay(200);

    ledcWrite(BUZZER_PIN, 0);
    ledOffAll();
    delay(200);
  }
  ledShowLife(lifeCount); // หลัง beep จบ → LED เปิดค้างตาม life
}

void beepLong5s(int lifeCount) {
  ledcWrite(BUZZER_PIN, buzzerVolume);
  ledShowLife(lifeCount);
  delay(1500);

  ledcWrite(BUZZER_PIN, 0);
  ledOffAll();
  delay(200);

  ledShowLife(lifeCount);
}

// ===== ฟังก์ชันแสดงผล =====
void showEnterPassword() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Enter Password");
}

// ===== รีเซ็ตสถานะเกมใหม่ =====
void resetSystem() {
  failCount = 0;
  life = 3;
  running = true;
  buzzerDelay = 1000;
  ledShowLife(life);
  lcd.clear();
  showEnterPassword();
  Serial.println("System Reset!");
}

void setup() {
  Serial.begin(115200);
  lcd.init();
  lcd.backlight();

  // ตั้งค่า PWM สำหรับ buzzer (API ใหม่)
  ledcAttach(BUZZER_PIN, freq, resolution);

  // ตั้งค่า LED
  pinMode(LED1, OUTPUT);
  pinMode(LED2, OUTPUT);
  pinMode(LED3, OUTPUT);

  // ตั้งค่า Reset Button
  pinMode(RESET_BUTTON, INPUT_PULLUP);

  resetSystem(); // เริ่มต้นระบบ
}

void loop() {
  // 🔹 ตรวจจับปุ่ม Reset
  if (digitalRead(RESET_BUTTON) == LOW) {
    resetSystem();
    delay(300); // ป้องกันเด้งหลายครั้งถ้ากดค้าง
  }

  if (!running) return; // ถ้าระบบหยุดแล้ว → ไม่ทำงานต่อ

  // อ่านค่า POT → ปรับความดัง buzzer
  int potValue = analogRead(POT_PIN);        // 0–4095
  buzzerVolume = map(potValue, 0, 4095, 0, 255);

  // 🔹 Buzzer กระพริบ → LED กระพริบตาม life
  ledcWrite(BUZZER_PIN, buzzerVolume);
  ledShowLife(life);
  delay(100);
  ledcWrite(BUZZER_PIN, 0);
  ledOffAll();
  delay(buzzerDelay);

  ledShowLife(life);

  // ตรวจสอบ input
  if (Serial.available() > 0) {
    inputCode = Serial.readStringUntil('\n');
    inputCode.trim();

    lcd.clear();

    if (inputCode == correctCode) {
      lcd.setCursor(0, 0);
      lcd.print("Found!");
      lcd.setCursor(0, 1);
      lcd.print(correctCode);
      beepDouble(life);
      delay(200);

      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Success!");
      lcd.setCursor(0, 1);
      lcd.print("Access Granted");
      beepDouble(life);
      ledShowLife(3);
      running = false;
    } else {
      failCount++;
      life = max(0, 3 - failCount);

      String hint = "";
      for (int i = 0; i < correctCode.length(); i++) {
        if (i < inputCode.length() && inputCode[i] == correctCode[i]) {
          hint += correctCode[i];
        } else {
          hint += " ";
        }
      }

      ledShowLife(life);

      if (failCount < 3) {
        lcd.setCursor(0, 0);
        lcd.print("Not Found!");
        lcd.setCursor(0, 1);
        lcd.print(hint);
        delay(2000);

        buzzerDelay = max(10, buzzerDelay / 8);
        lcd.clear();
        showEnterPassword();
      } else {
        lcd.setCursor(0, 0);
        lcd.print("Password Wrong!");
        lcd.setCursor(0, 1);
        lcd.print(hint);
        beepLong5s(life);
        life = 0;
        ledShowLife(life);
        running = false;
      }
    }
  }
}
