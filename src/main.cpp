#include "Recepteur.h"

void setup() {
  systemInit();
  checkResetButton();
  initFilesystem();
  configInit();
  wifiInit();
  dmxInit();
  initArtnet();
  webInit();
}
// ---------------------------
// Loop principal
// ---------------------------
void loop() {
  wifiLoop();
  artnetLoop();
  dmxLoop(); 
  systemLoop();
}
