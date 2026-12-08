// Generic ESP32: no power management chip. Power is whatever the USB port or supply provides.
#include "device/power.h"
#include "core/app.h"

namespace Power {
void configure() {}
void off() { App::saveStats(true); }
}  // namespace Power
