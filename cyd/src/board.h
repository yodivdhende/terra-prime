#ifndef BOARD
#define BOARD

#include <sdkconfig.h>

/**
 * What differs between the boards this firmware runs on. The display's own pins are not here:
 * TFT_eSPI takes them from `lib/TFT_eSPI/User_Setup.h` for the original CYD and from the build
 * flags in `platformio.ini` for the NM-CYD-C5.
 */

#if CONFIG_IDF_TARGET_ESP32C5

/** NM-CYD-C5. The display, the touch controller and the SD card share the chip's one SPI bus. */
#define BOARD_SHARED_SPI 1

#define XPT2046_CS 1
/** Not wired to the chip. 255 is how the touch library spells "no interrupt line". */
#define XPT2046_IRQ 255
#define SD_CS 10

/** Connector CN1. */
#define BATTERY_SDA_PIN 9
#define BATTERY_SCL_PIN 8

/** Connector P5. `Serial` is the USB port here, so the docked board needs a UART of its own. */
#define DOCK_SERIAL Serial1
#define DOCK_RX_PIN 4
#define DOCK_TX_PIN 5

#else

/** The original CYD (ESP32-2432S028). Touch and SD share a peripheral, but not their pins. */
#define BOARD_SHARED_SPI 0

#define XPT2046_CS 33
#define XPT2046_IRQ 36
#define XPT2046_MOSI 32
#define XPT2046_MISO 39
#define XPT2046_CLK 25
#define SD_CS 5

/** Broken out on CN1/P3, and clear of both SPI buses. */
#define BATTERY_SDA_PIN 27
#define BATTERY_SCL_PIN 22

/** The docked board is on the same UART as the USB port. */
#define DOCK_SERIAL Serial

#endif

#endif
