// Cache de fontes por canal e de respostas recentes de filmes/episodios.
//
// O QUE ELE ENCURTA, e o que nao conserta. Abrir um canal pergunta as fontes a
// todos os addons e so entao toca; zapear e repetir essa espera a cada canal.
// Com o vizinho de cima e o de baixo ja perguntados enquanto a pessoa ainda
// esta lendo o guia, o zap para eles nao espera a rede. Isto NAO mexe no
// tempo que um addon leva para responder — o relato de "fonte demora minutos"
// continua valendo para o primeiro canal, para quem pula tres de uma vez e para
// todo canal cuja lista nao esta aqui. O cache tira a espera do caso comum;
// a lentidao em si mora nos addons e em addons.c.
//
// POR QUE E UM MODULO A PARTE. addons.c guarda UM alvo por vez (alvoId,
// resultado, estado, pendId): buscar o vizinho por aquele caminho atropelaria a
// busca do canal que a pessoa acabou de pedir. Entao a busca do vizinho roda
// por addons_consultar_vizinho, reentrante, sem tocar em nada
// daquilo — e o resultado fica aqui por sessao, origem, id e tipo declarado.
//
// REGRAS, todas visiveis daqui:
//   - O guia antecipa canais; posplay antecipa a lista do proximo episodio.
//     Ambos so consultam metadados: nao preabrem video nem resolvem debrid.
//   - Validade CURTA (FONTECACHE_VALIDADE_MS): o link de canal e assinado e
//     expira; ver stream_idade_ms em streams.h.
//   - ACERTO CONSOME a entrada. A lista guardada e um "proximo passo pronto",
//     nunca uma fonte para tentar de novo: quem reabre um canal que acabou de
//     falhar vai a rede, como antes.
//   - Lista VAZIA nao entra. Zero fontes e indistinguivel de rede fora, e o
//     pedido real tem de ir ver por si.
//   - O prefetch so ARRANCA com a busca principal ociosa; o guia evita o
//     player carregando, posplay antecipa enquanto toca. Ambos CEDEM
//     (fontecache_ceder) assim que um pedido real vai a rede.
#ifndef NV_FONTECACHE_H
#define NV_FONTECACHE_H
#include "streams.h"
#include <stdint.h>

// --- a chamada do guia --------------------------------------------------------
//
// Ponteiros emprestados ate a volta. O guia envia somente canais de addon
// liberados, com origem conhecida. O foco protege a consulta que passou de
// vizinha a candidata ao OK, sem solicitar nada para ele. NULL = sem canal.
// Apos o descanso, uma consulta por vez, primeiro no sentido do movimento.
// Tres NULL retiram a fila quando se sai do guia. A busca adotada continua.
typedef struct {
  const char *id, *tipo, *base;
} FontecacheCanal;
// Revalida no fio da UI depois da espera e antes de criar o fio de rede.
typedef int (*FontecachePermite)(const char *id, const char *tipo, const char *base);
void fontecache_vizinhos(const FontecacheCanal *foco, const FontecacheCanal *primeiro,
                         const FontecacheCanal *segundo, FontecachePermite permite);
// Compatibilidade com o guia antigo (tipo tv). Sem base nao ha consulta especulativa.
void fontecache_engatilhar(const char *idAntes, const char *baseAntes,
                           const char *idDepois, const char *baseDepois);

// --- o lado de addons.c ---------------------------------------------------------

// A CONSULTA AOS ADDONS, SINCRONA E REENTRANTE — definida em addons.c e
// declarada aqui porque addons.h nao pode depender de streams.h (ver la).
// Pergunta a todos os addons de fonte por `id`/`tipo` com ate `fios` fios em
// paralelo e devolve a lista em *saida (o chamador libera com free). Nao toca no
// alvo, no estado nem no resultado de addons_buscar — e o que permite ao
// prefetch correr ao lado de uma busca real sem atropela-la. BLOQUEIA: chamar
// de fio proprio.
//
// `cancelado(ctx)`, quando dado, e consultado entre um addon e outro; devolvendo
// 1, os addons que faltam nao sao perguntados, o que ja veio e descartado e a
// funcao devolve -1 com *saida NULL. Devolve o numero de fontes (0 = nenhum
// addon respondeu com fonte) nos demais casos.
int  addons_consultar(const char *id, const char *tipo, const char *base, int fios,
                      int (*cancelado)(void *), void *ctx, Stream **saida);
int addons_consultar_sessao(const char *id, const char *tipo, const char *base, int fios,
                      int (*cancelado)(void *), void *ctx, Stream **saida, uint64_t sessao);

// Um unico /stream do publicador, sem aliases, outras origens ou segunda
// tentativa. Resultado ausente/incompleto deixa o pedido real livre para a rede.
int addons_consultar_vizinho(const char *id, const char *tipo, const char *base,
                             int (*cancelado)(void *), void *ctx, Stream **saida, uint64_t sessao);

enum { FC_NADA = 0, FC_ACERTO, FC_EM_CURSO };

// Uma chamada so, sob uma trava so, para que "acabou de chegar" e "ainda esta
// baixando" nao se percam entre duas perguntas:
//   FC_ACERTO    *lista/*n recebem uma copia (o chamador libera com free) e a
//                entrada e CONSUMIDA.
//   FC_EM_CURSO  o prefetch deste id esta na rede agora e NAO foi cancelado:
//                vale esperar por ele em vez de repetir as mesmas requisicoes.
//   FC_NADA      nao ha nada: ir a rede.
// A busca real usa a chave completa. FC_EM_CURSO adota o pedido. Idade e
// contada da chegada original da lista, inclusive nos acertos de retorno.
int fontecache_canal_pegar(const char *id, const char *tipo, const char *base,
                          Stream **lista, int *n, Uint32 *idade);
void fontecache_canal_guardar(const char *id, const char *tipo, const char *base,
                             const Stream *lista, int n, uint64_t sessao, unsigned geracao);
int  fontecache_pegar(const char *id, const char *tipo, Stream **lista, int *n);

// Guarda uma lista que a busca principal acabou de receber (o canal que esta
// no ar), para o zap de volta. Copia; o chamador continua dono de `lista`.
// Lista vazia, tipo que nao e canal ou lista maior que o teto por entrada nao
// entram.
void fontecache_guardar(const char *id, const char *tipo, const Stream *lista, int n);

// UM PEDIDO REAL VAI A REDE AGORA. O prefetch em curso, se houver, para de
// pedir aos addons que faltam e descarta o que juntou: uma lista pela metade
// nao pode ficar guardada como se fosse inteira. O guia tambem usa o cancelador
// do transporte quando disponivel. No maximo um pedido de vizinho fica no ar.
void fontecache_ceder(void);

// A busca principal esta OCIOSA neste quadro: se ha prefetch pendente e as
// condicoes deixam, arranca. addons_estado chama isto por quadro; e o que faz
// o segundo vizinho ser buscado depois do primeiro, e o que faz um pedido
// engatilhado durante uma busca real acontecer quando ela termina.
// O CHAMADOR garante que a busca principal esta ociosa: esta funcao nao
// pergunta, porque e de dentro de addons_estado que e chamada.
void fontecache_avancar(void);

// Cancela e espera o fio de prefetch, e esvazia o cache. addons_encerrar chama.
void fontecache_encerrar(void);
// Saida para VOD cancela so pedidos do guia, inclusive um adotado obsoleto.
void fontecache_sair_guia(void);
// Invalida listas e pedidos antigos sem esperar a rede em curso.
void fontecache_abrir_sessao(void);
void fontecache_guardar_sessao(const char *id, const char *tipo, const Stream *lista, int n, uint64_t sessao);

// Quantas entradas VALIDAS ha agora. Diagnostico e teste.
int  fontecache_n(void);

// Respostas VOD, separadas do prefetch de canais. A chave inclui conta/perfil,
// versao dos addons e origem, alem de id/tipo (o id inclui T/E em series).
// `geracao` e capturada antes da rede; limpar invalida tambem respostas tardias.
typedef struct {
  char conta[80];
  int perfil;
  unsigned addons, geracao;
  uint64_t sessao;
} FontecacheEscopo;
// UI: mesmo escopo que addons_buscar; proximo usa origem vazia (todos).
void addons_capturar_escopo(FontecacheEscopo *escopo);
int fontecache_precarregar_proximo(const char *id, const FontecacheEscopo *escopo);
void fontecache_cancelar_proximo(void);
unsigned fontecache_vod_geracao(void);
// Reconfiguracao de addons/rede invalida tambem consultas de canais.
void fontecache_vod_limpar(void);
// Copia a resposta completa, sem truncar. `quando` e o fim da consulta original,
// nao o momento da publicacao na UI. Vazio/erro/lista grande ficam fora.
void fontecache_vod_guardar(const char *id, const char *tipo, const char *origem,
                            const FontecacheEscopo *escopo,
                            const Stream *lista, int n, Uint32 quando);
// Devolve uma copia e a idade original. A entrada continua disponivel ate o
// prazo original, sem prolongar a validade a cada acerto. Nenhuma rede aqui.
int fontecache_vod_pegar(const char *id, const char *tipo, const char *origem,
                        const FontecacheEscopo *escopo,
                        Stream **lista, int *n, Uint32 *idade);
// Recarregar/iniciar retry descarta a resposta anterior deste alvo.
void fontecache_vod_apagar(const char *id, const char *tipo, const char *origem,
                          const FontecacheEscopo *escopo);
#define FONTECACHE_VOD_MAX 2
#define FONTECACHE_VOD_BYTES (512u * 1024u)
#define FONTECACHE_VOD_VALIDADE_MS 30000

// --- dimensoes, expostas porque o teste as exercita ------------------------------
//
// TETO DE ENTRADAS E DE FONTES. Os campos de Stream variam por versao.
// Os canais retidos ocupam no maximo 4 * 16 * sizeof(Stream) em listas,
// alem das chaves. No teste atual em arm64, 64 * 17096 = 1.094.144 bytes.
// O prefetch transfere a lista recebida para o cache sem fazer outra copia.
//
// Quatro entradas: o canal no ar (guardado pela busca real, para o zap de
// volta), os dois vizinhos, e uma de folga para o vizinho que acabou de ser
// deixado para tras nao expulsar o que ainda serve.
//
// Dezesseis fontes por canal: canal ao vivo raramente passa de dez, e quem
// passa de dezesseis nao e cortado — e deixado fora do cache, para o cache
// nunca entregar uma lista diferente da que a rede entregaria.
#define FONTECACHE_MAX        4
#define FONTECACHE_FONTES_MAX 16

// VOD tem teto em bytes: duas listas de no maximo 512 KiB cada (1 MiB),
// independentes dos canais. A quantidade e calculada por sizeof(Stream)
// em cada plataforma, mantendo o limite em bytes. Listas maiores seguem
// funcionando pela busca normal e nao entram no cache. So memoria, sem disco.

// Metade de NV_LINK_VALIDO_MS (60 s, app.c). A publicacao conserva
// a idade original para o restante do orcamento do link assinado.
#define FONTECACHE_VALIDADE_MS 30000

// DESCANSO DO FOCO antes de arrancar. O auto-repeat da seta no controle da LG
// fica em torno de 100 ms; 350 ms so acontece quando a pessoa parou num canal.
#define FONTECACHE_ESPERA_MS 350
// Intervalo minimo entre inicios, mesmo quando a resposta e imediata.
#define FONTECACHE_INTERVALO_MS 150

// Depois disso o foco ja pode ter sido abandonado durante outra carga.
#define FONTECACHE_FILA_MS 5000
// Vizinho usa um unico pedido. O limite de dois fios vale para o proximo episodio.
#define FONTECACHE_VIZINHO_S 3
#define FONTECACHE_FIOS 2

#endif
