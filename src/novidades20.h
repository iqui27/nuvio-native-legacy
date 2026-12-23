// GUIA DAS NOVIDADES DA 2.0 (mockup aprovado 05-whatsnew-20.html).
//
// Tela inteira, no lugar do cartao da 1.8.0 como o UNICO "primeira vez" daqui
// em diante: abertura (V01: Iniciar guia / Só o que mudou / Ver depois), onze
// capitulos com a parte do app de que falam a direita (V02), o resumo "O que
// muda pra você" em tres colunas, a tela final (V03) e "Sair do guia?" (V04).
//
// QUANDO ABRE (decisao do dono, 05/10): UMA vez, na primeira abertura da 2.0,
// para TODO MUNDO — quem atualiza e quem instala do zero (este ganha tambem o
// botao "Abrir o Guia de uso" na tela final). A marca N20_ARQ e gravada quando
// o guia abre: "Ver depois" e "Sair" nao o trazem de volta sozinho. Depois, so
// por Ajustes › Sobre e ajuda › Novidades 2.0 (AJ_NOVIDADES20).
//
// O APARELHO NAO E ESCOLHIDO: vem da build (ptv_plataforma, NV_TPK40). O que
// nao existe aqui aparece apagado com "Não neste aparelho".
#ifndef NV_NOVIDADES20_H
#define NV_NOVIDADES20_H
#include <SDL2/SDL.h>

#define N20_VERSAO "2.0"
#define N20_ARQ "novidades-20-guia.txt"

void novidades20_dir(const char *dirArte);
// Uma vez, com a home de pe: prepara a fila antiga (novidadesfila_preparar),
// grava a marca da 1.8.0 (o cartao dela nao aparece mais) e abre o guia se a
// 2.0 ainda nao foi vista.
void novidades20_primeira_vez(void);
// Mesma gravacao da primeira_vez (fila antiga vista, marca da 2.0), SEM abrir
// o guia: quem conduz o primeiro uso e o Comecar da 2.1 (comecar.h).
void novidades20_suprimir(void);
int  novidades20_aberto(void);
// `novo` = 1: instalacao nova (a tela final oferece o Guia de uso primeiro).
void novidades20_abrir(int novo);
void novidades20_evento(const SDL_Event *e);
void novidades20_atualizar(float dt, Uint32 agora);
// Desenha o guia (tela inteira) ou o fim do esmaecer de saida por cima do app.
void novidades20_desenhar(Uint32 agora);
int  novidades20_visivel(void);

#define N20_PEDIU_NADA 0
#define N20_PEDIU_GUIA 1   // Ajustes › Sobre e ajuda › Guia de uso
int novidades20_pedido(void);

// ---- Para a captura e os testes.
enum { N20_DEV_ANDROID = 0, N20_DEV_LG, N20_DEV_TPK, N20_DEV_WGT, N20_DEV_LINUX, N20_DEV_MACOS, N20_NDEV };
enum { N20_HERO = -1, N20_RESUMO = -2, N20_FIM = -3 };
#define N20_NCAP 11
void novidades20_aparelho(int dev);   // forca o aparelho (-1 = o da build)
int  novidades20_dev(void);
int  novidades20_telas(void);         // telas na lista atual (hero..fim)
int  novidades20_tela(void);          // indice da tela atual
int  novidades20_tela_tipo(int i);    // capitulo 0..10 ou N20_HERO/RESUMO/FIM
int  novidades20_essencial(void);
int  novidades20_saindo(void);        // "Sair do guia?" aberto
int  novidades20_foco(void);          // botao em foco (hero, fim ou dialogo)
// 1 = o item (0..N20_NAPARELHO-1) da coluna "No seu aparelho" existe aqui.
#define N20_NAPARELHO 6
int  novidades20_disponivel(int item);
const char *novidades20_cap_nome(int cap);
void novidades20_ir(int tela);        // pula sem transicao (capturas)
const char *novidades20_dev_nome(void);
int  novidades20_cap_atual(void);     // 1..novidades20_caps_total() nos capitulos, 0 fora
int  novidades20_caps_total(void);    // 11 no modo completo, 9 no essencial
int  novidades20_sair_acoes(void);    // 2 (V04-C1: Continuar / Sair assim mesmo)
float novidades20_troca_alfa(void);   // 0..1 progresso do crossfade (T7a, 160 ms)
void  novidades20_ir_animado(int tela);
int   novidades20_mini_renders(void);
void  novidades20_mini_renders_zerar(void);
int   novidades20_tela_estado(void);
int   novidades20_sair_estado(void);
#endif
