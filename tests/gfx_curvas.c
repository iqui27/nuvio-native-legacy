/* GLES2 sem janela. Liga os programas do app, mede as curvas em RGBA8
   e desenha os dois anéis. Não é uma captura da interface nem mede FPS. */
#include <EGL/egl.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "gfx.h"
#undef glTexImage2D /* textura da sonda, fora dos contadores do app */
#include "gfx_curvas.inc"

enum { N = 1024, L = 256 };
static GLuint aneis[2];
#define TOTAL(a) (sizeof(a) / sizeof((a)[0]))
#define EXIGIR(c) do { if (!(c)) { \
  fprintf(stderr, "FAIL %d: %s (EGL 0x%x, GL 0x%x)\n", __LINE__, #c, \
          (unsigned)eglGetError(), (unsigned)glGetError()); exit(2); } } while (0)

static EGLDisplay abrir(const char *via) {
  if (!strcmp(via, "egl")) return eglGetDisplay(EGL_DEFAULT_DISPLAY);
  /* EGL_ANGLE_platform_angle, mesmo par de motores da sonda óptica. */
  EXIGIR(!strcmp(via, "gl") || !strcmp(via, "metal"));
  typedef EGLDisplay (*Obter)(EGLenum, void *, const EGLint *);
  Obter obter = (Obter)eglGetProcAddress("eglGetPlatformDisplayEXT");
  EXIGIR(obter);
  const EGLint op[] = {0x3203, !strcmp(via, "metal") ? 0x3489 : 0x320D, EGL_NONE};
  return obter(0x3202, NULL, op);
}

static GLuint compilar(GLenum tipo, const char *fonte) {
  GLuint id = glCreateShader(tipo);
  glShaderSource(id, 1, &fonte, NULL);
  glCompileShader(id);
  GLint ok;
  glGetShaderiv(id, GL_COMPILE_STATUS, &ok);
  if (!ok) {
    char log[4096] = {0};
    glGetShaderInfoLog(id, sizeof log, NULL, log);
    fprintf(stderr, "shader 0x%x: %s\n", tipo, log);
    exit(2);
  }
  return id;
}

static GLuint ligar(GLuint vs, const char *fonte) {
  GLuint fs = compilar(GL_FRAGMENT_SHADER, fonte);
  GLuint p = glCreateProgram();
  glAttachShader(p, vs);
  glAttachShader(p, fs);
  glBindAttribLocation(p, 0, "aPos");
  glLinkProgram(p);
  glDeleteShader(fs);
  GLint ok;
  glGetProgramiv(p, GL_LINK_STATUS, &ok);
  if (!ok) {
    char log[4096] = {0};
    glGetProgramInfoLog(p, sizeof log, NULL, log);
    fprintf(stderr, "link: %s\n", log);
    exit(2);
  }
  return p;
}

static void modo(GLuint vs, int m, const char *defs, int recuo) {
  char *fonte = fonte_modo(m, defs);
  EXIGIR(fonte);
  /* No host com highp, testar também a compilação do caminho sem ele.
     Renomear a guarda no texto temporário evita #undef de macro reservada.
     Não converte a GPU do host em uma implementação de precisão reduzida. */
  if (recuo) {
    char *p = fonte;
    while ((p = strstr(p, "GL_FRAGMENT_PRECISION_HIGH"))) memcpy(p, "NV", 2);
  }
  GLuint p = ligar(vs, fonte);
  if (!recuo && (m == GFX_ANEL || m == GFX_ANEL_GRAD))
    aneis[m == GFX_ANEL_GRAD] = p;
  else
    glDeleteProgram(p);
}

static void programas(int recuo) {
  static const int modos[] = {
    GFX_CARD, GFX_CARD_HERO, GFX_VEU, GFX_FUNDO, GFX_VEU_TOPO, GFX_PLAY,
    GFX_ANEL, GFX_OLHO, GFX_FONTES, GFX_ANEL_GRAD, GFX_VITRINE,
    GFX_VITRINE_DIN, GFX_CRISTAL_F07, GFX_BANNER
  };
  GLuint vs = compilar(GL_VERTEX_SHADER, VS);
  int n = 0;
  for (size_t i = 0; i < TOTAL(modos); i++) {
    modo(vs, modos[i], "", recuo);
    n++;
  }
  for (int v = 0; v < PV_N; v++) {
    if (PV[v].modo != GFX_CARD && PV[v].modo != GFX_VITRINE_DIN) continue;
    modo(vs, PV[v].modo, PV[v].defs, recuo);
    n++;
  }
  glDeleteShader(vs);
  EXIGIR(glGetError() == GL_NO_ERROR);
  printf("programas=%d caminho=%s\n", n, recuo ? "recuo simulado" : "nativo");
}

static void medir(GLint alta) {
  /* R mantém a precisão escolhida. G passa pelo float comum, como a máscara
     antes do produto pelo alfa. B e A controlam a leitura do alvo. */
  const char *qual = alta ? "highp" : "mediump";
  char v[256], f[640];
  snprintf(v, sizeof v,
           "attribute vec2 aPos; varying %s float t;"
           "void main(){gl_Position=vec4(aPos,0.,1.); t=aPos.x*.75+.5;}", qual);
  snprintf(f, sizeof f,
           "precision mediump float;\n#define HP %s\n"
           "varying HP float t; uniform HP vec2 ab; uniform float arco;"
           "void main(){HP float x=mix(ab.x,ab.y,t);"
           "HP float y=arco>0.5?smoothstep(0.0,0.003,ab.y-x):"
           "(1.0-smoothstep(ab.x,ab.y,x));"
           "float mascara=y;gl_FragColor=vec4(y,mascara,0.,1.);}", qual);
  GLuint vs = compilar(GL_VERTEX_SHADER, v);
  GLuint prog = ligar(vs, f);
  glDeleteShader(vs);
  glUseProgram(prog);
  GLint ab = glGetUniformLocation(prog, "ab"), arco = glGetUniformLocation(prog, "arco");
  EXIGIR(ab >= 0 && arco >= 0);
  int inversoes[2] = {0}, pico[2] = {0}, diferentes[2] = {0};
  GLubyte pixels[N][4];
  for (size_t k = 0; k < TOTAL(faixas); k++) {
    const double *par = faixas[k];
    glUniform2f(ab, (float)par[0], (float)par[1]);
    glUniform1f(arco, (float)par[2]);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    glReadPixels(0, 0, N, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    EXIGIR(glGetError() == GL_NO_ERROR);
    for (int i = 0; i < N; i++) {
      double t = fmin(1.0, fmax(0.0, (i + .5) * 1.5 / N - .25));
      int ref = (int)lround(255.0 * (1.0 - t * t * (3.0 - 2.0 * t)));
      EXIGIR(pixels[i][2] == 0 && pixels[i][3] == 255);
      for (int canal = 0; canal < 2; canal++) {
        int y = pixels[i][canal], erro = abs(y - ref);
        if ((i == 0 || i == N - 1) && y != ref) {
          fprintf(stderr, "extremo %.6g..%.6g i=%d canal=%d y=%d ref=%d\n",
                  par[0], par[1], i, canal, y, ref);
          exit(1);
        }
        if (i && y > pixels[i-1][canal]) inversoes[canal]++;
        if (erro > pico[canal]) pico[canal] = erro;
        if (erro) diferentes[canal]++;
      }
    }
  }
  for (int canal = 0; canal < 2; canal++)
    printf("%s %s n=%zu diferentes=%d pico=%d inversoes=%d\n", qual,
           canal ? "mascara" : "curva", TOTAL(faixas)*N, diferentes[canal],
           pico[canal], inversoes[canal]);
  EXIGIR(!inversoes[0] && !inversoes[1] && pico[0] <= 1 && pico[1] <= 1);
  glUseProgram(0);
  glDeleteProgram(prog);
}

/* gfx_arco, a seleção do degradê, o blend e os shaders vêm de gfx.c.
   Este substituto de gfx_rect só envia os uniformes na escala 1:1. Não
   exercita os caches, filtros de tema ou o compositor de vídeo da TV. */
static const float acento[] = {0.25f, 0.50f, 0.75f};
static int gradiente, desenhos;
static float tempo;
float gfx_desliza_atual;

void gfx_rect(GfxRect r, GLuint tex, GfxModo modo, float foco, float parx, float pary,
              float raio, float cr, float cg, float cb, float ca) {
  EXIGIR(!tex && modo == GFX_ANEL && foco == 0.0f);
  modo = modo_anel(modo, gradiente, acento, cr, cg, cb);
  EXIGIR(modo == (gradiente ? GFX_ANEL_GRAD : GFX_ANEL));
  GLuint p = aneis[gradiente];
  EXIGIR(p);
  glUseProgram(p);
#define U(nome) glGetUniformLocation(p, nome)
  glUniform4f(U("uRect"), r.x, r.y, r.w, r.h);
  glUniform2f(U("uTela"), L, L);
  glUniform4f(U("uSub"), 0, 0, 1, 1);
  glUniform4f(U("uGiro"), 1, 0, 0, 0);
  glUniform1f(U("uMargem"), 1);
  glUniform1f(U("uAlt"), r.h);
  glUniform1f(U("uAspect"), r.w / r.h);
  glUniform1f(U("uRaio"), raio);
  glUniform2f(U("uPar"), parx, pary);
  glUniform1f(U("uDesliza"), gfx_desliza_atual);
  glUniform4f(U("uCor"), cr, cg, cb, ca);
  if (gradiente) {
    glUniform3f(U("uGrad0"), 1, 0, 0);
    glUniform3f(U("uGrad1"), 0, 1, 0);
    glUniform3f(U("uGrad2"), 0, 0, 1);
    glUniform1f(U("uTempo"), tempo);
  }
#undef U
  glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
  desenhos++;
}

typedef struct { float ini, frac, esp, alfa, tempo; int opaco; } Caso;
static const Caso casos[] = {
  /* fração não positiva não emite quad */
  {0, -0.25f, 8, 1, 0, 0}, {0, 0, 8, 1, 0, 0},
  {0, 0.25f, 8, 1, 0, 0}, {0.25f, 0.5f, 2, 0.375f, 0, 0},
  /* mesmo arco a partir de dois inícios equivalentes, atravessando o topo */
  {0.9375f, 0.125f, 8, 0.625f, 1.75f, 0}, {-0.0625f, 0.125f, 8, 0.625f, 1.75f, 0},
  /* rampas de entrada e saída sobrepostas */
  {0.998f, 0.003f, 8, 1, 0, 0}, {0.998f, 0.005f, 8, 0.75f, 1.75f, 0},
  /* os três últimos são anéis cheios, inclusive no limite exato */
  {0.25f, 0.998f, 2, 0.625f, 0, 0}, {0.25f, 0.999f, 2, 0.625f, 0, 0},
  {0.25f, 1, 2, 0.625f, 0, 0}, {0.25f, 1.01f, 2, 0.625f, 1.75f, 0},
  /* em fundo opaco, o centro e os pixels semitransparentes não abrem furos */
  {0.9375f, 0.125f, 8, 0.625f, 1.75f, 1}, {0, 1, 8, 0.375f, 0, 1}
};

static double sat(double x) { return fmin(1.0, fmax(0.0, x)); }
static double rampa(double x) {
  double t = sat(x / 0.003);
  return t * t * (3.0 - 2.0 * t);
}

static double cobertura(const Caso *c, double x, double y, double d) {
  if (c->frac <= 0) return 0;
  double m = sat(0.5 - d) * sat(0.5 + d + c->esp);
  if (m <= 0.002) return 0;
  if (c->frac < 0.999f) {
    double t = atan2(x, -y) / (2.0 * acos(-1.0)) - c->ini;
    t -= floor(t);
    m *= rampa(t) * (1.0 - rampa(t - (c->frac - 0.003)));
  }
  return m <= 0.002 ? 0 : c->alfa * m;
}

static void medir_aneis(void) {
  static GLubyte pixels[2][L][L][4];
  int picoA = 0, picoRGB = 0, divergencias = 0, furos = 0, emitidos = 0;
  const GfxRect r = {8, 8, L - 16, L - 16};
  glViewport(0, 0, L, L);
  configurar_anel();
  for (size_t k = 0; k < TOTAL(casos); k++) {
    const Caso *c = casos + k;
    tempo = c->tempo;
    for (gradiente = 0; gradiente < 2; gradiente++) {
      desenhos = 0;
      glClearColor(0, 0, 0, c->opaco);
      glClear(GL_COLOR_BUFFER_BIT);
      gfx_arco(r, c->esp, c->ini, c->frac, acento[0], acento[1], acento[2], c->alfa);
      EXIGIR(desenhos == (c->frac > 0) && gfx_desliza_atual == 0.0f);
      emitidos += desenhos;
      glReadPixels(0, 0, L, L, GL_RGBA, GL_UNSIGNED_BYTE, pixels[gradiente]);
      EXIGIR(glGetError() == GL_NO_ERROR);
    }
    int ea = 0, ec = 0, pintados = 0;
    double co = cos(tempo * 0.9), si = sin(tempo * 0.9);
    for (int j = 0; j < L; j++) for (int i = 0; i < L; i++) {
      /* glReadPixels parte de baixo. Para o app, +Y aponta para baixo. */
      double x = i + 0.5 - L/2, y = L/2 - (j + 0.5), h = hypot(x, y);
      double a = cobertura(c, x, y, h - r.h/2);
      int alfa = c->opaco ? 255 : (int)lround(a * 255);
      /* Projeção sobre a direção da luz, independente do atan no GLSL. */
      double z = (x * co + y * si) / h;
      double grad[3] = {fmax(-z, 0), 1.0 - fabs(z), fmax(z, 0)};
      if (pixels[0][j][i][3] != pixels[1][j][i][3]) divergencias++;
      if (pixels[0][j][i][2]) pintados++;
      for (int m = 0; m < 2; m++) {
        const GLubyte *p = pixels[m][j][i];
        if (c->opaco && p[3] != 255) furos++;
        int erro = abs(p[3] - alfa);
        if (erro > ea) ea = erro;
        for (int v = 0; v < 3; v++) {
          int ref = (int)lround(255 * a * (m ? grad[v] : acento[v]));
          erro = abs(p[v] - ref);
          if (erro > ec) ec = erro;
        }
      }
    }
    EXIGIR((pintados > 0) == (c->frac > 0));
    if (ea > picoA) picoA = ea;
    if (ec > picoRGB) picoRGB = ec;
    if (ea > 2 || ec > 2)
      fprintf(stderr, "arco %zu ini=%g frac=%g picoA=%d picoRGB=%d\n", k, c->ini, c->frac, ea, ec);
  }
  printf("aneis casos=%zu quads=%d pixels=%zu picoA=%d picoRGB=%d alfa_diferente=%d furos=%d\n",
         TOTAL(casos), emitidos, 2 * TOTAL(casos) * L * L, picoA, picoRGB, divergencias, furos);
  EXIGIR(!divergencias && !furos && picoA <= 2 && picoRGB <= 2);
  glUseProgram(0);
  for (int i = 0; i < 2; i++) glDeleteProgram(aneis[i]);
}

static void passagem(void) {
  printf("GPU %s | %s | %s\n", glGetString(GL_RENDERER), glGetString(GL_VERSION),
         glGetString(GL_SHADING_LANGUAGE_VERSION));
  GLint intervalo[2], media, alta;
  glGetShaderPrecisionFormat(GL_FRAGMENT_SHADER, GL_MEDIUM_FLOAT, intervalo, &media);
  glGetShaderPrecisionFormat(GL_FRAGMENT_SHADER, GL_HIGH_FLOAT, intervalo, &alta);
  EXIGIR(media > 0 && glGetError() == GL_NO_ERROR);
  printf("declarado mediump=%d highp=%d\n", media, alta);
  programas(0);
  if (alta) programas(1);
  GLuint tex, fb, vbo;
  glGenTextures(1, &tex);
  glBindTexture(GL_TEXTURE_2D, tex);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, N, L, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fb);
  glBindFramebuffer(GL_FRAMEBUFFER, fb);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
  EXIGIR(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
  const GLenum campos[] = {GL_RED_BITS, GL_GREEN_BITS, GL_BLUE_BITS, GL_ALPHA_BITS, GL_SAMPLES};
  for (size_t i = 0; i < TOTAL(campos); i++) {
    GLint bits;
    glGetIntegerv(campos[i], &bits);
    EXIGIR(bits == (campos[i] == GL_SAMPLES ? 0 : 8));
  }
  glDisable(GL_DITHER);
  glDisable(GL_BLEND);
  glViewport(0, 0, N, 1);
  const GLfloat quad[] = {-1,-1, 1,-1, -1,1, 1,1};
  glGenBuffers(1, &vbo);
  glBindBuffer(GL_ARRAY_BUFFER, vbo);
  glBufferData(GL_ARRAY_BUFFER, sizeof quad, quad, GL_STATIC_DRAW);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, 0);
  medir(alta);
  medir_aneis();
  glDeleteBuffers(1, &vbo);
  glDeleteFramebuffers(1, &fb);
  glDeleteTextures(1, &tex);
  EXIGIR(glGetError() == GL_NO_ERROR);
}

int main(int argc, char **argv) {
  EGLDisplay d = abrir(argc > 1 ? argv[1] : "egl");
  EXIGIR(d != EGL_NO_DISPLAY && eglInitialize(d, NULL, NULL));
  EXIGIR(eglBindAPI(EGL_OPENGL_ES_API));
  const EGLint op[] = {EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_RENDERABLE_TYPE,
                       EGL_OPENGL_ES2_BIT, EGL_NONE};
  EGLConfig cfg;
  EGLint n;
  EXIGIR(eglChooseConfig(d, op, &cfg, 1, &n) && n == 1);
  const EGLint pb[] = {EGL_WIDTH, 1, EGL_HEIGHT, 1, EGL_NONE};
  EGLSurface s = eglCreatePbufferSurface(d, cfg, pb);
  EXIGIR(s != EGL_NO_SURFACE);
  for (int rodada = 0; rodada < 2; rodada++) {
    const EGLint opctx[] = {EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE};
    EGLContext c = eglCreateContext(d, cfg, EGL_NO_CONTEXT, opctx);
    EXIGIR(c != EGL_NO_CONTEXT && eglMakeCurrent(d, s, s, c));
    passagem();
    EXIGIR(eglMakeCurrent(d, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT));
    EXIGIR(eglDestroyContext(d, c));
  }
  EXIGIR(eglDestroySurface(d, s) && eglTerminate(d));
  puts("PASS gfx_curvas GLES2 em dois contextos");
  return 0;
}
