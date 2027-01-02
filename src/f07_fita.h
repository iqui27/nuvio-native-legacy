// Fluxo 07 · A FITA DO MES (pranchas n3uK4X e p0JDW, fluxo07.pen).
//
// O mes e uma fita de cartazes, em ordem: um cartaz por titulo e dia, e um
// risco por dia sem nada. O Perfil mostra a fita inteira; o Diario anda por
// ela. As duas telas usam a MESMA conta, entao o cartaz sai de onde estava em
// uma e pousa na outra.
#ifndef NV_F07_FITA_H
#define NV_F07_FITA_H
#include "corviva.h"
#include "ajustes.h"
#include "arteurl.h"
#include "artechega.h"
#include "catalogo.h"
#include "diario.h"
#include "gfx.h"
#include "layout.h"
#include "motion_nuvio.h"
#include "nv_tokens.h"
#include "tex_cache.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define FITA_MAX     160          // cartazes de um mes; acima disso ficam os mais novos
// Margem no mesmo pixel real e a fita ate a margem direita (escala de texto).
#define FITA_X      (96.0f / gfx_escala_tela_txt())
#define FITA_W      (1728.0f / gfx_escala_tela_txt())
#define FITA_HUB_Y   392.0f       // topo do cartaz no Perfil
#define FITA_HUB_PW   92.0f
#define FITA_DIA_Y   968.0f       // pe do cartaz no Diario

typedef struct {
  DiarioEntrada e;                // a vez mais recente deste titulo neste dia
  int dia, n;                     // n = episodios vistos no dia
  int aprox;                      // quantos deles sem data de verdade (conta sem hora)
  int epDe, epAte;                // faixa de episodios da mesma temporada; 0 = varias
  unsigned flags;
  int nota;
  char poster[NV_ARTE_URL_MAX];
} FitaItem;

typedef struct {
  FitaItem *v;
  int n, ano, mes, dias;
  int filmes, episodios;
  int diasCom, diasAtivos;        // dias com cartaz; e, desses, os de data certa
} Fita;

typedef struct { float cx, w; } FitaPos;

static inline int fita_dias_mes(int ano, int mes) {
  static const int D[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
  if (mes < 1 || mes > 12) return 30;
  return mes == 2 && ano % 4 == 0 && (ano % 100 || ano % 400 == 0) ? 29 : D[mes - 1];
}

static inline long long fita_inicio(int ano, int mes) {
  struct tm m;
  memset(&m, 0, sizeof m);
  m.tm_year = ano - 1900 + (mes - 1) / 12;
  m.tm_mon = (mes - 1) % 12;
  m.tm_mday = 1;
  m.tm_isdst = -1;
  return (long long)mktime(&m);
}

static inline int fita_dia(long long quando) {
  time_t t = (time_t)quando;
  struct tm m;
  memset(&m, 0, sizeof m);
#ifdef _WIN32
  localtime_s(&m, &t);
#else
  localtime_r(&t, &m);
#endif
  return m.tm_mday;
}

// Data de verdade em nenhuma das vezes: o dia do cartaz e so um palpite.
static inline int fita_aprox(const FitaItem *t) { return t->aprox == t->n; }

typedef struct { Fita *f; } FitaCtx;
static inline int fita_visita(const DiarioEntrada *e, void *ctx) {
  Fita *f = ((FitaCtx *)ctx)->f;
  int dia = fita_dia(e->quando), i;
  if (e->tipo == DIARIO_SERIE) f->episodios += e->episodio > 0;
  else f->filmes++;
  for (i = f->n - 1; i >= 0 && f->v[i].dia == dia; i--)
    if (!strcmp(f->v[i].e.id, e->id)) break;
  if (i < 0 || f->v[i].dia != dia) {
    if (f->n == FITA_MAX) { memmove(f->v, f->v + 1, sizeof *f->v * (FITA_MAX - 1)); f->n--; }
    i = f->n++;
    memset(&f->v[i], 0, sizeof f->v[i]);
    f->v[i].dia = dia;
    f->v[i].epDe = f->v[i].epAte = e->episodio;
    f->v[i].e = *e;
  }
  FitaItem *t = &f->v[i];
  t->n++;
  t->aprox += (e->flags & DIARIO_F_DATA_APROX) != 0;
  if (e->temporada != t->e.temporada) t->epDe = t->epAte = 0;
  else if (t->epDe) {
    if (e->episodio < t->epDe) t->epDe = e->episodio;
    if (e->episodio > t->epAte) t->epAte = e->episodio;
  }
  t->e = *e;
  t->flags |= e->flags;
  if (e->nota10) t->nota = e->nota10;
  return 1;
}

static inline void fita_poster(FitaItem *t) {
  t->poster[0] = 0;
  diario_nome(t->e.id, NULL, 0, NULL, t->poster, sizeof t->poster);
  if (!t->poster[0] && !strncmp(t->e.id, "tt", 2))
    snprintf(t->poster, sizeof t->poster, "https://images.metahub.space/poster/medium/%s/img", t->e.id);
}

static inline void fita_carregar(Fita *f, int ano, int mes) {
  DiarioFiltro q;
  FitaCtx c = { f };
  if (!f->v && !(f->v = (FitaItem *)calloc(FITA_MAX, sizeof *f->v))) return;
  f->n = f->filmes = f->episodios = f->diasCom = f->diasAtivos = 0;
  f->ano = ano; f->mes = mes; f->dias = fita_dias_mes(ano, mes);
  memset(&q, 0, sizeof q);
  q.de = fita_inicio(ano, mes);
  q.ate = fita_inicio(ano, mes + 1);
  diario_percorrer(0, &q, fita_visita, &c);
  // Os nomes tem trava propria: so depois de sair do Diario.
  for (int i = 0, certo = 0; i < f->n; i++) {
    fita_poster(&f->v[i]);
    if (!i || f->v[i].dia != f->v[i - 1].dia) { f->diasCom++; certo = 0; }
    if (!certo && !fita_aprox(&f->v[i])) { f->diasAtivos++; certo = 1; }
  }
}

// Perfil: a fita inteira em FITA_W. Os dias vazios dividem o que sobra; mes
// cheio encolhe os cartazes, nunca corta nenhum.
static inline float fita_hub(const Fita *f, FitaPos *p, float *riscos, int *nRiscos) {
  int vazios = f->dias - f->diasCom, i = 0;
  float w, vao, x = FITA_X;
  *nRiscos = 0;
  if (!f->n) return 0;
  w = fminf(FITA_HUB_PW, (FITA_W - (float)vazios * 6.0f - (float)f->n) / (float)f->n);
  vao = vazios ? fmaxf(4.0f, fminf(26.0f, (FITA_W - w * (float)f->n - (float)f->n) / (float)vazios)) : 0;
  for (int d = 1; d <= f->dias; d++) {
    if (i >= f->n || f->v[i].dia != d) { riscos[(*nRiscos)++] = x + vao * .5f; x += vao; continue; }
    for (; i < f->n && f->v[i].dia == d; i++, x += w + 1.0f) { p[i].cx = x + w * .5f; p[i].w = w; }
  }
  return w;
}

// Diario: cartaz de 132, o aberto de 184; o que o filtro tira encolhe no lugar.
// Devolve o quanto a fita anda para o aberto ficar no meio da tela.
static inline float fita_diario(const Fita *f, const unsigned char *fora, int sel, FitaPos *p, float *riscos, int *nRiscos) {
  int i = 0;
  float x = FITA_X, rol;
  *nRiscos = 0;
  for (int d = 1; d <= f->dias; d++) {
    if (i >= f->n || f->v[i].dia != d) { riscos[(*nRiscos)++] = x + 6.0f; x += 32.0f; continue; }
    for (; i < f->n && f->v[i].dia == d; i++) {
      float w = i == sel ? 184.0f : fora && fora[i] ? 20.0f : 132.0f;
      p[i].cx = x + w * .5f; p[i].w = w;
      x += w + 18.0f;
    }
  }
  if (sel < 0 || sel >= f->n || x - 18.0f <= FITA_X + FITA_W) return 0;
  rol = p[sel].cx - NV_TELA_W * .5f;
  return fmaxf(0, fminf(x - 18.0f - (FITA_X + FITA_W), rol));
}

static inline void fita_cartaz(GfxRect r, const char *url, float luz, float sombra, float a) {
  if (r.w < 1 || a <= .002f || r.x > NV_TELA_W || r.x + r.w < 0) return;
  float raio = fminf(16.0f, fmaxf(4.0f, r.w * .12f)) / r.h, k = 0;
  unsigned base = ajustes_vidro() ? NV_C_BG : NV_C_BG_NEUTRAL, lugar = ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP;
  GLuint t = url && url[0] ? tex_obter_larg(url, r.w) : 0;
  unsigned s = (unsigned)((NV_C_FLOW00_SHADOW & 255u) * (.6f + sombra));
  if (r.w >= 60.0f)                       // mes cheio: cartaz fino vai sem sombra
    gfx_sombra_caixa_sob(r, raio * r.h, 0, 6 + 10 * sombra, 14 + 20 * sombra,
                       (NV_C_FLOW00_SHADOW & ~255u) | (s > 255 ? 255 : s), a);
  gfx_cor(r, raio, GFX_TOK_RGB(base), a);
  if (url && url[0]) k = arte_chega(url, t != 0, SDL_GetTicks());
  if (k < 1) gfx_cor(r, raio, GFX_TOK_RGB(lugar), GFX_TOK_A(lugar) * a);
  if (!t) return;
  gfx_tex_aspect_atual = tex_aspecto(url);
  gfx_rect(r, t, GFX_ARTE_M6, 0, 0, 0, raio, 1, 1, 1, a * k * luz);
  gfx_tex_aspect_atual = 0;
}

static inline void fita_risco(float x, float pe, float a) {
  float h = 18.0f;
  if (x < -4 || x > NV_TELA_W + 4) return;
  gfx_cor((GfxRect){ x - 1.5f, pe - h, 3, h }, .5f, GFX_TOK_RGB(NV_C_GLASS_FG), .22f * a);
}

// ---- A CENA: a arte larga do titulo ao fundo, uma cruzando com a outra, e os
// dois veus que seguram o texto (esquerda e pe) na cor do fundo.
typedef struct { char url[2][NV_ARTE_URL_MAX]; int vez; NvMola k; float espera, base; } F07Cena;  // base: alfa da de baixo

// Cena e logotipo de um titulo. So cena de verdade: cartaz esticado nao serve.
// Buscado uma vez por id; o chamador guarda.
static inline void f07_cena_achar(const char *id, const char *poster, char *cena, size_t tc, char *logo, size_t tl) {
  static CatItem ci;               // grande demais para a pilha; so o fio da tela
  cena[0] = 0;
  if (logo && tl) logo[0] = 0;
  if (!id || !id[0]) return;
  if (cat_copiar_por_id(id, NULL, &ci)) {
    snprintf(cena, tc, "%.*s", (int)tc - 1, ci.backdrop);
    if (logo && tl) snprintf(logo, tl, "%.*s", (int)tl - 1, ci.logo);
    if (!strcmp(cena, ci.poster) || (poster && !strcmp(cena, poster))) cena[0] = 0;
  }
  if (strncmp(id, "tt", 2)) return;
  if (!cena[0]) snprintf(cena, tc, "https://images.metahub.space/background/medium/%s/img", id);
  if (logo && tl && !logo[0]) snprintf(logo, tl, "https://images.metahub.space/logo/medium/%s/img", id);
}

static inline void f07_cena_veus(float a, float forca) {
  static const float LADO_P[] = { 0, .5f, 1 }, PE_P[] = { 0, .6f, 1 };
  static const float LADO_A[] = { 230, 140, 38 }, PE_A[] = { 0, 217, 255 };
  unsigned base = (ajustes_vidro() ? NV_C_BG : NV_C_BG_NEUTRAL) & ~255u, lado[3], pe[3];
  for (int i = 0; i < 3; i++) {
    lado[i] = base | (unsigned)(fminf(255, LADO_A[i] * forca) * a + .5f);
    pe[i] = base | (unsigned)(PE_A[i] * a + .5f);
  }
  // Os chips do alto tambem precisam de chao quando a cena e clara.
  { static const float ALTO_P[] = { 0, 1 };
    const unsigned alto[2] = { base | (unsigned)(120 * a + .5f), base };
    gfx_degrade((GfxRect){ 0, 0, NV_TELA_W, 300.0f }, 0, 0, 2, ALTO_P, alto); }
  gfx_degrade((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, 1, 3, LADO_P, lado);
  gfx_degrade((GfxRect){ 0, 380.0f, NV_TELA_W, NV_TELA_H - 380.0f }, 0, 0, 3, PE_P, pe);
}

// `url` e a cena que se quer agora; troca quando a imagem chega. "" = sem cena.
static inline void f07_cena_desenhar(F07Cena *c, const char *url, float forca, float dt, float a) {
  float total = 0;
  corviva_definir(url, CORVIVA_DETALHE);   // o botao em foco leva a cor da cena, como na pagina do titulo
  int outra = strcmp(url, c->url[c->vez]) != 0, pronta = !url[0] || tex_obter_hero(url);
  // Imagem que demora: a cena do titulo anterior apaga em vez de mentir.
  c->espera = outra && !pronta ? c->espera + dt : 0;
  int apagar = outra && !pronta && c->url[c->vez][0] && (dt <= 0 || c->espera > .35f);
  if (apagar) url = "";
  if (outra && (pronta || apagar)) {
    // A de baixo herda o que se ve agora, para a troca no meio de outra nao dar salto.
    float q = fmaxf(0, fminf(1, c->k.x)), velha = c->url[!c->vez][0] ? c->base : 0;
    if (c->url[c->vez][0]) { c->base = 1 - (1 - velha) * (1 - q); c->vez = !c->vez; }
    else c->base = velha * (1 - q);   // ainda apagando: ela fica embaixo, a nova entra por cima
    snprintf(c->url[c->vez], sizeof c->url[0], "%s", url);
    c->k = nv_mola(0, (NvCurva){6, 1});
    nv_mola_vai(&c->k, 1, (NvCurva){6, 1});
  }
  nv_mola_anda(&c->k, dt, dt <= 0 || ajustes_animacoes_reduzidas());   // relogio parado: troca direta
  float k = fmaxf(0, fminf(1, c->k.x));
  int sai = !c->url[c->vez][0];      // sem cena nova: a antiga apaga junto com os veus
  for (int i = 0; i < 2; i++) {
    const char *u = c->url[i ? c->vez : !c->vez];
    float v = i ? k : k < 1 ? c->base * (sai ? 1 - k : 1) : 0;
    GLuint t = u[0] && v > .002f ? tex_obter_hero(u) : 0;
    if (!t) { if (i && !sai) total *= 1 - k; continue; }
    gfx_tex_aspect_atual = tex_aspecto(u);
    gfx_rect((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, t, GFX_ARTE_M6, 0, 0, 0, 0, 1, 1, 1, a * v);
    gfx_tex_aspect_atual = 0;
    total = fmaxf(total, v);
  }
  if (total > .002f) f07_cena_veus(a * total, forca);
}
#endif
