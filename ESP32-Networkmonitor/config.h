#ifndef CONFIG_H
#define CONFIG_H

#include <time.h>

// --- Hardware Pins ---
#define TFT_BL    27
#define LED_R      4
#define LED_G     16
#define LED_B     17
#define SPEAKER_PIN 26
#define TOUCH_IRQ    36

// --- Display ---
#define SCREEN_W  480
#define SCREEN_H  320

// --- Geraete ---
#define MAX_DEVICES 50

enum CheckType  { CHECK_PING, CHECK_TCP, CHECK_MPING };
enum DeviceStatus { STATUS_UNKNOWN, STATUS_OK, STATUS_WARNING, STATUS_FAIL };

struct Device {
  char name[32];
  char ip[16];
  CheckType checkType;
  uint16_t tcpPort;       // nur bei CHECK_TCP
  char mqttTopic[48];     // nur bei CHECK_MPING
  uint8_t mpingReplyCount;     // Antwort-Zaehler im aktuellen Fenster
  unsigned long mpingWindowStart; // Fenster-Startzeit (millis)
  DeviceStatus status;
  uint8_t failCount;      // konsekutive Fehlschlaege (< failThreshold=WARN, >=FAIL)
  uint16_t totalFails;    // Gesamtzahl Fehlschlaege seit Boot
  uint16_t responseTime;  // letzte Antwortzeit in ms
  time_t lastOkTime;      // Zeitpunkt des letzten OK (epoch)
  bool active;            // Slot belegt?
  bool paused;            // Check pausiert?
};

struct Config {
  char wifiSSID[33];
  char wifiPass[65];
  bool useDHCP;
  char staticIP[16];
  char gateway[16];
  char subnet[16];
  char dns[16];
  uint16_t checkInterval;  // Sekunden (Standard: 60)
  int8_t utcOffset;        // Stunden Offset zu UTC (z.B. 1 = CET, 2 = CEST)
  uint8_t failThreshold;   // Fehlversuche bis FAIL (Standard: 3, darunter WARNING)
  // MQTT
  char mqttBroker[64];
  uint16_t mqttPort;       // Standard: 1883
  char mqttUser[33];
  char mqttPass[33];
  // MPING
  uint8_t mpingInterval;   // Sekunden zwischen pings (Standard: 5)
  uint8_t mpingWindow;     // Fenstergroesse in Sekunden (Standard: 25)
  uint8_t mpingMinReplies; // Min. Antworten fuer OK (Standard: 4)
  // Speaker
  bool speakerEnabled;
  char failMelody[128];    // RTTTL fuer FAIL-Event
  char okMelody[128];      // RTTTL fuer OK-nach-FAIL-Event
  // Display
  uint16_t displayTimeout; // Sekunden bis Display aus (0 = deaktiviert)
};

// --- Globale Variablen ---
extern Device devices[MAX_DEVICES];
extern Config config;
extern int deviceCount;       // Anzahl aktiver Geraete
extern int currentCheckIndex; // Round-Robin Index
extern unsigned long lastCheckTime;

#endif
