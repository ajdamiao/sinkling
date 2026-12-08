// Any ESP32 with 4 MB of flash and no screen (DevKit, WROOM, WROVER...).
// The status LED shows what is going on:
//   setup mode: slow blink   blocking: on, with a short flicker for each blocked domain   paused: off
#include "device/board.h"
#include "core/app.h"
#include "core/config.h"
#include "core/state.h"

namespace Board {

static uint32_t lastBlocked = 0, flickerUntil = 0;

const char* name() { return "ESP32"; }
bool hasScreen() { return false; }

void begin() {
  Serial.begin(115200);
  pinMode(BOOT_BUTTON_PIN, INPUT_PULLUP);
  if (STATUS_LED_PIN >= 0) pinMode(STATUS_LED_PIN, OUTPUT);
}

static void led(bool on) {
  if (STATUS_LED_PIN >= 0) digitalWrite(STATUS_LED_PIN, on ? HIGH : LOW);
}

void update() {
  uint32_t now = millis();
  if (St::sessB != lastBlocked) { lastBlocked = St::sessB; flickerUntil = now + 60; }
  if (App::mode == App::PORTAL || App::mode == App::BOOT) led((now / 500) % 2);
  else if (!St::enabled) led(false);
  else led(now >= flickerUntil);
}

int  battery() { return -1; }
bool charging() { return false; }

}  // namespace Board
