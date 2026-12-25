// A ilha do relogio dentro do player — ver plrilha.h.
//
// CUSTO, a mesma regra da ilha.c: uma sombra do tamanho da ilha, o miolo, a
// luz de canto, o texto do cabecalho e o corpo de quem pediu. Nada de tela
// cheia.
#include "central.h"
#include "horafmt.h"
#include "plrilha.h"
#include "movfoco.h"
#include "ilha.h"
#include "tela21.h"
#include "plrui.h"
#include "ajustes.h"
#include "anim.h"
#include "idioma.h"
#include "layout.h"
#include "menu.h"
#include "modal21.h"
#include "nv_tokens.h"
#include "text.h"
#include "relogiofim.h"
#include "desempenho.h"
#include "velocidade.h"
#include "ponteiro.h"
#define NV_ESCALA_TELA   // o arquivo inteiro mede pela tela virtual (escala.h)
#include "escala.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

// A mola da ilha (ilha.c, ILHA_MOLA_W/Z; o Spotlight usa a mesma, SP_MOLA).
#define MOLA_W NV_MOTION_ISLAND_PILL_W
#define MOLA_Z NV_MOTION_ISLAND_PILL_Z
// D21 player capsule anchor: top 31 px, right edge 1872 px (margin 48 px), height 64 px.
#define X_ESQ   ((float)NV_SP_TV_SAFE)
#define Y_TOPO  ((float)MODAL21_FOLHA_TOPO)
#define CAB_H   64.0f
#define PIL_H   64.0f
#define PIL_MIN_W 173.0f
#define PIL_AVATAR_D 36.0f
#define PIL_AVATAR_PAD_D 22.0f
#define PIL_AVATAR_GAP 14.0f
// A ILHA COMPACTA (guia de componentes, 155 x 64): sem fio, a hora a 20 px do
// avatar, margens de 22. A caixa da hora tem a largura do numero mais largo,
// senao a Ilha mudaria de tamanho a cada minuto. M volta a de 173 com fio.
#define PIL_COMPACTA_VAO 20.0f
static float horaCaixa(const char *h) {
  char z[24];
  size_t i;
  snprintf(z, sizeof z, "%s", h);
  for (i = 0; z[i]; i++) if (z[i] >= '0' && z[i] <= '9') z[i] = '0';
  return (float)txt_largura(TXT_HERO_META, z);
}
static float compactaW(const char *h) { return 22.0f + horaCaixa(h) + PIL_COMPACTA_VAO + PIL_AVATAR_D + PIL_AVATAR_PAD_D; }
#define RAIO_CORPO 36.0f
// A frase do aviso no player: mais larga que a da ilha de fora (760), porque
// os avisos de fonte do player sao frases inteiras e nao ha nada ao lado.
#define PLR_TEXTO_MAX 1300.0f

static PlrIlhaPedido ped, ult;      // o deste quadro e o ultimo com corpo
static int temPed, temUlt, escondida, suprimida;
static char pedTexto[200], pedDir[80], pedIcone[32];
static char ultTexto[200], ultDir[80], ultIcone[32];
static float relA, p0RelA;          // opacidade do OSD e do estado limpo P0
static double falta = -1.0;
// #202: a velocidade da reproducao (centesimos); fora de 1x vai na pilula,
// depois do "termina as", no acento.
static int velCent = VEL_NORMAL;
static float W, vW, H, vH, A, corpoA, textoA = 1.0f;
static GfxRect ultRect;
static int ultOk;
static Uint32 ultQuadro;
static int dir;
// MEDIDOR DE DESEMPENHO (desempenho.h): so na pilula da HORA sozinha (sem
// pedido nem corpo saindo). dsP = a forma deste quadro; dsA = o corpo dele.
static int dsP;
static float dsA;

// M12a pill morph state (pill-only transitions without body):
// expand 320 ms expo-out, collapse 180 ms ease-in; reduced = instant width + 120 ms crossfade.
typedef struct {
  int ativa;
  char texto[200], icone[32], fim[RELOGIO_FIM_MAX];
  int corIcone, respira, pontos, ponto, velCent;
  PlrIlhaCorpo linha; float linhaW; void *u;
} PlrPilConteudo;

static PlrPilConteudo pilAtual, pilSaindo;
static int pilMorphAtivo, pilMorphExpande, pilMorphReduzido;
static float pilMorphT, pilMorphDur, pilMorphDeW, pilMorphParaW;
static float pilFadeEntra = 1.0f, pilFadeSai = 0.0f;

#ifdef NV_SHOT_HOOKS
static time_t horaFixa;
void plrilha_shot_hora(time_t t) { horaFixa = t; }
static GfxRect shotCentro;
int plrilha_shot_centro(GfxRect *r) { *r = shotCentro; return r->w > 0; }
static float shotTxtX, shotFimX;
static int shotTemFim;
void plrilha_shot_linha(float *t, float *f, int *tf) { *t = shotTxtX; *f = shotFimX; *tf = shotTemFim; }
void plrilha_shot_reset(void) {
  temPed = temUlt = escondida = suprimida = 0;
  relA = p0RelA = 0.0f; falta = -1.0; velCent = VEL_NORMAL;
  W = vW = H = vH = A = corpoA = 0.0f; textoA = 1.0f;
  ultOk = 0; ultQuadro = 0;
  memset(&pilAtual, 0, sizeof pilAtual);
  memset(&pilSaindo, 0, sizeof pilSaindo);
  pilMorphAtivo = 0; pilFadeEntra = 1.0f; pilFadeSai = 0.0f;
}
#endif

static float molaW_ = 0, molaZ_ = 0;      // > 0: a mola do pedido (cabecalhoPilula, linha)
static float mola(float *v, float x, float alvo, float dt) {
  const float mw = molaW_ > 0 ? molaW_ : MOLA_W, mz = molaW_ > 0 ? molaZ_ : MOLA_Z;
  int k;
  if (anim_politica_reduzida || ajustes_animacoes_reduzidas()) { *v = 0.0f; return alvo; }
  if (dt > 0.05f) dt = 0.05f;
  for (k = 0; k < 4; k++) {
    float h = dt * 0.25f, ac = mw * mw * (alvo - x) - 2.0f * mz * mw * (*v);
    *v += ac * h;
    x += *v * h;
  }
  return x;
}

static void copiar(PlrIlhaPedido *d, const PlrIlhaPedido *s, char *t, char *dr, char *ic) {
  *d = *s;
  snprintf(t, 200, "%s", s->texto ? s->texto : "");
  snprintf(dr, 80, "%s", s->direita ? s->direita : "");
  snprintf(ic, 32, "%s", s->icone ? s->icone : "");
  d->texto = t[0] ? t : NULL;
  d->direita = dr[0] ? dr : NULL;
  d->icone = ic[0] ? ic : NULL;
}

// CARTAO CENTRAL (dono, 03/10: "ao abrir o filme pode deixar o componente de
// opening source no meio da tela, centralizado, mesmo sem o relogio"): o
// pedido com `centro` nao passa pela ilha do canto. Vira um cartao no mesmo
// material, so com o corpo, no centro, que entra e sai por alfa.
static PlrIlhaPedido cen, cenUlt;
static char cenT[200], cenD[80], cenI[32], cenUT[200], cenUD[80], cenUI[32];
static int temCen;
static float cenA, cenCorpoA, cenW, cenH, cenVW, cenVH;
static Uint32 cenQuadro;
int plrilha_centro_visivel(void) { return cenA >= .01f || temCen; }
// Quanto a pilula da HORA segura depois que um corpo com `voltaRelogio` acaba,
// antes de encolher e sair (o corpo vira o relogio e ai some).
#define HORA_SEGURA_MS 800u
static Uint32 horaAte;
static int prevVolta;
static int baixaVisivel;
int plrilha_baixa_visivel(void) { return baixaVisivel; }

void plrilha_pedir(const PlrIlhaPedido *p) {
  if (p->centro && p->w > 0.0f && p->h > 0.0f) {
    copiar(&cen, p, cenT, cenD, cenI);
    temCen = 1;
    return;
  }
  // The opening guide yields to panels and amber warnings, in either order.
  // Ordinary notices wait behind its body, like notices behind other panels.
  if (p->baixa && temPed && (ped.w > 0.0f || ped.corIcone == 1)) return;
  if (temPed && ped.baixa && (p->w > 0.0f || p->corIcone == 1)) temPed = 0;
  // Quem tem corpo vence quem e so aviso: a lista aberta nao vira toast.
  if (temPed && ped.w > 0.0f && p->w <= 0.0f) return;
  copiar(&ped, p, pedTexto, pedDir, pedIcone);
  temPed = 1;
}

void plrilha_relogio(float a, double f) {
  if (a > relA) relA = a;
  falta = f;
}

void plrilha_relogio_p0(float a) {
  if (a > p0RelA) p0RelA = a;
}

void plrilha_suprimir_quadro(void) { suprimida = 1; }

void plrilha_velocidade(int cent) { velCent = cent > 0 ? cent : VEL_NORMAL; }

static char titulo[256];
void plrilha_titulo(const char *t) { snprintf(titulo, sizeof titulo, "%s", t ? t : ""); }

// Sem pedido com corpo NO QUADRO o ultimo nao vale mais (ver plrilha_desenhar):
// quem esconde a ilha antes dos pedidos (estatisticas) impediria ate a troca
// de um corpo pelo outro — a ilha nova nasceria com o cabecalho dela sobre o
// corpo antigo um quadro inteiro.
void plrilha_esconder(void) { escondida = 1; temUlt = 0; corpoA = 0.0f; }

int plrilha_direita(void) {
  return 1;   // sempre a direita (dono, 03/10)
}

int plrilha_rect(GfxRect *r) { if (ultOk && r) *r = ultRect; return ultOk; }
float plrilha_corpo_alfa(void) { return temUlt ? corpoA : 0.0f; }

// --- a linha da pilula ------------------------------------------------------------
typedef struct {
  TxtLinha txt, hora, fim, dir, vel;
  float w;                 // largura do conteudo (sem o recuo)
  float ds;                // o trecho do medidor no fim da linha (0 = nada)
  int temIcone, temTxt, temFim, temVel;
} Linha;

void plrilha_hora_atual(char *h, size_t n) {
  time_t t = time(NULL);
  struct tm lt;
#ifdef NV_SHOT_HOOKS
  if (horaFixa) t = horaFixa;
#endif
  if (!h || n == 0) return;
  localtime_r(&t, &lt);
  hora_tela(h, n, &lt);
}

static void horaAgora(char *h, size_t n, char *fim, size_t nf, int maiuscula) {
  time_t t = time(NULL);
  struct tm lt;
#ifdef NV_SHOT_HOOKS
  if (horaFixa) t = horaFixa;
#endif
  localtime_r(&t, &lt);
  hora_tela(h, n, &lt);
  if (fim && nf > 0) {
    fim[0] = 0;
    if (falta >= 0.0) {
      if (maiuscula) relogio_fim(fim, nf, t, falta);
      else relogio_fim_ilha(fim, nf, t, falta);
    }
  }
}

static float montar(const PlrIlhaPedido *p, Linha *L, int modoD21) {
  char h[16], fim[RELOGIO_FIM_MAX];
  float w = 0.0f;
  memset(L, 0, sizeof *L);
  horaAgora(h, sizeof h, fim, sizeof fim, modoD21);
  L->temIcone = p && p->icone;
  L->temTxt = p && p->texto;
  L->temFim = (!p || !p->semFim) && fim[0];
  L->hora = txt_linha(modoD21 ? TXT_HERO_META : TXT_ILHA_NOME, h,
                      GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
  if (L->temIcone) w += (modoD21 ? 22.0f : 24.0f) + 12.0f;
  if (p && p->respira) w += 10.0f + 14.0f;
  if (L->temTxt) {
    TxtEstilo est = modoD21 ? TXT_HERO_META : (p->tituloLeve ? PLR_TIT_ESTILO : TXT_ILHA_NOME);
    if (p->tituloLeve && !modoD21)
      L->txt = txt_linha_corta(est, p->texto, PLR_TIT_R, PLR_TIT_G, PLR_TIT_B, 255, PLR_TEXTO_MAX);
    else
      L->txt = txt_linha_corta(est, p->texto, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, PLR_TEXTO_MAX);
    w += (float)L->txt.w + (modoD21 ? 0.0f : 12.0f);
  }
  if (p && p->pontos > 0) w += (modoD21 ? 12.0f : 4.0f) + p->pontos * 8.0f + (p->pontos - 1) * 7.0f + (modoD21 ? 0.0f : 12.0f);
  if (!modoD21 && (L->temTxt || (p && p->pontos > 0))) w += 1.0f + 12.0f;
  w += (float)L->hora.w;
  if (L->temFim) {
    L->fim = txt_linha(modoD21 ? TXT_HERO_META : TXT_G19M, fim, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    w += (modoD21 ? 20.0f : 12.0f + 1.0f + 12.0f) + (float)L->fim.w;
  }
  if (velCent != VEL_NORMAL) {
    char v[16];
    float ar, ag, ab;
    vel_rotulo(v, sizeof v, velCent);
    plrui_decimal(v);
    ajustes_acento(&ar, &ag, &ab);
    L->vel = txt_linha(modoD21 ? TXT_HERO_META : TXT_G19M, v,
                       (int)(ar * 255.0f), (int)(ag * 255.0f), (int)(ab * 255.0f), 255);
    L->temVel = 1;
    w += (modoD21 ? 16.0f : 12.0f + 1.0f + 12.0f) + (float)L->vel.w;
  }
  if (p && p->direita) L->dir = txt_linha(TXT_G19M, p->direita, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
  L->ds = dsP ? desempenho_linha_w(dsP) : 0.0f;
  w += L->ds;
  L->w = w;
  return w;
}

static float larguraEsquerdaD21(const PlrPilConteudo *c) {
  float w = 0.0f;
  if (!c || !c->ativa) return 0.0f;
  if (c->linha) return c->linhaW;
  if (c->icone[0]) w += 22.0f + 12.0f;
  if (c->respira) w += 10.0f + 14.0f;
  if (c->texto[0]) {
    float tw = (float)txt_largura(TXT_HERO_META, c->texto);
    w += tw > PLR_TEXTO_MAX ? PLR_TEXTO_MAX : tw;
  }
  if (c->pontos > 0) w += (c->texto[0] ? 14.0f : 0.0f) + c->pontos * 8.0f + (c->pontos - 1) * 7.0f;
  if (c->velCent != VEL_NORMAL) {
    char v[16];
    vel_rotulo(v, sizeof v, c->velCent);
    plrui_decimal(v);
    if (w > 0.0f) w += 14.0f;
    w += (float)txt_largura(TXT_HERO_META, v);
  }
  if (c->fim[0]) {
    if (w > 0.0f) w += 16.0f;
    w += (float)txt_largura(TXT_HERO_META, c->fim);
  }
  return w;
}

static void capturarConteudoD21(const PlrIlhaPedido *p, int temEsquerdaOsd, PlrPilConteudo *out) {
  char h[16], fim[RELOGIO_FIM_MAX];
  memset(out, 0, sizeof *out);
  horaAgora(h, sizeof h, fim, sizeof fim, 1);
  out->velCent = velCent;
  if (p && p->linha) {
    out->ativa = 1; out->velCent = VEL_NORMAL;
    out->linha = p->linha; out->linhaW = p->linhaW; out->u = p->u;
    return;
  }
  if (p && (p->icone || p->respira || p->texto || p->pontos > 0)) {
    out->ativa = 1;
    if (p->icone) snprintf(out->icone, sizeof out->icone, "%s", p->icone);
    out->corIcone = p->corIcone;
    out->respira = p->respira;
    if (p->texto) snprintf(out->texto, sizeof out->texto, "%s", p->texto);
    out->pontos = p->pontos;
    out->ponto = p->ponto;
    if (!p->semFim && fim[0]) snprintf(out->fim, sizeof out->fim, "%s", fim);
  } else if (temEsquerdaOsd && fim[0]) {
    out->ativa = 1;
    snprintf(out->fim, sizeof out->fim, "%s", fim);
  } else if (velCent != VEL_NORMAL && temEsquerdaOsd) {
    out->ativa = 1;
  }
}

static int conteudoD21Igual(const PlrPilConteudo *a, const PlrPilConteudo *b) {
  return a->ativa == b->ativa &&
         a->linha == b->linha &&
         a->corIcone == b->corIcone &&
         a->respira == b->respira &&
         a->pontos == b->pontos &&
         a->ponto == b->ponto &&
         a->velCent == b->velCent &&
         strcmp(a->icone, b->icone) == 0 &&
         strcmp(a->texto, b->texto) == 0 &&
         strcmp(a->fim, b->fim) == 0;
}

static void desenharEsquerdaD21(const PlrPilConteudo *c, float xRight, float yc, float a) {
  float x;
  float lw = larguraEsquerdaD21(c);
  if (!c || !c->ativa || lw <= 0.0f || a <= 0.004f) return;
  x = xRight - lw;
  if (c->linha) { c->linha((GfxRect){ x, yc - 32.0f, lw, 64.0f }, a, c->u); return; }
  if (c->icone[0]) {
    float cr = 0.953f, cg = 0.949f, cb = 0.937f;
    if (c->corIcone == 1) { cr = 0.910f; cg = 0.659f; cb = 0.294f; }
    else if (c->corIcone == 2) ajustes_acento(&cr, &cg, &cb);
    gfx_icone((GfxRect){ x, yc - 11.0f, 22.0f, 22.0f }, c->icone, cr, cg, cb, a);
    x += 22.0f + 12.0f;
  }
  if (c->respira) {
    plrui_respira(x + 5.0f, yc, 10.0f, SDL_GetTicks(), a);
    x += 10.0f + 14.0f;
  }
  if (c->texto[0]) {
    TxtLinha lt = txt_linha_corta(TXT_HERO_META, c->texto, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, PLR_TEXTO_MAX);
#ifdef NV_SHOT_HOOKS
    shotTxtX = x;
#endif
    txt_desenhar_alpha(lt, x, yc - (float)lt.h * 0.5f, a);
    x += (float)lt.w;
  }
  if (c->pontos > 0) {
    float ar, ag, ab;
    int i;
    ajustes_acento(&ar, &ag, &ab);
    if (c->texto[0]) x += 14.0f;
    for (i = 0; i < c->pontos; i++) {
      GfxRect d = { x, yc - 4.0f, 8.0f, 8.0f };
      if (i == c->ponto) gfx_cor(d, 0.5f, ar, ag, ab, a);
      else gfx_cor(d, 0.5f, 1.0f, 1.0f, 1.0f, 0.25f * a);
      x += 8.0f + 7.0f;
    }
    x -= 7.0f;
  }
  if (c->velCent != VEL_NORMAL) {
    char v[16];
    float ar, ag, ab;
    TxtLinha lv;
    vel_rotulo(v, sizeof v, c->velCent);
    plrui_decimal(v);
    ajustes_acento(&ar, &ag, &ab);
    if (c->texto[0] || c->pontos > 0 || c->icone[0] || c->respira) x += 14.0f;
    lv = txt_linha(TXT_HERO_META, v, (int)(ar * 255.0f), (int)(ag * 255.0f), (int)(ab * 255.0f), 255);
    txt_desenhar_alpha(lv, x, yc - (float)lv.h * 0.5f, a);
    x += (float)lv.w;
  }
  if (c->fim[0]) {
    TxtLinha lf = txt_linha(TXT_HERO_META, c->fim, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    if (c->texto[0] || c->pontos > 0 || c->icone[0] || c->respira || c->velCent != VEL_NORMAL) x += 16.0f;
    txt_desenhar_alpha(lf, x, yc - (float)lf.h * 0.5f, a * GFX_TOK_A(NV_C_GLASS_FG_66));
#ifdef NV_SHOT_HOOKS
    shotFimX = x + (float)lf.w;
    shotTemFim = 1;
#endif
  }
}

// tOff/tK: o texto sai da linha (#205, `insetEsq`): ele desenha em x+tOff e
// abre mao do seu espaco na razao tK (1 = fora da linha; o resto encolhe para
// a direita, onde o relogio continua encostado).
static void desenharLinha(const PlrIlhaPedido *p, const Linha *L, float x, float yc, float a, float tOff, float tK) {
  float cr = 1, cg = 1, cb = 1;
  if (a < 0.01f) return;
  if (L->temIcone) {
    if (p->corIcone == 1) { cr = 0.941f; cg = 0.725f; cb = 0.290f; }
    else if (p->corIcone == 2) ajustes_acento(&cr, &cg, &cb);
    gfx_icone((GfxRect){ x, yc - 12.0f, 24.0f, 24.0f }, p->icone, cr, cg, cb, a);
    x += 24.0f + 12.0f;
  }
  if (p && p->respira) {
    plrui_respira(x + 5.0f, yc, 10.0f, SDL_GetTicks(), a);
    x += 10.0f + 14.0f;
  }
  if (L->temTxt) {
    txt_desenhar_alpha(L->txt, x + tOff, yc - (float)L->txt.h * 0.5f, a);
#ifdef NV_SHOT_HOOKS
    shotTxtX = x + tOff;
#endif
    x += ((float)L->txt.w + 12.0f) * (1.0f - tK);
  }
  if (p && p->pontos > 0) {
    float ar, ag, ab;
    int i;
    ajustes_acento(&ar, &ag, &ab);
    x += 4.0f;
    for (i = 0; i < p->pontos; i++) {
      GfxRect d = { x, yc - 4.0f, 8.0f, 8.0f };
      if (i == p->ponto) gfx_cor(d, 0.5f, ar, ag, ab, a);
      else if (layout_tv_ativo()) gfx_cor(d, 0.5f, GFX_TOK_RGB(NV_C_TEXT_MUTED), GFX_TOK_A(NV_C_TEXT_MUTED) * a);
      else gfx_cor(d, 0.5f, 1, 1, 1, 0.25f * a);
      x += 8.0f + 7.0f;
    }
    x += 12.0f - 7.0f;
  }
  if (L->temTxt || (p && p->pontos > 0)) { plrui_sep(x, yc, a); x += 1.0f + 12.0f; }
  txt_desenhar_alpha(L->hora, x, yc - (float)L->hora.h * 0.5f, a);
  x += (float)L->hora.w;
  if (L->temFim) {
    x += 12.0f;
    plrui_sep(x, yc, a);
    x += 1.0f + 12.0f;
    txt_desenhar_alpha(L->fim, x, yc - (float)L->fim.h * 0.5f + 1.0f, a * GFX_TOK_A(NV_C_GLASS_FG_66));
    x += (float)L->fim.w;
  }
  if (L->temVel) {
    x += 12.0f;
    plrui_sep(x, yc, a);
    x += 1.0f + 12.0f;
    txt_desenhar_alpha(L->vel, x, yc - (float)L->vel.h * 0.5f + 1.0f, a);
    x += (float)L->vel.w;
  }
  if (L->ds > 0.0f) desempenho_linha(dsP, x, yc, a);
#ifdef NV_SHOT_HOOKS
  shotFimX = x; shotTemFim = L->temFim;
#endif
}

static void plrilha_desenharCorpo_(Uint32 agora);
// Camada ampliada (escala.h): o corpo desenha na tela virtual.
static void cartaoCentro(Uint32 agora) {
  float dt = cenQuadro ? (float)(agora - cenQuadro) / 1000.0f : 1.0f / 60.0f;
  int quer = temCen;
  cenQuadro = agora;
  if (dt > 0.1f) dt = 0.1f;
  if (temCen) copiar(&cenUlt, &cen, cenUT, cenUD, cenUI);
  { float alvoW = quer ? cenUlt.w : PIL_H * 0.6f, alvoH = quer ? cenUlt.h : PIL_H * 0.6f;
    if (cenW <= 0.0f) { cenW = alvoW; cenH = alvoH; }
    cenW = mola(&cenVW, cenW, alvoW, dt);
    cenH = mola(&cenVH, cenH, alvoH, dt); }
  if (anim_politica_reduzida || ajustes_animacoes_reduzidas()) {
    cenA = quer ? 1.0f : 0.0f; cenCorpoA = cenA;
  } else {
    cenA = anim_mola(cenA, quer ? 1.0f : 0.0f, dt, quer ? 10.0f : 12.0f);
    cenCorpoA = anim_mola(cenCorpoA, quer ? 1.0f : 0.0f, dt, quer ? 10.0f : 26.0f);
  }
  temCen = 0;
#ifdef NV_SHOT_HOOKS
  shotCentro = (GfxRect){0};
#endif
  if (cenA < 0.01f) { cenA = cenCorpoA = 0.0f; cenW = cenH = 0.0f; cenVW = cenVH = 0.0f; return; }
  { const PlrIlhaPedido *c = &cenUlt;
    float w = cenW < 8.0f ? 8.0f : cenW, h = cenH < 8.0f ? 8.0f : cenH;
    GfxRect R = { (NV_TELA_W - w) * 0.5f, (NV_TELA_H - h) * 0.5f, w, h };
    GfxRect F = { (NV_TELA_W - c->w) * 0.5f, (NV_TELA_H - c->h) * 0.5f, c->w, c->h };
    if (c->destino.w > 0) {
      F = c->destino;
      R.x = F.x + (F.w - w) * .5f;
      R.y = F.y + (F.h - h) * .5f;
    }
#ifdef NV_SHOT_HOOKS
    shotCentro = R;
#endif
    if (c->ancoraTopo) F.y = R.y;
    float cresce = anim_clamp((h - PIL_H) / 120.0f, 0.0f, 1.0f);
    float raio = RAIO_CORPO * cresce + h * 0.5f * (1.0f - cresce);
    if (raio > h * 0.5f) raio = h * 0.5f;
    if (raio > w * 0.5f) raio = w * 0.5f;
    if (c->semContorno) t21_ilha_folha(R, raio, cenA);
    else if (c->video) plrui_material_video(R, raio, cenA);
    else plrui_material_s(R, raio, c->modal, cenA, c->semSombra);
    gfx_recorte(R.x, R.y, R.w, R.h);
    if (c->corpo && cenCorpoA > 0.01f) c->corpo(F, cenCorpoA * cenA, c->u);
    gfx_sem_recorte(); }
}

void plrilha_desenhar(Uint32 agora) {
  ESCALA_INI();
  plrilha_desenharCorpo_(agora);
  cartaoCentro(agora);
  ESCALA_FIM();
}

static float fadeReduzido(float atual, float alvo, float dt) {
  float passo = (NV_MOTION_FADE_REDUCED_MS > 0 && dt > 0.0f)
              ? (dt * 1000.0f / (float)NV_MOTION_FADE_REDUCED_MS) : 1.0f;
  if (atual < alvo) { atual += passo; if (atual > alvo) atual = alvo; }
  else if (atual > alvo) { atual -= passo; if (atual < alvo) atual = alvo; }
  return anim_clamp(atual, 0.0f, 1.0f);
}

static void plrilha_desenharCorpo_(Uint32 agora) {
  float dt = ultQuadro ? (float)(agora - ultQuadro) / 1000.0f : 1.0f / 60.0f;
  const PlrIlhaPedido *p;
  PlrIlhaPedido vazio;
  Linha L;
  float alvoW, alvoH, pilH, x, conteudoW, cresce;
  int corpo, quer, d21Pilula, red;
  PlrPilConteudo novoPil;
  ultQuadro = agora;
  if (dt > 0.1f) dt = 0.1f;
  red = anim_politica_reduzida || ajustes_animacoes_reduzidas();
  memset(&vazio, 0, sizeof vazio);
  dir = plrilha_direita();

  if (temPed && ped.w > 0.0f) { copiar(&ult, &ped, ultTexto, ultDir, ultIcone); temUlt = 1; }
  else if (!corpoA) temUlt = 0;   // escondida neste quadro zerou o ultimo
  p = temPed ? &ped : &vazio;
  { static Uint32 rapidaAte;
    if (temPed && (ped.linha || ped.cabecalhoPilula)) rapidaAte = agora + 700;
    molaW_ = (Sint32)(rapidaAte - agora) > 0 ? 16.0f : 0.0f; molaZ_ = 0.85f; }
  corpo = temPed && ped.w > 0.0f;
  if (prevVolta && !temPed && ajustes_relogio_ligado()) horaAte = agora + HORA_SEGURA_MS;
  prevVolta = temPed && ped.w > 0.0f && ped.voltaRelogio;
  if (temPed || !ajustes_relogio_ligado()) horaAte = 0;
  quer = !escondida && (temPed || relA > 0.01f || p0RelA > 0.01f ||
                        central_segurar_progresso(agora) > 0.0f ||
                        (horaAte && (int)(horaAte - agora) > 0));

  if (!temPed && temUlt && corpoA > 0.02f) p = &ult;
  dsP = p == &vazio && quer ? desempenho_forma() : DS_DESLIGADO;
  pilH = CAB_H;
  d21Pilula = !corpo && dsP == DS_DESLIGADO && !(p->insetEsq > 0.0f);

  if (d21Pilula) {
    char hStr[16];
    float clockW, leftW;
    horaAgora(hStr, sizeof hStr, NULL, 0, 1);
    clockW = (float)txt_largura(TXT_HERO_META, hStr);
    // Keep P0 at 173 px with only clock + avatar unless OSD/toast supplies left content.
    capturarConteudoD21(temPed ? p : NULL, relA > 0.01f || (horaAte && (int)(horaAte - agora) > 0), &novoPil);
    leftW = larguraEsquerdaD21(&novoPil);
    alvoW = (leftW > 0.0f ? 24.0f + leftW + 29.0f : 28.0f) + clockW + 29.0f + PIL_AVATAR_D + PIL_AVATAR_PAD_D;
    if (alvoW < PIL_MIN_W) alvoW = PIL_MIN_W;
    if (movfoco_ligado) alvoW = compactaW(hStr) + (leftW > 0.0f ? leftW + PIL_COMPACTA_VAO : 0.0f);
    alvoH = CAB_H;

    if (!pilAtual.ativa && !novoPil.ativa && !pilMorphAtivo) {
      pilAtual = novoPil;
      pilFadeEntra = 1.0f;
      pilFadeSai = 0.0f;
    } else if (!conteudoD21Igual(&pilAtual, &novoPil) && quer) {
      pilSaindo = pilAtual;
      pilAtual = novoPil;
      pilMorphDeW = W > 0.0f ? W : alvoW;
      pilMorphParaW = alvoW;
      pilMorphExpande = alvoW >= pilMorphDeW;
      pilMorphT = 0.0f;
      pilMorphDur = red ? (float)NV_MOTION_FADE_REDUCED_MS : (pilMorphExpande ? 320.0f : 180.0f);
      pilMorphReduzido = red;
      pilMorphAtivo = 1;
    } else if (pilAtual.linha && quer) {
      pilAtual.linhaW = novoPil.linhaW;
      if (pilMorphAtivo) pilMorphParaW = alvoW;
    }

    if (pilMorphAtivo && quer) {
      pilMorphT += dt * 1000.0f;
      float u = pilMorphDur > 0.0f ? anim_clamp(pilMorphT / pilMorphDur, 0.0f, 1.0f) : 1.0f;
      if (pilMorphReduzido) {
        W = pilMorphParaW;
        vW = 0.0f;
        pilFadeEntra = u;
        pilFadeSai = 1.0f - u;
      } else {
        float curva = pilMorphExpande ? modal21_curva_abrir(u) : modal21_curva_fechar(u);
        if (molaW_ > 0) W = mola(&vW, W, alvoW, dt);
        else { W = anim_mistura(pilMorphDeW, pilMorphParaW, curva); vW = 0.0f; }
        pilFadeSai = 1.0f - anim_clamp(u / 0.40f, 0.0f, 1.0f);
        pilFadeEntra = anim_clamp((u - 0.60f) / 0.40f, 0.0f, 1.0f);
      }
      if (u >= 1.0f) {
        if (molaW_ > 0) alvoW = W;       // a mola ainda assenta sozinha
        pilMorphAtivo = 0;
        pilFadeEntra = 1.0f;
        pilFadeSai = 0.0f;
        memset(&pilSaindo, 0, sizeof pilSaindo);
        W = alvoW;
      }
      H = CAB_H;
      vH = 0.0f;
    } else {
      if (!quer) { alvoW = (red && W > 0.0f) ? W : PIL_H * 0.6f; alvoH = (red && H > 0.0f) ? H : PIL_H * 0.6f; pilMorphAtivo = 0; }
      if (W <= 0.0f) { W = alvoW; H = alvoH; }
      W = mola(&vW, W, alvoW, dt);
      H = mola(&vH, H, alvoH, dt);
      pilFadeEntra = 1.0f;
      pilFadeSai = 0.0f;
    }
    memset(&L, 0, sizeof L);
    L.hora = txt_linha(TXT_HERO_META, hStr, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    L.w = (float)L.hora.w;
  } else {
    pilMorphAtivo = 0;
    pilFadeEntra = 1.0f;
    pilFadeSai = 0.0f;
    memset(&pilAtual, 0, sizeof pilAtual);
    conteudoW = montar(p, &L, 0);
    alvoW = corpo ? ped.w : conteudoW + 28.0f * 2.0f;
    alvoH = corpo ? CAB_H + ped.h : pilH;
    { float bw = 0.0f, bh = 0.0f;
      desempenho_corpo_tam(dsP, &bw, &bh);
      if (bh > 0.0f) { if (bw > alvoW) alvoW = bw; alvoH = CAB_H + bh; }
      dsA = red ? (bh > 0.0f ? 1.0f : 0.0f)
          : anim_mola(dsA, bh > 0.0f && fabsf(H - alvoH) < 0.2f * alvoH ? 1.0f : 0.0f, dt, 12.0f); }
    if (!quer) { alvoW = (red && W > 0.0f) ? W : PIL_H * 0.6f; alvoH = (red && H > 0.0f) ? H : PIL_H * 0.6f; }
    if (W <= 0.0f) { W = alvoW; H = alvoH;
      // Escondida ate agora, a folha ainda nasce da pilula: 173 x 64 e cresce.
      if (p->cabecalhoPilula && !red) { char hz[16]; horaAgora(hz, sizeof hz, NULL, 0, 1); W = compactaW(hz); H = CAB_H; A = 0.55f; } }
    W = mola(&vW, W, alvoW, dt);
    H = mola(&vH, H, alvoH, dt);
  }

  if (red) A = fadeReduzido(A, quer ? 1.0f : 0.0f, dt);
  else A = anim_mola(A, quer ? 1.0f : 0.0f, dt, quer ? 9.0f : 12.0f);

  { float alvoC = 0.0f;
    if (corpo && fabsf(H - alvoH) < 0.35f * alvoH && fabsf(W - alvoW) < 0.35f * alvoW) alvoC = 1.0f;
    corpoA = red ? alvoC : anim_mola(corpoA, alvoC, dt, alvoC > corpoA ? 10.0f : 26.0f);
    if (!corpo && corpoA < 0.02f) { corpoA = 0.0f; temUlt = 0; } }
  textoA = anim_mola(textoA, 1.0f, dt, 12.0f);

  baixaVisivel = !escondida && temPed && ped.baixa;
  { int sup = suprimida;
    temPed = 0; relA = 0.0f; p0RelA = 0.0f; escondida = 0; suprimida = 0;
    if (sup) { ultOk = 0; return; } }
  if (A < 0.01f) { ultOk = 0; W = H = 0.0f; vW = vH = 0.0f; pilMorphAtivo = 0; return; }

  x = dir ? NV_TELA_W - X_ESQ : X_ESQ;
  { float w = (W < H && H <= CAB_H) ? H : W, h = H < 8.0f ? 8.0f : H;
    GfxRect R = { dir ? x - w : x, Y_TOPO, w, h };
    float raioPx = h * 0.5f;
    cresce = anim_clamp((h - pilH) / 120.0f, 0.0f, 1.0f);
    if (raioPx > RAIO_CORPO * cresce + h * 0.5f * (1.0f - cresce))
      raioPx = RAIO_CORPO * cresce + h * 0.5f * (1.0f - cresce);
    if (raioPx > h * 0.5f) raioPx = h * 0.5f;
    ultRect = R; ultOk = 1;
    if (p->ponteiroOk && !corpo && A > 0.99f && fabsf(W - alvoW) < 1.0f && fabsf(H - alvoH) < 1.0f)
      ponteiro_alvo(R.x, R.y, R.w, R.h, NULL, p->ponteiroOk, 0, 0);

    { int prevSemAro = gfx_vidro_sem_aro;
      if (d21Pilula) {
        if (!(temUlt && ult.semSombra))
          gfx_sombra_sob((GfxRect){ R.x - 12.0f, R.y - 2.0f, R.w + 24.0f, R.h + 24.0f },
                         1.0f, 0.0f, 0.5f, GFX_TOK_RGB(NV_C_FLOW00_SHADOW),
                         0.42f * A, R, raioPx, A);
        gfx_vidro_sem_aro = 1;
      }
      if (!d21Pilula && layout_tv_ativo() && !ajustes_vidro() && !temUlt)
        ilha_material_solido(R, raioPx / R.h, 0.0f, A);
      else if (temUlt && ult.video) plrui_material_video(R, raioPx, A);
      else plrui_material_s(R, raioPx, (temUlt ? ult.modal : 0), A, d21Pilula || (temUlt && ult.semSombra));
      gfx_vidro_sem_aro = prevSemAro; }

    { // Assistir juntos: o vidro escurece um tom, para o texto pesar sobre a cena.
      static float esc; int q = p->linha || p->cabecalhoPilula || (temUlt && ult.cabecalhoPilula);
      esc = anim_mola(esc, q ? 1.0f : 0.0f, dt, 14.0f);
      if (esc > 0.01f) { gfx_cor(R, raioPx / R.h, 0.035f, 0.047f, 0.062f, 0.50f * esc * A); gfx_anel(R, raioPx / R.h, 1.0f, 1, 1, 1, 0.07f * esc * A); } }
    central_segurar_desenhar(R, raioPx / (R.h > 1.0f ? R.h : 1.0f), A, agora);
    gfx_recorte(R.x, R.y, R.w, R.h);

    if (d21Pilula) {
      float yc = R.y + h * 0.5f;
      float ax = R.x + R.w - PIL_AVATAR_PAD_D - PIL_AVATAR_D;
      float ay = R.y + (h - PIL_AVATAR_D) * 0.5f;
      float sepX = ax - PIL_AVATAR_GAP - 1.0f;
      float hx = sepX - PIL_AVATAR_GAP - (float)L.hora.w;
      float leftSepX = hx - PIL_AVATAR_GAP - 1.0f;
      float xLeftEnd = leftSepX - PIL_AVATAR_GAP;
      const int compacta = movfoco_ligado;
      if (compacta) {
        char hz[16]; float cx;
        horaAgora(hz, sizeof hz, NULL, 0, 1);
        cx = horaCaixa(hz);
        hx = ax - PIL_COMPACTA_VAO - cx + (cx - (float)L.hora.w) * 0.5f;
        xLeftEnd = ax - PIL_COMPACTA_VAO - cx - PIL_COMPACTA_VAO;
      }
#ifdef NV_SHOT_HOOKS
      shotTxtX = hx; shotFimX = hx + (float)L.hora.w; shotTemFim = 0;
#endif
      txt_desenhar_alpha(L.hora, hx, yc - (float)L.hora.h * 0.5f, A);
      if (!compacta) gfx_cor((GfxRect){ sepX, yc - 11.0f, 1.0f, 22.0f }, 0.0f,
              GFX_TOK_RGB(NV_C_GLASS_DIVIDER), fminf(1.0f, GFX_TOK_A(NV_C_GLASS_DIVIDER) * 1.8f) * A);
      menu_avatar(ax, ay, PIL_AVATAR_D, A);
      {
        float leftA = 0.0f;
        if (pilMorphAtivo && pilSaindo.ativa && pilFadeSai > 0.01f) {
          desenharEsquerdaD21(&pilSaindo, xLeftEnd, yc, A * pilFadeSai);
          if (pilFadeSai > leftA) leftA = pilFadeSai;
        }
        if (pilAtual.ativa && pilFadeEntra > 0.01f) {
          desenharEsquerdaD21(&pilAtual, xLeftEnd, yc, A * pilFadeEntra);
          if (pilFadeEntra > leftA) leftA = pilFadeEntra;
        }
        if (leftA > 0.01f && !compacta) {
          gfx_cor((GfxRect){ leftSepX, yc - 11.0f, 1.0f, 22.0f }, 0.0f,
                  GFX_TOK_RGB(NV_C_GLASS_DIVIDER),
                  fminf(1.0f, GFX_TOK_A(NV_C_GLASS_DIVIDER) * 1.8f) * A * leftA);
        }
      }
    } else if (p->cabecalhoPilula) {
      char hs[16];
      float yc = R.y + (h < CAB_H ? h : CAB_H) * 0.5f, ax = R.x + R.w - PIL_AVATAR_PAD_D - PIL_AVATAR_D, hx;
      TxtLinha hl;
      horaAgora(hs, sizeof hs, NULL, 0, 1);
      hl = txt_linha(TXT_HERO_META, hs, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
      hx = ax - PIL_COMPACTA_VAO - horaCaixa(hs) + (horaCaixa(hs) - (float)hl.w) * 0.5f;
      txt_desenhar_alpha(hl, hx, yc - (float)hl.h * 0.5f, A);
      menu_avatar(ax, yc - PIL_AVATAR_D * 0.5f, PIL_AVATAR_D, A);
      if (p->cab) p->cab((GfxRect){ R.x + 32.0f, R.y, hx - R.x - 56.0f, CAB_H }, A * corpoA, p->u);
      else if (p->texto) {
        TxtLinha tl = txt_linha_corta(TXT_PAPEL_TITLE, p->texto, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, hx - R.x - 56.0f);
        MOV_DESFOCA((1.0f - corpoA) * 7.0f, corpoA) txt_desenhar_alpha(tl, R.x + 32.0f, yc - (float)tl.h * 0.5f, A);
      }
      if (temUlt && corpoA > 0.01f && ult.corpo && h > CAB_H + 4.0f)
        ult.corpo((GfxRect){ R.x, R.y + CAB_H, R.w, h - CAB_H }, A * corpoA, ult.u);
    } else {
      float cabH = h < CAB_H ? h : CAB_H;
      float yc = R.y + cabH * 0.5f;
      float ie, k;
      { float lx = R.x + (R.w - L.w) * 0.5f;
        int ins = p->insetEsq > 0.0f && L.temTxt;
        float wAnc = L.w - (ins ? (float)L.txt.w + 12.0f : 0.0f);
        float ex = R.x + R.w - 28.0f - wAnc;
        ie = p->insetEsq > 0.0f ? p->insetEsq : 28.0f;
        k = anim_clamp((R.w - (wAnc + 28.0f * 2.0f)) / 40.0f, 0.0f, 1.0f);
        lx = lx + (ex - lx) * k;
        desenharLinha(p, &L, lx, yc, A * textoA, ins ? (R.x + ie - lx) * k : 0.0f, ins ? k : 0.0f); }
      if (p->direita && k > 0.0f)
        txt_desenhar_alpha(L.dir, R.x + ie, yc - (float)L.dir.h * 0.5f + 1.0f, A * k * (140.0f / 255.0f));
      else if (titulo[0] && k > 0.0f && !(p->insetEsq > 0.0f)) {
        float max = alvoW - L.w - 28.0f - ie - 24.0f;
        if (max > 40.0f) {
          TxtLinha t = txt_linha_corta(TXT_G19M, titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, max);
          txt_desenhar_alpha(t, R.x + ie, yc - (float)t.h * 0.5f + 1.0f, A * k * (200.0f / 255.0f));
        }
      }
      if (h > CAB_H + 4.0f && dsP == DS_DESLIGADO)
        gfx_cor((GfxRect){ R.x, R.y + CAB_H, R.w, 1.0f }, 0.0f, 1, 1, 1, 0.07f * A * cresce);
      if (temUlt && corpoA > 0.01f && ult.corpo && h > CAB_H + 4.0f) {
        GfxRect c = { R.x, R.y + CAB_H, R.w, h - CAB_H };
        ult.corpo(c, A * corpoA, ult.u);
      }
      if (dsP != DS_DESLIGADO && dsA > 0.01f && h > CAB_H + 4.0f)
        desempenho_corpo(dsP, (GfxRect){ R.x, R.y + CAB_H, R.w, h - CAB_H }, A * dsA);
    }
    gfx_sem_recorte(); }
}
