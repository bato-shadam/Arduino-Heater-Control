#pragma once
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266HTTPUpdateServer.h>
#include <EEPROM.h>
#include <LittleFS.h>
#include <Ticker.h>
#include <DHT.h>
#include <ArduinoJson.h>
#include <ESP8266mDNS.h>

/* ================= CONFIG ================= */
#define LED_PIN D5
#define EEPROM_SIZE 256
#define LOG_SIZE 1024
#define ADDR_FLAG        0
#define ADDR_SSID        4
#define ADDR_PASS        40
#define ADDR_IP4         80
#define ADDR_FW_PENDING  100
#define ADDR_FW_VALID    101
#define ADDR_CRASH_CNT   102
#define ADDR_LAST_ERROR  110
#define MAX_CRASH        3
#define FW_WATCHDOG_MS   20000
#define DHT_PIN D6
#define DHT_TYPE DHT11
#define WIFI_CONNECT_TIMEOUT 15000UL
#define MDNS_RETRY_INTERVAL  5000UL

/* ================= TYPES ================= */
enum LedMode { LED_AP, LED_CONNECTING, LED_CONNECTED };
enum MyWiFiState { MY_WIFI_INIT, MY_WIFI_TRY_STA, MY_WIFI_STA_CONNECTED, MY_WIFI_AP_MODE, MY_WIFI_SAFE_MODE };
struct GPIOConfig { uint8_t pin; String mode; String function; };
#define MAX_GPIO 10
struct X9CConfig { uint8_t min; uint8_t max; uint8_t current; };

/* ================= GLOBALS ================= */
extern DHT dht;
extern ESP8266WebServer server;
extern ESP8266HTTPUpdateServer httpUpdater;
extern Ticker hwWdt;
extern float t, h;
extern unsigned long dhtTimer, fwBootTimer;
extern bool fwConfirmed, fwPending, mdnsStarted;
extern unsigned long mdnsRetryTimer;
extern bool apStarted, littleFSReady;
extern LedMode ledMode;
extern unsigned long ledTimer;
extern bool ledState;
extern MyWiFiState wifiState;
extern unsigned long wifiTimer;
extern GPIOConfig gpioConfigs[MAX_GPIO];
extern uint8_t gpioCount;
extern X9CConfig x9c;
extern char logBuffer[LOG_SIZE];
extern uint16_t logIndex;

/* ================= FUNCTION PROTOTYPES ================= */
void logPrint(const String &msg);
String getLogs();
uint16_t getStringCapacity(int addr);
void saveString(int addr, const String &data);
String readString(int addr);
void logError(const String &e);
void hwWatchdogKick();
void stopMDNS();
void startMDNS();
void startAP();
void stopAP();
void startSTA();
void handleFwOk();
void enterSafeMode();
String commonStyle();
String pageMain();
String pageSettings();
void handleData();
void handleSave();
void handleLog();
void handleBgUpload();
void handleCssUpload();
void handleConfigUpload();
void resetAll();
int gpioFromKey(const String &key);
void loadConfig();
