// DNS server on port 53: blocks (answers 0.0.0.0 / ::) or forwards to the upstream.
#include "dns/dnsproxy.h"
#include <WiFi.h>
#include <WiFiUdp.h>
#include "dns/blocklist.h"
#include "core/state.h"
#include "core/config.h"

namespace DNSP {

struct Pending {
  uint32_t ip;
  uint16_t port, origId, newId;
  uint32_t ts;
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

static void sendBlocked(int qEnd, uint16_t qtype, IPAddress ip, uint16_t port) {
  uint8_t* r = buf;  // reuse the query buffer
  r[2] = 0x80 | (r[2] & 0x79);  // QR=1, keep opcode and RD
  r[3] = 0x80;                  // RA=1, RCODE=0
  r[4] = 0; r[5] = 1;           // QDCOUNT
  r[6] = 0; r[7] = 0;
  r[8] = r[9] = r[10] = r[11] = 0;
  int n = qEnd;
  if (qtype == 1 || qtype == 28) {  // A or AAAA -> 0.0.0.0 / ::
    int rdlen = qtype == 1 ? 4 : 16;
    r[7] = 1;
    const uint8_t hdr[] = {0xC0, 0x0C, 0, (uint8_t)qtype, 0, 1, 0, 0, 0, 60, 0, (uint8_t)rdlen};
    memcpy(r + n, hdr, sizeof(hdr));
    n += sizeof(hdr);
    memset(r + n, 0, rdlen);
    n += rdlen;
  }
  srv.beginPacket(ip, port);
  srv.write(r, n);
  srv.endPacket();
}

static void forward(int n, IPAddress ip, uint16_t port) {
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
  buf[0] = p.newId >> 8;
  buf[1] = p.newId & 0xFF;
  up.beginPacket(ups[upIdx], 53);
  up.write(buf, n);
  up.endPacket();
  s_fwd++;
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
  bool blk = false;
  if (qEnd > 0 && opcode == 0 && qd == 1 && St::enabled && name[0]) blk = BL::isBlocked(name);
  St::record(name[0] ? name : "(root)", blk, (uint32_t)ip, qtype);
  if (blk) sendBlocked(qEnd, qtype, ip, port);
  else forward(n, ip, port);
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
      return;
    }
  }
}

static void loopTask(void*) {
  srv.begin(53);
  up.begin(20000 + (esp_random() % 40000));
  uint32_t lastExpire = 0;
  for (;;) {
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
}

void start(const String& d1, const String& d2) {
  setUpstream(d1, d2);
  if (!task) xTaskCreatePinnedToCore(loopTask, "dns", 6144, nullptr, 3, &task, 0);
}

String   upstreamStr() { return ups[upIdx].toString(); }
uint32_t forwarded() { return s_fwd; }
uint32_t timeouts() { return s_to; }
}  // namespace DNSP
