// Descobre o nome dos aparelhos que fazem consultas:
//  - mDNS reverso (PTR x.x.x.x.in-addr.arpa) enviado direto ao aparelho: Mac, iPhone, Linux, impressoras
//  - NetBIOS node status (porta 137): Windows
//  - nomes manuais definidos no painel, salvos em /names.txt
#include "names.h"
#include <WiFi.h>
#include <WiFiUdp.h>
#include <LittleFS.h>
#include "state.h"

namespace Names {

struct Entry {
  uint32_t ip;
  char     name[32];
  uint8_t  src;      // 0 = desconhecido, 1 = automatico, 2 = manual
  uint32_t tried;    // millis da ultima tentativa automatica
  uint8_t  q;        // qualidade do nome automatico: 1 = NetBIOS, 2 = mDNS (preferido)
};

static const int    MAXE = 48;
static const char*  PATH = "/names.txt";
static Entry        tab[MAXE];
static int          n = 0;
static WiFiUDP      mdns, nb;
static bool         sockOk = false;
static int          pending = -1;      // entrada sendo resolvida agora
static uint32_t     pendingAt = 0;
static uint32_t     lastScan = 0;

static Entry* find(uint32_t ip) {
  for (int i = 0; i < n; i++) if (tab[i].ip == ip) return &tab[i];
  return nullptr;
}
static Entry* add(uint32_t ip) {
  Entry* e = find(ip);
  if (e) return e;
  if (n < MAXE) e = &tab[n++];
  else {  // tabela cheia: reaproveita a automatica mais antiga
    e = nullptr;
    for (int i = 0; i < n; i++) if (tab[i].src != 2 && (!e || tab[i].tried < e->tried)) e = &tab[i];
    if (!e) return nullptr;
  }
  memset(e, 0, sizeof(*e));
  e->ip = ip;
  return e;
}

static void save() {
  File f = LittleFS.open(PATH, "w");
  if (!f) return;
  for (int i = 0; i < n; i++)
    if (tab[i].src == 2) f.printf("%s=%s\n", IPAddress(tab[i].ip).toString().c_str(), tab[i].name);
  f.close();
}

void begin() {
  File f = LittleFS.open(PATH, "r");
  if (f) {
    while (f.available()) {
      String l = f.readStringUntil('\n');
      int eq = l.indexOf('=');
      IPAddress a;
      if (eq < 0 || !a.fromString(l.substring(0, eq))) continue;
      Entry* e = add((uint32_t)a);
      if (!e) break;
      strlcpy(e->name, l.substring(eq + 1).c_str(), sizeof(e->name));
      e->src = 2;
    }
    f.close();
  }
  sockOk = mdns.begin(40000 + (esp_random() % 10000)) && nb.begin(50000 + (esp_random() % 10000));
}

String get(uint32_t ip) {
  if (ip == (uint32_t)WiFi.localIP()) return "Sinkling";
  Entry* e = find(ip);
  if (e && e->src) return e->name;
  if (ip == (uint32_t)WiFi.gatewayIP()) return "Roteador";
  return "";
}

bool isManual(uint32_t ip) {
  Entry* e = find(ip);
  return e && e->src == 2;
}

void setManual(uint32_t ip, const String& name) {
  Entry* e = add(ip);
  if (!e) return;
  String s = name;
  s.trim();
  s.replace("=", "-");
  s.replace("\n", " ");
  if (s.length()) {
    strlcpy(e->name, s.c_str(), sizeof(e->name));
    e->src = 2;
  } else {
    e->name[0] = 0;
    e->src = 0;
    e->tried = 0;  // tenta descobrir de novo
  }
  save();
}

// ---------- descoberta automatica ----------
static int readName(const uint8_t* p, int len, int off, char* out, int outLen, int depth = 0) {
  int o = 0, end = -1;
  while (off < len && depth < 8) {
    uint8_t l = p[off];
    if (l == 0) { if (end < 0) end = off + 1; break; }
    if ((l & 0xC0) == 0xC0) {
      if (off + 1 >= len) return -1;
      if (end < 0) end = off + 2;
      off = ((l & 0x3F) << 8) | p[off + 1];
      depth++;
      continue;
    }
    off++;
    if (off + l > len) return -1;
    if (o && o < outLen - 1) out[o++] = '.';
    for (int i = 0; i < l && o < outLen - 1; i++) out[o++] = p[off + i];
    off += l;
  }
  out[o] = 0;
  return end;
}

static void sendMdns(uint32_t ip) {
  IPAddress a(ip);
  char q[64];
  snprintf(q, sizeof(q), "%d.%d.%d.%d.in-addr.arpa", a[3], a[2], a[1], a[0]);
  uint8_t pkt[96] = {0x12, 0x34, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0};
  int o = 12;
  const char* s = q;
  while (*s) {
    const char* dot = strchr(s, '.');
    int l = dot ? dot - s : strlen(s);
    pkt[o++] = l;
    memcpy(pkt + o, s, l);
    o += l;
    s += l + (dot ? 1 : 0);
  }
  pkt[o++] = 0;
  pkt[o++] = 0; pkt[o++] = 12;      // PTR
  pkt[o++] = 0x80; pkt[o++] = 1;    // IN, pede resposta unicast
  mdns.beginPacket(a, 5353);
  mdns.write(pkt, o);
  mdns.endPacket();
}

static void sendNetbios(uint32_t ip) {
  uint8_t pkt[50] = {0x56, 0x78, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0x20, 'C', 'K'};
  for (int i = 15; i < 45; i++) pkt[i] = 'A';
  pkt[45] = 0;
  pkt[46] = 0; pkt[47] = 0x21;  // NBSTAT
  pkt[48] = 0; pkt[49] = 1;
  nb.beginPacket(IPAddress(ip), 137);
  nb.write(pkt, sizeof(pkt));
  nb.endPacket();
}

static void setAuto(uint32_t ip, const char* name, uint8_t q) {
  Entry* e = find(ip);
  if (!e || e->src == 2 || !name[0]) return;
  if (e->src == 1 && e->q > q) return;  // ja tem um nome melhor
  strlcpy(e->name, name, sizeof(e->name));
  e->src = 1;
  e->q = q;
}

static void readReplies() {
  static uint8_t buf[512];
  int len = mdns.parsePacket();
  if (len > 0) {
    uint32_t from = (uint32_t)mdns.remoteIP();
    len = mdns.read(buf, sizeof(buf));
    uint16_t qd = (buf[4] << 8) | buf[5], an = (buf[6] << 8) | buf[7];
    int off = 12;
    char tmp[128];
    for (int i = 0; i < qd && off > 0; i++) { off = readName(buf, len, off, tmp, sizeof(tmp)); if (off > 0) off += 4; }
    for (int i = 0; i < an && off > 0 && off + 10 <= len; i++) {
      off = readName(buf, len, off, tmp, sizeof(tmp));
      if (off < 0 || off + 10 > len) break;
      uint16_t type = (buf[off] << 8) | buf[off + 1];
      uint16_t rdl = (buf[off + 8] << 8) | buf[off + 9];
      off += 10;
      if (type == 12) {
        char host[128];
        if (readName(buf, len, off, host, sizeof(host)) > 0) {
          char* dot = strstr(host, ".local");
          if (dot) *dot = 0;
          setAuto(from, host, 2);
          break;
        }
      }
      off += rdl;
    }
  }
  len = nb.parsePacket();
  if (len > 0) {
    uint32_t from = (uint32_t)nb.remoteIP();
    len = nb.read(buf, sizeof(buf));
    if (len > 57) {
      int cnt = buf[56];
      for (int i = 0; i < cnt && 57 + i * 18 + 18 <= len; i++) {
        const uint8_t* e = buf + 57 + i * 18;
        bool group = e[16] & 0x80;
        if (e[15] == 0x00 && !group) {
          char name[16];
          memcpy(name, e, 15);
          name[15] = 0;
          for (int k = 14; k >= 0 && name[k] == ' '; k--) name[k] = 0;
          setAuto(from, name, 1);
          break;
        }
      }
    }
  }
}

void loop() {
  if (!sockOk || !WiFi.isConnected()) return;
  readReplies();
  uint32_t now = millis();
  // registra aparelhos novos vistos no log
  if (now - lastScan > 3000) {
    lastScan = now;
    static LogEntry e[LOG_N];
    int c = St::snapshot(e, LOG_N, false);
    for (int i = 0; i < c; i++)
      if (e[i].ip != (uint32_t)WiFi.localIP() && !find(e[i].ip)) add(e[i].ip);
  }
  // uma descoberta por vez, 1,5 s de espera cada
  if (pending >= 0 && now - pendingAt < 1500) return;
  pending = -1;
  for (int i = 0; i < n; i++) {
    Entry& t = tab[i];
    if (t.src) continue;
    if (t.tried && now - t.tried < 10UL * 60UL * 1000UL) continue;  // tenta de novo a cada 10 min
    if (t.ip == (uint32_t)WiFi.gatewayIP()) continue;
    t.tried = now ? now : 1;
    pending = i;
    pendingAt = now;
    sendMdns(t.ip);
    sendNetbios(t.ip);
    break;
  }
}
}  // namespace Names
