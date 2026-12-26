#include "edremoto.h"
#include "js.h"
#include "parear.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <time.h>
#if !defined(_WIN32)
#include <fcntl.h>
#include <unistd.h>
#endif

#if defined(__APPLE__) && (defined(__GNUC__) || defined(__clang__))
extern const char *dados_dir(void) __attribute__((weak_import));
extern int dados_gravar(const char *, const char *) __attribute__((weak_import));
extern void guia_reordenar(void) __attribute__((weak_import));
#elif (defined(__GNUC__) || defined(__clang__)) && !defined(_WIN32)
extern const char *dados_dir(void) __attribute__((weak));
extern int dados_gravar(const char *, const char *) __attribute__((weak));
extern void guia_reordenar(void) __attribute__((weak));
#else
extern const char *dados_dir(void);
extern void guia_reordenar(void);
#endif

#define ED_MAX_CANAIS 512
// Canal so renomeado ou oculto: fica onde estava no Guia, fora da ordem escolhida.
#define ED_SEM_ORDEM (1 << 20)
#define ED_ARQ_CANAIS "edremoto-canais.txt"
#define ED_ARQ_SES "edremoto-sessao.txt"

typedef struct {
  int ativo;
  int usado;
  char codigo[16];
  time_t expiraEm;
} EdSessao;

static EdSessao sesAtual;
static EdremotoCanalEdicao commLista[ED_MAX_CANAIS];
static int commN;
static EdremotoCanalEdicao stageLista[ED_MAX_CANAIS];
static int stageN;
static int temStage;
static int stageAlteracoes;
static int carregado;
static time_t (*edAgoraFn)(void);

static time_t edAgora(void) {
  return edAgoraFn ? edAgoraFn() : time(NULL);
}

static const char *edDadosDir(void) {
#if (defined(__GNUC__) || defined(__clang__)) && !defined(_WIN32)
  const char *(*fn)(void) = dados_dir;
  if (fn) {
    const char *d = fn();
    if (d && d[0]) return d;
  }
#else
  const char *d = dados_dir();
  if (d && d[0]) return d;
#endif
  {
    const char *env = getenv("NUVIO_DADOS");
    return (env && env[0]) ? env : ".";
  }
}

static void limparTab(char *dst, size_t n, const char *src) {
  size_t w = 0;
  if (!dst || !n) return;
  if (!src) { dst[0] = 0; return; }
  for (; *src && w + 1 < n; src++) {
    unsigned char c = (unsigned char)*src;
    if (c == '\t' || c == '\n' || c == '\r') dst[w++] = ' ';
    else if (c >= 0x20) dst[w++] = (char)c;
  }
  dst[w] = 0;
}

static void criarPasta(const char *path) {
#if !defined(_WIN32)
  char tmp[512];
  size_t len, i;
  if (!path || !path[0]) return;
  snprintf(tmp, sizeof tmp, "%s", path);
  len = strlen(tmp);
  while (len > 1 && tmp[len - 1] == '/') tmp[--len] = 0;
  for (i = 1; i < len; i++) {
    if (tmp[i] == '/') {
      tmp[i] = 0;
      mkdir(tmp, 0755);
      tmp[i] = '/';
    }
  }
  mkdir(tmp, 0755);
#else
  (void)path;
#endif
}

static void arqCaminho(const char *nome, char *out, size_t n) {
  snprintf(out, n, "%s/%s", edDadosDir(), nome);
}

// Gravação local de emergência para os testes que propositalmente não ligam
// dados.c. No app real dados_gravar faz o mesmo commit por temporário + rename,
// com a trava e a descarga da plataforma.
static int gravarLocalAtomico(const char *nome, const char *texto) {
  char path[640], tmp[656];
  arqCaminho(nome, path, sizeof path);
  snprintf(tmp, sizeof tmp, "%s.tmp", path);
  FILE *f = fopen(tmp, "w");
  if (!f) return 0;
  size_t n = strlen(texto);
  int ok = fwrite(texto, 1, n, f) == n && fflush(f) == 0;
#if !defined(_WIN32) && !defined(__EMSCRIPTEN__)
  if (ok) ok = fsync(fileno(f)) == 0;
#endif
  if (fclose(f) != 0) ok = 0;
  if (ok && rename(tmp, path) != 0) ok = 0;
  if (!ok) remove(tmp);
  return ok;
}

static int gravarEstadoTexto(const char *nome, const char *texto) {
#if (defined(__GNUC__) || defined(__clang__)) && !defined(_WIN32)
  int (*fn)(const char *, const char *) = dados_gravar;
  if (fn && fn(nome, texto)) return 1;
#endif
  return gravarLocalAtomico(nome, texto);
}

static void salvarSessao(void) {
  char path[640], texto[160];
  arqCaminho(ED_ARQ_SES, path, sizeof path);
  criarPasta(edDadosDir());
  if (!sesAtual.ativo && !sesAtual.codigo[0]) {
    remove(path);
    return;
  }
  snprintf(texto, sizeof texto, "%s\t%lld\t%d\t%d\n", sesAtual.codigo,
           (long long)sesAtual.expiraEm, sesAtual.usado, sesAtual.ativo);
  gravarEstadoTexto(ED_ARQ_SES, texto);
}

static void salvarCanais(void) {
  size_t cap = (size_t)ED_MAX_CANAIS * (sizeof(EdremotoCanalEdicao) + 64) + 1, usada = 0;
  char *texto = malloc(cap);
  if (!texto) return;
  texto[0] = 0;
  criarPasta(edDadosDir());
  for (int i = 0; i < commN; i++) {
    const EdremotoCanalEdicao *e = &commLista[i];
    int escrito = snprintf(texto + usada, cap - usada, "%s\t%s\t%s\t%d\t%d\t%d\n",
                           e->id, e->nome, e->logo, e->ordem, e->oculto, e->modificado);
    if (escrito < 0 || (size_t)escrito >= cap - usada) { usada = cap; break; }
    usada += (size_t)escrito;
  }
  if (usada < cap) gravarEstadoTexto(ED_ARQ_CANAIS, texto);
  free(texto);
}

static int dividirCampos(char *linha, char **out, int max) {
  int n = 0;
  char *p = linha;
  while (n < max) {
    out[n++] = p;
    char *t = strchr(p, '\t');
    if (!t) break;
    *t = 0;
    p = t + 1;
  }
  return n;
}

static void carregarEstado(void) {
  char path[640], linha[1200];
  FILE *f;
  if (carregado) return;
  carregado = 1;
  memset(&sesAtual, 0, sizeof sesAtual);
  commN = 0;
  stageN = 0;
  temStage = 0;
  stageAlteracoes = 0;

  arqCaminho(ED_ARQ_SES, path, sizeof path);
  f = fopen(path, "r");
  if (f) {
    if (fgets(linha, sizeof linha, f)) {
      char *nl = strpbrk(linha, "\r\n"); if (nl) *nl = 0;
      char *c[4];
      if (dividirCampos(linha, c, 4) == 4) {
        snprintf(sesAtual.codigo, sizeof sesAtual.codigo, "%s", c[0]);
        sesAtual.expiraEm = (time_t)atoll(c[1]);
        sesAtual.usado = atoi(c[2]);
        sesAtual.ativo = atoi(c[3]);
      }
    }
    fclose(f);
  }

  arqCaminho(ED_ARQ_CANAIS, path, sizeof path);
  f = fopen(path, "r");
  if (f) {
    while (commN < ED_MAX_CANAIS && fgets(linha, sizeof linha, f)) {
      char *nl = strpbrk(linha, "\r\n"); if (nl) *nl = 0;
      char *c[6];
      if (dividirCampos(linha, c, 6) == 6 && c[0][0]) {
        EdremotoCanalEdicao *e = &commLista[commN++];
        memset(e, 0, sizeof *e);
        snprintf(e->id, sizeof e->id, "%s", c[0]);
        snprintf(e->nome, sizeof e->nome, "%s", c[1]);
        snprintf(e->logo, sizeof e->logo, "%s", c[2]);
        e->ordem = atoi(c[3]);
        e->oculto = atoi(c[4]);
        e->modificado = atoi(c[5]);
      }
    }
    fclose(f);
  }
}

void edremoto_reiniciar_estado(void) {
  memset(&sesAtual, 0, sizeof sesAtual);
  commN = 0;
  stageN = 0;
  temStage = 0;
  stageAlteracoes = 0;
  carregado = 0;
  edAgoraFn = NULL;
}

void edremoto_definir_agora(time_t (*agoraFn)(void)) {
  edAgoraFn = agoraFn;
}

int edremoto_gerar_codigo(char *codigo, size_t n, time_t *expiraEm) {
  char cod[16];
  long exp = 0;
  time_t agora = edAgora();
  carregarEstado();
  // Qualquer codigo anterior expira imediatamente ao gerar um novo.
  sesAtual.ativo = 0;
  sesAtual.usado = 1;
  sesAtual.codigo[0] = 0;
  if (!parear_edremoto_gerar(cod, sizeof cod, (long)agora, &exp)) return 0;
  snprintf(sesAtual.codigo, sizeof sesAtual.codigo, "%s", cod);
  sesAtual.expiraEm = (time_t)exp;
  sesAtual.usado = 0;
  sesAtual.ativo = 1;
  salvarSessao();
  if (codigo && n) snprintf(codigo, n, "%s", cod);
  if (expiraEm) *expiraEm = sesAtual.expiraEm;
  return 1;
}

int edremoto_ativo(void) {
  time_t agora = edAgora();
  carregarEstado();
  if (!sesAtual.ativo) return 0;
  if (sesAtual.expiraEm <= 0 || agora >= sesAtual.expiraEm) {
    sesAtual.ativo = 0;
    sesAtual.usado = 1;
    salvarSessao();
    return 0;
  }
  return 1;
}

int edremoto_resgatar_codigo(const char *codigo) {
  char norm[16];
  time_t agora = edAgora();
  carregarEstado();
  if (!edremoto_ativo()) return 0;
  if (sesAtual.usado) return 0;
  parear_edremoto_normalizar(codigo, norm, sizeof norm);
  if (!parear_edremoto_codigo_valido(norm)) return 0;
  if (parear_edremoto_expirou((long)agora, (long)sesAtual.expiraEm, sesAtual.usado)) {
    sesAtual.ativo = 0;
    sesAtual.usado = 1;
    salvarSessao();
    return 0;
  }
  if (strcmp(norm, sesAtual.codigo) != 0) return 0;
  // Uso unico: o codigo nao pode ser resgatado uma segunda vez.
  sesAtual.usado = 1;
  salvarSessao();
  return 1;
}

int edremoto_codigo_atual(char *codigo, size_t n, time_t *expiraEm, int *usado) {
  int ok = edremoto_ativo();
  if (codigo && n) snprintf(codigo, n, "%s", ok ? sesAtual.codigo : "");
  if (expiraEm) *expiraEm = ok ? sesAtual.expiraEm : 0;
  if (usado) *usado = ok ? sesAtual.usado : 1;
  return ok;
}

static int ehSiglaConhecida(const char *w, size_t len) {
  static const char *const siglas[] = {
    "ESPN", "HBO", "CNN", "SBT", "TNT", "FX", "MTV", "NBA", "NFL", "UFC",
    "TV", "USA", "BBC", "FOX", "AMC", "AXN", "GNT", "CBS", "ABC", "NBC",
    "CNBC", "NH", "HGTV", "TLC", "ID", "RTP", "SIC", "TVI", "TCM", "SYFY",
    "VH1", "MGM", "UFC", NULL
  };
  char up[16];
  if (len == 0 || len >= sizeof up) return 0;
  for (size_t i = 0; i < len; i++) up[i] = (char)toupper((unsigned char)w[i]);
  up[len] = 0;
  for (int i = 0; siglas[i]; i++) if (!strcmp(up, siglas[i])) return 1;
  return 0;
}

static int ehRuidoTag(const char *w, size_t len) {
  static const char *const tags[] = {
    "4K", "UHD", "FHD", "HD", "SD", "HEVC", "H264", "H265", "H.264", "H.265",
    "60FPS", "50FPS", "HDR", "HDR10", "RAW", NULL
  };
  char up[24];
  if (len == 0 || len >= sizeof up) return 0;
  for (size_t i = 0; i < len; i++) up[i] = (char)toupper((unsigned char)w[i]);
  up[len] = 0;
  for (int i = 0; tags[i]; i++) if (!strcmp(up, tags[i])) return 1;
  return 0;
}

int edremoto_embelezar_nome(const char *orig, char *dst, size_t n) {
  char tmp[256], limpa[256], tok[64];
  size_t w = 0;
  int mud = 0;
  if (!dst || !n) return 0;
  dst[0] = 0;
  if (!orig || !orig[0]) return 0;
  snprintf(tmp, sizeof tmp, "%s", orig);

  // 1. Remover prefixos regionais de provedor ("BR | ", "BR: ", "[BR] ", "(PT) ", "US - ")
  {
    const char *p = tmp;
    while (*p == ' ' || *p == '\t') p++;
    if ((p[0] == '[' || p[0] == '(') && isalpha((unsigned char)p[1]) &&
        isalpha((unsigned char)p[2]) && (p[3] == ']' || p[3] == ')')) {
      p += 4;
      while (*p == ' ' || *p == '|' || *p == ':' || *p == '-') p++;
    } else if (isalpha((unsigned char)p[0]) && isalpha((unsigned char)p[1])) {
      const char *q = p + 2;
      if (isalpha((unsigned char)*q)) q++;
      while (*q == ' ') q++;
      if (*q == '|' || *q == ':') {
        q++;
        while (*q == ' ' || *q == '|' || *q == ':') q++;
        p = q;
      }
    }
    memmove(tmp, p, strlen(p) + 1);
  }

  // 2. Remover grupos entre colchetes/parenteses ([4K FHD], (HD), [HEVC], etc.) e caracteres '|'
  for (size_t i = 0; tmp[i] && w + 1 < sizeof limpa; i++) {
    char c = tmp[i];
    if (c == '[' || c == '(') {
      char close = (c == '[') ? ']' : ')';
      const char *end = strchr(tmp + i + 1, close);
      if (end) {
        size_t span = (size_t)(end - (tmp + i + 1));
        if (span <= 24) {
          i = (size_t)(end - tmp);
          continue;
        }
      }
    }
    if (c == '|' || c == '\t' || c == '\r' || c == '\n') c = ' ';
    if (c == ' ' && (w == 0 || limpa[w - 1] == ' ')) continue;
    limpa[w++] = c;
  }
  while (w > 0 && (limpa[w - 1] == ' ' || limpa[w - 1] == '-' || limpa[w - 1] == ':')) w--;
  limpa[w] = 0;

  // 3. Quebrar em palavras, descartando tags de resolucao no fim e ajustando caixa.
  {
    const char *p = limpa;
    char words[24][64];
    int nw = 0;
    while (*p && nw < 24) {
      while (*p == ' ') p++;
      if (!*p) break;
      size_t wl = 0;
      while (*p && *p != ' ') {
        if (wl + 1 < sizeof tok) words[nw][wl++] = *p;
        p++;
      }
      words[nw][wl] = 0;
      nw++;
    }
    while (nw > 1 && ehRuidoTag(words[nw - 1], strlen(words[nw - 1]))) nw--;
    // Remover separador solto no fim depois do corte de tag
    while (nw > 1 && (!strcmp(words[nw - 1], "-") || !strcmp(words[nw - 1], ":"))) nw--;

    w = 0;
    for (int i = 0; i < nw; i++) {
      const char *src = words[i];
      size_t sl = strlen(src);
      int todasMaiusc = 1;
      for (size_t k = 0; k < sl; k++) {
        if (islower((unsigned char)src[k])) { todasMaiusc = 0; break; }
      }
      if (i > 0 && w + 1 < n) dst[w++] = ' ';
      if (ehSiglaConhecida(src, sl)) {
        for (size_t k = 0; k < sl && w + 1 < n; k++)
          dst[w++] = (char)toupper((unsigned char)src[k]);
      } else if (todasMaiusc && sl > 1) {
        for (size_t k = 0; k < sl && w + 1 < n; k++) {
          dst[w++] = (char)(k == 0 ? toupper((unsigned char)src[k]) : tolower((unsigned char)src[k]));
        }
      } else {
        for (size_t k = 0; k < sl && w + 1 < n; k++) dst[w++] = src[k];
      }
    }
    dst[w] = 0;
  }
  mud = strcmp(orig, dst) != 0 && dst[0] != 0;
  if (!dst[0]) snprintf(dst, n, "%s", orig);
  return mud;
}

static EdremotoCanalEdicao *stageAcharOuCriar(const char *id) {
  if (!id || !id[0]) return NULL;
  for (int i = 0; i < stageN; i++) {
    if (!strcmp(stageLista[i].id, id)) return &stageLista[i];
  }
  if (stageN >= ED_MAX_CANAIS) return NULL;
  {
    EdremotoCanalEdicao *e = &stageLista[stageN++];
    memset(e, 0, sizeof *e);
    limparTab(e->id, sizeof e->id, id);
    e->ordem = ED_SEM_ORDEM;
    return e;
  }
}

static int parseBoolBruto(const char *ini, const char *fim, const char *chave, int *val) {
  char buf[32];
  if (!js_bruto(ini, fim, chave, buf, sizeof buf)) return 0;
  if (!strcmp(buf, "true") || !strcmp(buf, "1")) { *val = 1; return 1; }
  if (!strcmp(buf, "false") || !strcmp(buf, "0")) { *val = 0; return 1; }
  return 0;
}

static void garantirStage(void) {
  if (!temStage) {
    memcpy(stageLista, commLista, sizeof commLista);
    stageN = commN;
    temStage = 1;
  }
}

static int aplicarObjetoCanal(const char *obj, const char *fim, int globalBeautify) {
  char id[96] = "", nome[128] = "", logo[512] = "", acao[48] = "";
  int ocultoVal = 0, embVal = 0, limpeza = 0;
  double ordemD = -1.0;
  EdremotoCanalEdicao *e;
  int tocou = 0;

  if (!js_texto(obj, fim, "id", id, sizeof id) &&
      !js_texto(obj, fim, "canalId", id, sizeof id) &&
      !js_texto(obj, fim, "channel_id", id, sizeof id))
    return 0;
  if (!id[0]) return 0;

  e = stageAcharOuCriar(id);
  if (!e) return 0;

  js_texto(obj, fim, "acao", acao, sizeof acao);
  if (!acao[0]) js_texto(obj, fim, "action", acao, sizeof acao);

  if (js_texto(obj, fim, "nome", nome, sizeof nome) ||
      js_texto(obj, fim, "name", nome, sizeof nome) ||
      js_texto(obj, fim, "novoNome", nome, sizeof nome)) {
    limparTab(e->nome, sizeof e->nome, nome);
    e->modificado = 1;
    tocou = 1;
  }
  if (js_texto(obj, fim, "logo", logo, sizeof logo) ||
      js_texto(obj, fim, "icon", logo, sizeof logo)) {
    limparTab(e->logo, sizeof e->logo, logo);
    e->modificado = 1;
    tocou = 1;
  } else if (parseBoolBruto(obj, fim, "limparLogo", &limpeza) && limpeza) {
    e->logo[0] = 0;
    e->modificado = 1;
    tocou = 1;
  }
  if (parseBoolBruto(obj, fim, "oculto", &ocultoVal) ||
      parseBoolBruto(obj, fim, "hidden", &ocultoVal)) {
    e->oculto = ocultoVal;
    e->modificado = 1;
    tocou = 1;
  }
  if (!strcasecmp(acao, "hide") || !strcasecmp(acao, "ocultar")) {
    e->oculto = 1; e->modificado = 1; tocou = 1;
  } else if (!strcasecmp(acao, "show") || !strcasecmp(acao, "mostrar") || !strcasecmp(acao, "unhide")) {
    e->oculto = 0; e->modificado = 1; tocou = 1;
  }
  ordemD = js_num(obj, fim, "ordem", -999999.0);
  if (ordemD < -999990.0) ordemD = js_num(obj, fim, "order", -999999.0);
  if (ordemD >= -999990.0) {
    e->ordem = (int)ordemD;
    e->modificado = 1;
    tocou = 1;
  }
  if (globalBeautify ||
      (parseBoolBruto(obj, fim, "embelezar", &embVal) && embVal) ||
      (parseBoolBruto(obj, fim, "make_beautiful", &embVal) && embVal) ||
      !strcasecmp(acao, "make_beautiful") || !strcasecmp(acao, "embelezar")) {
    if (e->nome[0]) {
      char limpo[128];
      if (edremoto_embelezar_nome(e->nome, limpo, sizeof limpo))
        snprintf(e->nome, sizeof e->nome, "%s", limpo);
      e->modificado = 1;
      tocou = 1;
    }
  }
  return tocou;
}

static const char *pularCadeia(const char *p) {
  if (!p || *p != '"') return p;
  p++;
  while (*p && *p != '"') p += (*p == '\\' && p[1]) ? 2 : 1;
  return *p == '"' ? p + 1 : p;
}

static int aplicarListaString(const char *arr, int modo) {
  // modo: 0=ordem, 1=ocultar, 2=mostrar
  const char *p = arr;
  int idx = 0, count = 0;
  while (p && *p == '"') {
    char id[96];
    if (js_cadeia(p, id, sizeof id) && id[0]) {
      EdremotoCanalEdicao *e = stageAcharOuCriar(id);
      if (e) {
        if (modo == 0) e->ordem = idx++;
        else if (modo == 1) e->oculto = 1;
        else if (modo == 2) e->oculto = 0;
        e->modificado = 1;
        count++;
      }
    }
    p = js_prox(pularCadeia(p));
  }
  return count;
}

static int cmpOrdemEd(const void *a, const void *b) {
  const EdremotoCanalEdicao *ea = (const EdremotoCanalEdicao *)a;
  const EdremotoCanalEdicao *eb = (const EdremotoCanalEdicao *)b;
  if (ea->ordem != eb->ordem) return ea->ordem < eb->ordem ? -1 : 1;
  return strcmp(ea->id, eb->id);
}

int edremoto_aplicar_lote(const char *json, int autoCommit) {
  const char *p, *fim;
  int mudancas = 0, globalBeautify = 0, bval = 0;
  char codMsg[32] = "";

  carregarEstado();
  if (!edremoto_ativo()) return 0;
  if (!json) return 0;
  p = json;
  while (*p && isspace((unsigned char)*p)) p++;
  if (*p != '{' && *p != '[') return 0;
  fim = js_fim(p);
  if (!fim || fim <= p) return 0;

  if (*p == '{' && (js_texto(p, fim, "codigo", codMsg, sizeof codMsg) ||
                    js_texto(p, fim, "code", codMsg, sizeof codMsg))) {
    char norm[16];
    parear_edremoto_normalizar(codMsg, norm, sizeof norm);
    if (!parear_edremoto_codigo_valido(norm) || strcmp(norm, sesAtual.codigo) != 0)
      return 0;
  }

  garantirStage();

  if (*p == '[') {
    const char *el = js_raiz_array(p);
    for (; el && *el == '{'; el = js_prox(js_fim(el))) {
      mudancas += aplicarObjetoCanal(el, js_fim(el), 0);
    }
  } else {
    if ((parseBoolBruto(p, fim, "embelezar", &bval) && bval) ||
        (parseBoolBruto(p, fim, "make_beautiful", &bval) && bval) ||
        (parseBoolBruto(p, fim, "limpar_nomes", &bval) && bval)) {
      globalBeautify = 1;
    }

    {
      static const char *const itemKeys[] = { "edicoes", "canais", "edits", "ops", NULL };
      for (int k = 0; itemKeys[k]; k++) {
        const char *arr = js_array(p, fim, itemKeys[k]);
        for (; arr && *arr == '{'; arr = js_prox(js_fim(arr)))
          mudancas += aplicarObjetoCanal(arr, js_fim(arr), globalBeautify);
      }
    }

    {
      const char *ord = js_array(p, fim, "ordem");
      if (!ord) ord = js_array(p, fim, "reorder");
      if (ord) {
        // Desloca canais nao citados para depois da nova ordem explicita.
        for (int i = 0; i < stageN; i++) stageLista[i].ordem += 10000;
        int nOrd = aplicarListaString(ord, 0);
        if (nOrd > 0) mudancas += nOrd;
      }
    }

    {
      static const char *const hideKeys[] = { "ocultar", "hide", "bulk_hide", NULL };
      for (int k = 0; hideKeys[k]; k++) {
        const char *arr = js_array(p, fim, hideKeys[k]);
        if (arr) mudancas += aplicarListaString(arr, 1);
      }
    }
    {
      static const char *const showKeys[] = { "mostrar", "show", "unhide", NULL };
      for (int k = 0; showKeys[k]; k++) {
        const char *arr = js_array(p, fim, showKeys[k]);
        if (arr) mudancas += aplicarListaString(arr, 2);
      }
    }

    if (globalBeautify) {
      for (int i = 0; i < stageN; i++) {
        if (stageLista[i].nome[0]) {
          char limpo[128];
          if (edremoto_embelezar_nome(stageLista[i].nome, limpo, sizeof limpo)) {
            snprintf(stageLista[i].nome, sizeof stageLista[i].nome, "%s", limpo);
            stageLista[i].modificado = 1;
            mudancas++;
          }
        }
      }
    }
  }

  if (mudancas <= 0) return 0;
  qsort(stageLista, (size_t)stageN, sizeof stageLista[0], cmpOrdemEd);
  for (int i = 0; i < stageN; i++) stageLista[i].ordem = stageLista[i].ordem < ED_SEM_ORDEM ? i : ED_SEM_ORDEM;
  stageAlteracoes += mudancas;

  if (autoCommit) return edremoto_commit();
  return 1;
}

int edremoto_commit(void) {
  carregarEstado();
  if (!temStage) return 0;
  memcpy(commLista, stageLista, sizeof commLista);
  commN = stageN;
  temStage = 0;
  stageAlteracoes = 0;
  salvarCanais();
#if (defined(__GNUC__) || defined(__clang__)) && !defined(_WIN32)
  { void (*fn)(void) = guia_reordenar; if (fn) fn(); }
#else
  guia_reordenar();
#endif
  return 1;
}

int edremoto_descartar(void) {
  carregarEstado();
  if (!temStage) return 0;
  temStage = 0;
  stageN = 0;
  stageAlteracoes = 0;
  return 1;
}

int edremoto_pendentes(void) {
  carregarEstado();
  return temStage ? stageAlteracoes : 0;
}

void edremoto_encerrar(void) {
  carregarEstado();
  sesAtual.ativo = 0;
  sesAtual.usado = 1;
  sesAtual.codigo[0] = 0;
  sesAtual.expiraEm = 0;
  salvarSessao();
}

int edremoto_obter_pendencia(const char *canalId, EdremotoCanalEdicao *out) {
  carregarEstado();
  if (!temStage || !canalId || !canalId[0]) return 0;
  for (int i = 0; i < stageN; i++) {
    if (!strcmp(stageLista[i].id, canalId)) {
      if (out) *out = stageLista[i];
      return 1;
    }
  }
  return 0;
}

int edremoto_obter_edicao(const char *canalId, EdremotoCanalEdicao *out) {
  carregarEstado();
  if (!canalId || !canalId[0]) return 0;
  for (int i = 0; i < commN; i++) {
    if (!strcmp(commLista[i].id, canalId)) {
      if (out) *out = commLista[i];
      return 1;
    }
  }
  return 0;
}

int edremoto_listar_edicoes(EdremotoCanalEdicao *out, int max) {
  carregarEstado();
  if (out && max > 0) {
    int k = commN < max ? commN : max;
    memcpy(out, commLista, (size_t)k * sizeof out[0]);
    return k;
  }
  return commN;
}

int edremoto_ordem(char ids[][96], int max) {
  carregarEstado();
  int n = 0, k;
  while (n < commN && commLista[n].ordem < ED_SEM_ORDEM) n++;   // commLista vem ordenada
  k = n < max ? n : max;
  if (ids && max > 0) {
    for (int i = 0; i < k; i++) {
      memcpy(ids[i], commLista[i].id, 95);
      ids[i][95] = 0;
    }
  }
  return k;
}
