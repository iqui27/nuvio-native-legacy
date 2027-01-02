/* "Audio from another source" in the audio sheet's island, end to end over the
 * REAL src/faixas.c + src/faixas_fonte.inc + src/audioext.c + src/audioextlista.c.
 * Built twice by tests/faixas_audioext_tv.sh:
 *   -DNV_WEBOS / -DNV_TPK : the TV sheet (LG/Samsung): a language row opens its page.
 *   (generic)  : the desktop sheet: the "From another source" row.
 * The S3 port (#871) left the island without the page: faixas_evento never
 * gave it the keys (exEvento) and the island never drew it (corpoExt) nor the
 * sync editor (corpoSinc), nor sized itself for them (alturaExt/alturaSinc).
 * OK on the row only reopened the page, forever. Checked here, through the
 * public entry points (faixas_evento, faixas_desenhar's island request):
 *   1. OK opens the page and the island draws it (no reopen loop);
 *   2. UP/DOWN walk its rows, OK picks a version (audioext gets that URL);
 *   3. the sync editor: drawn, LEFT/RIGHT move the offset, Back cancels, OK keeps;
 *   4. back to the file's own audio;
 *   5. Back on the page returns to the audio rows; Back again closes the sheet;
 *   6. holding OK on a version opens its tracks (EXP_FAIXAS); with the tracks
 *      read before OK goes up, OK's KEYDOWN repeats pick nothing; after the
 *      KEYUP a fresh OK picks the focused track; Back and closing/reopening
 *      the sheet with OK still held never leave the hold latched.
 *   7. the opening OK can repeat until release without choosing a version;
 *   8. pointer hits on versions and tracks, including a hold and empty space.
 * No rendering claim: text/rect calls are recorded, no GL. */
#define NV_GL_COMPAT_H
typedef unsigned int GLuint;
#include <SDL2/SDL.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "audioext.h"
#include "audioextlista.h"
#include "streams.h"
#undef __APPLE__
#define NV_VIDEO_AUDIO_ATRASO_STUB_EXTERN
void ajustes_modo_noite_definir(int nivel);
#include "../src/faixas.c"
#include "faixas_tv_stubs.h"

#if defined(NV_WEBOS) || defined(NV_TPK)
#define TV_AUDIO 1
#else
#define TV_AUDIO 0
#endif

#ifdef NV_TPK
#define VARIANTE "tv-tpk"
int mkvfix_conteiner(void) { return MKVFIX_CONT_MKV; }
int ajustes_dts_tpk_modo(void) { return 0; }
int ass_novo_ligado(void) { return 0; }
int legenda_ass_ativa(void) { return 0; }
int assperf_get(int id) { (void)id; return 0; }
void assperf_definir(int id, int v) { (void)id; (void)v; }
void assperf_restaurar(void) {}
void legimagem_ajustar(int ms, int pesada) { (void)ms; (void)pesada; }
void legimagem_restaurar(void) {}
void legimagem_valores(int *l, int *p, int *a) {
  if (l) *l = 0;
  if (p) *p = 0;
  if (a) *a = 0;
}
#elif defined(NV_WEBOS)
#define VARIANTE "tv-webos"
#elif defined(NV_TOUCH_UI)
#define VARIANTE "touch"
#elif defined(NV_ANDROID)
#define VARIANTE "android"
#else
#define VARIANTE "desktop"
#endif

/* FAIXAS_AUDIOEXT_SEGUIR=1: report every failing check instead of stopping at
 * the first (the evidence run on a build without the fix). */
static int falhas, seguir;
#define CHECA(cond, ...) do { \
    if (cond) break; \
    printf("FAIL  [" VARIANTE "] "); printf(__VA_ARGS__); printf("  (%s:%d: %s)\n", __FILE__, __LINE__, #cond); \
    falhas++; if (!seguir) exit(1); } while (0)
#define OK(...) do { printf(falhas ? "NOT OK [" VARIANTE "] %d failure(s) so far, step: " : "ok    [" VARIANTE "] %.0d", falhas); printf(__VA_ARGS__); putchar('\n'); } while (0)

/* --- The player boundary ------------------------------------------------- */
static Stream sources[4];
static int totalSources = 3, curSource = 0;
static const char *curVideoUrl = "https://m/picture.mkv";
static Uint32 fakeTicks = 1000;
static char lastToast[256];
static VideoFaixa arqF_[8];
static int arqN_ = 2, arqAtual_ = 0, escolhidoAudio = -1;
static int trocasAudio, lembrancasAudio, canalTv;
static unsigned fonteTeste = 1;
unsigned player_fonte_geracao(void) { return fonteTeste; }
static int mockAtrasoSup = 0, mockAtrasoMs = 0;
static int mockVolumeSup, mockNoiteSup, mockVolume = 100;
static int viuIconeVolOk = 0, viuIconeVolRuim = 0;
#ifdef NV_TOUCH_UI
float nv_layout_w = 1920.0f, nv_layout_h = 1080.0f;
static int mockMobile = 0;
int layout_modo_mobile(void) { return mockMobile; }
static PonteiroRolagemFn rolagemReg = NULL;
static int faixaAlvoVisto[8];
void ponteiro_rolagem(PonteiroRolagemFn fn) { rolagemReg = fn; }
void ponteiro_alvo_faixa(float x, float y, float w, float h, float y0, float y1,
                         PonteiroFn focar, PonteiroFn ativar, int a, int b) {
  (void)y0; (void)y1;
  if (a >= 0 && a < 8) faixaAlvoVisto[a] = 1;
  ponteiro_alvo(x, y, w, h, focar, ativar, a, b);
}
void gfx_recorte(float x, float y, float w, float h) { (void)x; (void)y; (void)w; (void)h; }
int plrilha_rect(GfxRect *r) { (void)r; return 0; }
#endif
int  video_audio_atraso_suportado(void) { return mockAtrasoSup; }
int  video_audio_atraso_obter(void) { return mockAtrasoMs; }
void video_audio_atraso_definir(int ms) {
  if (ms < -VIDEO_AUDIO_ATRASO_MAX_MS) ms = -VIDEO_AUDIO_ATRASO_MAX_MS;
  if (ms > VIDEO_AUDIO_ATRASO_MAX_MS) ms = VIDEO_AUDIO_ATRASO_MAX_MS;
  mockAtrasoMs = ms;
}
#if TV_AUDIO
static int escolhidoArquivo = -1;
#endif

Uint32 SDL_GetTicks(void) { return fakeTicks; }
const char *i18n(const char *s) { return s; }
static int perfilTeste;
int perfis_ativo(void) { return perfilTeste; }
#ifdef NV_ATRASO_MEM
void legenda_pre_reiniciar(void) {}
void legendasui_reiniciar(void) {}
void legsync_definir_trocador(LegSyncTrocador t) { (void)t; }
void legsync_definir_trocador_url(LegSyncTrocadorUrl t) { (void)t; }
void ialegtrad_encerrar(void) {}
GLuint tex_obter_larg_qualquer(const char *url, float w) { (void)url; (void)w; return 0; }
static CatItem tituloTeste;
static uint64_t faixaTeste;
static char disco[ATRASOS_BYTES + 1];
static char discoSaida[256];   // atraso-saida.txt, separado do arquivo por título
uint64_t video_audio_atraso_faixa(void) { return faixaTeste; }
char *dados_ler_bytes_ate(const char *nome, size_t max, size_t *tam, DadosLerEstado *estado) {
  (void)max; (void)tam;
  *estado = DADOS_LER_OK;
  return strdup(strcmp(nome, "atraso-saida.txt") ? disco : discoSaida);
}
int dados_gravar(const char *nome, const char *buf) {
  if (!strcmp(nome, "atraso-saida.txt")) snprintf(discoSaida, sizeof discoSaida, "%s", buf);
  else snprintf(disco, sizeof disco, "%s", buf);
  return 1;
}
#endif
char *dados_ler(const char *nome) { (void)nome; return NULL; }
static int mockExt = 1;
int ajustes_audio_externo(void) { return mockExt; }
#ifdef NV_ANDROID
int ajustes_rapido_op(const char *chave) { return !strcmp(chave, "externalAudioLocal") ? 7001 : -1; }
#endif
int ajustes_audio_externo_avisar_grande(void) { return 0; }
int ajustes_audio_externo_ocultar_fora_cache(void) { return 0; }
int ajustes_audio_externo_ocultar_copias(void) { return 1; }
int ajustes_audio_externo_ordem_addon(void) { return 0; }
int ajustes_dts_desligado(void) { return 0; }
int ajustes_dts_ac3(void) { return 1; }
int ajustes_idioma(void) { return 0; }
void ajustes_acento(float *r, float *g, float *b) { *r = 0.2f; *g = 0.6f; *b = 1.0f; }
void ajustes_modo_noite_definir(int n) { (void)n; }
const char *ling_audio(void) { return "pl"; }
const char *ling_audio2(void) { return "en"; }
const char *ling_nome(const char *c) { return c && c[0] ? c : "Unknown"; }
const char *ling_selo(const char *c) { return c && c[0] ? c : ""; }
int ling_casa(const char *a, const char *b) { return a && b && !strcasecmp(a, b); }
const char *player_id_canal(void) { return canalTv ? "ao-vivo" : ""; }
void player_toast(const char *t, unsigned ms) { (void)ms; snprintf(lastToast, sizeof lastToast, "%s", t ? t : ""); }
void player_toast_ex(const char *t, unsigned ms, const char *ic, int am) { (void)ic; (void)am; player_toast(t, ms); }
const char *video_url_atual(void) { return curVideoUrl; }
int video_n_audio(void) { return arqN_; }
int video_audio_atual(void) { return arqAtual_; }
const VideoFaixa *video_audio(int i) { return i >= 0 && i < arqN_ ? &arqF_[i] : NULL; }
void video_escolher_audio(int i) { escolhidoAudio = i; trocasAudio++; }
int stream_n(void) { return totalSources; }
int stream_atual(void) { return curSource; }
int stream_lista_do_alvo_atual(void) { return 1; }
unsigned stream_lista_geracao(void) { return 1; }
unsigned stream_revisao(void) { return 1; }
const Stream *stream_item(int i) { return i >= 0 && i < totalSources ? &sources[i] : NULL; }
int stream_outro_corte(const Stream *a, const Stream *b) { (void)a; (void)b; return 0; }
int stream_audio_tem(const Stream *s, const char *l) { (void)s; (void)l; return 0; }
void stream_audioext_entrada(const Stream *s, AudioExtEntrada *e) {
  memset(e, 0, sizeof *e);
  if (!s) return;
  e->temUrl = !!s->url[0];
  e->codec = s->altura;
  e->canais = 6;
  e->cache = s->foraCache ? -1 : 1;
  e->nIdiomas = 1;
  snprintf(e->idiomas[0], sizeof e->idiomas[0], "%.7s", s->provedor);
}
void stream_audioext_versao(const Stream *s, char *out, unsigned n) { snprintf(out, n, "%s", s->rotulo); }
#ifdef NV_TB_QUEIMA
int video_tpk_queimada(void) { return -1; }
int video_tpk_doador_na_queima(void) { return 0; }
#endif
#if TV_AUDIO
int doa_disponivel(void) { return 1; }
int doa_faixas_arquivo(DoaRendicao *out, int max) { (void)out; (void)max; return 0; }
int video_tv_dts(void) { return 0; }
int video_audio_arquivo(VideoFaixa *out, int max) {
  int n = arqN_ < max ? arqN_ : max;
  memcpy(out, arqF_, sizeof *out * (size_t)n);
  return n;
}
int video_audio_arquivo_atual(void) { return audioext_tocando() ? -1 : arqAtual_; }
void video_escolher_audio_arquivo(int i) {
  escolhidoArquivo = i;
  /* video_tpk.c / video.c: the file's own track closes the other source's session. */
  audioext_original();
  arqAtual_ = i;
}
#endif

/* --- Drawing boundary: what the island asked and what its body wrote ------ */
static char textos[256][160];
static TxtEstilo textosF[256];
static float textosA[256];      /* how much of glass-fg it was drawn with (txt_desenhar_alpha), 0..1 */
static int textosN;
static PlrIlhaPedido pedido;
static int pedidos;
static float escala = 1.0f;
static GfxRect focoDesenhado, trilho, indicador;
static PonteiroAlvo alvos[32];
static int nAlvos;
/* plrilha.c draws the body below the top margin (31) and clock (64). */
#define CORPO_Y 95.0f
static GfxRect icones[128];
static int iconesN;
static void limparDesenho(void) { textosN = 0; iconesN = 0; }
static int textoDe(const char *t) {
  for (int i = 0; i < textosN; i++) if (!strcmp(textos[i], t)) return i;
  return -1;
}
static int viu(const char *sub) {
  for (int i = 0; i < textosN; i++) if (strstr(textos[i], sub)) return 1;
  return 0;
}
TxtLinha txt_linha(TxtEstilo fonte, const char *t, int r, int g, int b, int a) {
  TxtLinha l = { 0 };
  (void)r; (void)g; (void)b; (void)a;
  if (textosN < 256 && t) {
    snprintf(textos[textosN], sizeof textos[0], "%s", t);
    textosF[textosN] = fonte; textosA[textosN] = 0;
    l.corR = (unsigned char)r; l.ph = ++textosN;
  }
  l.w = t ? (int)strlen(t) * 10 : 0; l.h = 24; return l;
}
TxtLinha txt_linha_corta(TxtEstilo fonte, const char *t, int r, int g, int b, int a, float maxW) {
  (void)maxW; return txt_linha(fonte, t, r, g, b, a);
}
void plrilha_pedir(const PlrIlhaPedido *p) { pedido = *p; pedidos++; }

/* ctxlista.c's OK-hold, the key path only (no pointer, no long-press feedback). */
void ctxhold_cancelar(CtxHold *h) { if (h) { h->armado = 0; h->longo = 0; } }
int ctxhold_evento(CtxHold *h, const SDL_Event *e, int celulaAceita) {
  SDL_Keycode k;
  if (!h || !e || (e->type != SDL_KEYDOWN && e->type != SDL_KEYUP)) return CTXH_NADA;
  k = e->key.keysym.sym;
  if (k != SDLK_RETURN && k != SDLK_KP_ENTER) { if (e->type == SDL_KEYDOWN) ctxhold_cancelar(h); return CTXH_NADA; }
  if (e->type == SDL_KEYDOWN) {
    if (e->key.repeat) return h->armado ? CTXH_CONSUMIDO : CTXH_NADA;
    if (!celulaAceita) { ctxhold_cancelar(h); return CTXH_NADA; }
    h->armado = 1; h->longo = 0; h->desde = SDL_GetTicks();
    return CTXH_CONSUMIDO;
  }
  if (!h->armado) return CTXH_NADA;
  ctxhold_cancelar(h);
  return CTXH_TOQUE;
}
/* The hold crossing its threshold (ctxlista.c: NV_HOLD_MS of the OK still down). */
int ctxhold_passo(CtxHold *h, Uint32 agora, int feedback) {
  (void)feedback;
  if (!h || !h->armado || h->longo) return 0;
  if (agora - h->desde >= NV_HOLD_MS) { h->longo = 1; return 1; }
  return 0;
}

/* --- The rest of the app faixas.c links to: inert (declarations from the src headers) --- */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"
const char *const TXT_FAMILIAS_PT[TXT_FAMILIA_N] = { "" };
const char *const VIDEO_LEG_CORES_PT[VIDEO_LEG_NCORES] = { "" };
int addons_ativo(int i) { static int z; return z; }
const char * addons_base(int i) { return ""; }
int addons_busca_parcial(void) { static int z; return z; }
AddonsConsulta * addons_consulta_capturar(void) { return NULL; }
int addons_consulta_consultar_parcial(const AddonsConsulta *consulta, const char *id, const char *tipo, int fios, int (*cancelado)(void *), void *ctx, void *saida /* Stream ** */) { static int z; return z; }
void addons_consulta_liberar(AddonsConsulta *consulta) { }
int addons_fornece(int i, int oque) { static int z; return z; }
const Legenda * addons_legenda(int i) { return NULL; }
int addons_n(void) { static int z; return z; }
int addons_n_legendas(void) { static int z; return z; }
void addons_legendas_manual(const Legenda *l) { (void)l; }
const char * addons_nome(int i) { return ""; }
int addons_sondado(int i) { static int z; return z; }
void ajustes_acento_marca(float *r, float *g, float *b) { }
int ajustes_audio_externo_passo(void) { static int z; return z; }
int ajustes_leg2_op(int campo) { static int z; return z; }
void ajustes_leg2_restaurar(void) { }
unsigned ajustes_leg_borda_rgb(int corBorda) { static unsigned z; return z; }
int ajustes_modo_noite(void) { static int z; return z; }
int ajustes_op_definir(int op, int v) {
#ifdef NV_ANDROID
  if (op == 7001 && v == 0) return mockExt = 1;
#endif
  (void)op; (void)v; return 0; }
int ajustes_op_indice(int op) { static int z; return z; }
int ajustes_op_n(int op) { static int z; return z; }
const char * ajustes_op_texto(int op) { return ""; }
int ajustes_vidro(void) { static int z; return z; }
int assrender_ativo(void) { static int z; return z; }
int assrender_texto_simples(void) { static int z; return z; }
int audioesc_dts_truehd(const char *codec, const char *rotulo) { static int z; return z; }
int audioesc_escolher(const AudioCand *c, int n, int *origem) { static int z; return z; }
int audioesc_estereo(const AudioCand *c, int n, int escolhida, int origem) { static int z; return z; }
void audioesc_lembrar_faixa(const char *idioma, const char *codec, const char *rotulo, int canais, int numero) { lembrancasAudio++; }
const AudioLembrada *audioesc_lembrada(void) { return NULL; }
static char idiomaEscolhido[16];
void stream_continuidade_audio(const char *idioma, int escolhidaAgora) {
  if (escolhidaAgora) snprintf(idiomaEscolhido, sizeof idiomaEscolhido, "%s", idioma);
}
void cacheboost_backend_ganho(int pct) { }
int cacheboost_ganho_estado(void) { static int z; return z; }
int cacheboost_suportado(void) { return mockVolumeSup; }
int cacheboost_volume(void) { return mockVolume; }
int cacheboost_volume_passo(int dir) {
  if (mockVolumeSup && mockVolume + dir * 10 >= 0 && mockVolume + dir * 10 <= 200) mockVolume += dir * 10;
  return mockVolume;
}
const CatEp  * cat_episodio(int indiceItem, int i) { return NULL; }
const CatItem * cat_item(int i) {
#ifdef NV_ATRASO_MEM
  if (tituloTeste.imdb[0]) return &tituloTeste;
#endif
  return NULL;
}
int cat_n_episodios(int indiceItem) { static int z; return z; }
int faixasmkv_imagem_overlay(const char *codecId) { static int z; return z; }
int faixasmkv_overlay(const char *codecId, int textoSimples) { static int z; return z; }
void fontefalha_addon_chave(const char *base, char *dst, unsigned n) { }
void gfx_anel(GfxRect r, float raio, float esp, float cr, float cg, float cb, float ca) { }
void gfx_anel_fora(GfxRect peca, float raio, float folga, float esp, float cr, float cg, float cb, float ca) { }
void gfx_cor(GfxRect r, float raio, float cr, float cg, float cb, float ca) {
  if (ca == GFX_TOK_A(NV_C_GLASS_FG_38)) focoDesenhado = r;
  if (r.w == 56 && r.h == 31) trilho = r;
  if (r.w == 23 && r.h == 23) indicador = r;
}
float gfx_escala(void) { return 1.0f; }
float gfx_escala_ui(void) { return escala; }
void gfx_icone(GfxRect r, const char *nome, float cr, float cg, float cb, float ca) {
  if (iconesN < 128) icones[iconesN++] = r;
  if (nome && !strcmp(nome, "aj_volume-2")) viuIconeVolOk = 1;
  if (nome && !strcmp(nome, "pl_volume-2")) viuIconeVolRuim = 1;
}
void gfx_rect(GfxRect r, GLuint tex, GfxModo modo, float foco, float parx, float pary, float raio, float cr, float cg, float cb, float ca) { }
float gfx_tex_aspect_atual;
void gfx_veu_css(GfxRect r, int borda, float curva, float fim, float a) { }
void legenda2_definir_offset_manual(int ms) { }
Leg2Estado legenda2_estado(void) { static Leg2Estado z; return z; }
int legenda2_offset_manual(void) { static int z; return z; }
unsigned legenda_carregar_idioma(const char *url, const char *idioma, LegendaBaixada pronto, void *u) { static unsigned z; return z; }
void legenda_desligar(void) { }
const char * legenda_idioma(const char *idioma, const char *arquivo) { return ""; }
void legendasui_abrir(void) { }
float legendasui_altura(void) { static float z; return z; }
int legendasui_pagina(void) { return 0; }
void legendasui_corpo_de(int pagina, GfxRect corpo, float a) { (void)pagina; (void)corpo; (void)a; }
void legendasui_corpo(GfxRect corpo, float a) { }
int legendasui_evento(const SDL_Event *e) {
  if (idiomasTeste && e->type == SDL_KEYDOWN && (e->key.keysym.sym == SDLK_ESCAPE || e->key.keysym.sym == SDLK_RETURN)) {
    idiomasTeste = 0; return LEGUI_FECHAR;
  }
  return LEGUI_NADA;
}
void legendasui_id_addon(const Legenda *l, char out[24]) { out[0] = 0; }
static int fontesImportadas;
int legfontes_n(void) { return fontesImportadas; }
const char * legfontes_nome(int indice) { return ""; }
int legfontes_selecionada(int slot) { static int z; return z; }
void legmem_guardar(const LegMem *e) { }
void legmem_id_titulo(const char *id, char *dst, unsigned tam) { }
void legsync_audio_trocou(void) { }
uint64_t legsync_hash_url(const char *url) { static uint64_t z; return z; }
void legsync_primaria_externa(const char *url, const char *idioma, const char *origem) { }
void legsync_primaria_outra(int embutida) { }
void ling_normalizar(const char *raw, char *out, unsigned tam) { }
int ling_tem_nome(const char *codigo) { return codigo && codigo[0]; }
void mkvass_iniciar_ordinal(const char *url, int ordinalFaixa) { }
void mkvass_parar(void) { }
int modonoite_capacidade(void) { return mockNoiteSup ? MN_CAP_PROCESSA : 0; }
int modonoite_suportado(void) { return mockNoiteSup; }
int player_aberto(void) { static int z; return z; }
int player_indice(void) { static int z; return z; }
void player_legenda_sobre_veu(void) { }
VideoLegendaEstilo * player_leg_estilo(void) { static VideoLegendaEstilo z; return &z; }
void player_leg_estilo_mudou(void) { }
int player_leg_estilo_restaurar(void) { static int z; return z; }
int player_leg_estilo_tocado(int campo) { static int z; return z; }
void player_leg_estilo_tocou(int campos) { }
int player_leg_fonte_definir(int familia) { static int z; return z; }
int player_leg_fonte_local_definir(int indice) { static int z; return z; }
int plrilha_direita(void) { static int z; return z; }
float plrui_apoio(float a) { return a; }
void plrui_decimal(char *s) { }
float plrui_dicas(const char *const *k, const char *const *rt, int n, float x, float y, int dir, float a) { return 0.0f; }
void plrui_limpar_sep(char *s) { }
void plrui_linha_foco(GfxRect r, float raioPx, float a) { focoDesenhado = r; }
void plrui_linha_foco_aro(GfxRect r, float raioPx, float a) { if (a > 0.0f) focoDesenhado = r; }
void plrui_material(GfxRect r, float raioPx, int modal, float a) { }
float plrui_seg(const char *const *rotulos, const int *contagem, int n, float sel, float ed, float x, float y, float a) { static float z; return z; }
float plrui_seg_largura(const char *const *rotulos, const int *contagem, int n, float sel, float ed, float x, float y, float a, float largura) { static float z; return z; }
void ponteiro_alvo(float x, float y, float w, float h, PonteiroFn focar, PonteiroFn ativar, int a, int b) {
  if (nAlvos < 32) alvos[nAlvos++] = (PonteiroAlvo){ x, y, w, h, focar, ativar, a, b, 0, NULL };
}
void ponteiro_alvo_arrastavel(void) { }
int ponteiro_ativo(void) { return 1; }
float ponteiro_x(void) { static float z; return z; }
int stream_lista_tem_addon(const char *chave) { static int z; return z; }
int stream_marcar_fora_cache_url(const char *url) { static int z; return z; }
float tex_aspecto(const char *caminho) { static float z; return z; }
int tex_falhou(const char *caminho) { static int z; return z; }
GLuint tex_obter_larg(const char *caminho, float largLayout) { static GLuint z; return z; }
float txt_bloco(TxtEstilo estilo, const char *s, int r, int g, int b, float x, float y, float larg, float leading, float alpha, int maxLinhas) { static float z; return z; }
float txt_bloco_corta(TxtEstilo estilo, const char *s, int r, int g, int b, float x, float y, float larg, float leading, float alpha, int maxLinhas) { static float z; return z; }
void txt_desenhar_tom(TxtLinha l, float x, float y, float r, float g, float b, float a) {
  (void)l; (void)x; (void)y; (void)r; (void)g; (void)b; (void)a;
}
void txt_desenhar_rect(TxtLinha l, GfxRect q, float r, float g, float b, float a) {
  (void)l; (void)q; (void)r; (void)g; (void)b; (void)a;
}
GfxRecorteAnt gfx_recorte_dentro(float x, float y, float w, float h) {
  (void)x; (void)y; (void)w; (void)h;
  return (GfxRecorteAnt){0};
}
void gfx_recorte_voltar(GfxRecorteAnt ant) { (void)ant; }
void txt_desenhar_alpha(TxtLinha l, float x, float y, float alpha) {
  if (l.ph > 0 && l.ph <= textosN) textosA[l.ph - 1] = alpha * l.corR / (float)((NV_C_GLASS_FG >> 24) & 255u);
}
int txt_largura(TxtEstilo estilo, const char *s) { static int z; return z; }
TxtLinha txt_linha_corta_familia(TxtEstilo estilo, const char *s, int r, int g, int b, int a, float maxW, TxtFamilia familia) { (void)familia; return txt_linha_corta(estilo, s, r, g, b, a, maxW); }
int vel_passo(int cent, int dir) { static int z; return z; }
void vel_rotulo(char *b, size_t n, int cent) { }
void video_escolher_legenda(int i) { }
const VideoFaixa * video_legenda(int i) { return NULL; }
int video_legenda_atual(void) { static int z; return z; }
int video_legenda_ordinal_mkv(int i) { static int z; return z; }
int video_mkv_sondado(void) { static int z; return z; }
int video_n_legenda(void) { static int z; return z; }
void video_sondar_mkv_agora(void) { }
int video_tpk_tba_linhas(void) { static int z; return z; }
void video_tpk_tba_ok(int k) { }
void video_tpk_tba_passo(int k, int dir) { }
void video_tpk_tba_rotulo(int k, char *nome, unsigned long nn, char *sub, unsigned long ns) { }
void video_tpk_tba_soltar(void) { }
void video_velocidade(int centesimos) { }
int video_velocidade_atual(void) { static int z; return z; }
static int velocidadeTeste, velocidadeBloqueadaTeste;
int video_velocidade_bloqueada(void) { return velocidadeBloqueadaTeste; }
int video_velocidade_suportada(void) { return velocidadeTeste; }
int xtream_url_limitada(const char *url) { static int z; return z; }
#pragma GCC diagnostic pop

/* One frame of the sheet, as the player draws it: the island's request, then its body. */
static void quadro(void) {
  fakeTicks += 16;
  exPasso(fakeTicks);
  anim = 1.0f;
  pedidos = 0; memset(&pedido, 0, sizeof pedido);
  faixas_desenharCorpo_(fakeTicks);
  CHECA(pedidos == 1 && pedido.corpo, "the open sheet asks the island once per frame");
  limparDesenho();
  if (!pedido.corpo) return;
  nAlvos = 0;
  trilho = indicador = (GfxRect){0};
  focoDesenhado = (GfxRect){ 0 };
  pedido.corpo((GfxRect){ 100, CORPO_Y, pedido.w, pedido.h }, 1.0f, pedido.u);
}
static void evento(Uint32 tipo, SDL_Keycode k, int repeat) {
  SDL_Event ev;
  memset(&ev, 0, sizeof ev);
  ev.type = tipo; ev.key.keysym.sym = k; ev.key.repeat = (Uint8)repeat;
  faixas_evento(&ev);
}
static void tecla(SDL_Keycode k) {
  SDL_Event ev;
  memset(&ev, 0, sizeof ev);
  ev.type = SDL_KEYDOWN; ev.key.keysym.sym = k; faixas_evento(&ev);
  ev.type = SDL_KEYUP; faixas_evento(&ev);
}

static void mk_src(int i, const char *url, const char *rotulo, const char *lingua, int codec) {
  memset(&sources[i], 0, sizeof sources[i]);
  snprintf(sources[i].url, sizeof sources[i].url, "%s", url);
  snprintf(sources[i].rotulo, sizeof sources[i].rotulo, "%s", rotulo);
  snprintf(sources[i].provedor, sizeof sources[i].provedor, "%s", lingua);
  sources[i].altura = codec;
  sources[i].emCache = 1;
}
static void mk_faixa(int i, const char *idioma, const char *codec, int canais) {
  memset(&arqF_[i], 0, sizeof arqF_[i]);
  arqF_[i].numero = i;
  snprintf(arqF_[i].idioma, sizeof arqF_[i].idioma, "%s", idioma);
  snprintf(arqF_[i].codec, sizeof arqF_[i].codec, "%s", codec);
  arqF_[i].canais = canais;
}

/* Focus the audio row of type `tipo` (the TV: a language row of `cod`). */
static int focarLinha(int tipo, const char *cod) {
  for (int guarda = 0; guarda < 40 && (foco[0] > 0 || volFoco || velFoco || noiteFoco || atrasoFoco || legAtalhoFoco); guarda++)
    tecla(SDLK_UP);
  for (int guarda = 0; guarda < 40; guarda++) {
    if (!volFoco && !velFoco && !noiteFoco && !atrasoFoco && !legAtalhoFoco) {
      int g, t = tipoLinha(foco[0], &g);
#if TV_AUDIO
      if (t == tipo && (tipo != FXA_IDIOMA || (g >= 0 && auMesmo(auG[g].cod, cod)))) return 1;
#else
      (void)cod;
      if (t == tipo) return 1;
#endif
    }
    if (legAtalhoFoco) return 0;
    tecla(SDLK_DOWN);
  }
  return 0;
}

/* The tracks of a version, as the converter's header read returns them. */
static int sondaFalsa(const char *url, const char *cab, AudioExtFaixa *out, int max) {
  (void)url; (void)cab;
  if (max < 2) return 0;
  memset(out, 0, 2 * sizeof *out);
  out[0].stream = 1; out[0].canais = 6; snprintf(out[0].codec, sizeof out[0].codec, "eac3");
  snprintf(out[0].idioma, sizeof out[0].idioma, "pol");
  out[1].stream = 2; out[1].canais = 2; snprintf(out[1].codec, sizeof out[1].codec, "aac");
  snprintf(out[1].idioma, sizeof out[1].idioma, "eng");
  return 2;
}
/* The sheet on the other source's page, on its first version (the Polish page on the TV). */
static int focarEntrada(void) {
  faixas_abrir_em(0);
  quadro();
#if TV_AUDIO
  if (!focarLinha(FXA_IDIOMA, "pl")) return 0;
#else
  if (!focarLinha(FXA_ENTRADA, NULL)) return 0;
#endif
  return 1;
}
static int abrirPagina(void) {
  if (!focarEntrada()) return 0;
  tecla(SDLK_RETURN);
  while (exPagAtiva() && exFoco > 0) tecla(SDLK_UP);
  return exPagAtiva() && exPag == EXP_LISTA && exCandDaLinha(exFoco) != NULL;
}
/* OK down and held past the threshold, frame by frame (no KEYUP). */
static int segurarOk(void) {
  evento(SDL_KEYDOWN, SDLK_RETURN, 0);
  for (int i = 0; i < 200 && exPag == EXP_LISTA; i++) quadro();
  return exPag == EXP_FAIXAS;
}
/* The header read lands (its thread) while OK is still held. */
static int esperarFaixas(void) {
  for (int i = 0; i < 2000 && exFxN == -2; i++) { usleep(1000); quadro(); }
  return exFxN == 2;
}
static void repetirOk(int n) {
  for (int i = 0; i < n; i++) evento(SDL_KEYDOWN, SDLK_RETURN, 1);
}

/* Mouse down follows ponteiro.c: last hit wins, focus before synthetic OK.
 * An empty layer falls through to OK, a miss in a populated layer does not. */
static void pressionar(float y) {
  float x = 100 + pedido.w * 0.5f;
  for (int i = nAlvos - 1; i >= 0; i--) {
    const PonteiroAlvo *al = &alvos[i];
    if (x < al->x || x >= al->x + al->w || y < al->y || y >= al->y + al->h) continue;
    if (al->ativar) { al->ativar(al->a, al->b); return; }
    if (!al->focar) return;
    al->focar(al->a, al->b);
    evento(SDL_KEYDOWN, SDLK_RETURN, 0);
    return;
  }
  if (!nAlvos) evento(SDL_KEYDOWN, SDLK_RETURN, 0);
}
static void testarEscala(float fator) {
  escala = fator;
  tecla(SDLK_RETURN);
  quadro();
  CHECA(sincEd && viu("Offset") && viu("Step"), "editor opens at the top");
  CHECA(CORPO_Y + pedido.h <= NV_TELA_H, "sync body bottom %.1f exceeds viewport %.1f", CORPO_Y + pedido.h, NV_TELA_H);
  if (escala == 1.0f) CHECA(viu("Reset") && pedido.h == 625.0f, "all six rows fit at standard scale (%.1f)", pedido.h);
  for (int i = 1; i <= 5; i++) {
    tecla(SDLK_DOWN);
    quadro();
    float bottom = focoDesenhado.y + focoDesenhado.h;
    CHECA(sincFoco == i && focoDesenhado.h == SED_LN_H && focoDesenhado.y >= CORPO_Y + 78 &&
          bottom <= NV_TELA_H && bottom <= CORPO_Y + pedido.h - IL_PAD_Y - IL_PE_H,
          "sync row %d bottom %.1f must fit viewport %.1f above footer", i, bottom, NV_TELA_H);
#if TV_AUDIO
    if (i == 4) {
      CHECA(viu("Scan again"), "Scan again visible when focused");
      tecla(SDLK_RETURN); quadro();
      CHECA(scanPag && viu("Match against"), "Scan again opens the picker on the visible row");
      tecla(SDLK_ESCAPE);
    }
#endif
  }
  CHECA(viu("Reset"), "Reset visible when focused");
  OK("3b. scale %.2f, viewport %.1f, body %.1f, Reset bottom %.1f", escala, NV_TELA_H, pedido.h, focoDesenhado.y + focoDesenhado.h);
  for (int i = 0; i < 5; i++) tecla(SDLK_UP);
  quadro();
  CHECA(viu("Offset") && sincFoco == 0, "UP returns to Offset");
  tecla(SDLK_ESCAPE);
  escala = 1.0f;
}

static PonteiroAlvo alvoFaixa(int i) {
  for (int j = 0; j < nAlvos; j++)
    if (alvos[j].ativar == hubAudioOkPt && alvos[j].a == i) return alvos[j];
  CHECA(0, "expected audio target %d", i);
  return (PonteiroAlvo){0};
}
static void testarIdentidadeTv(void) {
  int antes = trocasAudio, lembradas = lembrancasAudio;
  VideoFaixa f0 = arqF_[0], f1 = arqF_[1];
  arqF_[0].numero = arqF_[1].numero = -1;
  arqF_[0].stream_id = 8; arqF_[1].stream_id = 11;
  tecla(SDLK_RETURN); tecla(SDLK_DOWN);
  arqF_[1].stream_id = 12; tecla(SDLK_RETURN);
  CHECA(hub.opcao < 0 && trocasAudio == antes && lembrancasAudio == lembradas,
        "different MKV TrackNumber at the same index cancels an OK even with numero -1");
  tecla(SDLK_RETURN); quadro();
  PonteiroAlvo antiga = alvoFaixa(1);
  arqF_[1].stream_id = 13;
  antiga.focar(antiga.a, antiga.b); antiga.ativar(antiga.a, antiga.b);
  CHECA(hub.opcao != 1 && trocasAudio == antes && lembrancasAudio == lembradas,
        "a stale pointer target cannot choose a replacement track with numero -1");
  tecla(SDLK_ESCAPE); tecla(SDLK_RIGHT); fonteTeste++; tecla(SDLK_RETURN);
  CHECA(hub.opcao < 0 && trocasAudio == antes && lembrancasAudio == lembradas,
        "same indices and same track IDs after source replacement do not validate the previous OK");
  tecla(SDLK_RETURN); quadro(); antiga = alvoFaixa(1); fonteTeste++;
  antiga.ativar(antiga.a, antiga.b);
  CHECA(trocasAudio == antes && lembrancasAudio == lembradas, "source change cancels a pending pointer click");
  tecla(SDLK_ESCAPE); tecla(SDLK_RETURN); quadro();
  antiga.ativar(antiga.a, antiga.b);
  CHECA(hub.opcao == 0 && trocasAudio == antes && lembrancasAudio == lembradas, "previous list targets expire on reopen");
  tecla(SDLK_ESCAPE);
  arqF_[0] = f0; arqF_[1] = f1;
}
#ifdef NV_ATRASO_MEM
static int quadroSom(void) { hubSomQuadro(); atrasoSincronizar(atrasoTitulo); return mockAtrasoMs; }
static void abrirRegua(void) {
  faixas_abrir_em(0); hub.foco = HI_AATRASO; tecla(SDLK_RETURN);
}
// O29: o atraso da saída soma com o do título; a régua grava no escopo das pílulas.
static void testarSaida(void) {
  atrasoCarregar(perfis_ativo());
  CHECA(!nAtrasos && !mockAtrasoMs && !discoSaida[0], "start clean");
  // Saída não informada: régua de hoje, só por vídeo.
  abrirRegua();
  CHECA(hub.regua == HI_AATRASO && !somGrupo && hubAltura() == 284.0f, "unknown output: no pills");
  tecla(SDLK_UP); tecla(SDLK_RIGHT); tecla(SDLK_RETURN);
  CHECA(mockAtrasoMs == 50 && !discoSaida[0] && atrasoIndice() >= 0, "unknown output stores per title");
  abrirRegua(); tecla(SDLK_LEFT); tecla(SDLK_RETURN);
  CHECA(!mockAtrasoMs && atrasoIndice() < 0, "title back to zero");

  som_rota_definir(10);   // HDMI ARC
  CHECA(quadroSom() == 0, "a zero output value changes nothing");
  abrirRegua();
  CHECA(somGrupo == SOM_SOUNDBAR && somEscopo == 1 && hubAltura() == 346.0f, "opens on the whole soundbar");
  tecla(SDLK_RIGHT); tecla(SDLK_RIGHT);
  CHECA(mockAtrasoMs == 100 && som_atraso(SOM_SOUNDBAR) == 100 && atrasoIndice() < 0 && hubAtrasoValor() == 100,
        "output scope writes only the output");
  tecla(SDLK_DOWN);
  CHECA(somEscopo == 0 && hubAtrasoValor() == 0 && mockAtrasoMs == 100, "switching scope changes no value");
  tecla(SDLK_RIGHT);
  CHECA(mockAtrasoMs == 150 && hubAtrasoValor() == 50 && atrasos[atrasoIndice()].ms == 50, "title adds to output");
  tecla(SDLK_UP);
  CHECA(somEscopo == 1 && hubAtrasoValor() == 100 && mockAtrasoMs == 150, "no double sum");
  tecla(SDLK_ESCAPE);
  CHECA(!mockAtrasoMs && !som_atraso(SOM_SOUNDBAR) && atrasoIndice() < 0, "Back undoes both touched scopes");

  abrirRegua(); tecla(SDLK_RIGHT); tecla(SDLK_RIGHT); tecla(SDLK_RETURN);
  CHECA(som_atraso(SOM_SOUNDBAR) == 100 && strstr(discoSaida, "3 100"), "OK keeps the output delay");
  abrirRegua(); tecla(SDLK_DOWN); tecla(SDLK_RIGHT); tecla(SDLK_RETURN);
  abrirRegua();
  CHECA(somEscopo == 0 && hubAtrasoValor() == 50, "title with own delay opens on this video");
  tecla(SDLK_UP); tecla(SDLK_RIGHT);
  CHECA(som_atraso(SOM_SOUNDBAR) == 150 && mockAtrasoMs == 200, "unconfirmed output step");
  // Liga o fone com a régua aberta: desfaz o não confirmado e mostra a nova saída.
  som_rota_definir(8);
  CHECA(quadroSom() == 50 && hub.regua == HI_AATRASO && somGrupo == SOM_FONE && hubAtrasoValor() == 0,
        "switch applies the new group and keeps the ruler");
  CHECA(som_atraso(SOM_SOUNDBAR) == 100, "previous output keeps only what was confirmed");
  tecla(SDLK_RIGHT); tecla(SDLK_RETURN);
  CHECA(som_atraso(SOM_FONE) == 50 && mockAtrasoMs == 100, "adjusts the new output");
  // Troca sem régua: só aplica.
  som_rota_definir(10);
  CHECA(quadroSom() == 150, "switch back applies soundbar plus title");
  som_atraso_definir(SOM_SOUNDBAR, 0);   // Zerar atraso nos Ajustes
  CHECA(quadroSom() == 50, "reset in Settings reaches the player, title untouched");
  // Limite da soma.
  som_atraso_definir(SOM_SOUNDBAR, 5000);
  CHECA(quadroSom() == 5000 && atrasos[atrasoIndice()].ms == 50, "sum is clamped, title intact");
  // Canal ao vivo: sem atraso de saída.
  somCanal = 1;
  CHECA(quadroSom() == 50, "live channel ignores the output delay");
  somCanal = 0;
  som_atraso_definir(SOM_SOUNDBAR, 0); som_atraso_definir(SOM_FONE, 0);
  abrirRegua(); tecla(SDLK_DOWN); tecla(SDLK_UP); tecla(SDLK_DOWN);
  tecla(SDLK_LEFT); tecla(SDLK_RETURN); tecla(SDLK_ESCAPE);
  som_rota_definir(0);
  CHECA(quadroSom() == 0 && atrasoIndice() < 0, "leave clean");
  // A régua fecha sem OK (suporte cai, nova sessão): o não confirmado não fica na saída.
  som_rota_definir(10); quadroSom();
  abrirRegua(); tecla(SDLK_RIGHT); tecla(SDLK_RIGHT); tecla(SDLK_RETURN);
  abrirRegua(); tecla(SDLK_RIGHT); tecla(SDLK_RIGHT);
  mockAtrasoSup = 0; (void)hubAltura(); som_rota_definir(8); quadroSom();
  CHECA(!hub.regua && som_atraso(SOM_SOUNDBAR) == 100 && strstr(discoSaida, "3 100"), "lost support undoes on draw");
  mockAtrasoSup = 1; som_rota_definir(10); quadroSom();
  abrirRegua(); tecla(SDLK_RIGHT); mockAtrasoSup = 0; tecla(SDLK_ESCAPE);
  CHECA(!hub.regua && som_atraso(SOM_SOUNDBAR) == 100, "Back undoes without support");
  mockAtrasoSup = 1; quadroSom();
  abrirRegua(); tecla(SDLK_RIGHT); mockAtrasoSup = 0; tecla(SDLK_RIGHT);
  CHECA(!hub.regua && som_atraso(SOM_SOUNDBAR) == 100, "any key closing without support undoes");
  mockAtrasoSup = 1; quadroSom();
  abrirRegua(); tecla(SDLK_DOWN); tecla(SDLK_RIGHT);
  { int i = atrasoIndice(); CHECA(i >= 0 && atrasos[i].ms == 50, "unconfirmed title step"); }
  uint64_t chave = atrasoChave, faixa = faixaTeste;
  mockAtrasoSup = 0; faixaTeste = 0; (void)hubAltura();
  atrasoChave = chave;
  CHECA(!hub.regua && atrasoIndice() < 0, "title undone even with the track gone");
  mockAtrasoSup = 1; faixaTeste = faixa; quadroSom();
  abrirRegua(); tecla(SDLK_RIGHT);
  faixas_reiniciar();
  CHECA(som_atraso(SOM_SOUNDBAR) == 100 && strstr(discoSaida, "3 100"), "a new session undoes");
  // Régua aberta antes da faixa: ao reconhecer um título com atraso próprio,
  // abre em "Só este vídeo"; quem já mexeu ou trocou de opção fica onde está.
  mockAtrasoSup = 1; quadroSom();
  abrirRegua(); tecla(SDLK_DOWN); tecla(SDLK_RIGHT); tecla(SDLK_RETURN);
  faixa = faixaTeste;
  for (int caso = 0; caso < 4; caso++) {
    faixas_reiniciar(); faixaTeste = 0; quadroSom();
    abrirRegua();
    CHECA(somEscopo == 1 && !atrasoChave, "unknown track opens on the output");
    if (caso == 1) tecla(SDLK_RIGHT);
    if (caso == 2) { tecla(SDLK_DOWN); tecla(SDLK_UP); }
    if (caso == 3) hubSomClique(1, 0);
    faixaTeste = faixa; quadroSom();
    CHECA(hub.regua == HI_AATRASO && atrasoTitMs == 50, "track recognized with its own delay");
    CHECA(somEscopo == (caso != 0), "scope follows the opening rule only when untouched");
    CHECA(hubAtrasoValor() == (caso == 0 ? 50 : caso == 1 ? 150 : 100), "value of the shown scope");
    tecla(SDLK_ESCAPE);
    CHECA(som_atraso(SOM_SOUNDBAR) == 100 && atrasos[atrasoIndice()].ms == 50, "Back keeps what was stored");
  }
  // Ajuste desfeito pela troca de saída não conta; opção escolhida conta.
  for (int caso = 0; caso < 2; caso++) {
    faixas_reiniciar(); faixaTeste = 0; som_rota_definir(8); quadroSom();
    abrirRegua(); tecla(SDLK_RIGHT);
    if (caso) { tecla(SDLK_DOWN); tecla(SDLK_UP); }
    som_rota_definir(10); quadroSom();
    faixaTeste = faixa; quadroSom();
    CHECA(atrasoTitMs == 50 && somEscopo == caso, "an undone step keeps the opening rule (case %d, scope %d)", caso, somEscopo);
    tecla(SDLK_ESCAPE);
    CHECA(som_atraso(SOM_SOUNDBAR) == 100 && atrasos[atrasoIndice()].ms == 50, "Back keeps what was stored after the switch");
  }
  // A faixa cai com a régua aberta: o ajuste sem faixa também é desfeito.
  for (int caso = 0; caso < 2; caso++) {
    faixas_reiniciar(); faixaTeste = faixa; som_rota_definir(10); quadroSom();
    abrirRegua(); tecla(SDLK_RIGHT);
    CHECA(!somEscopo, "title with own delay opens on this video");
    faixaTeste = 0; quadroSom(); tecla(SDLK_RIGHT);
    CHECA(atrasoTemporario == 50, "step without a track is held by the session");
    if (caso) { som_rota_definir(8); quadroSom(); } else tecla(SDLK_ESCAPE);
    CHECA(!atrasoTemporario && !atrasoTitMs && mockAtrasoMs == som_atraso(somGrupo),
          "undo drops the unconfirmed request (case %d, temp %d, applied %d)", caso, atrasoTemporario, mockAtrasoMs);
    if (caso) tecla(SDLK_RETURN);
    faixaTeste = faixa; quadroSom();
    CHECA(atrasoTitMs == 50 && atrasos[atrasoIndice()].ms == 50, "stored delay of the track intact");
  }
  aplicarAtrasoAudio(0);
  som_atraso_definir(SOM_SOUNDBAR, 0); som_rota_definir(0); mockAtrasoSup = 1; quadroSom();
  OK("9b. per-output delay: sum, scopes, switch, undo, reset");
}
#endif
static void testarCartoesTv(void) {
  SDL_Event voltarLG = {0};
  osdNovoTeste = 1; arqAtual_ = 1;
  faixas_abrir_em(0);
  CHECA(hub.pag == HB_AUDIO && hub.foco == HI_FAIXA, "audio opens on the current track card");
  evento(SDL_KEYDOWN, SDLK_RETURN, 0);
  repetirOk(4); evento(SDL_KEYDOWN, SDLK_RETURN, 0);
  evento(SDL_KEYUP, SDLK_RETURN, 0);
  CHECA(hub.opcao == arqAtual_ && !trocasAudio && !lembrancasAudio, "one held OK opens on the active track just once");
  tecla(SDLK_UP);
  fakeTicks += 1400; checksTv = 0; quadro();
  CHECA(hub.opcao == 0 && !trocasAudio && !lembrancasAudio, "time on the candidate does not apply or remember it");
  CHECA(!idiomaEscolhido[0], "preview must not change the language used by failover");
  CHECA(checksTv == 1 && checkTvY > CORPO_Y + 148, "the check stays on track 2 while track 1 has focus");
  voltarLG.key.keysym.scancode = NV_SCANCODE_BACK;
  voltarLG.type = SDL_KEYDOWN; faixas_evento(&voltarLG); faixas_evento(&voltarLG);
  voltarLG.type = SDL_KEYUP; faixas_evento(&voltarLG);
  CHECA(aberta && hub.foco == HI_FAIXA && hub.opcao < 0 && !trocasAudio && !lembrancasAudio, "LG Back cancels a preview and returns to the card");
  tecla(SDLK_LEFT); tecla(SDLK_AC_BACK);
  CHECA(aberta && hub.opcao < 0 && !trocasAudio && !lembrancasAudio, "lateral shortcut cancels safely");
  tecla(SDLK_RIGHT); repetirOk(2);
  CHECA(hub.opcao == 0 && !trocasAudio, "lateral shortcut previews the adjacent track");
  tecla(SDLK_KP_ENTER);
  CHECA(aberta && hub.opcao < 0 && hub.foco == HI_FAIXA && escolhidoAudio == 0 && trocasAudio == 1 && lembrancasAudio == 1, "only explicit OK applies and remembers once");
  CHECA(idiomaEscolhido[0] && !strcmp(idiomaEscolhido, arqF_[0].idioma), "failover protects the confirmed language");
  arqAtual_ = 0;
  tecla(SDLK_RETURN); tecla(SDLK_RETURN);
  CHECA(trocasAudio == 1 && lembrancasAudio == 1, "confirming the current track does not persist it again");
  tecla(SDLK_RETURN); tecla(SDLK_DOWN);
  arqF_[1].numero = 7; tecla(SDLK_SPACE); arqF_[1].numero = 1;
  CHECA(hub.opcao < 0 && trocasAudio == 1, "late replacement at the same index is not selected");
  testarIdentidadeTv();
  quadro(); pressionar(CORPO_Y + 50); quadro();
  CHECA(hub.opcao == 0, "pointer on card opens the list");
  { PonteiroAlvo alvo = alvoFaixa(1); alvo.focar(alvo.a, alvo.b); }
  CHECA(hub.opcao == 1 && trocasAudio == 1, "hover only moves focus");
  quadro(); pressionar(CORPO_Y + 100);
  CHECA(hub.opcao < 0 && escolhidoAudio == 1 && trocasAudio == 2 && lembrancasAudio == 2, "pointer chooses the visible candidate once");
  arqN_ = 1; tecla(SDLK_RIGHT); tecla(SDLK_RETURN);
  CHECA(hub.opcao == 0, "single track can be inspected");
  tecla(SDLK_RETURN); arqN_ = 0; arqAtual_ = -1;
  tecla(SDLK_RETURN); quadro();
  CHECA(aberta && hub.opcao < 0 && trocasAudio == 2 && lembrancasAudio == 2, "no track cannot change playback");
  arqN_ = 2; arqAtual_ = 0;
  hubAtivarPt(HI_IRLEG, 0);
  CHECA(hub.pag == HB_LEGENDAS && hub.foco == HI_LEG, "audio shortcut opens subtitles");
  evento(SDL_KEYDOWN, SDLK_RETURN, 0); evento(SDL_KEYDOWN, SDLK_RETURN, 0); evento(SDL_KEYUP, SDLK_RETURN, 0);
  CHECA(idiomasTeste && !passoIdiomaTeste && hub.volta == HB_LEGENDAS && hub.foco == HI_LEG, "held OK opens the language list without choosing");
  tecla(SDLK_DELETE);
  CHECA(!idiomasTeste && hub.pag == HB_LEGENDAS && hub.foco == HI_LEG, "Delete returns from languages to the same card");
  tecla(SDLK_LEFT);
  CHECA(idiomasTeste && passoIdiomaTeste == -1, "subtitle shortcut opens the adjacent language");
  tecla(SDLK_RETURN);
  CHECA(!idiomasTeste && hub.pag == HB_LEGENDAS && hub.foco == HI_LEG, "subtitle OK returns to the card");
  tecla(SDLK_ESCAPE);
  CHECA(aberta && hub.pag == HB_AUDIO && hub.foco == HI_IRLEG, "Back returns to the subtitles shortcut in audio");
  tecla(SDLK_RETURN);
  CHECA(hub.pag == HB_LEGENDAS, "the same shortcut can be opened again");
  hubAtivarPt(HI_IRAUDIO, 0); tecla(SDLK_ESCAPE);
  CHECA(!aberta, "Back at the root closes the sheet");
  faixas_abrir_em(1); hubAtivarPt(HI_IRAUDIO, 0);
  tecla(SDLK_RETURN); tecla(SDLK_ESCAPE);
  CHECA(aberta && hub.pag == HB_AUDIO && hub.foco == HI_FAIXA, "Back first closes the audio list");
  evento(SDL_KEYDOWN, SDLK_ESCAPE, 0); evento(SDL_KEYDOWN, SDLK_ESCAPE, 0); evento(SDL_KEYUP, SDLK_ESCAPE, 0);
  CHECA(aberta && hub.pag == HB_LEGENDAS && hub.foco == HI_IRAUDIO, "held Back returns once to the audio shortcut in subtitles");
  tecla(SDLK_ESCAPE);
  CHECA(!aberta, "crossing sheets does not create a Back loop");
  velocidadeTeste = velocidadeBloqueadaTeste = 1;
  faixas_abrir_em(0); tecla(SDLK_DOWN);
  CHECA(hub.foco != HI_FAIXA && hub.foco != HI_VEL, "Down skips disabled speed during passthrough");
  hubAtivarPt(HI_VEL, 0);
  CHECA(hub.foco != HI_VEL && !hub.regua, "pointer cannot open a disabled speed ruler");
  tecla(SDLK_UP);
  CHECA(hub.foco == HI_FAIXA, "Up also skips a disabled speed row");
  tecla(SDLK_ESCAPE);
  velocidadeTeste = velocidadeBloqueadaTeste = 0;
  canalTv = 1; faixas_abrir_em(0);
  CHECA(!hub.pag, "live channels keep the previous menu");
  tecla(SDLK_ESCAPE); canalTv = 0;
#ifdef NV_TOUCH_UI
  mockMobile = 1; faixas_abrir_em(0);
  CHECA(!hub.pag, "the mobile layout keeps the previous menu");
  tecla(SDLK_ESCAPE); mockMobile = 0;
#endif
  osdNovoTeste = 0; escolhidoAudio = -1;
  OK("TV cards, key repeats, explicit choice, pointer, Back, late and missing tracks");
}

int main(void) {
  setvbuf(stdout, NULL, _IOLBF, 0);
  seguir = getenv("FAIXAS_AUDIOEXT_SEGUIR") && getenv("FAIXAS_AUDIOEXT_SEGUIR")[0] == '1';
  mk_src(0, "https://m/picture.mkv", "Picture 2160p", "en", AEXT_DDP);
  mk_src(1, "https://v/library.mkv", "Library 1080p PL", "pl", AEXT_DDP);
  mk_src(2, "https://v/torrentio.mkv", "Torrentio 1080p PL", "pl", AEXT_AAC);
  mk_faixa(0, "en", "eac3", 6);
  mk_faixa(1, "de", "ac3", 6);
  audioext_alvo("tt0120737");
  audioext_inicio_reproducao(curVideoUrl);
  testarCartoesTv();

#ifdef NV_ANDROID
  /* The full set of five controls must fit, including when the audio delay
   * experiment is available while playing a title with a second source. */
  osdNovoTeste = velocidadeTeste = mockAtrasoSup = mockNoiteSup = mockVolumeSup = 1;
  totalSources = 3;
  faixas_abrir_em(0);
  {
    HubCel cells[HB_MAX]; float height, line;
    int count = hubMontar(cells, &height, &line), seen[HI_N] = {0};
    for (int j = 0; j < count; j++) seen[cells[j].id]++;
    CHECA(seen[HI_VEL] == 1 && seen[HI_NOITE] == 1 && seen[HI_AATRASO] == 1 &&
          seen[HI_OUTRA] == 1 && seen[HI_VOL] == 1, "five audio controls offered together, including volume");
    CHECA(height + 64 <= 1018 && count <= HB_MAX, "audio sheet fits the safe area");
    tecla(SDLK_DOWN); tecla(SDLK_RIGHT);
    CHECA(hub.foco == HI_NOITE, "night mode next to speed");
    tecla(SDLK_DOWN);
    CHECA(hub.foco == HI_AATRASO && cells[hubAchar(cells, count)].r.w == 704, "full-width delay row");
    tecla(SDLK_DOWN);
    CHECA(hub.foco == HI_OUTRA, "another version below delay");
    tecla(SDLK_RIGHT); tecla(SDLK_RETURN); tecla(SDLK_RIGHT);
    CHECA(hub.regua == HI_VOL && mockVolume == 110, "volume preview is reachable beside another version");
    tecla(SDLK_ESCAPE);
    CHECA(!hub.regua && hub.foco == HI_VOL && mockVolume == 100, "Back restores volume without losing focus");
    hubAtivarPt(HI_VOL, 0); hubRegClique(1, HI_VOL); hubRegClique(0, HI_VOL);
    CHECA(!hub.regua && mockVolume == 110, "pointer confirms volume in the five-control sheet");
    tecla(SDLK_ESCAPE);
  }
  mockNoiteSup = mockVolumeSup = 0; mockVolume = 100;
  OK("TV sheet keeps all five audio controls and the volume ruler");
  /* The new TV sheet lays out the delay card alone or next to speed. */
  osdNovoTeste = 1; mockAtrasoSup = 1; totalSources = 1;
#ifdef NV_ATRASO_MEM
  strcpy(tituloTeste.imdb, "tt123");
  faixas_reiniciar();
  faixaTeste = 7;
#endif
  for (velocidadeTeste = 0; velocidadeTeste <= 1; velocidadeTeste++) {
    faixas_abrir_em(0);
    tecla(SDLK_DOWN);
    if (velocidadeTeste) tecla(SDLK_RIGHT);
    CHECA(hub.foco == HI_AATRASO, "delay reachable in either layout");
    tecla(SDLK_RETURN);
    CHECA(hub.regua == HI_AATRASO && !strcmp(hubTitulo(), "Atraso do áudio"), "OK opens audio ruler");
    tecla(SDLK_RIGHT);
    CHECA(mockAtrasoMs == 50, "preview +50 ms");
    tecla(SDLK_LEFT); tecla(SDLK_LEFT); tecla(SDLK_RETURN);
    CHECA(!hub.regua && mockAtrasoMs == -50 && hub.foco == HI_AATRASO, "OK keeps delay and focus");
    tecla(SDLK_RETURN);
    for (int j = 0; j < 103; j++) tecla(SDLK_RIGHT);
    CHECA(mockAtrasoMs == 5000 && hubRegI() == hubRegN() - 1, "upper bound");
    for (int j = 0; j < 205; j++) tecla(SDLK_LEFT);
    CHECA(mockAtrasoMs == -5000 && !hubRegI(), "lower bound");
    tecla(SDLK_ESCAPE);
    CHECA(mockAtrasoMs == -50 && aberta && !hub.regua, "Back restores exact previous delay");
#ifdef NV_ATRASO_MEM
    CHECA(atrasoIndice() >= 0 && atrasos[atrasoIndice()].ms == -50, "Back restores in-memory delay");
    atrasoCarregar(perfis_ativo());
    CHECA(atrasoIndice() >= 0 && atrasos[atrasoIndice()].ms == -50, "Back restores persisted delay");
#endif
    hubAtivarPt(HI_AATRASO, 0); hubRegClique(1, HI_AATRASO); hubRegClique(0, HI_AATRASO);
    CHECA(mockAtrasoMs == 0 && !hub.regua, "pointer also adjusts and confirms");
#ifdef NV_ATRASO_MEM
    tecla(SDLK_RETURN); tecla(SDLK_RIGHT); tecla(SDLK_ESCAPE);
    CHECA(!mockAtrasoMs && !disco[0] && atrasoIndice() < 0, "Back to zero removes the preview");
#endif
    tecla(SDLK_RETURN); mockAtrasoSup = 0; tecla(SDLK_RIGHT);
    CHECA(!hub.regua && !mockAtrasoMs, "unsupported output closes the ruler safely");
    tecla(SDLK_ESCAPE); mockAtrasoSup = 1;
#ifdef NV_ATRASO_MEM
    testarSaida();
#endif
  }
  osdNovoTeste = velocidadeTeste = mockAtrasoSup = 0;
#ifdef NV_ATRASO_MEM
  mockAtrasoSup = 1;
  faixaTeste = 0;  // donor or unknown track
  atrasoSincronizar(atrasoTitulo);
  passoAtrasoAudio(1);
  CHECA(mockAtrasoMs == 50 && !disco[0], "anonymous adjustment stays local");
  mockAtrasoSup = 0;
  faixas_reiniciar();
  CHECA(mockAtrasoMs == 50, "same title retains anonymous delay before PCM");
  perfilTeste++;
  faixas_reiniciar();
  CHECA(!mockAtrasoMs, "different profile clears anonymous delay");
  perfilTeste--;
  faixas_reiniciar();
  mockAtrasoMs = 100;
  strcpy(tituloTeste.imdb, "tt456");
  faixas_reiniciar();
  CHECA(!mockAtrasoMs, "different title clears anonymous delay");
  mockAtrasoMs = -100;
  tituloTeste.imdb[0] = 0;
  faixas_reiniciar();
  CHECA(!mockAtrasoMs, "missing title clears anonymous delay");
#endif
  OK("new TV audio delay ruler, preview, bounds, undo and output loss");
  /* 0. The setting is off out of the box: the switch is still on the sheet
   * while there are other sources, and OK on it turns the setting on. */
  mockExt = 0;
  totalSources = 1;
  faixas_abrir_em(0);
  quadro();
  CHECA(!focarLinha(FXA_ENTRADA, NULL), "no other source: no row");
  totalSources = 3;
  faixas_abrir_em(0);
  quadro();
  CHECA(viu("Áudio de outra versão"), "the row is drawn with the setting off");
  CHECA(focarLinha(FXA_ENTRADA, NULL), "the row takes the focus with the setting off");
  tecla(SDLK_RETURN);
  CHECA(mockExt == 1, "OK turns the setting on");
  CHECA(exPagAtiva() && exPag == EXP_LISTA, "and opens the other source's page");
  quadro();
  CHECA(viu("Library 1080p PL"), "with its versions");
  while (exPagAtiva()) tecla(SDLK_ESCAPE);
  tecla(SDLK_ESCAPE);
  OK("0. the row is offered with the setting off and OK turns it on");
#endif

  /* 1. The sheet, then the other source's page. */
  faixas_abrir_em(0);
  quadro();
  CHECA(!exPagAtiva(), "the sheet opens on the audio rows");
#if TV_AUDIO
  CHECA(focarLinha(FXA_IDIOMA, "pl"), "the Polish language row (other sources only) is on the sheet");
#else
  CHECA(focarLinha(FXA_ENTRADA, NULL), "the \"From another source\" row is on the sheet");
#endif
  tecla(SDLK_RETURN);
  CHECA(aberta && exPagAtiva() && exPag == EXP_LISTA, "OK on the row opens the other source's page");
  quadro();
  CHECA(viu("Library 1080p PL") && viu("Torrentio 1080p PL") && !viu("Faixas de \xc3\xa1udio"),
        "the island draws the page (corpoExt: the two versions' rows), not the audio rows");
  CHECA(fabsf(pedido.h - alturaExt()) < 0.5f, "the island is sized for the page (alturaExt %.1f, asked %.1f)", alturaExt(), pedido.h);
  OK("1. OK on the row opens the page and the island draws and sizes it");
  /* 1b. The version that is not cached: under the cached one, never under the text floor
   * (DESIGN.md: secondary glass-fg-66, metadata glass-fg-55; the provider's name and the detail). */
  { sources[2].foraCache = 1;
    extMontar(1); quadro();
    int ok = textoDe("Library 1080p PL"), fora = textoDe("Torrentio 1080p PL");
    CHECA(ok > 0 && fora > 0, "both versions are drawn");
    CHECA(textosA[ok] >= .655f && textosA[ok - 1] >= .655f, "cached: label %.2f, detail %.2f", textosA[ok], textosA[ok - 1]);
    CHECA(textosA[fora] >= .545f && textosA[fora - 1] >= .545f, "not cached: label %.2f, detail %.2f", textosA[fora], textosA[fora - 1]);
    CHECA(textosA[fora] < textosA[ok] && textosA[fora - 1] < textosA[ok - 1], "not cached stays under cached");
    sources[2].foraCache = 0;
    extMontar(1); quadro();
    OK("1b. contrast of the rows that are not cached"); }

  /* 2. UP/DOWN reach the page; OK picks the focused version. */
  { int linhas = exLinN, f0 = exFoco;
    CHECA(linhas >= 2, "the page lists the two Polish versions (%d rows)", linhas);
    tecla(SDLK_DOWN);
    CHECA(exPagAtiva() && exFoco == f0 + 1, "DOWN moves the page's focus (%d -> %d), it does not reopen the page", f0, exFoco);
    tecla(SDLK_UP);
    CHECA(exFoco == f0, "UP moves it back");
    tecla(SDLK_DOWN); }
  { const AudioExtCand *c = exCandDaLinha(exFoco);
    const Stream *st = c ? extFonteIdx(c->indice) : NULL;
    char quer[sizeof sources[0].url];
    CHECA(st != NULL, "the focused row is a version of another source");
    snprintf(quer, sizeof quer, "%s", st ? st->url : "(none)");
    lastToast[0] = 0;
    tecla(SDLK_RETURN);
    CHECA(!strcmp(audioext_url(), quer), "OK picks the focused version (audioext has '%s', wanted '%s')", audioext_url(), quer);
    CHECA(!aberta && !exPagAtiva(), "the pick closes the sheet");
    CHECA(strstr(lastToast, "Loading the audio of the other version") != NULL, "the pick says it is loading");
    OK("2. UP/DOWN walk the page and OK hands '%s' to audioext", quer); }
  audioext_tocando_definir(1);

  { int antes = trocasAudio, mem = lembrancasAudio;
    osdNovoTeste = 1; faixas_abrir_em(0);
    tecla(SDLK_RETURN); tecla(SDLK_DOWN); tecla(SDLK_BACKSPACE);
    CHECA(aberta && hub.opcao < 0 && trocasAudio == antes && lembrancasAudio == mem, "Back leaves the other version untouched");
    tecla(SDLK_RIGHT); tecla(SDLK_RETURN);
    CHECA(aberta && escolhidoAudio == 1 && trocasAudio == antes + 1 && lembrancasAudio == mem,
          "the donor track switches without overriding the original file preference");
    tecla(SDLK_ESCAPE); osdNovoTeste = 0;
    OK("2b. the quick audio card preserves external audio and local memory"); }

  /* 3. The sync editor of the audio now playing. */
  faixas_abrir_em(0);
  quadro();
  CHECA(focarLinha(FXA_SINC, NULL), "the Audio sync row is on the sheet while the other audio plays");
  quadro();
  if (!telefoneui_ativo()) {
    /* 3a. Audio sync and Match automatically in the style of the rows around them. */
    const char *nomes[] = { "Audio sync", "Match automatically" };
    for (int j = 0; j < 2; j++) {
      int t = textoDe(nomes[j]);
      if (t < 0) { CHECA(TV_AUDIO && j, "%s is on the sheet", nomes[j]); continue; }
      CHECA(textosF[t] == TXT_VOD_22M || textosF[t] == TXT_VOD_22B, "%s: compact name", nomes[j]);
    }
    CHECA(focoDesenhado.h == AU_FAIXA_H, "the row has the height of the others");
    { int achou = 0;
      for (int j = 0; j < iconesN; j++)
        if (icones[j].w == 24.0f && icones[j].x == focoDesenhado.x + 16.0f &&
            icones[j].y == focoDesenhado.y + (AU_FAIXA_H - 24.0f) * .5f) achou = 1;
      CHECA(achou, "Audio sync: 24 px icon, 16 px from the row's edge"); }
    OK("3a. sync rows in the compact style");
  }
  { int antes = audioext_offset_ms();
    tecla(SDLK_RETURN);
    CHECA(sincEd, "OK on Audio sync opens the editor");
    quadro();
    CHECA(viu("Audio sync") && viu("Offset") && viu("Step") && viu("Reset") && !viu("Faixas de \xc3\xa1udio"),
          "the island draws the sync editor (corpoSinc: Offset, Step, Reset), not the audio rows");
    CHECA(fabsf(pedido.h - alturaSinc()) < 0.5f, "the island is sized for the editor (alturaSinc %.1f, asked %.1f)", alturaSinc(), pedido.h);
    tecla(SDLK_RIGHT); tecla(SDLK_RIGHT);
    CHECA(audioext_offset_ms() == antes + 2 * SED_PASSOS[sincPasso], "RIGHT moves the offset (%d ms)", audioext_offset_ms());
    quadro();
    CHECA(viu("Audio later"), "the editor shows the new offset");
    tecla(SDLK_ESCAPE);
    CHECA(!sincEd && aberta && audioext_offset_ms() == antes, "Back cancels: the offset goes back to %d ms", antes);
    tecla(SDLK_RETURN);
    CHECA(sincEd, "OK opens the editor again");
    tecla(SDLK_LEFT);
    CHECA(audioext_offset_ms() == antes - SED_PASSOS[sincPasso], "LEFT moves the offset back (%d ms)", audioext_offset_ms());
    tecla(SDLK_RETURN);
    CHECA(!sincEd && aberta && audioext_offset_ms() == antes - SED_PASSOS[sincPasso], "OK keeps the new offset");
    quadro();
    CHECA(fabsf(pedido.h - alturaLista(0)) < 0.5f, "the island goes back to the audio rows");
    OK("3. sync editor drawn and sized; LEFT/RIGHT live, Back cancels, OK keeps %d ms", audioext_offset_ms()); }

  { AudioExtDopasuj result = { .automatico = 1, .nkand = 2, .kand_ms = { 300, 700 }, .kand_pct = { 85, 74 } };
    audioext_dopasuj_resultado(1, &result);
    testarEscala(1.0f);
    testarEscala(1.5f * 1.3f); }

  /* 4. Back to this file's own audio. */
  { unsigned pedido0 = audioext_pedido_geracao();
#if TV_AUDIO
    CHECA(focarLinha(FXA_IDIOMA, "en"), "the English row (this file's track) is on the sheet");
    tecla(SDLK_RETURN);
    CHECA(exPagAtiva(), "OK opens the English page");
    quadro();
    CHECA(viu("en"), "the island draws the English page");
    CHECA(exFaixaDaLinha(exFoco) == 0, "the page's first row is this file's English track");
    lastToast[0] = 0;
    tecla(SDLK_RETURN);
    CHECA(escolhidoArquivo == 0, "OK picks the file's own track (%d)", escolhidoArquivo);
#else
    CHECA(focarLinha(FXA_ORIGINAL, NULL), "the \"This file's audio\" row is on the sheet");
    lastToast[0] = 0;
    tecla(SDLK_RETURN);
#endif
    CHECA(strstr(lastToast, "Back to this file's own audio") != NULL, "it says the file's audio comes back");
    CHECA(!audioext_url()[0] && audioext_pedido_geracao() != pedido0,
          "the other source is let go and the player is asked to reopen (url '%s', request %u -> %u)",
          audioext_url(), pedido0, audioext_pedido_geracao());
    CHECA(!aberta && !exPagAtiva() && !sincEd, "the sheet closes clean"); }
  /* The player reopens on the file's own audio (video.c / video_tpk.c). */
  audioext_tocando_definir(0); audioext_carregando_definir(0);
  faixas_abrir_em(0);
  quadro();
  CHECA(!focarLinha(FXA_SINC, NULL), "no Audio sync row once the file's own audio plays again");
  tecla(SDLK_ESCAPE);
  CHECA(!aberta, "Back closes the sheet");
  OK("4. back to the file's own audio, other source cleared");

  /* 5. Back on the page: the audio rows; Back again: the sheet closes. */
  faixas_abrir_em(0);
  quadro();
#if TV_AUDIO
  CHECA(focarLinha(FXA_IDIOMA, "pl"), "the Polish row again");
#else
  CHECA(focarLinha(FXA_ENTRADA, NULL), "the \"From another source\" row again");
#endif
  { int linha = foco[0];
    tecla(SDLK_RETURN);
    CHECA(exPagAtiva(), "the page opens again");
    tecla(SDLK_ESCAPE);
    CHECA(aberta && !exPagAtiva() && foco[0] == linha, "Back returns to the audio rows, on the same row (%d, was %d)", foco[0], linha);
    quadro();
    CHECA(fabsf(pedido.h - alturaLista(0)) < 0.5f, "the island is the audio rows again");
    tecla(SDLK_ESCAPE);
    CHECA(!aberta, "Back again closes the sheet"); }
  OK("5. Back leaves the page for the audio rows, Back again closes");

  /* 6. Hold OK on a version: its tracks; the held OK's repeats pick nothing. */
  audioext_limpar();
  audioext_definir_sonda(sondaFalsa);
  { unsigned pedido0;
    char quer[sizeof sources[0].url];
    CHECA(abrirPagina(), "the other source's page, on a version");
    { const Stream *st = extFonteIdx(exCandDaLinha(exFoco)->indice);
      snprintf(quer, sizeof quer, "%s", st ? st->url : "(none)"); }
    CHECA(segurarOk(), "holding OK past the threshold opens the version's tracks (EXP_FAIXAS)");
    CHECA(esperarFaixas(), "the tracks are read while OK is still held (%d)", exFxN);
    CHECA(exFxFoco == 0, "the tracks page opens on the first track");
    pedido0 = audioext_pedido_geracao();
    repetirOk(6);
    CHECA(aberta && exPag == EXP_FAIXAS && !audioext_url()[0] && audioext_pedido_geracao() == pedido0,
          "the held OK's repeats pick nothing (open %d, page %d, url '%s')", aberta, exPag, audioext_url());
    OK("6a. hold OK -> tracks read -> KEYDOWN repeats: still on the tracks, nothing picked");
    evento(SDL_KEYUP, SDLK_RETURN, 0);
    CHECA(aberta && exPag == EXP_FAIXAS && !audioext_url()[0], "letting OK go picks nothing either");
    tecla(SDLK_DOWN);
    CHECA(exFxFoco == 1, "DOWN moves to the second track");
    tecla(SDLK_RETURN);
    CHECA(!aberta && !exPagAtiva() && !strcmp(audioext_url(), quer) && audioext_faixa() == 2,
          "after the KEYUP a fresh OK picks the focused track (url '%s', wanted '%s')", audioext_url(), quer);
    OK("6b. KEYUP, then a fresh OK picks the focused track and closes"); }

  /* 6c. Back while OK is held: the repeats pick nothing on the list either; after the KEYUP OK works. */
  audioext_limpar();
  { char quer[sizeof sources[0].url];
    CHECA(abrirPagina(), "the page again");
    { const Stream *st = extFonteIdx(exCandDaLinha(exFoco)->indice);
      snprintf(quer, sizeof quer, "%s", st ? st->url : "(none)"); }
    CHECA(segurarOk() && esperarFaixas(), "held: the tracks again");
    tecla(SDLK_ESCAPE);
    CHECA(aberta && exPag == EXP_LISTA, "Back (OK still held): the versions list");
    repetirOk(4);
    CHECA(aberta && exPag == EXP_LISTA && !audioext_url()[0], "the held OK's repeats pick no version on the list");
    evento(SDL_KEYUP, SDLK_RETURN, 0);
    tecla(SDLK_RETURN);
    CHECA(!aberta && !strcmp(audioext_url(), quer), "after the KEYUP a fresh OK on the list picks the version ('%s')", audioext_url());
    OK("6c. Back with OK held: repeats ignored, KEYUP releases, fresh OK picks"); }

  /* 6d. The sheet closed and reopened before the KEYUP: nothing stays latched. */
  audioext_limpar();
  CHECA(abrirPagina(), "the page again");
  CHECA(segurarOk() && esperarFaixas(), "held: the tracks again");
  tecla(SDLK_ESCAPE); tecla(SDLK_ESCAPE); tecla(SDLK_ESCAPE);
  CHECA(!aberta, "Back, Back, Back (OK still held): the sheet closes");
  CHECA(abrirPagina(), "reopened without the KEYUP: OK opens the page (not swallowed)");
  tecla(SDLK_RETURN);
  CHECA(!aberta && audioext_url()[0], "and a fresh OK picks the version ('%s')", audioext_url());
  OK("6d. closed and reopened before the KEYUP: OK works at once");
  audioext_limpar();
  CHECA(focarEntrada(), "focus the entry row");
  evento(SDL_KEYDOWN, SDLK_RETURN, 0);
  repetirOk(3);
  CHECA(aberta && exPag == EXP_LISTA && !audioext_url()[0], "opening OK repeats must not pick the first version");
  evento(SDL_KEYDOWN, SDLK_DOWN, 1);
  evento(SDL_KEYUP, SDLK_RETURN, 0);
  CHECA(aberta && exFoco == 1 && !audioext_url()[0], "directional repeat moves focus and OK release picks nothing");
  tecla(SDLK_RETURN);
  CHECA(!aberta && !strcmp(audioext_url(), sources[2].url), "fresh OK picks version 2");
  OK("7. opening OK repeats ignored, repeated DOWN, release and new OK");

  audioext_limpar();
  CHECA(abrirPagina(), "open versions for mouse");
  quadro();
  float segunda = focoDesenhado.y + IL_LN_H + IL_LN_VAO + IL_LN_H * 0.5f;
  pressionar(CORPO_Y + 10);
  evento(SDL_KEYUP, SDLK_RETURN, 0);
  CHECA(aberta && exPag == EXP_LISTA && !audioext_url()[0], "clicking blank space must not pick a version");
  audioext_limpar();
  CHECA(abrirPagina(), "open versions on row 1");
  quadro();
  pressionar(segunda);
  evento(SDL_KEYUP, SDLK_RETURN, 0);
  CHECA(!aberta && !strcmp(audioext_url(), sources[2].url), "clicking version 2 picks it (got '%s')", audioext_url());
  audioext_limpar();
  CHECA(abrirPagina(), "open versions for mouse hold");
  quadro();
  pressionar(segunda);
  for (int i = 0; i < 200 && exPag == EXP_LISTA; i++) quadro();
  evento(SDL_KEYUP, SDLK_RETURN, 0);
  CHECA(exPag == EXP_FAIXAS && esperarFaixas() && exFxCand.indice == 2, "hold on version 2 probes its tracks");
  quadro();
  pressionar(focoDesenhado.y + IL_LN_H + IL_LN_VAO + IL_LN_H * 0.5f);
  evento(SDL_KEYUP, SDLK_RETURN, 0);
  CHECA(!aberta && !strcmp(audioext_url(), sources[2].url) && audioext_faixa() == 2,
        "clicking track 2 picks stream 2 of version 2 (got '%s', stream %d)", audioext_url(), audioext_faixa());
  OK("8. blank click, click version 2, hold version 2, click track 2");
  audioext_definir_sonda(NULL);

  audioext_limpar();
  /* P4c: the switch opens a picker. Back and key repeats never change audio. */
  audioext_tocando_definir(0);
  faixas_abrir_em(0);
  quadro();
  CHECA(focarLinha(FXA_ENTRADA, NULL) && chaveAudio == 0, "external audio starts off");
  quadro();
  CHECA(pedido.w == 640 && viu("Áudio de outra versão") && trilho.w == 56 && indicador.x == trilho.x + 4,
        "P4c off switch is drawn on the left in the 640px sheet");
  evento(SDL_KEYDOWN, SDLK_RETURN, 1);
  CHECA(!exPagAtiva(), "OK repeat is ignored on switch");
  tecla(SDLK_RETURN);
  CHECA(exPagAtiva(), "switch opens the source list");
#if TV_AUDIO
  CHECA(exTodasVersoes && exNF == 0 && exNV == 2, "only external versions in switch picker");
#endif
  tecla(SDLK_ESCAPE);
  CHECA(!audioext_url()[0] && tipoLinha(foco[0],NULL) == FXA_ENTRADA, "Back leaves switch off and focused");
  tecla(SDLK_RETURN); tecla(SDLK_RETURN);
  CHECA(audioext_url()[0] && !exPagAtiva(), "confirmed version reaches audio engine");
#if TV_AUDIO
  CHECA(aberta, "the TV returns to the switch after confirmation");
#else
  faixas_abrir_em(0);
#endif
  audioext_carregando_definir(1);
  moverChaves(.016f);
  CHECA(chaveAudio > 0 && chaveAudio < 1, "switch moves during loading");
  anim_politica_reduzida = 1;
  moverChaves(.016f);
  CHECA(chaveAudio == 1, "reduced motion jumps to the end");
  anim_politica_reduzida = 0;
  audioext_tocando_definir(1);
  CHECA(focarLinha(FXA_ENTRADA, NULL), "source row available when on");
  tecla(SDLK_RETURN); tecla(SDLK_ESCAPE);
  CHECA(audioext_url()[0], "cancel source change keeps playing");
#if TV_AUDIO
  CHECA(tipoLinha(foco[0], NULL) == FXA_ENTRADA, "Back restores the source row");
  tecla(SDLK_RETURN); tecla(SDLK_DOWN); tecla(SDLK_RETURN);
  CHECA(aberta && !exPagAtiva() && tipoLinha(foco[0], NULL) == FXA_ORIGINAL,
        "confirming a replacement returns focus to the switch");
#endif
  CHECA(focarLinha(FXA_ORIGINAL, NULL), "on switch can restore original");
  quadro();
  CHECA(trilho.w == 56 && indicador.x == trilho.x + 29, "P4c indicator moved 25px");
#if !TV_AUDIO
  /* Bug #1 & #2: no duplicate section title and desktop row order matches TV. */
  { int dup = 0;
    for (int j = 0; j < textosN; j++)
      if (!strcmp(textos[j], "Áudio de outra versão")) dup++;
    CHECA(dup == 1 && viu("Mais"), "desktop draws 'Mais' section and never duplicates switch title (%d)", dup);
    int base = video_n_audio();
    CHECA(tipoLinha(base + 0, NULL) == FXA_ORIGINAL &&
          tipoLinha(base + 1, NULL) == FXA_ENTRADA &&
          tipoLinha(base + 2, NULL) == FXA_SINC &&
          tipoLinha(base + 3, NULL) == FXA_DOPASUJ,
          "desktop external row order is switch -> source -> sync -> auto-match"); }
#endif
  /* Bug #6: direct click/touch activation callback is registered on external row. */
  { int temAtivar = 0;
    for (int j = 0; j < nAlvos; j++)
      if (alvos[j].ativar == ponteiroExtAcao) { temAtivar = 1; break; }
    CHECA(temAtivar, "external audio switch registers direct click/touch activation"); }
  evento(SDL_KEYDOWN, SDLK_RETURN, 1);
  CHECA(audioext_url()[0], "repeat cannot turn off the switch");
  tecla(SDLK_RETURN);
  CHECA(!audioext_url()[0], "OK restores original");
#if TV_AUDIO
  /* Bug #4: TV keeps sheet open on off switch so chaveAudio animates 1 -> 0. */
  CHECA(aberta && tipoLinha(foco[0], NULL) == FXA_ENTRADA,
        "TV keeps sheet open on off switch after restoring original");
  moverChaves(.016f);
  CHECA(chaveAudio > 0 && chaveAudio < 1, "TV off switch springs smoothly 1 -> 0");
  anim_politica_reduzida = 1;
  moverChaves(.016f);
  CHECA(chaveAudio == 0, "reduced motion finishes 1 -> 0 on first frame");
  anim_politica_reduzida = 0;
  aberta = 0;
#else
  CHECA(!aberta, "desktop closes sheet after restoring original");
#endif
  OK("9. external audio switch, cancel, motion, order, no-dup section and restore");

  /* 9b. F11-12: main audio delay (+-50 ms live) under Som (below Faixas de audio) and homonymous track disambiguation. */
  audioext_tocando_definir(0); audioext_carregando_definir(0);
  mockAtrasoSup = 1; mockAtrasoMs = 0;
  faixas_abrir_em(0);
  quadro();
  CHECA(viu("Faixas de áudio") && viu("Atraso do áudio") && viu("0 ms") && viu("Legendas"),
        "P4c sections Faixas -> Som (Atraso) -> Mais (Legendas) visible");
  /* Walk down from track list into Som -> Atraso do audio. */
  for (int g = 0; g < 20 && !atrasoFoco; g++) tecla(SDLK_DOWN);
  CHECA(atrasoFoco == 1, "DOWN from track list enters Som and focuses main audio delay");
  tecla(SDLK_RIGHT);
  CHECA(video_audio_atraso_obter() == 50, "RIGHT steps main audio delay +50 ms");
  tecla(SDLK_RIGHT);
  quadro();
  CHECA(video_audio_atraso_obter() == 100 && viu("+100 ms"), "second RIGHT reaches +100 ms");
  tecla(SDLK_LEFT); tecla(SDLK_LEFT); tecla(SDLK_LEFT);
  quadro();
  CHECA(video_audio_atraso_obter() == -50 && viu("-50 ms"), "LEFT reaches -50 ms");
  tecla(SDLK_DOWN);
  CHECA(atrasoFoco == 0, "DOWN moves from main audio delay into Mais section");
  tecla(SDLK_UP);
  CHECA(atrasoFoco == 1, "UP returns from Mais to main audio delay");
  tecla(SDLK_UP);
  CHECA(atrasoFoco == 0, "UP from main audio delay returns to track list");
  mockAtrasoSup = 0; mockAtrasoMs = 0;
  faixas_abrir_em(0);
  quadro();
  CHECA(!viu("Atraso do áudio"), "main audio delay row hidden when unsupported");
#if !TV_AUDIO
  /* Homonymous audio tracks get "Faixa 1" / "Faixa 2" while unique language stays clean. */
  { VideoFaixa sal[8]; int salN = arqN_;
    memcpy(sal, arqF_, sizeof sal);
    arqN_ = 3;
    memset(arqF_, 0, sizeof arqF_);
    snprintf(arqF_[0].idioma, sizeof arqF_[0].idioma, "en");
    snprintf(arqF_[0].rotulo, sizeof arqF_[0].rotulo, "Inglês \xc2\xb7 Atmos 5.1");
    snprintf(arqF_[1].idioma, sizeof arqF_[1].idioma, "en");
    snprintf(arqF_[1].rotulo, sizeof arqF_[1].rotulo, "Inglês \xc2\xb7 Estéreo AAC");
    snprintf(arqF_[2].idioma, sizeof arqF_[2].idioma, "pt");
    snprintf(arqF_[2].rotulo, sizeof arqF_[2].rotulo, "Português \xc2\xb7 5.1");
    viuIconeVolOk = viuIconeVolRuim = 0;
    faixas_abrir_em(0);
    quadro();
    CHECA(viuIconeVolOk && !viuIconeVolRuim, "P4c volume row uses aj_volume-2 icon (never pl_volume-2)");
    CHECA(viu("Inglês \xc2\xb7 Faixa 1") && viu("Inglês \xc2\xb7 Faixa 2") && viu("Português") && !viu("Português \xc2\xb7 Faixa"),
          "homonymous tracks disambiguated with Faixa 1/Faixa 2 only when duplicated");
    memcpy(arqF_, sal, sizeof sal); arqN_ = salN; }
#endif
#ifdef NV_TOUCH_UI
  /* 9c. Codex P2-2: mobile touch scroll reaches tracks beyond the 4 visible rows. */
  { VideoFaixa sal[8]; int salN = arqN_;
    memcpy(sal, arqF_, sizeof sal);
    arqN_ = 6;
    memset(arqF_, 0, sizeof arqF_);
    for (int t = 0; t < 6; t++) {
      snprintf(arqF_[t].idioma, sizeof arqF_[t].idioma, "t%d", t + 1);
      snprintf(arqF_[t].rotulo, sizeof arqF_[t].rotulo, "Trilha %d", t + 1);
    }
    mockMobile = 1;
    rolagemReg = NULL;
    memset(faixaAlvoVisto, 0, sizeof faixaAlvoVisto);
    faixas_abrir_em(0);
    quadro();
    CHECA(rolagemReg == toqueAudioRolar, "touch audio sheet registers toqueAudioRolar via ponteiro_rolagem");
    CHECA(faixaAlvoVisto[0] && faixaAlvoVisto[3] && !faixaAlvoVisto[5],
          "initial mobile view shows first 4 tracks via ponteiro_alvo_faixa");
    { PonteiroRolagem ev = {0};
      ev.fase = PONT_ROL_INICIO; ev.eixoY = 1;
      ev.x = toqueAudio.regiao.x + 20.0f; ev.y = toqueAudio.regiao.y + 20.0f;
      CHECA(rolagemReg(&ev) == 1, "touch scroll gesture starts inside audio track list");
      ev.fase = PONT_ROL_MOVER; ev.delta = -240.0f;
      CHECA(rolagemReg(&ev) == 1, "touch scroll gesture moves toqueAudioOffset");
      ev.fase = PONT_ROL_FIM; ev.delta = 0.0f;
      rolagemReg(&ev); }
    memset(faixaAlvoVisto, 0, sizeof faixaAlvoVisto);
    quadro();
    CHECA(faixaAlvoVisto[4] && faixaAlvoVisto[5],
          "touch scroll reaches audio tracks 5 and 6 beyond the 4-row window");
    mockMobile = 0;
    memcpy(arqF_, sal, sizeof sal); arqN_ = salN;
    OK("9c. Codex P2-2 mobile touch scroll reaches > 4 audio tracks"); }
#endif
  OK("9b. F11-12 main audio delay and homonymous track disambiguation");
  audioext_tocando_definir(0);
  faixas_abrir_em(1);
  faixas_aba_estilo(1);
  for (int j = 0; j < 3; j++) {
    escala = 1 + .25f * j;
    foco[FX_COL_ESTILO] = 0;
    quadro();
    CHECA(pedido.w == NV_TELA_W - 144 && CORPO_Y + pedido.h < NV_TELA_H - 160,
          "style sheet leaves space for preview at %.2f", escala);
    if (j == 0 && !telefoneui_ativo()) {
      CHECA(pedido.w == 1776 && pedido.h + 64 == 410 && pedido.topoPersonalizado == 44 && pedido.semDivisor,
            "P4b TV sheet %.1fx%.1f at %.1f", pedido.w, pedido.h + 64, pedido.topoPersonalizado);
      CHECA(focoDesenhado.x == 132 && focoDesenhado.y == CORPO_Y + 27 && focoDesenhado.w == 410 && focoDesenhado.h == 70,
            "P4b TV first cell %.1fx%.1f at %.1f, %.1f", focoDesenhado.w, focoDesenhado.h, focoDesenhado.x, focoDesenhado.y);
    }
    float inicio = focoDesenhado.x;
    tecla(SDLK_RIGHT); tecla(SDLK_RIGHT); quadro();
    CHECA(estId(foco[FX_COL_ESTILO]) == 8 && focoDesenhado.x > inicio && trilho.w == 56,
          "bold is the third cell with a switch");
    tecla(SDLK_DOWN); tecla(SDLK_DOWN); quadro();
    CHECA(estId(foco[FX_COL_ESTILO]) == 5 && focoDesenhado.y + focoDesenhado.h <= CORPO_Y + pedido.h,
          "position stays inside the sheet");
  }
  OK("10. style sheet geometry and D-pad at 100, 125 and 150 percent");
#if TV_AUDIO
  { GfxRect r = { 0, 0, ETV_W, 680 };
    fontesImportadas = 20; anim_dt_quadro = 1.f / 60; anim_quadro_id++;
    ctlSub = 12; etvAbriu(EST_FONTE); etvLista(EST_FONTE, r, 1, 0);
    CHECA(etv.rol.pos == 7 && !etv.rol.vel, "font picker opens centered on the current font");
    nAlvos = 0; ctlSub = 16; anim_quadro_id++; etvLista(EST_FONTE, r, 1, 1);
    CHECA(etv.rol.pos > 7 && etv.rol.pos < 8 && etv.rol.vel > 0, "scroll starts in place");
    CHECA(nAlvos == ETV_LIN_MAX + 1 && alvos[0].y == 14 && alvos[nAlvos - 1].y + alvos[nAlvos - 1].h == 14 + ETV_LIN_MAX * ETV_LIN_H,
          "pointer hits stay inside the partially visible font rows");
    ctlSub = 7; anim_quadro_id++; etvLista(EST_FONTE, r, 1, 0);
    CHECA(etv.rol.vel < 0 && etv.rol.pos > 6, "reversal changes direction without a jump");
    anim_politica_reduzida = 1; ctlSub = etvListaN(EST_FONTE) - 1;
    anim_quadro_id++; etvLista(EST_FONTE, r, 1, 0);
    CHECA(etv.rol.pos + ETV_LIN_MAX == ctlSub + 1 && !etv.rol.vel, "last font visible on the first reduced frame");
    OK("10b. imported font list scroll and reduced motion"); }
  { GfxRect r = { 0, 0, ETV_W, 284 };
    player_leg_estilo()->tamanho = 120;
    player_leg_estilo()->atrasoMs = 0;
    for (int i = 0; i <= 7; i += 7) {
      estAbrir(i); nAlvos = 0; etvRegua(i, r, 1, 1);
      int valor = estLer(i);
      CHECA(nAlvos == 3, "both chevrons and ruler have pointer targets");
      for (int j = 0; j < 2; j++) {
        PonteiroAlvo p = alvos[j];
        CHECA(p.ativar == etvReguaClique && p.x + p.w / 2 == ETV_W / 2 + 160 * (2 * j - 1) &&
              p.y + p.h / 2 == 46, "subtitle chevron and hit area match");
        if (p.ativar) p.ativar(p.a, p.b);
        CHECA(estLer(i) == (j ? valor : valor - EST_SL[i].toque), "one step per pointer click");
      }
      ctl = -1;
      etvReguaClique(1, i);
      CHECA(estLer(i) == valor, "ignore pointer after closing a ruler");
    }
    OK("10c. subtitle size and delay respond to both arrows"); }
#endif
  if (!falhas) printf("faixas_audioext_tv [" VARIANTE "]: all checks passed\n");
  return falhas != 0;
}
