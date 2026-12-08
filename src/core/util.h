#pragma once
#include <Arduino.h>

// Small string helpers shared by the web API and the screens.
String jsonEsc(const String& s);   // escapes a string for use inside JSON quotes
String fmtNum(uint32_t n);         // 48213 -> "48,213" (en) / "48.213" (pt); 1.2M above a million
