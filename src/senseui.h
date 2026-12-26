// NUVIO SENSE OVERLAY — Glass UI + Generative UI (Onda 2).
//
// Abre direto ao segurar CH+ (ou via atalhos / IPC "sense"), mostra o palco
// translúcido com aurora prismática, entrada por voz/teclado/chips e renderiza
// blocos dinâmicos de Generative UI (texto, ficha, títulos e comparação).
// Criar lista grava na hora; Desfazer a remove por 10 s.
// Sem armazenamento por thread; zero logs de frase, título, perfil ou token.
#ifndef NV_SENSEUI_H
#define NV_SENSEUI_H

#include <SDL2/SDL.h>
#include <stddef.h>
#include "senseacao.h"

void senseui_abrir(int iniciarOuvindo);
void senseui_abrir_pausa(void);                  // OK no Nuvio Sense do Painel de Pausa
void senseui_abrir_dock(void);
void senseui_perguntas_dock(void);
// A resposta da escolha guiada que estava na tela; NULL se a pessoa saiu antes
// do resultado ou ja tinha outra resposta. Vale ate o proximo pedido.
const SenseResposta *senseui_guiada_resultado(void);
void senseui_frase_dock(const char *frase);
void senseui_revelar_dock(float alfa);
int senseui_voltou_dock(void);
void senseui_resposta_dock(const char *frase);   // a resposta que a Dock ja tem, aqui por inteiro
int  senseui_pediu_resposta(void);               // ha um pedido no motor
void senseui_passar_dock(void);                  // a Dock assume a resposta: some sem recolher
// I1/I2: o estado do pedido recolhido para a pilula do relogio (0 nada,
// 1 pensando, 2 pronto aguardando OK, 3 erro, 4 escuta, 5 acao feita com
// Desfazer por 10 s — I1-07) e o texto a mostrar.
int senseui_ilha_estado(char *txt, size_t tam);
// I1-07: OK na ilha focada com o Feito (estado 5) desfaz; 1 = desfez.
// Feito de outra tela no lugar do Feito do Sense, por 10 s: Desfazer e o de ilhaacao.c.
void senseui_ilha_feito(const char *txt);
int senseui_ilha_desfazer(void);
int senseui_ilha_resposta_titulos(char *titulo, size_t tam, int *idx, int max);
void senseui_ilha_consumir(void);
void senseui_abrir_frase(const char *frase);
void senseui_abrir_pedido(SensePedidoLocal pedido);
void senseui_pedido_dock(SensePedidoLocal pedido);
void senseui_fechar(void);
void senseui_encerrar(void);
int  senseui_aberto(void);

void senseui_evento(const SDL_Event *e);
void senseui_atualizar(float dt, Uint32 agora);
void senseui_desenhar(Uint32 agora);

// Consumidores one-shot lidos por app.c a cada quadro:
int  senseui_pediu_central(void);
int  senseui_pediu_titulo(char *imdbOut, size_t cap, int *catIdxOut);
// Junto do titulo pedido: tocar do ponto salvo ou do comeco (O3-01). Consome.
enum { PED_ABRIR = 0, PED_RETOMAR, PED_INICIO };
int  senseui_pediu_tocar(void);
int  senseui_pediu_titulo_ep(char *imdbOut, size_t cap, int *catIdxOut,
                             int *tempOut, int *epOut);
int  senseui_pediu_comparar(int *catIndices, int max);
int  senseui_pediu_tela(char *telaOut, size_t cap);

// A frase digitada no overlay (vazia quando nao ha). A aba Sense do Dock le
// ela para mostrar o campo preenchido ao voltar do overlay (refs/D8-07/08).
void senseui_frase_atual(char *dst, size_t cap);

#endif
