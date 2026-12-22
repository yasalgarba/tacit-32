# Wiring (ESP32 Dev Module)
| Part | GPIO | Note |
|---|---|---|
| OLED SDA / SCL | 21 / 22 | 0x3C, VCC 3V3 |
| DHT11 data | 4 | 10k pull-up if using a bare sensor |
| Red LED | 16 | 220 ohm resistor |
| Green LED | 13 | 220 ohm resistor |
| Fan driver input | 14 | relay or transistor module, never the motor directly |
| Buzzer | 27 | active buzzer |
| Button | 0 | on-board BOOT |

All grounds are common. Outputs are active HIGH (`RELAY_ACTIVE_LOW false`). Keep mains voltage off this prototype unless a qualified person wires it.
