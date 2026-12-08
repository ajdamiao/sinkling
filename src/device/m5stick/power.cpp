#include "device/power.h"
#include <M5Unified.h>
#include "core/app.h"
#include "core/i18n.h"
#include "ui/ui.h"

namespace Power {

void configure() {
  if (M5.Power.getType() != m5::Power_Class::pmic_axp192) return;
  uint8_t r = M5.Power.Axp192.readRegister8(0x36);
  M5.Power.Axp192.writeRegister8(0x36, (r & 0xCC) | 0x10 | 0x03);  // long press 1.5 s; forced power-off 10 s
}

void off() {
  App::saveStats(true);
  App::screenOn = true;
  M5.Display.setBrightness(App::BRIGHT);
  UI::overlayMessage(T("Powering off", "Desligando"), T("press PWR to turn on", "aperte o PWR para ligar"));
  delay(1200);
  for (int b = App::BRIGHT; b >= 0; b -= 8) { M5.Display.setBrightness(b); delay(15); }
  M5.Power.powerOff();
}

}  // namespace Power
