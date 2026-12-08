#pragma once

// Physical buttons. Each board maps them in its own folder:
//  M5StickC Plus  [A] click: pause/resume, hold 5 s: restart   [B] click: next screen, hold 5 s: forget Wi-Fi
//                 [PWR] click: screen off/on, hold ~2 s: power off
//  Generic ESP32  [BOOT] click: pause/resume, hold 5 s: forget Wi-Fi
namespace Buttons {
void handle();         // call after Board::update()
void drawOverlay();    // "hold to..." progress while a long press is in progress (boards with a screen)
}  // namespace Buttons
