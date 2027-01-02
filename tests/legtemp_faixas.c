// Legenda temporaria, a cola de faixas.c: liga a legenda completa do idioma
// quando nao ha nenhuma, nao grava na memoria de escolhas, e so desliga a que
// ela mesma ligou (uma escolha a mao no meio toma a posse).
#define NV_VIDEO_AUDIO_ATRASO_STUB_EXTERN
#include "../src/faixas.c"
#include <assert.h>

static VideoFaixa emb[4];
static int nEmb, ativa = -1, canal, trocas, semVideo, evitaSdh, sondaPendente;
static int permiteSalvarMem, salvouMem, memTituloNone;
int ajustes_legenda_evitar_sdh(void) { return evitaSdh; }
static const char *ultima = "";
static CatItem titulo;
static VideoFaixa audioEng = { .idioma = "eng" };
static int audioLembrado, fonteAtual;
int stream_atual(void) { return fonteAtual; }
const AudioLembrada *audioesc_lembrada(void) {
  static const AudioLembrada lembrada = { .idioma = "eng" };
  return &lembrada;
}
void stream_continuidade_audio(const char *idioma, int escolhidaAgora) {
  assert(!escolhidaAgora && !strcmp(idioma, "eng"));
  audioLembrado++;
}

Uint32 SDL_GetTicks(void) { return 1000; }
const char *i18n(const char *s) { return s; }
int addons_n_legendas(void) { return 0; }
void addons_legendas_manual(const Legenda *l) { (void)l; }
const Legenda *addons_legenda(int i) { (void)i; return NULL; }
int addons_legendas_copiar(Legenda *v, int max, unsigned *geracao, int *prontas) {
  (void)v; (void)max; (void)geracao; (void)prontas; return 0;
}
const CatItem *cat_item(int i) { (void)i; return &titulo; }
int faixasmkv_overlay(const char *c, int t) { (void)c; (void)t; return 0; }
unsigned legenda_carregar_idioma(const char *u, const char *i, LegendaBaixada p, void *ctx) {
  (void)u; (void)i; (void)p; (void)ctx; return 1;
}
void legenda_desligar(void) {}
void legenda_pre_reiniciar(void) {}
const char *legenda_idioma(const char *i, const char *a) { (void)a; return i; }
void legendasui_id_addon(const Legenda *l, char out[24]) { (void)l; out[0] = 0; }
void legendasui_reiniciar(void) {}
const LegMem *legmem_do_titulo(const char *t) { (void)t; return NULL; }
void legmem_guardar(const LegMem *e) {
  (void)e;
  if (!permiteSalvarMem) assert(0 && "subtitle preference changed");
  salvouMem++;
}
void legmem_id_titulo(const char *id, char *dst, unsigned tam) { snprintf(dst, tam, "%s", id); }
const char *legmem_ultima(void) { return ultima; }
const char *legmem_preferencia(const char *aj, const LegMem *m, const char *ult, int *origem) {
  (void)m; if (origem) *origem = 0;
  if (memTituloNone) return "none";
  return aj && aj[0] ? aj : ult;
}
uint64_t legsync_hash_url(const char *u) { (void)u; return 0; }
void legsync_definir_trocador(LegSyncTrocador t) { (void)t; }
void legsync_definir_trocador_url(LegSyncTrocadorUrl t) { (void)t; }
void legsync_primaria_externa(const char *u, const char *i, const char *o) { (void)u; (void)i; (void)o; }
void legsync_primaria_outra(int e) { (void)e; }
void mkvass_iniciar_ordinal(const char *u, int o) { (void)u; (void)o; }
void mkvass_parar(void) {}
int player_aberto(void) { return 1; }
int player_com_video(void) { return !semVideo; }
const char *player_id_canal(void) { return canal ? "canal" : ""; }
int player_indice(void) { return 0; }
// Android antes da primeira saida confirmada: "suportado" ainda e 0.
static int atrasoAudio;
int video_audio_atraso_suportado(void) { return 0; }
int video_audio_atraso_obter(void) { return atrasoAudio; }
void video_audio_atraso_definir(int ms) { atrasoAudio = ms; }
const VideoFaixa *video_audio(int i) { (void)i; return &audioEng; }
int video_audio_atual(void) { return 0; }
void video_escolher_legenda(int i) { ativa = i; trocas++; }
int video_n_legenda(void) { return nEmb; }
const VideoFaixa *video_legenda(int i) { return i >= 0 && i < nEmb ? &emb[i] : NULL; }
int video_legenda_atual(void) { return ativa; }
int video_legenda_ordinal_mkv(int i) { (void)i; return -1; }
int video_mkv_sondado(void) { return !sondaPendente; }
void video_sondar_mkv_agora(void) {}
const char *video_url_atual(void) { return sondaPendente ? "https://example.invalid/video.mkv" : ""; }
void video_velocidade(int centesimos) { (void)centesimos; }
int xtream_url_limitada(const char *u) { (void)u; return 0; }
// stubs do driver de traducao experimental: fora do escopo desta bancada
void ialegtrad_quadro(double posSeg) { (void)posSeg; }
void ialegtrad_encerrar(void) {}
void ialegtrad_invalidar(void) {}

static void faixa(int i, const char *idioma, int tipo) {
  memset(&emb[i], 0, sizeof emb[i]);
  snprintf(emb[i].idioma, sizeof emb[i].idioma, "%s", idioma);
  emb[i].tipoLeg = tipo;
}

int main(void) {
  snprintf(titulo.imdb, sizeof titulo.imdb, "tt0000001");
  faixa(0, "eng", LING_LEG_COMUM); faixa(1, "por", LING_LEG_FORCADA); faixa(2, "por", LING_LEG_COMUM);
  nEmb = 3;

  // A escolha automatica do comeco ainda roda: espera, sem mexer em nada.
  legAuto = 1;
  assert(faixas_legenda_temporaria(1, "pt") == 0 && ativa == -1);
  legAuto = 0;

  // Busca parcial so com SDH (Evitar SDH): a automatica nao tem nada utilizavel
  // e so espera reserva — a temporaria do replay nao pode ficar bloqueada.
  evitaSdh = 1;
  legAuto = 1; legAutoSemComum = 1;
  assert(faixas_legenda_temporaria(1, "pt") == 1 && ativa == 2);
  assert(faixas_legenda_temporaria(0, "") == 1 && ativa == -1);

  // Sem NADA utilizavel ainda e a busca de addons aberta: 0 (tenta de novo),
  // nunca -1 — senao o player aposenta o pedido e a faixa que chega no meio
  // do replay fica sem uso. Com a busca fechada, -1 final.
  { int embSalvo = nEmb; nEmb = 0;
    assert(faixas_legenda_temporaria(1, "pt") == 0 && ativa == -1);
    legAuto = 0; legAutoSemComum = 0;
    assert(faixas_legenda_temporaria(1, "pt") == -1 && ativa == -1);
    nEmb = embSalvo; }
  evitaSdh = 0;

  // Sem preferencia: o idioma do app. A FORCADA em portugues nao serve, a
  // completa sim. Desligar devolve ao que era (sem legenda).
  assert(faixas_legenda_temporaria(1, "pt") == 1 && ativa == 2);
  assert(faixas_legenda_temporaria(1, "pt") == -1 && ativa == 2);   // ja ligada: nada
  assert(faixas_legenda_temporaria(0, "") == 1 && ativa == -1);
  assert(faixas_legenda_temporaria(0, "") == -1);                   // nada dela para desligar

  // A pessoa desligou a mao por ultimo ("none"): a temporaria liga mesmo assim.
  ultima = "none";
  assert(faixas_legenda_temporaria(1, "pt") == 1 && ativa == 2);
  assert(faixas_legenda_temporaria(0, "") == 1 && ativa == -1);
  ultima = "";

  // Preferencia de Ajustes vence o idioma do app.
  ling_local_legenda("eng");
  assert(faixas_legenda_temporaria(1, "pt") == 1 && ativa == 0);
  // Escolha a mao no meio (outra faixa): a posse passa para a pessoa e o
  // "desligar" da temporaria nao apaga a legenda dela.
  escolherLegenda(2);
  assert(ativa == 2);
  assert(faixas_legenda_temporaria(0, "") == -1 && ativa == 2);
  escolherLegenda(-1);
  ling_local_legenda("");

  // Ja havia legenda ligada (quem assiste com legenda): nada muda, nem ao desligar.
  escolherLegenda(0);
  trocas = 0;
  assert(faixas_legenda_temporaria(1, "pt") == -1);
  assert(faixas_legenda_temporaria(0, "") == -1 && ativa == 0 && trocas == 0);
  escolherLegenda(-1);

  sondaPendente = 1;
  escolherLegenda(2);
  assert(legOverlayEsperando == 2 && ativa == -1);
  trocas = 0;
  assert(faixas_legenda_temporaria(1, "en") == -1);
  assert(legOverlayEsperando == 2 && ativa == -1 && trocas == 0 && !legTempDona);
  sondaPendente = 0;
  escolherLegenda(-1);

  // Nenhum idioma serve (app em japones, audio em ingles so com forcada): cai
  // no idioma do audio; sem faixa completa nele, nada.
  assert(faixas_legenda_temporaria(1, "ja") == 1 && ativa == 0);    // audio eng
  assert(faixas_legenda_temporaria(0, "") == 1);
  faixa(0, "eng", LING_LEG_FORCADA);
  assert(faixas_legenda_temporaria(1, "ja") == -1 && ativa == -1);

  // Canal ao vivo: fora.
  canal = 1;
  assert(faixas_legenda_temporaria(1, "pt") == -1 && ativa == -1);
  canal = 0;

  // Video ainda abrindo (comecou ja mudo): espera em vez de desistir.
  semVideo = 1;
  assert(faixas_legenda_temporaria(1, "pt") == 0 && ativa == -1);
  semVideo = 0;

  // "Evitar SDH" (#743) ligado: a SDH nao liga sozinha; desligado, liga.
  faixa(0, "eng", LING_LEG_SDH); faixa(1, "spa", LING_LEG_COMUM); nEmb = 2;
  evitaSdh = 1;
  assert(faixas_legenda_temporaria(1, "en") == -1 && ativa == -1);
  evitaSdh = 0;
  assert(faixas_legenda_temporaria(1, "en") == 1 && ativa == 0);
  assert(faixas_legenda_temporaria(0, "") == 1 && ativa == -1);

  // Titulo novo (faixas_reiniciar) esquece a posse.
  faixa(0, "eng", LING_LEG_COMUM);
  legAuto = 0;
  assert(faixas_legenda_temporaria(1, "en") == 1 && legTempDona && faixas_legenda_temporaria_ativa());
  faixas_reiniciar();
  legAuto = 0;
  assert(!legTempDona && !faixas_legenda_temporaria_ativa());
  assert(faixas_legenda_temporaria(0, "") == -1);

  // O atraso do audio e do titulo: reabrir o mesmo (ou trocar de parte) mantem
  // a escolha; titulo novo e canal a zeram, mesmo sem saida confirmada.
  snprintf(titulo.imdb, sizeof titulo.imdb, "tt1");
  atrasoAudio = 999;
  audioLembrado = 0;
  fonteAtual = -1;
  faixas_reiniciar();
  protegerIdiomaDoTitulo();
  assert(!audioLembrado);
  fonteAtual = 0;
  protegerIdiomaDoTitulo();
  protegerIdiomaDoTitulo();
  assert(atrasoAudio == 0 && audioLembrado == 1);
  atrasoAudio = 200;
  faixas_reiniciar();
  assert(atrasoAudio == 200);
  snprintf(titulo.imdb, sizeof titulo.imdb, "tt2");
  faixas_reiniciar();
  assert(atrasoAudio == 0);
  atrasoAudio = -150; canal = 1;
  faixas_reiniciar();
  assert(atrasoAudio == 0 && audioLembrado == 3);
  canal = 0; titulo.imdb[0] = 0; legAuto = 0;

  // Per-title "none" must still fall back to Settings language before app language.
  ativa = -1;
  faixa(0, "eng", LING_LEG_COMUM); faixa(1, "por", LING_LEG_COMUM); nEmb = 2;
  ling_local_legenda("eng"); memTituloNone = 1;
  assert(faixas_legenda_temporaria(1, "pt") == 1 && ativa == 0);
  memTituloNone = 0; ling_local_legenda("");
  assert(faixas_legenda_temporaria(0, "") == 1 && ativa == -1);

  // Image subtitle (PGS) is skipped when picking a temporary subtitle.
  faixa(0, "eng", LING_LEG_COMUM); snprintf(emb[0].codec, sizeof emb[0].codec, "S_HDMV/PGS");
  faixa(1, "eng", LING_LEG_COMUM); nEmb = 2;
  assert(faixas_legenda_temporaria(1, "en") == 1 && ativa == 1);
  assert(faixas_legenda_temporaria(0, "") == 1 && ativa == -1);
  nEmb = 1;
  assert(faixas_legenda_temporaria(1, "en") == -1 && ativa == -1);

  // "Manter ligada" promotes the temporary subtitle to a permanent user choice.
  faixa(0, "eng", LING_LEG_COMUM); nEmb = 1;
  assert(faixas_legenda_temporaria(1, "en") == 1 && faixas_legenda_temporaria_ativa());
  permiteSalvarMem = 1; salvouMem = 0;
  faixas_legenda_temporaria_manter();
  assert(!faixas_legenda_temporaria_ativa() && salvouMem == 1);
  assert(faixas_legenda_temporaria(0, "") == -1 && ativa == 0);
  permiteSalvarMem = 0;

  puts("legtemp_faixas: ok");
  return 0;
}
