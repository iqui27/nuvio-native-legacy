#if defined(__APPLE__) && !defined(_DARWIN_C_SOURCE)
#define _DARWIN_C_SOURCE 1
#endif
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif
#if defined(__APPLE__) && !defined(_DARWIN_C_SOURCE)
#define _DARWIN_C_SOURCE   // O_NOFOLLOW fica oculto sob _POSIX_C_SOURCE no macOS.
#endif
// NUVIO SENSE — BYOK local: arquivo privado 0600, canal IPC e adaptadores HTTPS (Onda 3 F1).
// Sem armazenamento local por fio; zero logs de chave, URL privada ou segredo.
#include "sensebyok.h"
#include "js.h"

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#if defined(__APPLE__) && (defined(__GNUC__) || defined(__clang__))
#define NV_WEAK_ATTR __attribute__((weak_import))
#elif defined(__GNUC__) || defined(__clang__)
#define NV_WEAK_ATTR __attribute__((weak))
#else
#define NV_WEAK_ATTR
#endif

extern NV_WEAK_ATTR int         dados_caminho(char *dst, int cap, const char *nome);
extern NV_WEAK_ATTR const char *dados_dir(void);
extern NV_WEAK_ATTR void        dados_fs_travar(void);
extern NV_WEAK_ATTR void        dados_fs_liberar(void);
extern NV_WEAK_ATTR void        dados_marcar_sujo(int leve);
extern NV_WEAK_ATTR int         dados_persistente(void);

#define SB_ARQ_NOME     "sense-byok.txt"
#define SB_IPC_NOME     "sense-byok-ipc.secret"
#define SB_MASCARA_FIXA "\xE2\x80\xA2\xE2\x80\xA2\xE2\x80\xA2\xE2\x80\xA2" \
                        "\xE2\x80\xA2\xE2\x80\xA2\xE2\x80\xA2\xE2\x80\xA2" \
                        "\xE2\x80\xA2\xE2\x80\xA2\xE2\x80\xA2\xE2\x80\xA2"

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static SenseByokProvedor provedorAtual = SENSE_BYOK_SERVIDOR;
static char chaves[SENSE_BYOK_N][SENSE_BYOK_CHAVE_MAX + 1];
static uint64_t revisaoAtual = 1;
static int ipcAtivo = 0;
static long uidForcado = -1;

static void zerarSegredoMem(void *p, size_t n) {
  volatile unsigned char *vp = (volatile unsigned char *)p;
  if (!vp || n == 0) return;
  while (n--) *vp++ = 0;
}

static void copiarTxt(char *dst, size_t cap, const char *src) {
  size_t n;
  if (!dst || !cap) return;
  if (!src) { dst[0] = 0; return; }
  n = strlen(src);
  if (n >= cap) n = cap - 1;
  if (n) memcpy(dst, src, n);
  dst[n] = 0;
}

static uid_t uidEsperado(void) {
  return uidForcado >= 0 ? (uid_t)uidForcado : geteuid();
}

void sensebyok_teste_uid_forcado(long uid) {
  pthread_mutex_lock(&trava);
  uidForcado = uid;
  pthread_mutex_unlock(&trava);
}

int sensebyok_chave_valida(const char *chave) {
  size_t i;
  if (!chave || !chave[0]) return 0;
  for (i = 0; chave[i]; i++) {
    unsigned char c = (unsigned char)chave[i];
    if (i >= SENSE_BYOK_CHAVE_MAX) return 0;
    if (c <= ' ' || c == 0x7F) return 0;
  }
  return i >= 1 && i <= SENSE_BYOK_CHAVE_MAX;
}

int sensebyok_disponivel(void) {
#ifdef __EMSCRIPTEN__
  return 0;
#else
  char tmp[640];
  if (!dados_caminho || !dados_caminho(tmp, (int)sizeof tmp, SB_ARQ_NOME)) return 0;
  if (dados_persistente && !dados_persistente()) return 0;
  return 1;
#endif
}

static int montarCaminho(const char *nome, char *dst, size_t cap) {
  if (!dados_caminho || !dst || !cap) return 0;
  return dados_caminho(dst, (int)cap, nome) != 0;
}

static int escreverTudoFd(int fd, const char *buf, size_t n) {
  size_t off = 0;
  while (off < n) {
    ssize_t w = write(fd, buf + off, n - off);
    if (w < 0) {
      if (errno == EINTR) continue;
      return 0;
    }
    if (w == 0) return 0;
    off += (size_t)w;
  }
  return 1;
}

static int gravarEstadoSemTrava(SenseByokProvedor prov,
                                const char mat[SENSE_BYOK_N][SENSE_BYOK_CHAVE_MAX + 1]) {
  char path[640], tmp[680], buf[4096];
  int fd, ok = 0, u = 0, k;
  if (!montarCaminho(SB_ARQ_NOME, path, sizeof path)) return 0;
  k = snprintf(buf, sizeof buf, "SB 1\nprovedor=%d\n", (int)prov);
  if (k < 0 || (size_t)k >= sizeof buf) {
    zerarSegredoMem(buf, sizeof buf);
    return 0;
  }
  u = k;
  for (int i = 1; i < SENSE_BYOK_N; i++) {
    if (!mat[i][0]) continue;
    k = snprintf(buf + u, sizeof buf - (size_t)u, "k%d=%s\n", i, mat[i]);
    if (k < 0 || (size_t)k >= sizeof buf - (size_t)u) {
      zerarSegredoMem(buf, sizeof buf);
      return 0;
    }
    u += k;
  }

  if (snprintf(tmp, sizeof tmp, "%s.tmp.XXXXXX", path) >= (int)sizeof tmp) {
    zerarSegredoMem(buf, sizeof buf);
    return 0;
  }
  if (dados_fs_travar) dados_fs_travar();
  fd = mkstemp(tmp);
  if (fd >= 0) {
    ok = (fchmod(fd, 0600) == 0) && escreverTudoFd(fd, buf, (size_t)u);
    if (close(fd) != 0) ok = 0;
    if (ok && rename(tmp, path) != 0) ok = 0;
    if (!ok) unlink(tmp);
  }
  if (dados_fs_liberar) dados_fs_liberar();
  zerarSegredoMem(buf, sizeof buf);
  if (ok && dados_marcar_sujo) dados_marcar_sujo(0);
  return ok;
}

static void limparEstadoSemTrava(void) {
  provedorAtual = SENSE_BYOK_SERVIDOR;
  zerarSegredoMem(chaves, sizeof chaves);
}

int sensebyok_carregar(void) {
  char path[640], buf[8192];
  SenseByokProvedor novoProv = SENSE_BYOK_SERVIDOR;
  char novasChaves[SENSE_BYOK_N][SENSE_BYOK_CHAVE_MAX + 1];
  struct stat st;
  int fd;
  ssize_t rd = 0;
  size_t total = 0;

  if (!sensebyok_disponivel()) {
    pthread_mutex_lock(&trava);
    limparEstadoSemTrava();
    revisaoAtual++;
    pthread_mutex_unlock(&trava);
    return 0;
  }
  if (!montarCaminho(SB_ARQ_NOME, path, sizeof path)) return 0;

  fd = open(path, O_RDONLY | O_NOFOLLOW);
  if (fd < 0) {
    if (errno == ENOENT) {
      pthread_mutex_lock(&trava);
      limparEstadoSemTrava();
      revisaoAtual++;
      pthread_mutex_unlock(&trava);
      return 1;
    }
    pthread_mutex_lock(&trava);
    limparEstadoSemTrava();
    revisaoAtual++;
    pthread_mutex_unlock(&trava);
    return 0;
  }

  pthread_mutex_lock(&trava);
  uid_t eu = uidEsperado();
  pthread_mutex_unlock(&trava);

  if (fstat(fd, &st) != 0 || !S_ISREG(st.st_mode) || st.st_uid != eu ||
      (st.st_mode & 0077) != 0 || st.st_size <= 0 || st.st_size >= (off_t)sizeof buf) {
    close(fd);
    pthread_mutex_lock(&trava);
    limparEstadoSemTrava();
    revisaoAtual++;
    pthread_mutex_unlock(&trava);
    return 0;
  }

  while (total < (size_t)st.st_size) {
    rd = read(fd, buf + total, (size_t)st.st_size - total);
    if (rd < 0) {
      if (errno == EINTR) continue;
      break;
    }
    if (rd == 0) break;
    total += (size_t)rd;
  }
  close(fd);
  buf[total] = 0;

  memset(novasChaves, 0, sizeof novasChaves);
  int valido = (total == (size_t)st.st_size && memchr(buf, '\0', total) == NULL &&
                memchr(buf, '\r', total) == NULL);
  if (valido) {
    char *p = buf;
    char *nl = strchr(p, '\n');
    if (nl) *nl = 0;
    if (strcmp(p, "SB 1") != 0) valido = 0;
    p = nl ? (nl + 1) : NULL;
    while (valido && p && *p) {
      char *prox = strchr(p, '\n');
      if (prox) *prox = 0;
      if (!strncmp(p, "provedor=", 9)) {
        char *fim = NULL;
        long pv = strtol(p + 9, &fim, 10);
        if (!fim || *fim != 0 || pv < 0 || pv >= SENSE_BYOK_N) valido = 0;
        else novoProv = (SenseByokProvedor)pv;
      } else if (p[0] == 'k' && p[1] >= '1' && p[1] <= '4' && p[2] == '=') {
        int idx = p[1] - '0';
        const char *val = p + 3;
        if (!sensebyok_chave_valida(val)) valido = 0;
        else copiarTxt(novasChaves[idx], sizeof novasChaves[idx], val);
      } else {
        valido = 0;
      }
      p = prox ? (prox + 1) : NULL;
    }
  }

  pthread_mutex_lock(&trava);
  if (valido) {
    provedorAtual = novoProv;
    memcpy(chaves, novasChaves, sizeof chaves);
  } else {
    limparEstadoSemTrava();
  }
  revisaoAtual++;
  pthread_mutex_unlock(&trava);
  zerarSegredoMem(buf, sizeof buf);
  zerarSegredoMem(novasChaves, sizeof novasChaves);
  return valido;
}

SenseByokProvedor sensebyok_provedor(void) {
  SenseByokProvedor p;
  pthread_mutex_lock(&trava);
  p = provedorAtual;
  pthread_mutex_unlock(&trava);
  return p;
}

int sensebyok_definir_provedor(SenseByokProvedor prov) {
  SenseByokProvedor antes;
  int ok;
  if (prov < 0 || prov >= SENSE_BYOK_N || !sensebyok_disponivel()) return 0;
  pthread_mutex_lock(&trava);
  antes = provedorAtual;
  provedorAtual = prov;
  ok = gravarEstadoSemTrava(provedorAtual, chaves);
  if (ok) revisaoAtual++;
  else provedorAtual = antes;
  pthread_mutex_unlock(&trava);
  return ok;
}

int sensebyok_tem_chave(SenseByokProvedor prov) {
  int r = 0;
  if (prov <= SENSE_BYOK_SERVIDOR || prov >= SENSE_BYOK_N) return 0;
  pthread_mutex_lock(&trava);
  r = chaves[prov][0] != 0;
  pthread_mutex_unlock(&trava);
  return r;
}

const char *sensebyok_mascara(SenseByokProvedor prov) {
  return sensebyok_tem_chave(prov) ? SB_MASCARA_FIXA : "";
}

static int definirChaveSemTrava(SenseByokProvedor prov, const char *chave) {
  char backup[SENSE_BYOK_CHAVE_MAX + 1];
  int ok;
  memcpy(backup, chaves[prov], sizeof backup);
  copiarTxt(chaves[prov], sizeof chaves[prov], chave);
  ok = gravarEstadoSemTrava(provedorAtual, chaves);
  if (ok) {
    revisaoAtual++;
  } else {
    memcpy(chaves[prov], backup, sizeof backup);
  }
  zerarSegredoMem(backup, sizeof backup);
  return ok;
}

int sensebyok_definir_chave(SenseByokProvedor prov, const char *chave) {
  int ok;
  if (prov <= SENSE_BYOK_SERVIDOR || prov >= SENSE_BYOK_N) return 0;
  if (!sensebyok_disponivel() || !sensebyok_chave_valida(chave)) return 0;
  pthread_mutex_lock(&trava);
  ok = definirChaveSemTrava(prov, chave);
  pthread_mutex_unlock(&trava);
  return ok;
}

int sensebyok_apagar_chave(SenseByokProvedor prov) {
  char backup[SENSE_BYOK_CHAVE_MAX + 1];
  int ok;
  if (prov <= SENSE_BYOK_SERVIDOR || prov >= SENSE_BYOK_N || !sensebyok_disponivel()) return 0;
  pthread_mutex_lock(&trava);
  memcpy(backup, chaves[prov], sizeof backup);
  zerarSegredoMem(chaves[prov], sizeof chaves[prov]);
  ok = gravarEstadoSemTrava(provedorAtual, chaves);
  if (ok) revisaoAtual++;
  else memcpy(chaves[prov], backup, sizeof backup);
  zerarSegredoMem(backup, sizeof backup);
  pthread_mutex_unlock(&trava);
  return ok;
}

void sensebyok_esquecer_tudo(void) {
  char path[640];
  pthread_mutex_lock(&trava);
  limparEstadoSemTrava();
  ipcAtivo = 0;
  revisaoAtual++;
  pthread_mutex_unlock(&trava);

  if (dados_fs_travar) dados_fs_travar();
  if (montarCaminho(SB_ARQ_NOME, path, sizeof path)) unlink(path);
  if (montarCaminho(SB_IPC_NOME, path, sizeof path)) unlink(path);
  if (dados_dir) {
    const char *d = dados_dir();
    if (d && d[0]) {
      DIR *dp = opendir(d);
      if (dp) {
        struct dirent *de;
        while ((de = readdir(dp)) != NULL) {
          if (!strncmp(de->d_name, "sense-byok.txt.tmp.", 19) ||
              !strncmp(de->d_name, "sense-byok.tmp.", 15)) {
            if (snprintf(path, sizeof path, "%s/%s", d, de->d_name) < (int)sizeof path)
              unlink(path);
          }
        }
        closedir(dp);
      }
    }
  }
  if (dados_fs_liberar) dados_fs_liberar();
  if (dados_marcar_sujo) dados_marcar_sujo(0);
}

uint64_t sensebyok_revisao(void) {
  uint64_t r;
  pthread_mutex_lock(&trava);
  r = revisaoAtual;
  pthread_mutex_unlock(&trava);
  return r;
}

int sensebyok_copiar_chave_interna(SenseByokProvedor prov, char *dst, size_t cap, uint64_t *revOut) {
  int ok = 0;
  if (dst && cap) zerarSegredoMem(dst, cap);
  if (revOut) *revOut = 0;
  if (!dst || cap < 2 || prov <= SENSE_BYOK_SERVIDOR || prov >= SENSE_BYOK_N) return 0;

  pthread_mutex_lock(&trava);
  if (chaves[prov][0] && strlen(chaves[prov]) < cap) {
    copiarTxt(dst, cap, chaves[prov]);
    if (revOut) *revOut = revisaoAtual;
    ok = 1;
  }
  pthread_mutex_unlock(&trava);
  return ok;
}

// ------------------------------------------------ canal IPC privado 0600 -----
int sensebyok_ipc_abrir(void) {
  char path[640];
  int fd;
  if (!sensebyok_disponivel() || !montarCaminho(SB_IPC_NOME, path, sizeof path)) return 0;

  if (dados_fs_travar) dados_fs_travar();
  unlink(path);
  fd = open(path, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW, 0600);
  if (fd >= 0) {
    int okMod = (fchmod(fd, 0600) == 0);
    if (close(fd) != 0 || !okMod) {
      unlink(path);
      fd = -1;
    }
  }
  if (dados_fs_liberar) dados_fs_liberar();
  if (fd < 0) return 0;

  pthread_mutex_lock(&trava);
  ipcAtivo = 1;
  pthread_mutex_unlock(&trava);
  return 1;
}

void sensebyok_ipc_fechar(void) {
  char path[640];
  pthread_mutex_lock(&trava);
  ipcAtivo = 0;
  pthread_mutex_unlock(&trava);
  if (montarCaminho(SB_IPC_NOME, path, sizeof path)) {
    if (dados_fs_travar) dados_fs_travar();
    unlink(path);
    if (dados_fs_liberar) dados_fs_liberar();
  }
}

int sensebyok_ipc_ativo(void) {
  int r;
  pthread_mutex_lock(&trava);
  r = ipcAtivo;
  pthread_mutex_unlock(&trava);
  return r;
}

int sensebyok_ipc_caminho(char *dst, size_t cap) {
  if (!dst || !cap) return 0;
  dst[0] = 0;
  if (!sensebyok_ipc_ativo()) return 0;
  return montarCaminho(SB_IPC_NOME, dst, cap);
}

int sensebyok_ipc_consumir(SenseByokProvedor prov, int *leuOut) {
  char path[640], buf[SENSE_BYOK_CHAVE_MAX + 4];
  struct stat st;
  int fd, ativo;
  uid_t eu;
  ssize_t rd = 0;

  if (leuOut) *leuOut = 0;
  pthread_mutex_lock(&trava);
  ativo = ipcAtivo;
  eu = uidEsperado();
  pthread_mutex_unlock(&trava);
  if (!ativo || !montarCaminho(SB_IPC_NOME, path, sizeof path)) return 0;

  fd = open(path, O_RDONLY | O_NOFOLLOW);
  if (fd < 0) {
    if (errno == ELOOP) {
      sensebyok_ipc_fechar();
      if (leuOut) *leuOut = 1;
      return -1;
    }
    return 0;
  }

  if (fstat(fd, &st) != 0 || !S_ISREG(st.st_mode) || st.st_uid != eu || (st.st_mode & 0077) != 0) {
    close(fd);
    sensebyok_ipc_fechar();
    if (leuOut) *leuOut = 1;
    return -1;
  }
  if (st.st_size == 0) {
    close(fd);
    return 0;
  }

  rd = read(fd, buf, SENSE_BYOK_CHAVE_MAX + 3);
  close(fd);
  sensebyok_ipc_fechar();
  if (leuOut) *leuOut = 1;

  if (rd <= 0 || rd > SENSE_BYOK_CHAVE_MAX || memchr(buf, '\0', (size_t)rd) != NULL) {
    zerarSegredoMem(buf, sizeof buf);
    return -1;
  }
  buf[rd] = 0;
  if (prov <= SENSE_BYOK_SERVIDOR || prov >= SENSE_BYOK_N || !sensebyok_chave_valida(buf)) {
    zerarSegredoMem(buf, sizeof buf);
    return -1;
  }

  pthread_mutex_lock(&trava);
  int ok = definirChaveSemTrava(prov, buf);
  pthread_mutex_unlock(&trava);
  zerarSegredoMem(buf, sizeof buf);
  return ok ? 1 : -1;
}

// ------------------------------------------------ adaptadores de provedor ----
static size_t jsonEsc(const char *s, char *dst, size_t cap) {
  size_t w = 0;
  if (!dst || cap < 3) return 0;
  dst[w++] = '"';
  for (size_t i = 0; s && s[i]; i++) {
    unsigned char c = (unsigned char)s[i];
    if (c == '\r' || c == '\t') c = ' ';
    if (c < 0x20 && c != '\n') continue;
    size_t bytes = (c == '"' || c == '\\' || c == '\n') ? 2 : 1;
    if (bytes > cap - w - 2) return 0;
    if (bytes == 2) dst[w++] = '\\';
    dst[w++] = c == '\n' ? 'n' : (char)c;
  }
  dst[w++] = '"';
  dst[w] = 0;
  return w;
}

static int escreverPromptUsuario(const char *frase, const char *idioma, const char *restricoesJson,
                                 const SenseByokCandidato *cands, int nCands,
                                 char *dst, size_t cap) {
  size_t w = 0;
  int n;
  const char *sysReg =
    "Responda APENAS com JSON valido sem markdown: "
    "{\"fala\":\"frase curta no idioma pedido\",\"blocos\":[...]}. "
    "Tipos permitidos de bloco: "
    "{\"tipo\":\"texto\",\"titulo\":\"...\",\"corpo\":\"...\"}, "
    "{\"tipo\":\"titulos\",\"titulo\":\"...\",\"refs\":[\"r0\"]}, "
    "{\"tipo\":\"comparar\",\"titulo\":\"...\",\"veredito\":\"...\",\"refs\":[\"r0\",\"r1\"]}, "
    "{\"tipo\":\"ficha\",\"ref\":\"r0\",\"sinopse\":\"...\"}. "
    "Proibido incluir bloco acao, URLs ou inventar refs/IDs fora da lista.";
  n = snprintf(dst, cap, "%s\nIdioma:%s\nPedido:%s\nRestricoes:%s\nCandidatos:[",
               sysReg,
               (idioma && idioma[0]) ? idioma : "pt-BR",
               frase ? frase : "",
               (restricoesJson && restricoesJson[0]) ? restricoesJson : "{}");
  if (n <= 0 || (size_t)n >= cap) return 0;
  w = (size_t)n;
  for (int i = 0; i < nCands && i < SENSE_BYOK_CAND_MAX; i++) {
    char et[2 * sizeof cands[i].titulo + 1], eref[2 * sizeof cands[i].ref + 1];
    char ea[2 * sizeof cands[i].ano + 1], en[2 * sizeof cands[i].nota + 1];
    char etp[2 * sizeof cands[i].tipo + 1];
    if (!jsonEsc(cands[i].ref, eref, sizeof eref) ||
        !jsonEsc(cands[i].titulo, et, sizeof et) ||
        !jsonEsc(cands[i].ano, ea, sizeof ea) ||
        !jsonEsc(cands[i].nota, en, sizeof en) ||
        !jsonEsc(cands[i].tipo, etp, sizeof etp)) return 0;
    n = snprintf(dst + w, cap - w, "%s{\"ref\":%s,\"tipo\":%s,\"titulo\":%s,\"ano\":%s,\"nota\":%s}",
                 i > 0 ? "," : "", eref, etp, et, ea, en);
    if (n <= 0 || (size_t)n >= cap - w) return 0;
    w += (size_t)n;
  }
  n = snprintf(dst + w, cap - w, "]");
  if (n <= 0 || (size_t)n >= cap - w) return 0;
  return 1;
}

void sensebyok_limpar_req(SenseByokReq *req) {
  if (!req) return;
  zerarSegredoMem(req, sizeof *req);
}

int sensebyok_montar_envelope(SenseByokProvedor prov, const char *chave,
                              const char *frase, const char *idioma,
                              const char *restricoesJson,
                              const SenseByokCandidato *cands, int nCands,
                              SenseByokReq *outReq) {
  char prompt[sizeof outReq->corpo], escPrompt[sizeof outReq->corpo];
  int nc = 0, n = -1;
  if (!outReq) return 0;
  zerarSegredoMem(outReq, sizeof *outReq);
  if (prov <= SENSE_BYOK_SERVIDOR || prov >= SENSE_BYOK_N) return 0;
  if (!sensebyok_chave_valida(chave) || !frase || !frase[0] || (nCands > 0 && !cands))
    return 0;
  if (!escreverPromptUsuario(frase, idioma, restricoesJson, cands, nCands, prompt, sizeof prompt))
    return 0;
  if (!jsonEsc(prompt, escPrompt, sizeof escPrompt)) return 0;

  if (snprintf(outReq->cabBuf[nc], sizeof outReq->cabBuf[nc], "Content-Type: application/json")
      >= (int)sizeof outReq->cabBuf[nc]) {
    sensebyok_limpar_req(outReq);
    return 0;
  }
  outReq->cabPtrs[nc] = outReq->cabBuf[nc];
  nc++;

  if (prov == SENSE_BYOK_OPENAI || prov == SENSE_BYOK_GROQ) {
    const char *url = (prov == SENSE_BYOK_OPENAI)
      ? "https://api.openai.com/v1/chat/completions"
      : "https://api.groq.com/openai/v1/chat/completions";
    const char *modelo = (prov == SENSE_BYOK_OPENAI)
      ? "gpt-4o-mini"
      : "llama-3.3-70b-versatile";
    copiarTxt(outReq->url, sizeof outReq->url, url);
    if (snprintf(outReq->cabBuf[nc], sizeof outReq->cabBuf[nc], "Authorization: Bearer %s", chave)
        >= (int)sizeof outReq->cabBuf[nc]) {
      sensebyok_limpar_req(outReq);
      return 0;
    }
    outReq->cabPtrs[nc] = outReq->cabBuf[nc];
    nc++;
    n = snprintf(outReq->corpo, sizeof outReq->corpo,
                 "{\"model\":\"%s\",\"temperature\":0.2,"
                 "\"response_format\":{\"type\":\"json_object\"},"
                 "\"messages\":[{\"role\":\"user\",\"content\":%s}]}",
                 modelo, escPrompt);
  } else if (prov == SENSE_BYOK_CLAUDE) {
    copiarTxt(outReq->url, sizeof outReq->url, "https://api.anthropic.com/v1/messages");
    if (snprintf(outReq->cabBuf[nc], sizeof outReq->cabBuf[nc], "x-api-key: %s", chave)
        >= (int)sizeof outReq->cabBuf[nc]) {
      sensebyok_limpar_req(outReq);
      return 0;
    }
    outReq->cabPtrs[nc] = outReq->cabBuf[nc];
    nc++;
    if (snprintf(outReq->cabBuf[nc], sizeof outReq->cabBuf[nc], "anthropic-version: 2023-06-01")
        >= (int)sizeof outReq->cabBuf[nc]) {
      sensebyok_limpar_req(outReq);
      return 0;
    }
    outReq->cabPtrs[nc] = outReq->cabBuf[nc];
    nc++;
    n = snprintf(outReq->corpo, sizeof outReq->corpo,
                 "{\"model\":\"claude-haiku-4-5-20251001\",\"max_tokens\":768,"
                 "\"messages\":[{\"role\":\"user\",\"content\":%s}]}",
                 escPrompt);
  } else if (prov == SENSE_BYOK_GEMINI) {
    copiarTxt(outReq->url, sizeof outReq->url,
              "https://generativelanguage.googleapis.com/v1beta/models/gemini-2.5-flash:generateContent");
    if (snprintf(outReq->cabBuf[nc], sizeof outReq->cabBuf[nc], "x-goog-api-key: %s", chave)
        >= (int)sizeof outReq->cabBuf[nc]) {
      sensebyok_limpar_req(outReq);
      return 0;
    }
    outReq->cabPtrs[nc] = outReq->cabBuf[nc];
    nc++;
    n = snprintf(outReq->corpo, sizeof outReq->corpo,
                 "{\"contents\":[{\"parts\":[{\"text\":%s}]}],"
                 "\"generationConfig\":{\"temperature\":0.2,\"responseMimeType\":\"application/json\"}}",
                 escPrompt);
  }

  outReq->cabPtrs[nc] = NULL;
  if (n <= 0 || (size_t)n >= sizeof outReq->corpo) {
    sensebyok_limpar_req(outReq);
    return 0;
  }
  outReq->nCorpo = (size_t)n;
  return 1;
}

// ------------------------------------------------ parse e validacao ----------
static void removerCercaMarkdown(char *s) {
  size_t n;
  if (!s) return;
  while (*s && (unsigned char)*s <= ' ') memmove(s, s + 1, strlen(s));
  if (!strncmp(s, "```", 3)) {
    char *nl = strchr(s, '\n');
    if (nl) memmove(s, nl + 1, strlen(nl));
  }
  n = strlen(s);
  while (n > 0 && (unsigned char)s[n - 1] <= ' ') s[--n] = 0;
  if (n >= 3 && !strcmp(s + n - 3, "```")) {
    n -= 3;
    s[n] = 0;
    while (n > 0 && (unsigned char)s[n - 1] <= ' ') s[--n] = 0;
  }
}

static const char *pularObjValorChave(const char *ini, const char *fim, const char *chave) {
  const char *p = ini;
  size_t cn;
  if (!ini || !fim || !chave) return NULL;
  cn = strlen(chave);
  while (p < fim && (p = memchr(p, '"', (size_t)(fim - p))) != NULL) {
    const char *q = p + 1;
    while (q < fim && *q) {
      if (*q == '\\' && q + 1 < fim) { q += 2; continue; }
      if (*q == '"') break;
      q++;
    }
    if (q >= fim || *q != '"') return NULL;
    {
      const char *v = q + 1;
      while (v < fim && *v && (unsigned char)*v <= ' ') v++;
      if ((size_t)(q - p - 1) == cn && !memcmp(p + 1, chave, cn) && v < fim && *v == ':') {
        v++;
        while (v < fim && *v && (unsigned char)*v <= ' ') v++;
        return (*v == '{') ? v : NULL;
      }
    }
    p = q + 1;
  }
  return NULL;
}

static int partEhPensamento(const char *ini, const char *fim) {
  const char *p = ini;
  while (p < fim && (p = memchr(p, '"', (size_t)(fim - p))) != NULL) {
    const char *q = p + 1;
    while (q < fim && *q) {
      if (*q == '\\' && q + 1 < fim) { q += 2; continue; }
      if (*q == '"') break;
      q++;
    }
    if (q >= fim || *q != '"') return 0;
    {
      const char *v = q + 1;
      while (v < fim && *v && (unsigned char)*v <= ' ') v++;
      if ((size_t)(q - p - 1) == 7 && !memcmp(p + 1, "thought", 7) && v < fim && *v == ':') {
        v++;
        while (v < fim && *v && (unsigned char)*v <= ' ') v++;
        return (fim - v >= 4 && !strncmp(v, "true", 4));
      }
    }
    p = q + 1;
  }
  return 0;
}

int sensebyok_extrair_texto_provedor(SenseByokProvedor prov, const char *json, size_t len,
                                     char *outTxt, size_t cap) {
  const char *p = json, *fim;
  (void)len;
  if (outTxt && cap) outTxt[0] = 0;
  if (!json || !outTxt || cap < 4 || prov <= SENSE_BYOK_SERVIDOR || prov >= SENSE_BYOK_N)
    return 0;
  while (*p && (unsigned char)*p <= ' ') p++;
  if (*p != '{') return 0;
  fim = js_fim(p);
  if (!fim || fim <= p || fim[-1] != '}') return 0;

  if (prov == SENSE_BYOK_OPENAI || prov == SENSE_BYOK_GROQ) {
    const char *ch = js_array(p, fim, "choices");
    const char *cf = (ch && ch < fim) ? js_fim(ch) : NULL;
    const char *msg, *mf;
    if (!ch || !cf || cf <= ch || cf[-1] != '}') return 0;
    msg = pularObjValorChave(ch, cf, "message");
    if (!msg || msg >= cf) return 0;
    mf = js_fim(msg);
    if (!mf || mf <= msg || mf > cf || mf[-1] != '}') return 0;
    if (!js_texto_linhas(msg, mf, "content", outTxt, cap)) return 0;
  } else if (prov == SENSE_BYOK_CLAUDE) {
    const char *c = js_array(p, fim, "content");
    size_t off = 0;
    int achou = 0;
    while (c && c < fim) {
      const char *cf = js_fim(c);
      char seg[2048] = "";
      if (!cf || cf <= c || cf[-1] != '}') break;
      if (js_texto_linhas(c, cf, "text", seg, sizeof seg) && seg[0]) {
        size_t sl = strlen(seg);
        if (off + sl < cap) {
          memcpy(outTxt + off, seg, sl);
          off += sl;
          outTxt[off] = 0;
          achou = 1;
        }
      }
      c = js_prox(cf);
    }
    if (!achou) return 0;
  } else if (prov == SENSE_BYOK_GEMINI) {
    const char *ca = js_array(p, fim, "candidates");
    const char *caf = (ca && ca < fim) ? js_fim(ca) : NULL;
    const char *pa;
    size_t off = 0;
    int achou = 0;
    if (!ca || !caf || caf <= ca || caf[-1] != '}') return 0;
    pa = js_array(ca, caf, "parts");
    while (pa && pa < caf) {
      const char *paf = js_fim(pa);
      char seg[2048] = "";
      if (!paf || paf <= pa || paf[-1] != '}') break;
      if (!partEhPensamento(pa, paf) &&
          js_texto_linhas(pa, paf, "text", seg, sizeof seg) && seg[0]) {
        size_t sl = strlen(seg);
        if (off + sl < cap) {
          memcpy(outTxt + off, seg, sl);
          off += sl;
          outTxt[off] = 0;
          achou = 1;
        }
      }
      pa = js_prox(paf);
    }
    if (!achou) return 0;
  } else {
    return 0;
  }

  removerCercaMarkdown(outTxt);
  return outTxt[0] != 0;
}

static int temPrefixoSemCaso(const char *s, const char *lit) {
  for (size_t i = 0; lit[i]; i++) {
    if (!s[i]) return 0;
    if (tolower((unsigned char)s[i]) != tolower((unsigned char)lit[i])) return 0;
  }
  return 1;
}

static int contemPadraoProibido(const char *s) {
  if (!s || !s[0]) return 0;
  for (size_t i = 0; s[i]; i++) {
    if (!strncmp(s + i, "://", 3)) return 1;
    if (temPrefixoSemCaso(s + i, "www.") ||
        temPrefixoSemCaso(s + i, "http:") ||
        temPrefixoSemCaso(s + i, "https:") ||
        temPrefixoSemCaso(s + i, "javascript:") ||
        temPrefixoSemCaso(s + i, "data:"))
      return 1;
  }
  return 0;
}

static int acharCandRef(const char *ref, const SenseByokCandidato *cands, int nCands) {
  if (!ref || !ref[0] || !cands || nCands <= 0) return -1;
  for (int i = 0; i < nCands && i < SENSE_BYOK_CAND_MAX; i++) {
    if (!strcmp(cands[i].ref, ref)) return i;
  }
  return -1;
}

static const char *pularCadeiaJson(const char *p) {
  if (!p || *p != '"') return NULL;
  for (p++; *p; p++) {
    if (*p == '\\' && p[1]) { p++; continue; }
    if (*p == '"') return p + 1;
  }
  return NULL;
}

static int validarRefsArray(const char *ini, const char *fim, const char *chave,
                            const SenseByokCandidato *cands, int nCands,
                            int *refsOut, int maxRefs, int *nOut) {
  const char *r = js_array(ini, fim, chave);
  int cnt = 0;
  if (!r) return 0;
  while (r) {
    char tok[32] = "";
    int idx;
    const char *rf = pularCadeiaJson(r);
    if (!rf || !js_cadeia(r, tok, sizeof tok)) return 0;
    idx = acharCandRef(tok, cands, nCands);
    if (idx < 0) return 0;
    for (int k = 0; k < cnt; k++) {
      if (refsOut[k] == idx) return 0;
    }
    if (cnt < maxRefs) refsOut[cnt++] = idx;
    r = js_prox(rf);
  }
  *nOut = cnt;
  return cnt > 0;
}

int sensebyok_validar_resposta(const char *txtJson, const SenseByokCandidato *cands,
                               int nCands, SenseByokRespostaOut *out) {
  const char *p = txtJson, *fim, *b, *s;
  char tit[120] = "", sub[160] = "";
  if (!txtJson || !out) return 0;
  memset(out, 0, sizeof *out);
  while (*p && (unsigned char)*p <= ' ') p++;
  if (*p != '{') return 0;
  fim = js_fim(p);
  if (!fim || fim <= p || fim[-1] != '}') return 0;

  if (js_tem(p, fim, "url") || js_tem(p, fim, "href") ||
      js_tem(p, fim, "acao") || js_tem(p, fim, "action"))
    return 0;

  if (!js_texto(p, fim, "fala", out->fala, sizeof out->fala)) {
    js_texto(p, fim, "titulo", tit, sizeof tit);
    js_texto(p, fim, "subtitulo", sub, sizeof sub);
    if (tit[0] && sub[0]) snprintf(out->fala, sizeof out->fala, "%.110s — %.150s", tit, sub);
    else copiarTxt(out->fala, sizeof out->fala, tit[0] ? tit : sub);
  }
  if (contemPadraoProibido(out->fala)) return 0;
  copiarTxt(out->intencao, sizeof out->intencao, "byok");

  b = js_array(p, fim, "blocos");
  if (!b) return 0;
  while (b && out->nBlocos < SENSE_BYOK_BLOCOS_MAX) {
    const char *bf = js_fim(b);
    SenseByokBlocoOut *bl = &out->blocos[out->nBlocos];
    if (!bf || bf <= b || bf[-1] != '}') return 0;
    if (js_tem(b, bf, "url") || js_tem(b, bf, "href") ||
        js_tem(b, bf, "link") || js_tem(b, bf, "itens") ||
        js_tem(b, bf, "acao") || js_tem(b, bf, "comando"))
      return 0;
    if (!js_texto(b, bf, "tipo", bl->tipo, sizeof bl->tipo)) return 0;

    if (!strcmp(bl->tipo, "texto")) {
      js_texto(b, bf, "titulo", bl->titulo, sizeof bl->titulo);
      if (!js_texto(b, bf, "corpo", bl->corpo, sizeof bl->corpo) || !bl->corpo[0]) return 0;
    } else if (!strcmp(bl->tipo, "titulos")) {
      js_texto(b, bf, "titulo", bl->titulo, sizeof bl->titulo);
      js_texto(b, bf, "motivo", bl->corpo, sizeof bl->corpo);
      if (!validarRefsArray(b, bf, "refs", cands, nCands, bl->refs,
                            SENSE_BYOK_TITULOS_MAX, &bl->nRefs))
        return 0;
    } else if (!strcmp(bl->tipo, "comparar")) {
      js_texto(b, bf, "titulo", bl->titulo, sizeof bl->titulo);
      js_texto(b, bf, "veredito", bl->corpo, sizeof bl->corpo);
      if (!validarRefsArray(b, bf, "refs", cands, nCands, bl->refs, 3, &bl->nRefs) ||
          bl->nRefs < 2)
        return 0;
    } else if (!strcmp(bl->tipo, "ficha")) {
      char refStr[32] = "";
      int idx;
      if (!js_texto(b, bf, "ref", refStr, sizeof refStr)) return 0;
      idx = acharCandRef(refStr, cands, nCands);
      if (idx < 0) return 0;
      bl->refs[0] = idx;
      bl->nRefs = 1;
      js_texto(b, bf, "titulo", bl->titulo, sizeof bl->titulo);
      js_texto(b, bf, "sinopse", bl->corpo, sizeof bl->corpo);
    } else {
      return 0;
    }

    if (contemPadraoProibido(bl->titulo) || contemPadraoProibido(bl->corpo)) return 0;
    out->nBlocos++;
    b = js_prox(bf);
  }
  if (out->nBlocos == 0) return 0;

  s = js_array(p, fim, "sugestoes");
  while (s && out->nSugestoes < SENSE_BYOK_SUGESTOES_MAX) {
    char sg[80] = "";
    const char *sf = pularCadeiaJson(s);
    if (!sf) break;
    if (js_cadeia(s, sg, sizeof sg) && sg[0] && !contemPadraoProibido(sg))
      copiarTxt(out->sugestoes[out->nSugestoes++], sizeof out->sugestoes[0], sg);
    s = js_prox(sf);
  }
  return 1;
}
