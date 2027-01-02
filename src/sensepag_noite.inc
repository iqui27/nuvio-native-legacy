// A NOITE CABE AQUI: o que da para ver ate a hora de dormir, na largura do tempo que leva. Cima e
// Baixo trocam o bloco em foco; OK toca o bloco.
#define NB 3
typedef struct { Tit t; int min, T, E; char frase[96]; } Bloco;
typedef struct { Bloco b[NB][3]; int nOp[NB], op[NB], n, f, resta, filme; Mola x[NB], w[NB]; float troca[NB]; int dir[NB]; float conta; } Plano;
static Plano Nt;
// OS BLOCOS SE EMENDAM: o plano fica guardado quando um deles toca. Quando ele termina e o player
// fecha, a pagina volta ja no seguinte, com a contagem de "proximo episodio" da pessoa. Sair no
// meio encerra a noite.
static struct { int ativo; long long desde; char imdb[64]; Plano p; } Seg;
// O orcamento e um so: trocado um bloco, o filme passa a ser o primeiro que ainda cabe, e sem
// nenhum a noite acaba antes.
static void noCaber(void) {
  int soma = 0; const int k = Nt.filme;
  if (k < 0) return;
  for (int i = 0; i < k; i++) soma += Nt.b[i][Nt.op[i]].min;
  if (soma + Nt.b[k][Nt.op[k]].min > Nt.resta) { int o = -1; for (int j = 0; j < Nt.nOp[k] && o < 0; j++) if (soma + Nt.b[k][j].min <= Nt.resta) o = j; if (o >= 0) Nt.op[k] = o; Nt.n = o >= 0 ? k + 1 : k; }
  else Nt.n = k + 1;
}
static int noMontarAte(int pf, int limite) {
  static ProgRegistro pr[64]; const int np = prog_ler(pr, 64); int soma = 0; const long long ag = (long long)time(NULL); struct tm tm; time_t t = (time_t)ag; int resta; (void)pf;
  localtime_r(&t, &tm); resta = (tm.tm_hour < 5 ? 5 * 60 : 24 * 60 + 60) - (tm.tm_hour * 60 + tm.tm_min); if (resta > 300) resta = 300; if (resta < limite) resta = limite;
  memset(&Nt, 0, sizeof Nt); Nt.resta = resta; Nt.filme = -1;
  // Terminar o que ficou aberto; depois, um filme que caiba.
  for (int i = 0; i < np && (Nt.nOp[0] < 3 || Nt.nOp[1] < 3); i++) {
    const int m = pr[i].durSeg > 60 ? (int)((pr[i].durSeg - pr[i].posSeg) / 60) + 1 : 0; Bloco *b; int k;
    if (m < 3 || m > 75 || m > resta || pr[i].posSeg < 60 || pr[i].posSeg > pr[i].durSeg * .9 || ag - pr[i].lastWatchedMs / 1000 > 90 * 86400LL || !faroldica_permitido(pr[i].contentId, pr[i].tipo)) continue;
    k = Nt.nOp[0] <= Nt.nOp[1] ? 0 : 1; b = &Nt.b[k][Nt.nOp[k]]; deId(&b->t, pr[i].contentId, !strcmp(pr[i].tipo, "series")); if (!b->t.nome[0]) continue;
    b->min = m; b->T = pr[i].temporada; b->E = pr[i].episodio; if (b->E > 0) { char ep[32]; snprintf(ep, sizeof ep, i18n("T%d E%d"), b->T, b->E); snprintf(b->frase, sizeof b->frase, i18n("Terminar %s"), ep); } else snprintf(b->frase, sizeof b->frase, i18n("Terminar %s"), b->t.nome); Nt.nOp[k]++;
  }
  Nt.n = Nt.nOp[1] ? 2 : Nt.nOp[0] ? 1 : 0;
  // Os dois de terminar tem de caber juntos em qualquer combinacao.
  if (Nt.n == 2) { int a = 0, b = 0; for (int j = 0; j < Nt.nOp[0]; j++) if (Nt.b[0][j].min > a) a = Nt.b[0][j].min; for (int j = 0; j < Nt.nOp[1]; j++) if (Nt.b[1][j].min > b) b = Nt.b[1][j].min; if (a + b > resta) { Nt.n = 1; Nt.nOp[1] = 0; } }
  for (int k = 0; k < Nt.n; k++) soma += Nt.b[k][0].min;
  { const int cabe = resta - soma, k = Nt.n;
    for (int f = 0; f < cat_n_fileiras() && Nt.nOp[k] < 3; f++) { const CatFileira *q = cat_fileira(f); if (!q || !farol_fileira(q->chave)) continue;
      for (int i = 0; i < q->n && Nt.nOp[k] < 3; i++) { const CatItem *c = cat_item(q->ini + i); int m, rep = 0; Bloco *b; if (!c || strcmp(c->tipo, "movie") || cat_visto(c)) continue; m = farolacha_minutos_meta(c->meta); if (m < 60 || m > cabe || !faroldica_permitido(c->imdb, c->tipo)) continue;
        for (int a = 0; a <= k; a++) for (int j = 0; j < Nt.nOp[a]; j++) rep |= !strcmp(Nt.b[a][j].t.imdb, c->imdb); if (rep) continue; b = &Nt.b[k][Nt.nOp[k]++]; deItem(&b->t, c); b->min = m; snprintf(b->frase, sizeof b->frase, "%s", c->titulo); } }
    if (Nt.nOp[k]) { Nt.filme = k; Nt.n++; } }
  return Nt.n;
}
static int noMontar(int pf) { return noMontarAte(pf, 0); }
// O card pode ter sido oferecido horas antes: tarde demais para caber algo, vale o que ha.
static int noAbrir(void) { if (noMontar(perfil()) < 1 && noMontarAte(perfil(), 200) < 1) return 0; Nt.f = 0; for (int i = 0; i < NB; i++) { Nt.x[i].x = 120; Nt.troca[i] = 1; } return 1; }
static void noFoco(int l, int c) { (void)l; if (c >= 0 && c < Nt.n) Nt.f = c; }
static int noMinutosAteFechar(void) { struct tm tm; time_t t = time(NULL); localtime_r(&t, &tm); return (tm.tm_hour < 5 ? 5 * 60 : 24 * 60 + 60) - (tm.tm_hour * 60 + tm.tm_min); }
static void noGuardar(const Bloco *b) {
  Seg.ativo = Nt.f + 1 < Nt.n; if (!Seg.ativo) return;
  Seg.p = Nt; Seg.p.conta = 0; Seg.desde = (long long)time(NULL); snprintf(Seg.imdb, sizeof Seg.imdb, "%s", b->t.imdb);
}
int sensepag_noite_tocando(const char *imdb) { return Seg.ativo && imdb && !strcmp(Seg.imdb, imdb); }
int sensepag_noite_saiu(const char *imdb, int terminou, int contagem) {
  const int e = Seg.p.f + 1; int k = 0;
  if (!Seg.ativo) return 0;
  Seg.ativo = 0;
  if (!terminou || !imdb || strcmp(Seg.imdb, imdb) || P.qual || (long long)time(NULL) - Seg.desde > 6 * 3600) return 0;
  memset(&Nt, 0, sizeof Nt);
  for (int i = e; i < Seg.p.n; i++, k++) { memcpy(Nt.b[k], Seg.p.b[i], sizeof Nt.b[k]); Nt.nOp[k] = Seg.p.nOp[i]; Nt.op[k] = Seg.p.op[i]; }
  Nt.n = k; Nt.filme = Seg.p.filme >= e ? Seg.p.filme - e : -1; Nt.resta = noMinutosAteFechar();
  // Ficou tarde: meia hora alem da hora de dormir ainda vale oferecer, mais que isso nao.
  if (k < 1 || Nt.b[0][Nt.op[0]].min > Nt.resta + 30) return 0;
  if (Nt.resta < Nt.b[0][Nt.op[0]].min) Nt.resta = Nt.b[0][Nt.op[0]].min;
  for (int i = 0; i < NB; i++) { Nt.x[i].x = 120; Nt.troca[i] = 1; }
  Nt.conta = (float)contagem;
  P.qual = SPG_NOITE; P.fechando = P.armado = P.pedido = 0; P.t = P.op = 0;
  printf("[sense] noite: %s terminou, segue %s (%d blocos, contagem %d s)\n", imdb, Nt.b[0][Nt.op[0]].t.imdb, k, contagem); fflush(stdout);
  return 1;
}
static void noAtiva(int l, int c) { const Bloco *b; noFoco(l, c); Nt.conta = 0; b = &Nt.b[Nt.f][Nt.op[Nt.f]]; noGuardar(b); pedir(b->t.imdb, b->t.tipo, b->t.nome, b->t.poster, b->T, b->E, 1); }
static void noTecla(int t) { const int f = Nt.f; Nt.conta = 0; if (t == 'o') noAtiva(0, f); else if (t == 'e') noFoco(0, f - 1); else if (t == 'd') noFoco(0, f + 1); else if (Nt.nOp[f] > 1) { const int anda = t == 'c' ? 1 : Nt.nOp[f] - 1; int soma = 0; for (int i = 0; i < Nt.filme && f == Nt.filme; i++) soma += Nt.b[i][Nt.op[i]].min;
    for (int v = 0; v < Nt.nOp[f]; v++) { Nt.op[f] = (Nt.op[f] + anda) % Nt.nOp[f]; if (f != Nt.filme || soma + Nt.b[f][Nt.op[f]].min <= Nt.resta) break; }
    noCaber(); if (Nt.f >= Nt.n) Nt.f = Nt.n - 1; Nt.troca[f] = 0; Nt.dir[f] = t == 'c' ? 1 : -1; } }
static void noDesenhar(float a) {
  int total = 0, m = 0; const long long ag = (long long)time(NULL); char b[80], h[8]; float fim = 0;
  for (int i = 0; i < Nt.n; i++) total += Nt.b[i][Nt.op[i]].min;
  // A largura e o tempo, com um minimo para o bloco curto caber na leitura.
  float escala = 1680.0f / fmaxf((float)total + 45.0f, 150.0f), larg[NB], px[NB], soma = 0;
  for (int v = 0; v < 4; v++) { soma = 0; for (int i = 0; i < Nt.n; i++) { larg[i] = fmaxf((float)Nt.b[i][Nt.op[i]].min * escala, 190); px[i] = 120 + soma; soma += larg[i]; } if (soma > 1500) escala *= 1500 / soma; }
  if (Nt.conta > 0 && !P.fechando) { Nt.conta -= P.dt; if (Nt.conta <= 0) { noAtiva(0, Nt.f); } }
  if (Nt.conta > 0) snprintf(b, sizeof b, i18n("A seguir em %d s"), (int)ceilf(Nt.conta)); else snprintf(b, sizeof b, "%s", i18n("Cima e Baixo trocam. OK toca."));
  fundo(NULL, a); cabecalho(i18n("Sua noite"), b, a);
  hora(h, sizeof h, ag + total * 60); snprintf(b, sizeof b, i18n("Termina às %s"), h); tx(TXT_G28B, b, 1800, 176, EM_DIR, 500, NV_C_GLASS_FG, a);
  cor((GfxRect){ 120, 792, 1680, 4 }, 2, NV_C_SENSE_BRANCO_18, a);
  for (int i = 0; i < Nt.n; i++) {
    const Bloco *k = &Nt.b[i][Nt.op[i]]; const int f = i == Nt.f; const float en = red() ? 1 : suave((P.t - (float)i * .07f) / .35f), x = ate(&Nt.x[i], px[i], W0), w = ate(&Nt.w[i], larg[i] - 12, W0), fo = modal21_foco(&Nt, 10 + i, f), cr = 6 * fo; const GfxRect q = { x - cr, 300 - cr + (1 - en) * 60, w + cr * 2, 420 + cr * 2 }; GLuint t; float p; const float o = a * en, tr = suave(Nt.troca[i]); Nt.troca[i] = lim(Nt.troca[i] + P.dt / .3f);
    if (arte(k->t.fundo, 900, &t, &p)) { const float pos[3] = { .2f, .6f, 1 }; const unsigned c[3] = { NV_C_SENSE_NOITE_00, NV_C_SENSE_NOITE_66, NV_C_SENSE_NOITE_92 }; cor(q, 24, NV_C_SENSE_BLOCO, o); gfx_arte_cover_veu(q, t, p, 24, o * (.35f + .65f * tr), 0, q.h, 3, pos, c); if (!f) cor(q, 24, NV_C_SENSE_NOITE_38, o * (1 - fo)); } else cor(q, 24, NV_C_SENSE_BLOCO, o);
    { const float dy = (1 - tr) * 24 * (float)Nt.dir[i]; if (w > 260) titulo(k->t.logo, k->t.nome, x + 26, 628 + dy, fminf(260, w - 52), 74, o * tr); tx(w > 260 ? TXT_G23B : TXT_G20B, k->frase, x + 26, 660 + dy, EM_ESQ, w - 44, NV_C_GLASS_FG, o * tr); snprintf(b, sizeof b, i18n("%d min"), k->min); tx(TXT_G20M, b, x + 26, 692 + dy, EM_ESQ, w - 44, NV_C_GLASS_FG_88, o * tr); }
    if (fo > .01f) gfx_sense_aro(q, 24, 3, o * fo); ponteiro_alvo(x, 300, w, 420, noFoco, noAtiva, 0, i);
    if (Nt.nOp[i] > 1 && f) { gfx_icone((GfxRect){ x + w * .5f - 13, 258, 26, 26 }, "aj_chevron-up", .9f, .9f, .9f, a * fo); gfx_icone((GfxRect){ x + w * .5f - 13, 738, 26, 26 }, "aj_chevron-down", .9f, .9f, .9f, a * fo); }
    hora(h, sizeof h, ag + m * 60); cor((GfxRect){ x - 6, 788, 12, 12 }, 6, 0xFFFFFFFFu, o); tx(TXT_G20M, h, x, 826, i ? EM_MEIO : EM_ESQ, 120, NV_C_GLASS_FG_88, o); m += k->min; fim = x + w + 12;
  }
  luz((GfxRect){ 120, 792, fmaxf(fim - 120, 4), 4 }, 2, 1, a); cor((GfxRect){ fim - 6, 788, 12, 12 }, 6, 0xFFFFFFFFu, a); hora(h, sizeof h, ag + total * 60); tx(TXT_G20B, h, fim, 826, EM_MEIO, 120, NV_C_GLASS_FG, a);
  if (fim < 1690) { const float cx = (fim + 1800) * .5f; gfx_icone((GfxRect){ cx - 20, 470, 40, 40 }, "aj_moon", .86f, .92f, 1, a); tx(TXT_G21S, i18n("Hora de dormir"), cx, 542, EM_MEIO, 1800 - fim, NV_C_GLASS_FG_88, a); }
}
