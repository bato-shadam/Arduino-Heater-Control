#pragma once
#include "heater_types.h"

/* ================= GPIO CONVERSION ================= */
int gpioFromKey(const String &key) {
  if (key.length() == 0) return -1;

  if (key.startsWith("D") || key.startsWith("d")) {
    int d = key.substring(1).toInt();

    switch (d) {
      case 0: return 16;
      case 1: return 5;
      case 2: return 4;
      case 3: return 0;
      case 4: return 2;
      case 5: return 14;
      case 6: return 12;
      case 7: return 13;
      case 8: return 15;
      default: return -1;
    }
  }

  // Numeric GPIO keys are accepted only as GPIO numbers.
  if (key.length() > 2) return -1;

  for (uint8_t i = 0; i < key.length(); i++) {
    if (!isDigit(key[i])) return -1;
  }

  int pin = key.toInt();
  if (pin >= 0 && pin <= 16) return pin;

  return -1;
}

/* ================= CONFIG LOADER ================= */
void loadConfig() {
  if (!littleFSReady) return;
  if (!LittleFS.exists("/config.json")) return;

  File f = LittleFS.open("/config.json", "r");

  if (!f) {
    logError("باز کردن config ناموفق بود");
    return;
  }

  // ArduinoJson 6 and 7 compatibility.
#if ARDUINOJSON_VERSION_MAJOR >= 7
  JsonDocument doc;
#else
  StaticJsonDocument<1024> doc;
#endif

  DeserializationError error = deserializeJson(doc, f);
  f.close();

  if (error) {
    logError("خطا در config: " + String(error.c_str()));
    return;
  }

  gpioCount = 0;

  JsonObject gpioObject = doc["gpio"].as<JsonObject>();

  for (JsonPair kv : gpioObject) {
    if (gpioCount >= MAX_GPIO) break;

    String key = kv.key().c_str();
    int pin = gpioFromKey(key);

    if (pin < 0 || pin > 16) {
      logPrint("Invalid GPIO: " + key);
      continue;
    }

    String mode = kv.value()["mode"].as<String>();

    gpioConfigs[gpioCount].pin = (uint8_t)pin;
    gpioConfigs[gpioCount].mode = mode;
    gpioConfigs[gpioCount].function =
      kv.value()["function"].as<String>();

    pinMode(
      pin,
      mode == "OUTPUT" ? OUTPUT : INPUT
    );

    gpioCount++;
  }

  int minValue = doc["x9c"]["min"] | 0;
  int maxValue = doc["x9c"]["max"] | 255;
  int currentValue = doc["x9c"]["current"] |
    (minValue + (maxValue - minValue) / 2);

  if (minValue < 0) minValue = 0;
  if (maxValue > 255) maxValue = 255;

  if (minValue > maxValue) {
    minValue = 0;
    maxValue = 255;
  }

  if (currentValue < minValue) currentValue = minValue;
  if (currentValue > maxValue) currentValue = maxValue;

  x9c.min = (uint8_t)minValue;
  x9c.max = (uint8_t)maxValue;
  x9c.current = (uint8_t)currentValue;

  logPrint("GPIO configuration loaded");
  logPrint("X9C configuration loaded");
}
