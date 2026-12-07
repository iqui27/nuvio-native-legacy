// NUVIO SENSE — REGRAS PERMANENTES POR PERFIL E COMPILADOR LOCAL (Onda 3 Lote D).
// Ver senseregras.h. Sem SDL, sem rede, sem armazenamento por thread e sem logs.
#include "senseregras.h"
#include "faroltexto.h"
#include <ctype.h>
#include <errno.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#if defined(__APPLE__) && (defined(__GNUC__) || defined(__clang__))
extern const char *dados_dir(void) __attribute__((weak_import));
extern int         perfis_ativo(void) __attribute__((weak_import));
extern int         perfis_sessao_atual(uint64_t geracao) __attribute__((weak_import));
extern int         perfil_infantil(int idx) __attribute__((weak_import));
extern int         perfil_ajustes_travados(int idx) __attribute__((weak_import));
extern int         seguro_perfil_ativo(void) __attribute__((weak_import));
extern const char *i18n(const char *s) __attribute__((weak_import));
extern void        faroldica_regras_atualizadas(void) __attribute__((weak_import));
#elif defined(__GNUC__) || defined(__clang__)
#pragma weak dados_dir
#pragma weak perfis_ativo
#pragma weak perfis_sessao_atual
#pragma weak perfil_infantil
#pragma weak perfil_ajustes_travados
#pragma weak seguro_perfil_ativo
#pragma weak i18n
#pragma weak faroldica_regras_atualizadas
extern const char *dados_dir(void);
extern int         perfis_ativo(void);
extern int         perfis_sessao_atual(uint64_t geracao);
extern int         perfil_infantil(int idx);
extern int         perfil_ajustes_travados(int idx);
extern int         seguro_perfil_ativo(void);
extern const char *i18n(const char *s);
extern void        faroldica_regras_atualizadas(void);
#endif

static const char *srTr(const char *s) {
  return (i18n && s) ? i18n(s) : s;
}

static pthread_mutex_t srMx = PTHREAD_MUTEX_INITIALIZER;
static atomic_uint     srTmpSeq = ATOMIC_VAR_INIT(0);
static struct {
  int         cachePerfil;
  int         carregado;
  uint64_t    revisao;
  SenseRegras regras;
} SR;

static int regrasValidas(const SenseRegras *r) {
  const SenseRegraLivre *l;
  if (!r) return 0;
  if (r->flags & ~SR_F_TODAS) return 0;
  l = &r->livre;
  if (l->ativa > 1) return 0;
  if (l->genero >= SR_GEN_MAX) return 0;
  if (l->polaridade > SR_POL_EXCLUIR) return 0;
  if (l->tipo > SR_TIPO_SERIE) return 0;
  if (l->audio > SR_AUDIO_ORIGINAL) return 0;
  if (l->maxMinutos != 0 && (l->maxMinutos < 15 || l->maxMinutos > 300)) return 0;
  if (l->maxTemporadas != 0 && (l->maxTemporadas < 1 || l->maxTemporadas > 20)) return 0;
  if (!l->ativa) {
    if (l->genero || l->polaridade || l->tipo || l->maxMinutos || l->maxTemporadas || l->audio)
      return 0;
  } else {
    if (!l->genero && !l->maxMinutos && !l->maxTemporadas && !l->audio &&
        !(l->polaridade == SR_POL_EXCLUIR && l->tipo != SR_TIPO_QUALQUER))
      return 0;
  }
  return 1;
}

static int nomeArquivo(int perfil, char *dst, size_t cap) {
  if (perfil < 1 || perfil > 8 || !dst || cap < 32) return 0;
  return snprintf(dst, cap, "sense-regras-p%d.txt", perfil) < (int)cap;
}

static int caminhoArquivo(int perfil, char *dst, size_t cap) {
  const char *d = dados_dir ? dados_dir() : NULL;
  char nome[32];
  if (!d || !d[0] || !nomeArquivo(perfil, nome, sizeof nome)) return 0;
  return snprintf(dst, cap, "%s/%s", d, nome) < (int)cap;
}

static int parsearArquivo(const char *txt, size_t len, int perfilEsp, SenseRegras *out) {
  unsigned pLido = 0, fl = 0;
  unsigned at = 0, ge = 0, po = 0, ti = 0, mm = 0, mt = 0, au = 0;
  char linha[128];
  size_t pos = 0;
  int viuCab = 0, viuPerfil = 0, viuFlags = 0, viuLivre = 0;
  SenseRegras tmp;

  memset(out, 0, sizeof *out);
  memset(&tmp, 0, sizeof tmp);

  while (pos < len) {
    size_t n = 0;
    while (pos < len && txt[pos] != '\n' && txt[pos] != '\r') {
      if (n + 1 < sizeof linha) linha[n++] = txt[pos];
      else return 0;
      pos++;
    }
    linha[n] = 0;
    while (pos < len && (txt[pos] == '\n' || txt[pos] == '\r')) pos++;
    if (!linha[0]) continue;

    if (!viuCab) {
      if (strcmp(linha, "SR 1") != 0) return 0;
      viuCab = 1;
      continue;
    }
    if (!strncmp(linha, "perfil ", 7)) {
      char *end = NULL;
      unsigned long v = strtoul(linha + 7, &end, 10);
      if (!end || *end || v != (unsigned long)perfilEsp) return 0;
      pLido = (unsigned)v;
      viuPerfil = 1;
    } else if (!strncmp(linha, "flags ", 6)) {
      char *end = NULL;
      unsigned long v = strtoul(linha + 6, &end, 10);
      if (!end || *end || v > SR_F_TODAS) return 0;
      fl = (unsigned)v;
      viuFlags = 1;
    } else if (!strncmp(linha, "livre ", 6)) {
      int extra = -1;
      if (sscanf(linha + 6, "%u %u %u %u %u %u %u%n",
                 &at, &ge, &po, &ti, &mm, &mt, &au, &extra) != 7 ||
          extra < 0 || linha[6 + extra] != 0)
        return 0;
      viuLivre = 1;
    } else {
      return 0;
    }
  }

  if (!viuCab || !viuPerfil || !viuFlags || !viuLivre || (int)pLido != perfilEsp)
    return 0;
  tmp.flags = (uint32_t)fl;
  tmp.livre.ativa = (uint8_t)at;
  tmp.livre.genero = (uint8_t)ge;
  tmp.livre.polaridade = (uint8_t)po;
  tmp.livre.tipo = (uint8_t)ti;
  tmp.livre.maxMinutos = (uint16_t)mm;
  tmp.livre.maxTemporadas = (uint8_t)mt;
  tmp.livre.audio = (uint8_t)au;
  if (!regrasValidas(&tmp)) return 0;
  *out = tmp;
  return 1;
}

int senseregras_ler(int perfil, SenseRegras *out) {
  char cam[640], buf[1024];
  struct stat st;
  FILE *f;
  size_t nr;
  int ok;

  if (!out) return 0;
  memset(out, 0, sizeof *out);
  if (perfil < 1 || perfil > 8) return 0;
  if (!caminhoArquivo(perfil, cam, sizeof cam)) return 1;

  if (stat(cam, &st) != 0) {
    if (errno == ENOENT) return 1; // Arquivo ausente equivale a regras vazias.
    return 0;
  }
  if (!S_ISREG(st.st_mode) || st.st_size <= 0 || st.st_size > 1024)
    return 0;

  f = fopen(cam, "rb");
  if (!f) return 0;
  nr = fread(buf, 1, sizeof buf - 1, f);
  fclose(f);
  if (nr != (size_t)st.st_size) return 0;
  buf[nr] = 0;

  ok = parsearArquivo(buf, nr, perfil, out);
  if (!ok) memset(out, 0, sizeof *out);
  return ok;
}

int senseregras_ativas(SenseRegras *out) {
  int p, locked = 0;
  SenseRegras local;
  if (!out) return 0;
  memset(out, 0, sizeof *out);

  p = perfis_ativo ? perfis_ativo() : 1;
  if (p < 1 || p > 8) return 0;
  if (perfil_infantil && perfil_infantil(p)) locked = 1;
  if (seguro_perfil_ativo && seguro_perfil_ativo()) locked = 1;
  if (locked) return 1;

  pthread_mutex_lock(&srMx);
  if (SR.carregado && SR.cachePerfil == p) {
    *out = SR.regras;
    pthread_mutex_unlock(&srMx);
    return 1;
  }
  pthread_mutex_unlock(&srMx);

  memset(&local, 0, sizeof local);
  (void)senseregras_ler(p, &local);

  pthread_mutex_lock(&srMx);
  if (!SR.carregado || SR.cachePerfil != p) {
    SR.cachePerfil = p;
    SR.regras = local;
    SR.carregado = 1;
  }
  *out = SR.regras;
  pthread_mutex_unlock(&srMx);
  return 1;
}

uint64_t senseregras_revisao(void) {
  uint64_t r;
  pthread_mutex_lock(&srMx);
  r = SR.revisao;
  pthread_mutex_unlock(&srMx);
  return r;
}

int senseregras_gravar(int perfil, uint64_t sessao, const SenseRegras *nova) {
  char cam[640], tmp[680], buf[256];
  int len, ok = 0;
  unsigned seq;
  FILE *f;
  SenseRegras limpa;

  if (!nova || perfil < 1 || perfil > 8) return 0;
  if (perfis_sessao_atual && (!sessao || !perfis_sessao_atual(sessao))) return 0;
  if (perfil_infantil && perfil_infantil(perfil)) return 0;
  if (perfil_ajustes_travados && perfil_ajustes_travados(perfil)) return 0;
  if (seguro_perfil_ativo && seguro_perfil_ativo()) return 0;

  limpa = *nova;
  limpa.flags &= SR_F_TODAS;
  if (!limpa.livre.ativa) memset(&limpa.livre, 0, sizeof limpa.livre);
  if (!regrasValidas(&limpa)) return 0;
  if (!caminhoArquivo(perfil, cam, sizeof cam)) return 0;

  len = snprintf(buf, sizeof buf,
                 "SR 1\nperfil %d\nflags %u\nlivre %u %u %u %u %u %u %u\n",
                 perfil, (unsigned)limpa.flags,
                 (unsigned)limpa.livre.ativa,
                 (unsigned)limpa.livre.genero,
                 (unsigned)limpa.livre.polaridade,
                 (unsigned)limpa.livre.tipo,
                 (unsigned)limpa.livre.maxMinutos,
                 (unsigned)limpa.livre.maxTemporadas,
                 (unsigned)limpa.livre.audio);
  if (len <= 0 || len >= (int)sizeof buf) return 0;

  seq = atomic_fetch_add(&srTmpSeq, 1u) & 0xffffu;
  if (snprintf(tmp, sizeof tmp, "%s.tmp.%u", cam, seq) >= (int)sizeof tmp) return 0;

  f = fopen(tmp, "wb");
  if (!f) return 0;
  ok = (fwrite(buf, 1, (size_t)len, f) == (size_t)len);
  if (fflush(f) != 0) ok = 0;
  if (fclose(f) != 0) ok = 0;
  if (!ok) {
    remove(tmp);
    return 0;
  }

  pthread_mutex_lock(&srMx);
  if (perfis_sessao_atual && !perfis_sessao_atual(sessao)) {
    ok = 0;
  } else if (rename(tmp, cam) == 0) {
    SR.cachePerfil = perfil;
    SR.regras = limpa;
    SR.carregado = 1;
    SR.revisao++;
    ok = 1;
  } else {
    ok = 0;
  }
  pthread_mutex_unlock(&srMx);

  if (!ok) remove(tmp);
  else if (faroldica_regras_atualizadas) faroldica_regras_atualizadas();
  return ok;
}

void senseregras_apagar_perfil(int perfil) {
  char cam[640];
  if (perfil < 1 || perfil > 8) return;
  if (caminhoArquivo(perfil, cam, sizeof cam)) remove(cam);
  pthread_mutex_lock(&srMx);
  if (SR.cachePerfil == perfil) {
    memset(&SR.regras, 0, sizeof SR.regras);
    SR.carregado = 0;
    SR.cachePerfil = 0;
  }
  SR.revisao++;
  pthread_mutex_unlock(&srMx);
}

void senseregras_esquecer(void) {
  int p;
  for (p = 1; p <= 8; p++) {
    char cam[640];
    if (caminhoArquivo(p, cam, sizeof cam)) remove(cam);
  }
  pthread_mutex_lock(&srMx);
  memset(&SR.regras, 0, sizeof SR.regras);
  SR.carregado = 0;
  SR.cachePerfil = 0;
  SR.revisao++;
  pthread_mutex_unlock(&srMx);
}

// -------------------------------------------- compilador de frase fechada ----

static int temPiiOuControle(const char *s) {
  size_t i;
  if (!s) return 1;
  for (i = 0; s[i]; i++) {
    unsigned char c = (unsigned char)s[i];
    if (c < 0x20 || c == 0x7f) return 1;
    if (c == '@') return 1;
  }
  for (i = 0; s[i]; i++) {
    if (s[i] == ':' && s[i + 1] == '/' && s[i + 2] == '/') return 1;
    if ((s[i] == 'w' || s[i] == 'W') &&
        (s[i + 1] == 'w' || s[i + 1] == 'W') &&
        (s[i + 2] == 'w' || s[i + 2] == 'W') &&
        s[i + 3] == '.')
      return 1;
  }
  return 0;
}

static void dobrarFrase(const char *src, char *dst, size_t cap) {
  size_t i = 0, o = 0, len = strlen(src);
  while (i < len && o + 1 < cap) {
    unsigned char c = (unsigned char)src[i];
    if (c < 0x80) {
      if (c >= 'A' && c <= 'Z') c = (unsigned char)(c - 'A' + 'a');
      if (c == '.' || c == ',' || c == ';' || c == '!' || c == '?' ||
          c == '/' || c == '-' || c == '(' || c == ')' || c == '[' ||
          c == ']' || c == '"' || c == '\'' || c == ':')
        c = ' ';
      dst[o++] = (char)c;
      i++;
    } else if (c == 0xC3 && i + 1 < len) {
      unsigned char d = (unsigned char)src[i + 1];
      char sub = ' ';
      if ((d >= 0x80 && d <= 0x85) || (d >= 0xA0 && d <= 0xA5)) sub = 'a';
      else if (d == 0x87 || d == 0xA7) sub = 'c';
      else if ((d >= 0x88 && d <= 0x8B) || (d >= 0xA8 && d <= 0xAB)) sub = 'e';
      else if ((d >= 0x8C && d <= 0x8F) || (d >= 0xAC && d <= 0xAF)) sub = 'i';
      else if (d == 0x91 || d == 0xB1) sub = 'n';
      else if ((d >= 0x92 && d <= 0x96) || (d >= 0xB2 && d <= 0xB6)) sub = 'o';
      else if ((d >= 0x99 && d <= 0x9C) || (d >= 0xB9 && d <= 0xBC)) sub = 'u';
      else if (d == 0x9D || d == 0xBD || d == 0xBF) sub = 'y';
      dst[o++] = sub;
      i += 2;
    } else if (c == 0xC2 && i + 1 < len) {
      dst[o++] = ' ';
      i += 2;
    } else {
      i++;
    }
  }
  dst[o] = 0;
}

static int ehDigitos(const char *s, int *valOut) {
  long v;
  char *end = NULL;
  if (!s || !isdigit((unsigned char)s[0])) return 0;
  v = strtol(s, &end, 10);
  if (!end || *end || v < 0 || v > 10000) return 0;
  *valOut = (int)v;
  return 1;
}

static int parseHoraCompacta(const char *s, int *minOut, int *errOut) {
  const char *p = s;
  long h = 0, m = 0;
  if (!s || !isdigit((unsigned char)*p)) return 0;
  while (isdigit((unsigned char)*p)) { h = h * 10 + (*p++ - '0'); if (h > 99) return 0; }
  if (*p == 'h') {
    p++;
    if (*p) {
      if (!isdigit((unsigned char)*p)) return 0;
      while (isdigit((unsigned char)*p)) { m = m * 10 + (*p++ - '0'); if (m > 99) return 0; }
      if (*p && strcmp(p, "min") != 0 && strcmp(p, "m") != 0) return 0;
    }
    if (m >= 60) { *errOut = 1; return 1; }
    *minOut = (int)(h * 60 + m);
    return 1;
  }
  if (!strcmp(p, "min") || !strcmp(p, "mins") || !strcmp(p, "m")) {
    *minOut = (int)h;
    return 1;
  }
  return 0;
}

static int ehUnidadeMin(const char *s) {
  return !strcmp(s, "min") || !strcmp(s, "mins") || !strcmp(s, "m") ||
         !strcmp(s, "minuto") || !strcmp(s, "minutos") ||
         !strcmp(s, "minute") || !strcmp(s, "minutes");
}

static int ehUnidadeHora(const char *s) {
  return !strcmp(s, "h") || !strcmp(s, "hr") || !strcmp(s, "hrs") ||
         !strcmp(s, "hora") || !strcmp(s, "horas") ||
         !strcmp(s, "hour") || !strcmp(s, "hours");
}

static int ehUnidadeTemp(const char *s) {
  return !strcmp(s, "temporada") || !strcmp(s, "temporadas") ||
         !strcmp(s, "temp") || !strcmp(s, "temps") ||
         !strcmp(s, "season") || !strcmp(s, "seasons");
}

static int ehExcluirWord(const char *s) {
  static const char *const W[] = {
    "nunca", "nao", "sem", "evite", "evitar", "exclua", "excluir",
    "odeio", "zero", "never", "no", "avoid", "exclude", "without"
  };
  size_t i;
  for (i = 0; i < sizeof W / sizeof W[0]; i++) if (!strcmp(s, W[i])) return 1;
  return 0;
}

static int ehPreferirWord(const char *s) {
  static const char *const W[] = {
    "prefiro", "preferir", "gosto", "quero", "adoro", "mais",
    "so", "apenas", "prefer", "like", "only", "more"
  };
  size_t i;
  for (i = 0; i < sizeof W / sizeof W[0]; i++) if (!strcmp(s, W[i])) return 1;
  return 0;
}

static int ehFilmeWord(const char *s) {
  return !strcmp(s, "filme") || !strcmp(s, "filmes") ||
         !strcmp(s, "movie") || !strcmp(s, "movies");
}

static int ehSerieWord(const char *s) {
  return !strcmp(s, "serie") || !strcmp(s, "series") ||
         !strcmp(s, "seriado") || !strcmp(s, "seriados") ||
         !strcmp(s, "show") || !strcmp(s, "shows");
}

static int canonGeneroToken(const char *s) {
  static const struct { const char *tok; uint8_t id; } T[] = {
    { "acao", SR_GEN_ACAO }, { "action", SR_GEN_ACAO },
    { "aventura", SR_GEN_AVENTURA }, { "aventuras", SR_GEN_AVENTURA },
    { "adventure", SR_GEN_AVENTURA }, { "adventures", SR_GEN_AVENTURA },
    { "animacao", SR_GEN_ANIMACAO }, { "animacoes", SR_GEN_ANIMACAO },
    { "animation", SR_GEN_ANIMACAO },
    { "anime", SR_GEN_ANIME }, { "animes", SR_GEN_ANIME },
    { "comedia", SR_GEN_COMEDIA }, { "comedias", SR_GEN_COMEDIA },
    { "comedy", SR_GEN_COMEDIA }, { "comedies", SR_GEN_COMEDIA },
    { "crime", SR_GEN_CRIME }, { "crimes", SR_GEN_CRIME },
    { "policial", SR_GEN_CRIME }, { "criminal", SR_GEN_CRIME },
    { "documentario", SR_GEN_DOCUMENTARIO }, { "documentarios", SR_GEN_DOCUMENTARIO },
    { "documentary", SR_GEN_DOCUMENTARIO }, { "documentaries", SR_GEN_DOCUMENTARIO },
    { "drama", SR_GEN_DRAMA }, { "dramas", SR_GEN_DRAMA },
    { "familia", SR_GEN_FAMILIA }, { "familiar", SR_GEN_FAMILIA },
    { "family", SR_GEN_FAMILIA }, { "kids", SR_GEN_FAMILIA },
    { "infantil", SR_GEN_FAMILIA },
    { "fantasia", SR_GEN_FANTASIA }, { "fantasias", SR_GEN_FANTASIA },
    { "fantasy", SR_GEN_FANTASIA },
    { "ficcao", SR_GEN_FICCAO }, { "scifi", SR_GEN_FICCAO },
    { "romance", SR_GEN_ROMANCE }, { "romances", SR_GEN_ROMANCE },
    { "romantico", SR_GEN_ROMANCE }, { "romantica", SR_GEN_ROMANCE },
    { "suspense", SR_GEN_SUSPENSE }, { "thriller", SR_GEN_SUSPENSE },
    { "thrillers", SR_GEN_SUSPENSE },
    { "terror", SR_GEN_TERROR }, { "horror", SR_GEN_TERROR }
  };
  size_t i;
  for (i = 0; i < sizeof T / sizeof T[0]; i++)
    if (!strcmp(s, T[i].tok)) return T[i].id;
  return SR_GEN_NENHUM;
}

static int ehConector(const char *s) {
  static const char *const C[] = {
    "recomende", "recomendar", "recomendacao", "recomendacoes",
    "recommend", "mostrar", "mostre", "show", "ver", "assistir", "watch",
    "audio", "som", "idioma", "language", "sound", "and",
    "de", "do", "da", "dos", "das", "em", "no", "na", "nos", "nas",
    "com", "ate", "maximo", "menos", "por", "favor", "me", "eu",
    "um", "uma", "uns", "umas", "e", "para", "pra", "sempre",
    "regra", "regras", "que", "tenha", "tenham", "with", "up", "to",
    "max", "under", "less", "than", "of", "the", "a", "an", "always"
  };
  size_t i;
  for (i = 0; i < sizeof C / sizeof C[0]; i++) if (!strcmp(s, C[i])) return 1;
  return 0;
}

int senseregras_compilar_ex(const char *frase, SenseRegraLivre *out, int *parcialOut) {
  char dobrada[384], tok[48][48];
  int nTok = 0, i = 0, unknowns = 0, contradicao = 0;
  int hasExcluir = 0, hasPreferir = 0, longSeries = 0, curto = 0;
  SenseRegraLivre cand;

  if (parcialOut) *parcialOut = 0;
  if (!out) return 0;
  memset(out, 0, sizeof *out);
  if (!frase || !frase[0] || strlen(frase) >= sizeof dobrada) return 0;
  if (temPiiOuControle(frase)) return 0;

  dobrarFrase(frase, dobrada, sizeof dobrada);
  {
    const char *p = dobrada;
    while (*p && nTok < 48) {
      size_t k = 0;
      while (*p == ' ' || *p == '\t') p++;
      if (!*p) break;
      while (*p && *p != ' ' && *p != '\t') {
        if (k + 1 < sizeof tok[0]) tok[nTok][k++] = *p;
        p++;
      }
      tok[nTok][k] = 0;
      nTok++;
    }
  }
  if (nTok == 0) return 0;

  memset(&cand, 0, sizeof cand);
  for (i = 0; i < nTok; i++) {
    const char *t = tok[i];
    int nVal = 0, minVal = 0, hErr = 0, gen;

    if (i + 1 < nTok &&
        ((!strcmp(t, "ficcao") && !strcmp(tok[i + 1], "cientifica")) ||
         (!strcmp(t, "sci") && !strcmp(tok[i + 1], "fi")))) {
      if (cand.genero && cand.genero != SR_GEN_FICCAO) contradicao = 1;
      cand.genero = SR_GEN_FICCAO;
      i++;
      continue;
    }

    if (ehDigitos(t, &nVal) && i + 1 < nTok) {
      if (ehUnidadeHora(tok[i + 1])) {
        int total = nVal * 60;
        i++;
        if (i + 1 < nTok && ehDigitos(tok[i + 1], &minVal)) {
          if (minVal >= 60) contradicao = 1;
          total += minVal;
          i++;
          if (i + 1 < nTok && ehUnidadeMin(tok[i + 1])) i++;
        }
        if (total < 15 || total > 300) contradicao = 1;
        else if (cand.maxMinutos && cand.maxMinutos != (uint16_t)total) contradicao = 1;
        else cand.maxMinutos = (uint16_t)total;
        continue;
      }
      if (ehUnidadeMin(tok[i + 1])) {
        if (nVal < 15 || nVal > 300) contradicao = 1;
        else if (cand.maxMinutos && cand.maxMinutos != (uint16_t)nVal) contradicao = 1;
        else cand.maxMinutos = (uint16_t)nVal;
        i++;
        continue;
      }
      if (ehUnidadeTemp(tok[i + 1])) {
        if (nVal < 1 || nVal > 20) contradicao = 1;
        else if (cand.maxTemporadas && cand.maxTemporadas != (uint8_t)nVal) contradicao = 1;
        else cand.maxTemporadas = (uint8_t)nVal;
        i++;
        continue;
      }
    }

    if (parseHoraCompacta(t, &minVal, &hErr)) {
      if (hErr || minVal < 15 || minVal > 300) contradicao = 1;
      else if (cand.maxMinutos && cand.maxMinutos != (uint16_t)minVal) contradicao = 1;
      else cand.maxMinutos = (uint16_t)minVal;
      continue;
    }

    if (ehExcluirWord(t)) { hasExcluir = 1; continue; }
    if (ehPreferirWord(t)) { hasPreferir = 1; continue; }

    if (ehFilmeWord(t)) {
      if (cand.tipo == SR_TIPO_SERIE) contradicao = 1;
      cand.tipo = SR_TIPO_FILME;
      continue;
    }
    if (ehSerieWord(t)) {
      if (cand.tipo == SR_TIPO_FILME) contradicao = 1;
      cand.tipo = SR_TIPO_SERIE;
      continue;
    }

    if (!strcmp(t, "longa") || !strcmp(t, "longas") || !strcmp(t, "longo") ||
        !strcmp(t, "longos") || !strcmp(t, "long")) {
      longSeries = 1;
      continue;
    }
    if (!strcmp(t, "curto") || !strcmp(t, "curtos") || !strcmp(t, "curta") ||
        !strcmp(t, "curtas") || !strcmp(t, "short")) {
      curto = 1;
      continue;
    }

    if (!strcmp(t, "dublado") || !strcmp(t, "dublada") || !strcmp(t, "dublados") ||
        !strcmp(t, "dubladas") || !strcmp(t, "dubbed")) {
      if (cand.audio == SR_AUDIO_ORIGINAL) contradicao = 1;
      cand.audio = SR_AUDIO_DUBLADO;
      continue;
    }
    if (!strcmp(t, "original") || !strcmp(t, "legendado") ||
        !strcmp(t, "legendada") || !strcmp(t, "subtitled")) {
      if (cand.audio == SR_AUDIO_DUBLADO) contradicao = 1;
      cand.audio = SR_AUDIO_ORIGINAL;
      continue;
    }

    gen = canonGeneroToken(t);
    if (gen != SR_GEN_NENHUM) {
      if (cand.genero && cand.genero != (uint8_t)gen) contradicao = 1;
      cand.genero = (uint8_t)gen;
      continue;
    }

    if (ehConector(t)) continue;
    unknowns++;
  }

  if (longSeries) {
    if (cand.tipo == SR_TIPO_SERIE && hasExcluir && !hasPreferir && !cand.genero && !cand.audio) {
      if (!cand.maxTemporadas) cand.maxTemporadas = 3;
      hasExcluir = 0;
      hasPreferir = 1;
    } else if (longSeries && !hasExcluir) {
      contradicao = 1;
    }
  }
  if (curto) {
    if (hasExcluir) contradicao = 1;
    else if (cand.tipo == SR_TIPO_SERIE && !cand.maxTemporadas) cand.maxTemporadas = 3;
    else if (!cand.maxMinutos) cand.maxMinutos = 90;
  }

  if (hasExcluir && hasPreferir) contradicao = 1;
  else if (hasExcluir) {
    cand.polaridade = SR_POL_EXCLUIR;
    if ((!cand.genero && cand.tipo == SR_TIPO_QUALQUER) || cand.audio != SR_AUDIO_QUALQUER)
      contradicao = 1;
  } else {
    cand.polaridade = SR_POL_PREFERIR;
  }

  if (cand.genero || cand.maxMinutos || cand.maxTemporadas || cand.audio ||
      (cand.polaridade == SR_POL_EXCLUIR && cand.tipo != SR_TIPO_QUALQUER)) {
    cand.ativa = 1;
  }

  if (contradicao || !cand.ativa) return 0;

  if (unknowns > 0) {
    *out = cand;
    if (parcialOut) *parcialOut = 1;
    return 0;
  }

  *out = cand;
  return 1;
}

int senseregras_compilar(const char *frase, SenseRegraLivre *out) {
  return senseregras_compilar_ex(frase, out, NULL);
}

static const char *generoRotuloPt(int g) {
  switch (g) {
    case SR_GEN_ACAO:         return "Ação";
    case SR_GEN_AVENTURA:     return "Aventura";
    case SR_GEN_ANIMACAO:     return "Animação";
    case SR_GEN_ANIME:        return "Anime";
    case SR_GEN_COMEDIA:      return "Comédia";
    case SR_GEN_CRIME:        return "Crime";
    case SR_GEN_DOCUMENTARIO: return "Documentário";
    case SR_GEN_DRAMA:        return "Drama";
    case SR_GEN_FAMILIA:      return "Família";
    case SR_GEN_FANTASIA:     return "Fantasia";
    case SR_GEN_FICCAO:       return "Ficção científica";
    case SR_GEN_ROMANCE:      return "Romance";
    case SR_GEN_SUSPENSE:     return "Suspense";
    case SR_GEN_TERROR:       return "Terror";
    default:                  return "";
  }
}

const char *senseregras_genero_chave(int genero) {
  switch (genero) {
    case SR_GEN_ACAO:         return "acao";
    case SR_GEN_AVENTURA:     return "aventura";
    case SR_GEN_ANIMACAO:     return "animacao";
    case SR_GEN_ANIME:        return "anime";
    case SR_GEN_COMEDIA:      return "comedia";
    case SR_GEN_CRIME:        return "crime";
    case SR_GEN_DOCUMENTARIO: return "documentario";
    case SR_GEN_DRAMA:        return "drama";
    case SR_GEN_FAMILIA:      return "familia";
    case SR_GEN_FANTASIA:     return "fantasia";
    case SR_GEN_FICCAO:       return "ficcao";
    case SR_GEN_ROMANCE:      return "romance";
    case SR_GEN_SUSPENSE:     return "suspense";
    case SR_GEN_TERROR:       return "terror";
    default:                  return "";
  }
}

int senseregras_reconstruir(const SenseRegraLivre *r, char *dst, size_t cap) {
  char subj[96] = "", base[160] = "", sufixo[128] = "";
  const char *genPt;

  if (!dst || !cap) return 0;
  dst[0] = 0;
  if (!r || !r->ativa) return 0;

  genPt = generoRotuloPt(r->genero);
  if (r->tipo != SR_TIPO_QUALQUER && genPt[0]) {
    snprintf(subj, sizeof subj, "%s %s",
             srTr(r->tipo == SR_TIPO_FILME ? "Filmes" : "Séries"),
             srTr(genPt));
  } else if (genPt[0]) {
    snprintf(subj, sizeof subj, "%s", srTr(genPt));
  } else if (r->tipo != SR_TIPO_QUALQUER) {
    snprintf(subj, sizeof subj, "%s",
             srTr(r->tipo == SR_TIPO_FILME ? "Filmes" : "Séries"));
  } else if (r->audio != SR_AUDIO_QUALQUER) {
    snprintf(subj, sizeof subj, "%s",
             srTr(r->audio == SR_AUDIO_DUBLADO ? "Dublado" : "Original"));
  }

  if (r->maxMinutos > 0) {
    snprintf(sufixo, sizeof sufixo, srTr(FT_SENSE_REGRA_MINUTOS), (int)r->maxMinutos);
  }
  if (r->maxTemporadas > 0) {
    size_t sl = strlen(sufixo);
    char tmp[64];
    snprintf(tmp, sizeof tmp, srTr(FT_SENSE_REGRA_TEMPORADAS), (int)r->maxTemporadas);
    if (sl > 0 && sl + 1 < sizeof sufixo)
      snprintf(sufixo + sl, sizeof sufixo - sl, " %s", tmp);
    else
      snprintf(sufixo, sizeof sufixo, "%s", tmp);
  }
  if (r->audio != SR_AUDIO_QUALQUER &&
      (genPt[0] || r->tipo != SR_TIPO_QUALQUER)) {
    size_t sl = strlen(sufixo);
    const char *auTxt = srTr(r->audio == SR_AUDIO_DUBLADO ? "Dublado" : "Original");
    if (sl > 0 && sl + 1 < sizeof sufixo)
      snprintf(sufixo + sl, sizeof sufixo - sl, " %s", auTxt);
    else
      snprintf(sufixo, sizeof sufixo, "%s", auTxt);
  }

  if (subj[0]) {
    const char *tmpl = (r->polaridade == SR_POL_EXCLUIR)
                     ? srTr(FT_SENSE_REGRA_GENERO_EXCLUIR)
                     : srTr(FT_SENSE_REGRA_GENERO_PREFERIR);
    snprintf(base, sizeof base, tmpl, subj);
  }

  if (base[0] && sufixo[0]) {
    snprintf(dst, cap, "%s %s", base, sufixo);
  } else if (base[0]) {
    snprintf(dst, cap, "%s", base);
  } else if (sufixo[0]) {
    snprintf(dst, cap, "%s", sufixo);
  } else {
    return 0;
  }
  return 1;
}
