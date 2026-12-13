// Teste GLES2 1920x1080 da otimizacao A1 (Login: fundo em uma passada opaca).
// Verifica, em pt e sem credenciais:
//   - Chave runtime NUVIO_OPT_OFF (a1, all, a2) e /tmp/nuvio-opt-off
//   - A1 OFF vs A1 ON com diff maximo <= 1 LSB em RGBA8:
//       * entrada animada (dinamico) e assentado nos 4 modos de boot
//         (sem boot, reduzido, normal VEU_CHEIO, normal VEU_COMPACTO + VEU_PARADO)
//       * vidro ON e vidro OFF (solido)
//       * login_fundo_spec_desenhar (Comecar/Perfis)
//   - Reuso multi-quadro sem rebake (gfx_snap_geracao constante, 0 GFX_VINHETA)
//   - Troca de arte (login_soltar + login_recursos) e teardown/recriacao do FBO
#include "fluxo00_shot_common.h"
#include "ajustes.h"
#include "anim.h"
#include "boot.h"
#include "dados.h"
#include "idioma.h"
#include "layout.h"
#include "login.h"
#include "logoapp.h"
#include "nv_tokens.h"
#include "sessao.h"
#include <math.h>
#include <sys/stat.h>
#include <unistd.h>

extern void ajustes_teste_tema(int tema, int vidro);

#define URL_EXEMPLO "https://example.test/tv?code=0123456789abcdef0123456789abcdef"
#define PAGINA_EXEMPLO "example.test/pair"
#define CAM_OPT_OFF "/tmp/nuvio-opt-off"

static Fluxo00Shot shot;
static const char *dirDados;
static const char *dirCap;
static Uint32 relogio = 1000;

Uint32 __wrap_SDL_GetTicks(void) { return relogio; }

static void definirModo(int red, int vidro) {
  char buf[512];
  snprintf(buf, sizeof buf,
           "idioma 0\nperformanceAutoVersaoLocal 1\nanimacoes %d\nescalaTextoVersaoLocal 1\nescalaTextoLocal 2\n"
           "vidroLocal %d\nvidroFoscoLocal 1\nperfilFundoLocal 1\npsContinuarLocal 0\npsTamanhoLocal 1\n",
           red ? 1 : 0, vidro ? 0 : 1);
  assert(dados_gravar("ajustes.txt", buf));
  ajustes_dir(dirDados);
  ajustes_teste_tema(-1, vidro ? 1 : 0);
  anim_politica_reduzida = red ? 1 : 0;
  assert(ajustes_animacoes_reduzidas() == (red ? 1 : 0));
  assert(ajustes_vidro() == (vidro ? 1 : 0));
}

static LoginTeste estadoLoginBase(void) {
  LoginTeste t = {0};
  t.nuvem = 1;
  t.estado = SES_AGUARDANDO;
  t.url = URL_EXEMPLO;
  t.codigo = "1234-5678";
  t.pagina = PAGINA_EXEMPLO;
  t.erro = "";
  t.erroEmail = "";
  return t;
}

static void passoLogin(float dt) {
  relogio += (Uint32)(dt * 1000.0f + 0.5f);
  login_atualizar(dt, relogio);
}

static void drenarTexturas(void) {
  for (int i = 0; i < 40; i++) {
    int pend = 0;
    tex_bombear(16);
    tex_estatisticas(NULL, &pend, NULL, NULL, NULL);
    if (!pend) break;
    SDL_Delay(2);
  }
}

static void lerQuadroRgba(unsigned char *dst) {
  glBindFramebuffer(GL_FRAMEBUFFER, shot.fbo);
  glReadPixels(0, 0, SHOT_W, SHOT_H, GL_RGBA, GL_UNSIGNED_BYTE, dst);
  assert(glGetError() == GL_NO_ERROR);
}

static void salvarRgbaPng(const unsigned char *px, const char *caminho) {
  const size_t passo = SHOT_W * 4u;
  SDL_Surface *sup = SDL_CreateRGBSurfaceWithFormat(0, SHOT_W, SHOT_H, 32, SDL_PIXELFORMAT_RGBA32);
  assert(sup);
  for (int y = 0; y < SHOT_H; y++) {
    const unsigned char *src = px + (size_t)(SHOT_H - 1 - y) * passo;
    unsigned char *dst = (unsigned char *)sup->pixels + (size_t)y * (size_t)sup->pitch;
    memcpy(dst, src, passo);
    for (int x = 0; x < SHOT_W; x++) dst[x * 4 + 3] = 255;
  }
  assert(IMG_SavePNG(sup, caminho) == 0);
  SDL_FreeSurface(sup);
}

typedef struct {
  int maxDiff;
  size_t diffPx;
  double mae;
} DiffStats;

static DiffStats compararQuadros(const unsigned char *a, const unsigned char *b, unsigned char *deltaOut) {
  DiffStats st = {0};
  unsigned long long soma = 0;
  const size_t n = (size_t)SHOT_W * (size_t)SHOT_H;
  for (size_t i = 0; i < n; i++) {
    int dr = abs((int)a[i * 4 + 0] - (int)b[i * 4 + 0]);
    int dg = abs((int)a[i * 4 + 1] - (int)b[i * 4 + 1]);
    int db = abs((int)a[i * 4 + 2] - (int)b[i * 4 + 2]);
    int mx = dr > dg ? dr : dg;
    if (db > mx) mx = db;
    if (mx > st.maxDiff) st.maxDiff = mx;
    if (mx > 0) st.diffPx++;
    soma += (unsigned long long)(dr + dg + db);
    if (deltaOut) {
      int vr = dr * 64;
      int vg = dg * 64;
      int vb = db * 64;
      deltaOut[i * 4 + 0] = (unsigned char)(vr > 255 ? 255 : vr);
      deltaOut[i * 4 + 1] = (unsigned char)(vg > 255 ? 255 : vg);
      deltaOut[i * 4 + 2] = (unsigned char)(vb > 255 ? 255 : vb);
      deltaOut[i * 4 + 3] = 255;
    }
  }
  st.mae = (double)soma / (double)(n * 3u);
  return st;
}

static void renderLogin(const char *optOff, unsigned char *buf,
                        double *fillOut, double *fillMistOut, double *fillCorOut,
                        double *fillVinOut, double *fillSnapOut, int *nRectOut) {
  if (optOff) setenv("NUVIO_OPT_OFF", optOff, 1);
  else unsetenv("NUVIO_OPT_OFF");
  fluxo00_shot_quadro(shot, relogio);
  login_desenhar(relogio);
  drenarTexturas();
  if (fillOut) *fillOut = gfx_fill;
  if (fillMistOut) *fillMistOut = gfx_fill_gpu_mist;
  if (fillCorOut) *fillCorOut = gfx_fill_modo[GFX_COR];
  if (fillVinOut) *fillVinOut = gfx_fill_modo[GFX_VINHETA];
  if (fillSnapOut) *fillSnapOut = gfx_fill_modo[GFX_SNAP];
  if (nRectOut) *nRectOut = gfx_n_rect;
  if (buf) lerQuadroRgba(buf);
}

static void aquecerLogin(void) {
  for (int tentativa = 0; tentativa < 16; tentativa++) {
    int pendentesAntes = txt_pendentes;
    renderLogin("a1", NULL, NULL, NULL, NULL, NULL, NULL, NULL);
    if (txt_pendentes == pendentesAntes) return;
  }
  assert(0 && "texto do login ainda pendente");
}

static void salvarTrio(const char *tag, const unsigned char *offBuf,
                       const unsigned char *onBuf, const unsigned char *deltaBuf) {
  if (!dirCap || !dirCap[0]) return;
  char cam[1024];
  snprintf(cam, sizeof cam, "%s/%s-off.png", dirCap, tag);
  salvarRgbaPng(offBuf, cam);
  snprintf(cam, sizeof cam, "%s/%s-on.png", dirCap, tag);
  salvarRgbaPng(onBuf, cam);
  snprintf(cam, sizeof cam, "%s/%s-delta64x.png", dirCap, tag);
  salvarRgbaPng(deltaBuf, cam);
}

static void verificarPar(const char *nome, const char *capTag,
                         unsigned char *offBuf, unsigned char *onBuf, unsigned char *deltaBuf,
                         int esperaSnapReuso) {
  double fillOff = 0, mistOff = 0, corOff = 0, vinOff = 0, snapOff = 0;
  double fillOn1 = 0, mistOn1 = 0, corOn1 = 0, vinOn1 = 0, snapOn1 = 0;
  double fillOn2 = 0, mistOn2 = 0, corOn2 = 0, vinOn2 = 0, snapOn2 = 0;
  int rectOff = 0, rectOn2 = 0;

  /* Aquecimento inicial de texturas (logo/fontes) antes da comparacao */
  aquecerLogin();
  renderLogin("a1", offBuf, &fillOff, &mistOff, &corOff, &vinOff, &snapOff, &rectOff);

  unsigned gerAntes = gfx_snap_geracao();
  renderLogin(NULL, onBuf, &fillOn1, &mistOn1, &corOn1, &vinOn1, &snapOn1, NULL);
  unsigned gerApos1 = gfx_snap_geracao();
  DiffStats d1 = compararQuadros(offBuf, onBuf, deltaBuf);

  printf("[A1] %-28s bake: maxDiff=%d diffPx=%zu mae=%.5f ger=%u->%u\n",
         nome, d1.maxDiff, d1.diffPx, d1.mae, gerAntes, gerApos1);
  assert(d1.maxDiff <= 1);

  /* Multiplos quadros estaticos seguintes */
  for (int i = 0; i < 4; i++) {
    renderLogin(NULL, i == 3 ? onBuf : NULL,
                &fillOn2, &mistOn2, &corOn2, &vinOn2, &snapOn2, &rectOn2);
  }
  unsigned gerApos5 = gfx_snap_geracao();
  DiffStats d2 = compararQuadros(offBuf, onBuf, deltaBuf);

  printf("[A1] %-28s reuse: maxDiff=%d diffPx=%zu fill=%.2f->%.2f mist=%.2f->%.2f cor=%.2f->%.2f vin=%.2f->%.2f rect=%d->%d ger=%u->%u\n",
         nome, d2.maxDiff, d2.diffPx, fillOff, fillOn2, mistOff, mistOn2,
         corOff, corOn2, vinOff, vinOn2, rectOff, rectOn2, gerApos1, gerApos5);
  assert(d2.maxDiff <= 1);

  if (esperaSnapReuso) {
    assert(gerApos1 == gerAntes + 1);
    assert(gerApos5 == gerApos1);
    assert(vinOff >= 0.99);
    assert(vinOn2 == 0.0);
    assert(snapOn2 >= 0.99 && snapOn2 <= 1.15);
    assert(fillOn2 < fillOff - 1.5);
    assert(mistOn2 < mistOff - 1.5);
  }
  if (capTag) salvarTrio(capTag, offBuf, onBuf, deltaBuf);
}

static void testarCauda(int trocaEm, unsigned char *offBuf, unsigned char *onBuf) {
  const size_t bytes = (size_t)SHOT_W * SHOT_H * 4;
  Uint32 inicio = relogio;
  FILE *referencia = tmpfile();
  assert(referencia);
  for (int ligado = 0; ligado <= 1; ligado++) {
    relogio = inicio;
    LoginTeste estado = estadoLoginBase();
    login_teste_estado(&estado);
    login_boot_iniciar();
    boot_teste_modo(0);
    login_iniciar();
    aquecerLogin();
    for (int quadro = 0; quadro < 50; quadro++) passoLogin(0.04f);
    BootFundoInfo info = {0};
    boot_fundo_info(&info);
    assert(info.estatico && info.compacto);
    unsigned recriacoes = 0;
    unsigned aposTroca = 0;
    int mudou = 0;
    for (int quadro = 0; quadro < (trocaEm ? 64 : 32); quadro++) {
      if (trocaEm && quadro == trocaEm) {
        estado.estado = SES_TROCANDO;
        login_teste_estado(&estado);
      }
      passoLogin(0.04f);
      unsigned antes = gfx_snap_geracao();
      renderLogin(ligado ? NULL : "a1", onBuf, NULL, NULL, NULL, NULL, NULL, NULL);
      if (!ligado) {
        assert(fwrite(onBuf, bytes, 1, referencia) == 1);
        continue;
      }
      assert(fread(offBuf, bytes, 1, referencia) == 1);
      LoginMotionTeste movimento;
      login_teste_motion(&movimento);
      if (trocaEm && quadro >= trocaEm && movimento.troca < 0.99f) mudou = 1;
      int rgb = compararQuadros(offBuf, onBuf, NULL).maxDiff;
      recriacoes += gfx_snap_geracao() != antes;
      if (trocaEm && quadro >= trocaEm) aposTroca += gfx_snap_geracao() != antes;
      int metade = login_teste_contador("snap-metade");
      printf("[C9] troca=%d cauda=%d fill=%.6f raster=%.6f mist=%.6f ger=%u->%u rgb=%d metade=%d snap=%.6f\n",
             trocaEm, quadro, gfx_fill, gfx_fill_gpu, gfx_fill_gpu_mist, antes, gfx_snap_geracao(), rgb,
             metade, gfx_fill_modo[GFX_SNAP]);
      assert(rgb <= 1);
      assert(gfx_fill <= 2.5 && gfx_fill_gpu <= 2.5);
      for (size_t canal = 3; canal < bytes; canal += 4) assert(offBuf[canal] == onBuf[canal]);
      if (!trocaEm || quadro < trocaEm) {
        assert(metade == (quadro == 18));
        if (quadro >= 22) assert(gfx_fill <= 1.5 && gfx_snap_geracao() == antes);
      } else if (quadro == trocaEm) {
        assert(!metade && gfx_snap_geracao() == antes);
        assert(login_teste_contador("snap-fundo") == 0);
      } else if (quadro == 63) {
        assert(!metade && gfx_snap_geracao() == antes && gfx_fill <= 1.5);
      }
    }
    if (ligado && !trocaEm) assert(recriacoes <= 4);
    if (ligado && trocaEm) assert(mudou && aposTroca <= 4 && recriacoes <= (trocaEm == 7 ? 6u : 7u));
    rewind(referencia);
  }
  fclose(referencia);
}

static void copiarArquivo(const char *src, const char *dst) {
  FILE *in = fopen(src, "rb");
  FILE *out = fopen(dst, "wb");
  assert(in && out);
  char buf[16384];
  size_t n;
  while ((n = fread(buf, 1, sizeof buf, in)) > 0) assert(fwrite(buf, 1, n, out) == n);
  fclose(in);
  fclose(out);
}

int main(int argc, char **argv) {
  setvbuf(stdout, NULL, _IOLBF, 0);
  dirDados = getenv("NUVIO_DADOS");
  assert(dirDados && dirDados[0]);
  dirCap = argc >= 2 ? argv[1] : NULL;
  unlink(CAM_OPT_OFF);
  unsetenv("NUVIO_OPT_OFF");

  dados_iniciar(dirDados);
  assert(dados_gravar("aparencia-20.txt", "1\n") && dados_gravar("perfilfundo-20.txt", "1\n"));
  definirModo(0, 1);

  shot = fluxo00_shot_iniciar("fluxo00-a1-fundo-opaco");
  assert(gfx_snap_iniciar(SHOT_W, SHOT_H));
  gfx_definir_efeitos_minimos(0);

  char pastaArte[4096];
  assert(realpath("deploy/app/art", pastaArte));
  (void)fluxo00_shot_png;
  gfx_icones_dir(pastaArte);
  logoapp_iniciar(pastaArte);
  login_recursos(pastaArte);
  assert(ajustes_idioma() == 0 && !strcmp(i18n("Entrar na sua conta"), "Entrar na sua conta"));

  const size_t nBytes = (size_t)SHOT_W * (size_t)SHOT_H * 4u;
  unsigned char *offBuf = malloc(nBytes);
  unsigned char *onBuf = malloc(nBytes);
  unsigned char *deltaBuf = malloc(nBytes);
  unsigned char *antesTrocaBuf = malloc(nBytes);
  assert(offBuf && onBuf && deltaBuf && antesTrocaBuf);

  LoginTeste estado = estadoLoginBase();
  login_teste_estado(&estado);

  /* 1) MODO 1: SEM BOOT (arte estatica login-veus.jpg) - entrada animada + assentado (Vidro ON e OFF) */
  login_iniciar();
  for (int i = 0; i < 8; i++) passoLogin(1.0f / 60.0f); /* ~133 ms: cartao em entrada animada */
  {
    double fillOff = 0, fillOn = 0, corOff = 0, corOn = 0, vinOn = 0;
    aquecerLogin();
    renderLogin("a1", offBuf, &fillOff, NULL, &corOff, NULL, NULL, NULL);
    unsigned gerAntes = gfx_snap_geracao();
    renderLogin(NULL, onBuf, &fillOn, NULL, &corOn, &vinOn, NULL, NULL);
    unsigned gerDepois = gfx_snap_geracao();
    DiffStats d = compararQuadros(offBuf, onBuf, deltaBuf);
    printf("[A1] %-28s anim: maxDiff=%d cor=%.2f->%.2f vin=%.2f ger=%u->%u\n",
           "m1-sem-boot-entrada", d.maxDiff, corOff, corOn, vinOn, gerAntes, gerDepois);
    assert(d.maxDiff <= 1);
    assert(gerDepois == gerAntes);      /* nao congela durante entrada animada */
    assert(vinOn >= 0.99);              /* caminho dinamico preservado */
    assert(corOn <= corOff - 0.95);     /* Parte (1): base neutra pulada */
    salvarTrio("01-m1-sem-boot-entrada", offBuf, onBuf, deltaBuf);
  }

  for (int i = 0; i < 80; i++) passoLogin(1.0f / 60.0f); /* assentado */
  verificarPar("m1-sem-boot-vidro-on", "02-m1-sem-boot-vidro-on", offBuf, onBuf, deltaBuf, 1);
  memcpy(antesTrocaBuf, onBuf, nBytes);

  /* Testar chave runtime /tmp/nuvio-opt-off e NUVIO_OPT_OFF=all/a2 */
  {
    double vin = 0, cor = 0;
    FILE *f = fopen(CAM_OPT_OFF, "w");
    assert(f);
    fputs("a2, a1\n", f);
    fclose(f);
    renderLogin(NULL, onBuf, NULL, NULL, &cor, &vin, NULL, NULL);
    assert(vin >= 0.99);
    assert(cor >= 1.0);
    unlink(CAM_OPT_OFF);

    renderLogin("all", onBuf, NULL, NULL, &cor, &vin, NULL, NULL);
    assert(vin >= 0.99);
    assert(cor >= 1.0);

    renderLogin("a2", NULL, NULL, NULL, NULL, NULL, NULL, NULL); /* bake */
    renderLogin("a2", onBuf, NULL, NULL, &cor, &vin, NULL, NULL); /* reuse */
    assert(vin == 0.0);
    puts("[A1] runtime-toggle               PASS (NUVIO_OPT_OFF + /tmp/nuvio-opt-off)");
  }

  /* Vidro OFF (solido) no Modo 1 */
  definirModo(0, 0);
  verificarPar("m1-sem-boot-solido", "03-m1-sem-boot-solido", offBuf, onBuf, deltaBuf, 1);
  definirModo(0, 1);

  /* login_fundo_spec_desenhar (Comecar/Perfis) */
  {
    double vinOff = 0, vinOn = 0, corOff = 0, corOn = 0, snapOn = 0;
    setenv("NUVIO_OPT_OFF", "a1", 1);
    fluxo00_shot_quadro(shot, relogio);
    login_fundo_spec_desenhar(1.0f);
    corOff = gfx_fill_modo[GFX_COR];
    vinOff = gfx_fill_modo[GFX_VINHETA];
    lerQuadroRgba(offBuf);

    unsetenv("NUVIO_OPT_OFF");
    unsigned gerAntes = gfx_snap_geracao();
    fluxo00_shot_quadro(shot, relogio);
    login_fundo_spec_desenhar(1.0f);
    unsigned gerApos1 = gfx_snap_geracao();
    fluxo00_shot_quadro(shot, relogio);
    login_fundo_spec_desenhar(1.0f);
    unsigned gerApos2 = gfx_snap_geracao();
    corOn = gfx_fill_modo[GFX_COR];
    vinOn = gfx_fill_modo[GFX_VINHETA];
    snapOn = gfx_fill_modo[GFX_SNAP];
    lerQuadroRgba(onBuf);
    DiffStats d = compararQuadros(offBuf, onBuf, deltaBuf);
    printf("[A1] %-28s maxDiff=%d cor=%.2f->%.2f vin=%.2f->%.2f snap=%.2f ger=%u->%u->%u\n",
           "fundo-spec-comecar", d.maxDiff, corOff, corOn, vinOff, vinOn, snapOn, gerAntes, gerApos1, gerApos2);
    assert(d.maxDiff <= 1);
    assert(gerApos1 == gerAntes + 1 && gerApos2 == gerApos1);
    assert(corOn == 0.0 && vinOn == 0.0 && snapOn >= 0.99 && snapOn <= 1.01);
  }

  /* Teardown / recriacao do snapshot FBO */
  {
    renderLogin(NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
    unsigned gerAntes = gfx_snap_geracao();
    gfx_snap_encerrar();
    assert(gfx_snap_geracao() > gerAntes);
    assert(gfx_snap_iniciar(SHOT_W, SHOT_H));
    unsigned gerRecriado = gfx_snap_geracao();
    renderLogin(NULL, onBuf, NULL, NULL, NULL, NULL, NULL, NULL);
    assert(gfx_snap_geracao() == gerRecriado + 1);
    renderLogin("a1", offBuf, NULL, NULL, NULL, NULL, NULL, NULL);
    DiffStats d = compararQuadros(offBuf, onBuf, deltaBuf);
    printf("[A1] %-28s maxDiff=%d ger=%u->%u\n", "snap-teardown-recreate", d.maxDiff, gerAntes, gfx_snap_geracao());
    assert(d.maxDiff <= 1);
  }

  /* Troca de arte: substitui login-veus.jpg por login-fundo.jpg em diretorio temporario */
  {
    char altDir[1024], altMarcas[1080], srcAlt[1080], dstAlt[1120], srcLogo[1080], dstLogo[1120];
    snprintf(altDir, sizeof altDir, "%.900s/art-alt", dirDados);
    snprintf(altMarcas, sizeof altMarcas, "%s/marcas", altDir);
    mkdir(altDir, 0755);
    mkdir(altMarcas, 0755);
    snprintf(srcAlt, sizeof srcAlt, "%.900s/marcas/login-fundo.jpg", pastaArte);
    snprintf(dstAlt, sizeof dstAlt, "%s/login-veus.jpg", altMarcas);
    snprintf(srcLogo, sizeof srcLogo, "%.900s/marcas/login-logo.png", pastaArte);
    snprintf(dstLogo, sizeof dstLogo, "%s/login-logo.png", altMarcas);
    copiarArquivo(srcAlt, dstAlt);
    copiarArquivo(srcLogo, dstLogo);

    login_soltar();
    login_recursos(altDir);
    verificarPar("m1-troca-arte", "04-m1-troca-arte", offBuf, onBuf, deltaBuf, 1);
    DiffStats dTroca = compararQuadros(antesTrocaBuf, onBuf, NULL);
    printf("[A1] %-28s diffVsAnterior: maxDiff=%d diffPx=%zu\n", "m1-troca-arte-mudou", dTroca.maxDiff, dTroca.diffPx);
    assert(dTroca.maxDiff >= 10 && dTroca.diffPx > 100000);

    login_soltar();
    login_recursos(pastaArte);
    verificarPar("m1-troca-arte-volta", NULL, offBuf, onBuf, deltaBuf, 1);
  }

  /* 2) MODO 2: BOOT REDUZIDO */
  definirModo(1, 1);
  login_boot_iniciar();
  login_iniciar();
  passoLogin(0.05f); /* durante fade 120 ms */
  {
    double vinOn = 0;
    aquecerLogin();
    renderLogin("a1", offBuf, NULL, NULL, NULL, NULL, NULL, NULL);
    unsigned gerAntes = gfx_snap_geracao();
    renderLogin(NULL, onBuf, NULL, NULL, NULL, &vinOn, NULL, NULL);
    DiffStats d = compararQuadros(offBuf, onBuf, deltaBuf);
    printf("[A1] %-28s anim: maxDiff=%d vin=%.2f ger=%u->%u\n",
           "m2-boot-reduzido-fade", d.maxDiff, vinOn, gerAntes, gfx_snap_geracao());
    assert(d.maxDiff <= 1);
    assert(gfx_snap_geracao() == gerAntes);
    assert(vinOn >= 0.99);
  }
  for (int i = 0; i < 15; i++) passoLogin(1.0f / 60.0f); /* > 250 ms: assentado */
  verificarPar("m2-boot-reduzido-assentado", "05-m2-boot-reduzido", offBuf, onBuf, deltaBuf, 1);

  /* 3) MODO 3: BOOT NORMAL VEU_CHEIO */
  definirModo(0, 1);
  login_boot_iniciar();
  boot_teste_modo(1); /* VEU_CHEIO */
  login_iniciar();
  for (int i = 0; i < 30; i++) passoLogin(1.0f / 60.0f); /* 500 ms: meio do boot */
  {
    aquecerLogin();
    renderLogin("a1", offBuf, NULL, NULL, NULL, NULL, NULL, NULL);
    unsigned gerAntes = gfx_snap_geracao();
    renderLogin(NULL, onBuf, NULL, NULL, NULL, NULL, NULL, NULL);
    DiffStats d = compararQuadros(offBuf, onBuf, deltaBuf);
    printf("[A1] %-28s mid: maxDiff=%d ger=%u->%u\n", "m3-boot-cheio-mid", d.maxDiff, gerAntes, gfx_snap_geracao());
    assert(d.maxDiff <= 1);
    assert(gfx_snap_geracao() == gerAntes);
    salvarTrio("06-m3-boot-cheio-mid", offBuf, onBuf, deltaBuf);
  }
  for (int i = 0; i < 120; i++) passoLogin(1.0f / 60.0f); /* +2s: assentado com deriva */
  {
    double corOff = 0, corOn = 0;
    aquecerLogin();
    renderLogin("a1", offBuf, NULL, NULL, &corOff, NULL, NULL, NULL);
    unsigned gerAntes = gfx_snap_geracao();
    renderLogin(NULL, onBuf, NULL, NULL, &corOn, NULL, NULL, NULL);
    DiffStats d = compararQuadros(offBuf, onBuf, deltaBuf);
    printf("[A1] %-28s settled: maxDiff=%d cor=%.2f->%.2f ger=%u->%u\n",
           "m3-boot-cheio-assentado", d.maxDiff, corOff, corOn, gerAntes, gfx_snap_geracao());
    assert(d.maxDiff <= 1);
    assert(gfx_snap_geracao() == gerAntes); /* deriva ativa: nao congela */
    assert(corOn <= corOff - 0.95);         /* Parte (1): base neutra pulada */
    salvarTrio("07-m3-boot-cheio-assentado", offBuf, onBuf, deltaBuf);
  }

  /* 4) MODO 4: BOOT NORMAL VEU_COMPACTO + degradacao para VEU_PARADO */
  definirModo(0, 1);
  login_boot_iniciar();
  boot_teste_modo(0); /* VEU_COMPACTO */
  login_iniciar();
  for (int i = 0; i < 30; i++) passoLogin(1.0f / 60.0f);
  {
    aquecerLogin();
    renderLogin("a1", offBuf, NULL, NULL, NULL, NULL, NULL, NULL);
    renderLogin(NULL, onBuf, NULL, NULL, NULL, NULL, NULL, NULL);
    DiffStats d = compararQuadros(offBuf, onBuf, deltaBuf);
    printf("[A1] %-28s mid: maxDiff=%d\n", "m4-boot-compacto-mid", d.maxDiff);
    assert(d.maxDiff <= 1);
  }
  for (int i = 0; i < 120; i++) passoLogin(1.0f / 60.0f);
  {
    double corOff = 0, corOn = 0;
    aquecerLogin();
    renderLogin("a1", offBuf, NULL, NULL, &corOff, NULL, NULL, NULL);
    renderLogin(NULL, onBuf, NULL, NULL, &corOn, NULL, NULL, NULL);
    DiffStats d = compararQuadros(offBuf, onBuf, deltaBuf);
    printf("[A1] %-28s settled: maxDiff=%d cor=%.2f->%.2f\n",
           "m4-boot-compacto-assentado", d.maxDiff, corOff, corOn);
    assert(d.maxDiff <= 1);
    assert(corOn <= corOff - 0.95);
    salvarTrio("08-m4-boot-compacto-assentado", offBuf, onBuf, deltaBuf);
    printf("[C9] vidro inicial fill=%.4f gpu=%.4f mist=%.4f rects=%d\n",
           gfx_fill, gfx_fill_gpu, gfx_fill_gpu_mist, gfx_n_rect);
    assert(gfx_fill <= 2.5 && gfx_fill_gpu <= 2.5);
    unsigned gerVidro = gfx_snap_geracao();
    for (int fase = 0; fase < 3; fase++) {
      passoLogin(1.0f / 60.0f);
      renderLogin("a1", offBuf, NULL, NULL, NULL, NULL, NULL, NULL);
      renderLogin(NULL, onBuf, NULL, NULL, NULL, NULL, NULL, NULL);
      DiffStats vidro = compararQuadros(offBuf, onBuf, deltaBuf);
      printf("[C9] vidro fase=%d fill=%.4f gpu=%.4f mist=%.4f rects=%d maxDiff=%d\n",
             fase, gfx_fill, gfx_fill_gpu, gfx_fill_gpu_mist, gfx_n_rect, vidro.maxDiff);
      fflush(stdout);
      assert(vidro.maxDiff <= 1);
      assert(gfx_snap_geracao() == gerVidro + 1 && gfx_fill_modo[GFX_MINI] > 0);
      assert(gfx_fill <= 2.5 && gfx_fill_gpu <= 2.5);
      assert(gfx_fill_gpu_mist < 1.5);
    }
    gfx_snap_comecar();
    gfx_snap_terminar();
    renderLogin(NULL, onBuf, NULL, NULL, NULL, NULL, NULL, NULL);
    assert(gfx_snap_geracao() == gerVidro + 3);
    assert(gfx_fill <= 2.5 && gfx_fill_gpu <= 2.5);
    assert(compararQuadros(offBuf, onBuf, deltaBuf).maxDiff <= 1);
    gerVidro = gfx_snap_geracao();
    renderLogin("a1,b3", offBuf, NULL, NULL, NULL, NULL, NULL, NULL);
    renderLogin("b3", onBuf, NULL, NULL, NULL, NULL, NULL, NULL);
    assert(gfx_snap_geracao() == gerVidro + 1);
    assert(compararQuadros(offBuf, onBuf, deltaBuf).maxDiff <= 1);
    renderLogin("b3", onBuf, NULL, NULL, NULL, NULL, NULL, NULL);
    assert(gfx_snap_geracao() == gerVidro + 1 && gfx_fill <= 2.5);
    assert(compararQuadros(offBuf, onBuf, deltaBuf).maxDiff <= 1);
    gfx_snap_comecar();
    gfx_snap_terminar();
    renderLogin("b3", onBuf, NULL, NULL, NULL, NULL, NULL, NULL);
    assert(gfx_snap_geracao() == gerVidro + 3);
    assert(compararQuadros(offBuf, onBuf, deltaBuf).maxDiff <= 1);
  }
  definirModo(0, 0);
  aquecerLogin();
  renderLogin("a1", offBuf, NULL, NULL, NULL, NULL, NULL, NULL);
  renderLogin(NULL, onBuf, NULL, NULL, NULL, NULL, NULL, NULL);
  DiffStats compacto = compararQuadros(offBuf, onBuf, deltaBuf);
  printf("[C9] login compacto fill=%.3f gpu=%.3f rects=%d maxDiff=%d mist=%.4f\n",
         gfx_fill, gfx_fill_gpu, gfx_n_rect, compacto.maxDiff, gfx_fill_gpu_mist);
  fflush(stdout);
  assert(compacto.maxDiff <= 1);
  assert(gfx_fill_gpu < 1.8 && gfx_fill_gpu_mist < 1.5);
  assert(gfx_fill_modo[GFX_MINI] > 0 && gfx_fill <= 2.5);
  definirModo(0, 1);
  /* Degrada VEU_COMPACTO -> VEU_PARADO por pressao de dt > 1/30s por >= 1s */
  for (int i = 0; i < 30; i++) passoLogin(0.04f);
  {
    float t = 0, fr = 0, fa = 0;
    int q = -1;
    boot_teste_estado(&t, &fr, &fa, &q);
    printf("[A1] %-28s qualidade=%d (esperado 2=VEU_PARADO)\n", "m4-degradacao", q);
    assert(q == 2);
  }
  verificarPar("m4-boot-veu-parado", "09-m4-boot-veu-parado", offBuf, onBuf, deltaBuf, 1);

  testarCauda(0, offBuf, onBuf);
  testarCauda(19, offBuf, onBuf);
  testarCauda(7, offBuf, onBuf);

  free(antesTrocaBuf);
  free(deltaBuf);
  free(onBuf);
  free(offBuf);
  unlink(CAM_OPT_OFF);
  unsetenv("NUVIO_OPT_OFF");
  login_soltar();
  gfx_snap_encerrar();
  fluxo00_shot_fechar(shot);
  SDL_Quit();
  puts("fluxo00_a1_fundo_opaco: ok");
  return 0;
}
