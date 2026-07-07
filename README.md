# Arduino Mega Retro Console & Cinematic State Machine 🕹️👾

An embedded, multi-game retro console powered by an Arduino Mega 2560. This project features a custom C++ state machine that manages a branching main menu, real-time game physics, and seamless transitions between multiple display states on a 1.3" I2C OLED screen. 

## Core Architecture & Features
* **Custom State Machine:** A scalable architecture utilizing `enum` and `switch` cases to route logic between the Main Menu, Pong, Snake, and Tetris without memory leaks or micro-controller reboots.
* **Analog Joystick UI:** Replaced standard tactile buttons with an analog joystick module, featuring threshold-based menu navigation and fluid paddle control.
* **Player vs. AI:** Implemented a lightweight AI tracking algorithm for the right paddle in Pong to enable single-player gameplay.
* **Classified State Interception:** Features a hidden "Proposal Mode" that intercepts the standard game-over screen using specific password-protected joystick inputs.

## Hardware Stack & Wiring
* **Microcontroller:** Arduino Mega 2560
  * *Note:* Hardware Serial1 pins (TX1/Pin 19, RX1/Pin 18) are intentionally kept open and reserved for future wireless/multiplayer communication modules.
* **Display:** 1.3" I2C OLED (SH1106 Controller)
* **Inputs:** 1x Analog Joystick Module (KY-023 or similar)

| Component | Arduino Mega Pin | Description |
| :--- | :--- | :--- |
| OLED SDA | 20 | I2C Data Line |
| OLED SCL | 21 | I2C Clock Line |
| Joystick VRx | A0 | Analog X-Axis (Menu / Secret Trigger) |
| Joystick VRy | A1 | Analog Y-Axis (Paddle Movement) |
| Joystick SW | 2 | Digital Switch (Select/Click) |

## Dependencies
Ensure the following libraries are installed via the Arduino IDE Library Manager:
* `Adafruit GFX Library`
* `Adafruit SH110X` 
* `Wire` (Built-in standard I2C library)

---

## 🔒 Easter Egg: The "Ashi" Protocol
This console contains a highly classified, state-triggered cinematic sequence. It is hidden behind a two-step authentication process to ensure it is only viewed by the intended recipient.

### How to Trigger the Sequence:
1. **The Password (Arming the System):** On the Main Menu, push the analog joystick completely to the right (X-axis > 800) and simultaneously **click** the joystick switch down. 
2. **The Covert Operation:** The screen will immediately drop you into a normal-looking game of Pong. This silently sets the `isProposalMode` boolean to true.
3. **The Execution:** You must defeat the AI and reach a score of **5**.
4. **The Intercept:** Instead of returning to the menu upon winning, the state machine overrides the display and launches a multi-stage cinematic sequence.

### The Cinematic Transcript:
> *"SYSTEM OVERRIDE"*
> 
> *"INCOMING MESSAGE"*
> 
> *"I still remember the first time I saw you in class..."*
> 
> *"To be honest, my attendance only got better because of you."*
> 
> *"Ashi, Will you go on a date with me?"*

*(The system will remain locked on this final screen until the joystick switch is pressed to acknowledge the message).*

---
*Developed by Rishav Kumar Choudhary*