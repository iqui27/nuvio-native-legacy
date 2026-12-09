#include "addons.h"
#include "ajustes.h"
#include "colecoes.h"
#include "colfileiras.h"
#include "dados.h"
#include "fileiras.h"
#include "homefil.h"
#include "homekitapp.h"
#include "rede.h"
#include <assert.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <pthread.h>
#include <signal.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#ifdef __linux__
#include <sys/syscall.h>
#endif
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define PASTA(id, title, list) "{\"id\":\"" id "\",\"title\":\"" title "\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":" list "}]}"
#define GRUPO(id, title, folders) "{\"id\":\"" id "\",\"title\":\"" title "\",\"folders\":[" folders "]}"
#define LEGADO(title, list) "{\"title\":\"" title "\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":" list "}]}"
#define COLECAO_LEGADA(folder) "{\"title\":\"Alfa\",\"folders\":[" folder "]}"
#define ALFA GRUPO("a", "Alfa", PASTA("p1", "Uma", "1"))
#define BETA GRUPO("b", "Beta", PASTA("p2", "Duas", "2"))
#define GAMA GRUPO("c", "Gama", PASTA("p3", "Tres", "3"))
static const char kit[] = "[" ALFA "," BETA "," GAMA "]";
static const char novo[] = "[" BETA "," ALFA ","
    GRUPO("d", "Gama", PASTA("p4", "Quatro", "4")) "]";
static const char kitLegado[] =
    "[{\"title\":\"Alfa\",\"folders\":[{\"title\":\"Uma\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":1}]}]}]";
static const char arquivo[] = "kit-home-p1.json";
static const char urlPedido[] = "https://kit.invalid/novo.json";
static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t sinal = PTHREAD_COND_INITIALIZER;
static int downloadIniciado, liberarDownload;
static int perfilAtivo = 1;

int perfis_ativo(void) { return perfilAtivo; }
uint64_t perfis_sessao_geracao(void) { return 1; }
const char *sessao_usuario(void) { return ""; }
int addons_n(void) { return 0; }
const char *addons_base(int i) { (void)i; return ""; }
const char *addons_id_manifesto(int i) { (void)i; return ""; }
const char *addons_base_por_id(const char *id) { (void)id; return ""; }
unsigned addons_versao(void) { return 0; }
int addons_travar_lista(unsigned versao, int perfil) { (void)versao; (void)perfil; return 1; }
void addons_destravar_lista(void) {}
void addons_catalogo_chave(const char *id, const char *base, const char *tipo,
                           const char *catalogo, char *dst, unsigned tam) {
  (void)base; snprintf(dst, tam, "%s_%s_%s", id, tipo, catalogo);
}
const char *i18n(const char *s) { return s; }

char *rede_baixar_medido_controle(const char *url, int t, const char *const *cabecalhos,
                                const RedeControle *controle, RedeMedida *medida) {
  (void)t; (void)cabecalhos; (void)controle;
  assert(!strcmp(url, urlPedido));
  pthread_mutex_lock(&trava);
  downloadIniciado = 1;
  pthread_cond_signal(&sinal);
  while (!liberarDownload) pthread_cond_wait(&sinal, &trava);
  pthread_mutex_unlock(&trava);
  medida->status = 200;
  return strdup(novo);
}

static void preferencias(void) {
  const char *alfa = "collection_kit_home_0", *beta = "collection_kit_home_1";
  const char *gama = "collection_kit_home_2";
  assert(dados_gravar(arquivo, kitLegado));
  homekit_iniciar();
  assert(homekit_tem() && col_n() == 1);
  fil_registrar(alfa, "Alfa", "", "", -1);
  fil_remover(homefil_indice(alfa));
  assert(homekit_aplicar_json(kit) == HK_OK);
  assert(fil_oculta(alfa));
  fil_alternar(homefil_indice(alfa));
  assert(!fil_oculta(alfa));
  assert(homefil_mover(beta, -1));
  fil_remover(homefil_indice(alfa));
  fil_remover(homefil_indice(gama));
  assert(cf_alternar(col_folder(1)));
  fil_registrar("colpin_kit_1_1", "Duas", "", "", -1);
  fil_remover(homefil_indice("colpin_kit_1_1"));

  assert(homekit_aplicar_json(kit) == HK_OK);
  assert(fil_oculta(alfa) && fil_oculta(gama));
  assert(homefil_indice(beta) < homefil_indice(alfa));
  assert(fil_oculta("colpin_kit_1_1") && cf_fixada("kit_1_1"));

  // Mesmo depois de reler o arquivo, o registro acompanha cada identidade.
  homekit_iniciar();
  assert(homekit_aplicar_json(novo) == HK_OK);
  fil_definir_perfil(2);
  cf_definir_perfil(2);
  fil_definir_perfil(1);
  cf_definir_perfil(1);
  assert(fil_oculta(beta) && !fil_oculta(alfa) && !fil_oculta(gama));
  assert(homefil_indice(alfa) < homefil_indice(beta));
  assert(fil_oculta("colpin_kit_0_0") && cf_fixada("kit_0_0"));
  assert(homefil_indice("colpin_kit_1_1") < 0 && !cf_fixada("kit_1_1"));
  assert(!strcmp(col_folder(0)->title, "Duas"));
  puts("homekit_app: visibilidade, ordem, fixacao e poda preservam a identidade");
}

static void idExplicito(void) {
  assert(homekit_aplicar_json("[" ALFA "]") == HK_OK);
  assert(cf_alternar(col_folder(0)));
  fil_registrar("colpin_kit_0_0", "Uma", "", "", -1);
  fil_remover(homefil_indice("colpin_kit_0_0"));

  assert(homekit_aplicar_json("[" GRUPO("a", "Alfa", LEGADO("Uma", "2") "," PASTA("p1", "Uma", "1")) "]") == HK_OK);
  assert(!cf_fixada("kit_0_0") && cf_fixada("kit_0_1"));
  assert(!fil_oculta("colpin_kit_0_0") && fil_oculta("colpin_kit_0_1"));
  assert(cf_pasta(0) && cf_pasta(0)->sources[0].traktLista == 1);
  puts("homekit_app: ID explicito tem prioridade sobre a pasta legada homonima");
}

static void colecoesHomonimas(void) {
  const char *primeira = "collection_kit_home_0", *segunda = "collection_kit_home_1";
  assert(homekit_aplicar_json("[" COLECAO_LEGADA(LEGADO("Uma", "1")) "," COLECAO_LEGADA(LEGADO("Uma", "2")) "]") == HK_OK);
  fil_registrar(primeira, "Alfa", "", "", -1);
  fil_remover(homefil_indice(primeira));
  assert(homekit_aplicar_json("[" COLECAO_LEGADA(LEGADO("Uma", "2")) "," COLECAO_LEGADA(LEGADO("Uma", "1")) "]") == HK_OK);
  assert(!fil_oculta(primeira) && fil_oculta(segunda));
  assert(col_folder(1)->sources[0].traktLista == 1);
  assert(cf_alternar(col_folder(1)));
  fil_registrar("colpin_kit_1_1", "Uma", "", "", -1);
  fil_remover(homefil_indice("colpin_kit_1_1"));

  assert(homekit_aplicar_json("[" COLECAO_LEGADA(LEGADO("Renomeada A", "1")) ","
      COLECAO_LEGADA(LEGADO("Renomeada B", "2")) "]") == HK_OK);
  assert(fil_oculta(primeira) && !fil_oculta(segunda));
  assert(col_folder(0)->sources[0].traktLista == 1);
  assert(cf_fixada("kit_0_0") && !cf_fixada("kit_1_1"));
  assert(cf_pasta(0) && cf_pasta(0)->sources[0].traktLista == 1);
  assert(fil_oculta("colpin_kit_0_0") && !fil_oculta("colpin_kit_1_1"));

  assert(homekit_aplicar_json("[" COLECAO_LEGADA(LEGADO("Uma", "3")) "," COLECAO_LEGADA(LEGADO("Uma", "4")) "]") == HK_OK);
  assert(!fil_oculta(primeira) && !fil_oculta(segunda));
  puts("homekit_app: ocultacao e fixacao acompanham fontes das colecoes legadas homonimas");
}

static void colecoesComIdPasta(void) {
  const char *primeira = "collection_kit_home_0", *segunda = "collection_kit_home_1";
  const char *json = "[" COLECAO_LEGADA(PASTA("weekly", "Uma", "42")) ","
                         COLECAO_LEGADA(PASTA("archive", "Uma", "42")) "]";
  const char *invertido = "[" COLECAO_LEGADA(PASTA("archive", "Uma", "42")) ","
                              COLECAO_LEGADA(PASTA("weekly", "Uma", "42")) "]";
  assert(homekit_aplicar_json(json) == HK_OK);
  fil_registrar(primeira, "Alfa", "", "", -1);
  fil_remover(homefil_indice(primeira));
  assert(cf_alternar(col_folder(1)));
  assert(fil_oculta(primeira) && !fil_oculta(segunda) && cf_fixada("kit_1_1"));

  assert(homekit_aplicar_json(json) == HK_OK);
  assert(fil_oculta(primeira) && !fil_oculta(segunda));
  assert(!cf_fixada("kit_0_0") && cf_fixada("kit_1_1"));

  assert(homekit_aplicar_json(invertido) == HK_OK);
  assert(!fil_oculta(primeira) && fil_oculta(segunda));
  assert(cf_fixada("kit_0_0") && !cf_fixada("kit_1_1"));
  puts("homekit_app: preferencias seguem os IDs de pasta das colecoes homonimas");
}

static void colecoesComIdPastaMisto(void) {
  const char *primeira = "collection_kit_home_0", *segunda = "collection_kit_home_1";
  const char *json = "[" COLECAO_LEGADA(PASTA("weekly", "Uma", "42")) ","
                         COLECAO_LEGADA(PASTA("", "Uma", "42")) "]";
  assert(homekit_aplicar_json(json) == HK_OK);
  fil_registrar(primeira, "Alfa", "", "", -1);
  fil_registrar(segunda, "Alfa", "", "", -1);
  fil_remover(homefil_indice(primeira));
  fil_remover(homefil_indice(segunda));
  assert(cf_alternar(col_folder(0)));
  assert(cf_alternar(col_folder(1)));
  assert(fil_oculta(primeira) && fil_oculta(segunda));
  assert(cf_fixada("kit_0_0") && cf_fixada("kit_1_1"));

  assert(homekit_aplicar_json(json) == HK_OK);
  assert(fil_oculta(primeira) && fil_oculta(segunda));
  assert(cf_fixada("kit_0_0") && cf_fixada("kit_1_1"));
  puts("homekit_app: reimportacao preserva preferencias de colecoes com e sem ID de pasta");
}

static void pastaMoveEntreColecoes(void) {
  const char *streaming = "collection_kit_home_0", *highlights = "collection_kit_home_1";
  const char *weeklyAntes = "colpin_kit_0_1", *weeklyDepois = "colpin_kit_1_2";
  const char *semPar = "colpin_kit_0_2";
  const char *antes = "[" GRUPO("", "Streaming", LEGADO("Netflix", "1") "," PASTA("weekly", "Weekly", "42") "," PASTA("gone", "Gone", "99")) ","
                          GRUPO("", "Highlights", LEGADO("Outros", "2")) "]";
  const char *depois = "[" GRUPO("", "Streaming", LEGADO("Netflix", "1")) ","
                           GRUPO("", "Highlights", LEGADO("Outros", "2") "," PASTA("weekly", "Weekly", "42")) "]";
  assert(homekit_aplicar_json(antes) == HK_OK);
  fil_registrar(streaming, "Streaming", "", "", -1);
  fil_remover(homefil_indice(streaming));
  assert(cf_alternar(col_folder(0)));
  assert(cf_alternar(col_folder(1)));
  fil_registrar(weeklyAntes, "Weekly", "", "", -1);
  assert(fil_remover(homefil_indice(weeklyAntes)));
  assert(ov_alternar(weeklyAntes) && ov_ativa(weeklyAntes));
  assert(ov_alternar(semPar) && ov_ativa(semPar));
  assert(fil_oculta(streaming) && !fil_oculta(highlights) && cf_fixada("kit_0_0"));
  assert(fil_oculta(weeklyAntes) && cf_fixada("kit_0_1"));

  assert(homekit_aplicar_json(depois) == HK_OK);
  assert(fil_oculta(streaming));
  assert(!fil_oculta(highlights));
  assert(cf_fixada("kit_0_0") && cf_fixada("kit_1_2"));
  assert(!fil_oculta(weeklyAntes) && fil_oculta(weeklyDepois));
  assert(!ov_ativa(weeklyAntes) && ov_ativa(weeklyDepois) && !ov_ativa(semPar));
  assert(cf_pasta(0) && !strcmp(cf_pasta(0)->title, "Netflix"));
  puts("homekit_app: mover uma pasta entre colecoes preserva pin, fileira e vistos ocultos");
}

static void colecaoRenomeadaComIds(int invertida, int idCompartilhado) {
  const char *grupo = "collection_kit_home_0";
  const char *antes = "[" COLECAO_LEGADA(LEGADO("Uma", "42") "," PASTA("p1", "Duas", "42")) "]";
  const char *renomeada = invertida
      ? GRUPO("", "Renomeada", PASTA("p2", "Uma", "42") "," PASTA("p1", "Duas", "42"))
      : GRUPO("", "Renomeada", PASTA("p1", "Duas", "42") "," PASTA("p2", "Uma", "42"));
  // O ID compartilhado por duas colecoes exige comparar o conteudo completo.
  const char *outra = idCompartilhado ? "," GRUPO("", "Outra", PASTA("p1", "Tres", "43")) : "";
  char depois[512];
  snprintf(depois, sizeof depois, "[%s%s]", renomeada, outra);
  assert(homekit_aplicar_json(antes) == HK_OK);
  fil_registrar(grupo, "Alfa", "", "", -1);
  fil_remover(homefil_indice(grupo));
  assert(cf_alternar(col_folder(0)));
  assert(fil_oculta(grupo) && cf_fixada("kit_0_0"));

  assert(homekit_aplicar_json(depois) == HK_OK);
  assert(fil_oculta(grupo));
  assert(cf_fixada(invertida ? "kit_0_0" : "kit_0_1"));
  assert(!cf_fixada(invertida ? "kit_0_1" : "kit_0_0"));
  assert(cf_pasta(0) && !strcmp(cf_pasta(0)->title, "Uma"));
  printf("homekit_app: renomear colecao e migrar IDs preserva preferencias na ordem %s\n",
      invertida ? "p2, p1" : "p1, p2");
}

static void colecaoRenomeadaHomonima(int empate) {
  const char *primeira = "collection_kit_home_0", *segunda = "collection_kit_home_1";
  const char *antes = "[" GRUPO("", "Streaming", LEGADO("Netflix", "1") "," PASTA("weekly", "Weekly", "42")) "]";
  const char *exata = GRUPO("", "Renomeada", PASTA("weekly", "Weekly", "42") "," LEGADO("Netflix", "1"));
  const char *legada = GRUPO("", "Renomeada", PASTA("", "Weekly", "42") "," LEGADO("Netflix", "1"));
  char depois[768];
  snprintf(depois, sizeof depois, "[%s,%s]", empate ? exata : legada, exata);
  assert(homekit_aplicar_json(antes) == HK_OK);
  fil_registrar(primeira, "Streaming", "", "", -1);
  fil_remover(homefil_indice(primeira));
  assert(cf_alternar(col_folder(1)));
  assert(cf_fixada("kit_0_1") && fil_oculta(primeira));

  assert(homekit_aplicar_json(depois) == HK_OK);
  int preservadas = fil_oculta(segunda) + cf_fixada("kit_1_2");
  fprintf(stderr, "homekit_app: preferencias preservadas na colecao renomeada = %d (esperado %d)\n",
          preservadas, empate ? 0 : 2);
  assert(preservadas == (empate ? 0 : 2));
  assert(!fil_oculta(primeira) && !cf_fixada("kit_0_0") && !cf_fixada("kit_0_1"));
}

static void colecoesAmbiguas(void) {
  const char *primeira = "collection_kit_home_0", *segunda = "collection_kit_home_1";
  const char *json = "[" COLECAO_LEGADA(LEGADO("Uma", "42")) ","
                         COLECAO_LEGADA(LEGADO("Uma", "42")) "]";
  assert(homekit_aplicar_json(json) == HK_OK);
  fil_registrar(primeira, "Alfa", "", "", -1);
  fil_remover(homefil_indice(primeira));
  assert(fil_oculta(primeira) && !fil_oculta(segunda));

  assert(homekit_aplicar_json(json) == HK_OK);
  assert(!fil_oculta(primeira) && !fil_oculta(segunda));
  puts("homekit_app: colecoes sem IDs e com o mesmo conteudo continuam ambiguas");
}

static void falhaAoGravar(const char *nomeTmp) {
  const char *streaming = "collection_kit_home_0", *highlights = "collection_kit_home_1";
  const char *antes = "[" GRUPO("", "Streaming", PASTA("weekly", "Weekly", "1")) ","
                          GRUPO("", "Highlights", PASTA("archive", "Archive", "2")) "]";
  const char *depois = "[" GRUPO("", "Highlights", PASTA("archive", "Archive", "2")) ","
                           GRUPO("", "Streaming", PASTA("weekly", "Weekly", "1")) "]";
  const char *nomes[] = { arquivo, "fileirasui-p1.txt", "colfixada.txt", "ocultavistos.txt" };
  char *originais[4];
  char tmp[600];
  assert(homekit_aplicar_json(antes) == HK_OK);
  assert(cf_alternar(col_folder(0)));
  fil_registrar(streaming, "Streaming", "", "", -1);
  fil_remover(homefil_indice(streaming));
  fil_registrar("colpin_kit_0_0", "Weekly", "", "", -1);
  fil_remover(homefil_indice("colpin_kit_0_0"));
  fil_gravar_registro();
  assert(ov_alternar("colpin_kit_0_0") && ov_ativa("colpin_kit_0_0"));
  unsigned revisaoFil = fil_revisao(), revisaoCf = cf_revisao(), revisaoCol = col_revisao();
  unsigned revisaoOv = ov_revisao();
  for (int i = 0; i < 4; i++) {
    originais[i] = dados_ler(nomes[i]);
    assert(originais[i]);
  }
  assert(dados_caminho(tmp, sizeof tmp, nomeTmp));
  assert(mkdir(tmp, 0700) == 0);
  HkResultado r = homekit_aplicar_json(depois);
  fprintf(stderr, "homekit_app: falha em %s devolveu %d (esperado %d)\n", nomeTmp, r, HK_ERR_SALVAR);
  assert(r == HK_ERR_SALVAR);
  assert(fil_revisao() == revisaoFil && cf_revisao() == revisaoCf &&
         col_revisao() == revisaoCol && ov_revisao() == revisaoOv);
  assert(col_folder(0)->sources[0].traktLista == 1);
  assert(cf_fixada("kit_0_0") && !cf_fixada("kit_1_1"));
  assert(fil_oculta(streaming) && !fil_oculta(highlights));
  assert(fil_oculta("colpin_kit_0_0") && !fil_oculta("colpin_kit_1_1"));
  assert(ov_ativa("colpin_kit_0_0") && !ov_ativa("colpin_kit_1_1"));
  assert(rmdir(tmp) == 0);
  for (int i = 0; i < 4; i++) {
    char *atual = dados_ler(nomes[i]);
    assert(atual && !strcmp(atual, originais[i]));
    free(atual);
    free(originais[i]);
  }

  homekit_iniciar();
  cf_definir_perfil(2);
  cf_definir_perfil(1);
  fil_definir_perfil(2);
  fil_definir_perfil(1);
  assert(cf_pasta(0) && cf_pasta(0)->sources[0].traktLista == 1);
  assert(fil_oculta(streaming) && !fil_oculta(highlights));
  assert(fil_oculta("colpin_kit_0_0") && !fil_oculta("colpin_kit_1_1"));
  assert(ov_ativa("colpin_kit_0_0") && !ov_ativa("colpin_kit_1_1"));
  assert(homekit_aplicar_json(depois) == HK_OK);
  assert(cf_fixada("kit_1_1") && !cf_fixada("kit_0_0"));
  assert(fil_oculta(highlights) && !fil_oculta(streaming));
  assert(fil_oculta("colpin_kit_1_1") && !fil_oculta("colpin_kit_0_0"));
  assert(!ov_ativa("colpin_kit_0_0") && ov_ativa("colpin_kit_1_1"));
  puts("homekit_app: falha de gravacao preserva kit e preferencias apos releitura e permite reimportar");
}

enum { APOS_RESERVAS = 71, ANTES_DA_LIMPEZA, PUBLICACAO_PARCIAL,
       DIARIO_TEMPORARIO, DIARIO_PUBLICADO, RESERVAS_ATIVAS, REMOCAO_EM_RESERVA,
       REMOCAO_CONFIRMADA, ANTES_DE_ESCREVER, FALHA_SYNC_COMMIT, PAUSAR_THREAD_LOTE,
       COMMIT_MIGRACAO };
static int interromperEm, reservas, publicacoes;
static int falharSync, falhouSync, lotePausado, retomarLote, avulsosProntos;
static int loteEioEsperado;
static int simularColisao, chamadasEntropia;
static int erroTravaTemporario;

int testeFcntl(int fd, int comando, struct flock *regiao) {
  assert(comando == F_SETLK);
  if (erroTravaTemporario) {
    errno = erroTravaTemporario;
    return -1;
  }
  return fcntl(fd, comando, regiao);
}

pid_t testePid(void) { return simularColisao ? 1 : getpid(); }

static void entropiaRepetida(void *buf, size_t n) {
  memset(buf, 0x11 + chamadasEntropia++, n);
}

#ifdef SYS_getrandom
long testeSyscall(long numero, ...) {
  assert(numero == SYS_getrandom);
  va_list args;
  va_start(args, numero);
  void *buf = va_arg(args, void *);
  size_t n = va_arg(args, size_t);
  int flags = va_arg(args, int);
  va_end(args);
  if (!simularColisao) return syscall(numero, buf, n, flags);
  entropiaRepetida(buf, n);
  return (long)n;
}
#endif

ssize_t testeLer(int fd, void *buf, size_t n) {
  if (!simularColisao) return read(fd, buf, n);
  entropiaRepetida(buf, n);
  return (ssize_t)n;
}

int testeSincronizar(int fd) {
  if (falharSync) {
    struct stat st;
    assert(fstat(fd, &st) == 0 && S_ISDIR(st.st_mode));
    falhouSync = 1;
    errno = EIO;
    return -1;
  }
  return fsync(fd);
}

size_t testeEscrever(const void *buf, size_t tamanho, size_t n, FILE *f) {
  if (interromperEm == ANTES_DE_ESCREVER) raise(SIGSTOP);
  return fwrite(buf, tamanho, n, f);
}

static int terminaCom(const char *nome, const char *sufixo) {
  size_t n = strlen(nome), t = strlen(sufixo);
  return n >= t && !strcmp(nome + n - t, sufixo);
}

static int diarioPendente(void) {
  char caminho[600];
  assert(dados_caminho(caminho, sizeof caminho, ".dados-lote.pend"));
  return access(caminho, F_OK) == 0;
}

int testeRenomear(const char *de, const char *para) {
  if (interromperEm == DIARIO_TEMPORARIO && terminaCom(de, "/.dados-lote.tmp"))
    raise(SIGSTOP);
  int rc = rename(de, para);
  if (rc == 0 && interromperEm) {
    if ((interromperEm == REMOCAO_EM_RESERVA && terminaCom(para, "kit-home-p1.json.kit-bak")) ||
        ((interromperEm == REMOCAO_CONFIRMADA || interromperEm == COMMIT_MIGRACAO) &&
         terminaCom(para, "/.dados-lote.done")))
      raise(SIGKILL);
    if (interromperEm == FALHA_SYNC_COMMIT &&
        (terminaCom(para, "/.dados-lote.done") ||
         (loteEioEsperado == 1 && terminaCom(para, "/kit-home-p1.json") &&
          terminaCom(de, "/kit-home-p1.json.tmp") && !diarioPendente())))
      falharSync = 1;
    if (interromperEm == PAUSAR_THREAD_LOTE && terminaCom(para, "/.dados-lote.pend")) {
      pthread_mutex_lock(&trava);
      lotePausado = 1;
      pthread_cond_broadcast(&sinal);
      while (!retomarLote) pthread_cond_wait(&sinal, &trava);
      pthread_mutex_unlock(&trava);
    }
    if (interromperEm == DIARIO_PUBLICADO && terminaCom(para, "/.dados-lote.pend"))
      raise(SIGSTOP);
    if (terminaCom(para, ".kit-bak") && ++reservas == 3) {
      if (interromperEm == APOS_RESERVAS) raise(SIGKILL);
      if (interromperEm == RESERVAS_ATIVAS) raise(SIGSTOP);
    }
    if (interromperEm == PUBLICACAO_PARCIAL && terminaCom(de, "kit-home-lote-novo.txt.tmp"))
      _exit(interromperEm);
    if (terminaCom(de, "fileirasui-p1.txt.tmp") || terminaCom(de, "colfixada.txt.tmp") ||
        terminaCom(de, "kit-home-p1.json.tmp")) publicacoes++;
  }
  return rc;
}

static void antesDeLimpar(const char *nome) {
  if (interromperEm == ANTES_DA_LIMPEZA && publicacoes == 3 && terminaCom(nome, ".kit-bak"))
    raise(SIGKILL);
}

int testeDesvincular(const char *nome) {
  antesDeLimpar(nome);
  int rc = unlink(nome);
  if (rc == 0 && interromperEm == FALHA_SYNC_COMMIT && loteEioEsperado == 1 &&
      terminaCom(nome, "/kit-home-p1.json") && !diarioPendente()) falharSync = 1;
  return rc;
}

int testeRemover(const char *nome) {
  antesDeLimpar(nome);
  return remove(nome);
}

static void recarregarPerfil(void) {
  dados_iniciar(NULL);
  fil_definir_perfil(2);
  cf_definir_perfil(2);
  fil_definir_perfil(1);
  cf_definir_perfil(1);
  homekit_iniciar();
}

static void esperarInterrupcao(pid_t filho, int ponto) {
  int status;
  assert(waitpid(filho, &status, 0) == filho);
  assert(WIFEXITED(status) && WEXITSTATUS(status) == ponto);
}

static void prepararGravacao(void) {
  const char *alfa = "collection_kit_home_0";
  assert(homekit_aplicar_json(kit) == HK_OK);
  assert(cf_alternar(col_folder(0)));
  fil_registrar(alfa, "Alfa", "", "", -1);
  fil_remover(homefil_indice(alfa));
  fil_gravar_registro();
}

static void verificarGravacao(int reverteu) {
  const char *alfa = "collection_kit_home_0", *beta = "collection_kit_home_1";
  assert(homekit_tem() && col_n() == 3);
  if (reverteu) {
    assert(col_folder(0)->sources[0].traktLista == 1);
    assert(fil_oculta(alfa) && !fil_oculta(beta));
    assert(cf_fixada("kit_0_0") && !cf_fixada("kit_1_1"));
  } else {
    assert(col_folder(0)->sources[0].traktLista == 2);
    assert(fil_oculta(beta) && !fil_oculta(alfa));
    assert(cf_fixada("kit_1_1") && !cf_fixada("kit_0_0"));
  }
}

static int existeNoPerfil(const char *nome) {
  char caminho[600];
  assert(dados_caminho(caminho, sizeof caminho, nome));
  return access(caminho, F_OK) == 0;
}

static int reservasDoKitPresentes(void) {
  return existeNoPerfil("fileirasui-p1.txt.kit-bak") &&
         existeNoPerfil("colfixada.txt.kit-bak") &&
         existeNoPerfil("kit-home-p1.json.kit-bak");
}

static void verificarLimpeza(void) {
  const char *residuos[] = {
    "fileirasui-p1.txt.kit-bak", "colfixada.txt.kit-bak", "kit-home-p1.json.kit-bak",
    "fileirasui-p1.txt.tmp", "colfixada.txt.tmp", "kit-home-p1.json.tmp",
    ".dados-lote.pend", ".dados-lote.done", ".dados-lote.tmp"
  };
  for (size_t i = 0; i < sizeof residuos / sizeof residuos[0]; i++)
    assert(!existeNoPerfil(residuos[i]));
}

static void interromperGravacao(int ponto) {
  prepararGravacao();
  pid_t filho = fork();
  assert(filho >= 0);
  if (filho == 0) {
    interromperEm = ponto;
    homekit_aplicar_json(novo);
    _exit(1);
  }
  int status;
  assert(waitpid(filho, &status, 0) == filho);
  assert(WIFSIGNALED(status) && WTERMSIG(status) == SIGKILL);
  recarregarPerfil();
  verificarGravacao(ponto == APOS_RESERVAS);
  verificarLimpeza();
  assert(homekit_aplicar_json(kit) == HK_OK);
  assert(homekit_aplicar_json(novo) == HK_OK);
  puts("homekit_app: perfil consistente apos SIGKILL durante a gravacao em lote");
}

static void interromperPrimeiroCommitRemanejo(void) {
  const char *antesKit =
      "[{\"title\":\"Alfa\",\"folders\":[" LEGADO("Movies", "1") "," LEGADO("Series", "2") "]}]";
  const char *trocado =
      "[{\"title\":\"Alfa\",\"folders\":[" LEGADO("Series", "2") "," LEGADO("Movies", "1") "]}]";
  assert(dados_gravar(arquivo, antesKit));
  assert(dados_gravar("colfixada.txt", "kit_0_0\tMovies\n"));
  recarregarPerfil();
  assert(homekit_tem() && cf_precisa_migrar());
  pid_t filho = fork();
  assert(filho >= 0);
  if (filho == 0) {
    interromperEm = COMMIT_MIGRACAO;
    homekit_aplicar_json(trocado);
    _exit(1);
  }
  int status;
  assert(waitpid(filho, &status, 0) == filho);
  assert(WIFSIGNALED(status) && WTERMSIG(status) == SIGKILL);
  recarregarPerfil();
  assert(homekit_tem() && cf_fixada("kit_0_1") && !cf_fixada("kit_0_0"));
  assert(col_folder(0) && !strcmp(col_folder(0)->title, "Series"));
  char titulo[64];
  cf_titulo(0, titulo, sizeof titulo);
  assert(!strcmp(titulo, "Movies"));
  assert(homekit_aplicar_json(trocado) == HK_OK);
  assert(cf_fixada("kit_0_1") && !cf_fixada("kit_0_0"));
  cf_titulo(0, titulo, sizeof titulo);
  assert(!strcmp(titulo, "Movies"));
  puts("homekit_app: primeiro commit da migracao ja traz o remanejo atomico");
}

static void concorrerEntreProcessos(int ponto) {
  prepararGravacao();
  assert(dados_gravar("kit-home-sentinela.txt", "original"));
  pid_t dono = fork();
  assert(dono >= 0);
  if (dono == 0) {
    alarm(10);
    interromperEm = ponto;
    _exit(homekit_aplicar_json(novo));
  }
  int statusDono;
  assert(waitpid(dono, &statusDono, WUNTRACED) == dono);
  assert(WIFSTOPPED(statusDono) && WSTOPSIG(statusDono) == SIGSTOP);

  pid_t concorrente = fork();
  if (concorrente == 0) {
    alarm(5);
    dados_iniciar(NULL);
    const DadosGravacao lote[] = { { "kit-home-sentinela.txt", "substituto" }, { "kit-home-extra.txt", "extra" } };
    int gravouLote = dados_gravar_lote(lote, 2);
    int gravou = dados_gravar("kit-home-sentinela.txt", "substituto");
    char *leitura = dados_ler("kit-home-sentinela.txt");
    int leu = leitura != NULL;
    free(leitura);
    int apagou = dados_apagar("kit-home-sentinela.txt");
    _exit(gravouLote || gravou || leu || apagou);
  }
  int statusConcorrente;
  pid_t terminou = concorrente > 0 ? waitpid(concorrente, &statusConcorrente, 0) : -1;
  int diarioIntacto = existeNoPerfil(ponto == DIARIO_TEMPORARIO ? ".dados-lote.tmp" : ".dados-lote.pend");
  int reservasIntactas = reservasDoKitPresentes();
  assert(kill(dono, SIGCONT) == 0);
  assert(waitpid(dono, &statusDono, 0) == dono);
  if (!diarioIntacto && WIFEXITED(statusDono))
    fprintf(stderr, "homekit_app: diario perdido, dono retornou %d, reservas orfas: %d\n",
            WEXITSTATUS(statusDono), reservasDoKitPresentes());
  assert(diarioIntacto);
  assert(ponto != RESERVAS_ATIVAS || reservasIntactas);
  assert(terminou > 0 && terminou == concorrente && WIFEXITED(statusConcorrente) &&
         WEXITSTATUS(statusConcorrente) == 0);
  assert(WIFEXITED(statusDono) && WEXITSTATUS(statusDono) == HK_OK);
  verificarLimpeza();
  assert(!existeNoPerfil("kit-home-extra.txt"));
  char *leitura = dados_ler("kit-home-sentinela.txt");
  assert(leitura && !strcmp(leitura, "original"));
  free(leitura);

  pid_t seguinte = fork();
  assert(seguinte >= 0);
  if (seguinte == 0) {
    alarm(5);
    recarregarPerfil();
    verificarGravacao(0);
    _exit(homekit_aplicar_json(kit));
  }
  esperarInterrupcao(seguinte, HK_OK);
  verificarLimpeza();
  const DadosGravacao reservado[] = {
    { ".dados-lote.lock", "substituto" }, { "kit-home-extra.txt", "extra" }
  };
  assert(!dados_gravar_lote(reservado, 2));
  assert(!dados_gravar_lote(reservado, 1));
  assert(!dados_apagar("./.dados-lote.lock"));
  assert(existeNoPerfil(".dados-lote.lock"));
  puts("homekit_app: instancia concorrente preserva o lote ativo e a proxima importa normalmente");
}

static const ColFolder comum = { .id = "comum", .title = "Comum" };
static const ColFolder outro = { .id = "outro", .title = "Outro" };

static void falhaAoAlternarFixacao(void) {
  assert(cf_alternar(&comum));
  char tmp[600];
  assert(dados_caminho(tmp, sizeof tmp, "colfixada.txt.tmp"));
  assert(mkdir(tmp, 0700) == 0);
  unsigned revisao = cf_revisao();
  assert(!cf_alternar(&outro) && !cf_fixada(outro.id));
  assert(!cf_alternar(&comum) && cf_fixada(comum.id));
  assert(cf_revisao() == revisao);
  assert(rmdir(tmp) == 0);
  char *txt = dados_ler("colfixada.txt");
  assert(txt && !strcmp(txt, "#cf2\ncomum\tComum\n"));
  free(txt);
  puts("homekit_app: falha ao alternar fixacao preserva memoria e disco");
}

static void verificarPerfilConcorrente(const char *caso) {
  int alternou = !strcmp(caso, "perfil-lote-fixadas");
  int reimportou = !strcmp(caso, "perfil-lote-kit");
  assert(cf_n() == 2 + alternou);
  assert(cf_fixada(reimportou ? "kit_0_0" : "kit_1_1"));
  assert(cf_fixada("comum") && cf_fixada("outro") == alternou);
  char titulo[64];
  cf_titulo(1, titulo, sizeof titulo);
  assert(!strcmp(titulo, "Comum"));
  if (alternou) {
    cf_titulo(2, titulo, sizeof titulo);
    assert(!strcmp(titulo, "Outro"));
  }
  if (!strcmp(caso, "perfil-lote-fixadas-bloqueadas"))
    assert(ov_ativa("antes") && ov_ativa("durante"));
  assert(fil_oculta(reimportou ? "collection_kit_home_0" : "collection_kit_home_1"));
  if (!strcmp(caso, "perfil-lote-fileiras")) assert(fil_oculta("last_added"));
}

static void alterarPerfilConcorrente(const char *caso) {
  alarm(10);
  int fixadas = cf_n();
  int fileiras = fil_n();
  int recusou = 1;
  if (!strcmp(caso, "perfil-lote-fixadas-bloqueadas")) {
    int fixou = cf_alternar(&outro);
    int ocultou = ov_alternar("durante");
    // Ocultavistos agora participa do mesmo diario que renomeia as chaves.
    recusou = !fixou && !ocultou;
  }
  if (!strcmp(caso, "perfil-lote-fileiras")) fil_definir_limite(2);
  if (!strcmp(caso, "perfil-lote-kit"))
    recusou = homekit_aplicar_json(kit) == HK_ERR_SALVAR;
  raise(SIGSTOP);
  if (!strcmp(caso, "perfil-lote-fixadas")) assert(cf_alternar(&outro));
  if (!strcmp(caso, "perfil-lote-fixadas-bloqueadas")) assert(ov_alternar("durante"));
  if (!strcmp(caso, "perfil-lote-fileiras")) {
    assert(fil_limite_gravado() == FIL_LIMITE_PADRAO);
    fil_registrar("last_added", "Recente", "", "", -1);
    assert(homefil_ocultar("last_added"));
  }
  if (!strcmp(caso, "perfil-lote-kit")) assert(homekit_aplicar_json(kit) == HK_OK);
  assert(fixadas == 0 && recusou);
  if (!strcmp(caso, "perfil-lote-fileiras")) assert(fileiras == 0);
}

static pid_t abrirPerfilConcorrente(const char *teste, const char *caso, const char *papel) {
  pid_t filho = fork();
  assert(filho >= 0);
  if (filho == 0) {
    execl(teste, teste, caso, papel, (char *)NULL);
    _exit(127);
  }
  return filho;
}

static void concorrerLeituraPerfil(const char *teste, const char *caso) {
  prepararGravacao();
  assert(cf_alternar(&comum));
  assert(ov_alternar("antes"));
  pid_t dono = abrirPerfilConcorrente(teste, caso, "importar");
  int status;
  assert(waitpid(dono, &status, WUNTRACED) == dono);
  assert(WIFSTOPPED(status) && WSTOPSIG(status) == SIGSTOP);

  pid_t concorrente = abrirPerfilConcorrente(teste, caso, "alterar");
  assert(waitpid(concorrente, &status, WUNTRACED) == concorrente);
  assert(kill(dono, SIGCONT) == 0);
  esperarInterrupcao(dono, HK_OK);
  assert(WIFSTOPPED(status) && WSTOPSIG(status) == SIGSTOP);
  assert(kill(concorrente, SIGCONT) == 0);
  esperarInterrupcao(concorrente, 0);

  esperarInterrupcao(abrirPerfilConcorrente(teste, caso, "verificar"), 0);
  verificarLimpeza();
  printf("homekit_app: %s preservou preferencias entre tres instancias\n", caso);
}

static void interromperPublicacaoParcial(void) {
  const DadosGravacao lote[] = {
    { "kit-home-lote-novo.txt", "novo" }, { "kit-home-lote-existente.txt", "substituto" }
  };
  assert(dados_gravar("kit-home-lote-existente.txt", "original"));
  pid_t filho = fork();
  assert(filho >= 0);
  if (filho == 0) {
    interromperEm = PUBLICACAO_PARCIAL;
    dados_gravar_lote(lote, 2);
    _exit(1);
  }
  esperarInterrupcao(filho, PUBLICACAO_PARCIAL);
  char *original = dados_ler("kit-home-lote-existente.txt");
  assert(original && !strcmp(original, "original"));
  free(original);
  assert(!dados_ler("kit-home-lote-novo.txt"));
  assert(dados_gravar_lote(lote, 2));
  const DadosGravacao remocao = { lote[0].nome, NULL };
  assert(dados_gravar_lote(&remocao, 1) && !existeNoPerfil(remocao.nome));
  assert(dados_gravar_lote(&remocao, 1));
  puts("homekit_app: leitura reverte lote parcial e remove destino sem original");
}

static void prepararRemocao(void) {
  const char *alfa = "collection_kit_home_0";
  const char *json = "[" GRUPO("a", "Alfa",
      PASTA("p01", "P01", "1") "," PASTA("p02", "P02", "2") ","
      PASTA("p03", "P03", "3") "," PASTA("p04", "P04", "4") ","
      PASTA("p05", "P05", "5") "," PASTA("p06", "P06", "6") ","
      PASTA("p07", "P07", "7") "," PASTA("p08", "P08", "8") ","
      PASTA("p09", "P09", "9") "," PASTA("p10", "P10", "10") ","
      PASTA("p11", "P11", "11") "," PASTA("p12", "P12", "12") ","
      PASTA("p13", "P13", "13") "," PASTA("p14", "P14", "14") ","
      PASTA("p15", "P15", "15") "," PASTA("p16", "P16", "16")) "]";
  assert(homekit_aplicar_json(json) == HK_OK);
  assert(col_n() == CF_MAX);
  for (int i = 0; i < CF_MAX; i++) assert(cf_alternar(col_folder(i)));
  assert(cf_n() == CF_MAX);
  fil_registrar(alfa, "Alfa", "", "", -1);
  fil_remover(homefil_indice(alfa));
  assert(fil_oculta(alfa));
  fil_gravar_registro();

}

static void verificarRemocao(int removido) {
  const char *alfa = "collection_kit_home_0";
  assert(homekit_tem() == !removido && col_n() == (removido ? 0 : CF_MAX));
  assert(cf_n() == (removido ? 0 : CF_MAX) && fil_oculta(alfa) == !removido);
  assert(existeNoPerfil(arquivo) == !removido);
}

static void removerComFileirasBloqueadas(void) {
  prepararRemocao();
  char tmp[600];
  assert(dados_caminho(tmp, sizeof tmp, "fileirasui-p1.txt.tmp"));
  assert(mkdir(tmp, 0700) == 0);
  assert(homekit_remover() == 0);
  verificarRemocao(0);
  homekit_importar("");
  assert(!strcmp(homekit_estado_texto(), "Não foi possível salvar"));
  char aviso[200];
  assert(homekit_consumir_aviso(aviso, sizeof aviso));
  assert(!strcmp(aviso, "Não foi possível salvar"));
  recarregarPerfil();
  verificarRemocao(0);
  assert(rmdir(tmp) == 0);
  assert(homekit_remover() == 1);
  verificarRemocao(1);
  recarregarPerfil();
  verificarRemocao(1);
}

static void interromperRemocao(int ponto) {
  prepararRemocao();
  pid_t filho = fork();
  assert(filho >= 0);
  if (!filho) {
    interromperEm = ponto;
    homekit_remover();
    _exit(1);
  }
  int status;
  assert(waitpid(filho, &status, 0) == filho);
  assert(WIFSIGNALED(status) && WTERMSIG(status) == SIGKILL);
  recarregarPerfil();
  verificarRemocao(ponto == REMOCAO_CONFIRMADA);
  verificarLimpeza();
}

static void verificarDiarioConfirmado(int entradas) {
  char caminho[600], linha[604];
  assert(!diarioPendente());
  assert(dados_caminho(caminho, sizeof caminho, ".dados-lote.done"));
  FILE *f = fopen(caminho, "r");
  assert(f);
  int n = 0;
  while (fgets(linha, sizeof linha, f)) n++;
  assert(!ferror(f) && fclose(f) == 0 && n == entradas);
}

static void removerComFalhaAposCommit(void) {
  prepararRemocao();
  interromperEm = FALHA_SYNC_COMMIT;
  int removido = homekit_remover();
  interromperEm = falharSync = 0;
  assert(falhouSync && removido == 1);
  assert(!homekit_tem() && cf_n() == 0);
  assert(!existeNoPerfil(arquivo));
  verificarDiarioConfirmado(3);
  assert(reservasDoKitPresentes());
  recarregarPerfil();
  verificarRemocao(1);
  verificarLimpeza();
}

static void importarComFalhaAposCommit(int unico) {
  if (!unico) prepararGravacao();
  loteEioEsperado = unico ? 1 : 3;
  interromperEm = FALHA_SYNC_COMMIT;
  homekit_importar(urlPedido);
  pthread_mutex_lock(&trava);
  liberarDownload = 1;
  pthread_cond_signal(&sinal);
  pthread_mutex_unlock(&trava);
  for (int i = 0; i < 5000 && homekit_baixando(); i++) {
    homekit_passo();
    usleep(1000);
  }
  interromperEm = falharSync = 0;
  char aviso[200];
  assert(falhouSync && !homekit_baixando() && !homekit_estado_texto());
  assert(homekit_consumir_aviso(aviso, sizeof aviso) && strstr(aviso, "Kit de Home aplicado:"));
  assert(homekit_tem() && col_n() == 3);
  assert(col_folder(0)->sources[0].traktLista == 2);
  assert(existeNoPerfil(arquivo));
  verificarDiarioConfirmado(loteEioEsperado);
  if (!unico) assert(reservasDoKitPresentes());
  recarregarPerfil();
  if (!unico) verificarGravacao(0);
  else {
    assert(homekit_tem() && col_n() == 3 && cf_n() == 0);
    assert(col_folder(0)->sources[0].traktLista == 2);
    assert(existeNoPerfil(arquivo));
  }
  verificarLimpeza();
}

static void apagarKitUnicoComFalhaAposCommit(void) {
  assert(homekit_aplicar_json(kit) == HK_OK);
  // homekit_remover tambem persiste as duas preferencias. Exercita aqui
  // a remocao de um so arquivo pela mesma API transacional.
  const DadosGravacao remocao = { arquivo, NULL };
  loteEioEsperado = 1;
  interromperEm = FALHA_SYNC_COMMIT;
  int removido = dados_gravar_lote(&remocao, 1);
  interromperEm = falharSync = 0;
  assert(falhouSync && removido == 1);
  assert(!existeNoPerfil(arquivo) && existeNoPerfil("kit-home-p1.json.kit-bak"));
  verificarDiarioConfirmado(1);
  recarregarPerfil();
  assert(!homekit_tem() && col_n() == 0 && cf_n() == 0);
  assert(!existeNoPerfil(arquivo));
  verificarLimpeza();
}

static void refixarKitAntigo(int trocar) {
  prepararRemocao();
  pid_t filho = fork();
  assert(filho >= 0);
  if (!filho) _exit(trocar ? homekit_aplicar_json(novo) : !homekit_remover());
  esperarInterrupcao(filho, 0);
  assert(col_n() == CF_MAX);
  int recusadas = 0;
  for (int i = 0; i < CF_MAX; i++) {
    const ColFolder *pasta = col_folder(i);
    assert(pasta->extra);
    recusadas += cf_alternar(pasta) == 0;
  }
  assert(recusadas == CF_MAX);
  char *fixadas = dados_ler("colfixada.txt");
  assert(!fixadas || !*fixadas);
  free(fixadas);
  assert(cf_alternar(&comum) && cf_n() == 1);
  recarregarPerfil();
  assert(cf_n() == 1 && cf_fixada(comum.id));
}

static void verificarFixacaoDaConta(const char *pinId, const char *chave, const char *titulo) {
  assert(cf_fixada(pinId));
  assert(fil_oculta(chave));
  assert(homefil_indice(chave) < homefil_indice("last_added"));
  char linha[256];
  snprintf(linha, sizeof linha, "%s\t%s\n", pinId, titulo);
  char *fixadas = dados_ler("colfixada.txt");
  assert(fixadas && strstr(fixadas, linha));
  free(fixadas);
  char *fileiras = dados_ler("fileirasui-p1.txt");
  snprintf(linha, sizeof linha, "\nvisibilidade %s\n", chave);
  assert(fileiras && strstr(fileiras, "\nordem 1\n") && strstr(fileiras, linha));
  free(fileiras);
}

static void ocultarFixacaoDaConta(const char *chave, const char *titulo) {
  fil_registrar("last_added", "Recentes", "", "", -1);
  fil_registrar(chave, titulo, "", "", -1);
  assert(homefil_indice(chave) > homefil_indice("last_added"));
  while (homefil_indice(chave) > homefil_indice("last_added"))
    assert(homefil_mover(chave, -1));
  assert(fil_remover(homefil_indice(chave)));
}

static void fixarPastaDaConta(void) {
  assert(!homekit_tem());
  assert(col_definir_json("[" GRUPO("conta", "Conta",
      PASTA("kit_favoritos", "Favoritos", "1")) "]") == 1);
  const ColFolder *pasta = col_folder(0);
  assert(pasta && !pasta->extra && !strcmp(pasta->id, "kit_favoritos"));
  assert(cf_alternar(pasta) == 1);
  char pinId[128], chave[160];
  assert(cf_id(0, pinId, sizeof pinId));
  snprintf(chave, sizeof chave, CF_PREFIXO "%s", pinId);
  ocultarFixacaoDaConta(chave, pasta->title);
  verificarFixacaoDaConta(pinId, chave, "Favoritos");
  assert(homekit_aplicar_json(kit) == HK_OK);
  verificarFixacaoDaConta(pinId, chave, "Favoritos");
  assert(homekit_aplicar_json(novo) == HK_OK);
  verificarFixacaoDaConta(pinId, chave, "Favoritos");
  assert(homekit_remover());
  verificarFixacaoDaConta(pinId, chave, "Favoritos");
  recarregarPerfil();
  assert(cf_n() == 1);
  verificarFixacaoDaConta(pinId, chave, "Favoritos");
  assert(!strcmp(pinId, "conta:kit_favoritos"));
}

static void fixarPastasComMesmoId(void) {
  const char *pinConta = "conta:kit_0_0", *pinKit = "kit_0_0", *pinKitNovo = "kit_1_1";
  const char *chaveConta = "colpin_conta:kit_0_0", *chaveKit = "colpin_kit_0_0";
  const char *chaveKitNova = "colpin_kit_1_1";
  assert(col_definir_json("[" GRUPO("conta", "Conta",
      PASTA("kit_0_0", "Pasta da conta", "9")) "]") == 1);
  assert(cf_alternar(col_folder(0)));
  ocultarFixacaoDaConta(chaveConta, "Pasta da conta");
  assert(homekit_aplicar_json(kit) == HK_OK);
  verificarFixacaoDaConta(pinConta, chaveConta, "Pasta da conta");

  const ColFolder *conta = cf_buscar_pasta(pinConta), *doKit = cf_buscar_pasta(pinKit);
  assert(conta && !conta->extra && doKit && doKit->extra);
  assert(conta != doKit && !strcmp(conta->id, doKit->id));
  assert(cf_alternar(doKit));
  assert(cf_n() == 2 && cf_fixada_pasta(conta) && cf_fixada_pasta(doKit));
  assert(cf_pasta(0) == conta && cf_pasta(1) == doKit);
  char titulo[128];
  cf_titulo(0, titulo, sizeof titulo);
  assert(!strcmp(titulo, "Pasta da conta"));
  cf_titulo(1, titulo, sizeof titulo);
  assert(!strcmp(titulo, "Uma"));

  ColFolder copia;
  ColSource fontes[COL_SOURCE_MAX];
  assert(col_copiar_pasta_origem(pinKit, 0, &copia, fontes));
  assert(!copia.extra && copia.nSources == 1 && copia.sources[0].traktLista == 9);
  assert(col_copiar_pasta_origem(pinKit, 1, &copia, fontes));
  assert(copia.extra && copia.nSources == 1 && copia.sources[0].traktLista == 1);

  assert(!cf_alternar(conta) && !cf_fixada_pasta(conta) && cf_fixada_pasta(doKit));
  assert(cf_alternar(conta));
  assert(!cf_alternar(doKit) && !cf_fixada_pasta(doKit) && cf_fixada_pasta(conta));
  assert(cf_alternar(doKit));
  assert(!fil_oculta(chaveConta));
  assert(fil_remover(homefil_indice(chaveConta)));
  fil_registrar(chaveKit, "Uma", "", "", -1);
  assert(fil_remover(homefil_indice(chaveKit)));

  assert(homekit_aplicar_json(novo) == HK_OK);
  verificarFixacaoDaConta(pinConta, chaveConta, "Pasta da conta");
  assert(cf_n() == 2 && !cf_fixada(pinKit) && cf_fixada(pinKitNovo));
  assert(homefil_indice(chaveKit) < 0 && fil_oculta(chaveKitNova));
  assert(cf_pasta(1) == cf_buscar_pasta(pinKitNovo));
  assert(homekit_remover());
  assert(!cf_buscar_pasta(pinKit) && !cf_fixada(pinKitNovo) && homefil_indice(chaveKitNova) < 0);
  recarregarPerfil();
  assert(cf_n() == 1 && cf_fixada_pasta(cf_buscar_pasta(pinConta)));
  verificarFixacaoDaConta(pinConta, chaveConta, "Pasta da conta");
}

static void escaparPrefixoConta(void) {
  assert(col_definir_json("[" GRUPO("conta", "Conta",
      PASTA("teste", "Teste", "1") "," PASTA("conta:teste", "Conta Teste", "2")) "]") == 2);
  assert(cf_alternar(col_folder(0)) && cf_alternar(col_folder(1)));
  recarregarPerfil();
  assert(cf_n() == 2 && cf_fixada("teste") && cf_fixada("conta:conta:teste"));
  assert(cf_pasta(0) == col_folder(0) && cf_pasta(1) == col_folder(1));
  char pinId[CF_ID_MAX], chave[sizeof CF_PREFIXO - 1 + CF_ID_MAX];
  assert(cf_pin_id_pasta(cf_pasta(1), pinId, sizeof pinId));
  assert(!strcmp(pinId, "conta:conta:teste"));
  assert(cf_chave_pasta(cf_pasta(1), chave, sizeof chave));
  assert(!strcmp(chave, "colpin_conta:conta:teste"));
  const char *rawId;
  int ehKit;
  cf_decodificar_pin_id(pinId, &rawId, &ehKit);
  assert(!ehKit && !strcmp(rawId, "conta:teste"));
  assert(!cf_alternar(cf_pasta(1)) && cf_n() == 1 && cf_fixada("teste"));
  const ColFolder reservada = { .id = "legado:teste", .title = "Reservada" };
  assert(cf_alternar(&reservada));
  recarregarPerfil();
  assert(cf_fixada("conta:legado:teste") && !cf_precisa_migrar());
}

static const char fixacoesLegadas[] = "kit_favoritos\tFavoritos\nkit_0_0\tConta Zero\n"
    "conta:teste\tConta Teste\n#cf2\tMarcador\n";
static const char fixacoesMigradas[] = "\t#cf2\nconta:kit_favoritos\tFavoritos\nconta:kit_0_0\tConta Zero\n"
    "conta:conta:teste\tConta Teste\nconta:#cf2\tMarcador\n";
static const char fileirasLegadas[] = "limite 9\nordem 1\nhero colpin_kit_0_0\n"
    "linha colpin_conta:teste\t1\t0\t0\t0\tConta Teste\n"
    "linha colpin_kit_0_0\t0\t0\t0\t0\tConta Zero\n"
    "linha colpin_kit_favoritos\t1\t0\t0\t0\tFavoritos\n"
    "visibilidade colpin_conta:teste\nvisibilidade colpin_kit_0_0\nvisibilidade colpin_kit_favoritos\n"
    "addvence colpin_kit_0_0\nnova colpin_kit_0_0\nservidor 1 1 colpin_kit_0_0\n"
    "ordemfileira colpin_kit_0_0 1\npalco colpin_kit_0_0 1\n";
static const char vistosLegados[] = "colpin_kit_0_0\nlast_added\ncolpin_conta:teste\ncolpin_kit_favoritos\n";
static const char vistosMigrados[] = "colpin_conta:kit_0_0\nlast_added\ncolpin_conta:conta:teste\ncolpin_conta:kit_favoritos\n";

static void verificarTexto(const char *nome, const char *esperado) {
  char *txt = dados_ler(nome);
  const char *atual = txt, *esperadoNormalizado = esperado;
  if (!strncmp(nome, "colfixada", sizeof "colfixada" - 1)) {
    if (atual && !strncmp(atual, "\t#cf2\n", 6)) atual++;
    if (!strncmp(esperadoNormalizado, "\t#cf2\n", 6)) esperadoNormalizado++;
  }
  assert(txt && atual && !strcmp(atual, esperadoNormalizado));
  free(txt);
}

static void prepararFixacoesLegadas(void) {
  assert(dados_gravar("colfixada.txt", fixacoesLegadas));
  assert(dados_gravar("fileirasui-p1.txt", fileirasLegadas));
  assert(dados_gravar("ocultavistos.txt", vistosLegados));
  assert(col_definir_json("[" GRUPO("conta", "Conta",
      PASTA("kit_favoritos", "Favoritos", "1") "," PASTA("kit_0_0", "Conta Zero", "2") ","
      PASTA("conta:teste", "Conta Teste", "3") "," PASTA("teste", "Teste", "4") ","
      PASTA("#cf2", "Marcador", "5")) "]") == 5);
}

static void verificarPastasLegadasDaConta(void) {
  const char *const ids[] = { "kit_favoritos", "kit_0_0", "conta:teste", "#cf2" };
  const char *const pins[] = { "conta:kit_favoritos", "conta:kit_0_0", "conta:conta:teste", "conta:#cf2" };
  assert(cf_n() == 4);
  for (int i = 0; i < 4; i++) {
    char pin[CF_ID_MAX], titulo[128];
    const ColFolder *pasta = cf_pasta(i);
    assert(pasta && !pasta->extra && !strcmp(pasta->id, ids[i]));
    assert(cf_fixada_pasta(pasta) && cf_buscar_pasta_qualificada(pins[i]) == pasta);
    assert(cf_id(i, pin, sizeof pin) && !strcmp(pin, pins[i]));
    cf_titulo(i, titulo, sizeof titulo);
    assert(!strcmp(titulo, pasta->title));
  }
  assert(!cf_fixada_pasta(cf_buscar_pasta("teste")));
}

static void verificarFileirasMigradas(void) {
  const char *teste = "colpin_conta:conta:teste", *zero = "colpin_conta:kit_0_0";
  const char *favoritos = "colpin_conta:kit_favoritos";
  int i = homefil_indice(teste), j = homefil_indice(zero), k = homefil_indice(favoritos);
  assert(i >= 0 && i + 1 == j && j + 1 == k);
  assert(fil_oculta(teste) && !fil_oculta(zero) && fil_oculta(favoritos));
  assert(homefil_indice("colpin_kit_0_0") < 0 && homefil_indice("colpin_conta:teste") < 0);
  assert(!strcmp(fil_hero_fonte(), zero));
  char *txt = dados_ler("fileirasui-p1.txt");
  assert(txt && strstr(txt, "\nordem 1\n") &&
      strstr(txt, "\nvisibilidade colpin_conta:kit_favoritos\n") &&
      strstr(txt, "\nvisibilidade colpin_conta:conta:teste\n") &&
      strstr(txt, "\nvisibilidade colpin_conta:kit_0_0\n") &&
      strstr(txt, "\naddvence colpin_conta:kit_0_0\n") && strstr(txt, "\nnova colpin_conta:kit_0_0\n") &&
      strstr(txt, "\nservidor 1 1 colpin_conta:kit_0_0\n") &&
      strstr(txt, "\nordemfileira colpin_conta:kit_0_0 1\n") && strstr(txt, "\npalco colpin_conta:kit_0_0 1\n"));
  free(txt);
  verificarTexto("ocultavistos.txt", vistosMigrados);
  assert(ov_ativa(teste) && ov_ativa(zero) && ov_ativa(favoritos) && !ov_ativa("colpin_kit_0_0"));
}

static void migrarFixacoesLegadas(int instalarPrimeiro) {
  prepararFixacoesLegadas();
  if (instalarPrimeiro) {
    assert(homekit_aplicar_json(kit) == HK_OK);
  } else {
    fil_definir_perfil(2);
    cf_definir_perfil(2);
    fil_definir_perfil(1);
    cf_definir_perfil(1);
    verificarPastasLegadasDaConta();
    assert(cf_buscar_pasta("conta:teste") == cf_pasta(2));
    assert(!strcmp(cf_buscar_pasta_qualificada("conta:teste")->id, "teste"));
    verificarTexto("colfixada.txt", fixacoesLegadas);
    recarregarPerfil();
  }
  verificarTexto("colfixada.txt", fixacoesMigradas);
  verificarPastasLegadasDaConta();
  verificarFileirasMigradas();
  if (!instalarPrimeiro) assert(homekit_aplicar_json(kit) == HK_OK);
  verificarPastasLegadasDaConta();
  verificarFileirasMigradas();
  assert(homekit_aplicar_json(novo) == HK_OK);
  verificarPastasLegadasDaConta();
  verificarFileirasMigradas();
  assert(homekit_remover());
  recarregarPerfil();
  verificarPastasLegadasDaConta();
  verificarFileirasMigradas();
  assert(!cf_alternar(cf_pasta(2)) && cf_n() == 3 && !cf_fixada("conta:conta:teste"));
  recarregarPerfil();
  assert(cf_n() == 3 && !cf_fixada_pasta(cf_buscar_pasta("conta:conta:teste")));
}

static void migrarColisaoLegada(const char *tituloConta, const char *tituloSalvo, int esperaKit) {
  char conta[512], legado[128], esperado[128];
  assert(homekit_aplicar_json(kit) == HK_OK);
  snprintf(conta, sizeof conta, "[" GRUPO("conta", "Conta", PASTA("kit_0_0", "%s", "2")) "]", tituloConta);
  assert(col_definir_json(conta) >= 1);
  snprintf(legado, sizeof legado, "\n\r\nkit_0_0\t%s\n", tituloSalvo);
  assert(dados_gravar("colfixada.txt", legado));
  recarregarPerfil();
  const char *pin = esperaKit ? "kit_0_0" : "conta:kit_0_0";
  snprintf(esperado, sizeof esperado, "\t#cf2\n%s\t%s\n", pin, tituloSalvo);
  verificarTexto("colfixada.txt", esperado);
  assert(cf_n() == 1 && cf_fixada(pin) && !cf_fixada(esperaKit ? "conta:kit_0_0" : "kit_0_0"));
  const ColFolder *pasta = cf_pasta(0);
  assert(pasta && pasta->extra == esperaKit);
}

static int temPastaConta(const char *id) {
  for (int i = 0; i < col_n(); i++) {
    const ColFolder *f = col_folder(i);
    if (f && !f->extra && !strcmp(f->id, id)) return 1;
  }
  return 0;
}

static void addonRemovidoPreservaIdentidadePin(void) {
  const char *ids[] = {"gone.addon"};
  const char *bases[] = {"https://gone.invalid"};
  const char *feed = "[" GRUPO("conta", "Conta",
      "{\"id\":\"kit_0_0\",\"title\":\"Pasta da conta\",\"sources\":[{\"addonId\":\"gone.addon\",\"addonBaseUrl\":\"https://gone.invalid\",\"type\":\"movie\",\"catalogId\":\"list\"}]},"
      PASTA("keep", "Manter", "1")) "]";
  assert(homekit_aplicar_json(kit) == HK_OK);
  assert(fil_podar_catalogos(ids, bases, 1, 1) >= 0);
  assert(colfileiras_receber(feed) == 2);
  assert(temPastaConta("kit_0_0"));
  assert(dados_gravar("colfixada.txt", "kit_0_0\tPasta da conta\n"));
  cf_definir_perfil(2);
  cf_definir_perfil(1);
  assert(cf_precisa_migrar() && cf_fixada("conta:kit_0_0"));

  assert(fil_podar_catalogos(NULL, NULL, 0, 1) >= 0);
  assert(colfileiras_receber(feed) == 2);
  assert(!temPastaConta("kit_0_0"));
  assert(cf_fixada("conta:kit_0_0") && !cf_fixada("kit_0_0"));
  assert(fil_podar_catalogos(ids, bases, 1, 1) >= 0);
  assert(colfileiras_receber(feed) == 2);
  assert(temPastaConta("kit_0_0"));
  assert(cf_fixada("conta:kit_0_0") && !cf_fixada("kit_0_0"));
  puts("homekit_app: addon removido nao transfere o pin da conta para o kit homonimo");
}

static void fonteContaRemovidaAntesMigracao(void) {
  const char *antes = "[" GRUPO("conta", "Conta", PASTA("kit_0_0", "Pasta da conta", "9") "," PASTA("keep", "Manter", "1")) "]";
  const char *depois = "[" GRUPO("conta", "Conta", PASTA("keep", "Manter", "1")) "]";
  assert(homekit_aplicar_json(kit) == HK_OK);
  assert(colfileiras_receber(antes) == 2);
  assert(temPastaConta("kit_0_0"));
  assert(dados_gravar("colfixada.txt", "kit_0_0\tPasta da conta\n"));
  cf_definir_perfil(2);
  cf_definir_perfil(1);
  assert(cf_precisa_migrar());
  assert(cf_fixada("conta:kit_0_0") && !cf_fixada("kit_0_0"));

  assert(colfileiras_receber(depois) == 1);
  assert(!temPastaConta("kit_0_0"));
  assert(!cf_precisa_migrar());
  assert(cf_fixada("conta:kit_0_0") && !cf_fixada("kit_0_0"));
  assert(colfileiras_receber(antes) == 2);
  assert(temPastaConta("kit_0_0"));
  assert(cf_fixada("conta:kit_0_0") && !cf_fixada("kit_0_0"));
  puts("homekit_app: pasta removida do snapshot nao transfere o pin da conta para kit homonimo");
}

static void aguardarOrigemLegada(void) {
  assert(dados_gravar(arquivo, kit));
  const char *legado = "kit_77_0\tIndefinida\nkit_favoritos\tFavoritos\n";
  const char *pendente = "\t#cf2\nlegado:kit_77_0\tIndefinida\nconta:kit_favoritos\tFavoritos\n";
  assert(dados_gravar("colfixada.txt", legado));
  assert(dados_gravar("fileirasui-p1.txt", "linha colpin_kit_77_0\t1\t3\t0\tIndefinida\n"));
  recarregarPerfil();
  assert(homekit_tem() && cf_precisa_migrar() && cf_n() == 2);
  assert(!cf_pasta(0) && !cf_pasta(1));
  char id[CF_ID_MAX];
  assert(!cf_id(0, id, sizeof id) && cf_id(1, id, sizeof id) && !strcmp(id, "conta:kit_favoritos"));
  verificarTexto("colfixada.txt", pendente);
  assert(homekit_aplicar_json(novo) == HK_OK);
  verificarTexto("colfixada.txt", pendente);
  assert(cf_n() == 2 && fil_tipo("colpin_legado:kit_77_0") == FIL_TIPO_COLECAO);
  assert(homefil_indice("colpin_kit_77_0") < 0);

  assert(col_definir_json("{\"collections\":[]}") == 0);
  assert(homekit_aplicar_json(kit) == HK_OK);
  assert(cf_n() == 1 && homefil_indice("colpin_legado:kit_77_0") < 0);
  verificarTexto("colfixada.txt", "\t#cf2\nconta:kit_favoritos\tFavoritos\n");
}

static void migrarTrocaPerfilSemVazamento(void) {
  assert(col_definir_json("[" GRUPO("conta", "Conta", PASTA("kit_0_0", "Perfil Um", "2")) "]") == 1);
  assert(dados_gravar("kit-home-p2.json", kitLegado));
  perfilAtivo = 2;
  fil_definir_perfil(2);
  cf_definir_perfil(2);
  homekit_iniciar();
  // A troca de perfil ainda nao chamou col_esquecer_perfil().
  assert(homekit_tem() && cf_buscar_pasta_qualificada("conta:kit_0_0"));
  const char *legado = "kit_0_0\tPerfil Um\n";
  assert(dados_gravar("colfixada-p2.txt", legado));
  assert(cf_migrar_legado(-1));
  verificarTexto("colfixada-p2.txt", legado);
  assert(cf_precisa_migrar() && !cf_fixada("conta:kit_0_0"));
  assert(homekit_aplicar_json(novo) == HK_OK);
  verificarTexto("colfixada-p2.txt", "\t#cf2\nlegado:kit_0_0\tPerfil Um\n");
}

static void trocarKitPreservaContaSemSync(void) {
  const char *kitsAnteriores[] = { "[{", kitLegado, "[{" };
  for (int i = 0; i < 3; i++) {
    col_esquecer_perfil();
    assert(dados_gravar(arquivo, kitsAnteriores[i]));
    assert(dados_gravar("colfixada.txt", "kit_2_0\tFavoritos da conta\n"));
    assert(dados_gravar("fileirasui-p1.txt", "linha colpin_kit_2_0\t1\t3\t0\tFavoritos da conta\n"));
    assert(dados_gravar("ocultavistos.txt", "colpin_kit_2_0\n"));
    recarregarPerfil();
    assert(homekit_tem() == (i == 1) && cf_precisa_migrar());
    if (i == 2) assert(colfileiras_receber("{\"collections\":[]}") == 0);
    assert(homekit_aplicar_json(novo) == HK_OK);
    if (i == 2) {
      // With the corrupt kit replaced and a fresh empty account snapshot,
      // the unresolved synthetic pin is now an orphan and must free its slot.
      assert(cf_n() == 0 && !cf_precisa_migrar());
      verificarTexto("colfixada.txt", "");
      assert(colfileiras_receber("[" GRUPO("conta", "Conta", PASTA("kit_2_0", "Favoritos da conta", "2")) "]") == 1);
      assert(cf_n() == 0 && !cf_fixada("conta:kit_2_0"));
      continue;
    }
    verificarTexto("colfixada.txt", "\t#cf2\nlegado:kit_2_0\tFavoritos da conta\n");
    verificarTexto("ocultavistos.txt", "colpin_legado:kit_2_0\n");
    assert(fil_tipo("colpin_legado:kit_2_0") == FIL_TIPO_COLECAO);
    assert(homefil_indice("colpin_kit_2_0") < 0);
    assert(colfileiras_receber("[" GRUPO("conta", "Conta", PASTA("kit_2_0", "Favoritos da conta", "2")) "]") == 1);
    verificarTexto("colfixada.txt", "\t#cf2\nconta:kit_2_0\tFavoritos da conta\n");
    assert(!cf_precisa_migrar() && cf_fixada("conta:kit_2_0"));
    assert(fil_tipo("colpin_conta:kit_2_0") == FIL_TIPO_COLECAO);
    assert(ov_ativa("colpin_conta:kit_2_0") && !ov_ativa("colpin_legado:kit_2_0"));
  }
}

static const char contaFavoritos[] = "[" GRUPO("conta", "Conta", PASTA("kit_0_0", "Account Favorites", "2")) "]";

static void removerKitPreservaFileiraLegada(void) {
  const char *pendente = "colpin_legado:kit_0_0", *conta = "colpin_conta:kit_0_0";
  const char *literal = "colpin_conta:legado:kit_0_0";
  assert(dados_gravar(arquivo, kitLegado));
  homekit_iniciar();
  assert(homekit_tem());
  assert(dados_gravar("colfixada.txt", "kit_0_0\tAccount Favorites\nlegado:kit_0_0\tLiteral\n"));
  assert(dados_gravar("fileirasui-p1.txt", "limite 9\nordem 1\nhero colpin_kit_0_0\n"
      "linha colpin_kit_0_0\t1\t3\t0\tAccount Favorites\n"
      "linha last_added\t0\t0\t0\tRecentes\n"
      "linha colpin_legado:kit_0_0\t0\t2\t0\tLiteral\n"
      "visibilidade colpin_kit_0_0\n"));
  assert(dados_gravar("ocultavistos.txt", "colpin_kit_0_0\ncolpin_legado:kit_0_0\n"));
  assert(homekit_remover());
  verificarTexto("colfixada.txt", "\t#cf2\nlegado:kit_0_0\tAccount Favorites\nconta:legado:kit_0_0\tLiteral\n");
  verificarTexto("ocultavistos.txt", "colpin_legado:kit_0_0\ncolpin_conta:legado:kit_0_0\n");
  assert(fil_tipo(pendente) == FIL_TIPO_COLECAO && fil_tipo(literal) == FIL_TIPO_DESTAQUE);
  assert(!strcmp(fil_hero_fonte(), pendente));
  int recentes = homefil_indice("last_added");
  assert(recentes > 0 && homefil_indice(pendente) == recentes - 1 && homefil_indice(literal) == recentes + 1);

  assert(colfileiras_receber(contaFavoritos) == 1);
  verificarFixacaoDaConta("conta:kit_0_0", conta, "Account Favorites");
  assert(fil_tipo(conta) == FIL_TIPO_COLECAO && !strcmp(fil_hero_fonte(), conta));
  assert(fil_tipo(literal) == FIL_TIPO_DESTAQUE && homefil_indice(pendente) < 0);
  assert(homefil_indice("last_added") == recentes &&
         homefil_indice(conta) == recentes - 1 && homefil_indice(literal) == recentes + 1);
  verificarTexto("ocultavistos.txt", "colpin_conta:kit_0_0\ncolpin_conta:legado:kit_0_0\n");
}

static void fixarKitComLegadoPendenteIsolaFileiras(void) {
  const char *chaveKit = "colpin_kit_0_0", *pendente = "colpin_legado:kit_0_0", *conta = "colpin_conta:kit_0_0";
  assert(dados_gravar(arquivo, kitLegado));
  assert(dados_gravar("colfixada.txt", "kit_0_0\tAccount Favorites\n"));
  assert(dados_gravar("fileirasui-p1.txt", "hero colpin_kit_0_0\n"
      "linha colpin_kit_0_0\t1\t1\t0\tAccount Favorites\nvisibilidade colpin_kit_0_0\n"));
  assert(dados_gravar("ocultavistos.txt", "colpin_kit_0_0\n"));
  recarregarPerfil();
  const ColFolder *pasta = cf_buscar_pasta_qualificada("kit_0_0");
  assert(pasta && pasta->extra && !strcmp(pasta->title, "Uma"));
  assert(cf_alternar(pasta));
  verificarTexto("colfixada.txt", "\t#cf2\nlegado:kit_0_0\tAccount Favorites\nkit_0_0\tUma\n");
  assert(ov_ativa(pendente) && !ov_ativa(chaveKit));
  assert(fil_tipo(pendente) == FIL_TIPO_CARTAZ && fil_oculta(pendente));
  fil_registrar(chaveKit, "Uma", "", "", -1);
  assert(fil_definir_tipo(chaveKit, FIL_TIPO_COLECAO) && ov_alternar(chaveKit));

  assert(colfileiras_receber(contaFavoritos) == 1);
  verificarTexto("colfixada.txt", "\t#cf2\nconta:kit_0_0\tAccount Favorites\nkit_0_0\tUma\n");
  assert(cf_fixada("conta:kit_0_0") && cf_fixada("kit_0_0") && !cf_precisa_migrar());
  assert(fil_tipo(chaveKit) == FIL_TIPO_COLECAO && !fil_oculta(chaveKit) && ov_ativa(chaveKit));
  assert(fil_tipo(conta) == FIL_TIPO_CARTAZ && fil_oculta(conta) && ov_ativa(conta));
  assert(!ov_ativa(pendente) && homefil_indice(pendente) < 0 && !strcmp(fil_hero_fonte(), conta));
}

static int persistirRemapeamento(void *contexto, const DadosGravacao *gravacao) {
  (void)contexto;
  return !gravacao || dados_gravar_lote(gravacao, 1);
}

static void remapPreferenciasEmCiclo(void) {
  const char *antes[] = {"colpin_kit_0_0", "colpin_kit_1_1"};
  const char *depois[] = {"colpin_kit_1_1", "colpin_kit_0_0"};
  const char *alfaAntes = antes[0], *betaAntes = antes[1];
  const char *alfaDepois = depois[0], *betaDepois = depois[1];
  fil_registrar(alfaAntes, "Uma", "", "", -1);
  fil_registrar(betaAntes, "Duas", "", "", -1);
  assert(homefil_indice(alfaAntes) >= 0 && homefil_indice(betaAntes) >= 0);
  assert(homefil_ocultar(alfaAntes));
  assert(fil_definir_tipo(alfaAntes, FIL_TIPO_COLECAO));
  assert(fil_definir_ordem(alfaAntes, FIL_ORD_ANO));
  assert(fil_definir_palco(alfaAntes, PALCO_ARTE));
  fil_ciclar_tam(homefil_indice(alfaAntes));
  assert(fil_linha_tam(homefil_indice(alfaAntes)) == FIL_TAM_GRANDE);
  fil_definir_hero_fonte(alfaAntes);
  assert(fil_definir_tipo(betaAntes, FIL_TIPO_CARTAZ));
  assert(fil_definir_ordem(betaAntes, FIL_ORD_AZ));
  assert(fil_definir_palco(betaAntes, PALCO_ATUAL));

  assert(fil_renomear_chaves(antes, depois, 2, persistirRemapeamento, NULL));
  recarregarPerfil();
  assert(homefil_indice(alfaDepois) >= 0 && homefil_indice(betaDepois) >= 0);
  assert(fil_oculta(alfaDepois) && !fil_oculta(betaDepois));
  assert(fil_linha_tipo(homefil_indice(alfaDepois)) == FIL_TIPO_COLECAO);
  assert(fil_linha_tam(homefil_indice(alfaDepois)) == FIL_TAM_GRANDE);
  assert(fil_ordem(alfaDepois) == FIL_ORD_ANO && fil_palco(alfaDepois) == PALCO_ARTE);
  assert(fil_linha_tipo(homefil_indice(betaDepois)) == FIL_TIPO_CARTAZ);
  assert(fil_linha_tam(homefil_indice(betaDepois)) == FIL_TAM_PADRAO);
  assert(fil_ordem(betaDepois) == FIL_ORD_AZ && fil_palco(betaDepois) == PALCO_ATUAL);
  assert(!strcmp(fil_hero_fonte(), alfaDepois));
  puts("homekit_app: cycle remap preserves both rows and their preferences after reload");
}

static void refixarKitLegadoSemSync(void) {
  const char *chave = "colpin_kit_0_0", *pendente = "colpin_legado:kit_0_0";
  for (int v2 = 0; v2 <= 1; v2++) {
    assert(dados_gravar(arquivo, kit));
    assert(dados_gravar("colfixada.txt", v2 ? "#cf2\nlegado:kit_0_0\tUma\n" : "kit_0_0\tUma\n"));
    char fileiras[256];
    const char *original = v2 ? pendente : chave;
    snprintf(fileiras, sizeof fileiras, "ordem 1\nhero %s\nlinha %s\t1\t3\t0\tUma\n"
        "linha last_added\t0\t0\t0\tRecentes\n", original, original);
    assert(dados_gravar("fileirasui-p1.txt", fileiras));
    assert(dados_gravar("ocultavistos.txt", v2 ? "colpin_legado:kit_0_0\n" : "colpin_kit_0_0\n"));
    recarregarPerfil();
    const ColFolder *pasta = cf_pasta(0);
    assert(pasta && pasta->extra && cf_fixada_pasta(pasta));
    assert(!cf_alternar(pasta) && !cf_fixada_pasta(pasta));
    assert(cf_alternar(pasta) && cf_fixada_pasta(pasta));
    assert(colfileiras_receber(contaFavoritos) == 1);
    assert(fil_tipo(chave) == FIL_TIPO_COLECAO && ov_ativa(chave));
    assert(!strcmp(fil_hero_fonte(), chave));
    assert(homefil_indice(chave) >= 0 && homefil_indice(chave) < homefil_indice("last_added"));
    assert(homefil_indice(pendente) < 0 && !ov_ativa(pendente));
    col_esquecer_perfil();
  }
}

static void cacheVazioNaoDecidePin(void) {
  const char *legado = "kit_0_0\tAccount Favorites\n";
  const char *chave = "colpin_conta:kit_0_0";
  assert(dados_gravar(arquivo, kitLegado));
  assert(dados_gravar("colfixada.txt", legado));
  assert(dados_gravar("fileirasui-p1.txt", "hero colpin_kit_0_0\n"
      "linha colpin_kit_0_0\t1\t3\t0\tAccount Favorites\n"));
  recarregarPerfil();
  assert(colfileiras_receber_cache("{\"collections\":[]}") == 0 && col_tem_conta());
  verificarTexto("colfixada.txt", legado);
  assert(cf_migrar_legado(-1) && cf_precisa_migrar());
  verificarTexto("colfixada.txt", legado);
  assert(colfileiras_receber_cache(contaFavoritos) == 1);
  verificarTexto("colfixada.txt", legado);
  // Dados idênticos podem ganhar autoridade sem mudar a revisão visual.
  unsigned rev = col_revisao();
  assert(colfileiras_receber(contaFavoritos) == 1 && col_revisao() == rev);
  verificarTexto("colfixada.txt", "\t#cf2\nconta:kit_0_0\tAccount Favorites\n");
  assert(!cf_precisa_migrar() && fil_tipo(chave) == FIL_TIPO_COLECAO);
  assert(!strcmp(fil_hero_fonte(), chave));
}

static void prepararKitCompatibilidade(int misto) {
  char json[8192];
  size_t uso = (size_t)snprintf(json, sizeof json,
      "[{\"id\":\"matrix\",\"title\":\"Matrix\",\"folders\":[");
  for (int i = 0; i < CF_MAX; i++) {
    char pasta[256];
    int n = snprintf(pasta, sizeof pasta,
        "{\"id\":\"p%02d\",\"title\":\"Local %02d\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":%d}]}",
        i, i, i + 101);
    assert(n > 0 && (size_t)n < sizeof pasta);
    if (i) {
      assert(uso + 1 < sizeof json);
      json[uso++] = ',';
      json[uso] = 0;
    }
    assert(uso + (size_t)n + 4 < sizeof json);
    memcpy(json + uso, pasta, (size_t)n + 1);
    uso += (size_t)n;
  }
  assert(uso + 4 < sizeof json);
  memcpy(json + uso, "]}]", 4);
  assert(homekit_aplicar_json(json) == HK_OK);
  if (misto) {
    assert(col_definir_json("[{\"id\":\"conta\",\"title\":\"Conta\",\"folders\":["
        "{\"id\":\"kit_1_0\",\"title\":\"Account Favorites\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":999}]}]}]") == 1);
  } else assert(col_definir_json("{\"collections\":[]}") == 0);
}

static int indicePinNoLeitorAnterior(const char *txt, const char *id) {
  const char *fim = txt + strlen(txt);
  size_t tamanhoId = strlen(id);
  int n = 0;
  for (const char *s = txt; s < fim && n < CF_MAX;) {
    while (s < fim && (*s == '\0' || *s == '\n' || *s == '\r')) s++;
    if (s == fim) break;
    const char *eol = memchr(s, '\n', (size_t)(fim - s));
    const char *lim = eol ? eol : fim;
    const char *nul = memchr(s, '\0', (size_t)(lim - s));
    if (nul) lim = nul;
    while (lim > s && lim[-1] == '\r') lim--;
    const char *tab = memchr(s, '\t', (size_t)(lim - s));
    size_t nId = (size_t)((tab ? tab : lim) - s);
    if (nId >= CF_ID_MAX) nId = CF_ID_MAX - 1;
    if (nId) {
      if (nId == tamanhoId && !memcmp(s, id, nId)) return n;
      n++;
    }
    s = eol ? eol + 1 : fim;
  }
  return -1;
}

static void cabecalhoNaoOcupaVaga(void) {
  prepararKitCompatibilidade(0);
  for (int i = 0; i < CF_MAX; i++) {
    ColFolder fixa = {0};
    snprintf(fixa.id, sizeof fixa.id, "kit_0_%d", i);
    snprintf(fixa.title, sizeof fixa.title, "Local %02d", i);
    fixa.extra = 1;
    assert(cf_alternar(&fixa));
  }
  assert(cf_n() == CF_MAX);
  ColFolder ultima = {0};
  snprintf(ultima.id, sizeof ultima.id, "kit_0_%d", CF_MAX - 1);
  snprintf(ultima.title, sizeof ultima.title, "Local %02d", CF_MAX - 1);
  ultima.extra = 1;
  assert(!cf_alternar(&ultima) && cf_n() == CF_MAX - 1);
  assert(cf_alternar(&ultima) && cf_n() == CF_MAX);
  char *gravado = dados_ler("colfixada.txt");
  assert(gravado && !strncmp(gravado, "\t#cf2\n", 6));
  assert(indicePinNoLeitorAnterior(gravado, ultima.id) == CF_MAX - 1);
  free(gravado);
  recarregarPerfil();
  assert(cf_n() == CF_MAX && cf_fixada(ultima.id));
}

static void cabecalhoMistoUsaFormatoSeguro(void) {
  prepararKitCompatibilidade(1);
  for (int i = 0; i < CF_MAX - 1; i++) {
    ColFolder fixa = {0};
    snprintf(fixa.id, sizeof fixa.id, "kit_0_%d", i);
    snprintf(fixa.title, sizeof fixa.title, "Local %02d", i);
    fixa.extra = 1;
    assert(cf_alternar(&fixa));
  }
  ColFolder conta = {0};
  snprintf(conta.id, sizeof conta.id, "kit_1_0");
  snprintf(conta.title, sizeof conta.title, "Account Favorites");
  assert(cf_alternar(&conta));
  assert(cf_n() == CF_MAX);
  char *gravado = dados_ler("colfixada.txt");
  assert(gravado && !strncmp(gravado, "#cf2\n", 5));
  free(gravado);
}

static const char *matrizHeaderAtual(void) {
  char *conteudo = dados_ler("colfixada.txt");
  assert(conteudo);
  static char resultado[8];
  snprintf(resultado, sizeof resultado, "%s", conteudo[0] == '\t' ? "tab" : "plain");
  free(conteudo);
  return resultado;
}

static void compat16ReimportaKitReordenado(int renomeado, int misto) {
  prepararKitCompatibilidade(misto);
  const ColFolder *locais[16] = {0}, *conta = NULL;
  int nLocais = 0;
  for (int i = 0; i < col_n(); i++) {
    const ColFolder *pasta = col_folder(i);
    if (!pasta) continue;
    if (cf_pasta_de_kit(pasta) && nLocais < 16) locais[nLocais++] = pasta;
    else if (!pasta->extra && !conta) conta = pasta;
  }
  assert(nLocais == 16);
  if (misto) assert(conta && !strcmp(conta->id, "kit_1_0"));
  int local = 0;
  for (int i = 0; i < 16; i++) {
    const ColFolder *pasta = misto && i == 7 ? conta : locais[local++];
    assert(cf_alternar(pasta));
  }
  assert(cf_n() == 16);

  char json[8192];
  size_t uso = (size_t)snprintf(json, sizeof json,
      "[{\"id\":\"matrix\",\"title\":\"Matrix\",\"folders\":[");
  for (int i = 15; i >= 0; i--) {
    char pasta[256];
    int n = snprintf(pasta, sizeof pasta,
        "{\"id\":\"p%02d\",\"title\":\"%s %02d\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":%d}]}",
        i, renomeado ? "Renamed" : "Local", i, i + 101);
    assert(n > 0 && (size_t)n < sizeof pasta);
    if (i != 15) {
      assert(uso + 1 < sizeof json);
      json[uso++] = ',';
      json[uso] = 0;
    }
    assert(uso + (size_t)n + 4 < sizeof json);
    memcpy(json + uso, pasta, (size_t)n + 1);
    uso += (size_t)n;
  }
  assert(uso + 4 < sizeof json);
  memcpy(json + uso, "]}]", 4);
  assert(homekit_aplicar_json(json) == HK_OK && cf_n() == 16);
  for (int i = 0; i < 16; i++) {
    char id[CF_ID_MAX], esperado[64], titulo[64];
    const ColFolder *pasta = cf_pasta(i);
    cf_titulo(i, titulo, sizeof titulo);
    if (misto && i == 7) {
      assert(cf_id(i, id, sizeof id) && !strcmp(id, "conta:kit_1_0"));
      assert(pasta && !pasta->extra && !strcmp(pasta->id, "kit_1_0"));
      assert(!strcmp(titulo, "Account Favorites") && !strcmp(pasta->title, titulo));
      continue;
    }
    int indiceLocal = i - (misto && i > 7 ? 1 : 0);
    snprintf(esperado, sizeof esperado, "kit_0_%d", 15 - indiceLocal);
    assert(cf_id(i, id, sizeof id) && !strcmp(id, esperado));
    assert(pasta && cf_pasta_de_kit(pasta) && !strcmp(pasta->id, esperado));
    snprintf(esperado, sizeof esperado, "%s %02d", renomeado ? "Renamed" : "Local", indiceLocal);
    assert(!strcmp(titulo, esperado) && !strcmp(pasta->title, esperado));
  }
  assert(!strcmp(matrizHeaderAtual(), misto ? "plain" : "tab"));
  recarregarPerfil();
  assert(cf_n() == 16 && !strcmp(matrizHeaderAtual(), misto ? "plain" : "tab"));
  for (int i = 0; i < 16; i++) {
    char titulo[64], esperado[64];
    const ColFolder *pasta = cf_pasta(i);
    if (misto && i == 7) {
      cf_titulo(i, titulo, sizeof titulo);
      assert(pasta && !strcmp(pasta->id, "kit_1_0") && !strcmp(titulo, "Account Favorites"));
      continue;
    }
    int indiceLocal = i - (misto && i > 7 ? 1 : 0);
    snprintf(esperado, sizeof esperado, "%s %02d", renomeado ? "Renamed" : "Local", indiceLocal);
    cf_titulo(i, titulo, sizeof titulo);
    assert(pasta && !strcmp(pasta->title, esperado) && !strcmp(titulo, esperado));
  }
}

static void compat16RecuperaKitIlegivelSemTrocarTitulo(void) {
  prepararKitCompatibilidade(0);
  for (int i = 0; i < col_n(); i++) {
    const ColFolder *pasta = col_folder(i);
    if (cf_pasta_de_kit(pasta)) assert(cf_alternar(pasta));
  }
  assert(cf_n() == 16 && !strcmp(matrizHeaderAtual(), "tab"));
  char *fixadas = dados_ler("colfixada.txt");
  assert(fixadas && fixadas[0] == '\t' && !strncmp(fixadas + 1, "#cf2\n", 5));
  assert(dados_gravar("colfixada.txt", fixadas + 1));
  free(fixadas);
  recarregarPerfil();
  assert(!strcmp(matrizHeaderAtual(), "plain"));
  assert(dados_gravar(arquivo, "[{"));
  recarregarPerfil();
  assert(!homekit_tem() && cf_n() == 16);

  char json[8192];
  size_t uso = (size_t)snprintf(json, sizeof json,
      "[{\"id\":\"replacement\",\"title\":\"Replacement\",\"folders\":[");
  for (int i = 0; i < 16; i++) {
    char pasta[256];
    int n = snprintf(pasta, sizeof pasta,
        "{\"id\":\"r%02d\",\"title\":\"Replacement %02d\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":%d}]}",
        i, i, i + 901);
    assert(n > 0 && (size_t)n < sizeof pasta);
    if (i) { assert(uso + 1 < sizeof json); json[uso++] = ','; json[uso] = 0; }
    assert(uso + (size_t)n + 4 < sizeof json);
    memcpy(json + uso, pasta, (size_t)n + 1);
    uso += (size_t)n;
  }
  assert(uso + 4 < sizeof json);
  memcpy(json + uso, "]}]", 4);
  assert(homekit_aplicar_json(json) == HK_OK && cf_n() == 16);
  char *gravado = dados_ler("colfixada.txt");
  assert(gravado);
  char *primeiroPin = strchr(gravado, '\n');
  assert(primeiroPin);
  primeiroPin++;
  char *fimPin = strchr(primeiroPin, '\n');
  assert(fimPin);
  *fimPin = 0;
  assert(!strcmp(matrizHeaderAtual(), "plain"));
  assert(!strcmp(primeiroPin, "kit_0_0\tLocal 00"));
  free(gravado);
  for (int i = 0; i < 16; i++) {
    char id[CF_ID_MAX], esperado[64];
    assert(cf_id(i, id, sizeof id));
    snprintf(esperado, sizeof esperado, "kit_0_%d", i);
    assert(!strcmp(id, esperado));
  }
  recarregarPerfil();
  assert(cf_n() == 16 && !strcmp(matrizHeaderAtual(), "plain"));
  gravado = dados_ler("colfixada.txt");
  assert(gravado && strstr(gravado, "kit_0_0\tLocal 00\n"));
  free(gravado);
}

static void migrarArranqueConta(void) {
  const char conta[] = "[" GRUPO("conta", "Conta", PASTA("kit_0_0", "Account Favorites", "2")) "]";
  const char empate[] = "[" GRUPO("conta", "Conta", PASTA("kit_0_0", "Uma", "2")) "]";
  const char *contas[] = { conta, empate, "{\"collections\":[]}" };
  const char *titulos[] = { "Account Favorites", "Uma", "Uma" };
  assert(dados_gravar(arquivo, kit));
  for (int i = 0; i < 3; i++) {
    char legado[128], esperado[128];
    snprintf(legado, sizeof legado, "kit_0_0\t%s\n", titulos[i]);
    assert(dados_gravar("colfixada.txt", legado));
    col_esquecer_perfil();
    recarregarPerfil();
    verificarTexto("colfixada.txt", legado);
    assert(cf_precisa_migrar());
    assert(cf_fixada("kit_0_0") == (i != 0));
    const ColFolder *pasta = cf_pasta(0);
    assert(i == 0 ? !pasta : pasta && pasta->extra);
    assert(colfileiras_receber(contas[i]) == (i != 2));
    const char *pin = i == 2 ? "kit_0_0" : "conta:kit_0_0";
    snprintf(esperado, sizeof esperado, "\t#cf2\n%s\t%s\n", pin, titulos[i]);
    verificarTexto("colfixada.txt", esperado);
    assert(!cf_precisa_migrar() && cf_fixada(pin));
    pasta = cf_pasta(0);
    assert(pasta && pasta->extra == (i == 2) && !strcmp(pasta->title, titulos[i]));
  }
}

static void alternarComOrfaoLegado(void) {
  const char *orfao = "\t#cf2\nlegado:kit_77_0\tIndefinida\n";
  assert(dados_gravar(arquivo, kit));
  assert(dados_gravar("colfixada.txt", "kit_77_0\tIndefinida\n"));
  recarregarPerfil();
  assert(colfileiras_receber("[" GRUPO("conta", "Conta", PASTA("comum", "Comum", "1")) "]") == 1);
  assert(cf_n() == 0 && !cf_precisa_migrar());
  assert(cf_alternar(cf_buscar_pasta_qualificada("comum")));
  verificarTexto("colfixada.txt", "\t#cf2\ncomum\tComum\n");
  assert(!cf_alternar(cf_buscar_pasta_qualificada("comum")) && cf_n() == 0);
  verificarTexto("colfixada.txt", "");
  recarregarPerfil();
  assert(cf_n() == 0 && !cf_precisa_migrar());
  assert(homekit_aplicar_json(novo) == HK_OK && cf_n() == 0);

  col_esquecer_perfil();
  assert(dados_gravar(arquivo, kit));
  assert(dados_gravar("colfixada.txt", "\t#cf2\nlegado:kit_77_0\tIndefinida\nlegado:kit_0_0\tUma\n"));
  recarregarPerfil();
  const ColFolder *provisoria = cf_buscar_pasta("kit_0_0");
  assert(provisoria && provisoria->extra && cf_fixada_pasta(provisoria));
  assert(!cf_alternar(provisoria) && cf_n() == 1 && !cf_fixada("kit_0_0"));
  verificarTexto("colfixada.txt", orfao);
}

static void mesclarFileiraPadraoMigracao(void) {
  const char *antiga = "colpin_kit_favoritos", *destino = "colpin_conta:kit_favoritos";
  assert(dados_gravar(arquivo, kit));
  for (int editada = 0; editada <= 1; editada++) {
    assert(dados_gravar("colfixada.txt", "kit_favoritos\tFavoritos\nkit_77_0\tIndefinida\n"));
    assert(dados_gravar("ocultavistos.txt", "colpin_kit_favoritos\ncolpin_conta:kit_favoritos\n"));
    assert(dados_gravar("fileirasui-p1.txt", "limite 9\nordem 1\nhero colpin_kit_favoritos\n"
        "linha colpin_kit_favoritos\t1\t1\t2\t0\tFavoritos\n"
        "linha last_added\t0\t0\t1\t0\tRecentes\n"
        "linha colpin_conta:kit_favoritos\t2\t0\t1\tFavoritos\n"
        "visibilidade colpin_kit_favoritos\nordemfileira colpin_kit_favoritos 1\npalco colpin_kit_favoritos 1\n"));
    fil_definir_perfil(2);
    fil_definir_perfil(1);
    if (editada) {
      assert(homefil_ocultar(destino));
      fil_mostrar(destino);
      assert(fil_definir_tipo(destino, FIL_TIPO_COLECAO));
      assert(fil_definir_ordem(destino, FIL_ORD_AZ));
      assert(fil_definir_palco(destino, PALCO_ARTE));
    }
    recarregarPerfil();
    int indice = homefil_indice(destino), recentes = homefil_indice("last_added");
    assert(indice >= 0 && recentes >= 0 && homefil_indice(antiga) < 0);
    assert(editada ? recentes + 1 == indice : indice + 1 == recentes);
    assert(fil_oculta(destino) == !editada);
    assert(fil_tipo(destino) == (editada ? FIL_TIPO_COLECAO : FIL_TIPO_CARTAZ));
    assert(fil_linha_tam(indice) == FIL_TAM_GRANDE);
    assert(fil_ordem(destino) == (editada ? FIL_ORD_AZ : FIL_ORD_ANO));
    assert(fil_palco(destino) == (editada ? PALCO_ARTE : PALCO_ATUAL));
    assert(!strcmp(fil_hero_fonte(), destino));
    char *fileiras = dados_ler("fileirasui-p1.txt");
    assert(fileiras && strstr(fileiras, "\nvisibilidade colpin_conta:kit_favoritos\n"));
    free(fileiras);
    verificarTexto("ocultavistos.txt", "colpin_conta:kit_favoritos\n");
  }

  assert(dados_gravar("colfixada.txt", "\t#cf2\nlegado:kit_favoritos\tLegada\nconta:kit_favoritos\tFavoritos\n"));
  assert(dados_gravar("fileirasui-p1.txt", "hero colpin_legado:kit_favoritos\n"
      "linha colpin_conta:kit_favoritos\t0\t0\t1\t0\tFavoritos\n"));
  recarregarPerfil();
  assert(cf_n() == 1 && cf_fixada("conta:kit_favoritos") && !cf_precisa_migrar());
  verificarTexto("colfixada.txt", "\t#cf2\nconta:kit_favoritos\tFavoritos\n");
  assert(!strcmp(fil_hero_fonte(), destino));
}

static void reinstalarKitCorrompidoLegado(void) {
  for (int colisao = 0; colisao <= 1; colisao++) {
    const char *legado = colisao ? "kit_0_0\tAccount Favorites\n" : "kit_0_0\tUma\n";
    col_esquecer_perfil();
    assert(dados_gravar(arquivo, "[{"));
    assert(dados_gravar("colfixada.txt", legado));
    assert(dados_gravar("ocultavistos.txt", "colpin_kit_0_0\n"));
    assert(dados_gravar("fileirasui-p1.txt", "linha colpin_kit_0_0\t1\t0\t1\t0\tSalva\n"));
    recarregarPerfil();
    assert(!homekit_tem() && cf_precisa_migrar() && !cf_pasta(0));
    verificarTexto("colfixada.txt", legado);
    assert(homekit_aplicar_json(kit) == HK_OK);
    if (colisao) {
      verificarTexto("colfixada.txt", "\t#cf2\nlegado:kit_0_0\tAccount Favorites\n");
      assert(!cf_pasta(0));
      assert(colfileiras_receber("[" GRUPO("conta", "Conta",
          PASTA("kit_0_0", "Account Favorites", "2")) "]") == 1);
    }
    const char *pin = colisao ? "conta:kit_0_0" : "kit_0_0";
    const char *chave = colisao ? "colpin_conta:kit_0_0" : "colpin_kit_0_0";
    assert(cf_n() == 1 && cf_fixada(pin) && !cf_precisa_migrar());
    assert(cf_pasta(0) && cf_pasta(0)->extra == !colisao);
    assert(fil_oculta(chave));
    verificarTexto("ocultavistos.txt", colisao ? "colpin_conta:kit_0_0\n" : "colpin_kit_0_0\n");
  }
}

static void repararContaDuplaAposRollback(void) {
  const char *anterior = "colpin_conta:conta:kit_0_0";
  const char *atual = "colpin_conta:kit_0_0";
  assert(dados_gravar(arquivo, kitLegado));
  assert(dados_gravar("colfixada.txt", "#cf2\nconta:conta:kit_0_0\tAccount Favorites\n"));
  assert(dados_gravar("fileirasui-p1.txt", "hero colpin_conta:conta:kit_0_0\n"
      "linha colpin_conta:conta:kit_0_0\t1\t3\t2\t0\tAccount Favorites\n"));
  assert(dados_gravar("ocultavistos.txt", "colpin_conta:conta:kit_0_0\n"));
  recarregarPerfil();
  assert(cf_n() == 1 && cf_fixada("conta:conta:kit_0_0"));

  // O leitor da versão anterior da #877 migra a chave já qualificada uma
  // segunda vez depois de ignorar o cabeçalho com tabulação.
  assert(colfileiras_receber(contaFavoritos) == 1);
  verificarTexto("colfixada.txt", "\t#cf2\nconta:kit_0_0\tAccount Favorites\n");
  assert(cf_n() == 1 && cf_fixada("conta:kit_0_0") && !cf_fixada("conta:conta:kit_0_0"));
  assert(fil_tipo(atual) == FIL_TIPO_COLECAO && fil_linha_tam(homefil_indice(atual)) == FIL_TAM_GRANDE);
  assert(!strcmp(fil_hero_fonte(), atual));
  assert(ov_ativa(atual) && !ov_ativa(anterior));
  verificarTexto("ocultavistos.txt", "colpin_conta:kit_0_0\n");
}

static void preservarIdLiteralComPrefixoConta(void) {
  const char *literal = "[" GRUPO("conta", "Conta", PASTA("conta:kit_0_0", "Literal", "2")) "]";
  assert(dados_gravar(arquivo, kitLegado));
  assert(dados_gravar("colfixada.txt", "#cf2\nconta:conta:kit_0_0\tLiteral\n"));
  recarregarPerfil();
  assert(colfileiras_receber(literal) == 1);
  verificarTexto("colfixada.txt", "#cf2\nconta:conta:kit_0_0\tLiteral\n");
  assert(cf_fixada("conta:conta:kit_0_0") && !cf_fixada("conta:kit_0_0"));
}

static void preservarOrigemContaComTituloAntigo(void) {
  const char *origem = "conta:conta:kit_0_0";
  const char *chaveOrigem = "colpin_conta:conta:kit_0_0";
  const char *chaveDestino = "colpin_conta:kit_0_0";
  const char *conta = "[" GRUPO("conta", "Conta",
      PASTA("conta:kit_0_0", "Renomeada", "2") ","
      PASTA("kit_0_0", "Nome antigo", "3")) "]";
  const char *fixacoes = "#cf2\nconta:conta:kit_0_0\tNome antigo\n";
  assert(colfileiras_receber(conta) == 2);
  assert(dados_gravar("colfixada.txt", fixacoes));
  assert(dados_gravar("fileirasui-p1.txt", "hero colpin_conta:conta:kit_0_0\n"
      "linha colpin_conta:conta:kit_0_0\t1\t3\t2\t0\tNome antigo\n"
      "visibilidade colpin_conta:conta:kit_0_0\n"));
  fil_definir_perfil(2);
  cf_definir_perfil(2);
  fil_definir_perfil(1);
  cf_definir_perfil(1);
  assert(cf_fixada(origem));
  assert(homekit_aplicar_json(kit) == HK_OK);
  assert(cf_fixada(origem) && !cf_fixada("conta:kit_0_0"));
  assert(homefil_indice(chaveOrigem) >= 0 && homefil_indice(chaveDestino) < 0);
  assert(fil_tipo(chaveOrigem) == FIL_TIPO_COLECAO && fil_oculta(chaveOrigem));
  assert(!strcmp(fil_hero_fonte(), chaveOrigem));
  verificarTexto("colfixada.txt", fixacoes);
}

static void cacheNaoMigraIdLiteralConta(void) {
  const char *cache = "[" GRUPO("conta", "Conta",
      PASTA("conta:kit_0_0", "Account Favorites", "2")) "]";
  const char *legado = "conta:kit_0_0\tAccount Favorites\n";
  assert(colfileiras_receber_cache(cache) == 1);
  fil_definir_perfil(2);
  cf_definir_perfil(2);
  assert(dados_gravar("colfixada.txt", legado));
  assert(dados_gravar("fileirasui-p1.txt", "hero colpin_conta:conta:kit_0_0\n"
      "linha colpin_conta:conta:kit_0_0\t1\t3\t2\t0\tAccount Favorites\n"
      "visibilidade colpin_conta:conta:kit_0_0\n"));
  fil_definir_perfil(1);
  cf_definir_perfil(1);
  assert(cf_fixada("conta:conta:kit_0_0"));
  assert(homefil_indice("colpin_conta:conta:kit_0_0") >= 0 && cf_precisa_migrar());
  assert(cf_migrar_legado(-1) && cf_precisa_migrar());
  verificarTexto("colfixada.txt", legado);
  assert(colfileiras_receber(cache) == 1);
  verificarTexto("colfixada.txt", "#cf2\nconta:conta:kit_0_0\tAccount Favorites\n");
  assert(cf_fixada("conta:conta:kit_0_0"));
}

static void removerPinOrfaoAposSyncFresco(void) {
  assert(dados_gravar(arquivo, "[{"));
  assert(dados_gravar("colfixada.txt", "kit_9_0\tRemovida\n"));
  assert(dados_gravar("fileirasui-p1.txt", "hero colpin_kit_9_0\n"
      "linha colpin_kit_9_0\t1\t3\t2\t0\tRemovida\n"));
  assert(dados_gravar("ocultavistos.txt", "colpin_kit_9_0\n"));
  recarregarPerfil();
  assert(cf_n() == 1 && cf_precisa_migrar());
  assert(homekit_aplicar_json(kit) == HK_OK);
  // Without an authoritative account response, keep the ambiguous pin pending.
  assert(cf_n() == 1 && cf_precisa_migrar());

  assert(colfileiras_receber("{\"collections\":[]}") == 0);
  assert(cf_n() == 0 && !cf_precisa_migrar());
  assert(!cf_fixada("kit_9_0") && !cf_fixada("conta:kit_9_0"));
  verificarTexto("colfixada.txt", "");
}

static void preservarPinKitRenomeadoAposCorrupcao(void) {
  const char *pinAntigo = "colpin_kit_77_0";
  const char *pinNovo = "colpin_kit_0_0";
  const char *substituto = "[" GRUPO("novo", "Novo", PASTA("renomeada", "Account Favorites", "5")) "]";
  col_esquecer_perfil();
  assert(dados_gravar(arquivo, "[{"));
  assert(dados_gravar("colfixada.txt", "kit_77_0\tAccount Favorites\n"));
  assert(dados_gravar("fileirasui-p1.txt", "hero colpin_kit_77_0\n"
      "linha colpin_kit_77_0\t1\t3\t2\t0\tAccount Favorites\n"));
  assert(dados_gravar("ocultavistos.txt", "colpin_kit_77_0\n"));
  recarregarPerfil();
  homekit_iniciar();
  assert(cf_n() == 1 && cf_precisa_migrar());
  assert(colfileiras_receber("{\"collections\":[]}")==0);

  // A fresh empty account plus a corrupt old kit must not discard a pin when
  // the replacement has a unique same-title folder under a new synthetic ID.
  assert(homekit_aplicar_json(substituto) == HK_OK);
  assert(cf_n() == 1 && cf_fixada("kit_0_0") && !cf_fixada("kit_77_0"));
  assert(cf_pasta(0) && cf_pasta(0)->extra && !strcmp(cf_pasta(0)->title, "Account Favorites"));
  verificarTexto("colfixada.txt", "\t#cf2\nkit_0_0\tAccount Favorites\n");
  assert(!strcmp(fil_hero_fonte(), pinNovo));
  assert(fil_tipo(pinNovo) == FIL_TIPO_COLECAO && fil_linha_tam(homefil_indice(pinNovo)) == FIL_TAM_GRANDE);
  assert(ov_ativa(pinNovo) && !ov_ativa(pinAntigo));
}

static void pinExatoPrevaleceSobreFallbackDeTitulo(void) {
  const char *pinExato = "colpin_kit_0_0";
  const char *substituto = "[" GRUPO("novo", "Novo", PASTA("kit_0_0", "Account Favorites", "5")) "]";
  col_esquecer_perfil();
  assert(dados_gravar(arquivo, "[{")); // old kit is unreadable
  assert(dados_gravar("colfixada.txt", "kit_77_0\tAccount Favorites\n"
      "kit_0_0\tAccount Favorites\n"));
  assert(dados_gravar("fileirasui-p1.txt", "hero colpin_kit_0_0\n"
      "linha colpin_kit_77_0\t0\t2\t1\t0\tAccount Favorites\n"
      "linha colpin_kit_0_0\t1\t3\t2\t0\tAccount Favorites\n"));
  assert(dados_gravar("ocultavistos.txt", "colpin_kit_77_0\ncolpin_kit_0_0\n"));
  recarregarPerfil();
  homekit_iniciar();
  assert(cf_n() == 2 && cf_precisa_migrar());
  assert(colfileiras_receber("{\"collections\":[]}") == 0);

  assert(homekit_aplicar_json(substituto) == HK_OK);
  assert(cf_n() == 1 && cf_fixada("kit_0_0") && !cf_fixada("kit_77_0"));
  assert(fil_tipo(pinExato) == FIL_TIPO_COLECAO);
  assert(fil_linha_tam(homefil_indice(pinExato)) == FIL_TAM_GRANDE && fil_oculta(pinExato));
  assert(!strcmp(fil_hero_fonte(), pinExato));
  assert(ov_ativa(pinExato));
  verificarTexto("colfixada.txt", "\t#cf2\nkit_0_0\tAccount Favorites\n");
}

static void recuperarPinKitComColisaoDePinConta(void) {
  const char *pinKit = "colpin_kit_0_0";
  const char *pinConta = "colpin_conta:kit_0_0";
  const char *substituto = "[" GRUPO("novo", "Novo", PASTA("kit_0_0", "Kit Favorites", "5")) "]";
  const char *conta = "[" GRUPO("conta", "Conta", PASTA("kit_0_0", "Account Folder", "2")) "]";
  col_esquecer_perfil();
  assert(dados_gravar(arquivo, "[{")); // old kit is unreadable
  assert(dados_gravar("colfixada.txt", "kit_77_0\tKit Favorites\n"
      "kit_0_0\tAccount Folder\n"));
  assert(dados_gravar("fileirasui-p1.txt", "hero colpin_kit_77_0\n"
      "linha colpin_kit_77_0\t1\t3\t2\t0\tKit Favorites\n"
      "linha colpin_kit_0_0\t0\t1\t3\t1\tAccount Folder\n"));
  assert(dados_gravar("ocultavistos.txt", "colpin_kit_77_0\ncolpin_kit_0_0\n"));
  recarregarPerfil();
  homekit_iniciar();
  assert(cf_n() == 2 && cf_precisa_migrar());
  assert(colfileiras_receber(conta) == 1);

  assert(homekit_aplicar_json(substituto) == HK_OK);
  assert(cf_n() == 2 && cf_fixada("kit_0_0") && cf_fixada("conta:kit_0_0"));
  assert(!cf_fixada("kit_77_0") && !cf_precisa_migrar());
  assert(fil_tipo(pinKit) == FIL_TIPO_COLECAO);
  assert(fil_tipo(pinConta) == FIL_TIPO_CARTAZ);
  assert(!strcmp(fil_hero_fonte(), pinKit));
  assert(ov_ativa(pinKit) && ov_ativa(pinConta));
  char *fixadas = dados_ler("colfixada.txt");
  assert(fixadas && strstr(fixadas, "conta:kit_0_0\tAccount Folder\n") &&
      strstr(fixadas, "kit_0_0\tKit Favorites\n"));
  free(fixadas);
}

static void pinExatoKitComTituloAntigoPrevaleceAoFallback(void) {
  const char *pinKit = "colpin_kit_0_0";
  const char *substituto = "[" GRUPO("novo", "Novo", PASTA("kit_0_0", "Kit Favorites", "5")) "]";
  const char *conta = "[" GRUPO("conta", "Conta", PASTA("kit_0_0", "Old Kit Title", "2")) "]";
  col_esquecer_perfil();
  assert(dados_gravar(arquivo, "[{")); // old kit is unreadable
  assert(dados_gravar("colfixada.txt", "\t#cf2\nlegado:kit_77_0\tKit Favorites\n"
      "kit_0_0\tOld Kit Title\n"));
  assert(dados_gravar("fileirasui-p1.txt", "hero colpin_kit_0_0\n"
      "linha colpin_legado:kit_77_0\t1\t3\t2\t0\tKit Favorites\n"
      "linha colpin_kit_0_0\t0\t1\t1\t1\tOld Kit Title\n"));
  recarregarPerfil();
  homekit_iniciar();
  assert(cf_n() == 2 && cf_precisa_migrar());
  assert(colfileiras_receber(conta) == 1);

  assert(homekit_aplicar_json(substituto) == HK_OK);
  assert(cf_n() == 1 && cf_fixada("kit_0_0") && !cf_fixada("conta:kit_0_0"));
  assert(!cf_fixada("kit_77_0") && !cf_precisa_migrar());
  assert(fil_tipo(pinKit) == FIL_TIPO_CARTAZ);
  assert(fil_linha_tam(homefil_indice(pinKit)) == FIL_TAM_PADRAO);
  assert(!fil_oculta(pinKit));
  assert(!strcmp(fil_hero_fonte(), pinKit));
}

static void falhaDeImportacaoNaoMovePinSalvo(void) {
  const char *pinAntigo = "colpin_kit_77_0";
  const char *pinNovo = "colpin_kit_0_0";
  const char *substituto = "[" GRUPO("novo", "Novo", PASTA("renomeada", "Account Favorites", "5")) "]";
  const char *preferencias = "hero colpin_kit_77_0\n"
      "linha colpin_kit_77_0\t1\t3\t2\t0\tAccount Favorites\n";
  col_esquecer_perfil();
  assert(dados_gravar(arquivo, "[{")); // old kit is unreadable
  assert(dados_gravar("colfixada.txt", "kit_77_0\tAccount Favorites\n"));
  assert(dados_gravar("fileirasui-p1.txt", preferencias));
  assert(dados_gravar("ocultavistos.txt", "colpin_kit_77_0\n"));
  recarregarPerfil();
  homekit_iniciar();
  assert(cf_n() == 1 && cf_precisa_migrar());
  assert(colfileiras_receber("{\"collections\":[]}") == 0);

  char temporario[600];
  assert(dados_caminho(temporario, sizeof temporario, "kit-home-p1.json.tmp"));
  assert(mkdir(temporario, 0700) == 0);
  assert(homekit_aplicar_json(substituto) == HK_ERR_SALVAR);
  assert(rmdir(temporario) == 0);

  // A failed kit commit must leave the saved identity and its preferences
  // untouched so the same recovery can be retried.
  assert(cf_n() == 1 && cf_precisa_migrar() && !cf_pasta(0));
  assert(!homekit_tem());
  verificarTexto(arquivo, "[{");
  verificarTexto("colfixada.txt", "kit_77_0\tAccount Favorites\n");
  verificarTexto("fileirasui-p1.txt", preferencias);
  verificarTexto("ocultavistos.txt", "colpin_kit_77_0\n");

  assert(homekit_aplicar_json(substituto) == HK_OK);
  assert(cf_n() == 1 && cf_fixada("kit_0_0") && !cf_fixada("kit_77_0"));
  assert(!strcmp(fil_hero_fonte(), pinNovo));
  assert(fil_tipo(pinNovo) == FIL_TIPO_COLECAO && ov_ativa(pinNovo) && !ov_ativa(pinAntigo));
}

static void fonteEditadaNaoBloqueiaPinContaOffline(void) {
  const char *cache = "[" GRUPO("conta", "Conta", PASTA("kit_0_0", "Uma", "2")) "]";
  const char *fresca = "[" GRUPO("conta", "Conta", PASTA("kit_0_0", "Uma", "3")) "]";
  assert(dados_gravar(arquivo, kitLegado));
  assert(dados_gravar("colfixada.txt", "kit_0_0\tUma\n"));
  assert(dados_gravar("ocultavistos.txt", "colpin_kit_0_0\n"));
  assert(dados_gravar("fileirasui-p1.txt", "ordem 1\nhero colpin_kit_0_0\n"
      "linha colpin_kit_0_0\t1\t3\t2\t0\tUma\n"));
  assert(colfileiras_receber_cache(cache) == 1);
  recarregarPerfil();
  assert(homekit_tem() && cf_precisa_migrar());
  assert(homekit_remover());
  assert(colfileiras_receber(fresca) == 1);
  assert(!cf_precisa_migrar() && cf_fixada("conta:kit_0_0"));
  assert(!strcmp(fil_hero_fonte(), "colpin_conta:kit_0_0"));
  assert(ov_ativa("colpin_conta:kit_0_0"));
}

static void contaRenomeadaSemKitMigraPeloId(void) {
  const char *fresca = "[" GRUPO("conta", "Conta", PASTA("kit_0_0", "Weekend", "2")) "]";
  assert(dados_gravar("colfixada.txt", "kit_0_0\tFavorites\n"));
  recarregarPerfil();
  assert(!homekit_tem() && cf_precisa_migrar());
  assert(colfileiras_receber(fresca) == 1);
  assert(!cf_precisa_migrar() && cf_fixada("conta:kit_0_0"));
  verificarTexto("colfixada.txt", "#cf2\nconta:kit_0_0\tFavorites\n");
}

static void destinoKitSalvoNaoViraOrfaoEmKitAlheio(void) {
  const char *antes =
      "[{\"title\":\"G0\",\"folders\":[" LEGADO("Zero", "10") "]},"
      "{\"title\":\"G1\",\"folders\":[" LEGADO("Um", "11") "]},"
      "{\"title\":\"G2\",\"folders\":[" LEGADO("Dois zero", "12") "," LEGADO("Dois um", "13") "," LEGADO("Uma", "1") "]}]";
  const char *movido =
      "[{\"title\":\"G0\",\"folders\":[" LEGADO("Zero", "10") "]},"
      "{\"title\":\"G2\",\"folders\":[" LEGADO("Dois zero", "12") "," LEGADO("Dois um", "13") "," LEGADO("Uma", "1") "]},"
      "{\"title\":\"G1\",\"folders\":[" LEGADO("Um", "11") "]}]";
  const char *alheio = "[" COLECAO_LEGADA(LEGADO("Alheia", "9")) "]";
  const char *cache = "[" GRUPO("conta", "Conta", PASTA("kit_2_4", "Uma", "2")) "]";
  assert(dados_gravar(arquivo, antes));
  assert(dados_gravar("colfixada.txt", "kit_2_4\tUma\n"));
  assert(dados_gravar("ocultavistos.txt", "colpin_kit_2_4\n"));
  assert(dados_gravar("fileirasui-p1.txt", "ordem 1\nhero colpin_kit_2_4\n"
      "linha colpin_kit_2_4\t1\t3\t2\t0\tUma\nlinha last_added\t0\t0\t0\t0\tRecentes\n"
      "visibilidade colpin_kit_2_4\n"));
  assert(colfileiras_receber_cache(cache) == 1);
  recarregarPerfil();
  assert(homekit_tem() && cf_precisa_migrar());
  assert(homekit_aplicar_json(movido) == HK_OK);
  assert(cf_precisa_migrar() && ov_ativa("colpin_legado:kit_2_4"));
  assert(dados_gravar(arquivo, "[{"));
  recarregarPerfil();
  assert(!homekit_tem());
  assert(colfileiras_receber("{\"collections\":[]}") == 0);
  assert(homekit_aplicar_json(alheio) == HK_OK);
  assert(cf_precisa_migrar() && ov_ativa("colpin_legado:kit_2_4"));
  char *fixadas = dados_ler("colfixada.txt");
  assert(fixadas && strstr(fixadas, "legado:kit_2_4\tUma\n"));
  free(fixadas);
}

static void tituloCompartilhadoComDestinoIncertoNaoMesclaPins(void) {
  const char *alheio =
      "[{\"title\":\"Alheio\",\"folders\":[" LEGADO("Outra", "9") "]}]";
  const char *substituto = "[" GRUPO("novo", "Novo", PASTA("renomeada", "Favorites", "5")) "]";
  col_esquecer_perfil();
  assert(dados_gravar(arquivo, "[{"));
  assert(dados_gravar("colfixada.txt", "kit_1_1\tFavorites\nkit_2_2\tFavorites\n"));
  assert(dados_gravar("fileirasui-p1.txt", "hero colpin_kit_1_1\n"
      "linha colpin_kit_1_1\t1\t3\t2\t0\tFavorites\n"
      "linha colpin_kit_2_2\t0\t2\t1\t0\tFavorites\n"));
  assert(dados_gravar("ocultavistos.txt", "colpin_kit_1_1\ncolpin_kit_2_2\n"));
  recarregarPerfil();
  assert(cf_n() == 2 && cf_precisa_migrar());
  assert(colfileiras_receber("{\"collections\":[]}") == 0);
  assert(homekit_aplicar_json(alheio) == HK_OK);
  assert(cf_n() == 2 && cf_precisa_migrar());
  char *fixadas = dados_ler("colfixada.txt");
  assert(fixadas && strstr(fixadas, "#kit:-?"));
  free(fixadas);

  assert(dados_gravar(arquivo, "[{"));
  assert(homekit_aplicar_json(substituto) == HK_OK);
  assert(cf_n() == 2 && cf_precisa_migrar());
  assert(!cf_fixada("kit_0_0"));
  assert(ov_ativa("colpin_legado:kit_1_1") && ov_ativa("colpin_legado:kit_2_2"));
  verificarTexto("colfixada.txt", "#cf2\n\t#kit:-?\nlegado:kit_1_1\tFavorites\n"
      "\t#kit:-?\nlegado:kit_2_2\tFavorites\n");
  verificarTexto("ocultavistos.txt", "colpin_legado:kit_1_1\ncolpin_legado:kit_2_2\n");
  recarregarPerfil();
  assert(cf_n() == 2 && cf_precisa_migrar());
  assert(ov_ativa("colpin_legado:kit_1_1") && ov_ativa("colpin_legado:kit_2_2"));
}

static void tituloCompartilhadoNaoMesclaPinsNaRecuperacao(void) {
  const char *substituto = "[" GRUPO("novo", "Novo", PASTA("renomeada", "Favorites", "5")) "]";
  col_esquecer_perfil();
  assert(dados_gravar(arquivo, "[{"));
  assert(dados_gravar("colfixada.txt", "kit_1_1\tFavorites\nkit_2_2\tFavorites\n"));
  assert(dados_gravar("fileirasui-p1.txt", "hero colpin_kit_1_1\n"
      "linha colpin_kit_1_1\t1\t3\t2\t0\tFavorites\n"
      "linha colpin_kit_2_2\t0\t2\t1\t0\tFavorites\n"));
  assert(dados_gravar("ocultavistos.txt", "colpin_kit_1_1\ncolpin_kit_2_2\n"));
  recarregarPerfil();
  assert(cf_n() == 2 && cf_precisa_migrar());
  assert(colfileiras_receber("{\"collections\":[]}") == 0);
  assert(homekit_aplicar_json(substituto) == HK_OK);
  assert(cf_n() == 2 && cf_precisa_migrar());
  assert(!cf_fixada("kit_0_0"));
  assert(ov_ativa("colpin_legado:kit_1_1") && ov_ativa("colpin_legado:kit_2_2"));
}

static void preservarPinContaAposPodaAddon(void) {
  static const char contaAddon[] =
      "{\"collections\":[{\"id\":\"conta\",\"title\":\"Conta\",\"folders\":["
      "{\"id\":\"kit_0_0\",\"title\":\"Account Favorites\",\"sources\":["
      "{\"addonId\":\"addon.removed\",\"addonBaseUrl\":\"https://removed.example\","
      "\"type\":\"movie\",\"catalogId\":\"favorites\"}]}]}]}";
  const char *idsAusentes[] = { "addon.present" };
  const char *basesAusentes[] = { "https://present.example" };
  const char *idsReinstalados[] = { "addon.removed" };
  const char *basesReinstalados[] = { "https://removed.example" };
  col_esquecer_perfil();
  assert(dados_gravar("colfixada.txt", "kit_0_0\tAccount Favorites\n"));
  recarregarPerfil();
  assert(cf_n() == 1 && cf_precisa_migrar());
  // A complete add-on list proves this source was pruned from the fresh reply.
  assert(fil_podar_catalogos(idsAusentes, basesAusentes, 1, 1) == 0);
  assert(colfileiras_receber(contaAddon) == 1 && col_n() == 0);
  assert(cf_n() == 1 && cf_fixada("conta:kit_0_0") && !cf_precisa_migrar());
  verificarTexto("colfixada.txt", "\t#cf2\nconta:kit_0_0\tAccount Favorites\n");

  // Reinstalling the add-on restores the folder under the same pinned identity.
  assert(fil_podar_catalogos(idsReinstalados, basesReinstalados, 1, 1) == 0);
  assert(colfileiras_receber(contaAddon) == 1 && col_n() == 1);
  assert(cf_fixada("conta:kit_0_0") && cf_pasta(0) && !cf_pasta(0)->extra);
}

static void preservarPinsComChavesDeRollbackSobrepostas(void) {
  const char *conta = "[" GRUPO("conta", "Conta",
      PASTA("kit_0_0", "Account Favorites", "2") ","
      PASTA("conta:kit_0_0", "Literal account", "3")) "]";
  const char *pinConta = "conta:kit_0_0";
  const char *pinLiteral = "conta:conta:kit_0_0";
  const char *chaveConta = "colpin_conta:kit_0_0";
  const char *chaveLiteral = "colpin_conta:conta:kit_0_0";
  dados_iniciar(NULL);
  fil_definir_perfil(2);
  cf_definir_perfil(2);
  assert(dados_gravar("colfixada.txt", "\t#cf2\n"
      "legado:conta:kit_0_0\tLiteral account\n"
      "conta:conta:kit_0_0\tAccount Favorites\n"));
  assert(dados_gravar("fileirasui-p1.txt", "hero colpin_conta:conta:kit_0_0\n"
      "linha colpin_conta:conta:kit_0_0\t1\t3\t2\t0\tAccount Favorites\n"
      "linha colpin_legado:conta:kit_0_0\t0\t2\t0\t0\tLiteral account\n"));
  assert(dados_gravar("ocultavistos.txt", "colpin_conta:conta:kit_0_0\n"
      "colpin_legado:conta:kit_0_0\n"));
  fil_definir_perfil(1);
  cf_definir_perfil(1);
  assert(cf_n() == 2);
  assert(cf_precisa_migrar());
  assert(colfileiras_receber(conta) == 2);

  // The literal account ID starts with "conta:" and occupies the old key
  // targeted by the rollback repair for the other folder. Both pins must move
  // as one mapping, preserving their distinct identities and preferences.
  assert(cf_n() == 2 && cf_fixada(pinConta) && cf_fixada(pinLiteral));
  assert(cf_pasta(0) && cf_pasta(1));
  assert(!strcmp(cf_pasta(0)->title, "Literal account") ||
         !strcmp(cf_pasta(1)->title, "Literal account"));
  assert(!strcmp(fil_hero_fonte(), chaveConta));
  assert(fil_tipo(chaveConta) == FIL_TIPO_COLECAO);
  assert(fil_tipo(chaveLiteral) == FIL_TIPO_DESTAQUE);
  assert(homefil_indice(chaveConta) >= 0 && homefil_indice(chaveLiteral) >= 0);
  assert(homefil_indice(chaveConta) < homefil_indice(chaveLiteral));
  assert(ov_ativa(chaveConta) && ov_ativa(chaveLiteral));
  verificarTexto("colfixada.txt", "\t#cf2\nconta:conta:kit_0_0\tLiteral account\n"
      "conta:kit_0_0\tAccount Favorites\n");
}

static void migrarComFalha(void) {
  char tmp[600];
  prepararFixacoesLegadas();
  assert(ov_ativa("colpin_kit_0_0"));
  assert(dados_caminho(tmp, sizeof tmp, "ocultavistos.txt.kit-bak"));
  assert(mkdir(tmp, 0700) == 0);
  recarregarPerfil();
  verificarPastasLegadasDaConta();
  assert(fil_oculta("colpin_kit_favoritos") && !fil_oculta("colpin_conta:kit_favoritos"));
  assert(ov_ativa("colpin_kit_0_0") && !ov_ativa("colpin_conta:kit_0_0"));
  verificarTexto("colfixada.txt", fixacoesLegadas);
  verificarTexto("fileirasui-p1.txt", fileirasLegadas);
  verificarTexto("ocultavistos.txt", vistosLegados);
  assert(rmdir(tmp) == 0);
  // O primeiro gesto deve migrar e desafixar a entrada existente.
  assert(!cf_alternar(cf_pasta(2)) && cf_n() == 3);
  verificarFileirasMigradas();
}

static pid_t pausarImportacao(void) {
  pid_t filho = fork();
  assert(filho >= 0);
  if (!filho) {
    alarm(5);
    interromperEm = DIARIO_PUBLICADO;
    _exit(homekit_aplicar_json(novo));
  }
  int status;
  assert(waitpid(filho, &status, WUNTRACED) == filho);
  assert(WIFSTOPPED(status) && WSTOPSIG(status) == SIGSTOP);
  return filho;
}

static void arquivosIndependentes(void) {
  prepararGravacao();
  static const char *nomes[] = { "progresso.txt", "salvos.txt", "perfil.txt" };
  static const char uuid[] = "c0a57211-ee86-4870-b962-55849f2499d9";
  assert(dados_gravar("cliente.txt", uuid));
  for (int i = 0; i < 3; i++) assert(dados_gravar(nomes[i], "antes"));
  const DadosGravacao lote[] = { { "progresso.txt", "substituto" }, { "kit-home-extra.txt", "extra" } };
  assert(!dados_gravar_lote(lote, 1) && !dados_gravar_lote(lote, 2));
  pid_t dono = pausarImportacao();
  pid_t concorrente = fork();
  assert(concorrente >= 0);
  if (!concorrente) {
    alarm(3);
    for (int i = 0; i < 3; i++) {
      char *txt = dados_ler(nomes[i]);
      assert(txt && !strcmp(txt, "antes"));
      free(txt);
      assert(dados_gravar(nomes[i], "depois"));
    }
    assert(!strcmp(dados_cliente_id(), uuid));
    _exit(0);
  }
  int status;
  assert(waitpid(concorrente, &status, 0) == concorrente);
  assert(kill(dono, SIGCONT) == 0);
  esperarInterrupcao(dono, HK_OK);
  assert(WIFEXITED(status) && WEXITSTATUS(status) == 0);
  for (int i = 0; i < 3; i++) {
    char *txt = dados_ler(nomes[i]);
    assert(txt && !strcmp(txt, "depois"));
    free(txt);
  }
  char *txt = dados_ler("cliente.txt");
  assert(txt && !strcmp(txt, uuid));
  free(txt);
}

static void *pausarLoteNaThread(void *ignorado) {
  (void)ignorado;
  assert(homekit_aplicar_json(novo) == HK_OK);
  return NULL;
}

static void *gravarELerAvulsos(void *ignorado) {
  (void)ignorado;
  static const char *nomes[] = { "progresso.txt", "salvos.txt", "perfil.txt", "cliente.txt" };
  for (size_t i = 0; i < sizeof nomes / sizeof nomes[0]; i++) {
    assert(dados_gravar(nomes[i], nomes[i]));
    char *txt = dados_ler(nomes[i]);
    assert(txt && !strcmp(txt, nomes[i]));
    free(txt);
  }
  pthread_mutex_lock(&trava);
  avulsosProntos = 1;
  pthread_cond_broadcast(&sinal);
  pthread_mutex_unlock(&trava);
  return NULL;
}

static void arquivosIndependentesNaThread(void) {
  prepararGravacao();
  interromperEm = PAUSAR_THREAD_LOTE;
  pthread_t lote, avulsos;
  assert(pthread_create(&lote, NULL, pausarLoteNaThread, NULL) == 0);
  pthread_mutex_lock(&trava);
  while (!lotePausado) pthread_cond_wait(&sinal, &trava);
  struct timespec prazo;
  assert(clock_gettime(CLOCK_REALTIME, &prazo) == 0);
  prazo.tv_nsec += 200000000L;
  if (prazo.tv_nsec >= 1000000000L) {
    prazo.tv_nsec -= 1000000000L;
    prazo.tv_sec++;
  }
  assert(pthread_create(&avulsos, NULL, gravarELerAvulsos, NULL) == 0);
  int rc = 0;
  while (!avulsosProntos && rc == 0) rc = pthread_cond_timedwait(&sinal, &trava, &prazo);
  int concluiuDuranteLote = rc == 0 && avulsosProntos;
  retomarLote = 1;
  pthread_cond_broadcast(&sinal);
  pthread_mutex_unlock(&trava);
  assert(pthread_join(lote, NULL) == 0 && pthread_join(avulsos, NULL) == 0);
  assert(concluiuDuranteLote);
}

static pid_t pausarProgresso(void) {
  pid_t primeiro = fork();
  assert(primeiro >= 0);
  if (!primeiro) {
    interromperEm = ANTES_DE_ESCREVER;
    _exit(!dados_gravar("progresso.txt", "AA"));
  }
  int status;
  assert(waitpid(primeiro, &status, WUNTRACED) == primeiro);
  assert(WIFSTOPPED(status) && WSTOPSIG(status) == SIGSTOP);
  return primeiro;
}

static int contarTemporariosProgresso(void) {
  DIR *pasta = opendir(dados_dir());
  assert(pasta);
  int n = 0;
  struct dirent *item;
  while ((item = readdir(pasta)))
    if (!strncmp(item->d_name, "progresso.txt.tmp.", sizeof "progresso.txt.tmp." - 1)) n++;
  assert(closedir(pasta) == 0);
  return n;
}

static void gravarComFalhaDeTrava(int erro, int esperado) {
  erroTravaTemporario = erro;
  int gravou = dados_gravar("progresso.txt", "AA");
  erroTravaTemporario = 0;
  assert(contarTemporariosProgresso() == 0);
  assert(gravou == esperado);
  char *progresso = dados_ler("progresso.txt");
  assert(esperado ? progresso && !strcmp(progresso, "AA") : !progresso);
  free(progresso);
}

static void progressoConcorrente(void) {
  const char *nome = "progresso.txt";
  simularColisao = 1;
  pid_t primeiro = pausarProgresso();
  dados_iniciar(NULL);
  assert(contarTemporariosProgresso() == 1);
  pid_t segundo = fork();
  assert(segundo >= 0);
  if (!segundo) {
    int ok = dados_gravar(nome, "BBBBBB");
    _exit(!ok ? 1 : chamadasEntropia == 2 ? 0 : 2);
  }
  int status;
  assert(waitpid(segundo, &status, 0) == segundo);
  int segundoGravou = WIFEXITED(status) && WEXITSTATUS(status) == 0;
  char *antesDeRetomar = dados_ler(nome);
  int ativos = contarTemporariosProgresso();

  // O segundo publica enquanto o primeiro ainda tem o temporario aberto.
  assert(kill(primeiro, SIGCONT) == 0);
  assert(waitpid(primeiro, &status, 0) == primeiro);
  char *final = dados_ler(nome);
  if (!final || strcmp(final, "AA"))
    fprintf(stderr, "progresso apos as duas gravacoes: %s\n", final ? final : "(ausente)");
  assert(final && !strcmp(final, "AA"));
  assert(ativos == 1 && segundoGravou && antesDeRetomar && !strcmp(antesDeRetomar, "BBBBBB"));
  assert(WIFEXITED(status) && WEXITSTATUS(status) == 0);
  free(antesDeRetomar);
  free(final);
}

static void limparTemporarioOrfao(int reiniciar) {
  pid_t filho = pausarProgresso();
  assert(contarTemporariosProgresso() == 1);
  assert(kill(filho, SIGKILL) == 0);
  int status;
  assert(waitpid(filho, &status, 0) == filho && WIFSIGNALED(status) && WTERMSIG(status) == SIGKILL);
  assert(contarTemporariosProgresso() == 1);
  if (reiniciar) dados_iniciar(NULL);
  else assert(dados_gravar("progresso.txt", "novo"));
  assert(contarTemporariosProgresso() == 0);
}

static void addonNovoAposFlush(void) {
  const char *id = "org.novo", *base = "https://novo.example";
  fil_registrar("org.novo_movie_a", "Novo", "Novo", "movie", -1);
  assert(fil_addon_novo(id, base) == 1);
  fil_gravar_registro();
  char *registro = dados_ler("fileirasui-p1.txt");
  assert(registro && strstr(registro, "org.novo_movie_a"));
  free(registro);
  assert(fil_addon_novo(id, base) == 1);
  fil_registrar("last_added", "Recentes", "", "", -1);
  assert(homefil_ocultar("last_added"));
  assert(fil_addon_novo(id, base) == 1);
  fil_definir_perfil(2);
  fil_definir_perfil(1);
  assert(fil_addon_novo(id, base) == 0);
}

static void manterCatalogoGravadoAoRemoverColecao(void) {
  const char *id = "org.novo", *base = "https://novo.example", *chave = "org.novo_movie_a";
  fil_registrar("continue_watching", "Continuar", "", "", -1);
  fil_registrar("last_added", "Recentes", "", "", -1);
  assert(homefil_mover("last_added", -1));
  assert(colfileiras_receber("{\"collections\":[{\"id\":\"conta\",\"title\":\"Conta\","
                             "\"folders\":[{\"id\":\"pasta\",\"title\":\"Pasta\",\"sources\":["
                             "{\"addonId\":\"org.novo\",\"type\":\"movie\",\"catalogId\":\"a\"}]}]}]}") == 1);
  fil_registrar(chave, "Novo", "Novo", "movie", 1);
  colfileiras_sincronizar();
  assert(fil_escolhida(chave) < 0 && !fil_oculta(chave));
  fil_gravar_registro();
  assert(fil_addon_novo(id, base) == 1);
  assert(colfileiras_receber("{\"collections\":[]}") == 0);
  colfileiras_sincronizar();
  assert(!fil_oculta(chave) && fil_escolhida(chave) >= 0);
  assert(fil_addon_novo(id, base) == 1);
  assert(homefil_ocultar("last_added"));
  assert(!fil_oculta(chave) && fil_escolhida(chave) >= 0);
  assert(fil_addon_novo(id, base) == 1);
}

static void clienteIlegivel(void) {
  char caminho[600], alvo[600];
  assert(dados_caminho(caminho, sizeof caminho, "cliente.txt"));
  assert(dados_caminho(alvo, sizeof alvo, "ilegivel"));
  assert(mkdir(alvo, 0700) == 0);
  assert(symlink(alvo, caminho) == 0);
  DadosLerEstado estado;
  assert(!dados_ler_estado("cliente.txt", &estado) && estado == DADOS_LER_ERRO);
  assert(strlen(dados_cliente_id()) == 36);
  struct stat st;
  assert(lstat(caminho, &st) == 0 && S_ISLNK(st.st_mode));
}

static void removerSobContencao(void) {
  prepararRemocao();
  pid_t dono = pausarImportacao();
  unsigned fil = fil_revisao(), cf = cf_revisao(), col = col_revisao();
  assert(homekit_remover() == 0);
  assert(kill(dono, SIGKILL) == 0);
  int status;
  assert(waitpid(dono, &status, 0) == dono && WIFSIGNALED(status));
  assert(fil_revisao() == fil && cf_revisao() == cf && col_revisao() == col);
  verificarRemocao(0);
  recarregarPerfil();
  verificarRemocao(0);
}

static void alterarCacheAntigo(int reimportar, int refixar) {
  prepararGravacao();
  const char *alfaAntes = "collection_kit_home_0", *alfaDepois = "collection_kit_home_1";
  fil_definir_hero_fonte(alfaAntes);
  if (refixar) {
    assert(cf_alternar(&outro));
    fil_registrar("colpin_outro", "Outro", "", "", -1);
    assert(homefil_ocultar("colpin_outro"));
    assert(!cf_alternar(&outro));
  }
  fil_registrar("last_added", "Recentes", "", "", -1);
  fil_registrar("colpin_kit_2_2", "Pasta antiga", "", "", -1);
  pid_t filho = fork();
  assert(filho >= 0);
  if (!filho) _exit(homekit_aplicar_json(novo));
  esperarInterrupcao(filho, HK_OK);
  if (reimportar) assert(homekit_aplicar_json(kit) == HK_OK);
  else {
    assert(cf_alternar(&outro));
    if (refixar) {
      assert(!fil_oculta("colpin_outro"));
      assert(fil_oculta(alfaDepois) && !fil_oculta(alfaAntes));
    }
    assert(homefil_ocultar("last_added"));
  }
  recarregarPerfil();
  verificarGravacao(reimportar);
  assert(!strcmp(fil_hero_fonte(), reimportar ? alfaAntes : alfaDepois));
  assert(homefil_indice("colpin_kit_2_2") < 0);
  if (!reimportar) assert(cf_fixada(outro.id) && fil_oculta("last_added"));
}

static void gravarBytes(const char *nome, const char *bytes, size_t n) {
  char caminho[600];
  assert(dados_caminho(caminho, sizeof caminho, nome));
  FILE *f = fopen(caminho, "wb");
  assert(f && fwrite(bytes, 1, n, f) == n && fclose(f) == 0);
}

static void limparTemporarioLegado(int reiniciar) {
  const char *orfao = "progresso.txt.tmp.69.0";
  const char *ativo = "progresso.txt.tmp.69.1";
  const char *farol = "farol-sinal-p1.txt.tmp.0";
  const char *semPrefixo = ".tmp.69.0";
  const char *outroNome = "progresso.txt.outro.tmp.69.0";
  char caminho[600];
  assert(dados_caminho(caminho, sizeof caminho, ativo));
  gravarBytes(orfao, "orfao", sizeof "orfao" - 1);
  gravarBytes(farol, "farol", sizeof "farol" - 1);
  gravarBytes(semPrefixo, "sem prefixo", sizeof "sem prefixo" - 1);
  gravarBytes(outroNome, "outro", sizeof "outro" - 1);

  pid_t filho = fork();
  assert(filho >= 0);
  if (!filho) {
    int fd = open(caminho, O_CREAT | O_EXCL | O_RDWR, 0600);
    struct flock regiao = { .l_type = F_WRLCK, .l_whence = SEEK_SET };
    if (fd < 0 || fcntl(fd, F_SETLK, &regiao) != 0) _exit(1);
    raise(SIGSTOP);
    _exit(close(fd) != 0);
  }
  int status;
  assert(waitpid(filho, &status, WUNTRACED) == filho);
  assert(WIFSTOPPED(status) && WSTOPSIG(status) == SIGSTOP);
  if (reiniciar) dados_iniciar(NULL);
  else assert(dados_gravar("progresso.txt", "novo"));
  assert(kill(filho, SIGCONT) == 0);
  esperarInterrupcao(filho, 0);

  assert(!existeNoPerfil(orfao));
  assert(existeNoPerfil(ativo) && existeNoPerfil(semPrefixo));
  assert(existeNoPerfil(outroNome) == !reiniciar);
  char *sinalFarol = dados_ler(farol);
  assert(sinalFarol && !strcmp(sinalFarol, "farol"));
  free(sinalFarol);
}

static void lerAposNul(void) {
  static const char filas[] = "linha last_added\t1\t0\t0\t0\tRecentes\n"
      "\0\r\n\0linha collection_kit_home_0\t1\t0\t0\t0\tAlfa\n";
  static const char fixas[] = "comum\tComum\n\0\r\n\0kit_0_0\tUma\n";
  static const char vistos[] = "antes\n\0\r\n\0depois\n";
  assert(homekit_aplicar_json(kit) == HK_OK);
  gravarBytes("fileirasui-p1.txt", filas, sizeof filas - 1);
  gravarBytes("colfixada.txt", fixas, sizeof fixas - 1);
  gravarBytes("ocultavistos.txt", vistos, sizeof vistos - 1);
  recarregarPerfil();
  assert(fil_oculta("last_added") && fil_oculta("collection_kit_home_0"));
  assert(cf_fixada(comum.id) && cf_fixada("kit_0_0"));
  assert(ov_ativa("antes") && ov_ativa("depois"));
  fil_registrar("episodios", "Episódios", "", "", -1);
  assert(homefil_ocultar("episodios"));
  assert(cf_alternar(&outro) && ov_alternar("ultima"));
  recarregarPerfil();
  assert(fil_oculta("collection_kit_home_0") && fil_oculta("episodios"));
  assert(cf_fixada("kit_0_0") && cf_fixada(outro.id));
  char *txt = dados_ler("ocultavistos.txt");
  assert(txt && !strcmp(txt, "antes\ndepois\nultima\n"));
  free(txt);
}

static void reimportarKitCorrompido(void) {
  prepararGravacao();
  assert(dados_gravar(arquivo, "[{"));
  recarregarPerfil();
  assert(!homekit_tem());
  assert(homekit_aplicar_json(kit) == HK_OK);
  verificarGravacao(1);
}

static void ocultarVistosReordenaKit(void) {
  const char *antes = "[" GRUPO("a", "Alfa", PASTA("p1", "Uma", "1") "," PASTA("p2", "Duas", "2")) "]";
  const char *depois = "[" GRUPO("a", "Alfa", PASTA("p2", "Duas", "2") "," PASTA("p1", "Uma", "1")) "]";
  assert(homekit_aplicar_json(antes) == HK_OK);
  assert(ov_alternar("colpin_kit_0_0") && ov_ativa("colpin_kit_0_0"));
  assert(ov_alternar("colpin_kit_0_1") && ov_ativa("colpin_kit_0_1"));
  assert(homekit_aplicar_json(depois) == HK_OK);
  recarregarPerfil();
  assert(ov_ativa("colpin_kit_0_0") && ov_ativa("colpin_kit_0_1"));
  puts("homekit_app: reordenar pastas preserva ocultar vistos");
}

static void ocultarVistosSeguePinPendenteReordenado(void) {
  const char *antes =
      "[{\"title\":\"Alfa\",\"folders\":[" LEGADO("Movies", "1") "," LEGADO("Series", "2") "]}]";
  const char *depois =
      "[{\"title\":\"Alfa\",\"folders\":[" LEGADO("Series", "2") "," LEGADO("Movies", "1") "]}]";
  assert(dados_gravar(arquivo, antes));
  assert(dados_gravar("colfixada.txt", "kit_0_0\tMovies\n"));
  assert(dados_gravar("ocultavistos.txt", "colpin_kit_0_0\n"));
  recarregarPerfil();
  assert(homekit_tem() && cf_precisa_migrar());
  assert(!ov_ativa("colpin_legado:kit_0_0") && ov_ativa("colpin_kit_0_0"));
  const ColFolder *series = cf_buscar_pasta_qualificada("kit_0_1");
  assert(series && series->extra && !strcmp(series->title, "Series"));
  assert(cf_alternar(series));
  verificarTexto("colfixada.txt", "\t#cf2\nlegado:kit_0_0\tMovies\nkit_0_1\tSeries\n");
  assert(ov_ativa("colpin_legado:kit_0_0") && !ov_ativa("colpin_kit_0_0"));

  assert(homekit_aplicar_json(depois) == HK_OK);
  assert(!cf_precisa_migrar() && cf_fixada("kit_0_0") && cf_fixada("kit_0_1"));
  assert(ov_ativa("colpin_kit_0_1"));
  assert(!ov_ativa("colpin_kit_0_0") && !ov_ativa("colpin_legado:kit_0_0"));
  verificarTexto("ocultavistos.txt", "colpin_kit_0_1\n");
  recarregarPerfil();
  assert(ov_ativa("colpin_kit_0_1"));
  assert(!ov_ativa("colpin_kit_0_0") && !ov_ativa("colpin_legado:kit_0_0"));
  verificarTexto("ocultavistos.txt", "colpin_kit_0_1\n");
  puts("homekit_app: ocultar vistos acompanha pin pendente reordenado");
}

static void ocultarVistosPinPendenteSomeComKitRemovido(void) {
  const char *antes =
      "[{\"title\":\"Alfa\",\"folders\":[" LEGADO("Movies", "1") "," LEGADO("Series", "2") "]}]";
  assert(dados_gravar(arquivo, antes));
  assert(dados_gravar("colfixada.txt", "kit_0_0\tMovies\n"));
  assert(dados_gravar("ocultavistos.txt", "colpin_kit_0_0\n"));
  recarregarPerfil();
  assert(homekit_tem() && cf_precisa_migrar());
  const ColFolder *series = cf_buscar_pasta_qualificada("kit_0_1");
  assert(series && series->extra && !strcmp(series->title, "Series"));
  assert(cf_alternar(series));
  assert(ov_ativa("colpin_legado:kit_0_0") && !ov_ativa("colpin_kit_0_0"));

  assert(homekit_remover());
  assert(!ov_ativa("colpin_kit_0_0") && !ov_ativa("colpin_legado:kit_0_0"));
  verificarTexto("ocultavistos.txt", "");
  recarregarPerfil();
  assert(!ov_ativa("colpin_kit_0_0") && !ov_ativa("colpin_legado:kit_0_0"));
  verificarTexto("ocultavistos.txt", "");
  puts("homekit_app: ocultar vistos de pin removido nao sobra na posicao antiga");
}

static void ocultarComGravacaoBloqueada(int vistos) {
  prepararGravacao();
  assert(ov_alternar("antes"));
  fil_registrar("last_added", "Recentes", "", "", -1);
  const char *nome = vistos ? "ocultavistos.txt" : "fileirasui-p1.txt";
  char *antes = dados_ler(nome), bloqueio[600], reserva[600];
  assert(antes);
  if (vistos) {
    assert(dados_caminho(bloqueio, sizeof bloqueio, nome));
    assert(dados_caminho(reserva, sizeof reserva, "ocultavistos-anterior.txt"));
    assert(rename(bloqueio, reserva) == 0);
  } else assert(dados_caminho(bloqueio, sizeof bloqueio, "fileirasui-p1.txt.tmp"));
  assert(mkdir(bloqueio, 0700) == 0);
  unsigned rev = vistos ? ov_revisao() : fil_revisao();
  if (vistos) {
    assert(!ov_alternar("durante") && !ov_ativa("durante"));
    assert(ov_alternar("antes") && ov_ativa("antes"));
  } else assert(!homefil_ocultar("last_added") && !fil_oculta("last_added"));
  assert((vistos ? ov_revisao() : fil_revisao()) == rev);
  assert(rmdir(bloqueio) == 0);
  if (vistos) assert(rename(reserva, bloqueio) == 0);
  char *depois = dados_ler(nome);
  assert(depois && !strcmp(antes, depois));
  free(antes);
  free(depois);
}

static void verificarQuatroPastas(void) {
  assert(col_n() == COL_EXTRA_MAX);
  assert(col_folder(44)->sources[0].traktLista == 1);
  assert(col_folder(45)->sources[0].traktLista == 2);
  assert(col_folder(46)->sources[0].traktLista == 3);
  assert(col_folder(47)->sources[0].traktLista == 4);
}

static void capacidade(void) {
  static ColFolder outras[44];
  for (int i = 0; i < 44; i++) snprintf(outras[i].id, sizeof outras[i].id, "extra_%d", i);
  assert(col_extra_definir_grupo("externas", outras, 44) == 44);
  assert(homekit_aplicar_json("[" ALFA ","
      GRUPO("b", "Beta", PASTA("p2", "Duas", "2") "," PASTA("p3", "Tres", "3") "," PASTA("p4", "Quatro", "4")) "]") == HK_OK);
  assert(homekit_aplicar_json("["
      GRUPO("a", "Alfa", PASTA("p1", "Uma", "1") "," PASTA("p2", "Duas", "2") "," PASTA("p3", "Tres", "3")) ","
      GRUPO("b", "Beta", PASTA("p4", "Quatro", "4")) "]") == HK_OK);
  verificarQuatroPastas();
  assert(homekit_aplicar_json("["
      GRUPO("a", "Alfa", PASTA("p1", "Uma", "1") "," PASTA("p2", "Duas", "2") "," PASTA("p3", "Tres", "3")) ","
      GRUPO("b", "Beta", PASTA("p4", "Quatro", "4") "," PASTA("p5", "Cinco", "5")) "]") != HK_OK);
  verificarQuatroPastas();
  homekit_iniciar();
  verificarQuatroPastas();
  puts("homekit_app: reimportacao usa todas as vagas e recusa kit que nao cabe");
}

static atomic_int consultar;

static void *consultarFixadas(void *arg) {
  ColFolder copia;
  ColSource fontes[COL_SOURCE_MAX];
  (void)arg;
  assert(cf_fixada("kit_0_0"));
  atomic_store(&consultar, 1);
  while (atomic_load(&consultar) == 1) {
    for (int j = 0, n = cf_n(); j < n; j++) {
      char pinId[CF_ID_MAX];
      const char *id;
      int ehKit;
      if (!cf_id(j, pinId, sizeof pinId)) continue;
      cf_decodificar_pin_id(pinId, &id, &ehKit);
      if (!col_copiar_pasta_origem(id, ehKit, &copia, fontes)) continue;
      assert(!strcmp(copia.id, id));
      assert(cf_pasta_de_kit(&copia) == ehKit);
    }
  }
  return NULL;
}

static void concorrencia(void) {
  pthread_t leitor;
  assert(homekit_aplicar_json(kit) == HK_OK);
  assert(cf_alternar(col_folder(0)));
  assert(pthread_create(&leitor, NULL, consultarFixadas, NULL) == 0);
  while (!atomic_load(&consultar)) usleep(100);
  for (int i = 0; i < 40; i++) assert(homekit_aplicar_json(i % 2 ? kit : novo) == HK_OK);
  atomic_store(&consultar, 2);
  assert(pthread_join(leitor, NULL) == 0);
  assert(cf_pasta(0) && cf_pasta(0)->sources[0].traktLista == 1);
  puts("homekit_app: reimportacao e consulta de fixacao concorrentes");
}

static void removerDuranteDownload(void) {
  char aviso[200];
  assert(homekit_aplicar_json(kit) == HK_OK);
  homekit_importar(urlPedido);
  pthread_mutex_lock(&trava);
  while (!downloadIniciado) pthread_cond_wait(&sinal, &trava);
  pthread_mutex_unlock(&trava);
  assert(homekit_baixando());
  assert(homekit_remover() == 1);
  assert(!homekit_tem() && !dados_ler(arquivo));
  pthread_mutex_lock(&trava);
  liberarDownload = 1;
  pthread_cond_signal(&sinal);
  pthread_mutex_unlock(&trava);

  for (int i = 0; i < 5000 && homekit_baixando(); i++) {
    homekit_passo();
    usleep(1000);
  }
  assert(!homekit_baixando() && !homekit_tem());
  assert(!dados_ler(arquivo) && !col_n());
  assert(!homekit_consumir_aviso(aviso, sizeof aviso));
  puts("homekit_app: download concluido apos remover foi descartado");
}

static void downloadSobContencao(void) {
  prepararGravacao();
  pid_t dono = pausarImportacao();
  homekit_iniciar(); // leitura inicial bloqueada: perfilLido continua -1
  homekit_importar(urlPedido);
  pthread_mutex_lock(&trava);
  while (!downloadIniciado) pthread_cond_wait(&sinal, &trava);
  liberarDownload = 1;
  pthread_cond_signal(&sinal);
  pthread_mutex_unlock(&trava);
  for (int i = 0; i < 5000 && homekit_baixando(); i++) {
    homekit_passo();
    usleep(1000);
  }
  assert(kill(dono, SIGCONT) == 0);
  esperarInterrupcao(dono, HK_OK);
  homekit_passo();
  char aviso[200];
  const char *erro = homekit_estado_texto();
  assert(!homekit_baixando() && erro && !strcmp(erro, "Não foi possível salvar"));
  assert(!strcmp(homekit_url(), urlPedido));
  assert(homekit_consumir_aviso(aviso, sizeof aviso) && !strcmp(aviso, erro));
}

static void cacheColecoesNaoDecideOrigem(void) {
  const char *legado = "kit_0_0\tUma\n";
  assert(dados_gravar(arquivo, kitLegado));
  assert(dados_gravar("colfixada.txt", legado));
  const char *empate = "[" GRUPO("conta", "Conta", PASTA("kit_0_0", "Uma", "2")) "]";
  // A ausencia de uma pasta numa copia nao prova que o pino veio do kit.
  assert(colfileiras_receber_cache("{\"collections\":[]}") == 0);
  recarregarPerfil();
  assert(cf_precisa_migrar() && cf_fixada("kit_0_0"));
  verificarTexto("colfixada.txt", legado);
  assert(colfileiras_receber_cache(empate) == 1);
  col_arte_conta(1);
  assert(cf_migrar_legado(-1) && cf_precisa_migrar());
  verificarTexto("colfixada.txt", legado);
  // Mesmo sem mudar o JSON, a resposta da rede confirma o pino da conta.
  assert(colfileiras_receber(empate) == 1);
  assert(!cf_precisa_migrar() && cf_fixada("conta:kit_0_0") && !cf_fixada("kit_0_0"));
}

static void removerKitOfflinePreservaEmpate(void) {
  const char *contaJson = "[" GRUPO("conta", "Conta", PASTA("kit_0_0", "Uma", "2")) "]";
  const char *pendente = "colpin_legado:kit_0_0", *conta = "colpin_conta:kit_0_0";
  assert(dados_gravar(arquivo, kitLegado));
  assert(dados_gravar("colfixada.txt", "kit_0_0\tUma\n"));
  assert(dados_gravar("ocultavistos.txt", "colpin_kit_0_0\n"));
  assert(dados_gravar("fileirasui-p1.txt", "ordem 1\nhero colpin_kit_0_0\n"
      "linha colpin_kit_0_0\t1\t3\t2\t0\tUma\nlinha last_added\t0\t0\t0\t0\tRecentes\n"
      "visibilidade colpin_kit_0_0\n"));
  assert(colfileiras_receber_cache(contaJson) == 1);
  recarregarPerfil();
  assert(homekit_tem() && cf_precisa_migrar());
  assert(homekit_remover());
  char *fixadas = dados_ler("colfixada.txt");
  assert(fixadas && strstr(fixadas, "\t#kit:-\t@") &&
         strstr(fixadas, "legado:kit_0_0\tUma\n"));
  free(fixadas);
  assert(ov_ativa(pendente) && !strcmp(fil_hero_fonte(), pendente));
  assert(colfileiras_receber(contaJson) == 1);
  verificarFixacaoDaConta("conta:kit_0_0", conta, "Uma");
  assert(fil_tipo(conta) == FIL_TIPO_COLECAO && !strcmp(fil_hero_fonte(), conta));
  assert(ov_ativa(conta) && !ov_ativa(pendente));
}

static void trocarKitOfflineSegueDestino(int recuperar, int renomear) {
  const char *cache = "[" GRUPO("conta", "Conta", PASTA("kit_0_0", "Uma", "2")) "]";
  const char *fresca = recuperar
      ? "[" GRUPO("conta", "Conta", PASTA("kit_0_0", "Outra conta", "3")) "]"
      : "[" GRUPO("conta", "Conta", PASTA("c1", "Outra conta", "3")) "]";
  const char *titulo = renomear ? "Renomeada" : "Uma";
  char trocado[512];
  snprintf(trocado, sizeof trocado,
      "[{\"title\":\"Beta\",\"folders\":[{\"title\":\"Outra\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":5}]}]},"
      "{\"title\":\"Alfa\",\"folders\":[{\"title\":\"%s\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":1}]}]}]", titulo);
  assert(dados_gravar(arquivo, kitLegado));
  assert(dados_gravar("colfixada.txt", "kit_0_0\tUma\n"));
  assert(dados_gravar("ocultavistos.txt", "colpin_kit_0_0\n"));
  assert(dados_gravar("fileirasui-p1.txt", "ordem 1\nhero colpin_kit_0_0\n"
      "linha colpin_kit_0_0\t1\t3\t2\t0\tUma\nlinha last_added\t0\t0\t0\t0\tRecentes\n"
      "visibilidade colpin_kit_0_0\n"));
  assert(colfileiras_receber_cache(cache) == 1);
  recarregarPerfil();
  assert(homekit_tem() && cf_precisa_migrar());
  if (renomear) {
    const char renomeado[] =
        "[{\"title\":\"Alfa\",\"folders\":[{\"title\":\"Renomeada\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":1}]}]}]";
    assert(homekit_aplicar_json(renomeado) == HK_OK);
    assert(cf_precisa_migrar());
    recarregarPerfil();
  }
  assert(homekit_aplicar_json(trocado) == HK_OK);
  assert(cf_precisa_migrar());
  assert(ov_ativa("colpin_legado:kit_0_0") && !strcmp(fil_hero_fonte(), "colpin_legado:kit_0_0"));
  recarregarPerfil();
  assert(cf_precisa_migrar());
  if (!recuperar && !renomear) {
    col_esquecer_perfil();
    assert(!cf_fixada("kit_1_1") && ov_ativa("colpin_legado:kit_0_0"));
  }
  if (recuperar) {
    assert(dados_gravar(arquivo, "[{"));
    recarregarPerfil();
    assert(!homekit_tem());
  }
  assert(colfileiras_receber(fresca) == 1);
  if (recuperar) {
    assert(cf_precisa_migrar());
    if (recuperar >= 2) {
      char incorreto[512];
      snprintf(incorreto, sizeof incorreto,
        "[{\"title\":\"Beta\",\"folders\":[{\"title\":\"Outra\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":5}]}]},"
        "{\"title\":\"Alfa\",\"folders\":[{\"title\":\"%s\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":8}]}]}]", recuperar == 3 ? titulo : "Alheia");
      assert(homekit_aplicar_json(incorreto) == HK_OK);
      assert(cf_migrar_legado(-1));
      assert(cf_precisa_migrar() && !cf_fixada("kit_1_1"));
      assert(ov_ativa("colpin_legado:kit_0_0"));
    }
    assert(homekit_aplicar_json(trocado) == HK_OK);
    assert(cf_migrar_legado(-1));
  }
  verificarTexto("colfixada.txt", renomear ? "#cf2\nkit_1_1\tRenomeada\n" : "#cf2\nkit_1_1\tUma\n");
  assert(!cf_precisa_migrar() && cf_fixada("kit_1_1") && !cf_fixada("kit_0_0"));
  assert(!strcmp(fil_hero_fonte(), "colpin_kit_1_1") && ov_ativa("colpin_kit_1_1"));
  const char *chave = "colpin_kit_1_1";
  assert(fil_oculta(chave) && fil_tipo(chave) == FIL_TIPO_COLECAO);
  assert(!ov_ativa("colpin_kit_0_0") && !ov_ativa("colpin_legado:kit_0_0"));
}

static void reimportarKitMantemFixacaoOffline(void) {
  assert(dados_gravar(arquivo, kitLegado));
  assert(dados_gravar("colfixada.txt", "kit_0_0\n"));
  recarregarPerfil();
  assert(homekit_tem() && cf_precisa_migrar() && cf_fixada("kit_0_0"));
  assert(homekit_aplicar_json(kitLegado) == HK_OK);
  recarregarPerfil();
  assert(homekit_tem() && cf_fixada("kit_0_0"));
}

static void recuperarKitIlegivelPreservaPinoSemPar(void) {
  const char *pendente = "colpin_legado:kit_9_0", *conta = "colpin_conta:kit_9_0";
  for (int sincronizou = 0; sincronizou <= 1; sincronizou++) {
    col_esquecer_perfil();
    if (sincronizou) assert(colfileiras_receber("{\"collections\":[]}") == 0);
    assert(dados_gravar(arquivo, "[{"));
    assert(dados_gravar("colfixada.txt", "kit_9_0\tPasta da conta\n"));
    assert(dados_gravar("ocultavistos.txt", "colpin_kit_9_0\n"));
    assert(dados_gravar("fileirasui-p1.txt", "hero colpin_kit_9_0\n"
        "linha colpin_kit_9_0\t0\t3\t2\t0\tPasta da conta\n"));
    recarregarPerfil();
    assert(!homekit_tem() && cf_precisa_migrar());
    assert(homekit_aplicar_json(kitLegado) == HK_OK);
    assert(cf_n() == 1 && cf_precisa_migrar() && ov_ativa(pendente));
    assert(!strcmp(fil_hero_fonte(), pendente));
    assert(colfileiras_receber("[" GRUPO("conta", "Conta", PASTA("kit_9_0", "Pasta da conta", "2")) "]") == 1);
    assert(cf_fixada("conta:kit_9_0") && !cf_precisa_migrar());
    assert(!strcmp(fil_hero_fonte(), conta) && ov_ativa(conta));
  }
}

static void terceiroReutilizaId(int homonima) {
  const char *conta = "[" GRUPO("conta", "Conta", PASTA("kit_0_0", "Minha conta", "2")) "]";
  char nova[512];
  snprintf(nova, sizeof nova, "[{\"title\":\"Beta\",\"folders\":[{\"title\":\"%s\","
      "\"sources\":[{\"provider\":\"trakt\",\"traktListId\":5}]}]}]", homonima ? "Minha conta" : "Outra");
  assert(dados_gravar(arquivo, kitLegado)); // "Uma", mesmo ID posicional.
  assert(dados_gravar("colfixada.txt", "kit_0_0\tMinha conta\n"));
  assert(dados_gravar("ocultavistos.txt", "colpin_kit_0_0\n"));
  recarregarPerfil();
  assert(colfileiras_receber_cache(conta) == 1);
  assert(homekit_aplicar_json(nova) == HK_OK);
  assert(colfileiras_receber("{\"collections\":[]}") == 0);
  assert(!cf_fixada("kit_0_0") && !ov_ativa("colpin_kit_0_0"));
  assert(colfileiras_receber(conta) == 1);
  assert(cf_fixada("conta:kit_0_0") && ov_ativa("colpin_conta:kit_0_0"));
}

static void contaRenomeadaAposRemoverKit(void) {
  const char *cache = "[" GRUPO("conta", "Conta", PASTA("kit_0_0", "Uma", "2")) "]";
  const char *nova = "[" GRUPO("conta", "Conta", PASTA("kit_0_0", "Renomeada", "2")) "]";
  assert(dados_gravar(arquivo, kitLegado));
  assert(dados_gravar("colfixada.txt", "kit_0_0\tUma\n"));
  assert(dados_gravar("ocultavistos.txt", "colpin_kit_0_0\n"));
  recarregarPerfil();
  assert(colfileiras_receber_cache(cache) == 1);
  assert(homekit_remover());
  assert(colfileiras_receber(nova) == 1);
  assert(!cf_precisa_migrar() && cf_fixada("conta:kit_0_0") && ov_ativa("colpin_conta:kit_0_0"));
}


static void pinoSemTituloSeguePastaReordenada(void) {
  const char *antes =
      "[{\"title\":\"Alfa\",\"folders\":[{\"title\":\"Uma\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":1}]},"
      "{\"title\":\"Duas\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":2}]}]}]";
  const char *depois =
      "[{\"title\":\"Alfa\",\"folders\":[{\"title\":\"Duas\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":2}]},"
      "{\"title\":\"Uma\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":1}]}]}]";
  assert(dados_gravar(arquivo, antes));
  assert(dados_gravar("colfixada.txt", "kit_0_0\n"));
  assert(dados_gravar("ocultavistos.txt", "colpin_kit_0_0\n"));
  assert(dados_gravar("fileirasui-p1.txt", "ordem 1\nhero colpin_kit_0_0\n"
      "linha colpin_kit_0_0\t1\t3\t2\t0\tUma\nlinha last_added\t0\t0\t0\t0\tRecentes\n"));
  recarregarPerfil();
  assert(homekit_tem() && cf_precisa_migrar());
  assert(homekit_aplicar_json(depois) == HK_OK);
  assert(cf_precisa_migrar());
  assert(colfileiras_receber("{\"collections\":[]}") == 0);
  assert(!cf_precisa_migrar() && cf_fixada("kit_0_1") && !cf_fixada("kit_0_0"));
  assert(!strcmp(fil_hero_fonte(), "colpin_kit_0_1") && ov_ativa("colpin_kit_0_1"));
  assert(!ov_ativa("colpin_kit_0_0") && !ov_ativa("colpin_legado:kit_0_0"));
}

static void recuperarKitForaDeOrdemSegueAssinatura(void) {
  const char *cache = "[" GRUPO("conta", "Conta", PASTA("kit_0_0", "Uma", "2")) "]";
  const char *trocado =
      "[{\"title\":\"Beta\",\"folders\":[{\"title\":\"Outra\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":5}]}]},"
      "{\"title\":\"Alfa\",\"folders\":[{\"title\":\"Uma\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":1}]}]}]";
  assert(dados_gravar(arquivo, kitLegado));
  assert(dados_gravar("colfixada.txt", "kit_0_0\tUma\n"));
  assert(dados_gravar("ocultavistos.txt", "colpin_kit_0_0\n"));
  assert(dados_gravar("fileirasui-p1.txt", "ordem 1\nhero colpin_kit_0_0\n"
      "linha colpin_kit_0_0\t1\t3\t2\t0\tUma\nlinha last_added\t0\t0\t0\t0\tRecentes\n"));
  assert(colfileiras_receber_cache(cache) == 1);
  recarregarPerfil();
  assert(homekit_tem() && cf_precisa_migrar());
  assert(homekit_aplicar_json(trocado) == HK_OK);
  assert(cf_precisa_migrar());
  assert(dados_gravar(arquivo, "[{"));
  recarregarPerfil();
  assert(!homekit_tem() && cf_precisa_migrar());
  assert(homekit_aplicar_json(kitLegado) == HK_OK);
  assert(colfileiras_receber("{\"collections\":[]}") == 0);
  assert(!cf_precisa_migrar() && cf_fixada("kit_0_0") && !cf_fixada("kit_1_1"));
  assert(!strcmp(fil_hero_fonte(), "colpin_kit_0_0") && ov_ativa("colpin_kit_0_0"));
  assert(!ov_ativa("colpin_kit_1_1") && !ov_ativa("colpin_legado:kit_0_0"));
}


static void pinoSemTituloSobreviveGrupoRenomeado(void) {
  const char *depois =
      "[{\"title\":\"Alfa renomeada\",\"folders\":[{\"title\":\"Uma\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":1}]},"
      "{\"title\":\"Nova\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":3}]}]}]";
  assert(dados_gravar(arquivo, kitLegado));
  assert(dados_gravar("colfixada.txt", "kit_0_0\n"));
  assert(dados_gravar("ocultavistos.txt", "colpin_kit_0_0\n"));
  assert(dados_gravar("fileirasui-p1.txt", "ordem 1\nhero colpin_kit_0_0\n"
      "linha colpin_kit_0_0\t1\t3\t2\t0\tUma\nlinha last_added\t0\t0\t0\t0\tRecentes\n"));
  recarregarPerfil();
  assert(homekit_tem() && cf_precisa_migrar());
  assert(homekit_aplicar_json(depois) == HK_OK);
  assert(cf_precisa_migrar());
  assert(colfileiras_receber("{\"collections\":[]}") == 0);
  assert(!cf_precisa_migrar() && cf_fixada("kit_0_0"));
  assert(!strcmp(fil_hero_fonte(), "colpin_kit_0_0") && ov_ativa("colpin_kit_0_0"));
}


static void pinoNaoSegueIdExplicitoAlheio(void) {
  const char *depois =
      "[{\"title\":\"Alfa renomeada\",\"folders\":[{\"id\":\"estavel\",\"title\":\"Uma\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":1}]},"
      "{\"title\":\"Nova\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":3}]}]}]";
  assert(dados_gravar(arquivo, kitLegado));
  assert(dados_gravar("colfixada.txt", "kit_0_0\n"));
  assert(dados_gravar("ocultavistos.txt", "colpin_kit_0_0\n"));
  assert(dados_gravar("fileirasui-p1.txt", "ordem 1\nhero colpin_kit_0_0\n"
      "linha colpin_kit_0_0\t1\t3\t2\t0\tUma\nlinha last_added\t0\t0\t0\t0\tRecentes\n"));
  recarregarPerfil();
  assert(homekit_aplicar_json(depois) == HK_OK);
  assert(colfileiras_receber("{\"collections\":[]}") == 0);
  verificarTexto("colfixada.txt", "#cf2\n\t#kit:-\nlegado:kit_0_0\t\n");
  assert(!cf_fixada("kit_0_0"));
  assert(ov_ativa("colpin_legado:kit_0_0") && !strcmp(fil_hero_fonte(), "colpin_legado:kit_0_0"));
  assert(!ov_ativa("colpin_kit_0_0"));
}

static void pinoNaoSegueDuplicataAmbigua(void) {
  const char *cache = "[" GRUPO("conta", "Conta", PASTA("kit_0_0", "Uma", "2")) "]";
  const char *antes =
      "[{\"title\":\"Alfa\",\"folders\":[{\"title\":\"Uma\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":1}]},"
      "{\"title\":\"Copia\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":1}]}]}]";
  const char *depois =
      "[{\"title\":\"Alfa\",\"folders\":[{\"title\":\"Copia\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":1}]}]}]";
  assert(dados_gravar(arquivo, antes));
  assert(dados_gravar("colfixada.txt", "kit_0_0\tUma\n"));
  assert(dados_gravar("ocultavistos.txt", "colpin_kit_0_0\n"));
  assert(dados_gravar("fileirasui-p1.txt", "ordem 1\nhero colpin_kit_0_0\n"
      "linha colpin_kit_0_0\t1\t3\t2\t0\tUma\nlinha last_added\t0\t0\t0\t0\tRecentes\n"));
  assert(colfileiras_receber_cache(cache) == 1);
  recarregarPerfil();
  assert(homekit_aplicar_json(depois) == HK_OK);
  assert(colfileiras_receber("{\"collections\":[]}") == 0);
  assert(!cf_fixada("kit_0_0"));
  assert(!ov_ativa("colpin_kit_0_0") && strcmp(fil_hero_fonte(), "colpin_kit_0_0"));
}

static void pinoSegueFonteQuandoTituloEhReutilizado(void) {
  const char *cache = "[" GRUPO("conta", "Conta", PASTA("kit_0_0", "Uma", "2")) "]";
  const char *antes =
      "[{\"title\":\"Alfa\",\"folders\":[{\"title\":\"Uma\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":1}]},"
      "{\"title\":\"Outra\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":2}]}]}]";
  const char *depois =
      "[{\"title\":\"Alfa\",\"folders\":[{\"title\":\"Uma\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":2}]},"
      "{\"title\":\"Nova\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":1}]}]}]";
  assert(dados_gravar(arquivo, antes));
  assert(dados_gravar("colfixada.txt", "kit_0_0\tUma\n"));
  assert(dados_gravar("ocultavistos.txt", "colpin_kit_0_0\n"));
  assert(dados_gravar("fileirasui-p1.txt", "ordem 1\nhero colpin_kit_0_0\n"
      "linha colpin_kit_0_0\t1\t3\t2\t0\tUma\nlinha last_added\t0\t0\t0\t0\tRecentes\n"));
  assert(colfileiras_receber_cache(cache) == 1);
  recarregarPerfil();
  assert(homekit_aplicar_json(depois) == HK_OK);
  assert(colfileiras_receber("{\"collections\":[]}") == 0);
  assert(!cf_precisa_migrar() && cf_fixada("kit_0_1") && !cf_fixada("kit_0_0"));
  assert(!strcmp(fil_hero_fonte(), "colpin_kit_0_1") && ov_ativa("colpin_kit_0_1"));
  assert(!ov_ativa("colpin_kit_0_0") && !ov_ativa("colpin_legado:kit_0_0"));
}

static void pinoSegueFonteQuandoOutraPastaTrocaFontes(void) {
  const char *cache = "[" GRUPO("conta", "Conta", PASTA("kit_0_0", "Uma", "2")) "]";
  const char *antes =
      "[{\"title\":\"Alfa\",\"folders\":[{\"title\":\"Uma\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":1}]},"
      "{\"title\":\"Outra\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":2}]}]}]";
  const char *depois =
      "[{\"title\":\"Alfa\",\"folders\":[{\"title\":\"Uma\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":2}]},"
      "{\"title\":\"Outra\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":1}]}]}]";
  assert(dados_gravar(arquivo, antes));
  assert(dados_gravar("colfixada.txt", "kit_0_0\tUma\n"));
  assert(dados_gravar("ocultavistos.txt", "colpin_kit_0_0\n"));
  assert(dados_gravar("fileirasui-p1.txt", "ordem 1\nhero colpin_kit_0_0\n"
      "linha colpin_kit_0_0\t1\t3\t2\t0\tUma\nlinha last_added\t0\t0\t0\t0\tRecentes\n"));
  assert(colfileiras_receber_cache(cache) == 1);
  recarregarPerfil();
  assert(homekit_aplicar_json(depois) == HK_OK);
  assert(colfileiras_receber("{\"collections\":[]}") == 0);
  assert(!cf_precisa_migrar() && cf_fixada("kit_0_1") && !cf_fixada("kit_0_0"));
  assert(!strcmp(fil_hero_fonte(), "colpin_kit_0_1") && ov_ativa("colpin_kit_0_1"));
  assert(!ov_ativa("colpin_kit_0_0") && !ov_ativa("colpin_legado:kit_0_0"));
}

static void pinoSegueIdExplicitoAdicionadoNoMesmoGrupo(void) {
  const char *depois =
      "[{\"title\":\"Alfa\",\"folders\":[{\"id\":\"estavel\",\"title\":\"Uma\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":1}]}]}]";
  assert(dados_gravar(arquivo, kitLegado));
  assert(dados_gravar("colfixada.txt", "kit_0_0\n"));
  assert(dados_gravar("ocultavistos.txt", "colpin_kit_0_0\n"));
  assert(dados_gravar("fileirasui-p1.txt", "ordem 1\nhero colpin_kit_0_0\n"
      "linha colpin_kit_0_0\t1\t3\t2\t0\tUma\nlinha last_added\t0\t0\t0\t0\tRecentes\n"));
  recarregarPerfil();
  assert(homekit_aplicar_json(depois) == HK_OK);
  assert(colfileiras_receber("{\"collections\":[]}") == 0);
  assert(!cf_precisa_migrar() && cf_fixada("kit_0_0"));
  assert(!strcmp(fil_hero_fonte(), "colpin_kit_0_0") && ov_ativa("colpin_kit_0_0"));
  assert(!ov_ativa("colpin_legado:kit_0_0"));
}

static void pinoRenomeadoComFonteCompartilhada(void) {
  const char *cache = "[" GRUPO("conta", "Conta", PASTA("kit_0_0", "Antiga", "2")) "]";
  const char *antes =
      "[{\"title\":\"Alfa\",\"folders\":[{\"title\":\"Antiga\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":1}]},"
      "{\"title\":\"Outra\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":1}]}]}]";
  const char *depois =
      "[{\"title\":\"Alfa\",\"folders\":[{\"title\":\"Outra\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":2}]},"
      "{\"title\":\"Renomeada\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":1}]}]}]";
  assert(dados_gravar(arquivo, antes));
  assert(dados_gravar("colfixada.txt", "kit_0_0\tAntiga\n"));
  assert(dados_gravar("ocultavistos.txt", "colpin_kit_0_0\n"));
  assert(dados_gravar("fileirasui-p1.txt", "ordem 1\nhero colpin_kit_0_0\n"
      "linha colpin_kit_0_0\t1\t3\t2\t0\tAntiga\nlinha last_added\t0\t0\t0\t0\tRecentes\n"));
  assert(colfileiras_receber_cache(cache) == 1);
  recarregarPerfil();
  assert(homekit_aplicar_json(depois) == HK_OK);
  assert(colfileiras_receber("{\"collections\":[]}") == 0);
  assert(!cf_precisa_migrar() && cf_fixada("kit_0_1") && !cf_fixada("kit_0_0"));
  assert(!strcmp(fil_hero_fonte(), "colpin_kit_0_1") && ov_ativa("colpin_kit_0_1"));
  assert(!ov_ativa("colpin_kit_0_0") && !ov_ativa("colpin_legado:kit_0_0"));
}

static void pinoComIdEstavelSobreviveMovida(void) {
  const char *cache = "[" GRUPO("conta", "Conta", PASTA("kit_0_0", "Movel", "2")) "]";
  const char *antes =
      "[{\"title\":\"A\",\"folders\":[{\"id\":\"estavel\",\"title\":\"Movel\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":1}]}]},"
      "{\"title\":\"H\",\"folders\":[{\"title\":\"Anonima\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":1}]},"
      "{\"title\":\"Outra\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":2}]}]}]";
  const char *depois =
      "[{\"title\":\"H\",\"folders\":[{\"title\":\"Outra\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":2}]},"
      "{\"id\":\"estavel\",\"title\":\"Movel\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":1}]}]}]";
  assert(dados_gravar(arquivo, antes));
  assert(dados_gravar("colfixada.txt", "kit_0_0\tMovel\n"));
  assert(dados_gravar("ocultavistos.txt", "colpin_kit_0_0\n"));
  assert(dados_gravar("fileirasui-p1.txt", "ordem 1\nhero colpin_kit_0_0\n"
      "linha colpin_kit_0_0\t1\t3\t2\t0\tMovel\nlinha last_added\t0\t0\t0\t0\tRecentes\n"));
  assert(colfileiras_receber_cache(cache) == 1);
  recarregarPerfil();
  assert(homekit_aplicar_json(depois) == HK_OK);
  assert(colfileiras_receber("{\"collections\":[]}") == 0);
  assert(!cf_precisa_migrar() && cf_fixada("kit_0_1") && !cf_fixada("kit_0_0"));
  assert(!strcmp(fil_hero_fonte(), "colpin_kit_0_1") && ov_ativa("colpin_kit_0_1"));
  assert(!ov_ativa("colpin_kit_0_0") && !ov_ativa("colpin_legado:kit_0_0"));
}

static void idsEstaveisCapacidadeNaoDuplicam(void) {
  char kit[4096];
  int uso = snprintf(kit, sizeof kit, "[{\"title\":\"Alfa\",\"folders\":[");
  for (int i = 0; i < 16; i++)
    uso += snprintf(kit + uso, sizeof kit - (size_t)uso, "%s{\"id\":\"p%d\",\"title\":\"Pasta %d\",\"sources\":[{\"provider\":\"trakt\",\"traktListId\":%d}]}",
                    i ? "," : "", i, i, i + 1);
  snprintf(kit + uso, sizeof kit - (size_t)uso, "]}]");
  assert(homekit_aplicar_json(kit) == HK_OK);
  assert(cf_alternar(col_folder(0)));
  assert(cf_fixada("kit_0_0"));
  assert(homekit_aplicar_json(kit) == HK_OK);
  assert(cf_fixada("kit_0_0") && !cf_fixada("kit_0_1"));
}

int main(int argc, char **argv) {
  dados_iniciar(NULL);
  fil_definir_perfil(1);
  cf_definir_perfil(1);
  homekit_iniciar();
  if (argc >= 2 && !strncmp(argv[1], "perfil-lote-", 12)) {
    if (argc == 2) concorrerLeituraPerfil(argv[0], argv[1]);
    else if (!strcmp(argv[2], "importar")) {
      alarm(10);
      interromperEm = DIARIO_PUBLICADO;
      return homekit_aplicar_json(novo);
    } else if (!strcmp(argv[2], "alterar")) alterarPerfilConcorrente(argv[1]);
    else verificarPerfilConcorrente(argv[1]);
  } else if (argc == 2 && !strcmp(argv[1], "preferencias")) preferencias();
  else if (argc == 2 && !strcmp(argv[1], "id-explicito")) idExplicito();
  else if (argc == 2 && !strcmp(argv[1], "homonimas")) colecoesHomonimas();
  else if (argc == 2 && !strcmp(argv[1], "ids-pastas")) colecoesComIdPasta();
  else if (argc == 2 && !strcmp(argv[1], "ids-pastas-mistos")) colecoesComIdPastaMisto();
  else if (argc == 2 && !strcmp(argv[1], "pasta-movida")) pastaMoveEntreColecoes();
  else if (argc == 2 && !strcmp(argv[1], "migrar-ids-p1-p2")) colecaoRenomeadaComIds(0, 0);
  else if (argc == 2 && !strcmp(argv[1], "migrar-ids-p2-p1")) colecaoRenomeadaComIds(1, 0);
  else if (argc == 2 && !strcmp(argv[1], "migrar-id-compartilhado")) colecaoRenomeadaComIds(0, 1);
  else if (argc == 2 && !strcmp(argv[1], "ambiguas")) colecoesAmbiguas();
  else if (argc == 2 && !strcmp(argv[1], "renomear-id-unico")) colecaoRenomeadaHomonima(0);
  else if (argc == 2 && !strcmp(argv[1], "renomear-id-empatado")) colecaoRenomeadaHomonima(1);
  else if (argc == 2 && !strcmp(argv[1], "gravar")) falhaAoGravar("kit-home-p1.json.tmp");
  else if (argc == 2 && !strcmp(argv[1], "gravar-fileiras")) falhaAoGravar("fileirasui-p1.txt.tmp");
  else if (argc == 2 && !strcmp(argv[1], "gravar-fixadas")) falhaAoGravar("colfixada.txt.tmp");
  else if (argc == 2 && !strcmp(argv[1], "gravar-ocultavistos")) falhaAoGravar("ocultavistos.txt.tmp");
  else if (argc == 2 && !strcmp(argv[1], "alternar-fixacao")) falhaAoAlternarFixacao();
  else if (argc == 2 && !strcmp(argv[1], "reservar-fixadas")) falhaAoGravar("colfixada.txt.kit-bak");
  else if (argc == 2 && !strcmp(argv[1], "interromper-reserva")) interromperGravacao(APOS_RESERVAS);
  else if (argc == 2 && !strcmp(argv[1], "interromper-limpeza")) interromperGravacao(ANTES_DA_LIMPEZA);
  else if (argc == 2 && !strcmp(argv[1], "interromper-primeiro-commit-remanejo")) interromperPrimeiroCommitRemanejo();
  else if (argc == 2 && !strcmp(argv[1], "interromper-publicacao")) interromperPublicacaoParcial();
  else if (argc == 2 && !strcmp(argv[1], "concorrer-diario")) concorrerEntreProcessos(DIARIO_PUBLICADO);
  else if (argc == 2 && !strcmp(argv[1], "concorrer-diario-tmp")) concorrerEntreProcessos(DIARIO_TEMPORARIO);
  else if (argc == 2 && !strcmp(argv[1], "concorrer-reservas")) concorrerEntreProcessos(RESERVAS_ATIVAS);
  else if (argc == 2 && !strcmp(argv[1], "remover-fileiras-bloqueadas")) removerComFileirasBloqueadas();
  else if (argc == 2 && !strcmp(argv[1], "remover-sigkill-reserva")) interromperRemocao(REMOCAO_EM_RESERVA);
  else if (argc == 2 && !strcmp(argv[1], "remover-sigkill-commit")) interromperRemocao(REMOCAO_CONFIRMADA);
  else if (argc == 2 && !strcmp(argv[1], "remover-contencao")) removerSobContencao();
  else if (argc == 2 && !strcmp(argv[1], "remover-eio-commit")) removerComFalhaAposCommit();
  else if (argc == 2 && !strcmp(argv[1], "importar-eio-commit")) importarComFalhaAposCommit(0);
  else if (argc == 2 && !strcmp(argv[1], "importar-unico-eio-commit")) importarComFalhaAposCommit(1);
  else if (argc == 2 && !strcmp(argv[1], "remover-unico-eio-commit")) apagarKitUnicoComFalhaAposCommit();
  else if (argc == 2 && !strcmp(argv[1], "refixar-kit-removido")) refixarKitAntigo(0);
  else if (argc == 2 && !strcmp(argv[1], "refixar-kit-trocado")) refixarKitAntigo(1);
  else if (argc == 2 && !strcmp(argv[1], "fixar-pasta-da-conta")) fixarPastaDaConta();
  else if (argc == 2 && !strcmp(argv[1], "fixar-pastas-com-mesmo-id")) fixarPastasComMesmoId();
  else if (argc == 2 && !strcmp(argv[1], "escapar-prefixo-conta")) escaparPrefixoConta();
  else if (argc == 2 && !strcmp(argv[1], "migrar-fixacoes")) migrarFixacoesLegadas(0);
  else if (argc == 2 && !strcmp(argv[1], "migrar-primeiro-kit")) migrarFixacoesLegadas(1);
  else if (argc == 2 && !strcmp(argv[1], "migrar-colisao-kit")) migrarColisaoLegada("Conta Zero", "Uma", 1);
  else if (argc == 2 && !strcmp(argv[1], "migrar-colisao-conta")) migrarColisaoLegada("Conta Zero", "Conta Zero", 0);
  else if (argc == 2 && !strcmp(argv[1], "migrar-colisao-empate")) migrarColisaoLegada("Uma", "Uma", 0);
  else if (argc == 2 && !strcmp(argv[1], "addon-removido-mantem-pin")) addonRemovidoPreservaIdentidadePin();
  else if (argc == 2 && !strcmp(argv[1], "fonte-conta-removida-antes-migracao")) fonteContaRemovidaAntesMigracao();
  else if (argc == 2 && !strcmp(argv[1], "cache-nao-decide-origem")) cacheColecoesNaoDecideOrigem();
  else if (argc == 2 && !strcmp(argv[1], "remover-kit-offline-preserva-empate")) removerKitOfflinePreservaEmpate();
  else if (argc == 2 && !strcmp(argv[1], "trocar-kit-offline-segue-destino")) trocarKitOfflineSegueDestino(0, 0);
  else if (argc == 2 && !strcmp(argv[1], "recuperar-kit-offline-segue-destino")) trocarKitOfflineSegueDestino(1, 0);
  else if (argc == 2 && !strcmp(argv[1], "renomear-e-trocar-kit-offline")) trocarKitOfflineSegueDestino(0, 1);
  else if (argc == 2 && !strcmp(argv[1], "renomear-e-recuperar-kit-offline")) trocarKitOfflineSegueDestino(1, 1);
  else if (argc == 2 && !strcmp(argv[1], "reinstalar-kit-apos-recuperacao-divergente")) trocarKitOfflineSegueDestino(2, 0);
  else if (argc == 2 && !strcmp(argv[1], "reinstalar-kit-apos-recuperacao-homonima")) trocarKitOfflineSegueDestino(3, 0);
  else if (argc == 2 && !strcmp(argv[1], "reimportar-kit-mantem-fixacao-offline")) reimportarKitMantemFixacaoOffline();
  else if (argc == 2 && !strcmp(argv[1], "recuperar-kit-ilegivel-preserva-pino")) recuperarKitIlegivelPreservaPinoSemPar();
  else if (argc == 2 && !strcmp(argv[1], "pasta-alheia-reutiliza-id")) terceiroReutilizaId(0);
  else if (argc == 2 && !strcmp(argv[1], "pasta-alheia-homonima-reutiliza-id")) terceiroReutilizaId(1);
  else if (argc == 2 && !strcmp(argv[1], "conta-renomeada-apos-remover-kit")) contaRenomeadaAposRemoverKit();
  else if (argc == 2 && !strcmp(argv[1], "pino-sem-titulo-reordenado")) pinoSemTituloSeguePastaReordenada();
  else if (argc == 2 && !strcmp(argv[1], "recuperar-kit-fora-de-ordem")) recuperarKitForaDeOrdemSegueAssinatura();
  else if (argc == 2 && !strcmp(argv[1], "pino-sem-titulo-grupo-renomeado")) pinoSemTituloSobreviveGrupoRenomeado();
  else if (argc == 2 && !strcmp(argv[1], "pino-nao-segue-id-explicito-alheio")) pinoNaoSegueIdExplicitoAlheio();
  else if (argc == 2 && !strcmp(argv[1], "pino-nao-segue-duplicata-ambigua")) pinoNaoSegueDuplicataAmbigua();
  else if (argc == 2 && !strcmp(argv[1], "pino-fonte-com-titulo-reutilizado")) pinoSegueFonteQuandoTituloEhReutilizado();
  else if (argc == 2 && !strcmp(argv[1], "pino-fonte-trocada-com-outra-pasta")) pinoSegueFonteQuandoOutraPastaTrocaFontes();
  else if (argc == 2 && !strcmp(argv[1], "pino-segue-id-explicito-adicionado")) pinoSegueIdExplicitoAdicionadoNoMesmoGrupo();
  else if (argc == 2 && !strcmp(argv[1], "pino-renomeado-fonte-compartilhada")) pinoRenomeadoComFonteCompartilhada();
  else if (argc == 2 && !strcmp(argv[1], "pino-id-estavel-movido")) pinoComIdEstavelSobreviveMovida();
  else if (argc == 2 && !strcmp(argv[1], "ids-estaveis-capacidade")) idsEstaveisCapacidadeNaoDuplicam();
  else if (argc == 2 && !strcmp(argv[1], "migrar-falha")) migrarComFalha();
  else if (argc == 2 && !strcmp(argv[1], "migrar-origem-pendente")) aguardarOrigemLegada();
  else if (argc == 2 && !strcmp(argv[1], "migrar-troca-perfil-sem-vazamento")) migrarTrocaPerfilSemVazamento();
  else if (argc == 2 && !strcmp(argv[1], "trocar-kit-preserva-conta-sem-sync")) trocarKitPreservaContaSemSync();
  else if (argc == 2 && !strcmp(argv[1], "remover-kit-preserva-fileira-legada")) removerKitPreservaFileiraLegada();
  else if (argc == 2 && !strcmp(argv[1], "fixar-kit-com-legado-pendente-isola-fileiras")) fixarKitComLegadoPendenteIsolaFileiras();
  else if (argc == 2 && !strcmp(argv[1], "cache-vazio-nao-decide-pin")) cacheVazioNaoDecidePin();
  else if (argc == 2 && !strcmp(argv[1], "cabecalho-nao-ocupa-vaga")) cabecalhoNaoOcupaVaga();
  else if (argc == 2 && !strcmp(argv[1], "cabecalho-misto-usa-formato-seguro")) cabecalhoMistoUsaFormatoSeguro();
  else if (argc == 2 && !strcmp(argv[1], "compat16-reimport-reordered-kit")) compat16ReimportaKitReordenado(0, 0);
  else if (argc == 2 && !strcmp(argv[1], "compat16-reimport-reordered-renamed")) compat16ReimportaKitReordenado(1, 0);
  else if (argc == 2 && !strcmp(argv[1], "compat16-reimport-reordered-renamed-mixed")) compat16ReimportaKitReordenado(1, 1);
  else if (argc == 2 && !strcmp(argv[1], "compat16-unreadable-kit-preserves-title")) compat16RecuperaKitIlegivelSemTrocarTitulo();
  else if (argc == 2 && !strcmp(argv[1], "remap-preferencias-ciclo")) remapPreferenciasEmCiclo();
  else if (argc == 2 && !strcmp(argv[1], "refixar-kit-legado-sem-sync")) refixarKitLegadoSemSync();
  else if (argc == 2 && !strcmp(argv[1], "migrar-arranque-conta")) migrarArranqueConta();
  else if (argc == 2 && !strcmp(argv[1], "alternar-com-orfao-legado")) alternarComOrfaoLegado();
  else if (argc == 2 && !strcmp(argv[1], "mesclar-fileira-padrao-migracao")) mesclarFileiraPadraoMigracao();
  else if (argc == 2 && !strcmp(argv[1], "reinstalar-kit-corrompido-legado")) reinstalarKitCorrompidoLegado();
  else if (argc == 2 && !strcmp(argv[1], "reparar-conta-dupla-apos-rollback")) repararContaDuplaAposRollback();
  else if (argc == 2 && !strcmp(argv[1], "preservar-id-literal-prefixo-conta")) preservarIdLiteralComPrefixoConta();
  else if (argc == 2 && !strcmp(argv[1], "preservar-origem-conta-titulo-antigo")) preservarOrigemContaComTituloAntigo();
  else if (argc == 2 && !strcmp(argv[1], "cache-nao-migra-id-literal-conta")) cacheNaoMigraIdLiteralConta();
  else if (argc == 2 && !strcmp(argv[1], "remover-pin-orfao-sync-fresco")) removerPinOrfaoAposSyncFresco();
  else if (argc == 2 && !strcmp(argv[1], "preservar-pin-kit-renomeado-corrompido")) preservarPinKitRenomeadoAposCorrupcao();
  else if (argc == 2 && !strcmp(argv[1], "pin-exato-prevalece-fallback-titulo")) pinExatoPrevaleceSobreFallbackDeTitulo();
  else if (argc == 2 && !strcmp(argv[1], "recuperar-kit-com-pin-conta-mesmo-id")) recuperarPinKitComColisaoDePinConta();
  else if (argc == 2 && !strcmp(argv[1], "pin-exato-kit-titulo-antigo")) pinExatoKitComTituloAntigoPrevaleceAoFallback();
  else if (argc == 2 && !strcmp(argv[1], "falha-importacao-nao-move-pin")) falhaDeImportacaoNaoMovePinSalvo();
  else if (argc == 2 && !strcmp(argv[1], "fonte-editada-pin-conta-offline")) fonteEditadaNaoBloqueiaPinContaOffline();
  else if (argc == 2 && !strcmp(argv[1], "conta-renomeada-sem-kit-mesmo-id")) contaRenomeadaSemKitMigraPeloId();
  else if (argc == 2 && !strcmp(argv[1], "destino-kit-salvo-nao-vira-orfao")) destinoKitSalvoNaoViraOrfaoEmKitAlheio();
  else if (argc == 2 && !strcmp(argv[1], "titulo-compartilhado-nao-mescla-pins")) tituloCompartilhadoNaoMesclaPinsNaRecuperacao();
  else if (argc == 2 && !strcmp(argv[1], "titulo-compartilhado-destino-incerto")) tituloCompartilhadoComDestinoIncertoNaoMesclaPins();
  else if (argc == 2 && !strcmp(argv[1], "preservar-pin-conta-apos-poda-addon")) preservarPinContaAposPodaAddon();
  else if (argc == 2 && !strcmp(argv[1], "preservar-pins-rollback-sobrepostos")) preservarPinsComChavesDeRollbackSobrepostas();
  else if (argc == 2 && !strcmp(argv[1], "avulsos-thread")) arquivosIndependentesNaThread();
  else if (argc == 2 && !strcmp(argv[1], "temporario-orfao-inicio")) limparTemporarioOrfao(1);
  else if (argc == 2 && !strcmp(argv[1], "temporario-orfao-gravacao")) limparTemporarioOrfao(0);
  else if (argc == 2 && !strcmp(argv[1], "temporario-legado-inicio")) limparTemporarioLegado(1);
  else if (argc == 2 && !strcmp(argv[1], "temporario-legado-gravacao")) limparTemporarioLegado(0);
  else if (argc == 2 && !strcmp(argv[1], "trava-eopnotsupp")) gravarComFalhaDeTrava(EOPNOTSUPP, 1);
  else if (argc == 2 && !strcmp(argv[1], "trava-enosys")) gravarComFalhaDeTrava(ENOSYS, 1);
  else if (argc == 2 && !strcmp(argv[1], "trava-enolck")) gravarComFalhaDeTrava(ENOLCK, 0);
  else if (argc == 2 && !strcmp(argv[1], "arquivos-independentes")) arquivosIndependentes();
  else if (argc == 2 && !strcmp(argv[1], "progresso-concorrente")) progressoConcorrente();
  else if (argc == 2 && !strcmp(argv[1], "addon-novo-apos-flush")) addonNovoAposFlush();
  else if (argc == 2 && !strcmp(argv[1], "catalogo-gravado-colecao-removida")) manterCatalogoGravadoAoRemoverColecao();
  else if (argc == 2 && !strcmp(argv[1], "cliente-ilegivel")) clienteIlegivel();
  else if (argc == 2 && !strcmp(argv[1], "cache-antigo")) alterarCacheAntigo(0, 0);
  else if (argc == 2 && !strcmp(argv[1], "refixar-cache-antigo")) alterarCacheAntigo(0, 1);
  else if (argc == 2 && !strcmp(argv[1], "reimportar-cache-antigo")) alterarCacheAntigo(1, 0);
  else if (argc == 2 && !strcmp(argv[1], "ler-apos-nul")) lerAposNul();
  else if (argc == 2 && !strcmp(argv[1], "kit-corrompido")) reimportarKitCorrompido();
  else if (argc == 2 && !strcmp(argv[1], "ocultar-vistos-reordena-kit")) ocultarVistosReordenaKit();
  else if (argc == 2 && !strcmp(argv[1], "ocultar-vistos-pin-pendente-reordenado")) ocultarVistosSeguePinPendenteReordenado();
  else if (argc == 2 && !strcmp(argv[1], "ocultar-vistos-pin-removido")) ocultarVistosPinPendenteSomeComKitRemovido();
  else if (argc == 2 && !strcmp(argv[1], "ocultar-fileira-bloqueada")) ocultarComGravacaoBloqueada(0);
  else if (argc == 2 && !strcmp(argv[1], "ocultar-vistos-bloqueado")) ocultarComGravacaoBloqueada(1);
  else if (argc == 2 && !strcmp(argv[1], "download-contencao")) downloadSobContencao();
  else if (argc == 2 && !strcmp(argv[1], "capacidade")) capacidade();
  else if (argc == 2 && !strcmp(argv[1], "concorrencia")) concorrencia();
  else { assert(argc == 2 && !strcmp(argv[1], "download")); removerDuranteDownload(); }
  return 0;
}
