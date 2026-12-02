/* Heater Controller E3.2.3
 * Multi-file organization of the supplied E3.2.2 source.
 * Functional logic intentionally preserved in this first split.
 */
#include "heater_types.h"

/* ================= GLOBAL DEFINITIONS ================= */
DHT dht(DHT_PIN, DHT_TYPE);
ESP8266WebServer server(80);
ESP8266HTTPUpdateServer httpUpdater;
Ticker hwWdt;
float t = 0;
float h = 0;
unsigned long dhtTimer = 0;
unsigned long fwBootTimer = 0;
bool fwConfirmed = false;
bool fwPending = false;
bool mdnsStarted = false;
unsigned long mdnsRetryTimer = 0;
bool apStarted = false;
bool littleFSReady = false;
LedMode ledMode = LED_AP;
unsigned long ledTimer = 0;
bool ledState = false;
MyWiFiState wifiState = MY_WIFI_INIT;
unsigned long wifiTimer = 0;
GPIOConfig gpioConfigs[MAX_GPIO];
uint8_t gpioCount = 0;
X9CConfig x9c;
char logBuffer[LOG_SIZE] = {0};
uint16_t logIndex = 0;

/* ================= MODULES ================= */
#include "logging_storage.h"
#include "watchdog.h"
#include "wifi_manager.h"
#include "ota_manager.h"
#include "ui_main.h"
#include "web_routes.h"
#include "gpio_config.h"

/* ================= SETUP ================= */
void setup() {
  Serial.begin(115200);
  delay(100);

  logPrint("Heater Controller E3.2.3");

  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, HIGH);

  EEPROM.begin(EEPROM_SIZE);

  littleFSReady = LittleFS.begin();

  if (!littleFSReady) {
    logPrint("LittleFS mount failed");
  } else {
    logPrint("LittleFS mounted");
  }

  dht.begin();

  /* ---------- Firmware Crash Check ---------- */
  uint8_t crash = EEPROM.read(ADDR_CRASH_CNT);

  fwPending =
    EEPROM.read(ADDR_FW_PENDING) == 1 &&
    EEPROM.read(ADDR_FW_VALID) != 1;

  if (fwPending && crash >= MAX_CRASH) {
    logError("FW rollback / حالت ایمن");

    EEPROM.write(ADDR_FW_PENDING, 0);
    EEPROM.write(ADDR_FW_VALID, 0);
    EEPROM.write(ADDR_CRASH_CNT, 0);
    EEPROM.commit();

    enterSafeMode();
  }

  if (fwPending) {
    if (crash < 254) crash++;
    EEPROM.write(ADDR_CRASH_CNT, crash);
    EEPROM.commit();
    fwBootTimer = millis();
  } else {
    EEPROM.write(ADDR_CRASH_CNT, 0);
    EEPROM.commit();
  }

  /* ---------- Watchdog ---------- */
  ESP.wdtEnable(WDTO_8S);
  hwWdt.attach(2, hwWatchdogKick);

  /* ---------- Load Configuration ---------- */
  loadConfig();

  /* ---------- Web Routes ---------- */
  server.on("/", []() {
    server.send(200, "text/html; charset=utf-8", pageMain());
  });

  server.on("/settings", []() {
    server.send(200, "text/html; charset=utf-8", pageSettings());
  });

  server.on("/data", handleData);
  server.on("/log", handleLog);
  server.on("/save", handleSave);
  server.on("/reset", resetAll);
  server.on("/fw_ok", handleFwOk);

  server.on("/bg", HTTP_POST, []() {}, handleBgUpload);
  server.on("/css", HTTP_POST, []() {}, handleCssUpload);
  server.on("/config", HTTP_POST, []() {}, handleConfigUpload);

  /* ---------- OTA ---------- */
  httpUpdater.setup(&server, "/fw");

  /* ---------- Web Server ---------- */
  server.begin();
  logPrint("Web Server started");

  /* ---------- WiFi ---------- */
  wifiState = MY_WIFI_INIT;
  logPrint("WiFi State Machine started");
}

/* ================= LOOP ================= */
void loop() {
  /* ---------- Web Server ---------- */
  server.handleClient();

  /* ---------- mDNS ---------- */
  if (mdnsStarted) {
    MDNS.update();
  }

  /* ---------- DHT ---------- */
  if (millis() - dhtTimer > 3000UL) {
    dhtTimer = millis();

    float nt = dht.readTemperature();
    float nh = dht.readHumidity();

    if (!isnan(nt) && !isnan(nh)) {
      t = nt;
      h = nh;
    }

    logPrint(
      "Temp: " + String(t, 1) +
      "°C, Hum: " + String(h, 0) + "%"
    );
  }

  /* ---------- Firmware Watchdog ---------- */
  if (
    fwPending &&
    !fwConfirmed &&
    millis() - fwBootTimer > FW_WATCHDOG_MS
  ) {
    logError("FW not confirmed");
    logPrint("FW pending تایید نشده، راه‌اندازی مجدد");
    ESP.restart();
  }

  /* ---------- WiFi State Machine ---------- */
  switch (wifiState) {
    case MY_WIFI_INIT:
      if (EEPROM.read(ADDR_FLAG) == 1) {
        startSTA();
      } else {
        wifiState = MY_WIFI_AP_MODE;
      }
      break;

    case MY_WIFI_TRY_STA:
      if (WiFi.status() == WL_CONNECTED) {
        logPrint("WiFi connected");
        logPrint("IP: " + WiFi.localIP().toString());

        wifiState = MY_WIFI_STA_CONNECTED;
        ledMode = LED_CONNECTED;
        mdnsRetryTimer = 0;
      }
      else if (millis() - wifiTimer > WIFI_CONNECT_TIMEOUT) {
        logPrint("WiFi connection failed -> AP");

        WiFi.disconnect();
        wifiState = MY_WIFI_AP_MODE;
      }
      break;

    case MY_WIFI_STA_CONNECTED:
      if (WiFi.status() != WL_CONNECTED) {
        stopMDNS();

        logPrint("WiFi disconnected");

        WiFi.disconnect();
        wifiState = MY_WIFI_INIT;
        ledMode = LED_CONNECTING;
        break;
      }

      startMDNS();
      break;

    case MY_WIFI_AP_MODE:
      startAP();
      ledMode = LED_AP;
      break;

    case MY_WIFI_SAFE_MODE:
      break;
  }
}
