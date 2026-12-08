// Flash-backed blocklist: each domain becomes a 64-bit FNV-1a hash.
// 6 bits pick one of 64 "buckets" (/bl/00../bl/3f) and 32 bits are stored
// sorted in the bucket -> binary search directly on the file. ~4 bytes per domain.
#include "dns/blocklist.h"
#include <LittleFS.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <Preferences.h>
#include <algorithm>
#include <memory>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include "dns/default_lists.h"
#include "core/i18n.h"

namespace BL {

static const int      NB          = 64;
static const int      BUFE        = 32;          // entries per bucket buffer
static const char*    LISTS_PATH  = "/lists.txt";
static const char*    ALLOW_PATH  = "/allow.txt";
static const char*    DENY_PATH   = "/deny.txt";

volatile int      curList = 0, numLists = 0;
volatile uint32_t curBytes = 0, totalAdded = 0;
String            curName;
volatile bool     fsFull = false;

static SemaphoreHandle_t        mtx;
static volatile bool            s_ready    = false;
static volatile bool            s_updating = false;
static uint32_t                 s_count    = 0;
static uint32_t                 s_lastUpd  = 0;
static uint32_t                 s_bucketN[NB];
// user rules: plain domains (match the domain and its subdomains) and patterns with '*'
struct Rules { std::vector<String> dom, pat; };
static Rules                    s_allow, s_deny;
static std::vector<ListStatus>  s_status;
static ProgressCb               s_cb = nullptr;

// result cache (used only by the DNS task)
struct CacheE { uint64_t h; uint32_t gen; bool blk; };
static CacheE            s_cache[256];
static volatile uint32_t s_gen = 1;

// ---------- utilities ----------
static inline uint64_t fnv(const char* s) {
  uint64_t h = 1469598103934665603ULL;
  while (*s) { h ^= (uint8_t)*s++; h *= 1099511628211ULL; }
  return h;
}
static inline int      bucketOf(uint64_t h) { return (int)(h >> 58); }
static inline uint32_t valOf(uint64_t h)    { return (uint32_t)(h ^ (h >> 29)); }
static inline void     bpath(char* o, int b) { snprintf(o, 12, "/bl/%02x", b); }

static bool suffixMatch(const char* d, size_t ld, const char* s) {
  size_t ls = strlen(s);
  if (ls == 0 || ls > ld) return false;
  if (memcmp(d + ld - ls, s, ls) != 0) return false;
  return ld == ls || d[ld - ls - 1] == '.';
}

static String readFile(const char* p) {
  File f = LittleFS.open(p, "r");
  if (!f) return String();
  String s = f.readString();
  f.close();
  return s;
}
static bool writeFile(const char* p, const String& s) {
  File f = LittleFS.open(p, "w");
  if (!f) return false;
  f.print(s);
  f.close();
  return true;
}

// '*' matches any run of characters (ads.*, *tracker*, *.doubleclick.net)
static bool glob(const char* p, const char* s) {
  const char *star = nullptr, *ss = nullptr;
  while (*s) {
    if (*p == '*') { star = p++; ss = s; }
    else if (*p == *s) { p++; s++; }
    else if (star) { p = star + 1; s = ++ss; }
    else return false;
  }
  while (*p == '*') p++;
  return !*p;
}

static bool matches(const Rules& r, const char* d, size_t ld) {
  for (auto& a : r.dom) if (suffixMatch(d, ld, a.c_str())) return true;
  for (auto& a : r.pat) if (glob(a.c_str(), d)) return true;
  return false;
}

static String cleanRule(String l) {
  int c = l.indexOf('#');
  if (c >= 0) l = l.substring(0, c);
  l.trim();
  l.toLowerCase();
  if (l.startsWith("*.") && l.indexOf('*', 1) < 0) l = l.substring(2);  // *.ads.com = ads.com and its subdomains
  return l;
}

static void loadRules(const char* path, Rules& out) {
  String t = readFile(path);
  Rules v;
  int start = 0;
  while (start < (int)t.length()) {
    int e = t.indexOf('\n', start);
    if (e < 0) e = t.length();
    String l = cleanRule(t.substring(start, e));
    start = e + 1;
    if (!l.length()) continue;
    if (l.indexOf('*') >= 0) v.pat.push_back(l);
    else v.dom.push_back(l);
  }
  xSemaphoreTake(mtx, portMAX_DELAY);
  out.dom.swap(v.dom);
  out.pat.swap(v.pat);
  s_gen++;
  xSemaphoreGive(mtx);
}

static void scanBuckets() {
  s_count = 0;
  for (int b = 0; b < NB; b++) {
    char p[12]; bpath(p, b);
    File f = LittleFS.exists(p) ? LittleFS.open(p, "r") : File();
    s_bucketN[b] = f ? f.size() / 4 : 0;
    if (f) f.close();
    s_count += s_bucketN[b];
  }
}

// ---------- API ----------
bool begin() {
  mtx = xSemaphoreCreateMutex();
  if (!LittleFS.begin(true)) return false;
  // list built on the PC (tools/build_lists.py + pio run -t uploadfs)
  if (LittleFS.exists("/blmeta.txt")) {
    uint32_t ep = readFile("/blmeta.txt").toInt();
    Preferences pm;
    pm.begin("bl", false);
    pm.putUInt("upd", ep ? ep : 1);
    pm.putBool("dirty", false);
    pm.end();
    LittleFS.remove("/blmeta.txt");
    Serial.println("[BL] PC-built list detected");
  }
  if (!LittleFS.exists("/bl")) LittleFS.mkdir("/bl");
  if (!LittleFS.exists(LISTS_PATH)) writeFile(LISTS_PATH, DEFAULT_LISTS);
  if (!LittleFS.exists(ALLOW_PATH)) writeFile(ALLOW_PATH, DEFAULT_ALLOW);
  loadRules(ALLOW_PATH, s_allow);
  loadRules(DENY_PATH, s_deny);
  scanBuckets();
  Preferences p;
  p.begin("bl", false);
  s_lastUpd = p.getUInt("upd", 0);
  bool dirty = p.getBool("dirty", false);  // interrupted update (power loss/reset)
  p.end();
  if (dirty) { s_count = 0; memset(s_bucketN, 0, sizeof(s_bucketN)); }
  s_ready = s_count > 0;
  return true;
}

void setProgressCb(ProgressCb cb) { s_cb = cb; }
bool ready() { return s_ready; }
bool updating() { return s_updating; }
uint32_t count() { return s_count; }
uint32_t lastUpdate() { return s_lastUpd; }
const std::vector<ListStatus>& statuses() { return s_status; }
size_t fsUsed() { return LittleFS.usedBytes(); }
size_t fsTotal() { return LittleFS.totalBytes(); }

static bool inBucket(uint64_t h) {
  int b = bucketOf(h);
  uint32_t n = s_bucketN[b];
  if (!n) return false;
  uint32_t v = valOf(h);
  char p[12]; bpath(p, b);
  File f = LittleFS.open(p, "r");
  if (!f) return false;
  uint32_t lo = 0, hi = n;
  bool found = false;
  while (lo < hi) {
    uint32_t mid = (lo + hi) >> 1, x = 0;
    f.seek(mid * 4);
    if (f.read((uint8_t*)&x, 4) != 4) break;
    if (x == v) { found = true; break; }
    if (x < v) lo = mid + 1; else hi = mid;
  }
  f.close();
  return found;
}

bool isBlocked(const char* d) {
  size_t ld = strlen(d);
  if (ld == 0) return false;
  uint64_t hq = fnv(d);
  CacheE& c = s_cache[(hq ^ (hq >> 32)) & 255];
  if (c.gen == s_gen && c.h == hq) return c.blk;

  bool blk = false;
  xSemaphoreTake(mtx, portMAX_DELAY);
  uint32_t gen = s_gen;
  bool allowed = matches(s_allow, d, ld);
  if (!allowed) blk = matches(s_deny, d, ld);
  if (!allowed && !blk) {
    for (auto s : BUILTIN_BLOCK)
      if (suffixMatch(d, ld, s)) { blk = true; break; }
    if (!blk && s_ready) {
      // check the domain and all its "parents" (a.b.ads.com -> b.ads.com -> ads.com)
      const char* p = d;
      while (p && strchr(p, '.')) {
        if (inBucket(fnv(p))) { blk = true; break; }
        p = strchr(p, '.');
        if (p) p++;
      }
    }
  }
  xSemaphoreGive(mtx);
  c.h = hq; c.blk = blk; c.gen = gen;
  return blk;
}

// ---------- list building ----------
static uint32_t* s_buf = nullptr;
static uint8_t   s_bufN[NB];
static uint32_t  s_fsz[NB];
static int       s_fd[NB];          // files open during the download (written in full blocks)
static bool      s_filesOpen = false;
static int       s_half = -1;       // ESP32 allows ~50 open files: each list is read in 2 halves of 32 buckets
static size_t    s_fsBase = 0;      // flash usage outside the buckets
static uint32_t  s_flushes = 0;
static uint32_t  s_listAdded = 0;
static uint32_t  s_lastCb = 0;

static void tick(bool force = false) {
  if (s_cb && (force || millis() - s_lastCb > 150)) { s_lastCb = millis(); s_cb(); }
}

static void fpath(char* o, int b) { snprintf(o, 24, "/littlefs/bl/%02x", b); }

static void openAll() {
  for (int b = 0; b < NB; b++) {
    s_fd[b] = -1;
    if (s_half >= 0 && (b >> 5) != s_half) continue;
    char p[24]; fpath(p, b);
    s_fd[b] = ::open(p, O_WRONLY | O_CREAT | O_APPEND, 0644);
  }
  s_filesOpen = true;
}

static void closeAll() {
  for (int b = 0; b < NB; b++)
    if (s_fd[b] >= 0) { ::close(s_fd[b]); s_fd[b] = -1; }
  s_filesOpen = false;
}

static void compactBucket(int b) {
  if (!s_fsz[b]) return;
  char p[12]; bpath(p, b);
  File f = LittleFS.open(p, "r");
  if (!f) return;
  size_t sz = f.size();
  uint32_t* a = (uint32_t*)malloc(sz + 4);
  if (!a) { f.close(); Serial.printf("[BL] no RAM to compact %d (%u)\n", b, (unsigned)sz); return; }
  size_t n = f.read((uint8_t*)a, sz) / 4;
  f.close();
  std::sort(a, a + n);
  n = std::unique(a, a + n) - a;
  f = LittleFS.open(p, "w");
  if (f) { f.write((uint8_t*)a, n * 4); f.close(); }
  free(a);
  s_fsz[b] = n * 4;
}

// own estimate (usedBytes() does not see data not yet synced)
static size_t estUsed() {
  size_t u = s_fsBase + NB * 512;
  for (int b = 0; b < NB; b++) u += ((s_fsz[b] + 4095) / 4096) * 4096;
  return u;
}
static bool spaceLow(size_t margin) { return LittleFS.totalBytes() < estUsed() + margin; }

static void compactAllMidway() {
  String prev = curName;
  curName = T("compacting...", "compactando...");
  tick(true);
  bool was = s_filesOpen;
  closeAll();
  for (int b = 0; b < NB; b++) { compactBucket(b); tick(); }
  if (spaceLow(160 * 1024)) fsFull = true;
  if (was && !fsFull) openAll();
  curName = prev;
}

static void flushBucket(int b) {
  if (!s_bufN[b]) return;
  size_t len = s_bufN[b] * 4;
  s_bufN[b] = 0;
  if (fsFull) return;
  const uint8_t* data = (const uint8_t*)(s_buf + b * BUFE);
  bool ok = false;
  if (s_fd[b] >= 0) {
    ok = ::write(s_fd[b], data, len) == (ssize_t)len;
  } else {  // slow fallback: open/close
    char p[12]; bpath(p, b);
    File f = LittleFS.open(p, "a");
    if (f) { ok = f.write(data, len) == len; f.close(); }
  }
  if (ok) s_fsz[b] += len;
  if (!ok) Serial.printf("[BL] failed writing bucket %d (fd=%d errno=%d)\n", b, s_fd[b], errno);
  if (!ok || (++s_flushes % 16 == 0 && spaceLow(96 * 1024))) compactAllMidway();
}

static void flushAll() { for (int b = 0; b < NB; b++) flushBucket(b); }

static void addDomain(const char* d) {
  uint64_t h = fnv(d);
  int b = bucketOf(h);
  if (s_half >= 0 && (b >> 5) != s_half) return;
  s_buf[b * BUFE + s_bufN[b]++] = valOf(h);
  s_listAdded++;
  totalAdded++;
  if (s_bufN[b] == BUFE) flushBucket(b);
}

static bool ipLike(const char* s) {
  if (!*s) return false;
  for (; *s; s++)
    if (!(isdigit((uint8_t)*s) || *s == '.' || *s == ':' || (*s >= 'a' && *s <= 'f') || (*s >= 'A' && *s <= 'F') || *s == '%'))
      return false;
  return true;
}

static void addValid(char* d) {
  for (char* c = d; *c; c++) *c = tolower((uint8_t)*c);
  if (d[0] == '*' && d[1] == '.') d += 2;
  while (*d == '.') d++;
  size_t l = strlen(d);
  while (l && d[l - 1] == '.') d[--l] = 0;
  if (l < 3 || l > 253) return;
  bool dot = false, alpha = false;
  for (size_t i = 0; i < l; i++) {
    char c = d[i];
    if (c == '.') dot = true;
    else if ((c >= 'a' && c <= 'z') || c == '-' || c == '_') alpha = true;
    else if (!(c >= '0' && c <= '9')) return;  // invalid character
  }
  if (!dot || !alpha) return;  // no dot, or a bare IP
  if (!strcmp(d, "localhost.localdomain") || !strcmp(d, "local.host")) return;
  addDomain(d);
}

static void processLine(char* s) {
  while (*s == ' ' || *s == '\t') s++;
  if (!*s || *s == '#' || *s == '!' || *s == '[' || *s == '@' || *s == '/') return;
  char* c = strchr(s, '#');
  if (c) *c = 0;
  if (s[0] == '|' && s[1] == '|') {  // adblock format ||domain^
    s += 2;
    char* e = strchr(s, '^');
    if (!e) return;
    if (e[1] && e[1] != '\r' && e[1] != ' ') return;  // rule with options: not plain DNS
    *e = 0;
    addValid(s);
    return;
  }
  char* sv = nullptr;
  char* t1 = strtok_r(s, " \t\r", &sv);
  if (!t1) return;
  char* t2 = strtok_r(nullptr, " \t\r", &sv);
  if (!t2) { addValid(t1); return; }
  if (!ipLike(t1)) return;
  while (t2) { addValid(t2); t2 = strtok_r(nullptr, " \t\r", &sv); }
}

static int fetchList(const String& url) {
  std::unique_ptr<WiFiClientSecure> sec(new WiFiClientSecure);
  WiFiClient plain;
  sec->setInsecure();
  HTTPClient http;
  http.useHTTP10(true);  // avoid chunked encoding
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setTimeout(20000);
  http.setConnectTimeout(15000);
  http.setUserAgent("Mozilla/5.0 (Sinkling; ESP32)");
  bool ok = url.startsWith("https://") ? http.begin(*sec, url) : http.begin(plain, url);
  if (!ok) return -1;
  int code = http.GET();
  if (code != 200) { http.end(); return code; }
  openAll();
  WiFiClient* st = http.getStreamPtr();
  int remaining = http.getSize();
  static char    line[320];
  static uint8_t chunk[1460];
  int  ll = 0;
  bool over = false;
  uint32_t last = millis();
  while (remaining != 0 && !fsFull) {
    size_t a = st->available();
    if (!a) {
      if (!st->connected() || millis() - last > 20000) break;
      delay(2);
      tick();
      continue;
    }
    int r = st->read(chunk, std::min(a, sizeof(chunk)));
    if (r <= 0) continue;
    last = millis();
    curBytes += r;
    if (remaining > 0) remaining -= r;
    for (int i = 0; i < r; i++) {
      char ch = (char)chunk[i];
      if (ch == '\n') {
        if (!over) { line[ll] = 0; processLine(line); }
        ll = 0; over = false;
      } else if (!over) {
        if (ll < (int)sizeof(line) - 1) line[ll++] = ch; else over = true;
      }
    }
    tick();
  }
  if (ll && !over) { line[ll] = 0; processLine(line); }
  flushAll();
  closeAll();
  http.end();
  return 200;
}

static std::vector<String> parseUrls() {
  std::vector<String> v;
  String t = readFile(LISTS_PATH);
  int start = 0;
  while (start < (int)t.length()) {
    int e = t.indexOf('\n', start);
    if (e < 0) e = t.length();
    String l = t.substring(start, e);
    start = e + 1;
    l.trim();
    if (l.startsWith("http://") || l.startsWith("https://")) v.push_back(l);
  }
  return v;
}

static String shortName(const String& u) {
  int s = u.indexOf("://");
  String h = u.substring(s + 3);
  int sl = h.indexOf('/');
  String host = sl > 0 ? h.substring(0, sl) : h;
  int ls = u.lastIndexOf('/');
  String file = u.substring(ls + 1);
  if (file.length() == 0 || file.length() > 28) file = "";
  if (host.startsWith("raw.githubusercontent.com")) {
    int a = h.indexOf('/'), b2 = h.indexOf('/', a + 1);
    host = h.substring(a + 1, b2);  // GitHub user
  }
  return file.length() ? host + "/" + file : host;
}

bool update() {
  if (s_updating) return false;
  s_updating = true;
  fsFull = false;
  curList = 0; curBytes = 0; totalAdded = 0;
  std::vector<String> urls = parseUrls();
  numLists = urls.size();

  xSemaphoreTake(mtx, portMAX_DELAY);
  s_ready = false;
  s_gen++;
  xSemaphoreGive(mtx);

  curName = T("cleaning up...", "limpando...");
  tick(true);
  for (int b = 0; b < NB; b++) {
    char p[12]; bpath(p, b);
    if (LittleFS.exists(p)) LittleFS.remove(p);
    s_fsz[b] = 0;
    s_fd[b] = -1;
    s_bufN[b] = 0;
    s_bucketN[b] = 0;
  }
  if (!LittleFS.exists("/bl")) LittleFS.mkdir("/bl");
  s_fsBase = LittleFS.usedBytes();
  { Preferences pd; pd.begin("bl", false); pd.putBool("dirty", true); pd.end(); }

  s_buf = (uint32_t*)malloc(NB * BUFE * 4);
  if (!s_buf) { s_updating = false; return false; }

  for (auto d : BUILTIN_BLOCK) { char tmp[64]; strlcpy(tmp, d, sizeof(tmp)); addValid(tmp); }

  s_status.clear();
  for (size_t i = 0; i < urls.size(); i++) {
    curList = i + 1;
    curName = shortName(urls[i]);
    curBytes = 0;
    s_listAdded = 0;
    tick(true);
    int code = -2;
    for (int half = 0; half < 2 && !fsFull; half++) {
      s_half = half;
      curBytes = 0;
      code = fetchList(urls[i]);
      if (code != 200) { delay(500); code = fetchList(urls[i]); }  // 1 retry
      if (code != 200) break;
    }
    s_half = -1;
    s_status.push_back({urls[i], (int32_t)s_listAdded, (int16_t)code});
      Serial.printf("[BL] %s -> %d (%u domains) heap=%u fs~%u\n", urls[i].c_str(), code, s_listAdded, ESP.getFreeHeap(), (unsigned)estUsed());
  }

  curName = T("organizing...", "organizando...");
  tick(true);
  closeAll();
  flushAll();
  for (int b = 0; b < NB; b++) { compactBucket(b); tick(); }
  free(s_buf);
  s_buf = nullptr;

  scanBuckets();
  time_t now = time(nullptr);
  s_lastUpd = now > 1700000000 ? (uint32_t)now : 1;
  Preferences p;
  p.begin("bl", false);
  p.putUInt("upd", s_lastUpd);
  p.putBool("dirty", false);
  p.end();

  xSemaphoreTake(mtx, portMAX_DELAY);
  s_ready = s_count > 0;
  s_gen++;
  xSemaphoreGive(mtx);
  s_updating = false;
  Serial.printf("[BL] done: %u unique domains, fs %u/%u\n", s_count, (unsigned)fsUsed(), (unsigned)fsTotal());
  return true;
}

void fixTime() {
  time_t now = time(nullptr);
  if (s_lastUpd == 1 && now > 1700000000) {
    s_lastUpd = (uint32_t)now;
    Preferences p;
    p.begin("bl", false);
    p.putUInt("upd", s_lastUpd);
    p.end();
  }
}

int listCount() { return parseUrls().size(); }

String listsText() { return readFile(LISTS_PATH); }
bool saveLists(const String& t) { return writeFile(LISTS_PATH, t); }
String allowText() { return readFile(ALLOW_PATH); }
bool saveAllow(const String& t) {
  bool ok = writeFile(ALLOW_PATH, t);
  loadRules(ALLOW_PATH, s_allow);
  return ok;
}
String denyText() { return readFile(DENY_PATH); }
bool saveDeny(const String& t) {
  bool ok = writeFile(DENY_PATH, t);
  loadRules(DENY_PATH, s_deny);
  return ok;
}

// removes the lines equal to rule (ignoring comments, case and spaces)
static String withoutRule(const String& t, const String& rule) {
  String out;
  int start = 0;
  while (start < (int)t.length()) {
    int e = t.indexOf('\n', start);
    if (e < 0) e = t.length();
    String l = t.substring(start, e);
    start = e + 1;
    if (cleanRule(l) != rule) out += l + "\n";
  }
  return out;
}

bool addRule(bool allow, const String& domain) {
  String r = cleanRule(domain);
  if (r.length() < 2 || r.length() > 120 || r.indexOf(' ') >= 0) return false;
  String mine = allow ? allowText() : denyText(), other = allow ? denyText() : allowText();
  String o2 = withoutRule(other, r);
  if (o2 != other) { if (allow) saveDeny(o2); else saveAllow(o2); }
  mine = withoutRule(mine, r);
  if (mine.length() && !mine.endsWith("\n")) mine += "\n";
  mine += r + "\n";
  return allow ? saveAllow(mine) : saveDeny(mine);
}

int ruleCount(bool allow) {
  const Rules& r = allow ? s_allow : s_deny;
  return r.dom.size() + r.pat.size();
}
}  // namespace BL
