// Generic ESP32: the BOOT button (GPIO 0).
//   click: pause / resume blocking      hold 5 s: forget Wi-Fi and go back to setup
#include "device/buttons.h"
#include "core/app.h"
#include "core/config.h"
#include "core/state.h"

namespace Buttons {

static bool     down = false;
static uint32_t since = 0;

void handle() {
  bool pressed = digitalRead(BOOT_BUTTON_PIN) == LOW;
  uint32_t now = millis();
  if (pressed && !down) { down = true; since = now; }
  if (pressed && down && now - since >= 5000) {
    Serial.println("[BTN] forgetting Wi-Fi");
    App::forgetWifi(true);
  }
  if (!pressed && down) {
    down = false;
    uint32_t held = now - since;
    if (held >= 30 && held < 1000 && App::mode == App::RUN) {
      App::toggleBlock();
      Serial.printf("[BTN] blocking %s\n", St::enabled ? "on" : "paused");
    }
  }
}

void drawOverlay() {}

}  // namespace Buttons
