// Setup mode: the captive portal where the user picks the Wi-Fi network.
#include "net/web.h"
#include "net/web_common.h"
#include "net/web_assets.h"
#include "net/wifi.h"
#include "core/app.h"

namespace Web {

void beginPortal() {
  WebServer& web = server();
  beginCommon();
  web.on("/", HTTP_GET, [] { sendAsset("text/html", PORTAL_HTML, PORTAL_HTML_LEN); });
  web.on("/scan", HTTP_GET, [] {
    if (server().hasArg("f")) Net::scan();
    server().send(200, "application/json", Net::scanJson());
  });
  web.on("/save", HTTP_POST, [] {
    WebServer& web = server();
    String s = web.arg("s");
    s.trim();
    if (!s.length()) { web.send(400, "text/plain", "Empty SSID"); return; }
    App::prefs.putString("ssid", s);
    App::prefs.putString("pass", web.arg("p"));
    App::prefs.putString("ip", web.arg("ip"));
    App::prefs.putString("gw", web.arg("gw"));
    App::prefs.putString("mk", web.arg("mk"));
    App::prefs.putBool("guide", false);
    String h = FPSTR(SAVED_HTML);
    h.replace("%SSID%", s);
    web.send(200, "text/html", h);
    delay(1500);
    ESP.restart();
  });
  web.onNotFound([] {  // captive portal: any URL redirects to the setup page
    server().sendHeader("Location", "http://192.168.4.1/", true);
    server().send(302, "text/plain", "");
  });
  web.begin();
}

}  // namespace Web
