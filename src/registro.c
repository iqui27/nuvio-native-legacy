#include "app_id.h"
#include "registro.h"
#include "dados.h"
#include "gfx.h"
#include "text.h"
#include "idioma.h"
#include "idiomacod.h"
#include "layout.h"
#include "teclavoltar.h"
#include "ajustes.h"
#include "avisos.h"
#include "redesaude.h"
#include "tex_cache.h"
#include "modal21.h"
#include "nv_tokens.h"
#include "perfis.h"
#include "sessao.h"
#include "logcloud.h"
#include "logexport.h"
#include "celular.h"
#define NV_ESCALA_TELA   // o arquivo inteiro mede pela tela virtual (escala.h)
#include "escala.h"
#include "ponteiro.h"
#include "rolagemtoque.h"
#include "telefonecartao.h"
#include "celbotao.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>
#include <sys/stat.h>
#include "folhatv.h"
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#ifndef NV_VERSAO
#define NV_VERSAO "dev"
#endif

// TECLA VERMELHA NO webOS: 486, CONFERIDO no header do SDK que compila o alvo
// ARM (SDL_webOS.h: SDL_WEBOS_SCANCODE_RED 486, na mesma tabela de onde
// layout.h tirou BACK=482 e BLUE=489). Nao esta em layout.h porque este arquivo
// nao e dono dela.
#define REG_SCANCODE_VERMELHA 486

// A MESMA tecla precisa existir sem controle de TV: no Mac nao ha vermelha, e
// no Tizen a vermelha e traduzida pelo shell (keyCode 403 -> F9).
#define REG_TECLA_TECLADO SDLK_F9

#define REG_JANELA 40960
#define REG_MAX    200
#define REG_COL    512
#define REG_RELER_MS 1000u

static int aberto;
static int aviso;
static int legal; // 1: aviso curto; 2: leitura em Ajustes
static int legalVisto;
static Folha legalF;              // TV: a pergunta 840 das pranchas I-60..I-62
static int legalFoco, legalSujo = 1;
static char legalConta[96];
static int legalAjustes;         // aberto nos Ajustes: a ilha do relogio sai e o cabecalho mostra a hora
static Uint32 legalMs, legalQuadro;
static int avisoDecidido;
static SDL_Keycode soltarSym;
static int soltarScan = -1;
static void engolirSoltura(const SDL_Event *e) {
  soltarSym  = e->key.keysym.sym;
  soltarScan = e->key.keysym.scancode;
}

// --- B4: PLATFORM LABEL RESOLVER ---------------------------------------------
void registro_plataforma_rotulo(const char *host, const char *modelo,
                                char *marca, size_t nMarca,
                                char *os, size_t nOs) {
  const char *h = host ? host : "";
  const char *m = modelo ? modelo : "";
  const char *defMarca =
#if defined(NV_WEBOS)
    "LG";
#elif defined(__EMSCRIPTEN__) && defined(NV_VIDAA)
    "Hisense";
#elif defined(NV_TPK) || defined(__EMSCRIPTEN__)
    "Samsung";
#elif defined(NV_ANDROID)
    "Android TV";
#elif defined(__APPLE__)
    "macOS";
#elif defined(_WIN32)
    "Windows";
#elif defined(NV_LINUX_DESKTOP) || defined(__linux__)
    "Linux";
#else
    "Desktop";
#endif
  const char *defOs =
#if defined(NV_WEBOS)
    "webOS";
#elif defined(__EMSCRIPTEN__) && defined(NV_VIDAA)
    "VIDAA";
#elif defined(NV_TPK) || defined(__EMSCRIPTEN__)
    "Tizen";
#elif defined(NV_ANDROID)
    "Android";
#elif defined(__APPLE__)
    "macOS";
#elif defined(_WIN32)
    "Windows";
#elif defined(NV_LINUX_DESKTOP) || defined(__linux__)
    "Linux";
#else
    "SDL2";
#endif

  if (marca && nMarca) {
    if (!strncmp(h, "webos-", 6)) snprintf(marca, nMarca, "LG");
    else if (!strncmp(h, "tizen-", 6)) snprintf(marca, nMarca, "Samsung");
    else if (!strncmp(h, "android-", 8))
      snprintf(marca, nMarca, "%s", (m[0] && strcmp(m, "-")) ? "" : "Android TV");
    else if (!strncmp(h, "linux-", 6)) snprintf(marca, nMarca, "Linux");
    else if (!strncmp(h, "macos-", 6) || !strncmp(h, "darwin-", 7)) snprintf(marca, nMarca, "macOS");
    else if (!strncmp(h, "windows-", 8) || !strncmp(h, "win32-", 6)) snprintf(marca, nMarca, "Windows");
    else snprintf(marca, nMarca, "%s", defMarca);
  }
  if (os && nOs) {
    if (!strncmp(h, "webos-", 6)) snprintf(os, nOs, "webOS %s", h + 6);
    else if (!strncmp(h, "tizen-", 6)) snprintf(os, nOs, "Tizen %s", h + 6);
    else if (!strncmp(h, "android-", 8)) snprintf(os, nOs, "Android %s", h + 8);
    else if (!strncmp(h, "linux-", 6)) snprintf(os, nOs, "Linux %s", h + 6);
    else if (!strncmp(h, "macos-", 6)) snprintf(os, nOs, "macOS %s", h + 6);
    else if (!strncmp(h, "darwin-", 7)) snprintf(os, nOs, "macOS %s", h + 7);
    else if (!strncmp(h, "windows-", 8)) snprintf(os, nOs, "Windows %s", h + 8);
    else if (!strncmp(h, "win32-", 6)) snprintf(os, nOs, "Windows %s", h + 6);
    else if (h[0] && strcmp(h, "-")) snprintf(os, nOs, "%s", h);
    else snprintf(os, nOs, "%s", defOs);
  }
}

// --- AS LINHAS ---------------------------------------------------------------
enum { RG_TUDO = 0, RG_PLAYER, RG_REDE, RG_ERROS, RG_SISTEMA, RG_N };
#define RG_PROB RG_ERROS
typedef struct {
  char t[REG_COL];          // a linha inteira, com as URLs cortadas no host
  short msg;                // onde o texto comeca, depois de "[area] "
  char area[24];            // "player", "net", "quadros", "" sem etiqueta
  char hora[16];            // "HH:MM:SS"
  char horaMs[24];          // "HH:MM:SS.mmm"
  unsigned char sev;        // 0 normal, 1 aviso, 2 erro
  unsigned char grupo;      // RG_PLAYER..RG_SISTEMA
  unsigned char fps;        // linha FPS= de main.c
} RegLinha;
static RegLinha lin[REG_MAX];
static int nLin;            // linhas guardadas (as ultimas REG_MAX)
static int nLidas;          // linhas na janela lida (>= nLin)
static int cont[RG_N];      // por area, sobre a janela lida
static int nErros, nAvisos;
static int semFonte;        // 1 = nao existe de onde ler nesta compilacao
static int carregado;       // 1 = tentativa de leitura ja executada nesta abertura/aviso
static int etapasValidas;   // cache de montaEtapas() fora do loop de 60 Hz
static int etapasIdioma = -1;
static int etapasAtualN;
static long marcaLida;      // tamanho do arquivo (ou n de linhas no wasm) na ultima leitura
static Uint32 ultLeitura;

static char cru[REG_JANELA + 1];

const char *registro_arquivo(void) {
#ifdef __EMSCRIPTEN__
  return NULL;
#else
  static char caminho[256];
  static int resolvido;
  if (!resolvido) {
    const char *env = getenv("NUVIO_LOG");
    resolvido = 1;
    if (env && env[0]) snprintf(caminho, sizeof caminho, "%s", env);
#if defined(__APPLE__) || defined(NV_LINUX_DESKTOP)
    else caminho[0] = 0;
#elif defined(NV_ANDROID)
    else snprintf(caminho, sizeof caminho, "%s/nuvio.log",
                  getenv("NUVIO_DADOS") ? getenv("NUVIO_DADOS") : ".");
#else
#ifdef NV_DTS_DEBUG
    else snprintf(caminho, sizeof caminho, "/tmp/" NV_APP_ID ".log");
#else
    else snprintf(caminho, sizeof caminho, "/tmp/nuvio.log");
#endif
#endif
  }
  return caminho[0] ? caminho : NULL;
#endif
}

static void mascarar(char *s) {
  char *p = s;
  while ((p = strstr(p, "://")) != NULL) {
    char *h = p + 3, *fim, *at;
    while (*h && *h != '/' && *h != '?' && *h != ' ') h++;
    if (*h != '/' && *h != '?') { p = h; continue; }
    // userinfo (`usuario:senha@`) dentro da autoridade tambem e credencial:
    // rede_url_publica ja o corta pelo mesmo motivo; a mascara da tela nao
    // pode deixar passar o que a exportacao esconde.
    for (at = p + 3; at < h && *at != '@'; at++) {}
    if (at < h) {
      unsigned corte = (unsigned)(at + 1 - (p + 3));
      memmove(p + 3, at + 1, strlen(at + 1) + 1);
      h -= corte;
    }
    fim = h;
    while (*fim && *fim != ' ') fim++;
    if (fim - h < 4) { p = fim; continue; }
    memmove(h + 4, fim, strlen(fim) + 1);
    memcpy(h, "/\xe2\x80\xa6", 4);
    p = h + 4;
  }
}

static void aparaUtf8(char *s) {
  size_t n = strlen(s), i;
  unsigned char c;
  int quer;
  if (!n) return;
  i = n;
  while (i > 0 && ((unsigned char)s[i - 1] & 0xC0) == 0x80 && n - i < 3) i--;
  if (i == 0) return;
  c = (unsigned char)s[i - 1];
  quer = c < 0x80 ? 1 : (c & 0xE0) == 0xC0 ? 2 : (c & 0xF0) == 0xE0 ? 3 : (c & 0xF8) == 0xF0 ? 4 : 1;
  if ((int)(n - i + 1) < quer) s[i - 1] = 0;
}

static int rgContemCI(const char *hay, const char *needle) {
  if (!hay || !needle || !needle[0]) return 0;
  for (; *hay; hay++) {
    const char *a = hay, *b = needle;
    while (*a && *b && tolower((unsigned char)*a) == tolower((unsigned char)*b)) { a++; b++; }
    if (!*b) return 1;
  }
  return 0;
}
static int ehFalha(const char *s) {
  return strstr(s, "<<<") != NULL || rgContemCI(s, "falh") || rgContemCI(s, "erro");
}
static int httpErro(const char *s) {
  const char *p = s;
  while ((p = strstr(p, "HTTP ")) != NULL) {
    p += 5;
    if ((p[0] == '4' || p[0] == '5') && p[1] >= '0' && p[1] <= '9' && p[2] >= '0' && p[2] <= '9' &&
        !(p[3] >= '0' && p[3] <= '9')) return (p[0] - '0') * 100 + (p[1] - '0') * 10 + (p[2] - '0');
  }
  return 0;
}
static int ehAviso(const char *s) {
  return strstr(s, "sem resposta") || strstr(s, "caiu") || strstr(s, "corte") ||
         strstr(s, "nao se despediu") || strstr(s, "recusou") ||
         strstr(s, "descartad") || strstr(s, "recarregando") ||
         strstr(s, "atras") || strstr(s, "WARN") || strstr(s, "warning") ||
         httpErro(s);
}

static const char *const AREA_PLAYER[] = {
  "video", "player", "mkv", "mkvass", "legenda", "legendas", "ass", "serieaud",
  "posplay", "pg", "seekr", "trailer", "4k", "vazao", "proxy-ts", "livetv",
  "livetv-diag", "xtream", "xtepg", "stalker", "epg", "guia", "faixas", NULL };
static const char *const AREA_REDE[] = {
  "net", "rede", "addons", "sync", "avisos", "trakt", "simkl", "recomenda", "nuvem",
  "atualizacao", "noticia", "noticias", "tmdb", "sessao", "login", "celular",
  "telemetria", "diagnostico", "fonte", "voltafonte", "fontecache", "fontes",
  "debrid", "desc", "p2p", "streams", "extras", "tex", "tex-trace", "tex-nitidez",
  "arte", "poster", "webp", "jpeg", "gif", "hero", "cor", "desfoque", "logo", NULL };
static int naLista(const char *const *l, const char *a) {
  for (; *l; l++) if (!strcmp(*l, a)) return 1;
  return 0;
}
static int grupoDe(const char *a) {
  if (naLista(AREA_PLAYER, a)) return RG_PLAYER;
  if (naLista(AREA_REDE, a)) return RG_REDE;
  return RG_SISTEMA;
}

static int ehDigito(char c) { return c >= '0' && c <= '9'; }

static void classificar(RegLinha *L) {
  const char *s = L->t, *cur = s;
  L->msg = 0; L->area[0] = 0; L->fps = 0;
  L->hora[0] = 0; L->horaMs[0] = 0;
  // Optional leading HH:MM:SS or HH:MM:SS.mmm timestamp before [module].
  if (ehDigito(cur[0]) && ehDigito(cur[1]) && cur[2] == ':' &&
      ehDigito(cur[3]) && ehDigito(cur[4]) && cur[5] == ':' &&
      ehDigito(cur[6]) && ehDigito(cur[7])) {
    size_t tl = 8;
    if (cur[8] == '.' && ehDigito(cur[9])) {
      tl = 9;
      while (ehDigito(cur[tl]) && tl < 12) tl++;
    }
    snprintf(L->hora, sizeof L->hora, "%.8s", cur);
    snprintf(L->horaMs, sizeof L->horaMs, "%.*s", (int)tl, cur);
    cur += tl;
    while (*cur == ' ') cur++;
    L->msg = (short)(cur - s);
  }
  if (cur[0] == '[') {
    const char *f = strchr(cur, ']');
    if (f && f - cur - 1 > 0 && f - cur - 1 < (long)sizeof L->area) {
      memcpy(L->area, cur + 1, (size_t)(f - cur - 1));
      L->area[f - cur - 1] = 0;
      f++;
      while (*f == ' ') f++;
      L->msg = (short)(f - s);
    }
  } else if (!strncmp(cur, "FPS=", 4)) {
    snprintf(L->area, sizeof L->area, "quadros");
    L->fps = 1;
  }
  if (!L->hora[0]) {
    time_t tt = time(NULL);
    struct tm tmv;
    localtime_r(&tt, &tmv);
    snprintf(L->hora, sizeof L->hora, "%02d:%02d:%02d", tmv.tm_hour, tmv.tm_min, tmv.tm_sec);
    snprintf(L->horaMs, sizeof L->horaMs, "%s", L->hora);
  }
  L->sev = ehFalha(s) ? 2 : ehAviso(s) ? 1 : 0;
  L->grupo = (unsigned char)(L->fps ? RG_SISTEMA : grupoDe(L->area));
}

static void fatiar(char *texto, int parcial) {
  static char *ptr[REG_JANELA / 2];
  int n = 0, i, k;
  char *p = texto, *q;
  nLin = 0; nLidas = 0; nErros = nAvisos = 0; etapasValidas = 0;
  memset(cont, 0, sizeof cont);
  if (parcial) {
    q = strchr(p, '\n');
    if (!q) return;
    p = q + 1;
  }
  while (*p && n < (int)(sizeof ptr / sizeof *ptr)) {
    q = strchr(p, '\n');
    if (q) *q = 0;
    { char *fim = p + strlen(p);
      while (fim > p && (fim[-1] == '\r' || fim[-1] == ' ')) *--fim = 0; }
    if (*p) ptr[n++] = p;
    if (!q) break;
    p = q + 1;
  }
  nLidas = n;
  k = n > REG_MAX ? n - REG_MAX : 0;
  for (i = 0; i < n; i++) {
    static RegLinha tmp;
    RegLinha *L = i >= k ? &lin[i - k] : &tmp;
    snprintf(L->t, REG_COL, "%s", ptr[i]);
    aparaUtf8(L->t);
    mascarar(L->t);
    classificar(L);
    cont[L->grupo]++;
    if (L->sev) { cont[RG_ERROS]++; if (L->sev == 2) nErros++; else nAvisos++; }
  }
  nLin = n - k;
  cont[RG_TUDO] = nLidas;
}

#ifdef __EMSCRIPTEN__
EM_JS(int, nv_registro_js, (char *dst, int tam, int *total), {
  try {
    var a = (typeof window !== "undefined") ? window.__nvLinhas : null;
    if (!a) return -1;
    HEAP32[total >> 2] = a.length;
    if (!a.length) return 0;
    var t = a.slice(-260).join("\n");
    if (t.length > tam - 8) t = t.slice(-(tam - 8));
    stringToUTF8(t, dst, tam);
    return 1;
  } catch (e) { return 0; }
});
#endif

static long marcaAtual(void) {
#ifdef __EMSCRIPTEN__
  int total = 0;
  if (nv_registro_js(cru, 2, &total) < 0) return -1;
  return total;
#else
  struct stat st;
  const char *c = registro_arquivo();
  if (!c || stat(c, &st) != 0) return -1;
  return (long)st.st_size;
#endif
}

#ifdef REGISTRO_TESTE
static const char *regTesteTexto;
static int regTesteSemFonte;
static const char *regTesteQrUrl;
static char regTestePausaHora[16];
static char regTesteRelogio[16];
static char regTesteInicial[8];
static int regTesteCarregarCont;
static int regTesteEtapasBuilds;
#endif

static void carregar(void) {
#ifdef REGISTRO_TESTE
  regTesteCarregarCont++;
#endif
  nLin = 0; nLidas = 0; semFonte = 0;
  carregado = 1; etapasValidas = 0;
  ultLeitura = SDL_GetTicks();
  memset(cont, 0, sizeof cont);
#ifdef REGISTRO_TESTE
  if (regTesteSemFonte) { semFonte = 1; return; }
  if (regTesteTexto) {
    snprintf(cru, sizeof cru, "%s", regTesteTexto);
    fatiar(cru, 0);
    marcaLida = (long)strlen(regTesteTexto);
    return;
  }
#endif
#ifdef __EMSCRIPTEN__
  { int r, total = 0;
    cru[0] = 0;
    r = nv_registro_js(cru, (int)sizeof cru, &total);
    marcaLida = total;
    if (r <= 0) { semFonte = (r < 0); return; }
    fatiar(cru, 0); }
#else
  { const char *caminho = registro_arquivo();
    FILE *f;
    long tam, comeco;
    size_t n;
    if (!caminho) { semFonte = 1; return; }
    f = fopen(caminho, "rb");
    if (!f) { semFonte = 1; return; }
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); semFonte = 1; return; }
    tam = ftell(f);
    if (tam < 0) { fclose(f); semFonte = 1; return; }
    comeco = tam > (long)REG_JANELA ? tam - (long)REG_JANELA : 0;
    fseek(f, comeco, SEEK_SET);
    n = fread(cru, 1, REG_JANELA, f);
    cru[n] = 0;
    fclose(f);
    marcaLida = tam;
    fatiar(cru, comeco > 0); }
#endif
}

// --- O ESTADO DO PAINEL ------------------------------------------------------
enum { RG_ZONA_FILTROS = 0, RG_ZONA_ACOES = 1, RG_ZONA_LISTA = 2 };
enum { RG_ACAO_PAUSA = 0, RG_ACAO_ENVIAR = 1, RG_ACAO_QR = 2, RG_ACAO_N = 3 };

static int area;            // RG_* da aba
static int zona;            // RG_ZONA_*
static int acaoFoco;        // RG_ACAO_*
static int erroFoco;        // S08: 0 = Tentar de novo, 1 = Fechar
static int pausado;         // 1 = pausado (S07)
static int foco = -1;       // linha selecionada (indice em vis)
static int detalhe;         // legado para registro_shot
static int novas;           // linhas que chegaram desde a pausa
static long marcaPausa;
static char pausadoHora[16];
static int focoEtapa;       // Tizen 4/5 [etapa]

// S09 Folha (overlay sobre Tela do log)
static int envFolha;        // 1 = aberta
static int envFolhaFase;    // 0 = confirmar ("Agora nao" / "Enviar registro"), 1 = andamento/resultado
static int envFolhaFoco;    // 0 = Agora nao (seguro), 1 = Enviar registro

// S10 Folha (B2: overlay desenhada ACIMA do painel do log)
static int qrFolha;         // 1 = aberta
static int qrFolhaFoco;     // 0 = Concluido, 1 = Tentar de novo (em falha)
static int qrFolhaNuvem;    // 1 = upload nuvem iniciado

// Transicao interna T (superficie unica 55% -> 100% em 160 ms, corte em RM)
#define RG_TROCA_MS 160.0f
static int    envFolhaEstAnt = -1;
static Uint32 envFolhaTrocaIni;
static int    envFolhaTrocaAtiva;
static int    qrFolhaEstAnt = -1;
static Uint32 qrFolhaTrocaIni;
static int    qrFolhaTrocaAtiva;

static float rgTrocaAlfa(int *estAnt, Uint32 *ini, int *ativa, int estAtual) {
  int red = ajustes_animacoes_reduzidas();
  Uint32 agora = SDL_GetTicks();
  if (*estAnt < 0) {
    *estAnt = estAtual;
    *ativa = 0;
    return 1.0f;
  }
  if (estAtual != *estAnt) {
    *estAnt = estAtual;
    if (red) {
      *ativa = 0;
      return 1.0f;
    }
    *ini = agora;
    *ativa = 1;
    return modal21_crossfade(0.0f, RG_TROCA_MS, 0);
  }
  if (!*ativa) return 1.0f;
  if (red) {
    *ativa = 0;
    return 1.0f;
  }
  float dec = (float)(Uint32)(agora - *ini);
  if (dec >= RG_TROCA_MS) {
    *ativa = 0;
    return 1.0f;
  }
  return modal21_crossfade(dec, RG_TROCA_MS, 0);
}

// Contadores de ordem Z para verificacao automatizada de B2
static int rgZOrdemSeq, rgZPainel, rgZQr, rgZEnviar;

static int vis[REG_MAX * 2];
static unsigned char visCtx[REG_MAX * 2];
static int nVis;
#ifdef NV_TOUCH_UI
static ToqueRolagem toqueRegistro, toqueEtapas, toqueAreas;
static float toqueRegistroOffset, toqueEtapasOffset, toqueAreasOffset;
static ToqueRolagem *toqueRegAtiva;
#endif

static int etapasN(void);   // registro_ilha.inc
static int maxAreasVis(void) { return etapasN() > 0 ? RG_N : RG_SISTEMA; }

static void filtrar(void) {
#ifdef NV_TOUCH_UI
  toquerol_limpar(&toqueRegistro); toquerol_limpar(&toqueEtapas);
#endif
  int i;
  nVis = 0;
  for (i = 0; i < nLin; i++) {
    const RegLinha *L = &lin[i];
    if (area == RG_TUDO) { vis[nVis] = i; visCtx[nVis++] = 0; continue; }
    if (area == RG_ERROS) {
      if (L->sev) { vis[nVis] = i; visCtx[nVis++] = 0; }
      continue;
    }
    if (L->grupo == area) { vis[nVis] = i; visCtx[nVis++] = 0; }
  }
}

static int escolherLinhaPadrao(void) {
  int i;
  if (nVis <= 0) return -1;
  for (i = nVis - 1; i >= 0; i--) if (lin[vis[i]].sev) return i;
  return nVis - 1;
}

static void recarregar(void) {
  carregar();
  filtrar();
  if (foco < 0 || foco >= nVis) foco = escolherLinhaPadrao();
}

static void atualizarHoraPausa(void) {
#ifdef REGISTRO_TESTE
  if (regTestePausaHora[0]) { snprintf(pausadoHora, sizeof pausadoHora, "%s", regTestePausaHora); return; }
#endif
  if (nVis > 0 && lin[vis[nVis - 1]].hora[0]) {
    snprintf(pausadoHora, sizeof pausadoHora, "%s", lin[vis[nVis - 1]].hora);
    return;
  }
  time_t tt = time(NULL);
  struct tm tmv;
  localtime_r(&tt, &tmv);
  snprintf(pausadoHora, sizeof pausadoHora, "%02d:%02d:%02d", tmv.tm_hour, tmv.tm_min, tmv.tm_sec);
}

static void pausar(int focoEm) {
  pausado = 1;
  novas = 0;
  marcaPausa = marcaLida;
  atualizarHoraPausa();
  if (nVis > 0) foco = focoEm < 0 ? 0 : focoEm >= nVis ? nVis - 1 : focoEm;
  else foco = -1;
}

static void seguir(void) {
#ifdef NV_TOUCH_UI
  toquerol_limpar(&toqueRegistro);
#endif
  pausado = 0; pausadoHora[0] = 0; novas = 0;
  recarregar();
  foco = escolherLinhaPadrao();
}

#ifdef NV_TOUCH_UI
static int toqueRegistroRolar(const PonteiroRolagem *e) {
  if (e->fase == PONT_ROL_INICIO) {
    toqueRegAtiva = NULL;
    if (telefoneui_ativo() && toquerol_evento(&toqueAreas, e)) { toqueRegAtiva = &toqueAreas; return 1; }
    if (toquerol_evento(&toqueEtapas, e)) toqueRegAtiva = &toqueEtapas;
    else if (toquerol_evento(&toqueRegistro, e)) toqueRegAtiva = &toqueRegistro;
    if (toqueRegAtiva) { pausado = 1; marcaPausa = marcaLida; atualizarHoraPausa(); return 1; }
    return 0;
  }
  return toqueRegAtiva ? toquerol_evento(toqueRegAtiva, e) : 0;
}
#endif

static int qrPermitido(void) { return ajustes_diagnostics_qr() != 0; }
static int maxAcoes(void) { return qrPermitido() ? RG_ACAO_N : RG_ACAO_QR; }
static int qrFolhaEhNuvem(void) {
#ifdef REGISTRO_TESTE
  if (regTesteQrUrl && regTesteQrUrl[0]) return !strncmp(regTesteQrUrl, "https://", 8);
#endif
  return qrFolhaNuvem != 0;
}
static int qrFolhaPodeNuvem(void) {
  return !qrFolhaEhNuvem() && !qrFolhaNuvem && qrPermitido();
}
static int rgMostrarRelogioLocal(void) {
  return !(sessao_logada() && ajustes_relogio_ligado());
}

static void fecharQrFolha(void) {
  if (!qrFolha) return;
  qrFolha = 0;
  qrFolhaFoco = 0;
  qrFolhaNuvem = 0;
  qrFolhaEstAnt = -1;
  qrFolhaTrocaAtiva = 0;
  celb_fechar_dono(CELB_LOG);
  logcloud_esquecer();
}

static void abrirQrFolha(void) {
  if (!qrPermitido()) return;
  envFolha = 0;
  envFolhaEstAnt = -1;
  envFolhaTrocaAtiva = 0;
  qrFolha = 1;
  qrFolhaFoco = 0;
  qrFolhaNuvem = 0;
  qrFolhaEstAnt = -1;
  qrFolhaTrocaAtiva = 0;
#ifdef REGISTRO_TESTE
  if (regTesteQrUrl && regTesteQrUrl[0]) return;
#endif
  celb_abrir_embutido(CELB_LOG, i18n("Baixar via QR"));
}

static void fecharPainel(void) {
  aberto = 0;
  semFonte = 0;
  carregado = 0;
  envFolha = 0;
  fecharQrFolha();
}

static void envMedir(void); // registro_envio.inc

static void rgPontLinhaAtivar(int i, int b) {
  (void)b;
  if (i < 0 || i >= nVis) return;
  pausar(i); zona = RG_ZONA_LISTA;
}
static void rgPontAreaAtivar(int i, int b) {
  (void)b;
  if (i < 0 || i >= maxAreasVis()) return;
  area = i; zona = RG_ZONA_FILTROS; seguir();
}
static void rgPontEtapaAtivar(int a, int b) { (void)b; focoEtapa = a; zona = RG_ZONA_LISTA; }
static void rgPontAcaoFoco(int a, int b) {
  (void)b;
  if (a < 0 || a >= maxAcoes()) return;
  zona = RG_ZONA_ACOES; acaoFoco = a;
}
static void rgPontAcaoAtivar(int a, int b) {
  (void)b;
  if (a < 0 || a >= maxAcoes()) return;
  zona = RG_ZONA_ACOES; acaoFoco = a;
  if (a == RG_ACAO_PAUSA) {
    if (pausado) seguir();
    else pausar(foco >= 0 ? foco : nVis - 1);
  } else if (a == RG_ACAO_ENVIAR) {
    envFolha = 1; envFolhaFase = 0; envFolhaFoco = 0;
    envFolhaEstAnt = -1; envFolhaTrocaAtiva = 0;
  } else if (a == RG_ACAO_QR) {
    abrirQrFolha();
  }
}
static void rgPontErroFoco(int a, int b) { (void)b; erroFoco = a ? 1 : 0; }
static void rgPontErroAtivar(int a, int b) {
  (void)b;
  erroFoco = a ? 1 : 0;
  if (erroFoco == 0) {
    recarregar();
    if (!semFonte && nLin) { zona = RG_ZONA_ACOES; acaoFoco = RG_ACAO_PAUSA; }
  } else {
    fecharPainel();
  }
}
static void rgPontEnvFoco(int a, int b) { (void)b; envFolhaFoco = a ? 1 : 0; }
static void rgPontEnvAtivar(int a, int b) {
  envFolhaFoco = a ? 1 : 0;
  if (b == 0) {
    if (a == 0) envFolha = 0;
    else { envFolhaFase = 1; envFolhaFoco = 0; envMedir(); avisos_enviar_registro_atual(); }
  } else {
    AvisosEnvio env;
    avisos_envio_info(&env);
    int podeTentar = env.estado == 3 && env.motivo != AVISOS_ENVIO_OFFLINE &&
                     env.motivo != AVISOS_ENVIO_INDISPONIVEL;
    if (a == 0 && podeTentar) { envMedir(); avisos_enviar_registro_atual(); }
    else envFolha = 0;
  }
}
static void rgPontQrFoco(int a, int b) { (void)b; qrFolhaFoco = a ? 1 : 0; }
static void rgPontQrAtivar(int a, int b) {
  (void)b;
  if (a == 0) { fecharQrFolha(); return; }
  if (!qrPermitido()) return;
  if (qrFolhaNuvem && logcloud_estado() == LOGCLOUD_FALHOU) {
    logcloud_enviar();
  } else if (qrFolhaPodeNuvem()) {
    qrFolhaNuvem = 1; qrFolhaFoco = 0; logcloud_enviar();
  }
}

static void passoAoVivo(void) {
  Uint32 agora = SDL_GetTicks();
  long m;
  if (agora - ultLeitura < REG_RELER_MS) return;
  ultLeitura = agora;
#ifdef REGISTRO_TESTE
  if (regTesteTexto || regTesteSemFonte) return;
#endif
  fflush(stdout);
  m = marcaAtual();
  if (m == marcaLida) return;
  if (!pausado) { recarregar(); return; }
#ifdef __EMSCRIPTEN__
  novas = (int)(m - marcaPausa);
#else
  { const char *c = registro_arquivo();
    FILE *f = c ? fopen(c, "rb") : NULL;
    if (f) {
      static char buf[REG_JANELA];
      long de = marcaPausa > m - (long)REG_JANELA ? marcaPausa : m - (long)REG_JANELA;
      size_t n, k;
      int q = 0;
      fseek(f, de, SEEK_SET);
      n = fread(buf, 1, sizeof buf, f);
      fclose(f);
      for (k = 0; k < n; k++) if (buf[k] == '\n') q++;
      novas = q;
    } }
#endif
  if (novas < 0) novas = 0;
}

int registro_aberto(void) { return aberto; }
int registro_qr_aberto(void) { return aberto && qrFolha; }
int registro_enviar_folha_aberta(void) { return aberto && envFolha; }

static void abrir(void) {
#ifdef NV_TOUCH_UI
  toquerol_limpar(&toqueAreas); toqueAreasOffset = 0;
#endif
  aberto = 1;
  area = RG_TUDO;
  zona = RG_ZONA_ACOES;
  acaoFoco = RG_ACAO_PAUSA;
  erroFoco = 0;
  pausado = 0;
  pausadoHora[0] = 0;
  foco = -1;
  detalhe = 0;
  novas = 0;
  focoEtapa = 0;
  envFolha = 0;
  envFolhaFase = 0;
  envFolhaFoco = 0;
  fecharQrFolha();
  fflush(stdout);
  recarregar();
}

static int jaAberto = -1;
int registro_ja_aberto(void) {
  if (jaAberto < 0) { char *s = dados_ler("registro-aberto.txt"); jaAberto = s != NULL; free(s); }
  return jaAberto;
}
void registro_abrir(void) {
  if (aberto) return;
  abrir();
  if (!registro_ja_aberto()) { jaAberto = 1; dados_gravar("registro-aberto.txt", "1\n"); }
}

static void fecharAviso(void) {
  if (!aviso) return;
  aviso = 0;
  if (!aberto) carregado = 0;
  dados_gravar("aviso-log.txt", "1\n");
}

void registro_aviso_primeira_vez(void) {
  char *s;
  if (avisoDecidido) return;
  avisoDecidido = 1;
  s = dados_ler("aviso-log.txt");
  if (s) { free(s); return; }
  aviso = 1;
}

void registro_legal_abrir(void) { legal = 2; legalSujo = legalAjustes = 1; }
int registro_legal_aberto(void) { return legal; }
void registro_aviso_legal_conta(const char *nome) {
  snprintf(legalConta, sizeof legalConta, "%s", nome ? nome : "");
  registro_aviso_legal();
  if (legal) legalAjustes = 1;
}
void registro_aviso_legal(void) {
  char *s;
  if (legalVisto) return;
  s = dados_ler("aviso-legal.txt");
  if (s) { free(s); legalVisto = 1; return; }
  legalVisto = 1;
  dados_gravar("aviso-legal.txt", "1\n");
  legal = 1; legalFoco = 0; legalSujo = 1;
}

static int ehAlternar(const SDL_Event *e) {
  if (e->key.repeat) return 0;
  if (e->key.keysym.sym == REG_TECLA_TECLADO) return 1;
  if (e->key.keysym.scancode == REG_SCANCODE_VERMELHA) return 1;
  return 0;
}

static int ehOk(SDL_Keycode k) { return k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE; }

static int temEtapas(void) { return area == RG_SISTEMA && etapasN() > 0; }

static void trocarArea(int d) {
  int maxA = maxAreasVis();
  int a = area + d;
  if (a < 0 || a >= maxA) return;
  area = a; focoEtapa = 0;
  if (pausado) { pausado = 0; pausadoHora[0] = 0; }
  filtrar();
  foco = escolherLinhaPadrao();
}

int registro_envio_aberto(void);
int registro_envio_evento(const SDL_Event *e);
static int legalTv(void) {
#ifdef NV_DESKTOP_UI
  if (layout_desktop_ativo()) return 0;
#endif
  return NV_TELA_W > NV_TELA_H && !layout_modo_mobile();
}

int registro_evento(const SDL_Event *e) {
#ifdef NV_TOUCH_UI
  if (toquerol_navegacao(e)) {
    if (toquerol_livre(&toqueRegistro) && nVis > 0) {
      foco = (int)(toqueRegistroOffset / 48.0f);
      if (foco >= nVis) foco = nVis - 1;
      zona = RG_ZONA_LISTA;
    }
    toquerol_limpar(&toqueRegistro); toquerol_limpar(&toqueEtapas); toquerol_limpar(&toqueAreas);
  }
#endif
  int ehTecla = (e->type == SDL_KEYDOWN || e->type == SDL_KEYUP || e->type == SDL_TEXTINPUT);

  if (e->type == SDL_KEYUP &&
      ((soltarSym && e->key.keysym.sym == soltarSym) ||
       (soltarScan >= 0 && (int)e->key.keysym.scancode == soltarScan))) {
    soltarSym = 0;
    soltarScan = -1;
    return 1;
  }

  if (legal == 1 && e->type == SDL_KEYDOWN && legalTv()) {   // Entendi | Ler o aviso completo
    SDL_Keycode k = e->key.keysym.sym;
    if (k == SDLK_LEFT || k == SDLK_RIGHT) { legalFoco = k == SDLK_RIGHT; legalSujo = 1; return 1; }
    if (ehOk(k) && legalFoco && !e->key.repeat) { registro_legal_abrir(); engolirSoltura(e); return 1; }
  }
  if (legal) {
    if (e->type == SDL_KEYDOWN && !e->key.repeat &&
        (ehOk(e->key.keysym.sym) || nv_tecla_voltar(e))) {
      legal = 0; engolirSoltura(e);
    }
    return ehTecla;
  }

  if (e->type == SDL_KEYDOWN && ehAlternar(e)) {
    fecharAviso();
    if (aberto) fecharPainel();
    else abrir();
    engolirSoltura(e);
    return 1;
  }

  if (!aberto && aviso) {
    if (e->type == SDL_KEYDOWN && !e->key.repeat &&
        (ehOk(e->key.keysym.sym) || nv_tecla_voltar(e))) {
      fecharAviso(); engolirSoltura(e); return 1;
    }
    return ehTecla;
  }

  if (!aberto) return 0;

  // Daqui para baixo o painel e MODAL: nenhuma tecla chega a tela de tras.
  if (e->type == SDL_KEYDOWN) {
    SDL_Keycode k = e->key.keysym.sym;

    // S10 Folha ("Baixar via QR") acima do painel do log (B2).
    if (qrFolha) {
      int falhouNuvem = qrFolhaNuvem && logcloud_estado() == LOGCLOUD_FALHOU;
      int podeNuvem = qrFolhaPodeNuvem();
      int temSegundo = falhouNuvem || podeNuvem;
      if (nv_tecla_voltar(e)) {
        if (!e->key.repeat) { fecharQrFolha(); engolirSoltura(e); }
        return 1;
      }
      if (temSegundo && (k == SDLK_LEFT || k == SDLK_RIGHT)) {
        qrFolhaFoco = !qrFolhaFoco;
        return 1;
      }
      if (ehOk(k) && !e->key.repeat) {
        if (falhouNuvem && qrFolhaFoco == 1) {
          logcloud_enviar();
        } else if (podeNuvem && qrFolhaFoco == 1) {
          qrFolhaNuvem = 1;
          qrFolhaFoco = 0;
          logcloud_enviar();
        } else {
          fecharQrFolha();
        }
        engolirSoltura(e);
        return 1;
      }
      return 1;
    }

    // S09 Folha ("Enviar registro") sobre a Tela do log.
    if (envFolha) {
      if (nv_tecla_voltar(e)) {
        if (!e->key.repeat) { envFolha = 0; engolirSoltura(e); }
        return 1;
      }
      if (envFolhaFase == 0) {
        if (k == SDLK_LEFT || k == SDLK_RIGHT) { envFolhaFoco = !envFolhaFoco; return 1; }
        if (ehOk(k) && !e->key.repeat) {
          if (envFolhaFoco == 0) {
            envFolha = 0;
          } else {
            envFolhaFase = 1;
            envFolhaFoco = 0;
            envMedir();
            avisos_enviar_registro_atual();
          }
          engolirSoltura(e);
        }
        return 1;
      }
      {
        AvisosEnvio env;
        avisos_envio_info(&env);
        int podeTentar = env.estado == 3 &&
                         env.motivo != AVISOS_ENVIO_OFFLINE &&
                         env.motivo != AVISOS_ENVIO_INDISPONIVEL;
        if (podeTentar && (k == SDLK_LEFT || k == SDLK_RIGHT)) {
          envFolhaFoco = !envFolhaFoco;
          return 1;
        }
        if (ehOk(k) && !e->key.repeat) {
          if (podeTentar && envFolhaFoco == 0) {
            envMedir();
            avisos_enviar_registro_atual();
          } else {
            envFolha = 0;
          }
          engolirSoltura(e);
        }
        return 1;
      }
    }

    if (nv_tecla_voltar(e)) { if (!e->key.repeat) { fecharPainel(); engolirSoltura(e); } return 1; }

    // Atalho Azul / F10 abre S10 acima do painel (B2).
    if (qrPermitido() && !e->key.repeat &&
        ((int)e->key.keysym.scancode == NV_SCANCODE_BLUE || k == SDLK_F10)) {
      abrirQrFolha();
      engolirSoltura(e);
      return 1;
    }

    // S08: erro de leitura do arquivo de log.
    if (semFonte || !nLin) {
      if (k == SDLK_LEFT || k == SDLK_RIGHT) { erroFoco = !erroFoco; return 1; }
      if (ehOk(k) && !e->key.repeat) {
        if (erroFoco == 0) {
          recarregar();
          if (!semFonte && nLin) {
            zona = RG_ZONA_ACOES;
            acaoFoco = RG_ACAO_PAUSA;
          }
        } else {
          fecharPainel();
        }
        engolirSoltura(e);
      }
      return 1;
    }

    // Zona 0: Barra de filtros segmentada.
    if (zona == RG_ZONA_FILTROS) {
      int maxA = maxAreasVis();
      if (k == SDLK_LEFT) { trocarArea(-1); }
      else if (k == SDLK_RIGHT) {
        if (area < maxA - 1) trocarArea(1);
        else { zona = RG_ZONA_ACOES; acaoFoco = RG_ACAO_PAUSA; }
      } else if (k == SDLK_DOWN || ehOk(k)) {
        if (temEtapas()) { zona = RG_ZONA_LISTA; }
        else if (nVis > 0) { zona = RG_ZONA_LISTA; if (foco < 0) foco = escolherLinhaPadrao(); }
        if (ehOk(k)) engolirSoltura(e);
      }
      return 1;
    }

    // Zona 1: Botoes da barra (Pausar/Retomar, Enviar, Baixar via QR).
    if (zona == RG_ZONA_ACOES) {
      int nAc = maxAcoes();
      if (acaoFoco >= nAc) acaoFoco = nAc - 1;
      if (k == SDLK_LEFT) {
        if (acaoFoco > 0) acaoFoco--;
        else zona = RG_ZONA_FILTROS;
      } else if (k == SDLK_RIGHT) {
        if (acaoFoco < nAc - 1) acaoFoco++;
      } else if (k == SDLK_DOWN) {
        if (nVis > 0 || temEtapas()) {
          zona = RG_ZONA_LISTA;
          if (foco < 0 && nVis > 0) foco = escolherLinhaPadrao();
        }
      } else if (ehOk(k) && !e->key.repeat) {
        if (acaoFoco == RG_ACAO_PAUSA) {
          if (pausado) seguir();
          else pausar(foco >= 0 ? foco : nVis - 1);
        } else if (acaoFoco == RG_ACAO_ENVIAR) {
          envFolha = 1;
          envFolhaFase = 0;
          envFolhaFoco = 0;
          envFolhaEstAnt = -1;
          envFolhaTrocaAtiva = 0;
        } else if (acaoFoco == RG_ACAO_QR) {
          abrirQrFolha();
        }
        engolirSoltura(e);
      }
      return 1;
    }

    // Tizen 4/5: lista de etapas.
    if (temEtapas()) {
      int n = etapasN();
      if (k == SDLK_UP) { if (focoEtapa > 0) focoEtapa--; else zona = RG_ZONA_FILTROS; }
      else if (k == SDLK_DOWN) { if (focoEtapa < n - 1) focoEtapa++; }
      else if (k == SDLK_LEFT) { zona = RG_ZONA_FILTROS; trocarArea(-1); }
      else if (k == SDLK_RIGHT) { zona = RG_ZONA_ACOES; acaoFoco = RG_ACAO_ENVIAR; }
      return 1;
    }

    // Zona 2: Lista de linhas do log.
    if (k == SDLK_UP) {
      if (foco > 0) {
        if (!pausado) pausar(foco);
        foco--;
      } else {
        zona = RG_ZONA_FILTROS;
      }
    } else if (k == SDLK_DOWN) {
      if (foco < nVis - 1) foco++;
      else if (pausado) seguir();
    } else if (k == SDLK_LEFT || k == SDLK_PAGEUP) {
      if (!pausado && nVis) pausar(foco >= 0 ? foco : nVis - 1);
      foco -= 10;
      if (foco < 0) foco = 0;
    } else if (k == SDLK_RIGHT || k == SDLK_PAGEDOWN) {
      if (foco < nVis - 1) {
        foco += 10;
        if (foco >= nVis) foco = nVis - 1;
      }
    } else if (ehOk(k) && !e->key.repeat) {
      if (pausado) seguir();
      else if (nVis) pausar(foco >= 0 ? foco : nVis - 1);
      engolirSoltura(e);
    }
    return 1;
  }
  return ehTecla;
}

#include "registro_ilha.inc"
#include "registro_envio.inc"

// S12: Aviso legal (840 px Pergunta sobre a tela).
static void legalPonteiro(int a, int b) { (void)a; (void)b; legal = 0; }
static const char LEGAL_TEXTO[] = "Nuvio Legacy é apenas um player. Não hospeda, armazena, indexa, envia nem distribui conteúdo.\nNão vem com fontes: tudo que toca vem de addons, listas, servidores e contas de terceiros que você escolhe.\nVocê é responsável pelo que adiciona e assiste e por ter direito de acesso onde mora.\nO projeto não controla, recomenda nem verifica addons, listas ou serviços e não fornece links para conteúdo sem licença.\nAvisos de direitos autorais devem ir a quem hospeda o conteúdo.\nNão é afiliado ao Stremio, ao Nuvio oficial, a serviços de streaming ou debrid, nem a fabricantes de TV.";
static void legalPontFocar(int a, int b) { (void)b; if (legal == 1 && legalFoco != a) { legalFoco = a; legalSujo = 1; } }
static void legalFolhaMontar(void) {
  TfCena *c = tfMontar(&legalF, 1, legal, TF_PERGUNTA, i18n("Aviso legal"), 1);
  char t[700];
  float y = 126, w = (c->w - 96 - 12) * 0.5f;
  if (legal == 1) {
    if (legalConta[0]) snprintf(t, sizeof t, i18n("Antes de salvar «%s»: Nuvio Legacy é um player. Add-ons e listas são de terceiros e você é responsável pelo que adiciona."), legalConta);
    else snprintf(t, sizeof t, "%s", i18n("Nuvio Legacy é um player. Add-ons e listas são de terceiros e você é responsável pelo que adiciona."));
    y += 29.0f * (float)tfBloco(c, TXT_VOD_21R, t, 48, y, c->w - 96, 29, NV_C_GLASS_FG_66, 5);
    snprintf(t, sizeof t, "%s › %s › %s.", i18n("Ajustes"), i18n("Sobre e ajuda"), i18n("Aviso legal"));
    tfTexto(c, TXT_VOD_21R, t, 48, y, c->w - 96, NV_C_GLASS_FG_66, TF_ESQ);
    y += 54;
    tfBotao(c, 48, y, w, TF_BOTAO_H, i18n("Entendi"), NULL, TFF_BRANCO, !legalFoco, 1, legalPontFocar, NULL, 0, 0);
    tfBotao(c, 60 + w, y, w, TF_BOTAO_H, i18n("Ler o aviso completo"), NULL, TFF_BRANCO, legalFoco, 1, legalPontFocar, NULL, 1, 0);
  } else {
    y += 29.0f * (float)(tfBloco(c, TXT_VOD_21R, i18n(LEGAL_TEXTO), 48, y, c->w - 96, 29, NV_C_GLASS_FG_66, 24) - 1) + 54;
    tfBotao(c, 48, y, 0, TF_BOTAO_H, i18n("Entendi"), NULL, TFF_BRANCO, 1, 1, legalPontFocar, NULL, 0, 0);
  }
  tfPronta(&legalF, y + TF_BOTAO_H + 43);
}
static void legalFolha(void) {
  Uint32 ms = SDL_GetTicks();
  float dt = legalMs && ms - legalMs < 200 ? (float)(ms - legalMs) / 1000.0f : 0.016f;
  legalMs = ms;
  if (!legal) { tfFechar(&legalF); legalConta[0] = 0; if (!tfVisivel(&legalF)) legalAjustes = 0; }
  else if (legalSujo || !legalF.montou || ++legalQuadro % 12 == 0) { legalFolhaMontar(); legalSujo = 0; }
  legalF.semTopo = !legalAjustes && !rgMostrarRelogioLocal();
  tfAtualizar(&legalF, dt);
  tfDesenhar(&legalF);
}
static void desenhaLegal(void) {
  if (legalTv()) { legalFolha(); return; }
  const char *titulo = legal == 1
    ? "As fontes são sua responsabilidade"
    : "Aviso legal";
  const char *texto = legal == 1
    ? "O Nuvio não hospeda nem fornece conteúdo. Você escolhe e executa as fontes que adiciona, e é responsável por usá-las legalmente."
    : LEGAL_TEXTO;
  int relLocal = rgMostrarRelogioLocal();
  float textW = MODAL21_PERGUNTA_W - 88.0f;
  float bodyH = txt_bloco(TXT_PAPEL_BODY, texto, 0, 0, 0, 0, -4000, textW, 28.0f, 0.0f, 24);
  float h = legal == 1 ? 314.0f : fminf(NV_TELA_H - 96.0f, fmaxf(314.0f, 224.0f + bodyH));
  GfxRect r = modal21_p5_destino_pergunta(h);
  float pad = 44.0f;
  float bx = r.x + pad;
  float by = r.y + r.h - pad - MODAL21_BOTAO_H;
  float bw;

  ponteiro_camada();
  rgTelaVeu();
  rgFolhaCard(r, (float)NV_R_PANEL_LG, 1.0f);
  if (relLocal) rgRelogioAvatar(r.x + r.w - pad, r.y + pad + 18.0f, 1.0f);
  { TxtLinha t = txt_linha_corta(TXT_PAPEL_TITLE, titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), 255,
                                 relLocal ? (r.w - pad * 2.0f - 170.0f) : (r.w - pad * 2.0f));
    txt_desenhar_alpha(t, bx, r.y + pad, 1.0f); }
  txt_bloco(TXT_PAPEL_BODY, texto, GFX_TOK_BYTES(NV_C_GLASS_FG_66),
            bx, r.y + 104.0f, textW, 28.0f, GFX_TOK_A(NV_C_GLASS_FG_66), legal == 1 ? 4 : 20);
  bw = modal21_botao((GfxRect){ bx, by, 0.0f, MODAL21_BOTAO_H },
                     "Entendi", NULL, 1, MODAL21_BTN_NORMAL, 1.0f);
  ponteiro_alvo(bx, by, bw, MODAL21_BOTAO_H, NULL, legalPonteiro, 0, 0);
}

static void registro_desenharCorpo_(void);
void registro_desenhar(void) {
  ESCALA_INI();
  registro_desenharCorpo_();
  ESCALA_FIM();
}
static void registro_desenharCorpo_(void) {
#ifdef NV_TOUCH_UI
  toqueRegistro.offset = toqueEtapas.offset = toqueAreas.offset = NULL;
#endif
  if (!aberto && !aviso && !legal && !tfVisivel(&legalF)) return;
  gfx_sem_recorte();
  if (legal || tfVisivel(&legalF)) { desenhaLegal(); if (legal || !(aberto || aviso)) return; }
  if (!aberto && aviso) ponteiro_camada();
  if (aberto) { passoAoVivo(); desenhaPainel(); }
  else desenhaAviso();
}

#ifdef REGISTRO_TESTE
void registro_teste_texto(const char *t) { regTesteTexto = t; regTesteSemFonte = 0; semFonte = 0; carregado = 0; etapasValidas = 0; }
void registro_teste_sem_fonte(int s) { regTesteSemFonte = s; carregado = 0; etapasValidas = 0; }
void registro_teste_estado(int a, int ed, int pausa, int focoLinha, int det, int nov) {
  area = a;
  zona = ed ? RG_ZONA_FILTROS : RG_ZONA_ACOES;
  acaoFoco = RG_ACAO_PAUSA;
  focoEtapa = 0;
  detalhe = det;
  filtrar();
  if (pausa) {
    pausado = 1;
    foco = focoLinha < 0 ? nVis + focoLinha : focoLinha;
    if (foco < 0 || foco >= nVis) foco = escolherLinhaPadrao();
    novas = nov;
    atualizarHoraPausa();
  } else {
    pausado = 0;
    pausadoHora[0] = 0;
    foco = escolherLinhaPadrao();
    novas = 0;
  }
}
int registro_teste_achar(const char *trecho, int ultima) {
  int i, r = -1;
  for (i = 0; i < nVis; i++) if (strstr(lin[vis[i]].t, trecho)) { r = i; if (!ultima) break; }
  return r;
}
void registro_teste_aviso(int a) { aviso = a; }
void registro_teste_foco_etapa(int f) { focoEtapa = f; }
void registro_teste_qr_url(const char *u) { regTesteQrUrl = u; }
void registro_teste_pausa_hora(const char *h) {
  snprintf(regTestePausaHora, sizeof regTestePausaHora, "%s", h ? h : "");
  if (pausado && regTestePausaHora[0])
    snprintf(pausadoHora, sizeof pausadoHora, "%s", regTestePausaHora);
}
void registro_teste_relogio(const char *hhmm, const char *inicial) {
  snprintf(regTesteRelogio, sizeof regTesteRelogio, "%s", hhmm ? hhmm : "");
  snprintf(regTesteInicial, sizeof regTesteInicial, "%s", inicial ? inicial : "");
}
void registro_teste_abrir_s09(void) {
  if (!aberto) abrir();
  fecharQrFolha();
  envFolha = 1; envFolhaFase = 0; envFolhaFoco = 0;
  envFolhaEstAnt = -1; envFolhaTrocaAtiva = 0;
}
void registro_teste_abrir_s10(void) {
  if (!aberto) abrir();
  envFolha = 0;
  abrirQrFolha();
}
void registro_teste_z_ordem(int *zPainel, int *zQr, int *zEnviar) {
  if (zPainel) *zPainel = rgZPainel;
  if (zQr) *zQr = rgZQr;
  if (zEnviar) *zEnviar = rgZEnviar;
}
void registro_teste_estado_foco(int *z, int *a, int *ef, int *qf) {
  if (z) *z = zona;
  if (a) *a = acaoFoco;
  if (ef) *ef = envFolhaFoco;
  if (qf) *qf = qrFolhaFoco;
}
void registro_teste_info(int *outArea, int *outPausado, int *outErroFoco,
                         int *outNVis, int *outEnvFase, int *outFoco,
                         int *outCont, int maxCont) {
  if (outArea) *outArea = area;
  if (outPausado) *outPausado = pausado;
  if (outErroFoco) *outErroFoco = erroFoco;
  if (outNVis) *outNVis = nVis;
  if (outEnvFase) *outEnvFase = envFolhaFase;
  if (outFoco) *outFoco = foco;
  if (outCont && maxCont > 0) {
    int n = maxCont < RG_N ? maxCont : RG_N;
    for (int i = 0; i < n; i++) outCont[i] = cont[i];
  }
}
int registro_teste_aviso_ativo(void) { return aviso; }
int registro_teste_carregar_cont(void) { return regTesteCarregarCont; }
void registro_teste_resetar_carregar_cont(void) { regTesteCarregarCont = 0; }
int registro_teste_etapas_builds(void) { return regTesteEtapasBuilds; }
void registro_teste_resetar_etapas_builds(void) { regTesteEtapasBuilds = 0; }
void registro_teste_n_erros_avisos(int *outErros, int *outAvisos) {
  if (outErros) *outErros = nErros;
  if (outAvisos) *outAvisos = nAvisos;
}
#endif

static size_t rgJsonEsc(char *dst, size_t cap, const char *s, size_t max) {
  size_t o = 0, i = 0;
  while (s[i] && i < max && o + 8 < cap) {
    unsigned char c = (unsigned char)s[i++];
    if (c == '"' || c == '\\') { dst[o++] = '\\'; dst[o++] = (char)c; }
    else dst[o++] = c < 0x20 || c == 0x7f ? ' ' : (char)c;
  }
  if (s[i]) while (o && ((unsigned char)s[i] & 0xC0) == 0x80) { i--; o--; }   // nao corta um caractere ao meio
  dst[o] = 0;
  return o;
}
int registro_celular(int sev, char *dst, size_t cap) {
  size_t w = 0;
  int i, k, q = 0;
  if (!dst || !cap) return 0;
  dst[0] = 0;
  if (!registro_aberto() && (!nLin || SDL_GetTicks() - ultLeitura > 1000)) { int ar = area; fflush(stdout); carregar(); area = ar; filtrar(); }
  if (semFonte) return -1;
  for (i = nLin - 1; i >= 0; i--) {
    char limpo[REG_COL + 64], m[600], ar[64], um[760];
    if (lin[i].sev < sev) continue;
    logexport_redact(lin[i].t + lin[i].msg, limpo, sizeof limpo);
    rgJsonEsc(m, sizeof m, limpo, 260);
    rgJsonEsc(ar, sizeof ar, lin[i].area, 24);
    k = snprintf(um, sizeof um, "%s[\"%s\",\"%s\",\"%s\",%d]", w ? "," : "", lin[i].hora, ar, m, lin[i].sev);
    if (k < 0 || k >= (int)sizeof um) continue;
    if (w + (size_t)k >= cap) break;
    memcpy(dst + w, um, (size_t)k + 1);
    w += (size_t)k; q++;
  }
  return q;
}
