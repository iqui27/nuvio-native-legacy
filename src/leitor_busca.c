// Ver leitor_busca.h.
#include "leitor_busca.h"
#include "busca.h"
#include "layout.h"
#include <stdio.h>
#include <string.h>

// `pedido` = id * 2 + ativar (0 = nenhum); `expostos` = bit por id publicado.
static SDL_atomic_t assinado, republicar, pedido, expostos;
static char ultimo[1024];

void leitor_busca_assinar(int ligado) {
  SDL_AtomicSet(&pedido, 0);
  SDL_AtomicSet(&expostos, 0);
  SDL_AtomicSet(&republicar, 1);
  SDL_AtomicSet(&assinado, ligado != 0);
}

int leitor_busca_assinado(void) { return SDL_AtomicGet(&assinado); }

int leitor_busca_pedir(int id, int ativar) {
  if (!leitor_busca_assinado() || id < BUSCA_CAMPO || id > BUSCA_CELULAR ||
      !(SDL_AtomicGet(&expostos) & (1 << id))) return 0;
  int novo = id * 2 + (ativar != 0), velho;
  do {
    velho = SDL_AtomicGet(&pedido);
    if ((velho & 1) && !ativar) return 0;
  } while (!SDL_AtomicCAS(&pedido, velho, novo));
  return 1;
}

// Os separadores do registro nao podem vir de dentro do texto digitado.
static void limpo(char *dst, size_t n, const char *s) {
  size_t i = 0;
  for (; s && s[i] && i + 1 < n; i++)
    dst[i] = s[i] == '\t' || s[i] == '\n' ? ' ' : s[i];
  dst[i] = 0;
}

static int fracao(float v, float total) {
  return (int)(v / total * LEITOR_BUSCA_ESCALA + 0.5f);
}

int leitor_busca_quadro(int frente, LeitorBuscaPublicar publicar) {
  if (!leitor_busca_assinado()) return 0;
  int p = SDL_AtomicSet(&pedido, 0), executou = 0;
  if (p && frente) executou = busca_acao_acessivel((BuscaAlvo)(p / 2), p & 1);

  BuscaBotao botoes[3];
  int n = frente ? busca_botoes_acessiveis(botoes) : 0;
  char dados[sizeof ultimo];
  size_t usado = 0;
  int ids = 0;
  dados[0] = 0;
  for (int i = 0; i < n; i++) {
    BuscaBotao b = botoes[i];
    char rotulo[128], valor[256];
    limpo(rotulo, sizeof rotulo, b.rotulo);
    limpo(valor, sizeof valor, b.valor);
    int escrito = snprintf(dados + usado, sizeof dados - usado, "%d\t%d\t%d\t%d\t%d\t%d\t%s\t%s\n",
                           (int)b.alvo, b.focado != 0,
                           fracao(b.limites.x, NV_TELA_W), fracao(b.limites.y, NV_TELA_H),
                           fracao(b.limites.x + b.limites.w, NV_TELA_W),
                           fracao(b.limites.y + b.limites.h, NV_TELA_H), rotulo, valor);
    if (escrito < 0 || (size_t)escrito >= sizeof dados - usado) { dados[usado] = 0; break; }
    usado += (size_t)escrito;
    ids |= 1 << b.alvo;
  }
  SDL_AtomicSet(&expostos, ids);
  if (SDL_AtomicSet(&republicar, 0) || strcmp(dados, ultimo)) {
    memcpy(ultimo, dados, usado + 1);
    publicar(dados);
  }
  return executou;
}
