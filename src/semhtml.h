// TAGS HTML CRUAS EM TEXTO DE COMENTARIO. Resenhas que chegam do Trakt/TMDB
// trazem "<b>...</b>", "<i>", "<br/>" no proprio texto; a pagina do titulo
// desenhava as tags como letra (R-10, GuoSM). semhtml_tirar_tags limpa no
// lugar: so some o que e TAG bem formada ("<" + "/"? + letra + nome + ">" na
// mesma linha); "a < b", "<3" e "<<" ficam. <br> e <p> viram quebra de linha.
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
// Devolve o fim da tag (o ">") se `p` abre uma; NULL se nao e tag.
static inline const char *semhtml_fim_tag(const char *p, const char **nome, size_t *nNome) {
  const char *q = p + 1, *fim;
  if (*q == '/') q++;
  if (!semhtml_letra(*q)) return NULL;
  *nome = q;
  while (semhtml_letra(*q) || (*q >= '0' && *q <= '9')) q++;
  *nNome = (size_t)(q - *nome);
  if (*q != '>' && *q != ' ' && *q != '/' && *q != '\t') return NULL;
  for (fim = q; *fim && *fim != '>'; fim++)
    if (*fim == '<' || *fim == '\n' || fim - p > 256) return NULL;
  return *fim == '>' ? fim : NULL;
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
