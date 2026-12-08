// Canvas, sprite management and the basic drawing helpers.
#include <M5Unified.h>
#include <WiFi.h>
#include <time.h>
#include "core/config.h"
#include "core/i18n.h"
#include "core/state.h"
#include "dns/blocklist.h"
#include "dns/dnsproxy.h"
#include "pet/pet.h"
#include "ui/ui.h"
#include "ui/m5/gfx.h"
#include "ui/m5/sprites.h"

namespace UI {

M5Canvas         cv(&M5.Display);
lgfx::LovyanGFX* g = &M5.Display;
bool             hasSprite = false;
uint8_t          bright = 90;

// ---------- utilities ----------
String fmtPt(uint32_t n) {  // 48213 -> "48.213"
  char b[16];
  snprintf(b, sizeof(b), "%u", n);
  String s = b, o;
  int len = s.length();
  for (int i = 0; i < len; i++) {
    o += s[i];
    int rest = len - 1 - i;
    if (rest > 0 && rest % 3 == 0) o += T(',', '.');
  }
  return o;
}
String fmtK(uint32_t n) {
  char b[16];
  if (n < 1000) snprintf(b, sizeof(b), "%u", n);
  else snprintf(b, sizeof(b), "%uk", (n + 500) / 1000);
  return b;
}
String fmtAge(uint32_t s) {
  char b[16];
  if (s < 60) snprintf(b, sizeof(b), "%us", s);
  else if (s < 3600) snprintf(b, sizeof(b), "%umin", s / 60);
  else if (s < 86400) snprintf(b, sizeof(b), "%uh", s / 3600);
  else snprintf(b, sizeof(b), "%ud", s / 86400);
  return b;
}
String pct(uint32_t part, uint32_t total) {
  char b[16];
  float p = total ? 100.0f * part / total : 0;
  snprintf(b, sizeof(b), "%.1f%%", p);
  if (I18n::lang == I18n::PT) for (char* c = b; *c; c++) if (*c == '.') *c = ',';
  return b;
}
uint16_t mix(uint16_t a, uint16_t b, float t) {  // a->b
  if (t <= 0) return a;
  if (t >= 1) return b;
  int ar = (a >> 11) & 31, ag = (a >> 5) & 63, ab = a & 31;
  int br = (b >> 11) & 31, bg = (b >> 5) & 63, bb = b & 31;
  return ((int)(ar + (br - ar) * t) << 11) | ((int)(ag + (bg - ag) * t) << 5) | (int)(ab + (bb - ab) * t);
}

void text(int x, int y, const String& s, uint16_t col, const lgfx::IFont* f, textdatum_t d) {
  g->setFont(f);
  g->setTextColor(col);
  g->setTextDatum(d);
  g->drawString(s, x, y);
}
String fit(String s, int w, const lgfx::IFont* f) {
  g->setFont(f);
  if (g->textWidth(s) <= w) return s;
  while (s.length() > 1 && g->textWidth(s + "..") > w) s.remove(s.length() - 1);
  return s + "..";
}
int tw(const String& s, const lgfx::IFont* f) { g->setFont(f); return g->textWidth(s); }

// top bar: uppercase label (with optional dot) + right side
void topBar(const char* label, uint16_t col, int dot, const String& right, bool handle) {
  int x = 10;
  if (dot == 1) { g->fillCircle(12, 11, 2, col); x = 18; }        // round dot (active)
  if (dot == 2) { g->fillRect(10, 9, 5, 5, col); x = 18; }        // square (paused)
  if (dot == 3) { g->drawCircle(12, 11, 2, col); x = 18; }        // ring (waiting)
  text(x, 8, label, col, F_MICRO);
  text(230, 8, right, C_MUT, F_MICRO, top_right);
  if (handle) text(230 - tw(right, F_MICRO) - 6, 8, HANDLE, C_TXT, F_MICRO, top_right);
}

String battery() { return String((int)M5.Power.getBatteryLevel()) + "%"; }
String counter(int p) { return String(p + 1) + "/" + String(PAGES); }

// ---------- sprite ----------
void begin() {
  M5.Display.setRotation(3);
  M5.Display.setBrightness(bright);
  restoreSprite();
}
void releaseSprite() {
  if (!hasSprite) return;
  cv.deleteSprite();
  hasSprite = false;
  g = &M5.Display;
}
void restoreSprite() {
  if (hasSprite) return;
  cv.setColorDepth(16);
  hasSprite = cv.createSprite(240, 135) != nullptr;
  if (!hasSprite) { cv.setColorDepth(8); hasSprite = cv.createSprite(240, 135) != nullptr; }
  g = hasSprite ? (lgfx::LovyanGFX*)&cv : (lgfx::LovyanGFX*)&M5.Display;
  g->setTextWrap(false);
}
void setBrightness(uint8_t b) { bright = b; M5.Display.setBrightness(b); }
void clear() { g->fillScreen(C_BG); }
void present() { if (hasSprite) cv.pushSprite(0, 0); }

}  // namespace UI
