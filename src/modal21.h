// Core Fluxo 09 (2.1) modal vocabulary: standardized pill buttons (D25/COMP-1),
// two-step destructive confirmation (P6), clock-origin modal/sheet morph & 500 ms
// Tela morph (P5), crossfade, and breathing pulse.
#ifndef NV_MODAL21_H
#define NV_MODAL21_H
#include <SDL2/SDL.h>
#include "focovivo.h"
#include "gfx.h"
#include "nv_tokens.h"

#define MODAL21_BOTAO_H          56.0f
#define MODAL21_BOTAO_PAD_X      26.0f
#define MODAL21_BOTAO_GAP        12.0f
#define MODAL21_BOTAO_ICONE      22.0f
#define MODAL21_BOTAO_ICONE_GAP  10.0f

#define MODAL21_P6_PRAZO_MS      3000u
#define MODAL21_P6_FIO_H         2.0f
#define MODAL21_P6_FIO_INSET     28.0f
#define MODAL21_P6_FIO_MARGEM    6.0f

#define MODAL21_PERGUNTA_W       840.0f
#define MODAL21_FOLHA_W          640.0f
// Topo comum das Perguntas (840) e das Folhas (640) do Fluxo 09: margem interna,
// relogio da capsula e o texto 64 abaixo do comeco do cabecalho.
#define MODAL21_PERGUNTA_PAD     48.0f
#define MODAL21_FOLHA_PADX       32.0f
#define MODAL21_FOLHA_DIR        22.0f   // a direita da folha: a coluna de acoes
#define MODAL21_FOLHA_BOTAO_FOLGA 8.0f   // na folha o rotulo tem 32 de cada lado, nao 28
#define MODAL21_FOLHA_PADY       12.0f
#define MODAL21_FOLHA_BASE       32.0f
#define MODAL21_CAB_H            64.0f
// O relogio do cabecalho e o da capsula (relogiocap.h; modal21.c confere).
#define MODAL21_CAB_AVATAR       28.0f
#define MODAL21_CAB_VAO          11.0f
#define MODAL21_CAB_DIR          18.0f
#define MODAL21_ACOES_VAO        40.0f
#define MODAL21_LINHA            29.0f
// `inicial` de modal21_cabecalho: guarda o lugar do avatar para quem o desenha.
#define MODAL21_AVATAR_RESERVA   " "
#define MODAL21_FOLHA_LISTA_W    760.0f
#define MODAL21_FOLHA_MARGEM     48.0f
#define MODAL21_FOLHA_TOPO_PX    31
#define MODAL21_FOLHA_TOPO       ((float)MODAL21_FOLHA_TOPO_PX)

enum {
  MODAL21_BTN_NORMAL = 0,
  MODAL21_BTN_PERIGO = 1,
  MODAL21_BTN_DESABILITADO = 2,
  MODAL21_BTN_FOCO_BRANCO = 3
};

enum {
  MODAL21_P6_NADA = 0,
  MODAL21_P6_ARMOU = 1,
  MODAL21_P6_CONFIRMOU = 2,
  MODAL21_P6_EXPIROU = 3,
  MODAL21_P6_DESARMOU = 4
};

typedef struct {
  int    armado;
  Uint32 armadoEm;
  int    esperandoSoltura;
  int    esperandoSolturaId;
  int    focado;
} Modal21P6;

enum {
  MODAL21_FORMA_PERGUNTA = 0,
  MODAL21_FORMA_FOLHA = 1,
  MODAL21_FORMA_TELA = 2
};

enum {
  M21_FECHADO = 0,
  M21_ABRINDO = 1,
  M21_ABERTO = 2,
  M21_SNAP_ABRINDO = 3,
  M21_FECHANDO = 4
};

typedef struct {
  int     forma;
  int     estado;
  int     reduzida;
  int     origemOculta;
  int     esperandoSolturaAbrir;
  int     okBloqueadoAntesAlfa1;
  int     okBloqueadoId;
  int     snapFechando;
  int     quadrosLentosSeguidos;

  GfxRect origem;
  float   rOrigem;
  GfxRect destino;
  float   rDestino;

  float   tMs;
  float   durMs;
  float   p;
  float   veuA;
  float   alfaConteudo;
  float   formaA;
  GfxRect curRect;
  float   curRaio;

  GfxRect revRect;
  float   revRaio;
  float   revVeu;
  float   revAlfa;
  float   revFormaA;
  float   revP;

  // `mola` vai de 0 a 1 no trecho atual, que comeca em iniRect (a origem, ou onde a volta
  // foi pega); `assentando`: ABERTO, e a forma ainda passa do ponto de leve e volta.
  float   mola, molaV;
  GfxRect iniRect;
  float   iniRaio, iniP;
  int     assentando;
} Modal21P5;

// Standardized 56 px pill button (D25: 700 focused / 500 rest; COMP-1: no rest surface).
float modal21_botao_largura(const char *rotulo, const char *icone);
// O foco acende e apaga no lugar: `focado` 0/1 vira mola por botao. `_f` recebe o
// valor pronto de quem ja anima o foco (ou troca de rotulo com o botao aceso).
#define MODAL21_FOCO_K           ((float)NV_MOTION_FOCUS_K)
static inline float modal21_foco(const void *dono, int item, int focado) {
  return foco_vivo_k(dono, item, focado, MODAL21_FOCO_K);
}
// Quanto da tinta de foco em `f`: a virada fica no meio da placa, para o rotulo
// nunca passar quadros na mesma cor dela.
static inline float modal21_tinta(float f) {
  float u = (f - 0.42f) / 0.16f;
  u = u < 0.0f ? 0.0f : u > 1.0f ? 1.0f : u;
  return u * u * (3.0f - 2.0f * u);
}
float modal21_botao(GfxRect r, const char *rotulo, const char *icone,
                    int focado, int estilo, float a);
float modal21_botao_f(GfxRect r, const char *rotulo, const char *icone,
                      float f, int estilo, float a);
// O botao cresce, sobe, chega do lado da seta, abre espaco aos vizinhos e afunda no OK
// (MOVIMENTO.md). Quem chama nao soma escala propria, registra o ponteiro no retangulo de
// repouso e, se quer placa ou anel no repouso, pede ANTES do botao (0 = sem): pintados por
// fora, eles ficariam parados enquanto o botao anda.
void  modal21_botao_repouso(unsigned cor, unsigned anel);
// A seta apertada (-1 esquerda, +1 direita): se o foco nao mudar de botao, ele cede e
// volta. app.c avisa toda seta; 0 = ela serviu para outra coisa.
void  modal21_botao_seta(int dir);
// O mesmo movimento para o botao que a tela pinta sozinha: desenhe entre esta chamada e
// gfx_transforma_por() do valor devolvido. `linha`: linha larga de lista, que nao cresce.
GfxTransforma modal21_botao_mover(GfxRect r, const char *rotulo, float f, int linha);

// Split up to N button widths inside `areaW`. Uses equal columns when all natural
// widths fit inside `avail / n`, distributes slack when `sum <= avail`, and shrinks
// only overflowing columns while keeping narrower ones intact.
static inline void modal21_botoes_dividir(float areaW, int n, const float *natW, float *outW) {
  if (n <= 0 || !outW) return;
  float gap = MODAL21_BOTAO_GAP;
  float avail = areaW - gap * (float)(n - 1);
  if (avail < (float)n) avail = (float)n;
  float eq = avail / (float)n;
  float sum = 0.0f;
  int cabeIgual = 1;
  for (int i = 0; i < n; i++) {
    float nw = (natW && natW[i] > 0.0f) ? natW[i] : 0.0f;
    sum += nw;
    if (nw > eq) cabeIgual = 0;
  }
  if (cabeIgual) {
    for (int i = 0; i < n; i++) outW[i] = eq;
    return;
  }
  if (sum <= avail) {
    float slack = (avail - sum) / (float)n;
    for (int i = 0; i < n; i++) {
      float nw = (natW && natW[i] > 0.0f) ? natW[i] : 0.0f;
      outW[i] = nw + slack;
    }
    return;
  }
  float fixedSum = 0.0f, overSum = 0.0f;
  for (int i = 0; i < n; i++) {
    float nw = (natW && natW[i] > 0.0f) ? natW[i] : 0.0f;
    if (nw <= eq) fixedSum += nw;
    else overSum += nw;
  }
  float rem = avail - fixedSum;
  if (rem < 0.0f) rem = 0.0f;
  for (int i = 0; i < n; i++) {
    float nw = (natW && natW[i] > 0.0f) ? natW[i] : 0.0f;
    if (nw <= eq) outW[i] = nw;
    else outW[i] = overSum > 0.0f ? nw * (rem / overSum) : eq;
  }
}

static inline void modal21_botoes_caber(float areaW, int n, const float *natW, float *outW) {
  if (n <= 0 || !outW) return;
  float avail = areaW - MODAL21_BOTAO_GAP * (float)(n - 1);
  float sum = 0.0f;
  for (int i = 0; i < n; i++) {
    float nw = (natW && natW[i] > 0.0f) ? natW[i] : 0.0f;
    sum += nw;
  }
  if (sum <= avail) {
    for (int i = 0; i < n; i++) outW[i] = (natW && natW[i] > 0.0f) ? natW[i] : 0.0f;
    return;
  }
  modal21_botoes_dividir(areaW, n, natW, outW);
}

// Rows for buttons whose label must not be cut (poll options): fills each row with
// natural widths and moves on to the next when the button does not fit. Writes the
// row of each button in `linha` and returns how many rows there are.
static inline int modal21_botoes_linhas(float areaW, int n, const float *natW, int *linha) {
  int l = 0;
  float x = 0.0f;
  for (int i = 0; i < n; i++) {
    if (x > 0.0f && x + natW[i] > areaW) { l++; x = 0.0f; }
    linha[i] = l;
    x += natW[i] + MODAL21_BOTAO_GAP;
  }
  return l + 1;
}

// P6: two-step confirmation button (safe initial focus, 3 s hairline, repeat-proof).
void  modal21_p6_resetar(Modal21P6 *p);
int   modal21_p6_foco(Modal21P6 *p, int focado);
int   modal21_p6_atualizar(Modal21P6 *p, Uint32 agora);
float modal21_p6_fio_frac(const Modal21P6 *p, Uint32 agora, int reduzida);
int   modal21_p6_evento(Modal21P6 *p, const SDL_Event *e, Uint32 agora);
float modal21_p6_largura(const char *rotRepouso, const char *rotArmado);
void  modal21_p6_desenhar(const Modal21P6 *p, GfxRect r, const char *rotRepouso,
                          const char *rotArmado, int focado, Uint32 agora, float a);

// P5: curves, morph state machine, input gating, backdrop blur & clock handoff.
float   modal21_bezier(float x1, float y1, float x2, float y2, float t);
float   modal21_curva_abrir(float t);
float   modal21_curva_fechar(float t);
float   modal21_curva_tela(float t);
GfxRect modal21_p5_origem_padrao(void);
GfxRect modal21_p5_destino_pergunta(float altura);
GfxRect modal21_p5_destino_folha(float largura, float altura);

int  modal21_p5_abrir(Modal21P5 *m, int forma, GfxRect origem, float rOrigem,
                      GfxRect destino, float rDestino,
                      int origemOculta, int viaOk, int reduzida);
int  modal21_p5_fechar(Modal21P5 *m);
void modal21_p5_atualizar(Modal21P5 *m, float dt);
int  modal21_p5_pode_ativar(const Modal21P5 *m);
int  modal21_p5_evento(Modal21P5 *m, const SDL_Event *e, int *acaoAtivar, int *acaoVoltar);
void modal21_p5_relogio_inset(const Modal21P5 *m, float *dx, float *dy);
int  modal21_p5_capsula_oculta(const Modal21P5 *m);
void modal21_p5_desenhar_fundo(const Modal21P5 *m, float a);
// Static modal backdrop (#1032 blur in Glass, 100% opaque GFX_MAT_MODAL in Solid).
void modal21_desenhar_fundo(GfxRect tela, GfxRect box, float raioPx, float a);
GfxRecorteAnt modal21_p5_recorte_iniciar(const Modal21P5 *m);
void          modal21_p5_recorte_encerrar(GfxRecorteAnt ant);
GfxRecorteAnt modal21_p5_conteudo_iniciar(const Modal21P5 *m);
void          modal21_p5_conteudo_encerrar(GfxRecorteAnt ant);

// Margem direita do cabecalho: a Folha de 640 encosta o avatar onde ele esta na capsula.
static inline float modal21_cab_dir(GfxRect box, float padX) {
  return box.w <= MODAL21_FOLHA_W && padX == MODAL21_FOLHA_PADX ? MODAL21_CAB_DIR : padX;
}

// Modal / sheet header with title on the left and single clock + profile badge on the right.
float modal21_cabecalho(GfxRect box, float padX, float topoY, const char *titulo,
                        const char *hora, const char *inicial, unsigned corBadge, float a);
// Generic error dialog (G02): header + body + two pills with caller-provided i18n labels.
void modal21_desenhar_erro_rotulos(GfxRect box, const char *titulo, const char *mensagem,
                                   const char *hora, const char *inicial, unsigned corBadge,
                                   const char *rot0, const char *rot1, int foco, float a);

// Shared motion helpers for C2-C5 state crossfades (160 ms) and breathing dot (A6).
// Troca de conteudo no mesmo lugar: o de antes apaga em 80 ms e o novo acende
// em 160, com 40 de sobreposicao (nem quadro vazio, nem dois textos legiveis).
// `ms` conta desde a troca; terminou em MODAL21_TROCA_MS.
#define MODAL21_TROCA_MS 200.0f
static inline void modal21_troca(float ms, float *sai, float *entra) {
  *sai = 1.0f - anim_suave(anim_clamp(ms / 80.0f, 0.0f, 1.0f));
  *entra = anim_suave(anim_clamp((ms - 40.0f) / 160.0f, 0.0f, 1.0f));
}
// Passo do relogio da troca, em ms. Reduzido: a mesma fusao inteira em 120 ms.
static inline float modal21_troca_passo(float dt, int reduzida) {
  float ms = dt > 0.0f ? dt * 1000.0f : 0.0f;
  return reduzida ? ms * MODAL21_TROCA_MS / (float)NV_MOTION_FADE_REDUCED_MS : ms;
}
float modal21_crossfade(float tMs, float durMs, int reduzida);
float modal21_pulso(Uint32 agora, int reduzida);

#endif
