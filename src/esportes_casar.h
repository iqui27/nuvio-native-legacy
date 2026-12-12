// ESPORTE CASADO COM O CANAL, a parte que fala com o guia.
//
// LEMBRETE DE JOGO: ate aqui o lembrete de um jogo (ficha do jogo, time ou jogo
// seguido) vencia como aviso curto, sem acao — a pessoa ainda tinha de achar o
// canal. Agora, nos minutos antes do apito, o app procura nos canais da pessoa
// quem transmite (grade + emissora da agenda, regra em esportes_canal.h) e o
// lembrete vira o cartao "começa agora no <canal>" com Assistir.
//
// Sem canal certo, tudo fica como era (aviso curto). Desliga em Esportes >
// Ajustes > "Jogo no canal certo" (por perfil, ligado de fabrica).
#ifndef NV_ESPORTES_CASAR_H
#define NV_ESPORTES_CASAR_H
#include "esportes.h"
#include "lembrete.h"
#include <stddef.h>
#include <time.h>

int  espcasar_ligado(void);
int  espcasar_definir(int ligado);   // 1 = gravou
// Fio de desenho, por quadro. Custa nada sem lembrete de jogo a menos de
// ESPCASAR_ANTES_S do inicio; com um, varre os canais em fatias de 2 ms.
#define ESPCASAR_ANTES_S 300
#define ESPCASAR_REVER_MS 60000u
#define ESPCASAR_REVER_MAX 4
void espcasar_passo(time_t agora);
// O canal achado para este lembrete: 1 e preenche id/nome/base, ou 0.
int  espcasar_canal(const Lembrete *l, char *id, size_t nId, char *nome, size_t nNome,
                    char *base, size_t nBase);

// Normalized channel binding persisted per team/league in the active profile.
// Pass participante >= 0 to bind only that team, or -1 to bind participants + league.
// Pass canalNome == NULL or "" to clear stored bindings for that event.
int  espcasar_preferir_canal(const EspEvento *ev, int participante,
                             const char *canalId, const char *canalNome);
int  espcasar_canal_preferido(const EspEvento *ev, char *norm, size_t nNorm,
                              char *id, size_t nId, char *nome, size_t nNome);
// Resolve the bound normalized channel against current live guide channels even
// across provider renames (e.g. "ESPN 4K HD" -> "ESPN 4K [BR]").
int  espcasar_resolver_canal_preferido(const EspEvento *ev,
                                       char *id, size_t nId,
                                       char *nome, size_t nNome,
                                       char *base, size_t nBase);
#endif
