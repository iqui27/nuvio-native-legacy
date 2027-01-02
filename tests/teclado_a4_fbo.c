#include "fluxo00_shot_common.h"
#include "layout.h"
#include "ajustes.h"
#include "dados.h"
#include "login.h"
#include "logoapp.h"
#include "perfis.h"
#include "perfisedit.h"
#include "perfilsel.h"
#include "sistexto.h"
#include "teclado.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern void perfis_teste_definir(const char *const *nomes, const int *pin, int quantos, int ativo_);

typedef struct {
  double fillGpu;
  double fillMist;
  int rects;
} QuadroStats;

static void carregarAjustes(int vidro) {
  ajustes_definir_vidro(vidro ? 1 : 0);
  assert(ajustes_idioma() == 0);
  assert(ajustes_vidro() == (vidro ? 1 : 0));
}

static void enviarTeclaLogin(SDL_Keycode codigo, Uint32 *agora) {
  SDL_Event ev = { .type = SDL_KEYDOWN };
  ev.key.keysym.sym = codigo;
  ev.key.keysym.scancode = SDL_GetScancodeFromKey(codigo);
  login_evento(&ev);
  *agora += 16;
  login_atualizar(0.016f, *agora);
}

static void avancarLogin(int quadros, Uint32 *agora) {
  for (int i = 0; i < quadros; i++) {
    *agora += 16;
    login_atualizar(0.016f, *agora);
  }
}

static void avancarPerfisedit(int quadros, Uint32 *agora) {
  for (int i = 0; i < quadros; i++) {
    *agora += 16;
    perfisedit_atualizar(0.016f, *agora);
  }
}

static void bombearTexturas(void) {
  for (int k = 0, pendente = 1; pendente && k < 120; k++) {
    SDL_Delay(2);
    tex_bombear(16);
    tex_estatisticas(NULL, &pendente, NULL, NULL, NULL);
  }
}

static QuadroStats renderizarCena(Fluxo00Shot shot, Uint32 agora, int cena,
                                  unsigned char *dst, const char *pngOut) {
  QuadroStats st = { 0 };
  int textoEstavel = 0;
  for (int passo = 0; passo < 120 && !textoEstavel; passo++) {
    int pendentesAntes = txt_pendentes;
    int rasterizadasAntes = txt_rasterizadas;
    fluxo00_shot_quadro(shot, agora);
    if (cena == 0) {
      login_desenhar(agora);
    } else if (cena == 1) {
      perfisedit_desenhar(agora);
    } else {
      gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f, 0.14f, 0.19f, 0.28f, 1.0f);
      gfx_cor((GfxRect){ 120, 80, 1680, 920 }, 0.02f, 0.25f, 0.16f, 0.22f, 1.0f);
      teclado_desenhar(agora);
    }
    if (passo == 0) bombearTexturas();
    textoEstavel = passo > 0 && txt_pendentes == pendentesAntes &&
                   txt_rasterizadas == rasterizadasAntes;
  }
  assert(textoEstavel && "texto da cena A4 nao estabilizou");
  st.fillGpu = gfx_fill_gpu;
  st.fillMist = gfx_fill_gpu_mist;
  st.rects = gfx_n_rect;
  glBindFramebuffer(GL_FRAMEBUFFER, shot.fbo);
  glReadPixels(0, 0, SHOT_W, SHOT_H, GL_RGBA, GL_UNSIGNED_BYTE, dst);
  assert(glGetError() == GL_NO_ERROR);
  if (pngOut) fluxo00_shot_png(shot, pngOut);
  return st;
}

static int compararRgb(const unsigned char *a, const unsigned char *b, int *diffPixels) {
  int maxDiff = 0, qtd = 0;
  const size_t n = (size_t)SHOT_W * (size_t)SHOT_H;
  for (size_t i = 0; i < n; i++) {
    int d0 = abs((int)a[i * 4 + 0] - (int)b[i * 4 + 0]);
    int d1 = abs((int)a[i * 4 + 1] - (int)b[i * 4 + 1]);
    int d2 = abs((int)a[i * 4 + 2] - (int)b[i * 4 + 2]);
    int dm = d0 > d1 ? (d0 > d2 ? d0 : d2) : (d1 > d2 ? d1 : d2);
    if (dm > 0) {
      if (qtd < 8) {
        int px = (int)(i % SHOT_W), py = SHOT_H - 1 - (int)(i / SHOT_W);
        fprintf(stderr, "  diff[%d] (%d,%d): off=(%d,%d,%d) on=(%d,%d,%d) dm=%d\n",
                qtd, px, py, a[i*4], a[i*4+1], a[i*4+2], b[i*4], b[i*4+1], b[i*4+2], dm);
      }
      qtd++;
      if (dm > maxDiff) maxDiff = dm;
    }
  }
  if (diffPixels) *diffPixels = qtd;
  return maxDiff;
}

static void checarChaveRuntime(void) {
  unsetenv("NUVIO_OPT_OFF");
  assert(gfx_opt_a4_ativo() == 1);
  setenv("NUVIO_OPT_OFF", "a4", 1);
  assert(gfx_opt_a4_ativo() == 0);
  setenv("NUVIO_OPT_OFF", "A1, A4; b2", 1);
  assert(gfx_opt_a4_ativo() == 0);
  setenv("NUVIO_OPT_OFF", "all", 1);
  assert(gfx_opt_a4_ativo() == 0);
  setenv("NUVIO_OPT_OFF", "a1 a2 a5", 1);
  assert(gfx_opt_a4_ativo() == 1);
  unsetenv("NUVIO_OPT_OFF");
  assert(gfx_opt_a4_ativo() == 1);
}

static void abrirLoginEmailTeclado(Uint32 *agora) {
  login_teste_estado(&(LoginTeste){ .nuvem = 1, .estado = SES_AGUARDANDO });
  login_teste_campos("", "");
  login_iniciar();
  avancarLogin(90, agora);
  enviarTeclaLogin(SDLK_RETURN, agora);
  assert(login_teste_modo_email());
  avancarLogin(90, agora);
  enviarTeclaLogin(SDLK_RETURN, agora);
  assert(teclado_aberto() && teclado_fluxo00_ativo());
  avancarLogin(60, agora);
}

int main(int argc, char **argv) {
  const char *outDir = (argc > 1 && argv[1] && argv[1][0]) ? argv[1] : NULL;
  Fluxo00Shot shot = fluxo00_shot_iniciar("teclado_a4_fbo");
  const size_t bytes = (size_t)SHOT_W * (size_t)SHOT_H * 4u;
  unsigned char *pixOff = malloc(bytes);
  unsigned char *pixOn = malloc(bytes);
  Uint32 agora = 1000;
  char pathOff[512], pathOn[512];
  assert(pixOff && pixOn);

  { const char *dir = getenv("NUVIO_DADOS");
    char caminho[700];
    FILE *arq;
    assert(dir && dir[0]);
    dados_iniciar(dir);
    snprintf(caminho, sizeof caminho, "%s/ajustes.txt", dir);
    arq = fopen(caminho, "w");
    assert(arq);
    fprintf(arq, "idioma 0\n");
    fclose(arq);
    ajustes_dir(dir); }
  gfx_icones_dir("deploy/app/art");
  logoapp_iniciar("deploy/app/art");
  login_recursos("deploy/app/art");
  st_teste_ligar(0);
  teclado_teste_modos(0, 0, 1);

  checarChaveRuntime();

  /* 1) SOLIDO: Login + teclado Email assentado (pt, sem credenciais) */
  carregarAjustes(0);
  abrirLoginEmailTeclado(&agora);
  {
    float fx = 0, fy = 0, fw = 0, fh = 0;
    int diffs = 0;
    unsetenv("NUVIO_OPT_OFF");
    assert(teclado_painel_furo(&fx, &fy, &fw, &fh) == 1);
    assert(fw > 500.0f && fh > 300.0f);

    setenv("NUVIO_OPT_OFF", "a4", 1);
    assert(teclado_painel_furo(&fx, &fy, &fw, &fh) == 0);
    if (outDir) snprintf(pathOff, sizeof pathOff, "%s/solido_a4_off_pt.png", outDir);
    QuadroStats sOff = renderizarCena(shot, agora, 0, pixOff, outDir ? pathOff : NULL);

    unsetenv("NUVIO_OPT_OFF");
    if (outDir) snprintf(pathOn, sizeof pathOn, "%s/solido_a4_on_pt.png", outDir);
    QuadroStats sOn = renderizarCena(shot, agora, 0, pixOn, outDir ? pathOn : NULL);

    int md = compararRgb(pixOff, pixOn, &diffs);
    fflush(stderr); printf("A4_SOLIDO_EMAIL: max_diff=%d diff_px=%d fill_off=%.3f fill_on=%.3f mist_off=%.3f mist_on=%.3f rects_off=%d rects_on=%d\n",
           md, diffs, sOff.fillGpu, sOn.fillGpu, sOff.fillMist, sOn.fillMist, sOff.rects, sOn.rects);
    fflush(stdout); assert(md == 0 && diffs == 0);
    assert(sOn.fillGpu < sOff.fillGpu - 0.8);
    assert(sOn.fillMist < sOff.fillMist - 0.8);
  }

  /* 2) SOLIDO: Email -> Proximo -> Senha (PR #1025 sem flash) */
  {
    int diffs = 0;
    enviarTeclaLogin(SDLK_RETURN, &agora);
    for (int f = 0; f < 4; f++) enviarTeclaLogin(SDLK_DOWN, &agora);
    enviarTeclaLogin(SDLK_DOWN, &agora);
    for (int c = 0; c < 3; c++) enviarTeclaLogin(SDLK_RIGHT, &agora);
    enviarTeclaLogin(SDLK_DOWN, &agora);
    enviarTeclaLogin(SDLK_RETURN, &agora);
    assert(teclado_aberto() && teclado_fluxo00_ativo() && teclado_mascarado());

    setenv("NUVIO_OPT_OFF", "a4", 1);
    QuadroStats sOff = renderizarCena(shot, agora, 0, pixOff, NULL);
    unsetenv("NUVIO_OPT_OFF");
    QuadroStats sOn = renderizarCena(shot, agora, 0, pixOn, NULL);
    int md = compararRgb(pixOff, pixOn, &diffs);
    fflush(stderr); printf("A4_SOLIDO_SENHA_IMEDIATO: max_diff=%d diff_px=%d fill_off=%.3f fill_on=%.3f mist_off=%.3f mist_on=%.3f\n",
           md, diffs, sOff.fillGpu, sOn.fillGpu, sOff.fillMist, sOn.fillMist);
    fflush(stdout); assert(md == 0 && diffs == 0);
  }

  /* 3) SOLIDO: fade de saida (fechandoFluxo00 / anim parcial) e cartao apos fechar */
  {
    float fx = 0, fy = 0, fw = 0, fh = 0;
    int diffs = 0;
    enviarTeclaLogin(SDLK_ESCAPE, &agora);
    avancarLogin(3, &agora);
    assert(teclado_aberto());
    unsetenv("NUVIO_OPT_OFF");
    assert(teclado_painel_furo(&fx, &fy, &fw, &fh) == 0);

    setenv("NUVIO_OPT_OFF", "a4", 1);
    renderizarCena(shot, agora, 0, pixOff, NULL);
    unsetenv("NUVIO_OPT_OFF");
    renderizarCena(shot, agora, 0, pixOn, NULL);
    int mdFade = compararRgb(pixOff, pixOn, &diffs);
    fflush(stderr); printf("A4_SOLIDO_FADE: max_diff=%d diff_px=%d\n", mdFade, diffs);
    assert(mdFade == 0 && diffs == 0);

    avancarLogin(30, &agora);
    assert(!teclado_aberto());
    setenv("NUVIO_OPT_OFF", "a4", 1);
    QuadroStats cOff = renderizarCena(shot, agora, 0, pixOff, NULL);
    unsetenv("NUVIO_OPT_OFF");
    QuadroStats cOn = renderizarCena(shot, agora, 0, pixOn, NULL);
    int mdCard = compararRgb(pixOff, pixOn, &diffs);
    fflush(stderr); printf("A4_SOLIDO_CARTAO_FECHADO: max_diff=%d diff_px=%d mist_off=%.3f mist_on=%.3f\n",
           mdCard, diffs, cOff.fillMist, cOn.fillMist);
    assert(mdCard == 0 && diffs == 0);
    assert(cOn.fillMist < cOff.fillMist);
  }

  /* 4) teclado_fechar_imediato() e perfisedit_fechar(): zero vazamento */
  {
    float fx = 0, fy = 0, fw = 0, fh = 0;
    int diffs = 0;
    abrirLoginEmailTeclado(&agora);
    assert(teclado_painel_furo(&fx, &fy, &fw, &fh) == 1);
    teclado_fechar_imediato();
    assert(!teclado_aberto() && teclado_painel_furo(&fx, &fy, &fw, &fh) == 0);

    setenv("NUVIO_OPT_OFF", "a4", 1);
    renderizarCena(shot, agora, 0, pixOff, NULL);
    unsetenv("NUVIO_OPT_OFF");
    renderizarCena(shot, agora, 0, pixOn, NULL);
    int mdImed = compararRgb(pixOff, pixOn, &diffs);
    fflush(stderr); printf("A4_TECLADO_FECHAR_IMEDIATO: max_diff=%d diff_px=%d\n", mdImed, diffs);
    assert(mdImed == 0 && diffs == 0);

    static const char *const nomes[] = { "Usuario", "Convidado" };
    static const int pins[] = { 0, 0 };
    perfis_esquecer();
    assert(dados_gravar("perfis.txt",
      "1\t0\t1\t0\t#1E88E5\tUsuario\t\t\t0\n"
      "2\t1\t0\t0\t#43A047\tConvidado\t\t\t0\n"));
    assert(dados_gravar("perfil.txt", "1\n"));
    perfis_teste_definir(nomes, pins, 2, 1);
    perfilsel_iniciar();
    perfisedit_abrir(1);
    avancarPerfisedit(60, &agora);
    /* G-13 abre no Nome. Só o OK entra no teclado G-10. */
    enum { NOVO = 6, NOME = 0 };
    assert(perfisedit_aberto() && perfisedit_teste_camada() == NOVO && perfisedit_foco() == NOME);
    assert(!teclado_aberto() && !teclado_fluxo00_ativo() && !teclado_painel_furo(&fx, &fy, &fw, &fh));
    SDL_Event ok = { .type = SDL_KEYDOWN };
    ok.key.keysym.sym = SDLK_RETURN;
    ok.key.keysym.scancode = SDL_SCANCODE_RETURN;
    perfisedit_evento(&ok);
    avancarPerfisedit(60, &agora);
    assert(perfisedit_aberto() && teclado_aberto() && teclado_fluxo00_ativo());
    assert(!teclado_texto()[0]);
    assert(teclado_painel_furo(&fx, &fy, &fw, &fh) == 1);

    setenv("NUVIO_OPT_OFF", "a4", 1);
    QuadroStats pOff = renderizarCena(shot, agora, 1, pixOff, NULL);
    unsetenv("NUVIO_OPT_OFF");
    QuadroStats pOn = renderizarCena(shot, agora, 1, pixOn, NULL);
    int mdPerf = compararRgb(pixOff, pixOn, &diffs);
    fflush(stderr); printf("A4_PERFISEDIT_TECLADO: max_diff=%d diff_px=%d mist_off=%.3f mist_on=%.3f\n",
           mdPerf, diffs, pOff.fillMist, pOn.fillMist);
    assert(mdPerf == 0 && diffs == 0);
    assert(pOn.fillMist < pOff.fillMist - 0.3);

    perfisedit_fechar();
    assert(!perfisedit_aberto() && !teclado_aberto() && teclado_painel_furo(&fx, &fy, &fw, &fh) == 0);
    perfisedit_abrir(0);
    avancarPerfisedit(60, &agora);
    setenv("NUVIO_OPT_OFF", "a4", 1);
    renderizarCena(shot, agora, 1, pixOff, NULL);
    unsetenv("NUVIO_OPT_OFF");
    renderizarCena(shot, agora, 1, pixOn, NULL);
    int mdReabre = compararRgb(pixOff, pixOn, &diffs);
    fflush(stderr); printf("A4_PERFISEDIT_FECHAR_REABRIR: max_diff=%d diff_px=%d\n", mdReabre, diffs);
    assert(mdReabre == 0 && diffs == 0);
    perfisedit_fechar();
  }

  /* 5) VIDRO: Login + teclado Email assentado (fundo preservado 100%, max_diff == 0) */
  carregarAjustes(1);
  abrirLoginEmailTeclado(&agora);
  {
    float fx = 0, fy = 0, fw = 0, fh = 0;
    int diffs = 0;
    unsetenv("NUVIO_OPT_OFF");
    assert(teclado_painel_furo(&fx, &fy, &fw, &fh) == 0);

    setenv("NUVIO_OPT_OFF", "a4", 1);
    if (outDir) snprintf(pathOff, sizeof pathOff, "%s/vidro_a4_off_pt.png", outDir);
    QuadroStats vOff = renderizarCena(shot, agora, 0, pixOff, outDir ? pathOff : NULL);

    unsetenv("NUVIO_OPT_OFF");
    if (outDir) snprintf(pathOn, sizeof pathOn, "%s/vidro_a4_on_pt.png", outDir);
    QuadroStats vOn = renderizarCena(shot, agora, 0, pixOn, outDir ? pathOn : NULL);

    int md = compararRgb(pixOff, pixOn, &diffs);
    fflush(stderr); printf("A4_VIDRO_EMAIL: max_diff=%d diff_px=%d fill_off=%.3f fill_on=%.3f mist_off=%.3f mist_on=%.3f\n",
           md, diffs, vOff.fillGpu, vOn.fillGpu, vOff.fillMist, vOn.fillMist);
    fflush(stdout); assert(md == 0 && diffs == 0);
    assert(fabs(vOn.fillGpu - vOff.fillGpu) < 1e-4);
    assert(fabs(vOn.fillMist - vOff.fillMist) < 1e-4);
  }

  /* 6) Teclado padrao (!fluxo00): Solido e Vidro */
  {
    float fx = 0, fy = 0, fw = 0, fh = 0;
    int diffs = 0;
    teclado_fechar_imediato();
    carregarAjustes(0);
    teclado_abrir("Código do amigo", "Digite o código.", 6);
    for (int i = 0; i < 60; i++) { agora += 16; teclado_atualizar(0.016f, agora); }
    unsetenv("NUVIO_OPT_OFF");
    assert(teclado_painel_furo(&fx, &fy, &fw, &fh) == 1);

    setenv("NUVIO_OPT_OFF", "a4", 1);
    QuadroStats tOff = renderizarCena(shot, agora, 2, pixOff, NULL);
    unsetenv("NUVIO_OPT_OFF");
    QuadroStats tOn = renderizarCena(shot, agora, 2, pixOn, NULL);
    int md = compararRgb(pixOff, pixOn, &diffs);
    fflush(stderr); printf("A4_PADRAO_SOLIDO: max_diff=%d diff_px=%d fill_off=%.3f fill_on=%.3f mist_off=%.3f mist_on=%.3f\n",
           md, diffs, tOff.fillGpu, tOn.fillGpu, tOff.fillMist, tOn.fillMist);
    fflush(stdout); assert(md == 0 && diffs == 0);
    assert(tOn.fillMist < tOff.fillMist - 0.5);

    carregarAjustes(1);
    assert(teclado_painel_furo(&fx, &fy, &fw, &fh) == 0);
    setenv("NUVIO_OPT_OFF", "a4", 1);
    QuadroStats tvOff = renderizarCena(shot, agora, 2, pixOff, NULL);
    unsetenv("NUVIO_OPT_OFF");
    QuadroStats tvOn = renderizarCena(shot, agora, 2, pixOn, NULL);
    int mdv = compararRgb(pixOff, pixOn, &diffs);
    fflush(stderr); printf("A4_PADRAO_VIDRO: max_diff=%d diff_px=%d fill_off=%.3f fill_on=%.3f\n",
           mdv, diffs, tvOff.fillGpu, tvOn.fillGpu);
    assert(mdv == 0 && diffs == 0);
    assert(fabs(tvOn.fillGpu - tvOff.fillGpu) < 1e-4);
    teclado_fechar_imediato();
  }

  free(pixOff);
  free(pixOn);
  tex_encerrar();
  txt_encerrar();
  gfx_encerrar();
  fluxo00_shot_fechar(shot);
  IMG_Quit();
  SDL_Quit();
  puts("teclado_a4_fbo: ok");
  return 0;
}
