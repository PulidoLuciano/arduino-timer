#include <Arduino.h>

//PINS
#define BUTTON A0
#define BUZZER A1

#define D1 10
#define D2 11
#define D3 12
#define D4 13

#define A 2
#define B 3
#define C 4
#define D 5
#define E 6
#define F 7
#define G 8
#define H 9 // Decimal point

// CONSTANTS FOR THE 7-SEGMENT DISPLAY
const int SEGMENTS[8] = {A, B, C, D, E, F, G, H};
const int DIGITS[4] = {D1, D2, D3, D4};
const int NUMBERS[10][8] = {
  {1, 1, 1, 1, 1, 1, 0, 0}, // 0
  {0, 1, 1, 0, 0, 0, 0, 0}, // 1
  {1, 1, 0, 1, 1, 0, 1, 0}, // 2
  {1, 1, 1, 1, 0, 0, 1, 0}, // 3
  {0, 1, 1, 0, 0, 1, 1, 0}, // 4
  {1, 0, 1, 1, 0, 1, 1, 0}, // 5
  {1, 0, 1, 1, 1, 1, 1, 0}, // 6
  {1, 1, 1, 0, 0, 0, 0, 0}, // 7
  {1, 1, 1, 1, 1, 1, 1, 0}, // 8
  {1, 1, 1, 1, 0, 1, 1, 0}  // 9
};

// TIMER STATES
#define SETUP1 0
#define SETUP2 1
#define SETUP3 2
#define SETUP4 3
#define RUNNING 4
#define PAUSED 5
#define FINISHED 6

const int STATE_MACHINE [7][3] = {
  {SETUP1, SETUP1, SETUP2}, 
  {SETUP2, SETUP2, SETUP3}, 
  {SETUP3, SETUP3, SETUP4},
  {SETUP4, SETUP4, RUNNING},
  {RUNNING, PAUSED, SETUP1}, 
  {PAUSED, RUNNING, SETUP1}, 
  {FINISHED, SETUP1, SETUP1} 
};

// Button states
#define NO_ACTION 0
#define SHORT_PRESS 1
#define LONG_PRESS 2

// Button variables
int buttonAction = NO_ACTION;
unsigned long startPressingMillis = 0;
bool longPressed = false;

// Buzzer variables
unsigned long buzzerStartMillis = 0;

// General variables 

int currentState = SETUP1; 
int digitValues[4] = {0, 0, 0, 0};

// Timer variables

unsigned long lastTimerUpdateMillis = 0;
int remainingSeconds = 0;

void writeDigit(int digitIndex, int number) {
  for (int i = 0; i < 8; i++) {
    digitalWrite(SEGMENTS[i], NUMBERS[number][i]);
  }
  if(digitIndex == 1) {
    digitalWrite(SEGMENTS[7], HIGH); // Turn on the decimal point for the third digit
  } else {
    digitalWrite(SEGMENTS[7], LOW); // Turn off the decimal point for other digits
  }
  digitalWrite(DIGITS[digitIndex], LOW);
  delay(1); // Delay to allow the digit to be visible
  digitalWrite(DIGITS[digitIndex], HIGH);
}

void setDigitsByTime(int second) {
  digitValues[0] = second / 600; // Hundreds of seconds
  digitValues[1] = (second / 60) % 10; // Tens of seconds
  digitValues[2] = (second / 10) % 6; // Units of seconds
  digitValues[3] = second % 10; // Units of seconds
}

void updateRemainingSeconds() {
  unsigned long currentMillis = millis();

  if (currentMillis - lastTimerUpdateMillis >= 1000) {
    lastTimerUpdateMillis = currentMillis;
    if (remainingSeconds > 0) {
      remainingSeconds--;
    }
  }
}

int defineButtonAction() {
  int currentButtonState = digitalRead(BUTTON);
  unsigned long currentMillis = millis();
  unsigned long pressDuration = currentMillis - startPressingMillis;
  if(currentButtonState == HIGH) {
    startPressingMillis = currentMillis;
    if(!longPressed && pressDuration > 50) {
      return SHORT_PRESS;
    }else{
      longPressed = false;
    }
  }else{
    if(pressDuration >= 2000 && !longPressed) {
      longPressed = true;
      return LONG_PRESS;
    }
  }
  return NO_ACTION;
}

void setup() {
  Serial.begin(9600);
  for (int i = 0; i < 8; i++) {
    pinMode(SEGMENTS[i], OUTPUT);
    digitalWrite(SEGMENTS[i], LOW);
  }
  for (int i = 0; i < 4; i++) {
    pinMode(DIGITS[i], OUTPUT);
    digitalWrite(DIGITS[i], HIGH);
  }
  pinMode(BUTTON, INPUT_PULLUP);
  pinMode(BUZZER, OUTPUT);
}

void loop() {
  buttonAction = defineButtonAction();
  Serial.print("Button Action: ");
  Serial.println(buttonAction);
  switch (currentState)
  {
  case SETUP1:
  case SETUP2:
  case SETUP3:
  case SETUP4:
    digitalWrite(BUZZER, LOW);
    if (buttonAction == 1) {
      digitValues[currentState] = (digitValues[currentState] + 1) % (currentState != 2 ? 10 : 6);
    }
    remainingSeconds = digitValues[0] * 600 + digitValues[1] * 60 + digitValues[2] * 10 + digitValues[3];
    break;
  case RUNNING:
    updateRemainingSeconds();
    setDigitsByTime(remainingSeconds);
    if (remainingSeconds == 0) {
      currentState = FINISHED;
    }
    break;
  case PAUSED:
    setDigitsByTime(remainingSeconds);
    break;
  case FINISHED:
    setDigitsByTime(remainingSeconds);
    if (millis() - buzzerStartMillis < 1000) {
      digitalWrite(BUZZER, HIGH);
    } else {
      digitalWrite(BUZZER, LOW);
      buzzerStartMillis = millis();
    }
    break;
  default:
    break;
  }

  for(int i = 0; i < currentState + 1; i++) {
    writeDigit(i, digitValues[i]);
  }
  currentState = STATE_MACHINE[currentState][buttonAction];
}