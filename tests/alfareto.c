// A CORRECAO DO ALFA EM DOBRO DA LG (src/alfareto.h, gpunivel.c, gfx.c), no GL de verdade e pelo
// mesmo caminho do laco de main.c. A tela da TV e simulada: ela multiplica a cor pelo alfa de novo.
//   alfareto <pasta com os.json por versao>
// gpunivel.c e compilado com glCheckFramebufferStatus, glTexImage2D e glCopyTexSubImage2D trocados
// pelos t_ daqui: assim o teste nega o alvo e conta quantas vezes ele e criado e copiado.
#undef NDEBUG
#include "ajustes.h"
#include "gfx.h"
#include "gpunivel.h"
#include "layout.h"
#include "tex_cache.h"
#include "text.h"
#include "webosver.h"
#include "gl_compat.h"
#undef glTexImage2D
#include <SDL2/SDL.h>
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

enum { W = 1920, H = 1080, N = W * H };
typedef unsigned char Foto[N * 4];
static Foto antes, depois, meioA, meioD;
static int negar, criados, copias;
GLenum t_estado(GLenum alvo) { return negar ? 0x8CD6 : glCheckFramebufferStatus(alvo); }
void t_imagem(GLenum a, GLint n, GLint i, GLsizei w, GLsizei h, GLint b, GLenum f, GLenum t, const void *p) { criados++; glTexImage2D(a, n, i, w, h, b, f, t, p); }
void t_copia(GLenum a, GLint n, GLint x, GLint y, GLint sx, GLint sy, GLsizei w, GLsizei h) { copias++; glCopyTexSubImage2D(a, n, x, y, sx, sy, w, h); }

static void ler(unsigned char *p) { glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, p); }
static int ligado(void) { GLint f = 0; glGetIntegerv(GL_FRAMEBUFFER_BINDING, &f); return f; }
// O que a TV mostra de um canal, por cima de um video de valor v.
static double tela(int c, int a, double v) { return a / 255.0 * c + (1 - a / 255.0) * v; }
static double certo(int c, int a, double v) { return c + (1 - a / 255.0) * v; }

enum { C_SEM_FURO, C_CHEIO, C_CANTOS, C_PARCIAL, C_DISSOLVE, C_NU };
static void cena(int qual) {
  GfxRect t = { 0, 0, NV_TELA_W, NV_TELA_H }, p = { 560, 150, 800, 620 };
  for (int i = 0; i < 6; i++) gfx_cor((GfxRect){ 320.0f * i, 0, 320, 1080 }, 0, .15f * i, .6f - .1f * i, .3f, 1);
  if (qual == C_CHEIO || qual == C_NU) gfx_furo(t);
  if (qual == C_CANTOS) gfx_furo_raio((GfxRect){ 300, 100, 1300, 800 }, .04f);
  if (qual == C_PARCIAL) gfx_furo_alfa((GfxRect){ 300, 100, 1300, 800 }, .6f);
  if (qual == C_DISSOLVE) gfx_dissolver_tela(.35f);
  if (qual == C_NU) return;
  gfx_veu_css((GfxRect){ 0, 0, NV_TELA_W, 420 }, 1, 0, 1, .75f);
  gfx_veu_css((GfxRect){ 0, 560, NV_TELA_W, 520 }, 0, 0, 1, .85f);
  gfx_vidro_elevacao(p, 1, .5f);
  gfx_vidro_material(p, gfx_raio_px(p, 36), GFX_VIDRO_DENS_MODAL, 1);
  gfx_vidro_borda(p, gfx_raio_px(p, 36), 1);
  for (int i = 0; i < 7; i++) {
    GfxRect l = { 592, 244.0f + 72.0f * i, 736, 64 };
    gfx_cor(l, gfx_raio_px(l, 18), 1, 1, 1, i == 2 ? .30f : .09f);
    txt_desenhar_alpha(txt_linha(TXT_ILHA_NOME, "Legenda 1080p · gjpqy 0123", 255, 255, 255, 255), 616, l.y + 12, i & 1 ? .62f : 1);
  }
  gfx_cor((GfxRect){ 100, 200, 300, 200 }, 0, 1, 1, 1, .5f);
  gfx_cor((GfxRect){ 100, 440, 300, 200 }, 0, 0, 0, 0, .5f);
  gfx_cor((GfxRect){ 1500, 200, 300, 200 }, .2f, .9f, .2f, .1f, 1);
}
// Um quadro na ordem de main.c. `meio`: o que o desenho leria antes do ultimo passe.
static int meioFbo, algo, nitidez;
static void quadro(int video, int qual, unsigned char *meio, unsigned char *fim) {
  txt_novo_quadro(); tex_novo_quadro(); gfx_novo_quadro(); gfx_sem_recorte();
  gfx_ambiente_preparar();
  gpun_alfa_video(video);
  gpun_quadro_inicio();
  meioFbo = ligado();
  glClearColor(NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B, 1); glClear(GL_COLOR_BUFFER_BIT);
  gfx_ambiente(1);
  cena(qual);
  gfx_ambiente_descarregar();
  if (meio) ler(meio);
  gpun_ampliacao(algo, nitidez);
  gpun_quadro_fim();
  assert(ligado() == 0 && glGetError() == GL_NO_ERROR);
  if (fim) ler(fim);
}
static void chave(int v) {
  char t[2] = { (char)('0' + v), 0 };
  if (v < 0) unsetenv("NUVIO_ALFA_RETO"); else setenv("NUVIO_ALFA_RETO", t, 1);
  gpun_alfa_reler();
}
// As letras e o vidro assentam nos primeiros quadros: espera tres iguais.
static void assentar(int qual, unsigned char *meio, unsigned char *fim) {
  static Foto outro;
  int iguais = 0;
  for (int i = 0; i < 120 && iguais < 3; i++) {
    quadro(1, qual, meio, i & 1 ? outro : fim);
    iguais = i && !memcmp(outro, fim, sizeof outro) ? iguais + 1 : 0;
    SDL_Delay(4);
  }
  assert(iguais == 3);
}
// `a` = quadro sem correcao, `b` = com ela. Folga em passos de 8 bits, na tela.
static double conferir(const char *nome, const unsigned char *a, const unsigned char *b, double folga) {
  double pior = 0, hoje = 0;
  long mudou = 0, acima = 0;
  for (long i = 0; i < N; i++, a += 4, b += 4) {
    assert(a[3] == b[3]);
    for (int c = 0; c < 3; c++) {
      int alvo = a[c] > a[3] ? a[3] : a[c];   // filtro com sobra: o passe para no alfa
      acima += a[c] > a[3];
      if (!a[3]) assert(!b[c]);
      // Opaco nao muda. Preto puro tambem nao (ampliado, um resto de cor abaixo de 1/255 pode virar
      // mais que 0 depois da divisao; na tela ele e multiplicado de novo e some: `pior` confere).
      // No ampliado, um alfa de 254,6 grava 255 e a cor ainda sobe ate 1 passo.
      if (a[3] == 255) assert(abs(a[c] - b[c]) <= (folga > 1.01));
      if (!a[c] && folga <= 1.01) assert(!b[c]);
      pior = fmax(pior, fabs(tela(b[c], a[3], 128) - certo(alvo, a[3], 128)));
      hoje = fmax(hoje, fabs(tela(a[c], a[3], 128) - certo(a[c], a[3], 128)));
      mudou += a[c] != b[c];
    }
  }
  printf("  %-28s erro na tela: hoje %.1f, corrigido %.2f | canais mudados %ld, acima do alfa %ld\n", nome, hoje, pior, mudou, acima);
  assert(pior <= folga && mudou > 1000 && hoje > 20);
  return pior;
}
static void estado(GLint *e) {
  static const GLenum um[] = { GL_TEXTURE_BINDING_2D, GL_ACTIVE_TEXTURE, GL_ARRAY_BUFFER_BINDING, GL_FRAMEBUFFER_BINDING,
    GL_BLEND_SRC_RGB, GL_BLEND_DST_RGB, GL_BLEND_SRC_ALPHA, GL_BLEND_DST_ALPHA, GL_BLEND_EQUATION_RGB, GL_BLEND_EQUATION_ALPHA };
  memset(e, 0, 32 * sizeof *e);
  for (size_t i = 0; i < sizeof um / sizeof *um; i++) glGetIntegerv(um[i], e + i);
  glGetIntegerv(GL_VIEWPORT, e + 12);
  glGetIntegerv(GL_COLOR_WRITEMASK, e + 16);
  e[20] = glIsEnabled(GL_BLEND); e[21] = glIsEnabled(GL_SCISSOR_TEST); e[22] = glIsEnabled(GL_DEPTH_TEST);
  glGetVertexAttribiv(0, GL_VERTEX_ATTRIB_ARRAY_ENABLED, e + 23);
  glGetVertexAttribiv(0, GL_VERTEX_ATTRIB_ARRAY_SIZE, e + 24);
  glGetVertexAttribiv(0, GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING, e + 25);
}
// Janela e textura tem ordens de canal diferentes, e a mistura do Mesa arredonda um ou outro pixel
// para o lado: ate 20 canais em 8 milhoes, de 1 passo, nao sao diferenca.
static int difere(const char *o_que, const unsigned char *a, const unsigned char *b) {
  long n = 0; int pior = 0;
  for (long i = 0; i < N * 4L; i++) { int d = abs(a[i] - b[i]); n += d != 0; if (d > pior) pior = d; }
  if (n) printf("  %s: %ld canais diferentes, pior %d\n", o_que, n, pior);
  return n > 20 || pior > 1;
}
static const unsigned char *px(const unsigned char *f, int x, int y) { return f + ((H - 1 - y) * W + x) * 4; }

static void regra(const char *pasta) {
  static const struct { const char *arq; int liga; } V[] = {
    { "4.10.2", 1 }, { "4.0.1", 0 }, { "4.9.7", 0 }, { "4.1.0", 0 }, { "4.100.0", 0 }, { "3.9.0", 0 }, { "5.3.0", 0 }, { "6.2.0", 0 }, { "10.1.0", 0 }, { "nenhum", 0 } };
  for (size_t i = 0; i < sizeof V / sizeof *V; i++) {
    char c[600];
    snprintf(c, sizeof c, "%s/%s.json", pasta, V[i].arq);
    nv_webos_testar(c, "/nao-existe");
    chave(-1); assert(gpun_alfa_ligada() == V[i].liga);
    chave(1);  assert(gpun_alfa_ligada());
    chave(0);  assert(!gpun_alfa_ligada());
  }
  // A chave em arquivo, que e a que existe na TV.
  unsetenv("NUVIO_ALFA_RETO");
  for (int v = 0; v < 2; v++) {
    FILE *f = fopen(NV_ALFA_RETO_ARQ, "w");
    assert(f && fprintf(f, "%d\n", v) > 0 && !fclose(f));
    gpun_alfa_reler(); assert(gpun_alfa_ligada() == v);
  }
  assert(!unlink(NV_ALFA_RETO_ARQ));
  gpun_alfa_reler(); assert(!gpun_alfa_ligada());
  printf("regra por versao: ok\n");
}

int main(int argc, char **argv) {
  GLint ea[32], ed[32];
  char nome[80];
  setvbuf(stdout, NULL, _IOLBF, 0);
  assert(argc == 2 && SDL_Init(SDL_INIT_VIDEO) == 0);
#ifdef NV_LINUX_DESKTOP
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#endif
  SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8); SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8); SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);
  SDL_Window *w = SDL_CreateWindow("alfareto", 0, 0, W, H, SDL_WINDOW_OPENGL | SDL_WINDOW_BORDERLESS);
  assert(w && SDL_GL_CreateContext(w));
  GLint bits = 0; int dw, dh;
  glGetIntegerv(GL_ALPHA_BITS, &bits); SDL_GL_GetDrawableSize(w, &dw, &dh);
  assert(bits == 8 && dw == W && dh == H);
  glPixelStorei(GL_PACK_ALIGNMENT, 1);
  ajustes_dir(getenv("NUVIO_DADOS")); ajustes_iniciar();
  setenv("NUVIO_ALFA_RETO", "0", 1);
  gpun_iniciar(W, H); gfx_tamanho_alvo(W, H); glViewport(0, 0, W, H);
  assert(gfx_iniciar() && txt_iniciar("deploy/app", 1)); tex_iniciar(64);
  regra(argv[1]);

  // SEM VIDEO: nenhum alvo, nenhum passe, a mesma imagem byte a byte.
  chave(0); assentar(C_SEM_FURO, NULL, antes);
  chave(1); quadro(0, C_SEM_FURO, NULL, depois); quadro(0, C_SEM_FURO, NULL, depois);
  assert(!meioFbo && !criados && !copias && !gfx_reto_feito && !memcmp(antes, depois, sizeof antes));
  printf("sem video: identico, sem alvo e sem passe\n");

  // COM VIDEO, em resolucao cheia, com cada tipo de furo.
  static const char *const nomes[] = { "sem furo", "furo de tela cheia", "furo com cantos", "furo parcial", "dissolucao" };
  for (int q = C_CHEIO; q <= C_DISSOLVE; q++) {
    chave(0); assentar(q, meioA, antes); assert(!meioFbo);
    estado(ea);
    chave(1); quadro(1, q, NULL, NULL); quadro(1, q, meioD, depois);
    estado(ed);
    assert(!ed[0]);   // a textura do alvo sai da unidade: no quadro seguinte ela volta a ser desenhada
    for (int i = 1; i < 32; i++) if (ea[i] != ed[i]) { printf("estado %d: %d -> %d\n", i, ea[i], ed[i]); assert(0); }
    assert(meioFbo && gfx_reto_feito);
    // Quem le a tela no meio do quadro (vidro, cenas, miniaturas) ve a mesma imagem de antes.
    assert(!difere("fim sem correcao x meio sem correcao", antes, meioA));
    assert(!difere("meio sem correcao x meio com ela", meioA, meioD));
    conferir(nomes[q], meioD, depois, 1.01);
    if (q == C_CHEIO) {
      // O preto a 50% ja saia certo na C9 e nao pode mudar.
      for (int v = 0; v < 3; v++) {
        static const int fundo[3] = { 0, 128, 255 };
        const unsigned char *a = px(antes, 250, 540), *b = px(depois, 250, 540);
        assert(fabs(tela(a[0], a[3], fundo[v]) - certo(a[0], a[3], fundo[v])) < 1 && !memcmp(a, b, 4));
      }
    }
    // A captura de diagnostico desfaz a conta e volta a imagem de sempre (1 passo: a GPU arredonda).
    gpun_alfa_captura(depois, N);
    for (long i = 0; i < N * 4L; i++) assert(abs(depois[i] - (antes[i] > antes[i | 3] ? antes[i | 3] : antes[i])) <= 1);
  }
  assert(criados == 1 && !copias);   // um alvo so, criado uma vez, em todos os quadros
  printf("estado do GL, leituras no meio do quadro e captura: ok\n");

  // Branco a 50% puro sobre o video: 64 em vez de 128 e o defeito medido na C9.
  { static const int fundo[3] = { 0, 128, 255 };
    for (int liga = 0; liga < 2; liga++) {
      chave(liga);
      for (int i = 0; i < 2; i++) {
        gfx_novo_quadro(); gpun_alfa_video(1); gpun_quadro_inicio();
        glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT);
        gfx_furo((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H });
        gfx_cor((GfxRect){ 100, 100, 800, 800 }, 0, 1, 1, 1, .5f);
        gpun_quadro_fim();
      }
      ler(depois);
      printf("branco 50%% sobre 0/128/255, %s:", liga ? "corrigido" : "hoje");
      for (int v = 0; v < 3; v++) {
        const unsigned char *p = px(depois, 500, 500);
        double t = tela(p[0], p[3], fundo[v]), quer = (liga ? 127.5 : 63.75) + fundo[v] * .5;
        printf(" %.0f", t);
        assert(fabs(t - quer) < 1.6);
      }
      printf("\n");
    } }

  // ENTRADA E SAIDA: nenhum quadro errado. Com aviso (video_ativo), sem aviso (o furo abre antes),
  // e na saida (o video ja acabou e o trailer ainda se apaga pelo furo).
  chave(0); assentar(C_CHEIO, NULL, antes);
  static Foto liso; assentar(C_SEM_FURO, NULL, liso);
  static Foto reto; chave(1); assentar(C_CHEIO, NULL, reto);
  quadro(0, C_SEM_FURO, NULL, depois); assert(meioFbo && !difere("troca de quadro", depois, liso));
  quadro(0, C_SEM_FURO, NULL, depois); assert(!meioFbo && !gfx_reto_feito && !difere("troca de quadro", depois, liso));
  quadro(1, C_SEM_FURO, NULL, depois); assert(meioFbo && !difere("troca de quadro", depois, liso));
  quadro(0, C_SEM_FURO, NULL, NULL); quadro(0, C_SEM_FURO, NULL, NULL);
  copias = 0;
  quadro(0, C_CHEIO, NULL, depois); assert(!meioFbo && copias == 1 && !difere("troca de quadro", depois, reto));
  quadro(0, C_CHEIO, NULL, depois); assert(meioFbo && copias == 1 && !difere("troca de quadro", depois, reto));
  assert(criados == 1);
  // O filme sem nada por cima continua contado como quadro nu (player_ui_frame).
  quadro(1, C_NU, NULL, depois); assert(gfx_n_rect == 7 && gfx_n_outros == 1);
  // E dispensa o passe a partir do segundo quadro. Quando algo aparece, o primeiro quadro sai como
  // antes da correcao (sem copiar a tela) e o segundo ja sai certo.
  copias = 0;
  for (int i = 0; i < 3; i++) { quadro(1, C_NU, NULL, depois); assert(!meioFbo && !gfx_reto_feito && !copias); }
  for (long i = 0; i < N * 4L; i++) assert(!depois[i]);
  quadro(1, C_CHEIO, NULL, depois); assert(!meioFbo && !copias && !gfx_reto_feito);
  quadro(1, C_CHEIO, NULL, depois); assert(meioFbo && !copias && gfx_reto_feito && !difere("segue a interface", depois, reto));
  quadro(1, C_NU, NULL, depois); assert(meioFbo);
  for (long i = 0; i < N * 4L; i++) assert(!depois[i]);
  // Furo de tela inteira so em parte transparente nao e filme limpo: o passe continua.
  for (int i = 0; i < 3; i++) {
    gfx_novo_quadro(); gpun_alfa_video(1); gpun_quadro_inicio();
    glClearColor(.5f, .5f, .5f, 1); glClear(GL_COLOR_BUFFER_BIT);
    gfx_furo_alfa((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, .6f);
    gpun_quadro_fim(); assert(gfx_reto_feito == (i > 0));   // i = 0 vem logo depois do filme limpo
  }
  printf("filme limpo: sem passe; a interface sai certa no segundo quadro, sem copia\n");
  printf("entrada e saida: nenhum quadro diferente, um alvo so\n");

  // FALHA DE FBO: volta ao caminho de hoje, sem tentar de novo a cada quadro.
  chave(0); gpun_iniciar(W, H); assentar(C_CHEIO, NULL, antes);
  chave(1); negar = 1; criados = copias = 0;
  for (int i = 0; i < 3; i++) { quadro(1, C_CHEIO, NULL, depois); assert(!meioFbo && !gfx_reto_feito && !memcmp(antes, depois, sizeof antes)); }
  assert(criados == 1 && !copias);
  negar = 0;
  printf("falha de FBO: imagem de hoje, uma tentativa\n");

  // ALVO INTERNO DE 720p: a divisao entra no ultimo passe de cada ampliacao, sem outro alvo.
  for (int a = -1; a <= 5; a++) {
    static const char *const n[] = { "TV (bilinear)", "automatico (SGSR)", "SGSR", "SGSR + RCAS", "FSR 1 + RCAS", "Lanczos", "bilinear" };
    chave(0);
    gpun_iniciar_alvo(W, H, 1, 0);
    gpun_ampliar_app(a >= 0); algo = a < 0 ? 0 : a; nitidez = 3;
    for (int i = 0; i < 3; i++) quadro(1, C_CHEIO, NULL, NULL);
    assentar(C_CHEIO, NULL, antes);
    chave(1); criados = copias = 0;
    quadro(1, C_CHEIO, NULL, depois);
    assert(gfx_reto_feito && !criados && !copias);
    snprintf(nome, sizeof nome, "720p, %s", n[a + 1]);
    // Arredondam a cor de hoje, a dividida e o alfa de cada uma: 1,38 no pior caso medido.
    conferir(nome, antes, depois, 1.6);
    chave(0); assentar(C_SEM_FURO, NULL, antes);
    chave(1); quadro(1, C_SEM_FURO, NULL, depois);
    assert(!gfx_reto_feito && !memcmp(antes, depois, sizeof antes));
  }
  printf("alfareto: ok\n");
  return 0;
}
