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
int safetyLoopState = UNKNOWN;
int gateState = GATE_CLOSED; // Useful to keep track of state, see constants above.
int prevSafetyLoop1Level = HIGH;
int prevSafetyLoop2Level = HIGH;
/* You can add more global variables. */

//
// Functions
//

void trafficLight(bool);
void closeGate();
void readState();
int loopHandler(int, int, int, int);

void setup() {

  Serial.begin(9600);
  /*
  Serial.setTimeout(30000);
  Serial.println("Enter command: ");
  */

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
  
  /*
  static String userCommand = "unknown";
  userCommand = Serial.readStringUntil('\n');
  */

  // Read both safety loops.
  readState();

  if((gateState == GATE_CLOSED) && (safetyLoop1State == CAR_DETECTED) && (safetyLoop2State == CAR_PASSED)){

    gateState = GATE_OPENING;
    Serial.println("gate opening, 4s");
    delay(2000);
    readState();
    delay(2000);

    if(((safetyLoop1State == CAR_PASSED) || (safetyLoop1State == UNKNOWN)) && ((safetyLoop2State == CAR_PASSED) || (safetyLoop2State == UNKNOWN))){
      closeGate();

    }else{
      safetyLoop2State = CAR_DETECTED;
      Serial.println("Loop2: car detected");

      gateState = GATE_OPEN;
      Serial.println("gate open");
    }

  } else if ((safetyLoop2State == CAR_PASSED) && (gateState == GATE_OPEN)){

    closeGate();

  }

}

void trafficLight(bool setLight){
  digitalWrite(GREENLIGHTPIN, setLight);
  digitalWrite(REDLIGHTPIN, !setLight);
}

void closeGate(){
  gateState = GATE_CLOSING;
  Serial.println("gate closing, 4s");
  delay(4000);

  gateState = GATE_CLOSED;
  Serial.println("gate closed");
}

void readState() {
  int safetyLoop1Level = digitalRead(SAFETYLOOP1PIN);
  safetyLoop1State = loopHandler(safetyLoop1Level, prevSafetyLoop1Level, safetyLoop1State, 1);
  prevSafetyLoop1Level = safetyLoop1Level;

  int safetyLoop2Level = digitalRead(SAFETYLOOP2PIN);
  safetyLoop2State = loopHandler(safetyLoop2Level, prevSafetyLoop2Level, safetyLoop2State, 2);
  prevSafetyLoop2Level = safetyLoop2Level;
}

int loopHandler(int safetyLoopLevel, int prevSafetyLoopLevel, int currentState, int loop) {
  int newState = currentState;

  if (safetyLoopLevel != prevSafetyLoopLevel) { // edge detect + debounce
    if (safetyLoopLevel == LOW) {
      newState = CAR_DETECTED;
      Serial.print("Loop");
      Serial.print(loop);
      Serial.println(": car detected");
    } else {
      newState = CAR_PASSED;
      Serial.print("Loop");
      Serial.print(loop);
      Serial.println(": car passed");
    }
    delay(40);
  }

  return newState;
}