#pragma once
#include <Arduino.h>

// Nulo: o mascote do Sinkling. Nome, nivel e humor.
namespace Pet {

enum Mood : uint8_t { FELIZ, COMENDO, RAJADA, TEDIO, DORMINDO, PAUSADO, SEMWIFI, RECORDE };

void   begin();
bool   needsBirth();                 // primeiro launch: ainda nao nasceu
void   reset();                      // apaga nome e "nascido": o ovo choca de novo no proximo boot
void   wipe();                       // reset + estilo padrao + nivel e contagem do zero
uint32_t eaten();                    // anuncios comidos desde que este mascote nasceu
String hatch();                      // sorteia o nome, salva e marca como nascido
const String& name();
bool   setName(const String& n);     // false se o nome ficar vazio depois de limpo
String randomName();                 // um nome sorteado (uma palavra, sem numeros)
uint32_t combos();

// estilo (corpo) do mascote: 12 modelos, desenhados em ui.cpp
static const uint8_t MODELS = 12;
uint8_t model();
void    setModel(uint8_t m);

// nivel pelo total de bloqueados
int         level(uint32_t total, float* frac = nullptr);
const char* levelName(int lv);

// humor atual (chamar a cada desenho)
void   update();
Mood   mood();
const char* moodId(Mood m);
String line();                       // fala do balao
}  // namespace Pet
