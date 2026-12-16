// TELA 7 DO FAROL — "Achados" (PLANO.md §2.9, §3.2 tela 7, §3.3 "Nada a achar",
// issue #25).
//
// Recebe uma intencao de 1 clique (FarolAchaTipo) ou um pedido parametrizado
// (`FarolAchaAbrir`, gancho para #31 ditado e #50 assistente P5), consulta
// `farolacha_listar_rev` / `farolacha_listar_genero`, exibe ate 3 cartazes com
// 2 linhas honestas acima (ou o estado "Nada a achar" + Voltar), e despacha
// a abertura pelo contrato de `busca_pediu_abrir` (id + tipo revalidados contra
// o catalogo vivo; nenhum ponteiro `const CatItem *` nem indice e guardado
// entre quadros).
//
// SEGURANCA DE cat_revisao():
//   Em todo acesso aos achados (desenho e abertura), valida via
//   `farolacha_item(&achados[i], rev)`. Se cat_revisao() mudou, refaz
//   `farolacha_listar_*` com a mesma `semente` antes de desenhar ou abrir.
#ifndef NV_FAROLACHAUI_H
#define NV_FAROLACHAUI_H

#include <stdint.h>
#include <SDL2/SDL.h>
#include "farolacha.h"

#define FAROL_ACHA_UI_MAX      12
#define FAROL_ACHA_FOCO_VOLTAR   (-1)
#define FAROL_ACHA_FOCO_VOZ      (-2)
#define FAROL_ACHA_FOCO_COMPARAR (-3)
#define FAROL_ACHA_FOCO_REF_BASE (-10)

// Pedido parametrizado para abrir a Tela 7 (gancho limpo para #31 e #50).
typedef struct {
  FarolAchaTipo tipo;
  int           maxMin;          // <= 0 usa FAROL_ACHA_CURTO_PADRAO
  const char   *genero;          // NULL ou "" = qualquer genero
  const char   *kicker;          // NULL = padrao ("Farol › Achar o que ver")
  const char   *l1Override;      // NULL = monta pela regra de honestidade
  const char   *l2Override;      // NULL = monta pela regra de honestidade
  unsigned      semente;         // 0 = gera semente automatica
  int           expandido;       // 0 = 3 cartazes (legado/Resolver), 1 = palco 12 + Refinar + Comparar
  const char   *excluirImdb;     // NULL ou "" = nada; obra que nao pode voltar ao pool
  const char   *excluirTipo;     // NULL ou "" = qualquer tipo com o mesmo id
} FarolAchaAbrir;

// Pedido completo com a identidade exibida do cartaz selecionado na Tela 7,
// levado ate `app.c` para revalidacao contra `cat_revisao()` antes de abrir.
typedef struct {
  unsigned rev;
  int      indice;
  long     tmdb;
  char     imdb[64];
  char     tipo[8];
  char     titulo[160];
  char     meta[96];
} FarolAchaPedido;

void farolachaui_reset(void);
void farolachaui_abrir(FarolAchaTipo tipo, int maxMin, unsigned semente);
void farolachaui_abrir_op(const FarolAchaAbrir *op);
void farolachaui_abrir_busca(const char *titulo);
int  farolachaui_abrir_busca_geracao(const char *titulo, uint64_t geracao);
void farolachaui_recarregar(void);

// Processa evento de entrada (D-pad, OK, Voltar).
// `pediuVoltar`: 1 se a pessoa pediu Voltar (tecla Back ou OK no botao Voltar).
// `pediuAbrir`:  1 se a pessoa apertou OK num cartaz valido (identidade completa
//                gravada para `farolachaui_pediu_abrir` — o chamador so deve
//                fechar o Farol apos confirmar o despacho do detalhe).
// Devolve 1 se consumiu o evento.
int  farolachaui_evento(const SDL_Event *e, int *pediuVoltar, int *pediuAbrir);
void farolachaui_atualizar(float dt, Uint32 agora);
void farolachaui_desenhar(float ox, float oy, float alpha, Uint32 agora);

// Devolve 1 UMA vez quando ha cartaz selecionado, copiando a identidade completa
// exibida para `*pedido` (nunca um indice nu sem revisao/identidade).
int  farolachaui_pediu_abrir(FarolAchaPedido *pedido);
// Devolve 1 UMA vez quando a pessoa apertou OK no botao de microfone da Tela 7.
int  farolachaui_pediu_voz(void);

// Resolve `p` no catalogo vivo sob validacao coerente de `cat_revisao()` e
// identidade (sem fallback ambiguo por nome quando nao ha IMDb/TMDB). Grava a
// revisao validada em `*revisaoOut` (se nao NULL) e devolve o indice vivo, ou
// -1 se a obra sumiu ou ficou ambigua.
int  farolachaui_resolver_pedido(const FarolAchaPedido *p, unsigned *revisaoOut);
int  farolachaui_pedido_bate(const CatItem *c, const FarolAchaPedido *p);

// Estado observavel para testes e integracao com resolver.c / #31 / #50.
int           farolachaui_n(void);
int           farolachaui_foco(void);      // 0..n-1 = cartaz, -1 = botao Voltar
FarolAchaTipo farolachaui_tipo(void);
unsigned      farolachaui_revisao(void);
unsigned      farolachaui_semente(void);
int           farolachaui_em_fallback(void);
const char   *farolachaui_l1(void);
const char   *farolachaui_l2(void);
void          farolachaui_definir_expandido(int ativo);
int           farolachaui_pediu_comparar(int *catIndices, int max);
int           farolachaui_consumir_escolha(int *catIdxOut, char *imdbOut, size_t imdbCap,
                                           char *tipoOut, size_t tipoCap);
void          farolachaui_abrir_mix(int mixTipo, unsigned semente);
int           farolachaui_consumir_escolha_ep(int *catIdxOut, char *imdbOut, size_t imdbCap,
                                              char *tipoOut, size_t tipoCap,
                                              int *tempOut, int *epOut);

#endif
