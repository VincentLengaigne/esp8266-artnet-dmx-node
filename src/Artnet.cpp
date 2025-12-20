#include <Arduino.h>
#include <ArtnetWifi.h>
#include "Recepteur.h"

ArtnetWifi artnet;
unsigned long lastArtNetPacketMs = 0;
unsigned long lastDmxTime = 0;

void initArtnet() {
  artnet.setArtDmxCallback(switchRelais);
  artnet.begin();
}

void artnetLoop() {
    artnet.read();
}

void onDmxFrame(uint16_t universe, uint16_t length, uint8_t sequence, uint8_t* data)
{
  boolean tail = false;
  
  Serial.print("DMX: Univ: ");
  Serial.print(universe, DEC);
  Serial.print(", Seq: ");
  Serial.print(sequence, DEC);
  Serial.print(", Data (");
  Serial.print(length, DEC);
  Serial.print("): ");
  
  if (length > 16) {
    length = 16;
    tail = true;
  }
  // send out the buffer
  for (int i = 0; i < length; i++)
  {
    Serial.print(data[i]);
    Serial.print(" ");
  }
  if (tail) {
    Serial.print("...");
  }
  Serial.println();
}


void switchRelais(uint16_t universe, uint16_t length, uint8_t sequence, uint8_t* data){
  bootTimeMs = millis();
  lastDmxTime = millis();
  // Exemple: allumer LED si valeur DMX sur channel config.dmxAddress > 127
  if(length >= config.dmxAddress){
    if(data[config.dmxAddress-1] > 127) digitalWrite(LED_ROUGE, HIGH);
    else digitalWrite(LED_ROUGE, LOW);
  }
}
