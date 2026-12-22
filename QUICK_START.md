# Quick Start: TACIT-32

1. Install Arduino IDE and **esp32 by Espressif Systems** (2.0.x or 3.2+).
2. Install `Adafruit SSD1306`, `Adafruit GFX Library`, `DHT sensor library`, `Adafruit Unified Sensor`.
3. Wire the board as in [docs/wiring.md](docs/wiring.md).
4. Open `firmware/TACIT32/TACIT32.ino`. Select **ESP32 Dev Module**, partition **RainMaker 4MB No OTA**, Core Debug Level **None**; enable **Erase All Flash** for the first upload.
5. Upload, then scan the OLED QR code with the ESP RainMaker app (2.4 GHz Wi-Fi, Bluetooth on). If the app rejects it, use the QR from the Serial Monitor.

## Log and analyse
```bash
pip install pyserial matplotlib
python tools/logger.py COM5 data/lab_E1_run01.log     # Ctrl+C to stop
python tools/analyze.py data/lab_E1_run01.log results/
```
