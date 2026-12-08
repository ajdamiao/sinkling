// Sinkling: a pocket ad-blocking DNS server for the M5StickC Plus.
//
// Boot: animation -> load blocklist -> join Wi-Fi (or open the setup portal) -> serve DNS + dashboard.
// The modules:
//   core/    app state, settings, stats, language        dns/  DNS server and blocklist
//   net/     Wi-Fi, web server and API, device names      pet/  the mascot
//   device/  the board: buttons, power, battery          ui/   everything drawn on the screen
// Boards: device/m5stick + ui/m5 (M5StickC Plus), device/generic + ui/headless (any ESP32, no screen).
#include <WiFi.h>
#include <Preferences.h>
#include <time.h>
#include "core/app.h"
#include "core/auth.h"
#include "core/config.h"
#include "core/i18n.h"
#include "core/state.h"
#include "core/util.h"
#include "device/board.h"
#include "device/buttons.h"
#include "dns/blocklist.h"
#include "dns/dnsproxy.h"
#include "dns/groups.h"
#include "dns/local.h"
#include "net/arp.h"
#include "net/names.h"
#include "net/web.h"
#include "net/wifi.h"
#include "pet/pet.h"
#include "ui/ui.h"

static uint32_t portalStart = 0, lastSave = 0, lastAutoChk = 0, lastUpdTry = 0;

static void loadLanguage() {  // before the boot animation (English is the default)
  Preferences p;
  p.begin("adblock", true);
  I18n::lang = p.getUChar("lang", I18n::EN);
  p.end();
}

static void startPortal() {
  App::mode = App::PORTAL;
  Net::startAccessPoint();
  Web::beginPortal();
  portalStart = millis();
  Serial.println("[PORTAL] AP " AP_SSID " at 192.168.4.1");
}

static void startRun() {
  App::mode = App::RUN;
  St::ownIp = (uint32_t)WiFi.localIP();
  String d1 = App::prefs.getString("dns1", DEFAULT_DNS1), d2 = App::prefs.getString("dns2", DEFAULT_DNS2);
  Net::setOwnDns(d1);
  Auth::begin();
  Local::begin();
  Groups::begin();
  DNSP::setBypass(App::prefs.getString("byp", ""));
  DNSP::start(d1, d2);
  Net::startServices();
  Web::beginDashboard();
  App::listCnt = BL::listCount();
  Names::begin();
  if (BL::count() == 0) App::wantUpdate = true;  // flashed from the browser: download the lists on the device
  Serial.printf("[RUN] %s  IP %s  list=%u domains\n", Board::name(), WiFi.localIP().toString().c_str(), BL::count());
}

// keeps the device responsive while the blocklists download on the device
static void onUpdateProgress() {
  Board::update();
  Buttons::handle();
  Web::loop();
  if (millis() - App::lastDraw > 1000) App::draw();  // no sprite during updates: draw less often
}

// downloads lists on the device when asked from the dashboard, when there are none, or every N days
// (Settings > Automatic list updates)
static void checkListUpdates(uint32_t now) {
  if (now - lastAutoChk > 60000) {
    lastAutoChk = now;
    BL::fixTime();
    time_t t = time(nullptr);
    uint32_t lu = BL::lastUpdate();
    uint32_t days = App::autoUpdateDays();
    if (days > 0 && lu > 1700000000 && t > 1700000000 && (uint32_t)t - lu > days * 86400UL) App::wantUpdate = true;
    if (BL::count() == 0 && now - lastUpdTry > 30UL * 60UL * 1000UL) App::wantUpdate = true;  // retry if it failed
  }
  if (App::wantUpdate && WiFi.isConnected() && !BL::updating()) {
    App::wantUpdate = false;
    lastUpdTry = now;
    UI::releaseSprite();  // free RAM for the download
    DNSP::clearCache();
    BL::update();
    UI::restoreSprite();
    App::draw();
  }
}

void setup() {
  Board::begin();
  loadLanguage();
  UI::begin();
  UI::setBrightness(App::BRIGHT);
  Pet::begin();  // before the animation: it shows the mascot (or the egg, if not hatched yet)
  UI::bootIntro();

  App::begin();
  if (!BL::begin()) Serial.println("[ERROR] LittleFS");
  BL::setProgressCb(onUpdateProgress);
  UI::bootStatus((String(T("loading ", "carregando ")) + fmtNum(BL::count()) + T(" domains", " dominios")).c_str(), 0.3f);

  String ssid = App::prefs.getString("ssid", "");
  if (!ssid.length()) {
    UI::bootStatus(T("opening setup", "abrindo configuracao"), 0.8f);
    startPortal();
    UI::bootStatus(T("network " AP_SSID " ready", "rede " AP_SSID " pronta"), 1.0f, true);
  } else if (Net::connect(ssid, App::prefs.getString("pass", ""))) {
    startRun();
    UI::bootStatus((String(T("DNS ready - ", "DNS pronto - ")) + WiFi.localIP().toString()).c_str(), 1.0f, true);
  } else {
    App::failSsid = ssid;
    UI::bootStatus(T("could not connect, opening setup", "nao conectou, abrindo configuracao"), 0.9f);
    startPortal();
    UI::bootStatus(T("network " AP_SSID " ready", "rede " AP_SSID " pronta"), 1.0f, true);
  }
  delay(700);
  UI::bootFinish();
  if (Pet::needsBirth()) UI::birth(Pet::hatch());  // first launch: the mascot hatches
  App::draw();
  UI::fadeIn();
}

void loop() {
  Board::update();
  Buttons::handle();
  App::tick();
  uint32_t now = millis();

  if (App::mode == App::PORTAL) {
    Net::captiveLoop();
    Web::loop();
    // a saved network failed (e.g. router was off): try again later if nobody is using the portal
    if (App::failSsid.length() && now - portalStart > PORTAL_RETRY_MS && WiFi.softAPgetStationNum() == 0) ESP.restart();
  } else {
    Web::loop();
    Names::loop();
    Arp::loop();
    if (!App::guideDone && St::clientSeen) {  // first query from another device: the DNS is set up
      App::guideDone = true;
      App::prefs.putBool("guide", true);
      App::toast(T("It works!", "Funcionando!"), true);
    }
    checkListUpdates(now);
    if (now - lastSave > 5UL * 60UL * 1000UL) { lastSave = now; App::saveStats(); }
  }

  if (now - App::lastDraw > 200) App::draw();
  delay(5);
}
