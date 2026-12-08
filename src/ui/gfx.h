#pragma once
// Shared drawing helpers for the M5 screen (internal to the ui/ module).
#include <M5Unified.h>

namespace UI {

// ---------- palette (from the design canvas) ----------
static const uint16_t C_BG    = 0x0000;                          // #050607 -> black
static const uint16_t C_TXT   = lgfx::color565(0xEC, 0xED, 0xEF);
static const uint16_t C_MUT   = lgfx::color565(0x8B, 0x90, 0x99);
static const uint16_t C_DIM   = lgfx::color565(0x5A, 0x5F, 0x68);
static const uint16_t C_LINE  = lgfx::color565(0x1C, 0x1F, 0x24);
static const uint16_t C_LINE2 = lgfx::color565(0x15, 0x17, 0x1B);
static const uint16_t C_SURF  = lgfx::color565(0x13, 0x15, 0x19);
static const uint16_t C_ACC   = lgfx::color565(0x3D, 0xDC, 0x84);
static const uint16_t C_AMB   = lgfx::color565(0xF5, 0xA5, 0x24);

// ---------- fonts ----------
// ---------- fonts ----------
#define F_MICRO (&fonts::Font0)               // 8px labels
#define F_SMALL (&fonts::DejaVu9)             // 9px text
#define F_BODY  (&fonts::DejaVu12)
#define F_TITLE (&fonts::FreeSansBold9pt7b)
#define F_MID   (&fonts::FreeSansBold12pt7b)
#define F_BIG   (&fonts::FreeSansBold18pt7b)
#define F_MONO  (&fonts::FreeMonoBold12pt7b)
#define F_MONOS (&fonts::FreeMonoBold9pt7b)

extern M5Canvas         cv;         // off-screen sprite (240x135)
extern lgfx::LovyanGFX* g;          // current target: the sprite, or the display if no RAM
extern bool             hasSprite;
extern uint8_t          bright;

static const char* const GITHUB = "https://github.com/ajdamiao";
static const char* const HANDLE = "@ajdamiao";

String   fmtPt(uint32_t n);                       // locale-aware thousands: 48213 -> "48,213" / "48.213"
String   fmtK(uint32_t n);                        // compact: 48.2k
String   fmtAge(uint32_t s);                      // "12s", "3min", "2h"
String   pct(uint32_t part, uint32_t total);
uint16_t mix(uint16_t a, uint16_t b, float t);    // blend a -> b
void     text(int x, int y, const String& s, uint16_t col, const lgfx::IFont* f, textdatum_t d = top_left);
String   fit(String s, int w, const lgfx::IFont* f);   // truncate with "..." to fit w pixels
int      tw(const String& s, const lgfx::IFont* f);    // text width
void     topBar(const char* label, uint16_t col, int dot, const String& right, bool handle = false);
String   battery();
String   counter(int p);                          // "2/6"

}  // namespace UI
