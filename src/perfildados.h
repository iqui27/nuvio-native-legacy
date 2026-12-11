// Snapshot independente de UI para Perfil e Stats. Produtores (Trakt, Simkl)
// preenchem esta estrutura em workers; perfil.c apenas guarda e desenha.
#ifndef NV_PERFILDADOS_H
#define NV_PERFILDADOS_H

#include "arteurl.h"
#include <stdint.h>

// QUATRO, e nao oito e seis. A tela nao rola mais: cabem quatro cards de
// destaque e quatro pastilhas de genero, e buscar mais do que se desenha so
// produz campo morto no snapshot.
#define PERFIL_MAX_GENEROS    4
#define PERFIL_MAX_DESTAQUES  4
#define PERFIL_MAX_DIAS       42
#define PERFIL_MAX_CORES      48
#define PERFIL_MAX_PARCEIROS  4
#define PERFIL_MAX_SONOS      4

typedef struct {
  char nome[40];
  int  quantidade;
  uint32_t cor;              // 0xRRGGBB; zero usa a paleta da tela
} PerfilGenero;

typedef struct {
  char id[64];               // imdb/trakt/slug, devolvido sem interpretacao
  char titulo[128];
  char detalhe[96];          // ex.: "T2E3 · Solo" ou "Filme"
  char poster[NV_ARTE_URL_MAX];
  char backdrop[768];
  int  plays;
  int  minutos;
} PerfilDestaque;

typedef struct PerfilDados {
  char nome[96];
  char usuario[64];
  char avatar[768];
  char periodo[48];          // ex.: "SETEMBRO 2026"

  int minutos;
  int plays;
  int filmes;
  int episodios;

  int streakAtual;
  // streakAnterior FOI REMOVIDO: era declarado, zerado por memset e nunca lido
  // nem escrito por ninguem — nem pelo produtor (trakt.c), nem pela tela.
  int diasAtivosMes;
  int diasAtivosAno;
  int primeiroDiaSemana;     // 0=domingo..6=sabado
  int nDias;
  int diaHoje;               // 1-based day in this snapshot month; 0 when unknown.
  unsigned short atividade[PERFIL_MAX_DIAS];

  int nGeneros;
  PerfilGenero generos[PERFIL_MAX_GENEROS];
  int nDestaques;
  PerfilDestaque destaques[PERFIL_MAX_DESTAQUES];
  // Zero e o padrao seguro para produtores antigos. O snapshot mensal nao
  // comprova cobertura anual nem uma sequencia que cruza a virada do mes.
  int parcial;
  int anoCompleto;
  int streakCompleto;
  char aviso[160];
  int ano;
  int mes;
  int destaquesRecentes;
  int temDataAprox;
  long long ultimaSync;
} PerfilDados;

typedef struct {
  uint32_t cor;              // 0xRRGGBB extraida pela corviva
  char id[64];
  char titulo[128];
  long long quando;
} PerfilCor;

typedef struct {
  int perfil;                // indice de perfil do Nuvio (1..4)
  char nome[96];
  int sessoes;
} PerfilParceiro;

typedef struct {
  char id[64];
  char titulo[128];
  int t;
  int e;
  int dormiuSeg;
  int durSeg;
  long long quando;
} PerfilSono;

typedef struct {
  int ano;
  int mes;
  int relogio[7][24];
  int relogioFilmes[7][24];
  int relogioSeries[7][24];
  int picoDia;               // 0=domingo..6=sabado; -1 se vazio
  int picoHora;              // 0..23; -1 se vazio
  int picoSessoes;
  int nCores;
  PerfilCor cores[PERFIL_MAX_CORES];
  int nParceiros;
  PerfilParceiro parceiros[PERFIL_MAX_PARCEIROS];
  int sonosMes;
  int nSonos;
  PerfilSono sonos[PERFIL_MAX_SONOS];
} PerfilSobre;

typedef struct {
  int dia;
  int mes;
  int nTitulos;
  char resumo[160];
  int totalMinutos;
} PerfilDiaAtivo;

#endif
