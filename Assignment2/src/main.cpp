/*
 Course: Programming Basics
 Assignment: Assignment 2 – Car Exit Gate System
 Date: 1.12.2026
 Group number: Group 2
 Student names: Stanislav Šebesta, Michal Žažo
 Class: EEL1V.IA
*/

#include <Arduino.h>

//
// Constants
//

// I/O pins
const int SAFETYLOOP1PIN = 9;
const int SAFETYLOOP2PIN = 8;
const int REDLIGHTPIN = 4;
const int GREENLIGHTPIN = 5;

// The following constants can be useful to keep track of states
const int UNKNOWN = 0; // Initial state.
const int CAR_DETECTED = 1; // Safety loop detects a car
const int CAR_PASSED = 2; // Safety loop no longer detects a car

const int GATE_OPENING = 3; // Gate is opening
const int GATE_OPEN = 4; // Gate is fully open
const int GATE_CLOSING = 5; // Gate is closing
const int GATE_CLOSED = 6; // Gate is fully closed

const int ERROR = 10; // Some error occurred (optional)
/* You can add more constants. */

//
// Variables
//

int safetyLoop1State = UNKNOWN; // Useful to keep track of state, see constants above.
int safetyLoop2State = UNKNOWN; // Useful to keep track of state, see constants above.
int gateState = GATE_CLOSED; // Useful to keep track of state, see constants above.
int prevSafetyLoop1Level = HIGH;
int prevSafetyLoop2Level = HIGH;
/* You can add more global variables. */

//
// Functions
//

void trafficLight(bool);

void setup() {

  Serial.begin(9600);

  pinMode(SAFETYLOOP1PIN, INPUT_PULLUP);
  pinMode(SAFETYLOOP2PIN, INPUT_PULLUP);
  pinMode(REDLIGHTPIN, OUTPUT);
  pinMode(GREENLIGHTPIN, OUTPUT);
}
void loop() {

  if(gateState == GATE_CLOSED){
    trafficLight(false); //true == green light, false == red light
  }else if (gateState == GATE_OPEN){
    trafficLight(true);
  }

  // Read both safety loops.
  int safetyLoop1Level = digitalRead(SAFETYLOOP1PIN);

  // Safety loop handler (in front of the gate)
  if (safetyLoop1Level != prevSafetyLoop1Level) { //edge detect + no bounce

    if (safetyLoop1Level == LOW) {
      safetyLoop1State = CAR_DETECTED; // car stops on the safety loop.
      Serial.println("Loop1: car detected");
    } else {
      safetyLoop1State = CAR_PASSED; // car drives through and passes the safety loop.
      Serial.println("Loop1: car passed");
    }

    delay(40);
    prevSafetyLoop1Level = safetyLoop1Level;
    }

  int safetyLoop2Level = digitalRead(SAFETYLOOP2PIN);

  if (safetyLoop2Level != prevSafetyLoop2Level){ //edge detect + no bounce

    if(safetyLoop2Level == LOW){
      safetyLoop2State = CAR_DETECTED;
      Serial.println("Loop2: car detected");
    }else{
      safetyLoop2State = CAR_PASSED;
      Serial.println("Loop2: car passed");
    }
    delay(40);
    prevSafetyLoop2Level = safetyLoop2Level;
  }

  if((gateState == GATE_CLOSED) && (safetyLoop1State == CAR_DETECTED) && (safetyLoop2State == CAR_PASSED)){

    gateState = GATE_OPENING;
    Serial.println("gate opening, 4s");
    delay(4000);
    safetyLoop2State = CAR_DETECTED;
    Serial.println("Loop2: car detected");

    gateState = GATE_OPEN;
    Serial.println("gate open");


  } else if ((safetyLoop2State == CAR_PASSED) && (gateState == GATE_OPEN)){

    gateState = GATE_CLOSING;
    Serial.println("gate closing, 4s");
    delay(4000);

    gateState = GATE_CLOSED;
    Serial.println("gate closed");

  }

  // Safety loop handler (behind the gate)
  /* ... */
  /* TIPS:
  Use the variables safetyLoop1State, safetyLoop1State, gateState in conditions to
  decide if the gate must be opened or closed, and if the traffic light must to be turned on green
  or red. Avoid spamming the output pins.

  The variables safetyLoop1State and safetyLoop2State hold the “state” of the safety loops, namely
  it can hold the values UNKNOWN, CAR_DETECTED and CAR_PASSED. What do these values mean in the
  system?
  Use compositional or nested if-then or if-then-else constructs. E.g.:
  if (((safetyLoop1State == …) && (safetyLoop2State == …) && ((gateState == …)) {
  ...
  }
  */
  /* ... */

}

void trafficLight(bool setLight){
  digitalWrite(GREENLIGHTPIN, setLight);
  digitalWrite(REDLIGHTPIN, !setLight);
}