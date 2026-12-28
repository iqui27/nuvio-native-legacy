// LOGIN [spec] (Fluxo 00, Lote 1): transicoes, foco e erros, sem janela.
//
// Inclui o login.c inteiro (caminho de PRODUCAO, sem AJUSTES_TESTE) e troca a
// sessao, o codigo remoto e o teclado por stubs dirigidos pelo teste; o
// --gc-sections descarta o desenho. Confere o que o CAPTURE-MAP e o LOTES.md
// pedem e que uma captura nao prova:
//   - foco de entrada de cada vista (Exit sem servidor, Try again nos erros,
//     Sign in with email and password no QR, nenhum nas transicoes) e o reset
//     para Try again ao cair num erro vindo do New code;
//   - setas sem vizinho nao circulam: batem (AnimBorda) e o foco fica;
//   - OK retido (repeat) nunca repete; Exit sem servidor sai UMA vez;
//   - Back por camada: e-mail -> QR (senha apagada), QR -> nada;
//   - campo vazio -> foco no primeiro campo vazio; envio em curso bloqueia OK e
//     setas; Back durante o envio cancela e volta ao QR sem resultado tardio;
//   - foco por tipo de erro: credencial -> Password; servidor, limite, nao
//     confirmado e recusa HTTP -> Sign in.
//   - motivo do QR vem da sessao: expirado (local ou remoto) e falha de rede
//     sao vistas distintas;
//   - URL longa (nao cabe no QR) com codigo remoto valido: sem New code
//     navegavel, a mesma resolucao decide desenho, alvos e foco;
//   - a coluna remota cabe em paisagem a partir de ~1500 px (1920x1080 igual).
#include "../src/login.c"
#include <assert.h>

static int nuvem = 1, logada, pedidosQr, pedidosEmail, cancelados, saidas, abriuCampo;
static SesQrMotivo motivo;
static const char *urlLogin = "https://example.test/tv?code=0123456789abcdef0123456789abcdef";
static SesEstado estado = SES_AGUARDANDO;
static const char *codigoRemoto = "123 456";
static char erroEmailTxt[120];
static SesEmailErro classe;
static int falhas;
// != NENHUM: sessao_login_email conclui na hora (sem servidor, recusa sincrona
// ou fio que responde antes do proximo quadro), sem passar por SES_EMAIL.
static SesEmailErro emailImediato;

#define CONF(c, o) do { if (c) printf("  ok: %s\n", o); else { printf("  FALHA: %s\n", o); falhas++; } } while (0)

Uint32 SDL_GetTicks(void) { return 1000; }
int SDL_PushEvent(SDL_Event *e) { if (e->type == SDL_QUIT) saidas++; return 1; }
SesEstado sessao_estado(void) { return estado; }
int sessao_logada(void) { return logada; }
int nuvem_pronta(void) { return nuvem; }
const char *sessao_url_login(void) { return urlLogin; }
void sessao_passo(unsigned agora) { (void)agora; }
void sessao_login_comecar(void) { pedidosQr++; estado = SES_PEDINDO; }
void sessao_login_email(const char *e, const char *s) {
  assert(e[0] && s[0]);
  pedidosEmail++;
  if (emailImediato != SES_EMAIL_ERRO_NENHUM) {
    estado = SES_DESLOGADO;
    classe = emailImediato;
    snprintf(erroEmailTxt, sizeof erroEmailTxt, "%s", "erro imediato");
    return;
  }
  estado = SES_EMAIL;
  erroEmailTxt[0] = 0;
  classe = SES_EMAIL_ERRO_NENHUM;
}
void sessao_login_email_cancelar(void) { cancelados++; if (estado == SES_EMAIL) estado = SES_DESLOGADO; }
// As transicoes reais da tela (sessao.h): o formulario encerra a tentativa QR;
// a volta cancela o e-mail em voo e pede uma tentativa QR nova.
static int uiEmail, uiQr, esquecidos, editando, resultadoTeclado;
void sessao_login_ui_email(void) {
  uiEmail++;
  if (estado == SES_PEDINDO || estado == SES_AGUARDANDO || estado == SES_TROCANDO || estado == SES_ERRO)
    estado = logada ? SES_LOGADO : SES_DESLOGADO;
}
void sessao_login_ui_qr(void) {
  uiQr++;
  if (estado == SES_EMAIL) sessao_login_email_cancelar();
  if (!logada) sessao_login_comecar();
}
const char *sessao_erro_email(void) { return erroEmailTxt; }
SesEmailErro sessao_erro_email_classe(void) { return classe; }
SesQrMotivo sessao_qr_motivo(void) { return estado == SES_ERRO ? motivo : SES_QR_OK; }
static int codigoLigado = 1, codigoServico = 1, codigoValidade = 296;
int ajustes_login_codigo(void) { return codigoLigado; }
int parear_rede_disponivel(const char *url) { return codigoServico && (!url || strlen(url) <= 400); }
int parear_rede_restante(void) { return codigoValidade; }
void parear_rede_passo(const char *url, int ligado) { (void)url; (void)ligado; }
const char *parear_rede_codigo(void) { return codigoRemoto; }
const char *parear_rede_pagina(void) { return "example.test/pair"; }
void parear_rede_esquecer(void) { esquecidos++; }
int parear_rede_falhou(void) { return 0; }
int parear_rede_renovar(void) { return 1; }
void teclado_abrir_fluxo00(int tipo, const char *titulo, const char *dica, int max, const char *alfa,
                          const char *inicial) {
  (void)tipo;
  (void)dica; (void)max; (void)alfa; (void)inicial;
  abriuCampo = !strcmp(titulo, "E-mail") ? 1 : !strcmp(titulo, "Senha") ? 2 : -1;
  editando = 1;
}
void teclado_tipo(int tipo) { (void)tipo; }
void teclado_mascarar(int mascara) { (void)mascara; }
int teclado_mascarado(void) { return 1; }
int teclado_aberto(void) { return editando; }
int teclado_fluxo00_ativo(void) { return editando; }
int teclado_credencial_ime(void) { return 0; }
void teclado_evento(const SDL_Event *evento) {
  if (editando && evento->type == SDL_KEYDOWN && !evento->key.repeat &&
      evento->key.keysym.sym == SDLK_ESCAPE) {
    editando = 0;
    resultadoTeclado = TECLADO_CANCELOU;
  }
}
void teclado_atualizar(float dt, Uint32 agora) { (void)dt; (void)agora; }
int teclado_resultado(void) {
  int resultado = resultadoTeclado;
  resultadoTeclado = TECLADO_NADA;
  return resultado;
}
const char *teclado_texto(void) { return ""; }
void teclado_fechar_imediato(void) { editando = 0; resultadoTeclado = TECLADO_NADA; }
void teclado_esquecer(void) {}
const char *i18n(const char *texto) { return texto; }
static int mobile;
int layout_modo_mobile(void) { return mobile; }
int ajustes_animacoes_reduzidas(void) { return 0; }
int gfx_transformado(void) { return 0; }
int parear_codigo_d64(const char *s) {
  if (!s || strlen(s) != 9 || s[4] != '-') return 0;
  for (int i = 0; i < 4; i++)
    if (s[i] < 'A' || s[i] > 'Z' || s[5 + i] < '0' || s[5 + i] > '9') return 0;
  return 1;
}
int parear_rede_d64_restante(void) { return -1; }
void sessao_convidado_comecar(void) { estado = SES_CONVIDADO_PEDINDO; }
void sessao_convidado_cancelar(void) { if (estado == SES_CONVIDADO_PEDINDO) estado = SES_DESLOGADO; }
void boot_atualizar(float dt, int red) { (void)dt; (void)red; }
int boot_ativo(void) { return 0; }
int boot_painel_liberado(void) { return 1; }
void boot_pular(void) {}

static void teclaR(SDL_Keycode k, int repetida) {
  SDL_Event e = { .key = { .type = SDL_KEYDOWN, .repeat = (Uint8)repetida, .keysym.sym = k } };
  login_evento(&e);
}
static void tecla(SDL_Keycode k) { teclaR(k, 0); }
static void quadro(void) { login_atualizar(1.0f / 60.0f, 1000); }
static void semBatida(void) { memset(&bordaH, 0, sizeof bordaH); memset(&bordaV, 0, sizeof bordaV); }
static int bateu(void) { return bordaH.alvo != 0.0f || bordaV.alvo != 0.0f; }

static void entrar(SesEstado st, int comNuvem) {
  nuvem = comNuvem; estado = st; motivo = st == SES_ERRO ? SES_QR_REDE : SES_QR_OK;
  logada = st == SES_LOGADO; codigoRemoto = "123 456";
  pedidosQr = pedidosEmail = cancelados = saidas = 0; abriuCampo = 0;
  editando = 0; resultadoTeclado = TECLADO_NADA;
  login_iniciar();
  // login_iniciar pede o codigo (o stub vai a PEDINDO); a sessao responde com
  // o estado que o caso quer antes do primeiro quadro.
  CONF(pedidosQr == (comNuvem && st != SES_LOGADO), "entrar: pede o QR so com servidor");
  estado = st; pedidosQr = 0;
  quadro();
  semBatida();
}

static void semServidor(void) {
  puts("-- sem servidor (j97lS)");
  entrar(SES_DESLOGADO, 0);
  CONF(focoQr == QF_SAIR, "foco de entrada: Exit");
  CONF(pedidosQr == 0, "sem servidor nao pede codigo");
  tecla(SDLK_LEFT);
  CONF(focoQr == QF_SAIR && bateu(), "seta sem vizinho bate e o foco fica");
  semBatida();
  teclaR(SDLK_RETURN, 1);
  CONF(saidas == 0, "OK retido (repeat) nao sai");
  tecla(SDLK_RETURN);
  tecla(SDLK_RETURN);
  tecla(SDLK_ESCAPE);
  CONF(saidas == 1, "Exit sai UMA vez (OK, OK e Back)");
}

static void qrAguardando(void) {
  puts("-- QR aguardando / renovando (l0neOt, FcGTH)");
  entrar(SES_AGUARDANDO, 1);
  CONF(focoQr == QF_EMAIL, "foco de entrada: Sign in with email and password");
  tecla(SDLK_DOWN);
  CONF(focoQr == QF_EMAIL && bateu(), "BAIXO na pilula do e-mail nao circula");
  semBatida();
  tecla(SDLK_RIGHT);
  CONF(focoQr == QF_NOVO, "DIREITA vai para New code");
  tecla(SDLK_UP);
  CONF(focoQr == QF_NOVO && bateu(), "CIMA no New code bate e fica");
  semBatida();
  tecla(SDLK_RETURN);
  CONF(renovando == 1, "OK no New code pede um codigo novo");
  codigoRemoto = "";
  quadro();
  CONF(focoQr == QF_NOVO, "renovando: o foco fica no New code (mesma vista)");
  tecla(SDLK_ESCAPE);
  CONF(saidas == 0 && focoQr == QF_NOVO && !modo, "Back no QR nao sai nem muda nada");
  // O codigo do QR falhou no meio da renovacao: a vista muda e o foco vai
  // para Try again (zUuc6), nao fica num New code que nao existe mais.
  estado = SES_ERRO;
  motivo = SES_QR_REDE;
  quadro();
  CONF(focoQr == QF_RETRY, "erro vindo do New code: foco reseta para Try again");
  CONF(vista() == LV_ERRO_REDE, "motivo rede: vista de erro de rede (zUuc6)");
  motivo = SES_QR_EXPIRADO_REMOTO;
  quadro();
  CONF(focoQr == QF_RETRY && vista() == LV_EXPIRADO, "expirado remoto (efx73): foco em Try again");
  motivo = SES_QR_EXPIRADO_LOCAL;
  quadro();
  CONF(vista() == LV_EXPIRADO, "expirado local (efx73): mesma vista");
  motivo = SES_QR_RECUSA;
  quadro();
  CONF(vista() == LV_ERRO_REDE, "recusa: vista de erro, nao de expirado");
}

static void qrLongo(void) {
  static char longa[300];
  puts("-- URL longa com codigo remoto valido (gn4Wi)");
  memset(longa, 'a', sizeof longa - 1);
  memcpy(longa, "https://example.test/tv?code=", 29);
  urlLogin = longa;
  entrar(SES_AGUARDANDO, 1);
  CONF(!qrOk() && codigoRemoto[0], "a URL nao cabe no QR e o codigo remoto existe");
  CONF(!alvoExiste(QF_NOVO), "sem New code fantasma");
  tecla(SDLK_RIGHT);
  CONF(focoQr == QF_EMAIL && bateu(), "DIREITA nao chega a um New code invisivel");
  semBatida();
  tecla(SDLK_UP);
  CONF(focoQr == QF_EMAIL, "CIMA tambem nao");
  tecla(SDLK_RETURN);
  CONF(modo == LG_EMAIL, "OK segue no e-mail");
  urlLogin = "https://example.test/tv?code=0123456789abcdef0123456789abcdef";
  tecla(SDLK_ESCAPE);
  CONF(estado == SES_PEDINDO, "a volta pede uma tentativa QR nova");
  estado = SES_AGUARDANDO;   // o codigo novo chegou
  quadro();
  CONF(qrOk() && alvoExiste(QF_NOVO), "URL curta de novo: New code volta");
}

static void faixas(void) {
  puts("-- coluna remota por tamanho de tela");
  CONF(lgColunaCabe(1920, 1080), "1920x1080: coluna remota");
  CONF(lgColunaCabe(1500, 1080), "1500x1080: coluna remota restaurada");
  CONF(!lgColunaCabe(1100, 1080), "1100x1080: faixa estreita sem coluna");
  CONF(!lgColunaCabe(1080, 1920), "1080x1920 (retrato): sem coluna");
  CONF(lgCartaoLargoW(1920) == LG_CARTAO_QR_W, "1920: cartao largo de 1440");
  CONF(lgCartaoLargoW(1500) == 1500 - 2 * LG_PAD, "1500: cartao ate a margem segura");
}

static void qrErro(void) {
  puts("-- QR erro de rede (zUuc6) e expirado (efx73)");
  entrar(SES_ERRO, 1);
  CONF(focoQr == QF_RETRY, "foco de entrada: Try again");
  tecla(SDLK_UP);
  CONF(focoQr == QF_RETRY && bateu(), "CIMA no Try again bate");
  semBatida();
  tecla(SDLK_DOWN);
  CONF(focoQr == QF_EMAIL, "BAIXO vai para o e-mail");
  tecla(SDLK_DOWN);
  CONF(focoQr == QF_EMAIL && bateu(), "BAIXO no ultimo nao circula");
  semBatida();
  tecla(SDLK_UP);
  tecla(SDLK_RETURN);
  CONF(pedidosQr == 1, "OK no Try again pede o QR de novo");
  CONF(focoQr == QF_EMAIL || focoQr == QF_RETRY, "o pedido nao deixa foco invalido");
  quadro();
  CONF(focoQr == QF_EMAIL, "pedindo (ljmO9): foco no e-mail");
}

static void transicoes(void) {
  puts("-- trocando (pRoie) e pronto (yRf5i)");
  entrar(SES_TROCANDO, 1);
  CONF(focoQr == -1, "trocando: nenhum foco");
  tecla(SDLK_DOWN); tecla(SDLK_RETURN);
  CONF(focoQr == -1 && pedidosQr == 0 && !modo, "trocando: entrada bloqueada");
  entrar(SES_LOGADO, 1);
  logada = 1;
  quadro();
  CONF(focoQr == -1, "pronto: nenhum foco");
}

static void formulario(void) {
  static const struct { SesEmailErro c; int foco; const char *nome; } ERROS[] = {
    { SES_EMAIL_ERRO_CREDENCIAL, LE_SENHA, "credencial (BcLyM) -> Password" },
    { SES_EMAIL_ERRO_SERVIDOR, LE_ENTRAR, "servidor (soc0k) -> Sign in" },
    { SES_EMAIL_ERRO_LIMITE, LE_ENTRAR, "limite (KqJH0) -> Sign in" },
    { SES_EMAIL_ERRO_NAO_CONFIRMADO, LE_ENTRAR, "nao confirmado (x4IZB) -> Sign in" },
    { SES_EMAIL_ERRO_RECUSA, LE_ENTRAR, "recusa HTTP (OFss6) -> Sign in" },
  };
  size_t i;
  puts("-- formulario de e-mail (P4iOpp e variantes)");
  entrar(SES_AGUARDANDO, 1);
  email[0] = 0;
  { int e0 = esquecidos, u0 = uiEmail;
    tecla(SDLK_RETURN);
    CONF(modo == LG_EMAIL && foco == LE_EMAIL, "OK na pilula abre o e-mail com foco no campo Email");
    CONF(uiEmail == u0 + 1 && estado == SES_DESLOGADO && esquecidos > e0,
         "abrir o formulario encerra a tentativa QR (sessao) e o codigo remoto"); }
  tecla(SDLK_UP);
  CONF(foco == LE_EMAIL && bateu(), "CIMA no Email bate");
  semBatida();
  tecla(SDLK_RETURN);
  CONF(abriuCampo == 1, "OK no Email abre a modal do e-mail");
  tecla(SDLK_DOWN);
  CONF(foco == LE_EMAIL && editando, "seta da modal nao move o foco do formulario");
  tecla(SDLK_ESCAPE);
  tecla(SDLK_DOWN);
  quadro();
  CONF(modo == LG_EMAIL && foco == LE_EMAIL && !editando, "Back cancela apenas a edicao");
  tecla(SDLK_DOWN); tecla(SDLK_RIGHT);
  CONF(foco == LE_MOSTRAR, "Password -> DIREITA -> Show");
  tecla(SDLK_RIGHT);
  CONF(foco == LE_MOSTRAR && bateu(), "DIREITA no Show bate");
  semBatida();
  tecla(SDLK_LEFT); tecla(SDLK_DOWN); tecla(SDLK_DOWN);
  CONF(foco == LE_QR, "Password -> Sign in -> Use QR code");
  tecla(SDLK_DOWN);
  CONF(foco == LE_QR && bateu(), "BAIXO no ultimo nao circula");
  semBatida();
  tecla(SDLK_UP);
  // eBRl8: vazio -> primeiro campo vazio.
  tecla(SDLK_RETURN);
  CONF(pedidosEmail == 0 && aviso[0] && foco == LE_EMAIL, "tudo vazio: aviso e foco no Email");
  snprintf(email, sizeof email, "%s", "pessoa@example.test");
  foco = LE_ENTRAR;
  tecla(SDLK_RETURN);
  CONF(pedidosEmail == 0 && foco == LE_SENHA, "senha vazia: foco no Password");
  for (i = 0; i < sizeof ERROS / sizeof ERROS[0]; i++) {
    snprintf(senha, sizeof senha, "%s", "segredo");
    foco = LE_ENTRAR;
    tecla(SDLK_RETURN);
    CONF(pedidosEmail == (int)i + 1 && estado == SES_EMAIL, "OK em Sign in envia");
    CONF(!senha[0], "a senha sai da memoria da tela no envio");
    tecla(SDLK_RETURN); tecla(SDLK_UP); tecla(SDLK_DOWN);
    CONF(pedidosEmail == (int)i + 1 && foco == LE_ENTRAR, "envio em curso: OK e setas bloqueados");
    quadro();
    estado = SES_DESLOGADO;
    classe = ERROS[i].c;
    snprintf(erroEmailTxt, sizeof erroEmailTxt, "%s", "erro");
    quadro();
    CONF(foco == ERROS[i].foco && mostrarErroEmail, ERROS[i].nome);
  }
  // X2reta: Back durante "Entrando…" cancela e volta ao QR.
  snprintf(senha, sizeof senha, "%s", "segredo");
  foco = LE_ENTRAR;
  pedidosQr = 0;
  tecla(SDLK_RETURN);
  teclaR(SDLK_ESCAPE, 1);
  CONF(cancelados == 0 && modo == LG_EMAIL, "Back retido (repeat) nao cancela");
  tecla(SDLK_ESCAPE);
  CONF(cancelados == 1 && modo == LG_QR && estado != SES_EMAIL, "Back no envio cancela e volta ao QR");
  CONF(pedidosQr == 1, "e pede o QR de novo");
  estado = SES_AGUARDANDO;
  erroEmailTxt[0] = 0; classe = SES_EMAIL_ERRO_NENHUM;
  quadro();
  CONF(focoQr == QF_EMAIL && !mostrarErroEmail, "nenhum resultado tardio na volta");
  // Back no formulario (sem envio): volta ao QR e apaga a senha.
  tecla(SDLK_RETURN);
  CONF(estado == SES_DESLOGADO, "reabrir o formulario encerra de novo a tentativa QR");
  snprintf(senha, sizeof senha, "%s", "segredo");
  { int q0 = pedidosQr, u0 = uiQr;
    tecla(SDLK_ESCAPE);
    CONF(modo == LG_QR && !senha[0] && cancelados == 1, "Back no formulario: QR, senha apagada, sem cancelar nada");
    CONF(uiQr == u0 + 1 && pedidosQr == q0 + 1 && estado == SES_PEDINDO,
         "Back sem envio comeca uma tentativa QR nova"); }
  estado = SES_AGUARDANDO;
  quadro();
  tecla(SDLK_ESCAPE);
  CONF(modo == LG_QR && saidas == 0, "Back no QR nao herda o Exit");
  // QiNlD: com o e-mail ja digitado, o formulario reabre no Password.
  tecla(SDLK_RETURN);
  CONF(foco == LE_SENHA, "e-mail preenchido: foco de entrada no Password");
}

// P2 rodada 5: o envio e registrado antes do despacho. A conclusao que chega
// antes do proximo quadro (ou sem nunca passar por SES_EMAIL) ainda leva erro
// e foco, uma vez so; Back depois dela nao reabre a tentativa.
static void envioImediato(void) {
  static const struct { SesEmailErro c; int foco; const char *nome; } CASOS[] = {
    { SES_EMAIL_ERRO_CREDENCIAL, LE_SENHA, "falha imediata de credencial -> Password com erro" },
    { SES_EMAIL_ERRO_SERVIDOR, LE_ENTRAR, "falha imediata de servidor -> Sign in com erro" },
  };
  size_t i;
  puts("-- envio com conclusao imediata");
  for (i = 0; i < sizeof CASOS / sizeof CASOS[0]; i++) {
    entrar(SES_AGUARDANDO, 1);
    tecla(SDLK_RETURN);
    snprintf(email, sizeof email, "%s", "pessoa@example.test");
    snprintf(senha, sizeof senha, "%s", "segredo");
    foco = LE_ENTRAR;
    emailImediato = CASOS[i].c;
    tecla(SDLK_RETURN);
    emailImediato = SES_EMAIL_ERRO_NENHUM;
    CONF(pedidosEmail == 1 && estado == SES_DESLOGADO && !senha[0], "envio saiu e concluiu na hora");
    quadro();
    CONF(foco == CASOS[i].foco && mostrarErroEmail && modo == LG_EMAIL, CASOS[i].nome);
    CONF(!esperando, "a conclusao e consumida uma vez");
    mostrarErroEmail = 0;
    foco = LE_MOSTRAR;
    quadro();
    CONF(foco == LE_MOSTRAR && !mostrarErroEmail, "quadro seguinte nao reaplica erro nem foco");
  }
  // Back logo apos enviar (antes do quadro) cancela; a tentativa nao e retomada.
  entrar(SES_AGUARDANDO, 1);
  tecla(SDLK_RETURN);
  snprintf(senha, sizeof senha, "%s", "segredo");
  foco = LE_ENTRAR;
  emailImediato = SES_EMAIL_ERRO_CREDENCIAL;
  tecla(SDLK_RETURN);
  emailImediato = SES_EMAIL_ERRO_NENHUM;
  tecla(SDLK_ESCAPE);
  estado = SES_AGUARDANDO;
  quadro();
  CONF(modo == LG_QR && !esperando && !mostrarErroEmail && pedidosEmail == 1,
       "Back antes do quadro: sem erro tardio e sem reenvio");
}

static void estreia(void) {
  puts("-- D00.1 e A01: a capa compartilha o login, sem convidado");
  entrar(SES_AGUARDANDO, 1);
  login_convidado_habilitar(1);
  login_estreia_ativar(1);
  LoginEstreia d = login_estreia_dados();
  CONF(!login_estreia_painel() && !lgConvidado(), "capa nao abre painel nem oferece convidado");
  CONF(d.qr && !strcmp(d.codigo, "123 456") && !strcmp(d.pagina, "example.test/pair") &&
       d.segundos == 296 && !strcmp(d.status, "Válido por 4:56"), "QR, numeros e prazo reais");
  CONF(!login_estreia_abrir(-1) && !login_estreia_painel(), "destino invalido ignorado");
  int antigos = esquecidos, qr = uiQr;
  CONF(login_estreia_abrir(LOGIN_ESTREIA_CELULAR), "celular abre o QR da capa");
  CONF(!login_estreia_abrir(LOGIN_ESTREIA_EMAIL), "nova abertura nao sobrepoe o painel");
  teclaR(SDLK_ESCAPE, 1);
  CONF(login_estreia_painel(), "Back retido nao fecha a camada");
  tecla(SDLK_RETURN);
  CONF(lg21.codigo && !strcmp(login_estreia_dados().codigo, d.codigo), "Usar codigo preserva numeros");
  tecla(SDLK_DELETE);
  CONF(!login_estreia_painel(), "Delete no codigo retorna a capa");
  login_estreia_abrir(LOGIN_ESTREIA_CELULAR);
  tecla(SDLK_AC_BACK);
  CONF(!login_estreia_painel() && esquecidos == antigos && uiQr == qr && !pedidosQr,
       "QR e codigo voltam sem descartar nem duplicar a tentativa");

  codigoLigado = 0;
  d = login_estreia_dados();
  CONF(d.qr && !d.codigoAtivo && !d.codigo[0], "ajuste desligado oculta numeros sem ocultar QR");
  codigoLigado = 1; codigoServico = 0;
  d = login_estreia_dados();
  CONF(!d.codigoAtivo && !d.codigo[0] && d.qr, "pacote sem servico de codigo ainda aceita QR");
  codigoServico = 1;
  const char *curta = urlLogin;
  char longa[480];
  snprintf(longa, sizeof longa, "https://example.test/login?code=%0200d", 1);
  urlLogin = longa;
  d = login_estreia_dados();
  CONF(!d.qr && !strcmp(d.codigo, "123 456"), "URL que nao cabe no QR ainda permite a entrada manual");
  login_estreia_abrir(LOGIN_ESTREIA_CELULAR);
  int a[4];
  CONF(lg21Acoes(d, a) && a[0] == LA_RENOVAR, "sem QR, o codigo exibido tambem pode ser renovado");
  tecla(SDLK_ESCAPE);
  snprintf(longa, sizeof longa, "https://example.test/login?code=%0420d", 1);
  d = login_estreia_dados();
  CONF(!d.qr && !d.codigoAtivo && !d.codigo[0], "URL recusada pelo pareamento nao deixa o codigo em espera");
  urlLogin = curta;
  codigoValidade = 0;
  d = login_estreia_dados();
  CONF(!d.qr && !d.codigo[0] && !d.pagina[0] && !d.segundos, "prazo esgotado retira QR e codigo");
  login_estreia_abrir(LOGIN_ESTREIA_CODIGO);
  tecla(SDLK_RETURN);
  CONF(pedidosQr == 1 && estado == SES_PEDINDO && !login_estreia_dados().qr,
       "Gerar novo codigo pede uma unica tentativa, sem mostrar URL velha");
  codigoValidade = 296;
  estado = SES_AGUARDANDO;
  quadro();
  tecla(SDLK_ESCAPE);
  estado = SES_ESCANEADO;
  quadro();
  d = login_estreia_dados();
  CONF(login_estreia_painel() && !d.qr && !d.codigo[0], "leitura na capa abre confirmacao e esconde dados");
  lg21Tocar(LA_EMAIL, 0);
  CONF(login_estreia_painel() && estado == SES_ESCANEADO && modo == LG_QR, "toque da tela anterior e descartado");
  tecla(SDLK_ESCAPE);
  CONF(!login_estreia_painel() && estado == SES_PEDINDO && pedidosQr == 2,
       "cancelar leitura reinicia uma unica vez e devolve a capa");
  estado = SES_ERRO; motivo = SES_QR_RECUSA;
  quadro();
  d = login_estreia_dados();
  CONF(!d.qr && !d.codigo[0] && !strcmp(d.status, "Acesso recusado"), "recusa e diferente de rede ou prazo");
  CONF(telaAnterior < 0, "recusa nao redesenha o codigo antigo na transicao");
  login_estreia_abrir(LOGIN_ESTREIA_CELULAR);
  tecla(SDLK_RETURN);
  CONF(estado == SES_PEDINDO && pedidosQr == 3, "Tentar de novo na recusa reabre o pedido");
  tecla(SDLK_ESCAPE);

  email[0] = 0;
  login_estreia_abrir(LOGIN_ESTREIA_EMAIL);
  tecla(SDLK_RETURN);
  CONF(modo == LG_EMAIL && editando && abriuCampo == 1 && !login_estreia_dados().qr,
       "e-mail entra no formulario real com teclado e cancela a tentativa antiga");
  tecla(SDLK_ESCAPE); quadro();
  CONF(login_estreia_painel() && !editando && modo == LG_EMAIL, "primeiro Back fecha so o teclado");
  snprintf(email, sizeof email, "pessoa@example.test");
  snprintf(senha, sizeof senha, "teste");
  foco = LE_ENTRAR; senhaVisivel = 1;
  tecla(SDLK_RETURN);
  tecla(SDLK_BACKSPACE);
  CONF(!login_estreia_painel() && cancelados == 1 && !senha[0] && !senhaVisivel &&
       !esperando && estado == SES_PEDINDO && pedidosQr == 4,
       "Back no envio cancela, descarta senha e retoma uma unica tentativa na capa");
  estado = SES_TROCANDO;
  quadro();
  tecla(SDLK_ESCAPE);
  CONF(login_estreia_painel() && !login_concluido() && pedidosQr == 4, "troca nao e sucesso nem reabre sessao");
  estado = SES_LOGADO; logada = 1;
  for (int i = 0; i < 60; i++) quadro();
  CONF(login_concluido(), "a sessao real conclui depois da saida");
  login_estreia_ativar(0);
  login_convidado_habilitar(0);

  entrar(SES_DESLOGADO, 0);
  login_estreia_ativar(1);
  d = login_estreia_dados();
  CONF(!d.servidor && !d.codigoAtivo && !d.qr && !d.codigo[0], "sem servidor, nenhum dado inventado");
  for (int i = LOGIN_ESTREIA_CELULAR; i <= LOGIN_ESTREIA_CODIGO; i++) {
    CONF(login_estreia_abrir(i) && vista() == LV_SEM_SERVIDOR && modo == LG_QR,
         "todos os acessos mostram a informacao do pacote sem servidor");
    tecla(i == LOGIN_ESTREIA_EMAIL ? SDLK_ESCAPE : SDLK_RETURN);
    CONF(!login_estreia_painel() && !pedidosQr && !saidas, "Voltar sem servidor retorna a capa, sem sair");
  }
  entrar(SES_AGUARDANDO, 1);
  CONF(!login_estreia_abrir(LOGIN_ESTREIA_EMAIL), "login_iniciar desativa a integracao");
  mobile = 1;
  login_estreia_ativar(1);
  CONF(!login_estreia_abrir(LOGIN_ESTREIA_CELULAR), "modo mobile conserva o login anterior");
  mobile = 0;
}

int main(void) {
  anim_politica_reduzida = 0;
  // Arranque com sessao restaurada: sem passar por login_iniciar nem pela
  // animacao de saida, a conta ja esta concluida para os gates da Home.
  logada = 1;
  CONF(login_concluido(), "sessao restaurada conclui sem animacao de login");
  logada = 0;
  semServidor();
  qrAguardando();
  qrErro();
  qrLongo();
  faixas();
  transicoes();
  formulario();
  envioImediato();
  estreia();
  {
    puts("-- P1-1 voltar para tela chamadora");
    entrar(SES_AGUARDANDO, 1);
    login_permitir_voltar(1);
    CONF(login_pediu_voltar() == 0, "inicialmente sem pedido de volta");
    tecla(SDLK_BACKSPACE);
    CONF(login_pediu_voltar() == 1 && login_pediu_voltar() == 0,
         "Backspace na raiz QR pede volta uma vez quando permitido");
    // No formulario de e-mail com campo/OSK aberto, Backspace NAO sai da tela de login
    tecla(SDLK_RETURN);
    CONF(modo == LG_EMAIL, "entrou no formulario de e-mail");
    campoAberto = 0; editando = 1;
    tecla(SDLK_BACKSPACE);
    CONF(login_pediu_voltar() == 0, "Backspace com OSK aberto nao aborta TELA_LOGIN");
    editando = 0; campoAberto = -1;
    tecla(SDLK_BACKSPACE); // fecha formulario -> volta ao QR
    CONF(modo == LG_QR && login_pediu_voltar() == 0, "Backspace no formulario volta ao QR, nao aborta login");
    // Sem servidor, se permitirVoltar==1 pede volta em vez de quit
    int s0 = saidas;
    entrar(SES_DESLOGADO, 0);
    login_permitir_voltar(1);
    quadro();
    tecla(SDLK_ESCAPE);
    CONF(login_pediu_voltar() == 1 && saidas == s0, "sem servidor com retorno volta ao chamador");
    login_permitir_voltar(0);
    nuvem = 1;
    entrar(SES_AGUARDANDO, 1);
    tecla(SDLK_ESCAPE);
    CONF(login_pediu_voltar() == 0, "com permitirVoltar=0 Back no QR nao pede retorno");
  }
  {
    puts("-- #737: composicao da linha da sonda TLS");
    // lgCompSonda e funcao pura do login.c incluido acima: a linha so existe
    // com a classe TLS no motivo, e le os tres numeros na ordem da sonda.
    char out[96];
    int r3[3] = { 35, 35, 0 };
    const char *tls = "A conexão segura (TLS) não fechou. [TLS; curl 35]";
    CONF(lgCompSonda(tls, r3, out, sizeof out) == 1, "classe TLS compoe a linha");
    CONF(!strcmp(out, "sonda tls: bundle=35 sistema=35 semca=0"), "ordem bundle/sistema/semca exata");
    CONF(lgCompSonda("O nome do servidor não foi encontrado (DNS). [DNS; curl 6]", r3, out, sizeof out) == 0,
         "falha de DNS nunca mostra sonda velha");
    CONF(lgCompSonda(NULL, r3, out, sizeof out) == 0, "sem motivo nao compoe");
    CONF(lgCompSonda(tls, NULL, out, sizeof out) == 0, "sem numeros nao compoe");
  }
  printf("fluxo00_lote1: %s\n", falhas ? "FALHOU" : "ok");
  return falhas ? 1 : 0;
}
