# TACIT-32
**An IoT-Based Thermal-Aware Home Automation and Climate Insight System Using ESP32 and ESP RainMaker**

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
[![Arduino ESP32](https://img.shields.io/badge/Arduino%20ESP32-2.0%20%7C%203.2%2B-00979D.svg)](https://github.com/espressif/arduino-esp32)

## Overview
TACIT-32 (*Thermal-Aware Control and Insight Terminal*) is an ESP32 home automation node. It switches two lights and a fan from the ESP RainMaker app, runs the fan automatically from temperature, and turns DHT11 readings into comfort information on a 128x64 OLED.

## Features
- App control of red light, green light and fan, with schedules and scenes
- Automatic fan with adjustable threshold (15 to 50 C) and 2 C hysteresis
- High temperature alarm at 40 C
- OLED pages: home, devices, clock (UTC+3), temperature trend, climate insights, status
- Feels-like temperature, dew point, min/max and fan running time
- QR code Wi-Fi provisioning; serial CSV logging

![Simulated OLED screens](docs/oled_preview_simulated.png)

*Simulated preview with sample values, not a photo.*

![Wiring](docs/wiring.png)

## Getting started

1. Install Arduino IDE and **esp32 by Espressif Systems** (2.0.x or 3.2+).
2. Install `Adafruit SSD1306`, `Adafruit GFX Library`, `DHT sensor library`, `Adafruit Unified Sensor`.
3. Wire the board as in [docs/wiring.md](docs/wiring.md).
4. Open `firmware/TACIT32/TACIT32.ino`. Select **ESP32 Dev Module**, partition **RainMaker 4MB No OTA**, Core Debug Level **None**; enable **Erase All Flash** for the first upload.
5. Upload, then scan the OLED QR code with the ESP RainMaker app (2.4 GHz Wi-Fi, Bluetooth on). If the app rejects it, use the QR from the Serial Monitor.

## Documentation
[Architecture](docs/architecture.md) | [Wiring](docs/wiring.md) | [Experiments](docs/experiments.md)

## Limitations and future work
A prototype, not a certified safety device. The DHT11 is coarse and covers 0 to 50 C. The heat index is an approximation. There is no OTA update in this build, and the provisioning PoP is fixed in the source, so change it before real use. Future work: a better sensor, occupancy sensing, energy measurement and manual wall switches.

## License
MIT. See [LICENSE](LICENSE).
