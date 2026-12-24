#include "imdbnota.h"
#include "vertudo_pag.h"
#include "vertudo.h"
#include "servidores.h"
#include "marcastream.h"
#include "posterprov.h"
#include "idioma.h"
#include "idiomacod.h"
#include "badges.h"
#include "descoberta.h"
#define VT_UI_MAX VT_ADDON_MAX
#include "catalogo.h"
#include "gfx.h"
#include "text.h"
#include "sinopse.h"
#include "tex_cache.h"
#include "perfiltv.h"
#include "layout.h"
#include "nv_tokens.h"
#include "f06_mov.h"
#include "anim.h"
#include "focovivo.h"
#include "movfoco.h"
#include "fusao.h"
#include "artechega.h"
#include "revela.h"
#include "ajustes.h"
#include "diretor.h"
#include "addons.h"
#include "nuvem.h"
#include "fundo.h"
#include "focoprof.h"
#include "corviva.h"
#include "ctxlista.h"
#include "vistocont.h"
#include "cwordem.h"
#include "progresso.h"
#include <time.h>
#include "ctxmenu.h"
#include "relogiocap.h"
#include "ponteiro.h"
#include "rolagemtoque.h"
#include "telefoneui.h"
#include "escala.h"
#include "anos.h"
#include "salvos.h"
#include "dados.h"
#include "home.h"
#include "fileiras.h"
#include "extras.h"
#include "perfisessao.h"
#include <pthread.h>
// Preto e branco com o alfa da prancha: a cor vem do token, so o alfa e daqui.
#define COR_PRETO(al)  ((NV_C_BIBLIO_CONTACT & ~0xFFu) | (al))
#define COR_BRANCO(al) ((NV_C_SURFACE_ACTIVE & ~0xFFu) | (al))
#ifdef NV_TOUCH_UI
#include "perfis.h"
#include <limits.h>
#endif
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>
#include <unistd.h>
#include <math.h>

// MEDIDAS do web (catalogSeeAllScreen, .seeall-card): cartaz de 248 de largura
// e raio 12. A 1920 cabem 5 colunas com o gutter da tela dos dois lados.
// #359: com a rail fixa da Moderna o x0 vai a ~218 e a 5a coluna entrava
// ~42 px por baixo do painel da direita. Quantas colunas cabem sai de
// vtColunas (x0 de ajustes_conteudo_x ate o painel); recolhida e Padrao
// continuam com 5, como antes.
static int genTem(void);
static int legendaOculta(void);
static int grupo(const char *g);
static float vtAbasY(void);
static float vtGeneroY(void);
static float vtTopo(void);
static int vtColunas(void);
static float vtCardLargura(void);
static float vtCardAltura(void);
#define VT_COLS      vtColunas()
#define VT_COLS_MAX  5
#define VT_CARD_BASE_W (248.0f / gfx_escala_txt())
#define VT_CARD_W   vtCardLargura()
#define VT_CARD_H   vtCardAltura()
// .seeall-grid tinha 16; na TV o dono pediu mais ar entre os cartazes (13/10).
#define VT_GAP_X    (vtTelefone() ? 16.0f : 28.0f / gfx_escala_txt())
#define VT_GAP_Y    (20.0f + 40.0f)       // gap + a linha de titulo sob o cartaz
// GRADE na TV: sem o nome sob o cartaz (o painel ja diz tudo), so o vao.
#define VT_GRADE_GAP_Y (vtTelefone() ? VT_GAP_Y : 44.0f)
#define VT_TOPO    vtTopo()
// LARGURA UTIL DA GRADE: as 5 colunas de sempre (5 x 248 + 4 x 16). Toda
// exibicao cabe nela, e o painel de detalhe a direita nunca e invadido.
#define VT_CW      vtLarguraUtil()
// A linha da filmografia (exibicao "Linha do tempo"): cartao deitado de 236.
#define VT_LINHA_H 236.0f
#define VT_TL_GAP  28.0f   // vao entre os cartoes da linha = o do seletor ao 1o (253+52 -> 332)

// PAINEL DE DETALHE, a direita. Medidas do web (.seeall-detail), que as ancora
// explicitamente na tela real de 1920x1080: top 170, largura 336. A margem
// direita e a da ilha do relogio (14/10, "margem componente solto"): o painel
// termina na mesma vertical que ela, nao 40 px antes.
//
// FIXO e nao rolando junto: o proprio CSS registra que `position: sticky` nao
// existe no Chromium 53 da TV e que sem `fixed` o painel sumia assim que o dono
// descia. Aqui nao ha fluxo nenhum — ele so nao recebe scrollY.
#define VT_PAN_W   336.0f
#define VT_PAN_X   (NV_TELA_W - NV_ILHA_MARGEM_D - VT_PAN_W)
#define VT_PAN_VAO  24.0f   // vao minimo entre a ultima coluna e o painel
#define VT_PAN_Y   VT_TOPO
#define VT_PAN_ART_H (330.0f / gfx_escala_txt())
#define VT_PAN_ART_W (220.0f / gfx_escala_txt())
static int   aberta, foco, pedAbrir = -1, pedReproduzir = -1;
typedef struct {
  int            ativo;
  long           tmdbId;
  char           tipo[8];
  unsigned       geracao;
  NvPerfilSessao sessao;
} VtReproduzirTmdb;
static VtReproduzirTmdb reproduzirPendente;
static unsigned reproduzirGeracao;
static void vtLimparReproduzirPendente(void) {
  memset(&reproduzirPendente, 0, sizeof reproduzirPendente);
  reproduzirGeracao++;
}
static int pedRelogio;
static int panAcaoFoco, panAcao;
enum { VT_PAN_ACAO_PLAY = 0, VT_PAN_ACAO_DETALHES, VT_PAN_ACAO_SALVAR, VT_PAN_ACOES_N };
static float genRol;
/* Geometria B8 (1920x1080 logicos, INTEGRACAO.md / CAPTURE-MAP.json). */
#define VT_B8_CAB_X           48.0f
#define VT_B8_CAB_H           60.0f
#define VT_B8_CAB_Y           (REL_YC - VT_B8_CAB_H * 0.5f)   // centrada na capsula do relogio
#define VT_B8_CHIPS_X        120.0f
#define VT_B8_CHIPS_Y        140.0f
#define VT_B8_CHIPS_W       1160.0f
#define VT_B8_CHIPS_H         56.0f
#define VT_B8_GRADE_X        120.0f
#define VT_B8_GRADE_Y        236.0f
#define VT_B8_CARD_W         206.0f
#define VT_B8_CARD_H         309.0f
#define VT_B8_PASSO_X        232.0f
#define VT_B8_PASSO_Y        396.0f
#define VT_B8_CORTE_W       1300.0f
#define VT_B8_CORTE_Y       1032.0f
#define VT_B8_FADE_Y         992.0f
#define VT_B8_PAN_X         1320.0f
#define VT_B8_PAN_Y          140.0f
#define VT_B8_PAN_W          552.0f
#define VT_B8_PAN_H          892.0f
#define VT_B8_PAN_ARTE_H     490.0f
#define VT_B8_PAN_PAD_X       40.0f
#define VT_B8_PAN_PAD_B       36.0f
#define VT_B8_PAN_LOGO_Y     394.0f
#define VT_B8_PAN_LOGO_H      94.0f
#define VT_B8_PAN_LOGO_DIR    48.0f
#define VT_B8_PAN_MARCA_W    418.0f   // teto do logo dentro da faixa de 472 x 94
#define VT_B8_PAN_MARCA_H     90.0f
#define VT_B8_PAN_TXT_W      472.0f
static int vtB8Ativo(void);
// A COLECAO DE UM DIRETOR (E17lE): retrato, ficha e "A seguir" no alto, e abaixo
// a filmografia na Linha do tempo (uma fileira) ou na Grade.
#define VT_DIR_X       120.0f
#define VT_DIR_CARD_W  212.0f
#define VT_DIR_CARD_H  322.0f
#define VT_DIR_PASSO_X 244.0f
#define VT_DIR_PASSO_Y 412.0f
#define VT_DIR_TOPO    520.0f
enum { DIR_SEGUIR, DIR_LINHA, DIR_GRADE, DIR_EXIB, DIR_N };
static int   dirCur, dirSeguinte;        // cursor do cabecalho; indice do "A seguir" (-1 = nenhum)
static float dirRol, dirVel, dirAnim[DIR_N];
static int   vtDirAtivo(void);
static void  vtVazio(float a, float y);
static int   vtEstaVazio(int n);
static float vtDirX(void);
static void  vtDirAbrir(void);
static float vtB8X0(void);
static float vtB8GradeY(void);
static int vtB8Cols(void);
static float vtB8CardW(void);
static float vtB8CardH(void);
static float vtB8PassoX(void);
static float vtB8PassoY(void);
static float vtB8Esc(void);
static int vtCb;
// CINEMA B (CF-20): a linha da grade mede 480 (cartaz 384, nome de uma linha de
// 26 e a meta de 28, com 14 de placa em cima e embaixo); com um nome de duas
// linhas na fileira, 506.
#define VT_CB_PASSO_Y 480.0f
#define VT_CB_NOME_LD  26.0f
#define VT_CB_PLACA    14.0f
static GfxRect vtB8PanRect(void);
static GfxRect vtB8ChipsRect(void);
static void vtB8LimparEstado(void);
static void vtB8LimparEscolha(void);
static void vtPainelInvalidarPedido(void);
static void vtPainelSincronizar(uint32_t agora);
static float anim, scrollY, velY;
#ifdef NV_TOUCH_UI
static int toqueLivre;
static ToqueRolagem toqueAbas;
static int toqueNasAbas;
#endif
static char  titulo[96];
static const ColFolder *collection;
// col_por_catalogo devolve um snapshot por thread que a proxima consulta pode
// substituir/realocar. A tela guarda a pasta por muitos quadros, entao a copia
// dela fica aqui, no tamanho exato da pasta aberta.
typedef struct { ColFolder f; ColSource s[]; } VtPastaCopia;
static VtPastaCopia *pastaCopia;
static void pastaCopiaSoltar(void) {
  free(pastaCopia);
  pastaCopia = NULL;
}
static void pastaExterna(const ColFolder *f) {
  if (!pastaCopia || f != &pastaCopia->f) pastaCopiaSoltar();
  collection = f;
}
static const ColFolder *pastaCopiaGuardar(const ColFolder *f) {
  VtPastaCopia *nova = NULL;
  if (f && f->sources && f->nSources > 0) {
    size_t n = (size_t)f->nSources;
    nova = malloc(sizeof *nova + sizeof(ColSource) * n);
    if (nova) {
      nova->f = *f;
      memcpy(nova->s, f->sources, sizeof(ColSource) * n);
      nova->f.sources = nova->s;
    }
  }
  pastaCopiaSoltar();
  pastaCopia = nova;
  return nova ? &nova->f : NULL;
}
static void pastaFechar(void) {
  pastaCopiaSoltar();
  collection = NULL;
}
static ColFolder servidor;
static ColSource servidorFontes[SRV_VISAO_MAX];
static char servidorRaiz[96];
static char servidorChaves[SRV_VISAO_MAX][96];
static int servidorAtivo, servidorFiltro, servidorOrdem, servidorControle;
static int servidorInicio;
enum { SRV_FILTRAR, SRV_ORDENAR, SRV_GENERO, SRV_ANTERIOR, SRV_SEGUINTE, SRV_CONTROLES };
static char servidorGeneros[32][64];
static int servidorGeneroN, servidorGenero;
static float servidorControleAnim[SRV_CONTROLES];
static int servidorMapa[VT_UI_MAX], servidorN = -1, servidorLidos = -1;
static const char *const SRV_FILTROS[] = { "Todos", "Filmes", "Séries", "Não assistido", "Fonte HDR", "4K" };
static const char *const SRV_ORDENS[] = { "Recentes", "Nome (A–Z)", "Ano", "Nota" };
static void vitCancelar(void);
static void vitManualLiberarSlot(void);
static int source, tabFocus, tabCursor, timeline, ranked;
static float tabRol;
static int vtTelefone(void) {
  return telefoneui_ativo();
}
static float vtEscala(void) { return vtTelefone() ? gfx_escala_ui() : gfx_escala_txt(); }
static float vitAnc(float v) { return v / vtEscala(); }
/* Keep measurements valid outside drawing too (focus, gestures and menus). */
#undef NV_TELA_W
#undef NV_TELA_H
#define NV_TELA_W (NV_LAYOUT_REAL_W / vtEscala())
#define NV_TELA_H (NV_LAYOUT_REAL_H / vtEscala())
static int vtTimelineRetrato(void) { return timeline && vtTelefone() && NV_TELA_H > NV_TELA_W; }
static float vtInicio(void) {
  if(layout_desktop_ativo()) return ajustes_conteudo_x()/vtEscala();
  return vtTelefone() ? 48.0f + ajustes_rail_largura_fixa() / vtEscala() : ajustes_conteudo_x();
}
static float vtFim(void) { return vtTelefone() ? NV_TELA_W - 48.0f : VT_PAN_X - VT_PAN_VAO; }
static float vtCabecalhoLargura(float x, float original) {
  if (!vtTelefone()) return original;
  float fim = NV_TELA_W - 48.0f;
  if (vtTimelineRetrato()) fim -= 180.0f;
  return fminf(original, fim - x);
}
static GfxRect vtTimelineCard(float cy) {
  float x = fminf(vtFim(), vtInicio() + (vtTimelineRetrato() ? 96.0f : 158.0f));
  float w = fmaxf(0.0f, vtFim() - x);
  if (vtTelefone()) w = fminf(1000.0f, w);
  return (GfxRect){x, cy, w, VT_CARD_H};
}
static GfxRect vtTimelineArte(GfxRect card) {
  float w = fminf(376.0f / gfx_escala_txt(), fminf(card.w * 0.36f,
                    (card.h - 24.0f) * 376.0f / 212.0f));
  return (GfxRect){card.x + 12.0f, card.y + 12.0f, w, w * 212.0f / 376.0f};
}
// Colunas que cabem entre o inicio do conteudo (a rail fixa entra por
// ajustes_conteudo_x, a fonte unica do recuo) e o painel, com VT_PAN_VAO de
// folga. Tira colunas, nao encolhe o cartaz (regra de ajustes_area_conteudo).
static float vtLarguraUtil(void) {
  float w = 5.0f * VT_CARD_W + 4.0f * VT_GAP_X;
  // #521: with the fixed rail only four columns fit left of the panel; the wide
  // layouts must shrink to what is left instead of running under it.
  return vtTelefone() ? w : fminf(w, vtFim() - vtInicio());
}
static int vtColunas(void) {
  if (timeline) return 1;
  if (vtTelefone()) {
    if (NV_TELA_H > NV_TELA_W) return 3;
    int n = (int)((vtFim() - vtInicio() + VT_GAP_X) / (VT_CARD_BASE_W + VT_GAP_X));
    return n < 1 ? 1 : n;
  }
  // #521/#205: contam as colunas que cabem em px REAIS (o cartaz sai da escala
  // de texto); contar na camada ampliada perderia uma coluna por quadro.
  float livre = (NV_LAYOUT_REAL_W - NV_CHROME_EDGE - VT_PAN_W - VT_PAN_VAO) / gfx_escala_txt() - ajustes_conteudo_x() + VT_GAP_X;
  int n = (int)(livre / (VT_CARD_BASE_W + VT_GAP_X) + 0.001f);
  return n < 1 ? 1 : n > VT_COLS_MAX ? VT_COLS_MAX : n;
}
static float vtCardLargura(void) {
  if (!vtTelefone() || timeline) return VT_CARD_BASE_W;
  return fmaxf(1.0f, (vtFim() - vtInicio() - (VT_COLS - 1) * VT_GAP_X) / VT_COLS);
}
static float vtCardAltura(void) { return timeline ? VT_LINHA_H : VT_CARD_W * 1.5f; }
static float tabAnim[COL_SOURCE_MAX];
static int order[VT_UI_MAX], orderN=-1;
static char catalogId[96];

// --- EXIBICAO DA COLECAO ------------------------------------------------------
//
// Pedido do dono (06/10): "nas colecoes vamos colocar tipos diferentes onde a
// pessoa pode escolher, igual temos o dos diretores que e um timeline". A
// filmografia em linha do tempo era a UNICA variacao, e so os Diretores a
// tinham. Agora toda colecao escolhe a sua, no botao "Exibição" ao lado das
// abas, e a escolha fica gravada por perfil e por pasta.
//
// AUTOMATICO (layAuto): Diretores = linha do tempo; todas as outras pastas
// usam Grade. O ajuste global ou a escolha da pasta pode usar outra exibicao.
//
// TODAS AS EXIBICOES SAO A MESMA TELA: uma tabela de celulas (posicao e caixa
// de cada titulo, relativas ao inicio da grade) montada uma vez por mudanca, e
// a navegacao anda nela por LINHAS (celLin) e pelo centro mais proximo. Nenhuma
// conta de "colunas" sobrou no desenho nem no D-pad.
//
// CUSTO NA TV: nenhuma passada de blur, nenhuma textura nova por quadro. As
// artes saem do mesmo tex_cache por largura; Mural pede a arte deitada, que o
// cache ja tem das fileiras da home.
static const char *LAY_NOME[VT_LAY_N] = {
  "Padrão", "Grade", "Linha do tempo", "Ranking", "Saga", "Décadas", "Mural", "Vitrine",
  "Fluxo de capas"
};
static const char *LAY_ICONE[VT_LAY_N] = {
  "aj_sliders-horizontal", "aj_layout-dashboard", "aj_rows-3", "aj_list-ordered", "aj_layers", "aj_calendar", "aj_images",
  "aj_monitor-play", "aj_film"
};
// A ordem do botao "Exibição": a horizontal logo depois da vertical.
static const unsigned char LAY_CICLO[] = {
  VT_LAY_GRADE, VT_LAY_LINHA, VT_LAY_FLUXO, VT_LAY_RANKING, VT_LAY_SAGA,
  VT_LAY_DECADAS, VT_LAY_MURAL, VT_LAY_VITRINE,
  VT_LAY_AUTO   // "Padrão": a pasta volta a seguir o ajuste do perfil (#535)
};
static int layEscolha;            // gravada (VT_LAY_AUTO = nunca escolheu)
static int semVitrineAuto;        // aberta por vertudo_abrir (ver layAuto)
// A pagina de uma fileira e temporaria: nunca altera a exibicao da colecao.
static int vitTudo, vitTudoFiltro, vitTudoGrupo, vitTudoEscolha, vitTudoSemAuto;
static int vitTudoFonteAntes, vitTudoLinha, vitTudoN, vitTudoBruto = -1, vitTudoMaisBruto = -1;
static unsigned vitTudoRev;
static SDL_Keycode vitTudoTecla;
static short vitTudoIdx[VT_UI_MAX];
_Static_assert(VT_UI_MAX <= 32767, "indices da fileira cabem em short");
static const ColFolder *vitTudoOrigem;
static ColFolder vitTudoPasta;
static ColSource vitTudoFonte;
static char vitTudoBase[NV_ADDON_URL_MAX], vitTudoNome[96];
static int vitVoltarTudo(void);
static int lay = VT_LAY_GRADE;    // a que esta na tela
static float pillAnim;            // foco no botao "Exibição"
static float exibAbre, exibAbreV; // o trilho das exibicoes: 0 recolhido, 1 aberto
static int abaEmFoco(int i), generoEmFoco(void), servidorEmFoco(int i);
static MovFoco panMov;            // os botoes do painel da direita
// O seletor nasce recolhido (so a exibicao aberta); OK abre o trilho inteiro e
// `exibCursor` anda nele (indice em LAY_CICLO). Escolher, Voltar ou sair recolhe.
static int exibAberta, exibCursor;
// CINEMA B (CF-20/21, CS-09/10): os titulos do estudio ou do canal abertos de
// Detalhes. A Grade sem o painel: 6 colunas de 256 x 384, nome e «ano · TMDB»
// embaixo, a placa de vidro no foco, o logo e o nome no cabecalho e
// «Carregar mais» no fim (20 por pagina, sem pedir sozinho).
static int vtCbPend, vtCbMais, vtCbMaisN;
static char vtCbLogo[512], vtCbLogoPend[512];
static float vtCbPl[4], vtCbPlV[4];
static char vtCbExibFoco;   // dono do foco vivo da capsula «Exibição»
static float vtCbT = 10.0f;   // desde a abertura: cabecalho e cascata da grade (M-17)
void vertudo_estilo_cb(int on, const char *logo) {
  vtCbPend = on != 0;
  snprintf(vtCbLogoPend, sizeof vtCbLogoPend, "%s", on && logo ? logo : "");
}
static void vtCbTomar(void) {
  vtCb = vtCbPend; vtCbPend = 0;
  snprintf(vtCbLogo, sizeof vtCbLogo, "%s", vtCbLogoPend); vtCbLogoPend[0] = 0;
  vtCbMais = vtCbMaisN = 0; vtCbT = 0.0f;
  memset(vtCbPl, 0, sizeof vtCbPl); memset(vtCbPlV, 0, sizeof vtCbPlV);
}
// ESTILO DAS ABAS (#205). Menu suspenso: lista aberta e o item sob o cursor.
// Paginas: o deslize do carrossel
// (+1 entrando da direita, -1 da esquerda, 0 em repouso).
static int   ddAberto, ddCursor;
static float ddAnim, ddAnimV, ddMenuX, ddMenuW, ddMenuY, ddAreaW, pgSlide, pgSlideV;
static int pgAnt;                // a pagina que sai no deslize
// GENERO DO CATALOGO (issue #656): opcoes do manifesto, escolha manual nesta
// sessao. genSel=-1 e "Todos"; senao indice em genOps.
#define GEN_MAX 32
static char genOps[GEN_MAX][128], vtBase[NV_ADDON_URL_MAX], vtTipo[24];
// B8: 1 = o foco mora na grade ou no painel (os cartazes em repouso recuam
// para 83%); 0 = nos chips do topo.
static float vtRepouso = 1.0f;
static int genN, genSel = -1, genAtivo, genObrigatorio, genTemCustom, genPend;
static Uint32 genPendEm;
static float genAnim;
static int tabAntesExib = -1;
static void abasReiniciar(void);
static float celX[VT_UI_MAX], celY[VT_UI_MAX], celW[VT_UI_MAX], celH[VT_UI_MAX];
static short celLin[VT_UI_MAX], celCol[VT_UI_MAX];
static int   celN = -1, celLay = -1, celB8 = -1;
static int celTelefone = -1;
static float celAreaW, celTelaH;
static float celFim;              // altura do conteudo inteiro
// DECADAS: o cabecalho de cada secao (ano da decada, quantos titulos, y).
#define VT_DEC_MAX 40
#define VT_DEC_H   96.0f
static int   decN, decAno[VT_DEC_MAX], decQtd[VT_DEC_MAX];
static float decY[VT_DEC_MAX];
// SAGA: a trilha de capitulos acima de cada linha de cartoes.
#define VT_SAGA_TRILHA 44.0f
static float x0Atual;
// SAGA: quem ja foi visto, conferido na montagem e a cada 1,5 s (a volta do
// player marca um capitulo). Nunca por quadro: cada consulta copia o CatItem.
static unsigned char celVisto[VT_UI_MAX];
static int sagaVistos;
// "Voce viu N de M" do cabecalho: titulos distintos (tt/tmdb/episodio) da lista.
static int vcVistos, vcTotal;
// Geometria do ultimo cabecalho desenhado (sobretitulo, nome) e pontos do anel:
// os testes de captura conferem o arranjo sem ler pixel.
static GfxRect cabEb, cabTt, cabSw;
static int cabPontos;
static float cabFim, vitHeroTopo;   // Vitrine: pe do cabecalho e topo do bloco do destaque
static float cabCy = 218.0f;        // centro da linha do anel e do seletor
static Uint32 vistosEm;             // ajustes_conteudo_x() do quadro (desenho)

// LINHA DO TEMPO ANIMADA (13/10): o foco de cada ano (0..1, mola) e o y do
// preenchimento da linha (coordenada da grade; < 0 = posicionar sem animar).
// Floats por quadro, nenhuma textura; a mola ja respeita a animacao reduzida.
static float tlFoco[VT_UI_MAX], tlProg = -1.0f;
#define VT_TL_PONTO (VT_LINHA_H * 0.5f)   // centro do ponto do ano: o centro do cartao

// LINHA DO TEMPO HORIZONTAL (Cover Flow, 13/10; 14/10 sem inclinacao): o cartaz
// em foco no centro, grande; os vizinhos RETOS atras dele, menores, escuros e
// sobrepostos (profundidade so por escala, recobrimento e veu). A faixa vai de
// ponta a ponta e a ficha do titulo fica ABAIXO da linha do tempo. `fluxoPos` e
// o foco em mola (< 0 = posicionar sem animar).
static float fluxoPos = -1.0f;
static float fluxoV;
static float fluxoFim(void) { return vtTelefone() ? vtFim() : NV_TELA_W - 48.0f; }
static float fluxoAltura(void) {
  if (vtTelefone()) return 300.0f / gfx_escala_txt();
  float h = NV_TELA_H - VT_TOPO;
  // Reserve the year label, title/logo, metadata and synopsis below the covers.
  return fminf((fluxoFim() - vtInicio()) * .35f * 1.5f,
               fminf(h * .60f, h * .98f - 76.0f - 158.0f));
}
#define VT_FLX_H fluxoAltura()
#define VT_FLX_W (VT_FLX_H / 1.5f)
static float fluxoTopo(void) { return VT_TOPO + (vtTelefone() ? 40.0f : (NV_TELA_H - VT_TOPO) * .01f); }
static float fluxoCentro(float x0) { return (x0 + fluxoFim()) * 0.5f; }
static float fluxoLinhaY(void) { return fluxoTopo() + VT_FLX_H + (vtTelefone() ? 64.0f : (NV_TELA_H - VT_TOPO) * .01f); }
static float fluxoInfoY(void) { return fluxoLinhaY() + 76.0f; }
// Caixa do titulo i e quanto ele escurece (0 no foco). O 6o vizinho cai na ponta.
static GfxRect fluxoRect(int i, float x0, float *sombra) {
  float W = VT_FLX_W, H = VT_FLX_H, d = i - fluxoPos, ad = fabsf(d), s = fminf(ad, 1.0f);
  float A = W * 0.78f, alem = fmaxf(0.0f, ad - 1.0f);
  float S = fmaxf(W * 0.3f, (fluxoFim() - x0) * 0.5f - A) / 5.0f * 0.97f;
  float off = ad < 1.0f ? d * A : copysignf(A + alem * S, d);
  float k = fmaxf(0.4f, 1.0f - 0.18f * s - 0.07f * alem), w = W * k, h = H * k;
  if (sombra) *sombra = fminf(0.85f, 0.5f * s + 0.1f * alem);
  return (GfxRect){ fluxoCentro(x0) + off - w * 0.5f, fluxoTopo() + (H - h) * 0.5f, w, h };
}

static int ordenaPorAno(void) {
  return vtDirAtivo() || lay == VT_LAY_LINHA || lay == VT_LAY_FLUXO || lay == VT_LAY_SAGA || lay == VT_LAY_DECADAS;
}
// MICRO-ANIMACOES (revela.h): a arte chegando por cartaz e a onda da grade.
// A onda e ARMADA quando uma grade nova e pedida (abrir, trocar de fonte) e
// dispara no primeiro quadro que tem itens — rolar ou voltar do detalhe nao
// a repete.
static RevelaArte revArte[VT_UI_MAX];
static Uint32 semArteEm[VT_UI_MAX];   // desde quando o cartaz espera a arte
static Uint32 ondaEm;
static int ondaArmada;
static void armarOnda(void) {
  ondaArmada = 1; ondaEm = 0;
  memset(revArte, 0, sizeof revArte);
  memset(semArteEm, 0, sizeof semArteEm);
}
// A fonte escolhida NAO TEM ENDERECO ainda: o addon dela nao esta instalado
// nesta TV, ou a sonda de manifesto ainda nao respondeu. Ver openSource.
static int semFonte;
static int grupo(const char *nome) {
  return collection && !strcmp(collection->group, nome);
}
static void corColecao(float *r,float *g,float *b) {
  col_cor(collection,r,g,b);
  // Serviços preservam sua marca. Famílias editoriais sem marca própria usam
  // cor apenas em seleção/estado, mantendo as superfícies neutras.
  if (grupo("Genres")) {*r=.075f;*g=.34f;*b=.285f;}
  else if (grupo("Themes")) {*r=.34f;*g=.13f;*b=.38f;}
  else if (grupo("Film Collections") || grupo("TV Collections"))
    {*r=.12f;*g=.27f;*b=.40f;}
}

// SERVICO DE STREAMING (pedido do dono, 13/10): sem o rotulo "STREAMING" no
// topo, o wordmark do servico no lugar do titulo e o degrade na cor da marca.
// O wordmark e o da pasta, ou o do TMDB; sem nenhum, fica o titulo em texto.
static const MarcaStream *marcaServico(void) {
  return grupo("Streaming") ? marca_stream(collection->title) : NULL;
}
static const char *wordmarkServico(void) {
  const char *u;
  if (!grupo("Streaming")) return "";
  if (collection->logo[0]) return collection->logo;
  u = marca_stream_logo(marcaServico());
  return u;
}
// O degrade do destaque na cor da marca, por cima da arte e sob o texto. Cor
// ja escura (marcastream.h): o branco do texto segue passando de 4,5:1. `h` e
// a altura: a faixa do cabecalho, ou a tela toda sob a arte inteira da Dinamica.
static void degradeMarca(float a, float h) {
  const MarcaStream *m = marcaServico();
  float c[3];
  CorvivaPaleta p;
  const char *w;
  if (m) { c[0] = m->r; c[1] = m->g; c[2] = m->b; }
  else {
    // Servico fora da tabela: a cor sai do wordmark (corviva), escurecida.
    if (!grupo("Streaming") || !*(w = wordmarkServico()) || !corviva_paleta(w, &p) || !p.ok) return;
    c[0] = p.grad[2][0] * 0.55f; c[1] = p.grad[2][1] * 0.55f; c[2] = p.grad[2][2] * 0.55f;
  }
  // A BASE DA FAIXA ESVANECE EM ALFA (uPar.x = onde o esvanecer comeca, em
  // fracao da altura): o degradê e a cor da marca sobre o Frost, e sem isso a
  // borda inferior era um degrau duro no meio da tela (Netflix na TCL: vermelho
  // em cima, teal embaixo, corte seco a ~48% da altura).
  { float faixas = fminf(240.0f, h * 0.5f);
    gfx_rect((GfxRect){ 0.0f, 0.0f, NV_TELA_W, h }, 0, GFX_FUNDO_DIN, 0.15f,
             1.0f - faixas / h, 0, 0, c[0], c[1], c[2], 0.78f * a); }
}

// As abas de fonte pertencem ao mesmo fluxo de selecao da folha de fontes.
// Mantem o acento reconhecivel, mas o mistura ao fundo para nao virar uma
// faixa azul/branca solta sobre a arte. A excecao para tons quase brancos
// preserva a leitura da tinta escura nos temas Branco e Grafite.
// Desde os acentos de 03/10 e o proprio acento (ver botao_cor_foco).
static void corFocoFonte(float *r, float *g, float *b) {
  ajustes_acento(r, g, b);
}

// Texto que vai da cor de repouso (cinza `base`) a tinta do foco: a linha e
// branca e a cor entra no desenho, sem rasterizar de novo a cada degrau.
static float vtTinta(float base, float f) { return anim_mistura(base, (float)ajustes_tinta_foco(), f) / 255.0f; }
static void vtTexto(TxtLinha l, float x, float y, float c, float a) { txt_desenhar_tom(l, x, y, c, c, c, a); }
// Faixa de abas/chips: rola com a mola da rolagem, sem pular a pagina.
typedef struct { float v; unsigned q; } VtRol;
static void vtRolar(float *rol, VtRol *r, float alvo) {
  if (anim_quadro_id == r->q) return;
  int nova = anim_quadro_id - r->q > 12u;
  r->q = anim_quadro_id;
  if (nova || anim_dt_quadro <= 0.0f || anim_politica_reduzida) { *rol = alvo; r->v = 0; return; }
  *rol = anim_mola2(&r->v, *rol, alvo, anim_dt_quadro, NV_MOLA2_SCROLL);
  if (fabsf(*rol - alvo) < 0.4f && fabsf(r->v) < 4.0f) { *rol = alvo; r->v = 0; }
}
static VtRol rolAbas, rolGen;
// O ITEM EM FOCO RESPONDE INTEIRO (MOVIMENTO.md): placa, icone e nome crescem juntos na
// mola do app, afundam com o OK e cedem quando a seta bate na ponta. So transforma o
// desenho: o alvo do ponteiro e registrado antes, no retangulo de repouso. Quem chama
// devolve a transformacao com gfx_transforma_por.
static AnimBorda vtBordaX, vtBordaY;
static GfxTransforma vtResponde(GfxRect r, float s, int foc) {
  GfxTransforma t = gfx_transforma_ler();
  float dx = foc ? vtBordaX.x : 0.0f, dy = foc ? vtBordaY.x : 0.0f;
  if (s != 1.0f || dx != 0.0f || dy != 0.0f)
    gfx_transformar_sobre(r.x + r.w * 0.5f, r.y + r.h * 0.5f, s, dx, dy);
  return t;
}
static GfxTransforma vtItem(const void *dono, int item, GfxRect r, int foc, float max) {
  return vtResponde(r, foco_vivo_escala(dono, item, foc, max), foc);
}
// Numa fileira o chip largo cresce so ate a metade do vao: os vizinhos nunca se tocam.
static float vtEscalaChip(float w, float vao) { return fminf(NV_FOCUS_SCALE, 1.0f + vao / w); }
// Fim de linha ou de lista. Com pagina por vir nao e limite: a lista ainda cresce.
static void vtBateX(float lado) { anim_borda_bater(&vtBordaX, lado); }
static void vtBateY(float lado) { if (desc_vertudo_fim() || desc_vertudo_erro()) anim_borda_bater(&vtBordaY, lado); }
static void focoAbaFonte(GfxRect r, float f, float a) {
  float ar, ag, ab, sr, sg, sb;
  GfxRect luz;
  if (f <= 0.01f) return;
  ajustes_acento(&ar, &ag, &ab);
  luz = (GfxRect){r.x - r.h * 0.45f, r.y - r.h * 0.45f,
                  r.w + r.h * 0.90f, r.h * 2.0f};
  gfx_rect(luz, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f,
           ar, ag, ab, 0.16f * f * a);
  corFocoFonte(&sr, &sg, &sb);
  gfx_cor(r, NV_RAIO_PILL, sr, sg, sb, f * a);
  gfx_rect(r, 0, GFX_BRILHO_TOPO, NV_RAIO_PILL, 0.24f, 0, 0.5f,
           1, 1, 1, 0.10f * f * a);
}
static const char *vtOrigemRotulo(void);
static const char *rotuloGrupo(void) {
  if (!collection) {
    if (!strcmp(vtTipo, "series")) return "Séries";
    if (!strcmp(vtTipo, "movie")) return "Filmes";
    if (ranked) return "RANKING";
    return "Catálogo";
  }
  if (grupo("Directors")) return "FILMOGRAFIA";
  if (grupo("Awards")) return "PRÊMIOS E CÂNONE";
  if (grupo("Genres")) return "GÊNERO";
  if (grupo("Themes")) return "TEMA";
  if (grupo("Streaming")) return "STREAMING";
  if (ranked) return "RANKING";
  if (collection->local || collection->extra ||
      !strcmp(collection->groupId, "listas_fixadas") ||
      !collection->group[0]) return "Lista do Nuvio";
  return "COLEÇÃO";
}
static const char *legendaGrupo(void) {
  if (lay == VT_LAY_LINHA || lay == VT_LAY_FLUXO) return grupo("Directors") ? "Filmografia em ordem cronológica"
                                                    : "Em ordem cronológica";
  if (lay == VT_LAY_SAGA) return "Saga em ordem de lançamento";
  if (lay == VT_LAY_DECADAS) return "Organizado por década";
  if (grupo("Awards")) return ranked ? "Ranking na ordem original" : "Lista de prêmios configurada pelo usuário";
  if (grupo("Genres")) return "Títulos do gênero no seu catálogo";
  if (grupo("Themes")) return "Uma curadoria por tema e atmosfera";
  if (grupo("Streaming")) return "Catálogo organizado por serviço";
  return ranked ? "Ordem original do ranking" : "Seleção do seu catálogo";
}

// 9999 sem ano: na ordem cronologica o titulo sem data vai para o fim.
static int yearOf(const CatItem *it) {
  int a = nv_ano_meta(it->meta);
  return a ? a : 9999;
}
static int nItens(void);
static int itemDaLista(int i, CatItem *out) {
  if (vitTudo && vitTudoFiltro) {
    if (i < 0 || i >= nItens()) return 0;
    i = vitTudoIdx[i];
  }
  return desc_vertudo_item(i, out);
}
static int viewItem(int i,CatItem *out) {if (servidorAtivo) return i >= 0 && i < servidorN && desc_vertudo_item(servidorMapa[i], out); return itemDaLista(ordenaPorAno()&&i<orderN?order[i]:i,out);}

// O foco pertence ao titulo, nao ao indice: ocultar um filme pode trocar a
// lista sem mudar seu tamanho. Chaves pequenas evitam guardar outro CatItem.
typedef struct { char id[64], tipo[16]; long tmdb; } VtChave;
static VtChave focoChave;
static VtChave fluxoChaves[VT_UI_MAX];
static int fluxoChavesN, fluxoPendente;
static unsigned gradeRevisao, gradePonteiroRevisao;
static int gradeRevisaoValida, gradePonteiroValido, focoLembrado = -1;
static void guardarChave(VtChave *chave, const CatItem *it) {
  memset(chave, 0, sizeof *chave);
  if (!it) return;
  snprintf(chave->id, sizeof chave->id, "%s", it->imdb);
  snprintf(chave->tipo, sizeof chave->tipo, "%s", it->tipo);
  chave->tmdb = it->tmdb;
}
static int mesmaChave(const VtChave *chave, const CatItem *it) {
  if (strcmp(chave->tipo, it->tipo)) return 0;
  if (chave->id[0]) return !strcmp(chave->id, it->imdb);
  return chave->tmdb > 0 && chave->tmdb == it->tmdb;
}
static void lembrarFoco(void) {
  CatItem it;
  if (foco == focoLembrado) return;
  guardarChave(&focoChave, viewItem(foco, &it) ? &it : NULL);
  focoLembrado = foco;
}
static void limparFocoCatalogo(void) {
  memset(&focoChave, 0, sizeof focoChave);
  gradeRevisaoValida = 0;
  gradePonteiroValido = 0;
  focoLembrado = -1;
  fluxoChavesN = fluxoPendente = 0;
}
static int atualizarGrade(void);

// --- A ESCOLHA, por perfil e por pasta ---------------------------------------
// Arquivo proprio ("<id da colecao>\t<exibicao>" por linha), gravado por
// dados_gravar como o resto: no Tizen e o que leva a escolha para o IndexedDB.
// Nunca vai para a conta — e escolha deste aparelho, como as fileiras.
#define VT_ESC_MAX 160
static const char *arquivoEscolha(void) {
  static char nome[48];
  snprintf(nome, sizeof nome, "colecao-exibicao-p%d.txt", salvos_perfil_atual());
  return nome;
}
static void chavePasta(const ColFolder *f, char *dst, size_t n) {
  snprintf(dst, n, "%s/%s", f->groupId[0] ? f->groupId : f->group,
           f->id[0] ? f->id : f->title);
  for (char *p = dst; *p; p++) if (*p == '\t' || *p == '\n') *p = ' ';
}
// Le o arquivo inteiro: `chaves`/`vals` recebem ate VT_ESC_MAX linhas.
static int lerEscolhas(char (*chaves)[160], int *vals) {
  char cam[600], buf[300];
  int n = 0;
  FILE *f;
  if (!dados_caminho(cam, sizeof cam, arquivoEscolha())) return 0;
  if (!(f = fopen(cam, "r"))) return 0;
  while (n < VT_ESC_MAX && fgets(buf, sizeof buf, f)) {
    char *tab = strrchr(buf, '\t');
    if (!tab || buf[0] == '#') continue;
    *tab = 0;
    snprintf(chaves[n], 160, "%s", buf);
    vals[n] = atoi(tab + 1);
    if (vals[n] > VT_LAY_AUTO && vals[n] < VT_LAY_N) n++;
  }
  fclose(f);
  return n;
}
static int escolhaGravada(const ColFolder *pasta) {
  static char chaves[VT_ESC_MAX][160];
  int vals[VT_ESC_MAX], n, i;
  char k[160];
  if (!pasta) return VT_LAY_AUTO;
  chavePasta(pasta, k, sizeof k);
  n = lerEscolhas(chaves, vals);
  for (i = 0; i < n; i++) if (!strcmp(chaves[i], k)) return vals[i];
  return VT_LAY_AUTO;
}
static void gravarEscolha(const ColFolder *pasta, int v) {
  static char chaves[VT_ESC_MAX][160];
  int vals[VT_ESC_MAX], n, i, achou = 0;
  char k[160], *txt;
  size_t cap = (size_t)(VT_ESC_MAX + 2) * 172, used = 0;
  if (!pasta) return;
  chavePasta(pasta, k, sizeof k);
  n = lerEscolhas(chaves, vals);
  for (i = 0; i < n; i++) if (!strcmp(chaves[i], k)) {
    achou = 1;
    if (v == VT_LAY_AUTO) {
      memmove(chaves + i, chaves + i + 1, sizeof chaves[0] * (size_t)(n - i - 1));
      memmove(vals + i, vals + i + 1, sizeof vals[0] * (size_t)(n - i - 1));
      n--; i--; continue;
    }
    vals[i] = v;
  }
  // Cheio: a mais antiga sai (a lista e um historico, nao um cadastro).
  if (!achou && v != VT_LAY_AUTO) {
    if (n == VT_ESC_MAX) { memmove(chaves, chaves + 1, sizeof chaves[0] * (VT_ESC_MAX - 1));
                           memmove(vals, vals + 1, sizeof vals[0] * (VT_ESC_MAX - 1)); n--; }
    snprintf(chaves[n], 160, "%s", k); vals[n++] = v;
  }
  if (!(txt = malloc(cap))) return;
  used = (size_t)snprintf(txt, cap, "# Exibicao de cada colecao neste perfil (vertudo.c).\n");
  for (i = 0; i < n && used < cap; i++)
    used += (size_t)snprintf(txt + used, cap - used, "%s\t%d\n", chaves[i], vals[i]);
  if (used < cap) dados_gravar(arquivoEscolha(), txt);
  free(txt);
}

// AUTOMATICO, pelo conteudo da pasta. Ver o cabecalho de VtLayout.
static int layAuto(void) {
  if (!collection || vtCb) return VT_LAY_GRADE;
  // An explicit collection choice is resolved first. A single-catalog
  // See all must stay on its own list, even if it belongs to a collection.
  if (!semVitrineAuto) {
    int padrao = ajustes_colecao_exibicao();
    if (padrao > VT_LAY_AUTO && padrao < VT_LAY_N) return padrao;
  }
  if (grupo("Directors")) return VT_LAY_LINHA;
  // O PADRAO E O DA 2.0.3: Grade para toda pasta (com ou sem abas); so o
  // Diretor vai para a Linha do tempo, como ja ia. Ranking, Saga, Decadas, Mural
  // e Vitrine entram pela escolha global ou pelo botao "Exibição".
  return VT_LAY_GRADE;
}
static void resolverLayout(void) {
  int novo = layEscolha > VT_LAY_AUTO && layEscolha < VT_LAY_N ? layEscolha : layAuto();
  if (novo != lay) {
    if (lay == VT_LAY_VITRINE) vitCancelar();
    lay = novo; celLay = -1; orderN = -1;
  }
  timeline = lay == VT_LAY_LINHA;
}
static void servidorOrdenar(void) {
  int n = desc_vertudo_n();
  CatItem *it;
  if (!servidorAtivo || (n == servidorLidos && servidorN >= 0)) return;
  it = calloc(2, sizeof *it);
  if (!it) return;
  servidorN = 0; servidorLidos = n;
  for (int i = 0; i < n; i++) {
    SrvAchado info = {0};
    int tem;
    if (!desc_vertudo_item(i, it)) continue;
    char genres[sizeof it->genero]; snprintf(genres, sizeof genres, "%s", it->genero);
    for (char *p = genres; p && *p;) {
      char *end = strstr(p, " · "); if (end) *end = 0;
      int k = 0; while (k < servidorGeneroN && strcmp(servidorGeneros[k], p)) k++;
      if (*p && k == servidorGeneroN && k < 32) snprintf(servidorGeneros[servidorGeneroN++], 64, "%s", p);
      p = end ? end + 4 : NULL;
    }
    if (servidorGenero > 0 && !strstr(it->genero, servidorGeneros[servidorGenero - 1])) continue;
    tem = servidores_info(it->imdb, it->tipo, &info);
    if (strcmp(it->tipo, "group") && strcmp(it->tipo, "list") &&
        ((servidorFiltro == 1 && strcmp(it->tipo, "movie")) ||
        (servidorFiltro == 2 && strcmp(it->tipo, "series")) ||
        (servidorFiltro == 3 && (!tem || info.visto)) ||
        (servidorFiltro == 4 && (!tem || !info.hdr)) ||
        (servidorFiltro == 5 && (!tem || info.altura < 2160)))) continue;
    servidorMapa[servidorN++] = i;
  }
  if (servidorOrdem) for (int i = 1; i < servidorN; i++) {
    int j = i, v = servidorMapa[i];
    desc_vertudo_item(v, it);
    while (j > 0) {
      int troca;
      desc_vertudo_item(servidorMapa[j - 1], it + 1);
      troca = servidorOrdem == 1 ? strcasecmp(it->titulo, it[1].titulo) < 0
            : servidorOrdem == 2 ? yearOf(it) > yearOf(it + 1) : it->nota > it[1].nota;
      if (!troca) break;
      servidorMapa[j] = servidorMapa[j - 1]; j--;
    }
    servidorMapa[j] = v;
  }
  free(it);
  if (foco >= servidorN) foco = servidorN > 0 ? servidorN - 1 : 0;
}
// O ENDERECO DA FONTE, que pode nao existir ainda.
//
// Uma pasta que veio da CONTA guarda o addonId (o "id" do manifesto) e, muitas
// vezes, nenhuma URL: quem resolve e o mapa de addons, e ele so conhece o id
// depois que a sonda leu o manifesto daquele addon. Uma pasta que veio do
// PACOTE ja traz a base escrita.
static const char *baseDaFonte(const ColSource *s) {
#if defined(NV_TPK40) || defined(NV_UM_FIO)
  static char base[NV_ADDON_URL_MAX]; // no compiler TLS on Tizen 4/5 (rede.h)
#else
  static _Thread_local char base[NV_ADDON_URL_MAX];
#endif
  if (s->base[0]) return s->base;
  addons_base_por_id_copiar(s->addonId, base, sizeof base);
  return base;
}
// A faixa de abas da grade continua com o teto visual de COL_SOURCE_MAX
// posicoes. Todo indice de aba e absoluto nessa faixa: contar por tipo sem
// esse limite colocaria uma serie/filme de indice 40+ nos buffers de 32 (#661).
static int abaFontesGrade(void) {
  if (!collection) return 0;
  return collection->nSources > COL_SOURCE_MAX ? COL_SOURCE_MAX : collection->nSources;
}
// Uma sincronia pode encolher ou remover a pasta aberta. Fora da faixa valida
// vale a fonte zerada — o mesmo comportamento que a folga tinha antes de uma
// pasta poder passar de COL_SOURCE_MAX fontes (#661).
static const ColSource *fonteAtual(void) {
  static const ColSource vazia;
  if (!collection || source < 0 || source >= collection->nSources) return &vazia;
  return &collection->sources[source];
}

static const char *mensagemSemFonte(const ColSource *s) {
  if (s && !strcmp(s->prov, "tmdb")) return i18n("O TMDB não está configurado nesta TV.");
  if (s && !strcmp(s->prov, "trakt")) return i18n("O Trakt não está configurado nesta TV.");
  if (s && !strcmp(s->prov, "mdblist")) return i18n("O MDBList não está configurado nesta TV.");
  AddonIdentidadeEstado estado = addons_identidade_estado(s ? s->addonId : "");
  if (estado == ADD_IDENTIDADE_PENDENTE || estado == ADD_IDENTIDADE_PRONTA)
    return i18n("Carregando…");
  if (estado == ADD_IDENTIDADE_FALHOU)
    return i18n("Não deu para carregar");
  return i18n("O addon desta coleção não está instalado nesta TV.");
}

static void vitIniciar(void);
static float vitPasso(void);
static void carregarFonte(void);
static void genCarregarBase(const char *base, const char *tipo, const char *catId, const char *fonteGenre);
static void genCarregar(const ColSource *s);
static const char *genPedido(void);
static int vitPaginaFonte(void);
static void vitPedirMais(void);
static void vitFocarLinha(int linha);
static void openSource(void) {
  const ColSource *s=fonteAtual();
  vtLimparReproduzirPendente();
  snprintf(catalogId,sizeof catalogId,"%s",s->catId);
  if (servidorAtivo) {
    servidorGeneroN = servidorGenero = servidorInicio = 0;
    servidorControle = SRV_FILTRAR;
  }
  ranked=strstr(s->catId,"top100")||strstr(s->catId,"top250")||strstr(s->catId,"top10");
  genPend=0;
  genCarregar(s);
  foco=0;scrollY=velY=0;orderN=-1;celLay=-1;armarOnda();
  vtB8LimparEscolha();
  vtPainelInvalidarPedido();
  limparFocoCatalogo();
  resolverLayout();
  // VITRINE: cada aba vira uma fileira, com pedidos independentes e limitados.
  if (lay == VT_LAY_VITRINE) { vitIniciar(); return; }
  carregarFonte();
}
// Pede ao carregador da descoberta o catalogo de `source` (sem mexer na tela).
static void carregarFonte(void) {
  if (!collection) {
    if (vtBase[0]) {
      semFonte = 0;
      foco = 0; scrollY = velY = 0; orderN = -1; armarOnda();
      desc_vertudo_filtro_desde(vtBase, vtTipo, catalogId, genAtivo ? genPedido() : "", 0);
    }
    return;
  }
  const ColSource *s=fonteAtual();
  const char *base=vitTudo ? vitTudoBase : baseDaFonte(s);
  snprintf(catalogId,sizeof catalogId,"%s",s->catId);
#ifdef NV_TOUCH_UI
  toqueLivre = 0;
  toquerol_limpar(&toqueAbas);
#endif
  ranked=strstr(s->catId,"top100")||strstr(s->catId,"top250")||strstr(s->catId,"top10");
  foco=0;scrollY=velY=0;orderN=-1;servidorN=servidorLidos=-1;armarOnda();
  // FONTE NAO-ADDON (issue #44): "tmdb"/"trakt" vinda do site. Nao tem base
  // de catalogo — o conteudo e pedido direto ao servico pelo
  // desc_vertudo_fonte. "Sem fonte" aqui quer dizer servico nao configurado
  // nesta TV (sem chave do TMDB / sem client id do Trakt), nao addon
  // faltando.
  if (s->prov[0]) {
    // Cada provedor tem a sua credencial: prov "mdblist" pede a chave do
    // MDBList, nao o client id do Trakt (#762: a pasta da Home nem
    // consultava num pacote sem Trakt).
    semFonte = !strcmp(s->prov,"tmdb")    ? !desc_chave_tmdb()[0]
             : !strcmp(s->prov,"mdblist") ? !extras_mdblist_tem_chave()
                                         : !nuvem_trakt_cliente()[0];
    snprintf(catalogId,sizeof catalogId,"%s",s->title);
    if (semFonte) {
      printf("[vertudo] fonte %s sem servico configurado: %s\n",
             s->prov, s->title);
      fflush(stdout);
      return;
    }
    desc_vertudo_fonte_desde(s, vitPaginaFonte());
    return;
  }
  // BASE VAZIA NAO VIRA PEDIDO.
  //
  // desc_vertudo_filtro so recusa ponteiro NULO, e `base` e um vetor dentro da
  // ColSource — nunca nulo, as vezes vazio. Com ele vazio a URL montada virava
  // "/catalog/movie/<id>.json", um caminho RELATIVO: no Tizen o XHR resolve
  // isso contra a origem do proprio widget, a resposta e o index.html e nada
  // decodifica. O resultado na tela era a colecao abrindo sem um unico cartaz e
  // sem explicacao (issue #10). Agora a tela DIZ o que falta.
  semFonte = !base[0];
  if (semFonte) {
    printf("[vertudo] fonte sem endereco: addonId=\"%s\" cat=%s/%s\n",
           s->addonId, s->type, s->catId);
    fflush(stdout);
    return;
  }
  char serverKey[192];
  const char *key = s->catId;
  if (servidorAtivo && (!strncmp(key, "jellyfin_", 9) || !strncmp(key, "emby_", 5)) &&
      !strstr(key, "collections") && !strstr(key, "playlists") && !strstr(key, "nextup") && !strstr(key, "_list_")) {
    snprintf(serverKey, sizeof serverKey, "%s|%d|%s", key, servidorOrdem,
             servidorGenero ? servidorGeneros[servidorGenero - 1] : "");
    key = serverKey;
  }
  desc_vertudo_filtro_desde(base, s->type, key, genAtivo ? genPedido() : s->genre,
                            servidorAtivo ? servidorInicio : vitPaginaFonte());
}

static int servidorControleDisponivel(int controle, int total) {
  if (controle < SRV_ANTERIOR) return 1;
  if (controle == SRV_ANTERIOR) return servidorInicio > 0;
  return total > servidorInicio && total - servidorInicio > VT_MAX;
}

static void servidorMudarPagina(int controle) {
  if (!servidorControleDisponivel(controle, desc_vertudo_servidor_total())) return;
  servidorInicio += controle == SRV_ANTERIOR ? -VT_MAX : VT_MAX;
  tabFocus = 0; servidorControle = SRV_FILTRAR;
  limparFocoCatalogo();
  carregarFonte();
}

static void ponteiroServidorPagina(int controle, int unused) {
  (void)unused;
  servidorMudarPagina(controle);
}

static int cursorInicial(void);
void vertudo_colecao(const ColFolder *folder) {
  vtCbTomar();
  int i;
  pedRelogio = 0;
  if(!folder||!folder->nSources)return;
  vitTudo = 0; vitTudoTecla = 0;
  vitCancelar();
  memset(tabAnim, 0, sizeof tabAnim);
#ifdef NV_TOUCH_UI
  tabRol = 0.0f;
#endif
  servidorAtivo=0; vtBase[0]=0; vtTipo[0]=0; tabAntesExib=-1; genPend=0;
  tabRol = 0.0f;   // a faixa renasce no logo, sem herdar a rolagem da pasta anterior
  pastaExterna(folder);source=tabCursor=0;tabFocus=folder->nSources>1;aberta=1;pedAbrir=-1;pedReproduzir=-1;
  vtB8LimparEstado();
  pillAnim=0;exibAberta=0;vcTotal=0;abasReiniciar();layEscolha=escolhaGravada(folder);semVitrineAuto=0;
  // COMECAR NA PRIMEIRA FONTE QUE TEM ENDERECO, e nao teimosamente na fonte 0.
  // Numa pasta com varias abas e comum que so parte dos addons esteja instalada
  // aqui; abrir na aba morta faz a pasta inteira parecer vazia.
  for (i = 0; i < folder->nSources; i++)
    if (folder->sources[i].prov[0] || baseDaFonte(&folder->sources[i])[0])
      { source = tabCursor = i; break; }
  snprintf(titulo,sizeof titulo,"%s",folder->title);openSource();
  // O cursor do cabecalho nasce na posicao certa (no Menu suspenso e o botao
  // do catalogo, nao o indice da fonte aberta), senao o OK nasce em "Exibição"
  // quando a primeira fonte com endereco e a quinta ou mais (#205).
  tabCursor = cursorInicial();
  if(lay==VT_LAY_VITRINE || vtB8Ativo())tabFocus=0;   // Vitrine / B8: foco inicial no 1o cartaz
  vtDirAbrir();
}

void vertudo_abrir(const char *base, const char *tipo, const char *catId,
                   const char *tit) {
  vtCbTomar();
  if (base && !strcmp(base, "servidores")) { vertudo_servidores(catId); return; }
  servidorAtivo=0; semFonte=0;
  vitTudo = 0; vitTudoTecla = 0;
  vitCancelar();
  pedRelogio = 0;
  aberta = 1; foco = 0; scrollY = 0.0f; velY = 0.0f; pedAbrir = -1; pedReproduzir = -1;
  vtB8LimparEstado();
#ifdef NV_TOUCH_UI
  toqueLivre = 0;
  toquerol_limpar(&toqueAbas);
#endif
  tabRol = 0.0f; tabAntesExib = -1; genPend = 0;
  memset(tabAnim, 0, sizeof tabAnim);
  snprintf(vtBase, sizeof vtBase, "%s", base ? base : "");
  snprintf(vtTipo, sizeof vtTipo, "%s", tipo ? tipo : "");
  snprintf(titulo, sizeof titulo, "%s", tit ? tit : "");
  collection=pastaCopiaGuardar(col_por_catalogo(base,tipo,catId));
  limparFocoCatalogo();
  source=tabCursor=tabFocus=0;orderN=-1;celLay=-1;pillAnim=0;exibAberta=0;vcTotal=0;abasReiniciar();
  layEscolha=escolhaGravada(collection);semVitrineAuto=1;
  if(layEscolha==VT_LAY_VITRINE)layEscolha=VT_LAY_AUTO;   // "Ver tudo" e uma fileira so
  if(collection) {
    for(int i=0;i<collection->nSources;i++)if(!strcmp(collection->sources[i].catId,catId)&&!strcmp(collection->sources[i].type,tipo)&&!strcmp(baseDaFonte(&collection->sources[i]),vtBase)){source=tabCursor=i;break;}
    snprintf(titulo,sizeof titulo,"%s",collection->title);
  }
  snprintf(catalogId,sizeof catalogId,"%s",catId);
  ranked=strstr(catId,"top100")||strstr(catId,"top250")||strstr(catId,"top10");
  armarOnda();
  // Sem pasta (o "Ver tudo" de uma fileira de catalogo) a tela e a grade de
  // sempre: a escolha de exibicao e coisa de colecao.
  resolverLayout();
  genAtivo = genN = genTemCustom = genPend = 0; genSel = -1;
  if (collection) genCarregar(fonteAtual());
  else genCarregarBase(vtBase, vtTipo, catId, "");
  // O `genre` da fonte casada entra no pedido, como em carregarFonte: sem ele
  // a grade abria o catalogo SEM o filtro da colecao, e vtGenre="" fazia o
  // guardado valer para qualquer fonte do mesmo catalogo — todas as
  // categorias mostravam a mesma lista (#700).
  desc_vertudo_filtro_desde(base, tipo, catId,
      genAtivo ? genPedido() : (collection ? fonteAtual()->genre : ""), 0);
}

void vertudo_servidores(const char *chave) {
  static CatFileira fils[SRV_VISAO_MAX];   // ~190 KB: off the UI stack
  int n = servidores_bibliotecas(fils, SRV_VISAO_MAX), escolhido = 0;
  if (!n) return;
  memset(&servidor, 0, sizeof servidor);
  memset(servidorFontes, 0, sizeof servidorFontes);
  servidor.sources = servidorFontes;
  servidor.nSources = n;
  snprintf(servidor.title, sizeof servidor.title, "%s", i18n("Servidores pessoais"));
  for (int i = 0; i < n; i++) {
    ColSource *s = &servidorFontes[i];
    snprintf(s->base, sizeof s->base, "servidores");
    snprintf(s->catId, sizeof s->catId, "%s", fils[i].chave);
    snprintf(servidorChaves[i], sizeof servidorChaves[i], "%s", fils[i].chave);
    snprintf(s->type, sizeof s->type, "%s", fils[i].tipo);
    snprintf(s->title, sizeof s->title, "%s", fils[i].titulo);
    if (chave && !strcmp(chave, fils[i].chave)) escolhido = i;
  }
  pastaExterna(&servidor); timeline = ranked = 0;
  aberta = 1; pedAbrir = -1; pedReproduzir = -1;
  vtB8LimparEstado();
  memset(tabAnim, 0, sizeof tabAnim);
  snprintf(titulo, sizeof titulo, "%s", servidor.title);
  servidorAtivo = 1;
  servidorFiltro = servidorOrdem = servidorControle = 0;
  servidorGeneroN = servidorGenero = 0;
  memset(servidorControleAnim, 0, sizeof servidorControleAnim);
  source = tabCursor = escolhido;
  snprintf(servidorRaiz, sizeof servidorRaiz, "%s", servidorFontes[escolhido].catId);
  tabFocus = n > 1;
  openSource();
}

int vertudo_aberta(void) { return aberta; }
// Um movimento so ao abrir e ao fechar: o fundo cobre a tela de tras primeiro e o
// conteudo entra por cima dele (na volta, sai antes). Os dois juntos punham os
// textos das duas telas um sobre o outro a meio tom.
static float vtFundoOpac(void) { return fminf(1.0f, anim * 1.5f); }
static float vtConteudoOpac(void) { return anim_clamp((anim - 0.3f) / 0.7f, 0.0f, 1.0f); }
int vertudo_cobre_tela(void) { return vtFundoOpac() >= 1.0f; }
int vertudo_foco(void) { return foco; }
void vertudo_fechar_seco(void) { genPend = 0; vitTudo = 0; vitTudoTecla = 0; vitCancelar(); pastaFechar(); aberta = 0; anim = 0.0f; pedRelogio = 0; pedAbrir = -1; pedReproduzir = -1; vtB8LimparEstado(); }
int vertudo_pediu_abrir(void) { int v = pedAbrir; pedAbrir = -1; return v; }
int vertudo_pediu_reproduzir(void) { int v = pedReproduzir; pedReproduzir = -1; return v; }
int vertudo_tomar_titulo_tmdb(int idx) {
  const CatItem *c;
  int casaId = 0;
  if (!reproduzirPendente.ativo) return 0;
  if (!aberta || !nv_perfil_sessao_atual(reproduzirPendente.sessao) ||
      reproduzirPendente.geracao != reproduzirGeracao) {
    vtLimparReproduzirPendente();
    return 0;
  }
  if (idx < 0) return 0;
  c = cat_item(idx);
  if (!c) return 0;
  if (reproduzirPendente.tipo[0] && c->tipo[0] &&
      strcmp(c->tipo, reproduzirPendente.tipo) != 0)
    return 0;
  if (c->tmdb == reproduzirPendente.tmdbId)
    casaId = 1;
  else if (!strncmp(c->imdb, "tmdb:", 5) && atol(c->imdb + 5) == reproduzirPendente.tmdbId)
    casaId = 1;
  if (!casaId) return 0;
  vtLimparReproduzirPendente();
  pedReproduzir = idx;
  return 1;
}
// ESQUERDA na coluna 0 da grade (ou na primeira aba da colecao): a barra
// lateral abre POR CIMA da lista (dono, 03/10). Antes a coluna 0 voltava para
// o ultimo da linha de cima. app.c le no mesmo evento.
static int pedMenu;
int vertudo_pediu_menu(void) { int v = pedMenu; pedMenu = 0; return v; }
int vertudo_pediu_relogio(void) { int v = pedRelogio; pedRelogio = 0; return v; }

static int nItens(void) {
  if (servidorAtivo) return servidorN > 0 ? servidorN : 0;
  if (semFonte) return 0;   // nada foi pedido: a lista guardada e a da colecao anterior
  int n = desc_vertudo_n();
  if (!vitTudo || !vitTudoFiltro) return n;
  unsigned rev = desc_vertudo_revisao();
  if (n == vitTudoBruto && rev == vitTudoRev) return vitTudoN;
  vitTudoN = 0; vitTudoBruto = n; vitTudoRev = rev;
  if (n > VT_UI_MAX) n = VT_UI_MAX;
  for (int i = 0; i < n; i++) {
    CatItem it;
    if (!desc_vertudo_item(i, &it)) continue;
    int grupo = vitTudoFiltro == 1 ? !strcmp(it.tipo, "series") : nv_ano_meta(it.meta) / 10 * 10;
    if (grupo == vitTudoGrupo) vitTudoIdx[vitTudoN++] = (short)i;
  }
  return vitTudoN;
}
// Uma pagina sem membros ainda nao e uma fileira vazia. Continua pelo cursor
// normal, mas nao repete automaticamente se o leitor deixar de crescer.
static void vitTudoAvancar(int n) {
  int bruto = desc_vertudo_n_bruto();
  if (vitTudo && vitTudoFiltro && bruto <= VT_UI_MAX && bruto != vitTudoMaisBruto &&
      vertudo_quer_mais(0, n, foco, VT_UI_MAX, desc_vertudo_carregando(),
                        desc_vertudo_fim(), desc_vertudo_erro())) {
    vitTudoMaisBruto = bruto;
    desc_vertudo_mais();
  }
}

// O preenchimento automatico de vistos e limitado. Se nenhuma dessas paginas
// trouxe um cartaz visivel, so a pessoa pode pedir o proximo bloco de paginas.
static int vitTemMaisVistos(void);
static void vitFocarMais(void);
static int temMaisVistos(void) {
  if (lay == VT_LAY_VITRINE) return vitTemMaisVistos();
  return ajustes_ocultar_filmes_vistos() &&
         !semFonte && (lay == VT_LAY_VITRINE ? vitTemMaisVistos() : !nItens()) && desc_vertudo_n_bruto() > 0 &&
         !desc_vertudo_fim() && !desc_vertudo_erro() && !desc_vertudo_carregando();
}
static void ponteiroMaisVistos(int a, int b) {
  (void)b;
  if (temMaisVistos()) {
    tabFocus = 0;
    if (lay == VT_LAY_VITRINE) vitFocarLinha(a);
  }
}
static void carregarMaisVistos(int a, int b) {
  (void)b;
  if (!aberta || !temMaisVistos()) return;
  tabFocus = 0;
  if (lay == VT_LAY_VITRINE) { vitFocarLinha(a); vitPedirMais(); }
  else desc_vertudo_mais();
}

// O OK NUM CARTAO: abre a pagina do titulo (o toque curto) ou, SEGURANDO, o menu
// do cartaz (ctxlista.h). O item da grade NAO esta no catalogo global — ele veio
// de uma pagina que so esta tela leu. Entra por cat_acrescentar para que a tela
// de titulo possa abri-lo por indice, que e como todo o app trabalha.
static CtxHold hold;

static void abrirItem(const CatItem *src);
static void reproduzirItem(const CatItem *src);
static void alternarSalvoFocado(void);
static void abrirFocado(void) {
  CatItem it;
  if (viewItem(foco, &it)) abrirItem(&it);
}
static void reproduzirFocado(void) {
  CatItem it;
  if (viewItem(foco, &it)) reproduzirItem(&it);
}

// Retangulo e arte do cartao em foco, na tela virtual: o menu nasce ao lado e
// o cartaz volta por cima do veu, como na home. Le a tabela de celulas, a mesma
// do desenho, entao vale para toda exibicao.
static const char *artePoster(const CatItem *it);
static GfxRect celulaRect(int i, const CatItem *it, const char **arte) {
  float x0 = vtB8Ativo() ? vtB8X0() : vtInicio();
  float topo = vtB8Ativo() ? vtB8GradeY() : VT_TOPO;
  float cx = x0 + celX[i], cy = topo + celY[i] - scrollY;
  if (vtDirAtivo()) {
    *arte = artePoster(it);
    return (GfxRect){ vtDirX() + celX[i] - dirRol, VT_DIR_TOPO * vtB8Esc() + celY[i] - scrollY, celW[i], celH[i] };
  }
  if (lay == VT_LAY_LINHA) {
    *arte = posterprov_card_formato(it->origem, it->imdb, it->tmdb, it->tipo,
                                   it->backdrop[0] ? it->backdrop : it->poster, 1);
    return vtTimelineArte(vtTimelineCard(cy));
  }
  { const char *pp = posterprov_card_addon(it->origem, it->imdb, it->tmdb, it->tipo, it->poster);
    *arte = pp[0] ? pp : it->backdrop; }
  if (lay == VT_LAY_FLUXO) return fluxoRect(i, x0, NULL);
  return (GfxRect){ cx, cy, celW[i], celH[i] };
}

// 1 se o menu abriu. Titulo fora do catalogo e sem como entrar nele (id TMDB
// que nenhum item conhece) devolve 0 — o KEYUP vira toque, como sempre foi.
static int menuNoFocado(void) {
  CatItem it;
  GfxRect r;
  const char *arte = "";
  int idx;
  if (!viewItem(foco, &it)) return 0;
  if (!strncmp(it.imdb, "tmdb:", 5)) idx = ctxlista_indice(it.imdb, it.tmdb);
  else {
    idx = it.imdb[0] ? cat_indice_por_imdb(it.imdb) : -1;
    if (idx < 0 && it.imdb[0]) idx = cat_acrescentar(&it);
  }
  r = celulaRect(foco, &it, &arte);
  return ctxlista_abrir(idx, r, arte);
}

static int celulaAceitaMenu(void) {
  CatItem it;
  if (tabFocus || panAcaoFoco || (vtCb && vtCbMais)) return 0;
  if (lay == VT_LAY_VITRINE) return 0;   // a Vitrine trata o OK sozinha (vitEvento)
  if (nItens() < 1) return 0;
  return viewItem(foco, &it);
}
static int vistoItem(const CatItem *it) { return cat_visto(it) || desc_filme_visto(it); }
static void contarVistos(int n) {
  static VcEntrada ent[VT_UI_MAX];
  static char ids[VT_UI_MAX][64], tipos[VT_UI_MAX][8];
  int ne = 0;
  sagaVistos = 0;
  dirSeguinte = -1;   // o "A seguir" do diretor anda junto com as marcas de visto
  for (int i = 0; i < n && i < VT_UI_MAX; i++) {
    CatItem it;
    int ok = viewItem(i, &it);
    celVisto[i] = ok && vistoItem(&it);
    sagaVistos += celVisto[i];
    if (!ok) continue;
    if (dirSeguinte < 0 && !celVisto[i]) dirSeguinte = i;
    snprintf(ids[ne], sizeof ids[ne], "%s", it.imdb);
    snprintf(tipos[ne], sizeof tipos[ne], "%s", it.tipo);
    ent[ne] = (VcEntrada){ ids[ne], it.tmdb, tipos[ne], celVisto[i] };
    ne++;
  }
  vcTotal = vistocont_contar(ent, ne, &vcVistos);
}
// A lista de pessoas (Directors) mostra o contador e as marcas da timeline.
static int listaDePessoa(void) { return collection && !strcasecmp(collection->group, "Directors"); }

// --- A TABELA DE CELULAS ------------------------------------------------------
static void cel(int i, float x, float y, float w, float h, int lin, int col) {
  celX[i] = x; celY[i] = y; celW[i] = w; celH[i] = h;
  celLin[i] = (short)lin; celCol[i] = (short)col;
  if (y + h > celFim) celFim = y + h;
}
// A ordem cronologica (Linha do tempo, Saga, Decadas). Insercao estavel: dois
// titulos do mesmo ano ficam na ordem que o catalogo deu.
static void ordenar(int n) {
  static int years[VT_UI_MAX];
  int old = orderN > 0 && foco < orderN ? order[foco] : (orderN < 0 ? -1 : foco);
  // Keep the displayed prefix intact until the catalog reaches its end.
  if (lay == VT_LAY_FLUXO && !desc_vertudo_fim() && !desc_vertudo_erro()) {
    if (orderN > 0) {
      for (int i = orderN; i < n; i++) order[i] = i;
      orderN = n;
      fluxoPendente = 1;
      return;
    }
    fluxoPendente = 1;
  } else if (lay == VT_LAY_FLUXO) fluxoPendente = 0;
  for (int i = 0; i < n; i++) { CatItem it; order[i] = i;
    years[i] = itemDaLista(i, &it) ? yearOf(&it) : 9999; }
  for (int i = 1; i < n; i++) { int v = order[i], j = i;
    while (j > 0 && years[order[j - 1]] > years[v]) { order[j] = order[j - 1]; j--; }
    order[j] = v; }
  orderN = n;
  if (old >= 0) for (int i = 0; i < n; i++) if (order[i] == old) { foco = i; break; }
}
static int decadaDe(int i) {
  CatItem it;
  int y = viewItem(i, &it) ? yearOf(&it) : 9999;
  return y == 9999 ? 0 : y / 10 * 10;
}
// MONTA a tabela da exibicao atual. Barato (uma passada pelos itens), e so
// roda quando o numero de itens ou a exibicao mudam — nunca por quadro.
static void montar(int n) {
  int i;
  if (n > VT_UI_MAX) n = VT_UI_MAX;
  celFim = 0.0f; decN = 0;
  if (ordenaPorAno() && n != orderN) ordenar(n);
  if (vtDirAtivo()) {
    // Linha do tempo: uma fileira. Grade: quantas colunas couberem na largura.
    const float e = vtB8Esc();
    int cols = lay == VT_LAY_LINHA ? n : (int)((NV_TELA_W - vtDirX() - 60.0f * e + (VT_DIR_PASSO_X - VT_DIR_CARD_W) * e) / (VT_DIR_PASSO_X * e));
    if (cols < 1) cols = 1;
    for (i = 0; i < n; i++)
      cel(i, (i % cols) * VT_DIR_PASSO_X * e, (i / cols) * VT_DIR_PASSO_Y * e, VT_DIR_CARD_W * e, VT_DIR_CARD_H * e, i / cols, i % cols);
  } else switch (lay) {
    case VT_LAY_FLUXO:
      // Uma linha so: esquerda/direita andam no tempo, cima vai as abas.
      fluxoPos = -1.0f;
      for (i = 0; i < n; i++) cel(i, i * (VT_FLX_W + VT_GAP_X), 0, VT_FLX_W, VT_FLX_H, 0, i);
      break;
    case VT_LAY_LINHA: {
      GfxRect card = vtTimelineCard(0);
      tlProg = -1.0f;
      for (i = 0; i < n; i++) cel(i, card.x - vtInicio(), i * (VT_LINHA_H + VT_TL_GAP), card.w, VT_LINHA_H, i, 0);
      break; }
    case VT_LAY_RANKING: {
      // Quatro por linha: o numeral mora no vao a ESQUERDA do cartaz, como o
      // Top 10 da Dinamica, e o cartaz cobre a ponta direita dele.
      const float faixa = 100.0f, w = 218.0f / gfx_escala_txt(), h = w * 1.5f;
      int cols = 4;
      float passo = VT_CW / 4.0f + 4.0f;
      if (vtTelefone()) {
        float livre = vtFim() - vtInicio();
        cols = (int)((livre + VT_GAP_X) / (faixa + w + VT_GAP_X));
        if (cols < 1) cols = 1;
        if (cols > 4) cols = 4;
        passo = (livre + VT_GAP_X) / cols;
      }
      for (i = 0; i < n; i++)
        cel(i, (i % cols) * passo + faixa, (i / cols) * (h + VT_GAP_Y), w, h, i / cols, i % cols);
      break; }
    case VT_LAY_SAGA: {
      // Tres capitulos deitados por linha, com a trilha de progresso por cima.
      float w = 424.0f / gfx_escala_txt(), h = 238.0f / gfx_escala_txt();
      int cols = 3;
      if (vtTelefone()) {
        float livre = vtFim() - vtInicio();
        w = fminf(w, livre); h = w * 238.0f / 424.0f;
        cols = (int)((livre + VT_GAP_X) / (w + VT_GAP_X));
        if (cols < 1) cols = 1;
        if (cols > 3) cols = 3;
      }
      float passoY = VT_SAGA_TRILHA + h + 108.0f;
      for (i = 0; i < n; i++)
        cel(i, (i % cols) * (w + VT_GAP_X), VT_SAGA_TRILHA + (i / cols) * passoY, w, h, i / cols, i % cols);
      break; }
    case VT_LAY_DECADAS: {
      // Uma secao por decada: o cabecalho e depois seis cartazes por linha.
      int cols = 6;
      float w = (VT_CW - 5.0f * VT_GAP_X) / 6.0f;
      if (vtTelefone()) {
        cols = VT_COLS < 6 ? VT_COLS : 6;
        w = (vtFim() - vtInicio() - (cols - 1) * VT_GAP_X) / cols;
      }
      float h = w * 1.5f, passoY = h + 56.0f;
      float y = 0.0f;
      int lin = -1, col = 0, dec = -1;
      for (i = 0; i < n; i++) {
        int d = decadaDe(i);
        if (i == 0 || d != dec) {
          if (i) y += passoY;              // fecha a ultima linha da secao anterior
          dec = d; col = 0; lin++;
          if (decN < VT_DEC_MAX) { decAno[decN] = d; decQtd[decN] = 0; decY[decN] = y; decN++; }
          y += VT_DEC_H;
        } else if (col == cols) { col = 0; lin++; y += passoY; }
        if (decN) decQtd[decN - 1]++;
        cel(i, col * (w + VT_GAP_X), y, w, h, lin, col);
        col++;
      }
      break; }
    case VT_LAY_MURAL: {
      // Blocos de cinco: um grande (2x2) e quatro pequenos, o grande trocando
      // de lado a cada bloco. Linha de cima: o grande e os dois pequenos do
      // alto; linha de baixo: os outros dois.
      // Solve the five-tile block from available width: big = two rows + gap.
      float g = VT_GAP_X,
            sh = (vtFim() - vtInicio() - (2.0f + 16.0f / 9.0f) * g) / (64.0f / 9.0f),
            sw = sh * 16.0f / 9.0f,
            bh = 2.0f * sh + g, bw = bh * 16.0f / 9.0f, folga = 28.0f;
      for (i = 0; i < n; i++) {
        int b = i / 5, k = i % 5;
        float y = b * (bh + g + folga);
        if (!(b & 1)) {
          if (k == 0) cel(i, 0, y, bw, bh, 2 * b, 0);
          else { int q = k - 1; cel(i, bw + g + (q & 1) * (sw + g), y + (q >> 1) * (sh + g), sw, sh,
                                   2 * b + (q >> 1), 1 + (q & 1)); }
        } else {
          if (k == 2) cel(i, 2 * (sw + g), y, bw, bh, 2 * b, 2);
          else { int q = k < 2 ? k : k - 1;
                 cel(i, (q & 1) * (sw + g), y + (q >> 1) * (sh + g), sw, sh, 2 * b + (q >> 1), q & 1); }
        }
      }
      break; }
    default: {  // GRADE: B8 (5 colunas 206x309, passo 232x396) ou grade classica/telefone.
      CatItem first;
      int channel = n > 0 && viewItem(0, &first) &&
        (!strcmp(first.tipo, "tv") || !strcmp(first.tipo, "channel") ||
         !strcmp(first.tipo, "channels") || !strcmp(first.tipo, "live") || !strcmp(first.tipo, "iptv"));
      if (vtB8Ativo()) {
        int cols = vtB8Cols();
        float w = vtB8CardW();
        float h = channel ? w * 9.0f / 16.0f : vtB8CardH();
        float px = vtB8PassoX();
        float py = channel ? h + (VT_B8_PASSO_Y - VT_B8_CARD_H) / gfx_escala_txt() : vtB8PassoY();
        if (vtCb && !channel) {
          // A altura de cada fileira sai do nome mais alto dela (medido aqui,
          // uma vez por montagem).
          float y = 0.0f, e = vtB8Esc();
          for (int ini = 0; ini < n; ini += cols) {
            int duas = 0;
            for (i = ini; i < n && i < ini + cols; i++) {
              CatItem it;
              cel(i, (i - ini) * px, y, w, h, ini / cols, i - ini);
              if (!duas && viewItem(i, &it) && (float)txt_largura(TXT_CB_22B, it.titulo) > w) duas = 1;
            }
            y += py + (duas ? VT_CB_NOME_LD * e : 0.0f);
          }
          break;
        }
        for (i = 0; i < n; i++)
          cel(i, (i % cols) * px, (i / cols) * py, w, h, i / cols, i % cols);
      } else {
        int cols = VT_COLS;
        float h = channel ? VT_CARD_W * 9.0f / 16.0f : VT_CARD_H;
        for (i = 0; i < n; i++)
          cel(i, (i % cols) * (VT_CARD_W + VT_GAP_X), (i / cols) * (h + VT_GRADE_GAP_Y),
              VT_CARD_W, h, i / cols, i % cols);
      }
      break; }
  }
  celN = n; celLay = lay; celB8 = vtB8Ativo();
  celTelefone = vtTelefone(); celAreaW = vtFim() - vtInicio(); celTelaH = NV_TELA_H;
  if (foco >= n) foco = n ? n - 1 : 0;
  if (lay == VT_LAY_SAGA || listaDePessoa()) { contarVistos(n); vistosEm = SDL_GetTicks(); }
}
static int precisaMontar(int n);
static int atualizarGrade(void) {
  unsigned revisao = desc_vertudo_revisao();
  int n = nItens(), mudou = gradeRevisaoValida && gradeRevisao != revisao;
  if (n > VT_UI_MAX) n = VT_UI_MAX;
  if (mudou) {
    int acrescentou = lay == VT_LAY_FLUXO && orderN > 0 &&
                      n >= orderN && fluxoChavesN == orderN;
    for (int i = 0; acrescentou && i < fluxoChavesN; i++) {
      CatItem it;
      if (!itemDaLista(i, &it) || !mesmaChave(&fluxoChaves[i], &it)) acrescentou = 0;
    }
    if (!acrescentou) orderN = -1;
    celLay = -1;
    ctxhold_cancelar(&hold);
  }
  if (lay == VT_LAY_FLUXO && fluxoPendente &&
      (desc_vertudo_fim() || desc_vertudo_erro())) {
    ordenar(n); celLay = -1;
  }
  if (precisaMontar(n)) { montar(n); focoLembrado = -1; }
  if (mudou && (focoChave.id[0] || focoChave.tmdb > 0)) {
    for (int i = 0; i < n; i++) {
      CatItem it;
      if (viewItem(i, &it) && mesmaChave(&focoChave, &it)) { foco = i; break; }
    }
  }
  if (lay == VT_LAY_FLUXO && (!gradeRevisaoValida || mudou)) {
    for (int i = 0; i < n; i++) {
      CatItem it;
      guardarChave(&fluxoChaves[i], itemDaLista(i, &it) ? &it : NULL);
    }
    fluxoChavesN = n;
  }
  gradeRevisao = revisao; gradeRevisaoValida = 1;
  lembrarFoco();
  return n;
}
// O vizinho na linha `lin` (acima ou abaixo) com o centro mais perto do
// centro do item em foco. As linhas sao contiguas em indice em toda exibicao.
static int precisaMontar(int n) {
  return celLay != lay || celN != n || celB8 != vtB8Ativo() || celTelefone != vtTelefone() ||
    ((vtTelefone() || vtB8Ativo() || lay == VT_LAY_MURAL || lay == VT_LAY_FLUXO || lay == VT_LAY_LINHA || vtDirAtivo()) &&
     (celAreaW != vtFim() - vtInicio() || celTelaH != NV_TELA_H));
}
static int vizinhoNaLinha(int n, int lin) {
  float cx = celX[foco] + celW[foco] * 0.5f, melhor = 1e9f;
  int achou = -1;
  for (int i = 0; i < n; i++) {
    float d;
    if (celLin[i] != lin) { if (celLin[i] > lin) break; continue; }
    d = fabsf(celX[i] + celW[i] * 0.5f - cx);
    if (d < melhor) { melhor = d; achou = i; }
  }
  return achou;
}
// O botao "Exibição" mora na faixa das abas: cursor = nAbas.
static int nAbas(void) {
  int total = abaFontesGrade();
  return collection && collection->nSources > 1 && lay != VT_LAY_VITRINE && source < total ? total : 0;
}

// --- ESTILO DAS ABAS (#205, Ajustes > Home > "Estilo das abas") -----------------
//
// Pedido do dono: "outras opcoes tb, mais elegantes, tanto um dropdown (Movies
// ou TV Shows e ai as opcoes), a barra centralizada no topo, ou paginas com
// efeito carrossel". Cada estilo e so desenho + o que o D-pad faz no cabecalho;
// o modelo e o de sempre (tabFocus, tabCursor, source), entao a grade, o painel
// e o resto da pagina nao sabem qual estilo esta ligado.
//   Chips   cursor = a aba; uma fileira de pilulas (o de sempre).
//   Menu    cursor = [Filmes] [Séries] [catalogo v]; OK no catalogo abre a lista.
//   Barra   cursor = a aba; pilula de vidro no centro do alto, o realce desliza.
//   Paginas cursor = a pagina; Esquerda/Direita trocam de pagina na hora.
// Em todos o cursor == cabN() e o botao "Exibição".
enum { VT_AB_CHIPS, VT_AB_MENU, VT_AB_BARRA, VT_AB_PAGINAS, VT_AB_TOPO };
static int estiloAbas(void) {
  int e = ajustes_abas_estilo();
  return nAbas() && e > VT_AB_CHIPS && e <= VT_AB_TOPO ? e : VT_AB_CHIPS;
}
static int abaSerie(int i) { return !strcmp(collection->sources[i].type, "series"); }
// So ha primeiro nivel (Filmes/Séries) quando a colecao tem os dois tipos.
static int doisTipos(void) {
  int f = 0, s = 0, total = abaFontesGrade();
  for (int i = 0; i < total; i++) { if (abaSerie(i)) s = 1; else f = 1; }
  return f && s;
}
// Os catalogos visiveis de um tipo (serie 0/1), em ordem; devolve quantos.
static int abasDoTipo(int serie, int *idx) {
  int n = 0, total = abaFontesGrade();
  for (int i = 0; i < total; i++)
    if (abaSerie(i) == serie) idx[n++] = i;
  return n;
}
// Quantas posicoes de cursor ha antes do botao "Exibição".
static int cabN(void) {
  if (estiloAbas() == VT_AB_MENU) return doisTipos() ? 3 : 1;
  return nAbas();
}
static int genTem(void) {
  return !vtCb && !servidorAtivo && lay != VT_LAY_VITRINE && genAtivo &&
         (genN > 1 || (genN == 1 && !genObrigatorio) || genTemCustom);
}
static int genEhTodos(const char *g) {
  return !g || !g[0] || !strcasecmp(g, "None") || !strcasecmp(g, "All");
}
static const char *genRotulo(void) {
  if (genSel == -2 && collection) {
    const char *g = fonteAtual()->genre;
    return genEhTodos(g) ? i18n("Todos") : desc_genero_pt(g);
  }
  if (genSel < 0 || genSel >= genN) return i18n("Todos");
  if (genEhTodos(genOps[genSel])) return i18n("Todos");
  { const char *pt = desc_genero_pt(genOps[genSel]); return pt && pt[0] ? pt : genOps[genSel]; }
}
static void genCarregarBase(const char *base, const char *tipo, const char *catId, const char *fonteGenre) {
  genN = genAtivo = genTemCustom = genPend = 0; genSel = -1;
  if (!base || !base[0] || !tipo || !catId) return;
  genN = desc_genero_opcoes(base, tipo, catId, genOps, GEN_MAX);
  if (!genN) return;
  genObrigatorio = desc_genero_obrigatorio(base, tipo, catId);
  if (!genObrigatorio) {
    int out = 0;
    for (int i = 0; i < genN; i++) {
      if (genEhTodos(genOps[i])) continue;
      if (out != i) memcpy(genOps[out], genOps[i], sizeof genOps[out]);
      out++;
    }
    genN = out;
    if (!genN) return;
  }
  genAtivo = 1;
  if (genObrigatorio) genSel = 0;
  if (fonteGenre && fonteGenre[0] && (genObrigatorio || !genEhTodos(fonteGenre))) {
    genSel = -2;
    genTemCustom = 1;
    for (int i = 0; i < genN; i++)
      if (!strcmp(genOps[i], fonteGenre)) { genSel = i; genTemCustom = 0; return; }
  }
}
static void genCarregar(const ColSource *s) {
  if (!s || s->prov[0]) { genN = genAtivo = genTemCustom = genPend = 0; genSel = -1; return; }
  genCarregarBase(vitTudo ? vitTudoBase : baseDaFonte(s), s->type, s->catId, s->genre);
}
static const char *genPedido(void) {
  if (genSel == -2 && collection) return fonteAtual()->genre;
  return genSel >= 0 && genSel < genN ? genOps[genSel] : "";
}
static int genProximoSel(int cur, int dir) {
  int lo = genTemCustom ? -2 : (genObrigatorio ? 0 : -1);
  int hi = genN - 1;
  if (hi < lo) return lo;
  if (dir >= 0) {
    int next = cur + 1;
    if (next > hi) return lo;
    if (next == -1 && genObrigatorio) next = 0;
    return next;
  }
  { int prev = cur - 1;
    if (prev == -1 && genObrigatorio) prev = genTemCustom ? -2 : hi;
    if (prev < lo) return hi;
    return prev; }
}
static void genAplicar(int sel) {
  genPend = 0;
  if (!genAtivo) return;
  if (sel >= genN || sel < (genTemCustom ? -2 : -1)) return;
  genSel = sel < 0 && genObrigatorio && !(sel == -2 && genTemCustom) ? 0 : sel;
  foco = 0; scrollY = velY = 0; orderN = -1; celLay = -1; armarOnda();
  panAcaoFoco = 0; panAcao = 0;
  vtPainelInvalidarPedido();
  limparFocoCatalogo();
  carregarFonte();
}
static void ponteiroGenero(int a, int b) {
  (void)a; (void)b;
  if (genTem()) { tabFocus = 3; panAcaoFoco = 0; }
}
static void ponteiroGeneroClick(int a, int b) {
  (void)a; (void)b;
  if (!genTem()) return;
  tabFocus = 3; panAcaoFoco = 0;
  genAplicar(genPend ? genSel : genProximoSel(genSel, 1));
}
static float vtAbasY(void) {
  if (grupo("Streaming") && legendaOculta() && !vtTelefone()) return 188.0f;
  return 253.0f;
}
static float vtGeneroY(void) {
  if (nAbas() > 0) return vtAbasY() + 52.0f + 22.0f;
  if (collection) return legendaOculta() && !vtTelefone() ? 188.0f : 252.0f;
  return 248.0f;
}
static float vtTopo(void) {
  if (servidorAtivo) return 402.0f;
  if (genTem()) return vtGeneroY() + 52.0f + 22.0f;
  if (collection) return nAbas() > 0 ? vtAbasY() + 52.0f + 27.0f
                                     : (legendaOculta() && !vtTelefone() ? 196.0f : 264.0f);
  return 244.0f;
}
static int cursorInicial(void) {
  if (estiloAbas() == VT_AB_MENU) return cabN() - 1;   // o botao do catalogo
  return nAbas() ? source : 0;
}
static void abasReiniciar(void) {
  ddAberto = ddCursor = 0; ddAnim = ddAnimV = pgSlide = pgSlideV = 0.0f;
}
static void alternarEstiloAbas(void) {
  ajustes_definir_abas_estilo((ajustes_abas_estilo() + 1) % (VT_AB_TOPO + 1));
  abasReiniciar(); tabRol = 0;
  tabFocus = 1; tabCursor = cabN() + 1;
}
#define VT_DD_RH 48.0f   // linha do menu suspenso
// JANELA DO MENU SUSPENSO (#205): com 16 catalogos a lista parava alem do pe
// da tela e o foco sumia ao descer. A altura fica no espaco util e a janela
// segue o cursor; devolve em *vis quantas linhas cabem.
static int ddJanela(int n, int cursor, float py, int *vis) {
  int v = (int)((NV_TELA_H - py - 24.0f - 12.0f) / VT_DD_RH), base;
  if (v < 1) v = 1;
  if (v > n) v = n;
  *vis = v;
  base = v < n ? cursor - v + 1 : 0;
  if (base < 0) base = 0;
  if (base > n - v) base = n - v;
  return base;
}
// Paginas: trocar de pagina e abrir a fonte; o deslize e so da pagina nova.
static void irPagina(int novo) {
  pgSlide = anim_politica_reduzida ? 0.0f : (novo > source ? 1.0f : -1.0f);
  pgSlideV = 0.0f;
  pgAnt = source; source = novo; openSource();
}
// Menu suspenso: OK num botao de tipo escolhe o primeiro catalogo dele (se o
// tipo ja e o da fonte aberta, mantem) e abre a lista; OK no catalogo abre.
static void menuOk(void) {
  int cat = cabN() - 1, idx[COL_SOURCE_MAX], n;
  if (tabCursor < cat) {
    n = abasDoTipo(tabCursor, idx);
    if (!n) return;
    if (abaSerie(source) != tabCursor) { source = idx[0]; openSource(); }
    tabCursor = cat;
  }
  n = abasDoTipo(abaSerie(source), idx);
  if (n < 2) { tabFocus = 0; if (desc_vertudo_erro()) desc_vertudo_mais(); return; }
  ddAberto = 1; ddCursor = 0;
  for (int i = 0; i < n; i++) if (idx[i] == source) ddCursor = i;
}
static void ddEvento(SDL_Keycode k) {
  int idx[COL_SOURCE_MAX], n = abasDoTipo(abaSerie(source), idx);
  if (k == SDLK_UP) { if (ddCursor > 0) ddCursor--; else anim_borda_bater(&vtBordaY, -1.0f); }
  else if (k == SDLK_DOWN) { if (ddCursor < n - 1) ddCursor++; else anim_borda_bater(&vtBordaY, 1.0f); }
  else if (k == SDLK_LEFT || k == SDLK_RIGHT) ddAberto = 0;
  else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
    ddAberto = 0;
    if (ddCursor < n && (idx[ddCursor] != source || desc_vertudo_erro())) { source = idx[ddCursor]; openSource(); }
    tabFocus = 0;
  }
}

// --- VITRINE ------------------------------------------------------------------
//
// Pedido de um usuario (Reddit): "can the collection view be like a home screen
// with a hero poster? Tabs are not the best view". A Vitrine e a Home em
// miniatura: o destaque do titulo em foco no alto (a mesma arte, logo, meta e
// sinopse do destaque da Home) e, abaixo, UMA FILEIRA POR ABA da colecao, com
// os cartazes das fileiras da Home. Sem abas, as fileiras saem do proprio
// catalogo: por tipo (filmes e series misturados) ou por decada.
//
// DADOS. Ate tres fontes leem suas primeiras paginas em paralelo; cada uma
// publica na propria fileira assim que responde. A grade conserva seu leitor
// e sua paginacao separados. O que sobra e uma copia de ate
// VIT_LIN_MAX x VIT_ITENS CatItems. Collection row metadata has no fixed
// cap; scrolling reloads rows outside this bounded item cache.
//
// CUSTO NA TV: o mesmo da Home com o foco nas fileiras. UMA arte de tela cheia
// (a do destaque, na camada GFX_HERO_CHEIO) e os cartazes; nenhuma passada de
// blur. Durante os 250 ms da troca de destaque a arte anterior fica por baixo
// (duas camadas, so ali, como a Home faz).
#define VIT_LIN_MAX 12
#define VIT_ITENS   20   // teto por fileira (o espaco que o buffer reserva)
#define VIT_ITENS_FRACA 12   // TV com pouca RAM ou GPU fraca: buffer ~40% menor
// Itens por fileira EM VIGOR, fixado quando o buffer nasce (vitIniciar).
static int vitCap = VIT_ITENS;
enum { VIT_PEND = 0, VIT_CARREGANDO, VIT_PRONTA, VIT_VAZIA };
typedef struct { char nome[96]; int n, brutoN, extraN, estado, semFonte, mais, pagina, grupo, porTipo; } VitLin;
static VitLin *vitLin;
static int vitLinCap;
static CatItem *vitBuf;
// Preserva a primeira fileira original. Se ela tem filmes vistos, guarda ate
// outra fileira de candidatos ja recebidos para preencher as vagas visiveis.
// A reserva extra so e alocada onde ha vagas; jamais dispara um pedido novo.
static CatItem **vitExtra;
static short (*vitVis)[VIT_ITENS];
static unsigned vitRevisao;
static int vitOcultar = -1, vitProjetoSujo;
static VtChave vitFocoChave;
static int vitN, vitMulti, vitCarga, vitFR, vitFC, vitMexeu, vitUnicoN = -1;
static int *vitColLemb;
static Uint32 vitNomeEm, vitReleEm;
static float vitScroll, vitScrollV, *vitSx, *vitSv;
// O destaque: o que esta na tela, o que saiu, e o que o foco pede.
static int vitHeroAtual = -1, vitHeroAnt = -1, vitHeroDes = -1;
static Uint32 vitHeroDesde;
static float vitHeroEntra = 1.0f;

// Cada fileira tem seu pedido; o catalogo unico de Ver tudo continua separado.
// A tela e o fio possuem uma referencia cada. Fechar/trocar nao espera rede,
// e os pedidos abandonados continuam contando no teto global de tres pedidos.
#define VIT_PEDIDOS_MAX 3
typedef struct {
  int refs, pronto, atual, limite;
  unsigned geracao;
  NvPerfilSessao sessao;
  ColSource fonte;
  char base[NV_ADDON_URL_MAX];
  DescColecaoResultado resultado;
  CatItem itens[];
} VitPedido;
static VitPedido **vitPedidos;
static ColSource *vitFontes;
static char (*vitBases)[NV_ADDON_URL_MAX], vitColecaoChave[160];
static unsigned vitGeracao, vitColecoesRev;
static Uint32 *vitRetentarEm;
static unsigned char *vitDesligada;
static NvPerfilSessao vitSessao;
static pthread_mutex_t vitPedidosTrava = PTHREAD_MUTEX_INITIALIZER;
static int vitEmVoo;
// A continuacao explicita conserva o leitor de paginas existente. Sua vaga
// so volta quando aquele fio termina, mesmo se a tela ja foi fechada.
static int vitManualFonte = -1, vitManualVivo;
static unsigned char *vitManualPendente;
static unsigned vitManualGeracao;
static NvPerfilSessao vitManualSessao;
static ColSource vitManualCopia;
static char vitManualBase[NV_ADDON_URL_MAX];
static Uint32 vitManualDesde;

static void vitManualLiberarSlot(void) {
  if (vitManualVivo && !desc_vertudo_carregando()) {
    pthread_mutex_lock(&vitPedidosTrava); vitEmVoo--; pthread_mutex_unlock(&vitPedidosTrava);
    vitManualVivo = 0;
  }
}

static void vitPedidoSoltar(VitPedido *p) {
  if (p && __atomic_sub_fetch(&p->refs, 1, __ATOMIC_ACQ_REL) == 0) free(p);
}
static void vitCancelar(void) {
  vitGeracao++;
  vitManualFonte = -1;
  if (vitLinCap) memset(vitManualPendente, 0, (size_t)vitLinCap * sizeof *vitManualPendente);
  vitManualLiberarSlot();
  for (int r = 0; r < vitLinCap; r++) {
    VitPedido *p = vitPedidos[r]; vitPedidos[r] = NULL;
    vitPedidoSoltar(p);
  }
}
static void *vitPedidoLer(void *u) {
  VitPedido *p = u;
  p->atual = desc_colecao_inicial(&p->fonte, p->base, p->sessao,
                                 p->itens, p->limite, &p->resultado);
  __atomic_store_n(&p->pronto, 1, __ATOMIC_RELEASE);
  pthread_mutex_lock(&vitPedidosTrava);
  vitEmVoo--;
  pthread_mutex_unlock(&vitPedidosTrava);
  vitPedidoSoltar(p);
  return NULL;
}
static int vitPedidoLargar(int r) {
  pthread_t fio;
  VitPedido *p;
  pthread_mutex_lock(&vitPedidosTrava);
  if (vitEmVoo >= VIT_PEDIDOS_MAX) { pthread_mutex_unlock(&vitPedidosTrava); return 0; }
  vitEmVoo++;
  pthread_mutex_unlock(&vitPedidosTrava);
  p = calloc(1, sizeof *p + sizeof(CatItem) * (size_t)(2 * vitCap));
  if (p) {
    p->refs = 2; p->limite = vitCap; p->geracao = vitGeracao;
    p->sessao = vitSessao; p->fonte = vitFontes[r];
    snprintf(p->base, sizeof p->base, "%s", vitBases[r]);
    if (pthread_create(&fio, NULL, vitPedidoLer, p) == 0) {
      vitPedidos[r] = p; vitLin[r].estado = VIT_CARREGANDO;
      pthread_detach(fio);
      printf("[vertudo] vitrine: fonte %d iniciada\n", r + 1);
      return 1;
    }
    free(p);
  }
  pthread_mutex_lock(&vitPedidosTrava); vitEmVoo--; pthread_mutex_unlock(&vitPedidosTrava);
  return -1;
}
static int vitManualLargar(int r, Uint32 agora) {
  vitManualLiberarSlot();
  if (vitManualFonte >= 0 || vitManualVivo || desc_vertudo_carregando()) return 0;
  pthread_mutex_lock(&vitPedidosTrava);
  if (vitEmVoo >= VIT_PEDIDOS_MAX) { pthread_mutex_unlock(&vitPedidosTrava); return 0; }
  vitEmVoo++;
  pthread_mutex_unlock(&vitPedidosTrava);
  vitManualVivo = 1; vitManualFonte = r; vitManualPendente[r] = 0;
  vitManualGeracao = vitGeracao; vitManualSessao = vitSessao;
  vitManualCopia = vitFontes[r];
  snprintf(vitManualBase, sizeof vitManualBase, "%s", vitBases[r]);
  vitManualDesde = agora ? agora : 1u;
  source = r; carregarFonte(); vitLin[r].estado = VIT_CARREGANDO;
  return 1;
}
#ifdef NV_TOUCH_UI
// A target belongs to the rendered title and projection, never just a row index.
static VtChave (*vitPonteiroChave)[VIT_ITENS];
static unsigned char (*vitPonteiroVisivel)[VIT_ITENS];
static unsigned char *vitPonteiroTudoVisivel;
static int vitPonteiroGeracao, vitPonteiroPronto;
static uint64_t vitPonteiroSessao;
static ToqueRolagem vitToqueY, *vitToqueX;
static int vitToqueLinha = -1, vitToqueGeracao;
static void vitPonteiroInvalidar(int reiniciarRolagem) {
  vitPonteiroGeracao = vitPonteiroGeracao == INT_MAX ? 1 : vitPonteiroGeracao + 1;
  vitPonteiroPronto = 0;
  if (reiniciarRolagem) {
    vitToqueLinha = -1; vitToqueGeracao = 0;
    memset(&vitToqueY, 0, sizeof vitToqueY);
    memset(vitToqueX, 0, (size_t)vitLinCap * sizeof *vitToqueX);
  } else if (vitToqueGeracao) vitToqueGeracao = vitPonteiroGeracao;
  memset(vitPonteiroVisivel, 0, (size_t)vitLinCap * sizeof *vitPonteiroVisivel);
  memset(vitPonteiroTudoVisivel, 0, (size_t)vitLinCap * sizeof *vitPonteiroTudoVisivel);
}
#endif


static CatItem *vitItem(int r, int c) {
  if (!vitBuf || r < 0 || r >= vitN || c < 0 || c >= vitLin[r].n) return NULL;
  int i = vitVis[r][c];
  return i < vitCap ? &vitBuf[(r % VIT_LIN_MAX) * vitCap + i] : &vitExtra[r][i - vitCap];
}
static CatItem *vitChave(int k) { return k < 0 ? NULL : vitItem(k / vitCap, k % vitCap); }
static int vitTemVerTudo(int r) { return r >= 0 && r < vitN && vitLin[r].n > 0 && !vitLin[r].semFonte; }
static int vitColunas(int r) { return vitLin[r].n + vitTemVerTudo(r); }
static int vitPaginaFonte(void) {
  return lay == VT_LAY_VITRINE && vitMulti ? vitLin[source].pagina :
         (fonteAtual()->prov[0] ? 1 : 0);
}
static int vitMaisLinha(void) {
  for (int r = 0; r < vitN; r++)
    if (vitLin[r].mais && !vitLin[r].n) return r;
  return vitN;
}
static void vitFocarLinha(int linha) { vitFR = linha; vitFC = 0; }
static void vitFocarMais(void) { vitFocarLinha(vitMaisLinha()); }
static int vitTemMaisVistos(void) {
  return vitMaisLinha() < vitN;
}
static void vitPedirMais(void) {
  if (vitFR >= vitN || !vitLin[vitFR].mais) return;
  vitLin[vitFR].mais = 0;
  if (vitMulti) {
    vitManualPendente[vitFR] = 1;
    vitLin[vitFR].estado = VIT_PEND;
    return;
  }
  if ((!vitMulti || source == vitFR) && !desc_vertudo_carregando()) {
    vitCarga = vitFR; vitLin[vitFR].estado = VIT_CARREGANDO;
    desc_vertudo_mais();
  } else vitLin[vitFR].estado = VIT_PEND;
}
static int vitTemItens(void) {
  for (int r = 0; r < vitN; r++) if (vitLin[r].n > 0) return 1;
  return 0;
}
// A fileira com itens mais proxima de `r` na direcao `d` (+1 / -1); -1 se nao ha.
static int vitLinhaVizinha(int r, int d) {
  for (r += d; r >= 0 && r < vitN; r += d)
    if (vitLin[r].n > 0 || vitLin[r].mais ||
        (vitMulti && (vitLin[r].estado == VIT_PEND || vitLin[r].estado == VIT_CARREGANDO))) return r;
  return -1;
}
static void vitFocoInicial(void) {
  if (vitFR < vitN && vitLin[vitFR].mais && !vitLin[vitFR].n) return;
  if (vitLin[vitFR < vitN ? vitFR : 0].n > 0 && vitFR < vitN) return;
  for (int r = 0; r < vitN; r++) if (vitLin[r].n > 0) { vitFR = r; vitFC = 0; return; }
}
static void vitLembrarFoco(void) { guardarChave(&vitFocoChave, vitItem(vitFR, vitFC)); }
static void vitProjetar(void) {
  int ocultar = ajustes_ocultar_filmes_vistos();
  unsigned revisao = cat_revisao_itens();
  if (!vitProjetoSujo && ocultar == vitOcultar && (!ocultar || revisao == vitRevisao)) return;
  int linha = vitFR, coluna = vitFC;
  int noTudo = vitTemVerTudo(linha) && coluna == vitLin[linha].n;
  for (int r = 0; r < vitN; r++) {
    VitLin *l = &vitLin[r];
    int antesN = l->n;
    short antesVis[VIT_ITENS];
    memcpy(antesVis, vitVis[r], sizeof antesVis);
    int lembradoTudo = vitTemVerTudo(r) && vitColLemb[r] == l->n;
    int lembrado = vitColLemb[r] < l->n ? vitVis[r][vitColLemb[r]] : -1;
    l->n = 0;
    for (int i = 0; i < l->brutoN + (ocultar ? l->extraN : 0) && l->n < vitCap; i++) {
      int bruto = i < l->brutoN ? i : vitCap + i - l->brutoN;
      CatItem *it = bruto < vitCap ? &vitBuf[(r % VIT_LIN_MAX) * vitCap + bruto] : &vitExtra[r][bruto - vitCap];
      if (ocultar && desc_filme_visto(it)) continue;
      vitVis[r][l->n] = (short)bruto;
      if (bruto == lembrado) vitColLemb[r] = l->n;
      l->n++;
    }
    if (lembradoTudo && vitTemVerTudo(r)) vitColLemb[r] = l->n;
    else if (vitColLemb[r] >= vitColunas(r)) vitColLemb[r] = l->n ? l->n - 1 : 0;
    // Receiving another row/page must not cancel an unchanged mobile swipe.
    int manter = vtTelefone() && l->n >= antesN;
    for (int i = 0; manter && i < antesN; i++)
      if (antesVis[i] != vitVis[r][i]) manter = 0;
    if (!manter) vitSx[r] = vitSv[r] = 0.0f;
  }
  vitFR = linha < vitN ? linha : (vitN ? vitN - 1 : 0);
  vitFC = coluna;
  // Procura primeiro na mesma fileira: catalogos distintos podem repetir a obra.
  int achou = 0;
  for (int passo = 0; !noTudo && passo < vitN && !achou; passo++) {
    int r = (vitFR + passo) % vitN;
    for (int c = 0; c < vitLin[r].n; c++)
      if (mesmaChave(&vitFocoChave, vitItem(r, c))) { vitFR = r; vitFC = c; achou = 1; break; }
  }
  if (vitN && !vitLin[vitFR].n && !vitLin[vitFR].mais &&
      !(vitMulti && (vitLin[vitFR].estado == VIT_PEND || vitLin[vitFR].estado == VIT_CARREGANDO))) {
    int r = vitLinhaVizinha(vitFR, 1);
    if (r < 0) r = vitLinhaVizinha(vitFR, -1);
    if (r >= 0) { vitFR = r; vitFC = vitColLemb[r]; }
  }
  if (!vitN) vitFR = vitFC = 0;
  else if (noTudo && vitTemVerTudo(vitFR)) vitFC = vitLin[vitFR].n;
  else if (vitFC >= vitColunas(vitFR)) vitFC = vitLin[vitFR].n ? vitLin[vitFR].n - 1 : 0;
  // Os indices dos destaques eram da projecao anterior; nao deixam um filme
  // ocultado aparecer no hero nem apontam para o vizinho que tomou seu lugar.
  vitHeroAtual = vitHeroAnt = vitHeroDes = -1; vitHeroEntra = 1.0f;
  vitOcultar = ocultar; vitRevisao = revisao; vitProjetoSujo = 0;
  vitLembrarFoco();
#ifdef NV_TOUCH_UI
  vitPonteiroInvalidar(0);
#endif
}

// O texto de cada aba: o mesmo da barra de abas (ver a nota em themeHeader).
static void rotulosAbas(char (*rot)[180]) {
  int n = collection->nSources;
  char (*nomeAba)[128] = calloc((size_t)n, sizeof *nomeAba);
  if (!nomeAba) return;
  for (int i = 0; i < n; i++) {
    const ColSource *s = &collection->sources[i];
    col_nome_fonte(s, desc_nome_catalogo(baseDaFonte(s), s->type, s->catId), nomeAba[i], sizeof nomeAba[i]);
    if (!strcasecmp(nomeAba[i], collection->title)) nomeAba[i][0] = 0;
  }
  for (int i = 0; i < n; i++) {
    const ColSource *s = &collection->sources[i];
    const char *tipo = i18n(!strcmp(s->type, "series") ? "Séries" : "Filmes");
    int repete = 0;
    for (int j = 0; j < n && nomeAba[i][0]; j++) if (j != i && !strcmp(nomeAba[i], nomeAba[j])) repete = 1;
    if (!nomeAba[i][0]) snprintf(rot[i], 180, "%s", tipo);
    else if (repete) snprintf(rot[i], 180, "%s · %s", nomeAba[i], tipo);
    else snprintf(rot[i], 180, "%s", nomeAba[i]);
  }
  free(nomeAba);
}
static void vitNomes(void) {
  if (!vitMulti || !collection) return;
  char (*rot)[180] = calloc((size_t)vitN, sizeof *rot);
  if (!rot) return;
  rotulosAbas(rot);
  for (int r = 0; r < vitN; r++) snprintf(vitLin[r].nome, sizeof vitLin[r].nome, "%s", rot[r]);
  free(rot);
}

// Only row metadata grows with the collection. Item storage stays at 12 rows.
static int vitReservar(int n) {
  if (n <= vitLinCap) return 1;
#define VIT_RESERVAR(p) do { \
    void *novo = realloc(p, (size_t)n * sizeof *p); \
    if (!novo) return 0; \
    p = novo; \
    memset(p + vitLinCap, 0, (size_t)(n - vitLinCap) * sizeof *p); \
  } while (0)
  VIT_RESERVAR(vitLin); VIT_RESERVAR(vitExtra); VIT_RESERVAR(vitVis);
  VIT_RESERVAR(vitColLemb); VIT_RESERVAR(vitSx); VIT_RESERVAR(vitSv);
  VIT_RESERVAR(vitPedidos); VIT_RESERVAR(vitFontes); VIT_RESERVAR(vitBases);
  VIT_RESERVAR(vitRetentarEm); VIT_RESERVAR(vitDesligada); VIT_RESERVAR(vitManualPendente);
#ifdef NV_TOUCH_UI
  VIT_RESERVAR(vitPonteiroChave); VIT_RESERVAR(vitPonteiroVisivel);
  VIT_RESERVAR(vitPonteiroTudoVisivel); VIT_RESERVAR(vitToqueX);
#endif
#undef VIT_RESERVAR
  vitLinCap = n;
  return 1;
}

static void vitIniciar(void) {
  vitCancelar();
  int linhas = collection && collection->nSources > VIT_LIN_MAX ? collection->nSources : VIT_LIN_MAX;
  if (!vitReservar(linhas)) { lay = VT_LAY_GRADE; celLay = -1; carregarFonte(); return; }
  vitSessao = nv_perfil_sessao_ler();
  vitColecoesRev = col_revisao();
  vitColecaoChave[0] = 0;
  if (collection) col_chave_pasta(collection, vitColecaoChave, sizeof vitColecaoChave);
#ifdef NV_TOUCH_UI
  vitPonteiroInvalidar(1);
  vitPonteiroSessao = perfis_sessao_geracao();
#endif
  if (!vitBuf) {
    // RAM <= 1,5 GB (MemTotal/deviceMemory) ou GPU fraca: 12 itens por fileira.
    long memMb = 0; int mb = 0, fixo = 0, slots = 0;
    tex_orcamento_info(&mb, &memMb, &fixo, &slots);
    vitCap = (memMb > 0 && memMb <= 1536) || ptv_gpu_fraca_atual() ? VIT_ITENS_FRACA : VIT_ITENS;
    vitBuf = calloc((size_t)VIT_LIN_MAX * vitCap, sizeof(CatItem));
  }
  memset(vitLin, 0, (size_t)vitLinCap * sizeof *vitLin);
  memset(vitRetentarEm, 0, (size_t)vitLinCap * sizeof *vitRetentarEm);
  memset(vitDesligada, 0, (size_t)vitLinCap * sizeof *vitDesligada);
  for (int r = 0; r < vitLinCap; r++) { free(vitExtra[r]); vitExtra[r] = NULL; }
  memset(vitVis, 0, (size_t)vitLinCap * sizeof *vitVis);
  memset(&vitFocoChave, 0, sizeof vitFocoChave);
  vitOcultar = -1; vitProjetoSujo = 1;
  memset(vitColLemb, 0, (size_t)vitLinCap * sizeof *vitColLemb);
  memset(vitSx, 0, (size_t)vitLinCap * sizeof *vitSx); memset(vitSv, 0, (size_t)vitLinCap * sizeof *vitSv);
  vitN = 0; vitCarga = 0; vitFR = vitFC = 0; vitMexeu = 0; vitUnicoN = -1;
  vitScroll = vitScrollV = 0.0f;
  vitHeroAtual = vitHeroAnt = vitHeroDes = -1; vitHeroEntra = 1.0f;
  vitNomeEm = vitReleEm = 0;
  if (!vitBuf || !collection) { lay = VT_LAY_GRADE; celLay = -1; carregarFonte(); return; }
  vitMulti = collection->nSources > 1;
  if (vitMulti) {
    vitN = collection->nSources;
    for (int r = 0; r < vitN; r++) {
      vitFontes[r] = collection->sources[r];
      snprintf(vitBases[r], sizeof vitBases[r], "%s", baseDaFonte(&vitFontes[r]));
    }
    vitNomes();
    for (int r = 0; r < vitN; r++) vitLin[r].pagina = collection->sources[r].prov[0] ? 1 : 0;
  } else {
    vitFontes[0] = *fonteAtual();
    snprintf(vitBases[0], sizeof vitBases[0], "%s", baseDaFonte(&vitFontes[0]));
    carregarFonte();
  }
}

// Guarda a primeira pagina do catalogo aberto na fileira `r`.
static void vitGuardarPagina(int r) {
  int n = semFonte ? 0 : desc_vertudo_n_bruto(), k = 0, vistos = 0, skip = 0;
  vitLin[r].extraN = 0;
  k = vitLin[r].brutoN;
  if (!k) {
    for (; skip < n && k < vitCap; skip++)
      if (desc_vertudo_item_bruto(skip, &vitBuf[(r % VIT_LIN_MAX) * vitCap + k])) k++;
    vitLin[r].brutoN = k;
  }
  for (int i = 0; i < k; i++) vistos += desc_filme_visto(&vitBuf[(r % VIT_LIN_MAX) * vitCap + i]);
  if (vistos && n > skip && !vitExtra[r]) vitExtra[r] = calloc((size_t)vitCap, sizeof(CatItem));
  if (vistos && vitExtra[r]) {
    CatItem it;
    for (int i = skip; i < n && vitLin[r].extraN < vitCap; i++)
      if (desc_vertudo_item_bruto(i, &it) && !desc_filme_visto(&it)) {
        int j;
        for (j = 0; j < k; j++)
          if (it.imdb[0] && !strcmp(it.imdb, vitBuf[(r % VIT_LIN_MAX) * vitCap + j].imdb) &&
              !strcmp(it.tipo, vitBuf[(r % VIT_LIN_MAX) * vitCap + j].tipo)) break;
        if (j == k) vitExtra[r][vitLin[r].extraN++] = it;
      }
  }
  vitLin[r].estado = k ? VIT_PRONTA : VIT_VAZIA;
  vitLin[r].semFonte = semFonte;
  vitLin[r].mais = !semFonte && !desc_vertudo_fim() && !desc_vertudo_erro();
  vitLin[r].pagina = desc_vertudo_pagina();
  vitProjetoSujo = 1;
#ifdef NV_TOUCH_UI
  vitPonteiroInvalidar(0);
#endif
}

// Somente o principal publica: os baldes dos fios nunca sao a memoria desenhada.
static void vitGuardarInicial(int r, const VitPedido *p) {
  int n = p->resultado.n, extra = p->resultado.extraN;
  if (n < 0) n = 0;
  if (n > vitCap) n = vitCap;
  if (extra < 0) extra = 0;
  if (extra > vitCap) extra = vitCap;
  memcpy(vitBuf + (r % VIT_LIN_MAX) * vitCap, p->itens, sizeof(CatItem) * (size_t)n);
  vitLin[r].brutoN = n; vitLin[r].extraN = 0;
  if (extra && !vitExtra[r]) vitExtra[r] = calloc((size_t)vitCap, sizeof(CatItem));
  if (extra && vitExtra[r]) {
    memcpy(vitExtra[r], p->itens + vitCap, sizeof(CatItem) * (size_t)extra);
    vitLin[r].extraN = extra;
  }
  vitLin[r].estado = n || vitLin[r].extraN ? VIT_PRONTA : VIT_VAZIA;
  vitLin[r].semFonte = 0;
  vitLin[r].pagina = p->resultado.pagina;
  vitLin[r].mais = !p->resultado.erro && p->resultado.mais;
  vitProjetoSujo = 1;
  printf("[vertudo] vitrine: fonte %d recebida: %d titulos, %d reservas%s\n",
         r + 1, n, vitLin[r].extraN, p->resultado.erro ? " (falha)" : "");
}

// SEM ABAS: as fileiras saem dos titulos lidos. Tipos misturados = uma fileira
// por tipo; senao uma por decada (a mais nova primeiro, "sem data" por ultimo).
static void vitAgrupar(int n) {
  static short chave[VT_UI_MAX];
  static CatItem tmp;
  int chaves[VIT_LIN_MAX + 1], nc = 0, filmes = 0, series = 0;
  int focoTudo = vitTemVerTudo(vitFR) && vitFC == vitLin[vitFR].n;
  char focoNome[96] = "";
  if (focoTudo) snprintf(focoNome, sizeof focoNome, "%s", vitLin[vitFR].nome);
#ifdef NV_TOUCH_UI
  // Later pages can insert a new decade before existing rows. Touch positions
  // belong to those groups, not to the array slots they happened to occupy.
  struct { char nome[96]; float x, v; int coluna, livre, n; VtChave itens[VIT_ITENS]; } antes[VIT_LIN_MAX];
  int antesN = vtTelefone() ? vitN : 0, ancora = -1, gesto = vitToqueLinha;
  VtChave focoAntes; guardarChave(&focoAntes, vitItem(vitFR, vitFC));
  for (int r = 0; r < antesN; r++) {
    snprintf(antes[r].nome, sizeof antes[r].nome, "%s", vitLin[r].nome);
    antes[r].x = vitSx[r]; antes[r].v = vitSv[r];
    antes[r].coluna = vitColLemb[r]; antes[r].livre = vitToqueX[r].livre;
    antes[r].n = vitLin[r].n;
    for (int c = 0; c < antes[r].n; c++) guardarChave(&antes[r].itens[c], vitItem(r, c));
  }
  if (antesN && vitToqueY.livre) {
    ancora = (int)(vitScroll / vitPasso());
    if (ancora < 0) ancora = 0;
    if (ancora >= antesN) ancora = antesN - 1;
  }
#endif
  if (n > VT_UI_MAX) n = VT_UI_MAX;
  for (int i = 0; i < n; i++)
    if (desc_vertudo_item_bruto(i, &tmp)) { if (!strcmp(tmp.tipo, "series")) series = 1; else filmes = 1; }
  for (int i = 0; i < n; i++) {
    int k;
    chave[i] = -1;
    if (!desc_vertudo_item_bruto(i, &tmp)) continue;
    if (filmes && series) k = !strcmp(tmp.tipo, "series") ? 1 : 0;
    else { int a = nv_ano_meta(tmp.meta); k = a ? a / 10 * 10 : 0; }
    chave[i] = (short)k;
    { int j; for (j = 0; j < nc && chaves[j] != k; j++) {}
      if (j == nc && nc < VIT_LIN_MAX) chaves[nc++] = k; }
  }
  // Ordem das fileiras: tipos filmes, series; decadas da mais nova a mais velha.
  for (int i = 1; i < nc; i++) {
    int v = chaves[i], j = i;
    int mistos = filmes && series;
    for (; j > 0; j--) {
      int a = chaves[j - 1], antes = mistos ? a > v : (v == 0 ? 0 : (a == 0 ? 1 : a < v));
      if (!antes) break;
      chaves[j] = chaves[j - 1];
    }
    chaves[j] = v;
  }
  memset(vitLin, 0, (size_t)vitLinCap * sizeof *vitLin);
  vitN = nc;
  for (int r = 0; r < nc; r++) {
    VitLin *l = &vitLin[r];
    l->grupo = chaves[r]; l->porTipo = filmes && series;
    if (filmes && series) snprintf(l->nome, sizeof l->nome, "%s", i18n(chaves[r] ? "Séries" : "Filmes"));
    else if (chaves[r]) snprintf(l->nome, sizeof l->nome, i18n("Anos %d"), chaves[r]);
    else snprintf(l->nome, sizeof l->nome, "%s", i18n("Sem data"));
    int vistos = 0;
    for (int i = 0; i < n; i++) {
      if (chave[i] != chaves[r] || !desc_vertudo_item_bruto(i, &tmp)) continue;
      if (l->brutoN < vitCap) {
        vistos += desc_filme_visto(&tmp);
        vitBuf[(r % VIT_LIN_MAX) * vitCap + l->brutoN++] = tmp;
      } else if (vistos && l->extraN < vitCap && !desc_filme_visto(&tmp)) {
        if (!vitExtra[r]) vitExtra[r] = calloc((size_t)vitCap, sizeof(CatItem));
        if (vitExtra[r]) vitExtra[r][l->extraN++] = tmp;
      }
    }
    l->estado = VIT_PRONTA;
  }
  vitProjetoSujo = 1;
  vitProjetar();
  if (vitFR >= vitN) vitFR = vitN ? vitN - 1 : 0;
  if (vitN && vitFC >= vitColunas(vitFR)) vitFC = vitLin[vitFR].n ? vitLin[vitFR].n - 1 : 0;
#ifdef NV_TOUCH_UI
  if (antesN) {
    vitToqueLinha = -1;
    memset(vitToqueX, 0, (size_t)vitLinCap * sizeof *vitToqueX);
    for (int r = 0; r < vitN; r++) {
      vitSx[r] = vitSv[r] = 0.0f; vitColLemb[r] = 0;
      for (int i = 0; i < antesN; i++) if (!strcmp(vitLin[r].nome, antes[i].nome)) {
        int manter = antes[i].n <= vitLin[r].n;
        for (int c = 0; manter && c < antes[i].n; c++)
          if (!mesmaChave(&antes[i].itens[c], vitItem(r, c))) manter = 0;
        vitColLemb[r] = antes[i].n > 0 && antes[i].coluna == antes[i].n ? vitLin[r].n :
                        antes[i].coluna < vitLin[r].n ? antes[i].coluna :
                        (vitLin[r].n ? vitLin[r].n - 1 : 0);
        if (manter) {
          vitSx[r] = antes[i].x; vitSv[r] = antes[i].v;
          vitToqueX[r].livre = antes[i].livre;
          if (i == gesto) vitToqueLinha = r;
        }
        if (i == ancora) { vitScroll += (r - i) * vitPasso(); vitScrollV = 0.0f; }
        break;
      }
    }
    if (gesto >= 0 && vitToqueLinha < 0) vitToqueGeracao = 0;
    for (int r = 0; r < vitN; r++)
      for (int c = 0; c < vitLin[r].n; c++)
        if (mesmaChave(&focoAntes, vitItem(r, c))) { vitFR = r; vitFC = c; r = vitN; break; }
    // The highlight's encoded row/column belongs to the previous grouping.
    vitHeroAtual = vitHeroAnt = vitHeroDes = -1; vitHeroEntra = 1.0f;
  }
  vitPonteiroInvalidar(0);
#endif
  if (focoTudo) for (int r = 0; r < vitN; r++)
    if (!strcmp(vitLin[r].nome, focoNome)) {
      vitFR = r; vitFC = vitColLemb[r] = vitLin[r].n; break;
    }
}

#ifdef NV_TOUCH_UI
static int vitInicioJanelaToque(void);
#endif

// Um passo da carga, por quadro: as fontes paralelas, as paginas do catalogo
// unico e a releitura das fontes cujo addon ainda nao tinha endereco.
static void vitCarregar(Uint32 agora) {
  if (!vitBuf) return;
  if (!vitMulti) {
    int n = desc_vertudo_n_bruto();
    if (n != vitUnicoN) { vitUnicoN = n; if (n > 0) vitAgrupar(n); }
    for (int r = 0; r < vitN; r++)
      vitLin[r].mais = !semFonte && !desc_vertudo_carregando() &&
                       !desc_vertudo_fim() && !desc_vertudo_erro();
    // O catalogo traz 100 por pagina: pede mais ate haver o que agrupar.
    if (n > 0 && n < 300 && !desc_vertudo_carregando() && !desc_vertudo_fim() &&
        !desc_vertudo_erro()) desc_vertudo_mais();
    if (semFonte && baseDaFonte(fonteAtual())[0]) vitIniciar();
    return;
  }
  if (!nv_perfil_sessao_atual(vitSessao)) {
    vitCancelar(); pastaFechar(); aberta = 0; vtLimparReproduzirPendente(); return;
  }
  // A conta pode substituir o bloco de fontes enquanto a pasta esta aberta.
  // Reencontrar pela chave antes de ler fontes; os pedidos guardam copias.
  unsigned revisao = col_revisao();
  int nomesNovos = revisao != vitColecoesRev;
  if (revisao != vitColecoesRev) {
    const ColFolder *atual = NULL;
    for (int i = 0; i < col_n(); i++) {
      const ColFolder *f = col_folder(i);
      char chave[160];
      if (!f) continue;
      col_chave_pasta(f, chave, sizeof chave);
      if (!strcmp(chave, vitColecaoChave)) { atual = f; break; }
    }
    if (!atual) { vitCancelar(); pastaFechar(); aberta = 0; vtLimparReproduzirPendente(); return; }
    pastaExterna(atual); vitColecoesRev = revisao;
  }
  if (collection->nSources > vitLinCap) { vitIniciar(); return; }
  int novas = collection->nSources;
  for (int r = novas; r < vitN; r++) {
    if (vitManualFonte == r) vitManualFonte = -1;
    vitManualPendente[r] = 0;
    vitPedidoSoltar(vitPedidos[r]); vitPedidos[r] = NULL;
    free(vitExtra[r]); vitExtra[r] = NULL;
    memset(&vitLin[r], 0, sizeof vitLin[r]);
  }
  int antigas = vitN;
  vitN = novas;
  // A contiguous window maps to the fixed item buffer without collisions.
  int inicio = vitFR > 2 ? vitFR - 2 : 0;
#ifdef NV_TOUCH_UI
  if (vitToqueY.livre) inicio = vitInicioJanelaToque();
#endif
  if (inicio + VIT_LIN_MAX > vitN) inicio = vitN > VIT_LIN_MAX ? vitN - VIT_LIN_MAX : 0;
  int fim = inicio + VIT_LIN_MAX;
  for (int r = 0; r < vitN; r++) if (r < inicio || r >= fim) {
    vitPedidoSoltar(vitPedidos[r]); vitPedidos[r] = NULL;
    if (vitManualFonte == r) vitManualFonte = -1;
    vitManualPendente[r] = 0;
    free(vitExtra[r]); vitExtra[r] = NULL;
    if (vitLin[r].brutoN || vitLin[r].estado == VIT_CARREGANDO) {
      vitLin[r].n = vitLin[r].brutoN = vitLin[r].extraN = 0;
      vitLin[r].mais = 0; vitLin[r].estado = VIT_PEND;
      vitProjetoSujo = 1;
    }
  }
  if (antigas != vitN) vitProjetoSujo = 1;
  int rever = (Sint32)(agora - vitReleEm) > 1500;
  if (rever) vitReleEm = agora;
  if (rever || nomesNovos || antigas != vitN) vitNomes();
  for (int r = 0; r < vitN; r++) {
    const ColSource *s = &collection->sources[r];
    char base[NV_ADDON_URL_MAX];
    snprintf(base, sizeof base, "%s", baseDaFonte(s));
    if (r >= antigas || memcmp(&vitFontes[r], s, sizeof *s) || strcmp(vitBases[r], base)) {
      if (vitManualFonte == r) vitManualFonte = -1;
      vitManualPendente[r] = 0;
      vitPedidoSoltar(vitPedidos[r]); vitPedidos[r] = NULL;
      free(vitExtra[r]); vitExtra[r] = NULL;
      vitLin[r].n = vitLin[r].brutoN = vitLin[r].extraN = 0;
      vitLin[r].mais = 0; vitLin[r].pagina = s->prov[0] ? 1 : 0;
      vitLin[r].estado = VIT_PEND; vitLin[r].semFonte = 0;
      vitRetentarEm[r] = 0;
      vitDesligada[r] = 2;   // a nova fonte ainda nao foi conferida
      vitFontes[r] = *s;
      snprintf(vitBases[r], sizeof vitBases[r], "%s", base);
      vitProjetoSujo = 1;
    }
    int desligada = !s->prov[0] && base[0] && addons_base_desligada(base);
    if (vitDesligada[r] != desligada) {
      if (vitManualFonte == r) vitManualFonte = -1;
      vitManualPendente[r] = 0;
      vitDesligada[r] = (unsigned char)desligada;
      vitPedidoSoltar(vitPedidos[r]); vitPedidos[r] = NULL;
      free(vitExtra[r]); vitExtra[r] = NULL;
      vitLin[r].n = vitLin[r].brutoN = vitLin[r].extraN = 0;
      vitLin[r].mais = 0; vitLin[r].pagina = s->prov[0] ? 1 : 0;
      vitLin[r].estado = desligada ? VIT_VAZIA : VIT_PEND;
      vitLin[r].semFonte = 0; vitRetentarEm[r] = 0;
      vitProjetoSujo = 1;
    }
    // Desligada na conta: vazia, sem rede nem tentativa repetida. Religar
    // muda apenas esta fileira para pendente, inclusive com a pasta aberta.
    if (desligada || r < inicio || r >= fim) continue;
    VitPedido *p = vitPedidos[r];
    if (p && __atomic_load_n(&p->pronto, __ATOMIC_ACQUIRE)) {
      vitPedidos[r] = NULL;
      if (p->geracao == vitGeracao && p->sessao == vitSessao && p->atual &&
          (p->fonte.prov[0] || !addons_base_desligada(p->base)))
        vitGuardarInicial(r, p);
      else {
        vitLin[r].estado = VIT_PEND;
        vitRetentarEm[r] = agora + 1500u;
      }
      vitPedidoSoltar(p);
    }
    VitLin *l = &vitLin[r];
    if (l->semFonte && !rever) continue;
    if (l->semFonte) l->estado = VIT_PEND;
    if (l->estado != VIT_PEND) continue;
    if (vitRetentarEm[r] && (Sint32)(agora - vitRetentarEm[r]) < 0) continue;
    vitRetentarEm[r] = 0;
    int disponivel = s->prov[0]
        ? (!strcmp(s->prov, "tmdb") ? desc_chave_tmdb()[0] != 0
          : !strcmp(s->prov, "mdblist") ? extras_mdblist_tem_chave() != 0
          : nuvem_trakt_cliente()[0] != 0)
        : base[0] != 0;
    if (!disponivel) {
      l->estado = VIT_VAZIA; l->semFonte = 1; continue;
    }
    l->semFonte = 0;
    if (vitManualPendente[r]) { vitManualLargar(r, agora); continue; }
    if (vitPedidoLargar(r) < 0) vitRetentarEm[r] = agora + 1500u;
  }
  // As paginas pedidas pelo botao preservam o prefixo canonico da fileira;
  // os outros pedidos iniciais continuam publicando independentemente.
  if (vitManualFonte >= 0 && !desc_vertudo_carregando() &&
      (desc_vertudo_n_bruto() > 0 || desc_vertudo_fim() || desc_vertudo_erro() || semFonte ||
       (Sint32)(agora - vitManualDesde) > 2500)) {
    int r = vitManualFonte;
    if (r < vitN && vitManualGeracao == vitGeracao &&
        nv_perfil_sessao_atual(vitManualSessao) &&
        !memcmp(&vitManualCopia, &vitFontes[r], sizeof vitManualCopia) &&
        !strcmp(vitManualBase, vitBases[r]) && !vitDesligada[r])
      vitGuardarPagina(r);
    vitManualFonte = -1;
  }
  vitManualLiberarSlot();
  // Mantem o indicador da primeira fileira pendente, sem serializar a fila.
  for (vitCarga = 0; vitCarga < vitN; vitCarga++)
    if (vitLin[vitCarga].estado == VIT_PEND || vitLin[vitCarga].estado == VIT_CARREGANDO) break;

}

// ABRIR UM TITULO (a grade e a Vitrine). O item NAO esta no catalogo global —
// veio de uma pagina que so esta tela leu. Entra por cat_acrescentar para que a
// tela de titulo possa abri-lo por indice, que e como todo o app trabalha.
static void abrirItem(const CatItem *src) {
  CatItem it = *src;
  vtLimparReproduzirPendente();
  if (servidorAtivo && (!strcmp(it.tipo, "group") || !strcmp(it.tipo, "list"))) {
    char tag[JFID_TAG + 1], item[JFID_ITEM + 1], chave[96];
    const char *pre = !strncmp(catalogId, "plex_", 5) ? "plex_" : !strncmp(catalogId, "emby_", 5) ? "emby_" : "jellyfin_";
    const char *ip = pre[0] == 'p' ? JFID_PREFIXO_PLEX : pre[0] == 'e' ? JFID_PREFIXO_EMBY : JFID_PREFIXO;
    if (jfid_partes_p(ip, it.imdb, tag, item)) {
      snprintf(chave, sizeof chave, "%s%s%s", pre, !strcmp(it.tipo, "list") ? "list_" : pre[0] == 'p' ? "group_" : "", item);
      snprintf(servidorFontes[source].catId, sizeof servidorFontes[source].catId, "%s", chave);
      openSource();
    }
    return;
  }
  // Item de fonte TMDB (issue #44): o id e "tmdb:<n>", nao imdb. Quem resolve e
  // o caminho sob-demanda ja usado pela filmografia de elenco: external_ids ->
  // imdb -> meta do Cinemeta -> cat_acrescentar, e o desc_titulo_pronto do loop
  // principal abre o detalhe.
  if (!strncmp(it.imdb, "tmdb:", 5)) {
    desc_pedir_titulo_tmdb(atol(it.imdb + 5), !strcmp(it.tipo, "series") ? "tv" : "movie");
  } else {
    int idx = it.imdb[0] ? cat_indice_por_imdb(it.imdb) : -1;
    if (idx < 0) idx = cat_acrescentar(&it);
    if (idx >= 0) {
      if (servidorAtivo && !strcmp(it.tipo, "series") && it.temporada > 0 && it.episodio > 0) {
        const CatItem *ci = cat_item(idx);
        if (ci) {
          CatItem selected = *ci;
          selected.temporada = it.temporada; selected.episodio = it.episodio;
          selected.progresso = it.progresso; selected.restanteMin = it.restanteMin;
          snprintf(selected.nomeEpisodio, sizeof selected.nomeEpisodio, "%s", it.nomeEpisodio);
          cat_atualizar_item(idx, &selected);
        }
      }
      pedAbrir = idx;
    }
  }
}

static void reproduzirItem(const CatItem *src) {
  CatItem it;
  if (!src) return;
  it = *src;
  if (servidorAtivo && (!strcmp(it.tipo, "group") || !strcmp(it.tipo, "list"))) {
    abrirItem(&it);
    return;
  }
  vtLimparReproduzirPendente();
  if (!strncmp(it.imdb, "tmdb:", 5)) {
    long tmdbId = atol(it.imdb + 5);
    if (tmdbId > 0) {
      const char *tipoNorm = !strcmp(it.tipo, "series") ? "series" : "movie";
      reproduzirPendente.ativo = 1;
      reproduzirPendente.tmdbId = tmdbId;
      snprintf(reproduzirPendente.tipo, sizeof reproduzirPendente.tipo, "%s", tipoNorm);
      reproduzirPendente.geracao = reproduzirGeracao;
      reproduzirPendente.sessao = nv_perfil_sessao_ler();
      desc_pedir_titulo_tmdb(tmdbId, !strcmp(tipoNorm, "series") ? "tv" : "movie");
    }
    return;
  }
  {
    int idx = it.imdb[0] ? cat_indice_por_imdb(it.imdb) : -1;
    if (idx < 0) idx = cat_acrescentar(&it);
    if (idx >= 0) {
      if (servidorAtivo && !strcmp(it.tipo, "series") && it.temporada > 0 && it.episodio > 0) {
        const CatItem *ci = cat_item(idx);
        if (ci) {
          CatItem selected = *ci;
          selected.temporada = it.temporada; selected.episodio = it.episodio;
          selected.progresso = it.progresso; selected.restanteMin = it.restanteMin;
          snprintf(selected.nomeEpisodio, sizeof selected.nomeEpisodio, "%s", it.nomeEpisodio);
          cat_atualizar_item(idx, &selected);
        }
      }
      pedReproduzir = idx;
    }
  }
}

static int vtItemSalvo(const CatItem *it) {
  int idx;
  if (!it) return 0;
  if (it->imdb[0]) {
    if (salvos_tem(it->imdb)) return 1;
    idx = cat_indice_por_imdb(it->imdb);
    if (idx >= 0) {
      const CatItem *ci = cat_item(idx);
      if (ci && ci->naLista) return 1;
    }
    return 0;
  }
  return it->naLista != 0;
}

static void vtPainelAtualizarSalvo(const CatItem *it, int salvo);
static void alternarSalvoFocado(void) {
  CatItem it;
  int novo;
  if (!viewItem(foco, &it)) return;
  novo = !vtItemSalvo(&it);
  salvos_definir(&it, novo);
  if (it.imdb[0]) cat_definir_na_lista_imdb(it.imdb, novo);
  vtPainelAtualizarSalvo(&it, novo);
}

// A fonte inteira conserva genero/provedor/filtros. Nas fileiras sinteticas,
// o mesmo grupo da Vitrine e projetado localmente sobre as paginas recebidas.
static int vitAbrirTudo(int r) {
  if (!aberta || lay != VT_LAY_VITRINE || !vitTemVerTudo(r) || !collection ||
      !nv_perfil_sessao_atual(vitSessao) || col_revisao() != vitColecoesRev) return 0;
  int f = vitMulti ? r : source;
  if (f < 0 || f >= collection->nSources) return 0;
  int snapshot = vitMulti ? r : 0;
  if (memcmp(&vitFontes[snapshot], &collection->sources[f], sizeof(ColSource)) ||
      strcmp(vitBases[snapshot], baseDaFonte(&collection->sources[f]))) return 0;
  vitTudoOrigem = collection; vitTudoPasta = *collection;
  vitTudoFonte = collection->sources[f];
  snprintf(vitTudoBase, sizeof vitTudoBase, "%s", baseDaFonte(&vitTudoFonte));
  vitTudoPasta.sources = &vitTudoFonte; vitTudoPasta.nSources = 1;
  vitTudoFonteAntes = source; vitTudoLinha = r;
  snprintf(vitTudoNome, sizeof vitTudoNome, "%s", vitLin[r].nome);
  vitTudoFiltro = vitMulti ? 0 : vitLin[r].porTipo ? 1 : 2;
  vitTudoGrupo = vitLin[r].grupo; vitTudoEscolha = layEscolha; vitTudoSemAuto = semVitrineAuto;
  vitTudoN = 0; vitTudoBruto = vitTudoMaisBruto = -1;
  for (int i = 0; i < vitN; i++)
    if (vitLin[i].estado == VIT_CARREGANDO) vitLin[i].estado = VIT_PEND;
  ctxhold_cancelar(&hold);
  snprintf(titulo, sizeof titulo, "%s", vitTudoNome);
  vitTudo = 1; collection = &vitTudoPasta; source = tabCursor = tabFocus = 0;
  layEscolha = VT_LAY_GRADE; semVitrineAuto = 1;
  openSource();
  return 1;
}
static int vitVoltarTudo(void) {
  if (!vitTudo) return 0;
  const ColFolder *f = vitTudoOrigem;
  if (!nv_perfil_sessao_atual(vitSessao)) { vitTudo = 0; vitCancelar(); pastaFechar(); aberta = 0; return 1; }
  int mudou = col_revisao() != vitColecoesRev;
  if (mudou) {
    f = NULL;
    for (int i = 0; i < col_n(); i++) {
      const ColFolder *atual = col_folder(i); char chave[160];
      if (!atual) continue;
      col_chave_pasta(atual, chave, sizeof chave);
      if (!strcmp(chave, vitColecaoChave) && !strcmp(atual->id, vitTudoPasta.id)) { f = atual; break; }
    }
  }
  vitTudo = 0; vitTudoTecla = 0;
  if (!f || !f->nSources) { vitCancelar(); pastaFechar(); aberta = 0; return 1; }
  if (pastaCopia && f == &pastaCopia->f) collection = f;
  else pastaExterna(f);
  source = vitTudoFonteAntes < f->nSources ? vitTudoFonteAntes : 0;
  layEscolha = vitTudoEscolha; semVitrineAuto = vitTudoSemAuto;
  resolverLayout(); celLay = orderN = -1; tabFocus = exibAberta = ddAberto = 0;
  snprintf(titulo, sizeof titulo, "%s", collection->title);
  // Rebuild after replacement: preview rows still belong to the old sources.
  if (mudou) vitIniciar();
  vitFR = vitTudoLinha < vitN ? vitTudoLinha : 0;
  if (vitMulti) {
    // Nomes de abas podem repetir; a volta pertence a fonte, nao ao rotulo.
    for (int r = 0; r < f->nSources && r < vitN; r++)
      if (!memcmp(&f->sources[r], &vitTudoFonte, sizeof vitTudoFonte)) { vitFR = r; break; }
  } else {
    for (int r = 0; r < vitN; r++)
      if (vitLin[r].grupo == vitTudoGrupo && vitLin[r].porTipo == (vitTudoFiltro == 1)) { vitFR = r; break; }
  }
  vitFC = vitLin[vitFR].n; vitColLemb[vitFR] = vitFC; vitMexeu = 1;
  vtB8LimparEstado();
  ctxhold_cancelar(&hold);
#ifdef NV_TOUCH_UI
  vitPonteiroInvalidar(0);
#endif
  return 1;
}

static int primeiraFonte(void) {
  for (int i = 0; i < collection->nSources; i++)
    if (collection->sources[i].prov[0] || baseDaFonte(&collection->sources[i])[0]) return i;
  return 0;
}
// A EXIBICAO ESCOLHIDA no trilho aberto, e ela fica gravada para esta pasta.
static void vtDirOk(void);
static void escolherExibicao(int prox) {
  if (vitTudo && prox == VT_LAY_VITRINE) { vitVoltarTudo(); return; }
  int antes = lay;
  exibAberta = 0;
  layEscolha = prox; if (!vitTudo && !perftv_enabled) gravarEscolha(collection, prox);
  resolverLayout(); foco = 0; scrollY = velY = 0; armarOnda();
  if (lay != antes && (lay == VT_LAY_VITRINE || antes == VT_LAY_VITRINE)) {
    // A Vitrine nao tem aba aberta e as outras exibicoes precisam de uma: a
    // fonte volta para a primeira que tem endereco, e o cursor para o botao.
    source = primeiraFonte(); openSource();
  }
  tabCursor = cabN();   // o botao "Exibição", em qualquer estilo de abas
}

// OK no botao recolhido: abre o trilho com o cursor na exibicao aberta.
static void abrirSeletor(void) {
  for (int k = 0; k < (int)sizeof LAY_CICLO; k++) if (LAY_CICLO[k] == lay) exibCursor = k;
  // Telefone: o trilho aberto nao e desenhado, entao OK troca direto para a proxima.
  if (vtTelefone()) { escolherExibicao(LAY_CICLO[(exibCursor + 1) % (int)sizeof LAY_CICLO]); return; }
  exibAberta = 1;
}
// A PROXIMA EXIBICAO, e ela fica gravada para esta pasta (atalho do perftv).
// Parte da escolha gravada: depois de "Padrão" vem a primeira.
static void alternarExibicao(void) {
  int de = layEscolha >= VT_LAY_AUTO && layEscolha < VT_LAY_N ? layEscolha : lay;
  for (int k = 0; k < (int)sizeof LAY_CICLO; k++)
    if (LAY_CICLO[k] == de) { escolherExibicao(LAY_CICLO[(k + 1) % (int)sizeof LAY_CICLO]); return; }
}

const char *vertudo_perf_tag(void) {
  static const char *const tags[] = {
    "collection-auto", "collection-grid", "collection-timeline", "collection-ranking",
    "collection-saga", "collection-decades", "collection-wall", "collection-showcase",
    "collection-cover-flow"
  };
  return lay >= 0 && lay < VT_LAY_N ? tags[lay] : "collection-unknown";
}
void vertudo_perf_cycle(void) {
  if (!perftv_enabled) return;
  if (!aberta || !collection) {
    const ColFolder *f = col_folder(0);
    if (!f || !f->nSources) return;
    vertudo_colecao(f);
    layEscolha = VT_LAY_GRADE; resolverLayout();
    source = primeiraFonte(); openSource();
  } else alternarExibicao();
  tabFocus = 0;
}

static void vitEvento(int k) {
  int enter = k == SDLK_RETURN || k == SDLK_KP_ENTER;
  VitLin *l;
  vitProjetar();
  vitMexeu = 1;
  if (tabFocus) {   // o botao "Exibição", acima do destaque
    if (k == SDLK_LEFT) { if (tabCursor > cabN()) tabCursor--; else pedMenu = 1; }
    else if (k == SDLK_UP) { if (ajustes_menu_topo()) pedMenu = 1; else pedRelogio = 1; }
    else if (k == SDLK_DOWN && (vitTemItens() || temMaisVistos())) {
      tabFocus = 0;
      if (!vitTemItens()) vitFocarMais();
    }
    else if (enter) abrirSeletor();   // sem abas, sem botao de estilo
    return;
  }
  if (vitFR >= vitN) { if (k == SDLK_UP) tabFocus = 1, tabCursor = nAbas(); return; }
  l = &vitLin[vitFR];
  if (k == SDLK_LEFT) { if (vitFC > 0) vitFC--; else pedMenu = 1; }
  else if (k == SDLK_RIGHT) { if (vitFC + 1 < vitColunas(vitFR)) vitFC++; else vtBateX(1.0f); }
  else if (k == SDLK_DOWN) {
    int r = vitLinhaVizinha(vitFR, 1);
    if (r >= 0) { vitColLemb[vitFR] = vitFC; vitFR = r; vitFC = vitColLemb[r]; }
    else anim_borda_bater(&vtBordaY, 1.0f);
  } else if (k == SDLK_UP) {
    int r = vitLinhaVizinha(vitFR, -1);
    if (r >= 0) { vitColLemb[vitFR] = vitFC; vitFR = r; vitFC = vitColLemb[r]; }
    else tabFocus = 1, tabCursor = cabN();
  } else if (enter) {
    const CatItem *it = vitItem(vitFR, vitFC);
    if (it) abrirItem(it);
    else if (vitFC == l->n && vitTemVerTudo(vitFR)) {
      if (vitAbrirTudo(vitFR)) vitTudoTecla = k;
      return;
    }
    else if (l->mais) carregarMaisVistos(vitFR, 0);
  }
  if (vitFR < vitN && vitFC >= vitColunas(vitFR)) vitFC = vitLin[vitFR].n ? vitLin[vitFR].n - 1 : 0;
  vitLembrarFoco();
}

// Medidas das fileiras: as da Home (home_vitrine_medida). O topo da primeira e
// o da Home Moderna; a fileira em foco sobe para ele e a seguinte espia embaixo.
#define VIT_TITULO_H 46.0f
#define VIT_CAB_FOLGA 24.0f   // entre o pe do cabecalho e o bloco do destaque
static int vitRedonda(void) {
  char chave[FIL_CHAVE];
  if (!collection) return 0;
  col_chave_pasta(collection, chave, sizeof chave);
  return fil_tipo(chave) == FIL_TIPO_REDONDA;
}
static float vitPasso(void) {
  float w, h, p, rot;
  home_vitrine_medida(&w, &h, &p, &rot, vitRedonda());
  return VIT_TITULO_H + h + rot + 40.0f;
}
#ifdef NV_TOUCH_UI
static float vitTopo(void);
static float vitCorteTopo(float topo);
// Inicio da janela de carga no rolamento livre. Usa a mesma intersecao do
// desenho — topo real, passo e limites da tela — para nunca descartar uma
// fileira ainda visivel so porque ela ficou tres posicoes acima do centro.
static int vitInicioJanelaToque(void) {
  float pas = vitPasso(), topo = vitTopo(), limite = vitCorteTopo(topo);
  int primeiro = -1, ultimo = -1;
  for (int r = 0; r < vitN; r++) {
    float y = topo + r * pas - vitScroll;
    if (y > NV_TELA_H) break;
    if (y + pas < limite) continue;
    if (primeiro < 0) primeiro = r;
    ultimo = r;
  }
  if (primeiro < 0) return vitFR < vitN ? vitFR : 0;
  int inicio = primeiro > 0 ? primeiro - 1 : 0;
  int minimo = ultimo - VIT_LIN_MAX + 1;   // cobre ate a ultima fileira visivel
  int maximo = vitN > VIT_LIN_MAX ? vitN - VIT_LIN_MAX : 0;
  if (inicio < minimo) inicio = minimo;
  if (inicio > maximo) inicio = maximo;
  return inicio < 0 ? 0 : inicio;
}
#endif
// Topo da primeira fileira: o do layout da Home (home_vitrine_topo).
static float vitTopo(void) { return home_vitrine_topo(vitPasso()); }

// Altura visivel de uma fileira, sem o vao de 40 px ate a seguinte.
static float vitConteudoH(void) {
  float w, h, passo, rot;
  home_vitrine_medida(&w, &h, &passo, &rot, vitRedonda());
  return VIT_TITULO_H + h + rot;
}

// Rolagem vertical da Vitrine. Na Dinamica a primeira fileira continua na
// embocadura de sempre para apresentar o destaque; ao descer, a lista rola como
// na Home Dinamica (#711), sempre a partir de uma fileira inteira.
static float vitAlvoRolagem(void) {
  float pas = vitPasso();
  int r = vitFR;
  if (r < 0) r = 0;
  if (r >= vitN) r = vitN - 1;
  if (home_vitrine_layout() != HOME_LAYOUT_DINAMICA || r <= 0 || vitN <= 0)
    return r > 0 ? (float)r * pas : 0.0f;
  float conteudo = vitConteudoH();
  // A mesma regra da Home (dinRolagemTopo): comeca numa fileira inteira, a
  // anterior quando as duas cabem.
  float base = vitTopo() - vitAnc(NV_DIN_TOPO_FIL);
  float baseUltima = vitTopo() + (float)(vitN - 1) * pas + conteudo;
  float maximo = baseUltima - (NV_TELA_H - vitAnc(NV_DIN_FOLGA_BASE));
  int p = vitAnc(NV_DIN_TOPO_FIL) + pas + conteudo <= NV_TELA_H - 40.0f ? r - 1 : r;
  while (p > 0 && base + (float)(p - 1) * pas >= maximo) p--;
  float alvo = base + (float)p * pas;
  if (alvo < 0.0f) alvo = 0.0f;
  return alvo;
}

// O texto do destaque sai no primeiro trecho da rolagem Dinamica; a arte fica
// como pano de fundo, entao as fileiras centradas nao disputam com logo/meta.
static float vitHeroTextoVisivel(void) {
  if (home_vitrine_layout() != HOME_LAYOUT_DINAMICA) return 1.0f;
  return 1.0f - anim_suave(anim_clamp(vitScroll / 320.0f, 0.0f, 1.0f));
}

// Linha do anel/seletor da Vitrine e o corte superior das fileiras. Na
// Dinamica elas podem subir ate logo abaixo desse cabecalho fixo; nos outros
// layouts o corte continua rente a posicao inicial da primeira fileira.
static float vitCabLinhaY(void) {
  return NV_ILHA_Y + NV_ILHA_H + 14.0f + NV_CTRL_H * 0.5f;
}
static float vitCorteTopo(float topo) {
  if (home_vitrine_layout() == HOME_LAYOUT_DINAMICA)
    return vitCabLinhaY() + NV_CTRL_H * 0.5f + 8.0f;
  return topo - 8.0f;
}

#ifdef NV_TOUCH_UI
static float vitToqueMaxY(void) {
  if (home_vitrine_layout() == HOME_LAYOUT_DINAMICA && vitN > 0) {
    float base = vitTopo() + (float)(vitN - 1) * vitPasso() + vitConteudoH();
    return fmaxf(0.0f, base - (NV_TELA_H - vitAnc(NV_DIN_FOLGA_BASE)));
  }
  return fmaxf(0.0f, NV_SHELF_TOP + vitN * vitPasso() - NV_TELA_H + 48.0f);
}
static float vitToqueMaxX(int r) {
  float w, h, passo, rot;
  home_vitrine_medida(&w, &h, &passo, &rot, vitRedonda());
  return fmaxf(0.0f, (vitColunas(r) - 1) * passo + w - (NV_TELA_W - vtInicio() - 48.0f));
}
#endif
static void vitAtualizar(float dt, Uint32 agora) {
  float w, h, passo, rot, alvo;
  vitCarregar(agora);
  vitProjetar();
  if (!vitMexeu) vitFocoInicial();
  vitLembrarFoco();
  // Destaque: o item sob o foco; so troca depois de 140 ms parado e com a arte
  // nova decodificada (ou 700 ms de espera), e a arte nova entra em 250 ms.
  { int des = !vitItem(vitFR, vitFC) ? -1 : vitFR * vitCap + vitFC;
    CatItem *it = vitChave(des);
    if (des != vitHeroDes) { vitHeroDes = des; vitHeroDesde = agora; }
    if (it && des != vitHeroAtual) {
      Uint32 parado = agora - vitHeroDesde;
      if (vitHeroAtual < 0 || (parado >= 140 && (home_vitrine_arte_pronta(it) || parado >= 700))) {
        vitHeroAnt = vitHeroAtual; vitHeroAtual = des;
        vitHeroEntra = vitHeroAnt < 0 ? 1.0f : 0.0f;
      }
    } else if (!it) { vitHeroAtual = vitHeroAnt = -1; vitHeroEntra = 1.0f; }
    if (vitHeroEntra < 1.0f) {
      vitHeroEntra += dt / 0.25f;
      if (vitHeroEntra >= 1.0f) { vitHeroEntra = 1.0f; vitHeroAnt = -1; }
    } }
  home_vitrine_medida(&w, &h, &passo, &rot, vitRedonda());
  alvo = vitAlvoRolagem();
#ifdef NV_TOUCH_UI
  if (!vtTelefone()) {
    toquerol_limpar(&vitToqueY);
    for (int r = 0; r < vitLinCap; r++) toquerol_limpar(&vitToqueX[r]);
    vitToqueLinha = -1; vitToqueGeracao = 0;
  }
  if (vitToqueY.livre) vitScroll = anim_clamp(vitScroll, 0.0f, vitToqueMaxY());
  else
#endif
  vitScroll = anim_mola2(&vitScrollV, vitScroll, alvo, dt, NV_MOLA2_SCROLL);
  for (int r = 0; r < vitN; r++) {
    // A fileira em foco anda ate o cartaz caber com um vizinho a vista.
#ifdef NV_TOUCH_UI
    if (vitToqueX[r].livre) vitSx[r] = anim_clamp(vitSx[r], 0.0f, vitToqueMaxX(r));
    else
#endif
    if (r == vitFR)
      vitSx[r] = anim_mola2(&vitSv[r], vitSx[r], vitFC > 1 ? (vitFC - 1) * passo : 0.0f,
                            dt, NV_MOLA2_SCROLL);
  }
}

#ifdef NV_TOUCH_UI
static int vitToqueDono(void) {
  return vtTelefone() && aberta && lay == VT_LAY_VITRINE &&
         perfis_sessao_atual(vitPonteiroSessao);
}
static int vitPonteiroFocar(int i, int geracao) {
  if (!vitToqueDono()) return 0;
  vitProjetar();
  int r = i / VIT_ITENS, c = i % VIT_ITENS;
  if (!vitPonteiroPronto || geracao != vitPonteiroGeracao ||
      r < 0 || r >= vitN || c < 0 || c >= vitLin[r].n ||
      !vitPonteiroVisivel[r][c] || !mesmaChave(&vitPonteiroChave[r][c], vitItem(r, c))) return 0;
  tabFocus = 0; vitFR = r; vitFC = vitColLemb[r] = c; vitMexeu = 1;

  return 1;
}
static void ponteiroVitrine(int i, int geracao) { (void)vitPonteiroFocar(i, geracao); }
static void abrirVitrine(int i, int geracao) {
  // An explicit activation consumes a stale tap; rejecting focus alone would
  // still let the pointer synthesize Return and open the previously focused title.
  if (vitPonteiroFocar(i, geracao)) abrirItem(vitItem(vitFR, vitFC));
}
static int vitPonteiroTudoFocar(int r, int geracao) {
  if (!vitToqueDono()) return 0;
  vitProjetar();
  if (!vitPonteiroPronto || geracao != vitPonteiroGeracao ||
      !vitTemVerTudo(r) || !vitPonteiroTudoVisivel[r] || col_revisao() != vitColecoesRev) return 0;
  tabFocus = 0; vitFR = r; vitFC = vitColLemb[r] = vitLin[r].n; vitMexeu = 1;
  return 1;
}
static void ponteiroVitrineTudo(int r, int geracao) { (void)vitPonteiroTudoFocar(r, geracao); }
static void abrirVitrineTudo(int r, int geracao) {
  if (vitPonteiroTudoFocar(r, geracao)) vitAbrirTudo(r);
}
#endif
// CURSOR NA TV (#658): sem a camada de toque a Vitrine nao registrava alvo
// nenhum — o Magic Remote nao tinha onde focar e o cursor "sumia" ao rolar.
// O clique vira o OK de sempre no item focado, como na Grade (ponteiroCartaz).
static void vitFocoTv(int i, int b) {
  (void)b;
  vitProjetar();
  int r = i / VIT_ITENS, c = i % VIT_ITENS;
  if (r < 0 || r >= vitN || c < 0 || c >= vitLin[r].n) return;
  tabFocus = 0; vitFR = r; vitFC = vitColLemb[r] = c; vitMexeu = 1;
}
static void vitTudoFocoTv(int r, int b) {
  (void)b;
  vitProjetar();
  if (!vitTemVerTudo(r)) return;
  tabFocus = 0; vitFR = r; vitFC = vitColLemb[r] = vitLin[r].n; vitMexeu = 1;
}
static void vitRegistraAlvoTv(int r, int c, float left, float right,
                              float top, float bottom, float clipTopo) {
  if (right <= left || bottom <= top || top + (bottom - top) <= clipTopo || top >= NV_TELA_H) return;
  if (c == vitLin[r].n)
    ponteiro_alvo_faixa(left, top, right - left, bottom - top,
                        clipTopo, NV_TELA_H, vitTudoFocoTv, NULL, r, 0);
  else
    ponteiro_alvo_faixa(left, top, right - left, bottom - top,
                        clipTopo, NV_TELA_H, vitFocoTv, NULL, r * VIT_ITENS + c, 0);
}
#ifdef NV_TOUCH_UI
static int toqueVitrineRolar(const PonteiroRolagem *e) {
  if (!vitToqueDono() || !vitPonteiroPronto) return 0;
  if (e->fase == PONT_ROL_INICIO) {
    vitToqueLinha = -1;
    if (e->eixoY) {
      if (!toquerol_evento(&vitToqueY, e)) return 0;
      vitScrollV = 0.0f;
    } else {
      for (int r = 0; r < vitN; r++)
        if (toquerol_evento(&vitToqueX[r], e)) {
          vitToqueLinha = vitFR = r; vitFC = vitColLemb[r]; vitSv[r] = 0.0f; break;
        }
      if (vitToqueLinha < 0) return 0;
    }
    tabFocus = 0; vitMexeu = 1;
    vitToqueGeracao = vitPonteiroGeracao; ctxhold_cancelar(&hold);
    return 1;
  }
  if (vitToqueGeracao != vitPonteiroGeracao) return 0;
  ToqueRolagem *rol = e->eixoY ? &vitToqueY :
    vitToqueLinha >= 0 && vitToqueLinha < vitN ? &vitToqueX[vitToqueLinha] : NULL;
  if (!rol) return 0;
  int ret = toquerol_evento(rol, e);
  if (e->fase == PONT_ROL_FIM || e->fase == PONT_ROL_CANCELAR) vitToqueLinha = -1;
  return ret;
}
static void toqueVitrineRetomarFoco(void) {
  if (!vitToqueDono()) return;
  float w, h, passo, rot;
  home_vitrine_medida(&w, &h, &passo, &rot, vitRedonda());
  if (vitToqueY.livre) {
    float topo = vitTopo(), limite = vitCorteTopo(topo);
    float melhor = 1e9f, centro = (limite + NV_TELA_H) * .5f;
    for (int r = 0; r < vitN; r++) if (vitLin[r].n > 0) {
      float d = fabsf(topo + r * vitPasso() - vitScroll + VIT_TITULO_H + h * .5f - centro);
      if (d < melhor) { melhor = d; vitFR = r; vitFC = vitColLemb[r]; tabFocus = 0; }
    }
  }
  for (int r = 0; r < vitN; r++) {
    if (vitToqueX[r].livre && vitLin[r].n > 0) {
      int c = (int)((vitSx[r] + (NV_TELA_W - vtInicio()) * .35f) / passo);
      vitColLemb[r] = c < 0 ? 0 : c < vitColunas(r) ? c : vitColunas(r) - 1;
      if (vitFR == r) vitFC = vitColLemb[r];
    }
    toquerol_limpar(&vitToqueX[r]);
  }
  toquerol_limpar(&vitToqueY); vitToqueLinha = -1;

}
#endif
#ifdef NV_TOUCH_UI
static float toqueVertudoMax(void) {
  if (vtB8Ativo()) {
    float esc = 1.0f / gfx_escala_txt();
    return fmaxf(0.0f, vtB8GradeY() + celFim + 56.0f * esc - VT_B8_CORTE_Y * esc);
  }
  return fmaxf(0.0f, VT_TOPO + celFim + VT_GAP_Y - NV_TELA_H + 120.0f);
}
static int toqueVertudoRolar(const PonteiroRolagem *e) {
  if (!layout_rolagem_livre()) { toqueLivre = toqueNasAbas = 0; return 0; }
  float escala = vtEscala();
  if (e->fase == PONT_ROL_INICIO) {
    toqueNasAbas = 0;
    if (toquerol_evento(&toqueAbas, e)) { toqueNasAbas = 1; ctxhold_cancelar(&hold); return 1; }
    float x = e->x / escala, y = e->y / escala;
    float xMin = vtB8Ativo() ? vtB8X0() : vtInicio();
    float xMax = vtB8Ativo() ? vtB8PanRect().x : (vtTelefone() ? vtFim() : VT_PAN_X);
    float yMin = vtB8Ativo() ? vtB8GradeY() - 24.0f : VT_TOPO - 12.0f;
    if (!e->eixoY || x < xMin || x >= xMax || y < yMin || y >= NV_TELA_H || nItens() < 1) return 0;
    toqueLivre = 1; velY = 0.0f; ctxhold_cancelar(&hold);
    return 1;
  }
  if (toqueNasAbas) return toquerol_evento(&toqueAbas, e);
  if (e->fase == PONT_ROL_MOVER || e->fase == PONT_ROL_INERCIA) {
    float antes = scrollY;
    float topo = vtB8Ativo() ? vtB8GradeY() : VT_TOPO;
    scrollY = layout_scroll_delta(scrollY, e->delta / escala, 0.0f, toqueVertudoMax());
    if (scrollY + NV_TELA_H >= topo + celFim - 2.0f * (VT_CARD_H + VT_GAP_Y)) desc_vertudo_mais();
    return fabsf(scrollY - antes) > 0.001f;
  }
  return 1;
}
static void toqueVertudoRetomarFoco(void) {
  if (layout_rolagem_livre() && toqueLivre && nItens() > 0) {
    float topo = vtB8Ativo() ? vtB8GradeY() : VT_TOPO;
    float alvo = scrollY + NV_TELA_H * 0.30f - topo, distancia = 1e9f;
    int coluna = celCol[foco];
    for (int i = 0; i < celN; i++) {
      float d = fabsf(celY[i] - alvo);
      if (d < distancia || (d == distancia && celCol[i] == coluna)) {
        distancia = d; foco = i;
      }
    }
    tabFocus = 0; panAcaoFoco = 0;
  }
  toqueLivre = 0;
}
#endif

void vertudo_evento(const SDL_Event *e) {
  int n, k;
  pedRelogio = 0;
  if (!aberta) return;
  if (vitTudo && !nv_perfil_sessao_atual(vitSessao)) { vitTudo = 0; vitCancelar(); pastaFechar(); aberta = 0; vtLimparReproduzirPendente(); return; }
  n = nItens();
  // O OK que abriu a grade termina aqui, sem ativar seu primeiro cartaz.
  if (vitTudoTecla && (e->type == SDL_KEYDOWN || e->type == SDL_KEYUP) &&
      e->key.keysym.sym == vitTudoTecla) {
    if (e->type == SDL_KEYUP) vitTudoTecla = 0;
    return;
  }
  if (lay != VT_LAY_VITRINE) n = atualizarGrade();
#ifdef NV_TOUCH_UI
  if (toquerol_navegacao(e)) toquerol_limpar(&toqueAbas);
  if (e->type == SDL_KEYDOWN) {
    if (lay == VT_LAY_VITRINE) toqueVitrineRetomarFoco();
    else toqueVertudoRetomarFoco();
  }
#endif
  if (lay != VT_LAY_VITRINE) lembrarFoco();
  switch (ctxhold_evento(&hold, e, celulaAceitaMenu())) {
    case CTXH_LONGO: if (!menuNoFocado()) abrirFocado(); return;
    case CTXH_CONSUMIDO: return;
    case CTXH_TOQUE: abrirFocado(); return;
    default: break;
  }
  if (e->type != SDL_KEYDOWN) return;
  k = e->key.keysym.sym;
  if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE ||
      e->key.keysym.scancode == NV_SCANCODE_BACK) {
    if (servidorAtivo && strcmp(catalogId, servidorRaiz)) {
      snprintf(servidorFontes[source].catId, sizeof servidorFontes[source].catId, "%s", servidorRaiz);
      openSource(); return;
    }
    if (ddAberto) { ddAberto = 0; return; }
    if (exibAberta) { exibAberta = 0; return; }
    if (vitVoltarTudo()) return;
    panAcaoFoco = 0; panAcao = 0;
    vitCancelar(); pastaFechar(); aberta = 0; vtLimparReproduzirPendente(); return;
  }
  if (panAcaoFoco && (!vtB8Ativo() || n < 1)) { panAcaoFoco = 0; panAcao = 0; }
  if (panAcaoFoco) {
    if (k == SDLK_LEFT) {
      if (panAcao > 0) panAcao--;
      else panAcaoFoco = 0;
    } else if (k == SDLK_RIGHT) {
      if (panAcao + 1 < VT_PAN_ACOES_N) panAcao++;
      else movfoco_borda(&panMov, 1);
    } else if ((k == SDLK_RETURN || k == SDLK_KP_ENTER) && !e->key.repeat) {
      if (panAcao == VT_PAN_ACAO_PLAY) reproduzirFocado();
      else if (panAcao == VT_PAN_ACAO_DETALHES) abrirFocado();
      else if (panAcao == VT_PAN_ACAO_SALVAR) alternarSalvoFocado();
    }
    return;
  }
  if (servidorAtivo && tabFocus == 2) {
    if (k == SDLK_LEFT || k == SDLK_RIGHT) {
      int total = desc_vertudo_servidor_total(), passo = k == SDLK_LEFT ? -1 : 1, antes = servidorControle;
      for (int i = servidorControle + passo; i >= 0 && i < SRV_CONTROLES; i += passo) {
        if (servidorControleDisponivel(i, total)) { servidorControle = i; break; }
      }
      if (servidorControle == antes) vtBateX((float)passo);
    }
    if (k == SDLK_UP) tabFocus = 1;
    if (k == SDLK_DOWN) tabFocus = 0;
    if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
      if (servidorControle >= SRV_ANTERIOR) {
        if (!e->key.repeat) servidorMudarPagina(servidorControle);
        return;
      }
      if (servidorControle == SRV_FILTRAR) servidorFiltro = (servidorFiltro + 1) % 6;
      else if (servidorControle == SRV_ORDENAR) servidorOrdem = (servidorOrdem + 1) % 4;
      else servidorGenero = (servidorGenero + 1) % (servidorGeneroN + 1);
      servidorLidos = -1; foco = 0; scrollY = 0;
      if (servidorControle != SRV_FILTRAR) { servidorInicio = 0; carregarFonte(); }
      servidorOrdenar();
    }
    return;
  }
  if (genTem() && tabFocus == 3) {
    if (k == SDLK_UP) {
      if (collection) { tabFocus = 1; tabCursor = cursorInicial(); }
      else if (ajustes_menu_topo()) pedMenu = 1;
      else pedRelogio = 1;
    }
    if (k == SDLK_DOWN && (n > 0 || temMaisVistos())) tabFocus = 0;
    if (k == SDLK_LEFT) {
      int lo = genTemCustom ? -2 : (genObrigatorio ? 0 : -1);
      if (genSel <= lo) pedMenu = 1;
      else { genSel = genProximoSel(genSel, -1); genPend = 1; genPendEm = SDL_GetTicks() + 140; }
    }
    if (k == SDLK_RIGHT) {
      genSel = genProximoSel(genSel, 1);
      genPend = 1; genPendEm = SDL_GetTicks() + 140;
    }
    if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
      if (genPend) genAplicar(genSel);
      else genAplicar(genProximoSel(genSel, 1));
    }
    return;
  }
  if (n > VT_UI_MAX) n = VT_UI_MAX;
  exibAberta = exibAberta && tabFocus && tabCursor == cabN();   // o ponteiro tirou o foco
  if (exibAberta) {   // o trilho aberto fica com as setas ate escolher ou sair
    if (k == SDLK_RIGHT) { if (exibCursor + 1 < (int)sizeof LAY_CICLO) exibCursor++; else vtBateX(1.0f); return; }
    if (k == SDLK_LEFT && exibCursor > 0) { exibCursor--; return; }
    exibAberta = 0;
    if (k == SDLK_RETURN || k == SDLK_KP_ENTER) { escolherExibicao(LAY_CICLO[exibCursor]); return; }
  }
  if (lay == VT_LAY_VITRINE) { vitEvento(k); return; }
  // #414: OK on the current catalog retries even while the header has focus.
  // Other tabs, the layout button and the Menu selector (menuOk) keep theirs.
  if ((k == SDLK_RETURN || k == SDLK_KP_ENTER) && desc_vertudo_erro() &&
      ((!n && (!collection || !tabFocus || (vtDirAtivo() && dirCur != DIR_EXIB))) || (collection && tabFocus && estiloAbas() != VT_AB_MENU && tabCursor < cabN() && tabCursor == cursorInicial()))) {
    desc_vertudo_mais(); return;
  }
  if (vtDirAtivo() && tabFocus == 1) {
    const int ini = dirSeguinte >= 0 ? DIR_SEGUIR : DIR_LINHA;
    if (dirCur < ini) dirCur = ini;
    if (k == SDLK_LEFT) {
      if (dirCur > DIR_LINHA) dirCur--;
      else pedMenu = 1;
    } else if (k == SDLK_RIGHT) {
      if (dirCur >= DIR_LINHA && dirCur < DIR_EXIB) dirCur++;
      else vtBateX(1.0f);
    } else if (k == SDLK_UP) {
      if (dirCur > ini && ini == DIR_SEGUIR) dirCur = DIR_SEGUIR;
      else if (ajustes_menu_topo()) pedMenu = 1;
      else pedRelogio = 1;
    } else if (k == SDLK_DOWN) {
      if (dirCur == DIR_SEGUIR) dirCur = lay == VT_LAY_LINHA ? DIR_LINHA : DIR_GRADE;
      else if (n > 0) tabFocus = 0;
    } else if ((k == SDLK_RETURN || k == SDLK_KP_ENTER) && !e->key.repeat) vtDirOk();
    return;
  }
  if(collection&&tabFocus==1) {
    int na = cabN(), est = estiloAbas();
    if(ddAberto) { ddEvento(k); return; }
    if(k==SDLK_LEFT) {
      if(tabCursor==na && tabAntesExib>=0 && tabAntesExib<na) { tabCursor=tabAntesExib; tabAntesExib=-1; }
      else if(tabCursor>0) { tabCursor--; tabAntesExib=-1; }
      else pedMenu=1;
    }
    if(k==SDLK_UP) {
      if(tabCursor<na && na>0) { tabAntesExib=tabCursor; tabCursor=na; }
      else if(ajustes_menu_topo()) pedMenu=1;
      else pedRelogio=1;
    }
    if(k==SDLK_RIGHT&&tabCursor<na+(nAbas()>0)) {
      if(tabCursor+1==na) tabAntesExib=tabCursor;
      tabCursor++;   // o estilo so com abas
    } else if (k == SDLK_RIGHT) vtBateX(1.0f);
    // Paginas: a seta ja troca de pagina (o deslize e o feedback).
    if((k==SDLK_LEFT||k==SDLK_RIGHT)&&est==VT_AB_PAGINAS&&tabCursor<na&&tabCursor!=source)irPagina(tabCursor);
    if(k==SDLK_RETURN||k==SDLK_KP_ENTER) {
      if(tabCursor>na) alternarEstiloAbas();
      else if(tabCursor==na) {
        abrirSeletor();
      } else if(est==VT_AB_MENU) menuOk();
      else if(est==VT_AB_PAGINAS) {
        // Um clique numa seta/ponto so move o cursor; o OK que o segue troca.
        if(tabCursor!=source)irPagina(tabCursor); else if(n>0||temMaisVistos()) tabFocus=0;
      } else if(tabCursor==source && !servidorAtivo) {
        if(n>0||temMaisVistos()) tabFocus=0;
      } else {source=tabCursor; if (servidorAtivo) {
        snprintf(servidorFontes[source].catId, sizeof servidorFontes[source].catId, "%s", servidorChaves[source]);
        snprintf(servidorRaiz, sizeof servidorRaiz, "%s", servidorChaves[source]); servidorFiltro = 0;
      } openSource();tabFocus=0;}
    }
    if(k==SDLK_DOWN) {
      if(tabCursor>=na && na>0 && tabAntesExib>=0 && tabAntesExib<na) { tabCursor=tabAntesExib; tabAntesExib=-1; return; }
      if(n>0||temMaisVistos()||servidorAtivo||genTem())
        tabFocus=servidorAtivo?2:genTem()?3:0;
    }
    return;
  }
  if (precisaMontar(n)) montar(n);
  if (k == SDLK_UP && (collection || genTem()) && (n < 1 || celLin[foco] == 0)) {
    tabFocus = servidorAtivo ? 2 : genTem() ? 3 : 1;
    tabCursor = cursorInicial();
    dirCur = lay == VT_LAY_LINHA ? DIR_LINHA : DIR_GRADE;
    return;
  }
  if (!n && (k==SDLK_RETURN||k==SDLK_KP_ENTER) && desc_vertudo_erro()) { desc_vertudo_mais(); return; }
  if (n && foco == n - 1 && desc_vertudo_erro() && (k == SDLK_RIGHT || k == SDLK_DOWN)) {
    desc_vertudo_mais(); return;
  }
  if ((k == SDLK_RETURN || k == SDLK_KP_ENTER) && !e->key.repeat && temMaisVistos()) {
    carregarMaisVistos(0, 0); return;
  }
  // Cinema B: «Carregar mais» no fim da grade. ↑ volta a ultima linha; OK pede
  // a proxima pagina e o foco desce ao primeiro titulo novo quando chega.
  if (vtCb && vtCbMais) {
    if (k == SDLK_UP) vtCbMais = 0;
    else if ((k == SDLK_RETURN || k == SDLK_KP_ENTER) && !desc_vertudo_carregando()) {
      vtCbMaisN = n; desc_vertudo_mais();
    } else if (k == SDLK_LEFT || k == SDLK_RIGHT) vtBateX(k == SDLK_RIGHT ? 1.0f : -1.0f);
    else if (k == SDLK_DOWN) anim_borda_bater(&vtBordaY, 1.0f);
    return;
  }
  // ESQUERDA no primeiro item de uma linha: a barra lateral (ver pedMenu).
  // No Cinema B a grade vive sobre Detalhes: a borda so segura o foco.
  if (k == SDLK_LEFT && (n < 1 || foco == 0 || celLin[foco - 1] != celLin[foco])) { if (!vtCb) pedMenu = 1; else vtBateX(-1.0f); return; }
  if (n < 1) { if (k == SDLK_UP) { if (ajustes_menu_topo()) pedMenu = 1; else pedRelogio = 1; } return; }
  {
    int focoAntes = foco;
    if (k == SDLK_RIGHT) {
      if (vtB8Ativo()) {
        if (foco + 1 < n && celLin[foco + 1] == celLin[foco]) foco++;
        else if (vtCb) { vtBateX(1.0f); return; }
        else { panAcaoFoco = 1; panAcao = VT_PAN_ACAO_PLAY; return; }
      } else if (foco + 1 < n) foco++;
      else if (desc_vertudo_fim() || desc_vertudo_erro()) vtBateX(1.0f);
    } else if (k == SDLK_LEFT) {
      foco--;
    } else if (k == SDLK_DOWN && (lay == VT_LAY_FLUXO || (vtDirAtivo() && vizinhoNaLinha(n, celLin[foco] + 1) < 0))) {
      anim_borda_bater(&vtBordaY, 1.0f);
      return;
    } else if (k == SDLK_DOWN) {
      int v = vizinhoNaLinha(n, celLin[foco] + 1);
      if (v < 0 && servidorAtivo && !e->key.repeat && desc_vertudo_fim() &&
          servidorControleDisponivel(SRV_SEGUINTE, desc_vertudo_servidor_total())) {
        tabFocus = 2; servidorControle = SRV_SEGUINTE; return;
      }
      if (vtB8Ativo()) {
        if (v >= 0) foco = v;
        else if (vtCb && !desc_vertudo_fim() && !desc_vertudo_erro()) { vtCbMais = 1; return; }
      } else {
        foco = v >= 0 ? v : n - 1;
      }
      if (v < 0 && foco == focoAntes) vtBateY(1.0f);
    } else if (k == SDLK_UP) {
      int v = vizinhoNaLinha(n, celLin[foco] - 1);
      if (v >= 0) foco = v;
      else if (genTem()) { tabFocus = 3; }
      else if (ajustes_menu_topo()) pedMenu = 1;
      else pedRelogio = 1;
    } else if ((k == SDLK_RETURN || k == SDLK_KP_ENTER) && (!servidorAtivo || !e->key.repeat)) {
      abrirFocado();
    }
    if (foco != focoAntes) vtPainelInvalidarPedido();
  }
  lembrarFoco();
  // Chegando perto do fim, pede a proxima pagina. Antes de o dono ver o vazio,
  // e nao quando ele ja esta olhando para ele.
  if (vitTudo && vitTudoFiltro) vitTudoAvancar(n);
  else if (!vtCb && !semFonte && vertudo_quer_mais(ordenaPorAno(), n, foco, 600, desc_vertudo_carregando(),
                        desc_vertudo_fim(), desc_vertudo_erro())) desc_vertudo_mais();
}

// TETO DO SCROLL PARA A LINHA EM FOCO (vertudo_atualizar): o maior scroll
// que mantem o TOPO do cartaz focado inteiro abaixo do recorte do cabecalho
// (VT_TOPO - 12), com folga para tudo o que o foco puxa para fora da caixa
// (focoprof.h). Linha 0 devolve negativo — scroll zero, cartaz colado no VT_TOPO.
static float tetoScrollFoco(float celY, float celH) {
  return celY + 12.0f - (celH * FOCO_ZOOM * 0.5f + NV_ANEL_FOCO);
}

static int abaEmFoco(int i) { return collection && tabFocus == 1 && i == tabCursor && i < cabN(); }
static int generoEmFoco(void) { return genTem() && tabFocus == 3; }
static int servidorEmFoco(int i) { return servidorAtivo && tabFocus == 2 && servidorControle == i; }

void vertudo_atualizar(float dt, Uint32 agora) {
  vtCbT += dt;
  vitManualLiberarSlot();
#ifdef NV_TOUCH_UI
  if (!layout_rolagem_livre()) toqueLivre = toqueNasAbas = 0;
#endif
  float alvo, maxY;
  anim = fusao_mola(anim, aberta ? 1.0f : 0.0f, dt, NV_MOLA_TELA);
  if (!aberta) { ctxhold_cancelar(&hold); return; }
  anim_borda_passo(&vtBordaX, dt, ajustes_animacoes_reduzidas());
  anim_borda_passo(&vtBordaY, dt, ajustes_animacoes_reduzidas());
  vtRepouso = ajustes_animacoes_reduzidas() ? (tabFocus ? 0.0f : 1.0f)
                                            : anim_mola(vtRepouso, tabFocus ? 0.0f : 1.0f, dt, NV_MOLA_FOCO);
  if (vitTudo && !nv_perfil_sessao_atual(vitSessao)) { vitTudo = 0; vitCancelar(); pastaFechar(); aberta = 0; vtLimparReproduzirPendente(); return; }
  servidorOrdenar();
  if (servidorAtivo && servidorN < 10 && !desc_vertudo_fim() && !desc_vertudo_erro())
    desc_vertudo_mais();
  int n = lay == VT_LAY_VITRINE ? nItens() : atualizarGrade();
  // SEGUROU OK NUM CARTAO ATE O LIMIAR: o menu do cartaz, com o dedo ainda no
  // botao (ctxlista.h).
  if (ctxhold_passo(&hold, agora, 1) && menuNoFocado()) ctxhold_cancelar(&hold);
  if (n > VT_UI_MAX) n = VT_UI_MAX;
  vitTudoAvancar(n);
  // Tela cronologica pede todas as paginas sem esperar o foco descer.
  // Sem fonte, a pagina seguinte seria a da colecao anterior.
  if (!(vitTudo && vitTudoFiltro) && !semFonte && ordenaPorAno() && vertudo_quer_mais(1, n, foco, VT_UI_MAX + 1, desc_vertudo_carregando(),
                                          desc_vertudo_fim(), desc_vertudo_erro()))
    desc_vertudo_mais();
  // A SONDA PODE CHEGAR DEPOIS DA TELA. Enquanto a fonte nao tem endereco,
  // reconferir por quadro custa uma varredura de poucas strings (addons_n e
  // dezenas, nao milhares) e SO acontece no estado de erro — assim a colecao se
  // preenche sozinha quando o manifesto responde, em vez de exigir sair e
  // entrar de novo.
  if (servidorAtivo && (!ajustes_jellyfin_ligado() || !servidores_conectado())) {
    pastaFechar(); aberta = 0;
  vtLimparReproduzirPendente();
    return;
  }
  if (genPend && (Sint32)(agora - genPendEm) >= 0) {
    genPend = 0;
    genAplicar(genSel);
  }
  if (!genAtivo && !servidorAtivo && lay != VT_LAY_VITRINE) {
    if (collection) genCarregar(fonteAtual());
    else if (vtBase[0]) genCarregarBase(vtBase, vtTipo, catalogId, "");
    if (genAtivo && genObrigatorio) carregarFonte();
  }
  if (semFonte && collection && lay != VT_LAY_VITRINE) {
    const ColSource *s = fonteAtual();
    if (baseDaFonte(s)[0]) openSource();
  }
  for (int i = 0; i < COL_SOURCE_MAX; i++)
    tabAnim[i] = foco_vivo(tabAnim, i, abaEmFoco(i));
  pillAnim = anim_mola(pillAnim, collection && tabFocus == 1 && tabCursor == cabN() &&
                                 (!vtDirAtivo() || dirCur == DIR_EXIB) ? 1.0f : 0.0f, dt, NV_MOLA_FOCO);
  genAnim = foco_vivo(&genAnim, 0, generoEmFoco());
  for (int i = 0; i < SRV_CONTROLES; i++)
    servidorControleAnim[i] = foco_vivo(servidorControleAnim, i, servidorEmFoco(i));
  if (!tabFocus) ddAberto = 0;
  // A lista suspensa e uma folha; o trilho de exibicoes e um icone que abre o rotulo.
  ddAnim = ddAberto ? mov_mola_assenta(&ddAnimV, ddAnim, 1.0f, dt, MOV_FOLHA)
                    : mov_mola_assenta(&ddAnimV, ddAnim, 0.0f, dt, MOV_SAIR);
  exibAbre = exibAberta && tabFocus && tabCursor == cabN() && !vtTelefone()
               ? mov_mola_assenta(&exibAbreV, exibAbre, 1.0f, dt, MOV_ROTULO)
               : mov_mola_assenta(&exibAbreV, exibAbre, 0.0f, dt, MOV_SAIR);
  pgSlide = anim_mola2(&pgSlideV, pgSlide, 0.0f, dt, NV_MOLA2_SCROLL);
  if (lay == VT_LAY_VITRINE) { vitAtualizar(dt, agora); return; }
  n = atualizarGrade();
  if ((lay == VT_LAY_LINHA || vtDirAtivo()) && celN > 0) {
    float alvoP = celY[foco < celN ? foco : celN - 1] + VT_TL_PONTO;
    for (int i = 0; i < celN; i++) {
      float alvoF = i == foco && !tabFocus ? 1.0f : 0.0f;
      tlFoco[i] = anim_mola(tlFoco[i], alvoF, dt, NV_MOLA_FOCO);
    }
    tlProg = tlProg < 0.0f ? alvoP : anim_mola(tlProg, alvoP, dt, NV_MOLA_FOCO);
  }
  // A FAIXA E ROLAGEM, nao foco: parte do repouso, na mola das fileiras. Com a seta presa
  // o foco foge mais de um titulo e a mola aperta (ate o dobro) para nao ficar para tras.
  if (lay == VT_LAY_FLUXO && celN > 0) {
    if (fluxoPos < 0.0f) { fluxoPos = (float)foco; fluxoV = 0.0f; }
    else fluxoPos = anim_mola2(&fluxoV, fluxoPos, (float)foco, dt,
                               NV_MOLA2_SCROLL * anim_clamp(fabsf((float)foco - fluxoPos), 1.0f, 2.0f));
  }
  if ((lay == VT_LAY_SAGA || listaDePessoa()) && n <= 200 && (Sint32)(agora - vistosEm) > 1500)
    { contarVistos(n); vistosEm = agora; }
  // Mira a linha focada a 30% da altura util, como o resto do app faz.
  if (vtDirAtivo()) {
    // Tudo visto, lista vazia, sem fonte ou erro: sem "A seguir" o foco pousa no segmento
    // da exibicao, em vez de ficar num botao que nao existe.
    if (dirCur == DIR_SEGUIR && dirSeguinte < 0 && (n > 0 || semFonte || desc_vertudo_erro() || desc_vertudo_fim()))
      dirCur = lay == VT_LAY_LINHA ? DIR_LINHA : DIR_GRADE;
    const float e = vtB8Esc(), util = NV_TELA_W - vtDirX() - 60.0f * e;
    float ax = 0.0f, mx = n ? celX[lay == VT_LAY_LINHA ? n - 1 : 0] + VT_DIR_CARD_W * e - util : 0.0f;
    alvo = n && !tabFocus ? celY[foco] : 0.0f;
    maxY = VT_DIR_TOPO * e + celFim + 90.0f * e - NV_TELA_H;
    // A fileira anda quando o foco passa da quinta coluna, para sobrar o que vem.
    if (n && lay == VT_LAY_LINHA && !tabFocus) ax = celX[foco] - 4.0f * VT_DIR_PASSO_X * e;
    if (ax > mx) ax = mx;
    if (ax < 0.0f) ax = 0.0f;
    dirRol = anim_mola2(&dirVel, dirRol, ax, dt, NV_MOLA2_SCROLL);
    for (int i = 0; i < DIR_N; i++) {
      dirAnim[i] = foco_vivo(dirAnim, i, tabFocus == 1 && dirCur == i);
    }
  } else if (vtB8Ativo()) {
    float esc = 1.0f / gfx_escala_txt();
    float topo = vtB8GradeY();
    alvo = (n && celN > 0 && celLin[foco] > 0) ? topo + celY[foco] - 320.0f * esc : 0.0f;
    if (tabFocus) alvo = 0.0f;
    if (n && celN > 0 && foco >= 0 && foco < celN) {
      float teto = tetoScrollFoco(celY[foco], celH[foco]);
      if (alvo > teto) alvo = teto;
    }
    maxY = topo + celFim + 56.0f * esc - VT_B8_CORTE_Y * esc;
    if (vtCb) {
      // A cápsula «Carregar mais» abaixo da ultima linha entra na rolagem.
      if (!desc_vertudo_fim() && n > 0) maxY += 190.0f * esc;
      if (vtCbMais) alvo = maxY;
      // A pagina nova chegou: o foco vai ao primeiro titulo dela.
      if (vtCbMaisN > 0 && n > vtCbMaisN) { foco = vtCbMaisN; vtCbMais = 0; vtCbMaisN = 0; }
      if (vtCbMais && desc_vertudo_fim()) vtCbMais = 0;
    }
  } else {
    alvo = n ? VT_TOPO + celY[foco] - NV_TELA_H * 0.30f : 0.0f;
    // Decadas: o primeiro cartaz de uma secao leva o cabecalho junto.
    // Saga: a trilha de capitulos fica acima da linha e entra junto.
    if (lay == VT_LAY_SAGA) alvo -= VT_SAGA_TRILHA;
    if (lay == VT_LAY_DECADAS && n)
      for (int k = 0; k < decN; k++) if (decY[k] + VT_DEC_H == celY[foco]) { alvo -= VT_DEC_H; break; }
    if(tabFocus)alvo=0;
    // O CARTAZ EM FOCO NAO ENTRA POR BAIXO DO RECORTE DO CABECALHO. A mira em
    // 30% deixa o topo da linha focada a 4 px do corte (VT_TOPO - 12), e o que o
    // foco tem por fora da caixa — o crescimento de FOCO_ZOOM ou o anel de
    // NV_ANEL_FOCO (focoprof.h) — era cortado no topo (dono, 14/10: "quando ta
    // focado, fica cortado no top"). O teto garante a folga; a Home resolve o
    // mesmo problema mantendo a fileira em foco sempre no mesmo Y, abaixo do
    // corte dela.
    if (n && celN > 0 && foco >= 0 && foco < celN) { float teto = tetoScrollFoco(celY[foco], celH[foco]);
      if (alvo > teto) alvo = teto; }
    maxY = VT_TOPO + celFim + VT_GAP_Y - NV_TELA_H + 120.0f;
  }
  if (maxY < 0.0f) maxY = 0.0f;
  if (alvo < 0.0f) alvo = 0.0f;
  if (alvo > maxY) alvo = maxY;
#ifdef NV_TOUCH_UI
  if (toqueLivre) scrollY = layout_scroll_assentar(scrollY, 0.0f, maxY, dt);
  else
#endif
    scrollY = anim_mola2(&velY, scrollY, alvo, dt, NV_MOLA2_SCROLL);
  if (vtB8Ativo() && !vtCb) vtPainelSincronizar(agora);
}

// PAINEL DA DIREITA: o que a grade sozinha nao diz — sinopse, generos, nota.
//
// Sem ele o dono ve 50 cartazes e nenhuma informacao; era o que faltava para a
// tela deixar de ser so uma parede de imagens.
//
// FICHA DIAGRAMADA (dono, 13/10: "na lateral nao colocar o poster de novo,
// vamos colocar mais informacoes sobre o titulo"). So a Grade (a exibicao de
// cartazes), o Cover Flow, o Ranking e as Decadas dispensam o cartaz lateral,
// porque la o cartaz ja esta na celula grande — Decadas vale para o streaming
// tambem, a mesma tela (dono, 14/10: "no modo ranking dos streaming ainda ta
// mostrando o poster, tem que tirar, decades tb"); nas outras o cartaz fica.
// Com o cartaz na ficha, a LOGO tambem nao entra: so o nome escrito (dono,
// 14/10: "quando tem poster nas infos nao colocar a logo"). Ordem:
// logo/titulo, ano e
// duracao com a classificacao, generos, notas, sinopse e, quando o catalogo ja
// os trouxe,
// direcao e elenco. Nada aqui pede rede: e so o que o CatItem tem.
static int painelComCartaz(void) {
  return lay != VT_LAY_GRADE && lay != VT_LAY_FLUXO && lay != VT_LAY_RANKING &&
         lay != VT_LAY_DECADAS;
}
static float painelCredito(const char *rot, const char *val, float y, float a) {
  TxtLinha r = txt_linha(TXT_MINI, rot, 160, 168, 182, 255);
  txt_desenhar_alpha(r, VT_PAN_X, y, a);
  y += r.h + 4.0f;
  return y + txt_bloco_corta(TXT_DET_META2, val, 226, 230, 238, VT_PAN_X, y, VT_PAN_W, 30.0f, a, 2) + 14.0f;
}
static void painel(float a) {
  CatItem it;
  // A base fica a mesma distancia da borda que a direita (a da ilha).
  float y = VT_PAN_Y, base = NV_TELA_H - NV_ILHA_MARGEM_D;
  int cartaz = painelComCartaz();
  char elenco[200] = "";
  if (!viewItem(foco, &it)) return;

  if (cartaz) {
    // Mantém a geometria 2:3 mesmo sem arte para não deslocar os metadados.
    GfxRect r = { VT_PAN_X, y, VT_PAN_ART_W, VT_PAN_ART_H };
    const char *arte = posterprov_card_addon(it.origem, it.imdb, it.tmdb, it.tipo,
                                              it.poster[0] ? it.poster : it.backdrop);
    float raio = ajustes_raio_poster_px() / VT_PAN_ART_H;   // o raio de cartaz do app
    GLuint t = arte[0] ? tex_obter_larg(arte, VT_PAN_ART_W) : 0;
    gfx_cor(r, raio, 1, 1, 1, 0.05f * a);
    if (t) {
      gfx_tex_aspect_atual = tex_aspecto(arte);
      gfx_rect(r, t, GFX_CARD, 0, 0, 0, raio, 0, 0, 0, a);
      gfx_tex_aspect_atual = 0.0f;
    } else {
      TxtLinha falta = txt_linha_corta(servidorAtivo ? TXT_V2_24 : TXT_HERO_META, "Sem pôster", 185, 191, 204, 255, r.w-24);
      txt_desenhar_alpha(falta, r.x+(r.w-falta.w)*.5f, r.y+(r.h-falta.h)*.5f, a);
    }
    y += VT_PAN_ART_H + 20.0f;
  } else y += 8.0f;

  // LOGO so quando a ficha NAO tem o cartaz: com o poster ao lado o nome
  // escrito com a fonte da interface (dono, 14/10: "quando tem poster nas
  // infos nao colocar a logo"). Sem o cartaz ele cresce e e a ancora da ficha.
  { float maxW = VT_PAN_W, maxH = cartaz ? 82.0f : 128.0f;
    GLuint tl = !cartaz && it.logo[0] ? tex_obter_logo_larg(it.logo, maxW) : 0;
    float ap = tl ? tex_aspecto(it.logo) : 0.0f;
    if (tl && ap > 0.0f) {
      float wL = maxW, hL = wL / ap;
      if (hL > maxH) { hL = maxH; wL = hL * ap; }
      { GfxRect rl = { VT_PAN_X, y, wL, hL };
        GfxModo m = tex_marca_escura(it.logo) ? GFX_MARCA : GFX_TEXTO;
        gfx_tex_aspect_atual = 0.0f;
        gfx_rect(rl, tl, m, 0, 0, 0, 0.0f, 1, 1, 1, a); }
      y += hL + 16.0f;
    } else {
      // Titulo longo nao corta na 2a linha ("The Beat of the..."): desce um
      // degrau da escala e ganha a 3a.
      TxtEstilo es = cartaz ? TXT_HEADLINE : TXT_TITULO2;
      float ld = cartaz ? 38.0f : 58.0f;
      int nl = 2;
      if (txt_bloco(es, it.titulo, 0, 0, 0, 0, 0, VT_PAN_W, ld, 0.0f, 0) > 2.0f * ld + 1.0f) {
        es = cartaz ? TXT_CALLOUT : TXT_HEADLINE; ld = cartaz ? 34.0f : 44.0f; nl = 3; }
      y += txt_bloco_corta(es, it.titulo, 245, 245, 245, VT_PAN_X, y, VT_PAN_W, ld, a, nl) + 18.0f;
    } }

  // Ano · duracao (ou temporadas) e o selo da classificacao na mesma linha.
  { float x = VT_PAN_X;
    if (it.meta[0]) {
      TxtLinha t = txt_linha_corta(TXT_DET_META2, it.meta, 240, 241, 244, 255, VT_PAN_W - 90.0f);
      txt_desenhar_alpha(t, x, y + (BADGE_H - t.h) * 0.5f, a);
      x += t.w + 14.0f;
    }
    if (it.classificacao[0]) badge_desenhar(x, y, it.classificacao, BADGE_NEUTRO, a);
    if (it.meta[0] || it.classificacao[0]) y += BADGE_H + 12.0f; }
  if (it.genero[0])
    y += txt_bloco_corta(TXT_CAPTION, it.genero, 196, 205, 219, VT_PAN_X, y, VT_PAN_W, 28.0f, a * 0.9f, 2) + 14.0f;

  // Notas: IMDb (amarelo da marca) e os servicos onde o titulo esta.
  { int nota = imdbnota_obter(it.imdb, it.nota, !strcmp(it.tipo, "series"));
    float x = VT_PAN_X, w = badge_imdb(x, y, nota, 0, a);
    if (w > 0) x += w + 18.0f;
    w = badges_desenhar(badges_provedor(it.provNome), x, y, VT_PAN_X + VT_PAN_W - x, BADGE_H, a);
    if (x > VT_PAN_X || w > 0) y += BADGE_H + 20.0f; }

  // Os creditos ficam na base; a sinopse ocupa o que sobra entre os dois.
  for (int k = 0, m = 0; k < it.nElenco && k < 3; k++)
    if (it.elenco[k].nome[0])
      m += snprintf(elenco + m, sizeof elenco - (size_t)m, "%s%s", m ? ", " : "", it.elenco[k].nome);
  { float creditos = (it.direcao[0] ? 92.0f : 0.0f) + (elenco[0] ? 92.0f : 0.0f);
    if (it.sinopse[0]) {
      // Sem espaco para tudo, os creditos saem antes das tres linhas da sinopse.
      float ld = sinopse_entrelinha(TXT_DET_META2, 32.0f);
      int linhas = (int)((base - creditos - y) / ld), cabe = (int)((base - y - 12.0f) / ld);
      if (linhas < 3) linhas = cabe < 3 ? cabe : 3;
      if (linhas > (cartaz ? 6 : 9)) linhas = cartaz ? 6 : 9;
      if (linhas > 0) {
        y += 6.0f;
        y += txt_bloco_corta(sinopse_estilo(TXT_DET_META2), it.sinopse, 226, 229, 236,
                             VT_PAN_X, y, VT_PAN_W, ld, a * 0.9f, linhas) + 18.0f;
      }
    }
    if (it.direcao[0] && y + 70.0f <= base) y = painelCredito(i18n("Direção"), it.direcao, y, a);
    if (elenco[0] && y + 70.0f <= base) painelCredito(i18n("Elenco"), elenco, y, a); }
}
// FUNDO DA COLECAO: sempre Frost ou a arte borrada da pasta, nunca a arte crua
// ("em colecoes deixa o fundo sempre frost ou blur", 04/10/2026). Ajustes >
// Fundo = Frost fica Frost; senao a arte borrada (fundo.c), e sem a arte
// ainda cai no Frost. A arte de cabecalho (editorial) vem POR CIMA.
static void fundoColecao(float a) {
  GfxRect tela={0,0,NV_TELA_W,NV_TELA_H};
  GLuint t=0;
  const char *art=collection?(collection->editorial&&collection->detailHero[0]
                              ?collection->detailHero:col_banner(collection)):"";
  int modo=fundo_modo()==FUNDO_FROST?FUNDO_FROST:FUNDO_BORRADA;
  if(art&&art[0])t=tex_obter_hero(art);   /* a Borrada desfoca esta textura */
  if(modo==FUNDO_BORRADA&&!t)modo=FUNDO_FROST;
  fundo_desenhar_modo(modo,tela,0.0f,art,a);
}
static void themeBackground(float a) {
  fundoColecao(a);
  degradeMarca(a, NV_SHELF_TOP);
  if(collection) {
    if(collection->editorial) {
      GLuint art=tex_obter_hero(collection->detailHero);
      /* The content starts at 332; the separate detail illustration ends at 320. */
      float telaW = vtTelefone() ? NV_TELA_W : 1920.0f;
      GfxRect header={0,0,telaW,320};
      if(collection->editorial==2&&tex_aspecto(collection->detailHero)>0) {
        float aspect=tex_aspecto(collection->detailHero);
        header.w=fminf(telaW,header.h*aspect);header.h=header.w/aspect;
        header.x=telaW-header.w;
      }
      if(art)gfx_rect(header,art,collection->editorial==2?GFX_EDITORIAL:GFX_TEXTO,0,0,0,0,1,1,1,a);
      return;
    }
  }
}

// PONTEIRO (#99). As mesmas variaveis das setas: a aba sob o cursor ganha o
// cursor das abas, o cartaz ganha o foco da grade; o OK do clique segue o
// caminho de sempre (aba abre a fonte, cartaz abre o titulo ou, segurado, o
// menu do cartaz).
static void ponteiroAba(int i, int b) {
  (void)b;
  if (!collection || i < 0 || i >= collection->nSources) return;
#ifdef NV_TOUCH_UI
  toqueLivre = 0;
  toquerol_limpar(&toqueAbas);
#endif
  tabFocus = 1; tabCursor = i; panAcaoFoco = 0;
}
// Menu suspenso: um item da lista. O OK do clique escolhe (ddEvento).
static void ponteiroDd(int i, int b) {
  (void)b;
  tabFocus = 1; tabCursor = cabN() - 1; ddAberto = 1; ddCursor = i; panAcaoFoco = 0;
}
static void ponteiroCartaz(int i, int b) {
  (void)b;
  atualizarGrade();
  // O alvo foi registrado no ultimo desenho. Se a projecao mudou desde la,
  // este indice pertence a outro cartaz: o proximo quadro registra alvos novos.
  if (!gradePonteiroValido || gradePonteiroRevisao != gradeRevisao) return;
  if (i < 0 || i >= nItens()) return;
#ifdef NV_TOUCH_UI
  toqueLivre = 0;
#endif
  if (foco != i) vtPainelInvalidarPedido();
  tabFocus = 0; panAcaoFoco = 0; foco = i; ddAberto = 0;
  lembrarFoco();
  if (vitTudo && vitTudoFiltro) vitTudoAvancar(nItens());
  else if (foco >= nItens() - VT_COLS * 2) desc_vertudo_mais();
}

// Streaming com a lista pronta: a contagem e "organizado por servico" so
// poluiam o cabecalho sob o wordmark. Carregando/erro/sem fonte seguem falando.
static int legendaOculta(void) {
  return grupo("Streaming")&&nItens()>0&&!semFonte&&!desc_vertudo_erro();
}
#define VT_ABA_FADE 72.0f
// ROTULOS DAS ABAS, NA ORDEM DO CATALOGO (sources[0..n]). NOME DA ABA (01/10,
// pasta Netflix mostrava "streaming_netflix_movies · Movies"): o nome legivel
// da fonte (titulo da conta, senao o do manifesto — #76) e NUNCA o id cru.
// Sem nome, ou com o mesmo nome da pasta ("Netflix" na pasta Netflix), so o
// tipo: "Filmes" / "Séries". O tipo so acompanha quando duas abas teriam o
// mesmo texto.
static void abaRotulos(char rot[][180], int nAbas) {
  static char nomeAba[COL_SOURCE_MAX][128];
  if(nAbas>COL_SOURCE_MAX)nAbas=COL_SOURCE_MAX;
  for(int i=0;i<nAbas;i++) {
    const ColSource *s=&collection->sources[i];
    col_nome_fonte(s,desc_nome_catalogo(baseDaFonte(s),s->type,s->catId),nomeAba[i],sizeof nomeAba[i]);
    if(!strcasecmp(nomeAba[i],collection->title))nomeAba[i][0]=0;
  }
  for(int i=0;i<nAbas;i++) {
    const ColSource *s=&collection->sources[i];
    const char *tipo=i18n(!strcmp(s->type,"series")?"Séries":"Filmes");
    int repete=0;
    for(int j=0;j<nAbas&&nomeAba[i][0];j++) if(j!=i&&!strcmp(nomeAba[i],nomeAba[j]))repete=1;
    if(!nomeAba[i][0])snprintf(rot[i],180,"%s",tipo);
    else if(repete)snprintf(rot[i],180,"%s · %s",nomeAba[i],tipo);
    else snprintf(rot[i],180,"%s",nomeAba[i]);
  }
}
// A faixa rola o minimo para a aba alvo entrar inteira, fora da zona de
// esmaecimento. Voltando para as primeiras abas, se a alvo cabe inteira sem
// rolar, a fileira ENCONSTA NO LOGO (rol 0): o respiro fixo de antes escondia
// a primeira aba atras do esmaecimento e a fileira parecia comecar na segunda,
// desalinhada do cabecalho.
static float abaRolRecentrar(float rol,float ini,float fim,float fimMax,float W) {
  if(fim-rol>W-VT_ABA_FADE)rol=fim-(W-VT_ABA_FADE);
  if(ini-rol<VT_ABA_FADE)rol=fim<=W-VT_ABA_FADE?0.0f:fmaxf(0.0f,ini-VT_ABA_FADE);
  if(rol>fimMax)rol=fimMax;
  return rol<0?0:rol;
}
// Opacidade de uma aba perto das bordas da faixa: some antes de chegar no
// botao "Exibicao" (ou na borda esquerda rolada) em vez de ser cortada seco.
// O esmaecimento segue a borda que ENTRA/SAI: pela borda de dentro, uma aba
// pela metade na borda sumia INTEIRA — a primeira aba da Netflix rolava para
// tras do esmaecimento e a fileira parecia comecar na segunda.
static float abaFade(float x,float larg,float x0,float W,int maisEsq,int maisDir) {
  float f=1.0f;
  if(maisDir)f=fminf(f,(x0+W-x)/VT_ABA_FADE);
  if(maisEsq)f=fminf(f,(x+larg-x0)/VT_ABA_FADE);
  return f<0?0:f;
}

// --- ESTILO DAS ABAS: desenho (#205) -----------------------------------------
// Os tres estilos novos usam a mesma altura/linha das pilulas de sempre (Y=253,
// H=52) e as mesmas cores (corFocoFonte + tintas do tema), so mudam o arranjo.
#define VT_AB_Y 253.0f
#define VT_AB_H 52.0f
#define VT_AB_PAD 22.0f
// 0 = baixo, 1 = esquerda, 2 = direita; triangulo cheio feito de tiras.
static void abaSeta(float cx, float cy, int dir, float r, float g, float b, float a) {
  for (int k = 0; k < 5; k++) {
    float t = 10.0f - 2.0f * k;
    if (dir == 0) gfx_cor((GfxRect){cx - t * .5f, cy - 4.0f + 2.0f * k, t, 2}, 0, r, g, b, a);
    else gfx_cor((GfxRect){dir == 2 ? cx - 4.0f + 2.0f * k : cx + 2.0f - 2.0f * k, cy - t * .5f, 2, t}, 0, r, g, b, a);
  }
}
static float abaTexto(const char *s, float maxw) {
  return txt_linha_corta(TXT_HERO_META, s, 176, 176, 176, 255, maxw).w;
}
static void ponteiroCab(int i, int b) {
  (void)b;
#ifdef NV_TOUCH_UI
  toqueLivre = 0;
  toquerol_limpar(&toqueAbas);
#endif
  tabFocus = 1; tabCursor = i; panAcaoFoco = 0;
}
// Pilula de texto centrado: realce na cor do tema quando `sel`, vidro leve no
// resto; o foco (fa) acende por cima como nas abas de sempre.
static void abaPilula(GfxRect p, const char *s, int sel, float fa, float a, float tw) {
  if (sel) {
    float sr, sg, sb; corFocoFonte(&sr, &sg, &sb);
    gfx_cor(p, NV_RAIO_PILL, sr, sg, sb, a * (0.62f + 0.38f * fa));
  } else if (ajustes_vidro()) gfx_vidro_folha(p, NV_RAIO_PILL, a * (1 - fa));
  else gfx_cor(p, NV_RAIO_PILL, 1, 1, 1, .04f * a * (1 - fa));
  if (fa > .001f) focoAbaFonte(p, fa, a);
  TxtLinha t = txt_linha_corta(TXT_HERO_META, s, 255, 255, 255, 255, tw);
  vtTexto(t, p.x + (p.w - t.w) * .5f, p.y + (p.h - t.h) * .5f, vtTinta(sel ? ajustes_tinta_foco2() : 176, fa), a);
}

// MENU SUSPENSO: [Filmes] [Séries] [catalogo v] e a lista caindo do catalogo.
static void abasMenu(float x0, float W, char rot[][180], float a) {
  const float H = VT_AB_H, PAD = VT_AB_PAD, GAP = 12.0f, Y = vtAbasY(), SETA = 30.0f;
  int cat = cabN() - 1, tipos = doisTipos();
  float x = x0, catX = x0, catW = 0;
  for (int i = 0; i <= cat; i++) {
    int isCat = i == cat;
    const char *s = isCat ? rot[source] : i18n(i ? "Séries" : "Filmes");
    float tw = fminf(420.0f, W - PAD * 2 - (isCat ? SETA : 0));
    float w = abaTexto(s, tw) + PAD * 2 + (isCat ? SETA : 0);
    GfxRect p = {x, Y, w, H};
    int sel = !isCat && tipos && abaSerie(source) == i;
    ponteiro_alvo(p.x, p.y, p.w, p.h, ponteiroCab, NULL, i, 0);
    GfxTransforma tr = vtItem(tabAnim, i, p, abaEmFoco(i) && !ddAberto, vtEscalaChip(w, GAP));
    abaPilula(p, s, sel, tabAnim[i], a, tw);
    if (isCat) {
      float c = vtTinta(176, tabAnim[i]);
      abaSeta(p.x + p.w - PAD - 5.0f, p.y + H * .5f + ddAnim * -1.0f, 0, c, c, c, a);
      catX = p.x; catW = p.w;
    }
    gfx_transforma_por(tr);
    x += w + GAP;
  }
  ddMenuX = catX; ddMenuW = catW; ddMenuY = Y + H + 8.0f; ddAreaW = W;
}
static void abasMenuDropdown(float x0, float a) {
  if (ddAnim < .01f || !collection) return;
  static char rot[COL_SOURCE_MAX][180];
  int nAbasCnt = collection->nSources > COL_SOURCE_MAX ? COL_SOURCE_MAX : collection->nSources;
  int idx[COL_SOURCE_MAX], n = abasDoTipo(abaSerie(source), idx);
  if (!n) return;
  abaRotulos(rot, nAbasCnt);
  const float RH = VT_DD_RH, RPAD = 18.0f;
  float pw = ddMenuW, W = ddAreaW;
  for (int k = 0; k < n; k++) pw = fmaxf(pw, abaTexto(rot[idx[k]], 420.0f) + RPAD * 2);
  float px = ddMenuX, py = ddMenuY - (1.0f - ddAnim) * 10.0f;
  int vis, base = ddJanela(n, ddCursor, py, &vis);   // limitada, segue o foco
  float ph = vis * RH + 12.0f, aa = a * fminf(1.0f, ddAnim);
  if (px + pw > x0 + W) px = fmaxf(x0, x0 + W - pw);
  gfx_vidro_material((GfxRect){px, py, pw, ph}, 22.0f, GFX_VIDRO_DENS, aa);
  for (int k = base; k < base + vis; k++) {
    GfxRect row = {px + 6.0f, py + 6.0f + (k - base) * RH, pw - 12.0f, RH};
    int atual = idx[k] == source;
    float f = foco_vivo(&ddCursor, k, ddAberto && ddCursor == k), sr, sg, sb;
    if (ddAberto) ponteiro_alvo(row.x, row.y, row.w, row.h, ponteiroDd, NULL, k, 0);
    GfxTransforma tr = vtItem(&ddCursor, k, row, ddAberto && ddCursor == k, 1.0f);   // linha: so afunda
    corFocoFonte(&sr, &sg, &sb);
    if (atual) gfx_cor(row, NV_RAIO_PILL, 1, 1, 1, .07f * aa * (1.0f - f));
    gfx_cor(row, NV_RAIO_PILL, sr, sg, sb, aa * .85f * f);
    TxtLinha t = txt_linha_corta(TXT_HERO_META, rot[idx[k]], 255, 255, 255, 255, pw - RPAD * 2);
    vtTexto(t, row.x + RPAD, row.y + (RH - t.h) * .5f, vtTinta(atual ? 245 : 190, f), aa);
    gfx_transforma_por(tr);
  }
}

// BARRA CENTRAL: todas as abas numa pilula de vidro no meio; o realce acende no lugar.
// Devolve 0 quando nao cabe (o chamador cai nas pilulas rolaveis).
static int abasBarra(float x0, float W, char rot[][180], int n, float a) {
  const float H = VT_AB_H - 8.0f, PAD = 20.0f, GAP = 4.0f, Y = vtAbasY(), IN = 4.0f;
  float larg[COL_SOURCE_MAX], total = 0;
  for (int i = 0; i < n; i++) {
    larg[i] = abaTexto(rot[i], 240.0f) + PAD * 2;
    total += larg[i] + (i ? GAP : 0);
  }
  float cw = total + IN * 2;
  if (cw > W) return 0;
  float cx = x0 + (W - cw) * .5f, x = cx + IN;
  int alvo = tabFocus ? tabCursor : source;
  if (alvo >= n) alvo = source;
  float pos[COL_SOURCE_MAX];
  for (int i = 0; i < n; i++) { pos[i] = x; x += larg[i] + GAP; }
  gfx_vidro_painel((GfxRect){cx, Y, cw, VT_AB_H}, VT_AB_H * .5f, .55f, a);
  float sr, sg, sb; corFocoFonte(&sr, &sg, &sb);
  float comFoco = foco_vivo(&ddMenuX, 0, tabFocus && tabCursor < n);
  for (int i = 0; i < n; i++) {
    GfxRect p = {pos[i], Y + IN, larg[i], H};
    float h = foco_vivo(&ddMenuW, i, i == alvo);
    ponteiro_alvo(p.x, p.y, p.w, p.h, ponteiroAba, NULL, i, 0);
    // Coladas na barra: acendem no lugar e afundam no OK, sem crescer.
    GfxTransforma tr = vtResponde(p, abaEmFoco(i) ? foco_vivo_toque(&ddMenuW, i, i == alvo) : 1.0f, abaEmFoco(i));
    gfx_cor(p, NV_RAIO_PILL, sr, sg, sb, a * h * (0.62f + 0.38f * comFoco));
    focoAbaFonte(p, h * comFoco, a);
    float tinta = anim_mistura(ajustes_tinta_foco2(), ajustes_tinta_foco(), comFoco);
    TxtLinha t = txt_linha_corta(TXT_HERO_META, rot[i], 255, 255, 255, 255, larg[i] - PAD * 2);
    vtTexto(t, p.x + (p.w - t.w) * .5f, p.y + (H - t.h) * .5f, anim_mistura(176, tinta, h) / 255.0f, a);
    // A aberta, quando o cursor esta em outra: um ponto embaixo do nome.
    if (i == source)
      gfx_cor((GfxRect){p.x + p.w * .5f - 2.0f, Y + VT_AB_H - 7.0f, 4, 4}, .5f, sr, sg, sb, a * (1.0f - h));
    gfx_transforma_por(tr);
  }
  return 1;
}

// PAGINAS: [<] [ nome ] [>] e pontos; o nome desliza como num carrossel.
static void abasPaginas(float x0, float W, char rot[][180], int n, float a) {
  const float H = VT_AB_H, PAD = VT_AB_PAD, GAP = 10.0f, Y = vtAbasY();
  float pw = 0;
  for (int i = 0; i < n; i++) pw = fmaxf(pw, abaTexto(rot[i], 420.0f));
  pw = fminf(pw + PAD * 2, fmaxf(120.0f, W - H * 2 - GAP * 2 - n * 20.0f));
  float tw = pw - PAD * 2, x = x0;
  float sr, sg, sb; corFocoFonte(&sr, &sg, &sb);
  for (int lado = 0; lado < 2; lado++) {
    int alvo = source + (lado ? 1 : -1), ok = alvo >= 0 && alvo < n;
    GfxRect b = {lado ? x0 + H + GAP + pw + GAP : x0, Y, H, H};
    gfx_vidro_painel(b, H * .5f, .55f, a * (ok ? 1.0f : .45f));
    int cor = ok ? 226 : 110;
    abaSeta(b.x + H * .5f, Y + H * .5f, lado ? 2 : 1, cor / 255.0f, cor / 255.0f, cor / 255.0f, a);
    if (ok) ponteiro_alvo(b.x, b.y, b.w, b.h, ponteiroCab, NULL, alvo, 0);
  }
  x = x0 + H + GAP;
  GfxRect p = {x, Y, pw, H};
  float fa = foco_vivo(&pgAnt, 0, tabFocus && tabCursor < n), c = vtTinta(240, fa), d = fminf(1.0f, fabsf(pgSlide));
  GfxTransforma trP = vtItem(&pgAnt, 0, p, tabFocus && tabCursor < n, vtEscalaChip(pw, GAP));
  if (fa < 0.995f) gfx_vidro_painel(p, NV_RAIO_PILL, .55f, a * (1.0f - fa));
  gfx_cor(p, NV_RAIO_PILL, sr, sg, sb, a * fa);
  if (fa > .001f) focoAbaFonte(p, fa, a);
  // O nome que sai desliza para um lado enquanto o novo entra pelo outro. O velho apaga
  // na primeira metade e o novo acende na segunda: nunca os dois a meio tom.
  gfx_recorte(p.x, p.y, p.w, p.h);
  for (int k = d > 0.004f && pgAnt < n ? 0 : 1; k < 2; k++) {
    TxtLinha t = txt_linha_corta(TXT_HERO_META, rot[k ? source : pgAnt], 255, 255, 255, 255, tw);
    vtTexto(t, p.x + (p.w - t.w) * .5f + (k ? pgSlide : pgSlide - (pgSlide > 0 ? 1.0f : -1.0f)) * 56.0f,
            p.y + (H - t.h) * .5f, c, a * anim_clamp(k ? 1.0f - 2.0f * d : 2.0f * d - 1.0f, 0.0f, 1.0f));
  }
  gfx_sem_recorte();
  gfx_transforma_por(trP);
  // Pontos: a pagina aberta e a mais larga, na cor do tema.
  float dx = x0 + H + GAP + pw + GAP + H + 18.0f;
  for (int i = 0; i < n; i++) {
    float dw = i == source ? 22.0f : 8.0f;
    if (dx + dw > x0 + W) break;
    GfxRect d = {dx, Y + H * .5f - 4.0f, dw, 8};
    if (i == source) gfx_cor(d, .5f, sr, sg, sb, a);
    else gfx_cor(d, .5f, 1, 1, 1, .28f * a);
    ponteiro_alvo(d.x - 6.0f, Y, dw + 12.0f, H, ponteiroCab, NULL, i, 0);
    dx += dw + 12.0f;
  }
}

// --- CABECALHO, DIRECAO A (dono, 14/10) ---------------------------------------
// Sobretitulo na linha da ilha do relogio, o nome grande embaixo e, na linha
// seguinte, o anel de vistos + contagem a esquerda e o seletor de exibicao a
// direita, colado na borda da ilha. Sem caixa: o vidro fica so no controle.
//
// ANEL: um ponto por titulo, ate VT_ANEL_MAX; acima disso o anel acende a
// fracao e o numero diz o resto. Nada visto = so a ficha com o total (um anel
// apagado lia como barra quebrada). Tudo visto = pontos no acento + check.
#define VT_ANEL_MAX 24
static void anelVistos(float cx, float cy, float a) {
  const float R = 26.0f;
  float ar, ag, ab;
  char num[12];
  int n = vcTotal < VT_ANEL_MAX ? vcTotal : VT_ANEL_MAX, todo = vcVistos >= vcTotal;
  int acesos = vcTotal <= VT_ANEL_MAX ? vcVistos : vcVistos * VT_ANEL_MAX / vcTotal;
  ajustes_acento(&ar, &ag, &ab);
  cabPontos = 0;
  if (!vcVistos) {
    GfxRect f = { cx - R - 4.0f, cy - R - 4.0f, (R + 4.0f) * 2.0f, (R + 4.0f) * 2.0f };
    gfx_cor(f, 0.5f, 1, 1, 1, 0.10f * a);
    gfx_anel(f, 0.5f, 1.5f, 1, 1, 1, 0.16f * a);
    snprintf(num, sizeof num, "%d", vcTotal);
  } else {
    float s = n > 16 ? 5.0f : 7.0f;
    if (!todo) acesos = acesos < 1 ? 1 : acesos >= n ? n - 1 : acesos;
    else gfx_rect((GfxRect){ cx - R * 2.2f, cy - R * 2.2f, R * 4.4f, R * 4.4f }, 0, GFX_SOMBRA, 1, 0, 0,
                  0.5f, ar, ag, ab, 0.22f * a);
    for (int i = 0; i < n; i++) {
      float t = -1.5707963f + 6.2831853f * i / n;
      GfxRect d = { cx + R * cosf(t) - s * 0.5f, cy + R * sinf(t) - s * 0.5f, s, s };
      if (todo) gfx_cor(d, 0.5f, ar, ag, ab, a);
      else gfx_cor(d, 0.5f, 1, 1, 1, (i < acesos ? 0.96f : 0.20f) * a);
    }
    cabPontos = n;
    if (todo) { gfx_icone((GfxRect){ cx - 14.0f, cy - 14.0f, 28, 28 }, "aj_check", ar, ag, ab, a); return; }
    snprintf(num, sizeof num, "%d", vcVistos);
  }
  TxtLinha t = txt_linha(TXT_ILHA_NOME, num, 242, 243, 247, 255);
  txt_desenhar_alpha(t, cx - t.w * 0.5f, cy - t.h * 0.5f, a);
}
// Anel + "N de M assistidos" e, embaixo, a legenda (no acento quando completo).
static void linhaVistos(float x0, float cy, float a) {
  char forte[64], meta[200];
  int todo = vcVistos >= vcTotal;
  anelVistos(x0 + 30.0f, cy, a);
  if (vcVistos) snprintf(forte, sizeof forte, i18n("%d de %d assistidos"), vcVistos, vcTotal);
  else snprintf(forte, sizeof forte, i18n("%d títulos"), vcTotal);
  snprintf(meta, sizeof meta, todo ? "%s  ·  %s" : "%.0s%s", i18n("Completo"), i18n(legendaGrupo()));
  TxtLinha f = txt_linha(TXT_ILHA_NOME, forte, 242, 243, 247, 255);
  TxtLinha m = txt_linha_corta(TXT_DET_META2, meta, 186, 192, 203, 255, 760.0f);
  txt_desenhar_alpha(f, x0 + 84.0f, cy - f.h - 1.0f, a);
  if (todo) { float ar, ag, ab; ajustes_acento(&ar, &ag, &ab);
              txt_desenhar_tom(txt_linha_corta(TXT_DET_META2, meta, 255, 255, 255, 255, 760.0f),
                               x0 + 84.0f, cy + 3.0f, ar, ag, ab, a); }
  else txt_desenhar_alpha(m, x0 + 84.0f, cy + 3.0f, a);
  cabFim = fmaxf(cabFim, fmaxf(cy + 30.0f, cy + 3.0f + m.h));   // anel (R + 4) e legenda
}

static void themeHeader(float a,float x0) {
  int totalAbas = nAbas();
  TxtLinha eyebrow=vtTelefone()
    ?txt_linha_corta(servidorAtivo ? TXT_V2_24 : TXT_HERO_META,servidorAtivo ? "Servidores pessoais" : rotuloGrupo(),197,202,211,255,vtCabecalhoLargura(x0,960))
    :txt_linha(servidorAtivo ? TXT_V2_24 : TXT_HERO_META,servidorAtivo ? "Servidores pessoais" : rotuloGrupo(),197,202,211,255);
  float ey=NV_ILHA_Y+(NV_ILHA_H-eyebrow.h)*.5f,fim;
  if(!grupo("Streaming"))txt_desenhar_alpha(eyebrow,x0,ey,a);
  cabEb=(GfxRect){x0,ey,eyebrow.w,eyebrow.h};
  int ehDiretor=collection&&!strcasecmp(collection->group,"Directors");
  // O wordmark de uma coleção de diretores pode conter cabeça ou lettering
  // composto. No cabeçalho da filmografia, o nome textual e o retrato limpo
  // deixam a identidade legível sem duplicar a mesma informação visual.
  const char *wm=grupo("Streaming")?wordmarkServico():collection?collection->logo:"";
  GLuint logo=!ehDiretor&&collection&&!collection->editorial&&wm[0]
             ?tex_obter_logo_larg(wm,560):0;
  float aspect=logo?tex_aspecto(wm):0;
  if(logo&&aspect>0) {
    // Wordmark oficial, grande o bastante para leitura a distancia. O PNG
    // transparente e importado em ate 800px, portanto 560px nao interpola para
    // cima nem perde a silhueta original da marca.
    float w=vtCabecalhoLargura(x0,560),h=w/aspect,y=grupo("Streaming")?56:83;if(h>108){h=108;w=h*aspect;}
    gfx_rect((GfxRect){x0,y,w,h},logo,tex_marca_escura(wm)?GFX_MARCA:GFX_TEXTO,0,0,0,0,.96f,.97f,.98f,a);
    fim=y+h;
  } else {
    // Nome em 76; o que nao cabe cai para 56 em ate duas linhas (uma so com
    // abas: a fileira delas mora logo abaixo).
    float lw=vtCabecalhoLargura(x0,940);
    if(vtTelefone()||txt_linha(TXT_TITULO1,titulo,242,243,247,255).w<=lw) {
      TxtLinha title=txt_linha_corta(TXT_TITULO1,titulo,242,243,247,255,lw);
      txt_desenhar_alpha(title,x0,80,a);
      cabTt=(GfxRect){x0,80,title.w,title.h};fim=80+title.h;
    } else {
      float h=txt_bloco_corta(TXT_TITULO2,titulo,242,243,247,x0,86,lw,62,a,nAbas()?1:2);
      cabTt=(GfxRect){x0,86,lw,h};fim=86+h;
    }
  }
  cabCy=fmaxf(218.0f,fim+40.0f);
  if(nAbas())cabCy=fminf(cabCy,vtAbasY()-NV_CTRL_H*.5f-6.0f);   // acima da fileira das abas
  char caption[180];int n=nItens();
  if(semFonte) {
    snprintf(caption,sizeof caption,"%s",
      mensagemSemFonte(collection&&source<collection->nSources?&collection->sources[source]:NULL));
  }
  else if(desc_vertudo_erro())snprintf(caption,sizeof caption,"%s", n ? i18n("Indisponível") : i18n("Não foi possível carregar. OK para tentar novamente."));
  else if(!n)snprintf(caption,sizeof caption,"%s",desc_vertudo_carregando()?"Carregando títulos…":"Nenhum título nesta lista.");
  else snprintf(caption,sizeof caption,i18n("%d títulos%s  ·  %s"),n,desc_vertudo_fim()?"":i18n(" carregados"),i18n(servidorAtivo ? "Servidores pessoais" : legendaGrupo()));
  if (servidorAtivo && !semFonte) {
    int total = desc_vertudo_servidor_total();
    if (total > VT_MAX && total > servidorInicio) {
      size_t k = strlen(caption);
      char pagina[64];
      snprintf(pagina, sizeof pagina, i18n("Página %d de %d"),
               servidorInicio / VT_MAX + 1, (total - 1) / VT_MAX + 1);
      snprintf(caption + k, sizeof caption - k, "  ·  %s", pagina);
    }
  }
  // SAGA: quanto da franquia ja foi visto, na mesma linha.
  if(lay==VT_LAY_SAGA&&n>0&&!semFonte&&!desc_vertudo_erro()) {
    char vis[64]; size_t k=strlen(caption);
    snprintf(vis,sizeof vis,i18n("%d de %d assistidos"),sagaVistos,n>VT_UI_MAX?VT_UI_MAX:n);
    snprintf(caption+k,sizeof caption-k,"  ·  %s",vis);
  }
  if(listaDePessoa()&&vcTotal>0&&!semFonte&&!desc_vertudo_erro()&&!vtTelefone()) linhaVistos(x0,cabCy,a);
  else if(!legendaOculta()){TxtLinha sub=txt_linha_corta(TXT_DET_META2,caption,196,202,213,255,vtTelefone()?fminf(960.0f,NV_TELA_W-x0-48.0f):760.0f);txt_desenhar_alpha(sub,x0,cabCy-sub.h*.5f,a);}
  if(collection&&totalAbas) {
    // ABAS NO PADRAO DO APP (19/09/2026, "deixar mais parecido com o restante").
    // Antes: pilula de 304x58 fixa com anel, sublinhado e escala no foco —
    // tres sinais que o resto do app ja abandonou (ver NV_COR_FOCO em
    // layout.h e as abas do painel de Salvos). Agora e a mesma gramatica das
    // abas de Salvos: largura pelo texto, 52 de altura, FOCO = preenchimento
    // na cor de realce graduada, com tinta contrastante e sem anel; ABERTA sem
    // foco conserva uma marca mais baixa da mesma familia; as outras ficam
    // quase transparentes. `tabAnim` cruza o repouso e o foco em vez de
    // escalar.
    // A faixa termina antes da coluna do painel: ali mora o botao "Exibição".
    const float H=52.0f,PAD=22.0f,GAP=12.0f,W=vtFim()-x0-64;
    float margem = vtTelefone() ? 0.0f : 6.0f;
    float textoW = vtTelefone() ? fminf(420.0f, W-PAD*2) : 420.0f;
    float larg[COL_SOURCE_MAX],pos[COL_SOURCE_MAX],px=0;
    static char rot[COL_SOURCE_MAX][180];
    int nAbas=totalAbas;
    abaRotulos(rot,nAbas);
    for(int i=0;i<nAbas;i++) {
      // Medida com a cor de repouso; a cor certa e reaplicada no desenho (o
      // cache de linhas guarda as duas).
      larg[i]=txt_linha_corta(servidorAtivo ? TXT_V2_SEG : TXT_HERO_META,rot[i],176,176,176,255,textoW).w+PAD*2;pos[i]=px;px+=larg[i]+GAP;
    }
    // Estilos novos (#205): desenham o proprio arranjo; a barra que nao cabe na
    // largura cai nas pilulas rolaveis (as de sempre), sem mudar o D-pad.
    int est=estiloAbas();
    {
      if(est==VT_AB_MENU){abasMenu(x0,W,rot,a);return;}
      if(est==VT_AB_PAGINAS){abasPaginas(x0,W,rot,nAbas,a);return;}
      if(est==VT_AB_BARRA&&abasBarra(x0,W,rot,nAbas,a))return; }
    // ROLAGEM PELO CURSOR, nao por indice: as abas tem larguras diferentes,
    // entao "seis por vez" nao existe mais. A aba com o cursor (ou a aberta,
    // quando o cursor esta na grade) entra inteira; a rolagem so anda o que
    // precisa, e o resto da faixa fica onde estava.
    float abY = vtAbasY();
    int alvo=tabFocus && tabCursor>=0 && tabCursor<nAbas ? tabCursor : source;
    if(alvo<0 || alvo>=nAbas)alvo=0;
    float ini=pos[alvo],fim=pos[alvo]+larg[alvo];
#ifdef NV_TOUCH_UI
    if (!toquerol_livre(&toqueAbas))
#endif
      vtRolar(&tabRol,&rolAbas,abaRolRecentrar(tabRol,ini,fim,fmaxf(0.0f,px-GAP-W),W));
#ifdef NV_TOUCH_UI
    tabRol = anim_clamp(tabRol, 0.0f, fmaxf(0.0f, px-GAP-W));
    toquerol_vincular(&toqueAbas, (GfxRect){x0-margem,abY-9.0f,W+2*margem,H+12}, gfx_escala(),
                     0.0f, fmaxf(0.0f, px-GAP-W), 0, &tabRol);
#endif
    gfx_recorte(x0-margem,abY-9.0f,W+2*margem,H+12);
    int maisEsq = tabRol > 0.5f, maisDir = px - GAP - tabRol > W + 0.5f;
    for(int i=0;i<nAbas;i++) {
      float x=x0+pos[i]-tabRol;
      if(x+larg[i]<=x0-margem||x>=x0+W+margem)continue;
      int selecionada=source==i;
      float fa=tabAnim[i];
      float ah=a*abaFade(x,larg[i],x0,W,maisEsq,maisDir);
      GfxRect pill={x,abY,larg[i],H};
      if(ah<.005f)continue;
      ponteiro_alvo(fmaxf(pill.x,x0-margem),pill.y,fminf(pill.x+pill.w,x0+W+margem)-fmaxf(pill.x,x0-margem),pill.h,ponteiroAba,NULL,i,0);
      GfxTransforma tr=vtItem(tabAnim,i,pill,abaEmFoco(i),vtEscalaChip(larg[i],GAP));
      if(est==VT_AB_TOPO) {
        // Foco de botao = pilula cheia no acento, sem anel (layout.h).
        focoAbaFonte(pill,fa,ah);
        TxtLinha t=txt_linha_corta(selecionada?TXT_ILHA_SECAO:TXT_HERO_META,rot[i],255,255,255,255,textoW);
        vtTexto(t,x+PAD,pill.y+(H-t.h)*.5f,vtTinta(selecionada?255:160,fa),ah);
        // Uma marca so para a aba aberta: ela apaga quando o foco acende em cima.
        if(selecionada)gfx_cor((GfxRect){x+PAD,pill.y+H-4,fminf(t.w,32.0f),3},.5f,1,1,1,ah*(1.0f-fa));
        gfx_transforma_por(tr);
        continue;
      }
      if(ajustes_vidro())gfx_vidro_folha(pill,NV_RAIO_PILL,ah*(1-fa));
      else gfx_cor(pill,NV_RAIO_PILL,1,1,1,.04f*ah*(1-fa));
      focoAbaFonte(pill,fa,ah);
      TxtLinha t=txt_linha_corta(TXT_HERO_META,rot[i],255,255,255,255,textoW);
      vtTexto(t,x+PAD,pill.y+(H-t.h)*.5f,vtTinta(selecionada?255:176,fa),ah);
      // A aba aberta, sem o foco em cima: a mesma marca curta do estilo Topo,
      // branca — sobre o degradê da marca a pílula da cor do tema sozinha nao
      // marcava nada (Netflix na TCL, "sem indicador de aba aberta").
      if(selecionada)gfx_cor((GfxRect){x+PAD,pill.y+H-4,fminf(t.w,32.0f),3},.5f,1,1,1,.85f*ah*(1.0f-fa));
      gfx_transforma_por(tr);
    }
    if (maisDir)
      gfx_veu_css((GfxRect){ x0 + W - VT_ABA_FADE, abY - 4.0f, VT_ABA_FADE + margem, H + 8.0f }, 3, 0.0f, 1.0f, 0.88f * a);
    if (maisEsq)
      gfx_veu_css((GfxRect){ x0 - margem, abY - 4.0f, VT_ABA_FADE + margem, H + 8.0f }, 2, 0.0f, 1.0f, 0.88f * a);
    gfx_sem_recorte();
    if (maisDir) abaSeta(x0 + W + 12.0f, abY + H * 0.5f, 2, 0.86f, 0.88f, 0.92f, 0.72f * a);
    if (maisEsq) abaSeta(x0 - 16.0f, abY + H * 0.5f, 1, 0.86f, 0.88f, 0.92f, 0.72f * a);
  }
  if (servidorAtivo) {
    const char *rot[SRV_CONTROLES] = { SRV_FILTROS[servidorFiltro], SRV_ORDENS[servidorOrdem],
      servidorGenero ? servidorGeneros[servidorGenero - 1] : "Gênero",
      "Página anterior", "Página seguinte" };
    int total = desc_vertudo_servidor_total();
    int paginas = (servidorInicio > 0) + servidorControleDisponivel(SRV_SEGUINTE, total);
    int controles = SRV_ANTERIOR + paginas;
    float largura = paginas ? fminf(1480.0f, vtFim() - x0 + 18.0f) : 960.0f;
    float textoLivre = fmaxf(0.0f, largura - controles * 68.0f);
    float maxPagina = fminf(320.0f, textoLivre / (controles + .25f * paginas) * 1.25f);
    float maxFiltro = fminf(290.0f, (textoLivre - paginas * maxPagina) / SRV_ANTERIOR);
    float x = x0;
    GfxRect faixa = {x0 - 18, 323, largura, 62};
    if (ajustes_vidro()) gfx_vidro_painel(faixa, 28, .8f, a);
    else gfx_cor(faixa, .45f, .071f, .075f, .086f, a);
    for (int i = 0; i < SRV_CONTROLES; i++) {
      if (!servidorControleDisponivel(i, total)) continue;
      float maxTexto = i >= SRV_ANTERIOR ? maxPagina : maxFiltro;
      TxtLinha l = txt_linha_corta(TXT_V2_SEG, i18n(rot[i]), 255, 255, 255, 255, maxTexto);
      GfxRect r = {x, 328, l.w + 50, 52};
      if (i >= SRV_ANTERIOR) ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, ponteiroServidorPagina, i, 0);
      GfxTransforma tr = vtItem(servidorControleAnim, i, r, servidorEmFoco(i), vtEscalaChip(r.w, 18.0f));
      if (servidorControleAnim[i] > .001f) { float ar, ag, ab; ajustes_acento(&ar, &ag, &ab); gfx_cor(r, .5f, ar, ag, ab, a * servidorControleAnim[i]); }
      vtTexto(l, x + 25, r.y + (r.h - l.h) * .5f, vtTinta(243, servidorControleAnim[i]), a);
      gfx_transforma_por(tr);
      x += r.w + 18;
    }
  }
}
static void generoDesenhar(float a, float x0) {
  if (genTem()) {
    const float y = vtGeneroY();
    TxtLinha rot = txt_linha(TXT_CAPTION2, i18n("Gênero"), 255, 255, 255, 255);
    TxtLinha val = txt_linha_corta(TXT_HERO_SEC, genRotulo(), 255, 255, 255, 255, 420.0f);
    float w = rot.w + 8.0f + val.w + 78.0f, h = 52.0f;
    GfxRect chip = { x0, y, w, h };
    ponteiro_alvo(chip.x, chip.y, chip.w, chip.h, ponteiroGenero, ponteiroGeneroClick, 0, 0);
    GfxTransforma tr = vtItem(&genAnim, 0, chip, generoEmFoco(), NV_FOCUS_SCALE);
    if (ajustes_vidro()) gfx_vidro_folha(chip, NV_RAIO_PILL, a * (1.0f - 0.35f * genAnim));
    else gfx_cor(chip, NV_RAIO_PILL, 1, 1, 1, .06f * a * (1.0f - 0.35f * genAnim));
    focoAbaFonte(chip, genAnim, a);
    float c = vtTinta(245, genAnim);
    gfx_icone((GfxRect){chip.x + 18, chip.y + 15, 22, 22}, "aj_funnel", c, c, c, a);
    txt_desenhar_tom(rot, chip.x + 52.0f, chip.y + (h - rot.h) * .5f, c, c, c, a);
    txt_desenhar_tom(val, chip.x + 52.0f + rot.w + 8.0f, chip.y + (h - val.h) * .5f, c, c, c, a);
    gfx_transforma_por(tr);
  }
}

// ESTADO DO TITULO NO CARTAO (U4): o check unico do app (badges.c) quando visto,
// senao a barra fina de "parou em". Serve a todas as exibicoes.
static void marcaEstado(GfxRect r, const CatItem *it, float a) {
  if (vistoItem(it)) {
    if (ajustes_selo_visto()) badges_check_cartao(r, 0, a);
  } else if (it->progresso > 0) badges_progresso(r, it->progresso / 100.0f, a);
}

// LINHA DE ESTADO DA LINHA DO TEMPO (U5): "Visto em 12 mar 2024" (ultima vez que
// o app soube: lastWatchedMs do progresso, que Nuvio/Trakt/Simkl alimentam),
// "Visto" sem data, ou "Parou em 47 min". Vazio quando nao ha estado. A
// contagem de reproducoes ("2x") nao existe nos dados do app, entao nao entra.
static void estadoLinha(const CatItem *it, int visto, char *dst, size_t cap) {
  ProgRegistro rec;
  char key[64];
  int tem;
  dst[0] = 0;
  prog_chave(key, sizeof key, it->imdb, 0, 0);
  tem = it->imdb[0] && prog_por_chave(key, &rec);
  if (visto) {
    char dt[48];
    if (tem && rec.lastWatchedMs > 0 &&
        cwo_data_curta(rec.lastWatchedMs, (long long)time(NULL) * 1000, ajustes_idioma(), 0, dt, sizeof dt)) {
      snprintf(dst, cap, i18n("Visto em %s"), dt);
    } else snprintf(dst, cap, "%s", i18n("Visto"));
  } else if (it->progresso > 0 && tem && rec.posSeg >= 60.0) {
    snprintf(dst, cap, i18n("Parou em %d min"), (int)(rec.posSeg / 60.0));
  }

}

static float vtFormaCartao(int i, int sel);
// `fora`: a pose sem o afundar do OK. O trilho, o ponto e o ano ficam; so o cartao afunda.
static void timelineCard(int i,float cy,float a,float x0,GfxTransforma fora) {
  CatItem it;if(!viewItem(i,&it))return;
  float r,g,b;corColecao(&r,&g,&b);
  // A linha organiza a cronologia; não é uma borda decorativa de card. O
  // trecho ate o ano em foco fica preenchido (o tempo que ja passou), com
  // tiques entre um ano e o seguinte.
  float rail = vtTimelineRetrato() ? 64.0f : 109.0f, rx = x0 + rail;
  const GfxTransforma dentro = gfx_transforma_ler();
  gfx_transforma_por(fora);
  // O trecho de cada cartao vai de meio vao acima a meio vao abaixo: os
  // trechos emendam e o ponto cai no meio. Sem tiques soltos entre os anos.
  float t = i < VT_UI_MAX ? tlFoco[i] : 0.0f, segY = cy - VT_TL_GAP * 0.5f, segH = VT_LINHA_H + VT_TL_GAP;
  float fim = tlProg < 0.0f ? segY : tlProg + cy - celY[i];   // o mesmo deslocamento do cartao
  gfx_cor((GfxRect){rx,segY,2,segH},0,.48f,.47f,.46f,a*.45f);
  if(fim>segY)gfx_cor((GfxRect){rx-1,segY,4,fminf(segH,fim-segY)},0,r,g,b,a*.95f);
  int visto=vistoItem(&it);
  float ar,ag,ab;ajustes_acento(&ar,&ag,&ab);
  // Visto: disco no acento com o check; nao visto: ponto da cronologia.
  { float d=16.0f+10.0f*vtFormaCartao(i,i==foco&&!tabFocus),pc=cy+VT_TL_PONTO,passou=fim>=pc;
    if(visto)badges_check_disco(rx+1,pc,26.0f,a);
    else{
      if(t>.01f)gfx_cor((GfxRect){rx+1-(d+14)*.5f,pc-(d+14)*.5f,d+14,d+14},.5f,r,g,b,a*.28f*t);
      gfx_cor((GfxRect){rx+1-d*.5f,pc-d*.5f,d,d},.5f,anim_mistura(passou?r:.30f,.95f,t),anim_mistura(passou?g:.30f,.95f,t),
              anim_mistura(passou?b:.32f,.97f,t),a); } }
  // O ano em foco sobe UM degrau da escala (21 -> 28) e acende; os outros
  // ficam apagados. Centrado no ponto, ancorado a direita, rente a linha.
  char year[16];int y=yearOf(&it);if(y==9999)snprintf(year,sizeof year,"—");else snprintf(year,sizeof year,"%d",y);
  if(vtTimelineRetrato()){TxtLinha yr=txt_linha(TXT_DET_META2,year,219,210,195,255);txt_desenhar_alpha(yr,x0,cy+14,a);}
  else{
    TxtLinha yp=txt_linha(TXT_HERO_META,year,219,210,195,255);
    if(t<.99f)txt_desenhar_alpha(yp,rx-22-yp.w,cy+VT_TL_PONTO-yp.h*.5f,a*.55f*(1-t));
    if(t>.01f){TxtLinha yg=txt_linha(TXT_CALLOUT,year,245,240,230,255);
      txt_desenhar_alpha(yg,rx-22-yg.w,cy+VT_TL_PONTO-yg.h*.5f,a*t);}
  }
  gfx_transforma_por(dentro);
  // Os cartoes fora do foco recuam um pouco (sem foco na grade, todos iguais).
  if(!tabFocus)a*=.70f+.30f*t;
  GfxRect card=vtTimelineCard(cy), artRect=vtTimelineArte(card);
  float tx=artRect.x+artRect.w+24.0f;
  float tw=fmaxf(1.0f,card.x+card.w-tx-(vtTelefone()?24.0f:32.0f));
  // FOCO DE LINHA (layout.h, NV_COR_FOCO e material da ilha): o cartao e uma
  // linha que da para preencher, entao a superficie sobe um degrau e NENHUM
  // contorno (dono, 14/10: "o contorno no componente que ja nao usamos mais").
  // Raios concentricos: o do cartaz do app na arte, + o recuo no cartao.
  float rp=ajustes_raio_poster_px(),rc=(rp+12.0f)/card.h,ra=rp/artRect.h,k=tabFocus?0.0f:t;
  if(ajustes_vidro()){gfx_vidro_painel(card,rc,.55f,a);gfx_cor(card,rc,1,1,1,.13f*k*a);}
  else gfx_cor(card,rc,.09f+.08f*k,.095f+.081f*k,.105f+.099f*k,a);
  if(visto){gfx_cor(card,rc,ar,ag,ab,.07f*a);
    gfx_cor((GfxRect){card.x,card.y+12,3,card.h-24},.5f,ar,ag,ab,a);}
  // ARTE PREENCHE O QUADRO 16:9 (cover). Sem backdrop: o cartaz desfocado
  // preenche e o cartaz nitido fica no meio — nunca uma moldura cinza.
  const char *art=posterprov_card_formato(it.origem,it.imdb,it.tmdb,it.tipo,it.backdrop[0]?it.backdrop:it.poster,1);GLuint tex=art[0]?tex_obter_larg(art,390):0;
  GLuint fundo=tex&&!it.backdrop[0]?gfx_desfocado(tex,art):tex;
  if(fundo){gfx_card_forcar_cover_atual=1;gfx_tex_aspect_atual=tex_aspecto(art);
    gfx_rect(artRect,fundo,GFX_CARD,0,0,0,ra,0,0,0,a);gfx_card_forcar_cover_atual=0;gfx_tex_aspect_atual=0;}
  float chega=arte_chega(art,tex!=0,SDL_GetTicks());
  if(fundo&&chega<1.0f)gfx_cor(artRect,ra,NV_COR_ESQUELETO_R,NV_COR_ESQUELETO_G,NV_COR_ESQUELETO_B,a*(1.0f-chega));
  if(!fundo)gfx_cor(artRect,ra,NV_COR_ESQUELETO_R,NV_COR_ESQUELETO_G,NV_COR_ESQUELETO_B,a);
  if(tex&&!it.backdrop[0]){float pw=artRect.h*fminf(1.0f,tex_aspecto(art));
    gfx_cor(artRect,ra,0,0,0,.25f*a);
    gfx_tex_aspect_atual=tex_aspecto(art);
    gfx_rect((GfxRect){artRect.x+(artRect.w-pw)*.5f,artRect.y,pw,artRect.h},tex,GFX_CARD,0,0,0,ra,0,0,0,a);
    gfx_tex_aspect_atual=0;}
  else if(!tex){TxtLinha sa=txt_linha(TXT_MINI,"Sem arte",184,188,198,255);
    txt_desenhar_alpha(sa,artRect.x+(artRect.w-sa.w)*.5f,artRect.y+(artRect.h-sa.h)*.5f,a*.9f);}
  marcaEstado(artRect,&it,a);
  if (layout_desktop_ativo()) gfx_recorte(0,VT_TOPO,NV_TELA_W,NV_TELA_H-VT_TOPO);
  TxtLinha name=txt_linha_corta(TXT_CW_TITULO,it.titulo,242,243,247,255,tw);txt_desenhar_alpha(name,tx,cy+22,a);
  TxtLinha genre=txt_linha_corta(TXT_HERO_META,it.genero,187,194,207,255,tw);txt_desenhar_alpha(genre,tx,cy+64,a);
  char est[80];estadoLinha(&it,visto,est,sizeof est);
  if(est[0]){
    float ix=tx;
    if(visto){gfx_icone((GfxRect){tx,cy+102,22,22},"check",ar,ag,ab,a);ix=tx+28.0f;}
    TxtLinha el=txt_linha_corta(TXT_HERO_META,est,visto?ar*255:226,visto?ag*255:230,visto?ab*255:238,255,tw-(ix-tx));
    txt_desenhar_alpha(el,ix,cy+102+(22-el.h)*.5f,a);
  }
  sinopse_bloco_corta(TXT_DET_META2,it.sinopse,209,214,225,tx,cy+(est[0]?138:106),tw,30,a,est[0]?2:3);
}

// --- PECAS COMUNS DAS EXIBICOES ----------------------------------------------
// Raio do cartao em fracao da ALTURA, que e o que o shader mede (ver raioDe em
// home.c); o teto e metade da largura.
static float raioCard(float w, float h) {
  float r = ajustes_raio_poster_px() / h, teto = 0.5f * w / h;
  return r > teto ? teto : r;
}
// A ARTE DE UM CARTAO, com o foco do app (anel ou crescimento, focoprof.h), o
// esqueleto enquanto a arte nao chega e a chegada esvanecendo (revela.h).
// Devolve a caixa desenhada (maior que r0 quando o foco cresce).
static float vtFocoCartao(int i, int sel) { return foco_vivo(celY, i, sel); }   // a luz
// O tamanho do mesmo cartao, com o repique da chegada; reduzidas, ele nao cresce.
static float vtFormaCartao(int i, int sel) {
  return anim_politica_reduzida ? 0.0f : foco_vivo_forma(celY, i, sel);
}
// O cartao inteiro (arte, nome, selos): a escala da entrada (`entra`, revela.h), o OK que
// afunda e a ponta que cede. Por transformacao, para nenhum nome ser rasterizado de novo.
static float vtEntra = 1.0f;
static GfxTransforma vtCartaoIni(int i, GfxRect r, int sel) {
  return vtResponde(r, revela_entra_escala(vtEntra) * foco_vivo_toque(celY, i, sel), sel);
}
static GfxRect cartaoArte(int i, GfxRect r0, const char *arte, float ac, Uint32 agora, int sel) {
  GfxRect r = r0;
  float raio = raioCard(r0.w, r0.h), aArte;
  GLuint t;
  float f = vtFocoCartao(i, sel);
  r = foco_zoom(r0, vtFormaCartao(i, sel));
  if (f > 0.0f) {
    gfx_vidro_elevacao(r, f, ac);
    if (layout_desktop_ativo() && !ponteiro_mouse())
      foco_anel(r, raio, f, ac);
  }
  t = arte && arte[0] ? tex_obter_larg(arte, r0.w) : 0;
  // Reveal state belongs to the poster, even after the final chronological sort.
  int arteIdx = lay == VT_LAY_FLUXO && i < orderN ? order[i] : i;
  aArte = arteIdx < VT_UI_MAX ? revela_arte(&revArte[arteIdx], t != 0, agora) : 1.0f;
  if (!t || aArte < 0.999f)
    gfx_cor(r, raio, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, ac);
  if (t) {
    gfx_tex_aspect_atual = tex_aspecto(arte);
    gfx_rect(r, t, GFX_CARD, f, 0, 0, raio, 0, 0, 0, ac * aArte);
    gfx_tex_aspect_atual = 0.0f;
  }
  return r;
}
static const char *artePoster(const CatItem *it) {
  const char *pp = posterprov_card_addon(it->origem, it->imdb, it->tmdb, it->tipo, it->poster);
  return pp[0] ? pp : it->backdrop;
}

static void fluxoCartaz(int i, float x0, float a, Uint32 agora) {
  CatItem it;
  float sombra;
  GfxRect r = fluxoRect(i, x0, &sombra), c;
  // Mesmo recorte de fluxoDesenhar: descarte antes de pedir arte ou textura.
  if (r.x + r.w <= x0 - 24.0f || r.x >= fluxoFim() + 24.0f ||
      r.y + r.h <= VT_TOPO - 12.0f || r.y >= NV_TELA_H) return;
  if (!viewItem(i, &it)) return;
  ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, VT_TOPO - 12.0f, NV_TELA_H, ponteiroCartaz, NULL, i, 0);
  { const int sel = i == foco && !tabFocus;
    vtEntra = 1.0f;
    GfxTransforma tr = vtCartaoIni(i, r, sel);
    c = cartaoArte(i, r, artePoster(&it), a, agora, sel);   // o foco da Home
    if (sombra > 0.01f) gfx_cor(c, raioCard(c.w, c.h), 0.0f, 0.0f, 0.0f, a * sombra);
    gfx_transforma_por(tr); }
}
static void fluxoDesenhar(int n, float x0, float a, Uint32 agora) {
  float ax = x0, aw = fluxoFim() - x0, cx = fluxoCentro(x0), ly = fluxoLinhaY();
  float r, g, b;
  int c = (int)lroundf(fluxoPos), k;
  int vizinhos = ptv_gpu_fraca_atual() || gfx_efeitos_leves() ? 2 : 6;
  if (n <= 0 || fluxoPos < 0.0f) return;
  corColecao(&r, &g, &b);
  gfx_recorte(ax - 24.0f, VT_TOPO - 12.0f, aw + 48.0f, NV_TELA_H - VT_TOPO + 12.0f);
  // Do mais longe para o foco: o vizinho mais perto cobre o de tras.
  for (k = vizinhos; k >= 1; k--) {
    if (c - k >= 0) fluxoCartaz(c - k, x0, a, agora);
    if (c + k < n) fluxoCartaz(c + k, x0, a, agora);
  }
  if (c >= 0 && c < n) fluxoCartaz(c, x0, a, agora);
  // A linha do tempo: preenchida ate o centro (o tempo que ja passou), um
  // tique e o ano sob cada titulo; o do foco cresce como na vertical.
  gfx_cor((GfxRect){ ax, ly, aw, 2 }, 0, .48f, .47f, .46f, a * .45f);
  if (fluxoPos > 0.0f) gfx_cor((GfxRect){ ax, ly - 1, (cx - ax) * fminf(fluxoPos, 1.0f), 4 }, 0, r, g, b, a * .95f);
  for (k = c - vizinhos; k <= c + vizinhos; k++) {
    CatItem it;
    char ano[16];
    float sombra, t, tx;
    GfxRect q;
    int y;
    if (k < 0 || k >= n || !viewItem(k, &it)) continue;
    q = fluxoRect(k, x0, &sombra); tx = q.x + q.w * 0.5f;
    if (tx < ax || tx > ax + aw) continue;
    t = 1.0f - fminf(fabsf(k - fluxoPos), 1.0f);
    gfx_cor((GfxRect){ tx - 1.0f, ly - 6.0f, 2, 14 }, 0, .62f, .61f, .60f, a * (1.0f - sombra));
    y = yearOf(&it);
    if (y == 9999) snprintf(ano, sizeof ano, "—"); else snprintf(ano, sizeof ano, "%d", y);
    if (t < 0.99f) { TxtLinha yp = txt_linha(TXT_HERO_META, ano, 219, 210, 195, 255);
      txt_desenhar_alpha(yp, tx - yp.w * 0.5f, ly + 18.0f, a * 0.55f * (1.0f - t) * (1.0f - sombra * 0.5f)); }
    if (t > 0.01f) { TxtLinha yg = txt_linha(TXT_TITULO2, ano, 245, 240, 230, 255);
      txt_desenhar_alpha(yg, tx - yg.w * 0.5f, ly + 14.0f + (1.0f - t) * 10.0f, a * t); }
  }
  gfx_cor((GfxRect){ cx - 9.0f, ly - 8.0f, 18, 18 }, .5f, .95f, .95f, .97f, a);
  gfx_sem_recorte();
}

// A ficha do titulo do Cover Flow, ABAIXO da linha do tempo e rente a esquerda:
// logo (ou nome), ano · duracao, generos, IMDb e a sinopse, compacta.
static void fluxoInfo(float a, float x0) {
  CatItem it;
  float y = fluxoInfoY(), x = x0, w = fminf(1000.0f, fluxoFim() - x0);
  int nota;
  GLuint tl;
  if (!viewItem(foco, &it)) return;
  tl = it.logo[0] ? tex_obter_logo_larg(it.logo, 360.0f) : 0;
  if (tl && tex_aspecto(it.logo) > 0.0f) {
    float ap = tex_aspecto(it.logo), hL = 52.0f, wL = hL * ap;
    if (wL > 360.0f) { wL = 360.0f; hL = wL / ap; }
    gfx_rect((GfxRect){ x, y, wL, hL }, tl, tex_marca_escura(it.logo) ? GFX_MARCA : GFX_TEXTO,
             0, 0, 0, 0.0f, 1, 1, 1, a);
    y += hL + 10.0f;
  } else y += txt_bloco_corta(TXT_HEADLINE, it.titulo, 245, 245, 245, x, y, w, 38.0f, a, 1) + 10.0f;
  if (it.meta[0]) {
    TxtLinha t = txt_linha_corta(TXT_DET_META2, it.meta, 240, 241, 244, 255, 260.0f);
    txt_desenhar_alpha(t, x, y + (BADGE_H - t.h) * 0.5f, a);
    x += t.w + 14.0f;
  }
  if (it.classificacao[0]) { badge_desenhar(x, y, it.classificacao, BADGE_NEUTRO, a); x += 70.0f; }
  if (it.genero[0]) {
    TxtLinha g = txt_linha_corta(TXT_CAPTION, it.genero, 196, 205, 219, 255, 420.0f);
    txt_desenhar_alpha(g, x, y + (BADGE_H - g.h) * 0.5f, a * 0.9f);
    x += g.w + 18.0f;
  }
  nota = imdbnota_obter(it.imdb, it.nota, !strcmp(it.tipo, "series"));
  badge_imdb(x, y, nota, 0, a);
  y += BADGE_H + 8.0f;
  if (it.sinopse[0])
    txt_bloco_corta(TXT_DET_META2, it.sinopse, 226, 229, 236, x0, y, w, 30.0f, a * 0.9f, 2);
}
static const char *arteDeitada(const CatItem *it) {
  return posterprov_card_formato(it->origem, it->imdb, it->tmdb, it->tipo,
                                 it->backdrop[0] ? it->backdrop : it->poster, 1);
}

// O CARTAZ DA GRADE (Grade e Decadas): arte 2:3, titulo embaixo, e na Grade de
// um ranking o numero pequeno contornado de sempre.
static void cartazGrade(int i, const CatItem *it, float cx, float cy, float w, float h,
                        float ac, Uint32 agora, int sel) {
  float f = vtFocoCartao(i, sel);
  if (lay == VT_LAY_GRADE) {
    // A GRADE DE SEMPRE, pixel por pixel: o mesmo raio e o mesmo foco de antes.
    GfxRect r0 = { cx, cy, w, h }, r = r0;
    float raio = ajustes_raio_poster_px() / VT_CARD_W, aArte;
    const char *arteCard = artePoster(it);
    GLuint t;
    r = foco_zoom(r0, vtFormaCartao(i, sel));
    if (f > 0.0f) {
      gfx_vidro_elevacao(r, f, ac);
      if (layout_desktop_ativo() && !ponteiro_mouse())
        foco_anel(r, raio, f, ac);
    }
    t = arteCard[0] ? tex_obter_larg(arteCard, w) : 0;
    aArte = i < VT_UI_MAX ? revela_arte(&revArte[i], t != 0, agora) : 1.0f;
    if (!t || aArte < 0.999f)
      gfx_cor(r, raio, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, ac);
    if (t) {
      gfx_tex_aspect_atual = tex_aspecto(arteCard);
      gfx_rect(r, t, GFX_CARD, f, 0, 0, raio, 0, 0, 0, ac * aArte);
      gfx_tex_aspect_atual = 0.0f;
    }
  } else cartaoArte(i, (GfxRect){ cx, cy, w, h }, artePoster(it), ac, agora, sel);
  marcaEstado((GfxRect){ cx, cy, w, h }, it, ac);
  if (lay != VT_LAY_GRADE || vtTelefone()) { TxtLinha l = txt_linha_corta(TXT_DET_META2, it->titulo, 255, 255, 255, 255, w);
    vtTexto(l, cx, cy + h + 10.0f, anim_mistura(214, 255, f) / 255.0f, ac * anim_mistura(0.86f, 1.0f, f)); }
  if (ranked && lay == VT_LAY_GRADE) {
    char rank[8];snprintf(rank,sizeof rank,"%d",it->ranking > 0 ? it->ranking : i+1);
    TxtLinha edge=txt_linha(TXT_RANK,rank,234,236,241,255),ink=txt_linha(TXT_RANK,rank,17,18,22,255);
    float x=cx-10,y=cy+h-edge.h;
    for(int dx=-2;dx<=2;dx+=2)for(int dy=-2;dy<=2;dy+=2)txt_desenhar_alpha(edge,x+dx,y+dy,ac);
    txt_desenhar_alpha(ink,x,y,ac);
  }
}

// RANKING: numeral grande no vao a esquerda, o cartaz por cima da ponta dele
// (o Top 10 da Dinamica, em pagina inteira). Os tres primeiros tem mais opacidade.
static void rankingCard(int i, const CatItem *it, float cx, float cy, float w, float h,
                        float ac, Uint32 agora, int sel) {
  char num[8];
  TxtLinha nu;
  snprintf(num, sizeof num, "%d", it->ranking > 0 ? it->ranking : i + 1);
  nu = txt_linha(TXT_RANK_GRANDE, num, 255, 255, 255, 255);
  if (nu.tex && nu.w > 0) {
    // Cabe no vao (100 px) mais o pedaco que o cartaz cobre; "100" encolhe.
    float vao = 100.0f + 0.22f * w, e = vao / (float)nu.w, nw, nh;
    if (e > h * 0.86f / (float)nu.h) e = h * 0.86f / (float)nu.h;
    nw = nu.w * e; nh = nu.h * e;
    txt_desenhar_rect(nu, (GfxRect){ cx + 0.22f * w - nw, cy + h - nh * NV_TOP10_NUM_BASE, nw, nh },
                      1, 1, 1, ac * (i < 3 ? 0.95f : 0.62f));
  }
  cartaoArte(i, (GfxRect){ cx, cy, w, h }, artePoster(it), ac, agora, sel);
  marcaEstado((GfxRect){ cx, cy, w, h }, it, ac);
  { float f = vtFocoCartao(i, sel);
    TxtLinha l = txt_linha_corta(TXT_DET_META2, it->titulo, 255, 255, 255, 255, w);
    vtTexto(l, cx, cy + h + 10.0f, anim_mistura(214, 255, f) / 255.0f, ac * anim_mistura(0.86f, 1.0f, f)); }
}

// SAGA: o capitulo deitado com o numero dele e, acima da linha, a TRILHA: um
// no por capitulo, cheio no acento quando ja foi visto, e o trecho entre dois
// capitulos vistos aceso. E o "onde eu parei" da franquia sem abrir nada.
static void sagaCard(int i, const CatItem *it, float cx, float cy, float w, float h,
                     float ac, Uint32 agora, int sel, int n) {
  float ar, ag, ab, ty = cy - VT_SAGA_TRILHA * 0.5f - 2.0f;
  int visto = celVisto[i];
  char cap[48];
  ajustes_acento(&ar, &ag, &ab);
  // Trecho ate o proximo capitulo da MESMA linha.
  if (i + 1 < n && celLin[i + 1] == celLin[i]) {
    int aceso = visto && celVisto[i + 1];
    float x1 = cx + w * 0.5f, x2 = x0Atual + celX[i + 1] + celW[i + 1] * 0.5f;
    if (aceso) gfx_cor((GfxRect){ x1, ty - 2.0f, x2 - x1, 4.0f }, 0.5f, ar, ag, ab, ac * 0.9f);
    else gfx_cor((GfxRect){ x1, ty - 1.0f, x2 - x1, 2.0f }, 0.5f, 1, 1, 1, ac * 0.20f);
  }
  // A trilha liga dois capitulos e fica parada; so o cartao responde ao foco e ao OK.
  const GfxTransforma tr = vtCartaoIni(i, (GfxRect){ cx, cy, w, h }, sel);
  { float f = vtFocoCartao(i, sel), d = 16.0f + 6.0f * vtFormaCartao(i, sel);
    GfxRect no = { cx + w * 0.5f - d * 0.5f, ty - d * 0.5f, d, d };
    if (visto) gfx_cor(no, 0.5f, ar, ag, ab, ac);
    else { gfx_cor(no, 0.5f, 0.12f, 0.13f, 0.15f, ac);
           gfx_rect(no, 0, GFX_ANEL, 0, 2.0f / d, 0, 0.5f, 1, 1, 1, ac * anim_mistura(0.45f, 0.95f, f)); } }
  { GfxRect r = cartaoArte(i, (GfxRect){ cx, cy, w, h }, arteDeitada(it), ac, agora, sel);
    char nn[8];
    TxtLinha l;
    float raio = raioCard(r.w, r.h);
    gfx_veu_base(r, raio, 0.5f, 0.75f * ac);
    snprintf(nn, sizeof nn, "%02d", i + 1);
    l = txt_linha(TXT_TITULO2, nn, 246, 247, 250, 255);
    txt_desenhar_alpha(l, r.x + 20.0f, r.y + r.h - l.h - 14.0f, ac * 0.96f);
    if (visto) badges_check_cartao(r, 0, ac);
    else if (it->progresso > 0) badges_progresso(r, it->progresso / 100.0f, ac); }
  snprintf(cap, sizeof cap, i18n("Capítulo %d"), i + 1);
  { TxtLinha e = txt_linha(TXT_MINI, cap, 170, 176, 188, 255);
    TxtLinha t = txt_linha_corta(TXT_CW_TITULO, it->titulo, 255, 255, 255, 255, w);
    char ano[16]; int y = yearOf(it);
    txt_desenhar_alpha(e, cx, cy + h + 12.0f, ac * 0.9f);
    vtTexto(t, cx, cy + h + 12.0f + e.h + 4.0f, anim_mistura(226, 255, vtFocoCartao(i, sel)) / 255.0f, ac);
    if (y != 9999) {
      TxtLinha a; snprintf(ano, sizeof ano, "%d", y);
      a = txt_linha(TXT_MINI, ano, 170, 176, 188, 255);
      txt_desenhar_alpha(a, cx + w - a.w, cy + h + 12.0f, ac * 0.9f);
    } }
  gfx_transforma_por(tr);
}

// MURAL: ladrilho deitado com o nome por dentro, sobre o veu da base. No
// grande o logo do titulo (quando ha) e a linha de meta.
static void muralTile(int i, const CatItem *it, float cx, float cy, float w, float h,
                      float ac, Uint32 agora, int sel) {
  GfxRect r = cartaoArte(i, (GfxRect){ cx, cy, w, h }, arteDeitada(it), ac, agora, sel);
  int grande = i % 5 == ((i / 5) & 1 ? 2 : 0);
  float pad = grande ? 28.0f : 18.0f, yb = r.y + r.h - pad;
  gfx_veu_base(r, raioCard(r.w, r.h), grande ? 0.55f : 0.62f, 0.85f * ac);
  int nome = ajustes_mural_titulos();   // #521
  if (grande && it->meta[0]) {
    TxtLinha m = txt_linha_corta(TXT_HERO_META, it->meta, 222, 226, 234, 255, w - 2 * pad);
    yb -= m.h; txt_desenhar_alpha(m, r.x + pad, yb, ac * 0.92f); yb -= 8.0f;
  }
  if (nome) { GLuint tl = grande && it->logo[0] ? tex_obter_logo_larg(it->logo, 320.0f) : 0;
    float ap = tl ? tex_aspecto(it->logo) : 0.0f;
    if (tl && ap > 0.0f) {
      float wl = vtTelefone() ? fminf(320.0f, r.w - 2 * pad) : 320.0f, hl = wl / ap;
      if (hl > 96.0f) { hl = 96.0f; wl = hl * ap; }
      gfx_rect((GfxRect){ r.x + pad, yb - hl, wl, hl }, tl,
               tex_marca_escura(it->logo) ? GFX_MARCA : GFX_TEXTO, 0, 0, 0, 0, 1, 1, 1, ac);
    } else {
      TxtLinha t = txt_linha_corta(grande ? TXT_TITULO2 : TXT_DET_META2, it->titulo, 255, 255, 255, 255,
                                   w - 2 * pad);
      vtTexto(t, r.x + pad, yb - t.h, anim_mistura(236, 255, vtFocoCartao(i, sel)) / 255.0f, ac);
    } }
}

// DECADAS: o cabecalho da secao. Numeral grande, a contagem e um fio ate o fim
// da grade. `fixo` = a copia presa no topo enquanto a secao rola por baixo.
static void cabecalhoDecada(int k, float x0, float y, float a) {
  char ano[24], qtd[48];
  float ar, ag, ab;
  TxtLinha t, q;
  if (decAno[k]) snprintf(ano, sizeof ano, i18n("Anos %d"), decAno[k]);
  else snprintf(ano, sizeof ano, "%s", i18n("Sem data"));
  snprintf(qtd, sizeof qtd, i18n(decQtd[k] == 1 ? "%d título" : "%d títulos"), decQtd[k]);
  ajustes_acento(&ar, &ag, &ab);
  t = txt_linha(TXT_TITULO2, ano, 244, 245, 248, 255);
  q = txt_linha(TXT_HERO_META, qtd, 176, 182, 194, 255);
  gfx_cor((GfxRect){ x0, y + 16.0f, 6.0f, t.h - 14.0f }, 3.0f / (t.h - 14.0f), ar, ag, ab, a);
  txt_desenhar_alpha(t, x0 + 22.0f, y + 8.0f, a);
  txt_desenhar_alpha(q, x0 + 22.0f + t.w + 20.0f, y + 8.0f + (t.h - q.h) * 0.6f, a * 0.9f);
  gfx_cor((GfxRect){ x0 + 22.0f + t.w + q.w + 44.0f, y + 8.0f + t.h * 0.55f,
                     VT_CW - (22.0f + t.w + q.w + 44.0f), 1.0f }, 0, 1, 1, 1, a * 0.16f);
}

// O SELETOR DE EXIBICAO (direcao A, 14/10): segmentado de vidro com um icone
// por exibicao, na ordem do ciclo; a aberta mostra o nome. Fica na linha do
// anel (`cy`), terminando na borda direita da ilha do relogio. FOCO = a pilula
// cheia da barra de cima; a dica "OK troca" so aparece entao, a esquerda.
// UM CONTROLE SO (dono, 14/10: "esse botao de style tab ta solto"): o estilo
// das abas, quando ha abas, e o ultimo segmento do MESMO trilho.
#ifdef NV_TOUCH_UI
// Telefone: tocar no seletor troca para a proxima exibicao (o trilho aberto
// nao e desenhado la).
static void toqueExibicao(int a, int b) {
  (void)a; (void)b;
  if (!vtTelefone() || !collection || !aberta) return;
  toqueLivre = 0; toquerol_limpar(&toqueAbas);
  tabFocus = 1; tabCursor = cabN();
  alternarExibicao();
}
#endif
static void ponteiroExibClick(int a, int b) {
  (void)a; (void)b;
  if (!collection || vtTelefone() || !aberta) return;
  tabFocus = 1; tabCursor = cabN();
  abrirSeletor();
}
static void ponteiroExibOpHover(int k, int b) {
  (void)b;
  if (!collection || vtTelefone() || !aberta) return;
  tabFocus = 1; tabCursor = cabN(); exibAberta = 1; exibCursor = k;
}
static void ponteiroExibOpClick(int k, int b) {
  (void)b;
  if (!collection || vtTelefone() || !aberta || k < 0 || k >= (int)sizeof LAY_CICLO) return;
  tabFocus = 1; tabCursor = cabN();
  escolherExibicao(LAY_CICLO[k]);
}
static void ponteiroEstiloClick(int i, int b) {
  (void)i; (void)b;
  if (!collection || vtTelefone() || !aberta) return;
  alternarEstiloAbas();
}
// O NOME DA EXIBICAO TROCA NO LUGAR: o velho sai em 80 ms, o novo entra subindo e a
// pilula vai ate a largura nova na mola do texto, em vez de tudo mudar num quadro.
static struct { int lay, sai; float ms, w, v; unsigned q; } exibNome = { -1, -1, 0.0f, 0.0f, 0.0f, 0u };
static float exibNomeLargura(float alvo) {
  int viva = exibNome.lay >= 0 && anim_quadro_id - exibNome.q <= 12u && anim_dt_quadro > 0.0f;
  if (exibNome.lay != lay) { exibNome.sai = viva ? exibNome.lay : -1; exibNome.lay = lay; exibNome.ms = 0.0f; }
  if (!viva) { exibNome.ms = 1.0e6f; exibNome.w = alvo; exibNome.v = 0.0f; }
  else if (exibNome.q != anim_quadro_id) {
    exibNome.ms += anim_dt_quadro * 1000.0f;
    exibNome.w = mov_mola(&exibNome.v, exibNome.w, alvo, anim_dt_quadro, MOV_TEXTO);
    if (fabsf(exibNome.w - alvo) < 0.3f && fabsf(exibNome.v) < 4.0f) { exibNome.w = alvo; exibNome.v = 0.0f; }
  }
  exibNome.q = anim_quadro_id;
  return exibNome.w;
}
static void botaoExibicao(float a, float cy) {
  const float H = NV_CTRL_H, S = 52.0f, P = 4.0f;
  float f = pillAnim, xd = NV_TELA_W - (vtTelefone() ? 48.0f : NV_ILHA_MARGEM_D);
  int est = nAbas() > 0, fe = tabFocus && tabCursor == cabN() + 1, nl = (int)sizeof LAY_CICLO;
  // RECOLHIDO (dono, 15/10): so a exibicao aberta, ate o OK abrir o trilho.
  int noBotao = tabFocus && tabCursor == cabN(), aberto = exibAberta && noBotao && !vtTelefone(), so = !aberto;
  // O trilho abre e fecha pela esquerda, com os outros segmentos acendendo junto.
  float abre = anim_dt_quadro > 0.0f ? exibAbre : (float)aberto;
  float t0 = gfx_vidro_tinta(0.0f) / 255.0f, t1 = gfx_vidro_tinta(1.0f) / 255.0f;
  TxtLinha nome = txt_linha_corta(TXT_AJ_SEG, LAY_NOME[lay], 255, 255, 255, 255, 260.0f);
  float selW = exibNomeLargura(50.0f + nome.w + 20.0f), w = P * 2.0f + S * ((nl - 1) * abre + est) + selW;
  float x = xd - w, sx = x + P;
  GfxRect trilho = { x, cy - H * 0.5f, w, H };
  cabSw = trilho; cabFim = fmaxf(cabFim, trilho.y + trilho.h);
#ifdef NV_TOUCH_UI
  if (vtTelefone()) {
    // The drawing stays unchanged; reserve a 48dp touch target in the header.
    float minimo = 144.0f / vtEscala();
    float hitW = fmaxf(trilho.w, minimo), hitH = fmaxf(trilho.h, minimo);
    float hitX = fminf(trilho.x, NV_TELA_W - 48.0f - hitW);
    float hitY = fmaxf(0.0f, trilho.y + (trilho.h - hitH) * .5f);
    if (lay != VT_LAY_VITRINE) hitY = fminf(hitY, VT_TOPO - 12.0f - hitH);
    ponteiro_alvo(hitX, hitY, hitW, hitH, NULL, toqueExibicao, 0, 0);
  }
#endif
  // O material da ilha do relogio (ilha.c): vidro, ou o plano com aro quando o
  // vidro esta desligado (efeitos minimos, TVs antigas).
  if (ajustes_vidro()) gfx_vidro_painel(trilho, NV_RAIO_PILL, 0.62f, a);
  else { gfx_cor(trilho, NV_RAIO_PILL, 0.12f, 0.124f, 0.143f, 0.92f * a);
         gfx_anel(trilho, NV_RAIO_PILL, 1.5f, 1, 1, 1, 0.085f * a); }
  const GfxTransforma trTrilho = gfx_transforma_ler();
  for (int k = 0; k < nl; k++) {
    int sel = LAY_CICLO[k] == lay;
    float fk = foco_vivo(&exibCursor, k, noBotao && (aberto ? k == exibCursor : sel));
    // Os outros segmentos so acendem com 45% da largura aberta: antes eram icones espremidos.
    float ls = sel ? 1.0f : anim_clamp((abre - 0.45f) / 0.55f, 0.0f, 1.0f);
    if (!sel && abre < 0.01f) continue;
    GfxRect s = { sx, trilho.y + P, sel ? selW : S * abre, H - P * 2.0f };
    if (!vtTelefone() && aberto)
      ponteiro_alvo(s.x, s.y, s.w, s.h, ponteiroExibOpHover, ponteiroExibOpClick, k, 0);
    { const int foc = noBotao && (aberto ? k == exibCursor : sel);
      vtResponde(s, foco_vivo_toque(&exibCursor, k, foc), foc); }   // colados no trilho: so afundam
    float ic = anim_mistura(t0, t1, fk);
    if (sel) gfx_cor(s, NV_RAIO_PILL, 1, 1, 1, 0.14f * (1.0f - fk) * a);
    if (fk > 0.004f) gfx_vidro_pilula_cheia(s, NV_RAIO_PILL, fk, a * ls);
    if (sel) {
      const float sai = exibNome.sai >= 0 ? revela_texto_sai(exibNome.ms) : 0.0f, en = revela_texto_entra(exibNome.ms);
      if (sai > 0.0f) { TxtLinha v = txt_linha_corta(TXT_AJ_SEG, LAY_NOME[exibNome.sai], 255, 255, 255, 255, 260.0f);
        vtTexto(v, s.x + 50.0f, s.y + (s.h - v.h) * 0.5f, ic, a * sai); }
      else if (en > 0.0f) vtTexto(nome, s.x + 50.0f, s.y + (s.h - nome.h) * 0.5f + revela_texto_dy(en), ic, a * en);
    }
    gfx_icone((GfxRect){ s.x + 15.0f, s.y + (s.h - 22.0f) * 0.5f, 22, 22 }, LAY_ICONE[LAY_CICLO[k]],
              ic, ic, ic, (sel ? 1.0f : anim_mistura(0.58f, 1.0f, fk)) * ls * a);
    gfx_transforma_por(trTrilho);
    sx += s.w;
  }
  if (!vtTelefone() && so && sx > trilho.x + P)
    ponteiro_alvo(trilho.x + P, trilho.y + P, sx - (trilho.x + P), H - P * 2.0f,
                  ponteiroCab, ponteiroExibClick, cabN(), 0);
  if (est) {   // o estilo das abas: o ultimo segmento do mesmo trilho
    GfxRect seg = { sx, trilho.y + P, S, H - P * 2.0f };
    float ff = foco_vivo(&exibCursor, 1001, fe), c = anim_mistura(1.0f, t1, ff);
    ponteiro_alvo(seg.x, seg.y, seg.w, seg.h, ponteiroCab, ponteiroEstiloClick, cabN() + 1, 0);
    vtResponde(seg, foco_vivo_toque(&exibCursor, 1001, fe), fe);
    if (ff > 0.004f) gfx_vidro_pilula_cheia(seg, NV_RAIO_PILL, ff, a);
    gfx_cor((GfxRect){ seg.x, seg.y + 10.0f, 1.0f, seg.h - 20.0f }, 0, 1, 1, 1, 0.14f * a * (1.0f - ff));
    gfx_icone((GfxRect){ seg.x + 15.0f, seg.y + (seg.h - 22.0f) * 0.5f, 22, 22 }, "aj_layout-list", c, c, c,
              anim_mistura(0.58f, 1.0f, ff) * a);
    gfx_transforma_por(trTrilho);
  }
  if (f > 0.05f) {   // a dica so no foco, na mesma linha: a grade fica livre
    TxtLinha d = txt_linha(TXT_ILHA_SUB, "OK troca a exibição", 225, 228, 235, 255);
    txt_desenhar_alpha(d, x - 20.0f - d.w, cy - d.h * 0.5f, 0.72f * f * a);
  }
}

static char temMaisVistosFoco;   // dono do foco vivo do botao
static void botaoMaisVistos(float a, float x0, float y, int linha) {
  if (!temMaisVistos()) return;
  float f = !tabFocus && (lay != VT_LAY_VITRINE || (vitFR < vitN && vitLin[vitFR].mais)) ? 1.0f : 0.0f, h = 60.0f;
  const int foc = f > 0.5f;
  f = foco_vivo(&temMaisVistosFoco, linha, foc);
  float livre = fmaxf(1.0f, vtFim() - x0 - 44.0f);
  TxtLinha t = txt_linha_corta(TXT_HERO_META, i18n("Carregar mais"), 255, 255, 255, 255, livre);
  GfxRect botao = { x0, y, t.w + 44.0f, h };
  ponteiro_alvo(botao.x, botao.y, botao.w, botao.h,
                ponteiroMaisVistos, carregarMaisVistos, linha, 0);
  GfxTransforma tr = vtItem(&temMaisVistosFoco, linha, botao, foc, NV_FOCUS_SCALE);
  gfx_cor(botao, NV_RAIO_PILL, 1, 1, 1, 0.07f * a);
  focoAbaFonte(botao, f, a);
  vtTexto(t, botao.x + 22.0f, botao.y + (h - t.h) * 0.5f, vtTinta(214, f), a);
  gfx_transforma_por(tr);
}

static void vitDesenhar(float a, float x0) {
  vitProjetar();
  float w, h, passo, rot, pas = vitPasso(), topo = vitTopo();
  CatItem *hero = vitChave(vitHeroAtual), *ant = vitChave(vitHeroAnt);
  int arte = 0;
  const int redonda = vitRedonda();
  home_vitrine_medida(&w, &h, &passo, &rot, redonda);
  cabCy = vitCabLinhaY();
  float corteTopo = vitCorteTopo(topo);
#ifdef NV_TOUCH_UI
  if (vtTelefone()) {
    vitPonteiroPronto = 0;
    memset(vitPonteiroVisivel, 0, (size_t)vitLinCap * sizeof *vitPonteiroVisivel);
    memset(vitPonteiroTudoVisivel, 0, (size_t)vitLinCap * sizeof *vitPonteiroTudoVisivel);
    for (int r = 0; r < VIT_LIN_MAX; r++) vitToqueX[r].offset = NULL;
    toquerol_vincular(&vitToqueY, (GfxRect){x0, corteTopo,
      NV_TELA_W - x0, NV_TELA_H - corteTopo}, vtEscala(), 0.0f, vitToqueMaxY(), 1, &vitScroll);
    ponteiro_rolagem(toqueVitrineRolar);
  }
#endif
  // A tela inteira ja e pintada pela arte do destaque (e o clear do quadro): so
  // a abertura/saida, com a Home por baixo, precisa do fundo escuro.
  if (a < 0.99f) { GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
    gfx_cor(tela, 0.0f, NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B, vtFundoOpac()); }
  if (hero) {
    if (ant && vitHeroEntra < 1.0f) arte |= home_vitrine_arte(ant, a);
    arte |= home_vitrine_arte(hero, a * (ant ? vitHeroEntra : 1.0f));
  }
  if (!arte) fundoColecao(a);
  degradeMarca(a, home_vitrine_layout() == HOME_LAYOUT_DINAMICA ? NV_TELA_H : NV_SHELF_TOP);
  // O bloco do destaque comeca abaixo do cabecalho (anel e legenda descem ate
  // ~34 px do centro da linha), com folga: logo largo, alto ou nome em texto.
  float textoHero = vitHeroTextoVisivel();
  if (hero && textoHero > 0.004f)
    vitHeroTopo = home_vitrine_texto(hero, topo, cabCy + 34.0f + VIT_CAB_FOLGA, a * textoHero);

  // As fileiras, recortadas abaixo do texto do destaque ou do cabecalho.
  gfx_recorte(0.0f, corteTopo, NV_TELA_W, NV_TELA_H - corteTopo);
  for (int r = 0; r < vitN; r++) {
    float y = topo + r * pas - vitScroll, cy = y + VIT_TITULO_H;
    float ac = a * anim_mistura(0.78f, 1.0f, foco_vivo(vitSx, r, r == vitFR));
    VitLin *l = &vitLin[r];
    TxtLinha tt;
    if (y > NV_TELA_H) break;
    if (y + pas < corteTopo) continue;
    tt = txt_linha_corta(TXT_ROW_TITULO, l->nome[0] ? l->nome : "—", 245, 246, 249, 255, 900);
    txt_desenhar_alpha(tt, x0, y, ac);
    if (l->n > 0) {
#ifdef NV_TOUCH_UI
      if (vtTelefone()) {
        float top = fmaxf(cy, corteTopo), bottom = fminf(cy + h + rot, NV_TELA_H);
        toquerol_vincular(&vitToqueX[r], (GfxRect){x0, top, NV_TELA_W - x0, fmaxf(0.0f, bottom - top)},
                         vtEscala(), 0.0f, vitToqueMaxX(r), 0, &vitSx[r]);
      }
#endif
      for (int c = 0; c < vitColunas(r); c++) {
        float cx = x0 + c * passo - vitSx[r];
        GfxRect base = { cx, cy, w, h }, card = base;
        int sel = r == vitFR && c == vitFC && !tabFocus;
        if (cx + w < 0.0f) continue;
        if (cx > NV_TELA_W) break;
        float left = fmaxf(base.x, x0), right = fminf(base.x + base.w, NV_TELA_W);
        const int itV = r * 256 + c;
        float fv = foco_vivo(&vitFC, itV, sel);
        card = foco_zoom(base, anim_politica_reduzida ? 0.0f : foco_vivo_forma(&vitFC, itV, sel));
        GfxTransforma tr = vtResponde(base, foco_vivo_toque(&vitFC, itV, sel), sel);
        if (fv > 0.0f) {
          if (!redonda || c == l->n) {
            gfx_vidro_elevacao(card, fv, a);
            if (layout_desktop_ativo() && !ponteiro_mouse())
              foco_anel(card, ajustes_raio_poster_px() / (card.w < card.h ? card.w : card.h), fv, a);
          }
        }
        if (c == l->n) {
          float raio = ajustes_raio_poster_px() / card.h;
          gfx_cor(card, raio, 1, 1, 1, ac * anim_mistura(.06f, .16f, fv));
          gfx_rect(card, 0, GFX_ANEL, 0, 2.0f / card.h, 0, raio, 1, 1, 1, ac * .12f);
          TxtLinha seta = txt_linha(TXT_TITULO2, "→", 236, 237, 242, 255);
          TxtLinha rotulo = txt_linha_corta(TXT_ROW_TITULO, i18n("Ver tudo"), 238, 240, 245, 255, w - 24.0f);
          float by = card.y + (card.h - seta.h - 14.0f - rotulo.h) * .5f;
          txt_desenhar_alpha(seta, card.x + (card.w - seta.w) * .5f, by, ac);
          txt_desenhar_alpha(rotulo, card.x + (card.w - rotulo.w) * .5f, by + seta.h + 14.0f, ac);
        } else home_vitrine_cartao(vitItem(r, c), base, card, ac, redonda, fv);
        gfx_transforma_por(tr);
#ifdef NV_TOUCH_UI
        if (vtTelefone() && right > left && base.y + base.h > corteTopo && base.y < NV_TELA_H) {
            if (c == l->n) {
              vitPonteiroTudoVisivel[r] = 1;
              ponteiro_alvo_faixa(left, base.y, right - left, base.h,
                corteTopo, NV_TELA_H, ponteiroVitrineTudo, abrirVitrineTudo,
                r, vitPonteiroGeracao);
              continue;
            }
            guardarChave(&vitPonteiroChave[r][c], vitItem(r, c));
            vitPonteiroVisivel[r][c] = 1;
            ponteiro_alvo_faixa(left, base.y, right - left, base.h,
              corteTopo, NV_TELA_H, ponteiroVitrine, abrirVitrine,
              r * VIT_ITENS + c, vitPonteiroGeracao);
        }
#endif
        if (!vtTelefone() && right > left && base.y + base.h > corteTopo && base.y < NV_TELA_H)
          vitRegistraAlvoTv(r, c, left, right, base.y, base.y + base.h, corteTopo);
      }
    } else if (l->estado == VIT_VAZIA || l->estado == VIT_PRONTA ||
               (vitLin[r].mais && !vitLin[r].n)) {
      const ColSource *s = vitMulti && collection && r < collection->nSources
                            ? &collection->sources[r] : NULL;
      const char *msg = l->semFonte ? mensagemSemFonte(s)
                                    : i18n("Nenhum título nesta lista.");
      TxtLinha m = txt_linha_corta(TXT_DET_META2, msg, 196, 202, 213, 255, 1200);
      txt_desenhar_alpha(m, x0, cy + 12.0f, ac * 0.9f);
      if (l->mais) botaoMaisVistos(ac, x0, cy + 60.0f, r);
    } else {
      // Esqueleto enquanto a fileira espera a vez ou a rede.
      for (int c = 0; c < 8; c++) {
        GfxRect e = { x0 + c * passo, cy, w, h };
        if (e.x > NV_TELA_W) break;
        gfx_cor(e, ajustes_raio_poster_px() / h, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G,
                NV_COR_ESQUELETO_B, ac * 0.7f);
      }
    }
  }
  if (!vitN) {   // nada para repartir em fileiras ainda: diz por que
    const char *msg = semFonte
      ? mensagemSemFonte(collection && source < collection->nSources ? &collection->sources[source] : NULL)
      : desc_vertudo_erro() ? "Não foi possível carregar. OK para tentar novamente."
      : desc_vertudo_carregando() ? "Carregando títulos…" : "Nenhum título nesta lista.";
    txt_desenhar_alpha(txt_linha_corta(TXT_DET_META2, msg, 196, 202, 213, 255, 1200),
                       x0, topo + 20.0f, a);
  }
  gfx_sem_recorte();

  // A faixa de cima: a colecao a que isto pertence e o botao "Exibição".
  { TxtLinha eb = txt_linha(TXT_HERO_META, rotuloGrupo(), 214, 219, 227, 255);
    const char *wm = wordmarkServico();
    GLuint tl = wm[0] ? tex_obter_logo_larg(wm, 420.0f) : 0;
    float ap = tl ? tex_aspecto(wm) : 0.0f;
    if (tl && ap > 0.0f) {   // o wordmark cabe na linha da ilha
      float wl = 420.0f, hl = wl / ap;
      if (hl > NV_ILHA_H) { hl = NV_ILHA_H; wl = hl * ap; }
      gfx_rect((GfxRect){ x0, NV_ILHA_Y, wl, hl }, tl, tex_marca_escura(wm) ? GFX_MARCA : GFX_TEXTO,
               0, 0, 0, 0, .96f, .97f, .98f, a);
    } else {
      // UMA LINHA SO (dono, 14/10): sobretitulo e nome lado a lado, na mesma
      // linha de base, centrados na ilha do relogio; o nome corta antes dela.
      float ex = grupo("Streaming") ? x0 : x0 + eb.w + 20.0f;
      TxtLinha tt = txt_linha_corta(TXT_TITULO3, titulo, 246, 247, 250, 255,
                                    NV_TELA_W - NV_ILHA_MARGEM_D - NV_ILHA_REP_W - 40.0f - ex);
      float ty = NV_ILHA_Y + (NV_ILHA_H - tt.h) * 0.5f, base = ty + tt.h * 0.8f;
      if (!grupo("Streaming")) txt_desenhar_alpha(eb, x0, base - eb.h * 0.8f, a * 0.85f);
      txt_desenhar_alpha(tt, ex, ty, a);
      cabEb = (GfxRect){ x0, base - eb.h * 0.8f, eb.w, eb.h }; cabTt = (GfxRect){ ex, ty, tt.w, tt.h };
    } }
  // Anel e seletor na linha de baixo, como nas outras exibicoes.
  cabFim = 0.0f;
  if (listaDePessoa() && vcTotal > 0 && !vtTelefone()) linhaVistos(x0, cabCy, a);
  botaoExibicao(a, cabCy);
#ifdef NV_TOUCH_UI
  if (vtTelefone()) vitPonteiroPronto = 1;
#endif
}

// --- B8 VER TUDO + B8-M1 (Fluxo 06, Lote 4B) --------------------------------
static unsigned vtCorAlfa(unsigned tok, float mult) {
  if (mult < 0.0f) mult = 0.0f;
  if (mult > 1.0f) mult = 1.0f;
  unsigned a = (unsigned)((float)(tok & 255u) * mult + 0.5f);
  if (a > 255u) a = 255u;
  return (tok & ~255u) | a;
}

static int vtB8Ativo(void) {
  return !vtTelefone() && !servidorAtivo && lay == VT_LAY_GRADE && !vtDirAtivo() &&
         (!collection || estiloAbas() == VT_AB_CHIPS);
}

// --- A COLECAO DE UM DIRETOR (E17lE) -----------------------------------------
// So na TV, com uma fonte e sem filtro de genero: com abas ou generos vale o
// cabecalho de sempre, que tem onde pousar esses controles.
static int vtDirAtivo(void) {
  return layout_tv_ativo() && !vtTelefone() && !vtCb && !vitTudo && !servidorAtivo && listaDePessoa() &&
         (lay == VT_LAY_LINHA || lay == VT_LAY_GRADE) && nAbas() < 1 && !genTem();
}
static float vtDirX(void) {
  float base = VT_DIR_X * vtB8Esc();
  return ajustes_rail_largura_fixa() <= 0.5f ? base : fmaxf(base, vtInicio());
}
static void vtDirAbrir(void) {
  dirRol = dirVel = 0.0f; dirSeguinte = -1; dirCur = DIR_SEGUIR;
  memset(dirAnim, 0, sizeof dirAnim);
  if (!vtDirAtivo()) return;
  tabFocus = 1;
  diretor_pedir(collection->title);
}
static void vtDirOk(void) {
  CatItem it;
  if (dirCur == DIR_SEGUIR) { if (dirSeguinte >= 0 && viewItem(dirSeguinte, &it)) reproduzirItem(&it); }
  else if (dirCur == DIR_EXIB) { tabCursor = cabN(); abrirSeletor(); }
  else {
    int quer = dirCur == DIR_LINHA ? VT_LAY_LINHA : VT_LAY_GRADE;
    if (lay == quer) { if (nItens() > 0) tabFocus = 0; }
    else { escolherExibicao(quer); dirRol = dirVel = 0.0f; }
  }
}
static void ponteiroDir(int cur, int b) { (void)b; tabFocus = 1; dirCur = cur; tabCursor = cabN(); }
static void ponteiroDirClick(int cur, int b) { ponteiroDir(cur, b); vtDirOk(); }

static void vtDirCabecalho(float a, int n) {
  const float e = vtB8Esc(), x = vtDirX(), tx = x + 280.0f * e, larg = NV_TELA_W - tx - 240.0f * e;
  const char *foto = diretor_foto(collection->title), *meta = diretor_meta(collection->title), *con = diretor_conhecido(collection->title);
  const GfxRect rf = { x, 80.0f * e, 240.0f * e, 300.0f * e };
  float ar, ag, ab;
  ajustes_acento(&ar, &ag, &ab);
  if (!foto[0]) foto = col_capa(collection);
  { GLuint t = foto && foto[0] ? tex_obter_larg(foto, 240.0f) : 0;
    if (t) gfx_arte_cover(rf, t, tex_aspecto(foto), (float)NV_R_CARD * e, 0, a);
    else gfx_cor(rf, (float)NV_R_CARD * e / rf.h, GFX_TOK_RGB(NV_C_GLASS_SOLID), a); }
  { char junto[128], alto[160];
    snprintf(junto, sizeof junto, "%s \xc2\xb7 %s", i18n("Diretor"), i18n("Coleção"));
    idioma_maiusc_em(ajustes_idioma(), alto, sizeof alto, junto);
    txt_tracking(TXT_PAPEL_LABEL_S, alto, GFX_TOK_BYTES(NV_C_GLASS_FG_4), tx, 79.0f * e, a * GFX_TOK_A(NV_C_GLASS_FG_4),
                 NV_TRACKING_FLOW00_KICKER); }
  { TxtLinha t = txt_linha_corta_bruta(TXT_TITULO2, titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, larg);
    txt_desenhar_alpha(t, tx, 146.0f * e - (float)t.h * 0.5f, a);
    cabTt = (GfxRect){ tx, 146.0f * e - (float)t.h * 0.5f, (float)t.w, (float)t.h }; }
  // A ficha abre com "Diretor · ", que o alto da pagina ja disse.
  { const char *q = strstr(meta, " \xc2\xb7 ");
    if (q) meta = q + 4;
    if (meta[0]) {
      TxtLinha t = txt_linha_corta_bruta(TXT_PAPEL_BODY_L, meta, GFX_TOK_BYTES(NV_C_GLASS_FG_2), 255, larg);
      txt_desenhar_alpha(t, tx, 202.0f * e - (float)t.h * 0.5f, a * GFX_TOK_A(NV_C_GLASS_FG_2));
    } }
  if (con[0]) {
    char l[300];
    snprintf(l, sizeof l, i18n("Conhecido por  %s"), con);
    TxtLinha t = txt_linha_corta_bruta(TXT_PAPEL_BODY, l, GFX_TOK_BYTES(NV_C_GLASS_FG_5), 255, larg);
    txt_desenhar_alpha(t, tx, 250.0f * e - (float)t.h * 0.5f, a * GFX_TOK_A(NV_C_GLASS_FG_5));
  }
  // A SEGUIR: o primeiro da ordem que ainda nao foi visto, e quanto ja se viu.
  float px = tx;
  { CatItem it;
    if (dirSeguinte >= 0 && dirSeguinte < n && viewItem(dirSeguinte, &it)) {
      char rot[260];
      const float f = dirAnim[DIR_SEGUIR];
      const int ink = ajustes_tinta_foco();
      snprintf(rot, sizeof rot, i18n("A seguir · %s"), it.titulo);
      TxtLinha tb = txt_linha_corta_bruta(TXT_M6_LABEL, rot, ink, ink, ink, 255, 620.0f * e);
      TxtLinha tn = txt_linha_corta_bruta(TXT_M6_LABEL, rot, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 620.0f * e);
      GfxRect b = { tx, 300.0f * e, 68.0f * e + (float)tb.w + 32.0f * e, 56.0f * e };
      ponteiro_alvo(b.x, b.y, b.w, b.h, ponteiroDir, ponteiroDirClick, DIR_SEGUIR, 0);
      GfxTransforma tr = vtItem(dirAnim, DIR_SEGUIR, b, tabFocus == 1 && dirCur == DIR_SEGUIR, vtEscalaChip(b.w, 40.0f * e));
      gfx_cor(b, NV_RAIO_PILL, GFX_TOK_RGB(NV_C_GLASS_CHIP), GFX_TOK_A(NV_C_GLASS_CHIP) * a * (1.0f - f));
      if (f > 0.01f) {
        const unsigned brilho = ((unsigned)(ar * 255.0f) << 24) | ((unsigned)(ag * 255.0f) << 16) | ((unsigned)(ab * 255.0f) << 8) |
                                (unsigned)((NV_C_ACCENT_GLOW & 255u) * f * a);
        gfx_sombra_caixa(b, b.h * 0.5f, 0.0f, 12.0f * e, 24.0f * e, brilho);
        gfx_cor(b, NV_RAIO_PILL, ar, ag, ab, f * a);
      }
      { const float c = ink / 255.0f, g = GFX_TOK_A(NV_C_GLASS_FG);
        const float cr = ((NV_C_GLASS_FG >> 24) & 255u) / 255.0f;
        GfxRect ic = { b.x + 32.0f * e, b.y + (b.h - 24.0f * e) * 0.5f, 24.0f * e, 24.0f * e };
        gfx_icone(ic, "aj_play", cr + (c - cr) * f, cr + (c - cr) * f, cr + (c - cr) * f, g * a); }
      txt_desenhar_alpha(tn, b.x + 68.0f * e, b.y + (b.h - (float)tn.h) * 0.5f, a * (1.0f - f));
      txt_desenhar_alpha(tb, b.x + 68.0f * e, b.y + (b.h - (float)tb.h) * 0.5f, a * f);
      gfx_transforma_por(tr);
      px = b.x + b.w + 40.0f * e;
    } }
  if (n > 0 && vcTotal > 0) {
    char forte[64];
    snprintf(forte, sizeof forte, i18n("%d de %d assistidos"), vcVistos, vcTotal);
    TxtLinha t = txt_linha_bruta(TXT_PAPEL_BODY_L, forte, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    txt_desenhar_alpha(t, px, 320.0f * e - (float)t.h * 0.5f, a);
    const float w = fminf(520.0f * e, NV_TELA_W - px - 120.0f * e), h = 6.0f * e, k = (float)vcVistos / (float)vcTotal;
    gfx_cor((GfxRect){ px, 342.0f * e, w, h }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_DIVIDER), GFX_TOK_A(NV_C_GLASS_DIVIDER) * a);
    if (k > 0.0f) gfx_cor((GfxRect){ px, 342.0f * e, fmaxf(h, w * k), h }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), a);
  }
  // LINHA DO TEMPO | GRADE: o segmentado da pagina, e o seletor completo a direita.
  { static const char *const ROT[2] = { "Linha do tempo", "Grade" };
    TxtLinha t[2];
    float w[2], sx = x + 4.0f * e;
    for (int i = 0; i < 2; i++) { t[i] = txt_linha(TXT_PAPEL_LABEL_S, ROT[i], GFX_TOK_BYTES(NV_C_GLASS_FG), 255); w[i] = (float)t[i].w + 40.0f * e; }
    GfxRect tr = { x, 430.0f * e, w[0] + w[1] + 8.0f * e, 52.0f * e };
    gfx_cor(tr, NV_RAIO_PILL, GFX_TOK_RGB(NV_C_GLASS_CHIP), GFX_TOK_A(NV_C_GLASS_CHIP) * a);
    for (int i = 0; i < 2; i++) {
      const float f = dirAnim[DIR_LINHA + i];
      const int sel = (i == 0) == (lay == VT_LAY_LINHA), ink = ajustes_tinta_foco();
      GfxRect s = { sx, tr.y + 4.0f * e, w[i], 44.0f * e };
      const int foc = tabFocus == 1 && dirCur == DIR_LINHA + i;
      ponteiro_alvo(s.x, s.y, s.w, s.h, ponteiroDir, ponteiroDirClick, DIR_LINHA + i, 0);
      GfxTransforma ant = vtResponde(s, foco_vivo_toque(dirAnim, DIR_LINHA + i, foc), foc);
      if (sel) gfx_cor(s, NV_RAIO_PILL, GFX_TOK_RGB(NV_C_GLASS_SEG_ON), GFX_TOK_A(NV_C_GLASS_SEG_ON) * a * (1.0f - f));
      if (f > 0.01f) gfx_cor(s, NV_RAIO_PILL, ar, ag, ab, f * a);
      txt_desenhar_alpha(t[i], s.x + 20.0f * e, s.y + (s.h - (float)t[i].h) * 0.5f, a * (sel ? 1.0f : GFX_TOK_A(NV_C_GLASS_FG_4)) * (1.0f - f));
      if (f > 0.01f) {
        TxtLinha q = txt_linha(TXT_PAPEL_LABEL_S, ROT[i], ink, ink, ink, 255);
        txt_desenhar_alpha(q, s.x + 20.0f * e, s.y + (s.h - (float)q.h) * 0.5f, a * f);
      }
      gfx_transforma_por(ant);
      sx += w[i];
    }
    botaoExibicao(a, tr.y + tr.h * 0.5f); }
}

static void vtDirDesenhar(float a, Uint32 agora) {
  const float e = vtB8Esc(), x0 = vtDirX(), topo = VT_DIR_TOPO * e, corte = topo - 26.0f * e;
  const GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
  int n = atualizarGrade();
  if (ondaArmada && n > 0) { ondaEm = agora ? agora : 1u; ondaArmada = 0; }
  if (ondaEm && revela_onda_fim(ondaEm, agora)) ondaEm = 0;
  gfx_cor(tela, 0.0f, NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B, vtFundoOpac());
  // O fundo: a arte de uma obra conhecida, quase apagada, que some na base.
  { const char *arte = diretor_hero(collection->title);
    if (!arte[0]) arte = col_banner(collection);
    GLuint t = arte && arte[0] ? tex_obter_hero(arte) : 0;
    if (t) {
      const float pos[2] = { 0.0f, 0.8f };
      const unsigned rgb = NV_C_BG_NEUTRAL & ~255u, al = (unsigned)(a * 255.0f);
      const unsigned cor[2] = { rgb | (unsigned)(al * 0.55f), rgb | al };
      gfx_arte_cover(tela, t, tex_aspecto(arte), 0.0f, 0, 0.36f * a);
      gfx_degrade(tela, 0.0f, 0, 2, pos, cor);
    } }
  gfx_recorte(0.0f, corte, NV_TELA_W, NV_TELA_H - corte);
  gradePonteiroRevisao = gradeRevisao; gradePonteiroValido = 1;
  for (int passe = 0; passe < 2; passe++)   // o cartao em foco por cima dos vizinhos
    for (int i = 0; i < n; i++) {
      const int sel = i == foco && !tabFocus;
      CatItem it;
      GfxRect c0 = { x0 + celX[i] - dirRol, topo + celY[i] - scrollY, celW[i], celH[i] };
      if (sel != passe || c0.x > NV_TELA_W || c0.x + c0.w < 0.0f || c0.y > NV_TELA_H || c0.y + c0.h + 90.0f * e < corte) continue;
      if (!viewItem(i, &it)) continue;
      const float entra = ondaEm ? revela_entra(ondaEm, revela_onda_atraso(celCol[i], celLin[i]), agora) : 1.0f;
      const float ac = a * entra, t = i < VT_UI_MAX ? tlFoco[i] : 0.0f;
      char ano[16], est[96];
      const int y = yearOf(&it);
      c0.y += (1.0f - entra) * NV_ENTRA_DY;
      ponteiro_alvo_faixa(c0.x, c0.y, c0.w, c0.h, corte, NV_TELA_H, ponteiroCartaz, NULL, i, 0);
      vtEntra = entra;
      GfxTransforma tr = vtCartaoIni(i, c0, sel);
      GfxRect c = foco_zoom(c0, vtFormaCartao(i, sel));
      const float raio = raioCard(c0.w, c0.h);
      const char *arte = artePoster(&it);
      GLuint tex = arte && arte[0] ? tex_obter_larg(arte, c0.w) : 0;
      const int ai = i < orderN ? order[i] : i;
      const float aArte = ai < VT_UI_MAX ? revela_arte(&revArte[ai], tex != 0, agora) : 1.0f;
      if (t > 0.01f) gfx_vidro_elevacao(c, t, ac);
      if (!tex || aArte < 0.999f) gfx_cor(c, raio, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, ac);
      if (tex) {
        gfx_tex_aspect_atual = tex_aspecto(arte);
        gfx_rect(c, tex, GFX_CARD, t, 0, 0, raio, 0, 0, 0, ac * aArte);
        gfx_tex_aspect_atual = 0.0f;
      }
      marcaEstado(c, &it, ac);
      if (y == 9999) snprintf(ano, sizeof ano, "\xe2\x80\x94"); else snprintf(ano, sizeof ano, "%d", y);
      { TxtLinha l = txt_linha_bruta(TXT_M6_LABEL, ano, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
        txt_desenhar_alpha(l, c0.x, c0.y + c0.h + 22.0f * e - (float)l.h * 0.5f, ac); }
      estadoLinha(&it, vistoItem(&it), est, sizeof est);
      if (est[0]) {
        TxtLinha l = txt_linha_corta_bruta(TXT_PAPEL_CAPTION, est, GFX_TOK_BYTES(NV_C_GLASS_FG_5), 255, c0.w);
        txt_desenhar_alpha(l, c0.x, c0.y + c0.h + 54.0f * e - (float)l.h * 0.5f, ac * GFX_TOK_A(NV_C_GLASS_FG_5));
      }
      gfx_transforma_por(tr);
    }
  if (!n && desc_vertudo_carregando())
    for (int i = 0; i < 7; i++)
      gfx_esqueleto((GfxRect){ x0 + i * VT_DIR_PASSO_X * e, topo, VT_DIR_CARD_W * e, VT_DIR_CARD_H * e },
                    raioCard(VT_DIR_CARD_W * e, VT_DIR_CARD_H * e), GFX_TOK_RGB(NV_C_GLASS_SOLID), a);
  if (vtEstaVazio(n)) vtVazio(a, topo + 140.0f * e);
  gfx_sem_recorte();
  vtDirCabecalho(a, n);
}

int vertudo_cabecalho_b8(void) { return vertudo_aberta() && vtB8Ativo() && !vtCb; }

static float vtB8Esc(void) {
  float s = gfx_escala_txt();
  return s > 0.01f ? 1.0f / s : 1.0f;
}

static GfxRect vtB8PanRect(void) {
  float e = vtB8Esc();
  if (vtCb) return (GfxRect){ NV_TELA_W, VT_B8_PAN_Y * e, 0.0f, 0.0f };   // sem painel
  float w = VT_B8_PAN_W * e;
  float x = NV_TELA_W - (48.0f + VT_B8_PAN_W) * e;
  return (GfxRect){ x, VT_B8_PAN_Y * e, w, VT_B8_PAN_H * e };
}

static float vtB8X0(void) {
  float e = vtB8Esc();
  float base = VT_B8_GRADE_X * e;
  if (!layout_desktop_ativo() && ajustes_rail_largura_fixa() <= 0.5f) return base;
  return fmaxf(base, vtInicio());
}

static GfxRect vtB8ChipsRect(void) {
  float e = vtB8Esc();
  float x = vtB8X0();
  GfxRect pan = vtB8PanRect();
  float maxW = pan.x - 40.0f * e - x;
  float w = fminf(VT_B8_CHIPS_W * e, maxW);
  if (w < 120.0f * e) w = 120.0f * e;
  return (GfxRect){ x, VT_B8_CHIPS_Y * e, w, VT_B8_CHIPS_H * e };
}

static float vtB8GradeY(void) {
  float e = vtB8Esc();
  if (vtCb) return 220.0f * e;   // CF-20: cartazes em y 220
  float y = VT_B8_GRADE_Y * e;
  if (nAbas() > 0 && genTem()) y += 68.0f * e;
  return y;
}

static float vtB8CardW(void) { return (vtCb ? 256.0f : VT_B8_CARD_W) * vtB8Esc(); }
static float vtB8CardH(void) { return (vtCb ? 384.0f : VT_B8_CARD_H) * vtB8Esc(); }
static float vtB8PassoX(void) { return (vtCb ? 284.8f : VT_B8_PASSO_X) * vtB8Esc(); }
static float vtB8PassoY(void) { return (vtCb ? VT_CB_PASSO_Y : VT_B8_PASSO_Y) * vtB8Esc(); }

static int vtB8Cols(void) {
  float e = vtB8Esc();
  if (vtCb) return 6;   // CF-20: seis colunas de 256 em passo de 284
  float x0 = vtB8X0();
  GfxRect pan = vtB8PanRect();
  float disp = pan.x - 40.0f * e - x0;
  float gap = vtB8PassoX() - vtB8CardW();
  int cols = (int)((disp + gap + 0.5f) / vtB8PassoX());
  if (cols < 1) cols = 1;
  if (cols > VT_COLS_MAX) cols = VT_COLS_MAX;
  return cols;
}

// `peso` = a forma (foco_vivo_forma): passa um pouco de 1 ao chegar.
static GfxRect vtB8CartazFocoRect(GfxRect r0, float peso, int reduzido) {
  if (reduzido || peso <= 0.0001f) return r0;
  float esc = 1.0f + 0.08f * peso;
  float w = r0.w * esc, h = r0.h * esc;   // sem arredondar: em pixels inteiros o crescimento vinha aos degraus
  return (GfxRect){ r0.x - (w - r0.w) * 0.5f, r0.y - (h - r0.h) * 0.5f, w, h };
}

static const char *vtOrigemRotulo(void) {
  if (servidorAtivo) return "Servidores pessoais";
  if (!collection) {
    if (!strcmp(vtTipo, "series")) return "Séries";
    if (!strcmp(vtTipo, "movie")) return "Filmes";
    if (ranked) return "Ranking";
    CatItem first;
    if (nItens() > 0 && viewItem(0, &first)) {
      if (!strcmp(first.tipo, "series")) return "Séries";
      if (!strcmp(first.tipo, "movie")) return "Filmes";
    }
    return "Catálogo";
  }
  if (collection->sources && source >= 0 && source < collection->nSources) {
    const ColSource *s = &collection->sources[source];
    if (!strcmp(s->prov, "trakt") || s->traktLista > 0) return "Lista do Trakt";
  }
  if (grupo("Directors")) return "Filmografia";
  if (grupo("Awards")) return "Prêmios";
  if (grupo("Genres")) return "Gênero";
  if (grupo("Streaming")) return "Streaming";
  if (ranked) return "Ranking";
  if (grupo("Film Collections") || grupo("TV Collections") || grupo("Collections"))
    return "Coleção";
  if (collection->local || collection->extra ||
      !strcmp(collection->groupId, "listas_fixadas") ||
      !collection->group[0] || !strcasecmp(collection->group, "Nuvio") ||
      !strcasecmp(collection->group, "Lists") || !strcasecmp(collection->group, "Listas"))
    return "Lista do Nuvio";
  return "Coleção";
}

/* Foco do cartaz da grade B8: a luz e o tamanho do mesmo item, como no resto do app.
 * Ate 12/2026 havia um relogio proprio de 160 ms por titulo, que dava um passo por item
 * e engasgava com a seta presa. */
static char vtB8Foco;
static float vtB8Forma(int i, int sel) {
  return anim_politica_reduzida ? 0.0f : foco_vivo_forma(&vtB8Foco, i, sel);
}

/* Maquina de transicao B8-M1 (painel06 + separacao de download por pedidoSeq/ID). */
typedef struct {
  int valido;
  int emTransicao;
  int redirecionado;
  int textoMesmo;
  uint32_t pedidoSeq;
  uint32_t inicioMs;
  CatItem antItem, novoItem;
  VtChave antChave, novoChave;
  int antPos, novoPos;
  float textoAlphaBase;
  Faixa06 arteFaixa;
  Faixa06 escalaFaixa;
  Faixa06 textoFaixa;
  Painel06 amostra;
  float alphaAntArte;
  float alphaNovoArte;
  float antEscala;
  float escalaVisivel;
  const CatItem *textoItem;
  int textoPos;
} VtPainelB8;
static VtPainelB8 panB8;
// A arte do painel so troca quando a proxima ja chegou: a que esta na tela segue
// inteira por baixo e a nova a cobre. Antes ela apagava no relogio da troca e o
// painel ficava vazio ate a textura aparecer, de uma vez.
#define VT_PAN_ARTE_MS    180.0f
#define VT_PAN_ESPERA_MS  700u    // rede lenta: depois disto a arte velha sai mesmo assim
static struct { char velha[512], nova[512]; float t, some; Uint32 desde; } panArte;
static struct { char url[512]; float nome, logo; Uint32 desde; } panLogo;

// Rampa que tambem vale em movimento reduzido: la a cena troca em fusao curta.
static float vtRampa(float p, float alvo, float ms) {
  float passo = anim_dt_quadro * 1000.0f / (anim_politica_reduzida ? fminf(ms, (float)NV_MOTION_FADE_REDUCED_MS) : ms);
  if (passo <= 0.0f) return alvo;
  return alvo > p ? fminf(p + passo, alvo) : fmaxf(p - passo, alvo);
}

static void vtPainelInvalidarPedido(void) {
  panB8.pedidoSeq++;
  if (!panB8.pedidoSeq) panB8.pedidoSeq = 1u;
}

static void vtPainelZerar(void) {
  uint32_t seq = panB8.pedidoSeq + 1u;
  if (!seq) seq = 1u;
  memset(&panB8, 0, sizeof panB8);
  panB8.pedidoSeq = seq;
  panB8.antEscala = 1.0f;
  panB8.escalaVisivel = 1.0f;
  memset(&panArte, 0, sizeof panArte);
  memset(&panLogo, 0, sizeof panLogo);
}

// Trocar de fonte com a tela aberta: o painel fica com o ultimo titulo e apaga (vtPanA).
static void vtB8LimparEscolha(void) {
  panAcaoFoco = 0;
  panAcao = 0;
  genRol = 0.0f;
  vtLimparReproduzirPendente();
}

static int vtSaiN;   // cartazes vistos por ultimo: esvanecem sobre o esqueleto da troca
static void vtB8LimparEstado(void) {
  vtB8LimparEscolha();
  vtPainelZerar();
  vtSaiN = 0;
}

static int vtPainelAplicarDados(uint32_t pedidoSeq, const CatItem *dados) {
  if (!panB8.valido || !dados || !pedidoSeq || pedidoSeq != panB8.pedidoSeq) return 0;
  if (!mesmaChave(&panB8.novoChave, dados)) return 0;
  panB8.novoItem = *dados;
  if (!panB8.emTransicao) panB8.antItem = *dados;
  return 1;
}

static void vtPainelAtualizarSalvo(const CatItem *it, int salvo) {
  if (!panB8.valido || !it) return;
  if (mesmaChave(&panB8.novoChave, it)) panB8.novoItem.naLista = salvo;
  if (mesmaChave(&panB8.antChave, it)) panB8.antItem.naLista = salvo;
}

static void vtPainelAmostra(uint32_t agora, int reduzido) {
  if (!panB8.valido) {
    memset(&panB8.amostra, 0, sizeof panB8.amostra);
    panB8.alphaAntArte = 0.0f;
    panB8.alphaNovoArte = 0.0f;
    panB8.antEscala = 1.0f;
    panB8.escalaVisivel = 1.0f;
    panB8.textoItem = NULL;
    panB8.textoPos = 0;
    return;
  }
  if (!panB8.emTransicao) {
    panB8.amostra = (Painel06){ 1.0f, 1.0f, reduzido ? 1.0f : 1.08f, 1 };
    panB8.alphaAntArte = 0.0f;
    panB8.alphaNovoArte = 1.0f;
    panB8.escalaVisivel = panB8.amostra.escalaNova;
    panB8.antEscala = panB8.escalaVisivel;
    panB8.textoItem = &panB8.novoItem;
    panB8.textoPos = panB8.novoPos;
    return;
  }
  uint32_t dt = agora - panB8.inicioMs;
  uint32_t dur = reduzido ? 120u : 160u;
  Painel06 p = painel06(dt, reduzido);
  if (panB8.redirecionado) {
    float arteVal = valor06(panB8.arteFaixa, agora);
    float escVal = reduzido ? 1.0f : valor06(panB8.escalaFaixa, agora);
    p.arte = arteVal;
    p.escalaNova = escVal;
    if (panB8.textoMesmo) {
      p.textoNovo = 1;
      p.alphaTexto = valor06(panB8.textoFaixa, agora);
    } else if (!p.textoNovo) {
      p.alphaTexto = panB8.textoAlphaBase * p.alphaTexto;
    }
  }
  panB8.amostra = p;
  panB8.alphaNovoArte = p.arte;
  panB8.alphaAntArte = 1.0f - p.arte;
  panB8.escalaVisivel = p.escalaNova;
  panB8.textoItem = p.textoNovo ? &panB8.novoItem : &panB8.antItem;
  panB8.textoPos = p.textoNovo ? panB8.novoPos : panB8.antPos;
  if (dt >= dur) {
    panB8.emTransicao = 0;
    panB8.redirecionado = 0;
    panB8.textoMesmo = 0;
    panB8.antItem = panB8.novoItem;
    panB8.antChave = panB8.novoChave;
    panB8.antPos = panB8.novoPos;
    panB8.antEscala = panB8.escalaVisivel;
  }
}

static void vtPainelSelecionar(const CatItem *it, int pos, uint32_t agora, int reduzido) {
  if (!it) { vtPainelZerar(); return; }
  if (!panB8.valido) {
    vtPainelInvalidarPedido();
    panB8.valido = 1;
    panB8.emTransicao = 0;
    panB8.redirecionado = 0;
    panB8.textoMesmo = 0;
    panB8.inicioMs = agora;
    panB8.novoItem = panB8.antItem = *it;
    guardarChave(&panB8.novoChave, it);
    panB8.antChave = panB8.novoChave;
    panB8.novoPos = panB8.antPos = pos;
    vtPainelAmostra(agora, reduzido);
    return;
  }
  if (mesmaChave(&panB8.novoChave, it)) {
    vtPainelAplicarDados(panB8.pedidoSeq, it);
    panB8.novoPos = pos;
    if (!panB8.emTransicao) panB8.antPos = pos;
    vtPainelAmostra(agora, reduzido);
    return;
  }
  uint32_t dur = reduzido ? 120u : 160u;
  if (panB8.emTransicao) {
    vtPainelAmostra(agora, reduzido);
    int visNovo = panB8.amostra.textoNovo;
    float visTextoA = panB8.amostra.alphaTexto;
    float visEscala = panB8.escalaVisivel;
    float antEscVis = panB8.antEscala;
    float arteIni = 0.0f;
    float escalaIni = 1.0f;
    int voltouAoVisivel = !visNovo && mesmaChave(&panB8.antChave, it);
    CatItem visItem = (visNovo || voltouAoVisivel) ? panB8.novoItem : panB8.antItem;
    VtChave visChave = (visNovo || voltouAoVisivel) ? panB8.novoChave : panB8.antChave;
    int visPos = (visNovo || voltouAoVisivel) ? panB8.novoPos : panB8.antPos;
    if (voltouAoVisivel) {
      arteIni = panB8.alphaAntArte;
      escalaIni = reduzido ? 1.0f : antEscVis;
      panB8.antEscala = reduzido ? 1.0f : visEscala;
    } else if (visNovo) {
      panB8.antEscala = reduzido ? 1.0f : visEscala;
    } else {
      panB8.antEscala = reduzido ? 1.0f : antEscVis;
    }
    panB8.antItem = visItem;
    panB8.antChave = visChave;
    panB8.antPos = visPos;
    panB8.novoItem = *it;
    guardarChave(&panB8.novoChave, it);
    panB8.novoPos = pos;
    panB8.inicioMs = agora;
    panB8.emTransicao = 1;
    panB8.redirecionado = 1;
    panB8.textoMesmo = voltouAoVisivel;
    panB8.textoAlphaBase = visTextoA;
    panB8.arteFaixa = (Faixa06){ arteIni, arteIni, agora, 0u, LINEAR06 };
    alvo06(&panB8.arteFaixa, agora, 1.0f, dur, LINEAR06);
    panB8.escalaFaixa = (Faixa06){ escalaIni, escalaIni, agora, 0u, LINEAR06 };
    alvo06(&panB8.escalaFaixa, agora, reduzido ? 1.0f : 1.08f, dur,
           reduzido ? LINEAR06 : ENTRA06);
    panB8.textoFaixa = (Faixa06){ visTextoA, visTextoA, agora, 0u, LINEAR06 };
    alvo06(&panB8.textoFaixa, agora, 1.0f, dur, LINEAR06);
  } else {
    panB8.antItem = panB8.novoItem;
    panB8.antChave = panB8.novoChave;
    panB8.antPos = panB8.novoPos;
    panB8.antEscala = reduzido ? 1.0f : panB8.escalaVisivel;
    panB8.novoItem = *it;
    guardarChave(&panB8.novoChave, it);
    panB8.novoPos = pos;
    panB8.inicioMs = agora;
    panB8.emTransicao = 1;
    panB8.redirecionado = 0;
    panB8.textoMesmo = 0;
    panB8.textoAlphaBase = 1.0f;
  }
  vtPainelInvalidarPedido();
  vtPainelAmostra(agora, reduzido);
}

static void vtPainelSincronizar(uint32_t agora) {
  CatItem it;
  int n = nItens();
  int red = ajustes_animacoes_reduzidas();
  // Lista nova a caminho: o ultimo titulo fica para o painel poder apagar.
  if (n < 1 && desc_vertudo_carregando()) return;
  if (n < 1 || foco < 0 || foco >= n || !viewItem(foco, &it)) {
    vtPainelZerar();
    return;
  }
  vtPainelSelecionar(&it, foco, agora, red);
}

static void ponteiroVoltar(int a, int b) {
  (void)a; (void)b;
  if (!aberta) return;
  if (vitVoltarTudo()) return;
  panAcaoFoco = 0; panAcao = 0;
  vitCancelar();
  aberta = 0;
  vtLimparReproduzirPendente();
}

static void ponteiroGeneroChipHover(int sel, int b) {
  (void)b;
  if (!genTem()) return;
  tabFocus = 3; panAcaoFoco = 0;
  genSel = sel;
}

static void ponteiroGeneroChipClick(int sel, int b) {
  (void)b;
  if (!genTem()) return;
  tabFocus = 3; panAcaoFoco = 0;
  genAplicar(sel);
}

static void ponteiroPanAcaoHover(int acao, int b) {
  (void)b;
  if (!aberta || !vtB8Ativo() || nItens() < 1) return;
  if (acao < 0 || acao >= VT_PAN_ACOES_N) return;
  tabFocus = 0; panAcaoFoco = 1; panAcao = acao;
}

static void ponteiroPanAcaoClick(int acao, int b) {
  (void)b;
  if (!aberta || !vtB8Ativo() || nItens() < 1) return;
  if (acao < 0 || acao >= VT_PAN_ACOES_N) return;
  tabFocus = 0; panAcaoFoco = 1; panAcao = acao;
  if (acao == VT_PAN_ACAO_PLAY) reproduzirFocado();
  else if (acao == VT_PAN_ACAO_DETALHES) abrirFocado();
  else if (acao == VT_PAN_ACAO_SALVAR) alternarSalvoFocado();
}

static const char *vtGeneroRotuloDe(int sel) {
  if (sel == -2 && collection) {
    const char *g = collection->sources[source].genre;
    return genEhTodos(g) ? i18n("Todos") : desc_genero_pt(g);
  }
  if (sel < 0 || sel >= genN) return i18n("Todos");
  if (genEhTodos(genOps[sel])) return i18n("Todos");
  { const char *pt = desc_genero_pt(genOps[sel]); return pt && pt[0] ? pt : genOps[sel]; }
}

// LISTA VAZIA (whY7u, OglJy): disco com o icone e a frase no meio da area da
// grade; o cabecalho diz so o estado. `y` = centro do disco.
static void vtVazio(float a, float y) {
  const float e = vtB8Esc(), cx = 796.0f * e, d = 96.0f * e, ic = 48.0f * e;
  const int erro = !semFonte && desc_vertudo_erro();
  const char *msg = semFonte ? mensagemSemFonte(collection ? fonteAtual() : NULL)
                  : erro ? i18n("Não foi possível carregar. OK para tentar novamente.")
                  : i18n("Nenhum título nesta lista.");
  TxtLinha t = txt_linha_corta_bruta(TXT_M6_TITULO, msg, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 1300.0f * e);
  gfx_cor((GfxRect){ cx - d * 0.5f, y - d * 0.5f, d, d }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_CHIP), GFX_TOK_A(NV_C_GLASS_CHIP) * a);
  gfx_icone((GfxRect){ cx - ic * 0.5f, y - ic * 0.5f, ic, ic }, semFonte ? "aj_puzzle" : erro ? "aj_rotate-cw" : "aj_inbox",
            GFX_TOK_RGB(NV_C_GLASS_FG), a);
  txt_desenhar_alpha(t, cx - (float)t.w * 0.5f, y + 81.0f * e - (float)t.h * 0.5f, a);
}
// O endereco da fonte ainda pode chegar (a sonda do manifesto): isso e espera, nao vazio.
static int vtFonteACaminho(void) { return semFonte && !strcmp(mensagemSemFonte(fonteAtual()), i18n("Carregando…")); }
static int vtEstaVazio(int n) { return n < 1 && !temMaisVistos() && !desc_vertudo_carregando() && !vtFonteACaminho(); }

static void vtB8DesenharCabecalho(float a, int n) {
  float e = vtB8Esc();
  float x = VT_B8_CAB_X * e;
  float y = VT_B8_CAB_Y * e;
  float h = VT_B8_CAB_H * e;
  float dirLimite = NV_TELA_W - 220.0f * e;
  float ico = 24.0f * e;
  GfxRect btVoltar = { x, y, 44.0f * e, h };
  ponteiro_alvo(btVoltar.x, btVoltar.y, btVoltar.w, btVoltar.h, NULL, ponteiroVoltar, 0, 0);
  gfx_icone((GfxRect){ x, y + (h - ico) * 0.5f, ico, ico },
            "aj_chevron-left", GFX_TOK_RGB(NV_C_GLASS_FG_66), GFX_TOK_A(NV_C_GLASS_FG_66) * a);

  float tx = x + 40.0f * e;
  // O corte de texto da Inter (TXT_VOD_*) e o das pranchas B8.
  TxtEstilo estTit = TXT_VOD_40B, estSub = TXT_VOD_21R;
  char subTxt[220];
  if (semFonte) {
    snprintf(subTxt, sizeof subTxt, "%s", vtFonteACaminho() ? i18n("Carregando…") : i18n("Indisponível"));   // a frase inteira esta em vtVazio
  } else if (desc_vertudo_erro()) {
    snprintf(subTxt, sizeof subTxt, "%s", i18n("Indisponível"));
  } else if (!n && !vtEstaVazio(n)) {
    snprintf(subTxt, sizeof subTxt, "%s", i18n(desc_vertudo_carregando() ? "Carregando títulos…" : "Nenhum título nesta lista."));
  } else if (!n) {
    snprintf(subTxt, sizeof subTxt, i18n("%d títulos"), 0);
  } else {
    char cont[64];
    snprintf(cont, sizeof cont, i18n(n == 1 ? "%d título" : "%d títulos"), n);
    snprintf(subTxt, sizeof subTxt, "%s · %s", i18n(vtOrigemRotulo()), cont);
  }
  TxtLinha subMed = txt_linha_corta_bruta(estSub, subTxt, GFX_TOK_BYTES(NV_C_GLASS_FG_66), 255, 520.0f * e);
  float gap = 16.0f * e;
  float maxTitW = fmaxf(160.0f * e, dirLimite - tx - gap - (float)subMed.w);
  TxtLinha tt = txt_linha_corta_bruta(estTit, titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, maxTitW);
  float ty = y + (h - (float)tt.h) * 0.5f;
  txt_desenhar_alpha(tt, tx, ty, a);
  cabTt = (GfxRect){ tx, ty, (float)tt.w, (float)tt.h };
  cabEb = (GfxRect){ 0 };
  if (subMed.w > 0) {
    float sx = tx + (float)tt.w + gap;
    float maxSubW = fmaxf(80.0f * e, dirLimite - sx);
    TxtLinha sub = txt_linha_corta_bruta(estSub, subTxt, GFX_TOK_BYTES(NV_C_GLASS_FG_66), 255, maxSubW);
    float sy = y + (h - (float)sub.h) * 0.5f;
    txt_desenhar_alpha(sub, sx, sy, GFX_TOK_A(NV_C_GLASS_FG_66) * a);
    cabEb = (GfxRect){ sx, sy, (float)sub.w, (float)sub.h };
  }
}

static void vtB8DesenharChip(GfxRect p, const char *rotulo, float f, int selecionado, float a, float padX) {
  float e = vtB8Esc(), ar, ag, ab, larg = fmaxf(20.0f * e, p.w - padX);
  ajustes_acento(&ar, &ag, &ab);
  // Selecao sem superficie propria: o chip escolhido so ganha peso e tinta.
  unsigned bg = ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP;
  gfx_cor(p, NV_RAIO_PILL, GFX_TOK_RGB(bg), GFX_TOK_A(bg) * a * (1.0f - f));
  gfx_cor(p, NV_RAIO_PILL, ar, ag, ab, a * f);
  // Sem selecao os dois pesos se fundem; com ela o peso ja e o cheio e so a tinta anda.
  float fraco = selecionado ? 0.0f : 1.0f - f;
  if (fraco > 0.005f) {
    TxtLinha t = txt_linha_corta_bruta(TXT_VOD_22M, rotulo, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, larg);
    txt_desenhar_alpha(t, p.x + (p.w - (float)t.w) * 0.5f, p.y + (p.h - (float)t.h) * 0.5f, GFX_TOK_A(NV_C_GLASS_FG_88) * a * fraco);
  }
  if (fraco < 0.995f) {
    TxtLinha t = txt_linha_corta_bruta(TXT_VOD_22B, rotulo, 255, 255, 255, 255, larg);
    float k = selecionado ? f : 1.0f, tinta = (float)ajustes_tinta_foco() / 255.0f;
    txt_desenhar_tom(t, p.x + (p.w - (float)t.w) * 0.5f, p.y + (p.h - (float)t.h) * 0.5f,
                     anim_mistura(GFX_TOK_R(NV_C_GLASS_FG), tinta, k), anim_mistura(GFX_TOK_G(NV_C_GLASS_FG), tinta, k),
                     anim_mistura(GFX_TOK_B(NV_C_GLASS_FG), tinta, k), a * (1.0f - fraco));
  }
}

static void vtB8DesenharFadeChips(GfxRect area, int maisEsq, int maisDir, float a) {
  float e = vtB8Esc();
  float fw = 160.0f * e;
  if (fw > area.w * 0.4f) fw = area.w * 0.4f;
  static const float pos[2] = { 0.0f, 1.0f };
  if (maisDir) {
    unsigned cores[2] = { vtCorAlfa(NV_C_BG_NEUTRAL, 0.0f), vtCorAlfa(NV_C_BG_NEUTRAL, a) };
    gfx_degrade((GfxRect){ area.x + area.w - fw, area.y, fw, area.h }, 0.0f, 1, 2, pos, cores);
  }
  if (maisEsq) {
    unsigned cores[2] = { vtCorAlfa(NV_C_BG_NEUTRAL, a), vtCorAlfa(NV_C_BG_NEUTRAL, 0.0f) };
    gfx_degrade((GfxRect){ area.x, area.y, fw, area.h }, 0.0f, 1, 2, pos, cores);
  }
}

// O recorte da faixa deixa passar o que o chip em foco cresce (meio vao de cada lado).
static void vtB8RecorteChips(GfxRect area, float vao, int maisEsq) {
  float f = vao * 0.5f, esq = maisEsq ? 0.0f : f;
  gfx_recorte(area.x - esq, area.y - f, area.w + esq, area.h + 2.0f * f);
}
static void vtB8DesenharChipsFontes(float a, GfxRect area) {
  if (!collection || nAbas() < 1) return;
  float e = vtB8Esc();
  float pad = 24.0f * e, gap = (float)NV_SP_BUTTONS * e, textoW = fminf(360.0f * e, area.w - pad * 2.0f);
  float larg[COL_SOURCE_MAX], pos[COL_SOURCE_MAX], px = 0.0f;
  static char rot[COL_SOURCE_MAX][180];
  int na = collection->nSources > COL_SOURCE_MAX ? COL_SOURCE_MAX : collection->nSources;
  abaRotulos(rot, na);
  for (int i = 0; i < na; i++) {
    TxtEstilo estMed = i == source ? TXT_VOD_22B : TXT_VOD_22M;
    larg[i] = (float)txt_linha_corta_bruta(estMed, rot[i], GFX_TOK_BYTES(NV_C_GLASS_FG), 255, textoW).w + pad * 2.0f;
    pos[i] = px;
    px += larg[i] + gap;
  }
  int alvo = (tabFocus == 1 && tabCursor >= 0 && tabCursor < na) ? tabCursor : source;
  if (alvo < 0 || alvo >= na) alvo = 0;
  float totalW = fmaxf(0.0f, px - gap);
  float fimMax = fmaxf(0.0f, totalW - area.w);
#ifdef NV_TOUCH_UI
  if (!toquerol_livre(&toqueAbas))
#endif
    vtRolar(&tabRol, &rolAbas, abaRolRecentrar(tabRol, pos[alvo], pos[alvo] + larg[alvo], fimMax, area.w));
#ifdef NV_TOUCH_UI
  tabRol = anim_clamp(tabRol, 0.0f, fimMax);
  toquerol_vincular(&toqueAbas, area, gfx_escala(), 0.0f, fimMax, 0, &tabRol);
#endif
  int maisEsq = tabRol > 0.5f, maisDir = totalW - tabRol > area.w + 0.5f;
  vtB8RecorteChips(area, gap, maisEsq);
  for (int i = 0; i < na; i++) {
    float cx = area.x + pos[i] - tabRol;
    if (cx + larg[i] <= area.x || cx >= area.x + area.w) continue;
    GfxRect pill = { cx, area.y, larg[i], area.h };
    float f = tabAnim[i];
    int sel = source == i;
    float hl = fmaxf(pill.x, area.x), hr = fminf(pill.x + pill.w, area.x + area.w);
    if (hr > hl) ponteiro_alvo(hl, pill.y, hr - hl, pill.h, ponteiroAba, NULL, i, 0);
    GfxTransforma tr = vtItem(tabAnim, i, pill, abaEmFoco(i), vtEscalaChip(pill.w, gap));
    vtB8DesenharChip(pill, rot[i], f, sel, a, pad);
    gfx_transforma_por(tr);
  }
  vtB8DesenharFadeChips(area, maisEsq, maisDir, a);
  gfx_sem_recorte();
}

static void vtB8DesenharChipsGenero(float a, GfxRect area) {
  if (!genTem()) return;
  float e = vtB8Esc();
  float pad = 24.0f * e, gap = (float)NV_SP_BUTTONS * e, textoW = fminf(340.0f * e, area.w - pad * 2.0f);
  int lo = genTemCustom ? -2 : (genObrigatorio ? 0 : -1);
  int sels[GEN_MAX + 2];
  float larg[GEN_MAX + 2], pos[GEN_MAX + 2], px = 0.0f;
  int nc = 0, alvoIdx = 0;
  for (int s = lo; s < genN && nc < GEN_MAX + 2; s++) {
    if (s == -1 && genObrigatorio) continue;
    const char *lbl = vtGeneroRotuloDe(s);
    sels[nc] = s;
    larg[nc] = (float)txt_linha_corta_bruta(s == genSel ? TXT_VOD_22B : TXT_VOD_22M, lbl, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, textoW).w + pad * 2.0f;
    pos[nc] = px;
    if (s == genSel) alvoIdx = nc;
    px += larg[nc] + gap;
    nc++;
  }
  if (!nc) return;
  float totalW = fmaxf(0.0f, px - gap);
  float fimMax = fmaxf(0.0f, totalW - area.w);
  vtRolar(&genRol, &rolGen, abaRolRecentrar(genRol, pos[alvoIdx], pos[alvoIdx] + larg[alvoIdx], fimMax, area.w));
  int maisEsq = genRol > 0.5f, maisDir = totalW - genRol > area.w + 0.5f;
  vtB8RecorteChips(area, gap, maisEsq);
  for (int k = 0; k < nc; k++) {
    float cx = area.x + pos[k] - genRol;
    if (cx + larg[k] <= area.x || cx >= area.x + area.w) continue;
    GfxRect pill = { cx, area.y, larg[k], area.h };
    float f = foco_vivo(genOps, sels[k], tabFocus == 3 && sels[k] == genSel);
    int sel = sels[k] == genSel;
    float hl = fmaxf(pill.x, area.x), hr = fminf(pill.x + pill.w, area.x + area.w);
    if (hr > hl) ponteiro_alvo(hl, pill.y, hr - hl, pill.h, ponteiroGeneroChipHover, ponteiroGeneroChipClick, sels[k], 0);
    GfxTransforma tr = vtItem(genOps, sels[k], pill, tabFocus == 3 && sels[k] == genSel, vtEscalaChip(pill.w, gap));
    vtB8DesenharChip(pill, vtGeneroRotuloDe(sels[k]), f, sel, a, pad);
    gfx_transforma_por(tr);
  }
  vtB8DesenharFadeChips(area, maisEsq, maisDir, a);
  gfx_sem_recorte();
}

static void vtCbCartaz(int i, const CatItem *it, GfxRect r, float ac, Uint32 agora, float f, float forma);
static void vtCbCabecalhoCorpo(float a, int n, float x, float e);
static void vtB8DesenharCartazCorpo(int i, const CatItem *it, GfxRect r0, float ac,
                                    Uint32 agora, float peso, float forma, int reduzido);
// `entra` = a chegada do cartaz na onda (0,965 a 1). O cartaz inteiro (arte e nome) nasce
// nessa escala, afunda com o OK e cede na ponta; so o crescimento do foco e da arte.
static void vtB8DesenharCartaz(int i, const CatItem *it, GfxRect r0, float ac,
                               Uint32 agora, int sel, float peso, int reduzido, float entra) {
  GfxTransforma tr = vtResponde(r0, revela_entra_escala(entra) * foco_vivo_toque(&vtB8Foco, i, sel), sel);
  if (vtCb) vtCbCartaz(i, it, r0, ac, agora, peso, vtB8Forma(i, sel));
  else vtB8DesenharCartazCorpo(i, it, r0, ac, agora, peso, vtB8Forma(i, sel), reduzido);
  gfx_transforma_por(tr);
}
static void vtB8DesenharCartazCorpo(int i, const CatItem *it, GfxRect r0, float ac,
                                    Uint32 agora, float peso, float forma, int reduzido) {
  float e = vtB8Esc();
  GfxRect r = vtB8CartazFocoRect(r0, forma, reduzido);
  float raioPx = (float)NV_R_TILE * e;
  float raio = raioPx / r.h;
  // Em repouso o cartaz recua para 83% enquanto o foco mora na grade ou no painel.
  const float aRep = ac * anim_mistura(1.0f - 0.17f * vtRepouso, 1.0f, anim_clamp(peso, 0.0f, 1.0f));
  const char *arteCard = artePoster(it);
  GLuint t;
  float aArte;

  /* Foco: profundidade (0,30) blur 50 + halo claro (0,0) blur 44, como na grade da Biblioteca. */
  if (peso > 0.01f && !gfx_efeitos_minimos()) {
    gfx_sombra_caixa(r, raioPx, 0.0f, 30.0f * e, 50.0f * e, vtCorAlfa(NV_C_BIBLIO_CONTACT, peso * ac));
    gfx_sombra_caixa(r, raioPx, 0.0f, 0.0f, 44.0f * e, vtCorAlfa(COR_BRANCO(0x2Eu), peso * ac));
  }

  /* Movimento reduzido: sem escala, o foco ganha uma placa clara em volta do cartaz.
     O anel so com "Contorno do vidro". */
  if (peso > 0.01f && reduzido) {
    GfxRect placa = { r.x - 6.0f * e, r.y - 6.0f * e, r.w + 12.0f * e, r.h + 12.0f * e };
    gfx_cor(placa, (raioPx + 6.0f * e) / placa.h, GFX_TOK_RGB(NV_C_GLASS_SEG_ON), GFX_TOK_A(NV_C_GLASS_SEG_ON) * peso * ac);
  }

  t = arteCard[0] ? tex_obter_larg(arteCard, r0.w) : 0;
  aArte = i < VT_UI_MAX ? revela_arte(&revArte[i], t != 0, agora) : 1.0f;
  if (!t || aArte < 0.999f) {
    gfx_cor(r, raio, GFX_TOK_RGB(NV_C_GLASS_SOLID), aRep);
    // O icone de "sem arte" espera: na chegada da pagina ele piscava em todo cartaz.
    if (!t && i < VT_UI_MAX && !semArteEm[i]) semArteEm[i] = agora ? agora : 1u;
    float aIco = !t && i < VT_UI_MAX ? anim_clamp(((float)(agora - semArteEm[i]) - 600.0f) / 160.0f, 0.0f, 1.0f) : 0.0f;
    if (tex_falhou(arteCard)) aIco = 1.0f;
    if (!t && aIco > 0.0f) {
      float ico = 36.0f * e;
      gfx_icone((GfxRect){ r.x + (r.w - ico) * 0.5f, r.y + (r.h - ico) * 0.5f, ico, ico },
                "aj_image-off", GFX_TOK_RGB(NV_C_GLASS_FG_45), GFX_TOK_A(NV_C_GLASS_FG_45) * aRep * aIco);
    }
  }
  if (t) {
    if (i < VT_UI_MAX) semArteEm[i] = 0;
    gfx_arte_cover(r, t, tex_aspecto(arteCard), raioPx, 0, aRep * aArte);
  }

  /* Reflexo: luz de 18% entrando pelo canto de cima, sem contorno. */
  if (peso > 0.01f && !gfx_efeitos_minimos())
    gfx_luz_canto(r, raio, r.w, 0.0f, fminf(r.w, r.h) * 1.3f, 1.0f, 1.0f, 1.0f, 0.18f * peso * ac);
  if (peso > 0.01f && reduzido && ajustes_vidro_contorno()) {
    GfxRect anel = { r.x - 3.0f * e, r.y - 3.0f * e, r.w + 6.0f * e, r.h + 6.0f * e };
    gfx_anel(anel, (raioPx + 3.0f * e) / anel.h, 3.0f * e, GFX_TOK_RGB(NV_C_GLASS_FG), 0.96f * peso * ac);
  }

  marcaEstado(r, it, ac);

  if (ranked) {
    char rank[16];
    snprintf(rank, sizeof rank, "%d", it->ranking > 0 ? it->ranking : i + 1);
    TxtLinha edge = txt_linha_bruta(TXT_RANK, rank, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    TxtLinha ink = txt_linha_bruta(TXT_RANK, rank, GFX_TOK_BYTES(NV_C_BG_NEUTRAL), 255);
    float rx = r.x - 10.0f * e, ry = r.y + r.h - (float)edge.h;
    for (int dx = -2; dx <= 2; dx += 2)
      for (int dy = -2; dy <= 2; dy += 2) txt_desenhar_alpha(edge, rx + (float)dx, ry + (float)dy, ac);
    txt_desenhar_alpha(ink, rx, ry, ac);
  }

  /* Titulo abaixo do cartaz: negrito e mais claro no foco, deslocado sob a caixa ampliada. */
  {
    // Cada peso mede na largura em que assenta: na da arte, que cresce, o nome
    // seria rasterizado de novo a cada quadro.
    float ty = r.y + r.h + 12.0f * e, f = anim_clamp(peso, 0.0f, 1.0f);
    if (f < 0.995f) txt_desenhar_alpha(txt_linha_corta_bruta(TXT_VOD_22M, it->titulo, GFX_TOK_BYTES(NV_C_GLASS_FG_88), 255, r0.w),
                                       r.x, ty, GFX_TOK_A(NV_C_GLASS_FG_88) * ac * (1.0f - f));
    if (f > 0.005f) txt_desenhar_alpha(txt_linha_corta_bruta(TXT_VOD_22B, it->titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), 255,
                                                             vtB8CartazFocoRect(r0, 1.0f, reduzido).w), r.x, ty, ac * f);
  }
}

static void vtB8PainelArteUma(GfxRect artBox, const char *url, float raioPx, float a) {
  GLuint tex = url[0] && a > 0.005f ? tex_obter_hero(url) : 0;
  /* Preserva cantos superiores arredondados r=28 dentro de artBox (P2-08). */
  if (tex) gfx_arte_cover(artBox, tex, tex_aspecto(url), raioPx, 1, a);
}
static void vtB8DesenharPainelArte(GfxRect artBox, const CatItem *it, float a, float raioPx, Uint32 agora) {
  const char *url = it->backdrop[0] ? it->backdrop : artePoster(it);
  int pronta = url[0] && tex_obter_hero(url) != 0;
  // Troca de alvo so com a fusao parada: no meio dela, trocar as pontas saltaria.
  if (strcmp(panArte.nova, url) && (panArte.t <= 0.0f || panArte.t >= 1.0f)) {
    if (panArte.t >= 1.0f) snprintf(panArte.velha, sizeof panArte.velha, "%s", panArte.nova);
    snprintf(panArte.nova, sizeof panArte.nova, "%s", url);
    panArte.t = panArte.some = 0.0f;
    panArte.desde = agora;
  }
  if (panArte.t > 0.0f || (pronta && !strcmp(panArte.nova, url)))
    panArte.t = vtRampa(panArte.t, 1.0f, VT_PAN_ARTE_MS);
  else if (!url[0] || agora - panArte.desde > VT_PAN_ESPERA_MS)
    panArte.some = vtRampa(panArte.some, 1.0f, VT_PAN_ARTE_MS);
  if (panArte.t < 1.0f) vtB8PainelArteUma(artBox, panArte.velha, raioPx, a * (1.0f - panArte.some));
  vtB8PainelArteUma(artBox, panArte.nova, raioPx, a * panArte.t);
}

static void vtB8DesenharPainelLogo(GfxRect logoBox, const CatItem *it, float a, Uint32 agora) {
  float e = vtB8Esc();
  if (!it) return;
  GLuint tl = it->logo[0] ? tex_obter_logo_larg(it->logo, logoBox.w) : 0;
  float ap = tl ? tex_aspecto(it->logo) : 0.0f;
  int temLogo = tl && ap > 0.0f;
  // Logo que ainda vem: o nome escrito so entra se ela demorar, e sai antes de ela
  // acender. O nome piscava por alguns quadros e a logo caia pronta por cima.
  if (strcmp(panLogo.url, it->logo) || !panLogo.desde) {
    snprintf(panLogo.url, sizeof panLogo.url, "%s", it->logo);
    panLogo.desde = agora ? agora : 1u;
    panLogo.logo = temLogo ? 1.0f : 0.0f;
    panLogo.nome = it->logo[0] ? 0.0f : 1.0f;
  }
  { int nome = !temLogo && (!it->logo[0] || tex_falhou(it->logo) || agora - panLogo.desde > 350u);
    panLogo.nome = vtRampa(panLogo.nome, nome ? 1.0f : 0.0f, 80.0f);
    if (panLogo.nome <= 0.0f || !temLogo)
      panLogo.logo = vtRampa(panLogo.logo, temLogo ? 1.0f : 0.0f, 160.0f); }
  if (a <= 0.005f) return;
  if (temLogo && panLogo.logo > 0.0f) {
    a *= panLogo.logo;
    float wL = fminf(logoBox.w, VT_B8_PAN_MARCA_W * e), hL = wL / ap;
    if (hL > VT_B8_PAN_MARCA_H * e) { hL = VT_B8_PAN_MARCA_H * e; wL = hL * ap; }
    GfxRect rl = { logoBox.x, logoBox.y + e + (logoBox.h - hL) * 0.5f, wL, hL };
    if (tex_marca_escura(it->logo)) {
      gfx_tex_aspect_atual = 0.0f;
      gfx_rect(rl, tl, GFX_MARCA, 0, 0, 0, 0.0f, GFX_TOK_RGB(NV_C_GLASS_FG), a);
    } else {
      gfx_logo(rl, tl, a);
    }
    return;
  }
  /* Sem textura de logo: manter a caixa fixa de 94 px e usar o titulo em texto. */
  a *= panLogo.nome;
  if (a <= 0.005f) return;
  TxtEstilo est = TXT_VOD_40B;
  float ld = 44.0f * e;
  if (txt_bloco_bruto(est, it->titulo, 0, 0, 0, 0, 0, logoBox.w, ld, 0.0f, 0) > logoBox.h + 2.0f) {
    est = TXT_VOD_28B;
    ld = 34.0f * e;
  }
  float hTxt = txt_bloco_corta_bruto(est, it->titulo, GFX_TOK_BYTES(NV_C_GLASS_FG),
                                     logoBox.x, logoBox.y, logoBox.w, ld, 0.0f, 2);
  float yTxt = logoBox.y + fmaxf(0.0f, logoBox.h - hTxt);
  txt_bloco_corta_bruto(est, it->titulo, GFX_TOK_BYTES(NV_C_GLASS_FG),
                        logoBox.x, yTxt, logoBox.w, ld, a, 2);
}

static void vtB8MontarMeta(const CatItem *it, char *dst, size_t cap) {
  char notaTxt[16] = "";
  const char *tipo = "";
  int nota;
  dst[0] = 0;
  if (!it) return;
  if (!strcmp(it->tipo, "series")) tipo = i18n("Série");
  else if (!strcmp(it->tipo, "movie")) tipo = i18n("Filme");
  nota = imdbnota_obter(it->imdb, it->nota, !strcmp(it->tipo, "series"));
  if (nota > 0) badge_nota_texto(notaTxt, sizeof notaTxt, nota);
  if (tipo[0] && it->meta[0] && strncasecmp(it->meta, tipo, strlen(tipo))) {
    snprintf(dst, cap, "%s · %s", tipo, it->meta);
  } else if (it->meta[0]) {
    snprintf(dst, cap, "%s", it->meta);
  } else if (tipo[0]) {
    snprintf(dst, cap, "%s", tipo);
  }
  if (notaTxt[0]) {
    size_t len = strlen(dst);
    snprintf(dst + len, cap - len, "%s%s %s", len ? " · " : "", i18n("IMDb"), notaTxt);
  }
}

static void vtB8DesenharPainel(float a, int n, Uint32 agora) {
  float e = vtB8Esc();
  int red = ajustes_animacoes_reduzidas();
  GfxRect pan = vtB8PanRect();
  float raioPx = (float)NV_R_PANEL * e;
  float raio = raioPx / pan.h;
  float padX = VT_B8_PAN_PAD_X * e;
  float padB = VT_B8_PAN_PAD_B * e;
  float txtW = fminf(VT_B8_PAN_TXT_W * e, pan.w - padX * 2.0f);
  GfxRect artBox = { pan.x, pan.y, pan.w, VT_B8_PAN_ARTE_H * e };
  GfxRect logoBox = {
    pan.x + padX,
    pan.y + VT_B8_PAN_LOGO_Y * e,
    fmaxf(120.0f * e, pan.w - padX - VT_B8_PAN_LOGO_DIR * e),
    VT_B8_PAN_LOGO_H * e
  };
  vtPainelAmostra(agora, red);
  if (!panB8.valido || !panB8.textoItem) return;

  /* Superficie do painel lateral: NV_C_GLASS_SOLID, sem aro nem sombra. */
  gfx_cor(pan, raio, GFX_TOK_RGB(NV_C_GLASS_SOLID), a);

  /* Arte superior (552x490) em fusao, com fade inferior para NV_C_GLASS_SOLID. */
  {
    GfxRecorteAnt antClip = gfx_recorte_dentro(artBox.x, artBox.y, artBox.w, artBox.h);
    vtB8DesenharPainelArte(artBox, &panB8.novoItem, a, raioPx, agora);
    {
      static const float gpos[3] = { 0.42f, 0.80f, 1.0f };
      unsigned gcor[3] = {
        vtCorAlfa(NV_C_GLASS_SOLID, 0.0f),
        vtCorAlfa(NV_C_GLASS_SOLID, 0.86f * a),
        vtCorAlfa(NV_C_GLASS_SOLID, a)
      };
      gfx_degrade(artBox, 0.0f, 0, 3, gpos, gcor);
    }
    gfx_recorte_voltar(antClip);
  }

  /* Pilula de posicao "n of N" no canto superior direito do painel. */
  if (n > 0 && panB8.amostra.alphaTexto > 0.005f) {
    char posTxt[48];
    int pos = panB8.textoPos + 1;
    if (pos < 1) pos = 1;
    if (pos > n) pos = n;
    snprintf(posTxt, sizeof posTxt, i18n("%d de %d"), pos, n);
    TxtLinha lp = txt_linha_bruta(TXT_VOD_18S, posTxt, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    float ph = 40.0f * e, pw = (float)lp.w + 52.0f * e;
    GfxRect pill = { pan.x + pan.w - 24.0f * e - pw, pan.y + 24.0f * e, pw, ph };
    float ap = a * panB8.amostra.alphaTexto;
    gfx_cor(pill, NV_RAIO_PILL, GFX_TOK_RGB(NV_C_GLASS_ISLAND), GFX_TOK_A(NV_C_GLASS_ISLAND) * ap);
    txt_desenhar_alpha(lp, pill.x + (pill.w - (float)lp.w) * 0.5f,
                       pill.y + (pill.h - (float)lp.h) * 0.5f, ap);
  }

  /* Marca/logo a x local 40, y local 394, caixa de 94 px com margem direita de 48 px.
     Troca com o texto, uma de cada vez: duas logos a meio tom viravam um borrao. */
  vtB8DesenharPainelLogo(logoBox, panB8.textoItem, a * panB8.amostra.alphaTexto, agora);

  /* Bloco de metadados, sinopse e generos trocado exatamente em p.textoNovo com p.alphaTexto. */
  {
    const CatItem *ti = panB8.textoItem;
    float at = a * panB8.amostra.alphaTexto;
    float btnH = 64.0f * e;
    float btnY = pan.y + pan.h - padB - btnH;
    float y = logoBox.y + logoBox.h + 28.0f * e;   // 516 = 394 + 96 + vao 26
    if (ti && at > 0.005f) {
      char metaTxt[200];
      vtB8MontarMeta(ti, metaTxt, sizeof metaTxt);
      if (metaTxt[0]) {
        TxtLinha lm = txt_linha_corta_bruta(TXT_VOD_21M, metaTxt, GFX_TOK_BYTES(NV_C_GLASS_FG_88), 255, txtW);
        txt_desenhar_alpha(lm, pan.x + padX, y, GFX_TOK_A(NV_C_GLASS_FG_88) * at);
        y += 51.0f * e;   // linha 25 + vao 26
      }
      if (ti->sinopse[0] && y + 32.0f * e < btnY - 24.0f * e) {
        TxtEstilo estSin = sinopse_estilo(TXT_VOD_22R);
        float ld = sinopse_entrelinha(estSin, 32.34f * e);
        int maxL = (int)((btnY - 46.0f * e - y) / ld);
        // A letra sai ~1% mais estreita que na prancha: 8 a menos quebra igual.
        if (maxL > 4) maxL = 4;
        if (maxL < 1) maxL = 1;
        y += txt_bloco_corta_bruto(estSin, ti->sinopse, GFX_TOK_BYTES(NV_C_GLASS_FG_88),
                                   pan.x + padX, y, txtW - 8.0f * e, ld, GFX_TOK_A(NV_C_GLASS_FG_88) * at, maxL) + 26.0f * e;
      }
      if (ti->genero[0] && y + 24.0f * e <= btnY - 16.0f * e) {
        TxtLinha lg = txt_linha_corta_bruta(TXT_VOD_20M, ti->genero, 255, 255, 255, 255, txtW);
        txt_desenhar_alpha(lg, pan.x + padX, y, 0.5f * at);
      }
    }

    /* Acoes do painel: Play · Details · + (foco unico por $accent quando panAcaoFoco). */
    {
      const CatItem *alvo = &panB8.novoItem;
      int salvo = vtItemSalvo(alvo);
      int vidro = ajustes_vidro();
      float bx = pan.x + padX;
      float gap = (float)NV_SP_BUTTONS * e;
      float ico = 24.0f * e;
      float ar, ag, ab;
      ajustes_acento(&ar, &ag, &ab);
      TxtEstilo estBtn = TXT_VOD_24S;
      const char *rotPlay = i18n("Reproduzir");
      const char *rotDet = i18n("Detalhes");
      float wPlay = (float)txt_linha_bruta(estBtn, rotPlay, GFX_TOK_BYTES(NV_C_BG_NEUTRAL), 255).w + ico + 76.0f * e;
      float wDet = (float)txt_linha_bruta(estBtn, rotDet, GFX_TOK_BYTES(NV_C_GLASS_FG), 255).w + ico + 64.0f * e;
      float wPlus = btnH;
      if (wPlay + wDet + wPlus + 2.0f * gap > txtW) {
        float disp = fmaxf(120.0f * e, txtW - wPlus - 2.0f * gap);
        float tot = wPlay + wDet;
        wPlay = floorf(disp * (wPlay / tot));
        wDet = floorf(disp - wPlay);
      }
      const float ink = (float)ajustes_tinta_foco() / 255.0f;
      const unsigned chip = vidro ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP;
      const char *rots[2] = { rotPlay, rotDet };
      const float larg[2] = { wPlay, wDet };
      const int qual[2] = { VT_PAN_ACAO_PLAY, VT_PAN_ACAO_DETALHES };
      // Botoes soltos numa fileira curta (movfoco.h): crescem, chegam do lado da seta e os
      // vizinhos abrem espaco. So afunda quem ja estava em foco quando o OK foi apertado.
      movfoco_passo(&panMov, panAcaoFoco ? panAcao : -1, 0, anim_dt_quadro);
      panMov.toqueEsc = foco_vivo_toque(&panAcao, panAcao, panAcaoFoco);
      /* Play e Details: o fundo de repouso da lugar ao acento e a tinta acompanha. */
      for (int k = 0; k < 2; k++) {
        GfxRect b = { bx, btnY, larg[k], btnH };
        float f = foco_vivo(&panAcao, qual[k], panAcaoFoco && panAcao == qual[k]);
        unsigned bg = k ? chip : NV_C_TEXT_PRIMARY, fg = k ? NV_C_GLASS_FG : NV_C_BG_NEUTRAL;
        float cr = anim_mistura(GFX_TOK_R(fg), ink, f), cg = anim_mistura(GFX_TOK_G(fg), ink, f), cb = anim_mistura(GFX_TOK_B(fg), ink, f);
        ponteiro_alvo(b.x, b.y, b.w, b.h, ponteiroPanAcaoHover, ponteiroPanAcaoClick, qual[k], 0);
        GfxTransforma tr = movfoco_ini(b, movfoco_pose(&panMov, qual[k], MOVF_BOTAO));
        // O repouso solido do Play fica por baixo: trocar os dois por alfa abriria um vao.
        gfx_cor(b, NV_RAIO_PILL, GFX_TOK_RGB(bg), (k ? GFX_TOK_A(bg) * (1.0f - f) : f < 0.995f ? 1.0f : 0.0f) * a);
        gfx_cor(b, NV_RAIO_PILL, ar, ag, ab, a * f);
        TxtLinha t = txt_linha_corta_bruta(estBtn, rots[k], 255, 255, 255, 255, fmaxf(20.0f * e, b.w - ico - 32.0f * e));
        float cx = b.x + (b.w - (ico + 12.0f * e + (float)t.w)) * 0.5f;
        gfx_icone((GfxRect){ cx, b.y + (b.h - ico) * 0.5f, ico, ico }, k ? "aj_info" : "aj_play", cr, cg, cb, a);
        txt_desenhar_tom(t, cx + ico + 12.0f * e, b.y + (b.h - (float)t.h) * 0.5f, cr, cg, cb, a);
        movfoco_fim(tr);
        bx += b.w + gap;
      }
      /* + / Salvo */
      {
        GfxRect bs = { bx, btnY, wPlus, btnH };
        float f = foco_vivo(&panAcao, VT_PAN_ACAO_SALVAR, panAcaoFoco && panAcao == VT_PAN_ACAO_SALVAR);
        float mr = GFX_TOK_R(NV_C_GLASS_FG), mg = GFX_TOK_G(NV_C_GLASS_FG), mb = GFX_TOK_B(NV_C_GLASS_FG);
        const float ico = 26.0f * e;
        ponteiro_alvo(bs.x, bs.y, bs.w, bs.h, ponteiroPanAcaoHover, ponteiroPanAcaoClick, VT_PAN_ACAO_SALVAR, 0);
        GfxTransforma tr = movfoco_ini(bs, movfoco_pose(&panMov, VT_PAN_ACAO_SALVAR, MOVF_CIRCULO));
        if (salvo) ajustes_acento_marca(&mr, &mg, &mb);
        gfx_cor(bs, NV_RAIO_PILL, GFX_TOK_RGB(chip), GFX_TOK_A(chip) * a * (1.0f - f));
        gfx_cor(bs, NV_RAIO_PILL, ar, ag, ab, a * f);
        gfx_icone((GfxRect){ bs.x + (bs.w - ico) * 0.5f, bs.y + (bs.h - ico) * 0.5f, ico, ico }, salvo ? "aj_check" : "aj_plus",
                  anim_mistura(mr, ink, f), anim_mistura(mg, ink, f), anim_mistura(mb, ink, f), a);
        movfoco_fim(tr);
      }
    }
  }
}

// ---- Cinema B: titulos do estudio / canal (CF-20, CF-21, CS-09, CS-10) -----
static void vtCbCapsula(GfxRect r, float f, float a) {
  if (a <= 0.002f) return;
  if (ajustes_vidro()) gfx_vidro_chip(r, 0.5f, 0.0f, a);
  gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_GLASS_CHIP), GFX_TOK_A(NV_C_GLASS_CHIP) * a * (1.0f - f));
  gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_GLASS_SEG_ON), GFX_TOK_A(NV_C_GLASS_SEG_ON) * a * f);
}
// Cartaz 256 x 384, nome (ate 2 linhas) e «ano · TMDB n,n». No foco a placa
// de vidro envolve cartaz e texto. Sem cartaz: o nome no lugar da arte.
static void vtCbCartaz(int i, const CatItem *it, GfxRect r, float ac, Uint32 agora, float f, float forma) {
  float e = vtB8Esc(), raioPx = (float)NV_R_CARD * e, tw = r.w;
  const char *arte = artePoster(it);
  GLuint t = arte[0] ? tex_obter_larg(arte, r.w) : 0;
  float aArte = i < VT_UI_MAX ? revela_arte(&revArte[i], t != 0, agora) : 1.0f;
  char meta[64] = "";
  int ano = yearOf(it);
  TxtLinha uma = txt_linha_bruta(TXT_CB_22B, it->titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
  float hTit = (float)uma.w > tw ? 2.0f * VT_CB_NOME_LD : VT_CB_NOME_LD;
  if (ano > 0 && it->nota > 0) { char nt[8]; badge_nota_texto(nt, sizeof nt, it->nota); snprintf(meta, sizeof meta, "%d   \xc2\xb7   TMDB %s", ano, nt); }
  else if (ano > 0) snprintf(meta, sizeof meta, "%d   \xc2\xb7   %s", ano, i18n("Sem nota"));
  else if (it->nota > 0) { char nt[8]; badge_nota_texto(nt, sizeof nt, it->nota); snprintf(meta, sizeof meta, "%s   \xc2\xb7   TMDB %s", i18n("Sem data"), nt); }
  else snprintf(meta, sizeof meta, "%s   \xc2\xb7   %s", i18n("Sem data"), i18n("Sem nota"));
  if (f > 0.005f) {
    // CF-20: placa de 284 (14 de cada lado), raio $r-container, $glass-seg-on.
    float p = VT_CB_PLACA * e;
    GfxRect pl = { r.x - p, r.y - p, r.w + 2.0f * p, r.h + (12.0f + 2.0f + 28.0f) * e + hTit * e + 2.0f * p };
    if (ajustes_vidro()) gfx_vidro_chip(pl, (float)NV_R_CONTAINER * e / pl.h, 0.0f, ac * f);
    gfx_cor(pl, (float)NV_R_CONTAINER * e / pl.h, GFX_TOK_RGB(NV_C_GLASS_SEG_ON), GFX_TOK_A(NV_C_GLASS_SEG_ON) * ac * f);
  }
  // Dentro da placa a arte cresce como todo cartaz (6 %): cabe nos 14 px dela. O nome fica.
  const GfxRect base = r;
  r = foco_zoom(base, forma);
  if (!t || aArte < 0.999f) {
    // CS-10: sem cartaz no TMDB, placa $glass-chip com o nome no alto do meio.
    gfx_cor(r, raioPx / r.h, GFX_TOK_RGB(NV_C_GLASS_CHIP), GFX_TOK_A(NV_C_GLASS_CHIP) * ac);
    if (!t) txt_bloco_centro_bruto(TXT_CB_22B, it->titulo, GFX_TOK_BYTES(NV_C_GLASS_FG_88), r.x + 20.0f * e,
                                   r.y + 150.0f * e, base.w - 40.0f * e, VT_CB_NOME_LD * e, ac, 3);
  }
  if (t) gfx_arte_cover(r, t, tex_aspecto(arte), raioPx, 0, ac * aArte);
  if (vistoItem(it)) marcaEstado(r, it, ac);
  else if (it->progresso > 0) {
    // CF-20: andamento de 8 a 16 das bordas do cartaz, no destaque.
    float ar, ag, ab, p = anim_clamp(it->progresso / 100.0f, 0.0f, 1.0f);
    GfxRect b = { r.x + 16.0f * e, r.y + r.h - 24.0f * e, r.w - 32.0f * e, 8.0f * e };
    ajustes_acento(&ar, &ag, &ab);
    gfx_cor(b, 0.5f, GFX_TOK_RGB(NV_C_EO_PROGRESS_TRACK), GFX_TOK_A(NV_C_EO_PROGRESS_TRACK) * ac);
    b.w = fmaxf(b.w * p, b.h);
    gfx_cor(b, 0.5f, ar, ag, ab, ac);
  }
  r = base;
  { float ty = r.y + r.h + 12.0f * e;
    txt_bloco_corta_bruto(TXT_CB_22B, it->titulo, GFX_TOK_BYTES(NV_C_GLASS_FG),
                          r.x, ty, tw, VT_CB_NOME_LD * e, ac, 2);
    txt_desenhar_alpha(txt_linha_corta_bruta(TXT_CB_22M, meta, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, tw),
                       r.x, ty + (hTit + 2.0f) * e, ac * anim_mistura(GFX_TOK_A(NV_C_GLASS_FG_62), GFX_TOK_A(NV_C_GLASS_FG_88), f)); }
}
// «Carregar mais» abaixo da ultima linha, enquanto ha pagina por vir.
static void vtCbCarregarMais(float a, float x0, float gradeY, int n) {
  float e = vtB8Esc();
  const char *rot = i18n(desc_vertudo_carregando() && vtCbMaisN ? "Carregando…" : "Carregar mais");
  TxtLinha l = txt_linha_bruta(TXT_CB_24B, rot, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
  GfxRect b = { x0, gradeY + celFim + 150.0f * e - scrollY, (float)l.w + (20.0f + 32.0f + 10.0f + 30.0f) * e, 64.0f * e };
  if (n < 1 || desc_vertudo_fim() || b.y > NV_TELA_H) return;
  GfxTransforma tr = vtItem(&vtCbMais, 0, b, vtCbMais, NV_FOCUS_SCALE);
  vtCbCapsula(b, foco_vivo(&vtCbMais, 0, vtCbMais), a);
  gfx_icone((GfxRect){ b.x + 20.0f * e, b.y + (b.h - 32.0f * e) * 0.5f, 32.0f * e, 32.0f * e }, "aj_chevron-down",
            GFX_TOK_RGB(NV_C_GLASS_FG), GFX_TOK_A(NV_C_GLASS_FG) * a);
  txt_desenhar_alpha(l, b.x + (20.0f + 32.0f + 10.0f) * e, b.y + (b.h - (float)l.h) * 0.5f, a);
  gfx_transforma_por(tr);
}
// Cabecalho: o logo do estudio (marca branca) e o nome; embaixo «N títulos ·
// M carregados · ordem» e, a direita, a capsula «Exibição Grade».
static void vtCbCabecalho(float a, int n) {
  float e = vtB8Esc(), x = 120.0f * e;
  // M-17: o cabecalho do estudio entra aos 160 ms na curva de chegar, subindo $motion-enter-dy.
  { float h = ajustes_animacoes_reduzidas() ? anim_clamp(vtCbT * 1000.0f / NV_MOTION_FADE_REDUCED_MS, 0, 1)
                                            : anim_chegar(vtCbT - 0.16f);
    a *= h;
    if (h < 1.0f && !gfx_transformado()) { gfx_transformar(0, 0, 1, 0, (1.0f - h) * NV_MOTION_ENTER_DY * e);
      vtCbCabecalhoCorpo(a, n, x, e); gfx_sem_transformar(); return; } }
  vtCbCabecalhoCorpo(a, n, x, e);
}
static void vtCbCabecalhoCorpo(float a, int n, float x, float e) {
  const ColSource *fs = collection && source < collection->nSources ? &collection->sources[source] : NULL;
  char linha[240] = "", tmp[64];
  int tot = fs ? desc_estudio_total(fs->tmdbId, !strcasecmp(fs->tmdbTipo, "NETWORK"),
                                    !strcasecmp(fs->midia, "TV")) : 0;
  gfx_cor((GfxRect){ 0.0f, 0.0f, NV_TELA_W, 204.0f * e }, 0.0f, GFX_TOK_RGB(NV_C_BG_NEUTRAL), a);   // a placa do foco nasce em 206
  if (vtCbLogo[0] && !tex_falhou(vtCbLogo)) {
    GLuint t = tex_obter_larg(vtCbLogo, 160.0f);
    if (t) {
      // CF-20/21: logo de ate 136 x 56 centrado em y 62; CS-09/10: 40 de alto.
      float ap = tex_aspecto(vtCbLogo), h = (fs && !strcasecmp(fs->midia, "TV") ? 40.0f : 56.0f) * e, w, fr, fg, fb;
      if (ap <= 0.0f) ap = 3.0f;
      w = h * ap; if (w > 136.0f * e) { w = 136.0f * e; h = w / ap; }
      gfx_tex_aspect_atual = 0.0f;
      if (tex_cor_fundo(vtCbLogo, &fr, &fg, &fb) == 1)
        gfx_rect((GfxRect){ x, 62.0f * e - h * 0.5f, w, h }, t, GFX_ARTE, 0, 0, 0, 6.0f / h, 1, 1, 1, a);
      else if (tex_logo_tom_unico(vtCbLogo) == 0 && tex_luminancia(vtCbLogo) >= 80)   // CF-20: o logo com foto dentro
        gfx_rect((GfxRect){ x, 62.0f * e - h * 0.5f, w, h }, t, GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, a);
      else gfx_rect((GfxRect){ x, 62.0f * e - h * 0.5f, w, h }, t, GFX_MARCA, 0, 0, 0, 0.0f,
                    GFX_TOK_RGB(NV_C_GLASS_FG), a);
      x += w + 18.0f * e;
    }
  }
  txt_desenhar_alpha(txt_linha_corta_bruta(TXT_CB_24B, titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 1100.0f * e),
                     x, 48.0f * e, a);
  if (semFonte || desc_vertudo_erro())
    snprintf(linha, sizeof linha, "%s", n ? i18n("Indisponível") : i18n("Não foi possível carregar. OK para tentar novamente."));
  else if (!n)
    snprintf(linha, sizeof linha, "%s", i18n(desc_vertudo_carregando() ? "Carregando títulos…" : "Nenhum título nesta lista."));
  else {
    int t = tot > n ? tot : n;
    snprintf(linha, sizeof linha, i18n(t == 1 ? "%d título" : "%d títulos"), t);
    if (!desc_vertudo_fim() || tot > n) {
      snprintf(tmp, sizeof tmp, i18n("%d carregados"), n);
      snprintf(linha + strlen(linha), sizeof linha - strlen(linha), "   \xc2\xb7   %s", tmp);
    }
    snprintf(linha + strlen(linha), sizeof linha - strlen(linha), "   \xc2\xb7   %s",
             i18n(fs && !strcasecmp(fs->tmdbTipo, "NETWORK") && !fs->ordenar[0] ? "mais recentes primeiro"
                                                                                : "mais populares primeiro"));
  }
  txt_desenhar_alpha(txt_linha_corta_bruta(TXT_CB_24B, linha, GFX_TOK_BYTES(NV_C_GLASS_FG_88), 255, 1300.0f * e),
                     120.0f * e, 146.0f * e, a * GFX_TOK_A(NV_C_GLASS_FG_88));
  // Exibição: focavel com ↑ na primeira linha; OK abre o trilho de exibicoes.
  { int foc = collection && tabFocus == 1 && tabCursor == cabN();
    if (foc && exibAberta) { botaoExibicao(a, 160.0f * e); return; }
    // CF-20: capsula de 64 em y 128 (26 · icone 28 · 12 · rotulo · 12 · valor · 32).
    TxtLinha r1 = txt_linha_bruta(TXT_CB_22B, i18n("Exibição"), GFX_TOK_BYTES(NV_C_GLASS_FG_62), 255);
    TxtLinha r2 = txt_linha_bruta(TXT_CB_22B, i18n(LAY_NOME[lay]), GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    float w = (26.0f + 28.0f + 12.0f + 12.0f + 32.0f) * e + (float)r1.w + (float)r2.w;
    GfxRect b = { NV_TELA_W - 120.0f * e - w, 128.0f * e, w, 64.0f * e };
    const GfxTransforma tr = vtItem(&vtCbExibFoco, 0, b, foc, NV_FOCUS_SCALE);
    vtCbCapsula(b, foco_vivo(&vtCbExibFoco, 0, foc), a);
    gfx_icone((GfxRect){ b.x + 26.0f * e, b.y + 18.0f * e, 28.0f * e, 28.0f * e }, LAY_ICONE[lay],
              GFX_TOK_RGB(NV_C_GLASS_FG), GFX_TOK_A(NV_C_GLASS_FG) * a);
    txt_desenhar_alpha(r1, b.x + 66.0f * e, b.y + (b.h - (float)r1.h) * 0.5f, a * GFX_TOK_A(NV_C_GLASS_FG_62));
    txt_desenhar_alpha(r2, b.x + 78.0f * e + (float)r1.w, b.y + (b.h - (float)r2.h) * 0.5f, a);
    gfx_transforma_por(tr); }
}

static int vtEsqueleto;   // a grade que entra encontrou o esqueleto na tela
static void vtB8Esqueleto(GfxRect r, float a) {
  gfx_cor(r, (float)NV_R_TILE * vtB8Esc() / r.h, GFX_TOK_RGB(NV_C_BIBLIO_LOAD), GFX_TOK_A(NV_C_BIBLIO_LOAD) * a);
}
/* TROCA DE LISTA: painel e cartazes que estavam na tela apagam em vez de sumir
 * num quadro; o esqueleto ja esta por baixo e a lista nova acende por cima. */
typedef struct { char url[NV_ARTE_URL_MAX]; GfxRect r; } VtSai;
static VtSai vtSai[24];
static float vtSaiA, vtPanA;
static unsigned vtTrocaQ;
static void vtB8TrocaPasso(int n) {
  int salto = anim_quadro_id - vtTrocaQ > 12u || anim_dt_quadro <= 0.0f;
  float passo = anim_dt_quadro * 1000.0f / (float)NV_MOTION_FADE_REDUCED_MS;
  int espera = n < 1 && desc_vertudo_carregando();
  if (anim_quadro_id == vtTrocaQ && !salto) return;
  vtTrocaQ = anim_quadro_id;
  if (salto) { vtPanA = n > 0 ? 1.0f : 0.0f; vtSaiA = 0.0f; return; }
  vtPanA = anim_clamp(vtPanA + (n > 0 ? passo : -passo), 0.0f, 1.0f);
  vtSaiA = espera ? fmaxf(0.0f, vtSaiA - passo) : 1.0f;
  if (vtPanA <= 0.0f && panB8.valido) vtPainelZerar();   // o titulo antigo nao reacende com a lista nova
}
static void vtB8Saindo(float a) {
  float raio = (float)NV_R_TILE * vtB8Esc();
  for (int i = 0; i < vtSaiN && vtSaiA > 0.01f; i++) {
    GLuint t = tex_obter_larg(vtSai[i].url, vtSai[i].r.w);
    if (t) gfx_arte_cover(vtSai[i].r, t, tex_aspecto(vtSai[i].url), raio, 0, a * vtSaiA);
  }
}

static void vtB8Desenhar(float a, Uint32 agora) {
  float e = vtB8Esc();
  int n = atualizarGrade();
  int red = ajustes_animacoes_reduzidas();
  float x0 = vtB8X0();
  float gradeY = vtB8GradeY();
  GfxRect pan = vtB8PanRect();
  GfxRect chips = vtB8ChipsRect();
  float corteW = vtCb ? NV_TELA_W : fminf(VT_B8_CORTE_W * e, pan.x - 20.0f * e);
  float corteY = vtCb ? NV_TELA_H : VT_B8_CORTE_Y * e;
  float corteTopo = scrollY > 0.5f ? (gradeY - 32.0f * e) : 0.0f;
  int lin0 = -1;
  int focoVisIdx = -1;
  CatItem focoVisItem;
  GfxRect focoVisRect = { 0 };
  float focoVisAc = 0.0f, focoVisPeso = 0.0f, focoVisEntra = 1.0f;
  int animIdx[16], animN = 0;
  CatItem animItem[16];
  GfxRect animRect[16];
  float animAc[16], animPeso[16], animEntra[16];

  x0Atual = x0;
  if (ondaArmada && n > 0) { ondaEm = agora ? agora : 1u; ondaArmada = 0; }
  if (ondaEm && revela_onda_fim(ondaEm, agora)) ondaEm = 0;

  /* Fundo neutro do Fluxo 06 ($bg-neutral). */
  gfx_cor((GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, 0.0f, GFX_TOK_RGB(NV_C_BG_NEUTRAL), vtFundoOpac());

  if (!vtCb) { vtPainelSincronizar(agora); vtB8TrocaPasso(n); }
  if (n > 0) vtSaiN = 0;

  /* Grade rolavel recortada em y = 1032 (sem cortar cartaz ampliado na 1a/ultima coluna). */
  gfx_recorte(0.0f, corteTopo, corteW, corteY - corteTopo);
  gradePonteiroRevisao = gradeRevisao;
  gradePonteiroValido = 1;
  for (int i = 0; i < n; i++) {
    float cx = x0 + celX[i], cy = gradeY + celY[i] - scrollY;
    float w = celW[i], h = celH[i];
    CatItem it;
    int sel = (i == foco) && !tabFocus && !panAcaoFoco && !(vtCb && vtCbMais);
    if (cy > corteY + 24.0f * e) break;
    if (cy + h + 96.0f * e < corteTopo) continue;
    if (lin0 < 0) lin0 = celLin[i];
    float entra = ondaEm ? revela_entra(ondaEm, revela_onda_atraso(celCol[i], celLin[i] - lin0), agora) : 1.0f;
    // M-17: na abertura do Cinema B os cartazes entram em cascata aos 240 ms,
    // $motion-stagger-ms; reduzido, a grade inteira em $motion-fade-reduced-ms.
    if (vtCb && vtCbT < 1.6f) {
      if (ajustes_animacoes_reduzidas()) entra = anim_clamp(vtCbT * 1000.0f / NV_MOTION_FADE_REDUCED_MS, 0.0f, 1.0f);
      else entra = fminf(entra, anim_chegar_item(vtCbT - 0.24f, celCol[i] + (celLin[i] - (lin0 < 0 ? celLin[i] : lin0))));
    }
    float ac = a * entra;
    // O esqueleto da espera fica no lugar ate o cartaz cobrir: sem ele a fileira
    // sumia e voltava a nascer do nada.
    if (vtEsqueleto && entra < 1.0f && celLin[i] == 0) vtB8Esqueleto((GfxRect){ cx, cy, w, h }, a);
    if (ac < 0.005f) continue;
    cy += (1.0f - entra) * NV_ENTRA_DY;
    ponteiro_alvo_faixa(cx, cy, w, h + 44.0f * e, fmaxf(corteTopo, gradeY - 24.0f * e), corteY,
                        ponteiroCartaz, NULL, i, 0);
    if (!viewItem(i, &it)) continue;
    float peso = foco_vivo(&vtB8Foco, i, sel);
    GfxRect r0 = { cx, cy, w, h };
    if (!vtCb && vtSaiN < 24) {
      snprintf(vtSai[vtSaiN].url, sizeof vtSai[0].url, "%s", artePoster(&it));
      vtSai[vtSaiN++].r = r0;
    }
    if (sel) {
      focoVisIdx = i;
      focoVisItem = it;
      focoVisRect = r0;
      focoVisAc = ac;
      focoVisPeso = peso;
      focoVisEntra = entra;
    } else if (peso > 0.01f && animN < 16) {
      animIdx[animN] = i;
      animItem[animN] = it;
      animRect[animN] = r0;
      animAc[animN] = ac;
      animPeso[animN] = peso;
      animEntra[animN] = entra;
      animN++;
    } else {
      vtB8DesenharCartaz(i, &it, r0, ac, agora, 0, peso, red, entra);
    }
  }
  for (int k = 0; k < animN; k++)
    vtB8DesenharCartaz(animIdx[k], &animItem[k], animRect[k], animAc[k], agora, 0, animPeso[k], red, animEntra[k]);
  if (focoVisIdx >= 0)
    vtB8DesenharCartaz(focoVisIdx, &focoVisItem, focoVisRect, focoVisAc, agora, 1, focoVisPeso, red, focoVisEntra);

  if (!n) botaoMaisVistos(a, x0, gradeY + 32.0f * e, 0);
  if (vtEstaVazio(n) && !vtCb) vtVazio(a, 555.0f * e);
  if (!n && desc_vertudo_carregando()) {
    int cols = vtB8Cols();
    float w = vtB8CardW(), h = vtB8CardH(), px = vtB8PassoX();
    for (int i = 0; i < cols; i++) vtB8Esqueleto((GfxRect){ x0 + (float)i * px, gradeY, w, h }, a);
    if (!vtCb) vtB8Saindo(a);
    vtEsqueleto = 1;
  } else if (!ondaEm) vtEsqueleto = 0;

  /* Fade final y = 992..1032 somente quando houver mais conteudo abaixo. */
  if (n > 0 && (gradeY + celFim + 56.0f * e - scrollY > corteY + 1.0f || !desc_vertudo_fim())) {
    static const float fpos[2] = { 0.0f, 1.0f };
    unsigned fcor[2] = { vtCorAlfa(NV_C_BG_NEUTRAL, 0.0f), vtCorAlfa(NV_C_BG_NEUTRAL, a) };
    float fadeY = (vtCb ? 900.0f : VT_B8_FADE_Y) * e;   // CF-20: 900..1080
    gfx_degrade((GfxRect){ 0.0f, fadeY, corteW, corteY - fadeY }, 0.0f, 0, 2, fpos, fcor);
  }
  gfx_sem_recorte();

  if (vtCb) {
    vtCbCarregarMais(a, x0, gradeY, n);
    vtCbCabecalho(a, n);
    return;
  }
  /* Cabecalho em 1 linha + chips rolaveis com fade lateral. */
  vtB8DesenharCabecalho(a, n);
  if (collection && nAbas() > 0) {
    vtB8DesenharChipsFontes(a, chips);
    if (genTem()) {
      GfxRect genArea = { chips.x, chips.y + chips.h + 12.0f * e, chips.w, chips.h };
      vtB8DesenharChipsGenero(a, genArea);
    }
  } else if (genTem()) {
    vtB8DesenharChipsGenero(a, chips);
  }
  if (collection && tabFocus == 1 && tabCursor >= cabN())
    botaoExibicao(a, VT_B8_CAB_Y * e + VT_B8_CAB_H * e * 0.5f);

  /* Painel lateral (1320, 140) 552x892 com arte, logo, meta, sinopse e acoes. */
  if (vtPanA > 0.01f) vtB8DesenharPainel(a * vtPanA, n, agora);
}

void vertudo_desenhar(Uint32 agora) {
  float a = vtConteudoOpac(), x0 = vtInicio();
  int n = nItens(), i, lin0 = -1;
  float corteTopo = VT_TOPO - 12.0f;
  if (anim < 0.01f) return;
  float escalaAnterior = gfx_escala();
  gfx_escala_sair(vtEscala());
#ifdef NV_TOUCH_UI
  toqueAbas.offset = NULL;
  ponteiro_rolagem(toqueVertudoRolar);
#endif
  if (n > VT_UI_MAX) n = VT_UI_MAX;
  if (lay == VT_LAY_VITRINE) {
    vitDesenhar(a, x0);
    gfx_escala_sair(escalaAnterior);
    return;
  }
  if (vtDirAtivo()) {
    vtDirDesenhar(a, agora);
    gfx_escala_sair(escalaAnterior);
    return;
  }
  if (vtB8Ativo()) {
    vtB8Desenhar(a, agora);
    gfx_escala_sair(escalaAnterior);
    return;
  }
  n = atualizarGrade();
  x0Atual = x0;
  if (ondaArmada && n > 0) { ondaEm = agora ? agora : 1u; ondaArmada = 0; }
  if (ondaEm && revela_onda_fim(ondaEm, agora)) ondaEm = 0;
  { GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
    gfx_cor(tela, 0.0f, NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B, vtFundoOpac()); }
  themeBackground(a);

  // DECADAS: o cabecalho da secao de cima fica PRESO no topo enquanto ela rola;
  // os cartazes passam a ser recortados abaixo dele. A secao seguinte, ao
  // chegar, apaga a copia presa (sem empurrar para cima das abas).
  int presa = -1; float presaA = 0.0f;
  if (lay == VT_LAY_DECADAS && decN) {
    for (int k = 0; k < decN; k++) if (VT_TOPO + decY[k] - scrollY <= VT_TOPO + 0.5f) presa = k;
    if (presa >= 0) {
      float prox = presa + 1 < decN ? VT_TOPO + decY[presa + 1] - scrollY : 1e9f;
      presaA = anim_clamp((prox - VT_TOPO) / VT_DEC_H - 0.25f, 0.0f, 1.0f);
      corteTopo = VT_TOPO + VT_DEC_H - 24.0f;
    }
  }

  // A GRADE E RECORTADA ABAIXO DO CABECALHO.
  //
  // O cabecalho ja era desenhado em posicao fixa, mas os cartazes passavam POR
  // TRAS dele ao rolar — o titulo ficava sobre imagem em movimento e virava
  // "fundo". O recorte resolve sem precisar de faixa opaca: o que sobe alem do
  // topo simplesmente nao e desenhado.
  if (lay == VT_LAY_DECADAS) {
    gfx_recorte(0.0f, VT_TOPO - 12.0f, NV_TELA_W, NV_TELA_H - VT_TOPO + 12.0f);
    for (int k = 0; k < decN; k++) {
      float hy = VT_TOPO + decY[k] - scrollY;
      if (k == presa || hy > NV_TELA_H || hy + VT_DEC_H < VT_TOPO) continue;
      cabecalhoDecada(k, x0, hy, a);
    }
    if (presa >= 0 && presaA > 0.01f) cabecalhoDecada(presa, x0, VT_TOPO, a * presaA);
    gfx_sem_recorte();
  }
  if (lay == VT_LAY_FLUXO) fluxoDesenhar(n, x0, a, agora);
  gfx_recorte(0.0f, corteTopo, NV_TELA_W, NV_TELA_H - corteTopo);
  gradePonteiroRevisao = gradeRevisao; gradePonteiroValido = 1;
  for (i = 0; lay != VT_LAY_FLUXO && i < n; i++) {
    float cx = x0 + celX[i], cy = VT_TOPO + celY[i] - scrollY;
    float w = celW[i], h = celH[i];
    CatItem it;
    int sel = (i == foco) && !tabFocus;
    if (cy > NV_TELA_H) { if (lay != VT_LAY_MURAL) break; else continue; }
    if (cy + h + 120.0f < corteTopo) continue;
    if (lin0 < 0) lin0 = celLin[i];
    // ONDA: cada cartaz sobe alguns pixels e ganha opacidade com atraso pela
    // coluna e pela fileira visiveis (revela.h). So na primeira aparicao.
    float entra = ondaEm ? revela_entra(ondaEm, revela_onda_atraso(celCol[i],
                                         celLin[i] - lin0), agora) : 1.0f;
    // PAGINAS (#205): a pagina nova entra deslizando do lado de onde veio.
    float desl = pgSlide * 72.0f;
    float ac = a * entra * (1.0f - 0.8f * fminf(1.0f, fabsf(pgSlide)));
    if (ac < 0.005f) continue;
    cx += desl;
    cy += (1.0f - entra) * NV_ENTRA_DY;
    vtEntra = entra;
    if (lay == VT_LAY_LINHA) { GfxRect r=vtTimelineCard(cy); ponteiro_alvo_faixa(r.x,r.y,r.w,r.h,corteTopo,NV_TELA_H,ponteiroCartaz,NULL,i,0); }
    else ponteiro_alvo_faixa(cx,cy,w,h+40.0f,corteTopo,NV_TELA_H,ponteiroCartaz,NULL,i,0);
    if (lay == VT_LAY_LINHA) {
      // Glass/blur helpers may temporarily replace scissor state. Restore the
      // page viewport before every card so no text can cross the fixed header.
      if(layout_desktop_ativo()) gfx_recorte(0, corteTopo, NV_TELA_W, NV_TELA_H-corteTopo);
      // Linha larga: nao cresce; o cartao afunda com o OK.
      { GfxTransforma tr = vtCartaoIni(i, vtTimelineCard(cy), sel);
        timelineCard(i, cy, ac, x0 + desl, tr);
        gfx_transforma_por(tr); }
      continue;
    }
    if (!viewItem(i, &it)) continue;
    // A Saga aplica a escala por dentro: a trilha dela liga dois cartoes.
    const GfxTransforma tr = lay == VT_LAY_SAGA ? gfx_transforma_ler() : vtCartaoIni(i, (GfxRect){ cx, cy, w, h }, sel);
    switch (lay) {
      case VT_LAY_RANKING: rankingCard(i, &it, cx, cy, w, h, ac, agora, sel); break;
      case VT_LAY_SAGA:    sagaCard(i, &it, cx, cy, w, h, ac, agora, sel, n); break;
      case VT_LAY_MURAL:   muralTile(i, &it, cx, cy, w, h, ac, agora, sel); break;
      default:             cartazGrade(i, &it, cx, cy, w, h, ac, agora, sel);
    }
    gfx_transforma_por(tr);
  }
  if (!n) botaoMaisVistos(a, x0, VT_TOPO + 32.0f, 0);
  if(!n&&desc_vertudo_carregando())for(int i=0;i<VT_COLS;i++) {
    float w=vtTelefone()&&!timeline?VT_CARD_W:248.0f;
    float h=vtTelefone()&&!timeline?VT_CARD_H:372.0f;
    gfx_cor((GfxRect){x0+i*(w+VT_GAP_X),VT_TOPO,w,h},.06f,.12f,.13f,.15f,a);
  }
  // O que passa da base apaga no fundo, nao e cortado seco na borda da tela.
  // O painel vem depois e fica por cima.
  if (n > 0 && lay != VT_LAY_FLUXO)
    gfx_rect((GfxRect){ 0, NV_TELA_H - 120.0f, NV_TELA_W, 120.0f }, 0, GFX_VEU_BAIXO,
             0, 0, 0, 0, NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B, 0.92f * a);
  gfx_sem_recorte();

  // CABECALHO por cima do recorte, entao ele nunca compete com a arte.
  themeHeader(a,x0);
  if (collection) botaoExibicao(a, cabCy);
  generoDesenhar(a, x0);
  if (collection && estiloAbas() == VT_AB_MENU) abasMenuDropdown(x0, a);

  if (n > 0 && !vtTelefone()) { if (lay == VT_LAY_FLUXO) fluxoInfo(a, x0); else painel(a); }
  gfx_escala_sair(escalaAnterior);
}
