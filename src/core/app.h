#pragma once
#include <Arduino.h>
#include <Preferences.h>

// Application state shared by the main loop, the buttons and the web server,
// plus the actions they all trigger (redraw, toast, pause, restart...).
namespace App {

enum Mode : uint8_t { BOOT, PORTAL, RUN };

extern Mode        mode;
extern Preferences prefs;       // NVS namespace "adblock": Wi-Fi, DNS, stats, language
extern int         page;        // current screen (see UI::PAGES)
extern bool        screenOn;
extern bool        guideDone;   // the "set this IP as your DNS" guide was dismissed
extern bool        wantUpdate;  // download the blocklists on the device at the next chance
extern String      failSsid;    // saved network that failed to connect (shown in the portal)
extern int         listCnt;     // number of configured blocklist URLs
extern uint32_t    lastDraw;

static const uint8_t BRIGHT = 90;

void     begin();                          // opens the preferences and loads saved state
uint32_t totalQ();                         // all-time queries
uint32_t totalB();                         // all-time blocked
void     saveStats(bool force = false);
void     draw();                           // renders the current screen and overlays
void     toast(const String& msg, bool good);
void     toggleBlock();
void     setLanguage(uint8_t lang);
void     restart();                        // saves stats and reboots
void     forgetWifi();                     // clears Wi-Fi settings and reboots into setup

}  // namespace App
