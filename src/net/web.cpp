// HTTP server instance and the routes shared by the setup portal and the dashboard.
#include "net/web.h"
#include "net/web_common.h"
#include "net/web_assets.h"
#include "core/app.h"
#include "core/i18n.h"

namespace Web {

WebServer& server() {
  static WebServer s(80);
  return s;
}

void beginCommon() {
  WebServer& web = server();
  web.on("/style.css", HTTP_GET, [] { server().send_P(200, "text/css", CSS); });
  web.on("/i18n.js", HTTP_GET, [] { server().send_P(200, "application/javascript", I18N_JS); });
  web.on("/api/lang", HTTP_GET, [] { server().send(200, "text/plain", I18n::code()); });
  web.on("/api/lang", HTTP_POST, [] {
    App::setLanguage(I18n::parse(server().arg("l")));
    server().send(200, "text/plain", I18n::code());
  });
}

void loop() { server().handleClient(); }

}  // namespace Web
