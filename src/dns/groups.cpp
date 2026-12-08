#include "dns/groups.h"
#include <LittleFS.h>
#include <time.h>
#include "dns/rules.h"

namespace Groups {

struct Group {
  std::vector<Member> members;
  int16_t from = -1, to = -1;  // minutes since midnight; -1 = all day
  Rules   rules;
};

static const char*        PATH = "/groups.txt";
static std::vector<Group> groups;
static SemaphoreHandle_t  mtx = nullptr;
static int                nowMin = -1;     // local time in minutes, -1 = clock not set
static uint32_t           nowAt = 0;

static int parseHm(const String& s) {
  int h, m;
  if (sscanf(s.c_str(), "%d:%d", &h, &m) != 2 || h < 0 || h > 23 || m < 0 || m > 59) return -1;
  return h * 60 + m;
}

static void load(const String& t) {
  std::vector<Group> v;
  int start = 0;
  while (start < (int)t.length()) {
    int e = t.indexOf('\n', start);
    if (e < 0) e = t.length();
    String l = t.substring(start, e);
    start = e + 1;
    l.trim();
    if (l.startsWith("[") && l.endsWith("]")) { v.emplace_back(); continue; }
    if (v.empty()) continue;
    Group& g = v.back();
    if (l.startsWith("members=")) g.members = parseMembers(l.substring(8));
    else if (l.startsWith("time=")) {
      int dash = l.indexOf('-', 5);
      if (dash > 0) { g.from = parseHm(l.substring(5, dash)); g.to = parseHm(l.substring(dash + 1)); }
      if (g.from < 0 || g.to < 0) g.from = g.to = -1;
    } else addRule(g.rules, l);
  }
  xSemaphoreTake(mtx, portMAX_DELAY);
  groups.swap(v);
  xSemaphoreGive(mtx);
}

void begin() {
  if (!mtx) mtx = xSemaphoreCreateMutex();
  load(text());
}

String text() {
  File f = LittleFS.open(PATH, "r");
  if (!f) return String();
  String s = f.readString();
  f.close();
  return s;
}

bool save(const String& t) {
  File f = LittleFS.open(PATH, "w");
  if (!f) return false;
  f.print(t);
  f.close();
  load(t);
  return true;
}

int count() {
  xSemaphoreTake(mtx, portMAX_DELAY);
  int c = groups.size();
  xSemaphoreGive(mtx);
  return c;
}

static int minutesNow() {  // cached: localtime is slow
  uint32_t ms = millis();
  if (nowAt && ms - nowAt < 10000) return nowMin;
  nowAt = ms;
  time_t t = time(nullptr);
  if (t < 1700000000) return nowMin = -1;
  struct tm tm;
  localtime_r(&t, &tm);
  return nowMin = tm.tm_hour * 60 + tm.tm_min;
}

static bool active(const Group& g) {
  if (g.from < 0) return true;
  int m = minutesNow();
  if (m < 0) return false;  // no clock yet: scheduled rules wait
  if (g.from <= g.to) return m >= g.from && m < g.to;
  return m >= g.from || m < g.to;  // crosses midnight (22:00-07:00)
}

bool blocks(const char* d, uint32_t ip, const uint8_t* mac) {
  if (!mtx) return false;
  size_t ld = strlen(d);
  bool blk = false;
  xSemaphoreTake(mtx, portMAX_DELAY);
  for (auto& g : groups) {
    if (g.rules.empty()) continue;
    bool member = false;
    for (auto& m : g.members) if (m.matches(ip, mac)) { member = true; break; }
    if (member && active(g) && rulesMatch(g.rules, d, ld)) { blk = true; break; }
  }
  xSemaphoreGive(mtx);
  return blk;
}

}  // namespace Groups
