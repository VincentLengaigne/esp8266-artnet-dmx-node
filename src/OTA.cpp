#include "Recepteur.h"

bool otaAllowed() {
  bool dmxActive = (millis() - lastDmxTime) < DMX_TIMEOUT;
  return unlocked && !dmxActive;
}