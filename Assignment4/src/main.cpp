#include <Arduino.h>
#include <DHT.h>
#include <GyverSegment.h>

//
// Constants
//

// Module connection pins (Digital Pins)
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
ShowStates showState = TEMPERATURE; 

struct Button {
    const int PIN_NUMBER;
    bool lastRead;
    bool lastState;
    ButtonStates state;
    unsigned long lastTime;
};

Button button = {9, HIGH, HIGH, NO_CHANGE, 0};

//
// Variables
//

// Rich Shield Objects
Disp1637_4 display(DIO, CLK);
DHT dht(DHTPIN, DHTTYPE);

//
// Function prototypes.
//

ButtonStates GetButtonState();
float ReadBrightnessSensor();
int ReadBrightnessKnob();
void SetDisplayBrightness(int brightnessLevel);
void UpdateDisplay();
ShowStates ButtonHandler();

void ShowTemperature();
void ShowHumidity();
void ShowBrightness();

//
// Functions
//

/// @brief Setup the Arduino
void setup() {
  // Initialize Serial port.
  Serial.begin(9600);

  // Initialize DHT11.
  dht.begin();

  // Initialize display.
  display.power(true);
  display.clear();

  // Initial brightness setting
  display.brightness(ReadBrightnessKnob());

  pinMode(button.PIN_NUMBER, INPUT_PULLUP);
  pinMode(RED, OUTPUT);
  pinMode(GREEN, OUTPUT);
  pinMode(BLUE, OUTPUT);
  pinMode(YELLOW, OUTPUT);
}

/// @brief Main real-time process.
void loop() {
  ButtonHandler();
  UpdateDisplay();
  // ...
  int brightnessKnob = ReadBrightnessKnob();
  // ...
  SetDisplayBrightness (brightnessKnob); //! Only call when brightness changes!
  // ...
}

/// @brief Get the state of the button.
/// @return PASSED, RELEASED, or NO_CHANGE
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

/// @brief Get the brightness from the LDR sensor.
/// @return Raw sensor value.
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

/// @brief Get the knob angle.
/// @return The angle between 0..1023
int ReadBrightnessKnob() {

  const int interval = 8;

  static int lastRead = -20;
  const int brightnessTable[] = {0, 1, 1, 2, 2, 3, 5, 7};
  static int index = 0;
  
  int currentRead = analogRead(KNOB);
  if(abs(currentRead - lastRead) >= interval){
    lastRead = currentRead;
    index = constrain (map (currentRead, 0, 1023, 0, sizeof(brightnessTable) / sizeof(brightnessTable[0])), 0, sizeof(brightnessTable) / sizeof(brightnessTable[0]) - 1);
  }

  int brightness = brightnessTable[index];
return brightness;
}

/// @brief Set the brightness of the display using the specified brightness
/// level.
/// @param brightnessLevel The brightness level 0..7.
void SetDisplayBrightness(int brightnessLevel) {
  static int prevBrigtnesslevel = brightnessLevel;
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
  static float brightness = ReadBrightnessSensor();
  static float lastBrightness = brightness;
  const float interval = 10;
  if (abs(ReadBrightnessSensor() - lastBrightness) >= interval){
    brightness = ReadBrightnessSensor();
    lastBrightness = brightness;
  }
  display.print(brightness, 1);
}