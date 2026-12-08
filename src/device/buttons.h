#pragma once

// Physical buttons:
//  [A]   (front)        click: pause / resume blocking     hold 5 s: restart
//  [B]   (right side)   click: next screen                 hold 5 s: forget Wi-Fi
//  [PWR] (left side)    click: screen off / on             hold ~2 s: power off
namespace Buttons {
void handle();   // call after M5.update()
}  // namespace Buttons
