#pragma once
#include "heater_types.h"

/* ================= WATCHDOG ================= */
void hwWatchdogKick() {
  ESP.wdtFeed();
}
