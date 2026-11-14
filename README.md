# Smart Electrical Protection & IoT Monitoring System

A real-time electrical monitoring and protection system built on the **ESP32**. It continuously monitors temperature, humidity, voltage and current. When any value goes beyond a safe limit, the system automatically disconnects the load, sounds a buzzer, shows the fault on an LCD, sends a **Telegram** alert, and updates a live **Blynk** IoT dashboard.

> **Note:** This is an educational prototype. Current and voltage faults are demonstrated using a potentiometer and a low-voltage DC sensor. It is **not** designed or rated for direct AC mains protection.

## Demo

**Video:** [Watch the project demo](https://drive.google.com/file/d/1WPe6TwThrp25wZ8IB9Azx2kRGwWSRI5C/view?usp=drive_link)

**Normal operation**

![Normal state](images/Prototype1_normal_state.png)

**High humidity fault**

![High humidity fault](images/Prototype2_highHumidity.png)

**Overcurrent fault**

![Overcurrent fault](images/Prototype3_overcurrent.png)

## Problem Statement

Bangladesh faces frequent voltage fluctuations, load shedding, and sudden current surges when power returns. These damage household and industrial appliances every year. Traditional protection (manual breakers, fuses) is reactive and offers no remote monitoring or alerts. This project provides a low-cost, automated, remotely monitored alternative (approx. ৳1,400-1,700).

## Features

- Real-time monitoring of temperature, humidity, voltage and current
- Automatic load disconnection through a relay when a fault is detected
- Local alerts: buzzer and 16x2 I2C LCD
- Remote alerts through a Telegram bot
- Live data on a Blynk IoT dashboard
- Remote relay control from Telegram commands and the Blynk dashboard
- Automatic recovery when readings return to the safe range

## Hardware Components

| Component | Specification | Qty |
|---|---|---|
| ESP32 Development Board | Type-C, WiFi + Bluetooth | 1 |
| DHT11 Sensor | Temperature & humidity | 1 |
| ACS712 Current Sensor | 5A version | 1 |
| Voltage Sensor Module | DC 0-25V | 1 |
| Relay Module | 5V single channel | 1 |
| BC547 NPN Transistor | Relay driver | 1 |
| 16x2 LCD | I2C, address 0x27 | 1 |
| Active Buzzer | 5V | 1 |
| Status LEDs | 5mm | 4 |
| Load LED | 5mm | 1 |
| Resistors | 470Ω x4, 1kΩ x2 | 6 |
| B1K Potentiometer | 1kΩ | 1 |
| Breadboard | Full size | 2 |
| Jumper wires, 5V USB adapter | - | - |

## Pin Connections (ESP32)

| GPIO | Component | Connection |
|---|---|---|
| GPIO 21 | LCD SDA | I2C data |
| GPIO 22 | LCD SCL | I2C clock |
| GPIO 25 | Buzzer (+) | Digital output |
| GPIO 26 | Relay IN | Via BC547 (1kΩ base resistor) |
| GPIO 27 | Status LEDs | Via 470Ω (4 LEDs in parallel) |
| GPIO 32 | DHT11 DATA | Digital input |
| GPIO 33 | B1K middle pin | Analog input |
| GPIO 34 | Voltage sensor OUT | Analog input |
| GPIO 35 | ACS712 OUT | Analog input |
| 3.3V | DHT11 VCC, voltage sensor VCC | Power |
| 5V (VIN) | LCD, ACS712, relay, B1K | Power |
| GND | All components | Common ground |

## How It Works

| Fault | Condition | Recovery |
|---|---|---|
| Overheating | DHT11 temperature above 38°C for 1 second | Normal for 2 seconds |
| Overcurrent | B1K analog value above 3500 | Below 2800 for 2 seconds |
| Undervoltage | Voltage sensor reads below 1.0V | Back in range for 2 seconds |
| Overvoltage | Voltage sensor reads above 4.8V | Back in range for 2 seconds |

On any fault the system:

1. Disconnects the load (relay OFF) and turns the status LEDs OFF
2. Sounds the buzzer 3 times
3. Shows the fault on the LCD
4. Updates the fault status on the Blynk dashboard
5. Sends a Telegram alert

When readings return to normal, the system recovers automatically and sends a recovery notification.

### Remote Control

| Command | Action |
|---|---|
| `/status` | Full system report |
| `/relay off` | Manually disconnect the load |
| `/relay on` | Reconnect the load (only if no fault is active) |

The Blynk dashboard relay switch provides the same manual control.

## Software and Libraries

- Arduino IDE with ESP32 board support

**Built into the ESP32 board package (no separate install):**

- `WiFi.h`
- `WiFiClientSecure.h` (HTTPS for the Telegram Bot API)
- `HTTPClient.h`
- `Wire.h` (I2C)

**Install from the Arduino Library Manager:**

- `LiquidCrystal_I2C` (16x2 I2C LCD)
- `DHT sensor library` by Adafruit (provides `DHT.h`; also install `Adafruit Unified Sensor` if prompted)
- `ArduinoJson`
- `Blynk` (provides `BlynkSimpleEsp32.h`)

## Setup

1. Open `src/Smart Electrical Protection and IoT Monitoring System/Smart Electrical Protection and IoT Monitoring System.ino` in the Arduino IDE.
2. Install the required libraries (Library Manager).
3. Fill in your own credentials in the code:
   ```cpp
   #define BLYNK_AUTH_TOKEN "YOUR_BLYNK_AUTH_TOKEN"
   const char* ssid = "YOUR_WIFI_NAME";
   const char* pass = "YOUR_WIFI_PASSWORD";
   #define BOT_TOKEN "YOUR_TELEGRAM_BOT_TOKEN"
   #define CHAT_ID "YOUR_TELEGRAM_CHAT_ID"
   ```
4. Select your ESP32 board and port, then upload.
5. Create the Blynk dashboard (gauges for temperature, humidity and analog values, a relay switch, and a fault status widget).

## Repository Structure

```
├── README.md
├── src/
│   └── Smart Electrical Protection and IoT Monitoring System/
│       └── Smart Electrical Protection and IoT Monitoring System.ino
└── images/
    ├── Prototype1_normal_state.png
    ├── Prototype2_highHumidity.png
    └── Prototype3_overcurrent.png
```

## Future Work

- Real AC line protection using ZMPT101B and ACS712 sensors
- GSM-based SMS alerts
- A dedicated mobile application

## Author

**Jeba Fariha**
Department of Computer Science and Engineering, Southeast University
