String text;
int ledPin = 27;
int ledPin2 = 14;
void setup() {
 pinMode(ledPin, OUTPUT);
 pinMode(ledPin2, OUTPUT);
 Serial.begin(9600);
 Serial.setTimeout(100);
}
void loop() {
if(Serial.available()){
text = Serial.readString();
  if(text == "ON"){
    digitalWrite(ledPin, HIGH);
    Serial.println("LED ON");
}else{
  digitalWrite(ledPin, LOW);
  Serial.println("LED OFF");
  }
  if(text == "ON2"){
    digitalWrite(ledPin2, HIGH);
    Serial.println("LED ON2");
}else{
  digitalWrite(ledPin2, LOW);
  Serial.println("LED OFF2");
 }
}
}