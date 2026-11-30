#include <Arduino.h>

int highTime = 50;
int lowTime = 950;
bool blink = 0;
const int LED = 7; //pin 7 for yellow on shield, LED_BUILTIN for just arduino

void setup() {
  Serial.begin(9600);
  Serial.setTimeout(30000);
  pinMode(LED, OUTPUT);
  Serial.print("Enter command:");
}

void loop() {

  if (Serial.available()) {
    String line;
    line = Serial.readStringUntil('\n');
    line.toLowerCase();
    static int freq = 1;

    if (line == "trigger") {
      blink = 1;
      Serial.println("OK"); 
    } else if ((line == "off") || (line == "0")) {
      blink = 0;
      Serial.println("OK"); 
    } else {
      if ((line.toInt()<=20) && (line.toInt()>=1)) {
        freq = line.toInt();
        lowTime = 950/freq;
        highTime = 1000/freq - lowTime;
        Serial.println("OK"); 
      } else if((line.toInt() == 0) && !line.startsWith("0")) {
          Serial.println("ERROR");
      } else{
        Serial.println("NOK");
      }
    
    }
    Serial.print("Enter command: ");
  }

  if (blink){
    digitalWrite(LED, 1);
    delay(highTime);
    digitalWrite(LED, 0);
    delay(lowTime);
  }

}