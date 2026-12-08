#include "net/arp.h"
#include <lwip/etharp.h>
#include <lwip/priv/tcpip_priv.h>

namespace Arp {

struct Entry { uint32_t ip; uint8_t mac[6]; uint32_t seen; };

static const int    N = 48;
static Entry        tab[N];
static int          n = 0;
static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
static uint32_t     lastPoll = 0;

struct Snap { struct tcpip_api_call_data call; uint32_t ip[ARP_TABLE_SIZE]; uint8_t mac[ARP_TABLE_SIZE][6]; int count; };

// runs inside the lwIP thread (the ARP table is not thread-safe)
static err_t readTable(struct tcpip_api_call_data* c) {
  Snap* s = (Snap*)c;
  s->count = 0;
  for (size_t i = 0; i < ARP_TABLE_SIZE; i++) {
    ip4_addr_t* ip;
    struct netif* nif;
    struct eth_addr* eth;
    if (etharp_get_entry(i, &ip, &nif, &eth)) {
      s->ip[s->count] = ip->addr;
      memcpy(s->mac[s->count], eth->addr, 6);
      s->count++;
    }
  }
  return ERR_OK;
}

static void remember(uint32_t ip, const uint8_t* mac) {
  uint32_t now = millis();
  portENTER_CRITICAL(&mux);
  int slot = -1, oldest = 0;
  for (int i = 0; i < n; i++) {
    if (tab[i].ip == ip) { slot = i; break; }
    if (tab[i].seen < tab[oldest].seen) oldest = i;
  }
  if (slot < 0) slot = n < N ? n++ : oldest;
  tab[slot].ip = ip;
  memcpy(tab[slot].mac, mac, 6);
  tab[slot].seen = now;
  portEXIT_CRITICAL(&mux);
}

void loop() {
  if (millis() - lastPoll < 3000) return;
  lastPoll = millis();
  static Snap s;
  if (tcpip_api_call(readTable, &s.call) != ERR_OK) return;
  for (int i = 0; i < s.count; i++) remember(s.ip[i], s.mac[i]);
}

bool macOf(uint32_t ip, uint8_t* mac) {
  bool ok = false;
  portENTER_CRITICAL(&mux);
  for (int i = 0; i < n; i++)
    if (tab[i].ip == ip) { memcpy(mac, tab[i].mac, 6); ok = true; break; }
  portEXIT_CRITICAL(&mux);
  return ok;
}

String macStr(uint32_t ip) {
  uint8_t m[6];
  if (!macOf(ip, m)) return String();
  char b[18];
  sprintf(b, "%02x:%02x:%02x:%02x:%02x:%02x", m[0], m[1], m[2], m[3], m[4], m[5]);
  return String(b);
}

}  // namespace Arp
