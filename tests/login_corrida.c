// CORRIDA DO QR PELA TELA (Fluxo 00, Lote 1, revisao C rodada 3). Inclui o
// login.c inteiro (caminho de PRODUCAO, sem AJUSTES_TESTE) e liga o sessao.c,
// o nuvem.c e o rede.c REAIS a um servidor FALSO local (tests/sessao_falso.py,
// subido por tests/login_corrida.sh). A pessoa so aperta teclas: OK na pilula
// "Entrar com e-mail e senha" e Back no formulario. Nada chama
// sessao_login_email(), que ja invalidaria a tentativa por conta propria.
//
//   ui_poll       o poll do QR com "approved" (HTTP 200) fica retido no
//                 servidor; OK abre o formulario; o 200 chega enquanto a pessoa
//                 digita: nenhuma troca, nenhuma sessao. Back: tentativa QR
//                 nova (codigo novo), ainda sem conta;
//   ui_back       o mesmo poll retido; OK e Back SEM envio antes do 200: a
//                 resposta velha chega depois do Back e nao troca nem grava; o
//                 QR novo segue em AGUARDANDO.
// O codigo remoto (parear) da tentativa velha e esquecido nas duas transicoes.
// Nenhuma conta real, nenhuma credencial.
#include "../src/login.c"
#include <unistd.h>
#include "nvtmp.h"

static int falhas, esquecidos;
static unsigned relogio = 1000;
#define CONF(c, o) do { printf("  %-66s %s\n", o, (c) ? "ok" : "FALHOU"); if (!(c)) falhas++; } while (0)

static const char *pasta(void) { const char *d = getenv("NV_T_DIR"); return d && *d ? d : nvt_dir(); }
static const char *ctl(void) { const char *d = getenv("NV_T_CTL"); return d && *d ? d : "."; }
char *dados_ler(const char *nome) {
  char c[600]; FILE *f; long n; char *b;
  snprintf(c, sizeof c, "%s/%s", pasta(), nome);
  f = fopen(c, "rb"); if (!f) return NULL;
  fseek(f, 0, SEEK_END); n = ftell(f); fseek(f, 0, SEEK_SET);
  b = malloc((size_t)n + 1); n = (long)fread(b, 1, (size_t)n, f); b[n] = 0; fclose(f);
  return b;
}
int dados_gravar(const char *nome, const char *conteudo) {
  char c[600]; FILE *f;
  snprintf(c, sizeof c, "%s/%s", pasta(), nome);
  f = fopen(c, "wb"); if (!f) return 0; fputs(conteudo ? conteudo : "", f); fclose(f); return 1;
}
int dados_apagar(const char *nome) {
  char c[600]; snprintf(c, sizeof c, "%s/%s", pasta(), nome); return remove(c) == 0;
}
void dados_uuid(char *dst, unsigned tam) { snprintf(dst, tam, "00000000-0000-4000-8000-000000000000"); }
void trava_invalidar_autorizacoes(void) {}
const char *i18n(const char *texto) { return texto; }

Uint32 SDL_GetTicks(void) { return relogio; }
int SDL_PushEvent(SDL_Event *e) { (void)e; return 1; }
int ajustes_login_codigo(void) { return 1; }
void parear_rede_passo(const char *url, int ligado) { (void)url; (void)ligado; }
const char *parear_rede_codigo(void) { return ""; }
const char *parear_rede_pagina(void) { return ""; }
void parear_rede_esquecer(void) { esquecidos++; }
int parear_rede_falhou(void) { return 0; }
int parear_rede_renovar(void) { return 0; }
void teclado_abrir_com(const char *t, const char *d, int m, const char *a, const char *i) {
  (void)t; (void)d; (void)m; (void)a; (void)i;
}
void teclado_tipo(int tipo) { (void)tipo; }
void teclado_mascarar(int mascara) { (void)mascara; }
int teclado_mascarado(void) { return 1; }
int teclado_aberto(void) { return 0; }
void teclado_evento(const SDL_Event *evento) { (void)evento; }
void teclado_atualizar(float dt, Uint32 agora) { (void)dt; (void)agora; }
int teclado_resultado(void) { return TECLADO_NADA; }
const char *teclado_texto(void) { return ""; }
void teclado_esquecer(void) {}

static void ctlEscrever(const char *nome, const char *txt) {
  char c[600]; FILE *f;
  snprintf(c, sizeof c, "%s/%s", ctl(), nome);
  f = fopen(c, "w"); if (f) { fputs(txt, f); fclose(f); }
}
static int ctlExiste(const char *nome) {
  char c[600]; snprintf(c, sizeof c, "%s/%s", ctl(), nome); return access(c, F_OK) == 0;
}
// Um quadro do laco real: login_atualizar chama sessao_passo e o parear.
static void quadro(void) { relogio += 20; login_atualizar(0.02f, relogio); usleep(1000); }
static void quadros(int n) { while (n-- > 0) quadro(); }
static void tecla(SDL_Keycode k) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN; e.key.keysym.sym = k;
  login_evento(&e);
  e.type = SDL_KEYUP;
  login_evento(&e);
}
static int ate(int (*cond)(void), int max) { while (max-- > 0 && !cond()) quadro(); return cond(); }
static int aguardando(void) { return sessao_estado() == SES_AGUARDANDO; }
static int recebido(void) { return ctlExiste("recebido"); }
static int nadaGravadoDe(const char *conta) {
  char *b = dados_ler("sessao.txt"), r[40];
  int ok;
  snprintf(r, sizeof r, "refresh-%s", conta);
  ok = !b || !strstr(b, r);
  free(b);
  return ok;
}

int main(int argc, char **argv) {
  const char *caso = argc > 1 ? argv[1] : "";
  int e0;
  setvbuf(stdout, NULL, _IOLBF, 0);
  printf("-- login_corrida: %s\n", caso);
  CONF(nuvem_pronta(), "pacote com servidor (falso) configurado");
  // O PRIMEIRO poll (que responderia "approved", 200) fica retido no portao.
  ctlEscrever("portao", "poll_tv_login_session");
  login_iniciar();
  CONF(ate(aguardando, 3000), "QR: codigo recebido (AGUARDANDO), pela tela");
  CONF(ate(recebido, 3000), "poll \"approved\" retido no servidor");
  CONF(modo == LG_QR && focoQr == QF_EMAIL, "foco na pilula do e-mail");
  e0 = esquecidos;
  tecla(SDLK_RETURN);
  CONF(modo == LG_EMAIL, "OK abre o formulario (acao real da tela)");
  CONF(sessao_estado() == SES_DESLOGADO, "a tentativa QR acabou sob a trava (DESLOGADO)");
  CONF(esquecidos > e0, "o codigo remoto da tentativa velha foi esquecido");
  if (!strcmp(caso, "ui_back")) {
    e0 = esquecidos;
    tecla(SDLK_ESCAPE);
    CONF(modo == LG_QR && sessao_estado() == SES_PEDINDO, "Back sem envio: tentativa QR nova (PEDINDO)");
    CONF(esquecidos > e0, "Back tambem esquece o codigo remoto");
    ctlEscrever("modo", "qr_pendente");   // a tentativa nova nunca e aprovada
    ctlEscrever("libera", "1");           // o 200 velho chega DEPOIS do Back
    quadros(1500);
    CONF(!sessao_logada() && nadaGravadoDe("uQ"), "200 atrasado descartado: nada gravado");
    CONF(sessao_estado() == SES_AGUARDANDO && sessao_codigo()[0], "o QR novo segue em AGUARDANDO");
  } else {
    ctlEscrever("libera", "1");           // o 200 chega enquanto a pessoa digita
    quadros(1500);
    CONF(modo == LG_EMAIL && sessao_estado() == SES_DESLOGADO, "formulario intacto, sem troca");
    CONF(!sessao_logada() && nadaGravadoDe("uQ"), "200 atrasado descartado: nada gravado");
    ctlEscrever("modo", "qr_pendente");
    tecla(SDLK_ESCAPE);
    CONF(modo == LG_QR, "Back volta ao QR");
    CONF(ate(aguardando, 3000) && sessao_codigo()[0], "tentativa QR nova com codigo");
    quadros(300);
    CONF(!sessao_logada() && sessao_estado() == SES_AGUARDANDO, "e continua aguardando, sem conta");
  }
  printf("%s\n", falhas ? "FALHOU" : "PASSOU");
  return falhas ? 1 : 0;
}
