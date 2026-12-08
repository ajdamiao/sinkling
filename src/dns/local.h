#pragma once
#include <Arduino.h>

// Local DNS records: names that Sinkling answers itself, like "nas.home -> 192.168.0.50".
// Saved to /local.txt, one record per line:
//   192.168.0.50 nas.home     (or "nas.home 192.168.0.50")  name -> IP
//   files.home nas.home                                      alias (CNAME) of another local name
namespace Local {
void   begin();
// thread-safe (DNS task). For an alias, target receives the local name it points to.
bool   lookup(const char* name, uint32_t* ip, char* target, size_t targetLen);
String text();
bool   save(const String& t);
int    count();
}  // namespace Local
