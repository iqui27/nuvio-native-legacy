// CHAMAR, REAGIR E AS TVS DA SALA NA FOLHA NOVA (Fluxo 11, 27/12/2026). Incluido por juntosui.c.
// Os mesmos convites, codigos e reacoes; aqui so o desenho nasce da Ilha.
static struct { FtvMola re[11], cv[FOLHA_AMIGOS + 2]; float rol, vrol, troca; Uint32 t; int vis; } jtv;
static int jtvLigada(void) { return noPlayer() && player_osd_novo() && layout_tv_ativo(); }
static float jtvDt(void) { Uint32 t = SDL_GetTicks(); float d = jtv.t && t - jtv.t < 200 ? (t - jtv.t) / 1000.0f : .016f; jtv.t = t; return d > .05f ? .05f : d; }
static void jtvPtFundo(GfxRect c, PonteiroFn fechar) { ponteiro_camada(); ponteiro_alvo(0, 0, NV_VTELA_W, NV_VTELA_H, NULL, fechar, 0, 0); ponteiro_alvo(c.x, c.y - 64, c.w, c.h + 64, NULL, pontSemAcao, 0, 0); }
static int jtvPt(float a) { return a > .5f && ponteiro_ativo(); }

// --- reagir ---------------------------------------------------------------------------
// Fileiras: 5 desenhos, frases em 2 x 2 e "Ver a sala". linhaReacao/foco seguem os de sempre
// (0: 0..4 desenhos e 5 sala; 1: 0..3 frases).
static const char *jtvReacaoNome(int i) { static const char *const N[5] = { "Risada", "Susto", "Amei", "Palmas", "Hein?" }; return i18n(N[i]); }
static int jtvReacaoTecla(SDL_Keycode k) {
  if (linhaReacao == 0 && foco < 5) {
    if (k == SDLK_LEFT && foco > 0) foco--; else if (k == SDLK_RIGHT && foco < 4) foco++;
    else if (k == SDLK_DOWN) { linhaReacao = 1; foco = foco > 2 ? 1 : 0; }
  } else if (linhaReacao == 1) {
    if (k == SDLK_LEFT && foco % 2) foco--; else if (k == SDLK_RIGHT && !(foco % 2)) foco++;
    else if (k == SDLK_UP) { if (foco > 1) foco -= 2; else { linhaReacao = 0; foco = foco ? 3 : 1; } }
    else if (k == SDLK_DOWN) { if (foco < 2) foco += 2; else { linhaReacao = 0; foco = 5; } }
  } else if (k == SDLK_UP) { linhaReacao = 1; foco = 2; }
  return k == SDLK_LEFT || k == SDLK_RIGHT || k == SDLK_UP || k == SDLK_DOWN;
}
static void corpoReagirTv(GfxRect c, float a, void *u) {
  float X = c.x + c.w - 760, y = c.y + 12, dt = jtvDt(); int pt = camada == CAMADA_REACOES && jtvPt(a);
  (void)u;
  if (pt) jtvPtFundo(c, pontFecharReacoes);
  for (int pass = 0; pass < 2; pass++) for (int i = 0; i < 10; i++) {
    int lin = i < 5 || i == 9 ? 0 : 1, col = i < 5 ? i : i == 9 ? 5 : i - 5, on = linhaReacao == lin && foco == col; float f, F;
    GfxRect r = i < 5 ? (GfxRect){ X + 28 + i * 143.25f, y, 131, 132 } : i < 9 ? (GfxRect){ X + 28 + (col % 2) * 358, y + 144 + (col / 2) * 76, 346, 64 } : (GfxRect){ X + 28, y + 308, 704, 64 };
    if (on != pass) continue;
    ftv_foco(&jtv.re[i], on, dt); f = jtv.re[i].x; F = anim_clamp(f, 0, 1);
    if (pt) pontAlvo(r, pontFocarReacao, pontAtivarReacao, lin, col);
    ftv_item_ini(r, f);
    if (i < 5) {   // o desenho cresce e mexe um pouco com o foco: cada um do seu jeito
      char ic[40]; float s = 56 * (1 + .16f * f), t = SDL_GetTicks() / 1000.0f, dy = ajustes_animacoes_reduzidas_usuario() ? 0 : F * (i == 0 ? 3 * sinf(t * 9) : i == 2 ? 2.5f * sinf(t * 5) : i == 3 ? 3 * fabsf(sinf(t * 7)) * -1 : 0), dx = ajustes_animacoes_reduzidas_usuario() ? 0 : F * (i == 1 ? 1.6f * sinf(t * 34) : i == 4 ? 3 * sinf(t * 4) : 0);
      ftv_cartao(r, 24, f, 5, a); iconeReacao(ic, sizeof ic, REACOES[i]);
      ftv_icone(ic, r.x + 65.5f - s * .5f + dx, r.y + 48 + dy, s, f, 1, a);
      ftv_texto(TXT_G22M, jtvReacaoNome(i), r.x + 65.5f, r.y + 104, 122, 2, f, 1, a);
    } else if (i < 9) { ftv_cartao(r, 24, f, 5, a); ftv_texto(TXT_V2_LN_B, frase(FRASES[col]), r.x + 173, r.y + 32, 320, 2, f, 1, a); }
    else { const JsMotor *m = juntos_motor(); char b[16] = ""; if (m) snprintf(b, sizeof b, "%d", m->sala.n); ftv_linha(r, 24, f, a); ftv_icone("pl_users", r.x + 22, r.y + 32, 28, f, 1, a); ftv_texto(TXT_V2_LN, i18n("Assistir Juntos"), r.x + 72, r.y + 32, 420, 0, f, 1, a); ftv_icone("pl_chevron-right", r.x + 658, r.y + 32, 24, f, .66f, a); ftv_texto(TXT_G22M, b, r.x + 644, r.y + 32, 80, 1, f, .66f, a); }
    ftv_item_fim();
  }
  gfx_cor((GfxRect){ X + 36, y + 302, 688, 1 }, 0, 1, 1, 1, .08f * a);
}

// --- chamar alguem ----------------------------------------------------------------------
static float jtvConvTopo(int modo) { return 200.0f + (modo == 1 ? 64 : 0) + (convItemValido(-1, modo) ? 64 : 0) + 56.0f; }
static float jtvConvJan(int modo) { float h = (nAmigos > 0 ? nAmigos : 1) * 80.0f, max = 860 - jtvConvTopo(modo); return h < max ? h : floorf(max / 80) * 80; }
static void jtvLinhaAcao(GfxRect r, int id, const char *ic, const char *nome, float dt, int pt, float a) {
  FtvMola *m = &jtv.cv[id + 2]; ftv_foco(m, focoConv == id, dt);
  if (pt) pontAlvo(r, pontFocarConvite, pontAtivarConvite, id, 0);
  ftv_item_ini(r, m->x); ftv_linha(r, 24, m->x, a); ftv_icone(ic, r.x + 22, r.y + 32, 28, m->x, 1, a); ftv_texto(TXT_V2_LN, nome, r.x + 72, r.y + 32, 590, 0, m->x, 1, a); ftv_item_fim();
}
static void corpoChamarTv(GfxRect c, float a, void *u) {
  const JsMotor *m = juntos_motor(); int modo = convModoAtual(), pt = camada == CAMADA_SALA && mostrarQr && jtvPt(a); float X = c.x + c.w - 760, y = c.y + 12, dt = jtvDt(), jan = jtvConvJan(modo), alvo; char b[160], cod[32];
  (void)u;
  if (pt) jtvPtFundo(c, pontFecharConvite);
  if (juntos_codigo()[0]) snprintf(cod, sizeof cod, "%.3s-%s", juntos_codigo(), juntos_codigo() + 3); else snprintf(cod, sizeof cod, "%s", i18n("Preparando…"));
  { GfxRect r = { X + 28, y, 704, 188 }, q = { r.x + 14, r.y + 14, 160, 160 }; float x = r.x + 198; const char *cel = nomeCelularAtual();
    ftv_cartao(r, 24, 0, 0, a);
    if (modo == 2) { gfx_cor(q, .1f, 1, 1, 1, .08f * a); ftv_icone("aj_smartphone", q.x + 50, q.y + 80, 60, 0, 1, a); }
    else { GLuint t = qrTextura(juntos_url_celular(), modo == 1); corTok(q, .1f, NV_C_QR_PAPER, a);
      if (t) gfx_rect((GfxRect){ q.x + 12, q.y + 12, 136, 136 }, t, GFX_SNAP, 0, 0, 0, 0, 1, 1, 1, a);
      else for (int j = 0; j < 3; j++) gfx_cor((GfxRect){ q.x + 54 + j * 20, q.y + 74, 12, 12 }, .5f, 0, 0, 0, a * (.25f + .5f * fmaxf(0, sinf(SDL_GetTicks() / 260.0f - j * .8f)))); }
    ftv_texto(TXT_G22M, i18n("Código da sala"), x, r.y + 40, 480, 0, 0, .66f, a);
    ftv_texto(TXT_PAPEL_DISPLAY, cod, x, r.y + 86, 480, 0, 0, 1, a);
    if (modo == 2) { if (cel) snprintf(b, sizeof b, i18n("Enviado para o celular de %s"), cel); else snprintf(b, sizeof b, "%s", i18n("Pelo celular")); }
    else snprintf(b, sizeof b, "%s", i18n(modo == 1 ? "O QR venceu. O código continua valendo." : juntos_url_celular()[0] ? "O QR vale 10 minutos" : "Preparando…"));
    ftv_texto(TXT_G22M, b, x, r.y + 136, 480, 0, 0, .74f, a); }
  y += 200;
  if (modo == 1) { jtvLinhaAcao((GfxRect){ X + 28, y, 704, 64 }, -2, "aj_refresh-cw", i18n("Gerar outro"), dt, pt, a); y += 64; }
  if (convItemValido(-1, modo)) {
    if (modo == 2) snprintf(b, sizeof b, "%s", i18n("Usar QR")); else snprintf(b, sizeof b, i18n("Enviar para o celular de %s"), nomeCelularAtual() ? nomeCelularAtual() : "");
    jtvLinhaAcao((GfxRect){ X + 28, y, 704, 64 }, -1, modo == 2 ? "aj_qr-code" : "aj_smartphone", b, dt, pt, a); y += 64; }
  ftv_texto(TXT_G23B, i18n("Amigos"), X + 50, y + 30, 400, 0, 0, 1, a); y += 56;
  if (!nAmigos) { ftv_texto(TXT_G22M, i18n("Nenhum amigo na lista ainda."), X + 50, y + 20, 640, 0, 0, .74f, a); return; }
  alvo = jtv.rol; if (focoConv >= 0) { if ((focoConv - 1) * 80.0f < alvo) alvo = (focoConv - 1) * 80.0f; if ((focoConv + 2) * 80.0f > alvo + jan) alvo = (focoConv + 2) * 80.0f - jan; }
  if (alvo > nAmigos * 80.0f - jan) alvo = nAmigos * 80.0f - jan;
  if (alvo < 0) alvo = 0;
  anim_mola_exata(&jtv.rol, &jtv.vrol, alvo, dt, 11.5f, 1.0f);
  { GfxRecorteAnt rec = gfx_recorte_dentro(c.x, y - 6, c.w, jan + 12);
    for (int pass = 0; pass < 2; pass++) for (int i = 0; i < nAmigos; i++) {
      GfxRect r = { X + 28, y + i * 80.0f - jtv.rol, 704, 76 }; float f, x; int dentro = 0, s; const SvAmigo *sv; const char *st = "";
      if ((i == focoConv) != pass) continue;
      ftv_foco(&jtv.cv[i + 2], i == focoConv, dt); f = jtv.cv[i + 2].x;
      if (r.y + r.h < y - 8 || r.y > y + jan + 8) continue;
      for (int j = 0; m && j < m->sala.n; j++) dentro |= !strcmp(m->sala.m[j].id, amigoId[i]);
      s = socialvis_amigo_indice(amigoId[i]); sv = s >= 0 ? socialvis_amigo(s) : NULL;
      if (dentro) st = i18n("Na sala"); else if (marcado[i]) st = i18n("Convite enviado"); else if (sv && sv->agora && sv->nTit > 0) { snprintf(b, sizeof b, "%s \xc2\xb7 %s", i18n("Assistindo"), sv->tit[0].titulo); st = b; }
      if (pt) pontAlvoFaixa(r, y, y + jan, pontFocarConvite, pontAtivarConvite, i, 0);
      ftv_item_ini(r, f); ftv_linha(r, 24, f, a);
      rec_avatar((GfxRect){ r.x + 16, r.y + 14, 48, 48 }, amigoAv[i], amigoNome[i], amigoId[i], a);
      x = r.x + 84; ftv_texto(TXT_V2_LN_B, amigoNome[i], x, r.y + (st[0] ? 26 : 38), 540, 0, f, 1, a); ftv_texto(TXT_G20M, st, x, r.y + 54, 540, 0, f, .66f, a);
      ftv_icone(dentro || marcado[i] ? "pl_check" : "aj_user-plus", r.x + 658, r.y + 38, 24, f, .74f, a);
      ftv_item_fim();
    }
    gfx_recorte_voltar(rec); }
}
static void jtvPedir(void) {
  PlrIlhaPedido p; int modo = convModoAtual(), v = camada == CAMADA_REACOES ? 1 : camada == CAMADA_SALA && mostrarQr && conviteSobrePlayer ? 2 : 0;
  if (v != jtv.vis) { jtv.vis = v; memset(jtv.re, 0, sizeof jtv.re); memset(jtv.cv, 0, sizeof jtv.cv); jtv.rol = jtv.vrol = 0; }
  if (!v) return;
  memset(&p, 0, sizeof p); p.cabFontes = 1; p.semFim = 1; p.aberta = 1; p.video = 1; p.w = 760;
  p.direita = i18n(v == 1 ? "Reagir" : "Chamar alguém"); p.h = v == 1 ? 12 + 308 + 64 + 24 : 12 + jtvConvTopo(modo) + jtvConvJan(modo) + 20; p.corpo = v == 1 ? corpoReagirTv : corpoChamarTv;
  plrilha_pedir(&p);
}

// --- as TVs da sala, no pe de Fontes: um rosto por TV, lado a lado -------------------------
static const char *jtvEstado(int i, const JsMembro *p, char *b, size_t n) {
  if (!p->on || !strcmp(p->st, "ausente")) return i18n("Ausente");
  if (membroSemFonte(i, p)) return i18n("Sem fonte");
  if (!strcmp(p->st, "procurando")) return i18n("Procurando fonte");
  if (!strcmp(p->st, "entrando")) return i18n("Carregando");
  if (!strcmp(p->st, "tocando")) return i18n("Assistindo");
  if (!strcmp(p->st, "pausado")) return i18n("Pausado");
  if (membroPronto(p)) { if (p->altura > 0) { snprintf(b, n, "%s \xc2\xb7 %dp", i18n("Pronto"), p->altura); return b; } return i18n("Pronto"); }
  if (p->pct > 0) { snprintf(b, n, "%s %d%%", i18n("Carregando"), p->pct); return b; }
  return i18n("Carregando");
}
static void jtvSala(float x, float y, float w, float a) {
  const JsMotor *m = juntos_motor(); int n = salaFolhaN(); float cw;
  if (!m || !n) return;
  ftv_cartao((GfxRect){ x, y, w, 120 }, 24, 0, 0, a); cw = w / n;
  for (int i = 0; i < n; i++) {
    const JsMembro *p = &m->sala.m[i]; const char *url = NULL, *quem = NULL; char b[64]; float cx = x + cw * (i + .5f), z = p->on ? a : a * .5f; int sem = membroSemFonte(i, p), pr = !sem && membroPronto(p);
    rostoMembro(p, &url, &quem);
    rec_avatar((GfxRect){ cx - 20, y + 12, 40, 40 }, url ? url : "", quem ? quem : "", p->id, z);
    gfx_cor((GfxRect){ cx + 7, y + 37, 18, 18 }, .5f, .10f, .105f, .12f, a);
    if (!p->on) gfx_cor((GfxRect){ cx + 10, y + 40, 12, 12 }, .5f, 1, 1, 1, .34f * a); else corTok((GfxRect){ cx + 10, y + 40, 12, 12 }, .5f, sem ? NV_C_AMBER : pr || !strcmp(p->st, "pausado") ? NV_C_PRESSURE_OK : NV_C_GLASS_FG_66, a * (sem || pr || ajustes_animacoes_reduzidas_usuario() ? 1 : .6f + .4f * sinf(SDL_GetTicks() / 300.0f + i)));
    ftv_texto(TXT_G22M, !strcmp(p->id, m->eu) ? i18n("Você") : quem ? quem : "", cx, y + 74, cw - 16, 2, 0, 1, z);
    ftv_texto(TXT_G18M, jtvEstado(i, p, b, sizeof b), cx, y + 100, cw - 12, 2, 0, .66f, a);
  }
}
// Quem esta segurando a sala agora (para "Comecar sem ..."). NULL = ninguem.
const char *juntosui_segurando(void) {
  static char nome[JSP_NOME]; const JsMotor *m = juntos_motor(); const JsMembro *p;
  if (!juntos_no_player() || !m || m->sala.rel.estado != JSE_ESPERANDO || m->sala.nEsperando < 1) return NULL;
  p = jsm_membro(m, m->sala.esperando[0]); snprintf(nome, sizeof nome, "%s", p && p->nome[0] ? p->nome : "?");
  return nome;
}
