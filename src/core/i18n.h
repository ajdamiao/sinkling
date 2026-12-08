#pragma once
#include <Arduino.h>

// Language of the M5 screen and the dashboard. English is the default.
// The dashboard also has Chinese; the M5 screen has no CJK font, so with "zh" it shows English.
namespace I18n {
enum : uint8_t { EN = 0, PT = 1, ZH = 2 };
extern uint8_t lang;
inline const char* code() { return lang == PT ? "pt" : (lang == ZH ? "zh" : "en"); }
inline uint8_t parse(const String& s) { return s == "pt" ? PT : (s == "zh" ? ZH : EN); }
}  // namespace I18n

// screen text: T("english", "portuguese")
#define T(en, pt) (I18n::lang == I18n::PT ? (pt) : (en))
