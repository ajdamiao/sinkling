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
void     toggleBlock();                    // button / dashboard: pause until resumed, or resume
void     pause(uint32_t minutes);          // 0 = until resumed (survives a restart); otherwise resumes by itself
void     resume();
uint32_t pauseLeft();                      // seconds until a timed pause ends (0 = none)
void     tick();                           // call from the main loop: ends timed pauses
uint8_t  autoUpdateDays();                 // 0 = off, 7 = weekly, 30 = monthly
void     setAutoUpdateDays(uint8_t days);
void     setLanguage(uint8_t lang);
void     restart();                        // saves stats and reboots
void     forgetWifi(bool resetPassword = false);  // clears Wi-Fi settings and reboots into setup
                                                  // (from the buttons it also resets the dashboard password)

}  // namespace App
