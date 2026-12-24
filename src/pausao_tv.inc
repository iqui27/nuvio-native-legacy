// PAINEL DE PAUSA NA TV (Fluxo 11, versao final de 24/12/2026). Incluido por
// pausao.c: mesmos estados, mesmos dados, outra tela. Medidas em 1920 x 1080.
// A barra e os tempos sao os do OSD (player.c, osdnTrilho): nao mudam de lugar
// quando o painel entra. Foco sem contorno: superficie, tamanho e sombra.
#define PTV_CMAX 5
typedef struct { float x, v; } PtvM;
static struct {
  PtvM ac[PAC_N], el[PTV_CMAX], se, co, com;
  Uint32 t;
  int k, kAnt, zona, dir;
} ptv;
static int elIdx, nEl, elTemFolha;

static int ptvAtivo(void) { return layout_tv_ativo() && !telefoneui_ativo() && NV_TELA_W - 192.0f >= 1280.0f; }
// 0..1: quanto a tela Ambiente tomou o lugar da ficha.
static float ptvAmb(void) { return ambOverride < 0 ? 0.0f : ambAlfa; }
float pausao_alfa_barra(void) { return ptvAtivo() ? anim * (1.0f - ptvAmb()) : 0.0f; }

// As setas andam entre quatro lugares: acoes, Sense, elenco e comentario.
static int ptvTecla(SDL_Keycode k) {
  int ok = k == SDLK_RETURN || k == SDLK_KP_ENTER;
  if (ptvAmb() > 0.3f && (ok || k == SDLK_LEFT || k == SDLK_RIGHT || k == SDLK_UP || k == SDLK_DOWN)) {
    ambOverride = -1;            // qualquer tecla traz a ficha de volta
    return PAUSAO_INTERNO;
  }
  if (elFoco && nEl <= 0) elFoco = 0;
  if (elFoco) {
    if (k == SDLK_RIGHT) { if (elIdx + 1 < nEl) elIdx++; }
    else if (k == SDLK_LEFT) { if (elIdx > 0) elIdx--; else if (temSense) { elFoco = 0; senseFoco = 1; } }
    else if (k == SDLK_UP) { if (ultimoNCom > 1) { elFoco = 0; comFoco = 1; if (comManual < 0) comManual = comAtualVisivel; } }
    else if (k == SDLK_DOWN) elFoco = 0;
    else if (ok) return elTemFolha ? PAUSAO_NESTE : PAUSAO_INTERNO;
    else return -1;
    return PAUSAO_INTERNO;
  }
  if (comFoco) {
    if (k == SDLK_DOWN) { comFoco = 0; elFoco = nEl > 0; comManual = comAtualVisivel; return PAUSAO_INTERNO; }
    if (k == SDLK_UP) return PAUSAO_INTERNO;
    return -1;
  }
  if (senseFoco) {
    if (k == SDLK_DOWN) { senseFoco = 0; return PAUSAO_INTERNO; }
    if (k == SDLK_RIGHT) { if (nEl > 0) { senseFoco = 0; elFoco = 1; elIdx = 0; } else if (ultimoNCom > 1) { senseFoco = 0; comFoco = 1; } return PAUSAO_INTERNO; }
    if (k == SDLK_LEFT || k == SDLK_UP) return PAUSAO_INTERNO;
    return -1;
  }
  if (k == SDLK_UP) {
    int direita = acaoIdx >= 3 || !temSense;
    if (direita && nEl > 0) { elFoco = 1; elIdx = acaoIdx >= 3 ? acaoIdx - 3 : 0; if (elIdx >= nEl) elIdx = nEl - 1; }
    else if (direita && ultimoNCom > 1) { comFoco = 1; if (comManual < 0) comManual = comAtualVisivel; }
    else if (temSense) senseFoco = 1;
    return PAUSAO_INTERNO;
  }
  if (k == SDLK_DOWN) return PAUSAO_INTERNO;
  return -1;
}

static void ptvTexto(TxtEstilo e, const char *s, float x, float yc, float max, int al, int tom, float a) {
  TxtLinha n, l;
  if (!s || !s[0] || a < 0.004f) return;
  n = txt_linha_corta(e, s, 0, 0, 0, 255, max); l = txt_linha_corta(e, s, tom, tom, tom, 255, max);
  if (al) x -= (float)l.w * (al == 2 ? 0.5f : 1.0f);
  if (tom > 100) txt_desenhar_alpha(n, x, yc - (float)l.h * 0.5f + 1.5f, a * 0.40f);
  txt_desenhar_alpha(l, x, yc - (float)l.h * 0.5f, a);
}
static void ptvElFocar(int i, int b) { (void)b; if (visivel && i < nEl) { elFoco = 1; elIdx = i; senseFoco = comFoco = 0; } }
static void ptvElAtivar(int i, int b) { ptvElFocar(i, b); if (visivel && elTemFolha) acaoPendente = PAUSAO_NESTE; }

static float ptvM = 96.0f;   // margem da barra: as duas colunas seguem as pontas dela
#define PTV_DIR (NV_TELA_W - ptvM - 784.0f)
#define PTV_ESQ_W (PTV_DIR - 36.0f - ptvM)
static void ptvComentario(int i, float dx, float a) {
  PcComentario cm;
  char b[160];
  if (a < 0.004f || !pausacom_obter(i, &cm)) return;
  sinopse_bloco_corta(TXT_G22M, cm.texto, 243, 242, 239, PTV_DIR + dx, 556.0f, 784.0f, 32.0f, a, 2);
  { float x = PTV_DIR + dx;
    if (cm.nota > 0) { snprintf(b, sizeof b, "%d/10", cm.nota); ptvTexto(TXT_LOG_19B, b, x, 645.0f, 100, 0, 243, a); x += (float)txt_largura(TXT_LOG_19B, b) + 14.0f; }
    { char c[40]; snprintf(c, sizeof c, i18n("%d curtidas"), cm.curtidas);
      snprintf(b, sizeof b, "%s  \xc2\xb7  %s  \xc2\xb7  Trakt", cm.autor, c); }
    ptvTexto(TXT_G18M, b, x, 645.0f, 560, 0, 243, a * 0.66f); }
}

static void ptvDesenhar(Uint32 agora, const PausaoCena *cena) {
  const CatItem *c;
  static const float vp[] = { 0.0f, 0.24f, 0.55f, 1.0f };
  float dt = ptv.t && agora - ptv.t < 200 ? (float)(agora - ptv.t) / 1000.0f : 0.016f, q, a, w = NV_TELA_W, xr;
  const char *marca, *sin;
  GLuint logo;
  int i, nCom, red = anim_politica_reduzida;
  ptv.t = agora;
  ptvM = cena && cena->margem > 0.0f ? cena->margem : 96.0f;
  xr = w - ptvM;
  if (dt > 0.05f) dt = 0.05f;
  if (anim <= 0.004f) return;
  if (visivel) ponteiro_alvo(0, 0, w, NV_TELA_H, ponteiroFicha, ponteiroFichaRetomar, 0, 0);
  i = cat_indice_vivo(idxItem, idItem);
  if (i < 0) return;
  idxItem = i;
  c = cat_item(idxItem);
  if (!c) return;
  q = ptvAmb();
  if (q > 0.004f && c->backdrop[0]) {
    const char *arte = artehero_url(c);
    GLuint t = arte && arte[0] ? tex_obter_hero(arte) : 0;
    if (t) {
      gfx_tex_aspect_atual = tex_aspecto(arte);
      gfx_card_forcar_cover_atual = 1.0f;
      gfx_rect((GfxRect){ 0, 0, w, NV_TELA_H }, t, GFX_CARD, 0, 0, 0, 0.0f, 1, 1, 1, q * anim);
      gfx_card_forcar_cover_atual = 0.0f; gfx_tex_aspect_atual = 0.0f;
    }
  }
  a = anim * (1.0f - q);
  // Um veu leve na tela e um so degrade embaixo: sem manchas sobre a cena.
  gfx_cor((GfxRect){ 0, 0, w, NV_TELA_H }, 0, 0, 0, 0, (ajustes_vidro() ? 0.20f : 0.30f) * a);
  { unsigned vc[4] = { 0, (unsigned)(0.24f * a * 255), (unsigned)(0.72f * a * 255), (unsigned)(0.88f * a * 255) };
    gfx_degrade((GfxRect){ 0, 330, w, NV_TELA_H - 330.0f }, 0, 0, 4, vp, vc); }
  if (q > 0.004f) gfx_veu_css((GfxRect){ 0, 680, w, NV_TELA_H - 680.0f }, 0, 1.0f, 1.0f, 0.70f * q * anim);

  if (visivel && !(cena && cena->temAviso)) { PlrIlhaPedido p;
    memset(&p, 0, sizeof p); p.icone = "pl_pause-f"; p.texto = i18n("Pausado"); plrilha_pedir(&p); }

  { float sobe = red ? 0.0f : 16.0f * (1.0f - anim), yLogo, lw = 0, lh = 0, desce = 338.0f * q, aL = anim;
    // --- a obra ------------------------------------------------------------
    marca = artehero_logo_sessao(c);
    logo = marca ? tex_obter_larg_qualquer(marca, 420) : 0;
    if (logo) {
      float ar = tex_aspecto(marca);
      lw = 384.0f; lh = ar > 0.0f ? lw / ar : 64.0f;
      if (lh > 104.0f) { lh = 104.0f; lw = lh * ar; }
    } else lh = 60.0f;
    { // Filme com varias notas ganha uma linha so para elas; o episodio cabe numa.
      int cru[EX_NFONTES], f; unsigned char querer[EX_NFONTES]; NotasPlano notas; char meta[200], ano[64]; float x = ptvM, yM, nw;
      memset(cru, 0, sizeof cru); memset(&notas, 0, sizeof notas);
      for (f = 0; f < EX_NFONTES; f++) querer[f] = epEp > 0 ? ajustes_nota_episodio(f) : ajustes_nota_titulo(f);
      if (ajustes_pausa_notas()) {
        if (epEp > 0) { int k; for (k = 0; k < cat_n_episodios(idxItem); k++) { const CatEp *ep = cat_episodio(idxItem, k);
          if (ep && ep->temporada == epTemp && ep->episodio == epEp) { cru[EX_IMDB] = ep->notaImdb; cru[EX_TMDB] = ep->nota * 10; break; } } }
        else { ExResumo r;
          if (idItem[0] && extras_resumo_obter(idItem, &r)) for (f = 0; f < EX_NFONTES; f++) cru[f] = r.cru[f];
          if (!cru[EX_IMDB] && ajustes_mdblist_fonte(EX_IMDB) && c->imdb[0]) cru[EX_IMDB] = imdbnota_obter(c->imdb, c->nota, !strcmp(c->tipo, "series")); }
        notasui_modo_icone(1); notasui_planejar(&notas, cru, PTV_ESQ_W, 0.0f, querer); nw = notas.n > 0 ? notasui_plano_largura(&notas, 24.0f) : 0.0f; notasui_modo_icone(0);
      } else nw = 0.0f;
      { const char *s = strstr(c->meta, " \xc2\xb7 "); int n = s ? (int)(s - c->meta) : (int)strlen(c->meta); snprintf(ano, sizeof ano, "%.*s", n > 60 ? 60 : n, c->meta); }
      snprintf(meta, sizeof meta, "%s", epLinha[0] ? epLinha : ano);
      { float mw = fminf((float)txt_largura(TXT_ILHA_ITEM, meta), 560.0f), aw = epLinha[0] && ano[0] ? (float)txt_largura(TXT_G22M, ano) + 20.0f : 0.0f;
        int duas = nw > 0.0f && mw + aw + 24.0f + nw > PTV_ESQ_W;
        yM = duas ? 624.0f : 668.0f;
        ptvTexto(TXT_ILHA_ITEM, meta, x, yM + sobe, 560, 0, 243, a);
        if (aw > 0.0f) ptvTexto(TXT_G22M, ano, x + mw + 20.0f, yM + sobe, 200, 0, 243, a * 0.66f);
        if (nw > 0.0f) { notasui_modo_icone(1); notasui_desenhar_linha_vao(&notas, duas ? x : x + mw + aw + 24.0f, (duas ? 668.0f : yM) + sobe, 24.0f, a); notasui_modo_icone(0); }
        yLogo = yM - 14.0f - 24.0f - lh; }
    }
    if (logo) gfx_rect((GfxRect){ ptvM, yLogo + sobe + desce, lw, lh }, logo, tex_marca_escura(marca) ? GFX_MARCA : GFX_TEXTO, 0, 0, 0, 0, .95f, .95f, .97f, aL);
    else ptvTexto(TXT_TITULO2, c->titulo, ptvM, yLogo + lh * 0.5f + sobe + desce, 800, 0, 250, aL);
    sin = epSinopse[0] ? epSinopse : c->sinopse;
    if (sin[0]) sinopse_bloco_corta(TXT_V2_24, sin, 243, 242, 239, ptvM, 698.0f + sobe, PTV_ESQ_W, 32.0f, a * 0.88f, 2);

    // --- Nuvio Sense: em repouso, uma linha; a superficie nasce no foco -----
    temSense = 1;
    anim_mola_exata(&ptv.se.x, &ptv.se.v, visivel && senseFoco ? 1.0f : 0.0f, dt, 22.0f, senseFoco ? 0.72f : 1.0f);
    { float f = anim_clamp(ptv.se.x, 0, 1), sw = PTV_ESQ_W, x = ptvM + 20.0f * f, y = 790.0f + sobe - 2.5f * f, g = 5.0f * ptv.se.x;
      TxtLinha nm = txt_linha(TXT_G21B, i18n("Nuvio Sense"), 255, 255, 255, 255);
      plrui_foco_cinza((GfxRect){ ptvM - g, y - g, sw + 2 * g, 52.0f + 2 * g }, 26.0f + g, a * f);
      gfx_icone((GfxRect){ x, y + 13.0f, 26, 26 }, "aj_droplet", .54f, .83f, 1, a);
      txt_desenhar_alpha(nm, x + 40.0f, y + 26.0f - (float)nm.h * 0.5f, a);
      ptvTexto(TXT_G18M, i18n("Pergunte ou peça uma ação"), x + 58.0f + (float)nm.w, y + 26.0f, 420, 0, 228, a);
      if (f > 0.01f) gfx_icone((GfxRect){ ptvM + sw - 34.0f, y + 16.0f, 20, 20 }, "pl_chevron-right", 1, 1, 1, a * f);
      if (visivel) ponteiro_alvo(ptvM, y, sw, 52.0f, ponteiroSense, ativarSense, 0, 0); }

    // --- comentario do Trakt -------------------------------------------------
    nCom = comProntos ? pausacom_n() : 0;
    if (nCom <= 1) { comFoco = 0; comManual = -1; }
    ultimoNCom = nCom;
    anim_mola_exata(&ptv.co.x, &ptv.co.v, visivel && comFoco ? 1.0f : 0.0f, dt, 22.0f, 1.0f);
    if (nCom > 0) {
      Uint32 t = agora - comT0;
      int k = comManual >= 0 && comManual < nCom ? comManual : (int)((t / PAUSAO_COM_MS) % (Uint32)nCom);
      comAtualVisivel = k;
      if (ptv.k != k) { ptv.kAnt = ptv.k; ptv.k = k; ptv.dir = k > ptv.kAnt || (k == 0 && ptv.kAnt == nCom - 1) ? 1 : -1; ptv.com.x = 0; ptv.com.v = 0; }
      anim_mola_exata(&ptv.com.x, &ptv.com.v, 1.0f, dt, 18.0f, 1.0f);
      plrui_foco_cinza((GfxRect){ PTV_DIR - 24.0f, 540.0f + sobe, 832.0f, 136.0f }, 24.0f, a * ptv.co.x);
      if (ptv.com.x < 0.95f && ptv.kAnt < nCom) ptvComentario(ptv.kAnt, -12.0f * ptv.dir * ptv.com.x, a * anim_clamp(1.0f - ptv.com.x * 1.7f, 0, 1));
      ptvComentario(k, 12.0f * ptv.dir * (1.0f - ptv.com.x), a * ptv.com.x);
      if (nCom > 1) {
        if (comManual < 0) {
          gfx_cor((GfxRect){ xr - 96.0f, 644, 96, 3 }, 0.5f, 1, 1, 1, 0.18f * a * (1 - ptv.co.x));
          gfx_cor((GfxRect){ xr - 96.0f, 644, 96.0f * (float)(t % PAUSAO_COM_MS) / (float)PAUSAO_COM_MS, 3 }, 0.5f, 1, 1, 1, 0.9f * a * (1 - ptv.co.x));
        }
        gfx_icone((GfxRect){ xr - 48.0f, 634, 22, 22 }, "pl_chevron-left", 1, 1, 1, a * ptv.co.x);
        gfx_icone((GfxRect){ xr - 22.0f, 634, 22, 22 }, "pl_chevron-right", 1, 1, 1, a * ptv.co.x);
        if (visivel) { ponteiro_alvo(xr - 120.0f, 620, 60, 48, NULL, ponteiroComPasso, -1, 0); ponteiro_alvo(xr - 60.0f, 620, 60, 48, NULL, ponteiroComPasso, 1, 0); }
      }
    }

    // --- elenco: fotos; a em foco cresce, as outras baixam 30% ---------------
    nEl = 0; elTemFolha = epEp > 0 && epTemp >= 0;
    if (ajustes_pausa_elenco()) for (i = 0; i < c->nElenco && nEl < PTV_CMAX; i++) if (c->elenco[i].nome[0]) nEl++;
    if (nEl == 0) elFoco = 0;
    if (elIdx >= nEl) elIdx = nEl > 0 ? nEl - 1 : 0;
    { float grupo = 0.0f; int k, pass;
      for (k = 0; k < PTV_CMAX; k++) { int on = visivel && elFoco && elIdx == k; anim_mola_exata(&ptv.el[k].x, &ptv.el[k].v, on ? 1.0f : 0.0f, dt, 22.0f, on ? 0.72f : 1.0f); if (ptv.el[k].x > grupo) grupo = ptv.el[k].x; }
      grupo = anim_clamp(grupo, 0, 1);
      for (pass = 0; pass < 2; pass++) for (k = 0, i = 0; i < c->nElenco && k < nEl; i++) {
        float f, F, x, s, b, y = 686.0f + sobe;
        const char *foto = c->elenco[i].foto;
        GLuint t;
        if (!c->elenco[i].nome[0]) continue;
        if ((elFoco && elIdx == k) != pass) { k++; continue; }
        f = ptv.el[k].x; F = anim_clamp(f, 0, 1); x = PTV_DIR + 168.0f * k; s = 112.0f * (1.0f + 0.1f * f); b = a * (1.0f - 0.35f * grupo * (1.0f - F));
        { GfxRect r = { x + 56.0f - s * 0.5f, y + 112.0f - s, s, s };
          if (F > 0.01f) gfx_sombra_caixa(r, 16, 0, 16, 34, (unsigned)(0.60f * F * a * 255));
          gfx_cor(r, 16.0f / s, .13f, .135f, .15f, b);
          t = foto[0] ? tex_obter_larg(foto, 124) : 0;
          if (t) { gfx_tex_aspect_atual = tex_aspecto(foto); gfx_rect(r, t, GFX_ARTE_M6, 0, 0, 0, 16.0f / s, 1, 1, 1, b); gfx_tex_aspect_atual = 0.0f; }
          else { char ini[9]; iniciaisElenco(c->elenco[i].nome, ini); ptvTexto(TXT_ILHA_ITEM, ini, r.x + s * 0.5f, r.y + s * 0.5f, 100, 2, 230, b); }
          ptvTexto(TXT_LOG_19B, c->elenco[i].nome, x + 56.0f, y + 133.0f + 2 * F, 166, 2, 243, b);
          ptvTexto(TXT_G18M, c->elenco[i].papel, x + 56.0f, y + 156.0f + 2 * F, 166, 2, 243, b * 0.66f);
          if (visivel) ponteiro_alvo(r.x, r.y, s, 166, ptvElFocar, ptvElAtivar, k, 0); }
        k++;
      } }

    // --- acoes ---------------------------------------------------------------
    nAcoes = 0;
    acaoLista[nAcoes++] = PAC_RETOMAR;
    if (cena && cena->temPerdi) acaoLista[nAcoes++] = PAC_PERDI;
    if (cena && cena->temMarcar) acaoLista[nAcoes++] = PAC_MARCAR;
    if (cena && cena->nCenas > 0) acaoLista[nAcoes++] = PAC_CENAS;
    if (ajustes_pausa_ambiente() && c->backdrop[0]) acaoLista[nAcoes++] = PAC_AMBIENTE;
    if (acaoIdx < 0) acaoIdx = 0;
    if (acaoIdx >= nAcoes) acaoIdx = nAcoes - 1;
    { float x = ptvM;
      for (i = 0; i < nAcoes; i++) {
        int id = acaoLista[i], on = visivel && !comFoco && !senseFoco && !elFoco && i == acaoIdx, tom;
        const char *ic = id == PAC_PERDI ? "aj_sparkles" : id == PAC_MARCAR ? (cena->cenaMarcada ? "pl_star-f" : "pl_star") : id == PAC_CENAS ? "pl_bookmark" : id == PAC_AMBIENTE ? "aj_image" : "po_play";
        char b[80]; float bw, f, F, g; GfxRect r; TxtLinha l;
        if (id == PAC_CENAS) snprintf(b, sizeof b, "%s  %d", i18n("Cenas"), cena->nCenas);
        else snprintf(b, sizeof b, "%s", i18n(id == PAC_PERDI ? "O que eu perdi?" : id == PAC_MARCAR ? (cena->cenaMarcada ? "Cena marcada" : "Marcar cena") : id == PAC_AMBIENTE ? "Ambiente" : "Retomar"));
        anim_mola_exata(&ptv.ac[id].x, &ptv.ac[id].v, on ? 1.0f : 0.0f, dt, 22.0f, on ? 0.72f : 1.0f);
        f = ptv.ac[id].x; F = anim_clamp(f, 0, 1); g = 4.0f * f; tom = F > 0.5f ? PLRUI_TINTA_CLARO : 243;
        l = txt_linha(TXT_G21B, b, tom, tom, tom, 255);
        bw = 24.0f + 20.0f + 10.0f + (float)l.w + 28.0f;
        r = (GfxRect){ x, 916.0f + sobe - 2.5f * f, bw, 60.0f };
        plrui_foco_claro((GfxRect){ r.x - g, r.y - g, r.w + 2 * g, r.h + 2 * g }, 30.0f + g, a * F);
        gfx_icone((GfxRect){ x + 24.0f, r.y + 20.0f, 20, 20 }, ic, tom / 255.0f, tom / 255.0f, tom / 255.0f, a * (0.88f + 0.12f * F));
        if (tom > 100) { TxtLinha n = txt_linha(TXT_G21B, b, 0, 0, 0, 255); txt_desenhar_alpha(n, x + 54.0f, r.y + 31.5f - (float)l.h * 0.5f, a * 0.4f); }
        txt_desenhar_alpha(l, x + 54.0f, r.y + 30.0f - (float)l.h * 0.5f, a * (0.88f + 0.12f * F));
        if (visivel && q < 0.5f) ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroAcaoFocar, ponteiroAcaoAtivar, i, 0);
        x += bw + 6.0f;
      } }

    // --- Ambiente: o logo desceu para ca; so ele, o ponto e a saida ----------
    if (q > 0.5f) {
      float s = (q - 0.5f) * 2.0f * anim, bw; char b[300], t1[24], t2[24]; TxtLinha l = txt_linha(TXT_G21B, i18n("Ver quadro"), 11, 12, 14, 255);
      plrui_tempo(t1, sizeof t1, cena ? cena->pos : 0); plrui_tempo(t2, sizeof t2, cena ? cena->dur : 0);
      snprintf(b, sizeof b, "%s%s%s / %s", epLinha, epLinha[0] ? "  \xc2\xb7  " : "", t1, t2);
      ptvTexto(TXT_G18M, b, ptvM, 992.0f, 900, 0, 243, s * 0.88f);
      bw = 54.0f + (float)l.w + 28.0f;
      plrui_foco_claro((GfxRect){ xr - bw, 944, bw, 60 }, 30, s);
      gfx_icone((GfxRect){ xr - bw + 24.0f, 964, 20, 20 }, "aj_eye", .043f, .047f, .055f, s);
      txt_desenhar_alpha(l, xr - bw + 54.0f, 974.0f - (float)l.h * 0.5f, s);
    }
  }
}
