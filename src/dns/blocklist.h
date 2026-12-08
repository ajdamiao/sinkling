#pragma once
#include <Arduino.h>
#include <vector>

namespace BL {

struct ListStatus {
  String   url;
  int32_t  domains;  // domains read from this list
  int16_t  code;     // HTTP code, -1 connection error, -2 skipped (flash full)
};

typedef void (*ProgressCb)();

bool     begin();
void     setProgressCb(ProgressCb cb);

// Thread-safe (called from the DNS task)
bool     isBlocked(const char* domain);

bool     ready();
bool     updating();
uint32_t count();
uint32_t lastUpdate();     // epoch of the last update (0 = never)
bool     update();          // blocking: downloads all lists
void     fixTime();         // fixes the last-update date once NTP syncs

// update progress
extern volatile int      curList, numLists;
extern volatile uint32_t curBytes, totalAdded;
extern String            curName;
extern volatile bool     fsFull;
const std::vector<ListStatus>& statuses();

int      listCount();
String   listsText();
bool     saveLists(const String& t);
// user rules: one per line, "ads.com" (and its subdomains) or a pattern with '*' ("*tracker*")
String   allowText();
bool     saveAllow(const String& t);
String   denyText();
bool     saveDeny(const String& t);
bool     addUserRule(bool allow, const String& domain);  // adds to one list, removes from the other
bool     isAllowed(const char* domain);                // on the allowlist (thread-safe)
int      ruleCount(bool allow);
size_t   fsUsed();
size_t   fsTotal();
}  // namespace BL
