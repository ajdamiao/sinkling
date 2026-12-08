#include "core/state.h"
#include <time.h>
#include <algorithm>

namespace St {
volatile bool     enabled    = true;
volatile uint32_t sessQ      = 0, sessB = 0;
uint32_t          baseQ      = 0, baseB = 0;
volatile bool     clientSeen = false;
volatile uint32_t ownIp      = 0;

static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
static LogEntry     logBuf[LOG_N];
static uint16_t     head  = 0;   // next position
static uint16_t     used  = 0;
static char         lastB[60] = "";
static uint32_t     hq[HOURS], hb[HOURS];
static uint32_t     curKey = 0;
static uint8_t      curIdx = 0;
static TopEntry     top[TOP_N];
static int          topCount = 0;

static uint32_t hourKey() {
  time_t t = time(nullptr);
  if (t > 1700000000) return (uint32_t)(t / 3600);
  return 1 + millis() / 3600000UL;  // no clock yet: hours since boot
}

// called inside the critical section
static void advance(uint32_t k) {
  if (k == curKey) return;
  uint32_t steps = k - curKey;
  if (curKey == 0 || k < curKey || steps >= HOURS) {
    memset(hq, 0, sizeof(hq));
    memset(hb, 0, sizeof(hb));
    curIdx = 0;
  } else {
    for (uint32_t i = 1; i <= steps; i++) {
      uint8_t ix = (curIdx + i) % HOURS;
      hq[ix] = hb[ix] = 0;
    }
    curIdx = (curIdx + steps) % HOURS;
  }
  curKey = k;
}

static void countTop(const char* d) {
  int mi = 0;
  for (int i = 0; i < topCount; i++) {
    if (!strcmp(top[i].d, d)) { top[i].n++; return; }
    if (top[i].n < top[mi].n) mi = i;
  }
  if (topCount < TOP_N) { strlcpy(top[topCount].d, d, sizeof(top[0].d)); top[topCount++].n = 1; return; }
  strlcpy(top[mi].d, d, sizeof(top[0].d));  // "space-saving": replace the smallest
  top[mi].n++;
}

void record(const char* d, bool blk, uint32_t ip, uint16_t type) {
  uint32_t k = hourKey();
  portENTER_CRITICAL(&mux);
  advance(k);
  hq[curIdx]++;
  sessQ++;
  if (blk) {
    sessB++;
    hb[curIdx]++;
    strlcpy(lastB, d, sizeof(lastB));
    countTop(d);
  }
  if (ip != ownIp) clientSeen = true;
  LogEntry& e = logBuf[head];
  strlcpy(e.d, d, sizeof(e.d));
  e.ip   = ip;
  e.t    = millis();
  e.type = type;
  e.blk  = blk;
  head   = (head + 1) % LOG_N;
  if (used < LOG_N) used++;
  portEXIT_CRITICAL(&mux);
}

void lastBlocked(char* out, size_t n) {
  portENTER_CRITICAL(&mux);
  strlcpy(out, lastB, n);
  portEXIT_CRITICAL(&mux);
}

int snapshot(LogEntry* out, int max, bool onlyBlocked) {
  int c = 0;
  portENTER_CRITICAL(&mux);
  for (int i = 0; i < used && c < max; i++) {
    const LogEntry& e = logBuf[(head + LOG_N - 1 - i) % LOG_N];
    if (onlyBlocked && !e.blk) continue;
    out[c++] = e;
  }
  portEXIT_CRITICAL(&mux);
  return c;
}
void hourly(uint32_t* q, uint32_t* b) {
  uint32_t k = hourKey();
  portENTER_CRITICAL(&mux);
  advance(k);
  for (int i = 0; i < HOURS; i++) {
    uint8_t ix = (curIdx + 1 + i) % HOURS;
    q[i] = hq[ix];
    b[i] = hb[ix];
  }
  portEXIT_CRITICAL(&mux);
}

int topBlocked(TopEntry* out, int max) {
  static TopEntry tmp[TOP_N];
  portENTER_CRITICAL(&mux);
  int n = topCount;
  memcpy(tmp, top, sizeof(TopEntry) * n);
  portEXIT_CRITICAL(&mux);
  std::sort(tmp, tmp + n, [](const TopEntry& a, const TopEntry& b) { return a.n > b.n; });
  if (n > max) n = max;
  memcpy(out, tmp, sizeof(TopEntry) * n);
  return n;
}
}  // namespace St
