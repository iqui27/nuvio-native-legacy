#ifndef NV_USB_MEDIA_H
#define NV_USB_MEDIA_H

// Scanner/indexador de midia USB, sem rede e sem interface. A camada de
// descoberta/UI decide quando rodar e o que fazer com o indice; aqui so ha a
// leitura limitada de uma arvore local e a extracao conservadora do nome.
//
// Privacidade: nenhum caminho ou titulo sai desta estrutura por si so, nada e
// registrado em log e nenhum arquivo e aberto para ler conteudo — apenas
// lstat/readdir. Links simbolicos nunca sao seguidos.

#include <string.h>
#include <stddef.h>
#include <stdint.h>

#define USBMEDIA_CAMINHO 1024
#define USBMEDIA_TITULO 160
#define USBMEDIA_CHAVE 192
#define USBMEDIA_EXT 8

typedef struct {
  char titulo[USBMEDIA_TITULO];  // texto de apresentacao recuperado do nome
  char chave[USBMEDIA_CHAVE];    // letras ASCII em minuscula, pontuacao colapsada em espacos
  int ano;                       // 0 quando o nome nao diz
  int temporada;                 // 0 = filme ou numeracao absoluta/desconhecida
  int episodio;                  // 0 = filme/titulo inteiro
} UsbMediaNome;

typedef struct {
  char caminho[USBMEDIA_CAMINHO]; // caminho absoluto ou relativo conforme a raiz recebida
  UsbMediaNome nome;
  uint64_t bytes;
  int64_t mtime;
  char ext[USBMEDIA_EXT];        // minuscula, sem ponto ("mkv")
} UsbMediaItem;

enum {
  USBMEDIA_TRUNC_CAPACIDADE = 1,
  USBMEDIA_TRUNC_PROFUNDIDADE = 2,
  USBMEDIA_TRUNC_ENTRADAS = 4,
  USBMEDIA_TRUNC_PRAZO = 8,
  USBMEDIA_TRUNC_CAMINHO = 16,
  USBMEDIA_TRUNC_LEITURA = 32
};

typedef struct {
  UsbMediaItem *itens;
  size_t capacidade;
  size_t n;
  size_t diretorios;
  size_t arquivos;
  size_t videos;
  size_t ignorados;
  int truncado;                 // bits USBMEDIA_TRUNC_*
  // Opcional: recebe cada video em vez de guardar em `itens`. 0 = nao coube.
  int (*cada)(const UsbMediaItem *it, void *u);
  // Opcional: 1 = parar a varredura ja (o volume saiu). Recebe o mesmo `u`.
  int (*parar)(void *u);
  void *u;
} UsbMediaIndex;

void usbmedia_index_iniciar(UsbMediaIndex *idx, UsbMediaItem *itens, size_t capacidade);

// Interpreta um nome de arquivo (preferencialmente basename, sem extensao ou
// com ela). `pasta` e opcional e serve de fallback para nomes genericos
// ("video.mkv", "cd1.mkv") quando ela propria traz ano ou episodio — fallback
// fraco demais viraria o nome da biblioteca ou do disco. Devolve 1 quando
// sobrou um titulo utilizavel.
// Basename de pasta-contentor de montagem (Android/Linux): nunca e volume,
// mesmo sendo ponto de montagem — o volume e um filho dela.
static inline int usbmedia_nome_contentor(const char *path) {
  const char *b = 0;
  const char *p;
  if (!path) return 0;
  for (p = path; *p; p++) if (*p == '/') b = p + 1;
  if (!b) b = path;
  return !strcmp(b, "usb") || !strcmp(b, "media_rw") ||
         !strcmp(b, "storage") || !strcmp(b, "media");
}

int usbmedia_nome_parse(const char *arquivo, const char *pasta, UsbMediaNome *out);

// 1 quando a extensao e de um container de video conhecido, sem inferir codec.
int usbmedia_video_ext(const char *nome);

// Percorre `raiz` sem seguir links. Devolve 1 quando a raiz foi lida; 0 quando
// ela nao existe, nao e pasta/video ou nao pode ser aberta. Um retorno 1 pode
// ser parcial: confira `truncado`. `prazoMs` 0 desliga o teto de tempo. O
// resultado e ordenado por caminho para facilitar fixture e consumo incremental.
// A chamada e sincrona: a integracao futura deve roda-la fora do fio da UI.
int usbmedia_varrer(const char *raiz, UsbMediaIndex *idx, unsigned prazoMs);

// Acha um volume USB montado, inclusive somente leitura. Nunca grava e nunca
// segue link. `usbmedia_volume` usa as bases da plataforma, ou
// `NUVIO_USB_BASES` (lista separada por ':') quando a variavel existe.
// `usbmedia_volume_em` percorre so as bases dadas e nao exige ponto de
// montagem — e o gancho dos testes. Devolve 1 e copia a raiz em `out`.
int usbmedia_volume(char *out, size_t n);
int usbmedia_volume_em(const char *const *bases, unsigned nbases, char *out, size_t n);

// Casa um titulo de catalogo com o indice ja varrido. A chave do pedido e a
// do item precisam ser iguais depois da mesma normalizacao do indexador.
// `ano` 0 nao filtra; se os dois lados tem ano e eles diferem, o item fica
// de fora. Consulta vazia nao casa. Copia ate `max` itens em `out` e devolve
// quantos copiou. Nao varre disco e nao integra busca nem player.
size_t usbmedia_casar(const UsbMediaIndex *idx, const char *titulo, int ano,
                      UsbMediaItem *out, size_t max);

// Casa uma consulta de busca: cada token inteiro da consulta precisa
// aparecer na chave do item. "mov" nao casa "movie name". Mesmas regras de
// copia e de consulta vazia que usbmedia_casar.
size_t usbmedia_buscar(const UsbMediaIndex *idx, const char *consulta,
                       UsbMediaItem *out, size_t max);

#endif
