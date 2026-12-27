#include "sensepag.h"
#include "ajustes.h"
#include "anim.h"
#include "catalogo.h"
#include "dados.h"
#include "diario.h"
#include "farol.h"
#include "farolacha.h"
#include "farolfio.h"
#include "farolpeca.h"
#include "farolsinal.h"
#include "fileiras.h"
#include "gfx.h"
#include "home.h"
#include "homefil.h"
#include "idioma.h"
#include "layout.h"
#include "modal21.h"
#include "nv_tokens.h"
#include "perfis.h"
#include "ponteiro.h"
#include "progresso.h"
#include "salvos.h"
#include "seguro.h"
#include "sensefatos.h"
#include "tex_cache.h"
#include "text.h"
#include "usofil.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define W0 11.5f                 // a mola de tudo que se desloca (anim_mola2)
typedef struct { float x, v; } Mola;
static struct { int qual, fechando, armado, pedido, tocar; float t, op, dt; FarolDica alvo; } P;

static float lim(float v) { return anim_clamp(v, 0, 1); }
static float suave(float t) { t = lim(t); return t * t * (3.0f - 2.0f * t); }
static int   red(void) { return ajustes_animacoes_reduzidas(); }
static float ate(Mola *m, float alvo, float w) { if (red()) { m->x = alvo; m->v = 0; } else m->x = anim_mola2(&m->v, m->x, alvo, P.dt, w); return m->x; }
static void  cor(GfxRect r, float raioPx, unsigned c, float a) { if (a > 0.003f) gfx_cor(r, raioPx > 0 ? fminf(raioPx / r.h, 0.5f) : 0.0f, GFX_TOK_RGB(c), GFX_TOK_A(c) * a); }
static void  luz(GfxRect r, float raio, int horizontal, float a) {   // gelo a lavanda
  static const float pos[2] = { 0, 1 }; static const unsigned c[2] = { 0xDCEBFFFFu, 0x8F9FEEFFu }; const float og = gfx_opacidade_grupo;
  if (a <= 0.003f || r.w < 1 || r.h < 1) return;
  gfx_opacidade_grupo = og * a; gfx_degrade(r, fminf(raio, fminf(r.w, r.h) * 0.5f), horizontal, 2, pos, c); gfx_opacidade_grupo = og;
}
enum { EM_ESQ, EM_DIR, EM_MEIO };
static float tx(TxtEstilo e, const char *s, float x, float cy, int em, float larg, unsigned c, float a) {
  if (!s || !s[0]) return 0;
  TxtLinha l = txt_linha_corta_bruta(e, s, (int)(c >> 24), (int)(c >> 16 & 255), (int)(c >> 8 & 255), 255, larg);
  if (a > 0.004f) txt_desenhar_alpha(l, em == EM_DIR ? x - (float)l.w : em == EM_MEIO ? x - (float)l.w * 0.5f : x, cy - (float)l.h * 0.5f, a * GFX_TOK_A(c));
  return (float)l.w;
}
static int arte(const char *u, float larg, GLuint *t, float *asp) { *t = u && u[0] ? tex_obter_larg(u, larg) : 0; *asp = *t ? tex_aspecto(u) : 0; return *t && *asp > 0; }
static void capa(const char *u, GfxRect r, float raio, float a) { GLuint t; float p; if (a <= 0.004f) return; if (arte(u, r.w < 160 ? 160 : r.w, &t, &p)) gfx_arte_cover(r, t, p, raio, 0, a); else cor(r, raio, NV_C_SENSE_BRANCO_08, a); }
static int logoEm(const char *u, float x, float base, float lw, float lh, float a) {
  GLuint t = u && u[0] ? tex_obter_logo_larg(u, lw) : 0; const float p = t ? tex_aspecto(u) : 0; float w = lw, h;
  if (p <= 0) return 0;
  h = w / p; if (h > lh) { h = lh; w = h * p; }
  { const GfxRect r = { x, base - h, w, h }; if (tex_marca_escura(u) == 1) { gfx_tex_aspect_atual = 0; gfx_rect(r, t, GFX_MARCA, 0, 0, 0, 0, 1, 1, 1, a); } else gfx_logo(r, t, a); }
  return 1;
}
static void titulo(const char *logo, const char *nome, float x, float base, float lw, float lh, float a) { if (!logoEm(logo, x, base, lw, lh, a)) tx(TXT_CB_32B, nome, x, base - 20, EM_ESQ, lw * 1.9f, NV_C_GLASS_FG, a); }
static void marca(float x, float y, float k, float giro, float a) { gfx_sense_marca((GfxRect){ x, y, k, k }, giro, 0, 0, a); }
static void cabecalho(const char *t, const char *sub, float a) { marca(120, 100, 40, 1.0f - suave(P.t / 0.62f), a); tx(TXT_VOD_46B, t, 176, 120, EM_ESQ, 1300, NV_C_GLASS_FG, a); tx(TXT_V3_SUB, sub, 120, 176, EM_ESQ, 1500, NV_C_GLASS_FG_88, a); }
static void fundo(const char *u, float a) {   // a sala: escura, com a cor da arte em foco
  cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, NV_C_SENSE_PAGINA, a); (void)u;
}
static void hora(char *b, size_t n, long long epoch) { time_t t = (time_t)epoch; struct tm tm; localtime_r(&t, &tm); snprintf(b, n, "%02d:%02d", tm.tm_hour, tm.tm_min); }
static void duracao(char *b, size_t n, int min) { if (min < 60) snprintf(b, n, i18n("%d min"), min); else snprintf(b, n, "%d h %02d", min / 60, min % 60); }
static float botao(const char *ic, const char *s, float x, float y, float h, float foco, float a, int l, int c, void (*fo)(int, int), void (*at)(int, int)) {
  const TxtEstilo e = h > 60 ? TXT_G23B : TXT_G21B; TxtLinha t = txt_linha_corta_bruta(e, s, 255, 255, 255, 255, 500); const float ki = ic ? 24.0f + 12.0f : 0, w = (float)t.w + ki + 60.0f, k = 1.0f + 0.03f * foco, q = anim_mistura(0.95f, 0.05f, modal21_tinta(foco)); GfxRect r = { x - w * (k - 1) * .5f, y - h * (k - 1) * .5f, w * k, h * k };
  cor(r, h, NV_C_SENSE_BRANCO_11, a * (1 - foco)); cor(r, h, NV_C_GLASS_FG, a * foco);
  if (ic) gfx_icone((GfxRect){ x + 30, y + (h - 24) * .5f, 24, 24 }, ic, q, q, q, a);
  txt_desenhar_tom(t, x + 30 + ki, y + (h - (float)t.h) * .5f, q, q, q, a);
  if (fo) ponteiro_alvo(x, y, w, h, fo, at, l, c);
  return w;
}
// O fio: pontos de uma cubica, para gfx_sense_fio.
static void cub(float *o, int *n, float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3, int q) {
  if (!*n) { o[0] = x0; o[1] = y0; *n = 1; }
  for (int i = 1; i <= q && *n < GFX_FIO_MAX; i++) { const float t = (float)i / (float)q, u = 1 - t, a = u * u * u, b = 3 * u * u * t, c = 3 * u * t * t, d = t * t * t; o[*n * 2] = a * x0 + b * x1 + c * x2 + d * x3; o[*n * 2 + 1] = a * y0 + b * y1 + c * y2 + d * y3; ++*n; }
}
static int perfil(void) { return perfis_ativo() > 0 ? perfis_ativo() : 1; }
static void pedir(const char *imdb, const char *tipo, const char *tit, const char *poster, int T, int E, int tocar) {
  FarolDica *d = &P.alvo; memset(d, 0, sizeof *d);
  d->ativa = d->focavel = 1; d->perfil = perfil(); d->dia = faroldica_dia_atual(); d->acao = tocar ? FP_ACAO_TOCAR : FP_ACAO_ABRIR; d->tocavel = tocar; snprintf(d->id, sizeof d->id, "pagina");
  snprintf(d->alvo, sizeof d->alvo, "%s", imdb); snprintf(d->alvoTipo, sizeof d->alvoTipo, "%s", tipo); snprintf(d->alvoTitulo, sizeof d->alvoTitulo, "%s", tit ? tit : ""); snprintf(d->alvoPoster, sizeof d->alvoPoster, "%s", poster ? poster : ""); d->alvoTemporada = T; d->alvoEpisodio = E;
  P.pedido = 1; P.tocar = tocar; P.fechando = 1;
}
// Um titulo com o que as paginas mostram dele, copiado: o catalogo pode trocar por baixo.
typedef struct { char imdb[64], tipo[8], nome[160], fundo[512], logo[512], poster[512], sinopse[420]; int min; } Tit;
static void deItem(Tit *t, const CatItem *c) {
  memset(t, 0, sizeof *t);
  snprintf(t->imdb, sizeof t->imdb, "%s", c->imdb); snprintf(t->tipo, sizeof t->tipo, "%s", c->tipo); snprintf(t->nome, sizeof t->nome, "%s", c->titulo); snprintf(t->fundo, sizeof t->fundo, "%s", c->backdrop); snprintf(t->logo, sizeof t->logo, "%s", c->logo);
  snprintf(t->poster, sizeof t->poster, "%.*s", (int)sizeof t->poster - 1, c->poster); snprintf(t->sinopse, sizeof t->sinopse, "%.*s", (int)sizeof t->sinopse - 1, c->sinopse); t->min = strcmp(c->tipo, "series") ? farolacha_minutos_meta(c->meta) : 0;
}
static void deId(Tit *t, const char *id, int serie) {
  const int k = cat_indice_por_imdb(id); const CatItem *c = k >= 0 ? cat_item(k) : NULL;
  if (c && !strcmp(c->imdb, id)) deItem(t, c); else { memset(t, 0, sizeof *t); snprintf(t->imdb, sizeof t->imdb, "%s", id); snprintf(t->tipo, sizeof t->tipo, "%s", serie ? "series" : "movie"); diario_nome(id, t->nome, sizeof t->nome, NULL, t->poster, sizeof t->poster); }
  if (strncmp(id, "tt", 2)) return;
  if (!t->fundo[0]) snprintf(t->fundo, sizeof t->fundo, "https://images.metahub.space/background/medium/%s/img", id);
  if (!t->logo[0]) snprintf(t->logo, sizeof t->logo, "https://images.metahub.space/logo/medium/%s/img", id);
}

#include "sensepag_duelo.inc"
#include "sensepag_semana.inc"
#include "sensepag_noite.inc"
#include "sensepag_home.inc"
#include "sensepag_descanso.inc"

int sensepag_abrir(int q) {
  int ok = 0;
  if (P.qual) return 0;
  ok = q == SPG_DUELO ? duAbrir() : q == SPG_SEMANA ? seAbrir() : q == SPG_NOITE ? noAbrir() : q == SPG_HOME ? hoAbrir() : 0;
  printf("[sense] pagina %d abriu=%d\n", q, ok); fflush(stdout);
  if (!ok) return 0;
  P.qual = q; P.fechando = P.armado = P.pedido = 0; P.t = P.op = 0;
  return 1;
}
int  sensepag_aberta(void) { return P.qual; }
void sensepag_esquecer(void) { memset(&P, 0, sizeof P); memset(&Ho, 0, sizeof Ho); memset(&Des, 0, sizeof Des); memset(&E7, 0, sizeof E7); memset(&Nt, 0, sizeof Nt); memset(&Seg, 0, sizeof Seg); memset(&Ds, 0, sizeof Ds); duN = 0; }
void sensepag_fechar(void) { P.qual = 0; }
int  sensepag_pediu(FarolDica *d, int *tocar) { if (!P.pedido || P.qual) return 0; P.pedido = 0; *d = P.alvo; *tocar = P.tocar; return 1; }
void sensepag_evento(const SDL_Event *e) {
  if (!P.qual || (e->type != SDL_KEYDOWN && e->type != SDL_KEYUP)) return;
  const int k = e->key.keysym.sym, ok = k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE, volta = k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE || e->key.keysym.scancode == NV_SCANCODE_BACK; int t = 0;
  // O OK que abriu a pagina nao escolhe nada nela: so vale o que desceu aqui.
  if (ok) { if (e->type == SDL_KEYDOWN) { if (!e->key.repeat) P.armado = !P.fechando && P.t > 0.25f; return; } if (!P.armado || P.fechando) return; P.armado = 0; t = 'o'; }
  else if (e->type != SDL_KEYDOWN || P.fechando) return;
  else if (volta) { if (!e->key.repeat) { P.fechando = 1; } return; }
  else t = k == SDLK_LEFT ? 'e' : k == SDLK_RIGHT ? 'd' : k == SDLK_UP ? 'c' : k == SDLK_DOWN ? 'b' : 0;
  if (!t) return;
  if (P.qual == SPG_DUELO) duTecla(t); else if (P.qual == SPG_SEMANA) seTecla(t); else if (P.qual == SPG_NOITE) noTecla(t); else hoTecla(t);
}
void sensepag_desenhar(void) {
  if (!P.qual) return;
  P.dt = anim_dt_quadro > 0 ? fminf(anim_dt_quadro, 0.05f) : 1.0f / 60.0f; P.t += P.dt;
  P.op = lim(P.op + P.dt / (P.fechando ? -0.16f : 0.24f));
  if (P.fechando && P.op <= 0) { P.qual = 0; return; }
  ponteiro_camada(); gfx_sem_recorte(); gfx_opacidade_grupo = 1.0f;
  if (P.qual == SPG_DUELO) duDesenhar(P.op); else if (P.qual == SPG_SEMANA) seDesenhar(P.op); else if (P.qual == SPG_NOITE) noDesenhar(P.op); else hoDesenhar(P.op);
}

int sensepag_proposta(int pf, int dia, FarolDica *d) {
  time_t ag = time(NULL); struct tm tm; int tipo = 0; localtime_r(&ag, &tm);
  if (hoPronta(pf)) tipo = FD_TIPO_HOME; else if (tm.tm_wday == 0 && seNoites(pf) >= 3) tipo = FD_TIPO_SEMANA; else if ((tm.tm_wday == 5 || tm.tm_wday == 6) && noMontar(pf) >= 2) tipo = FD_TIPO_NOITE;
  if (!tipo) return 0;
  memset(d, 0, sizeof *d); d->tipo = tipo; d->perfil = pf; d->dia = dia; d->acao = FP_ACAO_ESCOLHA;
  if (tipo == FD_TIPO_HOME) { snprintf(d->id, sizeof d->id, "d_home_%d%02d", tm.tm_year + 1900, tm.tm_mon + 1); snprintf(d->fato, sizeof d->fato, "%s", i18n("Sua Home")); snprintf(d->apoio, sizeof d->apoio, "%s", i18n("Para você")); }
  else if (tipo == FD_TIPO_SEMANA) { snprintf(d->id, sizeof d->id, "d_semana_%d", dia); snprintf(d->fato, sizeof d->fato, "%s", i18n("Sua semana")); snprintf(d->apoio, sizeof d->apoio, "%s", i18n("O que ficou em aberto, noite por noite")); }
  else { snprintf(d->id, sizeof d->id, "d_noite_%d", dia); snprintf(d->fato, sizeof d->fato, "%s", i18n("Sua noite")); snprintf(d->apoio, sizeof d->apoio, "%s", i18n("Cabe na noite de hoje")); }
  snprintf(d->l1, sizeof d->l1, "%s", tipo == FD_TIPO_HOME ? i18n("Sua Home do seu jeito") : d->fato); if (tipo == FD_TIPO_HOME) snprintf(d->l2, sizeof d->l2, "%s", i18n("Nada é apagado. Dá para desfazer.")); snprintf(d->icone, sizeof d->icone, "aj_farol");
  return 1;
}
