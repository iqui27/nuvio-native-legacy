// LOGIN POR E-MAIL E SENHA (#216), de ponta a ponta contra um servidor FALSO
// local (tests/sessao_email.sh sobe um http.server em 127.0.0.1). Roda o
// sessao.c, o nuvem.c e o rede.c REAIS: o pedido sai pela mesma pilha HTTP do
// app. Nenhuma conta real, nenhuma credencial real.
//
//   1. 200: sessao de USUARIO gravada em sessao.txt igual a do QR (acesso,
//      refresh, 0), pedido com apikey + corpo {"email","password"} escapado;
//   2. 400 nos dois formatos do GoTrue: "E-mail ou senha incorretos.";
//   3. 400 email_not_confirmed, 429, 503 e servidor fora: frase propria;
//   4. em nenhum caso o log (stdout) traz o e-mail, a senha ou o token;
//   5. (Fluxo 00, Lote 1) a CLASSE de cada falha, que escolhe icone e foco na
//      tela; e "cancelar": Back durante "Entrando…" contra um servidor LENTO
//      que responderia 200 — a resposta tardia e descartada (nem sessao, nem
//      frase de erro) e o proximo pedido sai normalmente.
//   6. (revisao C do Lote 1) RESULTADO TARDIO NUNCA GRAVA, com o servidor
//      segurando UM pedido num portao (ctl/portao -> ctl/recebido -> ctl/libera):
//      email_ab      A no ar; Back; B enfileirado ANTES de liberar A: o servidor
//                    recebe o e-mail e a senha de B, a sessao gravada e a de B;
//      qr_email      troca do QR (200) retida; envio do e-mail B: a troca e
//                    descartada e B entra;
//      qr_email_back troca retida; envio do e-mail; Back: nada gravado;
//      email_qr      e-mail A retido; Back; QR novo: A descartado, QR segue;
//      qr_expirado   poll "expired" antes do prazo local: motivo EXPIRADO_REMOTO;
//      qr_pendente   poll "pending" ate o prazo local: motivo EXPIRADO_LOCAL;
//      qr_rede       servidor fora: motivo REDE, nunca "expirou".
//   7. (revisao C, rodada 3) PRAZO COM FIO EM VOO e REDE PERSISTENTE NO POLL:
//      qr_prazo_poll   poll "approved" retido ate depois do prazo local: o
//                      passo expira com o fio no ar e nada e trocado/gravado;
//      qr_prazo_troca  troca 200 retida (TROCANDO) ate depois do prazo: a
//                      resposta chega e nao grava sessao;
//      qr_poll_fora    codigo emitido e todo poll 503: SES_ERRO motivo REDE
//                      bem antes do prazo, nunca "expirou";
//      qr_poll_transitorio  2 polls 503 e depois "pending": tolerado, o QR
//                      continua AGUARDANDO sem erro.
//   8. (revisao C, rodada 4) RELOGIO DO PROPRIO FIO e FALHA PERSISTENTE NA TROCA.
//      O prazo usa o relogio monotonico da sessao, aqui INJETADO
//      (sessao_teste_relogio) e preso ao `agora` do teste:
//      qr_prazo_poll / qr_prazo_troca: o relogio passa do prazo SEM nenhum
//                      sessao_passo (laco parado); o 200 retido e liberado e o
//                      proprio fio ve o prazo: EXPIRADO_LOCAL, sem troca/gravacao;
//      qr_troca_fora   poll "approved" e toda troca 503: SES_ERRO motivo REDE
//                      depois de 3 trocas, antes do prazo, nunca "expirou";
//      qr_troca_transitoria  a 1a troca (3 HTTP 503) falha, a 2a 200: tolerado, logado.
#include "sessao.h"
#include "nuvem.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "nvtmp.h"

static const char *pasta(void) { const char *d = getenv("NV_T_DIR"); return d && *d ? d : nvt_dir(); }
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
const char *i18n(const char *s) { return s; }
// sessao_sair invalida as autorizacoes da trava (1abac7721); aqui nao ha trava.
void trava_invalidar_autorizacoes(void) {}

static int falhas;
// Relogio da sessao injetado: o mesmo `agora` que o teste avanca.
static unsigned *relogioPtr;
static unsigned relogioTeste(void) { return __atomic_load_n(relogioPtr, __ATOMIC_SEQ_CST); }
static void avancar(unsigned *agora, unsigned ms) { __atomic_add_fetch(agora, ms, __ATOMIC_SEQ_CST); }
static void confere(const char *d, int ok) {
  printf("  %-66s %s\n", d, ok ? "ok" : "FALHOU");
  if (!ok) falhas++;
}

static const char *ctl(void) { const char *d = getenv("NV_T_CTL"); return d && *d ? d : "."; }
static void ctlEscrever(const char *nome, const char *txt) {
  char c[700]; FILE *f;
  snprintf(c, sizeof c, "%s/%s", ctl(), nome);
  f = fopen(c, "w"); if (f) { fputs(txt, f); fclose(f); }
}
static int ctlExiste(const char *nome) {
  char c[700]; snprintf(c, sizeof c, "%s/%s", ctl(), nome); return access(c, F_OK) == 0;
}
static void ctlModo(const char *m) { ctlEscrever("modo", m); }
// Segura o proximo pedido cujo caminho contem `trecho`.
static void portao(const char *trecho) { ctlEscrever("portao", trecho); }
static int esperarRecebido(unsigned *agora) {
  int i;
  for (i = 0; i < 3000 && !ctlExiste("recebido"); i++) { sessao_passo(*agora += 20); usleep(2000); }
  return ctlExiste("recebido");
}
static void liberar(void) { ctlEscrever("libera", "1"); }
static void bombear(unsigned *agora, int ms) {
  int i;
  for (i = 0; i < ms / 2; i++) { sessao_passo(*agora += 20); usleep(2000); }
}
static int sessaoGravadaDe(const char *conta) {
  char *b = dados_ler("sessao.txt"), r[40];
  int ok;
  snprintf(r, sizeof r, "\nrefresh-%s\n0\n", conta);
  ok = b && strstr(b, r) != NULL;
  free(b);
  return ok;
}
static int nadaGravadoDe(const char *conta) {
  char *b = dados_ler("sessao.txt"), r[40];
  int ok;
  snprintf(r, sizeof r, "refresh-%s", conta);
  ok = !b || !strstr(b, r);
  free(b);
  return ok;
}
// QR ate AGUARDANDO (anonima + pedido do codigo).
static int qrAguardando(unsigned *agora) {
  int i;
  sessao_login_comecar();
  for (i = 0; i < 3000 && sessao_estado() == SES_PEDINDO; i++) { sessao_passo(*agora += 20); usleep(2000); }
  return sessao_estado() == SES_AGUARDANDO;
}

static void casoEmailAB(unsigned *agora) {
  int i;
  portao("grant_type=password");
  sessao_login_email("a@exemplo.test", "senhaA");
  confere("A: recebido pelo servidor (retido no portao)", esperarRecebido(agora));
  sessao_login_email_cancelar();
  confere("Back: estado DESLOGADO com A ainda no ar", sessao_estado() == SES_DESLOGADO);
  sessao_login_email("b@exemplo.test", "senhaB");
  confere("B enfileirado antes de A voltar", sessao_estado() == SES_EMAIL);
  liberar();
  for (i = 0; i < 4000 && !sessao_logada(); i++) { sessao_passo(*agora += 20); usleep(1000); }
  confere("B conclui: logado como uB", sessao_logada() && !strcmp(sessao_usuario(), "uB"));
  confere("sessao gravada e a de B", sessaoGravadaDe("uB"));
  confere("tokens/conta de A nunca gravados", nadaGravadoDe("uA"));
}

static void casoQrEmail(unsigned *agora, int back) {
  int i;
  confere("QR: codigo recebido (AGUARDANDO)", qrAguardando(agora));
  portao("tv-logins-exchange");
  confere("troca do QR (200) retida no portao", esperarRecebido(agora));
  sessao_login_email("b@exemplo.test", "senhaB");
  confere("envio do e-mail com a troca no ar", sessao_estado() == SES_EMAIL);
  if (back) {
    sessao_login_email_cancelar();
    confere("Back: DESLOGADO", sessao_estado() == SES_DESLOGADO);
  }
  liberar();
  if (back) {
    bombear(agora, 1500);
    confere("troca tardia descartada: nao logado", !sessao_logada() && sessao_estado() != SES_LOGADO);
    confere("nada gravado da conta do QR", nadaGravadoDe("uQ"));
    confere("estado continua o do Back (DESLOGADO)", sessao_estado() == SES_DESLOGADO);
  } else {
    for (i = 0; i < 4000 && !sessao_logada(); i++) { sessao_passo(*agora += 20); usleep(1000); }
    bombear(agora, 200);
    confere("o e-mail conclui: logado como uB, nao uQ", sessao_logada() && !strcmp(sessao_usuario(), "uB"));
    confere("sessao gravada e a de B", sessaoGravadaDe("uB"));
    confere("nada gravado da conta do QR", nadaGravadoDe("uQ"));
  }
}

static void casoEmailQr(unsigned *agora) {
  ctlModo("qr_pendente");
  portao("grant_type=password");
  sessao_login_email("a@exemplo.test", "senhaA");
  confere("e-mail A retido no portao", esperarRecebido(agora));
  sessao_login_email_cancelar();
  sessao_login_comecar();
  confere("Back e QR novo: PEDINDO com A no ar", sessao_estado() == SES_PEDINDO);
  liberar();
  bombear(agora, 1500);
  confere("A tardio descartado: nao logado", !sessao_logada());
  confere("nada gravado da conta A", nadaGravadoDe("uA"));
  confere("o QR seguiu: AGUARDANDO com codigo", sessao_estado() == SES_AGUARDANDO && sessao_codigo()[0]);
}

static void casoQrMotivo(unsigned *agora, const char *caso) {
  int i;
  if (!strcmp(caso, "qr_rede")) {
    sessao_login_comecar();
    for (i = 0; i < 3000 && sessao_estado() == SES_PEDINDO; i++) { sessao_passo(*agora += 20); usleep(2000); }
    confere("rede: SES_ERRO", sessao_estado() == SES_ERRO);
    confere("rede: motivo REDE, nao expirou", sessao_qr_motivo() == SES_QR_REDE && !sessao_qr_expirou());
    return;
  }
  confere("QR: AGUARDANDO", qrAguardando(agora));
  if (!strcmp(caso, "qr_expirado")) {
    for (i = 0; i < 3000 && sessao_estado() == SES_AGUARDANDO; i++) { sessao_passo(*agora += 20); usleep(2000); }
    confere("remoto: SES_ERRO bem antes do prazo local", sessao_estado() == SES_ERRO && *agora < 600000u);
    confere("remoto: motivo EXPIRADO_REMOTO e expirou", sessao_qr_motivo() == SES_QR_EXPIRADO_REMOTO &&
                                                        sessao_qr_expirou());
  } else {
    bombear(agora, 200);
    confere("pendente: continua AGUARDANDO", sessao_estado() == SES_AGUARDANDO);
    sessao_passo(*agora += 600001u);
    confere("local: SES_ERRO no prazo", sessao_estado() == SES_ERRO);
    confere("local: motivo EXPIRADO_LOCAL e expirou", sessao_qr_motivo() == SES_QR_EXPIRADO_LOCAL &&
                                                      sessao_qr_expirou());
  }
  confere("sem conta gravada", !sessao_logada() && nadaGravadoDe("uQ"));
}

static int pollsNoServidor(void) {
  char c[600]; FILE *f; int n = 0;
  snprintf(c, sizeof c, "%s/polls", ctl());
  f = fopen(c, "r"); if (!f) return 0;
  if (fscanf(f, "%d", &n) != 1) n = 0;
  fclose(f);
  return n;
}
static int contadorCtl(const char *nome) {
  char c[600]; FILE *f; int n = 0;
  snprintf(c, sizeof c, "%s/%s", ctl(), nome);
  f = fopen(c, "r"); if (!f) return 0;
  if (fscanf(f, "%d", &n) != 1) n = 0;
  fclose(f);
  return n;
}
// LACO PARADO: o relogio da sessao passa do prazo e NENHUM sessao_passo roda.
// So o proprio fio, ao receber o 200 retido, pode conferir o prazo.
static void casoPrazo(unsigned *agora, const char *caso) {
  int troca = !strcmp(caso, "qr_prazo_troca"), i;
  SesEstado antes;
  confere("QR: codigo recebido (AGUARDANDO)", qrAguardando(agora));
  portao(troca ? "tv-logins-exchange" : "poll_tv_login_session");
  confere(troca ? "troca 200 retida no portao (TROCANDO)" : "poll \"approved\" retido no portao",
          esperarRecebido(agora) && (!troca || sessao_estado() == SES_TROCANDO));
  antes = sessao_estado();
  avancar(agora, 600001u);
  confere("relogio alem do prazo, sem sessao_passo: estado ainda nao mudou", sessao_estado() == antes);
  liberar();
  for (i = 0; i < 5000 && sessao_estado() == antes; i++) usleep(1000);
  confere("o proprio fio ve o prazo ao receber o 200: SES_ERRO", sessao_estado() == SES_ERRO);
  confere("motivo EXPIRADO_LOCAL", sessao_qr_motivo() == SES_QR_EXPIRADO_LOCAL && sessao_qr_expirou());
  confere("200 tardio descartado: nao logado", !sessao_logada());
  confere("nada gravado da conta do QR", nadaGravadoDe("uQ"));
  bombear(agora, 1500);
  confere("laco de volta: continua SES_ERRO / EXPIRADO_LOCAL, sem conta",
          sessao_estado() == SES_ERRO && sessao_qr_motivo() == SES_QR_EXPIRADO_LOCAL && !sessao_logada());
}
// loginPost repete um 5xx/0 ate 3 vezes (backoff 1 s, 2 s) antes de devolver.
#define LOGIN_POST_HTTP 3
// Poll "approved" e a troca sem resposta (503): persistente ou passageira.
static void casoTroca(unsigned *agora, const char *caso) {
  int i;
  unsigned inicio;
  confere("QR: codigo recebido (AGUARDANDO)", qrAguardando(agora));
  inicio = *agora;
  if (!strcmp(caso, "qr_troca_fora")) {
    for (i = 0; i < 20000 && sessao_estado() != SES_ERRO; i++) { sessao_passo(*agora += 20); usleep(1000); }
    confere("troca sempre 503: SES_ERRO bem antes do prazo", sessao_estado() == SES_ERRO &&
                                                              *agora - inicio < 600000u);
    confere("motivo REDE, nunca expirou", sessao_qr_motivo() == SES_QR_REDE && !sessao_qr_expirou());
    confere("3 trocas seguidas sem resposta (3 HTTP cada no loginPost) antes do erro",
            contadorCtl("trocas") == 3 * LOGIN_POST_HTTP);
    bombear(agora, 1500);
    confere("nenhuma troca a mais depois do erro", contadorCtl("trocas") == 3 * LOGIN_POST_HTTP &&
                                                   sessao_estado() == SES_ERRO);
    confere("sem conta gravada", !sessao_logada() && nadaGravadoDe("uQ"));
  } else {
    for (i = 0; i < 20000 && !sessao_logada(); i++) { sessao_passo(*agora += 20); usleep(1000); }
    confere("1a troca da sessao 503 tolerada, a 2a entra: logado como uQ",
            sessao_logada() && !strcmp(sessao_usuario(), "uQ"));
    confere("servidor: a 1a troca inteira (3 HTTP) e depois um 200", contadorCtl("trocas") == LOGIN_POST_HTTP + 1);
    confere("sessao gravada e a do QR", sessaoGravadaDe("uQ"));
  }
}
static void casoPollRede(unsigned *agora, const char *caso) {
  int i;
  unsigned inicio;
  confere("QR: codigo recebido (AGUARDANDO)", qrAguardando(agora));
  inicio = *agora;
  if (!strcmp(caso, "qr_poll_fora")) {
    for (i = 0; i < 20000 && sessao_estado() == SES_AGUARDANDO; i++) { sessao_passo(*agora += 20); usleep(1000); }
    confere("poll sempre 503: SES_ERRO bem antes do prazo", sessao_estado() == SES_ERRO &&
                                                            *agora - inicio < 600000u);
    confere("motivo REDE, nunca expirou", sessao_qr_motivo() == SES_QR_REDE && !sessao_qr_expirou());
    confere("tolerou falhas antes do erro (>= 5 polls)", pollsNoServidor() >= 5);
  } else {
    for (i = 0; i < 20000 && pollsNoServidor() < 4; i++) { sessao_passo(*agora += 20); usleep(1000); }
    bombear(agora, 100);
    confere("2 polls 503 e depois pending: o servidor viu >= 4 polls", pollsNoServidor() >= 4);
    confere("falha transitoria tolerada: continua AGUARDANDO", sessao_estado() == SES_AGUARDANDO &&
                                                               sessao_qr_motivo() == SES_QR_OK);
  }
  confere("sem conta gravada", !sessao_logada() && nadaGravadoDe("uQ"));
}

static SesEmailErro classeEsperada(const char *caso) {
  if (!strncmp(caso, "errado", 6)) return SES_EMAIL_ERRO_CREDENCIAL;
  if (!strcmp(caso, "naoconfirmado")) return SES_EMAIL_ERRO_NAO_CONFIRMADO;
  if (!strcmp(caso, "limite")) return SES_EMAIL_ERRO_LIMITE;
  return SES_EMAIL_ERRO_SERVIDOR;
}

static void tabelaClasses(void) {
  confere("classe: 400 invalid_credentials = credencial",
          sessao_email_erro_classe_de(400, "{\"error_code\":\"invalid_credentials\"}") == SES_EMAIL_ERRO_CREDENCIAL);
  confere("classe: 400 invalid_grant (formato antigo) = credencial",
          sessao_email_erro_classe_de(400, "{\"error\":\"invalid_grant\"}") == SES_EMAIL_ERRO_CREDENCIAL);
  confere("classe: 400 email_not_confirmed = nao confirmado",
          sessao_email_erro_classe_de(400, "{\"error_code\":\"email_not_confirmed\"}") == SES_EMAIL_ERRO_NAO_CONFIRMADO);
  confere("classe: 429 = limite",
          sessao_email_erro_classe_de(429, NULL) == SES_EMAIL_ERRO_LIMITE);
  confere("classe: 0 e 503 = servidor",
          sessao_email_erro_classe_de(0, NULL) == SES_EMAIL_ERRO_SERVIDOR &&
          sessao_email_erro_classe_de(503, "error code: 503") == SES_EMAIL_ERRO_SERVIDOR);
  confere("classe: 403 sem codigo = recusa HTTP",
          sessao_email_erro_classe_de(403, "{}") == SES_EMAIL_ERRO_RECUSA);
}

static void casoCancelar(unsigned *agora) {
  char *b;
  int i;
  sessao_login_email("pessoa@exemplo.test", "s3nh");
  confere("cancelar: pedido em voo", sessao_estado() == SES_EMAIL);
  sessao_login_email_cancelar();
  confere("cancelar: estado cai para DESLOGADO na hora", sessao_estado() == SES_DESLOGADO);
  sessao_login_email_cancelar();
  confere("cancelar duas vezes e inofensivo", sessao_estado() == SES_DESLOGADO);
  // O servidor falso demora ~1 s e responderia 200 com tokens validos.
  for (i = 0; i < 300; i++) { sessao_passo(*agora += 20); usleep(10000); }
  b = dados_ler("sessao.txt");
  confere("cancelar: resposta tardia descartada (nao logado)", !sessao_logada() && sessao_estado() != SES_LOGADO);
  confere("cancelar: nada gravado", !b);
  confere("cancelar: sem frase de erro", !sessao_erro_email()[0] &&
          sessao_erro_email_classe() == SES_EMAIL_ERRO_NENHUM);
  free(b);
  sessao_login_email("pessoa@exemplo.test", "s3nh");
  confere("cancelar: o pedido seguinte sai", sessao_estado() == SES_EMAIL);
  for (i = 0; i < 4000 && sessao_estado() == SES_EMAIL; i++) { sessao_passo(*agora += 20); usleep(1000); }
  confere("cancelar: e conclui normalmente", sessao_logada());
}

int main(int argc, char **argv) {
  const char *caso = argc > 1 ? argv[1] : "";
  const char *esperado = argc > 2 ? argv[2] : "";
  unsigned agora = 1000;
  int i;
  setvbuf(stdout, NULL, _IOLBF, 0);
  relogioPtr = &agora;
  sessao_teste_relogio(relogioTeste);
  printf("-- sessao_email: %s\n", caso);
  confere("pacote com servidor (falso) configurado", nuvem_pronta());
  if (!strcmp(caso, "classes")) { tabelaClasses(); goto fim; }
  if (!strcmp(caso, "lento")) { casoCancelar(&agora); goto fim; }
  if (!strcmp(caso, "email_ab")) { casoEmailAB(&agora); goto fim; }
  if (!strcmp(caso, "qr_email")) { ctlModo("qr"); casoQrEmail(&agora, 0); goto fim; }
  if (!strcmp(caso, "qr_email_back")) { ctlModo("qr"); casoQrEmail(&agora, 1); goto fim; }
  if (!strcmp(caso, "email_qr")) { casoEmailQr(&agora); goto fim; }
  if (!strncmp(caso, "qr_prazo_", 9)) { casoPrazo(&agora, caso); goto fim; }
  if (!strncmp(caso, "qr_troca_", 9)) { casoTroca(&agora, caso); goto fim; }
  if (!strncmp(caso, "qr_poll_", 8)) { casoPollRede(&agora, caso); goto fim; }
  if (!strncmp(caso, "qr_", 3)) { casoQrMotivo(&agora, caso); goto fim; }
  // Senha com aspas, barra e acento: o corpo tem de sair JSON valido.
  sessao_login_email("pessoa@exemplo.test", "s3nh\"a\\fals@-ção");
  confere("pedido em andamento", sessao_estado() == SES_EMAIL);
  for (i = 0; i < 4000 && sessao_estado() == SES_EMAIL; i++) { sessao_passo(agora += 20); usleep(1000); }
  if (!strcmp(caso, "ok")) {
    char *b = dados_ler("sessao.txt");
    confere("logado como usuario", sessao_logada() && sessao_estado() == SES_LOGADO);
    confere("sessao.txt = acesso, refresh, 0 (igual ao QR)",
            b && !strcmp(b, "x.eyJzdWIiOiJ1MSIsImV4cCI6NDEwMjQ0NDgwMH0.y\nrefresh-falso\n0\n"));
    confere("sub do JWT lido", !strcmp(sessao_usuario(), "u1"));
    confere("sem frase de erro", !sessao_erro_email()[0]);
    free(b);
  } else {
    char *b = dados_ler("sessao.txt");
    printf("  tela: %s\n", sessao_erro_email());
    confere("nao logado, volta a DESLOGADO", !sessao_logada() && sessao_estado() == SES_DESLOGADO);
    confere("nada gravado", !b);
    confere("frase esperada", !strncmp(sessao_erro_email(), esperado, strlen(esperado)));
    confere("classe da falha", sessao_erro_email_classe() == classeEsperada(caso));
    // #223: sem HTTP, o codigo da libcurl vai junto na tela (e no log).
    if (!strcmp(caso, "semservidor"))
      confere("codigo curl na tela", strstr(sessao_erro_email(), "[connection; curl 7]") != NULL);
    free(b);
    // Tentar de novo funciona (o pedido nao fica preso).
    sessao_login_email("pessoa@exemplo.test", "outra");
    confere("segunda tentativa sai", sessao_estado() == SES_EMAIL);
    for (i = 0; i < 4000 && sessao_estado() == SES_EMAIL; i++) { sessao_passo(agora += 20); usleep(1000); }
  }
fim:
  printf("%s\n", falhas ? "FALHOU" : "PASSOU");
  return falhas ? 1 : 0;
}
