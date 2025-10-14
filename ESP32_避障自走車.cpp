//lib_deps=
//    d03n3rfr1tz3/HC-SR04@^1.1.3
//    smougenot/TM1637
//    bblanchon/ArduinoJson@^7.4.2

#include <Arduino.h>
#include <TM1637Display.h>
#include <HCSR04.h>

byte triggerPin = 17;
byte echoPin = 16;
byte PIN_CLK = 19;
byte PIN_DIO = 18;
TM1637Display display(PIN_CLK, PIN_DIO);

// L298N 引腳定義
// 馬達A (左側馬達)
const int IN1 = 26;  // 方向控制
const int IN2 = 27;  // 方向控制

// 馬達B (右側馬達)
const int IN3 = 25;  // 方向控制
const int IN4 = 33;  // 方向控制

// PWM 設定
const int freq = 1000;      // PWM 頻率 1KHz
const int channelA = 0;     // PWM 通道 A
const int channelB = 1;     // PWM 通道 B
const int resolution = 8;   // 8-bit 解析度 (0-255)

// 馬達A控制函數
void motorA(int speed) {
  if (speed > 0) {
    // 正轉
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);
    ledcWrite(channelA, speed);
  } else if (speed < 0) {
    // 反轉
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, HIGH);
    ledcWrite(channelA, -speed);
  } else {
    // 停止
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, LOW);
    ledcWrite(channelA, 0);
  }
}

// 馬達B控制函數
void motorB(int speed) {
  if (speed > 0) {
    // 正轉
    digitalWrite(IN3, HIGH);
    digitalWrite(IN4, LOW);
    ledcWrite(channelB, speed);
  } else if (speed < 0) {
    // 反轉
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, HIGH);
    ledcWrite(channelB, -speed);
  } else {
    // 停止
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, LOW);
    ledcWrite(channelB, 0);
  }
}

// 停止所有馬達
void stopMotors() {
  motorA(0);
  motorB(0);
  Serial.println("馬達停止");
}

// 前進
void moveForward(int speed) {
  motorA(speed);
  motorB(speed);
  Serial.printf("前進，速度: %d\n", speed);
}

// 後退
void moveBackward(int speed) {
  motorA(-speed);
  motorB(-speed);
  Serial.printf("後退，速度: %d\n", speed);
}

// 左轉
void turnLeft(int speed) {
  motorA(-speed);
  motorB(speed);
  Serial.printf("左轉，速度: %d\n", speed);
}

// 右轉
void turnRight(int speed) {
  motorA(speed);
  motorB(-speed);
  Serial.printf("右轉，速度: %d\n", speed);
}

void setup() {
  Serial.begin(115200);
  Serial.println("ESP32 L298N 馬達控制初始化...");

  HCSR04.begin(triggerPin, echoPin);
  display.setBrightness(0x09);   //亮度
  
  // 設定引腳模式
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  
  // 設定 PWM
  ledcSetup(channelA, freq, resolution);
  ledcSetup(channelB, freq, resolution);
  
  // 初始化：停止馬達
  stopMotors();
  
  Serial.println("初始化完成！");
}

void loop() {

  double* distances = HCSR04.measureDistanceCm();
  double dist=distances[0];
  Serial.print(distances[0]);
  Serial.println(" cm");
  display.showNumberDec(int(distances[0]));

  Serial.println("自動");
  if (dist > 0 && dist < 20) {
    // 偵測到障礙物，小於 20 cm
    Serial.println("障礙物! 減速左轉");
    turnLeft(150);   // 左轉，速度降低
    delay(250);      // 左轉一段時間
  } else {
    // 沒障礙物，持續前進
    moveForward(150);
    delay(250);
  }

  // // 測試程序
  // Serial.println("\n=== 開始測試 ===");
  
  // // 前進
  // moveForward(150);
  // delay(2000);
  
  // // 停止
  // stopMotors();
  // delay(1000);
  
  // // 後退
  // moveBackward(150);
  // delay(2000);
  
  // // 停止
  // stopMotors();
  // delay(1000);
  
  // // 左轉
  // turnLeft(150);
  // delay(1000);
  
  // // 停止
  // stopMotors();
  // delay(1000);
  
  // // 右轉
  // turnRight(150);
  // delay(1000);
  
  // // 停止
  // stopMotors();
  // delay(3000);
}