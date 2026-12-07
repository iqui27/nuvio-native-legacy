// NUVIO SENSE — POLITICA DE RECOMENDACAO E SOFA (Onda 3 Lote C).
// Ver sensepolitica.h. Estritamente puro: sem malloc, sem SDL, sem rede,
// sem E/S, sem TLS por thread e sem logs.
#include "sensepolitica.h"
#include "farolficha.h"
#include "perfilinfantil.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#if defined(__APPLE__) && (defined(__GNUC__) || defined(__clang__))
extern int         perfil_infantil_ativo(void) __attribute__((weak_import));
extern void        sensesofa_politica_copiar(SensePoliticaSnap *snap) __attribute__((weak_import));
extern int         senseregras_ativas(SenseRegras *out) __attribute__((weak_import));
extern const char *ling_audio_preferido(void) __attribute__((weak_import));
extern const char *ling_audio(void) __attribute__((weak_import));
#elif defined(__GNUC__) || defined(__clang__)
#pragma weak perfil_infantil_ativo
#pragma weak sensesofa_politica_copiar
#pragma weak senseregras_ativas
#pragma weak ling_audio_preferido
#pragma weak ling_audio
extern int         perfil_infantil_ativo(void);
extern void        sensesofa_politica_copiar(SensePoliticaSnap *snap);
extern int         senseregras_ativas(SenseRegras *out);
extern const char *ling_audio_preferido(void);
extern const char *ling_audio(void);
#endif

static void dobrarTokenAscii(const char *s, size_t len, char *dst, size_t cap) {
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

static unsigned hashTituloPuro(const char *t) {
  unsigned h = 2166136261u;
  if (!t) return 0;
  for (; *t; t++) {
    unsigned char c = (unsigned char)*t;
    if (c >= 'A' && c <= 'Z') c = (unsigned char)(c - 'A' + 'a');
    if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c >= 0x80) {
      h ^= c;
      h *= 16777619u;
    }
  }
  return h;
}

static int32_t hashNomePuro(const char *s) {
  return (int32_t)(-(long)(hashTituloPuro(s) & 1073741823u) - 1L);
}

static int ehRotuloTipoPuro(const char *seg) {
  static const char *const T[] = {
    "filme", "movie", "film", "programa de tv", "tv show", "serie",
    "series", "show", "dizi", "serial"
  };
  char norm[64];
  size_t i;
  dobrarTokenAscii(seg, strlen(seg), norm, sizeof norm);
  for (i = 0; i < sizeof T / sizeof T[0]; i++)
    if (!strcmp(norm, T[i])) return 1;
  return 0;
}

static int parseClassifIdade(const char *raw) {
  char s[32];
  size_t n = 0;
  const char *p = raw;
  if (!raw) return -1;
  while (*p && (*p == ' ' || *p == '\t')) p++;
  while (*p && n + 1 < sizeof s) {
    unsigned char c = (unsigned char)*p++;
    if (c >= 'a' && c <= 'z') c = (unsigned char)(c - 'a' + 'A');
    s[n++] = (char)c;
  }
  while (n > 0 && (s[n - 1] == ' ' || s[n - 1] == '\t')) n--;
  s[n] = 0;
  if (!s[0]) return -1;
  if (isdigit((unsigned char)s[0])) {
    long v = strtol(s, NULL, 10);
    if (v >= 0 && v <= 99) return (int)v;
  }
  if (!strcmp(s, "L") || !strcmp(s, "AL") || !strcmp(s, "LIVRE") ||
      !strcmp(s, "G") || !strcmp(s, "U") || !strcmp(s, "TP") ||
      !strcmp(s, "ALL") || !strcmp(s, "TV-Y") || !strcmp(s, "TV-Y7") ||
      !strcmp(s, "TV-Y7-FV") || !strcmp(s, "TV-G"))
    return 0;
  if (!strcmp(s, "PG") || !strcmp(s, "TV-PG")) return 10;
  if (!strcmp(s, "12A") || !strcmp(s, "12+")) return 12;
  if (!strcmp(s, "PG-13") || !strcmp(s, "PG13")) return 13;
  if (!strcmp(s, "TV-14") || !strcmp(s, "14+")) return 14;
  if (!strcmp(s, "M") || !strcmp(s, "MA15+") || !strcmp(s, "16+")) return 16;
  if (!strcmp(s, "R")) return 17;
  if (!strcmp(s, "NC-17") || !strcmp(s, "NC17") || !strcmp(s, "TV-MA") ||
      !strcmp(s, "X") || !strcmp(s, "XXX") || !strcmp(s, "ADULT") ||
      !strcmp(s, "AO") || !strcmp(s, "18+"))
    return 18;
  return -1;
}

typedef struct {
  int      terror;
  int      suspense;
  int      conflito;
  int      familiar;
  int      bonusFam;
  uint32_t canonMask;
  int32_t  genIds[4];
  int      nGen;
} GenAnalise;

static void marcarGeneroCanon(const char *norm, uint32_t *mask) {
  if (!norm || !norm[0]) return;
  if (strstr(norm, "acao") || strstr(norm, "action")) *mask |= (1u << SR_GEN_ACAO);
  if (strstr(norm, "aventura") || strstr(norm, "adventure")) *mask |= (1u << SR_GEN_AVENTURA);
  if (strstr(norm, "animacao") || strstr(norm, "animation")) *mask |= (1u << SR_GEN_ANIMACAO);
  if (strstr(norm, "anime")) *mask |= (1u << SR_GEN_ANIME);
  if (strstr(norm, "comedia") || strstr(norm, "comedy")) *mask |= (1u << SR_GEN_COMEDIA);
  if (strstr(norm, "crime") || strstr(norm, "policial") || strstr(norm, "criminal"))
    *mask |= (1u << SR_GEN_CRIME);
  if (strstr(norm, "documentar")) *mask |= (1u << SR_GEN_DOCUMENTARIO);
  if (strstr(norm, "drama")) *mask |= (1u << SR_GEN_DRAMA);
  if (strstr(norm, "famil") || strstr(norm, "infantil") || strstr(norm, "kids"))
    *mask |= (1u << SR_GEN_FAMILIA);
  if (strstr(norm, "fantas")) *mask |= (1u << SR_GEN_FANTASIA);
  if (strstr(norm, "ficcao") || strstr(norm, "scifi") || strstr(norm, "sci-fi") ||
      strstr(norm, "sci fi") || strstr(norm, "science fiction"))
    *mask |= (1u << SR_GEN_FICCAO);
  if (strstr(norm, "romanc")) *mask |= (1u << SR_GEN_ROMANCE);
  if (strstr(norm, "suspense") || strstr(norm, "thriller")) *mask |= (1u << SR_GEN_SUSPENSE);
  if (strstr(norm, "terror") || strstr(norm, "horror")) *mask |= (1u << SR_GEN_TERROR);
}

static void analisarGeneros(const char *genero, GenAnalise *out) {
  const char *p = genero;
  int primeiro = 1;
  memset(out, 0, sizeof *out);
  if (!p || !*p) return;
  while (*p) {
    const char *sep1 = strstr(p, "\xc2\xb7");
    const char *sep2 = strchr(p, ',');
    const char *sep3 = strchr(p, '/');
    const char *fim = p + strlen(p);
    size_t step = 0;
    const char *s = p, *e;
    char bruta[80], norm[80];

    if (sep1 && sep1 < fim) { fim = sep1; step = 2; }
    if (sep2 && sep2 < fim) { fim = sep2; step = 1; }
    if (sep3 && sep3 < fim) { fim = sep3; step = 1; }
    e = fim;
    while (s < e && (*s == ' ' || *s == '\t')) s++;
    while (e > s && (e[-1] == ' ' || e[-1] == '\t')) e--;
    if (e > s) {
      size_t bl = (size_t)(e - s);
      if (bl >= sizeof bruta) bl = sizeof bruta - 1;
      memcpy(bruta, s, bl);
      bruta[bl] = 0;
      dobrarTokenAscii(bruta, bl, norm, sizeof norm);
      if (norm[0] && !(primeiro && ehRotuloTipoPuro(bruta))) {
        marcarGeneroCanon(norm, &out->canonMask);
        if (out->nGen < 4) {
          int32_t id = hashNomePuro(bruta);
          int dup = 0, k;
          for (k = 0; k < out->nGen; k++) if (out->genIds[k] == id) { dup = 1; break; }
          if (!dup) out->genIds[out->nGen++] = id;
        }
        if (strstr(norm, "terror") || strstr(norm, "horror")) {
          out->terror = 1;
          out->conflito = 1;
        }
        if (strstr(norm, "suspense") || strstr(norm, "thriller")) {
          out->suspense = 1;
          out->conflito = 1;
        }
        if (strstr(norm, "crime") || strstr(norm, "erotic") ||
            strstr(norm, "adult") || strstr(norm, "slasher") ||
            strstr(norm, "gore")) {
          out->conflito = 1;
        }
        if (!strcmp(norm, "familia") || !strcmp(norm, "family") ||
            !strcmp(norm, "infantil") || !strcmp(norm, "kids")) {
          out->familiar = 1;
          if (out->bonusFam < 120) out->bonusFam = 120;
        } else if (!strcmp(norm, "animacao") || !strcmp(norm, "animation")) {
          out->familiar = 1;
          if (out->bonusFam < 110) out->bonusFam = 110;
        } else if (!strcmp(norm, "aventura") || !strcmp(norm, "adventure")) {
          out->familiar = 1;
          if (out->bonusFam < 90) out->bonusFam = 90;
        } else if (!strcmp(norm, "comedia") || !strcmp(norm, "comedy")) {
          out->familiar = 1;
          if (out->bonusFam < 80) out->bonusFam = 80;
        }
      }
      primeiro = 0;
    }
    p = step ? (fim + step) : fim;
  }
}

static int anoDeMetaPuro(const char *meta) {
  const char *p = meta;
  if (!p) return 0;
  while (*p) {
    if (p[0] >= '1' && p[0] <= '2' &&
        isdigit((unsigned char)p[1]) &&
        isdigit((unsigned char)p[2]) &&
        isdigit((unsigned char)p[3]) &&
        !isdigit((unsigned char)p[4])) {
      int ano = (p[0] - '0') * 1000 + (p[1] - '0') * 100 +
                (p[2] - '0') * 10 + (p[3] - '0');
      if (ano >= 1900 && ano <= 2100) return ano;
    }
    p++;
  }
  return 0;
}

static int duracaoMetaPuro(const char *meta) {
  const char *p = meta;
  if (!p) return 0;
  while (*p) {
    if (isdigit((unsigned char)*p)) {
      long v = 0;
      const char *q = p;
      while (isdigit((unsigned char)*q)) v = v * 10 + (*q++ - '0');
      while (*q == ' ') q++;
      if ((q[0] == 'h' || q[0] == 'H') && v > 0 && v < 24) {
        long m = 0;
        q++;
        while (*q == ' ') q++;
        if (isdigit((unsigned char)*q)) {
          while (isdigit((unsigned char)*q)) m = m * 10 + (*q++ - '0');
        }
        return (int)(v * 60 + m);
      }
      if (!strncasecmp(q, "min", 3) || (q[0] == 'm' && !isalpha((unsigned char)q[1])))
        return (int)v;
    }
    p++;
  }
  return 0;
}

static int durFaixaPura(int min) {
  if (min <= 0) return -1;
  if (min < 30) return 0;
  if (min < 60) return 1;
  if (min < 100) return 2;
  if (min < 140) return 3;
  return 4;
}

static int16_t pesoProj(const SenseAfinProj *arr, int n, int32_t id) {
  int i;
  if (!id) return 0;
  for (i = 0; i < n; i++) if (arr[i].id == id) return arr[i].peso;
  return 0;
}

static int32_t clamp256(int32_t v) {
  if (v > 256) return 256;
  if (v < -256) return -256;
  return v;
}

static int32_t afinPerfilItem(const SensePerfilProj *pf, const CatItem *ci,
                              const GenAnalise *ga, const FarolFicha *f) {
  int32_t g1 = 0, tem = 0, dec = 0, idi = 0, dur = 0;
  int ano, fdur, ehSer;
  if (!pf || !ci) return 0;
  if (f && f->nGenero > 0) {
    int64_t soma = 0;
    int i, m = 0, j;
    for (i = 0; i < f->nGenero && i < FAROL_FICHA_GEN && f->genero[i]; i++) {
      for (j = 0; j < i; j++) if (f->genero[j] == f->genero[i]) break;
      if (j < i) continue;
      soma += pesoProj(pf->gen, pf->nGen, f->genero[i]);
      m++;
    }
    if (m > 0) g1 = clamp256((int32_t)(soma / m));
  } else if (ga->nGen > 0) {
    int64_t soma = 0;
    int i;
    for (i = 0; i < ga->nGen; i++)
      soma += pesoProj(pf->gen, pf->nGen, ga->genIds[i]);
    g1 = clamp256((int32_t)(soma / ga->nGen));
  }
  if (f && f->nTema > 0) {
    int64_t soma = 0;
    int i, m = 0, j;
    for (i = 0; i < f->nTema && i < FAROL_FICHA_TEMA && f->tema[i]; i++) {
      for (j = 0; j < i; j++) if (f->tema[j] == f->tema[i]) break;
      if (j < i) continue;
      soma += pesoProj(pf->tema, pf->nTema, f->tema[i]);
      m++;
    }
    if (m > 0) tem = clamp256((int32_t)(soma / m));
  }
  ano = (f && f->ano > 0) ? f->ano : anoDeMetaPuro(ci->meta);
  if (ano > 0) {
    int idx = (ano - 1920) / 10;
    if (idx < 0) idx = 0;
    if (idx > FG_DECADA_N - 1) idx = FG_DECADA_N - 1;
    dec = clamp256(pesoProj(pf->dec, pf->nDec, 1920 + idx * 10));
  }
  if (f && f->idioma) idi = clamp256(pesoProj(pf->idi, pf->nIdi, f->idioma));
  fdur = durFaixaPura((f && f->minutos > 0) ? f->minutos
         : (ci->restanteMin > 0 ? ci->restanteMin : duracaoMetaPuro(ci->meta)));
  if (fdur >= 0) {
    ehSer = (!strcmp(ci->tipo, "series") || !strcmp(ci->tipo, "show"));
    dur = clamp256(pesoProj(pf->dur, pf->nDur, fdur + (ehSer ? 5 : 0) + 1));
  }
  // Mesma escala Q15 relativa de farolrec (sem pessoas nem historico/recusas).
  return (int32_t)(((int64_t)9830 * g1 + (int64_t)8192 * tem +
                    (int64_t)1638 * dec + (int64_t)1638 * idi +
                    (int64_t)3277 * dur) >> 8);
}

static int ehSerieItem(const CatItem *ci) {
  return ci && (!strcmp(ci->tipo, "series") || !strcmp(ci->tipo, "show"));
}

static int contemPrefixoCi(const char *s, const char *pfx) {
  size_t n = strlen(pfx);
  return s && strncasecmp(s, pfx, n) == 0;
}

static int contemSubstrDobrada(const char *src, const char *sub) {
  char buf[192];
  if (!src || !src[0] || !sub || !sub[0]) return 0;
  dobrarTokenAscii(src, strlen(src), buf, sizeof buf);
  return strstr(buf, sub) != NULL;
}

static int ehAnimeConfirmado(const CatItem *ci, const GenAnalise *ga) {
  if (!ci) return 0;
  if (ci->mal > 0) return 1;
  if (!strcasecmp(ci->tipo, "anime")) return 1;
  if (contemPrefixoCi(ci->imdb, "kitsu:") ||
      contemPrefixoCi(ci->imdb, "mal:") ||
      contemPrefixoCi(ci->imdb, "anilist:") ||
      contemPrefixoCi(ci->imdb, "anidb:"))
    return 1;
  if (contemSubstrDobrada(ci->origem, "anime") ||
      contemSubstrDobrada(ci->origem, "kitsu") ||
      contemSubstrDobrada(ci->origem, "crunchy") ||
      contemSubstrDobrada(ci->origem, "mal"))
    return 1;
  if (ga && (ga->canonMask & (1u << SR_GEN_ANIME))) return 1;
  return 0;
}

static int temporadasComprovadas(const CatItem *ci) {
  int i, cnt = 0;
  const char *p;
  if (!ci) return 0;
  if (ci->nTemporadas > 0) {
    int cap = ci->nTemporadas > CAT_TEMP_MAX ? CAT_TEMP_MAX : ci->nTemporadas;
    for (i = 0; i < cap; i++) if (ci->temporadas[i] > 0) cnt++;
    if (cnt > 0) return cnt;
  }
  p = ci->meta;
  while (p && *p) {
    if (isdigit((unsigned char)*p)) {
      long v = 0;
      const char *q = p;
      while (isdigit((unsigned char)*q)) v = v * 10 + (*q++ - '0');
      while (*q == ' ') q++;
      if (v > 0 && v <= 99 &&
          (!strncasecmp(q, "temporada", 9) || !strncasecmp(q, "season", 6) ||
           !strncasecmp(q, "temp", 4)))
        return (int)v;
    }
    p++;
  }
  return 0;
}

static int contemPalavraPura(const char *hay, const char *word) {
  size_t wl = strlen(word);
  const char *p = hay;
  while ((p = strstr(p, word)) != NULL) {
    int iniOk = (p == hay) || !isalpha((unsigned char)p[-1]);
    int fimOk = !isalpha((unsigned char)p[wl]);
    if (iniOk && fimOk) return 1;
    p += wl;
  }
  return 0;
}

static int idiomaFamCode(const char *raw) {
  char buf[16];
  if (!raw || !raw[0]) return 0;
  dobrarTokenAscii(raw, strlen(raw), buf, sizeof buf);
  if (!strncmp(buf, "pt", 2) || strstr(buf, "por")) return 1;
  if (!strncmp(buf, "en", 2)) return 2;
  if (!strncmp(buf, "es", 2) || strstr(buf, "spa")) return 3;
  if (!strncmp(buf, "fr", 2)) return 4;
  if (!strncmp(buf, "de", 2) || !strncmp(buf, "ger", 3)) return 5;
  if (!strncmp(buf, "it", 2)) return 6;
  if (!strncmp(buf, "ja", 2) || !strncmp(buf, "jp", 2)) return 7;
  return 0;
}

static int detectarLangMaskTexto(const char *t) {
  int m = 0;
  if (contemPalavraPura(t, "pt") || contemPalavraPura(t, "ptbr") ||
      strstr(t, "pt-br") || strstr(t, "pt br") || strstr(t, "pt-pt") ||
      strstr(t, "portugues") || strstr(t, "portuguese") ||
      contemPalavraPura(t, "br") || contemPalavraPura(t, "brasil"))
    m |= (1 << 1);
  if (contemPalavraPura(t, "en") || strstr(t, "en-us") ||
      strstr(t, "english") || strstr(t, "ingles"))
    m |= (1 << 2);
  if (contemPalavraPura(t, "es") || strstr(t, "es-419") ||
      strstr(t, "espanhol") || strstr(t, "espanol") || strstr(t, "spanish") ||
      strstr(t, "latino") || strstr(t, "castellano") || strstr(t, "doblado"))
    m |= (1 << 3);
  if (contemPalavraPura(t, "fr") || strstr(t, "french") || strstr(t, "frances"))
    m |= (1 << 4);
  if (contemPalavraPura(t, "de") || strstr(t, "german") ||
      strstr(t, "alemao") || strstr(t, "deutsch"))
    m |= (1 << 5);
  if (contemPalavraPura(t, "it") || strstr(t, "italian") || strstr(t, "italiano"))
    m |= (1 << 6);
  if (contemPalavraPura(t, "ja") || contemPalavraPura(t, "jp") ||
      strstr(t, "japanese") || strstr(t, "japones"))
    m |= (1 << 7);
  return m;
}

int sensepolitica_item_tem_dublado(const CatItem *ci, const char *idiomaPref) {
  char comb[768], raw[768];
  int prefFam, temMarcadorPt, temMarcadorOutro, langMask;
  if (!ci) return 0;
  snprintf(raw, sizeof raw, "%s %s %s", ci->meta, ci->origem, ci->provNome);
  dobrarTokenAscii(raw, strlen(raw), comb, sizeof comb);
  temMarcadorPt = strstr(comb, "dublado") != NULL ||
                  strstr(comb, "dublada") != NULL ||
                  strstr(comb, "dublagem") != NULL;
  temMarcadorOutro = contemPalavraPura(comb, "dubbed") ||
                     contemPalavraPura(comb, "dub") ||
                     strstr(comb, "dual audio") != NULL ||
                     strstr(comb, "multi audio") != NULL ||
                     strstr(comb, "doblado") != NULL;
  if (!temMarcadorPt && !temMarcadorOutro) return 0;

  prefFam = idiomaFamCode(idiomaPref && idiomaPref[0] ? idiomaPref : "pt");
  if (!prefFam) prefFam = 1;
  langMask = detectarLangMaskTexto(comb);

  if (langMask & (1 << prefFam)) return 1;
  if ((langMask & ~(1 << prefFam)) != 0) return 0;
  if (prefFam == 1 && temMarcadorPt) return 1;
  return 0;
}

int sensepolitica_tem_restricao_dura(const SensePolitica *p) {
  const SenseRegraLivre *l;
  if (!p) return 0;
  if (p->infantil || p->familia) return 1;
  if (p->regras.flags & (SR_F_SEM_TERROR | SR_F_FILME_ATE_105 |
                         SR_F_SEM_ANIME | SR_F_SEM_SERIES_LONGAS))
    return 1;
  l = &p->regras.livre;
  if (l->ativa && (l->polaridade == SR_POL_EXCLUIR ||
                   l->maxMinutos > 0 || l->maxTemporadas > 0))
    return 1;
  return 0;
}

void sensepolitica_atual(SensePoliticaSnap *snap) {
  const char *aud = NULL;
  if (!snap) return;
  memset(snap, 0, sizeof *snap);
  snap->pol.perfis = snap->buf;
  if (sensesofa_politica_copiar) {
    sensesofa_politica_copiar(snap);
  } else if (perfil_infantil_ativo && perfil_infantil_ativo()) {
    snap->pol.infantil = 1;
  }
  snap->pol.perfis = snap->buf;
  if (snap->pol.infantil) {
    snap->pol.nPerfis = 0;
    memset(&snap->pol.regras, 0, sizeof snap->pol.regras);
  } else if (senseregras_ativas) {
    (void)senseregras_ativas(&snap->pol.regras);
  }
  if (ling_audio_preferido) aud = ling_audio_preferido();
  if ((!aud || !aud[0]) && ling_audio) aud = ling_audio();
  snprintf(snap->pol.idiomaAudio, sizeof snap->pol.idiomaAudio, "%s",
           (aud && aud[0]) ? aud : "pt");
}

int sensepolitica_permite(const SensePolitica *p, const CatItem *ci) {
  GenAnalise ga;
  int idade, ehSer, analisou = 0;
  const SenseRegraLivre *l;

  if (!ci) return 0;
  if (!p) return 1;
  if (p->infantil) {
    if (!perfil_infantil_classif_ok(ci->classificacao)) return 0;
  }
  if (p->familia) {
    analisarGeneros(ci->genero, &ga);
    analisou = 1;
    if (ga.terror) return 0;
    idade = parseClassifIdade(ci->classificacao);
    if (idade >= 16) return 0;
    if (ga.suspense && (idade < 0 || idade >= 16)) return 0;
    if (idade < 0 && (!ga.familiar || ga.conflito)) return 0;
  }

  if (p->regras.flags || p->regras.livre.ativa) {
    if (!analisou) analisarGeneros(ci->genero, &ga);
    ehSer = ehSerieItem(ci);

    if (p->regras.flags & SR_F_SEM_TERROR) {
      if (ga.nGen <= 0 || ga.terror || (ga.canonMask & (1u << SR_GEN_TERROR)))
        return 0;
    }
    if (p->regras.flags & SR_F_FILME_ATE_105) {
      if (!ehSer) {
        int dur = duracaoMetaPuro(ci->meta);
        if (dur <= 0 || dur > 105) return 0;
      }
    }
    if (p->regras.flags & SR_F_SEM_ANIME) {
      if (ehAnimeConfirmado(ci, &ga)) return 0;
    }
    if (p->regras.flags & SR_F_SEM_SERIES_LONGAS) {
      if (ehSer) {
        int temps = temporadasComprovadas(ci);
        if (temps <= 0 || temps > 3) return 0;
      }
    }

    l = &p->regras.livre;
    if (l->ativa) {
      if (l->polaridade == SR_POL_EXCLUIR) {
        int tipoBate = (l->tipo == SR_TIPO_QUALQUER) ||
                       (l->tipo == SR_TIPO_FILME && !ehSer) ||
                       (l->tipo == SR_TIPO_SERIE && ehSer);
        if (tipoBate) {
          if (l->genero == SR_GEN_ANIME) {
            if (ehAnimeConfirmado(ci, &ga)) return 0;
          } else if (l->genero != SR_GEN_NENHUM && l->genero < SR_GEN_MAX) {
            if (ga.nGen <= 0 || (ga.canonMask & (1u << l->genero))) return 0;
          } else if (l->tipo != SR_TIPO_QUALQUER) {
            return 0;
          }
        }
      }
      if (l->maxMinutos > 0) {
        int aplicaMin = (l->tipo == SR_TIPO_QUALQUER) ||
                        (l->tipo == SR_TIPO_FILME && !ehSer) ||
                        (l->tipo == SR_TIPO_SERIE && ehSer);
        if (aplicaMin) {
          int dur = duracaoMetaPuro(ci->meta);
          if (dur <= 0 || dur > (int)l->maxMinutos) return 0;
        }
      }
      if (l->maxTemporadas > 0 && ehSer) {
        int temps = temporadasComprovadas(ci);
        if (temps <= 0 || temps > (int)l->maxTemporadas) return 0;
      }
    }
  }
  return 1;
}

int sensepolitica_bonus_ficha(const SensePolitica *p, const CatItem *ci,
                              const void *fichaOpt) {
  const FarolFicha *f = (const FarolFicha *)fichaOpt;
  GenAnalise ga;
  int bonus = 0;
  if (!p || !ci) return 0;
  analisarGeneros(ci->genero, &ga);
  if (p->familia && ga.bonusFam > 0) bonus += ga.bonusFam;
  if ((p->regras.flags & SR_F_PREFIRO_DUBLADO) ||
      (p->regras.livre.ativa && p->regras.livre.audio == SR_AUDIO_DUBLADO)) {
    if (sensepolitica_item_tem_dublado(ci, p->idiomaAudio)) bonus += 95;
  }
  if (p->regras.livre.ativa && p->regras.livre.polaridade == SR_POL_PREFERIR) {
    int ehSer = ehSerieItem(ci);
    if (p->regras.livre.genero == SR_GEN_ANIME) {
      if (ehAnimeConfirmado(ci, &ga)) bonus += 100;
    } else if (p->regras.livre.genero > 0 && p->regras.livre.genero < SR_GEN_MAX &&
               (ga.canonMask & (1u << p->regras.livre.genero))) {
      bonus += 100;
    }
    if ((p->regras.livre.tipo == SR_TIPO_FILME && !ehSer) ||
        (p->regras.livre.tipo == SR_TIPO_SERIE && ehSer))
      bonus += 40;
  }
  if (!p->infantil && p->nPerfis >= 2 && p->perfis) {
    int k;
    int32_t minA = 0, soma = 0;
    for (k = 0; k < p->nPerfis && k < SENSE_SOFA_MAX; k++) {
      int32_t a = afinPerfilItem(&p->perfis[k], ci, &ga, f);
      if (k == 0 || a < minA) minA = a;
      soma += a;
    }
    if (k > 0) {
      int32_t media = soma / k;
      // Escala equilibrada: piso (menor afinidade) manda, media desempata.
      int32_t combin = (minA * 2 + media) / 64;
      if (combin > 400) combin = 400;
      if (combin < -400) combin = -400;
      bonus += combin;
    }
  }
  return bonus;
}

int sensepolitica_bonus(const SensePolitica *p, const CatItem *ci) {
  return sensepolitica_bonus_ficha(p, ci, NULL);
}

int sensepolitica_ordenar_sofa(const SensePolitica *p,
                               const CatItem *const *itens,
                               int *indices, int n) {
  int32_t minArr[128], medArr[128];
  int ord[128], i, j, capN;
  if (!p || !itens || !indices || n <= 1 || p->infantil || p->nPerfis < 2 || !p->perfis)
    return n > 0 ? n : 0;
  capN = n > 128 ? 128 : n;
  for (i = 0; i < capN; i++) {
    GenAnalise ga;
    int32_t minA = 0, soma = 0;
    int k;
    ord[i] = i;
    if (!itens[i]) { minArr[i] = -1000000; medArr[i] = -1000000; continue; }
    analisarGeneros(itens[i]->genero, &ga);
    for (k = 0; k < p->nPerfis && k < SENSE_SOFA_MAX; k++) {
      int32_t a = afinPerfilItem(&p->perfis[k], itens[i], &ga, NULL);
      if (k == 0 || a < minA) minA = a;
      soma += a;
    }
    minArr[i] = minA + (p->familia ? (int32_t)ga.bonusFam * 64 : 0);
    medArr[i] = (k > 0 ? soma / k : 0) + (p->familia ? (int32_t)ga.bonusFam * 64 : 0);
  }
  // Ordenacao estavel: menor afinidade desc -> media desc -> ordem original asc.
  for (i = 1; i < capN; i++) {
    int key = ord[i];
    j = i - 1;
    while (j >= 0) {
      int o = ord[j];
      int antes = (minArr[key] > minArr[o]) ||
                  (minArr[key] == minArr[o] && medArr[key] > medArr[o]) ||
                  (minArr[key] == minArr[o] && medArr[key] == medArr[o] && key < o);
      if (!antes) break;
      ord[j + 1] = o;
      j--;
    }
    ord[j + 1] = key;
  }
  {
    int tmp[128];
    for (i = 0; i < capN; i++) tmp[i] = indices[ord[i]];
    for (i = 0; i < capN; i++) indices[i] = tmp[i];
  }
  return capN;
}
