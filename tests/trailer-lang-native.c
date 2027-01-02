// #650/#687: the user-language (TMDB) trailer on the NATIVE targets
// (Samsung .tpk / LG ipk). The YouTube id cannot play inside the video plane,
// but it must still reach the platform launcher instead of being dropped.
// extras_trailer_abrir is the production function exercised here, compiled
// with NV_TPK like the .tpk build.
#include "../src/detail.c"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

void extras_teste_trailer_audio(const char *cod);
int  extras_teste_trailers_ficha(const char *corpo, int serie, const char *idioma,
                                 char yt[][16], int max);
const char *desc_tmdb_idioma(void) { return "de-DE"; }

// Drive the actual Trailer button. A title-level lookup would select IMDb.
static CatItem filmeTeste;
static int fonteTeste, buscasPorTitulo, somPedido, ultimoSomCheio;
static int trailerioDisponivel = 1, imdbDisponivel = 1;
static int trailerAberto, nTrailerAberto;
static char ultimoTrailer[128];
const CatItem *cat_item(int i) { (void)i; return &filmeTeste; }
float gfx_escala_tela_txt(void) { return 1.0f; }
int ajustes_trailer_fonte(void) { return fonteTeste; }
int ajustes_trailer_som(void) { return 0; }  // autoplay muted
int ajustes_trailer_qualidade(void) { return 720; }
int trailer_suportado(void) { return 1; }
int trailerio_id(const char *id, const char *tipo) { return trailerioDisponivel && *id && *tipo; }
int trailer_abrir_trailerio(const char *id, const char *tipo, GfxRect r, int som, int automatico) {
  (void)id; (void)tipo; (void)r; (void)automatico;
  somPedido = som;
  buscasPorTitulo++;
  trailerAberto = 1;
  return 1;
}
int trailer_sem_fonte(void) { return 0; }
void trailer_fechar(void) { trailerAberto = 0; }
int trailer_aberto(void) { return trailerAberto; }
const char *trailerapple_url(const char *id) { (void)id; return NULL; }
int trailerapple_idioma_preferido(const char *id) { (void)id; return 0; }
int trailerapple_respondeu(const char *id) { (void)id; return 1; }
const char *trailerimdb_url(const char *id, const char **nome) {
  (void)id; (void)nome; return imdbDisponivel ? "imdb.mp4" : NULL;
}
int trailerimdb_respondeu(const char *id) { (void)id; return imdbDisponivel; }
void video_definir_cabecalhos(const char *c) { (void)c; }
void video_definir_dv(int d) { (void)d; }
void video_definir_mp4(int d) { (void)d; }
void trailer_abrir(const char *url, GfxRect r, int som, int cheia) {
  (void)r; (void)cheia;
  ultimoSomCheio = som;
  snprintf(ultimoTrailer, sizeof ultimoTrailer, "%s", url ? url : "");
  trailerAberto = 1;
  nTrailerAberto++;
}
int trailer_abrir_yt_local(int k, GfxRect r, int som) { (void)k; (void)r; (void)som; return 0; }
void trailer_definir_fonte(int f, const char *nome, int k) { (void)f; (void)nome; (void)k; }

// The host registers the legacy one-argument launch callback or the v2
// request-aware callback (Apps.cs -> AppControl).
void nv_tpk_youtube_registrar(void (*f)(const char *url));
void nv_tpk_youtube_registrar_v2(void (*f)(const char *url, int requestId));
static char lancado[128];
static int  nLancado;
static int ultimoPedido;
static void observarLegado(const char *url) {
  if (url) snprintf(lancado, sizeof lancado, "%s", url);
  ultimoPedido = 0;
  nLancado++;
}
static void observar(const char *url, int requestId) {
  if (url) snprintf(lancado, sizeof lancado, "%s", url);
  ultimoPedido = requestId;
  nLancado++;
}

static int falhas;
static void check(const char *nome, int ok) {
  printf("%s %s\n", ok ? "ok" : "FALHOU:", nome);
  if (!ok) falhas++;
}

int main(void) {
  // German UI. Fixture: one dubbed de trailer, one en trailer, one pt trailer.
  const char *corpo =
    "{\"original_language\":\"en\",\"videos\":{\"results\":["
    "{\"site\":\"YouTube\",\"type\":\"Trailer\",\"key\":\"englishT01\",\"iso_639_1\":\"en\",\"iso_3166_1\":\"US\",\"published_at\":\"2026-01-01\",\"name\":\"English Trailer\"},"
    "{\"site\":\"YouTube\",\"type\":\"Trailer\",\"key\":\"germanT001\",\"iso_639_1\":\"de\",\"iso_3166_1\":\"DE\",\"published_at\":\"2025-01-01\",\"name\":\"Deutscher Trailer\"},"
    "{\"site\":\"YouTube\",\"type\":\"Trailer\",\"key\":\"ptbrT0001\",\"iso_639_1\":\"pt\",\"iso_3166_1\":\"BR\",\"published_at\":\"2024-01-01\",\"name\":\"Trailer PT\"}]}}";
  char yt[EX_TRAILER_MAX][16];
  int n, i, germanIdx = -1;

  extras_teste_trailer_audio("");            // Automatico = UI language (de-DE)
  n = extras_teste_trailers_ficha(corpo, 0, "de-DE", yt, EX_TRAILER_MAX);
  check("TMDB ranking puts the German trailer first",
        n == 3 && !strcmp(yt[0], "germanT001"));
  check("English second, pt last",
        n == 3 && !strcmp(yt[1], "englishT01") && !strcmp(yt[2], "ptbrT0001"));
  for (i = 0; i < n; i++) if (!strcmp(yt[i], "germanT001")) germanIdx = i;
  check("German trailer flagged as preferred-language",
        germanIdx >= 0 && extras_trailer_idioma_preferido(germanIdx));

  // The native video plane cannot take a YouTube ID. Verify the host bridge.
  nv_tpk_youtube_registrar(observarLegado);
  lancado[0] = 0; nLancado = 0; ultimoPedido = -1;
  extras_trailer_abrir(germanIdx);
  check("native target launches the localized YouTube trailer",
        nLancado == 1 && ultimoPedido == 0 && strstr(lancado, "germanT001"));
  check("legacy host has no async-result capability",
        extras_tpk_youtube_disponivel() && !extras_tpk_youtube_resultado_disponivel());

  // Same localized choice on a native source decision: the candidate pipeline
  // (youtubeIdiomaPreferido) still marks the match so callers can prefer it.
  {
    TrailerCandidatos c = {0};
    c.apple = "https://apple/english.m3u8"; c.appleRespondeu = 1;
    c.imdb = NULL; c.imdbRespondeu = 1;
    c.youtube = yt[germanIdx];
    c.youtubeRespondeu = 1;
    c.youtubeIdiomaPreferido = extras_trailer_idioma_preferido(germanIdx);
    check("native candidates flag the preferred-language YouTube",
          c.youtubeIdiomaPreferido == 1);
  }

  // #1334: the button advertises the Spanish TMDB video. Without a local
  // resolver, the host must receive that same ID before a lookup by title.
  const char *dune =
    "{\"original_language\":\"en\",\"videos\":{\"results\":["
    "{\"site\":\"YouTube\",\"type\":\"Trailer\",\"key\":\"englishD001\",\"iso_639_1\":\"en\",\"name\":\"Dune | Final Trailer\"},"
    "{\"site\":\"YouTube\",\"type\":\"Trailer\",\"key\":\"spanishD001\",\"iso_639_1\":\"es\",\"name\":\"Dune | Trailer Oficial\"}]}}";
  strcpy(filmeTeste.imdb, "tt1160419");
  strcpy(filmeTeste.tipo, "movie");
  extras_teste_trailer_audio("es");
  n = extras_teste_trailers_ficha(dune, 0, "en-US", yt, EX_TRAILER_MAX);
  check("button names Spanish video", n == 2 && !strcmp(extras_trailer_nome(0), "Dune | Trailer Oficial"));
  aberto = 1; saindo = 0; idx = 0; ciclo = 1;
  fonteTeste = TRF_AUTO;
  trailerioDisponivel = 0; imdbDisponivel = 0; nLancado = 0;
  tocarTrailerCheio(0);
  check("legacy host launches without leaving an async request pending",
        nLancado == 1 && ultimoPedido == 0 && !trailerYoutubePendente);
  nv_tpk_youtube_registrar(NULL);
  nv_tpk_youtube_registrar_v2(observar);
  trailerioDisponivel = 1; imdbDisponivel = 1;
  nLancado = 0; ultimoPedido = -1;
  aberto = 1; saindo = 0; idx = 0; ciclo = 1;
  tocarTrailerCheio(0);
  int pedidoBom = ultimoPedido;
  check("automatic sends the exact Spanish ID",
        !buscasPorTitulo && nLancado == 1 && pedidoBom > 0 &&
        !strcmp(lancado, "https://www.youtube.com/watch?v=spanishD001"));
  nv_tpk_youtube_result(pedidoBom, 1);
  trailerYoutubeAtualizar();
  check("accepted AppControl does not start an internal fallback",
        nTrailerAberto == 0 && !trailerYoutubePendente);
  fonteTeste = TRF_TRAILERIO;
  tocarTrailerCheio(0);
  check("fixed Trailerio stays fixed", buscasPorTitulo == 1 && nLancado == 1);
  fonteTeste = TRF_AUTO;
  trailerfonte_definir_yt_local(1);
  tocarTrailerCheio(0);
  check("local resolver keeps playback in app", buscasPorTitulo == 2 && nLancado == 1);
  check("manual localized playback has sound even with muted autoplay", somPedido == 1);
  trailerfonte_definir_yt_local(0);

  // A denied AppControl must fall back to an internal provider, even when its
  // result arrives before that provider's asynchronous lookup is ready.
  fonteTeste = TRF_AUTO;
  trailerioDisponivel = 0;
  trailerfonte_definir_imdb_tizen(1);
  imdbDisponivel = 0;
  trailerAberto = 0; nTrailerAberto = 0;
  tocarTrailerCheioSom(0, 1);
  int pedidoFalho = ultimoPedido;
  nv_tpk_youtube_result(pedidoFalho, 0);
  trailerYoutubeAtualizar();
  check("rejected YouTube waits for the internal provider",
        pedidoFalho > 0 && nLancado == 2 && !trailerAberto &&
        trailerYoutubeFallbackK == 0);
  imdbDisponivel = 1;
  trailerYoutubeFallbackAtualizar();
  check("rejected YouTube falls back to IMDb without relaunching it",
        trailerAberto && !strcmp(ultimoTrailer, "imdb.mp4") &&
        ultimoSomCheio == 1 && nLancado == 2 && trailerYoutubeFallbackK < 0);

  // A callback from an earlier request cannot resolve a newer attempt.
  trailer_fechar();
  tocarTrailerCheio(0);
  int pedidoVelho = ultimoPedido;
  tocarTrailerCheio(0);
  int pedidoAtual = ultimoPedido;
  nv_tpk_youtube_result(pedidoVelho, 0);
  trailerYoutubeAtualizar();
  check("stale AppControl failure does not trigger fallback",
        pedidoAtual > 0 && pedidoAtual != pedidoVelho &&
        trailerYoutubePendente && trailerYoutubeFallbackK < 0 && !trailerAberto);
  nv_tpk_youtube_result(pedidoAtual, 0);
  trailerYoutubeAtualizar();
  check("current AppControl failure triggers fallback",
        trailerAberto && !strcmp(ultimoTrailer, "imdb.mp4") && nLancado == 4);

  // A rejected YouTube may fall back to Trailerio, whose stream can fail later.
  // Do not retain the card token that would launch the same YouTube again.
  trailerioDisponivel = 1; imdbDisponivel = 0; trailer_fechar();
  tocarTrailerCheioSom(0, 1);
  int pedidoTrailerio = ultimoPedido;
  nv_tpk_youtube_result(pedidoTrailerio, 0);
  trailerYoutubeAtualizar();
  check("Trailerio fallback does not retain a YouTube relaunch token",
        pedidoTrailerio > 0 && trailerAberto && trailerCartaoPend < 0 &&
        trailerYoutubeFallbackK < 0 && buscasPorTitulo == 3 && nLancado == 5);

  // Leaving Cinema B cancels a request; a later rejection must not open full screen.
  trailer_fechar();
  tocarTrailerCheioSom(0, 1);
  int pedidoTardio = ultimoPedido;
  int lancamentosAntesDoAtraso = nLancado;
  cbTrFechar();
  nv_tpk_youtube_result(pedidoTardio, 0);
  trailerYoutubeAtualizar();
  check("late AppControl rejection after leaving Cinema B is ignored",
        pedidoTardio > 0 && !trailerYoutubePendente &&
        trailerYoutubeFallbackK < 0 && !trailerAberto &&
        nLancado == lancamentosAntesDoAtraso);

  nv_tpk_youtube_registrar(NULL);
  nv_tpk_youtube_registrar_v2(NULL);
  trailerioDisponivel = 0;
  trailer_fechar();
  trailerYoutubeCancelar();
  trailerfonte_definir_imdb_tizen(1);
  imdbDisponivel = 1;
  tocarTrailerCheio(0);
  check("missing host bridge falls back internally",
        buscasPorTitulo == 3 && nLancado == 6 && trailerAberto &&
        !strcmp(ultimoTrailer, "imdb.mp4"));

  puts(falhas ? "trailer-lang-native: FALHOU" : "trailer-lang-native: tudo ok");
  return falhas ? 1 : 0;
}
