// Harness for the real deeplinkAbrir body, extracted by deeplink.sh.
#include "deeplink.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct { long tmdb; const char *tipo; } CatItem;
static CatItem items[] = {{603, "channel"}, {603, "series"}, {603, "movie"}};
static int count, opened, played, requested, detail;
static int cwTocarT, cwTocarE, cwEspera, cwRewatch, cwEsperaDesde;
static CatItem cwEsperaItem;
enum { TELA_BUSCA, MENU_BUSCAR, TELA_LOGIN, TELA_ESCOLHA_PERFIL };
static int tela, busy;
static int active, aguardandoFonte, fonteEscolhida, autoEsperaN;
static int fontePendenteTipo, torrentPendente, stalkerRenovando;
static unsigned sourceGeneration, torrentSessao;
static int preparation, sourcePolicy, cancelled;
static void preparoInvalidar(void) { preparation = 0; }
static void farolPendCancelar(void) {}
static unsigned novaGeracaoFonte(void) { return ++sourceGeneration; }
static void fa_nova_rodada(void) {}
static void limparFontePendente(void) { fontePendenteTipo = 0; }
static void limparFonteVOD(void) { sourcePolicy = 0; }
static void p2pmotor_cancelar(void) { cancelled++; }
static void p2p_cancelar(void) {}
static unsigned SDL_GetTicks(void) { return 1000; }
static struct { char id[64]; long tmdb; int t, e, inicio; unsigned desde; } tocarQuando;
static int cenaSeg = -1, cenaEp;
static void cenas_armar(const char *id, int t, int e, int seg, int dur) {
  (void)id; (void)t; (void)dur; cenaSeg = seg; cenaEp = e;
}
static int desc_titulo_buscando(void) { return busy; }
static int player_aberto(void) { return active; }
static int player_retido(void) { return 0; }
static void player_encerrar(void) { active = 0; }
static int detail_aberto(void) { return detail; }
static void detail_fechar_seco(void) { detail = 0; }
static int spainel_aberto(void) { return 0; }
static void spainel_fechar(void) {}
static int ctx_aberto(void) { return 0; }
static void ctx_abrir_sessao(void) {}
static int menu_aberto(void) { return 0; }
static void menu_fechar(void) {}
static int vertudo_aberta(void) { return 0; }
static void vertudo_fechar_seco(void) {}
static int spot_aberto(void) { return 0; }
static void spot_fechar(void) {}
static int farolcompara_aberto(void) { return 0; }
static void farolcompara_fechar(void) {}
static int resolver_aberto(void) { return 0; }
static void resolver_fechar(void) {}
static void trocarTela(int t) { (void)t; }
static void menu_definir_destino(int t) { (void)t; }
static void busca_definir_consulta(const char *s) { (void)s; }
static int cat_indice_por_imdb(const char *s) { (void)s; return -1; }
static int cat_n(void) { return count; }
static const CatItem *cat_item(int i) { return &items[i]; }
static int abrirPorIndice(int i) { opened = i; detail = 1; return 1; }
static void detail_pedir_reproduzir(void) { played++; }
static int imdbPedido;
static void desc_pedir_titulo(const char *s) { (void)s; imdbPedido++; }
static void desc_pedir_titulo_tmdb(long id, const char *type) {
  assert(id == 603 || id == 604);
  if (busy) return;
  requested = !strcmp(type, "tv") ? 1 : 2;
  busy = 1;
}

#include "deeplink_abrir.inc"

static void dispatch(void) {
#include "deeplink_dispatch.inc"
}

int main(int argc, char **argv) {
  (void)argv;
  if (argc > 1) {
    DeepLink pending;
    count = 0;
    deeplink_postar("nuvio-legacy://meta/movie/603");
    dispatch();
    assert(busy && requested == 2);
    deeplink_postar("nuvio-legacy://meta/series/604");
    dispatch();
    assert(deeplink_pegar(&pending) && pending.tmdb == 604);
    // Re-post B, then C: newest request survives until A finishes.
    deeplink_postar("nuvio-legacy://meta/series/604");
    deeplink_postar("nuvio-legacy://meta/series/603");
    dispatch();
    busy = 0;
    dispatch();
    assert(requested == 1 && busy);
    assert(!deeplink_pegar(&pending));
    return 0;
  }
  // Replacing a player during source verification must preserve the new Play.
  DeepLink replacement;
  assert(deeplink_parse("nuvio-legacy://play/movie/603", &replacement));
  count = 3; active = 1; aguardandoFonte = 2; fonteEscolhida = -2;
  preparation = sourcePolicy = fontePendenteTipo = autoEsperaN = stalkerRenovando = 1;
  torrentPendente = 4;
  deeplinkAbrir(&replacement);
  assert(opened == 2 && played == 1 && !active);
  assert(aguardandoFonte == 0); // Otherwise app_atualizar consumes and drops Play.
  assert(fonteEscolhida == -1 && !autoEsperaN && !stalkerRenovando);
  assert(!preparation && !sourcePolicy && !fontePendenteTipo);
  assert(sourceGeneration == 1 && torrentSessao == 1);
  assert(torrentPendente == -1 && cancelled == 1);
  assert(cenaSeg == -1); // No ?t=: nothing armed, the title resumes as before.
  // ?t= arms the scene seek before the title is even found locally.
  assert(deeplink_parse("nuvio-legacy://play/series/tt12637874/1/3?t=754", &replacement));
  deeplinkAbrir(&replacement);
  assert(cenaSeg == 754 && cenaEp == 3 && imdbPedido == 1);
  assert(!strcmp(tocarQuando.id, "tt12637874") && tocarQuando.t == 1 && tocarQuando.e == 3);

  // An uncached TMDB series keeps season, episode and Play intent for the
  // asynchronous discovery completion instead of opening only the title page.
  assert(deeplink_parse("nuvio-legacy://play/series/603/2/5", &replacement));
  items[1].tipo = "movie";
  count = 2; opened = -1; played = requested = detail = busy = 0;
  memset(&tocarQuando, 0, sizeof tocarQuando);
  deeplinkAbrir(&replacement);
  assert(opened == -1 && played == 0 && requested == 1);
  assert(tocarQuando.tmdb == 603 && tocarQuando.t == 2 && tocarQuando.e == 5);
  assert(!strcmp(tocarQuando.id, "tmdb:603") && tocarQuando.desde == 1000);
  items[1].tipo = "series";

  const char *urls[] = {"nuvio-legacy://play/movie/603",
                        "nuvio-legacy://play/series/603"};
  for (int series = 0; series <= 1; series++) {
    DeepLink d;
    assert(deeplink_parse(urls[series], &d));
    count = 3; opened = -1; played = requested = detail = busy = 0;
    deeplinkAbrir(&d);
    assert(opened == (series ? 1 : 2));
    assert(played == 1 && requested == 0);

    // Only the opposite media type (plus a channel) exists locally.
    items[1].tipo = series ? "movie" : "series";
    count = 2; opened = -1; played = requested = detail = busy = 0;
    deeplinkAbrir(&d);
    assert(opened == -1 && played == 0);
    assert(requested == (series ? 1 : 2) && imdbPedido == 1);
    assert(tocarQuando.tmdb == 603 && tocarQuando.t == 0 && tocarQuando.e == 0);
    items[1].tipo = "series";
  }

  // Cold start: a link posted while the profile chooser is up stays queued and
  // is delivered when that screen closes. This exercises the real dispatch body.
  deeplink_postar("nuvio-legacy://play/movie/603");
  count = 3; opened = -1; played = requested = detail = busy = 0;
  tela = TELA_ESCOLHA_PERFIL;
  dispatch();
  assert(opened == -1 && played == 0 && requested == 0);
  tela = TELA_BUSCA;
  dispatch();
  assert(opened == 2 && played == 1);
  assert(!deeplink_pegar(&replacement));
  return 0;
}
