#pragma once
#include <Arduino.h>

// Dashboard password. Only a salted SHA-256 hash is stored (NVS namespace "auth").
// Default password: DEFAULT_PASSWORD (config.h). Forgetting Wi-Fi from the buttons also resets it.
namespace Auth {
void     begin();
bool     check(const String& pass);        // false also while locked after failed attempts
uint32_t lockedFor();                      // seconds until the next attempt is allowed
bool     setPassword(const String& pass);  // false if too short / too long
bool     isDefault();
void     reset();                          // back to the default password, all sessions end
String   newSession();                     // token for the session cookie
bool     valid(const String& token);
void     endSession(const String& token);
}  // namespace Auth
