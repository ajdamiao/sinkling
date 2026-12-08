#include "core/auth.h"
#include <Preferences.h>
#include <esp_mac.h>
#include <mbedtls/sha256.h>
#include "core/config.h"

namespace Auth {

static const int NTOK = 4;          // sessions kept (oldest is dropped)
static Preferences p;
static String      hash;            // hex SHA-256 of salt + password
static bool        isDef = true;
static String      tokens[NTOK];
static uint8_t     fails = 0;
static uint32_t    lockUntil = 0;

static String sha(const String& pass) {
  uint8_t mac[6];
  esp_efuse_mac_get_default(mac);  // salt: the chip's factory MAC (works before Wi-Fi starts)
  char salt[13];
  sprintf(salt, "%02x%02x%02x%02x%02x%02x", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
  String in = String(salt) + ":sinkling:" + pass;
  uint8_t out[32];
  mbedtls_sha256((const uint8_t*)in.c_str(), in.length(), out, 0);
  char hex[65];
  for (int i = 0; i < 32; i++) sprintf(hex + i * 2, "%02x", out[i]);
  return String(hex);
}

static void saveTokens() {
  String s;
  for (int i = 0; i < NTOK; i++) if (tokens[i].length()) s += tokens[i] + ",";
  p.putString("tok", s);
}

void begin() {
  p.begin("auth", false);
  hash = p.getString("h", "");
  isDef = hash.isEmpty();
  if (isDef) hash = sha(DEFAULT_PASSWORD);
  String s = p.getString("tok", "");
  int i = 0, start = 0;
  while (i < NTOK && start < (int)s.length()) {
    int e = s.indexOf(',', start);
    if (e < 0) e = s.length();
    tokens[i++] = s.substring(start, e);
    start = e + 1;
  }
}

uint32_t lockedFor() {
  int32_t left = (int32_t)(lockUntil - millis());
  return left > 0 ? (left + 999) / 1000 : 0;
}

bool check(const String& pass) {
  if (lockedFor()) return false;
  if (sha(pass) == hash) { fails = 0; return true; }
  if (fails < 255) fails++;
  if (fails >= 3) lockUntil = millis() + 1000UL * min(60, 5 * (fails - 2));  // 5 s, 10 s... up to 1 min
  return false;
}

bool setPassword(const String& pass) {
  if (pass.length() < 4 || pass.length() > 64) return false;
  hash = sha(pass);
  isDef = pass == DEFAULT_PASSWORD;
  if (isDef) p.remove("h");
  else p.putString("h", hash);
  return true;
}

bool isDefault() { return isDef; }

void reset() {
  p.remove("h");
  p.remove("tok");
  hash = sha(DEFAULT_PASSWORD);
  isDef = true;
  for (auto& t : tokens) t = "";
}

String newSession() {
  char t[33];
  for (int i = 0; i < 4; i++) sprintf(t + i * 8, "%08x", (unsigned)esp_random());
  for (int i = NTOK - 1; i > 0; i--) tokens[i] = tokens[i - 1];
  tokens[0] = t;
  saveTokens();
  return tokens[0];
}

bool valid(const String& token) {
  if (token.length() != 32) return false;
  for (auto& t : tokens) if (t == token) return true;
  return false;
}

void endSession(const String& token) {
  for (auto& t : tokens) if (t.length() && t == token) t = "";
  saveTokens();
}

}  // namespace Auth
