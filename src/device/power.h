#pragma once

// Power management (AXP192 PMIC on the M5StickC Plus).
namespace Power {
void configure();   // PWR button timings: long press 1.5 s, forced power-off 10 s
void off();         // saves stats, shows a message, fades out and cuts power
}  // namespace Power
