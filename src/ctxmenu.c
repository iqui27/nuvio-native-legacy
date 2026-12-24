#include "ctxmenu.h"
#include "sensefileira.h"
#include "desktop_native.h"
#include "perfisessao.h"
#include "catalogo.h"
#include "logotitulo.h"
#include "descoberta.h"
#include "syncprog.h"
#include "sync.h"
#include "tirarremoto.h"
#include "visto.h"
#include "trakt.h"
#include "cwordem.h"
#include "simkl.h"
#include "extras.h"
#include "gfx.h"
#include "text.h"
#include "tex_cache.h"
#include "layout.h"
#include "segurar.h"
#include "anim.h"
#include "fusao.h"
#include "movimento.h"
#include "movfoco.h"
#include "ajustes.h"
#include "progresso.h"
#include "salvos.h"
#include "ilhasalvar.h"
#include "ilhaacao.h"
#include "ilha.h"
#include "recomenda.h"
#include "listasescrita.h"
#include "posterprov.h"
#include "homefil.h"
#include "atividade.h"
#include "recenviar.h"
#include "travaui.h"
#include "perfis.h"
#include "botoes.h"
#include "badges.h"
#include "idioma.h"
#include "fileiras.h"
#include "colecoes.h"
#include "listas.h"
#include "home.h"
#include "modal21.h"
#include "modal21_topo.h"
// Preto e branco com o alfa da prancha: a cor vem do token, so o alfa e daqui.
#define COR_PRETO(al)  ((NV_C_BIBLIO_CONTACT & ~0xFFu) | (al))
#define COR_BRANCO(al) ((NV_C_SURFACE_ACTIVE & ~0xFFu) | (al))
#ifdef NV_DESKTOP_UI
static float desktopX,desktopY;
static int desktopIndex=-1,desktopAction;
void ctx_desktop_ancorar(float x,float y) { desktopX=x;desktopY=y; }
int ctx_desktop_pedido(int *action) { int i=desktopIndex;desktopIndex=-1;*action=desktopAction;return i; }
#endif
#include "ctxinfo.h"
#include "faroltexto.h"
#include "rewatch.h"
#include "rewatchui.h"
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ponteiro.h"
#include "rolagemtoque.h"
#include "telefoneui.h"
#define NV_ESCALA_TELA   // o arquivo inteiro mede pela tela virtual (escala.h)
#include "escala.h"
#include "tela21.h"

// Optional imports belong to consumers: public declarations keep producers strong.
extern int tirarremoto_capturar(TirarRemotoPedido *, const char *) NV_PERFIL_OPCIONAL;
extern void tirarremoto_executar_pedido(const TirarRemotoPedido *, const char *, int) NV_PERFIL_OPCIONAL;
extern int  farolsinal_recomendar(void) NV_PERFIL_OPCIONAL;
extern void farolsinal_mais_assim(const CatItem *ci) NV_PERFIL_OPCIONAL;
extern void farolsinal_recusar(const CatItem *ci) NV_PERFIL_OPCIONAL;
extern void farolsinal_desfazer_recusa(const CatItem *ci) NV_PERFIL_OPCIONAL;
extern int  farol_recusar_titulo(const char *imdb) NV_PERFIL_OPCIONAL;
extern int  farol_restaurar_titulo(const char *imdb) NV_PERFIL_OPCIONAL;
extern int  farolcompara_abrir_titulos(const int *catIndices, int n,
                                       const int32_t *pontos, int tempoMin) NV_PERFIL_OPCIONAL;
extern int  perfil_ajustes_travados(int idx) NV_PERFIL_OPCIONAL;
extern void diariofontes_marcar_manual(const char *id, const char *tipo,
                                       int temporada, int episodio,
                                       const char *titulo, int ano,
                                       const char *poster) NV_PERFIL_OPCIONAL;
extern int  diariofontes_ano(const char *meta) NV_PERFIL_OPCIONAL;

static void desfazerNaoEParaMim(const void *p) {
  const CatItem *item = p;
  if (!item || !item->imdb[0]) return;
  if (perfil_ajustes_travados && perfil_ajustes_travados(perfis_ativo())) return;
  if (farolsinal_desfazer_recusa) farolsinal_desfazer_recusa(item);
  if (farol_restaurar_titulo) farol_restaurar_titulo(item->imdb);
}

// Mantem o header publico de Trakt estavel: estas leituras sao o contrato
// interno entre a modal e as escritas assincronas do proprio port.
extern int trakt_operacao_estado(int tipo);
extern int trakt_assistido_tipo(const char *imdb, const char *tipo, int marcar);
extern int cat_historico_estado_item(int indice);
extern int cat_historico_estado_id(const char *imdb, const char *tipo);
extern void cat_historico_definir_id(const char *imdb, const char *tipo, int visto);

enum { CTX_OP_NENHUMA, CTX_OP_LISTA = 1, CTX_OP_HISTORICO = 2 };
enum { CTX_PENDENTE = 1, CTX_CONFIRMADA = 2, CTX_FALHA = 3 };

// O MENU DO CARTAZ E UMA ILHA AO LADO DO POSTER (dono, 02/10, mockup "ilha"
// tela 7): 420 de largura, raio 32, 14 de ar; cabecalho com o nome (24/700) e
// a linha "Serie · 2024 · ..." (16 a 50 %); linhas de 60 em pilula, 4 entre
// elas. Era um dialogo de 720 no meio da tela, com selos de estado e rodape de
// teclas — os dois sairam com o mockup: o rotulo de cada opcao ja diz o
// estado ("Remover dos Salvos", "Desmarcar como assistido"). O logo ficou.
#define CTX_W        420.0f
#define CTX_ILHA_PAD  14.0f
#define CTX_ILHA_RAIO 32.0f
#define CTX_CAB       75.0f     // 12 + nome + 4 + meta + 10
// O LOGO DO TITULO NO LUGAR DO NOME (pedido do dono, 01/10, reafirmado em
// 02/10 sobre o mockup): uma caixa de 300 x 52 reservada sempre que o titulo
// TEM logo (logotitulo_url), carregado ou nao — o cabecalho nao pula quando o
// arquivo chega. Sem logo nenhum, o nome em texto e o cabecalho curto.
#define CTX_LOGO_W   300.0f
#define CTX_LOGO_H    52.0f
#define CTX_CAB_LOGO (12.0f + CTX_LOGO_H + 6.0f + 19.0f + 10.0f)
// COM A EXTENSAO AO LADO (ctxinfo.h) o logo e a meta moram nela, e o menu fica
// so com uma linha de cabecalho: o nome, ou o estado da escrita em curso.
#define CTX_CAB_CURTO 44.0f
#define CTX_LINHA     60.0f
#define CTX_GAP        4.0f
#define CTX_AO_LADO   30.0f     // do poster a ilha
#define CTX_BORDA     48.0f     // margem minima da tela

// SALVO E UM FATO DO TITULO, NAO DO CARTAO. Segurar OK num cartao do
// "Trending" de um titulo que esta nos Salvos oferecia "Salvar", porque aquela
// copia do CatItem nao tem a marca — so a da watchlist tem. Pergunta a todas as
// fontes que sabem: a copia do cartao, a lista local, qualquer outra copia do
// catalogo (watchlist do Trakt) e o Plan to Watch do Simkl.
static int doPainel, doSocial;
static int soListas;   // ctx_abrir_listas: so o seletor de listas, sem o menu atras
// A COPIA do titulo do seletor, tirada na abertura: o catalogo pode ser
// republicado (o fio do Continuar assistindo, a descoberta) a qualquer momento,
// e um indice resolvido agora pode ser de outra obra no acesso seguinte. A
// operacao (lstesc_adicionar_titulo) recebe esta copia, com o IMDb e o tipo de
// quando a pessoa abriu — nada do seletor passa por indice.
static CatItem soListasCopia;
static int soListasProx;   // ctx_abrir_listas_item -> abrirComum
static int tituloSalvo(const CatItem *ci) {
  if (!ci) return 0;
  // Owner 21/10: a title opened from the Saved panel IS saved, so its card
  // offers "Remover" (never "Salvar"), whatever source the card copy knows.
  if (doPainel && !doSocial) return 1;
  int fonte = ajustes_fonte_biblioteca();
  if (ci->naLista && (ci->listaFontes & (1u << fonte))) return 1;
  if (!ci->imdb[0]) return 0;
  if (cat_imdb_na_lista_na_fonte(ci->imdb, fonte)) return 1;
  if (fonte == AJ_SALVOS_LOCAL) return salvos_tem(ci->imdb);
  if (fonte == AJ_SALVOS_SIMKL) return simkl_ativo() && simkl_na_plantowatch(ci->imdb);
  return 0;
}

static int       aberto, idx = -1, foco;
static int       f06Ativo, f06Indice = -1, f06Foco, reprodPedido = -1;
static CatItem   f06Item;
static char      f06Prog[128];
static Modal21P5 f06P5;
static Modal21P6 f06P6;
static void tirarContinuarAgora(int catIdx, const CatItem *ci, int tempOverride, int epOverride, const char *fraseIlha);

// MODO LISTA (Biblioteca > Listas): o menu e de uma LISTA, nao de um titulo.
// `cartazFixo`: o retangulo do cartaz veio de quem abriu (biblioteca.c) e nao
// deve ser refeito a cada quadro a partir do cartaz focado da HOME.
static int       doLista, cartazFixo, listaPedida, listaAlterou, listaCompartilhar, listaOpcoes;
static int       doBibCartaz, doItemLista, itemListaPodeEditar, itemListaAcao;
static CatItem   itemListaCopia;
static char      itemListaNome[128];
static int       listaVaziaAnt;
static void (*listaDesenharOrigem)(const LstLista *, float);
static LstLista  lista;
#define CTXL_CAPAS 6
// Tempos relativos a esta abertura. Zero significa que o conteúdo ainda não chegou.
static Uint32 listaAbertaEm, listaQuadro, listaMetaEm, listaCapasEm[CTXL_CAPAS];
static GfxRect listaAncora;
static int listaMostrouEsqueleto;
// MODO FILEIRA (segurar OK numa colecao ou fileira fixada da Home): corre sobre
// o modo lista (doLista=1 junto), que ja exclui titulo/estilo/painel. As
// opcoes agem pela CHAVE da fileira (homefil.h), nunca por indice.
static int       doFil, filAlterou, filVistos;
static int       filVoltaIdx = -1, filVoltaDisp;
static char      filPastaId[CF_ID_MAX];  // ID qualificado da fixacao
static float anim, animV;
static float animB;       // a mesma mola sem o corte em 1: e a CAIXA; `anim` (0..1) e o veu e o texto
static float ctxSeg;      // s desde a abertura (ou desde a troca do menu pela lista): a cascata das linhas
static float ctxMenuA = 1.0f;   // alfa extra do menu enquanto a pagina de estilos entra ou sai
static AnimBorda ctxPonta;      // a seta que bate na ponta: quem cede e o item em foco
static int   ctxPontaY;
// Abertura da pagina de estilos: a mola da folha sem repique; sai como tudo que some.
static float estPag, estPagV;
static int   doContinuar, doContinuarProx;   // menu do Continuar assistindo (M9 sJD27)
static float gradeListaT, gradeListaV;   // painel do estilo: lista aberta
static float gradeAnim[7], listaAnim[16];     // foco: seis celulas, "Mais estilos" e as linhas da lista
static float confT;                          // pagina 2 do menu da Home: a ilha vira a confirmacao (YBbhc)
static float confB, confV;                   // a mesma mola sem o corte em 1: a caixa
static int estSaindo;   // Voltar da pagina de estilos: o seletor some animado sobre o menu
static int   operacao, intencao, estadoOperacao;
static int   espelhoAplicado;
// Com operacao remota em curso o "Salvo em ..." espera o 2xx (R61Ml: durante
// o Saving nao ha aviso de concluido na ilha) — 1 = dispara na confirmacao.
static int   avisoAdiado;
// A ESCRITA EM ANDAMENTO E DO SIMKL, e nao do Trakt (issue #110): diz a
// ctx_atualizar qual estado consultar. Os numeros dos dois estados sao os
// mesmos (SMK_OP_* = CTX_*), entao o resto do jogo de estados nao muda.
static int   opSimkl;
// Frase no lugar de "Biblioteca atualizada" quando o destino e o Simkl e nao
// ha vinculo: a lista desta TV foi escrita, o Simkl nao — e a tela diz.
static const char *avisoOp;
static char  operacaoImdb[16];
static volatile int holdAtivo, holdCancelado, holdPronto;
// O OK QUE ABRIU O MODAL AINDA ESTA AFUNDADO.
//
// O menu do cartaz abre NO LIMIAR, com o dedo ainda no botao (home.c dispara
// em home_atualizar, nao no KEYUP) — e isso e de proposito: esperar a soltura
// faria a barra encher na tela sem nada acontecer. O preco e que a repeticao
// automatica do controle continua mandando KEYDOWN de OK, e o modal recem-
// aberto os tratava como escolha: "quando abre o modal e eu ainda estou
// segurando, ele ja clica sozinho".
//
// Enquanto esta marca vale, OK nao escolhe nada aqui. Ela cai no primeiro
// KEYUP de OK — ou seja, exige um toque NOVO, que e o que o dono espera.
static volatile int esperandoSoltura;
static Uint32 holdDesde;

// MODO PAINEL: o mesmo menu, aberto SEGURANDO OK numa linha do painel de
// Salvos (salvospainel.c, dono 25/09/2026: "segurar e remover, ou more
// infos").
//
// POR QUE UMA COPIA E NAO O INDICE. O painel mostra titulos que NAO estao no
// catalogo — a lista local se desenha do proprio arquivo, antes de a descoberta
// responder (ver salvospainel.c) — e para esses nao existe indice nenhum. A
// copia e o titulo; o catalogo, quando tem o mesmo IMDb, continua sendo quem
// responde (itemAtual), porque e ele que tem progresso, temporadas e a marca.
//
// O RESTO E O MESMO MENU: mesmo cartao, mesmas pilulas, mesma espera pelo 2xx
// do Trakt e o mesmo caminho de escrita de OP_LISTA (salvos_definir + Trakt ou
// Simkl + espelho). Um "Remover" proprio do painel seria a quinta porta
// escrevendo a mesma marca, e o defeito dos quatro "+" do app irmao (salvos.h)
// comecou exatamente assim.
static int     doPainel;
static CatItem copiaPainel;
// MODO SOCIAL (abas Atividade e Amigos do painel, dono 03/10: "falta o menu
// contextual na aba activity e friends"): o mesmo modo painel, sem "Mover para
// categoria" (isso e dos Salvos), mais as acoes da LINHA que o painel passa
// (CtxExtra: "Ja assisti", "Ver perfil"...). Sem IMDb (a linha do amigo) o
// menu tem SO as extras, com o nome no cabecalho.
static int      doSocial;
static CtxExtra extras[CTX_EXTRAS_MAX];
static int      nExtras, extraPedido = -1, confExtra = -1;
static int      pendExtra = -1;   // extra a soltar quando o historico confirmar
// Removeu pelo painel: o menu sai sozinho quando a remocao CONFIRMA — a linha
// ja nao existe mais atras dele, e o foco do painel foi para a seguinte.
static int     fecharAoConfirmar;
static float   dicaCx = -1.0f;   // centro da barra de "Segure OK"; <0 = tela
// O POSTER DE ONDE O MENU SAIU (home_item_focado): a ilha nasce ao lado dele e
// ele e redesenhado POR CIMA do veu, como no mockup — a pessoa ve de qual
// titulo sao as opcoes sem ler o nome. Sem poster (destaque, painel de
// Salvos), a ilha fica no meio.
static int     temCartaz;
static GfxRect cartazRect;
static char    cartazArte[NV_TEX_URL_MAX];
// A EXTENSAO DE INFORMACOES (ctxinfo.h): a mola dela (entra depois do menu), a
// altura suavizada (o resumo chega aos poucos) e a caixa do ultimo quadro.
static float   infoT, infoH;
static int     infoDesenhada, infoLadoUlt;
static GfxRect infoCaixa, menuCaixa;

static int teclaOk(SDL_Keycode k) {
  return k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE;
}

// A home e quem conhece o item focado, por isso ela continua decidindo qual
// indice entregar a ctx_abrir no KEYUP. Este observador fornece o feedback
// durante a retenção e arma a janela longa; setas/Voltar invalidam o gesto
// antes que a home possa transformá-lo em ação.
static int observarHold(void *u, SDL_Event *e) {
  (void)u;
  if (e->type == SDL_KEYDOWN) {
    SDL_Keycode k = e->key.keysym.sym;
    if (teclaOk(k) && !e->key.repeat) {
      holdAtivo = 1;
      holdCancelado = 0;
      holdPronto = 0;
      holdDesde = SDL_GetTicks();
    } else if (holdAtivo &&
               (k == SDLK_UP || k == SDLK_DOWN || k == SDLK_LEFT ||
                k == SDLK_RIGHT || k == SDLK_AC_BACK || k == SDLK_ESCAPE ||
                k == SDLK_BACKSPACE || e->key.keysym.scancode == NV_SCANCODE_BACK)) {
      holdCancelado = 1;
    }
  } else if (e->type == SDL_KEYUP && teclaOk(e->key.keysym.sym)) {
    if (holdAtivo && !holdCancelado && SDL_GetTicks() - holdDesde >= NV_HOLD_MS)
      holdPronto = 1;
    holdAtivo = 0;
    esperandoSoltura = 0;
  }
  return 0;
}

// QUATRO: detalhes, salvar, assistido (so em filme/serie) e tirar de
// Continuar assistindo (so em item com progresso).
//
// ERA TRES, E O QUARTO EXISTIA MESMO ASSIM. Em filme com progresso as quatro
// condicoes valem ao mesmo tempo e montar() escrevia em ops[3] — fora do
// vetor. O sintoma que chegou (issue #36) foi o mais brando dos possiveis:
// focoAnim so era animado ate CTX_MAX, entao a ultima linha do menu NUNCA
// acendia ("doesn't go white to show it is selected"). O desenho ia ate nOps e
// lia focoAnim[3], que ninguem escrevia.
//
// A opcao de Continuar assistindo entrou depois das outras tres, e o teto
// ficou onde estava. Por isso o append agora passa por juntar(), que confere o
// teto num lugar so: uma quinta opcao deixa de aparecer, em vez de corromper
// memoria.
// CINCO desde que "Recomendar a um amigo" entrou. O teto tem de subir JUNTO
// com a opcao nova: a quarta opcao existiu antes de CTX_MAX virar 4 e o
// sintoma foi escrita fora do vetor (issue #36). juntar() confere o teto num
// lugar so, entao uma sexta opcao deixa de aparecer em vez de corromper
// memoria — mas "deixa de aparecer" tambem e defeito, e por isso o numero sobe
// aqui e nao em silencio.
// SETE desde "Estilo da fileira": seis no cartaz (as cinco + a entrada do
// estilo) e, na pagina de estilos, ate cinco formas. O contrato conta as linhas
// de juntar(), e a pagina de estilos e a sexta e setima delas.
// SEIS desde o modal de estilo: as formas sairam de ops[]. O laco que as
// juntava contava UMA linha para o contrato e escrevia sete — e o teto de sete
// era exatamente o que deixava o Destaque 4:3 e a faixa com titulo de fora do
// menu. Agora elas moram em estLin[FIL_TIPO_N], do tamanho do enum.
// VINTE na TV tambem: as secoes DISCOVER/THIS ROW gastam ate quatro linhas de
// cromado alem das acoes. O teto tem de cobrir acoes + cromado, senao o proprio
// agrupamento expulsa "Row options" do menu.
#ifdef NV_DESKTOP_UI
#define CTX_MAX 22
#else
#define CTX_MAX 20
#endif
// tipo 0 = acao; 1 = divisor; 2 = cabecalho "DISCOVER"; 3 = "THIS ROW · <titulo>".
// Os itens de cromado entram em ops[] como os demais: altura, rolagem e o
// clique medem tudo no mesmo passo; a navegacao os pula e aplicar() os ignora.
typedef struct { const char *rot; int acao; } CtxOp;
static CtxOp ops[CTX_MAX];
static GfxRect ancoraPainel;     // a linha da Dock dona do menu (desenhaPainelVertical)
static char painelTit[200];
static int painelEmLinha;
static int painelVertical(void);
static MovFoco painelMov;   // as acoes do aviso, lado a lado
static int nOps;
static float focoAnim[CTX_MAX];
// O menu que a pagina de estilos cobre: sai em 80 ms por baixo dela, em vez de sumir
// com o veu num quadro so.
static CtxOp opsSai[CTX_MAX];
static int   nOpsSai, focoSai, filSai;   // filSai: era o menu da fileira (desenhaFil)
static float opsSaiA;
static float infoV, infoHV;   // velocidades da extensao e da altura dela
static int holdObservador;
enum { OP_LISTA = 1, OP_ASSISTIDO, OP_TIRAR_CONTINUAR, OP_RECOMENDAR, OP_DISPENSAR,
       OP_MAIS_ASSIM, OP_NAO_E_PARA_MIM, OP_COMPARAR_COM,
       OP_ESTILO, OP_CATEGORIA, OP_DETALHES, OP_L_ABRIR, OP_L_FIXAR, OP_L_HOME,
       OP_L_COMPARTILHAR, OP_L_OPCOES,
       OP_L_ITEM_ABRIR, OP_L_ITEM_MOVER, OP_L_ITEM_NOTA, OP_L_ITEM_REMOVER,
       OP_SENSE_REGENERAR, OP_SENSE_AUTO_DIARIO, OP_SENSE_REMOVER,
       OP_F_MENU, OP_F_FIXAR, OP_F_SUBIR, OP_F_DESCER, OP_F_OCULTAR, OP_F_VISTOS, OP_F_ORDEM,
       OP_ADD_LISTA, OP_REWATCH, OP_TRAVA, OP_DESKTOP_PLAY, OP_DESKTOP_TRAILER, OP_DESKTOP_COPY,
       OP_COMPARAR_LIMPAR = 40, OP_P_ABRIR = 41, OP_PICK_LISTA = 50,   // OP_PICK_LISTA + k = a k-esima lista da pessoa
       OP_EXTRA = 100 };   // OP_EXTRA + k = extras[k] (modo social)
#define CTX_CMP_MAX 3
static struct { char imdb[64]; } cmpSel[CTX_CMP_MAX];
static int nCmpSel, cmpPerfil = -1;
int ctx_comparar_contar(void) {
  int p = perfis_ativo();
  if (cmpPerfil != p) { nCmpSel = 0; memset(cmpSel, 0, sizeof cmpSel); cmpPerfil = p; }
  return nCmpSel;
}
void ctx_comparar_limpar(void) {
  nCmpSel = 0; memset(cmpSel, 0, sizeof cmpSel); cmpPerfil = -1;
}
// Uma selecao so para o app: a pagina do titulo (detail.c) e o menu do cartaz somam
// aqui, e a comparacao comecada numa tela continua na outra.
void ctx_comparar_somar(int catIdx, const CatItem *ci) {
  int idxs[CTX_CMP_MAX], ni = 0, i, j;
  if (!ci || !ci->imdb[0]) return;
  ctx_comparar_contar();   // troca de perfil zera
  for (i = 0; i < nCmpSel && strcmp(cmpSel[i].imdb, ci->imdb); i++) ;
  if (i == nCmpSel) {
    if (nCmpSel >= CTX_CMP_MAX) { nCmpSel = 0; memset(cmpSel, 0, sizeof cmpSel); }
    snprintf(cmpSel[nCmpSel].imdb, sizeof cmpSel[nCmpSel].imdb, "%s", ci->imdb);
    nCmpSel++;
  }
  for (i = 0; i < nCmpSel; i++) {
    int k = cat_indice_por_imdb(cmpSel[i].imdb);
    if (k < 0 && !strcmp(cmpSel[i].imdb, ci->imdb)) k = catIdx;
    for (j = 0; k >= 0 && j < ni && idxs[j] != k; j++) ;
    if (k >= 0 && j == ni) idxs[ni++] = k;
  }
  if (ni >= 2 && farolcompara_abrir_titulos) farolcompara_abrir_titulos(idxs, ni, NULL, 0);
  else {
    char msg[160];
    snprintf(msg, sizeof msg, i18n("%s (1/2) — escolha outro título"),
             ci->titulo[0] ? ci->titulo : i18n(FT_COMPARAR_COM));
    ilha_avisar("farol-compara", ILHA_INFO, "aj_scale", msg, 4000u, 0);
  }
}
// "Mover para categoria" pedido no modo painel: o IMDb do titulo, consumido
// uma vez pelo painel (ctx_pediu_categoria), que abre a escolha dele.
static char pedCategoriaImdb[24];
// "Ver detalhes" so no card de RETOMADA da home com "OK = tocar" (#350): ali o
// OK nao abre a pagina e nao havia outra porta. Nos demais cartoes o toque ja
// abre o titulo (dono, 06/10/2026).
static int detalhesOk, detalhesPend, deOutraTela, origemForaHome;

// --- ESTILO DA FILEIRA -------------------------------------------------------
//
// A home diz de que FILEIRA e o cartao (ctx_fileira) antes de abrir o menu, e
// o menu oferece a forma dela. Quem grava e fileiras.c, no mesmo campo da tela
// Ajustes > Fileiras da Home: as duas telas mostram sempre a mesma escolha.
//
// Duas paginas: 0 e o menu do titulo (com a entrada "Estilo da fileira"), 1 e
// a lista de formas. Um grupo de colecao nao tem titulo por tras — o cartao e
// uma pasta — e abre direto na pagina 1 (soFileira).
static char filChave[192], filTitulo[96];
static const char *senseAviso;
// "Dispensar" do cartao "Retomar agora": pedido pela home (pend) e valido para
// o menu aberto (op).
static int dispensarPend, dispensarOp;
static int  pagina, soFileira;
static float opsScroll, opsScrollV;
#define NV_MOLA_CTX_ALTURA 14.9f   // a altura da extensao, o mesmo passo de 22 % a 60 q/s
#define NV_MOLA_CTX_FECHA  16.0f   // a ilha sai mais depressa do que entra
// PAGINA 3: "ADICIONAR A UMA LISTA" (Trakt). As linhas sao as listas da pessoa
// (lst_minha), no mesmo ops[]; o rotulo e o titulo, que mora aqui porque ops[].rot
// so guarda o ponteiro. Sete linhas visiveis; cima/baixo rolam a janela.
#define CTX_PICK_MAX 7
static char pickRot[CTX_PICK_MAX][96];
static int  pickN, pickTotal, pickIni, pickCarregando;
// PAGINA 2: A CONFIRMACAO de "Tirar de Continuar assistindo" (dono, 02/10:
// modal de ilha do mockup "ilha" tela 7). Tirar apaga o ponto de retomada
// aqui e nas contas ligadas — nao se desfaz com um Voltar —, entao a acao so
// roda depois de um OK em "Tirar da fileira" (confFoco 0). O foco nasce na saida
// segura, "Cancelar" (1), a esquerda, como nas Perguntas do Fluxo 09 (d2iZiJ);
// Voltar e "Cancelar" devolvem ao menu, com o foco na mesma opcao.
static int   confFoco;
static float confAnim[2];// A PAGINA DE ESTILOS E UM MENU CONTEXTUAL pequeno ao lado da fileira (dono,
// 14/10/2026: "tem que ser um menu contextual, minimalista, ao lado"): nome da
// forma e um glifo, o foco numa pilula branca. As formas nao passam por ops[]:
// o vetor e do tamanho do enum, entao toda forma que fil_estilos devolve
// aparece.
//
// UMA LINHA POR FORMA (dono, 01/10): as que so diferem em tamanho — as tres
// paisagens, os tres 4:3 — dividem a linha, e o tamanho e um segmentado P M G
// DENTRO dela, que esquerda/direita trocam. Cima/baixo continuam sendo "outra
// forma". Sub-lista foi descartada: um segundo nivel com Voltar proprio no
// D-pad esconde os tamanhos atras de um OK; o segmentado aparece na linha em
// foco.
static FilEstiloLinha estLin[FIL_TIPO_N];
static int   nEstilos, estFoco, estTam[FIL_TIPO_N];
// A ultima FORMA tocada fica guardada fora do foco: indo ate a linha Ordem e
// voltando, o OK aplica a ultima forma escolhida, nao a que teve foco por ultimo.
static int   estSel;
enum { EST_CELULAS = 6, EST_TAMANHO = 6, EST_MAIS = 9 };
static const int gradeTipos[EST_CELULAS] = {
  FIL_TIPO_RICO, FIL_TIPO_CARTAZ, FIL_TIPO_COLECAO, FIL_TIPO_RANKING,
  FIL_TIPO_DESTAQUE, FIL_TIPO_REDONDA
};
static const char *const gradeRot[EST_CELULAS] = {
  "Rico", "Pôster", "Paisagem", "Top 10", "Destaque grande", "Pastas redondas"
};
static int gradeFoco, gradeTam, gradeTipo, gradeMais, gradeLista;
static float estAnim[FIL_TIPO_N];
// ORDEM DOS ITENS da fileira de COLECAO (2.0.5): a ultima linha do modal de
// estilo, embaixo das formas. Cima/baixo chegam nela, esquerda/direita trocam
// a ordem (Ordem da lista, Ano, Alfabética, Aleatória) e o OK grava tudo e
// sai. `ordemLinha` so acende para chave de colecao — a fileira de catalogo e
// a ordem do addon, e prometer outra seria botao que nao faz nada.
static int   ordemLinha, ordemSel;
static float ordemAnim;
// FUNDO DO PALCO da fileira (#659): linha extra do modal, depois da ordem.
// Esquerda/direita ciclam "Padrão" + os PALCO_*; cada passo vale na hora
// (a home ve o modo novo por fil_palco). So fileira que aceita forma tem a
// linha — catalogo, colecao, servidor; as fixas do app nao viram Palco.
static int   palcoLinha, palcoSel, palcoOrig;
static float palcoAnim;
// O MENU NAO TEM PREVIA PROPRIA (dono, 14/10): a fileira na Home e a previa.
// Cada passo grava a forma na hora (estAoVivo) e a Home remonta por baixo; o
// que valia ao abrir fica em estOrig*/estVivo para o Voltar devolver.
static int   estOrigTipo, estOrigOrdem, estVivo;
static int   estOrigTam;   // tamanho que valia ao abrir a grade (subtitle/previa)
// Onde a fileira esta, em pixels da tela virtual: o menu nasce ao lado dele.
static GfxRect estAncora;
static int     temAncora;

// --- RECOMENDAR: O FLUXO NAO MORA MAIS AQUI ---------------------------------
//
// "Para quem" e "o que dizer" foram DUAS PAGINAS DENTRO DESTE MODAL ate a tela
// de detalhe pedir o mesmo fluxo pelo botao circular. Duas copias das mesmas
// listas divergiriam na primeira mudanca — e a primeira mudanca ja estava
// pedida: o pareamento por codigo e o estado vazio honesto. As telas viraram
// recenviar.c, e este arquivo faz o que a tela de detalhe tambem faz: abre a
// modal compartilhada e sai da frente.

// Os DELETE remotos de "Tirar de Continuar assistindo", fora do fio de
// desenho. Nenhum dos dois e obrigatorio: sem Trakt nao ha id de playback, sem
// conta nao ha RPC. Os dois dizem no log o que fizeram.
typedef struct { char imdb[64]; char chave[192]; int ocultar; TirarRemotoPedido pedido; } TirarRemoto;
static void *fioTirarRemoto(void *u) {
  TirarRemoto *tr = (TirarRemoto *)u;
  if (tirarremoto_executar_pedido) tirarremoto_executar_pedido(&tr->pedido, tr->chave, tr->ocultar);
  else tirarremoto_executar(tr->imdb, tr->chave, tr->ocultar);
  memset(tr, 0, sizeof *tr);
  free(tr);
  return NULL;
}
// SEM FIO, DESISTE — nunca roda no quadro. A chamada direta a fioTirarRemoto de antes
// fazia o DELETE do Trakt (ate 20 s por pausa) e a RPC do syncprog no fio de
// desenho. O efeito local ja aconteceu (registro apagado, carimbo de removido,
// prog_removido_vence), entao a refacao seguinte nao readmite o card mesmo com
// o remoto velho; so a limpeza la fora fica para quem tirar de novo.
// tests/ctxmenu_semfio.sh.
static void tirarRemotoEmFio(TirarRemoto *tr) {
  pthread_t t;
  if (!tr) return;
  if (tirarremoto_capturar && !tirarremoto_capturar(&tr->pedido, tr->imdb)) { free(tr); return; }
  if (pthread_create(&t, NULL, fioTirarRemoto, tr) == 0) { pthread_detach(t); return; }
  printf("[ctx] sem fio para tirar %s do Trakt/conta: so o efeito local vale\n", tr->imdb);
  fflush(stdout);
  free(tr);
}

static int indiceAtual(void) {
  int n = cat_n();
  int achado;
  // No modo painel o indice e so "o catalogo tem este titulo?" — pode nao ter,
  // e ai quem responde e a copia (itemAtual).
  if (doPainel) return copiaPainel.imdb[0] ? cat_indice_por_imdb(copiaPainel.imdb) : -1;
  // O seletor de listas sozinho nao tem indice: so a copia (itemAtual).
  if (soListas) return -1;
  if (n < 1 || idx < 0 || idx >= n) return -1;
  if (operacaoImdb[0]) {
    achado = cat_indice_por_imdb(operacaoImdb);
    // A resposta pode chegar depois de a descoberta trocar o bloco. Nunca
    // reutilizar `idx` nesse caso, pois ele pode ser outro titulo.
    return achado;
  }
  return idx;
}

// O titulo do menu: a copia do catalogo quando ela existe, senao (so no modo
// painel) a copia que o painel entregou. NULL quando nao ha mais titulo.
static const CatItem *itemAtual(void) {
  if (doItemLista) return &itemListaCopia;
  if (soListas) return soListasCopia.imdb[0] ? &soListasCopia : NULL;
  int i = indiceAtual();
  const CatItem *ci = i >= 0 ? cat_item(i) : NULL;
  if (!ci && doPainel && (copiaPainel.imdb[0] || doSocial)) ci = &copiaPainel;
  return ci;
}

// A extensao existe para TITULO: nao para a linha de um amigo (sem IMDb) nem
// para o menu de lista, estilo ou menus solidos F06.
static int infoPossivel(const CatItem *ci) {
  return !ajustes_menu_cartaz_simples() && ci && !doLista && !soFileira &&
         !doBibCartaz && !doItemLista && ci->imdb[0] && ci->titulo[0] &&
         strcmp(ci->tipo, "channel") && strcmp(ci->tipo, "tv");
}

// -1 nao consultado, 0 nao visto, 1 visto. Por id, para valer tambem na copia.
static int historicoDe(const CatItem *ci) {
  return ci ? cat_historico_estado_id(ci->imdb, ci->tipo) : -1;
}

// O card e um "A seguir" (proximo episodio, sem ponto de retomada)? Mesma
// pergunta de continuar.c/home.c.
static int itemASeguir(const CatItem *ci) {
  return ci && ci->progresso == 0 &&
         (trakt_e_a_seguir(ci->imdb) || simkl_e_a_seguir(ci->imdb) || cwo_conta_a_seguir(ci->imdb));
}

// O UNICO CAMINHO PARA DENTRO DE ops[]. Ver a nota em CTX_MAX.
static int modoInline(void);
static const char *pilulaRot(int i, const CatItem *ci);
static void juntar(const char *rot, int acao) {
  if (nOps >= CTX_MAX) return;
  ops[nOps].rot = rot; ops[nOps].acao = acao; nOps++;
}

static int menuTv(void);

// "MARCAR COMO ASSISTIDO" so existe em filme e serie com IMDb; no painel, serie
// so quando o catalogo a tem (a copia nao traz as temporadas).
static int assistidoPossivel(const CatItem *ci, int i);
// M9 (sJD27): o menu do Continuar assistindo tem cinco linhas, nesta ordem. O
// que falta num titulo (sem amigos, sem Sense) so some. Na reassistida nao ha
// ponto a apagar: no lugar de "Tirar" fica "Encerrar reassistida".
static void ordemContinuar(void) {
  static const int ORD[] = { OP_DETALHES, OP_TIRAR_CONTINUAR, OP_REWATCH, OP_ASSISTIDO, OP_MAIS_ASSIM, OP_RECOMENDAR };
  const CatItem *ci = itemAtual();
  CtxOp tmp[CTX_MAX];
  int n = 0, k, j;
  for (k = 0; k < (int)(sizeof ORD / sizeof ORD[0]); k++) {
    if (ORD[k] == OP_REWATCH && !(ci && ci->rewatch)) continue;
    for (j = 0; j < nOps; j++) if (ops[j].acao == ORD[k]) tmp[n++] = ops[j];
  }
  memcpy(ops, tmp, sizeof tmp[0] * (size_t)n);
  nOps = n;
}
static int assistidoPossivel(const CatItem *ci, int i) {
  return ci && ci->imdb[0] && (!strcmp(ci->tipo, "movie") || !strcmp(ci->tipo, "series")) &&
         (!doPainel || i >= 0 || !strcmp(ci->tipo, "movie"));
}
// A extra que se junta a "Marcar como assistido" (CtxExtra.juntaAssistido), ou -1.
static int extraJunta(void) {
  int k;
  if (!doSocial) return -1;
  for (k = 0; k < nExtras; k++) if (extras[k].juntaAssistido) return k;
  return -1;
}

extern void ajustes_previa_amigos_estilo(int estilo, int salvar);
static int gradeTv(void) { return layout_tv_ativo() && filChave[0]; }
static int socialEstiloTv(void) { return layout_tv_ativo() && !strcmp(filChave, "social_activity"); }
static int socialFoco;
static int menuTv(void) {
  return layout_tv_ativo() && !origemForaHome && !doPainel && !doLista &&
         !cartazFixo && !doBibCartaz && !doItemLista;
}
static int listaEstaVazia(const LstLista *l) {
  if (!l) return 1;
  if (lst_itens_n() > 0) return 0;
  if (l->itens == 0) return 1;
  if (l->itens < 0 && !lst_itens_carregando()) return 1;
  return 0;
}
static int gradeAceita(int tipo) {
  if (ajustes_home_layout() == HOME_LAYOUT_DINAMICA) return 1;
  switch (tipo) {
    case FIL_TIPO_DESTAQUE: case FIL_TIPO_LARGA: case FIL_TIPO_DESTAQUE_QUADRADO_M:
    case FIL_TIPO_DESTAQUE_QUADRADO_G: case FIL_TIPO_PALCO: case FIL_TIPO_FICHA:
    case FIL_TIPO_HEROI: case FIL_TIPO_HEROI_DIVIDIDO: case FIL_TIPO_POSTER_GRANDE:
    case FIL_TIPO_POSTER_GRANDE_G: return 0;
    default: return 1;
  }
}
static int gradeIndice(int tipo) {
  if (tipo == FIL_TIPO_SERVICO || tipo == FIL_TIPO_LARGA) return 2;
  for (int i = 0; i < EST_CELULAS; ++i) if (gradeTipos[i] == tipo) return i;
  return EST_MAIS;
}
static const FilEstiloLinha *gradeLinhaDe(int tipo);
static int gradeAceitos(const FilEstiloLinha *l);
static void gradeIniciar(int atual) {
  gradeTipo = atual;
  gradeTam = fil_tamanho(filChave);
  if (ajustes_home_layout() != HOME_LAYOUT_DINAMICA && gradeTam == FIL_TAM_GRANDE)
    gradeTam = FIL_TAM_PADRAO;
  { const FilEstiloLinha *l = gradeIndice(atual) == EST_MAIS ? gradeLinhaDe(atual) : NULL;
    if (l && gradeAceitos(l) > 1)
      for (int j = 0; j < l->n; j++) if (l->tipos[j] == atual) gradeTam = j; }
  gradeFoco = gradeIndice(atual);
  if (atual == FIL_TIPO_AUTO || !gradeAceita(atual)) gradeFoco = 1;
  gradeMais = gradeLista = 0;
}

static void montar(void) {
  int i = indiceAtual();
  const CatItem *ci = itemAtual();
  nOps = 0;
  if (doLista && doFil) {
    if (sensefileira_eh(filChave)) {
      juntar("Gerar novamente", OP_SENSE_REGENERAR);
      juntar(sensefileira_auto_diario_ativo(filChave)
               ? "Atualização diária: ligada"
               : "Atualização diária: desligada", OP_SENSE_AUTO_DIARIO);
      juntar("Remover fileira", OP_SENSE_REMOVER);
      if (foco >= nOps) foco = nOps - 1;
      if (foco < 0) foco = 0;
      return;
    }
    if (filPastaId[0])
      juntar(cf_fixada(filPastaId) ? "Tirar da Home" : "Fixar na Home", OP_F_FIXAR);
    juntar("Mover para cima", OP_F_SUBIR);
    juntar("Mover para baixo", OP_F_DESCER);
    if (filVistos) juntar(ov_ativa(filChave) ? "Mostrar vistos" : "Ocultar vistos", OP_F_VISTOS);
    if (!strcmp(filChave, "library")) {
      static char rotOrdem[160];
      int ordem = fil_ordem(filChave);
      snprintf(rotOrdem, sizeof rotOrdem, i18n("Ordem: %s"),
               i18n(ordem == FIL_ORD_LISTA ? "Padrão" : fil_ordem_rotulo(ordem)));
      juntar(rotOrdem, OP_F_ORDEM);
    }
    if (socialEstiloTv() || fil_estilos(filChave, NULL, NULL, FIL_TIPO_N) >= 1) juntar("Estilo da fileira", OP_ESTILO);
    juntar("Ocultar fileira", OP_F_OCULTAR);
    if (foco >= nOps) foco = nOps - 1;
    if (foco < 0) foco = 0;
    return;
  }
  if (doItemLista) {
    static const struct { const char *rot; int acao; } itemOps[4] = {
      { "Abrir",            OP_L_ITEM_ABRIR },
      { "Mover",            OP_L_ITEM_MOVER },
      { "Editar nota",      OP_L_ITEM_NOTA },
      { "Remover da lista", OP_L_ITEM_REMOVER },
    };
    int lim = itemListaPodeEditar ? 4 : 1;
    for (int k = 0; k < lim; k++) juntar(itemOps[k].rot, itemOps[k].acao); /* OP_L_ITEM */
    if (foco >= nOps) foco = nOps > 0 ? nOps - 1 : 0;
    if (foco < 0) foco = 0;
    return;
  }
  if (doBibCartaz) {
    if (!ci) return;
    static const struct { const char *rot; int acao; } bibOps[6] = {
      { "Mais assim",            OP_MAIS_ASSIM },
      { NULL,                    OP_ASSISTIDO },
      { "Comparar",              OP_COMPARAR_COM },
      { "Recomendar a um amigo", OP_RECOMENDAR },
      { "Não é para mim",        OP_NAO_E_PARA_MIM },
      { NULL,                    OP_LISTA },
    };
    for (int k = 0; k < 6; k++) {
      const char *rot = bibOps[k].rot;
      if (bibOps[k].acao == OP_ASSISTIDO) {
        rot = estadoOperacao == CTX_PENDENTE && operacao == CTX_OP_HISTORICO
          ? (intencao ? "Marcando como assistido..." : "Desmarcando como assistido...")
          : (historicoDe(ci) == 1 ? "Desmarcar como assistido" : "Marcar como assistido");
      } else if (bibOps[k].acao == OP_LISTA) {
        rot = estadoOperacao == CTX_PENDENTE && operacao == CTX_OP_LISTA
          ? (intencao ? "Salvando..." : "Removendo dos Salvos...")
          : (tituloSalvo(ci) ? "Remover dos Salvos" : "Salvar");
      }
      juntar(rot, bibOps[k].acao);
    }
    if (foco >= nOps) foco = nOps > 0 ? nOps - 1 : 0;
    if (foco < 0) foco = 0;
    return;
  }
  if (doLista) {
    const char *porque;
    char url[200];
    int vazia = listaEstaVazia(&lista);
    int editavel = lista.fonte == LST_TRAKT && lista.propria && lista.traktId > 0;
    int compartilhavel = editavel || lst_url_publica(&lista, url, sizeof url);
    juntar("Abrir lista", OP_L_ABRIR);
    if (!vazia || lst_fixada(&lista))
      juntar(lst_fixada(&lista) ? "Tirar da Biblioteca" : "Fixar na Biblioteca", OP_L_FIXAR);
    // So onde a Home sabe buscar a lista (o Simkl nao): oferecer a acao que so
    // responde "nao" seria o botao que aparenta funcionar.
    if ((!vazia || lst_na_home(&lista)) && lst_aceita_home(&lista, &porque))
      juntar(lst_na_home(&lista) ? "Tirar da Home" : "Adicionar à Home", OP_L_HOME);
    // Lista do Nuvio (B4-03/04): as mesmas cinco acoes; quem abriu explica onde
    // editar e compartilhar o que mora na conta.
    int nuvioTv = lista.fonte == LST_NUVIO && !layout_desktop_ativo() && !layout_modo_mobile();
    if (compartilhavel || nuvioTv) juntar("Compartilhar", OP_L_COMPARTILHAR);
    if (editavel || nuvioTv) juntar("Opções", OP_L_OPCOES);
    if (foco >= nOps) foco = nOps - 1;
    if (foco < 0) foco = 0;
    return;
  }
  if (pagina == 3) {
    int k;
    pickTotal = lst_minhas_n();
    pickCarregando = lst_minhas_carregando();
    if (pickIni >= pickTotal) pickIni = pickTotal > 0 ? pickTotal - 1 : 0;
    pickN = pickTotal - pickIni;
    if (pickN > CTX_PICK_MAX) pickN = CTX_PICK_MAX;
    for (k = 0; k < pickN; k++) {
      LstLista l;
      pickRot[k][0] = 0;
      if (lst_minha(pickIni + k, &l)) snprintf(pickRot[k], sizeof pickRot[k], "%s", l.titulo);
      juntar(pickRot[k], OP_PICK_LISTA + k);
    }
    // Sem listas (ainda): uma linha so de aviso, sem acao (aplicar() a ignora).
    if (pickN == 0)
      juntar(pickCarregando ? "Carregando listas"
                            : "Você ainda não criou listas no Trakt", 0);
    if (foco >= nOps) foco = nOps > 0 ? nOps - 1 : 0;
    if (foco < 0) foco = 0;
    return;
  }
  if (pagina == 1) {
    if (socialEstiloTv()) {
      if (estFoco < 0) {
        socialFoco = ajustes_amigos_estilo();
        if (socialFoco < 0 || socialFoco > 2) socialFoco = 0;
        estFoco = 0;
        gradeMais = 0;
      }
      return;
    }
    int k, j, atual = fil_tipo(filChave);
    nEstilos = fil_estilo_linhas(filChave, estLin, FIL_TIPO_N);
    // O foco nasce na forma que vale agora, no TAMANHO que vale agora; as
    // outras linhas de tamanho nascem no menor (o de sempre).
    if (estFoco < 0 || estFoco >= nEstilos) {
      if (gradeTv()) gradeIniciar(atual);
      estOrigTipo = atual;
      estOrigOrdem = ordemSel;
      estOrigTam = gradeTv() ? gradeTam : 0;
      estVivo = 0;
      for (estFoco = estSel = 0, k = 0; k < nEstilos; k++) {
        estTam[k] = 0;
        for (j = 0; j < estLin[k].n; j++)
          if (estLin[k].tipos[j] == atual) { estFoco = estSel = k; estTam[k] = j; }
      }
    }
    return;
  }
  if (!ci) return;
  // A LINHA DO AMIGO nao e titulo: so as acoes dela.
  if (doSocial && !ci->imdb[0]) {
    int k;
    for (k = 0; k < nExtras; k++) juntar(extras[k].rot, OP_EXTRA + k);
    if (foco >= nOps) foco = nOps > 0 ? nOps - 1 : 0;
    if (foco < 0) foco = 0;
    return;
  }
  // SEM "VER DETALHES" / "MAIS INFORMAÇÕES" (dono, 06/10/2026): o toque no
  // cartaz ja abre o titulo, e o que a pessoa queria ver de relance agora esta
  // na extensao ao lado do menu (ctxinfo.h).
  // Sem IMDb nao ha endpoint remoto suportado para esta acao. Nao oferecer
  // um botao que so aparentaria funcionar e inventaria estado local.
  if (layout_desktop_ativo() && ci->imdb[0]) {
    juntar(ci->progresso>0?"Continuar":"Assistir",OP_DESKTOP_PLAY);
    juntar("Ver título",OP_DETALHES);
    juntar("Trailer",OP_DESKTOP_TRAILER);
    juntar("Copiar",OP_DESKTOP_COPY);
  } else if ((detalhesOk || menuTv()) && !doPainel && ci->imdb[0]) juntar("Ver detalhes", OP_DETALHES);
  if (ci->imdb[0]) {
    // O MESMO VERBO DO PAINEL E DO BOTAO "+". Estava "Adicionar à biblioteca",
    // e "Biblioteca" e o nome de uma TELA — a pessoa lia o rotulo, ia ate a
    // tela Biblioteca e nao encontrava relacao com o "+" que tinha apertado no
    // detalhe. Agora as tres portas da mesma acao (o "+", esta linha e o painel
    // da tecla AZUL) usam a palavra "salvar", e todas escrevem no mesmo lugar.
    juntar(estadoOperacao == CTX_PENDENTE && operacao == CTX_OP_LISTA
             ? (intencao ? "Salvando..." : "Removendo dos Salvos...")
             : (tituloSalvo(ci) ? "Remover dos Salvos" : "Salvar"),
           OP_LISTA);
    // Listas do Trakt: so com conta e so onde a lista aceita o tipo (filme/serie).
    if (!doSocial && trakt_ativo() &&
        (!strcmp(ci->tipo, "movie") || !strcmp(ci->tipo, "series")))
      juntar("Adicionar a uma lista", OP_ADD_LISTA);
  }
  // AS CATEGORIAS DA PESSOA (salvosorg.h) so existem no painel de Salvos: e
  // la que o titulo esta salvo e e la que a escolha abre.
  if (doPainel && !doSocial && ci->imdb[0]) juntar("Mover para categoria", OP_CATEGORIA);
  // O web so oferece "assistido" em filme e serie — nao em canal nem evento,
  // que sao tipos que os addons do dono tambem declaram.
  //
  // NO PAINEL, SERIE SO COM O CATALOGO. A copia da lista local nao tem as
  // temporadas, e desmarcar uma serie no Simkl sem elas apaga a serie da
  // biblioteca de la (ver visto.c/simkl.c). Filme nao tem esse risco.
  if (assistidoPossivel(ci, i) && extraJunta() < 0) {
    juntar(estadoOperacao == CTX_PENDENTE && operacao == CTX_OP_HISTORICO
             ? (intencao ? "Marcando como assistido..."
                         : "Desmarcando como assistido...")
             : (historicoDe(ci) == 1 ? "Desmarcar como assistido"
                                     : "Marcar como assistido"),
           OP_ASSISTIDO);
  } else if (extraJunta() >= 0) {
    // "JA ASSISTI" DA RECOMENDACAO: UMA acao so, no lugar de "Marcar como
    // assistido". Enquanto o historico espera o 2xx, o rotulo diz isso.
    int k = extraJunta();
    juntar(estadoOperacao == CTX_PENDENTE && operacao == CTX_OP_HISTORICO
             ? "Marcando como assistido..." : extras[k].rot, OP_EXTRA + k);
  }
  if (!doPainel && !strcmp(ci->tipo,"series") && ci->imdb[0])
    juntar(rewatch_ativa(ci->imdb) ? "Encerrar reassistida" : "Reassistir do início", OP_REWATCH);
  // TIRAR DE "CONTINUAR ASSISTINDO".
  //
  // So aparece em item que TEM progresso — e o unico caso em que a acao quer
  // dizer alguma coisa, e oferecer em todo card poluiria o menu com um botao
  // que nao faz nada. `progresso` e o campo que a home usa para decidir se
  // desenha a barra, entao a condicao aqui e a mesma que poe o item na fileira.
  //
  // Distinta de "marcar como assistido": aquela e historico no Trakt e vale
  // para o titulo; esta apaga a POSICAO DE RETOMADA local, que e o que faz o
  // card aparecer na fileira. Quem terminou um filme quer as duas; quem
  // desistiu no meio quer so esta.
  // O menu do painel e o curto que o dono pediu (remover, mais informacoes,
  // assistido): esta e a de baixo sao acoes do cartaz da home.
  // "A SEGUIR" TAMBEM (#203): o proximo episodio tem progresso 0 e a condicao
  // antiga nunca o oferecia; sem a opcao ele nao saia da fileira.
  // No painel de Salvos tambem oferece "Tirar de Continuar assistindo" para
  // itens com progresso (lendo inclusive copiaPainel caso a copia do catalogo
  // venha da watchlist sem barra de progresso).
  if (!doSocial && !ci->rewatch &&
      (ci->progresso > 0 || (doPainel && copiaPainel.progresso > 0) || itemASeguir(ci)) &&
      ci->imdb[0]) {
    juntar("Tirar de Continuar assistindo", OP_TIRAR_CONTINUAR);
  }
  if (!doPainel && ci->imdb[0] &&
      (!strcmp(ci->tipo, "movie") || !strcmp(ci->tipo, "series"))) {
    if (farolsinal_recomendar && farolsinal_recomendar()) {
      juntar(FT_MAIS_ASSIM, OP_MAIS_ASSIM);
      juntar(FT_NAO_E_PARA_MIM, OP_NAO_E_PARA_MIM);
    }
    // M9 (FJWi3): na serie o menu nao abre comparacao — ela comeca na pagina
    // do titulo; com uma em curso a serie entra nela por aqui.
    if (!menuTv() || strcmp(ci->tipo, "series") || nCmpSel > 0)
      juntar(FT_COMPARAR_COM, OP_COMPARAR_COM);
    if (nCmpSel > 0 && cmpPerfil == perfis_ativo())
      juntar("Cancelar comparação", OP_COMPARAR_LIMPAR);
  }
  // SO EXISTE SE O PACOTE TEM O SERVICO. Sem NUVIO_REC_URL compilada,
  // recomenda_ativo() e 0 e esta linha nunca aparece — o dono publica builds
  // assim, e um item de menu que so da erro e pior que item nenhum.
  if (!doPainel && recomenda_ativo() && ci->imdb[0] &&
      (!strcmp(ci->tipo, "movie") || !strcmp(ci->tipo, "series"))) {
    juntar("Recomendar a um amigo", OP_RECOMENDAR);
  }
  // Trava de serie na mesma TV: so serie com IMDb e conta com 2+ perfis.
  if (!doPainel && ci->imdb[0] && !strcmp(ci->tipo, "series") && perfis_n() >= 2 && travaui_disponivel())
    juntar(travaui_tem_trava(ci->imdb) ? "Gerenciar trava" : "Travar série", OP_TRAVA);
  // Mover/ocultar/"vistos ocultos"/estilo: fileira que a Home registrou (ou estilo avulso).
  if (!doPainel && filChave[0]) {
    int temEstilo = socialEstiloTv() || fil_estilos(filChave, NULL, NULL, FIL_TIPO_N) > 0;
    // M9 (FJWi3): na serie o estilo mora em "Opções da fileira", que ja o traz.
    if (temEstilo && (homefil_indice(filChave) < 0 || (menuTv() && strcmp(ci->tipo, "series"))))
      juntar("Estilo da fileira", OP_ESTILO);
    if (homefil_indice(filChave) >= 0) juntar("Opções da fileira", OP_F_MENU);
  }
  // Cartao "Retomar agora": soltar o titulo da faixa, sem apagar progresso.
  if (!doPainel && dispensarOp) juntar("Dispensar", OP_DISPENSAR);
  // As acoes da linha social por ULTIMO: sao dela, nao do titulo.
  if (doSocial) {
    int k;
    for (k = 0; k < nExtras; k++) if (k != extraJunta()) juntar(extras[k].rot, OP_EXTRA + k);
  }
  if (doContinuar) ordemContinuar();
  // O FOCO TEM DE CABER NA LISTA QUE ACABOU DE SER MONTADA.
  //
  // montar() roda de novo a cada confirmacao, e a lista ENCOLHE em casos
  // reais: marcar como assistido apaga a posicao de retomada, e com isso
  // "Tirar de Continuar assistindo" deixa de existir. Se o foco estava nela,
  // `foco` passa a apontar para fora — e ai o desenho nao pinta linha nenhuma
  // ali (o laco vai ate nOps) e aplicar() sai cedo em `foco >= nOps`. Na TV
  // isso e exatamente "ele pula e nao faz nada".
  // D2-05 (KiqvC/i7Rsy2, contrato JoAQP): na Dock o OK longo vira um menu
  // vertical de ordem fixa: Abrir, Mover para categoria, Marcar como visto,
  // Tirar de Continuar assistindo (quando houver) e Tirar dos salvos. Nada mais.
  if (modoInline() && ci && ci->imdb[0] && nOps < CTX_MAX) {
    static const int ORD[] = { OP_P_ABRIR, OP_CATEGORIA, OP_ASSISTIDO, OP_TIRAR_CONTINUAR, OP_LISTA };
    CtxOp tmp[CTX_MAX];
    int n = 0, k, j;
    tmp[n].rot = "Abrir"; tmp[n].acao = OP_P_ABRIR; n++;
    for (k = 1; k < (int)(sizeof ORD / sizeof ORD[0]); k++)
      for (j = 0; j < nOps; j++) if (ops[j].acao == ORD[k] && n < CTX_MAX) tmp[n++] = ops[j];
    memcpy(ops, tmp, sizeof tmp[0] * (size_t)n);
    nOps = n;
  }
  if (foco >= nOps) foco = nOps > 0 ? nOps - 1 : 0;
  if (foco < 0) foco = 0;
}

static void abrirComum(int indice);
static int inlineOn, inlinePend;
static int modoInline(void);
// O cartaz vem da HOME, em pixels da tela real; o menu e camada ampliada e
// mede pela tela virtual (escala.h). Desenhado na virtual ele cai no mesmo
// lugar e no mesmo tamanho da tela.
static GfxRect ctxDaHome(GfxRect r) {
  float e = gfx_escala_ui();
  return (GfxRect){ r.x / e, r.y / e, r.w / e, r.h / e };
}

// Coloca o menu FORA do cartaz selecionado. Tenta o lado direito primeiro,
// depois o esquerdo; se nenhum lado comporta a ilha inteira, escolhe o lado
// com mais espaco e prende a ilha dentro da viewport. A mesma geometria vale
// para cartazes retrato e paisagem e para todos os chamadores.
static float ctxXCartaz(GfxRect r, float largura, float vao) {
  float minX = CTX_BORDA;
  float maxX = NV_TELA_W - CTX_BORDA - largura;
  float direita = r.x + r.w + vao;
  float esquerda = r.x - vao - largura;
  if (maxX < minX) {
    minX = 0.0f;
    maxX = NV_TELA_W > largura ? NV_TELA_W - largura : 0.0f;
  }
  if (direita <= maxX) return direita;
  if (esquerda >= minX) return esquerda;
  if (maxX - direita >= esquerda - minX) {
    if (direita < minX) return minX;
    if (direita > maxX) return maxX;
    return direita;
  }
  if (esquerda < minX) return minX;
  if (esquerda > maxX) return maxX;
  return esquerda;
}

// Capture the opening card once. Live style previews resize/move the row;
// following them moves the whole option list and can flip the menu's side.
static void estAncorar(float dt) {
  GfxRect r, alvo;
  if (temAncora && dt > 0.0f) return;
  int tem = 0;
  if (home_ancora_foco(&r) && r.w > 8.0f && r.h > 8.0f) { alvo = ctxDaHome(r); tem = 1; }
  else if (!temAncora && temCartaz) { alvo = cartazRect; tem = 1; }
  if (!tem) return;
  estAncora = alvo;
  temAncora = 1;
}

void ctx_abrir(int indice) {
  if (holdCancelado) {
    holdCancelado = 0;
    holdPronto = 0;
    dispensarPend = 0;
    return;
  }
  if (indice < 0 || indice >= cat_n() || !cat_item(indice)) { filChave[0] = 0; dispensarPend = 0; return; }
  doPainel = 0;
  doSocial = 0;
  soFileira = 0;
  doLista = 0;
  doBibCartaz = 0;
  doItemLista = 0;
  itemListaPodeEditar = 0;
  detalhesPend = !deOutraTela && ajustes_cw_ok_toca() && home_foco_retomada();
  abrirComum(indice);
  { HomeItem hi;
    // So um CARTAZ: o destaque tambem e "item focado", mas o retangulo dele e
    // a arte de tela cheia, e ao lado dela nao ha lugar.
    if (home_item_focado(&hi) && hi.indice == indice && hi.rect.w > 8.0f && hi.rect.h > 8.0f &&
        hi.rect.w < 1920.0f * 0.5f && hi.rect.h < 1080.0f * 0.7f) {
      temCartaz = 1;
      cartazRect = ctxDaHome(hi.rect);
      snprintf(cartazArte, sizeof cartazArte, "%s", hi.arte ? hi.arte : "");
    }
  }
}

// O SELETOR "ADICIONAR A UMA LISTA" SOZINHO (a linha do More no hero [spec]
// do Fluxo 02): a pagina 3 deste menu, com a mesma condicao da linha
// OP_ADD_LISTA. Voltar fecha (nao ha menu por tras). 0 quando nao abre.
int ctx_listas_disponivel_item(const CatItem *ci) {
  return ci && ci->imdb[0] && trakt_ativo() && (!strcmp(ci->tipo, "movie") || !strcmp(ci->tipo, "series"));
}
int ctx_listas_disponivel(int indice) { return ctx_listas_disponivel_item(cat_item(indice)); }
// `titulo` e a copia que QUEM ABRE ja fez do titulo dele (a pagina do titulo
// pela propria identidade): o seletor nunca resolve indice, nem na abertura.
int ctx_abrir_listas_item(const CatItem *titulo) {
  if (!ctx_listas_disponivel_item(titulo)) return 0;
  soListasCopia = *titulo;
  soListasProx = 1;
  holdCancelado = 0;
  filChave[0] = 0;
  doPainel = doSocial = soFileira = doLista = doBibCartaz = doItemLista = 0;
  itemListaPodeEditar = 0;
  dispensarPend = 0; detalhesPend = 0;
  abrirComum(-1);
  esperandoSoltura = 0;   // aberto pelo OK ja solto no More
  pagina = 3; foco = 0; pickIni = 0;
  lst_minhas_pedir();
  montar();
  return aberto;
}

void ctx_abrir_cartaz(int indice, GfxRect r, const char *arte) {
  deOutraTela = 1;
  ctx_abrir(indice);
  deOutraTela = 0;
  if (!aberto || doLista) return;
  cartazFixo = 0;
  if (r.w > 8.0f && r.h > 8.0f && arte && arte[0]) {
    temCartaz = 1;
    cartazFixo = 1;
    cartazRect = r;
    snprintf(cartazArte, sizeof cartazArte, "%s", arte);
  }
}

void ctx_abrir_cartaz_bib(int indice, GfxRect r, const char *arte) {
  if (holdCancelado) { holdCancelado = 0; holdPronto = 0; dispensarPend = 0; return; }
  if (indice < 0 || indice >= cat_n() || !cat_item(indice)) {
    filChave[0] = 0; dispensarPend = 0; return;
  }
  filChave[0] = 0;
  doPainel = doSocial = soFileira = doLista = doFil = doItemLista = 0;
  itemListaPodeEditar = 0;
  doBibCartaz = 1;
  deOutraTela = 1;
  detalhesPend = 0;
  abrirComum(indice);
  deOutraTela = 0;
  if (!aberto) return;
  if (r.w > 8.0f && r.h > 8.0f) {
    temCartaz = 1;
    cartazFixo = 1;
    cartazRect = r;
    snprintf(cartazArte, sizeof cartazArte, "%s", arte ? arte : "");
  }
}

void ctx_abrir_item_lista(const CatItem *item, const char *listaNome,
                          GfxRect cartaz, const char *arte, int podeEditar) {
  if (holdCancelado) { holdCancelado = 0; holdPronto = 0; return; }
  if (!item) return;
  filChave[0] = 0;
  doPainel = doSocial = soFileira = doLista = doFil = doBibCartaz = 0;
  doItemLista = 1;
  itemListaPodeEditar = podeEditar ? 1 : 0;
  itemListaAcao = CTX_ITEM_LISTA_NADA;
  itemListaCopia = *item;
  snprintf(itemListaNome, sizeof itemListaNome, "%s", listaNome ? listaNome : "");
  deOutraTela = 1;
  detalhesPend = 0;
  abrirComum(-1);
  deOutraTela = 0;
  if (!aberto) return;
  if (cartaz.w > 8.0f && cartaz.h > 8.0f) {
    temCartaz = 1;
    cartazFixo = 1;
    cartazRect = cartaz;
    snprintf(cartazArte, sizeof cartazArte, "%s", arte ? arte : "");
  }
}

int ctx_pediu_item_lista_acao(void) {
  int v = itemListaAcao;
  itemListaAcao = CTX_ITEM_LISTA_NADA;
  return v;
}

void ctx_abrir_lista(const LstLista *l, GfxRect ancora,
                    void (*desenharOrigem)(const LstLista *, float)) {
  if (holdCancelado) { holdCancelado = 0; holdPronto = 0; return; }
  if (!l) return;
  filChave[0] = 0;
  doPainel = 0; soFileira = 0; doSocial = 0;
  doBibCartaz = 0; doItemLista = 0; itemListaPodeEditar = 0;
  lista = *l;
  doLista = 1;
  doFil = 0;
  listaCompartilhar = listaOpcoes = 0;
  listaAncora = ancora;
  listaDesenharOrigem = desenharOrigem;
  listaAbertaEm = 0u;
  listaQuadro = listaMetaEm = 0;
  memset(listaCapasEm, 0, sizeof listaCapasEm);
  listaMostrouEsqueleto = 0;
  abrirComum(-1);
  // Baixa os itens para o resumo ter capas e a mistura. Os da lista aberta de
  // antes (se havia) nao servem: lst_abrir comeca do zero.
  lst_abrir(&lista, lista.midia[0] ? lista.midia : "MOVIE");
  listaVaziaAnt = listaEstaVazia(&lista);
  montar();
}
int ctx_pediu_lista(void) { int v = listaPedida; listaPedida = 0; return v; }
int ctx_lista_alterou(void) { int v = listaAlterou; listaAlterou = 0; return v; }
int ctx_pediu_lista_compartilhar(void) { int v = listaCompartilhar; listaCompartilhar = 0; return v; }
int ctx_pediu_lista_opcoes(void) { int v = listaOpcoes; listaOpcoes = 0; return v; }

void ctx_dispensar_retomar(int on) { dispensarPend = on ? 1 : 0; }

void ctx_fileira(const char *chave, const char *titulo) {
  snprintf(filChave, sizeof filChave, "%s", chave ? chave : "");
  snprintf(filTitulo, sizeof filTitulo, "%s", titulo ? titulo : "");
}

void ctx_abrir_filmenu(const char *chave, const char *titulo, const char *pastaId, int comVistos) {
  if (holdCancelado) { holdCancelado = 0; holdPronto = 0; return; }
  if (!chave || !chave[0]) return;
  senseAviso = NULL;
  ctx_fileira(chave, titulo);
  snprintf(filPastaId, sizeof filPastaId, "%s", pastaId ? pastaId : "");
  filVistos = comVistos ? 1 : 0;
  doPainel = 0; doSocial = 0; soFileira = 0;
  doBibCartaz = 0; doItemLista = 0; itemListaPodeEditar = 0;
  doLista = 1; doFil = 1;
  abrirComum(-1);
}
int ctx_fil_alterou(void) { int v = filAlterou; filAlterou = 0; return v; }
static void formatarProgF06(const CatItem *ci, char *out, size_t tam) {
  if (!out || !tam) return;
  out[0] = 0;
  if (!ci) return;
  if (ci->temporada > 0 || ci->episodio > 0) {
    if (ci->restanteMin > 0)
      snprintf(out, tam, i18n("T%d · E%d · %d min restantes"), ci->temporada, ci->episodio, ci->restanteMin);
    else if (ci->progresso > 0)
      snprintf(out, tam, i18n("T%d · E%d · %d%%"), ci->temporada, ci->episodio, ci->progresso);
    else
      snprintf(out, tam, i18n("T%d · E%d"), ci->temporada, ci->episodio);
  } else if (ci->restanteMin >= 60) {
    int h = ci->restanteMin / 60, m = ci->restanteMin % 60;
    if (m > 0) snprintf(out, tam, i18n("Filme · %d h %d min restantes"), h, m);
    else snprintf(out, tam, i18n("Filme · %d h restantes"), h);
  } else if (ci->restanteMin > 0) {
    snprintf(out, tam, i18n("Filme · %d min restantes"), ci->restanteMin);
  } else if (ci->progresso > 0) {
    snprintf(out, tam, i18n("Filme · %d%%"), ci->progresso);
  } else {
    snprintf(out, tam, "%s", !strcmp(ci->tipo, "series") ? i18n("Série") : i18n("Filme"));
  }
}
#define F06_SUB_H 19.0f   // e9BdPE: a linha Caption sob o titulo
static float alturaFolhaF06(const CatItem *ci, const char *prog) {
  float w = MODAL21_FOLHA_W - MODAL21_FOLHA_PADX - MODAL21_FOLHA_DIR;
  float h = MODAL21_FOLHA_PADY + MODAL21_CAB_H;
  const char *sub = (prog && prog[0]) ? prog : "";
  const char *rot0 = i18n("Reproduzir"), *rot1 = i18n("Remover da fileira"), *rot1b = i18n("Remover?");
  float w0 = modal21_botao_largura(rot0, NULL) + MODAL21_FOLHA_BOTAO_FOLGA;
  float w1 = modal21_p6_largura(rot1, rot1b) + MODAL21_FOLHA_BOTAO_FOLGA;
  (void)ci;
  if (sub[0]) h += F06_SUB_H + MODAL21_ACOES_VAO;
  else h += 12.0f;
  if (w0 + MODAL21_BOTAO_GAP + w1 > w) h += MODAL21_BOTAO_H * 2.0f + 12.0f;
  else h += MODAL21_BOTAO_H;
  return h + MODAL21_FOLHA_BASE;
}
static void abrirF06Com(int indice, const CatItem *ci, const char *progOverride, int armadoTeste) {
  float alt;
  if (!ci) return;
  aberto = 1;
  pagina = 0;
  doPainel = 0; doSocial = 0; soFileira = 0; doLista = 0; doFil = 0;
  doBibCartaz = 0; doItemLista = 0; itemListaPodeEditar = 0;
  soListas = 0;
  operacaoImdb[0] = 0;
  idx = indice;
  anim = 0.0f;
  infoT = 0.0f;
  f06Ativo = 1;
  f06Indice = indice;
  f06Item = *ci;
  f06Foco = 0;
  if (progOverride) snprintf(f06Prog, sizeof f06Prog, "%s", progOverride);
  else formatarProgF06(&f06Item, f06Prog, sizeof f06Prog);
  modal21_p6_resetar(&f06P6);
  alt = alturaFolhaF06(&f06Item, f06Prog);
  memset(&f06P5, 0, sizeof f06P5);
  modal21_p5_abrir(&f06P5, MODAL21_FORMA_FOLHA,
                   modal21_p5_origem_padrao(), NV_ILHA_H_ABERTA * 0.5f,
                   modal21_p5_destino_folha(MODAL21_FOLHA_W, alt), (float)NV_R_ISLAND,
                   1, (armadoTeste < 0 && holdAtivo) ? 1 : 0,
                   anim_politica_reduzida || ajustes_animacoes_reduzidas());
  if (armadoTeste >= 0) {
    f06P5.estado = M21_ABERTO;
    f06P5.p = 1.0f; f06P5.veuA = 1.0f; f06P5.alfaConteudo = 1.0f; f06P5.formaA = 1.0f;
    f06P5.curRect = f06P5.destino; f06P5.curRaio = f06P5.rDestino;
    f06P5.esperandoSolturaAbrir = 0; f06P5.okBloqueadoAntesAlfa1 = 0;
    if (armadoTeste > 0) {
      f06Foco = 1;
      f06P6.focado = 1;
      f06P6.armado = 1;
      f06P6.armadoEm = SDL_GetTicks();
    }
  }
}
// M9 (sJD27/YBbhc): o OK longo num cartao de Continuar assistindo abre o mesmo
// menu dos outros cartoes, com a lista curta dele. A folha da ilha (abrirF06Com)
// segue viva para o harness do fluxo 09.
void ctx_abrir_continuar(int indice) {
  ctx_fileira(NULL, NULL);
  ctx_dispensar_retomar(0);
  doContinuarProx = 1;
  ctx_abrir(indice);
  doContinuarProx = 0;
}
static float ctxVeuQuadro;
// A confirmacao mora na propria ilha do menu so na Home de TV; no painel e nas
// outras telas ela segue como modal da ilha (desenhaConfirmar).
static int confNoMenu(void) { return menuTv() && confExtra < 0; }
int ctx_sob_relogio(void) {
  return aberto && pagina == 0 && !f06Ativo && f06P5.estado == M21_FECHADO &&
         (doBibCartaz || doItemLista || (doLista && !doFil));
}
float ctx_veu(void) { return ctxVeuQuadro; }
void ctx_ok_solto(void) { esperandoSoltura = 0; }
int ctx_cobre_ilha(void) {
  return (aberto && (f06Ativo || (pagina == 2 && !confNoMenu()))) || f06P5.estado != M21_FECHADO;
}
int ctx_pediu_reproduzir(int *indiceOut) {
  if (reprodPedido < 0) return 0;
  if (indiceOut) *indiceOut = reprodPedido;
  reprodPedido = -1;
  return 1;
}
void ctx_f06_abrir_teste(const CatItem *item, const char *progresso, int armado) {
  holdCancelado = 0; holdPronto = 0; holdAtivo = 0;
  abrirF06Com(0, item, progresso, armado < 0 ? -1 : (armado ? 1 : 0));
}
int ctx_f06_ativo(void) { return aberto && f06Ativo; }
int ctx_f06_foco(void) { return f06Foco; }
int ctx_f06_p6_armado(void) { return f06P6.armado; }

void ctx_abrir_fileira(const char *chave, const char *titulo) {
  if (holdCancelado) {
    holdCancelado = 0;
    holdPronto = 0;
    return;
  }
  ctx_fileira(chave, titulo);
  if (!socialEstiloTv() && fil_estilos(filChave, NULL, NULL, FIL_TIPO_N) < 1) { filChave[0] = 0; return; }
  doPainel = 0;
  doSocial = 0;
  soFileira = 1;
  doLista = 0; doFil = 0;
  doBibCartaz = 0; doItemLista = 0; itemListaPodeEditar = 0;
  abrirComum(-1);
}

// O que as duas portas fazem igual. Separado para o modo painel nao ser uma
// segunda copia da inicializacao que diverge na primeira correcao.
static void abrirComum(int indice) {
  // A longa ja consumiu o gesto na home. Limpar a sentinela aqui evita que o
  // KEYUP seguinte seja reaproveitado como uma selecao dentro da modal.
  holdPronto = 0;
  f06Ativo = 0;
  f06Indice = -1;
  f06Foco = 0;
  f06Prog[0] = 0;
  memset(&f06P5, 0, sizeof f06P5);
  modal21_p6_resetar(&f06P6);
  esperandoSoltura = !ponteiro_ok_longo();   // dedo ja entregou o par completo
  filVoltaIdx = -1; filVoltaDisp = 0;
  idx = indice; foco = 0; aberto = 1; soListas = soListasProx; soListasProx = 0;
#ifdef NV_DESKTOP_UI
  if(layout_desktop_ativo()) { desktopX=ponteiro_x();desktopY=ponteiro_y();esperandoSoltura=0; }
#endif
  dispensarOp = dispensarPend; dispensarPend = 0;
  detalhesOk = detalhesPend; detalhesPend = 0;
  temCartaz = 0; cartazFixo = 0;
  // ctx_abrir_cartaz marca deOutraTela apenas durante a chamada. Registrar a
  // origem aqui impede que um menu aberto na Biblioteca receba acoes que so a
  // Home consome (Ver detalhes/estilo de fileira) so porque nao tem cartaz fixo.
  origemForaHome = deOutraTela;
  pagina = soFileira ? 1 : 0;
  opsScroll = 0.0f;
  estPag = 0.0f; estSaindo = 0; confT = 0.0f; opsSaiA = 0.0f; ctxSeg = 0.0f; ctxPonta = (AnimBorda){ 0, 0, 0 };
  doContinuar = doContinuarProx; doContinuarProx = 0;
  estFoco = -1;               // montar() poe o foco na forma atual
  ordemLinha = fil_origem_de(filChave) == FIL_ORIGEM_COLECAO;
  ordemSel = fil_ordem(filChave);
  palcoLinha = fil_origem_de(filChave) != FIL_ORIGEM_APP;
  palcoSel = palcoOrig = fil_palco(filChave);
  memset(estAnim, 0, sizeof estAnim);
  temAncora = 0; estVivo = 0;
  fecharAoConfirmar = 0;
  operacao = CTX_OP_NENHUMA; intencao = 0; estadoOperacao = 0;
  espelhoAplicado = 0;
  operacaoImdb[0] = 0;
  memset(focoAnim, 0, sizeof focoAnim);
  montar();
  if (pagina == 1) estAncorar(0.0f);
  infoT = 0.0f; infoH = 0.0f; infoHV = 0.0f; infoDesenhada = 0;
  // Sem "Ver detalhes", um titulo sem id nenhum nao tem acao: um menu vazio
  // seria pior que nenhum (o toque continua abrindo o titulo).
  if (!doLista && pagina == 0 && nOps == 0) { aberto = 0; return; }
  if (!menuTv() && infoPossivel(itemAtual())) ctxinfo_abrir(itemAtual());
}

void ctx_abrir_salvo(const CatItem *titulo) {
  if (holdCancelado) {
    holdCancelado = 0;
    holdPronto = 0;
    return;
  }
  if (!titulo || !titulo->imdb[0]) return;
  filChave[0] = 0;   // o painel de Salvos nao e fileira da home
  soFileira = 0;
  copiaPainel = *titulo;
  // O ID DO TITULO, nunca o do episodio: e o que a lista local, a watchlist e
  // a conta guardam (salvos.h), e o que o Trakt recebe no DELETE.
  salvos_id_titulo(titulo->imdb, copiaPainel.imdb, sizeof copiaPainel.imdb);
  if (!copiaPainel.tipo[0]) snprintf(copiaPainel.tipo, sizeof copiaPainel.tipo, "movie");
  doPainel = 1;
  doSocial = 0;
  doLista = 0;
  doBibCartaz = 0; doItemLista = 0; itemListaPodeEditar = 0;
  inlineOn = inlinePend; inlinePend = 0;
  abrirComum(-1);
}

void ctx_abrir_social(const CatItem *titulo, const CtxExtra *ex, int n) {
  int k;
  if (holdCancelado) { holdCancelado = 0; holdPronto = 0; return; }
  if (!titulo || (!titulo->imdb[0] && n < 1)) return;
  filChave[0] = 0;
  soFileira = 0;
  copiaPainel = *titulo;
  if (copiaPainel.imdb[0]) {
    salvos_id_titulo(titulo->imdb, copiaPainel.imdb, sizeof copiaPainel.imdb);
    if (!copiaPainel.tipo[0]) snprintf(copiaPainel.tipo, sizeof copiaPainel.tipo, "movie");
  }
  nExtras = 0;
  for (k = 0; ex && k < n && k < CTX_EXTRAS_MAX; k++) extras[nExtras++] = ex[k];
  extraPedido = -1;
  confExtra = -1;
  pendExtra = -1;
  doPainel = 1;
  doSocial = 1;
  doLista = 0;
  doBibCartaz = 0; doItemLista = 0; itemListaPodeEditar = 0;
  abrirComum(-1);
}

int ctx_pediu_extra(void) { int v = extraPedido; extraPedido = -1; return v; }

int ctx_do_painel(void) { return aberto && doPainel; }
void ctx_centro_dica(float cx) { dicaCx = cx; }

int ctx_aberto(void) { return aberto; }
int ctx_info_caixa(GfxRect *info, GfxRect *menu, int *lado) {
  if (!infoDesenhada) return 0;
  if (info) *info = infoCaixa;
  if (menu) *menu = menuCaixa;
  if (lado) *lado = infoLadoUlt;
  return 1;
}
const CatItem *ctx_titulo(void) { return aberto && !doLista && !soFileira ? itemAtual() : NULL; }
const char *ctx_pediu_categoria(void) {
  static char s[24];
  if (!pedCategoriaImdb[0]) return NULL;
  snprintf(s, sizeof s, "%s", pedCategoriaImdb);
  pedCategoriaImdb[0] = 0;
  return s;
}

// O ESPELHO LOCAL DE "ASSISTIDO", separado de quem confirma: com Trakt ele
// roda depois do 2xx (ctx_atualizar); sem Trakt roda na hora (aplicar), porque
// nao ha resposta nenhuma a esperar.

// --- ILHA: a confirmacao de assistido / nao assistido (ilhaacao.h) -----------------
// Desfazer so quando ha inverso de verdade: DESMARCAR e puro (nada some), e
// MARCAR so quando o titulo nao tinha posicao de retomada — marcar apaga o
// ponto de retomada local e nas contas, e esse nao volta.
typedef struct { CatItem ci; int intencao; } AssistidoCtx;
static CatItem opItem;      // copia do titulo da operacao em curso (o bloco do catalogo troca)
static int opTinhaRetomada;
static void desfazerAssistido(const void *p) {
  const AssistidoCtx *c = p;
  int volta = !c->intencao;
  if (volta) { printf("[visto] marcado por desfazer-menu-manual pos=0 dur=0 assistido=0s id=%s\n", c->ci.imdb); fflush(stdout); }
  visto_titulo(c->ci.imdb, c->ci.tipo, c->ci.temporadas, c->ci.nTemporadas, volta, visto_destinos());
  cat_historico_definir_id(c->ci.imdb, c->ci.tipo, volta);
  desc_remontar_fileiras();
}
static void anunciarAssistido(int intencao) {
  static AssistidoCtx c;
  IlhaAcao a;
  if (!opItem.imdb[0]) return;
  c.ci = opItem; c.intencao = intencao;
  memset(&a, 0, sizeof a);
  a.icone = intencao ? "check" : "aj_x";
  a.frase = intencao ? i18n("Marcado como assistido") : i18n("Marcado como não assistido");
  a.titulo = opItem.titulo; a.thumb = opItem.poster; a.arte = opItem.backdrop;
  a.tipo = intencao ? ILHA_OK : ILHA_INFO;
  if (!(intencao && opTinhaRetomada)) { a.desfazer = desfazerAssistido; a.ctx = &c; a.ctxN = sizeof c; }
  ilhaacao_feita(&a);
}
static void espelharAssistido(int atual, const CatItem *ci, int intencao) {
  cat_historico_definir_id(ci->imdb, ci->tipo, intencao);
  // MARCAR COMO ASSISTIDO APAGA A POSICAO DE RETOMADA.
  //
  // cat_historico_definir_id so escreve numa tabela lateral de
  // historico, e a fileira "Continuar assistindo" nao le dela: ela
  // le progresso/restanteMin/temporada/episodio do proprio item. Sem
  // isto o card continuava ali com a barra cheia depois de o titulo
  // ter sido marcado como visto — o "removo do watch e o card nao
  // sai" do relato.
  //
  // E o MESMO par que "Tirar de Continuar assistindo" faz logo
  // abaixo, e pelo mesmo motivo: quem terminou nao tem o que
  // retomar. So na direcao "assistido"; desmarcar nao inventa uma
  // posicao que ninguem gravou.
  if (intencao) {
    char chave[192];
    prog_chave(chave, sizeof chave, ci->imdb, ci->temporada, ci->episodio);
    prog_remover(chave);
    // As mesmas tres fontes de "Tirar de Continuar assistindo": quem
    // marcou como visto tambem nao quer o card de retomada de volta
    // no proximo ciclo.
    // Em fio (fioTirarRemoto): o DELETE do Trakt e uma chamada de rede por
    // pausa (ate 20 s cada) e o syncprog e RPC; nenhum pode parar o desenho.
    { TirarRemoto *tr = (TirarRemoto *)malloc(sizeof *tr);
      if (tr) {
        snprintf(tr->imdb, sizeof tr->imdb, "%s", ci->imdb);
        snprintf(tr->chave, sizeof tr->chave, "%s", chave);
        tr->ocultar = 0;   // marcar como visto NAO esconde a serie no Trakt
        tirarRemotoEmFio(tr);
      } }
    simkl_playback_remover(ci->imdb);
    // O CARIMBO DE "TIRAR DE CONTINUAR" (#244). Sem ele a proxima passada
    // readmitia o item pelo /sync/playback que o servidor ainda devolvia (ou
    // por uma pausa que o DELETE nao alcancou), so sem a barra.
    prog_marcar_removido(ci->imdb);
    // E O CARD SAI DA FILEIRA NA HORA (#244): zerar a barra deixava os cards da
    // obra ali, "marca todos mas nao remove nenhum". Mesma remocao do "Tirar".
    // Depois de zerar: tirar desloca a janela e `atual` deixaria de valer.
    cat_zerar_progresso(atual);
    { char obra[sizeof ci->imdb];   // `ci` aponta para o bloco que a poda desloca
      snprintf(obra, sizeof obra, "%s", ci->imdb);
      cat_tirar_continuar(obra); }
  }
}

// A forma da linha `i` no tamanho escolhido nela.
static int estTipo(int i) {
  int j;
  if (i < 0 || i >= nEstilos) return -1;
  j = estTam[i];
  if (j < 0 || j >= estLin[i].n) j = 0;
  return estLin[i].tipos[j];
}
// O passo do menu: grava a forma e a ordem em foco na hora (a home remonta pela
// revisao de fileiras.c e a fileira mostra o resultado); o setter nao faz nada
// quando o valor nao mudou.
static void estAoVivo(void) {
  sync_proteger_ajustes_locais();
  if (estSel >= 0 && estSel < nEstilos) fil_definir_tipo(filChave, estTipo(estSel));
  if (ordemLinha && ordemSel != fil_ordem(filChave)) fil_definir_ordem(filChave, ordemSel);
  if (palcoLinha && palcoSel != fil_palco(filChave)) fil_definir_palco(filChave, palcoSel);
  estVivo = 1;
}
// Voltar / clique fora / menu fechado por outro caminho: o que valia ao abrir.
static void estRestaurar(void) {
  if (socialEstiloTv()) { ajustes_previa_amigos_estilo(-1, 0); return; }
  if (gradeTv()) { fil_previa_estilo(NULL, 0, 0, 0); return; }
  if (!estVivo) return;
  estVivo = 0;
  fil_definir_tipo(filChave, estOrigTipo);
  if (ordemLinha) fil_definir_ordem(filChave, estOrigOrdem);
  if (palcoLinha) fil_definir_palco(filChave, palcoOrig);
}
// OK: o que esta na fileira fica.
static void aplicarEstilo(void) {
  estAoVivo();
  estVivo = 0;
  aberto = 0;
}

// "MAIS ESTILOS" (ufo31): UMA LINHA POR FORMA; os tamanhos da mesma forma (4:3 e
// Pôster grande em P, M e G) saem do seletor "Tamanho do cartão", e nao de
// linhas repetidas. A ordem e a da prancha; Automático e Cartaz com ficha, que
// ela nao mostra, ficam no fim.
static const struct { int tipo; const char *icone; } LISTA_M9[] = {
  { FIL_TIPO_DESTAQUE_QUADRADO, "aj_rows-3" },
  { FIL_TIPO_TOP10,             "aj_list-ordered" },
  { FIL_TIPO_LINHA_TEMPO,       "aj_chart-gantt" },
  { FIL_TIPO_PALCO,             "aj_rectangle-horizontal" },
  { FIL_TIPO_POSTER_GRANDE,     "aj_rectangle-vertical" },
  { FIL_TIPO_HEROI,             "aj_panel-top" },
  { FIL_TIPO_HEROI_DIVIDIDO,    "aj_columns-2" },
  { FIL_TIPO_FICHA,             "aj_id-card" },
  { FIL_TIPO_AUTO,              "aj_wand-sparkles" },
};
#define LISTA_M9_N ((int)(sizeof LISTA_M9 / sizeof LISTA_M9[0]))
// A linha de estilos (fileiras.c) que tem `tipo`; NULL se esta fileira nao a oferece.
static const FilEstiloLinha *gradeLinhaDe(int tipo) {
  for (int i = 0; i < nEstilos; i++)
    for (int j = 0; j < estLin[i].n; j++) if (estLin[i].tipos[j] == tipo) return &estLin[i];
  return NULL;
}
static int gradeAceitos(const FilEstiloLinha *l) {
  int n = 0;
  for (int j = 0; j < l->n; j++) n += gradeAceita(l->tipos[j]);
  return n;
}
// O tipo desta linha no tamanho do seletor (o maior aceito que nao passe dele).
static int gradeVariante(const FilEstiloLinha *l) {
  int tipo = -1;
  for (int j = 0; j < l->n; j++)
    if (gradeAceita(l->tipos[j]) && (tipo < 0 || j <= gradeTam)) tipo = l->tipos[j];
  return tipo;
}
// Quando o tamanho ja e uma variante da forma, a escala da fileira fica na padrao:
// senao o G do seletor contaria duas vezes.
static int gradeEscala(void) {
  const FilEstiloLinha *l = gradeIndice(gradeTipo) == EST_MAIS ? gradeLinhaDe(gradeTipo) : NULL;
  return l && gradeAceitos(l) > 1 ? FIL_TAM_PADRAO : gradeTam;
}
static void gradePrever(void) {
  fil_previa_estilo(filChave, gradeTipo, gradeEscala(), 0);
}
static int gradeListaTipo(int pos, const char **nome, const char **icone, int *total) {
  int n = 0, tipo = -1;
  for (int i = 0; i < LISTA_M9_N; ++i) {
    const FilEstiloLinha *l = gradeLinhaDe(LISTA_M9[i].tipo);
    if (!l || gradeAceitos(l) < 1) continue;
    if (n++ == pos) {
      tipo = gradeVariante(l);
      if (nome) *nome = l->rotulo;
      if (icone) *icone = LISTA_M9[i].icone;
    }
  }
  if (total) *total = n;
  return tipo;
}
// A posicao na lista da forma que contem `tipo`, ou -1.
static int gradeListaPos(int tipo) {
  int total;
  gradeListaTipo(0, NULL, NULL, &total);
  for (int i = 0; i < total; ++i)
    if (gradeLinhaDe(gradeListaTipo(i, NULL, NULL, NULL)) == gradeLinhaDe(tipo)) return i;
  return -1;
}
static void gradeSalvar(void) {
  gradePrever();
  sync_proteger_ajustes_locais();
  fil_previa_estilo(filChave, gradeTipo, gradeEscala(), 1);
  aberto = 0;
}

static void gradeTecla(int k) {
  if (socialEstiloTv()) {
    if (k == SDLK_UP && socialFoco > 0) {
      socialFoco--;
      ajustes_previa_amigos_estilo(socialFoco, 0);
    } else if (k == SDLK_DOWN && socialFoco < 2) {
      socialFoco++;
      ajustes_previa_amigos_estilo(socialFoco, 0);
    } else if (teclaOk(k)) {
      sync_proteger_ajustes_locais();
      ajustes_previa_amigos_estilo(socialFoco, 1);
      aberto = 0;
    }
    return;
  }
  const int maxTam = ajustes_home_layout() == HOME_LAYOUT_DINAMICA ? FIL_TAM_GRANDE : FIL_TAM_PADRAO;
  if (gradeMais) {
    int total, tipo;
    gradeListaTipo(gradeLista, NULL, NULL, &total);
    if (k == SDLK_UP || k == SDLK_DOWN) {
      gradeLista = (int)anim_clamp(gradeLista + (k == SDLK_UP ? -1 : 1), 0, total - 1);
    } else if (k == SDLK_LEFT || k == SDLK_RIGHT) {
      gradeTam = (int)anim_clamp(gradeTam + (k == SDLK_LEFT ? -1 : 1), 0, maxTam);
    } else if (!teclaOk(k)) return;
    tipo = gradeListaTipo(gradeLista, NULL, NULL, NULL);
    if (tipo < 0) return;
    gradeTipo = tipo;
    if (teclaOk(k)) gradeSalvar(); else gradePrever();
    return;
  }
  if (teclaOk(k)) {
    if (gradeFoco == EST_MAIS) {
      int total;
      gradeListaTipo(0, NULL, NULL, &total);
      if (!total) return;
      gradeMais = 1;
      gradeLista = gradeListaPos(gradeTipo);
      if (gradeLista < 0) gradeLista = 0;
      gradeTipo = gradeListaTipo(gradeLista, NULL, NULL, NULL);
      gradePrever();
    } else {
      if (gradeFoco < EST_CELULAS) gradeTipo = gradeTipos[gradeFoco];
      gradeSalvar();
    }
    return;
  }
  int prox = gradeFoco;
  const int ultimoTam = EST_TAMANHO + maxTam;
  int horizontal = 0;
  if (k == SDLK_LEFT || k == SDLK_RIGHT) {
    horizontal = 1;
    const int passo = k == SDLK_LEFT ? -1 : 1;
    if (prox < EST_CELULAS) {
      int lo = (prox / 3) * 3, hi = lo + 2;
      do { prox += passo; } while (prox >= lo && prox <= hi && !gradeAceita(gradeTipos[prox]));
      if (prox < lo || prox > hi) return;
    } else if (prox == EST_MAIS && passo < 0) prox = ultimoTam;
    else {
      if (prox == 7 && ultimoTam == 7 && passo > 0) prox = EST_MAIS;
      else prox += passo;
      if (prox < EST_TAMANHO || prox > EST_MAIS) return;
    }
  } else if (k == SDLK_DOWN && prox < 3) {
    prox += 3;
    // TXZTE/Mo9Ef: uma celula travada nunca recebe o foco nem a previa — a
    // descida atravessa para a linha de tamanho (e a previa so muda na
    // horizontal ou quando a descida acerta uma celula valida).
    if (!gradeAceita(gradeTipos[prox])) prox = EST_TAMANHO + gradeTam;
  } else if (k == SDLK_DOWN && prox < EST_CELULAS) prox = prox == 5 ? EST_MAIS : EST_TAMANHO + gradeTam;
  else if (k == SDLK_UP && prox >= EST_TAMANHO) prox = prox == EST_MAIS ? 5 : 3;
  else if (k == SDLK_UP && prox >= 3) prox -= 3;
  else return;
  gradeFoco = prox;
  if (prox < EST_CELULAS) {
    // TXZTE/Mo9Ef: so a horizontal (ou o OK) atualiza a previa — a descida
    // pela grade passa pelas celulas sem repintar a fileira de baixo.
    if (horizontal) gradeTipo = gradeTipos[prox];
  } else if (prox < EST_MAIS) gradeTam = prox - EST_TAMANHO;
  gradePrever();
}

// MARCAR/DESMARCAR NO HISTORICO DA CONTA (o corpo de OP_ASSISTIDO, e tambem o
// passo de historico do "Ja assisti" da recomendacao: `soMarcar` nunca desmarca).
static void iniciarAssistido(int atual, const CatItem *ci, int soMarcar) {
      intencao = soMarcar ? 1 : (historicoDe(ci) == 1 ? 0 : 1);
      if (intencao) { printf("[visto] marcado por menu-manual pos=0 dur=0 assistido=0s id=%s\n", ci->imdb); fflush(stdout); }
      opItem = *ci; opTinhaRetomada = ci->progresso > 0 || ci->restanteMin > 0;
      snprintf(operacaoImdb, sizeof operacaoImdb, "%s", ci->imdb);
      operacao = CTX_OP_HISTORICO;
      opSimkl = 0;
      avisoOp = NULL;
      espelhoAplicado = 0;
      estadoOperacao = CTX_PENDENTE;
      // SIMKL E CONTA NUVIO, em fio (visto.c), com ou sem Trakt. Antes daqui
      // so havia o Trakt, e sem ele esta acao era "[trakt] historico recusado:
      // Trakt desligado" e CTX_FALHA — o "sem o traktv nao ta dando o watched"
      // do dono. As temporadas vao junto porque desmarcar serie no Simkl sem
      // elas apagaria a serie da biblioteca de la (ver simkl.c).
      int marcouAgora = intencao && historicoDe(ci) != 1;
      visto_titulo(ci->imdb, ci->tipo, ci->temporadas, ci->nTemporadas, intencao,
                   visto_destinos());
      if (marcouAgora && strcmp(ci->tipo, "series") && diariofontes_marcar_manual) {
        int ano = diariofontes_ano ? diariofontes_ano(ci->meta) : 0;
        diariofontes_marcar_manual(ci->imdb, ci->tipo[0] ? ci->tipo : "movie",
                                   0, 0, ci->titulo, ano, ci->poster);
      }
      { // Local intent is durable; failed destinations retry in sync.
        // SEM TRAKT NAO HA RESPOSTA A ESPERAR (o mesmo raciocinio do "+" na
        // Lista do Nuvio, acima): o local e a verdade desta TV, aplicado agora,
        // e a conta o devolve no proximo pull (sync.c aplica os vistos da
        // conta justamente quando o Trakt esta desligado).
        espelharAssistido(atual, ci, intencao);
        estadoOperacao = CTX_CONFIRMADA;
        espelhoAplicado = 1;
        desc_remontar_fileiras();
        anunciarAssistido(intencao);
      }
}

// Desfazer do mix: a ordem de antes volta com o mesmo embaralhar.
extern __attribute__((weak)) void senseui_ilha_feito(const char *txt);
static void desfazerEmbaralhar(const void *ctx) {
  const char *chave = ctx;
  if (sensefileira_desfazer(chave)) home_fm1_iniciar(chave);
}

static int pediuAbrirPainel;
int ctx_pediu_abrir_painel(void) { int v = pediuAbrirPainel; pediuAbrirPainel = 0; return v; }
static void aplicar(void) {
  int atual = indiceAtual();
  const CatItem *ci = itemAtual();
  int acao;
  if (foco < 0 || foco >= nOps) return;
  acao = ops[foco].acao;
  if (acao == OP_P_ABRIR) { pediuAbrirPainel = 1; aberto = 0; pagina = 0; return; }
  if (doItemLista) {
    if (acao == OP_L_ITEM_ABRIR)        itemListaAcao = CTX_ITEM_LISTA_ABRIR;
    else if (acao == OP_L_ITEM_MOVER)   itemListaAcao = CTX_ITEM_LISTA_MOVER;
    else if (acao == OP_L_ITEM_NOTA)    itemListaAcao = CTX_ITEM_LISTA_NOTA;
    else if (acao == OP_L_ITEM_REMOVER) itemListaAcao = CTX_ITEM_LISTA_REMOVER;
    aberto = 0;
    return;
  }
  if (sensefileira_eh(filChave) && (acao == OP_SENSE_REGENERAR ||
      acao == OP_SENSE_AUTO_DIARIO || acao == OP_SENSE_REMOVER)) {
    senseAviso = NULL;
    if (acao == OP_SENSE_AUTO_DIARIO) {
      if (sensefileira_auto_diario_alternar(filChave) < 0)
        senseAviso = "Não foi possível salvar";
      montar();
    } else {
      int ok = acao == OP_SENSE_REMOVER ? sensefileira_remover(filChave)
                                         : sensefileira_regenerar(filChave);
      if (ok) {
        filAlterou = 1; aberto = 0;
        if (acao == OP_SENSE_REGENERAR) {
          // EI-18: os cartazes embaralham (F-M1) e a ilha oferece a volta.
          IlhaAcao a;
          home_fm1_iniciar(filChave);
          memset(&a, 0, sizeof a);
          a.icone = "aj_shuffle";
          a.frase = i18n("Mix embaralhado");
          a.desfeito = i18n("Ordem restaurada");
          a.tipo = ILHA_ACENTO;
          a.desfazer = desfazerEmbaralhar;
          a.ctx = filChave;
          a.ctxN = strlen(filChave) + 1;
          ilha_acao_prazo(10000u);   // F-02: a volta fica 10 s a mao
          ilhaacao_feita(&a);
          // F-46/F-02: na TV o Feito mora na pilula do relogio, e Cima + OK desfaz direto.
          if (layout_tv_ativo() && senseui_ilha_feito && ilhaacao_tem_desfazer()) {
            ilha_retirar(ILHA_ACAO_CHAVE);
            senseui_ilha_feito(i18n("Fileira renovada"));
          }
        }
      } else senseAviso = "Não foi possível atualizar";
    }
    return;
  }
  if (doLista && doFil) {
    if (acao == OP_ESTILO) {
      // "Estilo da fileira": segue para a pagina de formas, no mesmo modal.
      memcpy(opsSai, ops, sizeof opsSai);
      nOpsSai = nOps; focoSai = foco; opsSaiA = 1.0f; filSai = 1;
      doLista = 0; doFil = 0; soFileira = 1;
      pagina = 1; estFoco = -1;
      memset(estAnim, 0, sizeof estAnim);
      montar(); return;
    }
    if (acao == OP_F_FIXAR) {
      const ColFolder *pf = cf_buscar_pasta_qualificada(filPastaId);
      if (pf) cf_alternar(pf);
      filAlterou = 1;
      // Tirar da Home some com a fileira fixada; nada mais a fazer aqui.
      if (!cf_fixada(filPastaId)) { aberto = 0; return; }
      montar();
    } else if (acao == OP_F_SUBIR || acao == OP_F_DESCER) {
      if (homefil_mover(filChave, acao == OP_F_SUBIR ? -1 : 1)) filAlterou = 1;
    } else if (acao == OP_F_VISTOS) {
      ov_alternar(filChave); filAlterou = 1; montar();
    } else if (acao == OP_F_ORDEM) {
      if (fil_definir_ordem(filChave, (fil_ordem(filChave) + 1) % FIL_ORD_ALEATORIA)) filAlterou = 1;
      montar();
    } else if (acao == OP_F_OCULTAR) {
      if (homefil_ocultar(filChave)) filAlterou = 1;
      aberto = 0;
    }
    return;
  }
  if (doLista) {
    if (acao == OP_L_ABRIR) { listaPedida = 1; aberto = 0; }
    else if (acao == OP_L_FIXAR) { lst_alternar_fixada(&lista); listaAlterou = 1; montar(); }
    else if (acao == OP_L_HOME) { lst_alternar_home(&lista); listaAlterou = 1; montar(); }
    else if (acao == OP_L_COMPARTILHAR) { listaCompartilhar = 1; aberto = 0; }
    else if (acao == OP_L_OPCOES) { listaOpcoes = 1; aberto = 0; }
    return;
  }
  if (acao == OP_ESTILO) {
    memcpy(opsSai, ops, sizeof opsSai);
    nOpsSai = nOps; focoSai = foco; opsSaiA = 1.0f; filSai = 0;
    pagina = 1; estFoco = -1; estPag = 0.0f; estSaindo = 0;
    memset(estAnim, 0, sizeof estAnim);
    montar();
    estAncorar(0.0f);
    return;
  }
  if (acao == OP_F_MENU) {
    int vIdx = idx, vDisp = dispensarOp;
    char ch[sizeof filChave], ti[sizeof filTitulo];
    snprintf(ch, sizeof ch, "%s", filChave); snprintf(ti, sizeof ti, "%s", filTitulo);
    const char *pid = !strncmp(ch, "colpin_", 7) ? ch + 7 : "";
    int orig = fil_origem_de(ch);
    int comVistos = orig == FIL_ORIGEM_CATALOGO || orig == FIL_ORIGEM_SERVIDOR ||
                    !strcmp(ch, "library") || !strncmp(ch, "colpin_", 7);
    ctx_abrir_filmenu(ch, ti, pid, comVistos);
    filVoltaIdx = vIdx;
    filVoltaDisp = vDisp;
    return;
  }
  if (!ci) return;
  if (acao == OP_ADD_LISTA) {
    pagina = 3; foco = 0; opsScroll = 0.0f; pickIni = 0; lst_minhas_pedir();
    montar(); return;
  }
  if (acao >= OP_PICK_LISTA && acao < OP_PICK_LISTA + CTX_PICK_MAX) {
    LstLista l;
    if (lst_minha(pickIni + acao - OP_PICK_LISTA, &l) && lstesc_adicionar_titulo(ci, &l)) {
      aberto = 0; pagina = 0;
    }
    return;
  }
  if (acao == 0) return;
  if (acao >= OP_EXTRA && acao < OP_EXTRA + nExtras) {
    int k = acao - OP_EXTRA;
    if (extras[k].juntaAssistido && assistidoPossivel(ci, indiceAtual()) &&
        historicoDe(ci) != 1) {
      // "JA ASSISTI": primeiro o historico da conta (so marca). A extra sai
      // quando ele confirma — agora, sem Trakt, ou em ctx_atualizar com o 2xx.
      if (estadoOperacao == CTX_PENDENTE) return;
      iniciarAssistido(indiceAtual(), ci, 1);
      if (estadoOperacao == CTX_PENDENTE) { pendExtra = k; montar(); return; }
      if (estadoOperacao == CTX_FALHA) { montar(); return; }
    }
    // A EXTRA QUE NAO SE DESFAZ (remover amigo) passa pela mesma pagina de
    // confirmacao de "Tirar de Continuar assistindo", com o foco em Cancelar.
    if (extras[k].confirmar && pagina != 2) {
      pagina = 2; confFoco = 1; confExtra = k;
      confAnim[0] = confAnim[1] = 0.0f;
      return;
    }
    extraPedido = k;
    confExtra = -1;
    pagina = 0;
    aberto = 0;
    return;
  }
  // SO A ESPERA BLOQUEIA, e nao "ja houve uma operacao".
  //
  // A guarda antiga era `operacao != CTX_OP_NENHUMA && estado != FALHA`, e
  // como `operacao` nunca volta a NENHUMA enquanto o modal esta aberto, a
  // PRIMEIRA acao confirmada trancava todas as outras: depois de adicionar a
  // biblioteca, "Desmarcar como assistido" no mesmo modal simplesmente nao
  // fazia nada. Era preciso fechar e reabrir, e ninguem adivinha isso.
  //
  // Enquanto a requisicao esta no ar continua valendo esperar: duas escritas
  // simultaneas na mesma superficie e que nao podem acontecer.
  if (estadoOperacao == CTX_PENDENTE) return;
  // Tirar so depois da confirmacao: o primeiro OK abre a pagina 2, e e ela
  // que chama aplicar() de novo, com a pagina ainda em 2. No menu dentro da
  // linha da Dock (D2-05) nao ha pagina de confirmacao: o titulo fica nos Salvos.
  if (acao == OP_TIRAR_CONTINUAR && pagina != 2 && !modoInline()) {
    pagina = 2; confFoco = 1;
    confAnim[0] = confAnim[1] = 0.0f;
    return;
  }
  switch (acao) {
    case OP_LISTA:
      // Captura a intencao ANTES de qualquer escrita. O mesmo valor segue para
      // o POST e so chega ao espelho local depois de uma resposta 2xx.
      intencao = !tituloSalvo(ci);
      // Primeira vez: a ilha pergunta onde o + salva; o menu sai e o titulo e
      // gravado depois da resposta (ilhasalvar.c).
      if (ilhasalvar_perguntar(ci, intencao)) { aberto = 0; return; }
      snprintf(operacaoImdb, sizeof operacaoImdb, "%s", ci->imdb);
      operacao = CTX_OP_LISTA;
      opItem = *ci;
      fecharAoConfirmar = doBibCartaz || (doPainel && !intencao);
      opSimkl = 0;
      avisoOp = NULL;
      espelhoAplicado = 0;
      estadoOperacao = CTX_PENDENTE;
      avisoAdiado = 0;
      // LOCAL PRIMEIRO E SEMPRE. E sincrono e nao pode falhar por rede, entao
      // acontece fora do jogo de estados abaixo; ver salvos.h para por que ele
      // e o unico destino que sobrevive ao fechamento do app.
      salvos_definir(ci, intencao);
      atividade_salvo(ci, intencao);   // ev=salvo para o Social (atividade.h)

      // O provedor remoto entra na fila duravel da ilha. O menu nao espera a
      // rede: a intencao final fica gravada localmente e a fila serializa a
      // confirmacao/remocao na conta certa, inclusive sobre uma retomada em
      // andamento. A fila precisa existir antes do aviso para que o Desfazer
      // carregue a autoria desta mesma tentativa.
      { int remoto = ilhasalvar_remoto_fila(ci, intencao);
        if (!remoto) avisoOp = simkl_aviso_sem_vinculo(ajustes_salvos_no_simkl());
      }
      ilhasalvar_aviso(ci, intencao);  // voo da capa + "Salvo em ..." / "Removido da lista"
      estadoOperacao = CTX_CONFIRMADA;
      espelhoAplicado = 1;
      cat_definir_na_lista(atual, intencao);
      cat_definir_na_lista_imdb(operacaoImdb, intencao);
      desc_remontar_fileiras();
      if (fecharAoConfirmar) { aberto = 0; fecharAoConfirmar = 0; }
      montar();
      break;
    case OP_REWATCH:
      rewatchui_abrir(ci,RW_ORIGEM_CONTINUAR,0,0);
      aberto=0;
      break;
    case OP_ASSISTIDO:
      iniciarAssistido(atual, ci, 0);
      if (doBibCartaz && estadoOperacao != CTX_PENDENTE) aberto = 0;
      montar();
      break;
    case OP_CATEGORIA:
      snprintf(pedCategoriaImdb, sizeof pedCategoriaImdb, "%s", ci->imdb);
      aberto = 0;
      break;
    case OP_RECOMENDAR:
      // FECHA ESTE MODAL E ABRE O COMPARTILHADO. O menu do cartaz falou de um
      // INDICE da home; dali em diante quem manda e uma copia do CatItem, pela
      // mesma razao que salvospainel.c copia: o vetor do catalogo troca de
      // bloco a cada republicacao da descoberta.
      if (recenviar_abrir(ci) || doBibCartaz) aberto = 0;
      break;
    case OP_DESKTOP_PLAY:
    case OP_DESKTOP_TRAILER:
    case OP_DESKTOP_COPY:
#ifdef NV_DESKTOP_UI
      if(acao==OP_DESKTOP_COPY) {
        char link[192];snprintf(link,sizeof link,"https://www.imdb.com/title/%s/",ci->imdb);
        SDL_SetClipboardText(link);
      } else { desktopIndex=atual;desktopAction=acao==OP_DESKTOP_PLAY?1:2; }
#endif
      aberto=0;break;
    case OP_DETALHES:
#ifdef NV_DESKTOP_UI
      if(layout_desktop_ativo()) { desktopIndex=atual;desktopAction=0; } else
#endif
      home_pedir_abrir();
      aberto = 0;
      pagina = 0;
      break;
    case OP_TRAVA:
      if (travaui_abrir(ci, atual)) aberto = 0;
      break;
    case OP_DISPENSAR:
      home_retomar_dispensar();
      aberto = 0;
      pagina = 0;
      break;
    case OP_TIRAR_CONTINUAR: {
      int temp = ci->temporada, ep = ci->episodio;
      if (doPainel && !temp && !ep && (copiaPainel.temporada || copiaPainel.episodio)) {
        temp = copiaPainel.temporada;
        ep = copiaPainel.episodio;
      }
      tirarContinuarAgora(atual, ci, temp, ep, "Removido de Continuar assistindo");
      aberto = 0;
      pagina = 0;
      break;
    }
    case OP_MAIS_ASSIM: {
      if ((perfil_ajustes_travados && perfil_ajustes_travados(perfis_ativo())) ||
          !(farolsinal_recomendar && farolsinal_recomendar())) {
        aberto = 0; pagina = 0; opsScroll = 0.0f; break;
      }
      {
        CatItem item = *ci;
        if (farolsinal_mais_assim) farolsinal_mais_assim(&item);
      }
      ilha_avisar("farol-gosto", ILHA_OK, "check", i18n(FT_ANOTADO), 4000u, 0);
      aberto = 0;
      pagina = 0;
      opsScroll = 0.0f;
      break;
    }
    case OP_NAO_E_PARA_MIM: {
      static CatItem recusaUndo;
      IlhaAcao a;
      if ((perfil_ajustes_travados && perfil_ajustes_travados(perfis_ativo())) ||
          !(farolsinal_recomendar && farolsinal_recomendar())) {
        aberto = 0; pagina = 0; opsScroll = 0.0f; break;
      }
      recusaUndo = *ci;
      if (farolsinal_recusar) farolsinal_recusar(&recusaUndo);
      if (farol_recusar_titulo) farol_recusar_titulo(recusaUndo.imdb);
      memset(&a, 0, sizeof a);
      a.icone = "aj_x";
      a.frase = i18n(FT_NAO_MOSTRO_MAIS);
      a.titulo = recusaUndo.titulo;
      a.thumb = recusaUndo.poster;
      a.arte = recusaUndo.backdrop;
      a.tipo = ILHA_INFO;
      a.desfazer = desfazerNaoEParaMim;
      a.ctx = &recusaUndo;
      a.ctxN = sizeof recusaUndo;
      ilhaacao_feita(&a);
      aberto = 0;
      pagina = 0;
      opsScroll = 0.0f;
      break;
    }
    case OP_COMPARAR_COM:
      ctx_comparar_somar(atual, ci);
      aberto = 0;
      pagina = 0;
      break;
    case OP_COMPARAR_LIMPAR:
      ctx_comparar_limpar();
      aberto = 0;
      pagina = 0;
      opsScroll = 0.0f;
      break;
  }
}

static void tirarContinuarAgora(int catIdx, const CatItem *ci, int tempOverride, int epOverride,
                                const char *fraseIlha) {
  if (!ci) return;
  TirarRemoto *tr = (TirarRemoto *)calloc(1, sizeof *tr);
  char imdb[sizeof ci->imdb];
  int temp = tempOverride, ep = epOverride;
  char tit[sizeof ci->titulo];
  snprintf(imdb, sizeof imdb, "%s", ci->imdb);
  snprintf(tit, sizeof tit, "%s", ci->titulo);
  if (catIdx >= 0) cat_zerar_progresso(catIdx);
  desc_tirar_continuar(imdb, temp, ep);
  prog_ocultar_continuar(imdb);
  if (tr) {
    snprintf(tr->imdb, sizeof tr->imdb, "%s", imdb);
    prog_chave(tr->chave, sizeof tr->chave, imdb, temp, ep);
    tr->ocultar = 1;
    tirarRemotoEmFio(tr);
  }
  simkl_playback_remover(imdb);
  if (fraseIlha && fraseIlha[0]) {
    IlhaAcao a;
    memset(&a, 0, sizeof a);
    a.icone = "aj_x";
    a.frase = i18n(fraseIlha);
    a.titulo = tit;
    a.tipo = ILHA_INFO;
    ilhaacao_feita(&a);
  }
}

static void eventoCorpo(const SDL_Event *e) {
  int k;
  if (!aberto) return;
  if (f06Ativo) {
    if (!e) return;
    if (f06P6.armado && e->type == SDL_KEYDOWN && !e->key.repeat) {
      SDL_Keycode bk = e->key.keysym.sym;
      if (bk == SDLK_AC_BACK || bk == SDLK_ESCAPE || bk == SDLK_BACKSPACE ||
          (int)e->key.keysym.scancode == NV_SCANCODE_BACK) {
        modal21_p6_resetar(&f06P6);
        return;
      }
    }
    int acaoAtivar = 0, acaoVoltar = 0;
    int consumido = modal21_p5_evento(&f06P5, e, &acaoAtivar, &acaoVoltar);
    if (acaoVoltar || f06P5.estado == M21_FECHADO || (consumido && f06P5.estado == M21_FECHANDO)) {
      f06Ativo = 0;
      aberto = 0;
      modal21_p6_resetar(&f06P6);
      return;
    }
    if (consumido && !acaoAtivar) return;
    if (e->type != SDL_KEYDOWN) {
      modal21_p6_evento(&f06P6, e, SDL_GetTicks());
      return;
    }
    k = e->key.keysym.sym;
    if (k == SDLK_LEFT || k == SDLK_UP) {
      f06Foco = 0;
      modal21_p6_foco(&f06P6, 0);
      return;
    }
    if (k == SDLK_RIGHT || k == SDLK_DOWN) {
      f06Foco = 1;
      modal21_p6_foco(&f06P6, 1);
      return;
    }
    if (f06Foco == 0 && acaoAtivar) {
      reprodPedido = f06Indice;
      f06Ativo = 0;
      aberto = 0;
      modal21_p5_fechar(&f06P5);
      return;
    }
    if (f06Foco == 1 && acaoAtivar) {
      int ev = modal21_p6_evento(&f06P6, e, SDL_GetTicks());
      if (ev == MODAL21_P6_CONFIRMOU) {
        const CatItem *ci = (f06Indice >= 0 && cat_item(f06Indice)) ? cat_item(f06Indice) : &f06Item;
        tirarContinuarAgora(f06Indice, ci, f06Item.temporada, f06Item.episodio, "Removido da fileira");
        f06Ativo = 0;
        aberto = 0;
        modal21_p5_fechar(&f06P5);
      }
      return;
    }
    return;
  }
  // A SOLTURA VEM POR AQUI TAMBEM, e nao so pelo SDL_AddEventWatch de
  // observarHold: com o modal aberto, app.c entrega o evento a esta funcao e
  // nao ha garantia de que o watch tenha visto o mesmo KEYUP (as teclas
  // injetadas de /tmp/nuvio-key, por exemplo, nao passam pela fila do SDL).
  // Sem esta linha a marca nunca cairia por esse caminho e o modal ficaria
  // surdo ao OK.
  if (e->type == SDL_KEYUP && teclaOk(e->key.keysym.sym)) esperandoSoltura = 0;
  if (e->type != SDL_KEYDOWN) return;
  k = e->key.keysym.sym;
  // Repeticao automatica NUNCA e uma segunda escolha: quem quer clicar duas
  // vezes solta e aperta de novo.
  if (e->key.repeat && teclaOk(k)) return;
  if (esperandoSoltura && teclaOk(k)) return;
  if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE ||
      e->key.keysym.scancode == NV_SCANCODE_BACK) {
    // Da pagina de estilos, Voltar volta ao menu do titulo — com o foco na
    // entrada de onde a pessoa veio. Sem titulo por tras (colecao), fecha.
    // Voltar CANCELA: devolve a forma e a ordem de quando abriu.
    if (pagina == 1 && gradeTv() && gradeMais) { gradeMais = 0; gradeFoco = EST_MAIS; return; }
    if (pagina == 1) estRestaurar();
    if (pagina == 2) { pagina = 0; confExtra = -1; return; }   // Voltar = Cancelar
    // Da escolha de lista, Voltar volta ao menu, com o foco na entrada de onde veio.
    if (pagina == 3 && soListas) { aberto = 0; pagina = 0; soListas = 0; return; }
    if (pagina == 3) {
      pagina = 0; opsScroll = 0.0f; montar();
      for (foco = 0; foco < nOps && ops[foco].acao != OP_ADD_LISTA; foco++) {}
      if (foco >= nOps) foco = 0;
      return;
    }
    if (pagina == 1 && !soFileira) {
      pagina = 0; opsScroll = 0.0f; montar(); estSaindo = 1;
      for (foco = 0; foco < nOps && ops[foco].acao != OP_ESTILO; foco++) {}
      if (foco >= nOps) foco = 0;
      return;
    }
    if (doFil && filVoltaIdx >= 0) {
      int vIdx = filVoltaIdx, vDisp = filVoltaDisp;
      filVoltaIdx = -1; filVoltaDisp = 0;
      doFil = 0; doLista = 0; filPastaId[0] = 0;
      idx = vIdx; dispensarOp = vDisp;
      pagina = 0; opsScroll = 0.0f;
      montar();
      for (foco = 0; foco < nOps && ops[foco].acao != OP_F_MENU; foco++) {}
      if (foco >= nOps) foco = 0;
      return;
    }
    aberto = 0; return;
  }
  // CONFIRMACAO: OK em confFoco 0 tira, em 1 cancela. Na folha da ilha os botoes
  // ficam lado a lado, com "Cancelar" a esquerda (d2iZiJ); na pagina do menu da
  // Home ficam empilhados, com "Tirar" em cima (YBbhc).
  if (pagina == 2) {
    if (confNoMenu()) {
      if (k == SDLK_LEFT || k == SDLK_UP)    { confFoco = 0; return; }
      if (k == SDLK_RIGHT || k == SDLK_DOWN) { confFoco = 1; return; }
    } else {
      if (k == SDLK_LEFT)  { confFoco = 1; return; }
      if (k == SDLK_RIGHT) { confFoco = 0; return; }
    }
    if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
      if (confFoco == 0) aplicar(); else { pagina = 0; confExtra = -1; }
    }
    return;
  }
  // Pagina de estilos: cima/baixo trocam a forma, esquerda/direita o tamanho
  // (so nas linhas que tem tamanhos) e, nas linhas extras (ordem da colecao,
  // fundo do Palco), o valor delas. Cada passo ja vale na fileira; OK fica,
  // Voltar desfaz.
  if (pagina == 1 && gradeTv()) { gradeTecla(k); return; }
  if (pagina == 1) {
    int extras = (ordemLinha ? 1 : 0) + (palcoLinha ? 1 : 0);
    if (k == SDLK_UP)   { if (estFoco > 0) estFoco--; if (estFoco < nEstilos) estSel = estFoco; estAoVivo(); return; }
    if (k == SDLK_DOWN) { if (estFoco + 1 < nEstilos + extras) estFoco++; if (estFoco < nEstilos) estSel = estFoco; estAoVivo(); return; }
    if (ordemLinha && estFoco == nEstilos) {
      if (k == SDLK_LEFT)  { if (ordemSel > 0) ordemSel--; estAoVivo(); return; }
      if (k == SDLK_RIGHT) { if (ordemSel + 1 < FIL_ORD_N) ordemSel++; estAoVivo(); return; }
    }
    if (palcoLinha && estFoco == nEstilos + (ordemLinha ? 1 : 0)) {
      if (k == SDLK_LEFT)  { if (palcoSel > PALCO_PADRAO) palcoSel--; estAoVivo(); return; }
      if (k == SDLK_RIGHT) { if (palcoSel + 1 < PALCO_N) palcoSel++; estAoVivo(); return; }
    }
    if (estFoco >= 0 && estFoco < nEstilos && estLin[estFoco].n > 1) {
      if (k == SDLK_LEFT)  { if (estTam[estFoco] > 0) estTam[estFoco]--; estAoVivo(); return; }
      if (k == SDLK_RIGHT) { if (estTam[estFoco] + 1 < estLin[estFoco].n) estTam[estFoco]++; estAoVivo(); return; }
    }
    if (teclaOk(k)) aplicarEstilo();
    return;
  }
  // Enquanto a requisicao esta no ar, OK nao repete a escrita. O foco continua
  // sendo o do modal e Voltar sempre pode cancelar a espera visual.
  //
  // DEPOIS que ela termina, o OK volta a ser OK. Antes ele virava "fechar" —
  // o modal ficava com os botoes na tela, respondendo ao foco, e o unico
  // efeito de aperta-los era sumir. Somado a guarda de aplicar() logo acima,
  // era a metade visivel do "nao faz nada" no botao de desmarcar.
  if (operacao != CTX_OP_NENHUMA && estadoOperacao == CTX_PENDENTE) return;
  // D2-05: no menu vertical da Dock, ← e → mantem o foco; ↑/↓ andam sem volta.
  if (modoInline() && pagina == 0 && (k == SDLK_LEFT || k == SDLK_RIGHT)) return;
  // D5-08: as acoes do aviso ficam lado a lado; as setas laterais andam nelas.
  if (painelVertical() && painelEmLinha && (k == SDLK_LEFT || k == SDLK_RIGHT))
    k = k == SDLK_LEFT ? SDLK_UP : SDLK_DOWN;
  if (k == SDLK_UP) {
    int p = foco - 1;
        if (p >= 0) foco = p;
    else if (pagina == 3 && pickIni > 0) { pickIni--; montar(); }
    return;
  }
  if (k == SDLK_DOWN) {
    int q = foco + 1;
        if (q < nOps) foco = q;
    else if (pagina == 3 && pickIni + pickN < pickTotal) { pickIni++; montar(); }
    return;
  }
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) { aplicar(); return; }
}

// Tudo que uma seta pode mudar no menu: se nada mudou, ela bateu na ponta.
static unsigned ctxFocoSoma(void) {
  const int v[] = { aberto, pagina, foco, confFoco, pickIni, f06Foco, gradeMais, gradeFoco, gradeLista, gradeTam,
                    gradeTipo, socialFoco, estFoco, estFoco >= 0 && estFoco < FIL_TIPO_N ? estTam[estFoco] : 0, ordemSel, palcoSel };
  unsigned h = 2166136261u;
  for (int i = 0; i < (int)(sizeof v / sizeof *v); i++) h = (h ^ (unsigned)v[i]) * 16777619u;
  return h;
}
void ctx_evento(const SDL_Event *e) {
  int k = e && e->type == SDL_KEYDOWN && !e->key.repeat ? e->key.keysym.sym : 0;
  int lados = k == SDLK_LEFT || k == SDLK_RIGHT, dir = k == SDLK_RIGHT || k == SDLK_DOWN ? 1 : -1;
  if (!aberto || (!lados && k != SDLK_UP && k != SDLK_DOWN)) { eventoCorpo(e); return; }
  unsigned antes = ctxFocoSoma();
  eventoCorpo(e);
  if (antes != ctxFocoSoma()) return;
  // Os botoes da folha e da pergunta ficam lado a lado e tem a propria borda.
  if (f06Ativo || (pagina == 2 && !confNoMenu())) { if (lados) modal21_botao_borda(dir); return; }
  if (pagina == 0 && painelVertical() && painelEmLinha) { if (lados) movfoco_borda(&painelMov, dir); return; }
  // Lista so tem ponta em cima e embaixo; a grade de estilos, nos quatro lados.
  if (lados && !(pagina == 1 && gradeTv() && !gradeMais && !socialEstiloTv())) return;
  ctxPontaY = !lados;
  anim_borda_bater(&ctxPonta, (float)dir);
}

// A fusao de 120 ms das Animacoes reduzidas. anim_rampa salta quando a politica
// reduzida esta ligada, e o menu abria e fechava seco.
static float fusaoReduzida(float v, float alvo, float dt) {
  float passo = dt * 1000.0f / NV_MOTION_FADE_REDUCED_MS;
  return alvo > v ? fminf(alvo, v + passo) : fmaxf(alvo, v - passo);
}

void ctx_atualizar(float dt, Uint32 agora) {
  int i;
  int atual;
  if (f06P5.estado != M21_FECHADO) {
    modal21_p5_atualizar(&f06P5, dt);
    modal21_p6_atualizar(&f06P6, agora);
  }
  if (f06Ativo && f06P5.estado == M21_FECHADO) {
    f06Ativo = 0;
    aberto = 0;
    modal21_p6_resetar(&f06P6);
  }
  int abertoMenu = aberto && !f06Ativo;
  if (!holdObservador) {
    SDL_AddEventWatch(observarHold, NULL);
    holdObservador = 1;
  }
  if (holdAtivo && segurar_venceu(agora, holdDesde ? holdDesde : 1, "menu")) holdPronto = 1;
  {
    static int antes, pagAntes;
    if (abertoMenu && (!antes || (pagina != pagAntes && pagina + pagAntes == 3 && pagina * pagAntes == 0))) ctxSeg = 0.0f;
    antes = abertoMenu; pagAntes = pagina;
    ctxSeg += dt;
    anim_borda_passo(&ctxPonta, dt, ajustes_animacoes_reduzidas());
    // Quem zera `anim` por fora (abrir, trocar de sessao) zera a caixa junto.
    if (fabsf(anim - anim_clamp(animB, 0.0f, 1.0f)) > 0.0001f) { animB = anim; animV = 0.0f; }
    if (ajustes_animacoes_reduzidas() || anim_politica_reduzida) {
      animB = fusaoReduzida(anim, abertoMenu ? 1.0f : 0.0f, dt);
      animV = 0.0f;
    } else if (inlineOn && doPainel) {
      // O ACORDEAO do painel Social/Salvos anda na mola da pilula da ilha
      // (movimento.h), como o resto do painel; o repique fica na folga de 1.0.
      animB = mov_mola_assenta(&animV, anim, abertoMenu ? 1.0f : 0.0f, dt, MOV_PILULA_W, MOV_PILULA_Z);
      if (animB > 1.0f) animB = 1.0f;
    } else if (abertoMenu) animB = mov_mola_assenta(&animV, animB, 1.0f, dt, MOV_FOLHA);
    else {
      // Fechado e zero de vez: `anim < 0,01` vale como menu fora da tela.
      animB = mov_mola_assenta(&animV, animB, 0.0f, dt, MOV_SAIR);
      if (animB < 0.004f) animB = animV = 0.0f;
    }
    anim = anim_clamp(animB, 0.0f, 1.0f);
  }
  // A extensao sai da borda do menu DEPOIS que ele assentou (meio caminho da
  // mola): primeiro as opcoes, logo em seguida as informacoes.
  { float alvo = (abertoMenu && pagina == 0 && !menuTv() && infoPossivel(itemAtual()) && anim > 0.5f) ? 1.0f : 0.0f;
    if (!abertoMenu) alvo = 0.0f;
    if (infoT <= 0.0f) infoV = 0.0f;
    infoT = abertoMenu ? mov_mola_assenta(&infoV, infoT, alvo, dt, MOV_FOLHA) : mov_mola_assenta(&infoV, infoT, alvo, dt, MOV_SAIR); }
  for (i = 0; i < CTX_MAX; i++)
    // Reduzidas: fechando, a linha acesa sai com o painel, nao um quadro antes.
    focoAnim[i] = ajustes_animacoes_reduzidas()
      ? ((abertoMenu || anim > 0.01f) && foco == i ? 1.0f : 0.0f)
      : anim_mola(focoAnim[i], abertoMenu && foco == i ? 1.0f : 0.0f,
                  dt, NV_MOLA_FOCO);
  for (i = 0; i < 2; i++)
    confAnim[i] = ajustes_animacoes_reduzidas()
      ? (pagina == 2 && confFoco == i ? 1.0f : 0.0f)
      : anim_mola(confAnim[i], pagina == 2 && confFoco == i ? 1.0f : 0.0f, dt, NV_MOLA_FOCO);
  // Fechando, a ilha fica como estava: o menu nao volta enquanto ela apaga.
  if (aberto) {
    float alvo = pagina == 2 && confNoMenu() ? 1.0f : 0.0f;
    if (fabsf(confT - anim_clamp(confB, 0.0f, 1.0f)) > 0.0001f) { confB = confT; confV = 0.0f; }
    confB = ajustes_animacoes_reduzidas()
      ? fusaoReduzida(confT, alvo, dt)
      : mov_mola_assenta(&confV, confB, alvo, dt, MOV_FOLHA);
    confT = anim_clamp(confB, 0.0f, 1.0f);
    if (confT < 0.004f && alvo < 0.5f) confT = confB = 0.0f;
  }
  // Pagina de estilos: so aqui, e so com a pagina aberta, o foco da lista anda.
  // Menu fechado (ou saido da pagina) por qualquer porta: desfaz o que nao foi
  // confirmado com OK.
  if (estPag <= 0.0f) estPagV = 0.0f;
  if (estSaindo) {
    if (!aberto || pagina == 1) estPag = 0.0f;
    else if (ajustes_animacoes_reduzidas())
      estPag = fusaoReduzida(estPag, 0.0f, dt);
    else estPag = mov_mola_assenta(&estPagV, estPag, 0.0f, dt, MOV_SAIR);
    if (estPag < 0.01f) { estPag = 0.0f; estSaindo = 0; }
  } else if (!aberto || pagina != 1) {
    estPag = pagina == 1 ? 1.0f : 0.0f;
  } else if (ajustes_animacoes_reduzidas()) {
    estPag = soFileira ? 1.0f : fusaoReduzida(estPag, 1.0f, dt);
  } else {
    estPag = mov_mola_assenta(&estPagV, estPag, 1.0f, dt, (float)NV_MOTION_SHEET_W, 1.0f);
  }
  opsSaiA = !aberto || pagina != 1 ? 0.0f
          : fmaxf(0.0f, opsSaiA - dt * 1000.0f / (ajustes_animacoes_reduzidas() ? NV_MOTION_FADE_REDUCED_MS : 80.0f));
  if (aberto && pagina == 1 && gradeTv() && !socialEstiloTv()) {
    const int red = ajustes_animacoes_reduzidas(), nasce = estPag < 0.05f;
    #define PASSO_GRADE(v, alvo, mola) (v) = red || nasce ? (alvo) : anim_mola((v), (alvo), dt, (mola))
    gradeListaT = red && !nasce ? fusaoReduzida(gradeListaT, gradeMais ? 1.0f : 0.0f, dt)
                : nasce ? (gradeListaV = 0.0f, gradeMais ? 1.0f : 0.0f)
                : mov_mola_assenta(&gradeListaV, gradeListaT, gradeMais ? 1.0f : 0.0f, dt, (float)NV_MOTION_SHEET_W, 1.0f);
    for (i = 0; i < 7; i++)
      PASSO_GRADE(gradeAnim[i], (i < EST_CELULAS ? gradeFoco == i : gradeFoco == EST_MAIS) ? 1.0f : 0.0f, NV_MOLA_FOCO);
    for (i = 0; i < 16; i++) PASSO_GRADE(listaAnim[i], gradeLista == i ? 1.0f : 0.0f, NV_MOLA_FOCO);
    #undef PASSO_GRADE
  }
  if (!aberto && pagina == 1 && gradeTv()) estRestaurar();
  if (aberto && pagina == 1) {
    estAncorar(dt);
    for (i = 0; i < FIL_TIPO_N; i++)
      estAnim[i] = ajustes_animacoes_reduzidas()
        ? (estFoco == i ? 1.0f : 0.0f)
        : anim_mola(estAnim[i], estFoco == i ? 1.0f : 0.0f, dt, NV_MOLA_FOCO);
    ordemAnim = ajustes_animacoes_reduzidas()
      ? (ordemLinha && estFoco == nEstilos ? 1.0f : 0.0f)
      : anim_mola(ordemAnim, ordemLinha && estFoco == nEstilos ? 1.0f : 0.0f,
                  dt, NV_MOLA_FOCO);
    palcoAnim = ajustes_animacoes_reduzidas()
      ? (palcoLinha && estFoco == nEstilos + (ordemLinha ? 1 : 0) ? 1.0f : 0.0f)
      : anim_mola(palcoAnim, palcoLinha && estFoco == nEstilos + (ordemLinha ? 1 : 0) ? 1.0f : 0.0f,
                  dt, NV_MOLA_FOCO);
  } else if (estVivo) estRestaurar();

  atual = indiceAtual();
  if (aberto && !f06Ativo && !soFileira && !doLista && !itemAtual()) { aberto = 0; return; }
  if (aberto && doLista && !doFil) {
    int vz = listaEstaVazia(&lista);
    if (vz != listaVaziaAnt) { listaVaziaAnt = vz; montar(); }
  }
  // As listas chegam depois do OK: remonta quando o que a pagina 3 mostra mudou.
  if (aberto && pagina == 3 &&
      (lst_minhas_carregando() != pickCarregando ||
       lst_minhas_n() != pickTotal))
    montar();

  if (operacao != CTX_OP_NENHUMA && estadoOperacao == CTX_PENDENTE) {
    int novo = opSimkl ? simkl_lista_estado() : trakt_operacao_estado(operacao);
    if (novo == CTX_CONFIRMADA || novo == CTX_FALHA) {
      estadoOperacao = novo;
      if (avisoAdiado && operacao == CTX_OP_LISTA) {
        // O "Salvo em ..." so sai agora: durante a espera a ilha ficava muda e
        // o Saving da prancha aparecia sem brinde de concluido (R61Ml).
        if (novo == CTX_CONFIRMADA && opItem.imdb[0])
          ilhasalvar_aviso(&opItem, intencao);
        avisoAdiado = 0;
      }
      if (pendExtra >= 0) {
        if (novo == CTX_CONFIRMADA) { extraPedido = pendExtra; aberto = 0; pagina = 0; }
        pendExtra = -1;
      }
      if (!espelhoAplicado && itemAtual()) {
        const CatItem *ci = itemAtual();
        if (ci && novo == CTX_CONFIRMADA) {
          if (operacao == CTX_OP_LISTA) {
            cat_definir_na_lista(atual, intencao);
            cat_definir_na_lista_imdb(operacaoImdb, intencao);
            // O servico confirmou: o titulo ja entra no filtro dele.
            if (intencao)
              cat_marcar_fonte_imdb(operacaoImdb, opSimkl ? CAT_FONTE_SIMKL : CAT_FONTE_TRAKT);
          } else {
            espelharAssistido(atual, ci, intencao);
            anunciarAssistido(intencao);
          }
        }
        espelhoAplicado = 1;
        // A HOME TEM DE MUDAR NA HORA.
        //
        // cat_historico_definir_id so mexe na tabela lateral de historico, e
        // nenhuma fileira le dela: quem monta as fileiras e a descoberta, a
        // partir do que o Trakt respondeu. Sem este pedido a mudanca so
        // aparecia no ciclo seguinte — o "tiro de assistido e a home nao da
        // refresh, tenho que sair e voltar" do relato.
        //
        // desc_remontar_fileiras remonta SEM REDE, a partir do que ja esta em
        // memoria; e a mesma porta que a mudanca de limite de fileiras usa.
        desc_remontar_fileiras();
        montar();
      }
      // Remocao pelo painel confirmada: o menu sai e a lista, que ja se
      // remontou pela revisao, fica com o foco na linha seguinte. Falhou: o
      // menu fica, com o "Nao foi possivel" do subtitulo.
      if (fecharAoConfirmar) {
        if (novo == CTX_CONFIRMADA) aberto = 0;
        fecharAoConfirmar = 0;
      }
    }
  }
}

// PONTEIRO (#99): passar por cima de uma opcao a foca (a mesma variavel de
// cima/baixo); o clique e o OK. Clicar fora do cartao fecha, como o Voltar.
static void ponteiroCtxOpcao(int i, int b) { (void)b; if (i >= 0 && i < nOps) foco = i; }
static void ponteiroConfFoco(int i, int b) { (void)b; confFoco = i; }
static void ponteiroConfOk(int i, int b) {
  (void)b; confFoco = i;
  if (i == 0) aplicar(); else { pagina = 0; confExtra = -1; }
}
static void ponteiroF06Foco(int i, int b) {
  (void)b;
  if (!f06Ativo) return;
  f06Foco = i ? 1 : 0;
  modal21_p6_foco(&f06P6, f06Foco == 1);
}
static void ponteiroF06Ok(int i, int b) {
  (void)b;
  if (!f06Ativo || !modal21_p5_pode_ativar(&f06P5)) return;
  f06Foco = i ? 1 : 0;
  modal21_p6_foco(&f06P6, f06Foco == 1);
  if (f06Foco == 0) {
    reprodPedido = f06Indice;
    f06Ativo = 0; aberto = 0;
    modal21_p5_fechar(&f06P5);
  } else {
    Uint32 agora = SDL_GetTicks();
    if (modal21_p6_atualizar(&f06P6, agora) == MODAL21_P6_EXPIROU || !f06P6.armado) {
      f06P6.armado = 1; f06P6.armadoEm = agora;
    } else {
      const CatItem *ci = (f06Indice >= 0 && cat_item(f06Indice)) ? cat_item(f06Indice) : &f06Item;
      tirarContinuarAgora(f06Indice, ci, f06Item.temporada, f06Item.episodio, "Removido da fileira");
      modal21_p6_resetar(&f06P6);
      f06Ativo = 0; aberto = 0;
      modal21_p5_fechar(&f06P5);
    }
  }
}
static void ponteiroF06Fora(int a, int b) {
  (void)a; (void)b;
  modal21_p6_resetar(&f06P6);
  f06Ativo = 0; aberto = 0;
  modal21_p5_fechar(&f06P5);
}
static void ponteiroCtxFora(int a, int b) { (void)a; (void)b; aberto = 0; }
// `b` > 0 e o segmento de tamanho b-1 da linha (o alvo menor, por cima dela).
static void ponteiroEstFoco(int i, int b) {
  if (i < 0 || i >= nEstilos + (ordemLinha ? 1 : 0) + (palcoLinha ? 1 : 0)) return;
  estFoco = i;
  if (i < nEstilos) estSel = i;
  if (i < nEstilos && b > 0 && b - 1 < estLin[i].n) estTam[i] = b - 1;
  estAoVivo();
}
static void ponteiroEstFora(int a, int b) { (void)a; (void)b; estRestaurar(); aberto = 0; }
static void ponteiroEstOk(int i, int b) {
  if (i < 0 || i >= nEstilos + (ordemLinha ? 1 : 0) + (palcoLinha ? 1 : 0)) return;
  ponteiroEstFoco(i, b);
  aplicarEstilo();
}
// A linha da ordem nao tem clique de "aplicar": cada toque/ciclo anda UMA
// ordem e a linha mostra a que ficou (o foco so nao grava nada). Aplicar e o
// clique numa forma (ou Fechar).
static void ponteiroOrdemToque(int i, int b) {
  (void)i; (void)b;
  if (!ordemLinha) return;
  estFoco = nEstilos;
  ordemSel = (ordemSel + 1) % FIL_ORD_N;
  estAoVivo();
}
// O mesmo ciclar do toque serve o clique no MESA na linha Ordem: ali o mouse e
// o Magic Remote nao tem esquerda/direita. Aplicar continua na forma/Fechar.
#define ponteiroOrdemAtivar ponteiroOrdemToque
// O ciclar da linha do Palco (#659): cada toque anda UM modo (Padrão ->
// Cortina -> ... -> Padrão); a linha mostra o que ficou.
static void ponteiroPalcoAtivar(int i, int b) {
  (void)i; (void)b;
  if (!palcoLinha) return;
  estFoco = nEstilos + (ordemLinha ? 1 : 0);
  palcoSel = palcoSel + 1 >= PALCO_N ? PALCO_PADRAO : palcoSel + 1;
  estAoVivo();
}

// GLASS UI (dono, 02/10, mockup "ilha" tela 7): TODO MODAL E UMA ILHA — o
// material da folha de Fontes e da ilha do relogio. Sombra curta, miolo de
// vidro (gfx_vidro_folha) ou solido, uma luz larga e fraca BRANCA no canto de
// cima (era a luz na cor do realce: o acento agora so marca estado) e sem aro.
static void ilhaCtx(GfxRect p, float raioPx, float a) {
  const int vid = ajustes_vidro();
  float raio = raioPx / p.h;
  // Frost uses the backdrop under the sheet, with its own shadow drawn above it.
  if (vid) {
    gfx_vidro_folha_com_sombra(p, raioPx, a);
    return;
  }
  gfx_sombra_sob((GfxRect){ p.x - 18.0f, p.y - 8.0f, p.w + 36.0f, p.h + 40.0f }, 1.0f, 0, 0.5f,
                 0, 0, 0, .42f * a, p, raioPx, .98f * a);
  gfx_cor(p, raio, GFX_TOK_RGB(NV_C_HOME21_C_121316), .98f * a);
  if (!vid) gfx_luz_canto(p, raio, p.w * .25f, -p.h * .25f, p.w * .9f, 1, 1, 1, .04f * a);
}

// KICKER das ilhas: 15/700 em caixa alta (a do idioma), espacado .14em,
// branco a 45 % — o "CONTINUAR ASSISTINDO" da confirmacao do mockup.
static void kickerCtx(const char *t, float x, float y, float a) {
  char up[160];
  idioma_maiusc_em(ajustes_idioma(), up, sizeof up, i18n(t));
  txt_tracking(TXT_MINI, up, 243, 242, 239, x, y, .45f * a, 2.1f);
}

// A CAIXA NASCE DE QUEM ABRIU O MENU: cresce da borda do cartaz (ou da linha dona)
// ate o lugar final, e o miolo entra recortado por ela. `de` e o retangulo de
// origem; de lado usa a faixa dele na altura do menu, em cima ou embaixo a largura
// do menu. So a caixa le a mola solta (`animB`).
static GfxRect caixaNasce(GfxRect f, const GfxRect *de, int vertical) {
  GfxRect o = f;
  float t = animB;
  if (!de || ajustes_animacoes_reduzidas() || anim_politica_reduzida || t == 1.0f) return f;
  if (vertical) {
    if (f.y + f.h * 0.5f < de->y + de->h * 0.5f) o.y = f.y + f.h;
    o.h = 0.0f;
  } else {
    float y0 = anim_clamp(de->y, f.y, f.y + f.h), y1 = anim_clamp(de->y + de->h, f.y, f.y + f.h);
    if (f.x + f.w * 0.5f < de->x + de->w * 0.5f) o.x = f.x + f.w;
    o.w = 0.0f;
    if (y1 - y0 > 1.0f) { o.y = y0; o.h = y1 - y0; }
  }
  f.x = o.x + (f.x - o.x) * t; f.y = o.y + (f.y - o.y) * t;
  f.w = fmaxf(1.0f, o.w + (f.w - o.w) * t); f.h = fmaxf(1.0f, o.h + (f.h - o.h) * t);
  return f;
}
static float raioCabe(GfxRect r, float raio) { return fminf(raio, 0.5f * fminf(r.w, r.h)); }
// As linhas chegam em cascata so na abertura; saindo, vao todas com a caixa.
static float linhaChega(int i) { return ajustes_animacoes_reduzidas() ? 1.0f : anim_chegar_item(ctxSeg, i); }
// Placa, icone e texto do item juntos: sobe ate o lugar (`chega`), cresce ate `max`
// (1 = linha larga, que so afunda no OK) e cede quando a seta bate na ponta. O alvo do
// ponteiro ja foi registrado, no lugar final. Devolver com gfx_transforma_por.
static GfxTransforma itemIni(GfxRect r, const void *dono, int item, int focado, float max, float chega) {
  GfxTransforma t = gfx_transforma_ler();
  float dy = chega < 1.0f ? (1.0f - chega) * (float)NV_MOTION_ENTER_DY : 0.0f, dx = 0.0f;
  if (focado) { if (ctxPontaY) dy += ctxPonta.x; else dx = ctxPonta.x; }
  if (dx != 0.0f || dy != 0.0f) gfx_transformar_sobre(0.0f, 0.0f, 1.0f, dx, dy);
  gfx_item_ini(r, foco_vivo_escala(dono, item, focado, max));
  return t;
}
static GfxTransforma opcaoIni(GfxRect r, int i, float chega) {
  return itemIni(r, &focoAnim, pagina * CTX_MAX + i, foco == i, 1.0f, chega);
}

// UMA LINHA DE LISTA dentro da ilha (as opcoes do cartaz, as formas da
// fileira): a .it do mockup — pilula de 60, icone de 24 a 20 da borda, 18 ate
// o rotulo (22/500 a 72 %). O FOCO = SUPERFICIE UM DEGRAU MAIS CLARA (branco
// a 14 % no vidro, cinza opaco no solido) e o rotulo acende inteiro, sem
// pilula cheia nem contorno — como o menu e o painel de Salvos. A pilula
// cheia no acento fica para botao.
#define CTX_ICONE 24.0f
// `tinta` < 0 = a linha da ilha escura (texto claro, foco por superficie). De 0
// a 1 = a linha SOBRE UMA SUPERFICIE CHEIA (o painel da aba, no realce): texto
// e icone nessa tinta e o foco e a propria tinta a 12 %, que escurece o
// realce claro e clareia o escuro.
// A tinta vira rapido no meio do caminho: na mesma reta da placa, texto e fundo
// ficavam do mesmo tom por dois quadros e o rotulo sumia no passo.
static float tintaVira(float k) { return anim_clamp((k - 0.38f) / 0.24f, 0.0f, 1.0f); }
static unsigned corMistura(unsigned de, unsigned ate, float k) {
  unsigned out = 0;
  for (int d = 24; d >= 0; d -= 8)
    out |= (unsigned)(anim_mistura((float)((de >> d) & 255u), (float)((ate >> d) & 255u), k) + 0.5f) << d;
  return out;
}
// O PESO DO FOCO TROCA NO MEIO, junto da virada da tinta. Fundir as duas linhas
// (leve e forte) escrevia o rotulo dobrado: a forte e mais larga. O x nao muda.
static void rotuloPesos(TxtEstilo leve, TxtEstilo forte, const char *rot, float maxW,
                        float x, float cy, float cr, float cg, float cb, float a, float k) {
  TxtLinha t = txt_linha_corta(k > 0.5f ? forte : leve, rot, 255, 255, 255, 255, maxW);
  txt_desenhar_tom(t, x, cy - (float)t.h * 0.5f, cr, cg, cb, a);
}
static void linhaCtxTinta(GfxRect r, const char *rot, const char *icone, float f, float a,
                          float tinta, int listaTv) {
  float k = f < 0.0f ? 0.0f : f > 1.0f ? 1.0f : f;
  float lum = .72f + .28f * k;
  int cr = 243, cg = 242, cb = 239;
  if (tinta >= 0.0f) {
    cr = cg = cb = (int)(tinta * 255.0f + 0.5f);
    lum = .80f + .20f * k;
    if (k > 0.01f) gfx_cor(r, 0.5f, tinta, tinta, tinta, .12f * k * a);
  } else if (k > 0.01f) {
    if (listaTv) {
      if (ajustes_vidro())
        gfx_cor(r, T21_R_ROW / r.h, 1, 1, 1, k * a * (NV_C_GLASS_ROW_FOCUS & 255u) / 255.0f);
      else
        gfx_cor(r, T21_R_ROW / r.h,
                ((NV_C_SOLID_ROW_FOCUS >> 24) & 255u) / 255.0f,
                ((NV_C_SOLID_ROW_FOCUS >> 16) & 255u) / 255.0f,
                ((NV_C_SOLID_ROW_FOCUS >> 8) & 255u) / 255.0f, k * a);
    }
    else if (gfx_foco_placa(r, 0.5f, k, a)) { /* Shared accent plate. */ }
    else if (ajustes_vidro()) gfx_cor(r, 0.5f, 1, 1, 1, .14f * k * a);
    else gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_303237), k * a);
  }
  const float recuo = listaTv ? 16.0f : 20.0f;
  const float textoX = recuo + CTX_ICONE + (listaTv ? 16.0f : 18.0f);
  if (icone && icone[0])
    gfx_icone((GfxRect){ r.x + recuo, r.y + (r.h - CTX_ICONE) * 0.5f, CTX_ICONE, CTX_ICONE },
              icone, cr / 255.0f, cg / 255.0f, cb / 255.0f, lum * a);
  rotuloPesos(listaTv ? TXT_PAPEL_BODY_L : TXT_PG_ROTULO, listaTv ? TXT_PAPEL_BODY_L_STRONG : TXT_PG_ROTULO,
              rot, r.w - textoX - recuo, r.x + textoX, r.y + r.h * 0.5f,
              cr / 255.0f, cg / 255.0f, cb / 255.0f, lum * a, listaTv ? k : 0.0f);
}
static void linhaCtx(GfxRect r, const char *rot, const char *icone, float f, float a) {
  linhaCtxTinta(r, rot, icone, f, a, -1.0f, 0);
}

// --- A MESMA ILHA, PARA OS MENUS QUE NAO SAO DE CARTAZ ----------------------
//
// O menu de visto do episodio (episodios.c) era um cartao proprio — 800 de
// largura, still no cabecalho, linhas de 62, rodape de teclas — e ao lado do
// menu do cartaz parecia de outro app (dono, 08/10). Em vez de uma segunda
// copia das medidas, quem tem um menu entrega o nome, a linha de apoio e os
// rotulos, e ESTE arquivo desenha: a ilha, o cabecalho e as linhas sao os
// mesmos de cima, com as mesmas constantes. O estado (foco, molas, teclas,
// acoes) continua de quem abriu.
//
// A LARGURA e a do menu do cartaz (CTX_W) e so cresce quando um rotulo nao
// cabe — "Temporada inteira (10 episódios)" nao cabe em 420 —, ate CTX_W_MAX;
// dali em diante o rotulo corta com reticencias, como em todo lugar. O nome
// nunca alarga: titulo de episodio comprido corta.
#define CTX_W_MAX 600.0f
float ctx_menu_largura(const CtxLinha *l, int n) {
  float w = CTX_W;
  int i;
  for (i = 0; i < n; i++) {
    float p = CTX_ILHA_PAD * 2.0f + 20.0f + CTX_ICONE + 18.0f +
              (float)txt_largura(TXT_PG_ROTULO, l[i].rot) + 2.0f + 20.0f;
    if (p > w) w = p;
  }
  return w > CTX_W_MAX ? CTX_W_MAX : w;
}
float ctx_menu_altura(int n) {
  return CTX_ILHA_PAD * 2.0f + CTX_CAB + (float)n * (CTX_LINHA + CTX_GAP);
}
float ctx_menu_ao_lado(GfxRect cartaz, float w) {
  float maxX = NV_TELA_W - CTX_BORDA - w;
  float direita = cartaz.x + cartaz.w + CTX_AO_LADO;
  float esquerda = cartaz.x - CTX_AO_LADO - w;
  if (direita <= maxX) return direita;
  if (esquerda >= CTX_BORDA) return esquerda;
  return maxX < CTX_BORDA ? CTX_BORDA : maxX;
}
void ctx_menu_veu(float a) {
  gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f, 0, 0, 0, 0.94f * a);
}
void ctx_menu_ilha(GfxRect p, float raioPx, float a) { ilhaCtx(p, raioPx, a); }
void ctx_menu_linha(GfxRect r, const char *rot, const char *icone, float f, float a,
                    float tinta) {
  linhaCtxTinta(r, rot, icone, f, a, tinta, 0);
}
float ctx_menu_passo(void) { return CTX_LINHA + CTX_GAP; }
// O cabecalho de duas linhas, como o do menu do cartaz sem logo: o nome
// (24/700) e o apoio embaixo (16), 4 px depois.
static void cabecalhoCtx(float hx, float hy, float hw, const char *nome,
                         const char *meta, float metaA, float a) {
  TxtLinha n = txt_linha_corta(TXT_ILHA_NOME, nome, 243, 242, 239, 255, hw);
  TxtLinha m = txt_linha_corta(TXT_ILHA_APOIO, meta, 243, 242, 239, 255, hw);
  txt_desenhar_alpha(n, hx, hy, a);
  txt_desenhar_alpha(m, hx, hy + n.h + 4.0f, metaA * a);
}
void ctx_menu_desenhar(GfxRect m, const char *nome, const char *meta, float metaA,
                       const CtxLinha *l, int n, const float *focoL, float linhasA,
                       float a, PonteiroFn focar, PonteiroFn ativar) {
  int i;
  ilhaCtx(m, CTX_ILHA_RAIO, a);
  cabecalhoCtx(m.x + CTX_ILHA_PAD + 20.0f, m.y + CTX_ILHA_PAD + 12.0f,
               m.w - 2.0f * (CTX_ILHA_PAD + 20.0f), nome, meta, metaA, a);
  for (i = 0; i < n; i++) {
    GfxRect r = { m.x + CTX_ILHA_PAD,
                  m.y + CTX_ILHA_PAD + CTX_CAB + CTX_GAP + (float)i * (CTX_LINHA + CTX_GAP),
                  m.w - CTX_ILHA_PAD * 2.0f, CTX_LINHA };
    if (focar && a > 0.5f) ponteiro_alvo(r.x, r.y, r.w, r.h, focar, ativar, i, 0);
    // Quem abriu guarda o foco; daqui sai so o afundar do OK.
    GfxTransforma t = gfx_item_ini(r, focoL ? foco_vivo_escala(focoL, i, focoL[i] > 0.5f, 1.0f) : 1.0f);
    linhaCtx(r, l[i].rot, l[i].icone, focoL ? focoL[i] : 0.0f, linhasA * a);
    gfx_transforma_por(t);
  }
}

// --- O MENU DE ESTILO ------------------------------------------------------
//
// Uma ilha pequena AO LADO da fileira em edicao (dono, 14/10/2026: "tem que ser
// um menu contextual, nao precisa ser gigante, pode ser minimalista ao lado"):
// o mesmo vidro e raio do menu do cartaz, uma linha por forma — glifo e nome —
// e o foco numa pilula BRANCA. Branca de proposito: gfx_vidro_pilula_cheia
// pinta no acento do tema, e nos temas dinamicos isso e verde-agua ou laranja.
// Sem veu e sem previa propria: a fileira, la ao lado, muda a cada passo.
#define EST_W        360.0f
#define EST_LINHA 44.0f
#define EST_GAP        4.0f
#define EST_PAD       10.0f
#define EST_AO_LADO   18.0f
#define EST_GLIFO     22.0f
#define EST_SEG_W     32.0f
#define EST_SEG_H     34.0f
#define EST_SEG_GAP    4.0f

// A silhueta da forma num quadrado de EST_GLIFO: em pe, deitada, 4:3 ou disco.
static void estGlifo(GfxRect q, int tipo, float tinta, float a) {
  float w = 20.0f, h = 14.0f, raio = 4.0f;
  switch (tipo) {
    case FIL_TIPO_CARTAZ: case FIL_TIPO_TOP10: case FIL_TIPO_RANKING:
    case FIL_TIPO_LINHA_TEMPO: case FIL_TIPO_FICHA: case FIL_TIPO_PALCO:
    case FIL_TIPO_POSTER_GRANDE: case FIL_TIPO_POSTER_GRANDE_P:
    case FIL_TIPO_POSTER_GRANDE_G:
      w = 14.0f; h = 20.0f; break;
    case FIL_TIPO_DESTAQUE_QUADRADO: case FIL_TIPO_DESTAQUE_QUADRADO_M:
    case FIL_TIPO_DESTAQUE_QUADRADO_G: case FIL_TIPO_AUTO:
      w = 20.0f; h = 16.0f; break;
    case FIL_TIPO_REDONDA:
      w = h = 18.0f; raio = 9.0f; break;
    default: break;   // deitadas: 20 x 14
  }
  gfx_cor((GfxRect){ q.x + (q.w - w) * 0.5f, q.y + (q.h - h) * 0.5f, w, h }, raio / h,
          tinta, tinta, tinta, 0.9f * a);
}

// O SEGMENTADO P M G, so na linha em foco, na ponta direita da pilula: o
// escolhido vira um disco escuro com a letra clara; os outros so a letra.
static void desenhaTamanhos(GfxRect r, int i, float a) {
  int j, n = estLin[i].n;
  float x0 = r.x + r.w - 10.0f - (float)n * EST_SEG_W - (float)(n - 1) * EST_SEG_GAP;
  float y0 = r.y + (r.h - EST_SEG_H) * 0.5f;
  for (j = 0; j < n; j++) {
    GfxRect c = { x0 + (float)j * (EST_SEG_W + EST_SEG_GAP), y0, EST_SEG_W, EST_SEG_H };
    const char *pal = i18n(fil_estilo_tam_palavra(j));
    char letra[8];
    int k = 0, esc = j == estTam[i];
    TxtLinha l;
    // A primeira letra, inteira: um caractere UTF-8 e o lider mais as
    // continuacoes (10xxxxxx).
    if (pal[0]) { letra[k++] = pal[0];
      while (k < 6 && ((unsigned char)pal[k] & 0xC0) == 0x80) { letra[k] = pal[k]; k++; } }
    letra[k] = 0;
    if (aberto && pagina == 1 && a > 0.5f)
      ponteiro_alvo(c.x, c.y, c.w, c.h, ponteiroEstFoco, ponteiroEstOk, i, j + 1);
    if (esc) gfx_cor(c, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_14161A), 0.92f * a);
    l = esc ? txt_linha(TXT_DET_BOTAO, letra, 243, 242, 239, 255)
            : txt_linha(TXT_DET_BOTAO, letra, 20, 22, 26, 255);
    txt_desenhar_alpha(l, c.x + (c.w - (float)l.w) * 0.5f, c.y + (c.h - (float)l.h) * 0.5f,
                       (esc ? 1.0f : 0.6f) * a);
  }
}

// UMA LINHA: glifo, nome e, em foco, a pilula branca com a tinta escura.
static void linhaEstilo(GfxRect r, const char *rot, int tipo, float f, float a) {
  float k = f < 0.0f ? 0.0f : f > 1.0f ? 1.0f : f;
  float tinta = 0.95f + (0.1f - 0.95f) * tintaVira(k);      // claro em repouso, escuro na pilula
  float lum = (0.72f + 0.28f * k) * a;
  float tx = r.x + 16.0f + EST_GLIFO + 12.0f;
  TxtLinha t;
  if (k > 0.01f) gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_F5F5F2), k * a);
  if (tipo >= 0)
    estGlifo((GfxRect){ r.x + 16.0f, r.y + (r.h - EST_GLIFO) * 0.5f, EST_GLIFO, EST_GLIFO },
             tipo, tinta, lum);
  else tx = r.x + 20.0f;
  t = txt_linha_corta(TXT_PG_ROTULO, rot, 255, 255, 255, 255, r.x + r.w - 14.0f - tx);
  txt_desenhar_tom(t, tx, r.y + (r.h - t.h) * 0.5f, tinta, tinta, tinta, lum);
}

// Onde a ilha cabe: ao lado da fileira (direita; sem lugar, esquerda; sem
// lugar nenhum, a borda com mais folga) e centrada nela na vertical, presa
// dentro da tela. Sem ancora (home nao desenhou), a borda direita.
static GfxRect estIlha(float h) {
  float x = NV_TELA_W - CTX_BORDA - EST_W, y;
  float maxX = NV_TELA_W - CTX_BORDA - EST_W;
  if (temAncora) {
    float direita = estAncora.x + estAncora.w + EST_AO_LADO;
    float esquerda = estAncora.x - EST_AO_LADO - EST_W;
    if (direita <= maxX) x = direita;
    else if (esquerda >= CTX_BORDA) x = esquerda;
    y = estAncora.y + estAncora.h * 0.5f - h * 0.5f;
  } else y = (NV_TELA_H - h) * 0.5f;
  if (x < CTX_BORDA) x = CTX_BORDA;
  if (y > NV_TELA_H - CTX_BORDA - h) y = NV_TELA_H - CTX_BORDA - h;
  if (y < CTX_BORDA) y = CTX_BORDA;
  return (GfxRect){ x, y, EST_W, h };
}

// Onde a ilha ficou no ultimo quadro (tests/estilo3_shot.c).
static GfxRect estIlhaRect;
int ctx_estilo_rect(GfxRect *out) {
  if (!aberto || pagina != 1 || !out) return 0;
  *out = estIlhaRect;
  return 1;
}

// A LINHA DO MENU DA HOME (M9, cJ1mj): icone de 26 a 20 da borda, rotulo a 62
// em 22/400 $glass-fg-2; em foco, pilula cheia no $accent com o brilho
// $accent-glow (0 12 24) e o rotulo em 22/700 na tinta de contraste. `gira` = o
// icone e o anel de espera (parado em movimento reduzido).
#define CTX_ICONE_M9 26.0f
static void placaAcento(GfxRect r, float k, float a) {
  float ar, ag, ab;
  unsigned brilho;
  if (k <= 0.01f) return;
  ajustes_acento(&ar, &ag, &ab);
  brilho = ((unsigned)(ar * 255.0f + 0.5f) << 24) | ((unsigned)(ag * 255.0f + 0.5f) << 16) |
           ((unsigned)(ab * 255.0f + 0.5f) << 8) | ((unsigned)(72.0f * k * a));
  gfx_sombra_caixa(r, r.h * 0.5f, 0.0f, (float)NV_SP_BUTTONS, (float)NV_SP_COLUMNS, brilho);
  gfx_cor(r, 0.5f, ar, ag, ab, k * a);
}
static void linhaCtxAcento(GfxRect r, const char *rot, const char *icone, float f, float a,
                           int gira) {
  float k = f < 0.0f ? 0.0f : f > 1.0f ? 1.0f : f;
  unsigned tinta = ajustes_tinta_sobre_acento();
  int cr = (int)anim_mistura((float)((NV_C_GLASS_FG_2 >> 24) & 255u), (float)((tinta >> 16) & 255u), tintaVira(k));
  int cg = (int)anim_mistura((float)((NV_C_GLASS_FG_2 >> 16) & 255u), (float)((tinta >> 8) & 255u), tintaVira(k));
  int cb = (int)anim_mistura((float)((NV_C_GLASS_FG_2 >> 8) & 255u), (float)(tinta & 255u), tintaVira(k));
  float lum = anim_mistura(GFX_TOK_A(NV_C_GLASS_FG_2), 1.0f, k);
  placaAcento(r, k, a);
  if (icone && icone[0]) {
    GfxRect q = { r.x + 20.0f, r.y + (r.h - CTX_ICONE_M9) * 0.5f, CTX_ICONE_M9, CTX_ICONE_M9 };
    int rodar = gira && !ajustes_animacoes_reduzidas();
    if (rodar) gfx_girar((float)(SDL_GetTicks() % 1000u) * 0.0062831853f, q.x + q.w * 0.5f, q.y + q.h * 0.5f);
    gfx_icone(q, icone, cr / 255.0f, cg / 255.0f, cb / 255.0f, lum * a);
    if (rodar) gfx_sem_girar();
  }
  rotuloPesos(TXT_PAPEL_BODY_L, TXT_PAPEL_BODY_L_STRONG, rot, r.w - 62.0f - 20.0f, r.x + 62.0f,
              r.y + r.h * 0.5f, cr / 255.0f, cg / 255.0f, cb / 255.0f, lum * a, k);
}

static void corHomeCtx(GfxRect r, float raio, unsigned cor, float a) {
  if (r.w <= 0.0f || r.h <= 0.0f) return;
  float rf = raio > 0.0f ? raio / r.h : 0.0f;
  if (rf > 0.5f) rf = 0.5f;
  gfx_cor(r, rf, ((cor >> 24) & 255u) / 255.0f, ((cor >> 16) & 255u) / 255.0f,
          ((cor >> 8) & 255u) / 255.0f, (cor & 255u) / 255.0f * a);
}

static unsigned corEscalaAlfa(unsigned cor, float a) {
  unsigned base = cor & 255u;
  float fa = anim_clamp(a, 0.0f, 1.0f);
  unsigned out = (unsigned)((float)base * fa + 0.5f);
  if (out > 255u) out = 255u;
  return (cor & ~255u) | out;
}

// TV: o corte de texto das pranchas do fluxo 06 (Inter de texto).
static TxtEstilo estSolidoF06(TxtEstilo papel, TxtEstilo tv) {
  return layout_desktop_ativo() || layout_modo_mobile() ? papel : tv;
}

static void cartaoSolidoF06(GfxRect p, float raioPx, float blur, unsigned sombra, float a) {
  gfx_sombra_caixa_sob(p, raioPx, 0.0f, 24.0f, blur, corEscalaAlfa(sombra, a), a);
  corHomeCtx(p, raioPx, NV_C_GLASS_SOLID, a);
}

static void linhaCtxSolida(GfxRect r, const char *rot, const char *icone, float f, float a) {
  float k = anim_clamp(f, 0.0f, 1.0f);
  const float recuo = 16.0f;
  const float textoX = recuo + CTX_ICONE + 16.0f;
  const float aRot = anim_mistura(GFX_TOK_A(NV_C_GLASS_FG_88), 1.0f, k);
  const float aIco = anim_mistura(GFX_TOK_A(NV_C_GLASS_FG_66), 1.0f, k);
  if (k > 0.01f) {
    gfx_sombra_caixa_sob(r, (float)NV_R_TILE, 0.0f, 5.0f, 14.0f,
                         corEscalaAlfa(NV_C_BIBLIO_DEPTH, k * a), k * a);
    corHomeCtx(r, (float)NV_R_TILE, NV_C_BIBLIO_ROW_SOLID, k * a);
  }
  if (icone && icone[0])
    gfx_icone((GfxRect){ r.x + recuo, r.y + (r.h - CTX_ICONE) * 0.5f, CTX_ICONE, CTX_ICONE },
              icone, GFX_TOK_RGB(NV_C_GLASS_FG), aIco * a);
  rotuloPesos(estSolidoF06(TXT_PAPEL_BODY_L, TXT_VOD_22M), estSolidoF06(TXT_PAPEL_BODY_L_STRONG, TXT_VOD_22B),
              rot, r.w - textoX - recuo, r.x + textoX, r.y + r.h * 0.5f,
              GFX_TOK_RGB(NV_C_GLASS_FG), aRot * a, k);
}

static void desenhaSolidoF06(const CatItem *ci, float a) {
  const float w = 470.0f;
  const float pad = 28.0f;
  const float cab = 73.0f;   // kicker 19 + 4 + titulo 34 + vao 16
  const float linha = BOTAO_H_SECUNDARIO;
  const float gap = CTX_GAP;
  const float hw = w - 2.0f * pad;
  float alt = pad + cab + (float)nOps * linha + (nOps > 1 ? (float)(nOps - 1) * gap : 0.0f) + pad;
  float x, y;
  char kicker[192];
  int i;

  if (temCartaz) {
    // B4-07: a 24 do cartaz e 13 acima dele, com o cartaz em repouso sob o veu.
    // Na grade o cartaz vem ampliado pelo foco (1,08): 15 e o topo dele dao o
    // mesmo lugar; sem ampliacao (movimento reduzido), vale a conta da lista.
    int ampliado = doBibCartaz && !anim_politica_reduzida && !ajustes_animacoes_reduzidas();
    x = ctxXCartaz(cartazRect, w, ampliado ? 15.0f : 24.0f);
    y = cartazRect.y - (ampliado ? 0.0f : 13.0f);
  } else {
    x = (NV_TELA_W - w) * 0.5f;
    y = (NV_TELA_H - alt) * 0.5f;
  }
  if (y + alt > NV_TELA_H - CTX_BORDA) y = NV_TELA_H - CTX_BORDA - alt;
  if (y < CTX_BORDA) y = CTX_BORDA;
  menuCaixa = (GfxRect){ x, y, w, alt };

  corHomeCtx((GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, 0.0f, NV_C_VEU_TELA_SOLIDO, a);
  ctxVeuQuadro = GFX_TOK_A(NV_C_VEU_TELA_SOLIDO) * a;
  // Na lista aberta (B4-07) o cartaz de origem fica sob o veu, como os outros.
  if (temCartaz && cartazArte[0] && !doItemLista) {
    GLuint t = tex_obter_larg(cartazArte, cartazRect.w);
    if (t) {
      float raio = ajustes_raio_poster_px() / gfx_escala_ui() / cartazRect.h;
      float teto = 0.5f * cartazRect.w / cartazRect.h;
      if (raio > teto) raio = teto;
      gfx_tex_aspect_atual = tex_aspecto(cartazArte);
      gfx_rect(cartazRect, t, GFX_CARD, 0, 0, 0, raio, 0, 0, 0, a);
      gfx_tex_aspect_atual = 0.0f;
    }
  }
  if (aberto && a > 0.5f && ponteiro_ativo()) {
    ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, ponteiroCtxFora, 0, 0);
    ponteiro_alvo(x, y, w, alt, NULL, NULL, 0, 0);
  }
  GfxRect cx = caixaNasce((GfxRect){ x, y, w, alt }, temCartaz ? &cartazRect : NULL, 0);
  cartaoSolidoF06(cx, raioCabe(cx, (float)NV_R_PANEL), 48.0f, COR_PRETO(0xB3u), a);
  GfxRecorteAnt rec = { 0 };
  const int cresce = cx.w != w || cx.h != alt;
  if (cresce) rec = gfx_recorte_dentro(cx.x, cx.y, cx.w, cx.h);

  if (doItemLista) {
    if (itemListaNome[0])
      snprintf(kicker, sizeof kicker, "%s \xc2\xb7 %s", i18n("Na lista"), itemListaNome);
    else
      snprintf(kicker, sizeof kicker, "%s", i18n("Na lista"));
  } else {
    const char *tp = !strcmp(ci->tipo, "movie") ? i18n("Filme")
                   : !strcmp(ci->tipo, "series") ? i18n("Série") : "";
    if (tp[0] && ci->meta[0])
      snprintf(kicker, sizeof kicker, "%s \xc2\xb7 %s", tp, ci->meta);
    else if (tp[0])
      snprintf(kicker, sizeof kicker, "%s", tp);
    else
      snprintf(kicker, sizeof kicker, "%s", ci->meta);
  }
  { TxtLinha tk = txt_linha_corta_bruta(estSolidoF06(TXT_PAPEL_CAPTION, TXT_VOD_16M), kicker,
                                        GFX_TOK_BYTES(NV_C_GLASS_FG), 255, hw);
    TxtLinha tn = txt_linha_corta_bruta(estSolidoF06(TXT_PAPEL_TITLE, TXT_VOD_28B), ci->titulo,
                                        GFX_TOK_BYTES(NV_C_GLASS_FG), 255, hw);
    txt_desenhar_alpha(tk, x + pad, y + pad, GFX_TOK_A(NV_C_GLASS_FG_66) * a);
    txt_desenhar_alpha(tn, x + pad, y + pad + 23.0f, a); }

  for (i = 0; i < nOps; i++) {
    GfxRect r = { x + pad, y + pad + cab + (float)i * (linha + gap), hw, linha };
    const char *icone = "aj_info";
    switch (ops[i].acao) {
      case OP_MAIS_ASSIM:     icone = "aj_sparkles"; break;
      case OP_ASSISTIDO:      icone = historicoDe(ci) == 1 ? "aj_eye-off" : "aj_eye"; break;
      case OP_COMPARAR_COM:   icone = "aj_columns-2"; break;
      case OP_RECOMENDAR:     icone = "aj_send"; break;
      case OP_NAO_E_PARA_MIM: icone = "aj_thumbs-down"; break;
      case OP_LISTA:          icone = "aj_bookmark"; break;
      case OP_L_ITEM_ABRIR:   icone = "aj_play"; break;
      case OP_L_ITEM_MOVER:   icone = "aj_arrow-up-down"; break;
      case OP_L_ITEM_NOTA:    icone = "aj_notebook-pen"; break;
      case OP_L_ITEM_REMOVER: icone = "aj_trash-2"; break;
      default: break;
    }
    if (aberto && a > 0.5f && estadoOperacao != CTX_PENDENTE)
      ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroCtxOpcao, NULL, i, 0);
    const float chega = linhaChega(i);
    GfxTransforma t = opcaoIni(r, i, chega);
    linhaCtxSolida(r, ops[i].rot, icone, focoAnim[i], a * chega);
    gfx_transforma_por(t);
  }
  if (cresce) gfx_recorte_voltar(rec);
}

static void textoHomeCtx(TxtEstilo e, const char *rot, float x, float y, float w, float a) {
  TxtLinha t = txt_linha_corta(e, i18n(rot), (NV_C_GLASS_FG >> 24) & 255u,
                              (NV_C_GLASS_FG >> 16) & 255u, (NV_C_GLASS_FG >> 8) & 255u, 255, w);
  txt_desenhar_alpha(t, x, y, a);
}

// Nome de exibicao de um tipo: a grade tem rotulo proprio, o resto vem da tabela
// de fileiras.c (a variante de tamanho so existe no seletor).
static void gradeNome(int tipo, char *dst, size_t n) {
  int gi = gradeIndice(tipo);
  const FilEstiloLinha *l = gi < EST_CELULAS ? NULL : gradeLinhaDe(tipo);
  snprintf(dst, n, "%s", i18n(gi < EST_CELULAS ? gradeRot[gi] : l ? l->rotulo : gradeRot[1]));
}
// O selo "Aplicado": visto e palavra, terminando em `dir`. Devolve a largura.
static float gradeAplicado(float dir, float cy, float f, float a) {
  float k = anim_clamp(f, 0.0f, 1.0f);
  unsigned tinta = ajustes_tinta_sobre_acento();
  int cr = (int)anim_mistura((float)((NV_C_GLASS_FG >> 24) & 255u), (float)((tinta >> 16) & 255u), tintaVira(k));
  int cg = (int)anim_mistura((float)((NV_C_GLASS_FG >> 16) & 255u), (float)((tinta >> 8) & 255u), tintaVira(k));
  int cb = (int)anim_mistura((float)((NV_C_GLASS_FG >> 8) & 255u), (float)(tinta & 255u), tintaVira(k));
  TxtLinha t = txt_linha(TXT_M6_CAP, i18n("Aplicado"), 255, 255, 255, 255);
  float w = (float)t.w + 24.0f;
  gfx_icone((GfxRect){dir - w, cy - 8.0f, 16.0f, 16.0f}, "aj_check", cr / 255.0f, cg / 255.0f, cb / 255.0f, a);
  txt_desenhar_tom(t, dir - (float)t.w, cy - (float)t.h * 0.5f, cr / 255.0f, cg / 255.0f, cb / 255.0f, a);
  return w;
}
// A MINIATURA DE UMA FORMA (mHmxn), com as artes da propria fileira: Rico 3,
// Pôster 5, Paisagem 3 com a linha de progresso, Top 10 com o numeral ao lado,
// Destaque largo um inteiro e o seguinte cortado, Pastas 4 discos.
static void gradeMini(GfxRect m, int cel, const char *const *arte, int n, float a) {
  static const struct { int n; float w, h, vao; } F[EST_CELULAS] = {
    { 3, 58, 60, 8 }, { 5, 42, 60, 8 }, { 3, 84, 52, 8 }, { 3, 40, 60, 42 }, { 2, 158, 60, 8 }, { 4, 54, 54, 10 } };
  const float raio = cel == 5 ? F[cel].h * 0.5f : 5.0f;
  float larg = (float)F[cel].n * F[cel].w + (float)(F[cel].n - 1) * F[cel].vao, x;
  GfxRecorteAnt rec;
  if (cel == 3) larg += F[cel].vao;
  x = m.x + (m.w - larg) * 0.5f;
  if (cel == 4) x = m.x + 58.0f;
  rec = gfx_recorte_dentro(m.x, m.y, m.w, m.h);
  for (int j = 0; j < F[cel].n; j++) {
    GfxRect q = { x, m.y + (m.h - F[cel].h) * 0.5f, F[cel].w, F[cel].h };
    if (cel == 3) {
      char num[4];
      snprintf(num, sizeof num, "%d", j + 1);
      TxtLinha tn = txt_linha(TXT_TITULO2, num, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
      txt_desenhar_alpha(tn, q.x + F[cel].vao - 4.0f - (float)tn.w, m.y + (m.h - (float)tn.h) * 0.5f, a);
      q.x += F[cel].vao;
    }
    GLuint t = j < n && arte[j] && arte[j][0] ? tex_obter_larg(arte[j], q.w) : 0;
    if (t) gfx_arte_cover(q, t, tex_aspecto(arte[j]), raio, 0, a);
    else corHomeCtx(q, raio, NV_C_GLASS_SEG_ON, a);
    if (cel == 2) {
      corHomeCtx((GfxRect){q.x + 6.0f, q.y + q.h - 7.0f, q.w - 12.0f, 3.0f}, 1.5f, NV_C_GLASS_SEG_ON, a);
      corHomeCtx((GfxRect){q.x + 6.0f, q.y + q.h - 7.0f, (q.w - 12.0f) * 0.45f, 3.0f}, 1.5f, NV_C_GLASS_FG, a);
    }
    x += F[cel].w + F[cel].vao;
  }
  gfx_recorte_voltar(rec);
}

static void desenhaGrade(float a) {
  // ENTRADA DA PRANCHA (mHmxn, shader nuvio-row-style-clear-focus; dono,
  // 14/12/2026): o painel acende primeiro e SOBE 175 px desacelerando. A mola
  // estPag (14) da o tempo (~400 ms) e o ease-out; o alfa chega em ~40% dela.
  // Entrada IGUAL a dos outros modais (dono, 14/12/2026: a subida de 175 px
  // "nao ta uma animacao boa que nem os outros"): mola estPag com o deslize
  // curto NV_MOTION_ENTER_DY e o mesmo alfa.
  const float sobe = (1.0f - a) * NV_MOTION_ENTER_DY;
  if (socialEstiloTv()) {
    static const char *const opcoes[3] = {
      "Em alta entre amigos",
      "Diário por dia",
      "Diário por amigo"
    };
    const float w = 460.0f, h = 286.0f, pad = 24.0f;
    float x = (NV_TELA_W - w) * .5f, y = (NV_TELA_H - h) * .5f;
    if (temAncora) {
      const float direita = estAncora.x + estAncora.w + 48.0f;
      const float esquerda = estAncora.x - w - 48.0f;
      if (direita + w <= NV_TELA_W - CTX_BORDA) x = direita;
      else if (esquerda >= CTX_BORDA) x = esquerda;
      y = anim_clamp(estAncora.y - 12.0f, CTX_BORDA, NV_TELA_H - CTX_BORDA - h);
    }
    estIlhaRect = (GfxRect){x, y, w, h};
    if (!ajustes_animacoes_reduzidas()) y += sobe;
    corHomeCtx((GfxRect){x, y, w, h}, NV_R_CONTAINER, NV_C_GLASS_SOLID, a);
    textoHomeCtx(TXT_M6_LABEL, "Estilo da fileira", x + pad, y + 22.0f, w - 2.0f * pad, a);
    textoHomeCtx(TXT_M6_CAP, filTitulo, x + pad, y + 54.0f, w - 2.0f * pad, .85f * a);
    float ar, ag, ab;
    ajustes_acento(&ar, &ag, &ab);
    int ativo = ajustes_amigos_estilo();
    for (int i = 0; i < 3; ++i) {
      GfxRect r = { x + pad, y + 92.0f + (float)i * 58.0f, w - 2.0f * pad, 50.0f };
      const float f = foco_vivo(&socialFoco, i, socialFoco == i);
      GfxTransforma t = itemIni(r, &socialFoco, i, socialFoco == i, 1.0f, 1.0f);
      corHomeCtx(r, NV_R_CARD, corMistura(NV_C_GLASS_CHIP, NV_C_GLASS_ROW_FOCUS, f), a);
      textoHomeCtx(TXT_M6_CAP_FORTE, opcoes[i], r.x + 18.0f, r.y + 14.0f, r.w - 56.0f, a);
      if (ativo == i)
        gfx_icone((GfxRect){ r.x + r.w - 34.0f, r.y + 17.0f, 16.0f, 16.0f }, "check", ar, ag, ab, a);
      if (f > 0.01f && ajustes_vidro_contorno())
        gfx_anel(r, NV_R_CARD / r.h, NV_FOCUS_RING_W, ar, ag, ab, f * a);
      gfx_transforma_por(t);
    }
    return;
  }
  // FORMATO DA PRANCHA (mHmxn): largo e baixo, 1020 x 404, NO ALTO E CENTRADO
  // (dono, 14/12/2026): a Home desce a fileira em foco para baixo do painel
  // (ctx_estilo_rect) e a previa fica a vista. "Mais estilos" (ufo31) estica o
  // mesmo painel ate caber sete linhas, na mola da pagina.
  const float w = 1020.0f, pad = 24.0f, topo = 64.0f, rodH = 66.0f;
  const float celW = 312.0f, celH = 126.0f, celPX = 330.0f, celPY = 136.0f, miniH = 72.0f;
  const float linH = 42.0f, linP = 46.0f;
  const float hGrade = topo + celPY + celH + 12.0f + rodH, hLista = topo + 7.0f * linP + 6.0f + rodH;
  const float lt = anim_clamp(gradeListaT, 0.0f, 1.0f), h = hGrade + (hLista - hGrade) * lt;
  float x = (NV_TELA_W - w) * .5f, y = 16.0f;
  float ar, ag, ab;
  int salvoTipo = estOrigTipo, total = 0;
  char nomeTipo[96], nomeSalvo[96];
  estIlhaRect = (GfxRect){x, y, w, h};
  if (!ajustes_animacoes_reduzidas()) y += sobe;
  corHomeCtx((GfxRect){x, y, w, h}, NV_R_CONTAINER, NV_C_GLASS_SOLID, a);
  gfx_anel((GfxRect){x, y, w, h}, (float)NV_R_CONTAINER / h, 1.0f, GFX_TOK_RGB(NV_C_GLASS_DIVIDER), GFX_TOK_A(NV_C_GLASS_DIVIDER) * a);
  ajustes_acento(&ar, &ag, &ab);
  gradeNome(gradeTipo, nomeTipo, sizeof nomeTipo);
  gradeNome(salvoTipo, nomeSalvo, sizeof nomeSalvo);
  gradeListaTipo(gradeLista, NULL, NULL, &total);
  // CABECALHO NUMA LINHA: titulo 28/700, a previa ao lado e o contador na ponta.
  { TxtLinha tt = txt_linha(TXT_PAPEL_TITLE, i18n(gradeMais ? "Mais estilos" : "Estilo da fileira"), GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    char cnt[24], sub[260];
    int emPrevia = gradeTipo != salvoTipo || gradeTam != estOrigTam, cel = gradeIndice(gradeTipo);
    float meio = y + 32.0f;
    if (gradeMais) snprintf(cnt, sizeof cnt, "%d / %d", gradeLista + 1, total);
    else if (gradeFoco < EST_CELULAS || cel < EST_CELULAS)
      snprintf(cnt, sizeof cnt, "%d / %d", (gradeFoco < EST_CELULAS ? gradeFoco : cel) + 1, EST_CELULAS);
    else cnt[0] = 0;
    TxtLinha tc = txt_linha(TXT_M6_CAP_FORTE, cnt, GFX_TOK_BYTES(NV_C_GLASS_FG_5), 255);
    if (!emPrevia) {
      int nTit = home_fileira_n(filChave);
      snprintf(sub, sizeof sub, i18n("%s · %d títulos"), filTitulo, nTit > 0 ? nTit : 0);
    } else {
      char bPrev[128];
      snprintf(bPrev, sizeof bPrev, i18n("Prévia: %s"), nomeTipo);
      if (gradeMais) snprintf(sub, sizeof sub, "%s · %s", bPrev, i18n("Voltar retorna a Mais estilos"));
      else {
        char b2[128];
        snprintf(b2, sizeof b2, i18n("OK salva · Voltar restaura %s"), nomeSalvo);
        snprintf(sub, sizeof sub, "%s · %s", bPrev, b2);
      }
    }
    TxtLinha ts = txt_linha_corta(TXT_PAPEL_BODY, sub, GFX_TOK_BYTES(NV_C_GLASS_FG_2), 255,
                                  w - 2.0f * pad - (float)tt.w - (float)tc.w - 48.0f);
    txt_desenhar_alpha(tt, x + pad, meio - (float)tt.h * 0.5f, a);
    txt_desenhar_alpha(ts, x + pad + (float)tt.w + 20.0f, meio - (float)ts.h * 0.5f + 2.0f, GFX_TOK_A(NV_C_GLASS_FG_2) * a);
    if (cnt[0]) txt_desenhar_alpha(tc, x + w - pad - (float)tc.w, meio - (float)tc.h * 0.5f, GFX_TOK_A(NV_C_GLASS_FG_5) * a); }
  // LISTA: sete linhas a vista, cada forma com o icone dela.
  if (lt > 0.02f) {
    const int visivel = 7;
    const int ini = gradeLista >= visivel ? gradeLista - visivel + 1 : 0;
    const float la = a * lt;
    for (int i = ini; i < total && i < ini + visivel; ++i) {
      const char *rot = "", *ic = "aj_rows-3";
      int tipo = gradeListaTipo(i, &rot, &ic, NULL);
      GfxRect r = {x + pad, y + topo + (float)(i - ini) * linP, w - 2.0f * pad, linH};
      GfxTransforma t = itemIni(r, &listaAnim, i, gradeMais && gradeLista == i, 1.0f, 1.0f);
      linhaCtxAcento(r, i18n(rot), ic, listaAnim[i], la, 0);
      if (gradeLinhaDe(tipo) == gradeLinhaDe(salvoTipo)) gradeAplicado(r.x + r.w - 20.0f, r.y + r.h * 0.5f, listaAnim[i], la);
      gfx_transforma_por(t);
    }
  }
  if (lt < 0.98f) {
    const float ga = a * (1.0f - lt);
    const char *deitadas[3], *cartazes[5];
    int nDeit = home_fileira_artes(filChave, 1, deitadas, 3), nCart = home_fileira_artes(filChave, 0, cartazes, 5);
    for (int i = 0; i < EST_CELULAS; ++i) {
      GfxRect r = { x + pad + (float)(i % 3) * celPX, y + topo + (float)(i / 3) * celPY, celW, celH };
      const int ativa = gradeAceita(gradeTipos[i]);
      const float am = ga * (ativa ? 1.0f : 0.30f), f = gradeAnim[i];
      GfxTransforma tr = itemIni(r, &gradeAnim, i, !gradeMais && gradeFoco == i, NV_FOCUS_SCALE, 1.0f);
      corHomeCtx(r, NV_R_CARD, NV_C_GLASS_CHIP, ga);
      if (f > 0.01f) gfx_cor(r, NV_R_CARD / r.h, ar, ag, ab, 0.16f * f * ga);
      GfxRect mini = {r.x + 8.0f, r.y + 8.0f, r.w - 16.0f, miniH};
      corHomeCtx(mini, NV_R_BADGE, NV_C_BG_NEUTRAL, ga);
      gradeMini(mini, i, i == 2 || i == 4 ? deitadas : cartazes, i == 2 || i == 4 ? nDeit : nCart, am);
      { const float cy = r.y + 8.0f + miniH + (celH - 8.0f - miniH) * 0.5f;
        float tx = r.x + 14.0f, tw = r.w - 28.0f;
        if (!ativa) {
          TxtLinha t2 = txt_linha_corta(TXT_M6_CAP, i18n("só na Dinâmica"), GFX_TOK_BYTES(NV_C_GLASS_FG_5), 255, 130.0f);
          txt_desenhar_alpha(t2, r.x + r.w - 14.0f - (float)t2.w, cy - (float)t2.h * 0.5f, GFX_TOK_A(NV_C_GLASS_FG_5) * ga);
          gfx_icone((GfxRect){tx, cy - 8.0f, 16.0f, 16.0f}, "aj_lock", GFX_TOK_RGB(NV_C_GLASS_FG_5), GFX_TOK_A(NV_C_GLASS_FG_5) * ga);
          tx += 22.0f; tw -= 22.0f + (float)t2.w + 12.0f;
        } else if (gradeIndice(salvoTipo) == i) tw -= gradeAplicado(r.x + r.w - 14.0f, cy, 0.0f, ga) + 12.0f;
        TxtLinha t1 = txt_linha_corta(TXT_PAPEL_LABEL_S, i18n(gradeRot[i]), GFX_TOK_BYTES(NV_C_GLASS_FG), 255, tw);
        txt_desenhar_alpha(t1, tx, cy - (float)t1.h * 0.5f, (ativa ? 1.0f : .55f) * ga); }
      const float fc = ajustes_vidro_contorno() ? f : 0.0f;   // o contorno segue o ajuste do vidro
      if (fc > 0.01f) gfx_anel(r, NV_R_CARD / r.h, NV_FOCUS_RING_W, ar, ag, ab, fc * ga);
      if (fc < 0.99f) gfx_anel(r, NV_R_CARD / r.h, 1.0f, GFX_TOK_RGB(NV_C_GLASS_DIVIDER), GFX_TOK_A(NV_C_GLASS_DIVIDER) * (1.0f - fc) * ga);
      gfx_transforma_por(tr);
    }
  }
  // RODAPE: tamanho a esquerda, a dica do OK no meio e "Mais estilos" a direita.
  { const float yRod = y + h - rodH, cy = yRod + rodH * 0.5f;
    const char *const tamanhos[] = {"S", "M", "L"};
    static char gradeTamFoco;
    TxtLinha tl = txt_linha(TXT_M6_CAP, i18n("Tamanho do cartão"), GFX_TOK_BYTES(NV_C_GLASS_FG_2), 255);
    const int maxTam = ajustes_home_layout() == HOME_LAYOUT_DINAMICA ? FIL_TAM_GRANDE : FIL_TAM_PADRAO;
    float sx = x + pad + (float)tl.w + 16.0f;
    corHomeCtx((GfxRect){x + pad, yRod, w - 2.0f * pad, 1.0f}, 0, NV_C_GLASS_DIVIDER, a);
    txt_desenhar_alpha(tl, x + pad, cy - (float)tl.h * 0.5f, GFX_TOK_A(NV_C_GLASS_FG_2) * a);
    const int noTam = !gradeMais && gradeFoco >= EST_TAMANHO && gradeFoco < EST_TAMANHO + FIL_TAM_N;
    corHomeCtx((GfxRect){sx, cy - 22.0f, 58.0f * FIL_TAM_N + 8.0f, 44.0f}, NV_R_BADGE,
               corMistura(NV_C_GLASS_CHIP, NV_C_GLASS_ROW_FOCUS, foco_vivo(&gradeTam, FIL_TAM_N, noTam)), a);
    for (int i = 0; i < FIL_TAM_N; ++i) {
      GfxRect r = {sx + 4.0f + 58.0f * (float)i, cy - 18.0f, 58.0f, 36.0f};
      // O tamanho que vale: bloco claro com a letra escura (mHmxn). Cada um acende o
      // seu no lugar; o bloco nao corre de um tamanho ao outro.
      float kt = foco_vivo(&gradeTam, i, gradeTam == i);
      GfxTransforma tr = itemIni(r, &gradeTamFoco, i, !gradeMais && gradeFoco == EST_TAMANHO + i, NV_FOCUS_SCALE, 1.0f);
      if (kt > 0.004f) corHomeCtx(r, NV_R_BADGE, NV_C_GLASS_FG, kt * a);
      TxtLinha t = txt_linha(TXT_M6_CAP_FORTE, tamanhos[i], 255, 255, 255, 255);
      txt_desenhar_tom(t, r.x + (r.w - (float)t.w) * 0.5f, cy - (float)t.h * 0.5f,
                       anim_mistura(243, 20, kt) / 255.0f, anim_mistura(242, 22, kt) / 255.0f, anim_mistura(239, 26, kt) / 255.0f,
                       anim_mistura(i > maxTam ? .30f : .66f, 1.0f, kt) * a);
      { float ft = foco_vivo(&gradeTamFoco, i, !gradeMais && gradeFoco == EST_TAMANHO + i);
        if (ft > 0.01f && ajustes_vidro_contorno()) gfx_anel(r, (float)NV_R_BADGE / r.h, NV_FOCUS_RING_W, ar, ag, ab, ft * a); }
      gfx_transforma_por(tr);
    }
    { TxtLinha tk = txt_linha(TXT_M6_CAP_FORTE, "OK", GFX_TOK_BYTES(NV_C_GLASS_FG_2), 255);
      TxtLinha ta = txt_linha(TXT_PAPEL_LABEL_S, i18n("Aplicar estilo"), GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
      float kw = (float)tk.w + 16.0f, cx = x + (w - kw - 10.0f - (float)ta.w) * 0.5f;
      GfxRect chip = { cx, cy - 13.0f, kw, 26.0f };
      gfx_anel(chip, 0.3f, 1.0f, GFX_TOK_RGB(NV_C_GLASS_FG_4), GFX_TOK_A(NV_C_GLASS_FG_4) * a);
      txt_desenhar_alpha(tk, chip.x + 8.0f, cy - (float)tk.h * 0.5f, GFX_TOK_A(NV_C_GLASS_FG_2) * a);
      txt_desenhar_alpha(ta, cx + kw + 10.0f, cy - (float)ta.h * 0.5f, a); }
    // Botao com icone e seta. Quando a forma salva so existe na lista, ele a diz
    // ("Mais estilos · Linha do tempo") com o visto (aaxdQ).
    if (lt < 0.98f) {
      const float ga = a * (1.0f - lt), f = gradeAnim[EST_CELULAS];
      const int naLista = gradeIndice(salvoTipo) == EST_MAIS;
      char rot[220];
      if (naLista) snprintf(rot, sizeof rot, "%s \xc2\xb7 %s", i18n("Mais estilos"), nomeSalvo);
      else snprintf(rot, sizeof rot, "%s", i18n("Mais estilos"));
      TxtLinha tm = txt_linha_corta(TXT_PAPEL_LABEL_S, rot, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 320.0f);
      float lw = 16.0f + 20.0f + 12.0f + (float)tm.w + (naLista ? 28.0f : 0.0f) + 12.0f + 18.0f + 14.0f;
      GfxRect m = {x + w - pad - lw, cy - 22.0f, lw, 44.0f};
      float ix = m.x + 16.0f;
      GfxTransforma tr = itemIni(m, &gradeAnim, EST_CELULAS, !gradeMais && gradeFoco == EST_MAIS, NV_FOCUS_SCALE, 1.0f);
      corHomeCtx(m, NV_R_BADGE, NV_C_GLASS_CHIP, ga);
      if (f > 0.01f) {
        gfx_cor(m, (float)NV_R_BADGE / m.h, ar, ag, ab, 0.16f * f * ga);
        if (ajustes_vidro_contorno()) gfx_anel(m, (float)NV_R_BADGE / m.h, NV_FOCUS_RING_W, ar, ag, ab, f * ga);
      }
      gfx_icone((GfxRect){ix, cy - 10.0f, 20.0f, 20.0f}, "aj_layout-grid", GFX_TOK_RGB(NV_C_GLASS_FG), ga);
      ix += 32.0f;
      txt_desenhar_alpha(tm, ix, cy - (float)tm.h * 0.5f, ga);
      ix += (float)tm.w + 12.0f;
      if (naLista) { gfx_icone((GfxRect){ix, cy - 8.0f, 16.0f, 16.0f}, "aj_check", ar, ag, ab, ga); ix += 28.0f; }
      gfx_icone((GfxRect){ix, cy - 9.0f, 18.0f, 18.0f}, "aj_chevron-right", GFX_TOK_RGB(NV_C_GLASS_FG_3), GFX_TOK_A(NV_C_GLASS_FG_3) * ga);
      gfx_transforma_por(tr);
    } }
}

static void desenhaEstilos(float a) {
  a *= estPag;
  if (gradeTv() && a > .004f) { desenhaGrade(a); return; }
  int i, n = nEstilos + (ordemLinha ? 1 : 0) + (palcoLinha ? 1 : 0);
  float disp = NV_TELA_H - 2.0f * CTX_BORDA - 2.0f * EST_PAD;
  float lin = EST_LINHA;
  GfxRect m;
  if ((float)n * (lin + EST_GAP) - EST_GAP > disp) lin = disp / (float)n - EST_GAP;
  m = estIlha(2.0f * EST_PAD + (float)n * (lin + EST_GAP) - EST_GAP);
  estIlhaRect = m;
  m.y += (1.0f - a) * 12.0f;
  if (aberto && pagina == 1 && a > 0.5f && ponteiro_ativo()) {
    ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, ponteiroEstFora, 0, 0);
    ponteiro_alvo(m.x, m.y, m.w, m.h, NULL, NULL, 0, 0);
  }
  // O MESMO VIDRO DO CHROME (dono, 15/10): a folha compartilhada, sem a base
  // quase solida de ilhaCtx, para seguir "Opacidade do vidro".
  if (ajustes_vidro()) {
    gfx_sombra_sob((GfxRect){ m.x - 18.0f, m.y - 8.0f, m.w + 36.0f, m.h + 40.0f }, 1.0f, 0, 0.5f,
                   0, 0, 0, .42f * a, m, 30.0f, 0.0f);
    gfx_vidro_folha(m, 30.0f / m.h, a);
  } else ilhaCtx(m, 30.0f, a);
  for (i = 0; i < n; i++) {
    GfxRect r = { m.x + EST_PAD, m.y + EST_PAD + (float)i * (lin + EST_GAP),
                  m.w - 2.0f * EST_PAD, lin };
    if (i < nEstilos) {
      if (aberto && pagina == 1 && a > 0.5f)
        ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroEstFoco, ponteiroEstOk, i, 0);
      linhaEstilo(r, estLin[i].rotulo, estTipo(i), estAnim[i], a);
      if (estLin[i].n > 1 && estAnim[i] > 0.5f) desenhaTamanhos(r, i, a);
    } else if (ordemLinha && i == nEstilos) {
      // A ORDEM dos itens da colecao: o valor que esquerda/direita escolhem; o
      // clique cicla (mouse e Magic Remote nao tem esquerda/direita).
      char rot[96];
      snprintf(rot, sizeof rot, i18n("Ordem: %s"), i18n(fil_ordem_rotulo(ordemSel)));
      if (aberto && pagina == 1 && a > 0.5f)
        ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroEstFoco, ponteiroOrdemAtivar, nEstilos, 0);
      linhaEstilo(r, rot, -1, ordemAnim, a);
    } else {
      // O FUNDO DO PALCO desta fileira (#659): "Padrão" herda o ajuste
      // global; os outros são os PALCO_*, aplicados na hora pela home.
      char rot[96];
      snprintf(rot, sizeof rot, i18n("Fundo do Palco: %s"),
               palcoSel < 0 ? i18n("Padrão") : i18n(ajustes_palco_fundo_rotulo(palcoSel)));
      if (aberto && pagina == 1 && a > 0.5f)
        ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroEstFoco, ponteiroPalcoAtivar,
                      nEstilos + (ordemLinha ? 1 : 0), 0);
      linhaEstilo(r, rot, -1, palcoAnim, a);
    }
  }
}

// --- A CONFIRMACAO (pagina 2) -----------------------------------------------
//
// A ilha centralizada do mockup "ilha" tela 7: 720 de largura, raio 36, 44 de
// ar; kicker "CONTINUAR ASSISTINDO", a pergunta em 36/700, o texto em 20/400 a
// 62 % com entrelinha 1,5, e os botoes de 60 em pilula a 34 do texto. Botao em
// foco = pilula cheia no acento, o mesmo do chip das Fontes (streams.c); o
// outro, a pilula de vidro (branco a 8 %).
//
// O TEXTO DIZ O QUE ACONTECE DE VERDADE (desc_tirar_continuar e os DELETE de
// aplicar): o ponto de retomada e apagado aqui, no Trakt, no Simkl e na conta
// — nao "fica guardado" —, e o carimbo prog_marcar_removido segura o card fora
// ate haver um registro MAIS NOVO que a remocao, isto e, ate a pessoa assistir
// de novo (aqui ou em outro aparelho). Episodio novo sozinho nao o traz.
// Question, body, kicker and confirm label of page 2 (GL Pergunta or Mac sheet).
static const char *confTextos(const CatItem *ci, char *pergunta, size_t n,
                              const char **texto, const char **kicker) {
  const char *botao = "Tirar da fileira";
  *texto = itemASeguir(ci)
    ? i18n("A série sai da fileira. Ela volta quando você assistir um episódio novo.")
    : i18n("O ponto onde você parou é apagado. O título volta para a fileira se você assistir de novo.");
  *kicker = "Continuar assistindo";
  snprintf(pergunta, n, i18n("Tirar %s da fileira?"), ci->titulo);
  if (confExtra >= 0 && confExtra < nExtras) {
    const CtxExtra *x0 = &extras[confExtra];
    snprintf(pergunta, n, i18n(x0->pergunta ? x0->pergunta : "%s"), ci->titulo);
    *texto = i18n(x0->texto ? x0->texto : "");
    *kicker = x0->kicker ? x0->kicker : "";
    botao = x0->rot;
  }
  return botao;
}

static void desenhaConfirmar(const CatItem *ci, float a) {
  char pergunta[240];
  const char *texto, *kicker, *botao = confTextos(ci, pergunta, sizeof pergunta, &texto, &kicker);
  const float pad = MODAL21_PERGUNTA_PAD;
  const float pw = MODAL21_PERGUNTA_W;
  const float tw = pw - 2.0f * pad;
  // A pergunta e o titulo; so a que nao cabe na linha da hora desce para o corpo.
  int noTopo = (float)txt_largura(TXT_PAPEL_TITLE, pergunta) <= tw - 160.0f;
  float hPerg = noTopo ? -10.0f : txt_bloco_corta_bruto(TXT_PAPEL_BODY_L_STRONG, pergunta, GFX_TOK_BYTES(NV_C_GLASS_FG), 0.0f, 0.0f, tw, 34.0f, 0.0f, 2);
  float hTxt  = txt_bloco_corta_bruto(TXT_PAPEL_BODY_L, texto, GFX_TOK_BYTES(NV_C_GLASS_FG), 0.0f, 0.0f, tw, MODAL21_LINHA, 0.0f, 4);
  float alt   = pad + MODAL21_CAB_H + hPerg + 10.0f + hTxt + MODAL21_ACOES_VAO + MODAL21_BOTAO_H + pad;
  float x = (NV_TELA_W - pw) * 0.5f;
  float y = (NV_TELA_H - alt) * 0.5f;
  GfxRect box = { x, y, pw, alt };
  modal21_desenhar_fundo((GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, box, (float)NV_R_ISLAND, a);
  if (aberto && a > 0.5f && ponteiro_ativo()) {
    ponteiro_camada();
    ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, ponteiroCtxFora, 0, 0);
    ponteiro_alvo(box.x, box.y, box.w, box.h, NULL, NULL, 0, 0);
  }
  y = modal21_cabecalho_relogio(box, pad, box.y + pad, noTopo ? pergunta : i18n((kicker && kicker[0]) ? kicker : "Confirmar"), a);
  if (!noTopo) txt_bloco_corta_bruto(TXT_PAPEL_BODY_L_STRONG, pergunta, GFX_TOK_BYTES(NV_C_GLASS_FG),
                        box.x + pad, y, tw, 34.0f, a, 2);
  y += hPerg + 10.0f;
  txt_bloco_corta_bruto(TXT_PAPEL_BODY_L, texto, GFX_TOK_BYTES(NV_C_GLASS_FG),
                        box.x + pad, y, tw, MODAL21_LINHA, a * GFX_TOK_A(NV_C_GLASS_FG_66), 4);
  {
    const char *r0 = i18n("Cancelar"), *r1 = i18n(botao);
    float natW[2] = { modal21_botao_largura(r0, NULL), modal21_botao_largura(r1, NULL) };
    float outW[2] = { natW[0], natW[1] };
    modal21_botoes_dividir(tw, 2, natW, outW);
    float by = box.y + box.h - pad - MODAL21_BOTAO_H, bx = box.x + pad;
    modal21_botao((GfxRect){ bx, by, outW[0], MODAL21_BOTAO_H }, r0, NULL, confFoco == 1, MODAL21_BTN_NORMAL, a);
    modal21_botao((GfxRect){ bx + outW[0] + MODAL21_BOTAO_GAP, by, outW[1], MODAL21_BOTAO_H }, r1, NULL, confFoco == 0, MODAL21_BTN_PERIGO, a);
    if (aberto && a > 0.5f && ponteiro_ativo()) {
      ponteiro_alvo(bx, by, outW[0], MODAL21_BOTAO_H, ponteiroConfFoco, ponteiroConfOk, 1, 0);
      ponteiro_alvo(bx + outW[0] + MODAL21_BOTAO_GAP, by, outW[1], MODAL21_BOTAO_H, ponteiroConfFoco, ponteiroConfOk, 0, 0);
    }
  }
}

// A CONFIRMACAO NA ILHA DO MENU DA HOME (M9, YBbhc): 520 de largura no lugar do
// menu, 32 de ar, kicker 18/700, a pergunta em 28/700, o apoio em 21/400 e os
// dois botoes de 56 empilhados; em foco, a mesma placa de acento das linhas.
#define CONF_MENU_W   520.0f
#define CONF_MENU_PAD  32.0f
#define CONF_MENU_BT   56.0f
static float confMenuTextos(const CatItem *ci, float x, float y, float a) {
  char pergunta[240];
  const char *texto, *kicker;
  const float w = CONF_MENU_W - 2.0f * CONF_MENU_PAD, vao = (float)NV_SP_ITEMS;
  TxtLinha tk;
  confTextos(ci, pergunta, sizeof pergunta, &texto, &kicker);
  { char up[160];
    idioma_maiusc_em(ajustes_idioma(), up, sizeof up, i18n(kicker));
    tk = txt_linha_corta_bruta(TXT_PAPEL_LABEL_S, up, GFX_TOK_BYTES(NV_C_GLASS_FG_6), 255, w);
    if (a > 0.0f) txt_tracking(TXT_PAPEL_LABEL_S, up, GFX_TOK_BYTES(NV_C_GLASS_FG_6), x, y, GFX_TOK_A(NV_C_GLASS_FG_6) * a, 2.0f); }
  float h = (float)tk.h + vao;
  h += txt_bloco_corta_bruto(TXT_PAPEL_TITLE, pergunta, GFX_TOK_BYTES(NV_C_GLASS_FG), x, y + h, w, 38.0f, a, 2) + vao;
  h += txt_bloco_corta_bruto(TXT_PAPEL_BODY, texto, GFX_TOK_BYTES(NV_C_GLASS_FG_3), x, y + h, w, 28.0f,
                             GFX_TOK_A(NV_C_GLASS_FG_3) * a, 4);
  return h;
}
static GfxRect confMenuCaixa(const CatItem *ci, GfxRect menu) {
  float h = 2.0f * CONF_MENU_PAD + confMenuTextos(ci, 0.0f, 0.0f, 0.0f) + (float)NV_SP_ITEMS +
            2.0f * (float)NV_SP_BUTTONS + 2.0f * CONF_MENU_BT;
  GfxRect r = { menu.x, menu.y, CONF_MENU_W, h };
  if (r.x + r.w > NV_TELA_W - CTX_BORDA) r.x = NV_TELA_W - CTX_BORDA - r.w;
  if (r.y + r.h > NV_TELA_H - CTX_BORDA) r.y = NV_TELA_H - CTX_BORDA - r.h;
  return r;
}
static void confMenuBotao(GfxRect r, const char *rot, const char *icone, float f, float a) {
  float k = anim_clamp(f, 0.0f, 1.0f);
  unsigned tinta = ajustes_tinta_sobre_acento();
  int cr = (int)anim_mistura((float)((NV_C_GLASS_FG_2 >> 24) & 255u), (float)((tinta >> 16) & 255u), tintaVira(k));
  int cg = (int)anim_mistura((float)((NV_C_GLASS_FG_2 >> 16) & 255u), (float)((tinta >> 8) & 255u), tintaVira(k));
  int cb = (int)anim_mistura((float)((NV_C_GLASS_FG_2 >> 8) & 255u), (float)(tinta & 255u), tintaVira(k));
  float lum = anim_mistura(GFX_TOK_A(NV_C_GLASS_FG_2), 1.0f, k) * a;
  // O miolo e centrado: a largura anda com o foco, sem pular na troca de peso.
  float tw = anim_mistura((float)txt_linha_corta(TXT_PAPEL_LABEL, rot, 255, 255, 255, 255, r.w - 96.0f).w,
                          (float)txt_linha_corta(TXT_PAPEL_BODY_L_STRONG, rot, 255, 255, 255, 255, r.w - 96.0f).w, k);
  float lw = tw + (icone ? 24.0f + (float)NV_SP_BUTTONS : 0.0f), x = r.x + (r.w - lw) * 0.5f;
  if (k < 0.99f) corHomeCtx(r, r.h * 0.5f, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, (1.0f - k) * a);
  placaAcento(r, k, a);
  if (icone) {
    gfx_icone((GfxRect){ x, r.y + (r.h - 24.0f) * 0.5f, 24.0f, 24.0f }, icone, cr / 255.0f, cg / 255.0f, cb / 255.0f, lum);
    x += 24.0f + (float)NV_SP_BUTTONS;
  }
  rotuloPesos(TXT_PAPEL_LABEL, TXT_PAPEL_BODY_L_STRONG, rot, r.w - 96.0f, x, r.y + r.h * 0.5f,
              cr / 255.0f, cg / 255.0f, cb / 255.0f, lum, k);
}
static void confMenuDesenhar(const CatItem *ci, GfxRect p, float a) {
  if (a <= 0.004f) return;
  const float w = p.w - 2.0f * CONF_MENU_PAD;
  GfxRect r1 = { p.x + CONF_MENU_PAD, p.y + p.h - CONF_MENU_PAD - CONF_MENU_BT, w, CONF_MENU_BT };
  GfxRect r0 = { r1.x, r1.y - (float)NV_SP_BUTTONS - CONF_MENU_BT, w, CONF_MENU_BT };
  if (aberto && a > 0.5f && ponteiro_ativo()) {
    ponteiro_alvo(p.x, p.y, p.w, p.h, NULL, NULL, 0, 0);
    ponteiro_alvo(r0.x, r0.y, r0.w, r0.h, ponteiroConfFoco, ponteiroConfOk, 0, 0);
    ponteiro_alvo(r1.x, r1.y, r1.w, r1.h, ponteiroConfFoco, ponteiroConfOk, 1, 0);
  }
  // A pergunta sobe 12 px enquanto acende, no lugar das linhas que ja sairam.
  GfxTransforma t = gfx_transforma_ler(), b;
  if (!ajustes_animacoes_reduzidas()) gfx_transformar_sobre(0.0f, 0.0f, 1.0f, 0.0f, (1.0f - anim_clamp(a, 0.0f, 1.0f)) * (float)NV_MOTION_TEXT_DY);
  confMenuTextos(ci, p.x + CONF_MENU_PAD, p.y + CONF_MENU_PAD, a);
  // Empilhados: crescem no lugar, sem andar para o lado.
  b = itemIni(r1, &confAnim, 1, confFoco == 1, NV_FOCUS_SCALE, 1.0f);
  confMenuBotao(r1, i18n("Cancelar"), NULL, confAnim[1], a);
  gfx_transforma_por(b);
  b = itemIni(r0, &confAnim, 0, confFoco == 0, NV_FOCUS_SCALE, 1.0f);
  confMenuBotao(r0, i18n("Tirar da fileira"), "aj_circle-x", confAnim[0], a);
  gfx_transforma_por(b);
  gfx_transforma_por(t);
}

static void desenhaFolhaF06(Uint32 agora) {
  if (f06P5.estado == M21_FECHADO) return;
  modal21_p5_desenhar_fundo(&f06P5, 1.0f);
  float ca = f06P5.alfaConteudo;
  if (ca <= 0.01f) return;
  GfxRecorteAnt rec = modal21_p5_recorte_iniciar(&f06P5);
  GfxRect box = f06P5.destino;
  const float pad = MODAL21_FOLHA_PADX;
  const float rw = box.w - pad - MODAL21_FOLHA_DIR;
  const char *titulo = f06Item.titulo[0] ? f06Item.titulo : i18n("Continuar assistindo");
  float y = modal21_cabecalho_relogio(box, pad, box.y + MODAL21_FOLHA_PADY, titulo, ca);
  if (f06Prog[0]) {
    TxtLinha lp = txt_linha_corta_bruta(TXT_PAPEL_CAPTION, f06Prog, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, rw);
    txt_desenhar_alpha(lp, box.x + pad, y + (F06_SUB_H - (float)lp.h) * 0.5f, ca * GFX_TOK_A(NV_C_GLASS_FG_66));
    y += F06_SUB_H + MODAL21_ACOES_VAO;
  } else {
    y += 12.0f;
  }
  const char *r0 = i18n("Reproduzir");
  const char *r1 = i18n("Remover da fileira");
  const char *r1Arm = i18n("Remover?");
  float w0 = modal21_botao_largura(r0, NULL) + MODAL21_FOLHA_BOTAO_FOLGA;
  float w1 = modal21_p6_largura(r1, r1Arm) + MODAL21_FOLHA_BOTAO_FOLGA;
  float bx = box.x + pad;
  int empilha = w0 + MODAL21_BOTAO_GAP + w1 > rw;
  GfxRect br0 = { bx, y, w0, MODAL21_BOTAO_H };
  GfxRect br1 = empilha
    ? (GfxRect){ bx, y + MODAL21_BOTAO_H + 12.0f, w1, MODAL21_BOTAO_H }
    : (GfxRect){ bx + w0 + MODAL21_BOTAO_GAP, y, w1, MODAL21_BOTAO_H };
  modal21_botao(br0, r0, NULL, f06Foco == 0, MODAL21_BTN_NORMAL, ca);
  modal21_p6_desenhar(&f06P6, br1, r1, r1Arm, f06Foco == 1, agora, ca);
  if (f06Ativo && ca > 0.5f && ponteiro_ativo()) {
    ponteiro_camada();
    ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, ponteiroF06Fora, 0, 0);
    ponteiro_alvo(box.x, box.y, box.w, box.h, NULL, NULL, 0, 0);
    ponteiro_alvo(br0.x, br0.y, br0.w, br0.h, ponteiroF06Foco, ponteiroF06Ok, 0, 0);
    ponteiro_alvo(br1.x, br1.y, br1.w, br1.h, ponteiroF06Foco, ponteiroF06Ok, 1, 0);
  }
  modal21_p5_recorte_encerrar(rec);
}

// --- O MENU DE UMA LISTA ------------------------------------------------------
//
// Segurar OK num cartao de lista (Biblioteca > Listas) abre uma ilha mais larga
// que a do cartaz, porque ela carrega um RESUMO: a arte da pasta quando a fonte
// tem (so a conta Nuvio; ver col_capa — Trakt e Simkl nao dao imagem de lista),
// o nome, o que ha nela (a mistura "12 filmes · 4 séries" quando os itens
// baixados trazem os dois tipos; o Trakt devolve UM tipo por pedido, entao uma
// lista dele diz so o tipo que esta aberto), quem fez e quantas curtidas, e as
// capas dos primeiros itens. Tudo o que a fonte nao informa fica de fora: nada
// de "0 títulos" onde o dado nao existe.
#define CTXL_W       560.0f
#define CTXL_ARTE_H  150.0f
#define CTXL_CAPA_GAP 10.0f

// A arte da lista, quando a fonte tem uma: a capa da pasta de colecao da conta.
static const char *arteDaLista(const LstLista *l) {
  int i;
  if (l->fonte != LST_NUVIO || !l->colId[0]) return NULL;
  for (i = 0; i < col_n(); i++) {
    const ColFolder *f = col_folder(i);
    if (f && !strcmp(f->id, l->colId)) {
      const char *c = col_capa(f);
      return c && c[0] ? c : NULL;
    }
  }
  return NULL;
}

// "12 filmes · 4 séries", a partir dos itens ja baixados. Vazio ate chegarem.
static void misturaDaLista(const LstLista *l, char *dst, size_t n) {
  int total = lst_itens_n(), nf = 0, ns = 0, i;
  CatItem it;
  dst[0] = 0;
  for (i = 0; i < total && i < LST_ITENS_MAX; i++) {
    if (!lst_item(i, &it)) continue;
    if (!strcmp(it.tipo, "series") || it.nTemporadas > 0) ns++; else nf++;
  }
  if (nf + ns == 0) return;
  // So a primeira pagina chegou: a mistura dela nao e a da lista, e dizer
  // "8 filmes · 2 séries" de uma lista de 138 seria inventar o resto. Fica a
  // contagem que a fonte informa (quem chama).
  if (l->itens > nf + ns) return;
  if (nf && ns) {
    snprintf(dst, n, "%d %s \xc2\xb7 %d %s", nf, i18n(nf == 1 ? "filme" : "filmes"),
             ns, i18n(ns == 1 ? "série" : "séries"));
    return;
  }
  { int q = nf ? nf : ns;
    snprintf(dst, n, "%d %s", q, nf ? i18n(q == 1 ? "filme" : "filmes")
                                    : i18n(q == 1 ? "série" : "séries")); }
}

static float opTopo(int i) {   // topo da linha i a partir do inicio da lista
  return (float)i * (CTX_LINHA + CTX_GAP);
}
static float opsTotal(void) { return nOps > 0 ? opTopo(nOps) - CTX_GAP : 0.0f; }

static void desenhaFil(float a) {
  const float pad = CTX_ILHA_PAD;
  const float larg = 560.0f;
  char kick[96];
  TxtLinha n;
  float x, y, alt, hx, hy;
  GfxRect origem = { 0, 0, 0, 0 };
  int i;
  snprintf(kick, sizeof kick, "%s", i18n(sensefileira_eh(filChave) ? (senseAviso ? senseAviso : "Gerado pelo Sense") :
                                     filPastaId[0] ? "Coleção" : "Fileira"));
  n = txt_linha_corta(TXT_ILHA_NOME, filTitulo, 243, 242, 239, 255, larg - 2.0f * (pad + 20.0f));
  alt = pad * 2.0f + 12.0f + 22.0f + n.h + 18.0f + (float)nOps * (CTX_LINHA + CTX_GAP);
  x = (NV_TELA_W - larg) * 0.5f;
  y = (NV_TELA_H - alt) * 0.5f;
  // AO LADO DO CARTAO (prancha C1zta/IF3KN; dono, 14/12/2026): o menu da
  // fileira/colecao nasce a direita do cartao em foco (24 px de vao), com o
  // topo ~90 px acima dele; sem espaco a direita, vai para a esquerda.
  { GfxRect fr;
    if (home_ancora_foco(&fr) && fr.w > 8.0f && fr.h > 8.0f) {
      fr = ctxDaHome(fr);
      float xd = fr.x + fr.w + 24.0f, xe = fr.x - larg - 24.0f;
      if (xd + larg <= NV_TELA_W - CTX_BORDA) x = xd;
      else if (xe >= CTX_BORDA) x = xe;
      y = fr.y - 90.0f;
      origem = fr;
    } }
  if (y + alt > NV_TELA_H - CTX_BORDA) y = NV_TELA_H - CTX_BORDA - alt;
  if (y < CTX_BORDA) y = CTX_BORDA;
  { GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
    gfx_cor(tela, 0.0f, 0, 0, 0, 0.55f * a); }
  if (aberto && a > 0.5f && ponteiro_ativo()) {
    ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, ponteiroCtxFora, 0, 0);
    ponteiro_alvo(x, y, larg, alt, NULL, NULL, 0, 0);
  }
  if (origem.w <= 0.0f && !ajustes_animacoes_reduzidas()) y += (1.0f - a) * (float)NV_MOTION_ENTER_DY;
  GfxRect cx = caixaNasce((GfxRect){ x, y, larg, alt }, origem.w > 0.0f ? &origem : NULL, 0);
  ilhaCtx(cx, raioCabe(cx, CTX_ILHA_RAIO), a);
  GfxRecorteAnt rec = { 0 };
  const int cresce = cx.w != larg || cx.h != alt;
  if (cresce) rec = gfx_recorte_dentro(cx.x, cx.y, cx.w, cx.h);
  hx = x + pad + 20.0f;
  hy = y + pad + 12.0f;
  kickerCtx(kick, hx, hy, a);
  hy += 22.0f;
  txt_desenhar_alpha(n, hx, hy, a);
  hy += n.h + 18.0f;
  for (i = 0; i < nOps; i++) {
    float by = hy + CTX_GAP + (float)i * (CTX_LINHA + CTX_GAP) - CTX_GAP;
    GfxRect r = { x + pad, by, larg - pad * 2.0f, CTX_LINHA };
    int ac = ops[i].acao;
    const char *icone = ac == OP_F_FIXAR ? "aj_folders" : ac == OP_ESTILO ? "aj_rows-3"
                      : ac == OP_F_OCULTAR ? "aj_eye-off" : ac == OP_F_VISTOS ? "aj_eye"
                      : ac == OP_SENSE_REGENERAR ? "aj_rotate-ccw-clock"
                      : ac == OP_SENSE_AUTO_DIARIO ? "aj_calendar"
                      : ac == OP_SENSE_REMOVER ? "aj_trash-2" : "aj_rows-3";
    if (aberto && a > 0.5f)
      ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroCtxOpcao, NULL, i, 0);
    // Linha em foco na pilula de acento, como o menu do titulo (IF3KN).
    const float chega = linhaChega(i);
    GfxTransforma t = opcaoIni(r, i, chega);
    linhaCtxAcento(r, ops[i].rot, icone, focoAnim[i], a * chega, 0);
    gfx_transforma_por(t);
  }
  if (cresce) gfx_recorte_voltar(rec);
}

// B0-M1.4: o esqueleto só aparece quando a lista ainda espera após 150 ms.
// Metadados e capas revelam na geometria final, sem deslocamento nem desfoque novo.
static float listaRevelacao(Uint32 chegou, Uint32 duracao) {
  if (!chegou || chegou > listaQuadro) return 0.0f;
  return anim_clamp((float)(listaQuadro - chegou) / (float)duracao, 0.0f, 1.0f);
}

// Esqueleto do menu da lista (B4-03): luz de 12% a 5% na diagonal.
static void esqueletoListaTv(GfxRect r, float raio, float a) {
  static const float pos[2] = { 0.0f, 1.0f };
  unsigned cor[2] = { corEscalaAlfa(COR_BRANCO(0x1Fu), a), corEscalaAlfa(COR_BRANCO(0x0Eu), a) };
  gfx_degrade(r, raio, r.w > r.h, 2, pos, cor);
}

static void desenhaLista(float a, Uint32 agora) {
  const LstLista *l = &lista;
  const char *arte = arteDaLista(l);
  char mix[96], quem[160], kick[96];
  TxtLinha n, m, q;
  float x, y, alt, hx, hy, hw, cy;
  int i, temQuem, carregando = lst_itens_carregando() > 0;
  GfxRect origem = { 0, 0, 0, 0 };
  const int tv = !layout_desktop_ativo() && !layout_modo_mobile();
  const int transicao = tv && !gfx_efeitos_minimos();
  const float largura = tv ? 520.0f : CTXL_W;
  const float pad = tv ? 28.0f : CTX_ILHA_PAD;
  const float recuo = tv ? pad : pad + 20.0f;
  const float linha = tv ? BOTAO_H_SECUNDARIO : CTX_LINHA;
  const float gap = CTX_GAP;
  const float depoisDasCapas = tv ? 33.0f : 14.0f;
  const int reduzida = ajustes_animacoes_reduzidas() || anim_politica_reduzida;
  const Uint32 capaMs = reduzida ? 120 : 160;
  const float capaW = tv ? 71.0f
    : (CTXL_W - 2.0f * (pad + 20.0f) - (CTXL_CAPAS - 1) * CTXL_CAPA_GAP) / CTXL_CAPAS;
  if (transicao && aberto) {
    Uint32 rel = agora ? agora : SDL_GetTicks();
    if (!listaAbertaEm) listaAbertaEm = rel;
    listaQuadro = (rel >= listaAbertaEm ? rel - listaAbertaEm : 0u) + 1u;
    if (!carregando && !listaMetaEm) listaMetaEm = listaQuadro;
    if (carregando && !listaMetaEm && listaQuadro > 150u) listaMostrouEsqueleto = 1;
  }
  const float capaH = tv ? 105.0f : capaW * 1.5f;

  if (tv) {
    int total = l->itens;
    if (total < 0 && !carregando) total = lst_itens_n();
    mix[0] = 0;
    if (total >= 0)
      snprintf(mix, sizeof mix, i18n(total == 1 ? "%d título" : "%d títulos"), total);
    // Lista da conta Nuvio so a propria pessoa ve (B4-04).
    if (l->fonte == LST_TRAKT || l->fonte == LST_NUVIO) {
      size_t usado = strlen(mix);
      snprintf(mix + usado, sizeof mix - usado, "%s%s", usado ? " · " : "",
               i18n(l->privada || l->fonte == LST_NUVIO ? "privada" : "pública"));
    }
  } else misturaDaLista(l, mix, sizeof mix);
  if (!tv && !mix[0]) {
    if (l->itens >= 0) snprintf(mix, sizeof mix, "%d %s", l->itens, i18n(l->itens == 1 ? "título" : "títulos"));
    else snprintf(mix, sizeof mix, "%s", carregando ? i18n("Carregando…") : "");
  }
  quem[0] = 0;
  if (l->autor[0]) snprintf(quem, sizeof quem, "%s %s", i18n("por"), l->autor);
  if (l->curtidas > 0) {
    char c[48];
    snprintf(c, sizeof c, "%d %s", l->curtidas, i18n(l->curtidas == 1 ? "curtida" : "curtidas"));
    if (quem[0]) { size_t k = strlen(quem); snprintf(quem + k, sizeof quem - k, " \xc2\xb7 %s", c); }
    else snprintf(quem, sizeof quem, "%s", c);
  }
  temQuem = !tv && quem[0] != 0;
  {
    const char *fonteNome = l->fonte == LST_TRAKT ? "Trakt"
                          : l->fonte == LST_SIMKL ? "Simkl"
                          : l->fonte == LST_MDB ? "MDBList"
                          : l->fonte == LST_SERVIDOR ? i18n("Servidores pessoais")
                          : "Nuvio";
    snprintf(kick, sizeof kick, "%s \xc2\xb7 %s", i18n("Lista"), fonteNome);
  }

  hw = largura - 2.0f * recuo;
  n = txt_linha_corta_bruta(tv ? TXT_VOD_28B : TXT_ILHA_NOME, l->titulo, 243, 242, 239, 255, hw);
  m = txt_linha_corta_bruta(tv ? TXT_VOD_16M : TXT_ILHA_APOIO, mix, 243, 242, 239, 255, hw);
  q = txt_linha_corta_bruta(TXT_ILHA_APOIO, quem, 243, 242, 239, 255, hw);
  const int metaH = tv ? 19 : m.h;
  const float metaA = transicao && listaMostrouEsqueleto ? listaRevelacao(listaMetaEm, 120) : 1.0f;
  const float capaGap = tv ? (hw - CTXL_CAPAS * capaW) / (CTXL_CAPAS - 1) : CTXL_CAPA_GAP;

  const float capaTopoTv = 124.0f;
  const float alturaArte = arte ? CTXL_ARTE_H + 12.0f : 0.0f;
  alt = alturaArte + capaH + depoisDasCapas + (float)nOps * (linha + gap);
  if (tv) alt += capaTopoTv + pad - gap;
  else alt += pad * 2.0f + 12.0f + 22.0f + n.h + 6.0f + metaH
                + (temQuem ? 4.0f + q.h : 0.0f) + 18.0f;
  x = (NV_TELA_W - largura) * 0.5f;
  y = (NV_TELA_H - alt) * 0.5f;
  if (tv && listaAncora.w > 0.0f) {
    const float escala = gfx_escala();
    GfxRect ancora = {listaAncora.x / escala, listaAncora.y / escala,
                      listaAncora.w / escala, listaAncora.h / escala};
    x = ctxXCartaz(ancora, largura, pad);
    y = ancora.y - 7.0f;
    origem = ancora;
  }
  if (y + alt > NV_TELA_H - CTX_BORDA) y = NV_TELA_H - CTX_BORDA - alt;
  if (y < CTX_BORDA) y = CTX_BORDA;

  corHomeCtx((GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, 0.0f, NV_C_VEU_TELA_SOLIDO, a);
  ctxVeuQuadro = GFX_TOK_A(NV_C_VEU_TELA_SOLIDO) * a;
  if (tv && listaDesenharOrigem) listaDesenharOrigem(l, a);
  if (aberto && a > 0.5f && ponteiro_ativo()) {
    ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, ponteiroCtxFora, 0, 0);
    ponteiro_alvo(x, y, largura, alt, NULL, NULL, 0, 0);
  }
  GfxRecorteAnt rec = { 0 };
  int cresce = 0;
  if (tv) {
    GfxRect cx = caixaNasce((GfxRect){ x, y, largura, alt }, origem.w > 0.0f ? &origem : NULL, 0);
    cartaoSolidoF06(cx, raioCabe(cx, (float)NV_R_PANEL), 56.0f, COR_PRETO(0xCCu), a);
    cresce = cx.w != largura || cx.h != alt;
    if (cresce) rec = gfx_recorte_dentro(cx.x, cx.y, cx.w, cx.h);
  } else {
    y += (1.0f - a) * 16.0f;
    ilhaCtx((GfxRect){ x, y, largura, alt }, CTX_ILHA_RAIO, a);
  }

  cy = y + pad;
  if (arte) {
    GfxRect r = { x + pad, cy, largura - 2.0f * pad, CTXL_ARTE_H };
    GLuint t = tex_obter_larg(arte, r.w);
    float raio = 22.0f / r.h;
    if (t) {
      gfx_tex_aspect_atual = tex_aspecto(arte);
      gfx_rect(r, t, GFX_CARD, 0, 0, 0, raio, 0, 0, 0, a);
      gfx_tex_aspect_atual = 0.0f;
    } else gfx_cor(r, raio, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, a);
    cy += CTXL_ARTE_H + 12.0f;
  }
  hx = x + recuo;
  if (tv) {
    TxtLinha origem = txt_linha_corta_bruta(TXT_VOD_16M, kick, 243, 242, 239, 255, hw);
    txt_desenhar_alpha(origem, hx, cy, .66f * a);
    txt_desenhar_alpha(n, hx, cy + 23.0f, a);
    hy = cy + 61.0f;
  } else {
    hy = cy + 12.0f;
    kickerCtx(kick, hx, hy, a);
    hy += 22.0f;
    txt_desenhar_alpha(n, hx, hy, a);
    hy += n.h + 6.0f;
  }
  if (transicao && listaMostrouEsqueleto && metaA < 1.0f) {
    GfxRect barra = {hx, hy + (metaH - 14.0f) * .5f, 180.0f, 14.0f};
    if (tv) esqueletoListaTv(barra, 7.0f, (1.0f - metaA) * a);
    else corHomeCtx(barra, 7.0f, NV_C_BIBLIO_LOAD, (1.0f - metaA) * a);
  }
  if (metaA > 0.0f && (!transicao || !carregando)) txt_desenhar_alpha(m, hx, hy, (tv ? GFX_TOK_A(NV_C_GLASS_FG_66) : .72f) * a * metaA);
  if (tv) hy = y + alturaArte + capaTopoTv;
  else {
    hy += metaH + 4.0f;
    if (temQuem) { txt_desenhar_alpha(q, hx, hy, .5f * a); hy += q.h; }
    hy += 18.0f;
  }

  // AS CAPAS DOS PRIMEIROS ITENS. Sem item ainda, o esqueleto marca o lugar.
  for (i = 0; i < CTXL_CAPAS; i++) {
    GfxRect r = { hx + i * (capaW + capaGap), hy, capaW, capaH };
    float raio = (tv ? (float)NV_R_BADGE : 10.0f) / capaH;
    CatItem it = {0};
    const char *u = NULL;
    GLuint t = 0;
    // Mesma regra dos cartazes de fileira (#708): o servico de posteres
    // personalizados tambem vale na capa da lista Popular/Ver tudo.
    if (lst_item(i, &it)) {
      u = posterprov_card_addon(it.origem, it.imdb, it.tmdb, it.tipo, it.poster);
      if (u && !u[0]) u = NULL;
      if (!u) u = it.backdrop[0] ? it.backdrop : NULL;
    }
    if (u) t = tex_obter_larg(u, capaW);
    float capaA = t ? 1.0f : 0.0f;
    if (transicao && t) {
      if (aberto && !listaCapasEm[i]) listaCapasEm[i] = listaQuadro;
      capaA = listaRevelacao(listaCapasEm[i], capaMs);
    }
    int vaga = u || carregando || i == 0 || lst_itens_n() > i || l->itens > i;
    int mostrarPlaceholder = !transicao || listaMostrouEsqueleto || (!carregando && !t && l->itens > i);
    if (vaga && capaA < 1.0f && mostrarPlaceholder) {
      if (tv) esqueletoListaTv(r, (float)NV_R_BADGE, (1.0f - capaA) * a);
      else gfx_cor(r, raio, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B,
                   (1.0f - capaA) * a);
    }
    if (capaA > 0.0f && tv) gfx_arte_cover(r, t, tex_aspecto(u), (float)NV_R_BADGE, 0, a * capaA);
    else if (capaA > 0.0f) {
      gfx_tex_aspect_atual = tex_aspecto(u);
      gfx_rect(r, t, GFX_CARD, 0, 0, 0, raio, 0, 0, 0, a * capaA);
      gfx_tex_aspect_atual = 0.0f;
    }
  }
  if (tv) {
    GfxRect divisor = {hx, hy + capaH + 16.0f, hw, 1.0f};
    gfx_cor(divisor, 0, 1, 1, 1, ((NV_C_GLASS_DIVIDER & 255u) / 255.0f) * a);
  }
  hy += capaH + depoisDasCapas;

  for (i = 0; i < nOps; i++) {
    float by = hy + (float)i * (linha + gap);
    GfxRect r = { x + pad, by, largura - pad * 2.0f, linha };
    const char *icone;
    if (ops[i].acao == OP_L_COMPARTILHAR) icone = "aj_share-2";
    else if (ops[i].acao == OP_L_OPCOES) icone = "aj_ellipsis";
    else if (tv)
      icone = ops[i].acao == OP_L_ABRIR ? "aj_list"
            : ops[i].acao == OP_L_FIXAR ? "aj_pin" : "aj_house";
    else
      icone = ops[i].acao == OP_L_ABRIR ? "aj_library"
            : ops[i].acao == OP_L_FIXAR ? "aj_folders" : "aj_rows-3";
    if (aberto && a > 0.5f)
      ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroCtxOpcao, NULL, i, 0);
    const float chega = linhaChega(i);
    GfxTransforma t = opcaoIni(r, i, chega);
    if (tv) linhaCtxSolida(r, ops[i].rot, icone, focoAnim[i], a * chega);
    else linhaCtxTinta(r, ops[i].rot, icone, focoAnim[i], a * chega, -1.0f, 0);
    gfx_transforma_por(t);
  }
  if (cresce) gfx_recorte_voltar(rec);
}

// ---- A LINHA EXPANDIDA DO PAINEL DE SALVOS (ver ctxmenu.h) ----
#define IL_PAD    18.0f
#define IL_PILULA 50.0f
#ifdef NV_TOUCH_UI
static GfxRect inlineRecorte;
static int inlineRecorteValido;
void ctx_inline_recorte(GfxRect r) { inlineRecorte = r; inlineRecorteValido = r.w > 0 && r.h > 0; }
int ctx_inline_painel_ativo(void) { return aberto && modoInline() && pagina == 0; }
#endif
void ctx_inline_pedir(int on) { inlinePend = on; }
static int modoInline(void) { return inlineOn && doPainel && !doSocial && !doLista && !soFileira; }
float ctx_estilo_t(void) { return estPag; }
float ctx_inline_t(void) { return modoInline() ? (anim < 0.0f ? 0.0f : anim > 1.0f ? 1.0f : anim) : 0.0f; }
static CtxInfoEstado estInline(const CatItem *ci) {
  CtxInfoEstado e; e.salvo = tituloSalvo(ci); e.visto = historicoDe(ci); return e;
}
// Rotulo da pilula inline: curto no que ja e obvio no cartao, claro nas acoes
// extras habilitadas no painel.
static const char *pilulaRot(int i, const CatItem *ci) {
  switch (ops[i].acao) {
    case OP_LISTA:           return tituloSalvo(ci) ? "Tirar dos salvos" : "Salvar";
    case OP_ADD_LISTA:       return "Adicionar a uma lista";
    case OP_ASSISTIDO:       return historicoDe(ci) == 1 ? "Desmarcar como visto" : "Marcar como visto";
    case OP_CATEGORIA:       return "Mover para categoria";
    case OP_TIRAR_CONTINUAR: return "Tirar de Continuar assistindo";
    case OP_P_ABRIR:         return "Abrir";
    default:                 return ops[i].rot;
  }
}
// COMPACTO (faixaH <= 0, a Dock do Fluxo 04 D2-05 KiqvC): o bloco de acoes
// embaixo da faixa de arte do cartao. Linhas de 668x58 (raio 16) em x+14, a
// 14 do topo, passo 62; antes do grupo de remover (Tirar de Continuar / Tirar
// dos salvos) um divisor branco a 10 % 4 abaixo da linha e mais 8 de ar; 14
// livres no fim.
#define ILC_H   58.0f
static int grupoRemover(int acao) { return acao == OP_TIRAR_CONTINUAR || acao == OP_LISTA; }
static float inlineLayoutCompactoV(float w, GfxRect *out, float *divY) {
  float y = 14.0f;
  int i, viuRemover = 0;
  if (divY) *divY = -1.0f;
  for (i = 0; i < nOps; i++) {
    if (grupoRemover(ops[i].acao) && !viuRemover) {
      viuRemover = 1;
      if (i > 0) { y += 4.0f - 4.0f; if (divY) *divY = y; y += 8.0f; }
    }
    if (out) out[i] = (GfxRect){ 14.0f, y, w - 28.0f, ILC_H };
    y += ILC_H + 4.0f;
  }
  return y - 4.0f + 14.0f;
}
static int inlineLayoutCompacto(const CatItem *ci, float w, GfxRect *out) {
  (void)ci; inlineLayoutCompactoV(w, out, NULL); return nOps;
}
static int inlineLayoutPills(const CatItem *ci, float w, float faixaH, float hi, GfxRect *out) {
  const float gap = 10.0f;
  float cx = IL_PAD + 6.0f, cw = w - 2.0f * (IL_PAD + 6.0f);
  float py = IL_PAD + faixaH + 14.0f + hi + 14.0f;
  if (faixaH <= 0.0f) return inlineLayoutCompacto(ci, w, out);
  float x = cx, y = py;
  int rows = 1, col = 0;
  for (int i = 0; i < nOps; i++) {
    float pw = 20.0f + 10.0f + (float)txt_linha(TXT_CAPTION2, pilulaRot(i, ci), 255, 255, 255, 255).w + 26.0f;
    if (pw > cw) pw = cw;
    if (col > 0 && x + pw > cx + cw + 0.5f) {
      x = cx;
      y += IL_PILULA + gap;
      rows++;
      col = 0;
    }
    if (out) out[i] = (GfxRect){ x, y, pw, IL_PILULA };
    x += pw + gap;
    col++;
  }
  return rows;
}
#ifdef NV_TOUCH_UI
static void inlineAcoes(const CatItem *ci, float w, float faixaH, float hi, GfxRect *r) {
  inlineLayoutPills(ci, w, faixaH, hi, r);
}
int ctx_inline_foco_rect(float w, float faixaH, GfxRect *r) {
  const CatItem *ci = itemAtual();
  if (!r || !ci || !ctx_inline_painel_ativo() || foco < 0 || foco >= nOps) return 0;
  CtxInfoEstado e = estInline(ci); GfxRect acoes[CTX_MAX];
  float hi = ctxinfo_compacto(ci, &e, 0, 0, w - 2 * (IL_PAD + 6), 0, 0);
  inlineAcoes(ci, w, faixaH, hi, acoes); *r = acoes[foco];
  return foco + 1;
}
#endif
float ctx_inline_altura(float w, float faixaH) {
  const CatItem *ci = itemAtual();
  CtxInfoEstado e;
  float hi;
  int rows;
  if (!ci || !modoInline()) return 0.0f;
  if (faixaH <= 0.0f) { (void)rows; return inlineLayoutCompactoV(w, NULL, NULL); }
  e = estInline(ci);
  hi = ctxinfo_compacto(ci, &e, 0, 0, w - 2.0f * (IL_PAD + 6.0f), 0, 0);
  rows = inlineLayoutPills(ci, w, faixaH, hi, NULL);
  if (rows < 1) rows = 1;
  return IL_PAD + faixaH + 14.0f + hi + 14.0f
       + (float)rows * IL_PILULA + (float)(rows - 1) * 10.0f + IL_PAD;
}
// As tintas dos menus da Dock que a prancha escreve em hex (D2-05, D5-08).
#define CTX_DK_COR(r, g, b) (((unsigned)(r) << 24) | ((unsigned)(g) << 16) | ((unsigned)(b) << 8) | 255u)
#define CTX_DK_TINTA     CTX_DK_COR(0x10, 0x19, 0x34)
#define CTX_DK_TINTA_BTN CTX_DK_COR(0x10, 0x18, 0x28)
#define CTX_DK_PERIGO_IC CTX_DK_COR(0xFF, 0xB9, 0xB4)
#define CTX_DK_PERIGO_TX CTX_DK_COR(0xFF, 0xC6, 0xC1)
static float dkCtxTexto(int corpo, int peso, const char *txt, unsigned cor, float x, float y, float h, float maxW, float a) {
  TxtLinha t = maxW > 0.0f ? txt_linha_corta(txt_papel_vod(corpo, peso), txt, 255, 255, 255, 255, maxW)
                           : txt_linha(txt_papel_vod(corpo, peso), txt, 255, 255, 255, 255);
  txt_desenhar_tom(t, x, y + (h - (float)t.h) * 0.5f, GFX_TOK_RGB(cor), GFX_TOK_A(cor) * a);
  return (float)t.w;
}
void ctx_inline_desenhar(float x, float y, float w, float faixaH, float a) {
#ifdef NV_TOUCH_UI
  GfxRect recorteAtual = inlineRecorte;
  int temRecorte = inlineRecorteValido;
  inlineRecorteValido = 0;
#endif
  const CatItem *ci = itemAtual();
  CtxInfoEstado e;
  GfxRect acoes[CTX_MAX];
  float cx = x + IL_PAD + 6.0f, cw = w - 2.0f * (IL_PAD + 6.0f), hi;
  int i;
  float ar, ag, ab;
  if (!ci || !modoInline() || a < 0.01f) return;
  if (faixaH <= 0.0f) {
    float divY;
    inlineLayoutCompactoV(w, acoes, &divY);
    if (divY >= 0.0f) gfx_cor((GfxRect){ x, y + divY, w, 1.0f }, 0.0f, 1, 1, 1, 0.102f * a);
    for (i = 0; i < nOps; i++) {
      GfxRect r = { x + acoes[i].x, y + acoes[i].y, acoes[i].w, acoes[i].h };
      float f = anim_clamp(focoAnim[i], 0.0f, 1.0f);
      int perigo = ops[i].acao == OP_LISTA && tituloSalvo(ci), seta = ops[i].acao == OP_P_ABRIR || ops[i].acao == OP_CATEGORIA;
      const char *icone = "aj_info";
      // D2-05: icone $glass-fg-88, seta $glass-fg-66 e rotulo $glass-fg.
      unsigned icCor = NV_C_GLASS_FG_88, txCor = NV_C_GLASS_FG, stCor = NV_C_GLASS_FG_66;
      switch (ops[i].acao) {
        case OP_P_ABRIR:         icone = "aj_play"; break;
        case OP_LISTA:           icone = tituloSalvo(ci) ? "aj_bookmark-x" : "aj_bookmark"; break;
        case OP_ASSISTIDO:       icone = "aj_check-check"; break;
        case OP_CATEGORIA:       icone = "aj_folder-input"; break;
        case OP_TIRAR_CONTINUAR: icone = "aj_circle-minus"; break;
        default: break;
      }
      if (perigo) { icCor = CTX_DK_PERIGO_IC; txCor = CTX_DK_PERIGO_TX; }
      // Foco do menu (D2-05 i7Rsy2/gy00G): #F4F5F7, raio 16, tinta #101934, sem
      // contorno.
      if (aberto && a > 0.5f) ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroCtxOpcao, NULL, i, 0);
      GfxTransforma tr = opcaoIni(r, i, 1.0f);
      if (f > 0.01f) gfx_cor(r, 16.0f / r.h, GFX_TOK_RGB(NV_C_HOME21_C_F4F5F7FF), f * a);
      const float ti = tintaVira(f);
      icCor = corMistura(icCor, CTX_DK_TINTA, ti); txCor = corMistura(txCor, CTX_DK_TINTA, ti); stCor = corMistura(stCor, CTX_DK_TINTA, ti);
      gfx_icone((GfxRect){ r.x + 20.0f, r.y + 17.5f, 23.0f, 23.0f }, icone, GFX_TOK_RGB(icCor), GFX_TOK_A(icCor) * a);
      rotuloPesos(txt_papel_vod(21, 500), txt_papel_vod(21, 600), i18n(pilulaRot(i, ci)), r.w - 61.0f - 50.0f,
                  r.x + 61.0f, r.y + r.h * 0.5f, GFX_TOK_RGB(txCor), GFX_TOK_A(txCor) * a, f);
      if (seta) gfx_icone((GfxRect){ r.x + r.w - 42.0f, r.y + 18.0f, 22.0f, 22.0f }, "aj_chevron-right",
                          GFX_TOK_RGB(stCor), GFX_TOK_A(stCor) * a);
      gfx_transforma_por(tr);
    }
    return;
  }
  e = estInline(ci);
  logotitulo_desenhar(ci, ci->titulo, TXT_ILHA_NOME, cx + 6.0f, y + IL_PAD + faixaH - 16.0f - 52.0f,
                      300.0f, 52.0f, cw - 12.0f, a);
  hi = ctxinfo_compacto(ci, &e, cx, y + IL_PAD + faixaH + 14.0f, cw, a, 1);
  ajustes_acento(&ar, &ag, &ab);
  inlineLayoutPills(ci, w, faixaH, hi, acoes);
  for (i = 0; i < nOps; i++) {
    GfxRect r = { x + acoes[i].x, y + acoes[i].y, acoes[i].w, acoes[i].h };
    float f = focoAnim[i];
    const char *icone = "aj_info";
    TxtLinha t;
    float tw;
    switch (ops[i].acao) {
      case OP_LISTA:           icone = "aj_library"; break;
      case OP_ADD_LISTA:       icone = "aj_rows-3"; break;
      case OP_ASSISTIDO:       icone = historicoDe(ci) == 1 ? "aj_eye-off" : "aj_eye"; break;
      case OP_CATEGORIA:       icone = "aj_folders"; break;
      case OP_TIRAR_CONTINUAR: icone = "aj_x"; break;
      default: break;
    }
    gfx_cor(r, 0.5f, 1, 1, 1, (.07f + .05f * f) * a);
    if (f > 0.01f) gfx_cor(r, 0.5f, ar, ag, ab, .30f * f * a);
    if (aberto && a > 0.5f) {
#ifdef NV_TOUCH_UI
      if (telefoneui_ativo()) {
        if (temRecorte && ctx_inline_painel_ativo()) {
          float ax = fmaxf(r.x, recorteAtual.x), ay = fmaxf(r.y, recorteAtual.y);
          float ar2 = fminf(r.x + r.w, recorteAtual.x + recorteAtual.w);
          float ab2 = fminf(r.y + r.h, recorteAtual.y + recorteAtual.h);
          if (ar2 > ax && ab2 > ay) ponteiro_alvo(ax, ay, ar2 - ax, ab2 - ay, ponteiroCtxOpcao, NULL, i, 0);
        }
      } else
#endif
      ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroCtxOpcao, NULL, i, 0);
    }
    t = txt_linha_corta(TXT_CAPTION2, pilulaRot(i, ci), 243, 242, 239, 255, r.w - 22.0f - 30.0f);
    tw = 30.0f + (float)t.w;
    gfx_icone((GfxRect){ r.x + (r.w - tw) * 0.5f, r.y + (r.h - 20.0f) * 0.5f, 20.0f, 20.0f },
              icone, .953f, .949f, .937f, (.7f + .3f * f) * a);
    txt_desenhar_alpha(t, r.x + (r.w - tw) * 0.5f + 30.0f, r.y + (r.h - (float)t.h) * 0.5f,
                       (.78f + .22f * f) * a);
  }
}

static void ctx_desenharCorpo_(Uint32 agora);
// O MENU DO OK LONGO nas abas da Dock, ancorado na linha dona (ctx_painel_ancora).
// Atividade e Amigos (D5-02 U6UT0l, D5-03 BWoEs): pop de 438 (#202023, raio 24,
// aro branco 14 %) 4 abaixo da linha e alinhado a direita dela, com a frase da
// linha de titulo e acoes de 410x52; o foco e o da linha ($solid-row-focus).
// Avisos (D5-08 yesP5): faixa de 696x114 DENTRO da lista, 8 abaixo da linha (a
// lista abre o vao, ctx_painel_t), com as acoes lado a lado.
void ctx_painel_ancora(GfxRect r) { ancoraPainel = r; }
void ctx_painel_titulo(const char *titulo, int emLinha) {
  snprintf(painelTit, sizeof painelTit, "%s", titulo ? titulo : "");
  painelEmLinha = emLinha;
}
static int painelVertical(void) { return doPainel && doSocial && pagina == 0 && ancoraPainel.w > 0.0f; }
float ctx_painel_t(void) { return painelVertical() && painelEmLinha ? anim_clamp(anim, 0.0f, 1.0f) : 0.0f; }
static int painelPerigo(int i) {
  int k = ops[i].acao - OP_EXTRA;
  return k >= 0 && k < nExtras && extras[k].confirmar;
}
static const char *painelIcone(int i, const CatItem *ci) {
  int k = ops[i].acao - OP_EXTRA;
  if (k >= 0 && k < nExtras && extras[k].icone) return extras[k].icone;
  if (ops[i].acao == OP_LISTA) return ci && tituloSalvo(ci) ? "aj_bookmark-x" : "aj_bookmark-plus";
  if (ops[i].acao == OP_ASSISTIDO) return ci && historicoDe(ci) == 1 ? "aj_undo-2" : "aj_check";
  return "aj_info";
}
static const char *painelRot(int i, const CatItem *ci, char *buf, size_t cap) {
  if (estadoOperacao == CTX_PENDENTE || !ci || !ci->imdb[0]) return i18n(ops[i].rot);
  if (ops[i].acao == OP_LISTA) {
    if (tituloSalvo(ci)) return i18n("Tirar dos salvos");
    snprintf(buf, cap, i18n("Salvar %s"), ci->titulo);
    return buf;
  }
  if (ops[i].acao == OP_ASSISTIDO) return i18n(historicoDe(ci) == 1 ? "Desmarcar como visto" : "Marcar como visto");
  return i18n(ops[i].rot);
}
static void painelSombra(GfxRect r, float raio, float dy, float blur, float alfa, float a) {
  unsigned al = (unsigned)(alfa * anim_clamp(a, 0.0f, 1.0f) + 0.5f);
  if (al) gfx_sombra_caixa(r, raio, 0.0f, dy, blur, al);
}
static void desenhaPainelVertical(float a) {
  const CatItem *ci = itemAtual();
  const char *tit = painelTit[0] ? painelTit : ci ? ci->titulo : "";
  char buf[200];
  int i;
  if (painelEmLinha) {
    GfxRect p = { ancoraPainel.x, ancoraPainel.y + ancoraPainel.h + 8.0f, ancoraPainel.w, 114.0f };
    float x = p.x + 16.0f;
    // A faixa abre junto com o vao da lista (ctx_painel_t), recortada por ele.
    GfxRect cx = caixaNasce(p, &ancoraPainel, 1);
    const float cxR = raioCabe(cx, 22.0f) / cx.h;
    const int cresce = cx.h != p.h;
    GfxRecorteAnt rec = { 0 };
    movfoco_passo(&painelMov, aberto ? foco : -1, foco_toque_g.ap && !esperandoSoltura, anim_dt_quadro);
    gfx_cor(cx, cxR, GFX_TOK_RGB(NV_C_HOME21_C_202023), a);
    gfx_anel(cx, cxR, 1.0f, GFX_TOK_RGB(NV_C_GLASS_DIVIDER), GFX_TOK_A(NV_C_GLASS_DIVIDER) * a);
    if (cresce) rec = gfx_recorte_dentro(cx.x, cx.y, cx.w, cx.h);
    dkCtxTexto(20, 500, tit, NV_C_GLASS_FG_66, x, p.y + 16.0f, 24.0f, p.w - 32.0f, a);
    for (i = 0; i < nOps; i++) {
      const char *rot = painelRot(i, ci, buf, sizeof buf);
      float f = anim_clamp(focoAnim[i], 0.0f, 1.0f);
      unsigned cor = corMistura(NV_C_TEXT_PRIMARY, CTX_DK_TINTA_BTN, tintaVira(f));
      // A largura anda com o foco: o vizinho nao pula quando o peso troca.
      GfxRect r = { x, p.y + 46.0f, 70.0f + anim_mistura((float)txt_largura(txt_papel_vod(21, 500), rot),
                                                         (float)txt_largura(txt_papel_vod(21, 600), rot), f), 52.0f };
      if (aberto && a > 0.5f) ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroCtxOpcao, NULL, i, 0);
      GfxTransforma tr = movfoco_ini(r, movfoco_pose(&painelMov, i, MOVF_BOTAO));
      gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_GLASS_ISLAND), GFX_TOK_A(NV_C_GLASS_ISLAND) * (1.0f - f) * a);
      painelSombra(r, 26.0f, 6.0f, 18.0f, 56.0f, f * a);
      gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_F4F5F7FF), f * a);
      gfx_icone((GfxRect){ r.x + 20.0f, r.y + 16.0f, 20.0f, 20.0f }, painelIcone(i, ci), GFX_TOK_RGB(cor), a);
      rotuloPesos(txt_papel_vod(21, 500), txt_papel_vod(21, 600), rot, r.w, r.x + 50.0f, r.y + r.h * 0.5f,
                  GFX_TOK_RGB(cor), GFX_TOK_A(cor) * a, f);
      movfoco_fim(tr);
      x += r.w + 12.0f;
    }
    if (cresce) gfx_recorte_voltar(rec);
    return;
  }
  { float h = 14.0f + 34.0f + 5.0f + (float)nOps * 57.0f - 5.0f + 14.0f;
    GfxRect p = { ancoraPainel.x + ancoraPainel.w - 438.0f, ancoraPainel.y + ancoraPainel.h + 4.0f, 438.0f, h };
    if (p.y + h > 1032.0f) p.y = ancoraPainel.y - 4.0f - h;
    if (p.y < 40.0f) p.y = 40.0f;
    // Cresce da borda da linha dona, para baixo ou para cima.
    GfxRect cx = caixaNasce(p, &ancoraPainel, 1);
    const float cxR = raioCabe(cx, 24.0f);
    const int cresce = cx.h != p.h;
    GfxRecorteAnt rec = { 0 };
    painelSombra(cx, cxR, 20.0f, 60.0f, 102.0f, a);
    gfx_cor(cx, cxR / cx.h, GFX_TOK_RGB(NV_C_HOME21_C_202023), a);
    gfx_anel(cx, cxR / cx.h, 1.0f, 1, 1, 1, GFX_HEXBYTE_F(0x24) * a);
    if (cresce) rec = gfx_recorte_dentro(cx.x, cx.y, cx.w, cx.h);
    dkCtxTexto(21, 600, tit, NV_C_GLASS_FG_66, p.x + 14.0f, p.y + 14.0f, 25.0f, 410.0f, a);
    for (i = 0; i < nOps; i++) {
      GfxRect r = { p.x + 14.0f, p.y + 53.0f + (float)i * 57.0f, 410.0f, 52.0f };
      float f = anim_clamp(focoAnim[i], 0.0f, 1.0f);
      int perigo = painelPerigo(i) || (ops[i].acao == OP_LISTA && ci && ci->imdb[0] && tituloSalvo(ci));
      unsigned ic = perigo ? CTX_DK_PERIGO_IC : NV_C_TEXT_PRIMARY, tx = perigo ? CTX_DK_PERIGO_TX : NV_C_TEXT_PRIMARY;
      if (aberto && a > 0.5f) ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroCtxOpcao, NULL, i, 0);
      const float chega = linhaChega(i), la = a * chega;
      GfxTransforma tr = opcaoIni(r, i, chega);
      if (f > 0.004f) {
        painelSombra(r, 14.0f, 6.0f, 18.0f, 56.0f, f * la);
        gfx_cor(r, 14.0f / r.h, GFX_TOK_RGB(NV_C_HOME21_C_F4F5F7FF), f * la);   // a faixa clara dos outros menus
        if (ajustes_vidro_contorno()) gfx_anel(r, 14.0f / r.h, 2.0f, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), f * la);
      }
      ic = corMistura(ic, CTX_DK_TINTA_BTN, tintaVira(f)); tx = corMistura(tx, CTX_DK_TINTA_BTN, tintaVira(f));
      gfx_icone((GfxRect){ r.x + 16.0f, r.y + 16.0f, 20.0f, 20.0f }, painelIcone(i, ci), GFX_TOK_RGB(ic), la);
      rotuloPesos(txt_papel_vod(21, 600), txt_papel_vod(21, 600), painelRot(i, ci, buf, sizeof buf), 346.0f,
                  r.x + 48.0f, r.y + r.h * 0.5f, GFX_TOK_RGB(tx), GFX_TOK_A(tx) * la, f);
      gfx_transforma_por(tr);
    }
    if (cresce) gfx_recorte_voltar(rec);
  }
}
// Camada ampliada (escala.h): o corpo desenha na tela virtual.
static void desktopOpcao(int i,int b) { ponteiroCtxOpcao(i,b); aplicar(); }
static void desktopPopover(void) {
  float a=anim_clamp(anim,0,1);
  if(a<.001f) return;
  static float lastX=-1,lastY=-1;
  float pointerX=ponteiro_x()/gfx_escala(),pointerY=ponteiro_y()/gfx_escala();
  int moved=pointerX!=lastX || pointerY!=lastY;
  lastX=pointerX;lastY=pointerY;
  float w=380,h=16+nOps*40;
#ifdef NV_DESKTOP_UI
  float x=anim_clamp(desktopX/gfx_escala(),12,NV_TELA_W-w-12);
  float y=anim_clamp(desktopY/gfx_escala(),64,NV_TELA_H-h-12);
#else
  float x=12,y=64;
#endif
  gfx_sem_recorte();
  if(aberto) {
    ponteiro_alvo(0,0,NV_TELA_W,NV_TELA_H,NULL,ponteiroCtxFora,0,0);
    ponteiro_alvo(x,y,w,h,NULL,NULL,0,0);
  }
  gfx_transformar(x,y,.96f+.04f*a,0,0);
  gfx_rect((GfxRect){x-12,y-6,w+24,h+24},0,GFX_SOMBRA,0,0,0,.06f,0,0,0,.45f*a);
  gfx_vidro_folha((GfxRect){x,y,w,h},16/h,a);
  for(int i=0;i<nOps;i++) {
    GfxRect r={x+6,y+8+i*40,w-12,38};
    const char *icon="aj_ellipsis";
    switch(ops[i].acao) {
      case OP_DESKTOP_PLAY: icon="aj_play";break;
      case OP_DETALHES: icon="aj_info";break;
      case OP_DESKTOP_TRAILER: icon="aj_film";break;
      case OP_DESKTOP_COPY: icon="aj_link";break;
      case OP_LISTA: icon="aj_plus";break;
      case OP_ASSISTIDO: icon="aj_eye";break;
    }
    if(aberto && moved && ponteiro_ativo() && ponteiro_x()/gfx_escala()>=r.x && ponteiro_x()/gfx_escala()<r.x+r.w &&
       ponteiro_y()/gfx_escala()>=r.y && ponteiro_y()/gfx_escala()<r.y+r.h) foco=i;
    if(foco==i) gfx_cor(r,.18f,1,1,1,.12f*a);
    gfx_icone((GfxRect){r.x+10,r.y+9,20,20},icon,.9f,.91f,.93f,a);
    TxtLinha label=txt_linha_corta(TXT_MINI,ops[i].rot,243,242,239,255,r.w-52);
    txt_desenhar_alpha(label,r.x+42,r.y+(r.h-label.h)*.5f,a);
    if(aberto) ponteiro_alvo(r.x,r.y,r.w,r.h,ponteiroCtxOpcao,desktopOpcao,i,0);
  }
  gfx_sem_transformar();
}
#if defined(NV_DESKTOP_UI) && defined(__APPLE__)
static int desktopActionIndex(int action) {
  for (int i=0;i<nOps;i++) if (ops[i].acao==action) return i;
  return -1;
}
static DesktopMenuItem desktopItem(int i, const CatItem *ci) {
  int action=ops[i].acao, checked=0, separator=0;
  const char *symbol="ellipsis";
  switch(action) {
    case OP_DESKTOP_PLAY: symbol="play";break;
    case OP_DETALHES: symbol="info.circle";break;
    case OP_DESKTOP_TRAILER: symbol="film";break;
    case OP_DESKTOP_COPY: symbol="link";break;
    case OP_LISTA: symbol="plus";separator=1;checked=ci&&tituloSalvo(ci);break;
    case OP_ASSISTIDO: symbol="eye";checked=ci&&historicoDe(ci)==1;break;
    case OP_RECOMENDAR: symbol="person.2";separator=1;break;
    case OP_ESTILO: symbol="rectangle.grid.1x2";separator=1;break;
    case OP_F_MENU: symbol="slider.horizontal.3";break;
  }
  return (DesktopMenuItem){i18n(ops[i].rot),symbol,action,checked,separator};
}
static int desktopLists(DesktopMenuItem *items, char names[LST_MAX][96]) {
  if(lst_minhas_carregando()) return -1;
  int n=0;
  for(int i=0;i<lst_minhas_n() && i<LST_MAX;i++) {
    LstLista l;if(!lst_minha(i,&l)) continue;
    snprintf(names[n],96,"%s",l.titulo);
    items[n]=(DesktopMenuItem){names[n],"list.bullet",4000+i,0,0};n++;
  }
  if(!n) items[n++]=(DesktopMenuItem){i18n("Você ainda não criou listas no Trakt"),NULL,0,0,0};
  return n;
}
// Called after SwapWindow: AppKit tracks over a complete Home frame, then
// returns the original action ID to the SDL main loop's existing dispatcher.
// Page 2 on the Mac is an NSAlert sheet: destructive default, Cancel = Escape.
static int confNativo;
// Offline proof: the production "Tirar da fileira" confirmation of a title.
void ctx_desktop_preview_confirmar(int indice) {
  ctx_abrir(indice);
  if(aberto) { pagina=2;confFoco=1;confExtra=-1; }
}
static void desktopConfirmar(void) {
  if(!confNativo) {
    char pergunta[240];const char *texto,*kicker,*botao=confTextos(itemAtual(),pergunta,sizeof pergunta,&texto,&kicker);
    const char *botoes[]={i18n(botao),i18n("Cancelar")};
    (void)kicker;confNativo=!desktop_native_alert(pergunta,texto,botoes,2,1,NULL,0);
    return;
  }
  int r=desktop_native_alert_result(NULL,0);
  if(r<0) return;
  confNativo=0;
  if(r==0) aplicar();
  pagina=0;confExtra=-1;aberto=0;anim=0;
}
void ctx_desktop_menu(void) {
  if (!layout_desktop_ativo() || !aberto) return;
  if (pagina==2) { desktopConfirmar(); return; }
  // Never enter synchronous NSMenu tracking while the main loop must poll lists.
  if (pagina==3 && lst_minhas_carregando()) return;
  DesktopMenuItem items[LST_MAX+CTX_MAX+FIL_TIPO_N*FIL_ESTILO_TAMS+FIL_ORD_N+PALCO_N+1];
  char listNames[LST_MAX][96];
  int n=0, page=pagina;
  if(page==3) {
    n=desktopLists(items,listNames);
  } else if (page==1) {
    for(int i=0;i<nEstilos;i++) for(int j=0;j<estLin[i].n;j++)
      items[n++]=(DesktopMenuItem){i18n(estLin[i].nomes[j]),"rectangle.grid.1x2",1000+i*FIL_ESTILO_TAMS+j,fil_tipo(filChave)==estLin[i].tipos[j],j==0&&i>0};
    if(ordemLinha) for(int i=0;i<FIL_ORD_N;i++)
      items[n++]=(DesktopMenuItem){i18n(fil_ordem_rotulo(i)),"arrow.up.arrow.down",2000+i,ordemSel==i,i==0};
    if(palcoLinha) for(int i=PALCO_PADRAO;i<PALCO_N;i++)
      items[n++]=(DesktopMenuItem){i<0?i18n("Padrão"):i18n(ajustes_palco_fundo_rotulo(i)),"photo",3000+i-PALCO_PADRAO,palcoSel==i,i==PALCO_PADRAO};
  } else {
    const CatItem *ci=itemAtual();
    for(int i=0;i<nOps;i++) items[n++]=desktopItem(i,ci);
  }
  SDL_Window *window=SDL_GL_GetCurrentWindow();int w=1280,h=800;
  if(window) SDL_GetWindowSize(window,&w,&h);
  int action=desktop_native_menu(items,n,desktopX*w/NV_TELA_W,desktopY*h/NV_TELA_H);
  if(action<0) { estRestaurar();aberto=0;anim=0;return; }
  if(page==3) {
    LstLista l;
    if(action>=4000 && lst_minha(action-4000,&l) && lstesc_adicionar_titulo(itemAtual(),&l)) {
      aberto=0;pagina=0;
    }
  } else if(page==1) {
    if(action>=3000) palcoSel=action-3000+PALCO_PADRAO;
    else if(action>=2000) ordemSel=action-2000;
    else { int k=action-1000;estSel=estFoco=k/FIL_ESTILO_TAMS;estTam[estSel]=k%FIL_ESTILO_TAMS; }
    aplicarEstilo();
  } else {
    int i=desktopActionIndex(action);
    if(i<0) return;
    foco=i;aplicar();
    if(pagina==page && action!=OP_F_MENU) aberto=0;
  }
  anim=0;
}
#endif
void ctx_desenhar(Uint32 agora) {
  ctxVeuQuadro = 0.0f;
#if defined(NV_DESKTOP_UI) && defined(__APPLE__)
  if(layout_desktop_ativo() && (pagina!=2 || confNativo)) return;
#endif
  ESCALA_INI();
  if(layout_desktop_ativo() && pagina!=1 && pagina!=2 && !doLista && !doBibCartaz && !doItemLista) {
    desktopPopover();ESCALA_FIM();return;
  }
  ctx_desenharCorpo_(agora);
  // Depois do corpo: o veu de 94% do menu apagaria o seletor que esta sumindo.
  if (estSaindo && anim >= 0.01f && !(modoInline() && pagina == 0)) desenhaEstilos(anim);
  ESCALA_FIM();
}
// O cartao da home e em pixels reais; o menu desenha na tela virtual.
static int cartaoDaHome(void) {
  int ok;
  ESCALA_REAL_INI();
  ok = home_cartao_foco_por_cima(idx);
  ESCALA_REAL_FIM();
  return ok;
}
// A largura do menu da Home: 420 (M9) e so cresce quando um rotulo nao cabe
// ("Remove from Continue Watching"), ate o teto dos outros menus.
static float menuHomeLargura(void) {
  // Medida so quando as linhas mudam, nunca por quadro.
  static uintptr_t feita;
  static float w = CTX_W;
  uintptr_t h = (uintptr_t)nOps * 31u + (uintptr_t)ajustes_idioma();
  for (int i = 0; i < nOps; i++) h = h * 31u + (uintptr_t)ops[i].rot;
  if (h == feita) return w;
  feita = h;
  w = CTX_W;
  for (int i = 0; i < nOps; i++) {
    float p = 2.0f * (float)NV_SP_ITEMS + 62.0f + (float)txt_largura(TXT_PAPEL_BODY_L_STRONG, ops[i].rot) + 22.0f;
    if (p > w) w = p;
  }
  if (w > CTX_W_MAX) w = CTX_W_MAX;
  return w;
}
// Os icones sobem um por quadro: pedidos so na abertura, pingavam no menu ja
// aberto. Fechado, um por vez fora da tela os mantem prontos.
static void iconesProntos(Uint32 agora) {
  static const char *const nomes[] = {
    "aj_info", "aj_play", "aj_bookmark", "aj_bookmark-x", "aj_circle-check", "aj_circle-minus",
    "aj_rotate-ccw", "aj_circle-x", "aj_sparkles", "aj_thumbs-down", "aj_send", "aj_sliders-horizontal" };
  static Uint32 em; static unsigned k;
  if (agora - em < 120u) return;
  em = agora; k = (k + 1u) % (sizeof nomes / sizeof *nomes);
  gfx_icone((GfxRect){ -100.0f, -100.0f, CTX_ICONE_M9, CTX_ICONE_M9 }, nomes[k], 1, 1, 1, 1);
}
static void ctx_desenharCorpo_(Uint32 agora);
// O menu de antes, com as linhas dele, por baixo da pagina de estilos que entra.
static void desenhaMenuSai(Uint32 agora) {
  CtxOp g[CTX_MAX];
  const int n = nOps, f = foco, ab = aberto;
  memcpy(g, ops, sizeof g);
  memcpy(ops, opsSai, sizeof ops);
  nOps = nOpsSai; foco = focoSai; pagina = 0; aberto = 0;   // sem alvo do ponteiro
  doLista = doFil = filSai;
  ctxMenuA = opsSaiA;
  ctx_desenharCorpo_(agora);
  ctxMenuA = 1.0f;
  memcpy(ops, g, sizeof ops);
  nOps = n; foco = f; pagina = 1; aberto = ab;
  doLista = doFil = 0;
}
static void ctx_desenharCorpo_(Uint32 agora) {
  if (f06P5.estado != M21_FECHADO) { desenhaFolhaF06(agora); if (f06Ativo || !aberto) return; }
  const CatItem *ci;
  const char *mensagem = NULL;
  // Voltando dos estilos, o menu acende por baixo enquanto a pagina apaga.
  float a = anim * ctxMenuA * (estSaindo && pagina == 0 ? 1.0f - anim_clamp(estPag, 0.0f, 1.0f) : 1.0f), alt, x, y, cab, grupoH;
  int i, comLogo, infoOn, morph = 0, grande = 0, cresceM = 0;
  GfxRecorteAnt recM = { 0 };
  CtxInfoGeo geo;
  CtxCartaoGeo cg;
  CtxInfoEstado est;
  (void)agora;
  infoDesenhada = 0;
  // So no painel de Salvos (dicaCx): na home o cartao pressionado ja tem a
  // propria barra (home.c), e esta, no meio da tela, era a sobra duplicada.
  // O toque curto nao a mostra: acendendo com a tecla, a placa piscava a cada OK.
  { static float dA, p, cx;
    Uint32 seg = SDL_GetTicks() - holdDesde;
    int viva = !aberto && holdAtivo && dicaCx >= 0.0f && seg >= 150u;
    if (viva) { cx = dicaCx; p = fminf(1.0f, (float)seg / (float)NV_HOLD_MS); }
    dA = fusao_rampa(dA, viva, anim_dt_quadro, FUSAO_REDUZIDA_MS);
    if (dA > 0.004f) {
      TxtLinha t = txt_linha(TXT_CAPTION2,
                    p >= 1.0f ? "Solte para abrir opções" : "Segure OK para opções",
                    220, 224, 232, 255);
      // No painel a dica cai EM CIMA da ultima linha da lista (ela vai ate a
      // borda de baixo), e o texto dos dois se misturava: "Salvo agoraSegure
      // OK". Uma placa na cor do cartao por baixo separa as duas leituras.
      gfx_cor((GfxRect){ cx - 250.0f, NV_TELA_H - 140.0f, 500.0f, 84.0f },
              0.3f, GFX_TOK_RGB(NV_C_HOME21_C_0E0F11), 0.94f * dA);
      txt_desenhar_alpha(t, cx - t.w * 0.5f, NV_TELA_H - 124.0f, 0.94f * dA);
      gfx_cor((GfxRect){ cx - 210.0f, NV_TELA_H - 82.0f, 420.0f, 8.0f },
              0.5f, GFX_TOK_RGB(NV_C_HOME21_C_2E333B), 0.96f * dA);
      gfx_cor((GfxRect){ cx - 210.0f, NV_TELA_H - 82.0f, fmaxf(8.0f, 420.0f * p), 8.0f },
              0.5f, GFX_TOK_RGB(NV_C_HOME21_C_C7D6F5), 0.98f * dA);
    } }
  if (anim < 0.01f) { iconesProntos(agora); return; }
  if (modoInline() && pagina == 0) return;   // a linha do painel se abre sozinha (salvospainel.c)
  if (painelVertical()) { desenhaPainelVertical(a); return; }
  if (pagina == 1) { if (opsSaiA > 0.004f) desenhaMenuSai(agora); desenhaEstilos(a); return; }
  if (doLista) { if (doFil) desenhaFil(a); else desenhaLista(a, agora); return; }
  ci = itemAtual();
  if (!ci) return;
  if (pagina == 2 && !confNoMenu()) { desenhaConfirmar(ci, a); return; }
  if (doBibCartaz || doItemLista) { desenhaSolidoF06(ci, a); return; }
  // No menu da Home (Tj2mp/R61Ml) o cabecalho fica sempre com a meta do
  // titulo — a espera mora na pilula da linha, nao no lugar do "Movie · ...".
  if (estadoOperacao == CTX_PENDENTE && !menuTv())
    mensagem = operacao == CTX_OP_LISTA ? "Atualizando biblioteca..."
                                        : (intencao ? "Marcando como assistido..."
                                                    : "Desmarcando como assistido...");
  else if (estadoOperacao == CTX_CONFIRMADA && !menuTv())
    mensagem = operacao == CTX_OP_LISTA ? "Biblioteca atualizada"
                                        : (intencao ? "Marcado como assistido"
                                                    : "Desmarcado como assistido");
  else if (estadoOperacao == CTX_FALHA)
    mensagem = "Não foi possível atualizar. Tente novamente.";
  if (estadoOperacao == CTX_CONFIRMADA && operacao == CTX_OP_LISTA && avisoOp)
    mensagem = avisoOp;

  // O poster acompanha o cartao na home (a mola de foco ainda pode estar
  // andando quando o menu abre): o retangulo e o deste quadro.
  if (temCartaz && !doPainel && !cartazFixo) {
    HomeItem hi;
    if (home_item_focado(&hi) && hi.indice == idx && hi.rect.w > 8.0f && hi.rect.h > 8.0f)
      cartazRect = ctxDaHome(hi.rect);
  }

  const int menuHome = menuTv();
  const float pad = menuHome ? (float)NV_SP_ITEMS : CTX_ILHA_PAD;
  const float larg = menuHome ? menuHomeLargura() : CTX_W;
  infoOn = !menuHome && pagina == 0 && infoPossivel(ci);
  // The Home stays drawn underneath: one dim veil, and the glass panels frost
  // what the rows show through it. No full-screen art or extra blur here.
  if (menuHome) corHomeCtx((GfxRect){0, 0, NV_TELA_W, NV_TELA_H}, 0, NV_C_BG_NEUTRAL, .70f * a);
  else gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f, 0, 0, 0, 0.66f * a);   /* prancha: fundo a ~35% (14/12/2026) */

  est.salvo = tituloSalvo(ci);
  est.visto = historicoDe(ci);
  comLogo = !menuHome && !infoOn && logotitulo_url(ci, CTX_LOGO_W) != NULL;
  cab = menuHome ? 68.0f : infoOn ? CTX_CAB_CURTO : comLogo ? CTX_CAB_LOGO : CTX_CAB;
  { float altCheia = pad * 2.0f + cab + opsTotal() + CTX_GAP;
    float altMax = NV_TELA_H - 2.0f * CTX_BORDA;
    alt = altCheia > altMax ? altMax : altCheia; }
  // AO LADO DO CARTAZ, alinhada ao topo: tenta a direita, depois a esquerda.
  // Se ambos os lados forem estreitos, ctxXCartaz escolhe o de maior espaco e
  // prende a ilha na viewport para manter todas as opcoes acessiveis.
  // Sem cartaz: no meio da tela, ou do painel de Salvos (dicaCx).
  // Tj2mp: a ilha e tao alta quanto o conteudo. O teto fixo de 855 deixava
  // ~250 px de vidro vazio embaixo das opcoes.
  x = -1.0f;
  y = (NV_TELA_H - alt) * 0.5f;
  if (temCartaz && !doPainel) {
    if (menuHome) {
      const float direita = cartazRect.x + cartazRect.w + 24.0f;
      const float esquerda = cartazRect.x - larg - 24.0f;
      const float maxX = NV_TELA_W - CTX_BORDA - larg;
      x = direita <= maxX ? direita : (esquerda >= CTX_BORDA ? esquerda : maxX);
    } else x = ctxXCartaz(cartazRect, larg, CTX_AO_LADO);
    if (!menuHome) y = cartazRect.y;
  }
  if (x < 0.0f) {
    float cx = doPainel && dicaCx >= 0.0f ? dicaCx : NV_TELA_W * 0.5f;
    x = cx - larg * 0.5f;
  }
  // A EXTENSAO muda o lugar do menu: os dois juntos ao lado do cartaz (ou no
  // meio), e o grupo inteiro dentro da tela. Ver ctxinfo_geometria.
  memset(&geo, 0, sizeof geo);
  memset(&cg, 0, sizeof cg);
  grupoH = alt;
  // O CARTAZ VIRA O CARTAO: com cartaz focado o cartao de informacoes e o
  // proprio cartaz crescido (ctxinfo_cartao_geo) e o menu fica colado a ele.
  morph = infoOn && temCartaz && !doPainel;
  if (morph) {
    float hAlvo, wCart;
    grande = cartazRect.w > cartazRect.h * 1.2f && cartazRect.w < cartazRect.h * 1.5f;   // so o 4:3 (Destaque)
    // Cartao grande LEVANTA ao abrir o menu: ~+22% de largura e de altura.
    wCart = grande ? (cartazRect.w * 1.22f < 480.0f ? 480.0f : cartazRect.w * 1.22f)
                   : (CTXI_CARTAO_W < cartazRect.w ? cartazRect.w : CTXI_CARTAO_W);
    hAlvo = grande ? ctxinfo_sobre_altura(ci, &est, wCart) : ctxinfo_altura(ci, &est, wCart);
    if (grande && hAlvo < cartazRect.h * 1.22f) hAlvo = cartazRect.h * 1.22f;
    if (hAlvo < cartazRect.h) hAlvo = cartazRect.h;   // do tamanho do conteudo
    if (infoH < 1.0f || anim_dt_quadro <= 0.0f || ajustes_animacoes_reduzidas()) infoH = hAlvo;
    else infoH = mov_mola(&infoHV, infoH, hAlvo, anim_dt_quadro, (float)NV_MOTION_SHEET_W, 1.0f);
    ctxinfo_cartao_geo_w(&cartazRect, wCart, infoH, larg, &cg);
    x = cg.menuX; y = cg.cartao.y;
    grupoH = cg.cartao.h > alt ? cg.cartao.h : alt;
  } else
  if (infoOn) {
    float pedido = doPainel && dicaCx >= 0.0f ? dicaCx : -1.0f;
    ctxinfo_geometria(temCartaz && !doPainel ? &cartazRect : NULL, x, pedido, larg, &geo);
    x = geo.menuX;
    if (geo.infoW > 0.0f) {
      float hAlvo = ctxinfo_altura(ci, &est, geo.infoW);
      if (hAlvo < alt) hAlvo = alt;          // nunca mais baixa que o menu
      // A altura anda com o que chega (notas, sinopse), sem pular.
      if (infoH < 1.0f || anim_dt_quadro <= 0.0f || ajustes_animacoes_reduzidas()) infoH = hAlvo;
      else infoH = mov_mola(&infoHV, infoH, hAlvo, anim_dt_quadro, (float)NV_MOTION_SHEET_W, 1.0f);
      if (infoH > grupoH) grupoH = infoH;
      if (!(temCartaz && !doPainel)) y = (NV_TELA_H - grupoH) * 0.5f;
    }
  }
  if (y + grupoH > NV_TELA_H - CTX_BORDA) y = NV_TELA_H - CTX_BORDA - grupoH;
  if (y < CTX_BORDA) y = CTX_BORDA;
  if (aberto && a > 0.5f && ponteiro_ativo()) {
    ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, ponteiroCtxFora, 0, 0);
    ponteiro_alvo(x, y, larg, alt, NULL, NULL, 0, 0);
    if (morph) ponteiro_alvo(cg.cartao.x, cg.cartao.y, cg.cartao.w, cg.cartao.h, NULL, NULL, 0, 0);
    // A extensao e parte do menu: clicar nela nao fecha nada.
    if (geo.infoW > 0.0f) ponteiro_alvo(geo.infoX, y, geo.infoW, infoH, NULL, NULL, 0, 0);
  }

  // O POSTER POR CIMA DO VEU, na mesma caixa e no mesmo raio do cartao da
  // home (ajustes_raio_poster_px): com `a` ele so desvela o que ja estava la.
  // DA HOME: o proprio cartao, pintado pela mesma funcao da fileira (arte,
  // recorte, veus, rotulo, logo, anel), em pixels reais — nada de refazer a
  // arte aqui com outro aspecto. So o que nao e da home (Biblioteca) cai na
  // arte solta abaixo.
  if (morph) {
    // O CARTAZ CRESCE ATE O CARTAO. `e` anda com a mola de abertura, entao
    // fechar desfaz o mesmo caminho de volta ate o cartaz. A arte do cartaz
    // some na primeira metade e o conteudo so acende no fim (ele e posto na
    // caixa final: antes disso a caixa ainda nao o contem).
    float e = a < 0.0f ? 0.0f : a > 1.0f ? 1.0f : a;
    GfxRect P = cartazRect, C = cg.cartao, r;
    float raioP = ajustes_raio_poster_px() / gfx_escala_ui(), raioPx, sa, ca, artA;
    r.x = P.x + (C.x - P.x) * e; r.y = P.y + (C.y - P.y) * e;
    r.w = P.w + (C.w - P.w) * e; r.h = P.h + (C.h - P.h) * e;
    raioPx = raioP + (CTX_ILHA_RAIO - raioP) * e;
    if (raioPx > 0.5f * (r.h < r.w ? r.h : r.w)) raioPx = 0.5f * (r.h < r.w ? r.h : r.w);
    sa = anim_clamp(e * 3.0f, 0.0f, 1.0f);
    ca = anim_clamp((e - 0.8f) / 0.2f, 0.0f, 1.0f);
    artA = grande ? 1.0f : 1.0f - anim_clamp((e - 0.15f) / 0.55f, 0.0f, 1.0f);
    ilhaCtx(r, raioPx, sa);
    if (artA > 0.01f && cartazArte[0]) {
      GLuint t = tex_obter_larg(cartazArte, P.w);
      if (t) {
        gfx_tex_aspect_atual = tex_aspecto(cartazArte);
        gfx_card_forcar_cover_atual = 1.0f;
        gfx_rect(r, t, GFX_CARD, 0, 0, 0, raioPx / r.h, 0, 0, 0, artA);
        gfx_card_forcar_cover_atual = 0.0f;
        gfx_tex_aspect_atual = 0.0f;
      }
    }
    if (ca > 0.01f) {
      if (grande) ctxinfo_sobre_arte(ci, &est, C, raioPx, ca);
      else ctxinfo_desenhar(ci, &est, C.x, C.y, C.w, sa, ca);
    }
    infoDesenhada = 1; infoLadoUlt = cg.lado;
    infoCaixa = C;
    menuCaixa = (GfxRect){ cg.menuX, y, larg, alt };
    // O menu sai da borda do cartao, acendendo depois dele.
    x -= (float)cg.lado * (1.0f - e) * 40.0f;
    a = anim_clamp((e - 0.35f) / 0.65f, 0.0f, 1.0f);
  } else
  if (temCartaz && !doPainel && !cartazFixo && cartaoDaHome()) {
    /* feito */
  } else
  if (temCartaz && !doPainel && cartazArte[0]) {
    GLuint t = tex_obter_larg(cartazArte, cartazRect.w);
    if (t) {
      float raio = ajustes_raio_poster_px() / gfx_escala_ui() / cartazRect.h, teto = 0.5f * cartazRect.w / cartazRect.h;
      if (raio > teto) raio = teto;
      gfx_tex_aspect_atual = tex_aspecto(cartazArte);
      gfx_rect(cartazRect, t, GFX_CARD, 0, 0, 0, raio, 0, 0, 0, a);
      gfx_tex_aspect_atual = 0.0f;
    }
  }

  // A EXTENSAO, POR BAIXO DO MENU: sai da borda dele (ou do cartaz, quando
  // ficou do outro lado) deslizando 40 px e acendendo; o conteudo entra um
  // pouco depois da superficie. Mesmo vidro do menu (ilhaCtx), sem borrao novo.
  if (geo.infoW > 0.0f && infoT > 0.01f) {
    float e = infoT > 1.0f ? 1.0f : infoT;
    float ix = geo.infoX - (float)geo.lado * (1.0f - e) * 40.0f;
    float sa = a * (e * 1.6f > 1.0f ? 1.0f : e * 1.6f);
    float ca = a * anim_clamp((e - 0.3f) / 0.7f, 0.0f, 1.0f);
    ilhaCtx((GfxRect){ ix, y, geo.infoW, infoH }, CTX_ILHA_RAIO, sa);
    ctxinfo_desenhar(ci, &est, ix, y, geo.infoW, sa, ca);
    infoDesenhada = 1; infoLadoUlt = -geo.lado;
    infoCaixa = (GfxRect){ geo.infoX, y, geo.infoW, infoH };
    menuCaixa = (GfxRect){ geo.menuX, y, larg, alt };
  }

  // Com cartaz, a caixa cresce da borda dele (caixaNasce, logo abaixo); sem cartaz,
  // entra deslizando 16 px.
  const GfxRect *nasce = temCartaz && !doPainel && !morph ? &cartazRect : NULL;
  if (!morph && !nasce && !ajustes_animacoes_reduzidas()) x -= (1.0f - a) * (float)NV_MOTION_ENTER_DY;
  if (menuHome) {
    // YBbhc: na pagina 2 a mesma ilha cresce ate a confirmacao e troca o miolo.
    GfxRect m = { x, y, larg, alt };
    if (confT > 0.0f) {
      GfxRect alvo = confMenuCaixa(ci, m);
      float t = ajustes_animacoes_reduzidas() ? (confT > 0.5f ? 1.0f : 0.0f) : confB;
      m.x += (alvo.x - m.x) * t; m.y += (alvo.y - m.y) * t;
      m.w += (alvo.w - m.w) * t; m.h += (alvo.h - m.h) * t;
    }
    // O vidro cobre um passo antes de as linhas acenderem (e apaga um passo
    // depois): na mesma rampa elas se escreviam sobre os cartazes.
    float aVidro = anim_suave(anim_clamp(a * 1.25f, 0.0f, 1.0f));
    a = anim_clamp((a - 0.2f) / 0.8f, 0.0f, 1.0f);
    { GfxRect cx = caixaNasce(m, nasce, 0);
      const float cxR = raioCabe(cx, (float)NV_R_PANEL_LG);
      ilhaCtx(cx, cxR, aVidro);
      gfx_anel(cx, cxR / cx.h, 1.0f, GFX_TOK_RGB(NV_C_GLASS_DIVIDER), GFX_TOK_A(NV_C_GLASS_DIVIDER) * aVidro);
      cresceM = cx.w != m.w || cx.h != m.h || (confT > 0.0f && confT < 1.0f);
      if (cresceM) recM = gfx_recorte_dentro(cx.x, cx.y, cx.w, cx.h); }
    // As linhas saem primeiro (metade do caminho, ~80 ms); a pergunta entra um passo
    // antes de elas sumirem, para a ilha nao ficar vazia no meio.
    if (confT > 0.4f) confMenuDesenhar(ci, confMenuCaixa(ci, (GfxRect){ x, y, larg, alt }), a * (confT - 0.4f) / 0.6f);
    a *= 1.0f - anim_clamp(confT * 2.0f, 0.0f, 1.0f);
    if (a <= 0.004f && confT > 0.0f) { if (cresceM) gfx_recorte_voltar(recM); return; }
  } else {
    GfxRect cx = caixaNasce((GfxRect){ x, y, larg, alt }, nasce, 0);
    ilhaCtx(cx, raioCabe(cx, CTX_ILHA_RAIO), a);
    cresceM = cx.w != larg || cx.h != alt;
    if (cresceM) recM = gfx_recorte_dentro(cx.x, cx.y, cx.w, cx.h);
  }

  // CABECALHO: o nome e, embaixo, o que o titulo e ("Serie · 2024 · ...") —
  // ou, enquanto ha uma escrita, o estado dela. Com a extensao ao lado, uma
  // linha so: o nome (ou o estado), porque o resto esta nela.
  { float hx = x + CTX_ILHA_PAD + 20.0f, hy = y + CTX_ILHA_PAD + 12.0f, hw = larg - 2.0f * (CTX_ILHA_PAD + 20.0f);
    char meta[200];
    const char *tp = !strcmp(ci->tipo, "movie") ? i18n("Filme")
                   : !strcmp(ci->tipo, "series") ? i18n("Série") : "";
    TxtLinha m;
    float my;
    int falha = estadoOperacao == CTX_FALHA;
    if (menuHome) { hx = x + pad + 16.0f; hy = y + pad + 8.0f; hw = larg - 2.0f * (pad + 16.0f); }
    if (mensagem) snprintf(meta, sizeof meta, "%s", i18n(mensagem));
    else if (infoOn) snprintf(meta, sizeof meta, "%s", ci->titulo);
    else if (doContinuar && ci->progresso > 0) {
      char pct[48];   // sJD27: "Movie · 40% watched"
      snprintf(pct, sizeof pct, i18n("%d%% assistido"), ci->progresso);
      snprintf(meta, sizeof meta, "%s%s%s", tp, tp[0] ? " \xc2\xb7 " : "", pct);
    } else snprintf(meta, sizeof meta, "%s%s%s", tp, tp[0] && ci->meta[0] ? " \xc2\xb7 " : "", ci->meta);
    m = txt_linha_corta(menuHome ? TXT_PAPEL_CAPTION : TXT_ILHA_APOIO, meta, falha ? 240 : 243, falha ? 190 : 242, falha ? 130 : 239, 255, hw);
    if (infoOn) {
      my = hy + (CTX_CAB_CURTO - 22.0f - (float)m.h) * 0.5f;
    } else if (comLogo) {
      // Logo (ou, enquanto ele chega, o nome) na caixa reservada.
      logotitulo_desenhar(ci, ci->titulo, TXT_ILHA_NOME, hx, hy, CTX_LOGO_W, CTX_LOGO_H, hw, a);
      my = hy + CTX_LOGO_H + 6.0f;
    } else {
      TxtLinha n = txt_linha_corta(menuHome ? TXT_PAPEL_BODY_L_STRONG : TXT_ILHA_NOME, ci->titulo, 243, 242, 239, 255, hw);
      txt_desenhar_alpha(n, hx, hy, a);
      my = hy + n.h + (menuHome ? (float)NV_SP_FLOW00_HAIRLINE : 4.0f);
    }
    txt_desenhar_alpha(m, hx, my, (menuHome ? (falha ? 1.0f : GFX_TOK_A(NV_C_GLASS_FG_5)) : mensagem ? .8f : infoOn ? .62f : .5f) * a); }

  { float listaY = y + pad + cab + CTX_GAP;
    float listaH = alt - pad * 2.0f - cab - CTX_GAP;
    float totalH = opsTotal();
    float maxScroll = totalH > listaH ? totalH - listaH : 0.0f;
    GfxRecorteAnt rec = { 0 };
    if (maxScroll > 0.0f && foco >= 0 && foco < nOps) {
      float itemTop = opTopo(foco);
      float itemBot = itemTop + CTX_LINHA;
      float alvo = opsScroll;
      if (itemTop < alvo) alvo = itemTop;
      if (itemBot > alvo + listaH) alvo = itemBot - listaH;
      if (alvo < 0.0f) alvo = 0.0f;
      if (alvo > maxScroll) alvo = maxScroll;
      if (ajustes_animacoes_reduzidas() || anim_dt_quadro <= 0.0f) { opsScroll = alvo; opsScrollV = 0.0f; }
      else opsScroll = anim_mola2(&opsScrollV, opsScroll, alvo, anim_dt_quadro, NV_MOLA2_SCROLL);
    } else {
      opsScroll = opsScrollV = 0.0f;
    }
    if (opsScroll < 0.0f) opsScroll = 0.0f;
    if (opsScroll > maxScroll) opsScroll = maxScroll;
    if (maxScroll > 0.0f && listaH > 0.0f)
      rec = gfx_recorte_dentro(x, listaY, larg, listaH);
    for (i = 0; i < nOps; i++) {
      float by = listaY + opTopo(i) - opsScroll;
      GfxRect r = { x + pad, by, larg - pad * 2.0f, CTX_LINHA };
      float f = focoAnim[i];
      if (maxScroll > 0.0f && (r.y + r.h <= listaY || r.y >= listaY + listaH)) continue;
      if (aberto && a > 0.5f && estadoOperacao != CTX_PENDENTE) {
        if (maxScroll > 0.0f) {
          float cy0 = fmaxf(r.y, listaY), cy1 = fminf(r.y + r.h, listaY + listaH);
          if (cy1 > cy0) ponteiro_alvo(r.x, cy0, r.w, cy1 - cy0, ponteiroCtxOpcao, NULL, i, 0);
        } else {
          ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroCtxOpcao, NULL, i, 0);
        }
      }
      // O ICONE DIZ O QUE A OPCAO FAZ antes de a pessoa ler — o traco fino do
      // Lucide (aj_*, tools/icones-lucide.sh), o mesmo das pranchas M9: info =
      // detalhes, marcador = Salvos, circulo com o visto = historico, circulo
      // com X = tirar da fileira, brilhos = mais assim, aviao = recomendar.
      const char *icone = "aj_info";
      switch (ops[i].acao) {
        case OP_LISTA:     icone = tituloSalvo(ci) ? "aj_bookmark-x" : "aj_bookmark"; break;
        case OP_ASSISTIDO: icone = historicoDe(ci) == 1
                                   ? "aj_circle-minus" : "aj_circle-check"; break;
        case OP_TIRAR_CONTINUAR: icone = "aj_circle-x"; break;
        case OP_MAIS_ASSIM:      icone = "aj_sparkles"; break;
        case OP_NAO_E_PARA_MIM:  icone = "aj_thumbs-down"; break;
        case OP_COMPARAR_COM:    icone = "aj_git-compare"; break;
        case OP_COMPARAR_LIMPAR: icone = "aj_x"; break;
        case OP_DISPENSAR:  icone = "aj_x"; break;
        case OP_RECOMENDAR: icone = "aj_send"; break;
        case OP_REWATCH: icone = "aj_rotate-ccw"; break;
        case OP_DETALHES:   icone = doContinuar ? "aj_play" : "aj_info"; break;
        case OP_TRAVA:      icone = "aj_lock"; break;
        case OP_ESTILO:     icone = "aj_rows-3"; break;
        case OP_F_MENU:     icone = "aj_sliders-horizontal"; break;
        case OP_CATEGORIA:  icone = "aj_folders"; break;
        case OP_ADD_LISTA:  icone = "aj_list-plus"; break;
        default:
          if (pagina == 3) { icone = ops[i].acao ? "aj_rows-3" : "aj_info"; break; }
          if (ops[i].acao >= OP_EXTRA && ops[i].acao < OP_EXTRA + nExtras &&
              extras[ops[i].acao - OP_EXTRA].icone)
            icone = extras[ops[i].acao - OP_EXTRA].icone;
          break;
      }
      const float chega = linhaChega(maxScroll > 0.0f ? (int)((r.y - listaY) / (CTX_LINHA + CTX_GAP) + 0.5f) : i);
      GfxTransforma tr = opcaoIni(r, i, chega);
      // Dl9tO: a escrita em curso fica na propria linha — "Salvando..." e o anel
      // de espera no lugar do icone; as outras linhas seguem como estavam.
      if (menuHome) {
        int espera = estadoOperacao == CTX_PENDENTE &&
                     ((operacao == CTX_OP_LISTA && ops[i].acao == OP_LISTA) ||
                      (operacao == CTX_OP_HISTORICO && ops[i].acao == OP_ASSISTIDO));
        linhaCtxAcento(r, ops[i].rot, espera ? "aj_loader-circle" : icone, espera ? 1.0f : f, a * chega, espera);
      } else linhaCtx(r, ops[i].rot, icone, f, a * chega);
      gfx_transforma_por(tr);
    }
    if (maxScroll > 0.0f && listaH > 0.0f) gfx_recorte_voltar(rec);
    if (maxScroll > 0.0f) {
      if (opsScroll > 1.0f)
        gfx_icone((GfxRect){ x + larg * 0.5f - 7.0f, listaY - 13.0f, 14.0f, 14.0f },
                  "aj_chevron-up", 0.95f, 0.95f, 0.94f, 0.72f * a);
      if (opsScroll < maxScroll - 1.0f)
        gfx_icone((GfxRect){ x + larg * 0.5f - 6.0f, listaY + listaH + (pad - 12.0f) * 0.5f, 12.0f, 12.0f },
                  "aj_chevron-down", 0.95f, 0.95f, 0.94f, 0.72f * a);
    }
  }
  if (cresceM) gfx_recorte_voltar(recM);
}

void ctx_abrir_sessao(void) {
  fil_previa_estilo(NULL, 0, 0, 0);
  // Sem animacao de saida: uma linha inline pode perder o painel que a
  // desenhava e continuar aberta como uma camada invisivel sobre a Home.
  aberto = 0;
  idx = -1; foco = 0;
  f06Ativo = 0; f06Indice = -1; f06Foco = 0; reprodPedido = -1;
  f06Prog[0] = 0; memset(&f06P5, 0, sizeof f06P5); modal21_p6_resetar(&f06P6);
  anim = animV = 0.0f;
  doPainel = doSocial = doLista = doFil = soFileira = cartazFixo = 0;
  doBibCartaz = doItemLista = itemListaPodeEditar = 0;
  itemListaAcao = CTX_ITEM_LISTA_NADA;
  memset(&itemListaCopia, 0, sizeof itemListaCopia);
  itemListaNome[0] = 0;
  listaVaziaAnt = 0;
  filVoltaIdx = -1; filVoltaDisp = 0;
  inlineOn = inlinePend = 0;
  pagina = confFoco = 0;
  opsScroll = 0.0f;
  holdAtivo = holdCancelado = holdPronto = esperandoSoltura = 0;
  holdDesde = 0;
  // O observador SDL continua instalado uma vez; so o gesto era do perfil.
  operacao = CTX_OP_NENHUMA;
  intencao = estadoOperacao = opSimkl = espelhoAplicado = 0;
  avisoAdiado = 0;
  operacaoImdb[0] = 0;
  avisoOp = NULL;
  opTinhaRetomada = fecharAoConfirmar = 0;
  memset(&opItem, 0, sizeof opItem);
  memset(&copiaPainel, 0, sizeof copiaPainel);
  memset(&lista, 0, sizeof lista);
  listaPedida = listaAlterou = 0;
  memset(extras, 0, sizeof extras);
  nExtras = 0;
  extraPedido = confExtra = pendExtra = -1;
  pedCategoriaImdb[0] = 0;
  detalhesOk = detalhesPend = deOutraTela = origemForaHome = 0;
  dispensarPend = dispensarOp = 0;
  ctx_comparar_limpar();
  filChave[0] = filTitulo[0] = 0;
  nOps = 0;
  memset(ops, 0, sizeof ops);
  memset(focoAnim, 0, sizeof focoAnim);
  memset(confAnim, 0, sizeof confAnim);
  nEstilos = 0; estFoco = -1;
  memset(estLin, 0, sizeof estLin);
  memset(estTam, 0, sizeof estTam);
  memset(estAnim, 0, sizeof estAnim);
  temCartaz = 0;
  cartazArte[0] = 0;
  memset(&cartazRect, 0, sizeof cartazRect);
  infoT = infoH = 0.0f;
  infoDesenhada = infoLadoUlt = 0;
  memset(&infoCaixa, 0, sizeof infoCaixa);
  memset(&menuCaixa, 0, sizeof menuCaixa);
  dicaCx = -1.0f;
#ifdef NV_TOUCH_UI
  memset(&inlineRecorte, 0, sizeof inlineRecorte);
  inlineRecorteValido = 0;
#endif
}
