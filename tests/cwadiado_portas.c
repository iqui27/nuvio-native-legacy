// "ADIAR POR 7 DIAS": as outras portas. A temporada nova do Simkl (novasJuntar
// de verdade), o Retomar do Farol e a marcacao de episodio. O app inteiro menos
// main.c, com simkl.c incluido aqui.
#include "../src/simkl.c"
#include "dados.h"
#include "episodios.h"
#include "farolacha.h"
#include "progresso.h"
#include <assert.h>

static long long tvMs;
static long long relogioTeste(void) { return tvMs; }

// A temporada nova como simklnova.c a entrega: `quandoMs` e a estreia quando ela
// chega depois do ultimo visto.
static SimklNova nova;
static int cartoes(const SimklNovaItem *it, int n, SimklNova *v, int max) {
  (void)it; (void)n;
  if (max < 1) return 0;
  v[0] = nova;
  return 1;
}
static long long instanteDaNova(void) {
  static CatItem prox[SMK_PROX_MAX];
  SimklNovaItem item;
  AnimeProx *a;
  int nP = 0, q = 0;
  memset(&item, 0, sizeof item);
  a = novasJuntar(prox, &nP, &item, 1, &q);
  assert(nP == 1 && q == 1 && !strcmp(prox[0].imdb, "tt900:2:1"));   // nunca descartada
  free(a);
  return prox[0].retomadoMs;
}
static int noCartao(void) {
  return prog_adiado_vence("tt900:2:1", "series", instanteDaNova());
}

static int noRetomar(const char *imdb) {
  FarolAchado out[8];
  int i, n = farolacha_listar(FA_RETOMAR, 0, out, 8, 1);
  for (i = 0; i < n; i++)
    if (!strcmp(cat_item(out[i].indice)->imdb, imdb)) return 1;
  return 0;
}

int main(void) {
  long long t0, visto, estreia;
  dados_iniciar("");
  prog_definir_relogio(relogioTeste);
  tvMs = (long long)time(NULL) * 1000LL - 3LL * 86400000;
  visto = tvMs - 30LL * 86400000;
  simkl_novas(&(SimklNovas){ cartoes, NULL, NULL, NULL, NULL, prog_adiado_serie });
  snprintf(nova.imdb, sizeof nova.imdb, "tt900");
  snprintf(nova.titulo, sizeof nova.titulo, "Anime");
  nova.r.t = 2; nova.r.e = 1;
  nova.vistoMs = nova.quandoMs = visto;

  // Adiada antes da estreia; a estreia chega dentro do prazo.
  t0 = tvMs;
  assert(prog_adiar_continuar("tt900:2:1", "series", visto));
  assert(noCartao());
  estreia = t0 + 86400000;
  tvMs = estreia + 3600000;
  nova.estreiaMs = nova.quandoMs = estreia;
  assert(instanteDaNova() == visto && noCartao());
  puts("ok  temporada nova: a estreia no prazo nao traz a serie adiada");
  // Desfazer e fim do prazo: a data de estreia volta a valer.
  prog_adiar_desfazer("tt900", "series");
  assert(instanteDaNova() == estreia && !noCartao());
  tvMs = t0;
  assert(prog_adiar_continuar("tt900", "series", visto));
  tvMs = t0 + PROG_ADIAR_MS;
  assert(instanteDaNova() == estreia && !noCartao());
  puts("ok  temporada nova: desfazer e prazo devolvem a data de estreia");

  // Temporada ja estreada ao adiar: a data (o lugar na fileira) nao muda ao
  // remontar, e o Desfazer devolve o cartao no mesmo lugar.
  tvMs = t0;
  prog_adiar_desfazer("tt900", "series");
  nova.estreiaMs = nova.quandoMs = estreia = t0 - 86400000;
  assert(instanteDaNova() == estreia && !noCartao());
  assert(prog_adiar_continuar("tt900", "series", estreia));
  assert(instanteDaNova() == estreia && noCartao());
  prog_adiar_desfazer("tt900", "series");
  assert(instanteDaNova() == estreia && !noCartao());
  puts("ok  temporada ja estreada: adiar, remontar e desfazer no mesmo lugar");

  // Retomar do Farol.
  { CatItem it[2];
    CatFileira fs[1];
    int i;
    memset(it, 0, sizeof it); memset(fs, 0, sizeof fs);
    tvMs = t0;
    for (i = 0; i < 2; i++) {
      snprintf(it[i].imdb, sizeof it[i].imdb, "tt%d", 910 + i);
      snprintf(it[i].titulo, sizeof it[i].titulo, "F %d", i);
      snprintf(it[i].tipo, sizeof it[i].tipo, "movie");
      it[i].progresso = 40; it[i].retomadoMs = visto;
    }
    snprintf(fs[0].chave, sizeof fs[0].chave, "continue_watching"); fs[0].n = 2;
    cat_definir_tudo(it, 2, fs, 1);
    assert(noRetomar("tt910") && noRetomar("tt911"));
    assert(prog_adiar_continuar("tt910", "movie", visto));
    assert(!noRetomar("tt910") && noRetomar("tt911"));
    prog_adiar_desfazer("tt910", "movie");
    assert(noRetomar("tt910")); }
  puts("ok  Farol Retomar nao oferece o adiado");

  // Marcar um episodio no menu: a serie segue adiada, mesmo com o instante da
  // marcacao voltando como ultimo visto.
  tvMs = (long long)time(NULL) * 1000LL;
  assert(prog_gravar_local("tt920", 1, 1, 600.0, 3000.0, 1));
  tvMs += 1000;
  assert(prog_adiar_continuar("tt920", "series", tvMs - 1000));
  tvMs += 1000;
  { CatItem it[1];
    CatFileira fs[1];
    memset(it, 0, sizeof it); memset(fs, 0, sizeof fs);
    snprintf(it[0].imdb, sizeof it[0].imdb, "tt920:1:1");
    snprintf(it[0].tipo, sizeof it[0].tipo, "series");
    it[0].temporada = it[0].episodio = 1; it[0].progresso = 20;
    snprintf(fs[0].chave, sizeof fs[0].chave, "continue_watching"); fs[0].n = 1;
    cat_definir_tudo(it, 1, fs, 1); }
  assert(episodios_marcar_episodio_id("tt920", "series", 1, 1, 1));
  { char ch[48]; ProgRegistro r;
    prog_chave(ch, sizeof ch, "tt920", 1, 1);
    assert(prog_por_chave(ch, &r) && r.posSeg == r.durSeg); }   // fechou a retomada
  assert(prog_adiado_serie("tt920", tvMs));
  // "A seguir": sem ponto gravado, so o gesto segura.
  assert(prog_adiar_continuar("tt930", "series", tvMs - 1000));
  { CatItem it[1];
    CatFileira fs[1];
    memset(it, 0, sizeof it); memset(fs, 0, sizeof fs);
    snprintf(it[0].imdb, sizeof it[0].imdb, "tt930:1:2");
    snprintf(it[0].tipo, sizeof it[0].tipo, "series");
    it[0].temporada = 1; it[0].episodio = 2;
    snprintf(fs[0].chave, sizeof fs[0].chave, "continue_watching"); fs[0].n = 1;
    cat_definir_tudo(it, 1, fs, 1); }
  tvMs += 1000;
  assert(episodios_marcar_episodio_id("tt930", "series", 1, 2, 1));
  assert(prog_adiado_serie("tt930", tvMs));
  puts("ok  marcar episodio nao desfaz o adiamento");
  return 0;
}
