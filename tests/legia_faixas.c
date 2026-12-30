// Prova do desempate do worker pelo fluxo REAL de selecao: dirige a
// legendaAutomatica de faixas.c (incluido inteiro) quadro a quadro com a
// busca de addons aberta/fechando, scoring real de legauto.c e worker
// simulado com atraso. Prova: (1) veredito a tempo decide o empate logo na
// primeira decisao, sem atrasar um quadro; (2) veredito atrasado nao segura
// o play; (3) lista que muda no meio invalida o veredito — indice velho
// nunca se aplica; (4) a ordem do worker nao sobrepuja a pontuacao local.
#include "../src/faixas.c"
#include "../src/ialegenda.c"
#include <assert.h>
#include <unistd.h>

static VideoFaixa emb[4];
static int nEmb, ativa = -1, canal, trocas, semVideo, evitaSdh, sondaPendente;
static int salvouMem, memTituloNone;
int ajustes_legenda_evitar_sdh(void) { return evitaSdh; }
static int consentPerfil = 1;   // farolconsent_llm_ativo simulado
int farolconsent_llm_ativo(void) { return consentPerfil; }
static const char *ultima = "";
static CatItem titulo;
static int temporadaAtual, episodioAtual;
void player_episodio_atual(int *t, int *e) { *t = temporadaAtual; *e = episodioAtual; }
static VideoFaixa audioEng = { .idioma = "eng" };
static char carregadaUrl[300];       // url que a decisao mandou carregar

// ---- lista de addons viva e controlada pelo teste ---------------------------
static Legenda ads[32];
static int nAds, adsFechadas;
int addons_legendas_para_auto(int prazo, int *prontas) {
  (void)prazo; if (prontas) *prontas = adsFechadas; return nAds;
}
const Legenda *addons_legenda(int i) { return i >= 0 && i < nAds ? &ads[i] : NULL; }
int addons_legendas_copiar(Legenda *v, int max, unsigned *geracao, int *prontas) {
  int n = nAds < max ? nAds : max, i;
  static unsigned gen;
  for (i = 0; i < n; i++) v[i] = ads[i];
  if (geracao) *geracao = ++gen;
  if (prontas) *prontas = adsFechadas;
  return n;
}
static void ad(int i, const char *idioma, const char *arquivo) {
  memset(&ads[i], 0, sizeof ads[i]);
  snprintf(ads[i].idioma, sizeof ads[i].idioma, "%s", idioma);
  snprintf(ads[i].arquivo, sizeof ads[i].arquivo, "%s", arquivo);
  snprintf(ads[i].url, sizeof ads[i].url, "https://exemplo.invalid/leg%d-%s", i, arquivo);
  snprintf(ads[i].rotulo, sizeof ads[i].rotulo, "%s", arquivo);
}

// ---- hash fiel (fnv1a) para a impressao — urls distintas, hashes distintos --
uint64_t legsync_hash_url(const char *u) {
  uint64_t h = 1469598103934665603ULL;
  if (!u) return 0;
  for (; *u; u++) { h ^= (unsigned char)*u; h *= 1099511628211ULL; }
  return h;
}

// ---- worker simulado --------------------------------------------------------
static int atrasoWorkerMs, chamadasWorker;
static char enviado[8192];
static const char *ordemWorker = "\"l1\",\"l0\"";
static char *posterFalso(const char *url, int segundos, const char *const *cab,
                         const char *corpo, int *http) {
  (void)segundos; (void)cab;
  if (!strstr(url, "/v1/ia/legenda")) { *http = 404; return NULL; }
  snprintf(enviado, sizeof enviado, "%s", corpo);
  chamadasWorker++;
  if (atrasoWorkerMs) usleep(atrasoWorkerMs * 1000);
  *http = 200;
  static char resp[2048];
  snprintf(resp, sizeof resp,
    "{\"ordem\":[%s],\"confianca\":0.9,\"motivos\":[\"teste\"],\"conjunto\":\"x\"}", ordemWorker);
  return strdup(resp);
}

Uint32 SDL_GetTicks(void) { return 1000; }
const char *i18n(const char *s) { return s; }
int addons_n_legendas(void) { return nAds; }
void addons_legendas_manual(const Legenda *l) { (void)l; }
const CatItem *cat_item(int i) { (void)i; return &titulo; }
int faixasmkv_overlay(const char *c, int t) { (void)c; (void)t; return 0; }
unsigned legenda_carregar_idioma(const char *u, const char *i, LegendaBaixada p, void *ctx) {
  (void)i; (void)p; (void)ctx;
  snprintf(carregadaUrl, sizeof carregadaUrl, "%s", u ? u : "");
  return 1;
}
void legenda_desligar(void) {}
void legenda_pre_reiniciar(void) {}
const char *legenda_idioma(const char *i, const char *a) { (void)a; return i; }
void legendasui_id_addon(const Legenda *l, char out[24]) { (void)l; out[0] = 0; }
void legendasui_reiniciar(void) {}
const LegMem *legmem_do_titulo(const char *t) { (void)t; return NULL; }
void legmem_guardar(const LegMem *e) { (void)e; salvouMem++; }
void legmem_id_titulo(const char *id, char *dst, unsigned tam) { snprintf(dst, tam, "%s", id); }
const char *legmem_ultima(void) { return ultima; }
const char *legmem_preferencia(const char *aj, const LegMem *m, const char *ult, int *origem) {
  (void)m; if (origem) *origem = 0;
  if (memTituloNone) return "none";
  return aj && aj[0] ? aj : ult;
}
void legsync_definir_trocador(LegSyncTrocador t) { (void)t; }
void legsync_definir_trocador_url(LegSyncTrocadorUrl t) { (void)t; }
void legsync_primaria_externa(const char *u, const char *i, const char *o) {
  (void)i; (void)o;
  snprintf(carregadaUrl, sizeof carregadaUrl, "%s", u ? u : "");
}
void legsync_primaria_outra(int e) { (void)e; }
void mkvass_iniciar_ordinal(const char *u, int o) { (void)u; (void)o; }
void mkvass_parar(void) {}
int player_aberto(void) { return 1; }
int player_com_video(void) { return !semVideo; }
const char *player_id_canal(void) { return canal ? "canal" : ""; }
int player_indice(void) { return 0; }
const VideoFaixa *video_audio(int i) { (void)i; return &audioEng; }
int video_audio_atual(void) { return 0; }
int video_n_audio(void) { return 1; }
void video_escolher_legenda(int i) { ativa = i; trocas++; }
int video_n_legenda(void) { return nEmb; }
const VideoFaixa *video_legenda(int i) { return i >= 0 && i < nEmb ? &emb[i] : NULL; }
int video_legenda_atual(void) { return ativa; }
int video_legenda_ordinal_mkv(int i) { (void)i; return -1; }
int video_mkv_sondado(void) { return !sondaPendente; }
void video_sondar_mkv_agora(void) {}
const char *video_url_atual(void) { return "https://example.invalid/video.mkv"; }
void video_velocidade(int centesimos) { (void)centesimos; }
int xtream_url_limitada(const char *u) { (void)u; return 0; }
// stubs do driver de traducao: esta bancada prova o desempate, nao a traducao
void ialegtrad_quadro(double posSeg) { (void)posSeg; }
void ialegtrad_encerrar(void) {}
void ialegtrad_invalidar(void) {}
int ajustes_legenda_forcada_auto(void) { return 0; }
int legmem_exata(const LegMem *m, const int *numeros, const char *const *idiomas,
                 const char *const *nomes, int nEmb, const char *const *idsAdd, int nAdd) {
  (void)m; (void)numeros; (void)idiomas; (void)nomes; (void)nEmb; (void)idsAdd; (void)nAdd;
  return -1;
}
char *rede_postar_st(const char *u, int t, const char *const *c, const char *b, int *h) {
  (void)u; (void)t; (void)c; (void)b; if (h) *h = 0; return NULL;
}

// ---- direcao do fluxo --------------------------------------------------------
static int frameDaDecisao = -1, frameAtual;

static void reiniciarReproducao(void) {
  legAuto = 1; legAutoDesde = 0; legAutoSemComum = 0;
  legIaPedido = 0; legIaImpressao = 0; legIaImpressaoN = 0; legIaGeracao++;
  ativa = -1; trocas = 0; frameDaDecisao = -1; carregadaUrl[0] = 0;
  sondaPendente = 1;   // a sonda do MKV leva um trecho — e a janela do worker
  consentPerfil = 1;
  chamadasWorker = 0; ialegenda_desempate_cancelar();
  nAds = 0; memset(ads, 0, sizeof ads);
}

static void quadros(int n, Uint32 passoMs) {
  static Uint32 relogio = 2000;
  int k;
  for (k = 0; k < n; k++) {
    relogio += passoMs;
    frameAtual++;
    legendaAutomatica(relogio);
    if (!legAuto && frameDaDecisao < 0) frameDaDecisao = frameAtual;
    usleep(15000);
  }
  if (!legAuto && frameDaDecisao < 0) frameDaDecisao = frameAtual;
}

int main(void) {
  snprintf(titulo.imdb, sizeof titulo.imdb, "tt0000001");
  snprintf(titulo.tipo, sizeof titulo.tipo, "movie");
  memset(emb, 0, sizeof emb);
  snprintf(emb[0].idioma, sizeof emb[0].idioma, "eng"); emb[0].tipoLeg = LING_LEG_COMUM;
  nEmb = 1;
  ialegenda_definir_poster(posterFalso);
  ialegenda_definir_url("https://worker.teste.invalid");
  ialegenda_definir_sem_auth(1);
  ialegenda_definir_ativo(1);
  ling_local_legenda("por");

  // == 1. veredito chega DURANTE a busca: empate decidido pelo worker na ==
  // == primeira passada de decisao, sem nenhum quadro a mais de espera.   ==
  reiniciarReproducao();
  ad(0, "por", "Filme.2024.1080p.srt");
  ad(1, "por", "Filme.2024.1080p.srt");
  nAds = 2; adsFechadas = 0; atrasoWorkerMs = 50; ordemWorker = "\"l1\",\"l0\"";
  quadros(4, 150);      // sonda aberta: decisao espera; o veredito chega nessa janela
  assert(chamadasWorker == 1 && legIaPedido);
  assert(strstr(enviado, "\"tipo\":\"filme\"") && !strstr(enviado, "\"temporada\""));
  assert(legAuto);                       // sonda/busca abertas: nenhuma decisao ainda
  { int f0 = frameAtual;
    adsFechadas = 1; sondaPendente = 0;  // sonda e busca fecham juntas
    quadros(1, 150);                     // decide JA, neste mesmo quadro
    assert(!legAuto && frameDaDecisao == f0 + 1);
    assert(strstr(carregadaUrl, "leg1-") != NULL); }   // a preferida do worker
  printf("PASS: veredito a tempo decide o empate na primeira passada, sem atrasar\n");

  // == 2. veredito atrasado: decisao local no mesmo quadro — play nao espera =
  reiniciarReproducao();
  ad(0, "por", "Filme.2024.1080p.srt");
  ad(1, "por", "Filme.2024.1080p.srt");
  nAds = 2; adsFechadas = 1; atrasoWorkerMs = 900; ordemWorker = "\"l1\",\"l0\"";
  sondaPendente = 0;
  { int f0 = frameAtual;
    quadros(1, 150);
    assert(!legAuto && frameDaDecisao == f0 + 1);
    assert(strstr(carregadaUrl, "leg0-") != NULL); }   // ordem original da lista
  printf("PASS: veredito atrasado nao segura o play — decisao local imediata\n");
  ialegenda_desempate_cancelar();

  // == 3. lista muda no meio da busca: impressao nao bate, veredito velho fora
  reiniciarReproducao();
  ad(0, "por", "Filme.2024.1080p.srt");
  ad(1, "por", "Filme.2024.1080p.srt");
  nAds = 2; adsFechadas = 0; atrasoWorkerMs = 40; ordemWorker = "\"l1\",\"l0\"";
  quadros(4, 150);
  assert(chamadasWorker == 1);
  ad(2, "por", "Filme.2024.1080p.srt");   // terceira entra no fim da busca
  nAds = 3;
  adsFechadas = 1; sondaPendente = 0;
  quadros(2, 150);
  assert(strstr(carregadaUrl, "leg0-") != NULL);       // ordem local, nao a do worker
  printf("PASS: lista alterada invalida o veredito — indice velho nunca se aplica\n");

  // == 4. ordem do worker nao vence pontuacao: ele pos eng primeiro, mas a ==
  // == escolhida e a por, porque a pontuacao das regras manda.             ==
  reiniciarReproducao();
  ad(0, "por", "Filme.2024.1080p.srt");
  ad(1, "eng", "Filme.2024.1080p.eng.srt");
  nAds = 2; adsFechadas = 0; atrasoWorkerMs = 40; ordemWorker = "\"l1\",\"l0\"";
  quadros(4, 150);
  adsFechadas = 1; sondaPendente = 0;
  quadros(1, 150);
  assert(!legAuto);
  assert(strstr(carregadaUrl, "leg0-") != NULL);       // a por vence pelo score
  printf("PASS: ordem do worker so desempata — pontuacao das regras continua mandando\n");

  // == 5. sem consentimento de IA do perfil: NADA sai — nem pedido se monta =
  reiniciarReproducao();
  consentPerfil = 0;
  ad(0, "por", "Filme.2024.1080p.srt");
  ad(1, "por", "Filme.2024.1080p.srt");
  nAds = 2; adsFechadas = 0; atrasoWorkerMs = 40; ordemWorker = "\"l1\",\"l0\"";
  quadros(4, 150);
  assert(chamadasWorker == 0 && !legIaPedido);
  adsFechadas = 1; sondaPendente = 0;
  quadros(1, 150);
  assert(!legAuto && strstr(carregadaUrl, "leg0-") != NULL);
  printf("PASS: sem consentimento do perfil nenhum byte sai e a decisao e local\n");

  // == 6. revogou no meio da busca: veredito pronto NUNCA se aplica ==========
  reiniciarReproducao();
  ad(0, "por", "Filme.2024.1080p.srt");
  ad(1, "por", "Filme.2024.1080p.srt");
  nAds = 2; adsFechadas = 0; atrasoWorkerMs = 40; ordemWorker = "\"l1\",\"l0\"";
  quadros(4, 150);
  assert(chamadasWorker == 1);            // pedido saiu com consentimento
  consentPerfil = 0;                      // REVOGOU antes da decisao
  adsFechadas = 1; sondaPendente = 0;
  quadros(1, 150);
  assert(!legAuto && strstr(carregadaUrl, "leg0-") != NULL);   // ordem local
  printf("PASS: consentimento revogado no meio aposenta o veredito pendente\n");

  // Episodio conhecido, 30 opcoes: so as 24 primeiras participam do pedido.
  reiniciarReproducao();
  snprintf(titulo.tipo, sizeof titulo.tipo, "series");
  temporadaAtual = 3; episodioAtual = 8;
  for (int i = 0; i < 30; i++) ad(i, "por", "Teste.S03E08.srt");
  nAds = 30; adsFechadas = 0; atrasoWorkerMs = 5; ordemWorker = "\"l23\",\"l0\"";
  quadros(4, 150);
  assert(chamadasWorker == 1 && legIaPedido);
  assert(strstr(enviado, "\"tipo\":\"episodio\"") && strstr(enviado, "\"temporada\":3,\"episodio\":8"));
  assert(strstr(enviado, "\"id\":\"l23\"") && !strstr(enviado, "\"id\":\"l24\""));
  adsFechadas = 1; sondaPendente = 0; quadros(1, 150);
  assert(!legAuto && strstr(carregadaUrl, "leg23-") != NULL);
  printf("PASS: episodio correto e no maximo 24 candidatas, mesmo com 30 na lista\n");

  // Serie sem episodio confirmado nao vira um filme nem um pedido generico.
  reiniciarReproducao();
  temporadaAtual = episodioAtual = 0;
  ad(0, "por", "Teste.srt"); ad(1, "por", "Teste.srt");
  nAds = 2; adsFechadas = 1; sondaPendente = 0; quadros(2, 150);
  assert(!legAuto && chamadasWorker == 0 && !legIaPedido && strstr(carregadaUrl, "leg0-"));
  printf("PASS: contexto de episodio ausente mantem a decisao local\n");
  printf("PASS: legia_faixas\n");
  return 0;
}
