#ifndef NV_TAILNET_H
#define NV_TAILNET_H
#include <stddef.h>
// TAILSCALE DENTRO DO APP: o NAS e o Jellyfin de casa, de qualquer lugar. So o Nuvio entra na
// rede; o resto da TV continua como esta. A biblioteca (libnuviotail.so, tools/tailnet) e um
// arquivo a parte, aberto so quando a pessoa conecta: quem nao usa nao paga nada.
enum { TAILNET_FORA = 0, TAILNET_DESLIGADO, TAILNET_LIGANDO, TAILNET_AGUARDANDO, TAILNET_CONECTADO, TAILNET_ERRO };
#define TAILNET_PARES 8
typedef struct { char nome[64], ip[48]; int online, caminho; } TailnetPar;   // caminho: 0 sem uso, 1 direto, 2 por intermediario
typedef struct { int estado, nPares; char url[200], conta[96], nome[64], erro[160]; TailnetPar par[TAILNET_PARES]; } TailnetInfo;
void tailnet_info(TailnetInfo *o);   // barato: le o que o fio publicou
void tailnet_arranque(void);         // no inicio: religa quem ja tinha conectado
int  tailnet_conectar(void);
void tailnet_cancelar(void);         // desiste de conectar
void tailnet_sair(void);             // tira esta TV da conta e apaga a chave
int  tailnet_e_dela(const char *url);   // 100.64.0.0/10 ou *.ts.net
// Proxy para a libcurl, "" quando o endereco nao e da rede ou ela esta desligada.
const char *tailnet_proxy(const char *url, char *buf, size_t n);
// Para o player nativo, que nao fala com o proxy: http vira uma porta local. Senao, `url`.
const char *tailnet_local(const char *url, char *buf, size_t n);
#endif
