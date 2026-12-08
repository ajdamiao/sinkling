#pragma once
#include <WebServer.h>

// HTTP server on port 80. The pages come from web/ (embedded at build time by tools/embed_web.py).
namespace Web {
WebServer& server();
void beginPortal();      // setup mode: Wi-Fi setup page, network scan, save
void beginDashboard();   // normal mode: dashboard and its JSON API
void loop();
}  // namespace Web
