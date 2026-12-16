#include <Arduino.h>
#include <DHT.h>
#include <GyverSegment.h>


// Constants

#define CLK 10
#define DIO 11
#define DHTTYPE DHT11
#define DHTPIN 12

const int LDR = A2;
const int KNOB = A0;

enum LEDs { RED = 4, GREEN = 5, BLUE = 6, YELLOW = 7 };

// Enumeration types

enum ButtonStates { PRESSED, RELEASED, NO_CHANGE };
enum ShowStates { TEMPERATURE, HUMIDITY, BRIGHTNESS };
enum BlindsStates {IDLE, UP, DOWN};

struct Button {
    const int PIN_NUMBER;
    bool lastRead;
    bool lastState;
    ButtonStates state;
    unsigned long lastTime;
};


// Variables

Button button = {9, HIGH, HIGH, NO_CHANGE, 0};
ShowStates showState = TEMPERATURE;
BlindsStates blindsState = IDLE;


// Rich Shield Objects

Disp1637_4 display(DIO, CLK);
DHT dht(DHTPIN, DHTTYPE);


// Function prototypes.

ButtonStates GetButtonState(); // reading state of button, debouncing
float ReadBrightnessSensor(); // averages readings from sensor to smooth out returned value
int ReadBrightnessKnob(); // maps knob input on custom brightness table which improves UX of the knob
void SetDisplayBrightness(int brightnessLevel); // changes brightness of the display only when value returned from knob changes
void UpdateDisplay(); // updates display based on state that should be shown
ShowStates ButtonHandler(); // cycles through states shown on display when button is pressed

void ShowTemperature(); // writes value from sensor to display
void ShowHumidity(); // writes value from sensor to display
void ShowBrightness(); //smooths down outputting value from sensor to display

void BlindsHandler(int brightness); //handling blinds based on brightness
void BlindsUp(); //LED ON for 5s (too dark)
void BlindsDown(); //LED blinks for 5s (too bright)


// Functions

void setup() {

  Serial.begin(9600);

  dht.begin();

  display.power(true);
  display.clear();

  display.brightness(ReadBrightnessKnob());

  pinMode(button.PIN_NUMBER, INPUT_PULLUP);
  pinMode(RED, OUTPUT);
  pinMode(GREEN, OUTPUT);
  pinMode(BLUE, OUTPUT);
  pinMode(YELLOW, OUTPUT);
}


void loop() {
  ButtonHandler();
  UpdateDisplay();

  int brightnessKnob = ReadBrightnessKnob();
  SetDisplayBrightness (brightnessKnob);

  BlindsHandler(int(ReadBrightnessSensor()));
}


ButtonStates GetButtonState() {
  bool reading = digitalRead(button.PIN_NUMBER);
    button.state = NO_CHANGE;

    if(reading != button.lastRead){
        button.lastTime = millis();
    }

    if (millis() - button.lastTime >= 40UL){

        if (reading != button.lastState){
            button.lastState = reading;

            if(reading == LOW){
                button.state = PRESSED;
            } else if(reading == HIGH){
                button.state = RELEASED;
            }
            
        }
    }
    button.lastRead = reading;
    return button.state;
}


float ReadBrightnessSensor() {
  const int MEASUREMENTS = 10;

  static int measurements[MEASUREMENTS] = {0};
  static size_t size = 0;
  static size_t index = 0;

  if (size < MEASUREMENTS) {
    size++;
  }

  int sample = analogRead(LDR);
  measurements[index] = sample;
  index = (index + 1) % size;

  int sum = 0;
  for (size_t i = 0; i < size; i++) {
    sum += measurements[i];
  }

  return float(sum) / size;
}

int ReadBrightnessKnob() {

  const int interval = 8; // analog knob deadband

  static int lastRead = - interval - 1;
  const int brightnessTable[] = {0,0, 1,1, 1,1, 2,2, 2,2, 3,3, 5,5, 7,7};
  static int index = 0;
  
  int currentRead = analogRead(KNOB);
  if(abs(currentRead - lastRead) >= interval){
    lastRead = currentRead;
    index = map (currentRead, 0, 1023, 0, sizeof(brightnessTable) / sizeof(brightnessTable[0]) - 1);
  }

  int brightness = brightnessTable[index];
return brightness;
}

void SetDisplayBrightness(int brightnessLevel) {
  static int prevBrigtnesslevel = -1;
  if(brightnessLevel != prevBrigtnesslevel){
    display.brightness(brightnessLevel);
    prevBrigtnesslevel = brightnessLevel;
    Serial.println(brightnessLevel);
  }
}


void UpdateDisplay() {

  display.clear();
  display.setCursor(0);

  switch(showState){

    case TEMPERATURE:
      ShowTemperature();
      break;

    case HUMIDITY:
      ShowHumidity();
      break;

    case BRIGHTNESS:
      ShowBrightness();
      break;
  }

  display.update();
}


ShowStates ButtonHandler() {

  GetButtonState();
  
  if(button.state == PRESSED){

    switch(showState){

      case TEMPERATURE:
        showState = HUMIDITY;
        break;

      case HUMIDITY:
        showState = BRIGHTNESS;
        break;

      case BRIGHTNESS:
        showState = TEMPERATURE;
        break;
    }
  }
  return showState;
}


void ShowTemperature(){ 
  digitalWrite(YELLOW, LOW);
  digitalWrite(GREEN, HIGH);
  float temperature = dht.readTemperature();
  display.print(temperature, 1);
}


void ShowHumidity(){
  digitalWrite(GREEN, LOW);
  digitalWrite(BLUE, HIGH);
  float humidity = dht.readHumidity();
  display.print(humidity, 1);
}


void ShowBrightness(){
  digitalWrite(BLUE, LOW);
  digitalWrite(YELLOW, HIGH);
  float currentLDR = ReadBrightnessSensor();
  static float brightness = currentLDR;
  static float lastBrightness = brightness;
  const float interval = 10;
  if (fabs(currentLDR - lastBrightness) >= interval){
    brightness = currentLDR;
    lastBrightness = brightness;
  }
  display.print(brightness, 1);
}


void BlindsHandler(int brightness) {
  const int lowThreshold = 100;
  const int highThreshold = 850;
  static unsigned long blindsTimer = 0;

  if (millis() <= blindsTimer) {
    if (blindsState == UP) {
      BlindsUp();
    } else if (blindsState == DOWN) {
      BlindsDown();
    }
    return;
  }

  if (brightness <= lowThreshold) {
    blindsTimer = millis() + 5000UL;
    BlindsUp();
  } else if (brightness >= highThreshold) {
    blindsTimer = millis() + 5000UL;
    BlindsDown();
  } else {
    digitalWrite(RED, LOW);
    blindsState = IDLE;
  }
}


void BlindsUp(){

  static unsigned long start = 0;

  if(blindsState != UP){
    blindsState = UP;
    start = millis();
    digitalWrite(RED, HIGH);
  }

  if(millis() - start >= 5000UL){
    digitalWrite(RED, LOW);
  }
}


void BlindsDown(){

  static unsigned long start = 0;
  static bool ledOn = false;
  static unsigned long change = 0;
  const unsigned long ONTIME = 50;
  const unsigned long OFFTIME = 250;

  if(blindsState != DOWN){
    blindsState = DOWN;
    start = millis();
    change = millis();
  }

  if(millis() - start <= 5000UL){

    if(ledOn == true && millis() - change >= ONTIME){
      ledOn = false;
      digitalWrite(RED, LOW);
      change = millis();
    } else if(ledOn == false && millis() - change >= OFFTIME){
      ledOn = true;
      digitalWrite(RED, HIGH);
      change = millis();
    }

  }
}