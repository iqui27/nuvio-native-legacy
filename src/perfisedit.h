// GERENCIAR PERFIS — o modal "Adicionar perfil" e "Gerenciar perfis" da tela
// de escolha de perfil (2.1).
//
// POR QUE UM MODAL E NAO UMA TELA: ele abre de dois lugares da MESMA tela
// (o cartao "+" no fim da fileira e os botoes de baixo) e Voltar devolve o
// foco exatamente a quem abriu — o perfil focado continua focado, o PIN nao
// perde o lugar. E o mesmo molde de pessoas.c e recenviar.c.
//
// O QUE ELE FAZ, e so isso (o dono: "o botao de gerenciar e adicionar"):
//   Adicionar: nome (teclado) + cor -> sync_push_profiles com a lista inteira.
//   Renomear:  teclado com o nome atual -> push.
//   Cor:       a paleta de 16 do app oficial -> push.
//   Remover:   confirmacao -> sync_delete_profile_data.
// O PIN continua sendo criado no app Nuvio (web/celular), que e onde a conta
// mora; aqui a TV so verifica (perfilsel.c).
//
// A REDE NUNCA NO FIO DO QUADRO: push e delete BLOQUEIAM (perfis.c), entao
// rodam num fio proprio — o mesmo molde do fio do PIN em perfilsel.c. Enquanto
// o fio vive, o modal mostra "Salvando..." e bloqueia a entrada. A falha
// informa que a alteração não foi salva e devolve o foco à lista com OK ou Back.
#ifndef NV_PERFISEDIT_H
#define NV_PERFISEDIT_H
#include <SDL2/SDL.h>
#include "text.h"

// Sem opções abre a lista do Fluxo07. Adicionar abre diretamente o formulário.
// Só o seletor de TV do Fluxo00 pede a lista vertical e o teclado de seis colunas.
enum { PERFISEDIT_ADICIONAR = 1, PERFISEDIT_FLUXO00 = 2 };
void perfisedit_abrir(int opcoes);
// Primeira abertura após a autorização. Nunca entra na grade nem oferece exclusão.
int perfisedit_abrir_ativo(void);
int  perfisedit_aberto(void);
int  perfisedit_em_studio(void);
// De quem é a luz atrás do modal: o índice do perfil em edição, ou um destes.
enum { PERFISEDIT_VEU_GERENCIAR = -1, PERFISEDIT_VEU_ADICIONAR = -2 };
int  perfisedit_veu(void);
void perfisedit_fechar(void);
void perfisedit_evento(const SDL_Event *e);
void perfisedit_atualizar(float dt, Uint32 agora);
void perfisedit_desenhar(Uint32 agora);
void perfisedit_desenhar_saida(Uint32 agora, float a);   // o painel fechado, enquanto o véu sai
// Com o mural de filmes atrás, o véu só escurece.
void perfisedit_sem_desfoque(int sem);
// Foco da lista, para os testes.
int  perfisedit_foco(void);

// O que a fila do seletor desenha diferente da grade. T11 parte destes valores
// para que nome, selos e foto não saltem em nenhum dos extremos da troca.
typedef struct {
  TxtEstilo estilo, estiloFoco;
  unsigned cor, corFoco;
  float limite;           // largura do nome na fila, sem descontar o selo
  float progresso;        // 0 = fila, 1 = grade
  float alfa, pin;        // opacidades do nome e do selo de PIN
} PerfisFila;

// T11 compartilha a única fileira de G-08 com o seletor durante a troca.
// x é a borda esquerda do primeiro disco sem ampliação; y, o centro da fileira.
typedef struct {
  float x, diametro, vao;
  float fileira, titulo, selos;
  int reduzida;
  float y;
  const PerfisFila *fila; // NULL: tudo no estilo da grade
} PerfisGrade;
int perfisedit_na_grade(void);
void perfisedit_suspender_ponteiro_grade(int suspender);
PerfisGrade perfisedit_grade(int n);
void perfisedit_desenhar_grade(const PerfisGrade *grade);

#ifdef AJUSTES_TESTE
void perfisedit_teste_adiar(int ligado);
void perfisedit_teste_resultado(int resultado);
int perfisedit_teste_camada(void);
#endif

#endif
