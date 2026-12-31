// R4 (Astra, SN04 temporal e sincronizacao): addons_alvo_atual devolve id, tipo
// e motivo do MESMO resultado ja publicado. addons.c REAL, com o worker real de
// addons_buscar e a rede trocada por um duble com barreira: a resposta so sai
// quando o teste solta. O fio publica `resumo` e `alvoId` antes do
// atomic_store de `estado`; a UI so le depois do join (addons_estado) e com
// addons_ocupado() == 0.
//   - nada sai com a busca no ar (a publicada anterior foi substituida);
//   - terminada e ainda nao colhida, a leitura colhe e devolve o par certo;
//   - B substituida por A em andamento: so A e publicada, nunca B;
//   - serie "tmdb:4321:1:2"/"show" publicada depois: identidade e motivo dela;
//   - falhas VOD, segunda chance, pausa do AIOStreams e IDs da captura.
#define rede_baixar_st fixture_download_st
#define rede_baixar fixture_download
#define NV_TEST_REDE_PEDIR_OVERLAY 1
#define NV_TEST_REDE_BAIXAR_ST_OVERLAY 1
#define NV_TEST_REDE_BAIXAR_MEDIDO_OVERLAY 1
#define NV_TEST_PARSER_REAL 1
#define main addonslista_fixture_main
#include "addonslista.c"
#undef main
#undef rede_baixar
#undef rede_baixar_st
char *rede_baixar(const char *url, int seconds);
char *rede_baixar_st(const char *url, int seconds, const char *const *headers, int *status);
#include "rede.h"
int rede_pedir(const RedePedido *p, RedeResposta *r) {
  memset(r, 0, sizeof *r);
  r->corpo = rede_baixar_st(p->url, (int)(p->prazo_ms / 1000u), NULL, &r->status);
  r->n_corpo = r->corpo ? strlen(r->corpo) : 0;
  r->erro = r->status ? REDE_OK : REDE_TRANSPORTE;
  if (r->status == 429) r->retry_after_s = 300;
  return 0;
}
void rede_resposta_limpar(RedeResposta *r) { free(r->corpo); r->corpo = NULL; }
char *rede_baixar_medido(const char *url, int seconds, const char *const *headers, RedeMedida *m) {
  int st = 0; char *r = rede_baixar_st(url, seconds, headers, &st);
  *m = (RedeMedida){ .status = st };
  return r;
}
#include "../src/addons.c"
#include <assert.h>
#include "farolacao_addon.h"
#include "redesaude.h"
#include "ilhaacao.h"

// Captura a publicação final na fronteira com a folha de streams.
static Stream publicada;
static int nPublicadas;
void stream_definir_lista(const Stream *l, int n) {
  nPublicadas = n;
  if (n == 1) publicada = l[0];
}

void stream_lista_acrescentar(const Stream *l, int n, int ordem) {
  (void)ordem;
  if (!nPublicadas && n == 1) publicada = l[0];
  nPublicadas += n;
}

char *dados_ler(const char *nome) { (void)nome; return NULL; }
void debrid_contexto_capturar(DebridContexto *k) { if (k) memset(k, 0, sizeof *k); }
void debrid_contexto_entrar(const DebridContexto *k) { (void)k; }
void debrid_contexto_sair(void) {}
int stream_fonte_disponivel(const Stream *f) { return f && f->url[0]; }
int player_carregando(void) { return 0; }
int dados_gravar(const char *nome, const char *conteudo) { (void)nome; (void)conteudo; return 1; }
void fontecache_encerrar(void) {}
void fontecache_abrir_sessao(void) {}
void farol_registrar_acao(int acao) { (void)acao; }
void farol_registrar_resultado(int acao, int ok) { (void)acao; (void)ok; }
void ilhaacao_feita(const IlhaAcao *a) { (void)a; }
char *desc_manifesto_cache_obter(const char *url, unsigned versao) { (void)url; (void)versao; return NULL; }
void desc_manifesto_cache_guardar(const char *url, unsigned versao, const char *json) { (void)url; (void)versao; (void)json; }
char *rede_baixar_trecho_st(const char *url, int segundos, long long ini, long long fim,
                            long *tam, int *status, int *erro,
                            char *final, unsigned tamFinal) {
  (void)url; (void)segundos; (void)ini; (void)fim; (void)final; (void)tamFinal;
  if (tam) *tam = 0;
  if (status) *status = 0;
  if (erro) *erro = 0;
  return NULL;
}

// A resposta de stream so sai quando `soltar` sobe. Cada id escolhe um caso.
static _Atomic int soltar, noAr, reterSegundo;
static const char manifesto[] =
  "{\"resources\":[{\"name\":\"stream\",\"types\":[\"movie\",\"series\"],\"idPrefixes\":[\"tt\",\"tmdb\"]}]}";
static char *rede_resposta(const char *url, int *status) {
  *status = 200;
  if (strstr(url, "/manifest.json")) return strdup(manifesto);
  // Mapeamento ARM simulado, fora da contagem de pedidos de stream.
  if (strstr(url, "/api/v2/imdb?id=tt6100801")) return strdup("[{\"kitsu\":801,\"media\":\"MOVIE\"}]");
  if (strstr(url, "/api/v2/imdb?id=tt6100802")) return strdup("[{\"kitsu\":802,\"media\":\"MOVIE\"}]");
  if (strstr(url, "/api/v2/imdb?id=tt610080")) {
    int chave = 0;
    if (sscanf(strstr(url, "tt610080"), "tt6100%d", &chave) == 1 && chave >= 803 && chave <= 807) {
      char mapa[64];
      snprintf(mapa, sizeof mapa, "[{\"kitsu\":%d,\"media\":\"MOVIE\"}]", chave);
      return strdup(mapa);
    }
  }
  if (strstr(url, "/api/v2/imdb?")) return strdup("[]");
  int tentativa = atomic_fetch_add(&noAr, 1) + 1;
  for (int k = 0; k < 8000 && !atomic_load(&soltar); k++) usleep(1000);
  int primeiro = strstr(url, "host0.test/stream/") != NULL;
  if (!primeiro)
    for (int k = 0; k < 8000 && atomic_load(&reterSegundo); k++) usleep(1000);
  if (strstr(url, "tt6100432")) {
    if (primeiro) { *status = 403; return NULL; }
    return strdup("{\"metadata\":{\"streams\":[{\"url\":\"https://host1.test/isca\"}]},"
                  "\"streams\":[{\"name\":\"Filme 1080p\",\"url\":\"https://host1.test/filme.mkv\"}]}");
  }
  if (strstr(url, "tt6100430")) *status = 429; // limite em ambos
  else if (strstr(url, "tt6100431")) *status = primeiro ? 429 : 403;
  else if (primeiro) {
    if (strstr(url, "tt6100429") || strstr(url, "kitsu:801")) *status = 429;
    if (strstr(url, "tt6100401")) *status = 401;
    if (strstr(url, "tt6100403") || strstr(url, "tt6100802")) *status = 403;
    if ((strstr(url, "tt6100505") && tentativa > 1) || strstr(url, "kitsu:802"))
      return strdup("{\"streams\":[{\"url\":\"https://host0.test/valida\"}]}");
    if (strstr(url, "tt6100503") || (tentativa == 1 && (strstr(url, "tt6100504") || strstr(url, "tt6100505"))))
      *status = 503;
    if (strstr(url, "tt6100803") || strstr(url, "tt6100807") || strstr(url, "kitsu:807")) *status = 401;
    if (strstr(url, "kitsu:803") || strstr(url, "kitsu:805")) *status = 403;
    if (strstr(url, "tt6100804") || strstr(url, "tt6100806") || strstr(url, "kitsu:806")) *status = 503;
    if (strstr(url, "kitsu:804")) *status = 429;
    if (strstr(url, "tt6100000") || strstr(url, "tt6100805")) *status = 0;
    if (strstr(url, "tt6100207")) return strdup("{\"metadata\":{\"streams\":[]},\"streams\":[{\"streamData\":{\"type\":\"error\"}}]}");
    if (strstr(url, "tt6100208")) return strdup("{\"metadata\":{\"streams\":null},\"streams\":[{\"url\":\"https://host0.test/valida\"}]}");
    if (strstr(url, "tt6100209")) return strdup("{\"metadata\":{\"streams\":[{\"streamData\":{\"type\":\"error\"}}]},\"streams\":[]}");
    if (strstr(url, "tt6100204")) return strdup("{\"streams\":[{\"streamData\":{\"type\":\"error\"},\"description\":\"detalhe-privado\"}]}");
    if (strstr(url, "tt6100205")) return strdup("{\"streams\":[{\"streamData\":{\"type\":\"statistic\"}}]}");
    if (strstr(url, "tt6100206")) return strdup("{\"streams\":[{\"streamData\":{\"type\":\"error\"}},{\"url\":\"https://host0.test/valida\"}]}");
    if (strstr(url, "tt6100203")) return strdup("{\"streams\":[  \n  \t  ]}");
    if (strstr(url, "tt6100200")) return strdup("{\"error\":\"detalhe-privado\"}");
    if (strstr(url, "tt6100201")) return strdup("{\"streams\":[");
    if (strstr(url, "tt6100202")) return strdup("{\"streams\":[],\"detalhe\":{}");
  }
  return *status == 200 ? strdup("{\"streams\":[]}") : NULL;
}
char *rede_baixar(const char *url, int seconds) { int st; (void)seconds; return rede_resposta(url, &st); }
char *rede_baixar_medido_controle(const char *url, int segundos, const char *const *cabecalhos,
                                  const RedeControle *controle, RedeMedida *medida) {
  (void)segundos; (void)cabecalhos; (void)controle;
  memset(medida, 0, sizeof *medida);
  return rede_resposta(url, &medida->status);
}
char *rede_baixar_st(const char *url, int seconds, const char *const *headers, int *status) {
  (void)seconds; (void)headers;
  return rede_resposta(url, status);
}

static void lista(int n, const char *nome) {
  AddonRemoto a[2] = {0};
  for (int i = 0; i < n; i++) {
    snprintf(a[i].nome, sizeof a[i].nome, "%s %d", nome, i);
    snprintf(a[i].url, sizeof a[i].url, "https://host%d.test/manifest.json", i);
    a[i].ativo = 1;
  }
  assert(addons_definir_lista(a, n));
  for (int i = 0; i < n; i++) addons_manifesto_lido(i, manifesto);
}

static void esperar_no_ar(int n) {
  for (int k = 0; k < 5000 && atomic_load(&noAr) < n; k++) usleep(1000);
  assert(atomic_load(&noAr) >= n);
}
// O fio terminou (fioTerminou) mas a UI ainda nao colheu: addons_ocupado segue 1.
static void esperar_fio_terminado(void) {
  for (int k = 0; k < 5000 && !atomic_load_explicit(&fioTerminou, memory_order_acquire); k++) usleep(1000);
  assert(atomic_load_explicit(&fioTerminou, memory_order_acquire));
}
static void r4_drenar(void) {
  for (int k = 0; k < 5000 && addons_estado() == ADD_BUSCANDO; k++) usleep(1000);
  assert(!addons_ocupado());
}

static void r4_conferir(const char *rotulo, const char *id, const char *tipo) {
  char i[64] = "?", t[16] = "?", m[160] = "?";
  assert(addons_alvo_atual(i, sizeof i, t, sizeof t, m, sizeof m) == 1);
  printf("  %s: %s/%s \"%s\"\n", rotulo, i, t, m);
  assert(!strcmp(i, id) && !strcmp(t, tipo));
  assert(strstr(m, "não tem este título"));
}
static void r4_ausente(const char *rotulo) {
  char i[64], t[16], m[160];
  printf("  %s: sem resultado publicado\n", rotulo);
  assert(addons_alvo_atual(i, sizeof i, t, sizeof t, m, sizeof m) == 0);
  const char *dica = "outra busca";
  assert(!addons_motivo_vazio_dica(m, sizeof m, &dica) && !dica);
}

enum Efeito { SEM_PENALIDADE, RESPOSTA_INUTILIZAVEL, SEM_HTTP };
static void diagnostico(const char *id, int pedidos, const char *esperado, enum Efeito efeito) {
  assert(!addons_ocupado());
  // Somente a busca sem GET precisa da pausa do AIOStreams da consulta anterior.
  if (pedidos) {
    for (int i = 0; i < nAddon; i++) addon[i].mudoSeg = 0;
    addonstats_zerar();
  }
  unsigned fora = addons_fora_do_ar(NULL, 0);
  atomic_store(&noAr, 0);
  addons_buscar(id, "movie");
  r4_drenar();
  char alvo[64], motivo[160];
  assert(addons_alvo_atual(alvo, sizeof alvo, NULL, 0, motivo, sizeof motivo));
  int total = atomic_load(&noAr);
  printf("  %s: %d pedidos, motivo \"%s\"\n", id, total, motivo);
  assert(!strcmp(alvo, id));
  assert(!strstr(motivo, id) && !strstr(motivo, ".test") && !strstr(motivo, "detalhe-privado"));
  assert(total == pedidos && !strcmp(motivo, esperado));
  char titulo[160];
  const char *dica = "outra busca";
  assert(addons_motivo_vazio_dica(titulo, sizeof titulo, &dica) == 1);
  if (strstr(esperado, "Muitas tentativas")) {
    assert(!strcmp(titulo, "Limite atingido"));
    assert(dica && !strcmp(dica, "Tente novamente mais tarde"));
  } else {
    assert(!strcmp(titulo, esperado));
    if (strstr(esperado, "O provedor recusou"))
      assert(dica && strstr(dica, "Confira a conta ou a chave"));
    else if (strstr(esperado, "Erro HTTP") || strstr(esperado, "Não foi possível verificar"))
      assert(dica && !strcmp(dica, "Tente novamente mais tarde"));
    else assert(!dica);
  }
  assert(addons_fora_do_ar(NULL, 0) == fora + (efeito == SEM_HTTP));
  for (int i = 0; i < nAddon; i++) {
    char chave[32];
    assert(addons_chave_estatistica(i, chave));
    assert(addon[i].mudoSeg == (efeito != SEM_PENALIDADE));
    assert(addonstats_mudo_seguidas(chave) == addon[i].mudoSeg);
  }
}

static void congelada(const AddonsConsulta *captura, const char *id, int pedidos, int resultado) {
  Stream *fontes = NULL;
  atomic_store(&noAr, 0);
  int n = addons_consulta_consultar(captura, id, "movie", 1, NULL, NULL, &fontes);
  int total = atomic_load(&noAr);
  printf("  captura %s: %d pedidos, resultado %d\n", id, total, n);
  assert(n == resultado && total == pedidos);
  if (n == 1) assert(fontes && !strcmp(fontes[0].url, "https://host0.test/valida"));
  else assert(!fontes);
  free(fontes);
}

// O primeiro terminou. A aba ainda está visível enquanto o segundo busca.
static void recusaParcial(void) {
  AddonAba abas[2];
  AddonsInicioInfo info;
  addonstats_zerar();
  atomic_store(&noAr, 0);
  atomic_store(&reterSegundo, 1);
  addons_buscar("tt6100429", "movie");
  esperar_no_ar(2);
  for (int k = 0; k < 5000; k++) {
    if (addons_parcial_abas(abas, 2) == 2 && abas[0].estado != ADDON_ABA_BUSCANDO) break;
    usleep(1000);
  }
  assert(addons_parcial_abas(abas, 2) == 2 && abas[1].estado == ADDON_ABA_BUSCANDO);
  addons_inicio_info(&info);
  assert(info.semResposta == 0 && info.pendentes == 1);
  assert(abas[0].estado == ADDON_ABA_INCONCLUSIVA);
  atomic_store(&reterSegundo, 0);
  r4_drenar();
  assert(atomic_load(&noAr) == 2);
  puts("  429 parcial: o primeiro respondeu e o segundo continua pendente");
}

static void recusaComFonte(const char *destino) {
  addonstats_zerar();
  atomic_store(&noAr, 0);
  addons_buscar("tt6100432", "movie");
  esperar_fio_terminado();
  r4_drenar();
  assert(atomic_load(&noAr) == 2 && addons_estado() == ADD_PRONTO);
  assert(resumo.falhasVod == 1 && resumo.causaVod == 403);
  assert(addons_busca_incompleta() && nPublicadas == 1);
  char motivo[160];
  const char *dica = "anterior";
  assert(!addons_motivo_vazio_dica(motivo, sizeof motivo, &dica) && !dica);
  assert(!strcmp(publicada.provedor, "Add-on 1"));
  assert(!strcmp(publicada.url, "https://host1.test/filme.mkv"));
  assert(publicada.altura == 1080 && publicada.addonChave[0]);
  if (destino) {
    FILE *f = fopen(destino, "wb");
    assert(f && fwrite(&publicada, sizeof publicada, 1, f) == 1);
    assert(!fclose(f));
  }
}

int main(int argc, char **argv) {
  lista(1, "Add-on");

  // 1. B publicada: a leitura devolve B com o motivo da busca de B.
  atomic_store(&soltar, 0); atomic_store(&noAr, 0);
  addons_buscar("tt6100004", "movie");
  esperar_no_ar(1);
  r4_ausente("B no ar");
  atomic_store(&soltar, 1);
  esperar_fio_terminado();
  assert(addons_ocupado());                    // terminou mas ninguem colheu ainda
  r4_conferir("B terminada, nao colhida (a leitura colhe)", "tt6100004", "movie");
  assert(!addons_ocupado());

  // 2. A pedida com B ja publicada: com A no ar a de B foi substituida.
  atomic_store(&soltar, 0); atomic_store(&noAr, 0);
  addons_buscar("tt6100003", "movie");
  esperar_no_ar(1);
  r4_ausente("A no ar, B substituida");
  atomic_store(&soltar, 1);
  r4_drenar();
  r4_conferir("A concluida", "tt6100003", "movie");

  // 3. B em andamento substituida por A: o 429 de B nunca e o motivo de A.
  atomic_store(&soltar, 0); atomic_store(&noAr, 0);
  addons_buscar("tt6100429", "movie");
  esperar_no_ar(1);
  addons_buscar("tt6100003", "movie");
  r4_ausente("B no ar, A pedida por cima");
  atomic_store(&soltar, 1);
  r4_drenar();
  for (int k = 0; k < 5000 && addons_estado() != ADD_VAZIO; k++) usleep(1000);
  r4_drenar();
  r4_conferir("A concluiu por cima de B", "tt6100003", "movie");

  // 4. Serie B publicada depois: identidade e motivo dela.
  atomic_store(&soltar, 0); atomic_store(&noAr, 0);
  addons_buscar("tt6100005:1:2", "series");
  esperar_no_ar(1);
  r4_ausente("serie B no ar");
  atomic_store(&soltar, 1);
  r4_drenar();
  r4_conferir("serie B publicada", "tt6100005:1:2", "series");

  // 5. Leitura concorrente com o worker terminando: nada e lido ate o join
  //    (addons_estado dentro da leitura); depois e sempre o par de B.
  atomic_store(&soltar, 0); atomic_store(&noAr, 0);
  addons_buscar("tt6100004", "movie");
  esperar_no_ar(1);
  atomic_store(&soltar, 1);
  {
    char i[64], t[16], m[160];
    int k, lido = 0;
    for (k = 0; k < 20000 && !lido; k++) {
      lido = addons_alvo_atual(i, sizeof i, t, sizeof t, m, sizeof m);
      if (!lido) usleep(100);
    }
    assert(lido && !strcmp(i, "tt6100004") && !strcmp(t, "movie") && strstr(m, "não tem este título"));
    printf("  leitura concorrente: %s/%s apos %d tentativas\n", i, t, k);
  }

  const char *limite = "Muitas tentativas. Tente de novo mais tarde.";
  const char *incerto = "Não foi possível verificar";
  // Mesmo alvo, depois da publicacao e antes do join. Preserva o motivo e o GET.
  atomic_store(&noAr, 0);
  addons_buscar("tt6100429", "movie");
  esperar_fio_terminado();
  assert(addons_ocupado());
  addons_buscar("tt6100429", "movie");
  r4_drenar();
  char motivo[160];
  assert(atomic_load(&noAr) == 1);
  assert(addons_motivo_vazio(motivo, sizeof motivo) == 1 && !strcmp(motivo, limite));

  diagnostico("tt6100429", 1, limite, SEM_PENALIDADE);
  diagnostico("tt6100401", 1, "O provedor recusou (HTTP 401)", SEM_PENALIDADE);
  diagnostico("tt6100403", 1, "O provedor recusou (HTTP 403)", SEM_PENALIDADE);
  diagnostico("tt6100503", 2, "Erro HTTP 503", RESPOSTA_INUTILIZAVEL);
  diagnostico("tt6100000", 2, "Add-on 0 não respondeu", SEM_HTTP);
  diagnostico("tt6100200", 2, incerto, RESPOSTA_INUTILIZAVEL); // sem streams
  diagnostico("tt6100201", 2, incerto, RESPOSTA_INUTILIZAVEL); // array aberto
  diagnostico("tt6100202", 2, incerto, RESPOSTA_INUTILIZAVEL); // objeto externo truncado
  diagnostico("tt6100203", 1, "Add-on 0 respondeu: não tem este título", SEM_PENALIDADE);
  diagnostico("tt6100504", 2, "Add-on 0 respondeu: não tem este título", SEM_PENALIDADE);

  // A captura combina os IDs do mesmo titulo sem publicar o resultado na tela.
  addons_manifesto_lido(0, "{\"resources\":[{\"name\":\"stream\",\"types\":[\"movie\"],\"idPrefixes\":[\"tt\",\"kitsu:\"]}]}");
  AddonsConsulta *captura = addons_consulta_capturar();
  assert(captura);
  congelada(captura, "tt6100429", 1, -1);
  congelada(captura, "tt6100801", 2, -1); // vazio no IMDb, 429 no Kitsu
  congelada(captura, "tt6100505", 2, 1);  // 503 e nova tentativa com fonte
  congelada(captura, "tt6100802", 2, 1);  // 403 no IMDb, fonte valida no Kitsu
  // Uma recusa em qualquer id impede repetir o mesmo lote de pedidos.
  congelada(captura, "tt6100803", 2, -1); // 401 e 403
  congelada(captura, "tt6100804", 2, -1); // 503 e 429
  congelada(captura, "tt6100805", 2, -1); // transporte e 403
  congelada(captura, "tt6100806", 4, -1); // dois 503, segunda chance preservada
  congelada(captura, "tt6100807", 2, -1); // duas recusas iguais
  addons_consulta_liberar(captura);
  r4_conferir("captura nao altera o resultado da tela", "tt6100504", "movie");

  diagnostico("tt6100803", 2, incerto, SEM_PENALIDADE);
  diagnostico("tt6100804", 2, incerto, SEM_PENALIDADE);
  diagnostico("tt6100805", 2, incerto, SEM_PENALIDADE);
  diagnostico("tt6100806", 4, "Erro HTTP 503", RESPOSTA_INUTILIZAVEL);
  diagnostico("tt6100807", 2, "O provedor recusou (HTTP 401)", SEM_PENALIDADE);

  lista(2, "Add-on");
  diagnostico("tt6100429", 2, incerto, SEM_PENALIDADE); // 429 e vazio
  diagnostico("tt6100430", 2, limite, SEM_PENALIDADE);  // dois 429
  diagnostico("tt6100431", 2, incerto, SEM_PENALIDADE); // 429 e 403

  recusaParcial();
  recusaComFonte(argc > 1 ? argv[1] : NULL);

  // A lista trocada nunca pode reutilizar o motivo da configuracao anterior.
  lista(1, "Add-on");
  r4_ausente("lista substituida depois da publicacao");
  addons_buscar("tt6100429", "movie");
  esperar_fio_terminado();
  lista(2, "Add-on");
  r4_ausente("lista substituida antes do join");
  lista(1, "AIOStreams");
  diagnostico("tt6100204", 1, incerto, SEM_PENALIDADE);
  diagnostico("tt6100207", 1, incerto, SEM_PENALIDADE);
  diagnostico("tt6100209", 1, "AIOStreams 0 respondeu: não tem este título", SEM_PENALIDADE);
  diagnostico("tt6100205", 1, "AIOStreams 0 respondeu: não tem este título", SEM_PENALIDADE);
  captura = addons_consulta_capturar();
  assert(captura);
  congelada(captura, "tt6100207", 1, -1);
  congelada(captura, "tt6100208", 1, 1);
  congelada(captura, "tt6100209", 1, 0);
  congelada(captura, "tt6100204", 1, -1); // aviso de erro, resultado incompleto
  congelada(captura, "tt6100205", 1, 0);  // estatistica isolada nao e erro
  congelada(captura, "tt6100206", 1, 1);  // a fonte valida continua disponivel
  addons_consulta_liberar(captura);
  diagnostico("tt6100429", 1, limite, SEM_PENALIDADE);
  char chave[32];
  assert(addons_chave_estatistica(0, chave) && addonstats_aio_wait(chave, "movie") > 0);
  diagnostico("tt6100900", 0, limite, SEM_PENALIDADE);
  assert(addons_aio_history(0, "movie", NULL, 2) == 1);

  // A pausa continua valendo quando o plugin não trouxe nada. Uma fonte
  // de plugin já entregue, por outro lado, impede anunciar lista vazia.
  addons_definir_origem_extra(pluginProvider, pluginsActive);
  pluginsEnabled = 1;
  pluginSummary = (PlugResumo){ .enfileirados = 3, .terminados = 3 };
  diagnostico("tt6100901", 0, incerto, SEM_PENALIDADE);
  pluginSources = 1;
  atomic_store(&noAr, 0);
  addons_buscar("tt6100902", "movie");
  r4_drenar();
  assert(atomic_load(&noAr) == 0 && addons_estado() == ADD_PRONTO);
  const char *dica = "anterior";
  assert(!addons_motivo_vazio_dica(motivo, sizeof motivo, &dica) && !dica);
  pluginSources = pluginsEnabled = 0;
  puts("  fonte do plugin: nenhum diagnóstico de lista vazia");

  // Sem internet a culpa nao e do add-on; recusa e resposta vazia continuam.
  lista(2, "Add-on");
  addonstats_zerar();
  atomic_store(&noAr, 0);
  for (int i = 0; i < nAddon; i++) addon[i].mudoSeg = 0;
  addons_buscar("tt6100000", "movie");
  r4_drenar();
  char titulo[160];
  // Os dois mudos, com internet: a culpa continua deles.
  assert(resumo.consultados == 2 && !resumo.falhasVod);
  resumo.responderam = 0; resumo.semResposta = 2;
  assert(addons_motivo_vazio_dica(titulo, sizeof titulo, &dica) == 1);
  assert(!strcmp(titulo, "2 add-ons não responderam"));
  for (int i = 0; i < 3; i++)
    rede_saude_nota_desde(7, i ? "https://a.test/" : "https://b.test/", 1);
  assert(rede_saude_offline());
  assert(addons_motivo_vazio_dica(titulo, sizeof titulo, &dica) == 2);
  assert(!strcmp(titulo, "A TV está sem internet."));
  assert(dica && !strcmp(dica, "Confira a internet da TV e tente de novo, ou escolha outra fonte."));
  resumo.responderam = 1; resumo.semResposta = 1;
  assert(addons_motivo_vazio_dica(titulo, sizeof titulo, &dica) == 1);
  assert(!strcmp(titulo, "1 sem este título · 1 sem resposta"));
  resumo.responderam = 0; resumo.semResposta = 2;
  resumo.falhasVod = resumo.consultados; resumo.causaVod = 403;
  assert(addons_motivo_vazio_dica(titulo, sizeof titulo, &dica) == 1);
  assert(!strcmp(titulo, "O provedor recusou (HTTP 403)"));
  puts("  sem internet: a causa vence o add-on mudo, nunca a recusa");

  addons_encerrar();
  puts("addons_alvo_publicado: PASSA");
  return 0;
}
