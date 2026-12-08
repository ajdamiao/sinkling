#pragma once
#include <Arduino.h>

// Names of network devices: manual (saved to flash) or automatic (mDNS / NetBIOS).
namespace Names {
void   begin();
void   loop();                                    // discovers names gradually (call from loop)
String get(uint32_t ip);                          // "" if unknown
bool   isManual(uint32_t ip);
void   setManual(uint32_t ip, const String& name);  // empty name = back to automatic
}
