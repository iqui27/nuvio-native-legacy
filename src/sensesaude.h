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

// O que dizer do conjunto. Vale para o palco (D8-09/10/19/20) e para a Dock.
// Sem internet vem primeiro: nada foi medido agora, entao nem "tudo certo" nem
// "fora do ar" seria verdade.
typedef enum {
  SENSE_SAUDE_SIT_OFFLINE = 0,
  SENSE_SAUDE_SIT_VAZIO,         // nenhum servico em uso
  SENSE_SAUDE_SIT_PROBLEMAS,
  SENSE_SAUDE_SIT_TUDO_CERTO,
  SENSE_SAUDE_SIT_SEM_MEDIDAS,   // ligados, mas nenhum foi medido ainda
  SENSE_SAUDE_SIT_PARCIAL        // os medidos vao bem, falta medir outros
} SenseSaudeSituacao;

typedef struct {
  int total, ok, fora, lento;    // so os servicos em uso
  int iFora, iLento;             // o primeiro de cada, ou -1
} SenseSaudeConta;

// Um servico isolado conta como fora, menos quando quem caiu foi a internet.
static inline int sensesaude_linha_fora(const SenseSaudeLinha *l) {
  return l->estado != SENSE_SAUDE_OFFLINE && (l->estado == SENSE_SAUDE_FORA || l->quarentena);
}

static inline SenseSaudeSituacao sensesaude_situacao(const SenseSaudeLinha *l, int n, int offline,
                                                     SenseSaudeConta *c) {
  SenseSaudeConta k = { 0, 0, 0, 0, -1, -1 };
  for (int i = 0; i < n; i++) {
    if (l[i].estado == SENSE_SAUDE_DESLIGADO || l[i].estado == SENSE_SAUDE_NAO_CONFIGURADO) continue;
    k.total++;
    if (l[i].estado == SENSE_SAUDE_OFFLINE) offline = 1;
    else if (sensesaude_linha_fora(&l[i])) { k.fora++; if (k.iFora < 0) k.iFora = i; }
    else if (l[i].estado == SENSE_SAUDE_LENTO) { k.lento++; if (k.iLento < 0) k.iLento = i; }
    else if (l[i].estado == SENSE_SAUDE_OK) k.ok++;
  }
  if (c) *c = k;
  if (offline) return SENSE_SAUDE_SIT_OFFLINE;
  if (k.total == 0) return SENSE_SAUDE_SIT_VAZIO;
  if (k.fora + k.lento > 0) return SENSE_SAUDE_SIT_PROBLEMAS;
  if (k.ok == k.total) return SENSE_SAUDE_SIT_TUDO_CERTO;
  return k.ok == 0 ? SENSE_SAUDE_SIT_SEM_MEDIDAS : SENSE_SAUDE_SIT_PARCIAL;
}

unsigned sensesaude_prazo_ref_ms(void);
int      sensesaude_listar(SenseSaudeLinha *out, int max, unsigned *revisao);
int      sensesaude_retomar_addon(const char *chave);
#ifdef NV_SHOT_HOOKS
void     sensesaude_shot_linhas(const SenseSaudeLinha *l, int n);
#endif

#endif
