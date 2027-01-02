#define _DEFAULT_SOURCE
#ifndef _FILE_OFFSET_BITS
#define _FILE_OFFSET_BITS 64
#endif

#include "usbmedia.h"

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#ifdef _WIN32
#define lstat stat
#define R_OK 4
#define X_OK 1
#else           // o #define do topo nao vale com -include (tpk.sh): a flag vai na compilacao
_Static_assert(sizeof(off_t) == 8, "usbmedia.c precisa de -D_FILE_OFFSET_BITS=64");
#endif

#define USBMEDIA_PROFUNDIDADE_MAX 8
#define USBMEDIA_ENTRADAS_MAX 30000u

static int bytePalavra(unsigned char c) {
  return isalnum(c) || c >= 0x80;
}

static const char *baseNome(const char *p) {
  const char *a = p ? strrchr(p, '/') : NULL;
  const char *b = p ? strrchr(p, '\\') : NULL;
  const char *m = NULL;
  if (a) m = a;
  if (b && (!m || b > m)) m = b;
  return m ? m + 1 : p ? p : "";
}

static size_t copiaBaixa(const char *src, char *dst, size_t cap) {
  size_t n = 0;
  if (!cap) return 0;
  for (; src && src[n] && n + 1 < cap; n++) {
    unsigned char c = (unsigned char)src[n];
    dst[n] = (char)tolower(c);
    if (dst[n] == '_') dst[n] = '.';
  }
  dst[n] = 0;
  return n;
}

static void semExt(const char *nome, char *dst, size_t cap) {
  const char *b = baseNome(nome), *p = strrchr(b, '.');
  size_t n = strlen(b);
  // Corta so extensao de video conhecida: uma pasta "Show.Name.S01E03" tambem
  // tem ponto, mas ".S01E03" e marcador de episodio, nao extensao.
  if (p && p != b && usbmedia_video_ext(b)) n = (size_t)(p - b);
  if (!cap) return;
  if (n >= cap) n = cap - 1;
  memcpy(dst, b, n);
  dst[n] = 0;
}

int usbmedia_video_ext(const char *nome) {
  static const char *const exts[] = {
    "mkv", "mp4", "m4v", "webm", "avi", "mov", "wmv", "mpg", "mpeg",
    "ts", "m2ts", "vob", "flv", "3gp", NULL
  };
  const char *b = baseNome(nome), *p = strrchr(b, '.');
  int i;
  if (!p || !p[1]) return 0;
  p++;
  for (i = 0; exts[i]; i++)
    if (!strcasecmp(p, exts[i])) return 1;
  return 0;
}

static void extDoNome(const char *nome, char *dst, size_t cap) {
  const char *b = baseNome(nome), *p = strrchr(b, '.');
  size_t i, n;
  if (!cap) return;
  dst[0] = 0;
  if (!p || !p[1]) return;
  p++;
  for (n = strlen(p), i = 0; i < n && i + 1 < cap; i++)
    dst[i] = (char)tolower((unsigned char)p[i]);
  dst[i] = 0;
}

// Posicao do primeiro marcador sNNeNN ou NNxNN; -1 sem marcador. A fronteira
// por byte de palavra evita resolucoes (1920x1080) e codec (x264).
static long marcadorEpisodio(const char *low, int *temporada, int *episodio) {
  size_t i;
  long achou = -1;
  int at = 0, ae = 0;
  for (i = 0; low[i]; i++) {
    size_t j = i, d1 = 0, d2 = 0;
    int t = 0, e = 0;
    if (i && bytePalavra((unsigned char)low[i - 1])) continue;
    if (low[j] == 's') j++;
    while (isdigit((unsigned char)low[j])) {
      if (d1 < 4) t = t * 10 + (low[j] - '0');
      d1++; j++;
    }
    if (!d1 || d1 > 3 || (low[j] != 'e' && low[j] != 'x')) continue;
    j++;
    while (isdigit((unsigned char)low[j])) {
      if (d2 < 4) e = e * 10 + (low[j] - '0');
      d2++; j++;
    }
    if (!d2 || d2 > 3 || bytePalavra((unsigned char)low[j])) continue;
    if (t < 0 || t > 99 || e <= 0 || e > 999) continue;
    achou = (long)i; at = t; ae = e;
    break;
  }
  if (achou >= 0) { *temporada = at; *episodio = ae; }
  return achou;
}

// Ano isolado em [inicio,fim). O primeiro ano e o corte: o resto do nome ja e
// variante/release ("Movie.2024.directors.cut").
static long marcadorAnoDesde(const char *low, size_t inicio, size_t fim, int *ano) {
  size_t i;
  for (i = inicio; i + 3 < fim && low[i]; i++) {
    int v;
    if (i && bytePalavra((unsigned char)low[i - 1])) continue;
    if (!isdigit((unsigned char)low[i]) || !isdigit((unsigned char)low[i + 1]) ||
        !isdigit((unsigned char)low[i + 2]) || !isdigit((unsigned char)low[i + 3])) continue;
    if (isdigit((unsigned char)low[i + 4]) || bytePalavra((unsigned char)low[i + 4])) continue;
    v = (low[i] - '0') * 1000 + (low[i + 1] - '0') * 100 + (low[i + 2] - '0') * 10 + (low[i + 3] - '0');
    if (v < 1900 || v > 2099) continue;
    *ano = v;
    return (long)i;
  }
  return -1;
}

static long marcadorAno(const char *low, size_t fim, int *ano) {
  return marcadorAnoDesde(low, 0, fim, ano);
}

// Episodio absoluto de fansub/anime: "Nome - 05" ou, com grupo colchete,
// "Nome 05 [1080p]". Exige traco ou numero com zero a esquerda/fora de titulo
// numerico comum; sem essas evidencias o arquivo fica sem episodio em vez de
// transformar "The 100" em episodio 100.
static long marcadorEpisodioAbsoluto(const char *low, int anime, int *episodio) {
  size_t i;
  for (i = 0; low[i]; i++) {
    size_t j = i, d = 0, q;
    int v = 0, traco = 0;
    if (i && bytePalavra((unsigned char)low[i - 1])) continue;
    while (isdigit((unsigned char)low[j]) && d < 5) {
      if (d < 4) v = v * 10 + (low[j] - '0');
      d++; j++;
    }
    if (!d || d > 4) continue;
    if (low[j] == 'v' && isdigit((unsigned char)low[j + 1])) j += 2;
    if (bytePalavra((unsigned char)low[j])) continue;
    if (v <= 0 || v > 1499 || (v >= 1900 && v <= 2099)) continue;
    for (q = i; q && (low[q - 1] == ' ' || low[q - 1] == '_' || low[q - 1] == '.'); q--);
    if (q && low[q - 1] == '-') traco = 1;
    if (!traco && !(anime && d >= 2)) continue;
    if (!traco && d < 2) continue;
    // "Nome - 5" existe, mas fora do padrao de fansub e ambíguo demais.
    if (traco && d == 1 && !anime) continue;
    *episodio = v;
    return (long)(traco ? q - 1 : q);
  }
  return -1;
}

static int tokenLimitado(const char *low, size_t pos, size_t n) {
  return (!pos || !bytePalavra((unsigned char)low[pos - 1])) &&
         !bytePalavra((unsigned char)low[pos + n]);
}

static long marcadorQualidade(const char *low) {
  static const char *const tags[] = {
    "2160p", "1080p", "720p", "480p", "4k", "uhd", "bluray", "blu-ray",
    "bdrip", "web-dl", "webdl", "webrip", "hdtv", "hdrip", "dvdrip",
    "x264", "x265", "h264", "h265", "hevc", "avc", "av1", "remux", NULL
  };
  long melhor = -1;
  int i;
  for (i = 0; tags[i]; i++) {
    const char *p = low;
    size_t n = strlen(tags[i]);
    while ((p = strstr(p, tags[i])) != NULL) {
      size_t pos = (size_t)(p - low);
      if (tokenLimitado(low, pos, n) && (melhor < 0 || (long)pos < melhor)) melhor = (long)pos;
      p += n;
    }
  }
  return melhor;
}

// Normaliza pontuacao para espacos. A chave tambem baixa ASCII; bytes UTF-8
// continuam palavra, como no casamento de releases, para titulos nao-ASCII
// nao desaparecerem.
static int limparTitulo(const char *src, size_t len, char *dst, size_t cap, int chave) {
  size_t i, k = 0;
  int espaco = 1;
  if (!cap) return 0;
  for (i = 0; i < len && src[i] && k + 1 < cap; i++) {
    unsigned char c = (unsigned char)src[i];
    int palavra = bytePalavra(c);
    if (!palavra && !chave && (c == '\'' || c == '-')) palavra = 1;
    if (palavra) {
      if (espaco && k && dst[k - 1] != ' ') {
        if (k + 2 >= cap) break;
        dst[k++] = ' ';
      }
      dst[k++] = chave ? (char)tolower(c) : (char)c;
      espaco = 0;
    } else espaco = 1;
  }
  while (k && (dst[k - 1] == ' ' || dst[k - 1] == '-' || dst[k - 1] == '.')) k--;
  dst[k] = 0;
  // Uma chave cortada pode fazer dois titulos compridos coincidirem. Nesse
  // caso o item fica de fora, como fileKey em fontepref.c.
  return i >= len || !src[i];
}

static void chaveNormal(const char *src, char *dst, size_t cap) {
  (void)limparTitulo(src, strlen(src), dst, cap, 1);
}

static int nomeGenerico(const char *src) {
  static const char *const nomes[] = {
    "video", "movie", "filme", "cd1", "cd2", "cd3", "disc1", "disk1", "1", "01", NULL
  };
  char chave[64];
  int i;
  chaveNormal(src, chave, sizeof chave);
  for (i = 0; nomes[i]; i++)
    if (!strcmp(chave, nomes[i])) return 1;
  return !chave[0];
}

static int temToken(const char *src, const char *token) {
  char low[700];
  size_t n = strlen(token);
  const char *p;
  copiaBaixa(src, low, sizeof low);
  for (p = low; (p = strstr(p, token)) != NULL; p += n)
    if (tokenLimitado(low, (size_t)(p - low), n)) return 1;
  return 0;
}

static int interpretar(const char *src, UsbMediaNome *out) {
  char low[700], fonte[700];
  const char *base = src;
  size_t len, corte;
  long m, a;
  int grupoAnime = 0;
  // Grupo anime/torrent na frente ("[SubsPlease] Nome - 05") nao faz parte do
  // titulo. Grupos longos demais ficam: cortar um colchete legítimo seria pior.
  if (src[0] == '[') {
    const char *fecha = strchr(src, ']');
    const char *p;
    if (fecha && fecha - src <= 48) {
      for (p = fecha + 1; *p == ' ' || *p == '-' || *p == '_' || *p == '.'; p++);
      snprintf(fonte, sizeof fonte, "%s", p);
      if (fonte[0]) { base = fonte; grupoAnime = 1; }
    }
  }
  copiaBaixa(base, low, sizeof low);
  len = strlen(low);
  corte = len;
  m = marcadorEpisodio(low, &out->temporada, &out->episodio);
  if (m >= 0) corte = (size_t)m;
  else {
    long absoluto = marcadorEpisodioAbsoluto(low, grupoAnime, &out->episodio);
    if (absoluto >= 0) {
      out->temporada = 0;
      if ((size_t)absoluto < corte) corte = (size_t)absoluto;
    }
  }
  a = marcadorAno(low, corte, &out->ano);
  if (a >= 0) {
    char antes[USBMEDIA_CHAVE];
    (void)limparTitulo(base, (size_t)a, antes, sizeof antes, 1);
    if (!antes[0]) {
      // Titulo que comeca com um numero de quatro digitos ("1917.2019"):
      // o primeiro e parte do titulo, nao o ano. Sem um segundo ano, manter o
      // numero no titulo e deixar o ano desconhecido e melhor que descartar.
      int ano2 = 0;
      long a2 = marcadorAnoDesde(low, (size_t)a + 4, corte, &ano2);
      if (a2 >= 0) {
        out->ano = ano2;
        corte = (size_t)a2;
      } else out->ano = 0;
    } else corte = (size_t)a;
  }
  {
    long q = marcadorQualidade(low);
    if (q >= 0 && (size_t)q < corte) corte = (size_t)q;
  }
  if (!limparTitulo(base, corte, out->titulo, sizeof out->titulo, 0) ||
      !limparTitulo(base, corte, out->chave, sizeof out->chave, 1))
    return 0;
  return out->chave[0] != 0;
}

int usbmedia_nome_parse(const char *arquivo, const char *pasta, UsbMediaNome *out) {
  char arq[700], dir[700], lowDir[700];
  const char *src;
  int t = 0, e = 0, ano = 0, generico;
  int pastaForte;
  if (!out) return 0;
  memset(out, 0, sizeof *out);
  semExt(arquivo && arquivo[0] ? arquivo : "", arq, sizeof arq);
  semExt(pasta && pasta[0] ? pasta : "", dir, sizeof dir);
  copiaBaixa(dir, lowDir, sizeof lowDir);
  generico = nomeGenerico(arq);
  // A pasta so substitui um arquivo generico quando ela propria traz uma
  // evidencia forte (ano ou marcador de episodio). Sem isso, "video.mkv" na
  // raiz ou em Movies/ viraria o rotulo do disco ou da biblioteca.
  pastaForte = dir[0] && (marcadorEpisodio(lowDir, &t, &e) >= 0 ||
                          marcadorAno(lowDir, strlen(lowDir), &ano) >= 0);
  if (generico && !pastaForte) return 0;
  src = generico ? dir : arq;
  return interpretar(src, out);
}

void usbmedia_index_iniciar(UsbMediaIndex *idx, UsbMediaItem *itens, size_t capacidade) {
  if (!idx) return;
  memset(idx, 0, sizeof *idx);
  idx->itens = itens;
  idx->capacidade = itens ? capacidade : 0;
}

typedef struct {
  UsbMediaIndex *idx;
  Uint32 inicio;
  unsigned prazoMs;
  size_t entradas;
} UsbMediaScan;

static void truncar(UsbMediaIndex *idx, int bits) { idx->truncado |= bits; }

static int prazoEstourou(const UsbMediaScan *s) {
  if (s->idx->parar && s->idx->parar(s->idx->u)) return 1;
  return s->prazoMs && SDL_GetTicks() - s->inicio >= s->prazoMs;
}

static int estourouEntradas(const UsbMediaScan *s) {
  return s->entradas >= USBMEDIA_ENTRADAS_MAX;
}

static void nomePastaCaminho(const char *path, char *out, size_t cap) {
  size_t n = strlen(path);
  const char *b;
  if (!cap) return;
  out[0] = 0;
  while (n > 1 && path[n - 1] == '/') n--;
  if (n >= cap) n = cap - 1;
  memcpy(out, path, n);
  out[n] = 0;
  b = baseNome(out);
  if (b != out) memmove(out, b, strlen(b) + 1);
}

static void adicionarItem(UsbMediaIndex *idx, const char *caminho, const char *pasta, const struct stat *st) {
  const char *base = baseNome(caminho);
  UsbMediaNome nome;
  UsbMediaItem *it;
  char pastaBase[USBMEDIA_CAMINHO];
  int escrito;
  idx->videos++;
  if (temToken(base, "sample")) {
    idx->ignorados++;
    return;
  }
  nomePastaCaminho(pasta, pastaBase, sizeof pastaBase);
  if (!usbmedia_nome_parse(base, pastaBase, &nome) || !nome.chave[0]) {
    idx->ignorados++;
    return;
  }
  if (!idx->cada && idx->n >= idx->capacidade) {
    truncar(idx, USBMEDIA_TRUNC_CAPACIDADE);
    return;
  }
  UsbMediaItem solto;
  it = idx->cada ? &solto : &idx->itens[idx->n++];
  memset(it, 0, sizeof *it);
  escrito = snprintf(it->caminho, sizeof it->caminho, "%s", caminho);
  if (escrito < 0 || escrito >= (int)sizeof it->caminho) truncar(idx, USBMEDIA_TRUNC_CAMINHO);
  it->nome = nome;
  it->bytes = (uint64_t)st->st_size;
  it->mtime = (int64_t)st->st_mtime;
  extDoNome(base, it->ext, sizeof it->ext);
  if (idx->cada) {
    if (idx->cada(it, idx->u)) idx->n++;
    else truncar(idx, USBMEDIA_TRUNC_CAPACIDADE);
  }
}

static int pastaIgnorada(const char *nome) {
  static const char *const nomes[] = {
    "system volume information", "$recycle.bin", "recycler", "lost+found",
    "p2p", "wa", "nuvio", "nuvio-timeshift", "sample", "samples", NULL
  };
  char low[160];
  int i;
  if (!nome[0] || nome[0] == '.') return 1;
  copiaBaixa(nome, low, sizeof low);
  for (i = 0; nomes[i]; i++)
    if (!strcmp(low, nomes[i])) return 1;
  return 0;
}

static void varrerDir(UsbMediaScan *s, const char *path, int profundidade) {
  DIR *d;
  struct dirent *e;
  if (profundidade > USBMEDIA_PROFUNDIDADE_MAX) {
    truncar(s->idx, USBMEDIA_TRUNC_PROFUNDIDADE);
    return;
  }
  if (prazoEstourou(s)) {
    truncar(s->idx, USBMEDIA_TRUNC_PRAZO);
    return;
  }
  if (estourouEntradas(s)) {
    truncar(s->idx, USBMEDIA_TRUNC_ENTRADAS);
    return;
  }
  d = opendir(path);
  if (!d) {
    s->idx->ignorados++;
    return;
  }
  s->idx->diretorios++;
  errno = 0;
  while ((e = readdir(d)) != NULL) {
    char filho[USBMEDIA_CAMINHO];
    struct stat st;
    int n;
    if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
    s->entradas++;
    if (prazoEstourou(s)) {
      truncar(s->idx, USBMEDIA_TRUNC_PRAZO);
      break;
    }
    if (estourouEntradas(s)) {
      truncar(s->idx, USBMEDIA_TRUNC_ENTRADAS);
      break;
    }
    n = snprintf(filho, sizeof filho, "%s/%s", path, e->d_name);
    if (n < 0 || n >= (int)sizeof filho) {
      truncar(s->idx, USBMEDIA_TRUNC_CAMINHO);
      continue;
    }
    if (lstat(filho, &st) != 0) {
      s->idx->ignorados++;
      continue;
    }
#ifdef S_ISLNK
    if (S_ISLNK(st.st_mode)) {
      s->idx->ignorados++;
      continue;
    }
#endif
    if (S_ISDIR(st.st_mode)) {
      // `Android` na raiz do volume e a area dos apps (Android/data), nao da pessoa.
      if (pastaIgnorada(e->d_name) || (!profundidade && !strcasecmp(e->d_name, "android"))) {
        s->idx->ignorados++;
        continue;
      }
      varrerDir(s, filho, profundidade + 1);
    } else if (S_ISREG(st.st_mode)) {
      s->idx->arquivos++;
      if (e->d_name[0] != '.' && usbmedia_video_ext(e->d_name)) adicionarItem(s->idx, filho, path, &st);
      else s->idx->ignorados++;
    } else s->idx->ignorados++;
    errno = 0;
  }
  // readdir devolve NULL tanto no fim quanto no erro — o errno os distingue.
  // Pendrive arrancado no meio da varredura e parcial, nao "pasta vazia".
  if (errno) truncar(s->idx, USBMEDIA_TRUNC_LEITURA);
  closedir(d);
}

static int compararItens(const void *pa, const void *pb) {
  const UsbMediaItem *a = pa, *b = pb;
  return strcmp(a->caminho, b->caminho);
}

int usbmedia_varrer(const char *raiz, UsbMediaIndex *idx, unsigned prazoMs) {
  char raizCopia[USBMEDIA_CAMINHO];
  struct stat st;
  size_t n;
  UsbMediaScan s;
  if (!idx || !raiz || !raiz[0]) return 0;
  idx->n = idx->diretorios = idx->arquivos = idx->videos = idx->ignorados = 0;
  idx->truncado = 0;
  n = strlen(raiz);
  while (n > 1 && raiz[n - 1] == '/') n--;
  if (!n || n >= sizeof raizCopia) return 0;
  memcpy(raizCopia, raiz, n);
  raizCopia[n] = 0;
  if (lstat(raizCopia, &st) != 0) return 0;
#ifdef S_ISLNK
  if (S_ISLNK(st.st_mode)) return 0;
#endif
  s.idx = idx;
  s.inicio = SDL_GetTicks();
  s.prazoMs = prazoMs;
  s.entradas = 0;
  if (S_ISDIR(st.st_mode)) {
    varrerDir(&s, raizCopia, 0);
    if (!idx->diretorios && !idx->truncado) return 0;
  }
  else if (S_ISREG(st.st_mode) && usbmedia_video_ext(raizCopia)) {
    idx->arquivos = 1;
    adicionarItem(idx, raizCopia, raizCopia, &st);
  } else return 0;
  if (!idx->cada && idx->n > 1) qsort(idx->itens, idx->n, sizeof idx->itens[0], compararItens);
  return 1;
}

#define USBMEDIA_BASES_MAX 16
#define USBMEDIA_DESCOBERTA_FUNDO 2

static int pastaLegivel(const char *path) {
  struct stat st;
  if (!path || !path[0] || lstat(path, &st) != 0) return 0;
#ifdef S_ISLNK
  if (S_ISLNK(st.st_mode)) return 0;
#endif
  if (!S_ISDIR(st.st_mode)) return 0;
  return access(path, R_OK | X_OK) == 0;
}

static int ehMontagem(const char *path) {
  struct stat a, b;
  char pai[USBMEDIA_CAMINHO];
  if (stat(path, &a) != 0) return 0;
  if (snprintf(pai, sizeof pai, "%s/..", path) >= (int)sizeof pai) return 0;
  if (stat(pai, &b) != 0) return 0;
  return a.st_dev != b.st_dev;
}

static int copiarRaiz(const char *path, char *out, size_t n) {
  size_t len = strlen(path);
  while (len > 1 && path[len - 1] == '/') len--;
  if (!len || len >= n) return 0;
  memcpy(out, path, len);
  out[len] = 0;
  return 1;
}

static int nomeIgnoradoDescoberta(const char *nome) {
  if (!nome || !nome[0] || nome[0] == '.') return 1;
  if (!strcmp(nome, "emulated") || !strcmp(nome, "self")) return 1;
  return pastaIgnorada(nome);
}

static int volumeServe(const char *path, int exigirMontagem) {
  if (!pastaLegivel(path)) return 0;
  if (exigirMontagem && !ehMontagem(path)) return 0;
  return 1;
}

static int primeiroFilhoPasta(const char *base, char *out, size_t n) {
  DIR *d;
  struct dirent *e;
  d = opendir(base);
  if (!d) return 0;
  while ((e = readdir(d))) {
    char filho[USBMEDIA_CAMINHO];
    if (nomeIgnoradoDescoberta(e->d_name)) continue;
    if (snprintf(filho, sizeof filho, "%s/%s", base, e->d_name) >= (int)sizeof filho) continue;
    if (!pastaLegivel(filho)) continue;
    closedir(d);
    return copiarRaiz(filho, out, n);
  }
  closedir(d);
  return 0;
}

// aceitaContentor: so na segunda passada (ultimo recurso). Na primeira o
// filho com nome de contentor nunca e volume — mas a varredura DESCE nele
// mesmo sendo ponto de montagem: no Android o pendrive monta dentro do
// media_rw, e barrar a descida escondia o volume de verdade.
static int acharMontagem(const char *base, int fundo, char *out, size_t n, int aceitaContentor) {
  DIR *d;
  struct dirent *e;
  if (fundo > 0 && volumeServe(base, 1) &&
      (!usbmedia_nome_contentor(base) || aceitaContentor)) return copiarRaiz(base, out, n);
  if (fundo == 0 && volumeServe(base, 1) && !usbmedia_nome_contentor(base)) return copiarRaiz(base, out, n);
  if (fundo > USBMEDIA_DESCOBERTA_FUNDO || !pastaLegivel(base)) return 0;
  d = opendir(base);
  if (!d) return 0;
  while ((e = readdir(d))) {
    char filho[USBMEDIA_CAMINHO];
    if (nomeIgnoradoDescoberta(e->d_name)) continue;
    if (snprintf(filho, sizeof filho, "%s/%s", base, e->d_name) >= (int)sizeof filho) continue;
    if (volumeServe(filho, 1) && (!usbmedia_nome_contentor(filho) || aceitaContentor) &&
        copiarRaiz(filho, out, n)) {
      closedir(d);
      return 1;
    }
    if (pastaLegivel(filho) && (!ehMontagem(filho) || usbmedia_nome_contentor(filho)) &&
        acharMontagem(filho, fundo + 1, out, n, aceitaContentor)) {
      closedir(d);
      return 1;
    }
  }
  closedir(d);
  return 0;
}



int usbmedia_volume_em(const char *const *bases, unsigned nbases, char *out, size_t n) {
  unsigned i;
  if (!out || !n) return 0;
  out[0] = 0;
  if (!bases) return 0;
  for (i = 0; i < nbases; i++) {
    const char *base = bases[i];
    if (!base || !base[0] || !pastaLegivel(base)) continue;
    // Contentor conhecido: o volume e o filho. Pasta comum e a propria raiz,
    // mesmo que tenha Movies/ ou Series/ dentro.
    if (usbmedia_nome_contentor(base) && primeiroFilhoPasta(base, out, n)) return 1;
    if (copiarRaiz(base, out, n)) return 1;
  }
  return 0;
}

static unsigned basesPadrao(char dest[][USBMEDIA_CAMINHO], unsigned max) {
  static const char *const fixas[] = {
    "/tmp/usb", "/media/usb", "/mnt/media_rw", "/opt/storage/usb", "/storage", NULL
  };
  unsigned n = 0, i;
  DIR *d;
  struct dirent *e;
  for (i = 0; fixas[i] && n < max; i++)
    snprintf(dest[n++], USBMEDIA_CAMINHO, "%s", fixas[i]);
  if (n < max && (d = opendir("/opt/media"))) {
    while ((e = readdir(d)) && n < max) {
      if (!strncmp(e->d_name, "USBDrive", 8) &&
          snprintf(dest[n], USBMEDIA_CAMINHO, "/opt/media/%s", e->d_name) < USBMEDIA_CAMINHO)
        n++;
    }
    closedir(d);
  }
  return n;
}

int usbmedia_volume(char *out, size_t n) {
  const char *inj;
  char buf[USBMEDIA_CAMINHO * 4];
  const char *bases[USBMEDIA_BASES_MAX];
  char padrao[USBMEDIA_BASES_MAX][USBMEDIA_CAMINHO];
  unsigned nb = 0, i;
  if (!out || !n) return 0;
  out[0] = 0;
  inj = getenv("NUVIO_USB_BASES");
  if (inj) {
    char *p, *fim;
    if (!inj[0]) return 0;
    snprintf(buf, sizeof buf, "%s", inj);
    for (p = buf; p && nb < USBMEDIA_BASES_MAX; p = fim ? fim + 1 : NULL) {
      fim = strchr(p, ':');
      if (fim) *fim = 0;
      if (*p) bases[nb++] = p;
    }
    return usbmedia_volume_em(bases, nb, out, n);
  }
  nb = basesPadrao(padrao, USBMEDIA_BASES_MAX);
  for (i = 0; i < nb; i++)
    if (acharMontagem(padrao[i], 0, out, n, 0)) return 1;
  // Ultimo recurso: o pendrive rotulado "media"/"usb" montado sem filhos de
  // volume nao seria achado por nome; so entra se nada mais serviu.
  for (i = 0; i < nb; i++)
    if (acharMontagem(padrao[i], 0, out, n, 1)) return 1;
  return 0;
}

static int tokenNaChave(const char *chave, const char *tok, size_t n) {
  const char *p = chave;
  if (!chave || !tok || !n) return 0;
  while (*p) {
    const char *sp = strchr(p, ' ');
    size_t len = sp ? (size_t)(sp - p) : strlen(p);
    if (len == n && !memcmp(p, tok, n)) return 1;
    if (!sp) break;
    p = sp + 1;
  }
  return 0;
}

static int tokensTodos(const char *consulta, const char *chave) {
  const char *p = consulta;
  if (!consulta || !consulta[0] || !chave) return 0;
  while (*p) {
    const char *sp = strchr(p, ' ');
    size_t n = sp ? (size_t)(sp - p) : strlen(p);
    if (!n || !tokenNaChave(chave, p, n)) return 0;
    if (!sp) break;
    p = sp + 1;
  }
  return 1;
}

static size_t copiarCasados(const UsbMediaIndex *idx, UsbMediaItem *out, size_t max,
                            const char *chave, int ano, int tokens) {
  size_t i, n = 0;
  if (!idx || !idx->itens || !chave || !chave[0] || !out || !max) return 0;
  for (i = 0; i < idx->n && n < max; i++) {
    const UsbMediaItem *it = &idx->itens[i];
    if (!it->nome.chave[0]) continue;
    if (tokens) {
      if (!tokensTodos(chave, it->nome.chave)) continue;
    } else if (strcmp(it->nome.chave, chave)) continue;
    if (ano && it->nome.ano && it->nome.ano != ano) continue;
    out[n++] = *it;
  }
  return n;
}

size_t usbmedia_casar(const UsbMediaIndex *idx, const char *titulo, int ano,
                      UsbMediaItem *out, size_t max) {
  char chave[USBMEDIA_CHAVE];
  if (!titulo) return 0;
  chaveNormal(titulo, chave, sizeof chave);
  return copiarCasados(idx, out, max, chave, ano, 0);
}

size_t usbmedia_buscar(const UsbMediaIndex *idx, const char *consulta,
                       UsbMediaItem *out, size_t max) {
  char chave[USBMEDIA_CHAVE];
  if (!consulta) return 0;
  chaveNormal(consulta, chave, sizeof chave);
  return copiarCasados(idx, out, max, chave, 0, 1);
}
