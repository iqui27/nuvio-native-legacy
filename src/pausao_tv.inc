// PAINEL DE PAUSA NA TV (Fluxo 11). Incluido por
// pausao.c: mesmos estados, mesmos dados, outra tela. Medidas em 1920 x 1080.
// A barra e os tempos sao os do OSD (player.c, osdnTrilho): nao mudam de lugar
// quando o painel entra. Foco sem contorno: superficie, tamanho e sombra.
#define PTV_CMAX PAUSAO_ELENCO_VIS
static struct {
  float ac[PAC_N], el[PTV_CMAX], se, co, troca, velTroca;
  char nomes[PTV_CMAX][sizeof ((CatItem *)0)->elenco[0].nome];
  Uint32 t;
  int k, kAnt, dir;
} ptv;
static int elIdx, nEl; // somente as fotos com acao em Neste episodio

static int ptvAtivo(void) { return layout_tv_ativo() && !telefoneui_ativo() && NV_TELA_W - 192.0f >= 1280.0f; }
static void ptvReset(void) {
  senseFoco = temSense = comFoco = elFoco = 0;
  elIdx = nEl = 0;
  memset(&ptv, 0, sizeof ptv);
  ptv.ac[PAC_RETOMAR] = ptv.troca = 1.0f;
}

// Pedir uma arte nao garante que ela esteja disponivel. A ficha continua
// recebendo o controle ate a entrada da arte e o recupera logo na saida.
static int ptvEmAmbiente(void) {
  return ambOverride >= 0 && ambAlfa > (ambOverride > 0 ? 0.004f : 0.3f);
}
float pausao_alfa_barra(void) { return ptvAtivo() ? anim * (1.0f - ambAlfa) : 0.0f; }

const char *pausao_pessoa_focada(void) {
  if (!visivel || !ptvAtivo() || ptvEmAmbiente() || !elFoco || elIdx < 0 || elIdx >= nEl) return "";
  return ptv.nomes[elIdx];
}

// Uma intensidade por item, com a mesma resposta de foco_vivo. A saida
// conserva a ultima pose, mesmo depois que o controle ja voltou ao player.
static float ptvFoco(float *f, int ligado, float dt, int red) {
  float alvo = ligado ? 1.0f : 0.0f;
  if (visivel) {
    *f = red ? alvo : anim_mola(*f, alvo, dt, NV_MOTION_FOCUS_K);
    if (fabsf(*f - alvo) < 0.004f) *f = alvo;
  }
  return *f;
}

static void ptvComFocar(int d, int b) {
  (void)d; (void)b;
  if (!visivel || ptvEmAmbiente() || ultimoNCom <= 1) return;
  elFoco = senseFoco = 0;
  comFoco = 1;
  if (comManual < 0) comManual = comAtualVisivel;
}

// As setas andam entre quatro lugares: acoes, Sense, elenco e comentario.
static int ptvTecla(SDL_Keycode k) {
  int ok = k == SDLK_RETURN || k == SDLK_KP_ENTER;
  if (ptvEmAmbiente() && (ok || k == SDLK_LEFT || k == SDLK_RIGHT || k == SDLK_UP || k == SDLK_DOWN)) {
    ambOverride = -1;            // qualquer tecla traz a ficha de volta
    return PAUSAO_INTERNO;
  }
  if (elFoco && nEl <= 0) elFoco = 0;
  if (elFoco) {
    if (k == SDLK_RIGHT) { if (elIdx + 1 < nEl) elIdx++; }
    else if (k == SDLK_LEFT) { if (elIdx > 0) elIdx--; else if (temSense) { elFoco = 0; senseFoco = 1; } }
    else if (k == SDLK_UP) ptvComFocar(0, 0);
    else if (k == SDLK_DOWN) elFoco = 0;
    else if (ok) return PAUSAO_NESTE;
    else return -1;
    return PAUSAO_INTERNO;
  }
  if (comFoco) {
    if (k == SDLK_DOWN) { comFoco = 0; elFoco = nEl > 0; return PAUSAO_INTERNO; }
    if (k == SDLK_UP) return PAUSAO_INTERNO;
    return -1;
  }
  if (senseFoco) {
    if (k == SDLK_DOWN) { senseFoco = 0; return PAUSAO_INTERNO; }
    if (k == SDLK_RIGHT) {
      if (nEl > 0) { senseFoco = 0; elFoco = 1; elIdx = 0; }
      else ptvComFocar(0, 0);
      return PAUSAO_INTERNO;
    }
    if (k == SDLK_LEFT || k == SDLK_UP) return PAUSAO_INTERNO;
    return -1;
  }
  if (k == SDLK_UP) {
    int direita = acaoIdx >= 3 || !temSense;
    if (direita && nEl > 0) { elFoco = 1; elIdx = acaoIdx >= 3 ? acaoIdx - 3 : 0; if (elIdx >= nEl) elIdx = nEl - 1; }
    else if (direita && ultimoNCom > 1) ptvComFocar(0, 0);
    else if (temSense) senseFoco = 1;
    return PAUSAO_INTERNO;
  }
  // Baixo nas acoes passa a pausao_evento, que entrega o foco ao trilho.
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
static void ptvElFocar(int i, int b) { (void)b; if (visivel && !ptvEmAmbiente() && i >= 0 && i < nEl) { elFoco = 1; elIdx = i; senseFoco = comFoco = 0; } }
static void ptvElAtivar(int i, int b) {
  if (!visivel || ptvEmAmbiente() || i < 0 || i >= nEl) return;
  ptvElFocar(i, b);
  acaoPendente = PAUSAO_NESTE;
}

static const float ptvM = PAUSAO_X;
// A tela virtual encolhe com a escala de interface. Reserva a divisao entre
// as colunas antes de medir sinopse, comentario e nomes do elenco.
#define PTV_COL_W ((NV_TELA_W - 2.0f * ptvM - 80.0f) * 0.5f)
#define PTV_ESQ_W fminf(760.0f, PTV_COL_W)
// A pausa nao tem vidro atras do texto, so o veu sobre o video: 66% media 4,38:1 no video branco.
#define PTV_APOIO plrui_apoio(0.74f)
#define PTV_DIR_W fminf(784.0f, PTV_COL_W)
#define PTV_DIR (NV_TELA_W - ptvM - PTV_DIR_W)

// O disco Revela e as acoes usam o mesmo material. So o desenho sobe e
// cresce. A caixa de clique, as ancoras e a textura branca ficam estaveis.
static GfxRect ptvBotao(float x, int direita, const char *icone, const char *texto,
                        float maxW, float f, float a, int red) {
  TxtLinha l = txt_linha_corta(TXT_CB_22B, texto, 255, 255, 255, 255, maxW - 80.0f);
  float w = 80.0f + l.w, lift = red ? 0.0f : f, g = 4.0f * lift;
  GfxRect alvo = {direita ? x - w : x, PAUSAO_ACOES_Y, w, PLR_ACAO_H};
  if (a <= 0.004f) return alvo;
  float y = alvo.y + pausao_anim_desloc() - MOVF_SOBE_PX * lift;
  float cy = y + alvo.h * 0.5f, tx = alvo.x + 54.0f, ty = cy - l.h * 0.5f;
  GfxRect r = {alvo.x - g, y - g, w + 2.0f * g, alvo.h + 2.0f * g};
  unsigned tinta = plr_botao_acetinado(r, f, a);
  gfx_icone((GfxRect){alvo.x + 22.0f, cy - 11.0f, 22, 22}, icone, GFX_TOK_RGB(tinta), a);
  if (f < 1.0f) txt_desenhar_tom(l, tx, ty + 1.5f, 0, 0, 0, 0.40f * (1.0f - f) * a);
  txt_desenhar_tom(l, tx, ty, GFX_TOK_RGB(tinta), a);
  return alvo;
}

static void ptvAcoes(const PausaoCena *cena, int ambiente) {
  int atual = acaoIdx >= 0 && acaoIdx < nAcoes ? acaoLista[acaoIdx] : PAC_RETOMAR;
  nAcoes = 0;
  acaoLista[nAcoes++] = PAC_RETOMAR;
  if (cena && cena->temPerdi) acaoLista[nAcoes++] = PAC_PERDI;
  if (cena && cena->temMarcar) acaoLista[nAcoes++] = PAC_MARCAR;
  if (cena && cena->nCenas > 0) acaoLista[nAcoes++] = PAC_CENAS;
  if (ambiente) acaoLista[nAcoes++] = PAC_AMBIENTE;
  // Ao marcar a primeira cena, a acao Cenas entra antes de Ambiente. O
  // foco pertence a acao, e nao a posicao que ela ocupava no quadro anterior.
  for (int i = 0; i < nAcoes; i++) if (acaoLista[i] == atual) { acaoIdx = i; return; }
  if (acaoIdx < 0) acaoIdx = 0;
  if (acaoIdx >= nAcoes) acaoIdx = nAcoes - 1;
}

static void ptvComentario(int i, float dx, float dy, float a) {
  PcComentario cm;
  char b[160];
  if (a < 0.004f || !pausacom_obter(i, &cm)) return;
  sinopse_bloco_corta(TXT_G22M, cm.texto, 243, 242, 239, PTV_DIR + dx, 590.0f + dy, PTV_DIR_W, 32.0f, a, 2);
  { float x = PTV_DIR + dx;
    if (cm.nota > 0) { snprintf(b, sizeof b, "%d/10", cm.nota); ptvTexto(TXT_LOG_19B, b, x, 679.0f + dy, 100, 0, 243, a); x += (float)txt_largura(TXT_LOG_19B, b) + 14.0f; }
    { char c[40]; snprintf(c, sizeof c, i18n("%d curtidas"), cm.curtidas);
      snprintf(b, sizeof b, "%s  \xc2\xb7  %s  \xc2\xb7  Trakt", cm.autor, c); }
    ptvTexto(TXT_G18M, b, x, 679.0f + dy, PTV_DIR_W - 224.0f, 0, 243, a * PTV_APOIO); }
}

static void ptvMarca(const CatItem *c, const char *marca, GLuint logo, float y, float w, float h, float a) {
  if (a <= 0.004f) return;
  if (logo) gfx_rect((GfxRect){ ptvM, y, w, h }, logo, tex_marca_escura(marca) ? GFX_MARCA : GFX_TEXTO, 0, 0, 0, 0, .95f, .95f, .97f, a);
  else ptvTexto(TXT_TITULO2, c->titulo, ptvM, y + h * 0.5f, PTV_ESQ_W, 0, 250, a);
}

static void ptvDesenhar(Uint32 agora, const PausaoCena *cena) {
  const CatItem *c;
  static const float vp[] = { 0.0f, 0.24f, 0.55f, 1.0f };
  float dt = ptv.t && agora - ptv.t < 200 ? (float)(agora - ptv.t) / 1000.0f : 0.016f, q, a, w = NV_TELA_W, xr;
  const char *marca, *sin;
  GLuint logo;
  float dy = NV_TELA_H - 1080.0f;
  int i, nCom, red = pausaoReduzido();
  int ficha = visivel && !ptvEmAmbiente() && ambAlfa < 0.5f;
  char episodio[sizeof epLinha + 48] = "";
  ptv.t = agora;
  xr = w - ptvM;
  if (dt > 0.05f) dt = 0.05f;
  if (anim <= 0.004f) return;
  if (visivel) ponteiro_alvo(0, 0, w, NV_TELA_H, ponteiroFicha, ficha ? ponteiroFichaRetomar : ponteiroVerQuadro, 0, 0);
  i = cat_indice_vivo(idxItem, idItem);
  if (i < 0) return;
  idxItem = i;
  c = cat_item(idxItem);
  if (!c) return;
  q = ambAlfa;
  if (epEp > 0 && epTemp >= 0) {
    const char *nome = strstr(epLinha, " · ");
    char codigo[48];
    snprintf(codigo, sizeof codigo, i18n("T%d E%d"), epTemp, epEp);
    snprintf(episodio, sizeof episodio, "%s%s", codigo, nome ? nome : "");
  } else snprintf(episodio, sizeof episodio, "%s", epLinha);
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
    gfx_degrade((GfxRect){ 0, 330 + dy, w, 750.0f }, 0, 0, 4, vp, vc); }
  if (q > 0.004f) gfx_veu_css((GfxRect){ 0, 680 + dy, w, 400.0f }, 0, 1.0f, 1.0f, 0.70f * q * anim);

  if (visivel && !semIlhaModo && ajustes_relogio_ligado() && !(cena && (cena->semIlha || cena->temAviso))) { PlrIlhaPedido p;
    memset(&p, 0, sizeof p); p.icone = "pl_pause-f"; p.texto = i18n("Pausado"); plrilha_pedir(&p); }

  { float sobe = dy + pausao_anim_desloc(), yLogo, lw = 0, lh = 0;
    // --- a obra ------------------------------------------------------------
    marca = artehero_logo_sessao(c);
    logo = marca ? tex_obter_larg_qualquer(marca, 420) : 0;
    if (logo) {
      float ar = tex_aspecto(marca);
      lw = 384.0f; lh = ar > 0.0f ? lw / ar : 64.0f;
      if (lh > 104.0f) { lh = 104.0f; lw = lh * ar; }
    } else lh = 60.0f;
    { // Filme com varias notas ganha uma linha so para elas; o episodio cabe numa.
      int cru[EX_NFONTES], f; unsigned char querer[EX_NFONTES]; NotasPlano notas; char ano[64]; float x = ptvM, yM, nw;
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
      const char *meta = episodio[0] ? episodio : ano;
      { float aw = episodio[0] && ano[0] ? fminf(180.0f, (float)txt_largura(TXT_G22M, ano)) + 20.0f : 0.0f;
        float mw = fminf((float)txt_largura(TXT_ILHA_ITEM, meta), fminf(560.0f, PTV_ESQ_W - aw));
        int duas = nw > 0.0f && mw + aw + 24.0f + nw > PTV_ESQ_W;
        yM = duas ? 658.0f : 702.0f;
        ptvTexto(TXT_ILHA_ITEM, meta, x, yM + sobe, mw, 0, 243, a);
        if (aw > 0.0f) ptvTexto(TXT_G22M, ano, x + mw + 20.0f, yM + sobe, aw - 20.0f, 0, 243, a * PTV_APOIO);
        if (nw > 0.0f) { notasui_modo_icone(1); notasui_desenhar_linha_vao(&notas, duas ? x : x + mw + aw + 24.0f, (duas ? 702.0f : yM) + sobe, 24.0f, a); notasui_modo_icone(0); }
        yLogo = yM - 14.0f - 24.0f - lh; }
    }
    if (red) {
      ptvMarca(c, marca, logo, yLogo + sobe, lw, lh, a);
      ptvMarca(c, marca, logo, yLogo + sobe + 338.0f, lw, lh, anim * q);
    } else ptvMarca(c, marca, logo, yLogo + sobe + 338.0f * q, lw, lh, anim);
    sin = epSinopse[0] ? epSinopse : c->sinopse;
    if (sin[0]) sinopse_bloco_corta(TXT_V2_24, sin, 243, 242, 239, ptvM, 732.0f + sobe, PTV_ESQ_W, 32.0f, a * 0.88f, 2);

    // --- Nuvio Sense: em repouso, uma linha; a superficie nasce no foco -----
    temSense = 1;
    { float f = ptvFoco(&ptv.se, senseFoco, dt, red), lift = red ? 0.0f : f;
      float sw = PTV_ESQ_W, x = ptvM + 20.0f * (red ? 1.0f : f), y = 824.0f + sobe - MOVF_SOBE_PX * lift, g = 5.0f * lift;
      TxtLinha nm = txt_linha(TXT_G21B, i18n("Nuvio Sense"), 255, 255, 255, 255);
      plrui_foco_cinza((GfxRect){ ptvM - g, y - g, sw + 2 * g, 52.0f + 2 * g }, 26.0f + g, a * f);
      gfx_icone((GfxRect){ x, y + 13.0f, 26, 26 }, "aj_droplet", .54f, .83f, 1, a);
      txt_desenhar_alpha(nm, x + 40.0f, y + 26.0f - (float)nm.h * 0.5f, a);
      ptvTexto(TXT_G18M, i18n("Pergunte ou peça uma ação"), x + 58.0f + (float)nm.w, y + 26.0f, sw - 128.0f - nm.w, 0, 228, a);
      if (f > 0.01f) gfx_icone((GfxRect){ ptvM + sw - 34.0f, y + 16.0f, 20, 20 }, "pl_chevron-right", 1, 1, 1, a * f);
      if (ficha) ponteiro_alvo(ptvM, 824.0f + dy, sw, PAUSAO_SENSE_H, ponteiroSense, ativarSense, 0, 0); }

    // --- comentario do Trakt -------------------------------------------------
    nCom = comProntos ? pausacom_n() : 0;
    if (nCom <= 1) { comFoco = 0; comManual = -1; }
    ultimoNCom = nCom;
    ptvFoco(&ptv.co, comFoco, dt, red);
    if (nCom > 0) {
      Uint32 t = agora - comT0;
      int k = comManual >= 0 && comManual < nCom ? comManual : (int)((t / PAUSAO_COM_MS) % (Uint32)nCom);
      comAtualVisivel = k;
      if (ptv.k != k) { ptv.kAnt = ptv.k; ptv.k = k; ptv.dir = k > ptv.kAnt || (k == 0 && ptv.kAnt == nCom - 1) ? 1 : -1; ptv.troca = ptv.velTroca = 0; }
      if (red) ptv.troca = passoFadeReduzido(ptv.troca, 1.0f, dt);
      else anim_mola_exata(&ptv.troca, &ptv.velTroca, 1.0f, dt, 18.0f, 1.0f);
      plrui_foco_cinza((GfxRect){ PTV_DIR - 24.0f, 574.0f + sobe, PTV_DIR_W + 48.0f, 136.0f }, 24.0f, a * ptv.co);
      float dx = red ? 0.0f : 12.0f * ptv.dir;
      if (ptv.troca < 0.95f && ptv.kAnt < nCom) ptvComentario(ptv.kAnt, -dx * ptv.troca, sobe, a * anim_clamp(1.0f - ptv.troca * 1.7f, 0, 1));
      ptvComentario(k, dx * (1.0f - ptv.troca), sobe, a * ptv.troca);
      if (nCom > 1) {
        if (comManual < 0) {
          gfx_cor((GfxRect){ xr - 96.0f, 678 + sobe, 96, 3 }, 0.5f, 1, 1, 1, 0.18f * a * (1 - ptv.co));
          gfx_cor((GfxRect){ xr - 96.0f, 678 + sobe, 96.0f * (float)(t % PAUSAO_COM_MS) / (float)PAUSAO_COM_MS, 3 }, 0.5f, 1, 1, 1, 0.9f * a * (1 - ptv.co));
        }
        for (int d = -1; d <= 1; d += 2) {
          GfxRect alvo = { xr - (d < 0 ? 120.0f : 60.0f), 654.0f + dy, 60, 48 };
          GfxRect seta = { alvo.x + (alvo.w - 22) * 0.5f, alvo.y + (alvo.h - 22) * 0.5f + sobe - dy, 22, 22 };
          gfx_icone(seta, d < 0 ? "pl_chevron-left" : "pl_chevron-right", 1, 1, 1, a * ptv.co);
          if (ficha) ponteiro_alvo(alvo.x, alvo.y, alvo.w, alvo.h, ptvComFocar, ponteiroComPasso, d, 0);
        }
      }
    }

    // --- elenco: fotos; a em foco cresce, as outras baixam 30% ---------------
    int fotos[PTV_CMAX], nFotos = 0;
    if (ajustes_pausa_elenco()) for (i = 0; i < c->nElenco && nFotos < PTV_CMAX; i++)
      if (c->elenco[i].nome[0]) fotos[nFotos++] = i;
    nEl = epEp > 0 && epTemp >= 0 ? nFotos : 0;
    if (nEl == 0) elFoco = 0;
    if (elIdx >= nEl) elIdx = nEl > 0 ? nEl - 1 : 0;
    { float grupo = 0.0f, passo = (PTV_DIR_W - 112.0f) / (PTV_CMAX - 1); int k, pass;
      for (k = 0; k < PTV_CMAX; k++) grupo = fmaxf(grupo, ptvFoco(&ptv.el[k], elFoco && elIdx == k, dt, red));
      grupo = anim_clamp(grupo, 0, 1);
      for (pass = 0; pass < 2; pass++) for (k = 0; k < nFotos; k++) {
        if ((elFoco && elIdx == k) != pass) continue;
        i = fotos[k];
        float f, F, x, s, b, y = 720.0f + sobe;
        const char *foto = c->elenco[i].foto;
        GLuint t;
        // Guarda a identidade mostrada, mesmo se o catalogo mudar antes de OK.
        if (nEl) snprintf(ptv.nomes[k], sizeof ptv.nomes[k], "%s", c->elenco[i].nome);
        F = ptv.el[k]; f = red ? 0.0f : F; x = PTV_DIR + passo * k; s = 112.0f * (1.0f + 0.1f * f); b = a * (1.0f - 0.35f * grupo * (1.0f - F));
        { GfxRect r = { x + 56.0f - s * 0.5f, y + 112.0f - s, s, s };
          if (F > 0.01f) gfx_sombra_caixa(r, 16, 0, 16, 34, (unsigned)(0.60f * F * a * 255));
          gfx_cor(r, 16.0f / s, GFX_TOK_RGB(NV_C_SOLID_KEY), b);
          t = foto[0] ? tex_obter_larg(foto, 124) : 0;
          if (t) { gfx_tex_aspect_atual = tex_aspecto(foto); gfx_rect(r, t, GFX_ARTE_M6, 0, 0, 0, 16.0f / s, 1, 1, 1, b); gfx_tex_aspect_atual = 0.0f; }
          else { char ini[9]; pausao_iniciais(c->elenco[i].nome, ini, sizeof ini); ptvTexto(TXT_ILHA_ITEM, ini, r.x + s * 0.5f, r.y + s * 0.5f, 100, 2, 230, b); }
          ptvTexto(TXT_LOG_19B, c->elenco[i].nome, x + 56.0f, y + 133.0f + 2 * f, passo - 2, 2, 243, b);
          ptvTexto(TXT_G18M, c->elenco[i].papel, x + 56.0f, y + 156.0f + 2 * f, passo - 2, 2, 243, b * PTV_APOIO);
          // Em filmes a foto e a legenda sao informativas. Um anteparo com
          // os dois callbacks nulos absorve o clique antes do fundo Retomar.
          if (ficha) ponteiro_alvo(x + 56.0f - passo * 0.5f, 720.0f + dy, passo, 168,
                                   nEl ? ptvElFocar : NULL, nEl ? ptvElAtivar : NULL, k, 0); }
      } }

    // --- acoes ---------------------------------------------------------------
    ptvAcoes(cena, ajustes_pausa_ambiente() && c->backdrop[0]);
    { float x = ptvM, limite = (w - 2 * ptvM - PAUSAO_ACOES_GAP * (nAcoes - 1)) / nAcoes;
      int foco = comFoco || senseFoco || elFoco ? -1 : acaoLista[acaoIdx];
      for (i = 0; i < PAC_N; i++) ptvFoco(&ptv.ac[i], i == foco, dt, red);
      for (i = 0; i < nAcoes; i++) {
        int id = acaoLista[i];
        const char *ic, *rotulo;
        char b[80];
        switch (id) {
          case PAC_PERDI: ic = "aj_sparkles"; rotulo = i18n("O que eu perdi?"); break;
          case PAC_MARCAR:
            ic = cena->cenaMarcada ? "pl_star-f" : "pl_star";
            rotulo = cena->cenaMarcada ? i18n("Cena marcada") : i18n("Marcar cena");
            break;
          case PAC_CENAS:
            snprintf(b, sizeof b, "%s  %d", i18n("Cenas"), cena->nCenas);
            ic = "pl_bookmark"; rotulo = b;
            break;
          case PAC_AMBIENTE: ic = "aj_image"; rotulo = i18n("Ambiente"); break;
          default: ic = "po_play"; rotulo = i18n("Retomar"); break;
        }
        GfxRect r = ptvBotao(x, 0, ic, rotulo, limite, ptv.ac[id], a, red);
        if (ficha) ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroAcaoFocar, ponteiroAcaoAtivar, i, 0);
        x += r.w + PAUSAO_ACOES_GAP;
      } }

    // --- Ambiente: o logo desceu para ca; so ele, o ponto e a saida ----------
    if (q > 0.5f) {
      float s = (q - 0.5f) * 2.0f * anim;
      char b[sizeof episodio + 64], t1[24], t2[24];
      plrui_tempo(t1, sizeof t1, cena ? cena->pos : 0); plrui_tempo(t2, sizeof t2, cena ? cena->dur : 0);
      snprintf(b, sizeof b, "%s%s%s / %s", episodio, episodio[0] ? "  ·  " : "", t1, t2);
      GfxRect r = ptvBotao(xr, 1, "aj_eye", i18n("Ver quadro"), 360.0f, 1.0f, s, red);
      ptvTexto(TXT_G18M, b, ptvM, 992.0f + sobe, r.x - ptvM - 32.0f, 0, 243, s * 0.88f);
      if (visivel) ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroFicha, ponteiroVerQuadro, 0, 0);
    }
  }
}
