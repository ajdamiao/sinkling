#pragma once
#include <Arduino.h>

// Internal to the net/ web server files.
namespace Web {
void beginCommon();                                             // /style.css, /i18n.js, /api/lang
void sendAsset(const char* type, const uint8_t* gz, size_t len);  // a gzipped asset from web_assets.h
bool authed();                                                  // request carries a valid session cookie
String sessionToken();                                          // token from the request's cookie ("" if none)
}  // namespace Web
