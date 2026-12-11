// NOMES DO DIARIO: id -> titulo, ano, poster (diario.h, "nomes"). Separado do
// diario.c porque e compartilhado entre perfis e porque nao tem regra nenhuma:
// e um cache. Strings alocadas no tamanho certo (a capa costuma ter ~90 bytes,
// e um vetor fixo de 512 por item gastaria 2 MB a toa no teto).
#include "diarionomes.h"
#include "dados.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { char *id, *titulo, *poster; int ano; unsigned uso; char tipo; } Nome;

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static Nome *nomes;
static int n, cap, lido, sujo;
static unsigned relogio;

static char *dupNome(const char *s) {
  size_t l = strlen(s ? s : "");
  char *d = malloc(l + 1);
  if (d) memcpy(d, s ? s : "", l + 1);
  return d;
}

static char normTipo(char tipo) {
  return (tipo == DIARIO_FILME || tipo == DIARIO_SERIE) ? tipo : 0;
}

static int acharExato(const char *id, char tipo) {
  int i;
  tipo = normTipo(tipo);
  for (i = 0; i < n; i++)
    if (nomes[i].tipo == tipo && !strcmp(nomes[i].id, id)) return i;
  return -1;
}

static int acharPorTipo(const char *id, char tipo) {
  int i;
  tipo = normTipo(tipo);
  if (tipo) {
    i = acharExato(id, tipo);
    if (i >= 0) return i;
    return acharExato(id, 0);
  }
  i = acharExato(id, 0);
  if (i >= 0) return i;
  i = acharExato(id, DIARIO_SERIE);
  if (i >= 0) return i;
  return acharExato(id, DIARIO_FILME);
}

static int pore(const char *id, char tipo, const char *titulo, int ano, const char *poster) {
  int i;
  tipo = normTipo(tipo);
  i = acharExato(id, tipo);
  if (i < 0) {
    if (n >= DIARIO_NOMES_MAX) {             // sai o usado ha mais tempo
      int k, velho = 0;
      for (k = 1; k < n; k++) if (nomes[k].uso < nomes[velho].uso) velho = k;
      free(nomes[velho].id); free(nomes[velho].titulo); free(nomes[velho].poster);
      nomes[velho] = nomes[--n];
    }
    if (n == cap) {
      int c = cap ? cap * 2 : 128;
      Nome *v = realloc(nomes, sizeof(Nome) * (size_t)c);
      if (!v) return 0;
      nomes = v; cap = c;
    }
    i = n++;
    memset(&nomes[i], 0, sizeof nomes[i]);
    nomes[i].id = dupNome(id);
    nomes[i].titulo = dupNome(""); nomes[i].poster = dupNome("");
    nomes[i].tipo = tipo;
  }
  if (titulo && titulo[0] && strcmp(nomes[i].titulo, titulo)) { free(nomes[i].titulo); nomes[i].titulo = dupNome(titulo); sujo = 1; }
  if (poster && poster[0] && strcmp(nomes[i].poster, poster)) { free(nomes[i].poster); nomes[i].poster = dupNome(poster); sujo = 1; }
  if (ano > 0 && nomes[i].ano != ano) { nomes[i].ano = ano; sujo = 1; }
  nomes[i].uso = ++relogio;
  return 1;
}

static void ler(void) {
  char *b, *s;
  if (lido) return;
  lido = 1;
  b = dados_ler("diario-nomes.txt");
  if (!b) return;
  for (s = b; s && *s;) {
    char *nl = strchr(s, '\n'), *c[5];
    int k = 0;
    if (nl) *nl = 0;
    c[0] = s;
    while (k < 4 && (c[k + 1] = strchr(c[k], '\t')) != NULL) { *c[k + 1]++ = 0; k++; }
    if (k >= 3 && c[0][0] && c[0][0] != '#' && strlen(c[0]) < DIARIO_ID_MAX) {
      char tipo = 0;
      if (k == 4) {
        size_t lt = strlen(c[4]);
        if (lt && c[4][lt - 1] == '\r') c[4][--lt] = 0;
        if (lt == 1 && (c[4][0] == DIARIO_FILME || c[4][0] == DIARIO_SERIE))
          tipo = c[4][0];
      } else {
        size_t lp = strlen(c[3]);
        if (lp && c[3][lp - 1] == '\r') c[3][--lp] = 0;
      }
      pore(c[0], tipo, c[1], atoi(c[2]), c[3]);
    }
    s = nl ? nl + 1 : NULL;
  }
  free(b);
  sujo = 0;
}

static void limpo(char *d, size_t t, const char *s) {
  size_t i = 0;
  for (; s && *s && i + 1 < t; s++) d[i++] = (*s == '\t' || *s == '\n' || *s == '\r') ? ' ' : *s;
  d[i] = 0;
}

void diario_nome_definir_tipo(const char *idEnt, char tipo, const char *titulo, int ano, const char *poster) {
  char id[DIARIO_ID_MAX], tl[160], pl[512];
  diario_separar_id(idEnt, id, sizeof id, NULL, NULL);
  if (!id[0]) return;
  limpo(tl, sizeof tl, titulo);
  limpo(pl, sizeof pl, poster);
  pthread_mutex_lock(&trava);
  ler();
  pore(id, tipo, tl, ano, pl);
  pthread_mutex_unlock(&trava);
}

void diario_nome_definir(const char *idEnt, const char *titulo, int ano, const char *poster) {
  diario_nome_definir_tipo(idEnt, 0, titulo, ano, poster);
}

int diario_nomes_lido(void) {
  int v;
  pthread_mutex_lock(&trava);
  v = lido;
  pthread_mutex_unlock(&trava);
  return v;
}

int diario_nome_tipo(const char *idEnt, char tipo, char *titulo, size_t tt, int *ano, char *poster, size_t tp) {
  char id[DIARIO_ID_MAX];
  int i, ok = 0;
  diario_separar_id(idEnt, id, sizeof id, NULL, NULL);
  pthread_mutex_lock(&trava);
  ler();
  i = acharPorTipo(id, tipo);
  if (i >= 0) {
    if (titulo && tt) snprintf(titulo, tt, "%s", nomes[i].titulo);
    if (poster && tp) snprintf(poster, tp, "%s", nomes[i].poster);
    if (ano) *ano = nomes[i].ano;
    ok = nomes[i].titulo[0] != 0;
  } else {
    if (titulo && tt) titulo[0] = 0;
    if (poster && tp) poster[0] = 0;
    if (ano) *ano = 0;
  }
  pthread_mutex_unlock(&trava);
  return ok;
}

int diario_nome(const char *idEnt, char *titulo, size_t tt, int *ano, char *poster, size_t tp) {
  return diario_nome_tipo(idEnt, 0, titulo, tt, ano, poster, tp);
}

// Chamado por diario_gravar_agora / diario_passo (diario.c), sem a trava dele.
void diario_nomes_gravar(void) {
  char *b = NULL;
  size_t c = 0, k = 0;
  int i;
  Nome *copia = NULL;
  int qtd = 0;
  pthread_mutex_lock(&trava);
  if (sujo) {
    copia = calloc((size_t)n + 1, sizeof *copia);
    if (copia) {
      for (i = 0; i < n; i++) {
        copia[i] = nomes[i];
        copia[i].id = dupNome(nomes[i].id); copia[i].titulo = dupNome(nomes[i].titulo); copia[i].poster = dupNome(nomes[i].poster);
        if (!copia[i].id || !copia[i].titulo || !copia[i].poster) break;
      }
      if (i == n) { qtd = n; sujo = 0; }
      else {
        for (; i >= 0; i--) { free(copia[i].id); free(copia[i].titulo); free(copia[i].poster); }
        free(copia); copia = NULL;
      }
    }
  }
  pthread_mutex_unlock(&trava);
  if (copia) {
    for (i = 0; i < qtd; i++) c += strlen(copia[i].id) + strlen(copia[i].titulo) + strlen(copia[i].poster) + 32;
    b = malloc(c + 32);
    if (b) {
      k = (size_t)snprintf(b, c + 32, "# nuvio diario nomes v1\n");
      for (i = 0; i < qtd; i++) {
        if (copia[i].tipo == DIARIO_FILME || copia[i].tipo == DIARIO_SERIE)
          k += (size_t)snprintf(b + k, c + 32 - k, "%s\t%s\t%d\t%s\t%c\n",
                                copia[i].id, copia[i].titulo, copia[i].ano, copia[i].poster, copia[i].tipo);
        else
          k += (size_t)snprintf(b + k, c + 32 - k, "%s\t%s\t%d\t%s\n",
                                copia[i].id, copia[i].titulo, copia[i].ano, copia[i].poster);
      }
    }
  }
  if (!b || !dados_gravar("diario-nomes.txt", b)) {
    if (copia) { pthread_mutex_lock(&trava); sujo = 1; pthread_mutex_unlock(&trava); }
  }
  free(b);
  for (i = 0; i < qtd; i++) { free(copia[i].id); free(copia[i].titulo); free(copia[i].poster); }
  free(copia);
}
