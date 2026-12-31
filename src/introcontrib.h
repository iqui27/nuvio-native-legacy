#ifndef NV_INTROCONTRIB_H
#define NV_INTROCONTRIB_H
// Envio voluntario de marcadores para TheIntroDB e AniSkip (#494).
//
// Este modulo guarda credenciais locais e monta os corpos JSON. A fila offline
// e o mapeamento de anime ficam em intro.c, porque la ja existe a resolucao
// Kitsu/Fribb/Simkl usada na leitura dos marcadores.
//
// Credenciais: introdb.txt e aniskip-contrib.txt moram na pasta de dados,
// nunca em ajustes.txt, logs ou exemplos. A chave local do TheIntroDB vence a
// da conta Nuvio; o UUID do AniSkip e gerado nesta TV e pode ser regenerado.

#include <stddef.h>

typedef struct {
  char imdb[24];
  long tmdb;
  int temporada, episodio;   // coordenadas do id escolhido (Tmdb quando ha tmdb)
  int imdbT, imdbE;          // coordenadas Cinemeta/IMDb quando diferem
  int tipo;                  // INTRO_ABERTURA..INTRO_PREVIA
  int iniMs, fimMs;          // fimMs 0 = ate o fim, quando a API permite
  int durMs;                 // duracao real do arquivo; 0 = desconhecida
} IntroContribEnvio;

enum {
  ICV_NAO_TESTADA = 0,
  ICV_TESTANDO,
  ICV_VALIDA,
  ICV_INVALIDA,
  ICV_SEM_RESPOSTA
};

void introcontrib_carregar(void);
void introcontrib_definir_introdb_local(const char *txt);
void introcontrib_definir_introdb_conta(const char *txt);
int  introcontrib_introdb_configurada(void);
const char *introcontrib_introdb_mascarada(void);
// Copia a chave efetiva para um POST. Nunca registrar o conteudo.
int  introcontrib_introdb_chave(char *dst, size_t n);
// SHA-256 hex da chave efetiva (65 bytes com NUL), para comparar dono sem gravar a chave.
int  introcontrib_introdb_impressao(char *dst, size_t n);
// Copia chave e impressao da MESMA leitura atomica. Nunca registrar a chave.
int  introcontrib_introdb_chave_impressao(char *chave, size_t nChave, char *fp, size_t nFp);
void introcontrib_introdb_testar(void);
int  introcontrib_introdb_verificacao(void);

const char *introcontrib_aniskip_uuid(char *dst, size_t n); // cria se nao houver
const char *introcontrib_aniskip_mascarado(void);
void introcontrib_aniskip_regenerar(void);

int introcontrib_payload_introdb(char *dst, size_t n, const IntroContribEnvio *p);
int introcontrib_payload_introdb_map(char *dst, size_t n, const IntroContribEnvio *p);
int introcontrib_payload_aniskip(char *dst, size_t n, const IntroContribEnvio *p,
                                 const char *submitter, const char **skipType);
// Voto em um marcador ja existente. A API v2 aceita upvote/downvote sem chave;
// a correcao da #494 usa somente o voto negativo explicito.
enum { INTRO_VOTO_NEGATIVO = -1, INTRO_VOTO_POSITIVO = 1 };
int introcontrib_payload_aniskip_voto(char *dst, size_t n, int voto);
// POST real. `retryAfter` recebe Retry-After quando a rede o expoe. Devolve 1
// quando houve resposta HTTP (mesmo 4xx/5xx) e grava status; 0 em transporte.
int introcontrib_post_introdb(const char *url, const char *chave, const char *corpo,
                              int *status, int *retryAfter);
int introcontrib_post_aniskip(long mal, int episodio, const char *corpo,
                              int *status, int *retryAfter);
int introcontrib_post_aniskip_voto(const char *skipId, int voto,
                                   int *status, int *retryAfter);

// Bancada host: substitui o transporte; NULL volta ao rede_pedir real.
typedef int (*IntroContribPostFn)(const char *url, const char *auth, const char *corpo,
                                  int *status, int *retryAfter);
void introcontrib_definir_postador(IntroContribPostFn fn);

#endif
