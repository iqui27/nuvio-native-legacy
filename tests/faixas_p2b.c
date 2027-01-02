/* Focused P2B unit/regression test over REAL src/faixas.c (-DNV_WEBOS -DNV_SHOT_HOOKS)
 * + REAL src/audioext.c + REAL src/audioextlista.c:
 *  - #12: Scan again picker scrollbar & scrolling window (12 remux tracks, Cancel hint)
 *  - #20: extCorte + extMontar re-sort on audioext_versoes_geracao + "Another cut (−50 min)"
 *  - #21: sincZerarAlvo resets to last match on another cut, 0 ms on same cut
 *  - #24: OK on SED_SCAN stops active scan with toast; scanTecla restarts scan while scanning
 */
#include <SDL2/SDL.h>
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "audioext.h"
#include "audioextlista.h"
#include "streams.h"
#ifdef __APPLE__
#include "gl_compat.h"  /* Mac headers before the test selects the webOS implementation. */
#endif
#undef __APPLE__
void ajustes_modo_noite_definir(int nivel);
#include "../src/faixas.c"

static Stream sources[4];
static int totalSources = 3, curSource = 0;
static const char *curVideoUrl = "https://m/extended.mkv";
static Uint32 fakeTicks = 1000;
static char lastToast[256];
static int toastCount;
static char drawnTexts[128][128];
static int drawnTextN;
static GfxRect gfxCorRects[64];
static float gfxCorAlphas[64];
static int gfxCorN;
static char lastHintRt[4][64];
static int lastHintN;
static int chevronCount;

Uint32 SDL_GetTicks(void) { return fakeTicks; }
const char *i18n(const char *s) { return s; }
int perfis_ativo(void) { return 0; }
char *dados_ler(const char *nome) { (void)nome; return NULL; }
int ajustes_audio_externo(void) { return 1; }
int ajustes_audio_externo_avisar_grande(void) { return 0; }
int ajustes_audio_externo_ocultar_fora_cache(void) { return 0; }
int ajustes_audio_externo_ocultar_copias(void) { return 1; }
int ajustes_audio_externo_ordem_addon(void) { return 0; }
int ajustes_dts_desligado(void) { return 0; }
int ajustes_dts_ac3(void) { return 1; }
int ajustes_idioma(void) { return 0; }
void ajustes_acento(float *r, float *g, float *b) { *r = 0.2f; *g = 0.6f; *b = 1.0f; }
void ajustes_modo_noite_definir(int n) { (void)n; }
int doa_disponivel(void) { return 1; }
int doa_faixas_arquivo(DoaRendicao *out, int max) { (void)out; (void)max; return 0; }
const char *ling_audio(void) { return "pl"; }
const char *ling_audio2(void) { return "en"; }
const char *ling_nome(const char *c) { return c && c[0] ? c : "Unknown"; }
const char *ling_selo(const char *c) { return c && c[0] ? c : ""; }
int ling_casa(const char *a, const char *b) { return a && b && !strcasecmp(a, b); }
const char *player_id_canal(void) { return ""; }
void player_toast(const char *t, unsigned ms) {
  (void)ms; snprintf(lastToast, sizeof lastToast, "%s", t ? t : ""); toastCount++;
}
void player_toast_ex(const char *t, unsigned ms, const char *ic, int am) {
  (void)ic; (void)am; player_toast(t, ms);
}
const char *video_url_atual(void) { return curVideoUrl; }
int video_tv_dts(void) { return 0; }
int video_tpk_queimada(void) { return -1; }
int video_tpk_doador_na_queima(void) { return 0; }
int video_audio_arquivo(VideoFaixa *out, int max) { (void)out; (void)max; return 0; }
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
  e->canais = s->emCache ? 6 : 2;
  e->cache = s->emCache ? 1 : -1;
  e->nIdiomas = 1;
  snprintf(e->idiomas[0], sizeof e->idiomas[0], "%.7s", s->provedor);
}
void stream_audioext_versao(const Stream *s, char *out, unsigned n) { snprintf(out, n, "%s", s->rotulo); }
void plrui_decimal(char *s) { (void)s; }
void plrui_material(GfxRect r, float raio, int modoMat, float a) { (void)r; (void)raio; (void)modoMat; (void)a; }
void plrui_linha_foco(GfxRect r, float raio, float a) { (void)r; (void)raio; (void)a; }
void plrui_linha_foco_aro(GfxRect r, float raio, float a) { (void)r; (void)raio; (void)a; }
float plrui_dicas(const char *const *k, const char *const *rt, int n, float x, float y, int dir, float a) {
  (void)k; (void)x; (void)y; (void)dir; (void)a;
  lastHintN = n < 4 ? n : 4;
  for (int i = 0; i < lastHintN; i++) snprintf(lastHintRt[i], sizeof lastHintRt[i], "%s", rt[i] ? rt[i] : "");
  return 0.0f;
}
float gfx_escala_ui(void) { return 1.0f; }
void gfx_cor(GfxRect r, float raio, float cr, float cg, float cb, float a) {
  (void)raio; (void)cr; (void)cg; (void)cb;
  if (gfxCorN < 64) { gfxCorRects[gfxCorN] = r; gfxCorAlphas[gfxCorN] = a; gfxCorN++; }
}
void gfx_icone(GfxRect r, const char *nome, float cr, float cg, float cb, float a) {
  (void)r; (void)cr; (void)cg; (void)cb; (void)a;
  if (nome && a > 0.0f && !strcmp(nome, "pl_chevron-right")) chevronCount++;
}
TxtLinha txt_linha(TxtEstilo fonte, const char *t, int r, int g, int b, int a) {
  (void)fonte; (void)r; (void)g; (void)b; (void)a;
  if (drawnTextN < 128 && t) snprintf(drawnTexts[drawnTextN++], sizeof drawnTexts[0], "%s", t);
  TxtLinha l = { 0 }; l.w = t ? (int)strlen(t) * 10 : 0; l.h = 24; return l;
}
TxtLinha txt_linha_corta(TxtEstilo fonte, const char *t, int r, int g, int b, int a, float maxW) {
  (void)maxW; return txt_linha(fonte, t, r, g, b, a);
}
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
void txt_desenhar_alpha(TxtLinha l, float x, float y, float a) { (void)l; (void)x; (void)y; (void)a; }

static void reset_draw(void) { drawnTextN = 0; gfxCorN = 0; lastHintN = 0; chevronCount = 0; }
static int saw_text(const char *sub) {
  for (int i = 0; i < drawnTextN; i++) if (strstr(drawnTexts[i], sub)) return 1;
  return 0;
}

static void mk_src(int i, const char *url, const char *rotulo, int codec, int cached) {
  memset(&sources[i], 0, sizeof sources[i]);
  snprintf(sources[i].url, sizeof sources[i].url, "%s", url);
  snprintf(sources[i].rotulo, sizeof sources[i].rotulo, "%s", rotulo);
  snprintf(sources[i].provedor, sizeof sources[i].provedor, "pl");
  sources[i].altura = codec;
  sources[i].emCache = cached;
}

int main(void) {
  /* --- #20: extCorte + extMontar re-sort on audioext_versoes_geracao + "Another cut (−50 min)" --- */
  mk_src(0, "https://m/extended.mkv", "Picture", AEXT_DDP, 1);
  mk_src(1, "https://v/library.mkv", "Library 1080p", AEXT_DDP, 1);     /* cached 5.1, theatrical (-50 min) */
  mk_src(2, "https://v/torrentio.mkv", "Torrentio 1080p", AEXT_AAC, 0); /* uncached 2.0, extended (same cut) */
  audioext_alvo("tt0120737");
  audioext_inicio_reproducao(curVideoUrl);
  extMontar(1);
  /* Before measuring cuts, cached 5.1 Library sits above uncached 2.0 Torrentio. */
  assert(extAllN == 2 && extAll[0].indice == 1 && extAll[1].indice == 2);

  /* Measure Library as -2998 s (another cut) and Torrentio as 0 s (same cut). */
  audioext_escolher("https://v/library.mkv", "", "Library 1080p", "pl");
  audioext_tocando_definir(1);
  audioext_diferenca(-2998, 0);
  audioext_escolher("https://v/torrentio.mkv", "", "Torrentio 1080p", "pl");
  audioext_tocando_definir(1);
  audioext_diferenca(0, 0);
  /* Advance ticks past 400 ms throttle and call extMontar(0): must re-sort automatically via audioext_versoes_geracao()! */
  fakeTicks += 500;
  extMontar(0);
  assert(extAllN == 2 && extAll[0].indice == 2 && extAll[1].indice == 1);
  { char sub[256]; int dim = 0;
    extDetalhes(1, "pl", sub, sizeof sub, &dim);
    assert(strstr(sub, "Another cut (\xe2\x88\x92""50 min)") != NULL);
    extDetalhes(2, "pl", sub, sizeof sub, &dim);
    assert(strstr(sub, "Another cut") == NULL); }
  puts("ok    #20 extCorte, extMontar re-sort on versoes_geracao, and Another cut (-50 min) label");

  /* --- #21: sincZerarAlvo resets to last match on another cut, 0 ms on same cut --- */
  audioext_escolher("https://v/library.mkv", "", "Library 1080p", "pl");
  audioext_tocando_definir(1);
  audioext_diferenca(-2998, 0);
  { AudioExtDopasuj r; memset(&r, 0, sizeof r); r.ms = 632234; r.automatico = 1;
    audioext_dopasuj_resultado(1, &r); }
  assert(audioext_offset_ms() == 632234);
  audioext_offset_definir(632500);
  sincAbrir();
  { int tipo[SED_MAXL], arg[SED_MAXL], n = sincLinhas(tipo, arg), idxZ = -1;
    for (int i = 0; i < n; i++) if (tipo[i] == SED_ZERAR) idxZ = i;
    assert(idxZ >= 0 && sincZerarAlvo() == 632234);
    reset_draw();
    corpoSinc((GfxRect){ 0, 0, 900, 620 }, 1.0f);
    assert(saw_text("10 min 32.234 s"));   /* Reset row displays last match target */
    sincFoco = idxZ;
    sincTecla(SDLK_RETURN, 0);
    assert(audioext_offset_ms() == 632234); }
  /* Same cut (0 s): Reset goes back to 0 ms. */
  audioext_diferenca(0, 0);
  assert(sincZerarAlvo() == 0);
  { int tipo[SED_MAXL], arg[SED_MAXL], n = sincLinhas(tipo, arg), idxZ = -1;
    for (int i = 0; i < n; i++) if (tipo[i] == SED_ZERAR) idxZ = i;
    sincFoco = idxZ;
    sincTecla(SDLK_RETURN, 0);
    assert(audioext_offset_ms() == 0); }
  puts("ok    #21 sincZerarAlvo resets to last automatic match on another cut and 0 ms on same cut");

  /* --- #24: stopping an active scan via SED_SCAN and restarting via scanTecla --- */
  audioext_offset_definir(632241);
  audioext_dopasuj_pedir();
  assert(audioext_dopasuj_ativo() && audioext_dopasuj_pedido_consumir());
  { int tipo[SED_MAXL], arg[SED_MAXL], n = sincLinhas(tipo, arg), idxS = -1;
    for (int i = 0; i < n; i++) if (tipo[i] == SED_SCAN) idxS = i;
    assert(idxS >= 0);
    sincFoco = idxS;
    reset_draw();
    corpoSinc((GfxRect){ 0, 0, 900, 620 }, 1.0f);
    assert(saw_text("Escaneando\xe2\x80\xa6 OK para parar"));
    assert(chevronCount == 0);   /* pagina == 0 while scanning */
    toastCount = 0; lastToast[0] = 0;
    sincTecla(SDLK_RETURN, 0);
    assert(!audioext_dopasuj_ativo());
    assert(audioext_dopasuj_parar_consumir() == 1);
    assert(audioext_offset_ms() == 632241);
    assert(toastCount == 1 && !strcmp(lastToast, "Escaneamento parado: o deslocamento atual fica"));
    reset_draw();
    corpoSinc((GfxRect){ 0, 0, 900, 620 }, 1.0f);
    assert(chevronCount == 1); } /* pagina == 1 once stopped */
  /* scanTecla while scanning: stops current scan and starts new one. */
  audioext_dopasuj_pedir(); (void)audioext_dopasuj_pedido_consumir();
  assert(audioext_dopasuj_ativo());
  { DoaRendicao tr[2]; memset(tr, 0, sizeof tr);
    strcpy(tr[0].lingua, "en"); strcpy(tr[0].codec, "ac3"); tr[0].canais = 6;
    faixas_shot_scan(tr, 1);
    scanTecla(SDLK_DOWN);
    scanTecla(SDLK_RETURN);
    assert(audioext_dopasuj_parar_consumir() == 1);
    assert(audioext_dopasuj_pedido_consumir() == 1);
    assert(audioext_dopasuj_ativo() == 1);
    audioext_dopasuj_parar(); (void)audioext_dopasuj_parar_consumir(); }
  puts("ok    #24 SED_SCAN stops active scan with toast and scanTecla restarts cleanly");

  /* --- #12: Scan again picker scrolls with 12 remux tracks, draws scrollbar, Cancel hint --- */
  { DoaRendicao fx[12];
    memset(fx, 0, sizeof fx);
    for (int i = 0; i < 12; i++) {
      snprintf(fx[i].lingua, sizeof fx[i].lingua, "l%02d", i);
      strcpy(fx[i].codec, "dts"); fx[i].canais = 6; fx[i].si = i + 1;
    }
    sincAbrir();
    faixas_shot_scan(fx, 12);
    assert(scanPag == 1 && scanN == 12 && scanRol == 0);
    GfxRect card = { 100, 100, 900, 560 };
    reset_draw();
    corpoSinc(card, 1.0f);
    assert(gfxCorN == 2);                                /* scrollbar track + thumb */
    assert(fabsf(gfxCorAlphas[0] - 0.10f) < 0.01f && fabsf(gfxCorAlphas[1] - 0.55f) < 0.01f);
    float thumbY0 = gfxCorRects[1].y;
    assert(lastHintN == 2 && !strcmp(lastHintRt[0], "Scan again") && !strcmp(lastHintRt[1], "Cancel"));
    for (int i = 0; i < 11; i++) scanTecla(SDLK_DOWN);
    assert(scanFoco == 11);
    reset_draw();
    corpoSinc(card, 1.0f);
    assert(scanRol > 0 && scanFoco >= scanRol);
    assert(gfxCorN == 2 && gfxCorRects[1].y > thumbY0);  /* scrollbar thumb moved down */
    /* Window stays strictly inside card topo..base. */
    float topo = card.y + IL_PAD_Y + IL_TIT_H + 6.0f;
    float base = card.y + card.h - IL_PAD_Y - IL_PE_H - 8.0f;
    assert(gfxCorRects[0].y >= topo && gfxCorRects[0].y + gfxCorRects[0].h <= base);
    scanTecla(SDLK_ESCAPE);
    assert(scanPag == 0); }
  puts("ok    #12 Scan again picker window clamping, scrolling, scrollbar and Cancel footer");

  audioext_limpar();
  puts("faixas_p2b: all checks passed");
  return 0;
}
