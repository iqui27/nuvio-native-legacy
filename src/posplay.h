// PÓS-REPRODUÇÃO: o que aparece quando o título está acabando.
//
// Portado do `postPlayRecommendationController` do app web 1.0.6, que por sua
// vez veio do Android TV. As regras de QUANDO aparecer sao as de la, medidas no
// fonte e nao escolhidas aqui:
//   - FILME: quando o progresso passa de 90% da duracao
//     (DEFAULT_POST_PLAY_MOVIE_THRESHOLD_PERCENT).
//   - SERIE: nos creditos; autoplay opcional com contagem configuravel
//     (desligado de fabrica, 5 s como valor inicial).
//   - Em qualquer caso, no fim do fluxo.
//
// O QUE MOSTRA e diferente do web, e de proposito:
//   - SERIE -> o PROXIMO EPISODIO, com contagem para tocar sozinho. E o que
//     mais vale numa serie, e temos o dado: a lista de episodios agora e unica
//     e cobre todas as temporadas.
//   - FILME -> os RELACIONADOS que o extras.c ja busca do Trakt ao abrir o
//     titulo. Sem trailer: nao ha reprodutor de YouTube neste port, e o web usa
//     um proxy local que nos nao temos.
#ifndef NV_POSPLAY_H
#define NV_POSPLAY_H
#include <SDL2/SDL.h>

// Chamada por quadro pelo player, com a posicao e a duracao correntes.
// `janelaSerie` diz se a serie ja esta na janela de "proximo episodio" — os
// creditos rolando ou os dois minutos finais. Quem sabe isso e o player, que le
// os marcos de introducao; o painel so decide o que mostrar.
void posplay_atualizar(float dt, Uint32 agora, double posSeg, double durSeg,
                       int ehSerie, int idxCatalogo, int janelaSerie);
int  posplay_visivel(void);
int  posplay_aguarda_escolha(double eofSeg);
int  posplay_sobre_video(void);   // 1 = overlay sobre video cheio (P5b e M9; zero recuo HW)
// P5b sob P5c Avaliacao (F11-27/28): escurece o cartao a 55% e pausa a contagem.
void posplay_pausar_por_avaliacao(int ativo);
int  posplay_pausado_por_avaliacao(void);
void posplay_definir_escurecer(float fator);
// 1 = Play/Pause/Espaco deve seguir sempre ao player (nunca consumido por posplay).
int  posplay_quer_play_pause(void);
void posplay_suspender(Uint32 agora, int pausa);
// A regra do FILME sozinha, sem estado: 1 quando os relacionados devem subir.
// `creditosSeg` e o marcador (0 = nenhum). Nunca antes da metade da duracao;
// marcador fora do ultimo quarto e recusado (#115). posplay_atualizar soma a
// ela a exigencia de a duracao estar estavel.
int  posplay_regra_filme(double posSeg, double durSeg, double creditosSeg);

// Abre os relacionados a pedido (o botao do player), sem esperar o fim do
// filme. Devolve 0 quando nao ha relacionado nenhum para mostrar. Necessario
// porque a dispensa gruda: sem esta porta, um Voltar apagaria os relacionados
// daquele filme para sempre.
int  posplay_abrir_relacionados(int idxCatalogo);
// 0 nao consumiu; 1 consumiu; 2 consumiu E o player deve mostrar os controles
// (e o BAIXO: tira o painel do caminho e devolve a barra de tempo).
// Na TV, em serie individual, focar Ficar nos creditos suspende o avanco
// automatico. Voltar ao botao Proximo retoma o saldo com pelo menos 2 s.
// OK em Ficar e Voltar dispensam a oferta pelo resto da janela de creditos.
int  posplay_evento(const SDL_Event *e);
// `baseY` e a linha ACIMA da qual o painel cabe inteiro — o topo do que o
// player ja desenha. Ancorar pela base, e nao por um y fixo, e o que impede o
// painel de cair em cima da barra de tempo.
// 1 quando o still do proximo episodio deve sair desfocado (#177).
int  posplay_desfocar_thumb(int idxCatalogo, int temporada, int episodio);
void posplay_desenhar(Uint32 agora, float baseY);
// O topo do que o painel ocupa (baseY quando ele nao esta no ar).
float posplay_topo(float baseY);
// Teste do ponteiro (#99): o cartaz em foco (filme).
int  posplay_teste_foco(void);
// Fecha e zera. Chamado quando o player abre outra coisa.
void posplay_fechar(void);
// Sai da tela sem animar e sem contar, conservando a dispensa deste titulo.
void posplay_recolher(void);
int  posplay_na_tela(void);   // visivel ou ainda saindo
// Recuo manual: cancela contagem e pedido automatico, mantendo o OK manual.
// A contagem volta a valer ao sair da janela final ou abrir outro titulo.
void posplay_recuar(void);
// Inicio de busca explicita: revoga Next pendente e suspende novo preparo
// ate a confirmacao pelo player. Nao marca recuo nem altera o OK manual.
void posplay_busca_usuario(void);
// Troca explicita pela barra: descarta contagem/pedido antigo, conservando o
// worker independente. O roteador adota Next do mesmo alvo ou cancela outro.
void posplay_troca_manual(void);
// Seek automatico em voo: suspende so a contagem/pedido automatico. OK segue
// disponivel; o player libera quando o video progride ou termina de verdade.
void posplay_aguardar_busca(int aguardar);
// O titulo do cartao, ja conferido pelo id (-1 = nenhum). Para teste (#190).
int  posplay_indice(void);

// Pedidos para o roteador, consumidos uma vez:
// proximo episodio (temporada/episodio) ou titulo relacionado (indice).
int  posplay_pediu_episodio(int *temporada, int *episodio);
int  posplay_pediu_titulo(void);
// Contagem desde a abertura do cartao (#470). Instante de disparo, 0 = sem contagem.
Uint32 posplay_contagem(Uint32 agora, Uint32 fecharEm, double restaReal, int autoplay, int contagemSeg);
#ifdef NV_SHOT_HOOKS
void posplay_shot(int idxCatalogo, int ehSerie, int t, int e, Uint32 fecha);
#endif

#endif
