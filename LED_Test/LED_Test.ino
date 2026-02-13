/*
 * LED GPIO Scanner - ESP32-3248S035
 * Findet welche GPIOs die RGB LED steuern
 */

#include "driver/gpio.h"
#include "esp_chip_info.h"

// GPIOs die sicher getestet werden koennen (keine Flash/UART0 Pins)
// Auslassungen: 0(Boot), 1(TX), 3(RX), 6-11(Flash), 20(nicht vorhanden)
const int SAFE_PINS[] = {2,  4,  5,  12, 13, 14, 15, 16, 17, 18,
                         19, 21, 22, 23, 25, 26, 27, 32, 33};
const int NUM_PINS = sizeof(SAFE_PINS) / sizeof(SAFE_PINS[0]);

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("\n========================================");
  Serial.println("  ESP32 LED GPIO Scanner");
  Serial.println("========================================\n");

  // Chip-Info ausgeben
  esp_chip_info_t chip;
  esp_chip_info(&chip);
  Serial.printf("Chip Model:    %d (0=ESP32, 2=ESP32S2, 9=ESP32S3)\n",
                chip.model);
  Serial.printf("Chip Revision: %d\n", chip.revision);
  Serial.printf("Cores:         %d\n", chip.cores);
  Serial.printf("Features:      WiFi%s%s%s\n",
                (chip.features & CHIP_FEATURE_BT) ? "+BT" : "",
                (chip.features & CHIP_FEATURE_BLE) ? "+BLE" : "",
                (chip.features & CHIP_FEATURE_EMB_PSRAM) ? "+PSRAM" : "");

  uint32_t flash_size = ESP.getFlashChipSize();
  Serial.printf("Flash Size:    %lu MB\n", flash_size / (1024 * 1024));
  Serial.println();

  // Alle Test-Pins als Output, HIGH (LED aus)
  for (int i = 0; i < NUM_PINS; i++) {
    gpio_reset_pin((gpio_num_t)SAFE_PINS[i]);
    gpio_set_direction((gpio_num_t)SAFE_PINS[i], GPIO_MODE_OUTPUT);
    gpio_set_level((gpio_num_t)SAFE_PINS[i], 1);
  }

  Serial.println("Teste jeden GPIO einzeln (je 1.5 Sek)");
  Serial.println("Beobachte die LED und notiere welche GPIOs leuchten!\n");

  for (int i = 0; i < NUM_PINS; i++) {
    int pin = SAFE_PINS[i];
    Serial.printf(">>> GPIO %2d  LOW ...", pin);

    gpio_set_level((gpio_num_t)pin, 0); // LOW = LED an (active low)
    delay(1500);
    gpio_set_level((gpio_num_t)pin, 1); // HIGH = LED aus

    Serial.println(" aus");
    delay(300);
  }

  Serial.println("\n========================================");
  Serial.println("  SCAN FERTIG");
  Serial.println("========================================");
  Serial.println("Welche GPIOs haben die LED geschaltet?");
  Serial.println("Notiere: Rot=GPIO?, Gruen=GPIO?, Blau=GPIO?");
}

void loop() { delay(10000); }
