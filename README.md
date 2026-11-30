# 🌱 PlantCare — Smart Plant Monitoring System

![ESP32-S3](https://img.shields.io/badge/Hardware-ESP32--S3-216244) ![C++](https://img.shields.io/badge/Firmware-C%2B%2B-00599C) ![Arduino](https://img.shields.io/badge/Arduino-IDE-00979D) ![IoT](https://img.shields.io/badge/Project-IoT-28815a)

**PlantCare** is an embedded IoT project that monitors soil moisture in real time and displays a watering recommendation through a responsive web dashboard hosted directly on an ESP32-S3. It brings together electronics, embedded programming, networking and web development without requiring an external backend, database or internet connection.

![PlantCare web dashboard with example readings](assets/dashboard-preview.png)

*Dashboard preview captured from the project's HTML with simulated API data. This is not a live plant test.*

## Features

- Live soil moisture index and raw 12-bit ADC readings.
- Automatic classification: `DRY`, `MODERATE` or `WET`.
- Watering recommendations based on configurable thresholds.
- Readings refreshed approximately every two seconds; averaging of 16 samples reduces noise.
- Moisture history chart (last 60 readings in the current browser session).
- Wi-Fi Access Point mode for offline use and optional Station mode for an existing network.
- Embedded HTTP server and JSON API, with connection status and timeout handling.

## Hardware components

| Component | Description |
| :---: | --- |
| <img src="assets/esp32-s3.svg" width="300" alt="ESP32-S3 N16R8 development board illustration"> | **ESP32-S3 N16R8** — main microcontroller, dual-core Xtensa LX7 up to 240 MHz, 16 MB flash, 8 MB PSRAM, Wi-Fi and Bluetooth LE. Reads the sensor and hosts the website. The board used in this project has two Micro-USB ports (USB and UART) and a CP210x USB-to-UART bridge. |
| <img src="assets/soil-sensor.svg" width="300" alt="Capacitive Soil Moisture Sensor V2.0 illustration"> | **Capacitive Soil Moisture Sensor V2.0** — detects changes in capacitance around its sensing blade and outputs an analog voltage. It has three connections: VCC, GND and AOUT. |
| <img src="assets/accessories.svg" width="300" alt="Jumper wires and Micro-USB data cable illustration"> | **3 jumper wires and a Micro-USB data cable** — connect the sensor to the ESP32 and supply power/program the board through the UART port. |

The component images are original schematic illustrations, not photographs of the exact units. A plant pot and soil are needed for real-world calibration and validation.

## Wiring

Disconnect USB power before wiring. Use the printed labels on your actual hardware rather than relying on physical pin positions or wire colors.

![PlantCare sensor wiring diagram](assets/wiring.svg)

| Soil moisture sensor | ESP32-S3 | Purpose |
| --- | --- | --- |
| VCC | 3V3 | 3.3 V power supply |
| GND | GND | Common electrical ground |
| AOUT | GPIO 4 | Analog signal (ADC1 channel 3) |

**Safety:** Do not apply 5 V directly to ESP32 GPIO pins. Keep the sensor connector and electronics dry; insert only the sensing blade into the soil.

## System architecture

```mermaid
flowchart LR
    S[Capacitive soil sensor] -->|Analog signal / GPIO 4| A[ESP32 ADC]
    A --> P[Average and normalize]
    P --> D[Watering decision]
    D --> H[Embedded HTTP server]
    H <-->|Wi-Fi / HTTP / JSON| B[Browser dashboard]
```

The ESP32 reads 16 analog samples, averages them, calculates a relative moisture index, and exposes the latest result through HTTP. The browser uses the Fetch API to request data and update the dashboard without reloading the page.

## Technology stack

| Layer | Technologies |
| --- | --- |
| Hardware | ESP32-S3, capacitive soil moisture sensor, ADC |
| Firmware | C++, Arduino framework, `WiFi.h`, `WebServer.h` |
| Frontend | HTML5, CSS3, JavaScript, SVG |
| Networking | Wi-Fi AP / STA, HTTP, JSON, HTTP polling |
| Development | Arduino IDE 2.x, USB-UART, Serial Monitor |

## Getting started

### 1. Install the development tools

1. Install [Arduino IDE](https://www.arduino.cc/en/software).
2. In **File → Preferences → Additional boards manager URLs**, add:
   ```text
   https://espressif.github.io/arduino-esp32/package_esp32_index.json
   ```
3. Open Boards Manager and install **esp32 by Espressif Systems**.
4. On Windows, install the [Silicon Labs CP210x driver](https://www.silabs.com/developer-tools/usb-to-uart-bridge-vcp-drivers) if the UART device is not recognized.

### 2. Configure the board

Connect the ESP32 using its UART Micro-USB port. In **Tools**, select the following settings:

| Setting | Value |
| --- | --- |
| Board | ESP32S3 Dev Module |
| CPU Frequency | 240 MHz (WiFi) |
| Flash Size | 16 MB (128 Mb) |
| Flash Mode | QIO 80 MHz |
| PSRAM | OPI PSRAM |
| USB CDC On Boot | Disabled (for UART) |
| Partition Scheme | Default 4 MB with SPIFFS |
| Upload Mode | UART0 / Hardware CDC |
| Upload Speed | 115200 for troubleshooting; 921600 worked in the original setup |
| Port | Your ESP32 COM port (COM4 in the original setup) |

The original project used Arduino IDE 2.3.11 and ESP32 board package 4.0.0. No additional Arduino libraries are required beyond the ESP32 package.

### 3. Upload the firmware

1. Open `PlantCare.ino` in Arduino IDE.
2. Click **Verify**, then **Upload**.
3. Open Serial Monitor and choose **115200 baud**.
4. Confirm that `PlantCare web server started.` appears. The dashboard IP address is printed during startup.

### 4. Open the dashboard

By default, PlantCare runs in **Access Point mode**. Connect your PC or phone to the following network:

| Configuration | Value |
| --- | --- |
| Wi-Fi SSID | `PlantCare-ESP32` |
| Default demo password | `plantcare123` |
| Dashboard URL | `http://192.168.4.1` |

Open the dashboard in your browser. A "No Internet" warning is expected because the ESP32 creates a local network. Keep the board powered via USB.

Alternatively, configure **Station mode** by editing the following values in the sketch before uploading:

```cpp
const char* WIFI_SSID = "YOUR_2_4_GHZ_WIFI";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
```

Connect your computer or phone to the same network and open the IP address printed in Serial Monitor. If connection fails after 15 seconds, the firmware falls back to Access Point mode.

> Change the demo AP password for shared use. Never commit real Wi-Fi credentials. The HTTP dashboard has no application-level authentication and is intended for local use only.

## Moisture calculation and watering logic

The ESP32 uses a 12-bit ADC, giving raw values from 0 to 4095. The firmware currently uses these **provisional reference values**:

```cpp
const int DRY_VALUE = 2791;
const int WET_VALUE = 988;
```

```text
Moisture index (%) = (DRY_VALUE - rawValue) / (DRY_VALUE - WET_VALUE) × 100
```

The result is constrained to 0–100%. A high raw value corresponds to a lower relative moisture index with these references.

| Moisture index | Status | Recommendation |
| --- | --- | --- |
| 0% to <30% | DRY | Water the plant |
| 30% to <60% | MODERATE | No watering needed |
| 60% to 100% | WET | Do not water |

**Calibration notice:** These constants were adopted for the prototype, not measured in this project's dry and wet soil tests. The index is not an absolute volumetric water content. Calibrate with the intended soil and sensor, and adjust thresholds for the plant species before relying on the recommendation.

## REST API

| Method | Route | Description |
| --- | --- | --- |
| GET | `/` | Returns the embedded HTML dashboard |
| GET | `/api/moisture` | Returns the latest sensor measurement in JSON |

Example request (while connected to the ESP32 network):

```bash
curl http://192.168.4.1/api/moisture
```

Example response (illustrative):

```json
{
  "raw": 2358,
  "moisture": 24.02,
  "status": "DRY",
  "sample": 12,
  "uptime": 24000
}
```

`sample` is the measurement counter, and `uptime` is the elapsed time since startup in milliseconds.

## Project structure

```text
PlantCare/
├── PlantCare.ino               # Firmware and embedded web dashboard
├── README.md                   # Project documentation
└── assets/
    ├── esp32-s3.svg            # Component illustration
    ├── soil-sensor.svg         # Component illustration
    ├── accessories.svg        # Jumper wires and USB cable
    ├── wiring.svg              # Logical connection diagram
    └── dashboard-preview.png   # Dashboard with simulated data
```

## Project status and future improvements

The ESP32 upload, UART communication, raw sensor readings and web dashboard were successfully tested during development. Plant-specific calibration and real soil watering validation remain pending. The current version provides a recommendation only; no pump is connected or controlled.

Possible future improvements:

- Calibrate for individual sensors, soil types and plants.
- Add persistent measurement storage and charts over longer periods.
- Add a temperature sensor and low-moisture notifications.
- Implement automatic irrigation with a suitable pump driver, external power and safety limits.
- Add authentication for broader network deployment.

## References

- [Espressif Arduino ESP32 documentation](https://docs.espressif.com/projects/arduino-esp32/en/latest/)
- [Arduino IDE](https://www.arduino.cc/en/software)
- [Silicon Labs CP210x VCP drivers](https://www.silabs.com/developer-tools/usb-to-uart-bridge-vcp-drivers)

---

Built as a hands-on learning project exploring embedded systems, IoT and full-stack web development.
