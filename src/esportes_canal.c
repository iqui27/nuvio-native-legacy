// Ver esportes_canal.h.
#include "esportes_canal.h"
#include "buscanorm.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

// Palavras que nao mudam QUAL canal e: qualidade, codec, copia de reserva.
static int enfeite(const char *p, int *qualidade) {
  static const struct { const char *p; int q; } tab[] = {
    {"hd",1},{"fhd",2},{"fullhd",2},{"uhd",2},{"4k",2},{"hdr",2},{"sdr",0},
    {"1080p",2},{"1080i",2},{"1080",2},{"720p",1},{"720",1},{"sd",-1},{"480p",-1},
    {"h264",0},{"h265",0},{"hevc",0},{"50fps",0},{"60fps",0},{"alt",0},
    {"backup",0},{"raw",0},{"10bit",0}
  };
  for (size_t i = 0; i < sizeof tab / sizeof *tab; i++)
    if (!strcmp(p, tab[i].p)) {
      if (qualidade && (tab[i].q > *qualidade || (tab[i].q < 0 && !*qualidade))) *qualidade = tab[i].q;
      return 1;
    }
  return 0;
}
// Prefixos/sufixos de pais e regiao de lista IPTV ("BR: ESPN", "ESPN 4K [BR]").
static int pais(const char *p) {
  static const char *tab[] = {
    "br","us","usa","uk","pt","ca","mx","ar","es","fr","de","it","latam","ptbr"
  };
  for (size_t i = 0; i < sizeof tab / sizeof *tab; i++) if (!strcmp(p, tab[i])) return 1;
  return 0;
}
// Nome em palavras minusculas sem acento; "+" vira "plus" (ESPN+ nao e ESPN).
// `nucleo` = as palavras que identificam o canal, coladas ("espn2").
// `frase` = as mesmas separadas por um espaco, com um em cada ponta.
static void partes(const char *nome, char *nucleo, size_t nn, char *frase, size_t nf, int *qualidade) {
  char cru[400], norm[800]; size_t w = 0;
  for (const char *s = nome ? nome : ""; *s && w + 7 < sizeof cru; s++) {
    if (*s == '+') { memcpy(cru + w, " plus ", 6); w += 6; } else cru[w++] = *s;
  }
  cru[w] = 0;
  busca_normalizar(cru, norm, sizeof norm);
  size_t a = 0, b = 0; int primeira = 1, colchete = 0, aposEnfeite = 0;
  if (nn) nucleo[0] = 0;
  if (nf > 1) { frase[b++] = ' '; frase[b] = 0; } else if (nf) frase[0] = 0;
  for (char *p = norm; *p; ) {
    char palavra[64]; size_t n = 0; int aposSep = 0;
    while (*p && (unsigned char)*p < 128 && !isalnum((unsigned char)*p)) {
      if (*p == '[' || *p == '(') colchete++;
      else if ((*p == ']' || *p == ')') && colchete > 0) colchete--;
      else if (*p == '-' || *p == '|' || *p == ':' || *p == '/') aposSep = 1;
      p++;
    }
    while (*p && ((unsigned char)*p >= 128 || isalnum((unsigned char)*p))) { if (n + 1 < sizeof palavra) palavra[n++] = *p; p++; }
    int fechouColchete = 0;
    const char *peek = p;
    while (*peek && *peek == ' ') peek++;
    if (colchete > 0 || *peek == ']' || *peek == ')') fechouColchete = 1;
    palavra[n] = 0;
    if (!n) continue;
    int eraPrimeira = primeira; primeira = 0;
    if (enfeite(palavra, qualidade)) { aposEnfeite = 1; continue; }
    if (pais(palavra)) {
      const char *q = p;
      while (*q && (unsigned char)*q < 128 && !isalnum((unsigned char)*q)) q++;
      if ((eraPrimeira && *q) || fechouColchete || aposSep || aposEnfeite || (!eraPrimeira && !*q)) continue;
    }
    aposEnfeite = 0;
    if (a + n < nn) { memcpy(nucleo + a, palavra, n); a += n; nucleo[a] = 0; }
    if (b + n + 1 < nf) { memcpy(frase + b, palavra, n); b += n; frase[b++] = ' '; frase[b] = 0; }
  }
}

void esportes_canal_normalizar(const char *nome, char *out, size_t cap) {
  char frase[400];
  if (!out || !cap) return;
  partes(nome, out, cap, frase, sizeof frase, NULL);
}

int esportes_canal_mesmo(const char *a, const char *b) {
  char na[200], nb[200];
  if (!a || !b || !a[0] || !b[0]) return 0;
  esportes_canal_normalizar(a, na, sizeof na);
  esportes_canal_normalizar(b, nb, sizeof nb);
  return na[0] && !strcmp(na, nb);
}

int esportes_canal_nota(const EspEvento *ev, const char *nome, int epg) {
  char nucleo[200], frase[400]; int qualidade = 0, emissora = 0;
  if (!ev || !nome || !nome[0]) return 0;
  partes(nome, nucleo, sizeof nucleo, frase, sizeof frase, &qualidade);
  for (int i = 0; i < ev->nEmissoras && nucleo[0]; i++) {
    char en[200], ef[400];
    partes(ev->emissoras[i], en, sizeof en, ef, sizeof ef, NULL);
    if (strlen(en) < 3) continue;
    if (!strcmp(en, nucleo)) { emissora = 60; break; }
    if (strstr(frase, ef) && emissora < 20) emissora = 20;
  }
  if (!epg && !emissora) return 0;
  return (epg ? 100 : 0) + emissora + qualidade + 1;
}

int esportes_canal_nota_pref(const EspEvento *ev, const char *nome, int epg,
                             const char *preferido) {
  int base = esportes_canal_nota(ev, nome, epg);
  if (!base) return 0;
  if (preferido && preferido[0] && esportes_canal_mesmo(nome, preferido)) base += 45;
  return base;
}

int esportes_canal_evento_do_titulo(const char *titulo, const char *modalidade,
                                    time_t inicio, time_t fim, EspEvento *out) {
  static const char *seps[] = {" at ", " vs. ", " vs ", " v ", " x ", " @ ", " versus "};
  if (!out) return 0;
  memset(out, 0, sizeof *out);
  if (!titulo) titulo = "";
  snprintf(out->nome, sizeof out->nome, "%s", titulo);
  snprintf(out->modalidade, sizeof out->modalidade, "%s", modalidade ? modalidade : "");
  out->inicio = inicio; out->fim = fim;
  for (size_t s = 0; s < sizeof seps / sizeof *seps; s++) {
    size_t n = strlen(seps[s]);
    for (const char *p = titulo; *p; p++) {
      size_t k = 0;
      while (k < n && p[k] && tolower((unsigned char)p[k]) == seps[s][k]) k++;
      if (k != n || p == titulo || !p[n]) continue;
      snprintf(out->participantes[0].nome, sizeof out->participantes[0].nome, "%.*s", (int)(p - titulo), titulo);
      snprintf(out->participantes[1].nome, sizeof out->participantes[1].nome, "%s", p + n);
      out->nParticipantes = 2;
      return 1;
    }
  }
  return 0;
}
