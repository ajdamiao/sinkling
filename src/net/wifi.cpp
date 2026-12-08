#include "net/wifi.h"
#include <WiFi.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <lwip/dns.h>
#include <time.h>
#include "core/app.h"
#include "core/config.h"
#include "core/i18n.h"
#include "core/util.h"
#include "device/board.h"
#include "ui/ui.h"

namespace Net {

static DNSServer captive;
static String    scanned = "[]";

bool connect(const String& ssid, const String& pass) {
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(HOSTNAME);
  WiFi.setSleep(false);  // low latency for DNS
  WiFi.setAutoReconnect(true);
  String ip = App::prefs.getString("ip", ""), gw = App::prefs.getString("gw", ""), mk = App::prefs.getString("mk", "");
  IPAddress a, g, m;
  if (ip.length() && a.fromString(ip) && g.fromString(gw)) {  // static IP chosen in the setup portal
    if (!m.fromString(mk)) m = IPAddress(255, 255, 255, 0);
    WiFi.config(a, g, m, g);
  }
  WiFi.begin(ssid.c_str(), pass.c_str());
  uint32_t t0 = millis();
  UI::bootStatus(T("connecting to Wi-Fi", "conectando ao Wi-Fi"), 0.45f);
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 25000) {
    float k = std::min(1.0f, (millis() - t0) / 15000.0f);
    UI::bootStatus((String(T("connecting to ", "conectando a ")) + ssid).c_str(), 0.45f + 0.35f * k);
    Board::update();
    delay(150);
  }
  return WiFi.status() == WL_CONNECTED;
}

void scan() {
  int n = WiFi.scanNetworks(false, false);
  String j = "[";
  int cnt = 0;
  for (int i = 0; i < n && cnt < 25; i++) {
    String s = WiFi.SSID(i);
    if (!s.length()) continue;
    bool dup = false;
    for (int k = 0; k < i; k++) if (WiFi.SSID(k) == s) { dup = true; break; }
    if (dup) continue;
    if (cnt++) j += ",";
    j += "[\"" + jsonEsc(s) + "\"," + String(WiFi.RSSI(i)) + "," + String(WiFi.encryptionType(i) != WIFI_AUTH_OPEN ? 1 : 0) + "]";
  }
  j += "]";
  WiFi.scanDelete();
  scanned = j;
}

const String& scanJson() { return scanned; }

void startAccessPoint() {
  WiFi.disconnect(true);
  WiFi.mode(WIFI_AP_STA);
  delay(100);
  scan();
  WiFi.softAP(AP_SSID);
  delay(200);
  captive.setErrorReplyCode(DNSReplyCode::NoError);
  captive.start(53, "*", WiFi.softAPIP());  // every name resolves to us, so phones open the setup page
}

void captiveLoop() { captive.processNextRequest(); }

void startServices() {
  configTzTime(TZ_INFO, "pool.ntp.org", "time.google.com");
  if (MDNS.begin(HOSTNAME)) MDNS.addService("http", "tcp", 80);
}

void setOwnDns(const String& d) {
  IPAddress u;
  if (!u.fromString(d)) return;
  ip_addr_t a;
  IP_ADDR4(&a, u[0], u[1], u[2], u[3]);
  dns_setserver(0, &a);
}

}  // namespace Net
