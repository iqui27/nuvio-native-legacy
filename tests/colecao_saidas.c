// Dubles do roteador para tests/colecao_saidas.sh, que extrai os trechos de app.c.
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef uint32_t Uint32;
typedef int32_t Sint32;
typedef int SDL_Keycode;
enum { SDL_KEYDOWN = 1, SDL_KEYUP };
enum { OK = 13, BAIXO = 14 };
typedef struct { int type; struct { int repeat; struct { SDL_Keycode sym; } keysym; } key; } SDL_Event;
typedef enum { TELA_HOME, TELA_ADDONS, TELA_AJUSTES } Tela;
enum { MENU_AJUSTES = 9 };
enum { DETAIL_BARRA_FONTES, DETAIL_BARRA_TRAILER, DETAIL_BARRA_VISTO, DETAIL_BARRA_LISTA };

static Uint32 relogio;
static Tela tela;
static int colecao, detalhe, player, buscando, acao, copia, trailer, addons, ajustes, servico;
static unsigned ciclo;
static Uint32 SDL_GetTicks(void) { return relogio; }
static int detail_aberto(void) { return detalhe; }
static unsigned detail_ciclo(void) { return detalhe ? ciclo : 0u; }
static void detail_fechar_seco(void) { assert(copia); detalhe = 0; }
static void detail_acao_barra(int a) { assert(detalhe); acao = a; }
static int detail_trailer_a_caminho(void) { return buscando; }
static int player_aberto(void) { return player; }
static int abrirPorIndice(int i) { assert(i == 7); detalhe = 1; ciclo++; return 1; }
static void vertudo_fechar_seco(void) { assert(copia); colecao = 0; }
static int vertudo_pediu_trailer(void) { int v = trailer; trailer = -1; return v; }
static int vertudo_pediu_addons(void) { int v = addons; addons = 0; return v; }
static int vertudo_pediu_ajustes(void) { int v = ajustes; ajustes = 0; return v; }
static void trocaCongelar(void) { copia = 1; }
static void addonsui_abrir(void) {}
static void trocarTela(Tela t) { tela = t; }
static void abrirTelaFilha(Tela t) { tela = t; }
static void ajustes_abrir_no_servico(int s) { servico = s; }
static void menu_definir_destino(int d) { assert(d == MENU_AJUSTES); }

#include "tecla.inc"
#include "armar.inc"
#include "sair.inc"
static void quadro(void) {
#include "espera.inc"
#include "pedidos.inc"
}
static void tecla(int tipo, int sym) {
  SDL_Event e = { .type = tipo };
  e.key.keysym.sym = sym;
  teclaNotar(&e);
}
static void zerar(void) {
  relogio += 100000; tecla(SDL_KEYUP, OK); tecla(SDL_KEYDOWN, OK);   // a tecla que abriu a pagina
  tela = TELA_HOME; colecao = 1; detalhe = player = buscando = copia = addons = ajustes = servico = 0;
  trailer = acao = homeAcaoDet = -1;
}
static void andar(Uint32 ms) { relogio += ms; quadro(); }

int main(void) {
  // A colecao por cima comeria o controle da tela nova.
  zerar(); addons = 1; quadro();
  assert(tela == TELA_ADDONS && !colecao);
  zerar(); ajustes = 1; quadro();
  assert(tela == TELA_AJUSTES && servico == 1 && !colecao);
  // Aberta de um estudio do detalhe: o detalhe tambem cobre a tela.
  zerar(); detalhe = 1; ajustes = 3; quadro();
  assert(tela == TELA_AJUSTES && servico == 3 && !colecao && !detalhe);
  // Sem pedido nada fecha.
  zerar(); detalhe = 1; quadro();
  assert(tela == TELA_HOME && colecao && detalhe && !copia);

  // Trailer com a fonte pronta: entra quando a pagina assenta.
  zerar(); trailer = 7; quadro();
  assert(detalhe && acao == -1);
  andar(400); assert(acao == -1);
  andar(60);  assert(acao == DETAIL_BARRA_TRAILER && homeAcaoDet == -1);
  // Titulo recem-resolvido: a fonte ainda vem, e a acao espera por ela.
  zerar(); trailer = 7; quadro(); buscando = 1;
  andar(460); andar(2000); assert(acao == -1 && homeAcaoDet >= 0);
  buscando = 0; andar(16); assert(acao == DETAIL_BARRA_TRAILER);
  // O teto da espera.
  zerar(); trailer = 7; quadro(); buscando = 1;
  andar(8000); assert(acao == DETAIL_BARRA_TRAILER);
  // Desiste: tecla durante a espera, outra pagina, algo tocando, pagina fechada.
  zerar(); trailer = 7; quadro(); buscando = 1;
  andar(1500); tecla(SDL_KEYDOWN, BAIXO); andar(16); buscando = 0; andar(16); assert(acao == -1 && homeAcaoDet == -1);
  zerar(); trailer = 7; quadro(); buscando = 1;
  andar(1500); ciclo++; buscando = 0; andar(16); assert(acao == -1 && homeAcaoDet == -1);
  zerar(); trailer = 7; quadro(); buscando = 1;
  andar(600); player = 1; buscando = 0; andar(16); assert(acao == -1 && homeAcaoDet == -1);
  zerar(); trailer = 7; quadro();
  andar(100); detalhe = 0; andar(1000); assert(acao == -1 && homeAcaoDet == -1);
  // Uma seta logo depois do OK tambem desiste; o OK ainda preso, repetindo, nao.
  zerar(); trailer = 7; quadro(); buscando = 1;
  andar(300); tecla(SDL_KEYUP, OK); tecla(SDL_KEYDOWN, BAIXO); andar(200);
  assert(acao == -1 && homeAcaoDet == -1);
  zerar(); trailer = 7; quadro(); buscando = 1;
  andar(600); tecla(SDL_KEYDOWN, OK); andar(16); tecla(SDL_KEYUP, OK); andar(16); buscando = 0; andar(16);
  assert(acao == DETAIL_BARRA_TRAILER);
  // As outras acoes da barra nao esperam trailer nenhum.
  zerar(); abrirPorIndice(7); acaoDetArmar(DETAIL_BARRA_FONTES); buscando = 1;
  andar(460); assert(acao == DETAIL_BARRA_FONTES);

  puts("colecao saidas: ok");
  return 0;
}
