#pragma once
#include <Arduino.h>

// DNS server on port 53 (runs in its own task).
namespace DNSP {
void     start(const String& dns1, const String& dns2);
void     setUpstream(const String& dns1, const String& dns2);
String   upstreamStr();
uint32_t forwarded();
uint32_t timeouts();

// Response cache: answers from the upstream are kept for their TTL.
uint32_t cacheHits();
int      cacheEntries();
void     clearCache();   // frees the cache memory (before a list update)

// Devices that skip blocking (their queries are always forwarded). Comma-separated IPs.
void     setBypass(const String& csv);
bool     bypassed(uint32_t ip);
}  // namespace DNSP
