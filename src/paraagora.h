// EXPLORAR DA TV (Fluxo 04, pranchas F-04 a F-51; docs/fluxos/fluxo04/explorar-c.md).
//
// Existe um so Explorar. A barra tem sete acoes (3 perguntas, Curto para hoje,
// Ainda nao vi, Me surpreenda, Mix, Para agora, Salvos) e embaixo mora uma
// pagina por vez: os climas na entrada, um clima aberto, resultados, Mix, Para
// agora, Salvos e a trilha de conexoes. OK numa capa, em qualquer pagina, abre a
// ficha com a MESMA capa em movimento; "Ver conexoes" segue a trilha.
//
// Os titulos vem do catalogo em memoria, de mapa.c (climas e conexoes),
// farolacha.c (resultados), sensemix.c (Mix) e salvos.c. Nada aqui faz rede nem
// disco. As 3 perguntas sao as do Sense (app_abrir_sense). No celular quem
// desenha e explorar.c.
#ifndef NV_PARAAGORA_H
#define NV_PARAAGORA_H
#include <SDL2/SDL.h>
#include <stddef.h>
#include "mapa.h"

void paraagora_iniciar(void);
void paraagora_encerrar(void);
// "Explorar" da pagina do titulo: abre na ficha da obra, com Ver conexoes em
// foco. Com o fio de um selo do Farol (tema ou genero), direto na trilha dele.
// Voltar pede a pagina de volta por paraagora_pediu_abrir. 0 = obra sem nome.
int  paraagora_abrir_obra(const MapaObra *o, const char *fio, int fioGenero, long fioId);
// Abre uma acao da barra (0 a 6, na ordem acima). `tipo`: SENSE_MIX_* no Mix.
void paraagora_abrir_aba(int aba, int tipo);
// A resposta de titulos que esperava na ilha. Voltar sai do Explorar.
void paraagora_abrir_resposta(const char *titulo, const int *idx, int n);
int  paraagora_ativo(void);
void paraagora_evento(const SDL_Event *e);
void paraagora_atualizar(float dt, Uint32 agora);
void paraagora_desenhar(Uint32 agora);
// Pedidos consumiveis (cada leitura zera). `t`/`e` = 0 fora de episodio.
int  paraagora_quer_sair(void);
int  paraagora_pediu_relogio(void);
int  paraagora_pediu_salvar(int *catIdx);
int  paraagora_pediu_abrir(int *idx, int *t, int *e);
// O app avisa quando um salvar terminou.
void paraagora_salvo_mudou(void);
// O que a tela tem a dizer na ilha, no contrato de senseui_ilha_estado: 0 nada,
// 1 em andamento, 5 feito com Desfazer (10 s). Desfazer: 1 = desfez.
int  paraagora_ilha_estado(char *txt, size_t tam);
int  paraagora_ilha_desfazer(void);
#ifdef NV_SHOT_HOOKS
void paraagora_shot_onde(int *pag, int *reg, int *pos, int *n);
void paraagora_shot_trilha(int q);
void paraagora_shot(int pag, int aba, const char *imdb, int reg, int pos);
#endif

#endif
