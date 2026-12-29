#ifndef NV_ESPORTES_H
#define NV_ESPORTES_H
#include <stddef.h>
#include <stdint.h>
#include <time.h>

#define ESP_MAX_LIGAS 1024
#define ESP_MAX_EVENTOS 400
#define ESP_MAX_PARTICIPANTES 2
#define ESP_MAX_EMISSORAS 8
typedef struct { const char *id, *nome; } EspModalidade;
typedef struct { char id[80], nome[160], logo[512]; } EspLiga;
typedef struct {
  char id[80], nome[120], curto[100], sigla[20], logo[512], pontos[32];
  char cor[8], corAlternativa[8];
} EspParticipante;
typedef struct {
  char id[100], nome[256], liga[160], ligaId[80], modalidade[32];
  char local[160], cidade[120], detalhe[120], sessao[48];
  time_t inicio, fim;
  uint64_t obtido; /* Provider fetch time in nanoseconds; zero for legacy snapshots. */
  int estado; /* 0 scheduled, 1 live, 2 finished, 3 postponed/cancelled */
  int nParticipantes, nEmissoras;
  EspParticipante participantes[ESP_MAX_PARTICIPANTES];
  char emissoras[ESP_MAX_EMISSORAS][80];
} EspEvento;

#define ESP_MAX_CLASSIF 64
typedef struct {
  char id[80], nome[120], curto[100], sigla[20], logo[512];
  char cor[8], corAlternativa[8], grupo[80];
  int pos, jogos, vitorias, empates, derrotas, pontos, saldo;
} EspClassif;

#define ESP_MAX_STATS 32
typedef struct {
  char rotulo[64], casa[24], fora[24], nome[40]; /* nome: a chave da ESPN */
} EspEstatistica;

/* Lances com hora, do resumo do jogo: gols, cartoes, trocas e intervalos no futebol;
 * so os pontos nos esportes que listam jogada por jogada. Do mais antigo ao mais novo. */
#define ESP_MAX_LANCES 80
typedef struct {
  char tempo[16], titulo[80], texto[180], tipo[32];
  time_t hora; /* 0 quando a fonte nao diz */
  int gol;
} EspLance;

int esportes_modalidades_n(void);
const EspModalidade *esportes_modalidade(int i);
/* Parsing/matching are pure: no requests and no access to the player. */
int esportes_ligas_ler(const char *json, EspLiga *out, int cap);
int esportes_eventos_ler(const char *json, const char *modalidade,
                        const EspLiga *liga, EspEvento *out, int cap);
/* Only participants/event identity AND a plausible time window confirm a
 * match. League or broadcaster affiliation on its own never confirms it. */
int esportes_corresponde(const EspEvento *ev, const char *titulo,
                         time_t inicio, time_t fim);
int esportes_emissora(const EspEvento *ev, const char *nome);

/* UI-thread ownership; background jobs publish by generation. */
void esportes_abrir_sessao(void);
/* Device-local, profile-scoped card background quality: 0 auto, 1 low, 2 high. */
int esportes_fundo_qualidade(void);
int esportes_fundo_definir_qualidade(int qualidade);
int esportes_habilitado(int modalidade);
int esportes_habilitar(int modalidade, int ligado);
int esportes_favorito(const EspEvento *ev, int participante);
int esportes_alternar_favorito(const EspEvento *ev, int participante);
/* Idempotent follow setters: 1 on success, 0 on invalid input/storage failure.
 * Event identity includes sport and league. All calls belong to the UI thread. */
int esportes_seguir_time(const EspEvento *ev, int participante, int seguir);
int esportes_segue_time(const EspEvento *ev, int participante);
int esportes_seguir_jogo(const EspEvento *ev, int seguir);
int esportes_segue_jogo(const EspEvento *ev);
int esportes_segue_evento(const EspEvento *ev);
int esportes_jogos_seguidos_n(void);
const EspEvento *esportes_jogo_seguido(int i);
void esportes_seguir_lembretes(void);
/* ESPN roster, independent of games currently loaded. */
#define ESP_MAX_TIMES 1024
int esportes_times_ler(const char *json, EspParticipante *out, int cap);
void esportes_pedir_times(int modalidade, const EspLiga *liga);
int esportes_times_n(void);
const EspParticipante *esportes_time(int i);
/* Combined favorites feed; loaded independently of the selected league. */
void esportes_pedir_favoritos(int atualizar);
int esportes_favoritos_times(void);
int esportes_favoritos_n(void);
const EspEvento *esportes_favoritos_evento(int i);
int esportes_favoritos_carregando(void);
int esportes_favoritos_erro(void);
/* League rows share the foreground worker, with visible rows requested first.
 * Only eight row payloads are retained; metadata has no player side effects. */
#define ESP_MAX_FILEIRAS (16 * ESP_MAX_LIGAS)
void esportes_catalogo_iniciar(int modalidade, int atualizar);
int esportes_catalogo_n(void);
int esportes_catalogo_modalidade(int linha);
const EspLiga *esportes_catalogo_liga(int linha);
int esportes_liga_habilitada(int modalidade, const char *id);
int esportes_liga_habilitar(int modalidade, const char *id, int ligado);
void esportes_catalogo_suspender(void);
void esportes_catalogo_visiveis(void);
void esportes_catalogo_pedir(int linha);
int esportes_catalogo_eventos_n(int linha);
const EspEvento *esportes_catalogo_evento(int linha, int evento);
int esportes_catalogo_buscando(void); /* ha liga pedida ainda sem a primeira resposta */
int esportes_catalogo_estado(int linha); /* 0 loading, 1 ready, -1 failed */
int esportes_catalogo_carregando(void);
void esportes_pedir_ligas(int modalidade, int atualizar);
void esportes_pedir_eventos(int modalidade, const EspLiga *liga, int atualizar);
void esportes_passo(void);
void esportes_cancelar(void);
int esportes_carregando(void);
int esportes_erro(void);
unsigned esportes_revisao(void);
int esportes_ligas_n(void);
const EspLiga *esportes_liga(int i);
int esportes_eventos_n(void);
const EspEvento *esportes_evento(int i);
/* League standings and optional match boxscore stats (pure JSON parsers + cached fetchers). */
int esportes_classificacao_ler(const char *json, EspClassif *out, int cap);
int esportes_estatisticas_ler(const char *json, EspEstatistica *out, int cap);
int esportes_lances_ler(const char *json, EspLance *out, int cap);
void esportes_pedir_classificacao(int modalidade, const EspLiga *liga);
int esportes_classificacao_carregando(void);
int esportes_classificacao_erro(void);
int esportes_classificacao_n(void);
const EspClassif *esportes_classificacao_item(int i);
void esportes_pedir_estatisticas(int modalidade, const EspLiga *liga, const char *eventoId);
int esportes_estatisticas_carregando(void);
int esportes_estatisticas_n(void);
int esportes_lances_n(void); /* chegam com as estatisticas do mesmo jogo */
const EspLance *esportes_lance(int i);
const EspEstatistica *esportes_estatistica_item(int i);
#endif
