# ESP32 Robot Remote Controller

A handheld ESP32-based wireless remote controller for a robot car and robotic arm system.  
This project uses **ESP-NOW** for low-latency communication and provides real-time control via dual joysticks, buttons, and a TFT display.

---

## 📌 Overview

This firmware runs on an ESP32 controller that:

- Reads two analogue joysticks and two buttons
- Processes and filters input data
- Transmits control signals wirelessly every 50 ms (20 Hz)
- Displays live data and connection status on a TFT screen

It is designed to work as the **transmitter** in a larger ESP32 robot system.

---

## 🚀 Features

- Dual analogue joystick input with automatic calibration
- Dead-zone filtering to eliminate drift and jitter
- Two debounced toggle buttons for mode switching
- ESP-NOW wireless communication (low latency)
- TFT display for live feedback
- Structured data transmission using compact packets
- 20 Hz control loop for smooth operation

---

## 🧰 Hardware Requirements

| Component        | Description |
|----------------|------------|
| ESP32           | Main microcontroller |
| 2x Joysticks    | Analogue thumbsticks (X/Y axes) |
| 2x Push Buttons | Mode + Arm control |
| TFT Display     | TFT_eSPI-compatible SPI display |

---

## 🔌 Pin Configuration

### Joysticks (ADC)

| Function              | GPIO |
|----------------------|------|
| Left joystick X      | 37   |
| Left joystick Y      | 32   |
| Right joystick X     | 38   |
| Right joystick Y     | 33   |

### Buttons

| Function     | GPIO | Mode |
|--------------|------|------|
| Mode button  | 25   | INPUT_PULLUP |
| Arm button   | 26   | INPUT_PULLUP |

### TFT Display

Configured via `TFT_eSPI` library (`User_Setup.h`)

---

## ⚙️ How It Works

### 1. Calibration
At startup, the controller waits 2 seconds to capture joystick neutral positions.

### 2. Input Processing
- ADC values (0–4095) are offset-corrected
- Clamped to ±2048
- Mapped to **-127 to +127**
- Dead-zone applied (±5)

### 3. Button Logic
- Software debouncing (50 ms)
- Toggle behaviour (not momentary)

### 4. Control Modes

| Mode       | Behaviour |
|------------|----------|
| Drive Mode | Controls left/right motors |
| Arm Mode   | Controls robotic arm joints |

### 5. Communication
- Uses ESP-NOW (peer-to-peer)
- Sends data every 50 ms
- Receiver MAC address is hardcoded

### 6. Display
- Shows joystick values
- Shows connection status
- Updates every loop cycle

---

## 📡 Data Structure

```cpp
struct MotorData {
    int8_t leftMotors;
    int8_t rightMotors;
    bool centerButton;
    bool secondButton;
};

struct ServoData {
    int8_t base;
    int8_t shoulder;
    int8_t elbow;
    int8_t gripper;
};