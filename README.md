# Single-Button Arduino Timer

A simple, intuitive countdown timer built with an Arduino, a 4-digit 7-segment display, a buzzer, and just a single pushbutton. 

This project uses a custom-built state machine and a single-button interface to allow users to set the time (in MM:SS format), start, pause, and reset the timer, ending with a buzzer alert when the time is up.

---

## 🛠 Hardware Requirements

*   1x Arduino (Uno, Nano, or similar)
*   1x 4-Digit 7-Segment Display (Multiplexed)
*   1x Pushbutton
*   1x Piezo Buzzer
*   Resistors for the display segments (typically 220Ω - 330Ω)
*   Breadboard & Jumper wires

---

## 🔌 Pin Configuration

### Components
| Component | Arduino Pin | Description |
| :--- | :--- | :--- |
| **Button** | `A0` | Input for the control button (Uses internal pull-up) |
| **Buzzer** | `A1` | Output to drive the piezo buzzer |

### 4-Digit 7-Segment Display
| Display Pin | Arduino Pin | Description |
| :--- | :--- | :--- |
| **D1** | `10` | Digit 1 Control (Tens of Minutes) |
| **D2** | `11` | Digit 2 Control (Minutes) |
| **D3** | `12` | Digit 3 Control (Tens of Seconds) |
| **D4** | `13` | Digit 4 Control (Seconds) |
| **Segment A** | `2` | Top segment |
| **Segment B** | `3` | Top-right segment |
| **Segment C** | `4` | Bottom-right segment |
| **Segment D** | `5` | Bottom segment |
| **Segment E** | `6` | Bottom-left segment |
| **Segment F** | `7` | Top-left segment |
| **Segment G** | `8` | Middle segment |
| **Segment DP**| `9` | Decimal Point (used as a colon separator) |

---

## 🕹️ How to Use

The entire timer is controlled using **Short Presses** (< 2 seconds) and **Long Presses** (≥ 2 seconds) on the single button.

### 1. Setting the Time
When you power on the timer, you will set the digits one by one from left to right (MM:SS).
*   **Short Press:** Increments the current blinking digit by 1.
*   **Long Press:** Confirms the current digit and moves to the next one. After confirming the 4th digit, the timer will automatically start counting down.

### 2. Running & Pausing
While the timer is running:
*   **Short Press:** Pauses the timer. (Press again to resume).
*   **Long Press:** Resets the timer back to the Setup phase.

### 3. Time's Up
When the timer reaches `00:00`, the buzzer will begin beeping.
*   **Any Press:** Stops the buzzer and resets the device back to the Setup phase.

---

## 🧠 How the Code Works

The firmware avoids using blocking `delay()` functions (except for a microscopic 1ms delay for display multiplexing), ensuring the button remains highly responsive. 

### 1. State Machine
The core of the logic is driven by a 2D array matrix (`STATE_MACHINE[7][3]`). The timer exists in one of 7 states:
*   `SETUP1`, `SETUP2`, `SETUP3`, `SETUP4`: Setting the individual digits.
*   `RUNNING`: Actively counting down.
*   `PAUSED`: Countdown halted, retaining current time.
*   `FINISHED`: Time is zero, sounding the alarm.

When the user interacts with the button, the code checks the current state and the action (Short Press vs. Long Press) to determine the next state.

### 2. Display Multiplexing (`writeDigit` function)
Because a 4-digit display has too many segments to give each one its own pin, the display is multiplexed. The Arduino flashes one digit at a time very rapidly (every 1 millisecond). Thanks to the persistence of vision, the human eye sees all four digits as being turned on simultaneously. 

### 3. Non-Blocking Timers (`millis()` function)
Instead of relying on `delay(1000)` to count seconds, the `updateRemainingSeconds()` function compares the current system time (`millis()`) against the last recorded time. When the difference exceeds 1000ms, it deducts one second. This allows the Arduino to constantly update the display and read button inputs in the background without freezing.

### 4. Button Debouncing and Duration
The `defineButtonAction()` function monitors how long the button is held down. It suppresses electrical noise (debouncing) and categorizes the input as either `NO_ACTION`, `SHORT_PRESS`, or `LONG_PRESS` based on a 2000ms threshold.