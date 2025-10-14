//lib_deps=
//    d03n3rfr1tz3/HC-SR04@^1.1.3
//    smougenot/TM1637
//    bblanchon/ArduinoJson@^7.4.2

#include <Arduino.h>
#include <TM1637Display.h>
#include <HCSR04.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>


byte triggerPin = 17;
byte echoPin = 16;
byte PIN_CLK = 19;
byte PIN_DIO = 18;
TM1637Display display(PIN_CLK, PIN_DIO);

const char* ssid = "WIFI帳號";
const char* password = "wifi密碼";
const char* serverUrl = "https://discordapp.com/api/webhooks/1417053739038281728/vs7rxTZ9csBiVoHjNhEnnDJ_e90dgFbSOBUwobNwkHz1jvaelBnmIyORqhJoRXUqxYXc";

void setup() { 
  Serial.begin(9600);
  HCSR04.begin(triggerPin, echoPin);
  display.setBrightness(0x09);   //亮度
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
int count=0;

void loop() { 
  double* distances = HCSR04.measureDistanceCm();
  Serial.print(distances[0]);
  Serial.println(" cm");
  display.showNumberDec(int(distances[0]));
  delay(1000);
  
  if(count%60==0)
    if (WiFi.status() == WL_CONNECTED) {
      HTTPClient http;
      http.begin(serverUrl); // 設定目標網址
      http.addHeader("Content-Type", "application/json"); // 設定 header
      String message="距離是"+String(distances[0]);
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
   count++;

}

