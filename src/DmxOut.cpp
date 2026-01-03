#include "Recepteur.h"

static uint8_t dmxFrame[513]; // 1..512
static uint32_t lastSend = 0;
static uint32_t lastArt = 0;

uint8_t dmxBuffer[513];   // 1..512
uint16_t dmxLength = 0;

#define DMX_REFRESH_MS 25     // ~40 Hz
#define DMX_TIMEOUT_MS 3000   // blackout après 3s

static void sendDMX() {
  Serial.flush();
  Serial.end();

  // BREAK
  pinMode(1, OUTPUT);        // TX = GPIO1
  digitalWrite(1, LOW);
  delayMicroseconds(110);

  // MAB
  digitalWrite(1, HIGH);
  delayMicroseconds(12);

  // UART DMX
  Serial.begin(250000, SERIAL_8N2);

  Serial.write((uint8_t)0x00);       // Start code
  Serial.write(dmxFrame + 1, 512);   // Slots
}

void dmxInit() {
  memset(dmxFrame, 0, sizeof(dmxFrame));
  Serial.begin(250000, SERIAL_8N2);
}

void dmxSetSlots(const uint8_t* data, uint16_t length, uint16_t startAddress) {
  lastArt = millis();

  if (startAddress < 1) startAddress = 1;
  if (startAddress > 512) return;

  for (uint16_t i = 0; i < length; i++) {
    uint16_t slot = startAddress + i;
    if (slot > 512) break;
    dmxFrame[slot] = data[i];
  }
}

void dmxBlackout() {
  memset(dmxFrame, 0, sizeof(dmxFrame));
}

void dmxLoop() {
  // On envoie toujours le buffer courant
  sendDMX(/*dmxBuffer, dmxLength*/);
}

void onArtDmx(uint16_t universe, uint16_t length,
              uint8_t sequence, uint8_t* data) {
  // Adresse DMX de départ (ex: config.dmxAddress)
  dmxSetSlots(data, length, 1);
}

