#ifndef NV_DC_PREFIXO_H
#define NV_DC_PREFIXO_H

#include <pthread.h>
#include <stdint.h>
#include <stddef.h>

typedef enum {
  DC_OK, DC_FORA, DC_CANCELADO, DC_ERRO
} DcResultado;

typedef struct {
  int fd;
  int64_t limite, publicado;
  DcResultado estado;
  pthread_mutex_t trava;
} DcPrefixo;

// Experimento POSIX (#764). Uma sessão por fonte, um único produtor e
// vários leitores. O dono fornece um arquivo temporário exclusivo, vazio,
// O_RDWR sem O_APPEND, e mantém o fd aberto até juntar todos os fios e
// destruir a sessão. O dono também responde pela remoção do arquivo.
int dc_prefixo_iniciar(DcPrefixo *p, int fd, int64_t limite);
void dc_prefixo_destruir(DcPrefixo *p);

// Publica o bloco inteiro para leitura (sem garantia de persistência).
// O produtor deve parar ao primeiro resultado diferente de DC_OK.
DcResultado dc_prefixo_gravar(DcPrefixo *p, const void *dados, size_t tam);

// DC_FORA se o intervalo inteiro ainda não cabe no prefixo ou é inválido.
// Nunca espera pelo produtor. Só consumir o buffer em DC_OK.
// DC_ERRO (inclusive leitura curta) e DC_CANCELADO encerram a sessão.
// Cancelar não interrompe uma syscall em curso, mas impede sua publicação.
DcResultado dc_prefixo_ler(DcPrefixo *p, int64_t inicio, void *buf, size_t tam);
void dc_prefixo_cancelar(DcPrefixo *p);

#endif
