// O SENSE NO DESCANSO. Ver sensedesc.h. A geometria e a do prototipo (cena 7), em 1920x1080.
#include "agenda.h"
#include "plrui.h"
#include "sensedesc.h"
#include "seguro.h"
#define DS_MAX   20
#define DS_AL    7
#define DS_NO    26
#define DS_LUZ   2.7f     // o fio se desenha
#define DS_ABRE  1.9f     // a cena abre
#define DS_FICA  13.5f
#define DS_FECHA 1.5f
#define DS_CEU   4.2f
#define DS_ESPERA 6.0f    // sem a arte, quanto esperar no escuro antes de pular
enum { DS_FIO = 1, DS_PAUSA, DS_NOVA, DS_CURTO, DS_FINAL, DS_MELHOR, DS_ESTREIA, DS_ANO, DS_CEU_T };
typedef struct {
  Tit t; int tipo, T, E, tocar, lado, n, k, nota; float p; char frase[220], meta[160], ok[80], a[24], b[64], m[24];
  union { FarolFio fio; struct { char poster[512]; int nota; } al[DS_AL]; } u;
} DsCena;
static struct { DsCena c[DS_MAX]; int n, ord[DS_MAX + DS_MAX / 5 + 1], no, pos, cinco[5], f, ativo; unsigned sem; float t, espera, foco[5]; } Ds;
// O desenho da vez: a polilinha do fio, os nos em que cada peca se acende e onde a luz para.
static struct { float o[GFX_FIO_MAX * 2], em[DS_NO], no[DS_NO][2], fim[2]; int n, nn; } Dq;

static unsigned dsRnd(unsigned *e) { *e = *e * 1664525u + 1013904223u; return *e >> 8; }
// ---------------------------------------------------------------- de onde vem --
static DsCena *dsNova(int tipo, const char *id, const char *ct, int max) {
  DsCena *c = &Ds.c[Ds.n]; int ja = 0;
  if (Ds.n >= DS_MAX || !id || !id[0] || !faroldica_permitido(id, ct) || farolsinal_recusado_imdb(id)) return NULL;
  for (int i = 0; i < Ds.n; i++) { if (!strcmp(Ds.c[i].t.imdb, id)) return NULL; ja += Ds.c[i].tipo == tipo; }
  if (ja >= max) return NULL;
  memset(c, 0, sizeof *c); deId(&c->t, id, !strcmp(ct, "series"));
  if (!c->t.nome[0] || !c->t.fundo[0]) return NULL;
  for (int i = 0; i < Ds.n; i++) if (!strcmp(Ds.c[i].t.nome, c->t.nome) && !strcmp(Ds.c[i].t.tipo, c->t.tipo)) return NULL;   // o mesmo titulo por outro id
  c->tipo = tipo; c->tocar = 1; snprintf(c->ok, sizeof c->ok, "%s", i18n("Reproduzir")); Ds.n++;
  return c;
}
static void dsEp(char *d, size_t n, int T, int E) { snprintf(d, n, i18n("T%d E%d"), T, E); }
static void dsFimAs(char *d, size_t n, int min) {   // "1 h 56 · Termina às 23:29"
  char h[8], q[24], f[64]; hora(h, sizeof h, (long long)time(NULL) + min * 60); duracao(q, sizeof q, min); snprintf(f, sizeof f, i18n("Termina às %s"), h); snprintf(d, n, "%s \xc2\xb7 %s", q, f);
}
static void dsHa(char *d, size_t n, int dias) {
  if (dias == 1) snprintf(d, n, "%s", i18n("há 1 dia")); else if (dias < 7) snprintf(d, n, i18n("há %d dias"), dias);
  else if (dias < 14) snprintf(d, n, "%s", i18n("há 1 semana")); else snprintf(d, n, i18n("há %d semanas"), dias / 7);
}
static void dsMontarCenas(int pf) {
  const time_t ag = time(NULL); struct tm tm; int restaNoite, testes = 0; localtime_r(&ag, &tm); restaNoite = 24 * 60 - (tm.tm_hour * 60 + tm.tm_min); Ds.n = 0;
  // Onde parou: o minuto exato, de quem ainda tem o que ver.
  { static ProgRegistro pr[64]; const int np = prog_ler(pr, 64);
    for (int i = 0; i < np; i++) {
      const int seg = (int)pr[i].posSeg, falta = (int)((pr[i].durSeg - pr[i].posSeg) / 60) + 1, dias = (int)((ag - pr[i].lastWatchedMs / 1000) / 86400); DsCena *c;
      if (pr[i].durSeg < 600 || seg < 120 || pr[i].posSeg > pr[i].durSeg * .92 || !pr[i].lastWatchedMs || dias > 120 || dias < 0) continue;
      if (!(c = dsNova(DS_PAUSA, pr[i].contentId, pr[i].tipo, 3))) continue;
      c->p = (float)(pr[i].posSeg / pr[i].durSeg); c->T = pr[i].temporada; c->E = pr[i].episodio;
      if (seg >= 3600) snprintf(c->a, sizeof c->a, "%d:%02d:%02d", seg / 3600, seg / 60 % 60, seg % 60); else snprintf(c->a, sizeof c->a, "%d:%02d", seg / 60, seg % 60);
      snprintf(c->b, sizeof c->b, i18n("%d min restantes"), falta);
      if (dias > 0) { char h[48]; dsHa(h, sizeof h, dias); snprintf(c->frase, sizeof c->frase, i18n("Você parou bem aqui, %s"), h); } else snprintf(c->frase, sizeof c->frase, "%s", i18n("Você parou bem aqui"));
      if (c->E > 0) dsEp(c->meta, sizeof c->meta, c->T, c->E); else dsFimAs(c->meta, sizeof c->meta, falta);
      snprintf(c->ok, sizeof c->ok, "%s", i18n("Retomar"));
    } }
  // Temporada nova e reta final: a mesma resposta dos cards do Sense.
  { SenseFato sf[SF_MAX]; const int n = sensefatos_ler(pf, sf, SF_MAX);
    for (int i = 0; i < n; i++) {
      DsCena *c; char ep[32];
      if (!(c = dsNova(sf[i].tipo == SF_TEMPORADA ? DS_NOVA : DS_FINAL, sf[i].imdb, "series", 2))) continue;
      c->T = sf[i].temporada; c->E = sf[i].episodio; dsEp(ep, sizeof ep, c->T, c->E); snprintf(c->ok, sizeof c->ok, "%s %s", i18n("Reproduzir"), ep);
      if (c->tipo == DS_NOVA) {   // os episodios vistos da anterior, contados no Diario
        static DiarioEntrada e[200]; const int m = diario_por_titulo(pf, c->t.imdb, e, 200); unsigned long long visto = 0;
        for (int j = 0; j < m; j++) if (e[j].temporada == c->T - 1 && e[j].episodio > 0 && e[j].episodio < 64) visto |= 1ull << e[j].episodio;
        while (visto) { c->n += (int)(visto & 1); visto >>= 1; }
        if (c->n < 3) { Ds.n--; continue; }
        if (c->n > 16) c->n = 16;
        snprintf(c->frase, sizeof c->frase, i18n("A temporada %d chegou"), c->T); snprintf(c->meta, sizeof c->meta, i18n("Você já viu a temporada %d"), c->T - 1);
      } else {
        c->n = sf[i].total; c->k = sf[i].faltam; if (c->n > 24) c->n = 24; if (c->k < 1 || c->k >= c->n) { Ds.n--; continue; }
        if (c->k == 1) snprintf(c->frase, sizeof c->frase, "%s", i18n("Falta um episódio para o fim")); else snprintf(c->frase, sizeof c->frase, i18n("Faltam %d episódios para o fim"), c->k);
        snprintf(c->meta, sizeof c->meta, "%s", ep);
      }
    } }
  // Ha um ano (ou mais), nesta semana: filme com data de verdade.
  for (int anos = 1; anos <= 5; anos++) {
    static DiarioEntrada e[60]; struct tm q = tm; time_t m; int n; q.tm_year -= anos; q.tm_isdst = -1; m = mktime(&q); n = diario_por_periodo(pf, (long long)m - 3 * 86400, (long long)m + 3 * 86400, e, 60);
    for (int i = 0; i < n; i++) {
      DiarioTitulo dt; DsCena *c; int nota;
      if (e[i].tipo != DIARIO_FILME || (e[i].flags & (DIARIO_F_DATA_APROX | DIARIO_F_PARCIAL))) continue;
      nota = diario_titulo(pf, e[i].id, &dt) ? dt.nota10 : e[i].nota10; if (nota && nota < 7) continue;
      if (!(c = dsNova(DS_ANO, e[i].id, "movie", 2))) continue;
      c->nota = nota; if (anos == 1) snprintf(c->frase, sizeof c->frase, "%s", i18n("Há um ano, nesta semana")); else snprintf(c->frase, sizeof c->frase, i18n("Há %d anos, nesta semana"), anos);
      if (nota) snprintf(c->meta, sizeof c->meta, i18n("Você deu nota %d"), nota); else snprintf(c->meta, sizeof c->meta, "%s", i18n("Você assistiu"));
      snprintf(c->ok, sizeof c->ok, "%s", i18n("Ver de novo"));
    } }
  // Estreia nos proximos seis dias.
  if (agenda_n() == 0) agenda_montar();
  for (int i = 0; i < agenda_n(); i++) {
    const AgItem *a = agenda_lista(i); const int d = a && a->dataProx[0] ? agenda_dias(a->dataProx) : 0; DsCena *c; char q[96];
    if (d < 1 || d > 6 || !a->titulo[0] || !(c = dsNova(DS_ESTREIA, a->imdb, a->temporada > 0 ? "series" : "movie", 2))) continue;
    if (a->fundo[0] && !strncmp(c->t.fundo, "https://images.metahub", 22)) snprintf(c->t.fundo, sizeof c->t.fundo, "%s", a->fundo);
    c->n = d; c->tocar = 0; c->k = tm.tm_wday; if (d == 1) snprintf(c->frase, sizeof c->frase, "%s", i18n("Estreia amanhã")); else snprintf(c->frase, sizeof c->frase, i18n("Faltam %d noites"), d);
{ static const char *const DIA[7] = { "domingo", "segunda-feira", "terça-feira", "quarta-feira", "quinta-feira", "sexta-feira", "sábado" };
      snprintf(q, sizeof q, i18n("%s, %d de %s"), i18n(DIA[(tm.tm_wday + d) % 7]), agenda_dia(a->dataProx), i18n(agenda_mes_nome(agenda_mes(a->dataProx)))); }
    if (a->temporada > 0 && a->episodio > 0) { char ep[32]; dsEp(ep, sizeof ep, a->temporada, a->episodio); snprintf(c->meta, sizeof c->meta, "%s \xc2\xb7 %s", ep, q); } else snprintf(c->meta, sizeof c->meta, "%s", q);
    snprintf(c->ok, sizeof c->ok, "%s", i18n("Detalhes"));
  }
  // A melhor nota da lista: so com quatro para comparar, e a ultima e a mais alta.
  { int v[DS_AL], n = 0, m = -1;
    for (int i = 0; i < cat_n(); i++) {
      const CatItem *c = cat_item(i); int j, rep = 0;
      if (!c || !c->naLista || c->nota < 10 || c->nota > 99 || !c->poster[0] || cat_visto(c) || c->progresso > 0) continue;
      for (j = 0; j < n; j++) rep |= !strcmp(cat_item(v[j])->imdb, c->imdb);
      if (rep || (m >= 0 && !strcmp(cat_item(m)->imdb, c->imdb))) continue;
      if (m < 0 || c->nota > cat_item(m)->nota) { if (m >= 0) { if (n < DS_AL - 1) v[n++] = m; else v[i % n] = m; } m = i; } else if (n < DS_AL - 1) v[n++] = i;
    }
    if (n >= 3) { const CatItem *c = cat_item(m); DsCena *d = dsNova(DS_MELHOR, c->imdb, c->tipo, 1);
      if (d) { v[n++] = m; d->n = n; for (int j = 0; j < n; j++) { const CatItem *x = cat_item(v[j]); snprintf(d->u.al[j].poster, sizeof d->u.al[j].poster, "%.*s", (int)sizeof d->u.al[j].poster - 1, x->poster); d->u.al[j].nota = x->nota; }
        snprintf(d->frase, sizeof d->frase, "%s", i18n("A melhor nota da sua lista")); snprintf(d->meta, sizeof d->meta, "%s", c->meta); } } }
  // Das fileiras do Sense: curto (a noite, se acaba antes da meia-noite) e por causa do que viu.
  for (int f = 0; f < cat_n_fileiras(); f++) {
    const CatFileira *q = cat_fileira(f); if (!q || !farol_fileira(q->chave)) continue;
    for (int i = 0; i < q->n; i++) {
      const CatItem *x = cat_item(q->ini + i); DsCena *c; int min; static FarolFio fio; if (!x || !x->imdb[0] || cat_visto(x)) continue;
      min = strcmp(x->tipo, "series") ? farolacha_minutos_meta(x->meta) : 0;
      if (tm.tm_hour >= 18 && min >= 60 && min <= 110 && min < restaNoite - 5 && (c = dsNova(DS_CURTO, x->imdb, x->tipo, 2))) {
        c->p = (float)min / (float)restaNoite; hora(c->a, sizeof c->a, (long long)ag); hora(c->m, sizeof c->m, (long long)ag + min * 60); snprintf(c->b, sizeof c->b, "00:00"); snprintf(c->frase, sizeof c->frase, "%s", i18n("Curto para hoje")); dsFimAs(c->meta, sizeof c->meta, min); continue; }
      if (testes >= 60 || (testes++, !farolfio_de(pf, x, &fio)) || !(c = dsNova(DS_FIO, x->imdb, x->tipo, 6))) continue;
      c->u.fio = fio;
      { const FarolFioProva *pv = &fio.ev[fio.nEv - 1]; size_t L; if (pv->terminou || pv->nota10 < 1) snprintf(c->frase, sizeof c->frase, i18n("Porque você terminou %s."), pv->titulo); else snprintf(c->frase, sizeof c->frase, i18n("Porque você deu %d a %s"), pv->nota10, pv->titulo); L = strlen(c->frase); if (L && c->frase[L - 1] == '.') c->frase[L - 1] = 0; }
      if (min > 0) dsFimAs(c->meta, sizeof c->meta, min); else snprintf(c->meta, sizeof c->meta, "%s", x->meta);
      if (!strcmp(x->tipo, "series")) { c->tocar = 0; snprintf(c->ok, sizeof c->ok, "%s", i18n("Detalhes")); }
    } }
}
static void dsOrdenar(void) {
  int tipo[DS_MAX], o[DS_MAX]; for (int i = 0; i < Ds.n; i++) { tipo[i] = Ds.c[i].tipo; Ds.c[i].lado = (int)(dsRnd(&Ds.sem) % 3u); }
  sensedesc_sortear(tipo, Ds.n, Ds.sem, o); Ds.no = Ds.pos = 0; dsRnd(&Ds.sem);
  // O texto nunca fica duas vezes no mesmo canto (OLED).
  for (int i = 0; i < Ds.n; i++) { if (i && Ds.c[o[i]].lado == Ds.c[o[i - 1]].lado) Ds.c[o[i]].lado = (Ds.c[o[i]].lado + 1) % 3; Ds.ord[Ds.no++] = o[i]; if (i % 5 == 4) Ds.ord[Ds.no++] = -1; }
}

// ------------------------------------------------------------------ o desenho --
static const float *dsIni(int tipo) {
  static const float I[10][2] = { { 0, 0 }, { 170, 900 }, { 96, 300 }, { 96, 300 }, { 440, 1040 }, { 960, 1040 }, { 150, 960 }, { 110, 820 }, { 560, 1040 }, { 120, 900 } }; return I[tipo];
}
static void dsPto(float x, float y) { if (Dq.n < GFX_FIO_MAX) { Dq.o[Dq.n * 2] = x; Dq.o[Dq.n * 2 + 1] = y; Dq.n++; } }
static void dsNo(float x, float y) { if (Dq.nn < DS_NO) { Dq.no[Dq.nn][0] = x; Dq.no[Dq.nn][1] = y; Dq.nn++; } }
static void dsLinhaAlt(const DsCena *c, int i, float *x, float *y) { int mi = 99, ma = 0; for (int j = 0; j < c->n; j++) { if (c->u.al[j].nota < mi) mi = c->u.al[j].nota; if (c->u.al[j].nota > ma) ma = c->u.al[j].nota; } *x = 380 + (float)i * 1160.0f / (float)(c->n - 1); *y = 590 - (ma > mi ? (float)(c->u.al[i].nota - mi) / (float)(ma - mi) : 0) * 330; }
static void dsLua(const DsCena *c, int i, float *x, float *y) { const float n = (float)c->n, g = c->n > 1 ? fminf(270, 1240 / (n - 1)) : 0, u = c->n > 1 ? (float)i / (n - 1) : 1; *x = 960 - g * (n - 1) * .5f + (float)i * g; *y = 640 - 250 * sinf(3.14159f * (.12f + .5f * u)); }
static void dsCeuPos(int i, float *x, float *y) { static const float P[5][2] = { { 330, 610 }, { 650, 330 }, { 960, 590 }, { 1290, 310 }, { 1590, 560 } }; *x = P[i][0]; *y = P[i][1]; }
static void dsTracar(void) {
  const int id = Ds.ord[Ds.pos], tipo = id < 0 ? DS_CEU_T : Ds.c[id].tipo; const DsCena *c = id < 0 ? NULL : &Ds.c[id]; const float *ini = dsIni(tipo), px = ini[0], py = ini[1]; float *o = Dq.o, x, y, ax, ay; int *n = &Dq.n;
  Dq.n = Dq.nn = 0; Ds.f = 0; memset(Ds.foco, 0, sizeof Ds.foco);
  switch (tipo) {
    case DS_FIO: { const int dois = c->u.fio.nEv > 1;
      if (dois) { cub(o, n, px, py, px + 140, py - 190, 310, 600, 520, 470, 34); cub(o, n, 520, 470, 650, 390, 710, 620, 860, 560, 34); } else cub(o, n, px, py, px + 260, py - 190, 660, 700, 860, 560, 60);
      cub(o, n, 860, 560, 970, 516, 1136, 640, 1136, 470, 34); for (int i = 1; i <= 24; i++) { const float t = 3.14159f * (1 + (float)i / 24); dsPto(1220 + 84 * cosf(t), 470 + 84 * sinf(t)); } cub(o, n, 1304, 470, 1304, 580, 1440, 530, 1440, 640, 34);
      dsNo(520, 470); dsNo(860, 560); dsNo(1136, 470); break; }
    case DS_PAUSA: x = 260 + 1400 * c->p; cub(o, n, px, py, px, py + 190, 140, 560, 260, 560, 40); cub(o, n, 260, 560, 260 + (x - 260) * .3f, 560, 260 + (x - 260) * .7f, 560, x, 560, 40); dsNo(260, 560); dsNo(x, 560); break;
    case DS_NOVA: { const float g = fminf(74, 1030.0f / (float)(c->n - 1)), xf = 300 + g * (float)(c->n - 1); cub(o, n, px, py, px, py + 190, 170, 560, 300, 560, 40); cub(o, n, 300, 560, 300 + (xf - 300) * .3f, 560, 300 + (xf - 300) * .7f, 560, xf, 560, 40); cub(o, n, xf, 560, xf + 190, 560, xf + 170, 430, xf + 360, 430, 40); for (int i = 0; i < c->n; i++) dsNo(300 + (float)i * g, 560); dsNo(xf + 360, 430); break; }
    case DS_CURTO: cub(o, n, px, py, px, 980, 440, 900, 440, 840, 20); { const int q = 24 + (int)(80 * c->p); for (int i = 1; i <= q; i++) { const float t = 3.14159f * (1 + c->p * (float)i / (float)q); dsPto(960 + 520 * cosf(t), 840 + 520 * sinf(t)); } } dsNo(440, 840); dsNo(o[*n * 2 - 2], o[*n * 2 - 1]); break;
    case DS_FINAL: cub(o, n, px, py, 960, 950, 900, 750, 960, 750, 16); { const float u = (float)(c->n - c->k) / (float)c->n; for (int i = 1; i <= 120; i++) { const float t = 3.14159f * (.5f + 2 * u * (float)i / 120); dsPto(960 + 250 * cosf(t), 500 + 250 * sinf(t)); } }
      for (int i = 0; i < c->n; i++) { const float t = 3.14159f * (.5f + 2 * (float)(i + 1) / (float)c->n); dsNo(960 + 250 * cosf(t), 500 + 250 * sinf(t)); } break;
    case DS_MELHOR: dsLinhaAlt(c, 0, &ax, &ay); cub(o, n, px, py, px + 70, py - 250, ax - 120, ay + 60, ax, ay, 24); dsNo(ax, ay); for (int i = 1; i < c->n; i++) { dsLinhaAlt(c, i, &x, &y); cub(o, n, ax, ay, (ax + x) * .5f, ay, (ax + x) * .5f, y, x, y, 22); dsNo(x, y); ax = x; ay = y; } break;
    case DS_ESTREIA: { const float g = c->n > 1 ? fminf(270, 1240.0f / (float)(c->n - 1)) : 0; dsLua(c, 0, &ax, &ay); cub(o, n, px, py, px + 120, py - 60, ax - 160, ay + 70, ax, ay, 26); dsNo(ax, ay); for (int i = 1; i < c->n; i++) { dsLua(c, i, &x, &y); cub(o, n, ax, ay, ax + g * .35f, ay - (i == 1 ? 40.0f : 16.0f), x - g * .35f, y + (i == c->n - 1 ? 0.0f : 14.0f), x, y, 26); dsNo(x, y); ax = x; ay = y; } break; }
    case DS_ANO: { const float p0 = 3.14159f * .75f, sx = 960 + 560 * cosf(p0), sy = 500 + 300 * sinf(p0); cub(o, n, px, py, px - 10, py - 90, sx + 70, sy + 62, sx, sy, 18); for (int i = 1; i <= 140; i++) { const float t = p0 + 6.28318f * .985f * (float)i / 140; dsPto(960 + 560 * cosf(t), 500 + 300 * sinf(t)); } dsNo(px, py); for (int i = 1; i < 12; i++) { const float t = p0 + 6.28318f * .985f * (float)i / 12; dsNo(960 + 560 * cosf(t), 500 + 300 * sinf(t)); } break; }
    default: dsCeuPos(0, &ax, &ay); cub(o, n, px, py, px, py - 80, ax - 120, ay + 120, ax, ay, 30); dsNo(ax, ay); for (int i = 1; i < 5; i++) { dsCeuPos(i, &x, &y); cub(o, n, ax, ay, (ax + x) * .5f, ay, (ax + x) * .5f, y, x, y, 36); dsNo(x, y); ax = x; ay = y; } break;
  }
  Dq.fim[0] = o[Dq.n * 2 - 2]; Dq.fim[1] = o[Dq.n * 2 - 1];
  if (tipo == DS_FIO) dsNo(1440, 640);
  // Em que fracao do comprimento a luz passa por cada no.
  { static float s[GFX_FIO_MAX]; s[0] = 0; for (int i = 1; i < Dq.n; i++) s[i] = s[i - 1] + hypotf(o[i * 2] - o[i * 2 - 2], o[i * 2 + 1] - o[i * 2 - 1]);
    for (int k = 0; k < Dq.nn; k++) { float m = 1e9f; int q = 0; for (int i = 0; i < Dq.n; i++) { const float d = hypotf(o[i * 2] - Dq.no[k][0], o[i * 2 + 1] - Dq.no[k][1]); if (d < m) { m = d; q = i; } } Dq.em[k] = fminf(s[Dq.n - 1] > 0 ? s[q] / s[Dq.n - 1] : 0, .96f); } }
  if (id < 0) { int k = 5; for (int i = Ds.pos - 1; i >= 0 && k > 0; i--) if (Ds.ord[i] >= 0) Ds.cinco[--k] = Ds.ord[i]; }
  Ds.t = red() ? DS_LUZ + DS_ABRE * .5f : 0; Ds.espera = 0;
}
static int dsTipo(int pos) { const int id = Ds.ord[pos % Ds.no]; return id < 0 ? DS_CEU_T : Ds.c[id].tipo; }
static void dsIr(int d) {
  Ds.pos += d; if (Ds.pos < 0) Ds.pos = Ds.no - 1;
  if (Ds.pos >= Ds.no) dsOrdenar();
  dsTracar();
}
int sensedesc_entrar(unsigned sem) {
  const int pf = perfil(); Ds.ativo = 0; Ds.sem = sem ^ 0x9e3779b9u; Ds.n = 0;
  if (!farolsinal_recomendar() || seguro_perfil_ativo()) return 0;
  if (NV_TELA_W < 1919 || NV_TELA_H < 1079) return 0;   // a composicao e de TV; celular fica com a vitrine comum
  { const Uint32 t0 = SDL_GetTicks(); dsMontarCenas(pf); printf("[descanso] sense: %d cenas em %u ms, tipos", Ds.n, SDL_GetTicks() - t0); } for (int i = 0; i < Ds.n; i++) printf(" %d", Ds.c[i].tipo); printf("\n"); fflush(stdout);
  if (!Ds.n) return 0;
  Ds.ativo = 1; dsOrdenar(); dsIr(0);
  return Ds.n;
}
void sensedesc_sair(void) { Ds.ativo = 0; }
int  sensedesc_ativo(void) { return Ds.ativo; }
int  sensedesc_tipo(void) { return Ds.ativo ? dsTipo(Ds.pos) : 0; }
static float dsFim(void) { return Ds.ord[Ds.pos] < 0 ? DS_CEU + DS_FICA : DS_LUZ + DS_ABRE + DS_FICA; }
void sensedesc_tecla(int d) {
  if (!Ds.ativo) return;
  if (Ds.ord[Ds.pos] < 0 && Ds.f + d >= 0 && Ds.f + d < 5) { Ds.f += d; Ds.t = fminf(Ds.t, dsFim() - 9.0f); return; }
  dsIr(d);
}
void sensedesc_ok(void) {
  const DsCena *c; int id; if (!Ds.ativo) return;
  // So vale o que a pessoa esta vendo: no escuro, na abertura e no fecho o OK apenas acorda.
  if (Ds.ord[Ds.pos] < 0 ? Ds.t < 1.6f || Ds.t < DS_CEU * .9f * Dq.em[Ds.f] + .3f || Ds.t > dsFim() + .8f : Ds.t < DS_LUZ - .15f + DS_ABRE * .62f + 3 * .34f + .25f || Ds.t > dsFim() - .05f) return;
  id = Ds.ord[Ds.pos] < 0 ? Ds.cinco[Ds.f] : Ds.ord[Ds.pos]; c = &Ds.c[id];
  pedir(c->t.imdb, c->t.tipo, c->t.nome, c->t.poster, c->T, c->E, c->tocar); P.fechando = 0;
  printf("[descanso] sense ok %s tocar=%d\n", c->t.imdb, c->tocar); fflush(stdout);
}
void sensedesc_quadro(float dt) {
  const int id = Ds.ativo ? Ds.ord[Ds.pos] : -1; const float ta = DS_LUZ - .15f; if (!Ds.ativo) return;
  // No fim do fio, sem a arte pronta a luz espera acesa; se ela nao vem, passa adiante.
  if (id >= 0) { const GLuint t = tex_obter_larg(Ds.c[id].t.fundo, 1920); if (Ds.c[id].t.logo[0]) (void)tex_obter_logo_larg(Ds.c[id].t.logo, 560); if (!t && Ds.t + dt >= ta) { Ds.espera += dt; Ds.t = fminf(Ds.t, ta); if (Ds.espera > DS_ESPERA) { printf("[descanso] sense sem arte: %s\n", Ds.c[id].t.imdb); fflush(stdout); dsIr(1); } return; } }
  Ds.t += dt;
  // A arte da proxima vai sendo pedida na metade desta.
  if (Ds.t > dsFim() - 6) { const int p = Ds.pos + 1 < Ds.no ? Ds.ord[Ds.pos + 1] : -1; if (p >= 0) { (void)tex_obter_larg(Ds.c[p].t.fundo, 1920); if (Ds.c[p].t.logo[0]) (void)tex_obter_logo_larg(Ds.c[p].t.logo, 560); } }
  if (Ds.t >= dsFim() + DS_FECHA + .25f) dsIr(1);
}
static float dsV(int i, float p) { return suave((p - Dq.em[i] + .02f) / .07f); }
static void dsBrilho(float x, float y, float r, float a) { if (a > .004f) { gfx_rect((GfxRect){ x - r, y - r, r * 2, r * 2 }, 0, GFX_SOMBRA, 1.0f, 0, 0, .5f, .69f, .75f, 1, .75f * a); gfx_rect((GfxRect){ x - r * .3f, y - r * .3f, r * .6f, r * .6f }, 0, GFX_SOMBRA, 1.0f, 0, 0, .5f, 1, 1, 1, a); } }
static void dsPonto(float x, float y, float r, float a) { cor((GfxRect){ x - r, y - r, r * 2, r * 2 }, r, NV_C_SENSE_GELO, a); }
static void dsNota(float x, float y, int nota, float a) {   // a etiqueta clara com a nota da pessoa
  char b[8]; TxtLinha l; float w; if (nota < 1) return; snprintf(b, sizeof b, "%d", nota); l = txt_linha(TXT_G21B, b, 255, 255, 255, 255); w = (float)l.w + 52;
  cor((GfxRect){ x - w * .5f, y - 20, w, 40 }, 20, NV_C_GLASS_FG, a); gfx_icone((GfxRect){ x - w * .5f + 14, y - 9, 18, 18 }, "aj_star", .05f, .06f, .08f, a); txt_desenhar_tom(l, x - w * .5f + 38, y - (float)l.h * .5f, .05f, .06f, .08f, a);
}
static void dsPecas(const DsCena *c, float p, float a) {
  static const char *const DS[7] = { "Dom", "Seg", "Ter", "Qua", "Qui", "Sex", "Sáb" }; char b[24]; float x, y, v, k;
  if (a <= .004f) return;
  switch (c->tipo) {
    case DS_FIO: for (int i = 0; i < 2; i++) { const FarolFio *f = &c->u.fio; const FarolFioProva *e = &f->ev[f->nEv > 1 ? i : 0]; if (!i && f->nEv < 2) continue; v = dsV(i, p) * a; k = .86f + .14f * dsV(i, p); x = Dq.no[i][0]; y = Dq.no[i][1]; capa(e->poster, (GfxRect){ x - 84 * k, y - 126 * k, 168 * k, 252 * k }, 18, v); dsNota(x, y + 126 * k, e->nota10, v); }
      v = dsV(2, p) * a; k = 74 * (.86f + .14f * dsV(2, p)); { GLuint t; float asp; const char *ic = c->u.fio.liga == FFIO_TEMA ? "aj_tag" : c->u.fio.liga == FFIO_GENERO ? "aj_heart" : "aj_user-round"; if (arte(c->u.fio.foto, 224, &t, &asp)) gfx_arte_cover((GfxRect){ 1220 - k, 470 - k, k * 2, k * 2 }, t, asp, k, 0, v); else { cor((GfxRect){ 1220 - k, 470 - k, k * 2, k * 2 }, k, NV_C_SENSE_SEM_FOTO, v); gfx_icone((GfxRect){ 1188, 438, 64, 64 }, ic, .86f, .92f, 1, v); } }
      tx(TXT_G26B, c->u.fio.quem, 1220, 590, EM_MEIO, 420, NV_C_GLASS_FG, v); break;
    case DS_PAUSA: v = dsV(0, p) * a; cor((GfxRect){ 260, 555, 1400, 10 }, 5, NV_C_SENSE_BRANCO_14, v); tx(TXT_G26B, c->a, 262, 604, EM_ESQ, 300, NV_C_GLASS_FG_88, v); tx(TXT_G26B, c->b, 1658, 604, EM_DIR, 500, NV_C_GLASS_FG, dsV(1, p) * a); break;
    case DS_NOVA: for (int i = 0; i < c->n; i++) { v = dsV(i, p) * a; x = Dq.no[i][0]; k = 20 * (.7f + .3f * dsV(i, p)); cor((GfxRect){ x - k, 560 - k, k * 2, k * 2 }, k, NV_C_SENSE_EPISODIO, v); gfx_icone((GfxRect){ x - 9, 551, 18, 18 }, "aj_check", .81f, .86f, 1, v); }
      v = dsV(c->n, p) * a; x = Dq.no[c->n][0]; k = 66 * (.8f + .2f * dsV(c->n, p)); luz((GfxRect){ x - k, 430 - k, k * 2, k * 2 }, k, 0, v); snprintf(b, sizeof b, "%d", c->T); { TxtLinha l = txt_linha(TXT_CB_64B, b, 255, 255, 255, 255); txt_desenhar_tom(l, x - (float)l.w * .5f, 430 - (float)l.h * .5f, .07f, .08f, .11f, v); } break;
    case DS_CURTO: v = dsV(0, p) * a; { static float r[64 * 2]; for (int i = 0; i < 64; i++) { const float t = 3.14159f * (1 + c->p + (1 - c->p) * (float)i / 63); r[i * 2] = 960 + 520 * cosf(t); r[i * 2 + 1] = 840 + 520 * sinf(t); } gfx_sense_fio(r, 64, 2.4f, 2.4f, 1, 0, 0, .22f * v); }
      tx(TXT_G26B, c->a, 468, 884, EM_ESQ, 200, NV_C_GLASS_FG_88, v); tx(TXT_G26B, c->b, 1480, 884, EM_MEIO, 200, NV_C_GLASS_FG_88, v); v = dsV(1, p) * a; tx(TXT_CB_52B, c->m, Dq.fim[0] + (c->p > .8f ? -44 : 44), Dq.fim[1] - 58, c->p > .8f ? EM_DIR : EM_ESQ, 300, NV_C_GLASS_FG, v); break;
    case DS_FINAL: for (int i = 0; i < c->n; i++) { const int visto = i < c->n - c->k; if (i == c->n - c->k - 1) continue; x = Dq.no[i][0]; y = Dq.no[i][1]; if (visto) dsPonto(x, y, 9, dsV(i, p) * a); else { v = suave((p - .9f) / .1f) * a; cor((GfxRect){ x - 9, y - 9, 18, 18 }, 9, NV_C_SENSE_BRANCO_25, v); cor((GfxRect){ x - 7, y - 7, 14, 14 }, 7, NV_C_SENSE_NOITE, v); } }
      snprintf(b, sizeof b, "%d", c->k); tx(TXT_V2_NUM150, b, 960, 500, EM_MEIO, 400, NV_C_GLASS_FG, suave((p - .82f) / .16f) * a); break;
    case DS_MELHOR: for (int i = 0; i < c->n; i++) { const int u = i == c->n - 1; const float w = u ? 4 : 2; x = Dq.no[i][0]; y = Dq.no[i][1]; v = dsV(i, p) * a; if (u) luz((GfxRect){ x - 2, y, w, 720 - y }, 2, 0, v * .8f); else cor((GfxRect){ x - 1, y, w, 720 - y }, 0, NV_C_SENSE_BRANCO_25, v);
        capa(c->u.al[i].poster, (GfxRect){ x - 52, 722, 104, 156 }, 12, v); if (!u) cor((GfxRect){ x - 52, 722, 104, 156 }, 12, NV_C_SENSE_NOITE_38, v); else gfx_sense_aro((GfxRect){ x - 57, 717, 114, 166 }, 16, 3, v);
        snprintf(b, sizeof b, "%d.%d", c->u.al[i].nota / 10, c->u.al[i].nota % 10); plrui_decimal(b); tx(u ? TXT_CB_52B : TXT_G26B, b, x, y - (u ? 70 : 42), EM_MEIO, 200, u ? NV_C_GLASS_FG : NV_C_GLASS_FG_88, v); } break;
    case DS_ESTREIA: for (int i = 0; i < c->n; i++) { const int u = i == c->n - 1; const float R = u ? 58 : 34, f = (float)(i + 1) / (float)c->n; x = Dq.no[i][0]; y = Dq.no[i][1] + (u ? 0 : 84); v = dsV(i, p) * a; luz((GfxRect){ x - R, y - R, R * 2, R * 2 }, R, 0, v);
        if (!u) gfx_cor((GfxRect){ x - R - 1 - f * 2 * R, y - R - 1, R * 2 + 2, R * 2 + 2 }, .5f, 0, 0, 0, fminf(v * 2, 1));   // a sombra e o proprio preto da tela
        tx(TXT_G26B, i18n(DS[(c->k + i + 1) % 7]), x, y + (u ? 104 : 70), EM_MEIO, 200, NV_C_GLASS_FG, v); } break;
    case DS_ANO: v = suave((p - .06f) / .12f); k = .86f + .14f * v; capa(c->t.poster, (GfxRect){ 960 - 84 * k, 500 - 126 * k, 168 * k, 252 * k }, 18, v * a); dsNota(960, 500 + 126 * k, c->nota, v * a); for (int i = 1; i < 12; i++) dsPonto(Dq.no[i][0], Dq.no[i][1], 8, dsV(i, p) * a); break;
    default: break;
  }
}
static void dsTexto(const DsCena *c, float ta, float fim, int okVale, float a) {
  float h[5] = { 38, 60, 32, 44, 4 }, v[5], tot = 0, y, lw = 0, lh = 0; static const float G[5] = { 26, 24, 26, 30, 0 }; const int dir = c->lado == 1; const float x = dir ? 1790 : 130; TxtLinha nome = { 0 }, l;
  GLuint t = c->t.logo[0] ? tex_obter_logo_larg(c->t.logo, 560) : 0; const float asp = t ? tex_aspecto(c->t.logo) : 0;
  if (asp > 0) { lw = 560; lh = lw / asp; if (lh > 150) { lh = 150; lw = lh * asp; } h[1] = lh; } else { nome = txt_linha_corta_bruta(TXT_CB_64B, c->t.nome, 255, 255, 255, 255, 1100); lw = (float)nome.w; lh = (float)nome.h; h[1] = lh; }
  if (!okVale) h[3] = 0;
  for (int i = 0; i < 5; i++) { v[i] = a * suave((Ds.t - (ta + DS_ABRE * .62f) - (float)i * .34f) / .8f) * (1 - suave((Ds.t - fim + .5f) / .7f)); tot += h[i] + (h[i] > 0 ? G[i] : 0); }
  y = c->lado == 2 ? 120 : 960 - tot;
  { const float yy = floorf(y + (1 - v[0]) * 16); l = txt_linha_corta_bruta(TXT_G30B, c->frase, 255, 255, 255, 255, 1100); const float w = (float)l.w + 46, x0 = dir ? x - w : x; marca(x0, yy + 3, 32, 1 - suave((Ds.t - ta - 1.1f) / .7f), v[0]); txt_desenhar_alpha(l, x0 + 46, yy + (38 - (float)l.h) * .5f, v[0]); y += h[0] + G[0]; }
  { const float yy = y + (1 - v[1]) * 16, x0 = dir ? x - lw : x; if (asp > 0) { const GfxRect r = { x0, yy, lw, lh }; if (tex_marca_escura(c->t.logo) == 1) { gfx_tex_aspect_atual = 0; gfx_rect(r, t, GFX_MARCA, 0, 0, 0, 0, 1, 1, 1, v[1]); } else gfx_logo(r, t, v[1]); } else txt_desenhar_alpha(nome, x0, yy, v[1]); y += h[1] + G[1]; }
  if (c->meta[0]) tx(TXT_DET_META_GEN, c->meta, x, y + 16 + (1 - v[2]) * 16, dir ? EM_DIR : EM_ESQ, 1100, NV_C_GLASS_FG_88, v[2]);
  y += h[2] + G[2];
  if (okVale) { TxtLinha k = txt_linha(TXT_G20B, "OK", 255, 255, 255, 255); const float yy = floorf(y + (1 - v[3]) * 16), pw = (float)k.w + 32; float w, x0; l = txt_linha_corta_bruta(TXT_CB_24B, c->ok, 255, 255, 255, 255, 700); w = pw + 14 + (float)l.w; x0 = dir ? x - w : x; cor((GfxRect){ x0, yy, pw, 44 }, 22, NV_C_GLASS_FG, v[3]); txt_desenhar_tom(k, x0 + 16, yy + (44 - (float)k.h) * .5f, .05f, .06f, .08f, v[3]); txt_desenhar_alpha(l, x0 + pw + 14, yy + (44 - (float)l.h) * .5f, v[3]); y += h[3] + G[3]; }
  { const float q = lim((Ds.t - DS_LUZ) / (fim - DS_LUZ)), x0 = dir ? x - 120 : x; cor((GfxRect){ x0, y, 120, 3 }, 1.5f, NV_C_SENSE_BRANCO_14, v[4]); if (q > .02f) luz((GfxRect){ x0, y, 120 * q, 3 }, 1.5f, 1, v[4]); }
}
void sensedesc_desenhar(float a, int okVale) {
  const int id = Ds.ativo ? Ds.ord[Ds.pos] : -1, ceu = id < 0; const float t = Ds.t, tl = ceu ? DS_CEU : DS_LUZ, ta = tl - .15f, fim = dsFim(), ex = Dq.fim[0], ey = Dq.fim[1], R = 2250; float p, ab, fe, some; if (!Ds.ativo || a <= .004f) return;
  p = red() ? 1 : suave(t / tl); ab = ceu ? 0 : suave((t - ta) / DS_ABRE); fe = suave((t - fim) / DS_FECHA); some = (ceu ? 1 - fe : 1 - suave((t - ta - .1f) / .9f)) * a;
  if (!ceu && ab > 0) {   // a arte, por baixo do fio que se apaga
    const DsCena *c = &Ds.c[id]; const float *nx = dsIni(dsTipo(Ds.pos + 1 < Ds.no ? Ds.pos + 1 : 0)); const float r = fe > 0 ? R * powf(1 - fe, 1.7f) : R * powf(ab, 1.6f), cx = fe > 0 ? nx[0] : ex, cy = fe > 0 ? nx[1] : ey, bri = (ab < 1 || fe > 0) ? sinf(3.14159f * (fe > 0 ? fe : ab)) : 0; GLuint tx0; float asp;
    if (arte(c->t.fundo, 1920, &tx0, &asp)) { if (red()) gfx_sense_cena(tx0, asp, cx, cy, R * 2, c->lado, 0, a * ab * (1 - fe)); else gfx_sense_cena(tx0, asp, cx, cy, ab >= 1 && fe <= 0 ? R * 2 : r, c->lado, bri, a); }
    if (fe > .55f && !red()) dsBrilho(nx[0], nx[1], 60 * suave((fe - .55f) / .3f), a * suave((fe - .55f) / .3f));
  }
  if (some > .004f) { gfx_sense_fio(Dq.o, Dq.n, 1.8f, 5, p, p, p < 1 ? .95f : 0, some); if (p < 1) { float L = 0, s = 0, x = ex, y = ey; for (int i = 1; i < Dq.n; i++) L += hypotf(Dq.o[i * 2] - Dq.o[i * 2 - 2], Dq.o[i * 2 + 1] - Dq.o[i * 2 - 1]); for (int i = 1; i < Dq.n; i++) { const float d = hypotf(Dq.o[i * 2] - Dq.o[i * 2 - 2], Dq.o[i * 2 + 1] - Dq.o[i * 2 - 1]); if (s + d >= p * L) { const float q = d > 0 ? (p * L - s) / d : 0; x = Dq.o[i * 2 - 2] + (Dq.o[i * 2] - Dq.o[i * 2 - 2]) * q; y = Dq.o[i * 2 - 1] + (Dq.o[i * 2 + 1] - Dq.o[i * 2 - 1]) * q; break; } s += d; } dsBrilho(x, y, 80, some); } else if (!ceu) dsBrilho(ex, ey, 90 + 70 * suave((t - ta) / .5f), some); }
  if (!ceu) { dsPecas(&Ds.c[id], p, some); dsTexto(&Ds.c[id], ta, fim, okVale, a); return; }
  for (int i = 0; i < 5; i++) { const DsCena *c = &Ds.c[Ds.cinco[i]]; const float x = Dq.no[i][0], y = Dq.no[i][1], v = dsV(i, p) * some, dt = anim_dt_quadro > 0 ? fminf(anim_dt_quadro, .05f) : 1 / 60.0f; Ds.foco[i] = red() ? (float)(i == Ds.f) : anim_mola(Ds.foco[i], i == Ds.f, dt, 13); const float k = (.86f + .14f * dsV(i, p)) * (1 + .14f * Ds.foco[i]), w = 180 * k, h = 270 * k; const GfxRect r = { x - w * .5f, y - h * .5f, w, h };
    capa(c->t.poster, r, 18, v); if (Ds.foco[i] < .99f) cor(r, 18, NV_C_SENSE_NOITE_38, v * (1 - Ds.foco[i])); if (Ds.foco[i] > .01f) gfx_sense_aro((GfxRect){ r.x - 6, r.y - 6, r.w + 12, r.h + 12 }, 23, 3, v * Ds.foco[i]); tx(TXT_G23B, c->t.nome, x, y + h * .5f + 34, EM_MEIO, 290, i == Ds.f ? NV_C_GLASS_FG : NV_C_GLASS_FG_66, v); }
  { const float v = suave((t - 1.2f) / .8f) * (1 - fe) * a; TxtLinha l = txt_linha_corta_bruta(TXT_VOD_46B, i18n("Cinco para hoje"), 255, 255, 255, 255, 900); const float w = (float)l.w + 62, x0 = 960 - w * .5f; marca(x0, 890, 44, 1 - suave((t - 1.2f) / .7f), v); txt_desenhar_alpha(l, x0 + 62, 912 - (float)l.h * .5f, v); if (okVale) tx(TXT_DET_META_GEN, i18n("Esquerda e Direita escolhem. OK toca."), 960, 972, EM_MEIO, 1300, NV_C_GLASS_FG_88, v); }
}
