// Tela de perfil e estatisticas de Trakt ou Simkl.
//
// O modulo e deliberadamente "burro" sobre rede: ele recebe um snapshot de
// dados pronto, guarda uma copia e desenha. Isso permite ao app buscar o
// historico em uma worker sem jamais bloquear o quadro de SDL/GLES da TV.
#ifndef NV_PERFIL_H
#define NV_PERFIL_H

#include <SDL2/SDL.h>
#include "perfildados.h"
#include <stddef.h>

typedef enum {
  PERFIL_ESTADO_CARREGANDO = 0,
  PERFIL_ESTADO_ATUALIZANDO,
  PERFIL_ESTADO_PRONTO,
  PERFIL_ESTADO_STALE,
  PERFIL_ESTADO_ERRO,
  PERFIL_ESTADO_SEM_ATIVIDADE,
  PERFIL_ESTADO_PRIVADO,
  PERFIL_ESTADO_DESCONECTADO,
  PERFIL_ESTADO_INDISPONIVEL
} PerfilEstado;

// Identificador opaco de uma obra selecionada. O roteador resolve o item no
// catalogo atual antes de abrir o detalhe, sem inventar metadados.
typedef struct {
  char id[64];
  char titulo[128];
} PerfilItemSelecionado;

int  perfil_iniciar(void);
void perfil_encerrar(void);

void perfil_abrir(void);
void perfil_abrir_aba(int aba);
// perfil_abrir_lateral / perfil_lateral / perfil_pediu_completo FORAM REMOVIDAS.
//
// Eram o painel "Sua atividade": um cartao de 776px na direita, com "Fechar",
// "Atualizar" e "Ver perfil completo", aberto pela tecla AZUL e pelo item
// "Perfil e Stats" do menu. Os dois caminhos agora vao direto ao que
// prometiam — a AZUL abre o painel de Salvos (salvospainel.h) e o item do menu
// abre esta tela inteira. Sem chamador, o modo lateral era codigo morto
// desenhando um terceiro estado que ninguem mais alcancava.
void perfil_fechar(void);
void perfil_suspender(void);
void perfil_retomar(void);
int  perfil_aberto(void);
int  perfil_quer_sair(void);       // consome o pedido de voltar
int  perfil_pediu_relogio(void);

// Enquanto carrega, a tela preserva a estrutura com esqueletos. Um snapshot
// NULL/sem atividade produz o estado vazio, nunca numeros inventados.
void perfil_definir_carregando(int carregando);
unsigned perfil_geracao_t9(void);
int  perfil_servico_atual(void);
void perfil_definir_dados(const PerfilDados *dados);
void perfil_definir_dados_geracao(const PerfilDados *dados, unsigned geracao);
void perfil_definir_dados_pedido(const PerfilDados *dados, int perfil, int servico,
                                 int ano, int mes, unsigned geracao);
// Preserva o ultimo snapshot ao falhar uma atualizacao. Sem snapshot, OK
// pede nova tentativa. O chamador faz a rede e consome a flag abaixo.
void perfil_definir_erro(const char *mensagem);
void perfil_definir_estado(PerfilEstado estado, const char *mensagem);
void perfil_definir_estado_geracao(PerfilEstado estado, const char *mensagem, unsigned geracao);
void perfil_definir_estado_pedido(PerfilEstado estado, const char *mensagem,
                                  int perfil, int servico, int ano, int mes, unsigned geracao);
PerfilEstado perfil_estado(void);
int  perfil_pediu_atualizar(void);
// Botao Conquistas do cabecalho (resumo): OK nele pede a tela de conquistas;
// quem a abre e o roteador. O segundo diz se o foco esta nele (testes).
int  perfil_pediu_conquistas(void);
int  perfil_foco_conquistas(void);

void perfil_evento(const SDL_Event *e);
void perfil_atualizar(float dt, Uint32 agora);
void perfil_desenhar(Uint32 agora);

// T-01 Porta -> Pagina (Fluxo 07): 500 ms cubic-bezier(.2,.8,.2,1). O morph corre
// em perfil_atualizar mesmo com o hub fechado; enquanto ele corre e a tela
// destino ja esta na frente (Diario), o roteador desenha a cena por aqui:
//   perfil_t01_ativo    1 durante a ida ou a volta
//   perfil_t01_visivel  1 enquanto ha superficie a desenhar (inclui p=1 estavel)
//   perfil_t01_desenhar hub recuando + superficie + conteudo da pagina em fade;
//                       `pagina(alfa)` desenha so o CONTEUDO (sem fundo/moldura)
//   perfil_t01_voltar   o roteador avisa ANTES de reabrir o hub: a volta e 1-B(s/500)
//   perfil_t01_descarta_ok  OK nos primeiros 300 ms da ida e descartado
int  perfil_t01_ativo(void);
int  perfil_t01_visivel(void);
void perfil_t01_desenhar(Uint32 agora, void (*pagina)(float alfa));
void perfil_t01_voltar(void);
int  perfil_t01_descarta_ok(void);
// Fila de 1: D-pad recebido nos primeiros 120 ms (antes do marco M). O roteador chama a cada
// quadro com destinoPronto = a pagina destino (Diario/Jornadas) ja na frente; devolve 1 uma vez.
int  perfil_t01_fila_tomar(int destinoPronto, SDL_Event *e);
// S-21: OK numa porta bloqueada (perfil infantil): devolve 3 (Travas) / 4 (Celulares) uma vez,
// para o roteador mostrar o aviso visivel em vez de fechar calado.
int  perfil_pediu_bloqueio(void);

// Retorna 1 uma vez apos OK num destaque. `saida`, se nao NULL, recebe copia
// estavel do item para o app abrir detalhes sem depender do storage interno.
int perfil_item_selecionado(PerfilDestaque *saida);

// Retorna 1 uma vez apos OK no seletor do duelo ("Voce e Fulano"): `id`
// recebe o pessoaId de socialvis para o app abrir o perfil do amigo.
int perfil_pediu_amigo(char *id, size_t tam);
// Retorna 1 uma vez apos OK no botao "Caca" do canto: o app abre a tela Caca.
int perfil_pediu_caca(void);
// Depois de perfil_abrir, na volta do perfil do amigo: reabre o duelo.
void perfil_voltar_ao_duelo(void);

// Retorna 1 uma vez apos OK em "Diario" dentro da folha "Mais do perfil".
int perfil_pediu_diario(void);
/* Só a porta Celulares do Hub, independente da conexão S-21. */
int perfil_celulares_abertos(void);
int perfil_travas_abertas(void);
// Retorna 1 uma vez apos OK em uma entrada de "Pegou no sono" ("Sobre voce").
int perfil_pediu_retomar_sono(char *id, size_t tam, int *t, int *e, int *seg, int *dur);
int perfil_pediu_login(void);
void perfil_focar_chave(const char *chave);
const char *perfil_foco_chave(void);
void perfil_mes_selecionado(int *ano, int *mes);
void perfil_definir_sync_epoch(long long epoch);

#ifdef NV_PERFIL_TEST
void perfil_teste_t01_avancar(float dt);
float perfil_teste_t01_progresso(float *conteudo);
unsigned perfil_teste_t01_capturas(void);
float perfil_teste_t9_esqueleto(void);
void perfil_teste_definir_agora_ms(Uint32 agoraMs, long long epochAgora);
void perfil_teste_estado_t9(PerfilEstado est, const char *msg, int carregando, Uint32 inicioCargaMs);
void perfil_teste_abrir_mapa(int abrir);
void perfil_teste_sobre_focar(int zonaSobre, int idxSonos, int idxDecada);
void perfil_teste_definir_aba(int aba);
#endif

#endif
