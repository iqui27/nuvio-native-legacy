// Controle → player → faixas → tradução → segunda legenda. O vídeo e os
// transportes são locais. As três respostas só avançam quando o teste libera.
#define video_pos videoPosicaoTeste
#define video_buscar videoBuscarTeste
#define video_pronto videoProntoTeste
#define video_url_atual videoUrlTeste
#include "../src/player.c"
#include "dados.h"
#include "farolsinal.h"
#include "farolconsent.h"
#include "ialegenda.h"
#include <assert.h>
#include <stdatomic.h>

static double posicao = 12;
static int saltos;
double videoPosicaoTeste(void) { return posicao; }
int videoProntoTeste(void) { return 1; }
const char *videoUrlTeste(void) { return "http://127.0.0.1/filme"; }
void videoBuscarTeste(double alvo) { saltos++; posicao = alvo; }

char *controleBaixarLegenda(const char *url, int segundos, long *n) {
  (void)url; (void)segundos;
  const char *s = "1\n00:00:08,000 --> 00:00:30,000\nWe never planned to come back here.\n\n";
  *n = (long)strlen(s);
  return strdup(s);
}

static atomic_int pedidos, liberar[4], respondeu[4];
static char *traduzir(const char *url, int segundos, const char *const *cab, const char *corpo, int *http) {
  (void)url; (void)segundos; (void)cab; (void)corpo;
  int n = ++pedidos;
  assert(n >= 1 && n <= 3);
  for (int i = 0; i < 2500 && !liberar[n]; i++) SDL_Delay(2);
  assert(liberar[n]);
  *http = n == 2 ? 503 : 200;
  respondeu[n] = 1;
  if (n == 2) return strdup("{\"erro\":\"traducao desligada\"}");
  return strdup(n == 1 ? "{\"falas\":{\"t0\":\"Primeira\"}}" : "{\"falas\":{\"t0\":\"No trecho novo\"}}");
}

static void controle(SDL_Keycode k) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN; e.key.keysym.sym = k; e.key.timestamp = SDL_GetTicks();
  player_evento(&e);
  e.type = SDL_KEYUP;
  player_evento(&e);
}

static void quadroTraducao(void) {
  faixas_atualizar(.016f, SDL_GetTicks());
  SDL_Delay(2);
}

static void esperarPedido(int n) {
  for (int i = 0; i < 500 && pedidos < n; i++) quadroTraducao();
  assert(pedidos == n);
}

static void esperarFala(const char *texto) {
  LegendaCue c;
  for (int i = 0; i < 500; i++) {
    quadroTraducao();
    if (legenda2_cues(player_posicao_legenda_efetiva(), &c, 1) && !strcmp(c.texto, texto)) return;
  }
  fprintf(stderr, "Fala ausente: %s, estado %d\n", texto, ialegtrad_disponibilidade());
  abort();
}

int main(void) {
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
  assert(getenv("NUVIO_DADOS"));
  dados_iniciar("deploy/app");
  ajustes_dir(getenv("NUVIO_DADOS")); ajustes_iniciar();
  farolconsent_pasta(getenv("NUVIO_DADOS"));
  farolsinal_iniciar(); farolsinal_definir_recomendar(1);
  ialegenda_definir_ativo(1);
  ialegenda_definir_url("https://worker.teste.invalid");
  ialegenda_definir_sem_auth(1);
  ialegenda_definir_poster(traduzir);
  assert(farolconsent_definir(FAROL_CONSENT_SIM));
  aberto = comVideo = visivel = barraFoco = duracaoReal = 1;
  anim = entrada = 1.0f; duracaoSeg = 300; posSeg = posVis = (float)posicao;
  legenda_carregar_idioma("https://worker.teste.invalid/filme.srt", "en", NULL, NULL);
  for (int i = 0; i < 500 && !legenda_ingles_ativa(); i++) SDL_Delay(2);
  assert(ialegtrad_permitir(1));

  // A posição da prévia nunca dispara um lote. Voltar mantém o instante anterior.
  controle(SDLK_RIGHT);
  for (int i = 0; i < 30; i++) quadroTraducao();
  assert(player_buscando() && !pedidos && posSeg > 12);
  controle(SDLK_ESCAPE);
  assert(!player_buscando() && !saltos && posSeg == 12);
  esperarPedido(1);
  controle(SDLK_RIGHT);
  for (int i = 0; i < 30; i++) quadroTraducao();
  assert(player_buscando() && pedidos == 1 && !respondeu[1]);
  controle(SDLK_ESCAPE); liberar[1] = 1;
  esperarFala("Primeira");
  assert(!player_buscando() && !saltos && pedidos == 1);

  // O servidor responde à busca anterior depois da nova. Não pode desativar
  // a tradução do destino, nem substituir o texto já exibido.
  assert(ialegtrad_permitir(0) && ialegtrad_permitir(1));
  esperarPedido(2);
  controle(SDLK_RIGHT);
  for (int i = 0; i < 30; i++) quadroTraducao();
  assert(pedidos == 2 && !respondeu[2] && player_buscando());
  controle(SDLK_RETURN);
  assert(!player_buscando() && saltos == 1 && posicao > 12);
  liberar[3] = 1;
  esperarFala("No trecho novo");
  assert(respondeu[3] && !respondeu[2]);
  liberar[2] = 1;
  for (int i = 0; i < 500 && !respondeu[2]; i++) quadroTraducao();
  for (int i = 0; i < 30; i++) quadroTraducao();
  assert(respondeu[2] && pedidos == 3 && ialegtrad_disponibilidade() == IALEGTRAD_ATIVA);
  esperarFala("No trecho novo");
  ialegtrad_permitir(0);
  legenda2_encerrar();
  legenda_desligar();
  legenda_pre_reiniciar();
  SDL_Quit();
  puts("PASS controle: prévia sem envio, Voltar preserva o lote, OK ignora 503 atrasado");
  return 0;
}
