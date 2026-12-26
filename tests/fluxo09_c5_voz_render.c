#include "fluxo00_shot_common.h"
#include "../src/ajustes.c"
#include "dados.h"
#include "gpunivel.h"
#include "farolvozestilo.h"
#include "qr.h"
#include <time.h>

/* GNU ld wraps only the services outside the Folha. Keep the real renderer,
 * QR encoder, state machine, normalization, typography, material and focus. */
#define NV_FV_RENDER 1
#define ajustes_animacoes_reduzidas __wrap_ajustes_animacoes_reduzidas
#define celular_disponivel __wrap_celular_disponivel
#define texto_sistema_voz_pelo_teclado __wrap_texto_sistema_voz_pelo_teclado
#define celular_abrir_digitar __wrap_celular_abrir_digitar
#define celular_fechar __wrap_celular_fechar
#define celular_estado __wrap_celular_estado
#define celular_conectado __wrap_celular_conectado
#define celular_url __wrap_celular_url
#define celular_pegar __wrap_celular_pegar
#define st_voz_disponivel __wrap_st_voz_disponivel
#define st_ime_disponivel __wrap_st_ime_disponivel
#define st_voz_iniciar __wrap_st_voz_iniciar
#define st_voz_teclado_inicial __wrap_st_voz_teclado_inicial
#define st_ime_abrir __wrap_st_ime_abrir
#define st_ime_tipo __wrap_st_ime_tipo
#define st_fechar __wrap_st_fechar
#define st_evento __wrap_st_evento
#define st_aviso __wrap_st_aviso
#define st_ler_valor __wrap_st_ler_valor
#define farolbusca_pedir __wrap_farolbusca_pedir
#define farolbusca_cancelar __wrap_farolbusca_cancelar
#define farolbusca_estado __wrap_farolbusca_estado
#define farolachaui_abrir_busca_geracao __wrap_farolachaui_abrir_busca_geracao
#include "fluxo09_c5_voz_core.c"
#ifdef NV_FV_RENDER_C4
#include "companionui.h"
#include "fluxo09_c5_voz_companion.h"
#endif

static const char *frase = "algo curto e engraçado para hoje à noite";
static const char *saida;
static Fluxo00Shot shot;
static GLuint fundo;
static int vidro;

const ContaPerfil *__wrap_perfis_item_ativo(void) {
  static const ContaPerfil p = { .nome = "Alex", .corHex = "#3C3272" };
  return &p;
}

time_t __wrap_time(time_t *out) {
  time_t t = 77580; /* 21:33 UTC */
  if (out) *out = t;
  return t;
}

static void atualizar(float dt, Uint32 clock) {
#ifdef NV_FV_RENDER_C4
  back = opened = 0;
  if (companionui_busca_atualizar(dt, clock, &opened, &back)) return;
#endif
  farolvozui_atualizar(dt, clock, &opened, &back);
}

static void abrirCelular(void) {
#ifdef NV_FV_RENDER_C4
  companionui_busca_reset();
#endif
  farolvozui_teste_modos(0, 0, 1);
  assert(farolvozui_abrir(5) && farolvozui_estado() == FV_QR);
}

#ifdef NV_FV_RENDER_C4
static void abrirCelularC4(int viaQr) {
  pareado = 1;
  abrirCelular();
  atualizar(1.0f, 1);
  assert(companionui_busca_ativa() && !qrOpen);
  if (viaQr) {
    gestoC4(SDLK_RIGHT);
    gestoC4(SDLK_RETURN);
    atualizar(1.0f, 1);
    assert(!companionui_busca_ativa() && qrOpen);
  }
}
#endif

/* E01, E05 e E06 têm a mesma transcrição e o mesmo alvo primário. Verifique
 * a saída do renderer sem reutilizar as medidas do código de produção. */
static int temAcento(int x, int y) {
  unsigned char pixel[4];
  float r, g, b;
  ajustes_acento(&r, &g, &b);
  glReadPixels(x, SHOT_H - 1 - y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
  assert(glGetError() == GL_NO_ERROR);
  return fabsf(pixel[0] - 255 * r) < 8 && fabsf(pixel[1] - 255 * g) < 8 &&
         fabsf(pixel[2] - 255 * b) < 8;
}

static void conferirTranscricao(const char *nome) {
  static unsigned char ouvindo[586 * 35 * 4];
  unsigned char atual[sizeof ouvindo];
  if (strcmp(nome, "E01") && strcmp(nome, "E05") && strcmp(nome, "E06")) return;
  assert(temAcento(1304, 239) && temAcento(1304, 292));
  assert(!temAcento(1304, 236) && !temAcento(1304, 296));
  assert(temAcento(1543, 266) && !temAcento(1549, 266));
  glReadPixels(1264, SHOT_H - 163 - 35, 586, 35, GL_RGBA, GL_UNSIGNED_BYTE, atual);
  assert(glGetError() == GL_NO_ERROR);
  if (!strcmp(nome, "E01")) memcpy(ouvindo, atual, sizeof atual);
  else assert(!memcmp(ouvindo, atual, sizeof atual));
}

static void salvar(const char *nome, Uint32 clock) {
  int passadas = 0;
  for (int i = 0; i < 5; i++) {
    fluxo00_shot_quadro(shot, clock);
    gfx_rect((GfxRect){0, 0, SHOT_W, SHOT_H}, fundo, GFX_SNAP, 0, 0, 0, 0, 0, 0, 0, 1);
    if (i == 0) gfx_modal_blur_invalidar();
#ifdef NV_FV_RENDER_C4
    if (companionui_busca_folha()) companionui_busca_desenhar(clock, 1.0f);
    else
#endif
      farolvozui_desenhar(0, 0, 1.0f, clock);
    assert(gfx_modal_blur_passadas <= (vidro ? 2 : 0));
    passadas += gfx_modal_blur_passadas;
  }
  assert(passadas == (vidro ? 2 : 0));
  conferirTranscricao(nome);
  char caminho[1024];
  int n = snprintf(caminho, sizeof caminho, "%s/%s-%s.png", saida, nome, vidro ? "G" : "S");
  assert(n > 0 && (size_t)n < sizeof caminho);
  fluxo00_shot_png(shot, caminho);
  puts(caminho);
}

static void ouvir(void) {
  farolvozui_teste_modos(1, 0, 0);
  assert(farolvozui_abrir(5) && farolvozui_estado() == FV_OUVINDO);
  stText = frase;
  stResult = ST_TEXTO;
  atualizar(0, 0);
  assert(!strcmp(farolvozui_parcial(), frase));
}

static void revisar(Uint32 clock) {
  stResult = ST_FIM;
  atualizar(0, clock);
  assert(farolvozui_estado() == FV_REVISAO && !strcmp(farolvozui_frase(), frase));
}

static void buscar(void) {
  int antes = posts;
  tecla(SDLK_RETURN, 0);
  assert(farolvozui_estado() == FV_BUSCANDO && posts == antes + 1);
}

static void quadrosPulso(const char *nome) {
  static const char *sufixos[] = {"045", "072", "100", "RM"};
  static const Uint32 tempo[] = {1000, 506, 0, 1500};
#ifdef NV_FV_RENDER_C4
  int c4 = companionui_busca_folha(), viaQr = c4 && !companionui_busca_ativa();
#endif
  for (int i = 0; i < 4; i++) {
    char id[48];
    rm = i == 3;
#ifdef NV_FV_RENDER_C4
    if (c4 && rm) abrirCelularC4(viaQr);
#endif
    static const float opacidades[] = {0.45f, 0.72f, 1.0f, 0.66f};
    assert(fabsf(modal21_pulso(tempo[i], rm) - opacidades[i]) < 0.001f);
    snprintf(id, sizeof id, "A6-%s-%s", nome, sufixos[i]);
    salvar(id, tempo[i]);
  }
  rm = 0;
#ifdef NV_FV_RENDER_C4
  if (c4) abrirCelularC4(viaQr);
#endif
}

static void quadrosT5(int segundo) {
  const char *nome = segundo ? "T5b" : "T5a";
  const char *sufixos[] = { "00", "50", "100" };
  for (int reduzido = 0; reduzido < 2; reduzido++) {
    rm = reduzido;
    ouvir();
    if (segundo) {
      revisar(0);
      atualizar(0.160f, 160);
      buscar();
    } else revisar(0);
    if (reduzido) {
      char id[24];
      snprintf(id, sizeof id, "%s-RM", nome);
      salvar(id, 0);
    } else {
      for (int i = 0; i < 3; i++) {
        char id[24];
        Uint32 clock = (Uint32)(i * 80);
        if (i) atualizar(0.080f, clock);
        snprintf(id, sizeof id, "%s-%s", nome, sufixos[i]);
        salvar(id, clock);
      }
    }
    tecla(SDLK_ESCAPE, 0);
    assert(back && !farolvozui_ativo() && !farolvozui_frase()[0]);
  }
  rm = 0;
}

static void conferirSimbolo(int borda) {
  enum { LADO = 198, ESQUERDA = 1264, TOPO = 160 };
  unsigned char pixels[LADO][LADO][4];
  glReadPixels(ESQUERDA, SHOT_H - TOPO - LADO, LADO, LADO,
               GL_RGBA, GL_UNSIGNED_BYTE, pixels);
  assert(glGetError() == GL_NO_ERROR);
  Qr q;
  assert(qr_gerar(&q, "http://192.0.2.1:47802/abcd4821"));
  float passo = (float)(LADO - 2 * borda) / (q.lado + 8);
  for (int i = -4; i < q.lado + 4; i++) {
    for (int j = -4; j < q.lado + 4; j++) {
      int x = borda + (int)((i + 4.5f) * passo);
      int y = borda + (int)((j + 4.5f) * passo);
      int escuro = i >= 0 && i < q.lado && j >= 0 && j < q.lado && qr_modulo(&q, i, j);
      assert(escuro ? pixels[LADO - 1 - y][x][0] < 16 : pixels[LADO - 1 - y][x][0] > 238);
    }
  }
}

static void estados(void) {
  ouvir();
  salvar("E01", 1000);
  quadrosPulso("E01");

  samsung = 1;
  farolvozui_teste_modos(-1, -1, 0);
  assert(farolvozui_abrir(5) && farolvozui_estado() == FV_DIGITANDO);
  assert(farolvozui_foco() == FV_FOCO_FALAR);
  salvar("E02", 1000);
  samsung = 0;

  int borda = 2;
#ifdef NV_FV_RENDER_C4
  abrirCelularC4(0);
  salvar("E03a", 424);
  quadrosPulso("E03a");
  gestoC4(SDLK_RIGHT);
  gestoC4(SDLK_RETURN);
  atualizar(1.0f, 1);
  assert(!companionui_busca_ativa());
  borda = (int)ceilf(NV_R_BADGE * 0.3f);
#else
  abrirCelular();
#endif
  assert(farolvozui_estado() == FV_QR && qrOpen);
  salvar("E03", 424);
  conferirSimbolo(borda);
  quadrosPulso("E03");
  atualizar(0, 1);
  atualizar(0, 20000);
  assert(farolvozui_foco() == FV_FOCO_VOLTAR);
  atualizar(0, 20001);
  assert(farolvozui_foco() == FV_FOCO_FALAR && qrOpen);
  salvar("E04", 1000);
  conferirSimbolo(2);
  int antes = qrStarts;
  tecla(SDLK_RETURN, 0);
  assert(farolvozui_modo_atual() == FV_MODO_QR && qrStarts == antes + 1);

  ouvir();
  revisar(1000);
  atualizar(0.160f, 1160);
  salvar("E05", 1000);
  buscar();
  atualizar(0.160f, 1320);
  salvar("E06", 424);
  quadrosPulso("E06");
  quadrosT5(0);
  quadrosT5(1);
}

int main(void) {
  saida = getenv("FV_STAGE");
  const char *bg = getenv("FV_BG"), *dados = getenv("NUVIO_DADOS");
  assert(saida && bg && dados);
  setenv("TZ", "UTC", 1);
  tzset();
  dados_iniciar(dados);
  shot = fluxo00_shot_iniciar("F09 C5 · voz");
  layout_tela_definir(SHOT_W, SHOT_H);
  gfx_icones_dir("deploy/app/art");
  ajustes_recursos("deploy/app/art");
  snprintf(dirAjustes, sizeof dirAjustes, "%s", dados);
  ajustes_iniciar();
  gpun_definir_nivel(0);
  valor[AJ_VIDRO_FOSCO] = 1;
  valor[AJ_VIDRO_QUALIDADE] = 2;
  valor[AJ_VIDRO_CONTORNO] = 0;
  valor[AJ_TEMA] = AJ_TEMA_SEGURO;
  ajustes_acento_entrada(1);
  valor[AJ_IDIOMA] = IDIOMA_PT + 1;
  for (int i = 0; !fundo && i < 180; i++) {
    fluxo00_shot_quadro(shot, 0);
    fundo = tex_obter_larg(bg, SHOT_W);
    SDL_Delay(8);
  }
  assert(fundo);
#ifdef NV_FV_RENDER_C4
  provarComposicao();
  if (getenv("FV_SO_COMPOSICAO")) {
    fluxo00_shot_fechar(shot);
    return 0;
  }
#endif
  for (vidro = 1; vidro >= 0; vidro--) {
    ajustes_definir_vidro(vidro);
    estados();
  }
  farolvozui_reset();
  fluxo00_shot_fechar(shot);
  return 0;
}
