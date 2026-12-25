// AJUSTES · RODADA 2: A ESCOLHA ABERTA NA LISTA (spec/SPEC.md secao 6, MOVIMENTO.md secao 2).
// A linha cresce no lugar e mostra as opcoes: paleta (cores), teclado (valores curtos
// com numero) ou lista; a longa rola dentro do bloco. Mover so mostra a previa;
// OK grava e fecha (uxAplicar); Voltar fecha sem mudar nada. O valor pendente
// continua em uxPendente: aqui moram so a forma, as teclas e o desenho.
enum { RP_LISTA = 0, RP_NUM, RP_COR, RP_PASSO };   // RP_PASSO: um numero, com o instrumento ao lado
typedef struct { int tipo, n, col, ins; float w, h, vis, tot, cw, ch, gx, gy, px; } RpForma;
static int rpPend, rpGrav;   // o que esta desenhado (fica ate a saida acabar)
static float rpM, rpMV, rpDe, rpSaiT = 1;   // 0 = a linha, 1 = o popup; de onde a saida partiu
static float rpRol, rpRolV;              // a rolagem da lista longa
static float rpFx, rpFy, rpFvx, rpFvy;  // a placa dentro dele
static int rpFocoOp = -1;

static int insTipo(int op);
#define RP_INS_W 196.0f   // o instrumento a esquerda da grade de valores
static int rpLegCor(int op) {
  return op == AJ_LEG1_COR || op == AJ_LEG1_COR_BORDA || op == AJ_LEG2_COR || op == AJ_LEG2_COR_BORDA || op == AJ_LEG_CONTORNO_COR;
}
static int rpN(int op) {
  int f, n, t = 0;
  if (OPCOES[op].tipo == OP_NUMERO) return 1;
  if (!ajPaleta(op)) return nOpcoesLista(op);
  for (f = 0; f < (op == AJ_FUNDO_DIN_COR ? 2 : 4); f++) { ajReguaFila(op, f, &n); t += n; }
  return t;
}
static int rpValor(int op, int i) {
  int f, n;
  const int *l;
  if (OPCOES[op].tipo == OP_NUMERO) return uxPendente;
  if (!ajPaleta(op)) return ajOpcoesListaVal(op, i);
  for (f = 0; f < (op == AJ_FUNDO_DIN_COR ? 2 : 4); f++) { l = ajReguaFila(op, f, &n); if (i < n) return l[i]; i -= n; }
  return 0;
}
static int rpIndice(int op, int v) { int i, n = rpN(op); for (i = 0; i < n; i++) if (rpValor(op, i) == v) return i; return 0; }
// As medidas do bloco de opcoes, na largura da linha. `h` e o quanto a linha cresce;
// `vis` a janela das opcoes (a lista longa rola dentro dela, meia linha a mostra).
static void rpForma(int op, RpForma *f) {
  int i, dig = 0, curto = 1, lin, larg = 0;
  char b[160];
  GfxRect c[4];
  float cabe;
  memset(f, 0, sizeof *f);
  r2Colunas(3, c);
  f->w = c[2].w - 24.0f;
  f->n = rpN(op);
  if (OPCOES[op].tipo == OP_NUMERO) {
    f->tipo = RP_PASSO; f->ins = f->col = 1; f->px = 14.0f + RP_INS_W;
    f->ch = f->vis = f->tot = uxTemPadrao(op) ? 196.0f : 168.0f; f->h = f->vis + 20.0f; f->cw = f->w - f->px - 14.0f;
    return;
  }
  for (i = 0; i < f->n && i < 64; i++) {
    uxValorTexto(op, rpValor(op, i), b, sizeof b);
    if (strpbrk(b, "0123456789")) dig++;
    if (SDL_utf8strlen(b) > 10) curto = 0;
    if ((int)SDL_utf8strlen(b) > larg) larg = (int)SDL_utf8strlen(b);
  }
  f->tipo = ajPaleta(op) || rpLegCor(op) ? RP_COR : f->n > 4 && curto && dig * 10 > f->n * 6 ? RP_NUM : RP_LISTA;
  f->ins = f->tipo == RP_COR || (f->tipo == RP_LISTA && !insTipo(op)) ? 0 : 1;
  if (f->ins) f->tipo = RP_NUM;
  f->col = f->tipo == RP_COR ? (f->n == 7 ? 7 : 6) : f->tipo == RP_NUM ? (f->n <= 3 ? 1 : f->n <= 8 || larg > 7 ? 2 : 3) : 1;
  f->ch = f->tipo == RP_COR ? 86.0f : f->tipo == RP_NUM ? 62.0f : 58.0f;
  f->gx = f->gy = f->tipo == RP_COR ? 0.0f : f->tipo == RP_NUM ? 8.0f : 2.0f;
  f->px = f->tipo == RP_COR ? 20.0f : f->tipo == RP_NUM ? 14.0f + RP_INS_W : 8.0f;
  lin = (f->n + f->col - 1) / f->col;
  if (f->ins) f->ch = triClamp((190.0f - 8.0f * (float)(lin - 1)) / (float)lin, 58.0f, 92.0f);   // a grade nunca e mais baixa que o instrumento
  f->tot = (float)lin * f->ch + (float)(lin - 1) * f->gy;
  cabe = c[2].h - R2_LN_INI - 12.0f - R2_LN_H - 32.0f;
  f->vis = f->tot;
  if (f->tipo == RP_LISTA && lin > 8) f->vis = 7.5f * (f->ch + f->gy);
  if (f->ins && lin > 6) f->vis = 5.5f * (f->ch + f->gy);
  if (f->vis > cabe) f->vis = cabe;
  f->h = 10.0f + f->vis + 10.0f;
  f->cw = (f->w - f->px - (f->ins ? 14.0f : f->px) - (float)(f->col - 1) * f->gx) / (float)f->col;
}
// Escolha que abre em popup. Os editores com painel proprio, os numeros e o que
// vem de fora da coluna de funcoes (Diferentes do padrao) seguem no inspetor.
static int r2PopupServe(int op) {
  RpForma f;
  if (op < 0 || !r2Vale() || triUtil || triSubmenu < 0 || (OPCOES[op].tipo != OP_ESCOLHA && OPCOES[op].tipo != OP_NUMERO) || triEditorLargo(op)) return 0;
  if (ajTipo(op) == AJL_TOG || focoOp != op || op == AJ_CAPITULOS) return 0;   // capitulos: folha de marcar (capFolhaAbrir)
  if (OPCOES[op].tipo == OP_NUMERO) return 1;
  rpForma(op, &f);
  return f.n > 1;
}
static int r2PopupAberto(void) { return uxEditor == 1 && uxOp >= 0 && r2PopupServe(uxOp); }
// 1 = a tecla era do popup. uxEvento ja tratou Voltar e as perguntas.
static int r2PopupEvento(SDL_Keycode k) {
  RpForma f;
  int i, j, dx = 0, dy = 0;
  if (!r2PopupAberto()) return 0;
  if (OPCOES[uxOp].tipo == OP_NUMERO) {   // ← → mudam; ↓ chega ao padrao
    k = pgPnSeta(k);
    if (uxOk(k)) { r2Tocar(); if (uxRodape) { uxPendente = uxValorPadrao(uxOp); uxRodape = 0; } else uxAplicar(); }
    else if (k == SDLK_DOWN) { if (!uxRodape && uxTemPadrao(uxOp)) uxRodape = 1; else r2Bater(1); }
    else if (k == SDLK_UP) { if (uxRodape) uxRodape = 0; else r2Bater(-1); }
    else if (k == SDLK_LEFT || k == SDLK_RIGHT) { uxRodape = 0; uxPendente = limita(uxOp, uxPendente + (k == SDLK_RIGHT ? 1 : -1) * OPCOES[uxOp].passo); }
    return 1;
  }
  if (uxOk(k)) { r2Tocar(); uxAplicar(); return 1; }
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
      if (prox < 0 || prox >= f.n) { r2Bater(dy); return 1; }
      j = prox;
    }
    if (!pgOpcaoFora(uxOp, rpValor(uxOp, j))) break;
  }
  uxRodape = 0; uxPendente = rpValor(uxOp, j);
  return 1;
}
static GfxRect rpCelula(const RpForma *f, int i) {
  return (GfxRect){ f->px + (i % f->col) * (f->cw + f->gx), (i / f->col) * (f->ch + f->gy), f->cw, f->ch };
}
#include "ajustes_r2_instrumento.inc"
static void r2PopupAtualizar(float dt, int red) {
  RpForma f;
  GfxRect c;
  if (r2PopupAberto()) {
    if (rpOp != uxOp) { rpOp = uxOp; rpGrav = uxOriginal; rpFocoOp = -1; rpM = rpMV = 0; }
    rpPend = uxPendente; rpSaiT = 0;
    if (red) rpM = fminf(1.0f, rpM + dt * 1000.0f / NV_MOTION_FADE_REDUCED_MS);   // so a opacidade; a forma ja nasce pronta
    else { rpM = anim_mola2(&rpMV, rpM, 1.0f, dt, NV_MOTION_AJ_POPUP_W); if (rpM > 0.999f) { rpM = 1.0f; rpMV = 0; } }
    rpDe = rpM;
    insAtualizar(rpOp, rpPend, dt, red);
    rpForma(rpOp, &f);
    c = rpCelula(&f, rpIndice(rpOp, rpPend));
    { float alvo = triClamp(c.y + c.h * 0.5f - f.vis * 0.5f, 0, fmaxf(0, f.tot - f.vis));   // a opcao em foco no meio da janela
      if (red || rpFocoOp != rpOp) { rpRol = alvo; rpRolV = 0; } else rpRol = anim_mola2(&rpRolV, rpRol, alvo, dt, NV_MOTION_AJ_POPUP_W); }
    if (red || rpFocoOp != rpOp) { rpFx = c.x; rpFy = c.y; rpFvx = rpFvy = 0; rpFocoOp = rpOp; }
    else { rpFx = anim_mola2(&rpFvx, rpFx, c.x, dt, NV_MOTION_AJ_FOCO_W); rpFy = anim_mola2(&rpFvy, rpFy, c.y, dt, NV_MOTION_AJ_FOCO_W); }
  } else if (rpOp >= 0) {   // volta para a linha, do ponto em que estava
    rpSaiT = fminf(1.0f, rpSaiT + dt * 1000.0f / (red ? (float)NV_MOTION_FADE_REDUCED_MS : (float)NV_MOTION_EXIT_MS));
    rpM = rpDe * (1.0f - (red ? rpSaiT : anim_saida(rpSaiT))); rpMV = 0;
    if (rpSaiT >= 1.0f || !r2Vale() || triUtil) { rpOp = insOp = rpEmOp = -1; rpM = 0; }
  }
}
static void rpPontFora(int a, int b) { (void)a; (void)b; if (r2PopupAberto()) uxCancelar(); }
static void rpPontValor(int v, int b) { (void)b; if (r2PopupAberto() && !pgOpcaoFora(uxOp, v)) { uxRodape = 0; uxPendente = v; } }
static void rpVisto(float cx, float cy, float z, int foco, float a) {
  gfx_icone((GfxRect){ cx - z * 0.5f, cy - z * 0.5f, z, z }, "aj_check", GFX_TOK_RGB(foco ? foco_tinta() : NV_C_GLASS_FG), a);
}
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
// --- O DESENHO -----------------------------------------------------------------------
// A escolha mora NA LISTA: a propria linha cresce, as opcoes saem de baixo do nome dela,
// alinhadas com ele, e as linhas de baixo abrem espaco. Nada cobre nada.
static float r2EscolhaM(void) { return rpOp < 0 ? 0.0f : ajustes_animacoes_reduzidas() ? 1.0f : rpM; }
static float r2EscolhaAltura(void) { RpForma f; if (rpOp < 0) return 0; rpForma(rpOp, &f); return f.h * r2EscolhaM(); }
static float r2EscolhaSobe(float vista) {
  RpForma f;
  if (rpOp < 0) return 0;
  rpForma(rpOp, &f);
  return fmaxf(0, yDoItem(focoItem) - scrollY + R2_LN_H + f.h + 6.0f - vista) * r2EscolhaM();
}
static void rpFadeBorda(float *a, float y, float h, float vis) {   // some ao encostar na borda da janela
  *a *= triClamp(((y + h) / h - 0.3f) / 0.6f, 0, 1) * triClamp(((vis - y) / h - 0.3f) / 0.6f, 0, 1);
}
static void r2EscolhaDesenhar(GfxRect r, float a) {
  RpForma f;
  GfxRect bl, jan;
  GfxRecorteAnt ant;
  int i, red = ajustes_animacoes_reduzidas(), viva = r2PopupAberto();
  float m = r2EscolhaM(), so = red ? rpM : 1.0f, g0 = gfx_opacidade_grupo, luz = triClamp(m * 2.5f, 0, 1);
  char b[160];
  rpForma(rpOp, &f);
  bl = (GfxRect){ r.x, r.y, r.w, r.h + f.h * m };
  // A placa da linha vira o bloco: mesma cor no comeco, mais funda depois de aberta.
  gfx_sombra_sob((GfxRect){ bl.x - 14.0f, bl.y + 2.0f, bl.w + 28.0f, bl.h + 26.0f }, 1.0f, 0.0f, 0.5f, 0, 0, 0, 0.34f * a, bl, 18.0f, 0);
  if (ajVid()) gfx_cor(bl, anim_mistura(16.0f, 20.0f, m) / bl.h, 1, 1, 1, anim_mistura(0.16f, 0.085f, m) * a);
  else gfx_cor(bl, anim_mistura(16.0f, 20.0f, m) / bl.h, GFX_TOK_RGB(NV_C_SOLID_ROW_FOCUS), a);
  gfx_luz_canto(bl, 18.0f / bl.h, bl.w * 0.5f, -30.0f, 130.0f, 1, 1, 1, 0.06f * a);
  if (viva) {
    ponteiro_camada();
    ponteiro_alvo(0, 0, (float)NV_TELA_W, (float)NV_TELA_H, NULL, rpPontFora, 0, 0);
    ponteiro_alvo(bl.x, bl.y, bl.w, bl.h, NULL, NULL, 0, 0);
  }
  r2Linha(focoItem, r, 1, 0, a);
  gfx_cor((GfxRect){ r.x + 20.0f, r.y + r.h - 1.0f, r.w - 40.0f, 1.0f }, 0, 1, 1, 1, 0.10f * luz * so * a);
  if (m <= 0.02f) return;
  jan = (GfxRect){ r.x, r.y + r.h, r.w, fmaxf(0, f.h * m - 4.0f) };
  ant = gfx_recorte_dentro(jan.x, jan.y, jan.w, jan.h);
  gfx_opacidade_grupo = g0 * a * so;
  if (f.ins) insDesenhar(rpOp, (GfxRect){ r.x + 14.0f, r.y + r.h + 10.0f - (1.0f - m) * 18.0f, INS_W, f.vis }, triClamp((m - 0.15f) / 0.5f, 0, 1));
  if (f.tipo == RP_PASSO) {
    insPasso(rpOp, (GfxRect){ r.x + f.px, r.y + r.h + 10.0f - (1.0f - m) * 18.0f, f.cw, f.vis }, triClamp((m - 0.15f) / 0.5f, 0, 1), viva);
    gfx_recorte_voltar(ant); gfx_opacidade_grupo = g0; return;
  }
  { float ox = r.x, oy = r.y + r.h + 10.0f - rpRol - (1.0f - m) * 18.0f;
    for (i = 0; i < f.n; i++) {
      int v = rpValor(rpOp, i), fora = pgOpcaoFora(rpOp, v), grav = v == rpGrav;
      GfxRect c = rpCelula(&f, i);
      float perto, al, yc, x, xd;
      R2Foco *fo = r2FocoDe(R2F_ESC + i, v == rpPend && f.tipo != RP_COR);
      perto = r2FocoV(fo);
      int foco = perto > 0.5f;
      TxtEstilo e = foco ? TXT_G23B : TXT_AJ_ITEM;
      al = (fora ? 0.38f : 1.0f) * triClamp((m - 0.12f - 0.05f * (float)(i / f.col < 8 ? i / f.col : 8)) / 0.4f, 0, 1);
      if (f.tot > f.vis) rpFadeBorda(&al, c.y - rpRol, c.h, f.vis);
      if (al <= 0.004f) continue;
      c.x += ox; c.y += oy; yc = c.y + c.h * 0.5f;
      if (viva && m > 0.98f && !fora) ponteiro_alvo_faixa(c.x, c.y, c.w, c.h, jan.y, jan.y + jan.h, rpPontValor, NULL, v, 0);
      uxValorTexto(rpOp, v, b, sizeof b);
      if (f.tipo == RP_COR) {
        float gc = gfx_opacidade_grupo;
        gfx_opacidade_grupo = gc * al;
        rpAmostra(rpOp, v, OPCOES[rpOp].valores && v < OPCOES[rpOp].n ? OPCOES[rpOp].valores[v] : b, c.x + c.w * 0.5f, yc, v == rpPend ? 1.0f : 0.0f, grav ? 1.0f : 0.0f);
        gfx_opacidade_grupo = gc;
        continue;
      }
      al *= r2Apaga(R2A_ESC, viva && !uxRodape, fo, R2A_LINHA);
      if (fo) {
        r2Erguer(c, fo);
        if (ajustes_foco_branco()) foco_papel(c, 14, perto * al);
      }
      if (rpOp == AJ_TEX_MB && fora && OPCOES[rpOp].valores) snprintf(b, sizeof b, "%s", i18n(OPCOES[rpOp].valores[v]));
      x = r.x + 62.0f ; xd = c.x + c.w - 16.0f;
      if (f.tipo == RP_NUM) {
        float w = (float)txt_largura_familia(AJ_TEXTO(e), b, txt_fonte_interface()), ic = grav ? 26.0f : 0.0f;
        if (w + ic > c.w - 12.0f) { e = TXT_AJ_18; w = (float)txt_largura_familia(AJ_TEXTO(e), b, txt_fonte_interface()); }
        if (!foco) gfx_cor(c, 14.0f / c.h, 0, 0, 0, 0.26f * al);
        x = c.x + (c.w - w - ic) * 0.5f + ic; xd = c.x + c.w - 4.0f;
        if (grav) rpVisto(x - 15.0f, yc, 20.0f, foco, al);
      } else {   // o desenho do valor a esquerda; o visto vai para a direita
        int em = rpEmblema(rpOp, i);
        const char *cru = rpEhFonte(rpOp) ? rpCru(rpOp, v, b, sizeof b) : "";
        x = c.x + 86.0f;
        if (rpOp != AJ_ICONE_APP && rpOp != AJ_LOGO_APP) {
          GfxRect q = { floorf(c.x + 10.0f), floorf(yc - 20.0f), 64.0f, 40.0f };
          if (rpEhFonte(rpOp) && strncmp(cru, "Igual", 5)) {   // a letra, nela mesma
            TxtLinha l = txt_linha_corta_familia(TXT_G26B, "Aa", GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 58.0f, rpFamilia(cru));
            gfx_cor(q, 10.0f / q.h, GFX_TOK_RGB(NV_C_AJ_EMBLEMA_1), al);
            txt_desenhar_alpha(l, q.x + (q.w - l.w) * 0.5f, yc - l.h * 0.5f, al);
          } else if (em) emDesenhar(em, q, 10.0f, al);
          else {
            gfx_cor(q, 10.0f / q.h, GFX_TOK_RGB(NV_C_AJ_EMBLEMA_1), al);
            gfx_icone((GfxRect){ q.x + 20.0f, q.y + 8.0f, 24.0f, 24.0f }, r2Icone(rpOp), GFX_TOK_RGB(NV_C_GLASS_FG), 0.9f * al);
          }
        } else x = c.x + 14.0f;
        if (grav) xd -= 34.0f;
        if (rpEhFonte(rpOp)) uxValorTexto(rpOp, v, b, sizeof b);
        if (rpOp == AJ_ICONE_APP) { iconeapp_desenhar(v, (GfxRect){ x, yc - 21.0f, 42.0f, 42.0f }, al, 1); x += 56.0f; }
        if (rpOp == AJ_LOGO_APP) { logoapp_miniatura(v, (GfxRect){ x, yc - 21.0f, 42.0f, 42.0f }, al, 1); x += 56.0f; }
        if (grav) rpVisto(c.x + c.w - 28.0f, yc, 24.0f, foco, al);
      }
      { TxtLinha l = foco ? txt_linha_corta_bruta(AJ_TEXTO(e), b, GFX_TOK_BYTES(foco_tinta()), 255, fmaxf(40.0f, xd - x)) : txt_linha_corta_bruta(AJ_TEXTO(e), b, AJ_TX, fmaxf(40.0f, xd - x));
        txt_desenhar_alpha(l, x, yc - l.h * 0.5f, (foco ? 1.0f : 0.82f) * al); }
      if (fo) gfx_sem_transformar();
    }
  }
  gfx_recorte_voltar(ant);
  gfx_opacidade_grupo = g0;
}
