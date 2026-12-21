// Partes puras da resenha publicada no Trakt (Cinema B, CB-14c): contar
// palavras e montar o corpo de POST /comments. Separadas de trakt.c para o
// teste (tests/traktresenha.sh) nao precisar da rede nem do catalogo.
#include "jsw.h"
#include <string.h>

int trakt_resenha_palavras(const char *t) {
  int n = 0, dentro = 0;
  for (; t && *t; t++) {
    int esp = (unsigned char)*t <= ' ';
    if (!esp && !dentro) n++;
    dentro = !esp;
  }
  return n;
}
// {"show"|"movie":{"ids":{"imdb":"tt…"}},"comment":"…","spoiler":bool}.
// Quem chama libera com jsw_livre.
void trakt_resenha_corpo(Jsw *w, const char *imdb, const char *tipo, const char *texto, int spoiler) {
  jsw_iniciar(w);
  jsw_obj_ini(w);
  jsw_chave(w, tipo && !strcmp(tipo, "series") ? "show" : "movie");
  jsw_obj_ini(w); jsw_chave(w, "ids"); jsw_obj_ini(w);
  jsw_cs(w, "imdb", imdb);
  jsw_obj_fim(w); jsw_obj_fim(w);
  jsw_cs(w, "comment", texto);
  jsw_cb(w, "spoiler", spoiler ? 1 : 0);
  jsw_obj_fim(w);
}
