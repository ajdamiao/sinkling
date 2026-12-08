// HTTP server instance and the routes shared by the setup portal and the dashboard.
#include "net/web.h"
#include "net/web_common.h"
#include "net/web_assets.h"
#include "core/app.h"
#include "core/auth.h"
#include "core/i18n.h"

namespace Web {

WebServer& server() {
  static WebServer s(80);
  return s;
}

void sendAsset(const char* type, const uint8_t* gz, size_t len) {
  server().sendHeader("Content-Encoding", "gzip");
  server().sendHeader("Cache-Control", "no-cache");
  server().send_P(200, type, (const char*)gz, len);
}

String sessionToken() {
  String c = server().header("Cookie");
  int i = c.indexOf("sk=");
  if (i < 0) return String();
  int e = c.indexOf(';', i);
  return c.substring(i + 3, e < 0 ? c.length() : e);
}

bool authed() { return Auth::valid(sessionToken()); }

void beginCommon() {
  WebServer& web = server();
  static const char* hdrs[] = {"Cookie"};
  web.collectHeaders(hdrs, 1);
  web.on("/style.css", HTTP_GET, [] { sendAsset("text/css", CSS, CSS_LEN); });
  web.on("/i18n.js", HTTP_GET, [] { sendAsset("application/javascript", I18N_JS, I18N_JS_LEN); });
  web.on("/api/lang", HTTP_GET, [] { server().send(200, "text/plain", I18n::code()); });
  web.on("/api/lang", HTTP_POST, [] {
    if (App::mode == App::RUN && !authed()) { server().send(401, "text/plain", "login"); return; }
    App::setLanguage(I18n::parse(server().arg("l")));
    server().send(200, "text/plain", I18n::code());
  });
}

void loop() { server().handleClient(); }

}  // namespace Web
