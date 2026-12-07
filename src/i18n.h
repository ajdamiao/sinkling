#pragma once
#include <Arduino.h>

// Idioma da tela do M5 e do painel. Ingles e o padrao.
// O painel tambem tem chines; a tela do M5 nao tem fonte CJK, entao em "zh" ela mostra ingles.
namespace I18n {
enum : uint8_t { EN = 0, PT = 1, ZH = 2 };
extern uint8_t lang;
inline const char* code() { return lang == PT ? "pt" : (lang == ZH ? "zh" : "en"); }
inline uint8_t parse(const String& s) { return s == "pt" ? PT : (s == "zh" ? ZH : EN); }
}  // namespace I18n

// texto da tela: T("english", "portugues")
#define T(en, pt) (I18n::lang == I18n::PT ? (pt) : (en))
