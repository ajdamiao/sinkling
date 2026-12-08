#pragma once

// Name of the network created for setup (captive portal)
#define AP_SSID        "Sinkling"
// Network hostname: http://sinkling.local
#define HOSTNAME       "sinkling"

// Default upstream DNS (can be changed in the web dashboard)
#define DEFAULT_DNS1   "1.1.1.1"
#define DEFAULT_DNS2   "8.8.8.8"

// Time zone (Brazil / Brasilia)
#define TZ_INFO        "<-03>3"

// Update the lists on the M5 itself every N days (0 = off).
// Recommended: build them on a computer with tools/build_lists.py (fits more and is much faster).
#define AUTO_UPDATE_DAYS 0

// If stuck in setup mode with a saved network and nobody connects, retry after (ms)
#define PORTAL_RETRY_MS (5UL * 60UL * 1000UL)
