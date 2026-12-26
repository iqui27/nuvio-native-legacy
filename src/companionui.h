#ifndef NV_COMPANIONUI_H
#define NV_COMPANIONUI_H

#include <SDL2/SDL.h>
#include "anim.h"
#include "layout.h"
#include "companion.h"

void companionui_abrir_gerenciar(void);
void companionui_abrir_gerenciar_p5(void);
void companionui_abrir_parear(void);
/* A folha "Digitar pelo celular" (Iikw8) por cima da Busca ou do Spotlight.
 * `onde` ja no idioma de quem ve. */
void companionui_abrir_digitar(const char *onde);
/* 1 UMA VEZ, quando o celular pareou por essa folha (que ja fechou). */
int  companionui_digitar_conectou(void);
/* S-21: somente informa o bloqueio, sem abrir uma sessão ou listar aparelhos. */
void companionui_abrir_bloqueio(void);
int  companionui_bloqueio(void);
int  companionui_mostra_relogio(void);
void companionui_abrir_confirmacao(const CompConfirmacao *c);
void companionui_fechar(void);
/* PIN, mudança de perfil ou saída da conta: nenhum quadro da sessão anterior. */
void companionui_fechar_imediato(void);
/* R8.9b: a folha pode concluir T1 já sem ser dona do foco ou da página. */
int  companionui_folha_fechando(void);
void companionui_desenhar_folha_saida(void);
/* P5. O Perfil já desenhou o fundo e, salvo no reduzido, o título.
 * A lista de saída não tem foco nem alvos. T8 e folhas continuam separados. */
int  companionui_lista_p5(void);
void companionui_desenhar_lista_p5(Uint32 agora, float alfa, int reduzido);

int  companionui_aberta(void);
/* Antes dos demais filtros do app, inclusive fora de Celulares. Uma tecla
 * física que já estava descida não pode confirmar um pedido que acaba de chegar.
 * Nunca consome a soltura ou a perda de foco das outras camadas. */
int  companionui_gesto(const SDL_Event *e);
int  companionui_evento(const SDL_Event *e);
void companionui_atualizar(float dt, Uint32 agora);
void companionui_desenhar(Uint32 agora);

/* ------------------------------------------------------------------ T8
 * Movimento dos Celulares (Fluxo 07, T8). Funcoes puras do relogio em ms: o
 * modulo e o teste chamam as mesmas. Curvas: B (.2,.8,.2,1), saida (.4,0,1,1).
 *   Conectar:        M = 120 ms (sai 0-120, entra 120-320).
 *   Estado no lugar: M = 80 ms  (texto sai 0-80, entra 80-160); QR e titulo parados.
 *   S-23 -> S-38:    folha parada, altura 364 -> 263 px em 160 ms (B); M = 80 ms.
 *   Reduzido:        0-60, M = 60, 60-120, sem geometria.                       */
#define COMPUI_T8_CONECTAR_M_MS   120.0f
#define COMPUI_T8_CONECTAR_MS     320.0f
#define COMPUI_T8_ESTADO_M_MS      80.0f
#define COMPUI_T8_ESTADO_MS       160.0f
#define COMPUI_T8_FOLHA_MS        160.0f
#define COMPUI_T8_RED_M_MS         60.0f
#define COMPUI_T8_RED_MS          120.0f
#define COMPUI_FOLHA_H_PERMITIR   364.0f
#define COMPUI_FOLHA_H_CONECTADO  263.0f

static inline float companionui_bez(float x1, float y1, float x2, float y2, float x) {
  float lo = 0.0f, hi = 1.0f, t = x;
  int i;
  if (x <= 0.0f) return 0.0f;
  if (x >= 1.0f) return 1.0f;
  for (i = 0; i < 18; i++) {
    float u = 1.0f - t;
    float cx = 3.0f * u * u * t * x1 + 3.0f * u * t * t * x2 + t * t * t;
    if (cx < x) lo = t; else hi = t;
    t = (lo + hi) * 0.5f;
  }
  { float u = 1.0f - t;
    return 3.0f * u * u * t * y1 + 3.0f * u * t * t * y2 + t * t * t; }
}
static inline float companionui_curva_b(float x) { return companionui_bez(.2f, .8f, .2f, 1.0f, x); }
static inline float companionui_curva_saida(float x) { return companionui_bez(.4f, 0.0f, 1.0f, 1.0f, x); }

/* Alfa de quem SAI (1 -> 0 em [0, M]); 0 depois do marco. */
static inline float companionui_t8_sai(float tMs, float mMs, int reduzido) {
  float x;
  if (reduzido) { x = tMs / COMPUI_T8_RED_M_MS; return x >= 1.0f ? 0.0f : (x <= 0.0f ? 1.0f : 1.0f - x); }
  x = tMs / mMs;
  return x >= 1.0f ? 0.0f : 1.0f - companionui_curva_saida(x);
}
/* Alfa de quem ENTRA (0 ate M, depois sobe ate 1 em `totMs`). */
static inline float companionui_t8_entra(float tMs, float mMs, float totMs, int reduzido) {
  float x;
  if (reduzido) { mMs = COMPUI_T8_RED_M_MS; totMs = COMPUI_T8_RED_MS; }
  if (tMs <= mMs) return 0.0f;
  x = (tMs - mMs) / (totMs - mMs);
  if (x >= 1.0f) return 1.0f;
  return reduzido ? x : companionui_curva_b(x);
}
/* A folha do S-23 -> S-38: 364 -> 263 px em 160 ms (B); reduzido nao anima altura. */
static inline float companionui_t8_altura(float tMs, int reduzido) {
  float x;
  if (reduzido) return tMs >= COMPUI_T8_RED_M_MS ? COMPUI_FOLHA_H_CONECTADO : COMPUI_FOLHA_H_PERMITIR;
  x = tMs / COMPUI_T8_FOLHA_MS;
  x = x < 0.0f ? 0.0f : (x > 1.0f ? 1.0f : x);
  return COMPUI_FOLHA_H_PERMITIR + (COMPUI_FOLHA_H_CONECTADO - COMPUI_FOLHA_H_PERMITIR) * companionui_curva_b(x);
}
/* Rolagem da lista de celulares: mola de 2a ordem (NV_MOLA2_SCROLL), invariante
 * ao framerate; `v` e a velocidade guardada junto da posicao. */
static inline float companionui_scroll_passo(float *v, float pos, float alvo, float dt, int reduzido) {
  return anim_mola2_reduzida(v, pos, alvo, dt, NV_MOLA2_SCROLL, reduzido);
}


/* A folha de frase pertence ao Explorar/Resolver. Só E03a recebe a digitação
 * contínua do Companion. E03 usa a mesma sessão de QR aberta pelo Farol. */
int         companionui_busca_folha(void);
int         companionui_busca_ativa(void);
const char *companionui_busca_consulta(void);
int         companionui_busca_comando(const char *texto);
void        companionui_busca_reset(void);
int         companionui_busca_evento(const SDL_Event *e);
int         companionui_busca_atualizar(float dt, Uint32 agora, int *abriu, int *voltar);
void        companionui_busca_desenhar(Uint32 agora, float alpha);

/* Quadro aberto, sem convite ou servidor. Nome vazio = QR, foco 1 = usar QR.
 * corBadge em RGBA como NV_C_PROFILE_1, agora em ms para o pulso A6. */
void companionui_busca_previa(const char *nome, const char *url, const char *hora,
                              const char *inicial, unsigned corBadge, int foco, Uint32 agora);

#endif /* NV_COMPANIONUI_H */
