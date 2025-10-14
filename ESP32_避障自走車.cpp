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
// Motor A connections
int enA = 14;  // ENA pin
int in1 = 27;  // IN1 pin
int in2 = 26;  // IN2 pin

// Motor B connections
int enB = 32;  // ENB pin
int in3 = 25;  // IN3 pin
int in4 = 33;  // IN4 pin

// PWM 設定
const int freq = 1000;      // PWM 頻率 1KHz
const int pwmChannelA = 0;     // PWM 通道 A
const int pwmChannelB = 1;     // PWM 通道 B
const int resolution = 8;   // 8-bit 解析度 (0-255)

// 馬達A控制函數
void motorA(int speed) {
    
  if (speed > 0) {
    // 正轉
    digitalWrite(in1, HIGH);
    digitalWrite(in2, LOW);
    ledcWrite(enA, speed);
  } else if (speed < 0) {
    // 反轉
    digitalWrite(in1, LOW);
    digitalWrite(in2, HIGH);
    ledcWrite(enA, -speed);
  } else {
    // 停止
    digitalWrite(in1, LOW);
    digitalWrite(in2, LOW);
    ledcWrite(enA, speed);
  }
}

// 馬達B控制函數
void motorB(int speed) {
  
  if (speed > 0) {
    // 正轉
    digitalWrite(in3, HIGH);
    digitalWrite(in4, LOW);
    ledcWrite(enB, speed);
  } else if (speed < 0) {
    // 反轉
    digitalWrite(in3, LOW);
    digitalWrite(in4, HIGH);
    ledcWrite(enB, -speed);
  } else {
    // 停止
    digitalWrite(in3, LOW);
    digitalWrite(in4, LOW);
    ledcWrite(enB, speed);
  }
}

// 停止所有馬達
void stopMotors() {
  // Turn off motors - Initial state
  digitalWrite(in1, LOW);
  digitalWrite(in2, LOW);
  digitalWrite(in3, LOW);
  digitalWrite(in4, LOW);

  // Set initial PWM duty cycle to 0 (motors off)
  ledcWrite(enA, 0);
  ledcWrite(enB, 0);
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
  pinMode(in1, OUTPUT);
  pinMode(in2, OUTPUT);
  pinMode(in3, OUTPUT);
  pinMode(in4, OUTPUT);
  
  // 設定 PWM
  ledcSetup(enA, freq, resolution);
  ledcAttachPin(enA, pwmChannelA);
  ledcSetup(enB, freq, resolution);
  ledcAttachPin(enB, pwmChannelB);
  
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