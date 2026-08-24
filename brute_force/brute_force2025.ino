#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#define BUZZER_PIN     5
#define POT_PIN        34

#define LED1           26
#define LED2           27
#define LED3           14

#define RESET_BUTTON   33   // ปุ่ม Reset → GND


//LCD
LiquidCrystal_I2C lcd(0x27, 16, 2);

//SYSTEM
String correctCode = "";
String inputCode   = "";

int failCount = 0;
int life      = 3;

bool running    = true;
bool allowReset = true;
bool securedAnimationActive = false;
int buzzerDelay = 1000;


// CODE SET
// รหัสทั้งหมด 9 ตัว
String codeList[9] = {
  "1234",
  "2468",
  "1357",
  "2580",
  "3142",
  "4826",
  "5731",
  "6814",
  "7925"
};

// ลำดับของรหัสใน Set
int codeOrder[9];

// ลำดับของ Set ก่อนหน้า
int previousOrder[9];

// ตัวที่กำลังเล่นอยู่
int currentCodeIndex = 0;

// Set ปัจจุบัน
// 1 = Set 1
// 2 = Set 2
int currentSet = 1;

//BUZZER PWM
int freq = 2000;
int resolution = 8;
int buzzerVolume = 128;


//SECURED ANIMATION

int securedPos = 0;
int securedDirection = 1;

unsigned long lastAnimation = 0;


//SHUFFLE CODE

void shuffleCodeOrder() {
  /*สร้างลำดับ 0-8*/
  for (int i = 0; i < 9; i++) {
    codeOrder[i] = i;
  }
  /*Fisher-Yates Shuffle*/

  for (int i = 8; i > 0; i--) {

    int j = esp_random() % (i + 1);

    int temp = codeOrder[i];
    codeOrder[i] = codeOrder[j];
    codeOrder[j] = temp;
  }
}


//SHUFFLE SET 2
void shuffleNewSetOrder() {
  bool sameOrder = true;
/*สุ่มจนกว่าลำดับใหม่จะไม่เหมือนลำดับเดิม */
  do {

    shuffleCodeOrder();
    sameOrder = true;
    for (int i = 0; i < 9; i++) {
      if (codeOrder[i] != previousOrder[i]) {
        sameOrder = false;
        break;
      }
    }

  } while (sameOrder);

/*เก็บลำดับปัจจุบันไว้ เพื่อใช้เปรียบเทียบครั้งต่อไป*/
  for (int i = 0; i < 9; i++) {
    previousOrder[i] = codeOrder[i];
  }
}

//START NEW SET
void startNewSet() {

  shuffleNewSetOrder();

  currentCodeIndex = 0;

  correctCode = codeList[codeOrder[currentCodeIndex]];
}

//MOVE TO NEXT CODE

void nextCode() {
  currentCodeIndex++;
  /*ถ้ายังไม่ครบ 9 ตัว */
  if (currentCodeIndex < 9) {
    correctCode = codeList[codeOrder[currentCodeIndex]];
    return;
  }
  /*
     ครบ 9 ตัวของ Set 1
     เปลี่ยนเป็น Set 2 */
  if (currentSet == 1) {
    currentSet = 2;
    /*
       Set 2 ใช้ข้อมูลเดิม
       แต่สลับลำดับใหม่ */
    startNewSet();
    return;
  }

  /*
     ครบ Set 2
     เริ่มรอบใหม่
     สุ่มลำดับใหม่อีกครั้ง
  */
  currentSet = 1;
  startNewSet();
}


/* =========================================================
   LED
   ========================================================= */

void ledOffAll() {

  digitalWrite(LED1, LOW);
  digitalWrite(LED2, LOW);
  digitalWrite(LED3, LOW);
}


void ledShowLife(int l) {

  ledOffAll();

  if (l >= 1)
    digitalWrite(LED1, HIGH);

  if (l >= 2)
    digitalWrite(LED2, HIGH);

  if (l >= 3)
    digitalWrite(LED3, HIGH);
}


/* =========================================================
   BUZZER
   ========================================================= */

void beepDouble(int l) {
  for (int i = 0; i < 2; i++) {
    ledcWrite(BUZZER_PIN, buzzerVolume);
    ledShowLife(l);

    delay(200);

    ledcWrite(BUZZER_PIN, 0);
    ledOffAll();

    delay(200);
  }
  ledShowLife(l);
}

void beepLong() {
  ledcWrite(BUZZER_PIN, buzzerVolume);
  delay(1500);
  ledcWrite(BUZZER_PIN, 0);
}

//LCD
void showEnterPassword() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Enter Password");
}


//SECURED ANIMATION
void animateSecured() {
  if (millis() - lastAnimation >= 150) {
    lastAnimation = millis();
    /*ลบบรรทัดที่ 2*/
    lcd.setCursor(0, 1);
    lcd.print("                ");
    lcd.setCursor(securedPos, 1);
    lcd.print(" 67 :)");
    /* ขยับตำแหน่ง */
    securedPos += securedDirection;
    /* ถึงขอบขวา*/
    if (securedPos >= 10) {
      securedPos = 10;
      securedDirection = -1;
    }
    /*ถึงขอบซ้าย*/
    if (securedPos <= 0) {
      securedPos = 0;
      securedDirection = 1;
    }
  }
}

//RESET CURRENT CODE
void resetCurrentCode() {
  /*
     สำคัญ:
     ไม่เปลี่ยน currentCodeIndex
     ไม่เปลี่ยน currentSet
     ไม่เปลี่ยน correctCode

     ดังนั้นกด Reset แล้ว
     จะกลับมาเล่นรหัสเดิม
  */
  failCount   = 0;
  life        = 3;
  running     = true;
  buzzerDelay = 1000;
  /*Reset animation*/
  securedPos = 0;
  securedDirection = 1;
  lastAnimation = millis();
  //LED
  ledShowLife(life);
  //LCD
  showEnterPassword();
  /*ไม่แสดงรหัส*/
  Serial.println("Current Code Reset");
}

void setup() {

  Serial.begin(115200);
  lcd.init();
  lcd.backlight();
  ledcAttach(BUZZER_PIN, freq, resolution);

  pinMode(LED1, OUTPUT);
  pinMode(LED2, OUTPUT);
  pinMode(LED3, OUTPUT);
  pinMode(RESET_BUTTON, INPUT_PULLUP);


  analogReadResolution(12);

  for (int i = 0; i < 9; i++) {
    previousOrder[i] = -1;
  }

  currentSet = 1;
  startNewSet();
  //เริ่มระบบ
  failCount   = 0;
  life        = 3;
  running     = true;
  allowReset  = true;
  buzzerDelay = 1000;
  ledShowLife(life);
  showEnterPassword();
  Serial.println("System Ready");
}

void loop() {
  //RESET BUTTON
  if (allowReset && digitalRead(RESET_BUTTON) == LOW) {
    resetCurrentCode();
    delay(300);   // debounce
  }


  //GAME STOPPED
  if (!running) {
  if (allowReset && securedAnimationActive) {
    animateSecured();
  }
  return;
  }

  //POTENTIOMETER → BUZZER VOLUME
  int potValue = analogRead(POT_PIN);
  buzzerVolume = map(potValue,0,4095,0,255);
  buzzerVolume = constrain(buzzerVolume,0,255);
  // HEARTBEAT
  ledcWrite(BUZZER_PIN,buzzerVolume);
  ledShowLife(life);
  delay(100);
  ledcWrite(BUZZER_PIN,0);
  ledOffAll();
  delay(buzzerDelay);
  ledShowLife(life);
  //SERIAL INPUT
  if (Serial.available()) {
    inputCode = Serial.readStringUntil('\n');
    inputCode.trim();
    lcd.clear();
   //CORRECT PASSWORD
  if (inputCode == correctCode) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Bomb Secured");
  lcd.setCursor(0, 1);
  lcd.print(" 67 :)");
  //Reset animation
  securedPos = 0;
  securedDirection = 1;
  lastAnimation = millis();
  /*เสียงสำเร็จ*/
  beepDouble(life);
  /*ให้เวลาแสดง Bomb Secured*/
  delay(1000);
  /*ไปยังรหัสตัวถัดไป*/
  nextCode();
  /*Reset ชีวิตสำหรับรหัสใหม่*/
  failCount = 0;
  life = 3;
  buzzerDelay = 1000;
  ledShowLife(life);
  /*กลับเข้าสู่เกม*/
  running = true;
  showEnterPassword();
  return;
  }
    //WRONG PASSWORD
    failCount++;
    life = max(0,3 - failCount);
    ledShowLife(life);
       //CREATE HINT
    String hint = "";
    for (int i = 0; i < 4; i++) {
    if (i < inputCode.length() && inputCode[i] == correctCode[i]) {
      // ตัวเลขถูก และอยู่ตำแหน่งถูก
      hint += correctCode[i];
     } else {
       // ตัวเลขผิด หรืออยู่ผิดตำแหน่ง
       hint += "_";
     }
    }
    //STILL PLAYING
    if (failCount < 3) {
     lcd.clear();
     lcd.setCursor(0, 0);
     lcd.print("Wrong!");
     lcd.setCursor(0, 1);
     lcd.print(hint);
     delay(2000);
     buzzerDelay = max( 10,buzzerDelay / 8);
    showEnterPassword();
   }
    //GAME OVER
    else {
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("OH NO!");
      lcd.setCursor(0, 1);
      lcd.print("YOU FAILED x_x");
      beepLong();
      /*จบแค่รหัสปัจจุบันยังไม่เปลี่ยน Code*/
      running = false;
      allowReset = true;
    }
  }
}