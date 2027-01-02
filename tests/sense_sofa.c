#define _POSIX_C_SOURCE 200809L
// Testes da Onda 3 Lote C: sessao no sofa multi-perfil, Noite em familia,
// sensepolitica, seguranca de PIN/trava/infantil e executor/undo em senseacao.
#include "../src/perfis.h"
#include "../src/admin.h"
#include "../src/perfilinfantil.h"
#include "../src/farolgosto.h"
#include "../src/farolficha.h"
#include "../src/farolsinal.h"
#include "../src/farolacha.h"
#include "../src/farolconsent.h"
#include "../src/faroltexto.h"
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
#include <time.h>
#include <unistd.h>

// ------------------------------------------------ mocks & infraestrutura -----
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

// Stubs exigidos por perfis.c e perfilinfantil.c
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

// Sessao / RPC falsa (sem rede real)
static const char *mockPerfisJson = NULL;
static const char *mockLocksJson = NULL;
static int         mockLocksStatus = 200;

const char *sessao_usuario(void) { return "conta-sofa-teste"; }
int sessao_identidade_local_copiar(char *usuario, size_t nUsuario,
                                   char *jwt, size_t nJwt) {
  snprintf(usuario, nUsuario, "%s", sessao_usuario());
  snprintf(jwt, nJwt, "tok-sofa");
  return 1;
}
void sessao_token_recusado(const char *tok) { (void)tok; assert(0); }
const char *nuvem_url(void) { return "https://nuvem.teste.invalido"; }

char *sessao_rpc(const char *funcao, const char *corpoJson, int *status) {
  (void)corpoJson;
  if (status) *status = 200;
  if (!strcmp(funcao, "get_sync_owner"))
    return strdup("\"00000000-0000-4000-8000-0000000000aa\"");
  if (!strcmp(funcao, "sync_pull_profiles"))
    return mockPerfisJson ? strdup(mockPerfisJson) : NULL;
  if (!strcmp(funcao, "sync_pull_profile_locks")) {
    if (status) *status = mockLocksStatus;
    return mockLocksJson ? strdup(mockLocksJson) : NULL;
  }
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

// Catalogo & cacavisto
#define CAT_CAP 128
static CatItem  mockCat[CAT_CAP];
static int      mockCatN = 0;
static unsigned mockCatRev = 1;

static void zeraCatalogo(void) {
  memset(mockCat, 0, sizeof mockCat);
  mockCatN = 0;
  mockCatRev++;
}

static int addCatalogo(const char *imdb, const char *tipo, const char *titulo,
                       const char *genero, const char *meta,
                       const char *classif, int nota) {
  int i;
  assert(mockCatN < CAT_CAP);
  i = mockCatN++;
  memset(&mockCat[i], 0, sizeof mockCat[i]);
  snprintf(mockCat[i].imdb, sizeof mockCat[i].imdb, "%s", imdb ? imdb : "");
  snprintf(mockCat[i].tipo, sizeof mockCat[i].tipo, "%s", tipo ? tipo : "movie");
  snprintf(mockCat[i].titulo, sizeof mockCat[i].titulo, "%s", titulo ? titulo : "");
  snprintf(mockCat[i].genero, sizeof mockCat[i].genero, "%s", genero ? genero : "");
  snprintf(mockCat[i].meta, sizeof mockCat[i].meta, "%s", meta ? meta : "2024 · 100 min");
  snprintf(mockCat[i].classificacao, sizeof mockCat[i].classificacao, "%s", classif ? classif : "");
  mockCat[i].nota = nota;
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
int cacavisto_filme(const char *imdb, long tmdb, long long *quando) {
  (void)imdb; (void)tmdb; (void)quando;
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

// Consentimento / modelo ativo / callbacks do Farol / HTTP zero
static int        mockConsentPorPerfil[CONTA_PERFIL_MAX + 1];
static int        mockSeguro = 0;
static int        mockOffline = 0;
static uint16_t   mockDia = 200;
static FarolGosto mockModelos[CONTA_PERFIL_MAX + 1];
static int        mockModelosValidos[CONTA_PERFIL_MAX + 1];
static int        mockHttpChamadas = 0;
static int        mockAtualizado = 0;
static int        mockAtualizadoFundo = 0;

int farolconsent_estado_perfil(int perfil) {
  if (perfil < 1 || perfil > CONTA_PERFIL_MAX) return 0;
  return mockConsentPorPerfil[perfil];
}
int farolconsent_estado(void) { return farolconsent_estado_perfil(perfis_ativo()); }
int seguro_perfil_ativo(void) { return mockSeguro; }
int rede_saude_offline(void) { return mockOffline; }
const char *ajustes_tmdb_idioma(void) { return "pt-BR"; }
const char *app_tela_nome(void) { return "home"; }
const char *i18n(const char *s) { return s; }

uint16_t farolsinal_dia_atual(void) { return mockDia; }
int farolsinal_modelo(FarolGosto *dst) {
  int p = perfis_ativo();
  if (!dst || p < 1 || p > CONTA_PERFIL_MAX || !mockModelosValidos[p]) return 0;
  *dst = mockModelos[p];
  return 1;
}
void farol_gosto_atualizado(void) { mockAtualizado++; }
void farol_gosto_atualizado_fundo(void) {
  pthread_mutex_lock(&testMx);
  mockAtualizadoFundo++;
  pthread_mutex_unlock(&testMx);
}

size_t nv_rec_url_copiar(char *dst, size_t tam) {
  snprintf(dst, tam, "https://rec.teste.invalido");
  return strlen(dst);
}
int recomenda_cabecalhos(const char **cab, char *aut, size_t na,
                         char *via, size_t nv, char *perfil, size_t np) {
  (void)cab;
  snprintf(aut, na, "Authorization: Bearer t");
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
  (void)pedido;
  pthread_mutex_lock(&testMx);
  mockHttpChamadas++;
  pthread_mutex_unlock(&testMx);
  memset(resposta, 0, sizeof *resposta);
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

// Gancho de abertura fisico do worker de sensesofa.c
static int openCountTotal = 0;
static int openCountSlot[CONTA_PERFIL_MAX + 1];
static int hookLockSlot = 0;
static int hookInvalidateSlot = 0;

static void resetarAberturas(void) {
  pthread_mutex_lock(&testMx);
  openCountTotal = 0;
  memset(openCountSlot, 0, sizeof openCountSlot);
  hookLockSlot = 0;
  hookInvalidateSlot = 0;
  pthread_mutex_unlock(&testMx);
}

static void aoAbrirArquivo(int idx, const char *caminho) {
  int doLock = 0, doInv = 0;
  (void)caminho;
  pthread_mutex_lock(&testMx);
  openCountTotal++;
  if (idx >= 1 && idx <= CONTA_PERFIL_MAX) openCountSlot[idx]++;
  if (hookLockSlot && idx == hookLockSlot) { doLock = idx; hookLockSlot = 0; }
  if (hookInvalidateSlot && idx == hookInvalidateSlot) { doInv = 1; hookInvalidateSlot = 0; }
  pthread_mutex_unlock(&testMx);
  if (doLock) assert(admin_perfil_pin_definir(doLock, "1234") == 1);
  if (doInv) perfis_invalidar_sessao();
}

// Construcao de FarolGosto real em disco + conferencia byte-a-byte
static int32_t generoHashDe(const char *genNome) {
  CatItem tmp;
  FarolFicha ff;
  memset(&tmp, 0, sizeof tmp);
  snprintf(tmp.imdb, sizeof tmp.imdb, "tt9999001");
  snprintf(tmp.tipo, sizeof tmp.tipo, "movie");
  snprintf(tmp.titulo, sizeof tmp.titulo, "Ref");
  snprintf(tmp.genero, sizeof tmp.genero, "%s", genNome);
  assert(farolficha_ler_item(&tmp, &ff) == 1);
  assert(ff.nGenero >= 1);
  return ff.genero[0];
}

static void aplicarGeneroModelo(FarolGosto *g, int32_t tmdbFake, const char *genNome,
                                int vezes, int delta) {
  FarolGostoFicha fg;
  memset(&fg, 0, sizeof fg);
  fg.tmdb = tmdbFake;
  fg.tipo = FG_TIPO_FILME;
  fg.genero[0] = generoHashDe(genNome);
  for (int i = 0; i < vezes; i++) {
    fg.tmdb = tmdbFake + i;
    farolgosto_aplicar(g, &fg, delta, mockDia, -1, 1);
  }
}

static void gravarModeloEmDisco(int arquivoPerfil, const FarolGosto *g) {
  char arq[64], buf[32768];
  size_t n;
  assert(farolgosto_nome((uint16_t)arquivoPerfil, arq, sizeof arq) == 0);
  n = farolgosto_escrever(g, buf, sizeof buf);
  assert(n > 0 && n < sizeof buf);
  assert(dados_gravar(arq, buf) == 1);
}

typedef struct {
  int     existe;
  size_t  len;
  char   *bytes;
} SnapArquivo;

static void snapLer(int idx, SnapArquivo *s) {
  char arq[64], c[640];
  FILE *f;
  long z;
  memset(s, 0, sizeof *s);
  assert(farolgosto_nome((uint16_t)idx, arq, sizeof arq) == 0);
  camArq(c, sizeof c, arq);
  f = fopen(c, "rb");
  if (!f) return;
  fseek(f, 0, SEEK_END);
  z = ftell(f);
  fseek(f, 0, SEEK_SET);
  assert(z >= 0);
  s->len = (size_t)z;
  s->bytes = malloc(s->len + 1);
  assert(s->bytes != NULL);
  if (s->len > 0) assert(fread(s->bytes, 1, s->len, f) == s->len);
  s->bytes[s->len] = 0;
  fclose(f);
  s->existe = 1;
}

static void snapConferirIgual(int idx, const SnapArquivo *orig) {
  SnapArquivo agora;
  snapLer(idx, &agora);
  assert(agora.existe == orig->existe);
  if (orig->existe) {
    assert(agora.len == orig->len);
    assert(memcmp(agora.bytes, orig->bytes, orig->len) == 0);
  }
  free(agora.bytes);
}

static void esperarCarregamento(void) {
  struct timespec ts = { 0, 1000000L };
  for (int t = 0; t < 2000 && sensesofa_carregando(); t++)
    nanosleep(&ts, NULL);
  assert(!sensesofa_carregando());
}

// ------------------------------------------------ cenarios de teste ----------

static void configurarModelosEmDisco(void) {
  // Perfil 2: ama Acao (+3x GOSTOU), odeia Comedia (-3x REPROVOU), gosta pouco Aventura (+51) e bem Fantasia (+256)
  farolgosto_iniciar(&mockModelos[2], 2);
  aplicarGeneroModelo(&mockModelos[2], 100, "Ação", 3, FG_D_GOSTOU);
  aplicarGeneroModelo(&mockModelos[2], 200, "Comédia", 3, FG_D_REPROVOU);
  aplicarGeneroModelo(&mockModelos[2], 300, "Aventura", 1, FG_D_INTERESSE);
  aplicarGeneroModelo(&mockModelos[2], 400, "Fantasia", 1, FG_D_TERMINOU);
  mockModelosValidos[2] = 1;
  gravarModeloEmDisco(2, &mockModelos[2]);

  // Perfil 5: ama Comedia (+3x GOSTOU), odeia Acao (-3x REPROVOU), gosta pouco Aventura/Fantasia (+51)
  farolgosto_iniciar(&mockModelos[5], 5);
  aplicarGeneroModelo(&mockModelos[5], 500, "Comédia", 3, FG_D_GOSTOU);
  aplicarGeneroModelo(&mockModelos[5], 600, "Ação", 3, FG_D_REPROVOU);
  aplicarGeneroModelo(&mockModelos[5], 700, "Aventura", 1, FG_D_INTERESSE);
  aplicarGeneroModelo(&mockModelos[5], 750, "Fantasia", 1, FG_D_INTERESSE);
  mockModelosValidos[5] = 1;
  gravarModeloEmDisco(5, &mockModelos[5]);

  // Perfis 1, 3, 8: modelos validos para testar 8 participantes e travas
  int extras[3] = { 1, 3, 8 };
  for (int k = 0; k < 3; k++) {
    int p = extras[k];
    farolgosto_iniciar(&mockModelos[p], (uint16_t)p);
    aplicarGeneroModelo(&mockModelos[p], 1000 + p * 100, "Aventura", 1, FG_D_TERMINOU);
    mockModelosValidos[p] = 1;
    gravarModeloEmDisco(p, &mockModelos[p]);
  }

  // Perfil 4: arquivo no disco com cabecalho divergente (perfil=2 dentro de p4)
  {
    FarolGosto div;
    farolgosto_iniciar(&div, 2);
    aplicarGeneroModelo(&div, 2000, "Aventura", 1, FG_D_TERMINOU);
    gravarModeloEmDisco(4, &div);
  }

  // Perfil 7: arquivo corrompido
  {
    char arq7[64];
    assert(farolgosto_nome(7, arq7, sizeof arq7) == 0);
    assert(dados_gravar(arq7, "FG-QUEBRADO\nlixo sem sentido\n") == 1);
  }
  // Perfil 6: ausente propositalmente; nao grava.
}

static void testarContiguosE8Participantes(void) {
  static const char *P8 =
    "[{\"profile_index\":1,\"name\":\"Ana\",\"avatar_color_hex\":\"#1E88E5\",\"is_primary\":true},"
    "{\"profile_index\":2,\"name\":\"Bia\",\"avatar_color_hex\":\"#26A69A\"},"
    "{\"profile_index\":3,\"name\":\"Caio\",\"avatar_color_hex\":\"#AB47BC\"},"
    "{\"profile_index\":4,\"name\":\"Duda\",\"avatar_color_hex\":\"#EF5350\"},"
    "{\"profile_index\":5,\"name\":\"Edu\",\"avatar_color_hex\":\"#FFA726\"},"
    "{\"profile_index\":6,\"name\":\"Fabi\",\"avatar_color_hex\":\"#66BB6A\"},"
    "{\"profile_index\":7,\"name\":\"Guto\",\"avatar_color_hex\":\"#29B6F6\"},"
    "{\"profile_index\":8,\"name\":\"Helena\",\"avatar_color_hex\":\"#8D6E63\"}]";
  static const char *L8 =
    "[{\"profile_id\":1,\"pin_enabled\":false},{\"profile_id\":2,\"pin_enabled\":false},"
    "{\"profile_id\":3,\"pin_enabled\":false},{\"profile_id\":4,\"pin_enabled\":false},"
    "{\"profile_id\":5,\"pin_enabled\":false},{\"profile_id\":6,\"pin_enabled\":false},"
    "{\"profile_id\":7,\"pin_enabled\":false},{\"profile_id\":8,\"pin_enabled\":false}]";

  mockPerfisJson = P8;
  mockLocksJson = L8;
  mockLocksStatus = 200;
  for (int i = 1; i <= 8; i++) mockConsentPorPerfil[i] = FAROL_CONSENT_SO_TV;

  assert(perfis_puxar() == 8);
  perfis_definir_ativo(1);
  for (int i = 1; i <= 8; i++) {
    assert(perfis_trava_confirmada(i) == 1);
    assert(perfis_sofa_elegivel(i) == 1);
  }

  // 8 participantes no seletor de Sense: abre, confere limite de 8, combina
  senseacao_iniciar();
  uint64_t gen = senseacao_pedir("quem esta no sofa");
  assert(gen > 0);
  SenseResposta r;
  assert(senseacao_estado(&r) == SENSE_EST_PRONTO);
  assert(r.nBlocos == 1 && r.blocos[0].tipo == SENSE_B_SOFA);
  assert(senseacao_sofa_ativo() == 1);
  assert(senseacao_sofa_slot_n() == 8);

  // So o ativo (1) nasceria marcado => contagem < 2 => Combinar deve falhar
  assert(senseacao_sofa_contagem() == 1);
  assert(senseacao_sofa_combinar() == 0);

  // Marca slots 2,3,4,5,6,7,8 -> 8 selecionados e combina
  for (int idx = 2; idx <= 8; idx++) assert(senseacao_sofa_alternar(idx) == 1);
  assert(senseacao_sofa_contagem() == 8);
  assert(senseacao_sofa_combinar() == 1);

  char exp[128];
  assert(sensesofa_tem_combinacao() == 1);
  assert(sensesofa_explicacao(exp, sizeof exp) == 1);
  // Tem Ana + 4 perfis validos (1,2,3,5,8 sao validos; 4 divergente, 6 ausente, 7 corrompido)
  assert(strstr(exp, "+ 4") != NULL);
  assert(sensesofa_participante_estado(4) == SOFA_PART_SEM_GOSTO);
  assert(sensesofa_participante_estado(6) == SOFA_PART_SEM_GOSTO);
  assert(sensesofa_participante_estado(7) == SOFA_PART_SEM_GOSTO);
  assert(sensesofa_participante_estado(8) == SOFA_PART_OK);

  // Agora apenas 2 validos (2 e 5): explicacao exata "Combina com %s + %s"
  assert(sensesofa_definir(perfis_sessao_geracao(), (1u << 1) | (1u << 4), 0) == 1);
  assert(sensesofa_tem_combinacao() == 1);
  assert(sensesofa_explicacao(exp, sizeof exp) == 1);
  assert(strcmp(exp, "Combina com Bia + Edu") == 0);

  // Divergente/ausente com apenas 1 valido (2 + 4 + 6 + 7) => sem combinacao
  assert(sensesofa_definir(perfis_sessao_geracao(),
                           (1u << 1) | (1u << 3) | (1u << 5) | (1u << 6), 0) == 1);
  assert(sensesofa_tem_combinacao() == 0);
  assert(sensesofa_participante_estado(2) == SOFA_PART_OK);
  assert(sensesofa_participante_estado(4) == SOFA_PART_SEM_GOSTO);
  assert(sensesofa_participante_estado(6) == SOFA_PART_SEM_GOSTO);
  assert(sensesofa_participante_estado(7) == SOFA_PART_SEM_GOSTO);

  sensesofa_encerrar();
}

static void testarIndicesNaoContiguosTravasEZerosAberturas(void) {
  static const char *P_SP =
    "[{\"profile_index\":2,\"name\":\"Bia\",\"avatar_color_hex\":\"#26A69A\",\"is_primary\":true},"
    "{\"profile_index\":5,\"name\":\"Edu\",\"avatar_color_hex\":\"#FFA726\"},"
    "{\"profile_index\":8,\"name\":\"Helena\",\"avatar_color_hex\":\"#8D6E63\"}]";
  // Trava remota no slot 8 e parcial (falta slot 5!)
  static const char *L_PARTIAL_LOCK =
    "[{\"profile_id\":2,\"pin_enabled\":false},{\"profile_id\":8,\"pin_enabled\":true}]";
  static const char *L_ALL_OK =
    "[{\"profile_id\":2,\"pin_enabled\":false},"
    "{\"profile_id\":5,\"pin_enabled\":false},"
    "{\"profile_id\":8,\"pin_enabled\":false}]";

  mockPerfisJson = P_SP;
  // Sem resposta de travas, nenhum slot fica confirmado.
  mockLocksJson = NULL;
  mockLocksStatus = 500;
  assert(perfis_puxar() == 3);
  assert(!perfis_pin_snapshot_confirmado());
  for (int i = 0; i < 3; i++) {
    int idx = perfis_item(i)->indice;
    assert(perfis_trava_confirmada(idx) == 0);
    assert(perfis_sofa_elegivel(idx) == 0);
  }

  mockLocksJson = L_ALL_OK;
  mockLocksStatus = 200;
  assert(perfis_puxar() == 3);
  assert(perfis_pin_snapshot_confirmado());
  perfis_definir_ativo(2);
  assert(sensesofa_definir(perfis_sessao_geracao(), (1u << 1) | (1u << 4), 0));
  assert(sensesofa_tem_combinacao());

  mockLocksJson = L_PARTIAL_LOCK;
  assert(perfis_puxar() == 3);
  assert(!perfis_pin_snapshot_confirmado());
  assert(!sensesofa_tem_combinacao());

  // Posicoes de lista 0,1,2 -> ContaPerfil.indice {2,5,8}
  assert(perfis_item(0)->indice == 2);
  assert(perfis_item(1)->indice == 5);
  assert(perfis_item(2)->indice == 8);
  assert(perfis_trava_confirmada(2) == 0 && perfis_sofa_elegivel(2) == 0);
  assert(perfis_trava_confirmada(5) == 0 && perfis_sofa_elegivel(5) == 0);
  assert(perfis_trava_confirmada(8) == 0 && perfis_sofa_elegivel(8) == 0);
  assert(perfis_acao(0) == PERFIL_ACAO_BLOQUEADA);
  assert(perfis_acao(2) == PERFIL_ACAO_PIN);

  // Uma resposta parcial bloqueia a combinacao inteira.
  resetarAberturas();
  assert(sensesofa_definir(perfis_sessao_geracao(),
                           (1u << 1) | (1u << 4) | (1u << 7), 0) == 1);
  assert(openCountSlot[2] == 0);
  assert(openCountSlot[5] == 0);
  assert(openCountSlot[8] == 0);
  assert(sensesofa_participante_estado(2) == SOFA_PART_PROTEGIDO);
  assert(sensesofa_participante_estado(5) == SOFA_PART_PROTEGIDO);
  assert(sensesofa_participante_estado(8) == SOFA_PART_PROTEGIDO);
  assert(sensesofa_tem_combinacao() == 0);

  // Nova resposta completa recupera os perfis elegiveis sem reativar a combinacao.
  mockLocksJson = L_ALL_OK;
  assert(perfis_puxar() == 3);
  assert(perfis_pin_snapshot_confirmado());
  assert(!sensesofa_tem_combinacao());
  for (int i = 0; i < 3; i++)
    assert(perfis_sofa_elegivel(perfis_item(i)->indice));
  assert(admin_perfil_pin_definir(5, "4321") == 1);
  assert(perfis_sofa_elegivel(5) == 0);

  resetarAberturas();
  assert(sensesofa_definir(perfis_sessao_geracao(),
                           (1u << 1) | (1u << 4), 0) == 1);
  assert(openCountSlot[5] == 0);
  assert(sensesofa_participante_estado(5) == SOFA_PART_PROTEGIDO);

  // Remover PIN local volta elegibilidade e picker interativo usa ContaPerfil.indice {2,5,8}
  admin_perfil_pin_remover(5);
  assert(perfis_sofa_elegivel(5) == 1);

  uint64_t g = senseacao_pedir_local((SensePedidoLocal){ .tipo = SENSE_PED_SOFA });
  assert(g > 0 && senseacao_sofa_ativo() == 1);
  assert(senseacao_sofa_slot_n() == 3);
  int idxOut = 0, estOut = 0, selOut = 0;
  char nome[64];
  assert(senseacao_sofa_slot(0, &idxOut, nome, sizeof nome, &estOut, &selOut) == 1);
  assert(idxOut == 2 && selOut == 1);
  assert(senseacao_sofa_slot(1, &idxOut, nome, sizeof nome, &estOut, &selOut) == 1);
  assert(idxOut == 5 && selOut == 0);
  assert(senseacao_sofa_slot(2, &idxOut, nome, sizeof nome, &estOut, &selOut) == 1);
  assert(idxOut == 8 && selOut == 0);

  assert(senseacao_sofa_alternar(5) == 1);
  assert(senseacao_sofa_combinar() == 1);
  SenseSofa sf;
  assert(sensesofa_obter(&sf) == 1);
  assert(sf.participantes == ((1u << 1) | (1u << 4)));
  assert(sensesofa_tem_combinacao() == 1);

  sensesofa_encerrar();
}

static void testarCriancaPrecedenciaEZerosAberturas(void) {
  assert(perfil_infantil_definir(8, 1) == 1);
  assert(perfis_sofa_elegivel(8) == 0);

  resetarAberturas();
  // Sessao adulta tentando incluir crianca 8: 0 aberturas de arquivos pessoais e politica infantil vence
  assert(sensesofa_definir(perfis_sessao_geracao(),
                           (1u << 1) | (1u << 4) | (1u << 7), 0) == 1);
  assert(openCountTotal == 0);
  assert(sensesofa_participante_estado(8) == SOFA_PART_INFANTIL);
  assert(sensesofa_tem_combinacao() == 0);

  SensePoliticaSnap snap;
  sensepolitica_atual(&snap);
  assert(snap.pol.infantil == 1);
  assert(snap.pol.nPerfis == 0);

  CatItem c12, cLivre, cSem;
  memset(&c12, 0, sizeof c12);
  snprintf(c12.imdb, sizeof c12.imdb, "tt1012");
  snprintf(c12.genero, sizeof c12.genero, "Aventura");
  snprintf(c12.classificacao, sizeof c12.classificacao, "12");
  cLivre = c12;
  snprintf(cLivre.classificacao, sizeof cLivre.classificacao, "L");
  cSem = c12;
  cSem.classificacao[0] = 0;
  assert(sensepolitica_permite(&snap.pol, &c12) == 0);
  assert(sensepolitica_permite(&snap.pol, &cSem) == 0);
  assert(sensepolitica_permite(&snap.pol, &cLivre) == 1);

  // Ativar sessao adulta {2, 5} e depois trocar perfil ativo para infantil 8: reavaliacao aplica infantil
  assert(sensesofa_definir(perfis_sessao_geracao(), (1u << 1) | (1u << 4), 0) == 1);
  assert(sensesofa_tem_combinacao() == 1);
  perfis_definir_ativo(8);
  sensepolitica_atual(&snap);
  assert(snap.pol.infantil == 1);
  assert(snap.pol.nPerfis == 0);
  assert(sensesofa_tem_combinacao() == 0);

  perfis_definir_ativo(2);
  assert(perfil_infantil_definir(8, 0) == 1);
  assert(perfis_sofa_elegivel(8) == 1);
  sensesofa_encerrar();
}

static void testarWorkerAssincronoTravaEInvalidacao(void) {
  sensesofa_teste_sincrono(0);

  // Caso A: PIN local ativado em 8 enquanto worker carrega {2, 8}
  resetarAberturas();
  pthread_mutex_lock(&testMx);
  hookLockSlot = 8;
  pthread_mutex_unlock(&testMx);

  assert(sensesofa_definir(perfis_sessao_geracao(), (1u << 1) | (1u << 7), 0) == 1);
  esperarCarregamento();
  assert(perfis_sofa_elegivel(8) == 0);
  assert(sensesofa_participante_estado(8) == SOFA_PART_PROTEGIDO);
  assert(sensesofa_tem_combinacao() == 0);
  SensePoliticaSnap snap;
  sensepolitica_atual(&snap);
  assert(snap.pol.nPerfis < 2);

  admin_perfil_pin_remover(8);
  assert(perfis_sofa_elegivel(8) == 1);

  // Caso B: Sessao invalidada no meio do worker em {2, 5}
  resetarAberturas();
  pthread_mutex_lock(&testMx);
  hookInvalidateSlot = 5;
  pthread_mutex_unlock(&testMx);

  assert(sensesofa_definir(perfis_sessao_geracao(), (1u << 1) | (1u << 4), 0) == 1);
  esperarCarregamento();
  assert(sensesofa_ativo() == 0);
  assert(sensesofa_tem_combinacao() == 0);

  // Re-sincroniza perfis apos invalidar sessao e restaura modo sincrono deterministico
  assert(perfis_puxar() == 3);
  perfis_definir_ativo(2);
  sensesofa_teste_sincrono(1);
  sensesofa_encerrar();
}

static void testarGostoOpostoOrdenacaoECatalogo(void) {
  zeraCatalogo();
  // [0] Extrema Acao: Bia (+alta), Edu (-alta) -> minAfin muito negativo
  int iAcao = addCatalogo("tt3001", "movie", "Acao Extrema", "Ação",
                          "2024 · 100 min", "12", 90);
  // [1] Extrema Comedia: Edu (+alta), Bia (-alta) -> minAfin muito negativo
  int iCom  = addCatalogo("tt3002", "movie", "Comedia Extrema", "Comédia",
                          "2024 · 100 min", "12", 90);
  // [2] Equilibrio menor media: Aventura -> Bia (+1), Edu (+1)
  int iAv1  = addCatalogo("tt3003", "movie", "Aventura Base", "Aventura",
                          "2024 · 100 min", "12", 75);
  // [3] Equilibrio maior media: Aventura + Fantasia -> mesmo minAfin (+1 de Edu) porem media maior!
  int iAv2  = addCatalogo("tt3004", "movie", "Aventura Fantasia", "Aventura · Fantasia",
                          "2024 · 100 min", "12", 75);
  // [4] Empate estavel 1: Drama (0 para ambos)
  int iDr1  = addCatalogo("tt3005", "movie", "Drama Um", "Drama",
                          "2024 · 100 min", "12", 70);
  // [5] Empate estavel 2: Drama (0 para ambos)
  int iDr2  = addCatalogo("tt3006", "movie", "Drama Dois", "Drama",
                          "2024 · 100 min", "12", 70);

  assert(sensesofa_definir(perfis_sessao_geracao(), (1u << 1) | (1u << 4), 0) == 1);
  assert(sensesofa_tem_combinacao() == 1);

  SensePoliticaSnap snap;
  sensepolitica_atual(&snap);
  assert(snap.pol.nPerfis == 2);

  // 1) Ordenacao direta em sensepolitica_ordenar_sofa:
  //    iAv2 (min > 0, avg > iAv1) > iAv1 > iDr1 (orig 4) > iDr2 (orig 5) > extremos
  const CatItem *ptrs[6] = {
    cat_item(iAcao), cat_item(iCom), cat_item(iAv1), cat_item(iAv2), cat_item(iDr1), cat_item(iDr2)
  };
  int idxs[6] = { 0, 1, 2, 3, 4, 5 };
  assert(sensepolitica_ordenar_sofa(&snap.pol, ptrs, idxs, 6) == 6);
  assert(idxs[0] == iAv2);
  assert(idxs[1] == iAv1);
  assert(idxs[2] == iDr1); // desempate estavel por origPos asc
  assert(idxs[3] == iDr2);

  // 2) farolacha_listar_rev devolve meio-termo no topo e tambem funciona com k == 1
  FarolAchado ach[8];
  unsigned rev = 0;
  int nAch = farolacha_listar_rev(FA_CURTO, 130, ach, 8, 42, &rev);
  assert(nAch == 6);
  assert(ach[0].indice == iAv2);
  assert(ach[1].indice == iAv1);

  // 3) k == 1 isolado sob usarSofaPool precisa devolver ach[0] preenchido
  zeraCatalogo();
  int unico = addCatalogo("tt3099", "movie", "Unico Curto", "Aventura",
                          "2024 · 80 min", "L", 80);
  memset(ach, 0, sizeof ach);
  nAch = farolacha_listar_rev(FA_CURTO, 120, ach, 8, 42, &rev);
  assert(nAch == 1);
  assert(ach[0].indice == unico);

  // 4) Busca pelo Sense (buscarNoCatalogo) respeita sofa e mantem zero HTTP
  zeraCatalogo();
  addCatalogo("tt3001", "movie", "Acao Polar", "Ação", "2024 · 100 min", "12", 90);
  addCatalogo("tt3002", "movie", "Comedia Polar", "Comédia", "2024 · 100 min", "12", 90);
  addCatalogo("tt3003", "movie", "Aventura Juntos", "Aventura", "2024 · 100 min", "12", 75);
  mockHttpChamadas = 0;
  senseacao_limpar();
  uint64_t g = senseacao_pedir("recomende um filme bom");
  assert(g > 0 && mockHttpChamadas == 0);
  SenseResposta resp;
  assert(senseacao_estado(&resp) == SENSE_EST_PRONTO);
  assert(resp.nBlocos >= 1 && resp.blocos[0].nTitulos >= 1);
  assert(strcmp(resp.blocos[0].titulos[0].imdb, "tt3003") == 0);

  // 5) Genero + nome: o titulo pedido nao some atras do gosto do grupo
  zeraCatalogo();
  addCatalogo("tt3101", "movie", "Vingadores Aventura", "Aventura · Ação", "2024 · 100 min", "12", 75);
  for (int i = 0; i < 8; i++) {
    char id[16], nome[32];
    snprintf(id, sizeof id, "tt32%02d", i);
    snprintf(nome, sizeof nome, "Trilha %d", i);
    addCatalogo(id, "movie", nome, "Aventura", "2024 · 100 min", "12", 75);
  }
  senseacao_limpar();
  assert(senseacao_pedir("aventura vingadores") > 0 && senseacao_estado(&resp) == SENSE_EST_PRONTO);
  assert(resp.blocos[0].nTitulos >= 1 && !strcmp(resp.blocos[0].titulos[0].imdb, "tt3101"));
  // So o genero: a palavra do genero no titulo nao fura o gosto do grupo
  senseacao_limpar();
  assert(senseacao_pedir("aventura") > 0 && senseacao_estado(&resp) == SENSE_EST_PRONTO);
  assert(resp.blocos[0].nTitulos >= 1);
  for (int i = 0; i < resp.blocos[0].nTitulos; i++) assert(strcmp(resp.blocos[0].titulos[i].imdb, "tt3101"));

  sensesofa_encerrar();
}

static void testarRegrasFamiliaEPrioridade(void) {
  // Ativacao com 1 pessoa (sem outros participantes no sofa)
  assert(sensesofa_definir(perfis_sessao_geracao(), 0, 1) == 1);
  assert(sensesofa_ativo() == 1);
  assert(sensesofa_familia_ativa() == 1);

  SensePoliticaSnap snap;
  sensepolitica_atual(&snap);
  assert(snap.pol.familia == 1 && snap.pol.infantil == 0);

  struct {
    const char *imdb;
    const char *gen;
    const char *classif;
    int esperado;
  } casos[] = {
    { "tt4001", "Terror",                  "L",      0 },
    { "tt4002", "Horror · Comédia",        "PG",     0 },
    { "tt4003", "Drama",                   "16",     0 },
    { "tt4004", "Drama",                   "R",      0 },
    { "tt4005", "Drama",                   "TV-MA",  0 },
    { "tt4006", "Suspense",                "16",     0 },
    { "tt4007", "Thriller",                "",       0 }, // suspense desconhecido -> exclui
    { "tt4008", "Suspense",                "12",     1 }, // suspense com 12 explicito -> permite
    { "tt4009", "Thriller",                "PG",     1 }, // thriller com PG explicito -> permite
    { "tt4010", "Drama",                   "",       0 }, // ausente sem genero familiar -> exclui
    { "tt4011", "Família · Crime",         "",       0 }, // ausente com marcador conflitante -> exclui
    { "tt4012", "Família",                 "",       1 }, // ausente com genero familiar limpo -> permite
    { "tt4013", "Comédia",                 "L",      1 },
    { "tt4014", "Animação",                "L",      1 },
    { "tt4015", "Aventura",                "10",     1 },
  };
  for (size_t k = 0; k < sizeof casos / sizeof casos[0]; k++) {
    CatItem ci;
    memset(&ci, 0, sizeof ci);
    snprintf(ci.imdb, sizeof ci.imdb, "%s", casos[k].imdb);
    snprintf(ci.tipo, sizeof ci.tipo, "movie");
    snprintf(ci.genero, sizeof ci.genero, "%s", casos[k].gen);
    snprintf(ci.classificacao, sizeof ci.classificacao, "%s", casos[k].classif);
    assert(sensepolitica_permite(&snap.pol, &ci) == casos[k].esperado);
  }

  // Ordem de prioridade entre elegiveis: Familia (120) > Animacao (110) > Aventura (90) > Comedia (80)
  CatItem cFam, cAni, cAdv, cCom, cDra;
  memset(&cFam, 0, sizeof cFam);
  snprintf(cFam.imdb, sizeof cFam.imdb, "tt4101"); snprintf(cFam.tipo, sizeof cFam.tipo, "movie");
  snprintf(cFam.genero, sizeof cFam.genero, "Família"); snprintf(cFam.classificacao, sizeof cFam.classificacao, "L");
  cAni = cFam; snprintf(cAni.genero, sizeof cAni.genero, "Animação");
  cAdv = cFam; snprintf(cAdv.genero, sizeof cAdv.genero, "Aventura");
  cCom = cFam; snprintf(cCom.genero, sizeof cCom.genero, "Comédia");
  cDra = cFam; snprintf(cDra.genero, sizeof cDra.genero, "Drama"); snprintf(cDra.classificacao, sizeof cDra.classificacao, "12");

  int bFam = sensepolitica_bonus(&snap.pol, &cFam);
  int bAni = sensepolitica_bonus(&snap.pol, &cAni);
  int bAdv = sensepolitica_bonus(&snap.pol, &cAdv);
  int bCom = sensepolitica_bonus(&snap.pol, &cCom);
  int bDra = sensepolitica_bonus(&snap.pol, &cDra);
  assert(bFam > bAni && bAni > bAdv && bAdv > bCom && bCom > bDra);

  // Tambem filtra dentro de farolacha_listar_rev e bloqueia LLM com 1 pessoa em Noite em familia
  zeraCatalogo();
  int iTer = addCatalogo("tt4201", "movie", "Terror Proibido", "Terror", "2024 · 90 min", "14", 95);
  int iFam = addCatalogo("tt4202", "movie", "Filme Familia", "Família", "2024 · 90 min", "L", 70);
  (void)iTer;
  FarolAchado ach[4];
  unsigned rev = 0;
  int nAch = farolacha_listar_rev(FA_CURTO, 120, ach, 4, 7, &rev);
  assert(nAch == 1 && ach[0].indice == iFam);

  mockHttpChamadas = 0;
  mockConsentPorPerfil[perfis_ativo()] = FAROL_CONSENT_SIM;
  mockOffline = 0;
  assert(senseacao_pedir("sugira um filme leve para ver hoje") > 0);
  assert(mockHttpChamadas == 0);
  mockConsentPorPerfil[perfis_ativo()] = FAROL_CONSENT_SO_TV;

  sensesofa_encerrar();
}

static void testarUndoEDiscoIntacto(void) {
  SenseSofa sf;

  // 1) Sofa {2, 5} (fam=0) -> ativar Noite em familia -> Desfazer restaura ({2,5}, fam=0)
  assert(sensesofa_definir(perfis_sessao_geracao(), (1u << 1) | (1u << 4), 0) == 1);
  assert(senseacao_pedir_local((SensePedidoLocal){ .tipo = SENSE_PED_FAMILIA, .arg = 1 }) > 0);
  assert(sensesofa_obter(&sf) == 1);
  assert(sf.participantes == ((1u << 1) | (1u << 4)) && sf.familia == 1);
  assert(senseacao_desfazer() == 1);
  assert(sensesofa_obter(&sf) == 1);
  assert(sf.participantes == ((1u << 1) | (1u << 4)) && sf.familia == 0);

  // 2) Familia 1 pessoa (mask=0, fam=1) -> "Quem esta no sofa?" -> combinar {2, 5} -> Desfazer restaura (mask=0, fam=1)
  assert(sensesofa_definir(perfis_sessao_geracao(), 0, 1) == 1);
  assert(senseacao_pedir_local((SensePedidoLocal){ .tipo = SENSE_PED_SOFA }) > 0);
  assert(senseacao_sofa_ativo() == 1);
  if (!senseacao_sofa_selecionado(2)) assert(senseacao_sofa_alternar(2) == 1);
  if (!senseacao_sofa_selecionado(5)) assert(senseacao_sofa_alternar(5) == 1);
  assert(senseacao_sofa_combinar() == 1);
  assert(sensesofa_obter(&sf) == 1);
  assert(sf.participantes == ((1u << 1) | (1u << 4)) && sf.familia == 1);

  assert(senseacao_desfazer() == 1);
  assert(sensesofa_obter(&sf) == 1);
  assert(sf.participantes == 0 && sf.familia == 1);

  // 3) Desligar por completo -> combinar via Sense -> Desfazer desliga por completo
  sensesofa_encerrar();
  assert(senseacao_pedir_local((SensePedidoLocal){ .tipo = SENSE_PED_SOFA }) > 0);
  if (!senseacao_sofa_selecionado(2)) assert(senseacao_sofa_alternar(2) == 1);
  if (!senseacao_sofa_selecionado(5)) assert(senseacao_sofa_alternar(5) == 1);
  assert(senseacao_sofa_combinar() == 1);
  assert(sensesofa_ativo() == 1);
  assert(senseacao_desfazer() == 1);
  assert(sensesofa_ativo() == 0);
}

static void executarEtapaPrincipal(void) {
  SnapArquivo snaps[CONTA_PERFIL_MAX + 1];

  sensesofa_teste_sincrono(1);
  sensesofa_teste_ao_abrir(aoAbrirArquivo);
  senseacao_teste_rede_desligada(0);

  configurarModelosEmDisco();
  for (int p = 1; p <= CONTA_PERFIL_MAX; p++) snapLer(p, &snaps[p]);

  testarContiguosE8Participantes();
  testarIndicesNaoContiguosTravasEZerosAberturas();
  testarCriancaPrecedenciaEZerosAberturas();
  testarWorkerAssincronoTravaEInvalidacao();
  testarGostoOpostoOrdenacaoECatalogo();
  testarRegrasFamiliaEPrioridade();
  testarUndoEDiscoIntacto();

  // Garante que o cache gravado por perfis_puxar() para a etapa "cache" esta presente
  static const char *P_SP =
    "[{\"profile_index\":2,\"name\":\"Bia\",\"avatar_color_hex\":\"#26A69A\",\"is_primary\":true},"
    "{\"profile_index\":5,\"name\":\"Edu\",\"avatar_color_hex\":\"#FFA726\"},"
    "{\"profile_index\":8,\"name\":\"Helena\",\"avatar_color_hex\":\"#8D6E63\"}]";
  static const char *L_ALL_OK =
    "[{\"profile_id\":2,\"pin_enabled\":false},"
    "{\"profile_id\":5,\"pin_enabled\":false},"
    "{\"profile_id\":8,\"pin_enabled\":false}]";
  mockPerfisJson = P_SP;
  mockLocksJson = L_ALL_OK;
  mockLocksStatus = 200;
  assert(perfis_puxar() == 3);
  perfis_definir_ativo(2);

  for (int p = 1; p <= CONTA_PERFIL_MAX; p++) {
    snapConferirIgual(p, &snaps[p]);
    free(snaps[p].bytes);
  }
  sensesofa_teste_ao_abrir(NULL);
  senseacao_encerrar();
  sensesofa_encerrar();
}

static void executarEtapaCacheApenas(void) {
  // Segundo arranque sem sync_pull_profile_locks: lista vem do perfis.txt
  // gravado pela primeira etapa, porem nenhum slot tem travaConfirmada == 1.
  sensesofa_teste_sincrono(1);
  sensesofa_teste_ao_abrir(aoAbrirArquivo);
  for (int i = 1; i <= CONTA_PERFIL_MAX; i++) mockConsentPorPerfil[i] = FAROL_CONSENT_SO_TV;

  perfis_carregar_ativo();
  assert(perfis_n() == 3);
  assert(perfis_ativo() == 2);
  assert(perfis_trava_confirmada(2) == 0 && perfis_sofa_elegivel(2) == 0);
  assert(perfis_trava_confirmada(5) == 0 && perfis_sofa_elegivel(5) == 0);
  assert(perfis_trava_confirmada(8) == 0 && perfis_sofa_elegivel(8) == 0);

  resetarAberturas();
  assert(sensesofa_definir(perfis_sessao_geracao(), (1u << 1) | (1u << 4), 0) == 1);
  assert(openCountTotal == 0);
  assert(sensesofa_participante_estado(2) == SOFA_PART_PROTEGIDO);
  assert(sensesofa_participante_estado(5) == SOFA_PART_PROTEGIDO);
  assert(sensesofa_tem_combinacao() == 0);

  sensesofa_encerrar();
}

int main(int argc, char **argv) {
  if (argc >= 2 && !strcmp(argv[1], "cache")) {
    executarEtapaCacheApenas();
    return 0;
  }
  executarEtapaPrincipal();
  return 0;
}
