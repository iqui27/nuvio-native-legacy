// Production faixas.c "From another version" list (extMontar) + audioext /
// audioextlista ranking, offline stream boundary. SDL/GL declarations are
// mocked; this test makes no rendering or SDK claim.
//
// The 2.1 version of this test drove the old row API (extN/extCand/
// extEscolher/extControles), which the S3 port (#871) replaced by the
// language pages (extAll/audioext_lista, faixas_fonte.inc). What it guarded
// stays covered here on the new list: cache resolution at the same
// generation/size/playing index (stream_revisao, be31c0af4), DTS Off, the
// playing file and sources without a link left out, and live/disabled/stale
// lists empty. Selection and controls: tests/audioext.c, tests/audioextlista.c.
#define NV_GL_COMPAT_H
typedef unsigned int GLuint;
#include "faixas.h"
#include "ajustes.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <math.h>
#include <time.h>
#include <assert.h>
// Load host platform/system headers before selecting the generic branch.
#undef __APPLE__
void ajustes_modo_noite_definir(int nivel);
#include "../src/faixas.c"
static Stream sources[5];
static int enabled = 1, off, current, valid = 1, total = 5;
static unsigned generation = 1, revision = 1;
static const char *channel = "";
int ajustes_audio_externo(void) { return enabled; }
void ajustes_modo_noite_definir(int n) { (void)n; }
int ajustes_audio_externo_avisar_grande(void) { return 1; }
int ajustes_audio_externo_ocultar_fora_cache(void) { return 1; }
int ajustes_audio_externo_ocultar_copias(void) { return 1; }
int ajustes_audio_externo_ordem_addon(void) { return 0; }
int ajustes_dts_desligado(void) { return off; }
int ajustes_idioma(void) { return 0; }
const char *ling_audio(void) { return "en"; }
const char *ling_audio2(void) { return "pl"; }
int ling_casa(const char *a, const char *b) { return !strcmp(a, b); }
const char *player_id_canal(void) { return channel; }
const char *video_url_atual(void) { return "fixture:video"; }
int video_tv_dts(void) { return 0; }
int stream_n(void) { return total; }
int stream_atual(void) { return current; }
int stream_lista_do_alvo_atual(void) { return valid; }
unsigned stream_lista_geracao(void) { return generation; }
unsigned stream_lista_revisao(void) { return revision; }
unsigned stream_revisao(void) { return revision; }
const Stream *stream_item(int i) { return i >= 0 && i < total ? &sources[i] : NULL; }
void stream_audioext_entrada(const Stream *s, AudioExtEntrada *e) {
  memset(e, 0, sizeof *e); if (!s) return;
  e->temUrl = !!s->url[0]; e->codec = s->altura; e->cache = 1; e->nIdiomas = 1;
  snprintf(e->idiomas[0], sizeof e->idiomas[0], "%.7s", s->provedor);
}
void stream_audioext_versao(const Stream *s, char *out, unsigned n) { snprintf(out, n, "%s", s->rotulo); }
int stream_outro_corte(const Stream *a, const Stream *b) { (void)a; (void)b; return 0; }
const char *i18n(const char *s) { return s; }
int perfis_ativo(void) { return 0; }
char *dados_ler(const char *nome) { (void)nome; return NULL; }   // no add-on switched off
static void source(int i, const char *url, const char *lang, int codec) {
  snprintf(sources[i].url, sizeof sources[i].url, "%s", url);
  snprintf(sources[i].rotulo, sizeof sources[i].rotulo, "Version %d", i);
  snprintf(sources[i].provedor, sizeof sources[i].provedor, "%s", lang);
  sources[i].altura = codec;
}
static int listed(int indice) {
  for (int i = 0; i < extAllN; i++) if (extAll[i].indice == indice) return 1;
  return 0;
}
int main(void) {
  source(0, "fixture:video", "en", AEXT_DD);
  source(1, "fixture:english", "en", AEXT_DDP);
  source(2, "fixture:polish", "pl", AEXT_DD);
  source(3, "fixture:dts", "pl", AEXT_DTS);
  source(4, "", "en", AEXT_AAC); // no resolved URL
  extMontar(1);
  // The playing file and a source without a link lend no audio.
  assert(extAllN == 3 && listed(1) && listed(2) && listed(3) && !listed(0) && !listed(4));
  assert(extAll[0].indice == 1 && !strcmp(extAll[0].idioma, "en"));
  // Cache resolution can hide or reveal a source at the same generation, size
  // and playing index: only the revision changes (be31c0af4).
  source(1, "", "en", AEXT_DDP);
  extMontar(0);
  assert(extAllN == 3 && listed(1));   // same revision: the list is not read again
  revision++;
  extMontar(0);
  assert(extAllN == 2 && !listed(1) && extAll[0].indice == 2);
  source(1, "fixture:english", "en", AEXT_DDP); revision++;
  extMontar(0);
  assert(extAllN == 3 && listed(1) && extAll[0].indice == 1);
  // Another source list (an add-on refresh) is read again too.
  source(2, "", "pl", AEXT_DD); generation++;
  extMontar(0);
  assert(extAllN == 2 && !listed(2));
  source(2, "fixture:polish", "pl", AEXT_DD); generation++;
  extMontar(0);
  assert(extAllN == 3 && listed(2));
  // DTS Off (a TV that does not decode DTS): no DTS version.
  off = 1; extMontar(1);
  assert(extAllN == 2 && !listed(3));
  for (int i = 0; i < extAllN; i++) assert(extEnt[extAll[i].indice].codec != AEXT_DTS);
  off = 0;
  valid = 0; extMontar(1); assert(extAllN == 0);
  valid = 1; channel = "live"; extMontar(1); assert(extAllN == 0);
  channel = ""; enabled = 0; extMontar(1); assert(extAllN == 0);
  enabled = 1; extMontar(1); assert(extAllN == 3);
  puts("PASS player audio menu: real other-version list, playing/linkless sources out, cache revision and generation rebuild, DTS Off, live/disabled/stale isolation");
  return 0;
}
