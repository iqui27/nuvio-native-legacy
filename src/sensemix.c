// NUVIO SENSE — MIXES REAIS (Onda 3 Lote F2). Ver sensemix.h.
// Sem logs proibidos, sem armazenamento em disco, sem rede e sem SDL.
#include "sensemix.h"
#include "faroltexto.h"
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#if defined(__APPLE__) && (defined(__GNUC__) || defined(__clang__))
extern int      cat_n(void) __attribute__((weak_import));
extern unsigned cat_revisao(void) __attribute__((weak_import));
extern int      cat_copiar_item(int indice, CatItem *saida) __attribute__((weak_import));
extern int      cat_temporadas_snapshot_token(int item, int *temps, int cap,
                                              int *neps, CatEpToken *token) __attribute__((weak_import));
extern int      cat_episodios_copiar_token(int item, CatEp *out, int n,
                                           CatEpToken token) __attribute__((weak_import));
extern unsigned cat_versao_episodios(void) __attribute__((weak_import));
extern int      sensepolitica_permite(const SensePolitica *p,
                                      const CatItem *ci) __attribute__((weak_import));
#elif defined(__GNUC__) || defined(__clang__)
#pragma weak cat_n
#pragma weak cat_revisao
#pragma weak cat_copiar_item
#pragma weak cat_temporadas_snapshot_token
#pragma weak cat_episodios_copiar_token
#pragma weak cat_versao_episodios
#pragma weak sensepolitica_permite
extern int      cat_n(void);
extern unsigned cat_revisao(void);
extern int      cat_copiar_item(int indice, CatItem *saida);
extern int      cat_temporadas_snapshot_token(int item, int *temps, int cap,
                                              int *neps, CatEpToken *token);
extern int      cat_episodios_copiar_token(int item, CatEp *out, int n,
                                           CatEpToken token);
extern unsigned cat_versao_episodios(void);
extern int      sensepolitica_permite(const SensePolitica *p, const CatItem *ci);
#endif

#define VISTOS_CAP 512

typedef struct {
  char     imdb[64];
  char     tipo[8];
  int      temporada;
  int      episodio;
  char     epVid[64];
} MixVisto;

typedef struct {
  MixVisto          itens[VISTOS_CAP];
  int               n;
  unsigned          rev;
  unsigned          lastEpVer;
  unsigned          lastSeed;
  unsigned long     lastCatSig;
  unsigned long     lastPolSig;
  int               lastValid;
  SenseMixResultado lastRes;
} MixEstado;

static MixEstado M_EST[SENSE_MIX_N];

static void copiarStr(char *dst, size_t cap, const char *src) {
  size_t len;
  if (!dst || !cap) return;
  if (!src) { dst[0] = 0; return; }
  len = strlen(src);
  if (len >= cap) len = cap - 1;
  memcpy(dst, src, len);
  dst[len] = 0;
}

static unsigned long fnv1a(unsigned long h, const void *buf, size_t n) {
  const unsigned char *p = (const unsigned char *)buf;
  size_t i;
  for (i = 0; i < n; i++) {
    h ^= p[i];
    h *= 1099511628211ul;
  }
  return h;
}

static unsigned long assinaturaPolitica(const SensePolitica *p) {
  unsigned long h = 14695981039346656037ul;
  if (!p) return 0ul;
  h = fnv1a(h, &p->infantil, sizeof p->infantil);
  h = fnv1a(h, &p->familia, sizeof p->familia);
  h = fnv1a(h, &p->nPerfis, sizeof p->nPerfis);
  h = fnv1a(h, &p->regras, sizeof p->regras);
  h = fnv1a(h, p->idiomaAudio, sizeof p->idiomaAudio);
  return h;
}

static unsigned long assinaturaCatalogo(int total) {
  unsigned long h = 14695981039346656037ul;
  int i, passo = total > 32 ? total / 32 : 1;
  h = fnv1a(h, &total, sizeof total);
  if (!cat_copiar_item) return h;
  for (i = 0; i < total; i += passo) {
    CatItem ci;
    if (cat_copiar_item(i, &ci)) {
      h = fnv1a(h, ci.imdb, strlen(ci.imdb) + 1);
      h = fnv1a(h, ci.tipo, strlen(ci.tipo) + 1);
      h = fnv1a(h, ci.meta, strlen(ci.meta) + 1);
      h = fnv1a(h, ci.genero, strlen(ci.genero) + 1);
    }
  }
  return h;
}

static void dobrarAscii(const char *s, size_t len, char *dst, size_t cap) {
  size_t i = 0, o = 0;
  if (!cap) return;
  while (i < len && o + 1 < cap) {
    unsigned char c = (unsigned char)s[i];
    if (c < 0x80) {
      if (c >= 'A' && c <= 'Z') c = (unsigned char)(c - 'A' + 'a');
      dst[o++] = (char)c;
      i++;
    } else if (c == 0xC3 && i + 1 < len) {
      unsigned char d = (unsigned char)s[i + 1];
      char sub = ' ';
      if ((d >= 0x80 && d <= 0x85) || (d >= 0xA0 && d <= 0xA5)) sub = 'a';
      else if (d == 0x87 || d == 0xA7) sub = 'c';
      else if ((d >= 0x88 && d <= 0x8B) || (d >= 0xA8 && d <= 0xAB)) sub = 'e';
      else if ((d >= 0x8C && d <= 0x8F) || (d >= 0xAC && d <= 0xAF)) sub = 'i';
      else if (d == 0x91 || d == 0xB1) sub = 'n';
      else if ((d >= 0x92 && d <= 0x96) || (d >= 0xB2 && d <= 0xB6)) sub = 'o';
      else if ((d >= 0x99 && d <= 0x9C) || (d >= 0xB9 && d <= 0xBC)) sub = 'u';
      else if (d == 0x9D || d == 0xBD || d == 0xBF) sub = 'y';
      if (sub != ' ') dst[o++] = sub;
      i += 2;
    } else {
      i++;
    }
  }
  dst[o] = 0;
}

static int textoContemComedia(const char *texto) {
  static const char *const ALIASES_ASCII[] = {
    "comedia", "comedy", "comedie", "komodie", "commedia",
    "komedia", "komedie", "komedija", "komedi", "vigjatek",
    "sitcom", "standup", "romcom"
  };
  static const char *const ALIASES_UTF8[] = {
    "\xd0\x9a\xd0\xbe\xd0\xbc\xd0\xb5\xd0\xb4", /* Комед (RU/UK/BG) */
    "\xd0\xba\xd0\xbe\xd0\xbc\xd0\xb5\xd0\xb4", /* комед */
    "\xce\x9a\xcf\x89\xce\xbc\xcf\x89\xce\xb4", /* Κωμωδ (EL) */
    "\xce\xba\xcf\x89\xce\xbc\xcf\x89\xce\xb4", /* κωμωδ */
    "\xe3\x82\xb3\xe3\x83\xa1\xe3\x83\x87\xe3\x82\xa3", /* コメディ (JA) */
    "\xe5\x96\x9c\xe5\x89\xa7", /* 喜剧 (ZH-CN) */
    "\xe5\x96\x9c\xe5\x8a\x87", /* 喜劇 (ZH-TW) */
    "\xd9\x83\xd9\x88\xd9\x85\xd9\x8a\xd8\xaf"  /* كوميد (AR) */
  };
  const char *p;
  if (!texto || !texto[0]) return 0;
  for (size_t i = 0; i < sizeof ALIASES_UTF8 / sizeof ALIASES_UTF8[0]; i++) {
    if (strstr(texto, ALIASES_UTF8[i])) return 1;
  }
  p = texto;
  while (*p) {
    const char *seps[] = {
      strstr(p, "\xc2\xb7"),
      strstr(p, "\xe2\x80\xa2"),
      strchr(p, ','),
      strchr(p, '/'),
      strchr(p, '|'),
      strchr(p, ';'),
      strchr(p, '&')
    };
    const size_t sepLens[] = { 2, 3, 1, 1, 1, 1, 1 };
    const char *fim = p + strlen(p);
    size_t step = 0;
    const char *s = p, *e;
    char norm[96];

    for (size_t k = 0; k < sizeof seps / sizeof seps[0]; k++) {
      if (seps[k] && seps[k] < fim) {
        fim = seps[k];
        step = sepLens[k];
      }
    }
    e = fim;
    while (s < e && (*s == ' ' || *s == '\t')) s++;
    while (e > s && (e[-1] == ' ' || e[-1] == '\t')) e--;
    if (e > s) {
      size_t r = 0, w = 0;
      dobrarAscii(s, (size_t)(e - s), norm, sizeof norm);
      for (r = 0; norm[r]; r++) {
        if (norm[r] != '-' && norm[r] != ' ') norm[w++] = norm[r];
      }
      norm[w] = 0;
      for (size_t a = 0; a < sizeof ALIASES_ASCII / sizeof ALIASES_ASCII[0]; a++) {
        if (strstr(norm, ALIASES_ASCII[a])) return 1;
      }
    }
    p = step ? (fim + step) : fim;
  }
  return 0;
}

static int itemEhComedia(const CatItem *ci) {
  if (!ci) return 0;
  if (ci->genero[0]) return textoContemComedia(ci->genero);
  if (ci->meta[0]) return textoContemComedia(ci->meta);
  return 0;
}

static int anoDeMeta(const char *meta) {
  const char *p = meta;
  if (!p) return 0;
  while (*p) {
    if (p[0] >= '1' && p[0] <= '2' &&
        isdigit((unsigned char)p[1]) &&
        isdigit((unsigned char)p[2]) &&
        isdigit((unsigned char)p[3]) &&
        !isdigit((unsigned char)p[4]) &&
        (p == meta || !isdigit((unsigned char)p[-1]))) {
      int ano = (p[0] - '0') * 1000 + (p[1] - '0') * 100 +
                (p[2] - '0') * 10 + (p[3] - '0');
      if (ano >= 1900 && ano <= 2100) return ano;
    }
    p++;
  }
  return 0;
}

static int itemEhSeries(const CatItem *ci) {
  if (!ci || !ci->tipo[0]) return 0;
  return !strcasecmp(ci->tipo, "series") || !strcasecmp(ci->tipo, "tv");
}

static int itemElegivelMix(SenseMixTipo tipo, const SensePolitica *p,
                           const CatItem *ci) {
  if (!ci || !ci->imdb[0] || !ci->titulo[0]) return 0;
  if (p && sensepolitica_permite && !sensepolitica_permite(p, ci)) return 0;
  switch (tipo) {
  case SENSE_MIX_COMEDIA:
    return itemEhComedia(ci);
  case SENSE_MIX_ANOS_90: {
    int ano = anoDeMeta(ci->meta);
    return ano >= 1990 && ano <= 1999;
  }
  case SENSE_MIX_SERIES:
    return itemEhSeries(ci);
  default:
    return 0;
  }
}

static unsigned misturaRand(unsigned *estado) {
  unsigned x = *estado;
  if (!x) x = 2654435769u;
  x ^= x << 13;
  x ^= x >> 17;
  x ^= x << 5;
  *estado = x;
  return x;
}

static void embaralharInts(int *v, int n, unsigned semente) {
  unsigned rng = semente ? semente : 2779077210u;
  int i;
  for (i = n - 1; i > 0; i--) {
    unsigned r = misturaRand(&rng);
    int j = (int)(r % (unsigned)(i + 1));
    int tmp = v[i];
    v[i] = v[j];
    v[j] = tmp;
  }
}

static int vistoContem(const MixEstado *st, const char *tipo, const char *imdb,
                       int t, int e, const char *epVid) {
  int i;
  if (!st || !imdb) return 0;
  for (i = 0; i < st->n; i++) {
    const MixVisto *v = &st->itens[i];
    if (v->temporada == t && v->episodio == e &&
        !strcmp(v->imdb, imdb) && !strcasecmp(v->tipo, tipo ? tipo : "") &&
        !strcmp(v->epVid, epVid ? epVid : ""))
      return 1;
  }
  return 0;
}

static void vistoInserir(MixEstado *st, const char *tipo, const char *imdb,
                         int t, int e, const char *epVid) {
  MixVisto *dst;
  if (!st || !imdb || !imdb[0]) return;
  if (vistoContem(st, tipo, imdb, t, e, epVid)) return;
  if (st->n >= VISTOS_CAP) {
    memmove(&st->itens[0], &st->itens[1],
            (size_t)(VISTOS_CAP - 1) * sizeof st->itens[0]);
    st->n = VISTOS_CAP - 1;
  }
  dst = &st->itens[st->n++];
  memset(dst, 0, sizeof *dst);
  copiarStr(dst->imdb, sizeof dst->imdb, imdb);
  copiarStr(dst->tipo, sizeof dst->tipo, tipo ? tipo : "");
  dst->temporada = t;
  dst->episodio = e;
  copiarStr(dst->epVid, sizeof dst->epVid, epVid ? epVid : "");
}

// Escolhe um episodio valido ainda nao visto usando token/snapshot sem teto artificial.
static int escolheEpisodioSerie(int catIdx, const CatItem *ci,
                                const MixEstado *st, unsigned semente,
                                CatEp *epOut, int *temEpOut) {
  int temps[CAT_TEMP_MAX];
  int neps = 0, i, temPos = 0, nValid = 0, nUnseen = 0;
  size_t capEp;
  CatEpToken tok = 0;
  CatEp *tmp = NULL;
  int *unseenIdx = NULL;

  *temEpOut = 0;
  if (!cat_temporadas_snapshot_token || !cat_episodios_copiar_token)
    return !vistoContem(st, ci->tipo, ci->imdb, 0, 0, "");
  if (cat_temporadas_snapshot_token(catIdx, temps, CAT_TEMP_MAX, &neps, &tok) <= 0 ||
      neps <= 0 || neps > CAT_EP_MAX || !tok)
    return !vistoContem(st, ci->tipo, ci->imdb, 0, 0, "");
  capEp = (size_t)neps;

  tmp = (CatEp *)calloc(capEp, sizeof(CatEp));
  if (!tmp) return 0;
  if (!cat_episodios_copiar_token(catIdx, tmp, neps, tok)) {
    free(tmp);
    return !vistoContem(st, ci->tipo, ci->imdb, 0, 0, "");
  }

  for (i = 0; i < neps; i++) {
    if (tmp[i].temporada > 0 && tmp[i].episodio > 0) {
      temPos = 1;
      break;
    }
  }
  unseenIdx = (int *)calloc(capEp, sizeof(int));
  if (!unseenIdx) {
    free(tmp);
    return 0;
  }
  for (i = 0; i < neps; i++) {
    int ok = temPos ? (tmp[i].temporada > 0 && tmp[i].episodio > 0)
                    : (tmp[i].temporada >= 0 && tmp[i].episodio > 0);
    if (!ok) continue;
    nValid++;
    if (!vistoContem(st, ci->tipo, ci->imdb, tmp[i].temporada, tmp[i].episodio, tmp[i].vid))
      unseenIdx[nUnseen++] = i;
  }
  if (nValid == 0) {
    free(unseenIdx);
    free(tmp);
    return !vistoContem(st, ci->tipo, ci->imdb, 0, 0, "");
  }
  if (nUnseen == 0) {
    free(unseenIdx);
    free(tmp);
    return 0;
  }
  embaralharInts(unseenIdx, nUnseen,
                 semente ^ (unsigned)catIdx * 1140071481u);
  *epOut = tmp[unseenIdx[0]];
  *temEpOut = 1;
  free(unseenIdx);
  free(tmp);
  return 1;
}

static int serieTemEpExato(int catIdx, int t, int e, const char *epVid) {
  int temps[CAT_TEMP_MAX];
  int neps = 0, i, ok = 0;
  size_t capEp;
  CatEpToken tok = 0;
  CatEp *tmp;
  if (!cat_temporadas_snapshot_token || !cat_episodios_copiar_token) return 0;
  if (cat_temporadas_snapshot_token(catIdx, temps, CAT_TEMP_MAX, &neps, &tok) <= 0 ||
      neps <= 0 || neps > CAT_EP_MAX || !tok)
    return 0;
  capEp = (size_t)neps;
  tmp = (CatEp *)calloc(capEp, sizeof(CatEp));
  if (!tmp) return 0;
  if (cat_episodios_copiar_token(catIdx, tmp, neps, tok)) {
    for (i = 0; i < neps; i++) {
      if (tmp[i].temporada == t && tmp[i].episodio == e &&
          (!epVid || !epVid[0] || !strcmp(tmp[i].vid, epVid))) {
        ok = 1;
        break;
      }
    }
  }
  free(tmp);
  return ok;
}

static void preencherSlot(SenseMixItem *dst, int catIdx, unsigned rev,
                          const CatItem *ci, const CatEp *epOpt) {
  memset(dst, 0, sizeof *dst);
  dst->catIdx = catIdx;
  dst->revisao = rev;
  copiarStr(dst->imdb, sizeof dst->imdb, ci->imdb);
  copiarStr(dst->tipo, sizeof dst->tipo, ci->tipo);
  copiarStr(dst->titulo, sizeof dst->titulo, ci->titulo);
  copiarStr(dst->poster, sizeof dst->poster, ci->poster);
  copiarStr(dst->backdrop, sizeof dst->backdrop, ci->backdrop);
  copiarStr(dst->genero, sizeof dst->genero, ci->genero);
  copiarStr(dst->meta, sizeof dst->meta, ci->meta);
  if (epOpt && epOpt->episodio > 0) {
    dst->temEp = 1;
    dst->temporada = epOpt->temporada;
    dst->episodio = epOpt->episodio;
    copiarStr(dst->epVid, sizeof dst->epVid, epOpt->vid);
    copiarStr(dst->epNome, sizeof dst->epNome, epOpt->nome);
  }
}

static int duplicadoNoResultado(const SenseMixResultado *res, const CatItem *ci) {
  int i;
  for (i = 0; i < res->n; i++) {
    if (!strcmp(res->itens[i].imdb, ci->imdb) &&
        !strcasecmp(res->itens[i].tipo, ci->tipo))
      return 1;
  }
  return 0;
}

const char *sensemix_tag_fileira(SenseMixTipo tipo) {
  switch (tipo) {
  case SENSE_MIX_COMEDIA: return "sense_usr_mix_comedia";
  case SENSE_MIX_ANOS_90: return "sense_usr_mix_anos_90";
  case SENSE_MIX_SERIES:  return "sense_usr_mix_series";
  default:                return "sense_usr_mix";
  }
}

const char *sensemix_titulo_pt(SenseMixTipo tipo) {
  switch (tipo) {
  case SENSE_MIX_COMEDIA: return FT_SENSE_MIX_COMEDIA;
  case SENSE_MIX_ANOS_90: return FT_SENSE_MIX_ANOS_90;
  case SENSE_MIX_SERIES:  return FT_SENSE_MIX_SERIES;
  default:                return FT_SENSE_MIX_TITULO;
  }
}

void sensemix_limpar_vistos(int tipo) {
  int i;
  if (tipo < 0) {
    memset(M_EST, 0, sizeof M_EST);
    return;
  }
  if (tipo < SENSE_MIX_N) {
    i = tipo;
    memset(&M_EST[i], 0, sizeof M_EST[i]);
  }
}

static int coletarElegiveis(SenseMixTipo tipo, const SensePolitica *p,
                            int total, int *idxOut, int cap) {
  int i, nEl = 0;
  for (i = 0; i < total && nEl < cap; i++) {
    CatItem ci;
    if (!cat_copiar_item(i, &ci)) continue;
    if (itemElegivelMix(tipo, p, &ci)) idxOut[nEl++] = i;
  }
  return nEl;
}

static int sortearObraComum(SenseMixTipo tipo, MixEstado *st,
                            const int *elig, int nEl, unsigned rev,
                            unsigned semente, SenseMixResultado *out) {
  int *cand = (int *)calloc((size_t)(nEl > 0 ? nEl : 1), sizeof(int));
  int i, nCand = 0;
  if (!cand) return 0;

  for (i = 0; i < nEl; i++) {
    CatItem ci;
    if (!cat_copiar_item(elig[i], &ci)) continue;
    if (!vistoContem(st, ci.tipo, ci.imdb, 0, 0, ""))
      cand[nCand++] = elig[i];
  }
  if (nCand == 0 && nEl > 0) {
    st->n = 0;
    for (i = 0; i < nEl; i++) cand[nCand++] = elig[i];
  }
  embaralharInts(cand, nCand, semente ^ ((unsigned)tipo * 2654435761u) ^ rev);
  for (i = 0; i < nCand && out->n < SENSE_MIX_MAX_ITENS; i++) {
    CatItem ci;
    if (!cat_copiar_item(cand[i], &ci)) continue;
    if (duplicadoNoResultado(out, &ci)) continue;
    preencherSlot(&out->itens[out->n++], cand[i], rev, &ci, NULL);
    vistoInserir(st, ci.tipo, ci.imdb, 0, 0, "");
  }
  free(cand);
  return out->n;
}

static int sortearSeries(MixEstado *st, const int *elig, int nEl,
                         unsigned rev, unsigned semente,
                         SenseMixResultado *out) {
  int *cand = (int *)calloc((size_t)(nEl > 0 ? nEl : 1), sizeof(int));
  int i, nCand = 0;
  if (!cand) return 0;

  for (i = 0; i < nEl; i++) {
    CatItem ci;
    CatEp ep;
    int temEp = 0;
    if (!cat_copiar_item(elig[i], &ci)) continue;
    if (escolheEpisodioSerie(elig[i], &ci, st, semente, &ep, &temEp))
      cand[nCand++] = elig[i];
  }
  if (nCand == 0 && nEl > 0) {
    st->n = 0;
    for (i = 0; i < nEl; i++) cand[nCand++] = elig[i];
  }
  embaralharInts(cand, nCand, semente ^ 2654435769u ^ rev);
  for (i = 0; i < nCand && out->n < SENSE_MIX_MAX_ITENS; i++) {
    CatItem ci;
    CatEp ep;
    int temEp = 0;
    if (!cat_copiar_item(cand[i], &ci)) continue;
    if (duplicadoNoResultado(out, &ci)) continue;
    if (!escolheEpisodioSerie(cand[i], &ci, st, semente, &ep, &temEp))
      continue;
    preencherSlot(&out->itens[out->n++], cand[i], rev, &ci,
                  temEp ? &ep : NULL);
    if (temEp)
      vistoInserir(st, ci.tipo, ci.imdb, ep.temporada, ep.episodio, ep.vid);
    else
      vistoInserir(st, ci.tipo, ci.imdb, 0, 0, "");
  }
  free(cand);
  return out->n;
}

int sensemix_sortear(SenseMixTipo tipo, unsigned semente,
                     const SensePolitica *p, SenseMixResultado *out) {
  MixEstado *st;
  int total, nEl;
  unsigned rev, epVer;
  unsigned long catSig, polSig;
  int *elig;

  if (!out || tipo < 0 || tipo >= SENSE_MIX_N) return 0;
  memset(out, 0, sizeof *out);
  out->tipo = tipo;
  out->semente = semente;

  if (!cat_n || !cat_copiar_item) return 0;
  total = cat_n();
  rev = cat_revisao ? cat_revisao() : 0u;
  epVer = cat_versao_episodios ? cat_versao_episodios() : 0u;
  out->revisao = rev;
  if (total <= 0) return 0;

  st = &M_EST[tipo];
  catSig = assinaturaCatalogo(total);
  polSig = assinaturaPolitica(p);
  if (st->rev != rev) {
    st->n = 0;
    st->rev = rev;
    st->lastValid = 0;
  }
  if (st->lastValid && semente != 0u && st->lastSeed == semente &&
      st->lastEpVer == epVer && st->lastCatSig == catSig &&
      st->lastPolSig == polSig) {
    *out = st->lastRes;
    return out->n;
  }

  elig = (int *)calloc((size_t)total, sizeof(int));
  if (!elig) return 0;
  nEl = coletarElegiveis(tipo, p, total, elig, total);
  out->totalElegiveis = nEl;
  if (nEl > 0) {
    if (tipo == SENSE_MIX_SERIES)
      sortearSeries(st, elig, nEl, rev, semente, out);
    else
      sortearObraComum(tipo, st, elig, nEl, rev, semente, out);
  }
  free(elig);

  st->lastSeed = semente;
  st->lastEpVer = epVer;
  st->lastCatSig = catSig;
  st->lastPolSig = polSig;
  st->lastValid = 1;
  st->lastRes = *out;
  return out->n;
}

int sensemix_revalidar_item(SenseMixTipo tipo, const SenseMixItem *slot,
                            const SensePolitica *p, int *catIdxOut) {
  int total, idx = -1, i;
  CatItem ci;

  if (!slot || !slot->imdb[0] || !cat_n || !cat_copiar_item) return 0;
  total = cat_n();
  if (total <= 0) return 0;

  if (slot->catIdx >= 0 && slot->catIdx < total &&
      cat_copiar_item(slot->catIdx, &ci) &&
      !strcmp(ci.imdb, slot->imdb) &&
      !strcasecmp(ci.tipo, slot->tipo)) {
    idx = slot->catIdx;
  } else {
    for (i = 0; i < total; i++) {
      if (cat_copiar_item(i, &ci) &&
          !strcmp(ci.imdb, slot->imdb) &&
          !strcasecmp(ci.tipo, slot->tipo)) {
        idx = i;
        break;
      }
    }
  }
  if (idx < 0) return 0;
  if (!itemElegivelMix(tipo, p, &ci)) return 0;
  if (slot->temEp) {
    if (!serieTemEpExato(idx, slot->temporada, slot->episodio, slot->epVid))
      return 0;
  }
  if (catIdxOut) *catIdxOut = idx;
  return 1;
}

int sensemix_revalidar_resultado(SenseMixResultado *res,
                                 const SensePolitica *p) {
  int i, out = 0;
  unsigned rev;
  if (!res) return 0;
  rev = cat_revisao ? cat_revisao() : 0u;
  for (i = 0; i < res->n && i < SENSE_MIX_MAX_ITENS; i++) {
    int novoIdx = -1;
    if (!sensemix_revalidar_item(res->tipo, &res->itens[i], p, &novoIdx))
      continue;
    if (out != i) res->itens[out] = res->itens[i];
    res->itens[out].catIdx = novoIdx;
    res->itens[out].revisao = rev;
    out++;
  }
  res->n = out;
  res->revisao = rev;
  return out;
}

int sensemix_para_usr_itens(const SenseMixResultado *res,
                            FarolUsrItem *dst, int cap) {
  int i, n = 0;
  if (!res || !dst || cap < 1) return 0;
  for (i = 0; i < res->n && n < cap && n < FAROL_USR_FIL_ITENS; i++) {
    const SenseMixItem *src = &res->itens[i];
    FarolUsrItem *d = &dst[n++];
    memset(d, 0, sizeof *d);
    copiarStr(d->imdb, sizeof d->imdb, src->imdb);
    copiarStr(d->tipo, sizeof d->tipo, src->tipo);
    copiarStr(d->titulo, sizeof d->titulo, src->titulo);
    copiarStr(d->poster, sizeof d->poster, src->poster);
    copiarStr(d->backdrop, sizeof d->backdrop, src->backdrop);
    copiarStr(d->genero, sizeof d->genero, src->genero);
    copiarStr(d->meta, sizeof d->meta, src->meta);
    if (src->temEp && src->episodio > 0) {
      d->temporada = src->temporada;
      d->episodio = src->episodio;
      copiarStr(d->epVid, sizeof d->epVid, src->epVid);
      copiarStr(d->epNome, sizeof d->epNome, src->epNome);
    }
  }
  return n;
}
