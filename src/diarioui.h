// DIARIO VISUAL ("Revista do Mes") — interface publica (Bloco 09, Onda 1).
#ifndef NV_DIARIOUI_H
#define NV_DIARIOUI_H
#include <SDL2/SDL.h>
#include <stddef.h>

void diarioui_abrir(void);
void diarioui_fechar(void);
int  diarioui_aberto(void);
int  diarioui_cobre_ilha(void);
void diarioui_evento(const SDL_Event *e);
void diarioui_atualizar(float dt, Uint32 agora);
void diarioui_desenhar(Uint32 agora);
// A Pergunta S-05 compõe a ação de origem acima do véu até o marco de foco.
void diarioui_desenhar_foco_trava(void);
int  diarioui_quer_sair(void);
int  diarioui_pediu_relogio(void);
int  diarioui_pediu_titulo(char *id, size_t tam, char *tipo);
int  diarioui_pediu_retomar(char *id, size_t tam, int *t, int *e, int *seg, int *dur);
int  diarioui_pediu_sync(void);
void diarioui_abrir_mes(int ano, int mes);
// T-01 (Fluxo 07): o hub desenha o morph porta -> pagina e pede aqui SO o conteudo
// da pagina (sem fundo/moldura), com alfa; `entrada_pronta` pula o fade proprio.
void diarioui_desenhar_conteudo(float alfa);
void diarioui_entrada_pronta(void);
// Retém a página, sem input, da chamada de Voltar ao término do T-01.
void diarioui_t01_reter(int reter);
int  diarioui_pediu_login(void);
const char *diarioui_foco_chave(void);
int  diarioui_teste_sync_foco(void);
int  diarioui_teste_sync_disponivel(void);

#ifdef NV_DIARIOUI_TEST
void diarioui_teste_abrir_dias(void);
void diarioui_teste_abrir_nota(void);
void diarioui_teste_abrir_acoes(void);
void diarioui_teste_abrir_sync(void);
void diarioui_teste_sync_offline(int offline, long long ultima);
void diarioui_teste_sync_sim(int temOverride, int ativo, const char *traktMsg,
                             int traktErr, int traktSync, const char *simklMsg,
                             int simklErr, int simklSync, int cofreErr, int cofreSync, int pend);
void diarioui_teste_sync_sim_ex(int temOverride, int disponivel, int ligado,
                                const char *traktMsg, int traktAtivo, int traktErr, int traktSync,
                                const char *simklMsg, int simklAtivo, int simklErr, int simklSync,
                                int cofreErr, int cofreSync, int pend);
float diarioui_teste_folha_anim(void);
int diarioui_teste_pagina_visivel(float *grade, float *editorial);
int diarioui_teste_n(void);
int diarioui_teste_zona(int *foco);
int diarioui_teste_filtro_contagem(int filtro);
#endif

#endif
