// "ADIAR POR 7 DIAS" na home e no catalogo de verdade: o app inteiro menos
// main.c, com home.c incluido aqui. O adiamento e so um filtro da fileira: o
// item e o ponto ficam no catalogo, fonte das outras copias.
#include "../src/home.c"
#include "dados.h"
#include <assert.h>

static long long agoraMs = 1798000000000LL;
static long long relogioMs(void) { return agoraMs; }
static Uint32 relogio = 1000;
static void quadro(void) { relogio += 16; sincronizarFileiras(); }

static const Fileira *naHome(const char *chave) {
  int r;
  for (r = 0; r < nFileiras; r++) if (!strcmp(fileiras[r].chave, chave)) return &fileiras[r];
  return NULL;
}
static const char *card(const Fileira *f, int c) {
  const CatItem *it = cat_item(fileiraItemIndice(f, c));
  return it ? it->imdb : "";
}
static void conferir(const char *quando, const char *esperado) {
  const Fileira *cw = naHome("continue_watching");
  char tem[200] = "";
  int c;
  for (c = 0; cw && c < cw->n; c++) {
    if (c) strcat(tem, " ");
    strcat(tem, card(cw, c));
  }
  if (strcmp(tem, esperado)) {
    fprintf(stderr, "FALHOU %s: [%s], esperado [%s]\n", quando, tem, esperado);
    exit(1);
  }
  printf("ok  %s: [%s]\n", quando, tem);
}
// O lugar do titulo na fileira que a home desenha, ou -1.
static int naTela(const char *imdb) {
  const Fileira *cw;
  int c;
  quadro();
  cw = naHome("continue_watching");
  for (c = 0; cw && c < cw->n; c++) if (!strcmp(card(cw, c), imdb)) return c;
  return -1;
}
static void item(CatItem *it, const char *imdb, const char *tipo, int t, int e, int prog) {
  memset(it, 0, sizeof *it);
  snprintf(it->imdb, sizeof it->imdb, "%s", imdb);
  snprintf(it->titulo, sizeof it->titulo, "T %s", imdb);
  snprintf(it->tipo, sizeof it->tipo, "%s", tipo);
  it->temporada = t; it->episodio = e; it->progresso = prog;
}
// Um lote como o da rede ou do cache: o card em Continuar (`cw`) e uma copia
// sem ponto do titulo em outra fileira.
static void publicar(const CatItem *cw, const char *imdb, const char *tipo) {
  CatItem lote[2]; CatFileira fs[2]; int k = cw != NULL;
  memset(lote, 0, sizeof lote); memset(fs, 0, sizeof fs);
  if (k) lote[0] = *cw;
  snprintf(lote[k].imdb, sizeof lote[k].imdb, "%s", imdb);
  snprintf(lote[k].tipo, sizeof lote[k].tipo, "%s", tipo);
  if (k) { snprintf(fs[0].chave, sizeof fs[0].chave, "continue_watching"); fs[0].n = 1; }
  snprintf(fs[k].chave, sizeof fs[k].chave, "lista"); fs[k].ini = k; fs[k].n = 1;
  cat_definir_tudo(lote, k + 1, fs, k + 1);
}
static const CatItem *copia(void) { quadro(); return cat_item(naHome("lista")->ini); }
static CatItem remoto(const char *imdb, const char *tipo, int t, int e, int pct, long long ms) {
  CatItem c;
  memset(&c, 0, sizeof c);
  snprintf(c.imdb, sizeof c.imdb, "%s", imdb);
  snprintf(c.tipo, sizeof c.tipo, "%s", tipo);
  c.temporada = t; c.episodio = e; c.progresso = pct; c.retomadoMs = ms;
  c.restanteMin = pct ? 100 - pct : 0;
  return c;
}

int main(void) {
  static CatItem it[5];
  static CatFileira fs[2];
  const Fileira *lista;
  dados_iniciar("");
  prog_definir_relogio(relogioMs);
  ajustes_dir(getenv("NUVIO_DADOS"));
  fil_definir_limite(FIL_LIMITE_MAX);
  snprintf(fs[0].chave, sizeof fs[0].chave, "continue_watching");
  fs[0].ini = 0; fs[0].n = 3;
  snprintf(fs[1].chave, sizeof fs[1].chave, "lista");
  snprintf(fs[1].base, sizeof fs[1].base, "https://addon.invalid");
  snprintf(fs[1].catId, sizeof fs[1].catId, "top");
  fs[1].ini = 3; fs[1].n = 2;

  // Filme e serie com o mesmo numero do TMDB, e o catalogo sem mudar uma vez.
  assert(ajustes_shot_valor("heroSectionEnabled", 0));
  item(&it[0], "tt100", "movie", 0, 0, 40);
  item(&it[1], "tmdb:550", "movie", 0, 0, 30);
  item(&it[2], "tmdb:550:1:2", "series", 1, 2, 20);
  item(&it[3], "tt400", "movie", 0, 0, 0);
  item(&it[4], "tmdb:550", "movie", 0, 0, 0);
  for (int i = 0; i < 3; i++) it[i].retomadoMs = agoraMs - 1000 * (i + 1);
  cat_definir_tudo(it, 5, fs, 2);
  quadro();
  conferir("antes de adiar", "tt100 tmdb:550 tmdb:550:1:2");
  for (int r = 0; r < nFileiras; r++) if (!strcmp(fileiras[r].chave, "continue_watching")) foco.fileira = r;
  focoHero = 0; foco.coluna = foco.colunaLembrada[foco.fileira] = 1;
  quadro();
  { unsigned rev = cat_revisao();
    assert(prog_adiar_continuar("tmdb:550", "movie", it[1].retomadoMs));
    quadro();
    conferir("filme adiado, a serie de mesmo numero fica", "tt100 tmdb:550:1:2");
    // Contagem (o "1 / N") e foco: N cai e o foco fica no vizinho.
    assert(home_fileira_n("continue_watching") == 2 && home_coluna_focada() == 1);
    assert(!strcmp(home_fileira_focada(), "continue_watching"));
    // A copia na outra fileira fica, com o ponto.
    lista = naHome("lista");
    assert(lista && lista->n == 2 && !strcmp(card(lista, 1), "tmdb:550"));
    assert(cat_item(fileiraItemIndice(lista, 1))->progresso > 0);
    // O destaque automatico nao o oferece.
    for (int i = 0; i < heroNLista(); i++)
      assert(strcmp(cat_item(heroIdxEm(i))->imdb, "tmdb:550") || strcmp(cat_item(heroIdxEm(i))->tipo, "movie"));
    assert(heroNLista() > 0);
    prog_adiar_desfazer("tmdb:550", "movie");
    quadro();
    conferir("desfeito: no mesmo lugar", "tt100 tmdb:550 tmdb:550:1:2");
    // Todos: a fileira some, como no "Tirar"; vencido o prazo ela volta sozinha.
    for (int i = 0; i < 3; i++) assert(prog_adiar_continuar(it[i].imdb, it[i].tipo, it[i].retomadoMs));
    quadro();
    assert(!naHome("continue_watching"));
    agoraMs += PROG_ADIAR_MS;
    quadro();
    conferir("prazo vencido", "tt100 tmdb:550 tmdb:550:1:2");
    assert(cat_revisao() == rev); }
  // PONTO SO REMOTO (Trakt, Simkl, Jellyfin), sem registro local: as copias
  //    seguem com o "Retomar", antes e depois de reabrir.
  { static const char *IDS[] = { "tt7777", "tmdb:77", "jf:77" };
    int k;
    agoraMs = 2000000;
    for (k = 0; k < 3; k++) {
      CatItem c = remoto(IDS[k], "movie", 0, 0, 40, agoraMs - 1000);
      publicar(&c, IDS[k], "movie");
      assert(prog_adiar_continuar(c.imdb, c.tipo, c.retomadoMs));
      publicar(&c, IDS[k], "movie");   // reabrir, com o cache da sessao
      assert(naTela(IDS[k]) < 0 && copia()->progresso == 40 && copia()->restanteMin == 60);
      // Ponto mais novo so na conta remota: volta a tela, e as copias vao com ele.
      c = remoto(IDS[k], "movie", 0, 0, 70, agoraMs + 5000);
      publicar(&c, IDS[k], "movie");
      assert(naTela(IDS[k]) == 0 && copia()->progresso == 70 && copia()->restanteMin == 30);
      // Assistir aqui tambem solta, com ou sem registro (servidor pessoal).
      assert(prog_adiar_continuar(c.imdb, c.tipo, c.retomadoMs) && naTela(IDS[k]) < 0);
      cat_salvar_progresso_id(IDS[k], "movie", 4500, 6000, 0, 0, 1);
      assert(!prog_adiado_vence(IDS[k], "movie", 0) && copia()->progresso == 75);
    } }
  puts("ok  adiar ponto so remoto: as copias seguem, ponto novo e assistir soltam");

  // REGISTRO LOCAL MAIS NOVO PELO SYNC durante o prazo: nenhuma copia volta
  //    ao ponto velho.
  { CatItem c = remoto("tt7800", "movie", 0, 0, 40, agoraMs - 1000);
    ProgRegistro r;
    publicar(&c, "tt7800", "movie");
    assert(prog_adiar_continuar(c.imdb, c.tipo, c.retomadoMs));
    memset(&r, 0, sizeof r);
    snprintf(r.contentId, sizeof r.contentId, "tt7800");
    snprintf(r.chave, sizeof r.chave, "tt7800");
    snprintf(r.tipo, sizeof r.tipo, "movie");
    r.perfil = perfis_ativo(); r.posSeg = 4800; r.durSeg = 6000; r.lastWatchedMs = agoraMs + 9000;
    assert(prog_aplicar_remoto(&r));
    assert(!prog_adiado_vence("tt7800", "movie", 0));
    publicar(&c, "tt7800", "movie");
    assert(copia()->progresso == 80);
    publicar(NULL, "tt7800", "movie");
    assert(copia()->progresso == 80); }
  puts("ok  registro mais novo do sync durante o prazo vence em todas as copias");

  // "TIRAR" OU MARCAR ASSISTIDO durante o prazo, e reabrir: o ponto apagado
  //     nao ressuscita.
  { CatItem c = remoto("tt7900", "movie", 0, 0, 40, agoraMs - 1000);
    publicar(&c, "tt7900", "movie");
    assert(prog_adiar_continuar(c.imdb, c.tipo, c.retomadoMs));
    desc_tirar_continuar("tt7900", 0, 0);
    cat_zerar_progresso(cat_indice_por_imdb("tt7900"));
    assert(naTela("tt7900") < 0);
    prog_invalidar();
    publicar(NULL, "tt7900", "movie");   // a conta ja nao tem o ponto
    assert(copia()->progresso == 0 && copia()->retomadoMs == 0); }
  puts("ok  ponto apagado durante o prazo nao volta ao reabrir");

  // SERIE VOLTA COMO "A SEGUIR" E E ADIADA DE NOVO: o episodio velho (40%)
  //     nao reaparece em copia nenhuma.
  { CatItem c = remoto("tt8000:1:3", "series", 1, 3, 40, agoraMs - 1000);
    publicar(&c, "tt8000", "series");
    assert(prog_adiar_continuar(c.imdb, c.tipo, c.retomadoMs));
    agoraMs += PROG_ADIAR_MS + 1000;
    c = remoto("tt8000:1:4", "series", 1, 4, 0, agoraMs - 500);
    publicar(&c, "tt8000", "series");
    assert(naTela("tt8000:1:4") == 0);
    assert(prog_adiar_continuar(c.imdb, c.tipo, c.retomadoMs) && naTela("tt8000:1:4") < 0);
    publicar(&c, "tt8000", "series");
    assert(copia()->progresso == 0);
    { const CatItem *x = cat_item(0);   // no catalogo, fora da tela
      assert(x->progresso == 0 && x->episodio == 4); }
    publicar(NULL, "tt8000", "series");
    assert(copia()->progresso == 0 && copia()->episodio != 3); }
  puts("ok  a seguir adiada de novo nao traz o ponto do episodio velho");

  // DESTAQUE parado no titulo adiado, com o foco numa fileira sem titulo que o
  //     mostre: passa a outro do conjunto.
  { CatItem c = remoto("tt8100", "movie", 0, 0, 40, agoraMs - 1000);
    int i;
    publicar(&c, "tt8200", "movie");
    assert(ajustes_shot_valor("heroSectionEnabled", 1));
    relogio += 16; home_atualizar(0.016f, relogio);
    for (i = 0; i < 2; i++) {
      focoHero = 0; foco.fileira = 0; foco.coluna = fileiras[0].n;   // como "Ver tudo"
      heroAtual = heroPendente = 0; heroDesejado = -1; heroTrocaEm = relogio + 600000;
      assert(!strcmp(cat_item(0)->imdb, "tt8100"));
      if (i) assert(prog_adiar_continuar(c.imdb, c.tipo, c.retomadoMs));
      relogio += 16; home_atualizar(0.016f, relogio);
      assert(!strcmp(cat_item(heroIntencao())->imdb, i ? "tt8200" : "tt8100"));
    } }
  puts("ok  o destaque nao fica no titulo adiado");

  puts("cwadiado_home: ok");
  return 0;
}
