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

int speed_diff = 15;

// ---------------- PWM 與控制參數（可調） ----------------
const int PWM_BASE_FREQ = 24000;   // 建議 22k~26k 找最安靜點
const int resolution    = 8;       // 8-bit (0~255)
const int pwmChannelA   = 0;       // PWM 通道 A
const int pwmChannelB   = 1;       // PWM 通道 B

const int MIN_DUTY      = 50;      // 最小占空比門檻(~20%)，低於就當 0
const int RAMP_STEP     = 8;       // 每步 duty 變化量
const int RAMP_DELAY_MS = 8;       // 每步延遲(ms) — 速度/平順折衷

// 選配：頻率微抖動（把尖銳音能量攤平；如不需要可保持 false）
const bool ENABLE_SPREAD_SPECTRUM = false;
const int  SS_DEV_PERCENT = 3;     // ±3% 抖動
const unsigned long SS_PERIOD_MS = 200; // 每 200ms 微調一次頻率
// ----------------------------------------------------

// 內部狀態：記錄目前指令速度（用於 ramp）
int currentSpeedA = 0; // -255..255
int currentSpeedB = 0;

// 時序：給 spread-spectrum 用
unsigned long lastSSMillis = 0;
int currentFreq = PWM_BASE_FREQ;

// --- 小工具：夾範圍 ---
inline int clamp(int v, int lo, int hi) {
  if (v < lo) return lo;
  if (v > hi) return hi;
  return v;
}

// 設兩個通道的 PWM 參數；維持當前 duty
void setPwmFreqAll(int hz) {
  hz = max(1000, hz); // 防呆
  int dutyA = ledcRead(pwmChannelA);
  int dutyB = ledcRead(pwmChannelB);
  ledcSetup(pwmChannelA, hz, resolution);
  ledcSetup(pwmChannelB, hz, resolution);
  ledcWrite(pwmChannelA, dutyA);
  ledcWrite(pwmChannelB, dutyB);
  currentFreq = hz;
}

// Spread-Spectrum：每隔一段時間在 ±SS_DEV_PERCENT% 內微調頻率
void maybeSpreadSpectrum() {
  if (!ENABLE_SPREAD_SPECTRUM) return;
  unsigned long now = millis();
  if (now - lastSSMillis >= SS_PERIOD_MS) {
    lastSSMillis = now;
    int dev = (PWM_BASE_FREQ * SS_DEV_PERCENT) / 100;
    int t = (now / SS_PERIOD_MS) % 7; // 簡單循環序列
    static const int seq[] = {-3,-2,-1,0,1,2,3}; // %
    int next = PWM_BASE_FREQ + (PWM_BASE_FREQ * seq[t]) / 100;
    next = clamp(next, PWM_BASE_FREQ - dev, PWM_BASE_FREQ + dev);
    if (next != currentFreq) setPwmFreqAll(next);
  }
}

// duty 門檻：避免在低占空比區間發出嗡鳴
inline int applyMinDuty(int duty) {
  if (duty == 0) return 0;
  if (duty < MIN_DUTY) return 0; // 直接視為 0（也可改成 MIN_DUTY 起跳）
  return duty;
}

// --- 低層驅動：用兩個方向腳(inX,inY) + 指定通道輸出含方向的 PWM ---
void driveMotor(int pinFwd, int pinRev, int channel, int speed) {
  // speed: -255 ~ 255。>0 正轉、<0 反轉、=0 停止。
  int duty = clamp(abs(speed), 0, 255);
  duty = applyMinDuty(duty);

  // 先確保兩腳不在 LEDC（避免切換方向殘留）
  ledcDetachPin(pinFwd);
  ledcDetachPin(pinRev);

  if (speed > 0 && duty > 0) {
    // 正轉：反向腳 LOW，正向腳 PWM
    pinMode(pinRev, OUTPUT);
    digitalWrite(pinRev, LOW);

    pinMode(pinFwd, OUTPUT);
    ledcAttachPin(pinFwd, channel);
    ledcWrite(channel, duty);
  } else if (speed < 0 && duty > 0) {
    // 反轉：正向腳 LOW，反向腳 PWM
    pinMode(pinFwd, OUTPUT);
    digitalWrite(pinFwd, LOW);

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

// --- 柔性啟停（ramp）控制：將 currentSpeed 緩步逼近 target ---
void rampMotorA(int target) {
  target = clamp(target, -255, 255);
  // 若方向要改變，會先穿越 0，降低機械敲擊與噪音
  while (currentSpeedA != target) {
    if (target == 0) {
      // 收車：步步靠 0
      if (currentSpeedA > 0) currentSpeedA = max(0, currentSpeedA - RAMP_STEP);
      else                    currentSpeedA = min(0, currentSpeedA + RAMP_STEP);
    } else if ((currentSpeedA > 0 && target < 0) || (currentSpeedA < 0 && target > 0)) {
      // 反向前先回 0
      if (currentSpeedA > 0) currentSpeedA = max(0, currentSpeedA - RAMP_STEP);
      else                    currentSpeedA = min(0, currentSpeedA + RAMP_STEP);
    } else {
      // 同向加減速
      if (currentSpeedA < target) currentSpeedA = min(target, currentSpeedA + RAMP_STEP);
      else                        currentSpeedA = max(target, currentSpeedA - RAMP_STEP);
    }
    driveMotor(in1, in2, pwmChannelA, currentSpeedA);
    delay(RAMP_DELAY_MS);
  }
}

void rampMotorB(int target) {
  target = clamp(target, -255, 255);
  while (currentSpeedB != target) {
    if (target == 0) {
      if (currentSpeedB > 0) currentSpeedB = max(0, currentSpeedB - RAMP_STEP);
      else                    currentSpeedB = min(0, currentSpeedB + RAMP_STEP);
    } else if ((currentSpeedB > 0 && target < 0) || (currentSpeedB < 0 && target > 0)) {
      if (currentSpeedB > 0) currentSpeedB = max(0, currentSpeedB - RAMP_STEP);
      else                    currentSpeedB = min(0, currentSpeedB + RAMP_STEP);
    } else {
      if (currentSpeedB < target) currentSpeedB = min(target, currentSpeedB + RAMP_STEP);
      else                        currentSpeedB = max(target, currentSpeedB - RAMP_STEP);
    }
    driveMotor(in3, in4, pwmChannelB, currentSpeedB);
    delay(RAMP_DELAY_MS);
  }
}

// 這兩個包一層：外部呼叫 motorA/motorB 還是同樣介面，但內部走 ramp
void motorA(int speed) {
  rampMotorA(speed+speed_diff);
}

void motorB(int speed) {
  rampMotorB(speed);
}

// 停止所有馬達（會走 ramp 回 0）
void stopMotors() {
  motorA(0);
  motorB(0);

  // 保險：確保 detach 與拉低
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

// 前進 / 後退 / 左轉 / 右轉（介面不變）
void moveForward(int speed) {
  speed = clamp(speed, 0, 255);
  motorA(speed);
  motorB(speed);
  Serial.printf("前進，速度: %d\n", speed);
}

void moveBackward(int speed) {
  speed = clamp(speed, 0, 255);
  motorA(-speed);
  motorB(-speed);
  Serial.printf("後退，速度: %d\n", speed);
}

void turnLeft(int speed) {
  speed = clamp(speed, 0, 255);
  motorA(-speed);
  motorB(speed);
  Serial.printf("左轉，速度: %d\n", speed);
}

void turnRight(int speed) {
  speed = clamp(speed, 0, 255);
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

  // LEDC 通道設定
  ledcSetup(pwmChannelA, PWM_BASE_FREQ, resolution);
  ledcSetup(pwmChannelB, PWM_BASE_FREQ, resolution);
  ledcWrite(pwmChannelA, 0);
  ledcWrite(pwmChannelB, 0);

  // 初始化當前速度
  currentSpeedA = 0;
  currentSpeedB = 0;

  // 初始化：停止馬達
  stopMotors();

  Serial.println("初始化完成！");
}

void loop() {
  maybeSpreadSpectrum(); // 如未啟用，這行會是 no-op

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
    delay(100);      // 左轉一段時間
  } else {
    // 沒障礙物，持續前進
    moveForward(150);
    delay(100);
  }

  // // 測試程序（需要時解開）
  // Serial.println("\n=== 開始測試 ===");
  // moveForward(150); delay(2000);
  // stopMotors();     delay(1000);
  // moveBackward(150);delay(2000);
  // stopMotors();     delay(1000);
  // turnLeft(150);    delay(1000);
  // stopMotors();     delay(1000);
  // turnRight(150);   delay(1000);
  // stopMotors();     delay(3000);
}
