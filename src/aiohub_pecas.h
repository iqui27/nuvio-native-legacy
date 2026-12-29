// AS CENAS DO HUB AIOSTREAMS: um desenho por menu, no alto do inspetor (prancha 872 x 340)
// e a cena do assistente (1008 x 520). Aqui so entra dado: quem chama preenche HubPeca com o
// que a instancia informou, e o desenho fica guardado numa textura ate algum valor mudar.
#ifndef NV_AIOHUB_PECAS_H
#define NV_AIOHUB_PECAS_H
#include "gfx.h"

enum {
  HP_NADA,
  HP_ADDON,      // item a = servico; cor e icone = o add-on; est 1 = desligado pela instancia
  HP_GRADE,      // num = total; mapa = fichas acesas; t1 = legenda; t2 = busca; est 1 = lendo
  HP_RECURSOS,   // 5 itens na ordem stream, meta, catalog, subtitles, addon_catalog: on, v = declarado; foco
  HP_IDIOMAS,    // item a = idioma (codigo), b = nome; est 1 = um so (principal e reserva)
  HP_NNTP,       // item a = servidor, b = papel, c = medida, cor; foco; est 1 = remover o do foco
  HP_FAILOVER,   // num = segundos; frac = posicao na faixa
  HP_PROXY,      // item a = servico; t1 = provedor; est 1 = travado
  HP_SAUDE,      // item a = nome, v = ms, on = 0 certo, 1 aviso, 2 falha, 3 sem dado; foco; t1 = legenda
  HP_ESPERA,     // num = segundos que faltam; t1 e t2 = rotulo e hora
  HP_TEMPLATE,   // item a = bloco; t1 e t2 = titulos; est 1 = nao pode importar
  HP_RASCUNHO,   // num = mudancas; est 1 = aplicado; t1 = legenda
  HP_FECHADO,    // t1 = o que fica atras; est 1 = busca de titulos
  HP_CACHE,      // num e num2 = em cache e fora
  HP_FILTRO,     // item a = fonte, on = em cache; est 1 = filtro ligado
  HP_CATALOGOS,  // item a = catalogo, on; foco
  HP_HISTORICO,  // item v = codigo HTTP, do mais antigo ao mais novo; t1 = medida do ultimo
  HP_LEITURA,    // item a = ajuste, b = valor, on
  HP_LEGENDA,    // item a = idioma (codigo), b = nome
  HP_TAMANHO,    // item a = fonte, v = GB; frac = limite; t1 = legenda do limite
  HP_TITULO,     // t1 = titulo; num = episodio (0 = filme)
  HP_FALHA,      // t1 = codigo
  HP_ASSISTENTE  // foco = passo (0 a 4); t1 = legenda sob a marca; est 1 = erro
};
#define HP_ITENS 10
typedef struct { char a[64], b[64], c[32]; float v; int on; unsigned cor; } HubPecaItem;
typedef struct {
  int tipo, n, foco, est;
  float num, num2, frac;
  unsigned cor;
  char icone[32], t1[128], t2[96];
  unsigned char mapa[32];
  HubPecaItem item[HP_ITENS];
} HubPeca;

#define HP_W 872.0f
#define HP_H 340.0f
#define HP_AS_W 1008.0f
#define HP_AS_H 520.0f

// Zere a estrutura inteira antes de preencher: os bytes dela sao a chave do desenho.
void hubpeca_desenhar(const HubPeca *p, GfxRect r, float a);
// A cena do assistente, viva (MV-11): `t` = segundos desde a troca de passo, `tl` = desde a troca
// da legenda, `tp` = desde a ultima tecla. `antes` = o passo de onde veio (tipo HP_NADA = abertura).
void hubpeca_assistente(const HubPeca *antes, const HubPeca *p, GfxRect r, float t, float tl, float tp, int red, float a);
int hubpeca_fala(const char *idioma);   // ha fala para este codigo ou nome de idioma?
// O fundo e as ilhas de uma pagina parada, numa copia opaca da tela (como pgBase* nos Ajustes): sao
// quase todo o preenchimento do quadro. usar = 1 quando a copia desta chave ja esta na tela; senao
// quem chama pinta tudo e entrega a guardar.
int hubpeca_base_usar(unsigned chave);
void hubpeca_base_guardar(unsigned chave);
void hubpeca_liberar(void);
#endif
