// COMEÇAR fora da prancha de TV: o layout adaptativo da base (af636bb2), para
// canvas retrato, desktop estreito, toque e escala de texto acima de 100%. So
// e incluido por comecar.c; eventos, foco, regras e estado sao os de la.
#include "botoes.h"
#include "plrui.h"
#include "revela.h"
#define MARGEM 120.0f
#define LG_W (NV_LAYOUT_REAL_W / gfx_escala_tela_txt())
#define LG_H (NV_LAYOUT_REAL_H / gfx_escala_tela_txt())
#define LG_ANC(v) ((v) / gfx_escala_tela_txt())

typedef struct { int r, g, b; } Tinta;

static const SDL_Color lg_CORES[COMECAR_CORES] = {
  {124,92,255,255}, {224,86,91,255}, {0,168,143,255},
  {240,160,48,255}, {61,139,255,255}, {224,90,160,255}
};
static float lg_ox, lg_oy, lg_largura, lg_coluna, lg_lateral;
static int lg_empilhado;   // passo 2 estreito e alto (retrato): opcoes na largura toda, painel embaixo
static void texto_importado(char *b, size_t n, int fonte);
static float lg_rodape_topo(void);
static float lg_corpo_y(void);
#define LG_P1_LINHA 96.0f
#define LG_P1_PAINEL_MIN 440.0f

static const char *const lg_SUB[PASSOS] = {
  "Cada perfil tem o próprio Continuar, as próprias listas e os próprios Ajustes. Dá para criar outros depois.",
  "Escolha uma. Dá para juntar as outras depois.",
  "O Nuvio avisa o tracker quando você termina um episódio e lê de lá o que falta ver. Pode ligar mais de um.",
  "Arrumamos isto enquanto você lia:",
};

static void lg_origem(void) {
  lg_ox = LG_ANC(MARGEM) - MARGEM;   // the mock's 120 px on both sides at every text scale
  lg_oy = 0;
  lg_largura = LG_W - 2.0f * LG_ANC(MARGEM);
  lg_coluna = fminf(passo == 0 ? 820.0f : 860.0f, (lg_largura - T21_GAP_BIG) * 0.55f);
  lg_lateral = lg_largura - lg_coluna - T21_GAP_BIG;
  lg_empilhado = 0;
  if (passo == 1 && lg_largura < 1100.0f) {
    float coluna = lg_coluna, lateral = lg_lateral;
    lg_coluna = lg_lateral = lg_largura;
    lg_empilhado = 1;
    if (lg_rodape_topo() - T21_GAP_CARD - lg_corpo_y() < 4.0f * LG_P1_LINHA + T21_GAP_CARD + LG_P1_PAINEL_MIN) {
      lg_coluna = coluna; lg_lateral = lateral; lg_empilhado = 0;
    }
  }
}

// Mock .rodape: 64 px controls centred 72 px above the bottom edge.
static float lg_rodape_centro(void) { return LG_ANC(NV_LAYOUT_REAL_H - 72.0f) - 32.0f; }
static float lg_rodape_topo(void) { return lg_rodape_centro() - BOTAO_H_PRIMARIO * 0.5f; }

// Body starts under title + measured subtitle + the mock's per-step gap, so a
// long or wrapped subtitle pushes the body instead of meeting the first row.
static float lg_titulo_y(void) { return LG_ANC(200.0f); }
static float lg_sub_y(void)    { return lg_titulo_y() + 67.0f + 18.0f; }
static float lg_titulo_largura(void) { return passo == 2 ? lg_largura : lg_coluna; }
static float lg_corpo_y(void) {
  static const float VAO[PASSOS] = { 30.0f, 34.0f, 40.0f, 20.0f };
  return lg_sub_y() + txt_bloco(TXT_V2_26, i18n(subtitulo(lg_SUB)), 0, 0, 0, 0, 0, lg_titulo_largura(), 34.0f, 0, 3) + VAO[passo];
}
// Right column of the mock (.dir): flush with the right margin.
static float lg_dir_x(float w) { return lg_ox + MARGEM + lg_largura - w; }

// Step 1 stacks field, colours and two rows; the gap shrinks before anything leaves the safe area.
static float lg_p0_vao(void) {
  float livre = lg_rodape_topo() - T21_GAP_CARD - lg_corpo_y() - (84.0f + 72.0f + 2.0f * 108.0f + 10.0f);
  return fminf(34.0f, fmaxf(12.0f, livre / 2.0f));
}

static const char *lg_rotulo_chip(int id, char *buf, size_t tam);
// Mock .chip: 20 px sides, 18/600 label (+ 7 px dot and 10 px gap when "on").
static float lg_chip_largura(int id, char *buf, size_t tam) {
  return 40.0f + (id == I_CH_HIST ? 17.0f : 0) + (float)txt_linha(TXT_AJ_SEG, lg_rotulo_chip(id, buf, tam), 0, 0, 0, 255).w;
}

// Chip lines once wrapped to the content width (1 at 100%, more at large text).
static int lg_linhas_chips(void) {
  char b[160];
  float x = 0;
  int l = 1;
  for (int i = I_CH_CW; i <= I_CH_HIST; i++) {
    if (!chip_ativo(i)) continue;
    float cw = fminf(lg_largura, lg_chip_largura(i, b, sizeof b));
    if (x > 0 && x + cw > lg_largura) { l++; x = 0; }
    x += cw + 14.0f;
  }
  return l;
}

static float lg_tracker_altura(void) {
  float livre = lg_rodape_topo() - T21_GAP_CARD - lg_corpo_y() - (46.0f + 34.0f + lg_linhas_chips() * (BOTAO_H_SECUNDARIO + 14.0f) - 14.0f);
  return fminf(330.0f, livre);
}

static void lg_poe(Item *it, int *n, int id, float x, float y, float w, float h) {
  if (*n >= MAX_ITENS) return;
  it[*n].id = id;
  it[*n].r = (GfxRect){ lg_ox + x, lg_oy + y, w, h };
  (*n)++;
}

// Rodape: os botoes da esquerda para a direita; o ultimo e o primario, salvo
// no resumo, onde o primario vem primeiro.
static void lg_rodape(Item *it, int *n) {
  float x = MARGEM, yc = lg_rodape_centro();
  int ids[3], k = 0, i;
  if (passo == PASSOS - 1) { ids[k++] = B_PRINC; ids[k++] = B_SEC; }
  else {
    ids[k++] = B_VOLTAR;   // on step 1 it leaves, like the Back key there
    ids[k++] = B_PRINC;
  }
  for (i = 0; i < k; i++) {
    int prim = ids[i] == B_PRINC;
    float w = botao_largura(rotulo_botao(ids[i]), botao_icone(ids[i]), prim);
    float h = prim ? BOTAO_H_PRIMARIO : BOTAO_H_SECUNDARIO;
    lg_poe(it, n, ids[i], x, yc - h * 0.5f, w, h);
    x += w + BOTAO_GAP;
  }
  if (passo < PASSOS - 1) {
    float w = botao_largura(rotulo_botao(B_PULAR), NULL, 0);
    lg_poe(it, n, B_PULAR, MARGEM + lg_largura - w, yc - BOTAO_H_SECUNDARIO * 0.5f, w, BOTAO_H_SECUNDARIO);   // quiet, far from Continue
  }
}

static int lg_montar(Item *it) {
  int n = 0, i;
  lg_origem();
  if (passo == 0) {
    float y = lg_corpo_y(), v = lg_p0_vao();
    float h = fminf(108.0f, (lg_rodape_topo() - T21_GAP_CARD - y - 84.0f - 72.0f - 2.0f * v - 10.0f) * .5f);
    lg_poe(it, &n, I_NOME, MARGEM, y, lg_coluna, 84.0f);
    y += 84.0f + v;
    for (i = 0; i < COMECAR_CORES; i++) lg_poe(it, &n, I_COR0 + i, MARGEM + (float)i * 90.0f, y, 72.0f, 72.0f);
    y += 72.0f + v;
    lg_poe(it, &n, I_INFANTIL, MARGEM, y, lg_coluna, h);
    lg_poe(it, &n, I_IDIOMA, MARGEM, y + h + 10.0f, lg_coluna, h);
  } else if (passo == 1) {
    float h = lg_empilhado ? LG_P1_LINHA : fminf(118.0f, (lg_rodape_topo() - T21_GAP_CARD - lg_corpo_y()) / 4.0f);
    int ids[4], k = linhas_passo1(ids);
    for (i = 0; i < k; i++) lg_poe(it, &n, ids[i], MARGEM, lg_corpo_y() + (float)i * h, lg_coluna, h - 10.0f);
  } else if (passo == 2) {
    float w = (lg_largura - 2.0f * 28.0f) / 3.0f, th = lg_tracker_altura(), x = MARGEM;
    float cy = lg_corpo_y() + th + 46.0f + 34.0f;
    char b[160];
    for (i = 0; i < 3; i++) lg_poe(it, &n, i, MARGEM + (float)i * (w + 28.0f), lg_corpo_y(), w, th);
    for (i = I_CH_CW; i <= I_CH_HIST; i++) {
      if (!chip_ativo(i)) continue;
      float cw = fminf(lg_largura, lg_chip_largura(i, b, sizeof b));
      if (x > MARGEM && x + cw > MARGEM + lg_largura) { x = MARGEM; cy += BOTAO_H_SECUNDARIO + 14.0f; }   // wrap at large text
      lg_poe(it, &n, i, x, cy, cw, BOTAO_H_SECUNDARIO);
      x += cw + 14.0f;
    }
  }
  lg_rodape(it, &n);
  return n;
}

// ----------------------------------------------------------- foco geometrico
static void lg_txt_em(TxtEstilo est, const char *s, float x, float y, float maxW, int r, int g, int b, float a) {
  TxtLinha l = txt_linha_corta(est, s, r, g, b, 255, maxW);
  txt_desenhar_alpha(l, x, y, a);
}

static float lg_txt_w(TxtEstilo est, const char *s) { return (float)txt_linha(est, s, 0, 0, 0, 255).w; }

// Mock .kick: short caps label, tracked, muted.
static void lg_kicker(const char *s, float x, float y, float a) {
  char up[200];
  idioma_maiusc_em(ajustes_idioma(), up, sizeof up, i18n(s));
  txt_tracking(T21_KICKER, up, 150, 156, 168, x, y, a, 2.5f);
}

static void lg_cor_perfil(SDL_Color c, float *r, float *g, float *b) {
  *r = c.r / 255.0f; *g = c.g / 255.0f; *b = c.b / 255.0f;
}

static void lg_pt_foco(int id, int nada) { (void)nada; foco = id; }

static void lg_alvo(GfxRect r, int id) {
  if (aberto) ponteiro_alvo(r.x, r.y, r.w, r.h, lg_pt_foco, NULL, id, 0);
}

// Enter: rows rise 24 px and fade in a 28 ms stagger (revela_onda_atraso).
static float lg_entrada_item(GfxRect *r, int i) {
  float p = ajustes_animacoes_reduzidas() ? 1 :
    revela_entra(1, revela_onda_atraso(i, 0), 1 + (Uint32)(tempoPasso * 1000));
  float a = gfx_opacidade_grupo;
  gfx_opacidade_grupo *= p;
  r->y += (1 - p) * NV_ENTRA_DY;
  return a;
}

// Mock .vid row: island surface at rest, the shared lighter step on focus,
// plus the focus spring lift (1 + .02 f). Ink never inverts.
static GfxRect lg_superficie(GfxRect r, float raioPx, float f, float a, Tinta *pri, Tinta *sec) {
  float k = 1.0f + 0.02f * f;
  GfxRect s = { r.x - r.w * (k - 1) * .5f, r.y - r.h * (k - 1) * .5f, r.w * k, r.h * k };
  t21_ilha(s, raioPx, a);
  plrui_linha_foco(s, raioPx, f * a);
  *pri = (Tinta){243, 242, 239};
  *sec = (Tinta){186, 192, 204};
  return s;
}

static void lg_bola(float x, float y, float lado, const char *letra, const char *icone, Tinta t, float focado, float a) {
  GfxRect b = { x, y, lado, lado };
  gfx_cor(b, 0.31f, 1, 1, 1, (.07f + .09f * focado) * a);
  if (icone) gfx_icone((GfxRect){ x + lado * 0.28f, y + lado * 0.28f, lado * 0.44f, lado * 0.44f }, icone,
                       (float)t.r / 255.0f, (float)t.g / 255.0f, (float)t.b / 255.0f, a);
  else if (letra) {
    TxtLinha l = txt_linha(TXT_ILHA_NOME, letra, t.r, t.g, t.b, 255);
    txt_desenhar_alpha(l, x + (lado - (float)l.w) * 0.5f, y + (lado - (float)l.h) * 0.5f, a);
  }
}

// Row of the mock .opc: icon tile, title, description, trailing piece.
static void lg_linha_opcao(GfxRect r, float f, const char *letra, const char *icone, const char *t, const char *d, int feito, float a) {
  Tinta p, s;
  r = lg_superficie(r, 24.0f, f, a, &p, &s);
  lg_bola(r.x + 26.0f, r.y + (r.h - 64.0f) * .5f, 64.0f, letra, icone, p, f, a);
  lg_txt_em(TXT_ILHA_NOME, t, r.x + 112.0f, r.y + r.h * .5f - 32.0f, r.w - 250.0f, p.r, p.g, p.b, a);
  if (feito) s = (Tinta){ GFX_RGB_BYTES(NV_C_PRESSURE_OK >> 8) };
  lg_txt_em(TXT_ILHA_SUB, d, r.x + 112.0f, r.y + r.h * .5f + 4.0f, r.w - 220.0f, s.r, s.g, s.b, a);
}

static void lg_seta(GfxRect r, float a) {
  gfx_icone((GfxRect){ r.x + r.w - 28.0f - 26.0f, r.y + (r.h - 26.0f) * 0.5f, 26.0f, 26.0f }, "aj_chevron-right",
            186 / 255.0f, 192 / 255.0f, 204 / 255.0f, a);
}

// Mock .lig: 64x36 switch; accent track with contrast knob when on.
static void lg_interruptor(float x, float y, int ligado, float a) {
  float ar, ag, ab;
  GfxRect botao = { x + (ligado ? 32.0f : 4.0f), y + 4, 28, 28 };
  ajustes_acento(&ar, &ag, &ab);
  if (ligado) {
    unsigned tinta = ajustes_tinta_preenchimento(18, 255);
    gfx_cor((GfxRect){ x, y, 64, 36 }, .5f, ar, ag, ab, a);
    gfx_cor(botao, .5f, GFX_RGB_NORMALIZADO(tinta), a);
  } else {
    gfx_cor((GfxRect){ x, y, 64, 36 }, .5f, 1, 1, 1, .14f * a);
    gfx_cor(botao, .5f, .73f, .73f, .73f, a);
  }
}

// Three waiting dots of the mock .espera (shared breathing point).
static float lg_espera(float x, float y, const char *s, float a) {
  for (int j = 0; j < 3; j++) plrui_respira(x + 5 + j * 22, y + 14, 10, SDL_GetTicks() + j * 180, a);
  lg_txt_em(TXT_ILHA_SUB, s, x + 80, y, 900, 186, 192, 204, a);
  return y + 30;
}

// A lg_inicial do nome (um caractere UTF-8), em maiuscula quando e ASCII.
static void lg_inicial(char *dst, size_t tam) {
  const unsigned char *p = (const unsigned char *)dados.nome;
  size_t n = 1;
  if (!*p) { snprintf(dst, tam, "?"); return; }
  if (*p >= 0xF0) n = 4; else if (*p >= 0xE0) n = 3; else if (*p >= 0xC0) n = 2;
  if (n >= tam) n = tam - 1;
  memcpy(dst, p, n);
  dst[n] = 0;
  if (n == 1) dst[0] = (char)toupper(dst[0]);
}

static void lg_avatar(float cx, float cy, float lado, int cor, TxtEstilo est, float a) {
  float r, g, b;
  char ini[8];
  TxtLinha l;
  lg_cor_perfil(lg_CORES[cor], &r, &g, &b);
  gfx_cor((GfxRect){ cx - lado * 0.5f, cy - lado * 0.5f, lado, lado }, 0.5f, r, g, b, a);
  lg_inicial(ini, sizeof ini);
  l = txt_linha(est, ini, 255, 255, 255, 255);
  txt_desenhar_alpha(l, cx - (float)l.w * 0.5f, cy - (float)l.h * 0.5f, a);
}

static const char *lg_nome_exibido(void) { return dados.nome[0] ? dados.nome : i18n("Perfil principal"); }

static void lg_cabecalho(float a) {
  static const char *const ROT[PASSOS] = { "1 · Perfil", "2 · Trazer suas coisas", "3 · Acompanhar", "4 · Pronto" };
  // Mock .marca at (120, 64); .passos from x 520 to the right margin, top 70.
  float inicio = fminf(LG_ANC(520.0f) - LG_ANC(MARGEM), lg_largura * .3f);
  float ar, ag, ab, segW = (lg_largura - inicio - 3.0f * 12.0f) / 4.0f;
  int i;
  lg_txt_em(TXT_LOG_T34, "nuvio", lg_ox + MARGEM, LG_ANC(64.0f) - 2.0f, inicio - 24.0f, 243, 242, 239, a);
  ajustes_acento(&ar, &ag, &ab);
  for (i = 0; i < PASSOS; i++) {
    float x = lg_ox + MARGEM + inicio + (float)i * (segW + 12.0f);
    GfxRect s = { x, LG_ANC(70.0f), segW, 5.0f };
    if (i < passo) gfx_cor(s, 0.5f, 1, 1, 1, 0.55f * a);
    else if (i == passo) {
      gfx_cor(s, .5f, 1, 1, 1, .12f * a);
      s.w *= anim_saida(anim_atraso(tempoPasso, 0, 0, T21_ENTER_MS));
      if (s.w > .01f) gfx_cor(s, .5f, ar, ag, ab, a);
    }
    else gfx_cor(s, 0.5f, 1, 1, 1, 0.12f * a);
    lg_txt_em(TXT_CAPTION, i18n(ROT[i]), x, LG_ANC(70.0f) + 13.0f, segW, i <= passo ? 186 : 120, i <= passo ? 192 : 126, i <= passo ? 204 : 138, a);
  }
}

// Mock .h1 64/800 and .sub (muted), at the step's column width.
static void lg_titulo(const char *t, float a) {
  float w = lg_titulo_largura();
  if (txt_tracking(TXT_AJ_NUM64, t, 0, 0, 0, -1, 0, 0, -1.28f) <= w)   // mock letter-spacing -.02em
    txt_tracking(TXT_AJ_NUM64, t, 248, 249, 252, lg_ox + MARGEM, lg_titulo_y(), a, -1.28f);
  else if (passo == 1)   // a pergunta do passo 2 encolhe em vez de cortar
    txt_cabe_bruta(TXT_AJ_NUM64, t, 248, 249, 252, lg_ox + MARGEM, lg_titulo_y(), w, 0.7f, a);
  else lg_txt_em(TXT_AJ_NUM64, t, lg_ox + MARGEM, lg_titulo_y(), w, 248, 249, 252, a);
  txt_bloco(TXT_V2_26, i18n(subtitulo(lg_SUB)), 160, 160, 158, lg_ox + MARGEM, lg_sub_y(), w, 34.0f, a, 3);
}

static void lg_desenha_passo0(float a) {
  Item it[MAX_ITENS];
  int n = lg_montar(it), i;
  Tinta p, s;
  char lng[160];
  lg_titulo(i18n("Quem vai assistir?"), a);
  for (i = 0; i < n; i++) {
    GfxRect r = it[i].r;
    int id = it[i].id;
    float f = focoAnim[id];
    if (id >= B_VOLTAR) continue;
    float grupo = lg_entrada_item(&r, id >= I_INFANTIL ? id - 5 : id >= I_COR0 ? 1 : 0);
    if (id == I_NOME) {
      float ar, ag, ab, tx = r.x + 28.0f;
      GfxRect q = lg_superficie(r, 24.0f, f, a, &p, &s);
      if (dados.nome[0]) {
        lg_txt_em(TXT_ILHA_TITULO, dados.nome, tx, q.y + (q.h - 48.0f) * 0.5f, q.w - 380.0f, p.r, p.g, p.b, a);
        tx += fminf(lg_txt_w(TXT_ILHA_TITULO, dados.nome), q.w - 380.0f) + 10.0f;
      } else lg_txt_em(TXT_ILHA_TITULO, i18n("Seu nome"), tx, q.y + (q.h - 48.0f) * 0.5f, q.w - 380.0f, s.r, s.g, s.b, 0.7f * a);
      ajustes_acento(&ar, &ag, &ab);   // mock .cur: caret in the accent while focused
      if (f > .01f && dados.nome[0]) gfx_cor((GfxRect){ tx, q.y + (q.h - 38.0f) * .5f, 3, 38 }, 0, ar, ag, ab, f * a);
      { const char *dica = i18n("ou digite pelo celular");
        lg_txt_em(TXT_ILHA_SUB, dica, q.x + q.w - 28.0f - fminf(lg_txt_w(TXT_ILHA_SUB, dica), 340.0f),
               q.y + (q.h - 26.0f) * 0.5f, 340.0f, 150, 156, 168, a); }
      lg_alvo(r, id);
    } else if (id >= I_COR0 && id < I_COR0 + COMECAR_CORES) {
      int c = id - I_COR0;
      float g = f * 5.0f;   // mock: scale 1.14 on focus
      GfxRect d = { r.x - g, r.y - g, r.w + 2 * g, r.h + 2 * g };
      if (f > .01f) gfx_rect((GfxRect){ d.x - 10, d.y + 4, d.w + 20, d.h + 22 }, 0, GFX_SOMBRA, 1, 0, 0, .5f, 0, 0, 0, .5f * f * a);
      lg_avatar(d.x + d.w * .5f, d.y + d.h * .5f, d.w, c, TXT_ILHA_TITULO, a);
      if (c == dados.cor)   // chosen colour: tick badge, no ring (DESIGN focus rule)
        gfx_icone((GfxRect){ d.x + d.w - 22, d.y - 4, 26, 26 }, "aj_circle-check", 1, 1, 1, a);
      lg_alvo(r, id);
    } else if (id == I_INFANTIL) {
      lg_linha_opcao(r, f, NULL, "aj_lock", i18n("Perfil infantil"),
                  i18n(cmTravado() ? "Este perfil tem PIN: mude em Ajustes › Interface e conta"
                                          : "Só classificação livre e 10 anos; sem TV ao vivo"), 0, a);
      lg_interruptor(r.x + r.w - 28.0f - 64.0f, r.y + (r.h - 36.0f) * .5f, cmInfantil(), a);
      lg_alvo(r, id);
    } else if (id == I_IDIOMA) {
      const char *leg = ling_legenda();
      if (leg && *leg) snprintf(lng, sizeof lng, i18n("%s · legendas em %s"), i18n(ajustes_idioma_nome()), i18n(ling_nome(leg)));
      else snprintf(lng, sizeof lng, "%s", i18n(ajustes_idioma_nome()));
      lg_linha_opcao(r, f, NULL, "aj_languages", i18n("Idioma e legendas"), lng, 0, a);
      lg_seta(r, a);
      lg_alvo(r, id);
    }
    gfx_opacidade_grupo = grupo;
  }
  // O painel da direita: o perfil como vai ficar.
  // Mock: a 520 card centred in the 760 right column, top 250, sized by its content.
  { float dw = fminf(760.0f, lg_lateral), w = fminf(520.0f, dw), px = lg_dir_x(dw) + (dw - w) * .5f;
    float y = lg_titulo_y() + 50.0f, h = fminf(395.0f, lg_rodape_topo() - T21_GAP_CARD - y - 110.0f);
    float lado = fminf(200.0f, h - 195.0f);
    GfxRect r = {px, y, w, h};
    float grupo = lg_entrada_item(&r, 2);
    t21_ilha(r, T21_R_MODAL, a);
    lg_avatar(px + w * .5f, r.y + 44.0f + lado * .5f, lado, dados.cor, TXT_TITULO1, a);
    { const char *nm = lg_nome_exibido(); float nw = fminf(lg_txt_w(TXT_ILHA_TITULO, nm), w - 64.0f);
      lg_txt_em(TXT_ILHA_TITULO, nm, px + (w - nw) * .5f, r.y + 44.0f + lado + 22.0f, w - 64.0f, 248, 249, 252, a); }
    { const char *sb = i18n("Perfil principal · desta TV"); float sw = fminf(lg_txt_w(TXT_ILHA_SUB, sb), w - 64.0f);
      lg_txt_em(TXT_ILHA_SUB, sb, px + (w - sw) * .5f, r.y + 44.0f + lado + 80.0f, w - 64.0f, 150, 156, 168, a); }
    txt_bloco(TXT_ILHA_SUB, i18n("Já usa o Nuvio em outra TV? No próximo passo, “Conta Nuvio” traz os perfis de lá."),
              130, 136, 148, px, r.y + h + 28.0f, w, 28.0f, a, 3);
    gfx_opacidade_grupo = grupo; }
}

// "K7QX2M" -> "K7Q X2M", as on the mock; other lengths stay as they are.
static void lg_codigo_espacado(const char *c, char *dst, size_t tam) {
  if (strlen(c) == 6) snprintf(dst, tam, "%.3s %.3s", c, c + 3);
  else snprintf(dst, tam, "%s", c);
}

// O endereco quebra por caractere, nunca com reticencias: e a saida de quem
// nao tem camera, e cortado nao serve. Devolve a altura (alpha 0 so mede).
static float lg_url_quebrada(TxtEstilo est, const char *s, float x, float y, float larg, float lead, float a) {
  char lin[256];
  size_t i = 0, n = strlen(s);
  float h = 0.0f;
  while (i < n) {
    size_t k = 1;
    while (i + k < n && k + 1 < sizeof lin) {
      memcpy(lin, s + i, k + 1); lin[k + 1] = 0;
      if (txt_largura(est, lin) > larg) break;
      k++;
    }
    if (i + k < n) {   // de preferencia depois de uma barra, sem deixar sobra minuscula
      size_t b = k;
      while (b > k / 2 && s[i + b - 1] != '/') b--;
      if (s[i + b - 1] == '/' && b > k / 2) k = b;
    }
    memcpy(lin, s + i, k); lin[k] = 0;
    if (a > 0.0f) { TxtLinha l = txt_linha(est, lin, 186, 192, 204, 255); txt_desenhar_alpha(l, x, y + h, a); }
    h += lead;
    i += k;
  }
  return h;
}

// A espera com os tres pontos, a frase quebrada na largura que sobra.
static float lg_espera_em(float x, float y, float larg, const char *s, float a) {
  float h;
  for (int j = 0; j < 3; j++) plrui_respira(x + 5 + j * 22, y + 14, 10, SDL_GetTicks() + j * 180, a);
  h = fmaxf(30.0f, txt_bloco(TXT_ILHA_SUB, s, 186, 192, 204, x + 80.0f, y, larg - 80.0f, 28.0f, a, 0));
  CM_TESTE_CAIXA("espera", x, y, larg, h);
  return h;
}

// Mock 3B side panel while Stremio waits: QR, link, spaced code, waiting dots, footnote.
static void lg_painel_stremio(float x, float y, float w, float ph, ImpfEstado e, const char *d, float a) {
  // Mock 3B: 300 px QR card, text column centred beside it.
  float lado = fminf(fminf(300.0f, ph - 286.0f), (w - 124.0f) * (w < 900.0f ? .4f : .5f));
  float qy = y + 86.0f, tx = x + 44.0f + lado + 36.0f, tw = w - (tx - x) - 44.0f, sy;
  const char *aponte = i18n("Aponte a câmera do celular e entre na sua conta lá.");
  const char *digite = i18n("ou digite no endereço");
  const char *espera = e == IMPF_OK ? d : i18n("Esperando o celular · código vale 10 min");
  char cod[32], up[200];
  CM_TESTE_CAIXAS();
  CM_TESTE_CAIXA("painel", x, y, w, ph);
  lg_codigo_espacado(ultimoCodigo, cod, sizeof cod);
  if (w < 900.0f) {
    float cx = x + 44.0f, cw = w - 88.0f, codW = txt_tracking(TXT_V2_TIT, cod, 0, 0, 0, -1, 0, 0, 4.0f);
    float aH = txt_bloco(TXT_AJ_TEXTO, aponte, 0, 0, 0, 0, 0, tw, 32.0f, 0, 0);
    float lH = txt_bloco(TXT_ILHA_SUB, digite, 0, 0, 0, 0, 0, cw, 28.0f, 0, 0);
    float uH = lg_url_quebrada(TXT_ILHA_SUB, ultimoLink, 0, 0, cw, 28.0f, 0);
    float eH = fmaxf(30.0f, txt_bloco(TXT_ILHA_SUB, espera, 0, 0, 0, 0, 0, cw - 80.0f, 28.0f, 0, 0));
    float kW, kH, trk = 4.0f;
    idioma_maiusc_em(ajustes_idioma(), up, sizeof up, i18n("Conta Stremio · pelo celular"));
    kW = txt_tracking(T21_KICKER, up, 0, 0, 0, -1, 0, 0, 2.5f);
    if (aH + 64.0f <= lado && codW <= tw && qy + lado + 20.0f + lH + uH + 20.0f + eH <= y + ph - 24.0f && kW <= cw) {
      // Estreito: o QR e o codigo lado a lado; o endereco ganha a largura toda embaixo.
      lg_kicker("Conta Stremio · pelo celular", cx, y + 44.0f, a);
      CM_TESTE_CAIXA("kicker", cx, y + 44.0f, kW, 30.0f);
      celb_qr_desenhar_lado(ultimoLink, cx, qy, lado, a);
      CM_TESTE_CAIXA("qr", cx, qy, lado, lado);
      txt_bloco(TXT_AJ_TEXTO, aponte, 220, 224, 230, tx, qy, tw, 32.0f, a, 0);
      CM_TESTE_CAIXA("aponte", tx, qy, tw, aH);
      txt_tracking(TXT_V2_TIT, cod, 248, 249, 252, tx, qy + lado - 48.0f, a, 4.0f);
      CM_TESTE_CAIXA("codigo", tx, qy + lado - 48.0f, codW, 48.0f);
      sy = qy + lado + 20.0f;
    } else {
      // Apertado (janela estreita com texto grande): tudo empilhado na largura
      // do painel, frases no corpo menor e a espera curta; o QR fica com a
      // altura que sobra.
      float ky, fixo, g = 12.0f, topo = 44.0f, base = 24.0f;
      int semQr = 0, codL = 1;
      char cod1[16] = "", cod2[16] = "";
      static const float VAO[] = { 12.0f, 8.0f, 6.0f }, TOPO[] = { 44.0f, 36.0f, 28.0f }, BASE[] = { 24.0f, 20.0f, 16.0f };
      if (e != IMPF_OK) espera = i18n("Esperando o celular");
      // Alturas medidas com as linhas efetivas (traducao e escala de texto);
      // o respiro encolhe em degraus (vaos, topo, base, e por fim a margem
      // lateral, que tambem tira linhas) ate o QR ter 120. O QR nunca passa do
      // que sobra: abaixo de 96 ele nao e legivel e sai, junto com a frase da
      // camera; codigo, endereco e espera ficam inteiros.
      for (int s = 0; s < 2; s++) {
        float sobra = 0.0f;
        for (int m = 0; m < 2; m++) {
          cx = x + (m ? 28.0f : 44.0f); cw = w - 2.0f * (cx - x);
          eH = fmaxf(30.0f, txt_bloco(TXT_ILHA_SUB, espera, 0, 0, 0, 0, 0, cw - 80.0f, 28.0f, 0, 0));
          kH = kW <= cw ? 30.0f : txt_bloco(T21_KICKER, up, 0, 0, 0, 0, 0, cw, 30.0f, 0, 0);
          aH = txt_bloco(TXT_ILHA_SUB, aponte, 0, 0, 0, 0, 0, cw, 28.0f, 0, 0);
          lH = txt_bloco(TXT_ILHA_SUB, digite, 0, 0, 0, 0, 0, cw, 28.0f, 0, 0);
          uH = lg_url_quebrada(TXT_ILHA_SUB, ultimoLink, 0, 0, cw, 28.0f, 0);
          trk = 4.0f; codW = txt_tracking(TXT_V2_TIT, cod, 0, 0, 0, -1, 0, 0, trk);
          if (codW > cw) { trk = 0.0f; codW = txt_tracking(TXT_V2_TIT, cod, 0, 0, 0, -1, 0, 0, 0.0f); }
          codL = 1;
          if (codW > cw && strchr(cod, ' ')) {   // "K7Q X2M" em duas linhas, sem encolher o corpo
            size_t c = (size_t)(strchr(cod, ' ') - cod);
            snprintf(cod1, sizeof cod1, "%.*s", (int)c, cod); snprintf(cod2, sizeof cod2, "%s", cod + c + 1);
            trk = 4.0f; codL = 2;
            codW = fmaxf(txt_tracking(TXT_V2_TIT, cod1, 0, 0, 0, -1, 0, 0, trk), txt_tracking(TXT_V2_TIT, cod2, 0, 0, 0, -1, 0, 0, trk));
          }
          for (int n = 0; n < 3; n++) {
            g = VAO[n]; topo = TOPO[n]; base = BASE[n];
            fixo = kH + g + lH + uH + g + 48.0f * codL + g + eH + (s ? 0.0f : g + aH + g);
            sobra = ph - topo - base - fixo;
            lado = s ? 0.0f : fminf(fminf(300.0f, cw), sobra);
            if (s ? sobra >= 0.0f : lado >= 120.0f) break;
          }
          if (s ? sobra >= 0.0f : lado >= 96.0f) break;
        }
        if (s || lado >= 96.0f) break;
        semQr = 1;
      }
      ky = y + topo;
      if (kW <= cw) lg_kicker("Conta Stremio · pelo celular", cx, ky, a);
      else txt_bloco(T21_KICKER, up, 150, 156, 168, cx, ky, cw, 30.0f, a, 0);
      CM_TESTE_CAIXA("kicker", cx, ky, fminf(kW, cw), kH);
      sy = qy = ky + kH + g;
      if (!semQr) {
        celb_qr_desenhar_lado(ultimoLink, cx, qy, lado, a);
        CM_TESTE_CAIXA("qr", cx, qy, lado, lado);
        sy = qy + lado + g;
        txt_bloco(TXT_ILHA_SUB, aponte, 220, 224, 230, cx, sy, cw, 28.0f, a, 0);
        CM_TESTE_CAIXA("aponte", cx, sy, cw, aH);
        sy += aH + g;
      }
      txt_bloco(TXT_ILHA_SUB, digite, 150, 156, 168, cx, sy, cw, 28.0f, a, 0);
      CM_TESTE_CAIXA("digite", cx, sy, cw, lH);
      sy += lH;
      lg_url_quebrada(TXT_ILHA_SUB, ultimoLink, cx, sy, cw, 28.0f, a);
      CM_TESTE_CAIXA("endereco", cx, sy, cw, uH);
      sy += uH + g;
      if (codL == 2) {
        txt_tracking(TXT_V2_TIT, cod1, 248, 249, 252, cx, sy, a, trk);
        txt_tracking(TXT_V2_TIT, cod2, 248, 249, 252, cx, sy + 48.0f, a, trk);
      } else txt_tracking(TXT_V2_TIT, cod, 248, 249, 252, cx, sy, a, trk);
      CM_TESTE_CAIXA("codigo", cx, sy, codW, 48.0f * codL);
      sy += 48.0f * codL + g;
      lg_espera_em(cx, sy, cw, espera, a);
      return;
    }
    txt_bloco(TXT_ILHA_SUB, digite, 150, 156, 168, cx, sy, cw, 28.0f, a, 0);
    CM_TESTE_CAIXA("digite", cx, sy, cw, lH);
    sy += lH;
    lg_url_quebrada(TXT_ILHA_SUB, ultimoLink, cx, sy, cw, 28.0f, a);
    CM_TESTE_CAIXA("endereco", cx, sy, cw, uH);
    sy += uH + 20.0f;
    lg_espera_em(cx, sy, cw, espera, a);
    return;
  }
  lg_kicker("Conta Stremio · pelo celular", x + 44.0f, y + 44.0f, a);
  celb_qr_desenhar_lado(ultimoLink, x + 44.0f, qy, lado, a);
  sy = txt_bloco(TXT_AJ_TEXTO, aponte, 0, 0, 0, 0, 0, tw, 32.0f, 0, 3);
  sy = qy + fmaxf(0, (lado - (sy + 20.0f + 28.0f + 28.0f + 64.0f)) * .5f);
  sy += txt_bloco(TXT_AJ_TEXTO, aponte, 220, 224, 230, tx, sy, tw, 32.0f, a, 3) + 20.0f;
  lg_txt_em(TXT_ILHA_SUB, digite, tx, sy, tw, 150, 156, 168, a);
  if (lg_txt_w(TXT_ILHA_SUB, ultimoLink) <= tw) lg_txt_em(TXT_ILHA_SUB, ultimoLink, tx, sy + 28.0f, tw, 186, 192, 204, a);
  else { CM_TESTE_CORTE(); lg_txt_em(TXT_ILHA_SUB, ultimoLink, tx, sy + 28.0f, tw, 186, 192, 204, a); }
  txt_tracking(TXT_V2_TIT, cod, 248, 249, 252, tx, sy + 62.0f, a, 4.0f);
  sy = qy + lado + 30.0f;
  lg_espera(x + 44.0f, sy, espera, a);
  if (sy + 70.0f < y + ph - 60.0f) {
    gfx_cor((GfxRect){ x + 44.0f, sy + 54.0f, w - 88.0f, 1 }, 0, 1, 1, 1, .08f * a);
    txt_bloco(TXT_ILHA_SUB, i18n("Sua senha fica no celular; a TV recebe só a chave da conta. Os add-ons chegam na ordem em que estão no Stremio."),
              186, 192, 204, x + 44.0f, sy + 74.0f, w - 88.0f, 28.0f, a, 2);
  }
}

static void lg_desenha_passo1(float a) {
  Item it[MAX_ITENS];
  int n = lg_montar(it), i;
  lg_titulo(i18n(contas ? "Suas contas" : "Por onde quer começar?"), a);
  for (i = 0; i < n; i++) {
    GfxRect r = it[i].r;
    int id = it[i].id;
    if (id >= B_VOLTAR) continue;
    char feito[96];
    float grupo = lg_entrada_item(&r, i);
    feito_linha(id, feito, sizeof feito);
    lg_linha_opcao(r, focoAnim[id], OP1[id].letra, OP1[id].icone, i18n(OP1[id].nome),
                   feito[0] ? feito : i18n(OP1[id].desc), feito[0] != 0, a);
    if (feito[0]) gfx_icone((GfxRect){ r.x + r.w - 54.0f, r.y + (r.h - 26.0f) * 0.5f, 26.0f, 26.0f }, "aj_check",
                            GFX_TOK_RGB(NV_C_PRESSURE_OK), a);
    else lg_seta(r, a);
    lg_alvo(r, id);
    gfx_opacidade_grupo = grupo;
  }
  // O painel da direita explica a opcao em foco; as apagadas dizem a verdade.
  // Mock: 700 wide at the right margin, top 220, the same height for every option.
  { float w = fminf(700.0f, lg_lateral), x = lg_dir_x(w), y = lg_titulo_y() + 20.0f;
    const char *t, *d;
    int extra = 0;
    int opcao = foco < B_VOLTAR ? foco : !contas ? I_CONTAS : importarfluxo_fonte() == IMPF_STREMIO ? I_STREMIO :
                importarfluxo_fonte() == IMPF_AIOM ? I_AIO : I_NUVIO;
    int ativo = (opcao == I_STREMIO && importarfluxo_fonte() == IMPF_STREMIO) ||
                (opcao == I_AIO && importarfluxo_fonte() == IMPF_AIOM);
    ImpfEstado e = ativo ? importarfluxo_estado() : IMPF_PARADO;
    char msg[200];
    if (lg_empilhado) { w = lg_largura; x = lg_dir_x(w); y = lg_corpo_y() + 4.0f * LG_P1_LINHA - 10.0f + T21_GAP_CARD; }
    if (opcao == I_STREMIO || opcao == I_AIO) {
      t = i18n(opcao == I_STREMIO ? "Conta Stremio" : "AIOManager");
      if (e == IMPF_OK) {
        texto_importado(msg, sizeof msg, importarfluxo_fonte());   // AIOManager: so add-ons
        d = msg;
      } else if (e == IMPF_ERRO)   // OK so tenta de novo com o foco na opcao
        d = i18n(foco == opcao ? "Não deu certo. OK para tentar de novo." : "Não deu certo com esta.");
      else if (e == IMPF_TRABALHA) d = i18n("Importando…");
      else if (e == IMPF_ESPERA)
        d = i18n(opcao == I_STREMIO ? "Abra este endereço no celular e digite o código:"
                                   : "Cole no celular o link de exportação do AIOManager.");
      else d = i18n(opcao == I_STREMIO ? "Entre com a sua conta Stremio pelo celular. Os add-ons e a biblioteca vêm para cá."
                                      : "Cole no celular o link de exportação do AIOManager. Só os add-ons entram.");
      extra = e == IMPF_ESPERA;
    } else if (opcao == I_NUVIO) {
      t = i18n("Conta Nuvio");
      d = i18n("Você já entrou na sua conta Nuvio. Perfis, Ajustes e salvos de outras TVs chegam por ela.");
    } else if (opcao == I_CONTAS) {
      t = i18n("Suas contas");
      d = i18n("Add-ons, catálogos e o que estava assistindo.");
    } else if (opcao == I_SERVIDORES) {
      t = i18n("Seus servidores");
      d = i18n("Conecte o servidor da sua casa para ver os filmes e as séries dele aqui.");
    } else if (opcao == I_AOVIVO) {
      t = i18n("TV ao vivo");
      d = i18n("Traga a sua lista de canais para ver a TV ao vivo aqui.");
    } else {
      t = i18n("Começar do zero");
      d = i18n("Você segue com o que já está nesta TV e junta o resto quando quiser.");
    }
    float ph = lg_empilhado ? lg_rodape_topo() - T21_GAP_CARD - y : fminf(586.0f, lg_rodape_topo() - T21_GAP_CARD - y);
    GfxRect r = {x, y, w, ph};
    float grupo = lg_entrada_item(&r, 4);
    y = r.y;
    t21_ilha(r, T21_R_MODAL, a);
    int codigoVivo = codigo_stremio_ativo();   // todo quadro: o QR velho sai assim que a espera acaba
    if (opcao == I_STREMIO && e == IMPF_ESPERA && codigoVivo) lg_painel_stremio(x, y, w, ph, e, d, a);
    else {
      lg_kicker(nesta_tv(opcao) ? "Nesta TV" : "Pelo celular", x + 44.0f, y + 44.0f, a);
      lg_txt_em(TXT_ILHA_TITULO, t, x + 44.0f, y + 80.0f, w - 88.0f, 248, 249, 252, a);
      txt_bloco(TXT_V2_26, d, 200, 205, 215, x + 44.0f, y + 140.0f, w - 88.0f, 36.0f, 0.9f * a, extra ? 2 : 5);
      if (extra && opcao == I_AIO && celb_embutido(CELB_IMPORTAR))
        celb_desenhar_em_aviso(CELB_IMPORTAR, (GfxRect){ x + 44.0f, y + 220.0f, w - 88.0f, ph - 250.0f }, a,
                               foco != I_AIO ? celb_aviso_curto(CELB_IMPORTAR) : NULL);
      if (e == IMPF_OK) lg_espera(x + 44.0f, y + ph - 70.0f, d, a);
    }
    gfx_opacidade_grupo = grupo; }
}

static const char *lg_rotulo_chip(int id, char *buf, size_t tam) {
  if (id == I_CH_HIST) return i18n("Importar o que já foi visto");
  snprintf(buf, tam, "%s %s", i18n(id == I_CH_CW ? "Continuar assistindo vem de" : "O + salva em"),
           i18n(ajustes_rapido_valor(op_chip(id))));
  return buf;
}

// Mock .chip: 56 high pill, label + muted value; focus = the shared accent pill.
static void lg_chip(GfxRect r, int id, float f, float a) {
  char b[160];
  unsigned tinta = ajustes_tinta_preenchimento(18, 255);
  Tinta canais = { GFX_RGB_BYTES(tinta) };
  int tr = (int)(243 + (canais.r - 243) * f);
  int tg = (int)(243 + (canais.g - 243) * f);
  int tb = (int)(243 + (canais.b - 243) * f);
  const char *pre = i18n(id == I_CH_CW ? "Continuar assistindo vem de" : "O + salva em");
  float x = r.x + 20.0f;
  plrui_botao_repouso(r, a);
  plrui_pilula_foco(r, f * a);
  if (id == I_CH_HIST) {
    int on = cmTrakt() || cmSimkl();
    float ar, ag, ab;
    ajustes_acento(&ar, &ag, &ab);
    if (on) gfx_cor((GfxRect){ x, r.y + r.h * .5f - 4, 8, 8 }, .5f,
                    ar + (canais.r / 255.0f - ar) * f,
                    ag + (canais.g / 255.0f - ag) * f,
                    ab + (canais.b / 255.0f - ab) * f, a);
    lg_txt_em(TXT_AJ_SEG, lg_rotulo_chip(id, b, sizeof b), x + 17.0f, r.y + (r.h - 26.0f) * .5f, r.w - 57.0f, tr, tg, tb, a);
    return;
  }
  lg_txt_em(TXT_AJ_SEG, pre, x, r.y + (r.h - 26.0f) * .5f, r.w, tr, tg, tb, a);
  x += lg_txt_w(TXT_AJ_SEG, pre) + lg_txt_w(TXT_AJ_SEG, " ");
  tinta = ajustes_tinta_preenchimento(60, 238);
  canais = (Tinta){ GFX_RGB_BYTES(tinta) };
  lg_txt_em(TXT_AJ_SEG, i18n(ajustes_rapido_valor(op_chip(id))), x, r.y + (r.h - 26.0f) * .5f, r.x + r.w - x,
         (int)(150 + (canais.r - 150) * f), (int)(150 + (canais.g - 150) * f), (int)(150 + (canais.b - 150) * f), a);
}

static void lg_desenha_passo2(float a) {
  static const struct { const char *nome, *desc, *letra, *icone; } TK[3] = {
    { "Trakt", "Histórico, watchlist e Próximos episódios.", "T", NULL },
    { "Simkl", "Bom para anime. Entra pelo código no celular.", "S", NULL },
    { "Só nesta TV", "Sem conta externa. O progresso fica guardado neste perfil.", NULL, "aj_tv-minimal-play" },
  };
  Item it[MAX_ITENS];
  int n = lg_montar(it), i;
  float ar, ag, ab;
  ajustes_acento_marca(&ar, &ag, &ab);
  lg_titulo(i18n("Onde marcar o que você assiste"), a);
  for (i = 0; i < n; i++) {
    GfxRect r = it[i].r;
    int id = it[i].id;
    float f = focoAnim[id];
    Tinta p, s;
    const char *st = NULL, *cod = "", *url = "";
    int ligado = 0, aguarda = 0;
    if (id >= B_VOLTAR) continue;
    float grupo = lg_entrada_item(&r, id >= I_CH_CW ? 3 + id - I_CH_CW : i);
    if (id >= I_CH_CW) { lg_chip(r, id, f, a); lg_alvo(r, id); gfx_opacidade_grupo = grupo; continue; }
    if (id == I_TRAKT) {
      TraEstado e = cmTraEstado();
      ligado = cmTrakt();
      st = ligado ? "Ligado" : e == TRA_PEDINDO ? "Pedindo o código…" : e == TRA_AGUARDANDO ? "Esperando"
         : (e == TRA_ERRO || e == TRA_INVALIDO) ? (foco == id ? "Não deu certo. OK para tentar de novo." : "Não deu certo com esta.")
         : foco == id ? "Aperte OK para ligar" : "Desligado";
      if (!ligado && e == TRA_AGUARDANDO) { aguarda = 1; cod = cmTraCodigo(); url = cmTraUrl(); }
    } else if (id == I_SIMKL) {
      SmkEstado e = cmSmkEstado();
      ligado = cmSimkl();
      st = ligado ? "Ligado" : e == SMK_PEDINDO ? "Pedindo o código…" : e == SMK_AGUARDANDO ? "Esperando"
         : e == SMK_ERRO ? (foco == id ? "Não deu certo. OK para tentar de novo." : "Não deu certo com esta.")
         : foco == id ? "Aperte OK para ligar" : "Desligado";
      if (!ligado && e == SMK_AGUARDANDO) { aguarda = 1; cod = cmSmkCodigo(); url = cmSmkUrl(); }
    } else st = "Sempre ligado";
    r = lg_superficie(r, 28.0f, f, a, &p, &s);
    lg_bola(r.x + 30.0f, r.y + 30.0f, 64.0f, TK[id].letra, TK[id].icone, p, f, a);
    { float tw = aguarda ? r.w - 60.0f - fminf(160.0f, r.w * .38f) - 20.0f : r.w - 60.0f;
      float ty = r.y + 30.0f + 64.0f + 22.0f;
      lg_txt_em(TXT_G30B, i18n(TK[id].nome), r.x + 30.0f, ty, tw, p.r, p.g, p.b, a);
      if (aguarda) {   // mock Simkl card: code + small QR inside the card
        float q = fminf(160.0f, r.w * .38f), k = q / celb_qr_lado();
        txt_bloco(TXT_CAPTION, i18n("Entre pelo celular com o código:"), s.r, s.g, s.b, r.x + 30.0f, ty + 44.0f, tw, 28.0f, a, 2);
        char ce[32]; lg_codigo_espacado(cod, ce, sizeof ce);
        txt_tracking(TXT_ILHA_TITULO, ce, 248, 249, 252, r.x + 30.0f, ty + 116.0f, a, 5.0f);
        gfx_transformar(r.x + r.w - 30.0f - q, r.y + (r.h - q) * .5f, k, 0, 0);
        celb_qr_desenhar(url, r.x + r.w - 30.0f - q, r.y + (r.h - q) * .5f, a);
        gfx_sem_transformar();
      } else txt_bloco(TXT_CAPTION, i18n(TK[id].desc), s.r, s.g, s.b, r.x + 30.0f, ty + 44.0f, tw, 30.0f, a, 3);
    }
    { float sy = r.y + r.h - 30.0f - 26.0f;
      if (aguarda) lg_espera(r.x + 30.0f, sy - 2.0f, i18n(st), a);
      else if (ligado) {
        gfx_icone((GfxRect){ r.x + 30.0f, sy, 24.0f, 24.0f }, "aj_circle-check", ar, ag, ab, a);
        lg_txt_em(TXT_ILHA_NOME, i18n(st), r.x + 64.0f, sy - 4.0f, r.w - 94.0f, (int)(ar * 255), (int)(ag * 255), (int)(ab * 255), a);
      } else lg_txt_em(TXT_ILHA_NOME, i18n(st), r.x + 30.0f, sy - 4.0f, r.w - 60.0f, id == I_TV ? 150 : p.r, id == I_TV ? 156 : p.g, id == I_TV ? 168 : p.b, a); }
    lg_alvo(r, id);
    gfx_opacidade_grupo = grupo;
  }
  lg_kicker("Escolhemos por você · mude se quiser", lg_ox + MARGEM, lg_corpo_y() + lg_tracker_altura() + 46.0f - 4.0f, a);
}

// Mock 3D check (status, never focusable): accent disc with tick (or ring while working), title, detail, hairline.
static float lg_resumo_feito(float x, float y, float w, float h, const char *t, const char *d, int vai, int i, float a) {
  float ar, ag, ab;
  GfxRect r = {x, y, w, h};
  float grupo = lg_entrada_item(&r, i);
  y = r.y;
  CM_TESTE_LINHA(y);
  ajustes_acento(&ar, &ag, &ab);
  if (vai) plrui_anel(x + 18.0f, y + 16.0f + 18.0f, 36.0f, 0, SDL_GetTicks(), a);
  else {
    unsigned tinta = ajustes_tinta_preenchimento(18, 255);
    gfx_cor((GfxRect){ x, y + 16.0f, 36.0f, 36.0f }, .5f, ar, ag, ab, a);
    gfx_icone((GfxRect){ x + 8.0f, y + 24.0f, 20.0f, 20.0f }, "aj_check", GFX_RGB_NORMALIZADO(tinta), a);
  }
  lg_txt_em(TXT_ILHA_NOME, t, x + 54.0f, y + 12.0f, w - 54.0f, 243, 242, 239, a);
  lg_txt_em(TXT_ILHA_SUB, d, x + 54.0f, y + 46.0f, w - 54.0f, 150, 156, 168, a);
  if (i < 4) gfx_cor((GfxRect){ x, y + h - 1.0f, w, 1.0f }, 0, 1, 1, 1, 0.07f * a);
  gfx_opacidade_grupo = grupo;
  return h;
}

// The real Continue watching row the Home will open with (no invented titles).
static void lg_mini_home(float x, float y, float w, float a) {
  static CatItem cw[4];
  int n = cat_copiar_fileira("continue_watching", cw, 4, NULL), i;
  float h = w * 428.0f / 760.0f;
  GfxRect r = {x, y, w, h};
  float grupo = lg_entrada_item(&r, 1);
  y = r.y;
  CM_TESTE_MINI(((GfxRect){ r.x * gfx_escala_tela_txt(), r.y * gfx_escala_tela_txt(), r.w * gfx_escala_tela_txt(), r.h * gfx_escala_tela_txt() }));
  gfx_rect((GfxRect){ x - 20, y + 10, w + 40, h + 50 }, 0, GFX_SOMBRA, 1, 0, 0, .5f, 0, 0, 0, .5f * a);
  if (n <= 0) {
    t21_ilha(r, T21_R_SHEET, a);
    txt_bloco(TXT_V2_26, i18n("O que você começar a ver aparece aqui."), 186, 192, 204, x + 44, y + h * .5f - 20, w - 88, 34, a, 2);
  } else {
    const CatItem *c = &cw[0];
    GLuint t = tex_obter_larg(c->backdrop[0] ? c->backdrop : c->poster, w);
    char m[160];
    if (t) gfx_rect(r, t, GFX_CARD, 0, 0, 0, 24.0f / h, 0, 0, 0, a);
    else gfx_esqueleto(r, 24.0f / h, .14f, .15f, .17f, a);
    gfx_veu_base(r, 24.0f / h, .78f, .9f * a);
    gfx_veu_css(r, 2, 0, .75f, .6f * a);
    lg_txt_em(TXT_TITULO3, c->titulo, x + 44, y + h * .28f, w - 88, 248, 249, 252, a);
    if (c->temporada > 0 && c->restanteMin > 0)
      snprintf(m, sizeof m, i18n("Continuar T%d:E%d · faltam %d min"), c->temporada, c->episodio, c->restanteMin);
    else if (c->restanteMin > 0) snprintf(m, sizeof m, i18n("faltam %d min"), c->restanteMin);
    else snprintf(m, sizeof m, "%s", c->meta);
    lg_txt_em(TXT_ILHA_SUB, m, x + 44, y + h * .28f + 62, w - 88, 200, 205, 215, a);
    { float cw2 = fminf(150.0f * w / 760.0f, (w - 88 - 3 * 12) / 4.0f), ch = cw2 * 84.0f / 150.0f;   // mock 150x84 tiles
      for (i = 0; i < n; i++) {
        GfxRect q = { x + 44 + i * (cw2 + 12), y + h - 30 - ch, cw2, ch };
        GLuint qt = tex_obter_larg(cw[i].backdrop[0] ? cw[i].backdrop : cw[i].poster, cw2);
        if (qt) gfx_rect(q, qt, GFX_CARD, 0, 0, 0, 10.0f / ch, 0, 0, 0, a);
        else gfx_esqueleto(q, 10.0f / ch, .2f, .21f, .23f, a);
      } }
  }
  lg_txt_em(TXT_ILHA_SUB, i18n("Sua Home, já com o que você estava vendo."), x, y + h + 18, w, 130, 136, 148, a);
  gfx_opacidade_grupo = grupo;
}

static void lg_desenha_passo3(float a) {
  char t[200], d[200];
  static int vistos;
  static Uint32 contado;
  int tr = cmTrakt(), sk = cmSimkl(), na = addons_n(), nc = col_n(), i = 0;
  float x = lg_ox + MARGEM, y = lg_corpo_y(), w = lg_coluna;
  float h = fminf(LG_ANC(84.0f), (lg_rodape_topo() - T21_GAP_CARD - y) / 5.0f);
  if (!contado || SDL_GetTicks() - contado > 1000) {   // the import keeps landing: recount each second
    contado = SDL_GetTicks() | 1; vistos = 0;
    for (int k = 0; k < cat_n(); k++) vistos += cat_visto(cat_item(k)) != 0;
  }
  snprintf(t, sizeof t, i18n("Pronto, %s."), lg_nome_exibido());
  lg_titulo(t, a);
  // Mock 3D: five independent outcomes, each from live state.
  snprintf(t, sizeof t, i18n("%d add-ons ativos"), na);
  y += lg_resumo_feito(x, y, w, h, t, i18n(na ? "Na ordem em que chegaram. Mude em Ajustes › Fontes e addons."
                                           : "Nenhum ainda. Junte em Ajustes › Fontes e addons."), 0, i++, a);
  snprintf(t, sizeof t, i18n("Biblioteca: %d para ver, %d assistidos"), salvos_n(), vistos);
  y += lg_resumo_feito(x, y, w, h, t, i18n(tr && sk ? "Trakt e Simkl juntos, sem repetir título."
                                        : tr || sk ? "Dá para mudar em Ajustes › Contas."
                                        : "Você liga o Trakt ou o Simkl depois, em Ajustes › Contas."), 0, i++, a);
  if (nc > 0) snprintf(t, sizeof t, i18n("%d coleções viraram fileiras na Home"), nc);
  else snprintf(t, sizeof t, "%s", i18n("Nenhuma coleção na Home ainda"));
  y += lg_resumo_feito(x, y, w, h, t, i18n("Fixe, mova ou esconda segurando OK."), 0, i++, a);
  snprintf(d, sizeof d, "%s%s%s", ajustes_4k() ? "4K · " : "", ajustes_dolby_vision() ? "Dolby Vision · " : "",
           i18n(ajustes_dts_ac3() ? "DTS vira 5.1 compatível." : "Áudio no formato que a TV aceita."));
  y += lg_resumo_feito(x, y, w, h, i18n("Fonte automática ajustada a esta TV"), d, 0, i++, a);
  lg_resumo_feito(x, y, w, h, i18n("Pular abertura e créditos"),
               i18n(cmPularAbertura() ? "Ligado. As marcas chegam junto com cada título."
                                             : "Desligado. Ligue em Ajustes › Reprodução."), 0, i++, a);
  lg_mini_home(lg_dir_x(fminf(LG_ANC(760.0f), lg_lateral)), LG_ANC(210.0f), fminf(LG_ANC(760.0f), lg_lateral), a);   // mock: 760 real px at the right margin, top 210
}

static void lg_desenha_rodape(float a) {
  static const char *const DICA[PASSOS] = {
    "Leva uns 2 minutos · tudo pode mudar depois em Ajustes",
    "Back volta um passo, nada é perdido",
    "Simkl pode ser ligado depois em Ajustes › Contas",
    "O tour mostra o menu, a ilha do relógio e o botão de Fontes",
  };
  Item it[MAX_ITENS];
  int n = lg_montar(it), i;
  float fim = 0, dx = lg_ox + MARGEM + lg_largura;
  for (i = 0; i < n; i++) {
    int id = it[i].id, prim = id == B_PRINC;
    if (id < B_VOLTAR) continue;
    botao_pilula(it[i].r, rotulo_botao(id), botao_icone(id), focoAnim[id], prim, 0, a * (id == B_PULAR ? .72f + .28f * focoAnim[id] : 1));
    lg_alvo(it[i].r, id);
    if (id != B_PULAR) fim = fmaxf(fim, it[i].r.x + it[i].r.w);
    else dx = it[i].r.x - T21_GAP_BIG;   // the hint sits left of "Skip all"
  }
  { const char *d = i18n(DICA[passo]);
    float lw = dx - fim - T21_GAP_BIG, w = fminf(lg_txt_w(TXT_ILHA_SUB, d), lw);
    if (lw > 120.0f) lg_txt_em(TXT_ILHA_SUB, d, dx - w, lg_rodape_centro() - 13.0f, lw, 130, 136, 148, a); }
}
