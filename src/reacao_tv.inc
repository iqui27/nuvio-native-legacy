// COMO FOI? NO PLAYER DA TV (Fluxo 11, 26/12/2026). Incluido por reacao.c. A mesma pergunta, as
// mesmas notas e envios; aqui so o desenho nasce da Ilha e as setas andam por linhas.
static struct { int lin; FtvMola m[20]; float nota; Uint32 t; } rtv;   // lin: 0 cartoes, 1 estrelas, 2 agora nao
static void rtvZerar(void) { memset(&rtv, 0, sizeof rtv); }
static int rtvLigada(void) { return !c.modoDetalhe && !c.modoPainel && player_osd_novo() && layout_tv_ativo(); }
static int rtvEp(void) { return strchr(c.alvo, ':') != NULL; }
static void rtvDepois(void) {
  if (respondeAmigo() && c.nome[0]) { c.passo = 1; c.foco = 0; c.estrelas = 0; }
  else { c.passo = 2; c.estrelas = 0; c.tagFoco = rtvEp() ? 0 : TAG_N; c.desfazerFoco = 0; }
  memset(rtv.m, 0, sizeof rtv.m); c.desde = ultimoAgora;
}
static int rtvTecla(SDL_Keycode k, int ok) {
  c.desde = ultimoAgora;
  if (c.passo == 1) {
    if (k == SDLK_UP && c.foco > 0) c.foco--;
    else if (k == SDLK_DOWN && c.foco < 2) c.foco++;
    else if (ok) escolherMensagem();
    return 1;
  }
  if (c.passo == 2 && rtvEp()) {
    if (k == SDLK_LEFT && c.tagFoco < TAG_N && c.tagFoco % 3 > 0) c.tagFoco--;
    else if (k == SDLK_RIGHT && c.tagFoco < TAG_N && c.tagFoco % 3 < 2 && c.tagFoco + 1 < TAG_N) c.tagFoco++;
    else if (k == SDLK_UP) { if (c.tagFoco == TAG_N) c.tagFoco = TAG_N - 3; else if (c.tagFoco >= 3) c.tagFoco -= 3; }
    else if (k == SDLK_DOWN) c.tagFoco = c.tagFoco + 3 < TAG_N ? c.tagFoco + 3 : TAG_N;
    else if (ok) return 0;   // marcar e salvar: o caminho de sempre
    return 1;
  }
  if (c.passo == 2) {
    if (k == SDLK_UP) c.desfazerFoco = 1;
    else if (k == SDLK_DOWN) c.desfazerFoco = 0;
    else if (ok) { if (c.desfazerFoco) ilhaacao_botao(1); c.aberto = 0; }
    return 1;
  }
  if (k == SDLK_UP && rtv.lin > 0) { rtv.lin--; c.estrelas = rtv.lin == 1; }
  else if (k == SDLK_DOWN && rtv.lin < 2) {
    rtv.lin++; c.estrelas = rtv.lin == 1;
    if (c.estrelas && !c.nota) c.nota = reacao_nota(c.alvo) ? reacao_nota(c.alvo) : reacao_nota_trakt(VALOR[c.foco]);
  } else if (rtv.lin == 1 && (k == SDLK_LEFT || k == SDLK_RIGHT)) { if (k == SDLK_LEFT && c.nota > 1) c.nota--; if (k == SDLK_RIGHT && c.nota < 10) c.nota++; }
  else if (rtv.lin == 0 && k == SDLK_LEFT) { if (c.foco > 0) c.foco--; }
  else if (rtv.lin == 0 && k == SDLK_RIGHT) { if (c.foco < 2) c.foco++; }
  else if (ok) {
    if (rtv.lin == 2) { c.aberto = 0; return 1; }
    if (rtv.lin == 0) c.nota = reacao_nota_trakt(VALOR[c.foco]);
    confirmarNota(c.nota);
    rtvDepois();
  }
  return 1;
}
static float rtvAltura(void) { return c.passo == 1 ? 12 + 3 * 64 + 28 : c.passo == 2 ? (rtvEp() ? 12 + 5 * 64 + 12 + 64 + 28 : 12 + 100 + 2 * 64 + 28) : 358.0f; }
static void rtvPtCartao(int i, int b) { (void)b; rtv.lin = 0; c.estrelas = 0; ponteiroResposta(i, 0); }
static void rtvPtNota(int n, int b) { rtv.lin = 1; ponteiroNota(n, b); }
static void rtvPtNao(int i, int b) { (void)i; (void)b; rtv.lin = 2; c.estrelas = 0; }
static void rtvPtLinha(int i, int b) { (void)b; c.foco = i; }
static void rtvLinha(GfxRect r, const char *ic, const char *s, const char *val, float f, float a) {
  float cy = r.y + r.h * .5f;
  ftv_item_ini(r, f); ftv_linha(r, 24, f, a);
  ftv_icone(ic, r.x + 22, cy, 28, f, 1, a); ftv_texto(TXT_V2_LN, i18n(s), r.x + 72, cy, 420, 0, f, 1, a);
  if (val) ftv_texto(TXT_G22M, val, r.x + r.w - 22, cy, 260, 1, f, .66f, a);
  ftv_item_fim();
}
// Cinco estrelas que enchem ate a nota, com meia estrela.
static void rtvEstrelas(float dir, float yc, float nota, float tam, float f, float a) {
  float x = dir - 5 * tam - 4 * 8, t = ftv_tinta(f) / 255.0f;
  for (int i = 0; i < 5; i++, x += tam + 8) {
    float e = anim_clamp((nota - 2 * i) * .5f, 0, 1); GfxRect r = { x, yc - tam * .5f, tam, tam };
    gfx_icone(r, "pl_star", t, t, t, .50f * a);
    if (e > .01f) { GfxRecorteAnt rec = gfx_recorte_dentro(x, r.y - 4, tam * e, tam + 8); gfx_icone(r, "pl_star-f", t, t, t, a); gfx_recorte_voltar(rec); }
  }
}
static void corpoReacaoTv(GfxRect g, float a, void *u) {
  static const char *const IC[3] = { "pl_thumbs-up", "pl_meh", "pl_thumbs-down" };
  float X = g.x + g.w - 760, y = g.y + 12, dt; Uint32 t = SDL_GetTicks(); int pt = c.aberto && !c.escrevendo && a > .9f && ponteiro_ativo();
  (void)u;
  dt = rtv.t && t - rtv.t < 200 ? (t - rtv.t) / 1000.0f : .016f; if (dt > .05f) dt = .05f; rtv.t = t;
  rtv.nota = ajustes_animacoes_reduzidas() ? (float)c.nota : anim_mola(rtv.nota, (float)c.nota, dt, 16.0f);
  if (c.passo == 1) {
    static const char *const IM[3] = { "aj_send", "aj_sliders-horizontal", "aj_x" };
    for (int i = 0; i < 3; i++, y += 64) { GfxRect r = { X + 28, y, 704, 64 }; ftv_foco(&rtv.m[i], c.foco == i, dt); if (pt) ponteiro_alvo(r.x, r.y, r.w, r.h, rtvPtLinha, NULL, i, 0); rtvLinha(r, i == 1 ? "aj_captions" : IM[i], ROTULO_MSG[i], NULL, rtv.m[i].x, a); }
  } else if (c.passo == 2 && rtvEp()) {
    int cheio = 0; for (unsigned b = c.tags; b; b >>= 1) cheio += b & 1u;
    for (int pass = 0; pass < 2; pass++) for (int i = 0; i < TAG_N; i++) {
      GfxRect r = { X + 28 + (i % 3) * 239, y + (i / 3) * 64, 226, 54 }; int on = (c.tags >> TAG_ORDEM[i]) & 1; float f, cy = r.y + 27, w;
      if ((i == c.tagFoco) != pass) continue;
      ftv_foco(&rtv.m[i], i == c.tagFoco, dt); f = rtv.m[i].x;
      if (pt) ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroTag, NULL, i, 0);
      ftv_item_ini(r, f); ftv_cartao(r, 27, f, 4, a);
      if (on && (f < .99f || ajustes_player_foco == 2)) gfx_cor(r, .5f, 1, 1, 1, .18f * a * (ajustes_player_foco == 2 ? 1 : 1 - anim_clamp(f, 0, 1)));   // em foco no Claro, quem diz e o visto
      w = fminf((float)txt_largura(TXT_G22M, i18n(TAGS[TAG_ORDEM[i]])), on ? 160 : 194);
      if (on) ftv_icone("pl_check", r.x + 113 - w * .5f - 17, cy, 22, f, 1, a);
      ftv_texto(TXT_G22M, i18n(TAGS[TAG_ORDEM[i]]), r.x + 113 + (on ? 13 : 0), cy, on ? 164 : 200, 2, f, on ? 1 : cheio >= 3 ? .44f : .86f, a);
      ftv_item_fim();
    }
    y += 5 * 64;
    gfx_cor((GfxRect){ X + 36, y + 4, 688, 1 }, 0, 1, 1, 1, .08f * a); y += 12;
    { GfxRect r = { X + 28, y, 704, 64 }; ftv_foco(&rtv.m[TAG_N], c.tagFoco == TAG_N, dt); if (pt) ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroTag, NULL, TAG_N, 0);
      rtvLinha(r, "pl_check", "Salvar avaliação", NULL, rtv.m[TAG_N].x, a); rtvEstrelas(r.x + r.w - 22, y + 32, rtv.nota, 26, rtv.m[TAG_N].x, a); }
    y += 64;
  } else if (c.passo == 2) {
    gfx_cor((GfxRect){ X + 36, y + 10, 72, 72 }, .5f, 1, 1, 1, .12f * a); ftv_icone("pl_check", X + 54, y + 46, 36, 0, 1, a);
    ftv_texto(TXT_G28B, i18n("Avaliação salva"), X + 128, y + 46, 330, 0, 0, 1, a); rtvEstrelas(X + 724, y + 46, rtv.nota, 30, 0, a); y += 100;
    for (int i = 0; i < 2; i++, y += 64) { GfxRect r = { X + 28, y, 704, 64 }; ftv_foco(&rtv.m[i], c.desfazerFoco == !i, dt); if (pt) ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroDesfazer, NULL, !i, 0); rtvLinha(r, i ? "aj_x" : "pl_rotate-ccw", i ? "Fechar" : "Desfazer", NULL, rtv.m[i].x, a); }
  } else {
    float grupo = 0;
    for (int i = 0; i < 3; i++) { ftv_foco(&rtv.m[i], rtv.lin == 0 && c.foco == i, dt); if (rtv.m[i].x > grupo) grupo = rtv.m[i].x; }
    for (int pass = 0; pass < 2; pass++) for (int i = 0; i < 3; i++) {
      GfxRect r = { X + 28 + i * 239, y, 226, 170 }; float f = rtv.m[i].x, F = anim_clamp(f, 0, 1), s;
      if ((rtv.lin == 0 && c.foco == i) != pass) continue;
      if (pt) ponteiro_alvo(r.x, r.y, r.w, r.h, rtvPtCartao, NULL, i, 0);
      ftv_item_ini(r, f); ftv_cartao(r, 24, f, 5, a);
      s = 56 + 8 * f;   // o polegar cresce com o foco; para baixo desce, para cima sobe
      ftv_icone(IC[i], r.x + 113 - s * .5f, r.y + 62 + (i == 0 ? -4 : i == 2 ? 4 : 0) * F, s, f, .92f, a);
      ftv_texto(TXT_V2_LN_B, i18n(ROTULO[i]), r.x + 113, r.y + 128, 206, 2, f, 1, a);
      ftv_item_fim();
    }
    y += 182; gfx_cor((GfxRect){ X + 36, y, 688, 1 }, 0, 1, 1, 1, .08f * a); y += 12;
    { GfxRect r = { X + 28, y, 704, 64 }; float f, ini = r.x + r.w - 22 - 5 * 30 - 32; char v[16]; int n = c.nota;
      ftv_foco(&rtv.m[3], rtv.lin == 1, dt); f = rtv.m[3].x;
      rtvLinha(r, "pl_star", "Dar uma nota", NULL, f, a); rtvEstrelas(r.x + r.w - 22, y + 32, rtv.nota, 30, f, a);
      if (rtv.lin == 1 && n) { snprintf(v, sizeof v, "%d.%d", n / 2, n % 2 ? 5 : 0); plrui_decimal(v); ftv_texto(TXT_V2_LN_B, v, ini - 18, y + 32, 80, 1, f, 1, a); }
      if (pt) { ponteiro_alvo(r.x, r.y, ini - r.x - 8, r.h, rtvPtNota, NULL, n ? n : 8, 0); for (int i = 0; i < 10; i++) ponteiro_alvo(ini + i * 19, r.y, 19, r.h, rtvPtNota, NULL, i + 1, 0); } }
    y += 64;
    { GfxRect r = { X + 28, y, 704, 64 }; ftv_foco(&rtv.m[4], rtv.lin == 2, dt); if (pt) ponteiro_alvo(r.x, r.y, r.w, r.h, rtvPtNao, NULL, 0, 0); rtvLinha(r, "aj_x", "Agora não", NULL, rtv.m[4].x, a); }
    y += 64;
  }
  // Quanto falta para a pergunta sair sozinha.
  if (c.aberto && !c.escrevendo) { float k = anim_clamp(1.f - (float)(ultimoAgora - c.desde) / REACAO_TIMEOUT_MS, 0, 1); gfx_cor((GfxRect){ X + 36, g.y + g.h - 14, 688, 4 }, .5f, 1, 1, 1, .10f * a); if (k > .01f) gfx_cor((GfxRect){ X + 36, g.y + g.h - 14, 688 * k, 4 }, .5f, 1, 1, 1, .60f * a); }
}
static void rtvPedir(void) {
  static char tit[260]; PlrIlhaPedido p; int t, e; char sub[180] = "";
  if (!c.aberto) return;
  if (rtvEp() && sscanf(strchr(c.alvo, ':'), ":%d:%d", &t, &e) == 2) { char z[24]; snprintf(z, sizeof z, i18n("T%d E%d"), t, e); snprintf(sub, sizeof sub, "%s", z); }
  else snprintf(sub, sizeof sub, "%.170s", c.titulo);
  if (c.passo == 1) snprintf(tit, sizeof tit, i18n("Mandar uma mensagem para %s?"), c.nome);
  else snprintf(tit, sizeof tit, "%s  \xc2\xb7  %s", i18n(c.passo == 2 && rtvEp() ? "O que ficou com você?" : rtvEp() ? "Como foi este episódio?" : "Valeu a sessão?"), sub);
  memset(&p, 0, sizeof p);
  p.direita = tit; p.cabFontes = 1; p.semFim = 1; p.aberta = 1; p.video = 1; p.w = 760; p.h = rtvAltura(); p.corpo = corpoReacaoTv;
  plrilha_pedir(&p);
}
