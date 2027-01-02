// SUA HOME DO SEU JEITO: o que o uso e o gosto dizem da Home INTEIRA. A esquerda, o que foi
// notado, cada um com a prova desenhada; a direita, a Home em miniatura. So o motivo em foco
// acende os fios dele e abre as fileiras que muda. OK desliga um motivo; nada muda sem o aceite.
enum { MO_ORDEM, MO_GOSTO, MO_TEMPO, MO_CENA, MO_DESTAQUE, MO_GUARDAR, MO_N };
#define HM_MAX 5
#define HI_MAX 8
#define HG_MAX 6
#define HO_ORDEM FIL_MAX
typedef struct { int tipo, off; char t[120], s[96]; int nP; char p[3][512]; float dia[7]; } Motivo;
typedef struct { char chave[FIL_CHAVE], tit[96], desc[140], tag[48]; int mot, novo, largo, vira, guarda, hoje, n; char arte[5][512], cena[5][512]; Mola y, h, o, r, l; } Item8;
typedef struct { char titulo[96]; FarolUsrItem it[FAROL_USR_FIL_ITENS]; int n; } NovaFil;
static struct { Motivo m[HM_MAX]; int nM; Item8 i[HI_MAX]; int nI, f, feito, vai; char sobe[FIL_CHAVE], cena[FIL_CHAVE], guarda[HG_MAX][FIL_CHAVE]; int nG, passos; NovaFil gosto, tempo; float tF; Mola mx[HM_MAX]; int pf; } Ho;
static struct { int vale, pf, n; long long quando; char ordem[HO_ORDEM][FIL_CHAVE]; char escondeu[HG_MAX][FIL_CHAVE], nova[2][FIL_CHAVE], estilo[FIL_CHAVE], hero[FIL_CHAVE]; int nE, nN, tipo, temHero, local; } Des;

// O desfazer vale entre uma abertura e outra do app: um arquivo por perfil.
static void desArq(char *b, size_t n, int pf) { snprintf(b, n, "sense-home-undo-p%d.txt", pf); }
static void desGravar(void) {
  char a[48]; const size_t cap = (size_t)(Des.n + 16) * (FIL_CHAVE + 4) + 256; char *b = malloc(cap); size_t k; if (!b) return;
  k = (size_t)snprintf(b, cap, "1 %lld %d %d %d\n", Des.quando, Des.tipo, Des.temHero, Des.local);
  if (Des.temHero) k += (size_t)snprintf(b + k, cap - k, "H %s\n", Des.hero);
  if (Des.estilo[0]) k += (size_t)snprintf(b + k, cap - k, "S %s\n", Des.estilo);
  for (int i = 0; i < Des.nE; i++) k += (size_t)snprintf(b + k, cap - k, "E %s\n", Des.escondeu[i]);
  for (int i = 0; i < Des.nN; i++) k += (size_t)snprintf(b + k, cap - k, "N %s\n", Des.nova[i]);
  for (int i = 0; i < Des.n; i++) k += (size_t)snprintf(b + k, cap - k, "O %s\n", Des.ordem[i]);
  desArq(a, sizeof a, Des.pf); dados_gravar(a, b); free(b);
}
static void desLer(int pf) {
  char a[48], *s, *l; int v = 0;
  if (Des.pf == pf) return;
  memset(&Des, 0, sizeof Des); Des.pf = pf; desArq(a, sizeof a, pf); if (!(s = dados_ler(a))) return;
  Des.local = 1;
  if (sscanf(s, "%d %lld %d %d %d", &v, &Des.quando, &Des.tipo, &Des.temHero, &Des.local) >= 4 && v == 1) {
    for (l = strchr(s, '\n'); l; l = strchr(l + 1, '\n')) {
      char c = l[1], *f = NULL, *fim; char t[FIL_CHAVE]; if (!c || l[2] != ' ') { if (!c) break; continue; }
      fim = strchr(l + 3, '\n'); snprintf(t, sizeof t, "%.*s", fim ? (int)(fim - l - 3) : (int)strlen(l + 3), l + 3);
      if (c == 'H') f = Des.hero; else if (c == 'S') f = Des.estilo; else if (c == 'E' && Des.nE < HG_MAX) f = Des.escondeu[Des.nE++]; else if (c == 'N' && Des.nN < 2) f = Des.nova[Des.nN++]; else if (c == 'O' && Des.n < HO_ORDEM) f = Des.ordem[Des.n++];
      if (f) snprintf(f, FIL_CHAVE, "%s", t);
    }
    Des.vale = Des.n > 0;
  }
  free(s);
}
static int hoMes(void) { time_t t = time(NULL); struct tm tm; localtime_r(&t, &tm); return (tm.tm_year + 1900) * 100 + tm.tm_mon + 1; }
static void hoArq(char *b, size_t n, int pf) { snprintf(b, n, "sense-home-p%d.txt", pf); }
static int  hoPassou(int pf) { char a[48], *s; int m = 0; hoArq(a, sizeof a, pf); s = dados_ler(a); if (s) { sscanf(s, "%d", &m); free(s); } return m == hoMes(); }
static void hoMarcar(int pf) { char a[48], b[16]; hoArq(a, sizeof a, pf); snprintf(b, sizeof b, "%d\n", hoMes()); dados_gravar(a, b); }
static const CatFileira *filCat(const char *chave) { for (int f = 0; f < cat_n_fileiras(); f++) { const CatFileira *q = cat_fileira(f); if (q && !strcmp(q->chave, chave)) return q; } return NULL; }
static int fixa(const char *c) { return !strcmp(c, "continue_watching") || !strcmp(c, "upcoming_section") || farol_fileira(c) || !strncmp(c, "sense_usr", 9) || !filCat(c); }
static Motivo *motivo(int tipo) { Motivo *m; if (Ho.nM >= HM_MAX) return NULL; m = &Ho.m[Ho.nM++]; memset(m, 0, sizeof *m); m->tipo = tipo; return m; }
static void semPonto2(char *s) { const size_t L = strlen(s); if (L && s[L - 1] == '.') s[L - 1] = 0; }
static void artesDe(Item8 *k, const CatFileira *q) { for (int i = 0; q && i < q->n && k->n < 5; i++) { const CatItem *c = cat_item(q->ini + i); if (!c || (!c->poster[0] && !c->backdrop[0])) continue; snprintf(k->arte[k->n], 512, "%.511s", c->poster); snprintf(k->cena[k->n++], 512, "%s", c->backdrop); } }
static int usrDe(NovaFil *v, const CatItem *c) {
  FarolUsrItem *u; if (v->n >= FAROL_USR_FIL_ITENS || cat_visto(c) || !c->poster[0] || strncmp(c->imdb, "tt", 2) || !faroldica_permitido(c->imdb, c->tipo)) return 0;
  for (int i = 0; i < v->n; i++) if (!strcmp(v->it[i].imdb, c->imdb)) return 0;
  u = &v->it[v->n++]; memset(u, 0, sizeof *u); snprintf(u->imdb, sizeof u->imdb, "%s", c->imdb); snprintf(u->tipo, sizeof u->tipo, "%s", c->tipo); snprintf(u->titulo, sizeof u->titulo, "%s", c->titulo); snprintf(u->poster, sizeof u->poster, "%.511s", c->poster); snprintf(u->backdrop, sizeof u->backdrop, "%s", c->backdrop); snprintf(u->genero, sizeof u->genero, "%s", c->genero); snprintf(u->meta, sizeof u->meta, "%s", c->meta); return 1;
}
static int temGenero(const CatItem *c, const char *g) { FarolFicha f; extern const char *farol_genero_nome(long id); if (!farolficha_ler_item(c, &f)) return 0; for (int i = 0; i < f.nGenero; i++) { const char *n = farol_genero_nome(f.genero[i]); if (n && !strcmp(n, g)) return 1; } return 0; }
static float valor(const UsoHome *u, const char *c) { for (int i = 0; i < u->n; i++) if (!strcmp(u->f[i].chave, c)) return u->f[i].abertas + 2 * u->f[i].tocadas; return 0; }

static void itemNovo(const char *tit, const NovaFil *v, int mot, const char *desc) { Item8 *k; if (Ho.nI >= HI_MAX) return; k = &Ho.i[Ho.nI++]; memset(k, 0, sizeof *k); k->mot = mot; k->novo = 1; k->hoje = -1; snprintf(k->tit, sizeof k->tit, "%s", tit); snprintf(k->desc, sizeof k->desc, "%s", desc); snprintf(k->tag, sizeof k->tag, "%s", i18n("Fileira nova")); for (int i = 0; i < v->n && i < 5; i++) { snprintf(k->arte[i], 512, "%s", v->it[i].poster); k->n = i + 1; } }
static int indiceMot(int tipo) { for (int i = 0; i < Ho.nM; i++) if (Ho.m[i].tipo == tipo) return i; return -1; }
// Vagas para fileira nova: as do Sense tem teto e as da Home tambem. Cheia, a proposta nao promete.
static int hoVagas(void) { const int u = FAROL_USR_FIL_MAX - farol_fileira_usuario_n(), h = CAT_FIL_MAX - cat_n_fileiras(); return seguro_perfil_ativo() ? 0 : u < h ? u : h; }
static int hoMotivos(int pf) {
  static UsoHome u; static DiarioEntrada e[200]; static char vis[80][FIL_CHAVE]; int nV = 0; Motivo *m; const long long ag = (long long)time(NULL); const int nd = diario_por_periodo(pf, ag - 30 * 86400LL, ag + 1, e, 200);
  int vagas = hoVagas(); memset(&Ho, 0, sizeof Ho); Ho.pf = pf; usofil_ler(&u);
  for (int i = 0; i < fil_n() && nV < 80; i++) if (!fil_linha_oculta(i) && fil_linha_na_home(i) && fil_chave(i)) snprintf(vis[nV++], FIL_CHAVE, "%s", fil_chave(i));
  // 1. A fileira que a pessoa mais abre, longe do comeco.
  { int r = -1; float mv = 4; for (int i = 0; i < nV; i++) { const float v = valor(&u, vis[i]); int pior = 0; if (!strcmp(vis[i], "continue_watching") || v < mv) continue; for (int j = 0; j < i; j++) pior += strcmp(vis[j], "continue_watching") && valor(&u, vis[j]) < v * .5f; if (pior >= 2) { r = i; mv = v; Ho.passos = pior; } }
    if (r >= 0 && (m = motivo(MO_ORDEM))) { const int k = fil_estado_chave(vis[r]) >= 0 ? homefil_indice(vis[r]) : -1; snprintf(Ho.sobe, sizeof Ho.sobe, "%s", vis[r]); snprintf(m->t, sizeof m->t, i18n("Você abre mais %s"), k >= 0 ? fil_titulo(k) : vis[r]); snprintf(m->s, sizeof m->s, i18n("%d vezes nos últimos 30 dias"), (int)(valor(&u, vis[r]) + .5f)); for (int i = 0; i < u.n; i++) if (!strcmp(u.f[i].chave, vis[r])) memcpy(m->dia, u.f[i].dia, sizeof m->dia); } }
  // 2. O gosto que ainda nao tem fileira: o genero do que ela mais terminou, pelo Diario.
  { static struct { char g[48]; int n; char cap[3][512]; int nP; } T[24]; int nT = 0; extern const char *farol_genero_nome(long id);
    for (int i = nd - 1; i >= 0; i--) { const int k = cat_indice_por_imdb(e[i].id); const CatItem *c = k >= 0 ? cat_item(k) : NULL; FarolFicha f; int rep = 0; if (!c || (e[i].flags & DIARIO_F_PARCIAL) || (e[i].nota10 && e[i].nota10 < 7)) continue; for (int j = i + 1; j < nd; j++) rep |= !strcmp(e[j].id, e[i].id); if (rep || !farolficha_ler_item(c, &f)) continue;
      for (int q = 0; q < f.nGenero; q++) { const char *g = farol_genero_nome(f.genero[q]); int t = 0; if (!g || !g[0]) continue; while (t < nT && strcmp(T[t].g, g)) t++; if (t == nT) { if (nT >= 24) continue; memset(&T[nT], 0, sizeof T[0]); snprintf(T[nT++].g, 48, "%s", g); } T[t].n++; if (T[t].nP < 3 && c->poster[0]) snprintf(T[t].cap[T[t].nP++], 512, "%.511s", c->poster); } }
    for (int volta = 0; vagas > 0 && volta < 3 && indiceMot(MO_GOSTO) < 0; volta++) {
      int t = -1; NovaFil *v = &Ho.gosto; for (int q = 0; q < nT; q++) if (T[q].n >= 3 && T[q].nP >= 2 && (t < 0 || T[q].n > T[t].n)) t = q;
      if (t < 0) break;
      memset(v, 0, sizeof *v); for (int i = 0; i < cat_n() && v->n < FAROL_USR_FIL_ITENS; i++) { const CatItem *c = cat_item(i); if (c && temGenero(c, T[t].g)) usrDe(v, c); }
      if (v->n >= 6 && (m = motivo(MO_GOSTO))) { snprintf(v->titulo, sizeof v->titulo, i18n("%s para você"), T[t].g); snprintf(m->t, sizeof m->t, i18n("Você gosta de %s."), T[t].g); semPonto2(m->t); snprintf(m->s, sizeof m->s, i18n("Você terminou %d em 30 dias"), T[t].n); m->nP = T[t].nP; memcpy(m->p, T[t].cap, sizeof m->p); vagas--; } else { v->n = 0; T[t].n = 0; }
    } }
  // 3. As noites de semana.
  { int min[7] = { 0 }, noites[7] = { 0 }, ult = -1, soma = 0, k = 0;
    for (int i = 0; i < nd; i++) { struct tm tm; time_t t = (time_t)(e[i].quando - 5 * 3600); int d, dia; if ((e[i].flags & (DIARIO_F_IMPORTADO | DIARIO_F_DATA_APROX)) || e[i].seg <= 0) continue; localtime_r(&t, &tm); d = (tm.tm_wday + 6) % 7; dia = tm.tm_yday; min[d] += e[i].seg / 60; if (dia != ult) noites[d]++; ult = dia; }
    for (int d = 0; d < 4; d++) if (noites[d]) { soma += min[d]; k += noites[d]; }
    if (vagas > 0 && k >= 5 && soma / k <= 100) { NovaFil *v = &Ho.tempo; for (int i = 0; i < cat_n() && v->n < FAROL_USR_FIL_ITENS; i++) { const CatItem *c = cat_item(i); const int q = c && !strcmp(c->tipo, "movie") ? farolacha_minutos_meta(c->meta) : 0; if (q >= 60 && q <= 100) usrDe(v, c); }
      if (v->n >= 6 && (m = motivo(MO_TEMPO))) { snprintf(v->titulo, sizeof v->titulo, i18n("Filmes de até %d min"), 100); snprintf(m->t, sizeof m->t, "%s", i18n("Suas noites de semana são curtas")); snprintf(m->s, sizeof m->s, i18n("Cerca de %d min"), soma / k); for (int d = 0; d < 7; d++) m->dia[d] = noites[d] ? (float)min[d] / (float)noites[d] : 0; } else v->n = 0; } }
  // 4. Cenas ou posteres.
  if (u.nCena >= 10 && u.nPoster >= 10 && u.segPoster > 0 && u.segCena / (float)u.nCena >= 2 * u.segPoster / (float)u.nPoster) {
    int r = -1; float mv = 0; for (int i = 0; i < nV; i++) { const float v = valor(&u, vis[i]); const int t = fil_tipo(vis[i]); if (v > mv && strcmp(vis[i], Ho.sobe) && !fixa(vis[i]) && (t == FIL_TIPO_AUTO || t == FIL_TIPO_CARTAZ)) { mv = v; r = i; } }
    if (r >= 0 && (m = motivo(MO_CENA))) { const CatFileira *q = filCat(vis[r]); snprintf(Ho.cena, sizeof Ho.cena, "%s", vis[r]); snprintf(m->t, sizeof m->t, "%s", i18n("Você olha mais as cenas")); snprintf(m->s, sizeof m->s, i18n("%d vezes mais tempo que nos pôsteres"), (int)(u.segCena / (float)u.nCena / (u.segPoster / (float)u.nPoster) + .5f)); for (int i = 0; q && i < q->n && !m->nP; i++) { const CatItem *c = cat_item(q->ini + i); if (c && c->poster[0] && c->backdrop[0]) { snprintf(m->p[0], 512, "%.511s", c->poster); snprintf(m->p[1], 512, "%s", c->backdrop); m->nP = 2; } } } }
  // 5. O destaque que ninguem abre.
  if (u.destaqueVisto >= 10 && u.destaqueAberto < 1 && strcmp(fil_hero_fonte(), "farol_gosto1") && filCat("farol_gosto1") && (m = motivo(MO_DESTAQUE))) { const CatFileira *q = filCat("farol_gosto1"); snprintf(m->t, sizeof m->t, "%s", i18n("Você não abre o destaque")); snprintf(m->s, sizeof m->s, i18n("Nenhuma vez em %d noites"), u.noites); for (int i = 0; q && i < q->n && m->nP < 1; i++) { const CatItem *c = cat_item(q->ini + i); if (c && c->backdrop[0]) snprintf(m->p[m->nP++], 512, "%s", c->backdrop); } }
  // 6. O que so ocupa lugar.
  if (u.noites >= 14) { for (int i = 1; i < nV && Ho.nG < HG_MAX; i++) if (!fixa(vis[i]) && valor(&u, vis[i]) < .3f) snprintf(Ho.guarda[Ho.nG++], FIL_CHAVE, "%s", vis[i]);
    if (Ho.nG && (m = motivo(MO_GUARDAR))) { snprintf(m->t, sizeof m->t, "%s", i18n("Fileiras que você nunca abre")); snprintf(m->s, sizeof m->s, i18n("Nenhuma vez em %d noites"), u.noites); for (int g = 0; g < Ho.nG && m->nP < 3; g++) { const CatFileira *q = filCat(Ho.guarda[g]); const CatItem *c = q && q->n ? cat_item(q->ini) : NULL; if (c && c->poster[0]) snprintf(m->p[m->nP++], 512, "%.511s", c->poster); } } else Ho.nG = 0; }
  if (!Ho.nM) return 0;
  // A Home nova, em ate oito linhas: o destaque, o que muda e as vizinhas.
  { Item8 *k = &Ho.i[Ho.nI++]; const CatFileira *q = filCat("farol_gosto1"); k->mot = indiceMot(MO_DESTAQUE); k->largo = 1; k->hoje = 0; snprintf(k->tit, sizeof k->tit, "%s", i18n("Destaque")); snprintf(k->desc, sizeof k->desc, "%s", i18n("Mostra o que o Sense escolhe para você")); snprintf(k->tag, sizeof k->tag, "%s", i18n("Para você")); artesDe(k, k->mot >= 0 ? q : cat_n_fileiras() ? cat_fileira(0) : NULL); if (k->n > 1) k->n = 1; }
  const int temG = indiceMot(MO_GUARDAR) >= 0;
  { static char ord[84][FIL_CHAVE]; int nO = 0, sobra; const int mT = Ho.tempo.n ? indiceMot(MO_TEMPO) : -1, mG = Ho.gosto.n ? indiceMot(MO_GOSTO) : -1;
    // A ordem nova: Continuar, a fileira das noites curtas, a que sobe, a do gosto, e as demais.
    snprintf(ord[nO++], FIL_CHAVE, "continue_watching"); if (mT >= 0) snprintf(ord[nO++], FIL_CHAVE, "+tempo"); if (Ho.sobe[0]) snprintf(ord[nO++], FIL_CHAVE, "%s", Ho.sobe); if (mG >= 0) snprintf(ord[nO++], FIL_CHAVE, "+gosto");
    for (int v = 0; v < nV; v++) { int g = !strcmp(vis[v], "continue_watching") || !strcmp(vis[v], Ho.sobe); for (int i = 0; i < Ho.nG; i++) g |= !strcmp(Ho.guarda[i], vis[v]); if (!g) snprintf(ord[nO++], FIL_CHAVE, "%s", vis[v]); }
    sobra = HI_MAX - temG - Ho.nI; for (int i = 0; i < nO; i++) sobra -= ord[i][0] == '+' || !strcmp(ord[i], Ho.sobe) || !strcmp(ord[i], Ho.cena);
    for (int i = 0; i < nO && Ho.nI < HI_MAX - temG; i++) {
      const char *ch = ord[i]; const int sobe = !strcmp(ch, Ho.sobe), cn = !strcmp(ch, Ho.cena); Item8 *k; const CatFileira *q; int fi;
      if (!strcmp(ch, "+tempo")) { itemNovo(Ho.tempo.titulo, &Ho.tempo, mT, i18n("Cabe na noite de hoje")); continue; }
      if (!strcmp(ch, "+gosto")) { itemNovo(Ho.gosto.titulo, &Ho.gosto, mG, i18n("Só o que você ainda não viu")); continue; }
      if (!(q = filCat(ch)) || (!sobe && !cn && sobra-- <= 0)) continue;
      k = &Ho.i[Ho.nI++]; fi = homefil_indice(ch); k->mot = sobe ? indiceMot(MO_ORDEM) : cn ? indiceMot(MO_CENA) : -1; k->vira = cn && !sobe; k->largo = !strcmp(ch, "continue_watching") || fil_tipo(ch) == FIL_TIPO_LARGA; snprintf(k->chave, sizeof k->chave, "%s", ch); snprintf(k->tit, sizeof k->tit, "%s", fi >= 0 && fil_titulo(fi) ? fil_titulo(fi) : q->titulo); k->hoje = 1; for (int j = 0; j < nV; j++) if (!strcmp(vis[j], ch)) k->hoje = j + 1; artesDe(k, q);
      if (sobe) { snprintf(k->desc, sizeof k->desc, "%s", i18n("Vai para o começo da Home")); snprintf(k->tag, sizeof k->tag, i18n("Sobe %d"), Ho.passos); } else if (cn) { snprintf(k->desc, sizeof k->desc, "%s", i18n("A mesma fileira, agora em cenas")); snprintf(k->tag, sizeof k->tag, "%s", i18n(fil_tipo_rotulo(FIL_TIPO_LARGA))); }
    } }
  if (temG && Ho.nI < HI_MAX) { Item8 *k = &Ho.i[Ho.nI++]; size_t L = 0; k->mot = indiceMot(MO_GUARDAR); k->guarda = 1; k->hoje = 99; snprintf(k->tit, sizeof k->tit, "%s", i18n("Guardadas")); for (int g = 0; g < Ho.nG && L < 90; g++) { const int i = homefil_indice(Ho.guarda[g]); L += (size_t)snprintf(k->desc + L, sizeof k->desc - L, "%s%s", g ? ", " : "", i >= 0 && fil_titulo(i) ? fil_titulo(i) : ""); artesDe(k, filCat(Ho.guarda[g])); } snprintf(k->tag, sizeof k->tag, "%d", Ho.nG); }
  return Ho.nM;
}
static int hoPronta(int pf) { desLer(pf); UsoHome *u = malloc(sizeof *u); int r = 0; if (Des.vale && (long long)time(NULL) - Des.quando < 86400) { free(u); return 1; } if (u) { usofil_ler(u); r = u->noites >= 14 && !hoPassou(pf); free(u); } return r && hoMotivos(pf) > 0; }
static int apagado(const Item8 *k) { return k->mot >= 0 && Ho.m[k->mot].off; }
static int hoAbrir(void) {
  desLer(perfil());
  // Aceita ha menos de um dia: a mesma pagina serve para voltar atras.
  const int feito = Des.vale && (long long)time(NULL) - Des.quando < 86400;
  if (!(feito && Ho.nM && Ho.pf == perfil()) && !hoMotivos(perfil()) && !feito) return 0;
  Ho.feito = feito;
  Ho.f = Ho.feito ? Ho.nM : 0; Ho.vai = 0; Ho.tF = 0;
  { int h = 0; for (int i = 0; i < Ho.nI; i++) { Item8 *k = &Ho.i[i]; int ord = 0; for (int j = 0; j < Ho.nI; j++) ord += Ho.i[j].hoje >= 0 && Ho.i[j].hoje < k->hoje; k->y.x = 212 + (float)ord * 92; k->h.x = k->novo ? 0 : 80; k->o.x = 0; k->r.x = k->largo ? 1.78f : .667f; k->l.x = 0; k->y.v = k->h.v = k->o.v = k->r.v = k->l.v = 0; h += !k->novo; } (void)h; }
  for (int i = 0; i < HM_MAX; i++) { Ho.mx[i].x = -60; Ho.mx[i].v = 0; }
  return 1;
}
static void hoAplicar(void) {   // a criacao e a estrita: sem vaga, nada da pessoa sai para a nova entrar
  memset(&Des, 0, sizeof Des); Des.local = fil_tem_ordem(); Des.n = fil_copiar_chaves(Des.ordem, HO_ORDEM);
  // De baixo para cima: cada uma entra logo depois de Continuar assistindo.
  { const int m = indiceMot(MO_CENA); if (m >= 0 && !Ho.m[m].off) { snprintf(Des.estilo, sizeof Des.estilo, "%s", Ho.cena); Des.tipo = fil_tipo(Ho.cena); fil_definir_tipo(Ho.cena, FIL_TIPO_LARGA); } }
  for (int q = 0; q < 2; q++) { if (q) { const int o = indiceMot(MO_ORDEM); if (o >= 0 && !Ho.m[o].off) fil_mover_apos(Ho.sobe, "continue_watching"); } const NovaFil *v = q ? &Ho.tempo : &Ho.gosto; const int m = indiceMot(q ? MO_TEMPO : MO_GOSTO); char ch[FIL_CHAVE] = ""; if (m < 0 || Ho.m[m].off || !v->n) continue; if (farol_fileira_usuario_criar_estrito(v->titulo, NULL, v->it, v->n, ch, sizeof ch, NULL) == FAROL_USR_OK && ch[0]) { snprintf(Des.nova[Des.nN++], FIL_CHAVE, "%s", ch); if (homefil_indice(ch) < 0) fil_registrar(ch, v->titulo, "", "", v->n); fil_mover_apos(ch, "continue_watching"); } }
  { const int m = indiceMot(MO_GUARDAR); if (m >= 0 && !Ho.m[m].off) for (int g = 0; g < Ho.nG; g++) if (homefil_ocultar(Ho.guarda[g])) snprintf(Des.escondeu[Des.nE++], FIL_CHAVE, "%s", Ho.guarda[g]); }
  { const int m = indiceMot(MO_DESTAQUE); if (m >= 0 && !Ho.m[m].off) { Des.temHero = 1; snprintf(Des.hero, sizeof Des.hero, "%s", fil_hero_fonte()); fil_definir_hero_fonte("farol_gosto1"); } }
  Des.vale = 1; Des.pf = Ho.pf; Des.quando = (long long)time(NULL); hoMarcar(Ho.pf); desGravar();
  printf("[sense] Sua Home aplicada: novas=%d guardadas=%d estilo=%d destaque=%d\n", Des.nN, Des.nE, Des.estilo[0] != 0, Des.temHero); fflush(stdout);
}
int sensepag_pode_desfazer(void) { return Des.vale; }
int sensepag_desfazer(void) {
  if (!Des.vale || Des.pf != perfil()) return 0;
  for (int i = 0; i < Des.nN; i++) farol_fileira_usuario_remover(Des.nova[i]);
  for (int i = 0; i < Des.nE; i++) fil_mostrar(Des.escondeu[i]);
  fil_repor_ordem((const char (*)[FIL_CHAVE])Des.ordem, Des.n, Des.local); if (Des.estilo[0]) fil_definir_tipo(Des.estilo, Des.tipo);
  if (Des.temHero) fil_definir_hero_fonte(Des.hero);
  { char a[48]; const int pf = Des.pf; desArq(a, sizeof a, pf); dados_apagar(a); memset(&Des, 0, sizeof Des); Des.pf = pf; }
  Ho.feito = 0; printf("[sense] Sua Home desfeita\n"); fflush(stdout); return 1;
}
static void hoFoco(int l, int c) { (void)l; if (c != Ho.f && c >= (Ho.feito ? Ho.nM : 0) && c < Ho.nM + 2) { Ho.f = c; Ho.tF = 0; } }
static int hoConta(void) { int n = 0; for (int i = 0; i < Ho.nM; i++) n += !Ho.m[i].off; return n; }
static void hoAtiva(int l, int c) {
  hoFoco(l, c);
  if (Ho.f < Ho.nM) { Ho.m[Ho.f].off ^= 1; Ho.tF = 0; return; }
  if (Ho.f == Ho.nM) { if (Ho.feito) sensepag_desfazer(); else if (hoConta()) hoAplicar(); else hoMarcar(Ho.pf); faroldica_regras_atualizadas(); } else if (!Ho.feito) hoMarcar(Ho.pf);
  P.fechando = 1;
}
static void hoTecla(int t) { const int n = Ho.nM; if (t == 'o') { hoAtiva(0, Ho.f); return; } if (t == 'c') { if (!Ho.feito) hoFoco(0, Ho.f >= n ? n - 1 : Ho.f - 1); } else if (t == 'b') { if (Ho.f < n) hoFoco(0, Ho.f + 1); } else if (Ho.f >= n) hoFoco(0, t == 'd' ? n + 1 : n); }
static void provaDias(const float *v, float x, float base, float a) { float mx = 1; for (int i = 0; i < 7; i++) mx = fmaxf(mx, v[i]); static const char *const L[7] = { "Seg", "Ter", "Qua", "Qui", "Sex", "Sáb", "Dom" };
  for (int i = 0; i < 7; i++) { const float h = fmaxf(v[i] / mx * 60, 5); char c[8]; const char *s = i18n(L[i]); size_t k = 1; while (s[k] && ((unsigned char)s[k] & 0xC0) == 0x80) k++; if (k > 7) k = 7; memcpy(c, s, k); c[k] = 0; const GfxRect r = { x + (float)i * 23, base - h, 17, h }; if (v[i] / mx > .3f) luz(r, 5, 0, a); else cor(r, 5, NV_C_SENSE_BRANCO_20, a); tx(TXT_G14B, c, r.x + 8.5f, base + 12, EM_MEIO, 24, NV_C_GLASS_FG_88, a); } }
static void hoDesenhar(float a) {
  const int n = Ho.nM; const Motivo *mf = Ho.f < n ? &Ho.m[Ho.f] : NULL; int nab = 0, vis = 0; float y = 212, x; char b[96]; const float alt = Ho.nM > 4 ? 128 : 134, passo = alt + 14;
  Ho.tF += P.dt; if (P.t > .42f || red()) Ho.vai = 1;
  fundo(NULL, a); cabecalho(i18n("Sua Home do seu jeito"), Ho.feito ? i18n("Nada é apagado. Dá para desfazer.") : i18n("O que eu notei em 30 dias, e o que cada coisa muda."), a);
  for (int i = 0; i < n; i++) {
    const Motivo *m = &Ho.m[i]; const int on = P.t > (float)i * .06f || red(); const float f = modal21_foco(&Ho, i, i == Ho.f), px = 120 + ate(&Ho.mx[i], on ? 0 : -60, 10), py = 212 + (float)i * passo, o = a * lim(1 + (px - 120) / 60) * (m->off ? .55f : 1); const GfxRect r = { px, py, 560, alt }; const float dx = px + 560 - 22;
    cor(r, 24, NV_C_SENSE_MOTIVO, o); if (f > .01f) { cor(r, 24, NV_C_SENSE_MOTIVO_FOCO, o * f); gfx_sense_aro(r, 24, 3, o * f); } else gfx_anel(r, 24 / r.h, 1, 1, 1, 1, .08f * o);
    { const GfxRect k = { px + 22, py + (alt - 32) * .5f, 32, 32 }; if (m->off) gfx_anel(k, .5f, 2, 1, 1, 1, .4f * o); else { luz(k, 16, 0, o); gfx_icone((GfxRect){ k.x + 6, k.y + 6, 20, 20 }, "aj_check", .07f, .075f, .1f, o); } }
    { const float h = txt_bloco_corta_bruto(TXT_G23B, m->t, 0, 0, 0, 0, 0, 262, 29, 0, 2), ty = py + (alt - h - 32) * .5f; txt_bloco_corta_bruto(TXT_G23B, m->t, 243, 242, 239, px + 72, ty, 262, 29, o, 2); tx(TXT_G18M, m->s, px + 72, ty + h + 18, EM_ESQ, 286, NV_C_GLASS_FG_88, o); }
    if (m->tipo == MO_ORDEM || m->tipo == MO_TEMPO) provaDias(m->dia, dx - 155, py + alt - 40, o);
    else if (m->tipo == MO_CENA && m->nP == 2) { capa(m->p[0], (GfxRect){ dx - 163, py + (alt - 75) * .5f, 50, 75 }, 7, o * .4f); capa(m->p[1], (GfxRect){ dx - 106, py + (alt - 60) * .5f, 106, 60 }, 8, o); }
    else if (m->tipo == MO_DESTAQUE && m->nP) capa(m->p[0], (GfxRect){ dx - 124, py + (alt - 70) * .5f, 124, 70 }, 8, o);
    else for (int k = 0; k < m->nP; k++) capa(m->p[k], (GfxRect){ dx - (float)(m->nP - k) * 57 + 7, py + (alt - 75) * .5f, 50, 75 }, 7, o * (m->tipo == MO_GUARDAR ? .4f : 1));
    if (!Ho.feito) ponteiro_alvo(px, py, 560, alt, hoFoco, hoAtiva, 0, i);
  }
  // As linhas da Home: as que o motivo em foco muda se abrem, as outras encolhem.
  for (int i = 0; i < Ho.nI; i++) { const Item8 *k = &Ho.i[i]; vis += !(k->novo && apagado(k)); nab += Ho.vai && mf && !mf->off && k->mot == Ho.f; }
  const float aberto = nab > 1 ? 176 : nab ? 204 : 0, fech = fminf((716 - (float)(vis - 1) * 10 - aberto * (float)nab) / (float)(vis - nab > 0 ? vis - nab : 1), 96);
  for (int i = 0; i < Ho.nI; i++) {
    Item8 *k = &Ho.i[i]; const int ap = apagado(k), some = k->novo && ap, ab = Ho.vai && mf && !mf->off && k->mot == Ho.f;
    if (Ho.vai) { ate(&k->h, some ? 0 : ab ? aberto : fech, W0); ate(&k->y, y, W0); ate(&k->o, some || (k->novo && P.t < .8f && !red()) ? 0 : 1, 10); if (!some) y += (ab ? aberto : fech) + 10; } else ate(&k->o, k->novo ? 0 : 1, 10);
    ate(&k->l, ab ? 1 : 0, 12); ate(&k->r, k->largo || (k->vira && !ap && Ho.vai) ? 1.78f : .667f, W0);
  }
  for (int i = 0; i < Ho.nI; i++) {
    const Item8 *k = &Ho.i[i]; const float l = k->l.x, h = k->h.x, o = a * k->o.x, X = 824; const GfxRect r = { X, k->y.x, 976, h }; const int ap = apagado(k); if (o < .01f || h < 12) continue;
    cor(r, 18, NV_C_SENSE_LINHA, o); if (l > .01f) { cor(r, 18, NV_C_SENSE_LINHA_FOCO, o * l); } gfx_anel(r, 18 / r.h, 1, GFX_TOK_RGB(NV_C_SENSE_GELO), (.07f + .45f * l) * o);
    GfxRecorteAnt rec = gfx_recorte_dentro(r.x, r.y, r.w, r.h);
    tx(TXT_G23B, k->tit, X + 26, r.y + h * .5f - 62 * l, EM_ESQ, l > .5f ? 400 : 254, NV_C_GLASS_FG, o);
    if (l > .01f && k->desc[0]) txt_bloco_corta_bruto(TXT_G18M, k->desc, 226, 225, 222, X + 26, r.y + h * .5f - 40, 360, 25, o * l, 2);
    { TxtLinha t = txt_linha_corta_bruta(TXT_G16B, ap || !k->tag[0] ? i18n("Como hoje") : k->tag, 255, 255, 255, 255, 170); const float w = (float)t.w + 28, tX = X + 290 - 264 * l, tY = r.y + anim_mistura(h * .5f - 17, h - 52, l), q = anim_mistura(.86f, .07f, l); const GfxRect g = { tX, tY, w, 34 }; cor(g, 17, NV_C_SENSE_BRANCO_08, o * (1 - l)); luz(g, 17, 0, o * l); txt_desenhar_tom(t, tX + 14, tY + (34 - (float)t.h) * .5f, q, q, q, o); }
    x = X + 476; { const float ph = fmaxf(h - 24 - 8 * l, 8), pw = ph * k->r.x, c = lim((k->r.x - .667f) / 1.1f); for (int j = 0; j < k->n && x < X + 976; j++) { const float cai = k->novo && k->mot == Ho.f && !red() ? suave((Ho.tF - .34f - (float)j * .07f) / .5f) : 1, py = r.y + (h - ph) * .5f - (1 - cai) * 46, op = o * (.62f + .38f * l) * (k->guarda ? .5f : 1) * cai; const GfxRect g = { x, py, pw, ph };
      if (c < .99f) capa(k->arte[j], g, 6 + 6 * l, op); if (c > .01f) capa(k->cena[j][0] ? k->cena[j] : k->arte[j], g, 6 + 6 * l, op * c); if (k->novo && l > .1f) gfx_sense_aro(g, 6 + 6 * l, 2, o * l * cai); x += pw + 10; } }
    gfx_recorte_voltar(rec);
  }
  if (mf && !mf->off && Ho.vai) { static float q[GFX_FIO_MAX * 2]; const float y0 = 212 + (float)Ho.f * passo + alt * .5f, p = red() ? 1 : suave((Ho.tF - .1f) / .55f); for (int i = 0; i < Ho.nI; i++) if (Ho.i[i].mot == Ho.f) { int k = 0; const float y1 = Ho.i[i].y.x + Ho.i[i].h.x * .5f; cub(q, &k, 680, y0, 760, y0, 744, y1, 824, y1, 40); gfx_sense_fio(q, k, 2.4f, 4, p, p, p < 1 ? .95f : 0, a); if (p >= 1) cor((GfxRect){ 819, y1 - 5, 10, 10 }, 5, 0xFFFFFFFFu, a); } if (p > 0) cor((GfxRect){ 675, y0 - 5, 10, 10 }, 5, NV_C_SENSE_GELO, a); }
  { const int c = hoConta(); float w; if (Ho.feito) snprintf(b, sizeof b, "%s", i18n("Desfazer tudo")); else if (c) snprintf(b, sizeof b, "%s", i18n("Usar esta Home")); else snprintf(b, sizeof b, "%s", i18n("Deixar como está"));
    w = botao(Ho.feito ? "aj_undo-2" : "aj_check", b, 120, 950, 64, modal21_foco(&Ho, 20, Ho.f == n), a, 0, n, hoFoco, hoAtiva); botao(NULL, i18n(Ho.feito ? "Fechar" : "Agora não"), 120 + w + 20, 950, 64, modal21_foco(&Ho, 21, Ho.f == n + 1), a, 0, n + 1, hoFoco, hoAtiva);
    tx(TXT_G20M, mf ? i18n(mf->off ? "OK traz esta mudança de volta" : "OK deixa esta mudança de fora") : i18n("Nada é apagado. Dá para desfazer."), 1800, 982, EM_DIR, 700, NV_C_GLASS_FG_88, a); }
}
