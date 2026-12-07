// Telas do M5StickC Plus no visual do redesign (canvas "Sinkling - Redesign").
#include "ui.h"
#include <M5Unified.h>
#include <WiFi.h>
#include <time.h>
#include "config.h"
#include "state.h"
#include "blocklist.h"
#include "dnsproxy.h"
#include "pet.h"
#include "i18n.h"

namespace UI {

// ---------- paleta (do canvas) ----------
static const uint16_t C_BG    = 0x0000;                          // #050607 -> preto
static const uint16_t C_TXT   = lgfx::color565(0xEC, 0xED, 0xEF);
static const uint16_t C_MUT   = lgfx::color565(0x8B, 0x90, 0x99);
static const uint16_t C_DIM   = lgfx::color565(0x5A, 0x5F, 0x68);
static const uint16_t C_LINE  = lgfx::color565(0x1C, 0x1F, 0x24);
static const uint16_t C_LINE2 = lgfx::color565(0x15, 0x17, 0x1B);
static const uint16_t C_SURF  = lgfx::color565(0x13, 0x15, 0x19);
static const uint16_t C_ACC   = lgfx::color565(0x3D, 0xDC, 0x84);
static const uint16_t C_AMB   = lgfx::color565(0xF5, 0xA5, 0x24);

// ---------- fontes ----------
#define F_MICRO (&fonts::Font0)               // rotulos 8px
#define F_SMALL (&fonts::DejaVu9)             // texto 9px
#define F_BODY  (&fonts::DejaVu12)
#define F_TITLE (&fonts::FreeSansBold9pt7b)
#define F_MID   (&fonts::FreeSansBold12pt7b)
#define F_BIG   (&fonts::FreeSansBold18pt7b)
#define F_MONO  (&fonts::FreeMonoBold12pt7b)
#define F_MONOS (&fonts::FreeMonoBold9pt7b)

static M5Canvas           cv(&M5.Display);
static lgfx::LovyanGFX*   g = &M5.Display;
static bool               hasSprite = false;
static uint8_t            bright = 90;

static const char* GITHUB = "https://github.com/ajdamiao";
static const char* HANDLE = "@ajdamiao";

// ---------- utilitarios ----------
static String fmtPt(uint32_t n) {  // 48213 -> "48.213"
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
static String fmtK(uint32_t n) {
  char b[16];
  if (n < 1000) snprintf(b, sizeof(b), "%u", n);
  else snprintf(b, sizeof(b), "%uk", (n + 500) / 1000);
  return b;
}
static String fmtAge(uint32_t s) {
  char b[16];
  if (s < 60) snprintf(b, sizeof(b), "%us", s);
  else if (s < 3600) snprintf(b, sizeof(b), "%umin", s / 60);
  else if (s < 86400) snprintf(b, sizeof(b), "%uh", s / 3600);
  else snprintf(b, sizeof(b), "%ud", s / 86400);
  return b;
}
static String pct(uint32_t part, uint32_t total) {
  char b[16];
  float p = total ? 100.0f * part / total : 0;
  snprintf(b, sizeof(b), "%.1f%%", p);
  if (I18n::lang == I18n::PT) for (char* c = b; *c; c++) if (*c == '.') *c = ',';
  return b;
}
static uint16_t mix(uint16_t a, uint16_t b, float t) {  // a->b
  if (t <= 0) return a;
  if (t >= 1) return b;
  int ar = (a >> 11) & 31, ag = (a >> 5) & 63, ab = a & 31;
  int br = (b >> 11) & 31, bg = (b >> 5) & 63, bb = b & 31;
  return ((int)(ar + (br - ar) * t) << 11) | ((int)(ag + (bg - ag) * t) << 5) | (int)(ab + (bb - ab) * t);
}

static void text(int x, int y, const String& s, uint16_t col, const lgfx::IFont* f, textdatum_t d = top_left) {
  g->setFont(f);
  g->setTextColor(col);
  g->setTextDatum(d);
  g->drawString(s, x, y);
}
static String fit(String s, int w, const lgfx::IFont* f) {
  g->setFont(f);
  if (g->textWidth(s) <= w) return s;
  while (s.length() > 1 && g->textWidth(s + "..") > w) s.remove(s.length() - 1);
  return s + "..";
}
static int tw(const String& s, const lgfx::IFont* f) { g->setFont(f); return g->textWidth(s); }

// barra superior: rotulo em caixa alta (com ponto opcional) + lado direito
static void topBar(const char* label, uint16_t col, int dot, const String& right, bool handle = false) {
  int x = 10;
  if (dot == 1) { g->fillCircle(12, 11, 2, col); x = 18; }        // ponto redondo (ativo)
  if (dot == 2) { g->fillRect(10, 9, 5, 5, col); x = 18; }        // quadrado (pausado)
  if (dot == 3) { g->drawCircle(12, 11, 2, col); x = 18; }        // aro (esperando)
  text(x, 8, label, col, F_MICRO);
  text(230, 8, right, C_MUT, F_MICRO, top_right);
  if (handle) text(230 - tw(right, F_MICRO) - 6, 8, HANDLE, C_TXT, F_MICRO, top_right);
}

static String battery() { return String((int)M5.Power.getBatteryLevel()) + "%"; }
static String counter(int p) { return String(p + 1) + "/" + String(PAGES); }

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

// desenhados mais abaixo (secao do mascote)
static void drawPet(int ox, int oy, int px, Pet::Mood m, bool blink, uint32_t frame, float reveal = 1.0f);
static void drawEgg(int ox, int oy, int px, int cracks, int split);

// ======================= animacao de inicializacao =======================
// escudo do logo (viewBox 24x24), amostrado como polilinha
struct Pt { float x, y; };
static Pt   shield[40];
static int  shieldN = 0;
static float shieldLen = 0;
static const float LS = 1.6f, LX = 120 - 12 * LS, LY = 22;   // escala/posicao do logo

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
  if (glowF > 0 && glowF < 1) {  // pulso: circulo que cresce e apaga
    float r = 8 + glowF * 22;
    g->fillCircle(120, LY + 12 * LS, r, mix(C_BG, C_ACC, 0.45f * (1 - glowF)));
  }
  polyPartial(shield, shieldN, shieldLen, shieldF, C_ACC);
  if (checkF > 0) polyPartial(checkPts, 3, checkLen, checkF, C_ACC);
}
// "by @ajdamiao" centralizado no rodape, com fade (f 0..1)
static void byline(float f) {
  if (f <= 0) return;
  const char* by = "by ";
  int w1 = tw(by, F_MICRO), w2 = tw(HANDLE, F_MICRO), x = 120 - (w1 + w2) / 2;
  text(x, 122, by, mix(C_BG, C_MUT, f), F_MICRO);
  text(x + w1, 122, HANDLE, mix(C_BG, C_ACC, f), F_MICRO);
}
static float s_bar = 0;  // posicao atual da barra (animada)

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
  // escudo se desenha -> vira o Nulo (ou o ovo) -> acorda e pula -> nome -> assinatura
  const bool egg = Pet::needsBirth();
  uint32_t t0 = millis();
  for (;;) {
    uint32_t t = millis() - t0;
    clear();
    float sF = std::min(1.0f, t / 700.0f);
    sF = 1 - (1 - sF) * (1 - sF);
    float gF = t < 650 ? 0 : std::min(1.0f, (t - 650) / 450.0f);
    float fade = t < 900 ? 0 : std::min(1.0f, (t - 900) / 400.0f);   // escudo some
    float rev = t < 900 ? 0 : std::min(1.0f, (t - 900) / 600.0f);    // mascote surge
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
  for (int i = 1; i <= 10; i++) {  // barra desliza ate o novo valor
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

// ======================= configuracao (portal) =======================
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

// ======================= Nulo (mascote) =======================
static const uint16_t C_PINK = lgfx::color565(0xF2, 0x7B, 0xA0);
static const uint16_t C_BLUE = lgfx::color565(0x5E, 0xA8, 0xF5);
static const uint16_t C_DEEP = lgfx::color565(0x1F, 0x7A, 0x4A);
static const char* const PET_BODIES[Pet::MODELS][14] = {
  {"..##........##..", ".####......####.", ".##############.", "################", "################", "################", "################", "################", ".##############.", ".##############.", "..############..", "...##########...", ".....######.....", ".......##......."},  // shield
  {"......####......", "....########....", "...##########...", "..############..", ".##############.", ".##############.", "################", "################", "################", "################", "################", ".##############.", ".##.###..###.##.", "................"},  // blob
  {".......**.......", ".......##.......", "..############..", ".##############.", ".##############.", "################", "################", "################", "################", ".##############.", ".##############.", "..############..", "...##......##...", "..###......###.."},  // robot
  {".#............#.", ".##..........##.", ".###........###.", ".##############.", "################", "################", "################", "################", "################", ".##############.", "..############..", "..############..", "..##..####..##..", "..##........##.."},  // cat
  {".###........###.", "##+##......##+##", "################", "################", "################", "################", "################", "################", "################", ".##############.", ".##############.", "..############..", "...##########...", "....###..###...."},  // bear
  {"..##........##..", "..#+#......#+#..", "..#+#......#+#..", ".##############.", "################", "################", "################", "################", "################", ".##############.", "..############..", "...##########...", "...###....###...", "................"},  // bunny
  {"..####....####..", ".######..######.", "################", "################", "################", "################", "################", "################", "################", "################", ".##############.", "..############..", ".####......####.", "................"},  // frog
  {".....######.....", "...##########...", "..############..", ".##############.", ".##############.", ".##############.", "################", "################", "################", ".##############.", ".##.###..###.##.", ".#..#.#..#.#..#.", "#..#..#..#..#..#", "................"},  // octopus
  {"..*..........*..", "...#........#...", "..############..", ".##############.", "################", "################", "################", "################", ".##############.", "..############..", "...##########...", "....########....", ".....######.....", "......####......"},  // alien
  {"....###.........", "...#####..###...", "..######.#####..", ".##############.", "################", "################", "################", "################", "################", "################", ".##############.", "..############..", "................", "................"},  // cloud
  {".......##.......", "......####......", ".....######.....", "....########....", "...##########...", "..############..", ".##############.", "################", "################", "################", ".##############.", ".##############.", "..############..", "....########...."},  // drop
  {"...*........*...", "....#......#....", ".....#....#.....", "################", "#++++++++++++++#", "#++++++++++++++#", "#++++++++++++++#", "#++++++++++++++#", "#++++++++++++++#", "#++++++++++++++#", "#++++++++++++++#", "################", ".##..........##.", ".##..........##."},  // tv
};

// grade de 20x16; o corpo (16x14) comeca em (2,1)
static void drawPet(int ox, int oy, int px, Pet::Mood m, bool blink, uint32_t frame, float reveal) {
  uint16_t body = m == Pet::PAUSADO ? C_AMB : (m == Pet::SEMWIFI ? C_MUT : C_ACC);
  auto A = [&](int x, int y, uint16_t c) { g->fillRect(ox + x * px, oy + y * px, px, px, c); };
  auto B = [&](int x, int y, uint16_t c) { A(x + 2, y + 1, c); };
  auto R = [&](int x0, int y0, int x1, int y1, uint16_t c) {
    g->fillRect(ox + (x0 + 2) * px, oy + (y0 + 1) * px, (x1 - x0 + 1) * px, (y1 - y0 + 1) * px, c);
  };
  const char* const* shape = PET_BODIES[Pet::model() % Pet::MODELS];
  uint16_t shade = mix(body, C_BG, 0.45f);
  for (int y = 0; y < 14; y++)
    for (int x = 0; x < 16; x++) {
      char ch = shape[y][x];
      if (reveal < 1 && hypotf(x - 7.5f, y - 6.5f) / 10.6f > reveal) continue;  // surge de dentro para fora
      if (ch == '#') B(x, y, body);
      else if (ch == '+') B(x, y, shade);
      else if (ch == '*') B(x, y, C_AMB);
    }
  if (reveal < 1) return;  // rosto so depois do corpo completo
  const uint16_t O = C_BG;
  auto happyEyes = [&] { B(5, 4, O); B(4, 5, O); B(6, 5, O); B(10, 4, O); B(9, 5, O); B(11, 5, O); };
  auto flatEyes = [&] { R(4, 5, 5, 5, O); R(10, 5, 11, 5, O); };
  switch (m) {
    case Pet::COMENDO:
      happyEyes();
      if (frame % 2 == 0) { R(6, 7, 9, 10, O); A(18, 7, C_AMB); A(19, 9, C_AMB); A(18, 10, C_AMB); }
      else { R(6, 8, 9, 8, O); A(19, 6, C_AMB); A(18, 9, C_AMB); }
      break;
    case Pet::RAJADA:
      B(4, 4, O); B(5, 5, O); B(4, 6, O); B(11, 4, O); B(10, 5, O); B(11, 6, O);
      R(6, 8, 9, 8, O);
      R(1, 7, 2, 7, C_PINK); R(13, 7, 14, 7, C_PINK);
      if (frame % 2) { A(0, 6, C_AMB); A(19, 5, C_AMB); A(18, 8, C_AMB); }
      else { A(1, 9, C_AMB); A(19, 11, C_AMB); A(0, 3, C_AMB); }
      break;
    case Pet::TEDIO:
      R(5, 5, 6, 5, O); R(11, 5, 12, 5, O); R(4, 4, 6, 4, C_DEEP); R(10, 4, 12, 4, C_DEEP);
      R(8, 9, 9, 9, O);
      for (int i = 0; i <= (int)(frame / 2 % 3); i++) A(15 + i * 2, 0, C_MUT);
      break;
    case Pet::DORMINDO:
      flatEyes(); R(7, 9, 8, 9, O);
      if (frame / 2 % 2) { A(17, 0, C_MUT); A(18, 0, C_MUT); A(19, 0, C_MUT); A(18, 1, C_MUT); A(17, 2, C_MUT); A(18, 2, C_MUT); A(19, 2, C_MUT); }
      else { A(17, 1, C_DIM); A(18, 1, C_DIM); A(17, 2, C_DIM); A(18, 2, C_DIM); }
      break;
    case Pet::PAUSADO:
      R(3, 4, 12, 4, O); R(3, 5, 6, 6, O); R(9, 5, 12, 6, O);
      B(4, 5, C_TXT); B(10, 5, C_TXT);
      B(8, 9, O); B(9, 9, O); B(10, 8, O);
      break;
    case Pet::SEMWIFI:
      R(4, 5, 5, 6, O); R(10, 5, 11, 6, O);
      B(4, 7 + (int)(frame % 2), C_BLUE); B(4, 8, C_BLUE);
      B(7, 8, O); B(8, 8, O); B(6, 9, O); B(9, 9, O);
      A(17, 0, C_AMB); A(18, 0, C_AMB); A(19, 1, C_AMB); A(18, 2, C_AMB); A(18, 4, C_AMB);
      break;
    case Pet::RECORDE:
      happyEyes(); R(5, 8, 10, 8, O); R(6, 9, 9, 9, O);
      if (frame % 2) { A(1, 3, C_TXT); A(0, 4, C_TXT); A(1, 4, C_TXT); A(2, 4, C_TXT); A(1, 5, C_TXT); A(18, 10, C_TXT); }
      else { A(18, 9, C_TXT); A(17, 10, C_TXT); A(18, 10, C_TXT); A(19, 10, C_TXT); A(18, 11, C_TXT); A(1, 4, C_TXT); }
      break;
    default:  // feliz
      if (blink) flatEyes();
      else { R(4, 4, 5, 5, O); R(10, 4, 11, 5, O); B(5, 4, C_TXT); B(11, 4, C_TXT); }
      B(6, 8, O); B(9, 8, O); B(7, 9, O); B(8, 9, O);
  }
}

// quebra a fala em ate 2 linhas
static int wrap2(const String& s, int w, String out[2]) {
  out[0] = ""; out[1] = "";
  g->setFont(F_SMALL);
  if (g->textWidth(s) <= w) { out[0] = s; return 1; }
  int cut = -1;
  for (int i = 0; i < (int)s.length(); i++) {
    if (s[i] == ' ' && g->textWidth(s.substring(0, i)) <= w) cut = i;
  }
  if (cut <= 0) {  // palavra longa (dominio): corta no limite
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
  drawPet(8, 24 + bob, 4, m, blink, now / 300);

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

// ---------- nascimento (primeiro launch) ----------
static const char* const EGG[14] = {
  "....####....", "...######...", "..########..", ".##########.", ".##########.", "############", "############",
  "############", "############", "############", ".##########.", ".##########.", "..########..", "....####....",
};
static const int8_t CRACK[][2] = {{0,7},{1,6},{2,7},{3,8},{4,7},{5,6},{6,7},{7,8},{8,7},{9,6},{10,7},{11,8}};

static void drawEgg(int ox, int oy, int px, int cracks, int split) {
  uint16_t shell = lgfx::color565(0xE6, 0xE2, 0xD6), spot = C_DEEP;
  for (int y = 0; y < 14; y++)
    for (int x = 0; x < 12; x++) {
      if (EGG[y][x] != '#') continue;
      bool top = y < 7 || (y == 7 && x % 4 != 3);
      int dy = top ? -split : split / 3;
      bool sp = (x == 3 && (y == 3 || y == 4)) || (x == 4 && y == 4) || ((x == 8 || x == 9) && y == 9) || (x == 8 && y == 10);
      g->fillRect(ox + x * px, oy + (y * px) + dy, px, px, sp ? spot : shell);
    }
  for (int i = 0; i < cracks && i < 12; i++)
    g->fillRect(ox + CRACK[i][0] * px, oy + CRACK[i][1] * px, px, px, C_BG);
}

void birth(const String& name) {
  const int PX = 4;
  const int ex = 120 - 6 * PX, ey = 20;
  uint32_t t0 = millis();
  M5.Display.setBrightness(bright);
  // 1) ovo balancando, cada vez mais forte, e rachando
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
  // 2) casca abre com um clarao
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
  // 3) Nulo aparece e o nome e digitado
  t0 = millis();
  const int px = ex - 4 * PX;  // grade do mascote tem 20 colunas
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

// ======================= paginas =======================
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
    if (w > 220) {  // rola de um lado para o outro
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

// ======================= sobreposicoes =======================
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
