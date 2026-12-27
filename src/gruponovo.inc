// Fluxo 07 · NOITE EM GRUPO (pranchas YKXv4, qALgS, JepYd, Ld623, tk9GQ, cTq8a).
// Incluido por src/grupoui.c. Os filmes na mesa, um filme por vez em tela
// cheia e o que venceu tomando a tela: pequeno em cima, a frase grande embaixo.
#define GN_X     96.0f
#define GN_W   1728.0f

static void desenhar_wash(const GrupoMotor *m, GrupoFase fase, float a) {
  static F07Cena cena;
  static char id[GR_IMDB_MAX], url[NV_ARTE_URL_MAX];
  const GrupoCarta *c = fase == GR_MATCH && gr_vencedor(m) ? &m->pilha[m->vencedorIdx] :
                        fase == GR_VOTANDO && m->cartaAtual >= 0 && m->cartaAtual < m->nPilha ? &m->pilha[m->cartaAtual] : NULL;
  if (c && strcmp(id, c->imdb)) {          // a carta pode vir da sala sem cena
    snprintf(id, sizeof id, "%s", c->imdb);
    if (c->backdrop[0] && strcmp(c->backdrop, c->poster)) snprintf(url, sizeof url, "%s", c->backdrop);
    else f07_cena_achar(c->imdb, c->poster, url, sizeof url, NULL, 0);
  }
  f07_social_fundo(a);
  f07_cena_desenhar(&cena, c ? url : "", 1.05f, anim_dt_quadro, a);
}

static void gn_topo(const char *pagina, const char *frase, const char *apoio, float a) {
  gr_linha(TXT_VOD_40B, pagina, GN_X, 86, 1400, NV_C_GLASS_FG_66, a, 0);
  gr_linha(TXT_VOD_52B, frase, GN_X, 156, 1400, NV_C_GLASS_FG, a, 0);
  gr_linha(TXT_VOD_26M, apoio, GN_X, 216, 1400, NV_C_GLASS_FG_66, a, 0);
}

static const char *gn_nome(const GrupoMembro *mb) {
  return mb->eu ? i18n("Você") : mb->nome[0] ? mb->nome : i18n("Colega");
}

static void gn_rosto(float x, float y, float d, const GrupoMembro *mb, int i, float a) {
  if (d <= NV_GR_PESSOA_D) { gr_avatar((GfxRect){x, y, d, d}, mb, i, a); return; }
  // A inicial acompanha o tamanho do rosto.
  int cresce = !gfx_transformado();
  if (cresce) gfx_transformar(x + d * .5f, y + d * .5f, d / NV_GR_PESSOA_D, 0, 0);
  gr_avatar((GfxRect){x + (d - NV_GR_PESSOA_D) * .5f, y + (d - NV_GR_PESSOA_D) * .5f, NV_GR_PESSOA_D, NV_GR_PESSOA_D}, mb, i, a);
  if (cresce) gfx_sem_transformar();
}

// ------------------------------------------------------------------- montar
static void gn_convite(const GrupoMotor *m, float a) {
  const float x = 1352, w = 440, passo = 84;
  const int aoVivo = G.aberta ? m->conectado : G.salaAoSair;
  float y = aoVivo ? 562 : 424, h = y - 304 + passo * (float)m->nMembros + 16;
  if (y + h > 1000) h = fminf(h, 1000 - 304);
  gr_painel((GfxRect){1320, 304, 504, h}, a);
  if (aoVivo) {
    GfxRect qr = {x, 336, 190, 190};
    if (G.qrTex) {
      gr_tok(qr, 20.0f / qr.h, NV_C_QR_PAPER, a);
      gfx_rect((GfxRect){qr.x + 12, qr.y + 12, 166, 166}, G.qrTex, GFX_SNAP, 0, 0, 0, 0, 1, 1, 1, a);
    }
    char cod[GR_CODIGO_MAX + 2];
    if (strlen(m->codigo) == 6) snprintf(cod, sizeof cod, "%.3s %.3s", m->codigo, m->codigo + 3);
    else snprintf(cod, sizeof cod, "%s", m->codigo);
    float tx = G.qrTex ? 1570 : x, tw = 1800 - tx;
    gr_linha(TXT_VOD_22M, i18n("Entrar pelo celular"), tx, 374, tw, NV_C_GLASS_FG_66, a, 0);
    gr_linha(TXT_VOD_40B, cod, tx, 424, tw, NV_C_GLASS_FG, a, 0);
    txt_bloco_corta_bruto(TXT_VOD_18M, i18n("Votos secretos, junto com a TV."), GFX_TOK_BYTES(NV_C_GLASS_FG),
                          tx, 462, tw, 22, a * GFX_TOK_A(NV_C_GLASS_FG_66), 3);
  } else {
    gr_linha(TXT_VOD_22M, i18n("Modo local nesta TV"), x, 348, w, NV_C_GLASS_FG, a, 0);
    gr_linha(TXT_VOD_18M, i18n("Sem sala ao vivo. Os votos são dados aqui, um de cada vez."), x, 380, w, NV_C_GLASS_FG_66, a, 0);
  }
  for (int i = 0; i < m->nMembros && y < 960; i++, y += passo) {
    const GrupoMembro *mb = &m->membros[i];
    int aqui = mb->eu || mb->online;
    gn_rosto(x, y, 60, mb, i, a);
    gr_linha(TXT_VOD_22S, mb->nome[0] ? mb->nome : i18n("Colega"), x + 80, y + 18, w - 130, NV_C_GLASS_FG, a, 0);
    gr_linha(TXT_VOD_18M, i18n(mb->eu ? "Na TV" : aqui ? "Já entrou" : "Ainda não chegou"), x + 80, y + 46, w - 130, NV_C_GLASS_FG_66, a, 0);
    gr_tok((GfxRect){x + w - 24, y + 23, 14, 14}, .5f, aqui ? NV_C_STATUS_GREEN : NV_C_GLASS_FG_45, a);
  }
}

static void gn_filtros(const GrupoMotor *m, float a) {
  static const char *const TIPO[] = {"Filmes e séries", "Só filmes", "Só séries"};
  static const char *const DUR[] = {"Qualquer duração", "Até 2 h", "Mais de 2 h"};
  static const char *const CLIMA[] = {"Qualquer clima", "Para pensar", "Épico", "Tenso", "Leve"};
  const GrAcao b[] = {
    {i18n(TIPO[m->filtro.tipo % 3]), "aj_chevron-down", Z_MONT_TIPO, 0, 0, 0},
    {i18n(DUR[m->filtro.dur % 3]), "aj_chevron-down", Z_MONT_TIPO, 1, 0, 0},
    {i18n(CLIMA[gr_clima(m->filtro.climas)]), "aj_chevron-down", Z_MONT_TIPO, 2, 0, 0},
    {i18n("Embaralhar"), "aj_shuffle", Z_MONT_TIPO, 3, 0, 0}
  };
  float x = GN_X;
  for (int i = 0; i < 4; i++) {
    float w = pn_fino_w(b[i].nome, b[i].icone);      // filtro: o botao fino
    gr_botao(b[i], (GfxRect){x + gr_lado(b, 4, i), 212, w, PN_FINO_H}, a);
    x += w + 8;
  }
}

static void desenhar_montando(const GrupoMotor *m, float a) {
  const float cw = 212, passo = 232, topo = 304;
  char frase[96];
  if (m->nPilha == 1) snprintf(frase, sizeof frase, "%s", i18n("1 título na mesa"));
  else if (m->nPilha) snprintf(frase, sizeof frase, i18n("%d títulos na mesa"), m->nPilha);
  else snprintf(frase, sizeof frase, "%s", i18n("Nada combina com esses filtros"));
  gn_topo(i18n("Noite em grupo"), frase, NULL, a);
  gn_filtros(m, a);
  gn_convite(m, a);
  if (!m->nPilha) {
    for (int i = 0; i < 5; i++) gr_tok((GfxRect){GN_X + passo * (float)i, topo, cw, cw * 1.5f}, PN_CARTAZ_R / (cw * 1.5f), ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, a);
  } else {
    int n = m->nPilha < NV_GR_PILHA_VIS ? m->nPilha : NV_GR_PILHA_VIS;
    if (G.zona == Z_MONT_PILHA && G.idx < G.pilhaDesl) G.pilhaDesl = G.idx;
    if (G.zona == Z_MONT_PILHA && G.idx >= G.pilhaDesl + n) G.pilhaDesl = G.idx - n + 1;
    if (G.pilhaDesl > m->nPilha - n) G.pilhaDesl = m->nPilha - n;
    if (G.pilhaX > m->nPilha - n) G.pilhaX = m->nPilha - n;
    // O cartaz em foco cresce por cima; os vizinhos abrem 5 px e baixam 30%.
    static const char fila;
    const float acesa = fminf(1, pn_vivo(&fila, 0, G.aberta && !G.modalSugerir && G.zona == Z_MONT_PILHA));
    for (int passe = 0; passe < 2; ++passe)
    for (int item = (int)G.pilhaX; item < m->nPilha && item <= G.pilhaX + n; ++item) {
      const GrupoCarta *c = &m->pilha[item];
      float pos = item - G.pilhaX, f = gr_foco(Z_MONT_PILHA, item);
      float ia = a * anim_clamp(1 - 2 * fmaxf(-pos, pos - (n - 1)), 0, 1), k = 1 + (PN_CARTAZ - 1) * f;
      if (ia <= 0 || (f > .3f) != passe) continue;
      GfxRect r = {GN_X + pos * passo + pn_limX * acesa, topo, cw, cw * 1.5f};
      if (item) r.x += NV_MV_VIZINHO_PX * gr_foco(Z_MONT_PILHA, item - 1);
      if (item + 1 < m->nPilha) r.x -= NV_MV_VIZINHO_PX * gr_foco(Z_MONT_PILHA, item + 1);
      const float luz = 1 - (1 - PN_VIZINHO) * acesa * (1 - fminf(f, 1));
      registrar_foco_mouse(r, Z_MONT_PILHA, item);
      desenhar_poster((GfxRect){r.x - r.w * (k - 1) * .5f, r.y - r.h * (k - 1) * .5f - NV_MV_FOCO_LIFT * f, r.w * k, r.h * k}, c, ia * luz);
      gr_linha(TXT_VOD_22S, c->titulo, r.x, 658 + 10 * f, cw, NV_C_GLASS_FG, ia * luz, 0);
      gr_linha(TXT_VOD_18M, c->extra ? i18n("Sugestão da noite") : c->durLabel, r.x, 690 + 10 * f, cw, NV_C_GLASS_FG_66, ia * luz, 0);
    }
  }
  const GrAcao b[] = {
    {i18n("Começar a votação"), "aj_vote", Z_MONT_ACOES, 0, !m->nPilha, 0},
    {i18n("Sugerir título"), "aj_plus", Z_MONT_ACOES, 1, !gr_tem_sugestao(m), 0},
    {i18n("Limpar filtros"), "aj_rotate-ccw", Z_MONT_ACOES, 2, 0, 0}
  };
  gr_acoes(b, gr_tem_filtro(m) || !m->nPilha ? 3 : 2, GN_X, 770, 1140, a);
}

// ------------------------------------------------------------------- sugerir
static void desenhar_modal_sugerir(const GrupoMotor *m, float pagina) {
  const float v = G.folha.v, a = pagina * v, passo = 138, larg = 860;
  int total = m->nSugestoes + (G.aceitaIdx >= 0), n = total < 5 ? total : 5;
  if (n < 1) n = 1;
  if (a <= 0) return;
  if (G.modalSugerir) { ponteiro_camada(); ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, gr_voltar_folha, 0, 0); }
  f07_social_fundo(a);
  gn_topo(i18n("Sugerir título"), i18n("Da sua lista"), NULL, a);
  if (G.modalIdx > total) G.modalIdx = total;
  if (G.modalIdx < G.modalDesl) G.modalDesl = G.modalIdx;
  if (G.modalIdx >= G.modalDesl + n && G.modalIdx < total) G.modalDesl = G.modalIdx - n + 1;
  if (G.modalDesl > total - n) G.modalDesl = total > n ? total - n : 0;
  static const char dono;
  for (int i = (int)G.folhaX; i <= G.folhaX + n && i < total; ++i) {
    const float pos = i - G.folhaX, borda = anim_clamp(1 - 2 * fmaxf(-pos, pos - (n - 1)), 0, 1);
    if (borda <= 0) continue;
    int indice = G.aceitaIdx >= 0 && i > G.aceitaIdx ? i - 1 : i;
    int fora = i != G.aceitaIdx && gr_na_pilha(m, indice);
    const GrupoCarta *s = i == G.aceitaIdx ? &G.aceita : &m->sugestoes[indice];
    const float f = pn_vivo(&dono, i, G.modalSugerir && G.modalIdx == i);
    float ia = a * borda * (fora ? GFX_TOK_A(NV_C_GLASS_FG_45) : 1);
    GfxRect r = {GN_X, 222 + pos * passo + pn_limY, larg, 124};
    if (!fora) registrar_foco_mouse(r, Z_MODAL_SUG, i);
    pn_placa(pn_maior(r, 5, 5, f), PN_CARTAO_R, 0, f, ia);
    unsigned tinta = pn_tinta(NV_C_GLASS_FG, f);
    desenhar_poster((GfxRect){r.x + 20, r.y + 14, 64, 96}, s, ia);
    char meta[128];
    if (fora) snprintf(meta, sizeof meta, "%s", i18n("Já está na mesa"));
    else if (s->ano > 0) snprintf(meta, sizeof meta, "%d%s%s", s->ano, s->durLabel[0] ? " · " : "", s->durLabel);
    else snprintf(meta, sizeof meta, "%s", s->durLabel);
    gr_linha(TXT_VOD_26B, s->titulo, r.x + 108, r.y + 46, larg - 140, tinta, ia, 0);
    gr_linha(TXT_VOD_22M, meta, r.x + 108, r.y + 84, larg - 140, pn_tinta2(NV_C_GLASS_FG_66, f), ia, 0);
  }
  // O cartaz grande e o do item em foco, trocando no lugar.
  for (int i = 0; i < total; i++) {
    float f = foco_vivo(&dono, 100 + i, G.modalIdx == i);
    if (f <= .01f) continue;
    int indice = G.aceitaIdx >= 0 && i > G.aceitaIdx ? i - 1 : i;
    desenhar_poster((GfxRect){1120, 222, 400, 600}, i == G.aceitaIdx ? &G.aceita : &m->sugestoes[indice], a * f);
  }
  { const float f = pn_vivo(&dono, 99, G.modalSugerir && G.modalIdx == total);
    const char *rot = i18n("Fechar");
    GfxRect r = {GN_X, 222 + passo * (float)n + 14, gr_medir(TXT_VOD_22S, rot) + 64, MODAL21_BOTAO_H};
    registrar_foco_mouse(r, Z_MODAL_SUG, total);
    unsigned tinta = gr_pilula(r, f, NV_C_GLASS_FG, 0, a);
    gr_linha(TXT_VOD_22S, rot, r.x, r.y + r.h * .5f, r.w, tinta, a, 1); }
}

// ------------------------------------------------------------------- votar
static void gn_quem_votou(const GrupoMotor *m, float x, float y, float a) {
  for (int i = 0; i < m->nMembros; i++) {
    const GrupoMembro *mb = &m->membros[i];
    int pos = mb->eu && m->cartaAtual < m->nPilha ? m->cartaAtual + 1 : mb->pos;
    char s[128];
    if (mb->pronto || (mb->eu && m->cartaAtual >= m->nPilha)) snprintf(s, sizeof s, i18n("%s: pronto"), gn_nome(mb));
    else {
      char c[48];
      snprintf(c, sizeof c, i18n("%d de %d"), pos, m->nPilha);
      snprintf(s, sizeof s, "%s: %s", gn_nome(mb), c);
    }
    float w = 66 + gr_medir(TXT_VOD_22M, s);
    if (x + w > NV_TELA_W - GN_X) break;
    gn_rosto(x, y, 52, mb, i, a);
    gr_linha(TXT_VOD_22M, s, x + 66, y + 26, 600, NV_C_GLASS_FG, a, 0);
    x += w + 42;
  }
}

static float gn_carta(const GrupoMotor *m, int i, float a) {
  const GrupoCarta *c = &m->pilha[i];
  const float x = 600, w = 1160;
  char cont[64], ano[24] = {0}, meta[512] = {0};
  snprintf(cont, sizeof cont, i18n("Título %d de %d"), i + 1, m->nPilha);
  gr_linha(TXT_VOD_22M, cont, x, 184, w, NV_C_GLASS_FG_88, a, 0);
  gr_linha(gr_medir(TXT_VOD_88B, c->titulo) <= w ? TXT_VOD_88B : TXT_VOD_52B, c->titulo, x, 264, w, NV_C_GLASS_FG, a, 0);
  if (c->ano > 0) snprintf(ano, sizeof ano, "%d", c->ano);
  const char *campos[] = {ano, c->durLabel, c->generos};
  for (size_t k = 0; k < sizeof campos / sizeof campos[0]; ++k) {
    size_t n = strlen(meta);
    if (*campos[k]) snprintf(meta + n, sizeof meta - n, "%s%s", n ? " · " : "", campos[k]);
  }
  gr_linha(TXT_VOD_26M, meta, x, 344, w, NV_C_GLASS_FG_88, a, 0);
  return txt_bloco_corta_bruto(TXT_VOD_26M, c->pitch, GFX_TOK_BYTES(NV_C_GLASS_FG), x, 380, 760, 38, a, 3);
}

static void desenhar_votando(const GrupoMotor *m, float a) {
  if (m->cartaAtual < 0 || m->cartaAtual >= m->nPilha) {
    gn_topo(i18n("Noite em grupo"), i18n("Seus votos estão dados"), i18n("Os votos aparecem quando todos terminarem."), a);
    int n = m->nPilha < 8 ? m->nPilha : 8;
    for (int i = 0; i < n; i++)
      desenhar_poster((GfxRect){GN_X + 200.0f * (float)i, 296, 180, 270}, &m->pilha[i], a * (m->pilha[i].meuVoto > 0 ? 1 : .35f));
    gn_quem_votou(m, GN_X, 612, a);
    const GrAcao fim[] = {
      {i18n("Fechar e revelar agora"), "aj_circle-check", Z_VOT_ACOES, 0, 0, 0},
      {i18n("Voltar última carta"), "aj_undo-2", Z_VOT_ACOES, 1, 0, 0}
    };
    gr_acoes(fim, 2, GN_X, 724, GN_W, a);
    return;
  }
  const int super = grupo_motor_super_disponivel(m);
  const GfxRect poster = {GN_X, 150, 440, 660};
  // A carta que saiu fica por baixo ate a nova cobrir; o texto dela sai antes.
  const int trocando = G.cartaT < 1 && G.cartaSai >= 0 && G.cartaSai < m->nPilha;
  if (trocando) {
    desenhar_poster(poster, &m->pilha[G.cartaSai], a);
    gn_carta(m, G.cartaSai, a * anim_clamp(1 - G.cartaT / .4f, 0, 1));
  }
  desenhar_poster(poster, &m->pilha[m->cartaAtual], trocando ? a * G.cartaT : a);
  gn_carta(m, m->cartaAtual, trocando ? a * anim_clamp((G.cartaT - .3f) / .7f, 0, 1) : a);
  // Os botoes nao andam com a sinopse: o proximo voto cai no mesmo lugar.
  const GrAcao votos[] = {
    {i18n("Passar"), "aj_x", Z_VOT_ACOES, 0, 0, 0},
    {i18n("Topo"), "aj_thumbs-up", Z_VOT_ACOES, 2, 0, 0},
    {i18n("Quero muito"), "aj_sparkles", Z_VOT_ACOES, 1, 0, 0}
  };
  gr_acoes(votos, super ? 3 : 2, 600, 520, 1160, a);
  gr_linha(TXT_VOD_22M, super ? i18n("“Quero muito” vale em dobro. Você tem um por rodada.") : i18n("Você já usou o seu “Quero muito” nesta rodada."),
           600, 636, 1160, NV_C_GLASS_FG_88, a, 0);
  gn_quem_votou(m, 600, 724, a);
  const GrAcao rodape[] = {
    {i18n("Voltar última carta"), "aj_undo-2", Z_VOT_ACOES, 3, 0, 0},
    {i18n("Encerrar votação"), "aj_circle-check", Z_VOT_EXTRA, 0, 0, 0}
  };
  gr_acoes(rodape, m->nMembros > 1 ? 2 : 1, GN_X, 880, GN_W, a);
}

// ------------------------------------------------------------------- resultado
static void gn_sem_match(const GrupoMotor *m, float a) {
  gn_topo(i18n("Noite em grupo"), i18n("Nada ganhou hoje"), i18n("Ninguém topou estes títulos. Mudar uma coisa só costuma resolver."), a);
  int n = m->nPilha < 8 ? m->nPilha : 8;
  for (int i = 0; i < n; i++)
    desenhar_poster((GfxRect){GN_X + 196.0f * (float)i, 300, 180, 270}, &m->pilha[i], a * .35f);
  const GrAcao b[] = {
    {i18n("Tentar títulos de até 2 h"), "aj_timer", Z_MATCH_ACOES, 1, 0, 0},
    {i18n("Trocar o clima"), "aj_sparkles", Z_MATCH_ACOES, 3, 0, 0},
    {i18n("Sugerir título"), "aj_plus", Z_MATCH_ACOES, 2, !gr_tem_sugestao(m), 0}
  };
  gr_acoes(b, 3, GN_X, 640, GN_W, a);
}

static void desenhar_match(const GrupoMotor *m, float a) {
  if (!gr_vencedor(m)) { gn_sem_match(m, a); return; }
  const GrupoCarta *c = &m->pilha[m->vencedorIdx];
  float x = GN_X;
  for (int i = 0; i < m->nMembros; i++) {
    if (grupo_motor_voto_membro_visivel(m, i, m->vencedorIdx) <= 0) continue;
    gn_rosto(x, 300, 72, &m->membros[i], i, a);
    x += 84;
  }
  gr_linha(TXT_VOD_26B, i18n(m->unanime ? "Todo mundo quer este" : "O mais votado"), GN_X, 418, 1400, NV_C_GLASS_FG, a, 0);
  gr_linha(gr_medir(TXT_VOD_88B, c->titulo) <= 1400 ? TXT_VOD_88B : TXT_VOD_52B, c->titulo, GN_X, 514, 1500, NV_C_GLASS_FG, a, 0);
  char meta[160] = "";
  if (c->durMin > 0 && c->tipo == GR_TIPO_FILMES) {
    char hora[16], fim[96];
    time_t t = time(NULL) + c->durMin * 60;
    struct tm tmv = {0};
#ifdef _WIN32
    localtime_s(&tmv, &t);
#else
    localtime_r(&t, &tmv);
#endif
    snprintf(hora, sizeof hora, "%02d:%02d", tmv.tm_hour, tmv.tm_min);
    snprintf(fim, sizeof fim, i18n("Termina às %s"), hora);
    snprintf(meta, sizeof meta, "%s%s%s", c->durLabel, c->durLabel[0] ? " · " : "", fim);
  } else snprintf(meta, sizeof meta, "%s", c->durLabel);
  gr_linha(TXT_VOD_26M, meta, GN_X, 604, 1400, NV_C_GLASS_FG_88, a, 0);
  const GrAcao b[] = {
    {i18n("Assistir agora"), "aj_play", Z_MATCH_ACOES, 0, 0, 0},
    {i18n("Votar de novo"), "aj_rotate-ccw", Z_MATCH_ACOES, 1, 0, 0}
  };
  gr_acoes(b, 2, GN_X, 656, GN_W, a);
  if (m->nRunners <= 0) return;
  gr_linha(TXT_VOD_22M, i18n("Também passaram perto"), GN_X, 806, 1200, NV_C_GLASS_FG_88, a, 0);
  for (int i = 0; i < m->nRunners && i < 2; ++i) {
    int k = m->runners[i];
    if (k < 0 || k >= m->nPilha) continue;
    float f = gr_foco(Z_MATCH_RUNNERS, i), z = 1 + .10f * f, rev = gr_revela(f);
    GfxRect r = {GN_X + 118.0f * (float)i, 842, 100, 150};
    registrar_foco_mouse(r, Z_MATCH_RUNNERS, i);
    desenhar_poster((GfxRect){r.x - r.w * (z - 1) * .5f, r.y - r.h * (z - 1) * .5f, r.w * z, r.h * z}, &m->pilha[k], a);
    if (rev > 0) {
      GrAcao p = {i18n("Ficar com este"), "aj_check", Z_MATCH_RUNNERS, i, 0, 1 - rev};
      float px = GN_X + 118.0f * (float)m->nRunners + 24;
      gr_linha(TXT_VOD_26B, m->pilha[k].titulo, px, 876, 900, NV_C_GLASS_FG, a * rev, 0);
      gr_acoes(&p, 1, px, 912, 900, a);
    }
  }
}

// Empate: metade da tela para cada um. O que esta em foco (ou na vez do
// sorteio) acende; o outro espera no escuro.
static void desenhar_desempate(const GrupoMotor *m, float a) {
  const int id[] = {m->desempate.idxA, m->desempate.idxB};
  int vez = G.sorteando && G.sorteoTotal > 0 ? ((int)((1 - G.sorteoRest / G.sorteoTotal) * 12) & 1) : -1;
  static const char dono, visita;
  static const float PE_P[] = {0, .45f, 1}, ALTO_P[] = {.25f, 1};
  unsigned base = (ajustes_vidro() ? NV_C_BG : NV_C_BG_NEUTRAL) & ~255u;
  for (int i = 0; i < 2; ++i) {
    if (id[i] < 0 || id[i] >= m->nPilha) continue;
    const GrupoCarta *c = &m->pilha[id[i]];
    float x0 = NV_TELA_W * .5f * (float)i, luz = foco_vivo(&dono, i, G.sorteando ? vez == i : G.zona == Z_DES_CONT ? G.idx == i : 1);
    GfxRect r = {x0, 0, NV_TELA_W * .5f, NV_TELA_H};
    GLuint t = c->poster[0] ? tex_obter_larg(c->poster, r.w) : 0;
    if (t) gfx_arte_cover(r, t, tex_aspecto(c->poster), 0, 0, a * (.38f + .62f * luz));
    if (!G.sorteando) registrar_foco_mouse(r, Z_DES_CONT, i);
    const unsigned pe[] = {base, base | (unsigned)(150 * a), base | (unsigned)(255 * a)}, alto[] = {base | (unsigned)(250 * a), base};
    gfx_degrade((GfxRect){x0, 380, r.w, NV_TELA_H - 380}, 0, 0, 3, PE_P, pe);
    gfx_degrade((GfxRect){x0, 0, r.w, 320}, 0, 0, 2, ALTO_P, alto);
    int querem = 0, pts = grupo_motor_pontos_carta(m, id[i]);
    for (int k = 0; k < m->nMembros; k++) querem += grupo_motor_voto_membro_visivel(m, k, id[i]) == GR_VOTO_SUPER;
    char s[160], p[48], rot[GR_TITULO_MAX + 32];
    snprintf(p, sizeof p, i18n(pts == 1 ? "%d ponto" : "%d pontos"), pts);
    snprintf(s, sizeof s, "%s%s%s", p, querem ? " · " : "", querem ? i18n("tem gente que quer muito") : "");
    gr_linha(TXT_VOD_60B, c->titulo, x0 + 96, 730, r.w - 160, NV_C_GLASS_FG, a, 0);
    gr_linha(TXT_VOD_26M, s, x0 + 96, 788, r.w - 160, NV_C_GLASS_FG_88, a, 0);
    snprintf(rot, sizeof rot, i18n("Assistir %s"), c->titulo);
    GrAcao b = {rot, "aj_play", Z_DES_CONT, i, G.sorteando, 0};
    gr_acoes(&b, 1, x0 + 96, 830, r.w - 160, a);
  }
  gr_linha(TXT_VOD_60B, i18n("Deu empate"), GN_X, 96, 900, NV_C_GLASS_FG, a, 0);
  const float vis = foco_vivo(&visita, 0, G.zona == Z_DES_ACOES || ponteiro_mouse());
  const GrAcao b[] = {
    {G.sorteando ? i18n("Sorteando com justiça...") : i18n("Deixar a sorte decidir"), "aj_dices", Z_DES_ACOES, 0, G.sorteando, 0},
    {i18n("Votar de novo"), "aj_rotate-ccw", Z_DES_ACOES, 1, G.sorteando, 1 - vis}
  };
  float w0 = gr_botao_w(b[0]);
  gr_botao(b[0], (GfxRect){(NV_TELA_W - w0) * .5f, 950, w0, MODAL21_BOTAO_H}, a);
  if (vis > 0) gr_botao(b[1], (GfxRect){(NV_TELA_W + w0) * .5f + 14, 950, gr_botao_w(b[1]), MODAL21_BOTAO_H}, a);
}
