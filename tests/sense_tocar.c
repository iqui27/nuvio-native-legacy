// O NUVIO SENSE PEDE PARA TOCAR: os tres pedidos passam pelo roteador real
// (app.c entra pelo include; pagina, trava, player e fonte guardada sao os do
// app). So a entrega da URL ao player e do teste.
//
//   1. "Do inicio" segurado pela trava de serie: "Assistir mesmo assim" abre o
//      mesmo episodio do inicio, nao do ponto salvo; Voltar descarta a
//      intencao e um "Retomar" segurado continua retomando, com a fonte
//      guardada.
//   2. "Retomar" com "Escolher a fonte ao reproduzir" e "Reusar o ultimo link"
//      ligados: a fonte guardada toca, como no card de Continuar assistindo.
//      "Do inicio" segue esperando a escolha, como o da pagina.
//   3. "Tentar de novo" do diagnostico: com o player aberto, a fonte da sessao
//      reabre no mesmo episodio (sem fonte, a busca recomeca); se o video
//      ainda toca, ela recarrega no lugar, sem nova busca; com o player ja
//      fechado, a pagina do titulo abre e retoma o episodio.
//
//   bash tests/sense_tocar.sh
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char urlDoPlayer[128];
static int entregas;
static void testeDefinirFonte(const char *u) {
  entregas++;
  snprintf(urlDoPlayer, sizeof urlDoPlayer, "%s", u ? u : "");
}
// A fonte guardada e de uma conta: sem login ela nunca tocaria.
static const char *testeUsuario(void) { return "conta"; }
#define sessao_usuario testeUsuario
#define player_definir_fonte testeDefinirFonte
// O pipeline de verdade nao existe aqui: o teste diz se ele aceita recarregar.
static int recargaAceita, recargas;
static int testeRecarregar(void) { recargas += recargaAceita; return recargaAceita; }
#define player_recarregar_vod testeRecarregar
#include "../src/app.c"
#undef player_recarregar_vod
#undef player_definir_fonte

// Fora do formato do IMDb: nenhum fio de rede sai para a ficha.
#define ID "nvteste-sense"
static CatItem serie;
static TravaPerfil perfisTv[2];

// Uma tecla na folha de espera, com ela ja assentada, e o fecho ate o fim.
static void folhaQuadros(int n) {
  while (n-- > 0) { travaui_atualizar(1.0f / 60.0f, SDL_GetTicks()); SDL_Delay(8); }
}
static void tecla(SDL_Keycode k) {
  SDL_Event ev;
  folhaQuadros(150);
  memset(&ev, 0, sizeof ev);
  ev.type = SDL_KEYDOWN; ev.key.keysym.sym = k;
  travaui_evento(&ev);
  ev.type = SDL_KEYUP;
  travaui_evento(&ev);
  folhaQuadros(150);
}
static void abrirPagina(void) {
  if (player_aberto()) player_encerrar();
  if (detail_aberto()) detail_fechar_seco();
  aguardandoFonte = 0; cwRetomar = 0; confPend.ativo = 0;
  cwTocarT = cwTocarE = 0;
  entregas = 0; urlDoPlayer[0] = 0;
  { HomeItem hi;
    memset(&hi, 0, sizeof hi);   // indice 0
    detail_abrir(&hi); }
  assert(detail_aberto() && detail_indice() == 0);
}
static void conferirPlayer(int ep, int doInicio) {
  int t = 0, e = 0;
  assert(player_aberto());
  player_episodio_atual(&t, &e);
  assert(t == 2 && e == ep);
  assert(player_sem_retomada() == doInicio);
  assert(player_shot_retomada_pct() == (doInicio ? 0 : 50));
}
// O pedido de fora para o episodio em andamento: "Do inicio" ou "Retomar".
static void pedir(int ep, int doInicio) {
  cwTocarT = 2; cwTocarE = ep;
  if (doInicio) detail_pedir_do_inicio();
  else detail_pedir_reproduzir();
  rotearDetalhe();
}

#define FONTE "https://guardada.example/s2e2.mp4"
static void gravarAjustes(const char *txt) {
  assert(dados_gravar("ajustes.txt", txt));
  ajustes_dir(getenv("NUVIO_DADOS"));
}
static void guardarFonte(int ep) {
  Stream g;
  char alvo[64];
  memset(&g, 0, sizeof g);
  snprintf(g.url, sizeof g.url, FONTE);
  cat_id_stream(0, 2, ep, alvo, sizeof alvo);
  fontevolta_guardar(alvo, sessao_usuario(), perfis_ativo(), &g, 0, SDL_GetTicks());
}
static void episodioAtual(int ep) {
  serie.episodio = ep;
  cat_definir(&serie, 1);
  abrirPagina();
}

static void doInicioPelaTrava(void) {
  int perfis[2] = { 1, 2 }, it;
  char id[64];
  snprintf(perfisTv[0].nome, sizeof perfisTv[0].nome, "Teste");
  perfisTv[0].indice = 1; perfisTv[0].primario = 1;
  snprintf(perfisTv[1].nome, sizeof perfisTv[1].nome, "Outro");
  perfisTv[1].indice = 2;
  trava_definir_perfis(perfisTv, 2, 1);
  it = trava_criar(ID, "Serie", "", TRAVA_SEPARADOS, 0, perfis, 2);
  assert(it >= 0);
  snprintf(id, sizeof id, "%s", trava_i(it)->id);

  // Voltar na espera: nada toca e a intencao morre.
  abrirPagina();
  assert(travaui_segura(ID, 0, 2, 2, NULL, NULL));
  pedir(2, 1);
  assert(travaui_aberta() && !player_aberto());
  tecla(SDLK_ESCAPE);
  rotearDetalhe();
  assert(!travaui_aberta() && !player_aberto() && !confPend.ativo);
  puts("ok trava: Voltar descarta o pedido do inicio");

  // O botao da pagina nao diz o episodio: vale o do foco dela.
  detail_pedir_do_inicio();
  rotearDetalhe();
  assert(travaui_aberta() && !player_aberto());
  tecla(SDLK_RETURN);
  rotearDetalhe();
  conferirPlayer(2, 1);
  puts("ok trava: Do inicio da pagina liberado comeca do inicio");

  // Cada episodio liberado fica liberado: os proximos casos usam o seguinte.
  episodioAtual(3);
  pedir(3, 1);
  assert(travaui_aberta() && !player_aberto());
  tecla(SDLK_RETURN);
  rotearDetalhe();
  conferirPlayer(3, 1);
  puts("ok trava: Do inicio do Sense liberado comeca do inicio");

  episodioAtual(4);
  pedir(4, 0);
  assert(travaui_aberta() && !player_aberto() && !confPend.ativo);
  tecla(SDLK_RETURN);
  rotearDetalhe();
  conferirPlayer(4, 0);
  puts("ok trava: Retomar liberado segue do ponto salvo");

  // E a retomada segurada continua sendo retomada: toca a fonte guardada.
  gravarAjustes("escolherFonteManual 0\n");
  fontevolta_configurar(ajustes_link_reusar(), ajustes_link_prazo_s());
  guardarFonte(5);
  episodioAtual(5);
  cwRetomar = 1;
  pedir(5, 0);
  assert(travaui_aberta() && !player_aberto() && entregas == 0);
  tecla(SDLK_RETURN);
  rotearDetalhe();
  conferirPlayer(5, 0);
  assert(entregas == 1 && !strcmp(urlDoPlayer, FONTE));
  puts("ok trava: Retomar liberado toca a fonte guardada");
  trava_apagar(id);
  trava_definir_perfis(perfisTv, 1, 1);
  episodioAtual(2);
}

static void retomarComFonteGuardada(void) {
  gravarAjustes("escolherFonteManual 0\n");
  assert(ajustes_fonte_manual() && ajustes_link_reusar());
  fontevolta_configurar(ajustes_link_reusar(), ajustes_link_prazo_s());

  guardarFonte(2);
  abrirPagina();
  pedir(2, 0);
  assert(player_aberto() && entregas == 0);
  puts("ok fonte: pedido comum espera a escolha");

  abrirPagina();
  senseTocarNaPagina(0, PED_RETOMAR, 2, 2);
  rotearDetalhe();
  conferirPlayer(2, 0);
  assert(entregas == 1 && !strcmp(urlDoPlayer, FONTE) && !cwRetomar);
  puts("ok fonte: Retomar pelo Sense toca a fonte guardada");

  guardarFonte(2);
  abrirPagina();
  senseTocarNaPagina(0, PED_INICIO, 2, 2);
  rotearDetalhe();
  conferirPlayer(2, 1);
  assert(entregas == 0);
  puts("ok fonte: Do inicio pelo Sense espera a escolha");
  gravarAjustes("escolherFonteManual 1\n");
  abrirPagina();
}

static void retomadaAutomaticaSoDoCw(void) {
  // #1307: o opt-in e a resposta permanente do card de Continuar assistindo.
  // O roteador real marca so essa origem; pagina comum e Do inicio nao herdam.
  gravarAjustes("cwRetomarAutoLocal 1\n");
  assert(ajustes_cw_retomar_auto());

  abrirPagina();
  senseTocarNaPagina(0, PED_RETOMAR, 2, 2);
  rotearDetalhe();
  conferirPlayer(2, 0);
  assert(player_shot_retomar_perguntado());
  puts("ok retomada automatica: o pedido do card chega decidido");

  abrirPagina();
  pedir(2, 0);
  conferirPlayer(2, 0);
  assert(!player_shot_retomar_perguntado());
  puts("ok retomada automatica: o play comum da pagina nao chega decidido");

  abrirPagina();
  senseTocarNaPagina(0, PED_INICIO, 2, 2);
  rotearDetalhe();
  conferirPlayer(2, 1);
  assert(!player_shot_retomar_perguntado());
  puts("ok retomada automatica: Do inicio nao chega decidido");

  gravarAjustes("cwRetomarAutoLocal 0\n");
  assert(!ajustes_cw_retomar_auto());
  abrirPagina();
  senseTocarNaPagina(0, PED_RETOMAR, 2, 2);
  rotearDetalhe();
  conferirPlayer(2, 0);
  assert(!player_shot_retomar_perguntado());
  puts("ok retomada automatica desligada: o card nao chega decidido");
  abrirPagina();
  sensePedirNaPagina(0, PED_RETOMAR, 2, 2, 1);
  rotearDetalhe();
  conferirPlayer(2, 0);
  assert(player_shot_retomar_perguntado());
  puts("ok Retomar escolhido no Sense ja responde mesmo com o ajuste do card desligado");
  abrirPagina();
}

static void tentarDeNovo(void) {
  Stream g;
  char alvo[64];
  memset(&g, 0, sizeof g);
  snprintf(g.url, sizeof g.url, FONTE);

  // Sem fonte escolhida: volta a buscar.
  fontevolta_esquecer_tudo();
  abrirPagina();
  pedir(2, 0);
  assert(player_aberto());
  stream_definir_atual(-1);
  aguardandoFonte = 0;
  playerTentarDeNovo();
  assert(player_aberto() && aguardandoFonte == 1 && entregas == 0);
  puts("ok tentar: sem fonte, a busca recomeca");

  // Video de pe pela fonte guardada, que nao tem lugar na lista: recarrega no
  // lugar. Recusada a recarga, ou com o erro na tela, vale a busca.
  recargaAceita = 1; recargas = 0;
  aguardandoFonte = 0;
  senseTentarAberto();
  assert(recargas == 1 && player_aberto() && aguardandoFonte == 0 && entregas == 0);
  recargaAceita = 0;
  senseTentarAberto();
  assert(recargas == 1 && aguardandoFonte == 1);
  recargaAceita = 1;
  aguardandoFonte = 0;
  player_erro_fonte();
  assert(player_fonte_falhou());
  senseTentarAberto();
  assert(recargas == 1 && aguardandoFonte == 1 && !player_fonte_falhou());
  recargaAceita = 0;
  puts("ok tentar: video de pe recarrega no lugar; recusado ou com erro, busca");

  // Com fonte: a mesma reabre, no mesmo episodio e no ponto salvo.
  cat_id_stream(0, 2, 2, alvo, sizeof alvo);
  stream_definir_alvo(alvo);
  stream_definir_lista(&g, 1);
  stream_definir_atual(0);
  aguardandoFonte = 0;
  playerTentarDeNovo();
  conferirPlayer(2, 0);
  assert(entregas == 1 && !strcmp(urlDoPlayer, FONTE) && stream_atual() == 0);
  puts("ok tentar: a fonte da sessao reabre no ponto salvo");

  // Player fechado e outra pagina nenhuma: o titulo da sessao volta a tocar.
  player_encerrar();
  detail_fechar_seco();
  for (int i = 0; i < 120 && detail_aberto(); i++) detail_atualizar(1.0f / 60.0f, SDL_GetTicks());
  assert(!player_aberto() && !detail_aberto());
  aguardandoFonte = 0;
  senseTentarFechado();
  assert(detail_aberto() && detail_indice() == 0);
  rotearDetalhe();
  conferirPlayer(2, 0);
  puts("ok tentar: com o player fechado, a pagina abre e retoma");
}

int main(void) {
  const char *dados = getenv("NUVIO_DADOS");
  assert(dados && dados[0]);
  dados_iniciar(dados);
  ajustes_dir(dados);
  ajustes_iniciar();
  layout_modo_definir(0);
  layout_tela_definir(1920, 1080);
  snprintf(serie.imdb, sizeof serie.imdb, ID);
  snprintf(serie.tipo, sizeof serie.tipo, "series");
  snprintf(serie.titulo, sizeof serie.titulo, "Serie");
  snprintf(serie.poster, sizeof serie.poster, "poster.png");
  serie.progresso = 50; serie.temporada = 2; serie.episodio = 2; serie.restanteMin = 22;
  serie.temporadas[0] = 1; serie.temporadas[1] = 2; serie.nTemporadas = 2;
  cat_definir(&serie, 1);
  doInicioPelaTrava();
  retomarComFonteGuardada();
  retomadaAutomaticaSoDoCw();
  tentarDeNovo();
  puts("sense_tocar: ok");
  return 0;
}
