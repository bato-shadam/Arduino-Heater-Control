#pragma once
#include "heater_types.h"

/* ================= mDNS MANAGEMENT ================= */
void stopMDNS() {
  if (mdnsStarted) {
    MDNS.close();
    mdnsStarted = false;
    logPrint("mDNS stopped");
  }

  mdnsRetryTimer = 0;
}

void startMDNS() {
  if (mdnsStarted) return;
  if (WiFi.status() != WL_CONNECTED) return;

  if (mdnsRetryTimer != 0 &&
      millis() - mdnsRetryTimer < MDNS_RETRY_INTERVAL) {
    return;
  }

  mdnsRetryTimer = millis();

  if (MDNS.begin("heater")) {
    MDNS.addService("http", "tcp", 80);
    mdnsStarted = true;
    logPrint("mDNS started: heater.local");
  } else {
    logPrint("mDNS start failed - retrying");
  }
}

/* ================= ACCESS POINT ================= */
void startAP() {
  if (apStarted && WiFi.getMode() == WIFI_AP) return;

  stopMDNS();

  WiFi.disconnect();
  WiFi.mode(WIFI_AP);
  delay(100);

  if (WiFi.softAP("Heater-Setting")) {
    apStarted = true;
    logPrint("SoftAP فعال شد: Heater-Setting");
    logPrint("AP IP: " + WiFi.softAPIP().toString());
  } else {
    apStarted = false;
    logPrint("SoftAP start failed");
  }
}

void stopAP() {
  if (!apStarted) return;

  WiFi.softAPdisconnect(true);
  apStarted = false;
  logPrint("SoftAP stopped");
}

/* ================= WIFI STA ================= */
void startSTA() {
  String ssid = readString(ADDR_SSID);
  String pass = readString(ADDR_PASS);

  if (ssid.length() == 0) {
    wifiState = MY_WIFI_AP_MODE;
    return;
  }

  logPrint("در حال تلاش برای اتصال به WiFi...");

  stopMDNS();
  stopAP();

  WiFi.disconnect();
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(ssid.c_str(), pass.c_str());

  wifiTimer = millis();
  wifiState = MY_WIFI_TRY_STA;
  ledMode = LED_CONNECTING;
}
