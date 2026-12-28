// #777 — bancada pelo CHAMADOR REAL: legendaAutomatica de faixas.c, o caminho
// que liga a legenda ao iniciar a reproducao. Duas embutidas "spa" genericas,
// a regiao so no nome da faixa do MKV; a preferencia regional tem de escolher
// a certa qualquer que seja a ordem. Compilado contra a base, reproduz a
// lacuna (sempre a primeira); contra o patch, prova a correcao.
#include "../src/faixas.c"
#include <assert.h>

static VideoFaixa emb[4];
static int nEmb, ativa = -1, canal;
static CatItem titulo;
static VideoFaixa audioJa = { .idioma = "jap" };
static const char *prefAtual = "es-419";
static Legenda adds[4];
static int nAdds;
static char urlExterna[1200];
static const char *urlVideo = "";

Uint32 SDL_GetTicks(void) { return 1000; }
const char *i18n(const char *s) { return s; }
int addons_n_legendas(void) { return nAdds; }
int addons_legendas_para_auto(int fechada, int *fechou) { (void)fechada; if (fechou) *fechou = 1; return nAdds; }
void addons_legendas_manual(const Legenda *l) { (void)l; }
const Legenda *addons_legenda(int i) { return i >= 0 && i < nAdds ? &adds[i] : NULL; }
int addons_legendas_copiar(Legenda *v, int max, unsigned *geracao, int *prontas) {
  int n = nAdds < max ? nAdds : max, i;
  (void)geracao; (void)prontas;
  for (i = 0; i < n; i++) v[i] = adds[i];
  return n;
}
int ajustes_legenda_evitar_sdh(void) { return 0; }
int ajustes_legenda_forcada_auto(void) { return 0; }
const CatItem *cat_item(int i) { (void)i; return &titulo; }
int faixasmkv_overlay(const char *c, int t) { (void)c; (void)t; return 0; }
unsigned legenda_carregar_idioma(const char *u, const char *i, LegendaBaixada p, void *ctx) {
  (void)i; (void)p; (void)ctx;
  snprintf(urlExterna, sizeof urlExterna, "%s", u ? u : "");
  return 1;
}
void legenda_desligar(void) {}
void legenda_pre_reiniciar(void) {}
const char *legenda_idioma(const char *i, const char *a) { (void)a; return i; }
void legendasui_id_addon(const Legenda *l, char out[24]) { (void)l; out[0] = 0; }
void legendasui_reiniciar(void) {}
const LegMem *legmem_do_titulo(const char *t) { (void)t; return NULL; }
void legmem_guardar(const LegMem *e) { (void)e; }
void legmem_id_titulo(const char *id, char *dst, unsigned tam) { snprintf(dst, tam, "%s", id); }
const char *legmem_ultima(void) { return ""; }
const char *legmem_preferencia(const char *aj, const LegMem *m, const char *ult, int *origem) {
  (void)m; (void)ult; if (origem) *origem = 0;
  return aj && aj[0] ? aj : prefAtual;
}
uint64_t legsync_hash_url(const char *u) { (void)u; return 0; }
void legsync_definir_trocador(LegSyncTrocador t) { (void)t; }
void legsync_definir_trocador_url(LegSyncTrocadorUrl t) { (void)t; }
void legsync_primaria_externa(const char *u, const char *i, const char *o) {
  (void)i; (void)o;
  snprintf(urlExterna, sizeof urlExterna, "%s", u ? u : "");
}
void legsync_primaria_outra(int e) { (void)e; }
void mkvass_iniciar_ordinal(const char *u, int o) { (void)u; (void)o; }
void mkvass_parar(void) {}
int player_aberto(void) { return 1; }
int player_com_video(void) { return 1; }
const char *player_id_canal(void) { return canal ? "canal" : ""; }
int player_indice(void) { return 0; }
const VideoFaixa *video_audio(int i) { (void)i; return &audioJa; }
int video_audio_atual(void) { return 0; }
void video_escolher_legenda(int i) { ativa = i; }
int video_n_legenda(void) { return nEmb; }
const VideoFaixa *video_legenda(int i) { return i >= 0 && i < nEmb ? &emb[i] : NULL; }
int video_legenda_atual(void) { return ativa; }
int video_legenda_ordinal_mkv(int i) { (void)i; return -1; }
static int sondado = 1;
int video_mkv_sondado(void) { return sondado; }
void video_sondar_mkv_agora(void) {}
const char *video_url_atual(void) { return urlVideo; }
void video_velocidade(int centesimos) { (void)centesimos; }
int xtream_url_limitada(const char *u) { (void)u; return 0; }
void ialegtrad_quadro(double posSeg) { (void)posSeg; }
void ialegtrad_encerrar(void) {}
void ialegtrad_invalidar(void) {}
int farolconsent_llm_ativo(void) { return 0; }
int ialegenda_ativo(void) { return 0; }
int legmem_exata(const LegMem *m, const int *nums, const char *const *embI, const char *const *nomes, int nE, const char *const *ids, int nA) {
  (void)m; (void)nums; (void)embI; (void)nomes; (void)nE; (void)ids; (void)nA; return -1; }
int video_n_audio(void) { return 1; }
int ialegenda_desempate_pedir_midia(const char *c, const char *p, const IaLegCandidata *cd, int n, int t, int e) {
  (void)c; (void)p; (void)cd; (void)n; (void)t; (void)e; return 0;
}
void player_episodio_atual(int *t, int *e) { *t = *e = 0; }
int ialegenda_desempate_estado(unsigned *g) { (void)g; return 0; }
int ialegenda_desempate_resultado(unsigned g, char ids[][24], int max) { (void)g; (void)ids; (void)max; return 0; }
int ajustes_modo_noite(void) { return 0; }
void ajustes_modo_noite_definir(int n) { (void)n; }

static void faixa(int i, const char *idioma, const char *rotulo) {
  memset(&emb[i], 0, sizeof emb[i]);
  snprintf(emb[i].idioma, sizeof emb[i].idioma, "%s", idioma);
  snprintf(emb[i].rotulo, sizeof emb[i].rotulo, "%s", rotulo);
  emb[i].tipoLeg = LING_LEG_COMUM;
}

// webOS: a TV monta o rotulo so do idioma; o nome original do MKV vai em nome.
static void faixaNome(int i, const char *idioma, const char *rotulo, const char *nome) {
  faixa(i, idioma, rotulo);
  snprintf(emb[i].nome, sizeof emb[i].nome, "%s", nome);
}

static void addLeg(int i, const char *idioma, const char *rotulo, const char *arq, const char *url, int extras) {
  memset(&adds[i], 0, sizeof adds[i]);
  snprintf(adds[i].idioma, sizeof adds[i].idioma, "%s", idioma);
  snprintf(adds[i].rotulo, sizeof adds[i].rotulo, "%s", rotulo);
  snprintf(adds[i].arquivo, sizeof adds[i].arquivo, "%s", arq);
  snprintf(adds[i].url, sizeof adds[i].url, "%s", url);
  snprintf(adds[i].provedor, sizeof adds[i].provedor, "%s", "opensubtitles");
  adds[i].comExtras = extras;
}

static int falhas;
static void cenario(const char *nome, const char *pref, int quer) {
  ativa = -1; urlExterna[0] = 0;
  legAuto = 1; legAutoDesde = 0; legAutoSemComum = 0;
  prefAtual = pref;
  legendaAutomatica(5000);
  if (ativa != quer) {
    fprintf(stderr, "FALHA %s: preferia %d, ligou %d\n", nome, quer, ativa);
    falhas++;
  } else {
    printf("ok    %s -> %d\n", nome, ativa);
  }
}

static void cenarioAddon(const char *nome, const char *pref, const char *querUrl) {
  ativa = -1; urlExterna[0] = 0;
  legAuto = 1; legAutoDesde = 0; legAutoSemComum = 0;
  prefAtual = pref;
  legendaAutomatica(5000);
  if (strcmp(urlExterna, querUrl)) {
    fprintf(stderr, "FALHA %s: preferia %s, carregou '%s'\n", nome, querUrl, urlExterna);
    falhas++;
  } else {
    printf("ok    %s -> %s\n", nome, urlExterna);
  }
}

static void cenarioTemp(const char *nome, const char *pref, int querEmb, const char *querUrl) {
  ativa = -1; urlExterna[0] = 0;
  legAuto = 1; legAutoSemComum = 1;   // automatica fechou sem nada utilizavel: replay livre
  legTempDona = 0; legTempDesde = 0;
  prefAtual = pref;
  int r = faixas_legenda_temporaria(1, "en");
  legAutoSemComum = 0; legAuto = 0;
  if (querUrl) {
    if (!r || strcmp(urlExterna, querUrl)) {
      fprintf(stderr, "FALHA %s: preferia addon %s, veio r=%d url='%s'\n", nome, querUrl, r, urlExterna);
      falhas++;
    } else printf("ok    %s -> %s\n", nome, urlExterna);
  } else {
    if (!r || ativa != querEmb) {
      fprintf(stderr, "FALHA %s: preferia embutida %d, veio r=%d ativa=%d\n", nome, querEmb, r, ativa);
      falhas++;
    } else printf("ok    %s -> embutida %d\n", nome, ativa);
  }
  faixas_legenda_temporaria(0, "");
}

int main(void) {
  // Sem addons no comeco: so as embutidas contam.
  titulo.imdb[0] = 0;
  nAdds = 0;
  faixa(0, "spa", "Espanhol [Castellano]");
  faixa(1, "spa", "Espanhol [Latinoamerica]");
  nEmb = 2;

  cenario("chamador real es-419 [Castellano,Latino]", "es-419", 1);
  cenario("chamador real es-es [Castellano,Latino]", "es-es", 0);

  faixa(0, "spa", "Espanhol [Latinoamerica]");
  faixa(1, "spa", "Espanhol [Castellano]");
  cenario("chamador real es-419 invertido", "es-419", 0);
  cenario("chamador real es-es invertido", "es-es", 1);

  faixa(0, "por", "Portugues de Portugal");
  faixa(1, "por", "Legenda Brasil");
  cenario("chamador real pt-BR [Portugal,Brasil]", "pt-BR", 1);
  cenario("chamador real pt-PT [Portugal,Brasil]", "pt-PT", 0);

  // Preferencia generica: a ordem do arquivo manda, como sempre.
  cenario("chamador real pt generico mantem a primeira", "pt", 0);

  /* ---- ADDONS pelo chamador real: a decisao final e aplicada pela
   * automatica com legauto_escolher — prova o caminho completo, nao a
   * funcao isolada. Sem embutidas no idioma, so addons. ---- */
  nEmb = 0;
  snprintf(titulo.imdb, sizeof titulo.imdb, "tt0000001");
  { int salvaN = nAdds;
    nAdds = 2;
    addLeg(0, "spa", "Espanhol  \xc2\xb7  Movie.2020.1080p.WEB", "Movie.2020.1080p.WEB", "http://x/neutra.srt", 1);
    addLeg(1, "spa", "Espanhol [Latinoamerica]", "Movie.2020.1080p.WEB", "http://x/latina.srt", 1);
    cenarioAddon("chamador real addon es-419 [neutra,latino]", "es-419", "http://x/latina.srt");
    cenarioAddon("chamador real addon es-es [neutra,latino]", "es-es", "http://x/neutra.srt");
    addLeg(0, "spa", "Espanhol [Latinoamerica]", "Movie.2020.1080p.WEB", "http://x/latina.srt", 1);
    addLeg(1, "spa", "Espanhol  \xc2\xb7  Movie.2020.1080p.WEB", "Movie.2020.1080p.WEB", "http://x/neutra.srt", 1);
    cenarioAddon("chamador real addon es-419 [latino,neutra]", "es-419", "http://x/latina.srt");
    cenarioAddon("chamador real addon es-es [latino,neutra]", "es-es", "http://x/neutra.srt");

    /* Desconto do nome do video no chamador real: o filme "Brazil" nao faz a
     * neutra parecer brasileira; a de Portugal vence para pt-PT. */
    urlVideo = "Brazil.1985.1080p.WEB.x265-GRP.mkv";
    addLeg(0, "por", "Portugues  \xc2\xb7  Brazil.1985.1080p.WEB", "Brazil.1985.1080p.WEB", "http://x/brazil.srt", 1);
    addLeg(1, "por", "Portugues de Portugal", "Brazil.1985.1080p.WEB", "http://x/portugal.srt", 1);
    cenarioAddon("chamador real addon pt-PT filme Brazil", "pt-PT", "http://x/portugal.srt");
    urlVideo = "";

    /* #1096 pelo caminho inteiro: a reserva latina SEM extras nao vence a
     * especifica do video. */
    addLeg(0, "spa", "Espanhol [Latinoamerica]", "Espanhol Latino generico", "http://x/reserva.srt", 0);
    addLeg(1, "spa", "Espanhol  \xc2\xb7  Movie.2020.1080p.WEB", "Movie.2020.1080p.WEB", "http://x/especifica.srt", 1);
    urlVideo = "Movie.2020.1080p.WEB-GRP.mkv";
    cenarioAddon("chamador real addon #1096 reserva latina", "es-419", "http://x/especifica.srt");
    urlVideo = "";
    nAdds = salvaN; }

  /* ---- TEMPORARIA (mudo/replay): aplica o fmt3 DIRETO, sem o re-desempate
   * do legauto — o desconto do nome do video tem de valer aqui tambem. ---- */
  { int salvoN = nAdds, salvoEmb = nEmb;
    /* embutidas: latino x castellano pelo caminho da temporaria */
    nAdds = 0; titulo.imdb[0] = 0; nEmb = 2;
    faixa(0, "spa", "Espanhol [Castellano]");
    faixa(1, "spa", "Espanhol [Latinoamerica]");
    cenarioTemp("temporaria es-419 [Castellano,Latino]", "es-419", 1, NULL);
    cenarioTemp("temporaria es-es [Castellano,Latino]", "es-es", 0, NULL);
    /* addons: o filme "Brazil" nao infla a neutra; Portugal vence pt-PT */
    nEmb = 0; nAdds = 2;
    snprintf(titulo.imdb, sizeof titulo.imdb, "tt0000001");
    urlVideo = "Brazil.1985.1080p.WEB.x265-GRP.mkv";
    addLeg(0, "por", "Portugues  \xc2\xb7  Brazil.1985.1080p.WEB", "Brazil.1985.1080p.WEB", "http://x/brazil.srt", 1);
    addLeg(1, "por", "Portugues de Portugal", "Brazil.1985.1080p.WEB", "http://x/portugal.srt", 1);
    cenarioTemp("temporaria pt-PT filme Brazil", "pt-PT", -1, "http://x/portugal.srt");
    urlVideo = "";
    /* reserva #1096 na temporaria: a especifica vence mesmo sem o nome */
    addLeg(0, "spa", "Espanhol [Latinoamerica]", "Espanhol Latino generico", "http://x/reserva.srt", 0);
    addLeg(1, "spa", "Espanhol  \xc2\xb7  Movie.2020.1080p.WEB", "Movie.2020.1080p.WEB", "http://x/especifica.srt", 1);
    urlVideo = "Movie.2020.1080p.WEB-GRP.mkv";
    cenarioTemp("temporaria #1096 reserva latina", "es-419", -1, "http://x/especifica.srt");
    urlVideo = "";
    nAdds = salvoN; nEmb = salvoEmb; }

  /* ---- webOS: regiao so no NOME da sonda, rotulo da TV generico ---- */
  { int salvoN = nAdds, salvoEmb = nEmb;
    nAdds = 0; titulo.imdb[0] = 0; nEmb = 2;
    faixaNome(0, "spa", "Espanhol", "Espanhol [Castellano]");
    faixaNome(1, "spa", "Espanhol", "Espanhol [Latinoamerica]");
    cenario("webOS nome es-419 [Castellano,Latino]", "es-419", 1);
    cenario("webOS nome es-es [Castellano,Latino]", "es-es", 0);
    cenarioTemp("webOS nome temporaria es-419", "es-419", 1, NULL);
    faixaNome(0, "spa", "Espanhol", "Espanhol [Latinoamerica]");
    faixaNome(1, "spa", "Espanhol", "Espanhol [Castellano]");
    cenario("webOS nome es-419 invertido", "es-419", 0);
    nAdds = salvoN; nEmb = salvoEmb; }

  /* ---- sonda pendente: empate neutro de generica ESPERA os nomes ---- */
  { int salvoN = nAdds, salvoEmb = nEmb;
    nAdds = 0; titulo.imdb[0] = 0; nEmb = 2;
    faixaNome(0, "spa", "Espanhol", "Espanhol [Castellano]");
    faixaNome(1, "spa", "Espanhol", "Espanhol [Latinoamerica]");
    // Na webOS antes da sonda o nome ainda nao chegou: simular rotulo generico
    // sem nome nenhum — o empate e cego e a decisao tem de esperar.
    emb[0].nome[0] = 0; emb[1].nome[0] = 0;
    sondado = 0;
    ativa = -1; urlExterna[0] = 0;
    legAuto = 1; legAutoDesde = 0; legAutoSemComum = 0;
    prefAtual = "es-419";
    legendaAutomatica(5000);
    if (ativa != -1) {
      fprintf(stderr, "FALHA sonda pendente: decidiu %d antes dos nomes\n", ativa);
      falhas++;
    } else printf("ok    sonda pendente espera os nomes -> indecisa\n");
    // A sonda volta com os nomes: a latino vence na segunda chamada.
    emb[0].nome[0] = 0; emb[1].nome[0] = 0;
    snprintf(emb[0].nome, sizeof emb[0].nome, "Espanhol [Castellano]");
    snprintf(emb[1].nome, sizeof emb[1].nome, "Espanhol [Latinoamerica]");
    sondado = 1;
    legendaAutomatica(5000);
    if (ativa != 1) {
      fprintf(stderr, "FALHA sonda voltada es-419: preferia 1, ligou %d\n", ativa);
      falhas++;
    } else printf("ok    sonda voltada es-419 -> 1\n");
    sondado = 1;
    nAdds = salvoN; nEmb = salvoEmb; }

  /* ---- independencia dos rotulos de addon: rotulo "Synced" sem pista,
   * a regiao mora no NOME DO ARQUIVO da legenda ---- */
  { int salvoN = nAdds, salvoEmb = nEmb;
    nEmb = 0; nAdds = 2;
    snprintf(titulo.imdb, sizeof titulo.imdb, "tt0000001");
    addLeg(0, "spa", "Synced", "Show.S01.1080p.WEB", "http://x/neutra2.srt", 1);
    addLeg(1, "spa", "Synced", "Show.S01.Latino.1080p.WEB", "http://x/latina2.srt", 1);
    cenarioAddon("addon rotulo sync es-419", "es-419", "http://x/latina2.srt");
    cenarioAddon("addon rotulo sync es-es", "es-es", "http://x/neutra2.srt");
    nAdds = salvoN; nEmb = salvoEmb; }

  /* ---- fallback nao regional NAO reordena: eng primeiro, en depois ---- */
  { int salvoN = nAdds, salvoEmb = nEmb;
    nEmb = 0; nAdds = 2;
    snprintf(titulo.imdb, sizeof titulo.imdb, "tt0000001");
    addLeg(0, "eng", "English", "Show.S01.1080p.WEB", "http://x/eng.srt", 1);
    addLeg(1, "en", "English", "Show.S01.1080p.WEB", "http://x/en.srt", 1);
    cenarioTemp("temporaria fallback ingles mantem a primeira", "es-419", -1, "http://x/eng.srt");
    nAdds = salvoN; nEmb = salvoEmb; }

  if (falhas) { fprintf(stderr, "legenda_auto_regional: %d falha(s)\n", falhas); return 1; }
  puts("legenda_auto_regional: ok");
  return 0;
}
