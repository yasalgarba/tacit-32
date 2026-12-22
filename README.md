TACIT-32
A Voice-Controlled Smart Home System Using ESP32, ESP RainMaker, Google Assistant & Amazon Alexa
====================================================================================================
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
[![Arduino ESP32](https://img.shields.io/badge/Arduino%20ESP32-2.x%20%7C%203.x-00979D.svg)](https://github.com/espressif/arduino-esp32)
[![Cloud](https://img.shields.io/badge/Cloud-ESP%20RainMaker-orange.svg)](https://rainmaker.espressif.com/)
[![Voice](https://img.shields.io/badge/Voice-Google%20%7C%20Alexa-green.svg)](https://assistant.google.com/)
[![Platform](https://img.shields.io/badge/Platform-ESP32-blue?style=for-the-badge&logo=espressif)](https://www.espressif.com/)
[![Framework](https://img.shields.io/badge/Framework-Arduino%20IDE-00979D?style=for-the-badge&logo=arduino)](https://www.arduino.cc/)
[![License](https://img.shields.io/badge/License-MIT-yellow?style=for-the-badge)](LICENSE)

Overview
--------
**TACIT-32** is an ESP32-based smart home control system powered by **ESP RainMaker** and integrated seamlessly with **Google Assistant (Google Home)** and **Amazon Alexa**. It enables hands-free voice control of connected appliances, mobile app management from anywhere, real-time local status feedback on an OLED display, and manual override via physical push buttons. In addition to everyday smart home automation, the repository includes a reproducible evaluation toolkit—Python serial logging, statistical analysis scripts, a measurement checklist, and a LaTeX paper template.

## Why
Smart home prototypes often rely on closed ecosystems or lack structured documentation for testing and reproduction. TACIT-32 pairs **ESP RainMaker**'s open cloud platform with standard voice assistants (**Google Assistant** and **Amazon Alexa**) on affordable ESP32 hardware, while keeping local physical controls and an automated logging/analysis pipeline in one clean repository.

## What It Does
- **Voice-Controlled Appliances:** Turn connected lights, fans, or relays on and off using natural voice commands via **Google Assistant** or **Amazon Alexa**.
- **ESP RainMaker Cloud & App Control:** Provision over BLE/Wi-Fi, manage devices remotely from the ESP RainMaker mobile app, and keep device states synchronized across voice and local controls.
- **Local OLED Display & Manual Override:** Monitor current device states and system status on a local OLED screen while toggling outputs directly with physical push buttons.
- **Hardware Diagnostic Sketches:** Dedicated test firmware (`TACIT_ButtonTest.ino` and `TACIT_HardwareTest.ino`) verifies buttons, display, and outputs before flashing the main firmware.
- **Reproducible Experiments:** Python tools (`logger.py`, `analyze.py`, `stats_helpers.py`) capture timestamped serial logs into `data/` and generate summaries in `results/`.

## Key Features
- **Dual Voice Assistant Support:** Works out of the box with both **Google Home (Google Assistant)** and **Amazon Alexa** through the official **ESP RainMaker** cloud link/skill.
- **2.4 GHz Wi-Fi & BLE Provisioning:** Simple QR-code onboarding via the ESP RainMaker mobile app without hardcoding Wi-Fi credentials.
- **Physical + Cloud Synchronization:** Local button presses update the OLED preview and sync state back to ESP RainMaker, Google Home, and Alexa.
- **Arduino IDE Compatible:** Built for the ESP32 Arduino core (`2.x` or `3.x`).
- **Research-Ready Repository:** Includes a measurement day checklist PDF (`Experiment E1`), Python analysis helpers, and a LaTeX paper template in `paper/`.

Hardware
--------
- **Controller:** ESP32 Dev Board (Wi-Fi / BLE radio, 2.4 GHz).
- **Display:** 0.96" I2C OLED Display (SSD1306, typically address `0x3C`) for local state feedback.
- **Inputs:** Physical push buttons for local manual control/override.
- **Outputs:** Relay module or LED load indicators for connected appliances.
- **Accessories:** Breadboard, jumper wires, and a data-capable USB cable for flashing and serial logging.

Exact pin assignments and connection details are documented in `docs/wiring.md` and `docs/wiring.png`.

Software
--------
The repository provides three Arduino sketches under `firmware/`:

- `TACIT32/TACIT32.ino` – Main ESP RainMaker smart home firmware with voice assistant integration, OLED status display, and manual button handling.
- `TACIT_ButtonTest/TACIT_ButtonTest.ino` – Standalone diagnostic sketch to verify button wiring and debounce behavior via Serial Monitor.
- `TACIT_HardwareTest/TACIT_HardwareTest.ino` – Sanity-check sketch to test peripherals (OLED, outputs) before deploying the main firmware.

For logging and analysis, `tools/` includes:
- `logger.py` – Serial monitor and timestamped log recorder.
- `analyze.py` – Log parser and summary metrics generator.
- `stats_helpers.py` – Shared statistical helper functions.

Getting Started
---------------
1. **Install IDE & Board Support:** Install Arduino IDE and add the **esp32 by Espressif Systems** board package (`2.x` or `3.x`).
2. **Verify Hardware First:** Flash `firmware/TACIT_ButtonTest/TACIT_ButtonTest.ino` and `firmware/TACIT_HardwareTest/TACIT_HardwareTest.ino` to confirm buttons, OLED, and outputs work correctly.
3. **Upload Main Firmware:** Open `firmware/TACIT32/TACIT32.ino`, select your ESP32 board and COM port, choose a RainMaker-compatible partition scheme, and upload at `115200` baud.
4. **Provision with ESP RainMaker:** Open the **ESP RainMaker** app, tap **Add Device (+)**, scan the QR code shown in the Serial Monitor (or connect via BLE), and enter your **2.4 GHz Wi-Fi** credentials.
5. **Link Voice Assistants:**
   - **Google Assistant (Google Home):** Open **Google Home** → **Devices** → **+ Add** → **Works with Google Home** → search **ESP RainMaker**, sign in, and assign rooms.
   - **Amazon Alexa:** Open **Amazon Alexa** → **More** → **Skills & Games** → search **ESP RainMaker** → **Enable to Use**, sign in, and run **Discover Devices**.

See `QUICK_START.md` for a condensed setup guide.

### Example Voice Commands
- *"Hey Google, turn on the light."*
- *"Hey Google, turn off the fan."*
- *"Alexa, turn on the living room light."*
- *"Alexa, switch off the bedroom fan."*

Visuals & Documentation
-----------------------
| Simulated OLED Preview | Wiring Diagram |
| :---: | :---: |
| ![TACIT-32 OLED Preview](docs/oled_preview_simulated.png) | ![TACIT-32 Wiring Diagram](docs/wiring.png) |

| Hardware Demo | Simulated Demo |
| :---: | :---: |
| ![TACIT-32 Hardware Demo](docs/tacit32-demo.gif) | ![TACIT-32 Simulated Demo](docs/tacit32-demo-simulated.gif) |

Additional notes (`docs/architecture.md`, `docs/wiring.md`, `docs/experiments.md`) and the **Experiment E1** checklist (`docs/TACIT-32 Measurement Day Checklist (Experiment E1).pdf`) are stored in `docs/`.

Experiments & Data Analysis
---------------------------
1. Follow `docs/TACIT-32 Measurement Day Checklist (Experiment E1).pdf` and `docs/experiments.md` before each run.
2. Run `python tools/logger.py` to record timestamped serial output into `data/`.
3. Run `python tools/analyze.py` to parse logs and save summaries into `results/`.

Limitations & Future Work
-------------------------
- ESP32 Wi-Fi provisioning supports **2.4 GHz** networks only (5 GHz is not supported).
- Voice commands depend on cloud connectivity between ESP RainMaker and Google Home / Amazon Alexa.
- Planned work includes completing experimental datasets in `data/`, publishing final metrics in `results/`, and finalizing the paper in `paper/main.tex`.

## Citation

If you use TACIT-32 in your research or project, please cite it using the **Cite this repository** button in the sidebar or the metadata in `CITATION.cff`:

```bibtex
@software{garba_2026_tacit32,
  author       = {Garba, Yasal},
  title        = {{TACIT-32: A Voice-Controlled Smart Home System Using ESP32, ESP RainMaker, Google Assistant & Amazon Alexa}},
  year         = 2026,
  url          = {[https://github.com/yasalgarba/tacit-32](https://github.com/yasalgarba/tacit-32)}
}
```

Repository Layout
-----------------
```text
tacit-32/
├── .gitignore
├── CITATION.cff
├── CODE_OF_CONDUCT.md
├── CONTRIBUTING.md
├── experiment.txt
├── LICENSE
├── QUICK_START.md
├── README.md
├── data/
│   └── .gitkeep
├── docs/
│   ├── architecture.md
│   ├── experiments.md
│   ├── FILES_TO_ADD.md
│   ├── oled_preview_simulated.png
│   ├── TACIT-32 Measurement Day Checklist (Experiment E1).pdf
│   ├── tacit32-demo-simulated.gif
│   ├── tacit32-demo.gif
│   ├── wiring.md
│   └── wiring.png
├── firmware/
│   ├── TACIT32/
│   │   └── TACIT32.ino
│   ├── TACIT_ButtonTest/
│   │   └── TACIT_ButtonTest.ino
│   └── TACIT_HardwareTest/
│       └── TACIT_HardwareTest.ino
├── paper/
│   ├── main.tex
│   ├── README.md
│   └── references.bib
├── results/
│   └── .gitkeep
└── tools/
    ├── analyze.py
    ├── logger.py
    └── stats_helpers.py
```
