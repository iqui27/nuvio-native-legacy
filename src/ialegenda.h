#ifndef NV_IALEGENDA_H
#define NV_IALEGENDA_H

// IALEGENDA — cliente assincrono das operacoes de legenda do worker
// (POST /v1/ia/legenda e /v1/ia/traduzir, integrados no worker de
// recomendacoes). Plano "IA via worker": ZERO inferencia na TV, o play
// nunca espera a API, a escolha manual da pessoa prevalece sempre, e o
// texto das falas so sai do aparelho com o consentimento de traducao
// ligado — desligado por padrao.
//
// Tudo roda em fio proprio: quem chama registra o pedido e segue o jogo.
// Cada pedido carrega uma geracao; salto, troca de episodio ou de faixa
// invalida o que esta a caminho, e resposta atrasada e descartada sem
// tocar em nada. Ids sao os temporarios do lote atual: a resposta que
// trouxer id desconhecido, faltante ou duplicado e rejeitada inteira —
// nunca se aplica meia ordem nem meia traducao.

#include <stddef.h>

/* ------------------------- configuracao e flags --------------------------- */

// Liga/desliga o cliente inteiro. O consentimento de TRADUCAO e separado,
// vale apenas pela sessao atual do perfil e nasce desligado. Sem
// ele nenhum texto de fala sai do aparelho — metadados de candidatas do
// desempate nunca incluem conteudo, so idioma/versao/rotulo sanitizado.
void ialegenda_definir_ativo(int ativo);
int  ialegenda_ativo(void);
int  ialegenda_servico_disponivel(void);
int  ialegenda_perfil_bloqueado(void);
void ialegenda_definir_consentimento(int consentido);
int  ialegenda_consentimento(void);

// Gancho de teste/bancada: base do worker ("https://host" sem barra final).
void ialegenda_definir_url(const char *base);

/* ------------------------- desempate de candidatas ------------------------ */

// Uma candidata de legenda de addon, ja sanitizada: NUNCA url, credencial,
// cabecalho nem nome com host/hash. `rotulo` e a versao/release limpa.
typedef struct {
  char id[24];          // temporario, so vale neste lote
  char idioma[16];
  char rotulo[96];      // release/versao sanitizada (pode ser vazio)
  int  sdh;             // marcacao de acessibilidade
  int  comExtras;       // trouxe dados do arquivo (hash/tamanho)
} IaLegCandidata;

// Pedido de desempate: copia as candidatas e volta imediatamente.
// `conjunto` amarra a resposta ao lote (mudou o lote, mudou o conjunto).
// Resultado pronto quando ialegenda_desempate_estado() devolve IALEG_PRONTO;
// ordem em ialegenda_desempate_resultado, ids na ordem sugerida.
enum { IALEG_DESOCUPADO = 0, IALEG_PENDENTE, IALEG_PRONTO, IALEG_FALHOU, IALEG_COTA, IALEG_DESLIGADA };
int  ialegenda_desempate_pedir(const char *conjunto, const char *idiomaPref,
                               const IaLegCandidata *cand, int n);
// Filme: -1,-1. Serie: numeros de temporada e episodio confirmados pela UI.
int  ialegenda_desempate_pedir_midia(const char *conjunto, const char *idiomaPref,
                                    const IaLegCandidata *cand, int n, int temporada, int episodio);
int  ialegenda_desempate_estado(unsigned *geracao);
// Preenche ate `max` ids na ordem sugerida; devolve quantos. So valido com
// estado PRONTO e a geracao lida em ialegenda_desempate_estado.
int  ialegenda_desempate_resultado(unsigned geracao, char ids[][24], int max);
void ialegenda_desempate_cancelar(void);

/* ----------------------------- traducao ----------------------------------- */

// Uma fala para traduzir: id temporario da janela + texto. Os TEMPOS ficam
// na TV — o worker nunca recebe posicao nem instante, so o texto.
#define IALEG_MAX_FALAS 48
#define IALEG_MAX_CORPO_TRAD (48u * 1024u)
typedef struct {
  char id[24];
  char texto[768];
} IaLegFala;
// Mesmos limites de texto que o Worker. Falas excluidas ficam no original.
int ialegenda_fala_valida(const char *texto);

// Endpoint do modelo configurado e conferencia do lote pronto para o cache.
int  ialegenda_traducao_modelo(char *dst, size_t cap);
int  ialegenda_traducao_mesmo_modelo(const char *modelo);

// Pede a traducao de uma janela de falas en->pt-BR. Exige consentimento;
// sem ele devolve 0 e nada e enviado. `geracao` invalida em salto/troca.
// Uma janela por vez em voo; pedir de novo substitui (a anterior morre).
int  ialegenda_traducao_pedir(const char *conjunto, const IaLegFala *falas, int n);
int  ialegenda_traducao_estado(unsigned *geracao);
// 429 com Retry-After declarado pelo Worker. Nao afeta
// outra identidade nem inicia nova tentativa quando o prazo expira.
int  ialegenda_traducao_espera_s(void); // segundos restantes, zero se liberada
int  ialegenda_traducao_em_intervalo(void);
// Copia a traducao de `id` para `dst`; 1 quando existe, 0 quando nao veio
// (atrasou ou faltou — quem chama mostra o original na hora certa).
int  ialegenda_traducao_texto(unsigned geracao, const char *id, char *dst, size_t tam);
void ialegenda_traducao_cancelar(void);

/* ---------------------------- internals de teste -------------------------- */
// Transporte injetavel: padrao POST real. O teste troca por um simulado.
typedef char *(*IaLegPoster)(const char *url, int segundos, const char *const *cab,
                             const char *corpo, int *http);
void ialegenda_definir_poster(IaLegPoster poster);
// Auth injetavel: 1 = sem autenticacao (bancada), 0 = padrao do worker.
void ialegenda_definir_sem_auth(int semAuth);
// Leitor injetavel da chave pessoal Gemini. O padrao le gemini.txt; passar
// NULL restaura. O texto lido, terminado em NUL, e validado pelo cliente;
// invalido/ausente deixa a traducao no worker do servidor.
typedef int (*IaLegChaveGemini)(char *dst, size_t cap);
void ialegenda_definir_chavegemini(IaLegChaveGemini fn);

#endif
