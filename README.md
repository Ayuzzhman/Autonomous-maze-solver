# 🤖 Autonomous Maze-Solving Robot

An Arduino-based autonomous robot that solves unknown mazes in real time using a **Left-hand Wall Follower (LSRB)** algorithm and three ultrasonic distance sensors.

![Status](https://img.shields.io/badge/status-active-success)
![Platform](https://img.shields.io/badge/platform-Arduino%20Uno-00979D)
![License](https://img.shields.io/badge/license-MIT-blue)

---

## 📖 Overview

This robot navigates an enclosed maze without any prior map of the environment. It uses the classic **"left-hand rule"** (a.k.a. LSRB — Left, Straight, Right, Back) maze-solving heuristic: it always tries to keep contact with the wall on its left. This guarantees the robot will eventually reach the exit in any simply-connected (non-looping) maze.

---

## 🛠️ Hardware

| Component | Quantity | Notes |
|---|---|---|
| Arduino Uno | 1 | Main controller |
| L298N Motor Driver | 1 | Dual H-bridge, drives both DC motors |
| DC Gear Motors | 2 | Left & right drive wheels |
| HC-SR04 Ultrasonic Sensor | 3 | Left, Front, Right obstacle detection |
| Chassis + Wheels + Caster | 1 set | Robot body |
| Battery Pack (7.4–12V) | 1 | Powers L298N motor supply (separate from logic 5V) |

### Pin Mapping

| Sensor / Motor | Signal | Arduino Pin |
|---|---|---|
| Left Ultrasonic | Trig | A0 |
| Left Ultrasonic | Echo | A1 |
| Right Ultrasonic | Trig | A2 |
| Right Ultrasonic | Echo | A3 |
| Front Ultrasonic | Trig | A4 |
| Front Ultrasonic | Echo | A5 |
| Left Motor (ENA) | PWM Speed | D9 |
| Left Motor (IN1/IN2) | Direction | D8 / D7 |
| Right Motor (ENB) | PWM Speed | D10 |
| Right Motor (IN3/IN4) | Direction | D12 / D13 |

> ⚠️ **Power Routing Note:** The L298N's motor supply (12V terminal) must come **directly from the battery pack**, NOT from the Arduino 5V pin. Only tie the **grounds** of the battery, L298N, and Arduino together. Powering motors through the Arduino's 5V regulator will brown it out under stall current.

---

## 🧠 Algorithm: LSRB Wall Follower

At every decision point, the robot checks sensors in this strict priority order:

1. **L (Left)** — Is the left side clear? → Turn left and proceed.
2. **S (Straight)** — Is the left side blocked but front clear? → Go straight.
3. **R (Right)** — Are left and front blocked but right clear? → Turn right.
4. **B (Back)** — Are all three sides blocked? → Perform a 180° turn (dead end).

This priority order is what "hugs" the left wall and guarantees exit discovery in a simply-connected maze.

---

## 🚧 Engineering Challenges & Solutions

### 1. Sensor Noise Filtering
HC-SR04 sensors are prone to false echoes, especially at oblique wall angles. This project mitigates it by:
- Taking **3 consecutive readings** per sensor per cycle.
- Discarding outliers using a **median filter** (rejects one high/low spike).
- Applying a `pulseIn()` **timeout** so a missing echo doesn't stall the loop, defaulting to "wall present" for safety.

### 2. L298N Power Routing
Motor supply and logic supply are kept electrically separate at the source (battery → L298N `+12V`/`GND` directly), with only ground shared with the Arduino, preventing voltage sag/reset-loops when motors draw stall current.

### 3. Open-Loop Torque Balance
Without wheel encoders, two identical motors rarely draw/spin identically due to manufacturing tolerance and friction. A **calibration trim** (`LEFT_MOTOR_TRIM` / `RIGHT_MOTOR_TRIM` constants in the firmware) compensates by adjusting each motor's PWM duty cycle independently so the robot tracks straight instead of drifting.

---

## 📁 Repository Structure