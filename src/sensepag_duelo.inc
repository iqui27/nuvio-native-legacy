// ESTE OU AQUELE: quatro rodadas, cada uma decide UMA coisa. O desafiante e escolhido para dar a
// resposta oposta a do vencedor naquela pergunta; o decidido vira palavra em "Hoje você quer".
enum { EX_TEMPO, EX_CLIMA, EX_NOVO, EX_FIM };
static const char *const EX_P[4] = { "Quanto tempo você tem hoje?", "Que clima combina com hoje?", "Algo novo ou aposta segura?", "Última. Qual você se arrependeria de perder?" };
static const char *const EX_R[3][2] = { { "Até 2 horas", "Um filme longo" }, { "Algo leve", "Algo tenso" }, { "Algo novo", "Aposta segura" } };
typedef struct { Tit t; signed char r[3]; char gosto[96]; int salvo, usado; } Conc;
#define DU_MAX 36
static Conc du[DU_MAX]; static int duN;
static struct { int n, f, par[2], eixo, feitos, trava, fim, ganhou; char sab[3][48]; int nSab, quer[3]; float tT, tSab, tPerg, giro, tResp[2]; Mola x, ap[2], inf[2], gi, lz; int trocou; } D;
static int climaDe(const CatItem *c) {
  static const char *const T[] = { "Terror", "Suspense", "Crime", "Ação", "Guerra", "Mistério" }; FarolFicha f; extern const char *farol_genero_nome(long id);
  if (!farolficha_ler_item(c, &f) || !f.nGenero) return -1;
  for (int i = 0; i < f.nGenero && i < 2; i++) { const char *g = farol_genero_nome(f.genero[i]); for (int k = 0; g && k < 6; k++) if (!strcmp(g, i18n(T[k])) || !strcmp(g, T[k])) return 1; }
  return 0;
}
static void duJuntar(const CatItem *c) {
  Conc *k; FarolFio fio;
  if (duN >= DU_MAX || !c || strcmp(c->tipo, "movie") || !c->backdrop[0] || cat_visto(c)) return;
  for (int i = 0; i < duN; i++) if (!strcmp(du[i].t.imdb, c->imdb) || !strcmp(du[i].t.nome, c->titulo)) return;
  { const int m = farolacha_minutos_meta(c->meta); if (m < 60 || !faroldica_permitido(c->imdb, c->tipo)) return; }
  k = &du[duN]; memset(k, 0, sizeof *k); deItem(&k->t, c);
  k->r[EX_TEMPO] = (signed char)(k->t.min <= 125 ? 0 : 1); k->r[EX_CLIMA] = (signed char)climaDe(c); k->salvo = c->naLista || salvos_tem(c->imdb);
  { const int l = farolfio_de(perfil(), c, &fio); k->r[EX_NOVO] = (signed char)(l || k->salvo); if (l) snprintf(k->gosto, sizeof k->gosto, i18n(fio.liga == FFIO_PESSOA ? "Com %s, que você acompanha." : "Você gosta de %s."), fio.quem); { const size_t L = strlen(k->gosto); if (L && k->gosto[L - 1] == '.') k->gosto[L - 1] = 0; } }
  duN++;
}
static int duServe(int i) { for (int e = 0; e < 3; e++) if (D.feitos & (1 << e) && D.quer[e] >= 0 && du[i].r[e] != D.quer[e]) return 0; return !du[i].usado; }   // com tudo o que ja foi respondido
static int duDesafia(int v, int ex) {   // o primeiro que discorda so nesta pergunta; na final, qualquer um que sirva
  for (int i = 0; i < duN; i++) if (duServe(i) && (ex == EX_FIM || (du[i].r[ex] >= 0 && du[v].r[ex] >= 0 && du[i].r[ex] != du[v].r[ex]))) return i;
  return -1;
}
// A pergunta seguinte e a primeira que ainda separa alguem do vencedor.
static int duProxima(int v, int *ex) {
  for (int e = 0; e < 3; e++) { int k; if (D.feitos & (1 << e)) continue; k = duDesafia(v, e); if (k >= 0) { *ex = e; return k; } }
  *ex = EX_FIM; return duDesafia(v, EX_FIM);
}
static int duAbrir(void) {
  duN = 0; memset(&D, 0, sizeof D);
  // Primeiro as fileiras do Sense; o resto do catalogo completa.
  for (int f = 0; f < cat_n_fileiras(); f++) { const CatFileira *q = cat_fileira(f); if (q && farol_fileira(q->chave)) for (int i = 0; i < q->n; i++) duJuntar(cat_item(q->ini + i)); }
  { const int n = cat_n(), passo = n > 300 ? 7 : 3; for (int o = 0; o < passo && duN < DU_MAX; o++) for (int i = o; i < n && duN < DU_MAX; i += passo) duJuntar(cat_item(i)); }
  if (duN < 5) return 0;
  for (int a = 0; a < duN; a++) { int ex, b; du[a].usado = 1; b = duProxima(a, &ex); if (b >= 0 && ex != EX_FIM) { du[b].usado = 1; D.par[0] = a; D.par[1] = b; D.eixo = ex; break; } du[a].usado = 0; }
  if (D.par[0] == D.par[1]) return 0;
  if (D.eixo < 3 && du[D.par[0]].r[D.eixo] == 1) { const int t = D.par[0]; D.par[0] = D.par[1]; D.par[1] = t; }
  D.x.x = 960; D.ap[0].x = 0.2f; D.ap[1].x = 0.55f; D.trocou = -1; D.nSab = 0; D.fim = -1;
  return 1;
}
static void duFoco(int l, int c) { (void)l; if (!D.trava && D.fim < 0 && D.f != c) { D.f = c; D.giro += 1; } }
static void duEscolhe(void) {
  const int i = D.f; D.trava = 1; D.tT = 0; D.ganhou = i; D.giro += 2; D.trocou = 0;
  if (D.eixo != EX_FIM) { const int r = du[D.par[i]].r[D.eixo]; D.feitos |= 1 << D.eixo; D.quer[D.eixo] = r; if (r >= 0 && D.nSab < 3) { snprintf(D.sab[D.nSab++], sizeof D.sab[0], "%s", i18n(EX_R[D.eixo][r])); D.tSab = 0; } }
  D.n++;
  if (D.n >= 4 || D.eixo == EX_FIM) { D.fim = D.par[i]; D.tT = 0; { const int k = cat_indice_por_imdb(du[D.fim].t.imdb); if (k >= 0) farolsinal_interesse(cat_item(k)); } }
}
static void duAtiva(int l, int c) { duFoco(l, c); if (D.fim >= 0) { const Tit *t = &du[D.fim].t; if (D.tT > 0.6f) pedir(t->imdb, t->tipo, t->nome, t->poster, 0, 0, 1); } else if (!D.trava) duEscolhe(); }
static void duTecla(int t) {
  if (t == 'o') { duAtiva(0, D.f); return; }
  if (D.fim >= 0 || D.trava) return;
  if (t == 'e' || t == 'd') duFoco(0, t == 'd');
  if (t == 'b') { int a = -1, b, ex; for (int i = 0; i < duN && a < 0; i++) if (duServe(i)) a = i;   // pula o par
    if (a < 0) return; du[a].usado = 1; b = duProxima(a, &ex); if (b < 0) { du[a].usado = 0; return; } du[b].usado = 1; D.par[0] = a; D.par[1] = b; D.eixo = ex; D.ap[0].x = D.ap[1].x = 1; D.inf[0].x = D.inf[1].x = 0; D.giro += 2; D.tPerg = D.tResp[0] = D.tResp[1] = 0; }
}
static void duLado(int i, float x, float o, float a) {
  const Conc *k = &du[D.par[i]]; const float al = a * lim(o * 1.15f), det = a * lim((o - 0.62f) / 0.38f), sobe = (1 - o) * 14; float y = 520 + sobe; char b[96], h[8], du1[24];
  if (al <= 0.004f) return;
  if (D.eixo < 3 && k->r[D.eixo] >= 0) tx(TXT_VOD_46B, i18n(EX_R[D.eixo][(int)k->r[D.eixo]]), x, y + 26 + (1 - suave(D.tResp[i] / 0.32f)) * 12, EM_ESQ, 620, 0xC6D2FFFFu, al * suave(D.tResp[i] / 0.32f));
  titulo(k->t.logo, k->t.nome, x, y + 168, 330, 92, al);
  if (k->t.sinopse[0]) txt_bloco_corta_bruto(TXT_G21S, k->t.sinopse, 243, 242, 239, x, y + 190, 600, 30, al, 2);
  y += 276; if (k->t.min) { duracao(du1, sizeof du1, k->t.min); hora(h, sizeof h, (long long)time(NULL) + k->t.min * 60); snprintf(b, sizeof b, "%s · ", du1); { const size_t L = strlen(b); snprintf(b + L, sizeof b - L, i18n("termina às %s"), h); } gfx_icone((GfxRect){ x, y - 12, 24, 24 }, "aj_clock", GFX_TOK_RGB(NV_C_SENSE_GELO), det); tx(TXT_G21S, b, x + 38, y, EM_ESQ, 560, NV_C_GLASS_FG_88, det); y += 40; }
  if (k->gosto[0]) { gfx_icone((GfxRect){ x, y - 12, 24, 24 }, "aj_heart", GFX_TOK_RGB(NV_C_SENSE_GELO), det); tx(TXT_G21S, k->gosto, x + 38, y, EM_ESQ, 560, NV_C_GLASS_FG_88, det); y += 40; }
  if (k->salvo && y < 900) { gfx_icone((GfxRect){ x, y - 12, 24, 24 }, "aj_bookmark", GFX_TOK_RGB(NV_C_SENSE_GELO), det); tx(TXT_G21S, i18n("Na sua lista"), x + 38, y, EM_ESQ, 560, NV_C_GLASS_FG_88, det); }
}
static void duDesenhar(float a) {
  const int fim = D.fim >= 0; GLuint ta, tb; float pa, pb; const float dt = P.dt; char b[260];
  D.tT += dt; D.tSab += dt; D.tPerg += dt; D.tResp[0] += dt; D.tResp[1] += dt;
  // A costura varreu a tela: quem perdeu ja saiu de cena, e o desafiante entra pelo mesmo lugar.
  if (D.trava && !fim && D.trocou == 0 && D.tT > (red() ? 0.01f : 0.40f)) {
    const int v = D.ganhou, o = 1 - v; int ex, k = duProxima(D.par[v], &ex);
    if (k < 0) { D.fim = D.par[v]; D.tT = 0; } else { du[k].usado = 1; D.par[o] = k; D.eixo = ex; D.ap[o].x = 0.9f; D.inf[o].x = 0; D.tPerg = D.tResp[0] = D.tResp[1] = 0; }
    D.trocou = 1;
  }
  if (D.trava && D.trocou == 1 && D.tT > 0.63f && !fim) D.trava = 0;
  const int var = D.trava && D.trocou != 1; const float alvo = var || fim ? (D.ganhou ? -150.0f : 2070.0f) : D.f ? 760.0f : 1160.0f;
  const float x = ate(&D.x, alvo, 10), lz = red() ? 1 : suave(P.t / 0.7f), gi = ate(&D.gi, D.giro, 9);
  for (int i = 0; i < 2; i++) { ate(&D.ap[i], (var || fim ? i == D.ganhou : i == D.f) ? 0.0f : 0.58f, 14); ate(&D.inf[i], fim || (var && i != D.ganhou) ? 0.0f : i == D.f ? 1.0f : 0.62f, 13); }
  const Conc *A = &du[D.par[0]], *B = &du[D.par[1]];
  if (!arte(A->t.fundo, NV_TELA_W, &ta, &pa)) { ta = 0; pa = 1.78f; } if (!arte(B->t.fundo, NV_TELA_W, &tb, &pb)) { tb = 0; pb = 1.78f; }
  gfx_sense_costura(ta, pa, tb, pb, x, 78.0f, D.ap[0].x, D.ap[1].x, 0.35f + lim(fabsf(D.x.v) / 4000.0f) * 0.5f, lz, a);
  duLado(0, 120, D.inf[0].x, a * (fim ? 1 - lim(D.tT / 0.2f) : 1)); duLado(1, x + 96, D.inf[1].x, a * (fim ? 1 - lim(D.tT / 0.2f) : 1));
  ponteiro_alvo(0, 0, x, NV_TELA_H, duFoco, duAtiva, 0, 0); ponteiro_alvo(x, 0, NV_TELA_W - x, NV_TELA_H, duFoco, duAtiva, 0, 1);
  const float ui = a * (fim ? 1 - lim(D.tT / 0.2f) : 1);
  if (ui > 0.004f) {
    const float q = suave(D.tPerg / 0.26f), c = lim(lz * 1.4f - 0.3f) * 92.0f;
    tx(TXT_VOD_46B, i18n(EX_P[D.eixo]), 120, 118 + (1 - q) * 14, EM_ESQ, 1400, NV_C_GLASS_FG, ui * q);
    for (int i = 0; i < 4; i++) { const GfxRect r = { 120 + (float)i * 62, 172, 52, 7 }; cor(r, 4, NV_C_SENSE_BRANCO_25, ui); luz(r, 4, 1, ui * (i < D.n ? 1.0f : i == D.n ? q : 0)); }
    if (c > 4) { cor((GfxRect){ x - c * .5f, 540 - c * .5f, c, c }, c, NV_C_SENSE_SELO, ui); gfx_anel((GfxRect){ x - c * .5f, 540 - c * .5f, c, c }, .5f, 2, GFX_TOK_RGB(NV_C_SENSE_GELO), .8f * ui); marca(x - 25, 515, 50, gi, ui); }
    // O que ja se sabe.
    { const GfxRect r = { 120, 932, 1680, 76 }; float px = 176; cor(r, 38, NV_C_SENSE_FAIXA, ui); gfx_anel(r, .5f, 1, GFX_TOK_RGB(NV_C_SENSE_GELO), .2f * ui); marca(144, 955, 30, 0, ui); px += tx(TXT_G21S, i18n("Hoje você quer"), px, 970, EM_ESQ, 500, NV_C_GLASS_FG_66, ui) + 16;
      for (int i = 0; i < D.nSab; i++) { TxtLinha l = txt_linha_corta_bruta(TXT_G20B, D.sab[i], 17, 19, 27, 255, 360); const float w = (float)l.w + 40, v = i == D.nSab - 1 && !red() ? suave(D.tSab / 0.62f) : 1, ox = D.ganhou ? D.x.x + 96 : 120, bx = anim_mistura(ox, px, v), by = anim_mistura(546, 947, v);
        luz((GfxRect){ bx, by, w, 46 }, 23, 0, ui * lim(v * 4 + .2f)); txt_desenhar_alpha(l, bx + 20, by + (46 - (float)l.h) * .5f, ui); px += w + 12; } }
  }
  if (fim) {
    const Tit *t = &du[D.fim].t; const float q = a * suave((D.tT - 0.28f) / 0.4f), y = (1 - suave((D.tT - 0.28f) / 0.62f)) * 24; char du1[24], h[8];
    marca(120, 566 + y, 28, 0, q); tx(TXT_V3_SUB, i18n("Hoje"), 160, 580 + y, EM_ESQ, 400, NV_C_GLASS_FG_88, q);
    titulo(t->logo, t->nome, 120, 770 + y, 620, 150, q);
    b[0] = 0; for (int i = 0; i < D.nSab; i++) { const size_t L = strlen(b); snprintf(b + L, sizeof b - L, "%s%s", i ? " · " : "", D.sab[i]); }
    tx(TXT_G28B, b, 120, 812 + y, EM_ESQ, 1400, NV_C_GLASS_FG, q);
    if (t->min) { duracao(du1, sizeof du1, t->min); hora(h, sizeof h, (long long)time(NULL) + t->min * 60); snprintf(b, sizeof b, "%s · ", du1); { const size_t L = strlen(b); snprintf(b + L, sizeof b - L, i18n("termina às %s"), h); } tx(TXT_V3_SUB, b, 120, 854 + y, EM_ESQ, 900, NV_C_GLASS_FG_88, q); }
    botao("aj_play", i18n("Reproduzir"), 120, 896 + y, 64, 1, q, 0, 0, duFoco, duAtiva);
  }
}
