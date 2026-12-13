// Fluxo 10, lote 2. tests/f10_lote2_shot.sh aceita os mesmos argumentos.
// Binário a partir da raiz, com NUVIO_DADOS temporário e exclusivo:
//   f10-shot SAIDA FUNDOS                    # P-01 a P-23, Vidro e Sólido
//   f10-shot SAIDA FUNDOS --pose 12           # só o checkpoint P6b
//   f10-shot SAIDA FUNDOS --motion [M1c]      # D27, normal e reduzido, ambos os materiais
// FUNDOS contém severance-hero.jpg (componentes2.lib-assets-2/f01) e,
// para P-12, os P3-pausa-sem-ilha-pt-* do F11.
// --motion requer ffmpeg com libx264. Tempo simulado a 60 Hz, sem medir a GPU.
#ifdef NDEBUG
#error O harness de captura requer asserts habilitados
#endif
#define _GNU_SOURCE
#define NV_REC_URL "http://fixture.invalid"
#include "../src/juntos.c"
#include "ajustes.h"
#include "anim.h"
#include "badges.h"
#include "catalogo.h"
#include "dados.h"
#include "gfx.h"
#include "gl_compat.h"
#include "juntosui.h"
#include "plrilha.h"
#include "tex_cache.h"
#include "text.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include "trava.h"
#include "travaui.h"
#include <assert.h>
#include <signal.h>
#include <time.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static SDL_Window *win;
static SDL_GLContext gl;
extern void perfis_teste_definir(const char *const *, const int *, int, int);
extern void player_f10_l2_opcoes(int abrir, int reagir, Uint32 agora);

static GLuint fbo, fboTex, fundoP0, fundoP3;
static const char *outDir, *fundosDir, *material;
static Uint32 fakeTick = 10000;
static int pose, iniciarOpcoes;
static char arteSerie[512];

static const char *const specs[] = {
  NULL, "hNEZI", "psCDo", "LjzlI", "SeGhs", "R8Gd2", "F2Yvs", "POWYC", "wbQmU",
  "ddsZB", "M2xowG", "Alul7", "s7FEe", "UqitM", "S8Djc", "S1Es7h", "XRRIf",
  "S6R84G", "PJnwW", "Y3mlJ", "dLV3s", "PZ2qx", "mVkXd", "LpBoz"
};

static GLuint textura(const char *path, int largura, int altura) {
  SDL_Surface *s = IMG_Load(path);
  if (!s || s->w != largura || s->h != altura) {
    fprintf(stderr, "Fundo inválido: %s (esperado %dx%d, recebido %dx%d)\n",
            path, largura, altura, s ? s->w : 0, s ? s->h : 0);
    exit(1);
  }
  SDL_Surface *rgba = SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_RGBA32, 0);
  SDL_FreeSurface(s);
  assert(rgba && rgba->pitch == largura * 4);
  GLuint tex;
  glGenTextures(1, &tex);
  glBindTexture(GL_TEXTURE_2D, tex);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, largura, altura, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba->pixels);
  SDL_FreeSurface(rgba);
  gfx_tex_esquecer(0);
  return tex;
}

static void registrarCaptura(const char *path) {
  const char *efetivo = ajustes_vidro() ? "vidro" : "solido";
  const char *efeitos = gfx_efeitos_minimos() ? "minimos" : gfx_efeitos_leves() ? "leves" : "completos";
  printf("capture: uiScale=%.2f textScale=%.2f materialRequested=%s materialEffective=%s "
         "effectsLevel=%s reducedMotion=%d file=%s\n",
         gfx_escala_ui_base(), gfx_escala_txt(), material, efetivo, efeitos, anim_politica_reduzida, path);
}

static void captura(const char *fileName) {
  unsigned char *pix = malloc(1920 * 1080 * 4);
  SDL_Surface *s;
  char path[1024];
  int nonFlat = 0;
  assert(pix);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, pix);
  for (int y = 0; y < 1920 * 1080 && !nonFlat; y += 997)
    if (memcmp(pix + (size_t)y * 4, pix, 3)) nonFlat = 1;
  assert(nonFlat);
  s = SDL_CreateRGBSurfaceWithFormat(0, 1920, 1080, 32, SDL_PIXELFORMAT_RGBA32);
  assert(s);
  for (int y = 0; y < 1080; y++)
    memcpy((char *)s->pixels + y * s->pitch, pix + (1079 - y) * 1920 * 4, 1920 * 4);
  int n = snprintf(path, sizeof path, "%s/%s", outDir, fileName);
  assert(n > 0 && (size_t)n < sizeof path);
  assert(IMG_SavePNG(s, path) == 0);
  SDL_FreeSurface(s);
  free(pix);
  registrarCaptura(path);
  printf("shot: %s\n", path);
}

static void tecla(SDL_Keycode k, Uint32 tipo, int repetir) {
  SDL_Event e = {0};
  e.type = tipo;
  e.key.timestamp = fakeTick;
  e.key.state = tipo == SDL_KEYDOWN ? SDL_PRESSED : SDL_RELEASED;
  e.key.keysym.sym = k;
  e.key.repeat = repetir;
  int consumiu = juntosui_evento_sdl(&e);
  if (tipo == SDL_KEYDOWN && !consumiu) {
    fprintf(stderr, "Input ignorado: %s em %u ms\n", SDL_GetKeyName(k), fakeTick);
    exit(1);
  }
}

static void apertar(SDL_Keycode k) {
  tecla(k, SDL_KEYDOWN, 0);
  tecla(k, SDL_KEYUP, 0);
}

static void perfilLocal(const char *nome) {
  perfis_teste_definir(&nome, NULL, 1, 1);
  char inicial[] = {nome[0], 0};
  juntosui_shot_perfil(inicial);
}

static void salaPlayer(void) {
  lobbyCaiu = foraDoPlayer = 0;
  juntosui_sala_fechou();
  juntosui_shot_reset();
  juntosui_shot_hora("21:20");
  perfilLocal("Ana");
  juntosui_shot_player(1);
  plrilha_shot_reset();
  JsPlayer jp = {0};
  jsm_iniciar(&motor, "eu", "linux", "2.1", 'A', &jp, NULL, NULL);
  temMotor = motor.temSala = motor.conectado = 1;
  fase = JF_DENTRO;
  strcpy(salaId, "sintetica");
  strcpy(motor.sala.titulo, "Ruptura");
  strcpy(motor.sala.ep, "tt11280740:2:4");
  motor.sala.n = 3;
  motor.sala.max = 5;
  motor.sala.espera = 20;
  motor.sala.controleAnf = 1;
  motor.sala.rel.estado = JSE_TOCANDO;
  motor.sala.m[0] = (JsMembro){ .id="eu", .nome="Ana", .on=1, .anf=1, .st="tocando", .fonte="mesma" };
  motor.sala.m[1] = (JsMembro){ .id="rafa", .nome="Rafa", .on=1, .st="carregando", .fonte="mesma" };
  motor.sala.m[2] = (JsMembro){ .id="bia", .nome="Bia", .on=1, .st="tocando", .fonte="mesma" };
}

static void reconectar(int ativo) {
  fase = ativo ? JF_RECONECTANDO : JF_DENTRO;
  motor.conectado = !ativo;
  lobbyCaiu = 0;
}

static void queda(void) {
  reconectar(1);
  lobbyCaiu = 1;
}

static void convidado(void) {
  motor.sala.m[0].anf = 0;
  motor.sala.m[1].anf = 1;
}

static void controleAusente(Uint32 duracao) {
  convidado();
  motor.sala.m[1].on = 0;
  strcpy(motor.sala.m[1].st, "ausente");
  motor.sala.controleEm = fakeTick + duracao;
}

static void transferirControle(void) {
  motor.sala.controleEm = 0;
  motor.sala.m[1].anf = 0;
  motor.sala.m[0].anf = 1;
  juntosui_evento(&(JsEvento){.tipo=JSV_AVISO, .k="anfitriao", .quem="eu"});
}

static void chatRafa(void) {
  juntosui_evento(&(JsEvento){.tipo=JSV_CHAT, .quem="rafa", .txt="Volta 10 s? Perdi a fala"});
}

static void fraseRafa(void) {
  juntosui_evento(&(JsEvento){.tipo=JSV_FRASE, .quem="rafa", .k="que_cena"});
}

static void coracaoBia(void) {
  juntosui_evento(&(JsEvento){.tipo=JSV_REACAO, .quem="bia", .k="coracao"});
}

static void historico(void) {
  chatRafa();
  fraseRafa();
  coracaoBia();
}

static void abrirTrava(void) {
  const char *nomes[] = {"Rafa", "Bruno"};
  const int pin[] = {0, 1};
  perfis_teste_definir(nomes, pin, 2, 1);
  juntosui_shot_perfil("R");
  strcpy(motor.eu, "rafa");
  CatItem serie = {.imdb="tt11280740", .titulo="Ruptura", .tipo="series"};
  CatEp eps[4] = {0};
  snprintf(serie.backdrop, sizeof serie.backdrop, "%s", arteSerie);
  cat_definir(&serie, 1);
  for (int i = 0; i < 4; ++i) {
    eps[i].temporada = 2;
    eps[i].episodio = i + 1;
  }
  cat_definir_episodios(0, eps, 4);
  TravaPerfil perfis[] = {
    {.indice=1, .primario=1, .nome="Rafa"},
    {.indice=2, .temPin=1, .nome="Bruno"}
  };
  trava_definir_conta("f10-shot");
  trava_definir_perfis(perfis, 2, 1);
  if (!trava_n()) {
    int outro = 2;
    assert(trava_criar(serie.imdb, serie.titulo, "", TRAVA_SEPARADOS, 1, &outro, 1) == 0);
    trava_passo(serie.imdb, 1, 2, 3, 0);
    assert(trava_posicao(trava_i(0)->id, 2, 2, 2, 1));
  }
  const Trava *t = trava_i(0);
  assert(t && t->modo == TRAVA_SEPARADOS && t->pin && t->n == 2);
  assert(t->m[0].estado == TRAVA_DENTRO && t->m[1].estado == TRAVA_DENTRO);
  assert(t->m[0].t == 2 && t->m[0].e == 3 && t->m[1].t == 2 && t->m[1].e == 2);
  // A Trava identifica T41b pela sala e pelo episódio ainda ativos na abertura.
  assert(juntos_no_player() && !strcmp(juntos_motor()->sala.ep, "tt11280740:2:4"));
  assert(travaui_abrir_espera(0, 2, 4));
  juntos_sair();
}

static void atualizarSala(void) {
  // A duração da leitura GL e da codificação nunca entra no relógio da sala.
  motor.rel.offset = (double)fakeTick - (double)nv_ticks64();
  juntosui_atualizar(fakeTick);
}

static void desenhar(Uint32 passo) {
  txt_novo_quadro();
  tex_novo_quadro();
  tex_bombear(6);
  gfx_novo_quadro();
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glViewport(0, 0, 1920, 1080);
  gfx_rect((GfxRect){0, 0, 1920, 1080}, pose == 12 ? fundoP3 : fundoP0,
           GFX_SNAP, 0, 0, 0, 0, 1, 1, 1, 1);
  if (pose == 23) {
    travaui_atualizar(passo / 1000.0f, fakeTick);
    travaui_desenhar(fakeTick);
  } else if (pose == 13 || pose == 18) {
    motor.rel.offset = (double)fakeTick - (double)nv_ticks64();
    player_f10_l2_opcoes(iniciarOpcoes, pose == 18, fakeTick);
    iniciarOpcoes = 0;
  } else {
    plrilha_relogio_p0(1);
    // Antes do OK no P5c, o próprio cinema já desenha o relógio.
    if (juntosui_shot_cinema() >= 0 && juntosui_aberta()) plrilha_suprimir_quadro();
    plrilha_desenhar(fakeTick);
    juntosui_desenhar(fakeTick);
  }
}

static int tempoQuadro(int q) {
  return (q * 1000 + (q < 0 ? -30 : 30)) / 60;
}

static void avancar(int ms) {
  Uint32 inicio = fakeTick;
  for (int q = 0; ; ++q) {
    int dt = tempoQuadro(q);
    if (dt > ms) dt = ms;
    Uint32 passo = inicio + dt - fakeTick;
    fakeTick += passo;
    if (pose != 23) atualizarSala();
    desenhar(passo);
    if (dt == ms) break;
  }
}

static void abrirRegua(void) {
  tecla(SDLK_RETURN, SDL_KEYDOWN, 0);
  avancar(500);
  tecla(SDLK_RETURN, SDL_KEYUP, 0);
  assert(juntosui_aberta() && juntosui_shot_foco_atual() == 0);
}

static void fotografar(int numero) {
  pose = numero;
  salaPlayer();
  atualizarSala();
  int repouso = 400;
  switch (pose) {
    case 1:
      historico();
      break;
    case 2:
      historico();
      abrirRegua();
      break;
    case 3:
    case 19:
    case 20:
      motor.sala.m[2].infantil = pose == 20;
      historico();
      apertar(SDLK_PAGEUP);
      avancar(400);
      if (pose == 19) {
        reconectar(1);
      } else {
        apertar(SDLK_DOWN);
        apertar(SDLK_RIGHT);
        assert(juntosui_shot_foco_atual() == JSP_MEMBROS);
      }
      break;
    case 4:
      apertar(SDLK_PAGEUP);
      avancar(400);
      apertar(SDLK_ESCAPE);
      avancar(250);
      chatRafa();
      break;
    case 5:
      convidado();
      apertar(SDLK_ESCAPE);
      break;
    case 6:
      juntosui_evento(&(JsEvento){.tipo=JSV_PEDIR_PAUSA, .quem="rafa"});
      break;
    case 7:
      apertar(SDLK_ESCAPE);
      break;
    case 8:
      reconectar(1);
      break;
    case 9:
      reconectar(1);
      avancar(400);
      reconectar(0);
      break;
    case 10:
      queda();
      break;
    case 11:
      historico();
      queda();
      avancar(400);
      apertar(SDLK_RETURN);
      break;
    case 12:
    case 13:
      motor.sala.rel.estado = JSE_ESPERANDO;
      motor.sala.nEsperando = 1;
      strcpy(motor.sala.esperando[0], "rafa");
      motor.sala.prazo = fakeTick + 12000;
      if (pose == 12) juntosui_shot_osd(1);
      else {
        motor.sala.m[1].on = 0;
        iniciarOpcoes = 1;
      }
      break;
    case 14:
      controleAusente(24000);
      break;
    case 15:
      controleAusente(400);
      avancar(383);
      fakeTick += 17;
      transferirControle();
      break;
    case 16:
      juntosui_shot_enviado();
      break;
    case 17:
      tecla(SDLK_RETURN, SDL_KEYDOWN, 0);
      repouso = 250;
      break;
    case 18:
      iniciarOpcoes = 1;
      break;
    case 21:
      strcpy(motor.eu, "bia");
      motor.sala.m[2].infantil = 1;
      perfilLocal("Bia");
      juntosui_evento(&(JsEvento){.tipo=JSV_REACAO, .quem="rafa", .k="coracao"});
      abrirRegua();
      break;
    case 22:
      motor.sala.m[1] = motor.sala.m[2];
      --motor.sala.n;
      juntosui_evento(&(JsEvento){.tipo=JSV_AVISO, .k="saiu", .quem="rafa", .txt="Rafa"});
      break;
    case 23:
      abrirTrava();
      repouso = 800;
      break;
    default: abort();
  }
  avancar(repouso);
  if (pose == 12) {
    int segundos;
    assert(juntosui_esperando(&segundos) && segundos == 12);
  }
  if (pose == 13 || pose == 18) assert(juntosui_opcoes_visiveis());
  if (pose == 23) {
    assert(travaui_aberta());
    assert(tex_obter_larg(arteSerie, 192));
  }
  char nome[128];
  snprintf(nome, sizeof nome, "after-p-%02d-%s-%s.png", pose, specs[pose], material);
  captura(nome);
  if (pose == 13 || pose == 18) player_f10_l2_opcoes(-1, 0, fakeTick);
  if (pose == 23) {
    SDL_Event e = {.type=SDL_KEYDOWN};
    e.key.keysym.sym = SDLK_ESCAPE;
    travaui_evento(&e);
  }
}

static void iniciar(const char *dados) {
  char aj[1024];
  int n = snprintf(aj, sizeof aj, "%s/ajustes.txt", dados);
  assert(n > 0 && (size_t)n < sizeof aj);
  {
    FILE *f = fopen(aj, "w");
    assert(f);
    fprintf(f, "idioma 0\nselected_theme 2\ntamanhoUiLocal 0\nescalaTextoLocal 2\nanimacoes 0\nocultarDvSemFallback 1\n");
    fclose(f);
  }
  ajustes_dir(dados);
  dados_iniciar("deploy/app");
  gfx_escala_ui_definir(1.0f);
  gfx_escala_txt_definir(1.0f);

  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
#if defined(__APPLE__)
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#endif
  win = SDL_CreateWindow("f10-lote2-shot", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(win);
  gl = SDL_GL_CreateContext(win);
  assert(gl);

  glGenTextures(1, &fboTex);
  glBindTexture(GL_TEXTURE_2D, fboTex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1920, 1080, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fbo);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fboTex, 0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);

  glViewport(0, 0, 1920, 1080);
  gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar());
  gfx_snap_iniciar(1920, 1080);
  assert(txt_iniciar("deploy/app", 1));
  txt_definir_fonte_interface(TXT_FAMILIA_INTER);
  badges_carregar("deploy/app/art");
  tex_iniciar(64);
  {
    char artAbs[4096];
    if (realpath("deploy/app/art", artAbs)) gfx_icones_dir(artAbs);
  }


  struct tm hora = {.tm_year=126, .tm_mon=11, .tm_mday=13, .tm_hour=21, .tm_min=20, .tm_isdst=-1};
  plrilha_shot_hora(mktime(&hora));
}

typedef enum { M1B, M1C, M2, M6, M7, M8, M9_M11, M10, N_MOTIONS } Motion;
static const struct {
  const char *nome;
  int fim;
} roteiros[N_MOTIONS] = {
  [M1B]={"M1b", 72}, [M1C]={"M1c", 72}, [M2]={"M2", 72}, [M6]={"M6", 168},
  [M7]={"M7", 372}, [M8]={"M8", 106}, [M9_M11]={"M9-M11", 960}, [M10]={"M10", 126}
};

// O carimbo nasce no mesmo ramo que entrega a tecla ou muda o estado do motor.
static const char *evento(Motion id, int q) {
  switch (id) {
    case M1B:
    case M1C:
    case M2:
      if (q == 0 || q == 48) {
        if (id == M1B) { apertar(SDLK_PAGEUP); return "CH+"; }
        if (id == M1C) { apertar(SDLK_RETURN); return "OK na queda"; }
        apertar(SDLK_ESCAPE);
        return "Back no vídeo";
      }
      if (q == 28 || q == 52) {
        apertar(SDLK_ESCAPE);
        return q == 28 ? "Back" : "Back durante a abertura (+4)";
      }
      break;
    case M6:
      if (q == 0) { apertar(SDLK_RETURN); return "OK em Assistir"; }
      if (q == 2) { apertar(SDLK_RIGHT); return "Direita na fila"; }
      if (q == 80) { juntosui_shot_cinema_saida(); return "Reinício de P5c para Back"; }
      if (q == 96) { apertar(SDLK_ESCAPE); return "Back no cinema"; }
      break;
    case M7:
      if (q == 0) { chatRafa(); return "Mensagem de Rafa"; }
      if (q == 18) { fraseRafa(); return "Frase de Rafa"; }
      if (q == 36) { coracaoBia(); return "Reação de Bia"; }
      if (q == 48) { tecla(SDLK_RETURN, SDL_KEYDOWN, 0); return "OK pressionado"; }
      if (q == 86) { tecla(SDLK_RETURN, SDL_KEYUP, 0); return "OK solto"; }
      if (q == 104) { chatRafa(); return "4ª linha com a régua aberta"; }
      if (q == 129) { apertar(SDLK_ESCAPE); return "Back"; }
      break;
    case M8:
      if (q == 0 || q == 30) { tecla(SDLK_RETURN, SDL_KEYDOWN, 0); return "OK pressionado"; }
      if (q == 15) { tecla(SDLK_RETURN, SDL_KEYUP, 0); return "OK solto (250 ms)"; }
      if (q == 45 || q == 55) { tecla(SDLK_RETURN, SDL_KEYDOWN, 1); return "OK repetido"; }
      if (q == 68) { tecla(SDLK_RETURN, SDL_KEYUP, 0); return "OK solto após abrir"; }
      if (q == 86) { apertar(SDLK_ESCAPE); return "Back"; }
      break;
    case M9_M11:
      if (q == 0) { controleAusente(12000); return "Rafa ausente (12 s)"; }
      if (q == 720) { transferirControle(); return "Controle transferido (0 s)"; }
      break;
    case M10:
      if (q == 0) { reconectar(1); return "Reconectando"; }
      if (q == 96) { reconectar(0); return "Conexão restabelecida"; }
      break;
    case N_MOTIONS: abort();
  }
  return NULL;
}

static void conferirQuadro(Motion id, int q) {
  if (id == M1B || id == M1C || id == M2) {
    // Back em q28 fecha a abertura completa. Em q52 reverte a segunda no +4.
    int aberta = (q >= 0 && q < 28) || (q >= 48 && q < 52);
    assert(!!juntosui_aberta() == aberta);
    if (id == M1C) {
      // Tanto o aviso de queda quanto a Folha têm o próprio relógio.
      assert(juntosui_shot_t28b_ativo() && !plrilha_rect(NULL));
    }
  }
  if (id == M6) {
    int cinema = q < 0 || (q >= 80 && q < 96);
    assert(!!juntosui_aberta() == cinema);
    if (cinema) assert(juntosui_shot_cinema() >= 0 && juntosui_shot_foco_atual() == 0);
    // P5c, a saída e o repouso com Rafa usam o relógio da sala.
    assert(!plrilha_rect(NULL));
  }
  if (id == M8 && q == 15 && anim_politica_reduzida) assert(plrilha_rect(NULL));
  if (id == M8 && q == 68) assert(juntosui_aberta() && juntosui_shot_foco_atual() == 0);
}

static void carimbar(const char *motion, const char *modo, int q, const char *input, int quando) {
  char texto[256];
  snprintf(texto, sizeof texto, "%s  %s  %s    q%d   %d ms    %s", motion, material, modo, q, tempoQuadro(q), input);
  if (quando >= 0) {
    size_t n = strlen(texto);
    snprintf(texto + n, sizeof texto - n, "   [q%d · %d ms]", quando, tempoQuadro(quando));
  }
  // A legenda de auditoria tem orçamento próprio depois de desenhar o app.
  txt_novo_quadro();
  TxtLinha l = txt_linha(TXT_PAPEL_CAPTION, texto, 255, 255, 255, 255);
  assert(l.tex && l.w > 0 && l.h > 0);
  gfx_cor((GfxRect){16, 1024, l.w + 28, 44}, .1f, 0, 0, 0, .85f);
  txt_desenhar_alpha(l, 30, 1046 - l.h * .5f, 1);
}

static void gravar(Motion id, int reduzido) {
  const char *modo = reduzido ? "reduzido" : "normal";
  const char *motion = roteiros[id].nome;
  char path[1024], parcial[1050];
  int n = snprintf(path, sizeof path, "%s/D27-%s-%s-%s.mp4", outDir, motion, material, modo);
  assert(n > 0 && (size_t)n < sizeof path);
  snprintf(parcial, sizeof parcial, "%s.%ld.part", path, (long)getpid());
  assert(setenv("F10_VIDEO_PARCIAL", parcial, 1) == 0);
  assert(ajustes_shot_valor("animacoes", reduzido));
  anim_politica_reduzida = ajustes_animacoes_reduzidas_usuario();
  assert(anim_politica_reduzida == reduzido);
  pose = 0;
  salaPlayer();
  if (id == M1C) queda();
  if (id == M6) {
    motor.sala.n = 2; // P5c: Você e Rafa.
    strcpy(motor.sala.m[1].st, "tocando");
    juntosui_shot_cinema_saida();
  }
  avancar(500);

  FILE *pipeVideo = popen("ffmpeg -nostdin -loglevel error -y -f rawvideo -pix_fmt rgba "
                         "-video_size 1920x1080 -framerate 60 -i pipe:0 -vf vflip -an "
                         "-c:v libx264 -preset ultrafast -crf 14 -pix_fmt yuv420p "
                         "-f mp4 \"$F10_VIDEO_PARCIAL\"", "w");
  if (!pipeVideo) { perror("ffmpeg"); exit(1); }
  const size_t bytes = 1920 * 1080 * 4;
  unsigned char *rgba = malloc(bytes);
  assert(rgba);
  const char *input = "Antes";
  int quando = -1, erro = 0;
  Uint32 inicio = fakeTick + tempoQuadro(13);
  for (int q = -12; q <= roteiros[id].fim; ++q) {
    Uint32 passo = inicio + tempoQuadro(q) - fakeTick;
    fakeTick += passo;
    // Como no player, entregue a entrada antes da única atualização do quadro.
    // Duas atualizações deixam a supressão do relógio do P0 presa ao soltar OK.
    juntosui_shot_instante(fakeTick);
    const char *novo = evento(id, q);
    atualizarSala();
    if (novo) {
      input = novo;
      quando = q;
      printf("event: %s %s %s q%d %d ms %s\n", motion, material, modo, q, tempoQuadro(q), input);
    }
    desenhar(passo);
    conferirQuadro(id, q);
    carimbar(motion, modo, q, input, quando);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    if (glGetError() != GL_NO_ERROR || fwrite(rgba, 1, bytes, pipeVideo) != bytes) {
      fprintf(stderr, "Falha ao gravar %s no q%d\n", path, q);
      erro = 1;
      break;
    }
  }
  free(rgba);
  if (pclose(pipeVideo) != 0 || erro || rename(parcial, path) != 0) {
    unlink(parcial);
    fprintf(stderr, "Falha na saída ffmpeg %s\n", path);
    exit(1);
  }
  registrarCaptura(path);
  printf("motion: %s\n", path);
}

static int uso(const char *programa) {
  fprintf(stderr, "Uso: %s SAIDA FUNDOS [--pose 1..23 | --motion [M1b|M1c|M2|M6|M7|M8|M9-M11|M10]]\n"
                  "NUVIO_DADOS deve apontar para um diretório temporário exclusivo.\n", programa);
  return 2;
}

int main(int argc, char **argv) {
  const char *dados = getenv("NUVIO_DADOS");
  if (!dados || !*dados || argc < 3 || argc > 5) return uso(argv[0]);
  outDir = argv[1];
  fundosDir = argv[2];
  int soPose = 0, motion = 0, soMotion = -1;
  if (argc == 5 && !strcmp(argv[3], "--pose")) {
    char *fim;
    long numero = strtol(argv[4], &fim, 10);
    if (*fim || numero < 1 || numero > 23) return uso(argv[0]);
    soPose = numero;
  } else if (argc >= 4 && !strcmp(argv[3], "--motion")) {
    motion = 1;
    signal(SIGPIPE, SIG_IGN);
    if (argc == 5) {
      for (int i = 0; i < N_MOTIONS; ++i)
        if (!strcmp(argv[4], roteiros[i].nome)) soMotion = i;
      if (!strcmp(argv[4], "M9/M11")) soMotion = M9_M11;
      if (soMotion < 0) return uso(argv[0]);
    }
  } else if (argc != 3) return uso(argv[0]);
  iniciar(dados);
  if (soPose != 12) {
    // P0 e as tiras D27 usam a arte inteira, ampliada 1,5× com GL_LINEAR.
    // A mesma fonte limpa alimenta a miniatura da Trava em T41b.
    int n = snprintf(arteSerie, sizeof arteSerie, "%s/severance-hero.jpg", fundosDir);
    assert(n > 0 && (size_t)n < sizeof arteSerie);
    fundoP0 = textura(arteSerie, 1280, 720);
  }
  for (int vidro = 1; vidro >= 0; --vidro) {
    material = vidro ? "vidro" : "solido";
    ajustes_definir_vidro(vidro);
    assert(!!ajustes_vidro() == vidro);
    if (!motion && (!soPose || soPose == 12)) {
      char pausa[1024];
      int n = snprintf(pausa, sizeof pausa, "%s/P3-pausa-sem-ilha-pt-%s.png", fundosDir,
                       vidro ? "vidro--f7MiJ" : "solido--MOSve");
      assert(n > 0 && (size_t)n < sizeof pausa);
      fundoP3 = textura(pausa, 1920, 1080);
    }
    if (motion) {
      for (int i = 0; i < N_MOTIONS; ++i) {
        if (soMotion >= 0 && i != soMotion) continue;
        gravar(i, 0);
        gravar(i, 1);
      }
    } else {
      assert(ajustes_shot_valor("animacoes", 0));
      anim_politica_reduzida = 0;
      for (int i = 1; i <= 23; ++i) if (!soPose || i == soPose) fotografar(i);
    }
    glDeleteTextures(1, &fundoP3);
    gfx_tex_esquecer(0);
  }
  glDeleteTextures(1, &fundoP0);
  tex_encerrar();
  txt_encerrar();
  gfx_snap_encerrar();
  gfx_encerrar();
  glDeleteFramebuffers(1, &fbo);
  glDeleteTextures(1, &fboTex);
  SDL_GL_DeleteContext(gl);
  SDL_DestroyWindow(win);
  IMG_Quit();
  SDL_Quit();
  return 0;
}
