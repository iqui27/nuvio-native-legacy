// Reusa os fakes do diario/catalogo do teste de sinais. Inclui o modulo para
// conferir o estado interno nas fronteiras de ENOMEM e o formato FS 2.
#define main farol_sinal_fixture_main
#include "farol_sinal.c"
#undef main
#include "farolsinal.c"
#include "simkl.h"
#include <errno.h>

static const long long agoraTeste = 1767225600LL + 40 * 86400;
static int falhaRealloc, callbacks;
static size_t falhaMallocTamanho, falhaMallocMax;
static int32_t genDrama, genComedia;
void *__real_malloc(size_t);
void *__real_realloc(void *, size_t);
void *__wrap_malloc(size_t n) {
  if (falhaMallocTamanho && n >= falhaMallocTamanho &&
      n <= (falhaMallocMax ? falhaMallocMax : falhaMallocTamanho)) {
    falhaMallocTamanho = falhaMallocMax = 0;
    errno = ENOMEM;
    return NULL;
  }
  return __real_malloc(n);
}
void *__wrap_realloc(void *p, size_t n) {
  if (falhaRealloc && --falhaRealloc == 0) {
    errno = ENOMEM;
    return NULL;
  }
  return __real_realloc(p, n);
}
void farol_gosto_atualizado(void) { callbacks++; }

static void ficha(int tmdb, int genero) {
  FarolFicha f = {0};
  f.tmdb = tmdb;
  f.tipo = FF_FILME;
  f.genero[0] = genero;
  f.nGenero = 1;
  f.minutos = 90;
  f.ano = 2010;
  f.fonte = FF_DE_TMDB;
  farolsinal_ficha_ok(((int64_t)FF_FILME << 32) | tmdb, &f);
}

static void historico(FarolNotaSync *notas, int n) {
  for (int i = 0; i < n; i++) {
    FarolNotaSync *it = &notas[i];
    snprintf(it->id, sizeof it->id, "tt%d", 1000000 + i);
    it->tipo = DIARIO_FILME;
    it->tmdb = 10000 + i;
    it->nota = 8;
    it->quando = agoraTeste - 60;
    it->origem = FSIN_ORIG_SIMKL;
    if (i < C_MAX)
      cat_add(it->id, "movie", it->tmdb, i >= 12 ? "Comedia" : i % 2 ? "Drama" : "Acao", "Teste");
    else
      ficha((int)it->tmdb, genComedia);
  }
}

static unsigned char *le(const char *nome, size_t *n) {
  char cam[640];
  snprintf(cam, sizeof cam, "%s/%s", T_dir, nome);
  unsigned char *b = lerArq(cam, n);
  OK(b != NULL, "arquivo de teste ausente");
  return b;
}

static void confereArquivo(const char *nome, const unsigned char *antes, size_t n) {
  size_t atualN;
  unsigned char *atual = le(nome, &atualN);
  OK(atualN == n && !memcmp(antes, atual, n), "arquivo original alterado");
  free(atual);
}

static void escolhas(CatItem itens[5]) {
  for (int i = 0; i < 5; i++) {
    CatItem *it = &itens[i];
    memset(it, 0, sizeof *it);
    snprintf(it->imdb, sizeof it->imdb, "tt%d", 9000000 + i);
    strcpy(it->tipo, "movie");
    strcpy(it->genero, "Acao");
    strcpy(it->meta, "2010 · 2h");
    it->tmdb = 21000 + i;
  }
}

static void estadoRuim(int enomem) {
  FarolNotaSync notas[513] = {0};
  size_t ne, ng;
  const char *estado = "farol-sinal-p1.txt", *gosto = "farol-gosto-p1.txt";
  unsigned char *e = le(estado, &ne), *g = le(gosto, &ng);
  int drama = peso(FG_DIM_GENERO, genDrama), acao = peso(FG_DIM_GENERO, genAcao);
  OK(titulosModelo() == 513 && drama == 2405 && acao == 2405, "modelo inicial de 513 notas");
  CatItem escolha[5];
  escolhas(escolha);
  historico(notas, 513);
  int importou = farolsinal_importar_notas(1, 0, notas, 513);
  uint32_t depois = titulosModelo();
  fprintf(stderr, "FS 2 indisponivel: importar=%d, titulos=%u, Drama %d/%d, Acao %d/%d\n",
          importou, depois, drama, peso(FG_DIM_GENERO, genDrama), acao, peso(FG_DIM_GENERO, genAcao));
  if (importou || depois != 513 || peso(FG_DIM_GENERO, genDrama) != drama ||
      peso(FG_DIM_GENERO, genAcao) != acao) {
    free(e); free(g);
    FALHA("reenvio alterou historico com estado indisponivel");
  }
  OK(S.estadoFalhou, "carga incompleta nao marcou estadoFalhou");
  OK(S.cur == LLONG_MIN && S.curSeq == FSIN_SEQ_TODA, "varredura repetiria o diario");
  DiarioEntrada entradaAntiga;
  entrada(&entradaAntiga, notas[0].id, DIARIO_FILME, 0, 0, 0, 0);
  entradaAntiga.quando = notas[0].quando;
  dPoe(&entradaAntiga);
  dRecarrega();
  fatiaVarre(1);
  OK(titulosModelo() == 513 && peso(FG_DIM_GENERO, genAcao) == acao,
     "varredura repetiu diario com estado indisponivel");
  OK(!farolsinal_importacao_pode(1, FSIN_ORIG_SIMKL, 1, NULL, 0, NULL), "liberou importacao");
  OK(!farolsinal_importacao_marcar(1, 0, FSIN_ORIG_SIMKL, 1, "novo", 1), "avancou cursor");
  OK(!farolsinal_calibrar_cinco(1, 0, escolha, 5) && !callbacks, "liberou Escolha 5");
  // Exercita o descarregamento explicito, o worker, a troca e a saida.
  S.sujo = 1;
  OK(!descarregarEstadoImportacao(1), "descarregou estado indisponivel");
  farolsinal_gravar();
  S.largadaVarrida = 1; S.diaFrio = 0; S.ultGrav = 0; S.sujo = 1;
  trabFatia();
  S.sujo = 1;
  T_perfil = 2; farolsinal_iniciar();
  // Volta ao perfil com a mesma falha antes de testar o flush da saida.
  T_perfil = 1;
  if (enomem) falhaRealloc = 2;
  farolsinal_iniciar();
  farolsinal_sair();
  confereArquivo(estado, e, ne);
  confereArquivo(gosto, g, ng);
  free(e); free(g);
}

static void tmdb(const char *fase) {
  const char *json = "{\"movies\":["
    "{\"user_rating\":8,\"user_rated_at\":\"2026-02-08T00:00:00Z\",\"movie\":{\"ids\":{\"tmdb\":1000}}},"
    "{\"user_rating\":8,\"user_rated_at\":\"2026-02-08T00:00:00Z\",\"movie\":{\"ids\":{\"tmdb\":1001}}}]}";
  FarolNotaSync notas[2];
  char cursor[64], salvo[64];
  int completo = 0;
  ficha(1000, 18); ficha(1001, 28);
  OK(simkl_ler_notas(json, notas, 2, cursor, sizeof cursor) == 2 &&
     !strcmp(notas[0].id, "tmdb:1000") && !strcmp(notas[1].id, "tmdb:1001") &&
     notas[0].quando == notas[1].quando, "parser Simkl perdeu IDs TMDB");
  if (!strcmp(fase, "tmdb-reenvio"))
    OK(farolsinal_importacao_pode(1, FSIN_ORIG_SIMKL, 1, salvo, sizeof salvo, &completo) &&
       completo && !strcmp(cursor, salvo), "cursor Simkl perdido na recarga");
  OK(farolsinal_importar_notas(1, 0, notas, 2), "lote Simkl incompleto");
  OK(farolsinal_importacao_marcar(1, 0, FSIN_ORIG_SIMKL, 1, cursor, 1), "salva completo");
  OK(farolsinal_importacao_pode(1, FSIN_ORIG_SIMKL, 1, salvo, sizeof salvo, &completo) &&
     completo && !strcmp(cursor, salvo), "le completo do Simkl");
  fprintf(stderr, "TMDB Simkl: %u titulos, %d creditos, completo=%d\n", titulosModelo(), S.nCred, completo);
  OK(titulosModelo() == 2 && S.nCred == 2, "dois TMDB no mesmo segundo colidiram");
  OK(baseImdbHash("tmdb:1000") != baseImdbHash("tmdb:1001") &&
     baseImdbHash("tmdb:1000:2:3") == baseImdbHash("tmdb:1000"), "hash de origem TMDB");
  char id[64];
  OK(normalizarObraId(" TMDB:1000:2:3 /extra", id, sizeof id) && !strcmp(id, "tmdb:1000"), "TMDB episodio");
  OK(normalizarObraId("kitsu:12345", id, sizeof id) && !strcmp(id, "kitsu:12345"), "ID Kitsu");
  OK(normalizarObraId("tvdb:99", id, sizeof id) && !strcmp(id, "tvdb:99"), "ID TVDB");
  OK(normalizarObraId("TT123:2", id, sizeof id) && !strcmp(id, "tt123"), "IMDb avulso");
  OK(!normalizarObraId(":123", id, sizeof id) && !normalizarObraId("tmdb:", id, sizeof id) &&
     !normalizarObraId("tmdb:1000:2:3", id, 9), "ID invalido ou truncado");
}

static void kitsu(void) {
  FarolNotaSync notas[] = {
    {.id = "kitsu:7442:3", .tipo = DIARIO_SERIE, .nota = 8,
     .quando = agoraTeste - 60, .origem = FSIN_ORIG_SIMKL},
    {.id = "kitsu:9536:3", .tipo = DIARIO_SERIE, .nota = 8,
     .quando = agoraTeste - 60, .origem = FSIN_ORIG_SIMKL},
  };
  int indices[] = {cat_add("kitsu:7442", "series", 0, "Drama", "Anime A"),
                   cat_add("kitsu:9536", "series", 0, "Acao", "Anime B")};
  OK(farolsinal_importar_notas(1, 0, notas, 2), "lote Kitsu incompleto");
  OK(titulosModelo() == 2 && S.nCred == 2, "Kitsu com episodio absoluto perdeu identidades");
  uint32_t anterior = 0;
  for (int i = 0; i < 2; i++) {
    const CatItem *base = &C_it[indices[i]];
    CatItem ep = *base;
    snprintf(ep.imdb, sizeof ep.imdb, "%s", notas[i].id);
    farolsinal_origem(&ep, FS_ORIGEM_FAROL);
    farolsinal_uso_aberta(base, 0);
    OK(S.ori[i].h == S.usoAlvo.h && S.usoAlvo.h == mapa_hash_titulo(base->imdb) &&
       S.usoAlvo.h != anterior, "origem e uso Kitsu devem identificar a mesma obra");
    farolsinal_uso_tocada(&ep);
    OK(S.uso.tocadas == (unsigned)(i + 1), "uso ignorou episodio absoluto Kitsu");
    anterior = S.usoAlvo.h;
  }
  char id[sizeof ((CatItem *)0)->imdb];
  OK(normalizarObraId("kitsu:7442:1:4", id, sizeof id) && !strcmp(id, "kitsu:7442"),
     "ID Kitsu com temporada e episodio");
  OK(!normalizarObraId("kitsu::3", id, sizeof id), "ID Kitsu vazio aceito");
}

static void notasDatadas(const char *fase) {
  cat_add("tt9000000", "movie", 21000, "Acao", "Filme B");
  if (!strcmp(fase, "sem-data")) {
    farolsinal_trakt_notas(1, "[{\"type\":\"movie\",\"rating\":8,\"movie\":{\"ids\":{\"imdb\":\"tt9000000\",\"tmdb\":21000}}}]");
    OK(peso(FG_DIM_GENERO, genAcao) == 512, "nota 8 inicial");
    return;
  }
  FarolNotaSync it = {.id = "tt9000000", .tipo = DIARIO_FILME,
                      .tmdb = 21000, .nota = 2, .quando = agoraTeste - 120,
                      .origem = FSIN_ORIG_TRAKT};
  OK(peso(FG_DIM_GENERO, genAcao) == 512, "peso sem data persistido");
  OK(farolsinal_importar_notas(1, 0, &it, 1), "correcao datada importada");
  int corrigido = peso(FG_DIM_GENERO, genAcao);
  fprintf(stderr, "correcao datada: peso de Acao 512 -> %d\n", corrigido);
  OK(corrigido < 0, "nota sem data bloqueou correcao datada");
  it.quando -= 60; it.nota = 9;
  OK(farolsinal_importar_notas(1, 0, &it, 1) && peso(FG_DIM_GENERO, genAcao) == corrigido,
     "data velha regrediu nota");
  it.quando = 0; it.origem = FSIN_ORIG_SIMKL;
  OK(farolsinal_importar_notas(1, 0, &it, 1) && peso(FG_DIM_GENERO, genAcao) == corrigido,
     "nota sem data de outra origem regrediu nota datada");
}

static void atomica(const char *fase) {
  FarolNotaSync notas[512] = {0};
  int despejo = !strcmp(fase, "atomica-despejo");
  int io = !strcmp(fase, "atomica-grava");
  int n = despejo ? 512 : 510;
  char destino[800], anterior[800];
  CatItem itens[5];
  size_t ne, ng, nf;
  historico(notas, n);
  if (despejo) {
    for (int i = 0; i < n; i++) farolsinal_mais_assim(&C_it[i]);
    farolsinal_gravar();
    OK(S.nCredLoc == n, "prepara janela local cheia");
  } else {
    OK(farolsinal_importar_notas(1, 0, notas, n), "prepara 510 creditos");
  }
  OK(titulosModelo() == (unsigned)n && S.nCred == n, "historico inicial");
  escolhas(itens);
  const char *estado = "farol-sinal-p1.txt", *gosto = "farol-gosto-p1.txt", *fichas = "farol-fichas.bin";
  unsigned char *e = le(estado, &ne), *g = le(gosto, &ng), *f = le(fichas, &nf);
  FarolFichaCache fc = S.fc;
  FarolGosto modelo = S.g;
  Ali ali[FSIN_ALIAS_N];
  int64_t obra[FSIN_OBRA_N];
  memcpy(ali, S.ali, sizeof ali);
  memcpy(obra, S.obra, sizeof obra);
  int nCredLoc = S.nCredLoc, nObra = S.nObra, obraProx = S.obraProx, nAli = S.nAli;
  Cred cred[512];
  memcpy(cred, S.cred, (size_t)n * sizeof *cred);
  int sujo = S.sujo, fichaSujo = S.fichaSujo;
  long long ultGrav = S.ultGrav;
  if (!strcmp(fase, "atomica")) falhaRealloc = 1;
  else if (!strcmp(fase, "atomica-clone")) falhaMallocTamanho = sizeof S.fc;
  else if (!strcmp(fase, "atomica-modelo")) falhaMallocTamanho = FAROL_GOSTO_TXT_MAX + 1;
  else if (despejo || !strcmp(fase, "atomica-fichas")) falhaMallocTamanho = FAROL_FICHA_BIN_MAX;
  else if (io) {
    // Rejeita o rename do estado depois de gravar o modelo.
    snprintf(destino, sizeof destino, "%s/%s", T_dir, estado);
    snprintf(anterior, sizeof anterior, "%s/%s.anterior", T_dir, estado);
    OK(rename(destino, anterior) == 0 && mkdir(destino, 0700) == 0,
       "prepara falha de gravacao");
  } else {
    // A reserva do FS 2 com 515 creditos e 515 obras fica nessa faixa.
    falhaMallocTamanho = 130000; falhaMallocMax = 140000;
  }
  int ok = farolsinal_calibrar_cinco(1, 0, itens, 5);
  fprintf(stderr, "Escolha 5 (%s): retorno=%d, titulos=%u, creditos=%d, callbacks=%d\n",
          fase, ok, titulosModelo(), S.nCred, callbacks);
  if (io)
    OK(rmdir(destino) == 0 && rename(anterior, destino) == 0, "restaura caminho do estado");
  int restaurou = !ok && !falhaRealloc && !falhaMallocTamanho && !callbacks &&
                  titulosModelo() == (unsigned)n && S.nCred == n && S.nCredLoc == nCredLoc &&
                  !memcmp(cred, S.cred, (size_t)n * sizeof *cred) &&
                  !memcmp(&modelo, &S.g, sizeof modelo) && !memcmp(&fc, &S.fc, sizeof fc) &&
                  nObra == S.nObra && obraProx == S.obraProx && !memcmp(obra, S.obra, sizeof obra) &&
                  nAli == S.nAli && !memcmp(ali, S.ali, sizeof ali) &&
                  sujo == S.sujo && fichaSujo == S.fichaSujo && ultGrav == S.ultGrav;
  farolsinal_sair();
  confereArquivo(estado, e, ne); confereArquivo(gosto, g, ng); confereArquivo(fichas, f, nf);
  free(e); free(g); free(f);
  OK(restaurou, "Escolha 5 deixou credito parcial apos falha");
}

static void volume(int comSemData) {
  struct timespec ini, fim;
  char cam[640];
  snprintf(cam, sizeof cam, "%s/farol-sinal-p1.txt", T_dir);
  FILE *f = fopen(cam, "w");
  OK(f != NULL, "abre fixture FS 2");
  fprintf(f, "FS 2 1 1 0 0\n");
  for (int i = 1; i <= 65536; i++) {
    if (i % 2)
      fprintf(f, "m 0 %d %d %d %d%s\n", i, i % 513, 1 + i % 2, 7 + i % 4,
              comSemData ? " 1" : "");
    fprintf(f, "c %d %d %d %lld %d 512 3 %d\n", i, i, i, agoraTeste, i, K_NOTA);
    if (!(i % 2))
      fprintf(f, "m 0 %d %d %d %d\n", i, i % 513, 1 + i % 2, 7 + i % 4);
    if (!(i % 128)) {
      int local = 65536 + i / 128;
      fprintf(f, "c %d %d %d %lld %d 512 3 %d\n", local, local, local, agoraTeste, local, K_MAIS);
    }
  }
  fputs("z 0 66048 65536 0 0 0\n", f);
  OK(fclose(f) == 0, "fecha fixture FS 2");
  clock_gettime(CLOCK_MONOTONIC, &ini);
  farolsinal_iniciar();
  clock_gettime(CLOCK_MONOTONIC, &fim);
  double ms = (fim.tv_sec - ini.tv_sec) * 1000.0 + (fim.tv_nsec - ini.tv_nsec) / 1e6;
  fprintf(stderr, "FS 2: %d importados + %d locais em %.3f ms\n", S.nCred - S.nCredLoc, S.nCredLoc, ms);
  OK(S.nCred == 66048 && S.nCredLoc == 512, "perdeu creditos na carga");
  int j = 0;
  for (int i = 1; i <= 65536; i++) {
    const Cred *c = &S.cred[j++];
    OK(c->eh == (uint64_t)i && c->orig == 1 + i % 2 && c->nota == 7 + i % 4 &&
       c->aplicado == i % 513 && c->semData == (comSemData && (i % 2)),
       "metadados migraram de credito");
    if (!(i % 128)) {
      const Cred *local = &S.cred[j++];
      OK(credLocal(local) && local->eh == (uint64_t)(65536 + i / 128) &&
         local->aplicado == 512 && !local->semData, "credito local intercalado alterado");
    }
  }
#ifdef FSIN_TESTE_TEMPO
  OK(ms < 500.0, "carregamento excedeu 500 ms");
#endif
}

static void indiceOpcional(void) {
  char cam[640];
  snprintf(cam, sizeof cam, "%s/farol-sinal-p1.txt", T_dir);
  FILE *f = fopen(cam, "w");
  OK(f != NULL, "abre FS 2 intercalado");
  fputs("FS 2 1 1 0 0\n", f);
  for (int i = 1; i <= 40; i++)
    fprintf(f, "c %d %d %d %lld %d 512 3 %d\n", i, i, i, agoraTeste, i, K_NOTA);
  fputs("m 0 40 256 2 8 1\nm 0 41 -512 1 2 0\n", f);
  fprintf(f, "c 41 41 41 %lld 41 512 3 %d\n", agoraTeste, K_NOTA);
  fputs("z 0 41 2 0 0 0\n", f);
  OK(fclose(f) == 0, "fecha FS 2 intercalado");
  falhaMallocTamanho = (128 + 41) * sizeof(int);
  farolsinal_iniciar();
  OK(!falhaMallocTamanho && S.nCred == 41 && !S.estadoFalhou, "ENOMEM no indice descartou o estado");
  OK(S.cred[39].semData && S.cred[39].aplicado == 256 && S.cred[39].orig == 2 &&
     S.cred[39].nota == 8, "fallback linear perdeu metadados");
  OK(!S.cred[40].semData && S.cred[40].aplicado == -512 && S.cred[40].orig == 1 &&
     S.cred[40].nota == 2, "metadados anteriores ao credito se perderam no fallback");

}

static void estadoInvalido(const char *fase) {
  static const char *const rodapesInvalidos[] = {
    "", "z 0 1 0 0 0 0\n", "z 0 1 1 0 0 0\n\n", "z 0 1 1 0 0 0 extra\n",
    "z 1 1 1 0 0 0\n", "z 4294967296 1 1 0 0 0\n",
  };
  static const char *const sdInvalidos[] = {
    " 4294967297", " 2", "  1", "\t1", " 01", " 1 ", " 1 extra", " ",
  };
  char buf[160];
  if (!strcmp(fase, "sd")) {
    for (size_t i = 0; i < sizeof sdInvalidos / sizeof *sdInvalidos; i++) {
      int n = snprintf(buf, sizeof buf,
                       "FS 2 1 1 0 0\nc 1 1 1 1 1 512 3 %d\nm 0 1 -512 1 2%s\nz 0 1 1 0 0 0\n",
                       K_NOTA, sdInvalidos[i]);
      OK(!aplicaEstado(buf, (size_t)n), "FS 2 aceitou sd invalido");
    }
  } else {
    for (size_t i = 0; i < sizeof rodapesInvalidos / sizeof *rodapesInvalidos; i++) {
      int n = snprintf(buf, sizeof buf, "FS 2 1 1 0 0\nc 1 1 1 1 1 512 3 %d\nm 0 1 -512 1 2\n%s",
                       K_NOTA, rodapesInvalidos[i]);
      OK(!aplicaEstado(buf, (size_t)n), "FS 2 aceitou rodape invalido");
    }
  }
}

static void estadoLegado(void) {
  char buf[160];
  int n = snprintf(buf, sizeof buf, "FS 1 1 1 4321\nc 1 1 1 1 1 512 3 %d\n", K_MAIS);
  S.perfil = 1;
  OK(aplicaEstado(buf, (size_t)n) && S.nCred == 1 && S.nCredLoc == 1 &&
     S.cur == 4321 && S.curSeq == FSIN_SEQ_TODA, "FS 1 com credito sem rodape deve carregar");
  credLimpa();
  S.perfil = 0;
}

int main(int argc, char **argv) {
  OK(argc == 3, "uso: farol_sinal_r7 <fase> <diretorio>");
  const char *fase = argv[1];
  snprintf(T_dir, sizeof T_dir, "%s", argv[2]);
  T_now = agoraTeste;
  genAcao = (int32_t)mapa_hash_nome("Acao");
  genDrama = (int32_t)mapa_hash_nome("Drama");
  genComedia = (int32_t)mapa_hash_nome("Comedia");
  farolsinal_relogio(fakeS, fakeMs);
  farolsinal_pasta(T_dir);
  if (!strcmp(fase, "volume") || !strcmp(fase, "volume-sem-data")) {
    volume(!strcmp(fase, "volume-sem-data"));
  } else if (!strcmp(fase, "indice-opcional")) {
    indiceOpcional();
  } else if (!strcmp(fase, "sd") || !strcmp(fase, "rodape")) {
    S.perfil = 1;
    estadoInvalido(fase);
    S.perfil = 0;
  } else if (!strcmp(fase, "legado")) {
    estadoLegado();
  } else {
    if (!strcmp(fase, "estado-enomem")) falhaRealloc = 2;
    farolsinal_iniciar();
    if (!strcmp(fase, "prepara") || !strcmp(fase, "recupera")) {
      int n = !strcmp(fase, "prepara") ? 513 : 514;
      FarolNotaSync notas[514] = {0};
      historico(notas, n);
      OK(farolsinal_importar_notas(1, 0, notas, n) && titulosModelo() == (unsigned)n &&
         S.nCred == n, "historico preservado no terceiro processo: 513 + 1");
    } else if (!strcmp(fase, "estado-enomem") || !strncmp(fase, "estado-truncado", 15)) {
      OK(!falhaRealloc, "injecao de ENOMEM nao atingiu a carga");
      estadoRuim(!strcmp(fase, "estado-enomem"));
      return 0;
    } else if (!strncmp(fase, "tmdb", 4)) tmdb(fase);
    else if (!strcmp(fase, "sem-data") || !strcmp(fase, "datada")) notasDatadas(fase);
    else if (!strcmp(fase, "kitsu")) kitsu();
    else if (!strncmp(fase, "atomica", 7)) atomica(fase);
    else FALHA("fase desconhecida");
  }
  farolsinal_sair();
  return 0;
}
