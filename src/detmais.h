// "MAIS OPCOES" DA PAGINA DO TITULO (dono, 06/10/2026: "muitos botoes na
// pagina de titulos. Vamos deixar o Trailer, Explorar e Trocar background em
// outro lugar, mas de facil acesso").
//
// A linha de acoes do detalhe chegava a DEZ pecas num filme (Reproduzir, +,
// olho, fontes, recomendar, trocar arte, trailer, explorar...). Agora ela
// guarda so o que se usa a cada visita — reproduzir/retomar, salvar, assistido,
// fontes (e o lembrete da serie) — e o resto mora num circular "..." no fim
// dela. O OK nele ABRE ESTA ILHA ancorada no proprio botao: o circular cresce
// ate virar o cartao (mesmo material e mesma linha do menu do cartaz, ctxmenu.c
// e plrui.h), com icone + nome em cada linha.
//
// POR QUE UM POPOVER E NAO "SEGURAR OK NO PLAY". O hold no primario ja e a
// folha de fontes, e um gesto escondido nao e descobrivel. O "..." esta a duas
// teclas (DIREITA ate ele, OK) e a terceira escolhe; o nome "Mais opcoes" sobe
// numa dica quando ele recebe foco, como o "Assistir trailer" fazia.
//
// Este modulo so sabe a lista, o foco, a animacao e o desenho. QUEM EXECUTA a
// acao e detail.c: detmais_evento devolve qual foi escolhida.
#ifndef NV_DETMAIS_H
#define NV_DETMAIS_H
#include <SDL2/SDL.h>
#include "gfx.h"

// Ordem FIXA das linhas = a da prancha YZKiZ (Fluxo 02, Lote 1), com as
// acoes Sense/Farol preservadas depois de "Mais assim": a prancha manda a
// ordem do miolo; as recomendacoes integradas continuam disponiveis sem
// remover o contrato novo do hero.
enum { DMAIS_FONTES = 0, DMAIS_LISTA, DMAIS_INICIO, DMAIS_REWATCH, DMAIS_REWATCH_FIM,
       DMAIS_VISTO, DMAIS_VISTO_SAI, DMAIS_SINOPSE, DMAIS_EXPLORAR, DMAIS_RECOMENDAR,
       DMAIS_ARTE, DMAIS_ESTILO,
       DMAIS_COMPARAR, DMAIS_MAIS_ASSIM, DMAIS_NAO_PARA_MIM,
       DMAIS_TRAILER, DMAIS_NOTA, DMAIS_LEMBRAR, DMAIS_JUNTOS, DMAIS_TRAVAR, DMAIS_TRILHA,
       DMAIS_RESENHA_CELULAR,
       DMAIS_PLEX, DMAIS_JELLYFIN, DMAIS_EMBY,   // aparecem logo depois de Fontes (detmais_abrir)
       DMAIS_N };

// Abre com as acoes que existem neste titulo (`disp[i]` != 0), foco na
// primeira. Sem nenhuma disponivel, nao abre.
void detmais_abrir(const int disp[DMAIS_N]);
void detmais_fechar(void);
// Perda de foco: o OK descido na ilha deixa de valer; ela fica aberta.
void detmais_soltar_ok(void);
// Fecha sem animar (a pagina abriu outro titulo).
void detmais_zerar(void);
int  detmais_aberto(void);      // tem o teclado
float detmais_visivel(void);    // 0..1, segue animando depois de fechar
int   detmais_cobre(void);          // a ilha ainda ocupa o lugar do circular "…"
int  detmais_n(void);
int  detmais_acao(int linha);   // DMAIS_* da linha, -1 fora
int  detmais_foco(void);

// Come TODO evento enquanto aberta. CIMA/BAIXO andam, VOLTAR/ESQUERDA fecham,
// OK (descer e soltar) fecha e devolve a acao escolhida. -1 = nada a fazer.
int  detmais_evento(const SDL_Event *e);

// Desenha ancorada no circular `ancora` (o retangulo dele na tela): abaixo
// quando cabe, senao acima. Registra os alvos do ponteiro (uma camada nova).
void detmais_desenhar(GfxRect ancora, float a);
// So o desenho, num ponto FIXO da animacao: `p` e a mola da superficie (k22,
// 0 = o circular, 1 = a ilha assentada) e `pc` a do conteudo (k26, entra
// depois da superficie). detmais_desenhar avanca as molas e chama esta; o
// harness do lote (tests/fluxo02_lote1_shot.c) chama direto para F77sU (50%)
// e YZKiZ (assentado).
void detmais_pintar(GfxRect ancora, float a, float p, float pc);
// CINEMA B (fluxo 02, CB-21/CB-22, M-12): a caixa de 520 nasce do "..." presa
// embaixo a esquerda e sobe ate o cabecalho (y 67); linhas de 28 com divisores
// entre os grupos, foco $accent-title que desliza, linhas em cascata. Quem
// desenha liga a cada quadro (detail: cbAtivo()).
void detmais_estilo_cb(int on);
// Rotulo ja traduzido da linha DMAIS_FONTES ("Sources for S2:E2"). Vazio volta
// a "Fontes". Quem abre a ilha (detail.c) define antes de detmais_abrir.
void detmais_definir_fontes(const char *rotulo);
// As molas da ilha: a superficie segue k22 e o conteudo k26 (spec YZKiZ).
#define DMAIS_MOLA_SUPERFICIE 22.0f
#define DMAIS_MOLA_CONTEUDO   26.0f

// Nome (chave i18n em portugues) e icone de cada acao.
const char *detmais_rotulo(int acao);
const char *detmais_icone(int acao);
// O servidor (0 Plex, 1 Jellyfin, 2 Emby) de DMAIS_PLEX..DMAIS_EMBY; -1 nas outras.
int detmais_servidor(int acao);

#ifdef NV_SHOT_HOOKS
// Capturas: para a mola da superficie em `p` (0..1) enquanto aberta; < 0 solta.
void detmais_shot_mola(float p);
#endif
// As molas um passo de `dt` segundos (detmais_desenhar chama a cada quadro).
void detmais_avancar(float dt);
// 1 com a superficie assentada: so entao ha linha focavel e Cima/Baixo/OK valem.
int  detmais_pronto(void);
// A escolha do menu NATIVO do macOS (NV_DESKTOP_UI): a acao da linha fica
// pendente para quem abriu (sem fade para esperar, sem Return sintetico) e a
// ilha fecha como no OK do teclado.
void detmais_escolha_nativa(int linha);
// A acao DMAIS_* escolhida no menu nativo, uma vez; -1 = nenhuma.
int  detmais_pediu_nativa(void);
// O que o ramo AppKit faz com a resposta de desktop_native_menu (DMAIS_* ou < 0).
void detmais_resposta_nativa(int acao);
// Retangulo final da ilha para a ancora (teste e desenho usam a mesma conta).
GfxRect detmais_caixa(GfxRect ancora);

#endif
