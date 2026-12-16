// Fluxo 06 (B4-08, B4-09, B4-10, B4-11): Opcoes da lista, Compartilhar
// (privada/publica) e Excluir lista sobre Modal06 (C99) com superficie sempre
// solida ($glass-solid, 0 blur), veu 42% e consumidor unico em pollEscrita().
// Incluido exclusivamente por src/biblioteca.c.

static int bibModal06PodeEditar(void) {
  return modalLista.fonte == LST_TRAKT && modalLista.propria &&
         modalLista.traktId > 0 && trakt_ativo() && !trakt_recusada();
}

static int bibModal06UrlValida(void) {
  return modal06Ativo && modal06.tela == PUBLICA06 && !modalLista.privada &&
         !modal06UrlDuvida && urlLista[0] != 0;
}

static void bibModal06SincronizarLegado(void) {
  if (!modal06Ativo) {
    compartilha = 0;
    compartilhaPrivada = 0;
    compartilhaSel = 0;
    apagarConfirm = 0;
    apagarConfirmSel = 0;
    return;
  }
  if (modal06.tela == EXCLUIR06) {
    compartilha = 0;
    compartilhaPrivada = 0;
    compartilhaSel = 0;
    apagarConfirm = modal06.saindo ? 0 : 1;
    apagarConfirmSel = modal06.secundario ? 1 : 0;
  } else {
    apagarConfirm = 0;
    apagarConfirmSel = 0;
    compartilha = modal06.saindo ? 0 : 1;
    compartilhaPrivada = modal06.tela == PRIVADA06 ? 1 : 0;
    compartilhaSel = modal06.secundario ? 1 : 0;
  }
}

static void bibModal06Invalidar(void) {
  if (modal06Ativo || urlLista[0]) celb_qr_soltar();
  modal06Ativo = 0;
  modal06Retorno = 0;
  modal06PosRemovida = -1;
  modal06UrlDuvida = 0;
  modal06ErroMsg[0] = 0;
  urlLista[0] = 0;
  okBloqueadoCamada = 0;
  memset(&modal06, 0, sizeof modal06);
  bibModal06SincronizarLegado();
}

static int bibModal06PosicaoLista(long traktId) {
  if (traktId <= 0) return -1;
  int n = lst_n();
  for (int i = 0; i < n; i++) {
    const LstLista *l = lst_lista(i);
    if (l && l->fonte == LST_TRAKT && l->traktId == traktId) return i;
  }
  if (!temAberta && celulaEmFoco() >= 0) return celulaEmFoco();
  if (ctxListaIdx >= 0 && ctxListaIdx < n) return ctxListaIdx;
  return -1;
}

static uint64_t bibModal06ProxPedido(void) {
  modal06Seq++;
  if (!modal06Seq) modal06Seq = 1u;
  return modal06Seq;
}

static void bibModal06Despachar(Acao06 ac, Uint32 ms) {
  int perfil = perfis_ativo();
  if (ac == PUBLICAR06) {
    if (modalLista.fonte != LST_TRAKT || modalLista.traktId <= 0 || escrevendo) {
      concluir06(&modal06, modal06.chave, PUBLICAR06, 0, ms);
      snprintf(modal06ErroMsg, sizeof modal06ErroMsg, "%s", i18n("Não foi possível publicar a lista"));
      dizer("Não foi possível publicar a lista");
      bibModal06SincronizarLegado();
      return;
    }
    if (lstesc_privacidade(modalLista.traktId, 0)) {
      escrevendo = 1;
      privNova = 0;
      escritaQual = LSTESC_PRIVACIDADE;
      escritaListaId = modalLista.traktId;
      escritaPerfil = perfil;
      escritaChave = modal06.chave;
      escritaModalOp = PUBLICAR06;
      modal06ErroMsg[0] = 0;
      dizer("Salvando…");
    } else {
      concluir06(&modal06, modal06.chave, PUBLICAR06, 0, ms);
      snprintf(modal06ErroMsg, sizeof modal06ErroMsg, "%s", i18n("Não foi possível publicar a lista"));
      dizer("Não foi possível publicar a lista");
    }
    bibModal06SincronizarLegado();
    return;
  }
  if (ac == RESTRINGIR06) {
    // Ocultar e soltar o QR imediatamente ao solicitar restricao (MODAIS.md).
    celb_qr_soltar();
    urlLista[0] = 0;
    if (modalLista.fonte != LST_TRAKT || modalLista.traktId <= 0 || escrevendo) {
      modal06UrlDuvida = 1;
      concluir06(&modal06, modal06.chave, RESTRINGIR06, 0, ms);
      snprintf(modal06ErroMsg, sizeof modal06ErroMsg, "%s", i18n("Não foi possível restringir a lista"));
      dizer("Não foi possível restringir a lista");
      bibModal06SincronizarLegado();
      return;
    }
    if (lstesc_privacidade(modalLista.traktId, 1)) {
      escrevendo = 1;
      privNova = 1;
      escritaQual = LSTESC_PRIVACIDADE;
      escritaListaId = modalLista.traktId;
      escritaPerfil = perfil;
      escritaChave = modal06.chave;
      escritaModalOp = RESTRINGIR06;
      modal06ErroMsg[0] = 0;
      dizer("Salvando…");
    } else {
      modal06UrlDuvida = 1;
      concluir06(&modal06, modal06.chave, RESTRINGIR06, 0, ms);
      snprintf(modal06ErroMsg, sizeof modal06ErroMsg, "%s", i18n("Não foi possível restringir a lista"));
      dizer("Não foi possível restringir a lista");
    }
    bibModal06SincronizarLegado();
    return;
  }
  if (ac == APAGAR06) {
    if (modalLista.fonte != LST_TRAKT || modalLista.traktId <= 0 || escrevendo) {
      concluir06(&modal06, modal06.chave, APAGAR06, 0, ms);
      snprintf(modal06ErroMsg, sizeof modal06ErroMsg, "%s", i18n("Não foi possível excluir a lista"));
      dizer("Não foi possível excluir a lista");
      bibModal06SincronizarLegado();
      return;
    }
    if (lstesc_apagar(modalLista.traktId)) {
      escrevendo = 1;
      escritaQual = LSTESC_APAGAR;
      escritaListaId = modalLista.traktId;
      escritaPerfil = perfil;
      escritaChave = modal06.chave;
      escritaModalOp = APAGAR06;
      modal06ErroMsg[0] = 0;
      dizer("Salvando…");
    } else {
      concluir06(&modal06, modal06.chave, APAGAR06, 0, ms);
      snprintf(modal06ErroMsg, sizeof modal06ErroMsg, "%s", i18n("Não foi possível excluir a lista"));
      dizer("Não foi possível excluir a lista");
    }
    bibModal06SincronizarLegado();
    return;
  }
  if (ac == RETORNAR06) {
    celb_qr_soltar();
    urlLista[0] = 0;
    modal06Retorno = 1;
    bibModal06SincronizarLegado();
    return;
  }
  if (ac == VIZINHO06) {
    celb_qr_soltar();
    urlLista[0] = 0;
    modal06Retorno = 2;
    bibModal06SincronizarLegado();
  }
}

static void bibModal06Evento(const SDL_Event *e, Uint32 ms) {
  if (!modal06Ativo) return;
  if (e->type == SDL_KEYUP) {
    SDL_Keycode k = e->key.keysym.sym;
    if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
      tecla06(&modal06, SOLTO06, ms, 0, bibModal06PodeEditar(), 0u);
      bibModal06SincronizarLegado();
    }
    return;
  }
  if (e->type != SDL_KEYDOWN) return;
  SDL_Keycode k = e->key.keysym.sym;
  Tecla06 tk;
  if (nv_tecla_voltar(e)) tk = VOLTAR06;
  else if (k == SDLK_LEFT) tk = ESQ06;
  else if (k == SDLK_RIGHT) tk = DIR06;
  else if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) tk = OK06;
  else return; // Cima/baixo nao alcancam o fundo.

  int podeEditar = bibModal06PodeEditar();
  int rep = e->key.repeat != 0;
  uint64_t ped = 0u;
  if (tk == OK06 && !rep && modal06.secundario && !modal06.saindo &&
      !modal06.pendente && !modal06.travado && podeEditar &&
      ms - modal06.inicio >= 200u) {
    ped = bibModal06ProxPedido();
  }
  Acao06 ac = tecla06(&modal06, tk, ms, rep, podeEditar, ped);
  if (ac != SEM06) bibModal06Despachar(ac, ms);
  else bibModal06SincronizarLegado();
}

static void bibModal06TerminarSaida(Uint32 ms) {
  if (!modal06Ativo || !terminou06(&modal06, ms)) return;
  int ret = modal06Retorno;
  int posRem = modal06PosRemovida;
  long lidRem = modalLista.traktId;
  bibModal06Invalidar();
  if (ret == 2) {
    if (temAberta && aberta.fonte == LST_TRAKT && aberta.traktId == lidRem)
      fecharAberta();
    if (!temAberta && modo == MODO_LISTAS) {
      remapear(0);
      if (nCelulas > 0 && colunas() > 0) {
        int nxt = vizinho06(posRem, nCelulas);
        if (nxt >= 0) {
          estadoFoco = 0;
          foco.fileira = gradeIni() + nxt / colunas();
          foco.coluna = nxt % colunas();
        }
      } else if (fonte == FONTE_TRAKT) {
        vizinhoListaPendente = posRem;
        pedirFonte();
        if (!lst_carregando() && nCelulas == 0) {
          estadoFoco = listaVazia() ? 1 : 0;
          foco.fileira = BIB_FIL_MODO;
          foco.coluna = modo;
        }
      } else {
        estadoFoco = listaVazia() ? 1 : 0;
        foco.fileira = BIB_FIL_MODO;
        foco.coluna = modo;
      }
    }
  }
}

// Ponteiro usa a mesma validacao de tecla06 (inclusive trava 200 ms e permissao).
static void ponteiroModal06Fora(int a, int b) {
  (void)a; (void)b;
  if (!modal06Ativo) return;
  Uint32 ms = bibRelogioAtual();
  Acao06 ac = tecla06(&modal06, VOLTAR06, ms, 0, bibModal06PodeEditar(), 0u);
  if (ac != SEM06) bibModal06Despachar(ac, ms);
}

static void ponteiroModal06BtnFoco(int a, int b) {
  (void)b;
  if (!modal06Ativo) return;
  Uint32 ms = bibRelogioAtual();
  tecla06(&modal06, a ? DIR06 : ESQ06, ms, 0, bibModal06PodeEditar(), 0u);
  bibModal06SincronizarLegado();
}

static void ponteiroModal06BtnAtiva(int a, int b) {
  (void)b;
  if (!modal06Ativo) return;
  Uint32 ms = bibRelogioAtual();
  int podeEditar = bibModal06PodeEditar();
  tecla06(&modal06, a ? DIR06 : ESQ06, ms, 0, podeEditar, 0u);
  tecla06(&modal06, SOLTO06, ms, 0, podeEditar, 0u);
  uint64_t ped = (a && podeEditar && !modal06.pendente && !modal06.saindo &&
                  ms - modal06.inicio >= 200u) ? bibModal06ProxPedido() : 0u;
  Acao06 ac = tecla06(&modal06, OK06, ms, 0, podeEditar, ped);
  tecla06(&modal06, SOLTO06, ms, 0, podeEditar, 0u);
  if (ac != SEM06) bibModal06Despachar(ac, ms);
  else bibModal06SincronizarLegado();
}

// B4-09: ilustracao estatica nao decodificavel + cadeado 64 px em (40, 123).
// Nunca gera URL real nem invoca celb_qr_*.
static void desenhaQrPrivadoIlustrativo(GfxRect box, float a) {
  static const unsigned char grade[7][7] = {
    { 1, 1, 1, 0, 1, 1, 1 },
    { 1, 0, 1, 1, 1, 0, 1 },
    { 1, 1, 1, 0, 1, 1, 1 },
    { 0, 1, 0, 0, 0, 1, 0 },
    { 1, 1, 1, 0, 1, 0, 1 },
    { 1, 0, 1, 1, 0, 1, 0 },
    { 1, 1, 1, 0, 1, 0, 1 }
  };
  bibCorRect(box, raioPx((float)NV_R_CARD, box.w, box.h), NV_C_SOLID_CHIP, a);
  float pad = 22.0f;
  float cel = (box.w - pad * 2.0f) / 7.0f;
  for (int r = 0; r < 7; r++) {
    for (int c = 0; c < 7; c++) {
      if (!grade[r][c]) continue;
      GfxRect bl = { box.x + pad + (float)c * cel + 2.0f,
                     box.y + pad + (float)r * cel + 2.0f,
                     cel - 4.0f, cel - 4.0f };
      bibCorRect(bl, raioPx(4.0f, bl.w, bl.h), NV_C_BIBLIO_LOAD, a * 0.85f);
    }
  }
  // Cadeado central de 64 px (MODAIS.md)
  GfxRect circ = { box.x + (box.w - 64.0f) * 0.5f, box.y + (box.h - 64.0f) * 0.5f, 64.0f, 64.0f };
  bibCorRect(circ, 0.5f, NV_C_GLASS_BG, 0.92f * a);
  gfx_icone((GfxRect){ circ.x + 18.0f, circ.y + 18.0f, 28.0f, 28.0f },
            "aj_lock", bibCorR(NV_C_GLASS_FG), bibCorG(NV_C_GLASS_FG),
            bibCorB(NV_C_GLASS_FG), a);
}

static int modalListaTotal(const LstLista *l) {
  if (!l) return 0;
  if (temAberta && aberta.fonte == l->fonte && aberta.traktId == l->traktId &&
      !lst_itens_carregando() && !lst_itens_erro()) {
    return lst_itens_n();
  }
  return l->itens >= 0 ? l->itens : 0;
}

static void desenhaModalKicker(GfxRect card, const LstLista *l, int comPriv, float x, float y, float maxW, float a) {
  char kick[160];
  int total = modalListaTotal(l);
  if (total == 1)
    snprintf(kick, sizeof kick, i18n("Lista do Trakt · %d título"), 1);
  else if (total > 1)
    snprintf(kick, sizeof kick, i18n("Lista do Trakt · %d títulos"), total);
  else
    snprintf(kick, sizeof kick, "%s", i18n("Lista do Trakt"));
  if (comPriv) {
    size_t k = strlen(kick);
    snprintf(kick + k, sizeof kick - k, " · %s", i18n(l->privada ? "privada" : "pública"));
  }
  TxtLinha kl = txt_linha_corta_bruta(TXT_PAPEL_CAPTION, kick, BIB_FG, 255, maxW);
  txt_desenhar_alpha(kl, card.x + x, card.y + y, BIB_FG66 * a);
}

static void desenhaSeloPrivacidade(GfxRect card, int privada, float a) {
  const char *rot = privada ? "Privada" : "Pública";
  const char *ic = privada ? "aj_lock" : "aj_globe";
  TxtLinha tl = txt_linha(TXT_PAPEL_CAPTION, rot,
                          privada ? BIB_FG_R : (int)((NV_C_STATUS_GREEN >> 24) & 255u),
                          privada ? BIB_FG_G : (int)((NV_C_STATUS_GREEN >> 16) & 255u),
                          privada ? BIB_FG_B : (int)((NV_C_STATUS_GREEN >> 8) & 255u), 255);
  float pw = (float)tl.w + 48.0f, ph = 34.0f;
  GfxRect pill = { card.x + card.w - 40.0f - pw, card.y + 38.0f, pw, ph };
  if (privada) bibCorRect(pill, 0.5f, NV_C_SOLID_CHIP, a);
  else gfx_cor(pill, 0.5f, bibCorR(NV_C_STATUS_GREEN), bibCorG(NV_C_STATUS_GREEN),
               bibCorB(NV_C_STATUS_GREEN), 0.16f * a);
  gfx_icone((GfxRect){ pill.x + 12.0f, pill.y + (ph - 16.0f) * 0.5f, 16.0f, 16.0f }, ic,
            privada ? bibCorR(NV_C_GLASS_FG) : bibCorR(NV_C_STATUS_GREEN),
            privada ? bibCorG(NV_C_GLASS_FG) : bibCorG(NV_C_STATUS_GREEN),
            privada ? bibCorB(NV_C_GLASS_FG) : bibCorB(NV_C_STATUS_GREEN),
            (privada ? BIB_FG66 : 1.0f) * a);
  txt_desenhar_alpha(tl, pill.x + 34.0f, pill.y + (ph - (float)tl.h) * 0.5f,
                     (privada ? BIB_FG66 : 1.0f) * a);
}

static void desenhaCapasCompartilhar(GfxRect card, float x, float y, float a) {
  char urls[6][512];
  int nUrls = 0;
  int total = modalListaTotal(&modalLista);
  if (temAberta && aberta.fonte == LST_TRAKT && aberta.traktId == modalLista.traktId) {
    int nIt = lst_itens_n();
    for (int i = 0; i < nIt && nUrls < 6; i++) {
      CatItem it;
      if (lst_item(i, &it) && it.poster[0])
        snprintf(urls[nUrls++], sizeof urls[0], "%s", it.poster);
    }
  }
  if (nUrls < 6) {
    LstPrevia pv;
    if (lst_previa(&modalLista, &pv)) {
      for (int i = 0; i < pv.n && nUrls < 6; i++) {
        if (pv.poster[i][0]) snprintf(urls[nUrls++], sizeof urls[0], "%s", pv.poster[i]);
      }
    }
  }
  if (nUrls < 6) {
    for (int i = 0; i < 4 && nUrls < 6; i++) {
      if (modalLista.capas[i][0]) snprintf(urls[nUrls++], sizeof urls[0], "%s", modalLista.capas[i]);
    }
  }
  float cx = card.x + x;
  const float cw = 36.0f, ch = 54.0f, gap = 6.0f;
  for (int i = 0; i < nUrls; i++) {
    GfxRect cr = { cx, card.y + y, cw, ch };
    GLuint t = tex_obter_larg(urls[i], cw);
    if (t) {
      gfx_tex_aspect_atual = tex_aspecto(urls[i]);
      gfx_rect(cr, t, GFX_CARD, 0.0f, 0.0f, 0.0f, raioPx(6.0f, cw, ch), 0, 0, 0, a);
      gfx_tex_aspect_atual = 0.0f;
    } else {
      bibCorRect(cr, raioPx(6.0f, cw, ch), NV_C_SOLID_CHIP, a);
    }
    cx += cw + gap;
  }
  int resto = total > nUrls ? total - nUrls : 0;
  if (resto > 0) {
    char mais[24];
    snprintf(mais, sizeof mais, "+%d", resto);
    TxtLinha ml = txt_linha_bruta(TXT_PAPEL_CAPTION, mais, BIB_FG, 255);
    txt_desenhar_alpha(ml, cx + 6.0f, card.y + y + (ch - (float)ml.h) * 0.5f, BIB_FG66 * a);
  }
}

static void desenhaCompartilharTv(Uint32 agora) {
  if (!modal06Ativo || modal06.tela == EXCLUIR06) return;
  int urlValida = bibModal06UrlValida();
  Pose06 p = pose06(&modal06, agora, urlValida);
  if (p.alpha <= 0.002f && p.veu <= 0.002f) return;

  ESCALA_REAL_INI();
  gfx_sem_recorte();
  gfx_cor((GfxRect){ 0.0f, 0.0f, (float)NV_LAYOUT_REAL_W, (float)NV_LAYOUT_REAL_H },
          0.0f, 0.0f, 0.0f, 0.0f, p.veu);

  GfxRect r = { (float)p.x, (float)p.y, (float)p.w, (float)p.h };
  float opacity = gfx_opacidade_grupo;
  gfx_opacidade_grupo *= p.alpha;
  gfx_transformar(r.x + r.w * 0.5f, r.y + r.h * 0.5f, p.escala, 0.0f, 0.0f);

  // Sempre solido ($glass-solid, 0 blur), sem aro decorativo.
  if (!gfx_efeitos_minimos())
    gfx_sombra_caixa(r, (float)NV_R_PANEL, 0.0f, 20.0f, 44.0f,
                     bibCorAlpha(NV_C_BIBLIO_DEPTH, p.alpha));
  bibCorRect(r, raioPx((float)NV_R_PANEL, r.w, r.h), NV_C_GLASS_SOLID, 1.0f);

  if (!modal06.saindo && p.alpha > 0.5f) {
    ponteiro_camada();
    ponteiro_alvo(0.0f, 0.0f, (float)NV_LAYOUT_REAL_W, (float)NV_LAYOUT_REAL_H,
                  NULL, ponteiroModal06Fora, 0, 0);
    ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, NULL, 0, 0);
  }

  float ca = p.conteudo;
  desenhaModalKicker(r, &modalLista, 0, 40.0f, 36.0f, r.w - 220.0f, ca);
  desenhaSeloPrivacidade(r, modal06.tela == PRIVADA06, ca);

  char ttl[220];
  snprintf(ttl, sizeof ttl, i18n("Compartilhar “%s”"), modalLista.titulo);
  {
    TxtLinha tl = txt_linha_corta_bruta(TXT_PAPEL_TITLE, ttl, BIB_FG, 255, r.w - 220.0f);
    txt_desenhar_alpha(tl, r.x + 40.0f, r.y + 62.0f, ca);
  }

  const float by = r.y + r.h - 36.0f - MODAL21_BOTAO_H;
  const int podeEditar = bibModal06PodeEditar();

  if (modal06.tela == PRIVADA06) {
    GfxRect qrBox = { r.x + 40.0f, r.y + 123.0f, 220.0f, 220.0f };
    desenhaQrPrivadoIlustrativo(qrBox, ca);

    const float tx = r.x + 296.0f, tw = r.x + r.w - 40.0f - tx;
    float y = r.y + 123.0f;
    y += txt_bloco_corta(TXT_PAPEL_BODY_L,
                         "Só você vê esta lista. Torne-a pública no Trakt para compartilhar um QR code.",
                         BIB_FG_R, BIB_FG_G, BIB_FG_B, tx, y, tw, 30.0f, ca, 3) + 18.0f;

    // Explicacao 1
    {
      GfxRect ic1 = { tx, y + 4.0f, 32.0f, 32.0f };
      gfx_cor(ic1, 0.5f, bibCorR(NV_C_STATUS_GREEN), bibCorG(NV_C_STATUS_GREEN),
              bibCorB(NV_C_STATUS_GREEN), 0.16f * ca);
      gfx_icone((GfxRect){ ic1.x + 7.0f, ic1.y + 7.0f, 18.0f, 18.0f }, "aj_globe",
                bibCorR(NV_C_STATUS_GREEN), bibCorG(NV_C_STATUS_GREEN),
                bibCorB(NV_C_STATUS_GREEN), ca);
      TxtLinha h1 = txt_linha_corta(TXT_PAPEL_BODY_L_STRONG,
                                    "Qualquer pessoa pode ver esta lista no Trakt",
                                    BIB_FG, 255, tw - 46.0f);
      TxtLinha s1 = txt_linha_corta(TXT_PAPEL_CAPTION,
                                    "Suas outras listas e seu histórico não mudam.",
                                    BIB_FG, 255, tw - 46.0f);
      txt_desenhar_alpha(h1, tx + 44.0f, y, ca);
      txt_desenhar_alpha(s1, tx + 44.0f, y + (float)h1.h + 2.0f, BIB_FG66 * ca);
      y += 58.0f;
    }
    // Explicacao 2
    {
      GfxRect ic2 = { tx, y + 4.0f, 32.0f, 32.0f };
      bibCorRect(ic2, 0.5f, NV_C_SOLID_CHIP, ca);
      gfx_icone((GfxRect){ ic2.x + 7.0f, ic2.y + 7.0f, 18.0f, 18.0f }, "aj_rotate-cw",
                bibCorR(NV_C_GLASS_FG), bibCorG(NV_C_GLASS_FG),
                bibCorB(NV_C_GLASS_FG), BIB_FG66 * ca);
      TxtLinha h2 = txt_linha_corta(TXT_PAPEL_BODY_L_STRONG,
                                    "Você pode torná-la privada novamente",
                                    BIB_FG, 255, tw - 46.0f);
      TxtLinha s2 = txt_linha_corta(TXT_PAPEL_CAPTION,
                                    "Escolha Tornar privada na próxima tela.",
                                    BIB_FG, 255, tw - 46.0f);
      txt_desenhar_alpha(h2, tx + 44.0f, y, ca);
      txt_desenhar_alpha(s2, tx + 44.0f, y + (float)h2.h + 2.0f, BIB_FG66 * ca);
    }

    if (modal06.erro && modal06ErroMsg[0]) {
      TxtLinha el = txt_linha_corta_bruta(TXT_PAPEL_CAPTION, modal06ErroMsg,
                                          (int)((NV_C_STATUS_RED >> 24) & 255u),
                                          (int)((NV_C_STATUS_RED >> 16) & 255u),
                                          (int)((NV_C_STATUS_RED >> 8) & 255u), 255, tw);
      txt_desenhar_alpha(el, tx, by - (float)el.h - 12.0f, ca);
    }

    const char *rot1 = modal06.pendente == PUBLICAR06 ? "Salvando…" : "Tornar pública";
    float w0 = modal21_botao_largura("Cancelar", NULL);
    float w1 = modal21_botao_largura(rot1, "aj_globe");
    float x0 = r.x + 40.0f, x1 = x0 + w0 + MODAL21_BOTAO_GAP;
    if (!modal06.saindo && p.alpha > 0.5f) {
      ponteiro_alvo(x0, by, w0, MODAL21_BOTAO_H, ponteiroModal06BtnFoco, ponteiroModal06BtnAtiva, 0, 0);
      if (podeEditar)
        ponteiro_alvo(x1, by, w1, MODAL21_BOTAO_H, ponteiroModal06BtnFoco, ponteiroModal06BtnAtiva, 1, 0);
    }
    modal21_botao((GfxRect){ x0, by, w0, MODAL21_BOTAO_H }, "Cancelar", NULL,
                  !modal06.secundario, MODAL21_BTN_NORMAL, ca);
    modal21_botao((GfxRect){ x1, by, w1, MODAL21_BOTAO_H }, rot1, "aj_globe",
                  modal06.secundario != 0,
                  podeEditar && !modal06.pendente ? MODAL21_BTN_NORMAL : MODAL21_BTN_DESABILITADO, ca);
  } else {
    // B4-11: Publica
    GfxRect qrBox = { r.x + 40.0f, r.y + 123.0f, 220.0f, 220.0f };
    if (p.qr) {
      celb_qr_desenhar_placa(urlLista, qrBox.x, qrBox.y, qrBox.w, (float)NV_R_CARD, ca);
    } else {
      bibCorRect(qrBox, raioPx((float)NV_R_CARD, qrBox.w, qrBox.h), NV_C_SOLID_CHIP, ca);
      gfx_icone((GfxRect){ qrBox.x + 86.0f, qrBox.y + 86.0f, 48.0f, 48.0f },
                urlValida ? "aj_qr-code" : "aj_circle-alert",
                bibCorR(NV_C_GLASS_FG), bibCorG(NV_C_GLASS_FG),
                bibCorB(NV_C_GLASS_FG), BIB_FG66 * ca);
    }

    const float tx = r.x + 300.0f, tw = r.x + r.w - 40.0f - tx;
    const char *passos[3] = {
      "Abra a câmera do celular",
      "Aponte para o código",
      "Toque no link para abrir a lista"
    };
    float y = r.y + 123.0f;
    for (int s = 0; s < 3; s++) {
      char num[4];
      snprintf(num, sizeof num, "%d", s + 1);
      GfxRect badge = { tx, y + 2.0f, 24.0f, 24.0f };
      bibCorRect(badge, 0.5f, NV_C_SOLID_CHIP, ca);
      TxtLinha nl = txt_linha_bruta(TXT_PAPEL_CAPTION, num, BIB_FG, 255);
      txt_desenhar_alpha(nl, badge.x + (badge.w - (float)nl.w) * 0.5f,
                         badge.y + (badge.h - (float)nl.h) * 0.5f, ca);
      TxtLinha pl = txt_linha_corta(s == 0 ? TXT_PAPEL_BODY_L_STRONG : TXT_PAPEL_BODY_L,
                                    passos[s], BIB_FG, 255, tw - 36.0f);
      txt_desenhar_alpha(pl, tx + 36.0f, y, (s == 0 ? 1.0f : BIB_FG2) * ca);
      y += 38.0f;
    }

    // Caixa de URL: p.qr governa TANTO o codigo quanto o endereco (MODAIS.md).
    GfxRect urlBox = { tx, y + 6.0f, tw, 46.0f };
    bibCorRect(urlBox, raioPx((float)NV_R_COMPACT, urlBox.w, urlBox.h), NV_C_SOLID_INFO, ca);
    gfx_icone((GfxRect){ urlBox.x + 14.0f, urlBox.y + (urlBox.h - 18.0f) * 0.5f, 18.0f, 18.0f },
              "aj_link", bibCorR(NV_C_GLASS_FG), bibCorG(NV_C_GLASS_FG),
              bibCorB(NV_C_GLASS_FG), BIB_FG66 * ca);
    if (p.qr) {
      const char *curta = strncmp(urlLista, "https://", 8) == 0 ? urlLista + 8
                        : strncmp(urlLista, "http://", 7) == 0 ? urlLista + 7 : urlLista;
      TxtLinha ul = txt_linha_corta_bruta(TXT_PAPEL_BODY_L, curta, BIB_FG, 255, urlBox.w - 54.0f);
      txt_desenhar_alpha(ul, urlBox.x + 42.0f, urlBox.y + (urlBox.h - (float)ul.h) * 0.5f, ca);
    } else if (!urlValida) {
      TxtLinha ul = txt_linha_corta(TXT_PAPEL_BODY, "URL indisponível", BIB_FG, 255, urlBox.w - 54.0f);
      txt_desenhar_alpha(ul, urlBox.x + 42.0f, urlBox.y + (urlBox.h - (float)ul.h) * 0.5f, BIB_FG66 * ca);
    }

    desenhaCapasCompartilhar(r, 300.0f, (y - r.y) + 64.0f, ca);

    if (modal06.erro && modal06ErroMsg[0]) {
      TxtLinha el = txt_linha_corta_bruta(TXT_PAPEL_CAPTION, modal06ErroMsg,
                                          (int)((NV_C_STATUS_RED >> 24) & 255u),
                                          (int)((NV_C_STATUS_RED >> 16) & 255u),
                                          (int)((NV_C_STATUS_RED >> 8) & 255u), 255, tw);
      txt_desenhar_alpha(el, tx, by - (float)el.h - 10.0f, ca);
    }

    const char *rot1 = modal06.pendente == RESTRINGIR06 ? "Salvando…" : "Tornar privada";
    float w0 = modal21_botao_largura("Pronto", NULL);
    float w1 = podeEditar ? modal21_botao_largura(rot1, "aj_lock") : 0.0f;
    float x0 = r.x + 40.0f, x1 = x0 + w0 + MODAL21_BOTAO_GAP;
    if (!modal06.saindo && p.alpha > 0.5f) {
      ponteiro_alvo(x0, by, w0, MODAL21_BOTAO_H, ponteiroModal06BtnFoco, ponteiroModal06BtnAtiva, 0, 0);
      if (podeEditar)
        ponteiro_alvo(x1, by, w1, MODAL21_BOTAO_H, ponteiroModal06BtnFoco, ponteiroModal06BtnAtiva, 1, 0);
    }
    modal21_botao((GfxRect){ x0, by, w0, MODAL21_BOTAO_H }, "Pronto", NULL,
                  !modal06.secundario, MODAL21_BTN_NORMAL, ca);
    if (podeEditar) {
      modal21_botao((GfxRect){ x1, by, w1, MODAL21_BOTAO_H }, rot1, "aj_lock",
                    modal06.secundario != 0,
                    !modal06.pendente ? MODAL21_BTN_NORMAL : MODAL21_BTN_DESABILITADO, ca);
    }

    float maxHint = r.x + r.w - 40.0f - (podeEditar ? x1 + w1 + 24.0f : x0 + w0 + 24.0f);
    if (maxHint > 80.0f) {
      TxtLinha hl = txt_linha_corta(TXT_PAPEL_CAPTION, "Qualquer pessoa com o link pode ver",
                                    BIB_FG, 255, maxHint - 24.0f);
      float hx = r.x + r.w - 40.0f - (float)hl.w;
      gfx_icone((GfxRect){ hx - 24.0f, by + (MODAL21_BOTAO_H - 18.0f) * 0.5f, 18.0f, 18.0f },
                "aj_eye", bibCorR(NV_C_GLASS_FG), bibCorG(NV_C_GLASS_FG),
                bibCorB(NV_C_GLASS_FG), BIB_FG66 * ca);
      txt_desenhar_alpha(hl, hx, by + (MODAL21_BOTAO_H - (float)hl.h) * 0.5f, BIB_FG66 * ca);
    }
  }

  gfx_sem_transformar();
  gfx_opacidade_grupo = opacity;
  ESCALA_REAL_FIM();
}

static void desenhaConfirmApagar(Uint32 agora) {
  if (!modal06Ativo || modal06.tela != EXCLUIR06) return;
  Pose06 p = pose06(&modal06, agora, 0);
  if (p.alpha <= 0.002f && p.veu <= 0.002f) return;

  ESCALA_REAL_INI();
  gfx_sem_recorte();
  gfx_cor((GfxRect){ 0.0f, 0.0f, (float)NV_LAYOUT_REAL_W, (float)NV_LAYOUT_REAL_H },
          0.0f, 0.0f, 0.0f, 0.0f, p.veu);

  GfxRect r = { (float)p.x, (float)p.y, (float)p.w, (float)p.h };
  float opacity = gfx_opacidade_grupo;
  gfx_opacidade_grupo *= p.alpha;
  gfx_transformar(r.x + r.w * 0.5f, r.y + r.h * 0.5f, p.escala, 0.0f, 0.0f);

  if (!gfx_efeitos_minimos())
    gfx_sombra_caixa(r, (float)NV_R_PANEL, 0.0f, 20.0f, 44.0f,
                     bibCorAlpha(NV_C_BIBLIO_DEPTH, p.alpha));
  bibCorRect(r, raioPx((float)NV_R_PANEL, r.w, r.h), NV_C_GLASS_SOLID, 1.0f);

  if (!modal06.saindo && p.alpha > 0.5f) {
    ponteiro_camada();
    ponteiro_alvo(0.0f, 0.0f, (float)NV_LAYOUT_REAL_W, (float)NV_LAYOUT_REAL_H,
                  NULL, ponteiroModal06Fora, 0, 0);
    ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, NULL, 0, 0);
  }

  float ca = p.conteudo;

  // Faixa superior de 140 px: 3 capas + disco lixeira $danger + kicker + titulo
  {
    char urls[3][512];
    int nUrls = 0;
    if (temAberta && aberta.fonte == LST_TRAKT && aberta.traktId == modalLista.traktId) {
      int nIt = lst_itens_n();
      for (int i = 0; i < nIt && nUrls < 3; i++) {
        CatItem it;
        if (lst_item(i, &it) && it.poster[0])
          snprintf(urls[nUrls++], sizeof urls[0], "%s", it.poster);
      }
    }
    if (nUrls < 3) {
      LstPrevia pv;
      if (lst_previa(&modalLista, &pv)) {
        for (int i = 0; i < pv.n && nUrls < 3; i++)
          if (pv.poster[i][0]) snprintf(urls[nUrls++], sizeof urls[0], "%s", pv.poster[i]);
      }
    }
    for (int i = 0; i < 4 && nUrls < 3; i++)
      if (modalLista.capas[i][0]) snprintf(urls[nUrls++], sizeof urls[0], "%s", modalLista.capas[i]);

    const float cw = 54.0f, ch = 80.0f;
    const float baseX = r.x + 40.0f, baseY = r.y + 44.0f;
    for (int i = 0; i < 3; i++) {
      GfxRect cr = { baseX + (float)i * 30.0f, baseY + (i == 1 ? -6.0f : 4.0f), cw, ch };
      GLuint t = i < nUrls ? tex_obter_larg(urls[i], cw) : 0;
      if (t) {
        gfx_tex_aspect_atual = tex_aspecto(urls[i]);
        gfx_rect(cr, t, GFX_CARD, 0.0f, 0.0f, 0.0f, raioPx(8.0f, cw, ch), 0, 0, 0, ca);
        gfx_tex_aspect_atual = 0.0f;
      } else {
        bibCorRect(cr, raioPx(8.0f, cw, ch), NV_C_SOLID_CHIP, ca);
      }
    }
    // Selo lixeira ($danger)
    GfxRect delBadge = { baseX + 94.0f, baseY + 56.0f, 40.0f, 40.0f };
    bibCorRect(delBadge, 0.5f, NV_C_STATUS_RED, ca);
    gfx_icone((GfxRect){ delBadge.x + 10.0f, delBadge.y + 10.0f, 20.0f, 20.0f },
              "aj_trash-2", bibCorR(NV_C_ACCENT_INK), bibCorG(NV_C_ACCENT_INK),
              bibCorB(NV_C_ACCENT_INK), ca);

    float tx = 196.0f, tw = r.w - tx - 40.0f;
    desenhaModalKicker(r, &modalLista, 1, tx, 56.0f, tw, ca);
    char msg[220];
    snprintf(msg, sizeof msg, i18n("Apagar “%s”?"), modalLista.titulo);
    TxtLinha tl = txt_linha_corta_bruta(TXT_PAPEL_TITLE, msg, BIB_FG, 255, tw);
    txt_desenhar_alpha(tl, r.x + tx, r.y + 84.0f, ca);
  }

  // Bloco de consequencias em (40, 204) 700x148 (MODAIS.md)
  {
    GfxRect box = { r.x + 40.0f, r.y + 204.0f, 700.0f, 148.0f };
    bibCorRect(box, raioPx((float)NV_R_CARD, box.w, box.h), NV_C_SOLID_INFO, ca);

    // Linha 1: destrutiva
    float rx = box.x + 20.0f, ry = box.y + 22.0f, rw = box.w - 40.0f;
    GfxRect ic1 = { rx, ry + 4.0f, 34.0f, 34.0f };
    bibCorRect(ic1, 0.5f, NV_C_STATUS_RED_TINT, ca);
    gfx_icone((GfxRect){ ic1.x + 8.0f, ic1.y + 8.0f, 18.0f, 18.0f }, "aj_x",
              bibCorR(NV_C_STATUS_RED), bibCorG(NV_C_STATUS_RED), bibCorB(NV_C_STATUS_RED), ca);
    TxtLinha h1 = txt_linha_corta(TXT_PAPEL_BODY_L_STRONG,
                                  "Removida do Trakt em todos os dispositivos",
                                  BIB_FG, 255, rw - 48.0f);
    TxtLinha s1 = txt_linha_corta(TXT_PAPEL_CAPTION,
                                  "Não dá para desfazer e links compartilhados param de funcionar.",
                                  BIB_FG, 255, rw - 48.0f);
    txt_desenhar_alpha(h1, rx + 48.0f, ry, ca);
    txt_desenhar_alpha(s1, rx + 48.0f, ry + (float)h1.h + 2.0f, BIB_FG66 * ca);

    // Linha 2: preservacao
    ry = box.y + 84.0f;
    GfxRect ic2 = { rx, ry + 4.0f, 34.0f, 34.0f };
    gfx_cor(ic2, 0.5f, bibCorR(NV_C_STATUS_GREEN), bibCorG(NV_C_STATUS_GREEN),
            bibCorB(NV_C_STATUS_GREEN), 0.16f * ca);
    gfx_icone((GfxRect){ ic2.x + 8.0f, ic2.y + 8.0f, 18.0f, 18.0f }, "aj_check",
              bibCorR(NV_C_STATUS_GREEN), bibCorG(NV_C_STATUS_GREEN), bibCorB(NV_C_STATUS_GREEN), ca);
    TxtLinha h2 = txt_linha_corta(TXT_PAPEL_BODY_L_STRONG,
                                  "Sua Biblioteca continua igual",
                                  BIB_FG, 255, rw - 48.0f);
    TxtLinha s2 = txt_linha_corta(TXT_PAPEL_CAPTION,
                                  "Histórico e progresso são mantidos.",
                                  BIB_FG, 255, rw - 48.0f);
    txt_desenhar_alpha(h2, rx + 48.0f, ry, ca);
    txt_desenhar_alpha(s2, rx + 48.0f, ry + (float)h2.h + 2.0f, BIB_FG66 * ca);
  }

  const float by = r.y + 380.0f;
  if (modal06.erro && modal06ErroMsg[0]) {
    TxtLinha el = txt_linha_corta_bruta(TXT_PAPEL_CAPTION, modal06ErroMsg,
                                        (int)((NV_C_STATUS_RED >> 24) & 255u),
                                        (int)((NV_C_STATUS_RED >> 16) & 255u),
                                        (int)((NV_C_STATUS_RED >> 8) & 255u), 255, r.w - 80.0f);
    txt_desenhar_alpha(el, r.x + 40.0f, by - (float)el.h - 8.0f, ca);
  }

  const int podeEditar = bibModal06PodeEditar();
  const char *rot1 = modal06.pendente == APAGAR06 ? "Salvando…" : "Excluir lista";
  float w0 = modal21_botao_largura("Cancelar", NULL);
  float w1 = modal21_botao_largura(rot1, "aj_trash-2");
  float x0 = r.x + 40.0f, x1 = x0 + w0 + MODAL21_BOTAO_GAP;
  if (!modal06.saindo && p.alpha > 0.5f) {
    ponteiro_alvo(x0, by, w0, MODAL21_BOTAO_H, ponteiroModal06BtnFoco, ponteiroModal06BtnAtiva, 0, 0);
    if (podeEditar)
      ponteiro_alvo(x1, by, w1, MODAL21_BOTAO_H, ponteiroModal06BtnFoco, ponteiroModal06BtnAtiva, 1, 0);
  }
  modal21_botao((GfxRect){ x0, by, w0, MODAL21_BOTAO_H }, "Cancelar", NULL,
                !modal06.secundario, MODAL21_BTN_NORMAL, ca);
  modal21_botao((GfxRect){ x1, by, w1, MODAL21_BOTAO_H }, rot1, "aj_trash-2",
                modal06.secundario != 0,
                podeEditar && !modal06.pendente ? MODAL21_BTN_PERIGO : MODAL21_BTN_DESABILITADO, ca);

  gfx_sem_transformar();
  gfx_opacidade_grupo = opacity;
  ESCALA_REAL_FIM();
}

// B4-08 (j8erx): Opcoes da lista — sempre solido ($glass-solid, 0 blur),
// veu 42% tela cheia, ancorado em (846, 250) largura 470 px.
static void fechaOpcoesLista(int a, int b) { (void)a; (void)b; fecharOpcoesListaAnim(); }
static void ponteiroOpcoesLista(int a, int b) { (void)b; opcoesListaSel = a; }
static void acionaOpcoesLista(int a, int b) { (void)b; executarOpcaoLista(a); }

static void desenhaOpcoesLista(Uint32 agora) {
  float a = valor06(opcoesListaFaixa, agora);
  if (a < 0.005f) return;
  ESCALA_REAL_INI();
  char kick[128];
  const float w = 470.0f, h = 424.0f;
  float rx0 = bibTv() ? 846.0f : ((float)NV_LAYOUT_REAL_W - w) * 0.5f;
  float ry0 = bibTv() ? 250.0f : ((float)NV_LAYOUT_REAL_H - h) * 0.5f;
  if (rx0 + w > (float)NV_LAYOUT_REAL_W - 48.0f) rx0 = (float)NV_LAYOUT_REAL_W - 48.0f - w;
  if (ry0 + h > (float)NV_LAYOUT_REAL_H - 48.0f) ry0 = (float)NV_LAYOUT_REAL_H - 48.0f - h;
  GfxRect r = { rx0, ry0, w, h };
  const char *rotulos[5] = { "Renomear", "Descrição", "Privacidade", "Editar ordem", "Excluir lista" };
  const char *icones[5] = {
    "aj_pencil", "aj_file-text",
    modalLista.privada ? "aj_lock" : "aj_lock-open",
    "aj_arrow-up-down", "aj_trash-2"
  };
  gfx_sem_recorte();
  gfx_cor((GfxRect){ 0.0f, 0.0f, (float)NV_LAYOUT_REAL_W, (float)NV_LAYOUT_REAL_H },
          0.0f, 0.0f, 0.0f, 0.0f, 0.42f * a);
  float opacity = gfx_opacidade_grupo;
  gfx_opacidade_grupo *= a;
  float esc = (ajustes_animacoes_reduzidas() || anim_politica_reduzida)
            ? 1.0f : anim_mistura(NV_MOTION_SHEET_SCALE, 1.0f, a);
  gfx_transformar(r.x + r.w * 0.5f, r.y + r.h * 0.5f, esc, 0.0f, 0.0f);

  if (!gfx_efeitos_minimos())
    gfx_sombra_caixa(r, (float)NV_R_PANEL, 0.0f, 20.0f, 44.0f,
                     bibCorAlpha(NV_C_BIBLIO_DEPTH, a));
  bibCorRect(r, raioPx((float)NV_R_PANEL, r.w, r.h), NV_C_GLASS_SOLID, 1.0f);

  if (opcoesLista && a > 0.5f) {
    ponteiro_camada();
    ponteiro_alvo(0.0f, 0.0f, (float)NV_LAYOUT_REAL_W, (float)NV_LAYOUT_REAL_H,
                  NULL, fechaOpcoesLista, 0, 0);
    ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, NULL, 0, 0);
  }
  snprintf(kick, sizeof kick, "%s · Trakt", i18n("Opções da lista"));
  {
    TxtLinha kl = txt_linha_corta_bruta(TXT_PAPEL_CAPTION, kick, BIB_FG, 255, r.w - 56.0f);
    TxtLinha tl = txt_linha_corta_bruta(TXT_PAPEL_TITLE, modalLista.titulo, BIB_FG, 255, r.w - 56.0f);
    txt_desenhar_alpha(kl, r.x + 28.0f, r.y + 24.0f, BIB_FG66);
    txt_desenhar_alpha(tl, r.x + 28.0f, r.y + 48.0f, 1.0f);
  }
  {
    const float rowH = 56.0f, gap = 4.0f, rx = r.x + 20.0f, rw = r.w - 40.0f;
    float ry = r.y + 104.0f;
    for (int i = 0; i < 5; i++) {
      float k = anim_clamp(animOpcoesLista[i], 0.0f, 1.0f);
      GfxRect row = { rx, ry, rw, rowH };
      if (opcoesLista && a > 0.5f)
        ponteiro_alvo(row.x, row.y, row.w, row.h, ponteiroOpcoesLista, acionaOpcoesLista, i, 0);
      if (k > 0.01f)
        bibCorRect(row, raioPx(T21_R_ROW, row.w, row.h), NV_C_BIBLIO_ROW_SOLID, k);
      gfx_icone((GfxRect){ rx + 16.0f, ry + (rowH - 22.0f) * 0.5f, 22.0f, 22.0f },
                icones[i], bibCorR(NV_C_GLASS_FG), bibCorG(NV_C_GLASS_FG),
                bibCorB(NV_C_GLASS_FG), 0.78f + 0.22f * k);
      {
        float valW = 0.0f;
        if (i == 2) {
          TxtLinha val = txt_linha(TXT_PAPEL_BODY_L_STRONG,
                                   modalLista.privada ? "Privada" : "Pública", BIB_FG, 255);
          valW = (float)val.w + 12.0f;
          txt_desenhar_alpha(val, rx + rw - 16.0f - (float)val.w,
                             ry + (rowH - (float)val.h) * 0.5f, 1.0f);
        }
        TxtLinha lbl = txt_linha_corta(k > 0.5f ? TXT_PAPEL_BODY_L_STRONG : TXT_PAPEL_BODY_L,
                                       rotulos[i], BIB_FG, 255, rw - 70.0f - valW);
        txt_desenhar_alpha(lbl, rx + 54.0f, ry + (rowH - (float)lbl.h) * 0.5f, 0.80f + 0.20f * k);
      }
      ry += rowH + gap;
    }
  }
  gfx_sem_transformar();
  gfx_opacidade_grupo = opacity;
  ESCALA_REAL_FIM();
}
