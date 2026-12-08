#pragma once
#include <Arduino.h>

// M5 screens (240x135) in the redesign look: dark, minimal, mint green.
namespace UI {
static const int PAGES = 6;  // Nulo, dashboard, recent, network, buttons, credits

void begin();
void releaseSprite();   // frees ~64KB of RAM (for on-device list updates)
void restoreSprite();

// boot animation
void bootIntro();                                  // shield + check + name (~1.8 s)
void bootStatus(const char* msg, float frac, bool done = false);
void birth(const String& name);                   // first launch: egg hatches and reveals the name
void bootFinish();                                 // fade to black
void fadeIn();
void setBrightness(uint8_t b);

// screens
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
