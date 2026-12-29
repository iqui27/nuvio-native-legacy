/* Gravar sempre: titulo base, episodio repetido, agendamento, o que a pessoa cancela,
 * canal do jogo, conta de uma transmissao, limite de guardar e remover. */
#include "../src/dvrregra.h"
#include "../src/guia.h"
#include "../src/xtream.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static char *disco; static DvrAgendamento ag[64]; static int nAg; static DvrGravacao gr[32]; static int nGr, limitado;
char *dados_ler(const char *n) { (void)n; return disco ? strdup(disco) : NULL; }
int dados_gravar(const char *n, const char *c) { (void)n; free(disco); disco = strdup(c); return 1; }
int perfis_ativo(void) { return 1; }
int xtream_canal_limitado(const char *id) { (void)id; return limitado; }
static int arquivoDias, guardados;
static int tetoConta;
int xtream_conta_canal(const char *id, XtreamConta *c) {
  (void)id;
  c->maxConexoes = tetoConta;
  return tetoConta > 0;
}
int guia_m3u_canal(const char *id, char *u, size_t n, char *a, size_t na, char *r, size_t nr) { (void)id; (void)u; (void)n; (void)a; (void)na; (void)r; (void)nr; return 0; }
int liveturbo_limite(const char *f) { (void)f; return 0; }
int guia_fonte_do_canal(const char *id, char *c, size_t n) { (void)id; snprintf(c, n, "conta"); return 1; }
int guia_canal_arquivo_dias(const char *id) { (void)id; return arquivoDias; }
int dvr_guardar_arquivo(const char *id, const char *nome, const char *tit, time_t i, time_t f) { (void)id; (void)nome; (void)tit; (void)i; (void)f; guardados++; return 1; }
void guia_carregar(void) {}
unsigned guia_lista_revisao(void) { return 1; }
int dvr_suportado(char *m, size_t n) { (void)m; (void)n; return 1; }
int dvr_agendar(const char *c, const char *cn, const char *t, time_t i, time_t f, int m) {
  (void)m; memset(&ag[nAg], 0, sizeof *ag); snprintf(ag[nAg].canalId, 96, "%s", c); snprintf(ag[nAg].canalNome, 128, "%s", cn); snprintf(ag[nAg].titulo, 160, "%s", t);
  ag[nAg].ini = i; ag[nAg].fim = f; nAg++; return 1; }
int dvr_cancelar(const char *c, time_t i) { for (int k = 0; k < nAg; k++) if (!strcmp(ag[k].canalId, c) && ag[k].ini == i) { ag[k].estado = DVR_AG_CANCELADO; return 1; } return 0; }
int dvr_listar_agendados(DvrAgendamento *o, int m) { for (int k = 0; o && k < nAg && k < m; k++) o[k] = ag[k]; return nAg; }
int dvr_listar_gravacoes(DvrGravacao *o, int m) { for (int k = 0; o && k < nGr && k < m; k++) o[k] = gr[k]; return nGr; }
int dvr_apagar_gravacao(const char *id) { for (int k = 0; k < nGr; k++) if (!strcmp(gr[k].id, id)) { gr[k] = gr[--nGr]; return 1; } return 0; }
static EpgProg grade[8]; static int nGrade; static EspEvento ev;
int guia_programa_faixa(const char *id, time_t de, time_t ate, EpgProg *o, int m) { int n = 0; if (strcmp(id, "c1")) return 0; for (int k = 0; k < nGrade && n < m; k++) if (grade[k].fim > de && grade[k].ini < ate) o[n++] = grade[k]; return n; }
int guia_canal_campos(int i, const char **id, const char **n, const char **l, const char **c, const char **b) { (void)l; (void)c; (void)b; if (i) return 0; *id = "c1"; *n = "Canal 1"; return 1; }
int guia_lista_canal(int i, GuiaListaCanal *o) { memset(o, 0, sizeof *o); if (i > 1) return 0; o->id = i ? "c1" : "c0"; o->nome = i ? "Canal 1" : "Canal 0"; return 1; }
unsigned epg_revisao(void) { return 1; }
unsigned esportes_revisao(void) { return 1; }
int esportes_favoritos_n(void) { return ev.id[0] ? 1 : 0; }
const EspEvento *esportes_favoritos_evento(int i) { (void)i; return &ev; }
int esportes_eventos_n(void) { return 0; }
const EspEvento *esportes_evento(int i) { (void)i; return NULL; }
int esportes_catalogo_n(void) { return 0; }
int esportes_catalogo_eventos_n(int i) { (void)i; return 0; }
const EspEvento *esportes_catalogo_evento(int a, int b) { (void)a; (void)b; return NULL; }
static void base(const char *t, const char *e) { char o[160]; dvrregra_titulo_base(t, o, sizeof o); if (strcmp(o, e)) { printf("%s -> '%s', esperado '%s'\n", t, o, e); abort(); } }
static void rodar(void) { static Uint32 t = 1000; t += 400000; for (int i = 0; i < 40; i++) dvrregra_passo(t + (Uint32)i); }
int main(void) {
  time_t agora = time(NULL); DvrRegra r; DvrAgendamento p; DvrGravacao g[8];
  base("Severance T2 E5", "Severance"); base("Severance S02E05: Cavalo", "Severance"); base("Severance 2x05", "Severance"); base("Severance - Ep. 5", "Severance");
  base("Severance (R)", "Severance"); base("Jornal Nacional", "Jornal Nacional"); base("Top 10", "Top 10"); base("Studio 54", "Studio 54"); base("24 Horas", "24 Horas"); base("The Office", "The Office");
  assert(dvrregra_episodio("X T1 E1", "", agora) == dvrregra_episodio("X T1 E1", "", agora + 86400));       // reprise
  assert(dvrregra_episodio("Novela", "", agora) != dvrregra_episodio("Novela", "", agora + 86400));         // outro dia
  assert(dvrregra_episodio("Novela", "a", agora) != dvrregra_episodio("Novela", "b", agora));
  grade[0] = (EpgProg){ agora + 3600, agora + 7200, "Severance T2 E5", "" };
  grade[1] = (EpgProg){ agora + 9000, agora + 12600, "Severance T2 E5", "" };          // reprise
  grade[2] = (EpgProg){ agora + 90000, agora + 93600, "Severance T2 E6", "" };
  grade[3] = (EpgProg){ agora + 20000, agora + 23600, "Outro", "" }; nGrade = 4;
  assert(dvrregra_prever_serie("c1", "Severance T2 E4", 0, NULL, 0) == 2 && dvrregra_prever_serie("c1", "Severance", 1, NULL, 0) == 3);
  memset(&r, 0, sizeof r); r.tipo = DVRR_SERIE; r.guardar = 1; r.antes = 2; r.depois = 10; strcpy(r.alvo, "c1"); strcpy(r.titulo, "Severance T2 E4");
  assert(dvrregra_salvar(&r) && dvrregra_n() == 1 && !strcmp(dvrregra_item(0)->titulo, "Severance") && dvrregra_achar(DVRR_SERIE, "c1", "Severance T9 E9") == 0);
  rodar(); assert(nAg == 2 && ag[0].ini == agora + 3600 - 120 && ag[0].fim == agora + 7200 + 600);
  rodar(); rodar(); assert(nAg == 2);                                                  // nao repete
  dvr_cancelar("c1", ag[0].ini); rodar(); assert(nAg == 2);                            // cancelado pela pessoa fica cancelado
  assert(dvrregra_proximo(0, &p) && p.ini == ag[1].ini);
  // Guardar 1: apaga so a mais velha DA REGRA; a avulsa do mesmo canal fica.
  for (int k = 0; k < 2; k++) { sprintf(gr[k].id, "r%d", k); strcpy(gr[k].canalId, "c1"); gr[k].ini = ag[k].ini; }
  strcpy(gr[2].id, "avulsa"); strcpy(gr[2].canalId, "c1"); gr[2].ini = agora - 99999; nGr = 3;
  assert(dvrregra_gravacoes(0, g, 8) == 2 && g[0].ini > g[1].ini);
  rodar(); assert(nGr == 2 && dvrregra_gravacoes(0, g, 8) == 1 && !strcmp(g[0].id, "r1"));
  for (int k = 0, a = 0; k < nGr; k++) { a += !strcmp(gr[k].id, "avulsa"); if (k == nGr - 1) assert(a == 1); }
  assert(dvrregra_remover(0) && !dvrregra_n() && ag[1].estado == DVR_AG_CANCELADO && nGr == 2);
  // Time: acha o canal pela grade, com folga; na conta limitada espera a vaga.
  memset(&ev, 0, sizeof ev); strcpy(ev.id, "77"); strcpy(ev.modalidade, "soccer"); strcpy(ev.ligaId, "eng.1"); strcpy(ev.nome, "Arsenal x Chelsea"); ev.nParticipantes = 2; ev.inicio = agora + 40000;
  strcpy(ev.participantes[0].id, "1"); strcpy(ev.participantes[0].nome, "Arsenal"); strcpy(ev.participantes[1].id, "2"); strcpy(ev.participantes[1].nome, "Chelsea");
  grade[4] = (EpgProg){ agora + 39000, agora + 48000, "Premier League: Arsenal x Chelsea", "" }; nGrade = 5;
  memset(&r, 0, sizeof r); r.tipo = DVRR_TIME; r.antes = 5; r.depois = 30; strcpy(r.titulo, "Chelsea"); dvrregra_alvo_time(&ev, 1, r.alvo, sizeof r.alvo);
  limitado = 1; nAg = 0; dvr_agendar("c9", "x", "x", agora + 41000, agora + 42000, 0);
  assert(dvrregra_salvar(&r)); rodar(); assert(nAg == 1);
  ag[0].estado = DVR_AG_CANCELADO; rodar(); assert(nAg == 2 && !strcmp(ag[1].canalId, "c1") && ag[1].ini == agora + 40000 - 300 && ag[1].fim == agora + 40000 + 8100 + 1800);
  rodar(); assert(nAg == 2);
  // D-19: duas conexões permitem atravessar a troca de um programa pelo outro.
  limitado = 0;
  tetoConta = 2;
  nAg = 0;
  dvr_agendar("a", "A", "A", 100, 200, 0);
  dvr_agendar("b", "B", "B", 200, 300, 0);
  assert(!dvrregra_choque("c", 150, 250, &p));
  dvr_agendar("d", "D", "D", 220, 280, 0);
  assert(dvrregra_choque("c", 150, 250, &p));
  assert(!strcmp(p.canalId, "b") || !strcmp(p.canalId, "d"));
  assert(dvrregra_choque("c", 230, 240, NULL));
  ag[2].doArquivo = 1;
  assert(!dvrregra_choque("c", 150, 250, NULL));
  puts("dvrregra: ok"); return 0;
}
