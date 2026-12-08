#pragma once
#include <Arduino.h>

// The hardware Sinkling runs on. Each board lives in its own folder under device/
// (m5stick/, generic/) and platformio.ini picks one per build environment.
namespace Board {
const char* name();     // shown in logs and the dashboard
bool hasScreen();
void begin();           // serial, display, PMIC...
void update();          // poll buttons and other inputs (call often)
int  battery();         // percent, or -1 when the board has no battery
bool charging();
}  // namespace Board
