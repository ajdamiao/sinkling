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

// Devices that skip blocking (their queries are always forwarded). Comma-separated IPs or MACs.
void     setBypass(const String& csv);
bool     bypassed(uint32_t ip);

// where answers came from (since boot)
uint32_t localAnswers();
uint32_t refused();               // over the rate limit
uint32_t upstreamCount(int i);    // 0 = primary, 1 = secondary
String   upstreamName(int i);
}  // namespace DNSP
