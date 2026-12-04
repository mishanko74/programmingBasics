#include <Arduino.h>
#include <GyverSegment.h>
//
// Constants
//
/// @brief The password of the safe.
const unsigned int PASSWORD = 2134;
// Module connection pins (Digital Pins)
const int CLK = 10;
const int DIO = 11;
// States
const int NO_CHANGE = 0;
const int PRESSED = 1;
const int RELEASED = 2;
//...
//
// Variables
//
Disp1637_4 display(DIO, CLK);
//
// Function Prototypes
//
int GetInputButtonState();
int GetConfirmButtonState();
void UpdateDisplay(int inputBtnState, int confirmBtnState);
bool IsValidCode(unsigned int inputcode);
void Alarm(bool on);
void Lock();
void Unlock();
//
// Functions
//
/// @brief Setup the Arduino.
void setup() {
//...
}
/// @brief Main real-time process.
void loop() {
int inputButtonState, confirmButtonState;
inputButtonState = GetInputButtonState();
confirmButtonState = GetConfirmButtonState();
UpdateDisplay(inputButtonState, confirmButtonState);
}
/// @brief Get the state of the input-button.
/// @return PRESSED, RELEASED, or NO_CHANGE
int GetInputButtonState() {
// ... button handler
return 0;
}
/// @brief Get the state of the confirm-button.
/// @return PRESSED, RELEASED, or NO_CHANGE

int GetConfirmButtonState() {
// ... button handler
return 0;
}
/// @brief Update the display based on the button states.
/// @param inputBtnState The input button state.
/// @param confirmBtnState The confirm button state.
void UpdateDisplay(int inputBtnState, int confirmBtnState) {
//...
}
/// @brief Check if the specified inputcode is valid (equals password)
/// @param inputcode The input code
/// @return true if inputcode equals the password, otherwise false.
bool IsValidCode(unsigned int inputcode) {
//...
}