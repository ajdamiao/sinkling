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

struct TopEntry {
  char     d[48];
  uint32_t n;
};

namespace St {
extern volatile bool     enabled;
extern volatile uint32_t sessQ, sessB;   // desde o boot
extern uint32_t          baseQ, baseB;   // acumulado salvo na NVS
extern volatile bool     clientSeen;     // alguma consulta de outro aparelho chegou
extern volatile uint32_t ownIp;

void record(const char* d, bool blk, uint32_t ip, uint16_t type);
void lastBlocked(char* out, size_t n);
// copia o log (mais recente primeiro). onlyBlocked filtra bloqueados.
int  snapshot(LogEntry* out, int max, bool onlyBlocked);
// ultimas 24h por hora (mais antiga -> atual)
void hourly(uint32_t* q, uint32_t* b);
// mais bloqueados (ordenado, maior primeiro)
int  topBlocked(TopEntry* out, int max);
}
