// PAINEL "SALVOS": a camada que desliza da direita na tecla AZUL.
//
// Ele SUBSTITUI o painel "Sua atividade" que perfil.c desenhava no mesmo lugar
// (perfil_abrir_lateral / perfil_lateral, removidos). A troca foi pedida assim:
// o atalho mais rapido do controle passa a responder "o que eu guardei para
// ver?" em vez de "quantos minutos assisti este mes?" — a primeira e uma
// pergunta que leva a uma acao, a segunda e um relatorio, e relatorio tem tela
// propria (MENU_PERFIL, agora abrindo TELA_PERFIL direto).
//
// Ele nao e uma tela: e uma camada por cima do conteudo, e enquanto esta
// visivel toma o D-pad. Mesma disciplina de menu.h — sem encerrar (usa os
// caches de text.c/tex_cache.c) e sem quer_sair (fechar o painel nunca fecha o
// app).
#ifndef NV_SALVOSPAINEL_H
#define NV_SALVOSPAINEL_H
#include <SDL2/SDL.h>
#include <stddef.h>
#include "gfx.h"
#include "senseacao.h"

void spainel_abrir(void);
#ifdef NV_DESKTOP_UI
void spainel_desktop_preview_categoria(void);
#endif
void spainel_fechar(void);
int spainel_pediu_simkl(void);
void spainel_recolher_sense(void);
float spainel_revelar_sense(void);
void spainel_retomar_sense(void);
// O PEDIDO DA DOCK NA PILULA DO RELOGIO: enquanto o Sense pensa, a Dock encolhe para
// ela; a resposta cresce de la. `estado`: 0 nada, 1 pensando, 2 pronta, 3 erro (o texto
// da pilula em `txt`). `abrir`: 1 quando havia um pedido. `passo`: por quadro; `pode` =
// a tela de baixo esta livre. `evento`: 1 quando a pilula ficou com a tecla. `largar`:
// outro dono pediu ao motor.
int  spainel_ilha_estado(char *txt, size_t tam);
float spainel_ilha_revelar(void);   // 0..1: quanto da pilula ja aparece sobre a Dock que encolhe
int  spainel_ilha_abrir(void);
void spainel_ilha_passo(int pode);
int  spainel_ilha_evento(const SDL_Event *e);
void spainel_ilha_largar(void);
// Restore the same tab, row and scroll after closing a title opened here.
void spainel_voltar_titulo(void);
// NASCER DA ILHA (ilha.h, com o relogio na tela): o painel abre crescendo do
// retangulo (x, y, w, h) — a pilula, ou o modal dela — ate a forma dele, em vez
// de deslizar da borda. `spainel_recolher_para` e chamado por quadro com o
// retangulo atual da pilula (ok = 0 quando ela nao esta na tela): e para la
// que ele encolhe ao fechar. Sem ilha, o painel e o de sempre.
void spainel_abrir_de(float x, float y, float w, float h);
void spainel_recolher_para(int ok, float x, float y, float w, float h);
// 1 enquanto o painel visivel nasceu da ilha (a pilula fica coberta por ele).
int  spainel_da_ilha(void);
// 1 enquanto a camada e dona do D-pad. Cai para 0 no instante da escolha, com a
// animacao de saida ainda rodando — e esse o sinal para o conteudo voltar a
// responder as teclas, senao o D-pad fica morto durante o recolhimento (a mesma
// regra de menu_aberto).
int  spainel_aberto(void);
// 1 enquanto ainda ha pixel para desenhar, incluindo a saida.
int  spainel_visivel(void);

// O roteador observa OK, soltura e perda de foco antes de trocar de tela.
// Consome só o OK retido que alcança ou deixa a pergunta de privacidade.
int spainel_gesto(const SDL_Event *e);
void spainel_evento(const SDL_Event *e);
void spainel_atualizar(float dt, Uint32 agora);
void spainel_desenhar(Uint32 agora);

// O que fica ATRAS do painel. Chame no lugar de desenhar o fundo direto:
// com o painel inteiro na tela e `podeParar`, `fundo` e pintado uma vez num
// FBO com o veu por cima e os quadros seguintes so copiam; `rev` diferente da
// ultima refaz a copia. Fora disso, `fundo` e desenhado direto. Ver a nota
// em salvospainel.c.
// Tecla, ponteiro ou toque com o painel ja fechando: a Home volta a ser desenhada viva.
void spainel_entrada_fora(void);
void spainel_fundo(int podeParar, unsigned rev, void (*fundo)(void *), void *ctx);
// Quantas vezes a lista foi montada desde o arranque (tests/salvospainel.sh).
int  spainel_n_reconstrucoes(void);
// Para os testes de captura: o tipo da linha em foco na aba Amigos ("pedido",
// "encontrar", "adicionar", "previa", "alcance", "trakt", "simkl",
// "letterboxd", "aparecer", "amigo", "rec", "sug", "" fora da lista).
const char *spainel_foco_social(void);
// Quantas vezes o fundo parado foi pintado no FBO.
int  spainel_n_fundos(void);
int  spainel_n_pisos(void);           // copias do fundo assentado (testes)
int  spainel_no_piso(void);           // 1 = o ultimo quadro saiu da copia (testes)
void spainel_piso_teste(int ligado);  // 0 = pinta as camadas a cada quadro (testes)
int  spainel_na_folha(void);          // 1 = o painel deste quadro foi a folha pronta (testes)
int  spainel_n_folhas(void);          // folhas prontas preparadas em quadro estavel (testes)
int  spainel_folha_valida(void);      // 1 = a folha atual pode ser reutilizada (testes)
void spainel_folha_teste(int ligada); // 0 = a abertura desenha o painel vivo (testes)
// Quantas linhas da aba Salvos estao em "Continuar" (com progresso). Testes.
int  spainel_n_continuar(void);

// IMDb do titulo que o dono escolheu, ou NULL. Consumido uma vez. Quem resolve
// o id no catalogo e abre o detalhe e o roteador (app.c) — o painel nao conhece
// nem detail.c nem a descoberta, exatamente como perfil.c nao conhecia.
const char *spainel_pediu_abrir(void);
int spainel_pediu_retomar(int *t, int *e);
// OK na linha de um amigo (aba Amigos): o id da pessoa, uma vez, para app.c
// abrir o perfil (amigoperfil.h). O painel ja fechou.
int spainel_pediu_perfil(char *id, size_t tam);
// 1 (uma vez) quando a pessoa pediu "Assistir junto" na linha de um amigo que assiste
// agora: o id dele. app.c abre a folha do Assistir juntos com o titulo que ele esta vendo.
int spainel_pediu_juntos(char *id, size_t tam);
// Reencontra o contato por id após uma mudança de ordem na lista de amigos.
void spainel_voltar_amigo(const char *id);
// 1 uma vez quando a pessoa pediu a tela Agenda completa pela aba Agenda.
int spainel_pediu_agenda(void);
// 1 (uma vez) quando o vazio de Salvos pediu "Abrir o Explorar" (D4-05).
int spainel_pediu_explorar(void);
// 1 (uma vez) quando "Salvar" foi pedido na sugestao do Sense: o indice no catalogo. A Dock
// continua aberta.
int spainel_pediu_salvar(int *idx);
// 1 uma vez quando a pessoa pediu "Escolher em grupo" pela aba Amigos.
int spainel_pediu_grupo(void);
// Juntos consulta as duas permissões antes de montar Grupo. Retorna 1 se
// decididas, 0 se abriu a pergunta e -1 quando não há conta social válida.
int spainel_consentir_grupo(void);
// Consome uma vez o resultado da pergunta. 1 abre Grupo, -1 volta ao código,
// 0 indica que ainda não há resposta.
int spainel_resposta_grupo(void);
// Mudança de sessão ou de tela invalida também o retorno ao código anterior.
void spainel_cancelar_consentimento_grupo(void);
// Voltar do grupo recupera a ação por tipo, mesmo se a lista mudou.
void spainel_voltar_grupo(void);
// A folha Amigos da TV deixa a Ilha livre no canto direito.
int spainel_mostra_relogio(void);

enum {
  SP_SENSE_NADA = 0,
  SP_SENSE_PEDIR,
  SP_SENSE_PERGUNTAS,
  SP_SENSE_VER_MAIS,
  SP_SENSE_COMPARAR,
  SP_SENSE_DIAGNOSTICAR,
  SP_SENSE_GOSTO,
  SP_SENSE_AVALIAR_TV,
  SP_SENSE_ESCOLHA5,
  SP_SENSE_SOFA,
  SP_SENSE_FAMILIA,
  SP_SENSE_FRASE,     // D8-07: frase digitada no campo (spainel_sense_frase)
  SP_SENSE_RESPOSTA   // a resposta pronta so cabe no overlay (comparar, sofa, lista...)
};
void spainel_abrir_sense(void);
int  spainel_pediu_sense(int *arg);
// A peca do Sense pediu algo que so o app faz (PecaAcao de sensepeca.h). `r` vale ate a proxima pergunta.
int  spainel_pediu_peca(PecaItem *item, const PecaResposta **r);
// D8-07/08: a frase digitada no campo da aba Sense (fica ao voltar do painel).
const char *spainel_sense_frase(void);
// O1-02 a O1-07: a resposta do pedido feito por voz volta para dentro da Dock.
// 1 = a Dock mostra (chame spainel_retomar_sense); 0 = fica no overlay.
int  spainel_sense_assumir(const char *frase);
// I1-08: a volta das 3 perguntas com o resultado delas (senseui_guiada_resultado);
// NULL = saiu antes do fim, a Dock fica como estava.
void spainel_sense_voltou_perguntas(const SenseResposta *r);
void spainel_sense_desfazer_saude(void);
int  spainel_sense_desfazer_saude_alvo(const char *chave, int hdr);
int  spainel_sense_comparar_indices(int *catIndices, int max);

// Para os testes: abre direto numa aba (0 Salvos, 1 Atividade, 2 Amigos,
// 3 Avisos, 4 Agenda, 5 Sense), com o foco na primeira linha da lista.
void spainel_ir_aba(int aba);
// Testes: a aba aberta e o indice do foco (< 0: abas ou barra).
int spainel_aba_atual(void);
int spainel_foco_indice(void);
// Abre (se preciso) na aba Atividade e poe o foco no primeiro evento de amigo
// do titulo `imdb` (a lista rola ate ele). Sem evento desse titulo, so a aba.
void spainel_abrir_titulo(const char *imdb);

// THE SAVED SIDEBAR SHELL for other layers (Watch Together on CH+): same veil,
// island, kicker, title, sections and focus rows. `e` is the layer entrance
// (0..1; it slides in from the right like Saved). `corpo` draws inside `area`,
// the text column; sections and rows take the same area.
typedef void (*SpLateralCorpo)(GfxRect area, float a, void *u);
void  spainel_lateral(float e, const char *kick, const char *titulo, SpLateralCorpo corpo, void *u);
float spainel_lateral_secao(GfxRect area, float y, const char *rotulo, float a, int primeira);   // its height
void  spainel_lateral_linha(GfxRect area, float y, float h, float f, float a);                   // row focus surface

#endif
