// Teste de integracao headless GLES2 1920x1080 + mobile 1080x2400:
// Perfis 8/8 + Avatares v1 + Studio.
// Valida invariantes em C (asserts) e grava as 10 capturas para auditoria visual.
#include "fluxo00_shot_common.h"
#include "ajustes.h"
#include "anim.h"
#include "app.h"
#include "avatar_kit.h"
#include "avatar_store.h"
#include "avatar_studio.h"
#include "catalogo.h"
#include "dados.h"
#include "home.h"
#include "idioma.h"
#include "layout.h"
#include "logoapp.h"
#include "menu.h"
#include "nv_tokens.h"
#include "p8_veu.h"
#include "perfilcont.h"
#include "perfis.h"
#include "perfis8.h"
#include "perfisedit.h"
#include "perfilsel.h"
#include "progresso.h"
#include "sync.h"
#include <math.h>
#include <stdint.h>

extern void perfis_teste_definir(const char *const *, const int *, int, int);

static Fluxo00Shot shot;
static const char *saidaDir;
static Uint32 agora = 1000u;
static char backdropCaminho[512];

static const char *const NOMES8[CONTA_PERFIL_MAX] = {
  "Henrique", "Clara", "Mateus", "Sofia",
  "Lucas", "Marina", "Gabriel", "Helena"
};
static const int PINS8[CONTA_PERFIL_MAX] = { 0, 1, 0, 0, 0, 1, 0, 0 };
static const unsigned CORES8[CONTA_PERFIL_MAX] = {
  NV_C_PROFILE_PICKER_3, NV_C_PROFILE_PICKER_1, NV_C_PROFILE_PICKER_2, NV_C_PROFILE_PICKER_4,
  NV_C_PROFILE_PICKER_5, NV_C_PROFILE_PICKER_6, NV_C_PROFILE_PICKER_7, NV_C_PROFILE_PICKER_8
};

static void gerarBackdropCinema(const char *caminho) {
  const int w = 1280, h = 720;
  SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_RGBA32);
  assert(s != NULL);
  for (int y = 0; y < h; y++) {
    unsigned char *row = (unsigned char *)s->pixels + (size_t)y * (size_t)s->pitch;
    float fy = (float)y / (float)(h - 1);
    for (int x = 0; x < w; x++) {
      float fx = (float)x / (float)(w - 1);
      // Paisagem marciana cinematografica (horizonte quente + ceu profundo + brilho solar)
      float dx = fx - 0.68f;
      float dy = fy - 0.56f;
      float sol = expf(-(dx * dx * 9.0f + dy * dy * 22.0f));
      float duna = 0.62f + 0.07f * sinf(fx * 5.2f) + 0.03f * cosf(fx * 11.0f);
      float tChao = anim_clamp((fy - duna + 0.006f) / 0.012f, 0.0f, 1.0f);
      float chao = tChao * tChao * (3.0f - 2.0f * tChao);
      float rr = 22.0f + 135.0f * (1.0f - fabsf(fy - 0.58f) * 1.4f) + 120.0f * sol;
      float gg = 16.0f + 68.0f * (1.0f - fabsf(fy - 0.60f) * 1.6f) + 82.0f * sol;
      float bb = 34.0f + 58.0f * (1.0f - fy) + 28.0f * sol;
      if (chao > 0.0f) {
        float dr = rr * 0.58f + 42.0f * (1.0f - fy);
        float dg = gg * 0.42f + 18.0f * (1.0f - fy);
        float db = bb * 0.36f + 12.0f;
        rr += (dr - rr) * chao;
        gg += (dg - gg) * chao;
        bb += (db - bb) * chao;
      }
      row[x * 4 + 0] = (unsigned char)(rr < 0.0f ? 0 : (rr > 255.0f ? 255 : (int)rr));
      row[x * 4 + 1] = (unsigned char)(gg < 0.0f ? 0 : (gg > 255.0f ? 255 : (int)gg));
      row[x * 4 + 2] = (unsigned char)(bb < 0.0f ? 0 : (bb > 255.0f ? 255 : (int)bb));
      row[x * 4 + 3] = 255u;
    }
  }
  assert(IMG_SavePNG(s, caminho) == 0);
  SDL_FreeSurface(s);
}

static void lerPixel(int x, int y, unsigned char rgba[4]) {
  glBindFramebuffer(GL_FRAMEBUFFER, shot.fbo);
  glReadPixels(x, SHOT_H - 1 - y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
  assert(glGetError() == GL_NO_ERROR);
}
static void lerNome(unsigned char *rgba) {
  for (int y = 0; y < 40; y++) for (int x = 0; x < 200; x++) lerPixel(102 + x, 580 + y, rgba + (y * 200 + x) * 4);
}

static void quadro(unsigned ms) {
  agora += ms;
  fluxo00_shot_quadro(shot, agora);
  perfilsel_atualizar((float)ms / 1000.0f, agora);
  perfilsel_desenhar(agora);
}

static void quadroComHome(unsigned ms) {
  static GfxGrupo homeGrupo;
  agora += ms;
  fluxo00_shot_quadro(shot, agora);
  home_atualizar((float)ms / 1000.0f, agora);
  perfilsel_atualizar((float)ms / 1000.0f, agora);
  perfilsel_desenhar(agora);
  if (perfilsel_em_transicao_home()) {
    float homeVis = perfilsel_opacidade_home();
    if (homeVis > 0.002f) {
      float solta = perfilsel_leva_arte() ? 0.0f : 1.0f - homeVis;
      gfx_transformar(NV_TELA_W * 0.5f, NV_TELA_H * 0.5f, 1.0f + 0.045f * solta, 0.0f, 22.0f * solta);
      if (gfx_grupo_comecar(&homeGrupo, (GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, homeVis)) {
        home_desenhar(agora);
        gfx_grupo_terminar(&homeGrupo, homeVis);
      } else {
        float opAnt = gfx_opacidade_grupo;
        gfx_opacidade_grupo = opAnt * homeVis;
        home_desenhar(agora);
        gfx_opacidade_grupo = opAnt;
      }
      gfx_sem_transformar();
    }
  } else if (homeGrupo.m.fbo || homeGrupo.m.tex) {
    gfx_mini_liberar(&homeGrupo.m);
  }
}

static void tecla(SDL_Keycode sym) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = sym;
  perfilsel_evento(&e);
  quadro(16u);
}

static void assentar(int quadros, unsigned passoMs) {
  for (int i = 0; i < quadros; i++) {
    quadro(passoMs);
    if (i < 12) SDL_Delay(4);
  }
}

static void salvarPngFbo(GLuint fbo, int w, int h, const char *nome) {
  char caminho[1024];
  int n = snprintf(caminho, sizeof caminho, "%s/%s", saidaDir, nome);
  assert(n > 0 && n < (int)sizeof caminho);
  const size_t passo = (size_t)w * 4u;
  unsigned char *pixels = (unsigned char *)malloc(passo * (size_t)h);
  SDL_Surface *superficie = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_RGBA32);
  assert(pixels && superficie);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
  assert(glGetError() == GL_NO_ERROR);
  for (int y = 0; y < h; y++) {
    unsigned char *linha = pixels + (size_t)(h - 1 - y) * passo;
    for (int x = 0; x < w; x++) linha[x * 4 + 3] = 255u;
    memcpy((char *)superficie->pixels + (size_t)y * (size_t)superficie->pitch, linha, passo);
  }
  assert(IMG_SavePNG(superficie, caminho) == 0);
  SDL_FreeSurface(superficie);
  free(pixels);
  printf("captura=%s\n", nome);
  fflush(stdout);
}

static void entregarEventoPerfilsel(const SDL_Event *e) {
  perfilsel_evento(e);
}

static void quadroMobile(GLuint mobFbo, int w, int h, unsigned ms) {
  agora += ms;
  txt_novo_quadro();
  tex_novo_quadro();
  tex_bombear(12);
  gfx_novo_quadro();
  ponteiro_quadro(agora);
  glBindFramebuffer(GL_FRAMEBUFFER, mobFbo);
  glViewport(0, 0, w, h);
  glClear(GL_COLOR_BUFFER_BIT);
  perfilsel_atualizar((float)ms / 1000.0f, agora);
  perfilsel_desenhar(agora);
  ponteiro_desenhar();
}

static void tocarMobile(float lx, float ly, int w, int h) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = SDL_FINGERDOWN;
  e.tfinger.touchId = 1;
  e.tfinger.fingerId = 1;
  e.tfinger.x = lx / (float)w;
  e.tfinger.y = ly / (float)h;
  assert(ponteiro_evento(&e, entregarEventoPerfilsel) == 1);
  e.type = SDL_FINGERUP;
  assert(ponteiro_evento(&e, entregarEventoPerfilsel) == 1);
}

static void arrastarVerticalMobile(float lx, float yIni, float yFim, int passos, int w, int h) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = SDL_FINGERDOWN;
  e.tfinger.touchId = 1;
  e.tfinger.fingerId = 1;
  e.tfinger.x = lx / (float)w;
  e.tfinger.y = yIni / (float)h;
  assert(ponteiro_evento(&e, entregarEventoPerfilsel) == 1);
  for (int i = 1; i <= passos; i++) {
    float t = (float)i / (float)passos;
    float y = yIni + (yFim - yIni) * t;
    e.type = SDL_FINGERMOTION;
    e.tfinger.x = lx / (float)w;
    e.tfinger.y = y / (float)h;
    assert(ponteiro_evento(&e, entregarEventoPerfilsel) == 1);
  }
  e.type = SDL_FINGERUP;
  e.tfinger.x = lx / (float)w;
  e.tfinger.y = yFim / (float)h;
  assert(ponteiro_evento(&e, entregarEventoPerfilsel) == 1);
}

static float srgbLinTeste(float c) {
  return c <= 0.03928f ? c / 12.92f : powf((c + 0.055f) / 1.055f, 2.4f);
}

static float lumWcagTeste(uint32_t tok) {
  float r = (float)((tok >> 24) & 255u) / 255.0f;
  float g = (float)((tok >> 16) & 255u) / 255.0f;
  float b = (float)((tok >>  8) & 255u) / 255.0f;
  return 0.2126f * srgbLinTeste(r) + 0.7152f * srgbLinTeste(g) + 0.0722f * srgbLinTeste(b);
}

static float contrasteWcagTeste(uint32_t a, uint32_t b) {
  float la = lumWcagTeste(a);
  float lb = lumWcagTeste(b);
  float hi = la >= lb ? la : lb;
  float lo = la >= lb ? lb : la;
  return (hi + 0.05f) / (lo + 0.05f);
}

static void verificarContrasteSwatchesWcag(void) {
  static const struct { const char *nome; uint32_t tok; } swatches[15] = {
    { "SKIN_0",   NV_C_AV_SKIN_0   },
    { "SKIN_1",   NV_C_AV_SKIN_1   },
    { "SKIN_2",   NV_C_AV_SKIN_2   },
    { "SKIN_3",   NV_C_AV_SKIN_3   },
    { "SKIN_4",   NV_C_AV_SKIN_4   },
    { "HAIR_0",   NV_C_AV_HAIR_0   },
    { "HAIR_1",   NV_C_AV_HAIR_1   },
    { "HAIR_2",   NV_C_AV_HAIR_2   },
    { "HAIR_3",   NV_C_AV_HAIR_3   },
    { "HAIR_4",   NV_C_AV_HAIR_4   },
    { "ACCENT_0", NV_C_AV_ACCENT_0 },
    { "ACCENT_1", NV_C_AV_ACCENT_1 },
    { "ACCENT_2", NV_C_AV_ACCENT_2 },
    { "ACCENT_3", NV_C_AV_ACCENT_3 },
    { "ACCENT_4", NV_C_AV_ACCENT_4 },
  };
  for (int i = 0; i < 15; i++) {
    uint32_t esc = avatar_studio_cor_check(swatches[i].tok);
    float cInk = contrasteWcagTeste(swatches[i].tok, NV_C_AV_STUDIO_SAVE_INK);
    float cWht = contrasteWcagTeste(swatches[i].tok, NV_C_TEXT_PRIMARY);
    float cEsc = contrasteWcagTeste(swatches[i].tok, esc);
    assert(esc == NV_C_AV_STUDIO_SAVE_INK || esc == NV_C_TEXT_PRIMARY);
    assert(cEsc >= (cInk >= cWht ? cInk : cWht) - 1e-4f);
    assert(cEsc >= 4.5f);
    if (swatches[i].tok == NV_C_AV_SKIN_3) {
      assert(esc == NV_C_TEXT_PRIMARY);
      assert(cEsc > 6.0f);
    }
    printf("wcag %-8s #%06X -> %-5s (%.2f:1 | ink=%.2f white=%.2f)\n",
           swatches[i].nome, swatches[i].tok >> 8,
           esc == NV_C_TEXT_PRIMARY ? "WHITE" : "INK", cEsc, cInk, cWht);
  }
  fflush(stdout);
}

static void salvarPng(const char *nome) {
  char caminho[1024];
  int n = snprintf(caminho, sizeof caminho, "%s/%s", saidaDir, nome);
  assert(n > 0 && n < (int)sizeof caminho);
  fluxo00_shot_png(shot, caminho);
  printf("captura=%s\n", nome);
  fflush(stdout);
}

static void semear8Perfis(void) {
  static CatItem filme;
  memset(&filme, 0, sizeof filme);
  snprintf(filme.imdb, sizeof filme.imdb, "%s", "tt3659388");
  snprintf(filme.tipo, sizeof filme.tipo, "%s", "movie");
  snprintf(filme.titulo, sizeof filme.titulo, "%s", "The Martian");
  snprintf(filme.poster, sizeof filme.poster, "%s", backdropCaminho);
  snprintf(filme.backdrop, sizeof filme.backdrop, "%s", backdropCaminho);

  perfis_esquecer();
  perfilcont_esquecer();
  prog_invalidar();
  dados_apagar("progresso.txt");

  perfis_teste_definir(NOMES8, PINS8, CONTA_PERFIL_MAX, 1);
  for (int i = 0; i < CONTA_PERFIL_MAX; i++) {
    ContaPerfil *p = (ContaPerfil *)perfis_item(i);
    assert(p != NULL);
    snprintf(p->corHex, sizeof p->corHex, "#%06X", CORES8[i] >> 8);
    assert(avatar_store_salvar(p->indice, avatar_kit_exemplo(i)) == 0);
  }

  cat_definir_tudo(&filme, 1, NULL, 0);
  // Perfil 2 (com PIN): tambem tem progresso em disco, mas NUNCA pode vazar no Cinema!
  perfis_definir_ativo(2);
  assert(prog_gravar_local("tt3659388", 0, 0, 4320.0, 8640.0, 1));
  // Perfil 1 (sem PIN): 40% exatos (3456 / 8640 => barra 196 px)
  perfis_definir_ativo(1);
  assert(prog_gravar_local("tt3659388", 0, 0, 3456.0, 8640.0, 1));

  PerfilCont pc0, pc1;
  assert(perfilcont_de(perfis_item(0), &pc0) == 1);
  assert(fabs(pc0.posSeg - 3456.0) < 0.1 && fabs(pc0.durSeg - 8640.0) < 0.1);
  assert(perfilcont_de(perfis_item(1), &pc1) == 0);

  perfilsel_lote4_teste_rede(SYNC_PRONTO, 1);
  perfilsel_iniciar();
}

static void lembrarTerceiroPerfil(int quantidade, const int *pins) {
  perfis_esquecer();
  assert(dados_gravar("perfil.txt", "3\n"));
  perfis_carregar_ativo();
  perfis_lembrar_ultimo_configurar(1);
  perfis_teste_definir(NOMES8, pins, quantidade, 3);
  perfilsel_lote4_teste_rede(SYNC_PRONTO, 1);
  perfilsel_iniciar_arranque();
}

static void verificarArranqueAutomatico(void) {
  int comPin[CONTA_PERFIL_MAX];
  memcpy(comPin, PINS8, sizeof comPin);
  comPin[2] = 1;
  SDL_Event direita = { .type = SDL_KEYDOWN };
  direita.key.keysym.sym = SDLK_RIGHT;

  // O relógio da cena precisa avançar mesmo com a dispensa ainda válida.
  // Na fila parcial, a entrada não pode ativar a geometria de oito perfis.
  for (int n = 4; n <= 8; n += 4) {
    lembrarTerceiroPerfil(n, PINS8);
    assert(perfis_arranque_automatico_pronto());
    float anterior = 0.0f;
    for (int i = 1; i <= 135; i++) {
      perfilsel_atualizar(0.020f, agora + 20u * i);
      if (i == 40) perfilsel_evento(&direita);
      int slot, preview, entrando;
      float cinema, h;
      perfilsel_teste_p8_estado(&slot, NULL, &preview, &cinema, &entrando, &h, NULL);
      assert(perfilsel_teste_p8_ativo() == (n == 8));
      assert(slot == 2 && perfis_ativo() == 3 && entrando);
      assert(preview == -1 && cinema == 0.0f);
      assert(h >= anterior && h <= 1.0f && perfilsel_opacidade_home() == h);
      if (i <= 82) assert(h == 0.0f);
      if (i == 100) assert(h > 0.30f && h < 0.32f);
      if (i < 130) assert(!perfilsel_concluido() && perfilsel_em_transicao_home());
      else assert(h == 1.0f && perfilsel_concluido() && !perfilsel_em_transicao_home());
      anterior = h;
    }
  }

  // Sincronização tardia e foco movido não podem trocar o perfil lembrado.
  lembrarTerceiroPerfil(8, PINS8);
  perfilsel_lote4_teste_rede(SYNC_RODANDO, 1);
  perfilsel_atualizar(0.02f, agora);
  perfilsel_evento(&direita);
  int slot;
  perfilsel_teste_p8_estado(&slot, NULL, NULL, NULL, NULL, NULL, NULL);
  assert(slot == 3 && !perfilsel_concluido() && !perfilsel_em_transicao_home());
  perfilsel_lote4_teste_rede(SYNC_PRONTO, 1);
  for (int i = 1; i <= 100; i++) perfilsel_atualizar(0.02f, agora + 20u * i);
  perfilsel_teste_p8_estado(&slot, NULL, NULL, NULL, NULL, NULL, NULL);
  assert(slot == 2 && perfilsel_em_transicao_home() && perfilsel_opacidade_home() > 0.0f);
  perfis_teste_definir(NOMES8, comPin, 8, 3);
  assert(perfilsel_opacidade_home() == 0.0f);
  perfilsel_atualizar(0.02f, agora + 2020u);
  assert(!perfilsel_concluido() && !perfilsel_em_transicao_home() && perfis_precisa_escolher());

  lembrarTerceiroPerfil(4, PINS8);
  perfilsel_atualizar(0.02f, agora);
  perfis_teste_definir(NOMES8, PINS8, 4, 1);
  perfilsel_atualizar(0.02f, agora + 20u);
  assert(!perfilsel_concluido() && !perfilsel_em_transicao_home());
  lembrarTerceiroPerfil(8, PINS8);
  perfilsel_atualizar(0.02f, agora);
  perfis_esquecer();
  perfilsel_lote4_teste_rede(SYNC_PARADO, 0);
  perfilsel_atualizar(0.02f, agora + 20u);
  assert(!perfilsel_concluido() && !perfilsel_em_transicao_home());

  // PIN desde o início, opt-out e troca pelo menu deixam a escolha na tela.
  lembrarTerceiroPerfil(8, comPin);
  perfilsel_atualizar(0.02f, agora);
  assert(!perfilsel_concluido() && !perfilsel_em_transicao_home());
  lembrarTerceiroPerfil(8, PINS8);
  perfis_lembrar_ultimo_configurar(0);
  perfilsel_atualizar(0.02f, agora);
  assert(!perfilsel_concluido() && !perfilsel_em_transicao_home());
  perfis_lembrar_ultimo_configurar(1);
  perfilsel_iniciar();
  perfilsel_atualizar(0.02f, agora);
  assert(!perfilsel_concluido() && !perfilsel_em_transicao_home());

  anim_politica_reduzida = 1;
  perfilsel_iniciar_arranque();
  perfilsel_atualizar(0.02f, agora);
  assert(perfilsel_concluido() && !perfilsel_em_transicao_home() && perfilsel_opacidade_home() == 1.0f);
  anim_politica_reduzida = 0;
  perfis_lembrar_ultimo_configurar(0);
  perfis_esquecer();
  puts("ok  arranque automático, sync, PIN, identidade e movimento reduzido");
}

static void verificarReaberturaDoSeletor(void) {
  // O primeiro quadro de 8/8 deve ser o mesmo da abertura a frio, mesmo
  // se a textura do véu anterior acabou de ser atualizada (menos de 50 ms).
  unsigned char inicio[4], anterior[4], retorno[4];
  perfilsel_lote4_teste_rede(SYNC_PRONTO, 1);
  perfis_teste_definir(NOMES8, PINS8, 8, 1);
  p8_veu_liberar();
  perfilsel_iniciar();
  quadro(16u);
  lerPixel(960, 540, inicio);
  for (int n = 4; n <= 8; n += 4) {
    perfis_teste_definir(NOMES8, PINS8, n, 1);
    perfilsel_iniciar();
    assentar(20, 50u);
    lerPixel(960, 540, anterior);
    assert(anterior[2] > inicio[2] + 8);
    perfis_teste_definir(NOMES8, PINS8, 8, 1);
    perfilsel_iniciar();
    quadro(16u);
    assert(perfilsel_teste_p8_ativo());
    lerPixel(960, 540, retorno);
    for (int c = 0; c < 3; c++)
      assert(abs((int)retorno[c] - inicio[c]) <= 2);
  }
  perfis_esquecer();
  puts("ok  reabertura de oito perfis sem quadro residual do véu");
}

// "Trocar de perfil" com um perfil so: a tela fica ate a pessoa escolher.
static void verificarTrocaComUmPerfil(void) {
  const int livre[1] = { 0 };
  SDL_Event ok = { .type = SDL_KEYDOWN };
  ok.key.keysym.sym = SDLK_RETURN;
  perfis_esquecer();
  perfis_teste_definir(NOMES8, livre, 1, 1);
  perfilsel_lote4_teste_rede(SYNC_PRONTO, 1);
  perfilsel_iniciar();
  perfilsel_atualizar(0.02f, agora);
  assert(perfilsel_concluido());
  perfilsel_iniciar_troca();
  for (int i = 1; i <= 100; i++) perfilsel_atualizar(0.02f, agora + 20u * i);
  assert(!perfilsel_concluido());
  perfilsel_evento(&ok);
  assert(perfilsel_concluido() && perfis_ativo() == 1);
  perfis_esquecer();
  puts("ok  trocar de perfil com um perfil so");
}

static void verificarTransicaoManual(void) {
  SDL_Event confirmar = { .type = SDL_KEYDOWN };
  confirmar.key.keysym.sym = SDLK_RETURN;
  for (int n = 4; n <= 8; n += 4) {
    perfis_esquecer();
    perfis_teste_definir(NOMES8, PINS8, n, 1);
    perfilsel_lote4_teste_rede(SYNC_PRONTO, 1);
    perfilsel_iniciar();
    // Na fila parcial, simular OK já no primeiro quadro.
    if (n == 8)
      for (int i = 1; i <= 80; i++) perfilsel_atualizar(0.05f, agora + 50u * i);
    perfilsel_evento(&confirmar);
    assert(perfilsel_concluido() && perfilsel_em_transicao_home());
    // A espera pode durar mais que os 940 ms da animação. Não consumir
    // o fade da Home enquanto o catálogo ainda está sendo preparado.
    perfilsel_preparar(1, agora + 4000u);
    for (int i = 1; i <= 30; i++) perfilsel_atualizar(0.05f, agora + 4000u + 50u * i);
    assert(perfilsel_transicao_home() == 0.0f && perfilsel_em_transicao_home());
    perfilsel_preparar(0, agora + 5500u);
    for (int i = 1; i <= 10; i++) perfilsel_atualizar(0.05f, agora + 5500u + 50u * i);
    assert(perfilsel_opacidade_home() > 0.0f && perfilsel_opacidade_home() < 1.0f);
    for (int i = 11; i <= 20; i++) perfilsel_atualizar(0.05f, agora + 5500u + 50u * i);
    assert(perfilsel_concluido() && !perfilsel_em_transicao_home() && perfilsel_opacidade_home() == 1.0f);
  }
  perfis_esquecer();
  puts("ok  transição manual com quatro e oito perfis após preparar a Home");
}

int main(int argc, char **argv) {
  assert(argc >= 2 && argv[1] && argv[1][0]);
  saidaDir = argv[1];

  shot = fluxo00_shot_iniciar("Nuvio Perfis 8/8 Integracao");
  const char *dadosEnv = getenv("NUVIO_DADOS");
  dados_iniciar(dadosEnv && dadosEnv[0] ? dadosEnv : "deploy/app");
  assert(dados_gravar("ajustes.txt",
                      "idioma 0\nidiomaAutoLocal 0\nperformanceAutoVersaoLocal 1\n"
                      "tamanhoUiLocal 0\nescalaTextoVersaoLocal 2\nescalaTextoLocal 2\n"
                      "psContinuarLocal 0\n"));
  ajustes_dir(dados_dir());
  assert(ajustes_idioma() == 0); // pt-BR
  char pastaArte[4096];
  assert(realpath("deploy/app/art", pastaArte) != NULL);
  gfx_icones_dir(pastaArte);
  logoapp_iniciar(pastaArte);
  app_iniciar(pastaArte);
  avatar_kit_dir(pastaArte);

  assert(layout_tv_ativo() == 1);
  verificarContrasteSwatchesWcag();
  verificarArranqueAutomatico();
  verificarTrocaComUmPerfil();
  verificarTransicaoManual();
  verificarReaberturaDoSeletor();

  int nBg = snprintf(backdropCaminho, sizeof backdropCaminho, "%s/p8-cinema-bg.png", dados_dir());
  assert(nBg > 0 && nBg < (int)sizeof backdropCaminho);
  gerarBackdropCinema(backdropCaminho);

  // =========================================================================
  // 1. 01-p8-cheio-foco0-cinema.png
  // =========================================================================
  semear8Perfis();
  int slot = -1, manage = -1, preview = -2, entering = -1;
  float cinema = 0.0f, home = 0.0f;
  uint64_t ger = 0;

  // Avanca ~3.8 s para logo, cabecalho, 8 avatares e Cinema assentarem a 100%
  for (int i = 0; i < 120; i++) {
    quadro(34u);
    if (i < 15) SDL_Delay(5);
    perfilsel_teste_p8_estado(&slot, &manage, &preview, &cinema, &entering, &home, &ger);
    if (preview == 0 && cinema >= 0.999f && i >= 105) break;
  }
  assert(perfilsel_teste_p8_ativo() == 1);
  assert(slot == 0 && manage == 0 && preview == 0 && cinema >= 0.99f && entering == 0);
  // Verifica cache GPU dos 8 avatares OPa2d e base estrita Y = 553
  {
    P8 sVer;
    p8_init(&sVer, 0);
    for (int i = 0; i < P8_COUNT; i++) {
      P8Rect r = p8_avatar(&sVer, i);
      assert(fabsf((r.y + r.h) - 553.0f) < 0.01f);
      assert(avatar_store_textura(i + 1) != 0);
    }
  }
  // Verifica barra Cinema 40% = 196 px (X=128..324 preenchido; X=325..618 trilho)
  {
    unsigned char pxFill[4], pxTrack[4];
    lerPixel(128 + 100, 989, pxFill);
    lerPixel(128 + 300, 989, pxTrack);
    // NV_C_P8_CINEMA_FILL (0xFFAF82FF) tem R alto (>200) e R > B + 60; trilho e neutro
    assert(pxFill[0] > 190 && (int)pxFill[0] - (int)pxFill[2] > 60);
    assert((int)pxFill[0] > (int)pxTrack[0] + 45);
  }
  // Verifica ausencia de emenda horizontal em Y=629 -> Y=630 (Visual P2-1)
  {
    static const int xs[3] = { 200, 960, 1600 };
    for (int k = 0; k < 3; k++) {
      // Uma fita ou particula pode alterar um pixel isolado. Uma emenda
      // horizontal afeta a vizinhanca. Meça a diferenca absoluta media por canal.
      enum { RAIO = 2, AMOSTRAS = 2 * RAIO + 1 };
      int soma[3] = {0};
      for (int dx = -RAIO; dx <= RAIO; dx++) {
        unsigned char p629[4], p630[4];
        lerPixel(xs[k] + dx, 629, p629);
        lerPixel(xs[k] + dx, 630, p630);
        // A continuidade nao pode ser obtida pintando uma faixa opaca da cor base.
        assert(p629[2] > ((NV_C_P8_VEIL_BASE >> 8) & 255u) + 3u);
        for (int c = 0; c < 3; c++)
          soma[c] += abs((int)p629[c] - (int)p630[c]);
      }
      for (int c = 0; c < 3; c++) assert(soma[c] <= 2 * AMOSTRAS);
    }
  }
  salvarPng("01-p8-cheio-foco0-cinema.png");

  // =========================================================================
  // 2. 02-p8-foco1-pin-sem-cinema.png
  // =========================================================================
  tecla(SDLK_RIGHT);
  assentar(40, 20u);
  perfilsel_teste_p8_estado(&slot, &manage, &preview, &cinema, &entering, &home, &ger);
  assert(perfilsel_teste_p8_ativo() == 1);
  assert(slot == 1 && manage == 0 && preview == -1 && cinema <= 0.001f);
  {
    unsigned char pxSemFill[4];
    lerPixel(128 + 100, 989, pxSemFill);
    assert(pxSemFill[0] < 160);
  }
  salvarPng("02-p8-foco1-pin-sem-cinema.png");

  // =========================================================================
  // 3. 03-p8-gerenciar-foco.png
  // =========================================================================
  tecla(SDLK_LEFT);
  assentar(35, 20u);
  perfilsel_teste_p8_estado(&slot, &manage, &preview, &cinema, &entering, &home, &ger);
  assert(slot == 0 && preview == 0 && cinema > 0.9f);
  tecla(SDLK_DOWN);
  assentar(35, 20u);
  {
    int sf, sc, st, sp, sd;
    perfilsel_lote4_teste_foco(&sf, &sc, &st, &sp, &sd);
    perfilsel_teste_p8_estado(&slot, &manage, &preview, &cinema, &entering, &home, &ger);
    assert(manage == 1 && sc == 1 && preview == -1 && sp == -1 && cinema <= 0.001f);
  }
  salvarPng("03-p8-gerenciar-foco.png");

  // =========================================================================
  // 4. 04-p8-modal-pin-sem-cinema.png
  // =========================================================================
  tecla(SDLK_UP);
  tecla(SDLK_RIGHT);
  assentar(20, 20u);
  tecla(SDLK_RETURN);
  tecla(SDLK_1);
  tecla(SDLK_2);
  assentar(40, 20u);
  {
    int sf, sc, st, sp, sd;
    perfilsel_lote4_teste_foco(&sf, &sc, &st, &sp, &sd);
    perfilsel_teste_p8_estado(&slot, &manage, &preview, &cinema, &entering, &home, &ger);
    assert(sc == 2 && sd == 2 && preview == -1 && sp == -1 && cinema <= 0.001f);
    assert(!perfilsel_concluido() && entering == 0);
  }
  salvarPng("04-p8-modal-pin-sem-cinema.png");
  // Cancela PIN (2 digitos + fecha modal) e preserva o ultimo slot (1)
  tecla(SDLK_ESCAPE);
  tecla(SDLK_ESCAPE);
  tecla(SDLK_ESCAPE);
  assentar(25, 20u);
  {
    int sf, sc, st, sp, sd;
    perfilsel_lote4_teste_foco(&sf, &sc, &st, &sp, &sd);
    perfilsel_teste_p8_estado(&slot, &manage, &preview, &cinema, &entering, &home, &ger);
    assert(sc == 0 && slot == 1 && !perfilsel_concluido() && entering == 0);
  }

  // =========================================================================
  // 5. 05-p8-transicao-home-mid.png
  // =========================================================================
  tecla(SDLK_LEFT);
  assentar(30, 20u);
  tecla(SDLK_RETURN);
  perfilsel_teste_p8_estado(&slot, &manage, &preview, &cinema, &entering, &home, &ger);
  assert(perfilsel_concluido() == 1 && entering == 1 && perfilsel_em_transicao_home() == 1);
  assert(preview == -1 && cinema <= 0.001f);
  assert(perfilsel_leva_arte() == 1);   // a arte da previa vai junto
  // O primeiro avatar permanece na coluna durante a espera. Se a fila
  // virasse uma tela de um só avatar, piscaria ao liberar a Home.
  {
    unsigned char antes[4], espera[4], saida[4];
    lerPixel(202, 457, antes);
    // Nome do primeiro perfil: sem PIN, nao muda quando a sessao revalida.
    static unsigned char nome0[200 * 40 * 4], nome1[200 * 40 * 4];
    lerNome(nome0);
    perfis_invalidar_token();
    assert(!perfis_pin_snapshot_confirmado() && perfis_acesso_protegido(perfis_item(0)));
    perfilsel_preparar(1, agora);
    quadro(16u);
    lerPixel(202, 457, espera);
    lerNome(nome1);
    // So o texto e o selo contam: o fundo animado anda um quadro.
    { int mudou = 0;
      for (size_t i = 0; i < sizeof nome0; i += 4) mudou += abs((int)nome0[i] - nome1[i]) > 40;
      printf("nome na espera: %d px mudaram\n", mudou);
      assert(mudou < 40); }
    perfilsel_preparar(0, agora);
    quadroComHome(16u);
    lerPixel(202, 457, saida);
    assert(antes[0] > 180);
    for (int c = 0; c < 3; ++c) {
      assert(abs((int)espera[c] - antes[c]) <= 5);
      assert(abs((int)saida[c] - espera[c]) <= 5);
    }
  }
  // Avanca ate h ~ 0.50 (470 ms de 940 ms)
  for (int i = 1; i < 29; i++) quadroComHome(16u);
  perfilsel_teste_p8_estado(&slot, &manage, &preview, &cinema, &entering, &home, &ger);
  assert(entering == 1 && perfilsel_em_transicao_home() == 1);
  assert(home >= 0.35f && home <= 0.65f);
  salvarPng("05-p8-transicao-home-mid.png");
  // Completa transicao e valida saida limpa
  for (int i = 0; i < 40; i++) quadroComHome(16u);
  assert(perfilsel_transicao_home() >= 0.999f && perfilsel_em_transicao_home() == 0);

  // =========================================================================
  // 6. 06-p8-reduzido.png
  // =========================================================================
  anim_politica_reduzida = 1;
  p8_veu_liberar();
  semear8Perfis();
  // Bomba textura em cache + 1o tick em movimento reduzido
  quadro(16u);
  if (perfilsel_teste_p8_ativo()) {
    // Se a textura local ainda estava em decode assincrono no 1o quadro, bombeia
    for (int i = 0; i < 15; i++) {
      perfilsel_teste_p8_estado(&slot, &manage, &preview, &cinema, &entering, &home, &ger);
      if (preview == 0 && cinema >= 0.999f) break;
      SDL_Delay(5);
      quadro(16u);
    }
  }
  perfilsel_teste_p8_estado(&slot, &manage, &preview, &cinema, &entering, &home, &ger);
  assert(perfilsel_teste_p8_ativo() == 1 && slot == 0 && preview == 0 && cinema >= 0.999f);
  salvarPng("06-p8-reduzido.png");
  anim_politica_reduzida = 0;

  // =========================================================================
  // 7. 07-p8-lista-7-fallback.png
  // =========================================================================
  perfis_teste_definir(NOMES8, PINS8, 7, 1);
  for (int i = 0; i < 7; i++) {
    ContaPerfil *p = (ContaPerfil *)perfis_item(i);
    snprintf(p->corHex, sizeof p->corHex, "#%06X", CORES8[i] >> 8);
  }
  assentar(45, 20u);
  assert(perfis_n() == 7 && perfilsel_teste_p8_ativo() == 0);
  salvarPng("07-p8-lista-7-fallback.png");

  // =========================================================================
  // 8. 08-studio-padrao.png
  // =========================================================================
  semear8Perfis();
  assentar(110, 34u);
  assert(perfilsel_teste_p8_ativo() == 1);
  // Gerenciar -> Henrique -> Personalizar avatar (indice 1) -> Studio (PEX_AVATAR = 7)
  tecla(SDLK_DOWN);
  tecla(SDLK_RETURN);
  assentar(20, 20u);
  assert(perfisedit_aberto() == 1 && perfisedit_teste_camada() == 0);
  assert(!perfisedit_em_studio());
  tecla(SDLK_RETURN); // PEX_ACAO (foco 0 = Renomear)
  assentar(15, 20u);
  assert(perfisedit_teste_camada() == 1 && perfisedit_foco() == 0);
  tecla(SDLK_DOWN);   // foco 1 = Personalizar avatar
  assert(perfisedit_foco() == 1);
  tecla(SDLK_RETURN); // PEX_AVATAR = 7
  assentar(35, 20u);
  assert(perfisedit_teste_camada() == 7 && avatar_studio_aberto() == 1);
  assert(perfisedit_em_studio());
  salvarPng("08-studio-padrao.png");

  // =========================================================================
  // 9. 09-studio-touca-desabilita-cor.png
  // =========================================================================
  // Row 0 (Skin) -> DOWN -> Row 1 (Cabelo, cut=0) -> RIGHT x3 -> cut=3 (Touca)
  tecla(SDLK_DOWN);
  tecla(SDLK_RIGHT);
  tecla(SDLK_RIGHT);
  tecla(SDLK_RIGHT);
  // DOWN pula Row 2 (Cor do cabelo) e cai em Row 3 (Acessorios)
  tecla(SDLK_DOWN);
  assentar(35, 20u);
  assert(perfisedit_teste_camada() == 7 && avatar_studio_aberto() == 1);
  salvarPng("09-studio-touca-desabilita-cor.png");

  // Valida que UP tambem pula Row 2 de volta para Row 1, e DOWN volta a Row 3; depois salva!
  tecla(SDLK_UP);
  tecla(SDLK_DOWN); // Row 3 (Acessorios)
  tecla(SDLK_DOWN); // Row 4 (Acento)
  tecla(SDLK_DOWN); // Row 5 (Expressao)
  tecla(SDLK_DOWN); // Row 6 (Rodape, col 0 = Usar avatar)
  tecla(SDLK_RETURN);
  assentar(10, 20u);
  assert(!avatar_studio_aberto() && perfisedit_teste_camada() == 1 && perfisedit_foco() == 1);
  {
    NvLook salvo;
    assert(avatar_store_carregar_receita(1, &salvo) == 1);
    assert(salvo.cut == 3);
    assert(avatar_store_textura(1) != 0);
  }
  // Valida desenho do avatar local no menu sem erro GL
  fluxo00_shot_quadro(shot, agora + 16u);
  menu_avatar(40.0f, 40.0f, 64.0f, 1.0f);
  assert(glGetError() == GL_NO_ERROR);

  // =========================================================================
  // 10. 10-studio-mobile-portrait.png (1080x2400) + asserts de toque/layout real
  // =========================================================================
  {
    const int MOB_W = 1080, MOB_H = 2400;
    GLuint mobTex = 0, mobFbo = 0;
    glGenTextures(1, &mobTex);
    glBindTexture(GL_TEXTURE_2D, mobTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, MOB_W, MOB_H, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    glGenFramebuffers(1, &mobFbo);
    glBindFramebuffer(GL_FRAMEBUFFER, mobFbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, mobTex, 0);
    assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);

    // Restaura avatar padrao (cut=0) para todas as 6 fileiras ativas no Studio mobile.
    perfisedit_fechar();
    assert(avatar_store_salvar(1, avatar_kit_exemplo(0)) == 0);
    layout_modo_definir(1);
    layout_tela_definir(MOB_W, MOB_H);
    assert(layout_modo_mobile() == 1);
    assert(fabsf(NV_TELA_W - (float)MOB_W) < 0.01f && fabsf(NV_TELA_H - (float)MOB_H) < 0.01f);
    gfx_tamanho_alvo(MOB_W, MOB_H);
    ponteiro_teste_toque(1);
    ponteiro_teste_janela(MOB_W, MOB_H);

    // Abre o Studio em modo mobile retrato via fluxo real do editor de perfis.
    perfisedit_abrir(0);
    quadroMobile(mobFbo, MOB_W, MOB_H, 20u);
    {
      SDL_Event ev;
      memset(&ev, 0, sizeof ev);
      ev.type = SDL_KEYDOWN;
      ev.key.keysym.sym = SDLK_RETURN; perfilsel_evento(&ev);
      quadroMobile(mobFbo, MOB_W, MOB_H, 20u);
      ev.key.keysym.sym = SDLK_DOWN;   perfilsel_evento(&ev);
      ev.key.keysym.sym = SDLK_RETURN; perfilsel_evento(&ev);
    }
    for (int i = 0; i < 35; i++) quadroMobile(mobFbo, MOB_W, MOB_H, 20u);
    assert(perfisedit_teste_camada() == 7 && avatar_studio_aberto() == 1);

    // Salva captura 1080x2400 no estado padrao mobile retrato.
    salvarPngFbo(mobFbo, MOB_W, MOB_H, "10-studio-mobile-portrait.png");

    // Inspeciona TODOS os alvos interativos registrados no ultimo quadro:
    // 6 fileiras (5+4+5+4+5+3) + Usar avatar + Cancelar + Voltar, 100% em [0,1080]x[0,2400].
    const PonteiroAlvo *alvos = NULL;
    int nAlvos = ponteiro_teste_lista(&alvos);
    assert(alvos != NULL && nAlvos > 0);
    int contLin[7] = { 0, 0, 0, 0, 0, 0, 0 };
    int achouVoltar = 0;
    PonteiroAlvo alvoSkin4 = {0}, alvoTouca = {0}, alvoCachos = {0}, alvoHair2 = {0};
    PonteiroAlvo alvoSalvar = {0}, alvoCancelar = {0}, alvoVoltar = {0}, alvoSortear = {0};
    PonteiroAlvo alvo3D = {0};
    int temSkin4 = 0, temTouca = 0, temCachos = 0, temHair2 = 0;
    int temSalvar = 0, temCancelar = 0;

    for (int i = 0; i < nAlvos; i++) {
      const PonteiroAlvo *al = &alvos[i];
      if (!al->focar && !al->ativar) continue; // anteparo fullscreen
      assert(al->x >= 0.0f && al->y >= 0.0f);
      assert(al->x + al->w <= (float)MOB_W + 0.01f);
      assert(al->y + al->h <= (float)MOB_H + 0.01f);
      assert(al->w >= 48.0f && al->h >= 48.0f);
      if (!al->focar && al->ativar) {
        assert(al->x < 400.0f && al->y < 200.0f);
        achouVoltar++;
        alvoVoltar = *al;
      } else {
        assert(al->a >= 0 && al->a < 7);
        contLin[al->a]++;
        if (al->a == 0 && al->b == AVATAR_KIT_SKIN_N - 1) { alvoSkin4 = *al; temSkin4 = 1; }
        if (al->a == 1 && al->b == 3) { alvoTouca = *al; temTouca = 1; }
        if (al->a == 1 && al->b == 1) { alvoCachos = *al; temCachos = 1; }
        if (al->a == 2 && al->b == 2) { alvoHair2 = *al; temHair2 = 1; }
        if (al->a == 6 && al->b == 0) { alvoSalvar = *al; temSalvar = 1; }
        if (al->a == 6 && al->b == 1) { alvoCancelar = *al; temCancelar = 1; }
        if (al->a == 6 && al->b == 2) alvoSortear = *al;
        if (al->a == 6 && al->b == 3) alvo3D = *al;
      }
    }
    assert(achouVoltar == 1);
    assert(contLin[0] == AVATAR_KIT_SKIN_N);
    assert(contLin[1] == AVATAR_KIT_CUT_N);
    assert(contLin[2] == AVATAR_KIT_HAIR_N);
    assert(contLin[3] == AVATAR_KIT_GEAR_N);
    assert(contLin[4] == AVATAR_KIT_ACCENT_N);
    assert(contLin[5] == AVATAR_KIT_FACE_N);
    assert(contLin[6] == 4);
    assert(temSkin4 && temTouca && temCachos && temHair2 && temSalvar && temCancelar);

    // O Studio 3D só substitui uma receita legada se o usuário confirmar.
    // Cancelar a experiência volta ao clássico sem sair da edição de perfil.
    assert(alvo3D.w >= 48.0f);
    tocarMobile(alvo3D.x + alvo3D.w*.5f, alvo3D.y + alvo3D.h*.5f, MOB_W, MOB_H);
    quadroMobile(mobFbo, MOB_W, MOB_H, 20u);
    assert(avatar_studio_aberto());
    tecla(SDLK_ESCAPE);
    quadroMobile(mobFbo, MOB_W, MOB_H, 20u);
    assert(avatar_studio_aberto() && perfisedit_teste_camada() == 7);
    assert(avatar_store_carregar_receita(1, NULL) && !avatar_store_carregar_3d(1, NULL));

    // O Studio ampliado intercala os tons de pele e inclui a acao Aleatorio.
    // Toque real em Touca (cut=3): desabilita Cor do cabelo (row 2 sem alvos clicaveis).
    tocarMobile(alvoTouca.x + alvoTouca.w * 0.5f, alvoTouca.y + alvoTouca.h * 0.5f, MOB_W, MOB_H);
    quadroMobile(mobFbo, MOB_W, MOB_H, 20u);
    {
      int hairAlvos = 0;
      nAlvos = ponteiro_teste_lista(&alvos);
      for (int i = 0; i < nAlvos; i++) {
        if (alvos[i].focar && alvos[i].a == 2) hairAlvos++;
      }
      assert(hairAlvos == 0);
    }

    // Toque real em Cachos (cut=1) reabilita Cor do cabelo; toca skin=4, hair=2 e Usar avatar!
    tocarMobile(alvoCachos.x + alvoCachos.w * 0.5f, alvoCachos.y + alvoCachos.h * 0.5f, MOB_W, MOB_H);
    quadroMobile(mobFbo, MOB_W, MOB_H, 20u);
    tocarMobile(alvoSkin4.x + alvoSkin4.w * 0.5f, alvoSkin4.y + alvoSkin4.h * 0.5f, MOB_W, MOB_H);
    tocarMobile(alvoHair2.x + alvoHair2.w * 0.5f, alvoHair2.y + alvoHair2.h * 0.5f, MOB_W, MOB_H);
    quadroMobile(mobFbo, MOB_W, MOB_H, 20u);
    tocarMobile(alvoSalvar.x + alvoSalvar.w * 0.5f, alvoSalvar.y + alvoSalvar.h * 0.5f, MOB_W, MOB_H);
    quadroMobile(mobFbo, MOB_W, MOB_H, 20u);
    assert(!avatar_studio_aberto() && perfisedit_teste_camada() == 1);
    {
      NvLook salvoMob;
      assert(avatar_store_carregar_receita(1, &salvoMob) == 1);
      assert(salvoMob.skin == 4 && salvoMob.cut == 1 && salvoMob.hair == 2);
    }

    // Reabre Studio e valida toque em Voltar (fecha sem gravar).
    {
      SDL_Event ev;
      memset(&ev, 0, sizeof ev);
      ev.type = SDL_KEYDOWN;
      ev.key.keysym.sym = SDLK_RETURN;
      perfilsel_evento(&ev);
    }
    for (int i = 0; i < 10; i++) quadroMobile(mobFbo, MOB_W, MOB_H, 20u);
    assert(avatar_studio_aberto() == 1);
    tocarMobile(alvoVoltar.x + alvoVoltar.w * 0.5f, alvoVoltar.y + alvoVoltar.h * 0.5f, MOB_W, MOB_H);
    quadroMobile(mobFbo, MOB_W, MOB_H, 20u);
    assert(!avatar_studio_aberto() && perfisedit_teste_camada() == 1);

    // Reabre Studio e valida toque em Cancelar (fecha sem gravar).
    {
      SDL_Event ev;
      memset(&ev, 0, sizeof ev);
      ev.type = SDL_KEYDOWN;
      ev.key.keysym.sym = SDLK_RETURN;
      perfilsel_evento(&ev);
    }
    for (int i = 0; i < 10; i++) quadroMobile(mobFbo, MOB_W, MOB_H, 20u);
    assert(avatar_studio_aberto() == 1);
    assert(alvoSortear.w >= 48.0f);
    tocarMobile(alvoSortear.x + alvoSortear.w * 0.5f, alvoSortear.y + alvoSortear.h * 0.5f, MOB_W, MOB_H);
    quadroMobile(mobFbo, MOB_W, MOB_H, 20u);
    assert(avatar_studio_aberto() == 1);
    tocarMobile(alvoCancelar.x + alvoCancelar.w * 0.5f, alvoCancelar.y + alvoCancelar.h * 0.5f, MOB_W, MOB_H);
    quadroMobile(mobFbo, MOB_W, MOB_H, 20u);
    assert(!avatar_studio_aberto() && perfisedit_teste_camada() == 1);

    NvLook preservado;
    assert(avatar_store_carregar_receita(1, &preservado));
    assert(preservado.skin == 4 && preservado.cut == 1 && preservado.hair == 2);

    // 10b. Rolagem vertical por toque no Studio em viewport mobile menor (1080x1500):
    //      antes da rolagem Expressao fica abaixo do recorte; apos arrastar para cima,
    //      as fileiras inferiores sobem para a area visivel e permitem tocar Expressao!
    {
      const int SM_W = 1080, SM_H = 1500;
      GLuint smTex = 0, smFbo = 0;
      glGenTextures(1, &smTex);
      glBindTexture(GL_TEXTURE_2D, smTex);
      glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, SM_W, SM_H, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
      glGenFramebuffers(1, &smFbo);
      glBindFramebuffer(GL_FRAMEBUFFER, smFbo);
      glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, smTex, 0);
      assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);

      assert(avatar_store_salvar(1, avatar_kit_exemplo(0)) == 0); // face = 0 (Sorriso)
      layout_tela_definir(SM_W, SM_H);
      gfx_tamanho_alvo(SM_W, SM_H);
      ponteiro_teste_janela(SM_W, SM_H);

      {
        SDL_Event ev;
        memset(&ev, 0, sizeof ev);
        ev.type = SDL_KEYDOWN;
        ev.key.keysym.sym = SDLK_RETURN;
        perfilsel_evento(&ev);
      }
      for (int i = 0; i < 20; i++) quadroMobile(smFbo, SM_W, SM_H, 20u);
      assert(avatar_studio_aberto() == 1);

      // Antes da rolagem: Expressao (row 5) nao esta visivel; Acessorios (row 3) esta na metade inferior.
      int faceAntes = 0, achouGearAntes = 0;
      float gearYAntes = 0.0f;
      nAlvos = ponteiro_teste_lista(&alvos);
      for (int i = 0; i < nAlvos; i++) {
        if (!alvos[i].focar) continue;
        if (alvos[i].a == 5) faceAntes++;
        if (alvos[i].a == 3 && alvos[i].b == 0) {
          gearYAntes = alvos[i].y;
          achouGearAntes = 1;
        }
      }
      assert(faceAntes == 0);
      assert(achouGearAntes == 1);

      // Arraste vertical para cima dentro do corpo rolavel (y: 1120 -> 420).
      arrastarVerticalMobile((float)SM_W * 0.5f, 1120.0f, 420.0f, 12, SM_W, SM_H);
      for (int i = 0; i < 6; i++) quadroMobile(smFbo, SM_W, SM_H, 20u);

      // Apos a rolagem: Acessorios subiu >= 200 px, Expressao (3 pilulas) apareceu e e tocavel.
      int faceDepois = 0, achouGearDepois = 0, temFace2 = 0, temSmSalvar = 0;
      float gearYDepois = 0.0f;
      PonteiroAlvo alvoFace2 = {0}, alvoSmSalvar = {0};
      nAlvos = ponteiro_teste_lista(&alvos);
      for (int i = 0; i < nAlvos; i++) {
        const PonteiroAlvo *al = &alvos[i];
        if (!al->focar) continue;
        if (al->a == 3 && al->b == 0) {
          gearYDepois = al->y;
          achouGearDepois = 1;
        }
        if (al->a == 5) {
          assert(al->x >= 0.0f && al->x + al->w <= (float)SM_W + 0.01f);
          assert(al->y >= 0.0f && al->y + al->h <= 1362.0f);
          assert(al->h >= 48.0f);
          faceDepois++;
          if (al->b == 2) { alvoFace2 = *al; temFace2 = 1; }
        }
        if (al->a == 6 && al->b == 0) { alvoSmSalvar = *al; temSmSalvar = 1; }
      }
      assert(achouGearDepois == 1 && gearYDepois < gearYAntes - 200.0f);
      assert(faceDepois == AVATAR_KIT_FACE_N && temFace2 && temSmSalvar);

      // Toca Expressao -> Risada (face=2) e salva com Usar avatar.
      tocarMobile(alvoFace2.x + alvoFace2.w * 0.5f, alvoFace2.y + alvoFace2.h * 0.5f, SM_W, SM_H);
      quadroMobile(smFbo, SM_W, SM_H, 20u);
      tocarMobile(alvoSmSalvar.x + alvoSmSalvar.w * 0.5f, alvoSmSalvar.y + alvoSmSalvar.h * 0.5f, SM_W, SM_H);
      quadroMobile(smFbo, SM_W, SM_H, 20u);
      assert(!avatar_studio_aberto() && perfisedit_teste_camada() == 1);
      {
        NvLook salvoScroll;
        assert(avatar_store_carregar_receita(1, &salvoScroll) == 1);
        assert(salvoScroll.face == 2);
      }

      glBindFramebuffer(GL_FRAMEBUFFER, shot.fbo);
      glDeleteFramebuffers(1, &smFbo);
      glDeleteTextures(1, &smTex);
      assert(glGetError() == GL_NO_ERROR);
    }

    // Restaura contexto TV e libera FBO mobile.
    layout_modo_definir(0);
    layout_tela_definir(SHOT_W, SHOT_H);
    gfx_tamanho_alvo(SHOT_W, SHOT_H);
    ponteiro_teste_toque(0);
    ponteiro_teste_janela(0, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, shot.fbo);
    glDeleteFramebuffers(1, &mobFbo);
    glDeleteTextures(1, &mobTex);
    assert(glGetError() == GL_NO_ERROR);
  }

  perfisedit_fechar();
  avatar_store_liberar();
  p8_veu_liberar();
  fluxo00_shot_encerrar(shot);
  puts("perfis8_integracao: 10/10 capturas e invariantes PASS");
  return 0;
}
