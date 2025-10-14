// lib_deps=
//     d03n3rfr1tz3/HC-SR04@^1.1.3
//     smougenot/TM1637

#include <Arduino.h>
#include <TM1637Display.h>
#include <HCSR04.h>

byte triggerPin = 17;
byte echoPin = 16;
byte PIN_CLK = 19;
byte PIN_DIO = 18;
TM1637Display display(PIN_CLK, PIN_DIO);

// L298N 引腳定義（維持不變）
// Motor A connections
int in1 = 10;  // IN1 pin
int in2 = 9;   // IN2 pin

// Motor B connections
int in3 = 25;  // IN3 pin
int in4 = 33;  // IN4 pin

// PWM 設定
const int freq = 2500;      // PWM 頻率 3KHz
const int pwmChannelA = 0;  // PWM 通道 A
const int pwmChannelB = 1;  // PWM 通道 B
const int resolution = 8;   // 8-bit 解析度 (0-255)

// --- 共用：以兩個方向腳(inX, inY) + 指定通道，輸出含方向的 PWM ---
inline int clampDuty(int duty) {
  if (duty < 0) duty = 0;
  if (duty > 255) duty = 255;
  return duty;
}

void driveMotor(int pinFwd, int pinRev, int channel, int speed) {
  // speed: -255 ~ 255。>0 正轉、<0 反轉、=0 停止。
  int duty = clampDuty(abs(speed));

  // 先確保兩腳都不掛在 LEDC，避免切換方向時殘留
  ledcDetachPin(pinFwd);
  ledcDetachPin(pinRev);

  if (speed > 0) {
    // 正轉：反向腳 LOW，正向腳 PWM
    digitalWrite(pinRev, LOW);
    pinMode(pinRev, OUTPUT);

    pinMode(pinFwd, OUTPUT);
    ledcAttachPin(pinFwd, channel);
    ledcWrite(channel, duty);
  } else if (speed < 0) {
    // 反轉：正向腳 LOW，反向腳 PWM
    digitalWrite(pinFwd, LOW);
    pinMode(pinFwd, OUTPUT);

    pinMode(pinRev, OUTPUT);
    ledcAttachPin(pinRev, channel);
    ledcWrite(channel, duty);
  } else {
    // 停止：兩腳皆 LOW
    pinMode(pinFwd, OUTPUT);
    pinMode(pinRev, OUTPUT);
    digitalWrite(pinFwd, LOW);
    digitalWrite(pinRev, LOW);
  }
}

// 馬達A控制函數（含 PWM）
void motorA(int speed) {
  driveMotor(in1, in2, pwmChannelA, speed);
}

// 馬達B控制函數（含 PWM）
void motorB(int speed) {
  driveMotor(in3, in4, pwmChannelB, speed);
}

// 停止所有馬達
void stopMotors() {
  // 關閉 PWM 並拉低
  ledcDetachPin(in1);
  ledcDetachPin(in2);
  ledcDetachPin(in3);
  ledcDetachPin(in4);

  pinMode(in1, OUTPUT); digitalWrite(in1, LOW);
  pinMode(in2, OUTPUT); digitalWrite(in2, LOW);
  pinMode(in3, OUTPUT); digitalWrite(in3, LOW);
  pinMode(in4, OUTPUT); digitalWrite(in4, LOW);

  Serial.println("馬達停止");
}

// 前進
void moveForward(int speed) {
  // speed 建議 0~255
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

// 左轉（左輪退、右輪進）
void turnLeft(int speed) {
  motorA(-speed);
  motorB(speed);
  Serial.printf("左轉，速度: %d\n", speed);
}

// 右轉（左輪進、右輪退）
void turnRight(int speed) {
  motorA(speed);
  motorB(-speed);
  Serial.printf("右轉，速度: %d\n", speed);
}

void setup() {
  Serial.begin(115200);
  Serial.println("ESP32 L298N 馬達控制初始化...");

  // 超音波、顯示器
  HCSR04.begin(triggerPin, echoPin);
  display.setBrightness(0x09);   // 亮度

  // 方向腳先設輸出並拉低，避免上電亂轉
  pinMode(in1, OUTPUT); digitalWrite(in1, LOW);
  pinMode(in2, OUTPUT); digitalWrite(in2, LOW);
  pinMode(in3, OUTPUT); digitalWrite(in3, LOW);
  pinMode(in4, OUTPUT); digitalWrite(in4, LOW);

  // LEDC 通道設定（先只設定通道，不先 attach 腳位）
  ledcSetup(pwmChannelA, freq, resolution);
  ledcSetup(pwmChannelB, freq, resolution);
  ledcWrite(pwmChannelA, 0);
  ledcWrite(pwmChannelB, 0);

  // 初始化：停止馬達
  stopMotors();

  Serial.println("初始化完成！");
}

void loop() {
  double* distances = HCSR04.measureDistanceCm();
  double dist = distances[0];
  Serial.print(distances[0]);
  Serial.println(" cm");
  display.showNumberDec(int(distances[0]));

  Serial.println("自動");
  if (dist > 0 && dist < 50) {
    // 偵測到障礙物，小於 50 cm
    Serial.println("障礙物! 減速左轉");
    turnLeft(100);   // 左轉，速度降低 (0~255)
    delay(250);      // 左轉一段時間
  } else {
    // 沒障礙物，持續前進
    moveForward(150);
    delay(250);
  }


}
