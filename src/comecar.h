// COMEÇAR (2.1): primeiro uso guiado em 4 passos — perfil, trazer suas coisas,
// acompanhar (trackers) e o resumo com o tour opcional. Mockup:
// design/2.1/comecar.html. A regra de quando aparece e o que fica gravado esta
// em comecarregra.h (testada sem SDL); aqui so a tela.
//
// O QUE ESTA LIGADO DE VERDADE: o login do Trakt e do Simkl (o mesmo codigo de
// Ajustes), o nome digitado no teclado da TV e o que ficou gravado em
// comecar.txt. O QUE AINDA NAO: nome e cor so valem para a saudacao do resumo —
// nao criam nem renomeiam o perfil da conta. Na TV, selecionar um avatar e
// concluir salva a receita local do perfil. Conta Stremio (link de
// autenticacao) e AIOManager (link digitado no celular) importam via
// importarfluxo.h. O "Perfil infantil" do passo 1 e a marca de
// perfilinfantil.h, que barra o guia de TV ao vivo e o Reproduzir acima de 10
// anos (app.c).
//
// PASSO 2 (O17): "Por onde quer começar?" com Suas contas (subtela com Stremio,
// AIOManager e Nuvio), Seus servidores (srvsetup), TV ao vivo (a folha de conta
// nova dos Ajustes; some no perfil infantil) e Começar do zero.
//
// SAIDAS (parecer UX do Fluxo 00): Voltar no passo 1 volta para a tela de
// antes sem gravar nada; no passo 2 com importacao em curso, cancela a
// importacao e fica; nos demais, volta um passo. Segurar Voltar nao pula
// (o hold de 700 ms saiu). So "Pular tudo" e concluir gravam; fechar o app
// no meio nao deixa nada.
#ifndef NV_COMECAR_H
#define NV_COMECAR_H
#include <SDL2/SDL.h>

#define COMECAR_ARQ "comecar.txt"

// Uma vez no arranque, ANTES do login e do sync: anota se a instalacao ja tinha
// dados de pessoa (sessao, perfis, progresso). Quem tem nunca ve o Começar.
void comecar_marcar_dados(void);
// Uma vez, com a home de pe. `loginNovo` = 1 quando a conta entrou agora por
// login, 0 quando a sessao veio restaurada (ver comecarregra_decidir).
void comecar_decidir(int loginNovo);
// Abre o fluxo completo de qualquer lugar (Ajustes › Sobre e ajuda).
void comecar_abrir(void);

int  comecar_aberto(void);
int  comecar_visivel(void);
void comecar_evento(const SDL_Event *e);
// Primeiro no app_evento, antes de qualquer camada: 1 = engolir (resto de um
// OK ou Back segurado que comecou no Comecar, ate o KEYUP real).
int  comecar_gesto(const SDL_Event *e);
void comecar_atualizar(float dt, Uint32 agora);
// Desenha a tela inteira, ou o fim do esmaecer de saida por cima do app.
void comecar_desenhar(Uint32 agora);

#define COMECAR_PEDIU_NADA 0
#define COMECAR_PEDIU_TOUR 1   // abrir o tour (novidades20_abrir)
int  comecar_pedido(void);

// ---- Para a captura e os testes.
int  comecar_passo(void);        // 0..3
int  comecar_foco(void);
void comecar_teste_esquecer(void);

#ifdef AJUSTES_TESTE
#include "traktauth.h"
#include "simklauth.h"
#include "gfx.h"
// Estado injetado: o harness (tests/fluxo00_lote3_shot.c) desenha e dirige a
// tela de producao sem servidor, sem trackers e sem catalogo. NULL volta as
// chamadas reais.
typedef struct { const char *titulo, *img; int temporada, episodio, restanteMin; } ComecarTesteMini;
typedef struct {
  int traktLigado, simklLigado;
  TraEstado traEstado;
  SmkEstado smkEstado;
  const char *traCodigo, *traUrl, *smkCodigo, *smkUrl;
  int addons, colecoes, salvos, vistos, pularAbertura;
  int infantil, infantilTravado;
  int servidores, tvListas;   // bits: Plex/Jellyfin/Emby e Xtream/M3U/Stalker
  int miniN;
  ComecarTesteMini mini[4];
} ComecarTeste;
void comecar_teste_estado(const ComecarTeste *t);
// O nome do perfil direto (o fluxo real exige nome para passar do passo 1).
void comecar_teste_nome(const char *nome);
// Varredura D-pad: ids focaveis do passo atual e salto direto a passo/foco
// (foco < 0 = foco inicial do passo).
int  comecar_teste_itens(int *ids, int max);
void comecar_teste_ir(int passo, int foco);
int  comecar_teste_retangulos(GfxRect *r, int max);
int  comecar_teste_spec(void);
int  comecar_teste_contas(void);   // passo 2: 1 na subtela "Suas contas"
const char *comecar_teste_rotulo(void);      // a pilula principal do rodape
const char *comecar_teste_feito(int id);     // "Jellyfin conectado"; "" = nada entrou
const char *comecar_teste_desc(int id);      // a frase da linha quando nada entrou
// Medidas do desenho (pixels da tela): pinturas fora da tela enquanto ligado,
// a mini Home e o topo de cada linha do resumo do ultimo quadro medido.
void comecar_teste_limites(int liga);
int  comecar_teste_fora(GfxRect *primeiro);
// Caixas dos textos do painel do Stremio no ultimo quadro (o primeiro e o
// painel), e quantos textos dali sairam cortados com reticencias.
int  comecar_teste_caixas(GfxRect *r, const char **nomes, int max, int *cortes);
void comecar_teste_medir(void);
int  comecar_teste_medidas(GfxRect *mini, float *linhas, int max);
#endif

#endif
