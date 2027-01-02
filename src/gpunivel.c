// Nivel de GPU do .tpk. O porque, os niveis e a regra estao em gpunivel.h.
//
// SEM _Thread_local (a .so do Tizen 4/5 recusa TLS, tests/tpk40_tls.sh): tudo
// aqui roda no fio de desenho, e os estaticos sao so dele.
#include "gpunivel.h"
#include "ajustes.h"
#ifdef NV_TPK
#include "video.h"
#include "mkvfix.h"
#endif
#ifdef NV_ANDROID
#include "android.h"
#endif
#include "gfx.h"
#ifdef NV_ALFA_RETO
#include "webosver.h"
#endif
#include "dados.h"
#include "perfiltv.h"
#include "layout.h"
#include "gl_compat.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef NV_TPK
#include <dlfcn.h>
#include "tpk_egl.h"
#ifdef NV_ANDROID
#include "android.h"
#endif
#endif

// Match android.c's logcat tag; also keep the session file via stdout.
#ifdef NV_ANDROID
#include <android/log.h>
#define printf(...) (__android_log_print(ANDROID_LOG_INFO, "nuvio", __VA_ARGS__), printf(__VA_ARGS__))
#endif

#define GPUN_NIVEL_AUTO_MAX 2   // Effects only; resolution is independent.
#define GPUN_ARQ "gpu-nivel.txt"
static int nivel = 0, adaptativo = 0, decidido = 0;
static const char *origem = "padrao";
static char renderer[160] = "?", versaoGl[160] = "?", modelo[96] = "?", tizen[32] = "?";
static unsigned long chave;
static int telaW = 1920, telaH = 1080;
// Explicit 720p target or 4K fallback (1920x1080, gpun_alvo_1080).
static GLuint intFbo, intTex;
// RCAS input: the upscaled frame at drawable size (only SGSR sharp / FSR 1).
static GLuint rcasFbo, rcasTex;
static int rcasFalhou, upAlgo, upNitidez;
static int alvo1080, prefFixa, upscaleSgsr;
static int forca720, ampliarApp;
static int intW, intH, intFalhou, intLigado;
// Descarte (glInvalidateFramebuffer ou glDiscardFramebufferEXT).
typedef void (*PfnDescarte)(GLenum, GLsizei, const GLenum *);
static PfnDescarte descarte;
#if !defined(NV_ANDROID) && !defined(NV_GPUN_TESTE)
static const char *descarteNome = "nenhum";
#endif
static int profStencil;   // a janela tem profundidade/stencil para descartar
static int optB2 = 1, optB2Lido = 0;
int gpun_n_descartes = 0;
#ifdef NV_ALFA_RETO
// ALFA RETO (alfareto.h). Com alvo interno ligado a divisao entra no ultimo passe dele; senao o
// quadro com video por baixo vai para retoFbo, do tamanho da janela, e um passe 1:1 o escreve nela.
static GLuint retoFbo, retoTex;
static int retoAtiva, retoChave = -1, retoFalhou, retoLigado, retoVideo, retoFuroAnt, retoNuAnt;
#endif

static int optIgualCi(const char *p, size_t n, const char *alvo) {
  size_t i = 0;
  for (; i < n && alvo[i]; i++) {
    unsigned char a = (unsigned char)p[i], b = (unsigned char)alvo[i];
    if (a >= 'A' && a <= 'Z') a = (unsigned char)(a - 'A' + 'a');
    if (b >= 'A' && b <= 'Z') b = (unsigned char)(b - 'A' + 'a');
    if (a != b) return 0;
  }
  return i == n && alvo[i] == '\0';
}

static int optDesligadaEm(const char *s) {
  const char *p = s;
  while (p && *p) {
    const char *ini;
    size_t n;
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n' ||
           *p == ',' || *p == ';' || *p == ':')
      p++;
    if (!*p) break;
    ini = p;
    while (*p && *p != ' ' && *p != '\t' && *p != '\r' && *p != '\n' &&
           *p != ',' && *p != ';' && *p != ':')
      p++;
    n = (size_t)(p - ini);
    if (optIgualCi(ini, n, "b2") || optIgualCi(ini, n, "all")) return 1;
  }
  return 0;
}

void gpun_opt_b2_atualizar(void) {
  int desligado = optDesligadaEm(getenv("NUVIO_OPT_OFF"));
  if (!desligado) {
    FILE *fp = nv_opt_arquivo();
    if (fp) {
      char buf[256];
      size_t lido = fread(buf, 1, sizeof buf - 1, fp);
      fclose(fp);
      buf[lido] = '\0';
      desligado = optDesligadaEm(buf);
    }
  }
  optB2 = !desligado;
  optB2Lido = 1;
}

int gpun_opt_b2(void) {
  if (!optB2Lido) gpun_opt_b2_atualizar();
  return optB2;
}

int gpun_descarte_ativo(void) {
  return descarte != NULL && gpun_opt_b2();
}
// Three-second live FPS reports; see gpunivel.h for the ladder contract.
static int bloqueado;
static double fpsNivel[3]; // Retained in the version-1 disk format.
static int relatoCena, relatosLentos, relatosRapidos, relatosValidos;
static int relatoTentativa = -1;
static int degrau, foscoVetado, vetoArranques, vidroVetado, vidroArranques, recuperacaoEspera, recuperacaoBase = 100, provaResolucao;
static void aplicar(int n, const char *motivo);
static unsigned efeitos, semGanho;
static int testePasso, testeAntes;
static double testeFps, medidaMs, medidaRuim;
static int medidaN, medidaTransiente, testeGanhos;

int gpun_efeito_ativo(int passo) { return !!(efeitos & (1u << (passo - 1))); }
static void aplicarEscada(void) {
  aplicar(gpun_efeito_ativo(4) ? 2 : gpun_efeito_ativo(3) ? 1 : 0,
          "automatic effects ladder");
}

static void reiniciarMedida(void) {
  decidido = bloqueado = 0;
  relatoCena = relatosLentos = relatosRapidos = relatosValidos = 0;
  degrau = foscoVetado = vetoArranques = vidroVetado = vidroArranques = recuperacaoEspera = 0;
  recuperacaoBase = 100;
  relatoTentativa = -1;
  efeitos = semGanho = 0; testePasso = 0;
  medidaMs = medidaRuim = 0; medidaN = medidaTransiente = testeGanhos = 0;
  memset(fpsNivel, 0, sizeof fpsNivel);
}

#ifndef GL_FRAMEBUFFER_BINDING
#define GL_FRAMEBUFFER_BINDING 0x8CA6
#endif
#define NV_GL_COLOR   0x1800   // GL_COLOR (ES3) == GL_COLOR_EXT
#define NV_GL_DEPTH   0x1801
#define NV_GL_STENCIL 0x1802

static unsigned long djb2(const char *s, unsigned long h) {
  while (s && *s) h = h * 33u + (unsigned char)*s++;
  return h;
}
static int alvoAltura(void) { return forca720 ? 720 : alvo1080 ? (int)NV_TELA_H : telaH; }
static void atualizarChave(void) {
  chave = djb2(tizen, djb2(modelo, djb2(versaoGl, djb2(renderer, 5381))));
  // Native 4K keeps its own key (4x the pixels); 1080p/720p also match alvoH.
  if (telaW > (int)NV_TELA_W && !forca720 && !alvo1080) chave = djb2("4k", chave);
}

static const char *glTxt(GLenum e) {
  const char *s = (const char *)glGetString(e);
  return s ? s : "?";
}

#if !defined(NV_ANDROID) && !defined(NV_GPUN_TESTE)
// "OpenGL ES 3.2 ..." -> 3. So um contexto que SE DIZ 3.x ganha as funcoes de 3.x.
static int versaoEs(const char *v) {
  int ma = 0, mi = 0;
  if (v && sscanf(v, "OpenGL ES %d.%d", &ma, &mi) >= 1) return ma;
  return 0;
}

// Extensao inteira na lista (sem casar prefixo de outra).
static int temExt(const char *lista, const char *nome) {
  size_t n = strlen(nome);
  const char *p = lista;
  while (p && (p = strstr(p, nome)) != NULL) {
    if ((p == lista || p[-1] == ' ') && (p[n] == ' ' || p[n] == 0)) return 1;
    p += n;
  }
  return 0;
}
#endif

#ifdef NV_TPK
// Modelo e versao da Tizen pela API nativa (a mesma que o host .NET le em
// Tizen.System.Information), por dlopen: o link da .so nao ganha dependencia
// nova, e sem a biblioteca fica "?".
static void infoPlataforma(void) {
  static const char *const libs[] = { "libcapi-system-info.so.0", "libcapi-system-info.so", NULL };
  int (*get)(const char *, char **) = NULL;
  void *h = NULL;
  int i;
  for (i = 0; libs[i] && !h; i++) h = dlopen(libs[i], RTLD_NOW);
  if (h) *(void **)&get = dlsym(h, "system_info_get_platform_string");
  if (!get) return;
  { char *v = NULL;
    if (get("http://tizen.org/feature/platform.version", &v) == 0 && v) {
      snprintf(tizen, sizeof tizen, "%s", v); free(v); video_tpk_tizen_definir(tizen); } }
  { char *v = NULL;
    if (get("http://tizen.org/system/model_name", &v) == 0 && v) {
      snprintf(modelo, sizeof modelo, "%s", v); free(v); } }
}

// A lista em linhas de ~480 caracteres, sem o prefixo "GL_" (compacta).
static void logExtensoes(const char *ext) {
  char linha[560];
  int n = 0, total = 0;
  const char *p = ext;
  linha[0] = 0;
  while (p && *p) {
    const char *f;
    size_t t;
    while (*p == ' ') p++;
    if (!*p) break;
    f = strchr(p, ' ');
    t = f ? (size_t)(f - p) : strlen(p);
    if (t > 3 && !strncmp(p, "GL_", 3)) { p += 3; t -= 3; }
    if (n + (int)t + 1 > 480) { printf("[gl] ext: %s\n", linha); n = 0; linha[0] = 0; }
    if (t < sizeof linha - 2) { memcpy(linha + n, p, t); n += (int)t; linha[n++] = ' '; linha[n] = 0; }
    total++;
    p += t;
  }
  if (n) printf("[gl] ext: %s\n", linha);
  printf("[gl] %d extensoes\n", total);
}
#endif

static void gravar(void) {
  char buf[1024];
  int alvoH = alvoAltura();
  // Manual effects skip the ladder, but clearing the frost mark must still stick.
  if (!adaptativo && !prefFixa) return;
  snprintf(buf, sizeof buf, "versao=1\nchave=%lx\nnivel=%d\ngpu=%s\ngl=%s\nmodelo=%s\ntizen=%s\n"
           "avaliacao=1\nbloqueado=%d\nfps0=%.3f\nfps1=%.3f\nfps2=%.3f\nfoscoVetado=%d\nvetoArranques=%d\n"
           "vidroVetado=%d\nvidroArranques=%d\nalvoH=%d\n",
           chave, nivel, renderer, versaoGl, modelo, tizen,
           bloqueado, fpsNivel[0], fpsNivel[1], fpsNivel[2], foscoVetado, vetoArranques,
           vidroVetado, vidroArranques, alvoH);
  if (!dados_gravar(GPUN_ARQ, buf)) printf("[gpu-nivel] nao gravou %s\n", GPUN_ARQ);
}

#if (defined(NV_TPK) || defined(NV_ANDROID) || defined(NV_WEBOS) || defined(NV_GPUN_TESTE)) && !defined(NV_TPK_NIVEL_FORCADO)
static void ler(void) {
  char *t = dados_ler(GPUN_ARQ);
  unsigned long c = 0;
  int v = 0, n = -1, veto = 0, arranques = 0, vVeto = 0, vArr = 0, ah = 0;
  const char *p;
  if (!t) { printf("[gpu-nivel] sem %s: comeca do 0\n", GPUN_ARQ); return; }
  if ((p = strstr(t, "versao=")) != NULL) v = atoi(p + 7);
  if ((p = strstr(t, "chave=")) != NULL) c = strtoul(p + 6, NULL, 16);
  if ((p = strstr(t, "nivel=")) != NULL) n = atoi(p + 6);
  if ((p = strstr(t, "foscoVetado=")) != NULL) veto = atoi(p + 12) == 1;
  if ((p = strstr(t, "vetoArranques=")) != NULL) arranques = atoi(p + 14);
  if ((p = strstr(t, "vidroVetado=")) != NULL) vVeto = atoi(p + 12) == 1;
  if ((p = strstr(t, "vidroArranques=")) != NULL) vArr = atoi(p + 15);
  if ((p = strstr(t, "alvoH=")) != NULL) ah = atoi(p + 6);
  free(t);
  if (v != 1 || n < 0 || n > 3) { printf("[gpu-nivel] %s invalido: comeca do 0\n", GPUN_ARQ); return; }
  if (c != chave) {
    printf("[gpu-nivel] %s de outra GPU/driver/firmware (chave %lx, agora %lx): mede de novo do 0\n",
           GPUN_ARQ, c, chave);
    return;
  }
  {
    int curH = alvoAltura();
    if (ah > 0 && ah != curH) veto = arranques = vVeto = vArr = 0;
  }
  // Keep failed-trial bits boot-scoped; only hardware vetoes and their expiry
  // counters persist across sessions.
  foscoVetado = veto; vetoArranques = arranques;
  vidroVetado = vVeto; vidroArranques = vArr;
  semGanho = 0;
  nivel = degrau = 0;
}
#endif

static void aplicar(int n, const char *porque) {
  if (n < 0) n = 0;
  if (n > 3) n = 3;
  // No arranque (porque vazio) so fala quando ha o que dizer: na LG e no .wgt
  // o nivel e sempre 0 e o log deles nao ganha linha nova.
  if (n != nivel || (!porque[0] && strcmp(origem, "padrao")))
    printf("[gpu-nivel] nivel %d -> %d (%s)\n", nivel, n, porque[0] ? porque : origem);
  nivel = n;
  // Minimal's global flat-glass shortcut would override forced frost/outline.
  // Automatic uses only the light budget after its animation step.
  gfx_definir_efeitos_leves(adaptativo ? gpun_efeito_ativo(3) &&
                           (ajustes_efeitos_automaticos() & 4) : nivel >= 1);
  gfx_definir_efeitos_minimos(!adaptativo && nivel >= 2);
  fflush(stdout);
}

int gpun_upscale_suportado(void) {
#ifdef NV_TPK
  if (!tpkEgl.GetCurrentContext || eglGetCurrentContext() == EGL_NO_CONTEXT) return 0;
#else
  if (!SDL_GL_GetCurrentContext()) return 0;
#endif
  const char *gpu = (const char *)glGetString(GL_RENDERER);
  if (!gpu || strstr(gpu, "Mali-4")) return 0;
#ifdef NV_ANDROID
  // Homatics Box R 4K Plus (Mali-G31, 27/11/2026): drawing the 720p UI into a
  // 3840x2160 surface every frame held the menus at ~25 fps (swap 36 ms, draw
  // 2 ms). The box's own scaler upscales a 1080p/720p surface for free, as it
  // does for every other app, so this GPU tier keeps the TV's scaler.
  if (strstr(gpu, "Mali-G31") || strstr(gpu, "Mali-G51")) return 0;
#endif
#if (!defined(__APPLE__) && !defined(_WIN32)) || defined(NV_GLES_NO_MAC)
  GLint range[2], precision = 0;
  glGetShaderPrecisionFormat(GL_FRAGMENT_SHADER, GL_HIGH_FLOAT, range, &precision);
  if (!precision) return 0;
#endif
  return 1;
}

void gpun_ampliar_app(int app) {
  // Owner scope (#205): app scaling covers 720->1080, 720->4K and 1080->4K.
  // Automatic/4K falling back to a 1080 target is the same opt-in 1080->4K path.
  // The caller supplies panel eligibility via ajustes_ampliar_app(). A 4K panel
  // may grant only 1080p (C9); drawable size must not veto its 720p upscaler.
  int novo = app && upscaleSgsr;
  if (novo == ampliarApp) return;
  ampliarApp = novo;
  if ((!forca720 && !alvo1080) || (forca720 && telaW <= 1280 && telaH <= 720))
    printf("[gpu-nivel] ampliar=tv upscale=bilinear %dx%d -> %dx%d\n",
           telaW, telaH, telaW, telaH);
}

static void alvoApagar(GLuint *fbo, GLuint *tex) {
  if (*fbo) glDeleteFramebuffers(1, fbo);
  if (*tex) glDeleteTextures(1, tex);
  *fbo = *tex = 0;
}

// RGBA target; returns the FBO status (0 when both are already deleted).
static GLenum alvoCriar(GLuint *fbo, GLuint *tex, int w, int h) {
  GLint ant = 0;
  GLenum st;
  glGenTextures(1, tex);
  glBindTexture(GL_TEXTURE_2D, *tex);
  // RGBA: o alpha e o canal do furo do video (gfx_furo) e tem de chegar a janela.
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  gfx_tex_esquecer(0);
  glGetIntegerv(GL_FRAMEBUFFER_BINDING, &ant);
  glGenFramebuffers(1, fbo);
  glBindFramebuffer(GL_FRAMEBUFFER, *fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, *tex, 0);
  st = glCheckFramebufferStatus(GL_FRAMEBUFFER);
  glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)ant);
  if (st != GL_FRAMEBUFFER_COMPLETE) alvoApagar(fbo, tex);
  return st;
}

void gpun_iniciar(int w, int h) { gpun_iniciar_alvo(w, h, 0, 0); }

void gpun_iniciar_alvo(int w, int h, int forcar720, int alvo1080Inicial) {
  const char *ext = "";
  GLint db = 0, sb = 0;
  reiniciarMedida();
  degrau = foscoVetado = 0;
  nivel = adaptativo = prefFixa = 0; origem = "padrao";
  alvoApagar(&intFbo, &intTex);
  alvoApagar(&rcasFbo, &rcasTex);
  rcasFalhou = 0;
  intW = intH = intFalhou = intLigado = ampliarApp = 0;
#ifdef NV_ALFA_RETO
  alvoApagar(&retoFbo, &retoTex);
  retoFalhou = retoLigado = retoVideo = retoFuroAnt = retoNuAnt = gfx_furos_abertos = gfx_furo_marca = 0;
#endif
  telaW = w > 0 ? w : 1920;
  telaH = h > 0 ? h : 1080;
  forca720 = forcar720 ? 1 : 0;
  alvo1080 = !forca720 && alvo1080Inicial && telaW > (int)NV_TELA_W ? 1 : 0;
#ifdef NV_ANDROID
  // #266: marca onde a Shield trava dentro de "rede_preparar" (as consultas GL
  // logo apos o primeiro SwapWindow sao a outra suspeita).
  android_etapa("gpun_iniciar: glGetString");
  printf("[gl] consultando o driver\n"); fflush(stdout);
#endif
  snprintf(renderer, sizeof renderer, "%s", glTxt(GL_RENDERER));
  snprintf(versaoGl, sizeof versaoGl, "%s", glTxt(GL_VERSION));
  upscaleSgsr = gpun_upscale_suportado();
  ext = glTxt(GL_EXTENSIONS);
#ifdef NV_ANDROID
  android_etapa("gpun_iniciar: GL_DEPTH_BITS");
#endif
  glGetIntegerv(GL_DEPTH_BITS, &db);
  glGetIntegerv(GL_STENCIL_BITS, &sb);
#ifdef NV_TPK
  infoPlataforma();
  printf("[gl] GL_VERSION=%s\n", versaoGl);
  printf("[gl] GL_RENDERER=%s | GL_VENDOR=%s\n", renderer, glTxt(GL_VENDOR));
  printf("[gl] GL_SHADING_LANGUAGE_VERSION=%s\n", glTxt(GL_SHADING_LANGUAGE_VERSION));
  printf("[gl] janela: profundidade=%d stencil=%d | TV %s / Tizen %s\n", (int)db, (int)sb, modelo, tizen);
  logExtensoes(ext);
  // ES3 so se o contexto SE DIZ 3.x e o ponteiro existe; senao a extensao.
  if (tpkEgl.GetProcAddress) {
    if (versaoEs(versaoGl) >= 3) {
      *(void **)&descarte = tpkEgl.GetProcAddress("glInvalidateFramebuffer");
      if (descarte) descarteNome = "glInvalidateFramebuffer (ES3)";
    }
    if (!descarte && temExt(ext, "GL_EXT_discard_framebuffer")) {
      *(void **)&descarte = tpkEgl.GetProcAddress("glDiscardFramebufferEXT");
      if (descarte) descarteNome = "glDiscardFramebufferEXT";
    }
  }
  profStencil = db > 0 || sb > 0;
  printf("[gl] descarte de alvo: %s%s\n", descarteNome,
         descarte && profStencil ? " (+ profundidade/stencil da janela no fim do quadro)" : "");
#elif defined(NV_ANDROID)
  // Same facts as the .tpk log, for the Android field logs: which GPU, which
  // buffers the window got (a depth/stencil the app never asked for is
  // bandwidth written back every frame unless discarded below).
  printf("[gl] GL_RENDERER=%s | %s\n", renderer, versaoGl);
  printf("[gl] janela: profundidade=%d stencil=%d\n", (int)db, (int)sb);
  // SEM DESCARTE NO ANDROID (#318). A 2.0.1 carregou o glDiscardFramebufferEXT
  // e, com ele, gpun_descartar_cor passou a valer nos FBOs do desfoque, que
  // rodam justo quando a tela nova traz arte nova. No Xiaomi MiTV-AFKR0
  // (Mali-G31) a tela piscava e congelava depois do OK; a teste-318.1, sem
  // ele (e sem o gputempo), consertou. O ganho nunca foi medido no Android: os
  // alvos do desfoque sao pequenos e so rodam na troca de arte, e a
  // profundidade da janela o EGL ja nao preserva depois do swap (os drivers
  // Mali/Adreno nem a gravam de volta). Pouco a poupar, risco provado. Fica so
  // a linha do log, para o relato de campo.
  (void)ext;
  profStencil = 0;
  printf("[gl] descarte de alvo: nenhum (Android, #318)\n");
#else
#if !defined(NV_GPUN_TESTE)
  if (SDL_GL_GetCurrentContext()) {
    if (versaoEs(versaoGl) >= 3) {
      *(void **)&descarte = SDL_GL_GetProcAddress("glInvalidateFramebuffer");
      if (descarte) descarteNome = "glInvalidateFramebuffer (ES3)";
    }
    if (!descarte && temExt(ext, "GL_EXT_discard_framebuffer")) {
      *(void **)&descarte = SDL_GL_GetProcAddress("glDiscardFramebufferEXT");
      if (descarte) descarteNome = "glDiscardFramebufferEXT";
    }
    profStencil = db > 0 || sb > 0;
    if (descarte)
      printf("[gl] descarte de alvo: %s%s\n", descarteNome,
             profStencil ? " (+ profundidade/stencil da janela no fim do quadro)" : "");
  }
#else
  (void)ext; (void)db; (void)sb;
#endif
#ifdef __APPLE__
  snprintf(modelo, sizeof modelo, "mac");
#elif defined(NV_LINUX_DESKTOP)
  snprintf(modelo, sizeof modelo, "linux-desktop");
#endif
#endif
  ptv_definir_gpu_fraca(ptv_gpu_fraca(renderer));
#ifdef NV_TPK
  ptv_definir_gpu_utgard(ptv_gpu_utgard(renderer));   // #286: mip na CPU e heroi de 960
#endif
  atualizarChave();
#ifdef NV_ALFA_RETO
  retoChave = -2;   // a primeira leitura sempre escreve no log
  gpun_alfa_reler();
#endif

#if defined(NV_TPK_NIVEL_FORCADO)
  nivel = NV_TPK_NIVEL_FORCADO;
  origem = "forcado na build (NV_TPK_NIVEL_FORCADO)";
#elif defined(NV_TPK) || defined(NV_ANDROID) || defined(NV_WEBOS)
  // ANDROID tambem mede: TV box e Google TV vao de Mali-G52 a GPUs bem mais
  // fortes. Na TCL Smart TV Pro o vidro + cor viva dava 29 fps sustentado.
  // LG TAMBEM (2.0.1): log de uma LG webOS 5+ com Mali-G52 r23 na 2.0.0, 668
  // amostras de FPS, mediana 25 e 504 abaixo de 40, em todas as telas (perfil,
  // menu, ajustes, home) e com vidro desligado. A LG ficava no nivel 0 para
  // sempre. Quem roda a 60 (C9, Mali-G510, Mali-G52 r46) nao desce: a regra
  // so mexe com FPS < 45 e a espera da GPU dominando o quadro.
  adaptativo = 1;
  origem = "adaptativo";
  ler();
  // The frost veto is evidence, not a life sentence: same fingerprint, frost is
  // proven again every GPUN_VETO_ARRANQUES launches (~18 s of ladder if still slow).
  if (foscoVetado || vidroVetado) {
    if (foscoVetado && ++vetoArranques >= GPUN_VETO_ARRANQUES) {
      foscoVetado = vetoArranques = 0;
      printf("[gpu-escada] frost veto expired, measuring again\n");
    }
    if (vidroVetado && ++vidroArranques >= GPUN_VETO_ARRANQUES) {
      vidroVetado = vidroArranques = 0;
      printf("[gpu-escada] glass veto expired, measuring again\n");
    }
    gravar();
  }
  // Mesmo GPU fraca precisa da referencia no 0 antes de reduzir efeitos.
#else
  { const char *e = getenv("NUVIO_GPU_NIVEL");
#if defined(__APPLE__) || defined(NV_LINUX_DESKTOP)
    if (e && *e) { nivel = atoi(e); origem = "NUVIO_GPU_NIVEL"; }
#else
    (void)e;
#endif
  }
#endif
  aplicar(nivel, "");
}

// Effects preference on every platform: 0 automatic, 1 full, 2 light, 3 minimal.
// Completos/Leves fixam o nivel e desligam a medida; Automatico volta a medir
// a partir do que esta gravado (ou do 0). Build com NV_TPK_NIVEL_FORCADO
// ignora: o canario de teste manda.
void gpun_forcar_720(void) {
  if (forca720) return;
  forca720 = 1;
  alvo1080 = 0;
  printf("[gpu-nivel] ajuste: interface 720p, efeitos independentes\n");
  atualizarChave();
#if (defined(NV_TPK) || defined(NV_ANDROID) || defined(NV_WEBOS) || defined(NV_GPUN_TESTE)) && !defined(NV_TPK_NIVEL_FORCADO)
  if (!prefFixa) {
    reiniciarMedida();
    adaptativo = 1; origem = "adaptativo"; nivel = 0;
    ler();
    aplicar(nivel, "adaptive 720p");
  }
#endif
}

void gpun_preferencia(int p) {
#if !defined(NV_TPK_NIVEL_FORCADO)
  prefFixa = p >= 1 && p <= 3;
  if (prefFixa) {
    efeitos = semGanho = 0;
    testePasso = degrau = 0;
  }
  if (p == 3) { adaptativo = 0; aplicar(2, "ajuste: efeitos minimos"); return; }
  if (p == 1) { adaptativo = 0; aplicar(0, "ajuste: efeitos completos"); return; }
  if (p == 2) {
    adaptativo = 0;
    // Mali-4xx stalls at level 1; preserve its established Light safeguard.
    aplicar(ptv_gpu_utgard(renderer) ? 2 : 1, "ajuste: efeitos leves");
    return;
  }
  reiniciarMedida();
  adaptativo = 1; origem = "adaptativo"; nivel = 0;
#if defined(NV_TPK) || defined(NV_ANDROID) || defined(NV_WEBOS) || defined(NV_GPUN_TESTE)
  ler();
#endif
  aplicar(nivel, "ajuste: automatico");
#else
  (void)p;
#endif
}

void gpun_alvo_1080(void) {
  if (alvo1080 || forca720 || telaW <= (int)NV_TELA_W) return;
  alvo1080 = 1;
  printf("[gpu-nivel] interface 4K -> alvo interno %dx%d ampliado para %dx%d\n",
         (int)NV_TELA_W, (int)NV_TELA_H, telaW, telaH);
  // The level measured at 4K was paid for 4x the pixels: measure again at
  // 1080p, from what this GPU saved for 1080p (the old key), unless the person
  // fixed "Efeitos visuais".
  atualizarChave();
#if (defined(NV_TPK) || defined(NV_ANDROID) || defined(NV_WEBOS) || defined(NV_GPUN_TESTE)) && !defined(NV_TPK_NIVEL_FORCADO)
  if (!prefFixa) {
    reiniciarMedida();
    adaptativo = 1; origem = "adaptativo"; nivel = 0;
    ler();
    aplicar(nivel, "interface em 1080p: mede de novo");
  }
#else
  (void)prefFixa;
#endif
  fflush(stdout);
}
int gpun_alvo_1080_ativo(void) { return alvo1080; }

int gpun_nivel(void) { return nivel; }
int gpun_degrau(void) { return degrau; }
int gpun_em_teste(void) { return testePasso != 0; }
void gpun_resolucao_em_prova(int ativa) { provaResolucao = ativa; }
int gpun_fosco_vetado(void) { return !prefFixa && (foscoVetado || gpun_efeito_ativo(2)); }
int gpun_vidro_vetado(void) { return !prefFixa && (vidroVetado || gpun_efeito_ativo(4)); }
void gpun_fosco_reiniciar(void) {
  foscoVetado = vetoArranques = vidroVetado = vidroArranques = 0;
  efeitos &= ~(2u | 8u); semGanho &= ~(2u | 8u);
  if (testePasso) efeitos &= ~(1u << (testePasso - 1));
  testePasso = 0; relatosLentos = relatosRapidos = 0;
  degrau = 4;
  while (degrau && !gpun_efeito_ativo(degrau)) degrau--;
  if (adaptativo) aplicarEscada();
  gravar();
}
int gpun_efeitos_automaticos(void) {
  return adaptativo && (nivel > 0 || efeitos ||
                        (foscoVetado && (ajustes_efeitos_automaticos() & 2)) ||
                        (vidroVetado && (ajustes_efeitos_automaticos() & 8)));
}
void gpun_definir_nivel(int n) { aplicar(n, "definido por gpun_definir_nivel"); }

void gpun_log_perfil(long memMB, int texMb, int fios, int heroi) {
#ifdef NV_TPK
  printf("[perfil] tpk mem=%ldMB gpu=\"%s\"%s tizen=%s modelo=%s -> tex=%dMB fios=%d heroi=%d"
         " escala=%s efeitos=%s nivel=%d (%s)\n",
         memMB, renderer, ptv_gpu_fraca_atual() ? " (fraca)" : "", tizen, modelo, texMb, fios, heroi,
         forca720 ? "1280x720->1920x1080" : alvo1080 ? "1920x1080->4K" : "1920x1080",
         nivel >= 2 ? "minimos" : nivel >= 1 ? "leves" : "cheios", nivel, origem);
  fflush(stdout);
#else
  (void)memMB; (void)texMb; (void)fios; (void)heroi;
#endif
}

void gpun_descartar_cor(int padrao) {
  GLenum a;
  if (!descarte) return;
#ifndef NV_TPK
  if (!gpun_opt_b2()) return;
#endif
  if (padrao) {
    GLint fb = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &fb);
    a = fb == 0 ? NV_GL_COLOR : GL_COLOR_ATTACHMENT0;
  } else {
    a = GL_COLOR_ATTACHMENT0;
  }
  descarte(GL_FRAMEBUFFER, 1, &a);
  gpun_n_descartes++;
}

void gpun_redimensionar(int w, int h) {
#if defined(NV_TOUCH_UI) || defined(NV_TPK)
  if (w <= 0 || h <= 0) return;
  // Switching TV/Mobile can change the logical canvas without resizing the
  // drawable. A fixed logical target must be rebuilt in that case too.
  if (w == telaW && h == telaH &&
      (!alvo1080 || (intW == (int)NV_TELA_W && intH == (int)NV_TELA_H))) return;
  if (intLigado) glBindFramebuffer(GL_FRAMEBUFFER, 0);
  alvoApagar(&intFbo, &intTex);
  alvoApagar(&rcasFbo, &rcasTex);
  rcasFalhou = 0;
  intW = intH = intFalhou = intLigado = 0;
  telaW = w; telaH = h;
#else
  (void)w; (void)h;
#endif
}

int gpun_ampliacao_ativa(void) {
  return ampliarApp && !intFalhou && intW > 0 && intH > 0 &&
         telaW > intW && telaH > intH;
}

// Settings > This TV > Upscaling algorithm, applied only while the app upscales.
// 0 Automatic: fractional SGSR, integer Sharp-Bilinear (the original rule).
// 1 SGSR, 2 SGSR sharp (+RCAS), 3 FSR 1 (EASU+RCAS), 4 Lanczos, 5 Bilinear.
enum { UP_BILINEAR, UP_NITIDA, UP_SGSR, UP_EASU, UP_LANCZOS };
static int upEtapa(void) {
  if (!gpun_ampliacao_ativa()) return UP_BILINEAR;
  switch (upAlgo) {
    case 1: case 2: return UP_SGSR;
    case 3: return UP_EASU;
    case 4: return UP_LANCZOS;
    case 5: return UP_BILINEAR;
  }
  return telaW % intW || telaH % intH ? UP_SGSR : UP_NITIDA;
}
static int upRcas(void) {
  return gpun_ampliacao_ativa() && (upAlgo == 2 || upAlgo == 3) && upNitidez > 0 && !rcasFalhou;
}
static const char *upscaleAlgoNome(void) {
  static const char *N[] = { "bilinear", "sharp-bilinear", "sgsr", "easu", "lanczos" };
  static const char *R[] = { "", "", "sgsr+rcas", "easu+rcas", "" };
  return upRcas() ? R[upEtapa()] : N[upEtapa()];
}

void gpun_ampliacao(int algo, int nitidez) {
  if (algo == upAlgo && nitidez == upNitidez) return;
  upAlgo = algo; upNitidez = nitidez;
  printf("[gpu-nivel] choice=%d upscale=%s nitidez=%d app=%d target=%dx%d drawable=%dx%d active=%d\n",
         upAlgo, upscaleAlgoNome(), upNitidez, ampliarApp, intW, intH, telaW, telaH,
         gpun_ampliacao_ativa());
  fflush(stdout);
}

static int intPreparar(void) {
  GLenum st;
  if (intFbo) return 1;
  if (intFalhou) return 0;
  if (alvo1080) { intW = (int)NV_TELA_W; intH = (int)NV_TELA_H; }
  else if (gfx_hdr_output && !forca720) { intW = telaW; intH = telaH; }
  else { intW = 1280; intH = 720; }
  st = alvoCriar(&intFbo, &intTex, intW, intH);
  if (st != GL_FRAMEBUFFER_COMPLETE) {
    printf("[gpu-nivel] alvo interno %dx%d incompleto (0x%x)%s\n", intW, intH, (unsigned)st,
           ": segue na superficie inteira");
    intFalhou = 1;
    // Target failure must not override the person's effects choice.
    return 0;
  }
  printf("[gpu-nivel] ampliar=%s upscale=%s %dx%d -> %dx%d\n",
         ampliarApp ? "app" : "tv", upscaleAlgoNome(),
         intW, intH, telaW, telaH);
  fflush(stdout);
  return 1;
}

#ifdef NV_ALFA_RETO
void gpun_alfa_reler(void) {
  const char *e = getenv("NUVIO_ALFA_RETO");
  char buf[2] = "";
  int webos = nv_webos_major(), menor = nv_webos_minor(), chave = alfareto_chave(e), ativa;
  if (chave < 0) {
    FILE *f = fopen(NV_ALFA_RETO_ARQ, "r");
    if (f) { buf[fread(buf, 1, 1, f)] = 0; fclose(f); chave = alfareto_chave(buf); }
  }
  ativa = alfareto_regra(webos, menor, chave);
  if (ativa == retoAtiva && chave == retoChave) return;
  retoAtiva = ativa; retoChave = chave;
  printf("[alfa] correcao do alfa em dobro: %s (webOS %d.%d, chave %s, gpu %s)\n", ativa ? "ligada" : "desligada",
         webos, menor, chave < 0 ? "automatica" : chave ? "1" : "0", renderer);
  fflush(stdout);
}
int  gpun_alfa_ligada(void) { return retoAtiva; }
void gpun_alfa_video(int ativo) { retoVideo = ativo; }

static int retoPreparar(void) {
  GLenum st;
  if (retoFalhou) return 0;
  if (retoFbo) return 1;
  st = gfx_reto_preparar() ? alvoCriar(&retoFbo, &retoTex, telaW, telaH) : 0;
  if (st != GL_FRAMEBUFFER_COMPLETE) {
    printf("[alfa] alvo %dx%d indisponivel (0x%x): segue sem a correcao\n", telaW, telaH, (unsigned)st);
    retoFalhou = 1;
    return 0;
  }
  glBindTexture(GL_TEXTURE_2D, retoTex);   // 1:1: le o texel, sem filtro
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glBindTexture(GL_TEXTURE_2D, 0);
  gfx_tex_esquecer(0);
  return 1;
}

// O quadro vai ao alvo do tamanho da janela? O furo do quadro anterior conta: o trailer que ja
// parou ainda se apaga por ele, e sem video o plano e preto, que a TV escurece do mesmo jeito.
static void retoComecar(void) {
  retoLigado = 0;
  // Filme sem nada por cima no quadro anterior: direto na janela. Se algo aparecer, so o primeiro
  // quadro sai sem a divisao. Copiar a janela para salva-lo atrasava a abertura dos controles na C9.
  if (!retoAtiva || retoNuAnt || !(retoVideo || retoFuroAnt) || !retoPreparar()) return;
  glBindFramebuffer(GL_FRAMEBUFFER, retoFbo);
  glViewport(0, 0, telaW, telaH);
  retoLigado = 1;
}

// O passe 1:1 para a janela, com a cor dividida pelo alfa. So sem alvo interno.
static void retoTerminar(int furo) {
  GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
  float asp = gfx_tex_aspect_atual, op = gfx_opacidade_grupo;
  // player_ui_frame conta os desenhos para saber se ha interface sobre o filme: este nao e um.
  int nr = gfx_n_rect, no = gfx_n_outros;
  if (!retoLigado) {
    // O furo abriu sem aviso, ja na janela: uma copia salva ESTE quadro, e o proximo usa o alvo.
    if (!retoAtiva || !furo || !retoPreparar()) return;
    glBindTexture(GL_TEXTURE_2D, retoTex);
    glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, telaW, telaH);
    gfx_tex_esquecer(0);
  }
  retoLigado = 0;
  glDisable(GL_SCISSOR_TEST);
  glDisable(GL_BLEND);
  glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
  gfx_tex_aspect_atual = 0.0f;
  gfx_opacidade_grupo = 1.0f;
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  glViewport(0, 0, telaW, telaH);
  glClearColor(0, 0, 0, 0);   // a janela vai ser coberta inteira: a GPU nao precisa reler nada dela
  glClear(GL_COLOR_BUFFER_BIT);
  gfx_reto_usar(GFX_RETO_TEXEL);
  gfx_rect(tela, retoTex, GFX_COPIA, 0, 0.0f, 1.0f, 0.0f, 1, 1, 1, 1);
  gfx_reto_usar(GFX_RETO_NAO);
  // Solta a textura: no quadro seguinte ela volta a ser alvo (ver gpun_quadro_fim).
  glBindTexture(GL_TEXTURE_2D, 0);
  gfx_tex_esquecer(0);
  gfx_tex_aspect_atual = asp;
  gfx_opacidade_grupo = op;
  gfx_n_rect = nr; gfx_n_outros = no;
  glEnable(GL_BLEND);
}

void gpun_alfa_captura(unsigned char *px, unsigned long n) {
  if (!gfx_reto_feito) return;
  for (; n--; px += 4) for (int c = 0; c < 3; c++) px[c] = (unsigned char)((px[c] * px[3] + 127) / 255);
}
#endif

void gpun_quadro_inicio(void) {
  intLigado = 0;
#ifdef NV_ALFA_RETO
  retoLigado = 0;
  // As duas condicoes abaixo, ao contrario: sem alvo interno neste quadro.
  if ((forca720 && telaW <= 1280 && telaH <= 720) || (!forca720 && !alvo1080) || !intPreparar()) { retoComecar(); return; }
#endif
  // A granted 720p drawable is already scaled by the platform compositor.
  if (!gfx_hdr_output && forca720 && telaW <= 1280 && telaH <= 720) return;
  if ((!gfx_hdr_output && !forca720 && !alvo1080) || !intPreparar()) return;
  glBindFramebuffer(GL_FRAMEBUFFER, intFbo);
  glViewport(0, 0, intW, intH);
  gfx_tamanho_alvo(intW, intH);
  intLigado = 1;
  // O glClear de main.c vem logo depois e ja diz a GPU que nada do quadro
  // anterior precisa ser lido neste alvo.
}

void gpun_quadro_fim(void) {
  int opt = gpun_opt_b2();
  int usaDesc = descarte != NULL
#ifndef NV_TPK
                && opt
#endif
                ;
#ifdef NV_ALFA_RETO
  int furo = gfx_furos_abertos, nu = gfx_furo_marca && gfx_furo_marca == 1 + gfx_n_rect + gfx_n_outros;
  gfx_furos_abertos = gfx_furo_marca = 0;
  int dispensa = nu || retoNuAnt;
  retoFuroAnt = furo; retoNuAnt = nu;
  gfx_reto_feito = 0;
  if (!intLigado) retoTerminar(furo && !dispensa);
#endif
  if (intLigado) {
    GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
    float asp = gfx_tex_aspect_atual, op = gfx_opacidade_grupo;
    int rcas = !gfx_hdr_output && upRcas();
    intLigado = 0;
    if (rcas && !rcasFbo && alvoCriar(&rcasFbo, &rcasTex, telaW, telaH) != GL_FRAMEBUFFER_COMPLETE) {
      printf("[gpu-nivel] alvo RCAS %dx%d incompleto: sem nitidez\n", telaW, telaH);
      rcasFalhou = 1; rcas = 0;
    }
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_BLEND);   // copia RGB E alpha exatos (o furo do video)
    gfx_tex_aspect_atual = 0.0f;
    gfx_opacidade_grupo = 1.0f;
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    if (opt && rcas) {
      // B2: conclui o passe de ampliacao no alvo RCAS antes de ligar FBO 0,
      // evitando ligar/descartar a janela duas vezes no mesmo quadro.
      glBindFramebuffer(GL_FRAMEBUFFER, rcasFbo);
      glViewport(0, 0, telaW, telaH);
      gfx_tamanho_alvo(telaW, telaH);
      if (usaDesc) gpun_descartar_cor(0);
      else { glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT); }
    } else {
      glBindFramebuffer(GL_FRAMEBUFFER, 0);
      glViewport(0, 0, telaW, telaH);
      gfx_tamanho_alvo(telaW, telaH);
      // A janela inteira vai ser coberta pela ampliacao, opaca: nada dela
      // precisa ser lido. Sem descarte, um clear diz o mesmo a GPU.
      if (usaDesc) gpun_descartar_cor(1);
      else { glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT); }
      if (rcas) glBindFramebuffer(GL_FRAMEBUFFER, rcasFbo);
    }
#ifdef NV_ALFA_RETO
    // So no ultimo passe: a nitidez tambem soma vizinhos, e isso se faz na cor multiplicada.
    if (retoAtiva && furo && !rcas) gfx_reto_usar(GFX_RETO_PASSE);
#endif
    if (gfx_hdr_output)
      gfx_rect(tela, intTex, GFX_HDR_OUTPUT, (float)gfx_hdr_output, 0, 0, 0, 1, 1, 1, 1);
    else switch (upEtapa()) {
      case UP_SGSR:
        gfx_rect(tela, intTex, GFX_COPIA, 0, (float)intW, (float)intH, 0.0f, 1, 1, 1, 1);
        break;
      case UP_NITIDA:
        gfx_rect(tela, intTex, GFX_COPIA_NITIDA, (float)telaW / intW,
                 1.0f / intW, 1.0f / intH, 0.0f, 1, 1, 1, 1);
        break;
      case UP_EASU:
        gfx_rect(tela, intTex, GFX_COPIA_EASU, 0, (float)intW, (float)intH, 0.0f, 1, 1, 1, 1);
        break;
      case UP_LANCZOS:
        gfx_rect(tela, intTex, GFX_COPIA_LANCZOS, 0, (float)intW, (float)intH, 0.0f, 1, 1, 1, 1);
        break;
      default:
        gfx_rect(tela, intTex, GFX_COPIA, 0, 0.0f, 1.0f, 0.0f, 1, 1, 1, 1);
    }
    if (rcas) {
      glBindFramebuffer(GL_FRAMEBUFFER, 0);
      if (opt) {
        if (usaDesc) gpun_descartar_cor(1);
        else { glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT); }
      }
#ifdef NV_ALFA_RETO
      if (retoAtiva && furo) gfx_reto_usar(GFX_RETO_PASSE);
#endif
      gfx_rect(tela, rcasTex, GFX_RCAS, upNitidez / 4.0f,
               1.0f / telaW, 1.0f / telaH, 0.0f, 1, 1, 1, 1);
    }
#ifdef NV_ALFA_RETO
    gfx_reto_usar(GFX_RETO_NAO);
#endif
    // Solta a textura do alvo: no quadro seguinte ela volta a ser o alvo de
    // desenho, e ficar ligada para leitura ao mesmo tempo e o laco de
    // realimentacao que o GLES deixa indefinido.
    glBindTexture(GL_TEXTURE_2D, 0);
    gfx_tex_esquecer(0);
    gfx_tex_aspect_atual = asp;
    gfx_opacidade_grupo = op;
    glEnable(GL_BLEND);
  }
  // Profundidade/stencil da janela nao sao lidos por ninguem depois do swap.
  if (usaDesc && profStencil) {
    GLint fb = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &fb);
    if (fb == 0) {
      static const GLenum ps[2] = { NV_GL_DEPTH, NV_GL_STENCIL };
      descarte(GL_FRAMEBUFFER, 2, ps);
      gpun_n_descartes++;
    }
  }
}

#ifdef NV_GPUN_TESTE
// tests/gpunivel.sh: a regra do adaptativo sem TV nem GL.
void gpun_teste_reiniciar(void) {
  nivel = 0; adaptativo = 1; decidido = 0; origem = "teste";
  reiniciarMedida();
  forca720 = prefFixa = 0;
  aplicar(0, "teste");
}
int gpun_teste_decidido(void) { return decidido; }
const char *gpun_teste_upscale(int sw, int sh, int iw, int ih, int app) {
  telaW = sw; telaH = sh; intW = iw; intH = ih; ampliarApp = app;
  return upscaleAlgoNome();
}
#endif

int gpun_janela_elegivel(double *fps, double pior, int cena, int cheia) {
  if (medidaTransiente) cheia = 0;
  if (medidaN) {
    if (medidaRuim > (medidaMs + medidaRuim) * 0.2 || medidaN < 10) cheia = 0;
    if (medidaMs > 0) *fps = medidaN * 1000.0 / medidaMs;
  } else if (medidaRuim > 0) cheia = 0;
  return cena && cheia && *fps > 0 && pior <= 1000.0;
}

void gpun_relatar(double fps, double pior, double periodo, int cena, int cheia) {
  double alvo = periodo > 0 ? 1000.0 / periodo : 60.0;
  int automaticos = ajustes_efeitos_automaticos();
#ifdef NV_TPK
  if (mkvfix_estado() == MKVFIX_SONDANDO) {
    printf("[gpu-nivel] report ignored: mkvfix probe active (fps=%.1f)\n", fps);
    return;
  }
#endif
  int limpa = gpun_janela_elegivel(&fps, pior, cena, cheia);
  medidaTransiente = 0;
  medidaMs = medidaRuim = 0; medidaN = 0;
  if (!adaptativo || nivel > GPUN_NIVEL_AUTO_MAX) return;
  if (alvo > 60.0) alvo = 60.0;
  if (provaResolucao) { // The pending 4K verdict goes first: it is less visible.
    relatoCena = cena;
    relatosLentos = relatosRapidos = relatosValidos = 0;
    return;
  }
  if (cena != relatoCena) {
    if (testePasso) {
      efeitos &= ~(1u << (testePasso - 1)); degrau = testeAntes;
      printf("[gpu-escada] step %d -> %d fps %.1f/%.1f, reverted, scene changed\n",
             testeAntes, testePasso, testeFps, fps);
      testePasso = 0; aplicarEscada();
    }
    relatoCena = cena;
    relatosLentos = relatosRapidos = relatosValidos = 0;
    return; // Discard the first window after a scene/player transition.
  }
  if (!limpa) {
    relatosLentos = relatosRapidos = 0;
    if (testePasso) {
      efeitos &= ~(1u << (testePasso - 1)); degrau = testeAntes;
      testePasso = testeGanhos = 0; aplicarEscada();
    }
    if (pior > 1000.0)
      printf("[gpu-nivel] report ignored: fps=%.1f worst=%.1fms (stall)\n", fps, pior);
    return;
  }
  if (testePasso) {
    int passo = testePasso;
    int ganho = fps >= testeFps * 1.10 && fps >= testeFps + 3.0;
    if (ganho && ++testeGanhos < 3) return;
    testeGanhos = 0;
    if (!ganho) {
      efeitos &= ~(1u << (passo - 1)); semGanho |= 1u << (passo - 1);
      degrau = testeAntes; aplicarEscada();
    } else if (passo == 2) { foscoVetado = 1; vetoArranques = 0; gravar(); }
    else if (passo == 4) { vidroVetado = 1; vidroArranques = 0; gravar(); }
    printf("[gpu-escada] step %d -> %d fps %.1f/%.1f, %s, %s\n",
           testeAntes, passo, testeFps, fps, ganho ? "kept" : "reverted",
           ganho ? "gain >=10% and >=3 fps" : "no gain this boot");
    testePasso = 0; relatosLentos = relatosRapidos = 0;
    return;
  }
  relatosValidos++;
  // 55/58 FPS on 60 Hz; preserve healthy 50 Hz panels (45/48 FPS).
  relatosLentos = fps < alvo - 5.0 ? relatosLentos + 1 : 0;
  relatosRapidos = fps >= alvo - 2.0 ? relatosRapidos + 1 : 0;
  if (recuperacaoEspera > 0) recuperacaoEspera--;
  int proximo = degrau;
  if (relatosLentos >= 3) {
    // Visit every rung, including forced/vetoed effects, in separate windows.
    // A disabled effect never makes the next effect an immediate jump.
    if (degrau < 4) proximo = degrau + 1;
    if (proximo != degrau && relatoTentativa >= 0) {
      // Exponential backoff (100 -> 200 -> 400 -> 800 -> 1600 eligible reports).
      recuperacaoEspera = recuperacaoBase;
      if (recuperacaoBase < 1600) recuperacaoBase *= 2;
      relatoTentativa = -1;
    }
  } else if (relatosRapidos >= 10 && !degrau) {
    relatoTentativa = -1; // Recovery held: a later slowdown is not its failure.
    recuperacaoBase = 100;
  } else if (relatosRapidos >= 10 && degrau > 0 && !recuperacaoEspera) {
    relatoTentativa = degrau;
    proximo--;
    while (proximo > 0 && (!gpun_efeito_ativo(proximo) || !(automaticos & (1 << (proximo - 1))) ||
                          (proximo == 2 && foscoVetado) || (proximo == 4 && vidroVetado))) proximo--;
  }
  if (proximo != degrau) {
    if (proximo > degrau) {
      unsigned bit = 1u << (proximo - 1);
      int tierBPronto = gpun_fosco_vetado() || !(automaticos & 2u) || (semGanho & 2u);
      if ((automaticos & bit) && !(semGanho & bit) &&
          !(proximo == 2 && foscoVetado) && !(proximo == 4 && (vidroVetado || !tierBPronto))) {
        testeAntes = degrau; testePasso = proximo; testeFps = fps;
        testeGanhos = 0;
        efeitos |= bit;
      }
    } else {
      efeitos &= ~(1u << (degrau - 1));
      printf("[gpu-escada] step %d -> %d fps %.1f/%.1f, kept, recovery trial\n",
             degrau, proximo, fps, fps);
    }
    degrau = proximo;
    proximo = degrau >= 4 ? 2 : degrau >= 3 ? 1 : 0;
    printf("[gpu-nivel] live decision: level %d -> %d fps=%.1f target=%.1f slow=%d fast=%d step=%d\n",
           nivel, proximo, fps, alvo, relatosLentos, relatosRapidos, degrau);
    aplicarEscada();
    relatosLentos = relatosRapidos = 0;
    decidido = 1; bloqueado = 0;
    fpsNivel[nivel] = fps;
    gravar();
  } else if (relatosValidos == 3) {
    printf("[gpu-nivel] live validation: level=%d fps=%.1f target=%.1f reports=%d\n",
           nivel, fps, alvo, relatosValidos);
  }
}

void gpun_medir(double dtms, double espera, double cpu, int cena, int cheia) {
  (void)espera;
  if (gfx_link_ocorreu()) { medidaTransiente = 1; return; }
  if (!cena || !cheia) { medidaTransiente = 1; return; }
  if (dtms <= 0) return;
  // Reject decode/upload, event/list work and isolated scroll-start stalls.
  if (cpu > 8.0 || dtms > 100.0) medidaRuim += dtms;
  else { medidaMs += dtms; medidaN++; }
}
