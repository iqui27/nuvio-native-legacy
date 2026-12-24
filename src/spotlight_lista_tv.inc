// A LISTA E A PREVIA DO SPOTLIGHT NA TV, pelas pranchas "Estudo · Spotlight".
// Incluido por spotlight.c. Medidas em px FINAIS dentro de SP_R (a camada amplia
// 1,3). Cada Linha tem x, y, w e h: chips, cartazes e pessoas dividem a mesma
// altura, e o foco anda pela posicao.
#define TV_TIT  txt_papel(NV_TXT_LABEL_S_SIZE, NV_TXT_LABEL_S_WEIGHT)       // 24/600
#define TV_META txt_papel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT)       // 20/500
#define TV_CHIP TXT_AJ_16B                                                 // 22/600
#define TV_GRANDE TXT_G30B                                                 // 40/700
#define TV_DET  TXT_G18M                                                   // 24/500

static int tvMesmaFaixa(int tipo) { return tipo == L_RECENTE || tipo == L_LIMPAR || tipo == L_CARTAZ || tipo == L_PESSOA; }
// A coluna da esquerda existe: teclado aberto (ou saindo) ou a previa do foco.
static int tvColuna(void) { return kbAberto || kbAnim > 0.05f || temResultados(); }

// "2006  ·  130 min · Movie": cada fonte de dado espaca o ponto de um jeito.
static void tvEspacos(char *s) {
  char *d = s;
  for (; *s; s++) if (!(s[0] == ' ' && s[1] == ' ')) *d++ = *s;
  *d = 0;
}

static void tvPosicionar(void) {
  const float k = anim_suave(kbAnim), pad = SP_R(12);
  float y = 0.0f, x = 0.0f, W;
  int i;
  listaX = tvColuna() ? SP_LISTA_X1 : SP_LISTA_X0;
  W = listaW = SP_LISTA_XF - listaX;
  for (i = 0; i < nLin; i++) {
    Linha *l = &lin[i];
    int ant = i > 0 ? lin[i - 1].tipo : -1;
    int grupo = l->tipo == L_LIMPAR ? L_RECENTE : l->tipo;
    tvEspacos(l->t2); tvEspacos(l->genero);
    int segue = tvMesmaFaixa(l->tipo) && (ant == L_LIMPAR ? L_RECENTE : ant) == grupo;
    if (!segue) x = l->tipo == L_PESSOA || !tvMesmaFaixa(l->tipo) ? 0.0f : pad;
    switch (l->tipo) {
      case L_CAB:
        if (ant >= 0 && tvMesmaFaixa(ant) && ant != L_PESSOA) y += SP_R(16);
        l->w = W; l->h = SP_R(45); break;
      case L_AVISO: l->w = W; l->h = l->t2[0] ? SP_R(104) : SP_R(64); break;
      case L_RECENTE: case L_LIMPAR:
        l->w = fminf((float)txt_linha(TV_CHIP, l->t1, SP_TINTA, 255).w + SP_R(56), W - 2.0f * pad);
        l->h = SP_R(56); break;
      case L_CARTAZ: l->w = (W - 2.0f * pad - 3.0f * SP_R(16)) / 4.0f; l->h = l->w * 1.5f + SP_R(38); break;
      case L_PESSOA: l->w = (W - pad) * 0.5f; l->h = SP_R(80); break;
      case L_TOPO: l->w = W; l->h = anim_mistura(SP_R(80), SP_R(168), k); break;
      default: l->w = W; l->h = SP_R(80); break;
    }
    if (segue && x + l->w > W + 0.5f) {   // nao coube: proxima faixa
      x = l->tipo == L_PESSOA ? 0.0f : pad;
      y += l->h + SP_R(l->tipo == L_PESSOA ? 8 : 12);
    }
    l->x = x; l->y = y;
    if (tvMesmaFaixa(l->tipo)) {
      int prox = i + 1 < nLin ? (lin[i + 1].tipo == L_LIMPAR ? L_RECENTE : lin[i + 1].tipo) : -1;
      x += l->w + SP_R(l->tipo == L_CARTAZ ? 16 : 12);
      if (prox != grupo) y += l->h + SP_R(8);
    } else y += l->h + (l->tipo == L_CAB || l->tipo == L_AVISO ? 0.0f : SP_R(8));
  }
}

// CAMPO VAZIO: as pesquisas em chips e, com o teclado aberto (a ilha ja esta la,
// inteira), quatro populares da primeira fileira que serve, como na Busca.
static void tvPopulares(void) {
  int r, i, ids[4], n = 0;
  for (r = 0; r < cat_n_fileiras() && n < 4; r++) {
    const CatFileira *cf = cat_fileira(r);
    if (!cf || !cf->titulo[0] || !strcmp(cf->tipo, "channel") || !strcmp(cf->tipo, "channels") ||
        !strcmp(cf->tipo, "tv") || !strcmp(cf->tipo, "live") || !strcmp(cf->tipo, "iptv")) continue;
    for (n = 0, i = 0; i < cf->n && n < 4; i++) {
      const CatItem *ci = cat_item(cf->ini + i);
      if (!ci || !ci->titulo[0] || !ci->poster[0] || !strcmp(ci->tipo, "channel") ||
          !perfil_regra_busca(ci->classificacao)) continue;
      ids[n++] = cf->ini + i;
    }
  }
  if (n < 4) return;
  cabecalho(i18n("Populares"));
  for (i = 0; i < n; i++) linhaTitulo(L_CARTAZ, ids[i]);
}

// --- Foco -------------------------------------------------------------------
static int tvVizinha(int dx, int dy) {
  const Linha *a = focoL >= 0 && focoL < nLin ? &lin[focoL] : NULL;
  int i, alvo = -1;
  float melhorY = 1e9f, melhorX = 1e9f;
  if (!a) return -1;
  for (i = 0; i < nLin; i++) {
    const Linha *b = &lin[i];
    float ddy = (b->y - a->y) * (dy ? dy : 1), ddx;
    if (i == focoL || !focavel(b->tipo)) continue;
    ddx = b->x + b->w * 0.5f - a->x - a->w * 0.5f;
    if (dx) {
      if (fabsf(ddy) > 1.0f || ddx * dx <= 0.0f) continue;
      if (fabsf(ddx) < melhorX) { melhorX = fabsf(ddx); alvo = i; }
    } else {
      if (ddy <= 1.0f) continue;
      // Uma linha inteira embaixo de duas pessoas: vale a borda, nao o centro.
      ddx = b->x > a->x + a->w ? b->x - a->x : a->x > b->x + b->w ? a->x - b->x : fabsf(b->x - a->x) * 0.5f;
      if (ddy < melhorY - 1.0f || (ddy < melhorY + 1.0f && ddx < melhorX)) { melhorY = ddy; melhorX = ddx; alvo = i; }
    }
  }
  return alvo;
}
static void tvMover(int dx, int dy) {
  int v = tvVizinha(dx, dy);
  if (v >= 0) { focoL = v; return; }
  if (dy < 0) { painel = P_CAMPO; return; }
  // ESQUERDA sai da lista para o teclado, na tecla de onde o foco veio. Onde quem
  // digita e o teclado do sistema, para o campo.
  if (dx < 0) {
    if (imeDisponivel() && !(st_abre_sozinho() && ajustes_teclado_android() == 1)) painel = P_CAMPO;
    else okCampo();
  }
}
// Topo que a rolagem precisa mostrar: o cabecalho do grupo, se a linha e a primeira.
static float tvTopoFoco(void) {
  int i;
  for (i = focoL - 1; i >= 0; i--) {
    if (lin[i].tipo == L_CAB) return lin[i].y;
    if (fabsf(lin[i].y - lin[focoL].y) > 1.0f) break;
  }
  return lin[focoL].y;
}

// --- Previa: um some, depois o outro aparece ----------------------------------


static void tvPrevia(float dt) {
  int quer = !kbAberto && kbAnim < 0.05f && focoL >= 0 && focoL < nLin && temResultados() &&
             focavel(lin[focoL].tipo) && lin[focoL].tipo != L_RECENTE && lin[focoL].tipo != L_LIMPAR;
  int mesma = quer && !strcmp(prevL.chave, lin[focoL].chave);
  if (anim_politica_reduzida || ajustes_animacoes_reduzidas()) {
    prevA = quer ? 1.0f : 0.0f;
    if (quer) prevL = lin[focoL];
    return;
  }
  if (mesma) prevL = lin[focoL];
  prevA += mesma ? dt / 0.23f : -dt / 0.17f;
  prevA = anim_clamp(prevA, 0.0f, 1.0f);
  if (prevA <= 0.0f && quer) prevL = lin[focoL];
}

// --- Desenho ------------------------------------------------------------------
static void tvLadrilho(GfxRect r, float raio, const char *icone, float lado, float a) {
  if (ajustes_vidro()) gfx_cor(r, raio / r.h, 1, 1, 1, .08f * a);
  else gfx_cor(r, raio / r.h, .141f, .149f, .173f, a);
  if (icone) gfx_icone((GfxRect){ r.x + (r.w - lado) * .5f, r.y + (r.h - lado) * .5f, lado, lado },
                       icone[0] ? icone : "aj_rotate-ccw-clock", .953f, .949f, .937f, .9f * a);
}
// A arte da linha dentro de `r`, para a miniatura e para a previa.
static void tvArte(const Linha *l, GfxRect r, float raio, float a) {
  switch (l->tipo) {
    case L_PESSOA:
      if (l->arte[0] && !tex_falhou(l->arte)) arte(r, l->arte, .5f, 1, a);
      else tvLadrilho(r, r.h * .5f, "aj_user-round", r.h * .5f, a);
      break;
    case L_CANAL:
      tvLadrilho(r, raio, NULL, 0, a);
      guia_logo_desenhar(l->arte, l->t1, r, r.w * .72f, r.h * .72f, .965f, a);
      break;
    case L_CATALOGO: case L_ADDON: case L_AJUSTE: case L_GUIA:
      tvLadrilho(r, raio, l->icone, fminf(SP_R(96), r.h * .5f), a);
      break;
    default: arte(r, l->arte, raio / r.h, 0, a); break;
  }
}
static float tvTexto(TxtEstilo e, const char *s, float x, float y, float w, float al) {
  TxtLinha t;
  if (!s || !s[0]) return 0.0f;
  t = txt_linha_corta(e, s, SP_TINTA, 255, w);
  txt_desenhar_alpha(t, x, y, al);
  return (float)t.h;
}

// Linha de apoio com a nota: a estrela e desenhada, porque varias fontes da
// interface nao tem o caractere e a nota ficava um numero solto.
static float tvMeta(TxtEstilo e, const char *s, float x, float y, float w, float al) {
  const char *p = strstr(s, "\xe2\x98\x85");
  char ini[200];
  size_t n;
  TxtLinha t, nota;
  float lado;
  if (!p) return tvTexto(e, s, x, y, w, al);
  n = (size_t)(p - s);
  while (n > 0 && s[n - 1] == ' ') n--;
  if (n >= sizeof ini) n = sizeof ini - 1;
  memcpy(ini, s, n); ini[n] = 0;
  for (p += 3; *p == ' '; p++) {}
  nota = txt_linha(e, p, SP_TINTA, 255);
  lado = (float)nota.h * .64f;
  t = txt_linha_corta(e, ini, SP_TINTA, 255, w - lado - (float)nota.w - SP_R(16));
  if (n) { txt_desenhar_alpha(t, x, y, al); x += (float)t.w + SP_R(8); }
  gfx_icone((GfxRect){ x, y + ((float)nota.h - lado) * .5f, lado, lado }, "pl_star-f", .953f, .949f, .937f, al);
  txt_desenhar_alpha(nota, x + lado + SP_R(5), y, al);
  return (float)nota.h;
}

// ROLAGEM SEM CORTE: quem passa da janela apaga dentro do ar da ilha (16 na
// tela), antes de encostar na borda. Em repouso so ha linhas inteiras.
static float tvBorda(float y, float h, float topo, float vis) {
  // Embaixo o apagado e mais curto: a linha que sobra por pouco em repouso some
  // inteira, em vez de ficar um fantasma.
  float cima = (topo - y) / SP_ILHA_PAD, baixo = (y + h - (topo + vis)) / SP_R(8);
  return 1.0f - anim_clamp(fmaxf(cima, baixo), 0.0f, 1.0f);
}
// Encaixa a rolagem no comeco de uma linha, sem esconder a linha em foco.
static float tvEncaixe(float alvo, float maximo) {
  float melhor = maximo;
  int i;
  for (i = 0; i < nLin; i++) if (lin[i].y >= alvo - .5f && lin[i].y < melhor) melhor = lin[i].y;
  return melhor;
}

static void tvLinha(int i, float x, float y, float a) {
  Linha *l = &lin[i];
  const float f = animLin[i], pad = SP_R(12);
  GfxRect r = { x, y, l->w, l->h };
  float ar, ag, ab;
  if (l->tipo == L_CAB) {
    TxtLinha t = txt_linha_corta(SP_SECAO, l->t1, SP_TINTA, 255, r.w - 2.0f * pad);
    txt_desenhar_alpha(t, x + pad, y + SP_R(4), SP_A_APOIO * a);
    if (l->t2[0]) tvTexto(SP_SECAO, l->t2, x + pad + t.w + SP_R(12), y + SP_R(4), SP_R(80), .55f * a);
    return;
  }
  if (l->tipo == L_AVISO) {
    float h = tvTexto(l->t2[0] ? TV_GRANDE : TV_TIT, l->t1, x + pad, y + SP_R(4), r.w - 2.0f * pad, a);
    tvTexto(TV_DET, l->t2, x + pad, y + SP_R(10) + h, r.w - 2.0f * pad, SP_A_APOIO * a);
    return;
  }
  if (ponteiro_ativo()) ponteiro_alvo(r.x, r.y, r.w, r.h, focarLinha, NULL, i, 0);
  if (l->tipo == L_RECENTE || l->tipo == L_LIMPAR) {   // o chip da Busca
    float tom = anim_mistura(243.0f, (float)ajustes_tinta_foco(), f) / 255.0f;
    TxtLinha t = txt_linha_corta(TV_CHIP, l->t1, 255, 255, 255, 255, r.w - SP_R(40));
    ajustes_acento(&ar, &ag, &ab);
    tvLadrilho(r, r.h * .5f, NULL, 0, a * (1.0f - f));
    if (f > .01f) {
      gfx_rect((GfxRect){ r.x - 12, r.y - 4, r.w + 24, r.h + 24 }, 0, GFX_SOMBRA, 1.0f, 0, 0, .5f, ar, ag, ab, .28f * f * a);
      gfx_cor(r, .5f, ar, ag, ab, f * a);
    }
    txt_desenhar_tom(t, r.x + (r.w - t.w) * .5f, r.y + (r.h - t.h) * .5f, tom, tom, tom, a);
    if (painel == P_LISTA && i == focoL && okPress && !okLongo) {   // solte antes de encher e nao apaga
      float p = anim_clamp((SDL_GetTicks() - okDesde) / (float)NV_HOLD_MS, 0.0f, 1.0f);
      if (p > .02f) gfx_cor((GfxRect){ r.x + SP_R(28), r.y + r.h - SP_R(10), (r.w - SP_R(56)) * p, SP_R(4) },
                            .5f, tom, tom, tom, .9f * a);
    }
    return;
  }
  if (l->tipo == L_CARTAZ) {
    float h = r.w * 1.5f, e = 1.0f + .06f * f;
    GfxRect p = { r.x - r.w * (e - 1) * .5f, r.y - h * (e - 1) * .5f, r.w * e, h * e };
    if (f > .01f) gfx_rect((GfxRect){ p.x - 12, p.y - 2, p.w + 24, p.h + 28 }, 0, GFX_SOMBRA, 1.0f, 0, 0, .5f, 0, 0, 0, .5f * f * a);
    arte(p, l->arte, SP_R(NV_R_TILE) / p.h, 0, a);
    tvTexto(TV_CHIP, l->t1, r.x, r.y + h + SP_R(10) + h * (e - 1) * .5f, r.w, anim_mistura(SP_A_META, 1.0f, f) * a);
    return;
  }
  if (f > .01f) {
    float rr = SP_R(NV_R_TILE) / r.h;
    if (gfx_foco_placa(r, rr, f, a)) { /* placa no acento, se o ajuste pedir */ }
    else if (ajustes_vidro()) gfx_cor(r, rr, 1, 1, 1, .12f * f * a);
    else gfx_cor(r, rr, .17f, .176f, .204f, f * a);
  }
  { // Miniatura e dois textos. O melhor resultado cresce com o teclado aberto.
    float k = l->tipo == L_TOPO ? anim_suave(kbAnim) : 0.0f, h = r.h - 2.0f * pad, w, tx, tw, ty, bloco;
    TxtLinha t, m, g = { 0, 0, 0 };
    switch (l->tipo) {
      case L_TOPO: w = anim_mistura(SP_R(40), l->paisagem ? SP_R(256) : SP_R(96), k); break;
      case L_TITULO: w = SP_R(40); break;
      case L_COLECAO: case L_CANAL: w = SP_R(100); break;
      default: w = h; break;
    }
    if (l->tipo == L_TOPO && k < .35f && l->base[0])   // miniatura em pe: o cartaz, nao a arte deitada
      arte((GfxRect){ r.x + pad, r.y + pad, w, h }, l->base, SP_R(NV_R_BADGE) / h, 0, a);
    else tvArte(l, (GfxRect){ r.x + pad, r.y + pad, w, h }, SP_R(NV_R_BADGE), a);
    tx = r.x + pad + w + anim_mistura(SP_R(20), SP_R(28), k);
    tw = r.x + r.w - tx - pad;
    t = txt_linha_corta(k > .5f ? TV_GRANDE : TV_TIT, l->t1, SP_TINTA, 255, tw);
    m = txt_linha_corta(k > .5f ? TV_DET : TV_META, l->t2, SP_TINTA, 255, tw);
    if (k > .5f && l->genero[0]) g = txt_linha_corta(TXT_ILHA_GENERO, l->genero, SP_TINTA, 255, tw);
    { float v = k > .5f ? SP_R(6) : SP_R(2);
      bloco = t.h + (l->t2[0] ? v + m.h : 0) + (g.h ? v + g.h : 0);
      ty = r.y + (r.h - bloco) * .5f;
      txt_desenhar_alpha(t, tx, ty, a);
      if (l->t2[0]) tvMeta(k > .5f ? TV_DET : TV_META, l->t2, tx, ty + t.h + v, tw, (k > .5f ? SP_A_META : anim_mistura(SP_A_APOIO, SP_A_META, f)) * a);
      if (g.h) txt_desenhar_alpha(g, tx, ty + t.h + v + m.h + v, SP_A_APOIO * a); }
  }
}

static void tvDesenhaPrevia(float dy, float a) {
  const Linha *l = &prevL;
  float x = SP_KB_X, y = SP_KB_Y + dy, w = SP_KB_W, tx = x + SP_R(12), tw = w - SP_R(24), h;
  GfxRect r = { x, y, w, SP_R(266) };
  a *= anim_suave(prevA);
  if (a < .01f || corpoH < SP_R(300)) return;
  switch (l->tipo) {
    case L_TITULO: r.w = SP_R(260); r.h = SP_R(390); break;
    case L_TOPO: if (!l->paisagem) { r.w = SP_R(260); r.h = SP_R(390); } break;
    case L_PESSOA: r.w = r.h = SP_R(240); break;
    default: break;
  }
  if (l->tipo == L_AJUSTE) desenhaPreviaAjuste(l->ref, r, a);
  else if (l->tipo == L_GUIA) {
    float g = gfx_opacidade_grupo;
    gfx_opacidade_grupo = g * a;
    tvLadrilho(r, SP_R(NV_R_TILE), NULL, 0, 1.0f);
    ajustes_guia_imagem(l->ref, r.x, r.y, r.w, r.h);
    gfx_opacidade_grupo = g;
  } else if (l->tipo == L_CATALOGO && !modoTV && cat_fileira(l->ref) && cat_fileira(l->ref)->n >= 3) {
    const CatFileira *cf = cat_fileira(l->ref);
    r.w = (w - 2.0f * SP_R(14)) / 3.0f; r.h = r.w * 1.5f;
    for (int i = 0; i < 3; i++) {
      const CatItem *ci = cat_item(cf->ini + i);
      GfxRect p = { x + (float)i * (r.w + SP_R(14)), y, r.w, r.h };
      if (ci) arte(p, arteDe(ci, 0), SP_R(16) / p.h, 0, a);
    }
  } else tvArte(l, r, SP_R(NV_R_TILE), a);
  y += r.h + SP_R(20);
  h = txt_bloco(TV_GRANDE, l->t1, SP_TINTA, tx, y, tw, SP_R(46), a, 2);   // titulo longo em duas linhas
  y += h + SP_R(8);
  if (strstr(l->t2, "\xe2\x98\x85")) y += tvMeta(TV_DET, l->t2, tx, y, tw, SP_A_META * a) + SP_R(8);
  else if (l->t2[0]) y += txt_bloco(TV_DET, l->t2, SP_TINTA, tx, y, tw, SP_R(31), SP_A_META * a, 3) + SP_R(6);
  if (l->genero[0]) tvTexto(TXT_ILHA_GENERO, l->genero, tx, y, tw, SP_A_APOIO * a);
  else if (l->base[0] && (l->tipo == L_AJUSTE || l->tipo == L_GUIA))
    txt_bloco(TXT_ILHA_GENERO, l->base, SP_TINTA, tx, y, tw, SP_R(29), SP_A_APOIO * a, 4);
}
