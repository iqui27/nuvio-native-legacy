// O QUE O SENSE ANOTA NESTA TV, por perfil, e nada disso sai dela:
//   - os tres ultimos pedidos escritos ou falados (D8-20, "Pedidos recentes");
//   - as sugestoes recusadas e por que (D8-21, "Nao e para mim").
// "Hoje nao" vale ate virar o dia e cala o genero tambem; "Ja vi" e "Nao me interessa" valem
// so para o titulo, sem prazo. Nenhum deles marca o titulo como visto em lugar nenhum.
#ifndef NV_SENSEMEMO_H
#define NV_SENSEMEMO_H
#include <time.h>
#define SENSEMEMO_PEDIDOS 3
#define SENSEMEMO_RECUSAS 200   // por aparelho; a mais velha sai primeiro
typedef struct { char frase[160]; long long quando; } SenseMemoPedido;
enum { SENSEMEMO_JA_VI = 1, SENSEMEMO_HOJE_NAO, SENSEMEMO_NAO_INTERESSA };
void sensememo_pedido(int perfil, const char *frase, long long agora);
int  sensememo_pedidos(int perfil, SenseMemoPedido *o, int max);   // o mais novo primeiro
void sensememo_recusar(int perfil, const char *imdb, const char *genero, int motivo, long long agora);
int  sensememo_recusado(int perfil, const char *imdb, const char *genero, long long agora);
void sensememo_desfazer(int perfil, const char *imdb);
void sensememo_esquecer(void);   // solta a RAM (troca de conta, testes): o arquivo e relido
#endif
