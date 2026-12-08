// Boot animation (shield -> mascot), boot progress, first-launch hatching and fades.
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

// ======================= boot animation =======================
// logo shield (viewBox 24x24), sampled as a polyline
struct Pt { float x, y; };
static Pt   shield[40];
static int  shieldN = 0;
static float shieldLen = 0;
static const float LS = 1.6f, LX = 120 - 12 * LS, LY = 22;   // logo scale/position

static void bez(Pt p0, Pt p1, Pt p2, Pt p3, int steps) {
  for (int i = 1; i <= steps; i++) {
    float t = (float)i / steps, u = 1 - t;
    shield[shieldN++] = {u * u * u * p0.x + 3 * u * u * t * p1.x + 3 * u * t * t * p2.x + t * t * t * p3.x,
                         u * u * u * p0.y + 3 * u * u * t * p1.y + 3 * u * t * t * p2.y + t * t * t * p3.y};
  }
}
static void buildShield() {
  if (shieldN) return;
  shield[shieldN++] = {12, 3};
  shield[shieldN++] = {19, 6};
  shield[shieldN++] = {19, 12};
  bez({19, 12}, {19, 16.2f}, {16, 19.6f}, {12, 21}, 12);
  bez({12, 21}, {8, 19.6f}, {5, 16.2f}, {5, 12}, 12);
  shield[shieldN++] = {5, 6};
  shield[shieldN++] = {12, 3};
  for (int i = 1; i < shieldN; i++) shieldLen += hypotf(shield[i].x - shield[i - 1].x, shield[i].y - shield[i - 1].y);
}
static void polyPartial(const Pt* p, int n, float total, float frac, uint16_t col) {
  float want = total * frac, acc = 0;
  for (int i = 1; i < n && acc < want; i++) {
    float seg = hypotf(p[i].x - p[i - 1].x, p[i].y - p[i - 1].y);
    float k = std::min(1.0f, (want - acc) / seg);
    float x0 = LX + p[i - 1].x * LS, y0 = LY + p[i - 1].y * LS;
    float x1 = LX + (p[i - 1].x + (p[i].x - p[i - 1].x) * k) * LS;
    float y1 = LY + (p[i - 1].y + (p[i].y - p[i - 1].y) * k) * LS;
    g->drawWideLine(x0, y0, x1, y1, 1.25f, col);
    acc += seg;
  }
}
static const Pt checkPts[3] = {{9, 12}, {11, 14}, {15, 10}};
static const float checkLen = 2.828f + 5.657f;

static void drawLogo(float shieldF, float checkF, float glowF) {
  if (glowF > 0 && glowF < 1) {  // pulse: circle that grows and fades
    float r = 8 + glowF * 22;
    g->fillCircle(120, LY + 12 * LS, r, mix(C_BG, C_ACC, 0.45f * (1 - glowF)));
  }
  polyPartial(shield, shieldN, shieldLen, shieldF, C_ACC);
  if (checkF > 0) polyPartial(checkPts, 3, checkLen, checkF, C_ACC);
}
// "by @ajdamiao" centered in the footer, with fade (f 0..1)
static void byline(float f) {
  if (f <= 0) return;
  const char* by = "by ";
  int w1 = tw(by, F_MICRO), w2 = tw(HANDLE, F_MICRO), x = 120 - (w1 + w2) / 2;
  text(x, 122, by, mix(C_BG, C_MUT, f), F_MICRO);
  text(x + w1, 122, HANDLE, mix(C_BG, C_ACC, f), F_MICRO);
}
static float s_bar = 0;  // current bar position (animated)

static void drawBootFrame(float titleF, float bar, const char* msg, uint16_t msgCol) {
  clear();
  uint32_t now = millis();
  if (Pet::needsBirth()) drawEgg(102 + (int)(sinf(now / 160.0f) * 1.5f), 12, 3, 0, 0);
  else drawPet(90, 10, 3, Pet::FELIZ, (now % 3000) < 150, now / 300);
  int dy = (int)((1 - titleF) * 6);
  text(120, 68 + dy, "Sinkling", mix(C_BG, C_TXT, titleF), F_TITLE, top_center);
  if (titleF >= 1) {
    g->fillRect(60, 92, 120, 2, C_LINE);
    g->fillRect(60, 92, (int)(120 * bar), 2, C_ACC);
    if (msg) text(120, 101, fit(msg, 220, F_SMALL), msgCol, F_SMALL, top_center);
  }
  byline(1);
  present();
}

void bootIntro() {
  buildShield();
  // shield draws itself -> turns into Nulo (or the egg) -> wakes up and jumps -> name -> signature
  const bool egg = Pet::needsBirth();
  uint32_t t0 = millis();
  for (;;) {
    uint32_t t = millis() - t0;
    clear();
    float sF = std::min(1.0f, t / 700.0f);
    sF = 1 - (1 - sF) * (1 - sF);
    float gF = t < 650 ? 0 : std::min(1.0f, (t - 650) / 450.0f);
    float fade = t < 900 ? 0 : std::min(1.0f, (t - 900) / 400.0f);   // shield fades out
    float rev = t < 900 ? 0 : std::min(1.0f, (t - 900) / 600.0f);    // mascot appears
    float tF = t < 1800 ? 0 : std::min(1.0f, (t - 1800) / 400.0f);
    float bF = t < 2200 ? 0 : std::min(1.0f, (t - 2200) / 350.0f);
    if (gF > 0 && gF < 1) g->fillCircle(120, LY + 12 * LS, 8 + gF * 22, mix(C_BG, C_ACC, 0.45f * (1 - gF)));
    if (fade < 1) polyPartial(shield, shieldN, shieldLen, sF, mix(C_ACC, C_BG, fade));
    if (rev > 0) {
      if (egg) {
        if (rev >= 1) drawEgg(102, 12, 3, 0, 0);
        else drawEgg(102, 12 + (int)((1 - rev) * 6), 3, 0, 0);
      } else {
        int hop = (t > 1650 && t < 2000) ? (int)(6 * sinf((t - 1650) / 350.0f * 3.14159f)) : 0;
        drawPet(90, 10 - hop, 3, Pet::FELIZ, t < 1650, t / 300, rev);
      }
    }
    if (tF > 0) text(120, 68 + (int)((1 - tF) * 6), "Sinkling", mix(C_BG, C_TXT, tF), F_TITLE, top_center);
    byline(bF);
    present();
    if (bF >= 1) break;
    delay(16);
  }
  s_bar = 0;
}

void bootStatus(const char* msg, float frac, bool done) {
  float from = s_bar;
  for (int i = 1; i <= 10; i++) {  // bar slides to the new value
    float k = i / 10.0f;
    k = 1 - (1 - k) * (1 - k);
    drawBootFrame(1, from + (frac - from) * k, msg, done ? C_ACC : C_MUT);
    delay(18);
  }
  s_bar = frac;
}

void bootFinish() {
  for (int b = bright; b >= 0; b -= 8) { M5.Display.setBrightness(b); delay(12); }
  M5.Display.setBrightness(0);
}
void fadeIn() {
  for (int b = 0; b <= bright; b += 8) { M5.Display.setBrightness(b); delay(12); }
  M5.Display.setBrightness(bright);
}

void birth(const String& name) {
  const int PX = 4;
  const int ex = 120 - 6 * PX, ey = 20;
  uint32_t t0 = millis();
  M5.Display.setBrightness(bright);
  // 1) egg wobbling, harder and harder, and cracking
  for (;;) {
    uint32_t t = millis() - t0;
    if (t > 2800) break;
    clear();
    float amp = t < 1200 ? 1 : (t < 2200 ? 2 : 3);
    int wob = (int)(amp * sinf(t / (t < 1600 ? 140.0f : 70.0f)));
    int cracks = t < 1400 ? 0 : (int)((t - 1400) / 110);
    drawEgg(ex + wob, ey, PX, cracks, 0);
    text(120, 96, t < 1400 ? T("an egg appeared...", "um ovo apareceu...") : T("someone is in there!", "tem alguem ai dentro!"), C_MUT, F_SMALL, top_center);
    present();
    delay(16);
  }
  // 2) shell opens with a flash
  t0 = millis();
  for (;;) {
    uint32_t t = millis() - t0;
    if (t > 500) break;
    float k = t / 500.0f;
    g->fillScreen(mix(C_ACC, C_BG, k));
    drawEgg(ex, ey, PX, 12, (int)(k * 30));
    present();
    delay(16);
  }
  // 3) Nulo appears and the name is typed out
  t0 = millis();
  const int px = ex - 4 * PX;  // mascot grid is 20 columns wide
  for (;;) {
    uint32_t t = millis() - t0;
    if (t > 5200) break;
    clear();
    int hop = t < 600 ? (int)(6 * sinf(t / 600.0f * 3.14159f)) : 0;
    drawPet(px, 14 - hop, PX, t < 1800 ? Pet::RECORDE : Pet::FELIZ, (t % 2600) < 140, t / 250);
    text(120, 84, T("hatched! your Sinkling is called", "nasceu! seu Sinkling se chama"), C_MUT, F_SMALL, top_center);
    int chars = t < 900 ? 0 : std::min((int)name.length(), (int)((t - 900) / 70));
    String typed = name.substring(0, chars);
    const lgfx::IFont* f = tw(name, F_MID) <= 220 ? F_MID : F_TITLE;
    text(120, 100, typed, C_ACC, f, top_center);
    if (chars < (int)name.length() && (t / 250) % 2) {  // cursor
      int cx = 120 + tw(typed, f) / 2 + 2;
      g->fillRect(cx, 104, 2, 14, C_ACC);
    }
    present();
    delay(16);
  }
  for (int b = bright; b >= 0; b -= 8) { M5.Display.setBrightness(b); delay(12); }
  M5.Display.setBrightness(0);
}


}  // namespace UI
