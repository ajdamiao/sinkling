// Boards without a screen: the UI calls only print the important moments to the serial log.
// Everything else (stats, mascot, settings) is in the web dashboard.
#include "ui/ui.h"

namespace UI {

static String lastStatus;

void begin() {}
void releaseSprite() {}
void restoreSprite() {}
void setBrightness(uint8_t) {}
void clear() {}
void present() {}

void bootIntro() { Serial.println("\n[Sinkling] starting"); }
void bootStatus(const char* msg, float, bool) {
  if (lastStatus == msg) return;  // called repeatedly while connecting
  lastStatus = msg;
  Serial.printf("[BOOT] %s\n", msg);
}
void birth(const String& name) { Serial.printf("[PET] hatched! your Sinkling is called %s\n", name.c_str()); }
void bootFinish() {}
void fadeIn() {}

void drawPortal(int, const String&) {}
void drawGuide(const String&) {}
void drawUpdating() {}
void drawPage(int) {}
void overlayToast(const String& msg, bool) {  // redrawn while visible: log it once
  static String last;
  static uint32_t at = 0;
  if (msg == last && millis() - at < 3000) return;
  last = msg;
  at = millis();
  Serial.printf("[INFO] %s\n", msg.c_str());
}
void overlayReset(float) {}
void overlayHold(const char*, const char*, float) {}
void overlayMessage(const char* title, const char*) { Serial.printf("[INFO] %s\n", title); }
void overlayForgot() { Serial.println("[INFO] Wi-Fi forgotten"); }

}  // namespace UI
