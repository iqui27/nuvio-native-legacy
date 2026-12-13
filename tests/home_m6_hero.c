#define main home_fixture_main
#define txt_bloco fixture_bloco
#include "home_layout.c"
#undef txt_bloco
#undef main

static GfxRect nome, sinopse;
float txt_bloco(TxtEstilo e, const char *s, int r, int g, int b, float x, float y,
                float w, float lead, float a, int max) {
  if (e == TXT_G52B) nome = (GfxRect){x, y, w, lead * max};
  if (e == TXT_M6_CORPO) sinopse = (GfxRect){x, y, w, lead * (strlen(s) < 20 ? 1 : max)};
  return fixture_bloco(e, s, r, g, b, x, y, w, lead, a, max);
}

int main(void) {
  CatItem item = {.titulo = "Titulo sem logo", .nota = 84};
  M6Hero h = {.item = &item, .meta = "Series", .alfa = 1};
  testeGrava = 1;
  for (int din = 0; din <= 1; din++)
    for (int foco = 0; foco <= 1; foco++)
      for (int longa = 0; longa <= 1; longa++)
        for (int dy = 0; dy >= -100; dy -= 10) {
          float cab = din ? M6_DIN_TOPO_HERO : M6_CAB_Y;
          h.base = m6BaseCopia(cab, dy, din);
          h.focoBotao = foco;
          h.logo = 0;
          h.sinopse = longa ? "Uma sinopse longa que ocupa as duas linhas disponiveis no destaque." : "Curta.";
          nome = sinopse = (GfxRect){0};
          nTesteRects = 0;
          m6_hero_coluna(&h);
          assert(nome.h > 0 && nome.y >= 0 && sinopse.h > 0);
          assert(nome.y + nome.h + 27 + 23 + 3 * 16 <= sinopse.y);
          int botao = 0;
          for (int i = 0; i < nTesteRects; i++) {
            GfxRect b = testeRects[i];
            if (b.w != 269 || b.h != 56) continue;
            assert(cab + (din ? dy : 0) - (b.y + b.h) == 24);
            assert(sinopse.y + sinopse.h < b.y);
            botao = 1;
          }
          assert(botao);
          h.logo = 1;
          h.logoAsp = 2;
          nTesteRects = 0;
          GfxRect anterior = sinopse;
          m6_hero_coluna(&h);
          assert(nTesteRects && testeRects[0].y == nome.y && testeRects[0].h == nome.h);
          assert(sinopse.y == anterior.y);
        }
  puts("ok M6: rodape, foco, movimento, titulo sem logo e sinopse curta/longa");
}
