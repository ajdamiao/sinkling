// Sinkling - "Pi-hole de bolso" para M5StickC Plus 1.1
//  [A] (botao M5 na frente)  -> ativa / pausa o bloqueio
//  [B] (botao lateral)       -> troca de tela  | segurar 5s -> esquece o Wi-Fi
//  [PWR] (lateral esquerdo)  -> liga/desliga a tela
#include <M5Unified.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <Preferences.h>
#include <ESPmDNS.h>
#include <lwip/dns.h>
#include <time.h>
#include "config.h"
#include "state.h"
#include "blocklist.h"
#include "dnsproxy.h"
#include "webpages.h"
#include "ui.h"
#include "names.h"
#include "pet.h"
#include "i18n.h"

uint8_t I18n::lang = I18n::EN;

enum Mode { M_BOOT, M_PORTAL, M_RUN };

static Mode        mode = M_BOOT;
static Preferences prefs;
static WebServer   web(80);
static DNSServer   captive;

static int      page       = 0;
static bool     screenOn   = true;
static bool     guideDone  = false;
static bool     wantUpdate = false;
static String   failSsid;
static String   scanJson   = "[]";
static String   toastMsg;
static bool     toastGood  = true;
static int      listCnt    = 0;
static uint32_t toastUntil = 0;
static uint32_t lastDraw = 0, lastSave = 0, portalStart = 0, lastAutoChk = 0, lastUpdTry = 0;
static uint32_t savedQ = 0, savedB = 0;

static const uint8_t BRIGHT = 90;

// ======================= utilitarios =======================
static String jsonEsc(const String& s) {
  String o;
  o.reserve(s.length() + 8);
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '"' || c == '\\') { o += '\\'; o += c; }
    else if (c == '\n') o += "\\n";
    else if (c == '\r') {}
    else if ((uint8_t)c < 0x20) o += ' ';
    else o += c;
  }
  return o;
}

static String fmtNum(uint32_t n) {
  char b[16];
  if (n < 10000) snprintf(b, sizeof(b), "%u", n);
  else if (n < 1000000) snprintf(b, sizeof(b), T("%u,%03u", "%u.%03u"), n / 1000, n % 1000);
  else snprintf(b, sizeof(b), "%.2fM", n / 1e6);
  return b;
}

static uint32_t totalQ() { return St::baseQ + St::sessQ; }
static uint32_t totalB() { return St::baseB + St::sessB; }

static void saveStats(bool force = false) {
  uint32_t q = totalQ(), b = totalB();
  if (!force && q == savedQ && b == savedB) return;
  prefs.putUInt("tq", q);
  prefs.putUInt("tb", b);
  savedQ = q; savedB = b;
}

static void draw();
static void setLang() {
  I18n::lang = I18n::parse(web.arg("l"));
  prefs.putUChar("lang", I18n::lang);
  draw();
  web.send(200, "text/plain", I18n::code());
}

static void toast(const String& m, bool good) {
  toastMsg = m; toastGood = good; toastUntil = millis() + 1500;
}

static void toggleBlock() {
  St::enabled = !St::enabled;
  prefs.putBool("en", St::enabled);
  toast(St::enabled ? T("Blocking on", "Bloqueio ativo") : T("Blocking paused", "Bloqueio pausado"), St::enabled);
}

static void forgetWifi() {
  prefs.remove("ssid");
  prefs.remove("pass");
  prefs.remove("ip");
  prefs.remove("gw");
  prefs.remove("mk");
  prefs.putBool("guide", false);
  saveStats(true);
  delay(300);
  ESP.restart();
}

// ======================= desenho =======================
static void draw() {
  lastDraw = millis();
  if (!screenOn) return;
  if (mode == M_PORTAL) UI::drawPortal((page + millis() / 10000) % 2, failSsid);
  else if (BL::updating()) UI::drawUpdating();
  else if (!guideDone) UI::drawGuide(WiFi.localIP().toString());
  else UI::drawPage(page);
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

// ======================= botoes =======================
static void powerOff() {
  saveStats(true);
  screenOn = true;
  M5.Display.setBrightness(BRIGHT);
  UI::overlayMessage(T("Powering off", "Desligando"), T("press PWR to turn on", "aperte o PWR para ligar"));
  delay(1200);
  for (int b = BRIGHT; b >= 0; b -= 8) { M5.Display.setBrightness(b); delay(15); }
  M5.Power.powerOff();
}

static void handleButtons() {
  if (M5.BtnPWR.wasHold()) { powerOff(); return; }  // PWR segurado: desliga
  if (M5.BtnPWR.wasClicked()) {  // PWR um toque: apaga/acende a tela
    screenOn = !screenOn;
    M5.Display.setBrightness(screenOn ? BRIGHT : 0);
    if (screenOn) draw();
    return;
  }
  if (!screenOn && (M5.BtnA.wasPressed() || M5.BtnB.wasPressed())) {
    screenOn = true;  // qualquer botao acende a tela
    M5.Display.setBrightness(BRIGHT);
    M5.BtnA.wasClicked();
    M5.BtnB.wasClicked();
    return;
  }
  if (M5.BtnB.pressedFor(5000)) {
    UI::overlayForgot();
    forgetWifi();
  }
  if (M5.BtnA.pressedFor(5000)) {  // [A] segurado 5 s: reinicia
    saveStats(true);
    UI::overlayMessage(T("Restarting", "Reiniciando"), T("back in a few seconds", "volta em alguns segundos"));
    delay(800);
    ESP.restart();
  }
  if (M5.BtnA.wasClicked() && mode == M_RUN) { toggleBlock(); draw(); }
  if (M5.BtnB.wasClicked()) {
    if (mode == M_RUN && !guideDone && !BL::updating()) {
      guideDone = true;
      prefs.putBool("guide", true);
    } else {
      page++;
    }
    draw();
  }
}

// ======================= portal de configuracao =======================
static void doScan() {
  int n = WiFi.scanNetworks(false, false);
  String j = "[";
  int cnt = 0;
  for (int i = 0; i < n && cnt < 25; i++) {
    String s = WiFi.SSID(i);
    if (!s.length()) continue;
    bool dup = false;
    for (int k = 0; k < i; k++) if (WiFi.SSID(k) == s) { dup = true; break; }
    if (dup) continue;
    if (cnt++) j += ",";
    j += "[\"" + jsonEsc(s) + "\"," + String(WiFi.RSSI(i)) + "," + String(WiFi.encryptionType(i) != WIFI_AUTH_OPEN ? 1 : 0) + "]";
  }
  j += "]";
  WiFi.scanDelete();
  scanJson = j;
}

static void sendCss() { web.send_P(200, "text/css", CSS); }

static void startPortal() {
  mode = M_PORTAL;
  WiFi.disconnect(true);
  WiFi.mode(WIFI_AP_STA);
  delay(100);
  doScan();
  WiFi.softAP(AP_SSID);
  delay(200);
  captive.setErrorReplyCode(DNSReplyCode::NoError);
  captive.start(53, "*", WiFi.softAPIP());

  web.on("/", HTTP_GET, [] { web.send_P(200, "text/html", PORTAL_HTML); });
  web.on("/style.css", HTTP_GET, sendCss);
  web.on("/api/lang", HTTP_GET, [] { web.send(200, "text/plain", I18n::code()); });
  web.on("/i18n.js", HTTP_GET, [] { web.send_P(200, "application/javascript", I18N_JS); });
  web.on("/api/lang", HTTP_POST, setLang);
  web.on("/scan", HTTP_GET, [] {
    if (web.hasArg("f")) doScan();
    web.send(200, "application/json", scanJson);
  });
  web.on("/save", HTTP_POST, [] {
    String s = web.arg("s");
    s.trim();
    if (!s.length()) { web.send(400, "text/plain", "SSID vazio"); return; }
    prefs.putString("ssid", s);
    prefs.putString("pass", web.arg("p"));
    prefs.putString("ip", web.arg("ip"));
    prefs.putString("gw", web.arg("gw"));
    prefs.putString("mk", web.arg("mk"));
    prefs.putBool("guide", false);
    String h = FPSTR(SAVED_HTML);
    h.replace("%SSID%", s);
    web.send(200, "text/html", h);
    delay(1500);
    ESP.restart();
  });
  web.onNotFound([] {  // captive portal: qualquer URL leva para a pagina de configuracao
    web.sendHeader("Location", "http://192.168.4.1/", true);
    web.send(302, "text/plain", "");
  });
  web.begin();
  portalStart = millis();
  Serial.println("[PORTAL] AP " AP_SSID " em 192.168.4.1");
}

// ======================= modo normal =======================
static bool connectWifi(const String& ssid, const String& pass) {
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(HOSTNAME);
  WiFi.setSleep(false);  // baixa latencia para DNS
  WiFi.setAutoReconnect(true);
  String ip = prefs.getString("ip", ""), gw = prefs.getString("gw", ""), mk = prefs.getString("mk", "");
  IPAddress a, g, m;
  if (ip.length() && a.fromString(ip) && g.fromString(gw)) {
    if (!m.fromString(mk)) m = IPAddress(255, 255, 255, 0);
    WiFi.config(a, g, m, g);
  }
  WiFi.begin(ssid.c_str(), pass.c_str());
  uint32_t t0 = millis();
  UI::bootStatus(T("connecting to Wi-Fi", "conectando ao Wi-Fi"), 0.45f);
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 25000) {
    float k = std::min(1.0f, (millis() - t0) / 15000.0f);
    UI::bootStatus((String(T("connecting to ", "conectando a ")) + ssid).c_str(), 0.45f + 0.35f * k);
    M5.update();
    delay(150);
  }
  return WiFi.status() == WL_CONNECTED;
}

static void setOwnDns(const String& d) {
  IPAddress u;
  if (!u.fromString(d)) return;
  ip_addr_t a;
  IP_ADDR4(&a, u[0], u[1], u[2], u[3]);
  dns_setserver(0, &a);  // o proprio M5 resolve direto no upstream
}

static void apiStats() {
  static LogEntry e[LOG_N];
  int n = St::snapshot(e, LOG_N, false);
  char last[60];
  St::lastBlocked(last, sizeof(last));
  String j;
  j.reserve(5200);
  j += "{\"en\":"; j += St::enabled ? 1 : 0;
  j += ",\"ip\":\"" + WiFi.localIP().toString() + "\"";
  j += ",\"q\":" + String(totalQ()) + ",\"b\":" + String(totalB());
  j += ",\"sq\":" + String(St::sessQ) + ",\"sb\":" + String(St::sessB);
  j += ",\"dom\":" + String(BL::count()) + ",\"lu\":" + String(BL::lastUpdate());
  j += ",\"last\":\"" + jsonEsc(last) + "\"";
  j += ",\"upd\":"; j += BL::updating() ? 1 : 0;
  j += ",\"ul\":" + String(BL::curList) + ",\"nl\":" + String(BL::numLists);
  j += ",\"un\":\"" + jsonEsc(BL::curName) + "\",\"ub\":" + String(BL::curBytes) + ",\"ua\":" + String(BL::totalAdded);
  j += ",\"full\":"; j += BL::fsFull ? 1 : 0;
  j += ",\"us\":\"" + DNSP::upstreamStr() + "\"";
  j += ",\"up\":" + String(millis() / 1000) + ",\"rssi\":" + String(WiFi.RSSI());
  j += ",\"heap\":" + String(ESP.getFreeHeap()) + ",\"bat\":" + String(M5.Power.getBatteryLevel());
  j += ",\"fu\":" + String(BL::fsUsed()) + ",\"ft\":" + String(BL::fsTotal());
  j += ",\"lc\":" + String(listCnt) + ",\"chg\":" + String(M5.Power.isCharging() ? 1 : 0);
  static uint32_t hq[HOURS], hb[HOURS];
  St::hourly(hq, hb);
  {
    float pf;
    int lv = Pet::level(Pet::eaten(), &pf);
    j += ",\"pn\":\"" + jsonEsc(Pet::name()) + "\",\"plv\":" + String(lv) + ",\"pln\":\"" + Pet::levelName(lv) +
         "\",\"pf\":" + String(pf, 3) + ",\"pmod\":" + String(Pet::model()) + ",\"lang\":\"" + I18n::code() + "\"" + ",\"pm\":\"" + Pet::moodId(Pet::mood()) + "\",\"pc\":" + String(Pet::combos()) + ",\"pe\":" + String(Pet::eaten());
  }
  j += ",\"h\":[";
  for (int i = 0; i < HOURS; i++) { if (i) j += ","; j += "[" + String(hq[i]) + "," + String(hb[i]) + "]"; }
  j += "]";
  static TopEntry te[8];
  int tn = St::topBlocked(te, 8);
  j += ",\"top\":[";
  for (int i = 0; i < tn; i++) { if (i) j += ","; j += "[\"" + jsonEsc(te[i].d) + "\"," + String(te[i].n) + "]"; }
  j += "]";
  j += ",\"log\":[";
  for (int i = 0; i < n; i++) {
    if (i) j += ",";
    j += "[\"" + jsonEsc(e[i].d) + "\"," + String(e[i].blk) + ",\"" + IPAddress(e[i].ip).toString() + "\"," +
         String(e[i].type) + "," + String((millis() - e[i].t) / 1000) + ",\"" + jsonEsc(Names::get(e[i].ip)) + "\"]";
  }
  j += "]}";
  web.send(200, "application/json", j);
}

static void startRun() {
  mode = M_RUN;
  St::ownIp = (uint32_t)WiFi.localIP();
  String d1 = prefs.getString("dns1", DEFAULT_DNS1), d2 = prefs.getString("dns2", DEFAULT_DNS2);
  setOwnDns(d1);
  DNSP::start(d1, d2);
  configTzTime(TZ_INFO, "pool.ntp.org", "time.google.com");
  if (MDNS.begin(HOSTNAME)) MDNS.addService("http", "tcp", 80);

  web.on("/", HTTP_GET, [] { web.send_P(200, "text/html", DASH_HTML); });
  web.on("/style.css", HTTP_GET, sendCss);
  web.on("/api/lang", HTTP_GET, [] { web.send(200, "text/plain", I18n::code()); });
  web.on("/i18n.js", HTTP_GET, [] { web.send_P(200, "application/javascript", I18N_JS); });
  web.on("/api/lang", HTTP_POST, setLang);
  web.on("/api/stats", HTTP_GET, apiStats);
  web.on("/api/toggle", HTTP_POST, [] { toggleBlock(); web.send(200, "text/plain", "ok"); });
  web.on("/api/update", HTTP_POST, [] {
    if (!BL::updating()) wantUpdate = true;
    web.send(200, "text/plain", "ok");
  });
  web.on("/api/lists", HTTP_GET, [] {
    String j = "{\"text\":\"" + jsonEsc(BL::listsText()) + "\",\"st\":[";
    bool first = true;
    for (auto& s : BL::statuses()) {
      if (!first) j += ",";
      first = false;
      j += "[\"" + jsonEsc(s.url) + "\"," + String(s.code) + "," + String(s.domains) + "]";
    }
    j += "]}";
    web.send(200, "application/json", j);
  });
  web.on("/api/lists", HTTP_POST, [] { BL::saveLists(web.arg("t")); listCnt = BL::listCount(); web.send(200, "text/plain", "ok"); });
  web.on("/api/allow", HTTP_GET, [] { web.send(200, "text/plain", BL::allowText()); });
  web.on("/api/allow", HTTP_POST, [] { BL::saveAllow(web.arg("t")); web.send(200, "text/plain", "ok"); });
  web.on("/api/dns", HTTP_GET, [] {
    web.send(200, "application/json", "{\"d1\":\"" + prefs.getString("dns1", DEFAULT_DNS1) + "\",\"d2\":\"" + prefs.getString("dns2", DEFAULT_DNS2) + "\"}");
  });
  web.on("/api/dns", HTTP_POST, [] {
    String a = web.arg("d1"), b = web.arg("d2");
    a.trim(); b.trim();
    IPAddress t;
    if (!t.fromString(a)) { web.send(400, "text/plain", "DNS invalido"); return; }
    prefs.putString("dns1", a);
    prefs.putString("dns2", b);
    DNSP::setUpstream(a, b);
    setOwnDns(a);
    web.send(200, "text/plain", "ok");
  });
  web.on("/api/pet", HTTP_POST, [] {
    if (web.hasArg("reset")) {  // chocar de novo: o ovo volta no proximo boot
      if (web.arg("reset") == "all") Pet::wipe();  // apagar tudo: nome, estilo e nivel do zero
      else Pet::reset();
      web.send(200, "text/plain", "ok");
      saveStats(true);
      delay(300);
      ESP.restart();
      return;
    }
    if (web.hasArg("m")) {  // estilo do mascote
      Pet::setModel((uint8_t)web.arg("m").toInt());
      page = 0;
      draw();
      web.send(200, "text/plain", "ok");
      return;
    }
    bool ok = web.hasArg("rnd") ? Pet::setName(Pet::randomName()) : Pet::setName(web.arg("n"));
    if (!ok) { web.send(400, "text/plain", "Nome invalido"); return; }
    page = 0;
    toast(String(T("I am now ", "Agora sou ")) + Pet::name() + "!", true);
    web.send(200, "text/plain", Pet::name());
  });
  web.on("/api/name", HTTP_POST, [] {
    IPAddress a;
    if (!a.fromString(web.arg("ip"))) { web.send(400, "text/plain", "IP invalido"); return; }
    Names::setManual((uint32_t)a, web.arg("n"));
    web.send(200, "text/plain", "ok");
  });
  web.on("/api/reboot", HTTP_POST, [] { web.send(200, "text/plain", "ok"); saveStats(true); delay(300); ESP.restart(); });
  web.on("/api/reset", HTTP_POST, [] { web.send(200, "text/plain", "ok"); forgetWifi(); });
  web.on("/api/clearstats", HTTP_POST, [] {
    St::baseQ = St::baseB = 0;
    St::sessQ = St::sessB = 0;
    saveStats(true);
    web.send(200, "text/plain", "ok");
  });
  web.onNotFound([] { web.send(404, "text/plain", "nao encontrado"); });
  web.begin();

  listCnt = BL::listCount();
  Names::begin();
  if (BL::count() == 0) wantUpdate = true;
  Serial.printf("[RUN] IP %s  lista=%u dominios\n", WiFi.localIP().toString().c_str(), BL::count());
}

static void onUpdateProgress() {
  M5.update();
  handleButtons();
  web.handleClient();
  if (millis() - lastDraw > 1000) draw();  // sem sprite: desenha direto, com menos frequencia
}

// ======================= setup / loop =======================
void setup() {
  auto cfg = M5.config();
  cfg.serial_baudrate = 115200;
  M5.begin(cfg);
  if (M5.Power.getType() == m5::Power_Class::pmic_axp192) {
    uint8_t r = M5.Power.Axp192.readRegister8(0x36);
    M5.Power.Axp192.writeRegister8(0x36, (r & 0xCC) | 0x10 | 0x03);  // long press 1,5 s; desliga forcado 10 s
  }
  {  // idioma antes da animacao de inicio (ingles e o padrao)
    Preferences p;
    p.begin("adblock", true);
    I18n::lang = p.getUChar("lang", I18n::EN);
    p.end();
  }
  UI::begin();
  UI::setBrightness(BRIGHT);
  Pet::begin();  // antes da animacao: ela mostra o mascote (ou o ovo, se ainda nao nasceu)
  UI::bootIntro();

  prefs.begin("adblock", false);
  St::enabled = prefs.getBool("en", true);
  St::baseQ = savedQ = prefs.getUInt("tq", 0);
  St::baseB = savedB = prefs.getUInt("tb", 0);
  guideDone = prefs.getBool("guide", false);

  if (!BL::begin()) Serial.println("[ERRO] LittleFS");
  BL::setProgressCb(onUpdateProgress);
  UI::bootStatus((String(T("loading ", "carregando ")) + fmtNum(BL::count()) + T(" domains", " dominios")).c_str(), 0.3f);

  String ssid = prefs.getString("ssid", "");
  if (!ssid.length()) {
    UI::bootStatus(T("opening setup", "abrindo configuracao"), 0.8f);
    startPortal();
    UI::bootStatus(T("network " AP_SSID " ready", "rede " AP_SSID " pronta"), 1.0f, true);
  } else if (connectWifi(ssid, prefs.getString("pass", ""))) {
    startRun();
    UI::bootStatus((String(T("DNS ready - ", "DNS pronto - ")) + WiFi.localIP().toString()).c_str(), 1.0f, true);
  } else {
    failSsid = ssid;
    UI::bootStatus(T("could not connect, opening setup", "nao conectou, abrindo configuracao"), 0.9f);
    startPortal();
    UI::bootStatus(T("network " AP_SSID " ready", "rede " AP_SSID " pronta"), 1.0f, true);
  }
  delay(700);
  UI::bootFinish();
  if (Pet::needsBirth()) UI::birth(Pet::hatch());  // primeiro launch: o Nulo nasce
  draw();
  UI::fadeIn();
}

void loop() {
  M5.update();
  handleButtons();
  uint32_t now = millis();

  if (mode == M_PORTAL) {
    captive.processNextRequest();
    web.handleClient();
    // tinha rede salva mas falhou (ex.: roteador desligado): tenta de novo depois
    if (failSsid.length() && now - portalStart > PORTAL_RETRY_MS && WiFi.softAPgetStationNum() == 0) ESP.restart();
  } else {
    web.handleClient();
    Names::loop();
    if (!guideDone && St::clientSeen) {
      guideDone = true;
      prefs.putBool("guide", true);
      toast(T("It works!", "Funcionando!"), true);
    }
    if (now - lastAutoChk > 60000) {
      lastAutoChk = now;
      BL::fixTime();
      time_t t = time(nullptr);
      uint32_t lu = BL::lastUpdate();
      if (AUTO_UPDATE_DAYS > 0 && lu > 1700000000 && t > 1700000000 && (uint32_t)t - lu > AUTO_UPDATE_DAYS * 86400UL) wantUpdate = true;
      if (BL::count() == 0 && now - lastUpdTry > 30UL * 60UL * 1000UL) wantUpdate = true;  // re-tenta se falhou
    }
    if (wantUpdate && WiFi.isConnected() && !BL::updating()) {
      wantUpdate = false;
      lastUpdTry = now;
      UI::releaseSprite();  // libera RAM para o download
      BL::update();
      UI::restoreSprite();
      draw();
    }
    if (now - lastSave > 5UL * 60UL * 1000UL) { lastSave = now; saveStats(); }
  }

  if (now - lastDraw > 200) draw();
  delay(5);
}
