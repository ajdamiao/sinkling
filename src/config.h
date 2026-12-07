#pragma once

// Nome da rede criada para configuracao (captive portal)
#define AP_SSID        "Sinkling"
// Nome na rede: http://sinkling.local
#define HOSTNAME       "sinkling"

// DNS upstream padrao (pode ser trocado no painel web)
#define DEFAULT_DNS1   "1.1.1.1"
#define DEFAULT_DNS2   "8.8.8.8"

// Fuso horario (Brasil / Brasilia)
#define TZ_INFO        "<-03>3"

// Atualiza as listas no proprio M5 a cada N dias (0 = desligado).
// Recomendado: montar no PC com tools/build_lists.py (cabe mais e e muito mais rapido).
#define AUTO_UPDATE_DAYS 0

// Se ficar no modo configuracao com rede salva e ninguem conectar, tenta de novo apos (ms)
#define PORTAL_RETRY_MS (5UL * 60UL * 1000UL)
