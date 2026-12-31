// O mesmo APK compila suporte ao toque e pode trocar de interface em execucao.
// Usar a selecao real de layout e o predicado chamado na pintura da Home.
#include <assert.h>
#include <stdio.h>
#include "../src/layout.c"
#include "../src/home.c"

static int m6;
int m6_ativo(void) { return m6; }

static float escala;
static int tamanho;
float gfx_escala_tela_txt(void) { return escala; }
int ajustes_hero_tamanho(void) { return tamanho; }
float ajustes_hero_escala_info(void) {
  const float fatores[] = { 1.0f, 1.15f, 1.30f };
  return fatores[tamanho];
}
float sinopse_entrelinha(TxtEstilo estilo, float linha) { (void)estilo; return linha; }

// O destaque Dinamico reserva a altura da acao ate durante a rolagem.
// Na Moderna o espaco pode recolher, mantendo o tamanho do logo.
static void conferirBloco(void) {
  const float escalas[] = { .85f, 1, 1.2f };
  const float base = NV_DIN_HERO_H - NV_DIN_TEXTO_BASE;
  const float btn = NV_HERO_BOTAO_COMPACTO_H, gap = 22.0f;
  int casos = 0;
  for (int e = 0; e < 3; ++e) {
    escala = escalas[e];
    for (tamanho = 0; tamanho <= 2; ++tamanho) {
      for (int bits = 0; bits < 32; ++bits) {
        int meta = bits & 1, sec = bits & 2;
        float chamada = bits & 4 ? 34 : 0;
        float amigos = bits & 8 ? 40 : 0;
        float sin = bits & 16 ? 3 * (30.0f + 4.0f * tamanho) : 0;
        float hLogo = -1;
        for (int passo = 0; passo <= 10; ++passo) {
          float slot = passo / 10.0f;
          HeroCopyLayout p = heroCopyLayout(base, sin, meta, sec, chamada, 200,
                                           btn, gap, 128, slot, amigos);
          if (!passo) hLogo = p.logoHeight;
          assert(fabsf(p.logoHeight - hLogo) < .01f);
          assert(p.logo >= 127.99f && p.logo + p.logoHeight < p.caption);
          assert(p.caption + chamada / escala <= p.friends + .01f);
          assert(p.friends + amigos / escala <= p.meta + .01f);
          assert(p.meta + (meta ? heroMetaLinha() / escala : 0) <= p.secondary + .01f);
          assert(p.secondary + (sec ? heroSecLinha() / escala : 0) <= p.synopsis + .01f);
          assert(fabsf(p.action - (p.synopsis + sin + gap / escala)) < .01f);
          if (!passo) assert(fabsf(p.synopsis + sin - base) < .01f);
          if (passo == 10) assert(fabsf(p.action + btn / escala - base) < .01f);
          ++casos;
        }
      }
    }
  }
  tamanho = 0;
  escala = 1;
  assert(casos == 3168);
  printf("PASS bloco do destaque %d\n", casos);
}

static void verificar(int tv) {
  assert(layout_tv_ativo() == tv);
  for (m6 = 0; m6 <= 1; ++m6) {
    assert(!luzB(HOME_LAYOUT_MODERNA));
    assert(!luzB(HOME_LAYOUT_PADRAO));
    assert(luzB(HOME_LAYOUT_DINAMICA) == (tv && !m6));
  }
  m6 = 0;
}

int main(void) {
  layout_tela_definir(1920, 1080);
#ifdef NV_DESKTOP_UI
  layout_janela_definir(1280, 800);
  verificar(0);
  conferirBloco();
  layout_janela_definir(390, 844);
  verificar(0);
  layout_janela_definir(1280, 800);
  verificar(0);
#else
  layout_modo_definir(layout_modo_resolver(2, 0));
  verificar(1);
  conferirBloco();
#ifdef NV_TOUCH_UI
  layout_modo_definir(layout_modo_resolver(1, 0));
  verificar(0);
  layout_tela_definir(1080, 1920);
  verificar(0);
  layout_tela_definir(1920, 1080);
  layout_modo_definir(layout_modo_resolver(0, 1));
  verificar(1);
  layout_modo_definir(layout_modo_resolver(2, 1));
  verificar(0);
  layout_modo_definir(layout_modo_resolver(2, 0));
  verificar(1);
#endif
  layout_tela_definir(1280, 720);
  verificar(1);
  layout_tela_definir(3840, 2160);
  verificar(1);
#endif
  puts("PASS home_luz_tv");
  return 0;
}
