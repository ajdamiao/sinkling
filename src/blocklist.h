#pragma once
#include <Arduino.h>
#include <vector>

namespace BL {

struct ListStatus {
  String   url;
  int32_t  domains;  // dominios lidos dessa lista
  int16_t  code;     // HTTP code, -1 erro conexao, -2 pulada (flash cheio)
};

typedef void (*ProgressCb)();

bool     begin();
void     setProgressCb(ProgressCb cb);

// Thread-safe (chamado pela task de DNS)
bool     isBlocked(const char* domain);

bool     ready();
bool     updating();
uint32_t count();
uint32_t lastUpdate();     // epoch da ultima atualizacao (0 = nunca)
bool     update();          // bloqueante: baixa todas as listas
void     fixTime();         // corrige data da ultima atualizacao quando o NTP sincroniza

// progresso da atualizacao
extern volatile int      curList, numLists;
extern volatile uint32_t curBytes, totalAdded;
extern String            curName;
extern volatile bool     fsFull;
const std::vector<ListStatus>& statuses();

int      listCount();
String   listsText();
bool     saveLists(const String& t);
String   allowText();
bool     saveAllow(const String& t);
size_t   fsUsed();
size_t   fsTotal();
}  // namespace BL
