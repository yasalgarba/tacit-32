# Architecture
```mermaid
flowchart LR
  S[DHT11] --> E[ESP32]
  B[BOOT button] --> E
  E --> O[SSD1306 OLED]
  E --> Out[Lights, fan, buzzer]
  E <-->|Wi-Fi| R[ESP RainMaker cloud] <--> A[Phone app]
  R <--> V[Alexa / Google Assistant]
  E -->|USB serial CSV| L[logger.py and analyze.py]
```
- `loop()` handles the button, sensor, automatic fan, buzzer and OLED (about 25 frames per second).
- RainMaker callbacks and Wi-Fi events run in other tasks; the toast message is protected by a critical section.
- Provisioning uses BLE with Security 1 on ESP32.
