#pragma once
#include <Arduino.h>
#include <vector>

// Shared by the blocklist, the groups and the DNS server: domain rules and device matching.

// "ads.com" matches ads.com and its subdomains; a rule with '*' is a pattern ("*tracker*").
struct Rules {
  std::vector<String> dom, pat;
  void clear() { dom.clear(); pat.clear(); }
  bool empty() const { return dom.empty() && pat.empty(); }
};

inline bool suffixMatch(const char* d, size_t ld, const char* s) {
  size_t ls = strlen(s);
  if (ls == 0 || ls > ld) return false;
  if (memcmp(d + ld - ls, s, ls) != 0) return false;
  return ld == ls || d[ld - ls - 1] == '.';
}

// '*' matches any run of characters
inline bool globMatch(const char* p, const char* s) {
  const char *star = nullptr, *ss = nullptr;
  while (*s) {
    if (*p == '*') { star = p++; ss = s; }
    else if (*p == *s) { p++; s++; }
    else if (star) { p = star + 1; s = ++ss; }
    else return false;
  }
  while (*p == '*') p++;
  return !*p;
}

inline bool rulesMatch(const Rules& r, const char* d, size_t ld) {
  for (auto& a : r.dom) if (suffixMatch(d, ld, a.c_str())) return true;
  for (auto& a : r.pat) if (globMatch(a.c_str(), d)) return true;
  return false;
}

// one rule line without comments, lowercase; "*.ads.com" means ads.com and its subdomains
inline String cleanRule(String l) {
  int c = l.indexOf('#');
  if (c >= 0) l = l.substring(0, c);
  l.trim();
  l.toLowerCase();
  if (l.startsWith("*.") && l.indexOf('*', 1) < 0) l = l.substring(2);
  return l;
}

inline void addRule(Rules& r, const String& line) {
  String l = cleanRule(line);
  if (!l.length()) return;
  if (l.indexOf('*') >= 0) r.pat.push_back(l);
  else r.dom.push_back(l);
}

// A device, by IP or by MAC address (a MAC keeps working when the router hands out a new IP).
struct Member {
  uint32_t ip = 0;
  uint8_t  mac[6] = {0};
  bool     byMac = false;

  bool parse(String s) {
    s.trim();
    s.toLowerCase();
    IPAddress a;
    if (a.fromString(s)) { ip = (uint32_t)a; byMac = false; return true; }
    unsigned v[6];
    if (s.length() == 17 && sscanf(s.c_str(), "%2x:%2x:%2x:%2x:%2x:%2x", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5]) == 6) {
      for (int i = 0; i < 6; i++) mac[i] = v[i];
      byMac = true;
      return true;
    }
    return false;
  }
  bool matches(uint32_t cip, const uint8_t* cmac) const {
    if (!byMac) return ip == cip;
    return cmac && memcmp(mac, cmac, 6) == 0;
  }
};

// comma-separated IPs / MACs
inline std::vector<Member> parseMembers(const String& csv) {
  std::vector<Member> v;
  int start = 0;
  while (start <= (int)csv.length()) {
    int e = csv.indexOf(',', start);
    if (e < 0) e = csv.length();
    Member m;
    if (m.parse(csv.substring(start, e))) v.push_back(m);
    start = e + 1;
  }
  return v;
}
