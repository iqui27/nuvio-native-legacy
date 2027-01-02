// MENU DE CONTEXTO do cartaz, aberto SEGURANDO OK sobre um card da home.
//
// Nasceu do `posterHoldMenu` do app web (getPosterHoldMenuOptions, bundle
// 1.0.4): "Salvar/Remover dos Salvos" e, so em filme e serie, "Marcar como
// assistido/nao assistido". "Ver detalhes" SAIU (dono, 06/10/2026): o toque no
// cartaz ja abre o titulo, e no lugar dele o menu ganhou a EXTENSAO de
// informacoes ao lado (ctxinfo.h) — notas, sinopse, onde parou, amigos.
//
// Existe porque as duas acoes de biblioteca so tinham caminho DENTRO da tela de
// titulo: para marcar um filme como visto era preciso abrir o detalhe, esperar
// a rede e descer ate o botao. Segurando o OK sobre o cartaz sao dois toques.
#ifndef NV_CTXMENU_H
#define NV_CTXMENU_H
#include <SDL2/SDL.h>
#include "catalogo.h"
#include "listas.h"
#include "gfx.h"

// `indice` e a posicao no catalogo global.
// A integracao da pressao longa fica em home.c: ele mede NV_HOLD_MS no KEYUP e
// chama ctx_abrir somente quando o limiar foi atingido. Este modulo nao mede a
// tecla nem abre no KEYDOWN; assim o toque curto continua abrindo o detalhe e
// o modal recebe apenas o foco D-pad depois de estar visivel.
void ctx_abrir(int indice);
#ifdef NV_DESKTOP_UI
void ctx_desktop_ancorar(float x, float y);
#if defined(__APPLE__)
void ctx_desktop_menu(void);
void ctx_desktop_preview_confirmar(int indice);
#endif
int ctx_desktop_pedido(int *action); // 0 title, 1 play, 2 trailer; returns catalog index
#endif
// Fecha a UI e descarta copias/pedidos do perfil anterior. Escritas ja
// despachadas continuam nos seus proprios workers, com o dono original.
void ctx_abrir_sessao(void);
int  ctx_aberto(void);
void ctx_evento(const SDL_Event *e);
void ctx_atualizar(float dt, Uint32 agora);
void ctx_desenhar(Uint32 agora);
// O CARTAO DE INFORMACOES no ultimo quadro desenhado (o cartaz crescido, ou a
// ilha de informacoes quando nao ha cartaz): 1 e as caixas (tela virtual) do
// cartao e do menu, e o lado. Com cartaz, lado +1 = o menu a DIREITA do cartao,
// -1 = a esquerda (o mesmo vale sem cartaz: lado e onde fica o MENU). 0 = nao foi
// desenhado. Para os testes de layout.
int  ctx_info_caixa(GfxRect *info, GfxRect *menu, int *lado);
// O titulo do menu aberto (NULL no menu de lista/estilo ou fechado).
const CatItem *ctx_titulo(void);

// O MESMO MENU, aberto pelo painel de Salvos (salvospainel.c). A pressao longa
// la tambem e medida por quem conhece a linha, com o mesmo NV_HOLD_MS, e o
// painel chama isto no limiar. `titulo` e COPIADO: a linha do painel pode nao
// ter indice no catalogo (veio so da lista local). Opcoes: "Remover dos
// Salvos" (o mesmo OP_LISTA do cartaz: lista local + Trakt ou Simkl +
// espelho), "Mover para categoria" e, quando da, "Marcar como assistido". O
// toque na linha abre o titulo, como antes.
void ctx_abrir_salvo(const CatItem *titulo);
// O menu nasce esperando soltar o OK que o abriu. Quem abre sem OK na mao (a
// tecla Menu, ou o OK longo medido na soltura) avisa aqui; sem isto o primeiro
// OK dentro do menu nao faria nada.
void ctx_ok_solto(void);
// O MESMO MENU NAS ABAS ATIVIDADE E AMIGOS do painel (modo social). Com IMDb
// sao as acoes do titulo do modo painel (sem "Mover para categoria") e, por
// ultimo, as `extras` da linha; sem IMDb (a linha de um amigo: `titulo` e o
// nome, `meta` a linha de apoio, `poster` a foto) sao SO as extras. A extra
// escolhida sai uma vez em ctx_pediu_extra() (o indice em `extras`); quem
// abriu faz o resto. `confirmar` = passa antes pela pagina de confirmacao
// (pergunta com %s = titulo/nome, texto, kicker; o botao e o proprio rotulo).
// Rotulos sao chaves de i18n; os ponteiros tem de viver ate o menu fechar.
#define CTX_EXTRAS_MAX 3
typedef struct {
  const char *rot, *icone;
  int confirmar;
  const char *kicker, *pergunta, *texto;
  // 1 = esta extra TOMA O LUGAR de "Marcar como assistido" e tambem o faz (so
  // marca, nunca desmarca; ja marcado no historico so passa adiante). A extra
  // so sai em ctx_pediu_extra() depois que o historico confirma — falhou: o menu
  // fica com o erro e o mesmo OK tenta de novo. Sem historico possivel
  // (serie fora do catalogo, sem IMDb) ela e so a propria extra.
  int juntaAssistido;
} CtxExtra;
void ctx_abrir_social(const CatItem *titulo, const CtxExtra *extras, int n);
// A linha da Dock dona do menu social (Atividade/Amigos/Avisos): o menu nasce
// abaixo dela. Rect vazio (w 0) volta ao menu de sempre.
void ctx_painel_ancora(GfxRect r);
// A legenda do menu (a frase da linha; "" = o titulo do item) e emLinha 1 = as
// acoes lado a lado dentro da lista (Avisos, D5-08): ctx_painel_t e a mola 0..1
// com que o hospedeiro abre o vao de 122 (0 fora desse modo).
void  ctx_painel_titulo(const char *titulo, int emLinha);
float ctx_painel_t(void);
int  ctx_pediu_extra(void);
// A LINHA EXPANDIDA DO PAINEL DE SALVOS (dono, 06/10): o menu da lista de Salvos
// nao flutua — a linha em foco se abre DENTRO do painel (acordeao). ctx_inline_t
// e a mola 0..1 (0 = nao e o modo inline); ctx_inline_altura a altura da linha
// aberta (largura w); ctx_inline_desenhar desenha, dentro da linha em (x, y), o
// logo sobre a faixa de arte (de altura faixaH, que e de quem chama) e embaixo
// a meta, notas, sinopse e as pilulas de acao, tudo com o alfa `a`.
// ctx_inline_pedir(1) ANTES de ctx_abrir_salvo liga o modo (so a lista em linhas).
void  ctx_inline_pedir(int on);
// 1 (uma vez) quando o "Abrir" das acoes em linha da Dock foi escolhido.
int   ctx_pediu_abrir_painel(void);
float ctx_inline_t(void);
float ctx_estilo_t(void);   // 0..1: abertura da pagina de estilos
float ctx_inline_altura(float w, float faixaH);
void  ctx_inline_desenhar(float x, float y, float w, float faixaH, float a);
#ifdef NV_TOUCH_UI
int ctx_inline_painel_ativo(void);
// Relative focused action rectangle; returns its index + 1, or zero.
int ctx_inline_foco_rect(float w, float faixaH, GfxRect *r);
// Caller supplies the current drawing layer's visible list bounds.
void ctx_inline_recorte(GfxRect r);
#endif
// 1 enquanto o menu aberto e o do painel: app.c o desenha POR CIMA do painel e
// entrega a ele as teclas que chegariam ao painel.
int  ctx_do_painel(void);
// IMDb do "Mover para categoria" pedido no modo painel, ou NULL. Consumido uma
// vez; o painel de Salvos abre a escolha de categoria dele.
const char *ctx_pediu_categoria(void);
// ESTILO DA FILEIRA. A home diz de qual fileira e o cartao ANTES de ctx_abrir;
// com uma chave que aceita forma (fil_estilos), o menu ganha "Estilo da
// fileira". NULL/"" = sem a opcao (destaque, Continuar assistindo).
void ctx_fileira(const char *chave, const char *titulo);
// O proximo ctx_abrir e o do cartao "Retomar agora": ganha "Dispensar" (solta o
// titulo da faixa, home_retomar_dispensar). Consumido por ctx_abrir; a home
// passa 0 nos outros cartoes.
void ctx_dispensar_retomar(int on);
// Menu SO da fileira, para o cartao que nao e titulo (pasta de colecao, pilha
// fechada do ranking): abre direto no menu de estilo, ao lado da fileira (a
// propria fileira e a previa). Nao abre nada se a chave nao aceita forma.
void ctx_abrir_fileira(const char *chave, const char *titulo);
// MENU DA FILEIRA da Home 2.1 (segurar OK numa colecao ou numa fileira fixada):
// fixar/tirar a colecao da Home (`pastaId` vazio = nao e colecao), mover,
// ocultar, "vistos ocultos" (`comVistos`) e o estilo. Tudo pela `chave`.
void ctx_abrir_filmenu(const char *chave, const char *titulo, const char *pastaId, int comVistos);
// 1 UMA vez quando o menu mudou fixacao/ordem/visibilidade: a Home se refaz.
int  ctx_fil_alterou(void);
// O retangulo (tela virtual) do menu de estilo aberto; 0 com ele fechado.
int ctx_estilo_rect(GfxRect *out);
// O MESMO MENU, aberto pela BIBLIOTECA (biblioteca.c) segurando OK num cartaz.
// `r` e a caixa do cartaz na tela virtual (1920x1080) e `arte` o poster dele: o
// menu nasce ao lado e o poster volta por cima do veu, como na home. Sem arte
// nem caixa valida, o menu abre no meio, como ctx_abrir quando nao ha cartaz.
void ctx_abrir_cartaz(int indice, GfxRect r, const char *arte);
// Fluxo 06 (B6-01): menu de contexto do cartaz na Biblioteca — sempre solido
// ($glass-solid), veu 42%, ordem fixa com "Mais assim" focado e "Remover dos
// Salvos" por ultimo.
void ctx_abrir_cartaz_bib(int indice, GfxRect r, const char *arte);
// Fluxo 06 (B4-07): menu de contexto do titulo dentro de uma lista aberta —
// sempre solido ($glass-solid), veu 42%, kicker "Na lista · <listaNome>",
// foco inicial neutro em "Abrir". Com `podeEditar == 0` (lista de terceiros ou
// somente leitura), omite as acoes de escrita (mover, nota, remover).
enum {
  CTX_ITEM_LISTA_NADA = 0,
  CTX_ITEM_LISTA_ABRIR,
  CTX_ITEM_LISTA_MOVER,
  CTX_ITEM_LISTA_NOTA,
  CTX_ITEM_LISTA_REMOVER
};
void ctx_abrir_item_lista(const CatItem *item, const char *listaNome,
                          GfxRect cartaz, const char *arte, int podeEditar);
// Consome e devolve uma vez a acao escolhida em B4-07 (CTX_ITEM_LISTA_*).
int  ctx_pediu_item_lista_acao(void);
// So o seletor "Adicionar a uma lista" do titulo `indice` (a pagina das
// listas da pessoa, sem o menu do cartaz atras: Voltar fecha). Mesma condicao
// da linha do menu: Trakt vinculado, filme ou serie com IMDb.
int  ctx_listas_disponivel(int indice);
int  ctx_listas_disponivel_item(const CatItem *titulo);
// Abre com a COPIA do titulo que quem chama ja fez (nada por indice).
int  ctx_abrir_listas_item(const CatItem *titulo);
// O MENU DE UMA LISTA (Biblioteca > Listas, segurando OK num cartao): o resumo
// do que ha nela (nome, quantos titulos, a mistura de filmes e series, quem
// fez, as capas dos primeiros itens e a arte da pasta quando a fonte tem) e as
// acoes que existem de verdade: abrir, fixar na Biblioteca e levar para a Home.
// `l` e COPIADA. Comeca a baixar os itens (lst_abrir) para ter o que mostrar.
// A âncora vem em pixels da tela. Largura zero mantém o menu centralizado.
void ctx_abrir_lista(const LstLista *l, GfxRect ancora,
                    void (*desenharOrigem)(const LstLista *, float));
// 1 UMA vez quando a pessoa escolheu "Abrir lista"; quem abriu faz o resto.
int  ctx_pediu_lista(void);
// 1 UMA vez quando o menu fixou/desafixou ou ligou/desligou a Home, para a
// grade de listas se refazer (a aba Fixadas perde a lista que saiu).
int  ctx_lista_alterou(void);
// 1 UMA vez quando o menu da lista pediu Compartilhar ou Opcoes.
int  ctx_pediu_lista_compartilhar(void);
int  ctx_pediu_lista_opcoes(void);
// A ILHA DO MENU PARA QUEM NAO E CARTAZ (o menu de visto do episodio, o painel
// da temporada). Quem abre guarda o proprio estado — foco, molas, teclas — e
// entrega o que escrever; o desenho, as medidas e o material sao os deste
// arquivo, entao os menus nao tem como divergir.
// `rot` ja traduzido (ou chave de i18n); `icone` e um nome de gfx_icone.
typedef struct { const char *rot, *icone; } CtxLinha;
// Largura: a do menu do cartaz, ou a que o rotulo mais comprido pede (com teto).
// Medida sem rasterizar: serve para chamar uma vez, na abertura.
float ctx_menu_largura(const CtxLinha *l, int n);
float ctx_menu_altura(int n);
// O x da ilha de largura `w` AO LADO de `cartaz` (direita; sem lugar, esquerda).
float ctx_menu_ao_lado(GfxRect cartaz, float w);
// O veu de tela cheia do menu do cartaz.
void  ctx_menu_veu(float a);
// A ilha em `m` com o cabecalho (nome e, embaixo, `meta` com o alfa `metaA`) e
// as `n` linhas; `focoL[i]` e a mola de foco 0..1 de cada uma e `linhasA` o
// alfa delas (apagadas enquanto a confirmacao esta na tela). `focar` (pode ser
// NULL) vira o alvo de ponteiro de cada linha: focar(i, 0).
void  ctx_menu_desenhar(GfxRect m, const char *nome, const char *meta, float metaA,
                        const CtxLinha *l, int n, const float *focoL, float linhasA,
                        float a, void (*focar)(int, int), void (*ativar)(int, int));
// As duas pecas soltas, para a forma que nao e um menu retangular (o painel em
// que a aba da temporada se abre): a superficie da ilha e uma linha de opcao.
void  ctx_menu_ilha(GfxRect p, float raioPx, float a);
// `tinta` < 0: a linha da ilha (texto claro). 0..1: a linha sobre uma
// superficie cheia de cor, com texto, icone e foco nessa tinta.
void  ctx_menu_linha(GfxRect r, const char *rot, const char *icone, float f, float a,
                     float tinta);
float ctx_menu_passo(void);   // altura de uma linha + o vao
// Centro horizontal da barra "Segure OK para opções"; negativo = centro da tela.
void ctx_centro_dica(float cx);
// Titulos marcados para "Comparar com..." (ate 3 distintos).
int  ctx_comparar_contar(void);
void ctx_comparar_limpar(void);
// Marca `ci` (indice `catIdx` do catalogo); com dois ou mais, abre a comparacao.
void ctx_comparar_somar(int catIdx, const CatItem *ci);
// F06/F07: menu da fileira "Continuar assistindo" (folha 640 px P5 + P6).
void ctx_abrir_continuar(int indice);
int  ctx_cobre_ilha(void);
// Os menus da Biblioteca (titulo, titulo na lista, lista) escurecem a tela com
// o relogio junto, em vez de esconde-lo. ctx_veu: alfa desse veu neste quadro.
int  ctx_sob_relogio(void);
float ctx_veu(void);
int  ctx_pediu_reproduzir(int *indiceOut);
// "Adiar por 7 dias" feito: o titulo, uma vez.
typedef struct { int perfil; char imdb[64], tipo[16]; long long vistoMs; } CtxAdiado;
int  ctx_pediu_adiado(CtxAdiado *a);
// O tipo do titulo adiado por ultimo, se for este id; NULL = nao e.
const char *ctx_adiado_tipo(const char *imdb);
void ctx_f06_abrir_teste(const CatItem *item, const char *progresso, int armado);
int  ctx_f06_ativo(void);
int  ctx_f06_foco(void);
int  ctx_f06_p6_armado(void);
#endif
