// AS FOLHAS QUE SAEM DE FONTES NA TV (Fluxo 11, 27/12/2026). Incluido por streams.c: opcoes da
// fonte (segurar OK), arquivos e copias, detalhes e fontes ocultas. Nenhuma abre janela por cima:
// a propria Ilha troca o conteudo, o titulo e a altura. As acoes sao as de sempre.
enum { SUB_NADA = 0, SUB_MENU, SUB_PARTES, SUB_DET, SUB_OCULTAS };
static struct { int vis, foco; float troca, alt; Uint32 t; FtvMola m[64], chave[24]; int quais; } sub;
static int fonTvSub(void) { return !fonTv() ? SUB_NADA : detAberto ? (detTemFonte ? SUB_DET : SUB_OCULTAS) : ptAberto ? SUB_PARTES : fmAberto ? SUB_MENU : SUB_NADA; }

// --- fontes ocultas -----------------------------------------------------------------
// Uma linha por motivo: o que esta TV nao toca, os filtros rapidos e as regras de Ajustes.
typedef struct { int tipo, arg, on, n; const char *ic; char nome[96]; } OcLinha;   // tipo: 0 regra da TV, 1 filtro rapido, 2 acao de detAcoes
static int fonTvOcConta(int regra) { int k = 0; for (int i = 0; i < n; i++) k += incompatRegra(&lista[i]) == regra; return k; }
static int fonTvOcLinhas(OcLinha *l) {
  static const char *const NM[4] = { 0, "Dolby Vision incompatível", "Áudio incompatível", "Vídeo incompatível" }, *const IC[4] = { 0, "aj_tv", "pl_audio-lines", "aj_film" };
  int k = 0;
  for (int r = 1; r <= 3; r++) { int c = fonTvOcConta(r); if (!c || incompatContar() >= n) continue; l[k] = (OcLinha){ 0, r, !incompatRevelada && !(incompatLiberadas >> r & 1), c, IC[r], "" }; snprintf(l[k++].nome, 96, "%s", i18n(NM[r])); }
  for (int b = 0; b < 3; b++) { static const int BT[3] = { BT_SO_MP4, BT_CACHE, BT_DUB }; int tem = 0; for (int j = 0; j < nBotoes(); j++) tem |= botaoDe(j) == BT[b]; if (!tem) continue;
    l[k] = (OcLinha){ 1, b, botaoLigado(BT[b]), -1, iconeFiltro(BT[b]), "" }; snprintf(l[k++].nome, 96, "%s", b == 2 ? rotuloBotao(BT_DUB) : i18n(rotuloBotao(BT[b]))); }
  for (int j = 0; j < detNAcoes && k < 20; j++) if (detAcoes[j].tipo != DET_ACT_CHIP && detAcoes[j].tipo != DET_ACT_INCOMPAT && detAcoes[j].tipo != DET_ACT_FECHAR) { l[k] = (OcLinha){ 2, j, 1, -1, detAcoes[j].tipo == DET_ACT_QUARENTENA ? "aj_shield" : "aj_sliders-horizontal", "" }; snprintf(l[k++].nome, 96, "%s", detAcoes[j].rot); }
  return k;
}
// Quantas a lista deixou de mostrar agora, por qualquer motivo. Refaz so quando algo muda.
static int fonTvOcultasN(void) {
  static int chave[8], vale, k; static Uint32 em; int c[8] = { n, soMp4 | soCache << 1 | soDub << 2, incompatRevelada | incompatLiberadas << 1, (int)atomic_load(&folhaRevisao), ajustes_fonte_ocultar(0) | ajustes_fonte_ocultar(1) << 1 | ajustes_fonte_ocultar(2) << 2, folhaFiltrosCfgOcultos, folhaFarolOcultos, 0 };
  if (canalFolha) return 0;
  if (vale && !memcmp(c, chave, sizeof c) && SDL_GetTicks() - em < 1500u) return k;
  k = 0; for (int i = 0; i < n; i++) k += !passaChips(i);
  memcpy(chave, c, sizeof c); vale = 1; em = SDL_GetTicks();
  return k;
}
static int fonTvTemOculta(void) { return fonTvOcultasN() > 0 || (!canalFolha && incompatContar() > 0 && incompatContar() < n && (incompatRevelada || incompatLiberadas)); }
static void fonTvOcultasAbrir(void) { int g = grupo; grupo = 2; detalheAbrirTransparencia(); grupo = g; sub.foco = 0; subVolta = 0; }
static void fonTvOcAlternar(const OcLinha *l) {
  if (l->tipo == 2) { detAcaoExecutar(l->arg); return; }
  if (l->tipo == 1) { if (l->arg == 0) soMp4 = !soMp4; else if (l->arg == 1) soCache = !soCache; else soDub = !soDub; }
  else { if (incompatRevelada) { incompatRevelada = 0; incompatLiberadas = 0xE; } incompatLiberadas ^= 1 << l->arg; }
  rolagem = 0; velRol = 0;
  atomic_fetch_add(&folhaRevisao, 1); scanInvalidar();
}
// A lista vazia por causa dos filtros: um botao que devolve tudo.
static void fonTvMostrarTodas(float lx, float rw, int ptr, float a) {
  static FtvMola m; static Uint32 t0; Uint32 t = SDL_GetTicks(); int on = grupo == 2, k = fonTvOcultasN(); char b[96]; float w; GfxRect r;
  if (addons_estado() == ADD_BUSCANDO || k <= 0 || !(fraseVazioChips() || folhaBloqueada)) return;
  if (grupo == 1) { grupo = 2; on = 1; }   // sem linhas, o foco vai para a saida
  ftv_foco(&m, on, t - t0 < 200 ? fminf(.05f, (t - t0) / 1000.0f) : .016f); t0 = t;
  snprintf(b, sizeof b, i18n("Mostrar todas (%d)"), k); w = txt_largura(TXT_V2_LN_B, b) + 56;
  r = (GfxRect){ lx + (rw - w) * .5f, FOLHA_TOPO + 232, w, 64 };
  if (ptr) ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroFolhaDica, ponteiroFolhaDicaClick, 0, 0);
  ftv_item_ini(r, m.x); ftv_cartao(r, 32, m.x, 4, a); ftv_texto(TXT_V2_LN_B, b, r.x + w * .5f, r.y + 32, w, 2, m.x, 1, a); ftv_item_fim();
}
// "6 ocultas" no rodape: recebe foco e abre a folha de cima. Devolve a largura que ocupa.
static float fonTvPilula(float lx, float rw, float yc, int ptr, float a) {
  static FtvMola m; static Uint32 t0; Uint32 t = SDL_GetTicks(); int k = fonTvOcultasN(), tv; char b[96]; float w; GfxRect r;
  if (!fonTvTemOculta() || !nOrdem) { if (grupo == 2 && nOrdem) grupo = 1; return 0; }
  tv = k == incompatContar();
  if (!k) snprintf(b, sizeof b, "%s", i18n("Fontes ocultas")); else if (tv) snprintf(b, sizeof b, i18n(k == 1 ? "%d oculta para esta TV" : "%d ocultas para esta TV"), k); else snprintf(b, sizeof b, i18n(k == 1 ? "Filtros ocultaram %d fonte" : "Filtros ocultaram %d fontes"), k);
  ftv_foco(&m, grupo == 2, t - t0 < 200 ? fminf(.05f, (t - t0) / 1000.0f) : .016f); t0 = t;
  w = fminf((float)txt_largura(TXT_G20M, b), 340) + 62; r = (GfxRect){ lx + rw - w, yc - 22, w, 44 };
  if (ptr) ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroFolhaDica, ponteiroFolhaDicaClick, 0, 0);
  ftv_item_ini(r, m.x);
  if (ajustes_player_foco == 2 && grupo != 2) gfx_opacidade_grupo /= .52f;
  ftv_cartao(r, 22, m.x, 3, a); ftv_icone("aj_eye-off", r.x + 16, yc, 22, m.x, .74f, a); ftv_texto(TXT_G20M, b, r.x + 46, yc, 342, 0, m.x, .74f, a);
  ftv_item_fim();
  return w + 16;
}
// O nome do filtro em foco, ao lado dos discos.
static void fonTvFiltroNome(float x, float dir, float yc, float a) {
  static float v; static char nome[96], est[32]; static Uint32 t0; Uint32 t = SDL_GetTicks(); int b = grupo == -1 ? botaoDe(foco) : -1, on = b >= 0 && b != BT_FECHAR; float dt = t - t0 < 200 ? (t - t0) / 1000.0f : .016f, w; t0 = t;
  if (on) { const char *r = rotuloBotao(b); snprintf(nome, sizeof nome, "%s", b == BT_DUB ? r : i18n(r ? r : "")); est[0] = 0; if (b == BT_SO_MP4 || b == BT_CACHE || b == BT_DUB) snprintf(est, sizeof est, "%s", i18n(botaoLigado(b) ? "Ligado" : "Desligado")); }
  v = ajustes_animacoes_reduzidas() ? (float)on : anim_mola(v, on ? 1.0f : 0.0f, dt > .05f ? .05f : dt, 18.0f);
  if (v < .02f) return;
  w = ftv_texto(TXT_G23B, nome, x - 8 * (1 - v), yc, dir - x - 110, 0, 0, 1, a * v);
  ftv_texto(TXT_G22M, est, x + w + 14 - 8 * (1 - v), yc, 110, 0, 0, .66f, a * v);
}

// Uma fileira por vez: add-ons, filtros, lista, ocultas. Descer da lista nunca troca de add-on.
static int fonTvBotaoLembrado;
static void fonTvVertical(int baixo) {
  if (grupo == -1) fonTvBotaoLembrado = foco;
  if (baixo) {
    if (grupo == 0) { grupo = -1; foco = fonTvBotaoLembrado < nBotoes() ? fonTvBotaoLembrado : 0; }
    else if (grupo == -1) { if (nOrdem > 0) { grupo = 1; foco = 0; } else if (fonTvOcultasN() > 0) grupo = 2; }
    else if (grupo == 1) { if (foco < nOrdem - 1) foco++; else if (fonTvTemOculta() && filtro != -1) grupo = 2; }
  } else {
    if (grupo == 2 && nOrdem > 0) { grupo = 1; foco = nOrdem - 1; }
    else if (grupo == 1 && foco > 0) foco--;
    else if (grupo == 1 || grupo == 2) { grupo = -1; foco = fonTvBotaoLembrado < nBotoes() ? fonTvBotaoLembrado : 0; }
    else if (grupo == -1) { grupo = 0; foco = 0; }
  }
}

// --- medida e pedido ----------------------------------------------------------------
static float fonTvSubAltura(int s) {
  OcLinha oc[24];
  if (s == SUB_MENU) { int k = fmLinhas(); return 12 + 64.0f * (k < 12 ? k : 12) + 24; }
  if (s == SUB_OCULTAS) return 12 + 64.0f * fonTvOcLinhas(oc) + 60;
  if (s == SUB_PARTES) return ptMensagem() ? 250.0f : (!ptCopiasVisiveis() && ptNAbas >= 2 ? 84.0f : 12.0f) + ptJanela() + 24;
  return anim_clamp(sub.alt > 0 ? sub.alt + 40 : 700, 240, folhaIlhaH());
}
static const char *fonTvSubTitulo(int s) {
  static char b[256];
  if (s == SUB_MENU) return i18n(fmModoFaixas ? "Áudio" : "Esta fonte");
  if (s == SUB_OCULTAS) return i18n("Fontes ocultas");
  if (s == SUB_DET) return i18n("Por que esta fonte?");
  snprintf(b, sizeof b, "%s%s%s", i18n(ptCopiasVisiveis() || subDireto ? "Escolha uma cópia" : "Arquivos desta fonte"), ptProv[0] ? "  \xc2\xb7  " : "", ptProv);
  return b;
}
static void fonTvSubCorpo(GfxRect c, float a, void *u);
static void fonTvSubPedido(PlrIlhaPedido *p) {
  int s = fonTvSub();
  if (s != sub.vis) { sub.vis = s; sub.troca = 0; memset(sub.m, 0, sizeof sub.m); memset(sub.chave, 0, sizeof sub.chave); sub.quais = 0; if (s == SUB_DET) sub.alt = 0; }
  if (!s) return;
  p->h = fonTvSubAltura(s); p->direita = fonTvSubTitulo(s); p->corpo = fonTvSubCorpo;
}

// --- teclas -------------------------------------------------------------------------
static int fonTvSubEvento(const SDL_Event *e) {
  int s = fonTvSub(), volta; SDL_Keycode k = e->key.keysym.sym;
  if (!s) return 0;
  volta = e->type == SDL_KEYDOWN && (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE || k == SDLK_DELETE);
  if (s == SUB_OCULTAS) {
    OcLinha l[24]; int q = fonTvOcLinhas(l);
    if (e->type != SDL_KEYDOWN) return 1;
    if (volta) { if (!e->key.repeat) { detAberto = 0; if (!fonTvTemOculta()) { grupo = 1; foco = 0; } } return 1; }
    if (k == SDLK_UP && sub.foco > 0) sub.foco--;
    else if (k == SDLK_DOWN && sub.foco < q - 1) sub.foco++;
    else if ((k == SDLK_RETURN || k == SDLK_KP_ENTER) && !e->key.repeat && sub.foco < q) fonTvOcAlternar(&l[sub.foco]);
    return 1;
  }
  if (s == SUB_PARTES && volta && subDireto) { ptSemCopias = ptCopias = 0; ptAberto = 0; ptAirOcupado = 0; ptAirMsg[0] = 0; partes_cancelar(); }
  else if (s == SUB_DET) detalheEvento(e);
  else if (s == SUB_PARTES) partesEvento(e);
  else fonteMenuEvento(e);
  if (aberta && volta && subVolta && s != SUB_MENU && !fonTvSub() && subVoltaFonte >= 0 && subVoltaFonte < n) { fonteMenuAbrir(subVoltaFonte); fmFoco = subVoltaFoco < fmN ? subVoltaFoco : 0; subVolta = 0; }
  return 1;
}
static void fonTvOcPt(int i, int b) { (void)b; sub.foco = i; }
static void fonTvOcPtOk(int i, int b) { OcLinha l[24]; int q = fonTvOcLinhas(l); (void)b; if (i < q) { sub.foco = i; fonTvOcAlternar(&l[i]); } }
static void fonTvSubFora(int a, int b) { (void)a; (void)b; if (ptAberto) partes_cancelar(); detAberto = ptAberto = fmAberto = 0; subVolta = 0; }

// --- desenho ------------------------------------------------------------------------
static float fonTvSubMola(int i, int on, float dt) { FtvMola *m = &sub.m[i & 63]; ftv_foco(m, on, dt); return m->x; }
static void fonTvSubLinha(GfxRect r, const char *ic, const char *nome, const char *val, int seta, float f, float a) {
  float cy = r.y + r.h * .5f, dir = r.x + r.w - (seta ? 60 : 22);
  ftv_item_ini(r, f); ftv_linha(r, 24, f, a);
  ftv_icone(ic, r.x + 22, cy, 28, f, 1, a);
  if (seta) ftv_icone("pl_chevron-right", r.x + r.w - 46, cy, 24, f, .66f, a);
  { float w = val && val[0] ? ftv_texto(TXT_G20M, val, dir, cy, 280, 1, f, .66f, a) + 20 : 0; ftv_texto(TXT_V2_LN, nome, r.x + 72, cy, dir - r.x - 72 - w, 0, f, 1, a); }
  ftv_item_fim();
}
static void fonTvSubMenu(float X, float y, float dt, int pt, float a) {
  int q = fmLinhas(), ini = fmFoco > 10 ? fmFoco - 10 : 0; fmPrimeiro = ini;
  for (int pass = 0; pass < 2; pass++) for (int j = ini; j < q && j < ini + 12; j++) {
    const char *ic = "", *nm; GfxRect r = { X + 28, y + 64.0f * (j - ini), 704, 64 }; int ac = !fmModoFaixas && j < fmN ? fmAcoes[j] : -1; const char *val = "";
    if ((j == fmFoco) != pass) continue;
    nm = fonteMenuRotulo(j, &ic);
    if (ac == FM_AUDIOEXT && !fmMarcada) val = i18n("Mantém esta imagem");
    if (pt) ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroFonteMenuFoco, ponteiroFonteMenuEscolher, j - ini, 0);
    fonTvSubLinha(r, ic, nm, val, ac == FM_ARQUIVOS || ac == FM_COPIAS || ac == FM_PORQUE || ac == FM_FAIXAS, fonTvSubMola(j, j == fmFoco, dt), a);
  }
}
static void fonTvSubOcultas(GfxRect c, float X, float dt, int pt, float a) {
  OcLinha l[24]; int q = fonTvOcLinhas(l); float y = c.y + 12;
  if (sub.foco >= q) sub.foco = q > 0 ? q - 1 : 0;
  for (int pass = 0; pass < 2; pass++) for (int j = 0; j < q; j++) {
    GfxRect r = { X + 28, y + 64.0f * j, 704, 64 }; float f, cy = r.y + 32; char b[64] = "";
    if ((j == sub.foco) != pass) continue;
    f = fonTvSubMola(j, j == sub.foco, dt);
    if (!(sub.quais >> j & 1)) { sub.chave[j].x = (float)l[j].on; sub.quais |= 1 << j; }
    anim_mola_exata(&sub.chave[j].x, &sub.chave[j].v, (float)l[j].on, dt, 20.0f, .8f);
    if (pt) ponteiro_alvo(r.x, r.y, r.w, r.h, fonTvOcPt, fonTvOcPtOk, j, 0);
    if (l[j].n > 0) snprintf(b, sizeof b, i18n(l[j].n == 1 ? "%d fonte" : "%d fontes"), l[j].n);
    ftv_item_ini(r, f); ftv_linha(r, 24, f, a);
    ftv_icone(l[j].ic, r.x + 22, cy, 28, f, 1, a);
    ftv_texto(TXT_V2_LN, l[j].nome, r.x + 72, cy, b[0] ? 380 : 520, 0, f, 1, a);
    ftv_texto(TXT_G20M, b, r.x + r.w - 98, cy, 140, 1, f, .66f, a);
    ftv_chave(r.x + r.w - 80, cy, sub.chave[j].x, f, a);
    ftv_item_fim();
  }
  ftv_texto(TXT_G20M, i18n("Desligue um para ver o que ele esconde."), X + 36, y + 64.0f * q + 28, 688, 0, 0, .66f, a);
}
// O nome do episodio, quando o arquivo diz qual e; senao o do proprio arquivo.
static const char *fonTvArqNome(const ParteArq *f) {
  int it = player_aberto() ? player_indice() : itemFolha, k = it >= 0 ? cat_n_episodios(it) : 0, irmaos = 0;
  if (f->episodio <= 0) return f->nome;
  for (int i = 0; i < ptL.n; i++) irmaos += ptL.arq[i].episodio == f->episodio && ptL.arq[i].temporada == f->temporada && ptL.arq[i].tipo == f->tipo;
  if (irmaos > 1) return f->nome;
  for (int i = 0; i < k; i++) { const CatEp *e = cat_episodio(it, i); if (e && e->episodio == f->episodio && (e->temporada == f->temporada || f->temporada <= 0) && e->nome[0]) return e->nome; }
  return f->nome;
}
static void fonTvSubPartes(GfxRect c, float X, float dt, int pt, Uint32 agora, float a) {
  const char *msg = ptMensagem(); int copias = ptCopiasVisiveis(); float y = c.y + 12, jan, rol = ptRol; GfxRecorteAnt rec;
  if (msg) {
    int busca = ptL.estado == PARTES_BUSCANDO || ptL.estado == PARTES_ADICIONANDO; float h, g = gfx_opacidade_grupo, tw = 560;
    if (busca && !ptSemCopias) for (int j = 0; j < 3; j++) { float b = ajustes_animacoes_reduzidas() ? .7f : .35f + .65f * fmaxf(0, sinf(agora / 260.0f - j * .8f)); gfx_cor((GfxRect){ X + 354 + j * 20, c.y + 74, 12, 12 }, .5f, 1, 1, 1, a * b); }
    else ftv_icone("aj_folders", X + 358, c.y + 78, 44, 0, .74f, a);
    gfx_opacidade_grupo = 0; h = txt_bloco(TXT_AJ_ITEM, msg, 0, 0, 0, 0, 0, tw, 34, 1, 3); gfx_opacidade_grupo = g;
    if (h < 40) ftv_texto(TXT_AJ_ITEM, i18n(msg), X + 380, c.y + 146, tw, 2, 0, .92f, a); else txt_bloco(TXT_AJ_ITEM, msg, 232, 231, 228, X + 100, c.y + 122, tw, 34, a, 3);
    return;
  }
  if (!copias && ptNAbas >= 2) {
    static FtvMola ma; const char *rot[3]; char b[3][64]; int dois = 0;
    for (const char *q = alvoPedido; *q; q++) dois += *q == ':';
    for (int t = 0; t < ptNAbas; t++) { int k = 0, tp = ptAbaTipos[t]; for (int i = 0; i < ptL.n; i++) k += ptL.arq[i].tipo == tp;
      snprintf(b[t], sizeof b[t], "%s  %d", i18n(tp == PARTE_EP ? (dois >= 2 ? "Episódios" : "Partes") : tp == PARTE_ESPECIAL ? "Especiais" : "Extras"), k); rot[t] = b[t]; }
    ftv_abas((GfxRect){ X + 28, y, 704, 60 }, rot, ptNAbas, ptAba, &ma, 0, dt, a);
    y += 72;
  }
  jan = ptJanela(); rec = gfx_recorte_dentro(c.x, y - 6, c.w, jan + 12);
  for (int pass = 0; pass < 2; pass++) for (int j = 0; j < ptNLinhas; j++) {
    const PtLinha *ln = &ptLinhas[j]; float ry = y + ln->y - rol, f, cy; GfxRect r = { X + 28, ry, 704, ln->h - (ln->tipo == PR_COPIA ? 4 : ln->tipo == PR_ARQ ? 2 : 0) }; char gb[24] = "", b[400] = ""; int s = j == ptFoco;
    if (s != pass || ry + ln->h < y - 8 || ry > y + jan + 8) continue;
    f = fonTvSubMola(j, s, dt); cy = r.y + r.h * .5f;
    if (ln->tipo == PR_TEMPORADA) { if (ln->idx > 0) snprintf(b, sizeof b, i18n("Temporada %d"), ln->idx); else snprintf(b, sizeof b, "%s", i18n("Episódios")); ftv_texto(TXT_V2_LN_B, b, r.x + 22, ry + 26, 400, 0, 0, 1, a); continue; }
    if (pt) ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, y, y + jan, ponteiroPartesLinha, NULL, j, 0);
    if (ln->tipo == PR_ESCOLHER) { if (ptL.nCopias > 0) snprintf(b, sizeof b, "%d", ptL.nCopias); gfx_cor((GfxRect){ X + 36, ry - 6, 688, 1 }, 0, 1, 1, 1, .08f * a); fonTvSubLinha(r, "aj_copy", i18n("Escolher outra cópia"), b, 1, f, a); continue; }
    ftv_item_ini(r, f); ftv_linha(r, 20, f, a);
    if (ln->tipo == PR_AIRLOCK) {
      if (ptL.exato) gfx_cor((GfxRect){ X + 36, ry - 6, 688, 1 }, 0, 1, 1, 1, .08f * a);
      ftv_icone(ptL.airlock ? "aj_lock" : "aj_lock-open", r.x + 22, cy, 28, f, 1, a);
      ftv_texto(TXT_V2_LN, i18n(ptAirMsg[0] ? ptAirMsg : "Guardar no Airlock"), r.x + 72, cy, 520, 0, f, 1, a);
      if (!sub.quais) { sub.chave[0].x = (float)ptL.airlock; sub.quais = 1; }
      anim_mola_exata(&sub.chave[0].x, &sub.chave[0].v, (float)(ptAirOcupado ? !ptL.airlock : ptL.airlock), dt, 20.0f, .8f);
      ftv_chave(r.x + r.w - 80, cy, sub.chave[0].x, f, a * (ptAirOcupado ? .6f : 1));
    } else if (ln->tipo == PR_COPIA) {
      const ParteCopia *q = &ptL.copias[ln->idx]; char t[64]; float w;
      if (formatarGB(q->epBytes, gb, sizeof gb)) snprintf(gb + strlen(gb), sizeof gb - strlen(gb), " GB");
      w = ftv_texto(TXT_V2_LN_B, gb, r.x + 682, cy, 160, 1, f, 1, a);
#define MAIS(S) snprintf(b + strlen(b), sizeof b - strlen(b), "%s%s", b[0] ? "  \xc2\xb7  " : "", S)
      if (q->item == ptL.item && ptL.estado == PARTES_PRONTO) MAIS(i18n("Cópia atual"));
      if (q->tamanho == 2) MAIS(i18n("Mesmo tamanho"));
      if (q->grupo) MAIS(i18n("Mesmo grupo"));
      if (q->temporada > 0) { snprintf(t, sizeof t, i18n("Temporada %d"), q->temporada); MAIS(t); }
      snprintf(t, sizeof t, i18n("%d arquivos"), q->nArq); MAIS(t);
      if (q->porque[0]) MAIS(q->porque);
#undef MAIS
      ftv_texto(TXT_G23B, q->nome, r.x + 22, r.y + 25, 640 - w, 0, f, 1, a);
      ftv_texto(TXT_G18M, b, r.x + 22, r.y + 54, 640 - w, 0, f, .66f, a);
    } else {
      const ParteArq *q = &ptL.arq[ln->idx]; int toca = ln->idx == ptTocando(), num = q->episodio > 0 ? q->episodio : partes_numero(&ptL, ln->idx); float dir = r.x + 682, tx = r.x + 22;
      if (formatarGB(q->bytes, gb, sizeof gb)) snprintf(gb + strlen(gb), sizeof gb - strlen(gb), " GB");
      dir -= ftv_texto(TXT_G22M, gb, dir, cy, 140, 1, f, .74f, a) + 16;
      if (toca) { float t = ftv_tinta(f) / 255.0f; for (int j2 = 0; j2 < 4; j2++) { float hb = tocandoAlt(j2, agora); gfx_cor((GfxRect){ dir - 24 + j2 * 6, cy + 9 - hb, 3.5f, hb }, 1.75f / hb, t, t, t, a); } dir -= 40; }
      else if (ln->idx == ptL.atual) { ftv_icone("pl_check", dir - 22, cy, 22, f, .74f, a); dir -= 38; }
      if (num > 0) { snprintf(b, sizeof b, "%d", num); ftv_texto(TXT_G23B, b, tx, cy, 50, 0, f, .74f, a); tx += num > 9 ? 46 : 34; }
      ftv_texto(TXT_V2_LN, fonTvArqNome(q), tx, cy, dir - tx, 0, f, 1, a);
    }
    ftv_item_fim();
  }
  gfx_recorte_voltar(rec);
}
// Detalhes: titulo e motivo em cima, o resto em blocos com nome. Rola com cima e baixo.
static float fonTvBloco(const char *nome, const char *txt, float x, float y, float w, int forte, float y0, float y1, float a) {
  if (!txt[0]) return 0;
  ftv_texto(TXT_G20M, i18n(nome), x, y + 12, w, 0, 0, .62f, a);
  return 30 + txt_addon_bloco(TXT_G22M, i18n(txt), x, y + 30, w, forte ? 243 : 212, a, NULL, y0, y1) + 20;
}
static void fonTvSubDet(GfxRect c, float X, float dt, int pt, float a) {
  float x = X + 36, w = 688, topo = c.y + 14, base = c.y + c.h - 24, y; GfxRecorteAnt rec; float pil = detNAcoes > 1 ? 74 : 0;
  detVisiveis = detNAcoes;
  rec = gfx_recorte_dentro(c.x, topo - 2, c.w, base - pil - topo + 2);
  y = topo - detRol;
  if (detTit[0]) y += txt_addon_bloco(TXT_V2_LN_B, detTit, x, y, w, 243, a, NULL, topo, base - pil) + 6;
  if (detProv[0]) { ftv_texto(TXT_G22M, detProv, x, y + 14, w, 0, 0, .66f, a); y += 46; }
  y += fonTvBloco("Motivo", detPorque, x, y, w, 1, topo, base - pil, a);
  y += fonTvBloco("StreamFit", detFit, x, y, w, 0, topo, base - pil, a);
  y += fonTvBloco("Áudio", detAudio, x, y, w, 0, topo, base - pil, a);
  y += fonTvBloco("Legendas", detLegendas, x, y, w, 0, topo, base - pil, a);
  y += fonTvBloco("Filtros, Farol e quarentena", detOcultos, x, y, w, 0, topo, base - pil, a);
  y += fonTvBloco("Arquivo", detArq, x, y, w, 0, topo, base - pil, a);
  y += fonTvBloco("Descrição", detDesc, x, y, w, 0, topo, base - pil, a);
  gfx_recorte_voltar(rec);
  { float tot = y - (topo - detRol), jan = base - pil - topo; sub.alt = tot + pil; detAlt = tot > jan + 1 ? tot - jan : 0;
    if (detAlt > 0) { float th = fmaxf(40, jan * jan / tot); gfx_cor((GfxRect){ X + 742, topo, 4, jan }, 2 / jan, 1, 1, 1, .08f * a); gfx_cor((GfxRect){ X + 742, topo + (jan - th) * anim_clamp(detRol / detAlt, 0, 1), 4, th }, 2 / th, 1, 1, 1, .38f * a); } }
  if (pil > 0) { float px = x;
    for (int j = 0; j < detNAcoes; j++) { float pw = fminf((float)txt_largura(TXT_G22M, detAcoes[j].rot) + 44, w), f; GfxRect r = { px, base - 52, pw, 52 };
      if (px + pw > x + w + 1) { detVisiveis = j; break; }
      f = fonTvSubMola(j, j == detFoco, dt); if (pt) ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, detAcaoClick, j, 0);
      ftv_item_ini(r, f); ftv_cartao(r, 26, f, 4, a); ftv_texto(TXT_G22M, detAcoes[j].rot, r.x + pw * .5f, r.y + 26, pw - 30, 2, f, 1, a); ftv_item_fim(); px += pw + 12; } }
}
static void fonTvSubCorpo(GfxRect c, float a, void *u) {
  float X = c.x + c.w - 760, dt, e; int pt = aberta && a > .5f && ponteiro_ativo(), s = sub.vis; Uint32 t = SDL_GetTicks();
  (void)u;
  dt = sub.t && t - sub.t < 200 ? (t - sub.t) / 1000.0f : .016f; if (dt > .05f) dt = .05f; sub.t = t;
  sub.troca = ajustes_animacoes_reduzidas() ? 1.0f : anim_mola(sub.troca, 1.0f, dt, 13.0f); e = sub.troca;
  if (a * e < .01f) return;
  if (pt) { ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, fonTvSubFora, 0, 0); ponteiro_alvo(c.x, c.y - 64, c.w, c.h + 64, NULL, NULL, 0, 0); }
  c.y += 10 * (1 - e); a *= e;
  if (s == SUB_MENU) fonTvSubMenu(X, c.y + 12, dt, pt, a);
  else if (s == SUB_PARTES) fonTvSubPartes(c, X, dt, pt, t, a);
  else if (s == SUB_OCULTAS) fonTvSubOcultas(c, X, dt, pt, a);
  else if (s == SUB_DET) fonTvSubDet(c, X, dt, pt, a);
}
