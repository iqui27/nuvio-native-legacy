// #797: regras das acoes de TV e espaco da linha de acoes no layout real.
#define main hero_identity_fixture_main
#include "heroidentidade_home.c"
#undef main
#include "hero_acoes.h"

static void testarAcoes(void) {
  CatItem filme = {.tipo = "movie", .imdb = "tt79001"};
  CatItem serie = {.tipo = "series", .imdb = "tt79002"};
  CatItem ep = {.tipo = "series", .imdb = "tt79002:2:4", .temporada = 2, .episodio = 4,
                .progresso = 50};
  CatItem catalogo[] = {filme, serie};
  cat_definir(catalogo, 2);
  int limite = ajustes_cw_concluido();
  HeroAcoes a = hero_acoes_tv(NULL, 1, 1, AJ_SALVOS_LOCAL, limite);
  assert(!a.verTitulo && !a.reproducao && !a.biblioteca);
  a = hero_acoes_tv(&filme, 0, 1, AJ_SALVOS_LOCAL, limite);
  assert(!a.verTitulo && !a.reproducao && !a.biblioteca);
  a = hero_acoes_tv(&filme, 1, 0, AJ_SALVOS_LOCAL, limite);
  assert(a.verTitulo && !a.reproducao && !a.biblioteca);
  a = hero_acoes_tv(&filme, 1, 1, AJ_SALVOS_LOCAL, limite);
  assert(a.verTitulo && a.reproducao == HERO_ASSISTIR && a.biblioteca == HERO_SALVAR);
  filme.progresso = limite - 1;
  a = hero_acoes_tv(&filme, 1, 1, -1, limite);
  assert(a.verTitulo && a.reproducao == HERO_CONTINUAR && !a.biblioteca);
  filme.progresso = limite;
  assert(hero_acoes_tv(&filme, 1, 1, AJ_SALVOS_LOCAL, limite).reproducao == HERO_ASSISTIR);
  a = hero_acoes_tv(&serie, 1, 1, AJ_SALVOS_LOCAL, limite);
  assert(a.verTitulo && !a.reproducao && a.biblioteca == HERO_SALVAR);

  // A copia de retomada nao esta no catalogo, somente a serie de origem.
  assert(cat_definir_na_lista_na_fonte_imdb(serie.imdb, 1, AJ_SALVOS_TRAKT) == 1);
  a = hero_acoes_tv(&ep, 1, 1, AJ_SALVOS_TRAKT, limite);
  assert(a.verTitulo && a.reproducao == HERO_CONTINUAR && a.biblioteca == HERO_SALVO);
  assert(hero_acoes_tv(&ep, 1, 1, AJ_SALVOS_SIMKL, limite).biblioteca == HERO_SALVAR);
  assert(cat_definir_na_lista_na_fonte_imdb(ep.imdb, 0, AJ_SALVOS_TRAKT) == 1);
  assert(hero_acoes_tv(&ep, 1, 1, AJ_SALVOS_TRAKT, limite).biblioteca == HERO_SALVAR);
  ep.progresso = limite;
  assert(!hero_acoes_tv(&ep, 1, 1, AJ_SALVOS_LOCAL, limite).reproducao);
  ep.progresso = 0;
  assert(hero_acoes_tv(&ep, 1, 1, AJ_SALVOS_LOCAL, limite).reproducao == HERO_ASSISTIR);
  ep.imdb[0] = 0;
  a = hero_acoes_tv(&ep, 1, 1, AJ_SALVOS_LOCAL, limite);
  assert(a.verTitulo && !a.reproducao && !a.biblioteca);
  puts("PASS: Hero TV opcional, retomada e biblioteca por titulo e fonte");
}

static void testarLayout(void) {
  const float bases[] = {NV_SHELF_TOP - NV_HERO_COPY_GAP - 24,
                         NV_PAD_BANNER_H - NV_PAD_TEXTO_BASE,
                         NV_DIN_HERO_H - NV_DIN_TEXTO_BASE};
  const float logos[] = {NV_LOGO_HERO_H, NV_PAD_LOGO_H, NV_DIN_LOGO_H};
  for (int tamanho = 0; tamanho < 3; tamanho++) {
    assert(ajustes_shot_valor("heroSizeLocal", tamanho));
    assert(ajustes_hero_tamanho() == tamanho);
    float sinH = 2 * heroSinEntrelinha();
    for (int lay = 0; lay < 3; lay++) {
      float base = bases[lay], bh = NV_HERO_BOTAO_COMPACTO_H;
      float gap = lay == 0 ? NV_HOME_HERO_BOTAO_GAP : 22;
      float topo = lay == 2 ? 54 : 24;
      HeroCopyLayout p = heroCopyLayout(base, sinH, 1, 1, 0, logos[lay], bh, gap, topo, 1, 0);
      assert(p.logo + p.logoHeight + gap <= p.meta + 0.01f);
      assert(p.meta + heroMetaLinha() <= p.secondary);
      assert(p.secondary + heroSecLinha() <= p.synopsis);
      assert(p.synopsis + sinH + gap <= p.action + 0.01f);
      assert(fabsf(p.action + bh - base) < 0.01f);
      if (lay == 0) {
        HeroCopyLayout off = heroCopyLayout(base, sinH, 1, 1, 0, logos[lay], bh, gap, topo, 0, 0);
        assert(fabsf(off.synopsis + sinH - base) < 0.01f);
        assert(fabsf(off.logoHeight - p.logoHeight) < 0.01f);
        assert(off.logo > p.logo);
      }
    }
  }
  puts("PASS: linha de acoes em tres layouts e tres tamanhos do destaque");
}

int main(void) {
  testarAcoes();
  testarLayout();
  return 0;
}
