// TAGS HTML CRUAS EM TEXTO DE COMENTARIO. Resenhas que chegam do Trakt/TMDB
// trazem "<b>...</b>", "<i>", "<br/>" no proprio texto; a pagina do titulo
// desenhava as tags como letra (R-10, GuoSM). semhtml_tirar_tags limpa no
// lugar: so some TAG de formatacao conhecida e bem formada na mesma linha
// ("<" + "/"? + nome da lista + atributos validos + "/"? + ">"), com o ">"
// procurado FORA de valores entre aspas. Atributo sem "=" so vale se for
// booleano HTML que a tag aceita ("<ol reversed>", "<a href=x download>",
// "<hr noshade/>"). Prosa fica: "a < b", "<3", "<<", "<b on most days>",
// "Movies <books on most days, but this one > the book.". <br> e <p> viram
// quebra de linha.
#ifndef NV_SEMHTML_H
#define NV_SEMHTML_H
#include <stddef.h>

static inline int semhtml_letra(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
static inline int semhtml_nome_igual(const char *p, size_t n, const char *nome) {
  size_t i;
  for (i = 0; i < n; i++) {
    char c = p[i];
    if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
    if (!nome[i] || c != nome[i]) return 0;
  }
  return nome[n] == 0;
}
static inline int semhtml_tag_conhecida(const char *p, size_t n) {
  static const char *const tags[] = {
    "a", "abbr", "b", "big", "blockquote", "br", "center", "cite", "code", "del", "div", "em",
    "font", "h1", "h2", "h3", "h4", "h5", "h6", "hr", "i", "ins", "li", "mark", "ol", "p",
    "pre", "q", "s", "small", "span", "strike", "strong", "sub", "sup", "tt", "u", "ul",
  };
  for (size_t i = 0; i < sizeof tags / sizeof tags[0]; i++)
    if (semhtml_nome_igual(p, n, tags[i])) return 1;
  return 0;
}
static inline int semhtml_espaco(char c) { return c == ' ' || c == '\t'; }
static inline int semhtml_nome_attr(char c) {
  return semhtml_letra(c) || (c >= '0' && c <= '9') || c == '-' || c == '_' || c == ':';
}
static inline int semhtml_attr_booleano(const char *tag, size_t nTag, const char *a, size_t n) {
  static const char *const globais[] = {"hidden", "itemscope"};
  for (size_t i = 0; i < sizeof globais / sizeof globais[0]; i++)
    if (semhtml_nome_igual(a, n, globais[i])) return 1;
  if (semhtml_nome_igual(tag, nTag, "ol")) return semhtml_nome_igual(a, n, "reversed");
  if (semhtml_nome_igual(tag, nTag, "a")) return semhtml_nome_igual(a, n, "download");
  if (semhtml_nome_igual(tag, nTag, "hr")) return semhtml_nome_igual(a, n, "noshade");
  if (semhtml_nome_igual(tag, nTag, "div") || semhtml_nome_igual(tag, nTag, "p") ||
      semhtml_nome_igual(tag, nTag, "li") || semhtml_nome_igual(tag, nTag, "center") ||
      semhtml_nome_igual(tag, nTag, "blockquote"))
    return semhtml_nome_igual(a, n, "nowrap");
  return 0;
}
// Devolve o fim da tag (o ">") se `p` abre uma; NULL se nao e tag.
static inline const char *semhtml_fim_tag(const char *p, const char **nome, size_t *nNome) {
  const char *q = p + 1;
  int fecha = *q == '/';
  if (fecha) q++;
  if (!semhtml_letra(*q)) return NULL;
  *nome = q;
  while (semhtml_letra(*q) || (*q >= '0' && *q <= '9')) q++;
  *nNome = (size_t)(q - *nome);
  if (!semhtml_tag_conhecida(*nome, *nNome)) return NULL;
  for (;;) {
    int espaco = 0;
    while (semhtml_espaco(*q)) { q++; espaco = 1; }
    if (q - p > 256) return NULL;
    if (*q == '>') return q;
    if (*q == '/' && q[1] == '>' && !fecha) return q + 1;
    if (fecha || !espaco || !semhtml_letra(*q)) return NULL;
    const char *attr = q;
    while (semhtml_nome_attr(*q)) q++;
    const char *fimAttr = q;
    while (semhtml_espaco(*q)) q++;
    if (*q != '=') {
      if (!semhtml_attr_booleano(*nome, *nNome, attr, (size_t)(fimAttr - attr))) return NULL;
      q = fimAttr;
      continue;
    }
    q++;
    while (semhtml_espaco(*q)) q++;
    if (*q == '"' || *q == '\'') {
      const char aspa = *q++;
      while (*q && *q != aspa && *q != '\n' && q - p <= 256) q++;
      if (*q != aspa) return NULL;
      q++;
    } else {
      const char *v = q;
      while (*q && !semhtml_espaco(*q) && *q != '\n' && *q != '>' && *q != '<' &&
             *q != '"' && *q != '\'' && *q != '=' && *q != '`') q++;
      if (q == v) return NULL;
    }
    if (*q != '>' && *q != '/' && !semhtml_espaco(*q)) return NULL;
  }
}
static inline void semhtml_tirar_tags(char *s) {
  char *w = s;
  const char *r = s;
  if (!s) return;
  while (*r) {
    const char *nome = NULL, *fim;
    size_t n = 0;
    if (*r == '<' && (fim = semhtml_fim_tag(r, &nome, &n)) != NULL) {
      if (r[1] != '/' && (semhtml_nome_igual(nome, n, "br") || semhtml_nome_igual(nome, n, "p")) &&
          w > s && w[-1] != '\n') *w++ = '\n';
      r = fim + 1;
      continue;
    }
    *w++ = *r++;
  }
  *w = 0;
}
#endif
