#pragma once
#include <Arduino.h>

// Wi-Fi: joining the home network, the setup access point (captive portal) and network services.
namespace Net {
bool connect(const String& ssid, const String& pass);   // shows progress on the boot screen; false after 25 s
void startAccessPoint();                                // open "Sinkling" network + captive DNS
void captiveLoop();
void scan();                                            // refreshes the list of nearby networks
const String& scanJson();                               // [["ssid", rssi, secured], ...]
void startServices();                                   // NTP clock and sinkling.local (mDNS)
void setOwnDns(const String& ip);                       // the M5 itself resolves through the upstream DNS
}  // namespace Net
