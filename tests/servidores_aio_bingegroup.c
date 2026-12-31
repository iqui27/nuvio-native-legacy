// Regression fixture: AIOStreams bingeGroup preserves server origin, method,
// button isolation (Jellyfin vs Emby), automatic DirectPlay preference over
// 4K addons, and playinfo mode detection. Zero network, zero SDL window.
#include "streams.h"
#include "jellyfin.h"
#include "servidores.h"
#include "playinfo.h"
#include "stub_perfisessao.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static uint64_t fakeNow = UINT64_C(1700000000000);
static uint64_t fixtureNow(void) { return fakeNow; }
#define streamfit_agora_ms fixtureNow
#include "../src/streams.c"
#undef streamfit_agora_ms

// ---- stubs required by streams.c, jellyfin.c and servidores.c
int ajustes_fonte_ocultar(int regra) { (void)regra; return 0; }
const char *ajustes_qualidade(void) { return "Automatica"; }
int ajustes_fonte_prioridade(void) { return 0; }
int ajustes_fonte_primeira(void) { return 0; }
int ajustes_fonte_ordem_uso(void) { return 0; }
int ajustes_fonte_ordem_addon(void) { return 0; }
int ajustes_fonte_manual(void) { return 0; }
int ajustes_fonte_usar_outros(void) { return 0; }
int ajustes_fonte_escopo(void) { return 0; }
int ajustes_fonte_regex_modo(void) { return 0; }
int ajustes_audio_externo(void) { return 0; }
void audioext_alvo(const char *alvo) { (void)alvo; }
int audioext_serie_procura(const char *alvo, AudioExtIdent *id) {
  (void)alvo; (void)id; return 0;
}
void audioext_serie_achou(const char *url, const char *cabecalhos, const char *nome) {
  (void)url; (void)cabecalhos; (void)nome;
}
int ajustes_fonte_hdr(void) { return 0; }
int ajustes_fonte_idioma_audio(void) { return 0; }
int ajustes_dolby_atmos(void) { return 0; }
int ajustes_dolby_vision(void) { return 0; }
int ajustes_dv_mkv(void) { return 0; }
int ajustes_dts_desligado(void) { return 0; }
int ajustes_selos_coloridos(void) { return 0; }
int ajustes_idioma(void) { return 0; }
int ajustes_tamanho_max_gb(void) { return 0; }
int ajustes_tamanho_min_gb(void) { return 0; }
int ajustes_jellyfin_ligado(void) { return 1; }
int ajustes_fonte_texto_addon(void) { return 0; }
const char *ajustes_p2p_url(void) { return ""; }
int addons_n(void) { return 0; }
int debrid_ativo(void) { return 0; }
int p2p_ativo(void) { return 0; }
int partes_disponivel(void) { return 0; }
int fonteregra_ordem_rank(const char *nome) { (void)nome; return 0; }
int fonteregra_no_escopo(const FonteRegraCfg *c, int plugin) { (void)c; (void)plugin; return 1; }
unsigned fonteregra_versao(void) { return 0; }
int fonteregra_grupo(const FonteRegraCfg *c, const char *nome, int plugin, const char *texto) {
  (void)c; (void)nome; (void)plugin; (void)texto; return 0;
}
int fontepref_escolher(const char *id) { (void)id; return -1; }
int fontepref_escolher_manual(const char *id) { (void)id; return -1; }
unsigned fontepref_revisao(void) { return 0; }
long fontesmortas_idade(const Stream *s) { (void)s; return -1; }
int naovideo_nome(const char *rotulo, const char *descricao, int altura, long tamanhoMB) {
  (void)rotulo; (void)descricao; (void)altura; (void)tamanhoMB; return 0;
}
int selospacote_ativo(void) { return -1; }
unsigned selospacote_versao(void) { return 1; }
int selospacote_casar(const char *const *p, int n, unsigned short *o, int m) {
  (void)p; (void)n; (void)o; (void)m; return 0;
}
const SeloFiltro *selospacote_filtro(unsigned short id) { (void)id; return NULL; }
void selospacote_colorido(int ligado) { (void)ligado; }
int selospacote_embutidos_ok(void) { return 0; }
const char *i18n(const char *s) { return s; }
float gfx_escala_ui(void) { return 1.0f; }
float gfx_escala_txt(void) { return 1.0f; }
Uint32 SDL_GetTicks(void) { return (Uint32)fakeNow; }

int perfis_ativo(void) { return 1; }
int fil_estado_chave(const char *chave) { (void)chave; return 1; }
char *dados_caminho(char *dst, unsigned tam, const char *nome) {
  snprintf(dst, tam, "/tmp/%s", nome);
  return dst;
}
char *dados_ler(const char *nome) { (void)nome; return NULL; }
int dados_apagar(const char *nome) { (void)nome; return 0; }
int dados_gravar_leve(const char *nome, const char *conteudo) {
  (void)nome; (void)conteudo; return 1;
}
void dados_fs_travar(void) {}
void dados_fs_liberar(void) {}
void cat_historico_definir_tempo(const char *imdb, const char *tipo,
                                 int visto, long long ms) {
  (void)imdb; (void)tipo; (void)visto; (void)ms;
}
void debrid_dica_fonte(const char *infoHash, int fileIdx, const char *arquivo, const char *fontes) {
  (void)infoHash; (void)fileIdx; (void)arquivo; (void)fontes;
}
int addons_parcial_abas(AddonAba *out, int max) { (void)out; (void)max; return 0; }
unsigned addons_parcial_rev(void) { return 0; }
unsigned fontesmortas_versao(void) { return 0; }
int ondever_n(const char *imdb) { (void)imdb; return 0; }
int audioext_marcada(const char *url) { (void)url; return 0; }
void plrui_decimal(char *s) { (void)s; }
TxtFamilia txt_fonte_interface(void) { return (TxtFamilia)0; }
void txt_estilo_medidas(TxtEstilo estilo, int *corpo, int *peso) {
  (void)estilo; if (corpo) *corpo = 16; if (peso) *peso = 400;
}
int txt_largura(TxtEstilo estilo, const char *s) {
  (void)estilo; return s ? (int)strlen(s) * 8 : 0;
}
float txt_bloco(TxtEstilo estilo, const char *s, int r, int g, int b,
                float x, float y, float larg, float leading, float alpha, int maxLinhas) {
  (void)estilo; (void)s; (void)r; (void)g; (void)b;
  (void)x; (void)y; (void)larg; (void)alpha; (void)maxLinhas;
  return leading > 0 ? leading : 24.0f;
}

static JfConta mkConta(int tipo, int aio) {
  JfConta c = {0};
  c.tipo = tipo;
  snprintf(c.base, sizeof c.base, "https://srv.invalid");
  snprintf(c.servidorId, sizeof c.servidorId, "beadface000000000000000000000000");
  snprintf(c.servidorNome, sizeof c.servidorNome, "Fixture");
  snprintf(c.usuarioId, sizeof c.usuarioId, "11111111111111111111111111111111");
  snprintf(c.token, sizeof c.token, "tok-fixture");
  snprintf(c.dispositivoId, sizeof c.dispositivoId, "fixture-dev");
  if (aio) {
    c.aio.conhecido = 1;
    c.aio.features[JF_AIO_VERSIONS] = 1;
  }
  return c;
}

static void mkAioJson(char *buf, size_t cap, const char *bingeGroup) {
  char bgField[256] = "";
  if (bingeGroup) snprintf(bgField, sizeof bgField, ",\"bingeGroup\":\"%s\"", bingeGroup);
  snprintf(buf, cap,
    "{\"PlaySessionId\":\"sess1\",\"MediaSources\":["
      "{\"Id\":\"src1\",\"Container\":\"mkv\",\"Path\":\"/srv/private/Movie.1080p.mkv\","
       "\"SupportsDirectPlay\":true,\"SupportsDirectStream\":true,\"SupportsTranscoding\":true,"
       "\"TranscodingUrl\":\"/videos/a/master.m3u8?stream=1\","
       "\"Size\":4000000000,"
       "\"MediaStreams\":[{\"Type\":\"Video\",\"Codec\":\"h264\",\"Height\":1080},"
                          "{\"Type\":\"Audio\",\"Codec\":\"aac\",\"Channels\":2}],"
       "\"aiostreams\":{\"id\":\"v1\",\"name\":\"Version One\",\"description\":\"Notes\"%s}},"
      "{\"Id\":\"src2\",\"Container\":\"mkv\","
       "\"SupportsDirectPlay\":false,\"SupportsDirectStream\":false,\"SupportsTranscoding\":true,"
       "\"TranscodingUrl\":\"/videos/a/master.m3u8?tc=1\","
       "\"MediaStreams\":[{\"Type\":\"Video\",\"Codec\":\"h264\",\"Height\":1080}],"
       "\"aiostreams\":{\"id\":\"v2\",\"name\":\"Version Two\"%s}}"
    "]}", bgField, bgField);
}

static Stream mkAddon4k(const char *binge) {
  Stream a = {0};
  snprintf(a.provedor, sizeof a.provedor, "AIOStreams");
  snprintf(a.rotulo, sizeof a.rotulo, "4K DV Atmos MP4");
  snprintf(a.arquivo, sizeof a.arquivo, "Movie.2160p.DV.TrueHD.mp4");
  snprintf(a.url, sizeof a.url, "https://addon.invalid/4k.mp4");
  if (binge) snprintf(a.bingeGroup, sizeof a.bingeGroup, "%s", binge);
  a.altura = 2160;
  a.mp4 = 1;
  a.dolbyVision = 1;
  a.dolbyAtmos = 1;
  a.emCache = 1;
  a.tamanhoMB = 15000;
  a.fileIdx = -1;
  a.badges = badges_bit("r-4k") | badges_bit("v-dv") | badges_bit("a-atmos") | badges_bit("a-truehd-dv");
  return a;
}

static void checkServerKind(int tipo, const char *srvPrefix) {
  JfConta aioC = mkConta(tipo, 1), baseC = mkConta(tipo, 0);
  JfPlayback *pbAio = malloc(sizeof *pbAio);
  JfPlayback *pbBase = malloc(sizeof *pbBase);
  char jsonAio[2048], jsonBase[2048];
  char expectedDp[128], expectedDs[128], expectedTc[128], expectedBaseDp[64];
  assert(pbAio && pbBase);

  mkAioJson(jsonAio, sizeof jsonAio, "fixture|1080p");
  mkAioJson(jsonBase, sizeof jsonBase, NULL);
  assert(jf_ler_playbackinfo(&aioC, "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa", jsonAio, strlen(jsonAio), pbAio) == JF_OK);
  assert(jf_ler_playbackinfo(&baseC, "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa", jsonBase, strlen(jsonBase), pbBase) == JF_OK);
  assert(pbAio->n == 3 && pbBase->n == 3);

  snprintf(expectedDp, sizeof expectedDp, "%s|DirectPlay|fixture|1080p", srvPrefix);
  snprintf(expectedDs, sizeof expectedDs, "%s|DirectStream|fixture|1080p", srvPrefix);
  snprintf(expectedTc, sizeof expectedTc, "%s|Transcode|fixture|1080p", srvPrefix);
  snprintf(expectedBaseDp, sizeof expectedBaseDp, "%s|DirectPlay", srvPrefix);

  assert(pbAio->sessao[0].metodo == JF_METODO_DIRETO);
  assert(!strcmp(pbAio->sessao[0].versao.bingeGroup, "fixture|1080p"));
  assert(!strcmp(pbAio->fonte[0].bingeGroup, expectedDp));
  assert(!strcmp(pbAio->fonte[1].bingeGroup, expectedDs));
  assert(!strcmp(pbAio->fonte[2].bingeGroup, expectedTc));
  assert(!strcmp(pbBase->fonte[0].bingeGroup, expectedBaseDp));
  assert(!strcmp(pbAio->fonte[0].arquivo, "Movie.1080p.mkv"));
  assert(strstr(pbAio->fonte[0].descricao, "H264") && strstr(pbAio->fonte[0].descricao, "AAC") &&
         strstr(pbAio->fonte[0].descricao, "Notes"));

  for (int i = 0; i < 3; i++) {
    assert(ehServidor(&pbAio->fonte[i]));
    assert(servidores_eh_fonte(&pbAio->fonte[i]));
  }

  Stream addon4k = mkAddon4k("fixture|1080p");
  Stream rawBase = pbAio->fonte[0];
  snprintf(rawBase.bingeGroup, sizeof rawBase.bingeGroup, "%s|DirectPlay", srvPrefix);
  long pDp = stream_pontos(&pbAio->fonte[0]);
  long pRawBaseDp = stream_pontos(&rawBase);
  long pBaseDp = stream_pontos(&pbBase->fonte[0]);
  long pDs = stream_pontos(&pbAio->fonte[1]);
  long pTc = stream_pontos(&pbAio->fonte[2]);
  long pAddon = stream_pontos(&addon4k);
  assert(pDp == pRawBaseDp);
  assert(pDp >= 13000000L && pBaseDp >= 13000000L);
  assert(pDp > pDs && pDs > pTc && pTc > pAddon);

  // Automatic selection must pick server DirectPlay over a cached 4K DV/Atmos MP4 addon
  // even when the addon sits earlier in the list.
  Stream list4[4] = {addon4k, pbAio->fonte[2], pbAio->fonte[1], pbAio->fonte[0]};
  stream_definir_alvo("tt1234567");
  stream_definir_lista(list4, 4);
  assert(stream_automatico() == 3);

  Stream list2[2] = {addon4k, pbAio->fonte[0]};
  stream_definir_alvo("tt1234568");
  stream_definir_lista(list2, 2);
  assert(stream_automatico() == 1);

  stream_definir_lista(NULL, 0);
  free(pbAio);
  free(pbBase);
}

int main(void) {
  // 1 & 2: Jellyfin and Emby AIO protocol + scoring + auto-play vs 4K addon
  checkServerKind(JF_TIPO_JELLYFIN, "jellyfin");
  checkServerKind(JF_TIPO_EMBY, "emby");

  // 3: Server button filter isolation + anti-spoofing across servers
  JfConta jfC = mkConta(JF_TIPO_JELLYFIN, 1);
  JfConta emC = mkConta(JF_TIPO_EMBY, 1);
  JfPlayback *pbJf = malloc(sizeof *pbJf);
  JfPlayback *pbEm = malloc(sizeof *pbEm);
  JfPlayback *pbSpoofJf = malloc(sizeof *pbSpoofJf);
  JfPlayback *pbSpoofEm = malloc(sizeof *pbSpoofEm);
  assert(pbJf && pbEm && pbSpoofJf && pbSpoofEm);

  char json[2048];
  mkAioJson(json, sizeof json, "fixture|1080p");
  assert(jf_ler_playbackinfo(&jfC, "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa", json, strlen(json), pbJf) == JF_OK);
  assert(jf_ler_playbackinfo(&emC, "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa", json, strlen(json), pbEm) == JF_OK);

  mkAioJson(json, sizeof json, "emby|DirectPlay");
  assert(jf_ler_playbackinfo(&jfC, "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa", json, strlen(json), pbSpoofJf) == JF_OK);
  assert(!strcmp(pbSpoofJf->fonte[0].bingeGroup, "jellyfin|DirectPlay|emby|DirectPlay"));

  mkAioJson(json, sizeof json, "jellyfin|DirectPlay");
  assert(jf_ler_playbackinfo(&emC, "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa", json, strlen(json), pbSpoofEm) == JF_OK);
  assert(!strcmp(pbSpoofEm->fonte[0].bingeGroup, "emby|DirectPlay|jellyfin|DirectPlay"));

  Stream plexDp = {0};
  snprintf(plexDp.provedor, sizeof plexDp.provedor, "Plex");
  snprintf(plexDp.url, sizeof plexDp.url, "https://plex.invalid/direct.mkv");
  snprintf(plexDp.bingeGroup, sizeof plexDp.bingeGroup, "plex|DirectPlay");
  plexDp.altura = 1080;

  Stream addonSameGroup = mkAddon4k("fixture|1080p");
  Stream combined[6] = {
    plexDp,
    pbJf->fonte[0],
    pbEm->fonte[0],
    pbSpoofJf->fonte[0],
    pbSpoofEm->fonte[0],
    addonSameGroup
  };
  stream_definir_alvo("tt9999999");
  stream_definir_lista(combined, 6);
  filtro = soMp4 = soCache = soDub = 0;

  stream_folha_servidor(0); // Plex button
  for (int i = 0; i < 6; i++) assert(passaFiltro(i) == (i == 0));

  stream_folha_servidor(1); // Jellyfin button
  for (int i = 0; i < 6; i++) assert(passaFiltro(i) == (i == 1 || i == 3));

  stream_folha_servidor(2); // Emby button
  for (int i = 0; i < 6; i++) assert(passaFiltro(i) == (i == 2 || i == 4));

  stream_folha_servidor(-1); // All
  for (int i = 0; i < 6; i++) assert(passaFiltro(i));
  stream_definir_lista(NULL, 0);

  // 4: Group distinctness, cross-episode match, empty, and truncation boundary
  JfPlayback *pbJf2 = malloc(sizeof *pbJf2);
  JfPlayback *pbJfOther = malloc(sizeof *pbJfOther);
  JfPlayback *pbEmpty = malloc(sizeof *pbEmpty);
  JfPlayback *pbLong = malloc(sizeof *pbLong);
  assert(pbJf2 && pbJfOther && pbEmpty && pbLong);

  mkAioJson(json, sizeof json, "fixture|1080p");
  assert(jf_ler_playbackinfo(&jfC, "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa", json, strlen(json), pbJf2) == JF_OK);
  assert(!strcmp(pbJf->fonte[0].bingeGroup, pbJf2->fonte[0].bingeGroup));
  assert(strcmp(pbJf->fonte[0].bingeGroup, pbEm->fonte[0].bingeGroup) != 0);

  mkAioJson(json, sizeof json, "fixture|2160p");
  assert(jf_ler_playbackinfo(&jfC, "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa", json, strlen(json), pbJfOther) == JF_OK);
  assert(strcmp(pbJf->fonte[0].bingeGroup, pbJfOther->fonte[0].bingeGroup) != 0);

  mkAioJson(json, sizeof json, "");
  assert(jf_ler_playbackinfo(&jfC, "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa", json, strlen(json), pbEmpty) == JF_OK);
  assert(!pbEmpty->sessao[0].versao.bingeGroup[0]);
  assert(!strcmp(pbEmpty->fonte[0].bingeGroup, "jellyfin|DirectPlay"));

  char longGroup[121];
  memset(longGroup, 'g', 120);
  longGroup[120] = 0;
  mkAioJson(json, sizeof json, longGroup);
  assert(jf_ler_playbackinfo(&jfC, "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa", json, strlen(json), pbLong) == JF_OK);
  assert(strlen(pbLong->sessao[0].versao.bingeGroup) == 120);
  assert(!strcmp(pbLong->sessao[0].versao.bingeGroup, longGroup));
  assert(strlen(pbLong->fonte[0].bingeGroup) == sizeof pbLong->fonte[0].bingeGroup - 1);
  assert(!strncmp(pbLong->fonte[0].bingeGroup, "jellyfin|DirectPlay|", 20));
  assert(ehServidor(&pbLong->fonte[0]) && servidores_eh_fonte(&pbLong->fonte[0]));
  assert(stream_pontos(&pbLong->fonte[0]) == stream_pontos(&pbEmpty->fonte[0]));

  // 5: playinfo_model mode/original detection with suffixed bingeGroup
  PlayInfo pi;
  VideoStats vs;
  VideoInfo vi = {0};
  P2pmEstado p2p = {0};
  video_stats_vazio(&vs);
  snprintf(vi.codec, sizeof vi.codec, "H264");
  snprintf(pbJf->fonte[0].arquivo, sizeof pbJf->fonte[0].arquivo, "Movie.1080p.mkv");
  playinfo_model(&pi, &pbJf->fonte[0], &vs, &vi, 1920, 1080, "", NULL, NULL, 0, &p2p, 0);
  assert(!strcmp(pi.value[PI_MODE], "Direct Play") && !strcmp(pi.value[PI_CONTAINER], "MKV"));

  snprintf(pbEm->fonte[0].arquivo, sizeof pbEm->fonte[0].arquivo, "Movie.1080p.mkv");
  playinfo_model(&pi, &pbEm->fonte[0], &vs, &vi, 1920, 1080, "", NULL, NULL, 0, &p2p, 0);
  assert(!strcmp(pi.value[PI_MODE], "Direct Play") && !strcmp(pi.value[PI_CONTAINER], "MKV"));

  playinfo_model(&pi, &pbEm->fonte[1], &vs, &vi, 1920, 1080, "", NULL, NULL, 0, &p2p, 0);
  assert(!strcmp(pi.value[PI_MODE], "Direct Stream") && !strcmp(pi.value[PI_CONTAINER], "—"));

  playinfo_model(&pi, &pbJf->fonte[2], &vs, &vi, 1920, 1080, "", NULL, NULL, 0, &p2p, 0);
  assert(!strcmp(pi.value[PI_MODE], "Transcoding") && !strcmp(pi.value[PI_CONTAINER], "—"));

  Stream badSuffix = pbJf->fonte[0];
  snprintf(badSuffix.bingeGroup, sizeof badSuffix.bingeGroup, "jellyfin|DirectPlayExtra");
  playinfo_model(&pi, &badSuffix, &vs, &vi, 0, 0, "", NULL, NULL, 0, &p2p, 0);
  assert(!strcmp(pi.value[PI_MODE], "—"));

  free(pbJf); free(pbEm); free(pbSpoofJf); free(pbSpoofEm);
  free(pbJf2); free(pbJfOther); free(pbEmpty); free(pbLong);
  puts("servidores_aio_bingegroup: PASS (Jellyfin+Emby origin, button filter, anti-spoof, auto-play vs 4K, playinfo)");
  return 0;
}
