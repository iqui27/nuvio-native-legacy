// NUVIO SENSE — SESSAO MULTI-PERFIL NO SOFA E NOITE EM FAMILIA (Onda 3 Lote C).
//
// Estado apenas em RAM (sessao, mascara de participantes e flag familia).
// Nunca abre arquivos de perfis bloqueados/nao confirmados, descarta o
// modelo completo logo apos projetar dimensoes agregadas e reavalia em
// bloqueio, troca de conta ou saida.
#ifndef NV_SENSESOFA_H
#define NV_SENSESOFA_H

#include <stddef.h>
#include <stdint.h>
#include "sensepolitica.h"

typedef struct {
  uint64_t sessao;
  unsigned participantes; // bit (indice - 1) para ContaPerfil.indice 1..8
  int      familia;
} SenseSofa;

typedef enum {
  SOFA_PART_LIVRE = 0,
  SOFA_PART_OK,
  SOFA_PART_PROTEGIDO,
  SOFA_PART_INFANTIL,
  SOFA_PART_SEM_GOSTO,
  SOFA_PART_INDISPONIVEL
} SenseSofaPartEstado;

int                 sensesofa_definir(uint64_t sessao, unsigned participantes, int familia);
int                 sensesofa_ativo(void);
int                 sensesofa_familia_ativa(void);
int                 sensesofa_tem_combinacao(void);
int                 sensesofa_obter(SenseSofa *out);
int                 sensesofa_carregando(void);
SenseSofaPartEstado sensesofa_participante_estado(int indice);
int                 sensesofa_explicacao(char *dst, size_t cap);
void                sensesofa_politica_copiar(SensePoliticaSnap *snap);
void                sensesofa_reavaliar(void);
void                sensesofa_encerrar(void);

// Ganchos deterministicos para testes (sem rede, com trilha de abertura).
void sensesofa_teste_sincrono(int on);
void sensesofa_teste_ao_abrir(void (*fn)(int indice, const char *caminho));

#endif
