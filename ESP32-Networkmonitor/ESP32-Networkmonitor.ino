/*
 * ESP32-Networkmonitor - ESP32-3248S035 (3.5" CYD USB-C)
 * Display: ST7796 480x320, Touch: XPT2046
 * RGB LED: R=GPIO4, G=GPIO17, B=GPIO16
 *
 * Board: ESP32 Dev Module
 * Bibliotheken: TFT_eSPI, ESPAsyncWebServer, AsyncTCP,
 *               ArduinoJson, ESP32Ping, LittleFS
 */

#include <WiFi.h>
#include <ArduinoOTA.h>
#include <TFT_eSPI.h>
#include <PubSubClient.h>
#include <esp_task_wdt.h>

#define WDT_TIMEOUT 15  // Watchdog Timeout in Sekunden

#include "config.h"

// Globale Variablen (deklariert in config.h als extern)
Device devices[MAX_DEVICES];
Config config;
int deviceCount = 0;
int currentCheckIndex = 0;
unsigned long lastCheckTime = 0;

TFT_eSPI tft = TFT_eSPI();

// Display Power Management
bool displayOn = true;
unsigned long lastDisplayActivity = 0;

// MQTT Client
WiFiClient mqttWifiClient;
PubSubClient mqttClient(mqttWifiClient);

// Module einbinden (Reihenfolge wichtig!)
#include "storage.h"
#include "speaker.h"
#include "network_check.h"
#include "display.h"
#include "webserver.h"
#include "mqtt.h"

// --- LED ---
void ledColor(bool r, bool g, bool b) {
  digitalWrite(LED_R, !r);  // active low
  digitalWrite(LED_G, !g);
  digitalWrite(LED_B, !b);
}

// --- Display Power ---
void displayWake() {
  if (!displayOn) {
    digitalWrite(TFT_BL, HIGH);
    displayOn = true;
    drawMonitorScreen();
  }
  lastDisplayActivity = millis();
}

void displaySleep() {
  if (displayOn) {
    digitalWrite(TFT_BL, LOW);
    displayOn = false;
  }
}

// --- WiFi verbinden ---
bool connectWiFi() {
  WiFi.mode(WIFI_STA);

  if (!config.useDHCP && strlen(config.staticIP) > 0) {
    IPAddress ip, gw, sn, dns;
    ip.fromString(config.staticIP);
    gw.fromString(config.gateway);
    sn.fromString(config.subnet);
    if (strlen(config.dns) > 0) {
      dns.fromString(config.dns);
      WiFi.config(ip, gw, sn, dns);
    } else {
      WiFi.config(ip, gw, sn);
    }
  }

  WiFi.begin(config.wifiSSID, config.wifiPass);
  Serial.printf("Verbinde mit '%s'", config.wifiSSID);

  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 40) {
    ledColor(1, 0, 0);
    delay(250);
    ledColor(0, 0, 0);
    delay(250);
    Serial.print(".");
    tft.print(".");
    attempts++;
  }
  Serial.println();

  return WiFi.status() == WL_CONNECTED;
}

// --- OTA einrichten ---
void setupOTA() {
  ArduinoOTA.setHostname("ESP32-Networkmonitor");
  ArduinoOTA.setPassword("passota");

  ArduinoOTA.onStart([]() {
    esp_task_wdt_delete(NULL);  // Watchdog deaktivieren fuer OTA
    speakerStop();
    tft.fillScreen(TFT_BLACK);
    tft.setTextColor(TFT_YELLOW, TFT_BLACK);
    tft.setTextSize(2);
    tft.setCursor(10, 10);
    tft.println("OTA Update...");
    tft.fillRect(10, 50, 460, 30, TFT_DARKGREY);
    ledColor(1, 1, 0);
  });

  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
    static int lastPct = -1;
    int pct = progress / (total / 100);
    if (pct == lastPct) return;
    lastPct = pct;
    tft.fillRect(10, 50, (int)(460.0 * pct / 100), 30, TFT_GREEN);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.setTextSize(2);
    tft.setTextPadding(200);
    char buf[20];
    snprintf(buf, sizeof(buf), "Fortschritt: %3d%%", pct);
    tft.drawString(buf, 10, 90);
    tft.setTextPadding(0);
  });

  ArduinoOTA.onEnd([]() {
    tft.fillScreen(TFT_BLACK);
    tft.setTextColor(TFT_GREEN, TFT_BLACK);
    tft.setTextSize(3);
    tft.setCursor(10, 50);
    tft.println("Update fertig!");
    tft.setTextSize(2);
    tft.setCursor(10, 100);
    tft.println("Neustart...");
    ledColor(0, 1, 0);
  });

  ArduinoOTA.onError([](ota_error_t error) {
    tft.setTextColor(TFT_RED, TFT_BLACK);
    tft.setTextSize(2);
    tft.setCursor(10, 130);
    tft.print("OTA Fehler: ");
    tft.println(error);
    ledColor(1, 0, 0);
  });

  ArduinoOTA.begin();
  Serial.println("OTA bereit");
}

// --- LED Status aktualisieren ---
unsigned long ledFlashStart = 0;
#define LED_FLASH_MS 500

void triggerOkFlash() {
  ledColor(0, 1, 0);
  ledFlashStart = millis();
  Serial.println("LED: GRUEN Flash gestartet");
}

void updateLED() {
  // Gruener Flash aktiv? Nicht ueberschreiben
  if (ledFlashStart > 0 && millis() - ledFlashStart < LED_FLASH_MS) return;
  ledFlashStart = 0;

  DeviceStatus overall = getOverallStatus();

  switch (overall) {
    case STATUS_FAIL:
      ledColor(1, 0, 0);  // Dauerhaft rot
      break;
    case STATUS_WARNING:
      ledColor(1, 1, 0);  // Dauerhaft gelb
      break;
    default:
      ledColor(0, 0, 0);  // Aus
      break;
  }
}

// ============================================================
void setup() {
  Serial.begin(115200);
  Serial.println("\n=== ESP32-Networkmonitor Start ===");

  // LED Pins
  pinMode(LED_R, OUTPUT);
  pinMode(LED_G, OUTPUT);
  pinMode(LED_B, OUTPUT);

  // LED-Test VOR tft.init - GPIO direkt testen
  Serial.println("LED-Test VOR tft.init:");
  Serial.printf("  LED_R=GPIO%d, LED_G=GPIO%d, LED_B=GPIO%d\n", LED_R, LED_G, LED_B);

  Serial.println("  ROT (GPIO 4)");
  digitalWrite(LED_R, LOW); digitalWrite(LED_G, HIGH); digitalWrite(LED_B, HIGH);
  delay(800);

  Serial.println("  GRUEN (GPIO 17)");
  digitalWrite(LED_R, HIGH); digitalWrite(LED_G, LOW); digitalWrite(LED_B, HIGH);
  delay(800);

  Serial.println("  BLAU (GPIO 16)");
  digitalWrite(LED_R, HIGH); digitalWrite(LED_G, HIGH); digitalWrite(LED_B, LOW);
  delay(800);

  Serial.println("  ALLE AN");
  digitalWrite(LED_R, LOW); digitalWrite(LED_G, LOW); digitalWrite(LED_B, LOW);
  delay(800);

  digitalWrite(LED_R, HIGH); digitalWrite(LED_G, HIGH); digitalWrite(LED_B, HIGH);
  Serial.println("LED-Test fertig");

  // Backlight
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, HIGH);

  // Touch IRQ (active low)
  pinMode(TOUCH_IRQ, INPUT);

  // Display
  tft.init();
  tft.setRotation(1);  // Querformat
  tft.fillScreen(TFT_BLACK);

  drawBootScreen("Starte...");

  // LittleFS
  if (!storageInit()) {
    drawBootScreen("LittleFS Fehler!");
    ledColor(1, 0, 0);
    while (true) delay(1000);
  }

  // Config laden
  loadConfig();
  speakerInit();
  drawBootScreen("Verbinde mit WiFi...");

  // WiFi
  if (connectWiFi()) {
    Serial.printf("Verbunden! IP: %s\n", WiFi.localIP().toString().c_str());

    // NTP starten
    configTime(config.utcOffset * 3600, 0, "pool.ntp.org", "time.nist.gov");
    Serial.println("NTP konfiguriert");

    // Devices laden
    loadDevices();

    // Boot-Info anzeigen
    drawBootInfo();

    // OTA starten (immer aktiv)
    setupOTA();

    // Webserver starten
    setupWebServer();

    // MQTT verbinden (nicht-blockierend, retry in loop)
    mqttConnect();

    ledColor(0, 1, 0);

    // 5 Sekunden Boot-Screen zeigen
    unsigned long bootStart = millis();
    while (millis() - bootStart < 5000) {
      ArduinoOTA.handle();
      delay(10);
    }

    // Watchdog starten
    esp_task_wdt_config_t wdt_config = {
      .timeout_ms = WDT_TIMEOUT * 1000,
      .idle_core_mask = 0,
      .trigger_panic = true
    };
    esp_task_wdt_reconfigure(&wdt_config);
    esp_task_wdt_add(NULL);
    Serial.printf("Watchdog aktiv (%ds)\n", WDT_TIMEOUT);

    // Monitor-Screen starten
    drawMonitorScreen();
    lastCheckTime = millis();
    lastDisplayActivity = millis();

  } else {
    Serial.println("WiFi Verbindung fehlgeschlagen!");
    drawBootScreen("WiFi Fehler!");
    tft.setTextColor(TFT_RED, TFT_BLACK);
    tft.setTextSize(2);
    tft.setCursor(10, 100);
    tft.printf("SSID: %s", config.wifiSSID);
    tft.setCursor(10, 130);
    tft.println("Neustart in 10s...");
    ledColor(1, 0, 0);
    delay(10000);
    ESP.restart();
  }
}

// ============================================================
void loop() {
  // Watchdog fuettern
  esp_task_wdt_reset();

  // OTA immer pruefen
  ArduinoOTA.handle();

  // Speaker Loop
  speakerLoop();

  // MQTT Loop
  mqttLoop();

  // Touch-to-Wake: nur wenn Display aus
  if (!displayOn && tft.getTouchRawZ() > 20) {
    displayWake();
  }

  // Display Timeout
  if (displayOn && config.displayTimeout > 0) {
    if (millis() - lastDisplayActivity >= (unsigned long)config.displayTimeout * 1000UL) {
      displaySleep();
    }
  }

  // Display-Update aus Webserver-Kontext (thread-sicher)
  if (displayNeedsUpdate) {
    displayNeedsUpdate = false;
    if (displayOn) updateDisplay();
  }

  // Naechstes Geraet pruefen wenn Intervall abgelaufen
  unsigned long checkDelay = getCheckDelay();
  if (millis() - lastCheckTime >= checkDelay) {
    lastCheckTime = millis();
    int checked = checkNextDevice();
    if (checked >= 0) {
      // FAIL weckt Display auf
      if (devices[checked].status == STATUS_FAIL) {
        displayWake();
      }
      // Touch nach blockierendem Ping nochmal pruefen
      if (!displayOn && tft.getTouchRawZ() > 20) {
        displayWake();
      }
      if (displayOn) updateSingleDevice(checked);
      // Gruener Flash - blockierend, 500ms garantiert sichtbar
      if (devices[checked].status == STATUS_OK) {
        digitalWrite(LED_R, HIGH);  // R aus (active low)
        digitalWrite(LED_G, LOW);   // G an
        digitalWrite(LED_B, HIGH);  // B aus
        delay(500);
      }
    }
  }

  // LED aktualisieren
  updateLED();
}
