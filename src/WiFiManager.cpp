#include "Recepteur.h"

// ---------------------------
// Variables internes WiFi
// ---------------------------
bool wifiIsAP = false;
bool wifiTrying = false;
bool wifiConnected = false;

unsigned long wifiStartTime = 0;
const unsigned long wifiTimeout = 10000; // 10 secondes

IPAddress currentIP;

DNSServer dnsServer;
const byte DNS_PORT = 53;

// ---------------------------
// Initialisation WiFi
// ---------------------------
void wifiInit() {

  if (strlen(config.ssid) == 0) {
    Serial.println("⚠️ Aucun SSID configuré → mode AP");
    setupAccessPoint();
    return;
  }

  Serial.print("📡 Connexion WiFi à ");
  Serial.println(config.ssid);

  WiFi.mode(WIFI_STA);
  WiFi.begin(config.ssid, config.password);

  wifiTrying = true;
  wifiConnected = false;
  wifiStartTime = millis();
}

// ---------------------------
// Boucle WiFi non bloquante
// ---------------------------
void wifiLoop() {

  if (wifiIsAP) {
    dnsServer.processNextRequest();
    return;
  }

  if (!wifiTrying) return;

  if (WiFi.status() == WL_CONNECTED) {
    wifiConnected = true;
    wifiTrying = false;
    wifiIsAP = false;
    currentIP = WiFi.localIP();

    Serial.print("✅ WiFi connecté — IP : ");
    Serial.println(currentIP);
    return;
  }

  if (millis() - wifiStartTime > wifiTimeout) {
    Serial.println("❌ Échec WiFi → bascule en mode AP");
    wifiTrying = false;
    setupAccessPoint();
  }
}

// ---------------------------
// Mode Access Point + Captive Portal
// ---------------------------
void setupAccessPoint() {

  wifiIsAP = true;

  WiFi.mode(WIFI_AP);
  String apSSID = String("ArtNet_") + config.nom;
  WiFi.softAP(apSSID.c_str(), DEFAULT_AP_PASSWORD);

  currentIP = WiFi.softAPIP();

  Serial.println("📶 Mode AP actif");
  Serial.print("SSID : "); Serial.println(apSSID);
  Serial.print("IP   : "); Serial.println(currentIP);

  dnsServer.start(DNS_PORT, "*", currentIP);
}
