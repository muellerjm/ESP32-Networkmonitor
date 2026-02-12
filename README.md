# ESP32-Networkmonitor

Ein ESP32-basierter ESP32-Networkmonitor mit 3.5" TFT-Display, der Geraete im lokalen Netzwerk per Ping, TCP und MQTT ueberwacht und den Status in Echtzeit anzeigt.

Software erstellt von **Joachim Mueller** und **Kumpel Claude**.

## Hardware

| Komponente | Details |
|---|---|
| Board | ESP32-3248S035 (3.5" CYD, USB-C) |
| Display | ST7796, 480x320 Pixel, SPI (HSPI) |
| Touch | XPT2046 resistiv, SPI (CS=GPIO33) |
| RGB LED | Active-Low: R=GPIO4, G=GPIO17, B=GPIO16 |
| Speaker | Passiver Buzzer an GPIO26 (JST 1.25mm) |
| Backlight | GPIO27 |

## Features

### Display
- **Geraete-Tabelle** mit Name, IP, Antwortzeit (ms), Fail-Zaehler und Status
- **Flicker-freie Darstellung** durch `setTextPadding` - kein Bildschirmflackern bei Updates
- **Seitenweise Navigation** - automatischer Seitenwechsel bei mehr als 12 Geraeten, folgt dem aktuellen Check
- **FAIL-Prioritaet** - bei Ausfaellen werden nur betroffene Geraete angezeigt
- **Blaue Hervorhebung** der aktuell geprueften Zeile waehrend des Checks
- **MQTT-Status** in der Kopfzeile (MQTT OK / MQTT !)
- **Display Auto-Off** - konfigurierbarer Timeout in Sekunden, Touch-to-Wake
- **FAIL weckt Display** - bei einem Ausfall schaltet sich das Display automatisch ein

### Monitoring
- **Ping-Check** mit 3 Versuchen fuer zuverlaessige Erkennung
- **TCP-Check** mit konfigurierbarem Port
- **MQTT Ping (MPING)** - eigenes Protokoll ueber MQTT fuer Geraete hinter NAT
- **Antwortzeit-Messung** farbcodiert: gruen (<50ms), gelb (<200ms), rot (>=200ms)
- **Per-Device Pause** - einzelne Geraete koennen vom Check ausgenommen werden
- **Watchdog** (15s) - automatischer Neustart bei Haengern

### Speaker
- **RTTTL-Melodien** fuer FAIL- und Recovery-Events
- **Nicht-blockierender Parser** - Melodien laufen im Hintergrund
- **Konfigurierbar** ueber Webinterface mit Test-Buttons

### RGB LED
- **Gruen blinkt** bei erfolgreichem Check (200ms)
- **Rot dauerhaft** bei FAIL
- **Gelb dauerhaft** bei WARNING

### Webinterface
- **Status-Tab** - Live-Uebersicht aller Geraete mit 1s Polling, blaue Hervorhebung des aktuellen Checks
- **Geraete-Tab** - Geraete hinzufuegen, bearbeiten, loeschen, pausieren; Import/Export als JSON
- **Konfigurations-Tab** - WiFi, Netzwerk (DHCP/Statisch), Check-Intervall, MQTT, MPING, Speaker-Melodien, Display-Timeout
- **Dark Theme** - modernes dunkles Design
- **MQTT-Status** im Header

### Sonstiges
- **OTA-Updates** mit Fortschrittsbalken auf dem Display
- **NTP-Zeitsynchronisation**
- **LittleFS** fuer persistente Konfiguration und Geraetedaten

## Display-Layout

```
+------------------------------------------------------+
| ESP32-Networkmonitor  IP: 192.168.1.x  MQTT OK  [12/12] OK |
+------------------------------------------------------+
| Name          | IP             | ms  | Fail | Status |
+------------------------------------------------------+
| Router        | 192.168.1.1    | 2   | 0    | OK     |
| NAS           | 192.168.1.10   | 5   | 0    | OK     |
| Server        | 192.168.1.20   | 12  | 0    | OK     |
| Drucker       | 192.168.1.30   | -   | 3    | FAIL   |
| ...           |                |     |      |        |
+------------------------------------------------------+
```

- **Kopfzeile**: Titel, eigene IP, MQTT-Status, Zaehler [OK/Gesamt] mit farbigem Gesamtstatus
- **Spaltenheader**: Name, IP, ms (Antwortzeit), Fail (Zaehler), Status
- **Geraetezeilen**: Farbcodierter Status (gruen=OK, gelb=WARN, rot=FAIL, grau=PAUSE/unbekannt)
- **Indikator** unten rechts: Seitenzahl, "FAIL n" oder "PAUSE"

## Bibliotheken

- [TFT_eSPI](https://github.com/Bodmer/TFT_eSPI) - Display-Treiber
- [ESPAsyncWebServer](https://github.com/me-no-dev/ESPAsyncWebServer) + [AsyncTCP](https://github.com/me-no-dev/AsyncTCP) - Webserver
- [ArduinoJson](https://github.com/bblanchon/ArduinoJson) - JSON Verarbeitung
- [ESP32Ping](https://github.com/marian-craciunescu/ESP32Ping) - ICMP Ping
- [PubSubClient](https://github.com/knolleary/pubsubclient) - MQTT Client
- LittleFS - Dateisystem
- ArduinoOTA - Over-the-Air Updates

## Installation

1. **TFT_eSPI konfigurieren**: Die Datei `User_Setup.h` nach `Arduino/libraries/TFT_eSPI/` kopieren
2. **Bibliotheken installieren**: Alle oben genannten Bibliotheken ueber den Arduino Library Manager installieren
3. **Board**: "ESP32 Dev Module" in der Arduino IDE waehlen
4. **Upload**: Per USB-C oder OTA (Passwort: `passota`)

## Konfiguration

Nach dem ersten Start verbindet sich der Monitor mit dem konfigurierten WiFi. Die Konfiguration erfolgt ueber das Webinterface unter `http://<IP-Adresse>/`.

### Check-Typen

| Typ | Beschreibung |
|---|---|
| **Ping** | ICMP Ping (3 Versuche, Antwortzeit wird gemessen) |
| **TCP** | TCP-Verbindung zu konfigurierbarem Port |
| **MPING** | MQTT-basierter Ping: sendet "mping" an Topic, erwartet Antwort auf Topic/reply |

### Status-Logik

- **OK**: Check erfolgreich
- **WARNING**: 1-2 aufeinanderfolgende Fehlschlaege
- **FAIL**: 3+ aufeinanderfolgende Fehlschlaege (loest Melodie + Display-Wake aus)

## Lizenz

MIT
