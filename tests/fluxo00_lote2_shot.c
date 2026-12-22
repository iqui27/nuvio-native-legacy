#include "ajustes.h"
#include "comecar.h"
#include "avatar_kit.h"
#include "dados.h"
#include "entrada_texto.h"
#include "gfx.h"
#include "gl_compat.h"
#include "idioma.h"
#include "login.h"
#include "logoapp.h"
#include "nv_tokens.h"
#include "ponteiro.h"
#include "sistexto.h"
#include "teclado.h"
#include "tex_cache.h"
#include "text.h"
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { LARGURA = 1920, ALTURA = 1080 };
static const char AJUSTES_GRADE[] = "idioma 1\nescalaTextoVersaoLocal 1\nescalaTextoLocal 2\n"
                                   "vidroLocal 1\ntecladoAndroidLocal 0\n";
static int onboarding;
static int alvoW = LARGURA, alvoH = ALTURA;
static GLuint fbo;
static Uint32 relogio = 1000;
static const char *saida;

static void quadro(void) {
  relogio += 16;
  if (onboarding) comecar_atualizar(1.0f / 60.0f, relogio);
  else login_atualizar(1.0f / 60.0f, relogio);
  txt_novo_quadro();
  tex_novo_quadro();
  tex_bombear(12);
  gfx_novo_quadro();
  ponteiro_quadro(relogio);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glViewport(0, 0, alvoW, alvoH);
  glClear(GL_COLOR_BUFFER_BIT);
  if (onboarding) comecar_desenhar(relogio);
  else login_desenhar(relogio);
}

static void eventoTecla(SDL_Keycode codigo, Uint32 tipo, int repeat) {
  SDL_Event evento = { .type = SDL_KEYDOWN };
  evento.type = tipo;
  evento.key.repeat = repeat;
  evento.key.keysym.sym = codigo;
  if (onboarding) comecar_evento(&evento);
  else login_evento(&evento);
}

static void tecla(SDL_Keycode codigo) {
  eventoTecla(codigo, SDL_KEYDOWN, 0);
  eventoTecla(codigo, SDL_KEYUP, 0);
  quadro();
}

static void mover(SDL_Keycode teclaSeta, int quantidade) {
  for (int i = 0; i < quantidade; i++) tecla(teclaSeta);
}

static void formulario(int senha) {
  login_teste_estado(&(LoginTeste){ .nuvem = 1, .estado = SES_AGUARDANDO });
  login_teste_campos("", "");
  login_iniciar();
  quadro();
  tecla(SDLK_RETURN);
  assert(login_teste_modo_email());
  if (senha) tecla(SDLK_DOWN);
  tecla(SDLK_RETURN);
}

static void salvar(const char *estado, const char *foco) {
  for (int i = 0; i < 90; i++) { quadro(); SDL_Delay(2); }
  assert(ajustes_idioma() == 1 && !strcmp(i18n("Teclado da TV"), "TV keyboard"));
  assert(teclado_aberto());
  char caminho[1024];
  int len = snprintf(caminho, sizeof caminho, "%s/after-%s.png", saida, estado);
  assert(len > 0 && len < (int)sizeof caminho);
  unsigned char *pixels = malloc(LARGURA * ALTURA * 4u);
  SDL_Surface *superficie = SDL_CreateRGBSurfaceWithFormat(0, LARGURA, ALTURA, 32, SDL_PIXELFORMAT_RGBA32);
  assert(pixels && superficie);
  glReadPixels(0, 0, LARGURA, ALTURA, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
  assert(glGetError() == GL_NO_ERROR);
  for (int y = 0; y < ALTURA; y++)
    memcpy((char *)superficie->pixels + y * superficie->pitch, pixels + (ALTURA - 1 - y) * LARGURA * 4u, LARGURA * 4u);
  assert(IMG_SavePNG(superficie, caminho) == 0);
  SDL_FreeSurface(superficie);
  free(pixels);
  printf("estado=%s locale=en foco=\"%s\"\n", estado, foco);
}

static void capturarGrade(const char *estado, char glifo, int colunas, int caixa, int camada, int mascara, const char *foco) {
  assert(teclado_teste_colunas() == colunas && teclado_teste_glifo() == glifo);
  assert(teclado_caixa() == caixa && teclado_camada() == camada && teclado_mascarado() == mascara);
  assert(!teclado_credencial_ime() && teclado_foco_campo() == 0 && !login_teste_foco()[0]);
  salvar(estado, foco);
}

static void digitarSenhaFicticia(void) {
  mover(SDLK_DOWN, 4);
  tecla(SDLK_RETURN);
  mover(SDLK_UP, 3);
  tecla(SDLK_RETURN);
  tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  tecla(SDLK_UP);
  mover(SDLK_RIGHT, 2);
  tecla(SDLK_RETURN);
  mover(SDLK_DOWN, 4);
  tecla(SDLK_RETURN);
  assert(teclado_camada() == 1);
  mover(SDLK_UP, 4);
  mover(SDLK_RIGHT, 3);
  assert(teclado_teste_glifo() == '#');
  tecla(SDLK_RETURN);
  mover(SDLK_DOWN, 4);
  tecla(SDLK_RETURN);
  assert(teclado_camada() == 0);
  mover(SDLK_UP, 4);
  mover(SDLK_LEFT, 6);
  mover(SDLK_DOWN, 3);
  mover(SDLK_RIGHT, 3);
  tecla(SDLK_RETURN);
  tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  assert(!strcmp(teclado_texto(), "Ab3#xy"));
}

static void grades(void) {
  teclado_teste_modos(1, 1, 1);
  formulario(0);
  capturarGrade("osk-email", 'a', 9, 0, 0, 0, "tecla a");
  tecla(SDLK_ESCAPE);

  formulario(1);
  capturarGrade("osk-senha-letras", '0', 10, 0, 0, 1, "tecla 0");
  digitarSenhaFicticia();
  mover(SDLK_LEFT, 4);
  tecla(SDLK_DOWN);
  tecla(SDLK_RETURN);
  mover(SDLK_UP, 3);
  capturarGrade("osk-senha-shift", 'A', 10, 1, 0, 1, "tecla A (Shift ativo)");
  tecla(SDLK_ESCAPE);

  formulario(1);
  digitarSenhaFicticia();
  mover(SDLK_UP, 3);
  mover(SDLK_LEFT, 4);
  mover(SDLK_DOWN, 4);
  tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  mover(SDLK_UP, 4);
  mover(SDLK_LEFT, 4);
  capturarGrade("osk-senha-simbolos", '.', 10, 0, 1, 1, "tecla . (modo símbolos)");
  tecla(SDLK_ESCAPE);

  formulario(1);
  digitarSenhaFicticia();
  mover(SDLK_DOWN, 2);
  assert(teclado_foco_tipo() == TECLADO_FOCO_ACOES);
  tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  mover(SDLK_UP, 5);
  mover(SDLK_LEFT, 6);
  capturarGrade("osk-senha-show", '0', 10, 0, 0, 0, "tecla 0 (senha visível)");
  tecla(SDLK_ESCAPE);
}

static void sistema(int senha) {
  const char *estado = senha ? "osk-tv-senha" : "osk-tv-email";
  const char *foco = senha ? "teclado do sistema (campo Password)" : "teclado do sistema (campo Email)";
  formulario(senha);
  assert(teclado_credencial_ime() == (senha ? TECLADO_TIPO_SENHA : TECLADO_TIPO_EMAIL));
  assert(st_estado() == ST_DIGITANDO && st_dono() == ST_TECLADO && teclado_foco_campo() == 1);
  assert(!login_teste_foco()[0] && !teclado_teste_glifo() && !teclado_texto()[0]);
  salvar(estado, foco);
  unsigned char caret[4];
  glReadPixels(616, ALTURA - 1 - (senha ? 474 : 344), 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, caret);
  assert(caret[0] > 2 * caret[1] && caret[2] > caret[1] && caret[0] > 100);
  st_teste_evento("X");
  quadro();
  assert(login_teste_modo_email() && !teclado_aberto() &&
         !strcmp(login_teste_foco(), senha ? "Password" : "Email"));
}

// O teclado conserva o foco ate o ultimo quadro do fade de saida (T11).
static void aguardarSaida(void) {
  for (int ms = 0; teclado_aberto() && ms < NV_MOTION_EXIT_MS; ms += 16) quadro();
  assert(!teclado_aberto());
}

static void escalaGrade(float escala, int largura, int altura) {
  alvoW = largura;
  alvoH = altura;
  gfx_tamanho_alvo(alvoW, alvoH);
  gfx_escala_txt_definir(escala);
  formulario(1);
  for (int i = 0; i < 35; i++) quadro();
  assert(teclado_teste_glifo() == '0' && gfx_escala() == 1.0f);
  float aplicada = fminf(escala, (LARGURA - 96.0f) / 1536.0f);
  int x = (int)((LARGURA * 0.5f - 163.0f * aplicada) * alvoW / LARGURA);
  int y = (int)((ALTURA * 0.5f - 262.0f * aplicada) * alvoH / ALTURA);
  unsigned char papel[4];
  glReadPixels(x, alvoH - 1 - y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, papel);
  assert(papel[0] > 235 && papel[1] > 235 && papel[2] > 235);
  tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  assert(!strcmp(teclado_texto(), "1"));
  tecla(SDLK_ESCAPE);
  aguardarSaida();
  alvoW = LARGURA;
  alvoH = ALTURA;
  gfx_tamanho_alvo(alvoW, alvoH);
  gfx_escala_txt_definir(1.0f);
  printf("escala=%.2f viewport=%dx%d\n", escala, largura, altura);
}

int main(int argc, char **argv) {
  assert(argc == 2);
  saida = argv[1];
  const char *dados = getenv("NUVIO_DADOS");
  assert(dados && *dados);
  dados_iniciar(dados);
  assert(dados_gravar("ajustes.txt", AJUSTES_GRADE));
  ajustes_dir(dados);
  SDL_SetHint("SDL_MAC_BACKGROUND_APP", "1");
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
  SDL_Window *janela = SDL_CreateWindow("fluxo00-lote2-shot", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(janela);
  SDL_GLContext contexto = SDL_GL_CreateContext(janela);
  assert(contexto);
  GLuint textura;
  glGenTextures(1, &textura);
  glBindTexture(GL_TEXTURE_2D, textura);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, LARGURA, ALTURA, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fbo);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, textura, 0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
  gfx_tamanho_alvo(LARGURA, ALTURA);
  assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1));
  tex_iniciar(96);
  gfx_tex_esquecer(0);
  char pastaArte[4096];
  const char *arte = realpath("deploy/app/art", pastaArte) ? pastaArte : "deploy/app/art";
  gfx_icones_dir(arte);
  logoapp_iniciar(arte);
  login_recursos(arte);
  avatar_kit_dir(arte);
  st_teste_ligar(0);
  st_teste_ime_senha(1);
  grades();
  assert(dados_gravar("ajustes.txt", "idioma 1\nescalaTextoVersaoLocal 1\nescalaTextoLocal 2\nvidroLocal 1\n"
                                    "tecladoAndroidLocal 2\n"));
  ajustes_dir(dados);
  st_teste_ligar(1);
  teclado_teste_modos(1, 0, 0);
  assert(st_teclado_modo() == 2);
  sistema(0);
  sistema(1);
  st_teste_ligar(0);
  teclado_teste_modos(0, 0, 0);
  assert(dados_gravar("ajustes.txt", AJUSTES_GRADE));
  ajustes_dir(dados);
  escalaGrade(0.85f, 1280, 720);
  escalaGrade(1.3f, 1440, 1080);

  onboarding = 1;
  teclado_teste_modos(1, 1, 1);
  float acentoAntes[3], acentoDepois[3];
  ajustes_acento(&acentoAntes[0], &acentoAntes[1], &acentoAntes[2]);
  comecar_abrir();
  quadro();
  tecla(SDLK_RETURN);
  assert(st_dono() == ST_DONO_NENHUM && !texto_sistema_aberto());
  capturarGrade("osk-nome", '0', 10, 0, 0, 0, "tecla 0 (teclado de 492 px)");
  unsigned char direita[4], depois[4];
  glReadPixels(717, ALTURA - 1 - 425, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, direita);
  glReadPixels(726, ALTURA - 1 - 425, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, depois);
  assert(direita[0] > depois[0] + 8);
  unsigned char papel[4], caret[3][4];
  const unsigned char acento[] = { GFX_TOK_BYTES(NV_C_ACCENT) };
  glReadPixels(777, ALTURA - 1 - 300, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, papel);
  glReadPixels(254, ALTURA - 1 - 425, 3, 1, GL_RGBA, GL_UNSIGNED_BYTE, caret);
  const unsigned char claro[] = { GFX_TOK_BYTES(NV_C_P8_MANAGE_FOCUS_B) };
  for (int i = 0; i < 3; i++) assert(papel[i] >= claro[i] - 1);
  assert(!memcmp(caret[1], acento, sizeof acento));
  assert(caret[0][0] > acento[0] * 0.85f && caret[2][0] > acento[0] * 0.85f);
  ajustes_acento(&acentoDepois[0], &acentoDepois[1], &acentoDepois[2]);
  assert(!memcmp(acentoAntes, acentoDepois, sizeof acentoAntes));
  assert(ajustes_acento_entrada(1) == 0);
  quadro();
  assert(ajustes_acento_entrada(0) == 1);
  eventoTecla(SDLK_ESCAPE, SDL_KEYDOWN, 0);
  eventoTecla(SDLK_ESCAPE, SDL_KEYDOWN, 1);
  quadro();
  eventoTecla(SDLK_ESCAPE, SDL_KEYDOWN, 1);
  eventoTecla(SDLK_ESCAPE, SDL_KEYUP, 0);
  aguardarSaida();
  assert(comecar_aberto() && !teclado_aberto());
  puts("fluxo00_lote2_shot: ok");
  login_soltar();
  tex_encerrar();
  txt_encerrar();
  gfx_encerrar();
  SDL_GL_DeleteContext(contexto);
  SDL_DestroyWindow(janela);
  IMG_Quit();
  SDL_Quit();
  return 0;
}
