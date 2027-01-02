#ifndef NV_NASREDE_H
#define NV_NASREDE_H
#include <stddef.h>
// Procura NAS e computadores com pasta compartilhada na rede de casa (mDNS). BLOQUEIA ate
// ~3 s: fio proprio. `url` vem pronta quando ha WebDAV; vazia quando so ha SMB.
typedef struct { char nome[64], ip[40], url[80]; } NasRede;
int nasrede_procurar(NasRede *out, int max);
// Uma resposta mDNS (testes). Devolve quantos estao em `out` depois dela.
int nasrede_ler(const unsigned char *p, int len, const char *ip, NasRede *out, int n, int max);
#endif
