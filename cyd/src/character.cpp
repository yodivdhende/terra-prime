#include <Arduino.h>
#include <WiFi.h>
#include <character.h>
#include <api.h>
#include <ArduinoJson.h>
#include <log.h>

Character currentCharacter;

/** How often to ask again while showing the stored character. A failed request holds up the UI. */
#define CHARACTER_REFRESH_INTERVAL_MS 60000UL

static bool isStale = false;
static uint32_t lastFetchAt = 0;

/**
 * `GET api/my/character` — the character version this device is bound to.
 *
 * The old call was `GET api/characters/{characterId}` with no auth header at all, against a route
 * guarded for admins, using a character id the SD card asserted. `api/my/character` is the read
 * path for "whoever is asking", and `apiGet()` identifies this device to it (see `api.cpp`), so the
 * server decides which character comes back.
 *
 * Version 0 is passed because this request is what establishes which version this device is: the
 * stored copy is accepted whatever version it holds, which is what lets the device finish booting
 * with no network at all.
 *
 * Returns nullptr on success, or what went wrong. It does not log, because `characterLoop()` runs
 * it while LVGL owns the screen.
 */
static const char* loadCharacter()
{
  lastFetchAt = millis();
  const ApiResult result = apiGet("my/character", 0);
  const String& response = result.body;
  if (response == "") return "No character, and none stored";

  JsonDocument characterObj;
  DeserializationError error = deserializeJson(characterObj, response);
  if (error) return "Character response was not JSON";

  if (characterObj["name"].is<const char*>() == false) return "Character response had no name";

  String name = characterObj["name"];
  currentCharacter.id = characterObj["id"];
  currentCharacter.name = name;
  currentCharacter.versionId = characterObj["versionId"];
  String versionName = characterObj["versionName"];
  currentCharacter.versionName = versionName;

  isStale = result.stale;
  return nullptr;
}

bool fetchCharacter()
{
  const char* problem = loadCharacter();
  if (problem != nullptr) {
    logRed(problem);
    return false;
  }
  if (isStale) logWhite("Offline - using the stored character");
  logGreen(currentCharacter.name.c_str());
  return true;
}

void characterLoop()
{
  if (isStale == false || WiFi.status() != WL_CONNECTED) return;
  if (millis() - lastFetchAt < CHARACTER_REFRESH_INTERVAL_MS) return;
  const char* problem = loadCharacter();
  if (problem != nullptr) Serial.println(problem);
}
