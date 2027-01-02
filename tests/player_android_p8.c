// P8 (F11-25) no Android, TPK e webOS: a pergunta "Retomar" abre SOBRE o quadro ja no ponto salvo.
// OK em "Retomar" so despausa (zero seek tardio); "Do inicio" busca 0. Pipeline falso.
#if !defined(NV_WEBOS) && !defined(NV_TPK) && !defined(NV_APPLE_AVPLAYER) && !defined(NV_DESKTOP_MPV)
#define NV_ANDROID 1
#endif
#include "player.h"
#include "catalogo.h"
#include "perfis.h"
#include "progresso.h"
#include "linguas.h"
#include "dados.h"
#include "partes.h"
#include "sessao.h"
#include "ajustes.h"
#include <stdlib.h>
#include <assert.h>
#ifdef NV_PLAYHISTORICO_TESTE
#include "playhistorico.h"
// Observa a fronteira do histórico sem exigir JNI nem telemetria de rede.
static int cancelamentos;
void playhistorico_abrir(const struct Stream *s, const char *url) {
  if (!s && !url) cancelamentos++;
}
void playhistorico_quadro(unsigned ms) { (void)ms; }
void playhistorico_resultado(int estavel) { (void)estavel; }
int video_erro_decoder_codigo(void) { return 0; }
#endif
int video_quadro_visto(void) { return video_pronto(); }
#ifdef NV_APPLE_AVPLAYER
int video_apple_quadro_pronto(void) { return video_pronto(); }
#elif defined(NV_DESKTOP_MPV)
int video_mpv_quadro_pronto(void) { return video_pronto(); }
void video_desktop_legenda(int visivel) { (void)visivel; }
void video_desktop_legenda_sobe(int sobe) { (void)sobe; }
int video_quadro_guardado(void) { return 0; }
void video_quadro_congelar(void) {}
#endif
int extplayer_tentar(const char *url, const char *title, int anime, void (*internal)(const char *), void (*exit_player)(void)) {
  (void)url; (void)title; (void)anime; (void)internal; (void)exit_player; return 0;
}
#ifdef NV_WEBOS
int  video_decoder_dimensoes(int *w, int *h) { if (w) *w = 1920; if (h) *h = 1080; return 1; }
int  video_webos_fundo(double alvoPlayer, const char *porque) { (void)alvoPlayer; (void)porque; return 0; }
void video_webos_voltou(const char *porque) { (void)porque; }
int  video_webos_retomada_evento(void) { return 0; }
int  video_webos_retomando(void) { return 0; }
int  video_webos_avancou(void) { return video_pronto() && video_pos() > 0.0; }
#endif
#ifdef NV_TPK
// A TV esta em primeiro plano. Sem conversor nem busca em curso.
int video_busca_em_voo(void) { return 0; }
unsigned video_busca_falhas(void) { return 0; }
int video_pos_incerta(void) { return 0; }
int video_tpk_aviso_busca(void) { return 0; }
int video_tpk_busca_tv(void) { return 0; }
int video_tpk_avancou(void) { return video_pronto() && video_pos() > 0.0; }
int video_tpk_retomada_aguarda_start(void) { return 0; }
int video_tpk_capa(void) { return 0; }
int video_tpk_convertendo(void) { return 0; }
int video_tpk_cor(int *m, int *f, int *hdr) { (void)m; (void)f; (void)hdr; return 0; }
int video_tpk_fundo(double alvo) { (void)alvo; return 0; }
int video_tpk_queimada(void) { return 0; }
int video_tpk_reconexao_preparo(void) { return 0; }
int video_tpk_retomada_evento(void) { return 0; }
unsigned video_tpk_seek_segurado_ms(void) { return 0; }
void video_tpk_tela_publicar(int tela) { (void)tela; }
#endif
#include <math.h>
#include <stdio.h>
#include <string.h>

static int cargas, buscas, ativo, pronto, tocando, ack, pausaAck;
static double posicao, duracao = 1800, inicio, inicioPct;
static char fonte[4096];
// 2.0.3 (TCL, Grand Tour): retomada vinda da conta (Trakt) so tem percentual.
// O pipeline recebe o percentual NA ABERTURA e aplica com a duracao do
// container, antes do primeiro quadro — nunca um seek depois do "pronto".
int video_tocar_retomada(const char *url, double pos, double pct) {
  cargas++; inicio = pos; inicioPct = pct; posicao = pos; ativo = tocando = 1; pronto = 0; ack = 0;
  snprintf(fonte, sizeof fonte, "%s", url); return 1;
}
int video_tocar_posicao(const char *url, double pos) { return video_tocar_retomada(url, pos, 0); }
int video_tocar(const char *url) { return video_tocar_posicao(url, 0); }
int video_retomada_inicial_estado(void) { return ack; }
void video_parar(void) { ativo = pronto = tocando = 0; fonte[0] = 0; }
void video_pausar(int p) { tocando = !p; pausaAck = p; }
void video_buscar(double pos) { buscas++; posicao = pos; }
int video_pausa_confirmada(void) { return pausaAck && ativo && pronto && !tocando; }
int video_tocando(void) { return tocando; }
int video_pronto(void) { return pronto; }
int video_superficie_estavel(void) { return 1; }
int video_ativo(void) { return ativo; }
int video_falhou(void) { return 0; }
int video_conflito_recurso(void) { return 0; }
double video_pos(void) { return posicao; }
double video_pos_amostra(Uint64 *ticks) {
  if (ticks) *ticks = SDL_GetTicks();
  return pronto ? posicao : 0.0;
}
double video_duracao(void) { return duracao; }
const char *video_url_atual(void) { return fonte; }

static void quadro(void) { player_atualizar(.016f, SDL_GetTicks()); }
static void abrirComMeta(const char *id, const char *tipo, int pct, int t, int e, int minutos) {
  CatItem c = {0};
  // Cada saida grava progresso e o fio do "Continuar assistindo" refaz a
  // fileira, trocando o item do indice 0 (ver o comentario la embaixo). Com
  // mais registros salvos a troca demora mais: deixa assentar sempre.
  SDL_Delay(300);
  snprintf(c.imdb, sizeof c.imdb, "%s", id);
  snprintf(c.titulo, sizeof c.titulo, "Fixture");
  snprintf(c.tipo, sizeof c.tipo, "%s", tipo);
  c.progresso = pct; c.temporada = t; c.episodio = e;
  // De proposito: meta anuncia duracao diferente da gravada. Nao pode ser
  // usada para preparar uma posicao que a pessoa nunca salvou.
  snprintf(c.meta, sizeof c.meta, "2026 · %d min", minutos);
  cat_definir(&c, 1);
  player_abrir(0, NULL); player_definir_episodio(t, e);
}
static void abrir(const char *id, const char *tipo, int pct, int t, int e) {
  abrirComMeta(id, tipo, pct, t, e, 240);
}
static void fonteAbrir(void) { player_definir_fonte("https://example.invalid/fixture.mp4"); }

// O mesmo ponto vale como escolha explícita e pode ser curto demais como
// progresso. O pipeline simulado registra a abertura e cada seek posterior.
static void testarCapitulos(void) {
  const double pontos[] = {0.0, 42.0, 120.0, 432.25};
  duracao = 600.0;
  for (int i = 0; i < 4; ++i) {
    char id[24];
    snprintf(id, sizeof id, "p8-cap-%d", i);
    int n = buscas, c = cargas;
    player_pedir_posicao(id, 0, 0, pontos[i]);
    abrirComMeta(id, "movie", 50, 0, 0, 10); // a conta sugere 300 s
    fonteAbrir();
    assert(inicio == pontos[i] && inicioPct == 0.0);
    pronto = 1; ack = pontos[i] > 0 ? 1 : -1; quadro(); quadro();
    assert(!player_retomar_pergunta_aberta() && tocando);
    assert(cargas == c + 1 && buscas == n && posicao == pontos[i]);
    player_encerrar();
  }
  // Sem confirmação da preparação, recuperar o capítulo uma única vez.
  int n = buscas;
  player_pedir_posicao("p8-cap-recusa", 0, 0, 42.0);
  abrirComMeta("p8-cap-recusa", "movie", 50, 0, 0, 10); fonteAbrir();
  posicao = 0.0; pronto = 1; ack = -1; quadro(); quadro();
  assert(!player_retomar_pergunta_aberta() && buscas == n + 1 && posicao == 42.0);
  player_encerrar();

  // 7% e 20% de dez minutos são 42 e 120 s. Confirmar Continuar dispensa
  // a pergunta, mas não promove esses progressos curtos a um capítulo.
  for (int i = 1; i <= 2; ++i) {
    const char *id = i == 1 ? "p8-prog-42" : "p8-prog-120";
    n = buscas;
    player_retomar_decidido(id);
    abrirComMeta(id, "movie", i == 1 ? 7 : 20, 0, 0, 10); fonteAbrir();
    pronto = 1; ack = -1; quadro(); quadro();
    assert(!player_retomar_pergunta_aberta() && buscas == n && posicao == 0.0);
    player_encerrar();
  }
  // Cancelar antes da fonte não guarda o capítulo para o próximo Play.
  player_pedir_posicao("p8-cap-cancela", 0, 0, 42.0);
  abrirComMeta("p8-cap-cancela", "movie", 0, 0, 0, 10);
  player_encerrar();
  abrirComMeta("p8-cap-cancela", "movie", 0, 0, 0, 10); fonteAbrir();
  assert(inicio == 0.0 && inicioPct == 0.0);
  player_encerrar();
  player_pedir_posicao("p8-cap-inicio", 0, 0, 120.0);
  abrirComMeta("p8-cap-inicio", "movie", 50, 0, 0, 10);
  player_do_inicio(); player_definir_episodio(0, 0); fonteAbrir();
  assert(inicio == 0.0 && inicioPct == 0.0);
  player_encerrar();
  puts("ok capitulos: escolha, recusa, progresso curto, cancelamento e Do inicio");
}

// A meta anuncia 240 min. A pessoa mantem a fonte de duracao diferente.
static void firmar(void) {
  quadro(); quadro();
  if (player_duracao_divergente_aberta()) player_duracao_divergente_responder(1);
  quadro();
}
// O tempo assistido usa o relogio real, por isso o teste espera de verdade.
static void assistir2s(void) {
  Uint32 antes = SDL_GetTicks(), fim = antes + 2500;
  while (antes < fim) {
    SDL_Delay(16);
    Uint32 t = SDL_GetTicks();
    posicao += (t - antes) / 1000.0;
    player_atualizar((t - antes) / 1000.0f, t);
    antes = t;
  }
}
static void retomadaAutomaticaSalva(int ligado) {
  char caminho[1200];
  snprintf(caminho, sizeof caminho, "%s/ajustes.txt", dados_dir());
  FILE *f = fopen(caminho, "w");
  assert(f);
  fprintf(f, "cwRetomarAutoLocal %d\n", ligado);
  fclose(f);
  ajustes_dir(dados_dir());
  assert(ajustes_cw_retomar_auto() == ligado);
}
// O app so chama player_retomar_decidido quando as duas condicoes se juntam:
// preferencia salva neste aparelho + pedido nascido no Continuar assistindo.
static void retomadaCwDecidida(const char *id) {
  retomadaAutomaticaSalva(1);
  player_retomar_decidido(id);
}

int main(void) {
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
  dados_iniciar("");
  perfis_definir_ativo(1); ling_local_legenda("none");
#if defined(NV_APPLE_AVPLAYER) || defined(NV_DESKTOP_MPV)
  testarCapitulos();
  SDL_Quit();
  return 0;
#endif
  assert(prog_gravar_local("fixture-filme", 0, 0, 612.345, 1800, -1));

  // 1) A abertura leva o ponto salvo MESMO com a pergunta P8 por vir.
  abrir("fixture-filme", "movie", 34, 0, 0); fonteAbrir();
  assert(cargas == 1 && fabs(inicio - 612.345) < .0001 && inicioPct == 0);
#ifdef NV_PLAYHISTORICO_TESTE
  int antes = cancelamentos;
#endif
  pronto = 1; ack = 1; quadro(); quadro();
#ifdef NV_PLAYHISTORICO_TESTE
  assert(cancelamentos == antes + 1);
#endif
  assert(player_retomar_pergunta_aberta());      // regra: > 120 s e antes de concluido
  assert(!tocando && buscas == 0);               // pausado sobre o quadro ja no ponto
  player_retomar_pergunta_responder(1);          // "Retomar"
  assert(!player_retomar_pergunta_aberta() && tocando && buscas == 0);
  assert(fabs(posicao - 612.345) < .0001);
  player_encerrar();
  puts("ok Retomar so despausa: zero seek tardio");

  // "Continuar" no próprio cartão decide só essa abertura. A seguinte
  // ainda vai abrir a pergunta P8. Não pode repetir a busca no retorno.
  { int n = buscas, c = cargas;
    player_retomar_decidido("fixture-filme");
    player_inicio_pedido(SDL_GetTicks(), PLR_INICIO_RETOMAR, 0, 0);
    abrir("fixture-filme", "movie", 34, 0, 0); fonteAbrir();
    pronto = 1; ack = 1; quadro(); quadro();
    assert(!player_retomar_pergunta_aberta() && tocando);
    assert(cargas == c + 1 && buscas == n && fabs(posicao - 612.345) < .0001);
    player_encerrar(); }
  puts("ok cartao Continuar: sem pergunta e sem busca duplicada");

  // A escolha manual reabre a sessão do mesmo título antes da primeira carga.
  // Não conta um segundo pedido nem perde a intenção de continuar.
  { int n = buscas, c = cargas;
    player_retomar_decidido("fixture-filme");
    abrir("fixture-filme", "movie", 34, 0, 0);
    player_encerrar_fonte();
    abrir("fixture-filme", "movie", 34, 0, 0); fonteAbrir();
    pronto = 1; ack = 1; quadro(); quadro();
    assert(!player_retomar_pergunta_aberta() && tocando);
    assert(cargas == c + 1 && buscas == n && fabs(posicao - 612.345) < .0001);
    player_encerrar(); }
  puts("ok escolha manual no Continuar preserva a resposta e o ponto");
  // Mesmo ID, outro episódio, ou outro filme, precisa da própria decisão.
  for (int serie = 0; serie <= 1; ++serie) {
    const char *id = serie ? "fixture-serie" : "fixture-outro";
    const char *tipo = serie ? "series" : "movie";
    assert(prog_gravar_local(id, serie, serie ? 2 : 0, 612.345, 1800, -1));
    const char *origem = serie ? id : "fixture-filme";
    player_retomar_decidido(origem);
    abrir(origem, tipo, 34, serie, serie);
    player_encerrar_fonte();
    abrir(id, tipo, 34, serie, serie ? 2 : 0); fonteAbrir();
    pronto = 1; ack = 1; quadro(); quadro();
    assert(player_retomar_pergunta_aberta() && !tocando);
    player_retomar_pergunta_responder(1);
    player_encerrar();
  }
  puts("ok outra obra ou episódio não herda a resposta");

  // 2) "Do inicio": busca 0 e despausa.
  abrir("fixture-filme", "movie", 34, 0, 0); fonteAbrir();
  assert(fabs(inicio - 612.345) < .0001);
  pronto = 1; ack = 1; quadro(); quadro();
  assert(player_retomar_pergunta_aberta() && !tocando && buscas == 0);
  player_retomar_pergunta_responder(0);          // "Do inicio"
  assert(!player_retomar_pergunta_aberta() && tocando);
  assert(buscas == 1 && fabs(posicao) < .0001);
  player_encerrar();
  puts("ok Do inicio busca 0 e despausa");

  // 3) Preparacao recusada (ack < 0 / webOS fora do ponto): o seek unico acontece
  // ao ABRIR a pergunta (usando retomarSeg exato), nunca de novo no OK.
  { int n = buscas;
    abrir("fixture-filme", "movie", 34, 0, 0); fonteAbrir();
#ifdef NV_WEBOS
    posicao = 0.0;
#endif
    pronto = 1; ack = -1; quadro(); quadro();
    assert(player_retomar_pergunta_aberta() && !tocando);
    assert(buscas == n + 1 && fabs(posicao - 612.345) < .0001);
    player_retomar_pergunta_responder(1);
    assert(tocando && buscas == n + 1 && fabs(posicao - 612.345) < .0001);
    player_encerrar(); }
  puts("ok preparacao recusada: um seek exato ao abrir a pergunta, nenhum no OK");

  // 3b) Codex P1: 612.345 s salvos + pct 34% divergente da duracao real (3600 s -> 1224 s)
  // com recusa na preparacao -> DEVE ir para 612.345 s (nunca 1224 s), e Retomar mantem 612.345 s.
  { int n = buscas;
    duracao = 3600.0;
    abrir("fixture-filme", "movie", 34, 0, 0); fonteAbrir();
#ifdef NV_WEBOS
    posicao = 0.0;
#endif
    pronto = 1; ack = -1; quadro(); quadro();
    assert(player_retomar_pergunta_aberta() && !tocando);
    assert(buscas == n + 1 && fabs(posicao - 612.345) < .0001);
    player_retomar_pergunta_responder(1);
    assert(!player_retomar_pergunta_aberta() && tocando);
    assert(buscas == n + 1 && fabs(posicao - 612.345) < .0001);
    player_encerrar();
    duracao = 1800.0; }
  puts("ok P1: retomarSeg exato (612.345 s) vence pct divergente (1224 s) na recusa");

  // 3c) Codex P2-1: apenas percentual salvo (sem retomarSeg local, ex. conta/Trakt no webOS)
  // com alvo > 120 s -> seek acontece ANTES de pausar o dialogo P8; Retomar nao faz seek tardio.
  { int n = buscas;
    abrir("fixture-so-percentual", "movie", 34, 0, 0); fonteAbrir();
#ifdef NV_WEBOS
    assert(fabs(inicio) < .0001 && fabs(inicioPct) < .0001);
#else
    assert(fabs(inicio) < .0001 && fabs(inicioPct - 34.0) < .0001);
#endif
    pronto = 1; ack = -1; quadro(); quadro();
    assert(player_retomar_pergunta_aberta() && !tocando);
    assert(buscas == n + 1 && fabs(posicao - 612.0) < .01);
    player_retomar_pergunta_responder(1);
    assert(!player_retomar_pergunta_aberta() && tocando);
    assert(buscas == n + 1 && fabs(posicao - 612.0) < .01);
    player_encerrar(); }
  puts("ok P2-1: somente percentual faz seek antes da pausa P8 e zero seek tardio no Retomar");

  // 4) <= 120 s: sem pergunta, comeca do inicio.
  assert(prog_gravar_local("fixture-curto", 0, 0, 90.0, 1800, -1));
  SDL_Delay(300);
  abrir("fixture-curto", "movie", 5, 0, 0); fonteAbrir();
  pronto = 1; ack = 1; quadro(); quadro();
  assert(!player_retomar_pergunta_aberta());
  player_encerrar();
  puts("ok ate 2:00 nao pergunta");

  // 4b) So o percentual e ate 2:00 (5% de 30 min = 90 s): o host aplica o mesmo piso,
  // responde "sem ponto" e ja esta em 0:00. Uma carga, nenhum seek.
  { int n = buscas, c = cargas;
    abrir("fixture-curto-conta", "movie", 5, 0, 0); fonteAbrir();
    pronto = 1; ack = -1; quadro(); quadro();
    assert(!player_retomar_pergunta_aberta() && tocando);
    assert(cargas == c + 1 && buscas == n && posicao == 0);
    player_encerrar(); }
  puts("ok percentual ate 2:00: uma carga no comeco, zero seek");

#ifndef NV_WEBOS
  // 4c) O host abriu adiante (a duracao dele era outra): ai sim volta a 0:00.
  { int n = buscas;
    abrir("fixture-curto-adiante", "movie", 5, 0, 0); fonteAbrir();
    pronto = 1; ack = 1; posicao = 126; quadro(); quadro();
    assert(!player_retomar_pergunta_aberta() && buscas == n + 1 && posicao == 0);
    player_encerrar(); }
  puts("ok aberto adiante do piso: um seek de volta a 0:00");
#endif

  // A intenção do cartão não troca o piso de 2 min.
  { int n = buscas;
    player_retomar_decidido("fixture-cartao-curto");
    abrir("fixture-cartao-curto", "movie", 5, 0, 0); fonteAbrir();
    pronto = 1; ack = -1; quadro(); quadro();
    assert(!player_retomar_pergunta_aberta() && tocando && buscas == n && posicao == 0.0);
    player_encerrar(); }
  puts("ok cartao Continuar: progresso curto continua no inicio");

  // 4d) Troca de fonte pedida em 64 s: retoma em 64 s, o piso de 2:00 nao vale.
  { int n = buscas;
    abrir("fixture-troca", "movie", 5, 0, 0);
    player_definir_retomada_fonte(64.0); fonteAbrir();
    assert(inicio == 64.0 && inicioPct == 0);
    pronto = 1; ack = 1; quadro(); quadro();
    assert(!player_retomar_pergunta_aberta() && buscas == n && posicao == 64.0);
    player_encerrar(); }
  puts("ok troca de fonte em 64 s retoma exatamente la");

  // 4e) Troca de fonte em 0 s: com o pipeline no comeco, nenhum seek; adiante, um.
  { int n = buscas;
    abrir("fixture-troca-zero", "movie", 5, 0, 0);
    player_definir_retomada_fonte(0.0); fonteAbrir();
    pronto = 1; ack = -1; quadro(); quadro();
    assert(buscas == n && posicao == 0);
    player_encerrar();
    abrir("fixture-troca-zero-b", "movie", 5, 0, 0);
    player_definir_retomada_fonte(0.0); fonteAbrir();
    pronto = 1; ack = -1; posicao = 30; quadro(); quadro();
    assert(buscas == n + 1 && posicao == 0);
    player_encerrar(); }
  puts("ok troca de fonte em 0 s so busca se o pipeline estiver adiante");

  // #1307: no caminho real o app marca a resposta ao abrir pelo card quando
  // a preferencia esta salva; aqui a marca entra direto no player.
  { int n = buscas;
    assert(prog_gravar_local("fixture-auto-preparado-id-longo-1307", 0, 0, 612.345, 1800, -1));
    retomadaCwDecidida("fixture-auto-preparado-id-longo-1307");
    abrir("fixture-auto-preparado-id-longo-1307", "movie", 34, 0, 0); fonteAbrir();
    pronto = 1; ack = 1; quadro(); quadro();
    assert(!player_retomar_pergunta_aberta());
    assert(tocando && buscas == n && fabs(posicao - 612.345) < .0001);
    player_encerrar(); }
  puts("ok retomada automatica nao pergunta sobre ponto preparado");

  // Com a mesma abertura decidida, o caminho automatico de sempre cobre a
  // preparacao recusada: um seek para a posicao salva, sem dialogo.
  { int n = buscas;
    assert(prog_gravar_local("fixture-auto-recusado", 0, 0, 612.345, 1800, -1));
    retomadaCwDecidida("fixture-auto-recusado");
    abrir("fixture-auto-recusado", "movie", 34, 0, 0); fonteAbrir();
#ifdef NV_WEBOS
    posicao = 0.0;
#endif
    pronto = 1; ack = -1; quadro(); quadro();
    assert(!player_retomar_pergunta_aberta());
    assert(tocando && buscas == n + 1 && fabs(posicao - 612.345) < .0001);
    player_encerrar(); }
  puts("ok retomada automatica aplica seek recusado sem dialogo");

  // Mesmo com a abertura decidida pelo card, o caminho explicito de comecar
  // do inicio manda mais: a carga ja vai a 0 e nao ha seek de volta.
  { int n = buscas;
    assert(prog_gravar_local("fixture-auto-inicio", 0, 0, 612.345, 1800, -1));
    retomadaCwDecidida("fixture-auto-inicio");
    abrir("fixture-auto-inicio", "movie", 34, 0, 0);
    player_recomecar();
    fonteAbrir();
    assert(fabs(inicio) < .0001 && fabs(inicioPct) < .0001);
    pronto = 1; ack = 1; quadro(); quadro();
    assert(!player_retomar_pergunta_aberta());
    assert(tocando && buscas == n && fabs(posicao) < .0001);
    player_encerrar();
    retomadaAutomaticaSalva(0); }
  puts("ok comecar do inicio vence a retomada automatica");

  // A fonte pode ter outra duracao. O ponto do filme nao existe no
  // trailer. A abertura recusada nao pede outro salto depois do pronto.
  { int n = buscas;
    assert(prog_gravar_local("curto-recusado", 0, 0, 133, 2843, -1));
    duracao = 129.036;
    abrir("curto-recusado", "movie", 5, 0, 0); fonteAbrir();
    assert(inicio == 133.0);
    duracao = 0.0;
    posicao = 0.0; pronto = 1; ack = -1; quadro(); quadro();
    assert(buscas == n && !player_retomar_pergunta_aberta());
    duracao = 129.036; quadro(); quadro();
    assert(!player_retomar_pergunta_aberta() && tocando);
    assert(buscas == n && posicao == 0.0);
    // A proxima candidata do mesmo filme nao redefine o episodio.
    player_voltar_a_esperar();
    duracao = 2843.0; fonteAbrir();
    assert(inicio == 133.0);
    pronto = 1; ack = 1; quadro(); quadro();
    assert(player_retomar_pergunta_aberta() && !tocando && buscas == n);
    player_retomar_pergunta_responder(1);
    assert(tocando && buscas == n && posicao == 133.0);
    player_encerrar(); }
  // Continuar assistindo ja decidiu retomar, inclusive no limite exato.
  // Se o host abriu no fim, volta uma unica vez depois da confirmacao.
  { int n = buscas;
    assert(prog_gravar_local("curto-aceito", 0, 0, 133, 2843, -1));
    retomadaCwDecidida("curto-aceito");
    duracao = 133.0;
    abrir("curto-aceito", "movie", 5, 0, 0); fonteAbrir();
    assert(inicio == 133.0);
    pronto = 1;
#ifndef NV_WEBOS
    ack = 0; quadro(); quadro(); assert(buscas == n);
#endif
    ack = 1; quadro();
    assert(fabs(player_posicao_seg()) < .001);
    quadro();
    assert(!player_retomar_pergunta_aberta() && tocando);
    assert(buscas == n + 1 && posicao == 0.0);
    player_voltar_a_esperar();
    duracao = 2843.0; fonteAbrir();
    assert(inicio == 133.0);
    pronto = 1; ack = 1; quadro(); quadro();
    assert(!player_retomar_pergunta_aberta() && tocando);
    assert(buscas == n + 1 && posicao == 133.0);
    player_encerrar(); retomadaAutomaticaSalva(0); }
  // Corte menor que o ponto salvo: toca do inicio, mas sair cedo conserva o
  // ponto, e a queda no comeco nao leva o zero para a fonte seguinte.
  { ProgRegistro r;
    assert(prog_gravar_local("corte-menor", 0, 0, 6000, 7200, -1));
    retomadaCwDecidida("corte-menor");
    duracao = 5700.0;
    abrir("corte-menor", "movie", 83, 0, 0); fonteAbrir();
    pronto = 1; ack = -1; posicao = 0.0; firmar();
    assert(tocando);
    assistir2s();
    assert(player_posicao_seg() > 2.0);
    player_encerrar();
    assert(prog_por_chave("corte-menor", &r) && r.posSeg == 6000.0);
    retomadaCwDecidida("corte-menor");
    abrir("corte-menor", "movie", 83, 0, 0); fonteAbrir();
    pronto = 1; ack = -1; posicao = 0.0; firmar();
    player_definir_retomada_fonte(5.0);
    player_voltar_a_esperar();
    duracao = 7200.0; fonteAbrir();
    assert(inicio == 6000.0);
    pronto = 1; ack = 1; firmar();
    assert(tocando && posicao == 6000.0);
    // Fonte longa aceita: voltar e assistir antes do ponto grava de novo.
    posicao = 3000.0;
    assistir2s();
    player_encerrar();
    assert(prog_por_chave("corte-menor", &r) && r.posSeg > 3000.0 && r.posSeg < 3100.0);
    // Quem assistiu de verdade a fonte curta leva essa posicao adiante.
    assert(prog_gravar_local("corte-menor-2", 0, 0, 6000, 7200, -1));
    retomadaCwDecidida("corte-menor-2");
    duracao = 5700.0;
    abrir("corte-menor-2", "movie", 83, 0, 0); fonteAbrir();
    pronto = 1; ack = -1; posicao = 0.0; firmar();
    player_definir_retomada_fonte(900.0);
    player_voltar_a_esperar();
    duracao = 7200.0; fonteAbrir();
    assert(inicio == 900.0);
    player_encerrar(); retomadaAutomaticaSalva(0); }
  // O ponto vale em segundos: 1000 de 2500 passa da fracao de 2600 em 7200.
  // O arquivo aberto pela lista tambem nao guarda um ponto abaixo dele.
  { ProgRegistro r; PartesPonto pt;
    const char *id = "corte-fracao";
    assert(prog_gravar_local(id, 0, 0, 2600, 7200, -1));
    retomadaCwDecidida(id);
    duracao = 2500.0;
    abrir(id, "movie", 36, 0, 0); fonteAbrir();
    partes_arquivo_definir(id, 0, 77, 3);
    pronto = 1; ack = -1; posicao = 0.0; firmar();
    assert(tocando);
    posicao = 1000.0;
    assistir2s();
    assert(player_posicao_seg() > 1000.0);
    assert(player_guarda_arquivo() && !player_recomeco_ativo());
    player_encerrar();
    assert(prog_por_chave(id, &r) && r.posSeg == 2600.0);
    assert(!partes_ponto_pegar(id, sessao_usuario(), perfis_ativo(), &pt));
    // A fonte longa assume a posicao da curta. Passou do ponto, grava os dois.
    retomadaCwDecidida(id);
    abrir(id, "movie", 36, 0, 0); fonteAbrir();
    partes_arquivo_definir(id, 0, 77, 3);
    pronto = 1; ack = -1; posicao = 0.0; firmar();
    player_definir_retomada_fonte(1000.0);
    player_voltar_a_esperar();
    duracao = 7200.0; fonteAbrir();
    pronto = 1; ack = 1; firmar();
    posicao = 2590.0;
    assistir2s();
    assert(player_guarda_arquivo());
    posicao = 2700.0;
    assistir2s();
    assert(!player_guarda_arquivo());
    player_encerrar();
    assert(prog_por_chave(id, &r) && r.posSeg > 2700.0 && r.posSeg < 2800.0);
    assert(partes_ponto_pegar(id, sessao_usuario(), perfis_ativo(), &pt) && pt.pos > 2700.0);
    partes_arquivo_limpar(); retomadaAutomaticaSalva(0); }
  puts("ok corte menor conserva o ponto salvo");
  // Somente percentual. O piso de dois minutos e avaliado por fonte.
  { int n = buscas;
    duracao = 129.036;
    abrir("curto-conta-depois-longo", "movie", 34, 0, 0); fonteAbrir();
    pronto = 1; ack = -1; quadro(); quadro();
    assert(!player_retomar_pergunta_aberta() && tocando && buscas == n);
    player_voltar_a_esperar();
    duracao = 1800.0; fonteAbrir();
    pronto = 1; ack = -1; quadro(); quadro();
    assert(player_retomar_pergunta_aberta() && !tocando);
    assert(buscas == n + 1 && fabs(posicao - 612.0) < .01);
    player_retomar_pergunta_responder(1);
    assert(tocando && buscas == n + 1);
    player_encerrar(); }
  duracao = 1800;
  puts("ok ponto fora da duracao, troca para o filme, percentual por fonte e barra no primeiro quadro");

  // Clip de aviso em vez de conteúdo. Precisa descartar sua imagem e
  // atribuir o primeiro quadro à segunda carga da mesma intenção.
  player_inicio_pedido(SDL_GetTicks(), PLR_INICIO_PROXIMO, 0, 1);
  abrir("fixture-qoe", "movie", 0, 0, 0);
  player_inicio_decisao(1);
  player_definir_tentativa(1, 2); fonteAbrir();
  duracao = 10; posicao = 0.1; pronto = 1; ack = -1; quadro();
  assert(player_fonte_fora_cache());
  player_voltar_a_esperar();
  duracao = 14400;
  player_definir_tentativa(2, 2); fonteAbrir();
  player_inicio_conferencia(1);
  posicao = 0.1; pronto = 1; ack = -1; quadro(); quadro();
  player_inicio_conferencia(0);
  posicao = 0.2; quadro(); quadro();
  assert(!player_fonte_fora_cache() && tocando);
  player_encerrar();
  puts("ok clipe de aviso seguido da fonte válida");

  // O primeiro Play de um curta pode exigir confirmação. Voltar mantém a
  // fonte neste título. A reabertura já confirmada é um pedido independente.
  for (int repeticao = 0; repeticao < 2; repeticao++) {
    player_inicio_pedido(SDL_GetTicks(), PLR_INICIO_ASSISTIR, 0, 0);
    abrirComMeta("fixture-curta", "movie", 0, 0, 0, 8);
    player_definir_tentativa(1, 2); fonteAbrir();
#ifdef NV_PLAYHISTORICO_TESTE
    antes = cancelamentos;
#endif
    duracao = 634.533; posicao = 0.1; pronto = 1; ack = -1; quadro(); quadro();
    assert(player_duracao_divergente_aberta() == !repeticao);
#ifdef NV_PLAYHISTORICO_TESTE
    assert(cancelamentos == antes + !repeticao);
#endif
    if (!repeticao) {
      double pct = 0;
      assert(!tocando && player_duracao_divergente_info(NULL, NULL, &pct));
      assert(fabs(pct - 32.194375) < .001);
      SDL_Event e = {.type = SDL_KEYDOWN};
      e.key.keysym.sym = SDLK_AC_BACK;
      player_evento(&e);
    }
    posicao = 0.2; quadro(); quadro();
    assert(tocando && !player_duracao_divergente_aberta());
    player_encerrar();
  }
  duracao = 1800;
  // Trocar de fonte no meio do filme: a pessoa ja estava assistindo. Nem a
  // escolhida nem a seguinte, se a primeira falhar, voltam a perguntar.
  for (int falha = 0; falha <= 1; falha++) {
    const char *id = falha ? "fixture-troca-falha" : "fixture-troca-meio";
    abrirComMeta(id, "movie", 0, 0, 0, 30); fonteAbrir();
    pronto = 1; ack = 1; posicao = 700; firmar(); assistir2s();
    double saiu = posicao;
    player_encerrar_fonte();
    ProgRegistro r;
    assert(prog_por_chave(id, &r) && fabs(r.posSeg - saiu) < 1.0);
    abrirComMeta(id, "movie", 38, 0, 0, 30); fonteAbrir();
    if (falha) {   // nem um quadro
      player_erro_fonte();
      player_encerrar_fonte();
      abrirComMeta(id, "movie", 38, 0, 0, 30); fonteAbrir();
    }
    assert(fabs(inicio - r.posSeg) < .01);
    pronto = 1; ack = 1; quadro(); quadro();
    assert(!player_retomar_pergunta_aberta() && tocando && fabs(posicao - r.posSeg) < 1.0);
    player_encerrar();
  }
  // Um aviso curto nao e assistir: o filme de verdade ainda pergunta.
  { assert(prog_gravar_local("fixture-aviso-pergunta", 0, 0, 612.345, 1800, -1));
    duracao = 60;
    abrirComMeta("fixture-aviso-pergunta", "movie", 34, 0, 0, 30); fonteAbrir();
    pronto = 1; ack = -1; posicao = 0; firmar();
    player_encerrar_fonte();
    duracao = 1800;
    abrirComMeta("fixture-aviso-pergunta", "movie", 34, 0, 0, 30); fonteAbrir();
    pronto = 1; ack = 1; quadro(); quadro();
    assert(player_retomar_pergunta_aberta());
    player_encerrar(); }
  puts("ok troca de fonte no meio nao pergunta de novo, nem depois de uma falha");

  // O aviso de 120 s do debrid nao apaga o ponto de um titulo curto, com ou sem
  // minutagem no catalogo (acima de 12 min o proprio player para o aviso). Uma obra de 2 min de verdade continua gravando.
  for (int min = 11; min >= 0; min -= 11) {
    const char *id = min ? "fixture-aviso-curto" : "fixture-aviso-sem-meta";
    ProgRegistro r;
    assert(prog_gravar_local(id, 0, 0, 400, 660, -1));
    duracao = 120;
    abrirComMeta(id, "movie", 60, 0, 0, min); fonteAbrir();
    pronto = 1; ack = -1; posicao = 2; firmar();
    if (player_retomar_pergunta_aberta()) player_retomar_pergunta_responder(1);
    // Tocado ate o fim, dava o titulo por visto com 120 s de duracao.
    posicao = 116; assistir2s();
    assert(tocando && posicao > 118);
    player_encerrar();
    assert(prog_por_chave(id, &r) && r.posSeg == 400 && r.durSeg == 660);
  }
  { ProgRegistro r;
    duracao = 120;
    abrirComMeta("fixture-obra-2min", "movie", 0, 0, 0, 2); fonteAbrir();
    pronto = 1; ack = 1; posicao = 2; firmar(); assistir2s();
    player_encerrar();
    assert(prog_por_chave("fixture-obra-2min", &r) && r.durSeg == 120 && r.posSeg > 2);
    // A minutagem salva de OUTRO titulo nao vale para este.
    duracao = 7200;
    assert(prog_gravar_local("fixture-longo", 0, 0, 3600, 7200, -1));
    abrirComMeta("fixture-longo", "movie", 50, 0, 0, 0); fonteAbrir();
    pronto = 1; ack = 1; firmar(); player_encerrar();
    duracao = 2340;
    abrirComMeta("fixture-novo", "movie", 0, 0, 0, 0); fonteAbrir();
    pronto = 1; ack = 1; posicao = 2; firmar(); assistir2s();
    player_encerrar();
    assert(prog_por_chave("fixture-novo", &r) && r.durSeg == 2340 && r.posSeg > 2);
    duracao = 1800; }
  puts("ok aviso de 120 s nao apaga o progresso do titulo curto");
  puts("ok aviso de duração, Voltar e reabertura sem nova intervenção");

  testarCapitulos();
  SDL_Quit();
  puts("player Android P8: PASS (abre no ponto salvo; Retomar sem seek; Do inicio busca 0)");
  return 0;
}
