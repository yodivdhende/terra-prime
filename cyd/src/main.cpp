#include <Arduino.h>
#include <WiFi.h>
#include <globals.h>
#include <log.h>
#include <TFT_eSPI.h>
#include <ArduinoJson.h>
#include <sd-reader.h>
#include <connection.h>
#include <character.h>
#include <ui-implementation.h>
#include <uart-interface.h>
#include <mqtt-client.h>
#include <ui-notify.h>
#include <power.h>

/** Long enough for a slow access point, short enough that an offline prop is still usable. */
#define WIFI_BOOT_TIMEOUT_MS 15000
#define CARD_RETRY_MS 2000
#define CHARACTER_RETRY_MS 5000

/**
 * Everything that makes this unit a particular player's is on the SD card, and nothing is kept in
 * the CYD itself. So a unit without a usable card has nothing to show: it waits for one.
 */
static void waitForPlayerCard() {
  while (setupSD() == false) {
    logWhite("");
    logWhite("Insert player card");
    delay(CARD_RETRY_MS);
    clearScreen();
  }
}

/** Only a card that has never been online gets stuck here; any other has a stored character. */
static void waitForCharacter() {
  while (fetchCharacter() == false) {
    logWhite("");
    logWhite("Card: %s", deviceUid.c_str());
    logWhite(WiFi.status() == WL_CONNECTED ? "Is this card registered?" : "Waiting for WiFi");
    delay(CHARACTER_RETRY_MS);
    clearScreen();
    wifiLoop();
  }
}

void setup () {
  Serial.begin(115200);
  uartSerialSetup();
  screenSetup();
  powerSetup();
  logWhite("booting V%s", firmwareVersion);
  waitForPlayerCard();
  connectToWifi(WIFI_BOOT_TIMEOUT_MS);
  waitForCharacter();
  mqttSetup();
  clearScreen();
  uiSetup(); 
}


void loop (){
  uiLoop();
  wifiLoop();
  characterLoop();
  mqttLoop();
  uiNotifyLoop();
  uartSerialLoop();
  powerLoop();
}






