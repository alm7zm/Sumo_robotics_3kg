# Sumo_robotics_3kg – Arduino Sumo Bot


**Team 0IQ** – Autonomous sumo robot firmware for Arduino.

Uses IR sensors to find the opponent, line sensors to detect the edge of the ring (Dohyo), and carries out one of three pre‑programmed attack strategies selected by DIP switches.

## Features

- **3 DIP‑selectable rounds** – different opening moves (straight charge, 45° left + charge, 180° spin + charge)
- **Edge detection & recovery** – line sensors on both front corners trigger reverse + 180° turn; includes a cooldown period to avoid repeated triggers
- **Opponent tracking** – front, left and right IR sensors; charges forward when opponent is in front, or turns left/right when only side sensors are triggered
- **Sumo‑ready** – 5 second stationary delay at startup (compliant with many competition rules)
- **Motor control** – speed and direction via L298N / similar H‑bridge (PWM + direction pins)

## Hardware Requirements

| Component            | Recommended / Examples                     |
|----------------------|---------------------------------------------|
| Microcontroller      | Arduino Uno / Nano / Mega                   |
| Motors               | 2x DC motors (with wheels)                  |
| Motor driver         | L298N, L293D, TB6612FNG                     |
| IR sensors (digital) | 3x (front, left, right) – e.g. TCRT5000 digital |
| Line sensors         | 2x analog – front left / front right corners |
| DIP switch           | 3‑position (or 3x toggle switches)          |
| Battery              | 7.4V – 12V (depending on motor driver)      |

## Pin Mapping

| Function           | Pin (Arduino) |
|--------------------|---------------|
| **DIP Switch 1**   | 6             |
| **DIP Switch 2**   | 7             |
| **DIP Switch 3**   | 8             |
| IR Front           | 14 (A0)       |
| IR Left            | 1 (TX)        |
| IR Right           | 12            |
| Line Sensor Front‑Left  | A5        |
| Line Sensor Front‑Right | A4        |
| Right Motor DIR    | 13            |
| Right Motor PWM    | 10            |
| Left Motor DIR     | 5             |
| Left Motor PWM     | 9             |

> **Note:** IR Left is on pin 1 (hardware serial TX). Make sure nothing else uses Serial during normal operation (Serial is used only for debugging). If you need to keep Serial free, move `IR_LEFT` to another digital pin.

## How It Works

### 1. Startup
- Reads DIP switches (LOW = switch ON because `INPUT_PULLUP` is used)
- Waits **5 seconds** (mandatory for sumo rules – no movement)
- Executes the selected **round** (blocking sequence)
- Then enters the main `loop()`

### 2. Main Loop (after round)
- **Edge detection**  
  - Line sensor values below threshold = white line (ring edge)  
  - If an edge is detected and the cooldown timer (`edgeCooldownUntil`) has expired → reverse, turn 180°, start cooldown  
  - Cooldown prevents repeated edge triggers while the robot is still near the edge
- **Opponent tracking** (if no edge or cooldown active)  
  - **Front IR** → charge full speed  
  - **Left + Right IR** (no front) → turn left  
  - **Left only** → turn left  
  - **Right only** → turn right  
  - **No opponent** → search forward at moderate speed

### 3. Round Selection (DIP switches)

| DIP1 | DIP2 | DIP3 | Action                               |
|------|------|------|--------------------------------------|
| ON   | OFF  | OFF  | `round1()` – forward 500 ms          |
| ON   | ON   | OFF  | `round2()` – left 45°, then forward  |
| ON   | ON   | ON   | `round3()` – 180° spin, then forward |

- All other combinations (e.g. DIP1 OFF) are **not used** – the robot will wait 5 seconds and then go directly into `loop()` without any initial round.

## Tuning & Calibration

### Line Sensor Thresholds
In the code:
```cpp
const int LINE_THRESHOLD_Right = 450;
const int LINE_THRESHOLD_Left = 350;
