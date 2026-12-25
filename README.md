# 3D Robotic Arm

A 4-degree-of-freedom pick-and-place robotic arm built from 3D-printed parts and four MG90S micro servos. An ESP32 creates its own WiFi network and serves a web page for controlling the arm, saving calibration, and running a pick-and-place sequence, with two IR sensors and a 16x2 LCD for status.

## Hardware

- ESP32 development board
- PCA9685 16-channel PWM servo driver (I2C, address 0x40)
- 4x MG90S micro servos (CH0 base, CH1 shoulder, CH2 elbow, CH3 gripper)
- 2x IR obstacle sensors (FC-51 style, active LOW)
- 16x2 I2C LCD (PCF8574 backpack, address 0x27 or 0x3F)
- Optional: ESP32-CAM running the companion camera firmware, and two LEDs on the claw tips
- Regulated 5 V supply, 5 A recommended, with an on/off switch and a 470-1000 uF capacitor across V+/GND
- 3D-printed parts: see `models/` (STL files and the original model page)

## Wiring

![Wiring diagram](docs/wiring.svg)

| Part | Connection |
|------|------------|
| PCA9685 | SDA to GPIO21, SCL to GPIO22, VCC to 3V3, GND to GND (common with servo supply), V+ to external supply |
| IR sensor 1 (in front of base) | OUT to GPIO27, VCC to 3V3, GND to GND |
| IR sensor 2 | OUT to GPIO26, VCC to 3V3, GND to GND |
| 16x2 I2C LCD | SDA to GPIO21, SCL to GPIO22 (same bus as PCA9685), VCC to 5V (VIN), GND to GND |
| ESP32-CAM (optional) | 5V to the 5 V supply, GND to GND. No signal wires: it joins the arm's WiFi |
| Claw LEDs (optional) | GPIO25 switches them through a transistor, see below |

### Claw LEDs

For LED modules that light at 3.7 V and must stay below 4.5 V, powered from a regulated 5.0 V supply:

```
5.0 V --|>|-- LED 1 (+) and LED 2 (+)      1N4007 diode drops about 0.7 V, leaving about 4.3 V
LED 1 (-) and LED 2 (-) -- collector, 2N2222 NPN transistor
GPIO25 -- 1k -- base                       10k from base to GND keeps the LEDs off at boot
emitter -- GND (common)
```

Measure the voltage across the LEDs before connecting them. Do not use a 6 V servo supply here. Bare LEDs without a built-in resistor also need their own series resistor. The brightness slider is on the web page, and opening the claw spreads the two beams.

`docs/Robotic_Arm_Hardware_Beginner_Guide.pdf` is an introduction to the components.

## Setup

1. In the Arduino IDE (or arduino-cli) install the ESP32 board package and the libraries "Adafruit PWM Servo Driver Library" and "LiquidCrystal I2C".
2. Open `robotic_arm/robotic_arm.ino` (`page.h`, the web page, must stay beside it).
3. Copy `robotic_arm/secrets.example.h` to `robotic_arm/secrets.h` and choose a WiFi name and password (8 characters or more). `secrets.h` is git-ignored. Use the same two lines in the ESP32-CAM project.
4. Flash the ESP32 and open the Serial Monitor at 115200 baud.

## Usage

- Join the arm's WiFi network and open `http://192.168.4.1`.
- Move each joint from the page, adjust the speed slider, and run the pick-and-place sequence.
- With the ESP32-CAM connected, the page shows live video, picture quality buttons and a claw light slider.
- The Arm setup section sets per-servo limits, home angle, direction and pulse width. It is saved in flash and can be reset.
- The LCD shows status and the two IR sensors report object presence.

## Credits

The 3D model files in `models/` are "Brazo Robotico Robotic Arm" by RACBOTS, published 9 May 2023 under a Creative Commons 4.0 license. See the PDF inside the zip for the original terms. The code in this repository is MIT licensed.
