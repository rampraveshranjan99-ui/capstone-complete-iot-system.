# Capstone IoT System: Smart Environmental Monitoring & Control Node

## 1. Project Overview
This capstone project implements an end-to-end, network-connected IoT system built on the **ESP32** microcontroller. It continuously monitors ambient temperature and humidity, controls an actuator (relay) locally and remotely, communicates via **MQTT**, and incorporates hardware watchdog protection, fail-safe states, and power optimization strategies.

---

## 2. System Architecture & Features
- **Sensing & Actuation:** Reads real-time temperature/humidity via a `DHT22` sensor and drives a relay module based on threshold logic or remote MQTT commands.
- **Non-Blocking Firmware:** Uses `millis()` timers instead of `delay()` so network handling, sensor polling, and actuator responses run concurrently without blocking the CPU.
- **MQTT Telemetry & Control:** Publishes JSON payloads to `iot/capstone/telemetry` and subscribes to `iot/capstone/control` (`ON`, `OFF`, `AUTO`).
- **Fail-Safe Behavior:** On Wi-Fi/MQTT disconnection or sensor read failure, the system defaults the actuator to a safe `OFF` state and attempts non-blocking reconnection.
- **Watchdog Timer (WDT):** Configured with a 10-second hardware watchdog timer to automatically reset the microcontroller if firmware execution hangs.

---

## 3. Hardware Components & Pinout

| Component | ESP32 Pin | Function |
| :--- | :--- | :--- |
| **DHT22 Sensor** | GPIO 4 | Digital temperature & humidity input |
| **Relay Module** | GPIO 26 | Controls cooling fan / load actuator |
| **Status LED** | GPIO 2 | Indicates active MQTT broker connection |
| **Power Supply** | 3.3V / 5V USB | Regulated power input |

---

## 4. Power Budget Estimation
For battery-operated deployment (e.g., 2000mAh Li-Ion battery):
- **Active Mode (Wi-Fi TX + Sensing):** ~160 mA for 0.5s every 5s
- **Modem-Sleep / Idle Mode:** ~20 mA for 4.5s every 5s
- **Average Current Consumption:** $\approx 34\text{ mA}$
- **Estimated Battery Runtime:** $\frac{2000\text{ mAh}}{34\text{ mA}} \approx 58.8\text{ hours}$ *(can be extended to weeks by enabling ESP32 Deep Sleep between 5-minute intervals)*.

---

## 5. Secrets & Security Management
Sensitive credentials (Wi-Fi SSID, password, and broker details) are excluded from the main source code and isolated in `secrets.h`.
1. Rename or edit `secrets.h` locally before compiling.
2. Add `secrets.h` to `.gitignore` so private credentials are never committed to version control.

---

## 6. How to Run
1. Install **ESP32 Board Support** in Arduino IDE.
2. Install required libraries: `PubSubClient` and `DHT sensor library`.
3. Update `secrets.h` with your Wi-Fi credentials.
4. Upload `main.ino` to the ESP32 and open the Serial Monitor at **115200 baud**.
5.
