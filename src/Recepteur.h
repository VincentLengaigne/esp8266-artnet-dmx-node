#ifndef RECEPTEUR_H
#define RECEPTEUR_H

#include <Arduino.h>
#include <EEPROM.h>
#include <LittleFS.h>
#include <ESPAsyncWebServer.h>
#include <ESPAsyncTCP.h>
#include <ArtnetWifi.h>
#include <WiFiUdp.h>
#include <DNSServer.h>
#include <ArduinoJson.h>


// ======================================================
// Constantes générales
// ======================================================
#define LED_ROUGE 5
#define RESET_PIN D3
#define EEPROM_SIZE 512
#define EEPROM_MAGIC 0x42

#define FW_VERSION "1.0.0"
#define DMX_TIMEOUT 3000
#define PIN_LENGTH 6
#define DEFAULT_AP_PASSWORD "12345678"

#define WIFI_TIMEOUT_MS 10000
#define UNLOCK_DURATION (10UL * 60UL * 1000UL) // 10 minutes

// ======================================================
// Structure de configuration persistante (EEPROM)
// ======================================================
struct Config {
  uint32_t magic;

  char nom[32];
  char ssid[32];
  char password[32];
  uint16_t dmxAddress;

  bool locked;                // mode installateur verrouillé
  char pin[PIN_LENGTH + 1];   // PIN installateur (string)
};

// ======================================================
// Objets globaux (déclarés uniquement ici)
// ======================================================
extern Config config;
extern ArtnetWifi artnet;
extern AsyncWebServer server;

// ======================================================
// État runtime (NON persisté)
// ======================================================
extern bool wifiIsAP;
extern IPAddress currentIP;

extern bool unlocked;
extern unsigned long unlockTime;

extern unsigned long bootTimeMs;
extern unsigned long lastArtNetPacketMs;
extern unsigned long lastDmxTime;

extern bool wifiConnected;
extern bool wifiTrying;
extern unsigned long wifiStartTime;
extern const unsigned long wifiTimeout;


// ======================================================
// Réseau
// ======================================================
extern DNSServer dnsServer;
extern const byte DNS_PORT;
// ======================================================
// Fonctions WiFi / AP
// ======================================================
void wifiInit();
void wifiLoop();
void setupAccessPoint();

// ======================================================
// Fonctions ArtNet / DMX
// ======================================================
void initArtnet();
void artnetLoop();
void switchRelais(uint16_t universe, uint16_t length, uint8_t sequence, uint8_t* data);
void onArtDmx(uint16_t universe, uint16_t length, uint8_t sequence, uint8_t* data) ;



void dmxInit();
void dmxSetSlots(const uint8_t* data, uint16_t length, uint16_t startAddress);
void dmxLoop();
void dmxBlackout();

// ======================================================
// Utilitaires
// ======================================================

void factoryReset();
bool otaAllowed();


//SETUP
void systemInit();
void systemLoop();
void checkResetButton();
void initFilesystem();
void configInit();

//void initWebServer();
void webInit();

#endif // RECEPTEUR_H
