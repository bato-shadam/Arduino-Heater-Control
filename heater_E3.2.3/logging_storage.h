#pragma once
#include "heater_types.h"

/* ================= LOG INTERNAL ================= */
/* logBuffer and logIndex are defined once in main.ino; declared extern in heater_types.h. */

void logPrint(const String &msg) {
  Serial.println(msg);

  for (size_t i = 0; i < msg.length(); i++) {
    logBuffer[logIndex++] = msg[i];
    if (logIndex >= LOG_SIZE) logIndex = 0;
  }

  logBuffer[logIndex++] = '\n';
  if (logIndex >= LOG_SIZE) logIndex = 0;
}

String getLogs() {
  String out;

  for (uint16_t i = 0; i < LOG_SIZE; i++) {
    uint16_t idx = (logIndex + i) % LOG_SIZE;
    char c = logBuffer[idx];
    if (c != 0) out += c;
  }

  return out;
}

/* ================= EEPROM ================= */
uint16_t getStringCapacity(int addr) {
  if (addr == ADDR_SSID) return ADDR_PASS - ADDR_SSID;
  if (addr == ADDR_PASS) return ADDR_IP4 - ADDR_PASS;
  if (addr == ADDR_LAST_ERROR) return EEPROM_SIZE - ADDR_LAST_ERROR;
  return 0;
}

void saveString(int addr, const String &data) {
  uint16_t capacity = getStringCapacity(addr);
  if (capacity < 2) return;

  uint16_t maxLength = capacity - 1;
  uint16_t len = data.length();
  if (len > maxLength) len = maxLength;

  for (uint16_t i = 0; i < len; i++) {
    EEPROM.write(addr + i, data[i]);
  }

  EEPROM.write(addr + len, 0);
  EEPROM.commit();
}

String readString(int addr) {
  uint16_t capacity = getStringCapacity(addr);
  if (capacity < 2) return "";

  char buf[64];
  uint16_t maxLength = capacity - 1;
  if (maxLength > sizeof(buf) - 1) maxLength = sizeof(buf) - 1;

  uint16_t i = 0;
  while (i < maxLength) {
    char c = EEPROM.read(addr + i);
    if (c == 0 || c == 0xFF) break;
    buf[i++] = c;
  }

  buf[i] = 0;
  return String(buf);
}

void logError(const String &e) {
  saveString(ADDR_LAST_ERROR, e);
  logPrint("[ERROR] " + e);
}
