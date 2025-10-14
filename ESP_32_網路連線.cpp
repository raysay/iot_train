//lib_deps =
//    bblanchon/ArduinoJson@^7.4.2


#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>


const char* ssid = "你的wifi帳號";
const char* password = "你的wifi密碼";
const char* serverUrl = "https://discordapp.com/api/webhooks/1417053739038281728/vs7rxTZ9csBiVoHjNhEnnDJ_e90dgFbSOBUwobNwkHz1jvaelBnmIyORqhJoRXUqxYXc";

void setup() {
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  WiFi.begin(ssid, password);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
  Serial.print("正在連線 WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi 已連線");
  Serial.println(WiFi.localIP());
}

void loop(){
    if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.begin(serverUrl); // 設定目標網址
    http.addHeader("Content-Type", "application/json"); // 設定 header
    String message="感測器的資料";
    // 要送出的 JSON 資料
    JsonDocument doc;
    doc["content"] = message;
    doc["username"] = "ESP32 感測器"; // 可選：自訂發送者名稱
    String payload;
    serializeJson(doc, payload);
    int httpResponseCode = http.POST(payload);
    http.end();
  }else {
    Serial.println("WiFi not connected");
  }
}
