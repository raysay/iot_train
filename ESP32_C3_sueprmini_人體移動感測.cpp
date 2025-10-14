#include <Arduino.h>

#define PIN_SR 0  //宣告GPIO 0作為輸入（人體紅外線SR-501）
#define PIN_RED 3 //宣告GPIO 3作為輸出（紅LED）
#define PIN_BLUE 2 //宣告GPIO 2作為輸出（藍LED）

void setup() {
  //setup設定，只執行一次
  Serial.begin(115200);
  pinMode(PIN_SR, INPUT); 
  pinMode(PIN_RED, OUTPUT); 
  pinMode(PIN_BLUE, OUTPUT); 
}
void loop() {
  //loop迴圈，重複執行不停止
  if (digitalRead(PIN_SR) == HIGH) {
    Serial.println("Detected");//偵測到有人經過
    digitalWrite(PIN_RED, HIGH); //亮紅燈
    digitalWrite(PIN_BLUE, LOW); //關藍燈
  }
  else {
    Serial.println("None");//偵測無人經過
    digitalWrite(PIN_RED, LOW); //關紅燈
    digitalWrite(PIN_BLUE, HIGH); //亮藍燈
  }
  delay(1000);
}