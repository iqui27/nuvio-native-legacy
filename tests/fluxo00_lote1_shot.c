// CAPTURAS DO LOGIN [spec] (Fluxo 00, Lote 1), no padrao de tests/teclado_shot.c:
// o app inteiro (src/*.c menos main.c) com AJUSTES_TESTE, e cada estado
// desenhado pela FUNCAO DE PRODUCAO (login_desenhar), em ingles e 1920x1080,
// num FBO. So os estados que o cap.py nao reproduz sob demanda: sem servidor
// (pacote sem configuracao), as transicoes curtas (pedindo, trocando, pronto),
// as falhas do servidor (renovacao, rede, expirado, e-mail) e os casos de
// desenho (sem coluna remota, QR que nao cabe). O estado vem por
// login_teste_estado; o foco chega pelas TECLAS, como na TV.
//
// Confere antes de cada captura: o locale (ingles), o estado/vista e o foco
// EXATO do CAPTURE-MAP (login_teste_foco devolve o rotulo traduzido). Nunca le
// a referencia: a saida e so o que a funcao de producao desenhou. Sem dados de
// conta: URL, codigo e e-mail sao de exemplo (example.test / example.com).
//
//   bash tests/fluxo00_lote1_shot.sh [pasta]
#include "login.h"
#include "sessao.h"
#include "logoapp.h"
#include "ajustes.h"
#include "idioma.h"
#include "dados.h"
#include "gfx.h"
#include "gl_compat.h"
#include "text.h"
#include "tex_cache.h"
#include "ponteiro.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define URL_EXEMPLO "https://example.test/tv?code=0123456789abcdef0123456789abcdef"
#define PAGINA_EXEMPLO "example.test/pair"
#define EMAIL_EXEMPLO "name@example.com"
// 160 bytes: acima dos 134 da versao 6 do qr.c.
#define URL_LONGA "https://example.test/tv?code=0123456789abcdef0123456789abcdef" \
  "&state=0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef0123456789"

static GLuint fbo, fboTex;
static Uint32 relogio = 1000;
static int falhas;
static const char *pasta;

#define CONF(c, o) do { if (c) printf("  ok: %s\n", o); else { printf("  FALHA: %s\n", o); falhas++; } } while (0)

static void tecla(SDL_Keycode k) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = k;
  login_evento(&e);
}

// Um quadro com o relogio do teste (passo fixo de 1/60 s) e os veus parados
// na fase 0: a mesma entrada da sempre a mesma imagem.
static void quadro(void) {
  relogio += 16;
  SDL_PumpEvents();
  login_atualizar(1.0f / 60.0f, relogio);
  txt_novo_quadro();
  tex_novo_quadro();
  tex_bombear(12);
  gfx_novo_quadro();
  ponteiro_quadro(relogio);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glViewport(0, 0, 1920, 1080);
  glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
  login_desenhar(relogio);
}
static void quadros(int n) { while (n-- > 0) { quadro(); SDL_Delay(2); } }

static void salvarEm(int espera, const char *estado, const char *esperado) {
  unsigned char *pix = malloc(1920 * 1080 * 4);
  char nome[900];
  SDL_Surface *s;
  int y;
  const char *foco;
  assert(pix);
  quadros(espera);
  foco = login_teste_foco();
  printf("estado=%s locale=%s foco=\"%s\"\n", estado, ajustes_idioma() == 1 ? "en" : "?", foco);
  CONF(ajustes_idioma() == 1 && !strcmp(i18n("Sair"), "Exit"), "locale en");
  CONF(!strcmp(foco, esperado), esperado[0] ? esperado : "(nenhum foco)");
  glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, pix);
  s = SDL_CreateRGBSurfaceWithFormat(0, 1920, 1080, 32, SDL_PIXELFORMAT_RGBA32);
  assert(s);
  for (y = 0; y < 1080; y++)
    memcpy((char *)s->pixels + y * s->pitch, pix + (1079 - y) * 1920 * 4, 1920 * 4);
  snprintf(nome, sizeof nome, "%s/after-%s.png", pasta, estado);
  assert(IMG_SavePNG(s, nome) == 0);
  SDL_FreeSurface(s);
  free(pix);
  printf("captura: %s\n", nome);
}

static void salvar(const char *estado, const char *esperado) { salvarEm(45, estado, esperado); }

static LoginTeste base(SesEstado st) {
  LoginTeste t;
  memset(&t, 0, sizeof t);
  t.nuvem = 1;
  t.estado = st;
  t.url = URL_EXEMPLO;
  t.codigo = "123 456";
  t.pagina = PAGINA_EXEMPLO;
  return t;
}
// Entra no login do zero com o estado dado e da um quadro (a vista se instala).
static void comecar(LoginTeste t) {
  login_teste_estado(&t);
  login_teste_campos("", "");
  login_iniciar();
  quadro();
}

static void qrEstados(void) {
  LoginTeste t;

  t = base(SES_DESLOGADO); t.nuvem = 0;
  comecar(t);
  salvar("login-sem-servidor", "Exit");

  // ljmO9: o pedido do codigo em voo.
  comecar(base(SES_PEDINDO));
  salvar("login-qr-pedindo", "Sign in with email and password");

  comecar(base(SES_AGUARDANDO));
  salvar("login-qr-aguardando", "Sign in with email and password");

  // FcGTH: DIREITA ate o New code e OK; o servidor ainda nao mandou os numeros.
  comecar(base(SES_AGUARDANDO));
  tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  CONF(login_teste_contador("novo") >= 1, "New code pediu um codigo novo");
  t = base(SES_AGUARDANDO); t.codigo = "";
  login_teste_estado(&t);
  salvar("login-qr-renovando", "New code");

  // iRxk3: a mesma renovacao falha; o foco fica no New code.
  t.codigoFalhou = 1;
  login_teste_estado(&t);
  salvar("login-qr-falhou", "New code");

  // zUuc6: a falha cai sobre o New code: o foco vai para Try again.
  login_teste_estado(&(LoginTeste){ .nuvem = 1, .estado = SES_ERRO, .motivo = SES_QR_REDE,
                                    .url = "", .codigo = "", .pagina = "" });
  salvar("login-qr-erro-rede", "Try again");

  // efx73: o servidor respondeu "expired" ao poll (o mesmo desenho do prazo local).
  t = base(SES_ERRO); t.url = ""; t.codigo = ""; t.motivo = SES_QR_EXPIRADO_REMOTO;
  comecar(t);
  salvar("login-qr-expirado", "Try again");

  comecar(base(SES_TROCANDO));
  tecla(SDLK_DOWN); tecla(SDLK_RETURN);
  salvar("login-qr-trocando", "");

  // O cartao ja assentado troca para "Pronto." e fica 360 ms antes de sair.
  comecar(base(SES_TROCANDO));
  quadros(60);
  t = base(SES_LOGADO);
  login_teste_estado(&t);
  salvarEm(20, "login-qr-pronto", "");

  // TGcJ5: sem espaco para a coluna remota, o cartao estreito.
  t = base(SES_AGUARDANDO); t.semColuna = 1;
  comecar(t);
  salvar("login-qr-sem-coluna-remota", "Sign in with email and password");

  // gn4Wi: uma URL que nao cabe na versao 6 vai ao encoder REAL (qr_gerar),
  // com o codigo remoto valido: a placa no lugar do papel, cartao estreito e
  // nenhum New code navegavel (DIREITA nao sai do e-mail).
  t = base(SES_AGUARDANDO); t.url = URL_LONGA;
  comecar(t);
  tecla(SDLK_RIGHT);
  tecla(SDLK_UP);
  salvar("login-qr-falha-desenho", "Sign in with email and password");
}

// Formulario: OK na pilula, e-mail de exemplo, DOWN DOWN ate Sign in, OK. A
// resposta e montada pelas funcoes PURAS de sessao.c (a frase real, no idioma
// da tela, e a classe que escolhe icone e foco).
static void enviarFormulario(void) {
  comecar(base(SES_AGUARDANDO));
  tecla(SDLK_RETURN);
  CONF(login_teste_modo_email(), "OK na pilula abre o e-mail");
  login_teste_campos(EMAIL_EXEMPLO, "segredo-de-exemplo");
  tecla(SDLK_DOWN); tecla(SDLK_DOWN);
  tecla(SDLK_RETURN);
}
static void respostaEmail(const char *estado, int st, const char *corpo, const char *esperado) {
  static char frase[240];
  LoginTeste t;
  enviarFormulario();
  quadro();
  sessao_email_erro_de(st, corpo, frase, sizeof frase);
  t = base(SES_DESLOGADO);
  t.erroEmail = frase;
  t.classe = sessao_email_erro_classe_de(st, corpo);
  login_teste_estado(&t);
  salvar(estado, esperado);
}

static void emailEstados(void) {
  comecar(base(SES_AGUARDANDO));
  tecla(SDLK_RETURN);
  salvar("login-email-formulario", "Email");
  tecla(SDLK_DOWN); tecla(SDLK_DOWN);
  tecla(SDLK_RETURN);
  salvar("login-email-vazios", "Email");
  comecar(base(SES_AGUARDANDO));
  login_teste_campos(EMAIL_EXEMPLO, "");
  tecla(SDLK_RETURN);
  salvar("login-email-inicial", "Password");
  respostaEmail("login-email-erro-credencial", 400,
                "{\"code\":400,\"error_code\":\"invalid_credentials\",\"msg\":\"Invalid login credentials\"}",
                "Password");
  respostaEmail("login-email-erro-servidor", 0, NULL, "Sign in");
  respostaEmail("login-email-limite-tentativas", 429,
                "{\"code\":429,\"error_code\":\"over_request_rate_limit\"}", "Sign in");
  respostaEmail("login-email-nao-confirmado", 400,
                "{\"code\":400,\"error_code\":\"email_not_confirmed\",\"msg\":\"Email not confirmed\"}",
                "Sign in");
  respostaEmail("login-email-recusa-http", 403, "{}", "Sign in");
  // X2reta: o pedido em voo (OK e setas bloqueados).
  enviarFormulario();
  CONF(login_teste_contador("email") >= 1, "Sign in enviou");
  tecla(SDLK_UP);
  salvar("login-email-entrando", "");
}

// Maior faixa vertical contigua na coluna x=960 com a cor exata do token (+/-1).
static int faixaToken(Uint32 tok) {
  unsigned char *pix = malloc(1080 * 4);
  int y, run = 0, melhor = 0;
  int r = (int)(tok >> 24) & 255, g = (int)(tok >> 16) & 255, b = (int)(tok >> 8) & 255;
  assert(pix);
  quadros(45);
  for (y = 0; y < 1080; y++) glReadPixels(960, y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pix + y * 4);
  for (y = 0; y < 1080; y++) {
    unsigned char *p = pix + y * 4;
    if (abs(p[0] - r) <= 1 && abs(p[1] - g) <= 1 && abs(p[2] - b) <= 1) { if (++run > melhor) melhor = run; }
    else run = 0;
  }
  free(pix);
  return melhor;
}

// P2: sem a camada de backdrop (efeitos minimos) o cartao cai no $glass-solid;
// com ela o miolo e $glass-modal sobre o desfoque. Le pixels, nao grava PNG.
static void fallbackCartao(void) {
  LoginTeste t = base(SES_DESLOGADO);
  int solido, vidro, manual, painel;
  t.nuvem = 0;
  ajustes_definir_vidro(1);
  gfx_definir_efeitos_minimos(1);
  comecar(t);
  solido = faixaToken(NV_C_GLASS_SOLID);
  gfx_definir_efeitos_minimos(0);
  comecar(t);
  vidro = faixaToken(NV_C_GLASS_SOLID);
  ajustes_definir_vidro(0);
  comecar(t);
  manual = faixaToken(NV_C_GLASS_SOLID);
  painel = faixaToken(NV_C_SOLID_INFO);
  CONF(manual >= 20 && painel >= 20, "Solido com blur disponivel: cartao e painel usam tokens solidos");
  printf("fallback: faixa $glass-solid efeitos minimos=%d px, backdrop=%d px\n", solido, vidro);
  CONF(solido >= 20, "efeitos minimos: miolo do cartao em $glass-solid");
  CONF(vidro < 20, "com backdrop: miolo nao e o fallback solido");
}

int main(int argc, char **argv) {
  const char *dir = getenv("NUVIO_DADOS");
  SDL_Window *w;
  SDL_GLContext gl;
  pasta = argc > 1 ? argv[1] : ".";
  if (!dir || !dir[0]) return 2;
  dados_iniciar(dir);
  { char caminho[700];
    FILE *f;
    snprintf(caminho, sizeof caminho, "%s/ajustes.txt", dir);
    f = fopen(caminho, "w");
    assert(f);
    fprintf(f, "idioma 1\n");   // en, o locale do CAPTURE-MAP
    fclose(f); }
  ajustes_dir(dir);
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
  w = SDL_CreateWindow("fluxo00-lote1-shot", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(w);
  gl = SDL_GL_CreateContext(w);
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
  assert(txt_iniciar("deploy/app", 1));
  tex_iniciar(96);
  gfx_tex_esquecer(0);
  { char ic[4096];
    const char *arte = realpath("deploy/app/art", ic) ? ic : "deploy/app/art";
    gfx_icones_dir(arte);
    logoapp_iniciar(arte);
    login_recursos(arte); }

  { const char *modo = getenv("NUVIO_LOGIN_MATERIAL");
    int vidro = !modo || !strcmp(modo, "vidro");
    if (!vidro && strcmp(modo, "solido")) return 2;
    ajustes_definir_vidro(vidro);
    CONF(ajustes_vidro() == vidro, "preferencia de material aplicada");
    printf("material=%s efeitos_minimos=%d\n", vidro ? "vidro" : "solido", gfx_efeitos_minimos()); }
  qrEstados();
  emailEstados();
  fallbackCartao();
  login_teste_estado(NULL);
  printf("fluxo00_lote1_shot: %s\n", falhas ? "FALHOU" : "ok");
  login_soltar();
  tex_encerrar();
  txt_encerrar();
  gfx_encerrar();
  SDL_GL_DeleteContext(gl);
  SDL_DestroyWindow(w);
  IMG_Quit();
  SDL_Quit();
  return falhas ? 1 : 0;
}
