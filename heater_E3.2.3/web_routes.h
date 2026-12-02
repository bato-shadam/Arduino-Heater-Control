#pragma once
#include "heater_types.h"

/* ================= HANDLERS ================= */
void handleData() {
  server.send(
    200,
    "application/json",
    "{\"t\":" + String(t, 1) + ",\"h\":" + String(h, 0) + "}"
  );
}

void handleSave() {
  logPrint("=== دریافت اطلاعات شبکه ===");

  String ssid = server.arg("s");
  String pass = server.arg("p");

  if (ssid.length() == 0 || ssid.length() > 32) {
    server.send(400, "text/plain; charset=utf-8", "SSID نامعتبر است");
    return;
  }

  if (pass.length() > 39) {
    server.send(400, "text/plain; charset=utf-8", "رمز عبور بیش از ظرفیت حافظه است");
    return;
  }

  EEPROM.write(ADDR_FLAG, 1);
  saveString(ADDR_SSID, ssid);
  saveString(ADDR_PASS, pass);
  EEPROM.commit();

  stopMDNS();

  server.send(
    200,
    "text/plain; charset=utf-8",
    "تنظیمات ذخیره شد؛ اتصال مجدد آغاز می‌شود."
  );

  delay(300);
  wifiState = MY_WIFI_INIT;
  logPrint("WiFi settings saved");
}

void handleLog() {
  server.send(200, "text/plain; charset=utf-8", getLogs());
}

/* ================= OTHER UPLOAD HANDLERS ================= */
void handleBgUpload() {
  HTTPUpload &u = server.upload();

  if (u.status == UPLOAD_FILE_START) {
    if (littleFSReady) LittleFS.remove("/bg.jpg");
  }

  if (u.status == UPLOAD_FILE_WRITE) {
    if (littleFSReady) {
      File f = LittleFS.open("/bg.jpg", "a");
      if (f) {
        f.write(u.buf, u.currentSize);
        f.close();
      }
    }
  }

  if (u.status == UPLOAD_FILE_END) {
    server.send(200, "text/plain", "BG OK");
  }
}

void handleCssUpload() {
  HTTPUpload &u = server.upload();

  if (u.status == UPLOAD_FILE_START) {
    if (littleFSReady) LittleFS.remove("/style.css");
  }

  if (u.status == UPLOAD_FILE_WRITE) {
    if (littleFSReady) {
      File f = LittleFS.open("/style.css", "a");
      if (f) {
        f.write(u.buf, u.currentSize);
        f.close();
      }
    }
  }

  if (u.status == UPLOAD_FILE_END) {
    server.send(200, "text/plain", "CSS OK");
  }
}

void handleConfigUpload() {
  HTTPUpload &u = server.upload();

  if (u.status == UPLOAD_FILE_START) {
    if (littleFSReady) LittleFS.remove("/config.json");
  }

  if (u.status == UPLOAD_FILE_WRITE) {
    if (littleFSReady) {
      File f = LittleFS.open("/config.json", "a");
      if (f) {
        f.write(u.buf, u.currentSize);
        f.close();
      }
    }
  }

  if (u.status == UPLOAD_FILE_END) {
    server.send(
      200,
      "text/plain; charset=utf-8",
      "Config OK, راه‌اندازی مجدد توصیه می‌شود"
    );

    delay(500);
    ESP.restart();
  }
}

void resetAll() {
  stopMDNS();

  for (int i = 0; i < EEPROM_SIZE; i++) {
    EEPROM.write(i, 0);
  }

  EEPROM.commit();
  ESP.restart();
}
