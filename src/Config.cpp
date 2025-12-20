#include "Recepteur.h"

Config config;

void configInit() {
  EEPROM.begin(EEPROM_SIZE);
  EEPROM.get(0, config);

  if (config.magic != EEPROM_MAGIC) {
    Serial.println("EEPROM vide → configuration par défaut");

    config.magic = EEPROM_MAGIC;
    strcpy(config.nom, "RECEPTEUR ARTNET");
    strcpy(config.ssid, "");
    strcpy(config.password, "");
    strcpy(config.pin, "123456");
    config.dmxAddress = 1;

    config.locked = true;
   

    EEPROM.put(0, config);
    EEPROM.commit();
  }
}

void initFilesystem() {
  if (!LittleFS.begin()) {
    Serial.println("ERREUR: LittleFS non monté");
    return;
  }

  Serial.println("LittleFS monté OK");
  Serial.println("Liste des fichiers :");
  Dir dir = LittleFS.openDir("/");
  while (dir.next()) {
    Serial.println(dir.fileName());
  }
   Serial.println("");
}


