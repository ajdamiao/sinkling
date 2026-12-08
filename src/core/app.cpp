#include "core/app.h"
#include <M5Unified.h>
#include <WiFi.h>
#include "core/i18n.h"
#include "core/state.h"
#include "dns/blocklist.h"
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

void begin() {
  prefs.begin("adblock", false);
  St::enabled = prefs.getBool("en", true);
  St::baseQ = savedQ = prefs.getUInt("tq", 0);
  St::baseB = savedB = prefs.getUInt("tb", 0);
  guideDone = prefs.getBool("guide", false);
}

uint32_t totalQ() { return St::baseQ + St::sessQ; }
uint32_t totalB() { return St::baseB + St::sessB; }

void saveStats(bool force) {
  uint32_t q = totalQ(), b = totalB();
  if (!force && q == savedQ && b == savedB) return;
  prefs.putUInt("tq", q);
  prefs.putUInt("tb", b);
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
  // hold-to-confirm progress for the long presses
  if (M5.BtnB.isPressed()) {
    uint32_t held = millis() - M5.BtnB.lastChange();
    if (held > 800) UI::overlayReset((held - 800) / 4200.0f);
  } else if (M5.BtnA.isPressed()) {
    uint32_t held = millis() - M5.BtnA.lastChange();
    if (held > 800) UI::overlayHold(T("Hold to", "Segure para"), T("restart", "reiniciar"), (held - 800) / 4200.0f);
  }
  if (millis() < toastUntil) UI::overlayToast(toastMsg, toastGood);
  UI::present();
}

void toast(const String& msg, bool good) {
  toastMsg = msg;
  toastGood = good;
  toastUntil = millis() + 1500;
}

void toggleBlock() {
  St::enabled = !St::enabled;
  prefs.putBool("en", St::enabled);
  toast(St::enabled ? T("Blocking on", "Bloqueio ativo") : T("Blocking paused", "Bloqueio pausado"), St::enabled);
}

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

void forgetWifi() {
  prefs.remove("ssid");
  prefs.remove("pass");
  prefs.remove("ip");
  prefs.remove("gw");
  prefs.remove("mk");
  prefs.putBool("guide", false);
  restart();
}

}  // namespace App
