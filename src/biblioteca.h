// Tela Biblioteca: abas no topo e uma grade de posteres embaixo.
//
// Ela e a unica tela do app onde o conteudo e um CONJUNTO do usuario, nao uma
// vitrine editorial. Por isso as abas nao sao decoracao: "Minha Lista" e
// "Comprados" existem no aparelho como estado de conta e mudam durante o uso,
// e a tela precisa continuar legivel quando esse conjunto esta vazio.
#ifndef NV_BIBLIOTECA_H
#define NV_BIBLIOTECA_H
#include <SDL2/SDL.h>
#include "catalogo.h"
#include "simkltit.h"

int  biblioteca_iniciar(void);
void biblioteca_retomar(void);
void biblioteca_acao_barra(int); // iPhone: 10 = Ordenar, 11 = Filtrar (barra do sistema)
void biblioteca_abrir_listas(void);
void biblioteca_abrir_sessao(void); // foco/fonte transitorios; conserva preferencias
void biblioteca_abrir_da_home(int fonteAjuste, int ordemFil, int ocultarVistos);
void biblioteca_evento(const SDL_Event *e);
void biblioteca_atualizar(float dt, Uint32 agora);
void biblioteca_desenhar(Uint32 agora);
int  biblioteca_quer_sair(void);   // 1 quando o Back deve fechar a tela
int  biblioteca_pediu_relogio(void);
// OK em "Connect Trakt" no vazio de Colecoes: o app abre Ajustes no Trakt.
int  biblioteca_pediu_trakt(void);
// OK em "Connect MDBList" no vazio de Listas (B3-03): o app abre Ajustes no MDBList.
int  biblioteca_pediu_mdblist(void);
// OK em "Explorar títulos" na lista vazia (B4-02): o app abre a tela Explorar.
int  biblioteca_pediu_explorar(void);
void biblioteca_encerrar(void);
// Headless navigation checks: actual row/column and selected action.
void biblioteca_teste_foco(int *fileira, int *coluna, int *acao);

// Optional personal-server ORIGENS rows. Provider owns data and selection.
// Called on the UI thread; no server connection or network work belongs here.
typedef int (*BibliotecaOrigens)(int index, const char **name, const char **sub, int *count);
void biblioteca_origens_servidores(BibliotecaOrigens rows, void (*select)(int index));
// Membership callback: provider -1 means any server, 0 Plex, 1 Jellyfin, 2 Emby.
void biblioteca_servidores_contem(int (*contains)(const CatItem *, int));
// Quality (height/HDR) of a title on the personal servers, for the Library
// list availability column. Optional: without it the list asks servidores_info.
void biblioteca_servidores_qualidade(int (*info)(const CatItem *, int *altura, int *hdr));
void biblioteca_servidor_filtrar(int provider);
// Sagas da aba Coleções (B1-06). Quem sabe de qual saga um filme faz parte e
// sagas.c; sem ele a aba mostra um mosaico por titulo. Tudo no fio principal.
typedef struct {
  int (*de)(const CatItem *ci, long *id, char *nome, size_t n);   // 1 saga, 0 nenhuma, -1 nao se sabe
  void (*pedir)(const CatItem *ci);
  unsigned (*revisao)(void);
  void (*abrir)(long id, const char *nome);
} BibSagas;
void biblioteca_sagas(const BibSagas *fonte);
// What Simkl says was watched (simkltit.h), next to Trakt's list. Without it the
// tab has Trakt's alone. A title being watched again is in progress too.
typedef struct {
  SimklTitulo *(*lista)(int *n);   // by imdb and then films first; the caller frees
  unsigned (*revisao)(void);
  int (*revendo)(const CatItem *ci);
  int (*proprio)(const char *imdb, const char *tipo);   // cat_historico_estado_proprio
  void (*renovar)(void);   // the screen opens: what this app changed there, if anything
} BibVistosSimkl;
void biblioteca_vistos_simkl(const BibVistosSimkl *fonte);

// OK pressionado sobre um poster: consome o pedido e devolve 1, escrevendo em
// *indiceCatalogo o indice do item NO CATALOGO (nao a posicao na grade — a
// grade e filtrada, e quem abre o detalhe precisa do item real).
int  biblioteca_pediu_abrir(int *indiceCatalogo);
int  biblioteca_pediu_torbox_play(int *usenet, int *item, int *arquivo, const char **titulo);

// Estado de conta, em memoria. Exposto porque quem marca um titulo e a tela de
// detalhe (o botao "+"), nao a biblioteca: sem isto a aba "Minha Lista" so
// poderia ser alimentada por dentro deste modulo, e o "+" do detalhe nao teria
// onde escrever.
int  biblioteca_na_lista(int indiceCatalogo);
void biblioteca_alternar_lista(int indiceCatalogo);
int  biblioteca_comprado(int indiceCatalogo);

// Alfa do veu desenhado neste quadro (painel de fontes, opcoes, compartilhar,
// excluir): app.c desenha o relogio por cima e o apaga na mesma medida.
float biblioteca_veu(void);
// Poe o relogio na linha do cabecalho destas telas (depois de ilha_posicionar).

// Estado da lista aberta para os testes de tela: modo de edicao (0 nada, 1 ordem,
// 2 notas), chip em foco, posicao do titulo pego (-1 solto), QR na tela, fileira.
// Devolve o recado vivo da ultima acao ("" se nao ha).
int biblioteca_teste_trilha(void);
const char *biblioteca_teste_estado(int *ed, int *acao, int *pega, int *compart, int *fileira);

#endif
