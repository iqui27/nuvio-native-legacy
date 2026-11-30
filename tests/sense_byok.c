// Testes do BYOK opcional do Nuvio Sense (Onda 3 F1).
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif
#include "sensebyok.h"
#include "senseacao.h"
#include "celular.h"
#include "catalogo.h"
#include "farolconsent.h"
#include "faroltexto.h"
#include "js.h"
#include "lembrete.h"
#include "perfisessao.h"
#include "sensepolitica.h"
#include "qr.h"
#include "rede.h"

#include <assert.h>
#include <errno.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

// ------------------------------------------------------------------ stubs ----
static char gDir[256];
static int gPersistente = 1;
static int gDadosLocks = 0;

const char *dados_dir(void) { return gDir; }
int dados_caminho(char *dst, int cap, const char *nome) {
  int n;
  if (!dst || cap <= 0 || !nome || !nome[0]) return 0;
  n = snprintf(dst, (size_t)cap, "%s/%s", gDir, nome);
  return n > 0 && n < cap;
}
int dados_persistente(void) { return gPersistente; }
void dados_fs_travar(void) { gDadosLocks++; }
void dados_fs_liberar(void) { if (gDadosLocks > 0) gDadosLocks--; }
void dados_marcar_sujo(int leve) { (void)leve; }

int ajustes_idioma(void) { return 0; }
const char *idioma_iso(int cod) { (void)cod; return "pt"; }
void ajustes_acento(float *r, float *g, float *b) { *r = 0.9f; *g = 0.5f; *b = 0.2f; }
int ajustes_tinta_foco(void) { return 0; }
const char *i18n(const char *s) { return s ? s : ""; }

static _Atomic int gConsent = FAROL_CONSENT_SIM;
static _Atomic int gPerfil = 1;
static _Atomic int gInfantil = 0;
static _Atomic int gRecCabCalls = 0;
static _Atomic int gNvUrlCalls = 0;
static _Atomic int gTrakt401Calls = 0;
static _Atomic unsigned gRedeCaps = REDE_CAP_CORPO;
static _Atomic unsigned gCatRev = 1;

int farolconsent_estado(void) { return gConsent; }
int perfis_ativo(void) { return gPerfil; }
int perfil_infantil_ativo(void) { return gInfantil; }
int seguro_perfil_ativo(void) { return 0; }
const char *ajustes_tmdb_idioma(void) { return "pt-BR"; }
int rede_saude_offline(void) { return 0; }
const char *app_tela_nome(void) { return "home"; }

size_t nv_rec_url_copiar(char *dst, size_t tam) {
  gNvUrlCalls++;
  if (dst && tam) snprintf(dst, tam, "https://rec.nuvio.invalid");
  return 25;
}
int recomenda_cabecalhos(const char **cab, char *aut, size_t na,
                         char *via, size_t nv, char *perfil, size_t np) {
  (void)cab; (void)aut; (void)na; (void)via; (void)nv; (void)perfil; (void)np;
  gRecCabCalls++;
  return 1;
}
void trakt_http_recusada(void) { gTrakt401Calls++; }
unsigned rede_pedido_capacidades(void) { return gRedeCaps; }
int lembrete_achar(const char *canal, time_t ini, const char *titulo) {
  (void)canal; (void)ini; (void)titulo; return -1;
}
int lembrete_alternar(const char *canal, const char *nome, const char *titulo,
                      const char *base, time_t ini, time_t fim) {
  (void)canal; (void)nome; (void)titulo; (void)base; (void)ini; (void)fim;
  return 0;
}

static int gBloquearTerror = 1;
void sensepolitica_atual(SensePoliticaSnap *snap) {
  if (!snap) return;
  memset(snap, 0, sizeof *snap);
  if (gBloquearTerror) snap->pol.regras.flags |= SR_F_SEM_TERROR;
}
int sensepolitica_permite(const SensePolitica *p, const CatItem *ci) {
  if (!ci) return 0;
  if (p && (p->regras.flags & SR_F_SEM_TERROR) && strstr(ci->genero, "Terror")) return 0;
  return 1;
}

static RedePararEstado gPararSt = { NULL, NULL, 0 };
RedePararEstado rede_parar_trocar(int (*parar)(void *), void *usuario) {
  RedePararEstado ant = gPararSt;
  gPararSt.parar = parar;
  gPararSt.usuario = usuario;
  return ant;
}

#define TEST_CAT_N 4
static CatItem gCat[TEST_CAT_N];
static _Atomic int gCatPresente[TEST_CAT_N];

static void initCatalogo(void) {
  memset(gCat, 0, sizeof gCat);
  for (int i = 0; i < TEST_CAT_N; i++) gCatPresente[i] = 1;

  snprintf(gCat[0].imdb, sizeof gCat[0].imdb, "tt1160419");
  snprintf(gCat[0].tipo, sizeof gCat[0].tipo, "movie");
  snprintf(gCat[0].titulo, sizeof gCat[0].titulo, "Duna");
  snprintf(gCat[0].genero, sizeof gCat[0].genero, "Ficção Científica");
  snprintf(gCat[0].meta, sizeof gCat[0].meta, "2021 · 155 min");
  snprintf(gCat[0].poster, sizeof gCat[0].poster, "https://img.local/duna-p.jpg");
  snprintf(gCat[0].backdrop, sizeof gCat[0].backdrop, "https://img.local/duna-b.jpg");
  snprintf(gCat[0].sinopse, sizeof gCat[0].sinopse, "Sinopse oficial do catálogo de Duna.");
  gCat[0].nota = 88;

  snprintf(gCat[1].imdb, sizeof gCat[1].imdb, "tt0816692");
  snprintf(gCat[1].tipo, sizeof gCat[1].tipo, "movie");
  snprintf(gCat[1].titulo, sizeof gCat[1].titulo, "Interestelar");
  snprintf(gCat[1].genero, sizeof gCat[1].genero, "Ficção Científica");
  snprintf(gCat[1].meta, sizeof gCat[1].meta, "2014 · 169 min");
  snprintf(gCat[1].poster, sizeof gCat[1].poster, "https://img.local/inter-p.jpg");
  snprintf(gCat[1].backdrop, sizeof gCat[1].backdrop, "https://img.local/inter-b.jpg");
  snprintf(gCat[1].sinopse, sizeof gCat[1].sinopse, "Sinopse oficial do catálogo de Interestelar.");
  gCat[1].nota = 90;

  snprintf(gCat[2].imdb, sizeof gCat[2].imdb, "tt5753856");
  snprintf(gCat[2].tipo, sizeof gCat[2].tipo, "series");
  snprintf(gCat[2].titulo, sizeof gCat[2].titulo, "Dark");
  snprintf(gCat[2].genero, sizeof gCat[2].genero, "Mistério");
  snprintf(gCat[2].meta, sizeof gCat[2].meta, "2017 · 3 temporadas");
  snprintf(gCat[2].poster, sizeof gCat[2].poster, "https://img.local/dark-p.jpg");
  snprintf(gCat[2].backdrop, sizeof gCat[2].backdrop, "https://img.local/dark-b.jpg");
  snprintf(gCat[2].sinopse, sizeof gCat[2].sinopse, "Sinopse oficial do catálogo de Dark.");
  gCat[2].nota = 95;

  snprintf(gCat[3].imdb, sizeof gCat[3].imdb, "tt9990001");
  snprintf(gCat[3].tipo, sizeof gCat[3].tipo, "movie");
  snprintf(gCat[3].titulo, sizeof gCat[3].titulo, "Terror Proibido");
  snprintf(gCat[3].genero, sizeof gCat[3].genero, "Terror");
  snprintf(gCat[3].classificacao, sizeof gCat[3].classificacao, "18");
  snprintf(gCat[3].meta, sizeof gCat[3].meta, "2020 · 95 min");
  gCat[3].nota = 70;
  gCatRev = 1;
}

int cat_n(void) { return TEST_CAT_N; }
unsigned cat_revisao(void) { return gCatRev; }
int cat_indice_por_imdb(const char *imdb) {
  if (!imdb || !imdb[0]) return -1;
  for (int i = 0; i < TEST_CAT_N; i++)
    if (gCatPresente[i] && !strcmp(gCat[i].imdb, imdb)) return i;
  return -1;
}
int cat_copiar_item(int indice, CatItem *saida) {
  if (!saida || indice < 0 || indice >= TEST_CAT_N || !gCatPresente[indice]) return 0;
  *saida = gCat[indice];
  return 1;
}
int cat_copiar_por_id(const char *id, const char *tipo, CatItem *saida) {
  if (!id || !saida) return 0;
  for (int i = 0; i < TEST_CAT_N; i++) {
    if (!gCatPresente[i] || strcmp(gCat[i].imdb, id)) continue;
    if (tipo && tipo[0] && strcmp(gCat[i].tipo, tipo)) continue;
    *saida = gCat[i];
    return 1;
  }
  return 0;
}

// ------------------------------------------------------------ mock rede ------
static pthread_mutex_t gRedeM = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t  gRedeCond = PTHREAD_COND_INITIALIZER;
static int   gMockCalls = 0;
static int   gMockErr = REDE_OK;
static int   gMockStatus = 200;
static char  gMockResp[8192];
static int   gMockSegurar = 0;
static int   gMockEntrou = 0;
static int   gMockLiberar = 0;
static _Atomic int gMockParado = 0;

static char  gLastUrl[256];
static char  gLastCab[6][700];
static int   gLastNCab = 0;
static char  gLastBody[8192];
static int   gLastSeguir = -1;
static int   gLastTlsPessoal = -1;
static size_t gLastMaxBytes = 0;
static unsigned gLastPrazoMs = 0;

static void mockReset(void) {
  pthread_mutex_lock(&gRedeM);
  gMockCalls = 0;
  gMockErr = REDE_OK;
  gMockStatus = 200;
  gMockResp[0] = 0;
  gMockSegurar = 0;
  gMockEntrou = 0;
  gMockLiberar = 0;
  gMockParado = 0;
  gLastUrl[0] = 0;
  memset(gLastCab, 0, sizeof gLastCab);
  gLastNCab = 0;
  gLastBody[0] = 0;
  gLastSeguir = -1;
  gLastTlsPessoal = -1;
  gLastMaxBytes = 0;
  gLastPrazoMs = 0;
  pthread_mutex_unlock(&gRedeM);
  gRecCabCalls = 0;
  gNvUrlCalls = 0;
  gTrakt401Calls = 0;
}

int rede_pedir(const RedePedido *p, RedeResposta *r) {
  int abortado = 0;
  memset(r, 0, sizeof *r);

  pthread_mutex_lock(&gRedeM);
  gMockCalls++;
  if (p && p->url) snprintf(gLastUrl, sizeof gLastUrl, "%s", p->url);
  gLastNCab = 0;
  if (p && p->cabecalhos) {
    for (int i = 0; p->cabecalhos[i] && i < 6; i++)
      snprintf(gLastCab[gLastNCab++], sizeof gLastCab[0], "%s", p->cabecalhos[i]);
  }
  if (p && p->corpo && p->n_corpo > 0) {
    size_t cp = p->n_corpo < sizeof gLastBody - 1 ? p->n_corpo : sizeof gLastBody - 1;
    memcpy(gLastBody, p->corpo, cp);
    gLastBody[cp] = 0;
  } else {
    gLastBody[0] = 0;
  }
  gLastSeguir = p ? p->seguir : -1;
  gLastTlsPessoal = p ? p->tls_pessoal : -1;
  gLastMaxBytes = p ? p->max_bytes : 0;
  gLastPrazoMs = p ? p->prazo_ms : 0;

  if (gMockSegurar) {
    gMockEntrou = 1;
    pthread_cond_broadcast(&gRedeCond);
    while (!gMockLiberar) {
      if (p && p->parar && p->parar(p->parar_usuario)) {
        abortado = 1;
        gMockParado = 1;
        break;
      }
      pthread_mutex_unlock(&gRedeM);
      struct timespec ts = { 0, 5000000L };
      nanosleep(&ts, NULL);
      pthread_mutex_lock(&gRedeM);
    }
  }
  int err = abortado ? REDE_CANCELADO : gMockErr;
  int st = gMockStatus;
  char respCopy[8192];
  snprintf(respCopy, sizeof respCopy, "%s", gMockResp);
  pthread_mutex_unlock(&gRedeM);

  r->erro = err;
  r->status = st;
  if (err == REDE_OK && respCopy[0]) {
    size_t n = strlen(respCopy);
    r->corpo = (char *)malloc(n + 1);
    assert(r->corpo != NULL);
    memcpy(r->corpo, respCopy, n + 1);
    r->n_corpo = n;
  }
  return err == REDE_OK;
}

void rede_resposta_limpar(RedeResposta *r) {
  if (!r) return;
  free(r->corpo);
  memset(r, 0, sizeof *r);
}

static int temCabecalho(const char *prefixo) {
  size_t l = strlen(prefixo);
  for (int i = 0; i < gLastNCab; i++) {
    if (!strncmp(gLastCab[i], prefixo, l)) return 1;
  }
  return 0;
}

static SenseEstado esperarPronto(SenseResposta *out) {
  for (int i = 0; i < 400; i++) {
    SenseEstado st = senseacao_estado(out);
    if (st == SENSE_EST_PRONTO || st == SENSE_EST_ERRO) return st;
    struct timespec ts = { 0, 5000000L };
    nanosleep(&ts, NULL);
  }
  return senseacao_estado(out);
}

static int temBlocoFallbackLocal(const SenseResposta *r) {
  if (!r) return 0;
  if (strstr(r->fala, FT_SENSE_BYOK_RESPOSTA_LOCAL)) return 1;
  for (int i = 0; i < r->nBlocos; i++) {
    if (r->blocos[i].tipo == SENSE_B_TEXTO &&
        strstr(r->blocos[i].corpo, FT_SENSE_BYOK_RESPOSTA_LOCAL))
      return 1;
  }
  return 0;
}

static int rodarCurl(const char *args, char *out, size_t cap) {
  char cmd[1200];
  FILE *f;
  size_t tot = 0;
  int rc;
  snprintf(cmd, sizeof cmd, "curl -sS %s 2>&1", args);
  f = popen(cmd, "r");
  assert(f != NULL);
  while (tot + 1 < cap) {
    size_t rd = fread(out + tot, 1, cap - 1 - tot, f);
    if (!rd) break;
    tot += rd;
  }
  out[tot] = 0;
  rc = pclose(f);
  return WIFEXITED(rc) ? WEXITSTATUS(rc) : -1;
}

// ------------------------------------------------------------------ testes ---
static void testeArmazenamentoEIpc(void) {
  char path[512], ipcPath[512], tmpA[512], tmpB[512], buf[600];
  struct stat st;
  uint64_t rev0, rev1;
  char k512[513], k513[514];
  int leu = 0;

  assert(sensebyok_disponivel() == 1);
  gPersistente = 0;
  assert(sensebyok_disponivel() == 0);
  gPersistente = 1;
  assert(sensebyok_disponivel() == 1);

  assert(sensebyok_provedor() == SENSE_BYOK_SERVIDOR);
  assert(!sensebyok_chave_valida(""));
  assert(!sensebyok_chave_valida("abc def"));
  assert(!sensebyok_chave_valida("abc\ndef"));
  assert(!sensebyok_chave_valida("abc\rdef"));
  assert(!sensebyok_chave_valida("abc\x07"));
  memset(k512, 'a', 512); k512[512] = 0;
  memset(k513, 'a', 513); k513[513] = 0;
  assert(sensebyok_chave_valida(k512));
  assert(!sensebyok_chave_valida(k513));

  rev0 = sensebyok_revisao();
  assert(sensebyok_definir_provedor(SENSE_BYOK_GEMINI) == 1);
  assert(sensebyok_definir_chave(SENSE_BYOK_GEMINI, "AIza-SENTINEL-ALPHA-01") == 1);
  assert(sensebyok_revisao() > rev0);
  assert(dados_caminho(path, sizeof path, "sense-byok.txt"));
  assert(stat(path, &st) == 0);
  assert((st.st_mode & 0777) == 0600);

  // Mascara fixa: independente do tamanho da chave, igual e sem caracteres da chave.
  assert(sensebyok_definir_chave(SENSE_BYOK_OPENAI, "short") == 1);
  assert(strcmp(sensebyok_mascara(SENSE_BYOK_GEMINI), sensebyok_mascara(SENSE_BYOK_OPENAI)) == 0);
  assert(sensebyok_mascara(SENSE_BYOK_GEMINI)[0] != 0);
  assert(strstr(sensebyok_mascara(SENSE_BYOK_GEMINI), "ALPHA") == NULL);
  assert(strstr(sensebyok_mascara(SENSE_BYOK_OPENAI), "short") == NULL);

  // Recarga do arquivo privado 0600.
  assert(sensebyok_carregar() == 1);
  assert(sensebyok_provedor() == SENSE_BYOK_GEMINI);
  assert(sensebyok_tem_chave(SENSE_BYOK_GEMINI) == 1);
  assert(sensebyok_copiar_chave_interna(SENSE_BYOK_GEMINI, buf, sizeof buf, &rev1) == 1);
  assert(strcmp(buf, "AIza-SENTINEL-ALPHA-01") == 0);

  // Rejeita modo 0644 e UID diferente e symlink O_NOFOLLOW.
  assert(chmod(path, 0644) == 0);
  assert(sensebyok_carregar() == 0);
  assert(sensebyok_tem_chave(SENSE_BYOK_GEMINI) == 0);
  assert(chmod(path, 0600) == 0);
  assert(sensebyok_carregar() == 1);
  sensebyok_teste_uid_forcado(99999L);
  assert(sensebyok_carregar() == 0);
  sensebyok_teste_uid_forcado(-1L);
  assert(sensebyok_carregar() == 1);

  assert(unlink(path) == 0);
  assert(symlink("/etc/passwd", path) == 0);
  assert(sensebyok_carregar() == 0);
  assert(unlink(path) == 0);

  // Gravar com k512 + limpar temporarios em reset.
  assert(sensebyok_definir_provedor(SENSE_BYOK_GROQ) == 1);
  assert(sensebyok_definir_chave(SENSE_BYOK_GROQ, k512) == 1);
  assert(sensebyok_apagar_chave(SENSE_BYOK_OPENAI) == 1);
  assert(sensebyok_tem_chave(SENSE_BYOK_OPENAI) == 0);

  assert(dados_caminho(tmpA, sizeof tmpA, "sense-byok.txt.tmp.123456"));
  assert(dados_caminho(tmpB, sizeof tmpB, "sense-byok.tmp.abcdef"));
  FILE *fa = fopen(tmpA, "w"); assert(fa); fputs("tmp", fa); fclose(fa);
  FILE *fb = fopen(tmpB, "w"); assert(fb); fputs("tmp", fb); fclose(fb);
  assert(sensebyok_ipc_abrir() == 1);
  assert(sensebyok_ipc_caminho(ipcPath, sizeof ipcPath) == 1);
  assert(stat(ipcPath, &st) == 0 && (st.st_mode & 0777) == 0600);

  sensebyok_esquecer_tudo();
  assert(access(path, F_OK) != 0);
  assert(access(ipcPath, F_OK) != 0);
  assert(access(tmpA, F_OK) != 0);
  assert(access(tmpB, F_OK) != 0);
  assert(sensebyok_provedor() == SENSE_BYOK_SERVIDOR);
  assert(sensebyok_tem_chave(SENSE_BYOK_GROQ) == 0);

  // IPC: rejeita CR/LF, modo 0644, symlink ELOOP, UID alheio; aceita 1 vez.
  assert(sensebyok_ipc_abrir() == 1);
  assert(sensebyok_ipc_caminho(ipcPath, sizeof ipcPath) == 1);
  FILE *fi = fopen(ipcPath, "w"); assert(fi); fputs("sk-bad\nline", fi); fclose(fi);
  assert(sensebyok_ipc_consumir(SENSE_BYOK_OPENAI, &leu) == -1 && leu == 1);
  assert(access(ipcPath, F_OK) != 0);

  assert(sensebyok_ipc_abrir() == 1);
  fi = fopen(ipcPath, "w"); assert(fi); fputs("sk-mode-bad", fi); fclose(fi);
  assert(chmod(ipcPath, 0644) == 0);
  assert(sensebyok_ipc_consumir(SENSE_BYOK_OPENAI, &leu) == -1 && leu == 1);
  assert(access(ipcPath, F_OK) != 0);

  assert(sensebyok_ipc_abrir() == 1);
  assert(unlink(ipcPath) == 0);
  assert(symlink("/etc/hosts", ipcPath) == 0);
  assert(sensebyok_ipc_consumir(SENSE_BYOK_OPENAI, &leu) == -1 && leu == 1);
  assert(lstat(ipcPath, &st) != 0);

  assert(sensebyok_ipc_abrir() == 1);
  fi = fopen(ipcPath, "w"); assert(fi); fputs("sk-uid-bad", fi); fclose(fi);
  sensebyok_teste_uid_forcado(99999L);
  assert(sensebyok_ipc_consumir(SENSE_BYOK_OPENAI, &leu) == -1 && leu == 1);
  sensebyok_teste_uid_forcado(-1L);

  assert(sensebyok_ipc_abrir() == 1);
  fi = fopen(ipcPath, "w"); assert(fi); fputs("sk-ipc-valido-777", fi); fclose(fi);
  assert(sensebyok_ipc_consumir(SENSE_BYOK_OPENAI, &leu) == 1 && leu == 1);
  assert(access(ipcPath, F_OK) != 0);
  assert(sensebyok_ipc_ativo() == 0);
  assert(sensebyok_tem_chave(SENSE_BYOK_OPENAI) == 1);
  assert(sensebyok_copiar_chave_interna(SENSE_BYOK_OPENAI, buf, sizeof buf, &rev1) == 1);
  assert(strcmp(buf, "sk-ipc-valido-777") == 0);
  sensebyok_esquecer_tudo();
}

static void testeHttpsPareamento(void) {
  Qr qr;
  char url[128], origOk[96], origRuim[96], args[1024], out[16384], keyOut[256];
  int porta, rc;

  assert(celular_segredo_disponivel() == 1);
  assert(celular_abrir_segredo("Chave da API") == 1);
  snprintf(url, sizeof url, "%s", celular_url());
  porta = celular_porta();
  assert(strncmp(url, "https://127.0.0.1:", 18) == 0);
  assert(porta > 0);
  assert(qr_gerar(&qr, url) == 1 && qr.lado > 0);

  // HTTP plano no mesmo socket TLS deve falhar.
  snprintf(args, sizeof args, "--max-time 2 http://127.0.0.1:%d/teste", porta);
  rc = rodarCurl(args, out, sizeof out);
  assert(rc != 0);

  // HTTPS GET verifica cabecalhos de seguranca e <input type=password>.
  snprintf(args, sizeof args, "-k --max-time 3 -i %s", url);
  rc = rodarCurl(args, out, sizeof out);
  assert(rc == 0);
  assert(strstr(out, "200 OK") != NULL);
  assert(strstr(out, "Cache-Control: no-store") != NULL);
  assert(strstr(out, "Referrer-Policy: same-origin") != NULL);
  assert(strstr(out, "default-src 'none'") != NULL);
  assert(strstr(out, "form-action 'self'") != NULL);
  assert(strstr(out, "frame-ancestors 'none'") != NULL);
  assert(strstr(out, "<input type=password") != NULL);
  assert(strstr(out, "<script") == NULL);

  // Origin HTTP (esquema errado) ou de terceiro deve retornar 403.
  snprintf(origRuim, sizeof origRuim, "http://127.0.0.1:%d", porta);
  snprintf(args, sizeof args, "-k --max-time 3 -o /dev/null -w '%%{http_code}' -H 'Origin: %s' --data-urlencode 't=sk-x' %s",
           origRuim, url);
  rc = rodarCurl(args, out, sizeof out);
  assert(rc == 0 && strcmp(out, "403") == 0);

  snprintf(args, sizeof args, "-k --max-time 3 -o /dev/null -w '%%{http_code}' -H 'Origin: https://evil.test' --data-urlencode 't=sk-x' %s",
           url);
  rc = rodarCurl(args, out, sizeof out);
  assert(rc == 0 && strcmp(out, "403") == 0);

  // POST valido com Origin HTTPS entrega a chave e fecha o servidor (uso unico), sem eco no HTML.
  snprintf(origOk, sizeof origOk, "https://127.0.0.1:%d", porta);
  snprintf(args, sizeof args, "-k --max-time 3 -i -H 'Origin: %s' --data-urlencode 't=sk-ant-tls-pareado-8811' %s",
           origOk, url);
  rc = rodarCurl(args, out, sizeof out);
  assert(rc == 0);
  assert(strstr(out, "200 OK") != NULL);
  assert(strstr(out, "sk-ant-tls-pareado-8811") == NULL);
  assert(celular_estado() == CEL_RECEBIDO);
  assert(celular_pegar(keyOut, sizeof keyOut) == 1);
  assert(strcmp(keyOut, "sk-ant-tls-pareado-8811") == 0);

  // Uso unico: segunda chamada falha apos fechamento do servidor.
  for (int i = 0; i < 40 && celular_conectado(); i++) {
    struct timespec ts = { 0, 10000000L };
    nanosleep(&ts, NULL);
  }
  snprintf(args, sizeof args, "-k --max-time 2 %s", url);
  rc = rodarCurl(args, out, sizeof out);
  assert(rc != 0);
  celular_fechar();

  // Expiracao curta transita para CEL_EXPIROU.
  celular_teste_validade_s(1);
  assert(celular_abrir_segredo("Chave da API") == 1);
  for (int i = 0; i < 40; i++) {
    if (celular_estado() == CEL_EXPIROU) break;
    struct timespec ts = { 0, 100000000L };
    nanosleep(&ts, NULL);
  }
  assert(celular_estado() == CEL_EXPIROU);
  celular_teste_validade_s(0);
  celular_fechar();
}

static void testeQuatroProvedores(void) {
  SenseResposta resp;

  initCatalogo();
  senseacao_iniciar();
  sensebyok_esquecer_tudo();
  gConsent = FAROL_CONSENT_SIM;
  gRedeCaps = REDE_CAP_CORPO;
  gPerfil = 1;
  gInfantil = 0;

  // 1) Gemini (inclui parte thought=true antes da resposta JSON real e bloco "titulos" + "ficha")
  mockReset();
  assert(sensebyok_definir_provedor(SENSE_BYOK_GEMINI) == 1);
  assert(sensebyok_definir_chave(SENSE_BYOK_GEMINI, "AIza-SENTINEL-GEM-001") == 1);
  snprintf(gMockResp, sizeof gMockResp,
    "{\"candidates\":[{\"content\":{\"parts\":[{\"thought\":true,\"text\":\"pensando...\"},"
    "{\"text\":\"{\\\"fala\\\":\\\"Sugestao direta para hoje.\\\",\\\"blocos\\\":["
    "{\\\"tipo\\\":\\\"titulos\\\",\\\"titulo\\\":\\\"Ficcao\\\",\\\"refs\\\":[\\\"r0\\\",\\\"r1\\\"]},"
    "{\\\"tipo\\\":\\\"ficha\\\",\\\"ref\\\":\\\"r2\\\",\\\"sinopse\\\":\\\"Texto do modelo\\\"}]}\"}]}}]}");
  assert(senseacao_pedir("algo de ficcao cientifica para ver hoje") != 0);
  assert(esperarPronto(&resp) == SENSE_EST_PRONTO);
  assert(gMockCalls == 1 && gRecCabCalls == 0 && gNvUrlCalls == 0 && gTrakt401Calls == 0);
  assert(strcmp(gLastUrl, "https://generativelanguage.googleapis.com/v1beta/models/gemini-2.5-flash:generateContent") == 0);
  assert(temCabecalho("x-goog-api-key: AIza-SENTINEL-GEM-001"));
  assert(strstr(gLastBody, "AIza-SENTINEL-GEM-001") == NULL);
  assert(strstr(gLastUrl, "AIza-SENTINEL-GEM-001") == NULL);
  assert(gLastSeguir == 0 && gLastTlsPessoal == 0 && gLastMaxBytes == 32768 && gLastPrazoMs <= 5500);
  assert(resp.usouServidor == 1 && strcmp(resp.intencao, "byok") == 0);
  assert(resp.nBlocos == 2);
  assert(resp.blocos[0].tipo == SENSE_B_TITULOS && resp.blocos[0].nTitulos == 2);
  assert(strcmp(resp.blocos[0].titulos[0].imdb, "tt1160419") == 0);
  assert(strcmp(resp.blocos[0].titulos[0].poster, "https://img.local/duna-p.jpg") == 0);
  assert(resp.blocos[1].tipo == SENSE_B_FICHA && resp.blocos[1].nTitulos == 1);
  assert(strcmp(resp.blocos[1].titulos[0].imdb, "tt5753856") == 0);
  assert(strcmp(resp.blocos[1].titulos[0].sinopse, "Sinopse oficial do catálogo de Dark.") == 0);
  // Catalogo proibido "Terror" NAO entra nos candidatos enviados.
  assert(strstr(gLastBody, "Terror Proibido") == NULL);

  // 2) OpenAI ("comparar")
  mockReset();
  assert(sensebyok_definir_provedor(SENSE_BYOK_OPENAI) == 1);
  assert(sensebyok_definir_chave(SENSE_BYOK_OPENAI, "sk-SENTINEL-OAI-002") == 1);
  snprintf(gMockResp, sizeof gMockResp,
    "{\"choices\":[{\"message\":{\"role\":\"assistant\",\"content\":"
    "\"```json\\n{\\\"fala\\\":\\\"Comparando os dois.\\\",\\\"blocos\\\":[{\\\"tipo\\\":\\\"comparar\\\",\\\"titulo\\\":\\\"Duna vs Interestelar\\\",\\\"veredito\\\":\\\"Dois otimos filmes\\\",\\\"refs\\\":[\\\"r0\\\",\\\"r1\\\"]}]}\\n```\"}}]}");
  assert(senseacao_pedir("vale mais Duna ou Interestelar hoje?") != 0);
  assert(esperarPronto(&resp) == SENSE_EST_PRONTO);
  assert(gMockCalls == 1 && gRecCabCalls == 0 && gNvUrlCalls == 0);
  assert(strcmp(gLastUrl, "https://api.openai.com/v1/chat/completions") == 0);
  assert(temCabecalho("Authorization: Bearer sk-SENTINEL-OAI-002"));
  assert(strstr(gLastBody, "\"model\":\"gpt-4o-mini\"") != NULL);
  assert(strstr(gLastBody, "sk-SENTINEL-OAI-002") == NULL);
  assert(resp.usouServidor == 1 && resp.nBlocos == 1 && resp.blocos[0].tipo == SENSE_B_COMPARAR);
  assert(resp.blocos[0].nTitulos == 2);

  // 3) Claude ("texto")
  mockReset();
  assert(sensebyok_definir_provedor(SENSE_BYOK_CLAUDE) == 1);
  assert(sensebyok_definir_chave(SENSE_BYOK_CLAUDE, "sk-ant-SENTINEL-CLD-003") == 1);
  snprintf(gMockResp, sizeof gMockResp,
    "{\"content\":[{\"type\":\"text\",\"text\":"
    "\"{\\\"fala\\\":\\\"Resposta do Claude.\\\",\\\"blocos\\\":[{\\\"tipo\\\":\\\"texto\\\",\\\"titulo\\\":\\\"Resumo\\\",\\\"corpo\\\":\\\"Explicacao simples do recurso.\\\"}],\\\"sugestoes\\\":[\\\"Ver Duna\\\",\\\"Ver Dark\\\"]}\"}]}");
  assert(senseacao_pedir("como funciona a lista de desejos no app?") != 0);
  assert(esperarPronto(&resp) == SENSE_EST_PRONTO);
  assert(gMockCalls == 1 && gRecCabCalls == 0 && gNvUrlCalls == 0);
  assert(strcmp(gLastUrl, "https://api.anthropic.com/v1/messages") == 0);
  assert(temCabecalho("x-api-key: sk-ant-SENTINEL-CLD-003"));
  assert(temCabecalho("anthropic-version: 2023-06-01"));
  assert(strstr(gLastBody, "\"model\":\"claude-haiku-4-5-20251001\"") != NULL);
  assert(strstr(gLastBody, "sk-ant-SENTINEL-CLD-003") == NULL);
  assert(resp.usouServidor == 1 && resp.blocos[0].tipo == SENSE_B_TEXTO);
  assert(resp.nSugestoes == 2 && strcmp(resp.sugestoes[0], "Ver Duna") == 0 &&
         strcmp(resp.sugestoes[1], "Ver Dark") == 0);

  // 4) Groq
  mockReset();
  assert(sensebyok_definir_provedor(SENSE_BYOK_GROQ) == 1);
  assert(sensebyok_definir_chave(SENSE_BYOK_GROQ, "gsk_SENTINEL_GRQ_004") == 1);
  snprintf(gMockResp, sizeof gMockResp,
    "{\"choices\":[{\"message\":{\"content\":"
    "\"{\\\"fala\\\":\\\"Boa escolha.\\\",\\\"blocos\\\":[{\\\"tipo\\\":\\\"titulos\\\",\\\"titulo\\\":\\\"Indicados\\\",\\\"refs\\\":[\\\"r1\\\"]}]}\"}}]}");
  assert(senseacao_pedir("me indica uma historia espacial boa") != 0);
  assert(esperarPronto(&resp) == SENSE_EST_PRONTO);
  assert(gMockCalls == 1 && gRecCabCalls == 0 && gNvUrlCalls == 0);
  assert(strcmp(gLastUrl, "https://api.groq.com/openai/v1/chat/completions") == 0);
  assert(temCabecalho("Authorization: Bearer gsk_SENTINEL_GRQ_004"));
  assert(strstr(gLastBody, "\"model\":\"llama-3.3-70b-versatile\"") != NULL);
  assert(strstr(gLastBody, "gsk_SENTINEL_GRQ_004") == NULL);
  assert(resp.usouServidor == 1 && resp.blocos[0].titulos[0].catIndice == 1);
}

static void assertFallbackPedido(const char *frase, int esperadoCalls) {
  SenseResposta resp;
  assert(senseacao_pedir(frase) != 0);
  assert(esperarPronto(&resp) == SENSE_EST_PRONTO);
  assert(gMockCalls == esperadoCalls);
  assert(gNvUrlCalls == 0 && gRecCabCalls == 0 && gTrakt401Calls == 0);
  assert(resp.usouServidor == 0);
  assert(temBlocoFallbackLocal(&resp));
  for (int i = 0; i < resp.nBlocos; i++)
    assert(resp.blocos[i].tipo != SENSE_B_ACAO);
}

static void testeFallbacksEValidacao(void) {
  // Chave ausente nao bate na rede nem no servidor Nuvio.
  mockReset();
  sensebyok_esquecer_tudo();
  assert(sensebyok_definir_provedor(SENSE_BYOK_OPENAI) == 1);
  assertFallbackPedido("quero um filme leve para ver agora", 0);

  // Transporte sem REDE_CAP_CORPO.
  mockReset();
  assert(sensebyok_definir_chave(SENSE_BYOK_OPENAI, "sk-teste-fallback") == 1);
  gRedeCaps = REDE_CAP_JOB;
  assertFallbackPedido("quero um filme leve para ver agora", 0);
  gRedeCaps = REDE_CAP_CORPO;

  // HTTP 302, 401 (nao dispara trakt_http_recusada), 403, 429, limite de corpo.
  const int codes[4] = { 302, 401, 403, 429 };
  for (int i = 0; i < 4; i++) {
    mockReset();
    gMockStatus = codes[i];
    snprintf(gMockResp, sizeof gMockResp, "{\"error\":\"x\"}");
    assertFallbackPedido("me recomenda algo para hoje", 1);
  }
  mockReset();
  gMockErr = REDE_LIMITE_CORPO;
  assertFallbackPedido("me recomenda algo para hoje", 1);

  // Payloads invalidos / maliciosos do modelo.
  const char *ruins[] = {
    "{\"choices\":[{\"message\":{\"content\":\"{\\\"fala\\\":\\\"incompleto\\\"\"}}]}",
    "{\"choices\":[{\"message\":{\"content\":\"{\\\"fala\\\":\\\"tome\\\",\\\"blocos\\\":[{\\\"tipo\\\":\\\"acao\\\",\\\"comando\\\":\\\"mudar\\\"}]}\"}}]}",
    "{\"choices\":[{\"message\":{\"content\":\"{\\\"fala\\\":\\\"clique https://evil.test\\\",\\\"blocos\\\":[{\\\"tipo\\\":\\\"texto\\\",\\\"corpo\\\":\\\"ok\\\"}]}\"}}]}",
    "{\"choices\":[{\"message\":{\"content\":\"{\\\"fala\\\":\\\"veja WWW.EVIL.TEST\\\",\\\"blocos\\\":[{\\\"tipo\\\":\\\"texto\\\",\\\"corpo\\\":\\\"ok\\\"}]}\"}}]}",
    "{\"choices\":[{\"message\":{\"content\":\"{\\\"fala\\\":\\\"oi\\\",\\\"blocos\\\":[{\\\"tipo\\\":\\\"texto\\\",\\\"corpo\\\":\\\"javascript:alert(1)\\\"}]}\"}}]}",
    "{\"choices\":[{\"message\":{\"content\":\"{\\\"fala\\\":\\\"indicando\\\",\\\"blocos\\\":[{\\\"tipo\\\":\\\"titulos\\\",\\\"refs\\\":[\\\"r99\\\"]}]}\"}}]}"
  };
  for (size_t i = 0; i < sizeof ruins / sizeof *ruins; i++) {
    mockReset();
    snprintf(gMockResp, sizeof gMockResp, "%s", ruins[i]);
    assertFallbackPedido("me indica algo bom hoje", 1);
  }
}

static void esperarEntradaWorker(void) {
  pthread_mutex_lock(&gRedeM);
  while (!gMockEntrou) pthread_cond_wait(&gRedeCond, &gRedeM);
  pthread_mutex_unlock(&gRedeM);
}

static void testeCancelamentoERevisao(void) {
  SenseResposta resp;
  uint64_t g;

  initCatalogo();
  gConsent = FAROL_CONSENT_SIM;
  gPerfil = 1;
  gRedeCaps = REDE_CAP_CORPO;

  // A) Trocar de provedor durante pedido cancela e descarta resposta.
  mockReset();
  assert(sensebyok_definir_provedor(SENSE_BYOK_OPENAI) == 1);
  assert(sensebyok_definir_chave(SENSE_BYOK_OPENAI, "sk-cancel-a") == 1);
  assert(sensebyok_definir_provedor(SENSE_BYOK_CLAUDE) == 1);
  assert(sensebyok_definir_chave(SENSE_BYOK_CLAUDE, "sk-ant-cancel-a") == 1);
  assert(sensebyok_definir_provedor(SENSE_BYOK_OPENAI) == 1);
  gMockSegurar = 1;
  snprintf(gMockResp, sizeof gMockResp,
    "{\"choices\":[{\"message\":{\"content\":\"{\\\"fala\\\":\\\"tarde\\\",\\\"blocos\\\":[{\\\"tipo\\\":\\\"texto\\\",\\\"corpo\\\":\\\"tarde\\\"}]}\"}}]}");
  g = senseacao_pedir("recomende um filme de drama hoje");
  assert(g != 0);
  esperarEntradaWorker();
  assert(sensebyok_definir_provedor(SENSE_BYOK_CLAUDE) == 1);
  for (int i = 0; i < 60 && !gMockParado; i++) {
    struct timespec ts = { 0, 5000000L };
    nanosleep(&ts, NULL);
  }
  assert(gMockParado == 1);
  senseacao_cancelar();
  assert(senseacao_estado(&resp) == SENSE_EST_LIVRE);

  // B) Revogar consentimento durante pedido aborta imediatamente.
  mockReset();
  gMockSegurar = 1;
  g = senseacao_pedir("recomende uma serie misteriosa");
  assert(g != 0);
  esperarEntradaWorker();
  gConsent = FAROL_CONSENT_SO_TV;
  for (int i = 0; i < 60 && !gMockParado; i++) {
    struct timespec ts = { 0, 5000000L };
    nanosleep(&ts, NULL);
  }
  assert(gMockParado == 1);
  senseacao_cancelar();
  gConsent = FAROL_CONSENT_SIM;

  // C) Alterar revisao do catalogo removendo item referenciado "r0" invalida na thread principal.
  mockReset();
  assert(sensebyok_definir_provedor(SENSE_BYOK_OPENAI) == 1);
  gMockSegurar = 1;
  snprintf(gMockResp, sizeof gMockResp,
    "{\"choices\":[{\"message\":{\"content\":\"{\\\"fala\\\":\\\"Duna!\\\",\\\"blocos\\\":[{\\\"tipo\\\":\\\"titulos\\\",\\\"titulo\\\":\\\"Escolha\\\",\\\"refs\\\":[\\\"r0\\\"]}]}\"}}]}");
  assert(senseacao_pedir("quero um titulo epico de ficcao") != 0);
  esperarEntradaWorker();
  gCatPresente[0] = 0;
  gCatRev++;
  pthread_mutex_lock(&gRedeM);
  gMockLiberar = 1;
  pthread_cond_broadcast(&gRedeCond);
  pthread_mutex_unlock(&gRedeM);
  assert(esperarPronto(&resp) == SENSE_EST_PRONTO);
  assert(temBlocoFallbackLocal(&resp));
  assert(resp.blocos[0].tipo != SENSE_B_TITULOS || resp.blocos[0].nTitulos == 0 ||
         strcmp(resp.blocos[0].titulos[0].imdb, "tt1160419") != 0);
}

static void testeEnvelopeComDozeCandidatos(void) {
  SenseByokCandidato candidatos[SENSE_BYOK_CAND_MAX] = {0};
  SenseByokReq req;
  char restricoes[920];
  for (int i = 0; i < SENSE_BYOK_CAND_MAX; i++) {
    snprintf(candidatos[i].ref, sizeof candidatos[i].ref, "r%u", (unsigned)i);
    memset(candidatos[i].titulo, '"', 90);
    memcpy(candidatos[i].titulo + 90, " ação final", sizeof " ação final");
  }
  assert(sensebyok_montar_envelope(SENSE_BYOK_OPENAI, "chave-teste-123456",
                                   "filmes para hoje", "pt-BR", "{}",
                                   candidatos, SENSE_BYOK_CAND_MAX, &req));
  const char *msg = js_array(req.corpo, NULL, "messages");
  char prompt[6144];
  assert(msg && js_texto(msg, js_fim(msg), "content", prompt, sizeof prompt));
  const char *lista = strstr(prompt, "Candidatos:[");
  assert(lista);
  const char *candidato = lista + sizeof "Candidatos:[" - 1;
  for (int i = 0; i < SENSE_BYOK_CAND_MAX; i++) {
    char ref[8], titulo[160];
    const char *fim = js_fim(candidato);
    assert(fim && js_texto(candidato, fim, "ref", ref, sizeof ref) &&
           js_texto(candidato, fim, "titulo", titulo, sizeof titulo));
    assert(!strcmp(ref, candidatos[i].ref) && !strcmp(titulo, candidatos[i].titulo));
    assert(*fim == (i + 1 == SENSE_BYOK_CAND_MAX ? ']' : ','));
    candidato = fim + 1;
  }
  assert(!*candidato);

  memset(restricoes, '\\', sizeof restricoes - 1);
  restricoes[sizeof restricoes - 1] = 0;
  assert(!sensebyok_montar_envelope(SENSE_BYOK_OPENAI, "chave-teste-123456",
                                    "filmes para hoje", "pt-BR", restricoes,
                                    candidatos, SENSE_BYOK_CAND_MAX, &req));
  assert(req.nCorpo == 0 && !req.corpo[0]);
}

int main(void) {
  char tmpl[] = "/tmp/nv-sensebyok-XXXXXX";
  assert(mkdtemp(tmpl) != NULL);
  snprintf(gDir, sizeof gDir, "%s", tmpl);
  assert(chmod(gDir, 0700) == 0);

  testeArmazenamentoEIpc();
  testeHttpsPareamento();
  testeQuatroProvedores();
  testeFallbacksEValidacao();
  testeEnvelopeComDozeCandidatos();
  testeCancelamentoERevisao();

  senseacao_encerrar();
  sensebyok_esquecer_tudo();
  rmdir(gDir);
  printf("PASS: sense_byok (storage 0600, IPC, HTTPS/TLS, 4 provedores, fallbacks, cancelamento)\n");
  return 0;
}
