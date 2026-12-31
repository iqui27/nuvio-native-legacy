// FOLHA OPCOES NA TV (Fluxo 11, versao final). Incluida por player.c: as acoes,
// a abertura e o fechamento sao os de sempre (opcoesExecutarItem, Modal21P5).
#define OPN_W 760.0f
enum { OPN_CHAMAR = 90, OPN_REAGIR, OPN_SEM, OPN_CENA = 100 };          // OPN_CENA + i = a i-esima cena marcada
#define OPN_MAX 20
#ifdef NV_PLAYER_DEBUG
#define OP_T_FOCO_ OP_T_FOCO
#else
#define OP_T_FOCO_ -1
#endif
typedef struct { int id, lin; GfxRect r; } OpnCel;
static struct { int id; FtvMola f[OPN_MAX]; int fid[OPN_MAX]; Uint32 t; MarcaCena cena[2]; } opn;

static int opnTem(int id) {
  int it[OP_N], n = opcoesItensVisiveis(it);
  for (int i = 0; i < n; i++) if (it[i] == id) return 1;
  return 0;
}
// O lugar de tudo, a partir do canto da folha. Devolve quantas celulas; `alt` = altura.
static int opnMontar(OpnCel *c, float *alt, float *yCenas, float *yFio) {
  int n = 0, lin = 0, nc = opnTem(OP_CENAS) ? cenasDoTituloAtual(NULL, 0) : 0;
  float y = 76.0f;
  MarcaCena m[MARCACENA_MAX];
#define CEL(ID, X, W, H) c[n++] = (OpnCel){ ID, lin, { X, y, W, H } }
  int sala = juntos_ativo();   // na sala, chamar e reagir vem primeiro
  if (sala && juntosui_segurando()) { CEL(OPN_SEM, 28, 346, 72); CEL(OPN_CHAMAR, 386, 346, 72); lin++; y += 84; }   // alguem caiu e a sala espera
  else if (sala) { CEL(OPN_CHAMAR, 28, 346, 72); CEL(OPN_REAGIR, 386, 346, 72); lin++; y += 84; }
  CEL(OP_PROPORCAO, 28, 704, 188); lin++; y += 200;
  if (opnTem(OP_PERDI)) { CEL(OP_COMECAR, 28, 346, 100); CEL(OP_PERDI, 386, 346, 100); } else CEL(OP_COMECAR, 28, 704, 100);
  lin++; y += 112;
  int neste = opnTem(OP_NESTE), corrigir = opnTem(OP_CORRIGIR_MARCADOR), marcar = opnTem(OP_MARCAR);
  // Na folha cheia, as quatro linhas de texto dividem os 48 px que faltam.
  float linha = corrigir && neste && marcar && (sala || OP_T_FOCO_ >= 0) ? 52.0f : 64.0f;
  if (neste) { CEL(OP_NESTE, 28, 704, 88); lin++; y += 100; }
  if (corrigir) { CEL(OP_CORRIGIR_MARCADOR, 28, 704, linha); lin++; y += linha; }
  *yCenas = -1;
  if (marcar) {
    *yCenas = y + 20.0f; y += 46;
    CEL(OP_MARCAR, 28, 170, 138);
    cenasDoTituloAtual(m, MARCACENA_MAX);
    for (int i = 0; i < nc && i < 2; i++) { opn.cena[i] = m[nc - 1 - i]; CEL(OPN_CENA + i, 206.0f + 178.0f * i, 170, 138); }
    if (nc > 0) CEL(OP_CENAS, nc > 1 ? 562 : 384, 170, 138);
    lin++; y += 154;
  }
  *yFio = y; y += 12;
  CEL(OP_ESTAT, 28, 704, linha); lin++; y += linha;
  CEL(OP_PLAYINFO, 28, 704, linha); lin++; y += linha;
  CEL(OP_MAIS, 28, 704, linha); lin++; y += linha;
#ifdef NV_PLAYER_DEBUG
  if (!sala) { CEL(OP_T_FOCO, 28, 320, 64); CEL(OP_T_BOTOES, 352, 380, 64); lin++; y += 64; }   // o veu fica so na lista com rolagem
#endif
#undef CEL
  *alt = y + 24.0f;
  return n;
}
static GfxRect opnDestino(void) {
  OpnCel c[OPN_MAX]; float h, a, b;
  opnMontar(c, &h, &a, &b);
  return (GfxRect){ NV_VTELA_W - (float)NV_SP_TV_SAFE - OPN_W, (float)MODAL21_FOLHA_TOPO, OPN_W, h };
}
// Interface ampliada encolhe a tela virtual: sem altura para a folha inteira, vale a lista com rolagem.
static int opnCabe(void) { return osdNovo() && opnDestino().h <= NV_VTELA_H - 2.0f * MODAL21_FOLHA_TOPO; }
static int opnAspectoPode(void) {
  return aberto && !saindo && osdNovo() && !mini && !janAtiva && !retido && !trocaEpisodio &&
         !player_carregando() && !recuperacao.ativa && !aspPendente && !dvtela_visivel() &&
         !(durFonteAcaoAte && durFonteAcaoAte == toastAte && (Sint32)(toastAte - SDL_GetTicks()) > 0) &&
         !erroFonte && !retomarDialogo && !durDivDialogo && !contribDialogo &&
         !posplay_visivel() && !partescartao_visivel() && !reacao_visivel() && !central_aberta();
}
static int opnHabilitado(int id) {
  if (id == OP_CORRIGIR_MARCADOR) return corrMarcadorAtivo(NULL, NULL);
  if (id == OP_COMECAR) return opcoesComecarHabilitado();
  if (id == OP_PROPORCAO) return opnAspectoPode();
  return 1;
}
static int opnAchar(const OpnCel *c, int n) {
  int primeiro = -1;
  for (int i = 0; i < n; i++) {
    if (c[i].id == OP_CORRIGIR_MARCADOR && opn.id == c[i].id) return i;
    if (!opnHabilitado(c[i].id)) continue;
    if (c[i].id == opn.id) return i;
    if (primeiro < 0) primeiro = i;
  }
  return primeiro;   // a folha sempre contém Mais controles
}
static FtvMola *opnMola(int id) {
  int livre = -1;
  for (int i = 0; i < OPN_MAX; i++) { if (opn.fid[i] == id + 1) return &opn.f[i]; if (livre < 0 && !opn.fid[i]) livre = i; }
  if (livre < 0) livre = 0;
  opn.fid[livre] = id + 1; opn.f[livre] = (FtvMola){ 0, 0 };
  return &opn.f[livre];
}
// Mostra o modo no vídeo, sem alterar a preferência enquanto a pessoa
// compara. A mesma prévia abre pelo cartão (d = 0) e pelas setas (d = ±1).
#define ASP_ILHA_MS 4000u
static void opnAspecto(int d) {
  if (!aspIlha.ativa) {
    if (!opnAspectoPode()) return;
    aspIlha.modo = modoDisponivel(aspecto) ? aspecto : PLR_ASP_ORIGINAL;
    aspIlha.fonte = fonteAcaoGeracao;
    aspIlha.ativa = 1;
    modal21_p5_fechar(&opcoes.p5);
    visivel = 0;
    durFonteAcaoAte = toastAte = 0;
    toastTexto[0] = 0;
  }
  aspIlha.ate = SDL_GetTicks() + ASP_ILHA_MS;
  if (!d) return;
  int m = aspIlha.modo;
  for (int i = 0; i < PLR_ASP_N; i++) {
    m = (m + d + PLR_ASP_N) % PLR_ASP_N;
    if (modoDisponivel(m)) break;
  }
  aspIlha.modo = m;
  aplicarAspecto();
}

static void opnAspectoTerminar(int confirmar) {
  aspIlha.ativa = 0;
  if (aspIlha.modo != aspecto) {
    if (confirmar) player_aspecto_definir(aspIlha.modo);
    else aplicarAspecto();
  }
  // Uma resposta rápida pode chegar durante a saída. Em movimento reduzido
  // a folha precisa terminar a fusão antes de abrir no mesmo cartão.
  aspIlha.voltar = 1;
  pausao_activity();
}
static void opnAspectoAtualizar(Uint32 agora) {
  if (!opnAspectoPode() || toastTexto[0] || aspIlha.fonte != fonteAcaoGeracao) opcoesFecharAgora();
  else if (!modoDisponivel(aspIlha.modo) || (Sint32)(agora - aspIlha.ate) >= 0)
    opnAspectoTerminar(0);
}
static void opnAspectoClique(int cancelar, int b) {
  (void)b;
  if (aspIlha.ativa) opnAspectoAtualizar(SDL_GetTicks());
  if (aspIlha.ativa) opnAspectoTerminar(!cancelar);
}
static int opnEvento(const SDL_Event *e) {
  // TVs também repetem KEYDOWN com repeat = 0. O mesmo gesto de OK ou
  // Voltar não pode atravessar a troca entre folha e Ilha.
  int tecla = e->type == SDL_KEYDOWN || e->type == SDL_KEYUP;
  int voltar = tecla && nv_tecla_voltar(e);
  int id = voltar ? 2000 : okgesto_id(e);  // fora da faixa de OK físico e sintético
  int abre = id && !voltar && opcoes.p5.estado == M21_ABERTO && osdNovo() &&
             (opnCabe() ? opn.id : opcoes.focoId) == OP_PROPORCAO;
  int fecha = voltar && opcoesAberta() && osdNovo();
  if (okgesto_filtrar_id(&opcoes.gesto, e, id, aspIlha.ativa || abre || fecha ? 1 : -1, 1)) return 1;
  if (!aspIlha.ativa && fecha && e->type == SDL_KEYDOWN) {
    if (!e->key.repeat) modal21_p5_fechar(&opcoes.p5);
    return 1;
  }
  if (!aspIlha.ativa) return aspIlha.voltar && tecla;
  if (okgesto_perdeu_foco(e)) { opcoesFecharAgora(); return 0; }
  if (!tecla) return 0;
  if (e->type == SDL_KEYUP || e->key.repeat) return 1;
  opnAspectoAtualizar(SDL_GetTicks());
  if (!aspIlha.ativa) return 1;
  SDL_Keycode k = e->key.keysym.sym;
  if (id) opnAspectoTerminar(!voltar);
  else if (k == SDLK_LEFT || k == SDLK_RIGHT) opnAspecto(k == SDLK_RIGHT ? 1 : -1);
  else if (ponteiro_ativo() && (k == SDLK_UP || k == SDLK_DOWN)) opnAspecto(k == SDLK_DOWN ? 1 : -1);
  return 1;
}
static void opnExecutar(int id) {
  if (!opnHabilitado(id)) return;
  if (id == OPN_SEM) { modal21_p5_fechar(&opcoes.p5); (void)juntos_comecar_sem_esperar(); return; }
  if (id == OPN_CHAMAR || id == OPN_REAGIR) { modal21_p5_fechar(&opcoes.p5); if (id == OPN_CHAMAR) juntosui_abrir_convidar_player(); else (void)juntosui_abrir_regua_player(); return; }
  if (id >= OPN_CENA) { MarcaCena m = opn.cena[id - OPN_CENA]; modal21_p5_fechar(&opcoes.p5); cenasPular(&m); return; }
  opcoesExecutarItem(id);
}
static void opnFocarPt(int id, int d) {
  (void)d;
  if (opcoes.p5.estado == M21_ABERTO && opnHabilitado(id)) opn.id = id;
}
static void opnAtivarPt(int id, int d) {
  if (!modal21_p5_pode_ativar(&opcoes.p5) || !opnHabilitado(id)) return;
  opn.id = id;
  if (id == OP_PROPORCAO) opnAspecto(d);
  else opnExecutar(id);
}

static int opnTecla(const SDL_Event *e) {
  OpnCel c[OPN_MAX]; float h, y1, y2;
  int n = opnMontar(c, &h, &y1, &y2), i = opnAchar(c, n);
  SDL_Keycode k = e->key.keysym.sym;
  if (k == SDLK_LEFT || k == SDLK_RIGHT) {
    int d = k == SDLK_RIGHT ? 1 : -1;
    if (c[i].id == OP_PROPORCAO) { if (!e->key.repeat) opnAspecto(d); }
    else if (i + d >= 0 && i + d < n && c[i + d].lin == c[i].lin && opnHabilitado(c[i + d].id))
      opn.id = c[i + d].id;
  } else if (k == SDLK_UP || k == SDLK_DOWN) {
    int d = k == SDLK_DOWN ? 1 : -1;
    float cx = c[i].r.x + (c[i].r.w > 600 ? 1.0f : c[i].r.w * 0.5f);
    for (int lin = c[i].lin + d; lin >= 0 && lin <= c[n - 1].lin; lin += d) {
      int alvo = -1; float melhor = 1e9f;
      for (int j = 0; j < n; j++) if (c[j].lin == lin && opnHabilitado(c[j].id)) {
        float dist = fabsf(c[j].r.x + c[j].r.w * 0.5f - cx);
        if (dist < melhor) { melhor = dist; alvo = j; }
      }
      if (alvo >= 0) { opn.id = c[alvo].id; break; }
    }
  }
  return 1;
}

static void opnFoto(GfxRect r, float raio, const char *url, float f, float escuro, float a) {
  float s = 1.0f + 0.10f * f; GLuint t;
  GfxRect q = { r.x + r.w * 0.5f - r.w * s * 0.5f, r.y + r.h - r.h * s, r.w * s, r.h * s };
  if (f > 0.01f) gfx_sombra_caixa(q, raio, 0, 16, 34, (unsigned)(0.60f * anim_clamp(f, 0, 1) * a * 255));
  gfx_cor(q, raio / q.h, GFX_TOK_RGB(NV_C_SOLID_INFO), a);
  t = url && url[0] ? tex_obter_larg_qualquer(url, 480) : 0;
  if (t) { gfx_tex_aspect_atual = tex_aspecto(url); gfx_rect(q, t, GFX_ARTE_M6, 0, 0, 0, raio / q.h, 1, 1, 1, a); gfx_tex_aspect_atual = 0.0f; }
  if (escuro > 0.0f) gfx_cor(q, raio / q.h, GFX_TOK_RGB(NV_C_GLASS_BG), escuro * a);
}

static void opnDesenhar(Uint32 agora, const Modal21P5 *m, float dx, float ac) {
  OpnCel c[OPN_MAX]; float h, yC, yF, dt = opn.t && agora - opn.t < 200 ? (float)(agora - opn.t) / 1000.0f : 0.016f, grupo = 0.0f;
  int n = opnMontar(c, &h, &yC, &yF), pass, sel;
  const CatItem *ct = item();
  const char *cena = ct ? ct->backdrop : "";
  float X = m->curRect.x + m->curRect.w - OPN_W + dx, Y = m->curRect.y;
  opn.t = agora;
  if (dt > 0.05f) dt = 0.05f;
  sel = opnAchar(c, n); opn.id = c[sel].id;
  for (int i = 0; i < n; i++) { FtvMola *q = opnMola(c[i].id); ftv_foco(q, i == sel, dt); if ((c[i].id == OP_MARCAR || c[i].id == OP_CENAS || c[i].id >= OPN_CENA) && q->x > grupo) grupo = q->x; }
  grupo = anim_clamp(grupo, 0, 1);
  { char sl[384] = ""; const char *q = juntosui_segurando();
    if (q) snprintf(sl, sizeof sl, i18n("%s caiu"), q);
    else rotuloEpisodioTV(sl, sizeof sl);
    if (sl[0]) ftv_texto(TXT_AJ_ITEM, sl, X + 36.0f + (float)txt_largura(TXT_G28B, i18n("Opções")) + 14.0f, Y + 32.0f, 360, 0, 0, 0.66f, ac); }
  if (yC > 0) { char b[12]; float w = ftv_texto(TXT_ILHA_ITEM, i18n("Cenas marcadas"), X + 36, Y + yC, 400, 0, 0, 0.88f, ac);
    snprintf(b, sizeof b, "%d", cenasDoTituloAtual(NULL, 0)); ftv_texto(TXT_G22M, b, X + 50 + w, Y + yC, 80, 0, 0, 0.66f, ac); }
  if (yC > 0 && cenasDoTituloAtual(NULL, 0) == 0) ftv_texto(TXT_G22M, i18n("Nenhuma cena marcada ainda"), X + 214, Y + yC + 78, 480, 0, 0, 0.66f, ac);
  gfx_cor((GfxRect){ X + 36, Y + yF, 688, 1 }, 0, 1, 1, 1, 0.08f * ac);
  for (pass = 0; pass < 2; pass++) for (int i = 0; i < n; i++) {
    int id = c[i].id; float f = opnMola(id)->x, F = anim_clamp(f, 0, 1), a = ac, cy;
    GfxRect r = { X + c[i].r.x, Y + c[i].r.y, c[i].r.w, c[i].r.h };
    char b[96] = "";
    if ((i == sel) != pass) continue;
    if (!opnHabilitado(id)) a *= 0.45f;
    else if (ponteiroNoPlayer() && m->estado == M21_ABERTO) {
      ponteiro_alvo(r.x, r.y, r.w, r.h, opnFocarPt, opnAtivarPt, id, 0);
      if (id == OP_PROPORCAO && i == sel) {
        ponteiro_alvo(r.x + 614, r.y + 8, 38, 52, opnFocarPt, opnAtivarPt, id, -1);
        ponteiro_alvo(r.x + 652, r.y + 8, 44, 52, opnFocarPt, opnAtivarPt, id, 1);
      }
    }
    cy = r.y + r.h * 0.5f;
    ftv_item_ini(r, f);
    if (id == OP_MARCAR || id == OP_CENAS || id >= OPN_CENA) gfx_sem_transformar();   // a foto ja cresce sozinha
    if (id == OPN_SEM) {
      const char *q = juntosui_segurando(); snprintf(b, sizeof b, i18n("Começar sem %s"), q ? q : "");
      ftv_cartao(r, 24, f, 5, a); ftv_icone("pl_play-f", r.x + 22, cy, 28, f, 1, a);
      ftv_texto((float)txt_largura(TXT_V2_LN_B, b) <= r.w - 80 ? TXT_V2_LN_B : TXT_G22M, b, r.x + 64, cy, r.w - 80, 0, f, 1, a);
    } else if (id == OPN_CHAMAR || id == OPN_REAGIR) {
      ftv_cartao(r, 24, f, 5, a);
      ftv_icone(id == OPN_CHAMAR ? "aj_user-plus" : "aj_smile", r.x + 22, cy, 28, f, 1, a);
      ftv_texto(TXT_V2_LN_B, i18n(id == OPN_CHAMAR ? "Chamar alguém" : "Reagir"), r.x + 64, cy, r.w - 80, 0, f, 1, a);
    } else if (id == OP_PROPORCAO) {
      ftv_cartao(r, 24, f, 5, a);
      { GfxRect p = { r.x + 14, r.y + 14, 284, 160 }; float z = aspecto == PLR_ASP_ORIGINAL ? 1.0f : 1.12f; GfxRecorteAnt rec;
        opnFoto(p, 16, cena, 0, 0, a);
        if (z > 1.0f && cena[0]) { GLuint t = tex_obter_larg_qualquer(cena, 480);   // a previa aproxima junto com o modo
          rec = gfx_recorte_dentro(p.x + 6, p.y + 6, p.w - 12, p.h - 12);
          if (t) { gfx_tex_aspect_atual = tex_aspecto(cena); gfx_rect((GfxRect){ p.x - p.w * (z - 1) * 0.5f, p.y - p.h * (z - 1) * 0.5f, p.w * z, p.h * z }, t, GFX_ARTE_M6, 0, 0, 0, 0, 1, 1, 1, a); gfx_tex_aspect_atual = 0; }
          gfx_recorte_voltar(rec); } }
      ftv_texto(TXT_G22M, i18n("Proporção"), r.x + 322, r.y + 35, 280, 0, f, 0.66f, a);
      ftv_texto(TXT_ILHA_TITULO, i18n(player_aspecto_rotulo(aspecto)), r.x + 322, r.y + 76, 360, 0, f, 1, a);
      for (int j = 0, ponto = 0; j < PLR_ASP_N; j++) if (modoDisponivel(j)) {
        float t = ftv_tinta(f) / 255.0f;
        gfx_cor((GfxRect){ r.x + 322 + 15 * ponto++, r.y + 126, 8, 8 }, 0.5f, t, t, t, a * (j == aspecto ? 1.0f : 0.28f));
      }
      if (F > 0.02f) { gfx_icone((GfxRect){ r.x + 622, r.y + 20, 28, 28 }, "pl_chevron-left", ftv_tinta(1) / 255.0f, ftv_tinta(1) / 255.0f, ftv_tinta(1) / 255.0f, a * F); gfx_icone((GfxRect){ r.x + 656, r.y + 20, 28, 28 }, "pl_chevron-right", ftv_tinta(1) / 255.0f, ftv_tinta(1) / 255.0f, ftv_tinta(1) / 255.0f, a * F); }
    } else if (id == OP_COMECAR || id == OP_PERDI) {
      ftv_cartao(r, 24, f, 5, a);
      if (id == OP_COMECAR) { char t[24]; plrui_tempo(t, sizeof t, posSeg); snprintf(b, sizeof b, i18n("Agora %s"), t); }
      else snprintf(b, sizeof b, "%s", i18n("Resumo até aqui"));
      ftv_icone(OP_DEFS[id].icone, r.x + 22, cy, 30, f, 1, a);
      { const char *no = i18n(OP_DEFS[id].rotulo); float max = r.w - 84;   // nome comprido desce um corpo antes de cortar
        ftv_texto((float)txt_largura(TXT_V2_LN_B, no) <= max ? TXT_V2_LN_B : (float)txt_largura(TXT_G23B, no) <= max ? TXT_G23B : TXT_LOG_19B, no, r.x + 72, r.y + 35, max, 0, f, 1, a); }
      ftv_texto(TXT_G20M, b, r.x + 72, r.y + 67, r.w - 90, 0, f, 0.66f, a);
    } else if (id == OP_NESTE) {
      ftv_cartao(r, 24, f, 5, a);
      ftv_icone("pl_users", r.x + 22, cy, 30, f, 1, a);
      ftv_texto(TXT_V2_LN_B, i18n("Neste episódio"), r.x + 72, cy, 320, 0, f, 1, a);
      ftv_icone("pl_chevron-right", r.x + r.w - 46, cy, 24, f, 0.66f, a);
      for (int j = 3; j >= 0; j--) if (ct && j < ct->nElenco && ct->elenco[j].foto[0]) {
        const char *u = ct->elenco[j].foto; GLuint t = tex_obter_larg(u, 64);
        float ax = r.x + r.w - 122 - (46 + 20 * F) * (3 - j);
        if (t) { gfx_tex_aspect_atual = tex_aspecto(u); gfx_rect((GfxRect){ ax, r.y + 14, 60, 60 }, t, GFX_AVATAR, 0, 0, 0, 0, 0, 0, 0, a); gfx_tex_aspect_atual = 0; }
      }
    } else if (id == OP_MARCAR || id == OP_CENAS || id >= OPN_CENA) {
      GfxRect p = { r.x + 6, r.y + 6, 158, 89 }; float b2 = a * (1 - 0.30f * grupo * (1 - F));
      int perto = ct && cenas_tem_perto(ct->imdb, epE > 0 ? epT : 0, epE > 0 ? epE : 0, (int)posSeg);
      opnFoto(p, 16, cena, f, id >= OPN_CENA ? 0.12f : 0.52f, b2);
      if (id >= OPN_CENA) { GLuint t = mtvQuadro(opn.cena[id - OPN_CENA].seg); float s = 1.0f + 0.10f * f;   // o quadro da propria cena, quando ha
        if (t) { gfx_tex_aspect_atual = 16.0f / 9.0f; gfx_rect((GfxRect){ p.x + p.w * .5f * (1 - s), p.y + p.h * (1 - s), p.w * s, p.h * s }, t, GFX_CARD, 0, 0, 0, 16.0f / (p.h * s), 0, 0, 0, b2); gfx_tex_aspect_atual = 0.0f; } }
      if (id == OP_MARCAR) { gfx_icone((GfxRect){ p.x + 59, p.y + 24 - 4 * f, 40, 40 }, perto ? "pl_star-f" : "pl_bookmark", 1, 1, 1, b2); snprintf(b, sizeof b, "%s", i18n(perto ? "Marcada" : "Salvar")); }
      else if (id == OP_CENAS) { char k[12]; snprintf(k, sizeof k, "%d", cenasDoTituloAtual(NULL, 0)); ftv_texto(TXT_ILHA_TITULO, k, p.x + 79, p.y + 44 - 4 * f, 120, 2, 0, 1, b2); snprintf(b, sizeof b, "%s", i18n("Ver tudo")); }
      else marcacena_tempo(opn.cena[id - OPN_CENA].seg, b, sizeof b);
      // Mesmo com a animação reduzida, o rótulo distingue a cena em foco.
      GfxRect legenda = { p.x, r.y + 100, p.w, 40 };
      if (ajustes_player_foco == 2)
        gfx_cor(legenda, .5f, GFX_TOK_RGB(NV_C_GLASS_FG), .20f * F * b2);
      else ftv_linha(legenda, 20, F, b2);
      ftv_texto(TXT_ILHA_ITEM, b, p.x + 79, r.y + 120, p.w - 16, 2, F, 1, b2);
    } else {
      ftv_linha(r, 24, f, a);
      ftv_icone(OP_DEFS[id].icone, r.x + 22, cy, 28, f, 1, a);
      ftv_texto(TXT_V2_LN, r.w > 600 ? i18n(OP_DEFS[id].rotulo) : id == OP_T_FOCO_ ? "Foco" : "Botões", r.x + 72, cy, (id == OP_PLAYINFO || id == OP_CORRIGIR_MARCADOR) ? 520 : r.w > 600 ? 300 : 170, 0, f, 1, a);
      if (id == OP_ESTAT) snprintf(b, sizeof b, "%s", i18n(estatvivo_aberto() || estatvivo_fixado() ? "Ligado" : "Desligado"));
      else if (id == OP_MAIS) snprintf(b, sizeof b, "%s", i18n("Dolby Vision, Atmos, temporizador"));
#ifdef NV_PLAYER_DEBUG
      else if (id == OP_T_FOCO) snprintf(b, sizeof b, "%s", i18n(ajustes_foco_estilo() ? "Discreto" : "Claro"));
      else if (id == OP_T_BOTOES || id == OP_T_VEU) snprintf(b, sizeof b, "%s", osdnTesteValor(id == OP_T_VEU));
#endif
      { int seta = id == OP_PLAYINFO || id == OP_MAIS;
        if (seta) ftv_icone("pl_chevron-right", r.x + r.w - 46, cy, 24, f, 0.66f, a);
        ftv_texto(TXT_G20M, b, r.x + r.w - (seta ? 60 : 22), cy, 330, 1, f, 0.66f, a); }
    }
    ftv_item_fim();
  }
}
