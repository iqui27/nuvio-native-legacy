#include "tecladocel.h"
#include "ajustes_cena.h"
#include "companion.h"
#include "motion_nuvio.h"
#include "perfilinfantil.h"
#include "perfis.h"
#include "redesaude.h"
#include "sessao.h"
#include "teclado.h"
#include "teclavoltar.h"
#include "tex_cache.h"
#include <time.h>

#define TC_W 1480.0f
#define TC_H  800.0f
#define TC_ESPERA_S 25.0f   // sem o celular abrir: "nao respondeu"
#define TC_VOO_S    0.72f
#define TC_LETRAS   40
enum { F_FORA = 0, F_CONVITE, F_CONECTAR, F_PERMITIR, F_CHAMANDO, F_ESCREVENDO, F_VOO, F_CHEGOU, F_SEM };
enum { A_NADA = 0, A_CONECTAR, A_CONTROLE, A_OUTRO, A_VOLTAR, A_NAO, A_PERMITIR, A_SALVAR, A_CORRIGIR, A_CHAMAR, A_REDE };

// --- O COMPANION, por tras de poucas perguntas (os testes trocam por um de mentira) ------
#ifdef NV_TESTE_TECLADOCEL
#include "../tests/tecladocel_falso.inc"
#else
static int coPode(void) {
  return companion_disponivel() && sessao_logada() && !perfil_infantil_ativo() && !perfis_precisa_escolher() && !rede_saude_offline();
}
static int coPares(char *nome, size_t n) {   // celulares que este perfil pode chamar
  CompDispositivo d[COMP_MAX_DISPOSITIVOS];
  int i, k = 0, t = companion_dispositivos(d, COMP_MAX_DISPOSITIVOS);
  for (i = 0; i < t; i++) {
    if (!d[i].celId[0] || (!d[i].escopoCasa && d[i].perfilDono != perfis_ativo())) continue;
    if (!k++) snprintf(nome, n, "%s", d[i].nome);
  }
  return k;
}
static int coChamar(char *nome, size_t n) { return companion_convidar_perfil(COMP_MOTIVO_TEXTO, nome, n); }
static void coCancelar(void) { companion_chamar_celular(NULL, "cancelado"); }
static unsigned coAbertos(char *nome, size_t n) { return companion_chamados_abertos(nome, n); }
static void coParear(void) { companion_iniciar_pareamento(0); }
static void coParearFim(void) { companion_cancelar_pareamento(); }
static int coPar(CompPareamentoInfo *p) {
  CompConfirmacao c;
  while (companion_pegar_confirmacao(&c)) {}   // a pergunta e desta folha
  return companion_estado_pareamento(p);
}
static void coDecidir(const char *cel, int sim) { companion_confirmar_pareamento(cel, sim); }
#endif

static struct {
  int fase, id, foco, pareando;
  float t, tela;                 // tempo na fase; troca da tela do celular 0..1
  int telaDe, telaPara;
  unsigned abertos;
  NvMola sobe, bot[3], toque;
  char ctx[140], campo[140], nome[COMP_NOME_MAX], de[COMP_NOME_MAX];
  int senha;
  CompPareamentoInfo par;
  char voo[TC_LETRAS][8];        // as letras no ar
  float vooX[TC_LETRAS];
  int nVoo;
} C;

static int reduz(void) { return ajustes_animacoes_reduzidas() || anim_politica_reduzida; }
int tecladocel_aberta(void) { return C.fase && teclado_aberto() && teclado_campo_id() == C.id; }
void tecladocel_remetente(const char *nome) { snprintf(C.de, sizeof C.de, "%s", nome ? nome : ""); }

// --- FASES ------------------------------------------------------------------------------
enum { T_AVISO = 0, T_CODIGO, T_ESPERA, T_ESCREVE };
static int telaDe(int f) { return f == F_CONECTAR ? T_CODIGO : f == F_PERMITIR ? T_ESPERA : f == F_ESCREVENDO || f == F_VOO || f == F_CHEGOU ? T_ESCREVE : T_AVISO; }
static int parFalhou(void) { return C.par.estado == COMP_PAR_EXPIRADO || C.par.estado == COMP_PAR_ERRO || C.par.estado == COMP_PAR_BLOQUEADO || C.par.estado == COMP_PAR_RECUSADO; }
static int acoes(int *a) {
  int n = 0;
  switch (C.fase) {
    case F_CONVITE: a[n++] = A_CONECTAR; a[n++] = A_CONTROLE; break;
    case F_CONECTAR: a[n++] = A_OUTRO; if (parFalhou()) a[n++] = A_REDE; a[n++] = A_VOLTAR; break;
    case F_PERMITIR:
      if (C.par.estado == COMP_PAR_PENDENTE) { a[n++] = A_NAO; a[n++] = A_PERMITIR; }
      break;
    case F_CHAMANDO: a[n++] = A_CONTROLE; a[n++] = A_CONECTAR; break;
    case F_ESCREVENDO: a[n++] = A_CONTROLE; break;
    case F_CHEGOU: a[n++] = A_SALVAR; a[n++] = A_CORRIGIR; a[n++] = A_CONTROLE; break;
    case F_SEM: a[n++] = A_CHAMAR; a[n++] = A_REDE; a[n++] = A_CONTROLE; break;
  }
  return n;
}
static void ir(int f) {
  int i, t = telaDe(f);
  if (C.pareando && f != F_CONECTAR && f != F_PERMITIR) { if (C.par.estado != COMP_PAR_CONFIRMADO) coParearFim(); C.pareando = 0; }
  if (t != C.telaPara) { C.telaDe = C.telaPara; C.telaPara = t; C.tela = 0; }
  C.fase = f; C.t = 0; C.foco = 0;
  for (i = 0; i < 3; i++) C.bot[i] = nv_mola(i == 0, NV_MV_FOCO);
}
static void soltar(void) {
  if (!C.fase) return;
  if (C.fase == F_CHAMANDO || C.fase == F_SEM) coCancelar();
  if (C.pareando) coParearFim();
  C.pareando = 0; C.fase = F_FORA; C.nVoo = 0;
  memset(C.voo, 0, sizeof C.voo); C.de[0] = 0;
}
static void chamar(void) {
  char n[COMP_NOME_MAX] = "";
  C.abertos = coAbertos(n, sizeof n);
  n[0] = 0;
  if (coChamar(n, sizeof n)) { snprintf(C.nome, sizeof C.nome, "%s", n); ir(F_CHAMANDO); }
  else ir(F_SEM);
}
static void conectar(void) { memset(&C.par, 0, sizeof C.par); ir(F_CONECTAR); coParear(); C.pareando = 1; }

static int pode(void) { return coPode(); }
static int abrir(const char *ctx, const char *campo, int senha) {
  if (!coPode() || !teclado_campo_id()) return 0;
  if (tecladocel_aberta()) return 1;
  memset(&C, 0, sizeof C);
  C.id = teclado_campo_id(); C.senha = senha; C.telaPara = -1;
  snprintf(C.campo, sizeof C.campo, "%s", campo);
  snprintf(C.ctx, sizeof C.ctx, "%s", ctx && ctx[0] ? ctx : campo);
  C.sobe = nv_mola(0, (NvCurva){ 18, 1 }); C.toque = nv_mola(1, NV_MV_TOQUE);
  if (coPares(C.nome, sizeof C.nome)) chamar(); else ir(F_CONVITE);
  C.telaDe = C.telaPara; C.tela = 1;
  return 1;
}
static void agir(int a) {
  switch (a) {
    case A_CONECTAR: conectar(); break;
    case A_OUTRO: coParearFim(); conectar(); break;
    case A_CONTROLE: case A_VOLTAR: soltar(); break;
    case A_NAO:
      if (C.par.estado == COMP_PAR_PENDENTE) coDecidir(C.par.celId, 0);
      C.pareando = 0; soltar(); break;
    case A_PERMITIR:
      snprintf(C.nome, sizeof C.nome, "%s", C.par.celNome);
      coDecidir(C.par.celId, 1);
      C.par.estado = COMP_PAR_CONFIRMANDO;
      break;
    case A_CHAMAR: chamar(); break;
    case A_CORRIGIR: { char n[COMP_NOME_MAX]; coChamar(n, sizeof n); ir(F_ESCREVENDO); break; }
    case A_SALVAR: C.fase = F_FORA; teclado_folha_salvar(); break;
    case A_REDE: soltar(); teclado_qr_rede(); break;
  }
}
static int evento(const SDL_Event *e) {
  int a[4], n, d = 0;
  SDL_Keycode k;
  if (!tecladocel_aberta()) return 0;
  if (e->type != SDL_KEYDOWN) return 1;
  k = e->key.keysym.sym; n = acoes(a);
  if (nv_tecla_voltar(e) || k == SDLK_BACKSPACE || k == SDLK_DELETE) { if (!e->key.repeat) agir(C.fase == F_PERMITIR ? A_NAO : A_VOLTAR); return 1; }
  if (C.fase == F_SEM) d = (k == SDLK_DOWN) - (k == SDLK_UP); else d = (k == SDLK_RIGHT) - (k == SDLK_LEFT);
  if (d && C.foco + d >= 0 && C.foco + d < n) C.foco += d;
  if ((k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) && !e->key.repeat && n) {
    if (!reduz()) { C.toque.x = NV_MV_TOQUE_ESC; C.toque.v = -0.6f; }
    agir(a[C.foco]);
  }
  return 1;
}

// O texto do campo como a folha mostra: segredo so deixa ver os quatro ultimos sinais.
static const char *mostra(void) {
  static char b[TECLADO_LONGO + 1];
  const char *s = teclado_texto();
  size_t u = 0;
  int i, q = 0;
  if (!C.senha) return s;
  for (const char *p = s; *p; p++) q += ((unsigned char)*p & 0xC0) != 0x80;
  for (i = 0; *s && u + 5 < sizeof b; i++) {
    int k = 1;
    while (((unsigned char)s[k] & 0xC0) == 0x80) k++;
    if (i + 4 < q || q <= 4) { if (i < 20) { memcpy(b + u, "•", 3); u += 3; } } else { memcpy(b + u, s, (size_t)k); u += (size_t)k; }
    s += k;
  }
  b[u] = 0;
  return b;
}
static void prepararVoo(void) {
  const char *s = mostra();
  char ate[TC_LETRAS * 8] = "";
  size_t u = 0;
  C.nVoo = 0;
  while (*s && C.nVoo < TC_LETRAS) {
    size_t k = 1;
    float x = u ? (float)txt_largura_familia(TXT_VOD_28B, ate, txt_fonte_interface()) : 0;
    while (((unsigned char)s[k] & 0xC0) == 0x80 && k < 6) k++;
    if (x > 740) break;
    memcpy(C.voo[C.nVoo], s, k); C.voo[C.nVoo][k] = 0; C.vooX[C.nVoo++] = x;
    memcpy(ate + u, s, k); u += k; ate[u] = 0;
    s += k;
  }
}
static int recebeu(void) {   // o teclado acabou de aceitar o texto do celular
  if (!tecladocel_aberta()) return 0;
  if (C.de[0]) snprintf(C.nome, sizeof C.nome, "%s", C.de);
  if (reduz()) ir(F_CHEGOU); else { prepararVoo(); ir(F_VOO); }
  return 1;
}
static void atualizar(float dt) {
  int i, red = reduz();
  if (!C.fase) return;
  if (!tecladocel_aberta()) { soltar(); return; }
  C.t += dt;
#ifdef NV_DEMO_TECLADOCEL
  coPasso(C.fase, &C.t, C.senha);
#endif
  C.tela = red ? 1 : fminf(1, C.tela + dt / 0.18f);
  C.sobe.alvo = C.fase == F_SEM ? 0.55f : C.fase == F_CHEGOU ? 0.80f : 1;
  nv_mola_anda(&C.sobe, dt, red); nv_mola_anda(&C.toque, dt, red);
  for (i = 0; i < 3; i++) { nv_mola_vai(&C.bot[i], i == C.foco, i == C.foco ? NV_MV_FOCO : NV_MV_DESFOCO); nv_mola_anda(&C.bot[i], dt, red); }
  if (C.pareando) {
    coPar(&C.par);
    if (C.fase == F_CONECTAR && C.par.estado == COMP_PAR_PENDENTE && C.par.celId[0]) ir(F_PERMITIR);
    else if (C.fase == F_PERMITIR && C.par.estado == COMP_PAR_CONFIRMADO) ir(F_ESCREVENDO);
    else if (C.fase == F_PERMITIR && C.par.estado != COMP_PAR_PENDENTE &&
             C.par.estado != COMP_PAR_CONFIRMANDO) ir(F_CONECTAR);
  }
  if (C.fase == F_CHAMANDO || C.fase == F_SEM) {
    char n[COMP_NOME_MAX] = "";
    if (coAbertos(n, sizeof n) != C.abertos) { if (n[0]) snprintf(C.nome, sizeof C.nome, "%s", n); ir(F_ESCREVENDO); }
    else if (C.fase == F_CHAMANDO && C.t > TC_ESPERA_S) ir(F_SEM);
  }
  if (C.fase == F_VOO && C.t > TC_VOO_S + 0.08f) ir(F_CHEGOU);
}

// --- DESENHO ------------------------------------------------------------------------------
static float X0, Y0, AA;   // canto da folha e a opacidade do quadro
static void cor(float x, float y, float w, float h, float raio, unsigned c, float a) {
  if (w > 0.3f && h > 0.3f) gfx_cor((GfxRect){ X0 + x, Y0 + y, w, h }, fminf(raio, fminf(w, h) * 0.5f) / h, GFX_TOK_RGB(c), GFX_TOK_A(c) * a * AA);
}
static float tx(TxtEstilo e, const char *s, float x, float yc, float w, unsigned c, float a, int al) {
  TxtLinha l;
  if (!s || !s[0] || a * AA <= 0.004f) return 0;
  l = txt_linha_corta_bruta(e, s, GFX_TOK_BYTES(c), 255, w);
  txt_desenhar_alpha(l, X0 + (al == TF_CEN ? x - l.w * 0.5f : al == TF_DIR ? x - l.w : x), Y0 + yc - l.h * 0.5f, GFX_TOK_A(c) * a * AA);
  return l.w;
}
static void ic(const char *n, float x, float yc, float z, unsigned c, float a) { gfx_icone((GfxRect){ X0 + x, Y0 + yc - z * 0.5f, z, z }, n, GFX_TOK_RGB(c), GFX_TOK_A(c) * a * AA); }
static float bloco(TxtEstilo e, const char *s, float x, float y, float w, float lh, int n, float a) { return txt_bloco_corta_bruto(e, s, 243, 242, 239, X0 + x, Y0 + y, w, lh, a * AA, n); }
// Cada linha da coluna chega em cascata quando a fase muda.
static float chega(int i, float *dy) {
  float k = reduz() ? fminf(1, C.t / 0.12f) : nv_chegada(C.t * 1000 - (float)nv_cascata_ms(i));
  *dy = reduz() ? 0 : NV_MV_ENTRA_Y * (1 - k);
  return k;
}
static const char *horaAgora(void) { static char b[8]; time_t q = time(NULL); struct tm t; b[0] = 0; if (localtime_r(&q, &t)) strftime(b, sizeof b, "%H:%M", &t); return b; }

// O CELULAR, desenhado: o nome, o codigo e o campo sao os de verdade. (x, y) = canto da
// tela dele, 390 de largura.
static void fnBotao(float x, float y, float w, float h, const char *s, int claro, float a) {
  if (claro) cor(x, y, w, h, h * 0.5f, NV_C_GLASS_FG, a); else cor(x, y, w, h, h * 0.5f, NV_C_GLASS_CHIP, 1.6f * a);
  tx(TXT_VOD_16B, s, x + w * 0.5f, y + h * 0.5f, w - 16, claro ? NV_C_AJ_FOCO_TINTA : NV_C_GLASS_FG, a, TF_CEN);
}
static void fnBarra(float x, float y, float a) {
  tx(TXT_VOD_18B, horaAgora(), x + 30, y + 28, 90, NV_C_GLASS_FG, a, TF_ESQ);
  ic("aj_wifi", x + 316, y + 28, 18, NV_C_GLASS_FG, a);
  cor(x + 342, y + 22, 24, 12, 3.5f, NV_C_GLASS_FG, 0.35f * a); cor(x + 344, y + 24, 15, 8, 2, NV_C_GLASS_FG, a);
}
static void fnTela(int t, float x, float y, float a) {
  GfxRect r = { X0 + x, Y0 + y, 390, 844 };
  char s[220], cod[COMP_CODIGO_MAX];
  float ar, ag, ab;
  int i, n;
  if (a <= 0.004f) return;
  ajustes_acento(&ar, &ag, &ab);
  gfx_cor(r, 50.0f / r.h, GFX_TOK_RGB(NV_C_AJ_PECA_0C0E14), a * AA);
  gfx_luz_canto(r, 50.0f / r.h, 195, 0, 480, ar, ag, ab, (t == T_AVISO ? 0.42f : 0.20f) * a * AA);
  fnBarra(x, y, a);
  if (t == T_AVISO) {
    cor(x + 16, y + 190, 358, 130, 18, NV_C_GLASS_CHIP, a);
    gfx_cor((GfxRect){ X0 + x + 16, Y0 + y + 336, 358, 54 }, 0.5f, ar, ag, ab, 0.5f * a * AA);
    for (i = 0; i < 2; i++) { cor(x + 16, y + 414 + i * 74, 358, 64, 16, NV_C_GLASS_CHIP, 0.8f * a); cor(x + 72, y + 434 + i * 74, 150 - i * 34, 9, 4.5f, NV_C_GLASS_FG_38, a); cor(x + 72, y + 451 + i * 74, 96, 7, 3.5f, NV_C_GLASS_FG_38, 0.6f * a); cor(x + 32, y + 433 + i * 74, 26, 26, 8, NV_C_GLASS_FG_38, 0.6f * a); }
    { static const char *const Q[3] = { "aj_keyboard", "aj_mic", "aj_book-open" };
      for (i = 0; i < 3; i++) { cor(x + 16 + i * 122.5f, y + 574, 113, 82, 18, NV_C_GLASS_CHIP, 0.8f * a); ic(Q[i], x + 60 + i * 122.5f, y + 615, 26, NV_C_GLASS_FG_66, a); } }
    { float yy = y + 48;   // o aviso, por cima; enquanto chama, ele da um pulinho
      if (C.fase == F_CHAMANDO && !reduz()) { float q = fmodf(C.t, 1.8f); yy -= 7 * fmaxf(0, sinf(q * 11)) * expf(-3.2f * q); }
      gfx_sombra_caixa_sob((GfxRect){ X0 + x + 8, Y0 + yy, 374, 152 }, 26, 0, 10, 30, NV_C_FLOW00_SHADOW, 0.8f * a * AA);
      cor(x + 8, yy, 374, 152, 26, NV_C_AJ_EMBLEMA_1, a);
      gfx_cor((GfxRect){ X0 + x + 24, Y0 + yy + 18, 52, 52 }, 0.28f, ar, ag, ab, a * AA);
      ic("aj_keyboard", x + 37, yy + 44, 26, NV_C_GLASS_FG, a);
      snprintf(s, sizeof s, "Nuvio · %s", i18n("agora"));
      tx(TXT_VOD_15M, s, x + 90, yy + 23, 270, NV_C_GLASS_FG_66, a, TF_ESQ);
      tx(TXT_VOD_18B, i18n("A TV pede um texto"), x + 90, yy + 45, 280, NV_C_GLASS_FG, a, TF_ESQ);
      tx(TXT_VOD_15M, C.campo, x + 90, yy + 67, 280, NV_C_GLASS_FG_88, a, TF_ESQ);
      fnBotao(x + 24, yy + 90, 165, 46, i18n("Depois"), 0, a); fnBotao(x + 199, yy + 90, 167, 46, i18n("Digitar"), 1, a); }
    return;
  }
  if (t == T_CODIGO) {
    snprintf(cod, sizeof cod, "%s", C.par.codigo); n = (int)strlen(cod);
    cor(x + 16, y + 60, 358, 200, 22, NV_C_AJ_PECA_101116, a);
    tx(TXT_VOD_15S, i18n("Conectar celular"), x + 195, y + 136, 330, NV_C_GLASS_FG_66, a, TF_CEN);
    tx(TXT_VOD_38B, n ? cod : "······", x + 195, y + 172, 330, NV_C_GLASS_FG, a, TF_CEN);
    tx(TXT_VOD_28B, i18n("Conecte à sua TV"), x + 16, y + 304, 358, NV_C_GLASS_FG, a, TF_ESQ);
    bloco(TXT_VOD_16M, i18n("Digite o código que aparece na TV."), x + 16, y + 328, 358, 23, 2, 0.66f * a);
    if (n < 4) n = 6;
    { float vao = 8, w = fminf(52, (358 - vao * (float)(n - 1)) / (float)n), ja = reduz() ? (float)n - 1 : fmodf(C.t * 2.2f, (float)n + 3);   // os numeros entram um a um
      for (i = 0; i < n; i++) {
        char l[2] = { cod[0] && i < (int)ja ? cod[i] : 0, 0 };
        int vez = i == (int)ja;
        if (vez) gfx_cor((GfxRect){ X0 + x + 16 + (w + vao) * (float)i, Y0 + y + 392, w, 66 }, 14.0f / 66, ar, ag, ab, 0.45f * a * AA);
        else cor(x + 16 + (w + vao) * (float)i, y + 392, w, 66, 14, NV_C_GLASS_CHIP, 1.3f * a);
        tx(TXT_VOD_28B, l, x + 16 + (w + vao) * (float)i + w * 0.5f, y + 425, w, NV_C_GLASS_FG, a, TF_CEN);
      } }
    return;
  }
  if (t == T_ESPERA) {
    cor(x + 16, y + 60, 358, 200, 22, NV_C_AJ_PECA_26272E, a);
    cor(x + 70, y + 104, 250, 112, 16, NV_C_AJ_PECA_0C0E14, a);
    tx(TXT_VOD_15B, i18n("Permitir esta conexão?"), x + 88, y + 128, 214, NV_C_GLASS_FG, a, TF_ESQ);
    tx(TXT_PAPEL_MIN, C.par.celNome, x + 88, y + 151, 214, NV_C_GLASS_FG_66, a, TF_ESQ);
    cor(x + 88, y + 172, 84, 28, 14, NV_C_GLASS_FG, a); cor(x + 180, y + 172, 78, 28, 14, NV_C_GLASS_CHIP, 1.6f * a);
    tx(TXT_VOD_28B, i18n("Agora responda na TV"), x + 16, y + 304, 358, NV_C_GLASS_FG, a, TF_ESQ);
    bloco(TXT_VOD_16M, i18n("Escolha Permitir com o controle da TV. A conexão só começa depois disso."), x + 16, y + 328, 358, 23, 3, 0.66f * a);
    cor(x + 16, y + 430, 358, 6, 3, NV_C_GLASS_CHIP, a);
    { float k = reduz() ? 0.4f : 0.5f + 0.5f * sinf(C.t * 1.8f); cor(x + 16 + 238 * k, y + 430, 120, 6, 3, NV_C_GLASS_FG, 0.9f * a); }
    return;
  }
  { const char *v = C.fase == F_VOO || C.fase == F_CHEGOU ? mostra() : "";
    int pisca = reduz() || fmodf(C.t, 1.06f) < 0.6f;
    float w;
    cor(x + 16, y + 52, 190, 40, 20, NV_C_GLASS_CHIP, a); cor(x + 32, y + 67, 10, 10, 5, NV_C_PRESSURE_OK, a);
    tx(TXT_VOD_15B, i18n("Conectado"), x + 52, y + 72, 140, NV_C_GLASS_FG, a, TF_ESQ);
    cor(x + 16, y + 108, 358, 150, 20, NV_C_AJ_PECA_26272E, a);
    tx(TXT_VOD_15M, C.campo, x + 34, y + 152, 322, NV_C_GLASS_FG_66, a, TF_ESQ);
    cor(x + 32, y + 172, 326, 48, 24, NV_C_GLASS_CHIP, 1.4f * a);
    tx(TXT_VOD_15S, v, x + 50, y + 196, 290, NV_C_GLASS_FG, a, TF_ESQ);
    cor(x + 16, y + 276, 358, 190, 24, NV_C_GLASS_CHIP, 1.5f * a);
    w = tx(TXT_VOD_21S, v, x + 34, y + 308, 320, NV_C_GLASS_FG, a, TF_ESQ);
    if (C.fase == F_ESCREVENDO && pisca) gfx_cor((GfxRect){ X0 + x + 36 + w, Y0 + y + 294, 3, 28 }, 0.5f, ar, ag, ab, a * AA);
    fnBotao(x + 32, y + 404, 84, 44, i18n("Colar"), 0, a); fnBotao(x + 124, y + 404, 90, 44, i18n("Limpar"), 0, a);
    gfx_cor((GfxRect){ X0 + x + 16, Y0 + y + 486, 358, 58 }, 0.5f, ar, ag, ab, a * AA);
    { int esc = 0.299f * ar + 0.587f * ag + 0.114f * ab > 0.55f;
      tx(TXT_VOD_18B, i18n("Enviar para a TV"), x + 195, y + 515, 330, esc ? NV_C_AJ_FOCO_TINTA : NV_C_GLASS_FG, a, TF_CEN); } }
}
static void celular(void) {
  float y = 92 + (1 - C.sobe.x) * (C.sobe.alvo < 1 && C.fase != F_CHAMANDO ? 370 : 560), k = reduz() ? 1 : anim_saida(C.tela), escuro = C.fase == F_SEM ? 0.62f : C.fase == F_CHEGOU ? 0.50f : 0;
  int i;
  if (C.fase == F_CHAMANDO) for (i = 0; i < 3; i++) {   // as ondas da chamada
    float q = reduz() ? (float)(i + 1) / 3 : fmodf(C.t / 1.8f + (float)i / 3, 1), r = 90 + q * 190, ar, ag, ab;
    ajustes_acento_marca(&ar, &ag, &ab);
    gfx_anel((GfxRect){ X0 + 1207 - r, Y0 + 260 - r, 2 * r, 2 * r }, 0.5f, 3, ar, ag, ab, (1 - q) * 0.8f * AA);
  }
  gfx_sombra_caixa_sob((GfxRect){ X0 + 1000, Y0 + y, 414, 868 }, 62, 0, 20, 60, NV_C_FLOW00_SHADOW, AA);
  cor(1000, y, 414, 868, 62, NV_C_AJ_PECA_5C6270, 1); cor(1002, y + 2, 410, 864, 60, NV_C_AJ_PECA_0C0E14, 1);
  if (k < 1) fnTela(C.telaDe, 1012, y + 12, 1);
  fnTela(C.telaPara, 1012, y + 12, k);
  if (escuro > 0) cor(1000, y, 414, 868, 62, NV_C_AJ_PECA_FUNDO_2, escuro * fminf(1, C.t * 5));
}
static float campo(float y, float a, float dy) {
  int vivo = C.fase == F_CHAMANDO || C.fase == F_ESCREVENDO || C.fase == F_VOO, ok = C.fase == F_CHEGOU;
  float ar, ag, ab, p = vivo && !reduz() ? 0.5f + 0.5f * sinf(C.t * 2.6f) : 0.5f;
  GfxRect r = { X0 + 56, Y0 + y + dy, 840, 110 };
  cor(56, y + dy, 840, 110, 22, NV_C_GLASS_FG, 0.085f * a);
  if (vivo) { ajustes_acento_marca(&ar, &ag, &ab); gfx_luz_canto(r, 22.0f / r.h, r.w * 0.9f, r.h * 0.5f, r.w * 0.8f, ar, ag, ab, (0.18f + 0.16f * p) * a * AA); }
  if (ok) gfx_luz_canto(r, 22.0f / r.h, 0, r.h * 0.5f, r.w * (0.4f + 0.7f * fminf(1, C.t * 3)), GFX_TOK_RGB(NV_C_PRESSURE_OK), 0.42f * a * AA);
  tx(TXT_VOD_18M, C.campo, 84, y + 32 + dy, 784, NV_C_GLASS_FG_66, a, TF_ESQ);
  if (ok) tx(TXT_VOD_28B, mostra(), 84, y + 72 + dy, 784, NV_C_GLASS_FG, 1, TF_ESQ);
  else if (C.fase == F_ESCREVENDO) for (int i = 0; i < 3; i++) cor(84 + i * 24, y + 65 + dy, 14, 14, 7, NV_C_GLASS_FG, (reduz() ? 1 - 0.35f * (float)i : 0.3f + 0.7f * fmaxf(0, sinf(C.t * 3.85f - (float)i * 0.9f))) * a);
  else if (C.fase != F_VOO) tx(TXT_VOD_28B, i18n("Vazio"), 84, y + 72 + dy, 784, NV_C_GLASS_FG_55, a, TF_ESQ);
  return y;
}
static void letras(float y) {   // cada uma sai do celular e pousa no lugar dela
  float T = fminf(1, C.t / TC_VOO_S), ar, ag, ab;
  int i;
  ajustes_acento_marca(&ar, &ag, &ab);
  for (i = 0; i < C.nVoo; i++) {
    float at = C.nVoo > 1 ? 0.6f * (float)i / (float)(C.nVoo - 1) : 0, t = anim_clamp((T - at) / 0.4f, 0, 1), e = anim_saida(t), u = 1 - e;
    float x0 = 1047 + C.vooX[i] * 0.79f, x1 = 84 + C.vooX[i], y1 = y + 72, px, py;
    TxtLinha l;
    if (t <= 0) continue;
    px = u * u * x0 + 2 * u * e * (x0 + x1) * 0.5f + e * e * x1; py = u * u * 446 + 2 * u * e * 90 + e * e * y1;
    l = txt_linha_bruta(TXT_VOD_28B, C.voo[i], GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    if (t < 1) gfx_luz_canto((GfxRect){ X0 + px - 24, Y0 + py - 30, l.w + 48, 60 }, 0.5f, l.w * 0.5f + 24, 30, 30, ar, ag, ab, 0.55f * AA);
    gfx_transformar(X0 + px, Y0 + py, (22 + 6 * e) / 28, 0, 0);
    txt_desenhar_alpha(l, X0 + px, Y0 + py - l.h * 0.5f, AA);
    gfx_sem_transformar();
  }
}
static const char *const ROT[] = { "", "Conectar celular", "Usar o controle", "Pedir outro código", "Voltar", "Agora não", "Permitir", "Salvar", "Corrigir no celular", "Chamar de novo", "Escrever por um QR" };
static const char *const IC[] = { NULL, "aj_smartphone", "aj_keyboard", "aj_refresh-cw", NULL, NULL, "aj_check", "aj_check", "aj_smartphone", "aj_bell-ring", "aj_qr-code" };
static GfxRect botaoR(int i, int *a) {   // onde o botao i mora, na folha
  int k;
  float x = 56, y = C.fase == F_CONVITE || C.fase == F_PERMITIR || C.fase == F_ESCREVENDO || C.fase == F_CHEGOU ? 634 : 684;
  if (C.fase == F_SEM) return (GfxRect){ 56, 232 + (float)i * 92, 840, 80 };
  for (k = 0; k < i; k++) x += acBotaoLarg(IC[a[k]], i18n(a[k] == A_CONECTAR && C.fase == F_CHAMANDO ? "Mostrar QR" : ROT[a[k]])) + 18;
  return (GfxRect){ x, y, acBotaoLarg(IC[a[i]], i18n(a[i] == A_CONECTAR && C.fase == F_CHAMANDO ? "Mostrar QR" : ROT[a[i]])), AC_BT };
}
static void botoes(int ini) {
  int a[4], n = acoes(a), i;
  for (i = 0; i < n; i++) {
    int qr = a[i] == A_CONECTAR && C.fase == F_CHAMANDO, lin = C.fase == F_SEM;
    const char *s = i18n(qr ? "Mostrar QR" : ROT[a[i]]), *icn = qr ? "aj_qr-code" : IC[a[i]];
    float dy, k = chega(ini + i, &dy), v = anim_clamp(C.bot[i].x, 0, 1), e;
    GfxRect r = botaoR(i, a), q = { X0 + r.x, Y0 + r.y + dy, r.w, r.h };
    e = tfCresce(r, C.bot[i].x) * (i == C.foco ? 1 - (1 - C.toque.x) * fminf(1, 260.0f / r.w) : 1);
    gfx_transformar(q.x + q.w * 0.5f, q.y + q.h * 0.5f, e, 0, -NV_MV_FOCO_LIFT * v);
    if (lin) {
      gfx_cor(q, 20.0f / q.h, 0, 0, 0, 0.30f * (1 - v) * k * AA);
      if (v > 0.01f) tfFocoDesenhar(TFF_PLACA, q, 20, v * k * AA);
      unsigned c1 = v > 0.5f && ajustes_foco_branco() ? NV_C_AJ_FOCO_TINTA : NV_C_GLASS_FG;   // placa branca, letra escura
      ic(icn, r.x + 24, r.y + dy + 40, 28, c1, k);
      tx(TXT_G23B, s, r.x + 70, r.y + dy + 26, r.w - 130, c1, k, TF_ESQ);
      tx(TXT_AJ_18, a[i] == A_CHAMAR ? C.nome[0] ? C.nome : i18n("O celular deste perfil") : i18n(a[i] == A_REDE ? "Vale para qualquer celular na mesma rede" : "O teclado da TV"), r.x + 70, r.y + dy + 56, r.w - 130, c1, 0.66f * k, TF_ESQ);
      ic("aj_chevron-right", r.x + r.w - 46, r.y + dy + 40, 22, c1, 0.66f * k);
    } else {
      unsigned c = v > 0.5f ? foco_tinta() : NV_C_GLASS_FG;
      float x = r.x + 24;
      gfx_cor(q, 18.0f / q.h, 1, 1, 1, 0.09f * (1 - v) * k * AA);
      if (v > 0.01f) tfFocoDesenhar(TFF_BRANCO, q, 18, v * k * AA);
      if (icn) { ic(icn, x, r.y + dy + 28, 22, c, k); x += 34; }
      tx(TXT_G21B, s, x, r.y + dy + 28, r.w, c, k, TF_ESQ);
    }
    gfx_sem_transformar();
  }
}
static void item(int i, float y, const char *icn, const char *s) {
  float dy, k = chega(i, &dy);
  ic(icn, 56, y + dy, 24, NV_C_PRESSURE_OK, k); tx(TXT_AJ_SUB, s, 94, y + dy, 780, NV_C_GLASS_FG_88, k, TF_ESQ);
}
static void nota(const char *icn, const char *s) { float dy, k = chega(6, &dy); ic(icn, 56, 729 + dy, 22, NV_C_GLASS_FG_66, k); tx(TXT_AJ_SUB, s, 90, 729 + dy, 800, NV_C_GLASS_FG_88, k, TF_ESQ); }
static void estado(float y, const char *s, unsigned c) { float dy, k = chega(3, &dy); cor(56, y - 5 + dy, 10, 10, 5, c, k); tx(TXT_AJ_18, s, 76, y + dy, 800, NV_C_GLASS_FG, k, TF_ESQ); }
static void pintar(GfxRect r, int p, float a) {
  static const char *const TIT[] = { "", "Escreva no celular", "Conecte o celular", "Permitir esta conexão?", "Olhe o seu celular", "Escrevendo no celular", "Texto a caminho", "Chegou", "O celular não respondeu" };
  static const char *const CAB[] = { "", "aj_smartphone", "aj_smartphone", "aj_shield-check", "aj_smartphone", "aj_pencil-line", "aj_pencil-line", "aj_circle-check-big", "aj_wifi-off" };
  char s[260];
  const char *d = "", *nome = C.nome[0] ? C.nome : i18n("Celular");
  float ar, ag, ab, dy, k, y;
  int falha = C.fase == F_CONECTAR && parFalhou();
  (void)p;
  if (!C.fase || a <= 0.004f) return;
  X0 = r.x; Y0 = r.y; AA = a;
  ajustes_acento_luz(&ar, &ag, &ab);
  gfx_luz_canto(r, (float)NV_R_ISLAND_MODAL / r.h, r.w * 0.92f, r.h * 0.98f, r.w * 0.62f, ar, ag, ab, 0.45f * a);
  celular();
  k = chega(0, &dy);
  ic(CAB[C.fase], 56, 71 + dy, 26, C.fase == F_CHEGOU ? NV_C_PRESSURE_OK : C.fase == F_SEM ? NV_C_PRESSURE_WARN : NV_C_GLASS_FG_88, k);
  tx(TXT_AJ_SUB, C.ctx, 96, 71 + dy, 780, NV_C_GLASS_FG_66, k, TF_ESQ);
  int confirmando = C.fase == F_PERMITIR && C.par.estado == COMP_PAR_CONFIRMANDO;
  tx(TXT_VOD_38B, i18n(confirmando ? "Conectando…" : falha ? "O código não valeu" : TIT[C.fase]), 56, 128 + dy, 840, NV_C_GLASS_FG, k, TF_ESQ);
  switch (C.fase) {
    case F_CONVITE: d = i18n("Digitar no controle demora. Conecte o Nuvio do seu celular, e a TV abre este campo na sua mão."); break;
    case F_CONECTAR: d = falha && C.par.erro[0] ? C.par.erro : i18n(falha ? "Peça outro código, ou escreva por um QR na mesma rede." : "Aponte a câmera para o QR. Se preferir, digite o código no Nuvio do celular."); break;
    case F_PERMITIR:
      snprintf(s, sizeof s, i18n("%s quer se conectar a esta TV."), C.par.celNome[0] ? C.par.celNome : i18n("Celular"));
      d = confirmando ? nome : s;
      break;
    case F_CHAMANDO: snprintf(s, sizeof s, i18n("A TV chamou %s. Toque em Digitar no aviso."), nome); d = s; break;
    case F_ESCREVENDO: d = i18n("O texto aparece aqui quando você tocar em Enviar para a TV."); break;
    case F_CHEGOU: d = i18n("Confira antes de salvar."); break;
    case F_SEM: d = i18n("Ele pode estar sem internet ou com os avisos desligados."); break;
  }
  k = chega(1, &dy);
  y = 168 + fmaxf(31, bloco(TXT_AJ_TEXTO, d, 56, 164 + dy, 840, 31, 2, 0.88f * k)) + 24;
  k = chega(2, &dy);
  switch (C.fase) {
    case F_CONVITE:
      campo(y, k, dy); y += 146;
      item(3, y, "aj_link", i18n("Cole endereços, senhas e chaves")); item(4, y + 40, "aj_bell", i18n("Na próxima vez, a TV chama o celular sozinha")); item(5, y + 80, "aj_shield-check", i18n("A TV pergunta antes de aceitar um celular novo"));
      nota("aj_info", i18n("Só precisa conectar uma vez."));
      break;
    case F_CONECTAR: {
      char b[24], t[120];
      const char *c = C.par.codigo;
      int n = (int)strlen(c), vivo = C.par.estado == COMP_PAR_PRONTO && C.par.url[0];
      if (vivo) celb_qr_desenhar_placa(C.par.url, X0 + 56, Y0 + y + dy, 260, 24, k * a);
      else { cor(56, y + dy, 260, 260, 24, NV_C_AJ_PECA_0C0E14, 0.5f * k); ic("aj_qr-code", 144, y + 130 + dy, 84, NV_C_GLASS_FG_38, k); }
      tx(TXT_AJ_SUB, i18n("Código"), 352, y + 48 + dy, 400, NV_C_GLASS_FG_66, k, TF_ESQ);
      if (n == 6) snprintf(b, sizeof b, "%.3s %.3s", c, c + 3); else snprintf(b, sizeof b, "%s", n ? c : "··· ···");
      tx(TXT_AJ_NUM64, b, 352, y + 102 + dy, 520, vivo ? NV_C_GLASS_FG : NV_C_GLASS_FG_38, k, TF_ESQ);
      if (vivo) { snprintf(t, sizeof t, i18n("Vale por mais %d:%02d"), C.par.restanteS / 60, C.par.restanteS % 60); tx(TXT_AJ_SUB, t, 352, y + 160 + dy, 520, NV_C_GLASS_FG_88, k, TF_ESQ); }
      cor(352, y + 197 + dy, 10, 10, 5, falha ? NV_C_PRESSURE_CRIT : vivo ? NV_C_PRESSURE_OK : NV_C_PRESSURE_WARN, k);
      tx(TXT_AJ_18, i18n(falha ? "Sem código agora" : vivo ? "Esperando o celular" : "Preparando o código…"), 372, y + 202 + dy, 500, NV_C_GLASS_FG, k, TF_ESQ);
      break; }
    case F_PERMITIR: {
      const ContaPerfil *pf = perfis_item(perfis_ativo());
      cor(56, y + dy, 840, 206, 22, NV_C_GLASS_FG, 0.085f * k);
      tx(TXT_G23B, i18n("Este celular poderá"), 84, y + 38 + dy, 780, NV_C_GLASS_FG, k, TF_ESQ);
      if (pf && pf->nome[0]) snprintf(s, sizeof s, i18n("Usar só o perfil %s"), pf->nome); else snprintf(s, sizeof s, "%s", i18n("Usar só este perfil"));
      { const char *I[3] = { "aj_keyboard", "aj_play", "aj_user-round" }, *S[3] = { i18n("Escrever nos campos que você abrir"), i18n("Controlar o que está tocando"), s };
        for (int i = 0; i < 3; i++) { ic(I[i], 84, y + 84 + i * 42 + dy, 24, NV_C_PRESSURE_OK, k); tx(TXT_AJ_SUB, S[i], 122, y + 84 + i * 42 + dy, 740, NV_C_GLASS_FG_88, k, TF_ESQ); } }
      nota("aj_smartphone", i18n("Você pode desconectar quando quiser em Perfil, Celulares."));
      break; }
    case F_SEM: break;
    default:
      campo(y, C.fase == F_CHAMANDO ? k : 1, C.fase == F_CHAMANDO ? dy : 0);
      if (C.fase == F_CHAMANDO) snprintf(s, sizeof s, i18n("Chamando %s"), nome);
      else if (C.fase == F_ESCREVENDO) snprintf(s, sizeof s, i18n("%s com o campo aberto"), nome);
      else if (C.fase == F_CHEGOU) snprintf(s, sizeof s, i18n("Enviado por %s"), nome);
      if (C.fase == F_VOO) letras(y); else estado(y + 142, s, NV_C_PRESSURE_OK);
      if (C.fase == F_ESCREVENDO) nota("aj_timer", i18n("O campo fica aberto no celular enquanto esta tela estiver aqui."));
      if (C.fase == F_CHEGOU && C.senha) nota("aj_shield-check", i18n("Senhas e chaves chegam escondidas: só os quatro últimos sinais aparecem."));
  }
  botoes(4);
}
static void focar(int i, int b) { (void)b; C.foco = i; }
static void clicar(int i, int b) { int a[4], n = acoes(a); (void)b; if (i < n) { C.foco = i; agir(a[i]); } }
static int montar(void *folha, int id) {
  Folha *f = folha;
  TfCena *c;
  int a[4], n, i;
  if (!tecladocel_aberta()) { if (f->semTopo == 2) f->semTopo = 0; return 0; }
  if (!f->semTopo) f->semTopo = 2;   // a hora do canto cairia sobre o celular
  c = tfMontar(f, id, 90, TC_W, "", 1);
  tfLivre(c, pintar, (GfxRect){ 0, 0, TC_W, TC_H }, 0);
  n = acoes(a);
  for (i = 0; i < n; i++) tfAlvo(c, botaoR(i, a), focar, clicar, i, 0);
  tfPronta(f, TC_H);
  return 1;
}
static int conectado(void) {
  char n[COMP_NOME_MAX] = "";
  return coPode() && coPares(n, sizeof n) > 0;
}
int tecladocel_conectado(void) { return conectado(); }
void tecladocel_ligar(void) {
  static const TecladoCel T = { pode, abrir, evento, atualizar, montar, recebeu, soltar, conectado };
  teclado_ligar_celular(&T);
}
#ifdef NV_TESTE_TECLADOCEL
const char *tecladocel_teste_fase(void) { static const char *const N[] = { "fora", "convite", "conectar", "permitir", "chamando", "escrevendo", "voo", "chegou", "timeout" }; return N[C.fase]; }
int tecladocel_teste_acao(void) { int a[4], n = acoes(a); return n ? a[C.foco] : 0; }
#endif
