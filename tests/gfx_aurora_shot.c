// Captura objetiva da primitiva Aurora em janela GL escondida.
// Prova compilação dos programas, cache do fundo parado, sensibilidade ao
// tempo, modo de efeitos mínimos e saída visual determinística.
#include "fluxo00_shot_common.h"
#include "gfx_aurora.h"
#include <stdint.h>

static uint64_t assinatura(void) {
  const size_t passo = SHOT_W * 4u;
  unsigned char *px = malloc(passo * SHOT_H);
  assert(px);
  glReadPixels(0, 0, SHOT_W, SHOT_H, GL_RGBA, GL_UNSIGNED_BYTE, px);
  uint64_t h = 1469598103934665603ull;
  for (size_t i = 0; i < passo * SHOT_H; i += 17) {
    h ^= px[i];
    h *= 1099511628211ull;
  }
  free(px);
  return h;
}

static GfxAurora parametros(void) {
  return (GfxAurora){
    .t = 3.25f, .viagem = 1.4f, .velocidade = .42f, .giro = -.08f,
    .x = .58f, .y = .46f, .intensidade = .92f, .luz = .62f,
    .acento = .35f, .estrelas = .82f
  };
}

static double ultimoMs;
static int desenhar(const GfxAurora *p) {
  GfxRect tela = {0, 0, SHOT_W, SHOT_H};
  int antes = gfx_n_rect;
  Uint64 inicio = SDL_GetPerformanceCounter();
  assert(gfx_aurora(tela, p, .96f));
  gfx_aurora_estrelas(tela, p, .9f);
  assert(gfx_aurora_marca((GfxRect){852, 402, 216, 216}, .28f, .16f, .72f, .92f));
  glFinish();
  ultimoMs = (double)(SDL_GetPerformanceCounter() - inicio) * 1000.0 / SDL_GetPerformanceFrequency();
  return gfx_n_rect - antes;
}

static int quadro(Fluxo00Shot s, const GfxAurora *p, Uint32 agora) {
  fluxo00_shot_quadro(s, agora);
  return desenhar(p);
}

int main(int argc, char **argv) {
  assert(argc == 2);
  Fluxo00Shot s = fluxo00_shot_iniciar("aurora-shot");
  gfx_definir_efeitos_minimos(0);
  GfxAurora p = parametros();

  int primeiro = quadro(s, &p, 1000);
  double msPrimeiro = ultimoMs;
  int parado = quadro(s, &p, 1016);
  double msParado = ultimoMs;
  uint64_t a = assinatura();
  int repetido = quadro(s, &p, 1033);
  uint64_t b = assinatura();
  assert(a == b);
  assert(parado < primeiro && repetido == parado);
  printf("cache: primeiro=%d parado=%d repetido=%d ms=%.2f/%.2f assinatura=%016llx\n",
         primeiro, parado, repetido, msPrimeiro, msParado, (unsigned long long)a);
  char caminho[1024];
  snprintf(caminho, sizeof caminho, "%s-01-completa.png", argv[1]);
  fluxo00_shot_png(s, caminho);

  p.t += .37f;
  p.viagem += .09f;
  quadro(s, &p, 1050);
  assert(assinatura() != a);

  fluxo00_shot_quadro(s, 1066);
  int antes = gfx_n_rect;
  GfxAurora zero = p;
  assert(gfx_aurora((GfxRect){0, 0, SHOT_W, SHOT_H}, &zero, 0));
  gfx_aurora_estrelas((GfxRect){0, 0, SHOT_W, SHOT_H}, &zero, 0);
  assert(gfx_aurora_marca((GfxRect){0, 0, 0, 0}, 0, 0, 0, 1));
  assert(gfx_n_rect == antes);

  gfx_definir_efeitos_minimos(1);
  p = parametros();
  quadro(s, &p, 1083);
  quadro(s, &p, 1100);
  uint64_t minima = assinatura();
  assert(minima != a);
  snprintf(caminho, sizeof caminho, "%s-02-minimos.png", argv[1]);
  fluxo00_shot_png(s, caminho);
  printf("minimos: assinatura=%016llx\n", (unsigned long long)minima);

  gfx_encerrar();
  assert(gfx_iniciar());
  gfx_definir_efeitos_minimos(1);
  quadro(s, &p, 1116);
  quadro(s, &p, 1133);
  assert(assinatura() == minima);
  assert(glGetError() == GL_NO_ERROR);
  printf("recontexto: programas e textura refeitos com a mesma assinatura\n");

  printf("gfx_aurora_shot: cache, tempo, alfa zero, efeitos mínimos, recontexto e capturas OK\n");
  fluxo00_shot_encerrar(s);
  return 0;
}
