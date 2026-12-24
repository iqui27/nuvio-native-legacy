/* Adaptadores dos dublês de render e perfil já usados pelos testes legados. */
#include "ajustes.h"
#include "botoes.h"
#include "gfx.h"
#include "text.h"

#if defined(C5_VOZ_CORE) || defined(C5_FRASE_TV_CORE)
/* O QR e o upload rodam pelo caminho real; o teste não cria contexto GL. */
int perftv_enabled, perftv_uploads;

void glGenTextures(GLsizei n, GLuint *ids) {
  for (GLsizei i = 0; i < n; i++) ids[i] = (GLuint)i + 1;
}
void glDeleteTextures(GLsizei n, const GLuint *ids) { (void)n; (void)ids; }
void glBindTexture(GLenum alvo, GLuint id) { (void)alvo; (void)id; }
void glPixelStorei(GLenum param, GLint valor) { (void)param; (void)valor; }
void glTexParameteri(GLenum alvo, GLenum param, GLint valor) {
  (void)alvo; (void)param; (void)valor;
}
#undef glTexImage2D
void glTexImage2D(GLenum alvo, GLint nivel, GLint formato_interno, GLsizei w, GLsizei h,
                  GLint borda, GLenum formato, GLenum tipo, const void *pixels) {
  (void)alvo; (void)nivel; (void)formato_interno; (void)w; (void)h;
  (void)borda; (void)formato; (void)tipo; (void)pixels;
}
#endif

#ifdef C5_VOZ_CORE
#include "celular.h"

/* A suíte de voz não tem companion. A suíte de frase liga celular.c. */
int celular_disponivel(void) { return 0; }
int celular_conectado(void) { return 0; }
int celular_estado(void) { return CEL_PARADO; }
int celular_abrir_digitar(const char *texto) { (void)texto; return 0; }
const char *celular_url(void) { return ""; }
int celular_pegar(char *texto, size_t cap) { (void)texto; (void)cap; return 0; }
void celular_fechar(void) {}
#endif

#ifdef C5_VAI
#include "fluxo09_c5_regressao_vai.h"
#include <stdlib.h>

int diagDaHome;

/* A suíte usa o despacho de Contas. Um disparo de Diagnóstico é inesperado. */
void diagnostico_abrir_velocidade(void) { abort(); }

/* O dublê legado exige três ponteiros; a implementação real aceita NULL. */
float __real_ajustes_acento_tinta(float *r, float *g, float *b);
float __wrap_ajustes_acento_tinta(float *r, float *g, float *b) {
  float cr, cg, cb;
  return __real_ajustes_acento_tinta(r ? r : &cr, g ? g : &cg, b ? b : &cb);
}
float gfx_opacidade_grupo = 1.0f;

void gfx_luz_canto(GfxRect r, float raio, float x, float y, float alcance,
                   float cr, float cg, float cb, float ca) {
  (void)r; (void)raio; (void)x; (void)y; (void)alcance;
  (void)cr; (void)cg; (void)cb; (void)ca;
}
#endif

int ajustes_relogio_12h(void) { return 0; }
unsigned ajustes_tinta_sobre_acento(void) { return NV_C_ACCENT_INK >> 8; }

/* Fracos: a suíte que liga o arquivo de produção fica com o dele. */
__attribute__((weak)) unsigned gfx_mat_foco_tinta(void) { return NV_C_ACCENT_INK; }
__attribute__((weak)) int layout_modo_mobile(void) { return 0; }
__attribute__((weak)) void menu_avatar_d21(float x, float y, float size, float alpha) {
  (void)x; (void)y; (void)size; (void)alpha;
}

void gfx_material_tv(GfxRect r, float raio, int papel, float a) {
  if (r.w <= 0.0f || r.h <= 0.0f || a <= 0.001f) return;
  if (papel == GFX_MAT_FOCO) {
    float cr, cg, cb;
    ajustes_acento(&cr, &cg, &cb);
    gfx_cor(r, raio, cr, cg, cb, a);
  } else if (ajustes_vidro()) {
    gfx_vidro_painel(r, raio, GFX_TOK_A(NV_C_GLASS_MODAL), a);
  } else {
    gfx_cor(r, raio, GFX_TOK_RGB(NV_C_SOLID_INFO), a);
  }
}

void txt_desenhar_tom(TxtLinha l, float x, float y, float r, float g, float b, float alpha) {
  (void)r; (void)g; (void)b;
  if (x != -1.0f) txt_desenhar_alpha(l, x, y, alpha);
}

#ifndef C5_SENSE
TxtLinha txt_linha_corta_bruta(TxtEstilo estilo, const char *s, int r, int g, int b,
                              int a, float max_w) {
  return txt_linha_corta(estilo, s, r, g, b, a, max_w);
}

float txt_bloco_bruto(TxtEstilo estilo, const char *s, int r, int g, int b, float x,
                     float y, float w, float leading, float alfa, int max_linhas) {
  return txt_bloco(estilo, s, r, g, b, x, y, w, leading, alfa, max_linhas);
}
#else
#include "ilha.h"
#include "perfis.h"
#include <pthread.h>
#include <stdlib.h>

float gfx_opacidade_grupo = 1.0f;

void ajustes_acento(float *r, float *g, float *b) {
  if (r) *r = 0.07f;
  if (g) *g = 0.94f;
  if (b) *b = 1.0f;
}

float ajustes_acento_tinta(float *r, float *g, float *b) {
  return botao_cor_foco(r, g, b);
}

float txt_bloco_corta_bruto(TxtEstilo estilo, const char *s, int r, int g, int b,
                           float x, float y, float w, float leading, float alfa,
                           int max_linhas) {
  return txt_bloco_bruto(estilo, s, r, g, b, x, y, w, leading, alfa, max_linhas);
}

void gfx_anel_fora(GfxRect r, float raio, float folga, float esp,
                  float cr, float cg, float cb, float ca) {
  GfxRect externo = {r.x - folga, r.y - folga, r.w + 2 * folga, r.h + 2 * folga};
  gfx_anel(externo, raio, esp, cr, cg, cb, ca);
}

/* Como em gfx.c: o recorte de dentro cruza com o ativo e a volta o restaura. */
extern GfxRect g_recorte;
GfxRecorteAnt gfx_recorte_dentro(float x, float y, float w, float h) {
  GfxRect f = g_recorte;
  GfxRecorteAnt ant = {f.w > 0.0f, {(int)f.x, (int)f.y, (int)f.w, (int)f.h}};
  if (ant.ativo) {
    float dx = x + w < f.x + f.w ? x + w : f.x + f.w, dy = y + h < f.y + f.h ? y + h : f.y + f.h;
    if (x < f.x) x = f.x;
    if (y < f.y) y = f.y;
    w = dx > x ? dx - x : 0.0f;
    h = dy > y ? dy - y : 0.0f;
  }
  gfx_recorte(x, y, w, h);
  return ant;
}

void gfx_recorte_voltar(GfxRecorteAnt ant) {
  if (ant.ativo) gfx_recorte((float)ant.box[0], (float)ant.box[1], (float)ant.box[2], (float)ant.box[3]);
  else gfx_sem_recorte();
}

/* Render isolado sem FBO. O código de produção escolhe o caminho alternativo. */
int gfx_mini_ativo(void) { return 0; }
int gfx_mini_alvo(GfxMini *m, int w, int h) { (void)m; (void)w; (void)h; return 0; }
void gfx_mini_liberar(GfxMini *m) { (void)m; }
void gfx_mini_comecar(GfxMini *m, float x, float y, float escala) {
  (void)m; (void)x; (void)y; (void)escala;
  abort();
}
void gfx_mini_terminar(void) { abort(); }
void gfx_mini_desenhar(const GfxMini *m, GfxRect r, float raio, float a) {
  (void)m; (void)r; (void)raio; (void)a;
  abort();
}

/* Palco do Sense (pranchas de 22/12): materiais e tracking. As medidas de texto
 * passam pelos mesmos dublês da suíte; o que é só pintura não faz nada. */
GfxRect c5PalcoSense;
int ajustes_vidro_contorno(void) { return 0; }
/* O foco cresce por transformacao (gfx_item_ini): as medidas da suite sao as do repouso. */
GfxTransforma gfx_transforma_ler(void) { return (GfxTransforma){0}; }
void gfx_transforma_por(GfxTransforma t) { (void)t; }
void gfx_transformar_sobre(float cx, float cy, float s, float dx, float dy) {
  (void)cx; (void)cy; (void)s; (void)dx; (void)dy;
}
int ajustes_relogio_ligado(void) { return 1; }
GfxRect ilha_relogio_repouso(void) { return (GfxRect){1740.0f, 32.0f, 132.0f, 56.0f}; }
void txt_estilo_medidas(TxtEstilo estilo, int *corpo, int *peso) {
  (void)estilo;
  if (corpo) *corpo = 20;
  if (peso) *peso = 400;
}
float txt_tracking(TxtEstilo estilo, const char *s, int r, int g, int b,
                   float x, float y, float alpha, float tracking) {
  TxtLinha l = txt_linha(estilo, s, r, g, b, 255);
  (void)tracking;
  if (x != -1.0f) txt_desenhar_alpha(l, x, y, alpha);
  return (float)l.w;
}
void gfx_arco(GfxRect r, float esp, float ini, float frac,
              float cr, float cg, float cb, float ca) {
  (void)r; (void)esp; (void)ini; (void)frac; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_sombra_caixa(GfxRect card, float raioPx, float dx, float dy, float blur, unsigned cor) {
  /* a sombra de 60 e a do palco: guarda o retangulo que a tela desenhou */
  if (blur == 60.0f) c5PalcoSense = card;
  (void)raioPx; (void)dx; (void)dy; (void)cor;
}
void gfx_degrade(GfxRect r, float raioPx, int horizontal, int n, const float *pos, const unsigned *cor) {
  (void)r; (void)raioPx; (void)horizontal; (void)n; (void)pos; (void)cor;
}
void gfx_girar(float rad, float cx, float cy) { (void)rad; (void)cx; (void)cy; }
void gfx_sem_girar(void) {}
void gfx_vidro_material(GfxRect r, float raio, float dens, float a) {
  (void)r; (void)raio; (void)dens; (void)a;
}
__attribute__((weak)) void ilhaacao_botao(int b) { (void)b; }
void gfx_cascata(float amp, float t, float atraso, float dur) { (void)amp; (void)t; (void)atraso; (void)dur; }
int gfx_sense_luz(GfxRect r, float raioPx, float fase, const float a[4], const float b[4], const float c[4], const float d[4], float op) {
  (void)r; (void)raioPx; (void)fase; (void)a; (void)b; (void)c; (void)d; (void)op; return 0;
}
int gfx_sense_marca(GfxRect r, float giro, float abre, float pulso, float op) { (void)r; (void)giro; (void)abre; (void)pulso; (void)op; return 0; }
int gfx_sense_fluxo(GfxRect r, float raioPx, float fase, int field, float a) {
  (void)r; (void)raioPx; (void)fase; (void)field; (void)a;
  return 1;
}
int gfx_sense_material(GfxRect r, float raioPx, int mat, float still, float p1, float p2, float a) {
  (void)r; (void)raioPx; (void)mat; (void)still; (void)p1; (void)p2; (void)a;
  return 1;
}

static pthread_mutex_t sessao = PTHREAD_MUTEX_INITIALIZER;

int perfis_sessao_travar(uint64_t geracao) {
  pthread_mutex_lock(&sessao);
  if (perfis_sessao_atual(geracao)) return 1;
  perfis_sessao_destravar();
  return 0;
}

void perfis_sessao_destravar(void) { pthread_mutex_unlock(&sessao); }
#endif
