#include "Recepteur.h"

void setup() {
  systemInit();
  checkResetButton();
  initFilesystem();
  configInit();
  wifiInit();
  initArtnet();
  webInit();
}
// ---------------------------
// Loop principal
// ---------------------------
void loop() {
  wifiLoop();
  artnetLoop();
  systemLoop();
}
