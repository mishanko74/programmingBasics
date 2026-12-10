#include <Arduino.h>
#include <GyverSegment.h>

// Constants

/// @brief The password of the safe.
const unsigned int PASSWORD = 2134;

// Module connection pins (Digital Pins)
const int CLK = 10;
const int DIO = 11;

// States
enum buttonState {NO_CHANGE, PRESSED, RELEASED};
enum lockState {IDLE, UNLOCKED, LOCKED, ALARM};

enum pins {GREEN = 5, RED = 4, BUZZER = 3};

// Variables

struct Button {
    const int PIN_NUMBER;
    bool lastRead;
    bool lastState;
    buttonState state;
    unsigned long lastTime;
};

Disp1637_4 display(DIO, CLK);

Button inputButton = {9, HIGH, HIGH, NO_CHANGE, 0};
Button confirmButton = {8, HIGH, HIGH, NO_CHANGE, 0};


// Function Prototypes

buttonState GetButtonState(Button &button);
buttonState GetInputButtonState();
buttonState GetConfirmButtonState();
int UpdateDisplay(buttonState inputBtnState, buttonState confirmBtnState, bool reset);
bool IsValidCode(unsigned int inputcode);
void Alarm();
void Lock();
void Unlock();
void LockHandler();
String ReadUserCommand();
bool HandleUserCommand(String userCommand);


// Functions


/// @brief Setup the Arduino.
void setup() {
    Serial.begin(9600);
    pinMode(inputButton.PIN_NUMBER, INPUT_PULLUP);
    pinMode(confirmButton.PIN_NUMBER, INPUT_PULLUP);
    pinMode(GREEN, OUTPUT);
    pinMode(RED, OUTPUT);
    pinMode(BUZZER, OUTPUT);
}


/// @brief Main real-time process.
void loop() {
    LockHandler();
    
}


/// @brief Get the state of the input-button.
/// @return PRESSED, RELEASED, or NO_CHANGE
buttonState GetInputButtonState() {
    GetButtonState(inputButton);
    return inputButton.state;
}


/// @brief Get the state of the confirm-button.
/// @return PRESSED, RELEASED, or NO_CHANGE
buttonState GetConfirmButtonState() {
    GetButtonState(confirmButton);
    return confirmButton.state;
}


/// @brief Update the display based on the button states.
/// @param inputBtnState The input button state.
/// @param confirmBtnState The confirm button state.
int UpdateDisplay(buttonState inputBtnState, buttonState confirmBtnState, bool reset) {
    static int number[4] = {1, 1, 1, 1};
    static int digit = 0;
    int submittedCode = -1;

    if (reset) {
        for (int i = 0; i < 4; i++) {
            number[i] = 1;
        }
        digit = 0;
        display.clear();
    }

    if (inputBtnState == PRESSED) {
        number[digit] += 1;
        if (number[digit] > 5) {
            number[digit] = 1;
        }
    }

    if (confirmBtnState == PRESSED) {
        digit += 1;
        if (digit > 3) {
            submittedCode = number[0] * 1000 + number[1] * 100 + number[2] * 10 + number[3];
            digit = 0;
        }
    }

    display.setCursor(digit);
    display.print(number[digit]);
    display.update();

    return submittedCode;
}


/// @brief Check if the specified inputcode is valid (equals password)
/// @param inputcode The input code
/// @return true if inputcode equals the password, otherwise false.
bool IsValidCode(unsigned int inputcode) {
    if(inputcode == PASSWORD){
        return true;
    } else {
        return false;
    }
}

/// @brief Handling what happens in different lockStates
void LockHandler() {
    buttonState inputButtonState = GetInputButtonState();
    buttonState confirmButtonState = GetConfirmButtonState();
    int code = UpdateDisplay(inputButtonState, confirmButtonState, false);

    static lockState lock = IDLE;
    static int lockCount = 0;

    if (lock == IDLE && code != -1) {
        if (IsValidCode((unsigned int)code)) {
            lock = UNLOCKED;
            lockCount = 0;
        } else {
            lock = LOCKED;
            lockCount += 1;
        }
        UpdateDisplay(NO_CHANGE, NO_CHANGE, true);
        display.power(false);
    }

    if (lock == UNLOCKED) {
        Serial.println("unlocked");
        Unlock();
        lock = IDLE;
    } else if (lock == LOCKED && lockCount < 3) {
        Serial.println("locked");
        Lock();
        lock = IDLE;
    } else if (lock == LOCKED && lockCount >= 3) {
        lock = ALARM;
    }

    if (lock == ALARM) {
        Serial.println("alarm");
        Alarm();
        lockCount = 0;
        lock = IDLE;
    }
}


/// @brief Save the state of a button with edge detection and debouncing
/// @param button
/// @return
buttonState GetButtonState(Button &button){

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


/// @brief Reads command in serial
/// @return Returns whole command
String ReadUserCommand(){
    static String addChar = "";

  while (Serial.available() > 0) {
    char c = Serial.read();
    if (c == '\n') {
      addChar.trim();
      addChar.toLowerCase();
      String cmd = addChar;
      addChar = "";
      return cmd;
    }
      addChar += c;
  }

  return "";
}


/// @brief handles different commands received from user
/// @param userCommand preferred from readUserCommand
/// @return 
bool HandleUserCommand(String userCommand){
    if(userCommand == "reset"){
        return 1;
    } else {
        Serial.println("unknown command");
        return 0;
    }
}


/// @brief unlock response
void Unlock(){
    digitalWrite(GREEN, HIGH);
    delay(5000);
    digitalWrite(GREEN, LOW);
    display.power(true);
}


/// @brief lock response
void Lock(){
    digitalWrite(RED, HIGH);
    delay(250);
    digitalWrite(RED,LOW);
    display.power(true);
}


/// @brief alarm response
void Alarm(){

    Serial.println("Type 'reset' to turn off");
    tone(BUZZER, 1000);

    unsigned long lastTime = millis();
    bool ledOn = 1;
    digitalWrite(RED, HIGH);
    int blinks = 0;

    while (1) {
        if((millis() - lastTime >= (ledOn ? 50UL : 950UL)) && blinks < 5){
            lastTime = millis();
            if(ledOn == true){
                ledOn = false;
                digitalWrite(RED, LOW);
                blinks ++;
            } else {
                ledOn = true;
                digitalWrite(RED, HIGH);
            }
        }

        String cmd = ReadUserCommand();
        if (cmd != "") {
            if (HandleUserCommand(cmd) == 1) {
                break;
            }
        }
    }

    digitalWrite(RED, LOW);
    Serial.println("alarm turned off");
    noTone(BUZZER);
    display.power(true);
}