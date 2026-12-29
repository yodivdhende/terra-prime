#include <TFT_eSPI.h>
#include <Arduino.h>
#include <XPT2046_Touchscreen.h>
#include <globals.h>


const uint16_t screenWidth  = 320;
const uint16_t screenHeight = 240;

#if BOARD_SHARED_SPI == 0
SPIClass tsSpi = SPIClass(VSPI);
#endif
XPT2046_Touchscreen ts(XPT2046_CS, XPT2046_IRQ);

String wifi_ssid;
String wifi_password;
String domain;
String api_url;
String boot_gif_path;
String sessionToken;
String deviceUid;

String mqttHost;
int mqttPort = 1883;
String mqttUsername;
String mqttPassword;

const char *firmwareVersion = "0.0.6";


TFT_eSPI tft = TFT_eSPI( screenHeight ,screenWidth ); /* TFT instance */

void clearScreen()
{
  tft.fillScreen(TFT_BLACK);
  tft.setCursor(0,0);
}

void screenSetup()
{
#if BOARD_SHARED_SPI
  // Nobody else on the bus may think it is being spoken to while the display starts up.
  pinMode(XPT2046_CS, OUTPUT);
  digitalWrite(XPT2046_CS, HIGH);
  pinMode(SD_CS, OUTPUT);
  digitalWrite(SD_CS, HIGH);
  // The display goes first: it is what puts the bus on the right pins.
  tft.init();
  ts.begin(SPI);
#else
  tsSpi.begin(XPT2046_CLK, XPT2046_MISO, XPT2046_MOSI, XPT2046_CS);
  ts.begin(tsSpi);
  tft.init();
#endif
  ts.setRotation(1);
  tft.setRotation(0) ;
  clearScreen();
  tft.setTextFont(2);
}