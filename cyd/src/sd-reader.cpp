#include <sd-reader.h>
#include <Arduino.h>
#include <FS.h>
#include <SD.h>
#include <log.h>
#include <SPI.h>
#include <globals.h>
#include <ArduinoJson.h>


/**
 * The card outlives `setupSD()` now — the cache in `cache.cpp` reads and writes it while the UI is
 * running — and `SD.begin()` keeps a pointer to the bus it is handed, not a copy. This used to be a
 * local, which left that pointer dangling the moment `setupSD()` returned; it was harmless only
 * because nothing touched the card afterwards.
 */
#if BOARD_SHARED_SPI
static SPIClass &sdSpi = SPI;
#else
static SPIClass sdSpi(VSPI);
#endif
static bool sdReady = false;

bool isSdReady() {
  return sdReady;
}

/**
 * 20 MHz, inside what every card supports. Cards move between units, so what matters is that any
 * card mounts in any CYD; the config, the icons and the cache are all small.
 */
#define SD_CLOCK_HZ 20000000

/** Safe to call again after a failure: boot retries it until a usable card is in the slot. */
bool setupSD() {
  sdReady = false;
  SD.end();

  if (!SD.begin(SD_CS, sdSpi, SD_CLOCK_HZ)) {
    logRed("Card Mount Failed");
    return false;
  }
  uint8_t cardType = SD.cardType();

  if (cardType == CARD_NONE) {
    logRed("No SD card attached");
    return false;
  }

  Serial.print("SD Card Type: ");
  if (cardType == CARD_MMC) {
    logWhite("MMC");
  } else if (cardType == CARD_SD) {
    logWhite("SDSC");
  } else if (cardType == CARD_SDHC) {
    logWhite("SDHC");
  } else {
    logWhite("UNKNOWN");
  }

  uint64_t cardSize = SD.cardSize() / (1024 * 1024);
  logGreen("SD Card Size: %lluMB", String(cardSize).c_str());
  sdReady = true;
  return readConfig(SD);
}

bool readConfig(fs::FS &fs) {
  const char * path =  "/config.json";
  logWhite("Reading file: %s", path);

  File file = fs.open(path);
  if (!file) {
    logRed("Failed to open file for reading");
    return false;
  }

  logWhite("Read from file: /config.json");
  String jsonData = String("");
  while (file.available()) {
    jsonData = jsonData + (char)file.read();
  }
  file.close();

  JsonDocument configObject;
  DeserializationError error = deserializeJson(configObject, jsonData);

  if(error) {
    logRed(error.c_str());
    return false;
  }

  logWhite("Setting config");

  // No `characterId`: which character this device shows is the server's answer, read from the
  // `aguesguard` role of the device registered under `deviceUid`.
  // `| ""` matters: a missing key read straight into a String becomes the text "null".
  String deviceUidString = configObject["deviceUid"] | "";
  String sessionTokenString = configObject["sessionToken"] | "";
  String ssid = configObject["wifi"]["ssid"] | "";
  String password = configObject["wifi"]["password"] | "";
  String baseUrl = configObject["domain"] | "";
  String apiUrl = configObject["apiUrl"] | "";
  wifi_ssid = ssid;
  wifi_password = password;
  api_url = apiUrl;
  domain = baseUrl;
  deviceUid = deviceUidString;
  sessionToken = sessionTokenString;

  // The broker credential is this card's own, written by "create player cards" on the site.
  // `username` defaults to the device UID because that is what the broker's login is called.
  String mqttHostString = configObject["mqtt"]["host"] | "";
  String mqttUsernameString = configObject["mqtt"]["username"] | "";
  String mqttPasswordString = configObject["mqtt"]["password"] | "";
  mqttHost = mqttHostString;
  mqttPort = configObject["mqtt"]["port"] | 1883;
  mqttUsername = mqttUsernameString.length() == 0 ? deviceUid : mqttUsernameString;
  mqttPassword = mqttPasswordString;

  if (deviceUid.length() == 0) {
    logRed("No deviceUid in config.json");
    return false;
  }
  if (wifi_ssid.length() == 0 || api_url.length() == 0) {
    logRed("No wifi.ssid or apiUrl in config.json");
    return false;
  }
  if (mqttHost.length() == 0) {
    logRed("No mqtt.host in config.json - this device will not reach the broker");
  }

  return true;
}

