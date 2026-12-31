// TalkBack: toda abertura do teclado do sistema pela busca leva o nome do campo.
// Um binario por tela (-DALVO_*), para chamar os caminhos static. So a tela e
// compilada: o resto do app vira dublê que devolve 0 (ver o .sh).
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <SDL2/SDL.h>

static int celular, disponivel = 1, aberturas, falhas;
static char pendente[320], ultimo[320];

#define layout_modo_mobile    espiao_mobile
#define st_ime_disponivel     espiao_disponivel
#define st_voz_disponivel     espiao_voz
#define st_abre_sozinho       espiao_abre_sozinho
#define st_teclado_modo       espiao_modo
#define st_ime_rotulo         espiao_rotulo
#define st_ime_abrir          espiao_abrir
#define st_ler                espiao_ler
#define st_ler_valor          espiao_ler_valor
#if defined(ALVO_BUSCA)
#include "../src/busca.c"
#elif defined(ALVO_SPOT)
#include "../src/spotlight.c"
#elif defined(ALVO_VOZ)
#include "../src/farolvozui.c"
#else
#include "../src/farolescolhaui.c"
#endif

const char *i18n(const char *s) { return s; }
float nv_layout_w = 1920.0f, nv_layout_h = 1080.0f;
#ifndef nv_inset_b
float nv_inset_b;
#endif

const char *teclado_alfabeto(void) { return "abcdef"; }   // o teclado do app monta ao entrar
int espiao_mobile(void) { return celular; }
int espiao_disponivel(void) { return disponivel; }
int espiao_voz(void) { return 0; }
int espiao_abre_sozinho(void) { return 1; }
int espiao_modo(void) { return 0; }
void espiao_rotulo(const char *s) { snprintf(pendente, sizeof pendente, "%s", s ? s : ""); }
// Como o sistexto de verdade: o rotulo vale para UMA abertura.
int espiao_abrir(int d, const char *inicial, int max) {
  (void)d; (void)inicial; (void)max;
  memcpy(ultimo, pendente, sizeof ultimo);
  pendente[0] = 0;
  aberturas++;
  return 1;
}
int espiao_ler(int d, char *dst, size_t n) { (void)d; if (n) dst[0] = 0; return ST_PEDE_TECLADO; }
int espiao_ler_valor(int d, char *dst, size_t n, int *valor) {
  *valor = 0;
  return espiao_ler(d, dst, n);
}

static void conferir(const char *caminho, const char *tv) {
  const char *quer = celular ? "" : tv;
  int ok = aberturas == 1 && !strcmp(ultimo, quer) && !pendente[0];
  printf("%s %s %s: rotulo \"%s\" (esperado \"%s\", aberturas %d)\n", ok ? "PASS" : "FAIL",
         celular ? "celular" : "TV", caminho, ultimo, quer, aberturas);
  falhas += !ok;
  aberturas = 0;
  ultimo[0] = pendente[0] = 0;
}

int main(void) {
  for (celular = 0; celular < 2; celular++) {
#if defined(ALVO_BUSCA)
    const char *nome = i18n("Buscar filmes e séries");
    busca_iniciar(); conferir("busca ao entrar", nome);
    campoFoco = 1; campoOk(); conferir("busca OK no campo", nome);
    voltarCampo(); conferir("busca volta ao campo", nome);
    busca_atualizar(1.0f / 60.0f, SDL_GetTicks()); conferir("busca ditado pede teclado", nome);
#elif defined(ALVO_SPOT)
    abrirTecladoSis(); conferir("spotlight", i18n("Buscar filmes, séries, pessoas e canais"));
    modoTV = 1;
    abrirTecladoSis(); conferir("spotlight TV ao vivo", i18n("Buscar canais, filmes e séries"));
    modoTV = 0; modoAjustes = 1;
    abrirTecladoSis(); conferir("spotlight ajustes", i18n("Buscar nos ajustes"));
    modoAjustes = 0;
#elif defined(ALVO_VOZ)
    int abriu = 0, voltar = 0;
    const char *nome = i18n("Digite ou fale");
    iniciarIme(); conferir("farol voz teclado", nome);
    V.estado = FV_OUVINDO;
    farolvozui_atualizar(0.016f, 0, &abriu, &voltar); conferir("farol voz ditado pede teclado", nome);
    disponivel = 0; V.estado = FV_OUVINDO;
    farolvozui_atualizar(0.016f, 0, &abriu, &voltar);
    assert(!aberturas && !pendente[0]);   // sem teclado: nada fica para o proximo campo
    disponivel = 1;
#else
    const char *nome = i18n(FT_ACAO_TECLADO_TV);
    iniciarIme(); conferir("farol escolha teclado", nome);
    S.modo = FESCUI_OUVINDO;
    farolescolhaui_atualizar(0.016f, 0); conferir("farol escolha ditado pede teclado", nome);
    disponivel = 0; S.modo = FESCUI_OUVINDO;
    farolescolhaui_atualizar(0.016f, 0);
    assert(!aberturas && !pendente[0]);
    disponivel = 1;
#endif
  }
  return falhas != 0;
}
