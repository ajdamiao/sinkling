#pragma once
#include <Arduino.h>

// MAC addresses of the devices on the network, read from the ESP32's ARP table.
// lwIP keeps only 10 entries, so it is polled every few seconds and remembered here.
namespace Arp {
void   loop();                              // call from the main loop
bool   macOf(uint32_t ip, uint8_t* mac);    // thread-safe (DNS task)
String macStr(uint32_t ip);                 // "aa:bb:cc:dd:ee:ff" or ""
}  // namespace Arp
