#pragma once
#include <Arduino.h>

// Nome dos aparelhos da rede: manual (salvo no flash) ou automatico (mDNS / NetBIOS).
namespace Names {
void   begin();
void   loop();                                    // descobre nomes aos poucos (chamar no loop)
String get(uint32_t ip);                          // "" se desconhecido
bool   isManual(uint32_t ip);
void   setManual(uint32_t ip, const String& name);  // nome vazio = volta ao automatico
}
