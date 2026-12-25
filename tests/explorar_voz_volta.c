// Voz cancelada no Explorar volta de onde abriu (Astra R3 sobre a PR #1094).
// Dos Achados, Voltar (ESC) e o cancelamento assincrono (farolvozui_atualizar)
// voltam aos Achados, que o desenho ja mostra por baixo da Voz; do pedido, aos
// Climas como sempre. explorar.c de producao; Voz e Achados sao dubles fortes
// dos ganchos fracos, o resto e duble mudo (sem GL, rede nem disco). Ver
// explorar_voz_volta.sh.
#include <SDL2/SDL.h>
#include <assert.h>
#include <stdio.h>
#include "../src/ajustes.h"
#include "../src/catalogo.h"
#include "../src/descoberta.h"
#include "../src/explorar.h"
#include "../src/farolacha.h"
#include "../src/idioma.h"
#include "../src/mapa.h"

// Dubles mudos: catalogo e climas vazios, sem rede.
int ajustes_animacoes_reduzidas(void) { return 1; }
float ajustes_conteudo_x(void) { return 80.0f; }
int ajustes_menu_topo(void) { return 0; }
const CatItem *cat_item(int i) { (void)i; return NULL; }
int cat_n(void) { return 0; }
int cat_indice_por_imdb(const char *imdb) { (void)imdb; return -1; }
unsigned cat_revisao(void) { return 1; }
void desc_pedir_titulo(const char *imdb) { (void)imdb; }
void desc_pedir_titulo_tmdb(long tmdbId, const char *tipo) { (void)tmdbId; (void)tipo; }
int desc_titulo_buscando(void) { return 0; }
int farolacha_listar_rev(FarolAchaTipo t, int maxMin, FarolAchado *out, int max,
                         unsigned semente, unsigned *revisaoOut) {
  (void)t; (void)maxMin; (void)out; (void)max; (void)semente;
  if (revisaoOut) *revisaoOut = 1;
  return 0;
}
const char *i18n(const char *s) { return s; }
void mapa_climas_pedir(void) {}
void mapa_clima_abrir(int id) { (void)id; }
int mapa_climas_copiar(MapaClimas *dst, unsigned *revisao) { (void)dst; (void)revisao; return 0; }
static char pedidoTema[48];
static int pedidoEhGenero;
static long pedidoGenero;
void mapa_vizinhos_pedir_genero(const MapaObra *foco, long pessoaPref, const char *temaPref,
                                int temaEhGenero, long generoId) {
  (void)foco; (void)pessoaPref;
  snprintf(pedidoTema, sizeof pedidoTema, "%s", temaPref ? temaPref : "");
  pedidoEhGenero = temaEhGenero; pedidoGenero = generoId;
}
int mapa_vizinhos_copiar(MapaVizinhos *dst, unsigned *revisao) { (void)dst; (void)revisao; return 0; }

// O Explorar da TV so entra na prova do selo do Farol: a Voz mora nas telas do
// Sense. `paTem` = a TV aceita a obra.
static int paTem, paAtivo;
void paraagora_iniciar(void) {}
void paraagora_encerrar(void) { paAtivo = 0; }
int  paraagora_abrir_obra(const MapaObra *o, const char *fio, int fioGenero, long fioId) {
  (void)o;
  snprintf(pedidoTema, sizeof pedidoTema, "%s", fio ? fio : "");
  pedidoEhGenero = fioGenero; pedidoGenero = fioId;
  return paAtivo = paTem;
}
void paraagora_abrir_aba(int aba, int tipo) { (void)aba; (void)tipo; }
void paraagora_abrir_resposta(const char *t, const int *idx, int n) { (void)t; (void)idx; (void)n; }
int  paraagora_ativo(void) { return paAtivo; }
void paraagora_evento(const SDL_Event *e) { (void)e; }
void paraagora_atualizar(float dt, Uint32 agora) { (void)dt; (void)agora; }
void paraagora_desenhar(Uint32 agora) { (void)agora; }
int  paraagora_quer_sair(void) { return 0; }
int  paraagora_pediu_relogio(void) { return 0; }
int  paraagora_pediu_abrir(int *idx, int *t, int *e) { (void)idx; (void)t; (void)e; return 0; }

// So explorar.c e ligado: o relogio das trocas de tela fica parado.
Uint32 SDL_GetTicks(void) { return 0; }

static void tecla(SDL_Keycode k) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = k;
  explorar_evento(&e);
}

// MODO_SENSE_ACHAR (enum interno de explorar.c), a fase que a Voz guarda.
enum { EXV_ACHADOS = 3 };

static int achaEventos, pedirVoz, vozVolta = -1, vozAbrirAchados, vozVoltarAsync;

void farolachaui_abrir(int tipo, int maxMin, unsigned semente) { (void)tipo; (void)maxMin; (void)semente; }
void farolachaui_definir_expandido(int ativo) { (void)ativo; }
int farolachaui_evento(const SDL_Event *e, int *pediuVoltar, int *pediuAbrir) {
  (void)e; (void)pediuVoltar; (void)pediuAbrir;
  achaEventos++;
  return 1;
}
int farolachaui_pediu_voz(void) { int p = pedirVoz; pedirVoz = 0; return p; }
int farolvozui_disponivel(void) { return 1; }
int farolvozui_abrir(int voltaFase) { vozVolta = voltaFase; return 1; }
int farolvozui_volta_fase(void) { return vozVolta; }
void farolvozui_fechar(void) {}
void farolvozui_evento(const SDL_Event *e, int *pediuVoltar, int *abriuAchados) {
  if (e->key.keysym.sym == SDLK_ESCAPE) *pediuVoltar = 1;
  if (vozAbrirAchados) { *abriuAchados = 1; vozAbrirAchados = 0; }
}
void farolvozui_atualizar(float dt, Uint32 agora, int *abriuAchados, int *pediuVoltar) {
  (void)dt; (void)agora; (void)abriuAchados;
  if (vozVoltarAsync) { *pediuVoltar = 1; vozVoltarAsync = 0; }
}

// Achados ativos <=> a proxima tecla chega ao farolachaui_evento.
static int nosAchados(void) {
  int antes = achaEventos;
  tecla(SDLK_DOWN);
  return achaEventos == antes + 1;
}

// Pedido -> Voz (volta 0) -> Achados -> Voz de novo (volta Achados).
static void vozDosAchados(void) {
  explorar_encerrar();
  explorar_abrir_sense(EX_SENSE_PEDIR, 0);
  assert(vozVolta == 0);
  vozAbrirAchados = 1;
  tecla(SDLK_RETURN);
  assert(nosAchados());
  pedirVoz = 1;
  tecla(SDLK_RETURN);
  assert(vozVolta == EXV_ACHADOS && !nosAchados());
}

int main(void) {
  explorar_iniciar();
  explorar_atualizar(0.016f, 16);

  vozDosAchados();
  tecla(SDLK_ESCAPE);
  assert(nosAchados());
  puts("  Achados -> Voz -> Voltar (ESC): volta aos Achados: ok");

  vozDosAchados();
  vozVoltarAsync = 1;
  explorar_atualizar(0.016f, 32);
  assert(nosAchados());
  puts("  Achados -> Voz -> cancelamento assincrono: volta aos Achados: ok");

  explorar_encerrar();
  explorar_abrir_sense(EX_SENSE_PEDIR, 0);
  assert(vozVolta == 0);
  tecla(SDLK_ESCAPE);
  assert(!nosAchados());
  explorar_abrir_sense(EX_SENSE_PEDIR, 0);
  vozVoltarAsync = 1;
  explorar_atualizar(0.016f, 48);
  assert(!nosAchados());
  puts("  pedido -> Voz -> Voltar/cancelamento: Climas como sempre: ok");

  // Selo do Farol: na TV o tema/genero escolhido abre a trilha ja filtrada; no
  // telefone a toca faz o mesmo. "Explorar", sem fio, abre a ficha.
  { MapaObra o;
    memset(&o, 0, sizeof o);
    snprintf(o.imdb, sizeof o.imdb, "tt0816692");
    snprintf(o.tipo, sizeof o.tipo, "movie");
    snprintf(o.titulo, sizeof o.titulo, "Interestelar");
    explorar_encerrar();
    paTem = 1;
    explorar_abrir_titulo_selo(&o, "time travel", 0, 0);
    assert(paraagora_ativo() && !strcmp(pedidoTema, "time travel") && !pedidoEhGenero);
    explorar_abrir_titulo_selo(&o, "", 1, 878);
    assert(paraagora_ativo() && pedidoEhGenero && pedidoGenero == 878);
    explorar_abrir_titulo_selo(&o, "", 0, 0);
    assert(paraagora_ativo());
    explorar_abrir_titulo(&o);
    assert(paraagora_ativo() && !pedidoTema[0]);
    paTem = 0;
    explorar_abrir_titulo_selo(&o, "time travel", 0, 0);
    assert(!paraagora_ativo() && !strcmp(pedidoTema, "time travel")); }
  puts("  selo do Farol: o tema e o genero chegam ao filtro das conexoes: ok");

  explorar_encerrar();
  puts("explorar_voz_volta: ok");
  return 0;
}
