// M5StickC Plus: ESP32-PICO-D4, 240x135 display, AXP192 PMIC, buttons A/B/PWR.
#include "device/board.h"
#include <M5Unified.h>
#include "device/power.h"

namespace Board {

const char* name() { return "M5StickC Plus"; }
bool hasScreen() { return true; }

void begin() {
  auto cfg = M5.config();
  cfg.serial_baudrate = 115200;
  M5.begin(cfg);
  Power::configure();
}

void update() { M5.update(); }
int  battery() { return M5.Power.getBatteryLevel(); }
bool charging() { return M5.Power.isCharging(); }

}  // namespace Board
