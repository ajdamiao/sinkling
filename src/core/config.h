#pragma once

// Name of the network created for setup (captive portal)
#define AP_SSID        "Sinkling"
// Network hostname: http://sinkling.local
#define HOSTNAME       "sinkling"

// Default upstream DNS (can be changed in the web dashboard)
#define DEFAULT_DNS1   "1.1.1.1"
#define DEFAULT_DNS2   "8.8.8.8"

// Dashboard password until the user changes it (Settings > Password)
#define DEFAULT_PASSWORD "sinkling"

// Queries per minute a device may send before Sinkling refuses them (Pi-hole uses 1000). 0 = no limit.
#define RATE_LIMIT     1000
// Block answers that point (CNAME) to a blocked domain, like Pi-hole's CNAME deep inspection
#define CNAME_INSPECTION 1

// Time zone (Brazil / Brasilia)
#define TZ_INFO        "<-03>3"

// Update the lists on the M5 itself every N days (0 = off).
// Recommended: build them on a computer with tools/build_lists.py (fits more and is much faster).
#define AUTO_UPDATE_DAYS 0   // default for the dashboard setting (0 = off, 7 = weekly, 30 = monthly)

// If stuck in setup mode with a saved network and nobody connects, retry after (ms)
#define PORTAL_RETRY_MS (5UL * 60UL * 1000UL)

// Generic ESP32 boards (no screen): BOOT button and an optional status LED.
// Override with build flags, e.g. -DSTATUS_LED_PIN=-1 to disable the LED.
#ifndef BOOT_BUTTON_PIN
#define BOOT_BUTTON_PIN 0
#endif
#ifndef STATUS_LED_PIN
#define STATUS_LED_PIN 2      // blue LED on most ESP32 DevKit boards
#endif
