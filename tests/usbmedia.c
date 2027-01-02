#include "usbmedia.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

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

static void escrever(const char *caminho) {
  FILE *f = fopen(caminho, "w");
  assert(f);
  fclose(f);
}

static int existe(const char *caminho) {
  struct stat st;
  return lstat(caminho, &st) == 0;
}

// Descoberta so leitura: aceita volume sem permissao de escrita, ignora link
// e nao cria arquivo de prova. Bases injetadas nao exigem ponto de montagem.
// O contentor (/storage, usb, media_rw, media) nunca e o volume — nem no
// caminho de producao, onde /storage e ponto de montagem no Android.
static void nomeContentor(void) {
  assert(usbmedia_nome_contentor("/storage"));
  assert(usbmedia_nome_contentor("/mnt/media_rw"));
  assert(usbmedia_nome_contentor("/opt/storage/usb"));
  assert(usbmedia_nome_contentor("/media"));
  assert(!usbmedia_nome_contentor("/opt/media/USBDrive1"));
  assert(!usbmedia_nome_contentor("/storage/usbstick"));
  assert(!usbmedia_nome_contentor("/mnt/usbbak2"));
  assert(!usbmedia_nome_contentor(NULL));
  assert(!usbmedia_nome_contentor(""));
}

static void descobrirVolume(void) {
  char modelo[] = "/tmp/nuvio-usbmedia-vol.XXXXXX";
  char *raiz = mkdtemp(modelo);
  char container[512], volume[512], filho[512], link[512], saida[USBMEDIA_CAMINHO];
  char prova[512];
  const char *bases[2];
  assert(raiz);
  snprintf(container, sizeof container, "%s/usb", raiz);
  snprintf(volume, sizeof volume, "%s/usb/stick", raiz);
  snprintf(filho, sizeof filho, "%s/usb/stick/Filme.2020.mkv", raiz);
  snprintf(link, sizeof link, "%s/usb/atalho", raiz);
  snprintf(prova, sizeof prova, "%s/usb/stick/.nuvio-prova", raiz);
  assert(mkdir(container, 0755) == 0);
  assert(mkdir(volume, 0755) == 0);
  escrever(filho);
  assert(symlink(volume, link) == 0);
  assert(chmod(volume, 0555) == 0);

  bases[0] = container;
  bases[1] = NULL;
  saida[0] = 'x';
  assert(usbmedia_volume_em(bases, 1, saida, sizeof saida));
  assert(!strcmp(saida, volume));
  assert(!existe(prova));
  assert(setenv("NUVIO_USB_BASES", container, 1) == 0);
  assert(usbmedia_volume(saida, sizeof saida));
  assert(!strcmp(saida, volume));
  unsetenv("NUVIO_USB_BASES");

  bases[0] = link;
  assert(!usbmedia_volume_em(bases, 1, saida, sizeof saida));
  assert(!saida[0]);

  bases[0] = "/nao/existe/nuvio-usbmedia-base";
  assert(!usbmedia_volume_em(bases, 1, saida, sizeof saida));

  assert(chmod(volume, 0755) == 0);
  unlink(link);
  unlink(filho);
  rmdir(volume);
  rmdir(container);
  rmdir(raiz);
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

// Varredura real por montagem (fixture tmpfs montada pela .sh em namespace):
// filho com nome de contentor nao vira volume, mesmo sendo ponto de montagem.
// NUVIO_USB_SCAN_ESPERA vazio = nada pode ser achado; senao, o caminho exato.
static void scanContentorMontagem(void) {
  const char *espera = getenv("NUVIO_USB_SCAN_ESPERA");
  char saida[USBMEDIA_CAMINHO];
  if (!espera) return;
  saida[0] = 0;
  if (!espera[0]) {
    assert(!usbmedia_volume(saida, sizeof saida));
    assert(!saida[0]);
  } else {
    assert(usbmedia_volume(saida, sizeof saida));
    assert(!strcmp(saida, espera));
  }
  puts("scanContentorMontagem ok");
}

int main(int argc, char **argv) {
  assert(argc == 3);
  if (getenv("NUVIO_USB_SCAN_SOMENTE")) {
    scanContentorMontagem();
    puts("usbmedia ok");
    return 0;
  }
  parseBasico();
  scanFixture(argv[1]);
  scanLimites(argv[1]);
  scanProfundidade(argv[2]);
  descobrirVolume();
  nomeContentor();
  scanContentorMontagem();
  casarFixture(argv[1]);
  puts("usbmedia ok");
  return 0;
}
