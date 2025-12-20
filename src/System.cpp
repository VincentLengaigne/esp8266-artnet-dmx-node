#include "Recepteur.h"

unsigned long bootTimeMs = 0;
bool unlocked = false;
unsigned long unlockTime = 0;

void systemInit() {
  bootTimeMs = millis();
  // GPIO
  pinMode(LED_ROUGE, OUTPUT);
  pinMode(RESET_PIN, INPUT_PULLUP);

  // Série
  Serial.begin(9600);
  delay(1000);
  Serial.println("--------------------------------");
  Serial.println("System init OK");
  Serial.println("Maintenir le bouton 10s pour reset usine");
  Serial.println("");
}

void systemLoop() {
  if (unlocked && millis() - unlockTime > UNLOCK_DURATION) {
    unlocked = false;
    Serial.println("🔒 Mode installateur verrouillé");
    Serial.println("");
  }
}

void factoryReset() {
  Serial.println("⚠️ RESET USINE EN COURS");
  Serial.println("");

  Config def;
  def.magic = EEPROM_MAGIC;
  strcpy(def.nom, "RECEPTEUR ARTNET");
  strcpy(def.ssid, "");
  strcpy(def.password, "");
  def.dmxAddress = 1;
  def.locked = false;

  EEPROM.put(0, def);
  EEPROM.commit();

  delay(500);
  ESP.restart();
}

void checkResetButton() {
  unsigned long start = millis();
  while (digitalRead(RESET_PIN) == LOW) {
    if (millis() - start > 10000) { // 10 secondes
      factoryReset();
    }
    delay(10);
  }
}

