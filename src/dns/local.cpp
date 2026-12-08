#include "dns/local.h"
#include <LittleFS.h>
#include <vector>

namespace Local {

struct Rec { String name; uint32_t ip; String target; };  // target set = alias

static const char*       PATH = "/local.txt";
static std::vector<Rec>  recs;
static SemaphoreHandle_t mtx = nullptr;

static void load(const String& t) {
  std::vector<Rec> v;
  int start = 0;
  while (start < (int)t.length()) {
    int e = t.indexOf('\n', start);
    if (e < 0) e = t.length();
    String l = t.substring(start, e);
    start = e + 1;
    int c = l.indexOf('#');
    if (c >= 0) l = l.substring(0, c);
    l.trim();
    l.replace('\t', ' ');
    int sp = l.indexOf(' ');
    if (sp < 0) continue;
    String a = l.substring(0, sp), b = l.substring(sp + 1);
    b.trim();
    IPAddress ip;
    String target;
    if (ip.fromString(a)) a = b;           // "ip name"
    else if (!ip.fromString(b)) target = b;  // "alias target"
    a.toLowerCase();
    target.toLowerCase();
    while (a.endsWith(".")) a.remove(a.length() - 1);
    while (target.endsWith(".")) target.remove(target.length() - 1);
    if (a.length()) v.push_back({a, target.length() ? 0u : (uint32_t)ip, target});
  }
  xSemaphoreTake(mtx, portMAX_DELAY);
  recs.swap(v);
  xSemaphoreGive(mtx);
}

void begin() {
  if (!mtx) mtx = xSemaphoreCreateMutex();
  load(text());
}

bool lookup(const char* name, uint32_t* ip, char* target, size_t targetLen) {
  if (!mtx) return false;
  bool found = false;
  target[0] = 0;
  xSemaphoreTake(mtx, portMAX_DELAY);
  String want = name;
  for (int hop = 0; hop < 4 && !found; hop++) {  // follows aliases (at most 4)
    const Rec* hit = nullptr;
    for (auto& r : recs) if (r.name == want) { hit = &r; break; }
    if (!hit) break;
    if (hit->target.length()) {
      want = hit->target;
      strlcpy(target, hit->target.c_str(), targetLen);
    } else {
      *ip = hit->ip;
      found = true;
    }
  }
  xSemaphoreGive(mtx);
  return found;  // aliases to names that are not local are ignored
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
  int n = recs.size();
  xSemaphoreGive(mtx);
  return n;
}

}  // namespace Local
