// NUVIO SENSE — leitura unificada de saude de add-ons e debrids (Lote A).
// Modulo puro: zero SDL, zero I/O bloqueante por quadro, zero logs sensiveis.
#ifndef NV_SENSESAUDE_H
#define NV_SENSESAUDE_H

#include <stddef.h>

#define SENSE_SAUDE_CHAVE_N 32

typedef enum {
  SENSE_SAUDE_ADDON = 0,
  SENSE_SAUDE_DEBRID = 1
} SenseSaudeOrigem;

typedef enum {
  SENSE_SAUDE_OK = 0,
  SENSE_SAUDE_LENTO,
  SENSE_SAUDE_FORA,
  SENSE_SAUDE_SEM_MEDIDA,
  SENSE_SAUDE_DESLIGADO,
  SENSE_SAUDE_NAO_CONFIGURADO,
  SENSE_SAUDE_OFFLINE
} SenseSaudeEstado;

typedef struct {
  SenseSaudeOrigem origem;
  int              servicoDebrid;
  char             chave[SENSE_SAUDE_CHAVE_N];
  char             nome[64];
  SenseSaudeEstado estado;
  unsigned         medianaMs;
  int              amostras;
  int              respostas;
  int              quarentena;
  unsigned         restamS;
} SenseSaudeLinha;

unsigned sensesaude_prazo_ref_ms(void);
int      sensesaude_listar(SenseSaudeLinha *out, int max, unsigned *revisao);
int      sensesaude_retomar_addon(const char *chave);
#ifdef NV_SHOT_HOOKS
void     sensesaude_shot_linhas(const SenseSaudeLinha *l, int n);
#endif

#endif
