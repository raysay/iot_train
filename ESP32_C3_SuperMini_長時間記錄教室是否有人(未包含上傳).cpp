#include <Arduino.h>

#define PIN_SR   0   // SR-501 OUT 腳
#define PIN_RED  3   // 紅LED：偵測到
#define PIN_BLUE 2   // 藍LED：未偵測

// 取樣與上傳週期
const unsigned long SAMPLE_INTERVAL_MS = 1000UL;            // 每秒結算一次
const unsigned long REPORT_INTERVAL_MS = 5UL * 60UL * 1000UL; // 每 5 分鐘上傳

// 可選：為了降低雜訊，做一次「次秒級」多點取樣的參數
const int SUBSAMPLES = 5;        // 一秒內讀 5 次
const int SUBSAMPLE_GAP_MS = 10; // 每次間隔 10ms
const int SUBSAMPLE_NEED_HIGH = 3; // 至少 3/5 次為 HIGH 才算「這一秒有人」

// 統計計數
uint32_t detected_seconds = 0;   // 這 5 分鐘內「有人」的秒數
uint32_t none_seconds = 0;       // 這 5 分鐘內「無人」的秒數

// 計時用
unsigned long lastSampleTs = 0;
unsigned long lastReportTs = 0;

// 顯示狀態
void showStatus(bool hasPerson) {
  if (hasPerson) {
    digitalWrite(PIN_RED, HIGH);
    digitalWrite(PIN_BLUE, LOW);
  } else {
    digitalWrite(PIN_RED, LOW);
    digitalWrite(PIN_BLUE, HIGH);
  }
}

// （樣板）上傳統計到後端 —— 你之後把實作填進來
void sendReport(uint32_t detected, uint32_t none) {
  // TODO: 這裡改成你實際的上傳程式（HTTP/MQTT/序列埠等）
  // 範例：Serial 印出做為占位
  Serial.print("[UPLOAD] 5分鐘統計 -> detected=");
  Serial.print(detected);
  Serial.print(", none=");
  Serial.println(none);
}

// 一秒的結算：回傳這一秒是否判定為「有人」
bool evaluateOneSecond() {
  int highCount = 0;
  for (int i = 0; i < SUBSAMPLES; ++i) {
    if (digitalRead(PIN_SR) == HIGH) highCount++;
    delay(SUBSAMPLE_GAP_MS);
  }
  return (highCount >= SUBSAMPLE_NEED_HIGH);
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_SR, INPUT);
  pinMode(PIN_RED, OUTPUT);
  pinMode(PIN_BLUE, OUTPUT);

  showStatus(false);
  lastSampleTs = millis();
  lastReportTs = millis();

  Serial.println("Motion monitor started: 1s sampling, 5min reporting.");
}

void loop() {
  unsigned long now = millis();

  // 1) 每秒結算一次
  if (now - lastSampleTs >= SAMPLE_INTERVAL_MS) {
    lastSampleTs += SAMPLE_INTERVAL_MS; // 避免抖動累積

    bool hasPerson = evaluateOneSecond();  // 這一秒的結果
    showStatus(hasPerson);

    if (hasPerson) {
      detected_seconds++;
      Serial.println("1s result: Detected");
    } else {
      none_seconds++;
      Serial.println("1s result: None");
    }
  }

  // 2) 每 5 分鐘上傳一次統計
  if (now - lastReportTs >= REPORT_INTERVAL_MS) {
    lastReportTs += REPORT_INTERVAL_MS;

    // 上傳統計
    sendReport(detected_seconds, none_seconds);

    // 重置統計，開始下一個 5 分鐘
    detected_seconds = 0;
    none_seconds = 0;
  }

  // 無阻塞待機
  //（evaluateOneSecond 已有很短的 delay，loop 其他時間保持即時）
}
