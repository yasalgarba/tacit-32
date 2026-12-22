// BOOT button and buzzer test. Serial Monitor: 115200
#define BUTTON_PIN 0
#define BUZZER_PIN 27
void setup() {
  Serial.begin(115200);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(BUZZER_PIN, OUTPUT);
}
void loop() {
  static bool was = false;
  static uint32_t start = 0;
  bool down = digitalRead(BUTTON_PIN) == LOW;
  if (down && !was) { start = millis(); digitalWrite(BUZZER_PIN, HIGH); }
  if (!down && was) { digitalWrite(BUZZER_PIN, LOW); Serial.printf("Held %lu ms\n", millis() - start); }
  was = down;
  delay(20);
}
