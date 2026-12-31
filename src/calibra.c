#include "calibra.h"
#include "ajustes.h"
#include "anim.h"
#include "dados.h"
#include "gfx.h"
#include "home.h"
#include "idioma.h"
#include "layout.h"
#include "nv_tokens.h"
#include "ponteiro.h"
#include "tex_cache.h"
#include "text.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CAL_TITULO 0xD1D0CDFFu   // o mesmo dos titulos de fileira (home.c)
enum { P_LUZ, P_TEXTO, P_FIM };
static int aberta, passo, nivel[2], antes[2], sugere[2], temLuz, botao, vista = -1;
static int falhaGravar;
static Uint32 mexeu;
static float entra, placaX = -1.0f;

int calibra_modelo_oled(const char *m) { return m && !strncmp(m, "OLED", 4); }

// So a LG diz o painel no codigo do modelo (OLED65C9PSA). Nas outras o ponto de partida e
// o de sempre: uma TV so nao basta para decidir por todas as LCD.
static int estaOled(void) {
  static int v = -1;
  if (v >= 0) return v;
  v = calibra_modelo_oled(getenv("NUVIO_TV_MODEL"));
#ifdef NV_WEBOS
  { FILE *f = fopen("/var/run/nyx/device_info.json", "rb");
    char b[2048]; size_t n = f ? fread(b, 1, sizeof b - 1, f) : 0; const char *p;
    b[n] = 0;
    if (f) fclose(f);
    if ((p = strstr(b, "\"product_id\"")) && (p = strchr(p, ':')) && (p = strchr(p, '"'))) v = calibra_modelo_oled(p + 1); }
#endif
  return v;
}

int calibra_aberta(void) { return aberta; }
// 1 = ja vista, 0 = nunca vista, -1 = nao deu para saber (leitura ou diario com erro).
// Erro nao e ausencia: tratar como primeira vez trocaria a escolha da pessoa pela sugestao.
static int jaFeita(void) {
  DadosLerEstado estado;
  char *s = dados_ler_estado(DADOS_CALIBRACAO, &estado);
  int v = s && s[0];
  free(s);
  if (estado != DADOS_LER_ERRO) return v;
  printf("[calibra] marca ilegivel, niveis em vigor mantidos\n");
  return -1;
}

static void confirmar(void);
static void provar(void) { ajustes_calibra_provar(nivel[P_LUZ], nivel[P_TEXTO]); }

void calibra_abrir(void) {
  if (aberta) return;
  antes[P_LUZ] = ajustes_luz_fundo(); antes[P_TEXTO] = ajustes_texto_brilho();
  sugere[P_LUZ] = estaOled() ? 1 : 2; sugere[P_TEXTO] = estaOled() ? 2 : 1;
  // Quem ja escolheu volta para a propria escolha; a primeira vez nasce na sugestao.
  // Com a marca ilegivel tambem valem os niveis em vigor.
  const int feita = jaFeita();
  for (int i = 0; i < 2; i++) nivel[i] = feita ? antes[i] : sugere[i];
  temLuz = ajustes_home_layout() == HOME_LAYOUT_DINAMICA && ajustes_fundo_din() == 4;
  // Sem a pergunta da luz, a escolha dela fica como a pessoa deixou nos Ajustes.
  if (!temLuz) nivel[P_LUZ] = antes[P_LUZ];
  passo = temLuz ? P_LUZ : P_TEXTO;
  botao = 0; entra = 0.0f; placaX = -1.0f; mexeu = SDL_GetTicks();
  aberta = 1; falhaGravar = 0;
  provar();
  printf("[calibra] aberta oled=%d luz=%d texto=%d\n", estaOled(), nivel[0], nivel[1]);
}

void calibra_decidir(int pode) {
  static Uint32 desde;
  // Marca ilegivel nao abre a tela sozinha nesta sessao. O proximo arranque le de novo.
  if (vista < 0) vista = jaFeita() != 0;
  if (vista || aberta || !layout_tv_ativo()) return;
  // 1,5 s de Home limpa: nada de entrar junto com as fileiras montando.
  if (!pode || home_fileiras_n() < 1) { desde = 0; return; }
  if (!desde) desde = SDL_GetTicks();
  if (SDL_GetTicks() - desde < 1500u) return;
  vista = 1;
  calibra_abrir();
}

static void fechar(int gravar) {
  char b[48];
  snprintf(b, sizeof b, "v=1 gravou=%d luz=%d texto=%d\n", gravar, nivel[0], nivel[1]);
  if (gravar) {
    if (!ajustes_calibra_gravar(nivel[P_LUZ], nivel[P_TEXTO])) {
      // O aplicativo volta aos niveis anteriores. A comparacao ainda mostra
      // a proposta e deixa tentar de novo sem refazer as duas escolhas.
      falhaGravar = 1;
      printf("[calibra] falha ao gravar, niveis anteriores mantidos\n");
      return;
    }
  } else {
    ajustes_calibra_provar(-1, -1);
    // Sair sem mudar tambem conta como vista: ela nao volta a cada abertura.
    if (!dados_gravar(DADOS_CALIBRACAO, b)) printf("[calibra] aviso de dispensa so nesta sessao\n");
  }
  printf("[calibra] %s", b);
  aberta = 0; vista = 1;
}

static void editarNovamente(void) {
  falhaGravar = 0;
  botao = 0;
  placaX = -1.0f;
  provar();
}

void calibra_evento(const SDL_Event *e) {
  if (!aberta || e->type != SDL_KEYDOWN) return;
  const int k = e->key.keysym.sym;
  const int ok = k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE;
  const int volta = k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE || e->key.keysym.scancode == NV_SCANCODE_BACK;
  if (e->key.repeat && (ok || volta)) return;
  if (SDL_GetTicks() - mexeu < 400u && passo == (temLuz ? P_LUZ : P_TEXTO) && entra < 0.6f) return;   // a tecla de antes da tela
  if (volta) {
    if (passo == P_FIM) { passo = P_TEXTO; editarNovamente(); }
    else if (passo == P_TEXTO && temLuz) passo = P_LUZ;
    else { fechar(0); return; }
    placaX = -1.0f;
    return;
  }
  if (passo == P_FIM) {
    if (k == SDLK_LEFT && botao > 0) botao--;
    else if (k == SDLK_RIGHT && botao < 1) botao++;
    else if (ok) confirmar();
    return;
  }
  if (k == SDLK_LEFT && nivel[passo] > 0) nivel[passo]--;
  else if (k == SDLK_RIGHT && nivel[passo] < 3) nivel[passo]++;
  else if (ok) { confirmar(); return; }
  else return;
  provar();
}

// O DEDO E O CURSOR: cada nivel e cada botao e um alvo, com a mesma acao das teclas.
static void focarP(int l, int c) {
  if (l == 1) { botao = c; return; }
  if (passo < P_FIM && nivel[passo] != c) { nivel[passo] = c; provar(); }
}
static void confirmar(void) {
  if (passo != P_FIM) { passo++; placaX = -1.0f; }
  else if (botao == 0) fechar(1);
  else { passo = temLuz ? P_LUZ : P_TEXTO; editarNovamente(); }
}
static void ativarP(int l, int c) { focarP(l, c); confirmar(); }

static void cor(GfxRect r, float raio, unsigned c, float a) {
  gfx_cor(r, raio > 0 ? fminf(raio / r.h, 0.5f) : 0.0f, GFX_TOK_RGB(c), GFX_TOK_A(c) * a);
}
static float texto(TxtEstilo e, const char *s, float x, float cy, float larg, unsigned c, float a) {
  TxtLinha l = txt_linha_corta_bruta(e, s, GFX_TOK_BYTES(c), 255, larg);
  txt_desenhar_alpha(l, x, cy - (float)l.h * 0.5f, GFX_TOK_A(c) * a);
  return (float)l.w;
}

// A Home de amostra: titulo, a fileira deitada e a de cartazes, com as artes da pessoa.
static void amostra(float ox, float larg, const char *const *deit, int nD, const char *const *cart, int nC, float brilho) {
  txt_brilho(brilho);
  GfxRecorteAnt rec = gfx_recorte_dentro(ox, 0, larg, NV_TELA_H);
  texto(TXT_PAPEL_TITLE, i18n("Continuar assistindo"), ox + 120, 166, 700, CAL_TITULO, 1);
  for (int i = 0; i < nD && 120 + i * 424 < larg; i++) {
    const float k = i ? 1.0f : 1.05f, w = 400 * k, h = 225 * k;
    GfxRect r = { ox + 120 + i * 424.0f - (w - 400) * 0.5f, 208 - (h - 225) * 0.5f, w, h };
    GLuint t = tex_obter_larg(deit[i], w);
    if (t) gfx_arte_cover(r, t, tex_aspecto(deit[i]), 20, 0, 1); else cor(r, 20, NV_C_GLASS_CHIP, 1);
    if (!i) gfx_anel(r, 20 / r.h, 2, GFX_TOK_RGB(NV_C_GLASS_FG), 0.85f);
  }
  texto(TXT_PAPEL_TITLE, i18n("Pôsteres"), ox + 120, 508, 700, CAL_TITULO, 1);
  for (int i = 0; i < nC && 120 + i * 208 < larg; i++) {
    GfxRect r = { ox + 120 + i * 208.0f, 548, 188, 282 };
    GLuint t = tex_obter_larg(cart[i], r.w);
    if (t) gfx_arte_cover(r, t, tex_aspecto(cart[i]), 16, 0, 1); else cor(r, 16, NV_C_GLASS_CHIP, 1);
  }
  gfx_recorte_voltar(rec);
}

void calibra_desenhar(void) {
  static Uint32 ult;
  static const char *const LUZ[4] = { "Mínimo", "Mais suave", "Normal", "Forte" }, *const TXT[4] = { "Mais suave", "Normal", "Mais claro", "Máximo" };
  if (!aberta) return;
  const Uint32 ag = SDL_GetTicks();
  const float dt = fminf((float)(ag - ult) / 1000.0f, 0.05f);
  const int red = ajustes_animacoes_reduzidas();
  ult = ag;
  entra = red ? 1.0f : anim_mola(entra, 1.0f, dt, 12.0f);
  const float a = anim_clamp(entra, 0, 1);
  const char *deit[5] = { 0 }, *cart[9] = { 0 };
  int nD = 0, nC = 0;
  for (int f = 0; f < home_fileiras_n() && (nD < 4 || nC < 6); f++) {
    if (nD < 4) nD = home_fileira_artes(home_fileira_chave(f), 1, deit, 5);
    if (nC < 6) nC = home_fileira_artes(home_fileira_chave(f), 0, cart, 9);
  }
  // A luz sai da arte mais colorida entre as primeiras: com uma capa cinza os quatro
  // niveis pareciam o mesmo.
  { float melhor = -1.0f; int m = 0;
    for (int i = 0; i < nD && i < 4; i++) {
      unsigned char px[16 * 16 * 4]; float s = 0;
      if (!tex_cores(deit[i], px)) continue;
      for (int j = 0; j < 256; j++) {
        const int R = px[j * 4], G = px[j * 4 + 1], B = px[j * 4 + 2], hi = R > G ? (R > B ? R : B) : (G > B ? G : B), lo = R < G ? (R < B ? R : B) : (G < B ? G : B);
        s += (float)(hi - lo);
      }
      if (s > melhor * 1.05f) { melhor = s; m = i; }
    }
    if (m) { const char *t = deit[0]; deit[0] = deit[m]; deit[m] = t; } }
  const int fim = passo == P_FIM;
  gfx_opacidade_grupo = 1.0f;
  ponteiro_camada();
  cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, NV_C_BG_NEUTRAL, 1);
  if (temLuz && nD) {
    // No resultado a luz do lado mais fraco e a do forte coberta pela base: uma sala so.
    const float A = ajustes_luz_fundo_k(antes[0]), B = ajustes_luz_fundo_k(nivel[0]), forte = fim ? fmaxf(A, B) : B;
    GLuint s = tex_obter_larg(deit[0], 480.0f), d = s ? gfx_desfocado_tela(s, deit[0], 140.0f) : 0;
    const float base[3] = { 0.118f, 0.122f, 0.133f }, asp[2] = { 1.78f, tex_aspecto(deit[0]) }, al[2] = { 0, forte };
    GLuint t[2] = { 0, d };
    if (d) gfx_sala_fundo(base, 0.45f, t, asp, al, fim ? 0.5f : 0.17f, 0.30f);
    if (d && fim && fabsf(A - B) > 0.01f) {
      const float fraco = fminf(A, B);
      gfx_cor((GfxRect){ A < B ? 0 : NV_TELA_W * 0.5f, 0, NV_TELA_W * 0.5f, NV_TELA_H }, 0, GFX_TOK_RGB(NV_C_CALIBRA_LAVADO), 1.0f - fraco / forte);
    }
  }
  if (fim) {
    amostra(0, NV_TELA_W * 0.5f, deit, nD, cart, nC, ajustes_texto_brilho_k(antes[1]));
    amostra(NV_TELA_W * 0.5f, NV_TELA_W * 0.5f, deit, nD, cart, nC, ajustes_texto_brilho_k(nivel[1]));
    cor((GfxRect){ NV_TELA_W * 0.5f - 1, 0, 2, NV_TELA_H }, 0, NV_C_GLASS_FG_4, 1);
    for (int i = 0; i < 2; i++) {
      const char *lado = i ? (falhaGravar ? "Prévia" : "Nesta TV") : "Antes";
      TxtLinha l = txt_linha(TXT_PAPEL_LABEL_S, i18n(lado), GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
      GfxRect r = { 120 + i * NV_TELA_W * 0.5f, 56, (float)l.w + 36, 46 };
      cor(r, 23, NV_C_GLASS_ISLAND, 1);
      txt_desenhar_alpha(l, r.x + 18, r.y + (r.h - (float)l.h) * 0.5f, 1);
    }
  } else amostra(0, NV_TELA_W, deit, nD, cart, nC, ajustes_texto_brilho_k(nivel[1]));
  txt_brilho(ajustes_texto_brilho_k(ajustes_texto_brilho()));
  // --- o painel de baixo ---
  const float h = fim ? 172 : 288, y = NV_TELA_H - 48 - h + (red ? 0 : (1 - a) * NV_MOTION_ENTER_DY);
  const GfxRect p = { 48, y, NV_TELA_W - 96, h };
  gfx_sombra_caixa_sob(p, NV_R_PANEL, 0, 20, 60, NV_C_CALIBRA_PAINEL_SOMBRA, a);
  cor(p, NV_R_PANEL, NV_C_GLASS_SOLID, a);
  if (fim) {
    const char *R[2] = { i18n(falhaGravar ? "Tentar novamente" : "Usar nesta TV"), i18n("Refazer") };
    float x = p.x + p.w - 36, larg[2];
    TxtLinha l[2];
    for (int i = 0; i < 2; i++) { l[i] = txt_linha_corta_bruta(TXT_PAPEL_LABEL_S, R[i], 255, 255, 255, 255, 420); larg[i] = (float)l[i].w + 56; }
    x -= larg[0] + larg[1] + 12;
    // A traducao de "Tentar novamente" pode ocupar mais largura que a acao inicial.
    const float livre = x - p.x - 36 - 32;
    texto(TXT_PAPEL_TITLE, i18n(falhaGravar ? "Não foi possível salvar" : "Pronto para esta TV"),
          p.x + 36, y + 66, fminf(900, livre), NV_C_GLASS_FG, a);
    { char b[512];
      if (temLuz) snprintf(b, sizeof b, "%s: %s · %s: %s", i18n("Luz do fundo"), i18n(LUZ[nivel[0]]), i18n("Brilho do texto"), i18n(TXT[nivel[1]]));
      else snprintf(b, sizeof b, "%s: %s", i18n("Brilho do texto"), i18n(TXT[nivel[1]]));
      texto(TXT_PAPEL_BODY, b, p.x + 36, y + 110, fminf(1000, livre), NV_C_GLASS_FG_2, a); }
    for (int i = 0; i < 2; i++) {
      GfxRect r = { x, y + (h - 64) * 0.5f, larg[i], 64 };
      const int on = botao == i; const float c = on ? 0.05f : 0.95f;
      ponteiro_alvo(r.x, r.y, r.w, r.h, focarP, ativarP, 1, i);
      cor(r, NV_R_CARD, on ? NV_C_GLASS_FG : NV_C_GLASS_CHIP, a);
      txt_desenhar_tom(l[i], r.x + 28, r.y + (r.h - (float)l[i].h) * 0.5f, c, c, c, a);
      x += larg[i] + 12;
    }
    return;
  }
  { char n[24]; snprintf(n, sizeof n, "%d / %d", temLuz ? passo + 1 : 1, temLuz ? 2 : 1);
    texto(TXT_M6_CAP_FORTE, n, p.x + 36, y + 44, 200, NV_C_GLASS_FG_2, a);
    texto(TXT_TITULO3, i18n(passo ? "Brilho do texto" : "Luz do fundo"), p.x + 36, y + 90, 660, NV_C_GLASS_FG, a);
    txt_bloco(TXT_PAPEL_BODY, i18n(passo ? "Leia do sofá. Pare quando ficar fácil de ler, sem ofuscar."
                                         : "Escolha o ponto em que a cor dá clima, sem manchar o fundo."),
              GFX_TOK_BYTES(NV_C_GLASS_FG), p.x + 36, y + 130, 640, 30, 0.88f * a, 3);
    texto(TXT_M6_CAP, i18n("OK escolhe · Voltar sai sem mudar"), p.x + 36, y + h - 34, 660, NV_C_GLASS_FG_2, a); }
  const float cw = 240, passoX = 252, x0 = p.x + p.w - 36 - 3 * passoX - cw, ty = y + 31;
  const float alvo = x0 + (float)nivel[passo] * passoX;
  placaX = placaX < 0 || red ? alvo : anim_mola(placaX, alvo, dt, 20.0f);
  { GfxRect r = { placaX, ty, cw, 226 };
    gfx_sombra_caixa_sob(r, NV_R_TILE, 0, 10, 26, NV_C_CALIBRA_OPCAO_SOMBRA, a);
    cor(r, NV_R_TILE, NV_C_GLASS_FG, a); }
  for (int i = 0; i < 4; i++) {
    const float x = x0 + (float)i * passoX, k = anim_clamp(1.0f - fabsf(placaX - x) / passoX, 0, 1);
    const float c = k > 0.5f ? 0.05f : 0.95f;
    ponteiro_alvo(x, ty, cw, 226, focarP, ativarP, 0, i);
    GfxRect m = { x + 10, ty + 10, cw - 20, 124 };
    cor(m, 12, NV_C_BG_NEUTRAL, a);
    if (passo == P_LUZ) {
      GLuint s = nD ? tex_obter_larg(deit[0], 480.0f) : 0, d = s ? gfx_desfocado_tela(s, deit[0], 140.0f) : 0;
      if (d) gfx_arte_cover(m, d, tex_aspecto(deit[0]), 12, 0, 0.62f * ajustes_luz_fundo_k(i) * a);
      for (int j = 0; j < 2 && j < nD; j++) {
        GfxRect q = { m.x + 16 + j * 98.0f, m.y + 37, 90, 50 };
        GLuint t = tex_obter_larg(deit[j], q.w);
        if (t) gfx_arte_cover(q, t, tex_aspecto(deit[j]), 6, 0, a);
      }
    } else {
      txt_brilho(ajustes_texto_brilho_k(i));
      texto(TXT_TITULO2, "Aa", m.x + 20, m.y + 46, 180, CAL_TITULO, a);
      texto(TXT_M6_CAP, i18n("Continuar assistindo"), m.x + 20, m.y + 94, 184, NV_C_GLASS_FG_2, a);
      txt_brilho(ajustes_texto_brilho_k(nivel[1]));
    }
    TxtLinha t = txt_linha(TXT_PAPEL_LABEL_S, i18n(passo ? TXT[i] : LUZ[i]), 255, 255, 255, 255);
    txt_desenhar_tom(t, x + (cw - (float)t.w) * 0.5f, ty + 158 - (float)t.h * 0.5f, c, c, c, a);
    if (sugere[passo] == i) {
      TxtLinha s = txt_linha_corta(TXT_M6_CAP, i18n("Sugerido para esta TV"), 255, 255, 255, 255, cw - 16);
      txt_desenhar_tom(s, x + (cw - (float)s.w) * 0.5f, ty + 194 - (float)s.h * 0.5f, c, c, c, 0.70f * a);
    }
  }
}
