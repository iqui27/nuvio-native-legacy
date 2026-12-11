#include "ajustes.h"
#include "dados.h"
#include "entrada_texto.h"
#include "login.h"
#include "sistexto.h"
#include "teclado.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void teclado_teste_foco(int fileira, int coluna);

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
  esperarFadeOsk();
  assert(teclado_aberto() && teclado_mascarado());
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
  esperarFadeOsk();
  assert(login_teste_modo_email() && !strcmp(login_teste_foco(), "Password") && st_dono() != ST_TECLADO);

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
  esperarFadeOsk();
  assert(teclado_aberto() && teclado_mascarado());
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

int main(void) {
  const char *dir = getenv("NUVIO_DADOS");
  assert(dir && *dir);
  assert(SDL_Init(SDL_INIT_EVENTS | SDL_INIT_TIMER) == 0);
  dados_iniciar(dir);
  assert(dados_gravar("ajustes.txt", "idioma 1\n"));
  ajustes_dir(dir);
  grade();
  alfabetos();
  sistema();
  nome();
  teclado_abrir("Nome do perfil", "", 24);
  assert(teclado_teste_colunas() == 6 && teclado_teste_glifo() == 'a');
  puts("teclado_fluxo00: ok");
  return 0;
}
