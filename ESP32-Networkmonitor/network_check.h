#ifndef NETWORK_CHECK_H
#define NETWORK_CHECK_H

#include <WiFi.h>
#include <ESP32Ping.h>
#include "config.h"

void triggerOkFlash();  // definiert in .ino
void speakerPlayFail(); // definiert in speaker.h
void speakerPlayOk();   // definiert in speaker.h
void updateSingleDevice(int deviceIdx); // definiert in display.h

// Index des gerade geprüften Geraets (-1 = keins)
int checkingDeviceIndex = -1;
int lastCheckedDeviceIndex = -1;

// Naechsten aktiven, nicht-pausierten Slot finden (ab startIdx)
int findNextActiveDevice(int startIdx) {
  for (int i = 0; i < MAX_DEVICES; i++) {
    int idx = (startIdx + i) % MAX_DEVICES;
    if (devices[idx].active && !devices[idx].paused) return idx;
  }
  return -1;
}

// TCP Connect Check (gibt Antwortzeit in ms zurueck, 0 = fehlgeschlagen)
uint16_t checkTCP(const char* ip, uint16_t port) {
  WiFiClient client;
  client.setTimeout(2);  // 2 Sekunden
  unsigned long t0 = millis();
  bool ok = client.connect(ip, port);
  uint16_t rt = ok ? (uint16_t)(millis() - t0) : 0;
  client.stop();
  return ok ? rt : 0;
}

// Ping Check (gibt Antwortzeit in ms zurueck, 0 = fehlgeschlagen)
uint16_t checkPing(const char* ip) {
  IPAddress addr;
  if (!addr.fromString(ip)) return 0;
  if (Ping.ping(addr, 5)) {
    return (uint16_t)Ping.averageTime();
  }
  return 0;
}

// Ein Geraet pruefen, gibt Device-Index zurueck (-1 wenn nichts geprueft)
int checkNextDevice() {
  if (deviceCount == 0) return -1;

  // Naechstes PING/TCP-Geraet finden (MPING wird von mqttLoop verwaltet)
  int idx = -1;
  for (int attempts = 0; attempts < MAX_DEVICES; attempts++) {
    int candidate = findNextActiveDevice(currentCheckIndex);
    if (candidate < 0) return -1;
    currentCheckIndex = (candidate + 1) % MAX_DEVICES;
    if (devices[candidate].checkType != CHECK_MPING) {
      idx = candidate;
      break;
    }
  }
  if (idx < 0) return -1;

  checkingDeviceIndex = idx;
  Device& dev = devices[idx];

  // Zeile blau hinterlegen BEVOR der Check blockiert
  updateSingleDevice(idx);

  Serial.printf("Pruefe: %s (%s) ", dev.name, dev.ip);

  uint16_t rt = 0;
  if (dev.checkType == CHECK_TCP) {
    Serial.printf("TCP:%d ", dev.tcpPort);
    rt = checkTCP(dev.ip, dev.tcpPort);
  } else {
    Serial.print("PING ");
    rt = checkPing(dev.ip);
  }
  bool success = (rt > 0);

  DeviceStatus prevStatus = dev.status;

  if (success) {
    dev.failCount = 0;
    dev.status = STATUS_OK;
    dev.responseTime = rt;
    dev.lastOkTime = time(nullptr);
    Serial.printf("-> OK (%dms)\n", rt);
    triggerOkFlash();
    if (prevStatus == STATUS_FAIL) speakerPlayOk();
  } else {
    dev.failCount++;
    dev.totalFails++;
    if (dev.failCount >= config.failThreshold) {
      dev.status = STATUS_FAIL;
      Serial.println("-> FAIL");
      if (prevStatus != STATUS_FAIL) speakerPlayFail();
    } else {
      dev.status = STATUS_WARNING;
      Serial.printf("-> WARN (%d)\n", dev.failCount);
    }
  }

  lastCheckedDeviceIndex = idx;
  checkingDeviceIndex = -1;
  return idx;
}

// Pause zwischen Checks (ms) - jedes Geraet alle X Sekunden
unsigned long getCheckDelay() {
  return (unsigned long)config.checkInterval * 1000UL;
}

// Gesamt-Status ermitteln (pausierte Geraete ignorieren)
DeviceStatus getOverallStatus() {
  DeviceStatus worst = STATUS_UNKNOWN;
  bool hasOK = false;
  for (int i = 0; i < MAX_DEVICES; i++) {
    if (!devices[i].active) continue;
    if (devices[i].paused) continue;
    if (devices[i].status == STATUS_FAIL) return STATUS_FAIL;
    if (devices[i].status == STATUS_WARNING) worst = STATUS_WARNING;
    if (devices[i].status == STATUS_OK) hasOK = true;
  }
  if (worst == STATUS_WARNING) return STATUS_WARNING;
  if (hasOK) return STATUS_OK;
  return STATUS_UNKNOWN;
}

#endif
