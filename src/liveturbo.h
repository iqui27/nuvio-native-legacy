// TURBO DA TV AO VIVO: baixa os segmentos HLS em paralelo e entrega ao player
// conforme chegam, por um servidor local em 127.0.0.1.
//
// POR QUE EXISTE. Medido em 25/12/2026 num provedor real: cada conexao entrega
// 1,5 a 2,8 Mbps, numa internet de 245 Mbps, e um canal FHD pede 3,5 a 4. O
// player le um segmento por vez, entao trava com internet sobrando. Dois ou mais
// segmentos ao mesmo tempo somam a velocidade: em 45 s de video, o tempo parado
// caiu de 18 s para 5 s e de 11 s para 2 s.
//
// COMO. O player abre http://127.0.0.1:P/c<n>.m3u8. Um fio renova a playlist,
// ate LT_PAR fios baixam os proximos segmentos, e a playlist entregue esconde os
// LT_FOLGA mais novos: eles ja estao vindo e viram o colchao contra travada.
// O que o turbo nao trata (LL-HLS, byterange, audio separado, TS continuo) segue
// direto, por 302, como antes. Uma sessao por vez: canal novo corta o anterior.
// Nada daqui escreve URL no registro.
#ifndef NV_LIVETURBO_H
#define NV_LIVETURBO_H
#include <stddef.h>

// 1 quando a plataforma usa o turbo: sempre no PC; nas TVs, com "Baixar canais em
// paralelo" ligado (o padrao) (Ajustes > TV ao vivo > Se o canal nao abre). Nunca no navegador.
int  liveturbo_disponivel(void);
// Cabecalhos ("Nome: valor" por linha) da proxima sessao. NULL ou "" = nenhum.
void liveturbo_definir_cabecalhos(const char *cabs);
// Prepara a sessao de `fonte` e devolve a URL local, escrita em `buf`. Devolve a
// propria `fonte` quando o turbo nao se aplica.
const char *liveturbo_resolver(const char *fonte, char *buf, size_t n);
// Aquece a playlist de um canal vizinho (so a playlist, nunca o video): o servidor
// leva de 3 a 9 s na primeira vez e meio segundo depois.
void liveturbo_aquecer(const char *fonte, const char *cabs);
void liveturbo_parar(void);
// O video desta sessao segue aberto (chamar por quadro). Com o buffer cheio o player
// passa bem mais que LT_OCIOSO_MS sem pedir nada, e isso nao e abandono.
void liveturbo_vivo(void);
// Folga de rede da sessao, em centesimos: 100 = os segmentos chegam no tempo
// exato do video; abaixo disso vai travar. 0 = ainda sem medida.
int  liveturbo_folga(void);
// Ultimo "pare um pouco" do provedor nesta sessao (HTTP 429 ou 458); 0 = nenhum.
int  liveturbo_pausa_pedida(void);
// Quantas conexoes o provedor desta URL aceitou no teste; 0 = ainda nao se sabe.
int  liveturbo_limite(const char *fonte);
// Regras puras (tests/liveturbo.c).
// LIMITE DO PROVEDOR: o primeiro canal de cada provedor abre com uma conexao e tenta a
// segunda com a primeira ja entregando. Recusada, o mesmo pedaco e pedido sozinho: se
// vier, o limite e uma, e dali em diante os canais dele abrem direto, sem o turbo.
unsigned long long liveturbo_chave(const char *url);
int  liveturbo_paralelos_regra(int atual, int max, int folga, int recusas);
int  liveturbo_esconder_regra(int segmentos, int folga);
#endif
