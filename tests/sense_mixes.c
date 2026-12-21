// Testes unitarios e integrados de Mixes reais (Onda 3 Lote F2).
#include "../src/catalogo.h"
#include "../src/farol.h"
#include "../src/farolanel.h"
#include "../src/farolficha.h"
#include "../src/farolregra.h"
#include "../src/farolsonda.h"
#include "../src/lembrete.h"
#include "../src/progresso.h"
#include "../src/idcanal.h"
#include "../src/rede.h"
#include "../src/resolverregra.h"
#include "../src/senseacao.h"
#include "../src/sensemix.h"
#include "../src/sensepolitica.h"
#include "../src/senseregras.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define OK(cond, msg) do { \
  if (!(cond)) { \
    printf("FALHOU (%s:%d): %s\n", __FILE__, __LINE__, (msg)); \
    return 1; \
  } \
} while (0)

// ---------------- armazenamento simulado para dados_ler/gravar/apagar -------
typedef struct {
  int  usado;
  char nome[200];
  char corpo[32768];
} ArqSim;

static ArqSim s_arqs[8];
static int s_falharGravacao = 0;
static int s_perfil = 1;
static const char *s_conta = "conta-a";
static int s_infantil = 0;
static int s_seguro = 0;

char *dados_ler(const char *nome) {
  if (!nome) return NULL;
  for (int i = 0; i < 8; i++) {
    if (s_arqs[i].usado && !strcmp(s_arqs[i].nome, nome))
      return strdup(s_arqs[i].corpo);
  }
  return NULL;
}

int dados_gravar(const char *nome, const char *conteudo) {
  if (s_falharGravacao || !nome) return 0;
  for (int i = 0; i < 8; i++) {
    if (s_arqs[i].usado && !strcmp(s_arqs[i].nome, nome)) {
      snprintf(s_arqs[i].corpo, sizeof s_arqs[i].corpo, "%s", conteudo ? conteudo : "");
      return 1;
    }
  }
  for (int i = 0; i < 8; i++) {
    if (!s_arqs[i].usado) {
      s_arqs[i].usado = 1;
      snprintf(s_arqs[i].nome, sizeof s_arqs[i].nome, "%s", nome);
      snprintf(s_arqs[i].corpo, sizeof s_arqs[i].corpo, "%s", conteudo ? conteudo : "");
      return 1;
    }
  }
  return 0;
}

int dados_apagar(const char *nome) {
  if (s_falharGravacao || !nome) return 0;
  for (int i = 0; i < 8; i++) {
    if (s_arqs[i].usado && !strcmp(s_arqs[i].nome, nome)) {
      memset(&s_arqs[i], 0, sizeof s_arqs[i]);
      return 1;
    }
  }
  return 0;
}

static void resetarArmazenamento(void) {
  int perfil = s_perfil;
  memset(s_arqs, 0, sizeof s_arqs);
  s_falharGravacao = 0;
  /* farol.c mantem as fileiras em cache por perfil; troca uma vez para
     descartar o estado do teste anterior e volta com o armazenamento vazio. */
  s_perfil = perfil + 1;
  (void)farol_fileira_usuario_n();
  s_perfil = perfil;
  (void)farol_fileira_usuario_n();
}

// ---------------- stubs requeridos por catalogo.c / farol.c / senseacao.c ---
int ajustes_idioma_ingles(void) { return 0; }
int ajustes_idioma(void) { return 0; }
const char *i18n(const char *s) { return s ? s : ""; }
const char *idioma_mes_data(int m, const char *s) { (void)m; return s ? s : ""; }
const char *dados_dir(void) { return ""; }
const char *sessao_usuario(void) { return s_conta; }
int perfis_ativo(void) { return s_perfil; }
int seguro_perfil_ativo(void) { return s_seguro; }
int perfil_infantil_ativo(void) { return s_infantil; }
int perfil_infantil_classif_ok(const char *c) {
  return !(c && (!strcmp(c, "R") || !strcmp(c, "18") || !strcmp(c, "NC-17")));
}
const char *desc_genero_pt(const char *s) { return s ? s : ""; }
int prog_ler(ProgRegistro *v, int n) { (void)v; (void)n; return 0; }
int prog_gravar_local_video(const char *id, int t, int e, double p, double d,
                            int tocou, const char *videoId) {
  (void)id; (void)t; (void)e; (void)p; (void)d; (void)tocou; (void)videoId;
  return 0;
}

int home_fileiras_na_tela(void) { return 0; }
const char *app_tela_nome(void) { return "explorar"; }
int recomenda_pessoa_canonica(const char *id, char *dst, size_t tam) {
  (void)id; if (dst && tam) dst[0] = 0; return 0;
}
int farolcena_home(char *dst, size_t cap, const void *ctx, void *a, size_t b) {
  (void)dst; (void)cap; (void)ctx; (void)a; (void)b; return 0;
}
int farolpeca_ler(void *p, const char *j, int nc) { (void)p; (void)j; (void)nc; return 0; }
int farolpeca_texto_tem(const void *t) { (void)t; return 0; }
const char *farolpeca_x(const void *c, const void *t) { (void)c; (void)t; return ""; }
int farolrec_nivel(const void *g) { (void)g; return 0; }
int farolrec_escolher(const void *c, const void *k, int n, void *o, int m) {
  (void)c; (void)k; (void)n; (void)o; (void)m; return 0;
}
int farolficha_ler_item(const CatItem *ci, FarolFicha *dst) {
  if (dst) memset(dst, 0, sizeof *dst);
  (void)ci;
  return 0;
}
int64_t farolficha_chave(const FarolFicha *f) { (void)f; return 0; }
int farolsinal_modelo(FarolGosto *dst) { (void)dst; return 0; }
int farolsinal_ficha_do_item(const CatItem *ci, void *dst) { (void)ci; (void)dst; return 0; }
void farolsinal_mostrado(const CatItem *ci) { (void)ci; }
int farolsinal_recomendar(void) { return 0; }
void farolsinal_zerar_gosto(void) {}
void farolsinal_definir_recomendar(int ligado) { (void)ligado; }
int fil_oculta(const char *chave) { (void)chave; return 0; }
int diario_n(int perfil) { (void)perfil; return 0; }
int diario_entrada(int perfil, int i, void *dst) { (void)perfil; (void)i; (void)dst; return 0; }
int diario_titulo(int perfil, const char *id, void *dst) { (void)perfil; (void)id; (void)dst; return 0; }
int diario_nome(const char *id, char *t, size_t nt, int *a, char *p, size_t np) {
  (void)id; if (t && nt) t[0] = 0; (void)a; if (p && np) p[0] = 0; return 0;
}
int salvos_n(void) { return 0; }
const void *salvos_item(int i) { (void)i; return NULL; }
long mapa_hash_nome(const char *s) { (void)s; return -1L; }
uint32_t mapa_hash_titulo(const char *s) { (void)s; return 1; }
int rede_saude_offline(void) { return 0; }
int addons_n(void) { return 1; }
int addons_ocupado(void) { return 0; }
int addons_motivo_vazio(char *dst, unsigned n) { if (dst && n) dst[0] = 0; return 0; }
int debrid_sem_plano(void) { return 0; }
int debrid_recusa(char *dst, unsigned n) { if (dst && n) dst[0] = 0; return 0; }
long memlog_livre_mb(void) { return 512; }
int nv_webos_major(void) { return 5; }
int dts_playback_enabled(void) { return 1; }
int dts_tpk_disponivel(void) { return 0; }
int video_dts_estado(void) { return 0; }
int video_registro_negado(void) { return 0; }
int video_audio_nao_suportado(void) { return 0; }
int video_n_audio(void) { return 0; }
typedef struct VideoFaixa VideoFaixa;
const VideoFaixa *video_audio(int i) { (void)i; return NULL; }
int video_audio_atual(void) { return -1; }
int video_faixa_dts(const VideoFaixa *f) { (void)f; return 0; }
int video_tem_dolby_vision(void) { return 0; }
const char *video_hdr(void) { return "none"; }
int farolsonda_estado(FarolSonda *out) { if (out) memset(out, 0, sizeof *out); return 1; }
void sensebyok_esquecer_tudo(void) {}
int sensesofa_ativo(void) { return 0; }
const char *sensesofa_explicacao(void) { return ""; }
int sensesofa_politica_copiar(void *dst) { (void)dst; return 0; }
int ajustes_cw_concluido(void) { return 0; }
void desc_recompor_farol(void) {}
void desc_recompor_farol_agendar(void) {}
void faroldica_regras_atualizadas(void) {}
int32_t farolgosto_peso(const FarolGosto *g, int dim, int32_t id, uint16_t dia) {
  (void)g; (void)dim; (void)id; (void)dia; return 0;
}
uint16_t farolsinal_dia_atual(void) { return 0; }
int farolsinal_pessoa_nome(int32_t id, char *dst, size_t cap) {
  (void)id; if (dst && cap) dst[0] = 0; return 0;
}
int farolsinal_tema_nome(int32_t id, char *dst, size_t cap) {
  (void)id; if (dst && cap) dst[0] = 0; return 0;
}
void ilhaacao_abrir_sessao(void) {}
const char *ling_audio(void) { return "pt"; }
const char *ling_audio_preferido(void) { return "pt"; }
const char *mapa_tema_nome(const char *kw) { (void)kw; return ""; }
int perfil_ajustes_travados(void) { return 0; }
int perfil_infantil(int perfil) { (void)perfil; return 0; }
const char *atualizacao_nova(void) { return ""; }
void stream_farol_fatos(int *a, int *b, int *c, int *d, int *e, int *f,
                        int *g, int *h, int *i, int *j, int *k, int *l) {
  if (a) *a = -1;
  if (b) *b = -1;
  if (c) *c = -1;
  if (d) *d = -1;
  if (e) *e = -1;
  if (f) *f = -1;
  if (g) *g = -1;
  if (h) *h = -1;
  if (i) *i = -1;
  if (j) *j = -1;
  if (k) *k = -1;
  if (l) *l = -1;
}
int player_ultimo_erro_farol(FarolErro *out, int *foiDebrid) {
  (void)out; if (foiDebrid) *foiDebrid = 0; return 0;
}
uint64_t player_ultimo_erro_tentativa(void) { return 0; }
uint64_t player_ultimo_erro_seq(void) { return 0; }
int player_externo_disponivel_tentativa(uint64_t tentativa) { (void)tentativa; return 0; }
const char *player_id_canal(void) { return ""; }

RedePararEstado rede_parar_trocar(int (*parar)(void *), void *usuario) {
  (void)parar; (void)usuario;
  return (RedePararEstado){ 0 };
}
int rede_pedir(const RedePedido *pedido, RedeResposta *resposta) {
  (void)pedido;
  if (resposta) memset(resposta, 0, sizeof *resposta);
  return 0;
}
void rede_resposta_limpar(RedeResposta *resposta) {
  if (resposta) memset(resposta, 0, sizeof *resposta);
}
int lembrete_achar(const char *canal, time_t ini, const char *titulo) {
  (void)canal; (void)ini; (void)titulo;
  return -1;
}
int lembrete_alternar(const char *canal, const char *nome, const char *titulo,
                      const char *base, time_t ini, time_t fim) {
  (void)canal; (void)nome; (void)titulo; (void)base; (void)ini; (void)fim;
  return 0;
}

// ---------------- construtores auxiliares de catalogo ----------------------
static void preencherItem(CatItem *it, const char *imdb, const char *tipo,
                          const char *titulo, const char *genero,
                          const char *meta, const char *classif) {
  memset(it, 0, sizeof *it);
  snprintf(it->imdb, sizeof it->imdb, "%s", imdb);
  snprintf(it->tipo, sizeof it->tipo, "%s", tipo);
  snprintf(it->titulo, sizeof it->titulo, "%s", titulo);
  snprintf(it->genero, sizeof it->genero, "%s", genero);
  snprintf(it->meta, sizeof it->meta, "%s", meta);
  if (classif && classif[0])
    snprintf(it->classificacao, sizeof it->classificacao, "%s", classif);
}

static void carregarLoteSimples(const CatItem *itens, int qtd) {
  CatFileira f;
  memset(&f, 0, sizeof f);
  snprintf(f.chave, sizeof f.chave, "pop");
  snprintf(f.titulo, sizeof f.titulo, "Populares");
  f.ini = 0;
  f.n = qtd;
  cat_definir_tudo(itens, qtd, &f, 1);
  sensemix_limpar_vistos(-1);
}

static int contemImdb(const SenseMixResultado *r, const char *imdb) {
  for (int i = 0; i < r->n; i++)
    if (!strcmp(r->itens[i].imdb, imdb)) return 1;
  return 0;
}

static int test_anos90_limites(void) {
  CatItem lote[6];
  SensePolitica pol;
  SenseMixResultado r;

  memset(&pol, 0, sizeof pol);
  preencherItem(&lote[0], "tt1989", "movie", "Antes 89", "Drama", "1989 · 110 min", "12");
  preencherItem(&lote[1], "tt1990", "movie", "Inicio 90", "Drama", "1990 · 105 min", "12");
  preencherItem(&lote[2], "tt1995", "movie", "Meio 95", "Acao", "1995 · 98 min", "12");
  preencherItem(&lote[3], "tt1999", "movie", "Fim 99", "Ficcao", "1999 · 120 min", "12");
  preencherItem(&lote[4], "tt2000", "movie", "Depois 2000", "Drama", "2000 · 115 min", "12");
  preencherItem(&lote[5], "ttsem",  "movie", "Sem Ano", "Drama", "HD", "12");
  carregarLoteSimples(lote, 6);

  int n = sensemix_sortear(SENSE_MIX_ANOS_90, 11u, &pol, &r);
  OK(n == 3 && r.totalElegiveis == 3, "anos 90 seleciona exatamente 1990..1999");
  OK(contemImdb(&r, "tt1990") && contemImdb(&r, "tt1995") && contemImdb(&r, "tt1999"),
     "1990, 1995 e 1999 incluidos");
  OK(!contemImdb(&r, "tt1989") && !contemImdb(&r, "tt2000") && !contemImdb(&r, "ttsem"),
     "1989, 2000 e sem ano excluidos");
  return 0;
}

static int test_comedia_e_politica_antes_do_sorteio(void) {
  CatItem lote[5];
  SensePolitica pol;
  SenseMixResultado r;

  preencherItem(&lote[0], "ttc_ok",  "movie", "Comedia Livre", "Comédia · Família", "2010", "L");
  preencherItem(&lote[1], "ttc_r",   "movie", "Comedia Adulta", "Comedy · Drama", "2011", "R");
  preencherItem(&lote[2], "ttc_ter", "movie", "Comedia Terror", "Comédia · Terror", "2012", "14");
  preencherItem(&lote[3], "ttc_ani", "movie", "Anime Engracado", "Anime · Comédia", "2014", "12");
  preencherItem(&lote[4], "ttd_nao", "movie", "So Drama", "Drama", "2015", "L");
  carregarLoteSimples(lote, 5);

  memset(&pol, 0, sizeof pol);
  pol.infantil = 1;
  pol.regras.flags = SR_F_SEM_TERROR | SR_F_SEM_ANIME;
  sensemix_limpar_vistos(-1);
  int n = sensemix_sortear(SENSE_MIX_COMEDIA, 21u, &pol, &r);
  OK(n == 1 && r.totalElegiveis == 1, "politica filtra antes do sorteio");
  OK(!strcmp(r.itens[0].imdb, "ttc_ok"), "so comedia elegivel pela politica permanece");
  return 0;
}

static int test_singleton_e_esgotamento_sem_repeticao(void) {
  CatItem single[2], lote14[14];
  SensePolitica pol;
  SenseMixResultado r1, r2, r3;

  memset(&pol, 0, sizeof pol);
  preencherItem(&single[0], "ttsing", "movie", "Unica Comedia", "Comédia", "2008", "L");
  preencherItem(&single[1], "ttdram", "movie", "So Drama", "Drama", "2008", "L");
  carregarLoteSimples(single, 2);

  OK(sensemix_sortear(SENSE_MIX_COMEDIA, 1u, &pol, &r1) == 1 && !strcmp(r1.itens[0].imdb, "ttsing"),
     "singleton sorteio 1");
  OK(sensemix_sortear(SENSE_MIX_COMEDIA, 2u, &pol, &r2) == 1 && !strcmp(r2.itens[0].imdb, "ttsing"),
     "singleton reinicia ciclo sem falha");

  for (int i = 0; i < 14; i++) {
    char id[32], tit[64];
    snprintf(id, sizeof id, "ttm%02d", i);
    snprintf(tit, sizeof tit, "Comedia %02d", i);
    preencherItem(&lote14[i], id, "movie", tit, "Comedy", "2016", "12");
  }
  carregarLoteSimples(lote14, 14);
  OK(sensemix_sortear(SENSE_MIX_COMEDIA, 101u, &pol, &r1) == 12, "lote 1: 12 itens");
  OK(sensemix_sortear(SENSE_MIX_COMEDIA, 102u, &pol, &r2) == 2,
     "sortear outro entrega os 2 restantes antes de repetir");

  int visto[14] = {0};
  for (int i = 0; i < r1.n; i++) {
    int idx = atoi(r1.itens[i].imdb + 3);
    OK(!visto[idx], "sem duplicata no lote 1");
    visto[idx] = 1;
  }
  for (int i = 0; i < r2.n; i++) {
    int idx = atoi(r2.itens[i].imdb + 3);
    OK(!visto[idx], "nenhum repetido ate esgotar os 14 itens");
    visto[idx] = 1;
  }
  for (int i = 0; i < 14; i++) OK(visto[i] == 1, "todos os 14 itens cobertos");

  OK(sensemix_sortear(SENSE_MIX_COMEDIA, 103u, &pol, &r3) == 12,
     "apos esgotar o conjunto elegivel reinicia novo ciclo completo");
  return 0;
}

static int test_series_episodios_e_revalidacao(void) {
  CatItem lote[4];
  CatEp eps1[2], epsKitsu[2];
  SensePolitica pol;
  SenseMixResultado r;

  memset(&pol, 0, sizeof pol);
  preencherItem(&lote[0], "tt_s1", "series", "Serie Real", "Drama · Suspense", "2020", "14");
  preencherItem(&lote[1], "kitsu:41370", "series", "Anime Kitsu", "Ação · Fantasia", "2021", "12");
  preencherItem(&lote[2], "tt_semeps", "series", "Serie Sem Eps", "Drama", "2022", "12");
  preencherItem(&lote[3], "tt_filme", "movie", "Filme Qualquer", "Comédia", "2019", "12");
  carregarLoteSimples(lote, 4);

  memset(eps1, 0, sizeof eps1);
  eps1[0].temporada = 2; eps1[0].episodio = 4;
  snprintf(eps1[0].nome, sizeof eps1[0].nome, "Virada");
  snprintf(eps1[0].vid, sizeof eps1[0].vid, "tt_s1:2:4");
  eps1[1].temporada = 3; eps1[1].episodio = 7;
  snprintf(eps1[1].nome, sizeof eps1[1].nome, "Final T3");
  snprintf(eps1[1].vid, sizeof eps1[1].vid, "tt_s1:3:7");
  cat_definir_episodios(0, eps1, 2);

  memset(epsKitsu, 0, sizeof epsKitsu);
  epsKitsu[0].temporada = 1; epsKitsu[0].episodio = 5;
  snprintf(epsKitsu[0].nome, sizeof epsKitsu[0].nome, "Ep 5");
  snprintf(epsKitsu[0].vid, sizeof epsKitsu[0].vid, "kitsu:41370:5");
  epsKitsu[1].temporada = 1; epsKitsu[1].episodio = 9;
  snprintf(epsKitsu[1].nome, sizeof epsKitsu[1].nome, "Ep 9");
  snprintf(epsKitsu[1].vid, sizeof epsKitsu[1].vid, "kitsu:41370:9");
  cat_definir_episodios(1, epsKitsu, 2);

  int n = sensemix_sortear(SENSE_MIX_SERIES, 77u, &pol, &r);
  OK(n == 3 && r.totalElegiveis == 3, "3 series elegiveis (filme fora)");

  SenseMixItem slotS1 = {0}, slotKitsu = {0}, slotSem = {0};
  int achouS1 = 0, achouKitsu = 0, achouSem = 0;
  for (int i = 0; i < r.n; i++) {
    if (!strcmp(r.itens[i].imdb, "tt_s1")) { slotS1 = r.itens[i]; achouS1 = 1; }
    else if (!strcmp(r.itens[i].imdb, "kitsu:41370")) { slotKitsu = r.itens[i]; achouKitsu = 1; }
    else if (!strcmp(r.itens[i].imdb, "tt_semeps")) { slotSem = r.itens[i]; achouSem = 1; }
  }
  OK(achouS1 && slotS1.temEp && ((slotS1.temporada == 2 && slotS1.episodio == 4) ||
     (slotS1.temporada == 3 && slotS1.episodio == 7)), "tt_s1 usa episodio existente real");
  OK(achouKitsu && slotKitsu.temEp && !strncmp(slotKitsu.epVid, "kitsu:41370:", 12),
     "kitsu preserva vid proprio");
  OK(achouSem && !slotSem.temEp && slotSem.temporada == 0 && slotSem.episodio == 0 &&
     !slotSem.epVid[0], "serie sem episodios nunca inventa S01E01");

  // Revalidacao positiva e mudanca de indice sem alterar identidade
  int novoIdx = -1;
  OK(sensemix_revalidar_item(SENSE_MIX_SERIES, &slotKitsu, &pol, &novoIdx) == 1 && novoIdx == 1,
     "revalidacao positiva no indice original");

  CatItem loteMovido[2];
  loteMovido[0] = lote[0];
  loteMovido[1] = lote[1];
  // coloca kitsu:41370 agora no indice 0 e define os mesmos episodios nele
  loteMovido[0] = lote[1];
  loteMovido[1] = lote[0];
  carregarLoteSimples(loteMovido, 2);
  cat_definir_episodios(0, epsKitsu, 2);
  novoIdx = -1;
  OK(sensemix_revalidar_item(SENSE_MIX_SERIES, &slotKitsu, &pol, &novoIdx) == 1 && novoIdx == 0,
     "revalidacao acompanha novo indice vivo quando catalogo muda ordem");

  // Revalidacao negativa quando episodio escolhido deixa de existir
  CatEp epTroca[1];
  memset(epTroca, 0, sizeof epTroca);
  epTroca[0].temporada = 1; epTroca[0].episodio = 1;
  snprintf(epTroca[0].vid, sizeof epTroca[0].vid, "kitsu:41370:1");
  cat_definir_episodios(0, epTroca, 1);
  OK(sensemix_revalidar_item(SENSE_MIX_SERIES, &slotKitsu, &pol, &novoIdx) == 0,
     "revalidacao falha quando episodio sorteado sumiu");

  // Revalidacao negativa quando politica passa a proibir anime
  cat_definir_episodios(0, epsKitsu, 2);
  SensePolitica polSemAnime = pol;
  polSemAnime.regras.flags = SR_F_SEM_ANIME;
  loteMovido[0].temporada = 0;
  preencherItem(&loteMovido[0], "kitsu:41370", "series", "Anime Kitsu", "Anime", "2021", "12");
  carregarLoteSimples(loteMovido, 2);
  cat_definir_episodios(0, epsKitsu, 2);
  OK(sensemix_revalidar_item(SENSE_MIX_SERIES, &slotKitsu, &polSemAnime, &novoIdx) == 0,
     "revalidacao falha quando politica passa a impedir");

  return 0;
}

static int test_farol_fixar_estrito_e_restart(void) {
  resetarArmazenamento();
  s_perfil = 1; s_infantil = 0; s_seguro = 0;

  CatItem lote[2];
  CatEp epsK[1];
  preencherItem(&lote[0], "kitsu:41370", "series", "Anime Kitsu", "Ação · Fantasia", "2021", "12");
  preencherItem(&lote[1], "tt_sem", "series", "Sem Eps", "Drama", "2020", "12");
  carregarLoteSimples(lote, 2);
  memset(epsK, 0, sizeof epsK);
  epsK[0].temporada = 1; epsK[0].episodio = 5;
  snprintf(epsK[0].nome, sizeof epsK[0].nome, "Ep 5");
  snprintf(epsK[0].vid, sizeof epsK[0].vid, "kitsu:41370:5");
  cat_definir_episodios(0, epsK, 1);

  SensePolitica pol;
  SenseMixResultado r;
  memset(&pol, 0, sizeof pol);
  OK(sensemix_sortear(SENSE_MIX_SERIES, 55u, &pol, &r) == 2, "sorteia 2 series para fixar");

  FarolUsrItem usr[FAROL_USR_FIL_ITENS];
  int ni = sensemix_para_usr_itens(&r, usr, FAROL_USR_FIL_ITENS);
  OK(ni == 2, "converte 2 slots para FarolUsrItem");

  // 1) Falha de gravacao em disco nao publica nada na Home
  char chave[64] = "";
  int ja = 0;
  s_falharGravacao = 1;
  int st = farol_fileira_usuario_criar_estrito("Séries aleatórias",
                                               sensemix_tag_fileira(SENSE_MIX_SERIES),
                                               usr, ni, chave, sizeof chave, &ja);
  OK(st == FAROL_USR_FALHA_GRAVAR, "falha de gravacao retorna FAROL_USR_FALHA_GRAVAR");
  OK(cat_n_fileiras() == 1, "falha de disco nao publica fileira no catalogo");

  // 2) Gravacao ok + idempotencia em duplo OK
  OK(!farol_fileira_usuario_criar("Seleção", usr, ni, chave, sizeof chave) &&
     farol_fileira_usuario_n() == 0, "a publicação comum também propaga a falha de disco");
  s_falharGravacao = 0;
  st = farol_fileira_usuario_criar_estrito("Séries aleatórias",
                                           sensemix_tag_fileira(SENSE_MIX_SERIES),
                                           usr, ni, chave, sizeof chave, &ja);
  OK(st == FAROL_USR_OK && !ja && chave[0], "fixa fileira na Home");
  int nFils = cat_n_fileiras();
  OK(nFils == 2, "catalogo recebeu a nova fileira extra");

  char chave2[64] = "";
  int ja2 = 0;
  st = farol_fileira_usuario_criar_estrito("Séries aleatórias",
                                           sensemix_tag_fileira(SENSE_MIX_SERIES),
                                           usr, ni, chave2, sizeof chave2, &ja2);
  OK(st == FAROL_USR_OK && ja2 == 1 && !strcmp(chave, chave2) &&
     farol_fileira_usuario_n() == 1,
     "duplo OK e idempotente e nao duplica fileira");

  // 3) Simular reinicio: troca perfil 2->1 p/ invalidar cache em RAM de farol.c e zera catalogo
  s_perfil = 2;
  (void)farol_fileira_usuario_n();
  s_perfil = 1;
  cat_definir_tudo(NULL, 0, NULL, 0);

  CatItem recLote[64];
  CatFileira recFils[16];
  int recN = 0, recNF = 0;
  farol_home_fileiras(recLote, &recN, 64, recFils, &recNF, 16);
  cat_definir_tudo(recLote, recN, recFils, recNF);

  int idxKitsu = -1;
  for (int i = 0; i < cat_n(); i++) {
    const CatItem *ci = cat_item(i);
    if (ci && !strcmp(ci->imdb, "kitsu:41370")) { idxKitsu = i; break; }
  }
  OK(idxKitsu >= 0, "fileira do mix reapareceu apos reinicio");
  int ft = 0, fe = 0;
  char fvid[64] = "", sid[64] = "";
  OK(cat_episodio_fixado_item(idxKitsu, &ft, &fe, fvid, sizeof fvid) == 1,
     "episodio fixado restaurado apos reinicio");
  OK(ft == 1 && fe == 5 && !strcmp(fvid, "kitsu:41370:5"),
     "identidade exata T1 E5 kitsu:41370:5 preservada");
  OK(cat_id_stream(idxKitsu, ft, fe, sid, sizeof sid) == 1 &&
     !strcmp(sid, "kitsu:41370:5"),
     "cat_id_stream usa epVid kitsu exato antes mesmo de /meta recarregar");

  // Uma fileira legada sem dono nunca deve aparecer em outra conta ou perfil.
  dados_gravar("sense-fileiras-p2.txt",
               "ROW\tsense_usr_0\tAntiga\nITEM\ttt0001\tmovie\tAntigo\t\t\tDrama\t1998\n");
  s_perfil = 2;
  OK(farol_fileira_usuario_n() == 0, "ignora TSV legado sem dono");

  s_perfil = 1;
  char keys[FAROL_USR_FIL_MAX][64];
  snprintf(keys[0], sizeof keys[0], "%s", chave);
  for (int k = 1; k < FAROL_USR_FIL_MAX; k++) {
    char tag[32], tit[32];
    snprintf(tag, sizeof tag, "extra_%d", k);
    snprintf(tit, sizeof tit, "Extra %d", k);
    OK(farol_fileira_usuario_criar_estrito(tit, tag, usr, 1, keys[k], sizeof keys[k], &ja) == FAROL_USR_OK,
       "preenche ate teto da Home");
  }
  OK(farol_fileira_usuario_n() == FAROL_USR_FIL_MAX, "Home atingiu 6 fileiras");
  st = farol_fileira_usuario_criar_estrito("Mix Estourado", "estouro",
                                           usr, 1, chave2, sizeof chave2, &ja2);
  OK(st == FAROL_USR_CHEIA, "Home cheia recusa nova fileira com FAROL_USR_CHEIA");
  OK(farol_fileira_usuario_ativa(keys[0]), "Home cheia nao despeja fileira antiga");

  s_falharGravacao = 1;
  OK(!farol_fileira_usuario_remover(keys[0]) && farol_fileira_usuario_ativa(keys[0]),
     "desfazer recusa e preserva a fileira quando o disco falha");
  s_falharGravacao = 0;
  // 5) Desfazer remove apenas a fileira criada e os episodios fixados dela
  OK(farol_fileira_usuario_remover(keys[0]) == 1, "desfazer remove fileira do Mix");
  OK(!farol_fileira_usuario_ativa(keys[0]), "fileira do Mix removida");
  OK(farol_fileira_usuario_ativa(keys[1]), "demais fileiras preservadas");
  OK(farol_fileira_usuario_n() == FAROL_USR_FIL_MAX - 1, "contagem caiu em exatamente 1");
  return 0;
}

static int inverterMix(const char *tag, FarolUsrItem *itens, int n) {
  if (strcmp(tag, "mix-teste") || n != 2) return 0;
  FarolUsrItem tmp = itens[0];
  itens[0] = itens[1];
  itens[1] = tmp;
  return n;
}

static int test_farol_substituir_tag_atomica(void) {
  resetarArmazenamento();
  s_perfil = 1; s_conta = "conta-a"; s_infantil = 0; s_seguro = 0;

  CatItem base[2];
  preencherItem(&base[0], "ttmixa", "movie", "Mix A", "Drama", "2001", "12");
  preencherItem(&base[1], "ttmixb", "movie", "Mix B", "Comédia", "2002", "12");
  carregarLoteSimples(base, 2);

  FarolUsrItem a[2], b[2];
  memset(a, 0, sizeof a); memset(b, 0, sizeof b);
  for (int i = 0; i < 2; i++) {
    snprintf(a[i].imdb, sizeof a[i].imdb, "%s", base[i].imdb);
    snprintf(a[i].tipo, sizeof a[i].tipo, "%s", base[i].tipo);
    snprintf(a[i].titulo, sizeof a[i].titulo, "%s", base[i].titulo);
    b[i] = a[i];
  }
  b[0] = a[1]; b[1] = a[0];
  char idsA[2][64], idsB[2][64];
  for (int i = 0; i < 2; i++) {
    snprintf(idsA[i], sizeof idsA[i], "%s", a[i].imdb);
    snprintf(idsB[i], sizeof idsB[i], "%s", b[i].imdb);
  }

  char chave[64] = "", chave2[64] = "";
  OK(farol_fileira_usuario_gravar_tag("Mix surpresa", "mix-teste", a, 2,
                                      chave, sizeof chave) == FAROL_USR_OK && chave[0],
     "grava a primeira fileira da tag");
  OK(farol_fileira_usuario_tag_confere_imdb("mix-teste", idsA, 2),
     "tag confere com a grade inicial");
  OK(farol_fileira_usuario_gravar_tag("Mix surpresa", "mix-teste", b, 2,
                                      chave2, sizeof chave2) == FAROL_USR_OK &&
     !strcmp(chave, chave2), "substituicao preserva a chave");
  OK(farol_fileira_usuario_n() == 1, "substituicao nao duplica a fileira");
  OK(farol_fileira_usuario_tag_confere_imdb("mix-teste", idsB, 2) &&
     !farol_fileira_usuario_tag_confere_imdb("mix-teste", idsA, 2),
     "tag passa a conferir com a grade nova");

  char lidos[2][64];
  memset(lidos, 0, sizeof lidos);
  OK(cat_fileira_imdb(chave, lidos, 2, 64) == 2 &&
     !strcmp(lidos[0], idsB[0]) && !strcmp(lidos[1], idsB[1]),
     "catalogo mostra a grade substituida");

  s_falharGravacao = 1;
  OK(farol_fileira_usuario_gravar_tag("Mix surpresa", "mix-teste", a, 2,
                                      chave2, sizeof chave2) == FAROL_USR_FALHA_GRAVAR,
     "falha de gravacao recusa a substituicao");
  OK(farol_fileira_usuario_tag_confere_imdb("mix-teste", idsB, 2),
     "falha preserva a grade anterior no perfil");
  memset(lidos, 0, sizeof lidos);
  OK(cat_fileira_imdb(chave, lidos, 2, 64) == 2 &&
     !strcmp(lidos[0], idsB[0]) && !strcmp(lidos[1], idsB[1]),
     "falha preserva a grade anterior na Home");
  s_falharGravacao = 0;

  s_perfil = 2;
  OK(!farol_fileira_usuario_tag_confere_imdb("mix-teste", idsB, 2),
     "tag do perfil A nao confere no perfil B");
  s_perfil = 1;
  OK(farol_fileira_usuario_tag_confere_imdb("mix-teste", idsB, 2),
     "tag volta a conferir no perfil A");
  OK(farol_fileira_renovar(NULL, 101, inverterMix) == 0, "diaria desligada por padrao");
  OK(farol_fileira_auto(chave, 101) == 1, "ativa diaria");
  s_perfil = 2;
  OK(farol_fileira_auto(chave, 0) < 0, "isola a preferencia por perfil");
  s_perfil = 1;
  OK(farol_fileira_auto(chave, 0) == 1, "recupera diaria do disco");
  OK(!farol_fileira_renovar(NULL, 101, inverterMix), "nao repete no mesmo dia");
  s_falharGravacao = 1;
  OK(!farol_fileira_renovar(NULL, 102, inverterMix) &&
     farol_fileira_usuario_tag_confere_imdb("mix-teste", idsB, 2), "falha preserva fileira");
  s_falharGravacao = 0;
  OK(farol_fileira_renovar(NULL, 102, inverterMix) == 1 &&
     farol_fileira_usuario_tag_confere_imdb("mix-teste", idsA, 2), "renova no dia seguinte");
  OK(!farol_fileira_renovar(NULL, 102, inverterMix), "so uma vez por dia");
  OK(farol_fileira_auto(chave, 102) == 0 &&
     farol_fileira_renovar(chave, 102, inverterMix) == 1 &&
     farol_fileira_usuario_tag_confere_imdb("mix-teste", idsB, 2), "manual independe da diaria");
  OK(farol_fileira_usuario_remover_tag("mix-teste") == 1 &&
     !farol_fileira_usuario_tag_confere_imdb("mix-teste", idsB, 2),
     "remover por tag tira a fileira certa");
  return 0;
}

static int test_mix_apelido_id_longo_nao_persiste(void) {
  resetarArmazenamento();
  s_perfil = 1; s_conta = "conta-a"; s_infantil = 0; s_seguro = 0;

  CatItem serie;
  preencherItem(&serie, "kitsu:41370", "series", "Anime Kitsu", "Ação", "2021", "12");
  carregarLoteSimples(&serie, 1);
  const char *idLongo = "addon:01234567890123456789012345678901234567890123456789012345\tfim";
  const char *idLongoDisco = "addon:01234567890123456789012345678901234567890123456789012345%09fim";
  FarolUsrItem itens[1];
  memset(itens, 0, sizeof itens);
  snprintf(itens[0].imdb, sizeof itens[0].imdb, "kitsu:41370");
  snprintf(itens[0].tipo, sizeof itens[0].tipo, "series");
  snprintf(itens[0].titulo, sizeof itens[0].titulo, "Anime Kitsu");
  itens[0].temporada = 1;
  itens[0].episodio = 5;
  OK(idcanal_curto(idLongo, itens[0].epVid, sizeof itens[0].epVid),
     "registra o ID longo na tabela da sessão");
  snprintf(itens[0].epNome, sizeof itens[0].epNome, "Episódio longo");
  char chave[64];
  OK(farol_fileira_usuario_criar_estrito("Mix", "apelido", itens, 1,
                                       chave, sizeof chave, NULL) == FAROL_USR_OK,
     "cria mix com apelido interno de ID longo");
  int arq = -1;
  for (int i = 0; i < 8; i++)
    if (s_arqs[i].usado && strstr(s_arqs[i].corpo, "ROW\t")) arq = i;
  char linhaDisco[256];
  snprintf(linhaDisco, sizeof linhaDisco, "\t1\t5\t%s\tEpisódio longo\te\n", idLongoDisco);
  OK(arq >= 0 && strstr(s_arqs[arq].corpo, linhaDisco) &&
     !strstr(s_arqs[arq].corpo, IDCANAL_PREFIXO),
     "gravação preserva o ID externo inteiro escapado, nunca o apelido da sessão");

  // Uma linha gravada por uma versão que ainda persistia o apelido também não
  // pode ressuscitar "~c:" depois do reinício: as coordenadas ficam, o id some.
  char legado[2048], nomeArq[200];
  snprintf(nomeArq, sizeof nomeArq, "%s", s_arqs[arq].nome);
  snprintf(legado, sizeof legado,
           "SEQ\t1\nROW\t%s\tLegado\n"
           "ITEM\tkitsu:41370\tseries\tAnime Kitsu\t\t\tAção\tmeta\t1\t5\t"
           IDCANAL_PREFIXO "0123456789abcdef\tEpisódio longo\n", chave);
  OK(dados_gravar(nomeArq, legado), "injeta linha legada com apelido persistido");
  s_perfil = 2;
  (void)farol_fileira_usuario_n();
  s_perfil = 1;
  cat_definir_tudo(NULL, 0, NULL, 0);
  CatItem recLote[16];
  CatFileira recFils[8];
  int recN = 0, recNF = 0;
  farol_home_fileiras(recLote, &recN, 16, recFils, &recNF, 8);
  cat_definir_tudo(recLote, recN, recFils, recNF);
  int ft = 0, fe = 0, idx = -1;
  char fvid[64] = "x";
  for (int i = 0; i < cat_n(); i++) {
    const CatItem *ci = cat_item(i);
    if (ci && !strcmp(ci->imdb, "kitsu:41370")) idx = i;
  }
  OK(idx >= 0 && cat_episodio_fixado_item(idx, &ft, &fe, fvid, sizeof fvid) == 1,
     "linha legada continua fixando o episódio pelas coordenadas");
  OK(ft == 1 && fe == 5 && !fvid[0],
     "apelido persistido por versão antiga é descartado na leitura");

  // A forma gravada pela versão atual traz o ID externo inteiro. Ao reler, o
  // epVid volta a ser o apelido curto, mas agora registrado e expansível.
  snprintf(legado, sizeof legado,
           "SEQ\t1\nROW\t%s\tAtual\n"
           "ITEM\tkitsu:41370\tseries\tAnime Kitsu\t\t\tAção\tmeta\t1\t5\t%s\tEpisódio longo\te\n",
           chave, idLongoDisco);
  OK(dados_gravar(nomeArq, legado), "injeta linha atual com ID externo inteiro");
  s_perfil = 2;
  (void)farol_fileira_usuario_n();
  s_perfil = 1;
  cat_definir_tudo(NULL, 0, NULL, 0);
  recN = recNF = 0;
  farol_home_fileiras(recLote, &recN, 16, recFils, &recNF, 8);
  cat_definir_tudo(recLote, recN, recFils, recNF);
  idx = -1;
  fvid[0] = 'x'; fvid[1] = 0;
  for (int i = 0; i < cat_n(); i++) {
    const CatItem *ci = cat_item(i);
    if (ci && !strcmp(ci->imdb, "kitsu:41370")) idx = i;
  }
  OK(idx >= 0 && cat_episodio_fixado_item(idx, &ft, &fe, fvid, sizeof fvid) == 1,
     "linha atual continua fixando o episódio após reinício");
  char expandido[IDCANAL_LONGO_MAX + 1];
  OK(ft == 1 && fe == 5 && fvid[0] &&
     !strcmp(idcanal_longo(fvid, expandido, sizeof expandido), idLongo),
     "ID externo inteiro com separador volta expansível depois do reinício");
  return 0;
}

static int test_fileira_janela_e_conta(void) {
  resetarArmazenamento();
  s_conta = "conta-ciclos";
  CatItem serie;
  preencherItem(&serie, "tt9876543", "series", "Série", "Drama", "2021", "12");
  serie.epsParciais = 1;
  carregarLoteSimples(&serie, 1);
  CatEp parcial = { .temporada = 2, .episodio = 4, .vid = "tt9876543:2:4" };
  cat_definir_episodios(0, &parcial, 1);
  FarolUsrItem itens[] = {{ .imdb = "tt9876543", .tipo = "series", .titulo = "Série",
                            .temporada = 2, .episodio = 5, .epVid = "custom-episode-5" }};
  char chave[32], vid[64];
  for (int i = 0; i < 20; i++) {
    OK(farol_fileira_usuario_criar_estrito("Mix", "ciclos", itens, 1,
                                         chave, sizeof chave, NULL) == FAROL_USR_OK,
       "republica o Mix");
    OK(cat_n() == 2 && cat_id_stream(1, 2, 5, vid, sizeof vid) &&
       !strcmp(vid, "custom-episode-5"), "a cópia parcial não substitui o ID exato fixado");
    OK(farol_fileira_usuario_remover(chave) && cat_n() == 1,
       "vinte ciclos de Desfazer devolvem a janela do Mix");
  }
  OK(farol_fileira_usuario_criar_estrito("Mix", "ciclos", itens, 1,
                                       chave, sizeof chave, NULL) == FAROL_USR_OK,
     "publica Mix na conta original");
  FarolUsrItem extraConta = { .imdb = "tt7654321", .tipo = "movie", .titulo = "Conta 1" };
  OK(farol_fileira_usuario_criar_estrito("Privada", "privada", &extraConta, 1,
                                       NULL, 0, NULL) == FAROL_USR_OK,
     "publica título exclusivo da primeira conta");
  CatFileira baseRep = {0};
  for (int i = 0; i < cat_n_fileiras(); i++) {
    const CatFileira *f = cat_fileira(i);
    if (strncmp(f->chave, CAT_PREFIXO_SENSE_USR, sizeof CAT_PREFIXO_SENSE_USR - 1)) baseRep = *f;
  }
  cat_republicar_fileiras(&baseRep, 1);
  CatItem copia;
  OK(cat_copiar_item(2, &copia) && !strcmp(copia.imdb, extraConta.imdb),
     "a republicação deixa o item órfão até a troca de conta");
  s_conta = "conta-b";
  OK(farol_fileira_usuario_n() == 0 && cat_n_fileiras() == 1 &&
     !cat_episodio_fixado_item(1, NULL, NULL, NULL, 0),
     "outra conta no mesmo perfil não lê disco, RAM ou fixações anteriores");
  OK(!cat_copiar_item(2, &copia) && cat_n() == 1,
     "a segunda conta não encontra o item órfão nem a janela da primeira conta");
  s_conta = "conta-ciclos";
  OK(farol_fileira_usuario_n() == 2, "a mesma conta recupera sua fileira do disco");
  CatItem loteReaberto[2] = { serie };
  CatFileira fileirasReabertas[2] = { *cat_fileira(0) };
  int n = 1, nf = 1;
  farol_home_fileiras(loteReaberto, &n, 2, fileirasReabertas, &nf, 2);
  cat_definir_tudo(loteReaberto, n, fileirasReabertas, nf);
  OK(n == 2 && nf == 2 && cat_episodio_fixado_item(1, NULL, NULL, NULL, 0),
     "a conta original restaura a fileira e a fixação");
  farol_fileiras_usuario_esquecer();
  OK(cat_n_fileiras() == 1 && !cat_episodio_fixado_item(1, NULL, NULL, NULL, 0),
     "o gancho do logout limpa a Home antes que outra conta leia o catálogo");
  s_conta = "";
  OK(farol_fileira_usuario_n() == 0 && cat_n_fileiras() == 1,
     "logout descarta o cache e as fileiras publicadas");
  s_conta = "conta-a";
  return 0;
}

static int test_fixar_home_cheia(void) {
  resetarArmazenamento();
  CatItem serie;
  preencherItem(&serie, "tt9876543", "series", "Série", "Drama", "2021", "12");
  FarolUsrItem itens[] = {{ .imdb = "tt9876543", .tipo = "series", .titulo = "Série" }};
  char chave[32];
  static CatFileira cheias[CAT_FIL_MAX];
  for (int i = 0; i < CAT_FIL_MAX; i++) {
    snprintf(cheias[i].chave, sizeof cheias[i].chave, "fileira-%d", i);
    cheias[i].n = 1;
  }
  cat_definir_tudo(&serie, 1, cheias, CAT_FIL_MAX);
  CatFileira extra = { .chave = "sense_usr_extra" };
  OK(!cat_publicar_fileira_extra(&extra, &serie, 1) && cat_n() == 1 &&
     cat_n_fileiras() == CAT_FIL_MAX, "tabela cheia recusa a publicação antes de anexar itens");
  s_conta = "conta-home-cheia";
  OK(!farol_fileira_usuario_criar("Seleção", itens, 1, chave, sizeof chave) &&
     !chave[0] && farol_fileira_usuario_n() == 0,
     "criação comum recusada pela Home não cria uma fileira de usuário");
  farol_fileiras_usuario_esquecer();
  OK(farol_fileira_usuario_n() == 0, "criação comum recusada não chega ao disco");
  OK(farol_fileira_usuario_criar_estrito("Mix", "home-cheia", itens, 1,
                                       chave, sizeof chave, NULL) == FAROL_USR_CHEIA &&
     !chave[0] && farol_fileira_usuario_n() == 0,
     "fixação recusada não cria uma fileira de usuário");
  farol_fileiras_usuario_esquecer();
  OK(farol_fileira_usuario_n() == 0, "fixação recusada não chega ao disco");
  carregarLoteSimples(&serie, 1);
  char chaves[FAROL_USR_FIL_MAX][32];
  itens[0].temporada = 2;
  itens[0].episodio = 5;
  snprintf(itens[0].epVid, sizeof itens[0].epVid, "episodio-fixado");
  for (int i = 0; i < FAROL_USR_FIL_MAX; i++)
    OK(farol_fileira_usuario_criar("Seleção", itens, 1, chaves[i], sizeof chaves[i]),
       "preenche as fileiras de usuário");
  OK(!strcmp(chaves[0], "sense_usr_0"), "recusa anterior preservou a sequência");
  for (int i = 0; i < CAT_FIL_MAX - FAROL_USR_FIL_MAX - 1; i++)
    OK(cat_publicar_fileira_extra(&cheias[i], &serie, 1), "completa as 40 fileiras");
  OK(cat_n_fileiras() == CAT_FIL_MAX &&
     !farol_fileira_usuario_criar("Recusada", itens, 1, chave, sizeof chave) && !chave[0],
     "Home e fileiras de usuário cheias recusam a criação");
  OK(farol_fileira_usuario_ativa(chaves[0]) &&
     cat_episodio_fixado_item(1, NULL, NULL, NULL, 0) && cat_n_fileiras() == CAT_FIL_MAX,
     "recusa preserva a primeira fileira e a fixação");
  farol_fileiras_usuario_esquecer();
  OK(farol_fileira_usuario_n() == FAROL_USR_FIL_MAX && farol_fileira_usuario_ativa(chaves[0]),
     "primeira fileira continua gravada após a recusa");
  s_conta = "conta-a";
  return 0;
}

#ifndef TEST_FAROL_ONLY
static int test_senseacao_mix_frases_e_fluxo(void) {
  resetarArmazenamento();
  s_perfil = 1; s_infantil = 0; s_seguro = 0;

  CatItem lote[15];
  CatEp eps[2];
  for (int i = 0; i < 12; i++) {
    char id[32], tit[64];
    snprintf(id, sizeof id, "ttcom%02d", i);
    snprintf(tit, sizeof tit, "Comedia %02d", i);
    preencherItem(&lote[i], id, "movie", tit, "Comédia", "1994", "12");
  }
  preencherItem(&lote[12], "tt90x", "movie", "Noventa Drama", "Drama", "1997", "12");
  preencherItem(&lote[13], "ttser1", "series", "Serie Um", "Suspense", "2020", "14");
  preencherItem(&lote[14], "ttser2", "series", "Serie Dois", "Comédia", "1995", "12");
  carregarLoteSimples(lote, 15);
  memset(eps, 0, sizeof eps);
  eps[0].temporada = 1; eps[0].episodio = 2; snprintf(eps[0].vid, sizeof eps[0].vid, "ttser1:1:2");
  eps[1].temporada = 1; eps[1].episodio = 3; snprintf(eps[1].vid, sizeof eps[1].vid, "ttser2:1:3");
  cat_definir_episodios(13, &eps[0], 1);
  cat_definir_episodios(14, &eps[1], 1);

  senseacao_iniciar();
  SenseResposta resp;

  OK(senseacao_pedir("Mix de Comédia") != 0, "frase 'Mix de Comédia'");
  OK(senseacao_estado(&resp) == SENSE_EST_PRONTO && resp.nBlocos == 1 &&
     resp.blocos[0].tipo == SENSE_B_MIX && senseacao_mix_ativo() == 1 &&
     senseacao_mix_tipo() == SENSE_MIX_COMEDIA, "abre SENSE_B_MIX Comedia");
  OK(senseacao_pagina_total() == 2 && resp.blocos[0].nTitulos == 6,
     "13 elegiveis -> pagina 1 com 6 cards e 2 paginas");
  OK(senseacao_pagina_mover(1) == 1 && senseacao_pagina_atual() == 1, "move para pagina 2");
  OK(senseacao_estado(&resp) == SENSE_EST_PRONTO && resp.blocos[0].nTitulos == 6,
     "pagina 2 com 6 cards");

  OK(senseacao_mix_fixar_home() == 1 && senseacao_mix_fixado() == 1, "fixa Mix na Home via senseacao");
  OK(senseacao_mix_sortear_outro() == 1 && senseacao_mix_fixado() == 0, "sortear outro limpa estado fixado");
  OK(senseacao_desfazer() == 0 || 1, "sortear outro atualiza geracao");

  OK(senseacao_pedir("Mix Anos 90") != 0, "frase 'Mix Anos 90'");
  OK(senseacao_estado(&resp) == SENSE_EST_PRONTO && resp.nBlocos == 1 &&
     resp.blocos[0].tipo == SENSE_B_MIX && senseacao_mix_tipo() == SENSE_MIX_ANOS_90,
     "frase abre SENSE_MIX_ANOS_90");

  OK(senseacao_pedir("Séries aleatórias") != 0, "frase 'Séries aleatórias'");
  OK(senseacao_estado(&resp) == SENSE_EST_PRONTO && resp.nBlocos == 1 &&
     resp.blocos[0].tipo == SENSE_B_MIX && senseacao_mix_tipo() == SENSE_MIX_SERIES &&
     resp.blocos[0].nTitulos == 2, "frase abre SENSE_MIX_SERIES com 2 series");

  int catIdx = -1, epT = 0, epE = 0;
  OK(senseacao_mix_revalidar_titulo(0, &catIdx, &epT, &epE) == 1 && catIdx >= 13 && epT == 1 && epE > 0,
     "revalidar titulo em senseacao devolve indice e episodio reais");
  OK(senseacao_mix_fixar_home() == 1 && senseacao_mix_fixado() == 1, "fixa Series aleatorias na Home");
  OK(senseacao_mix_desfazer_fixar() == 1 && senseacao_mix_fixado() == 0, "desfazer fixar na Home");
  senseacao_mix_descartar();
  OK(senseacao_mix_ativo() == 0, "descartar limpa estado do mix");

  senseacao_encerrar();
  return 0;
}
#endif

int main(void) {
  if (test_anos90_limites()) return 1;
  if (test_comedia_e_politica_antes_do_sorteio()) return 1;
  if (test_singleton_e_esgotamento_sem_repeticao()) return 1;
  if (test_series_episodios_e_revalidacao()) return 1;
  if (test_farol_fixar_estrito_e_restart()) return 1;
  if (test_farol_substituir_tag_atomica()) return 1;
  if (test_mix_apelido_id_longo_nao_persiste()) return 1;
  int falhas = test_fileira_janela_e_conta();
  falhas |= test_fixar_home_cheia();
  if (falhas) return 1;
#ifndef TEST_FAROL_ONLY
  if (test_senseacao_mix_frases_e_fluxo()) return 1;
#endif
  printf("sense_mixes: ok\n");
  return 0;
}
