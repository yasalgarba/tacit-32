// Checks OLED address, DHT11 and the three outputs. Serial Monitor: 115200
#include <Wire.h>
#include <DHT.h>
DHT dht(4, DHT11);
const int OUTS[] = {16, 13, 14};   // red, green, fan (active HIGH)
void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);
  dht.begin();
  for (int p : OUTS) pinMode(p, OUTPUT);
  Wire.beginTransmission(0x3C);
  Serial.println(Wire.endTransmission() == 0 ? "OLED found at 0x3C" : "OLED NOT found");
}
void loop() {
  for (int p : OUTS) {
    Serial.printf("GPIO %d ON\n", p);
    digitalWrite(p, HIGH); delay(1000); digitalWrite(p, LOW);
  }
  Serial.printf("T=%.1f C  H=%.0f %%\n", dht.readTemperature(), dht.readHumidity());
  delay(1000);
}
