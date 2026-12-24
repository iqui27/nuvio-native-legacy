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

// B4-09: QR de mentira, borrado, e o cadeado de 64 px. A figura e estatica e nao
// decodifica nada; o endereco real nunca e gerado (nem celb_qr_*) enquanto a
// lista e privada. O desfoque da prancha (raio 6 a 14%) sai uma vez so, na CPU,
// e vira uma textura pequena: nenhum passe de blur por quadro.
#define QRF_LADO  220
#define QRF_BORDA 12
#define QRF_TOTAL (QRF_LADO + 2 * QRF_BORDA)
static GLuint qrFalsoTextura(void) {
  static const char *const linhas[17] = {
    "XXXXXXX.X.XXXXXXX", "X.....X...X.....X", "X.XXX.X.X.X.XXX.X", "X.XXX.X...X.XXX.X",
    "X.XXX.X.X.X.XXX.X", "X.....X.X.X.....X", "XXXXXXX.X.XXXXXXX", "........X........",
    "X.XX.XXX.XX.X.XX.", "..X.X...X..X.X..X", "XXXXXXX.XX.XX.X.X", "X.....X...X..X.X.",
    "X.XXX.X.XX.XXX..X", "X.XXX.X..XX...XX.", "X.XXX.X.X.XX.X.XX", "X.....X..X..X.X..",
    "XXXXXXX.XXX.XX.XX"
  };
  static GLuint tex;
  static unsigned ger;
  if (tex && ger == gfx_ctx_geracao()) return tex;
  ger = gfx_ctx_geracao();
  float *alfa = calloc(QRF_TOTAL * QRF_TOTAL * 2, sizeof *alfa), *tmp = calloc(QRF_TOTAL * QRF_TOTAL * 2, sizeof *tmp);
  unsigned char *px = malloc(QRF_TOTAL * QRF_TOTAL * 4);
  tex = 0;
  if (alfa && tmp && px) {
    float k[19], soma = 0.0f;   // gaussiano de sigma 3 = blur 6 do Pencil
    for (int i = -9; i <= 9; i++) soma += k[i + 9] = expf(-(float)(i * i) / 18.0f);
    for (int y = 0; y < QRF_LADO; y++) for (int x = 0; x < QRF_LADO; x++) {
      float dx = fmaxf(fmaxf(20.0f - x, x - (QRF_LADO - 21.0f)), 0.0f), dy = fmaxf(fmaxf(20.0f - y, y - (QRF_LADO - 21.0f)), 0.0f);
      int mx = (x - 25) / 10, my = (y - 25) / 10;
      int preto = x >= 25 && y >= 25 && mx < 17 && my < 17 && linhas[my][mx] == 'X';
      float *p = &alfa[((y + QRF_BORDA) * QRF_TOTAL + x + QRF_BORDA) * 2];
      p[0] = dx * dx + dy * dy <= 400.0f ? 1.0f : 0.0f;
      p[1] = p[0] * (preto ? 0.045f : 1.0f);
    }
    for (int passo = 0; passo < 2; passo++) {
      float *de = passo ? tmp : alfa, *pa = passo ? alfa : tmp;
      for (int y = 0; y < QRF_TOTAL; y++) for (int x = 0; x < QRF_TOTAL; x++) for (int c = 0; c < 2; c++) {
        float s = 0.0f;
        for (int i = -9; i <= 9; i++) {
          int xx = passo ? x : x + i, yy = passo ? y + i : y;
          if (xx >= 0 && yy >= 0 && xx < QRF_TOTAL && yy < QRF_TOTAL) s += k[i + 9] * de[(yy * QRF_TOTAL + xx) * 2 + c];
        }
        pa[(y * QRF_TOTAL + x) * 2 + c] = s / soma;
      }
    }
    for (int i = 0; i < QRF_TOTAL * QRF_TOTAL; i++) {
      float cob = alfa[i * 2], luz = cob > 0.001f ? alfa[i * 2 + 1] / cob : 1.0f;
      px[i * 4] = px[i * 4 + 1] = px[i * 4 + 2] = (unsigned char)(fminf(luz, 1.0f) * 255.0f + 0.5f);
      px[i * 4 + 3] = (unsigned char)(fminf(cob, 1.0f) * 0.14f * 255.0f + 0.5f);
    }
    tex = gfx_tex_rgba_criar(QRF_TOTAL, QRF_TOTAL, px);
  }
  free(alfa); free(tmp); free(px);
  return tex;
}
static void desenhaQrPrivadoIlustrativo(GfxRect box, float a) {
  GLuint tex = qrFalsoTextura();
  if (tex) {
    gfx_tex_aspect_atual = 0.0f;
    gfx_rect((GfxRect){ box.x - QRF_BORDA, box.y - QRF_BORDA, QRF_TOTAL, QRF_TOTAL }, tex, GFX_TEXTO,
             0, 0.0f, 0.0f, 0.0f, 0, 0, 0, a);
  }
  GfxRect circ = { box.x + (box.w - 64.0f) * 0.5f, box.y + (box.h - 64.0f) * 0.5f, 64.0f, 64.0f };
  if (!gfx_efeitos_minimos()) gfx_sombra_caixa(circ, 32.0f, 0.0f, 8.0f, 20.0f, bibCorAlpha(NV_C_BIBLIO_DEPTH, a));
  bibCorRect(circ, 0.5f, NV_C_GLASS_SOLID, a);
  gfx_anel(circ, 0.5f, 1.0f, 1.0f, 1.0f, 1.0f, GFX_TOK_A(NV_C_STROKE_SOFT) * a);
  bibIcone((GfxRect){ circ.x + 18.0f, circ.y + 18.0f, 28.0f, 28.0f }, "aj_lock", NV_C_GLASS_FG, a);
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
  bibTextoCx(TXT_PAPEL_CAPTION, kick, card.x + x, card.y + y, 19.0f, maxW, NV_C_GLASS_FG_66, a);
}

// Caixa dos quatro modais de lista (B4-08..B4-11): solida nas duas preferencias.
static void bibModalCaixa(GfxRect r, float a) {
  if (!gfx_efeitos_minimos())
    gfx_sombra_caixa(r, (float)NV_R_PANEL, 0.0f, 24.0f, 48.0f, bibCorAlpha(COR_PRETO(0xB3u), a));
  bibCorRect(r, raioPx((float)NV_R_PANEL, r.w, r.h), NV_C_GLASS_SOLID, 1.0f);
}
// Disco com icone, linha forte 21/700 e detalhe 16/500 (B4-09 e B4-10).
static void bibModalItem(float x, float y, float larg, float disco, const char *icone, unsigned fundo, unsigned tinta,
                         const char *linha, const char *detalhe, float a) {
  GfxRect d = { x, y + (46.0f - disco) * 0.5f, disco, disco };
  float ic = disco * 0.5f, tx = x + disco + (disco > 38.0f ? 16.0f : 14.0f);
  bibCorRect(d, 0.5f, fundo, a);
  bibIcone((GfxRect){ d.x + (disco - ic) * 0.5f, d.y + (disco - ic) * 0.5f, ic, ic }, icone, tinta, a);
  bibTextoCx(TXT_VOD_21B, i18n(linha), tx, y, 25.0f, x + larg - tx, NV_C_GLASS_FG, a);
  bibTextoCx(TXT_PAPEL_CAPTION, i18n(detalhe), tx, y + 27.0f, 19.0f, x + larg - tx, NV_C_GLASS_FG_66, a);
}
static void bibModalErro(float x, float base, float larg, float a) {
  if (!modal06.erro || !modal06ErroMsg[0]) return;
  bibTextoCx(TXT_PAPEL_CAPTION, modal06ErroMsg, x, base - 23.0f, 19.0f, larg, NV_C_STATUS_RED, a);
}
// Os dois botoes do rodape. `perigo` so muda a tinta do segundo em repouso.
static void bibModalBotoes(GfxRect r, float by, const char *rot0, const char *rot1, const char *ic1,
                           unsigned tom1, int comSegundo, int podeSegundo, float alvo, float a) {
  // O foco acende no proprio botao e a fileira abre espaco (movfoco.h).
  const int sel = modal06.secundario ? 1 : 0;
  const float f0 = foco_vivo(&modal06, 0, !sel), f1 = foco_vivo(&modal06, 1, sel);
  bibFileiraPasso(&modalMov, &modal06, sel);
  float w0 = bibAcaoW(i18n(rot0), NULL, f0);
  float w1 = comSegundo ? bibAcaoW(i18n(rot1), ic1, f1) : 0.0f;
  GfxRect b0 = { r.x + 40.0f, by, w0, 56.0f }, b1 = { b0.x + w0 + 12.0f, by, w1, 56.0f };
  if (!modal06.saindo && alvo > 0.5f) {
    ponteiro_alvo(b0.x, b0.y, b0.w, b0.h, ponteiroModal06BtnFoco, ponteiroModal06BtnAtiva, 0, 0);
    if (comSegundo && podeSegundo)
      ponteiro_alvo(b1.x, b1.y, b1.w, b1.h, ponteiroModal06BtnFoco, ponteiroModal06BtnAtiva, 1, 0);
  }
  // Repouso sem superficie: so a acao em foco ganha a pilula do acento.
  GfxTransforma tr = movfoco_ini(b0, movfoco_pose_faixa(&modalMov, 0, MOVF_BOTAO, 0, comSegundo ? 1 : 0));
  bibAcao(b0, i18n(rot0), NULL, f0, 0, a);
  movfoco_fim(tr);
  if (comSegundo) {
    tr = movfoco_ini(b1, movfoco_pose_faixa(&modalMov, 1, MOVF_BOTAO, 0, 1));
    bibAcaoTom(b1, i18n(rot1), ic1, f1, 0, tom1, podeSegundo && !modal06.pendente ? a : a * 0.45f);
    movfoco_fim(tr);
  }
}

// Selo "Private" / "Public" no canto do cabecalho (35 de altura).
static void desenhaSeloPrivacidade(GfxRect card, int privada, float a) {
  unsigned tinta = privada ? NV_C_GLASS_FG_88 : NV_C_PRESSURE_OK;
  TxtLinha tl = txt_linha_bruta(TXT_VOD_16S, i18n(privada ? "Privada" : "Pública"), GFX_TOK_BYTES(tinta), 255);
  float pw = (float)tl.w + 54.0f;
  GfxRect pill = { card.x + card.w - 40.0f - pw, card.y + 48.0f, pw, 35.0f };
  bibCorRect(pill, 0.5f, privada ? COR_BRANCO(0x12u) : bibCorAlpha(NV_C_PRESSURE_OK, 31.0f / 255.0f), a);
  bibIcone((GfxRect){ pill.x + 14.0f, pill.y + 8.5f, 18.0f, 18.0f }, privada ? "aj_lock" : "aj_globe", tinta, a);
  txt_desenhar_alpha(tl, pill.x + 40.0f, pill.y + (pill.h - (float)tl.h) * 0.5f, a * BIB_A(tinta));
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
    if (t) gfx_arte_cover(cr, t, tex_aspecto(urls[i]), 6.0f, 0, a);
    else {
      bibCorRect(cr, raioPx(6.0f, cw, ch), NV_C_SOLID_CHIP, a);
    }
    cx += cw + gap;
  }
  int resto = total > nUrls ? total - nUrls : 0;
  if (resto > 0) {
    char mais[24];
    snprintf(mais, sizeof mais, "+%d", resto);
    bibTextoCx(TXT_VOD_16S, mais, cx, card.y + y, ch, 120.0f, NV_C_GLASS_FG_66, a);
  }
}

// O tamanho da folha vem da mola (biblioteca_atualizar); a luz e o veu, de pose06.
static float bibModalEscala(const Pose06 *p) {
  return p->escala >= 1.0f && !modal06.saindo && folhaModal <= 0.0f ? 1.0f
       : bibReduzido() ? 1.0f : anim_mistura(NV_MOTION_SHEET_SCALE, 1.0f, folhaModal);
}
static void desenhaCompartilharTv(Uint32 agora) {
  if (!modal06Ativo || modal06.tela == EXCLUIR06) return;
  int urlValida = bibModal06UrlValida();
  Pose06 p = pose06(&modal06, agora, urlValida);
  if (p.alpha <= 0.002f && p.veu <= 0.002f) return;

  ESCALA_REAL_INI();
  gfx_sem_recorte();
  gfx_cor((GfxRect){ 0.0f, 0.0f, (float)NV_LAYOUT_REAL_W, (float)NV_LAYOUT_REAL_H },
          0.0f, 0.0f, 0.0f, 0.0f, bibVeu(p.veu));

  GfxRect r = { (float)p.x, (float)p.y, (float)p.w, (float)p.h };
  float opacity = gfx_opacidade_grupo;
  gfx_opacidade_grupo *= p.alpha;
  gfx_transformar(r.x + r.w * 0.5f, r.y + r.h * 0.5f, bibModalEscala(&p), 0.0f, 0.0f);

  bibModalCaixa(r, p.alpha);

  if (!modal06.saindo && p.alpha > 0.5f) {
    ponteiro_camada();
    ponteiro_alvo(0.0f, 0.0f, (float)NV_LAYOUT_REAL_W, (float)NV_LAYOUT_REAL_H,
                  NULL, ponteiroModal06Fora, 0, 0);
    ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, NULL, 0, 0);
  }

  float ca = p.conteudo;
  const int podeEditar = bibModal06PodeEditar();
  char ttl[220];
  desenhaModalKicker(r, &modalLista, 0, 40.0f, 36.0f, r.w - 220.0f, ca);
  desenhaSeloPrivacidade(r, modal06.tela == PRIVADA06, ca);
  snprintf(ttl, sizeof ttl, i18n("Compartilhar “%s”"), modalLista.titulo);
  bibTextoCx(TXT_PAPEL_TITLE, ttl, r.x + 40.0f, r.y + 61.0f, 34.0f, r.w - 220.0f, NV_C_GLASS_FG, ca);

  const GfxRect qr = { r.x + 40.0f, r.y + 123.0f, 220.0f, 220.0f };
  if (modal06.tela == PRIVADA06) {
    const float tx = r.x + 296.0f, tw = 564.0f, by = r.y + 371.0f;
    desenhaQrPrivadoIlustrativo(qr, ca);
    txt_bloco_corta(TXT_PAPEL_BODY_L, "Só você vê esta lista. Torne-a pública no Trakt para compartilhar um QR code.",
                    BIB_FG_R, BIB_FG_G, BIB_FG_B, tx, r.y + 140.0f, tw, 30.8f, ca, 2);
    bibModalItem(tx, r.y + 218.0f, tw, 36.0f, "aj_globe", bibCorAlpha(NV_C_PRESSURE_OK, 38.0f / 255.0f), NV_C_PRESSURE_OK,
                 "Qualquer pessoa pode ver esta lista no Trakt", "Suas outras listas e seu histórico não mudam.", ca);
    bibModalItem(tx, r.y + 282.0f, tw, 36.0f, "aj_rotate-ccw", NV_C_GLASS_CHIP, NV_C_GLASS_FG_88,
                 "Você pode torná-la privada novamente", "Escolha Tornar privada na próxima tela.", ca);
    bibModalErro(tx, by, tw, ca);
    bibModalBotoes(r, by, "Cancelar", modal06.pendente == PUBLICAR06 ? "Salvando…" : "Tornar pública", "aj_globe", NV_C_GLASS_FG,
                   1, podeEditar, p.alpha, ca);
  } else {
    // B4-11. p.qr governa tanto o codigo quanto o endereco (MODAIS.md).
    static const char *const passos[3] = {
      "Abra a câmera do celular", "Aponte para o código", "Toque no link para abrir a lista"
    };
    const float tx = r.x + 300.0f, tw = 560.0f, by = r.y + 406.0f;
    if (p.qr) {
      if (!gfx_efeitos_minimos())
        gfx_sombra_caixa(qr, (float)NV_R_TILE, 0.0f, 0.0f, 40.0f, bibCorAlpha(COR_BRANCO(0x1Fu), ca));
      celb_qr_desenhar_placa(urlLista, qr.x, qr.y, qr.w, (float)NV_R_TILE, ca);
    } else {
      bibCorRect(qr, raioPx((float)NV_R_TILE, qr.w, qr.h), NV_C_SOLID_CHIP, ca);
      bibIcone((GfxRect){ qr.x + 86.0f, qr.y + 86.0f, 48.0f, 48.0f },
               urlValida ? "aj_qr-code" : "aj_circle-alert", NV_C_GLASS_FG_66, ca);
    }
    for (int s = 0; s < 3; s++) {
      const float y = r.y + 123.0f + (float)s * 46.0f;
      char num[4];
      snprintf(num, sizeof num, "%d", s + 1);
      GfxRect n = { tx, y, 32.0f, 32.0f };
      bibCorRect(n, 0.5f, NV_C_GLASS_CHIP, ca);
      TxtLinha nl = txt_linha_bruta(TXT_PAPEL_T16B, num, BIB_FG, 255);
      txt_desenhar_alpha(nl, n.x + (n.w - (float)nl.w) * 0.5f, n.y + (n.h - (float)nl.h) * 0.5f, ca);
      bibTextoCx(s ? TXT_VOD_21M : TXT_VOD_21S, i18n(passos[s]), tx + 46.0f, y + 4.0f, 25.0f, tw - 46.0f,
                 s ? NV_C_GLASS_FG_88 : NV_C_GLASS_FG, ca);
    }
    GfxRect url = { tx, r.y + 261.0f, tw, 49.0f };
    float rUrl = raioPx((float)NV_R_COMPACT, url.w, url.h);
    bibCorRect(url, rUrl, COR_BRANCO(0x0Au), ca);
    gfx_anel(url, rUrl, 1.0f, 1.0f, 1.0f, 1.0f, GFX_TOK_A(NV_C_SURFACE) * ca);
    bibIcone((GfxRect){ url.x + 16.0f, url.y + 15.5f, 18.0f, 18.0f }, "aj_link", NV_C_GLASS_FG_66, ca);
    if (p.qr) {
      const char *curta = strncmp(urlLista, "https://", 8) == 0 ? urlLista + 8
                        : strncmp(urlLista, "http://", 7) == 0 ? urlLista + 7 : urlLista;
      bibTextoCx(TXT_VOD_21M, curta, url.x + 44.0f, url.y + 12.0f, 25.0f, url.w - 60.0f, NV_C_GLASS_FG, ca);
    } else if (!urlValida)
      bibTextoCx(TXT_VOD_21M, i18n("URL indisponível"), url.x + 44.0f, url.y + 12.0f, 25.0f, url.w - 60.0f, NV_C_GLASS_FG_66, ca);
    desenhaCapasCompartilhar(r, 300.0f, 324.0f, ca);
    bibModalErro(tx, by, tw, ca);
    bibModalBotoes(r, by, "Pronto", modal06.pendente == RESTRINGIR06 ? "Salvando…" : "Tornar privada", "aj_lock", NV_C_GLASS_FG,
                   podeEditar, podeEditar, p.alpha, ca);
    TxtLinha hl = txt_linha(TXT_VOD_16R, "Qualquer pessoa com o link pode ver", BIB_FG, 255);
    float hx = r.x + r.w - 40.0f - (float)hl.w;
    bibIcone((GfxRect){ hx - 24.0f, by + 20.5f, 16.0f, 16.0f }, "aj_eye", NV_C_GLASS_FG_66, ca);
    txt_desenhar_alpha(hl, hx, by + (56.0f - (float)hl.h) * 0.5f, BIB_A(NV_C_GLASS_FG_66) * ca);
  }

  gfx_sem_transformar();
  gfx_opacidade_grupo = opacity;
  ESCALA_REAL_FIM();
}

// Vermelhos da confirmacao (Xg8i9): sem token no .pen, valor literal da prancha.
#define BIB_PERIGO    0xE5484DFFu
#define BIB_PERIGO_FG NV_C_HOME21_C_FF6B6E
static void desenhaConfirmApagar(Uint32 agora) {
  if (!modal06Ativo || modal06.tela != EXCLUIR06) return;
  Pose06 p = pose06(&modal06, agora, 0);
  if (p.alpha <= 0.002f && p.veu <= 0.002f) return;

  ESCALA_REAL_INI();
  gfx_sem_recorte();
  gfx_cor((GfxRect){ 0.0f, 0.0f, (float)NV_LAYOUT_REAL_W, (float)NV_LAYOUT_REAL_H },
          0.0f, 0.0f, 0.0f, 0.0f, bibVeu(p.veu));

  GfxRect r = { (float)p.x, (float)p.y, (float)p.w, (float)p.h };
  float opacity = gfx_opacidade_grupo;
  gfx_opacidade_grupo *= p.alpha;
  gfx_transformar(r.x + r.w * 0.5f, r.y + r.h * 0.5f, bibModalEscala(&p), 0.0f, 0.0f);

  bibModalCaixa(r, p.alpha);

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

    // Leque da prancha: a 3a a -12 graus e a 2a a +10 atras, a 1a reta na frente.
    static const struct { float cx, cy, rad; } LEQUE[3] = {
      { 33.0f, 85.5f, -0.2094f }, { 113.5f, 63.5f, 0.1745f }, { 75.0f, 65.0f, 0.0f }
    };
    const float cw = 76.0f, ch = 114.0f, bx = r.x + 40.0f, by0 = r.y + 36.0f;
    for (int k = 0; k < 3; k++) {
      int i = 2 - k;
      float cx = bx + LEQUE[k].cx, cy = by0 + LEQUE[k].cy;
      GfxRect cr = { cx - cw * 0.5f, cy - ch * 0.5f, cw, ch };
      GLuint t = i < nUrls ? tex_obter_larg(urls[i], cw) : 0;
      if (LEQUE[k].rad != 0.0f) gfx_girar(LEQUE[k].rad, cx, cy);
      if (!gfx_efeitos_minimos()) gfx_sombra_caixa(cr, 10.0f, 0.0f, 8.0f, 18.0f, bibCorAlpha(NV_C_BIBLIO_DEPTH, ca));
      if (t) gfx_arte_cover(cr, t, tex_aspecto(urls[i]), 10.0f, 0, ca);
      else bibCorRect(cr, raioPx(10.0f, cw, ch), NV_C_SOLID_CHIP, ca);
      gfx_anel(cr, raioPx(10.0f, cw, ch), 1.0f, 0.0f, 0.0f, 0.0f, 0.5f * ca);
      if (LEQUE[k].rad != 0.0f) gfx_sem_girar();
    }
    GfxRect selo = { bx + 104.0f, by0 + 94.0f, 44.0f, 44.0f }, aro = { selo.x - 3.0f, selo.y - 3.0f, 50.0f, 50.0f };
    bibCorRect(aro, 0.5f, NV_C_GLASS_SOLID, ca);
    bibCorRect(selo, 0.5f, BIB_PERIGO, ca);
    gfx_icone((GfxRect){ selo.x + 11.0f, selo.y + 11.0f, 22.0f, 22.0f }, "aj_trash-2", 1.0f, 1.0f, 1.0f, ca);

    char msg[220];
    desenhaModalKicker(r, &modalLista, 1, 218.0f, 76.0f, 522.0f, ca);
    snprintf(msg, sizeof msg, i18n("Apagar “%s”?"), modalLista.titulo);
    bibTextoCx(TXT_PAPEL_TITLE, msg, r.x + 218.0f, r.y + 103.0f, 34.0f, 522.0f, NV_C_GLASS_FG, ca);
  }

  { GfxRect box = { r.x + 40.0f, r.y + 204.0f, 700.0f, 148.0f };
    float rb = raioPx((float)NV_R_TILE, box.w, box.h);
    bibCorRect(box, rb, COR_BRANCO(0x08u), ca);
    gfx_anel(box, rb, 1.0f, 1.0f, 1.0f, 1.0f, GFX_TOK_A(NV_C_GLASS_SEG) * ca);
    bibModalItem(box.x + 20.0f, box.y + 20.0f, 660.0f, 40.0f, "aj_x", bibCorAlpha(BIB_PERIGO, 38.0f / 255.0f), BIB_PERIGO_FG,
                 "Removida do Trakt em todos os dispositivos",
                 "Não dá para desfazer e links compartilhados param de funcionar.", ca);
    bibModalItem(box.x + 20.0f, box.y + 82.0f, 660.0f, 40.0f, "aj_check", bibCorAlpha(NV_C_PRESSURE_OK, 38.0f / 255.0f), NV_C_PRESSURE_OK,
                 "Sua Biblioteca continua igual", "Histórico e progresso são mantidos.", ca);
  }
  { const float by = r.y + 380.0f;
    bibModalErro(r.x + 40.0f, by, r.w - 80.0f, ca);
    bibModalBotoes(r, by, "Cancelar", modal06.pendente == APAGAR06 ? "Salvando…" : "Excluir lista", "aj_trash-2", NV_C_PRESSURE_CRIT,
                   1, bibModal06PodeEditar(), p.alpha, ca);
  }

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
  const float w = 470.0f, h = 425.0f;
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
          0.0f, 0.0f, 0.0f, 0.0f, bibVeu(bibVeuA() * a));
  float opacity = gfx_opacidade_grupo;
  gfx_opacidade_grupo *= a;
  float esc = (ajustes_animacoes_reduzidas() || anim_politica_reduzida)
            ? 1.0f : anim_mistura(NV_MOTION_SHEET_SCALE, 1.0f, folhaOpcoes);
  gfx_transformar(r.x + r.w * 0.5f, r.y + r.h * 0.5f, esc, 0.0f, 0.0f);

  bibModalCaixa(r, a);

  if (opcoesLista && a > 0.5f) {
    ponteiro_camada();
    ponteiro_alvo(0.0f, 0.0f, (float)NV_LAYOUT_REAL_W, (float)NV_LAYOUT_REAL_H,
                  NULL, fechaOpcoesLista, 0, 0);
    ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, NULL, 0, 0);
  }
  snprintf(kick, sizeof kick, "%s · Trakt", i18n("Opções da lista"));
  {
    bibTextoCx(TXT_PAPEL_CAPTION, kick, r.x + 28.0f, r.y + 28.0f, 19.0f, r.w - 56.0f, NV_C_GLASS_FG_66, 1.0f);
    bibTextoCx(TXT_PAPEL_TITLE, modalLista.titulo, r.x + 28.0f, r.y + 51.0f, 34.0f, r.w - 56.0f, NV_C_GLASS_FG, 1.0f);
  }
  for (int i = 0; i < 5; i++) {
    float k = anim_clamp(animOpcoesLista[i], 0.0f, 1.0f), valW = 0.0f;
    GfxRect row = { r.x + 28.0f, r.y + 101.0f + (float)i * 60.0f, r.w - 56.0f, 56.0f };
    if (opcoesLista && a > 0.5f)
      ponteiro_alvo(row.x, row.y, row.w, row.h, ponteiroOpcoesLista, acionaOpcoesLista, i, 0);
    GfxTransforma tr = bibItemIni(row, tamOpcoesLista[i], k);   // linha larga: acende e afunda
    if (k > 0.01f) {
      if (!gfx_efeitos_minimos())
        gfx_sombra_caixa(row, (float)NV_R_TILE, 0.0f, 5.0f, 14.0f, bibCorAlpha(NV_C_BIBLIO_DEPTH, k));
      bibCorRect(row, raioPx((float)NV_R_TILE, row.w, row.h), NV_C_BIBLIO_ROW_SOLID, k);
    }
    bibIcone((GfxRect){ row.x + 16.0f, row.y + 16.0f, 24.0f, 24.0f }, icones[i], NV_C_GLASS_FG, anim_mistura(BIB_A(NV_C_GLASS_FG_66), 1.0f, k));
    if (i == 2) {
      TxtLinha val = txt_linha(TXT_PAPEL_T22B, modalLista.privada ? "Privada" : "Pública", BIB_FG, 255);
      valW = (float)val.w + 16.0f;
      txt_desenhar(val, row.x + row.w - 16.0f - (float)val.w, row.y + (56.0f - (float)val.h) * 0.5f);
    }
    bibTextoFoco(TXT_PAPEL_BODY_L, row.y + 14.5f, 27.0f, NV_C_GLASS_FG_88, TXT_PAPEL_T22B, row.y + 14.5f, 27.0f,
                 NV_C_GLASS_FG, i18n(rotulos[i]), row.x + 56.0f, row.w - 72.0f - valW, k, 1.0f);
    gfx_transforma_por(tr);
  }
  gfx_sem_transformar();
  gfx_opacidade_grupo = opacity;
  ESCALA_REAL_FIM();
}
