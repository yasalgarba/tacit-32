<div align="center">

# 🏠 TACIT-32
### Voice-Controlled Smart Home System using ESP32, ESP RainMaker, Google Assistant & Amazon Alexa

[![Platform](https://img.shields.io/badge/Platform-ESP32-blue?style=for-the-badge&logo=espressif)](https://www.espressif.com/)
[![Framework](https://img.shields.io/badge/Framework-Arduino%20IDE-00979D?style=for-the-badge&logo=arduino)](https://www.arduino.cc/)
[![Cloud](https://img.shields.io/badge/Cloud-ESP%20RainMaker-orange?style=for-the-badge)](https://rainmaker.espressif.com/)
[![Voice](https://img.shields.io/badge/Voice-Google%20%7C%20Alexa-green?style=for-the-badge)](https://assistant.google.com/)
[![License](https://img.shields.io/badge/License-MIT-yellow?style=for-the-badge)](LICENSE)

*An open-source, reproducible IoT smart home prototype supporting hands-free voice control, mobile app management, real-time OLED feedback, and automated experimental logging.*

[Demo](#-demo) • [Architecture](#-system-architecture) • [Hardware](#-bill-of-materials--wiring) • [Setup](#-getting-started) • [Voice Control](#-voice-assistant-integration) • [Experiments](#-experiments--data-analysis) • [Troubleshooting](#-troubleshooting)

</div>

---

## 📖 Overview

**TACIT-32** is an ESP32-based smart home automation system powered by **ESP RainMaker** and integrated seamlessly with **Google Assistant (Google Home)** and **Amazon Alexa**. It allows you to control home appliances using natural voice commands, monitor live system status on a local OLED display, and manually override states using onboard buttons.

In addition to everyday smart home use, this repository includes a complete **research & evaluation toolkit**—Python serial logging, statistical analysis scripts, a measurement checklist, and a LaTeX paper template—so experiments can be reproduced cleanly.

### ✨ Key Features
- **Hands-Free Voice Control:** Turn devices on/off and check status via **Google Assistant** or **Amazon Alexa**.
- **ESP RainMaker Cloud Integration:** Secure device claiming, BLE/Wi-Fi provisioning, remote control from anywhere, and scheduling via the ESP RainMaker mobile app.
- **Local Physical Interface:** Onboard **OLED display** for real-time status previews and **physical push buttons** for instant manual control.
- **Hardware Diagnostics:** Dedicated test sketches (`TACIT_ButtonTest`, `TACIT_HardwareTest`) to verify wiring before flashing the main firmware.
- **Research-Ready Pipeline:** Built-in Python tools for serial data logging, latency/reliability analysis, and experiment tracking.

---

## 🎬 Demo

<div align="center">
  <img src="docs/tacit32-demo.gif" alt="TACIT-32 Hardware Demo" width="48%" />
  <img src="docs/tacit32-demo-simulated.gif" alt="TACIT-32 Simulated Demo" width="48%" />
</div>

*Left: Live hardware demonstration. Right: Simulated OLED & state transition preview.*

| OLED Preview | Wiring Diagram |
| :---: | :---: |
| <img src="docs/oled_preview_simulated.png" alt="Simulated OLED Preview" width="400"/> | <img src="docs/wiring.png" alt="TACIT-32 Wiring Diagram" width="400"/> |

---

## 🏗️ System Architecture

```text
+-------------------+       +-------------------+
|  Google Assistant |       |   Amazon Alexa    |
|  (Google Home)    |       |  (Alexa Skills)   |
+---------+---------+       +---------+---------+
          |                           |
          +-------------+-------------+
                        |  (Cloud API)
                        v
            +-----------------------+
            |     ESP RainMaker     |
            |   Cloud & Mobile App  |
            +-----------+-----------+
                        |  (Wi-Fi / MQTT)
                        v
            +-----------------------+
            |        ESP32          |
            |   (TACIT32.ino FW)    |
            +--+--------+--------+--+
               |        |        |
        +------+        |        +------+
        v               v               v
  +-----------+   +-----------+   +-----------+
  |   OLED    |   |  Buttons  |   | Relays /  |
  |  Display  |   |  (Manual) |   |   Loads   |
  +-----------+   +-----------+   +-----------+
```

For deeper technical notes, see [`docs/architecture.md`](docs/architecture.md).

---

## 🧰 Bill of Materials & Wiring

| Component | Quantity | Purpose | Notes |
| :--- | :---: | :--- | :--- |
| **ESP32 Dev Board** | 1 | Main microcontroller & Wi-Fi/BLE radio | Ensure ESP32 board package is installed in Arduino IDE |
| **0.96" I2C OLED Display** | 1 | Local status & state readout | SSD1306 (typically address `0x3C`) |
| **Push Buttons** | As required | Manual local control / override | Verified with `TACIT_ButtonTest.ino` |
| **Relay Module / LEDs** | As required | Switching AC/DC appliances or load indicators | Active-LOW or Active-HIGH depending on module |
| **Jumper Wires & Breadboard** | 1 set | Prototyping and connections | Keep high-voltage mains isolated if used |
| **Micro-USB / USB-C Cable** | 1 | Flashing firmware & serial logging | Must be a data-capable cable |

> **Full Wiring Guide:** Refer to [`docs/wiring.md`](docs/wiring.md) and [`docs/wiring.png`](docs/wiring.png) for exact pin assignments.

---

## 📁 Repository Structure

```text
tacit-32/
├── data/                                               # Raw experimental logs & captured datasets
├── docs/                                               # Documentation, diagrams, demos & checklists
│   ├── architecture.md                                 # System design overview
│   ├── experiments.md                                  # Experiment methodology
│   ├── wiring.md                                       # Pinout and hardware wiring notes
│   ├── wiring.png                                      # Visual wiring schematic
│   ├── oled_preview_simulated.png                      # Simulated OLED screen preview
│   ├── tacit32-demo.gif                                # Hardware demonstration GIF
│   ├── tacit32-demo-simulated.gif                      # Simulated UI demonstration GIF
│   └── TACIT-32 Measurement Day Checklist (Experiment E1).pdf
├── firmware/                                           # Arduino sketches
│   ├── TACIT32/TACIT32.ino                             # Main ESP RainMaker smart home firmware
│   ├── TACIT_ButtonTest/TACIT_ButtonTest.ino           # Button input diagnostic sketch
│   └── TACIT_HardwareTest/TACIT_HardwareTest.ino       # Peripheral/hardware sanity check
├── paper/                                              # Academic paper template (LaTeX)
│   ├── main.tex
│   ├── references.bib
│   └── README.md
├── results/                                            # Generated charts, summaries & metrics
├── tools/                                              # Python logging & analysis utilities
│   ├── logger.py                                       # Serial monitor & timestamped log recorder
│   ├── analyze.py                                      # Log parsing and summary metrics
│   └── stats_helpers.py                                # Statistical helper functions
├── CITATION.cff                                        # Citation metadata
├── CODE_OF_CONDUCT.md                                  # Community guidelines
├── CONTRIBUTING.md                                     # Contribution guide
├── experiment.txt                                      # Experiment notes / reference
├── LICENSE                                             # MIT License
└── QUICK_START.md                                      # Fast-track setup guide
```

---

## 🚀 Getting Started

### 1. Prerequisites
- **Hardware:** ESP32 wired per [`docs/wiring.md`](docs/wiring.md).
- **Software:**
  - [Arduino IDE](https://www.arduino.cc/en/software) (with **esp32 by Espressif Systems** board package installed).
  - **Python 3.8+** (for serial logging and analysis scripts).
- **Mobile Apps:**
  - **ESP RainMaker** (iOS / Android)
  - **Google Home** (for Google Assistant) and/or **Amazon Alexa**

### 2. Clone the Repository
```bash
git clone [https://github.com/yasalgarba/tacit-32.git](https://github.com/yasalgarba/tacit-32.git)
cd tacit-32
```

### 3. Verify Hardware (Recommended First Step)
Before flashing the main firmware, run the diagnostic sketches in Arduino IDE:
1. Open `firmware/TACIT_ButtonTest/TACIT_ButtonTest.ino`, upload it, and verify button presses in the Serial Monitor.
2. Open `firmware/TACIT_HardwareTest/TACIT_HardwareTest.ino`, upload it, and confirm the OLED display and outputs respond properly.

### 4. Flash the Main Firmware
1. Open `firmware/TACIT32/TACIT32.ino` in Arduino IDE.
2. Select your **ESP32 Dev Module** board and the correct **COM / Serial Port**.
3. Ensure the **Partition Scheme** supports RainMaker (e.g., *Default 4MB with spiffs* or *RainMaker* partition scheme if available in your core version).
4. Click **Upload**.
5. Open the **Serial Monitor** at `115200` baud to view the provisioning QR code / status logs.

### 5. Provision with ESP RainMaker
1. Open the **ESP RainMaker** app and sign in.
2. Tap **Add Device (+)** and scan the QR code shown in the Serial Monitor (or connect via BLE).
3. Enter your **2.4 GHz Wi-Fi** credentials.
4. Once connected, your smart home devices will appear in the app dashboard.

> For a condensed version of these steps, see [`QUICK_START.md`](QUICK_START.md).

---

## 🎙️ Voice Assistant Integration

### Option A: Google Assistant (Google Home)
1. Open the **Google Home** app.
2. Tap **Devices** → **+ Add** → **Works with Google Home**.
3. Search for **ESP RainMaker** and select it.
4. Log in with your ESP RainMaker account credentials and authorize access.
5. Assign your synced devices to a room (e.g., *Living Room*, *Bedroom*).

### Option B: Amazon Alexa
1. Open the **Amazon Alexa** app.
2. Go to **More** → **Skills & Games**.
3. Search for **ESP RainMaker** and tap **Enable to Use**.
4. Sign in with your ESP RainMaker account and link it.
5. Tap **Discover Devices** so Alexa imports your smart home controls.

### Example Voice Commands
- *"Hey Google, turn on the light."*
- *"Hey Google, turn off the fan."*
- *"Alexa, turn on the living room light."*
- *"Alexa, switch off the bedroom fan."*

*(Replace "light" / "fan" with the exact device names configured in your ESP RainMaker app.)*

---

## 🧪 Experiments & Data Analysis

This repo includes scripts to record serial output and evaluate performance metrics across test runs.

### 1. Install Python Dependencies
```bash
pip install pyserial numpy matplotlib
```
*(Install additional packages if prompted by your environment.)*

### 2. Follow the Measurement Checklist
Use [`docs/TACIT-32 Measurement Day Checklist (Experiment E1).pdf`](docs/TACIT-32%20Measurement%20Day%20Checklist%20(Experiment%20E1).pdf) and [`docs/experiments.md`](docs/experiments.md) before starting a run.

### 3. Log Serial Data
```bash
python tools/logger.py
```
Recorded logs should be stored inside the `data/` directory.

### 4. Analyze Results
```bash
python tools/analyze.py
```
Processed outputs and summaries are saved inside the `results/` directory.

---

## 🛠️ Troubleshooting

| Issue | Possible Cause | Fix |
| :--- | :--- | :--- |
| **Provisioning fails / Wi-Fi won't connect** | Using a 5 GHz Wi-Fi network | ESP32 only supports **2.4 GHz Wi-Fi**. Switch networks and retry. |
| **Device offline in Google Home / Alexa** | Account token expired or ESP32 disconnected | Check Serial Monitor for Wi-Fi drops, then unlink & re-link the **ESP RainMaker** skill/service. |
| **OLED screen stays blank** | Incorrect I2C address or swapped SDA/SCL | Verify wiring in `docs/wiring.md` and confirm the display address (usually `0x3C`). |
| **Upload fails in Arduino IDE** | Wrong COM port or board not in boot mode | Re-select the port, or hold the **BOOT** button during upload until flashing starts. |
| **Buttons unresponsive** | Loose jumper wire or pin mismatch | Flash `firmware/TACIT_ButtonTest/TACIT_ButtonTest.ino` to isolate the hardware. |

---

## 🗺️ Roadmap

- [x] Core ESP32 firmware with ESP RainMaker integration
- [x] Google Assistant & Amazon Alexa voice control
- [x] Local OLED status preview & physical button override
- [x] Hardware & button diagnostic sketches
- [x] Python serial logger & analysis toolkit
- [ ] Complete Experiment E1–E10 datasets in `data/`
- [ ] Publish final charts and metrics in `results/`
- [ ] Finalize manuscript in `paper/main.tex`

---

## 🤝 Contributing

Contributions, bug reports, and improvements are welcome! Please read [`CONTRIBUTING.md`](CONTRIBUTING.md) and [`CODE_OF_CONDUCT.md`](CODE_OF_CONDUCT.md) before opening a pull request or issue.

---

## 📄 Citation

If you use **TACIT-32** in your research or project, please cite it using the metadata in [`CITATION.cff`](CITATION.cff):

```bibtex
@software{tacit32,
  title  = {TACIT-32: Voice-Controlled Smart Home System using ESP32 and ESP RainMaker},
  author = {Yas'al Garba},
  year   = {2026},
  url    = {[https://github.com/yasalgarba/tacit-32](https://github.com/yasalgarba/tacit-32)}
}
```

---

## 📜 License

This project is licensed under the **MIT License** — see the [`LICENSE`](LICENSE) file for details.
