// Fluxo 07 · TRAVAS (pranchas J7uAT7 e IUlKm). Incluido por src/travaui.c.
//
// A trava em foco e a tela: a cena da serie, quem espera quem e um trilho de
// episodios com cada rosto parado onde parou. Embaixo, uma trava por cartao.
#include "f07_fita.h"
#include "fluxo00_ui.h"

#define TP_CARTAO_Y  762.0f
#define TP_CARTAO_W  560.0f
#define TP_CARTAO_H  204.0f
#define TP_PASSO     584.0f
#define TP_BTN_Y     500.0f

static int pFoco, pLinha, pBtn;            // -1 = o botao do estado vazio; linha 1 = os dois botoes
static NvMola pRol, pTexto, pChega;
static int pVis;                           // a trava cujo texto esta na tela
static F07Cena pCena;
static char pCenaUrl[NV_ARTE_URL_MAX], pCenaId[32];
static char pedidoSerie[32];
static float pDt;

static int topoFocavel(int n) { return !ativoInfantil() && (n == 0 || travaui_disponivel()); }

int travaui_pediu_pessoas(void) {
  if (sincronizarIdentidade()) fechar();
  int v = pediuPessoas;
  pediuPessoas = 0;
  return v;
}

int travaui_pediu_serie(char *id, size_t tam) {
  if (!pedidoSerie[0]) return 0;
  snprintf(id, tam, "%s", pedidoSerie);
  pedidoSerie[0] = 0;
  return 1;
}

static int nTravasDoPerfil(int *ix) {
  int i, n = 0;
  for (i = 0; i < trava_n(); i++) {
    const Trava *t = trava_i(i);
    int k = trava_membro_do_perfil(t, trava_perfil_ativo());
    if (k >= 0 && t->m[k].estado == TRAVA_DENTRO) ix[n++] = i;
  }
  return n;
}
static int tpTotal(int n) { return n > 0 ? n + topoFocavel(n) : 0; }

static void tpNova(void) {
  if (travaui_disponivel()) pediuNovaTrava = 1; else pediuPessoas = 1;
  ponteiro_ocultar();
}

static void tpAgir(int i) {
  int ix[TRAVA_MAX], n = nTravasDoPerfil(ix);
  if (tela || ativoInfantil()) return;
  if (n == 0 || i >= n) { if (topoFocavel(n)) tpNova(); return; }
  ponteiro_ocultar();
  if (pLinha && !pBtn) snprintf(pedidoSerie, sizeof pedidoSerie, "%s", trava_i(ix[i])->serie);
  else travaui_abrir_gerenciar(trava_i(ix[i])->id);
}

static void ptrTpCartao(int i, int b) { (void)b; if (!tela) { pLinha = 0; pFoco = i; } }
static void ptrTpAgir(int i, int b) { (void)b; if (!tela) { pLinha = 0; pFoco = i; tpAgir(i); } }
static void ptrTpBotao(int i, int b) { (void)b; if (!tela) { pLinha = 1; pBtn = i; tpAgir(pFoco); } }

void travaui_perfil_entrar(void) {
  int ix[TRAVA_MAX], n = nTravasDoPerfil(ix);
  pFoco = (n == 0 && topoFocavel(n)) ? -1 : 0;
  pLinha = pBtn = pVis = 0;
  pRol = nv_mola(0, NV_MV_VIZINHO);
  pTexto = nv_mola(1, NV_MV_TEXTO);
  pChega = nv_mola(0, NV_MV_CHEGAR);
  nv_mola_vai(&pChega, 1, NV_MV_CHEGAR);
  pCenaId[0] = pedidoSerie[0] = 0;
  pediuNovaTrava = 0;
  pediuPessoas = 0;
  travarede_atualizar_ja();
}

int travaui_perfil_evento(const SDL_Event *e) {
  int ix[TRAVA_MAX], n = nTravasDoPerfil(ix), tot = tpTotal(n);
  SDL_Keycode k;
  if (e->type != SDL_KEYDOWN) return 1;
  k = e->key.keysym.sym;
  if (teclaVolta(e)) return 0;
  if (k == SDLK_UP) {
    if (n == 0 || pLinha || pFoco >= n) return 1;
    pLinha = 1;
    pBtn = 0;
  } else if (k == SDLK_DOWN) pLinha = 0;
  else if (k == SDLK_LEFT || k == SDLK_RIGHT) {
    int d = k == SDLK_RIGHT ? 1 : -1;
    if (pLinha) pBtn = d > 0;
    else if (pFoco + d >= 0 && pFoco + d < tot) pFoco += d;
  } else if (teclaOk(k)) tpAgir(pFoco);
  return 1;
}

void travaui_perfil_atualizar(float dt) {
  int ix[TRAVA_MAX], n = nTravasDoPerfil(ix), tot = tpTotal(n), red = ajustes_animacoes_reduzidas();
  pDt = dt;
  if (n == 0) { pFoco = topoFocavel(0) ? -1 : 0; pLinha = 0; }
  else if (pFoco < 0) pFoco = 0;
  else if (pFoco >= tot) pFoco = tot - 1;
  if (pFoco >= n) pLinha = 0;
  if (!pRol.w) { pRol = nv_mola(0, NV_MV_VIZINHO); pTexto = nv_mola(1, NV_MV_TEXTO); }
  if (!pChega.w) { pChega = nv_mola(0, NV_MV_CHEGAR); nv_mola_vai(&pChega, 1, NV_MV_CHEGAR); }
  float max = fmaxf(0, (float)tot * TP_PASSO - 1728.0f), rol = (float)(pFoco - 1) * TP_PASSO;
  nv_mola_vai(&pRol, fmaxf(0, fminf(max, rol)), NV_MV_VIZINHO);
  nv_mola_anda(&pRol, dt, red);
  int alvo = pFoco < n ? pFoco : pVis < n ? pVis : n - 1;       // "Nova trava" mantem a cena
  if (alvo < 0) alvo = 0;
  if (pVis != alvo) {
    nv_mola_vai(&pTexto, 0, (NvCurva){40, 1});
    if (pTexto.x < .06f || red) pVis = alvo;
  } else nv_mola_vai(&pTexto, 1, NV_MV_TEXTO);
  nv_mola_anda(&pTexto, dt, red);
  nv_mola_anda(&pChega, dt, red);
  if (n > 0 && pVis < n && strcmp(pCenaId, trava_i(ix[pVis])->serie)) {
    snprintf(pCenaId, sizeof pCenaId, "%s", trava_i(ix[pVis])->serie);
    f07_cena_achar(pCenaId, trava_i(ix[pVis])->poster, pCenaUrl, sizeof pCenaUrl, NULL, 0);
  } else if (!n) pCenaUrl[0] = pCenaId[0] = 0;
}

static const char *nomeMembroTrava(void *ctx, int i) {
  const Trava *t = (const Trava *)ctx;
  const TravaMembro *m;
  if (!t || i < 0 || i >= t->n) return "";
  m = &t->m[i];
  if (m->perfil > 0) return nomeDoPerfil(m->perfil);
  { const char *nm = membroAmigoNome(m);
    return nm && nm[0] ? nm : i18n("Amigo"); }
}

static void rostoMembroTrava(GfxRect r, const TravaMembro *m, float a) {
  if (!m) return;
  if (m->perfil > 0) {
    rostoPerfil(r, m->perfil, a);
    return;
  }
  { const char *nm = membroAmigoNome(m);
    const char *av = membroAmigoAvatar(m);
    rec_avatar_estilo(r, av ? av : "", nm && nm[0] ? nm : "?",
                      m->pessoa[0] ? m->pessoa : "amigo", a,
                      r.w >= 70.0f ? -1 : TXT_ILHA_INICIAL); }
}

static int tpOutros(const Trava *t, int eu, int *v) {
  int n = 0;
  for (int k = 0; k < t->n; k++) if (k != eu && t->m[k].estado != TRAVA_SAIU) v[n++] = k;
  return n;
}

static int tpFrase(const Trava *t, char *frase, size_t tam) {
  int eu = trava_membro_do_perfil(t, trava_perfil_ativo()), v[TRAVA_MEMBROS], n = tpOutros(t, eu, v);
  int tipo = trava_frase(t, eu, nomeMembroTrava, (void *)t, frase, (unsigned)tam);
  if (tipo == TRAVA_FRASE_PAUSADA) snprintf(frase, tam, "%s", i18n("Pausada"));
  else if (tipo == TRAVA_FRASE_JUNTOS || tipo == TRAVA_FRASE_MESMO) snprintf(frase, tam, "%s", i18n("Em dia"));
  else if (tipo == TRAVA_FRASE_ATRAS && n == 1)
    snprintf(frase, tam, i18n("%s espera no E%d"), nomeMembroTrava((void *)t, v[0]), t->m[v[0]].e);
  return tipo;
}

static void tpMeta(const Trava *t, char *meta, size_t tam) {
  int eu = trava_membro_do_perfil(t, trava_perfil_ativo()), v[TRAVA_MEMBROS], n = tpOutros(t, eu, v);
  char outros[192] = "";
  const char *modo = t->modo == TRAVA_JUNTOS ? i18n("Mesma TV") : t->pausada ? i18n("Cada um no seu perfil") : i18n("Sem passar na frente");
  if (n == 1) snprintf(outros, sizeof outros, "%s", nomeMembroTrava((void *)t, v[0]));
  else if (n == 2) snprintf(outros, sizeof outros, i18n("%s e %s"), nomeMembroTrava((void *)t, v[0]), nomeMembroTrava((void *)t, v[1]));
  else if (n > 2) snprintf(outros, sizeof outros, i18n("%s e mais %d"), nomeMembroTrava((void *)t, v[0]), n - 1);
  if (outros[0]) snprintf(meta, tam, i18n("Com %s · %s"), outros, modo);
  else snprintf(meta, tam, "%s", modo);
}

static float tpBotao(float x, float y, const char *rot, const char *ico, float f, float a) {
  float w = 88.0f + txt_largura(TU_TXT_BODY_L, rot), r, g, b;
  GfxRect c = { x, y, w, 64.0f };
  gfx_transformar(x + w * .5f, y + 32.0f, 1 + (NV_MV_FOCO_BOTAO - 1) * f, 0, 0);
  if (f < .995f) tuCorTok(c, .5f, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, a * (1 - f));
  if (f > .005f) { acentoRGB(&r, &g, &b); gfx_cor(c, .5f, r, g, b, a * f); }
  float t = anim_mistura(243.0f, (float)ajustes_tinta_foco(), f) / 255.0f;
  TxtLinha l = txt_linha_corta(TU_TXT_BODY_L, rot, 255, 255, 255, 255, 700);
  gfx_icone((GfxRect){ x + 26, y + 20, 24, 24 }, ico, t, t, t, a);
  txt_desenhar_tom(l, x + 62, y + 32 - l.h * .5f, t, t, t, a);
  gfx_sem_transformar();
  return w;
}

static float tpK(int ordem, float *dy) {
  float k = .1f * (float)ordem, u = tuClamp01((pChega.x - k) / (1 - k));
  *dy = NV_MV_ENTRA_Y * (1 - u);
  return u;
}

// O trilho: um segmento por episodio; aceso ate onde eu fui, rosto onde cada um parou.
static void tpTrilho(const Trava *t, float y, float a) {
  int eu = trava_membro_do_perfil(t, trava_perfil_ativo()), temp = 1, n = 8, meu = 0;
  float r, g, b, empilha[64] = { 0 };
  acentoRGB(&r, &g, &b);
  for (int k = 0; k < t->n; k++) if (t->m[k].estado != TRAVA_SAIU && t->m[k].t > temp) temp = t->m[k].t;
  for (int k = 0; k < t->n; k++) if (t->m[k].estado != TRAVA_SAIU && t->m[k].t == temp && t->m[k].e + 2 > n) n = t->m[k].e + 2;
  if (n > 40) n = 40;
  if (eu >= 0 && t->m[eu].t == temp) meu = t->m[eu].e;
  float passo = fminf(94.5f, 1134.0f / (float)n), seg = passo - 10.0f;
  char s[32];
  for (int i = 1; i <= n; i++) {
    GfxRect c = { 96.0f + passo * (float)(i - 1), y, seg, 12.0f };
    float cheio = tuClamp01(pChega.x * (float)n * 1.2f - (float)i);
    tuCorTok(c, .5f, ajustes_vidro() ? NV_C_GLASS_SEG_ON : NV_C_SOLID_SEG_ON, a);
    if (i <= meu) gfx_cor(c, .5f, r, g, b, a * cheio);
    if (n > 20 && i % 5) continue;
    snprintf(s, sizeof s, "%d", i);
    linhaTrava(TU_TXT_BODY, s, c.x + seg * .5f - txt_largura(TU_TXT_BODY, s) * .5f, y + 38, 60, i <= meu ? NV_C_GLASS_FG : NV_C_GLASS_FG_66, a);
  }
  for (int k = 0; k < t->n; k++) {
    const TravaMembro *m = &t->m[k];
    if (m->estado == TRAVA_SAIU) continue;
    int e = m->t == temp ? m->e : 0;
    if (e > n) e = n;
    float x = 96.0f + passo * (float)(e > 0 ? e - 1 : 0) + seg * .5f - 26.0f + empilha[e];
    empilha[e] += 40.0f;
    rostoMembroTrava((GfxRect){ x, y - 66, 52, 52 }, m, (m->estado == TRAVA_CONVIDADO || !m->e ? .58f : 1.f) * a);
  }
  snprintf(s, sizeof s, i18n("Temporada %d"), temp);
  linhaTrava(TU_TXT_BODY_L, s, 96.0f + passo * (float)n + 16, y + 6, 300, NV_C_GLASS_FG_66, a);
}

static void tpCartao(GfxRect r, const Trava *t, float f, float a) {
  char meta[256], frase[384];
  float k = 1 + .025f * f, rr, gg, bb, tom = (float)ajustes_tinta_foco() / 255.0f;
  int idx = cat_indice_por_imdb(t->serie), tipo;
  const CatItem *ci = idx >= 0 ? cat_item(idx) : NULL;
  const char *arte = ci && ci->backdrop[0] ? ci->backdrop : t->poster[0] ? t->poster : ci ? ci->poster : "";
  unsigned tinta = f > .5f ? (tom < .5f ? NV_C_GLASS_TINTA : NV_C_ACCENT_INK) : NV_C_GLASS_FG, tinta2 = f > .5f ? tinta : NV_C_GLASS_FG_66;
  gfx_transformar(r.x + r.w * .5f, r.y + r.h * .5f, k, 0, 0);
  tuCorTok(r, 28.0f / r.h, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, a * (1 - f));
  if (f > .005f) {
    acentoRGB(&rr, &gg, &bb);
    gfx_sombra_caixa_sob(r, 28.0f, 0, 14, 34, NV_C_FLOW00_SHADOW, a * f);
    gfx_cor(r, 28.0f / r.h, rr, gg, bb, a * f);
  }
  arteTrava((GfxRect){ r.x + 20, r.y + 27, 220, 150 }, arte, 18, a);
  float x = r.x + 264, w = r.w - 288;
  tpMeta(t, meta, sizeof meta);
  tipo = tpFrase(t, frase, sizeof frase);
  linhaTrava(TU_TXT_TITLE, t->titulo[0] ? t->titulo : t->serie, x, r.y + 48, w, tinta, a);
  linhaTrava(TU_TXT_CAPTION, meta, x, r.y + 86, w, tinta2, a);
  for (int i = 0, j = 0; i < t->n && j < 3; i++) {
    if (t->m[i].estado == TRAVA_SAIU) continue;
    rostoMembroTrava((GfxRect){ x + 44.0f * (float)j++, r.y + 128, 38, 38 }, &t->m[i], a);
    if (j == 3 || i == t->n - 1) x += 44.0f * (float)j + 10;
  }
  int espera = tipo == TRAVA_FRASE_ATRAS || tipo == TRAVA_FRASE_ESPERA_UM || tipo == TRAVA_FRASE_ESPERA_VARIOS;
  linhaTrava(TU_TXT_CAPTION, frase, x, r.y + 147, r.x + r.w - 20 - x, f > .5f ? tinta : espera ? NV_C_STATUS_YELLOW : NV_C_GLASS_FG_88, a);
  gfx_sem_transformar();
}

void travaui_perfil_desenhar(float x, float y, float w, float h, float a) {
  static char dono;
  int ix[TRAVA_MAX], n = nTravasDoPerfil(ix), foco = !tela, ptr = foco && a > .5f, infantil = ativoInfantil();
  float dy, u = tpK(0, &dy);
  char s[384];
  (void)y; (void)h;
  gfx_recorte(0, 0, NV_TELA_W, NV_TELA_H);
  f07_cena_desenhar(&pCena, pCenaUrl, 1.05f, pDt, a);
  gfx_recorte(0, 0, NV_TELA_W, 1032.0f);
  linhaTrava(TU_TXT_DISPLAY, i18n("Travas"), x, 86 + dy, 900, NV_C_GLASS_FG_66, a * u);
  if (!n) {
    int podeNova = travaui_disponivel() && !infantil;
    u = tpK(1, &dy);
    linhaTrava(F00_TXT(HERO), infantil ? i18n("Perfil infantil não usa travas de série") : podeNova ? i18n("Veja uma série no mesmo ritmo") : i18n("Uma trava precisa de duas pessoas"), x, 156 + dy, 1500, NV_C_GLASS_FG, a * u);
    if (infantil) return;
    txt_bloco_corta(TU_TXT_TITLE, podeNova ? i18n("Escolha uma série e um amigo. Quem passar na frente espera o outro.")
                                           : i18n("Adicione um amigo ou use outro perfil desta TV."),
                    GFX_TOK_BYTES(NV_C_GLASS_FG), x, 206 + dy, 1200, 38, GFX_TOK_A(NV_C_GLASS_FG_66) * a * u, 2);
    u = tpK(2, &dy);
    float bw = tpBotao(x, 330 + dy, podeNova ? i18n("Nova trava") : i18n("Adicionar pessoas"), podeNova ? "aj_plus" : "aj_user-plus", foco_vivo(&dono, 90, foco), a * u);
    if (ptr) ponteiro_alvo(x, 330, bw, 64, ptrTpCartao, ptrTpAgir, -1, 0);
    return;
  }
  const Trava *t = trava_i(ix[pVis < n ? pVis : n - 1]);
  float ta = a * pTexto.x;
  u = tpK(1, &dy);
  tpFrase(t, s, sizeof s);
  linhaTrava(F00_TXT(HERO), s, x, 156 + dy, 1500, NV_C_GLASS_FG, ta * u);
  { char meta[256];
    tpMeta(t, meta, sizeof meta);
    snprintf(s, sizeof s, "%s · %s", t->titulo[0] ? t->titulo : t->serie, meta);
    linhaTrava(TU_TXT_TITLE, s, x, 212 + dy, 1500, NV_C_GLASS_FG_88, ta * u); }
  u = tpK(2, &dy);
  tpTrilho(t, 370 + dy, ta * u);
  { float bx = x;
    static const char *const R[2] = { "Assistir", "Opções" }, *const I[2] = { "aj_play", "aj_ellipsis" };
    for (int i = 0; i < 2; i++) {
      float bw = tpBotao(bx, TP_BTN_Y + dy, i18n(R[i]), I[i], foco_vivo(&dono, 80 + i, foco && pLinha && pBtn == i), a * u);
      if (ptr) ponteiro_alvo(bx, TP_BTN_Y, bw, 64, NULL, ptrTpBotao, i, 0);
      bx += bw + 14;
    } }
  u = tpK(3, &dy);
  for (int i = 0; i < tpTotal(n); i++) {
    GfxRect r = { x + TP_PASSO * (float)i - pRol.x, TP_CARTAO_Y + dy, TP_CARTAO_W, TP_CARTAO_H };
    float f = foco_vivo(&dono, i, foco && !pLinha && pFoco == i);
    if (r.x > NV_TELA_W || r.x + r.w < 0) continue;
    if (i < n) tpCartao(r, trava_i(ix[i]), f, a * u);
    else {
      GfxRect c = { r.x, r.y, 300, r.h };
      float rr, gg, bb, tom = anim_mistura(243.0f, (float)ajustes_tinta_foco(), f) / 255.0f;
      gfx_transformar(c.x + 150, c.y + c.h * .5f, 1 + .025f * f, 0, 0);
      tuCorTok(c, 28.0f / c.h, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, a * u * (1 - f));
      acentoRGB(&rr, &gg, &bb);
      if (f > .005f) gfx_cor(c, 28.0f / c.h, rr, gg, bb, a * u * f);
      TxtLinha l = txt_linha_corta(TU_TXT_TITLE, i18n("Nova trava"), 255, 255, 255, 255, 220);
      float tx = c.x + (c.w - (float)l.w - 40) * .5f;
      gfx_icone((GfxRect){ tx, c.y + c.h * .5f - 14, 28, 28 }, "aj_plus", tom, tom, tom, a * u);
      txt_desenhar_tom(l, tx + 40, c.y + (c.h - l.h) * .5f, tom, tom, tom, a * u);
      gfx_sem_transformar();
      r = c;
    }
    if (ptr) ponteiro_alvo(r.x, r.y, r.w, r.h, ptrTpCartao, ptrTpAgir, i, 0);
  }
  (void)w;
}
