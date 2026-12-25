// A LISTA E A PREVIA DO SPOTLIGHT NA TV, pelas pranchas "Estudo · Spotlight".
// Incluido por spotlight.c. Medidas em px FINAIS dentro de SP_R (a camada amplia
// 1,3). Cada Linha tem x, y, w e h: chips, cartazes e pessoas dividem a mesma
// altura, e o foco anda pela posicao.
#define TV_TIT  txt_papel(NV_TXT_LABEL_S_SIZE, NV_TXT_LABEL_S_WEIGHT)       // 24/600
#define TV_META txt_papel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT)       // 20/500
#define TV_CHIP TXT_AJ_16B                                                 // 22/600
#define TV_GRANDE TXT_G30B                                                 // 40/700
#define TV_DET  TXT_G18M                                                   // 24/500

#define TV_PREV_MAIS SP_R(88)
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
  // A previa e mais larga que o teclado: a lista cede o lado enquanto ele sai.
  listaX = tvColuna() ? SP_LISTA_X1 + (temResultados() ? TV_PREV_MAIS * (1.0f - k) : 0.0f) : SP_LISTA_X0;
  W = listaW = SP_LISTA_XF - listaX;
  for (i = 0; i < nLin; i++) {
    Linha *l = &lin[i];
    int ant = i > 0 ? lin[i - 1].tipo : -1;
    int grupo = l->tipo == L_LIMPAR ? L_RECENTE : l->tipo;
    tvEspacos(l->t2); tvEspacos(l->genero);
    int segue = tvMesmaFaixa(l->tipo) && (ant == L_LIMPAR ? L_RECENTE : ant) == grupo;
    const int cartao = l->tipo == L_PESSOA || grupo == L_RECENTE;   // com placa propria: vai de borda a borda
    if (!segue) x = cartao || !tvMesmaFaixa(l->tipo) ? 0.0f : pad;
    switch (l->tipo) {
      case L_CAB:
        if (ant == L_CARTAZ) y += SP_R(16);
        l->w = W; l->h = SP_R(45); break;
      case L_AVISO: l->w = W; l->h = l->ref ? SP_R(l->t2[0] ? 98 : 59) : l->t2[0] ? SP_R(104) : SP_R(64); break;
      case L_RECENTE: case L_LIMPAR:
        l->w = tvColuna() ? (W - pad) * 0.5f : (W - 2.0f * pad) / 3.0f;
        l->h = SP_R(72); break;
      case L_CARTAZ: l->w = (W - 2.0f * pad - 4.0f * SP_R(16)) / 5.0f; l->h = l->w * 1.5f + SP_R(38); break;
      case L_PESSOA: l->w = (W - pad) * 0.5f; l->h = SP_R(112); break;
      case L_TOPO: l->w = W; l->h = anim_mistura(SP_R(80), SP_R(168), k); break;
      default: l->w = W; l->h = SP_R(80); break;
    }
    if (segue && x + l->w > W + 0.5f) {   // nao coube: proxima faixa
      x = cartao ? 0.0f : pad;
      y += l->h + SP_R(cartao ? 8 : 12);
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
  int r, i, ids[5], n = 0;
  for (r = 0; r < cat_n_fileiras() && n < 5; r++) {
    const CatFileira *cf = cat_fileira(r);
    if (!cf || !cf->titulo[0] || !strcmp(cf->tipo, "channel") || !strcmp(cf->tipo, "channels") ||
        !strcmp(cf->tipo, "tv") || !strcmp(cf->tipo, "live") || !strcmp(cf->tipo, "iptv")) continue;
    for (n = 0, i = 0; i < cf->n && n < 5; i++) {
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
  if (v >= 0) { focoL = v; andouLista = 1; motfoco_andou(&motLin, dx, dy); return; }
  if (dx > 0 || dy > 0) motfoco_limite(&motLin, dx, dy);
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


static float prevInfo;      // 0..1: a sinopse acende quando chega
static float prevParado;    // segundos com a mesma previa inteira na tela
static const CatItem *tvItem(const Linha *l, int *idx);
static void tvFilmesDaPessoa(void);
static void tvTrocaPrevia(void) {
  const CatItem *ci;
  prevL = lin[focoL];
  prevParado = 0.0f;
  ci = tvItem(&prevL, NULL);
  prevInfo = ci && ci->sinopse[0] ? 1.0f : 0.0f;
  tvFilmesDaPessoa();
}
// Quem para num titulo pela metade pede a ficha (so lacunas, com cache). Passar
// correndo pela lista nao gera pedido nenhum.
static void tvFicha(float dt) {
  int idx = -1;
  const CatItem *ci = tvItem(&prevL, &idx);
  if (!ci || prevA < 1.0f) return;
  if (ci->sinopse[0]) prevInfo = anim_politica_reduzida ? 1.0f : fminf(1.0f, prevInfo + dt / 0.23f);
  if (prevParado >= 0.0f && (prevParado += dt) > 0.25f) { prevParado = -1.0f; desc_ficha_curta(&idx, 1); }
}
static void tvPrevia(float dt) {
  int quer = !kbAberto && kbAnim < 0.05f && focoL >= 0 && focoL < nLin && temResultados() &&
             focavel(lin[focoL].tipo) && lin[focoL].tipo != L_RECENTE && lin[focoL].tipo != L_LIMPAR;
  int mesma = quer && !strcmp(prevL.chave, lin[focoL].chave);
  if (anim_politica_reduzida || ajustes_animacoes_reduzidas()) {
    prevA = quer ? 1.0f : 0.0f;
    if (quer && !mesma) tvTrocaPrevia();
    else if (quer) prevL = lin[focoL];
    tvFicha(dt);
    return;
  }
  if (mesma) prevL = lin[focoL];
  prevA += mesma ? dt / 0.23f : -dt / 0.17f;
  prevA = anim_clamp(prevA, 0.0f, 1.0f);
  if (prevA <= 0.0f && quer && !mesma) tvTrocaPrevia();
  tvFicha(dt);
}

// --- Desenho ------------------------------------------------------------------
static void tvLadrilho(GfxRect r, float raio, const char *icone, float lado, float a) {
  if (ajustes_vidro()) gfx_cor(r, raio / r.h, 1, 1, 1, .08f * a);
  else gfx_cor(r, raio / r.h, .141f, .149f, .173f, a);
  if (icone) gfx_icone((GfxRect){ r.x + (r.w - lado) * .5f, r.y + (r.h - lado) * .5f, lado, lado },
                       icone[0] ? icone : "aj_rotate-ccw-clock", .953f, .949f, .937f, .9f * a);
}
// A arte da linha dentro de `r`, para a miniatura e para a previa.
// A pesquisa com a cara do que ela trouxe: a capa guardada; senao, o titulo de mesmo
// nome que ja esta no catalogo; senao, so o termo com o relogio.
static void tvVestir(Linha *l) {
  const BuscaCapa *c = buscasrec_capa(l->ref);
  char alvo[160], nome[200];
  if (c) {
    snprintf(l->arte, sizeof l->arte, "%s", c->arte); snprintf(l->t2, sizeof l->t2, "%s", c->sub);
    l->ref2 = c->redonda;
    return;
  }
  busca_normalizar(l->t1, alvo, sizeof alvo);
  for (int i = 0; i < cat_n(); i++) {
    const CatItem *ci = cat_item(i);
    if (!ci || !ci->poster[0] || !perfil_regra_busca(ci->classificacao)) continue;
    busca_normalizar(ci->titulo, nome, sizeof nome);
    if (strcmp(nome, alvo)) continue;
    snprintf(l->arte, sizeof l->arte, "%s", ci->poster);
    if (strspn(ci->meta, "0123456789") == 4) snprintf(l->t2, sizeof l->t2, "%.4s", ci->meta);
    return;
  }
}
static void tvArte(const Linha *l, GfxRect r, float raio, float a) {
  switch (l->tipo) {
    case L_RECENTE: case L_LIMPAR:
      if (l->ref2 == 1 && l->arte[0] && !tex_falhou(l->arte)) { arte((GfxRect){ r.x, r.y + (r.h - r.w) * .5f, r.w, r.w }, l->arte, .5f, 1, a); break; }
      if (l->arte[0] && !tex_falhou(l->arte)) { arte(r, l->arte, raio / r.h, 0, a); break; }
      tvLadrilho(r, raio, l->tipo == L_LIMPAR ? "aj_trash-2" : "aj_rotate-ccw-clock", SP_R(24), a);
      break;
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
    default:
      // Sem capa: o simbolo do tipo, nao um quadrado vazio.
      if (l->arte[0] && !tex_falhou(l->arte)) arte(r, l->arte, raio / r.h, 0, a);
      else tvLadrilho(r, raio, l->serie ? "aj_tv" : "aj_clapperboard", fminf(SP_R(64), r.w * .55f), a);
      break;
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

static void tvLinhaCorpo(int i, float x, float y, float a) {
  Linha *l = &lin[i];
  const float f = animLin[i], pad = SP_R(12);
  GfxRect r = { x, y, l->w, l->h };
  if (l->tipo == L_CAB) {
    TxtLinha t = txt_linha_corta(SP_SECAO, l->t1, SP_TINTA, 255, r.w - 2.0f * pad);
    txt_desenhar_alpha(t, x + pad, y + SP_R(4), SP_A_APOIO * a);
    if (l->t2[0]) tvTexto(SP_SECAO, l->t2, x + pad + t.w + SP_R(12), y + SP_R(4), SP_R(80), .55f * a);
    return;
  }
  if (l->tipo == L_AVISO) {
    if (l->ref) {   // o aviso do microfone
      float h = tvTexto(TXT_G26B, l->t1, x + SP_R(12), y + SP_R(8), r.w - 2.0f * pad, a);
      tvTexto(TV_DET, l->t2, x + SP_R(12), y + SP_R(18) + h, r.w - 2.0f * pad, SP_A_APOIO * a);
      return;
    }
    float h = tvTexto(l->t2[0] ? TV_GRANDE : TV_TIT, l->t1, x + pad, y + SP_R(4), r.w - 2.0f * pad, a);
    tvTexto(TV_DET, l->t2, x + pad, y + SP_R(10) + h, r.w - 2.0f * pad, SP_A_APOIO * a);
    return;
  }
  if (ponteiro_ativo()) ponteiro_alvo(r.x, r.y, r.w, r.h, focarLinha, NULL, i, 0);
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
  if (painel == P_LISTA && i == focoL && okPress && !okLongo && (l->tipo == L_RECENTE || l->tipo == L_LIMPAR)) {
    float p = anim_clamp((SDL_GetTicks() - okDesde) / (float)NV_HOLD_MS, 0.0f, 1.0f);   // solte antes de encher e nao apaga
    if (p > .02f) gfx_cor((GfxRect){ r.x + SP_R(20), r.y + r.h - SP_R(8), (r.w - SP_R(40)) * p, SP_R(4) }, .5f, .953f, .949f, .937f, .9f * a);
  }
  { // Miniatura e dois textos. O melhor resultado cresce com o teclado aberto.
    float k = l->tipo == L_TOPO ? anim_suave(kbAnim) : 0.0f, h = r.h - 2.0f * pad, w, tx, tw, ty, bloco;
    TxtLinha t, m, g = { 0, 0, 0 };
    switch (l->tipo) {
      case L_TOPO: w = anim_mistura(SP_R(40), l->paisagem ? SP_R(256) : SP_R(96), k); break;
      case L_TITULO: case L_RECENTE: case L_LIMPAR: w = SP_R(40); break;
      case L_COLECAO: case L_CANAL: w = SP_R(100); break;
      default: w = h; break;
    }
    if (l->tipo == L_TOPO && k < .35f && l->base[0] && !tex_falhou(l->base))   // miniatura em pe: o cartaz, nao a arte deitada
      arte((GfxRect){ r.x + pad, r.y + pad, w, h }, l->base, SP_R(NV_R_BADGE) / h, 0, a);
    else tvArte(l, (GfxRect){ r.x + pad, r.y + pad, w, h }, SP_R(NV_R_BADGE), a);
    tx = r.x + pad + w + anim_mistura(SP_R(20), SP_R(28), k);
    tw = r.x + r.w - tx - pad;
    if (l->estado) {   // continuar, assistido ou na lista, na ponta da linha
      static const char *const IC[] = { NULL, "aj_play", "aj_check", "aj_bookmark" };
      float lado = SP_R(26);
      gfx_icone((GfxRect){ r.x + r.w - pad - SP_R(8) - lado, r.y + (r.h - lado) * .5f, lado, lado }, IC[l->estado],
                .953f, .949f, .937f, anim_mistura(SP_A_APOIO, 1.0f, f) * a);
      tw -= lado + SP_R(24);
    }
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

// O foco levanta a propria linha (guia de movimento): chip e cartaz 1,06, cartao de
// pessoa 1,03 e a linha larga so 1,012, para nao encostar na borda da ilha.
static void tvLinha(int i, float x, float y, float a) {
  const Linha *l = &lin[i];
  const int foc = painel == P_LISTA && i == focoL;
  const float e = l->tipo == L_CARTAZ ? 1.0f
                : l->tipo == L_PESSOA || l->tipo == L_RECENTE || l->tipo == L_LIMPAR ? 1.03f : 1.012f;
  int mot = l->tipo == L_CAB || l->tipo == L_AVISO ? 0 : mot_ini((GfxRect){ x, y, l->w, l->h }, &movLin[i], foc ? &motLin : NULL, e, 0.0f);
  tvLinhaCorpo(i, x, y, a);
  mot_fim(mot);
}

// O titulo por tras da linha, se ainda e o mesmo (o catalogo pode ter mudado).
static const CatItem *tvItem(const Linha *l, int *idx) {
  int i;
  if (modoTV || modoAjustes || (l->tipo != L_TITULO && l->tipo != L_TOPO)) return NULL;
  i = cat_indice_vivo(l->ref, l->id);
  if (idx) *idx = i;
  return i >= 0 ? cat_item(i) : NULL;
}
static void tvJunta(char *d, size_t n, const char *s) {
  size_t k = strlen(d);
  if (s && s[0] && k < n) snprintf(d + k, n - k, "%s%s", k ? " \xc2\xb7 " : "", s);
}
// O que a pessoa ja fez com o titulo: continuar, assistido, na lista.
static const char *tvEstado(const CatItem *ci, char *d, size_t n) {
  d[0] = 0;
  if (ci->progresso > 0 && ci->progresso < 90) {
    if (ci->temporada > 0 && ci->restanteMin > 0)
      snprintf(d, n, i18n("Continuar T%d:E%d · faltam %d min"), ci->temporada, ci->episodio, ci->restanteMin);
    else snprintf(d, n, "%s", i18n("Continuar assistindo"));
    return "aj_play";
  }
  if (cat_visto(ci)) { snprintf(d, n, "%s", i18n("Assistido")); return "aj_check"; }
  if (ci->naLista) { snprintf(d, n, "%s", i18n("Na sua lista")); return "aj_bookmark"; }
  return NULL;
}
static float tvEstadoDesenha(const CatItem *ci, float x, float y, float w, float a) {
  char s[120];
  const char *ic = tvEstado(ci, s, sizeof s);
  float h, lado = SP_R(22);
  if (!ic) return 0.0f;
  h = tvTexto(TV_TIT, s, x + lado + SP_R(10), y, w - lado - SP_R(10), a);
  gfx_icone((GfxRect){ x, y + (h - lado) * .5f, lado, lado }, ic, .953f, .949f, .937f, a);
  return h + SP_R(10);
}
// Sinopse ate onde couber e, na ultima linha, o elenco (ou a direcao).
static void tvSinopse(const CatItem *ci, float x, float y, float w, float base, float a) {
  char gente[220] = "", linha[260] = "";
  const float lh = SP_R(28);
  int i, n;
  for (i = 0; i < ci->nElenco && i < 5; i++) {
    size_t k = strlen(gente);
    if (ci->elenco[i].nome[0]) snprintf(gente + k, sizeof gente - k, "%s%s", k ? ", " : "", ci->elenco[i].nome);
  }
  if (gente[0]) snprintf(linha, sizeof linha, "%s: %s", i18n("Elenco"), gente);
  else if (ci->direcao[0]) snprintf(linha, sizeof linha, i18n("Direção de %s"), ci->direcao);
  n = (int)((base - y - (linha[0] ? SP_R(66) : 0.0f)) / lh);
  if (n > 9) n = 9;
  if (ci->sinopse[0] && n > 0)
    y += txt_bloco_corta(TXT_ILHA_APOIO, ci->sinopse, SP_TINTA, x, y, w, lh, SP_A_META * a, n) + SP_R(10);
  if (linha[0] && y + lh <= base + 1.0f)
    txt_bloco_corta(TXT_ILHA_APOIO, linha, SP_TINTA, x, y, w, lh, SP_A_APOIO * a, y + 2.0f * lh <= base + 1.0f ? 2 : 1);
}

// PREVIA DE TITULO, sem vao: a imagem deitada ocupa a largura toda; sem ela, o
// cartaz fica a esquerda e os fatos preenchem o lado.
static void tvPreviaTitulo(const Linha *l, const CatItem *ci, float x, float y, float w, float a) {
  const float pad = SP_R(12), base = y + tvAlto() - SP_CPAD_T - SP_CPAD_B;
  char fatos[240] = "", nota[24] = "", est[120];
  const char *fundo = l->fundoCerto ? l->fundo : ci->backdrop;
  const int larga = fundo[0] && strcmp(fundo, ci->poster) && !tex_falhou(fundo);
  const int estado = tvEstado(ci, est, sizeof est) != NULL;
  if (ci->nota > 0) snprintf(nota, sizeof nota, "\xe2\x98\x85 %d%c%d", ci->nota / 10, ajustes_idioma_ingles() ? '.' : ',', ci->nota % 10);
  if (larga) {
    GfxRect r = { x, y, w, w * 9.0f / 16.0f };
    arte(r, fundo, SP_R(NV_R_TILE) / r.h, 0, a);
    if (ci->progresso > 0 && ci->progresso < 90) {   // quanto ja foi visto, dentro da imagem
      GfxRect t = { r.x + pad, r.y + r.h - SP_R(16), r.w - 2.0f * pad, SP_R(6) };
      gfx_cor(t, .5f, 0, 0, 0, .55f * a);
      gfx_cor((GfxRect){ t.x, t.y, fmaxf(t.h, t.w * (float)ci->progresso / 100.0f), t.h }, .5f, .953f, .949f, .937f, a);
    }
    x += pad; w -= 2.0f * pad; y += r.h + SP_R(14);
    y += tvTexto(TV_GRANDE, l->t1, x, y, w, a) + SP_R(4);
    tvJunta(fatos, sizeof fatos, ci->meta); tvJunta(fatos, sizeof fatos, rotuloTipo(ci->tipo));
    tvJunta(fatos, sizeof fatos, ci->classificacao); tvJunta(fatos, sizeof fatos, nota);
    tvEspacos(fatos);
    y += tvMeta(TV_DET, fatos, x, y, w, SP_A_META * a) + SP_R(4);
    if (estado) y += tvEstadoDesenha(ci, x, y + SP_R(2), w, a);
    else if (l->genero[0]) y += tvTexto(TXT_ILHA_GENERO, l->genero, x, y, w, SP_A_APOIO * a) + SP_R(10);
  } else {
    GfxRect r = { x, y, SP_R(184), SP_R(276) };
    float fx = x + r.w + SP_R(20), fw = w - r.w - SP_R(20) - pad, fy = y + SP_R(4);
    if (l->tipo == L_TOPO && l->base[0]) arte(r, l->base, SP_R(NV_R_TILE) / r.h, 0, a);
    else if (l->arte[0] && !tex_falhou(l->arte)) arte(r, l->arte, SP_R(NV_R_TILE) / r.h, 0, a);
    else tvLadrilho(r, SP_R(NV_R_TILE), !strcmp(ci->tipo, "series") ? "aj_tv" : "aj_clapperboard", SP_R(64), a);
    fy += txt_bloco_corta(TV_GRANDE, l->t1, SP_TINTA, fx, fy, fw, SP_R(44), a, 3) + SP_R(8);
    if (nota[0]) fy += tvMeta(TV_TIT, nota, fx, fy, fw, a) + SP_R(6);
    tvJunta(fatos, sizeof fatos, rotuloTipo(ci->tipo)); tvJunta(fatos, sizeof fatos, ci->classificacao);
    fy += tvTexto(TV_DET, fatos, fx, fy, fw, SP_A_META * a) + SP_R(4);
    if (ci->meta[0]) { snprintf(fatos, sizeof fatos, "%s", ci->meta); tvEspacos(fatos);
                       fy += tvTexto(TV_DET, fatos, fx, fy, fw, SP_A_META * a) + SP_R(4); }
    if (l->genero[0] && fy + SP_R(58) < r.y + r.h + SP_R(8))
      txt_bloco_corta(TXT_ILHA_GENERO, l->genero, SP_TINTA, fx, fy + SP_R(2), fw, SP_R(28), SP_A_APOIO * a, 2);
    x += pad; w -= 2.0f * pad; y += r.h + SP_R(18);
    if (estado) y += tvEstadoDesenha(ci, x, y, w, a);
  }
  tvSinopse(ci, x, y, w, base, a * anim_suave(prevInfo));
}

// PESSOA: o retrato em pe, como um cartaz, com o nome e o papel ao lado, e
// embaixo os titulos pelos quais e conhecida (os do TMDB; senao, os que ja estao
// no catalogo com ela no elenco).
static struct { char nome[96], url[240]; } prevFilmes[3];
static int prevNFilmes;
static void tvFilmesDaPessoa(void) {
  SpotPessoa sp;
  int i, j, k;
  prevNFilmes = 0;
  if (prevL.tipo != L_PESSOA || prevL.tmdb <= 0) return;
  for (i = 0; i < SPP_MAX && spotpessoa_item(consulta, i, &sp); i++) {
    if (sp.tmdb != prevL.tmdb) continue;
    for (k = 0; k < 3; k++) if (sp.filmes[k].nome[0] && sp.filmes[k].poster[0] == '/') {
      snprintf(prevFilmes[prevNFilmes].nome, sizeof prevFilmes[0].nome, "%s", sp.filmes[k].nome);
      snprintf(prevFilmes[prevNFilmes++].url, sizeof prevFilmes[0].url, "https://image.tmdb.org/t/p/w342%s", sp.filmes[k].poster);
    }
  }
  for (i = 0; !(prevNFilmes >= 3) && i < cat_n(); i++) {
    const CatItem *ci = cat_item(i);
    if (!ci || !ci->poster[0] || strlen(ci->poster) >= sizeof prevFilmes[0].url || !perfil_regra_busca(ci->classificacao)) continue;
    for (j = 0; j < ci->nElenco; j++) if (ci->elenco[j].tmdb == prevL.tmdb) break;
    if (j >= ci->nElenco) continue;
    for (k = 0; k < prevNFilmes; k++) if (!strcmp(prevFilmes[k].nome, ci->titulo)) break;
    if (k < prevNFilmes) continue;
    snprintf(prevFilmes[prevNFilmes].nome, sizeof prevFilmes[0].nome, "%s", ci->titulo);
    snprintf(prevFilmes[prevNFilmes++].url, sizeof prevFilmes[0].url, "%s", ci->poster);
  }
}
static void tvPreviaPessoa(const Linha *l, float x, float y, float w, float a) {
  const float pad = SP_R(12);
  GfxRect r = { x, y, SP_R(208), SP_R(208) };
  float fx = x + r.w + SP_R(24), fw = w - r.w - SP_R(24) - pad, fy, cw;
  char foto[sizeof l->arte], rot[80], *p185;
  int i;
  snprintf(foto, sizeof foto, "%s", l->arte);
  if ((p185 = strstr(foto, "/w185/"))) memcpy(p185, "/h632/", 6);   // aqui a foto e grande
  if (foto[0] && !tex_falhou(foto)) arte(r, foto, .5f, 1, a);
  else tvLadrilho(r, r.h * .5f, "aj_user-round", SP_R(80), a);
  snprintf(rot, sizeof rot, i18n("Conhecido por  %s"), "");
  for (size_t n = strlen(rot); n && rot[n - 1] == ' '; ) rot[--n] = 0;
  { // nome e rotulo centrados ao lado do retrato; os titulos sao os cartazes embaixo
    TxtLinha n = txt_linha(TV_GRANDE, l->t1, SP_TINTA, 255);
    int linhas = n.w > fw ? 2 : 1;
    fy = r.y + (r.h - (float)linhas * SP_R(44) - SP_R(36)) * .5f;
    fy += txt_bloco_corta(TV_GRANDE, l->t1, SP_TINTA, fx, fy, fw, SP_R(44), a, 2) + SP_R(8);
    if (prevNFilmes) tvTexto(TV_DET, rot, fx, fy, fw, SP_A_APOIO * a);
    else if (l->t2[0]) txt_bloco_corta(TV_DET, l->t2, SP_TINTA, fx, fy, fw, SP_R(31), SP_A_META * a, 3);
  }
  y += r.h + SP_R(20);
  cw = (w - 2.0f * SP_R(14)) / 3.0f;
  for (i = 0; i < prevNFilmes; i++) {
    GfxRect p = { x + (float)i * (cw + SP_R(14)), y, cw, cw * 1.5f };
    if (!tex_falhou(prevFilmes[i].url)) arte(p, prevFilmes[i].url, SP_R(16) / p.h, 0, a);
    else tvLadrilho(p, SP_R(16), "aj_clapperboard", SP_R(48), a);
    txt_bloco_corta(TXT_ILHA_APOIO, prevFilmes[i].nome, SP_TINTA, p.x + SP_R(4), p.y + p.h + SP_R(8), cw - SP_R(4), SP_R(24), SP_A_META * a, 2);
  }
}

static void tvDesenhaPrevia(float dy, float a) {
  const Linha *l = &prevL;
  float x = SP_KB_X, y = SP_KB_Y + dy, w = SP_KB_W + TV_PREV_MAIS, tx = x + SP_R(12), tw = w - SP_R(24), h;
  GfxRect r = { x, y, w, w * 9.0f / 16.0f };
  a *= anim_suave(prevA);
  if (a < .01f || corpoH < SP_R(300)) return;
  { const CatItem *ci = tvItem(l, NULL);
    if (ci) { tvPreviaTitulo(l, ci, x, y, w, a); return; } }
  if (l->tipo == L_PESSOA) { tvPreviaPessoa(l, x, y, w, a); return; }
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
