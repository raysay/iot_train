#include <Arduino.h>
#include <TM1637Display.h>
#include <HCSR04.h>

byte triggerPin = 5;
byte echoPin = 6;
byte PIN_CLK = 7;
byte PIN_DIO = 8;

TM1637Display display(PIN_CLK, PIN_DIO);

void setup() { 
 Serial.begin(9600);
 HCSR04.begin(triggerPin, echoPin);
 display.setBrightness(0x09);  //亮度
}

void loop() { 
 double* distances = HCSR04.measureDistanceCm();
 Serial.print(distances[0]);
 Serial.println(" cm");
 display.showNumberDec(int(distances[0]));
 delay(1000);
}