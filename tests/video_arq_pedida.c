/* The file's own audio track picked on a language page while another
 * version played (video_escolher_audio_arquivo), over the real webOS
 * video.c (the video_acb_lg.c fixture: no bus, decoder or TV is contacted).
 *  (a) the reload that brings the file's own audio back lists the tracks in
 *      another order and count: the exact track picked is selected;
 *  (b) leaving the video (video_parar) with the pick still pending does not
 *      carry it into the next title, nor does a source change. */
#define main video_acb_lg_main
#include "video_acb_lg.c"
#undef main

static int originais, carregandoExt;
void audioext_original(void) { originais++; }
int audioext_carregando(void) { return carregandoExt; }

static int selecoes;
static char selecao[256];
static int fake_select(LSHandle *h, const char *uri, const char *payload,
                       Filtro cb, void *ctx, unsigned long *token, void *error) {
  (void)h; (void)cb; (void)ctx; (void)token; (void)error;
  if (strstr(uri, "/selectTrack")) { selecoes++; snprintf(selecao, sizeof selecao, "%s", payload); }
  return 1;
}

static VideoFaixa faixaDe(int numero, const char *idioma, const char *codec, int canais, const char *nome) {
  VideoFaixa f;
  memset(&f, 0, sizeof f);
  f.numero = numero; f.canais = canais; f.stream_index = -1; f.stream_id = -1; f.ordinalMkv = -1;
  snprintf(f.idioma, sizeof f.idioma, "%s", idioma);
  snprintf(f.codec, sizeof f.codec, "%s", codec);
  snprintf(f.nome, sizeof f.nome, "%s", nome);
  snprintf(f.rotulo, sizeof f.rotulo, "%s", nome);
  return f;
}
static void lista(const VideoFaixa *v, int n) {
  memcpy(faixaAudio, v, sizeof *v * (size_t)n);
  nAudio = n;
}
static void abrirProprio(const char *url) {
  ligado = 1; bus = (LSHandle *)(uintptr_t)1; lsCall = fake_select;
  snprintf(midia, sizeof midia, "arq-media");
  snprintf(urlAtual, sizeof urlAtual, "%s", url);
  dtsSessao = NULL; extAtivo = 0; extReabrirPend = 0; carregandoExt = 0;
  pronto = 1; audioAtual = 0; selecoes = 0; selecao[0] = 0;
}
/* The other version plays (the converter with external audio): its rows. */
static void outraVersao(void) {
  VideoFaixa d[1];
  d[0] = faixaDe(0, "por", "ac3", 6, "Outra versao");
  dtsSessao = (DtsPlayback *)(uintptr_t)1; extAtivo = 1;
  lista(d, 1);
  arqPropriasBombear();
}
/* Back to the file's own audio: the converter closed, the TV player listed. */
static void voltaProprio(const VideoFaixa *v, int n) {
  dtsSessao = NULL; extAtivo = 0; extReabrirPend = 0; pronto = 1;
  audioAtual = 0; selecoes = 0; selecao[0] = 0;
  lista(v, n);
  arqPropriasBombear();
}

int main(void) {
  VideoFaixa proprias[3], recarga[4], out[NV_FAIXA_MAX];
  proprias[0] = faixaDe(0, "eng", "eac3", 6, "Main");
  proprias[1] = faixaDe(1, "por", "aac", 2, "Dublado");
  proprias[2] = faixaDe(2, "spa", "aac", 2, "Latino");
  /* The reload lists one more track first and the rest in another order. */
  recarga[0] = faixaDe(0, "ita", "aac", 2, "Commentary");
  recarga[1] = faixaDe(1, "eng", "eac3", 6, "Main");
  recarga[2] = faixaDe(2, "spa", "aac", 2, "Latino");
  recarga[3] = faixaDe(3, "por", "aac", 2, "Dublado");

  /* (a) The pick survives a reordered, longer list on the reload. */
  abrirProprio("http://cdn.invalid/serie/ep1.mkv");
  lista(proprias, 3);
  arqPropriasBombear();
  outraVersao();
  assert(video_audio_arquivo(out, NV_FAIXA_MAX) == 3 && !strcmp(out[1].nome, "Dublado"));
  assert(video_audio_arquivo_atual() == -1);
  video_escolher_audio_arquivo(1);   /* "Dublado" on the language page */
  assert(originais == 1);
  voltaProprio(recarga, 4);
  assert(selecoes == 1 && audioAtual == 3);
  assert(strstr(selecao, "\"index\":3") && !strcmp(faixaAudio[audioAtual].nome, "Dublado"));
  /* Served once: a later pump with the list again selects nothing more. */
  selecoes = 0; audioAtual = 0;
  arqPropriasBombear();
  assert(selecoes == 0 && audioAtual == 0);
  puts("ok    (a) reload in another order and count: the exact track picked is selected");

  /* A track that the reload no longer lists: nothing is selected. */
  abrirProprio("http://cdn.invalid/serie/ep1.mkv");
  lista(proprias, 3);
  arqPropriasBombear();
  outraVersao();
  video_escolher_audio_arquivo(2);   /* "Latino" */
  voltaProprio(proprias, 2);
  assert(selecoes == 0 && audioAtual == 0);
  puts("ok    a track the reload no longer lists selects nothing");

  /* (b) Back out of the video with the pick pending, same title again. */
  abrirProprio("http://cdn.invalid/serie/ep1.mkv");
  lista(proprias, 3);
  arqPropriasBombear();
  outraVersao();
  video_escolher_audio_arquivo(2);   /* "Latino", still pending */
  dtsSessao = NULL; extAtivo = 0;   /* the converter closed (dts_playback_close is not linked here) */
  video_parar();
  abrirProprio("http://cdn.invalid/serie/ep1.mkv");
  voltaProprio(proprias, 3);
  assert(selecoes == 0 && audioAtual == 0);
  puts("ok    (b) video_parar: the pending pick does not follow into the next opening");

  /* (b) The next episode without video_parar: another source, no pick. */
  abrirProprio("http://cdn.invalid/serie/ep1.mkv");
  lista(proprias, 3);
  arqPropriasBombear();
  outraVersao();
  video_escolher_audio_arquivo(1);   /* "Dublado", still pending */
  abrirProprio("http://cdn.invalid/serie/ep2.mkv");
  voltaProprio(recarga, 4);
  assert(selecoes == 0 && audioAtual == 0);
  puts("ok    (b) next episode: the pick made on the previous one is dropped");

  ligado = 0; midia[0] = 0; nAudio = 0; lsCall = NULL; bus = NULL; pronto = 0;
  puts("PASS video arq pedida: the own-audio pick is kept by value and ends with its title");
  return 0;
}
