// DNS server on port 53: answers local names, blocks (0.0.0.0 / ::), serves from the cache
// or forwards to the upstream.
#include "dns/dnsproxy.h"
#include <WiFi.h>
#include <WiFiUdp.h>
#include "dns/blocklist.h"
#include "dns/local.h"
#include "dns/groups.h"
#include "dns/rules.h"
#include "net/arp.h"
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
  bool     inspect;  // check the answer's CNAMEs against the blocklist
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

// reads a possibly compressed name (for CNAME targets)
static bool readName(const uint8_t* p, int n, int off, char* out, int outLen) {
  int o = 0, jumps = 0;
  while (off < n) {
    uint8_t l = p[off];
    if (l == 0) { if (o) o--; out[o] = 0; return true; }
    if ((l & 0xC0) == 0xC0) {
      if (off + 1 >= n || ++jumps > 10) return false;
      off = ((l & 0x3F) << 8) | p[off + 1];
      continue;
    }
    if (l & 0xC0 || off + 1 + l > n || o + l + 2 > outLen) return false;
    for (int i = 0; i < l; i++) out[o++] = tolower(p[off + 1 + i]);
    out[o++] = '.';
    off += l + 1;
  }
  return false;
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

// ---------- requests ----------
struct Query {
  char     name[256];
  uint16_t qtype;
  int      qEnd;     // end of the question section
  bool     simple;   // one ordinary question: can be answered, blocked or cached
};

static bool parseQuery(const uint8_t* b, int n, Query& q) {
  q.name[0] = 0;
  q.qtype = 0;
  q.qEnd = -1;
  q.simple = false;
  if (n < 12) return false;
  uint16_t qd = (b[4] << 8) | b[5];
  uint8_t  opcode = (b[2] >> 3) & 0x0F;
  if (qd >= 1) {
    int e = parseName(b, n, 12, q.name, sizeof(q.name));
    if (e > 0 && e + 4 <= n) {
      q.qtype = (b[e] << 8) | b[e + 1];
      q.qEnd = e + 4;
    }
  }
  q.simple = q.qEnd > 0 && opcode == 0 && qd == 1 && q.name[0];
  return true;
}

// Canary domains, as Pi-hole does: NXDOMAIN tells Firefox to keep its encrypted DNS off
// and Apple devices to turn iCloud Private Relay off, so their lookups stay with Sinkling.
static bool isCanary(const char* d) {
  return !strcmp(d, "use-application-dns.net") || !strcmp(d, "mask.icloud.com") || !strcmp(d, "mask-h2.icloud.com");
}

// ---------- rate limit (like Pi-hole: protects against a device flooding the DNS) ----------
struct Rate { uint32_t ip, start; uint16_t n; };
static const int     NRATE = 24;
static Rate          rates[NRATE];
static volatile uint32_t s_refused = 0;
static portMUX_TYPE  rmux = portMUX_INITIALIZER_UNLOCKED;

static bool overLimit(uint32_t ip) {
  if (ip == St::ownIp || RATE_LIMIT == 0) return false;
  uint32_t now = millis();
  bool over = false;
  portENTER_CRITICAL(&rmux);
  int slot = -1, oldest = 0;
  for (int i = 0; i < NRATE; i++) {
    if (rates[i].ip == ip) { slot = i; break; }
    if ((int32_t)(rates[i].start - rates[oldest].start) < 0) oldest = i;
  }
  if (slot < 0) { slot = oldest; rates[slot] = {ip, now, 0}; }
  Rate& r = rates[slot];
  if (now - r.start >= 60000) { r.start = now; r.n = 0; }
  if (r.n < 65535) r.n++;
  over = r.n > RATE_LIMIT;
  portEXIT_CRITICAL(&rmux);
  return over;
}

// ---------- devices without filtering ----------
static std::vector<Member> bypassList;
static SemaphoreHandle_t   bmtx = nullptr;

static bool isBypassed(uint32_t ip, const uint8_t* mac) {
  if (!bmtx) return false;
  bool r = false;
  xSemaphoreTake(bmtx, portMAX_DELAY);
  for (auto& m : bypassList) if (m.matches(ip, mac)) { r = true; break; }
  xSemaphoreGive(bmtx);
  return r;
}

// ---------- answers ----------
enum Act : uint8_t { A_FORWARD, A_BLOCK, A_NXDOMAIN, A_LOCAL, A_REFUSE };

static volatile uint32_t s_local = 0;
static volatile uint32_t s_upc[2] = {0, 0};

static int putName(uint8_t* r, int n, int cap, const char* name) {  // "a.b" -> 1a1b0
  const char* p = name;
  while (*p) {
    const char* dot = strchr(p, '.');
    int l = dot ? dot - p : strlen(p);
    if (l == 0 || l > 63 || n + l + 2 > cap) return -1;
    r[n++] = l;
    memcpy(r + n, p, l);
    n += l;
    p += l + (dot ? 1 : 0);
  }
  r[n++] = 0;
  return n;
}

// Rewrites the request in r (capacity cap) into a direct answer and returns its length.
static int buildReply(uint8_t* r, int cap, const Query& q, Act act, uint32_t lip, const char* alias) {
  static const uint8_t ZERO[16] = {0};
  uint8_t rcode = act == A_NXDOMAIN ? 3 : act == A_REFUSE ? 5 : 0;
  r[2] = 0x80 | (r[2] & 0x79);  // QR=1, keep opcode and RD
  r[3] = 0x80 | rcode;          // RA=1
  r[4] = 0; r[5] = q.qEnd > 0 ? 1 : 0;
  r[6] = r[7] = r[8] = r[9] = r[10] = r[11] = 0;
  int n = q.qEnd > 0 ? q.qEnd : 12;
  if (act != A_BLOCK && act != A_LOCAL) return n;
  int ans = 0, nameAt = 12;  // the A/AAAA record's owner name (the question, or the alias target)
  if (act == A_LOCAL && alias && alias[0]) {  // CNAME first
    const uint8_t h[] = {0xC0, 0x0C, 0, 5, 0, 1, 0, 0, 1, 0x2C};  // TTL 300
    if (n + 12 > cap) return n;
    memcpy(r + n, h, sizeof(h));
    n += sizeof(h);
    int lenAt = n;
    n += 2;
    nameAt = n;
    int e = putName(r, n, cap, alias);
    if (e < 0) return q.qEnd;
    r[lenAt] = (e - n) >> 8;
    r[lenAt + 1] = (e - n) & 0xFF;
    n = e;
    ans++;
  }
  const uint8_t* addr = nullptr;
  int alen = 0;
  uint8_t la[4] = {(uint8_t)lip, (uint8_t)(lip >> 8), (uint8_t)(lip >> 16), (uint8_t)(lip >> 24)};
  if (act == A_BLOCK && (q.qtype == 1 || q.qtype == 28)) { addr = ZERO; alen = q.qtype == 1 ? 4 : 16; }
  if (act == A_LOCAL && q.qtype == 1) { addr = la; alen = 4; }
  if (addr && n + 12 + alen <= cap) {
    uint32_t ttl = act == A_BLOCK ? 60 : 300;
    const uint8_t h[] = {(uint8_t)(0xC0 | (nameAt >> 8)), (uint8_t)nameAt, 0, (uint8_t)q.qtype, 0, 1,
                         (uint8_t)(ttl >> 24), (uint8_t)(ttl >> 16), (uint8_t)(ttl >> 8), (uint8_t)ttl, 0, (uint8_t)alen};
    memcpy(r + n, h, sizeof(h));
    n += sizeof(h);
    memcpy(r + n, addr, alen);
    n += alen;
    ans++;
  }
  r[7] = ans;
  return n;
}

// Decides what to do with a request (shared by UDP and TCP) and records it in the stats.
static Act decide(const Query& q, uint32_t ip, uint32_t* lip, char* alias, size_t aliasLen, bool* inspect) {
  *inspect = false;
  if (!q.simple) {
    St::record(q.name[0] ? q.name : "(root)", Q_OK, ip, q.qtype);
    return A_FORWARD;
  }
  if (overLimit(ip)) {
    s_refused++;
    St::record(q.name, Q_REFUSED, ip, q.qtype);
    return A_REFUSE;
  }
  if (Local::lookup(q.name, lip, alias, aliasLen)) {
    s_local++;
    St::record(q.name, Q_LOCAL, ip, q.qtype);
    return A_LOCAL;
  }
  if (isCanary(q.name)) {
    St::record(q.name, Q_BLOCKED, ip, q.qtype);
    return A_NXDOMAIN;
  }
  uint8_t mac[6];
  bool hasMac = Arp::macOf(ip, mac);
  bool filter = St::enabled && !isBypassed(ip, hasMac ? mac : nullptr);
  bool blk = filter && (BL::isBlocked(q.name) || (Groups::count() && !BL::isAllowed(q.name) && Groups::blocks(q.name, ip, hasMac ? mac : nullptr)));
  St::record(q.name, blk ? Q_BLOCKED : Q_OK, ip, q.qtype);
  if (blk) return A_BLOCK;
  *inspect = filter;
  return A_FORWARD;
}

// CNAME inspection (like Pi-hole): true if the answer goes through a blocked domain,
// e.g. metrics.site.com -> site.tracker-cdn.com
static bool cnameBlocked(const uint8_t* r, int n) {
  if (!CNAME_INSPECTION) return false;
  int qd = (r[4] << 8) | r[5], an = (r[6] << 8) | r[7];
  int off = 12;
  for (int i = 0; i < qd; i++) {
    off = skipName(r, n, off);
    if (off < 0 || off + 4 > n) return false;
    off += 4;
  }
  for (int i = 0; i < an; i++) {
    off = skipName(r, n, off);
    if (off < 0 || off + 10 > n) return false;
    uint16_t type = (r[off] << 8) | r[off + 1];
    uint16_t rdl = (r[off + 8] << 8) | r[off + 9];
    off += 10;
    if (off + rdl > n) return false;
    if (type == 5) {
      char target[256];
      if (readName(r, n, off, target, sizeof(target)) && target[0] && BL::isBlocked(target)) return true;
    }
    off += rdl;
  }
  return false;
}

static void forward(int n, IPAddress ip, uint16_t port, uint64_t key, uint16_t qlen, bool inspect) {
  uint32_t now = millis();
  int slot = -1, oldest = 0;
  for (int i = 0; i < NPEND; i++) {
    if (!pend[i].used) { slot = i; break; }
    if ((int32_t)(pend[i].ts - pend[oldest].ts) < 0) oldest = i;
  }
  if (slot < 0) slot = oldest;
  Pending& p = pend[slot];
  p.used    = true;
  p.ip      = (uint32_t)ip;
  p.port    = port;
  p.origId  = (buf[0] << 8) | buf[1];
  if (++nextId == 0) nextId = 1;
  p.newId   = nextId ^ (uint16_t)(esp_random() & 0xFF00);
  p.ts      = now;
  p.key     = key;
  p.qlen    = qlen;
  p.inspect = inspect;
  buf[0] = p.newId >> 8;
  buf[1] = p.newId & 0xFF;
  int u = upIdx;
  up.beginPacket(ups[u], 53);
  up.write(buf, n);
  up.endPacket();
  s_upc[u]++;
  s_fwd++;
}

static void handleQuery(int n, IPAddress ip, uint16_t port) {
  if (n < 12 || (buf[2] & 0x80)) return;  // not a query
  static Query q;
  parseQuery(buf, n, q);
  uint32_t lip = 0;
  char alias[128];
  bool inspect;
  Act act = decide(q, (uint32_t)ip, &lip, alias, sizeof(alias), &inspect);
  if (act != A_FORWARD) {
    int len = buildReply(buf, sizeof(buf), q, act, lip, alias);
    srv.beginPacket(ip, port);
    srv.write(buf, len);
    srv.endPacket();
    return;
  }
  uint64_t key = (q.simple && !strchr(q.name, '?')) ? keyOf(q.name, q.qtype) : 0;
  uint16_t qlen = q.qEnd > 0 ? q.qEnd - 12 : 0;
  if (key && cacheServe(key, qlen, ip, port)) return;
  forward(n, ip, port, key, qlen, inspect);
}

static void handleUpstream(int n) {
  if (n < 12) return;
  uint16_t id = (buf[0] << 8) | buf[1];
  for (int i = 0; i < NPEND; i++) {
    Pending& p = pend[i];
    if (p.used && p.newId == id) {
      buf[0] = p.origId >> 8;
      buf[1] = p.origId & 0xFF;
      p.used = false;
      failStreak = 0;
      if (p.inspect && cnameBlocked(buf, n)) {
        static Query q;
        parseQuery(buf, n, q);
        St::cnameBlocked(q.name, p.ip);
        n = buildReply(buf, sizeof(buf), q, A_BLOCK, 0, nullptr);
      } else if (p.key) {
        cachePut(p.key, p.qlen, buf, n);
      }
      srv.beginPacket(IPAddress(p.ip), p.port);
      srv.write(buf, n);
      srv.endPacket();
      return;
    }
  }
}

// ---------- DNS over TCP (answers too big for UDP, and clients that only use TCP) ----------
static WiFiServer tcpSrv(53);
static uint8_t    tbuf[4096];

static bool readFull(WiFiClient& c, uint8_t* d, int len, uint32_t timeout) {
  uint32_t t0 = millis();
  int got = 0;
  while (got < len) {
    if (millis() - t0 > timeout || !c.connected()) return false;
    int a = c.available();
    if (a <= 0) { vTaskDelay(2); continue; }
    got += c.read(d + got, len - got);
  }
  return true;
}

static void tcpWrite(WiFiClient& c, const uint8_t* d, int len) {
  uint8_t l[2] = {(uint8_t)(len >> 8), (uint8_t)len};
  c.write(l, 2);
  c.write(d, len);
}

static void tcpHandle(WiFiClient& c) {
  uint8_t l[2];
  for (int round = 0; round < 8; round++) {  // a client may send several queries on one connection
    if (!readFull(c, l, 2, round ? 3000 : 2000)) return;
    int len = (l[0] << 8) | l[1];
    if (len < 12 || len > (int)sizeof(tbuf)) return;
    if (!readFull(c, tbuf, len, 2000)) return;
    static Query q;
    parseQuery(tbuf, len, q);
    uint32_t lip = 0;
    char alias[128];
    bool inspect;
    Act act = decide(q, (uint32_t)c.remoteIP(), &lip, alias, sizeof(alias), &inspect);
    if (act != A_FORWARD) {
      tcpWrite(c, tbuf, buildReply(tbuf, sizeof(tbuf), q, act, lip, alias));
      continue;
    }
    WiFiClient u;
    int ui = upIdx;
    if (!u.connect(ups[ui], 53, 2500)) return;
    s_upc[ui]++;
    s_fwd++;
    tcpWrite(u, tbuf, len);
    if (!readFull(u, l, 2, 4000)) return;
    int rl = (l[0] << 8) | l[1];
    if (rl < 12 || rl > (int)sizeof(tbuf) || !readFull(u, tbuf, rl, 4000)) return;
    u.stop();
    if (inspect && cnameBlocked(tbuf, rl)) {
      parseQuery(tbuf, rl, q);
      St::cnameBlocked(q.name, (uint32_t)c.remoteIP());
      rl = buildReply(tbuf, sizeof(tbuf), q, A_BLOCK, 0, nullptr);
    }
    tcpWrite(c, tbuf, rl);
  }
}

static void tcpTask(void*) {
  tcpSrv.begin();
  for (;;) {
    WiFiClient c = tcpSrv.available();
    if (c) {
      c.setNoDelay(true);
      tcpHandle(c);
      c.stop();
    } else {
      vTaskDelay(20);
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
  if (!bmtx) bmtx = xSemaphoreCreateMutex();
  if (!task) {
    xTaskCreatePinnedToCore(loopTask, "dns", 6144, nullptr, 3, &task, 0);
    xTaskCreatePinnedToCore(tcpTask, "dnstcp", 5120, nullptr, 2, nullptr, 0);
  }
}

void clearCache() {
  if (!task) return;
  flushReq = true;
  for (int i = 0; i < 100 && flushReq; i++) delay(2);
}

void setBypass(const String& csv) {
  std::vector<Member> v = parseMembers(csv);
  if (!bmtx) bmtx = xSemaphoreCreateMutex();
  xSemaphoreTake(bmtx, portMAX_DELAY);
  bypassList.swap(v);
  xSemaphoreGive(bmtx);
}

bool bypassed(uint32_t ip) {
  uint8_t mac[6];
  bool hasMac = Arp::macOf(ip, mac);
  return isBypassed(ip, hasMac ? mac : nullptr);
}

String   upstreamStr() { return ups[upIdx].toString(); }
uint32_t forwarded() { return s_fwd; }
uint32_t timeouts() { return s_to; }
uint32_t cacheHits() { return s_hits; }
int      cacheEntries() { return s_centries; }
uint32_t localAnswers() { return s_local; }
uint32_t refused() { return s_refused; }
uint32_t upstreamCount(int i) { return s_upc[i & 1]; }
String   upstreamName(int i) { return ups[i & 1].toString(); }
}  // namespace DNSP
