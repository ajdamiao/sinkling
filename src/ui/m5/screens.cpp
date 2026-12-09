// Everything shown after boot: setup portal, guide, pages and overlays.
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

// ======================= setup (portal) =======================
void drawPortal(int pg, const String& failSsid) {
  clear();
  if (pg == 0) {
    if (failSsid.length()) topBar((String(T("FAILED: ", "FALHOU: ")) + fit(failSsid, 120, F_MICRO)).c_str(), C_AMB, 2, "1/2");
    else topBar(T("SETUP", "CONFIGURACAO"), C_MUT, 0, "1/2");
    text(10, 34, T("On your phone, join the Wi-Fi", "No celular, entre no Wi-Fi"), C_MUT, F_SMALL);
    text(10, 48, AP_SSID, C_TXT, F_MID);
    text(10, 78, T("and open ", "e abra "), C_MUT, F_SMALL);
    text(10 + tw(T("and open ", "e abra "), F_SMALL), 78, "192.168.4.1", C_ACC, F_SMALL);
    if (failSsid.length()) text(10, 92, T("Wrong password? Set it up again.", "Senha errada? Configure de novo."), C_AMB, F_SMALL);
    g->fillRect(10, 121, 14, 2, C_TXT);
    g->fillRect(27, 121, 14, 2, C_LINE);
    text(230, 118, "[B] QR code", C_MUT, F_MICRO, top_right);
  } else {
    String wifi = String("WIFI:T:nopass;S:") + AP_SSID + ";;";
    g->fillRoundRect(18, 8, 96, 96, 3, C_TXT);
    g->qrcode(wifi.c_str(), 20, 10, 92);
    g->fillRoundRect(126, 8, 96, 96, 3, C_TXT);
    g->qrcode("http://192.168.4.1", 128, 10, 92);
    text(66, 114, T("1 - connect", "1 - conectar"), C_MUT, F_MICRO, top_center);
    text(174, 114, T("2 - set up", "2 - configurar"), C_MUT, F_MICRO, top_center);
  }
}

void drawGuide(const String& ip) {
  clear();
  topBar(T("FINAL STEP", "PASSO FINAL"), C_MUT, 0, "2/2");
  text(10, 34, T("Set this as DNS on your router", "No roteador, use este DNS"), C_MUT, F_SMALL);
  text(10, 50, ip, C_ACC, F_MONO);
  text(10, 80, T("Router > LAN / DHCP > DNS server", "Roteador > LAN / DHCP > DNS"), C_MUT, F_SMALL);
  g->drawCircle(12, 122, 2, C_MUT);
  text(18, 118, T("waiting for the first query", "esperando a 1a consulta"), C_MUT, F_MICRO);
  text(230, 118, T("[B] skip", "[B] pular"), C_MUT, F_MICRO, top_right);
}

void drawUpdating() {
  clear();
  topBar(T("UPDATING LISTS", "ATUALIZANDO LISTAS"), C_ACC, 1, String(BL::curList) + "/" + String(BL::numLists));
  text(10, 34, fit(BL::curName, 220, F_SMALL), C_TXT, F_SMALL);
  int w = BL::numLists ? 220 * BL::curList / BL::numLists : 0;
  g->fillRect(10, 52, 220, 2, C_LINE);
  g->fillRect(10, 52, w, 2, C_ACC);
  text(10, 62, String(BL::curBytes / 1024) + " KB  -  " + fmtPt(BL::totalAdded) + T(" read", " lidos"), C_MUT, F_SMALL);
  text(10, 118, BL::fsFull ? T("flash full, finishing", "flash cheio, finalizando") : T("basic blocking active", "bloqueio basico ativo"), C_MUT, F_MICRO);
}


static int wrap2(const String& s, int w, String out[2]) {
  out[0] = ""; out[1] = "";
  g->setFont(F_SMALL);
  if (g->textWidth(s) <= w) { out[0] = s; return 1; }
  int cut = -1;
  for (int i = 0; i < (int)s.length(); i++) {
    if (s[i] == ' ' && g->textWidth(s.substring(0, i)) <= w) cut = i;
  }
  if (cut <= 0) {  // long word (domain): cut at the limit
    cut = s.length();
    while (cut > 1 && g->textWidth(s.substring(0, cut)) > w) cut--;
    out[0] = s.substring(0, cut);
    out[1] = fit(s.substring(cut), w, F_SMALL);
  } else {
    out[0] = s.substring(0, cut);
    out[1] = fit(s.substring(cut + 1), w, F_SMALL);
  }
  return 2;
}

static void pagePet() {
  Pet::update();
  Pet::Mood m = Pet::mood();
  uint32_t now = millis();
  bool en = St::enabled;
  const char* st = m == Pet::SEMWIFI ? T("NO WI-FI", "SEM WI-FI") : (en ? T("BLOCKING", "BLOQUEANDO") : T("PAUSED", "PAUSADO"));
  topBar(st, m == Pet::SEMWIFI ? C_MUT : (en ? C_ACC : C_AMB), en ? 1 : 2, battery(), true);

  bool idle = m == Pet::FELIZ || m == Pet::TEDIO;
  int bob = idle && (now / 700) % 2 ? 1 : 0;
  bool blink = (now % 4200) < 160;
  drawPet(8, 28 + bob, 4, m, blink, now / 300);  // 3 rows above stay free for hats and crowns

  uint32_t total = Pet::eaten();
  float frac;
  int lv = Pet::level(total, &frac);
  text(48, 96, Pet::levelName(lv), C_MUT, F_MICRO, top_center);

  const int X = 98, W = 132;
  const String& nm = Pet::name();
  if (tw(nm, F_TITLE) <= W) text(X, 21, nm, C_TXT, F_TITLE);
  else text(X, 23, fit(nm, W, F_SMALL), C_TXT, F_SMALL);

  String l[2];
  int n = wrap2(Pet::line(), W - 10, l);
  int bw = std::max(tw(l[0], F_SMALL), tw(l[1], F_SMALL)) + 10;
  int bh = 6 + n * 11;
  uint16_t lc = (m == Pet::COMENDO || m == Pet::RAJADA || m == Pet::RECORDE) ? C_ACC
              : (m == Pet::PAUSADO ? C_AMB : C_MUT);
  g->drawRoundRect(X, 40, bw, bh, 4, lgfx::color565(0x2C, 0x30, 0x38));
  for (int i = 0; i < n; i++) text(X + 5, 43 + i * 11, l[i], lc, F_SMALL);

  int cy = 40 + bh + 6;
  String cnt = fmtPt(total);
  text(X, cy, cnt, en ? C_TXT : C_DIM, F_MID);
  text(X + tw(cnt, F_MID) + 5, cy + 8, T("eaten", "comidos"), C_MUT, F_MICRO);

  text(10, 118, WiFi.isConnected() ? WiFi.localIP().toString() : String(T("no Wi-Fi", "sem Wi-Fi")), C_MUT, F_MICRO);
  g->fillRect(190, 121, 40, 3, C_LINE);
  g->fillRect(190, 121, std::max(1, (int)(40 * frac)), 3, C_ACC);
  text(184, 118, String(T("Lv ", "Nv ")) + String(lv), C_MUT, F_MICRO, top_right);
}

// ---------- birth (first launch) ----------

// ======================= pages =======================
static void pageDash() {
  bool en = St::enabled;
  topBar(en ? T("BLOCKING", "BLOQUEANDO") : T("PAUSED", "PAUSADO"), en ? C_ACC : C_AMB, en ? 1 : 2, battery(), true);
  uint32_t q = St::baseQ + St::sessQ, b = St::baseB + St::sessB;
  text(9, 26, fmtPt(b), en ? C_TXT : C_DIM, F_BIG);
  text(10, 60, en ? String(T("blocked - ", "bloqueados - ")) + pct(b, q) + T(" of ", " de ") + fmtPt(q) : String(T("everything allowed right now", "tudo liberado no momento")), C_MUT, F_SMALL);
  g->fillRect(10, 76, 220, 2, C_LINE);
  if (en && q) g->fillRect(10, 76, std::max(1, (int)(220.0f * b / q)), 2, C_ACC);
  if (en) {
    char last[60];
    St::lastBlocked(last, sizeof(last));
    String l = String("> ") + (last[0] ? last : T("none yet", "nenhum ainda"));
    int w = tw(l, F_SMALL), off = 0;
    if (w > 220) {  // scrolls back and forth
      int span = w - 220 + 40, p = (millis() / 35) % (span * 2);
      off = constrain((p < span ? p : span * 2 - p) - 20, 0, w - 220);
    }
    g->setClipRect(10, 84, 220, 14);
    text(10 - off, 86, l, C_TXT, F_SMALL);
    g->clearClipRect();
  } else {
    text(10, 86, T("Press [A] to resume blocking", "Aperte [A] para retomar o bloqueio"), C_AMB, F_SMALL);
  }
  text(10, 118, WiFi.isConnected() ? WiFi.localIP().toString() : String(T("no Wi-Fi", "sem Wi-Fi")), WiFi.isConnected() ? C_MUT : C_AMB, F_MICRO);
  text(230, 118, BL::ready() ? fmtK(BL::count()) + " dom" : String(T("basic list", "lista basica")), C_MUT, F_MICRO, top_right);
}

static void pageRecent(int p) {
  topBar(T("RECENTLY BLOCKED", "BLOQUEADOS RECENTES"), C_MUT, 0, counter(p));
  static LogEntry e[5];
  int n = St::snapshot(e, 5, true);
  if (!n) text(10, 30, T("Nothing blocked yet", "Nenhum bloqueio ainda"), C_MUT, F_SMALL);
  for (int i = 0; i < n; i++) {
    int y = 24 + i * 21;
    String age = fmtAge((millis() - e[i].t) / 1000);
    int aw = tw(age, F_SMALL);
    text(10, y, fit(e[i].d, 220 - aw - 8, F_SMALL), C_TXT, F_SMALL);
    text(230, y, age, C_MUT, F_SMALL, top_right);
    g->drawFastHLine(10, y + 15, 220, C_LINE2);
  }
}

static void pageNet(int p) {
  topBar(T("NETWORK", "REDE"), C_MUT, 0, counter(p));
  text(10, 26, T("Use this DNS on your router", "Use este DNS no roteador"), C_MUT, F_SMALL);
  text(10, 40, WiFi.localIP().toString(), C_ACC, F_MONO);
  text(10, 66, T("Dashboard: " HOSTNAME ".local", "Painel: " HOSTNAME ".local"), C_TXT, F_SMALL);
  text(10, 80, fit("Wi-Fi: " + WiFi.SSID() + "  " + String(WiFi.RSSI()) + " dBm", 220, F_SMALL), C_MUT, F_SMALL);
  text(10, 94, "Upstream " + DNSP::upstreamStr() + "  -  RAM " + String(ESP.getFreeHeap() / 1024) + "k", C_MUT, F_SMALL);
  text(10, 108, String(T("List ", "Lista ")) + fmtPt(BL::count()) + T("  -  up ", "  -  ligado ") + fmtAge(millis() / 1000), C_MUT, F_SMALL);
}

static void chip(int x, int y, const char* k) {
  int w = tw(k, F_MICRO) + 8;
  g->drawRoundRect(x, y, w, 13, 3, C_DIM);
  text(x + w / 2, y + 3, k, C_TXT, F_MICRO, top_center);
}
static void pageHelp(int p) {
  topBar(T("BUTTONS", "BOTOES"), C_MUT, 0, counter(p));
  const char* keys[] = {"A", "A 5s", "B", "B 5s", "PWR", "PWR 2s"};
  static const char* const whatPt[] = {"pausar / retomar", "reiniciar", "trocar de tela", "esquecer o Wi-Fi", "apagar / acender tela", "desligar"};
  static const char* const whatEn[] = {"pause / resume", "restart", "next screen", "forget Wi-Fi", "screen off / on", "power off"};
  const char* const* what = T(whatEn, whatPt);
  for (int i = 0; i < 6; i++) {
    int y = 22 + i * 18;
    chip(10, y, keys[i]);
    text(62, y + 2, what[i], C_TXT, F_SMALL);
  }
}

static void pageCredits(int p) {
  g->fillRoundRect(9, 15, 106, 106, 3, C_TXT);
  g->qrcode(GITHUB, 11, 17, 102);
  text(230, 8, counter(p), C_MUT, F_MICRO, top_right);
  int x = 125;
  text(x, 20, T("CREDITS", "CREDITOS"), C_MUT, F_MICRO);
  text(x, 34, "Sinkling", C_TXT, F_TITLE);
  text(x, 60, T("created by", "criado por"), C_MUT, F_SMALL);
  text(x, 73, HANDLE, C_ACC, F_MONOS);
  text(x, 94, fit("github.com/ajdamiao", 230 - x, F_SMALL), C_MUT, F_SMALL);
  text(x, 108, fit(T("scan the code", "escaneie o codigo"), 230 - x, F_SMALL), C_MUT, F_SMALL);
}

void drawPage(int page) {
  clear();
  switch (page % PAGES) {
    case 0: pagePet(); break;
    case 1: pageDash(); break;
    case 2: pageRecent(2); break;
    case 3: pageNet(3); break;
    case 4: pageHelp(4); break;
    default: pageCredits(5); break;
  }
}

// ======================= overlays =======================
void overlayToast(const String& msg, bool good) {
  uint16_t c = good ? C_ACC : C_AMB;
  g->fillRoundRect(20, 44, 200, 46, 8, C_SURF);
  g->drawRoundRect(20, 44, 200, 46, 8, c);
  text(120, 59, msg, c, F_TITLE, top_center);
}
void overlayHold(const char* l1, const char* l2, float frac) {
  g->fillRoundRect(20, 36, 200, 62, 8, C_SURF);
  g->drawRoundRect(20, 36, 200, 62, 8, C_AMB);
  text(120, 48, l1, C_TXT, F_SMALL, top_center);
  text(120, 62, l2, C_TXT, F_SMALL, top_center);
  g->fillRect(36, 82, 168, 3, C_LINE);
  g->fillRect(36, 82, (int)(168 * std::min(1.0f, frac)), 3, C_AMB);
}
void overlayReset(float frac) { overlayHold(T("Hold to forget", "Segure para esquecer"), T("the Wi-Fi", "o Wi-Fi"), frac); }
void overlayMessage(const char* title, const char* sub) {
  clear();
  text(120, 52, title, C_AMB, F_TITLE, top_center);
  text(120, 74, sub, C_MUT, F_SMALL, top_center);
  present();
}
void overlayForgot() {
  clear();
  text(120, 52, T("Wi-Fi forgotten", "Wi-Fi esquecido"), C_AMB, F_TITLE, top_center);
  text(120, 74, T("restarting in setup mode", "reiniciando em modo configuracao"), C_MUT, F_SMALL, top_center);
  present();
}

}  // namespace UI
