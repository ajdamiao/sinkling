#include "dns/local.h"
#include <LittleFS.h>
#include <vector>

namespace Local {

struct Rec { String name; uint32_t ip; };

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
    if (ip.fromString(a)) a = b;          // "ip name"
    else if (!ip.fromString(b)) continue;  // "name ip"
    a.toLowerCase();
    while (a.endsWith(".")) a.remove(a.length() - 1);
    if (a.length()) v.push_back({a, (uint32_t)ip});
  }
  xSemaphoreTake(mtx, portMAX_DELAY);
  recs.swap(v);
  xSemaphoreGive(mtx);
}

void begin() {
  if (!mtx) mtx = xSemaphoreCreateMutex();
  load(text());
}

bool lookup(const char* name, uint32_t* ip) {
  if (!mtx) return false;
  bool found = false;
  xSemaphoreTake(mtx, portMAX_DELAY);
  for (auto& r : recs)
    if (r.name == name) { *ip = r.ip; found = true; break; }
  xSemaphoreGive(mtx);
  return found;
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
