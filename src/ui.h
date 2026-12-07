#pragma once
#include <Arduino.h>

// Telas do M5 (240x135) no visual do redesign: escuro, minimalista, verde-menta.
namespace UI {
static const int PAGES = 6;  // Nulo, painel, recentes, rede, botoes, creditos

void begin();
void releaseSprite();   // libera ~64KB de RAM (atualizacao de listas no proprio M5)
void restoreSprite();

// animacao de inicializacao
void bootIntro();                                  // escudo + check + nome (~1,8 s)
void bootStatus(const char* msg, float frac, bool done = false);
void birth(const String& name);                   // primeiro launch: ovo choca e revela o nome
void bootFinish();                                 // fade para preto
void fadeIn();
void setBrightness(uint8_t b);

// telas
void clear();
void drawPortal(int pg, const String& failSsid);
void drawGuide(const String& ip);
void drawUpdating();
void drawPage(int page);
void overlayToast(const String& msg, bool good);
void overlayReset(float frac);
void overlayHold(const char* l1, const char* l2, float frac);
void overlayMessage(const char* title, const char* sub);
void overlayForgot();
void present();
}  // namespace UI
