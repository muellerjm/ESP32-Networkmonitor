#ifndef MQTT_H
#define MQTT_H

#include <PubSubClient.h>
#include <WiFi.h>
#include "config.h"

extern WiFiClient mqttWifiClient;
extern PubSubClient mqttClient;
extern void updateSingleDevice(int deviceIdx);
extern void updateDisplay();
extern void speakerPlayFail();
extern void speakerPlayOk();

// Forward declarations
void mqttSubscribeAll();

// Timing
unsigned long mqttLastConnectAttempt = 0;
unsigned long mqttLastPingTime = 0;

// MQTT Callback - eingehende Nachrichten verarbeiten
void mqttCallback(char* topic, byte* payload, unsigned int length) {
  // Pruefen ob Topic auf /reply endet
  String t = String(topic);
  if (!t.endsWith("/reply")) return;

  // Basis-Topic extrahieren (ohne /reply)
  String baseTopic = t.substring(0, t.length() - 6);

  // Passendes Geraet finden
  for (int i = 0; i < MAX_DEVICES; i++) {
    if (!devices[i].active) continue;
    if (devices[i].checkType != CHECK_MPING) continue;
    if (baseTopic.equals(devices[i].mqttTopic)) {
      devices[i].mpingReplyCount++;
      Serial.printf("MPING Reply fuer '%s': %d\n", devices[i].name, devices[i].mpingReplyCount);
      return;
    }
  }
}

// MQTT Verbindung herstellen (nicht-blockierend)
bool mqttConnect() {
  if (strlen(config.mqttBroker) == 0) return false;
  if (mqttClient.connected()) return true;

  // Nicht oefter als alle 5 Sekunden versuchen
  if (millis() - mqttLastConnectAttempt < 5000) return false;
  mqttLastConnectAttempt = millis();

  mqttClient.setServer(config.mqttBroker, config.mqttPort);
  mqttClient.setCallback(mqttCallback);

  Serial.printf("MQTT Verbinde mit %s:%d...\n", config.mqttBroker, config.mqttPort);

  bool ok;
  if (strlen(config.mqttUser) > 0) {
    ok = mqttClient.connect("ESP32-Networkmonitor", config.mqttUser, config.mqttPass);
  } else {
    ok = mqttClient.connect("ESP32-Networkmonitor");
  }

  if (ok) {
    Serial.println("MQTT verbunden");
    // Alle MPING Topics subscriben
    mqttSubscribeAll();
  } else {
    Serial.printf("MQTT Fehler: %d\n", mqttClient.state());
  }
  return ok;
}

// Alle MPING-Reply-Topics subscriben
void mqttSubscribeAll() {
  for (int i = 0; i < MAX_DEVICES; i++) {
    if (!devices[i].active) continue;
    if (devices[i].checkType != CHECK_MPING) continue;
    if (strlen(devices[i].mqttTopic) == 0) continue;

    String replyTopic = String(devices[i].mqttTopic) + "/reply";
    mqttClient.subscribe(replyTopic.c_str());
    Serial.printf("MQTT Subscribe: %s\n", replyTopic.c_str());

    // Fenster initialisieren
    if (devices[i].mpingWindowStart == 0) {
      devices[i].mpingWindowStart = millis();
      devices[i].mpingReplyCount = 0;
    }
  }
}

// MQTT Loop - aus main loop() aufrufen
void mqttLoop() {
  if (strlen(config.mqttBroker) == 0) return;

  // Verbindung pruefen/herstellen
  if (!mqttClient.connected()) {
    mqttConnect();
    if (!mqttClient.connected()) return;
  }

  // Eingehende Nachrichten verarbeiten
  mqttClient.loop();

  unsigned long now = millis();

  // Periodisch "mping" senden
  if (now - mqttLastPingTime >= (unsigned long)config.mpingInterval * 1000UL) {
    mqttLastPingTime = now;

    for (int i = 0; i < MAX_DEVICES; i++) {
      if (!devices[i].active) continue;
      if (devices[i].checkType != CHECK_MPING) continue;
      if (strlen(devices[i].mqttTopic) == 0) continue;

      mqttClient.publish(devices[i].mqttTopic, "mping");
      Serial.printf("MPING gesendet: %s\n", devices[i].mqttTopic);
    }
  }

  // Fenster-Auswertung pro Geraet
  unsigned long windowMs = (unsigned long)config.mpingWindow * 1000UL;

  for (int i = 0; i < MAX_DEVICES; i++) {
    if (!devices[i].active) continue;
    if (devices[i].checkType != CHECK_MPING) continue;
    if (devices[i].mpingWindowStart == 0) {
      devices[i].mpingWindowStart = now;
      continue;
    }

    if (now - devices[i].mpingWindowStart >= windowMs) {
      // Fenster abgelaufen - auswerten
      uint8_t replies = devices[i].mpingReplyCount;
      DeviceStatus prevStatus = devices[i].status;

      if (replies >= config.mpingMinReplies) {
        devices[i].status = STATUS_OK;
        devices[i].lastOkTime = time(nullptr);
        devices[i].failCount = 0;
        Serial.printf("MPING %s: OK (%d replies)\n", devices[i].name, replies);
        if (prevStatus == STATUS_FAIL) speakerPlayOk();
      } else {
        devices[i].failCount++;
        if (replies == 0) devices[i].totalFails++;
        if (devices[i].failCount >= 3) {
          devices[i].status = STATUS_FAIL;
          Serial.printf("MPING %s: FAIL (%d replies, fail %d)\n", devices[i].name, replies, devices[i].failCount);
          if (prevStatus != STATUS_FAIL) speakerPlayFail();
        } else {
          devices[i].status = STATUS_WARNING;
          Serial.printf("MPING %s: WARN (%d replies, fail %d)\n", devices[i].name, replies, devices[i].failCount);
        }
      }

      // Zaehler und Fenster reset
      devices[i].mpingReplyCount = 0;
      devices[i].mpingWindowStart = now;

      // Display aktualisieren
      updateSingleDevice(i);
    }
  }
}

#endif
