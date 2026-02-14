#ifndef STORAGE_H
#define STORAGE_H

#include <LittleFS.h>
#include <ArduinoJson.h>
#include "config.h"

bool storageInit() {
  if (!LittleFS.begin(true)) {
    Serial.println("LittleFS Mount fehlgeschlagen!");
    return false;
  }
  Serial.println("LittleFS bereit");
  return true;
}

// --- Config laden/speichern ---

void loadConfig() {
  // Defaults
  strlcpy(config.wifiSSID, "Helios", sizeof(config.wifiSSID));
  strlcpy(config.wifiPass, "DTmd3000gH!", sizeof(config.wifiPass));
  config.useDHCP = true;
  memset(config.staticIP, 0, sizeof(config.staticIP));
  memset(config.gateway, 0, sizeof(config.gateway));
  strlcpy(config.subnet, "255.255.255.0", sizeof(config.subnet));
  memset(config.dns, 0, sizeof(config.dns));
  config.checkInterval = 60;
  config.utcOffset = 1;  // CET
  config.failThreshold = 3;
  // MQTT Defaults
  memset(config.mqttBroker, 0, sizeof(config.mqttBroker));
  config.mqttPort = 1883;
  memset(config.mqttUser, 0, sizeof(config.mqttUser));
  memset(config.mqttPass, 0, sizeof(config.mqttPass));
  config.mpingInterval = 5;
  config.mpingWindow = 25;
  config.mpingMinReplies = 4;
  // Speaker Defaults
  config.speakerEnabled = true;
  memset(config.failMelody, 0, sizeof(config.failMelody));
  memset(config.okMelody, 0, sizeof(config.okMelody));
  // Display Defaults
  config.displayTimeout = 0;  // 0 = deaktiviert

  fs::File f = LittleFS.open("/config.json", "r");
  if (!f) {
    Serial.println("Keine config.json, nutze Defaults");
    return;
  }

  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, f);
  f.close();

  if (err) {
    Serial.print("config.json Parse-Fehler: ");
    Serial.println(err.c_str());
    return;
  }

  strlcpy(config.wifiSSID, doc["ssid"] | "Helios", sizeof(config.wifiSSID));
  strlcpy(config.wifiPass, doc["pass"] | "", sizeof(config.wifiPass));
  config.useDHCP = doc["dhcp"] | true;
  strlcpy(config.staticIP, doc["ip"] | "", sizeof(config.staticIP));
  strlcpy(config.gateway, doc["gw"] | "", sizeof(config.gateway));
  strlcpy(config.subnet, doc["sn"] | "255.255.255.0", sizeof(config.subnet));
  strlcpy(config.dns, doc["dns"] | "", sizeof(config.dns));
  config.checkInterval = doc["interval"] | 60;
  config.utcOffset = doc["utcOffset"] | 1;
  config.failThreshold = doc["failThreshold"] | 3;
  // MQTT
  strlcpy(config.mqttBroker, doc["mqttBroker"] | "", sizeof(config.mqttBroker));
  config.mqttPort = doc["mqttPort"] | 1883;
  strlcpy(config.mqttUser, doc["mqttUser"] | "", sizeof(config.mqttUser));
  strlcpy(config.mqttPass, doc["mqttPass"] | "", sizeof(config.mqttPass));
  config.mpingInterval = doc["mpingInterval"] | 5;
  config.mpingWindow = doc["mpingWindow"] | 25;
  config.mpingMinReplies = doc["mpingMinReplies"] | 4;
  // Speaker
  config.speakerEnabled = doc["speakerEnabled"] | true;
  strlcpy(config.failMelody, doc["failMelody"] | "", sizeof(config.failMelody));
  strlcpy(config.okMelody, doc["okMelody"] | "", sizeof(config.okMelody));
  // Display
  config.displayTimeout = doc["displayTimeout"] | 0;

  Serial.println("Config geladen");
}

void saveConfig() {
  JsonDocument doc;
  doc["ssid"] = config.wifiSSID;
  doc["pass"] = config.wifiPass;
  doc["dhcp"] = config.useDHCP;
  doc["ip"] = config.staticIP;
  doc["gw"] = config.gateway;
  doc["sn"] = config.subnet;
  doc["dns"] = config.dns;
  doc["interval"] = config.checkInterval;
  doc["utcOffset"] = config.utcOffset;
  doc["failThreshold"] = config.failThreshold;
  // MQTT
  doc["mqttBroker"] = config.mqttBroker;
  doc["mqttPort"] = config.mqttPort;
  doc["mqttUser"] = config.mqttUser;
  doc["mqttPass"] = config.mqttPass;
  doc["mpingInterval"] = config.mpingInterval;
  doc["mpingWindow"] = config.mpingWindow;
  doc["mpingMinReplies"] = config.mpingMinReplies;
  // Speaker
  doc["speakerEnabled"] = config.speakerEnabled;
  doc["failMelody"] = config.failMelody;
  doc["okMelody"] = config.okMelody;
  // Display
  doc["displayTimeout"] = config.displayTimeout;

  fs::File f = LittleFS.open("/config.json", "w");
  if (!f) {
    Serial.println("config.json Schreibfehler!");
    return;
  }
  serializeJson(doc, f);
  f.close();
  Serial.println("Config gespeichert");
}

// --- Devices laden/speichern ---

void loadDevices() {
  deviceCount = 0;
  memset(devices, 0, sizeof(devices));

  fs::File f = LittleFS.open("/devices.json", "r");
  if (!f) {
    Serial.println("Keine devices.json");
    return;
  }

  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, f);
  f.close();

  if (err) {
    Serial.print("devices.json Parse-Fehler: ");
    Serial.println(err.c_str());
    return;
  }

  JsonArray arr = doc.as<JsonArray>();
  int i = 0;
  for (JsonObject obj : arr) {
    if (i >= MAX_DEVICES) break;
    strlcpy(devices[i].name, obj["name"] | "", sizeof(devices[i].name));
    strlcpy(devices[i].ip, obj["ip"] | "", sizeof(devices[i].ip));
    int t = obj["type"] | 0;
    devices[i].checkType = t == 2 ? CHECK_MPING : (t == 1 ? CHECK_TCP : CHECK_PING);
    devices[i].tcpPort = obj["port"] | 80;
    strlcpy(devices[i].mqttTopic, obj["topic"] | "", sizeof(devices[i].mqttTopic));
    devices[i].mpingReplyCount = 0;
    devices[i].mpingWindowStart = 0;
    devices[i].status = STATUS_UNKNOWN;
    devices[i].failCount = 0;
    devices[i].totalFails = 0;
    devices[i].lastOkTime = 0;
    devices[i].paused = obj["paused"] | false;
    devices[i].active = true;
    i++;
  }
  deviceCount = i;
  Serial.printf("Devices geladen: %d\n", deviceCount);
}

void saveDevices() {
  JsonDocument doc;
  JsonArray arr = doc.to<JsonArray>();

  for (int i = 0; i < MAX_DEVICES; i++) {
    if (!devices[i].active) continue;
    JsonObject obj = arr.add<JsonObject>();
    obj["name"] = devices[i].name;
    obj["ip"] = devices[i].ip;
    obj["type"] = (int)devices[i].checkType;
    obj["port"] = devices[i].tcpPort;
    obj["paused"] = devices[i].paused;
    if (devices[i].checkType == CHECK_MPING) {
      obj["topic"] = devices[i].mqttTopic;
    }
  }

  fs::File f = LittleFS.open("/devices.json", "w");
  if (!f) {
    Serial.println("devices.json Schreibfehler!");
    return;
  }
  serializeJson(doc, f);
  f.close();
  Serial.println("Devices gespeichert");
}

// Anzahl aktiver Geraete zaehlen
int countActiveDevices() {
  int count = 0;
  for (int i = 0; i < MAX_DEVICES; i++) {
    if (devices[i].active) count++;
  }
  deviceCount = count;
  return count;
}

#endif
