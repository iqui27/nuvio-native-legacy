// TELA "VER TUDO": um catalogo inteiro em grade, aberto pelo card no fim da
// fileira da home.
//
// Existe porque a fileira mostra 12 itens e o catalogo tem centenas — no web
// isso e o `catalogSeeAllScreen`, aberto pelo card `openCatalogSeeAll`. Sem ela
// o resto de cada catalogo era inalcancavel: nao havia NENHUM caminho no app
// para ver o item 13 de uma fileira.
//
// A grade e de 5 colunas em 1920, medida do web (.seeall-card 248px de largura,
// e o corpo reserva 368px do painel lateral). O painel de detalhe a direita que
// o web tem NAO entra nesta versao — ele repete o que a tela de titulo ja
// mostra, e a grade sozinha ja resolve o que faltava.
#ifndef NV_VERTUDO_H
#define NV_VERTUDO_H
#include <SDL2/SDL.h>
#include "colecoes.h"
// IDs persistidos por colecao e compartilhados pelo ajuste global. Acrescentar
// novas exibicoes somente no fim; zero e automatico no global e herda-o na pasta.
typedef enum {
  VT_LAY_AUTO = 0, VT_LAY_GRADE, VT_LAY_LINHA, VT_LAY_RANKING,
  VT_LAY_SAGA, VT_LAY_DECADAS, VT_LAY_MURAL, VT_LAY_VITRINE,
  VT_LAY_FLUXO,                   // no fim: o numero gravado das outras nao muda
  VT_LAY_N
} VtLayout;
void vertudo_colecao(const ColFolder *folder);

// Abre com o catalogo de uma fileira da home.
void vertudo_abrir(const char *base, const char *tipo, const char *catId,
                   const char *titulo);
void vertudo_servidores(const char *chave);
int  vertudo_aberta(void);
// 1 = o fundo ja cobriu a tela de tras: so entao ela pode deixar de ser desenhada.
int vertudo_cobre_tela(void);
int  vertudo_cabecalho_b8(void);   // o cabecalho das pranchas B8 (relogio a 48 do topo)
// Cinema B (CF-20/21, CS-09/10): a proxima abertura (vertudo_colecao ou
// vertudo_abrir) usa a grade do Cinema B, com `logo` no cabecalho. Vale so
// para essa abertura.
void vertudo_estilo_cb(int on, const char *logo);
const char *vertudo_perf_tag(void);
// Perf-only navigation: first collection, then cycle without saving preferences.
void vertudo_perf_cycle(void);
// Some sem animar (o player saiu para a home: ilha_minimizar).
void vertudo_fechar_seco(void);
void vertudo_evento(const SDL_Event *e);
void vertudo_atualizar(float dt, Uint32 agora);
void vertudo_desenhar(Uint32 agora);
// Indice no catalogo global do titulo que o dono abriu, ou -1. Consumido uma
// vez: o roteador chama, abre o detalhe e a tela se fecha.
int  vertudo_pediu_abrir(void);
// Indice no catalogo global do titulo em que o dono acionou "Reproduzir" no
// painel lateral (B8), ou -1. Consumido uma vez: o roteador abre e inicia a
// reproducao.
int  vertudo_pediu_reproduzir(void);
// Pagina da colecao: "Trailer" (indice do catalogo ou -1), "Abrir addons" e "Abrir ajustes".
int  vertudo_pediu_trailer(void);
int  vertudo_pediu_addons(void);
int  vertudo_pediu_ajustes(void);   // 0, ou o servico de ajustes_abrir_no_servico
// Consome a resolucao de um titulo pedido via TMDB ("tmdb:<id>") pelo botao
// "Reproduzir" do painel lateral (B8) ou pelo "Trailer" da pagina da colecao.
// Devolve 1 quando a resposta corresponde ao pedido pendente desta
// geracao/sessao (armando vertudo_pediu_reproduzir() ou vertudo_pediu_trailer()
// para consumo unico), ou 0 para o fluxo normal (ex.: "Detalhes").
int  vertudo_tomar_titulo_tmdb(int idx);
// 1 uma vez: ESQUERDA na coluna 0 pediu a barra lateral (abre por cima).
int  vertudo_pediu_menu(void);
int  vertudo_pediu_relogio(void);
// Posicao do cartao em foco na grade (testes: o foco volta ao mesmo cartao
// depois do menu do cartaz).
int  vertudo_foco(void);
void vertudo_foco_fora(int fora);   // o relogio ou o menu tem o foco
#endif
