// Normal mode: the dashboard page and its JSON API. Everything except the login needs a session.
#include <WiFi.h>
#include <LittleFS.h>
#include "net/web.h"
#include "net/web_common.h"
#include "net/web_assets.h"
#include "net/names.h"
#include "net/wifi.h"
#include "core/app.h"
#include "core/auth.h"
#include "core/config.h"
#include "core/i18n.h"
#include "core/state.h"
#include "core/util.h"
#include "device/board.h"
#include "dns/blocklist.h"
#include "dns/dnsproxy.h"
#include "dns/local.h"
#include "dns/groups.h"
#include "dns/rules.h"
#include "net/arp.h"
#include "pet/pet.h"

namespace Web {

static void ok() { server().send(200, "text/plain", "ok"); }

// registers a route that needs a signed-in session
static void on(const char* uri, HTTPMethod m, std::function<void()> h) {
  server().on(uri, m, [h] {
    if (!authed()) { server().send(401, "text/plain", "login"); return; }
    h();
  });
}

static String readFs(const char* path) {
  File f = LittleFS.open(path, "r");
  if (!f) return String();
  String s = f.readString();
  f.close();
  return s;
}

static void writeFs(const char* path, const String& t) {
  File f = LittleFS.open(path, "w");
  if (f) { f.print(t); f.close(); }
}

// log entries as JSON: [domain, status, client ip, type, seconds ago, device name]
// status: 0 allowed, 1 blocked, 2 blocked (CNAME), 3 refused (rate limit), 4 local record
static void logJson(String& j, const LogEntry* e, int n) {
  j += "[";
  for (int i = 0; i < n; i++) {
    if (i) j += ",";
    j += "[\"" + jsonEsc(e[i].d) + "\"," + String(e[i].blk) + ",\"" + IPAddress(e[i].ip).toString() + "\"," +
         String(e[i].type) + "," + String((millis() - e[i].t) / 1000) + ",\"" + jsonEsc(Names::get(e[i].ip)) + "\"]";
  }
  j += "]";
}

// GET /api/log?q=<text>&ip=<client>&b=1: search the last LOG_N queries
static void apiLog() {
  WebServer& web = server();
  IPAddress a;
  uint32_t ip = a.fromString(web.arg("ip")) ? (uint32_t)a : 0;
  String q = web.arg("q");
  q.toLowerCase();
  q.trim();
  LogEntry* e = (LogEntry*)malloc(sizeof(LogEntry) * LOG_N);
  if (!e) { web.send(503, "text/plain", "busy"); return; }
  int n = St::snapshot(e, LOG_N, web.arg("b") == "1", q.c_str(), ip);
  String j;
  j.reserve(n * 90 + 8);
  logJson(j, e, n);
  free(e);
  web.send(200, "application/json", j);
}

// GET /api/stats: everything the dashboard shows, refreshed every 2 s
static void apiStats() {
  static LogEntry e[10];
  int n = St::snapshot(e, 10, false);
  char last[60];
  St::lastBlocked(last, sizeof(last));
  String j;
  j.reserve(5600);
  j += "{\"en\":"; j += St::enabled ? 1 : 0;
  j += ",\"pu\":" + String(App::pauseLeft());
  j += ",\"ch\":" + String(DNSP::cacheHits()) + ",\"ce\":" + String(DNSP::cacheEntries()) + ",\"fw\":" + String(DNSP::forwarded());
  j += ",\"pd\":"; j += Auth::isDefault() ? 1 : 0;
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
  j += ",\"pf\":" + String(pf, 3) + ",\"pmod\":" + String(Pet::model()) + ",\"pac\":" + String(Pet::accessory()) + ",\"plk\":" + String(Pet::look()) + ",\"lang\":\"" + I18n::code() + "\"";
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
  // query types: A, AAAA, HTTPS, PTR, other
  uint32_t ty[5];
  St::types(ty);
  j += ",\"qt\":[" + String(ty[0]) + "," + String(ty[1]) + "," + String(ty[2]) + "," + String(ty[3]) + "," + String(ty[4]) + "]";
  // answered by: blocked, cache, local, primary upstream, secondary upstream, refused
  j += ",\"src\":[" + String(St::sessB) + "," + String(DNSP::cacheHits()) + "," + String(DNSP::localAnswers()) + "," +
       String(DNSP::upstreamCount(0)) + "," + String(DNSP::upstreamCount(1)) + "," + String(DNSP::refused()) + "]";
  j += ",\"u0\":\"" + DNSP::upstreamName(0) + "\",\"u1\":\"" + DNSP::upstreamName(1) + "\"";
  j += ",\"log\":";
  logJson(j, e, n);
  j += "}";
  server().send(200, "application/json", j);
}

// POST /api/pet: n=<name> | rnd=1 | m=<style> | a=<accessory> | reset=1 (hatch again) | reset=all (start over)
static void apiPet() {
  WebServer& web = server();
  if (web.hasArg("reset")) {
    if (web.arg("reset") == "all") Pet::wipe();
    else Pet::reset();
    ok();
    App::restart();
    return;
  }
  if (web.hasArg("m") || web.hasArg("a")) {
    if (web.hasArg("m")) Pet::setModel((uint8_t)web.arg("m").toInt());
    if (web.hasArg("a")) Pet::setAccessory((uint8_t)web.arg("a").toInt());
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

// GET /api/devices: [ip, name, queries, blocked, filtering off, mac] for the devices seen since boot
static void apiDevices() {
  static ClientStat c[CLIENTS_N];
  int n = St::topClients(c, CLIENTS_N);
  String j = "[";
  for (int i = 0; i < n; i++) {
    if (i) j += ",";
    j += "[\"" + IPAddress(c[i].ip).toString() + "\",\"" + jsonEsc(Names::get(c[i].ip)) + "\"," + String(c[i].q) + "," +
         String(c[i].b) + "," + (DNSP::bypassed(c[i].ip) ? "1" : "0") + ",\"" + Arp::macStr(c[i].ip) + "\"]";
  }
  j += "]";
  server().send(200, "application/json", j);
}

// GET /api/history: last 30 days, one [queries, blocked] pair per day (oldest first)
static void apiHistory() {
  static uint32_t q[DAYS], b[DAYS];
  bool ok = St::daily(q, b);
  String j = "{\"ok\":" + String(ok ? 1 : 0) + ",\"d\":[";
  for (int i = 0; i < DAYS; i++) { if (i) j += ","; j += "[" + String(q[i]) + "," + String(b[i]) + "]"; }
  j += "]}";
  server().send(200, "application/json", j);
}

// POST /api/bypass id=<ip or mac>&on=1|0: turn filtering off (on=1) or back on for one device
// (on=0 also removes the device's other identifier: ip2=<ip or mac>)
static void apiBypass() {
  Member m;
  String ip = server().arg("id"), ip2 = server().arg("id2");
  ip.trim();
  ip.toLowerCase();
  ip2.toLowerCase();
  if (!m.parse(ip)) { server().send(400, "text/plain", "Invalid device"); return; }
  String cur = App::prefs.getString("byp", ""), out;
  int start = 0;
  while (start < (int)cur.length()) {
    int e = cur.indexOf(',', start);
    if (e < 0) e = cur.length();
    String s = cur.substring(start, e);
    start = e + 1;
    if (s.length() && s != ip && s != ip2) out += s + ",";
  }
  if (server().arg("on") == "1") out += ip + ",";
  if (out.endsWith(",")) out.remove(out.length() - 1);
  App::prefs.putString("byp", out);
  DNSP::setBypass(out);
  ok();
}

// GET /api/backup: settings and rules as a text file (no Wi-Fi or password)
static void apiBackup() {
  String t = "# Sinkling backup\n# Restore it in Settings > Backup.\n[settings]\n";
  t += "dns1=" + App::prefs.getString("dns1", DEFAULT_DNS1) + "\n";
  t += "dns2=" + App::prefs.getString("dns2", DEFAULT_DNS2) + "\n";
  t += "autoupdate=" + String(App::autoUpdateDays()) + "\n";
  t += "lang=" + String(I18n::code()) + "\n";
  t += "bypass=" + App::prefs.getString("byp", "") + "\n";
  auto sect = [&](const char* name, const String& body) {
    t += "[" + String(name) + "]\n" + body;
    if (body.length() && !body.endsWith("\n")) t += "\n";
  };
  sect("allow", BL::allowText());
  sect("block", BL::denyText());
  sect("local", Local::text());
  sect("names", readFs("/names.txt"));
  String g = Groups::text(), gi;  // indented: its [Group] lines must not look like backup sections
  int gs = 0;
  while (gs < (int)g.length()) {
    int e = g.indexOf('\n', gs);
    if (e < 0) e = g.length();
    gi += "  " + g.substring(gs, e) + "\n";
    gs = e + 1;
  }
  sect("groups", gi);
  sect("lists", BL::listsText());
  server().sendHeader("Content-Disposition", "attachment; filename=sinkling-backup.txt");
  server().send(200, "text/plain", t);
}

// POST /api/restore t=<backup text>: applies every section found, then restarts
static void apiRestore() {
  String t = server().arg("t");
  if (!t.startsWith("# Sinkling backup")) { server().send(400, "text/plain", "Not a Sinkling backup"); return; }
  String sec, body;
  auto apply = [&]() {
    if (sec == "settings") {
      int start = 0;
      while (start < (int)body.length()) {
        int e = body.indexOf('\n', start);
        if (e < 0) e = body.length();
        String l = body.substring(start, e);
        start = e + 1;
        int eq = l.indexOf('=');
        if (eq < 0) continue;
        String k = l.substring(0, eq), v = l.substring(eq + 1);
        v.trim();
        IPAddress a;
        if ((k == "dns1" || k == "dns2") && (a.fromString(v) || (k == "dns2" && !v.length()))) App::prefs.putString(k.c_str(), v);
        else if (k == "autoupdate") App::setAutoUpdateDays(v.toInt());
        else if (k == "lang") App::setLanguage(I18n::parse(v));
        else if (k == "bypass") App::prefs.putString("byp", v);
      }
    } else if (sec == "allow") BL::saveAllow(body);
    else if (sec == "block") BL::saveDeny(body);
    else if (sec == "local") Local::save(body);
    else if (sec == "names") writeFs("/names.txt", body);
    else if (sec == "groups") Groups::save(body);
    else if (sec == "lists") BL::saveLists(body);
  };
  int start = 0;
  while (start < (int)t.length()) {
    int e = t.indexOf('\n', start);
    if (e < 0) e = t.length();
    String l = t.substring(start, e);
    start = e + 1;
    l.replace("\r", "");
    if (l.startsWith("[") && l.endsWith("]")) {
      apply();
      sec = l.substring(1, l.length() - 1);
      body = "";
    } else if (sec.length() && !(sec == "settings" && l.startsWith("#"))) {
      body += l + "\n";
    }
  }
  apply();
  ok();
  App::restart();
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

static void apiLogin() {
  WebServer& web = server();
  if (!Auth::check(web.arg("p"))) {
    delay(300);  // slows down guessing
    web.send(403, "text/plain", String(Auth::lockedFor()));
    return;
  }
  web.sendHeader("Set-Cookie", "sk=" + Auth::newSession() + "; Path=/; Max-Age=2592000; HttpOnly; SameSite=Strict");
  ok();
}

static void apiPassword() {
  WebServer& web = server();
  if (!Auth::check(web.arg("old"))) { web.send(403, "text/plain", String(Auth::lockedFor())); return; }
  if (!Auth::setPassword(web.arg("new"))) { web.send(400, "text/plain", "Use 4 to 64 characters"); return; }
  ok();
}

void beginDashboard() {
  WebServer& web = server();
  beginCommon();
  web.on("/", HTTP_GET, [] {
    if (authed()) sendAsset("text/html", DASH_HTML, DASH_HTML_LEN);
    else sendAsset("text/html", LOGIN_HTML, LOGIN_HTML_LEN);
  });
  web.on("/api/auth", HTTP_GET, [] {
    server().send(200, "application/json", "{\"def\":" + String(Auth::isDefault() ? 1 : 0) + ",\"lock\":" + String(Auth::lockedFor()) + "}");
  });
  web.on("/api/login", HTTP_POST, apiLogin);
  on("/api/logout", HTTP_POST, [] {
    Auth::endSession(sessionToken());
    server().sendHeader("Set-Cookie", "sk=; Path=/; Max-Age=0; HttpOnly; SameSite=Strict");
    ok();
  });
  on("/api/password", HTTP_POST, apiPassword);
  on("/api/stats", HTTP_GET, apiStats);
  on("/api/devices", HTTP_GET, apiDevices);
  on("/api/log", HTTP_GET, apiLog);
  on("/api/groups", HTTP_GET, [] { server().send(200, "text/plain", Groups::text()); });
  on("/api/groups", HTTP_POST, [] { Groups::save(server().arg("t")); DNSP::clearCache(); ok(); });
  on("/api/history", HTTP_GET, apiHistory);
  // m=<minutes>: pause for a while (0 or missing = until resumed)
  on("/api/toggle", HTTP_POST, [] {
    if (St::enabled) App::pause(server().arg("m").toInt());
    else App::resume();
    ok();
  });
  on("/api/update", HTTP_POST, [] { if (!BL::updating()) App::wantUpdate = true; ok(); });
  on("/api/autoupdate", HTTP_POST, [] { App::setAutoUpdateDays(constrain(server().arg("d").toInt(), 0, 90)); ok(); });
  on("/api/lists", HTTP_GET, apiLists);
  on("/api/lists", HTTP_POST, [] { BL::saveLists(server().arg("t")); App::listCnt = BL::listCount(); ok(); });
  on("/api/allow", HTTP_GET, [] { server().send(200, "text/plain", BL::allowText()); });
  on("/api/allow", HTTP_POST, [] { BL::saveAllow(server().arg("t")); DNSP::clearCache(); ok(); });
  on("/api/block", HTTP_GET, [] { server().send(200, "text/plain", BL::denyText()); });
  on("/api/block", HTTP_POST, [] { BL::saveDeny(server().arg("t")); DNSP::clearCache(); ok(); });
  // a=allow|block d=<domain>: one-click rule from the query log
  on("/api/rule", HTTP_POST, [] {
    if (!BL::addUserRule(server().arg("a") == "allow", server().arg("d"))) { server().send(400, "text/plain", "Invalid domain"); return; }
    ok();
  });
  on("/api/local", HTTP_GET, [] { server().send(200, "text/plain", Local::text()); });
  on("/api/local", HTTP_POST, [] { Local::save(server().arg("t")); ok(); });
  on("/api/bypass", HTTP_POST, apiBypass);
  on("/api/backup", HTTP_GET, apiBackup);
  on("/api/restore", HTTP_POST, apiRestore);
  on("/api/dns", HTTP_GET, [] {
    server().send(200, "application/json", "{\"d1\":\"" + App::prefs.getString("dns1", DEFAULT_DNS1) + "\",\"d2\":\"" +
                                               App::prefs.getString("dns2", DEFAULT_DNS2) + "\",\"aud\":" + String(App::autoUpdateDays()) + "}");
  });
  on("/api/dns", HTTP_POST, apiSetDns);
  on("/api/pet", HTTP_POST, apiPet);
  on("/api/name", HTTP_POST, [] {
    IPAddress a;
    if (!a.fromString(server().arg("ip"))) { server().send(400, "text/plain", "Invalid IP"); return; }
    Names::setManual((uint32_t)a, server().arg("n"));
    ok();
  });
  on("/api/reboot", HTTP_POST, [] { ok(); App::restart(); });
  on("/api/reset", HTTP_POST, [] { ok(); App::forgetWifi(); });
  on("/api/clearstats", HTTP_POST, [] {
    St::baseQ = St::baseB = 0;
    St::sessQ = St::sessB = 0;
    St::setDaily(Daily{});
    App::saveStats(true);
    ok();
  });
  web.onNotFound([] { server().send(404, "text/plain", "not found"); });
  web.begin();
}

}  // namespace Web
