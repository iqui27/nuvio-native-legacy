#include "capitulos_titulo.h"
#include "dados.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// O nome do arquivo so leva letra e numero do id (dados_caminho recusa separadores).
static int chave(const char *imdb, int t, int e, char *dst, size_t n) {
  char id[40];
  size_t k = 0;
  if (!imdb) return 0;
  for (; *imdb && k + 1 < sizeof id; imdb++)
    if ((*imdb >= 'a' && *imdb <= 'z') || (*imdb >= 'A' && *imdb <= 'Z') || (*imdb >= '0' && *imdb <= '9')) id[k++] = *imdb;
  id[k] = 0;
  if (!k) return 0;
  snprintf(dst, n, "%s-%dx%d", id, t > 0 ? t : 0, e > 0 ? e : 0);
  return 1;
}

static void apagar(const char *ch) {
  char nome[96], cam[1024];
  int i;
  snprintf(nome, sizeof nome, "cap-%s.txt", ch);
  if (dados_caminho(cam, sizeof cam, nome)) remove(cam);
  for (i = 0; i < 128; i++) {
    snprintf(nome, sizeof nome, "cap-%s-%d.jpg", ch, i);
    if (dados_caminho(cam, sizeof cam, nome)) remove(cam);
  }
}

// `ch` vai para o fim do indice; os que passam do teto, do comeco, sao apagados.
static void indexar(const char *ch) {
  char *velho = dados_ler("cap-indice.txt"), novo[CAPTIT_MAX_TITULOS * 64 + 64];
  char linhas[CAPTIT_MAX_TITULOS + 1][64];
  int n = 0, i, ini;
  size_t o = 0;
  if (velho) {
    char *p = velho, *q;
    while (*p) {
      size_t len;
      q = strchr(p, '\n');
      len = q ? (size_t)(q - p) : strlen(p);
      if (len && len < sizeof linhas[0] && !(strlen(ch) == len && !memcmp(p, ch, len))) {
        if (n == CAPTIT_MAX_TITULOS) { apagar(linhas[0]); memmove(linhas[0], linhas[1], sizeof linhas[0] * (size_t)--n); }
        memcpy(linhas[n], p, len); linhas[n][len] = 0; n++;
      }
      p = q ? q + 1 : p + len;
    }
    free(velho);
  }
  ini = n >= CAPTIT_MAX_TITULOS ? n - CAPTIT_MAX_TITULOS + 1 : 0;
  for (i = 0; i < ini; i++) apagar(linhas[i]);
  for (i = ini; i < n; i++) o += (size_t)snprintf(novo + o, sizeof novo - o, "%s\n", linhas[i]);
  snprintf(novo + o, sizeof novo - o, "%s\n", ch);
  dados_gravar_leve("cap-indice.txt", novo);
}

void captit_salvar(const char *imdb, int t, int e, double durSeg, const MkvCap *caps, int n) {
  char ch[64], nome[96], *txt;
  size_t cap, o;
  int i;
  if (!caps || n < 2 || durSeg <= 0 || !chave(imdb, t, e, ch, sizeof ch)) return;
  if (n > MKV_MAX_CAPS) n = MKV_MAX_CAPS;
  cap = 32 + (size_t)n * (sizeof caps[0].nome + 32);
  txt = malloc(cap);
  if (!txt) return;
  o = (size_t)snprintf(txt, cap, "%.3f\n", durSeg);
  for (i = 0; i < n; i++) {
    char limpo[sizeof caps[0].nome];
    size_t k;
    for (k = 0; k + 1 < sizeof limpo && caps[i].nome[k]; k++) limpo[k] = (unsigned char)caps[i].nome[k] < 32 ? ' ' : caps[i].nome[k];
    limpo[k] = 0;
    o += (size_t)snprintf(txt + o, cap - o, "%.3f\t%s\n", caps[i].inicio, limpo);
  }
  snprintf(nome, sizeof nome, "cap-%s.txt", ch);
  if (dados_gravar_leve(nome, txt)) indexar(ch);
  free(txt);
}

int captit_ler(const char *imdb, int t, int e, double *durSeg, MkvCap *caps, int max) {
  char ch[64], nome[96], *txt, *p, *q;
  int n = 0;
  if (durSeg) *durSeg = 0;
  if (!caps || max < 1 || !chave(imdb, t, e, ch, sizeof ch)) return 0;
  snprintf(nome, sizeof nome, "cap-%s.txt", ch);
  txt = dados_ler(nome);
  if (!txt) return 0;
  if (durSeg) *durSeg = atof(txt);
  p = strchr(txt, '\n');
  while (p && *++p && n < max) {
    char *tab;
    q = strchr(p, '\n');
    if (q) *q = 0;
    tab = strchr(p, '\t');
    if (tab) {
      memset(&caps[n], 0, sizeof caps[n]);
      caps[n].inicio = atof(p);
      snprintf(caps[n].nome, sizeof caps[n].nome, "%s", tab + 1);
      n++;
    }
    p = q;
  }
  free(txt);
  return n >= 2 ? n : 0;
}

void captit_imagem_salvar(const char *imdb, int t, int e, int i, const unsigned char *jpg, int n) {
  char ch[64], nome[96], cam[1024];
  FILE *f;
  if (!jpg || n <= 0 || i < 0 || !chave(imdb, t, e, ch, sizeof ch)) return;
  snprintf(nome, sizeof nome, "cap-%s-%d.jpg", ch, i);
  if (!dados_caminho(cam, sizeof cam, nome)) return;
  f = fopen(cam, "wb");
  if (!f) return;
  if (fwrite(jpg, 1, (size_t)n, f) != (size_t)n) { fclose(f); remove(cam); return; }
  fclose(f);
}

int captit_imagem(const char *imdb, int t, int e, int i, char *caminho, size_t tam) {
  char ch[64], nome[96];
  FILE *f;
  if (!chave(imdb, t, e, ch, sizeof ch)) return 0;
  snprintf(nome, sizeof nome, "cap-%s-%d.jpg", ch, i);
  if (!dados_caminho(caminho, (unsigned)tam, nome)) return 0;
  f = fopen(caminho, "rb");
  if (!f) return 0;
  fclose(f);
  return 1;
}

int captit_em(const MkvCap *caps, int n, double posSeg) {
  int i, r = 0;
  for (i = 0; i < n; i++) if (caps[i].inicio <= posSeg + 0.25) r = i;
  return r;
}
