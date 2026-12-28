#include "fluxo00_shot_common.h"
#include "ajustes.h"
#include "dados.h"
#include "entrada_texto.h"
#include "login.h"
#include "perfis.h"
#include "perfisedit.h"
#include "perfilsel.h"
#include "sistexto.h"
#include "teclado.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void teclado_teste_foco(int fileira, int coluna);
extern void perfis_teste_definir(const char *const *nomes, const int *pin, int quantos, int ativo_);

static void tecla(SDL_Keycode codigo, int repeat) {
  SDL_Event evento = { .type = SDL_KEYDOWN };
  evento.key.keysym.sym = codigo;
  evento.key.repeat = repeat;
  login_evento(&evento);
  login_atualizar(0.016f, SDL_GetTicks());
}

static void esperarFadeOsk(void) {
  for (int i = 0; i < 15; i++) login_atualizar(0.016f, SDL_GetTicks());
}

static void formulario(void) {
  login_teste_estado(&(LoginTeste){ .nuvem = 1, .estado = SES_AGUARDANDO });
  login_teste_campos("", "");
  login_iniciar();
  tecla(SDLK_RETURN, 0);
  assert(login_teste_modo_email());
}

static void editarSenha(void) {
  tecla(SDLK_DOWN, 0);
  tecla(SDLK_RETURN, 0);
  assert(teclado_aberto() && teclado_mascarado());
}

static void grade(void) {
  teclado_teste_modos(0, 0, 1);
  formulario();
  tecla(SDLK_RETURN, 0);
  assert(teclado_teste_colunas() == 9 && teclado_teste_glifo() == 'a');
  tecla(SDLK_RETURN, 1);
  assert(!teclado_texto()[0]);
  tecla(SDLK_RETURN, 0);
  assert(!strcmp(teclado_texto(), "a"));
  for (int linha = 0; linha < 4; linha++) tecla(SDLK_DOWN, 0);
  tecla(SDLK_RETURN, 0);
  assert(!strcmp(teclado_texto(), "a0"));
  tecla(SDLK_LEFT, 0);
  assert(teclado_foco_tipo() == TECLADO_FOCO_CARACTERE);
  tecla(SDLK_DOWN, 0);
  tecla(SDLK_RETURN, 0);
  assert(!strcmp(teclado_texto(), "a0.com"));
  for (int atalho = 0; atalho < 3; atalho++) tecla(SDLK_RIGHT, 0);
  tecla(SDLK_DOWN, 0);
  tecla(SDLK_RETURN, 0);
  assert(teclado_aberto() && teclado_fluxo00_ativo() && teclado_mascarado());
  assert(teclado_teste_colunas() == 10 && teclado_teste_glifo() == '0');
  tecla(SDLK_RETURN, 1);
  assert(!teclado_texto()[0]);
  tecla(SDLK_RETURN, 0);
  assert(!strcmp(teclado_texto(), "0"));
  tecla(SDLK_ESCAPE, 0);
  esperarFadeOsk();
  assert(login_teste_modo_email() && !teclado_aberto());
  tecla(SDLK_ESCAPE, 1);
  assert(login_teste_modo_email());

  formulario();
  editarSenha();
  for (int linha = 0; linha < 4; linha++) tecla(SDLK_DOWN, 0);
  tecla(SDLK_RETURN, 0);
  assert(teclado_caixa() == 1);
  tecla(SDLK_RETURN, 1);
  assert(teclado_caixa() == 1);
  tecla(SDLK_RETURN, 0);
  assert(teclado_caixa() == 2);
  tecla(SDLK_UP, 0);
  for (int linha = 0; linha < 2; linha++) tecla(SDLK_UP, 0);
  tecla(SDLK_RETURN, 0);
  tecla(SDLK_RIGHT, 0);
  tecla(SDLK_RETURN, 0);
  assert(!strcmp(teclado_texto(), "AB") && teclado_caixa() == 2);
  for (int linha = 0; linha < 4; linha++) tecla(SDLK_DOWN, 0);
  for (int coluna = 0; coluna < 4; coluna++) tecla(SDLK_RIGHT, 0);
  int envios = login_teste_contador("email");
  tecla(SDLK_RETURN, 0);
  esperarFadeOsk();
  assert(!teclado_aberto() && !strcmp(login_teste_foco(), "Sign in"));
  tecla(SDLK_RETURN, 1);
  assert(login_teste_contador("email") == envios);
}

static void alfabetos(void) {
  const char *email = "abcdefghijklmnopqrstuvwxyz@1234567890._-+";
  const char *senha = "0123456789abcdefghijklmnopqrstuvwxyz.,_-";
  const char *simbolos = ".,_-@!#$%&*+=?/\\:;'\"()[]{}<>^~`|";
  int sinais = (int)strlen(simbolos);
  assert(sinais == 32);
  formulario();
  tecla(SDLK_RETURN, 0);
  for (int indice = 0; email[indice]; indice++) {
    teclado_teste_foco(indice / 9, indice % 9);
    assert(teclado_teste_glifo() == email[indice]);
    tecla(SDLK_RETURN, 0);
  }
  assert(!strcmp(teclado_texto(), email));
  teclado_teste_foco(4, 5);
  tecla(SDLK_RETURN, 0);
  assert(strlen(teclado_texto()) == strlen(email) - 1);
  teclado_teste_foco(5, 1);
  tecla(SDLK_RETURN, 0);
  assert(!strcmp(teclado_texto() + strlen(email) - 1, "gmail.com"));
  assert(strchr(teclado_texto(), '@') == strrchr(teclado_texto(), '@'));
  teclado_teste_foco(6, 0);
  tecla(SDLK_RETURN, 0);
  assert(!teclado_texto()[0]);
  tecla(SDLK_ESCAPE, 0);
  esperarFadeOsk();

  teclado_abrir_fluxo00(TECLADO_TIPO_EMAIL, "Email", "", 80, "a", "");
  assert(teclado_teste_colunas() == 9 && teclado_teste_glifo() == 'a');
  int ultimaLetraEmail = (int)strlen(email) - 1;
  teclado_teste_foco(ultimaLetraEmail / 9, ultimaLetraEmail % 9);
  assert(teclado_teste_glifo() == '+');
  tecla(SDLK_ESCAPE, 0);

  formulario();
  editarSenha();
  for (int indice = 0; senha[indice]; indice++) {
    teclado_teste_foco(indice / 10, indice % 10);
    assert(teclado_teste_glifo() == senha[indice]);
    tecla(SDLK_RETURN, 0);
  }
  assert(!strcmp(teclado_texto(), senha));
  teclado_teste_foco(4, 0);
  tecla(SDLK_RETURN, 0);
  teclado_teste_foco(0, 0);
  tecla(SDLK_RETURN, 0);
  assert(teclado_caixa() == 1);
  tecla(SDLK_DOWN, 0);
  assert(teclado_teste_glifo() == 'A');
  tecla(SDLK_RETURN, 0);
  assert(teclado_teste_glifo() == 'a' && teclado_caixa() == 0);
  assert(!strcmp(teclado_texto() + strlen(senha), "0A"));
  teclado_teste_foco(4, 1);
  tecla(SDLK_RETURN, 0);
  assert(teclado_camada() == 1 && teclado_foco_tipo() == TECLADO_FOCO_MEIO);
  tecla(SDLK_UP, 0);
  assert(teclado_teste_glifo() == '|');
  tecla(SDLK_RIGHT, 0);
  assert(teclado_teste_glifo() == '|');
  tecla(SDLK_UP, 0);
  assert(teclado_teste_glifo());
  for (int indice = 0; indice < sinais; indice++) {
    teclado_teste_foco(indice / 10, indice % 10);
    assert(teclado_teste_glifo() == simbolos[indice]);
    tecla(SDLK_RETURN, 0);
  }
  assert(!strcmp(teclado_texto() + strlen(senha) + 2, simbolos));
  teclado_teste_foco(4, 2);
  tecla(SDLK_RETURN, 0);
  assert(teclado_texto()[strlen(teclado_texto()) - 1] == ' ');
  teclado_teste_foco(4, 1);
  tecla(SDLK_RETURN, 0);
  assert(teclado_camada() == 0 && teclado_foco_tipo() == TECLADO_FOCO_MEIO);
  teclado_teste_foco(5, 2);
  tecla(SDLK_RETURN, 0);
  assert(!teclado_mascarado());
  tecla(SDLK_ESCAPE, 0);
  esperarFadeOsk();
  assert(!strcmp(login_teste_foco(), "Password") && !teclado_texto()[0]);
  tecla(SDLK_RETURN, 0);
  assert(teclado_mascarado() && !teclado_texto()[0]);
  tecla(SDLK_ESCAPE, 0);
  esperarFadeOsk();
}

static void eventoSistema(const char *mensagem) {
  st_teste_evento(mensagem);
  login_atualizar(0.016f, SDL_GetTicks());
}

static void fecharSistemaSDL(int ambiguo) {
  SDL_Event evento = { .type = texto_sistema_evento() };
  evento.user.code = TS_EV_FIM;
  evento.user.data2 = ambiguo ? (void *)1 : NULL;
  login_evento(&evento);
  login_atualizar(0.016f, SDL_GetTicks());
}

static void modoSistema(int modo) {
  char ajustes[64];
  snprintf(ajustes, sizeof ajustes, "idioma 1\ntecladoAndroidLocal %d\n", modo);
  assert(dados_gravar("ajustes.txt", ajustes));
  ajustes_dir(getenv("NUVIO_DADOS"));
  assert(st_teclado_modo() == modo);
}

static void sistema(void) {
  teclado_teste_modos(-1, 0, 1);
  st_teste_ligar(1);
  st_teste_ime_senha(1);
  modoSistema(2);
  formulario();
  tecla(SDLK_RETURN, 0);
  assert(teclado_credencial_ime() == TECLADO_TIPO_EMAIL);
  assert(st_dono() == ST_TECLADO && st_estado() == ST_DIGITANDO);
  tecla(SDLK_DOWN, 0);
  tecla(SDLK_RETURN, 0);
  assert(teclado_foco_campo() == 1 && !login_teste_foco()[0]);
  eventoSistema("Tname@example.test");
  assert(!strcmp(teclado_texto(), "name@example.test"));
  eventoSistema("Dname@example.test");
  assert(teclado_credencial_ime() == TECLADO_TIPO_SENHA && teclado_mascarado());
  int envios = login_teste_contador("email");
  eventoSistema("DAb3#xy");
  assert(!strcmp(login_teste_foco(), "Sign in") && !teclado_aberto());
  assert(login_teste_contador("email") == envios);
  tecla(SDLK_UP, 0);
  tecla(SDLK_RETURN, 0);
  assert(!strcmp(teclado_texto(), "Ab3#xy"));
  eventoSistema("Tdescartar");
  eventoSistema("X");
  assert(login_teste_modo_email() && !strcmp(login_teste_foco(), "Password") && !teclado_texto()[0]);
  tecla(SDLK_RETURN, 0);
  assert(!strcmp(teclado_texto(), "Ab3#xy"));
  st_teste_evento("T");
  fecharSistemaSDL(1);
  assert(teclado_aberto() && !teclado_credencial_ime() && teclado_mascarado() && !teclado_texto()[0]);
  assert(teclado_foco_tipo() == TECLADO_FOCO_ACOES && !login_teste_foco()[0]);
  tecla(SDLK_ESCAPE, 0);
  tecla(SDLK_ESCAPE, 1);
  assert(login_teste_modo_email());
  esperarFadeOsk();
  assert(!teclado_aberto() && login_teste_modo_email() && !strcmp(login_teste_foco(), "Password") && st_dono() != ST_TECLADO);
  tecla(SDLK_ESCAPE, 1);
  assert(login_teste_modo_email() && !strcmp(login_teste_foco(), "Password") && !teclado_aberto());

  tecla(SDLK_RETURN, 0);
  eventoSistema("Ekeyboard startup failed");
  assert(!teclado_credencial_ime() && teclado_aberto() && teclado_teste_glifo() == '0');
  assert(!strcmp(teclado_texto(), "Ab3#xy"));
  tecla(SDLK_LEFT, 0);
  assert(!teclado_foco_campo());
  tecla(SDLK_ESCAPE, 0);
  esperarFadeOsk();

  st_teste_ime_senha(0);
  formulario();
  editarSenha();
  assert(!teclado_credencial_ime() && !st_ime_senha_ok() && teclado_teste_glifo() == '0');
  tecla(SDLK_LEFT, 0);
  assert(teclado_foco_campo() == 0);
  tecla(SDLK_ESCAPE, 0);
  esperarFadeOsk();

  st_teste_ime_senha(-1);
  modoSistema(1);
  formulario();
  tecla(SDLK_RETURN, 0);
  tecla(SDLK_LEFT, 0);
  assert(teclado_teste_glifo() == 'a' && !teclado_foco_campo());
  tecla(SDLK_ESCAPE, 0);
  esperarFadeOsk();
  modoSistema(0);
  formulario();
  tecla(SDLK_RETURN, 0);
  assert(!teclado_credencial_ime() && teclado_teste_glifo() == 'a');
  tecla(SDLK_ESCAPE, 0);
  esperarFadeOsk();
  st_teste_ligar(0);
  teclado_teste_modos(1, 1, 1);
  formulario();
  tecla(SDLK_RETURN, 0);
  tecla(SDLK_LEFT, 0);
  assert(teclado_foco_campo() == 1);
  tecla(SDLK_DOWN, 0);
  assert(teclado_foco_campo() == 4);
  tecla(SDLK_RIGHT, 0);
  assert(teclado_foco_campo() == 2);
  tecla(SDLK_RIGHT, 0);
  assert(teclado_teste_glifo() == 'a');
  tecla(SDLK_LEFT, 0);
  assert(teclado_foco_campo() == 2);
  tecla(SDLK_LEFT, 0);
  assert(teclado_foco_campo() == 4);
  st_teste_ligar(1);
  tecla(SDLK_RETURN, 0);
  assert(teclado_credencial_ime() == TECLADO_TIPO_EMAIL);
  st_teste_evento("Tdraft@example.test");
  fecharSistemaSDL(1);
  assert(teclado_aberto() && !teclado_credencial_ime() && !login_teste_foco()[0]);
  assert(st_dono() == ST_DONO_NENHUM && teclado_foco_tipo() == TECLADO_FOCO_ACOES);
  assert(!strcmp(teclado_texto(), "draft@example.test"));
  tecla(SDLK_RETURN, 0);
  assert(teclado_aberto() && teclado_fluxo00_ativo() && teclado_mascarado());
  tecla(SDLK_ESCAPE, 0);
  esperarFadeOsk();
  assert(!teclado_aberto() && !strcmp(login_teste_foco(), "Password"));
  tecla(SDLK_UP, 0);
  tecla(SDLK_RETURN, 0);
  assert(!strcmp(teclado_texto(), "draft@example.test"));
  tecla(SDLK_LEFT, 0);
  tecla(SDLK_DOWN, 0);
  tecla(SDLK_RETURN, 0);
  assert(teclado_credencial_ime() == TECLADO_TIPO_EMAIL);
  st_teste_evento("Tdescartar");
  fecharSistemaSDL(0);
  assert(!strcmp(login_teste_foco(), "Email"));
  tecla(SDLK_RETURN, 0);
  assert(!strcmp(teclado_texto(), "draft@example.test"));
  tecla(SDLK_LEFT, 0);
  tecla(SDLK_DOWN, 0);
  tecla(SDLK_RETURN, 0);
  assert(teclado_credencial_ime() == TECLADO_TIPO_EMAIL);
  eventoSistema("Tback@example.test");
  fecharSistemaSDL(1);
  assert(teclado_aberto() && !teclado_credencial_ime() && teclado_foco_tipo() == TECLADO_FOCO_ACOES);
  assert(!strcmp(teclado_texto(), "back@example.test"));
  tecla(SDLK_ESCAPE, 0);
  esperarFadeOsk();
  assert(!teclado_aberto() && !strcmp(login_teste_foco(), "Email"));
  tecla(SDLK_RETURN, 0);
  assert(!strcmp(teclado_texto(), "draft@example.test"));
  tecla(SDLK_ESCAPE, 0);
  esperarFadeOsk();
  st_teste_ligar(0);
  teclado_teste_modos(-1, -1, -1);
}

static void nome(void) {
  SDL_Event ok = { .key = { .type = SDL_KEYDOWN, .keysym.sym = SDLK_RETURN } };
  st_teste_ligar(0);
  teclado_teste_modos(0, 0, 1);
  teclado_abrir_fluxo00(TECLADO_TIPO_TEXTO, "Nome do perfil", "", 24, NULL, NULL);
  assert(teclado_teste_colunas() == 10 && teclado_teste_glifo() == '0');
  assert(st_dono() == ST_DONO_NENHUM && !texto_sistema_aberto());
  teclado_teste_foco(4, 0);
  teclado_evento(&ok);
  teclado_teste_foco(1, 0);
  teclado_evento(&ok);
  teclado_teste_foco(3, 6);
  teclado_evento(&ok);
  teclado_teste_foco(4, 1);
  teclado_evento(&ok);
  assert(!strcmp(teclado_texto(), "A- "));
  ok.key.keysym.sym = SDLK_ESCAPE;
  teclado_evento(&ok);
  for (int i = 0; i < 15 && teclado_aberto(); i++) teclado_atualizar(0.016f, SDL_GetTicks());
  assert(teclado_resultado() == TECLADO_CANCELOU);
  teclado_teste_modos(-1, -1, -1);
}

static void avancarPerfisedit(int quadros, Uint32 *agora) {
  for (int i = 0; i < quadros; i++) {
    *agora += 16;
    perfisedit_atualizar(0.016f, *agora);
  }
}

static void teclaEdit(SDL_Keycode k) {
  SDL_Event e = { .type = SDL_KEYDOWN };
  e.key.keysym.sym = k;
  e.key.keysym.scancode = SDL_GetScancodeFromKey(k);
  perfisedit_evento(&e);
}

static void capturarFbo(Fluxo00Shot shot, Uint32 agora, int apenasTeclado, unsigned char *dst) {
  fluxo00_shot_quadro(shot, agora);
  if (apenasTeclado) teclado_desenhar(agora);
  else perfisedit_desenhar(agora);
  for (int k = 0, pendente = 1; pendente && k < 120; k++) {
    SDL_Delay(2);
    tex_bombear(16);
    tex_estatisticas(NULL, &pendente, NULL, NULL, NULL);
  }
  fluxo00_shot_quadro(shot, agora);
  if (apenasTeclado) teclado_desenhar(agora);
  else perfisedit_desenhar(agora);
  glBindFramebuffer(GL_FRAMEBUFFER, shot.fbo);
  glReadPixels(0, 0, SHOT_W, SHOT_H, GL_RGBA, GL_UNSIGNED_BYTE, dst);
  assert(glGetError() == GL_NO_ERROR);
}

static int mesmaImagemHost(const unsigned char *a, const unsigned char *b, size_t bytes) {
#ifdef __APPLE__
  // No Apple Software Renderer o fechamento assíncrono de upload pode variar
  // 1 LSB em poucos pixels de antialiasing. A regressão procura mudanças de
  // layout/estado; a tolerância estreita evita falso positivo local sem
  // aceitar mudança visual estrutural. Nos demais hosts a comparação segue exata.
  size_t diferentes = 0;
  for (size_t i = 0; i < bytes; i += 4) {
    int delta = 0;
    for (int c = 0; c < 4; c++) {
      int d = (int)a[i + c] - (int)b[i + c];
      if (d < 0) d = -d;
      if (d > delta) delta = d;
    }
    if (!delta) continue;
    if (delta > 1 || ++diferentes > 8) return 0;
  }
  return 1;
#else
  return memcmp(a, b, bytes) == 0;
#endif
}

static void perfiseditFecharRegressao(Fluxo00Shot shot) {
  static const char *const nomes[] = { "Henrique", "Jose", "Ana" };
  static const int pins[] = { 0, 1, 0 };
  const size_t frameBytes = (size_t)SHOT_W * (size_t)SHOT_H * 4u;
  unsigned char *refPixels = malloc(frameBytes);
  unsigned char *pixels = malloc(frameBytes);
  unsigned char *oskPixels = malloc(frameBytes);
  Uint32 agora = 10000;
  int naoUniforme = 0;

  assert(refPixels && pixels && oskPixels);
  assert(dados_gravar("ajustes.txt", "idioma 1\n"));
  ajustes_dir(getenv("NUVIO_DADOS"));
  assert(!ajustes_animacoes_reduzidas());

  perfis_esquecer();
  assert(dados_gravar("perfis.txt",
    "1\t0\t1\t0\t#1E88E5\tHenrique\t\t\t0\n"
    "2\t1\t0\t0\t#1E88E5\tJose\t\t\t0\n"
    "3\t0\t0\t0\t#43A047\tAna\t\t\t0\n"));
  assert(dados_gravar("perfil.txt", "1\n"));
  perfis_teste_definir(nomes, pins, 3, 1);
  perfilsel_iniciar();

  for (int i = 0; i < 3; i++) fluxo00_shot_quadro(shot, agora);

  /* Baseline de render da lista de perfis */
  perfisedit_abrir(0);
  avancarPerfisedit(60, &agora);
  assert(perfisedit_aberto() && !teclado_aberto() && !teclado_fluxo00_ativo());
  // O primeiro quadro pede o lápis ao cache. Depois do upload, gfx_icone
  // anima a entrada por 120 ms no relógio SDL. Compare os dois estados
  // em repouso sem relaxar a verificação de pixels.
  capturarFbo(shot, agora, 0, refPixels);
  SDL_Delay(130);
  capturarFbo(shot, agora, 0, refPixels);
  for (size_t i = 4; i < frameBytes; i += 4) {
    if (memcmp(refPixels + i, refPixels, 3) != 0) { naoUniforme = 1; break; }
  }
  assert(naoUniforme);
  perfisedit_fechar();
  assert(!perfisedit_aberto() && !teclado_aberto() && !teclado_fluxo00_ativo());

  /* G-13 abre no Nome. Voltar em G-10 cancela a edição e devolve o foco ao campo. */
  enum { LISTA = 0, ACOES = 1, NOVO = 6, NOME = 0, RENOMEAR = 0 };
  perfisedit_abrir(1);
  avancarPerfisedit(20, &agora);
  assert(perfisedit_aberto() && perfisedit_teste_camada() == NOVO && perfisedit_foco() == NOME);
  assert(!teclado_aberto() && !teclado_fluxo00_ativo());
  teclaEdit(SDLK_RETURN);
  avancarPerfisedit(20, &agora);
  assert(perfisedit_aberto() && teclado_aberto() && teclado_fluxo00_ativo());
  assert(!teclado_texto()[0]);
  teclaEdit(SDLK_RETURN);
  assert(!strcmp(teclado_texto(), "a"));
  teclaEdit(SDLK_ESCAPE);
  assert(perfisedit_aberto() && perfisedit_teste_camada() == NOVO && perfisedit_foco() == NOME);
  assert(!teclado_aberto() && !teclado_fluxo00_ativo() && teclado_resultado() == TECLADO_NADA);
  teclaEdit(SDLK_RETURN);
  assert(teclado_aberto() && teclado_fluxo00_ativo() && !teclado_texto()[0]);
  teclaEdit(SDLK_ESCAPE);
  assert(perfisedit_aberto() && !teclado_aberto() && perfisedit_foco() == NOME);
  teclaEdit(SDLK_ESCAPE);
  assert(!perfisedit_aberto() && !teclado_aberto() && !teclado_fluxo00_ativo());

  /* Cenario 1: fechar o editor com G-10 aberto e reabrir Gerenciar perfis. */
  perfisedit_abrir(1);
  avancarPerfisedit(20, &agora);
  teclaEdit(SDLK_RETURN);
  avancarPerfisedit(20, &agora);
  assert(perfisedit_aberto() && teclado_aberto() && teclado_fluxo00_ativo());
  assert(!teclado_texto()[0]);
  perfisedit_fechar();
  assert(!perfisedit_aberto() && !teclado_aberto() && !teclado_fluxo00_ativo() && teclado_resultado() == TECLADO_NADA);
  perfisedit_abrir(0);
  avancarPerfisedit(60, &agora);
  assert(perfisedit_aberto() && !teclado_aberto() && !teclado_fluxo00_ativo());
  capturarFbo(shot, agora, 0, pixels);
  assert(mesmaImagemHost(pixels, refPixels, frameBytes));
  assert(perfisedit_foco() == 0);
  teclaEdit(SDLK_RIGHT);
  assert(perfisedit_foco() == 1);
  teclaEdit(SDLK_LEFT);
  assert(perfisedit_foco() == 0);
  perfisedit_fechar();

  /* Cenario 2: Gerenciar perfis -> Renomear -> login_iniciar() e perfilsel_iniciar() -> reabrir */
  perfisedit_abrir(0);
  avancarPerfisedit(20, &agora);
  teclaEdit(SDLK_RETURN);
  teclaEdit(SDLK_RETURN);
  avancarPerfisedit(20, &agora);
  assert(perfisedit_aberto() && teclado_aberto() && teclado_fluxo00_ativo());
  login_teste_estado(&(LoginTeste){ .nuvem = 1, .estado = SES_AGUARDANDO });
  login_iniciar();
  assert(!teclado_aberto() && !teclado_fluxo00_ativo() && teclado_resultado() == TECLADO_NADA);
  perfisedit_fechar();

  perfisedit_abrir(0);
  avancarPerfisedit(20, &agora);
  teclaEdit(SDLK_RETURN);
  teclaEdit(SDLK_RETURN);
  avancarPerfisedit(20, &agora);
  assert(perfisedit_aberto() && teclado_aberto() && teclado_fluxo00_ativo());
  perfilsel_iniciar();
  assert(!perfisedit_aberto() && !teclado_aberto() && !teclado_fluxo00_ativo() && teclado_resultado() == TECLADO_NADA);
  perfisedit_abrir(0);
  avancarPerfisedit(60, &agora);
  assert(perfisedit_aberto() && !teclado_aberto() && !teclado_fluxo00_ativo());
  capturarFbo(shot, agora, 0, pixels);
  assert(mesmaImagemHost(pixels, refPixels, frameBytes));
  assert(perfisedit_foco() == 0);
  teclaEdit(SDLK_RIGHT);
  assert(perfisedit_foco() == 1);
  teclaEdit(SDLK_LEFT);
  assert(perfisedit_foco() == 0);
  perfisedit_fechar();

  /* G-10 fecha de imediato. Cada Voltar remove só uma camada, até a lista original. */
  perfisedit_abrir(0);
  /* A abertura continua animando sob as ações. Compare a lista já assentada. */
  avancarPerfisedit(120, &agora);
  capturarFbo(shot, agora, 0, refPixels);
  teclaEdit(SDLK_RETURN);
  assert(perfisedit_teste_camada() == ACOES && perfisedit_foco() == RENOMEAR);
  teclaEdit(SDLK_RETURN);
  avancarPerfisedit(20, &agora);
  assert(perfisedit_aberto() && teclado_aberto() && teclado_fluxo00_ativo());
  assert(!strcmp(teclado_texto(), "Henrique"));
  teclaEdit(SDLK_ESCAPE);
  assert(!teclado_aberto() && !teclado_fluxo00_ativo() && teclado_resultado() == TECLADO_NADA);
  assert(perfisedit_aberto() && perfisedit_teste_camada() == ACOES && perfisedit_foco() == RENOMEAR);
  teclaEdit(SDLK_ESCAPE);
  avancarPerfisedit(60, &agora);
  assert(perfisedit_aberto() && perfisedit_teste_camada() == LISTA && perfisedit_foco() == 0);
  capturarFbo(shot, agora, 0, pixels);
  assert(mesmaImagemHost(pixels, refPixels, frameBytes));
  teclaEdit(SDLK_ESCAPE);
  assert(!perfisedit_aberto() && !teclado_aberto() && !teclado_fluxo00_ativo());

  /* P2-4 + P1-1: Concluir no IME inicia o fade do teclado compartilhado.
     O editor aparece por baixo e fechar durante o fade descarta o resultado. */
  st_teste_ligar(1);
  modoSistema(2);
  perfisedit_abrir(0);
  avancarPerfisedit(60, &agora);
  teclaEdit(SDLK_RETURN);
  teclaEdit(SDLK_RETURN);
  avancarPerfisedit(20, &agora);
  assert(perfisedit_aberto() && teclado_aberto() && teclado_fluxo00_ativo());
  assert(st_dono() == ST_TECLADO && st_estado() == ST_DIGITANDO);
  st_teste_evento("DHenrique Silva");
  avancarPerfisedit(5, &agora);
  assert(perfisedit_aberto() && teclado_aberto() && !teclado_fluxo00_ativo());
  assert(!strcmp(teclado_texto(), "Henrique Silva"));
  capturarFbo(shot, agora, 0, pixels);
  capturarFbo(shot, agora, 1, oskPixels);
  assert(!mesmaImagemHost(pixels, oskPixels, frameBytes));
  perfisedit_fechar();
  assert(!perfisedit_aberto() && !teclado_aberto() && !teclado_fluxo00_ativo() && teclado_resultado() == TECLADO_NADA);
  assert(st_dono() == ST_DONO_NENHUM);
  modoSistema(0);
  st_teste_ligar(0);

  free(refPixels);
  free(pixels);
  free(oskPixels);
}

int main(void) {
  const char *dir = getenv("NUVIO_DADOS");
  char pastaArte[4096];
  Fluxo00Shot shot;
  (void)fluxo00_shot_png;
  assert(dir && *dir);
  dados_iniciar(dir);
  assert(dados_gravar("ajustes.txt", "idioma 1\n"));
  ajustes_dir(dir);
  shot = fluxo00_shot_iniciar("teclado-fluxo00");
  assert(realpath("deploy/app/art", pastaArte));
  gfx_icones_dir(pastaArte);
  grade();
  alfabetos();
  sistema();
  nome();
  teclado_abrir("Nome do perfil", "", 24);
  assert(teclado_teste_colunas() == 6 && teclado_teste_glifo() == 'a');
  teclado_fechar_imediato();
  perfiseditFecharRegressao(shot);
  fluxo00_shot_encerrar(shot);
  puts("teclado_fluxo00: ok");
  return 0;
}
