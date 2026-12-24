// PERFIL E STATS SEM TRAKT: produtor unificado e honesto sobre o Diario.
#include "diarioperfil.h"
#include "diario.h"
#include "diarionomes.h"
#include "idioma.h"
#include "idiomacod.h"
#include "perfis.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

__attribute__((weak)) int ajustes_idioma(void) { return 0; }
__attribute__((weak)) int perfis_n(void) { return 0; }
__attribute__((weak)) const ContaPerfil *perfis_item(int i) { (void)i; return NULL; }
__attribute__((weak)) const ContaPerfil *perfis_item_ativo(void) { return NULL; }

static char *dupStr(const char *s) {
  size_t n = strlen(s) + 1;
  char *p = (char *)malloc(n);
  if (p) memcpy(p, s, n);
  return p;
}

typedef struct {
  char id[64];
  char titulo[128];
  char poster[NV_ARTE_URL_MAX];
  char tipo;
  int plays;
  int minutos;
  long long ultimo;
  int ultT;
  int ultE;
} TitSlot;

static int diasNoMes(int ano, int mes) {
  static const int dm[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
  if (mes < 1 || mes > 12) return 30;
  int d = dm[mes - 1];
  if (mes == 2 && (ano % 4 == 0 && (ano % 100 != 0 || ano % 400 == 0))) d = 29;
  return d;
}

static long long localParaEpoch(int ano, int mes, int dia) {
  struct tm m;
  memset(&m, 0, sizeof m);
  m.tm_year = ano - 1900;
  m.tm_mon = mes - 1;
  m.tm_mday = dia;
  m.tm_isdst = -1;
  return (long long)mktime(&m);
}

static long long inicioDoDiaLocal(long long t) {
  time_t x = (time_t)t;
  struct tm m;
  if (!localtime_r(&x, &m)) return t;
  m.tm_hour = 0; m.tm_min = 0; m.tm_sec = 0; m.tm_isdst = -1;
  return (long long)mktime(&m);
}

static void dadosMesCalendario(int ano, int mes, int *primSem, int *nDias) {
  struct tm m;
  memset(&m, 0, sizeof m);
  m.tm_year = ano - 1900;
  m.tm_mon = mes - 1;
  m.tm_mday = 1;
  m.tm_isdst = -1;
  time_t t = mktime(&m);
  struct tm l;
  *primSem = localtime_r(&t, &l) ? l.tm_wday : 0;
  *nDias = diasNoMes(ano, mes);
}

static int minutosDe(const DiarioEntrada *e) {
  int s = e->seg > 0 ? e->seg : e->durSeg;
  if (s <= 0) return 0;
  return (s + 30) / 60;
}

// Sem nome conhecido, a obra aparece pelo tipo: o id ("tt0412142") nunca e texto.
static const char *nomeNeutro(char tipo) {
  return tipo == DIARIO_SERIE ? i18n("S\xc3\xa9rie") : i18n("Filme");
}

static int resolverObra(const char *base, char tipo, char *titulo, size_t tt,
                        char *poster, size_t tp) {
  int tem = diario_nome_tipo(base, tipo, titulo, tt, NULL, poster, tp);
  if (!tem || !titulo[0]) {
    if (strncmp(base, "tt", 2) != 0) return 0;
    snprintf(titulo, tt, "%s", nomeNeutro(tipo));
  }
  if (!poster[0] && strncmp(base, "tt", 2) == 0) {
    snprintf(poster, tp, "https://images.metahub.space/poster/medium/%s/img", base);
  }
  return 1;
}

static int compararTitPlaysDesc(const void *a, const void *b) {
  const TitSlot *x = (const TitSlot *)a;
  const TitSlot *y = (const TitSlot *)b;
  if (y->plays != x->plays) return y->plays > x->plays ? 1 : -1;
  if (y->ultimo != x->ultimo) return y->ultimo > x->ultimo ? 1 : -1;
  return 0;
}

static int compararTitUltimoDesc(const void *a, const void *b) {
  const TitSlot *x = (const TitSlot *)a;
  const TitSlot *y = (const TitSlot *)b;
  if (y->ultimo != x->ultimo) return y->ultimo > x->ultimo ? 1 : -1;
  if (y->plays != x->plays) return y->plays > x->plays ? 1 : -1;
  return 0;
}

static char tipoDeEntrada(const DiarioEntrada *e) {
  if (e->tipo == DIARIO_FILME || e->tipo == DIARIO_SERIE) return e->tipo;
  return (e->temporada || e->episodio) ? DIARIO_SERIE : DIARIO_FILME;
}

static TitSlot *acharOuCriarSlot(TitSlot **lista, int *n, int *cap, const char *base, char tipo) {
  int i;
  for (i = 0; i < *n; i++) {
    if (strcmp((*lista)[i].id, base) == 0 && (*lista)[i].tipo == tipo) return &(*lista)[i];
  }
  if (*n >= *cap) {
    int ncap = *cap > 0 ? *cap * 2 : 32;
    TitSlot *nl = (TitSlot *)realloc(*lista, (size_t)ncap * sizeof(TitSlot));
    if (!nl) return NULL;
    *lista = nl;
    *cap = ncap;
  }
  TitSlot *s = &(*lista)[(*n)++];
  memset(s, 0, sizeof *s);
  snprintf(s->id, sizeof s->id, "%s", base);
  s->tipo = tipo;
  return s;
}

typedef struct {
  PerfilDados *d;
  int ano;
  int mes;
  TitSlot *top;
  int nTop;
  int capTop;
} AcumMes;

static int visitaMes(const DiarioEntrada *e, void *ctx) {
  AcumMes *a = (AcumMes *)ctx;
  char base[64], titulo[128], poster[NV_ARTE_URL_MAX];
  int t = e->temporada, ep = e->episodio;
  TitSlot *s;

  a->d->plays++;
  if (e->tipo == DIARIO_FILME) {
    a->d->filmes++;
  } else if (e->tipo == DIARIO_SERIE && (e->temporada || e->episodio)) {
    a->d->episodios++;
  }
  a->d->minutos += minutosDe(e);

  if (e->flags & DIARIO_F_DATA_APROX) {
    a->d->temDataAprox = 1;
  } else {
    time_t tx = (time_t)e->quando;
    struct tm m;
    if (localtime_r(&tx, &m) && m.tm_year + 1900 == a->ano && m.tm_mon + 1 == a->mes) {
      int dia = m.tm_mday - 1;
      if (dia >= 0 && dia < a->d->nDias && dia < PERFIL_MAX_DIAS) {
        if (a->d->atividade[dia] == 0) a->d->diasAtivosMes++;
        if (a->d->atividade[dia] < 65535u) a->d->atividade[dia]++;
      }
    }
  }

  char tipo = tipoDeEntrada(e);
  diario_separar_id(e->id, base, sizeof base, NULL, NULL);
  if (!base[0]) return 1;
  titulo[0] = 0; poster[0] = 0;
  if (!resolverObra(base, tipo, titulo, sizeof titulo, poster, sizeof poster)) return 1;

  s = acharOuCriarSlot(&a->top, &a->nTop, &a->capTop, base, tipo);
  if (!s) return 1;
  if (!s->titulo[0]) snprintf(s->titulo, sizeof s->titulo, "%s", titulo);
  if (!s->poster[0] && poster[0]) snprintf(s->poster, sizeof s->poster, "%s", poster);
  s->plays++;
  s->minutos += minutosDe(e);
  if (e->quando >= s->ultimo) {
    s->ultimo = e->quando;
    s->tipo = e->tipo;
    s->ultT = t;
    s->ultE = ep;
  }
  return 1;
}

typedef struct {
  TitSlot *rec;
  int nRec;
  int capRec;
} AcumRec;

static int visitaRecentes(const DiarioEntrada *e, void *ctx) {
  AcumRec *r = (AcumRec *)ctx;
  char base[64], titulo[128], poster[NV_ARTE_URL_MAX];
  TitSlot *s;

  char tipo = tipoDeEntrada(e);
  diario_separar_id(e->id, base, sizeof base, NULL, NULL);
  if (!base[0]) return 1;
  titulo[0] = 0; poster[0] = 0;
  if (!resolverObra(base, tipo, titulo, sizeof titulo, poster, sizeof poster)) return 1;

  s = acharOuCriarSlot(&r->rec, &r->nRec, &r->capRec, base, tipo);
  if (!s) return 1;
  if (!s->titulo[0]) snprintf(s->titulo, sizeof s->titulo, "%s", titulo);
  if (!s->poster[0] && poster[0]) snprintf(s->poster, sizeof s->poster, "%s", poster);
  s->plays++;
  s->minutos += minutosDe(e);
  if (e->quando >= s->ultimo) {
    s->ultimo = e->quando;
    s->tipo = e->tipo;
    s->ultT = e->temporada;
    s->ultE = e->episodio;
  }
  return 1;
}

typedef struct {
  int ano;
  unsigned char diasAno[366];
  int diasAtivosAno;
  long long refIni;
  unsigned char *diasStreak;
  int nStreakDias;
} AcumAno;

static int visitaAno(const DiarioEntrada *e, void *ctx) {
  AcumAno *y = (AcumAno *)ctx;
  time_t tx;
  struct tm m;
  long long dIni;

  if (e->flags & DIARIO_F_DATA_APROX) return 1;
  tx = (time_t)e->quando;
  if (!localtime_r(&tx, &m)) return 1;
  if (m.tm_year + 1900 == y->ano && m.tm_yday >= 0 && m.tm_yday < 366) {
    if (!y->diasAno[m.tm_yday]) {
      y->diasAno[m.tm_yday] = 1;
      y->diasAtivosAno++;
    }
  }
  if (y->diasStreak && y->nStreakDias > 0) {
    dIni = inicioDoDiaLocal(e->quando);
    if (dIni <= y->refIni) {
      int diff = (int)((y->refIni - dIni + 43200LL) / 86400LL);
      if (diff >= 0 && diff < y->nStreakDias) y->diasStreak[diff] = 1;
    }
  }
  return 1;
}

static void formatarTipo(char tipo, int t, int ep, char *dst, size_t cap) {
  if (t || ep) snprintf(dst, cap, i18n("T%dE%d"), t, ep);
  else if (tipo == DIARIO_SERIE) snprintf(dst, cap, "%s", i18n("Série"));
  else snprintf(dst, cap, "%s", i18n("Filme"));
}

int diario_perfil_dados_mes(int perfil, int ano, int mes, PerfilDados *d, long long agora) {
  static const char *MESES[12] = {
    "Janeiro", "Fevereiro", "Março", "Abril", "Maio", "Junho",
    "Julho", "Agosto", "Setembro", "Outubro", "Novembro", "Dezembro"
  };
  struct tm tmAgora;
  time_t tAgora;
  int idioma = ajustes_idioma();
  int proxAno, proxMes, nDiasMes, primSem, i;
  long long ini, fim, iniAno;
  AcumMes am;
  AcumAno ay;
  DiarioFiltro f;

  if (!d || ano < 1970 || mes < 1 || mes > 12) return 0;
  memset(d, 0, sizeof *d);
  if (agora <= 0) agora = (long long)time(NULL);
  tAgora = (time_t)agora;
  if (!localtime_r(&tAgora, &tmAgora)) return 0;

  dadosMesCalendario(ano, mes, &primSem, &nDiasMes);
  if (nDiasMes > PERFIL_MAX_DIAS) nDiasMes = PERFIL_MAX_DIAS;
  proxMes = mes == 12 ? 1 : mes + 1;
  proxAno = mes == 12 ? ano + 1 : ano;
  ini = localParaEpoch(ano, mes, 1);
  fim = localParaEpoch(proxAno, proxMes, 1);
  iniAno = localParaEpoch(ano, 1, 1);

  d->ano = ano;
  d->mes = mes;
  d->primeiroDiaSemana = primSem;
  d->nDias = nDiasMes;
  if (ano == tmAgora.tm_year + 1900 && mes == tmAgora.tm_mon + 1) {
    d->diaHoje = tmAgora.tm_mday;
  } else {
    d->diaHoje = 0;
  }
  idioma_mes_ano(idioma, i18n(MESES[mes - 1]), ano, d->periodo, sizeof d->periodo);

  memset(&am, 0, sizeof am);
  am.d = d;
  am.ano = ano;
  am.mes = mes;
  memset(&f, 0, sizeof f);
  f.de = ini;
  f.ate = fim;
  f.semFlags = DIARIO_F_PARCIAL;
  diario_percorrer(perfil, &f, visitaMes, &am);

  if (am.nTop > 1) qsort(am.top, (size_t)am.nTop, sizeof(TitSlot), compararTitPlaysDesc);
  for (i = 0; i < am.nTop && d->nDestaques < PERFIL_MAX_DESTAQUES; i++) {
    PerfilDestaque *h = &d->destaques[d->nDestaques++];
    memset(h, 0, sizeof *h);
    snprintf(h->id, sizeof h->id, "%s", am.top[i].id);
    snprintf(h->titulo, sizeof h->titulo, "%s", am.top[i].titulo);
    snprintf(h->poster, sizeof h->poster, "%s", am.top[i].poster);
    h->plays = am.top[i].plays;
    h->minutos = am.top[i].minutos;
    formatarTipo(am.top[i].tipo, am.top[i].ultT, am.top[i].ultE, h->detalhe, sizeof h->detalhe);
  }
  free(am.top);

  if (d->plays == 0) {
    AcumRec ar;
    DiarioFiltro fr;
    memset(&ar, 0, sizeof ar);
    memset(&fr, 0, sizeof fr);
    fr.ate = ini;
    fr.semFlags = DIARIO_F_PARCIAL;
    fr.decrescente = 1;
    diario_percorrer(perfil, &fr, visitaRecentes, &ar);
    if (ar.nRec > 1) qsort(ar.rec, (size_t)ar.nRec, sizeof(TitSlot), compararTitUltimoDesc);
    for (i = 0; i < ar.nRec && d->nDestaques < PERFIL_MAX_DESTAQUES; i++) {
      PerfilDestaque *h = &d->destaques[d->nDestaques++];
      time_t tRec = (time_t)ar.rec[i].ultimo;
      struct tm tmRec;
      char dataBuf[36], tipoBuf[48];
      memset(h, 0, sizeof *h);
      snprintf(h->id, sizeof h->id, "%s", ar.rec[i].id);
      snprintf(h->titulo, sizeof h->titulo, "%s", ar.rec[i].titulo);
      snprintf(h->poster, sizeof h->poster, "%s", ar.rec[i].poster);
      h->plays = ar.rec[i].plays;
      h->minutos = ar.rec[i].minutos;
      dataBuf[0] = 0;
      if (localtime_r(&tRec, &tmRec)) {
        int anoData = (tmRec.tm_year + 1900 != ano) ? (tmRec.tm_year + 1900) : 0;
        idioma_data_curta(idioma, tmRec.tm_mday, idioma_mes_curto(idioma, tmRec.tm_mon),
                          anoData, dataBuf, sizeof dataBuf);
      }
      formatarTipo(ar.rec[i].tipo, ar.rec[i].ultT, ar.rec[i].ultE, tipoBuf, sizeof tipoBuf);
      if (dataBuf[0]) snprintf(h->detalhe, sizeof h->detalhe, "%s · %s", dataBuf, tipoBuf);
      else snprintf(h->detalhe, sizeof h->detalhe, "%s", tipoBuf);
      d->destaquesRecentes = 1;
    }
    free(ar.rec);
  }

  memset(&ay, 0, sizeof ay);
  ay.ano = ano;
  ay.nStreakDias = 400;
  ay.diasStreak = (unsigned char *)calloc((size_t)ay.nStreakDias, 1);
  if (ano == tmAgora.tm_year + 1900 && mes == tmAgora.tm_mon + 1) {
    ay.refIni = inicioDoDiaLocal(agora);
  } else {
    ay.refIni = inicioDoDiaLocal(localParaEpoch(ano, mes, nDiasMes));
  }
  {
    long long scanDe = localParaEpoch(ano - 1, 1, 1);
    long long deReal = iniAno < scanDe ? iniAno : scanDe;
    DiarioFiltro fy;
    memset(&fy, 0, sizeof fy);
    fy.de = deReal;
    fy.ate = fim;
    fy.semFlags = DIARIO_F_PARCIAL;
    diario_percorrer(perfil, &fy, visitaAno, &ay);
  }
  d->diasAtivosAno = ay.diasAtivosAno;
  d->anoCompleto = 1;
  if (ay.diasStreak) {
    int st = 0, off = 0;
    if (!ay.diasStreak[0] && d->diaHoje > 0 && ay.diasStreak[1]) off = 1;
    while (off < ay.nStreakDias && ay.diasStreak[off]) {
      st++;
      off++;
    }
    d->streakAtual = st;
    d->streakCompleto = 1;
    free(ay.diasStreak);
  }

  d->parcial = 0;
  snprintf(d->aviso, sizeof d->aviso, "%s",
           "Do seu Diário: o que você viu nesta TV e na sua conta. Os minutos contam só o que tocou no Nuvio.");

  if (d->plays == 0 && d->nDestaques == 0 && d->diasAtivosAno == 0) return 0;
  d->ultimaSync = agora > 0 ? agora : (long long)time(NULL);
  return 1;
}

int diario_perfil_dados(int perfil, PerfilDados *d, long long agora) {
  time_t tAgora;
  struct tm m;
  if (agora <= 0) agora = (long long)time(NULL);
  tAgora = (time_t)agora;
  if (!localtime_r(&tAgora, &m)) return 0;
  return diario_perfil_dados_mes(perfil, m.tm_year + 1900, m.tm_mon + 1, d, agora);
}

typedef struct {
  PerfilSobre *s;
  int pReal;
  int parceiros[4];
  PerfilCor *coresBrutas;
  int nCores;
  int capCores;
} AcumSobre;

static int visitaSobreAno(const DiarioEntrada *e, void *ctx) {
  AcumSobre *as = (AcumSobre *)ctx;
  char base[64], titulo[128], poster[NV_ARTE_URL_MAX];
  int bit;

  if (!(e->flags & DIARIO_F_DATA_APROX)) {
    int dia = -1, hora = -1;
    if (e->hora >= 0 && e->hora < 168) {
      dia = e->hora / 24;
      hora = e->hora % 24;
    } else if (e->quando > 0 && (e->origem == 'p' || e->origem == 't')) {
      time_t tx = (time_t)e->quando;
      struct tm m;
      if (localtime_r(&tx, &m)) {
        dia = m.tm_wday;
        hora = m.tm_hour;
      }
    }
    if (dia >= 0 && dia < 7 && hora >= 0 && hora < 24) {
      as->s->relogio[dia][hora]++;
      if (e->tipo == DIARIO_FILME) as->s->relogioFilmes[dia][hora]++;
      else if (e->tipo == DIARIO_SERIE) as->s->relogioSeries[dia][hora]++;
    }
  }

  if ((e->flags & DIARIO_F_JUNTOS) && e->comPerfis) {
    for (bit = 0; bit < 4; bit++) {
      if ((e->comPerfis & (1u << bit)) && (bit + 1) != as->pReal) {
        as->parceiros[bit]++;
      }
    }
  }

  if (e->cor != 0) {
    if (as->nCores >= as->capCores) {
      int ncap = as->capCores > 0 ? as->capCores * 2 : 64;
      PerfilCor *nc = (PerfilCor *)realloc(as->coresBrutas, (size_t)ncap * sizeof(PerfilCor));
      if (!nc) return 1;
      as->coresBrutas = nc;
      as->capCores = ncap;
    }
    diario_separar_id(e->id, base, sizeof base, NULL, NULL);
    titulo[0] = 0; poster[0] = 0;
    if (!base[0] || !resolverObra(base, tipoDeEntrada(e), titulo, sizeof titulo, poster, sizeof poster)) {
      snprintf(titulo, sizeof titulo, "%s", nomeNeutro(tipoDeEntrada(e)));
    }
    PerfilCor *c = &as->coresBrutas[as->nCores++];
    memset(c, 0, sizeof *c);
    c->cor = e->cor;
    snprintf(c->id, sizeof c->id, "%s", base[0] ? base : e->id);
    snprintf(c->titulo, sizeof c->titulo, "%s", titulo);
    c->quando = e->quando;
  }

  return 1;
}

typedef struct {
  PerfilSobre *s;
  long long iniMes;
  long long fimMes;
} AcumSonos;

static int visitaSono(const DiarioEntrada *e, void *ctx) {
  AcumSonos *sn = (AcumSonos *)ctx;
  char base[64], titulo[128], poster[NV_ARTE_URL_MAX];

  if (e->quando >= sn->iniMes && e->quando < sn->fimMes) {
    sn->s->sonosMes++;
  }
  if (sn->s->nSonos < PERFIL_MAX_SONOS) {
    PerfilSono *dst = &sn->s->sonos[sn->s->nSonos++];
    memset(dst, 0, sizeof *dst);
    diario_separar_id(e->id, base, sizeof base, NULL, NULL);
    titulo[0] = 0; poster[0] = 0;
    if (!base[0] || !diario_nome_tipo(base, tipoDeEntrada(e), titulo, sizeof titulo, NULL, poster, sizeof poster) || !titulo[0]) {
      snprintf(titulo, sizeof titulo, "%s", nomeNeutro(tipoDeEntrada(e)));
    }
    snprintf(dst->id, sizeof dst->id, "%s", base[0] ? base : e->id);
    snprintf(dst->titulo, sizeof dst->titulo, "%s", titulo);
    dst->t = e->temporada;
    dst->e = e->episodio;
    dst->dormiuSeg = e->dormiuSeg > 0 ? e->dormiuSeg : e->seg;
    dst->durSeg = e->durSeg;
    dst->quando = e->quando;
  }
  return 1;
}

static int compararParceiroDesc(const void *a, const void *b) {
  const PerfilParceiro *x = (const PerfilParceiro *)a;
  const PerfilParceiro *y = (const PerfilParceiro *)b;
  if (y->sessoes != x->sessoes) return y->sessoes > x->sessoes ? 1 : -1;
  return x->perfil - y->perfil;
}

static void nomeDoPerfilNum(int pNum, char *dst, size_t cap) {
  int i, n = perfis_n();
  for (i = 0; i < n; i++) {
    const ContaPerfil *cp = perfis_item(i);
    if (cp && cp->indice == pNum && cp->nome[0]) {
      snprintf(dst, cap, "%s", cp->nome);
      return;
    }
  }
  snprintf(dst, cap, "%s %d", i18n("Perfil"), pNum);
}

int diario_perfil_sobre(int perfil, PerfilSobre *s, long long agora) {
  time_t tAgora;
  struct tm m;
  long long iniAno, fimAno, iniMes, fimMes;
  AcumSobre as;
  AcumSonos sn;
  DiarioFiltro f;
  int d, h, i, nTot = 0;

  if (!s) return 0;
  memset(s, 0, sizeof *s);
  s->picoDia = -1;
  s->picoHora = -1;
  if (agora <= 0) agora = (long long)time(NULL);
  tAgora = (time_t)agora;
  if (!localtime_r(&tAgora, &m)) return 0;

  s->ano = m.tm_year + 1900;
  s->mes = m.tm_mon + 1;
  iniAno = localParaEpoch(s->ano, 1, 1);
  fimAno = localParaEpoch(s->ano + 1, 1, 1);
  iniMes = localParaEpoch(s->ano, s->mes, 1);
  fimMes = localParaEpoch(s->mes == 12 ? s->ano + 1 : s->ano, s->mes == 12 ? 1 : s->mes + 1, 1);

  memset(&as, 0, sizeof as);
  as.s = s;
  as.pReal = perfil > 0 ? perfil : perfis_ativo();
  if (as.pReal < 1) as.pReal = 1;

  memset(&f, 0, sizeof f);
  f.de = iniAno;
  f.ate = fimAno;
  f.semFlags = DIARIO_F_PARCIAL;
  diario_percorrer(perfil, &f, visitaSobreAno, &as);

  for (d = 0; d < 7; d++) {
    for (h = 0; h < 24; h++) {
      int v = s->relogio[d][h];
      nTot += v;
      if (v > s->picoSessoes) {
        s->picoSessoes = v;
        s->picoDia = d;
        s->picoHora = h;
      }
    }
  }

  if (as.nCores > 0) {
    if (as.nCores <= PERFIL_MAX_CORES) {
      for (i = 0; i < as.nCores; i++) s->cores[s->nCores++] = as.coresBrutas[i];
    } else {
      for (i = 0; i < PERFIL_MAX_CORES; i++) {
        int idx = (i * (as.nCores - 1)) / (PERFIL_MAX_CORES - 1);
        s->cores[s->nCores++] = as.coresBrutas[idx];
      }
    }
  }
  free(as.coresBrutas);

  for (i = 0; i < 4; i++) {
    if (as.parceiros[i] > 0 && s->nParceiros < PERFIL_MAX_PARCEIROS) {
      PerfilParceiro *pp = &s->parceiros[s->nParceiros++];
      memset(pp, 0, sizeof *pp);
      pp->perfil = i + 1;
      pp->sessoes = as.parceiros[i];
      nomeDoPerfilNum(pp->perfil, pp->nome, sizeof pp->nome);
    }
  }
  if (s->nParceiros > 1) {
    qsort(s->parceiros, (size_t)s->nParceiros, sizeof(PerfilParceiro), compararParceiroDesc);
  }

  memset(&sn, 0, sizeof sn);
  sn.s = s;
  sn.iniMes = iniMes;
  sn.fimMes = fimMes;
  memset(&f, 0, sizeof f);
  f.comFlags = DIARIO_F_DORMIU;
  f.semFlags = 0;
  f.ate = fimMes;
  f.decrescente = 1;
  diario_percorrer(perfil, &f, visitaSono, &sn);

  if (nTot > 0 || s->nCores > 0 || s->nParceiros > 0 || s->nSonos > 0 || s->sonosMes > 0) return 1;
  return 0;
}

typedef struct {
  int ativo;
  int nTitulos;
  int totalMinutos;
  char **ids;
  char **tits;
  int nLista;
  int capLista;
} DiaResumo;

typedef struct {
  int ano;
  int mes;
  DiaResumo dias[32];
} AcumDias;

static void anexarUtf8Seguro(char *dst, size_t cap, const char *seg) {
  size_t cur = strlen(dst), n = strlen(seg);
  if (cur + n < cap) {
    memcpy(dst + cur, seg, n + 1);
    return;
  }
  if (cap < 5 || cur + 4 >= cap) return;
  size_t lim = cap - 4;
  size_t add = lim > cur ? lim - cur : 0;
  while (add > 0 && (((unsigned char)seg[add] & 0xC0u) == 0x80u)) add--;
  memcpy(dst + cur, seg, add);
  memcpy(dst + cur + add, "...", 4);
}

static int visitaDiaAtivo(const DiarioEntrada *e, void *ctx) {
  AcumDias *ad = (AcumDias *)ctx;
  time_t tx;
  struct tm m;
  int d, i;
  char base[64], chave[72], titulo[128];
  char tipo = tipoDeEntrada(e);
  DiaResumo *dr;

  if (e->flags & DIARIO_F_DATA_APROX) return 1;
  tx = (time_t)e->quando;
  if (!localtime_r(&tx, &m)) return 1;
  if (m.tm_year + 1900 != ad->ano || m.tm_mon + 1 != ad->mes) return 1;
  d = m.tm_mday;
  if (d < 1 || d > 31) return 1;

  dr = &ad->dias[d];
  dr->ativo = 1;
  dr->totalMinutos += minutosDe(e);

  diario_separar_id(e->id, base, sizeof base, NULL, NULL);
  if (!base[0]) snprintf(base, sizeof base, "%s", e->id);
  snprintf(chave, sizeof chave, "%c:%s", tipo, base);
  for (i = 0; i < dr->nLista; i++) {
    if (strcmp(dr->ids[i], chave) == 0) return 1;
  }
  titulo[0] = 0;
  if (!diario_nome_tipo(base, tipo, titulo, sizeof titulo, NULL, NULL, 0) || !titulo[0]) {
    snprintf(titulo, sizeof titulo, "%s", nomeNeutro(tipo));
  }
  if (dr->nLista >= dr->capLista) {
    int ncap = dr->capLista > 0 ? dr->capLista * 2 : 8;
    char **ni = (char **)realloc(dr->ids, (size_t)ncap * sizeof(char *));
    char **nt = (char **)realloc(dr->tits, (size_t)ncap * sizeof(char *));
    if (!ni || !nt) {
      free(ni ? ni : dr->ids);
      if (nt && nt != dr->tits) free(nt);
      dr->nTitulos++;
      return 1;
    }
    dr->ids = ni;
    dr->tits = nt;
    dr->capLista = ncap;
  }
  char *idDup = dupStr(chave);
  char *titDup = dupStr(titulo);
  if (!idDup || !titDup) {
    free(idDup);
    free(titDup);
    dr->nTitulos++;
    return 1;
  }
  dr->ids[dr->nLista] = idDup;
  dr->tits[dr->nLista] = titDup;
  dr->nLista++;
  dr->nTitulos++;
  return 1;
}

int diario_perfil_dias_ativos(int perfil, int ano, int mes, PerfilDiaAtivo *v, int max) {
  AcumDias ad;
  DiarioFiltro f;
  long long ini, fim;
  int proxAno, proxMes, d, i, out = 0;

  if (!v || max <= 0 || ano < 1970 || mes < 1 || mes > 12) return 0;
  memset(v, 0, (size_t)max * sizeof(PerfilDiaAtivo));
  memset(&ad, 0, sizeof ad);
  ad.ano = ano;
  ad.mes = mes;

  proxMes = mes == 12 ? 1 : mes + 1;
  proxAno = mes == 12 ? ano + 1 : ano;
  ini = localParaEpoch(ano, mes, 1);
  fim = localParaEpoch(proxAno, proxMes, 1);

  memset(&f, 0, sizeof f);
  f.de = ini;
  f.ate = fim;
  f.semFlags = DIARIO_F_PARCIAL;
  f.decrescente = 1;
  diario_percorrer(perfil, &f, visitaDiaAtivo, &ad);

  for (d = 31; d >= 1 && out < max; d--) {
    DiaResumo *dr = &ad.dias[d];
    if (!dr->ativo) continue;
    v[out].dia = d;
    v[out].mes = mes;
    v[out].nTitulos = dr->nTitulos;
    v[out].totalMinutos = dr->totalMinutos;
    v[out].resumo[0] = 0;
    for (i = 0; i < dr->nLista; i++) {
      const char *sep = i > 0 ? ", " : "";
      size_t cur = strlen(v[out].resumo);
      if (cur + 6 >= sizeof v[out].resumo) break;
      if (sep[0]) anexarUtf8Seguro(v[out].resumo, sizeof v[out].resumo, sep);
      anexarUtf8Seguro(v[out].resumo, sizeof v[out].resumo, dr->tits[i]);
    }
    out++;
  }

  for (d = 1; d <= 31; d++) {
    for (i = 0; i < ad.dias[d].nLista; i++) {
      free(ad.dias[d].ids[i]);
      free(ad.dias[d].tits[i]);
    }
    free(ad.dias[d].ids);
    free(ad.dias[d].tits);
  }
  return out;
}


typedef struct {
  char (*posters)[NV_ARTE_URL_MAX];
  int maxPosters;
  int nPosters;
  int totalMes;
} AcumPrevias;

static int visitaPreviaMes(const DiarioEntrada *e, void *ctx) {
  AcumPrevias *ap = (AcumPrevias *)ctx;
  char base[64], titulo[128], poster[NV_ARTE_URL_MAX];
  int i;

  ap->totalMes++;
  if (!ap->posters || ap->nPosters >= ap->maxPosters) return 1;
  diario_separar_id(e->id, base, sizeof base, NULL, NULL);
  if (!base[0]) return 1;
  titulo[0] = 0;
  poster[0] = 0;
  if (!resolverObra(base, tipoDeEntrada(e), titulo, sizeof titulo, poster, sizeof poster) || !poster[0]) return 1;
  for (i = 0; i < ap->nPosters; i++) {
    if (strcmp(ap->posters[i], poster) == 0) return 1;
  }
  snprintf(ap->posters[ap->nPosters++], NV_ARTE_URL_MAX, "%s", poster);
  return 1;
}

int diario_perfil_previas_mes(int perfil, int ano, int mes,
                              char posters[][NV_ARTE_URL_MAX], int maxPosters, int *totalMes) {
  AcumPrevias ap;
  DiarioFiltro f;
  long long ini, fim;
  int proxAno, proxMes;

  if (totalMes) *totalMes = 0;
  if (posters && maxPosters > 0) memset(posters, 0, (size_t)maxPosters * NV_ARTE_URL_MAX);
  if (ano < 1970 || mes < 1 || mes > 12) return 0;

  proxMes = mes == 12 ? 1 : mes + 1;
  proxAno = mes == 12 ? ano + 1 : ano;
  ini = localParaEpoch(ano, mes, 1);
  fim = localParaEpoch(proxAno, proxMes, 1);

  memset(&ap, 0, sizeof ap);
  ap.posters = (posters && maxPosters > 0) ? posters : NULL;
  ap.maxPosters = maxPosters;

  memset(&f, 0, sizeof f);
  f.de = ini;
  f.ate = fim;
  f.semFlags = DIARIO_F_PARCIAL;
  f.decrescente = 1;
  diario_percorrer(perfil, &f, visitaPreviaMes, &ap);

  if (totalMes) *totalMes = ap.totalMes;
  return ap.nPosters;
}
