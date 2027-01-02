// PUBLICACAO DA LISTA: o fio de carga entrega o staging pronto (selecao, compactacao
// e nomes derivados) e o desenho so troca. Prova que a tela mostra a MESMA lista:
// os digestos abaixo foram gravados rodando este arquivo com o guia.c de antes
// (7160bd3ef), quando tudo isso rodava no desenho.
//
// O fio e de verdade (iniciarCarga -> fioGuia -> drenarCarga) e o desenho le a lista
// publicada enquanto ele trabalha: com TSAN=1 qualquer corrida nova derruba o teste.
#include <pthread.h>
#define main guiacache_main
#include "guiacache.c"
#undef main

#define N_CANAIS 3000
static char corpo[N_CANAIS * 200];

static void montarLista(void) {
  static const char *const marca[] = {" 4K", " FHD", " HD", " SD", "", " [H265]", " HD+", " 1080p (backup)"};
  static const char *const nome[] = {"Canal", "Notícias", "România", "SPORT-TV", "Cinema_Max", "Ação+"};
  unsigned r = 12345;
  size_t n = (size_t)snprintf(corpo, sizeof corpo, "#EXTM3U url-tvg=\"https://e.invalid/x.xml\"\n");
  for (int i = 0; i < N_CANAIS; i++) {
    r = r * 1103515245u + 12345u;
    unsigned a = r >> 16, k = (unsigned)i / 3;
    n += (size_t)snprintf(corpo + n, sizeof corpo - n,
      "#EXTINF:-1 tvg-id=\"%s%u.%s\" tvg-logo=\"%s\" group-title=\"Grupo %02u\",%s %u%s\nhttps://s.invalid/%d\n",
      a % 5 ? "Id" : "", a % 5 ? k : 0, a % 2 ? "BR" : "br", a % 3 ? "https://l.invalid/x.png" : "",
      k % 37, nome[k % 6], k, marca[a % 8], i);
    assert(n + 200 < sizeof corpo);
  }
}

static unsigned long dg;
static void dTxt(const char *s) { dg = (dg * 31UL + ltv_hash(s ? s : "(nulo)")) & 0xffffffffUL; }
static void dInt(long v) { dg = (dg * 16777619UL + (unsigned long)v) & 0xffffffffUL; }

// Desde 195793b0a "Ação+ 5 HD" aparece como "Ação+5". Em 7160bd3ef era
// "Ação 5". A troca de nome tambem muda a chave e a posicao dos doadores
// de logo. Confira a ordem publicada ANTES de ordenar uma copia com as
// chaves antigas. A lista que a tela ve nao e modificada pelo teste.
static void dLogos(const GLogoK *v, int n, int incluiId, const unsigned long long *chaveAntes) {
  GLogoK *antes = malloc((size_t)n * sizeof *antes);
  assert(n > 0 && antes && v);
  for (int k = 0; k < n; k++) {
    int i = v[k].i;
    assert(i >= 0 && i < nCanais);
    assert(canais[i].logo && canais[i].logo[0]);
    assert(v[k].h == canais[i].logoNome || (incluiId && v[k].h == canais[i].logoId));
    if (k) assert(v[k - 1].h < v[k].h || (v[k - 1].h == v[k].h && v[k - 1].i < i));
    antes[k] = v[k];
    if (v[k].h == canais[i].logoNome) antes[k].h = chaveAntes[i];
  }
  qsort(antes, (size_t)n, sizeof *antes, cmpLogoK);
  dInt(n);
  for (int k = 0; k < n; k++) dInt(antes[k].i);
  free(antes);
}

// Tudo o que a tela le: canais na ordem, grupos, variantes, favoritos, linhas, zap,
// chaves de logo, contas por fonte e o foco.
static unsigned long digesto(void) {
  int comMais = 0;
  unsigned long long *chaveAntes = malloc((size_t)nCanais * sizeof *chaveAntes);
  assert(nCanais > 0 && chaveAntes);
  dg = 2166136261UL;
  dInt(nCanais); dInt(nCats); dInt(nLtvF); dInt(variantesAtivas);
  for (int i = 0; i < nCanais; i++) {
    const GCanal *c = &canais[i];
    const char *grupo = c->nomeGrupo;
    char antes[64], base[64], atual[64];
    unsigned numero;
    chaveAntes[i] = c->logoNome;
    if (sscanf(c->nome, "Ação+ %u", &numero) == 1) {
      // Valores esperados derivados da entrada, sem chamar nv_nome_limpo.
      comMais++;
      snprintf(atual, sizeof atual, "Ação+%u", numero);
      snprintf(base, sizeof base, "acao+%u", numero);
      assert(grupo && !strcmp(grupo, atual) && c->logoNome == hLogo("n", base));
      snprintf(antes, sizeof antes, "Ação %u", numero);
      snprintf(base, sizeof base, "acao %u", numero);
      grupo = antes;
      chaveAntes[i] = hLogo("n", base);
    }
    dTxt(c->id); dTxt(c->nome); dTxt(grupo); dTxt(c->logo); dTxt(c->epgId); dTxt(c->url);
    dInt(c->cat); dInt(c->fav); dInt(c->numero); dInt(c->fonte);
    dInt(c->varianteGrupo); dInt(c->varianteProxima);
    dInt((long)(chaveAntes[i] & 0x7fffffff)); dInt((long)(c->logoId & 0x7fffffff));
  }
  for (int i = 0; i < nCats; i++) { dTxt(cats[i].nome); dInt(cats[i].fonte); dInt(catIni[i]); dInt(catN[i]); }
  for (int i = 0; i < nLtvF; i++) {
    dTxt(ltvF[i].chave); dInt(ltvF[i].nCanais); dInt(ltvF[i].nGrupos); dInt(ltvF[i].cortada); dInt(ltvF[i].ngi);
  }
  dInt(nFavOrd); for (int i = 0; i < nFavOrd; i++) dInt(favOrd[i]);
  dInt(nVis); for (int i = 0; i < nVis; i++) dInt(vis[i]);
  dInt(nZapL); for (int i = 0; i < nZapL; i++) dInt(zapL[i]);
  assert(comMais > 0);
  dLogos(logoM3u, nLogoM3u, 1, chaveAntes);
  dLogos(logoVar, nLogoVar, 0, chaveAntes);
  free(chaveAntes);
  dTxt(guia_id_focado()); dInt(focoLin); dInt(focoCol);
  return dg;
}

static double agoraMs_(void) {
  struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t);
  return (double)t.tv_sec * 1e3 + (double)t.tv_nsec / 1e6;
}

static long lixo;
static double carregar(const char *grupoNoCaminho) {
  double t0;
  estado = G_PARADO;
  iniciarCarga();
  assert(fioVivo);
  // O desenho segue vivo com a lista velha.
  while (!atomic_load_explicit(&pendPronto, memory_order_acquire)) {
    vistaMontar();
    for (int l = 0; l < nLinhas() && l < 4; l++) { GCanal *c = linhaItem(l, 0); if (c) lixo += (long)strlen(canalNome(c)); }
    struct timespec p = {0, 200000}; nanosleep(&p, NULL);
  }
  // Escolha de grupos entre o fim do fio e a publicacao: tem de valer ja.
  if (grupoNoCaminho) ltv_pref_definir_grupos(ltv_pref(ltvF[0].chave, 1), &grupoNoCaminho, 1);
  t0 = agoraMs_();
  drenarCarga();
  t0 = agoraMs_() - t0;
  assert(!fioVivo && estado == G_PRONTO);
  return t0;
}

int main(int argc, char **argv) {
  static const unsigned long ANTES[] = {0xe2ff0d3d,0xf6fdfc46,0xfa2ac81f,0xebfb9b0d,0xe3b2a33d,0x132e36e7};
  unsigned long d[6];
  double ms;
  int falhou = 0;
  assert(argc == 2);
  dados_iniciar(argv[1]);
  montarLista();
  fixtureM3uBody = corpo;
  tetoCarga = 30000; favLido = modoLido = previewLido = cacheLido = fontesOk = 1;
  // Como em Ajustes: as listas entram no arquivo do perfil que a carga le.
  ltv_urls_carregar(perfis_ativo());
  assert(ltv_urls_adicionar(LTV_URL_M3U, "Lista A", "https://a.invalid/l.m3u") >= 0);
  assert(ltv_urls_adicionar(LTV_URL_M3U, "Lista B", "https://b.invalid/l.m3u") >= 0);

  carregar(NULL); d[0] = digesto();                       // da rede
  assert(nCanais == 2 * N_CANAIS && variantesAtivas > 100);
  // Favoritos e foco no meio da lista; a recarga vem do cache fresco, como na TV.
  favAlternar(linhaItem(5, 1)); favAlternar(linhaItem(9, 2));
  { char id[80]; snprintf(id, sizeof id, "%s", linhaItem(20, 3)->id); guia_focar_id(id);
    ms = carregar(NULL); assert(!strcmp(guia_id_focado(), id)); }
  d[1] = digesto();
  // Categoria escondida nos filtros.
  guiafiltro_cat_alternar(&fltLive, "Grupo 07"); carregar(NULL); d[2] = digesto();
  guiafiltro_cat_alternar(&fltLive, "Grupo 07");
  // Grupos escolhidos ANTES da carga, e depois trocados com ela ja pronta.
  { const char *g[] = {"Grupo 01", "Grupo 02", "Grupo 30"};
    ltv_pref_definir_grupos(ltv_pref(ltvF[0].chave, 1), g, 3); }
  carregar(NULL); d[3] = digesto();
  carregar("Grupo 02"); d[4] = digesto();
  // Fonte desligada no caminho de repintura (empacotar sem carga).
  ltv_pref(ltvF[1].chave, 1)->desligada = 1; empacotar(); d[5] = digesto();

  for (int i = 0; i < 6; i++) {
    printf("caso %d: 0x%08lx antes 0x%08lx\n", i, d[i], ANTES[i]);
    if (d[i] != ANTES[i]) falhou = 1;
  }
  printf("publicacao no desenho: %.2f ms com %d canais\n", ms, 2 * N_CANAIS);
  if (falhou && !getenv("GRAVAR")) { puts("FAIL guia_publicacao"); return 1; }
  puts("PASS guia_publicacao");
  return lixo < 0;
}
