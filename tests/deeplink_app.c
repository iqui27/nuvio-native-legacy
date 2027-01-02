// Harness for the real deeplinkAbrir body, extracted by deeplink.sh.
#include "deeplink.h"
#include "perfis.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef unsigned Uint32;
typedef struct { char imdb[64]; long tmdb; char tipo[12]; } CatItem;
static CatItem items[] = {
  { .tmdb = 603, .tipo = "channel" },
  { .tmdb = 603, .tipo = "series" },
  { .tmdb = 603, .tipo = "movie" }
};
static int count, opened, played, requested, detail;
static int cwTocarT, cwTocarE, cwEspera, cwRewatch, cwEsperaDesde;
static CatItem cwEsperaItem;
static int cwRetomar;
#include "deeplink_cw.inc"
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
static unsigned agora = 1000;
static unsigned SDL_GetTicks(void) { return agora; }
static unsigned entradaGeracao;
static unsigned esmaecer_entrada_geracao(void) { return entradaGeracao; }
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

// Dependencias do roteador extraido: a descoberta entrega um indice novo e a
// abertura de titulo e uma navegacao real para o handoff assincrono observar.
typedef struct {
  int tipo, indice;
  long tmdb, tituloTmdb;
  char tituloTipo[8], id[80], nome[140], arte[4], base[600];
} SpotPedido;
static SpotPedido spotPessoaDepois;
static unsigned spotPessoaDesde;
#define SPOT_PESSOA_PRAZO_MS 15000
static int descPronto = -1, voltaIdx = -1, creditoTocado;
static int desc_titulo_pronto(void) { int v = descPronto; descPronto = -1; return v; }
static int detail_pediu_abrir(void) { return -1; }
static int detail_credito_toca(const CatItem *c) { (void)c; return 0; }
static int ctxlista_tomar(int i) { (void)i; return 0; }
static int vertudo_tomar_titulo_tmdb(int i) { (void)i; return 0; }
static int podeAbrirPorIndice(const CatItem *c) { (void)c; return 1; }
static void detail_volta_notar(int i) { voltaIdx = i; }
static int abrirItemPorIndice(int i, const CatItem *c) { (void)c; opened = i; detail = 1; return 1; }
static void creditoTocar(const CatItem *c, int serie) { (void)c; (void)serie; creditoTocado++; }
static void detail_mostrar_pessoa(long tmdb, const char *nome, const char *arte) {
  (void)tmdb; (void)nome; (void)arte;
}

// #1659: mesa de perfis do harness — 1 sem PIN (ativo no arranque), 2 sem
// PIN, 3 com PIN. perfis_acao devolve ENTRAR so para quem nao tem PIN.
static ContaPerfil mesaPerfis[3] = {
  { .indice = 1, .temPin = 0 },
  { .indice = 2, .temPin = 0 },
  { .indice = 3, .temPin = 1 }
};
static int perfilAtivo = 1, perfilTrocas;
int perfis_n(void) { return 3; }
const ContaPerfil *perfis_item(int i) { return &mesaPerfis[i]; }
PerfilAcao perfis_acao(int i) { return mesaPerfis[i].temPin ? PERFIL_ACAO_PIN : PERFIL_ACAO_ENTRAR; }
int perfis_ativo(void) { return perfilAtivo; }
void perfis_definir_ativo(int indice) { perfilAtivo = indice; perfilTrocas++; }

static void tocarPagina(int t, int e, int inicio) {
  if (t >= 0 && e > 0) { cwTocarT = t; cwTocarE = e; }
  cwEspera = 0; cwRewatch = -1; (void)inicio;
  detail_pedir_reproduzir();
}

#include "deeplink_abrir.inc"
#include "deeplink_troca.inc"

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
  cwPedido = (CwPedido){ .ativo = 1, .retomar = 1, .perfil = 3, .sessao = 9, .t = 1, .e = 2 };
  cwTocarT = 1; cwTocarE = 2; cwEspera = cwRetomar = 1; cwEsperaDesde = 41; cwRewatch = 3;
  strcpy(cwEsperaItem.imdb, "tt0000001");
  strcpy(tocarQuando.id, "tt0000002");
  deeplinkAbrir(&replacement);
  assert(opened == 2 && played == 1 && !active);
  assert(!cwPedido.ativo && !cwPedido.retomar && !cwPedido.perfil && !cwPedido.sessao);
  assert(!cwTocarT && !cwTocarE && !cwEspera && !cwRetomar && !cwEsperaDesde && cwRewatch == -1);
  assert(!cwEsperaItem.imdb[0] && !tocarQuando.id[0]);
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

  // #1659: ?profile=N troca o perfil antes de abrir quando o perfil existe
  // e entra direto; com PIN ou inexistente, o link abre sem trocar.
  perfilAtivo = 1; perfilTrocas = 0;
  assert(deeplink_parse("nuvio-legacy://meta/movie/tt0111161?profile=2", &replacement));
  deeplinkAbrir(&replacement);
  assert(perfilAtivo == 2 && perfilTrocas == 1);
  assert(deeplink_parse("nuvio-legacy://meta/movie/tt0111161?profile=3", &replacement));
  deeplinkAbrir(&replacement);
  assert(perfilAtivo == 2 && perfilTrocas == 1);   // com PIN: sem troca
  assert(deeplink_parse("nuvio-legacy://meta/movie/tt0111161?profile=9", &replacement));
  deeplinkAbrir(&replacement);
  assert(perfilAtivo == 2 && perfilTrocas == 1);   // inexistente: sem troca
  assert(deeplink_parse("nuvio-legacy://meta/movie/tt0111161?profile=2", &replacement));
  deeplinkAbrir(&replacement);
  assert(perfilAtivo == 2 && perfilTrocas == 1);   // ja e o ativo: sem re-troca
  assert(deeplink_parse("nuvio-legacy://meta/movie/tt0111161", &replacement));
  deeplinkAbrir(&replacement);
  assert(perfilTrocas == 1);                       // sem profile=: como hoje
  perfilAtivo = 1; perfilTrocas = 0;
  imdbPedido = 1;   // restaura a contagem de antes deste bloco: os meta de
                    // tt0111161 acima tambem pedem descoberta e os testes
                    // abaixo medem o acumulado desde o caso do ?t=

  // An uncached TMDB series keeps season, episode and Play intent for the
  // asynchronous discovery completion instead of opening only the title page.
  assert(deeplink_parse("nuvio-legacy://play/series/603/2/5", &replacement));
  snprintf(items[1].tipo, sizeof items[1].tipo, "movie");
  count = 2; opened = -1; played = requested = detail = busy = 0;
  memset(&tocarQuando, 0, sizeof tocarQuando);
  deeplinkAbrir(&replacement);
  assert(opened == -1 && played == 0 && requested == 1);
  assert(tocarQuando.tmdb == 603 && tocarQuando.t == 2 && tocarQuando.e == 5);
  assert(!strcmp(tocarQuando.id, "tmdb:603") && tocarQuando.desde == 1000);

  // A TMDB id alone is not enough: movie×series with the same id must not
  // consume or fire the intent, even when the wrong item carries the same
  // pseudo-id `tmdb:603` that the pending deep link uses.
  snprintf(items[1].imdb, sizeof items[1].imdb, "tmdb:603");
  played = 0;
  assert(!tocarQuandoAplicar(&items[1], 0, 1));
  assert(tocarQuando.id[0] && played == 0);
  snprintf(items[1].tipo, sizeof items[1].tipo, "series");
  cwTocarT = cwTocarE = 0;
  assert(tocarQuandoAplicar(&items[1], 0, 1));
  assert(played == 1 && cwTocarT == 2 && cwTocarE == 5);
  assert(!tocarQuando.id[0]);

  // The real router body consumes desc_titulo_pronto, opens the discovered
  // series and only then applies the preserved season/episode Play handoff.
  snprintf(items[1].tipo, sizeof items[1].tipo, "movie");
  busy = 0; opened = -1; detail = 0; played = 0;
  entradaGeracao++;   // KEYDOWN discreto do pedido; o KEYUP dele nao incrementa
  deeplinkAbrir(&replacement);
  assert(busy && tocarQuando.id[0]);
  snprintf(items[1].tipo, sizeof items[1].tipo, "series");
  descPronto = 1; cwTocarT = cwTocarE = 0;
  trocaDeTituloSeSolicitada();
  assert(opened == 1 && detail == 1 && voltaIdx == 1);
  assert(played == 1 && cwTocarT == 2 && cwTocarE == 5);
  assert(descPronto == -1 && !tocarQuando.id[0]);

  // A detail already opened by manual navigation cancels the pending autoplay;
  // otherwise the asynchronous answer would hijack the path the person chose.
  deeplinkAbrir(&replacement);
  played = 0;
  assert(!tocarQuandoAplicar(&items[1], 1, 1));
  assert(played == 0 && !tocarQuando.id[0]);

  // Back/Home/Busca or any other real input after the request also wins over
  // the pending autoplay, even if no detail is open when discovery finishes.
  deeplinkAbrir(&replacement);
  entradaGeracao++;
  played = 0;
  assert(!tocarQuandoAplicar(&items[1], 0, 1));
  assert(played == 0 && !tocarQuando.id[0]);

  // The same helper enforces the 15 s timeout instead of leaving a stale Play.
  deeplinkAbrir(&replacement);
  agora += 15000;
  played = 0;
  assert(!tocarQuandoAplicar(&items[1], 0, 1));
  assert(played == 0 && !tocarQuando.id[0]);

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
    snprintf(items[1].tipo, sizeof items[1].tipo, "%s", series ? "movie" : "series");
    count = 2; opened = -1; played = requested = detail = busy = 0;
    deeplinkAbrir(&d);
    assert(opened == -1 && played == 0);
    assert(requested == (series ? 1 : 2) && imdbPedido == 1);
    assert(tocarQuando.tmdb == 603 && tocarQuando.t == 0 && tocarQuando.e == 0);
    snprintf(items[1].tipo, sizeof items[1].tipo, "series");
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
