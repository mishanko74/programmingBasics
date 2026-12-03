/*
 Course: Programming Basics
 Assignment: Assignment 2 – Car Exit Gate System
 Date: 1.12.2026
 Group number: Group 2
 Student names: Stanislav Šebesta, Michal Žažo
 Class: EEL1V.IA
*/

#include <Arduino.h>

// consts

// I/O pins
const int SAFETYLOOP1PIN = 9;
const int SAFETYLOOP2PIN = 8;
const int REDLIGHTPIN = 4;
const int GREENLIGHTPIN = 5;

// states
const int UNKNOWN = 0; // initial state
const int CAR_DETECTED = 1; // safety loop detects a car
const int CAR_PASSED = 2; // safety loop no longer detects a car

const int GATE_OPENING = 3; // gate is opening
const int GATE_OPEN = 4; // gate is fully opened
const int GATE_CLOSING = 5; // gate is closing
const int GATE_CLOSED = 6; // gate is fully closed

// variables

int safetyLoop1State = UNKNOWN;
int safetyLoop2State = UNKNOWN;
int gateState = GATE_CLOSED;
int prevSafetyLoop1Level = HIGH;
int prevSafetyLoop2Level = HIGH;
bool userOpening = false; // state of user opening the gate through cmd

// function declarations

void trafficLight(bool); // green (=true) or red (=false) light
void readState(); // reads both safety loops
int loopHandler(int, int, int, int); // edge detection and debouncing for reading loops
void closeGate(); // gate closing logic
void gateHandler(); // gate logic
String readUserCommand(); // accumulating chars until \n
void handleUserCommand(String); // user command logic

void setup() {

  Serial.begin(9600);

  pinMode(SAFETYLOOP1PIN, INPUT_PULLUP); //konfiguracia pinov
  pinMode(SAFETYLOOP2PIN, INPUT_PULLUP);
  pinMode(REDLIGHTPIN, OUTPUT);
  pinMode(GREENLIGHTPIN, OUTPUT);
}
void loop() {

  if (gateState == GATE_OPEN) { // ak je brana otvorena svieti na zeleno, inak na cerveno
    trafficLight(true);
  }else{
    trafficLight(false);
  }
  
  String userCommand = readUserCommand(); // cita user command pouzitim funkcie readUserCommand
  if (userCommand.length() > 0) { // ak je command dlhsi ako 1 
    handleUserCommand(userCommand); // handluje command
  }

  readState(); // vola funkciu na precitanie stavov oboch loopov

  gateHandler(); // vola funkciu na handling spravania brany

}

// function definitions
// kratke vysvetlenie co robia funkcie uz je hore aj po anglicky

void trafficLight(bool setLight) {
  digitalWrite(GREENLIGHTPIN, setLight); //if true (true cize zapne svetlo)
  digitalWrite(REDLIGHTPIN, !setLight); //if false (not false = true, cize zapne svetlo)
}

 // basically co robi toto je ze to precita stavy a updatne previous stavy jednotlivych loops pomocou loopHandler
void readState() {
  int safetyLoop1Level = digitalRead(SAFETYLOOP1PIN);
  safetyLoop1State = loopHandler(safetyLoop1Level, prevSafetyLoop1Level, safetyLoop1State, 1);
  prevSafetyLoop1Level = safetyLoop1Level;

  int safetyLoop2Level = digitalRead(SAFETYLOOP2PIN);
  safetyLoop2State = loopHandler(safetyLoop2Level, prevSafetyLoop2Level, safetyLoop2State, 2);
  prevSafetyLoop2Level = safetyLoop2Level;
}

// edge detect + debounce logika ako vysvetlene na hodine
int loopHandler(int safetyLoopLevel, int prevSafetyLoopLevel, int currentState, int loop) {
  int newState = currentState; // newState sa používa aby to mohlo spraviť pre obe slučky, inak by sa mohli navzajom prepisat
  static unsigned long btnTime[2] = {0, 0}; // array s 2 elementmi aby sme odlisili debounce timing pre loop 1 a 2
  if ((safetyLoopLevel != prevSafetyLoopLevel) && (millis() - btnTime[loop-1] >= 40UL)) { // edge detect + debounce podmienka
    if (safetyLoopLevel == LOW) { // tlacitko stlacene
      newState = CAR_DETECTED;
      Serial.print("Loop");
      Serial.print(loop);
      Serial.println(": car detected");
    } else { // tlacitko pustene
      newState = CAR_PASSED;
      Serial.print("Loop");
      Serial.print(loop);
      Serial.println(": car passed");
    }
    btnTime[loop-1] = millis(); // updatne cas pre debouncing logiku
  }

  return newState; // vrati state loopu
}

// logika na zatvaranie brany s millis aby to bolo presne 4s a aby to nepauzlo program
void closeGate() {
  static bool isClosing = false;
  static unsigned long startTime = 0;

  if (!isClosing) { //ak zatvaranie nezacalo, zacne, inak by to prepisovalo starttime zakazdym
    gateState = GATE_CLOSING;
    startTime = millis();
    isClosing = true;
    Serial.println("gate closing, 4s");
  }

  if (millis() - startTime >= 4000UL) { //ked prejdu 4s, brana sa zavrie
    gateState = GATE_CLOSED;
    isClosing = false;
    Serial.println("gate closed");
  }
}

void gateHandler() {

  static unsigned long openStartTime = 0; // premenna co uklada kedy sa zacala otvarat brana

  // podmienka pre otvaranie brany, zacne pocitat 4s
  if ((gateState == GATE_CLOSED) && (safetyLoop1State == CAR_DETECTED) && (safetyLoop2State != CAR_DETECTED)) {
    gateState = GATE_OPENING;
    userOpening = false;
    openStartTime = millis();
    Serial.println("gate opening, 4s");
  }
  // toto je len na to ked to zacneme otvarat cez command aby sa zacali pocitat 4 sekundy tiez
  if (gateState == GATE_OPENING) {
    if (openStartTime == 0) {
      openStartTime = millis();
    }

    // kontroluje či ubehli 4 sekundy - brana sa ide otvorit
    if ((millis() - openStartTime) >= 4000UL) {
      openStartTime = 0; // vynuluje timer na otvorenie brany

      if (userOpening) {  // vynuluje userOpening state
        userOpening = false;
        gateState = GATE_OPEN;
        Serial.println("gate open");
        
        // ak auto vycuvalo, brana sa zavrie
      } else if (((safetyLoop1State == CAR_PASSED) || (safetyLoop1State == UNKNOWN)) && ((safetyLoop2State == CAR_PASSED) || (safetyLoop2State == UNKNOWN))) {
        closeGate();
        
        // defaultna funkcia pri normalnom otvoreni brany
      } else {
        safetyLoop2State = CAR_DETECTED;
        Serial.println("Loop2: car detected");
        gateState = GATE_OPEN;
        Serial.println("gate open");
      }
    }
    // ak auto preslo, triggerne closegate
  } else if ((safetyLoop2State == CAR_PASSED) && (gateState == GATE_OPEN)) {
    closeGate();
  }

  // ak sa brana zatvara, triggerne closegate kvoli casovani 4s v closegate
  if (gateState == GATE_CLOSING) {
    closeGate();
  }
}

// citanie commandu, cita vsetko po enter aj ked ubehne delay serial.readu, pridava to do commandu az po 'enter'
String readUserCommand() {
  static String addChar = "";

  while (Serial.available() > 0) {
    char c = Serial.read();
    if (c == '\n') { // ked nacita enter, oreze prikaz, da ho do lowercasu vynuluje "buffer" a returne ho
      addChar.trim();
      addChar.toLowerCase();
      String cmd = addChar;
      addChar = "";
      return cmd;
    }
    if (c != '\r') { // ked to da na dalsi riadok, nic si z toho nerobi a pokracuje citat cmd
      addChar += c;
    }
  }

  return ""; // ak neprecital cmd po 'enter' returne nic
}

// handlovanie commandov
void handleUserCommand(String userCommand) {

  if (userCommand == "open") { // moznosti pre open
    if (gateState == GATE_OPEN) {
      Serial.println("gate is already opened"); // ak je uz otvorene

    } else if (gateState == GATE_OPENING) {
      Serial.println("gate is already opening"); // ak sa uz otvara
      
    } else {
      gateState = GATE_OPENING;
      userOpening = true; // updatne useropening state
      Serial.println("gate opening, 4s"); // jedine kedy sa nieco deje
    }
  } else if (userCommand == "close") { // moznosti pre close
    
    if (safetyLoop1State == CAR_DETECTED || safetyLoop2State == CAR_DETECTED) {
      Serial.println("error: car on safety loop"); // ak su auta na loopoch tak nic

    } else if (gateState == GATE_CLOSED) {
      Serial.println("error: gate is already closed"); // ak je zavreta tak nic

    } else {
      gateState = GATE_CLOSING; // jedina valid moznost
    }
  } else {
    Serial.println("error: unknown command"); // ak je zadany iny cmd ako 'open' alebo 'close'
  }
}