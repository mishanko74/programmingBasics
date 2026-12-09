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

//
// Variables
//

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
int UpdateDisplay(buttonState inputBtnState, buttonState confirmBtnState);
bool IsValidCode(unsigned int inputcode);
void Alarm(bool on);
void Lock();
void Unlock();


// Functions


/// @brief Setup the Arduino.
void setup() {
    pinMode(inputButton.PIN_NUMBER, INPUT_PULLUP);
    pinMode(confirmButton.PIN_NUMBER, INPUT_PULLUP);
}


/// @brief Main real-time process.
void loop() {
    buttonState inputButtonState, confirmButtonState;
    inputButtonState = GetInputButtonState();
    confirmButtonState = GetConfirmButtonState();
    unsigned int inputcode = UpdateDisplay(inputButtonState, confirmButtonState);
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
int UpdateDisplay(buttonState inputBtnState, buttonState confirmBtnState) {
    static int number[] = {1,1,1,1};
    static int digit = 0;
    display.setCursor(digit);
    display.print(number[digit]);

    if(inputBtnState == PRESSED){
        number[digit] += 1;
        if(number[digit] > 5){
            number[digit] = 1;
        }
    }

    if(confirmBtnState == PRESSED){
        digit += 1;
        if(digit > 3){
            digit = 0;
        }
    }
    display.update();
    return number[0] * 1000 + number[1] * 100 + number[2] * 10 + number[3];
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