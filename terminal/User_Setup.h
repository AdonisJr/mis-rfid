// mis terminal: copy over Documents/Arduino/libraries/TFT_eSPI/User_Setup.h (README > ESP32 terminal). All pins: VERIFY on delivery.
// TFT_eSPI config for the 3.5" ESP32-3248S035 resistive touch display (320x480, ST7796)

#define MIS_TERMINAL_USER_SETUP 1

#define ST7796_DRIVER

#define TFT_WIDTH  320
#define TFT_HEIGHT 480
// #define TFT_INVERSION_ON        // uncomment if colours look inverted
// #define TFT_RGB_ORDER TFT_BGR   // uncomment if red and blue are swapped

// ---- LCD pins (HSPI) ----
#define TFT_MISO 12
#define TFT_MOSI 13
#define TFT_SCLK 14
#define TFT_CS   15
#define TFT_DC    2
#define TFT_RST  -1
#define TFT_BL   27
#define TFT_BACKLIGHT_ON HIGH

// ---- Touch (XPT2046, shares the LCD SPI bus) ----
#define TOUCH_CS 33
#define SPI_TOUCH_FREQUENCY 2500000

#define USE_HSPI_PORT   // leaves the other SPI port free for the RC522

// ---- RC522 (own SPI bus, global SPI object) ----
// Use the board's "Expand IO" + "Temperature and humidity" connectors.
// Do NOT use: 2, 12, 13, 14, 15, 27 (screen), 33, 36 (touch), 1, 3 (USB serial), 6-11 (flash).
// MISO may be an input-only pin (34-39). SCK, MOSI and SS must be output-capable.
#define RFID_SCK_PIN  22
#define RFID_MOSI_PIN 21
#define RFID_MISO_PIN 35
#define RFID_SS_PIN   4

// ---- Fonts ----
#define LOAD_GLCD
#define LOAD_FONT2
#define LOAD_FONT4
#define LOAD_FONT6
#define LOAD_FONT7
#define LOAD_FONT8
#define LOAD_GFXFF      // FreeSans fonts used by the sketch
#define SMOOTH_FONT

#define SPI_FREQUENCY       40000000
#define SPI_READ_FREQUENCY  20000000
