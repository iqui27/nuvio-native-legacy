// Desempate local com relógio determinístico. Exercita o observador de rede
// do app, a extração de origem e a classificação de avisos reais.
#define SDL_MAIN_HANDLED
#include "playhistorico.h"
#include "redemarca.h"
#include "streams.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint64_t agora = 100, perfil = 1, rede = 1;
static Stream fontes[3];
static long pontos[3];
static signed char grupo[3];
static unsigned char acima[3], excl[3];

uint64_t streamfit_agora_ms(void) { return agora; }
void streamfit_rede(uint64_t chave) { (void)chave; }
uint64_t perfis_sessao_geracao(void) { return perfil; }
const char *stream_edicao(const Stream *s) { return s->rotulo[0] ? s->rotulo : NULL; }

static void preparar(void) {
  redemarca_observar(++rede, 1);
  memset(fontes, 0, sizeof fontes);
  for (int i = 0; i < 3; i++) {
    Stream *s = &fontes[i];
    s->altura = 1080; s->addonIdentidade = 7;
    s->tamanhoBytes = UINT64_C(5000000000); s->arquivoReal = 1;
    strcpy(s->arquivo, "Show.S01E01.1080p.mkv");
    strcpy(s->container, "mkv"); strcpy(s->audioIdiomas, "pt,en");
    snprintf(s->url, sizeof s->url, "https://cdn%d.invalid/1.mkv?auth=old", i);
    pontos[i] = 20000; grupo[i] = acima[i] = excl[i] = 0;
  }
}

static void medir(int i, unsigned ms, int vezes) {
  for (int k = 0; k < vezes; k++) {
    playhistorico_abrir(&fontes[i], fontes[i].url);
    if (ms) {
      playhistorico_quadro(ms);
      playhistorico_quadro(59000); // segundo evento da mesma abertura
      agora += 30000 + ms;
    } else agora += 100;
    playhistorico_resultado(ms != 0);
    unsigned rev = playhistorico_revisao();
    playhistorico_resultado(0);
    assert(playhistorico_revisao() == rev);
  }
}

static int escolha(int preferida) {
  int ordem[] = {0, 1};
  playhistorico_ordenar(fontes, ordem, 2, preferida, pontos, grupo, acima, excl);
  assert(ordem[0] + ordem[1] == 1);
  return ordem[0];
}

static void politica(void) {
  preparar();
  assert(escolha(-1) == 0);
  medir(0, 2400, 3); medir(1, 900, 2);
  assert(escolha(-1) == 0);
  medir(1, 10000, 1); // a mediana resiste a este pico
  assert(escolha(-1) == 1);
  assert(escolha(0) == 0 && escolha(1) == 0);
  pontos[1]--; assert(escolha(-1) == 0); pontos[1]++;
  grupo[1] = 1; assert(escolha(-1) == 0); grupo[1] = 0;
  grupo[0] = grupo[1] = -1; assert(escolha(-1) == 0); grupo[0] = grupo[1] = 0;
  acima[0] = 1; assert(escolha(-1) == 0); acima[0] = 0;
  excl[1] = 1; assert(escolha(-1) == 0); excl[1] = 0;
  excl[0] = 1; assert(escolha(-1) == 0); excl[0] = 0;
  int ordem[] = {0, 2, 1};
  playhistorico_ordenar(fontes, ordem, 3, -1, pontos, grupo, acima, excl);
  assert(ordem[0] == 0 && ordem[1] == 2 && ordem[2] == 1); // desconhecida no meio
  medir(2, 2700, 3);
  playhistorico_ordenar(fontes, ordem, 3, -1, pontos, grupo, acima, excl);
  assert(ordem[0] == 1 && ordem[1] == 0 && ordem[2] == 2);
  assert(pontos[0] == pontos[1] && pontos[1] == 20000);
}

static void equivalencia(void) {
  preparar(); medir(0, 2400, 3); medir(1, 900, 3);
  // Outro título, outros tokens. A rota não usa caminhos, URLs nem o título.
  for (int i = 0; i < 2; i++) {
    strcpy(fontes[i].arquivo, "Show.S01E02.1080p.mkv");
    fontes[i].tamanhoBytes++;
    snprintf(fontes[i].url, sizeof fontes[i].url, "https://cdn%d.invalid/2.mkv?auth=new", i);
  }
  assert(escolha(-1) == 1);
  Stream *b = &fontes[1], limpa = *b;
#define PRESERVA(mudanca) do { mudanca; assert(escolha(-1) == 0); *b = limpa; } while (0)
  PRESERVA(b->altura = 720);
  PRESERVA(b->tamanhoBytes++);
  PRESERVA(b->arquivoReal = 0);
  PRESERVA(strcpy(b->arquivo, "outro.mkv"));
  PRESERVA(strcpy(b->audioIdiomas, "en"));
  PRESERVA(strcpy(b->legendaIdiomas, "en"));
  PRESERVA(strcpy(b->rotulo, "Extended"));
  PRESERVA(b->filtro.valores[FONTEFILTRO_AUDIO] = 1);
  PRESERVA(b->dolbyVision = 1);
  PRESERVA(b->dolbyAtmos = 1);
  PRESERVA(b->mp4 = 1);
  PRESERVA(b->emCache = 1);
  PRESERVA(b->conferencia++);
  PRESERVA(b->addonIdentidade++);
  PRESERVA(b->filtro.naoVod = 1);
  PRESERVA(b->debridServico = 1);
  PRESERVA(b->urlP2P = 1);
  PRESERVA(b->usenet = 1);
  PRESERVA(b->foraCache = 1);
  PRESERVA(strcpy(b->infoHash, "hash"));
  PRESERVA(strcpy(b->bingeGroup, "jellyfin|server"));
  PRESERVA(strcpy(b->bingeGroup, "nuvio-plugin|test"));
  PRESERVA(strcpy(b->url, "https://cdn1.invalid/downloading.mp4"));
  PRESERVA(strcpy(b->url, "https://cdn1.invalid/data.nzb"));
#undef PRESERVA
  fontes[0].arquivoReal = fontes[1].arquivoReal = 0;
  assert(escolha(-1) == 0);
  strcpy(fontes[0].videoHash, "0000000000000000"); strcpy(b->videoHash, fontes[0].videoHash);
  assert(escolha(-1) == 0);
  strcpy(fontes[0].videoHash, "0123456789abcdef"); strcpy(b->videoHash, fontes[0].videoHash);
  assert(escolha(-1) == 1);
  b->videoHash[0] = '1'; assert(escolha(-1) == 0);
  b->videoHash[0] = '0';
  fontes[0].filtro.valores[FONTEFILTRO_ENCODE] = b->filtro.valores[FONTEFILTRO_ENCODE] = 4;
  assert(escolha(-1) == 0); // histórico do outro codec
}

static void confianca(void) {
  preparar(); medir(0, 1000, 3); medir(1, 550, 3);
  assert(escolha(-1) == 0); // ganho absoluto insuficiente
  preparar(); medir(0, 4000, 3); medir(1, 3150, 3);
  assert(escolha(-1) == 0); // ganho relativo insuficiente
  preparar(); medir(0, 2000, 3); medir(1, 1500, 3);
  assert(escolha(-1) == 1); // ambos no limite
  medir(1, 0, 1); assert(escolha(-1) == 0);
  medir(1, 900, 7); assert(escolha(-1) == 1); // falha saiu da janela
  preparar(); medir(0, 500, 2); medir(0, 0, 1); medir(1, 900, 3);
  assert(escolha(-1) == 0);
  medir(0, 0, 1); assert(escolha(-1) == 1);
  medir(2, 1200, 48); assert(escolha(-1) == 0); // limite global
}

static void contexto(void) {
  preparar(); medir(0, 2400, 3); medir(1, 900, 3);
  unsigned rev = playhistorico_revisao();
  assert(escolha(-1) == 1);
  agora += 6 * 3600 * 1000;
  assert(playhistorico_revisao() != rev && escolha(-1) == 0);
  medir(0, 2400, 3); medir(1, 900, 3);
  agora--; assert(escolha(-1) == 0);
  medir(0, 2400, 3); medir(1, 900, 3);
  perfil++; assert(escolha(-1) == 0);
  medir(0, 2400, 3); medir(1, 900, 3);
  redemarca_observar(++rede, 0);
  assert(escolha(-1) == 0);
  rev = playhistorico_revisao();
  medir(0, 2400, 3); medir(1, 900, 3);
  assert(playhistorico_revisao() == rev); // observador sem rede
  redemarca_observar(++rede, 1);
  assert(escolha(-1) == 0);
  playhistorico_abrir(&fontes[0], fontes[0].url);
  playhistorico_quadro(1200); redemarca_observar(++rede, 1);
  playhistorico_resultado(1);
  medir(0, 2400, 2); medir(1, 900, 3);
  assert(escolha(-1) == 0);
  medir(0, 2400, 1); assert(escolha(-1) == 1);
}

static void eventosInvalidos(void) {
  preparar();
  unsigned rev = playhistorico_revisao();
  playhistorico_abrir(&fontes[0], fontes[1].url);
  playhistorico_resultado(0);
  playhistorico_abrir(&fontes[0], fontes[0].url);
  playhistorico_quadro(1500); playhistorico_abrir(NULL, NULL); playhistorico_resultado(0);
  playhistorico_abrir(&fontes[0], fontes[0].url);
  playhistorico_resultado(1); // sem imagem
  playhistorico_abrir(&fontes[0], fontes[0].url);
  playhistorico_quadro(60001); playhistorico_resultado(1);
  strcpy(fontes[0].url, "https://user:pass@cdn0.invalid/1");
  medir(0, 2400, 1);
  assert(playhistorico_revisao() == rev);
}

int main(void) {
  politica(); equivalencia(); confianca(); contexto(); eventosInvalidos();
  puts("playhistorico: equivalência, preferência, latência, estabilidade, expiração e isolamento OK");
  return 0;
}
