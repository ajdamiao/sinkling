#pragma once
#include <Arduino.h>

// Local DNS records: names that Sinkling answers itself, like "nas.home -> 192.168.0.50".
// Saved to /local.txt, one record per line in hosts format ("192.168.0.50 nas.home") or "nas.home 192.168.0.50".
namespace Local {
void   begin();
bool   lookup(const char* name, uint32_t* ip);  // thread-safe (DNS task)
String text();
bool   save(const String& t);
int    count();
}  // namespace Local
