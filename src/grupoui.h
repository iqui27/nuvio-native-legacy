#ifndef NV_GRUPOUI_H
#define NV_GRUPOUI_H

#include <SDL2/SDL.h>
#include <stddef.h>
#include <stdint.h>
#include "grupo.h"

void      grupoui_abrir(void);
void      grupoui_fechar(void);
// Revogação de acesso (troca de perfil, PIN): interromper inclusive o fade.
void      grupoui_fechar_imediato(void);
int       grupoui_visivel(void);
int       grupoui_aberta(void);
int       grupoui_evento_sdl(const SDL_Event *e);
void      grupoui_atualizar(float dt, Uint32 agora);
void      grupoui_desenhar(Uint32 agora);

/* Evento unico ao confirmar Watch Together com imdb e titulo do vencedor */
int       grupoui_pediu_assistir_juntos(char *imdbOut, size_t nImdb,
                                        char *tituloOut, size_t nTit);
int       grupoui_codigo_ativo(char *cod, size_t n);
GrupoFase grupoui_fase_atual(void);

/* RELOGIO UNICO de abrir/sair (T1): 320 ms expo (.16,1,.3,1) ao abrir, 180 ms x v0
 * (saida (.4,0,1,1), a partir do valor visual de agora) ao sair, 120 ms lineares no
 * movimento reduzido. Funcao pura do relogio em ms: monotona nas duas direcoes, sem
 * duas animacoes brigando pela mesma variavel. */
#define GRUPOUI_ABRIR_MS 320.0f
#define GRUPOUI_SAIR_MS  180.0f
#define GRUPOUI_RED_MS   120.0f
typedef struct { float s, v, v0, tf, durF; int fechando; } GrupoProg;

static inline float grupoui_bez(float x1, float y1, float x2, float y2, float x) {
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
static inline float grupoui_expo(float x) { return grupoui_bez(.16f, 1.0f, .3f, 1.0f, x); }
static inline float grupoui_prog_passo(GrupoProg *p, int aberta, float dtMs, int reduzido) {
  if (dtMs < 0.0f) dtMs = 0.0f;
  if (reduzido) {
    float st = dtMs / GRUPOUI_RED_MS;
    p->fechando = 0;
    p->s = aberta ? (p->s + st > 1.0f ? 1.0f : p->s + st) : (p->s - st < 0.0f ? 0.0f : p->s - st);
    p->v = p->s;
    return p->v;
  }
  if (aberta) {
    if (p->fechando) {                 /* reabriu no meio do fecho: continua do valor visual */
      float lo = 0.0f, hi = 1.0f;
      int i;
      for (i = 0; i < 18; i++) {
        float mid = (lo + hi) * 0.5f;
        if (grupoui_expo(mid) < p->v) lo = mid; else hi = mid;
      }
      p->s = (lo + hi) * 0.5f;
      p->fechando = 0;
    }
    p->s += dtMs / GRUPOUI_ABRIR_MS;
    if (p->s > 1.0f) p->s = 1.0f;
    p->v = grupoui_expo(p->s);
    return p->v;
  }
  if (!p->fechando) {
    if (p->v <= 0.0f) return 0.0f;
    p->fechando = 1;
    p->v0 = p->v;
    p->tf = 0.0f;
    p->durF = GRUPOUI_SAIR_MS * p->v0;
  }
  p->tf += dtMs;
  if (p->tf >= p->durF) { p->v = 0.0f; p->s = 0.0f; p->fechando = 0; }
  else p->v = p->v0 * (1.0f - grupoui_bez(.4f, 0.0f, 1.0f, 1.0f, p->tf / p->durF));
  return p->v;
}

/* Helpers limpos para testes automatizados e GLES2 */
void        grupoui_teste_esquecer(void);
GrupoMotor *grupoui_teste_motor_mut(void);
void        grupoui_teste_foco(int *zona, int *idx);
void        grupoui_teste_modal_sugerir(int *aberta, int *idx);
int         grupoui_teste_sorteando(void);
unsigned    grupoui_teste_qr_tex(void);
int         grupoui_teste_ultimo_qr_url(char *dst, size_t n);

#endif /* NV_GRUPOUI_H */
