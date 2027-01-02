// Captura do Resolver em um FBO 1080p com o mesmo desenho e eventos do app.
#include "ajustes.h"
#include "dados.h"
#include "fluxo00_shot_common.h"
#include "idiomacod.h"
#include "resolver.h"
#include <time.h>

#ifdef F09_C5_DIAGNOSTICO
#include "streams.h"
#include "farolsonda.h"
#include "farolenvioui.h"
void resolver_shot_rede(const int mbps[24], const int pausas[24], int primeiroMs);
void resolver_shot_arte(const char *arte);
void resolver_shot_fonte(const char *origem, int latencia, int alturaAlternativa, int quadrosPerdidos);
#endif

#ifndef NV_SHOT_HOOKS
#include "app.h"
#include "farolconsent.h"
#include "novidades20.h"
#endif

#ifdef NV_SHOT_HOOKS
void resolver_shot_contexto(const char *titulo, const char *hora, const char *inicial);
#endif

static Uint32 quadro;
static int tempo_exato_ms = -1;
static GLuint fundo;
static FILE *estados;
#ifndef NV_SHOT_HOOKS
static int guia, fundo_opacidade = -1;
#endif

static GLuint carregar_fundo(const char *arquivo) {
  SDL_Surface *original = IMG_Load(arquivo);
  if (!original) fprintf(stderr, "%s: %s\n", arquivo, IMG_GetError());
  assert(original && original->w == SHOT_W && original->h == SHOT_H);
  SDL_Surface *rgba = SDL_ConvertSurfaceFormat(original, SDL_PIXELFORMAT_RGBA32, 0);
  SDL_FreeSurface(original);
  assert(rgba && rgba->pitch == SHOT_W * 4);
  GLuint tex;
  glGenTextures(1, &tex);
  glBindTexture(GL_TEXTURE_2D, tex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, SHOT_W, SHOT_H, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba->pixels);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  gfx_tex_esquecer(0);
  SDL_FreeSurface(rgba);
  return tex;
}

static Uint32 tempo(void) {
  return tempo_exato_ms < 0 ? quadro * 1000u / 60u : (Uint32)tempo_exato_ms;
}

static void desenhar(Fluxo00Shot shot, float dt) {
  SDL_PumpEvents();
  resolver_atualizar(dt, tempo());
#ifndef NV_SHOT_HOOKS
  if (guia) novidades20_atualizar(dt, tempo());
#endif
  glClearColor(0.06f, 0.08f, 0.10f, 1.0f);
  fluxo00_shot_quadro(shot, tempo());
#ifndef NV_SHOT_HOOKS
  if (fundo_opacidade >= 0) {
    float tom = fundo_opacidade;
    gfx_cor((GfxRect){0, 0, SHOT_W, SHOT_H}, 0, tom, tom, tom, 1);
  } else
#endif
  if (fundo) {
    gfx_rect((GfxRect){0, 0, SHOT_W, SHOT_H}, fundo, GFX_SNAP, 0, 0, 0, 0, 0, 0, 0, 1);
  } else {
    // Fundo sintético do harness Farol para o baseline enquanto o fundo limpo chega.
    gfx_cor((GfxRect){200, 300, 600, 400}, 0, 0.02f, 0.35f, 0.55f, 1);
    for (int i = 0; i < 12; i++)
      gfx_cor((GfxRect){960 + i * 70, 700, 60, 160}, 0, 0.04f, 0.12f + 0.06f * i, 0.2f, 0.9f);
  }
#ifndef NV_SHOT_HOOKS
  if (guia) {
    if (resolver_aberto()) app_desenhar(tempo());
    else novidades20_desenhar(tempo());
    return;
  }
#endif
  resolver_desenhar(tempo());
}

static void avancar(Fluxo00Shot shot, unsigned n) {
  for (unsigned i = 0; i < n; i++) {
    quadro++;
    desenhar(shot, 1.0f / 60.0f);
  }
}

#if !defined(NV_SHOT_HOOKS) || defined(F09_C5_DIAGNOSTICO)
static void teclado(SDL_Keycode tecla) {
  void (*evento_fn)(const SDL_Event *) = resolver_evento;
#ifndef NV_SHOT_HOOKS
  if (guia) evento_fn = app_evento;
#endif
  SDL_Event evento = {0};
  evento.type = SDL_KEYDOWN;
  evento.key.keysym.sym = tecla;
  evento_fn(&evento);
  evento.type = SDL_KEYUP;
  evento_fn(&evento);
}
#endif

static const char *fase_nome(void) {
  switch (resolver_fase()) {
    case RESOLVER_FASE_SINTOMA: return "sintoma";
    case RESOLVER_FASE_CADEIA: return "cadeia";
    case RESOLVER_FASE_ENVIO: return "envio";
    case RESOLVER_FASE_VEREDITO: return "veredito";
    default: return "outra";
  }
}

static void registrar(const char *nome, int desde_ok) {
  int guia_foco = -1;
#ifndef NV_SHOT_HOOKS
  if (guia && novidades20_aberto()) guia_foco = novidades20_foco();
#endif
  fprintf(estados, "%s\t%u\t%d\t%d\t%s\t%d\t%d\t%.3f\t%d\t%d\t%d\t%d\t%.2f\t%d\t%s\n", nome, tempo(),
          desde_ok, resolver_aberto(), fase_nome(), resolver_foco(), resolver_sintoma(),
          resolver_luz(), resolver_testando(), resolver_teste_veredito(),
          resolver_enviados_n(), guia_foco, resolver_escala(), ajustes_animacoes_reduzidas(),
          resolver_fase() == RESOLVER_FASE_VEREDITO ? resolver_teste_titulo() : "");
}

static void capturar(Fluxo00Shot shot, const char *saida, const char *nome, int desde_ok) {
  char caminho[1024];
  int n = snprintf(caminho, sizeof caminho, "%s/%s.png", saida, nome);
  assert(n > 0 && n < (int)sizeof caminho);
  fluxo00_shot_png(shot, caminho);
  registrar(nome, desde_ok);
}

static void configurar_ajustes(int reduzida) {
  char config[160];
  int n = snprintf(config, sizeof config, "idioma 0\nperformanceAutoVersaoLocal 1\nanimacoes %d\n"
                   "tamanhoUiLocal 0\nescalaTextoVersaoLocal 1\nescalaTextoLocal 2\n", reduzida);
  assert(n > 0 && n < (int)sizeof config);
  assert(dados_gravar("ajustes.txt", config));
  ajustes_dir(getenv("NUVIO_DADOS"));
  assert(ajustes_idioma() == IDIOMA_PT && ajustes_animacoes_reduzidas() == reduzida);
  assert(ajustes_tamanho_ui() == 1.0f && ajustes_escala_texto() == 1.0f);
}

static void abrir(int vidro, const ResolverFatos *fatos, const FarolFatos *farol) {
  resolver_fechar();
  resolver_teste_esquecer();
  resolverregra_falha_limpar();
  ajustes_definir_vidro(vidro);
  assert(ajustes_vidro() == vidro);
  resolver_teste_fatos(fatos);
  resolver_teste_fatos_farol(farol);
  if (fatos->haFalha)
    resolverregra_falha_registrar(RES_T_FONTE, "A fonte não respondeu a tempo.",
                                 "Tente outra fonte.", "Dune: Part Two", (long)time(NULL) - 30);
  quadro = 0;
  tempo_exato_ms = -1;
#ifdef NV_SHOT_HOOKS
  resolver_shot_contexto("Dune: Part Two · 4K via AIOStreams", "21:33", "A");
#endif
  resolver_abrir_diagnostico();
  assert(resolver_aberto() && resolver_fase() == RESOLVER_FASE_SINTOMA);
  assert(resolver_escala() == 1.0f);
}

#if !defined(NV_SHOT_HOOKS) || defined(F09_C5_DIAGNOSTICO)
static void ate_veredito(Fluxo00Shot shot) {
  unsigned limite = quadro + 390;
  while (resolver_fase() == RESOLVER_FASE_CADEIA && quadro < limite)
    avancar(shot, 1);
  assert(resolver_fase() == RESOLVER_FASE_VEREDITO);
}
#endif

#ifndef NV_SHOT_HOOKS
static void medir_opacidade(Fluxo00Shot shot, const char *material) {
  const float escala = resolver_escala();
  const int x = (int)(SHOT_W * 0.5f + (1700.0f - SHOT_W * 0.5f) * escala);
  const int y = (int)(SHOT_H * 0.5f + (330.0f - SHOT_H * 0.5f) * escala);
  unsigned char rgb[2][4];
  for (int tom = 0; tom <= 1; tom++) {
    fundo_opacidade = tom;
    desenhar(shot, 0.0f);
    // Interior do painel do veredito da base, fora do texto e das bordas.
    glReadPixels(x, SHOT_H - 1 - y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, rgb[tom]);
    assert(glGetError() == GL_NO_ERROR);
  }
  fundo_opacidade = -1;
  fprintf(estados, "# B10-%s pixel(%d,%d) fundo preto=%u,%u,%u branco=%u,%u,%u\n",
          material, x, y, rgb[0][0], rgb[0][1], rgb[0][2], rgb[1][0], rgb[1][1], rgb[1][2]);
}

static void baseline(Fluxo00Shot shot, const char *saida) {
  ResolverFatos fatos = {.addonsQtd = 0};
  FarolFatos farol;
  farolregra_fatos_iniciar(&farol);
  farol.addonsQtd = 0;
  for (int vidro = 1; vidro >= 0; vidro--) {
    const char *material = vidro ? "vidro" : "solido";
    static const char *const casos[] = {"B6", "B10", "B12", "B1"};
    for (unsigned caso = 0; caso < sizeof casos / sizeof casos[0]; caso++) {
      char nome[100];
      if (!strcmp(casos[caso], "B1")) {
        guia = 1;
        novidades20_abrir(0);
        avancar(shot, 40);
        assert(novidades20_aberto());
        snprintf(nome, sizeof nome, "B1-%s-guia", material);
        capturar(shot, saida, nome, -1);
      }
      abrir(vidro, &fatos, &farol);
      assert(resolver_foco() == RES_S_NAO_COMECA);
      avancar(shot, 40);
      int veredito_primeiro_ok = !strcmp(casos[caso], "B12");
      if (veredito_primeiro_ok) {
        teclado(SDLK_RETURN);  // Escolhe o sintoma e deixa a cadeia terminar sozinha.
        registrar("B12-escolha-sintoma", -1);
        ate_veredito(shot);
        assert(resolver_foco() == RESOLVER_B_PRINC &&
               resolver_teste_prim() == FAROL_A_ABRIR_FONTES);
        avancar(shot, 12);
      }
      snprintf(nome, sizeof nome, "%s-%s-sem-ok", casos[caso], material);
      capturar(shot, saida, nome, -1);
      int inicio = (int)tempo();
      int foco_guia = guia ? novidades20_foco() : -1;
      teclado(SDLK_RETURN);
      snprintf(nome, sizeof nome, "%s-%s-primeiro-ok", casos[caso], material);
      registrar(nome, 0);
      if (veredito_primeiro_ok) {
        int aberto = resolver_aberto();
        int pedido = resolver_pedido();
        fprintf(estados, "# B12-%s primeiro OK no veredito: aberto=%d pedido=%d (FONTES=%d)\n",
                material, aberto, pedido, RESOLVER_PEDIU_FONTES);
      } else {
        assert(resolver_fase() == RESOLVER_FASE_CADEIA || resolver_fase() == RESOLVER_FASE_VEREDITO);
        if (guia) assert(novidades20_aberto() && novidades20_foco() == foco_guia);
      }
      avancar(shot, 6);
      snprintf(nome, sizeof nome, "%s-%s-com-ok", casos[caso], material);
      capturar(shot, saida, nome, (int)tempo() - inicio);
      if (!veredito_primeiro_ok) {
        ate_veredito(shot);
        snprintf(nome, sizeof nome, "%s-%s-veredito-entra", casos[caso], material);
        registrar(nome, (int)tempo() - inicio);
        avancar(shot, 12);
        snprintf(nome, sizeof nome, "%s-%s-veredito", casos[caso], material);
        capturar(shot, saida, nome, (int)tempo() - inicio);
        if (!strcmp(casos[caso], "B10")) medir_opacidade(shot, material);
      }
      if (guia) {
        // Voltar fecha primeiro o veredito e depois o Farol. O guia recupera as teclas.
        teclado(SDLK_ESCAPE);
        teclado(SDLK_ESCAPE);
        assert(!resolver_aberto() && novidades20_aberto());
        teclado(SDLK_RIGHT);
        assert(novidades20_foco() != foco_guia);
        snprintf(nome, sizeof nome, "B1-%s-guia-recebeu-direita", material);
        registrar(nome, (int)tempo() - inicio);
        guia = 0;
      }
    }
    // Segunda origem para a comparação do kicker do Farol (Ajuda vs. Diagnóstico).
    resolver_fechar();
    assert(farolconsent_definir(FAROL_CONSENT_SO_TV));
    resolver_abrir();
    assert(resolver_aberto() && resolver_fase() == RESOLVER_FASE_SINTOMA);
    quadro = 0;
    avancar(shot, 40);
    char nome[100];
    snprintf(nome, sizeof nome, "B6-%s-origem-ajuda", material);
    capturar(shot, saida, nome, -1);
    resolver_fechar();
  }
}
#endif

#ifdef NV_SHOT_HOOKS
static void assentar_recursos(Fluxo00Shot shot) {
  int estavel = 0;
  for (int i = 0; i < 50 && estavel < 3; i++) {
    int recusadas = txt_pendentes, texturas;
    desenhar(shot, 0.0f);
    tex_estatisticas(NULL, &texturas, NULL, NULL, NULL);
    estavel = txt_pendentes == recusadas && !texturas ? estavel + 1 : 0;
    SDL_Delay(4);
  }
  assert(estavel == 3);
}
#endif

#ifdef NV_SHOT_HOOKS
static void sn01(Fluxo00Shot shot, const char *saida) {
  ResolverFatos fatos = {.addonsQtd = 3};
  FarolFatos farol;
  farolregra_fatos_iniciar(&farol);
  farol.addonsQtd = 3;
  for (int vidro = 1; vidro >= 0; vidro--) {
    abrir(vidro, &fatos, &farol);
    int inicial = resolver_foco();
    assert(inicial == RES_S_NAO_COMECA);
    avancar(shot, 60);
    assert(resolver_fase() == RESOLVER_FASE_SINTOMA && resolver_foco() == inicial);
    assentar_recursos(shot);
    capturar(shot, saida, vidro ? "app-SN01-vidro" : "app-SN01-solido", -1);
  }
}
#endif

#ifdef F09_C5_DIAGNOSTICO
static void foto_estado(Fluxo00Shot shot, const char *saida, const char *estado, int vidro, int ms) {
  char nome[80];
  snprintf(nome, sizeof nome, "app-%s-%s", estado, vidro ? "vidro" : "solido");
  assert(resolver_aberto() && resolver_escala() == 1.0f);
  // Drena texto e uploads sem adiantar o relógio da cena.
  assentar_recursos(shot);
  capturar(shot, saida, nome, ms);
}

static int iniciar_sintoma(Fluxo00Shot shot, int vidro, int sintoma,
                           const ResolverFatos *fatos, const FarolFatos *farol) {
  abrir(vidro, fatos, farol);
  avancar(shot, 40);
  assert(stream_atual() < 0 && resolver_foco() == RES_S_NAO_COMECA);
  if (sintoma == RES_S_TRAVA) teclado(SDLK_DOWN);
  assert(resolver_foco() == sintoma);
  teclado(SDLK_RETURN);
  assert(resolver_sintoma() == sintoma && !resolver_testando());
  return (int)tempo();
}

static void preparar_rede(Fluxo00Shot shot, int vidro, const ResolverFatos *fatos,
                          const FarolFatos *farol) {
  static const int mbps[24] = {24, 27, 29, 26, 19, 8, 4, 15, 23, 25, 20, 10,
                               4, 10, 18, 22, 17, 7, 4, 9, 12, 10, 8, 9};
  static const int pausas[24] = {[6] = 1, [12] = 1, [18] = 1};
  iniciar_sintoma(shot, vidro, RES_S_TRAVA, fatos, farol);
  resolver_shot_fonte("AIOStreams", 210, 1080, 0);
  ate_veredito(shot);
  resolver_shot_fonte("AIOStreams", 210, 1080, 0);
  // A coleta de produção roda na entrada do veredito. Injeta a série depois dela.
  resolver_shot_rede(mbps, pausas, 30000);
  const char *arte = "/inputs/dune-part-two-hero.jpg";
  resolver_shot_arte(arte);
  for (int i = 0; i < 80 && !tex_obter_palco(arte); i++) {
    desenhar(shot, 0);
    SDL_Delay(4);
  }
  assert(tex_obter_palco(arte));
  assert(!resolver_testando() && resolver_teste_veredito() == FAROL_C_REDE_CURTA);
}

static int player_simulado;
int __real_player_aberto(void);
int __wrap_player_aberto(void) { return player_simulado || __real_player_aberto(); }

static void provar_atalhos(int vidro) {
  assert(resolver_foco() == RESOLVER_B_PRINC);
  player_simulado = 1;
  teclado(SDLK_RIGHT);
  assert(resolver_foco() == RESOLVER_B_SEC);
  teclado(SDLK_RIGHT);
  teclado(SDLK_RIGHT);
  assert(resolver_foco() == RESOLVER_B_ENVIAR);
  player_simulado = 0;
  teclado(SDLK_LEFT);
  if (vidro) teclado(SDLK_LEFT);
  teclado(SDLK_RETURN);
  int pedido = resolver_pedido();
  assert(!resolver_aberto());
  assert(pedido == (vidro ? RESOLVER_PEDIU_DIAGNOSTICO : RESOLVER_PEDIU_VELOCIDADE));
  fprintf(estados, "# SN03 com player pula os dois atalhos, sem player pedido=%d\n", pedido);
}

static void avancar_t6(Fluxo00Shot shot) {
  for (int i = 0; i < 5; i++) {
    tempo_exato_ms += 16;
    desenhar(shot, 0.016f);
  }
}

static void prova_b12(Fluxo00Shot shot, const char *saida, int vidro) {
  char nome[80];
  const char *material = vidro ? "vidro" : "solido";
  assert(resolver_fase() == RESOLVER_FASE_VEREDITO && resolver_foco() == RESOLVER_B_PRINC);
  assert(resolver_teste_prim() == FAROL_A_FONTE_MENOR);
  assert(resolver_pedido() == RESOLVER_PEDIU_NADA);
  snprintf(nome, sizeof nome, "B12-depois-%s-sem-ok", material);
  capturar(shot, saida, nome, -1);
  teclado(SDLK_RETURN);
  int pedido = resolver_pedido();
  int acao = resolver_pedido_acao();
  fprintf(estados, "# B12-%s primeiro OK: aberto=%d pedido=%d acao=%d\n",
          material, resolver_aberto(), pedido, acao);
  assert(!resolver_aberto() && pedido == RESOLVER_PEDIU_FAROL && acao == FAROL_A_FONTE_MENOR);
  for (int i = 0; i < 18; i++) {
    tempo_exato_ms += 16;
    desenhar(shot, 0.016f);
  }
  snprintf(nome, sizeof nome, "B12-depois-%s-com-ok", material);
  capturar(shot, saida, nome, 288);
}

// Para B12, o transporte da sonda é substituído no link. As capturas de
// SN02–04 e T6 seguem pelo caminho normal, com a lista de fontes vazia.
static int sonda_fixture, sonda_fixture_pronta;
int __real_farolsonda_iniciar(const char *url, const char *const *cabecalhos);
int __real_farolsonda_estado(FarolSonda *out);

int __wrap_farolsonda_iniciar(const char *url, const char *const *cabecalhos) {
  if (!sonda_fixture) return __real_farolsonda_iniciar(url, cabecalhos);
  sonda_fixture_pronta = 0;
  return 1;
}

int __wrap_farolsonda_estado(FarolSonda *out) {
  if (!sonda_fixture) return __real_farolsonda_estado(out);
  if (out) *out = (FarolSonda){.http = 206, .range = 206, .ttfb_ms = 210};
  return sonda_fixture_pronta;
}

static void b12_apos_sonda(Fluxo00Shot shot, const char *saida, int vidro,
                           const ResolverFatos *fatos, const FarolFatos *rede) {
  abrir(vidro, fatos, rede);
  avancar(shot, 40);
  teclado(SDLK_DOWN);
  assert(resolver_foco() == RES_S_TRAVA);
  sonda_fixture_pronta = 1;
  sonda_fixture = 1;
  teclado(SDLK_RETURN);
  assert(resolver_fase() == RESOLVER_FASE_CADEIA && resolver_testando());
  avancar(shot, 30);
  assert(resolver_fase() == RESOLVER_FASE_CADEIA && resolver_testando());
  fprintf(estados, "# B12-%s sonda simulada em andamento aos %u ms\n",
          vidro ? "vidro" : "solido", tempo());
  sonda_fixture_pronta = 1;
  ate_veredito(shot);
  assert(!resolver_testando());
  sonda_fixture = 0;
  tempo_exato_ms = (int)tempo();
  avancar_t6(shot);
  avancar_t6(shot);
  assentar_recursos(shot);
  prova_b12(shot, saida, vidro);
}

static void prova_enviados(Fluxo00Shot shot, const char *saida, int vidro,
                           const ResolverFatos *fatos, const FarolFatos *farol) {
  char nome[80];
  const char *material = vidro ? "vidro" : "solido";
  abrir(vidro, fatos, farol);
  avancar(shot, 40);
  for (int i = 0; i < 4 && resolver_foco() != RESOLVER_B_LISTA; i++) {
    if (resolver_foco() == RESOLVER_B_ENVIAR) teclado(SDLK_RIGHT);
    else teclado(SDLK_DOWN);
  }
  assert(resolver_foco() == RESOLVER_B_LISTA);
  teclado(SDLK_RETURN);
  assert(resolver_fase() == RESOLVER_FASE_ENVIO && farolenvioui_ativo());
  assert(farolenvioui_tela() == FEUI_LISTA_ENVIADOS);
  avancar(shot, 40);
  assentar_recursos(shot);
  snprintf(nome, sizeof nome, "SN01-enviados-%s-aberto", material);
  capturar(shot, saida, nome, -1);
  teclado(SDLK_ESCAPE);
  avancar(shot, 40);
  assert(resolver_aberto() && resolver_fase() == RESOLVER_FASE_SINTOMA && !farolenvioui_ativo());
  assert(resolver_foco() == RESOLVER_B_LISTA);
  assentar_recursos(shot);
  snprintf(nome, sizeof nome, "SN01-enviados-%s-volta", material);
  capturar(shot, saida, nome, -1);
}

static void diagnostico(Fluxo00Shot shot, const char *saida) {
  const ResolverFatos fatos = {.addonsQtd = 3};
  const ResolverFatos sem_saida = {.addonsQtd = 3, .addonsMotivo = "Falha"};
  FarolFatos testando, rede, erro;
  farolregra_fatos_iniciar(&testando);
  testando.addonsQtd = 3;
  testando.addonsMudos = 2;
  testando.vazaoMbps = 38;
  farolregra_fatos_iniciar(&rede);
  rede.addonsQtd = 3;
  rede.paradas5min = 3;
  rede.vazaoMbps = 8;
  rede.fonteMbps = 25;
  rede.temFonteMenor = rede.temOutraFonte = 1;
  farolregra_fatos_iniciar(&erro);
  erro.addonsQtd = 3;
  erro.addonsMotivo = 1;
  erro.addonsMudos = 0;
  erro.vazaoMbps = 38;

  for (int vidro = 1; vidro >= 0; vidro--) {
    configurar_ajustes(0);
    int inicio = iniciar_sintoma(shot, vidro, RES_S_NAO_COMECA, &fatos, &testando);
    resolver_shot_fonte("AIOStreams", 42, 1080, 0);
    avancar(shot, 36);
    assert((int)tempo() - inicio == 600);
    assert(resolver_fase() == RESOLVER_FASE_CADEIA && !resolver_testando());
    foto_estado(shot, saida, "SN02", vidro, 600);

    preparar_rede(shot, vidro, &fatos, &rede);
    tempo_exato_ms = (int)tempo();
    foto_estado(shot, saida, "T6-000", vidro, 0);
    avancar_t6(shot);
    foto_estado(shot, saida, "T6-080", vidro, 80);
    avancar_t6(shot);
    foto_estado(shot, saida, "T6-160", vidro, 160);
    for (int i = 0; i < 3; i++) avancar_t6(shot);
    foto_estado(shot, saida, "SN03", vidro, 400);
    provar_atalhos(vidro);

    inicio = iniciar_sintoma(shot, vidro, RES_S_NAO_COMECA, &sem_saida, &erro);
    resolver_shot_contexto("Dune: Part Two", "21:33", "A");
    ate_veredito(shot);
    avancar(shot, 12);
    assert(!resolver_testando() && resolver_fase() == RESOLVER_FASE_VEREDITO);
    foto_estado(shot, saida, "SN04", vidro, (int)tempo() - inicio);

    configurar_ajustes(1);
    preparar_rede(shot, vidro, &fatos, &rede);
    desenhar(shot, 0.0f);
    foto_estado(shot, saida, "T6-RM", vidro, 0);

    configurar_ajustes(0);
    b12_apos_sonda(shot, saida, vidro, &fatos, &rede);
    prova_enviados(shot, saida, vidro, &fatos, &testando);
  }
}
#endif

int main(int argc, char **argv) {
  const char *dados = getenv("NUVIO_DADOS");
  assert(argc == 2 && dados && *dados);
  dados_iniciar(dados);
  configurar_ajustes(0);
  Fluxo00Shot shot = fluxo00_shot_iniciar("Fluxo 09 C5 · Sintoma");
  char arte[4096];
  assert(realpath("deploy/app/art", arte));
  gfx_icones_dir(arte);
#ifndef NV_SHOT_HOOKS
  novidades20_dir(arte);
#endif
  const char *fundo_caminho = getenv("F09_C5_FUNDO");
#ifdef NV_SHOT_HOOKS
  assert(fundo_caminho && *fundo_caminho);
#endif
  if (fundo_caminho && *fundo_caminho) fundo = carregar_fundo(fundo_caminho);
  char log[1024];
  int n = snprintf(log, sizeof log, "%s/estados.tsv", argv[1]);
  assert(n > 0 && n < (int)sizeof log);
  estados = fopen(log, "w");
  assert(estados);
  fputs("amostra\tt_abertura_ms\tt_evento_ms\taberto\tfase\tfoco\tsintoma\tluz\tsonda\tveredito\tenviados\tfoco_guia\tescala\tmov_reduzido\ttitulo\n", estados);
#ifndef NV_SHOT_HOOKS
  baseline(shot, argv[1]);
#elif defined(F09_C5_DIAGNOSTICO)
  const char *com_sn01 = getenv("F09_C5_COM_SN01");
  if (com_sn01 && *com_sn01) sn01(shot, argv[1]);
  diagnostico(shot, argv[1]);
#else
  sn01(shot, argv[1]);
#endif
  assert(!fclose(estados));
  if (fundo) glDeleteTextures(1, &fundo);
  tex_encerrar();
  txt_encerrar();
  gfx_encerrar();
  fluxo00_shot_fechar(shot);
  IMG_Quit();
  SDL_Quit();
  return 0;
}
