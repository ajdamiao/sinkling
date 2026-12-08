#include "core/app.h"
#include <WiFi.h>
#include "core/auth.h"
#include "core/config.h"
#include "core/i18n.h"
#include "core/state.h"
#include "dns/blocklist.h"
#include "device/buttons.h"
#include "ui/ui.h"

namespace App {

Mode        mode = BOOT;
Preferences prefs;
int         page = 0;
bool        screenOn = true;
bool        guideDone = false;
bool        wantUpdate = false;
String      failSsid;
int         listCnt = 0;
uint32_t    lastDraw = 0;

static String   toastMsg;
static bool     toastGood = true;
static uint32_t toastUntil = 0;
static uint32_t savedQ = 0, savedB = 0;
static uint32_t pauseUntil = 0;  // millis; 0 = no timed pause

void begin() {
  prefs.begin("adblock", false);
  St::enabled = prefs.getBool("en", true);
  St::baseQ = savedQ = prefs.getUInt("tq", 0);
  St::baseB = savedB = prefs.getUInt("tb", 0);
  guideDone = prefs.getBool("guide", false);
  Daily d;
  if (prefs.getBytes("day", &d, sizeof(d)) == sizeof(d)) St::setDaily(d);
}

uint32_t totalQ() { return St::baseQ + St::sessQ; }
uint32_t totalB() { return St::baseB + St::sessB; }

void saveStats(bool force) {
  uint32_t q = totalQ(), b = totalB();
  if (!force && q == savedQ && b == savedB) return;
  prefs.putUInt("tq", q);
  prefs.putUInt("tb", b);
  Daily d;
  St::getDaily(d);
  prefs.putBytes("day", &d, sizeof(d));
  savedQ = q;
  savedB = b;
}

void draw() {
  lastDraw = millis();
  if (!screenOn) return;
  if (mode == PORTAL) UI::drawPortal((page + millis() / 10000) % 2, failSsid);
  else if (BL::updating()) UI::drawUpdating();
  else if (!guideDone) UI::drawGuide(WiFi.localIP().toString());
  else UI::drawPage(page);
  Buttons::drawOverlay();  // hold-to-confirm progress for the long presses
  if (millis() < toastUntil) UI::overlayToast(toastMsg, toastGood);
  UI::present();
}

void toast(const String& msg, bool good) {
  toastMsg = msg;
  toastGood = good;
  toastUntil = millis() + 1500;
}

void toggleBlock() {
  if (St::enabled) pause(0);
  else resume();
}

void pause(uint32_t minutes) {
  St::enabled = false;
  pauseUntil = minutes ? millis() + minutes * 60000UL : 0;
  if (!pauseUntil) pauseUntil = minutes ? 1 : 0;
  prefs.putBool("en", minutes != 0);  // a timed pause does not survive a restart
  toast(T("Blocking paused", "Bloqueio pausado"), false);
}

void resume() {
  St::enabled = true;
  pauseUntil = 0;
  prefs.putBool("en", true);
  toast(T("Blocking on", "Bloqueio ativo"), true);
}

uint32_t pauseLeft() {
  if (St::enabled || !pauseUntil) return 0;
  int32_t left = (int32_t)(pauseUntil - millis());
  return left > 0 ? (left + 999) / 1000 : 1;
}

void tick() {
  if (!St::enabled && pauseUntil && (int32_t)(millis() - pauseUntil) >= 0) resume();
}

uint8_t autoUpdateDays() { return prefs.getUChar("aud", AUTO_UPDATE_DAYS); }
void setAutoUpdateDays(uint8_t days) { prefs.putUChar("aud", days); }

void setLanguage(uint8_t lang) {
  I18n::lang = lang;
  prefs.putUChar("lang", lang);
  draw();
}

void restart() {
  saveStats(true);
  delay(300);
  ESP.restart();
}

void forgetWifi(bool resetPassword) {
  if (resetPassword) Auth::reset();
  prefs.remove("ssid");
  prefs.remove("pass");
  prefs.remove("ip");
  prefs.remove("gw");
  prefs.remove("mk");
  prefs.putBool("guide", false);
  restart();
}

}  // namespace App
