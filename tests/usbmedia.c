#include "usbmedia.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void parseBasico(void) {
  UsbMediaNome n;
  // O separador e o ultimo caractere juntos precisam de espaco para o NUL.
  char longo[USBMEDIA_TITULO + 8];
  memset(longo, 'a', USBMEDIA_TITULO - 2);
  strcpy(longo + USBMEDIA_TITULO - 2, ".b.mkv");
  assert(!usbmedia_nome_parse(longo, "", &n));

  assert(usbmedia_nome_parse("Movie.Name.2023.2160p.WEB-DL.x265.mkv", "", &n));
  assert(!strcmp(n.titulo, "Movie Name"));
  assert(!strcmp(n.chave, "movie name"));
  assert(n.ano == 2023 && n.temporada == 0 && n.episodio == 0);

  assert(usbmedia_nome_parse("Show.Name.S01E02.1080p.WEB-DL.mkv", "", &n));
  assert(!strcmp(n.titulo, "Show Name"));
  assert(!strcmp(n.chave, "show name"));
  assert(n.ano == 0 && n.temporada == 1 && n.episodio == 2);

  assert(usbmedia_nome_parse("video.mkv", "Show.Name.S01E03", &n));
  assert(!strcmp(n.chave, "show name"));
  assert(n.temporada == 1 && n.episodio == 3);

  assert(usbmedia_nome_parse("cd1.mkv", "Movie Name (2021)", &n));
  assert(!strcmp(n.chave, "movie name"));
  assert(n.ano == 2021 && n.episodio == 0);

  assert(usbmedia_nome_parse("Am\303\251lie.2001.1080p.mkv", "", &n));
  assert(!strcmp(n.titulo, "Am\303\251lie"));
  assert(!strcmp(n.chave, "am\303\251lie"));
  assert(n.ano == 2001);

  assert(usbmedia_video_ext("ARQUIVO.MKV"));
  assert(usbmedia_video_ext("x.m2ts"));
  assert(!usbmedia_video_ext("x.txt"));

  assert(usbmedia_nome_parse("Show.Name.1080p.S01E02.WEB-DL.mkv", "", &n));
  assert(!strcmp(n.chave, "show name") && n.temporada == 1 && n.episodio == 2);

  assert(usbmedia_nome_parse("Some.Movie.2160p.WEB-DL.mkv", "", &n));
  assert(!strcmp(n.chave, "some movie") && n.ano == 0 && n.episodio == 0);

  assert(!usbmedia_nome_parse("video.mkv", "Movies", &n));
  assert(!usbmedia_nome_parse("1.mkv", "", &n));

  assert(usbmedia_nome_parse("1917.2019.1080p.mkv", "", &n));
  assert(!strcmp(n.chave, "1917") && n.ano == 2019);
  assert(usbmedia_nome_parse("1917.1080p.mkv", "", &n));
  assert(!strcmp(n.chave, "1917") && n.ano == 0);

  assert(usbmedia_nome_parse("[SubsPlease] Show.Name.S01E05.1080p.mkv", "", &n));
  assert(!strcmp(n.chave, "show name") && n.temporada == 1 && n.episodio == 5);

  assert(usbmedia_nome_parse("[SubsPlease] Show Name - 05 (1080p).mkv", "", &n));
  assert(!strcmp(n.chave, "show name") && n.temporada == 0 && n.episodio == 5);
  assert(usbmedia_nome_parse("Show Name - 05.1080p.mkv", "", &n));
  assert(!strcmp(n.chave, "show name") && n.temporada == 0 && n.episodio == 5);
  assert(usbmedia_nome_parse("The 100.mkv", "", &n));
  assert(!strcmp(n.chave, "the 100") && n.episodio == 0);
}

static const UsbMediaItem *porTrecho(const UsbMediaIndex *idx, const char *trecho) {
  size_t i;
  for (i = 0; i < idx->n; i++)
    if (strstr(idx->itens[i].caminho, trecho)) return &idx->itens[i];
  return NULL;
}

static void scanFixture(const char *raiz) {
  UsbMediaItem itens[8];
  UsbMediaIndex idx;
  const UsbMediaItem *it;
  usbmedia_index_iniciar(&idx, itens, 8);
  assert(usbmedia_varrer(raiz, &idx, 10000));
  assert(!idx.truncado);
  assert(idx.n == 4);
  assert(idx.videos == 6);
  assert(idx.diretorios >= 4);
  assert(idx.arquivos >= 6);

  it = porTrecho(&idx, "Movie.Name.2023");
  assert(it && !strcmp(it->nome.chave, "movie name") && it->nome.ano == 2023);
  assert(!strcmp(it->ext, "mkv") && it->bytes == 3);

  it = porTrecho(&idx, "Show.Name.S01E02");
  assert(it && !strcmp(it->nome.chave, "show name"));
  assert(it->nome.temporada == 1 && it->nome.episodio == 2);

  it = porTrecho(&idx, "video.mkv");
  assert(it && !strcmp(it->nome.chave, "show name"));
  assert(it->nome.temporada == 1 && it->nome.episodio == 3);

  it = porTrecho(&idx, "Am\303\251lie");
  assert(it && !strcmp(it->nome.chave, "am\303\251lie") && it->nome.ano == 2001);

  assert(!porTrecho(&idx, "p2p"));
  assert(!porTrecho(&idx, ".hidden"));
  assert(!porTrecho(&idx, "System Volume Information"));
  assert(!porTrecho(&idx, "SAMPLE"));
  assert(!porTrecho(&idx, ".escondido"));
  assert(!porTrecho(&idx, "link.mkv"));
}

static void scanLimites(const char *raiz) {
  UsbMediaItem um;
  UsbMediaIndex idx;
  usbmedia_index_iniciar(&idx, &um, 1);
  assert(usbmedia_varrer(raiz, &idx, 10000));
  assert(idx.n == 1);
  assert(idx.truncado & USBMEDIA_TRUNC_CAPACIDADE);

  usbmedia_index_iniciar(&idx, &um, 1);
  assert(!usbmedia_varrer("/definitivamente/nao/existe/nuvio-usbmedia", &idx, 10000));
}

static void scanProfundidade(const char *raiz) {
  UsbMediaItem itens[2];
  UsbMediaIndex idx;
  usbmedia_index_iniciar(&idx, itens, 2);
  assert(usbmedia_varrer(raiz, &idx, 10000));
  assert(idx.truncado & USBMEDIA_TRUNC_PROFUNDIDADE);
  assert(idx.n == 0);
}

static int achouCaminho(const UsbMediaItem *out, size_t n, const char *trecho) {
  size_t i;
  for (i = 0; i < n; i++)
    if (strstr(out[i].caminho, trecho)) return 1;
  return 0;
}

// Casamento titulo↔arquivo: catalogo exige chave igual; busca aceita tokens
// inteiros. Ano so filtra quando os dois lados o conhecem.
static void casarFixture(const char *raiz) {
  UsbMediaItem itens[8], out[8];
  UsbMediaIndex idx;
  size_t n;
  usbmedia_index_iniciar(&idx, itens, 8);
  assert(usbmedia_varrer(raiz, &idx, 10000));
  assert(idx.n == 4);

  n = usbmedia_casar(&idx, "Movie Name", 2023, out, 8);
  assert(n == 1 && achouCaminho(out, n, "Movie.Name.2023"));
  n = usbmedia_casar(&idx, "movie.name", 0, out, 8);
  assert(n == 1 && achouCaminho(out, n, "Movie.Name.2023"));
  n = usbmedia_casar(&idx, "Movie Name", 2019, out, 8);
  assert(n == 0);
  n = usbmedia_casar(&idx, "Movie", 0, out, 8);
  assert(n == 0);
  n = usbmedia_casar(&idx, "Show Name", 0, out, 8);
  assert(n == 2);
  assert(achouCaminho(out, n, "Show.Name.S01E02"));
  assert(achouCaminho(out, n, "video.mkv"));
  n = usbmedia_casar(&idx, "Am\303\251lie", 2001, out, 8);
  assert(n == 1 && achouCaminho(out, n, "Am\303\251lie"));
  n = usbmedia_casar(&idx, "", 0, out, 8);
  assert(n == 0);
  n = usbmedia_casar(NULL, "Movie Name", 0, out, 8);
  assert(n == 0);

  n = usbmedia_buscar(&idx, "Movie", out, 8);
  assert(n == 1 && achouCaminho(out, n, "Movie.Name.2023"));
  n = usbmedia_buscar(&idx, "name", out, 8);
  assert(n == 3);
  n = usbmedia_buscar(&idx, "Show", out, 8);
  assert(n == 2);
  n = usbmedia_buscar(&idx, "mov", out, 8);
  assert(n == 0);
  n = usbmedia_buscar(&idx, "", out, 8);
  assert(n == 0);
  n = usbmedia_buscar(&idx, "xyz", out, 8);
  assert(n == 0);
  n = usbmedia_buscar(NULL, "Movie", out, 8);
  assert(n == 0);
}

int main(int argc, char **argv) {
  assert(argc == 3);
  parseBasico();
  scanFixture(argv[1]);
  scanLimites(argv[1]);
  scanProfundidade(argv[2]);
  casarFixture(argv[1]);
  puts("usbmedia ok");
  return 0;
}
