#ifndef NV_PROXIMOPREPARO_H
#define NV_PROXIMOPREPARO_H

#include "fontecache.h"
#include "player.h"
#include "idbase.h"

// Um ID de video do addon pode ser opaco ou se repetir. Na republicacao do
// catalogo, o slot so serve para a mesma serie da sessao que pediu o Next.
static inline int proximopreparo_mesma_serie(const CatItem *c, const char *id, const char *tipo) {
  if (!c || !c->imdb[0] || !idbase_mesmo(c->imdb, id) || !strcmp(c->tipo, "movie")) return 0;
  if (!strcmp(c->tipo, tipo)) return 1;
  return (!strcmp(tipo, "series") || !strcmp(tipo, "show")) &&
         (!strcmp(c->tipo, "series") || !strcmp(c->tipo, "show"));
}

// Origem do pedido e do worker. Nao conservar o indice como identidade:
// o Continuar assistindo pode deslocar a serie mesmo com o player aberto.
typedef struct {
  char imdb[sizeof(((CatItem *)0)->imdb)], tipo[sizeof(((CatItem *)0)->tipo)];
  unsigned reproducao;
  int t, e;
} ProximoOrigem;

static inline int proximopreparo_mesmo_episodio(const ProximoOrigem *o) {
  int t, e;
  player_episodio_atual(&t, &e);
  return o->reproducao == player_reproducao_seq() && t == o->t && e == o->e;
}

static inline int proximopreparo_origem_atual(const ProximoOrigem *o, int indice) {
  return proximopreparo_mesmo_episodio(o) &&
         proximopreparo_mesma_serie(cat_item(indice), o->imdb, o->tipo);
}

static inline int proximopreparo_fixar_origem(ProximoOrigem *o, int indice) {
  CatItem sessao;
  if (!player_ultimo_titulo(&sessao, &o->t, &o->e)) return 0;
  o->reproducao = player_reproducao_seq();
  snprintf(o->imdb, sizeof o->imdb, "%s", sessao.imdb);
  snprintf(o->tipo, sizeof o->tipo, "%s", sessao.tipo);
  return proximopreparo_origem_atual(o, indice);
}

// A proxima reproducao tem uma lista e um orcamento proprios. Nada daqui
// instala streams, abre o player, troca legendas ou escreve progresso.
// Todas as chamadas publicas sao do fio da UI, salvo o cancelamento atomico
// interno dos workers. encerrar() espera rede somente no fechamento do app.
typedef struct {
  Stream *fontes;
  int n, indiceFonte;
  int catalogo, temporada, episodio;
  FonteFalhaSessao *politica;
  unsigned token;
  uint64_t sessaoPerfil;
  Uint32 idadeMs;
} ProximoPreparoResultado;

#ifdef NV_ANDROID
// Antes de gastar rede em segundo plano. Next pedido pelo usuario tem
// prioridade e nao depende do buffer do episodio anterior.
int proximopreparo_tem_margem(void);
#endif

// O posplay decide o proximo ID e a janela antes dos creditos.
// Captura addons/configuracao/conta/perfil antes de qualquer worker. Uma
// segunda chamada para o mesmo alvo apenas observa o trabalho em andamento.
int proximopreparo_agendar(int catalogo, int temporada, int episodio,
                          const char *atual, const char *alvo,
                          const FontecacheEscopo *escopo);
// Por quadro, inclusive enquanto Next espera. Valida o contexto, recebe os
// metadados, captura o resolvedor no fio da UI e prepara apenas o video nativo
// do proximo. O episodio atual continua sendo o dono do player/legendas.
void proximopreparo_passo(const char *atual);
int proximopreparo_em_curso(const char *alvo);
// Perto do fim: conserva buffer pronto/carregando ainda valido. 1 = aceitou
// a unica renovacao/tentativa nativa; 0 = preservou, adiou ou recusou. A mesma
// politica/limites continuam; uma falha real segue a proxima candidata.
int proximopreparo_renovar(const char *atual, const char *alvo);
// ANTES de player_encerrar/player_abrir. Consome uma vez so, por ID e contexto
// exatos. indiceFonte=-1 e esgotado; -2 exige continuar a MESMA politica no
// roteador (ex.: link envelhecido). Mesmo sem fonte valida, entrega a politica
// ja gasta para nao recomecar seu limite. O chamador passa a ser o dono.
// sessaoPerfil acompanha a lista/token: validar o mesmo ator antes de adotar.
int proximopreparo_consumir(const char *alvo, ProximoPreparoResultado *saida);
void proximopreparo_liberar_resultado(ProximoPreparoResultado *resultado);
// Recuar, Stop/Back, outro alvo ou conta/perfil/configuracao novos descartam
// tanto o buffer pronto quanto workers tardios, sem esperar HTTP na UI.
void proximopreparo_cancelar(void);
// O roteador captura ao armar Next: recuo/Back/Stop invalidam tambem a
// intencao que aguardava este worker, em vez de abrir um Next frio depois.
unsigned proximopreparo_geracao(void);
void proximopreparo_encerrar(void);

#endif
