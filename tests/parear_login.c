// "Novo codigo" na coluna remota do login (l0neOt, FcGTH, iRxk3): um pedido
// por OK, a renovacao pendente esconde os numeros, a falha (rede ou 20 s sem
// resposta) mostra "--- ---" em $glass-mut, e o ponteiro tambem pede. Inclui o
// login.c inteiro; o --gc-sections descarta o que o teste nao alcanca.
#include "../src/login.c"
#include <assert.h>

static Uint32 tick;
static SesEstado estado;
static const char *codigo;
static const char *pagina = "parear.exemplo/c";
static int redeFalhou, pedidos, mostrouPendente, mostrouFalha, focoNovo;
static PonteiroFn alvoNovo;
static int indiceNovo;

#define TINTA_TESTE 0x0B0C0Eu

Uint32 SDL_GetTicks(void) { return tick; }
int SDL_PushEvent(SDL_Event *e) { (void)e; return 1; }
SesEstado sessao_estado(void) { return estado; }
int sessao_logada(void) { return 0; }
int nuvem_pronta(void) { return 1; }
const char *sessao_url_login(void) { return "https://conta.exemplo/tv"; }
void sessao_passo(unsigned agora) { (void)agora; }
void sessao_login_comecar(void) {}
void sessao_login_email(const char *usuario, const char *segredo) { (void)usuario; (void)segredo; }
void sessao_login_email_cancelar(void) {}
void sessao_login_ui_email(void) {}
void sessao_login_ui_qr(void) {}
const char *sessao_erro_email(void) { return ""; }
SesEmailErro sessao_erro_email_classe(void) { return SES_EMAIL_ERRO_NENHUM; }
SesQrMotivo sessao_qr_motivo(void) { return SES_QR_OK; }
int ajustes_login_codigo(void) { return 1; }
int parear_rede_disponivel(const char *url) { (void)url; return 1; }
int parear_rede_restante(void) { return codigo[0] ? 281 : -1; }
void ajustes_acento(float *r, float *g, float *b) { *r = *g = *b = 1.0f; }
unsigned ajustes_tinta_sobre_acento(void) { return TINTA_TESTE; }
void parear_rede_passo(const char *url, int ligado) { (void)url; (void)ligado; }
const char *parear_rede_codigo(void) { return codigo; }
const char *parear_rede_pagina(void) { return pagina; }
void parear_rede_esquecer(void) {}
int parear_rede_falhou(void) { return redeFalhou; }
int parear_rede_renovar(void) {
  pedidos++;
  codigo = "";
  redeFalhou = 0;
  return 1;
}
void teclado_abrir_fluxo00(int tipo, const char *titulo, const char *dica, int max, const char *alfa,
                         const char *inicial) {
  (void)tipo; (void)titulo; (void)dica; (void)max; (void)alfa; (void)inicial;
}
int teclado_credencial_ime(void) { return TECLADO_TIPO_TEXTO; }
int teclado_fluxo00_ativo(void) { return 0; }
int st_cursor_prefixo(int dono, const char *texto, char *dst, size_t n) {
  (void)dono; (void)texto; (void)dst; (void)n; return 0;
}
void teclado_tipo(int tipo) { (void)tipo; }
void teclado_mascarar(int mascara) { (void)mascara; }
int teclado_mascarado(void) { return 0; }
int teclado_aberto(void) { return 0; }
void teclado_evento(const SDL_Event *evento) { (void)evento; }
void teclado_atualizar(float dt, Uint32 agora) { (void)dt; (void)agora; }
int teclado_resultado(void) { return TECLADO_NADA; }
const char *teclado_texto(void) { return ""; }
void teclado_fechar_imediato(void) {}
void teclado_esquecer(void) {}
const char *i18n(const char *texto) { return texto; }
int layout_modo_mobile(void) { return 0; }
int ajustes_animacoes_reduzidas(void) { return 0; }
int gfx_transformado(void) { return 0; }
int parear_codigo_d64(const char *s) {
  if (!s || strlen(s) != 9 || s[4] != '-') return 0;
  for (int i = 0; i < 4; i++)
    if (s[i] < 'A' || s[i] > 'Z' || s[5 + i] < '0' || s[5 + i] > '9') return 0;
  return 1;
}
static int segundosD64 = 75;
int parear_rede_d64_restante(void) { return parear_codigo_d64(codigo) ? segundosD64 : -1; }
void sessao_convidado_comecar(void) {}
void sessao_convidado_cancelar(void) {}
void boot_atualizar(float dt, int red) { (void)dt; (void)red; }
int boot_ativo(void) { return 0; }
int boot_painel_liberado(void) { return 1; }
void boot_pular(void) {}

TxtEstilo txt_papel_vod(int corpo, int peso) { (void)corpo; (void)peso; return (TxtEstilo)0; }
TxtEstilo txt_papel(int corpo, int peso) { (void)corpo; (void)peso; return (TxtEstilo)0; }
int txt_largura(TxtEstilo estilo, const char *texto) { (void)estilo; (void)texto; return 10; }
TxtLinha txt_linha(TxtEstilo estilo, const char *texto, int r, int g, int b, int a) {
  (void)estilo; (void)texto; (void)r; (void)g; (void)b; (void)a;
  return (TxtLinha){ .h = 60.0f };
}
TxtLinha txt_linha_bruta(TxtEstilo estilo, const char *texto, int r, int g, int b, int a) {
  return txt_linha(estilo, texto, r, g, b, a);
}
static int rotuloNovo;
TxtLinha txt_linha_corta(TxtEstilo estilo, const char *texto, int r, int g, int b, int a, float larg) {
  (void)larg;
  if (!strcmp(texto, "Gerando um código novo…")) mostrouPendente = 1;
  rotuloNovo = !strcmp(texto, "Novo código");
  return txt_linha(estilo, texto, r, g, b, a);
}
float txt_tracking(TxtEstilo estilo, const char *texto, int r, int g, int b,
                   float x, float y, float alpha, float tracking) {
  (void)estilo; (void)x; (void)y; (void)alpha; (void)tracking;
  if (!strcmp(texto, "--- ---")) {
    assert(r == 163 && g == 161 && b == 156);   // $glass-mut
    mostrouFalha = 1;
  }
  return 10.0f;
}
void txt_desenhar_alpha(TxtLinha linha, float x, float y, float alpha) {
  (void)linha; (void)x; (void)y; (void)alpha;
}
void txt_desenhar_tom(TxtLinha linha, float x, float y, float r, float g, float b, float alpha) {
  // O foco do CTA pinta o rotulo na tinta sobre o acento, no desenho da linha branca.
  if (rotuloNovo)
    focoNovo = (int)(r * 255.0f + 0.5f) == (int)(TINTA_TESTE >> 16) &&
               (int)(g * 255.0f + 0.5f) == (int)((TINTA_TESTE >> 8) & 255u) &&
               (int)(b * 255.0f + 0.5f) == (int)(TINTA_TESTE & 255u);
  txt_desenhar_alpha(linha, x, y, alpha);
}
float txt_bloco_corta(TxtEstilo estilo, const char *texto, int r, int g, int b,
                     float x, float y, float larg, float leading, float alpha, int maxLinhas) {
  (void)estilo; (void)texto; (void)r; (void)g; (void)b; (void)x; (void)y; (void)larg;
  (void)alpha; (void)maxLinhas;
  return leading;
}
void gfx_icone(GfxRect r, const char *nome, float cr, float cg, float cb, float ca) {
  (void)r; (void)nome; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_cor(GfxRect r, float raio, float cr, float cg, float cb, float ca) {
  (void)r; (void)raio; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_rect(GfxRect r, GLuint tex, GfxModo modo, float p0, float p1, float p2, float raio,
              float cr, float cg, float cb, float ca) {
  (void)r; (void)tex; (void)modo; (void)p0; (void)p1; (void)p2; (void)raio;
  (void)cr; (void)cg; (void)cb; (void)ca;
}

void ponteiro_alvo(float x, float y, float w, float h, PonteiroFn focar, PonteiroFn rolar,
                   int a, int b) {
  (void)x; (void)y; (void)w; (void)h; (void)rolar; (void)b;
  alvoNovo = focar;
  indiceNovo = a;
}

static void tecla(SDL_Keycode codigoTecla) {
  SDL_Event evento = { .key = { .type = SDL_KEYDOWN, .keysym.sym = codigoTecla } };
  login_evento(&evento);
}

static void conferirColuna(int pendente, int falhou) {
  mostrouPendente = mostrouFalha = focoNovo = 0;
  alvoNovo = NULL;
  desenharCodigoAjuda(0.0f, 0.0f, 700.0f, 1);
  assert(alvoNovo == ptFocoQr && indiceNovo == QF_NOVO && focoNovo);
  assert(mostrouPendente == pendente && mostrouFalha == falhou);
}

static void conferirRenovacao(Uint32 inicio, int status) {
  estado = SES_AGUARDANDO;
  codigo = "111 111";
  pedidos = redeFalhou = 0;
  anim_politica_reduzida = 1;
  login_iniciar();
  tick = inicio;
  login_atualizar(0.0f, tick);   // o primeiro quadro entra na vista
  tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  assert(pedidos == 1);
  login_atualizar(0.0f, tick);
  conferirColuna(1, 0);
  tecla(SDLK_RETURN);            // renovando: o OK nao pede outro
  assert(pedidos == 1);
  login_atualizar(0.0f, tick - 1);
  conferirColuna(1, 0);

  if (status == 503) {
    redeFalhou = 1;
    tick = inicio + 4000;
  } else {
    login_atualizar(0.0f, inicio + 20000);
    conferirColuna(1, 0);
    tick = inicio + 20001;
  }
  login_atualizar(0.0f, tick);
  conferirColuna(0, 1);
  tecla(SDLK_RETURN);
  assert(pedidos == 2);
  login_atualizar(0.0f, tick);
  conferirColuna(1, 0);

  redeFalhou = 1;
  tick += 4000;
  login_atualizar(0.0f, tick);
  conferirColuna(0, 1);
  tecla(SDLK_LEFT);
  assert(focoQr == QF_EMAIL);
  alvoNovo(indiceNovo, 0);
  tecla(SDLK_RETURN);
  assert(pedidos == 3);
  codigo = "222 222";
  login_atualizar(0.0f, tick + 1);
  conferirColuna(0, 0);
}

static void conferirEstreia(void) {
  estado = SES_AGUARDANDO;
  codigo = "012 345";
  pedidos = redeFalhou = 0;
  login_iniciar();
  login_estreia_ativar(1);
  login_atualizar(0, tick);
  assert(login_estreia_abrir(LOGIN_ESTREIA_CODIGO));
  assert(!strcmp(login_estreia_dados().codigo, "012 345"));
  lg21Tocar(LA_RENOVAR, 1);
  lg21Tocar(LA_RENOVAR, 1);
  LoginEstreia d = login_estreia_dados();
  assert(pedidos == 1 && d.qr && !d.codigo[0] && !strcmp(d.status, "Gerando um código novo…"));
  redeFalhou = 1;
  login_atualizar(0, tick += 4000);
  d = login_estreia_dados();
  assert(d.qr && !d.codigo[0] && !strcmp(d.status, "Código indisponível"));
  tecla(SDLK_RETURN);
  assert(pedidos == 2);
  codigo = "890 123";
  login_atualizar(0, ++tick);
  lg21Tocar(LA_CAPA, 1);
  assert(!login_estreia_painel() && !strcmp(login_estreia_dados().codigo, "890 123"));

  codigo = "GKXP-0017";
  login_atualizar(0, ++tick);
  d = login_estreia_dados();
  assert(d.qr && !strcmp(d.codigo, codigo) && d.segundos == segundosD64);
  segundosD64 = 0;
  login_atualizar(0, ++tick);
  d = login_estreia_dados();
  assert(!d.qr && !d.codigo[0] && !strcmp(d.status, "Código expirado"));
}

int main(void) {
  pagina = "parear.exemplo/c";
  assert(!strcmp(lgPaginaExibicao(), "parear.exemplo/c"));
  pagina = "";
  assert(!strcmp(lgPaginaExibicao(), "nuvio.app/tv"));
  pagina = "parear.exemplo/c";
  conferirRenovacao(1000, 0);
  conferirRenovacao(1001, 503);
  conferirEstreia();
  puts("parear login: ok");
  return 0;
}
