#include "device/buttons.h"
#include <M5Unified.h>
#include "core/app.h"
#include "core/i18n.h"
#include "dns/blocklist.h"
#include "device/power.h"
#include "ui/ui.h"

namespace Buttons {

void handle() {
  if (M5.BtnPWR.wasHold()) { Power::off(); return; }
  if (M5.BtnPWR.wasClicked()) {
    App::screenOn = !App::screenOn;
    M5.Display.setBrightness(App::screenOn ? App::BRIGHT : 0);
    if (App::screenOn) App::draw();
    return;
  }
  if (!App::screenOn && (M5.BtnA.wasPressed() || M5.BtnB.wasPressed())) {
    App::screenOn = true;  // any button wakes the screen up (and does nothing else)
    M5.Display.setBrightness(App::BRIGHT);
    M5.BtnA.wasClicked();
    M5.BtnB.wasClicked();
    return;
  }
  if (M5.BtnB.pressedFor(5000)) {
    UI::overlayForgot();
    App::forgetWifi(true);
  }
  if (M5.BtnA.pressedFor(5000)) {
    App::saveStats(true);
    UI::overlayMessage(T("Restarting", "Reiniciando"), T("back in a few seconds", "volta em alguns segundos"));
    delay(800);
    ESP.restart();
  }
  if (M5.BtnA.wasClicked() && App::mode == App::RUN) {
    App::toggleBlock();
    App::draw();
  }
  if (M5.BtnB.wasClicked()) {
    if (App::mode == App::RUN && !App::guideDone && !BL::updating()) {
      App::guideDone = true;
      App::prefs.putBool("guide", true);
    } else {
      App::page++;
    }
    App::draw();
  }
}

void drawOverlay() {
  if (M5.BtnB.isPressed()) {
    uint32_t held = millis() - M5.BtnB.lastChange();
    if (held > 800) UI::overlayReset((held - 800) / 4200.0f);
  } else if (M5.BtnA.isPressed()) {
    uint32_t held = millis() - M5.BtnA.lastChange();
    if (held > 800) UI::overlayHold(T("Hold to", "Segure para"), T("restart", "reiniciar"), (held - 800) / 4200.0f);
  }
}

}  // namespace Buttons
