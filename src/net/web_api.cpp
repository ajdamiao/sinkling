// Normal mode: the dashboard page and its JSON API.
#include <WiFi.h>
#include "net/web.h"
#include "net/web_common.h"
#include "net/web_assets.h"
#include "net/names.h"
#include "net/wifi.h"
#include "core/app.h"
#include "core/config.h"
#include "core/i18n.h"
#include "core/state.h"
#include "core/util.h"
#include "device/board.h"
#include "dns/blocklist.h"
#include "dns/dnsproxy.h"
#include "pet/pet.h"

namespace Web {

static void ok() { server().send(200, "text/plain", "ok"); }

// GET /api/stats: everything the dashboard shows, refreshed every 2 s
static void apiStats() {
  static LogEntry e[LOG_N];
  int n = St::snapshot(e, LOG_N, false);
  char last[60];
  St::lastBlocked(last, sizeof(last));
  String j;
  j.reserve(5200);
  j += "{\"en\":"; j += St::enabled ? 1 : 0;
  j += ",\"ip\":\"" + WiFi.localIP().toString() + "\"";
  j += ",\"q\":" + String(App::totalQ()) + ",\"b\":" + String(App::totalB());
  j += ",\"sq\":" + String(St::sessQ) + ",\"sb\":" + String(St::sessB);
  j += ",\"dom\":" + String(BL::count()) + ",\"lu\":" + String(BL::lastUpdate());
  j += ",\"last\":\"" + jsonEsc(last) + "\"";
  j += ",\"upd\":"; j += BL::updating() ? 1 : 0;
  j += ",\"ul\":" + String(BL::curList) + ",\"nl\":" + String(BL::numLists);
  j += ",\"un\":\"" + jsonEsc(BL::curName) + "\",\"ub\":" + String(BL::curBytes) + ",\"ua\":" + String(BL::totalAdded);
  j += ",\"full\":"; j += BL::fsFull ? 1 : 0;
  j += ",\"us\":\"" + DNSP::upstreamStr() + "\"";
  j += ",\"up\":" + String(millis() / 1000) + ",\"rssi\":" + String(WiFi.RSSI());
  j += ",\"heap\":" + String(ESP.getFreeHeap()) + ",\"bat\":" + String(Board::battery());
  j += ",\"fu\":" + String(BL::fsUsed()) + ",\"ft\":" + String(BL::fsTotal());
  j += ",\"board\":\"" + String(Board::name()) + "\"";
  j += ",\"lc\":" + String(App::listCnt) + ",\"chg\":" + String(Board::charging() ? 1 : 0);
  // mascot
  float pf;
  int lv = Pet::level(Pet::eaten(), &pf);
  j += ",\"pn\":\"" + jsonEsc(Pet::name()) + "\",\"plv\":" + String(lv) + ",\"pln\":\"" + Pet::levelName(lv) + "\"";
  j += ",\"pf\":" + String(pf, 3) + ",\"pmod\":" + String(Pet::model()) + ",\"lang\":\"" + I18n::code() + "\"";
  j += ",\"pm\":\"" + String(Pet::moodId(Pet::mood())) + "\",\"pc\":" + String(Pet::combos()) + ",\"pe\":" + String(Pet::eaten());
  // last 24 hours, one [queries, blocked] pair per hour
  static uint32_t hq[HOURS], hb[HOURS];
  St::hourly(hq, hb);
  j += ",\"h\":[";
  for (int i = 0; i < HOURS; i++) { if (i) j += ","; j += "[" + String(hq[i]) + "," + String(hb[i]) + "]"; }
  j += "]";
  static TopEntry te[8];
  int tn = St::topBlocked(te, 8);
  j += ",\"top\":[";
  for (int i = 0; i < tn; i++) { if (i) j += ","; j += "[\"" + jsonEsc(te[i].d) + "\"," + String(te[i].n) + "]"; }
  j += "]";
  // recent queries: [domain, blocked, client ip, type, seconds ago, device name]
  j += ",\"log\":[";
  for (int i = 0; i < n; i++) {
    if (i) j += ",";
    j += "[\"" + jsonEsc(e[i].d) + "\"," + String(e[i].blk) + ",\"" + IPAddress(e[i].ip).toString() + "\"," +
         String(e[i].type) + "," + String((millis() - e[i].t) / 1000) + ",\"" + jsonEsc(Names::get(e[i].ip)) + "\"]";
  }
  j += "]}";
  server().send(200, "application/json", j);
}

// POST /api/pet: n=<name> | rnd=1 | m=<style> | reset=1 (hatch again) | reset=all (start over)
static void apiPet() {
  WebServer& web = server();
  if (web.hasArg("reset")) {
    if (web.arg("reset") == "all") Pet::wipe();
    else Pet::reset();
    ok();
    App::restart();
    return;
  }
  if (web.hasArg("m")) {
    Pet::setModel((uint8_t)web.arg("m").toInt());
    App::page = 0;
    App::draw();
    ok();
    return;
  }
  bool good = web.hasArg("rnd") ? Pet::setName(Pet::randomName()) : Pet::setName(web.arg("n"));
  if (!good) { web.send(400, "text/plain", "Invalid name"); return; }
  App::page = 0;
  App::toast(String(T("I am now ", "Agora sou ")) + Pet::name() + "!", true);
  web.send(200, "text/plain", Pet::name());
}

static void apiLists() {
  String j = "{\"text\":\"" + jsonEsc(BL::listsText()) + "\",\"st\":[";
  bool first = true;
  for (auto& s : BL::statuses()) {
    if (!first) j += ",";
    first = false;
    j += "[\"" + jsonEsc(s.url) + "\"," + String(s.code) + "," + String(s.domains) + "]";
  }
  j += "]}";
  server().send(200, "application/json", j);
}

static void apiSetDns() {
  WebServer& web = server();
  String a = web.arg("d1"), b = web.arg("d2");
  a.trim();
  b.trim();
  IPAddress t;
  if (!t.fromString(a)) { web.send(400, "text/plain", "Invalid DNS"); return; }
  App::prefs.putString("dns1", a);
  App::prefs.putString("dns2", b);
  DNSP::setUpstream(a, b);
  Net::setOwnDns(a);
  ok();
}

void beginDashboard() {
  WebServer& web = server();
  beginCommon();
  web.on("/", HTTP_GET, [] { server().send_P(200, "text/html", DASH_HTML); });
  web.on("/api/stats", HTTP_GET, apiStats);
  web.on("/api/toggle", HTTP_POST, [] { App::toggleBlock(); ok(); });
  web.on("/api/update", HTTP_POST, [] { if (!BL::updating()) App::wantUpdate = true; ok(); });
  web.on("/api/lists", HTTP_GET, apiLists);
  web.on("/api/lists", HTTP_POST, [] { BL::saveLists(server().arg("t")); App::listCnt = BL::listCount(); ok(); });
  web.on("/api/allow", HTTP_GET, [] { server().send(200, "text/plain", BL::allowText()); });
  web.on("/api/allow", HTTP_POST, [] { BL::saveAllow(server().arg("t")); ok(); });
  web.on("/api/dns", HTTP_GET, [] {
    server().send(200, "application/json", "{\"d1\":\"" + App::prefs.getString("dns1", DEFAULT_DNS1) + "\",\"d2\":\"" +
                                               App::prefs.getString("dns2", DEFAULT_DNS2) + "\"}");
  });
  web.on("/api/dns", HTTP_POST, apiSetDns);
  web.on("/api/pet", HTTP_POST, apiPet);
  web.on("/api/name", HTTP_POST, [] {
    IPAddress a;
    if (!a.fromString(server().arg("ip"))) { server().send(400, "text/plain", "Invalid IP"); return; }
    Names::setManual((uint32_t)a, server().arg("n"));
    ok();
  });
  web.on("/api/reboot", HTTP_POST, [] { ok(); App::restart(); });
  web.on("/api/reset", HTTP_POST, [] { ok(); App::forgetWifi(); });
  web.on("/api/clearstats", HTTP_POST, [] {
    St::baseQ = St::baseB = 0;
    St::sessQ = St::sessB = 0;
    App::saveStats(true);
    ok();
  });
  web.onNotFound([] { server().send(404, "text/plain", "not found"); });
  web.begin();
}

}  // namespace Web
