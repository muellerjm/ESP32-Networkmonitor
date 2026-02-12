// User_Setup.h fuer ESP32-3248S035 (3.5" CYD, USB-C)
// Diese Datei ersetzt: Arduino/libraries/TFT_eSPI/User_Setup.h

#define USER_SETUP_INFO "ESP32-3248S035"

// Display-Treiber
#define ST7796_DRIVER

// Farbformat
#define TFT_RGB_ORDER TFT_BGR

// Display-Groesse
#define TFT_WIDTH  320
#define TFT_HEIGHT 480

// HSPI Bus
#define USE_HSPI_PORT

// Pin-Belegung
#define TFT_MOSI 13
#define TFT_SCLK 14
#define TFT_CS   15
#define TFT_DC    2
#define TFT_RST  -1
#define TFT_MISO 12

// Backlight
#define TFT_BL   27
#define TFT_BACKLIGHT_ON HIGH

// Touch (XPT2046, teilt SPI-Bus mit Display)
#define TOUCH_CS   33
#define SPI_TOUCH_FREQUENCY 2500000

// SPI-Frequenz
#define SPI_FREQUENCY       40000000
#define SPI_READ_FREQUENCY  16000000

// Schriften
#define LOAD_GLCD
#define LOAD_FONT2
#define LOAD_FONT4
#define LOAD_FONT6
#define LOAD_FONT7
#define LOAD_FONT8
#define LOAD_GFXFF
#define SMOOTH_FONT
