// "Para voce": so liga dois filmes quando a ficha dos dois diz a mesma pessoa.
#include "jornadatexto.h"
#include <assert.h>
static const struct { const char *id, *nome; long long quando; int tipo; } V[] = {
  { "tt0110912", "Pulp Fiction", 50, DIARIO_FILME }, { "tt0468569", "The Dark Knight", 10, DIARIO_FILME },
  { "tt0209144", "Memento", 20, DIARIO_FILME } };
static int nv = 3; static unsigned ger = 1;
int ajustes_idioma(void) { return 0; }
const char *i18n(const char *s) { return s; }
int diario_n_titulos(int p) { (void)p; return nv; }
unsigned diario_geracao(int p) { (void)p; return ger; }
int diario_titulo_i(int p, int i, DiarioTitulo *t) { (void)p; memset(t, 0, sizeof *t); snprintf(t->id, sizeof t->id, "%s", V[i].id); t->tipo = V[i].tipo; t->ultimo = V[i].quando; return 1; }
int diario_nome(const char *id, char *n, size_t t, int *a, char *po, size_t tp) { (void)a; (void)po; (void)tp; for (int i = 0; i < 3; i++) if (!strcmp(id, V[i].id)) { snprintf(n, t, "%s", V[i].nome); return 1; } return 0; }
int main(void) {
  const char *s = jortxt_para_voce("tt15398776");                // Oppenheimer: Nolan, e Memento e o mais recente
  assert(s && !strcmp(s, "Christopher Nolan também dirigiu Memento, que você já viu."));
  assert(!jortxt_para_voce("tt0000001"));                        // sem ficha, sem frase
  nv = 1; ger++; assert(!jortxt_para_voce("tt15398776"));        // so Tarantino visto: nenhuma ligacao
  nv = 3; ger++; s = jortxt_para_voce("tt0209144");              // nunca o proprio filme
  assert(s && strstr(s, "The Dark Knight"));
  assert(!jortxt_porque("dir:525", "tt15398776") && strstr(jortxt_jornada(CACA_SAGA, 1241, ""), "Oito filmes"));
  puts("PASS: jornadatexto"); return 0;
}
