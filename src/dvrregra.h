// GRAVAR SEMPRE (Fluxo 05, D-16 a D-18, D-22 e D-24): a regra guarda um time, um
// campeonato ou uma serie, e este modulo cria sozinho os agendamentos que faltam a
// cada mudanca da agenda e da grade. Quem grava continua sendo dvr.h.
//
// SERIE: olha a grade do canal da regra, pelo titulo sem temporada e episodio.
// "So novos" nao repete o episodio que ja entrou (titulo e descricao; sem descricao,
// uma vez por dia). TIME e CAMPEONATO: olha os jogos da agenda e procura na grade o
// canal que transmite; sem canal ainda, tenta de novo ate a hora do jogo.
//
// Por perfil. Remover a regra tira os agendamentos dela e NAO apaga o que ja gravou.
// O limite de quantas guardar so apaga gravacao feita por aquela regra.
#ifndef NV_DVRREGRA_H
#define NV_DVRREGRA_H
#include "dvr.h"
#include "esportes.h"
#include <SDL2/SDL.h>
#include <time.h>

enum { DVRR_SERIE, DVRR_TIME, DVRR_LIGA };
#define DVRR_MAX 24
typedef struct {
  int tipo;
  char alvo[180];      // SERIE: canalId; TIME: modalidade|liga|time; LIGA: modalidade|liga
  char titulo[160];    // SERIE: titulo base; TIME e LIGA: o nome mostrado
  char logo[400];      // escudo ou marca, para a tela
  int todas;           // SERIE: 1 = com reprises
  int guardar;         // 0 = todas
  int antes, depois;   // folga, em minutos
} DvrRegra;

int  dvrregra_n(void);
const DvrRegra *dvrregra_item(int i);
int  dvrregra_achar(int tipo, const char *alvo, const char *titulo);   // -1 = nao ha
int  dvrregra_salvar(const DvrRegra *r);                              // cria ou troca; 1 = gravou
int  dvrregra_remover(int i);
void dvrregra_passo(Uint32 agora);                                    // por quadro; faz uma fatia
// As gravacoes desta regra, da mais nova para a mais velha.
int  dvrregra_gravacoes(int i, DvrGravacao *out, int max);
// O proximo agendamento dela. 0 = nenhum.
int  dvrregra_proximo(int i, DvrAgendamento *out);
// Quantos programas da grade a regra pegaria nos proximos dias, sem agendar nada.
typedef struct { time_t ini, fim; char titulo[160], canal[128]; } DvrRegraVez;
int  dvrregra_prever_serie(const char *canalId, const char *titulo, int todas, DvrRegraVez *out, int max);
// Quantas transmissoes a conta deste canal aceita ao mesmo tempo. 0 = nao se sabe.
int  dvrregra_conexoes(const char *canalId);
// 1 = gravar este trecho passaria do limite da conta; `out` = a gravacao que ja ocupa a hora (D-19).
int  dvrregra_choque(const char *canalId, time_t ini, time_t fim, DvrAgendamento *out);
void dvrregra_alvo_time(const EspEvento *e, int p, char *out, size_t n);
void dvrregra_alvo_liga(const EspEvento *e, char *out, size_t n);

// Regras puras (tests/dvrregra.c).
void dvrregra_titulo_base(const char *titulo, char *out, size_t n);
unsigned dvrregra_episodio(const char *titulo, const char *desc, time_t ini);
#endif
