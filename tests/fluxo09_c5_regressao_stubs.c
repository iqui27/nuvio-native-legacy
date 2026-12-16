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

GfxRecorteAnt gfx_recorte_dentro(float x, float y, float w, float h) {
  gfx_recorte(x, y, w, h);
  return (GfxRecorteAnt){0};
}

void gfx_recorte_voltar(GfxRecorteAnt ant) {
  (void)ant;
  gfx_sem_recorte();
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

static pthread_mutex_t sessao = PTHREAD_MUTEX_INITIALIZER;

int perfis_sessao_travar(uint64_t geracao) {
  pthread_mutex_lock(&sessao);
  if (perfis_sessao_atual(geracao)) return 1;
  perfis_sessao_destravar();
  return 0;
}

void perfis_sessao_destravar(void) { pthread_mutex_unlock(&sessao); }
#endif
