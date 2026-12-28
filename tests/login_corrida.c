// CORRIDA DO QR PELA TELA (Fluxo 00, Lote 1, revisao C rodadas 3 e 4). Inclui
// o login.c inteiro (caminho de PRODUCAO, sem AJUSTES_TESTE) e liga o
// sessao.c, o parear.c/parearrede.c, o nuvem.c e o rede.c REAIS a um servidor
// FALSO local (tests/sessao_falso.py, subido por tests/login_corrida.sh), que
// da um codigo NOVO a cada tentativa (c0de1, c0de2...) e 6 digitos novos a
// cada pedido de pareamento (111111, 222222...). A pessoa so aperta teclas: OK
// na pilula "Entrar com e-mail e senha", OK em Entrar, Back no formulario.
// Nada chama sessao_login_email() nem sessao_cancelar() direto.
//
//   ui_poll       poll "approved" (200) retido; OK abre o formulario; o 200
//                 chega enquanto a pessoa digita: nenhuma troca, nenhuma
//                 sessao. Back: tentativa QR nova com OUTRO codigo (c0de2);
//   ui_back       o mesmo poll retido; OK e Back SEM envio antes do 200: a
//                 resposta velha chega depois e nao troca nem grava;
//   ui_signup     o 200 do /auth/v1/signup (sessao anonima do QR) retido; OK
//                 abre o formulario; o 200 chega: nenhum token anonimo em
//                 sessao.txt, nenhum pedido de codigo. Back: tentativa nova;
//   ui_email_back e-mail A enviado pela tela (OK em Entrar), resposta 200
//                 retida; Back durante "Entrando...": A descartado (nem tokens,
//                 nem erro), senha apagada, QR novo com outro codigo;
//   ui_parear     o 6 digitos (parearrede.c real) da tentativa 1 retido; OK
//                 abre o formulario; a resposta chega e NAO e publicada; Back:
//                 o pareamento da tentativa nova e o do endereco novo (c0de2).
//   ui_estreia    a capa, o QR e o codigo usam a mesma tentativa, inclusive
//                 durante a renovacao dos numeros pelo servico de pareamento.
//   ui_signup_retry  (rodada 5) o 1o /auth/v1/signup retido e respondido com
//                 503 (transitorio: o loginPost repetiria apos 1 s). OK abre o
//                 formulario, Back: a tentativa velha nao reenvia o signup e
//                 o QR novo chega sem esperar o backoff dela;
//   ui_codigo_retry  o mesmo com o start_tv_login_session: o pedido do codigo
//                 velho nao e reemitido, o QR novo e o c0de2 (2o pedido);
//   ui_poll_prazo o 1o poll retido e respondido 503 DEPOIS do prazo local
//                 (relogio injetado, sem sessao_passo): nenhum poll repetido,
//                 o fio publica "expirou aqui" (EXPIRADO_LOCAL), nao rede.
// Nenhuma conta real, nenhuma credencial.
#include "../src/login.c"
#include <unistd.h>
#include <time.h>
#include "nvtmp.h"

static int falhas;
static unsigned relogio = 1000;
#define CONF(c, o) do { int ok_ = !!(c); printf("  %-66s %s\n", o, ok_ ? "ok" : "FALHOU"); if (!ok_) falhas++; } while (0)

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
const char *i18n(const char *texto) { return texto; }

Uint32 SDL_GetTicks(void) { return relogio; }
int SDL_PushEvent(SDL_Event *e) { (void)e; return 1; }
int ajustes_login_codigo(void) { return 1; }
void teclado_abrir_fluxo00(int tipo, const char *t, const char *d, int m, const char *a, const char *i) {
  (void)tipo; (void)t; (void)d; (void)m; (void)a; (void)i;
}
void teclado_tipo(int tipo) { (void)tipo; }
void teclado_mascarar(int mascara) { (void)mascara; }
int teclado_mascarado(void) { return 1; }
int teclado_aberto(void) { return 0; }
int teclado_fluxo00_ativo(void) { return 0; }
int teclado_credencial_ime(void) { return 0; }
void teclado_evento(const SDL_Event *evento) { (void)evento; }
void teclado_atualizar(float dt, Uint32 agora) { (void)dt; (void)agora; }
int teclado_resultado(void) { return TECLADO_NADA; }
const char *teclado_texto(void) { return ""; }
void teclado_fechar_imediato(void) {}
void teclado_esquecer(void) {}
int layout_modo_mobile(void) { return 0; }
int ajustes_animacoes_reduzidas(void) { return 0; }
void boot_atualizar(float dt, int red) { (void)dt; (void)red; }
int boot_ativo(void) { return 0; }
int boot_painel_liberado(void) { return 1; }
void boot_pular(void) {}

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

static int contador(const char *nome) {
  char c[600]; FILE *f; int n = 0;
  snprintf(c, sizeof c, "%s/%s", ctl(), nome);
  f = fopen(c, "r"); if (!f) return 0;
  if (fscanf(f, "%d", &n) != 1) n = 0;
  fclose(f);
  return n;
}
// O ultimo pedido de pareamento que o servidor viu foi para o endereco `cod`?
static int ultimoParearDe(const char *cod) {
  char c[600], linha[4096], ult[4096] = "";
  FILE *f;
  snprintf(c, sizeof c, "%s/pedidos", ctl());
  f = fopen(c, "r"); if (!f) return 0;
  while (fgets(linha, sizeof linha, f)) if (strstr(linha, "/v1/parear")) snprintf(ult, sizeof ult, "%s", linha);
  fclose(f);
  return strstr(ult, cod) != NULL;
}
static int comParear(void) { return parear_rede_codigo()[0] != 0; }
static int codigoE(const char *c) { return !strcmp(sessao_codigo(), c); }
// Abre o formulario pela pilula (OK) e confere que a tentativa QR acabou.
static void abrirFormulario(void) {
  CONF(modo == LG_QR && focoQr == QF_EMAIL, "foco na pilula do e-mail");
  tecla(SDLK_RETURN);
  CONF(modo == LG_EMAIL, "OK abre o formulario (acao real da tela)");
  CONF(sessao_estado() == SES_DESLOGADO, "a tentativa QR acabou sob a trava (DESLOGADO)");
  quadro();
  CONF(!comParear(), "o codigo remoto da tentativa velha some da tela");
}

static void casoSignup(void) {
  char *b;
  ctlEscrever("modo", "qr_pendente");
  ctlEscrever("portao", "/auth/v1/signup");
  login_iniciar();
  CONF(ate(recebido, 3000), "signup anonimo do QR (200) retido no servidor");
  CONF(sessao_estado() == SES_PEDINDO, "QR em PEDINDO");
  abrirFormulario();
  ctlEscrever("libera", "1");
  quadros(600);
  b = dados_ler("sessao.txt");
  CONF(!b, "200 do signup descartado: nenhum token anonimo em sessao.txt");
  free(b);
  CONF(contador("codigos") == 0, "nenhum pedido de codigo depois do signup obsoleto");
  CONF(modo == LG_EMAIL && sessao_estado() == SES_DESLOGADO && !sessao_qr_motivo(),
       "formulario intacto, sem erro nem estado obsoleto");
  tecla(SDLK_ESCAPE);
  CONF(modo == LG_QR && ate(aguardando, 3000) && codigoE("c0de1"), "Back: tentativa nova pede o codigo (c0de1)");
}

static void casoEmailBack(void) {
  ctlEscrever("modo", "qr_pendente");
  login_iniciar();
  CONF(ate(aguardando, 3000) && codigoE("c0de1"), "QR: codigo c0de1 (AGUARDANDO)");
  abrirFormulario();
  // O OSK (Lote 2) nao e deste teste: os textos entram como o teclado os entrega.
  snprintf(email, sizeof email, "a@exemplo.test");
  snprintf(senha, sizeof senha, "senhaA");
  foco = LE_ENTRAR;
  ctlEscrever("portao", "grant_type=password");
  tecla(SDLK_RETURN);
  CONF(sessao_estado() == SES_EMAIL && esperando, "OK em Entrar: Entrando... (pedido de A no ar)");
  CONF(!senha[0], "a senha sai da memoria da tela no envio");
  CONF(ate(recebido, 3000), "resposta 200 de A retida no servidor");
  tecla(SDLK_ESCAPE);
  CONF(modo == LG_QR && sessao_estado() == SES_PEDINDO, "Back durante Entrando...: QR novo (PEDINDO)");
  ctlEscrever("libera", "1");
  CONF(ate(aguardando, 3000) && codigoE("c0de2"), "tentativa nova com OUTRO codigo (c0de2)");
  quadros(600);
  CONF(!sessao_logada() && nadaGravadoDe("uA"), "200 de A descartado: nada gravado");
  CONF(!sessao_erro_email()[0] && sessao_erro_email_classe() == SES_EMAIL_ERRO_NENHUM,
       "e sem frase de erro tardia");
  CONF(sessao_estado() == SES_AGUARDANDO && codigoE("c0de2"), "o QR novo segue em AGUARDANDO");
}

static void casoParear(void) {
  ctlEscrever("modo", "qr_pendente");
  ctlEscrever("portao", "/v1/parear");
  login_iniciar();
  CONF(ate(aguardando, 3000) && codigoE("c0de1"), "QR: codigo c0de1 (AGUARDANDO)");
  CONF(ate(recebido, 3000) && ultimoParearDe("c0de1"), "pareamento de c0de1 retido no servidor");
  abrirFormulario();
  ctlEscrever("libera", "1");
  quadros(600);
  CONF(!comParear() && contador("parear") == 1, "a resposta velha do pareamento nao e publicada");
  tecla(SDLK_ESCAPE);
  CONF(modo == LG_QR && ate(aguardando, 3000) && codigoE("c0de2"), "Back: tentativa nova (c0de2)");
  CONF(ate(comParear, 3000), "o pareamento da tentativa nova chega");
  CONF(!strcmp(parear_rede_codigo(), "222 222") && ultimoParearDe("c0de2"),
       "e e o 2o pedido, do endereco novo (c0de2)");
  CONF(!sessao_logada(), "sem conta");
}

static void casoEstreia(void) {
  ctlEscrever("modo", "qr_pendente");
  login_iniciar();
  login_estreia_ativar(1);
  CONF(ate(comParear, 3000), "D00.1 recebe pedido e pareamento sem abrir painel");
  quadro();
  LoginEstreia d = login_estreia_dados();
  CONF(!login_estreia_painel() && d.servidor && d.codigoAtivo && d.qr &&
       !strcmp(d.codigo, "111 111") && !strcmp(d.pagina, "127.0.0.1/c"),
       "dados formatados com a pagina recebida");
  CONF(d.segundos > 0 && d.segundos <= 600 && parear_rede_d64_restante() == -1,
       "prazo real do codigo sem alterar o contrato D64");
  CONF(login_estreia_abrir(LOGIN_ESTREIA_CELULAR), "celular abre sobre o QR existente");
  tecla(SDLK_ESCAPE);
  CONF(login_estreia_abrir(LOGIN_ESTREIA_CODIGO), "A01.3 abre sobre a mesma tentativa");
  CONF(!strcmp(login_estreia_dados().codigo, "111 111"), "os mesmos seis numeros");
  ctlEscrever("portao", "/v1/parear");
  tecla(SDLK_RETURN);
  tecla(SDLK_RETURN);
  CONF(ate(recebido, 3000), "pedido de novo codigo em voo");
  tecla(SDLK_ESCAPE);
  d = login_estreia_dados();
  CONF(!login_estreia_painel() && d.qr && !d.codigo[0],
       "Back durante a renovacao exibe QR sem os numeros antigos");
  ctlEscrever("libera", "1");
  CONF(ate(comParear, 3000), "o codigo renovado chega na capa");
  quadro();
  d = login_estreia_dados();
  CONF(!strcmp(d.codigo, "222 222") && contador("parear") == 2 && ultimoParearDe("c0de1"),
       "um unico pedido novo para o mesmo endereco");
  CONF(contador("codigos") == 1 && codigoE("c0de1") && !sessao_logada(),
       "nenhuma tentativa ou conta extra ao navegar e renovar");
  CONF(login_estreia_abrir(LOGIN_ESTREIA_EMAIL) && !login_estreia_dados().qr && !comParear(),
       "abrir e-mail cancela a tentativa e retira o codigo antigo");
  tecla(SDLK_ESCAPE);
  CONF(!login_estreia_painel() && ate(comParear, 3000) && codigoE("c0de2") && contador("codigos") == 2,
       "Back do e-mail cria apenas a tentativa substituta");
}

static double agoraSeg(void) {
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}
// 503 retido num envio do fio de pedir (signup ou codigo), formulario e Back pela
// tela: a tentativa velha nao reenvia depois do Back nem segura o QR novo.
static void casoRetry(const char *modoSrv, const char *rota, const char *cont, int nCont, const char *cod) {
  double t0, dt;
  ctlEscrever("modo", modoSrv);
  ctlEscrever("portao", rota);
  login_iniciar();
  CONF(ate(recebido, 3000), "1o envio retido no servidor (vai responder 503)");
  abrirFormulario();
  tecla(SDLK_ESCAPE);
  CONF(modo == LG_QR && sessao_estado() == SES_PEDINDO, "Back: tentativa QR nova pedida (PEDINDO)");
  ctlEscrever("modo", "qr_pendente");   // a partir daqui o servidor responde 200
  t0 = agoraSeg();
  ctlEscrever("libera", "1");            // o 503 velho chega DEPOIS do Back
  CONF(ate(aguardando, 3000), "o QR novo chega a AGUARDANDO");
  dt = agoraSeg() - t0;
  printf("  (QR novo em %.0f ms depois do 503 velho)\n", dt * 1000.0);
  CONF(dt < 0.8, "sem esperar o backoff (1 s) da tentativa obsoleta");
  CONF(codigoE(cod), "o codigo e o da tentativa nova");
  quadros(200);   // ~4 s de quadros: um reenvio velho (backoff 1 s + 2 s) apareceria
  CONF(contador(cont) == nCont, "o servidor nao viu reenvio do pedido obsoleto");
  CONF(!sessao_logada() && sessao_estado() == SES_AGUARDANDO && codigoE(cod),
       "o QR novo segue em AGUARDANDO, sem erro tardio");
}

static unsigned relogioSes = 5000;
static unsigned relogioInj(void) { return relogioSes; }
static void casoPollPrazo(void) {
  sessao_teste_relogio(relogioInj);
  ctlEscrever("modo", "qr_poll_fora");
  ctlEscrever("portao", "poll_tv_login_session");
  login_iniciar();
  CONF(ate(aguardando, 3000) && codigoE("c0de1"), "QR: codigo c0de1 (AGUARDANDO)");
  CONF(ate(recebido, 3000), "1o poll retido no servidor (vai responder 503)");
  // O prazo passa enquanto o poll esta no ar e o laco NAO roda (sem
  // sessao_passo para invalidar): so o fio pode notar.
  relogioSes += 600000 + 1000;
  ctlEscrever("libera", "1");
  { int i; for (i = 0; i < 300 && sessao_estado() != SES_ERRO; i++) usleep(10000); }
  CONF(sessao_estado() == SES_ERRO && sessao_qr_motivo() == SES_QR_EXPIRADO_LOCAL,
       "o proprio fio publica EXPIRADO_LOCAL (nao rede)");
  usleep(3500000);  // backoff velho (1 s + 2 s) teria repetido o poll aqui
  CONF(contador("polls") == 1, "nenhum poll reemitido depois do prazo");
  CONF(!sessao_logada() && nadaGravadoDe("uQ"), "nada gravado");
  sessao_teste_relogio(NULL);
}

int main(int argc, char **argv) {
  const char *caso = argc > 1 ? argv[1] : "";
  setvbuf(stdout, NULL, _IOLBF, 0);
  printf("-- login_corrida: %s\n", caso);
  CONF(nuvem_pronta(), "pacote com servidor (falso) configurado");
  if (!strcmp(caso, "ui_signup")) casoSignup();
  else if (!strcmp(caso, "ui_email_back")) casoEmailBack();
  else if (!strcmp(caso, "ui_parear")) casoParear();
  else if (!strcmp(caso, "ui_estreia")) casoEstreia();
  else if (!strcmp(caso, "ui_signup_retry")) casoRetry("qr_signup503", "/auth/v1/signup", "signups", 2, "c0de1");
  else if (!strcmp(caso, "ui_codigo_retry"))
    casoRetry("qr_codigo503", "start_tv_login_session", "codigos", 2, "c0de2");
  else if (!strcmp(caso, "ui_poll_prazo")) casoPollPrazo();
  else {
    // O PRIMEIRO poll (que responderia "approved", 200) fica retido no portao.
    ctlEscrever("portao", "poll_tv_login_session");
    login_iniciar();
    CONF(ate(aguardando, 3000) && codigoE("c0de1"), "QR: codigo c0de1 (AGUARDANDO), pela tela");
    CONF(ate(recebido, 3000), "poll \"approved\" retido no servidor");
    CONF(ate(comParear, 3000), "o pareamento real da tentativa 1 esta na tela");
    abrirFormulario();
    if (!strcmp(caso, "ui_back")) {
      tecla(SDLK_ESCAPE);
      CONF(modo == LG_QR && sessao_estado() == SES_PEDINDO, "Back sem envio: tentativa QR nova (PEDINDO)");
      ctlEscrever("modo", "qr_pendente");   // a tentativa nova nunca e aprovada
      ctlEscrever("libera", "1");           // o 200 velho chega DEPOIS do Back
      quadros(1500);
      CONF(!sessao_logada() && nadaGravadoDe("uQ"), "200 atrasado descartado: nada gravado");
      CONF(sessao_estado() == SES_AGUARDANDO && codigoE("c0de2"), "o QR novo (c0de2) segue em AGUARDANDO");
    } else {
      ctlEscrever("libera", "1");           // o 200 chega enquanto a pessoa digita
      quadros(1500);
      CONF(modo == LG_EMAIL && sessao_estado() == SES_DESLOGADO, "formulario intacto, sem troca");
      CONF(!sessao_logada() && nadaGravadoDe("uQ"), "200 atrasado descartado: nada gravado");
      ctlEscrever("modo", "qr_pendente");
      tecla(SDLK_ESCAPE);
      CONF(modo == LG_QR, "Back volta ao QR");
      CONF(ate(aguardando, 3000) && codigoE("c0de2"), "tentativa QR nova com OUTRO codigo (c0de2)");
      quadros(300);
      CONF(!sessao_logada() && sessao_estado() == SES_AGUARDANDO, "e continua aguardando, sem conta");
    }
    CONF(ate(comParear, 3000) && ultimoParearDe("c0de2"), "pareamento novo, do endereco novo (c0de2)");
  }
  printf("%s\n", falhas ? "FALHOU" : "PASSOU");
  return falhas ? 1 : 0;
}
