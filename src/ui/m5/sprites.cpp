// Mascot and egg sprites. Same pixels as the dashboard, the landing page and tools/readme_assets.py.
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

static const uint16_t C_PINK = lgfx::color565(0xF2, 0x7B, 0xA0);
static const uint16_t C_BLUE = lgfx::color565(0x5E, 0xA8, 0xF5);
static const uint16_t C_DEEP = lgfx::color565(0x1F, 0x7A, 0x4A);
static const uint16_t C_CAPE = lgfx::color565(0x8E, 0x6C, 0xEF);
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

// 20x16 grid; the body (16x14) starts at (2,1)
void drawPet(int ox, int oy, int px, Pet::Mood m, bool blink, uint32_t frame, float reveal) {
  uint16_t body = m == Pet::PAUSADO ? C_AMB : (m == Pet::SEMWIFI ? C_MUT : C_ACC);
  auto A = [&](int x, int y, uint16_t c) { g->fillRect(ox + x * px, oy + y * px, px, px, c); };
  auto B = [&](int x, int y, uint16_t c) { A(x + 2, y + 1, c); };
  auto R = [&](int x0, int y0, int x1, int y1, uint16_t c) {
    g->fillRect(ox + (x0 + 2) * px, oy + (y0 + 1) * px, (x1 - x0 + 1) * px, (y1 - y0 + 1) * px, c);
  };
  const char* const* shape = PET_BODIES[Pet::model() % Pet::MODELS];
  uint16_t shade = mix(body, C_BG, 0.45f);
  // accessories (same pixels as the dashboard): they use up to 3 rows above the grid
  const int lk = reveal < 1 ? 0 : Pet::look();
  auto H = [&](int y, int x0, int x1, uint16_t c) { g->fillRect(ox + x0 * px, oy + y * px, (x1 - x0 + 1) * px, px, c); };
  int top = 0;  // first body row where the head is full in the middle: hats and crowns sit there
  while (top < 13) {
    int n = 0;
    for (int x = 6; x <= 9; x++) n += shape[top][x] == '#';
    if (n >= 3) break;
    top++;
  }
  const int y0 = top + 1;
  if (lk >= 5)  // cape, behind the body
    for (int y = y0 + 2; y <= 15; y++) H(y, y == 15 ? 0 : 1, y == 15 ? 19 : 18, C_CAPE);
  for (int y = 0; y < 14; y++)
    for (int x = 0; x < 16; x++) {
      char ch = shape[y][x];
      if (reveal < 1 && hypotf(x - 7.5f, y - 6.5f) / 10.6f > reveal) continue;  // reveals from the inside out
      if (ch == '#') B(x, y, body);
      else if (ch == '+') B(x, y, shade);
      else if (ch == '*') B(x, y, C_AMB);
    }
  if (reveal < 1) return;  // face only after the body is complete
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
    default:  // happy
      if (blink) flatEyes();
      else if (lk == 6) happyEyes();
      else { R(4, 4, 5, 5, O); R(10, 4, 11, 5, O); B(5, 4, C_TXT); B(11, 4, C_TXT); }
      B(6, 8, O); B(9, 8, O); B(7, 9, O); B(8, 9, O);
  }
  const uint16_t gold = body == C_AMB ? C_TXT : C_AMB;
  switch (lk) {
    case 1:  // eggshell
      for (int x : {7, 9, 10, 12}) A(x, y0 - 2, C_TXT);
      H(y0 - 1, 7, 12, C_TXT); H(y0, 8, 11, C_TXT);
      break;
    case 2:  // bib
      H(11, 7, 12, C_TXT); H(12, 8, 11, C_TXT); H(13, 9, 10, C_TXT); A(9, 12, C_PINK);
      break;
    case 3:  // adventure hat
      H(y0 - 3, 8, 11, gold); H(y0 - 2, 8, 11, gold); H(y0 - 1, 8, 11, mix(gold, C_BG, 0.5f)); H(y0, 5, 14, gold);
      break;
    case 4:
    case 5:  // sunglasses
      H(5, 5, 8, O); H(6, 5, 8, O); H(5, 11, 14, O); H(6, 11, 14, O); H(5, 9, 10, O);
      A(4, 5, O); A(15, 5, O); A(6, 5, C_TXT); A(12, 5, C_TXT);
      break;
    case 6:  // crown and sparkles
      for (int x : {6, 9, 10, 13}) A(x, y0 - 3, gold);
      for (int x : {6, 7, 9, 10, 12, 13}) A(x, y0 - 2, gold);
      H(y0 - 1, 6, 13, gold); A(9, y0 - 1, C_PINK); A(10, y0 - 1, C_PINK); H(y0, 6, 13, gold);
      if (frame % 4 < 2) { A(1, -1, C_TXT); A(0, 8, C_TXT); A(2, 14, C_TXT); }
      else { A(18, 0, C_TXT); A(19, 11, C_TXT); A(17, 14, C_TXT); }
      break;
  }
}

// wrap the speech into up to 2 lines

static const char* const EGG[14] = {
  "....####....", "...######...", "..########..", ".##########.", ".##########.", "############", "############",
  "############", "############", "############", ".##########.", ".##########.", "..########..", "....####....",
};
static const int8_t CRACK[][2] = {{0,7},{1,6},{2,7},{3,8},{4,7},{5,6},{6,7},{7,8},{8,7},{9,6},{10,7},{11,8}};

void drawEgg(int ox, int oy, int px, int cracks, int split) {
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


}  // namespace UI
