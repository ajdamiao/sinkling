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
static ClientStat   cli[CLIENTS_N];
static int          cliCount = 0;
static Daily        day = {};
static uint32_t     dayKeyCache = 0, dayKeyAt = 0;
static uint32_t     qtypes[5];

// days since 1970-01-01 for a civil date (Howard Hinnant's algorithm)
static uint32_t daysFromCivil(int y, unsigned m, unsigned d) {
  y -= m <= 2;
  const int era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = (unsigned)(y - era * 400);
  const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + (int)doe - 719468;
}

// today's day number in local time, 0 while the clock is not set (cached: localtime is slow)
static uint32_t dayKey() {
  uint32_t ms = millis();
  if (dayKeyCache && ms - dayKeyAt < 10000) return dayKeyCache;
  time_t t = time(nullptr);
  if (t < 1700000000) return 0;
  struct tm tm;
  localtime_r(&t, &tm);
  dayKeyCache = daysFromCivil(tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday);
  dayKeyAt = ms;
  return dayKeyCache;
}

// moves the 30-day window forward (inside the critical section)
static void advanceDay(uint32_t k) {
  if (!k || k == day.key) return;
  if (day.key == 0 || k < day.key || k - day.key >= DAYS) {
    memset(day.q, 0, sizeof(day.q));
    memset(day.b, 0, sizeof(day.b));
  } else {
    uint32_t s = k - day.key;
    memmove(day.q, day.q + s, sizeof(uint32_t) * (DAYS - s));
    memmove(day.b, day.b + s, sizeof(uint32_t) * (DAYS - s));
    memset(day.q + DAYS - s, 0, sizeof(uint32_t) * s);
    memset(day.b + DAYS - s, 0, sizeof(uint32_t) * s);
  }
  day.key = k;
}

static void countClient(uint32_t ip, bool blk) {
  int mi = 0;
  for (int i = 0; i < cliCount; i++) {
    if (cli[i].ip == ip) { cli[i].q++; if (blk) cli[i].b++; return; }
    if (cli[i].q < cli[mi].q) mi = i;
  }
  ClientStat& c = cliCount < CLIENTS_N ? cli[cliCount++] : cli[mi];
  c = {ip, 1, blk ? 1u : 0u};
}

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

void record(const char* d, uint8_t status, uint32_t ip, uint16_t type) {
  bool blk = isBlockedStatus(status);
  uint32_t k = hourKey(), dk = dayKey();
  portENTER_CRITICAL(&mux);
  qtypes[type == 1 ? 0 : type == 28 ? 1 : type == 65 ? 2 : type == 12 ? 3 : 4]++;
  advance(k);
  hq[curIdx]++;
  countClient(ip, blk);
  if (dk) {
    advanceDay(dk);
    day.q[DAYS - 1]++;
    if (blk) day.b[DAYS - 1]++;
  }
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
  e.blk  = status;
  head   = (head + 1) % LOG_N;
  if (used < LOG_N) used++;
  portEXIT_CRITICAL(&mux);
}

void lastBlocked(char* out, size_t n) {
  portENTER_CRITICAL(&mux);
  strlcpy(out, lastB, n);
  portEXIT_CRITICAL(&mux);
}

void cnameBlocked(const char* d, uint32_t ip) {
  uint32_t k = hourKey(), dk = dayKey();
  portENTER_CRITICAL(&mux);
  advance(k);
  sessB++;
  hb[curIdx]++;
  strlcpy(lastB, d, sizeof(lastB));
  countTop(d);
  for (int i = 0; i < cliCount; i++) if (cli[i].ip == ip) { cli[i].b++; break; }
  if (dk) { advanceDay(dk); day.b[DAYS - 1]++; }
  for (int i = 0; i < used; i++) {  // mark the logged query
    LogEntry& e = logBuf[(head + LOG_N - 1 - i) % LOG_N];
    if (e.ip == ip && e.blk == Q_OK && !strncmp(e.d, d, sizeof(e.d) - 1)) { e.blk = Q_CNAME; break; }
  }
  portEXIT_CRITICAL(&mux);
}

int snapshot(LogEntry* out, int max, bool onlyBlocked, const char* text, uint32_t ip) {
  int c = 0;
  portENTER_CRITICAL(&mux);
  for (int i = 0; i < used && c < max; i++) {
    const LogEntry& e = logBuf[(head + LOG_N - 1 - i) % LOG_N];
    if (onlyBlocked && !isBlockedStatus(e.blk)) continue;
    if (ip && e.ip != ip) continue;
    if (text && *text && !strstr(e.d, text)) continue;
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
int topClients(ClientStat* out, int max) {
  static ClientStat tmp[CLIENTS_N];
  portENTER_CRITICAL(&mux);
  int n = cliCount;
  memcpy(tmp, cli, sizeof(ClientStat) * n);
  portEXIT_CRITICAL(&mux);
  std::sort(tmp, tmp + n, [](const ClientStat& a, const ClientStat& b) { return a.q > b.q; });
  if (n > max) n = max;
  memcpy(out, tmp, sizeof(ClientStat) * n);
  return n;
}

void types(uint32_t* out5) {
  portENTER_CRITICAL(&mux);
  memcpy(out5, qtypes, sizeof(qtypes));
  portEXIT_CRITICAL(&mux);
}

bool daily(uint32_t* q, uint32_t* b) {
  uint32_t dk = dayKey();
  portENTER_CRITICAL(&mux);
  advanceDay(dk);
  memcpy(q, day.q, sizeof(day.q));
  memcpy(b, day.b, sizeof(day.b));
  portEXIT_CRITICAL(&mux);
  return dk != 0;
}

void getDaily(Daily& out) {
  portENTER_CRITICAL(&mux);
  out = day;
  portEXIT_CRITICAL(&mux);
}

void setDaily(const Daily& in) {
  portENTER_CRITICAL(&mux);
  day = in;
  portEXIT_CRITICAL(&mux);
}
}  // namespace St
