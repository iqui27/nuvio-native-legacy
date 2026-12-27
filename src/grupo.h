#ifndef NV_GRUPO_H
#define NV_GRUPO_H

#include <stddef.h>
#include <stdint.h>
#include "arteurl.h"

#define GR_MAX_CARTAS     32
#define GR_MAX_SUGESTOES  16
#define GR_MAX_MEMBROS    8
#define GR_CODIGO_MAX     12
#define GR_ID_MAX         64
#define GR_IMDB_MAX       64
#define GR_TITULO_MAX     160
#define GR_URL_MAX        NV_ARTE_URL_MAX

/* Tipos de midia no filtro */
typedef enum {
  GR_TIPO_TODOS = 0,
  GR_TIPO_FILMES = 1,
  GR_TIPO_SERIES = 2
} GrupoFiltroTipo;

/* Duracao no filtro */
typedef enum {
  GR_DUR_QUALQUER = 0,
  GR_DUR_CURTO = 1,    /* ate 2h (<= 120 min) */
  GR_DUR_MARATONA = 2  /* mais de 2h (> 120 min ou serie maratona) */
} GrupoFiltroDur;

/* Bitmask de climas (0 = qualquer) */
enum {
  GR_CLIMA_QUALQUER = 0u,
  GR_CLIMA_PENSAR   = 1u << 0,
  GR_CLIMA_EPICO    = 1u << 1,
  GR_CLIMA_TENSO    = 1u << 2,
  GR_CLIMA_LEVE     = 1u << 3
};

/* Valores de voto: 0 nenhum / 1 topo / 2 super / -1 passo */
enum {
  GR_VOTO_PASSO  = -1,
  GR_VOTO_NENHUM = 0,
  GR_VOTO_TOPO   = 1,
  GR_VOTO_SUPER  = 2
};

typedef enum {
  GR_MONTANDO = 0,
  GR_VOTANDO,
  GR_MATCH,
  GR_DESEMPATE
} GrupoFase;

typedef struct {
  int      tipo;   /* GR_TIPO_TODOS / GR_TIPO_FILMES / GR_TIPO_SERIES */
  int      dur;    /* GR_DUR_QUALQUER / GR_DUR_CURTO / GR_DUR_MARATONA */
  unsigned climas; /* bitmask GR_CLIMA_* (0 = qualquer) */
} GrupoFiltro;

typedef struct {
  char     imdb[GR_IMDB_MAX];
  char     titulo[GR_TITULO_MAX];
  int      ano;
  char     durLabel[32];
  char     generos[128];
  char     poster[GR_URL_MAX];
  char     backdrop[512];
  char     pitch[512];
  char     motivo[160];
  char     notaStr[24];
  int      meuVoto;  /* 0 nenhum / 1 topo / 2 super / -1 passo */
  int      tipo;     /* GR_TIPO_FILMES | GR_TIPO_SERIES */
  int      durMin;   /* duracao em minutos (>120 = maratona) */
  unsigned climas;   /* bitmask GR_CLIMA_* */
  int      extra;    /* 1 se adicionada por + sugerir titulo */
} GrupoCarta;

typedef struct {
  char id[96];
  char nome[64];
  char avatar[256];
  char dispositivo[32]; /* "TV" | "Celular" */
  int  eu;
  int  pronto;
  int  pos;
  int  online;
} GrupoMembro;

typedef struct {
  int      idxA;
  int      idxB;
  int      votosA;
  int      votosB;
  int      sorteadoIdx; /* -1 antes do sorteio; travado apos sortear */
  uint32_t semente;
  int      decisaoManual;
} GrupoDesempate;

typedef struct {
  GrupoFase      fase;
  char           codigo[GR_CODIGO_MAX];
  char           qrUrl[256];
  char           webBase[192];
  char           grupoId[GR_ID_MAX];

  GrupoFiltro    filtro;
  GrupoCarta     pool[GR_MAX_CARTAS];
  int            nPool;
  GrupoCarta     sugestoes[GR_MAX_SUGESTOES];
  int            nSugestoes;

  GrupoCarta     pilha[GR_MAX_CARTAS];
  int            nPilha;
  int            cartaAtual;

  GrupoMembro    membros[GR_MAX_MEMBROS];
  int            nMembros;

  int            vencedorIdx;
  int            semMatch;
  int            unanime;
  GrupoDesempate desempate;

  int            runners[2];
  int            nRunners;

  uint32_t       semente;
  int            conectado;
  int            offlineFallback;
  int            aguardandoColegas;

  int            pediuAssistir;
  char           assistirImdb[GR_IMDB_MAX];
  char           assistirTitulo[GR_TITULO_MAX];

  /* Matriz privada de votos (nunca exposta antes de fechar a rodada) */
  int            privVotos[GR_MAX_MEMBROS][GR_MAX_CARTAS];
  int            pontosCache[GR_MAX_CARTAS];
  int            apoiosCache[GR_MAX_CARTAS];
} GrupoMotor;

/* --- API pura do motor (sempre compilada, utilizavel com -DGRUPO_MOTOR_PURO) --- */
void grupo_motor_iniciar(GrupoMotor *m, uint32_t semente);
void grupo_motor_definir_base_url(GrupoMotor *m, const char *baseUrl);
void grupo_motor_definir_codigo(GrupoMotor *m, const char *codigo);
void grupo_motor_qr_url_de(const char *baseUrl, const char *codigo, char *dst, size_t n);

int  grupo_motor_adicionar_pool(GrupoMotor *m, const GrupoCarta *c);
int  grupo_motor_adicionar_sugestao(GrupoMotor *m, const GrupoCarta *c);
int  grupo_motor_sugerir(GrupoMotor *m, int idxSug);
int  grupo_motor_adicionar_carta(GrupoMotor *m, const GrupoCarta *c);

int  grupo_motor_definir_membro_eu(GrupoMotor *m, const char *id, const char *nome,
                                   const char *avatar, const char *dispositivo);
int  grupo_motor_adicionar_membro(GrupoMotor *m, const char *id, const char *nome,
                                  const char *avatar, const char *dispositivo, int online);

int  grupo_motor_carta_casa_filtro(const GrupoCarta *c, const GrupoFiltro *f);
void grupo_motor_aplicar_filtro(GrupoMotor *m, GrupoFiltro f);
void grupo_motor_limpar_filtros(GrupoMotor *m);
void grupo_motor_embaralhar(GrupoMotor *m);

int  grupo_motor_abrir_votacao(GrupoMotor *m);
int  grupo_motor_super_disponivel(const GrupoMotor *m);
int  grupo_motor_votar(GrupoMotor *m, int voto);
int  grupo_motor_voltar_voto(GrupoMotor *m);
int  grupo_motor_registrar_voto_membro(GrupoMotor *m, int membroIdx, int pilhaIdx, int voto);
int  grupo_motor_fechar_votacao(GrupoMotor *m);

/* Sigilo: enquanto fase == GR_VOTANDO, votos/pontos dos colegas ficam ocultos */
int  grupo_motor_votos_revelados(const GrupoMotor *m);
int  grupo_motor_pontos_carta(const GrupoMotor *m, int pilhaIdx);
int  grupo_motor_voto_membro_visivel(const GrupoMotor *m, int membroIdx, int pilhaIdx);

/* Desempate e promocao */
int  grupo_motor_desempate_escolher(GrupoMotor *m, int contIdx); /* 0 = A, 1 = B */
int  grupo_motor_sortear_desempate(GrupoMotor *m, uint32_t sementeExtra);
int  grupo_motor_promover(GrupoMotor *m, int pilhaIdx);
void grupo_motor_nova_rodada(GrupoMotor *m);

/* Evento unico para abrir Assistir Juntos com imdb e titulo reais escolhidos */
int  grupo_motor_pedir_assistir(GrupoMotor *m);
int  grupo_motor_consumir_assistir(GrupoMotor *m, char *imdbOut, size_t nImdb,
                                   char *tituloOut, size_t nTit);

/* JSON HTTP / WS puro */
int  grupo_motor_gerar_criar_json(const GrupoMotor *m, char *dst, size_t n);
int  grupo_motor_gerar_voto_json(const GrupoMotor *m, int pilhaIdx, int voto, char *dst, size_t n);
int  grupo_motor_gerar_sugerir_json(const GrupoCarta *c, char *dst, size_t n);
int  grupo_motor_gerar_desempate_json(const GrupoMotor *m, int opEscolher, int idx, char *dst, size_t n);
int  grupo_motor_receber_post_json(GrupoMotor *m, const char *json, size_t len,
                                   char *wsUrlOut, size_t nWs, char *bilheteOut, size_t nBilhete);
int  grupo_motor_receber_ws(GrupoMotor *m, const char *json, size_t len);

#ifndef GRUPO_MOTOR_PURO

/* Ciclo de vida e cliente conectado (/v1/grupo + /grupo/ws?b=...) */
int  grupo_iniciar(void);
void grupo_encerrar(void);
void grupo_abrir_sessao(void);
void grupo_fechar_sessao(void);
void grupo_atualizar(uint32_t agora);

const GrupoMotor *grupo_motor(void);
GrupoMotor       *grupo_motor_mut(void);

void grupo_aplicar_filtro(GrupoFiltro f);
void grupo_limpar_filtros(void);
void grupo_embaralhar(void);
int  grupo_sugerir(int idxSug);
int  grupo_abrir_votacao(void);
int  grupo_votar(int voto);
int  grupo_voltar_voto(void);
int  grupo_fechar_votacao(void);
int  grupo_desempate_escolher(int contIdx);
int  grupo_desempate_sortear(void);
int  grupo_promover(int pilhaIdx);
void grupo_nova_rodada(void);
int  grupo_pedir_assistir(void);
int  grupo_consumir_assistir(char *imdbOut, size_t nImdb, char *tituloOut, size_t nTit);

int  grupo_conectado(void);
int  grupo_offline_fallback(void);
void grupo_qr_url(const char *codigo, char *dst, size_t n);

#endif /* !GRUPO_MOTOR_PURO */

#endif /* NV_GRUPO_H */
