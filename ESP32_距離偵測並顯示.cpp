//lib_deps=
//    d03n3rfr1tz3/HC-SR04@^1.1.3
//    smougenot/TM1637

#include <Arduino.h>
#include <TM1637Display.h>
#include <HCSR04.h>

byte triggerPin = 17;
byte echoPin = 16;
byte PIN_CLK = 19;
byte PIN_DIO = 18;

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
