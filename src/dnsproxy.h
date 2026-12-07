#pragma once
#include <Arduino.h>

namespace DNSP {
void     start(const String& dns1, const String& dns2);
void     setUpstream(const String& dns1, const String& dns2);
String   upstreamStr();
uint32_t forwarded();
uint32_t timeouts();
}
