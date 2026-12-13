# project-1

# motor_adjust.ino file 
It is for adjusting the suitable value for window speed and angle. For this purpose, we are using ESP32.

# ESP32 Window Motor Portal

An ESP32 Wi-Fi captive portal to tune and test a DC window motor (`IN1`, `IN2`, `ENA`) from a phone or laptop browser.

## Wiring (ESP32 to Motor Driver)

- **GPIO 25** → `IN1` (Close)
- **GPIO 26** → `IN2` (Open)
- **GPIO 27** → `ENA` (PWM Speed)
- **GND** → `GND` (Common ground with motor power supply)

## How to Use

1. Upload the sketch to your **ESP32** using Arduino IDE.
2. Connect your phone or PC to Wi-Fi **`WindowMotor-Portal`** (password: **`window123`**).
3. Open **`http://192.168.4.1/`** in your browser.
4. Adjust **Open/Close Speed** (`0–255`), **Open/Close Time** (`ms`), or **Angle** (`0–180°`), then press **Open**, **Close**, or **Stop**.
