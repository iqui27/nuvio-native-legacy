#include "farolvozui.h"
#include "farolbusca.h"
#include "celular.h"
#include "sistexto.h"
#include "perfis.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

/* Serviços externos ao modal. Normalização e máquina de estados são reais. */
static int qrOk = 1, qrOpen, qrStarts, qrConnected, qrState = CEL_ESPERANDO;
static int imeOk = 1, stOpen, stResult, back, opened, posts, cancels;
static int samsung, rm;
static Uint32 now;
static const char *qrText, *stText;
static FarolBuscaInfo search;
static uint64_t openedGeneration;

int ajustes_animacoes_reduzidas(void) { return rm; }
int celular_disponivel(void) { return 0; }
int texto_sistema_voz_pelo_teclado(void) { return samsung; }
int celular_abrir_digitar(const char *s) { assert(s && s[0]); qrStarts++; return qrOpen = qrOk; }
void celular_fechar(void) { qrOpen = qrConnected = 0; }
int celular_estado(void) { return qrOpen ? qrState : CEL_PARADO; }
int celular_conectado(void) { return qrConnected; }
const char *celular_url(void) { return qrOpen ? "http://192.0.2.1:47802/abcd4821" : ""; }
int celular_pegar(char *dst, size_t n) {
  if (!qrOpen || !qrText) return 0;
  snprintf(dst, n, "%s", qrText);
  qrText = NULL;
  return 1;
}
int st_voz_disponivel(void) { return samsung; }
int st_ime_disponivel(void) { return 0; }
int st_voz_iniciar(int d) { assert(d == ST_BUSCA); return stOpen = 1; }
void st_voz_teclado_inicial(const char *s) { (void)s; }
int st_ime_abrir(int d, const char *s, int max) {
  assert(d == ST_BUSCA && s && max == FAROL_BUSCA_FRASE_MAX);
  return stOpen = imeOk;
}
void st_ime_tipo(int t) { assert(t == ST_IME_TEXTO); }
#ifndef NV_FV_RENDER
void st_ime_rotulo(const char *s) { assert(s && s[0]); }
const char *i18n(const char *s) { return s; }
#endif
void st_fechar(int d) { assert(d == ST_BUSCA); stOpen = stResult = 0; }
int st_evento(const SDL_Event *e) { (void)e; return 0; }
const char *st_aviso(void) { return ""; }
int st_ler_valor(int d, char *dst, size_t n, int *valor) {
  assert(d == ST_BUSCA && stOpen);
  int r = stResult;
  *valor = stText != NULL;
  snprintf(dst, n, "%s", stText ? stText : "");
  stResult = 0;
  return r;
}
int farolbusca_pedir(const char *frase) {
  assert(frase[0]);
  posts++;
  search.geracao++;
  search.estado = FB_BUSCANDO;
  return 1;
}
void farolbusca_cancelar(void) { cancels++; search.estado = FB_CANCELADO; }
FarolBuscaEstado farolbusca_estado(FarolBuscaInfo *out) { *out = search; return search.estado; }
int farolachaui_abrir_busca_geracao(const char *frase, uint64_t geracao) {
  assert(frase[0] && search.estado == FB_PRONTO && search.geracao == geracao);
  openedGeneration = geracao;
  return 1;
}

static void tecla(SDL_Keycode k, int repeat) {
  SDL_Event e = { .key = { .type = SDL_KEYDOWN, .repeat = repeat, .keysym = { .sym = k } } };
  farolvozui_evento(&e, &back, &opened);
}

static void quadro(void) {
  farolvozui_atualizar(0.016f, now += 16, &opened, &back);
}

#ifndef NV_FV_RENDER
#include "gfx.h"
void gfx_mini_liberar(GfxMini *m) { (void)m; assert(!"não há FBO no teste de lógica"); }

int main(void) {
  farolvozui_teste_modos(0, 0, 1);
  assert(farolvozui_abrir(17));
  assert(farolvozui_estado() == FV_QR && qrStarts == 1 && qrOpen);
  assert(farolvozui_modo_atual() == FV_MODO_QR);
  quadro();
  assert(farolvozui_estado() == FV_QR && posts == 0);
  qrText = "  ação\t curta  ";
  quadro();
  assert(farolvozui_estado() == FV_REVISAO && !qrOpen && posts == 0);
  assert(!strcmp(farolvozui_frase(), "ação curta"));
  tecla(SDLK_RETURN, 1);
  assert(farolvozui_estado() == FV_REVISAO && posts == 0);
  tecla(SDLK_RETURN, 0);
  assert(posts == 1 && farolvozui_estado() == FV_BUSCANDO);
  tecla(SDLK_ESCAPE, 0);
  assert(cancels == 1 && back && !farolvozui_ativo());
  search.estado = FB_PRONTO;
  quadro();
  assert(!opened && !openedGeneration && farolvozui_volta_fase() == 17);

  assert(farolvozui_abrir(17));
  assert(farolvozui_estado() == FV_QR && qrStarts == 2);
  qrState = CEL_EXPIROU;
  quadro();
  assert(farolvozui_estado() == FV_AVISO && !qrOpen);
  tecla(SDLK_RETURN, 0);
  assert(farolvozui_estado() == FV_QR && qrStarts == 3);
  farolvozui_fechar();

  qrOk = 0;
  assert(farolvozui_abrir(17) && farolvozui_estado() == FV_AVISO && !qrOpen);
  qrOk = 1;
  assert(farolvozui_abrir_texto("uma comédia", 17));
  assert(farolvozui_estado() == FV_REVISAO && posts == 1);
  tecla(SDLK_RETURN, 0);
  assert(farolvozui_estado() == FV_BUSCANDO && posts == 2);
  search.estado = FB_PRONTO;
  search.geracao--;
  quadro();
  assert(!opened && farolvozui_estado() == FV_BUSCANDO);
  search.geracao++;
  quadro();
  assert(opened && openedGeneration == search.geracao && !farolvozui_ativo());
  assert(farolvozui_abrir_texto("busca substituída", 24));
  tecla(SDLK_RETURN, 0);
  assert(posts == 3 && farolvozui_estado() == FV_BUSCANDO);
  search.geracao++;
  quadro();
  assert(back && !opened && !farolvozui_ativo() && cancels == 1);
  assert(farolvozui_abrir_texto("outra busca substituída", 24));
  tecla(SDLK_RETURN, 0);
  assert(posts == 4 && farolvozui_estado() == FV_BUSCANDO);
  search.geracao++;
  tecla(SDLK_ESCAPE, 0);
  assert(back && !farolvozui_ativo() && cancels == 1);


  farolvozui_teste_modos(1, 0, 1);
  assert(farolvozui_abrir(9) && farolvozui_estado() == FV_OUVINDO);
  stText = "um suspense";
  stResult = ST_TEXTO;
  quadro();
  assert(!strcmp(farolvozui_parcial(), stText) && posts == 4);
  stResult = ST_FIM;
  quadro();
  assert(farolvozui_estado() == FV_REVISAO && !stOpen && posts == 4);
  farolvozui_fechar();
  farolvozui_teste_modos(0, 0, 1);
  qrState = CEL_ESPERANDO;
  assert(farolvozui_abrir(17) && farolvozui_estado() == FV_QR);
  Uint32 inicio = UINT32_MAX - 400;
  farolvozui_atualizar(0, inicio, &opened, &back);
  farolvozui_atualizar(0, inicio + 19999u, &opened, &back);
  assert(farolvozui_foco() == FV_FOCO_VOLTAR);
  qrConnected = 1;
  farolvozui_atualizar(0, inicio + 20000u, &opened, &back);
  assert(farolvozui_foco() == FV_FOCO_VOLTAR);
  qrConnected = 0;
  farolvozui_atualizar(0, inicio + 20000u, &opened, &back);
  assert(farolvozui_foco() == FV_FOCO_FALAR && qrOpen);
  int tentativas = qrStarts;
  tecla(SDLK_RETURN, 1);
  assert(qrOpen && qrStarts == tentativas);
  tecla(SDLK_RETURN, 0);
  assert(qrOpen && qrStarts == tentativas + 1 && farolvozui_foco() == FV_FOCO_VOLTAR);
  qrState = CEL_FALHOU;
  quadro();
  assert(farolvozui_estado() == FV_AVISO && !qrOpen);
  tecla(SDLK_ESCAPE, 0);
  assert(back && !farolvozui_ativo());
  farolvozui_teste_modos(0, 1, 0);
  imeOk = 0;
  assert(farolvozui_abrir(0) && farolvozui_estado() == FV_AVISO);
  imeOk = 1;
  tecla(SDLK_RETURN, 0);
  assert(farolvozui_estado() == FV_DIGITANDO);
  farolvozui_reset();
  farolvozui_teste_modos(-1, -1, -1);
  assert(!farolvozui_disponivel()); /* Bloqueio Linux de produção. */
  puts("PASS fluxo09 C5 sem C4: QR, IME, voz, confirmação, retorno e geração");
}
#endif
