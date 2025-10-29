// lib_deps=
//     d03n3rfr1tz3/HC-SR04@^1.1.3
//     smougenot/TM1637
//     dlloydev/ESP32 ESP32S2 AnalogWrite@^5.0.2


#include <Arduino.h>
#include <TM1637Display.h>
#include <HCSR04.h>
#include <Servo.h>

Servo myservo = Servo();
const int servoPin = 9;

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
 int dist=int(distances[0]);
 display.showNumberDec(dist);
 if(dist>0 && dist<30)
 {
    for (int pos = 0; pos <= 180; pos++) {  // go from 0-180 degrees
    myservo.write(servoPin, pos);        // set the servo position (degrees)
    delay(5);
  }
  for (int pos = 180; pos >= 0; pos--) {  // go from 180-0 degrees
    myservo.write(servoPin, pos);        // set the servo position (degrees)
    delay(5);
  }
 }
 delay(1000);
}