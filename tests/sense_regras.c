#define _POSIX_C_SOURCE 200809L
// Testes da Onda 3 Lote D: senseregras (SR 1, compilador PT/EN, zero PII),
// sensepolitica (5 presets + frase livre + sofa/familia/infantil), senseacao
// (comandos + Desfazer com guarda de revisao + JSON restricoes), farolacha e
// farolbusca (filtragem e revalidacao tardia).
#include "../src/perfis.h"
#include "../src/admin.h"
#include "../src/perfilinfantil.h"
#include "../src/farolgosto.h"
#include "../src/farolficha.h"
#include "../src/farolsinal.h"
#include "../src/farolacha.h"
#include "../src/farolbusca.h"
#include "../src/farolconsent.h"
#include "../src/faroltexto.h"
#include "../src/senseregras.h"
#include "../src/sensepolitica.h"
#include "../src/sensesofa.h"
#include "../src/senseacao.h"
#include "../src/cacavisto.h"
#include "../src/catalogo.h"
#include "../src/lembrete.h"
#include "../src/rede.h"

#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

static pthread_mutex_t testMx = PTHREAD_MUTEX_INITIALIZER;

static const char *pasta(void) {
  const char *p = getenv("NUVIO_TESTE_DIR");
  assert(p && p[0]);
  return p;
}

static void camArq(char *dst, size_t cap, const char *nome) {
  snprintf(dst, cap, "%s/%s", pasta(), nome);
}

const char *dados_dir(void) { return pasta(); }

char *dados_ler(const char *nome) {
  char c[640];
  FILE *f;
  long z;
  char *b;
  if (!nome) return NULL;
  pthread_mutex_lock(&testMx);
  camArq(c, sizeof c, nome);
  f = fopen(c, "rb");
  if (!f) { pthread_mutex_unlock(&testMx); return NULL; }
  fseek(f, 0, SEEK_END);
  z = ftell(f);
  fseek(f, 0, SEEK_SET);
  if (z < 0) { fclose(f); pthread_mutex_unlock(&testMx); return NULL; }
  b = malloc((size_t)z + 1);
  if (!b) { fclose(f); pthread_mutex_unlock(&testMx); return NULL; }
  if (z > 0 && fread(b, 1, (size_t)z, f) != (size_t)z) {
    free(b);
    fclose(f);
    pthread_mutex_unlock(&testMx);
    return NULL;
  }
  b[z] = 0;
  fclose(f);
  pthread_mutex_unlock(&testMx);
  return b;
}

int dados_gravar(const char *nome, const char *conteudo) {
  char c[640];
  FILE *f;
  int ok = 0;
  if (!nome || !conteudo) return 0;
  pthread_mutex_lock(&testMx);
  camArq(c, sizeof c, nome);
  f = fopen(c, "wb");
  if (f) {
    ok = (fputs(conteudo, f) >= 0);
    if (fclose(f) != 0) ok = 0;
  }
  pthread_mutex_unlock(&testMx);
  return ok;
}

int dados_apagar(const char *nome) {
  char c[640];
  int r;
  if (!nome) return 0;
  pthread_mutex_lock(&testMx);
  camArq(c, sizeof c, nome);
  r = (remove(c) == 0);
  pthread_mutex_unlock(&testMx);
  return r;
}

// Stubs de perfis / UI / ajustes
void servidores_perfil_trocou(void) {}
void trava_invalidar_autorizacoes(void) {}
int  perfil_regra_tempo(float seconds) { (void)seconds; return 0; }
void perfil_regras_esquecer(void) {}
void plugins_perfil_mudou(void) {}
void fil_definir_perfil(int p) { (void)p; }
void cf_definir_perfil(int p) { (void)p; }
void ov_definir_perfil(int p) { (void)p; }
void fontepref_definir_perfil(int p) { (void)p; }
void legmem_definir_perfil(int p) { (void)p; }
void audiomem_definir_perfil(int p) { (void)p; }
void arteesc_definir_perfil(int p) { (void)p; }
int  ajustes_addons_do_principal(void) { return 1; }

static const char *mockAudioPref = "pt";
const char *ling_audio_preferido(void) { return mockAudioPref; }
const char *ling_audio(void) { return mockAudioPref; }

static const char *mockPerfisJson = NULL;
static const char *mockLocksJson = NULL;

const char *sessao_usuario(void) { return "conta-regras-teste"; }
int sessao_identidade_local_copiar(char *usuario, size_t nUsuario,
                                   char *jwt, size_t nJwt) {
  snprintf(usuario, nUsuario, "%s", sessao_usuario());
  snprintf(jwt, nJwt, "tok-regras");
  return 1;
}
void sessao_token_recusado(const char *tok) { (void)tok; assert(0); }
const char *nuvem_url(void) { return "https://nuvem.teste.invalido"; }

char *sessao_rpc(const char *funcao, const char *corpoJson, int *status) {
  (void)corpoJson;
  if (status) *status = 200;
  if (!strcmp(funcao, "get_sync_owner"))
    return strdup("\"00000000-0000-4000-8000-0000000000bb\"");
  if (!strcmp(funcao, "sync_pull_profiles"))
    return mockPerfisJson ? strdup(mockPerfisJson) : NULL;
  if (!strcmp(funcao, "sync_pull_profile_locks"))
    return mockLocksJson ? strdup(mockLocksJson) : NULL;
  if (!strcmp(funcao, "verify_profile_pin"))
    return strdup("false");
  return NULL;
}

char *nuvem_rpc_com(const char *funcao, const char *corpoJson,
                    const char *bearer, int *status) {
  if (bearer) return sessao_rpc(funcao, corpoJson, status);
  if (status) *status = 0;
  return NULL;
}

uint64_t nv_perfil_sessao_ler(void) { return perfis_sessao_geracao(); }

// Catalogo mockado
#define CAT_CAP 128
static CatItem  mockCat[CAT_CAP];
static int      mockCatN = 0;
static unsigned mockCatRev = 1;

static void zeraCatalogo(void) {
  memset(mockCat, 0, sizeof mockCat);
  mockCatN = 0;
  mockCatRev++;
}

static int addItemFull(const char *imdb, long tmdb, const char *tipo,
                       const char *titulo, const char *genero, const char *meta,
                       const char *origem, const char *provNome,
                       const char *classif, int nota, long malId, int nTemp) {
  int i;
  assert(mockCatN < CAT_CAP);
  i = mockCatN++;
  memset(&mockCat[i], 0, sizeof mockCat[i]);
  snprintf(mockCat[i].imdb, sizeof mockCat[i].imdb, "%s", imdb ? imdb : "");
  mockCat[i].tmdb = tmdb;
  mockCat[i].mal = malId;
  snprintf(mockCat[i].tipo, sizeof mockCat[i].tipo, "%s", tipo ? tipo : "movie");
  snprintf(mockCat[i].titulo, sizeof mockCat[i].titulo, "%s", titulo ? titulo : "");
  snprintf(mockCat[i].genero, sizeof mockCat[i].genero, "%s", genero ? genero : "");
  snprintf(mockCat[i].meta, sizeof mockCat[i].meta, "%s", meta ? meta : "");
  snprintf(mockCat[i].origem, sizeof mockCat[i].origem, "%s", origem ? origem : "");
  snprintf(mockCat[i].provNome, sizeof mockCat[i].provNome, "%s", provNome ? provNome : "");
  snprintf(mockCat[i].classificacao, sizeof mockCat[i].classificacao, "%s", classif ? classif : "");
  mockCat[i].nota = nota;
  if (nTemp > 0) {
    int cap = nTemp > CAT_TEMP_MAX ? CAT_TEMP_MAX : nTemp;
    mockCat[i].nTemporadas = cap;
    for (int t = 0; t < cap; t++) mockCat[i].temporadas[t] = t + 1;
  }
  mockCatRev++;
  return i;
}

int cat_n(void) { return mockCatN; }
unsigned cat_revisao(void) { return mockCatRev; }
const CatItem *cat_item(int i) { return (i >= 0 && i < mockCatN) ? &mockCat[i] : NULL; }
int cat_indice_por_imdb(const char *imdb) {
  if (!imdb) return -1;
  for (int i = 0; i < mockCatN; i++)
    if (!strcmp(mockCat[i].imdb, imdb)) return i;
  return -1;
}
int cat_copiar_item(int indice, CatItem *saida) {
  if (indice < 0 || indice >= mockCatN || !saida) return 0;
  *saida = mockCat[indice];
  return 1;
}
int cat_acrescentar(const CatItem *item) {
  if (!item || mockCatN >= CAT_CAP) return -1;
  mockCat[mockCatN] = *item;
  mockCatRev++;
  return mockCatN++;
}
int cacavisto_filme(const char *imdb, long tmdb, long long *quando) {
  (void)imdb; (void)tmdb;
  if (quando) *quando = 0;
  return 0;
}
int lembrete_achar(const char *canal, time_t ini, const char *titulo) {
  (void)canal; (void)ini; (void)titulo;
  return -1;
}
int lembrete_alternar(const char *canal, const char *nome, const char *titulo,
                      const char *base, time_t ini, time_t fim) {
  (void)canal; (void)nome; (void)titulo; (void)base; (void)ini; (void)fim;
  return 0;
}

// Consentimento / rede mock / callbacks
static int mockConsent = FAROL_CONSENT_SO_TV;
static int mockSeguro = 0;
static int mockOffline = 0;
static int mockAtualizado = 0;
static int mockHttpCalls = 0;
static char mockLastUrl[256] = "";
static char mockLastReqBody[2048] = "";
static const char *mockAssistRespJson = NULL;
static const char *mockBuscaRespJson = NULL;
static char mockBaseUrl[256] = "https://rec.teste.invalido";
static FarolGosto mockGosto;
static int mockGostoValido = 0;

int farolconsent_estado(void) { return mockConsent; }
int farolconsent_estado_perfil(int perfil) { (void)perfil; return mockConsent; }
int seguro_perfil_ativo(void) { return mockSeguro; }
int rede_saude_offline(void) { return mockOffline; }
const char *ajustes_tmdb_idioma(void) { return "pt-BR"; }
const char *app_tela_nome(void) { return "home"; }
const char *i18n(const char *s) { return s; }
uint16_t farolsinal_dia_atual(void) { return 210; }
int farolsinal_modelo(FarolGosto *dst) {
  if (!dst || !mockGostoValido) return 0;
  *dst = mockGosto;
  return 1;
}
void farol_gosto_atualizado(void) { mockAtualizado++; }
void farol_gosto_atualizado_fundo(void) {
  pthread_mutex_lock(&testMx);
  mockAtualizado++;
  pthread_mutex_unlock(&testMx);
}

size_t nv_rec_url_copiar(char *dst, size_t tam) {
  if (!mockBaseUrl[0]) { if (dst && tam) dst[0] = 0; return 0; }
  snprintf(dst, tam, "%s", mockBaseUrl);
  return strlen(dst);
}
int recomenda_cabecalhos(const char **cab, char *aut, size_t na,
                         char *via, size_t nv, char *perfil, size_t np) {
  (void)cab;
  snprintf(aut, na, "Authorization: Bearer tok-regras");
  snprintf(via, nv, "X-Nuvio-Via: test");
  snprintf(perfil, np, "X-Nuvio-Perfil: 1");
  return 1;
}
void trakt_http_recusada(void) {}
RedePararEstado rede_parar_trocar(int (*parar)(void *), void *u) {
  (void)parar; (void)u;
  RedePararEstado r = { NULL, NULL, 0 };
  return r;
}
int rede_pedir(const RedePedido *pedido, RedeResposta *resposta) {
  const char *payload = NULL;
  memset(resposta, 0, sizeof *resposta);
  pthread_mutex_lock(&testMx);
  mockHttpCalls++;
  snprintf(mockLastUrl, sizeof mockLastUrl, "%s", pedido && pedido->url ? pedido->url : "");
  if (pedido && pedido->corpo && pedido->n_corpo > 0) {
    size_t cpy = pedido->n_corpo < sizeof mockLastReqBody - 1
               ? pedido->n_corpo : sizeof mockLastReqBody - 1;
    memcpy(mockLastReqBody, pedido->corpo, cpy);
    mockLastReqBody[cpy] = 0;
  } else {
    mockLastReqBody[0] = 0;
  }
  if (pedido && pedido->url && strstr(pedido->url, "assistente"))
    payload = mockAssistRespJson;
  else if (pedido && pedido->url && strstr(pedido->url, "busca"))
    payload = mockBuscaRespJson;
  pthread_mutex_unlock(&testMx);

  if (payload) {
    resposta->erro = REDE_OK;
    resposta->status = 200;
    resposta->n_corpo = strlen(payload);
    resposta->corpo = strdup(payload);
    return 0;
  }
  resposta->erro = REDE_TRANSPORTE;
  resposta->status = 500;
  return -1;
}
void rede_resposta_limpar(RedeResposta *resposta) {
  if (!resposta) return;
  free(resposta->corpo);
  free(resposta->cabecalhos);
  memset(resposta, 0, sizeof *resposta);
}

static void dormir5ms(void) {
  struct timespec ts = { 0, 5000000L };
  nanosleep(&ts, NULL);
}

static SenseResposta esperarSensePronto(void) {
  SenseResposta r;
  memset(&r, 0, sizeof r);
  for (int i = 0; i < 200; i++) {
    SenseEstado st = senseacao_estado(&r);
    if (st == SENSE_EST_PRONTO) return r;
    dormir5ms();
  }
  assert(0 && "timeout waiting for senseacao");
  return r;
}

static FarolBuscaInfo esperarBuscaPronta(void) {
  FarolBuscaInfo info;
  memset(&info, 0, sizeof info);
  for (int i = 0; i < 200; i++) {
    FarolBuscaEstado st = farolbusca_estado(&info);
    if (st != FB_BUSCANDO) return info;
    dormir5ms();
  }
  assert(0 && "timeout waiting for farolbusca");
  return info;
}

static void lerArquivoBruto(const char *nome, char *dst, size_t cap) {
  char c[640];
  FILE *f;
  size_t n;
  camArq(c, sizeof c, nome);
  f = fopen(c, "rb");
  assert(f != NULL);
  n = fread(dst, 1, cap - 1, f);
  dst[n] = 0;
  fclose(f);
}

// ------------------------------------------------------------ grupos de teste

static void testGrupo1_PersistenciaSR1(void) {
  SenseRegras r, lido;
  uint64_t sess = perfis_sessao_geracao();
  uint64_t revIni, revDepois;
  char raw[512], cam[640];
  FILE *f;

  // Ausente == vazio sem erro.
  memset(&r, 0xA5, sizeof r);
  assert(senseregras_ler(1, &r) == 1);
  assert(r.flags == 0 && !r.livre.ativa);

  // Grava atomico SR 1 e confere em disco sem frases/PII.
  memset(&r, 0, sizeof r);
  r.flags = SR_F_SEM_TERROR | SR_F_PREFIRO_DUBLADO;
  r.livre.ativa = 1;
  r.livre.genero = SR_GEN_FICCAO;
  r.livre.polaridade = SR_POL_PREFERIR;
  r.livre.tipo = SR_TIPO_FILME;
  r.livre.maxMinutos = 95;

  revIni = senseregras_revisao();
  assert(senseregras_gravar(1, sess, &r) == 1);
  assert(senseregras_revisao() == revIni + 1);

  memset(&lido, 0, sizeof lido);
  assert(senseregras_ler(1, &lido) == 1);
  assert(lido.flags == r.flags);
  assert(lido.livre.ativa == 1 && lido.livre.genero == SR_GEN_FICCAO);
  assert(lido.livre.maxMinutos == 95 && lido.livre.tipo == SR_TIPO_FILME);

  lerArquivoBruto("sense-regras-p1.txt", raw, sizeof raw);
  assert(strncmp(raw, "SR 1\nperfil 1\n", 14) == 0);
  assert(strstr(raw, "ficcao") == NULL); // zero strings de texto livre/PII no disco

  // Rollback em entradas invalidas e falha de escrita (sem bump de revisao nem corrupcao).
  revDepois = senseregras_revisao();
  {
    SenseRegras inv = r;
    inv.livre.genero = (uint8_t)(SR_GEN_MAX + 3);
    assert(senseregras_gravar(1, sess, &inv) == 0);
    assert(senseregras_revisao() == revDepois);
  }
  assert(senseregras_gravar(0, sess, &r) == 0);
  assert(senseregras_gravar(1, 0, &r) == 0);
  assert(senseregras_revisao() == revDepois);

  // Arquivo corrompido volta seguro como vazio.
  camArq(cam, sizeof cam, "sense-regras-p1.txt");
  f = fopen(cam, "wb");
  assert(f != NULL);
  fputs("SR 9\nCORRUPT\n", f);
  fclose(f);
  memset(&lido, 0x5A, sizeof lido);
  assert(senseregras_ler(1, &lido) == 0);
  assert(lido.flags == 0 && !lido.livre.ativa);

  // Falha de E/S preserva estado anterior em RAM e disco (dir inexistente -> fopen falha; EISDIR -> rename falha e limpa .tmp).
  memset(&r, 0, sizeof r);
  r.flags = SR_F_SEM_ANIME;
  assert(senseregras_gravar(1, sess, &r) == 1);
  revDepois = senseregras_revisao();
  {
    char dirOrig[512];
    SenseRegras outro = { .flags = SR_F_SEM_TERROR };
    snprintf(dirOrig, sizeof dirOrig, "%s", pasta());
    setenv("NUVIO_TESTE_DIR", "/proc/self/fd/0/nao-existe", 1);
    assert(senseregras_gravar(1, sess, &outro) == 0);
    setenv("NUVIO_TESTE_DIR", dirOrig, 1);
  }
  assert(senseregras_revisao() == revDepois);
  assert(senseregras_ler(1, &lido) == 1 && lido.flags == SR_F_SEM_ANIME);

  {
    char dir2[640], nested[680];
    SenseRegras outro2 = { .flags = SR_F_SEM_TERROR };
    FILE *fd;
    camArq(dir2, sizeof dir2, "sense-regras-p2.txt");
    assert(mkdir(dir2, 0755) == 0);
    snprintf(nested, sizeof nested, "%s/guard", dir2);
    fd = fopen(nested, "wb");
    assert(fd != NULL);
    fclose(fd);
    revDepois = senseregras_revisao();
    assert(senseregras_gravar(2, sess, &outro2) == 0);
    assert(senseregras_revisao() == revDepois);
    remove(nested);
    rmdir(dir2);
  }

  // Limpa para o proximo grupo.
  memset(&r, 0, sizeof r);
  assert(senseregras_gravar(1, sess, &r) == 1);
  puts("  grupo 1 (SR 1 persistencia, corrupcao, rollback): ok");
}

static void testGrupo2_CompiladorEReconstrucao(void) {
  SenseRegraLivre rg, round;
  char rec[192];
  int parcial = 0;

  // PT & EN equivalentes + reconstrucao round-trip
  assert(senseregras_compilar("nunca recomende terror", &rg) == 1);
  assert(rg.ativa && rg.polaridade == SR_POL_EXCLUIR && rg.genero == SR_GEN_TERROR);
  assert(senseregras_reconstruir(&rg, rec, sizeof rec) == 1);
  assert(senseregras_compilar(rec, &round) == 1);
  assert(memcmp(&rg, &round, sizeof rg) == 0);

  assert(senseregras_compilar("never recommend horror", &round) == 1);
  assert(round.polaridade == SR_POL_EXCLUIR && round.genero == SR_GEN_TERROR);

  assert(senseregras_compilar("prefiro aventuras até 90 minutos", &rg) == 1);
  assert(rg.ativa && rg.polaridade == SR_POL_PREFERIR &&
         rg.genero == SR_GEN_AVENTURA && rg.maxMinutos == 90);
  assert(senseregras_reconstruir(&rg, rec, sizeof rec) == 1);
  assert(senseregras_compilar(rec, &round) == 1);
  assert(memcmp(&rg, &round, sizeof rg) == 0);

  assert(senseregras_compilar("prefiro filmes até 1h45", &rg) == 1);
  assert(rg.ativa && rg.tipo == SR_TIPO_FILME && rg.maxMinutos == 105);

  assert(senseregras_compilar("sem anime", &rg) == 1);
  assert(rg.ativa && rg.polaridade == SR_POL_EXCLUIR && rg.genero == SR_GEN_ANIME);

  assert(senseregras_compilar("no long series", &rg) == 1);
  assert(rg.ativa && rg.tipo == SR_TIPO_SERIE && rg.maxTemporadas == 3);

  assert(senseregras_compilar("prefiro dublado", &rg) == 1);
  assert(rg.ativa && rg.audio == SR_AUDIO_DUBLADO);

  // Rejeicao PII/URL/controle/contradicoes
  assert(senseregras_compilar_ex("sem terror usuario@exemplo.com", &rg, &parcial) == 0);
  assert(parcial == 0);
  assert(senseregras_compilar_ex("sem terror https://malicioso.invalid", &rg, &parcial) == 0);
  assert(parcial == 0);
  assert(senseregras_compilar_ex("prefiro drama www.site.org", &rg, &parcial) == 0);
  assert(parcial == 0);
  assert(senseregras_compilar_ex("sem terror mas prefiro comedia", &rg, &parcial) == 0);
  assert(senseregras_compilar_ex("filmes até 999 minutos", &rg, &parcial) == 0);
  assert(senseregras_compilar_ex("filmes e séries", &rg, &parcial) == 0);

  // Frase parcial: mantem erro, devolve parcial=1 com sugestao canonica sem token estranho.
  memset(&rg, 0, sizeof rg);
  assert(senseregras_compilar_ex("nunca recomende terror tokenSecretoXyz", &rg, &parcial) == 0);
  assert(parcial == 1 && rg.ativa == 1 && rg.genero == SR_GEN_TERROR);
  assert(senseregras_reconstruir(&rg, rec, sizeof rec) == 1);
  assert(strstr(rec, "tokenSecretoXyz") == NULL);

  puts("  grupo 2 (compilador PT/EN, reconstrucao, PII/parcial): ok");
}

static void popularCatalogoRegras(void) {
  zeraCatalogo();
  // 0: Terror 90m dublado
  addItemFull("tt0000201", 201, "movie", "Terror Curto", "Filme · Terror",
              "2024 · 90 min · PT-BR Dublado", "PT-BR Dublado", "", "16", 75, 0, 0);
  // 1: Comedia 95m dublada PT-BR
  addItemFull("tt0000202", 202, "movie", "Comedia 95", "Filme · Comédia",
              "2024 · 95 min · PT-BR Dublado", "PT-BR Dublado", "", "12", 82, 0, 0);
  // 2: Aventura 130m (acima de 1h45)
  addItemFull("tt0000203", 203, "movie", "Aventura Longa", "Filme · Aventura",
              "2024 · 130 min · Original EN", "Original EN", "", "12", 84, 0, 0);
  // 3: Drama com duracao desconhecida
  addItemFull("tt0000204", 204, "movie", "Drama Sem Min", "Filme · Drama",
              "2024 · Original", "Original", "", "14", 80, 0, 0);
  // 4: Animacao ocidental (NAO anime) 88m dublada ES (idioma diferente do pt-BR!)
  addItemFull("tt0000205", 205, "movie", "Animacao Ocidental", "Filme · Animação · Comédia",
              "2024 · 88 min · Español Doblado", "ES Dublado", "", "L", 86, 0, 0);
  // 5: Anime confirmado (MAL > 0 + genero Animacao/Anime) 90m
  addItemFull("mal:5114", 206, "anime", "Anime Confirmado", "Animação · Aventura",
              "2023 · 90 min · Japonês Original", "MAL Crunchy", "", "14", 90, 5114, 0);
  // 6: Serie curta (2 temporadas comprovadas)
  addItemFull("tt0000207", 207, "series", "Serie Curta", "Série · Comédia",
              "2023 · 2 temporadas · 42 min", "Original", "", "12", 85, 0, 2);
  // 7: Serie longa (5 temporadas)
  addItemFull("tt0000208", 208, "series", "Serie Longa", "Série · Drama",
              "2021 · 5 temporadas · 50 min", "PT-BR Dublado", "", "14", 88, 0, 5);
  // 8: Serie com temporadas desconhecidas
  addItemFull("tt0000209", 209, "series", "Serie Sem Temp", "Série · Drama",
              "2022 · 45 min", "Original", "", "12", 79, 0, 0);
}

static void testGrupo3_Politica5PresetsIntersecaoSofa(void) {
  SensePolitica pol;
  popularCatalogoRegras();

  // Baseline sem regras: tudo permitido.
  memset(&pol, 0, sizeof pol);
  snprintf(pol.idiomaAudio, sizeof pol.idiomaAudio, "pt");
  for (int i = 0; i < 9; i++) assert(sensepolitica_permite(&pol, &mockCat[i]) == 1);

  // Preset 1: Sem terror
  pol.regras.flags = SR_F_SEM_TERROR;
  assert(sensepolitica_permite(&pol, &mockCat[0]) == 0);
  assert(sensepolitica_permite(&pol, &mockCat[1]) == 1);

  // Preset 2: Filmes ate 1h45 -> omite >105 e omite duracao desconhecida, nao afeta series
  pol.regras.flags = SR_F_FILME_ATE_105;
  assert(sensepolitica_permite(&pol, &mockCat[1]) == 1); // 95 min
  assert(sensepolitica_permite(&pol, &mockCat[2]) == 0); // 130 min
  assert(sensepolitica_permite(&pol, &mockCat[3]) == 0); // desconhecida!
  assert(sensepolitica_permite(&pol, &mockCat[7]) == 1); // serie nao restringida

  // Preset 3: Sem anime -> barra Anime confirmado, mantem Animacao ocidental!
  pol.regras.flags = SR_F_SEM_ANIME;
  assert(sensepolitica_permite(&pol, &mockCat[5]) == 0); // mal:5114 / anime
  assert(sensepolitica_permite(&pol, &mockCat[4]) == 1); // Animacao ocidental

  // Preset 4: Sem series longas -> <=3 temporadas comprovadas; omite >3 e desconhecidas
  pol.regras.flags = SR_F_SEM_SERIES_LONGAS;
  assert(sensepolitica_permite(&pol, &mockCat[6]) == 1); // 2 temp
  assert(sensepolitica_permite(&pol, &mockCat[7]) == 0); // 5 temp
  assert(sensepolitica_permite(&pol, &mockCat[8]) == 0); // temp desconhecida!

  // Preset 5: Prefiro dublado -> bonus somente com evidencia de dub no idioma preferido!
  pol.regras.flags = SR_F_PREFIRO_DUBLADO;
  assert(sensepolitica_item_tem_dublado(&mockCat[1], "pt") == 1); // PT-BR Dublado
  assert(sensepolitica_item_tem_dublado(&mockCat[4], "pt") == 0); // ES Dublado != pt
  assert(sensepolitica_item_tem_dublado(&mockCat[2], "pt") == 0); // Original EN
  assert(sensepolitica_item_tem_dublado(&mockCat[6], "pt") == 0); // Original
  assert(sensepolitica_bonus(&pol, &mockCat[1]) >= 95);
  assert(sensepolitica_bonus(&pol, &mockCat[4]) == 0);
  assert(sensepolitica_bonus(&pol, &mockCat[2]) == 0);

  // Intersecao: preset Filmes ate 1h45 + regra livre max 90 min (exige <= 90!) + Sem terror
  pol.regras.flags = SR_F_SEM_TERROR | SR_F_FILME_ATE_105;
  pol.regras.livre.ativa = 1;
  pol.regras.livre.polaridade = SR_POL_PREFERIR;
  pol.regras.livre.maxMinutos = 90;
  assert(sensepolitica_permite(&pol, &mockCat[0]) == 0); // terror excluido apesar de 90m
  assert(sensepolitica_permite(&pol, &mockCat[1]) == 0); // 95 > 90
  assert(sensepolitica_permite(&pol, &mockCat[4]) == 1); // 88 <= 90

  // Gravacao real + integracao com sensepolitica_atual() no perfil 1 + infantil isolado
  mockAudioPref = "pt";
  {
    SenseRegras sr = { .flags = SR_F_SEM_TERROR | SR_F_SEM_ANIME };
    SensePoliticaSnap snap;
    assert(senseregras_gravar(1, perfis_sessao_geracao(), &sr) == 1);
    sensepolitica_atual(&snap);
    assert(sensepolitica_permite(&snap.pol, &mockCat[0]) == 0);
    assert(sensepolitica_permite(&snap.pol, &mockCat[5]) == 0);
    assert(sensepolitica_permite(&snap.pol, &mockCat[4]) == 1);

    // Intersecao com Sofa / Noite em Familia
    assert(sensesofa_definir(perfis_sessao_geracao(), 0x3, 1) == 1);
    sensepolitica_atual(&snap);
    assert(snap.pol.familia == 1);
    assert(sensepolitica_permite(&snap.pol, &mockCat[5]) == 0); // regra anime
    assert(sensepolitica_permite(&snap.pol, &mockCat[0]) == 0); // familia + regra terror
    assert(sensesofa_definir(perfis_sessao_geracao(), 0, 0) == 1);

    // Perfil infantil (perfil 3): bloqueia edicao e usa politica infantil limpa
    perfis_definir_ativo(3);
    assert(perfil_infantil_ativo() == 1);
    {
      SenseRegras tentativa = { .flags = SR_F_PREFIRO_DUBLADO };
      assert(senseregras_gravar(3, perfis_sessao_geracao(), &tentativa) == 0);
    }
    sensepolitica_atual(&snap);
    assert(snap.pol.infantil == 1 && snap.pol.regras.flags == 0);
    perfis_definir_ativo(1);
    memset(&sr, 0, sizeof sr);
    assert(senseregras_gravar(1, perfis_sessao_geracao(), &sr) == 1);
  }
  puts("  grupo 3 (5 presets, anime!=animacao, dublado idioma, intersecao/sofa/infantil): ok");
}

static void testGrupo4_SenseAcaoERestricoesJson(void) {
  SenseResposta resp;
  SenseRegras sr, vazio;
  int updAntes;

  memset(&vazio, 0, sizeof vazio);
  assert(senseregras_gravar(1, perfis_sessao_geracao(), &vazio) == 1);

  senseacao_iniciar();
  senseacao_teste_rede_desligada(0);

  // 1. Comando de regra permanente por voz/texto -> grava + atualiza + Desfazer valido
  updAntes = mockAtualizado;
  assert(senseacao_pedir("nunca recomende terror") > 0);
  resp = esperarSensePronto();
  assert(resp.blocos[0].tipo == SENSE_B_ACAO);
  assert(resp.blocos[0].acaoTipo == SENSE_AC_REGRAS);
  assert(resp.blocos[0].acaoExecutada == 1);
  assert(resp.temUndo && resp.undoDisponivel);
  assert(mockAtualizado > updAntes);
  assert(senseregras_ler(1, &sr) == 1 && sr.livre.ativa && sr.livre.genero == SR_GEN_TERROR);

  // Guarda de revisao: se outra tela editar regras depois, Desfazer da fala DEVE falhar!
  {
    SenseRegras ext = sr;
    ext.flags = SR_F_PREFIRO_DUBLADO;
    assert(senseregras_gravar(1, perfis_sessao_geracao(), &ext) == 1);
    assert(senseacao_desfazer() == 0);
    assert(senseregras_ler(1, &sr) == 1 && (sr.flags & SR_F_PREFIRO_DUBLADO));
    // Reconsulta estado -> undoDisponivel limpo!
    assert(senseacao_estado(&resp) == SENSE_EST_PRONTO);
    assert(resp.undoDisponivel == 0);
  }

  // Novo comando com revisao casada -> Desfazer reverte exatamente ao retrato anterior!
  assert(senseacao_pedir("prefiro filmes até 1h45") > 0);
  resp = esperarSensePronto();
  assert(resp.blocos[0].acaoExecutada == 1 && resp.undoDisponivel == 1);
  assert(senseregras_ler(1, &sr) == 1 && sr.livre.maxMinutos == 105 &&
         (sr.flags & SR_F_PREFIRO_DUBLADO));
  assert(senseacao_desfazer() == 1);
  assert(senseregras_ler(1, &sr) == 1 && sr.livre.genero == SR_GEN_TERROR &&
         sr.livre.polaridade == SR_POL_EXCLUIR && (sr.flags & SR_F_PREFIRO_DUBLADO));

  // Frase parcial/PII via senseacao_pedir -> NAO grava, NAO cria undo falso e NAO ecoa texto cru!
  assert(senseacao_pedir("sem terror piiSecreta@email.com") > 0);
  resp = esperarSensePronto();
  assert(resp.blocos[0].acaoExecutada == 0 && !resp.temUndo && !resp.undoDisponivel);
  assert(strstr(resp.fala, "piiSecreta") == NULL);
  assert(strstr(resp.blocos[0].acaoResumo, "piiSecreta") == NULL);

  assert(senseacao_pedir("nunca recomende anime tokenDesconhecido77") > 0);
  resp = esperarSensePronto();
  assert(resp.blocos[0].acaoExecutada == 0 && !resp.temUndo && !resp.undoDisponivel);
  assert(strstr(resp.fala, "tokenDesconhecido77") == NULL);
  assert(strstr(resp.blocos[0].acaoResumo, "tokenDesconhecido77") == NULL);

  // Bloqueio em perfil infantil, trava parental e modo seguro (nao grava nem cria falso undo)
  perfis_definir_ativo(3);
  assert(senseacao_pedir("nunca recomende drama") > 0);
  resp = esperarSensePronto();
  assert(resp.blocos[0].acaoBloqueada == 1 && !resp.temUndo && !resp.undoDisponivel);

  assert(perfil_ajustes_travar(3, 1) == 1);
  assert(perfil_ajustes_travados(3) == 1);
  assert(senseacao_pedir("nunca recomende drama") > 0);
  resp = esperarSensePronto();
  assert(resp.blocos[0].acaoBloqueada == 1 && !resp.temUndo && !resp.undoDisponivel);
  assert(perfil_ajustes_travar(3, 0) == 1);
  perfis_definir_ativo(1);

  mockSeguro = 1;
  assert(senseacao_pedir("nunca recomende drama") > 0);
  resp = esperarSensePronto();
  assert(resp.blocos[0].acaoBloqueada == 1 && !resp.temUndo && !resp.undoDisponivel);
  mockSeguro = 0;

  // Payload canonico POST /v1/farol/assistente com restricoes e sofa
  {
    SenseRegras srServ = { .flags = SR_F_SEM_TERROR | SR_F_FILME_ATE_105 };
    srServ.livre.ativa = 1;
    srServ.livre.polaridade = SR_POL_PREFERIR;
    srServ.livre.genero = SR_GEN_COMEDIA;
    srServ.livre.maxMinutos = 95;
    assert(senseregras_gravar(1, perfis_sessao_geracao(), &srServ) == 1);

    mockConsent = FAROL_CONSENT_SIM;
    mockOffline = 0;
    mockSeguro = 0;
    mockHttpCalls = 0;
    mockAssistRespJson =
      "{\"ok\":1,\"intencao\":\"buscar\",\"titulo\":\"Comedias\",\"subtitulo\":\"Leves\","
      "\"blocos\":[{\"tipo\":\"titulos\",\"titulo\":\"Sugestoes\",\"motivo\":\"Ok\","
      "\"itens\":[{\"imdb\":\"tt0000201\",\"tipo\":\"movie\",\"titulo\":\"Terror Curto\"},"
      "{\"imdb\":\"tt0000202\",\"tipo\":\"movie\",\"titulo\":\"Comedia 95\"}]}]}";
    assert(senseacao_pedir("me recomenda filmes leves") > 0);
    resp = esperarSensePronto();
    assert(mockHttpCalls == 1);
    assert(strstr(mockLastUrl, "/v1/farol/assistente") != NULL);
    assert(strstr(mockLastReqBody, "\"sofa\":false") != NULL);
    assert(strstr(mockLastReqBody, "\"restricoes\":{") != NULL);
    assert(strstr(mockLastReqBody, "\"sem_terror\":true") != NULL);
    assert(strstr(mockLastReqBody, "\"max_minutos\":95") != NULL);
    assert(strstr(mockLastReqBody, "\"preferir_generos\":[\"comedia\"]") != NULL);
    // Servidor mandou Terror (tt0000201) + Comedia 95 (tt0000202); TV filtra Terror fora!
    assert(resp.nBlocos >= 1 && resp.blocos[0].nTitulos == 1);
    assert(!strcmp(resp.blocos[0].titulos[0].imdb, "tt0000202"));

    // Com sofa ativo -> fica local, ZERO chamada HTTP!
    mockHttpCalls = 0;
    assert(sensesofa_definir(perfis_sessao_geracao(), 0x3, 0) == 1);
    assert(senseacao_pedir("me recomenda filmes leves") > 0);
    resp = esperarSensePronto();
    assert(mockHttpCalls == 0);
    assert(sensesofa_definir(perfis_sessao_geracao(), 0, 0) == 1);
  }

  mockAssistRespJson = NULL;
  mockConsent = FAROL_CONSENT_SO_TV;
  assert(senseregras_gravar(1, perfis_sessao_geracao(), &vazio) == 1);
  senseacao_encerrar();
  puts("  grupo 4 (senseacao comandos, guarda revisao, no-undo, JSON restricoes): ok");
}

static void testGrupo5_FarolAchaEFarolBuscaRevalidacao(void) {
  SenseRegras sr;
  FarolAchado ach[16];
  FarolBuscaItem itens[FAROL_BUSCA_IDS_MAX];
  unsigned rev = 0;
  int n;

  popularCatalogoRegras();
  memset(&sr, 0, sizeof sr);
  sr.flags = SR_F_SEM_TERROR | SR_F_SEM_ANIME | SR_F_FILME_ATE_105 | SR_F_SEM_SERIES_LONGAS;
  assert(senseregras_gravar(1, perfis_sessao_geracao(), &sr) == 1);

  // farolacha: exclui terror (201), >105 (203), duracao desconhecida (204), anime (206), serie longa (208), temp desc (209)
  n = farolacha_listar_rev(FA_SURPRESA, 0, ach, 16, 42u, &rev);
  assert(n > 0);
  for (int i = 0; i < n; i++) {
    const CatItem *ci = farolacha_item(&ach[i], rev);
    assert(ci != NULL);
    assert(strcmp(ci->imdb, "tt0000201") != 0);
    assert(strcmp(ci->imdb, "tt0000203") != 0);
    assert(strcmp(ci->imdb, "tt0000204") != 0);
    assert(strcmp(ci->imdb, "mal:5114") != 0);
    assert(strcmp(ci->imdb, "tt0000208") != 0);
    assert(strcmp(ci->imdb, "tt0000209") != 0);
  }

  // farolbusca: filtra resposta do servidor E revalida ao selecionar depois de endurecer regra!
  farolbusca_definir_auth("Authorization: Bearer tok", "X-Nuvio-Auth: nuvio");
  farolbusca_definir_url("https://rec.teste.invalido/v1/farol/busca");
  farolbusca_definir_privado(0);
  farolbusca_definir_consentimento(1);
  mockConsent = FAROL_CONSENT_SIM;
  mockOffline = 0;
  mockBuscaRespJson =
    "{\"ok\":1,\"ids\":[{\"tmdb\":201,\"imdb\":\"tt0000201\",\"tipo\":\"movie\"},"
    "{\"tmdb\":202,\"imdb\":\"tt0000202\",\"tipo\":\"movie\"},"
    "{\"tmdb\":205,\"imdb\":\"tt0000205\",\"tipo\":\"movie\"}],"
    "\"filtro\":{\"generos\":[],\"duracao_max\":null,\"decada\":null,\"parecido_com\":null,\"tipo\":\"qualquer\"},"
    "\"origem\":\"llm\",\"llm_status\":200}";
  assert(farolbusca_pedir("algo bom para hoje") == 1);
  {
    FarolBuscaInfo info = esperarBuscaPronta();
    assert(info.estado == FB_PRONTO);
  }
  n = farolbusca_resolver(itens, FAROL_BUSCA_IDS_MAX, NULL);
  assert(n == 2); // tt0000201 (Terror) foi filtrado! Ficam 202 (95m) e 205 (88m).
  for (int i = 0; i < n; i++) assert(strcmp(itens[i].imdb, "tt0000201") != 0);

  // Antes de endurecer, abrir 202 (95 min) funciona
  assert(farolbusca_abrir_item(&itens[0]) >= 0);

  // Endurece para max 90 min (tt0000202 passa a violar 95 > 90!)
  sr.livre.ativa = 1;
  sr.livre.polaridade = SR_POL_PREFERIR;
  sr.livre.maxMinutos = 90;
  assert(senseregras_gravar(1, perfis_sessao_geracao(), &sr) == 1);

  for (int i = 0; i < n; i++) {
    if (!strcmp(itens[i].imdb, "tt0000202")) {
      assert(farolbusca_abrir_item(&itens[i]) == -1);
      assert(farolbusca_selecionar(&itens[i]) == 0);
    } else if (!strcmp(itens[i].imdb, "tt0000205")) {
      assert(farolbusca_abrir_item(&itens[i]) >= 0);
      assert(farolbusca_selecionar(&itens[i]) == 1);
      {
        int idxSel = -1;
        assert(farolbusca_pediu_abrir(&idxSel) == 1 && idxSel >= 0);
      }
    }
  }

  mockBuscaRespJson = NULL;
  farolbusca_definir_url(NULL);
  farolbusca_definir_privado(-1);
  farolbusca_definir_consentimento(-1);
  mockConsent = FAROL_CONSENT_SO_TV;
  memset(&sr, 0, sizeof sr);
  assert(senseregras_gravar(1, perfis_sessao_geracao(), &sr) == 1);
  puts("  grupo 5 (farolacha + farolbusca filtragem e revalidacao tardia): ok");
}

static void testGrupo6_LimpezaPerfilELogout(void) {
  SenseRegras sr1 = { .flags = SR_F_SEM_TERROR };
  SenseRegras sr2 = { .flags = SR_F_SEM_ANIME };
  SenseRegras tmp;
  char c1[640], c2[640];

  assert(senseregras_gravar(1, perfis_sessao_geracao(), &sr1) == 1);
  perfis_definir_ativo(2);
  assert(senseregras_gravar(2, perfis_sessao_geracao(), &sr2) == 1);
  perfis_definir_ativo(1);

  camArq(c1, sizeof c1, "sense-regras-p1.txt");
  camArq(c2, sizeof c2, "sense-regras-p2.txt");
  assert(access(c1, F_OK) == 0 && access(c2, F_OK) == 0);

  // Remove somente perfil 2
  senseregras_apagar_perfil(2);
  assert(access(c2, F_OK) != 0);
  assert(access(c1, F_OK) == 0);
  assert(senseregras_ler(2, &tmp) == 1 && tmp.flags == 0);
  assert(senseregras_ler(1, &tmp) == 1 && tmp.flags == SR_F_SEM_TERROR);

  // Esquecer tudo (logout): apaga todos os arquivos e zera cache
  senseregras_esquecer();
  assert(access(c1, F_OK) != 0);
  assert(senseregras_ativas(&tmp) == 1 && tmp.flags == 0 && !tmp.livre.ativa);
  puts("  grupo 6 (apagar_perfil e esquecer tudo): ok");
}

int main(void) {
  static const char *P_INICIAL =
    "[{\"profile_index\":1,\"name\":\"Ana\",\"avatar_color_hex\":\"#26A69A\",\"is_primary\":true},"
    "{\"profile_index\":2,\"name\":\"Beto\",\"avatar_color_hex\":\"#FFA726\"},"
    "{\"profile_index\":3,\"name\":\"Lia\",\"avatar_color_hex\":\"#42A5F5\",\"is_child\":true}]";
  static const char *L_INICIAL =
    "[{\"profile_id\":1,\"pin_enabled\":false},"
    "{\"profile_id\":2,\"pin_enabled\":false},"
    "{\"profile_id\":3,\"pin_enabled\":false}]";

  mockPerfisJson = P_INICIAL;
  mockLocksJson = L_INICIAL;
  assert(perfis_puxar() == 3);
  assert(perfil_infantil_definir(3, 1) == 1);
  perfis_definir_ativo(1);
  sensesofa_teste_sincrono(1);

  testGrupo1_PersistenciaSR1();
  testGrupo2_CompiladorEReconstrucao();
  testGrupo3_Politica5PresetsIntersecaoSofa();
  testGrupo4_SenseAcaoERestricoesJson();
  testGrupo5_FarolAchaEFarolBuscaRevalidacao();
  testGrupo6_LimpezaPerfilELogout();

  sensesofa_encerrar();
  senseregras_esquecer();
  return 0;
}
