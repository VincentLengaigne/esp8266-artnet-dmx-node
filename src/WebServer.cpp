#include "Recepteur.h"
#include <ArduinoJson.h>
#include <Updater.h>

AsyncWebServer server(80);

void webInit() {

  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(LittleFS, "/index.html", "text/html");
  });

  server.on("/script.js", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(LittleFS, "/script.js", "text/javascript");
  });

  server.on("/style.css", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(LittleFS, "/style.css", "text/css");
  });

  // unlock
  server.on("/unlock", HTTP_POST, [](AsyncWebServerRequest *req){
    if (!req->hasParam("pin", true)) {
      req->send(400, "text/plain", "PIN manquant");
      return;
    }
    if (req->getParam("pin", true)->value() != String(config.pin)) {
      req->send(403, "text/plain", "PIN incorrect");
      return;
    }
    unlocked = true;
    unlockTime = millis();
    req->send(200, "text/plain", "Déverrouillé");
  });

  // -------- STATUS --------

server.on("/status", HTTP_GET, [](AsyncWebServerRequest *request){
  StaticJsonDocument<512> doc;

  bool dmxActive = (millis() - lastDmxTime) < DMX_TIMEOUT;

  doc["device"]   = config.nom;
  doc["ssid"]     = config.ssid;
  doc["ip"]       = (WiFi.getMode() == WIFI_AP) 
                      ? WiFi.softAPIP().toString() 
                      : WiFi.localIP().toString();
  doc["wifiMode"] = (WiFi.getMode() == WIFI_AP) ? "AP" : "CLIENT";
  doc["uptime"]   = millis() / 1000;
  doc["firmware"] = FW_VERSION;
  doc["locked"]   = !unlocked;

  JsonObject artnet = doc.createNestedObject("artnet");
  artnet["dmxAddress"] = config.dmxAddress;
  artnet["active"]     = dmxActive;

  String out;
  serializeJson(doc, out);
  request->send(200, "application/json", out);
});

  // 👉 ici tu gardes /config, /unlock, /changepin, /factoryreset
  // API config
  server.on("/config", HTTP_POST, [](AsyncWebServerRequest *request){

  if (!unlocked) {
    request->send(403, "text/plain", "Mode installateur requis");
    return;
  }

  bool changed = false;
  bool wifiChanged = false;

  // Nom
  if(request->hasParam("newname", true)){
    String v = request->getParam("newname", true)->value();
    if(v.length() > 0 && strcmp(v.c_str(), config.nom) != 0){
      strncpy(config.nom, v.c_str(), sizeof(config.nom)-1);
      config.nom[sizeof(config.nom)-1] = '\0';
      changed = true;
    }
  }

  // SSID
  if(request->hasParam("newssid", true)){
    String v = request->getParam("newssid", true)->value();
    if(v.length() > 0 && strcmp(v.c_str(), config.ssid) != 0){
      strncpy(config.ssid, v.c_str(), sizeof(config.ssid)-1);
      config.ssid[sizeof(config.ssid)-1] = '\0';
      changed = true;
      wifiChanged = true;
    }
  }

  // Password
  if(request->hasParam("newpassword", true)){
    String v = request->getParam("newpassword", true)->value();
    if(v.length() > 0 && strcmp(v.c_str(), config.password) != 0){
      strncpy(config.password, v.c_str(), sizeof(config.password)-1);
      config.password[sizeof(config.password)-1] = '\0';
      changed = true;
      wifiChanged = true;
    }
  }

  // DMX
  if(request->hasParam("newdmxadress", true)){
    int addr = request->getParam("newdmxadress", true)->value().toInt();
    if(addr >= 1 && addr <= 512 && addr != config.dmxAddress){
      config.dmxAddress = addr;
      changed = true;
    }
  }

  if (!changed) {
    request->send(200, "text/plain", "Aucune modification détectée");
    return;
  }

  EEPROM.put(0, config);
  EEPROM.commit();

  if(wifiChanged){
    request->send(200, "text/plain", "WiFi modifié, redémarrage...");
    delay(800);
    ESP.restart();
  } else {
    request->send(200, "text/plain", "Configuration appliquée");
  }
});

server.on("/unlock", HTTP_POST, [](AsyncWebServerRequest *request){

  if (!request->hasParam("pin", true)) {
    request->send(400, "text/plain", "PIN manquant");
    return;
  }

  // ✅ DÉCLARATION ICI
  String entered = request->getParam("pin", true)->value();

  if (entered != String(config.pin)) {
    request->send(403, "text/plain", "PIN incorrect");
    return;
  }

  unlocked = true;
  unlockTime = millis();

  request->send(200, "text/plain", "Déverrouillé");
});


server.on("/changepin", HTTP_POST, [](AsyncWebServerRequest *request){

  if (config.locked) {
    request->send(403, "text/plain", "Mode installateur requis");
    return;
  }

  if (!request->hasParam("pin", true)) {
    request->send(400, "text/plain", "PIN manquant");
    return;
  }

  String pin = request->getParam("pin", true)->value();

  if (pin.length() < 4 || pin.length() > 6) {
    request->send(400, "text/plain", "PIN invalide");
    return;
  }

 strncpy(config.pin, pin.c_str(), sizeof(config.pin) - 1);
config.pin[sizeof(config.pin) - 1] = '\0';


  EEPROM.put(0, config);
  EEPROM.commit();

  request->send(200, "text/plain", "PIN installateur mis à jour");
});

server.on("/factoryreset", HTTP_POST, [](AsyncWebServerRequest *request){

  // 🔒 Doit être déverrouillé
  if (config.locked) {
    request->send(403, "text/plain", "Mode installateur requis");
    return;
  }

  // 🔐 PIN requis
  if (!request->hasParam("pin", true)) {
    request->send(400, "text/plain", "PIN requis");
    return;
  }

  String pin = request->getParam("pin", true)->value();

  // ✅ CORRECTION ICI
  if (pin != String(config.pin)) {
    request->send(403, "text/plain", "PIN incorrect");
    return;
  }

  request->send(200, "text/plain", "Reset usine en cours...");
  delay(500);

  factoryReset(); // 💥
});

server.on(
  "/ota",
  HTTP_POST,
  [](AsyncWebServerRequest *request) {
    if (!otaAllowed()) {
      request->send(403, "text/plain", "OTA non autorisée");
      return;
    }

    request->send(200, "text/plain", "OTA OK, redémarrage...");
    delay(500);
    ESP.restart();
  },
  [](AsyncWebServerRequest *request, String filename,
     size_t index, uint8_t *data, size_t len, bool final) {

    if (!otaAllowed()) {
      return;
    }

    if (!index) {
      Serial.println("📥 Début OTA");
      size_t maxSketchSpace = ESP.getFreeSketchSpace();
      if (!Update.begin(maxSketchSpace)) {
        Update.printError(Serial);
      }
    }

    if (Update.write(data, len) != len) {
      Update.printError(Serial);
    }

    if (final) {
      if (Update.end(true)) {
        Serial.println("✅ OTA terminée");
      } else {
        Update.printError(Serial);
      }
    }
  }
);



  server.begin();
  Serial.println("Serveur web actif");
}





