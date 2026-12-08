#include "core/util.h"
#include "core/i18n.h"

String jsonEsc(const String& s) {
  String o;
  o.reserve(s.length() + 8);
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '"' || c == '\\') { o += '\\'; o += c; }
    else if (c == '\n') o += "\\n";
    else if (c == '\r') {}
    else if ((uint8_t)c < 0x20) o += ' ';
    else o += c;
  }
  return o;
}

String fmtNum(uint32_t n) {
  char b[16];
  if (n < 10000) snprintf(b, sizeof(b), "%u", n);
  else if (n < 1000000) snprintf(b, sizeof(b), T("%u,%03u", "%u.%03u"), n / 1000, n % 1000);
  else snprintf(b, sizeof(b), "%.2fM", n / 1e6);
  return b;
}
