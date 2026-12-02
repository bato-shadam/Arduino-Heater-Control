#pragma once
#include "heater_types.h"

/* ================= OTA CONFIRM ================= */
void handleFwOk() {
  EEPROM.write(ADDR_FW_PENDING, 0);
  EEPROM.write(ADDR_FW_VALID, 1);
  EEPROM.write(ADDR_CRASH_CNT, 0);
  EEPROM.commit();

  fwConfirmed = true;

  server.send(200, "text/html; charset=utf-8", "فریم‌ویر تأیید شد ✅");
  logPrint("Firmware confirmed");
}

/* ================= SAFE MODE ================= */
void enterSafeMode() {
  stopMDNS();

  WiFi.disconnect();
  WiFi.mode(WIFI_AP);
  WiFi.softAP("Heater-SafeMode");

  server.on("/", []() {
    server.send(
      200,
      "text/html; charset=utf-8",
      "<h2>حالت ایمن فعال است</h2><p>فریم‌ویر خراب است.</p>"
    );
  });

  server.begin();
  logPrint("Entering SAFE MODE");

  while (true) {
    server.handleClient();
    delay(100);
  }
}
