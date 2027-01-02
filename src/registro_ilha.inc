// PAINEL DE REGISTRO — Fluxo 09 Lote C3 (S06-S11)
// Grade de 2 colunas da Tela (tabela + inspetor 404 px), barra segmentada de
// filtros, selo Ao vivo/Pausado, botoes D25/COMP-1 (modal21_botao), Folhas S09
// e S10 (B2 acima do painel), Pergunta S11 sem relogio duplicado, e B4
// plataforma sem "LG webOS" no Linux. Incluido por registro.c.

#define RG_TX       GFX_TOK_BYTES(NV_C_GLASS_FG)
#define RG_VERDE    GFX_TOK_RGB(NV_C_PRESSURE_OK)
#define RG_AMBAR    GFX_TOK_RGB(NV_C_PRESSURE_WARN)
#define RG_VERM     GFX_TOK_RGB(NV_C_PRESSURE_CRIT)
#define RG_CHIP_SOL GFX_TOK_RGB(NV_C_SOLID_CHIP)
#define RG_CART_SOL GFX_TOK_RGB(NV_C_SOLID_INFO)

// Geometria da grade de 2 colunas em 1920x1080.
#define RG_ML       120.0f
#define RG_MR        70.0f
#define RG_RIGHT    (NV_TELA_W - RG_MR)
#define RG_GAP      ((float)NV_SP_COLUMNS)
#define RI_W        404.0f
#define RG_SEM_INSP (RG_RIGHT - RG_ML - RG_GAP - RI_W < 760.0f)
#define RI_X        (RG_RIGHT - RI_W)
#define RP_X        RG_ML
#define RP_W        (RG_SEM_INSP ? (RG_RIGHT - RP_X) : (RI_X - RG_GAP - RP_X))
#define RP_Y        211.0f
#define RP_H        (NV_TELA_H - RP_Y - 65.0f)

#define RL_X        (RP_X + 20.0f)
#define RL_W        (RP_W - 40.0f)
#define RL_TOPO     (RP_Y + 51.0f)
#define RL_BASE     (RP_Y + RP_H - 20.0f)
#define RL_H        48.0f
#define RL_AREA_X   (RL_X + 132.0f)
#define RL_MSG_X    (RL_X + 242.0f)
#define RL_MSG_W    (RL_X + RL_W - 134.0f - RL_MSG_X)

static int rgVid(void) { return ajustes_vidro(); }
static TxtLinha rgT(TxtEstilo e, const char *s) { return txt_linha(e, s, RG_TX, 255); }
static inline TxtLinha rgTC(TxtEstilo e, const char *s, float w) { return txt_linha_corta(e, s, RG_TX, 255, w); }
static TxtLinha rgTT(TxtEstilo e, const char *s) {
  unsigned t = gfx_mat_foco_tinta();
  return txt_linha(e, s, GFX_TOK_BYTES(t), 255);
}
static void rgIcone(const char *n, float x, float y, float l, float al) {
  gfx_icone((GfxRect){ x, y, l, l }, n, GFX_TOK_RGB(NV_C_GLASS_FG), al);
}
static void rgIconeCor(const char *n, float x, float y, float l, float r, float g, float b, float al) {
  gfx_icone((GfxRect){ x, y, l, l }, n, r, g, b, al);
}
static void rgIconeT(const char *n, float x, float y, float l, float a) {
  unsigned t = gfx_mat_foco_tinta();
  gfx_icone((GfxRect){ x, y, l, l }, n, GFX_TOK_RGB(t), a);
}
static void rgMilhar(char *d, size_t tam, long n);
static void rgTamTexto(char *d, size_t tam, long bytes);
static char rgSep(void) { return idioma_ponto_decimal(ajustes_idioma()) ? '.' : ','; }
static void rgNum(char *d, size_t tam, double v, int casas) {
  char *p;
  snprintf(d, tam, "%.*f", casas, v);
  if ((p = strchr(d, '.')) != NULL) *p = rgSep();
}
static float rgCaps(TxtEstilo e, const char *s, float track, float x, float y, int r, int g, int b, float a) {
  char up[200];
  idioma_maiusc_em(ajustes_idioma(), up, sizeof up, i18n(s));
  return txt_tracking(e, up, r, g, b, x, y, a, track);
}
static float rgK2(const char *s, float x, float y) {
  return rgCaps(TXT_AJ_CAPS13, s, 1.82f, x, y, GFX_TOK_BYTES(NV_C_GLASS_FG), GFX_TOK_A(NV_C_GLASS_FG_45));
}

static void rgCorTok(GfxRect r, float raioPx, unsigned tok, float aMult) {
  float raio = r.h > 0.0f ? raioPx / r.h : 0.0f;
  if (raio > 0.5f) raio = 0.5f;
  gfx_cor(r, raio, GFX_TOK_RGB(tok), GFX_TOK_A(tok) * aMult);
}

static void rgTelaVeu(void) {
  unsigned veuTok = rgVid() ? NV_C_VEU_PERGUNTA_VIDRO : NV_C_VEU_TELA_SOLIDO;
  rgCorTok((GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, 0.0f, veuTok, 1.0f);
  if (rgVid()) gfx_vidro_cobrir();
}

static void rgFundoTela(int comBlur) {
  int vid = rgVid();
  if (vid) {
    GLuint blur = (comBlur && !gfx_efeitos_leves() && !gfx_efeitos_minimos()) ? gfx_modal_blur_obter() : 0;
    rgCorTok((GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, 0.0f, NV_C_VEU_TELA_VIDRO, 1.0f);
    if (blur) {
      int aroAnt = gfx_vidro_sem_aro;
      gfx_vidro_sem_aro = 1;
      GLuint ant = gfx_vidro_fonte_fixa(blur);
      gfx_material_tv((GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, 0.0f, GFX_MAT_MODAL, 1.0f);
      gfx_vidro_fonte_fixa(ant);
      gfx_vidro_sem_aro = aroAnt;
    } else {
      rgCorTok((GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, 0.0f, NV_C_GLASS_BG, comBlur ? 0.88f : 0.94f);
    }
    gfx_vidro_cobrir();
    return;
  }
  rgCorTok((GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, 0.0f, NV_C_GLASS_BG, 1.0f);
}

static void rgCard(GfxRect r, float raioPx, float a) {
  float raio = r.h > 0.0f ? raioPx / r.h : 0.0f;
  if (raio > 0.5f) raio = 0.5f;
  if (rgVid()) {
    gfx_cor(r, raio, GFX_TOK_RGB(NV_C_GLASS_ISLAND), 0.82f * a);
    gfx_luz_canto(r, raio, r.w * 0.22f, -r.h * 0.40f, r.h * 0.62f, 1.0f, 1.0f, 1.0f, 0.08f * a);
    gfx_anel(r, raio, 1.0f, GFX_TOK_RGB(NV_C_GLASS_HIGHLIGHT), GFX_TOK_A(NV_C_GLASS_HIGHLIGHT) * a);
  } else {
    gfx_cor(r, raio, GFX_TOK_RGB(NV_C_SOLID_INFO), a);
    gfx_anel(r, raio, 1.0f, GFX_TOK_RGB(NV_C_ISLAND_SOLID_STROKE), GFX_TOK_A(NV_C_ISLAND_SOLID_STROKE) * a);
  }
}

static void rgWell(GfxRect r, float raioPx, float a) {
  float raio = r.h > 0.0f ? raioPx / r.h : 0.0f;
  if (raio > 0.5f) raio = 0.5f;
  if (rgVid()) {
    gfx_cor(r, raio, GFX_TOK_RGB(NV_C_GLASS_BG), 0.78f * a);
    gfx_anel(r, raio, 1.0f, GFX_TOK_RGB(NV_C_GLASS_DIVIDER), GFX_TOK_A(NV_C_GLASS_DIVIDER) * a);
  } else {
    gfx_cor(r, raio, GFX_TOK_RGB(NV_C_PANEL), a);
    gfx_anel(r, raio, 1.0f, GFX_TOK_RGB(NV_C_ISLAND_SOLID_STROKE), GFX_TOK_A(NV_C_ISLAND_SOLID_STROKE) * a);
  }
}

static void rgFolhaCard(GfxRect r, float raioPx, float a) {
  int vid = rgVid();
  int usarBlur = vid && !gfx_efeitos_leves() && !gfx_efeitos_minimos();
  float raio = r.h > 0.0f ? raioPx / r.h : 0.0f;
  if (raio > 0.5f) raio = 0.5f;
  gfx_sombra_sob((GfxRect){ r.x - 16.0f, r.y - 4.0f, r.w + 32.0f, r.h + 30.0f },
                 1.0f, 0.0f, 0.5f, 0.0f, 0.0f, 0.0f, 0.42f * a, r, raioPx, a);
  if (usarBlur) {
    GLuint blur = gfx_modal_blur_obter();
    GLuint ant = gfx_vidro_fonte_fixa(blur);
    gfx_material_tv(r, raio, GFX_MAT_MODAL, a);
    gfx_vidro_fonte_fixa(ant);
  } else if (vid) {
    gfx_cor(r, raio, GFX_TOK_RGB(NV_C_GLASS_MODAL), GFX_TOK_A(NV_C_GLASS_MODAL) * a);
    if (ajustes_vidro_contorno() && !gfx_vidro_sem_aro)
      gfx_anel(r, raio, 1.0f, GFX_TOK_RGB(NV_C_GLASS_HIGHLIGHT), GFX_TOK_A(NV_C_GLASS_HIGHLIGHT) * a);
  } else {
    gfx_material_tv(r, raio, GFX_MAT_MODAL, a);
  }
}

// Mantidos para compatibilidade com registro_envio.inc (fora do escopo de edicao de C3).
static void rgNeutro(GfxRect r, float raioPx, float vidA, float sr, float sg, float sb, float a) {
  float raio = r.h > 0.0f ? raioPx / r.h : 0.0f;
  if (raio > 0.5f) raio = 0.5f;
  if (rgVid()) gfx_cor(r, raio, 1.0f, 1.0f, 1.0f, vidA * a);
  else gfx_cor(r, raio, sr, sg, sb, a);
}
static void rgFocoLinha(GfxRect r, float raioPx) {
  float raio = r.h > 0.0f ? raioPx / r.h : 0.0f;
  if (gfx_foco_placa(r, raio, 1, 1)) return;
  if (rgVid()) rgCorTok(r, raioPx, NV_C_GLASS_ROW_FOCUS, 1.0f);
  else {
    gfx_rect((GfxRect){ r.x - 10, r.y + 2, r.w + 20, r.h + 26 }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, 0, 0, 0, 0.30f);
    gfx_cor(r, raio, NV_COR_FOCO_RGB, 1);
  }
}
static void rgPilulaAcento(GfxRect r, float raioPx, float a) {
  (void)raioPx;
  gfx_material_tv(r, 0.5f, GFX_MAT_FOCO, a);
}
static void rgRespira(float x, float yc, float r, float g, float b) {
  float p = modal21_pulso(SDL_GetTicks(), ajustes_animacoes_reduzidas());
  gfx_cor((GfxRect){ x - 6, yc - 11, 22, 22 }, 0.5f, r, g, b, 0.22f * p);
  gfx_cor((GfxRect){ x, yc - 5, 10, 10 }, 0.5f, r, g, b, p);
}
static void rgPonto(float x, float yc, float d, float r, float g, float b) {
  gfx_cor((GfxRect){ x, yc - d * 0.5f, d, d }, 0.5f, r, g, b, 1.0f);
}

static float rgStat(const char *k, const char *v, float x, float y, float w) {
  TxtLinha lk = txt_linha_bruta(TXT_PAPEL_BODY, k, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
  TxtLinha lv = txt_linha_corta_bruta(TXT_PAPEL_BODY, v, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, w - lk.w - 24);
  gfx_cor((GfxRect){ x, y, w, 1 }, 0, GFX_TOK_RGB(NV_C_GLASS_DIVIDER), GFX_TOK_A(NV_C_GLASS_DIVIDER));
  txt_desenhar_alpha(lk, x, y + 12, GFX_TOK_A(NV_C_GLASS_FG_45));
  txt_desenhar_alpha(lv, x + w - lv.w, y + 12, GFX_TOK_A(NV_C_GLASS_FG_88));
  return 1 + 11 + 21.0f + 11;
}
static float rgBloco(TxtEstilo e, const char *s, float x, float y, float w, float lh, float al, int maxL) {
  return txt_bloco(e, s, RG_TX, x, y, w, lh, al, maxL);
}

// Relogio + avatar compacto do cabecalho (21:33 [A]).
static void rgRelogioAvatar(float xDir, float yc, float a) {
  static const unsigned COR_PERFIL[6] = {
    NV_C_PROFILE_1, NV_C_PROFILE_2, NV_C_PROFILE_3,
    NV_C_PROFILE_4, NV_C_PROFILE_5, NV_C_PROFILE_6
  };
  char horaTxt[16] = "", ini[8] = "A";
  const ContaPerfil *pf = perfis_item_ativo();
  unsigned avCor = NV_C_PROFILE_1;
  if (pf) {
    avCor = COR_PERFIL[((pf->indice > 0 ? pf->indice - 1 : 0)) % 6];
    if (pf->nome[0]) {
      unsigned char ch = (unsigned char)pf->nome[0];
      if (ch >= 'a' && ch <= 'z') ch = (unsigned char)(ch - 'a' + 'A');
      if (ch < 0x80) { ini[0] = (char)ch; ini[1] = 0; }
    }
  }
#ifdef REGISTRO_TESTE
  if (regTesteRelogio[0]) snprintf(horaTxt, sizeof horaTxt, "%s", regTesteRelogio);
  if (regTesteInicial[0]) snprintf(ini, sizeof ini, "%s", regTesteInicial);
#endif
  if (!horaTxt[0]) {
    time_t tt = time(NULL);
    struct tm tmv;
    localtime_r(&tt, &tmv);
    snprintf(horaTxt, sizeof horaTxt, "%02d:%02d", tmv.tm_hour, tmv.tm_min);
  }
  {
    float d = 36.0f;
    float ax = xDir - d;
    float ay = yc - d * 0.5f;
    TxtLinha hl = txt_linha_bruta(TXT_PAPEL_BODY_L, horaTxt, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    TxtLinha il = txt_linha_bruta(TXT_PAPEL_CAPTION_STRONG, ini, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255);
    gfx_rect((GfxRect){ ax, ay, d, d }, 0, GFX_DISCO, 0, 0, 0, 0, GFX_TOK_RGB(avCor), a);
    txt_desenhar_alpha(il, ax + (d - il.w) * 0.5f, ay + (d - il.h) * 0.5f - 0.5f, a);
    txt_desenhar_alpha(hl, ax - 14.0f - hl.w, yc - hl.h * 0.5f, GFX_TOK_A(NV_C_GLASS_FG_88) * a);
  }
}

// --- O SEGMENTADO DAS AREAS --------------------------------------------------
static const char *const AREA_NOME[RG_N] = { "Tudo", "Player", "Rede", "Erros", "Sistema" };
static float rgSeg(int comNumeros, int mostrarFoco, float x, float yc) {
  int maxA = maxAreasVis();
  TxtLinha t[RG_N], q[RG_N];
  float w = 10.0f, h = 52.0f, ih = 42.0f, x0 = x;
  int i;
  for (i = 0; i < maxA; i++) {
    char num[16];
    int focoSeg = mostrarFoco && i == area && zona == RG_ZONA_FILTROS;
    t[i] = focoSeg ? rgTT(TXT_PAPEL_BODY_L_STRONG, AREA_NOME[i])
                   : txt_linha(i == area ? TXT_PAPEL_BODY_L_STRONG : TXT_PAPEL_BODY_L,
                               AREA_NOME[i], GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    snprintf(num, sizeof num, "%d", cont[i]);
    q[i] = focoSeg ? rgTT(TXT_PAPEL_CAPTION, num)
                   : txt_linha_bruta(TXT_PAPEL_CAPTION, num, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    int mostraCont = comNumeros && i == RG_TUDO;
    w += t[i].w + 36.0f + (mostraCont ? 8.0f + q[i].w : 0.0f) + 4.0f;
  }
  w -= 4.0f;
#ifdef NV_TOUCH_UI
  float limite = w;
  if (telefoneui_ativo()) {
    float selx = 5.0f, selw;
    limite = fmaxf(120, fminf(w, RP_X + RP_W - x));
    for (i = 0; i < area; i++) {
      int mc = comNumeros && i == RG_TUDO;
      selx += t[i].w + 40.0f + (mc ? 8.0f + q[i].w : 0.0f);
    }
    { int mc = comNumeros && area == RG_TUDO;
      selw = t[area].w + 36.0f + (mc ? 8.0f + q[area].w : 0.0f); }
    if (!toqueAreas.livre) {
      if (selx < toqueAreasOffset) toqueAreasOffset = selx - 5;
      if (selx + selw > toqueAreasOffset + limite - 5) toqueAreasOffset = selx + selw - limite + 5;
    }
    toqueAreasOffset = fmaxf(0, fminf(toqueAreasOffset, fmaxf(0, w - limite)));
    toquerol_vincular(&toqueAreas, (GfxRect){x, yc - h * .5f, limite, h}, gfx_escala(), 0, w - limite, 0, &toqueAreasOffset);
    ponteiro_rolagem(toqueRegistroRolar);
    gfx_recorte(x, yc - h * .5f, limite, h);
    x -= toqueAreasOffset;
  }
#endif
  rgCorTok((GfxRect){ x, yc - h * 0.5f, w, h }, h * 0.5f, rgVid() ? NV_C_GLASS_SEG : NV_C_SOLID_SEG, 1.0f);
  x += 5.0f;
  for (i = 0; i < maxA; i++) {
    int ac = mostrarFoco && i == area && zona == RG_ZONA_FILTROS;
    int mostraCont = comNumeros && i == RG_TUDO;
    float iw = t[i].w + 36.0f + (mostraCont ? 8.0f + q[i].w : 0.0f);
    float al = (i == area || ac) ? 1.0f : 0.58f;
    if (mostrarFoco) {
#ifdef NV_TOUCH_UI
      if (telefoneui_ativo()) {
        float esquerda = fmaxf(x, x0), direita = fminf(x + iw, x0 + limite);
        if (direita > esquerda) ponteiro_alvo(esquerda, yc - ih * .5f, direita - esquerda, ih, NULL, rgPontAreaAtivar, i, 0);
      } else
#endif
        ponteiro_alvo(x, yc - ih * 0.5f, iw, ih, NULL, rgPontAreaAtivar, i, 0);
    }
    if (ac) {
      rgPilulaAcento((GfxRect){ x, yc - ih * 0.5f, iw, ih }, ih * 0.5f, 1.0f);
    } else if (i == area) {
      rgCorTok((GfxRect){ x, yc - ih * 0.5f, iw, ih }, ih * 0.5f, rgVid() ? NV_C_GLASS_SEG_ON : NV_C_SOLID_SEG_ON, 1.0f);
    }
    txt_desenhar_alpha(t[i], x + 18.0f, yc - t[i].h * 0.5f, al);
    if (mostraCont)
      txt_desenhar_alpha(q[i], x + 18.0f + t[i].w + 8.0f, yc - q[i].h * 0.5f + 1.0f, ac ? 0.85f : 0.50f);
    x += iw + 4.0f;
  }
#ifdef NV_TOUCH_UI
  if (telefoneui_ativo()) { gfx_sem_recorte(); return limite; }
#endif
  return x - x0;
}

// --- UMA LINHA DO LOG ----------------------------------------------------------
typedef struct { int r, g, b; float a; } RgCor;
static RgCor rgCorMsg(const RegLinha *L, int ctx, int focada) {
  if (L->sev == 2) return (RgCor){ GFX_TOK_BYTES(NV_C_PRESSURE_CRIT), focada ? 1.0f : 0.94f };
  if (focada) return (RgCor){ GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 1.0f };
  return (RgCor){ RG_TX, ctx ? 0.48f : L->fps ? 0.56f : 0.86f };
}
static RgCor rgCorArea(const RegLinha *L, int ctx, int focada) {
  if (L->sev == 2 && !ctx) return (RgCor){ GFX_TOK_BYTES(NV_C_PRESSURE_CRIT), 0.90f };
  if (L->sev == 1 && !ctx) return (RgCor){ GFX_TOK_BYTES(NV_C_PRESSURE_WARN), 0.95f };
  return (RgCor){ RG_TX, focada ? 0.88f : ctx ? 0.36f : 0.64f };
}
static float rgEspaco(TxtEstilo e) {
  return (float)(txt_largura(e, "a a") - txt_largura(e, "aa"));
}
static float rgPedaco(TxtEstilo e, const char *s, RgCor c, float x, float y, float al, float maxW) {
  TxtLinha t;
  char b[REG_COL];
  size_t n = strlen(s), ini = 0, fim = n;
  float antes, depois;
  if (!n) return 0;
  while (ini < n && s[ini] == ' ') ini++;
  while (fim > ini && s[fim - 1] == ' ') fim--;
  antes = (float)ini * rgEspaco(e);
  depois = (float)(n - fim) * rgEspaco(e);
  if (fim == ini) return antes + depois;
  snprintf(b, sizeof b, "%.*s", (int)(fim - ini), s + ini);
  if (maxW > 0 && e >= TXT_MONO18 && e <= TXT_MONO19 && txt_largura(e, b) > maxW - antes) {
    float cw = (float)txt_largura(e, "0000000000") / 10.0f;
    int cabe = (int)((maxW - antes) / (cw > 1 ? cw : 1)) - 1, k = 0;
    char *p = b;
    if (cabe < 1) cabe = 1;
    while (*p && k < cabe) { p++; while (((unsigned char)*p & 0xC0) == 0x80) p++; k++; }
    snprintf(p, sizeof b - (size_t)(p - b), "\xe2\x80\xa6");
    maxW = 0;
  }
  t = maxW > 0 ? txt_linha_corta_bruta(e, b, c.r, c.g, c.b, 255, maxW - antes)
               : txt_linha_bruta(e, b, c.r, c.g, c.b, 255);
  txt_desenhar_alpha(t, x + antes, y, c.a * al);
  return antes + (float)t.w + depois;
}

typedef struct { float fps, pior, telaMb, rss; int janks, tela, ok; } RgFps;
static RgFps rgFpsDe(const char *s) {
  RgFps f;
  const char *p;
  memset(&f, 0, sizeof f);
  if (sscanf(s, "FPS=%f pior=%fms janks=%d", &f.fps, &f.pior, &f.janks) == 3) f.ok = 1;
  if ((p = strstr(s, " tela=")) != NULL) sscanf(p, " tela=%d/%fMB", &f.tela, &f.telaMb);
  if ((p = strstr(s, "rss=")) != NULL) sscanf(p, "rss=%fMB", &f.rss);
  return f;
}
static float rgLinhaFpsE(const RegLinha *L, float x, float y, float al, TxtEstilo en, TxtEstilo eb, float esp, float maxW) {
  RgFps f = rgFpsDe(L->t);
  RgCor n = { RG_TX, 0.56f }, b = { RG_TX, 0.88f }, dt = { RG_TX, 0.24f };
  RgCor lento = { GFX_TOK_BYTES(NV_C_PRESSURE_WARN), 1.0f };
  struct { TxtEstilo e; char s[48]; RgCor c; float antes, depois; } pc[24];
  int np = 0, i;
  float x0 = x;
  char v[32];
  if (!f.ok) return rgPedaco(en, L->t, n, x, y, al, maxW);
#define PC(E, S, C) { pc[np].e = E; snprintf(pc[np].s, 48, "%s", S); pc[np].c = C; pc[np].antes = pc[np].depois = 0; np++; }
#define DT() { PC(en, "·", dt); pc[np - 1].antes = esp; pc[np - 1].depois = esp; }
  rgNum(v, sizeof v, f.fps, 1); PC(eb, v, f.fps < 45.0f ? lento : b); PC(en, " fps", n);
  DT();
  PC(en, i18n("pior"), n); PC(en, " ", n); rgNum(v, sizeof v, f.pior, 1); PC(eb, v, b); PC(en, " ms", n);
  DT();
  snprintf(v, sizeof v, "%d", f.janks); PC(eb, v, b); PC(en, " janks", n);
  DT();
  PC(en, i18n("texturas na tela"), n); PC(en, " ", n); snprintf(v, sizeof v, "%d", f.tela); PC(eb, v, b);
  PC(en, " · ", n); snprintf(v, sizeof v, "%.0f", f.telaMb); PC(eb, v, b); PC(en, " MB", n);
  DT();
  PC(en, i18n("memória"), n); PC(en, " ", n); snprintf(v, sizeof v, "%.0f", f.rss); PC(eb, v, b); PC(en, " MB", n);
#undef PC
#undef DT
  for (i = 0; i < np; i++) {
    float resta = maxW - (x - x0) - pc[i].antes, ww;
    if (resta < 12) break;
    ww = (float)txt_largura(pc[i].e, pc[i].s);
    x += pc[i].antes;
    if (ww > resta) { rgPedaco(pc[i].e, pc[i].s, pc[i].c, x, y, al, resta); break; }
    x += rgPedaco(pc[i].e, pc[i].s, pc[i].c, x, y, al, 0) + pc[i].depois;
  }
  return x - x0;
}
static float rgLinhaFps(const RegLinha *L, float x, float y, float al) {
  return rgLinhaFpsE(L, x, y, al, TXT_MONO16, TXT_PAPEL_BODY_L, 8.0f, RL_MSG_W);
}
static void rgMensagem(TxtEstilo e, const char *s, RgCor c, float x, float y, float al, float maxW) {
  char buf[REG_COL];
  const char *p = s;
  RgCor apag = { RG_TX, 0.36f };
  float x0 = x;
  while (*p) {
    const char *u = strstr(p, "/\xe2\x80\xa6");
    size_t n = u ? (size_t)(u - p) : strlen(p);
    float resta = maxW - (x - x0);
    if (resta < 20) break;
    if (n) {
      if (n >= sizeof buf) n = sizeof buf - 1;
      memcpy(buf, p, n); buf[n] = 0;
      x += rgPedaco(e, buf, c, x, y, al, resta);
      if (!u) break;
      if (txt_largura(e, buf) > resta) break;
    }
    if (!u) break;
    x += rgPedaco(e, "/\xe2\x80\xa6", apag, x, y, al, 0);
    p = u + 4;
  }
}

static void rgDesenhaBadgeNivel(int sev, float xDir, float yc, float al) {
  if (!sev) return;
  unsigned tok = sev == 2 ? NV_C_PRESSURE_CRIT : NV_C_PRESSURE_WARN;
  const char *rot = sev == 2 ? "Erro" : "Aviso";
  const char *ic = sev == 2 ? "aj_circle-alert" : "aj_triangle-alert";
  TxtLinha l = txt_linha(TXT_PAPEL_CAPTION_STRONG, rot, GFX_TOK_BYTES(tok), 255);
  float bh = 28.0f;
  float bw = 10.0f + 16.0f + 6.0f + l.w + 12.0f;
  GfxRect br = { xDir - bw, yc - bh * 0.5f, bw, bh };
  gfx_cor(br, 0.5f, GFX_TOK_RGB(tok), 0.16f * al);
  gfx_anel(br, 0.5f, 1.0f, GFX_TOK_RGB(tok), 0.34f * al);
  rgIconeCor(ic, br.x + 10.0f, yc - 8.0f, 16.0f, GFX_TOK_RGB(tok), al);
  txt_desenhar_alpha(l, br.x + 10.0f + 16.0f + 6.0f, yc - l.h * 0.5f, al);
}

static float rgDesenhaLinha(int k, float y, float al, int selecionada, int mostrarFoco) {
  const RegLinha *L = &lin[vis[k]];
  int ctx = visCtx[k];
  float yc = y + RL_H * 0.5f;
  RgCor cm = rgCorMsg(L, ctx, selecionada);
  const char *modTxt = L->area[0] ? L->area : "app";

  if (selecionada) {
    float ar, ag, ab;
    ajustes_acento(&ar, &ag, &ab);
    rgCorTok((GfxRect){ RL_X + 4.0f, y + 3.0f, RL_W - 8.0f, RL_H - 6.0f },
             (float)NV_R_COMPACT, rgVid() ? NV_C_GLASS_ROW_FOCUS : NV_C_SOLID_ROW_FOCUS, 1.0f);
    if (mostrarFoco && zona == RG_ZONA_LISTA)
      gfx_cor((GfxRect){ RL_X + 12.0f, yc - 11.0f, 3.0f, 22.0f }, 1.5f / 22.0f, ar, ag, ab, 1.0f);
    else
      gfx_cor((GfxRect){ RL_X + 12.0f, yc - 11.0f, 3.0f, 22.0f }, 1.5f / 22.0f, GFX_TOK_RGB(NV_C_GLASS_FG), 0.85f);
  }

  // Coluna HORA
  { TxtLinha th = txt_linha_bruta(TXT_MONO15, L->hora, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    txt_desenhar_alpha(th, RL_X + 26.0f, yc - th.h * 0.5f, (selecionada ? 0.88f : 0.56f) * al); }

  // Coluna MODULO (chip)
  { TxtLinha tm = txt_linha_corta_bruta(TXT_MONO15, modTxt, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 86.0f);
    float cw = tm.w + 20.0f;
    float ch = 26.0f;
    rgCorTok((GfxRect){ RL_AREA_X, yc - ch * 0.5f, cw, ch }, (float)NV_R_BADGE,
             rgVid() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, al);
    txt_desenhar_alpha(tm, RL_AREA_X + 10.0f, yc - tm.h * 0.5f, (selecionada ? 0.92f : 0.78f) * al); }

  // Coluna EVENTO
  { TxtEstilo me = selecionada ? TXT_PAPEL_BODY_L_STRONG : TXT_PAPEL_BODY;
    float maxW = L->sev ? (RL_MSG_W - 24.0f) : (RL_X + RL_W - 24.0f - RL_MSG_X);
    if (L->fps && L->sev != 2) {
      rgLinhaFps(L, RL_MSG_X, yc - 11.0f, al);
    } else {
      TxtLinha te = txt_linha_corta_bruta(me, L->t + L->msg, cm.r, cm.g, cm.b, 255, maxW);
      txt_desenhar_alpha(te, RL_MSG_X, yc - te.h * 0.5f, cm.a * al);
    } }

  // Coluna NIVEL (badge direita)
  if (L->sev && !ctx) rgDesenhaBadgeNivel(L->sev, RL_X + RL_W - 22.0f, yc, al);

  return RL_H;
}

// --- A LISTA -------------------------------------------------------------------
static void desenhaLista(int mostrarFoco) {
  int cabem = (int)((RL_BASE - RL_TOPO) / RL_H), k;
  if (cabem < 1) cabem = 1;
#ifdef NV_TOUCH_UI
  float total = nVis * RL_H;
  if (!toqueRegistro.livre) {
    if (foco >= 0) {
      int ini = foco - cabem / 2;
      if (ini > nVis - cabem) ini = nVis - cabem;
      if (ini < 0) ini = 0;
      toqueRegistroOffset = fmaxf(0.0f, ini * RL_H);
    } else toqueRegistroOffset = fmaxf(0.0f, total - (RL_BASE - RL_TOPO));
  }
  toquerol_vincular(&toqueRegistro, (GfxRect){RL_X, RL_TOPO, RL_W, RL_BASE - RL_TOPO}, gfx_escala(),
                   0.0f, fmaxf(0.0f, total - (RL_BASE - RL_TOPO)), 1, &toqueRegistroOffset);
  ponteiro_rolagem(toqueRegistroRolar);
#endif
  gfx_recorte(RL_X, RL_TOPO, RL_W, RL_BASE - RL_TOPO);
#ifdef NV_TOUCH_UI
  if (toqueRegistro.livre) {
    int ini = (int)(toqueRegistroOffset / RL_H);
    float y = RL_TOPO - (toqueRegistroOffset - ini * RL_H);
    if (ini < 0) ini = 0;
    for (k = ini; k < nVis && y < RL_BASE; k++) {
      rgDesenhaLinha(k, y, 1.0f, k == foco, mostrarFoco);
      if (mostrarFoco) ponteiro_alvo_faixa(RL_X, y, RL_W, RL_H, RL_TOPO, RL_BASE, NULL, rgPontLinhaAtivar, k, 0);
      y += RL_H;
    }
  } else
#endif
  {
    int ini = 0;
    float y = RL_TOPO + 10.0f;
    if (nVis > cabem) {
      if (foco >= 0) {
        ini = foco - cabem / 2;
        if (ini > nVis - cabem) ini = nVis - cabem;
        if (ini < 0) ini = 0;
      } else {
        ini = nVis - cabem;
      }
    }
    for (k = ini; k < nVis && y + RL_H <= RL_BASE + 2.0f; k++) {
      rgDesenhaLinha(k, y, 1.0f, k == foco, mostrarFoco);
      if (mostrarFoco) ponteiro_alvo_faixa(RL_X, y, RL_W, RL_H, RL_TOPO, RL_BASE, NULL, rgPontLinhaAtivar, k, 0);
      y += RL_H;
    }
  }
  gfx_sem_recorte();
}

// --- AS ETAPAS (Sistema, .tpk 4/5) -------------------------------------------------
typedef struct { char k; char tx[200]; char tm[40]; float t0, t1; int ant, crua; } RgEtapa;
static RgEtapa etapas[48];
static int nEtapas, nEtapasLinhas, nEtapasHost;
static void montaEtapas(void) {
  int i, j;
  nEtapas = 0; nEtapasLinhas = 0; nEtapasHost = 0;
  for (i = 0; i < nLin && nEtapas < 48; i++) {
    const RegLinha *L = &lin[i];
    int ant = !strcmp(L->area, "etapa-anterior");
    const char *m = L->t + L->msg, *at;
    char verbo[16] = "", nome[64] = "", resto[100] = "";
    int nativo;
    float t = -1;
    if (!ant && strcmp(L->area, "etapa")) continue;
    nEtapasLinhas++;
    nativo = !strncmp(m, "native ", 7);
    if (!nativo) nEtapasHost++;
    if (!strncmp(m, "host ", 5)) m += 5; else if (nativo) m += 7;
    sscanf(m, "%15s %63s", verbo, nome);
    { const char *r = strstr(m, nome);
      if (r && nome[0]) { r += strlen(nome); while (*r == ' ') r++; snprintf(resto, sizeof resto, "%s", r); } }
    if ((at = strrchr(resto, '@')) != NULL) { t = (float)atof(at + 1); while (at > resto && at[-1] == ' ') at--; resto[at - resto] = 0; }
    if (!strcmp(verbo, "begin")) {
      RgEtapa *e = &etapas[nEtapas++];
      memset(e, 0, sizeof *e);
      e->k = 'a'; e->ant = ant; e->t0 = t; e->t1 = -1;
      snprintf(e->tx, sizeof e->tx, "%s", nome);
      continue;
    }
    if (!strcmp(verbo, "ok") || !strcmp(verbo, "fail")) {
      for (j = nEtapas - 1; j >= 0; j--)
        if (etapas[j].k == 'a' && etapas[j].ant == ant && !strcmp(etapas[j].tx, nome)) break;
      if (j < 0 && nativo) {
        RgEtapa *e = &etapas[nEtapas++];
        memset(e, 0, sizeof *e);
        e->k = 'N'; e->ant = ant; e->t0 = -1; e->t1 = -1;
        snprintf(e->tx, sizeof e->tx, "%s%s%s", nome, resto[0] ? " · " : "", resto);
        continue;
      }
      if (j < 0) {
        j = nEtapas++;
        memset(&etapas[j], 0, sizeof etapas[j]);
        etapas[j].ant = ant; etapas[j].t0 = -1;
        snprintf(etapas[j].tx, sizeof etapas[j].tx, "%s", nome);
      }
      etapas[j].k = verbo[0] == 'o' ? 'o' : 'f';
      etapas[j].t1 = t;
      if (resto[0]) {
        size_t n = strlen(etapas[j].tx);
        long num;
        char fimTxt[64], mBuf[32];
        if (sscanf(resto, "%ld %63[^\n]", &num, fimTxt) == 2 && num >= 1000) {
          rgMilhar(mBuf, sizeof mBuf, num);
          snprintf(etapas[j].tx + n, sizeof etapas[j].tx - n, " · %s %s", mBuf, fimTxt);
        } else snprintf(etapas[j].tx + n, sizeof etapas[j].tx - n, " · %s", resto);
      }
      continue;
    }
    { RgEtapa *e = &etapas[nEtapas++];
      memset(e, 0, sizeof *e);
      e->ant = ant; e->t0 = t; e->t1 = -1;
      e->k = nativo ? 'N' : 'n';
      snprintf(e->tx, sizeof e->tx, "%s%s%s", nome, resto[0] ? " " : "", resto);
      if (!strcmp(nome, "app") && strstr(resto, "ended")) e->k = 'x'; }
  }
  for (i = 0; i < nEtapas; i++) {
    RgEtapa *e = &etapas[i];
    char a[16], b[16];
    if (e->k == 'N') { snprintf(e->tm, sizeof e->tm, "%s", i18n("nativo")); continue; }
    rgNum(a, sizeof a, e->t0 < 0 ? 0 : e->t0, 2);
    if (e->k == 'a') {
      snprintf(e->tm, sizeof e->tm, "%s → ? s", a);
      { size_t n = strlen(e->tx); snprintf(e->tx + n, sizeof e->tx - n, " · %s", i18n("sem fim")); }
    } else if (e->k == 'o' || e->k == 'f') {
      rgNum(b, sizeof b, e->t1 < 0 ? 0 : e->t1, 2);
      if (e->t0 >= 0 && e->t1 >= 0) snprintf(e->tm, sizeof e->tm, "%s → %s s", a, b);
      else if (e->t1 >= 0) snprintf(e->tm, sizeof e->tm, "%s s", b);
      else e->tm[0] = 0;
    } else if (e->t0 >= 0) snprintf(e->tm, sizeof e->tm, "%s s", a);
    else e->tm[0] = 0;
  }
}
static int etapasN(void) {
  int id = ajustes_idioma();
  if (!etapasValidas || etapasIdioma != id) {
    int i, n = 0;
    montaEtapas();
#ifdef REGISTRO_TESTE
    regTesteEtapasBuilds++;
#endif
    for (i = 0; i < nEtapas; i++) if (!etapas[i].ant) n++;
    etapasAtualN = n;
    etapasIdioma = id;
    etapasValidas = 1;
  }
  return etapasAtualN;
}
static void rgEtapa(const RgEtapa *e, float x, float y, float w, int focada, int conector) {
  float cx = x + 18, yc = y + 26;
  RgCor ct = { RG_TX, (e->k == 'n' || e->k == 'N') ? 0.62f : 0.9f }, cm = { RG_TX, 0.45f };
  if (focada) rgFocoLinha((GfxRect){ x, y, w, 52 }, 18);
  if (conector) gfx_cor((GfxRect){ x + 31, y - 12, 2, 16 }, 0.5f, 1, 1, 1, 0.10f);
  if (e->k == 'o') {
    gfx_cor((GfxRect){ cx, yc - 14, 28, 28 }, 0.5f, RG_VERDE, 0.20f);
    rgIconeCor("aj_check", cx + 6.5f, yc - 7.5f, 15, RG_VERDE, 1);
  } else if (e->k == 'N') {
    rgNeutro((GfxRect){ cx, yc - 14, 28, 28 }, 14, 0.06f, RG_CHIP_SOL, 1);
    rgIcone("aj_cpu", cx + 6.5f, yc - 7.5f, 15, 0.55f);
  } else if (e->k == 'x') {
    rgNeutro((GfxRect){ cx, yc - 14, 28, 28 }, 14, 0.06f, RG_CHIP_SOL, 1);
    rgIcone("aj_log-out", cx + 7, yc - 7, 14, 0.6f);
  } else {
    rgNeutro((GfxRect){ cx, yc - 14, 28, 28 }, 14, 0.06f, RG_CHIP_SOL, 1);
    if (e->k == 'a') rgPonto(cx + 10.5f, yc, 7, RG_AMBAR);
    else if (e->k == 'f') rgPonto(cx + 10.5f, yc, 7, RG_VERM);
    else gfx_cor((GfxRect){ cx + 10.5f, yc - 3.5f, 7, 7 }, 0.5f, 1, 1, 1, 0.4f);
  }
  { TxtLinha tm = txt_linha_bruta(TXT_MONO15, e->tm, RG_TX, 255);
    float tmw = (float)tm.w;
    txt_desenhar_alpha(tm, x + w - 18 - tmw, yc - tm.h * 0.5f, cm.a);
    rgPedaco(TXT_MONO18, e->tx, ct, cx + 44, yc - 11.5f, 1, w - 18 - tmw - 16 - (cx + 44 - x)); }
}
static void desenhaEtapas(int mostrarFoco) {
  float colW = (RP_W - 72 - 28), lw = colW * 1.25f / 2.25f, rw = colW - lw;
  float lx = RP_X + 36, rx = lx + lw + 28, y;
  int i, k = 0, ultimoOk = -1, temAnt = 0, parouAnt = -1, fimAnt = -1;
  char s[120], n1[16];
#ifdef NV_TOUCH_UI
  int nAtual = 0, nAnterior = 0;
  float dy;
  for (int j = 0; j < nEtapas; j++) if (etapas[j].ant) nAnterior++; else nAtual++;
  if (!toqueEtapas.livre) toqueEtapasOffset = 0.0f;
  toquerol_vincular(&toqueEtapas, (GfxRect){RP_X, RL_TOPO, RP_W, RL_BASE - RL_TOPO}, gfx_escala(),
                   0.0f, fmaxf(nAtual * 62.0f + 44.0f, nAnterior * 62.0f + 304.0f) - (RL_BASE - RL_TOPO), 1, &toqueEtapasOffset);
  ponteiro_rolagem(toqueRegistroRolar);
  dy = toqueEtapas.livre ? toqueEtapasOffset : 0.0f;
  gfx_recorte(RP_X, RL_TOPO, RP_W, RL_BASE - RL_TOPO);
#else
  float dy = 0.0f;
#endif
  for (i = 0; i < nEtapas; i++) {
    if (etapas[i].ant) { temAnt = 1; if (etapas[i].k == 'a') parouAnt = i; if (etapas[i].k == 'x') fimAnt = i; }
    else if (etapas[i].k == 'o') ultimoOk = i;
  }
  y = RL_TOPO + 10 - dy;
  { float w = rgK2("Etapas desta sessão", lx + 4, y + 3);
    int aberta = -1;
    for (i = 0; i < nEtapas; i++) if (!etapas[i].ant && etapas[i].k == 'a') aberta = i;
    if (aberta >= 0) snprintf(s, sizeof s, i18n("parou em %s"), etapas[aberta].tx);
    else if (ultimoOk >= 0) { rgNum(n1, sizeof n1, etapas[ultimoOk].t1 < 0 ? 0 : etapas[ultimoOk].t1, 2); snprintf(s, sizeof s, i18n("tudo pronto em %s s"), n1); }
    else s[0] = 0;
    { TxtLinha t = txt_linha_corta_bruta(TXT_ILHA_APOIO, s, RG_TX, 255, lw - w - 30);
      txt_desenhar_alpha(t, lx + 4 + w + 14, y, 0.45f); } }
  y += 34;
  for (i = 0; i < nEtapas; i++) {
    if (etapas[i].ant) continue;
    rgEtapa(&etapas[i], lx, y, lw, mostrarFoco && k == focoEtapa, k > 0);
    if (mostrarFoco) ponteiro_alvo_faixa(lx, y, lw, 62, RL_TOPO, RL_BASE, NULL, rgPontEtapaAtivar, k, 0);
    y += 62; k++;
#ifndef NV_TOUCH_UI
    if (y > RL_BASE - 20) break;
#endif
  }
  if (temAnt) {
    y = RL_TOPO + 10 - dy;
    { float w = rgK2("Sessão anterior", rx + 4, y + 3);
      if (parouAnt >= 0) snprintf(s, sizeof s, i18n("parou em %s"), etapas[parouAnt].tx);
      else if (fimAnt >= 0 && etapas[fimAnt].t0 >= 0) snprintf(s, sizeof s, i18n("terminou normal aos %d min"), (int)(etapas[fimAnt].t0 / 60.0f));
      else snprintf(s, sizeof s, "%s", i18n("terminou normal"));
      { TxtLinha t = txt_linha_corta_bruta(TXT_ILHA_APOIO, s, RG_TX, 255, rw - w - 30);
        txt_desenhar_alpha(t, rx + 4 + w + 14, y, 0.45f); } }
    y += 34; k = 0;
    for (i = 0; i < nEtapas; i++) {
      if (!etapas[i].ant) continue;
      rgEtapa(&etapas[i], rx, y, rw, 0, k > 0);
      y += 62; k++;
#ifndef NV_TOUCH_UI
      if (y > RL_BASE - 260) break;
#endif
    }
  }
#ifdef NV_TOUCH_UI
  gfx_sem_recorte();
#endif
}

// --- O APARELHO (B4) -----------------------------------------------------------
static void rgAparelho(char *tit, size_t nt, char *sub, size_t ns, char *tvLinha, size_t ntv) {
  char modelo[64] = "", host[48] = "", dot[32] = "", tela[72] = "", marca[48] = "", os[64] = "";
  int i;
  if (tvLinha) tvLinha[0] = 0;
  for (i = nLin - 1; i >= 0; i--) if (!strcmp(lin[i].area, "tv")) break;
  if (i >= 0) {
    const char *m = lin[i].t + lin[i].msg, *p;
    if (tvLinha) snprintf(tvLinha, ntv, "%s", m);
    if ((p = strstr(m, "modelo=")) != NULL) sscanf(p, "modelo=%63s", modelo);
    if ((p = strstr(m, "host=")) != NULL) sscanf(p, "host=%47s", host);
    if ((p = strstr(m, "dotnet=")) != NULL) sscanf(p, "dotnet=%31s", dot);
    if ((p = strstr(m, "tela=")) != NULL) sscanf(p, "tela=%31s", tela);
  }
  registro_plataforma_rotulo(host, modelo, marca, sizeof marca, os, sizeof os);
  { char *x = strchr(tela, 'x');
    if (x && x[1]) { char a[32], b[32]; snprintf(b, sizeof b, "%.31s", x + 1); *x = 0; snprintf(a, sizeof a, "%.31s", tela); snprintf(tela, sizeof tela, "%s × %s", a, b); } }
  if (!tela[0] || !strcmp(tela, "-")) snprintf(tela, sizeof tela, "1920 × 1080");
#ifdef __APPLE__
  if (!host[0]) {
    snprintf(tit, nt, "%s", i18n("Prévia no Mac"));
    snprintf(sub, ns, "%s · %s", os, semFonte ? i18n("log no terminal") : tela);
    return;
  }
#endif
  if (modelo[0] && strcmp(modelo, "-")) {
    if (marca[0]) snprintf(tit, nt, "%s %s", marca, modelo);
    else snprintf(tit, nt, "%s", modelo);
  } else {
    snprintf(tit, nt, "%s", marca[0] ? marca : os);
  }
  if (dot[0] && strcmp(dot, "-")) snprintf(sub, ns, "%s · .NET Core %s · %s", os, dot, tela);
  else snprintf(sub, ns, "%s · Nuvio %s · %s", os, NV_VERSAO, tela);
}

static void rgHa(char *d, size_t tam, long seg) {
  if (seg < 60) snprintf(d, tam, i18n("há %ld s"), seg < 0 ? 0 : seg);
  else if (seg < 3600) snprintf(d, tam, i18n("há %ld min"), seg / 60);
  else snprintf(d, tam, i18n("há %ld h"), seg / 3600);
}

// --- EXPLICACAO HUMANA DA LINHA PARA O INSPETOR ------------------------------
typedef struct { const char *titulo; char texto[400]; char k[5][40]; char v[5][120]; int n; } RgExpl;
static void rgExplicar(const RegLinha *L, RgExpl *x) {
  const char *m = L->t + L->msg, *p;
  int http = httpErro(L->t), curl = 0;
  memset(x, 0, sizeof *x);
  if ((p = strstr(m, "decode falh")) != NULL) {
    unsigned mg = 0;
    int tam = 0;
    x->titulo = "Uma imagem não decodificou";
    if ((p = strstr(m, "tam=")) != NULL) tam = atoi(p + 4);
    if ((p = strstr(m, "magica=")) != NULL) sscanf(p + 7, "%x", &mg);
    if ((mg >> 24) == 0x3c)
      snprintf(x->texto, sizeof x->texto, i18n("O servidor devolveu uma página no lugar da imagem: os quatro primeiros bytes são %c%c%c%c, o começo de um HTML. Costuma ser erro ou bloqueio do servidor de arte, não da TV."),
               (char)(mg >> 24), (char)(mg >> 16), (char)(mg >> 8), (char)mg);
    else snprintf(x->texto, sizeof x->texto, "%s", i18n("O arquivo que chegou não é uma imagem que a TV saiba abrir. Costuma ser problema do servidor de arte, não da TV."));
    if (tam) {
      char mb[24];
      rgMilhar(mb, sizeof mb, tam);
      snprintf(x->k[x->n], 40, "%s", i18n("Tamanho"));
      snprintf(x->v[x->n++], 120, i18n("%s bytes"), mb);
    }
  } else if (http) {
    static char ht[64];
    snprintf(ht, sizeof ht, i18n("O servidor respondeu HTTP %d"), http);
    x->titulo = ht;
    snprintf(x->texto, sizeof x->texto, "%s",
      http == 404 ? i18n("O endereço não existe nesse servidor. O app segue com o que os outros devolveram.")
      : http == 429 ? i18n("Pedidos demais em pouco tempo: o servidor pediu para esperar.")
      : (http == 401 || http == 403) ? i18n("O servidor recusou o acesso: chave ou conta sem permissão.")
      : http >= 500 ? i18n("Erro do lado do servidor, não da TV.")
      : i18n("O servidor recusou o pedido."));
  } else if (strstr(m, "descartad")) {
    x->titulo = NULL;
    snprintf(x->texto, sizeof x->texto, "%s", i18n("O decodificador atrasou enquanto o buffer enchia. A reprodução continuou."));
  } else if (strstr(m, "recarregando")) {
    x->titulo = NULL;
    snprintf(x->texto, sizeof x->texto, "%s", i18n("A leitura da rede oscilou e o player está reenchendo o buffer."));
  } else if (strstr(m, "conexao caiu")) {
    x->titulo = "A conexão do vídeo caiu";
    snprintf(x->texto, sizeof x->texto, "%s", i18n("O player perdeu a conexão com a fonte e tentou de novo. Se a linha de reconexão vem logo depois, o vídeo voltou sozinho."));
  } else if (!strncmp(m, "corte ", 6)) {
    curl = atoi(m + 6);
    x->titulo = "Download cortado";
    snprintf(x->texto, sizeof x->texto, i18n("O servidor parou de mandar antes do fim (curl %d). O app fica com o que veio ou pede o resto de novo."), curl);
  } else if (strstr(m, "sem resposta")) {
    x->titulo = "O addon não respondeu";
    snprintf(x->texto, sizeof x->texto, "%s", i18n("O addon não respondeu dentro do prazo; as fontes dele ficam de fora desta busca."));
  } else if ((p = strstr(m, "falha ")) != NULL || (p = strstr(m, "curl ")) != NULL) {
    curl = atoi(strchr(p, ' ') + 1);
    x->titulo = "Um endereço falhou";
    snprintf(x->texto, sizeof x->texto, "%s",
      curl == 6 ? i18n("O nome do servidor não foi encontrado (DNS). Costuma ser rede da casa ou servidor fora do ar.")
      : curl == 7 ? i18n("O servidor recusou a conexão.")
      : curl == 28 ? i18n("O servidor não respondeu dentro do prazo.")
      : curl == 35 ? i18n("A conexão segura (TLS) não fechou.")
      : i18n("A conexão com o servidor caiu no meio."));
  } else if (L->sev == 2) {
    snprintf(x->texto, sizeof x->texto, "%s", i18n("Falha registrada durante a execução desta sessão."));
  } else if (L->sev == 1) {
    snprintf(x->texto, sizeof x->texto, "%s", i18n("O app detectou atraso ou instabilidade recuperável nesta etapa."));
  } else {
    snprintf(x->texto, sizeof x->texto, "%s", i18n("Evento registrado em tempo real nesta sessão."));
  }
}

// --- INSPETOR DA COLUNA DIREITA (404 px, S06 / S07) --------------------------
static void inspDireita(void) {
  GfxRect ir = { RI_X, RP_Y, RI_W, RP_H };
  float pad = 24.0f;
  float x = ir.x + pad;
  float w = ir.w - pad * 2.0f;
  float y = ir.y + pad;
  float base = ir.y + ir.h - pad;
  char apTit[96], apSub[160], plat[160] = "";
  const RegLinha *L = (foco >= 0 && foco < nVis) ? &lin[vis[foco]] : (nVis > 0 ? &lin[vis[nVis - 1]] : NULL);

  rgCard(ir, (float)NV_R_PANEL, 1.0f);

  rgAparelho(apTit, sizeof apTit, apSub, sizeof apSub, NULL, 0);
  {
    const char *sep = strstr(apSub, " · ");
    if (sep) snprintf(plat, sizeof plat, "%.*s", (int)(sep - apSub), apSub);
    else snprintf(plat, sizeof plat, "%s", apTit);
  }

  // Topo: "Linha selecionada" + badge de nivel.
  { TxtLinha lk = txt_linha(TXT_PAPEL_CAPTION, "Linha selecionada", GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    txt_desenhar_alpha(lk, x, y + 4.0f, GFX_TOK_A(NV_C_GLASS_FG_55));
    if (L && L->sev) rgDesenhaBadgeNivel(L->sev, x + w, y + 14.0f, 1.0f); }
  y += 38.0f;

  if (L) {
    RgExpl e;
    const char *titTxt;
    const char *modTxt = L->area[0] ? L->area : "app";
    rgExplicar(L, &e);
    titTxt = e.titulo ? i18n(e.titulo) : (L->t + L->msg);
    y += txt_bloco_corta_bruto(TXT_PAPEL_TITLE, titTxt, GFX_TOK_BYTES(NV_C_GLASS_FG),
                               x, y, w, 34.0f, 1.0f, 2) + 8.0f;
    y += txt_bloco_corta_bruto(TXT_PAPEL_BODY, e.texto, GFX_TOK_BYTES(NV_C_GLASS_FG),
                               x, y, w, 26.0f, GFX_TOK_A(NV_C_GLASS_FG_66), 3) + 18.0f;

    // Caixa de metadados da linha selecionada.
    { float wellY = fmaxf(y, ir.y + 196.0f);
      float rowH = 48.0f;
      float wellH = rowH * 4.0f;
      GfxRect wr = { x, wellY, w, wellH };
      float ix = wr.x + 16.0f, iw = wr.w - 32.0f;
      rgWell(wr, (float)NV_R_CARD, 1.0f);

      // Linha 1: Hora
      { float ry = wellY;
        TxtLinha rk = txt_linha(TXT_PAPEL_CAPTION, "Hora", GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
        TxtLinha rv = txt_linha_corta_bruta(TXT_MONO15, L->horaMs, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, iw - rk.w - 16.0f);
        txt_desenhar_alpha(rk, ix, ry + (rowH - rk.h) * 0.5f, GFX_TOK_A(NV_C_GLASS_FG_55));
        txt_desenhar_alpha(rv, ix + iw - rv.w, ry + (rowH - rv.h) * 0.5f, 1.0f); }

      // Linha 2: Modulo
      { float ry = wellY + rowH;
        gfx_cor((GfxRect){ ix, ry, iw, 1.0f }, 0, GFX_TOK_RGB(NV_C_GLASS_DIVIDER), GFX_TOK_A(NV_C_GLASS_DIVIDER));
        TxtLinha rk = txt_linha(TXT_PAPEL_CAPTION, "Módulo", GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
        TxtLinha rv = txt_linha_corta_bruta(TXT_MONO15, modTxt, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 110.0f);
        float cw = rv.w + 20.0f, ch = 26.0f;
        txt_desenhar_alpha(rk, ix, ry + (rowH - rk.h) * 0.5f, GFX_TOK_A(NV_C_GLASS_FG_55));
        rgCorTok((GfxRect){ ix + iw - cw, ry + (rowH - ch) * 0.5f, cw, ch },
                 (float)NV_R_BADGE, rgVid() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, 1.0f);
        txt_desenhar_alpha(rv, ix + iw - cw + 10.0f, ry + (rowH - rv.h) * 0.5f, 0.92f); }

      // Linha 3: Nivel
      { float ry = wellY + rowH * 2.0f;
        gfx_cor((GfxRect){ ix, ry, iw, 1.0f }, 0, GFX_TOK_RGB(NV_C_GLASS_DIVIDER), GFX_TOK_A(NV_C_GLASS_DIVIDER));
        unsigned nTok = L->sev == 2 ? NV_C_PRESSURE_CRIT : L->sev == 1 ? NV_C_PRESSURE_WARN : NV_C_GLASS_FG_88;
        const char *nRot = L->sev == 2 ? "Erro" : L->sev == 1 ? "Aviso" : "Normal";
        TxtLinha rk = txt_linha(TXT_PAPEL_CAPTION, "Nível", GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
        TxtLinha rv = txt_linha(TXT_PAPEL_CAPTION_STRONG, nRot, GFX_TOK_BYTES(nTok), 255);
        txt_desenhar_alpha(rk, ix, ry + (rowH - rk.h) * 0.5f, GFX_TOK_A(NV_C_GLASS_FG_55));
        rgPonto(ix + iw - rv.w - 14.0f, ry + rowH * 0.5f, 8.0f, GFX_TOK_RGB(nTok));
        txt_desenhar_alpha(rv, ix + iw - rv.w, ry + (rowH - rv.h) * 0.5f, GFX_TOK_A(nTok)); }

      // Linha 4: Plataforma (B4)
      { float ry = wellY + rowH * 3.0f;
        gfx_cor((GfxRect){ ix, ry, iw, 1.0f }, 0, GFX_TOK_RGB(NV_C_GLASS_DIVIDER), GFX_TOK_A(NV_C_GLASS_DIVIDER));
        TxtLinha rk = txt_linha(TXT_PAPEL_CAPTION, "Plataforma", GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
        TxtLinha rv = txt_linha_corta_bruta(TXT_PAPEL_CAPTION_STRONG, plat, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, iw - rk.w - 16.0f);
        txt_desenhar_alpha(rk, ix, ry + (rowH - rk.h) * 0.5f, GFX_TOK_A(NV_C_GLASS_FG_55));
        txt_desenhar_alpha(rv, ix + iw - rv.w, ry + (rowH - rv.h) * 0.5f, GFX_TOK_A(NV_C_GLASS_FG_88)); }
    }
  }

  // Cartao inferior de status (Ao vivo / Pausado).
  { float stH = 88.0f;
    float stY = base - stH;
    GfxRect sr = { x, stY, w, stH };
    rgCorTok(sr, (float)NV_R_CARD, rgVid() ? NV_C_CARD_SOFT : NV_C_SOLID_CHIP, 1.0f);
    gfx_anel(sr, (float)NV_R_CARD / stH, 1.0f, GFX_TOK_RGB(NV_C_GLASS_DIVIDER), GFX_TOK_A(NV_C_GLASS_DIVIDER));

    float cx = sr.x + 16.0f, cy = sr.y + (stH - 36.0f) * 0.5f;
    if (pausado) {
      char pTit[64];
      snprintf(pTit, sizeof pTit, i18n("Pausado às %s"), pausadoHora[0] ? pausadoHora : "--:--:--");
      gfx_cor((GfxRect){ cx, cy, 36.0f, 36.0f }, 0.5f, GFX_TOK_RGB(NV_C_PRESSURE_WARN), 0.16f);
      rgIconeCor("aj_pause", cx + 9.0f, cy + 9.0f, 18.0f, GFX_TOK_RGB(NV_C_PRESSURE_WARN), 1.0f);
      TxtLinha t1 = txt_linha_corta_bruta(TXT_PAPEL_CAPTION_STRONG, pTit, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, w - 80.0f);
      txt_desenhar_alpha(t1, cx + 48.0f, sr.y + 14.0f, 1.0f);
      txt_bloco(TXT_PAPEL_CAPTION, "Novos eventos aguardam até você retomar.",
                GFX_TOK_BYTES(NV_C_GLASS_FG), cx + 48.0f, sr.y + 38.0f, w - 80.0f, 20.0f,
                GFX_TOK_A(NV_C_GLASS_FG_55), 2);
    } else {
      char vTit[64], vSub[96];
      snprintf(vTit, sizeof vTit, i18n("Captura ao vivo · %d linhas"), nLidas);
      snprintf(vSub, sizeof vSub, i18n("Mantendo os últimos 10 min · %s"), plat);
      gfx_cor((GfxRect){ cx, cy, 36.0f, 36.0f }, 0.5f, GFX_TOK_RGB(NV_C_PRESSURE_OK), 0.16f);
      rgIconeCor("aj_activity", cx + 9.0f, cy + 9.0f, 18.0f, GFX_TOK_RGB(NV_C_PRESSURE_OK), 1.0f);
      TxtLinha t1 = txt_linha_corta_bruta(TXT_PAPEL_CAPTION_STRONG, vTit, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, w - 80.0f);
      TxtLinha t2 = txt_linha_corta_bruta(TXT_PAPEL_CAPTION, vSub, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, w - 80.0f);
      txt_desenhar_alpha(t1, cx + 48.0f, sr.y + 22.0f, 1.0f);
      txt_desenhar_alpha(t2, cx + 48.0f, sr.y + 46.0f, GFX_TOK_A(NV_C_GLASS_FG_55));
    }

    // 3 caixas KPI acima do cartao de status (Linhas, Avisos, Erros).
    float kpiH = 82.0f;
    float kpiY = stY - 12.0f - kpiH;
    float gap = 10.0f;
    float kw = (w - gap * 2.0f) / 3.0f;
    struct { int val; const char *rot; unsigned tok; } kpis[3] = {
      { nLidas, "Linhas", NV_C_GLASS_FG },
      { nAvisos, "Avisos", nAvisos > 0 ? NV_C_PRESSURE_WARN : NV_C_GLASS_FG },
      { nErros, "Erros", nErros > 0 ? NV_C_PRESSURE_CRIT : NV_C_GLASS_FG }
    };
    for (int i = 0; i < 3; i++) {
      GfxRect kr = { x + i * (kw + gap), kpiY, kw, kpiH };
      char nb[24];
      snprintf(nb, sizeof nb, "%d", kpis[i].val);
      rgWell(kr, (float)NV_R_CARD, 1.0f);
      TxtLinha vn = txt_linha_bruta(TXT_PAPEL_TITLE, nb, GFX_TOK_BYTES(kpis[i].tok), 255);
      TxtLinha vr = txt_linha_corta(TXT_PAPEL_CAPTION, kpis[i].rot, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, kw - 24.0f);
      txt_desenhar_alpha(vn, kr.x + 16.0f, kr.y + 14.0f, GFX_TOK_A(kpis[i].tok));
      txt_desenhar_alpha(vr, kr.x + 16.0f, kr.y + 48.0f, GFX_TOK_A(NV_C_GLASS_FG_55));
    }
  }
}

// --- S08: TELA DE ERRO DE LEITURA (SEM TEXTO DE DESENVOLVEDOR) ----------------
static void desenhaErroTela(int mostrarFoco) {
  char apTit[96], apSub[160], plat[160] = "";
  float topY = 147.0f;
  float leftW = RG_SEM_INSP ? (RG_RIGHT - RP_X) : RP_W;
  GfxRect mainR = { RP_X, topY, leftW, 348.0f };

  rgAparelho(apTit, sizeof apTit, apSub, sizeof apSub, NULL, 0);
  {
    const char *sep = strstr(apSub, " · ");
    if (sep) snprintf(plat, sizeof plat, "%.*s", (int)(sep - apSub), apSub);
    else snprintf(plat, sizeof plat, "%s", apTit);
  }

  rgCard(mainR, (float)NV_R_PANEL, 1.0f);
  {
    float px = mainR.x + 36.0f, py = mainR.y + 36.0f, cw = mainR.w - 72.0f;
    // Disco vermelho + titulo + subtitulo.
    GfxRect icBox = { px, py, 68.0f, 68.0f };
    gfx_cor(icBox, 0.5f, GFX_TOK_RGB(NV_C_PRESSURE_CRIT), 0.14f);
    gfx_anel(icBox, 0.5f, 1.0f, GFX_TOK_RGB(NV_C_PRESSURE_CRIT), 0.30f);
    rgIconeCor("aj_file-text", px + 18.0f, py + 18.0f, 32.0f, GFX_TOK_RGB(NV_C_PRESSURE_CRIT), 1.0f);

    TxtLinha tit = txt_linha_corta(TXT_PAPEL_DISPLAY, "Não foi possível ler o registro",
                                   GFX_TOK_BYTES(NV_C_GLASS_FG), 255, cw - 92.0f);
    TxtLinha sub = txt_linha_corta(TXT_PAPEL_BODY, "O arquivo de registro neste aparelho está indisponível agora. Nada foi perdido.",
                                   GFX_TOK_BYTES(NV_C_GLASS_FG), 255, cw - 92.0f);
    txt_desenhar_alpha(tit, px + 88.0f, py - 2.0f, 1.0f);
    txt_desenhar_alpha(sub, px + 88.0f, py + 50.0f, GFX_TOK_A(NV_C_GLASS_FG_66));

    // Dois subcartoes lado a lado ("Arquivo local" / "Historico intacto").
    float subY = py + 104.0f, subH = 148.0f, subGap = 20.0f, subW = (cw - subGap) * 0.5f;
    GfxRect c0 = { px, subY, subW, subH };
    GfxRect c1 = { px + subW + subGap, subY, subW, subH };
    rgWell(c0, (float)NV_R_CARD, 1.0f);
    rgWell(c1, (float)NV_R_CARD, 1.0f);

    gfx_cor((GfxRect){ c0.x + 22.0f, c0.y + 20.0f, 32.0f, 32.0f }, 0.5f, GFX_TOK_RGB(NV_C_PRESSURE_CRIT), 0.16f);
    rgIconeCor("aj_hard-drive", c0.x + 29.0f, c0.y + 27.0f, 18.0f, GFX_TOK_RGB(NV_C_PRESSURE_CRIT), 1.0f);
    txt_desenhar_alpha(txt_linha_corta(TXT_PAPEL_BODY_L_STRONG, "Arquivo local", GFX_TOK_BYTES(NV_C_GLASS_FG), 255, subW - 44.0f),
                       c0.x + 22.0f, c0.y + 64.0f, 1.0f);
    txt_bloco(TXT_PAPEL_CAPTION, "Temporariamente ocupado ou bloqueado neste aparelho.",
              GFX_TOK_BYTES(NV_C_GLASS_FG), c0.x + 22.0f, c0.y + 94.0f, subW - 44.0f, 22.0f,
              GFX_TOK_A(NV_C_GLASS_FG_55), 2);

    gfx_cor((GfxRect){ c1.x + 22.0f, c1.y + 20.0f, 32.0f, 32.0f }, 0.5f, GFX_TOK_RGB(NV_C_PRESSURE_OK), 0.16f);
    rgIconeCor("aj_shield-check", c1.x + 29.0f, c1.y + 27.0f, 18.0f, GFX_TOK_RGB(NV_C_PRESSURE_OK), 1.0f);
    txt_desenhar_alpha(txt_linha_corta(TXT_PAPEL_BODY_L_STRONG, "Histórico intacto", GFX_TOK_BYTES(NV_C_GLASS_FG), 255, subW - 44.0f),
                       c1.x + 22.0f, c1.y + 64.0f, 1.0f);
    txt_bloco(TXT_PAPEL_CAPTION, "Os eventos recentes continuam salvos e não foram apagados.",
              GFX_TOK_BYTES(NV_C_GLASS_FG), c1.x + 22.0f, c1.y + 94.0f, subW - 44.0f, 22.0f,
              GFX_TOK_A(NV_C_GLASS_FG_55), 2);
  }

  // Botoes abaixo do cartao principal ("Tentar de novo" / "Fechar").
  { float by = mainR.y + mainR.h + 28.0f, bx = RP_X;
    float bw0 = modal21_botao((GfxRect){ bx, by, 0.0f, MODAL21_BOTAO_H },
                              "Tentar de novo", "aj_refresh-cw", mostrarFoco && erroFoco == 0, MODAL21_BTN_NORMAL, 1.0f);
    if (mostrarFoco) ponteiro_alvo(bx, by, bw0, MODAL21_BOTAO_H, rgPontErroFoco, rgPontErroAtivar, 0, 0);
    bx += bw0 + 12.0f;
    float bw1 = modal21_botao((GfxRect){ bx, by, 0.0f, MODAL21_BOTAO_H },
                              "Fechar", NULL, mostrarFoco && erroFoco == 1, MODAL21_BTN_NORMAL, 1.0f);
    if (mostrarFoco) ponteiro_alvo(bx, by, bw1, MODAL21_BOTAO_H, rgPontErroFoco, rgPontErroAtivar, 1, 0); }

  if (RG_SEM_INSP) return;

  // Coluna direita: Estado do registro + Proximo passo (com B4 Plataforma Linux).
  { GfxRect r1 = { RI_X, topY, RI_W, 238.0f };
    float pad = 24.0f, x = r1.x + pad, w = r1.w - pad * 2.0f;
    rgCard(r1, (float)NV_R_PANEL, 1.0f);
    txt_desenhar_alpha(txt_linha(TXT_PAPEL_BODY_L_STRONG, "Estado do registro", GFX_TOK_BYTES(NV_C_GLASS_FG), 255),
                       x, r1.y + 22.0f, 1.0f);
    { TxtLinha bd = txt_linha(TXT_PAPEL_CAPTION_STRONG, "Indisponível", GFX_TOK_BYTES(NV_C_PRESSURE_CRIT), 255);
      float bw = bd.w + 22.0f, bh = 28.0f;
      GfxRect br = { x + w - bw, r1.y + 21.0f, bw, bh };
      gfx_cor(br, 0.5f, GFX_TOK_RGB(NV_C_PRESSURE_CRIT), 0.16f);
      gfx_anel(br, 0.5f, 1.0f, GFX_TOK_RGB(NV_C_PRESSURE_CRIT), 0.34f);
      txt_desenhar_alpha(bd, br.x + 11.0f, br.y + (bh - bd.h) * 0.5f, 1.0f); }

    { GfxRect wr = { x, r1.y + 66.0f, w, 146.0f };
      float ix = wr.x + 16.0f, iw = wr.w - 32.0f, rowH = 48.0f;
      rgWell(wr, (float)NV_R_CARD, 1.0f);
      { TxtLinha rk = txt_linha(TXT_PAPEL_CAPTION, "Arquivo", GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
        TxtLinha rv = txt_linha_corta(TXT_PAPEL_CAPTION_STRONG, "Ocupado ou bloqueado", GFX_TOK_BYTES(NV_C_GLASS_FG), 255, iw - rk.w - 16.0f);
        txt_desenhar_alpha(rk, ix, wr.y + (rowH - rk.h) * 0.5f, GFX_TOK_A(NV_C_GLASS_FG_55));
        txt_desenhar_alpha(rv, ix + iw - rv.w, wr.y + (rowH - rv.h) * 0.5f, 1.0f); }
      { float ry = wr.y + rowH;
        gfx_cor((GfxRect){ ix, ry, iw, 1.0f }, 0, GFX_TOK_RGB(NV_C_GLASS_DIVIDER), GFX_TOK_A(NV_C_GLASS_DIVIDER));
        TxtLinha rk = txt_linha(TXT_PAPEL_CAPTION, "Plataforma", GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
        TxtLinha rv = txt_linha_corta_bruta(TXT_PAPEL_CAPTION_STRONG, plat, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, iw - rk.w - 16.0f);
        txt_desenhar_alpha(rk, ix, ry + (rowH - rk.h) * 0.5f, GFX_TOK_A(NV_C_GLASS_FG_55));
        txt_desenhar_alpha(rv, ix + iw - rv.w, ry + (rowH - rv.h) * 0.5f, 1.0f); }
      { float ry = wr.y + rowH * 2.0f;
        gfx_cor((GfxRect){ ix, ry, iw, 1.0f }, 0, GFX_TOK_RGB(NV_C_GLASS_DIVIDER), GFX_TOK_A(NV_C_GLASS_DIVIDER));
        TxtLinha rk = txt_linha(TXT_PAPEL_CAPTION, "Histórico", GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
        TxtLinha rv = txt_linha_corta(TXT_PAPEL_CAPTION_STRONG, "Preservado", GFX_TOK_BYTES(NV_C_GLASS_FG), 255, iw - rk.w - 16.0f);
        txt_desenhar_alpha(rk, ix, ry + (rowH - rk.h) * 0.5f, GFX_TOK_A(NV_C_GLASS_FG_55));
        txt_desenhar_alpha(rv, ix + iw - rv.w, ry + (rowH - rv.h) * 0.5f, 1.0f); } }

    GfxRect r2 = { RI_X, topY + 258.0f, RI_W, 218.0f };
    rgCard(r2, (float)NV_R_PANEL, 1.0f);
    gfx_cor((GfxRect){ r2.x + 24.0f, r2.y + 24.0f, 36.0f, 36.0f }, 0.5f, GFX_TOK_RGB(NV_C_PRESSURE_CRIT), 0.16f);
    rgIconeCor("aj_refresh-cw", r2.x + 33.0f, r2.y + 33.0f, 18.0f, GFX_TOK_RGB(NV_C_PRESSURE_CRIT), 1.0f);
    txt_desenhar_alpha(txt_linha(TXT_PAPEL_CAPTION, "Próximo passo", GFX_TOK_BYTES(NV_C_GLASS_FG), 255),
                       r2.x + 72.0f, r2.y + 21.0f, GFX_TOK_A(NV_C_GLASS_FG_55));
    txt_desenhar_alpha(txt_linha_corta(TXT_PAPEL_BODY_L_STRONG, "Sem precisar reiniciar", GFX_TOK_BYTES(NV_C_GLASS_FG), 255, w - 50.0f),
                       r2.x + 72.0f, r2.y + 42.0f, 1.0f);
    txt_bloco(TXT_PAPEL_CAPTION, "Inicie um vídeo ou aguarde alguns segundos e tente de novo. O registro retoma sozinho ao destravar.",
              GFX_TOK_BYTES(NV_C_GLASS_FG), r2.x + 24.0f, r2.y + 84.0f, w, 22.0f, GFX_TOK_A(NV_C_GLASS_FG_62), 3);
    { TxtLinha chip = txt_linha(TXT_PAPEL_CAPTION, "Nada foi apagado", GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
      float cw = chip.w + 24.0f, ch = 28.0f;
      rgCorTok((GfxRect){ r2.x + 24.0f, r2.y + r2.h - 24.0f - ch, cw, ch }, ch * 0.5f,
               rgVid() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, 1.0f);
      txt_desenhar_alpha(chip, r2.x + 36.0f, r2.y + r2.h - 24.0f - ch + (ch - chip.h) * 0.5f, GFX_TOK_A(NV_C_GLASS_FG_66)); } }
}

// --- S09: FOLHA "ENVIAR REGISTRO" SOBRE A TELA DO LOG ------------------------
static void desenhaEnviarFolha(int mostrarRelogio) {
  GfxRect r = modal21_p5_destino_folha(MODAL21_FOLHA_W, 434.0f);
  r.x = NV_TELA_W - MODAL21_FOLHA_MARGEM - r.w;   // a borda na camada daqui
  float pad = 36.0f, x = r.x + pad, w = r.w - pad * 2.0f;
  float by = r.y + r.h - pad - MODAL21_BOTAO_H;
  AvisosEnvio env;
  int st = (envFolhaFase == 0) ? 0 : avisos_envio_info(&env);
  int estAtual = (envFolhaFase == 0) ? 0 : (st == 2 ? 2 : st == 3 ? 3 : 1);
  float ca = rgTrocaAlfa(&envFolhaEstAnt, &envFolhaTrocaIni, &envFolhaTrocaAtiva, estAtual);
  rgZEnviar = ++rgZOrdemSeq;

  ponteiro_camada();
  rgTelaVeu();
  rgFolhaCard(r, (float)NV_R_PANEL_LG, 1.0f);
  if (mostrarRelogio) rgRelogioAvatar(r.x + r.w - pad, r.y + pad + 18.0f, 1.0f);

  if (envFolhaFase == 0) {
    char linVal[96];
    const char *hIni = nLin > 0 ? lin[0].hora : "--:--";
    const char *hFim = nLin > 0 ? lin[nLin - 1].hora : "--:--";
    snprintf(linVal, sizeof linVal, i18n("%d · %.5s a %.5s"), nLidas, hIni, hFim);

    txt_desenhar_alpha(txt_linha_corta(TXT_PAPEL_TITLE, "Enviar registro", GFX_TOK_BYTES(NV_C_GLASS_FG), 255, w - 160.0f),
                       x, r.y + pad, ca);
    txt_bloco(TXT_PAPEL_BODY, "Envia os últimos 10 minutos do registro do app para o suporte do Nuvio. Ele se apaga em 30 dias.",
              GFX_TOK_BYTES(NV_C_GLASS_FG), x, r.y + 92.0f, w, 28.0f, GFX_TOK_A(NV_C_GLASS_FG_66) * ca, 3);

    { float sy = r.y + 180.0f, rowH = 38.0f;
      struct { const char *k; const char *v; int bruto; } rows[3] = {
        { "Linhas", linVal, 1 },
        { "Pode conter", "Títulos e endereços das fontes", 0 },
        { "Nunca contém", "Senhas, chaves, seu IP", 0 }
      };
      for (int i = 0; i < 3; i++) {
        float ry = sy + i * rowH;
        TxtLinha rk = txt_linha(TXT_PAPEL_CAPTION, rows[i].k, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
        TxtLinha rv = rows[i].bruto
          ? txt_linha_corta_bruta(TXT_PAPEL_BODY, rows[i].v, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, w - 180.0f)
          : txt_linha_corta(TXT_PAPEL_BODY, rows[i].v, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, w - 180.0f);
        txt_desenhar_alpha(rk, x, ry + (rowH - rk.h) * 0.5f, GFX_TOK_A(NV_C_GLASS_FG_55) * ca);
        txt_desenhar_alpha(rv, x + 170.0f, ry + (rowH - rv.h) * 0.5f, ca);
      }
    }
    { float bw = (w - MODAL21_BOTAO_GAP) * 0.5f;
      modal21_botao((GfxRect){ x, by, bw, MODAL21_BOTAO_H },
                    "Agora não", NULL, envFolhaFoco == 0, MODAL21_BTN_NORMAL, ca);
      ponteiro_alvo(x, by, bw, MODAL21_BOTAO_H, rgPontEnvFoco, rgPontEnvAtivar, 0, 0);
      modal21_botao((GfxRect){ x + bw + MODAL21_BOTAO_GAP, by, bw, MODAL21_BOTAO_H },
                    "Enviar registro", NULL, envFolhaFoco == 1, MODAL21_BTN_NORMAL, ca);
      ponteiro_alvo(x + bw + MODAL21_BOTAO_GAP, by, bw, MODAL21_BOTAO_H, rgPontEnvFoco, rgPontEnvAtivar, 1, 0); }
    return;
  }

  if (st == 2) {
    char codTxt[64];
    txt_desenhar_alpha(txt_linha_corta(TXT_PAPEL_TITLE, "Registro enviado", GFX_TOK_BYTES(NV_C_GLASS_FG), 255, w - 160.0f),
                       x, r.y + pad, ca);
    snprintf(codTxt, sizeof codTxt, env.codigo[0] ? i18n("Código de suporte: %s") : i18n("O registro foi entregue ao suporte."), env.codigo);
    txt_bloco_bruto(TXT_PAPEL_BODY, codTxt, GFX_TOK_BYTES(NV_C_GLASS_FG), x, r.y + 104.0f, w, 28.0f,
                    GFX_TOK_A(NV_C_GLASS_FG_88) * ca, 3);
    float bw = modal21_botao((GfxRect){ x, by, 0.0f, MODAL21_BOTAO_H },
                             "Fechar", NULL, 1, MODAL21_BTN_NORMAL, ca);
    ponteiro_alvo(x, by, bw, MODAL21_BOTAO_H, NULL, rgPontEnvAtivar, 1, 1);
  } else if (st == 3) {
    int podeTentar = env.motivo != AVISOS_ENVIO_OFFLINE && env.motivo != AVISOS_ENVIO_INDISPONIVEL;
    const char *msg = env.motivo == AVISOS_ENVIO_OFFLINE
      ? "A TV está sem conexão com a internet no momento."
      : "Não foi possível enviar o registro agora.";
    txt_desenhar_alpha(txt_linha_corta(TXT_PAPEL_TITLE, "Não foi enviado", GFX_TOK_BYTES(NV_C_PRESSURE_CRIT), 255, w - 160.0f),
                       x, r.y + pad, ca);
    txt_bloco(TXT_PAPEL_BODY, msg, GFX_TOK_BYTES(NV_C_GLASS_FG), x, r.y + 104.0f, w, 28.0f,
              GFX_TOK_A(NV_C_GLASS_FG_66) * ca, 3);
    if (podeTentar) {
      float bw = (w - MODAL21_BOTAO_GAP) * 0.5f;
      modal21_botao((GfxRect){ x, by, bw, MODAL21_BOTAO_H },
                    "Tentar de novo", "aj_refresh-cw", envFolhaFoco == 0, MODAL21_BTN_NORMAL, ca);
      ponteiro_alvo(x, by, bw, MODAL21_BOTAO_H, rgPontEnvFoco, rgPontEnvAtivar, 0, 1);
      modal21_botao((GfxRect){ x + bw + MODAL21_BOTAO_GAP, by, bw, MODAL21_BOTAO_H },
                    "Fechar", NULL, envFolhaFoco == 1, MODAL21_BTN_NORMAL, ca);
      ponteiro_alvo(x + bw + MODAL21_BOTAO_GAP, by, bw, MODAL21_BOTAO_H, rgPontEnvFoco, rgPontEnvAtivar, 1, 1);
    } else {
      float bw = modal21_botao((GfxRect){ x, by, 0.0f, MODAL21_BOTAO_H },
                               "Fechar", NULL, 1, MODAL21_BTN_NORMAL, ca);
      ponteiro_alvo(x, by, bw, MODAL21_BOTAO_H, NULL, rgPontEnvAtivar, 1, 1);
    }
  } else {
    float ar, ag, ab;
    float t = ajustes_animacoes_reduzidas() ? 0.5f : fmodf((float)SDL_GetTicks() / 1400.0f, 1.0f);
    ajustes_acento(&ar, &ag, &ab);
    txt_desenhar_alpha(txt_linha_corta(TXT_PAPEL_TITLE, "Enviando o registro…", GFX_TOK_BYTES(NV_C_GLASS_FG), 255, w - 160.0f),
                       x, r.y + pad, ca);
    txt_bloco(TXT_PAPEL_BODY, "Preparando e enviando os últimos minutos do registro.",
              GFX_TOK_BYTES(NV_C_GLASS_FG), x, r.y + 104.0f, w, 28.0f, GFX_TOK_A(NV_C_GLASS_FG_66) * ca, 2);
    rgCorTok((GfxRect){ x, r.y + 196.0f, w, 6.0f }, 3.0f, NV_C_SURFACE, ca);
    gfx_cor((GfxRect){ x + (w - 140.0f) * t, r.y + 196.0f, 140.0f, 6.0f }, 0.5f, ar, ag, ab, ca);
    float bw = modal21_botao((GfxRect){ x, by, 0.0f, MODAL21_BOTAO_H },
                             "Fechar", NULL, 1, MODAL21_BTN_NORMAL, ca);
    ponteiro_alvo(x, by, bw, MODAL21_BOTAO_H, NULL, rgPontEnvAtivar, 1, 1);
  }
}

// --- S10: FOLHA "BAIXAR VIA QR" ACIMA DO PAINEL DO LOG (B2) ------------------
static void desenhaQrFolha(int mostrarRelogio) {
  GfxRect r = modal21_p5_destino_folha(MODAL21_FOLHA_W, 456.0f);
  r.x = NV_TELA_W - MODAL21_FOLHA_MARGEM - r.w;
  float pad = 36.0f, x = r.x + pad, w = r.w - pad * 2.0f;
  float qx = x, qy = r.y + 144.0f, qrLado = 196.0f;
  float mx = qx + qrLado + 28.0f, mw = x + w - mx;
  float by = r.y + r.h - pad - MODAL21_BOTAO_H;
  char urlBuf[256] = "", kb[32] = "", tamLinha[64] = "", expLinha[64] = "";
  const char *qrUrl = NULL;
  int lcSt = logcloud_estado();
  int falhou = 0;
  int ehNuvem = qrFolhaEhNuvem();
  int podeNuvem = qrFolhaPodeNuvem();

  rgZQr = ++rgZOrdemSeq;

#ifdef REGISTRO_TESTE
  if (regTesteQrUrl && regTesteQrUrl[0]) qrUrl = regTesteQrUrl;
#endif
  if (!qrUrl) {
    if (qrFolhaNuvem) {
      if (lcSt == LOGCLOUD_PRONTO) { logcloud_url(urlBuf, sizeof urlBuf); if (urlBuf[0]) qrUrl = urlBuf; }
      else if (lcSt == LOGCLOUD_FALHOU) falhou = 1;
    } else if (celb_embutido(CELB_LOG) && celular_estado() == CEL_ESPERANDO && celular_url()[0]) {
      qrUrl = celular_url();
    }
  }

  int qrEstAtual = ehNuvem ? (falhou ? 3 : (qrUrl ? 2 : 1)) : 0;
  float ca = rgTrocaAlfa(&qrFolhaEstAnt, &qrFolhaTrocaIni, &qrFolhaTrocaAtiva, qrEstAtual);

  ponteiro_camada();
  rgTelaVeu();
  rgFolhaCard(r, (float)NV_R_PANEL_LG, 1.0f);
  if (mostrarRelogio) rgRelogioAvatar(r.x + r.w - pad, r.y + pad + 18.0f, 1.0f);

  txt_desenhar_alpha(txt_linha_corta(TXT_PAPEL_TITLE, "Baixar via QR", GFX_TOK_BYTES(NV_C_GLASS_FG), 255, w - 160.0f),
                     x, r.y + pad, 1.0f);
  txt_bloco(TXT_PAPEL_BODY,
            ehNuvem ? "Abre o registro no seu celular. O link funciona por 72 horas."
                    : "Abre o registro na sua rede local enquanto este cartão estiver aberto.",
            GFX_TOK_BYTES(NV_C_GLASS_FG), x, r.y + 88.0f, w, 26.0f, GFX_TOK_A(NV_C_GLASS_FG_66) * ca, 2);

  if (qrUrl) {
    celb_qr_desenhar_placa(qrUrl, qx, qy, qrLado, (float)NV_R_COMPACT, ca);
  } else {
    rgWell((GfxRect){ qx, qy, qrLado, qrLado }, (float)NV_R_COMPACT, ca);
    const char *stTxt = qrFolhaNuvem
      ? (falhou ? "Link indisponível agora." : "Preparando link…")
      : "Sem rede local.";
    txt_bloco(TXT_PAPEL_CAPTION, stTxt, GFX_TOK_BYTES(NV_C_GLASS_FG),
              qx + 18.0f, qy + 76.0f, qrLado - 36.0f, 22.0f, GFX_TOK_A(NV_C_GLASS_FG_66) * ca, 3);
  }

  { long bytesEst = nLidas > 0 ? (long)nLidas * 224L : 48L * 1024L;
    rgTamTexto(kb, sizeof kb, bytesEst);
    snprintf(tamLinha, sizeof tamLinha, i18n("%s · %d linhas"), kb, nLidas);
    if (ehNuvem) {
      int expH = -1, expM = -1;
#ifdef REGISTRO_TESTE
      if (regTesteRelogio[0]) sscanf(regTesteRelogio, "%d:%d", &expH, &expM);
#endif
      if (expH < 0 || expM < 0) {
        time_t expT = time(NULL) + 72L * 3600L;
        struct tm tmv;
        localtime_r(&expT, &tmv);
        expH = tmv.tm_hour;
        expM = tmv.tm_min;
      }
      snprintf(expLinha, sizeof expLinha, i18n("Em 72 horas · %02d:%02d"), expH, expM);
    } else {
      snprintf(expLinha, sizeof expLinha, "%s", i18n("Ao fechar (máx. 30 min)"));
    }

    txt_desenhar_alpha(txt_linha(TXT_PAPEL_CAPTION, "Tamanho", GFX_TOK_BYTES(NV_C_GLASS_FG), 255),
                       mx, qy + 28.0f, GFX_TOK_A(NV_C_GLASS_FG_55) * ca);
    txt_desenhar_alpha(txt_linha_corta_bruta(TXT_PAPEL_BODY_L_STRONG, tamLinha, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, mw),
                       mx, qy + 52.0f, ca);

    txt_desenhar_alpha(txt_linha(TXT_PAPEL_CAPTION, "Expira", GFX_TOK_BYTES(NV_C_GLASS_FG), 255),
                       mx, qy + 98.0f, GFX_TOK_A(NV_C_GLASS_FG_55) * ca);
    txt_desenhar_alpha(txt_linha_corta_bruta(TXT_PAPEL_BODY_L_STRONG, expLinha, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, mw),
                       mx, qy + 122.0f, ca);

    if (qrUrl) {
      const char *curta = !strncmp(qrUrl, "http://", 7) ? qrUrl + 7
                        : !strncmp(qrUrl, "https://", 8) ? qrUrl + 8 : qrUrl;
      txt_desenhar_alpha(txt_linha_corta_bruta(TXT_PAPEL_MIN, curta, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, mw),
                         mx, qy + 166.0f, GFX_TOK_A(NV_C_GLASS_FG_45) * ca);
    }
  }

  if (falhou) {
    float bx = x;
    float bw0 = modal21_botao((GfxRect){ bx, by, 0.0f, MODAL21_BOTAO_H },
                              "Concluído", NULL, qrFolhaFoco == 0, MODAL21_BTN_NORMAL, ca);
    ponteiro_alvo(bx, by, bw0, MODAL21_BOTAO_H, rgPontQrFoco, rgPontQrAtivar, 0, 0);
    bx += bw0 + 12.0f;
    float bw1 = modal21_botao((GfxRect){ bx, by, 0.0f, MODAL21_BOTAO_H },
                              "Tentar de novo", "aj_refresh-cw", qrFolhaFoco == 1, MODAL21_BTN_NORMAL, ca);
    ponteiro_alvo(bx, by, bw1, MODAL21_BOTAO_H, rgPontQrFoco, rgPontQrAtivar, 1, 0);
  } else if (podeNuvem) {
    float bx = x;
    float bw0 = modal21_botao((GfxRect){ bx, by, 0.0f, MODAL21_BOTAO_H },
                              "Concluído", NULL, qrFolhaFoco == 0, MODAL21_BTN_NORMAL, ca);
    ponteiro_alvo(bx, by, bw0, MODAL21_BOTAO_H, rgPontQrFoco, rgPontQrAtivar, 0, 0);
    bx += bw0 + 12.0f;
    float bw1 = modal21_botao((GfxRect){ bx, by, 0.0f, MODAL21_BOTAO_H },
                              "Link na nuvem", "aj_external-link", qrFolhaFoco == 1, MODAL21_BTN_NORMAL, ca);
    ponteiro_alvo(bx, by, bw1, MODAL21_BOTAO_H, rgPontQrFoco, rgPontQrAtivar, 1, 0);
  } else {
    float bw0 = modal21_botao((GfxRect){ x, by, 0.0f, MODAL21_BOTAO_H },
                              "Concluído", NULL, 1, MODAL21_BTN_NORMAL, ca);
    ponteiro_alvo(x, by, bw0, MODAL21_BOTAO_H, NULL, rgPontQrAtivar, 0, 0);
  }
}

// --- O PAINEL COMPLETO (S06 / S07 / S08 + OVERLAYS S09 / S10) ----------------
static void desenhaPainelCom(int mostrarRelogio, int sobOverlay) {
  int etap = temEtapas();
  int vazio = semFonte || !nLin;
  int temOverlay = sobOverlay || envFolha || qrFolha;
  int mostrarFoco = !temOverlay;
  char meta[160];

  rgZPainel = ++rgZOrdemSeq;
  if (mostrarFoco) ponteiro_camada();
  rgFundoTela(!temOverlay);

  // Cabecalho: "Registro do app" + meta de estado + relogio/avatar opcional.
  { TxtLinha tit = txt_linha(TXT_PAPEL_DISPLAY, "Registro do app", GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    float yc = 72.0f, mx = RG_ML + tit.w + 22.0f;
    txt_desenhar_alpha(tit, RG_ML, yc - tit.h * 0.5f, 1.0f);
    if (vazio) {
      txt_desenhar_alpha(txt_linha(TXT_PAPEL_BODY, "Indisponível", GFX_TOK_BYTES(NV_C_GLASS_FG), 255),
                         mx, yc - 10.0f, GFX_TOK_A(NV_C_GLASS_FG_55));
    } else if (pausado) {
      snprintf(meta, sizeof meta, i18n("Pausado · %d linhas · às %s"), nLidas, pausadoHora[0] ? pausadoHora : "--:--:--");
      rgIconeCor("aj_pause", mx, yc - 7.0f, 14.0f, GFX_TOK_RGB(NV_C_GLASS_FG), GFX_TOK_A(NV_C_GLASS_FG_62));
      TxtLinha ml = txt_linha_corta_bruta(TXT_PAPEL_BODY, meta, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, RG_RIGHT - 200.0f - mx);
      txt_desenhar_alpha(ml, mx + 20.0f, yc - ml.h * 0.5f, GFX_TOK_A(NV_C_GLASS_FG_62));
    } else {
      snprintf(meta, sizeof meta, i18n("Ao vivo · %d linhas"), nLidas);
      gfx_cor((GfxRect){ mx, yc - 3.5f, 7.0f, 7.0f }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), GFX_TOK_A(NV_C_GLASS_FG_45));
      TxtLinha ml = txt_linha_corta_bruta(TXT_PAPEL_BODY, meta, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, RG_RIGHT - 200.0f - mx);
      txt_desenhar_alpha(ml, mx + 16.0f, yc - ml.h * 0.5f, GFX_TOK_A(NV_C_GLASS_FG_62));
    }
    if (mostrarRelogio && !envFolha && !qrFolha) rgRelogioAvatar(RG_RIGHT, yc, 1.0f);
  }

  if (vazio) {
    desenhaErroTela(mostrarFoco);
    if (envFolha) desenhaEnviarFolha(mostrarRelogio);
    if (qrFolha) desenhaQrFolha(mostrarRelogio);
    return;
  }

  // Barra de ferramentas (y = 135..191, yc = 163): filtros a esquerda, acoes a direita.
  { float yc = 163.0f;
    rgSeg(1, mostrarFoco, RG_ML, yc);

    int podeQr = qrPermitido();
    int acF = acaoFoco;
    if (!podeQr && acF >= RG_ACAO_QR) acF = RG_ACAO_ENVIAR;
    float by = yc - MODAL21_BOTAO_H * 0.5f;
    const char *pausaRot = pausado ? "Retomar" : "Pausar";
    const char *pausaIc = pausado ? "aj_play" : "aj_pause";
    float wQr = podeQr ? modal21_botao_largura("Baixar via QR", "aj_qr-code") : 0.0f;
    float wEnv = modal21_botao_largura("Enviar", "aj_send");
    float wPausa = modal21_botao_largura(pausaRot, pausaIc);

    float xQr = RG_RIGHT - wQr;
    float xEnv = podeQr ? (xQr - MODAL21_BOTAO_GAP - wEnv) : (RG_RIGHT - wEnv);
    float xPausa = xEnv - MODAL21_BOTAO_GAP - wPausa;

    modal21_botao((GfxRect){ xPausa, by, wPausa, MODAL21_BOTAO_H },
                  pausaRot, pausaIc, mostrarFoco && zona == RG_ZONA_ACOES && acF == RG_ACAO_PAUSA,
                  MODAL21_BTN_NORMAL, 1.0f);
    modal21_botao((GfxRect){ xEnv, by, wEnv, MODAL21_BOTAO_H },
                  "Enviar", "aj_send", mostrarFoco && zona == RG_ZONA_ACOES && acF == RG_ACAO_ENVIAR,
                  MODAL21_BTN_NORMAL, 1.0f);
    if (podeQr) {
      modal21_botao((GfxRect){ xQr, by, wQr, MODAL21_BOTAO_H },
                    "Baixar via QR", "aj_qr-code", mostrarFoco && zona == RG_ZONA_ACOES && acF == RG_ACAO_QR,
                    MODAL21_BTN_NORMAL, 1.0f);
    }
    if (mostrarFoco) {
      ponteiro_alvo(xPausa, by, wPausa, MODAL21_BOTAO_H, rgPontAcaoFoco, rgPontAcaoAtivar, RG_ACAO_PAUSA, 0);
      ponteiro_alvo(xEnv, by, wEnv, MODAL21_BOTAO_H, rgPontAcaoFoco, rgPontAcaoAtivar, RG_ACAO_ENVIAR, 0);
      if (podeQr)
        ponteiro_alvo(xQr, by, wQr, MODAL21_BOTAO_H, rgPontAcaoFoco, rgPontAcaoAtivar, RG_ACAO_QR, 0);
    }

    // Selo de status ("Ao vivo" / "Pausado · HH:MM:SS") a esquerda de Pausar/Retomar.
    if (pausado) {
      char sBuf[48];
      snprintf(sBuf, sizeof sBuf, i18n("Pausado · %s"), pausadoHora[0] ? pausadoHora : "--:--:--");
      TxtLinha sl = txt_linha_bruta(TXT_PAPEL_CAPTION_STRONG, sBuf, GFX_TOK_BYTES(NV_C_PRESSURE_WARN), 255);
      float sh = 34.0f, sw = 14.0f + 14.0f + 6.0f + sl.w + 14.0f;
      GfxRect sr = { xPausa - 14.0f - sw, yc - sh * 0.5f, sw, sh };
      gfx_cor(sr, 0.5f, GFX_TOK_RGB(NV_C_PRESSURE_WARN), 0.16f);
      rgIconeCor("aj_pause", sr.x + 12.0f, yc - 7.0f, 14.0f, GFX_TOK_RGB(NV_C_PRESSURE_WARN), 1.0f);
      txt_desenhar_alpha(sl, sr.x + 32.0f, yc - sl.h * 0.5f, 1.0f);
    } else {
      TxtLinha sl = txt_linha(TXT_PAPEL_CAPTION_STRONG, "Ao vivo", GFX_TOK_BYTES(NV_C_PRESSURE_OK), 255);
      float sh = 34.0f, sw = 14.0f + 8.0f + 8.0f + sl.w + 14.0f;
      GfxRect sr = { xPausa - 14.0f - sw, yc - sh * 0.5f, sw, sh };
      float pulso = modal21_pulso(SDL_GetTicks(), ajustes_animacoes_reduzidas());
      gfx_cor(sr, 0.5f, GFX_TOK_RGB(NV_C_PRESSURE_OK), 0.14f);
      gfx_cor((GfxRect){ sr.x + 14.0f, yc - 4.0f, 8.0f, 8.0f }, 0.5f, GFX_TOK_RGB(NV_C_PRESSURE_OK), pulso);
      txt_desenhar_alpha(sl, sr.x + 30.0f, yc - sl.h * 0.5f, 1.0f);
    }
  }

  // Coluna esquerda: Cartao da tabela de log.
  { rgCard((GfxRect){ RP_X, RP_Y, RP_W, RP_H }, (float)NV_R_PANEL, 1.0f);
    rgWell((GfxRect){ RL_X, RL_TOPO, RL_W, RL_BASE - RL_TOPO }, (float)NV_R_CARD, 1.0f);

    if (!etap) {
      float hy = RP_Y + 21.0f;
      rgCaps(TXT_PAPEL_MIN, "HORA", 1.2f, RL_X + 22.0f, hy, GFX_TOK_BYTES(NV_C_GLASS_FG), GFX_TOK_A(NV_C_GLASS_FG_45));
      rgCaps(TXT_PAPEL_MIN, "MÓDULO", 1.2f, RL_AREA_X, hy, GFX_TOK_BYTES(NV_C_GLASS_FG), GFX_TOK_A(NV_C_GLASS_FG_45));
      rgCaps(TXT_PAPEL_MIN, "EVENTO", 1.2f, RL_MSG_X, hy, GFX_TOK_BYTES(NV_C_GLASS_FG), GFX_TOK_A(NV_C_GLASS_FG_45));
      float nw = rgCaps(TXT_PAPEL_MIN, "NÍVEL", 1.2f, -1.0f, hy, GFX_TOK_BYTES(NV_C_GLASS_FG), GFX_TOK_A(NV_C_GLASS_FG_45));
      rgCaps(TXT_PAPEL_MIN, "NÍVEL", 1.2f, RL_X + RL_W - 22.0f - nw, hy, GFX_TOK_BYTES(NV_C_GLASS_FG), GFX_TOK_A(NV_C_GLASS_FG_45));
      desenhaLista(mostrarFoco);
    } else {
      desenhaEtapas(mostrarFoco);
    } }

  if (!RG_SEM_INSP) inspDireita();

  // Overlays desenhados ACIMA do painel do log (S09 e S10 / B2).
  if (envFolha) desenhaEnviarFolha(mostrarRelogio);
  if (qrFolha) desenhaQrFolha(mostrarRelogio);
}

static void desenhaPainel(void) {
  desenhaPainelCom(rgMostrarRelogioLocal(), 0);
}

// --- S11: AVISO DE PRIMEIRA VEZ (PERGUNTA 840x314 SOBRE TELA DO LOG, ZERO RELOGIO DUPLICADO)
static void avisoPonteiro(int a, int b) { (void)a; (void)b; fecharAviso(); }
static void desenhaAviso(void) {
  GfxRect r = modal21_p5_destino_pergunta(314.0f);
  r.x = (NV_TELA_W - r.w) * 0.5f; r.y = roundf((NV_TELA_H - r.h) * 0.5f);   // o centro na camada daqui
  float pad = 44.0f;
  float bx = r.x + pad;
  float by = r.y + r.h - pad - MODAL21_BOTAO_H;
  float bw;

  // Garante painel do log carregado por baixo quando houver fonte (uma vez por abertura).
  if (!carregado && !semFonte) recarregar();
  // Tela do log por baixo SEM relogio proprio, foco em repouso e sem blur pre-log.
  desenhaPainelCom(0, 1);
  ponteiro_camada();

  rgTelaVeu();
  rgFolhaCard(r, (float)NV_R_PANEL_LG, 1.0f);
  rgRelogioAvatar(r.x + r.w - pad, r.y + pad + 18.0f, 1.0f);
  txt_desenhar_alpha(txt_linha_corta(TXT_PAPEL_TITLE, "O registro do app fica aqui",
                                     GFX_TOK_BYTES(NV_C_GLASS_FG), 255, r.w - pad * 2.0f - 170.0f),
                     bx, r.y + pad, 1.0f);
  txt_bloco(TXT_PAPEL_BODY, "Mostra o que o app está fazendo agora para ajudar se algo falhar. Nada sai da TV se você não enviar.",
            GFX_TOK_BYTES(NV_C_GLASS_FG), bx, r.y + 104.0f, r.w - pad * 2.0f, 28.0f,
            GFX_TOK_A(NV_C_GLASS_FG_66), 4);
  bw = modal21_botao((GfxRect){ bx, by, 0.0f, MODAL21_BOTAO_H },
                     "Entendi", NULL, 1, MODAL21_BTN_NORMAL, 1.0f);
  ponteiro_alvo(bx, by, bw, MODAL21_BOTAO_H, NULL, avisoPonteiro, 0, 0);
}
