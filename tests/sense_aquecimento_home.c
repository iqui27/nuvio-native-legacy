// Onda 3 Lote B — offline recomposicao da Home por farol_gosto_atualizado() -> desc_recompor_farol().
#define main farol_home_suite_main
#include "farol_home.c"
#undef main

int main(void) {
  CatItem lote[36];
  CatFileira fls[3];
  const char *gens[6] = { "Acao", "Drama", "Comedia", "Fantasia", "Ficcao", "Suspense" };

  nvt_set(dirDados, sizeof dirDados, "/nuvio-sense-aq-home-XXXXXX");
  assert(mkdtemp(dirDados) != NULL);
  desc_tmdb(dirDados);
  farol_teste_relogio(fakeS);
  farol_teste_home_visivel(fakeVis);
  T_now = 1770000000LL;
  farol_sessao_reiniciar();
  farolgosto_iniciar(&T_g, 1);
  cat_definir_tudo(NULL, 0, NULL, 0);

  // Publica catalogo offline com 36 itens (3 fileiras regulares de 12 itens)
  memset(lote, 0, sizeof lote);
  memset(fls, 0, sizeof fls);
  for (int i = 0; i < 36; i++) {
    snprintf(lote[i].imdb, sizeof lote[i].imdb, "tt710%04d", i + 1);
    snprintf(lote[i].tipo, sizeof lote[i].tipo, "movie");
    snprintf(lote[i].titulo, sizeof lote[i].titulo, "Catalogo %d", i + 1);
    snprintf(lote[i].genero, sizeof lote[i].genero, "%s", gens[i % 6]);
    snprintf(lote[i].meta, sizeof lote[i].meta, "2021 · 100 min");
    lote[i].nota = 84;
    lote[i].tmdb = 700 + i;
  }
  for (int r = 0; r < 3; r++) {
    snprintf(fls[r].chave, sizeof fls[r].chave, "addon_%d", r);
    snprintf(fls[r].titulo, sizeof fls[r].titulo, "Addon %d", r);
    snprintf(fls[r].base, sizeof fls[r].base, "https://addon.example");
    snprintf(fls[r].catId, sizeof fls[r].catId, "cat_%d", r);
    fls[r].ini = r * 12;
    fls[r].n = 12;
  }
  cat_definir_tudo(lote, 36, fls, 3);
  assert(cat_n_fileiras() == 3);

  // Sem calibracao (T_g frio): nenhuma fileira farol_ ainda
  farol_gosto_atualizado();
  for (int r = 0; r < cat_n_fileiras(); r++) {
    const CatFileira *cf = cat_fileira(r);
    assert(cf && strncmp(cf->chave, CAT_PREFIXO_FAROL, strlen(CAT_PREFIXO_FAROL)) != 0);
  }

  // Calibra 5 filmes de Acao em T_g e chama farol_gosto_atualizado() OFFLINE!
  unsigned seloAntes = farol_selo();
  unsigned revAntes = cat_revisao();
  for (int i = 0; i < 5; i++) {
    FarolGostoFicha gf;
    memset(&gf, 0, sizeof gf);
    gf.tmdb = 700 + i * 6;
    gf.tipo = FG_TIPO_FILME;
    gf.ano = 2021;
    gf.minutos = 100;
    gf.genero[0] = (int32_t)mapa_hash_nome("Acao");
    farolgosto_aplicar(&T_g, &gf, FG_D_GOSTOU, (uint16_t)((T_now - 1767225600LL) / 86400), 0, 1);
  }
  farol_gosto_atualizado();

  assert(farol_selo() > seloAntes);
  assert(cat_revisao() > revAntes);
  int achouFarol = 0;
  for (int r = 0; r < cat_n_fileiras(); r++) {
    const CatFileira *cf = cat_fileira(r);
    if (cf && !strncmp(cf->chave, CAT_PREFIXO_FAROL, strlen(CAT_PREFIXO_FAROL))) {
      assert(cf->farolSelo == farol_selo());
      assert(cf->n >= 6);
      achouFarol = 1;
    }
  }
  assert(achouFarol == 1);

  // Agendamento em segundo plano drena no passo principal
  unsigned seloFundoAntes = farol_selo();
  farol_gosto_atualizado_fundo();
  assert(farol_selo() > seloFundoAntes);
  desc_sessao_passo();
  achouFarol = 0;
  for (int r = 0; r < cat_n_fileiras(); r++) {
    const CatFileira *cf = cat_fileira(r);
    if (cf && !strncmp(cf->chave, CAT_PREFIXO_FAROL, strlen(CAT_PREFIXO_FAROL))) {
      assert(cf->farolSelo == farol_selo());
      achouFarol = 1;
    }
  }
  assert(achouFarol == 1);

  rmdir(dirDados);
  printf("sense_aquecimento_home: ok\n");
  return 0;
}
