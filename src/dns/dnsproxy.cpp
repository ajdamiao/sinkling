// DNS server on port 53: answers local names, blocks (0.0.0.0 / ::), serves from the cache
// or forwards to the upstream.
#include "dns/dnsproxy.h"
#include <WiFi.h>
#include <WiFiUdp.h>
#include "dns/blocklist.h"
#include "dns/local.h"
#include "core/state.h"
#include "core/config.h"

namespace DNSP {

struct Pending {
  uint32_t ip;
  uint16_t port, origId, newId;
  uint32_t ts;
  uint64_t key;     // cache key of the question (0 = do not cache)
  uint16_t qlen;    // length of the question section
  bool     used;
};

static const int     NPEND = 48;
static Pending       pend[NPEND];
static uint16_t      nextId = 1;
static IPAddress     ups[2];
static volatile int  upIdx = 0;
static uint8_t       failStreak = 0;
static WiFiUDP       srv, up;
static uint8_t       buf[1500];
static volatile uint32_t s_fwd = 0, s_to = 0;
static TaskHandle_t  task = nullptr;

// ---------- response cache ----------
struct CEnt {
  uint64_t key;
  uint32_t stored;   // millis when cached
  uint32_t life;     // ms
  uint16_t len, qlen;
  uint8_t* data;
};
static const int     NC = 128;
static const size_t  CACHE_BYTES = 16 * 1024;
static const int     CACHE_MAX_RESP = 600;
static CEnt          cache[NC];
static int           cpos = 0;
static size_t        cbytes = 0;
static volatile bool flushReq = false;
static volatile uint32_t s_hits = 0;
static volatile int  s_centries = 0;
static uint8_t       obuf[CACHE_MAX_RESP];

// ---------- devices without blocking ----------
static const int     NBYP = 16;
static uint32_t      byp[NBYP];
static volatile int  nbyp = 0;
static portMUX_TYPE  bmux = portMUX_INITIALIZER_UNLOCKED;

static uint64_t keyOf(const char* name, uint16_t qtype) {
  uint64_t h = 1469598103934665603ULL;
  for (const char* s = name; *s; s++) { h ^= (uint8_t)*s; h *= 1099511628211ULL; }
  h ^= qtype;
  h *= 1099511628211ULL;
  return h ? h : 1;
}

static int parseName(const uint8_t* p, int len, int off, char* out, int outLen) {
  int o = 0;
  while (off < len) {
    uint8_t l = p[off++];
    if (l == 0) {
      if (o > 0 && out[o - 1] == '.') o--;
      out[o] = 0;
      return off;
    }
    if (l & 0xC0) return -1;
    if (off + l > len) return -1;
    for (int i = 0; i < l; i++) {
      char c = tolower(p[off + i]);
      if (!(isalnum((uint8_t)c) || c == '-' || c == '_')) c = '?';
      if (o < outLen - 2) out[o++] = c;
    }
    off += l;
    if (o < outLen - 2) out[o++] = '.';
  }
  return -1;
}

static int skipName(const uint8_t* p, int n, int off) {
  while (off < n) {
    uint8_t l = p[off];
    if (l == 0) return off + 1;
    if ((l & 0xC0) == 0xC0) return off + 2;
    if (l & 0xC0) return -1;
    off += l + 1;
  }
  return -1;
}

// Calls fn(offset of the TTL field) for every resource record except EDNS (OPT). False if malformed.
template <typename F>
static bool eachTtl(const uint8_t* p, int n, F fn) {
  int qd = (p[4] << 8) | p[5];
  int rr = ((p[6] << 8) | p[7]) + ((p[8] << 8) | p[9]) + ((p[10] << 8) | p[11]);
  int off = 12;
  for (int i = 0; i < qd; i++) {
    off = skipName(p, n, off);
    if (off < 0 || off + 4 > n) return false;
    off += 4;
  }
  for (int i = 0; i < rr; i++) {
    off = skipName(p, n, off);
    if (off < 0 || off + 10 > n) return false;
    uint16_t type = (p[off] << 8) | p[off + 1];
    uint16_t rdl = (p[off + 8] << 8) | p[off + 9];
    if (type != 41) fn(off + 4);
    off += 10 + rdl;
    if (off > n) return false;
  }
  return true;
}

static inline uint32_t rd32(const uint8_t* p) { return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | (p[2] << 8) | p[3]; }
static inline void wr32(uint8_t* p, uint32_t v) { p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v; }

static void freeSlot(CEnt& c) {
  if (c.data) { free(c.data); cbytes -= c.len; s_centries--; }
  c.data = nullptr;
  c.key = 0;
}

static void doFlush() {
  for (int i = 0; i < NC; i++) freeSlot(cache[i]);
  cpos = 0;
  flushReq = false;
}

static void cachePut(uint64_t key, uint16_t qlen, const uint8_t* r, int n) {
  if (n > CACHE_MAX_RESP || BL::updating()) return;
  uint8_t rcode = r[3] & 0x0F;
  if ((r[2] & 0x02) || (rcode != 0 && rcode != 3)) return;  // truncated, or an error
  uint32_t ttl = UINT32_MAX;
  if (!eachTtl(r, n, [&](int o) { uint32_t t = rd32(r + o); if (t < ttl) ttl = t; })) return;
  if (ttl == UINT32_MAX) ttl = 30;   // no records (empty answer without SOA)
  if (ttl == 0) return;
  if (ttl > 86400) ttl = 86400;
  for (int i = 0; i < NC; i++) if (cache[i].key == key) freeSlot(cache[i]);  // replace an old copy
  // FIFO: free the oldest entries until the new one fits
  int guard = 0;
  while ((cache[cpos].data || cbytes + n > CACHE_BYTES) && guard++ < NC) {
    freeSlot(cache[cpos]);
    if (cbytes + n > CACHE_BYTES) cpos = (cpos + 1) % NC;
  }
  if (cbytes + n > CACHE_BYTES) return;
  uint8_t* d = (uint8_t*)malloc(n);
  if (!d) return;
  memcpy(d, r, n);
  CEnt& c = cache[cpos];
  c = {key, millis(), ttl * 1000, (uint16_t)n, qlen, d};
  cbytes += n;
  s_centries++;
  cpos = (cpos + 1) % NC;
}

// answers the query in buf from the cache; true if it did
static bool cacheServe(uint64_t key, uint16_t qlen, IPAddress ip, uint16_t port) {
  uint32_t now = millis();
  for (int i = 0; i < NC; i++) {
    CEnt& c = cache[i];
    if (c.key != key || !c.data) continue;
    uint32_t age = now - c.stored;
    if (age >= c.life || c.qlen != qlen) { freeSlot(c); return false; }
    memcpy(obuf, c.data, c.len);
    obuf[0] = buf[0];
    obuf[1] = buf[1];
    memcpy(obuf + 12, buf + 12, qlen);  // the client's question, letter case included
    uint32_t el = age / 1000;
    eachTtl(obuf, c.len, [&](int o) { uint32_t t = rd32(obuf + o); wr32(obuf + o, t > el ? t - el : 0); });
    srv.beginPacket(ip, port);
    srv.write(obuf, c.len);
    srv.endPacket();
    s_hits++;
    return true;
  }
  return false;
}

// Answers the query in buf directly. addr: one A/AAAA record (len 4 or 16), or nullptr for an empty answer.
static void reply(int qEnd, const uint8_t* addr, int alen, uint32_t ttl, IPAddress ip, uint16_t port) {
  uint8_t* r = buf;  // reuse the query buffer
  uint16_t qtype = (buf[qEnd - 4] << 8) | buf[qEnd - 3];
  r[2] = 0x80 | (r[2] & 0x79);  // QR=1, keep opcode and RD
  r[3] = 0x80;                  // RA=1, RCODE=0
  r[4] = 0; r[5] = 1;           // QDCOUNT
  r[6] = 0; r[7] = 0;
  r[8] = r[9] = r[10] = r[11] = 0;
  int n = qEnd;
  if (addr && ((qtype == 1 && alen == 4) || (qtype == 28 && alen == 16))) {
    r[7] = 1;
    const uint8_t hdr[] = {0xC0, 0x0C, 0, (uint8_t)qtype, 0, 1};
    memcpy(r + n, hdr, sizeof(hdr));
    n += sizeof(hdr);
    wr32(r + n, ttl);
    n += 4;
    r[n++] = 0;
    r[n++] = alen;
    memcpy(r + n, addr, alen);
    n += alen;
  }
  srv.beginPacket(ip, port);
  srv.write(r, n);
  srv.endPacket();
}

static void forward(int n, IPAddress ip, uint16_t port, uint64_t key, uint16_t qlen) {
  uint32_t now = millis();
  int slot = -1, oldest = 0;
  for (int i = 0; i < NPEND; i++) {
    if (!pend[i].used) { slot = i; break; }
    if ((int32_t)(pend[i].ts - pend[oldest].ts) < 0) oldest = i;
  }
  if (slot < 0) slot = oldest;
  Pending& p = pend[slot];
  p.used   = true;
  p.ip     = (uint32_t)ip;
  p.port   = port;
  p.origId = (buf[0] << 8) | buf[1];
  if (++nextId == 0) nextId = 1;
  p.newId  = nextId ^ (uint16_t)(esp_random() & 0xFF00);
  p.ts     = now;
  p.key    = key;
  p.qlen   = qlen;
  buf[0] = p.newId >> 8;
  buf[1] = p.newId & 0xFF;
  up.beginPacket(ups[upIdx], 53);
  up.write(buf, n);
  up.endPacket();
  s_fwd++;
}

bool bypassed(uint32_t ip) {
  bool r = false;
  portENTER_CRITICAL(&bmux);
  for (int i = 0; i < nbyp; i++) if (byp[i] == ip) { r = true; break; }
  portEXIT_CRITICAL(&bmux);
  return r;
}

static void handleQuery(int n, IPAddress ip, uint16_t port) {
  if (n < 12 || (buf[2] & 0x80)) return;  // not a query
  uint16_t qd = (buf[4] << 8) | buf[5];
  uint8_t  opcode = (buf[2] >> 3) & 0x0F;
  char name[256] = "";
  uint16_t qtype = 0;
  int qEnd = -1;
  if (qd >= 1) {
    int e = parseName(buf, n, 12, name, sizeof(name));
    if (e > 0 && e + 4 <= n) {
      qtype = (buf[e] << 8) | buf[e + 1];
      qEnd = e + 4;
    }
  }
  bool simple = qEnd > 0 && opcode == 0 && qd == 1 && name[0];
  uint32_t lip;
  if (simple && Local::lookup(name, &lip)) {  // local record
    St::record(name, false, (uint32_t)ip, qtype);
    uint8_t a[4] = {(uint8_t)lip, (uint8_t)(lip >> 8), (uint8_t)(lip >> 16), (uint8_t)(lip >> 24)};
    reply(qEnd, a, 4, 300, ip, port);
    return;
  }
  bool blk = simple && St::enabled && !bypassed((uint32_t)ip) && BL::isBlocked(name);
  St::record(name[0] ? name : "(root)", blk, (uint32_t)ip, qtype);
  if (blk) {
    static const uint8_t zero[16] = {0};
    reply(qEnd, zero, qtype == 28 ? 16 : 4, 60, ip, port);
    return;
  }
  uint64_t key = (simple && !strchr(name, '?')) ? keyOf(name, qtype) : 0;
  uint16_t qlen = qEnd > 0 ? qEnd - 12 : 0;
  if (key && cacheServe(key, qlen, ip, port)) return;
  forward(n, ip, port, key, qlen);
}

static void handleUpstream(int n) {
  if (n < 12) return;
  uint16_t id = (buf[0] << 8) | buf[1];
  for (int i = 0; i < NPEND; i++) {
    Pending& p = pend[i];
    if (p.used && p.newId == id) {
      buf[0] = p.origId >> 8;
      buf[1] = p.origId & 0xFF;
      srv.beginPacket(IPAddress(p.ip), p.port);
      srv.write(buf, n);
      srv.endPacket();
      p.used = false;
      failStreak = 0;
      if (p.key) cachePut(p.key, p.qlen, buf, n);
      return;
    }
  }
}

static void loopTask(void*) {
  srv.begin(53);
  up.begin(20000 + (esp_random() % 40000));
  uint32_t lastExpire = 0;
  for (;;) {
    if (flushReq) doFlush();
    bool busy = false;
    int n = srv.parsePacket();
    if (n > 0) {
      busy = true;
      int r = srv.read(buf, sizeof(buf));
      handleQuery(r, srv.remoteIP(), srv.remotePort());
    }
    n = up.parsePacket();
    if (n > 0) {
      busy = true;
      IPAddress from = up.remoteIP();
      int r = up.read(buf, sizeof(buf));
      if (from == ups[0] || from == ups[1]) handleUpstream(r);
    }
    uint32_t now = millis();
    if (now - lastExpire > 500) {
      lastExpire = now;
      for (int i = 0; i < NPEND; i++) {
        if (pend[i].used && now - pend[i].ts > 4000) {
          pend[i].used = false;
          s_to++;
          if (++failStreak >= 4) { upIdx ^= 1; failStreak = 0; }  // switch upstream
        }
      }
    }
    if (!busy) vTaskDelay(1);
  }
}

void setUpstream(const String& d1, const String& d2) {
  IPAddress a, b;
  if (!a.fromString(d1)) a.fromString(DEFAULT_DNS1);
  if (!b.fromString(d2)) b = a;
  ups[0] = a;
  ups[1] = b;
  upIdx = 0;
  flushReq = true;  // answers from the old upstream
}

void start(const String& d1, const String& d2) {
  setUpstream(d1, d2);
  if (!task) xTaskCreatePinnedToCore(loopTask, "dns", 6144, nullptr, 3, &task, 0);
}

void clearCache() {
  if (!task) return;
  flushReq = true;
  for (int i = 0; i < 100 && flushReq; i++) delay(2);
}

void setBypass(const String& csv) {
  uint32_t tmp[NBYP];
  int c = 0, start = 0;
  while (start <= (int)csv.length() && c < NBYP) {
    int e = csv.indexOf(',', start);
    if (e < 0) e = csv.length();
    String s = csv.substring(start, e);
    s.trim();
    IPAddress a;
    if (a.fromString(s)) tmp[c++] = (uint32_t)a;
    start = e + 1;
  }
  portENTER_CRITICAL(&bmux);
  memcpy(byp, tmp, sizeof(uint32_t) * c);
  nbyp = c;
  portEXIT_CRITICAL(&bmux);
}

String   upstreamStr() { return ups[upIdx].toString(); }
uint32_t forwarded() { return s_fwd; }
uint32_t timeouts() { return s_to; }
uint32_t cacheHits() { return s_hits; }
int      cacheEntries() { return s_centries; }
}  // namespace DNSP
