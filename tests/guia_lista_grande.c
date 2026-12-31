/* Guia com lista de IPTV grande: 25.558 canais em 433 categorias, como a que travava
 * a Grade por 360 ms na C9 (31/12/2026).
 *   1. Copiar so a janela (gv_copiar_janela) da as mesmas linhas da passada completa.
 *   2. A ordem guardada deixa de valer quando a lista, o filtro ou um canal muda.
 *   3. Achar um canal no fim da lista nao refaz a lista a cada pagina.
 * Sem GL e sem rede. -DGUIA_ANTES compila contra uma arvore sem a copia da janela e so
 * imprime tempos e o resumo da lista, para comparar as duas. */
static int wave_a_nomes_limpos_, wave_a_transparente_ = 1;
__attribute__((weak)) int ajustes_guia_nomes_limpos(void) { return wave_a_nomes_limpos_; }
__attribute__((weak)) void ajustes_definir_guia_nomes_limpos(int v) { wave_a_nomes_limpos_ = v ? 1 : 0; }
__attribute__((weak)) int ajustes_guia_transparente(void) { return wave_a_transparente_; }
__attribute__((weak)) void ajustes_definir_guia_transparente(int v) { wave_a_transparente_ = v ? 1 : 0; }
#define GV_CONFERE_MS 0u   /* a conferencia parada roda sem esperar 10 s */
#include "../src/guia.c"
#include "../src/guiav5ui.c"
#include <assert.h>

#define N_CANAIS 25558
#define N_CATS 433
static int falhas;
#define CONFERE(c, ...) do { if (!(c)) { falhas++; printf("FALHOU: "); printf(__VA_ARGS__); printf("\n"); } } while (0)
static double agora_ms(void) { return SDL_GetPerformanceCounter() * 1000.0 / SDL_GetPerformanceFrequency(); }

static void semear(void) {
  stagingZerar(); sTeto = 30000;
  int fonte = sFonteChave("prova", LTV_M3U, "Lista grande", "");
  for (int i = 0; i < N_CANAIS; i++) {
    char id[80], nome[96], grupo[64], epg[32];
    snprintf(id, sizeof id, "m3u:prova:%d", i);
    snprintf(nome, sizeof nome, "Canal %05d da emissora regional", i);
    snprintf(grupo, sizeof grupo, "CANAIS | GRUPO REGIONAL %03d", (int)((unsigned)i * 2654435761u % N_CATS));
    snprintf(epg, sizeof epg, "epg%d", i);
    GCru c = { .id = id, .nome = nome, .epgId = epg, .grupo = grupo, .url = "http://127.0.0.1:9/x", .tipo = "channel" };
    assert(sCanalAdd(fonte, &c));
  }
  adotarStaging(); estado = G_PRONTO; nFav = 0; favLido = 1; favAplicar();
}
static void completa(void) { gv_snap_force = 1; gv_snapshot(); }
static unsigned resumo(void) {
  unsigned h = 2166136261u;
  #define SOMA(v) h = (h ^ (unsigned)(v)) * 16777619u
  SOMA(gv_total_n); SOMA(gv_match); SOMA(gv_cats); SOMA(gv_n); SOMA(gv_favs); SOMA(gv_npins); SOMA(gv_lin); SOMA(gv_off);
  for (int i = 0; i < gv_cats; i++) { SOMA(ltv_hash(gv_cat[i])); SOMA(gv_cat_n[i]); for (int k = 0; k < 3; k++) SOMA(gv_cat_amostra[i][k]); }
  for (int i = 0; i < gv_n; i++) {
    const GVCh *c = &gv_ch[i];
    SOMA(ltv_hash(c->id)); SOMA(ltv_hash(c->nome)); SOMA(ltv_hash(c->logo)); SOMA(ltv_hash(c->grupo)); SOMA(ltv_hash(c->base));
    SOMA(c->num); SOMA(c->fav); SOMA(c->np); SOMA(c->raw_idx);
    for (int k = 0; k < c->np; k++) { SOMA(c->p[k].ini); SOMA(c->p[k].fim); SOMA(ltv_hash(c->titulo[k])); }
  }
  #undef SOMA
  return h;
}
static double medir(void (*f)(void), int n) {
  double t = agora_ms(); for (int i = 0; i < n; i++) f(); return (agora_ms() - t) / n;
}
static void filtrar(const char *grupo) { snprintf(gv_grupo, sizeof gv_grupo, "%s", grupo); gv_off = gv_lin = gv_tdesl = 0; gv_tfoc = 0; completa(); }

#ifndef GUIA_ANTES
/* O reconhecimento direto de texto adulto responde como a normalizacao inteira. */
static void conferir_adulto(void) {
  static const char *const P[] = { "adult", "ADULT", "Xxx", "18+", "porn", "PoRn", "ádult", "adúlt", "pörn", "18", "xx", "a", "+", " ", "é", "canal", "|", "\xff" };
  unsigned s = 7; int dif = 0, sim = 0;
  for (int n = 0; n < 200000; n++) {
    char t[220]; size_t k = 0; t[0] = 0;
    s = s * 1103515245u + 12345u; int partes = (s >> 16) % 24;
    for (int i = 0; i < partes; i++) {
      s = s * 1103515245u + 12345u; const char *p = P[(s >> 16) % (sizeof P / sizeof *P)];
      if (k + strlen(p) < sizeof t) { strcpy(t + k, p); k += strlen(p); }
    }
    int a = adult_group(t) != 0; sim += a; dif += a != (adult_group_dobrado(t) != 0);
  }
  char l[200]; memset(l, 'c', sizeof l); l[199] = 0;
  for (int i = 110; i < 135; i++) { char m[200]; memcpy(m, l, 200); memcpy(m + i, "adult", 5); dif += (adult_group(m) != 0) != (adult_group_dobrado(m) != 0); }
  CONFERE(!dif && sim > 1000, "texto adulto: %d respostas diferentes, %d positivas", dif, sim);
}
static void janela(void) { CONFERE(gv_copiar_janela(), "a janela devia servir"); }
static void mesma(const char *onde) {
  CONFERE(gv_copiar_janela(), "%s: a janela nao serviu", onde);
  unsigned a = resumo(); completa(); unsigned b = resumo();
  CONFERE(a == b, "%s: a janela difere da passada completa", onde);
}
#endif

int main(void) {
  setvbuf(stdout, NULL, _IOLBF, 0);
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
  dados_iniciar(getenv("NUVIO_DADOS")); ajustes_dir(getenv("NUVIO_DADOS"));
  context(); semear();
  g5ui_open("grade"); gv_fonte[0] = 0;
  filtrar("");
  CONFERE(gv_total_n == N_CANAIS && gv_match == N_CANAIS && gv_cats == N_CATS, "lista: %d canais, %d no filtro, %d categorias", gv_total_n, gv_match, gv_cats);
  char fav[3][80], cat0[64];
  for (int i = 0; i < 3; i++) snprintf(fav[i], sizeof fav[i], "%s", canais[4000 * (i + 1)].id);
  for (int i = 0; i < 3; i++) guia_alternar_favorito(fav[i]);
  completa(); snprintf(cat0, sizeof cat0, "%s", gv_cat[200]);
  unsigned r0 = resumo(); filtrar(cat0); unsigned r1 = resumo(); filtrar(GV_FAV); unsigned r2 = resumo(); int nf = gv_match; filtrar("");
  printf("resumo %08x %08x %08x favoritos %d\n", r0, r1, r2, nf);
  CONFERE(nf == 3, "favoritos: %d", nf);
  double cheia = medir(completa, 20);
  printf("passada completa %.3f ms\n", cheia);
  char ultimo[80]; snprintf(ultimo, sizeof ultimo, "%s", canais[nCanais - 1].id);
#ifdef GUIA_ANTES
  double t = agora_ms(); int pos = gv_achar_canal_pos(ultimo, NULL);
  printf("achar o ultimo canal: linha %d em %.1f ms\n", pos, agora_ms() - t);
#else
  conferir_adulto();
  double curta = medir(janela, 200);
  printf("so a janela %.3f ms\n", curta);
  CONFERE(curta * 5 < cheia, "a janela custa %.3f ms e a passada completa %.3f", curta, cheia);

  static const int OFF[] = { 0, 1, 23, 24, 12000, N_CANAIS - 30, N_CANAIS - 24, N_CANAIS - 5, N_CANAIS - 1 };
  for (unsigned i = 0; i < sizeof OFF / sizeof *OFF; i++)
    for (int d = 0; d <= 1440; d += 720) { gv_off = OFF[i]; gv_lin = OFF[i]; gv_tdesl = d; mesma("todos"); }
  gv_tdesl = 0;
  filtrar(cat0); mesma("categoria"); if (gv_match > 30) { gv_off = 30; mesma("categoria rolada"); }
  filtrar(GV_FAV); mesma("favoritos");
  guia_registrar_reproducao(canais[7].id); guia_registrar_reproducao(canais[N_CANAIS - 9].id);
  filtrar(GV_RECENT); mesma("recentes");
  filtrar("");

  /* O que tira a ordem guardada do ar. */
  gv_off = N_CANAIS; CONFERE(!gv_copiar_janela(), "janela depois do fim da lista"); gv_off = 0;
  snprintf(gv_grupo, sizeof gv_grupo, "%s", cat0); CONFERE(!gv_copiar_janela(), "filtro novo com a ordem antiga"); gv_grupo[0] = 0;
  gv_snap_force = 1; CONFERE(!gv_copiar_janela(), "passada completa pendente"); gv_snap_force = 0;
  canaisRevisao++; CONFERE(!gv_copiar_janela(), "lista republicada com a ordem antiga"); completa();
  snprintf(rules.blocked_channel, sizeof rules.blocked_channel, "%s", canais[3].id);
  CONFERE(!gv_copiar_janela(), "canal bloqueado continuava na janela"); completa();
  CONFERE(gv_total_n == N_CANAIS - 1, "bloqueado: %d canais", gv_total_n);
  rules.blocked_channel[0] = 0; completa();
  rules.hide_adult = 1; snprintf((char *)canais[5].nome, 6, "ADULT"); completa();
  CONFERE(gv_total_n == N_CANAIS - 1, "adulto passou: %d canais", gv_total_n);
  snprintf((char *)canais[5].nome, 6, "Canal"); completa();
  rules.kids = 1; completa(); CONFERE(gv_total_n == 0, "Kids deixou passar %d canais", gv_total_n);
  rules.kids = 0; completa(); CONFERE(gv_total_n == N_CANAIS, "depois do Kids: %d", gv_total_n);

  /* Trocar de categoria na faixa: a mesma ordem da passada completa, sem reler a lista. */
  { static int ordem[N_CANAIS];
    const char *G[] = { cat0, "", GV_FAV, "CANAIS | GRUPO REGIONAL 000", "CANAIS | GRUPO REGIONAL 432", "" };
    double pior = 0;
    for (unsigned g = 0; g < sizeof G / sizeof *G; g++) {
      char nome[64]; snprintf(nome, sizeof nome, "%s", G[g]);
      snprintf(gv_grupo, sizeof gv_grupo, "%s", nome); gv_off = gv_lin = 0;
      double t = agora_ms(); int foi = gv_refiltrar(); t = agora_ms() - t; if (t > pior) pior = t;
      CONFERE(foi, "filtro %u releu a lista", g);
      unsigned a = resumo(); int m = gv_match; memcpy(ordem, gv_idx, sizeof *ordem * (size_t)m); completa();
      CONFERE(a == resumo() && m == gv_match && !memcmp(ordem, gv_idx, sizeof *ordem * (size_t)m), "filtro %u difere da passada completa", g);
    }
    printf("trocar de categoria %.3f ms no pior caso\n", pior);
    snprintf(gv_grupo, sizeof gv_grupo, "%s", GV_RECENT); CONFERE(!gv_refiltrar(), "Recentes sem passada completa");
    snprintf(gv_grupo, sizeof gv_grupo, "%s", "nao existe"); CONFERE(!gv_refiltrar(), "categoria que nao existe");
    gv_grupo[0] = 0; canaisRevisao++; CONFERE(!gv_refiltrar(), "filtro com a lista antiga"); completa();
    rules.hide_adult ^= 1; CONFERE(!gv_refiltrar(), "filtro com o bloqueio antigo"); rules.hide_adult ^= 1; completa();
  }

  /* Conferencia parada: sem mudanca nao rele a lista; favorito e oculto vindos de fora aparecem. */
  { double pior = 0; gv_cats_total = -1;
    for (int k = 0; k < 200; k++) { double t = agora_ms(); gv_snapshot(); t = agora_ms() - t; if (t > pior) pior = t; }
    CONFERE(gv_cats_total == -1, "parado, a lista foi relida sem mudar nada");
    printf("parado %.3f ms no pior quadro\n", pior);
    int antes = gv_favs; canais[varianteRaiz(25000)].fav = 1;   /* como a sincronizacao, sem avisar */
    int q = 0; while (gv_favs == antes && q < 200) { gv_snapshot(); q++; }
    CONFERE(gv_favs == antes + 1, "favorito de fora nao apareceu em %d quadros", q);
    canais[varianteRaiz(25000)].fav = 0; for (q = 0; gv_favs != antes && q < 200; q++) gv_snapshot();
    CONFERE(gv_favs == antes, "favorito removido de fora ficou");
    /* A tecla de favorito marca sem pedir a passada: a faixa Favoritos ja abre certa. */
    guia_alternar_favorito(canais[25001].id); snprintf(gv_grupo, sizeof gv_grupo, "%s", GV_FAV); gv_off = gv_lin = 0;
    if (!gv_refiltrar()) completa();
    CONFERE(gv_match == antes + 1, "Favoritos abriu com %d canais", gv_match);
    guia_alternar_favorito(canais[25001].id); gv_grupo[0] = 0; completa();
    /* Logotipo do fixado que so chega depois. */
    CONFERE(gv_npins > 0, "sem fixados"); gv_pins[0].logo[0] = 'x'; gv_pins[0].logo[1] = 0; gv_copiar_janela();
    CONFERE(strcmp(gv_pins[0].logo, "x"), "logotipo do fixado nao foi refeito");
  }

  /* Bloqueio mudou sem ninguem avisar: a proxima chamada do desenho refaz tudo, e so uma vez. */
  snprintf(rules.blocked_channel, sizeof rules.blocked_channel, "%s", canais[3].id); gv_snapshot();
  CONFERE(gv_total_n == N_CANAIS - 1, "regra nova esperou: %d canais", gv_total_n);
  g5_grant(&lease, profile, "", canais[3].id, time(NULL), 3600, 1); gv_snapshot();
  CONFERE(gv_total_n == N_CANAIS, "liberacao esperou: %d canais", gv_total_n);
  memset(&lease, 0, sizeof lease); gv_snapshot();
  CONFERE(gv_total_n == N_CANAIS - 1, "liberacao vencida esperou: %d canais", gv_total_n);
  rules.blocked_channel[0] = 0; gv_snapshot(); CONFERE(!gv_bloqueio_mudou(), "bloqueio nunca assenta");

  /* Seta no horario: so as linhas, na chamada do desenho. */
  gv_tdesl = 30; gv_snap_janela = 1; Uint32 antes = SDL_GetTicks();
  double t = agora_ms(); gv_snapshot(); t = agora_ms() - t; (void)antes;
  CONFERE(!gv_snap_janela && t * 5 < cheia, "passo no horario: %.3f ms", t);
  gv_tdesl = 0; completa();

  t = agora_ms(); int pos = gv_achar_canal_pos(ultimo, NULL); t = agora_ms() - t;
  printf("achar o ultimo canal: linha %d em %.1f ms\n", pos, t);
  CONFERE(pos == N_CANAIS - 1 && t < cheia * 3 + 5, "achar o ultimo canal: linha %d em %.1f ms", pos, t);
  int achou = 0; for (int k = 0; k < gv_n; k++) achou |= !strcmp(gv_ch[k].id, ultimo);
  CONFERE(achou && gv_off + gv_n == N_CANAIS, "a janela nao foi ate o canal");
  int off = gv_off; CONFERE(gv_achar_canal_pos("nao-existe", NULL) < 0 && gv_off == off, "canal ausente mexeu na janela");
#endif
  printf(falhas ? "%d falhas\n" : "ok\n", falhas);
  return falhas != 0;
}
