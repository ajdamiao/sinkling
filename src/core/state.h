#pragma once
#include <Arduino.h>

#define LOG_N 40

struct LogEntry {
  char     d[60];
  uint32_t ip;
  uint32_t t;      // millis()
  uint16_t type;
  uint8_t  blk;
};

#define TOP_N 48
#define HOURS 24

#define DAYS 30
#define CLIENTS_N 32

struct ClientStat {
  uint32_t ip, q, b;
};

// last 30 days, saved to flash (NVS) with the totals
struct Daily {
  uint32_t key;        // day number of the newest slot (days since 1970, local time)
  uint32_t q[DAYS], b[DAYS];
};

struct TopEntry {
  char     d[48];
  uint32_t n;
};

namespace St {
extern volatile bool     enabled;
extern volatile uint32_t sessQ, sessB;   // since boot
extern uint32_t          baseQ, baseB;   // running total saved in NVS
extern volatile bool     clientSeen;     // a query from another device has arrived
extern volatile uint32_t ownIp;

void record(const char* d, bool blk, uint32_t ip, uint16_t type);
void lastBlocked(char* out, size_t n);
// copies the log (newest first). onlyBlocked keeps only blocked entries.
int  snapshot(LogEntry* out, int max, bool onlyBlocked);
// last 24h by hour (oldest -> current)
void hourly(uint32_t* q, uint32_t* b);
// most blocked (sorted, highest first)
int  topBlocked(TopEntry* out, int max);
// devices that sent the most queries since boot (sorted, highest first)
int  topClients(ClientStat* out, int max);
// last 30 days (oldest -> today); false while the clock is not set
bool daily(uint32_t* q, uint32_t* b);
void getDaily(Daily& out);
void setDaily(const Daily& in);
}
