#ifndef DISPLAY_H
#define DISPLAY_H

#include <TFT_eSPI.h>
#include <PubSubClient.h>
#include "config.h"

extern TFT_eSPI tft;
extern PubSubClient mqttClient;

// Display Layout Konstanten
#define HEADER_H      30
#define COL_HEADER_H  20
#define ROW_H         22
#define ROWS_VISIBLE  12
#define CONTENT_Y     (HEADER_H + COL_HEADER_H)

// Spalten-Positionen
#define COL_NAME    5
#define COL_IP    175
#define COL_RT    310
#define COL_FAILS 365
#define COL_STATUS 420

// Spaltenbreiten (fuer setTextPadding)
#define COL_NAME_W  (COL_IP - COL_NAME)
#define COL_IP_W    (COL_RT - COL_IP)
#define COL_RT_W    (COL_FAILS - COL_RT)
#define COL_FAILS_W (COL_STATUS - COL_FAILS)
#define COL_STATUS_W (SCREEN_W - COL_STATUS)

// Scroll
int scrollOffset = 0;
bool failDisplayMode = false; // true = nur FAIL-Geraete anzeigen

// Header-Cache (Flicker-Vermeidung)
int cachedOkCount = -1;
int cachedDeviceCount = -1;
DeviceStatus cachedOverall = STATUS_UNKNOWN;
int8_t cachedMqttState = -1; // -1=nicht konfiguriert, 0=disconnected, 1=connected

// Flag fuer thread-sichere Display-Updates aus Webserver-Kontext
volatile bool displayNeedsUpdate = false;

// Status-Farben
uint16_t statusColor(DeviceStatus s) {
  switch (s) {
    case STATUS_OK:      return TFT_GREEN;
    case STATUS_WARNING: return TFT_YELLOW;
    case STATUS_FAIL:    return TFT_RED;
    default:             return TFT_DARKGREY;
  }
}

const char* statusText(DeviceStatus s) {
  switch (s) {
    case STATUS_OK:      return "OK";
    case STATUS_WARNING: return "WARN";
    case STATUS_FAIL:    return "FAIL";
    default:             return "---";
  }
}

// Zeit formatieren (HH:MM:SS)
void formatTime(time_t t, char* buf, size_t len) {
  if (t == 0) {
    strlcpy(buf, "--:--", len);
    return;
  }
  struct tm* ti = localtime(&t);
  snprintf(buf, len, "%02d:%02d:%02d", ti->tm_hour, ti->tm_min, ti->tm_sec);
}

// Header zeichnen (voll)
void drawHeaderFull() {
  tft.fillRect(0, 0, SCREEN_W, HEADER_H, TFT_NAVY);
  tft.setTextColor(TFT_WHITE, TFT_NAVY);
  tft.setTextSize(1);
  tft.setTextFont(2);

  // Titel
  tft.setCursor(5, 6);
  tft.print("Networkmonitor");

  // IP
  tft.setCursor(170, 6);
  tft.print("IP: ");
  tft.print(WiFi.localIP().toString());

  // MQTT Status
  if (strlen(config.mqttBroker) > 0) {
    bool mc = mqttClient.connected();
    tft.setTextPadding(50);
    tft.setTextColor(mc ? TFT_GREEN : TFT_RED, TFT_NAVY);
    tft.drawString(mc ? "MQTT OK" : "MQTT !", 310, 6);
    tft.setTextPadding(0);
    cachedMqttState = mc ? 1 : 0;
  } else {
    cachedMqttState = -1;
  }

  // Zaehler + Status (pausierte ignorieren)
  int okCount = 0;
  int activeCount = 0;
  for (int i = 0; i < MAX_DEVICES; i++) {
    if (!devices[i].active) continue;
    if (devices[i].paused) continue;
    activeCount++;
    if (devices[i].status == STATUS_OK) okCount++;
  }
  DeviceStatus overall = getOverallStatus();

  tft.setTextPadding(110);
  tft.setTextColor(TFT_WHITE, TFT_NAVY);
  char hBuf[20];
  snprintf(hBuf, sizeof(hBuf), "[%d/%d] %s", okCount, activeCount, statusText(overall));
  tft.drawString(hBuf, 370, 6);
  // Status-Wort farbig ueberzeichnen
  int xOff = 370 + tft.textWidth(hBuf) - tft.textWidth(statusText(overall));
  tft.setTextPadding(0);
  tft.setTextColor(statusColor(overall), TFT_NAVY);
  tft.drawString(statusText(overall), xOff, 6);

  cachedOkCount = okCount;
  cachedDeviceCount = activeCount;
  cachedOverall = overall;
  tft.setTextFont(1);
}

// Header nur bei Aenderung aktualisieren
void drawHeader() {
  int okCount = 0;
  int activeCount = 0;
  for (int i = 0; i < MAX_DEVICES; i++) {
    if (!devices[i].active) continue;
    if (devices[i].paused) continue;
    activeCount++;
    if (devices[i].status == STATUS_OK) okCount++;
  }
  DeviceStatus overall = getOverallStatus();

  // MQTT Status pruefen
  int8_t mqttState = -1;
  if (strlen(config.mqttBroker) > 0) {
    mqttState = mqttClient.connected() ? 1 : 0;
  }

  if (okCount == cachedOkCount && activeCount == cachedDeviceCount && overall == cachedOverall && mqttState == cachedMqttState) {
    return; // Keine Aenderung
  }

  tft.setTextSize(1);
  tft.setTextFont(2);

  // MQTT Status aktualisieren
  if (mqttState != cachedMqttState && mqttState >= 0) {
    tft.setTextPadding(50);
    tft.setTextColor(mqttState ? TFT_GREEN : TFT_RED, TFT_NAVY);
    tft.drawString(mqttState ? "MQTT OK" : "MQTT !", 310, 6);
    tft.setTextPadding(0);
    cachedMqttState = mqttState;
  }

  // Zaehler-Bereich neu zeichnen
  tft.setTextPadding(110);
  tft.setTextColor(TFT_WHITE, TFT_NAVY);
  char hBuf[20];
  snprintf(hBuf, sizeof(hBuf), "[%d/%d] %s", okCount, activeCount, statusText(overall));
  tft.drawString(hBuf, 370, 6);
  int xOff = 370 + tft.textWidth(hBuf) - tft.textWidth(statusText(overall));
  tft.setTextPadding(0);
  tft.setTextColor(statusColor(overall), TFT_NAVY);
  tft.drawString(statusText(overall), xOff, 6);

  cachedOkCount = okCount;
  cachedDeviceCount = activeCount;
  cachedOverall = overall;
  tft.setTextFont(1);
}

// Spalten-Header
void drawColumnHeader() {
  int y = HEADER_H;
  tft.fillRect(0, y, SCREEN_W, COL_HEADER_H, TFT_DARKGREY);
  tft.setTextColor(TFT_WHITE, TFT_DARKGREY);
  tft.setTextSize(1);
  tft.setTextFont(2);

  tft.setCursor(COL_NAME, y + 2);
  tft.print("Name");
  tft.setCursor(COL_IP, y + 2);
  tft.print("IP");
  tft.setCursor(COL_RT, y + 2);
  tft.print("ms");
  tft.setCursor(COL_FAILS, y + 2);
  tft.print("Fail");
  tft.setCursor(COL_STATUS, y + 2);
  tft.print("Status");
  tft.setTextFont(1);
}

// Eine Geraetezeile zeichnen (flicker-frei mit setTextPadding)
void drawDeviceRow(int row, int deviceIdx) {
  int y = CONTENT_Y + row * ROW_H;
  Device& dev = devices[deviceIdx];

  uint16_t bg = (deviceIdx == checkingDeviceIndex) ? TFT_NAVY : TFT_BLACK;
  uint16_t fg = statusColor(dev.status);
  tft.fillRect(0, y, COL_NAME, ROW_H, bg); // linker Rand
  tft.setTextSize(1);
  tft.setTextFont(2);
  tft.setTextDatum(TL_DATUM);

  // Name
  tft.setTextPadding(COL_NAME_W);
  tft.setTextColor(TFT_WHITE, bg);
  tft.drawString(dev.name, COL_NAME, y + 3);

  // IP / Topic
  tft.setTextPadding(COL_IP_W);
  if (dev.checkType == CHECK_MPING) {
    char topicShort[17];
    strlcpy(topicShort, dev.mqttTopic, sizeof(topicShort));
    tft.drawString(topicShort, COL_IP, y + 3);
  } else {
    tft.drawString(dev.ip, COL_IP, y + 3);
  }

  // Antwortzeit
  tft.setTextPadding(COL_RT_W);
  if (dev.responseTime > 0) {
    tft.setTextColor(dev.responseTime < 50 ? TFT_GREEN : dev.responseTime < 200 ? TFT_YELLOW : TFT_RED, bg);
    char rtBuf[8];
    snprintf(rtBuf, sizeof(rtBuf), "%d", dev.responseTime);
    tft.drawString(rtBuf, COL_RT, y + 3);
  } else {
    tft.setTextColor(TFT_DARKGREY, bg);
    tft.drawString("-", COL_RT, y + 3);
  }

  // Fail-Zaehler
  tft.setTextPadding(COL_FAILS_W);
  tft.setTextColor(dev.totalFails > 0 ? TFT_RED : TFT_DARKGREY, bg);
  char failBuf[8];
  snprintf(failBuf, sizeof(failBuf), "%d", dev.totalFails);
  tft.drawString(failBuf, COL_FAILS, y + 3);

  // Status (farbig)
  tft.setTextPadding(COL_STATUS_W);
  if (dev.paused) {
    tft.setTextColor(TFT_DARKGREY, bg);
    tft.drawString("PAUSE", COL_STATUS, y + 3);
  } else {
    tft.setTextColor(fg, bg);
    tft.drawString(statusText(dev.status), COL_STATUS, y + 3);
  }

  tft.setTextPadding(0);
  tft.setTextFont(1);
}

// FAIL-Geraete zaehlen (pausierte ignorieren)
int countFailDevices() {
  int n = 0;
  for (int i = 0; i < MAX_DEVICES; i++) {
    if (devices[i].active && !devices[i].paused && devices[i].status == STATUS_FAIL) n++;
  }
  return n;
}

// Komplette Geraete-Liste zeichnen
// Bei FAIL-Geraeten: nur diese anzeigen. Sonst: normale Seite ab scrollOffset.
void drawDeviceList() {
  // Geraete-Indices sammeln (je nach Modus)
  int indices[MAX_DEVICES];
  int total = 0;

  failDisplayMode = (countFailDevices() > 0);

  if (failDisplayMode) {
    for (int i = 0; i < MAX_DEVICES; i++) {
      if (devices[i].active && devices[i].status == STATUS_FAIL)
        indices[total++] = i;
    }
  } else {
    for (int i = 0; i < MAX_DEVICES; i++) {
      if (devices[i].active) indices[total++] = i;
    }
  }

  if (total == 0) {
    tft.fillRect(0, CONTENT_Y, SCREEN_W, SCREEN_H - CONTENT_Y, TFT_BLACK);
    tft.setTextColor(TFT_DARKGREY, TFT_BLACK);
    tft.setTextSize(1);
    tft.setTextFont(2);
    tft.setCursor(100, 150);
    tft.print("Keine Geraete konfiguriert");
    tft.setTextFont(1);
    return;
  }

  // Scroll-Offset begrenzen
  int maxOffset = total > ROWS_VISIBLE ? total - ROWS_VISIBLE : 0;
  if (scrollOffset < 0) scrollOffset = 0;
  if (scrollOffset > maxOffset) scrollOffset = maxOffset;

  // Sichtbare Zeilen zeichnen (ueberschreibt alten Inhalt via setTextPadding)
  int rowsToShow = min(ROWS_VISIBLE, total - scrollOffset);
  for (int r = 0; r < rowsToShow; r++) {
    drawDeviceRow(r, indices[scrollOffset + r]);
  }

  // Restliche Zeilen-Slots loeschen (letzte Seite mit weniger als 12 Geraeten)
  for (int r = rowsToShow; r < ROWS_VISIBLE; r++) {
    int y = CONTENT_Y + r * ROW_H;
    tft.fillRect(0, y, SCREEN_W, ROW_H, TFT_BLACK);
  }

  // Indikator (mit Padding → flicker-frei)
  tft.setTextFont(2);
  tft.setTextPadding(80);
  tft.setTextColor(TFT_DARKGREY, TFT_BLACK);
  if (failDisplayMode) {
    char buf[12];
    snprintf(buf, sizeof(buf), "FAIL %d", total);
    tft.drawString(buf, SCREEN_W - 80, SCREEN_H - 12);
  } else if (total > ROWS_VISIBLE) {
    char buf[8];
    int page = scrollOffset / ROWS_VISIBLE + 1;
    int pages = (total + ROWS_VISIBLE - 1) / ROWS_VISIBLE;
    snprintf(buf, sizeof(buf), "%d/%d", page, pages);
    tft.drawString(buf, SCREEN_W - 40, SCREEN_H - 12);
  } else {
    tft.drawString("", SCREEN_W - 80, SCREEN_H - 12);
  }
  tft.setTextPadding(0);
  tft.setTextFont(1);
}

// Komplettes Monitor-Display zeichnen
void drawMonitorScreen() {
  tft.fillScreen(TFT_BLACK);
  cachedOkCount = -1; // Force full redraw
  drawHeaderFull();
  drawColumnHeader();
  drawDeviceList();
}

// Display aktualisieren (Header + Liste) - voller Redraw
void updateDisplay() {
  drawHeader();
  drawDeviceList();
}

// Einzelnes Geraet aktualisiert - Scroll-Logik + FAIL-Prioritaet
void updateSingleDevice(int deviceIdx) {
  bool hasFail = (countFailDevices() > 0);

  if (hasFail) {
    // FAIL-Modus: komplette Liste mit nur FAIL-Geraeten
    if (!failDisplayMode) {
      // Wechsel in FAIL-Modus → Offset zurueck, voller Redraw
      scrollOffset = 0;
    }
    drawDeviceList();
    drawHeader();
    return;
  }

  // Kein FAIL → normaler Modus
  if (failDisplayMode) {
    // Wechsel aus FAIL-Modus zurueck → voller Redraw noetig
    failDisplayMode = false;
  }

  // Position des geprüften Geraets in der aktiven Liste finden
  int activeIndices[MAX_DEVICES];
  int total = 0;
  int devicePos = -1;
  for (int i = 0; i < MAX_DEVICES; i++) {
    if (devices[i].active) {
      if (i == deviceIdx) devicePos = total;
      activeIndices[total++] = i;
    }
  }

  if (devicePos < 0) { drawHeader(); return; }

  // Ziel-Seite berechnen
  int targetPage = devicePos / ROWS_VISIBLE;
  int targetOffset = targetPage * ROWS_VISIBLE;

  if (targetOffset != scrollOffset) {
    // Seitenwechsel → volle Liste neu zeichnen
    scrollOffset = targetOffset;
    drawDeviceList();
  } else {
    // Gleiche Seite → nur die eine Zeile aktualisieren
    int row = devicePos - scrollOffset;
    drawDeviceRow(row, deviceIdx);
  }

  drawHeader();
}

// Info-Screen beim Boot
void drawBootScreen(const char* status) {
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_CYAN, TFT_BLACK);
  tft.setTextSize(2);
  tft.setCursor(10, 10);
  tft.println("ESP32-Networkmonitor");
  tft.drawFastHLine(10, 35, 460, TFT_CYAN);

  tft.setTextColor(TFT_DARKGREY, TFT_BLACK);
  tft.setTextSize(1);
  tft.setCursor(10, 42);
  tft.println("Software erstellt von Joachim Mueller und Kumpel Claude");

  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(2);
  tft.setCursor(10, 70);
  tft.println(status);
}

void drawBootInfo() {
  tft.fillRect(10, 90, 460, 230, TFT_BLACK);

  tft.setTextColor(TFT_GREEN, TFT_BLACK);
  tft.setTextSize(2);
  tft.setCursor(10, 90);
  tft.println("Verbunden!");

  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setCursor(10, 130);
  tft.print("IP: ");
  tft.setTextColor(TFT_GREEN, TFT_BLACK);
  tft.setTextSize(3);
  tft.println(WiFi.localIP().toString());

  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(2);
  tft.setCursor(10, 170);
  tft.print("SSID: ");
  tft.println(config.wifiSSID);

  tft.setCursor(10, 200);
  tft.print("RSSI: ");
  tft.print(WiFi.RSSI());
  tft.println(" dBm");

  tft.setCursor(10, 230);
  tft.print("Geraete: ");
  tft.println(deviceCount);

  tft.setTextColor(TFT_DARKGREY, TFT_BLACK);
  tft.setTextSize(1);
  tft.setCursor(10, 270);
  tft.print("Webinterface: http://");
  tft.println(WiFi.localIP().toString());

  tft.setCursor(10, 290);
  tft.println("Monitor startet in 5 Sekunden...");
}

#endif
