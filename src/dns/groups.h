#pragma once
#include <Arduino.h>

// Groups: extra blocked sites for some devices, optionally only at certain times.
// Saved to /groups.txt:
//   [Kids]
//   members=192.168.0.23,aa:bb:cc:dd:ee:ff
//   time=22:00-07:00          (optional; without it the rules apply all day)
//   tiktok.com
//   *roblox*
namespace Groups {
void   begin();
String text();
bool   save(const String& t);
int    count();
// true if a group the device belongs to blocks this domain right now (thread-safe)
bool   blocks(const char* domain, uint32_t ip, const uint8_t* mac);
}  // namespace Groups
