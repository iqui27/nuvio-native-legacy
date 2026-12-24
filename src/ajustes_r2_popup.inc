// AJUSTES · RODADA 2: O POPUP DE ESCOLHA (spec/SPEC.md secao 6, MOVIMENTO.md secao 2).
// Nasce da propria linha, em tres formas: paleta (cores), teclado (valores curtos
// com numero) e lista em 1, 2 ou 3 colunas. Nunca rola. Mover so mostra a previa;
// OK grava e fecha (uxAplicar); Voltar fecha sem mudar nada. O valor pendente
// continua em uxPendente: aqui moram so a forma, as teclas e o desenho.
enum { RP_LISTA = 0, RP_NUM, RP_COR };
typedef struct { int tipo, n, col; float w, h, topo, cw, ch, gx, gy, px; } RpForma;
static int rpOp = -1, rpPend, rpGrav;   // o que esta desenhado (fica ate a saida acabar)
static float rpM, rpMV, rpDe, rpSaiT = 1;   // 0 = a linha, 1 = o popup; de onde a saida partiu
static GfxRect rpLinha;                 // a linha que abriu
static float rpFx, rpFy, rpFvx, rpFvy;  // a placa dentro dele
static int rpFocoOp = -1;

static int rpLegCor(int op) {
  return op == AJ_LEG1_COR || op == AJ_LEG1_COR_BORDA || op == AJ_LEG2_COR || op == AJ_LEG2_COR_BORDA || op == AJ_LEG_CONTORNO_COR;
}
static int rpN(int op) {
  int f, n, t = 0;
  if (!ajPaleta(op)) return nOpcoesLista(op);
  for (f = 0; f < (op == AJ_FUNDO_DIN_COR ? 2 : 4); f++) { ajReguaFila(op, f, &n); t += n; }
  return t;
}
static int rpValor(int op, int i) {
  int f, n;
  const int *l;
  if (!ajPaleta(op)) return ajOpcoesListaVal(op, i);
  for (f = 0; f < (op == AJ_FUNDO_DIN_COR ? 2 : 4); f++) { l = ajReguaFila(op, f, &n); if (i < n) return l[i]; i -= n; }
  return 0;
}
static int rpIndice(int op, int v) { int i, n = rpN(op); for (i = 0; i < n; i++) if (rpValor(op, i) == v) return i; return 0; }
static void rpForma(int op, RpForma *f) {
  int i, dig = 0, curto = 1, lin;
  char b[160];
  memset(f, 0, sizeof *f);
  f->n = rpN(op);
  for (i = 0; i < f->n && i < 64; i++) {
    uxValorTexto(op, rpValor(op, i), b, sizeof b);
    if (strpbrk(b, "0123456789")) dig++;
    if (SDL_utf8strlen(b) > 10) curto = 0;
  }
  f->tipo = ajPaleta(op) || rpLegCor(op) ? RP_COR : f->n > 4 && curto && dig * 10 > f->n * 6 ? RP_NUM : RP_LISTA;
  f->col = f->tipo == RP_COR ? (f->n == 7 ? 7 : 6) : f->tipo == RP_NUM ? (f->n == 5 || f->n == 6 || f->n == 9 ? 3 : 4) : f->n <= 7 ? 1 : f->n <= 14 ? 2 : 3;
  f->ch = f->tipo == RP_COR ? 92.0f : f->tipo == RP_NUM ? 68.0f : f->col == 3 ? 56.0f : 62.0f;
  f->gx = f->tipo == RP_COR ? 0.0f : 8.0f;
  f->gy = f->tipo == RP_COR ? 0.0f : f->tipo == RP_NUM ? 8.0f : 4.0f;
  f->px = f->tipo == RP_COR ? 28.0f : 16.0f;
  f->topo = f->tipo == RP_LISTA ? 88.0f : 98.0f;
  f->w = f->tipo != RP_LISTA || f->col == 1 ? 628.0f : f->col == 2 ? 840.0f : 1008.0f;
  lin = (f->n + f->col - 1) / f->col;
  f->h = f->topo + lin * f->ch + (lin - 1) * f->gy + (f->tipo == RP_COR ? 20.0f : 18.0f);
  f->cw = (f->w - 2.0f * f->px - (f->col - 1) * f->gx) / f->col;
}
// Escolha que abre em popup. Os editores com painel proprio, os numeros e o que
// vem de fora da coluna de funcoes (Diferentes do padrao) seguem no inspetor.
static int r2PopupServe(int op) {
  RpForma f;
  if (op < 0 || !r2Vale() || triUtil || triSubmenu < 0 || OPCOES[op].tipo != OP_ESCOLHA || triEditorLargo(op)) return 0;
  if (ajTipo(op) == AJL_TOG || focoOp != op || op == AJ_CAPITULOS) return 0;   // capitulos: folha de marcar (capFolhaAbrir)
  rpForma(op, &f);
  return f.n > 1 && f.h <= NV_VTELA_H - 72.0f;
}
static int r2PopupAberto(void) { return uxEditor == 1 && uxOp >= 0 && r2PopupServe(uxOp); }
// 1 = a tecla era do popup. uxEvento ja tratou Voltar e as perguntas.
static int r2PopupEvento(SDL_Keycode k) {
  RpForma f;
  int i, j, dx = 0, dy = 0;
  if (!r2PopupAberto()) return 0;
  if (uxOk(k)) { uxAplicar(); return 1; }
  k = pgPnSeta(k);   // no arabe a grade nao espelha: vale a seta da tela
  if (k == SDLK_LEFT) dx = -1; else if (k == SDLK_RIGHT) dx = 1; else if (k == SDLK_UP) dy = -1; else if (k == SDLK_DOWN) dy = 1; else return 1;
  rpForma(uxOp, &f);
  if (f.col == 1 && dx) { if (dx < 0) uxCancelar(); return 1; }
  i = rpIndice(uxOp, uxPendente);
  for (j = i;;) {   // pula o que esta TV nao pode escolher
    if (dx) { if ((dx < 0 && j % f.col == 0) || (dx > 0 && (j % f.col == f.col - 1 || j + 1 >= f.n))) return 1; j += dx; }
    else {
      int prox = j + dy * f.col;
      if (prox >= f.n && dy > 0 && j / f.col < (f.n - 1) / f.col) prox = f.n - 1;   // a ultima linha incompleta
      if (prox < 0 || prox >= f.n) return 1;
      j = prox;
    }
    if (!pgOpcaoFora(uxOp, rpValor(uxOp, j))) break;
  }
  uxRodape = 0; uxPendente = rpValor(uxOp, j);
  return 1;
}
static GfxRect rpCelula(const RpForma *f, int i) {
  return (GfxRect){ f->px + (i % f->col) * (f->cw + f->gx), f->topo + (i / f->col) * (f->ch + f->gy), f->cw, f->ch };
}
static void r2PopupAtualizar(float dt, int red) {
  RpForma f;
  GfxRect c;
  if (r2PopupAberto()) {
    if (rpOp != uxOp) {
      GfxRect l = r2ListaIlha();
      rpOp = uxOp; rpGrav = uxOriginal; rpFocoOp = -1; rpM = rpMV = 0;
      rpLinha = (GfxRect){ l.x + 12.0f, l.y + R2_LN_INI + yDoItem(focoItem) - scrollY, l.w - 24.0f, R2_LN_H };
    }
    rpPend = uxPendente; rpSaiT = 0;
    if (red) rpM = fminf(1.0f, rpM + dt * 1000.0f / NV_MOTION_FADE_REDUCED_MS);   // so a opacidade; a forma ja nasce pronta
    else { rpM = anim_mola2(&rpMV, rpM, 1.0f, dt, NV_MOTION_AJ_POPUP_W); if (rpM > 0.999f) { rpM = 1.0f; rpMV = 0; } }
    rpDe = rpM;
    rpForma(rpOp, &f);
    c = rpCelula(&f, rpIndice(rpOp, rpPend));
    if (red || rpFocoOp != rpOp) { rpFx = c.x; rpFy = c.y; rpFvx = rpFvy = 0; rpFocoOp = rpOp; }
    else { rpFx = anim_mola2(&rpFvx, rpFx, c.x, dt, NV_MOTION_AJ_FOCO_W); rpFy = anim_mola2(&rpFvy, rpFy, c.y, dt, NV_MOTION_AJ_FOCO_W); }
  } else if (rpOp >= 0) {   // volta para a linha, do ponto em que estava
    rpSaiT = fminf(1.0f, rpSaiT + dt * 1000.0f / (red ? (float)NV_MOTION_FADE_REDUCED_MS : (float)NV_MOTION_EXIT_MS));
    rpM = rpDe * (1.0f - (red ? rpSaiT : anim_saida(rpSaiT))); rpMV = 0;
    if (rpSaiT >= 1.0f || !r2Vale() || triUtil) { rpOp = -1; rpM = 0; }
  }
}
static void rpPontFora(int a, int b) { (void)a; (void)b; if (r2PopupAberto()) uxCancelar(); }
static void rpPontValor(int v, int b) { (void)b; if (r2PopupAberto() && !pgOpcaoFora(uxOp, v)) { uxRodape = 0; uxPendente = v; } }
static void rpAmostra(int op, int v, const char *txt, float cx, float cy, float foco, float grav) {
  int i;
  aj2BolinhaK = 54.0f / 56.0f;
  if (ajPaleta(op)) {
    int f, n, k, din = 0;
    const int *l;
    for (f = 2; f < 4 && op != AJ_FUNDO_DIN_COR; f++) { l = ajReguaFila(op, f, &n); for (k = 0; k < n; k++) if (l[k] == v) din = 1; }
    if (din) triBolinhaDin(v, cx, cy, foco, grav * (1 - foco));
    else aj2Bolinha(op == AJ_FUNDO_DIN_COR ? FUNDO_DIN_TEMA[v] : v, cx, cy, foco, grav * (1 - foco), op != AJ_FUNDO_DIN_COR, 1);
  } else {
    float r, g, b, luz;
    GfxRect d = { cx - 27.0f, cy - 27.0f, 54.0f, 54.0f };
    if (foco > 0.004f) gfx_anel_fora(d, 0.5f, 5.0f, 3.0f, GFX_TOK_RGB(NV_C_GLASS_FG), 0.92f * foco);
    for (i = 0; i < VIDEO_LEG_NCORES && strcmp(txt, VIDEO_LEG_CORES_PT[i]); i++) ;
    if (i < VIDEO_LEG_NCORES) {
      corDeHex(video_legenda_borda_rgb((i + 1) % VIDEO_LEG_NCORES), &r, &g, &b);   // a da borda comeca pelo preto
      luz = 0.299f * r + 0.587f * g + 0.114f * b;
      gfx_cor(d, 0.5f, r, g, b, 1);
      gfx_anel(d, 0.5f, 1.0f, 1, 1, 1, 0.18f);
      if (grav > 0) pgIcCor("aj_check", cx, cy, 24.0f, luz > 0.55f ? 18 : 255, luz > 0.55f ? 18 : 255, luz > 0.55f ? 22 : 255, 1);
    } else {   // "Igual à principal", "Da conta"
      ajNeutro(d, 27.0f, 0.14f, AJ_CHIP_SOL, 1);
      pgIcCor(grav > 0 ? "aj_check" : "aj_equal", cx, cy, 24.0f, PG_FG, 1);
    }
  }
  aj2BolinhaK = 1.0f;
}
// Desenhado por cima das colunas; o inspetor vem depois, acima do veu.
// O popup todo aberto: o veu, as sombras e os vidros nao mudam mais, e entram na
// base assada. So as opcoes e o inspetor sao desenhados a cada quadro.
static int r2PopupParado(void) { return rpOp >= 0 && rpM >= 1.0f && r2PopupAberto(); }
// partes: 1 o veu e a ilha, 2 o conteudo, 3 os dois.
static void r2PopupDesenhar(float g0, int partes) {
  RpForma f;
  GfxRect q, r, alvo;
  GfxRecorteAnt ant;
  int i, red = ajustes_animacoes_reduzidas(), viva = r2PopupAberto();
  float m = red ? 1.0f : rpM, a = red ? rpM : viva ? 1.0f : triClamp(3.0f * rpM, 0, 1), raio, ao, dy;
  char b[160];
  if (rpOp < 0 || rpM <= 0.002f) return;
  rpForma(rpOp, &f);
  gfx_opacidade_grupo = g0;
  if (partes & 1) gfx_cor((GfxRect){ 0, 0, NV_VTELA_W, NV_VTELA_H }, 0, 0, 0, 0, (ajVid() ? 0.40f : 0.42f) * rpM);
  q = (GfxRect){ rpLinha.x + rpLinha.w + 24.0f - f.w, triClamp(rpLinha.y - 12.0f, 36.0f, NV_VTELA_H - 36.0f - f.h), f.w, f.h };
  if (q.x < triX0()) q.x = triX0();
  r = pgMisturaR(rpLinha, q, m);
  raio = anim_mistura(16.0f, 34.0f, m);
  gfx_opacidade_grupo = g0 * a;
  if (partes & 1) {
  gfx_sombra_sob((GfxRect){ r.x - 40.0f, r.y - 20.0f, r.w + 80.0f, r.h + 80.0f }, 1.0f, 0.0f, 0.5f, 0, 0, 0, 0.55f, r, raio, 1);
  gfx_cor(r, raio / r.h, GFX_TOK_RGB(NV_C_HOME21_C_14161A), 0.94f);   // o texto de tras nunca atravessa o vidro
  ajIlha(r, raio, 1, 1);
  }
  if (!(partes & 2)) { gfx_opacidade_grupo = g0; return; }
  if (viva) {
    ponteiro_camada();
    ponteiro_alvo(0, 0, (float)NV_TELA_W, (float)NV_TELA_H, NULL, rpPontFora, 0, 0);
    ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, NULL, 0, 0);
  }
  ant = gfx_recorte_dentro(r.x, r.y, r.w, r.h);
  // O nome da funcao viaja da linha para o cabecalho.
  { float hy = r.y + 12.0f * m, yc = hy + 32.0f, xd = r.x + r.w - 24.0f;
    uxValorTexto(rpOp, rpPend, b, sizeof b);
    ajIcone(r2Icone(rpOp), r.x + 20.0f, yc - 13.0f, 26.0f, 1);
    if (f.tipo == RP_COR) {   // na paleta, o nome da cor em foco
      TxtLinha t = ajTxtC(TXT_AJ_ITEM, ajPaleta(rpOp) ? V_TEMA[rpOp == AJ_FUNDO_DIN_COR ? FUNDO_DIN_TEMA[rpPend] : rpPend] : b, r.w * 0.45f);
      txt_desenhar_alpha(t, xd - t.w, yc - t.h * 0.5f, 0.8f * triClamp((m - 0.3f) / 0.6f, 0, 1));
      xd -= t.w + 20.0f;
    }
    r2Rotulo(i18n(rotuloOpcao(rpOp)), 1, r.x + 62.0f, yc, xd - r.x - 62.0f, 1); }
  ao = triClamp((m - 0.3f) / 0.6f, 0, 1); dy = -(1.0f - m) * 28.0f;
  alvo = (GfxRect){ q.x, r.y + dy, q.w, q.h };
  if (ao > 0.004f) {
    gfx_opacidade_grupo = g0 * a * ao;
    if (f.tipo != RP_COR) gfx_cor((GfxRect){ alvo.x + rpFx, alvo.y + rpFy, f.cw, f.ch }, 16.0f / f.ch, GFX_TOK_RGB(NV_C_FOCUS_ROW_BG), 1);
    for (i = 0; i < f.n; i++) {
      int v = rpValor(rpOp, i), foco = v == rpPend, fora = pgOpcaoFora(rpOp, v), grav = v == rpGrav;
      GfxRect c = rpCelula(&f, i);
      float yc, x, xd, al = fora ? 0.38f : 1.0f;
      TxtEstilo e = foco ? TXT_VOD_22B : TXT_VOD_22M;
      c.x += alvo.x; c.y += alvo.y; yc = c.y + c.h * 0.5f; x = c.x + 20.0f; xd = c.x + c.w - 20.0f;
      if (viva && m > 0.98f && !fora) ponteiro_alvo(c.x, c.y, c.w, c.h, rpPontValor, NULL, v, 0);
      uxValorTexto(rpOp, v, b, sizeof b);
      if (f.tipo == RP_COR) {
        rpAmostra(rpOp, v, OPCOES[rpOp].valores && v < OPCOES[rpOp].n ? OPCOES[rpOp].valores[v] : b, c.x + c.w * 0.5f, yc, foco ? 1.0f : 0.0f, grav ? 1.0f : 0.0f);
        continue;
      }
      if (rpOp == AJ_TEX_MB && fora && OPCOES[rpOp].valores) snprintf(b, sizeof b, "%s", i18n(OPCOES[rpOp].valores[v]));
      if (rpOp == AJ_ICONE_APP) { iconeapp_desenhar(v, (GfxRect){ x, yc - 22.0f, 44.0f, 44.0f }, 1, 1); x += 58.0f; }
      if (rpOp == AJ_LOGO_APP) { logoapp_miniatura(v, (GfxRect){ x, yc - 22.0f, 44.0f, 44.0f }, 1, 1); x += 58.0f; }
      if (f.tipo == RP_NUM) {   // centrado; o gravado leva o visto antes do valor
        float w = (float)txt_largura_familia(e, b, txt_fonte_interface()), ic = grav ? 30.0f : 0.0f;
        if (w + ic > c.w - 12.0f) { e = TXT_VOD_18M; w = (float)txt_largura_familia(e, b, txt_fonte_interface()); ic = grav ? 26.0f : 0.0f; }   // "Sem limite"
        x = c.x + (c.w - w - ic) * 0.5f; xd = c.x + c.w - 4.0f;
        if (grav) { if (foco) pgIcCor("aj_check", x + 11.0f, yc, 22.0f, PG_ESC, 1); else pgIcCor("aj_check", x + 11.0f, yc, 22.0f, PG_FG, 1); x += ic; }
      } else if (grav) { if (foco) pgIcCor("aj_check", xd - 12.0f, yc, 24.0f, PG_ESC, 1); else pgIcCor("aj_check", xd - 12.0f, yc, 24.0f, PG_FG, 1); xd -= 36.0f; }
      if (foco) pgTx(e, b, x, yc, PG_ESC, fmaxf(40.0f, xd - x), 1); else pgTx(e, b, x, yc, PG_FG, fmaxf(40.0f, xd - x), 0.88f * al);
    }
  }
  gfx_recorte_voltar(ant);
  gfx_opacidade_grupo = g0;
}
