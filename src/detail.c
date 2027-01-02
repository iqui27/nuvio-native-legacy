#include "imdbnota.h"
// Tela de detalhe do titulo, no layout do APP WEB (sessao LOGADA).
//
// O port comecou copiando o app da Apple TV, e cada pedaco dessa heranca foi
// sendo devolvido a medida que o web era MEDIDO. O que restava dela ate agora
// era tudo o que fica abaixo da dobra — pilulas de temporada de 236x63, card de
// episodio com o texto ABAIXO da miniatura, secoes "Trailers", "Como assistir"
// e "Sobre". Nada disso existe no web. O que existe, medido em 1920x1080 na
// serie "Silo" com o perfil do dono:
//
//   1. A tela e UM documento rolavel de 2144px de altura. O hero ocupa os
//      primeiros 1080 e ROLA junto: nao ha cabecalho fixo nem logo centralizado
//      no topo. Descer nao "estica" nada — apenas rola.
//   2. As secoes sao quatro: abas de temporada (269x80), fileira de episodios
//      (cards 640x422 com o texto DENTRO da miniatura), abas de informacao
//      ("Criador e elenco | Avaliacoes | Mais como este | Trailer") e a fileira
//      de elenco (avatar 140 redondo).
//   3. Rolar leva o topo do grupo focado a 33% da altura util (40% nas abas de
//      informacao). Isto esta no fonte do web (DETAIL_ROW_FOCUS_TARGET) e foi
//      conferido medindo o scrollTop nos quatro grupos.
//   4. Ao rolar, a arte de fundo NAO desfoca: ela vai a 15% de opacidade em
//      0.8s. O desfoque gaussiano era do app da Apple TV.
#define NV_TXT_TELA   // NV_TELA_W/H = tela virtual da escala de texto (escala.h)
#include "escala.h"
#include "detail.h"
#include "perfisessao.h"
// Desktop content clears the pinned sidebar; the backdrop remains full bleed.
#ifdef NV_DESKTOP_UI
#undef NV_DETP_X
#define NV_DETP_X (layout_desktop_ativo()?ANC(ajustes_conteudo_x()-28):96.0f)
#undef NV_DETW2_X
#define NV_DETW2_X (layout_desktop_ativo()?ANC(ajustes_conteudo_x()-28):96.0f)
#endif
#include "srvidx.h"
#include "biblioteca.h"
#include "detail_acoes.h"
#include "filmo.h"
#include "creditotoca.h"
#include "teclavoltar.h"
#include "focoprof.h"
#include "posterprov.h"
#include "episodios.h"
#include "fontepref.h"
#include "fonteantecipa.h"
#include "idioma.h"
#include "ctxmenu.h"
#include "ctxlista.h"
#include "trilhas.h"
#include "trilhasdados.h"
#include "ilha.h"
#include "idiomacod.h"
#include "badges.h"
#include "marco.h"
#include "titulotempo.h"
#include "relogiofim.h"
#include "linguas.h"
static TituloTempo detalheTempo;
#include "ajustes.h"
#include "home.h"
#include "extras.h"
#include "sinopse.h"
#include "trailer.h"
#include "memlog.h"
#include "trailerimdb.h"
#include "trailerapple.h"
#include "trailerfonte.h"
#include "traileryt.h"
#ifdef NV_TRAILERIO
#include "trailerio.h"
#endif
#include "player.h"
#include "agenda.h"
#include "agendaui.h"
#include "vistoep.h"
#include "vaitocarui.h"
#include "pessoa.h"
#include "streams.h"
#include "descoberta.h"
#include "diretor.h"
#include "diario.h"
#include "trakt.h"
#include "gfx.h"
#include "botoes.h"
#include "vertudo.h"
#include "text.h"
#include "tintafoco.h"
#include "tex_cache.h"
#include "focus.h"
#include "anim.h"
#include "trailercinema.h"
#include "veuhero.h"
#include "revela.h"
#include "fusao.h"
#include "textogate.h"
#include "layout.h"
#include "relogiocap.h"
#include "corviva.h"
#include "trocaarte.h"
#include "telefoneui.h"
#include "detmais.h"
#include "catalogo.h"
#include "idbase.h"
#include "artehero.h"
#include "recomenda.h"
#include "reacao.h"
#include "recenviar.h"
#include "serieaud.h"
#include "seriefrases.h"
#include "fundo.h"
#include "notasui.h"
#include "musica.h"
#include "musicaui.h"
#include "qrtex.h"
#include "travaui.h"
#include "trava.h"
#include "servidores.h"
#include "rewatch.h"
#include "rewatchui.h"
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <math.h>
#include "ponteiro.h"
static void navigationTarget(float,float,float,float,PonteiroFn,PonteiroFn,int,int);
static int navigationMove(SDL_Keycode);
#define ponteiro_alvo navigationTarget
#include "rolagemtoque.h"
#include "plrui.h"
#include "avisodisp.h"
#include "svdesenho.h"
#include "amigostitulo.h"
#include "juntos.h"
#include "juntosui.h"
#if (defined(__GNUC__) || defined(__clang__)) && !defined(_WIN32)
#ifndef NV_DETAIL_JUNTOSUI_WEAK
#define NV_DETAIL_JUNTOSUI_WEAK
__attribute__((weak)) int juntosui_aberta(void) { return 0; }
__attribute__((weak)) int juntosui_cobre_ilha(void) { return 0; }
#endif
#endif
#include "companion.h"
#include "companionui.h"
#include "amigostitulo_ui.h"
#include "temporadas_grafico.h"
#include "detrotulo.h"
#include "dethero.h"
#include "logotitulo.h"
#include "okgesto.h"
#ifdef NV_TPK
#include "tpkteclas.h"
#endif
#include "video.h"
#include "faroldetalhe.h"
#include "proximo.h"
#include "faroltexto.h"
#include "ilhaacao.h"
#include "ilhaobra.h"
extern void ilhaacao_feita(const IlhaAcao *a) __attribute__((weak));
extern int  perfis_ativo(void) __attribute__((weak));
extern int  perfil_ajustes_travados(int idx) __attribute__((weak));
extern int  farolsinal_recomendar(void) __attribute__((weak));
extern void farolsinal_mais_assim(const CatItem *ci) __attribute__((weak));
extern void farolsinal_recusar(const CatItem *ci) __attribute__((weak));
extern void farolsinal_desfazer_recusa(const CatItem *ci) __attribute__((weak));
extern int  farol_recusar_titulo(const char *imdb) __attribute__((weak));
extern int  farol_restaurar_titulo(const char *imdb) __attribute__((weak));
extern int  farolcompara_abrir_titulos(const int *catIndices, int n,
                                       const int32_t *pontos, int tempoMin) __attribute__((weak));
extern void ctx_comparar_somar(int catIdx, const CatItem *ci) __attribute__((weak));
static void detDesfazerNaoEParaMim(const void *p) {
  const CatItem *item = p;
  int ativo = perfis_ativo ? perfis_ativo() : 0;
  if (!item || !item->imdb[0]) return;
  if (perfil_ajustes_travados && perfil_ajustes_travados(ativo)) return;
  if (farolsinal_desfazer_recusa) farolsinal_desfazer_recusa(item);
  if (farol_restaurar_titulo) farol_restaurar_titulo(item->imdb);
}
static void ponteiroDetalhe(int r, int c);   // ponteiro do Magic Remote (#99)
static int moverFileira(int dy);
static void heroReiniciar(void);
static Uint32 heroSobreEm;   // abriu por cima de outro titulo: a pagina que sai (app.c) apaga antes de o texto novo acender

static int detalheRetrato(void) {
#ifdef NV_TOUCH_UI
  return NV_TELA_W < NV_TELA_H;
#else
  return 0;
#endif
}
// Telefone fechado em retrato (iPhone Duo, tela externa): mesma escala do mock
// em pontos que a home usa (abfec7258). Tablet em retrato segue o layout largo.
#define RET_MOCK_W 466.0f
static float retPt(float pt) { return pt * NV_LAYOUT_REAL_W / (RET_MOCK_W * gfx_escala()); }
static float retFator(float ptPorPx) { return ptPorPx * NV_LAYOUT_REAL_W / RET_MOCK_W; }
static float retEm(float f, float eh) { gfx_escala_sair(f); return eh / f; }
static int detalheRetratoFone(void) {
#ifdef NV_TOUCH_UI
  return layout_modo_mobile() && NV_TELA_H > NV_TELA_W;
#else
  return 0;
#endif
}
static int heroServidor(void);
static int heroSpecAtivo(void);
static const char *logoDe(int i);
static int estiloPalco(void);
static int palcoSecaoEmCena(void);
static int estiloTabs(void);
static int estiloVitrine(void);
static int rolagemTransitando(void);
static void rolagemAbrirAba(void);
static int rolagemArmarReacao(int c, int acao);
static int rolagemReacaoValida(int c);
static void rolagemReacaoAtivar(int c, int acao);
static void revalidarIdx(void);
static void heroSpecFecharOverlays(void);
static int minutosDe(const char *s);
static float larguraTextoHero(void) {
#ifdef NV_DESKTOP_UI
  if (layout_desktop_ativo() && !heroServidor()) return fminf(860, NV_TELA_W-NV_DETP_X-48);
#endif
  if (heroServidor()) return 700.0f;
  return detalheRetrato() ? fminf(NV_DETW2_TEXTO_W, NV_TELA_W - 192.0f) :
    ajustes_detalhe_topo()==1 ? 900 : 1040;
}
static float larguraLogoHero(void) {
  return detalheRetrato() ? fminf(NV_DETW_LOGO_MAXW, larguraTextoHero()) : 768.0f;
}
static float larguraDetalhes(void) {
  return detalheRetrato() ? fminf(NV_DETF_DET_W, NV_TELA_W - NV_DETP_X * 2) : NV_DETF_DET_W;
}
static GfxRect heroAcaoRect(float *x, float *cy, float w, float h) {
  if (detalheRetrato() && *x + w > NV_TELA_W - 96.0f) {
    *x = 96.0f;
    *cy += NV_DETW2_CIRC + NV_DETW2_BTN_GAP;
  }
  return (GfxRect){*x, *cy - h * .5f, w, h};
}

// Teto de itens por secao. 24 e nao 8: uma temporada de "Silo" tem 10
// episodios e o vetor de 8 escondia os dois ultimos — a lista parecia menor do
// que a serie e.
// Teto ANTIGO: 24. Como a lista de episodios e UNICA (todas as temporadas
// juntas, ver irParaTemporada), 24 nao cobre nem uma serie media: da terceira
// temporada em diante os episodios sumiam do foco e a aba de temporada nao
// achava para onde ir.
// 240 TAMBEM FICOU CURTO: a fileira hoje mostra uma temporada so, mas novela
// diaria passa de 240 episodios numa temporada ("Plus belle la vie" tem 250) e
// anime longo vem numa temporada so (Detective Conan passa de 1100). O que
// passava do teto sumia da fileira, embora o progresso o contasse.
#define N_ITENS    2048
// SEIS secoes, mas nenhum titulo usa as seis: serie acende as quatro primeiras
// e filme acende as tres ultimas. As que nao valem para o tipo devolvem 0 em
// secaoN, e focus_mover PULA fileira vazia — entao a ordem do enum ja entrega a
// ordem visual certa nos dois casos, sem tabela de tradusao no meio:
//   serie -> Temporadas, Episodios, Abas, Elenco
//   filme -> Elenco, Trailers, Detalhes
// Cartao de "Recomendacoes" e de "Comentarios". Ficavam junto das funcoes que
// os desenham, la embaixo; subiram porque larguraItem e xItem, no topo,
// precisam deles para posicionar as SECOES novas.
// Glass UI (mockup "Detalhe", "Mais como este"): cartaz 218x327, vao 24.
#define REL_CARD_W   200.0f
#define REL_CARD_H   300.0f
#define REL_CARD_GAP  24.0f

// MINI CARD DA COLECAO (#194, 2a volta). Um cartao UNICO deitado, e nao uma
// fileira de cartazes: o dono viu a lista de nomes e pediu algo que "nao fique
// igual a fileira de recomendados". Largura entre a miniatura de trailer (520)
// e o card de episodio (640x414) da mesma pagina, canto do trailer.
#define COL_CARD_W   760.0f
#define COL_CARD_H   300.0f
#define COL_CARD_RAIO 24.0f
#define COL_CARD_PAD  36.0f
#define MUS_W          960.0f
#define MUS_H          292.0f
#define MUS_CAPA       200.0f
#define MUS_QR        190.0f
// Cartazes em escada no lado direito do card: o da frente e o primeiro da
// saga, os de tras menores e deslocados para a esquerda.
#define COL_CAPA_H   228.0f
#define COL_CAPA_W   152.0f
#define COL_CAPA_DX   72.0f
// Tela de lista: coluna da colecao a esquerda, partes a direita.
#define COLL_TOPO    120.0f
#define COLL_ESQ_W   420.0f
#define COLL_X       620.0f
#define COLL_LIN_H   236.0f
#define COLL_LIN_GAP  18.0f
#define COLL_PO_W    140.0f
#define COLL_PO_H    210.0f

static float colecaoTopo(void) { return detalheRetrato() ? 480.0f : COLL_TOPO; }
static GfxRect colecaoListaRect(void) {
  float x = detalheRetrato() ? NV_DETP_X : COLL_X;
  return (GfxRect){x, colecaoTopo(), NV_TELA_W - NV_DETP_X - x, NV_TELA_H - colecaoTopo() - 60.0f};
}

// Cartao de produtora/rede: o dobro aproximado do `.detail-company-card` do web
// (180x70 em px de CSS) — na TV 1080p os cards medem em torno disto.
// Glass UI (mockup "Detalhe", "Producao"): o .estu e uma pilula de 52 com o
// nome em 18/500 a 80%, padding 22, vao 12, quebrando linha na largura da
// coluna.
#define EST_CARD_W 360.0f
#define EST_CARD_H   180.0f
#define EST_GAP       18.0f
#define EST_PAD       22.0f
// MEDIDO na referencia (TCL, 1920x1080): cartao 722x466, vao 25, canto 20.
// 722x466 era o MEDIDO na TCL; o dono, olhando a C9 em 19/09/2026, mandou
// encolher ("ta gigante") — o mesmo veredito dos botoes do detalhe na 1.3.2.
// 600x340 mantem a proporcao e as seis linhas de texto com leading de 30.
// Glass UI (mockup "Detalhe", "O que estao dizendo"): tres blocos .gl de
// 560x230 com vao de 24, padding 28, raio 26.
#define COM_CARD_W   556.0f
#define COM_CARD_H   212.0f
#define COM_PAD       24.0f
#define COM_CARD_GAP  24.0f
// Altura da CHAMADA das duas secoes sob demanda: a linha do titulo (TXT_HEADLINE,
// 38), a da procedencia e a do custo (TXT_DET_META2, 23), com os mesmos vaos
// que o cabecalho dos proprios modulos usa. Constante e nao medida por txt_linha
// porque ela entra em alturaSecao, que roda no empilhamento de todo quadro.
#define CHAMADA_H    124.0f
// Divisao do par frases | ficha. 1040 e a largura do bloco de texto do heroi
// (NV_DETW2_TEXTO_W) e dos "Detalhes do Filme", e os 592 que sobram sao
// exatamente a largura em que a ficha de producao foi desenhada e julgada (ver
// a nota no fim de seriefrases.c). 1040 + 96 + 592 = 1728, a faixa inteira.
#define FR_COL_W    1040.0f
#define FR_COL_GAP    96.0f

#define N_SECOES    18
// Trilho do segmentado de temporadas (.seg): 5 px de folga em volta dos itens.
#define DET_SEG_PAD   5.0f
#define N_ELENCO    6

static HomeItem item;
static int  aberto = 0, saindo = 0;
static int  detEpAlvoT = 0, detEpAlvoE = 0;
static unsigned ciclo = 0;
static int  idx = 0;                 // titulo atual dentro do acervo
// A IDENTIDADE do titulo aberto, e uma copia dele. Ver revalidarIdx.
// Do tamanho do CatItem.imdb: com [24] o id de canal ao vivo ("pp-live:...",
// mais de 23 caracteres) era cortado, revalidarIdx nunca o achava e reinseria a
// copia da abertura a cada quadro (D1 da 1.7.0: "saiu de 740 para 741"...).
static char idxImdb[sizeof(((CatItem *)0)->imdb)];
static CatItem idxCopia;
static int  idxTemCopia;
// Ultima revisao do catalogo que esta pagina ja tratou. Ver detail_atualizar.
static unsigned revistaVista;
// cat_geracao_episodios() da ultima vez que se conferiu a lista. Zerada na
// abertura (abrirInterno) para o primeiro quadro conferir sempre.
static unsigned epGerVista; static int epGerConferido;
// O tipo (serie ou nao) com que os extras foram pedidos nesta abertura. Item
// de tipo incerto ("anime" de catalogo do AIOMetadata) abre como filme e o
// /meta o resolve como serie depois (descoberta.c, buscarEps): ai os extras
// sao repedidos por /tv e /shows. Ver o laco de atualizacao.
static int extrasSerie;
static float t = 0.0f;               // 0 = card na home, 1 = tela cheia
// Dois estados, nao tres: o hero (nivel 0) e a pagina rolada (nivel 1). O
// nivel intermediario "cartao vira tela cheia" so fazia sentido enquanto havia
// cartao; no web a tela ja nasce cheia.
static int  nivel = 0;
// Ficha da pessoa por cima da tela de titulo. Nao e um `nivel` a mais porque
// nao e um estado da MESMA pagina: e outra tela, que aparece e sai inteira.
static int  pessoaAberta;
static unsigned pessoaGeracao;
static struct PessoaBusca {
  SDL_atomic_t pronta, refs;
  unsigned geracao;
  long titulo, id;
  char imdb[96], tipo[16], nome[64], foto[512];
} *pessoaBusca;
static void pessoaBuscaCancelar(void) {
  pessoaGeracao++;
  struct PessoaBusca *b = pessoaBusca;
  pessoaBusca = NULL;
  if (b && SDL_AtomicDecRef(&b->refs)) free(b);
}
// SEGURAR OK NUMA LISTA DA PAGINA = o menu do cartaz (ctxlista.h): filmografia,
// lista da saga e a fileira "Recomendações". Os retangulos sao os do ultimo
// desenho do cartao em foco (antes do zoom do foco).
static CtxHold holdLista;
static GfxRect relFocoRect, colFocoRect, pesFocoRect;
static char    relFocoArte[NV_TEX_URL_MAX], colFocoArte[NV_TEX_URL_MAX], pesFocoArte[NV_TEX_URL_MAX];
static int  pessoaFoco;
// Primeira LINHA visivel da filmografia. A grade tem 6 por linha e cabem duas
// linhas na tela; sem isto o resto dos creditos era cortado sem aviso.
static int  pessoaLinha;
static int  pedAbrir = -1;
static CreditoToca tocaCredito;   // Continuar ou Rever na ficha da pessoa
// DE ONDE SE VEIO, quando um titulo e aberto de dentro de outro (Recomendacoes,
// filmografia, colecao). Sem isto o Voltar fechava a pagina e caia na Home em
// vez de voltar ao titulo anterior (dono, 05/10/2026). Zerada quando a pagina
// nasce de fora; app.c avisa cada troca por detail_volta_notar.
static int  voltaPilha[8], nVolta, voltando;
static void cbPrepararVolta(int sec, int item, int aba);
static struct { int fileira,coluna,nivel,botao,temporada,aba,cbSec,cbItem,cbAba; float y; int colunas[N_SECOES]; } voltaEstado[8];
static int restaurarVolta;
static int trilhaPendente, trilhaVolta = -1;
// Foco DENTRO da aba "Mais como este", que e uma lista vertical propria e nao
// uma das fileiras horizontais do focus.c.
static int  relFoco;
// TELA DE LISTA DA COLECAO: o OK no mini card abre, por cima da pagina, a saga
// inteira em ordem, uma parte por linha. Mesmo papel da ficha da pessoa: outra
// tela, que come os eventos enquanto esta aberta e sai inteira no Voltar.
static int   colListaAberta, colListaFoco;
static float colListaEntrada;
static float colListaScroll, colListaVel;
static void abrirListaColecao(void);
static void abrirParteColecao(void);
static void eventoListaColecao(const SDL_Event *e);
static void desenhaListaColecao(float a);
// Temporada escolhida no painel de notas por episodio (indice em extras).
static int  ratTemp;
// 1 depois que ratTemp foi conciliado com a temporada da PAGINA usando a lista
// do Trakt ja carregada. Zero enquanto a lista nao chegou — ver detail_atualizar.
static int  ratSinc;
#define PES_FOTO_W   280.0f
#define PES_FOTO_H   420.0f
#define PES_COL_X    (NV_DETP_X + PES_FOTO_W + 56.0f)
#define PES_CARD_W   212.0f
#define PES_CARD_H   318.0f
#define PES_CARD_GAP  32.0f
#define PES_POR_LINHA  6
static int pessoaColunas(void) {
  if (!detalheRetrato()) return PES_POR_LINHA;
  int n = (int)((NV_TELA_W - NV_DETP_X - PES_COL_X + PES_CARD_GAP) / (PES_CARD_W + PES_CARD_GAP));
  return n < 1 ? 1 : n > PES_POR_LINHA ? PES_POR_LINHA : n;
}

static int maisAcoes;
static float acoesVis, acoesVel;
static int acoesJuntos;
// Fluxo 10 (D-01 / T39): preserva foco anterior do Detalhe ao voltar da sala descartada.
static struct {
  int ativo;
  int nivel;
  int botao;
  int heroAcao;
  int maisAcoes;
  int fileira;
  int coluna;
  int focoVersao;
  int focoTrava;
  int focoAmigos;
  int focoServidor;
} f10RetFoco;
static void f10SalvarFocoDetalhe(void);
static void f10RestaurarFocoDetalheSeVoltou(void);
static int topoVersao(void) { return ajustes_detalhe_topo() != 1; }
static int topoPessoal(void) { return ajustes_detalhe_topo() != 0; }
static VaiTocar vaiTocar;
static int focoVersao;
static float versaoFoco;
static GfxRect versaoRect;
static int focoTrava;
static float travaFoco;
static GfxRect travaRect;
static int  botao = 0;      // botao em foco no hero
static GfxRect maisAncora;  // onde o "..." foi desenhado (ilha detmais.h)
// A ILHA DE AMIGOS (quem assistiu/gostou deste titulo), logo abaixo dos botoes:
// um alvo focavel do nivel 0, entre os botoes e as secoes. Baixo nos botoes cai
// nela, baixo nela entra nas secoes, cima volta aos botoes. OK pede ao roteador
// (app.c) para abrir o painel Social na atividade deste titulo.
static int  focoAmigos = 0;
static int focoServidor = -1, fonteServidorPedida = -1;
static unsigned char servidoresDisponiveis;
static float serverActionFocus[3], serverChipFocus[3];
static int srvAvailabilityIndex = -1;
static unsigned srvAvailabilityVersion;
static void ponteiroServidor(int p, int unused) { (void)unused; nivel = 0; focoVersao = 0; focoTrava = 0; focoAmigos = 0; focoServidor = p; }
static int  pedAmigos = 0;
static int  pedExplorar = 0;   // circular "Explorar": o roteador abre a toca neste titulo
static int  pedEstiloPagina = 0; // More › Page style: o roteador abre Ajustes › Page style
static int  pedExplorarSelo = -1; // selo do Farol que pediu (FP_SELO_*), -1 = generico
static int32_t pedExplorarSeloId = 0; // id do selo (TMDB > 0 ou hash local < 0)
static char pedExplorarFio[64];   // fio cru do selo (kw de tema ou genero local)
#define DET_PTR_AMIGOS 99
#define NV_DETW_AMIGOS_H   76.0f
#define NV_DETW_AMIGOS_GAP 18.0f
static int  amigosDoTitulo(AmigosTitulo *t) {
  const CatItem *c = cat_item(idx);
  return c && c->imdb[0] && amigostitulo_obter(c->imdb, t);
}
// O ULTIMO EPISODIO da serie (a ultima temporada que o extras conhece), para
// "Rafa terminou a série". 0/0 = nao se sabe ainda: a frase nunca e afirmada.
static void ultimoEpisodio(int *t, int *e);
// Os pedidos comuns da ficha usam 1. A origem da retomada vive no proprio
// pedido e expira junto com ele ao consumir, cancelar ou abrir outra obra.
// O 2 fica livre: e o "tocar da fala" da ficha em cinemab.inc, gravado como numero.
enum { PED_PLAY = 1, PED_RETOMAR_PRIMARIO = 3, PED_RETOMAR_CONFIRMADO };
static int  pedReproduzir = 0, pedReproduzirExterno = 0, pedMarcar = 0, pedFontes = 0;
// Marcar como ASSISTIDO. Separado de pedMarcar, que e "adicionar a lista".
static int  pedAssistido = 0;
static char pedAssistidoId[24];
static char pedAssistidoTipo[16];  // o tipo do titulo do pedido (com o id)
// A INTENCAO do pedido, fixada no gesto: 1 marcar, 0 desmarcar. O roteador
// aplica ESTE valor (idempotente), nunca o inverso do estado que ele relê:
// uma sincronizacao do historico entre o OK e o roteador nao vira Mark em Unmark.
static int  pedAssistidoIntencao = -1;
static int  pedDoInicio = 0;         // botao "Reproduzir desde o inicio"
static Uint32 okDesceEm = 0;
#ifdef NV_TPK
static TpkInicioOk okPrimarioTpk;
#endif
// O GESTO DE OK E DE UMA TECLA FISICA E DE UMA ACAO (okgesto.h): o .tpk manda
// Return, KP_Enter e Select como SDLK_RETURN com o scancode da tecla. So o
// KEYUP da MESMA tecla conclui; no hero [spec] vale a acao armada no KEYDOWN,
// nao o indice no KEYUP (o trailer pode entrar na linha no meio do gesto).
static int okTecla = 0, okAcaoArmada = -1;
// O TITULO DO GESTO, tirado no KEYDOWN junto com a acao armada: o que o hero
// mostrava (id, tipo, T/E). Mark e Rate escrevem NESTE alvo, nunca no que o
// indice da pagina apontar no KEYUP (o catalogo pode ser republicado no meio).
// A tecla cancelada (outra tecla com o OK descido) e engolida no despacho
// comum, app_evento, antes de qualquer camada (detail_ok_tecla_armada).
typedef struct {
  int tem, temEp, t, e;
  char imdb[64], tipo[16];
  unsigned cicloRetomar;
  NvPerfilSessao perfilRetomar;
} HeroAlvo;
static HeroAlvo okAlvo, pedRetomarAlvo;
static int okBloqueadoEntrada;
static void okLimpar(void) {
  okDesceEm = 0u; okTecla = 0; okAcaoArmada = -1; okAlvo.tem = 0; okBloqueadoEntrada = 0;
#ifdef NV_TPK
  okPrimarioTpk = (TpkInicioOk){0};
#endif
}
static float pg = 0.0f;              // 0..1: hero -> pagina rolada
static float palcoRespirarShot = 0.0f; // NV_SHOT_HOOKS: o deslocamento da respiracao do palco no ultimo quadro
static float alvoPg = 0.0f;         // destino do pg (detail_transicao)
static float rolagemEntrada, rolagemDestino;
static float rolagemPouso = 1;    // 0 na subida do hero; depois dela o veu, o logo e o texto da secao acendem juntos
static float rolagemTempDesl;
static int rolagemDoHero;
static int rolagemAba = -1;          // aba aberta pelos chips de About
static int rolagemReacao = -1;       // -1: cartão de nota; demais: ação da fileira
static Foco foco;
static float animFoco[N_SECOES][N_ITENS];
// Lower-section readers share the row focus/scroll springs.
static int lowerList, lowerCursor, studioBrowse;
static float lowerEnter, lowerScroll, lowerScrollVel, lowerTarget;
static float lowerFocus[N_ITENS];
static int lowerFeed(void);
static int lowerCount(void);
// C.13: section dim eases with the focus spring (1 focused row, .42 others) and
// each section reveals once, the first time it is on screen after the open.
static float secA[N_SECOES];
static Uint32 secVisto[N_SECOES];
static float secaoAlvo(int r);
static float scrollSec[N_SECOES];    // rolagem HORIZONTAL de cada fileira
static float scrollY = 0.0f;         // rolagem VERTICAL do documento
static int notaMinha(void) {
  const CatItem *ci=cat_item(idx); DiarioTitulo d;
  if (!ci) return 0;
  int nota = reacao_nota(ci->imdb);
  return nota ? nota : diario_titulo(0,ci->imdb,&d) ? d.nota10 : 0;
}
static void notaAbrir(void) {
  reacao_detalhe_abrir(cat_item(idx));
}
static int detalheTemReviewLb(void) {
  const CatItem *ci = cat_item(idx);
  DiarioTitulo dt;
  if (!ci || !ci->imdb[0]) return 0;
  if (diario_titulo(0, ci->imdb, &dt) && (dt.flags & DIARIO_F_REVIEW)) return 1;
  return companion_tem_resenha_lb(ci->imdb);
}
static void acionarEscreverNoCelular(void) {
  const CatItem *ci = cat_item(idx);
  CompDispositivo disps[COMP_MAX_DISPOSITIVOS];
  if (ci && ci->imdb[0]) {
    char lb[COMP_URL_MAX] = {0};
    companion_resenha_link_lb(ci->imdb, lb, sizeof lb);
    companion_definir_resenha(ci->imdb, notaMinha(), 0, lb);
  }
  if (companion_dispositivos(disps, COMP_MAX_DISPOSITIVOS) > 0 || companion_conectado_n() > 0) {
    if (companion_chamar_celular("", COMP_MOTIVO_RESENHA)) {
      ilha_avisar("companion", ILHA_INFO, "aj_smartphone",
                  i18n("Chamando celular..."), 2500u, 0);
      return;
    }
  }
  if (companion_disponivel()) companionui_abrir_parear();
}


static float detalheExpo(float p) {
  return p<=0 ? 0 : p>=1 ? 1 : 1-exp2f(-10*p);
}
static GfxRect detalheEscala(GfxRect r,float f,float escala) {
  float dw=r.w*escala*f,dh=r.h*escala*f;
  return (GfxRect){r.x-dw*.5f,r.y-dh*.5f,r.w+dw,r.h+dh};
}
// C.13: every tile takes the user's "Foco no cartaz" (focoprof.h). On: the
// mock's spring growth plus the white ring; off: no ring, the shared 8 %.
static float detalheFocoEscala(float escala) {
  (void)escala;
  return layout_desktop_ativo() ? .025f : FOCO_ZOOM;
}
static GfxRect detalheFoco(GfxRect r,float raio,float f,float escala,float a) {
  r=detalheEscala(r,f,detalheFocoEscala(escala));
  // Glass UI 2.0 (.cz.foco): quem esta em foco sobe, com a escala acima e a
  // sombra caida, sem aro. "Borda no cartaz em foco" e o anel da Home; aqui o
  // fio branco de 1 px competia com a elevacao.
  gfx_vidro_elevacao(r,f,a);
  if (layout_desktop_ativo()) foco_anel(r,raio,f,a);
  return r;
}
static float corpoAlpha(float entrada) { return entrada; }
// No telefone o documento ja aparece no topo; a grade de arte precisa ser
// a unica camada de conteudo durante a entrada e a saida tambem.
static int corpoSobArte(void) {
  return telefoneui_ativo() && trocaarte_visivel() > 0.005f;
}
static int corpoOculto(int serie) { (void)serie; return 0; }
// Velocidade da mola de 2a ordem da rolagem (anim_mola2): partida macia e
// cauda exponencial, a MESMA curva que a home mede. A de 1a ordem que estava
// aqui partia na velocidade maxima e o primeiro quadro ja saltava 12%.
static float velSec[N_SECOES], alvoScrollSec[N_SECOES], velY = 0.0f;
#ifdef NV_TOUCH_UI
static ToqueRolagem toqueDetalhe, toqueSec[N_SECOES], toqueColecao, toquePessoa, toqueLower;
static int toqueSecAtiva = -1;
static float toquePessoaOffset;
static void toqueDetalheLimpar(void) {
  toquerol_limpar(&toqueLower);
  toquerol_limpar(&toqueDetalhe); toquerol_limpar(&toqueColecao); toquerol_limpar(&toquePessoa);
  for (int r = 0; r < N_SECOES; r++) toquerol_limpar(&toqueSec[r]);
  toqueSecAtiva = -1;
}
static void toqueDetalheSincronizarModo(void) {
  static int mobileAntes;
  int mobile = layout_rolagem_livre();
  if (!mobile) {
    toqueDetalheLimpar();
    toquePessoaOffset = 0;
    if (mobileAntes && pessoaAberta) {
      int linha = pessoaFoco / PES_POR_LINHA;
      if (pessoaLinha > linha) pessoaLinha = linha;
      else if (pessoaLinha + 1 < linha) pessoaLinha = linha - 1;
    }
  }
  mobileAntes = mobile;
}
#endif
// Miniatura de episodio e cartaz relacionado chegando: esvanecem sobre o
// esqueleto em vez de trocar num quadro (revela.h). Um registro por coluna.
#define DET_REV_EP 64
static RevelaArte revEp[DET_REV_EP], revRel[EX_REL_MAX];
// TRAILER NO FUNDO (trailer.h). `trailerDesde` e o instante em que a pagina
// assentou, para o autoplay esperar a pessoa ler antes de a arte virar
// video; `trailerTentado` garante uma tentativa por abertura (o video acaba,
// a arte volta e fica); `trailerFade` e a mistura arte -> video.
static Uint32 trailerDesde = 0;
static int    trailerTentado = 0;
#ifndef __EMSCRIPTEN__
static int    trailerYtFalhou = 0;
static int    trailerAutoQual = 0;
#endif
#ifdef NV_ANDROID
// No Android abrir o trailer descarta o preparo nativo. So a geracao aberta
// pelo autoplay desta ficha pode ceder o video ao mesmo preparo.
static struct {
  unsigned geracao, token;
  Uint32 desde;
  int voltou;
} trailerPreparo;
#endif
static int    trailerCartaoPend = -1;   // card whose native search is running; its YouTube opens if that finds nothing
#ifdef NV_TPK
static int trailerYoutubeProximo = 1;
static int trailerYoutubePendente, trailerYoutubePedido, trailerYoutubeK;
static unsigned trailerYoutubeCiclo;
static int trailerYoutubeFallbackK = -1;
static unsigned trailerYoutubeFallbackCiclo;
static int trailerYoutubeIgnoraCartao;
static int trailerYoutubeSom;
static void trailerYoutubeCancelar(void) {
  trailerYoutubePendente = 0;
  trailerYoutubePedido = 0;
  trailerYoutubeFallbackK = -1;
  trailerYoutubeFallbackCiclo = 0;
  trailerYoutubeIgnoraCartao = 0;
  trailerYoutubeSom = 0;
}
static int trailerYoutubeNovoPedido(void) {
  int id = trailerYoutubeProximo;
  trailerYoutubeProximo = id >= INT_MAX ? 1 : id + 1;
  return id;
}
#endif
// ESCADA COM PRAZO do autoplay na Samsung: a fonte aberta (TRF_APPLE,
// TRF_YOUTUBE de trailerfonte.h), 0 = nada aberto, -1 = acabou a escada. Antes a pagina abria a Apple e esperava para
// sempre — o log 1646 mostra o HLS pedido e nenhuma linha depois. Agora, sem
// `playing` em NV_TRAILER_PREPARA_MS (ou com erro), fecha, loga e tenta o
// proximo degrau uma vez.
static int    trailerEtapa = 0;
static Uint32 trailerPrazo = 0;
#ifdef __EMSCRIPTEN__
static int trailerDublado, trailerEtapaCheia;
#endif
// ESQUERDA no comeco de QUALQUER fileira da pagina (e na coluna 0 da
// filmografia, e na lista da colecao): o app abre a barra lateral POR CIMA da
// pagina, que continua viva embaixo — mesmo foco, rolagem e trailer (dono,
// 03/10: "pode abrir por cima"). Antes a tecla ligava `saindo` junto e a
// pagina fechava para a barra abrir sobre a tela de baixo. Voltar/DIREITA na
// barra devolvem o foco aqui; um destino escolhido fecha a pagina (app.c).
static int    pediuMenu = 0;   // ESQUERDA na borda: abrir a barra por cima (ver app.c)
static int    pediuRelogio = 0; // CIMA no hero: focar a ilha do relogio (app.c)
static int    pedFontesT = 0, pedFontesE = 0;   // episodio travado junto do pedido de fontes
// A barra esta aberta por cima (detail_sob_menu): o trailer segue tocando,
// MUDO, e o som volta quando ela fecha. `somAntesMenu` lembra se tinha som.
static int    sobMenu = 0, somAntesMenu = 0;
static float  trailerFade = 0.0f;

// --- CARROSSEL DA DINAMICA (layout "Dinâmica (Apple TV)" da home) ----------
//
// Na Dinamica o titulo aberto de uma fileira vira um CARTAO grande, quase da
// tela, com a borda dos vizinhos da mesma fileira espiando dos dois lados; a
// esquerda/direita na ponta da linha de botoes anda pelos titulos da fileira,
// baixo estica o cartao ate a pagina cheia e Voltar devolve a fileira no
// titulo em cena. Referencia: o app de TV da Apple, em video do dono.
//
// O MODELO E ABERTURA, e foi o que o app tvOS do dono provou: a arte NUNCA
// escala. Ela e desenhada em "cover" no quadro da tela cheia e o cartao e
// uma janela arredondada sobre ela (GFX_JANELA); esticar o cartao so aumenta
// a janela. Trocar de titulo e TIRA DE FILME: cada titulo e a mesma janela
// deslocada de (largura + vao), cada um com a sua arte e os seus cantos, e o
// vao passa entre eles. A folha cinza por baixo e um clear de tela cheia (o
// caminho rapido de gfx_cor), e os cartoes sao quads opacos por cima: nada
// de camada de tela cheia misturada no estado de repouso.
//
// Fora da Dinamica, ou aberto de outro lugar que nao uma fileira de titulos,
// `carro` fica 0 e a pagina e a de sempre, byte a byte.
#define CAR_MAX        96
#define CAR_X         ANC(130.0f)   // margem lateral do cartao (medida no video: ~6,8%)
#define CAR_Y         ANC(26.0f)
#define CAR_BAIXO     ANC(26.0f)
#define CAR_VAO        34.0f   // entre um cartao e o vizinho
#define CAR_RAIO       40.0f   // canto do cartao, em pixels
#define CAR_RAIO_HOME  22.0f   // canto do cartaz da fileira, de onde ele abre
#define CAR_TEXTO_PAD  72.0f   // borda do cartao -> coluna do texto
#define CAR_TEXTO_SOBE 64.0f   // o bloco de texto sobe para dentro do cartao
#define CAR_TEXTO_BASE 72.0f   // hero [spec]: da ultima linha a base do cartao, a mesma margem da esquerda (dono, 23/12)
#define CAR_VEU         0.86f  // veu do canto de baixo a esquerda, sob o texto
// Tira de filme: ~0,78 s ate assentar (1-(1+wt)e^-wt chega a 99% em wt ~ 6,6).
#define CAR_MOLA        8.5f
#define CAR_MOLA_PAG    9.0f   // cartao -> pagina cheia e a volta
// A folha: cinza escuro frio, o da Apple TV atras do cartao.
#define CAR_FOLHA_R     0.122f   // CB-23
#define CAR_FOLHA_G     0.129f
#define CAR_FOLHA_B     0.153f
#define CAR_RELOGIO_D   72.0f    // pilula do relogio: da borda direita do cartao
#define CAR_RELOGIO_Y   36.0f    // e do topo dele
static int   carro;                 // 1 = esta abertura e o carrossel
static int   carN, carIdx[CAR_MAX];  // titulos da fileira (indices do catalogo; -1 = saiu dele)
// A IDENTIDADE de cada cartao. O indice so vale ate o catalogo ser republicado:
// sem ela a tira desenhava a arte de quem passou a ocupar a posicao, sob o texto
// do titulo aberto (TCL, 28/12: Vingadores sobre a arte de outro). Ver carRevalidar.
static char  carImdb[CAR_MAX][sizeof(((CatItem *)0)->imdb)];
static char  carTipo[CAR_MAX][sizeof(((CatItem *)0)->tipo)];
static unsigned carRev;             // cat_revisao da ultima conferencia
static int   carPos;                // titulo pedido pelo D-pad
static char  carPre[CAR_MAX];       // 1 = vizinho ja pre-buscado (ou nada a buscar) nesta abertura
static int   carAplicado;           // titulo cuja pagina esta montada (= idx)
static int   carBotaoFim;           // chegou pela direita: foco no ultimo botao
static int   carFocou;              // a home ja recebeu o titulo da volta
static int   carEsperaRect;         // quadros de home desenhada para ler o cartaz
static float carOff, carVel;        // posicao da tira, em titulos
static float cartao = 1.0f, cartaoVel;  // 1 = cartao, 0 = pagina cheia
// TELA CHEIA NO TOPO (dono, 01/10): a PRIMEIRA seta para baixo so estica o
// cartao ate a tela inteira — arte e texto vao para as margens, sem rolar;
// a SEGUNDA desce para a pagina (nivel 1). Voltar
// desfaz na ordem inversa: pagina -> tela cheia no topo -> cartao -> fileira.
// `carTxt` e a mola do texto: 1 na posicao do cartao, 0 na da pagina; ela so
// vai a 0 tambem quando o cartao se expande para tela cheia.
static int   carCheia;
static float carTxt = 1.0f, carTxtVel;
static GfxRect carOrigem;           // cartaz da fileira (abrir e fechar)
static float heroDx;                // deslocamento horizontal do bloco do heroi
// MODO CINEMA DO TRAILER (dono, 21/09/2026, com a foto do outro app: "quando
// comecar a tocar o trailer descer a arte do titulo e deixar assim"). Com o
// trailer tocando, o bloco de texto do heroi desce e apaga e so o logo fica,
// pequeno, no canto inferior esquerdo. Qualquer tecla traz o bloco de volta
// (o trailer continua); Voltar fecha o trailer sem sair da pagina.
// A conta (borda de subida, mola, medidas do logo) e de trailercinema.h, que a
// home divide (mesmo modo cinema no destaque).
static TrailerCinema trailerCinema;
static float cinemaVeu, cinemaTempo;
static int cinemaAlvo;
static void cinemaPasso(float dt) {
  int alvo=trailerCinema.oculta;
  if (alvo!=cinemaAlvo) { cinemaTempo=0; cinemaAlvo=alvo; }
  cinemaTempo+=dt;
  if (ajustes_animacoes_reduzidas()) { cinemaVeu=trailerCinema.v=(float)alvo; return; }
  if (alvo) {
    trailerCinema.v=fminf(1,trailerCinema.v+dt);
    if (cinemaTempo>.15f) cinemaVeu=fminf(1,cinemaVeu+fminf(dt,cinemaTempo-.15f));
  } else {
    cinemaVeu=fmaxf(0,cinemaVeu-dt/1.2f);
    if (cinemaTempo>.30f) trailerCinema.v=fmaxf(0,trailerCinema.v-fminf(dt,cinemaTempo-.30f)/1.2f);
  }
}
static void cinemaPintar(float a) {
  veuHero((GfxRect){0,0,NV_TELA_W,NV_TELA_H},VEU_DET,1-anim_suave(cinemaVeu),a);
}
// A FONTE do trailer `k` desta pagina, no formato que trailer_abrir espera:
// URL (Apple HLS nos dois alvos, MP4 do IMDb na LG) ou id do YouTube (Samsung,
// lista do TMDB). NULL quando ainda nao ha — ou quando nao vai haver, e ai
// loga uma vez por pagina. `*qual` recebe o TRF_* escolhido.
//
// A ORDEM e do ajuste "Fonte do trailer" (trailerfonte.h). Automatico: Apple,
// e so depois de a Apple RESPONDER a seguinte — senao o IMDb/YouTube ganharia
// sempre por chegar antes. Na Samsung o YouTube e reserva e nao primeiro: o
// embed cai em "Video player configuration error" (wgt de file://, sem
// Referer; #82/#86 na AU7000).
//
// SEM "COM SOM -> YOUTUBE". Ate 965bea2 a tela cheia da Samsung pulava a
// Apple (so video, trailerapple.c varianteMidia) atras do som do YouTube; o
// dono decidiu (22/09/2026) "trailer fica mudo": a tela cheia segue a mesma
// ordem do fundo, e trailer.c forca o mudo nesse alvo.
//
// `cheia` 1 = o botao Trailer (tela cheia, com som onde ha): no .tpk, em
// Automatico, o IMDb vem antes da Apple, porque la a Apple e so video
// (trailerfonte_escolher_cheia, #178). O fundo passa 0 e nao muda.
#ifdef NV_TPK
static char trailerCheiaLogada[32];
#endif
static int trailerSemFonteLogado = 0;
static const char *trailerFonte(int k, int *qual, int cheia, int *ytTipo, int *aguardando) {
  const CatItem *ci = cat_item(idx);
  TrailerCandidatos c;
  const char *u = NULL;
  int q = 0, aj = trailerfonte_ajuste(), tz = trailerfonte_tizen();
  TrailerDecisao d;
  memset(&c, 0, sizeof c);
  if (qual) *qual = 0;
  if (ytTipo) *ytTipo = TRYT_TIPO_DESCONHECIDO;
  if (aguardando) *aguardando = 0;
  if (ci && ci->imdb[0]) {
    c.apple = trailerapple_url(ci->imdb);
    c.appleIdiomaPreferido = trailerapple_idioma_preferido(ci->imdb);
    c.appleRespondeu = trailerapple_respondeu(ci->imdb);
    // IMDb tambem na Samsung quando a build tem por onde perguntar (#136):
    // MP4 direto no <video> do app, antes do iframe do YouTube.
    if (!tz || trailerfonte_imdb_tizen()) {
      c.imdb = trailerimdb_url(ci->imdb, NULL);
      c.imdbRespondeu = trailerimdb_respondeu(ci->imdb);
    } else c.imdbRespondeu = 1;
  } else c.appleRespondeu = c.imdbRespondeu = 1;   // sem id nao ha o que esperar
#ifdef __EMSCRIPTEN__
  if (k >= 0 && k < extras_n_trailers() && extras_trailer_yt(k)[0]) c.youtube = extras_trailer_yt(k);
  else if (extras_n_trailers() > 0 && extras_trailer_yt(0)[0]) { k = 0; c.youtube = extras_trailer_yt(0); }
  c.youtubeIdiomaPreferido = extras_trailer_idioma_preferido(k);
  c.youtubeRespondeu = !extras_carregando();
#else
  if (trailerfonte_yt_local() && !trailerYtFalhou) {
    int ytIdx = k;
    const char *ytId = NULL;
    if (ytIdx >= 0 && ytIdx < extras_n_trailers() && extras_trailer_yt(ytIdx)[0])
      ytId = extras_trailer_yt(ytIdx);
    else if (extras_n_trailers() > 0 && extras_trailer_yt(0)[0]) {
      ytIdx = 0;
      ytId = extras_trailer_yt(0);
    }
    c.youtubeIdiomaPreferido = extras_trailer_idioma_preferido(ytIdx >= 0 ? ytIdx : 0);
    if (ytId) {
      char lang[16] = "";
      extras_trailer_audio_iso(lang);
      traileryt_pedir(ytId, lang, ajustes_trailer_qualidade());
      c.youtube = traileryt_url(ytId, ytTipo);
      c.youtubeRespondeu = !extras_carregando() && traileryt_respondeu(ytId);
    } else {
      c.youtubeRespondeu = !extras_carregando();
    }
  } else {
    (void)k;
    c.youtubeRespondeu = 1;
  }
#endif
  d = cheia ? trailerfonte_escolher_cheia(aj, tz, trailerfonte_com_som(tz), &c, &u, &q)
            : trailerfonte_escolher(aj, tz, &c, &u, &q);
  if (aguardando) *aguardando = d == TRF_ESPERA;
  if (d == TRF_ABRE) {
    if (qual) *qual = q;
#ifdef NV_TPK
    // UMA linha por titulo: isto roda a cada quadro, e o log do testador da
    // Samsung (corte de 200 KB) saiu com 1693 copias e nada mais (05/10/2026).
    if (cheia && ci && strcmp(trailerCheiaLogada, ci->imdb)) {
      snprintf(trailerCheiaLogada, sizeof trailerCheiaLogada, "%s", ci->imdb);
      printf("[trailer] detalhe: tela cheia pela fonte %s (ajuste %d)\n", trailerfonte_nome(q), aj); fflush(stdout);
    }
#endif
    return u;
  }
  if (d == TRF_NENHUMA && !trailerSemFonteLogado) {
    trailerSemFonteLogado = 1;
    printf("[trailer] detalhe: sem trailer (ajuste %d, apple %s, imdb %s, youtube %s)\n", aj,
           c.apple ? "tem" : c.appleRespondeu ? "sem" : "?",
           tz && !trailerfonte_imdb_tizen() ? "n/a" : c.imdb ? "tem" : c.imdbRespondeu ? "sem" : "?",
           !tz && !trailerfonte_yt_local() ? "n/a" : c.youtube ? "tem" : c.youtubeRespondeu ? "sem" : "?");
    fflush(stdout);
  }
  return NULL;
}
// A URL que a fonte `qual` tem para o titulo agora, ou NULL. E o degrau
// seguinte do prazo do fundo (detail_atualizar): la a ordem ja foi decidida,
// so falta saber se aquela fonte tem o que tocar.
#ifdef __EMSCRIPTEN__
static const char *trailerUrlDaFonte(int qual) {
  const CatItem *ci = cat_item(idx);
  switch (qual) {
    case TRF_APPLE: return ci && ci->imdb[0] ? trailerapple_url(ci->imdb) : NULL;
    case TRF_IMDB:  return ci && ci->imdb[0] && trailerfonte_imdb_tizen() ? trailerimdb_url(ci->imdb, NULL) : NULL;
    case TRF_YOUTUBE:
      return extras_n_trailers() > 0 && extras_trailer_yt(0)[0] ? extras_trailer_yt(0) : NULL;
    default: return NULL;
  }
}
#endif
static int temporada = 0;            // temporada ESCOLHIDA (nao a focada)
// Repouso do foco sobre a fileira de temporadas, para trocar de temporada ao
// PARAR numa pilula em vez de a cada pilula por que se passa.
// Episodio para o qual a aba de temporada APONTA. A rolagem da fileira de
// episodios usa este indice enquanto o foco esta na fileira de temporadas —
// antes a troca de temporada arrastava o FOCO para o episodio, e com isso o
// D-pad saia da fileira de abas: nao dava para passar da segunda temporada.
static int epRevelaT = -1, epRevelaE = -1;
static int epOculto(const CatEp *ep) {
  const CatItem *ci = cat_item(idx);
  return ep && ci && ajustes_desfocar_nao_assistidos() &&
         !(ep->temporada == epRevelaT && ep->episodio == epRevelaE) &&
         // The episode being resumed was already seen in part (mock: T1:E3 shown).
         !(ci->progresso > 0 && ci->temporada == ep->temporada && ci->episodio == ep->episodio) &&
         vistoep_estado(ci->imdb, ep->temporada, ep->episodio) != 1;
}
static int    epAncora = 0;
static int    epEscolhido;
static int episodioPadrao(int *temp, int *epis, int *origem);
static void sincronizarEpisodioPadrao(void);
// Comentarios: 0 = da SERIE, 1 = do EPISODIO. E o seletor que a referencia poe
// sob "Avaliações do Trakt". Em filme nao existe e fica cravado em 0.
static int ehSerie(void);
static int comentEp = 0;
static unsigned char comRevelados[2][EX_COMENT_MAX];
static int comInteiro = -1;
static int comLeitor = -1, comLeitorEp;
static OkGesto comLeitorGesto;
static PessoaBioResumo bioElenco;
static int comOculto(int i) {
  int ep=ehSerie() && comentEp;
  return i>=0 && i<EX_COMENT_MAX && !comRevelados[ep][i] &&
    extras_comentario_spoiler(ep, i);
}
static void comAbrir(int i) {
  int ep=ehSerie() && comentEp;
  int n=ep ? extras_n_comentarios_ep() : extras_n_comentarios();
  if (i<0 || i>=n || i>=EX_COMENT_MAX) return;
  if (comOculto(i)) comRevelados[ep][i]=1;
  else comInteiro=i;
}
static void comAbrirLeitor(int ep, int i) {
  int n=ep ? extras_n_comentarios_ep() : extras_n_comentarios();
  if (i<0 || i>=n) return;
  char data[64];
  // C-01..C-05: no leitor a data e relativa ("3 days ago"), como nas pranchas.
  desc_data_relativa(extras_comentario_data(ep,i),data,sizeof data);
  sinopse_comentario(ep ? extras_comentario_ep_usuario(i) : extras_comentario_usuario(i),
    ep ? extras_comentario_ep_texto(i) : extras_comentario_texto(i),
    data,
    ep ? extras_comentario_ep_nota(i) : extras_comentario_nota(i),
    ep ? extras_comentario_ep_curtidas(i) : extras_comentario_curtidas(i),
    extras_comentario_respostas(ep,i),extras_comentario_spoiler(ep,i),i+1,n);
  comLeitor=sinopse_aberta() ? i : -1;
  comLeitorEp=ep;
}
// LEITOR DE FRASE (Fluxo 02, Lote 4 · x22br): a frase em tela cheia com a arte
// do titulo na lateral. A paginacao Esq/Dir reabre na vizinha (como a do
// comentario), com o rastreio paralelo fraseLeitor/fraseLeitorN.
static int fraseLeitor = -1;
static void fraseAbrirLeitor(int i) {
  int n = seriefrases_n();
  const CatItem *ci = cat_item(idx);
  // Paginando alem da primeira/ultima, fica na borda com o leitor ABERTO —
  // fechar aqui largava a pessoa na orbita sem aviso (diff C, paginacao).
  if (!ci || n <= 0) { fraseLeitor = -1; return; }
  if (i < 0 || i >= n) i = fraseLeitor >= 0 && fraseLeitor < n ? fraseLeitor : (i < 0 ? 0 : n - 1);
  const char *quem = seriefrases_quem(i);
  // O credito do retrato: o ator que faz o personagem, quando o elenco diz.
  char credito[256] = "";
  for (int a = 0; quem[0] && a < ci->nElenco; a++)
    if (!strcmp(quem, ci->elenco[a].papel)) {
      snprintf(credito, sizeof credito, "%s · %s", ci->elenco[a].nome, quem);
      break;
    }
  if (!credito[0] && quem[0]) snprintf(credito, sizeof credito, "%s", quem);
  sinopse_frase(quem, seriefrases_texto(i), ci->backdrop[0] ? ci->backdrop : ci->backdropCatalogo,
                credito, i + 1, n);
  sinopse_frase_logo(logoDe(idx));
  fraseLeitor = sinopse_frase_aberta() ? i : -1;
}
// O EPISODIO DOS COMENTARIOS: o ultimo que o foco pisou na fileira de
// episodios (temporada/numero), 0 enquanto o foco nao passou por la. O dono
// (20/09/2026): "nao ta seguindo o episodio selecionado" — episodioAlvo() so
// le o foco ENQUANTO ele esta na fileira; ao descer ate os cartoes o foco ja
// saiu de la e a conta caia no "retomar"/"proximo", que e outro episodio.
static int comEpT = 0, comEpE = 0;
// Escolhendo o episodio dos comentarios (segurar OK na pilula "Episódio"): o
// foco foi para as fileiras de temporada/episodio e o OK volta para a pilula
// em vez de reproduzir.
static int comPicando = 0;
// Dica de primeira vez da pilula, por perfil (avisodisp.h).
#define COM_DICA_CHAVE "dica:comentarios-episodio"
static int comDicaPend;   // enfileirada, ainda nao vista na ilha
static int abaInfo = 0;              // aba de informacao escolhida

// AS DUAS SECOES QUE SO CARREGAM QUANDO ALGUEM ENTRA NELAS.
//
// serieaud custa 1 pedido do /stats da serie MAIS 1 por episodio (teto 24);
// seriefrases custa 2 (um SPARQL no Wikidata, um parse do Wikiquote). Nenhum
// dos dois pode sair na abertura da pagina: a maioria das visitas a um titulo
// nunca rola ate aqui, e quem so quer apertar "Reproduzir" pagaria 25 viagens
// por nada. A disciplina e a que a secao de comentarios ja tem para os
// comentarios de EPISODIO (extras.h): o conteudo que custa so e pedido — e so e
// DESENHADO — quando a pessoa escolhe ver.
//
// "Escolher ver" aqui e o FOCO ENTRAR na secao, e nao ela aparecer na tela.
// A diferenca importa porque nesta pagina nao ha rolagem livre: a rolagem
// persegue a secao focada, entao a secao de baixo fica meia visivel o tempo
// todo em que o foco esta na de cima. Disparar por visibilidade faria os 25
// pedidos so por alguem estar olhando as abas.
//
// Enquanto nao entrou, a secao mostra a CHAMADA (titulo + procedencia + o
// custo) e nada mais. Nao e enfeite: os dois modulos desenham "sem dados" com
// lista vazia e sem fio no ar, e essa frase seria MENTIRA antes do primeiro
// pedido — o app estaria dizendo que o titulo nao tem frases sem nunca ter
// perguntado.
static int audAberta;         // a temporada aberta abaixo ja foi pedida
static int audTempAberta = -1;// NUMERO da temporada que audAberta descreve
// Ultimo NUMERO de temporada que a pagina mostrou. Serve a duas coisas de uma
// vez: fechar a audiencia quando a escolha muda e manter a grade de pastilhas
// da aba "Avaliações" na MESMA temporada dos graficos.
static int audTempVista = -1;
static int frasesAberta;
// Altura MEDIDA no ultimo desenho das frases: o modulo so diz quanto ocupou
// DEPOIS de desenhar. Um quadro de atraso, so na troca chamada -> pronto, e a
// secao e a ultima do documento (mexe so no docFim). Os graficos da serie nao
// precisam disto: o bloco "Numeros da temporada" tem altura fixa.
static float frasesAlt = 520.0f;
// 1 quando a fileira `r` e uma das tres bandas de audiencia (so SEC_AUD_ARCO,
// o bloco "Numeros da temporada", tem colunas hoje).
#define EH_AUD(r) ((r) >= SEC_AUD_ARCO && (r) <= SEC_AUD_DIGITAL)

// As quatro secoes do web, com o topo do GRUPO em coordenada de documento — e
// nao uma pilha de alturas somadas, que era o modelo do app da Apple TV. As
// posicoes sao fixas porque no web tambem sao: o documento tem tamanho
// conhecido e a rolagem so muda o quanto dele se enxerga.
// A AUDIENCIA SAO TRES FILEIRAS E NAO UMA, e isto veio da captura, nao do
// desenho: os tres graficos empilhados medem ~1290 px e a tela tem 1080. A
// rolagem desta pagina persegue o TOPO da fileira focada (33% da altura util) e
// mais nada — dentro de uma fileira o D-pad so anda na horizontal. Com os tres
// numa fileira so, o radar e a impressao digital ficavam ABAIXO DA DOBRA sem
// nenhum jeito de chegar neles: uma secao alcancavel cuja maior parte era
// inalcancavel. Tres fileiras dao ao D-pad o passo que faltava, e cada descida
// traz a proxima para os mesmos 33%. E tambem a gramatica do resto da pagina:
// uma fileira focavel por banda.
//
// SEC_AUDIENCIA e SEC_FRASES entraram DEPOIS e a posicao delas no enum nao e
// arbitraria: a ordem do enum E a ordem do D-pad e a ordem de empilhamento do
// filme (recalcularLayout percorre 0..N_SECOES). Audiencia fica logo abaixo do
// slot das abas porque e a continuacao do que a aba "Avaliações" comeca —
// numeros desta temporada.
//
// FRASES SUBIU ACIMA DE "Detalhes do Filme" em 16/09, pedido do dono olhando a
// tela rodando: "quotes pode ser pra cima do movie details". Ela tinha sido
// posta por ULTIMO com o argumento de ser a unica secao que vale nos dois tipos
// e a unica cuja fonte nao e nem Trakt nem TMDB — procedencia, que e um
// criterio de arquiteto e nao de quem esta assistindo. Pela leitura o argumento
// se inverte: frase celebre e sobre o FILME, e "Detalhes do Filme" e a ficha
// tecnica, o rodape natural de qualquer pagina de titulo. Ficha tecnica nao
// merece vir antes de fala memoravel.
//
// A ordem da SERIE nao muda com isto: aquele caminho empilha secao por secao
// com topoSec explicito em recalcularLayout, e SEC_DETALHES nem existe la.
typedef enum { SEC_TEMPORADAS, SEC_EPISODIOS, SEC_ABAS_INFO, SEC_ELENCO, SEC_RELACIONADOS,
               SEC_AUD_ARCO, SEC_AUD_RADAR, SEC_AUD_DIGITAL,
               // NOTAS: heatmap das fontes + resumo (e, em serie, a grade de
               // episodios). Vem logo depois da audiencia por ser o fecho do
               // que a aba "Avaliacoes" comeca; em filme, onde nao ha abas,
               // e o UNICO lugar em que as notas aparecem alem da linha do
               // titulo.
               SEC_NOTAS, SEC_NOTAS_EP,
               SEC_TRAILERS,
               // COLECAO do filme (#194): logo abaixo das recomendacoes, as
               // duas respondem "o que ver depois deste".
               SEC_COLECAO, SEC_COMENTARIOS,
               SEC_ESTUDIOS, SEC_FRASES, SEC_DETALHES,
               // SEU PROGRESSO (grafico de temporadas, temporadas_grafico.h):
               // so na serie, entre os episodios e as Notas.
               SEC_PROGTEMP,
               // MUSICAS: trilha sonora original (musica.h), so com dado.
               SEC_MUSICAS } TipoSecao;
// A ORDEM DO FILME no Glass UI (mockup "Detalhe", 03/10): Trailers e extras,
// Elenco, Notas, O que estao dizendo, Mais como este, Colecao, Frases, Ficha
// tecnica e Producao. Ela NAO e a ordem do enum, porque o enum tambem e a
// ordem do D-pad da SERIE (que empilha diferente); no filme o empilhamento
// (recalcularLayout) e o D-pad (moverFileira) seguem esta tabela.
//
// NOTAS (dono, 03/10): no FILME e a PRIMEIRA secao abaixo do hero; na SERIE vem
// logo abaixo dos episodios, antes das abas/elenco e dos graficos da serie. A
// serie tem a propria tabela porque o enum (que a serie usava como ordem do
// D-pad) mantem as Notas depois da audiencia.
static const int ORDEM_FILME[] = {
  SEC_NOTAS, SEC_TRAILERS, SEC_ELENCO, SEC_ABAS_INFO, SEC_COLECAO, SEC_RELACIONADOS, SEC_MUSICAS, SEC_COMENTARIOS,
  SEC_FRASES, SEC_DETALHES, SEC_ESTUDIOS, SEC_TEMPORADAS, SEC_EPISODIOS,
  SEC_AUD_ARCO, SEC_AUD_RADAR, SEC_AUD_DIGITAL, SEC_NOTAS_EP, SEC_PROGTEMP };
// NUMEROS DA TEMPORADA (Glass UI 1.8, mockup "Notas e graficos"): os tres
// graficos da serie viraram UM bloco logo depois das Notas. Ele usa a fileira
// SEC_AUD_ARCO (SEC_NUMEROS); RADAR, DIGITAL e NOTAS_EP ficaram sem colunas.
static const int ORDEM_SERIE[] = {
  SEC_TEMPORADAS, SEC_EPISODIOS, SEC_PROGTEMP, SEC_NOTAS, SEC_AUD_ARCO, SEC_ABAS_INFO, SEC_ELENCO,
  SEC_COLECAO, SEC_TRAILERS, SEC_RELACIONADOS, SEC_AUD_RADAR, SEC_AUD_DIGITAL, SEC_NOTAS_EP,
  SEC_MUSICAS, SEC_COMENTARIOS, SEC_FRASES, SEC_DETALHES, SEC_ESTUDIOS };
#define N_ORDEM ((int)(sizeof ORDEM_FILME / sizeof ORDEM_FILME[0]))
#define SEC_NUMEROS SEC_AUD_ARCO
static int ehSerie(void);
static const int *ordemSecoes(void) { return ehSerie() ? ORDEM_SERIE : ORDEM_FILME; }

// Definida adiante, junto do resto das consultas ao catalogo; declarada aqui
// porque recalcularLayout, cabecalhoDe e nAvaliaveis, todas acima dela,
// precisam separar serie de filme.
static int ehSerie(void);
static int nAbasInfo(void);
static float estAltura(void);
static float yItem(int r, int c);
static int epModerno(void);
static int epApple(void);
static float epTempH(void);
static float epCardH(void);
static float epExtraAltura(void);
static float epAppleExtra(void);
static float notasBloco(void);
static float notasTopoSerie(void);
static float progTopoSerie(void);
static float numerosTopoSerie(void);
static float alturaSecao(int r);
static int notaFonte(int c);
static int nNotasTiles(void);
static float epTempY(void);
static float epRowY(void);
static float serieGrupo(int r);
static const NotasSecao *notasDados(void);
static float alturaCabComentarios(void);
static int temporadaEm(int c);
static int epAbsoluto(int c);
static int epVisiveis(void);
static int topoFonteDisponivel(void);
static int nTemporadasReais(void) {
  const CatItem *ci=cat_item(idx);
  return ehSerie() && ci ? ci->nTemporadas : 0;
}
static int epNaoExibido(const CatEp *ep);
static int temLembreteTemporada(void);
// Temporadas da ficha sem os Especiais (temporada 0). So com Especiais, conta a
// que ha.
static int temporadasSemEspeciais(void) {
  int t, n = 0, total = ehSerie() ? extras_n_temporadas() : 0;
  for (t = 0; t < total; t++) if (extras_temporada_numero(t) != 0) n++;
  return n ? n : total;
}
// Quantas ABAS de temporada a serie tem (sem o botao de aleatorio).
static int nTemps(void) {
  const CatItem *ci = cat_item(idx);
  if (!ehSerie() || !ci || ci->nTemporadas <= 0) return 0;
  return ci->nTemporadas < N_ITENS - 1 ? ci->nTemporadas : N_ITENS - 1;
}
// O botao de episodio aleatorio e a PRIMEIRA coluna da fileira, antes da
// Temporada 1 (dono, #205): no fim de uma serie de muitas temporadas ele caia
// fora da tela. Daqui para baixo a coluna 0 e dele e as abas comecam na 1.
static int ehShuffle(int c) { int n = nTemps(); return n > 0 && c == 0; }
// Coluna da fileira que carrega a temporada na posicao `pos`, e a volta.
static int colTemp(int pos) { return pos + 1; }
static int posTemp(int c)   { return c - 1; }
static int temporadaLembrete(int c) { return c==colTemp(nTemporadasReais()) && temLembreteTemporada(); }
static float baseDaAbaAtiva(void);
// A TEMPORADA ESCOLHIDA NA PAGINA, traduzida para o indice de extras.h.
//
// Sao duas contagens diferentes e misturar as duas e o mesmo defeito que o
// tests/detail_eps.sh guarda para a fileira de episodios: `temporada` e a
// posicao da PILULA (0,1,2...) e extras guarda as temporadas na ordem que o
// Trakt devolveu, sem os "Especiais" (extras.c filtra `number > 0`). Numa serie
// com especiais os dois indices divergem em um, e o grafico sairia com a cara
// certa e os episodios de outra temporada.
//
// Devolve -1 quando a temporada escolhida nao esta na lista do Trakt — e ai a
// secao de audiencia nao existe, porque nao ha episodio nenhum para plotar.
static int audTemp(void) {
  int alvo, t, n = extras_n_temporadas();
  if (!ehSerie() || n <= 0) return -1;
  // A TEMPORADA DOS GRAFICOS E A DA ABA "AVALIACOES" (dono, 20/09/2026: "ao
  // mexer no rating logo acima do grafico ele tem que mudar junto"). A aba
  // segue a pagina quando a pagina troca (conciliacao mais abaixo) e pode
  // andar sozinha com esquerda/direita; os graficos seguem a aba, que e o
  // que esta logo acima deles.
  if (ratSinc && ratTemp >= 0 && ratTemp < n) return ratTemp;
  alvo = temporadaEm(temporada);
  for (t = 0; t < n; t++) if (extras_temporada_numero(t) == alvo) return t;
  return -1;
}
// Abre (ou troca) a audiencia para a temporada de audTemp(). As notas ja
// estao em memoria; serieaud_abrir na mesma temporada e barato.
static void abrirAudiencia(void) {
  int t = audTemp();
  const CatItem *ci = cat_item(idx);
  if (ci && ci->imdb[0] && t >= 0) {
    int numeros[EX_EP_MAX], notas[EX_EP_MAX];
    int i, n = extras_n_eps(t);
    if (n <= 0 && heroSpecAtivo()) return;
    if (n > EX_EP_MAX) n = EX_EP_MAX;
    for (i = 0; i < n; i++) {
      numeros[i] = extras_ep_numero(t, i);
      notas[i]   = extras_ep_nota(t, i);
    }
    serieaud_abrir(ci->imdb, extras_temporada_numero(t), numeros, notas, n);
    audAberta = 1;
    audTempAberta = extras_temporada_numero(t);
  }
}
// A fileira de comentarios e definida junto do desenho dela, la embaixo, mas a
// contagem de colunas e a largura de item — que ficam aqui em cima — precisam
// perguntar quantas pilulas e quantos cartoes ela tem.
#define COM_PILL_GAP  16.0f
static const char *COM_ROT[2];
static const char *rotuloPilulaCom(int k);
static int   nPilulasCom(void);
static int   nCartoesCom(void);
static float larguraPilulaCom(const char *rot);
static int  secaoN(int r);
static float alturaSecao(int r);

// LAYOUT DO DOCUMENTO, recalculado a cada quadro.
//
// Duas leis diferentes, e de proposito:
//
// SERIE — coordenadas ABSOLUTAS medidas no aparelho (NV_DETP_G_*). Nao viram
// fluxo. O comentario em detail.h:70 registra o que aconteceu quando alguem
// tentou deduzi-las por soma de alturas: a rolagem batia no teto cedo demais e
// a fileira de elenco parava meio ecra fora do lugar.
//
// FILME — EMPILHADO. As secoes de filme (Elenco, Trailers, Detalhes) tem altura
// que depende do conteudo, e nao ha medida de aparelho para copiar. Aqui o topo
// de cada uma e a soma do que veio antes, que e como o web se comporta de fato:
// o bloco que nao existe nao ocupa altura.
//
// `topoSec` e o topo do GRUPO (a linha do cabecalho). O conteudo comeca em
// `conteudoSec`, e e ELE o alvo da rolagem — o web mira o topo do TRILHO, nao
// o do grupo (focusInList, metaDetailsScreen.js:7936).
static float topoSec[N_SECOES], conteudoSec[N_SECOES], alvoSec[N_SECOES];
// Filme: deslocamento horizontal e largura de cada secao (os pares do mockup
// dividem a linha; o resto ocupa a faixa inteira de 1728).
static float dxSec[N_SECOES], wSec[N_SECOES];
static float docFim = NV_DETP_FIM;

// Cabecalho de secao: so o filme tem. Na serie o rotulo "Temporadas" e desenhado
// pelo caminho antigo, e "Elenco" ficaria repetindo a aba "Criador e elenco"
// logo acima (ver detail.c:1611).
// A DIREITA do cabecalho, a linha de contexto do mockup v2 ("OK abre no
// player, com som", "Trakt · ordenado por curtidas"): cinza 21px, alinhada
// na margem direita. NULL = sem linha (Notas ja tem a classificacao ali).
static const char *dicaSecao(int r) {
  switch (r) {
    case SEC_TRAILERS:     return layout_desktop_ativo() ? NULL : "OK abre no player, com som";
    case SEC_COMENTARIOS:  return "Trakt · ordenado por curtidas";
    case SEC_PROGTEMP:     return NULL;
    case SEC_COLECAO:      return ehSerie() ? NULL : "ordem de lançamento";
    default:               return NULL;
  }
}

static const char *cabecalhoDe(int r) {
  // TRAILERS E A EXCECAO na serie (#123): a fileira entrou empilhada abaixo
  // das bandas de audiencia e nao ha aba acima dela que diga o que ela e.
  // ESTUDIOS TAMBEM (serie): o titulo era uma linha cinza pequena desenhada
  // DENTRO da secao, e ao lado do "Trailers" e do "Estúdios" do filme parecia
  // de outra pagina. Agora e o mesmo TXT_HEADLINE, com o mesmo vao.
  if (r == SEC_NOTAS) return "Notas";
  if (r == SEC_PROGTEMP) return "Seu progresso";
  if (r == SEC_NOTAS_EP) return "Notas por episódio";
  if (r == SEC_RELACIONADOS) return "Mais como este";
  if (r == SEC_MUSICAS) return "Músicas";
  if (r == SEC_ELENCO) return "Elenco";
  if (r == SEC_ESTUDIOS) return "Estúdios e produção";
  if (ehSerie()) {
    if (r == SEC_TRAILERS) return "Trailers e extras";
    if (r == SEC_ESTUDIOS) return "Redes e estúdios";
    if (r == SEC_COLECAO) {
      static char cab[160];
      const char *nome = extras_colecao_nome();
      if (nome && nome[0]) snprintf(cab, sizeof cab, i18n("Universo %s"), nome);
      else snprintf(cab, sizeof cab, "%s", i18n("Universo"));
      return cab; }
    return NULL;
  }
  switch (r) {
    case SEC_ELENCO:   return "Elenco";
    case SEC_TRAILERS:     return "Trailers e extras";
    case SEC_RELACIONADOS: return "Recomendações";
    case SEC_COLECAO: {
      // "Do mesmo autor" only when the row really is the book author's
      // adaptations (extras.c); a franchise is named as itself.
      static char cab[160];
      const char *nome = extras_colecao_nome();
      if (extras_colecao_do_autor()) snprintf(cab, sizeof cab, i18n("Do mesmo autor · %s"), nome);
      else snprintf(cab, sizeof cab, "%s", nome[0] ? nome : i18n("Coleção"));
      return cab; }
    // Sem cabecalho de secao: a propria secao ja abre com "trakt Comentários" e
    // o subtitulo "Avaliações do Trakt". Com os dois saiam DOIS titulos
    // empilhados dizendo a mesma coisa.
    case SEC_COMENTARIOS:  return NULL;
    case SEC_ESTUDIOS:     return "Estúdios";
    case SEC_DETALHES:     return "Detalhes do Filme";
    // As duas abaixo trazem o proprio titulo DENTRO do painel (os modulos
    // desenham "Arco de qualidade"/"Frases" com a linha de procedencia logo
    // abaixo, que e a parte que nao pode ser separada do titulo). Um cabecalho
    // externo seria o mesmo nome duas vezes, como ja acontecia com os
    // comentarios.
    case SEC_AUD_ARCO:
    case SEC_AUD_RADAR:
    case SEC_AUD_DIGITAL:
    case SEC_FRASES:       return NULL;
    default:           return NULL;
  }
}

// A ABA DE TEMPORADA VOLTOU A SER UM FILTRO. Issue #35.
//
// A lista era UNICA (todas as temporadas emendadas, ordenadas) e a aba so
// levava o foco ao primeiro episodio daquela temporada. A razao daquilo era a
// demora: trocar de aba pedia a temporada a rede. Essa razao NAO EXISTE MAIS —
// desc_episodios ignora o numero da temporada e traz a serie inteira num
// pedido so ("A lista agora e UNICA e cobre todas as temporadas, entao ter
// qualquer episodio deste titulo ja basta"). Com tudo em memoria, filtrar a
// fileira e trabalho de VISTA: nao ha rede, nao ha remontagem, nao ha demora
// para trazer de volta.
//
// O que o relator descreve e o efeito colateral que sobrou: numa serie de tres
// temporadas a fileira mostrava doze cards seguidos e passar de T1E4 para a
// direita caia em T2E1 sem que a aba dissesse nada. A aba virava enfeite.
//
// O INDICE DA TEMPORADA EM EXIBICAO, refeito so quando algo muda.
//
// Contar e mapear a temporada varria o catalogo inteiro, com a trava dos
// episodios a cada um, e isso era chamado varias vezes por QUADRO: numa
// temporada de 1200 episodios davam ~48 mil leituras por quadro. A chave abaixo
// e tudo o que muda a resposta (cat_versao_episodios sobe a cada escrita).
static struct {
  int valido, idx, alvo, comTemps, n, q;
  unsigned versao, revisao;
  int temNota;                // algum episodio da SERIE tem nota
  int notaTmdb, notaImdb;     // algum da TEMPORADA tem nota dessa fonte
  int mapa[CAT_EP_MAX];       // coluna -> indice absoluto
} epLista;
static void epListaAtualizar(void) {
  const CatItem *ci = cat_item(idx);
  int comTemps = ci && ci->nTemporadas > 0;
  int alvo = temporadaEm(temporada), n = cat_n_episodios(idx), i;
  unsigned versao = cat_versao_episodios(), revisao = cat_revisao();
  if (epLista.valido && epLista.idx == idx && epLista.alvo == alvo &&
      epLista.comTemps == comTemps && epLista.n == n &&
      epLista.versao == versao && epLista.revisao == revisao) return;
  epLista.valido = 1; epLista.idx = idx; epLista.alvo = alvo;
  epLista.comTemps = comTemps; epLista.n = n;
  epLista.versao = versao; epLista.revisao = revisao;
  epLista.q = epLista.temNota = epLista.notaTmdb = epLista.notaImdb = 0;
  for (i = 0; i < n && i < CAT_EP_MAX; i++) {
    const CatEp *e = cat_episodio(idx, i);
    if (!e) continue;
    if (e->nota > 0) epLista.temNota = 1;
    if (e->temporada == alvo) {
      if (e->nota) epLista.notaTmdb = 1;
      if (e->notaImdb) epLista.notaImdb = 1;
    }
    // Sem lista de temporadas nao ha filtro possivel: a fileira e a lista crua.
    if (!comTemps || e->temporada == alvo) epLista.mapa[epLista.q++] = i;
  }
}

static int notasCatDisponiveis(void) {
  epListaAtualizar();
  return epLista.temNota;
}

// COLUNA E RELATIVA, cat_episodio() e ABSOLUTO. Todo mundo que le a fileira
// passa por epAbsoluto(); quem conta, por epVisiveis().
static int epAbsoluto(int c) {
  if (c < 0) return -1;
  epListaAtualizar();
  return c < epLista.q ? epLista.mapa[c] : -1;
}

// Sem retomada, especiais nao mudam o primeiro episodio regular oferecido.
// Uma serie apenas de especiais conserva o seu primeiro episodio real.
static const CatEp *primeiroEpRegular(void) {
  int n = cat_n_episodios(idx);
  const CatEp *primeiro = cat_episodio(idx, 0);
  for (int i = 0; i < n; i++) {
    const CatEp *ep = cat_episodio(idx, i);
    if (ep && ep->temporada > 0) return ep;
  }
  return primeiro;
}


static int epVisiveis(void) {
  epListaAtualizar();
  return epLista.q;
}

// Trocar de aba agora REINICIA a fileira, porque ela passou a mostrar outra
// coisa. A ancora deixa de ser uma posicao no meio da lista emendada e passa a
// ser sempre o comeco.
static void irParaTemporada(int c, int moverFoco) {
  (void)c;
  epAncora = 0;
  foco.colunaLembrada[SEC_EPISODIOS] = 0;
  if (moverFoco && epVisiveis() > 0) { foco.fileira = SEC_EPISODIOS; foco.coluna = 0; }
  // ORBITA V2 (Fluxo 02, E-05): trocar de temporada pela pilula nao vai para
  // o E1 de qualquer jeito — vai para o proximo a ver; se a temporada inteira
  // ja foi vista, ai sim o foco cai no primeiro episodio.
  if (moverFoco && heroSpecAtivo() && epVisiveis() > 0) {
    const CatItem *ci = cat_item(idx);
    int q = epVisiveis(), alvo = 0, k;
    for (k = 0; k < q; k++) {
      const CatEp *e = cat_episodio(idx, epAbsoluto(k));
      if (e && ci && vistoep_estado(ci->imdb, e->temporada, e->episodio) != 1) { alvo = k; break; }
    }
    foco.fileira = SEC_EPISODIOS; foco.coluna = alvo;
    epAncora = alvo; foco.colunaLembrada[SEC_EPISODIOS] = alvo;
  }
  // A ABA PEDE A TEMPORADA (#787): ausente ou truncada pelo teto da lista,
  // desc_episodios a completa do /meta guardado; inteira, ele sai na hora.
  if (ehSerie()) desc_episodios(idx, temporadaEm(temporada));
}

// OK NUMA COLUNA DO GRAFICO "Seu progresso": a pagina passa para aquela
// temporada e o foco sobe para a fileira de episodios, no primeiro episodio
// que voce ainda nao viu (o primeiro de todos se ja viu a temporada inteira).
static void progAbrirTemporada(int col) {
  const TgDados *d = tgraf_dados(idx);
  const CatItem *ci = cat_item(idx);
  int k, c, q;
  if (!ci || col < 0 || col >= d->n) return;
  for (k = 0; k < ci->nTemporadas; k++) if (ci->temporadas[k] == d->t[col].numero) break;
  if (k >= ci->nTemporadas) return;
  temporada = k;
  foco.colunaLembrada[SEC_TEMPORADAS] = colTemp(k);
  irParaTemporada(k, 0);
  q = epVisiveis();
  if (q < 1) return;
  for (c = 0; c < q; c++) {
    const CatEp *e = cat_episodio(idx, epAbsoluto(c));
    if (e && vistoep_estado(ci->imdb, e->temporada, e->episodio) != 1) break;
  }
  if (c >= q) c = 0;
  foco.nColunas[SEC_EPISODIOS] = q;
  foco.colunaLembrada[SEC_PROGTEMP] = col;
  foco.fileira = SEC_EPISODIOS; foco.coluna = c;
  epAncora = c; foco.colunaLembrada[SEC_EPISODIOS] = c;
  { const CatEp *ep = cat_episodio(idx, epAbsoluto(c));
    comEpT = ep ? ep->temporada : 0; comEpE = ep ? ep->episodio : 0; }
}

// EPISODIO ALEATORIO: sorteia entre os ja exibidos de qualquer temporada
// (especiais so se forem a unica), leva a pagina e o foco ate ele e pede a
// reproducao pelo MESMO caminho do OK num card — fonte, retomada e scrobble
// saem de app.c sem nada de novo. Devolve 1 se havia episodio para sortear.
static int sortearEpisodio(int *t, int *e) {
  int n = cat_n_episodios(idx), i, q = 0, alvo, soEsp = 1;
  for (i = 0; i < n; i++) {
    const CatEp *ep = cat_episodio(idx, i);
    if (ep && ep->temporada > 0 && !epNaoExibido(ep)) { soEsp = 0; break; }
  }
  for (i = 0; i < n; i++) {
    const CatEp *ep = cat_episodio(idx, i);
    if (ep && ep->episodio > 0 && !epNaoExibido(ep) && (soEsp || ep->temporada > 0)) q++;
  }
  if (q <= 0) return 0;
  alvo = rand() % q;
  for (i = 0; i < n; i++) {
    const CatEp *ep = cat_episodio(idx, i);
    if (ep && ep->episodio > 0 && !epNaoExibido(ep) && (soEsp || ep->temporada > 0) && alvo-- == 0) {
      *t = ep->temporada; *e = ep->episodio; return 1;
    }
  }
  return 0;
}
static void tocarAleatorio(void) {
  const CatItem *ci = cat_item(idx);
  int t, e, k, c, q;
  if (!ci || !sortearEpisodio(&t, &e)) return;
  for (k = 0; k < ci->nTemporadas; k++) if (ci->temporadas[k] == t) break;
  if (k >= ci->nTemporadas) return;
  temporada = k;
  foco.colunaLembrada[SEC_TEMPORADAS] = colTemp(k);
  irParaTemporada(k, 0);
  q = epVisiveis();
  for (c = 0; c < q; c++) {
    const CatEp *ep = cat_episodio(idx, epAbsoluto(c));
    if (ep && ep->temporada == t && ep->episodio == e) break;
  }
  if (c >= q) return;
  foco.nColunas[SEC_EPISODIOS] = q;
  foco.fileira = SEC_EPISODIOS; foco.coluna = c;
  epAncora = c; foco.colunaLembrada[SEC_EPISODIOS] = c;
  comEpT = t; comEpE = e;
  pedReproduzir = 1; pedReproduzirExterno = 0;
}

// Troca de temporada pela PONTA da fileira de episodios (dir=+1 direita,
// -1 esquerda). Devolve 1 se trocou. So age quando o foco ja esta na ultima
// (dir>0) ou primeira (dir<0) coluna e existe temporada do outro lado.
static int detail_ep_borda(int dir) {
  const CatItem *ci = cat_item(idx);
  int nt = ci && ci->nTemporadas > 0 ? ci->nTemporadas : 1, nova = temporada + dir, q, col;
  if (nova < 0 || nova >= nt) return 0;
  if (dir > 0 ? foco.coluna < foco.nColunas[SEC_EPISODIOS] - 1 : foco.coluna > 0) return 0;
  temporada = nova;
  irParaTemporada(temporada, 0);
  q = epVisiveis();
  col = dir > 0 || q < 1 ? 0 : q - 1;
  foco.nColunas[SEC_EPISODIOS] = q;
  foco.fileira = SEC_EPISODIOS; foco.coluna = col;
  epAncora = col; foco.colunaLembrada[SEC_EPISODIOS] = col;
  foco.colunaLembrada[SEC_TEMPORADAS] = colTemp(temporada);
  { const CatEp *ep = cat_episodio(idx, epAbsoluto(col));
    comEpT = ep ? ep->temporada : 0; comEpE = ep ? ep->episodio : 0; }
  return 1;
}

// Filme sem elenco ainda, com o meta em voo. E o unico caso em que uma secao
// vazia ocupa altura (ver recalcularLayout) e recebe esqueleto.
static int elencoCarregando(void) {
  const CatItem *ci = cat_item(idx);
  return !ehSerie() && ci && ci->nElenco == 0 && desc_episodios_carregando(idx);
}

// Mesma ideia para as RECOMENDACOES do filme: a secao existe e esta vazia
// porque o Trakt ainda nao respondeu, nao porque nao ha o que mostrar. Sem
// isto a pagina reservava altura zero e o bloco inteiro nascia do nada quando
// a resposta chegava, empurrando o que estava embaixo sob o controle remoto.
static void desenhaEsqueletoRelacionados(float y, float a);

static int relacionadosCarregando(void) {
  return !ehSerie() && extras_n_relacionados() == 0 && extras_carregando();
}

// O PAR DA LINHA (filme, Glass UI): quem divide a linha com quem.
static int parEsq(int r) { (void)r; return -1; }
static int parDir(int r) { (void)r; return -1; }
static const int ABAS_ROLAGEM[] = {
  SEC_EPISODIOS, SEC_NOTAS, SEC_ELENCO, SEC_TRAILERS, SEC_COMENTARIOS, SEC_FRASES, SEC_MUSICAS
};
#define N_ABAS_ROLAGEM ((int)(sizeof ABAS_ROLAGEM / sizeof ABAS_ROLAGEM[0]))
#define DET_ROLAGEM_INICIO (325.0f / (1.0f - .65f))

static int rolagemSecaoDaAba(int coluna) {
  int i = coluna + !ehSerie();
  return ABAS_ROLAGEM[i < 0 ? 0 : i >= N_ABAS_ROLAGEM ? N_ABAS_ROLAGEM-1 : i];
}

static int rolagemTemOrbit(int r) {
  return r == SEC_EPISODIOS || r == SEC_NOTAS || r == SEC_ELENCO || r == SEC_TRAILERS ||
         r == SEC_MUSICAS || r == SEC_COMENTARIOS || r == SEC_FRASES;
}

static int secaoPresente(int r) {
  if (heroSpecAtivo()) return r != SEC_NUMEROS && secaoN(r) > 0; // Números vive em Ratings; o vazio usa About.
  return secaoN(r) > 0 || (r == SEC_ELENCO && elencoCarregando()) ||
         (r == SEC_RELACIONADOS && relacionadosCarregando());
}
// O VAO ANTES DE CADA SECAO, medido no quadro "Detalhe" do mockup (as
// posicoes absolutas dos blocos .dt): 87 antes do elenco, 60 antes das notas,
// 44 antes dos comentarios, 83 antes de "Mais como este", 52 antes da linha
// Colecao | Frases e 73 antes da Ficha | Producao.
// Alvo da rolagem de uma secao ALTA (Notas com muitas fontes, Numeros da
// temporada): o topo sobe o bastante para o bloco inteiro caber na tela,
// nunca acima de 10% nem abaixo dos 33% de sempre.
static float alvoQueCabe(float h) {
  float a = (NV_TELA_H - h - 40.0f) / NV_TELA_H;
  if (a > 178.0f/NV_TELA_H) a = 178.0f/NV_TELA_H;
  if (a < 0.10f) a = 0.10f;
  return a;
}
static float vaoAntes(int r) {
  switch (r) {
    case SEC_ELENCO:       return 87.0f;
    case SEC_NOTAS:        return 60.0f;
    case SEC_COMENTARIOS:  return 44.0f;
    case SEC_RELACIONADOS: return 83.0f;
    case SEC_COLECAO: case SEC_FRASES:    return 52.0f;
    case SEC_DETALHES: case SEC_ESTUDIOS: return 73.0f;
    default:               return NV_DETF_SEC_GAP;
  }
}

static float epDyFone;
static void recalcularLayout(void) {
  static int ready, lastSeries, counts[N_SECOES];
  static float heights[N_SECOES], lastScale, lastWidth, lastHeight;
  float scale=gfx_escala_tela_txt();
  static int lastFone, lastRolagem;
  int fone=detalheRetratoFone() && !heroServidor();
  int rolagem = heroSpecAtivo();
  int changed=!ready || lastSeries!=ehSerie() || lastScale!=scale || lastFone!=fone || lastWidth!=NV_TELA_W || lastHeight!=NV_TELA_H || lastRolagem!=rolagem;
  for (int r=0;r<N_SECOES;r++) {
    int n=secaoN(r); float h=(rolagem ? secaoPresente(r) : n>0) ? alturaSecao(r) : 0;
    if (counts[r]!=n || heights[r]!=h) changed=1;
    counts[r]=n; heights[r]=h;
  }
  if (!changed) return;
  ready=1; lastSeries=ehSerie(); lastScale=scale; lastFone=fone;
  lastWidth=NV_TELA_W; lastHeight=NV_TELA_H; lastRolagem=rolagem;
  if (rolagem) {
    float y = DET_ROLAGEM_INICIO;
    float topoAnterior = topoSec[foco.fileira];
    const int *ordem = ordemSecoes();
    for (int o = 0; o < N_ORDEM; o++) {
      int r = ordem[o];
      float margem = rolagemTemOrbit(r) || r == SEC_TEMPORADAS || r == SEC_PROGTEMP || r == SEC_ABAS_INFO ? 0 : 236;
      topoSec[r] = y; conteudoSec[r] = y + margem;
      alvoSec[r] = margem / NV_TELA_H; dxSec[r] = 0; wSec[r] = NV_TELA_W - 240;
      if (r != SEC_TEMPORADAS) y += heights[r];
    }
    topoSec[SEC_TEMPORADAS] = conteudoSec[SEC_TEMPORADAS] = topoSec[SEC_EPISODIOS];
    docFim = fmaxf(y, NV_TELA_H);
    if (nivel && !rolagemDoHero && topoAnterior > 0 && scrollY > 0
#ifdef NV_TOUCH_UI
        && !toqueDetalhe.livre
#endif
       ) scrollY += topoSec[foco.fileira] - topoAnterior;
    return;
  }
  float y=heroServidor() ? NV_TELA_H + 60 : fone ? retPt(636) :
    layout_desktop_ativo() ? NV_TELA_H * .66f + 56 : ANC(NV_DET21_FIM + 56);
#ifdef NV_DESKTOP_UI
  if (layout_desktop_ativo() && !heroServidor()) {
    float hf = faroldetalhe_altura(larguraTextoHero());
    y = NV_TELA_H * .55f + (hf > 0.0f ? hf + 16.0f : 0.0f);
  }
#endif
  const int *order=ordemSecoes();
  for (int r=0;r<N_SECOES;r++) {
    topoSec[r]=conteudoSec[r]=y; dxSec[r]=0; wSec[r]=1728;
    alvoSec[r]=178.0f/NV_TELA_H;
  }
  for (int o=0;o<N_ORDEM;o++) {
    int r=order[o];
    if (r==SEC_FRASES || r==SEC_DETALHES || r==SEC_ESTUDIOS) continue;
    if (r==SEC_EPISODIOS) continue;
    topoSec[r]=conteudoSec[r]=y;
    if (secaoN(r)<=0) continue;
#ifdef NV_DESKTOP_UI
    if (r==SEC_TEMPORADAS && layout_desktop_ativo() && !heroServidor()) {
      conteudoSec[r]=y+44;
      topoSec[SEC_EPISODIOS]=y;
      conteudoSec[SEC_EPISODIOS]=y+112;
      y=conteudoSec[SEC_EPISODIOS]+epCardH()+60;
      continue;
    }
#endif
    if (r==SEC_TEMPORADAS && !epModerno()) {
      // Retrato do telefone: o heroi e mais alto que o da TV; a faixa de
      // temporadas/episodios desce pelo mesmo tanto (zero na TV).
      epDyFone = layout_desktop_ativo() ? y - serieGrupo(0) : fone ? fmaxf(0, y - serieGrupo(0)) : 0;
      topoSec[r]=serieGrupo(0)+epDyFone;
      conteudoSec[r]=(epApple() ? 1160 : NV_DETP_TEMP_Y)+epDyFone;
      topoSec[SEC_EPISODIOS]=serieGrupo(1)+epDyFone;
      conteudoSec[SEC_EPISODIOS]=(epApple() ? 1286 : NV_DETP_EP_Y)+epDyFone;
      alvoSec[r]=alvoSec[SEC_EPISODIOS]=NV_DETP_ALVO_FILEIRA;
      y=conteudoSec[SEC_EPISODIOS]+epCardH()+60;
      continue;
    }
    if (r==SEC_TEMPORADAS) {
      conteudoSec[r]=y+44;
      topoSec[SEC_EPISODIOS]=y;
      conteudoSec[SEC_EPISODIOS]=y+130;
      y+=720;
      continue;
    }
    if (cabecalhoDe(r)) conteudoSec[r]+=48;
    float gap=r==SEC_NOTAS ? (ehSerie() ? 122 : 132) : r==SEC_PROGTEMP ? 40 :
      r==SEC_ELENCO ? (ehSerie() ? 80 : 50) :
      r==SEC_COLECAO ? (ehSerie() ? 90 : 40) : r==SEC_COMENTARIOS ? 60 : 80;
    y=conteudoSec[r]+alturaSecao(r)+gap;
  }
  const int footer[]={SEC_FRASES,SEC_DETALHES,SEC_ESTUDIOS};
  for (int i=0;i<3;i++) {
    int r=footer[i]; topoSec[r]=conteudoSec[r]=y;
    if (secaoN(r)<=0) continue;
    conteudoSec[r]=y+48;
    y=conteudoSec[r]+alturaSecao(r)+80;
  }
  docFim=y+80;
  if (docFim<NV_TELA_H) docFim=NV_TELA_H;
}

// As abas sao DINAMICAS, como no web: renderSeriesInsightSection
// (metaDetailsScreen.js:3751) so acrescenta "Mais como este", "Trailer" e
// "Colecao" quando a lista correspondente tem itens, e esconde a barra inteira
// quando sobra uma aba so. O port cravava as quatro e as tres ultimas caiam
// todas em "Sem informacao para esta aba." — que e exatamente o que o web
// evita nao mostrando a aba.
//
// Aqui existem duas: elenco (sempre) e avaliacoes (quando ha nota). Similares
// e trailer nao tem fonte neste port; quando tiverem, entram nesta tabela.
typedef enum { ABA_ELENCO, ABA_AVALIACOES, ABA_RELACIONADOS, ABA_COLECAO,
               ABA_COMENTARIOS, ABA_NFIXAS } AbaInfoId;
// OS ROTULOS SAO OS DO APARELHO, e nao os do web. Lido na barra da serie
// "Furious" na TCL: "Direção e Elenco | Avaliações | Recomendações | Trailer".
// "Criador e elenco" e "Mais como este" vinham do NuvioWeb e nao existem la.
//
// "Coleção" e "Comentários" ficam: sao dados que este port TEM e que a barra da
// referencia nao mostrava naquele titulo (ela some as abas sem conteudo, e a
// serie medida nao tinha nem colecao nem comentarios). Tirar as duas seria
// esconder o que o app ja sabe mostrar.
static const char *ABA_ROTULO[ABA_NFIXAS] = {
  "Direção e Elenco", "Avaliações", "Recomendações", "Coleção", "Comentários"
};

// MUSICAS: filme = trilha do filme; serie = album da temporada escolhida
// (Especiais nao tem). Sem IMDb id nao ha o que perguntar.
static int musTemp(void) { return ehSerie() ? temporadaEm(temporada) : 0; }
static MusEstado musEstadoAtual(MusAlbum *out) {
  const CatItem *ci = cat_item(idx);
  if (!ci || !ci->imdb[0] || (ehSerie() && musTemp() <= 0)) return MUS_NADA;
  return mus_estado(ci->imdb, musTemp(), out);
}
static void musAbrir(void);
static void musPedir(void) {
  const CatItem *ci = cat_item(idx);
  if (!ci || !ci->imdb[0] || (ehSerie() && musTemp() <= 0)) return;
  mus_pedir(ci->imdb, ci->titulo, atoi(ci->meta), musTemp());
}

// Nota do IMDb do titulo aberto, 0 quando nao ha.
static int notaDe(int i) {
  const CatItem *ci = cat_item(i);
  return ci ? imdbnota_obter(ci->imdb, ci->nota, !strcmp(ci->tipo,"series")) : 0;
}
// O que a secao "Notas" e a linha do titulo sabem do titulo aberto: as notas de
// cada fonte (as que a pessoa escondeu em Ajustes ja chegam zeradas, e o IMDb
// cai na reserva do catalogo quando o MDBList nao respondeu) e, em serie, as
// funcoes que entregam as notas por episodio. Barata: e chamada varias vezes
// por quadro (empilhamento, foco, desenho).
// Join real catalog and Trakt episodes by season and episode number.
static int notasCatTemp(int t) {
  if (t < nTemps()) return temporadaEm(t);
  t -= nTemps();
  for (int k = 0; k < extras_n_temporadas(); k++) {
    int num = extras_temporada_numero(k), existe = 0;
    for (int j = 0; j < nTemps(); j++) if (temporadaEm(j) == num) existe = 1;
    if (!existe && t-- == 0) return num;
  }
  return -1;
}
static int notasCatNTemp(void) {
  int n = nTemps();
  for (int k = 0; k < extras_n_temporadas(); k++) {
    int existe = 0;
    for (int j = 0; j < nTemps(); j++) if (temporadaEm(j) == extras_temporada_numero(k)) existe = 1;
    if (!existe) n++;
  }
  return n;
}
static int notasExtraTemp(int num) {
  for (int t = 0; t < extras_n_temporadas(); t++) if (extras_temporada_numero(t) == num) return t;
  return -1;
}
static const CatEp *notasCatPorNumero(int temp, int numero) {
  for (int k = 0; k < cat_n_episodios(idx); k++) {
    const CatEp *ep = cat_episodio(idx, k);
    if (ep && ep->temporada == temp && ep->episodio == numero) return ep;
  }
  return NULL;
}
static int notasCatNumero(int t, int i) {
  int num = notasCatTemp(t), et = notasExtraTemp(num);
  if (et >= 0 && i < extras_n_eps(et)) return extras_ep_numero(et, i);
  if (et >= 0) i -= extras_n_eps(et);
  for (int k = 0; k < cat_n_episodios(idx); k++) {
    const CatEp *ep = cat_episodio(idx, k);
    int existe = 0;
    if (!ep || ep->temporada != num) continue;
    if (et >= 0) for (int j = 0; j < extras_n_eps(et); j++)
      if (extras_ep_numero(et, j) == ep->episodio) existe = 1;
    if (!existe && i-- == 0) return ep->episodio;
  }
  return 0;
}
static int notasCatNEps(int t) {
  // One pass over the list: this runs several times a frame, and a search of
  // it for each rating is 80,000 steps for a season of One Piece.
  int num = notasCatTemp(t), et = notasExtraTemp(num), n = 0;
  int nEx = et >= 0 ? extras_n_eps(et) : 0, nCat = cat_n_episodios(idx);
  unsigned char tem[4096 / 8] = {0};
  for (int k = 0; k < nCat; k++) {
    const CatEp *ep = cat_episodio(idx, k);
    if (!ep || ep->temporada != num) continue;
    n++;
    if (ep->episodio >= 0 && ep->episodio < 4096) tem[ep->episodio >> 3] |= (unsigned char)(1u << (ep->episodio & 7));
  }
  for (int k = 0; k < nEx; k++) {
    int e = extras_ep_numero(et, k);
    if (e >= 0 && e < 4096 ? !(tem[e >> 3] & (1u << (e & 7))) : !notasCatPorNumero(num, e)) n++;
  }
  return n;
}
static int notasCatNota(int t, int i) {
  int num = notasCatTemp(t), ep = notasCatNumero(t, i), et = notasExtraTemp(num);
  if (et >= 0) for (int k = 0; k < extras_n_eps(et); k++)
    if (extras_ep_numero(et, k) == ep && extras_ep_nota(et, k) > 0) return extras_ep_nota(et, k);
  const CatEp *e = notasCatPorNumero(num, ep);
  return e ? e->nota : 0;
}
static int notasCatDisponiveis(void);
static const NotasSecao *notasDados(void) {
  static NotasSecao s;
  int i;
  for (i = 0; i < EX_NFONTES; i++) s.cru[i] = extras_nota(i);
  if (!s.cru[EX_IMDB] && ajustes_mdblist_fonte(EX_IMDB)) s.cru[EX_IMDB] = notaDe(idx);
  // cat_item pode dar NULL: a refacao do "Continuar assistindo" publica n = 0
  // por um instante, de outro fio, logo depois de sair do player (era a queda
  // na tela de episodios, 27/10).
  { const CatItem *ci = cat_item(idx);
    s.notaPessoal = ci ? notaMinha() : 0; }
  s.nTemp = ehSerie() && (extras_n_temporadas() || notasCatDisponiveis()) ? notasCatNTemp() : 0;
  s.tempNum = notasCatTemp; s.nEps = notasCatNEps;
  s.epNum = notasCatNumero; s.epNota = notasCatNota;
  return &s;
}

// Quantos itens a aba de Avaliacoes tem para focar: as temporadas, em serie; os
// cartoes de nota, em filme. Serve so a navegacao — o desenho ja sabe o que
// mostrar em cada caso.
/* Only populated sources occupy a tile: the ones picked in Ajustes > Notas no
   título, in that order (owner, 25/10/2026: the ratings stay a choice). */
static int notaFonte(int c) {
  const NotasSecao *s=notasDados();
  for (int pos=0;pos<EX_NFONTES;pos++) {
    int f=ajustes_nota_fonte(pos);
    if (f>=0 && s->cru[f]>0 && ajustes_nota_titulo(f) && c--==0) return f;
  }
  return -1;
}
// The summary describes exactly the visible rating sources.
static const NfResumo *notaMedia(void) {
  static NfResumo r;
  int cru[EX_NFONTES];
  const NotasSecao *s=notasDados();
  for (int f=0;f<EX_NFONTES;f++) cru[f]=ajustes_nota_titulo(f) ? s->cru[f] : 0;
  nf_resumo_cru(cru,&r);
  return &r;
}
static int nNotasTiles(void) {
  int n=0; AmigosTitulo am;
  while (notaFonte(n)>=0) n++;
  return (notaMedia()->n>0 ? 1 : 0)+n+1+(amigosDoTitulo(&am) ? 1 : 0);
}
// Reuse the 2.0.8 summary and source renderers, preserving per-card selection.
static const NotasSecao *notasVisiveis(void) {
  static NotasSecao s;
  s=*notasDados();
  for (int f=0;f<EX_NFONTES;f++) if (!ajustes_nota_titulo(f)) s.cru[f]=0;
  return &s;
}
static int notaResumo(void) { return notaMedia()->n>0; }
static int notaCelulas(void) { return nNotasTiles()-notaResumo(); }
static float notaAltura(void) {
  return notasui_cartao_altura(notasVisiveis(),notaResumo(),notaCelulas());
}
// Cell `c` of the row: the summary column first, then the 3-per-row grid.
static float notaX(int c) {
  return notaResumo() && c==0 ? 0 : notasui_celula_x(notaResumo(),c-notaResumo());
}
static float notaY(int c) {
  return notaResumo() && c==0 ? 0 : notasui_celula_y(notasVisiveis(),notaResumo(),c-notaResumo());
}
// Pointer target height: the summary column spans the block, grid cells are one tile.
static float notaAlturaCel(int c) {
  return notaResumo() && c==0 ? notaAltura() : notasui_celula_altura();
}
static float notaLargura(int c) {
  int off=notaResumo(), nf=0;
  while (notaFonte(nf)>=0) nf++;
  return notasui_cartao_largura((off && c==0) || c-off>nf);
}
// UP/DOWN inside the grid: one row of cells; -1 leaves the section.
static int notaVizinho(int c,int dir) {
  int off=notaResumo(), j=c-off, n=notaCelulas(), cols=notasui_colunas();
  if (j<0) return -1;
  if (dir>0) return j/cols<(n-1)/cols ? (j+cols<n ? j+cols : n-1)+off : -1;
  return j/cols>0 ? j-cols+off : -1;
}
static void desenhaNotasTiles(float x,float y,float a) {
  int off=notaResumo(), nf=0;
  float h=notaAltura();
  while (notaFonte(nf)>=0) nf++;
  for (int i=0;i<nNotasTiles();i++) {
    int c=i-off, fonte=c>=0 ? notaFonte(c) : -1;
    float w=notaLargura(i), f=animFoco[SEC_NOTAS][i], tx=x+notaX(i), ty=y+notaY(i);
    if (off && i==0) notasui_cartao(notasVisiveis(),-1,tx,ty,h,f,a);
    else if (fonte>=0) notasui_cartao(notasVisiveis(),fonte,tx,ty,h,f,a);
    else {
      float th=notasui_celula_altura();
      GfxRect b=detalheFoco((GfxRect){tx,ty,w,th},24.0f/th,f,.03f,a);
      notasui_painel(b,24,a);
      if (f>.01f) plrui_linha_foco(b,24,f*a);
      txt_desenhar_alpha(txt_linha(TXT_G22M,i18n(c==nf ? "Sua nota" : "Amigos"),243,242,239,190),tx+24,ty+19.2f,a);
      if (c==nf) {
        float ar,ag,ab; char v[16]; ajustes_acento(&ar,&ag,&ab);
        int minha=notaMinha();
        snprintf(v,sizeof v,minha ? "%d" : "★",minha);
        txt_desenhar_alpha(txt_linha(TXT_G52B,v,ar*255,ag*255,ab*255,255),tx+24,ty+54.4f,a);
        if (detalheTemReviewLb()) {
          const char *lbSel = i18n("Review no Letterboxd");
          float bw = badge_largura(lbSel);
          if (bw > 0.0f && bw <= w - 48.0f) {
            float bx = (bw <= w - 160.0f) ? tx + w - 20.0f - bw : tx + 24.0f;
            float by = (bw <= w - 160.0f) ? ty + 16.0f : ty + 102.0f;
            badge_desenhar(bx, by, lbSel, BADGE_REALCE, a);
          }
        }
        txt_desenhar_alpha(txt_linha(TXT_G18R,i18n(layout_desktop_ativo() ? "Clique para avaliar" : "OK para avaliar"),243,242,239,160),tx+24,ty+132.8f,a);
      } else {
        AmigosTitulo am;
        if (amigosDoTitulo(&am)) {
          static const float anel[3]={.075f,.08f,.095f};
          char l1[200],l2[220]; int ut,ue; ultimoEpisodio(&ut,&ue);
          svd_amigos_pilha(tx+24,ty+52.8f,38.4f,&am,am.n<3 ? am.n : 3,1,anel,a);
          amigostitulo_resumo(&am,ut,ue,(long long)time(NULL),l1,sizeof l1,l2,sizeof l2);
          txt_desenhar_alpha(txt_linha_corta(TXT_G22M,l1,243,242,239,255,w-48),tx+24,ty+100.8f,a);
          txt_desenhar_alpha(txt_linha_corta(TXT_G18R,l2,243,242,239,160,w-48),tx+24,ty+131.2f,a);
        }
      }
    }
  }
}

static int nAvaliaveis(void) {
  int i, n = 0;
  if (ehSerie() && extras_n_temporadas() > 0) return extras_n_temporadas();
  for (i = 0; i < EX_NFONTES; i++) {
    int v = extras_nota(i);
    // O fallback do catalogo tambem some quando a fonte esta desligada —
    // "esconder IMDb" quer dizer esconder o cartao, nao so a nota do mdbList.
    if (i == EX_IMDB && !v && ajustes_mdblist_fonte(EX_IMDB)) v = notaDe(idx);
    if (v) n++;
  }
  return n;
}

static int abaDisponivel(int id) {
  switch (id) {
    case ABA_ELENCO:       return 1;
    // Basta UMA das notas para a aba valer a pena; o cartao que faltar mostra
    // "-", que e o que o web faz.
    // Saiu em 30/09 a pedido do dono ("tirar a aba avaliacoes que ja temos o
    // componente novo"): as notas por temporada vivem na secao NOTAS, empilhada
    // logo abaixo da audiencia, e a aba repetia o mesmo numero num segundo lugar.
    case ABA_AVALIACOES:   return 0;
    case ABA_RELACIONADOS: return 0; // Dedicated row below cast, for films and series.
    case ABA_COLECAO:      return extras_n_colecao() > 1;
    // Sem aba de comentarios: na referencia eles sao uma SECAO empilhada, e as
    // abas medidas na TCL sao so Direção e Elenco / Avaliações / Recomendações.
    // Deixar as duas coisas mostraria o mesmo conteudo em dois lugares.
    case ABA_COMENTARIOS:  return 0;
    default:               return 0;
  }
}
// Traduz a posicao visivel `c` para o id da aba.
static int abaIdDe(int c) {
  for (int id = 0, v = 0; id < ABA_NFIXAS; id++)
    if (abaDisponivel(id) && v++ == c) return id;
  return ABA_ELENCO;
}
static int nAbasInfo(void) {
  int n = 0;
  for (int id = 0; id < ABA_NFIXAS; id++) if (abaDisponivel(id)) n++;
  return n;
}


static int  secaoN(int r);
static int  secaoColunas(int r);
static int  temporadaEm(int c);
static float larguraTemporada(int c);
static float larguraAbaInfo(int i);

// NULL quando nao se sabe — nao uma lista de reserva. As listas fixas que
// ficavam aqui existiam para o app rodar so com uma pasta de imagens solta, mas
// o preco era um titulo REAL sem nome carregado aparecer chamado "Ruptura" ou
// "Silo", indistinguivel de dado verdadeiro. Quem desenha omite o que vier NULL.
static const char *tituloDe(int i) {
  const CatItem *c = cat_item(i);
  return (c && c->titulo[0]) ? c->titulo : NULL;
}
static const char *generoDe(int i) {
  const CatItem *c = cat_item(i);
  return (c && c->genero[0]) ? c->genero : NULL;
}
// A ficha do TMDB chega depois do catalogo e vale para o titulo aberto; quando
// ela ainda nao chegou, o rascunho do catalogo/servidor ja pode trazer a
// classificacao. Vazio continua significando "desconhecida", nunca inventada.
static const char *classificacaoDe(const CatItem *ci) {
  const char *cert = extras_ficha_classificacao();
  if (cert && cert[0]) return cert;
  return (ci && ci->classificacao[0]) ? ci->classificacao : "";
}
// Vazio quando nao se sabe. A lista de reserva que ficava aqui carimbava
// "2025 · 1 h 54 min" num titulo cujo metadado ainda nao chegou — ano e duracao
// INVENTADOS, na linha de meta do hero, ao lado de dados verdadeiros.
// partirMeta ja lida com string vazia e devolve os dois campos vazios; quem
// desenha omite cada um deles.
static const char *fichaDe(int i) {
  const CatItem *c = cat_item(i);
  return (c && c->meta[0]) ? c->meta : "";
}
static const char *sinopseDe(int i) {
  const CatItem *c = cat_item(i);
  return (c && c->sinopse[0]) ? c->sinopse : NULL;
}
// A ARTE COM QUE O DETALHE ABRIU E A ARTE ATE ELE FECHAR.
//
// Pedido do dono (19/09): "a arte ta boa quando abre o filme, nao tem
// necessidade nenhuma de trocar; alem de ficar feio tudo atualizando o tempo
// todo". O que trocava: a descoberta enriquece o titulo ABERTO num fio (id do
// TMDB, titulo localizado, logo no idioma configurado, fundo w1280) e escreve
// no CatItem — e o detalhe, lendo cat_item() por quadro, redesenhava com o
// logo novo alguns segundos depois de abrir, e com fundo novo quando o
// catalogo trazia so o cartaz. Do sofa isso e a arte "recarregando".
//
// Congelar: no abrir, guarda-se a url do fundo e do logo; enquanto aberto,
// sao essas. O enriquecimento continua acontecendo e fica no catalogo — a
// proxima abertura, e a home, ja veem o logo localizado. Sem logo nenhum ao
// abrir, o que chegar entra (vazio nao e "arte boa").
// arteFixa no teto da textura (#361): quando o titulo nao tem fundo ela e o
// PROPRIO poster, que vai a 2048 — com 512 o cartaz de ~600 caracteres virava
// um 404 so na pagina do titulo. Logo segue o CatItem.logo (512).
static char arteFixa[NV_TEX_URL_MAX], logoFixo[512], logoCatalogoFixo[512];
static int  arteFixaPoster;
static RevelaArte revFundo;

static const char *logoDe(int i) {
  const CatItem *c = cat_item(i);
  if (i == idx && logoFixo[0]) return logoFixo;
  if (i == idx) {
    const char *u = artehero_logo_sessao(c);
    if (u) {
      snprintf(logoFixo, sizeof logoFixo, "%s", u);
      if (c && c->logo[0])
        snprintf(logoCatalogoFixo, sizeof logoCatalogoFixo, "%s", c->logo);
    }
    return u;
  }
  // O CATALOGO GUARDA O LOGO EM `original`, que no TMDB e 4127 px de largura
  // para um desenho de no maximo 1000 (NV_DETW_LOGO_MAXW). Igual ao fundo:
  // quem sabe o tamanho do desenho e quem desenha, entao a politica fica em
  // artehero.c e a url do catalogo nao muda.
  if (c && c->logo[0]) return artehero_url_logo(c->logo);
  return NULL;
}
static const char *arteDeViva(int i);
static const char *arteDe(int i) {
  // "TROCAR ARTE" ABERTA (#142): a pagina mostra a previa ja carregada da
  // miniatura em foco — e o que faz a Cor viva e o veu seguirem a escolha
  // antes do OK, sem caminho proprio.
  if (i == idx) { const char *pv = trocaarte_previa_fundo(); if (pv) return pv; }
  // Congelada, MAS NAO PRESA A UM 404: a url da fonte escolhida pode ser
  // virtual (TMDB/Trakt pelo id, artereserva.h) e so se sabe se ela existe
  // depois do download. Falhou, solta e escolhe de novo (cai na seguinte).
  // CONGELADA NO CARTAZ, E O FUNDO CHEGOU: solta. Titulo aberto pelas
  // Recomendacoes nasce de uma SEMENTE (so titulo e cartaz) e a ficha traz o
  // fundo 1-2 s depois; a pagina ficava com o cartaz esticado ate fechar
  // (dono, 05/10/2026). So vale nesse sentido: fundo por fundo nao troca.
  if (i == idx && arteFixa[0] && arteFixaPoster) {
    const CatItem *c = cat_item(i);
    if (c && c->backdrop[0]) { arteFixa[0] = 0; arteFixaPoster = 0; }
  }
  if (i == idx && arteFixa[0] && !tex_falhou(arteFixa)) return arteFixa;
  { const char *u = arteDeViva(i);
    if (i == idx && u) {
      const CatItem *c = cat_item(i);
      snprintf(arteFixa, sizeof arteFixa, "%s", u);
      // Marcado AQUI, junto com o congelamento: arteDetalheEhPoster so marcava
      // se fosse chamada antes desta, e depois dela devolvia o 0 de fabrica.
      arteFixaPoster = c && !c->backdrop[0] && c->poster[0];
    }
    return u; }
}
static const char *arteDeViva(int i) {
  const CatItem *c = cat_item(i);
  // Um detalhe nunca pode herdar a arte de outra posicao do catalogo. Quando
  // o backdrop do proprio titulo falta, o renderer mostra o estado neutro e
  // preserva o layout, aguardando eventual enriquecimento do mesmo item.
  // TELA CHEIA PEDE A ARTE GRANDE. O backdrop guardado no catalogo foi
  // dimensionado para o CARD (o caminho do TMDB entra como w1280); desenhar
  // isso a 1920 amplia 1,5x. artehero_url sobe para a versao grande da mesma
  // arte e, quando nao ha fundo nenhum e o titulo tem id do IMDb, monta a url
  // do metahub — que e fundo de verdade em vez do cartaz esticado.
  // A FONTE E A REGRA DO DESTAQUE (artehero_url_destaque): com "Destaque com
  // outra arte" desligado e a foto do card; ligado, a mesma que o destaque da
  // home mostrava — abrir o titulo nao troca a foto em nenhum dos dois.
  if (c && (c->backdrop[0] || c->imdb[0])) {
    const char *grande = artehero_url_destaque(c, ajustes_hero_fonte(),
                                               ajustes_hero_arte_diferente());
    if (grande) return grande;
  }
  // Poster do próprio título é a reserva segura. O desenho trata-o como arte
  // contida, não como cover 16:9, para preservar rosto, lettering e proporção.
  if (c && c->poster[0]) return c->poster;
  return NULL;
}

static int arteDetalheEhPoster(int i) {
  const CatItem *c = cat_item(i);
  // Congelado junto com a arte: a resposta descreve a url guardada, nao a
  // que o enriquecimento pode ter posto no catalogo depois.
  if (i == idx && trocaarte_previa_fundo()) return 0;   // previa: sempre fundo
  if (i == idx && arteFixa[0]) return arteFixaPoster;
  { int r = c && !c->backdrop[0] && c->poster[0];
    if (i == idx) arteFixaPoster = r;
    return r; }
}

int detail_arte_titulo(const CatItem *titulo, char *saida, size_t tam, int *poster) {
  const CatItem *c;
  const char *u;
  if (saida && tam) saida[0] = 0;
  if (poster) *poster = 0;
  if (!titulo || !saida || !tam || !aberto || saindo || !idxTemCopia ||
      !idxImdb[0] || strcmp(titulo->imdb, idxImdb) ||
      strcmp(titulo->tipo, idxCopia.tipo)) return 0;
  c = cat_item(idx);
  if (!c || strcmp(c->imdb, idxImdb) || strcmp(c->tipo, titulo->tipo)) return 0;
  u = arteDe(idx);
  if (!u || !*u || strlen(u) >= tam) return 0;
  snprintf(saida, tam, "%s", u);
  if (poster) *poster = arteDetalheEhPoster(idx);
  return 1;
}

static void desenhaArteDetalhe(GfxRect alvo, GLuint tex, const char *arte,
                               int poster, float alpha, float pg) {
  if (!tex) {
    gfx_cor(alvo, 0.0f, NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B, alpha);
    return;
  }
  // STAGE (Fluxo 02, Lote 5 · iqYfG): a arte do titulo fica emoldurada —
  // margens de 48/96 e cantos redondos, com a interface sentada dentro. O
  // palco RESPIRA a cada 12 s (a moldura oscila alguns pixels); no movimento
  // reduzido a moldura e estatica (Lote 6).
  if (!poster && estiloPalco()) {
    float respirar = (ajustes_animacoes_reduzidas() || anim_politica_reduzida) ? 0.0f
                     : sinf((float)(SDL_GetTicks() % 12000u) * (float)(M_PI * 2.0 / 12000.0)) * 6.0f;
#ifdef NV_SHOT_HOOKS
    palcoRespirarShot = respirar;
#endif
    alvo.x += 96.0f + respirar * 0.5f;
    alvo.y += 48.0f;
    alvo.w -= 192.0f + respirar;
    alvo.h -= 96.0f;
  }
  gfx_tex_aspect_atual = tex_aspecto(arte);
  if (!poster) {
    float raioPalco = estiloPalco() ? 48.0f / fmaxf(alvo.h, 1.0f) : 0.0f;
    // uFoco = forca da vinheta: cai com a rolagem (pg) e pelo ajuste
    // "Escurecimento do fundo" (0 = arte limpa).
    float veu = heroSpecAtivo() ? 0.0f : (1.0f - pg) * ajustes_detalhe_veu();
    // TRAILER TOCANDO ATRAS DO CANVAS: abre o furo, a arte se apaga por cima
    // dele (trailerFade) e a vinheta fica como veu com alpha, para o texto
    // continuar apoiado no mesmo escuro. Poster reserva nao entra aqui: o
    // furo e a area toda, e o cartaz contido nao a cobre.
    if (trailerFade > 0.005f && trailer_aberto() && !trailer_cheia()) {
      gfx_furo(alvo);
      if (trailerFade < 0.995f)
        gfx_rect(alvo, tex, GFX_DETALHE, veu, 0, 0, raioPalco, 0, 0, 0, alpha * (1.0f - trailerFade));
      // No modo cinema o bloco de texto saiu: o veu sai junto (fica 15%,
      // para o logo pequeno do canto nao flutuar sobre uma cena clara).
      gfx_rect(alvo, 0, GFX_DETALHE, veu * (1.0f - 0.85f * trailercinema_t(&trailerCinema)), 1.0f, 0, 0.0f, 0, 0, 0, alpha * trailerFade);
    } else
      gfx_rect(alvo, tex, GFX_DETALHE, veu, 0, 1, raioPalco, 0, 0, 0, alpha);
  } else {
    float ap = gfx_tex_aspect_atual > 0.05f ? gfx_tex_aspect_atual : (2.0f / 3.0f);
    float h = alvo.h * 0.90f, w = h * ap, maxW = alvo.w * 0.42f;
    if (w > maxW) { w = maxW; h = w / ap; }
    GfxRect r = { alvo.x + alvo.w - w - 72.0f,
                  alvo.y + (alvo.h - h) * 0.5f, w, h };
    gfx_rect(r, tex, GFX_HERO, 0, 0, 0, 0, 0, 0, 0, alpha);
  }
  gfx_tex_aspect_atual = 0.0f;
}
static int ehSerie(void) {
  const CatItem *ci = cat_item(idx);
  if (!ci) return 0;
  if (ci->tipo[0]) return strcmp(ci->tipo, "series") == 0;
  return cat_n_episodios(idx) > 0;
}

static float suave(float x) {
  x = anim_clamp(x, 0.0f, 1.0f);
  return 1.0f - (1.0f - x) * (1.0f - x) * (1.0f - x);
}
static float fase2(void) { return suave((t - 0.45f) / 0.55f); }

// A Inter embarcada so tem Regular, Medium e Bold, e a pagina pede 500, 600 e
// 800 em corpos (32, 26, 21) que so existem em Regular na tabela de text.c —
// que e arquivo de outro agente nesta sessao. Engrossar redesenhando a mesma
// linha com deslocamentos sub-pixel e o que sobra, e e o que os rasterizadores
// chamam de "faux bold": custa uma textura so, porque a linha vem do cache.
static void txt_peso(TxtLinha l, float x, float y, float a, float grossura) {
  txt_desenhar_alpha(l, x, y, a);
  if (grossura > 0.05f) txt_desenhar_alpha(l, x + grossura * 0.5f, y, a);
  if (grossura > 0.9f)  txt_desenhar_alpha(l, x + grossura, y, a);
}

// AUDITORIA (tools/auditoria-release.sh): uma linha quando o numero de
// episodios da pagina aberta muda. E o que o smoke do Mac le para dizer se a
// serie abriu com a lista; a captura de tela nao diz isso sozinha.
static int audIdx = -1, audN = -2;
static void auditoriaEpisodios(void) {
  const CatItem *ci;
  int n;
  if (!aberto || saindo || !ehSerie() || !(ci = cat_item(idx))) return;
  n = cat_n_episodios(idx);
  if (idx == audIdx && n == audN) return;
  audIdx = idx; audN = n;
  printf("[detail] episodios na pagina: %s %d\n", ci->imdb, n);
  fflush(stdout);
}

static void abrirInterno(const HomeItem *it) {
  pessoaBuscaCancelar();
  musicaui_fechar();
  pediuRelogio = 0;
  sinopse_fechar();
  heroSpecFecharOverlays();
  pediuMenu = 0;
  audIdx = -1;
  marco("detail_abrir");
  // O TITULO ANTERIOR PODE TER DEIXADO FIO NO AR. Trocar de titulo por dentro
  // (um credito de ator, um "Mais como este") reabre esta tela sem passar pelo
  // fechamento, e sem isto os pedidos da serie antiga continuavam saindo para
  // uma pagina que ninguem esta mais vendo. Os dois modulos param na proxima
  // fronteira de episodio e descartam o resto; serieaud_abrir/seriefrases_abrir
  // limpam a marca sozinhos.
  serieaud_fechar();
  seriefrases_fechar();
  trocaarte_fechar();
  audAberta = 0; audTempAberta = -1; audTempVista = -1; frasesAberta = 0;
  item = *it;
  aberto = 1; saindo = 0; nivel = 0; botao = 0; focoAmigos = 0; focoServidor = -1; fonteServidorPedida = -1; servidoresDisponiveis = 0; srvAvailabilityIndex = -1;
#ifdef NV_TPK
  trailerYoutubeCancelar();
#endif
  detEpAlvoT = 0; detEpAlvoE = 0;
  if (!++ciclo) ciclo = 1;
  pedReproduzir = 0; pedDoInicio = 0; pedReproduzirExterno = 0;
  amtui_fechar();
  detmais_zerar();
  heroReiniciar();
  focoVersao = 0; focoTrava = 0; epRevelaT = epRevelaE = -1;
  memset(comRevelados,0,sizeof comRevelados); comInteiro=comLeitor=-1;
  comLeitorGesto=(OkGesto){0};
  bioElenco=(PessoaBioResumo){0};
  lowerList=lowerCursor=studioBrowse=0;
  lowerEnter=lowerScroll=lowerScrollVel=lowerTarget=0;
  memset(lowerFocus,0,sizeof lowerFocus);
  t = 0.0f; pg = 0.0f; scrollY = 0.0f; velY = 0.0f; abaInfo = 0; pessoaAberta = 0;
  rolagemAba = rolagemReacao = -1; rolagemDoHero = 0; rolagemEntrada = rolagemDestino = 0; rolagemPouso = 1;
  rolagemTempDesl = 0;
  musicaui_previa_sair();
  extras_comentarios_ep_cancelar();
  for (int r = 0; r < N_SECOES; r++) secA[r] = 1.0f, secVisto[r] = 0;
#ifdef NV_TOUCH_UI
  memset(&toqueDetalhe, 0, sizeof toqueDetalhe);
  memset(toqueSec, 0, sizeof toqueSec);
  memset(&toqueColecao, 0, sizeof toqueColecao);
  memset(&toquePessoa, 0, sizeof toquePessoa);
  toqueSecAtiva = -1; toquePessoaOffset = 0;
#endif
  relFoco = 0; colListaAberta = 0; colListaFoco = 0;
  colListaScroll = colListaVel = 0.0f; pedAbrir = -1; creditotoca_limpar(&tocaCredito); ratTemp = 0; ratSinc = 0;
  trailerDesde = 0; trailerTentado = 0;
#ifdef NV_ANDROID
  memset(&trailerPreparo, 0, sizeof trailerPreparo);
#endif
#ifndef __EMSCRIPTEN__
  trailerYtFalhou = 0; trailerAutoQual = 0;
#endif
  trailerFade = 0.0f; trailerCartaoPend = -1;
  trailerEtapa = 0; trailerPrazo = 0;
  trailerSemFonteLogado = 0;
  trailercinema_zerar(&trailerCinema);
  cinemaVeu=cinemaTempo=0; cinemaAlvo=0;
  idx = it->indice;
  titulo_tempo_inicio(&detalheTempo, "detalhe", cat_item(idx));
  // O TRAILER DO CARTAZ CONTINUA AQUI, COM SOM (pedido do rawldon, canario
  // tpk-janela; so o .tpk, NV_TRAILER_CONTINUA_DETALHE em trailerfonte.h).
  // Se o destaque da home esta tocando o trailer DESTE titulo, a pagina o
  // adota: mesmo player, sem reabrir, tela inteira e som. Respeita "Trailer
  // automatico" (desligado = fecha, como antes). Qualquer outro caso fecha,
  // como sempre. O botao Trailer (tela cheia) nao muda.
  { int adotou = 0;
#if NV_TRAILER_CONTINUA_DETALHE
    const CatItem *ciA = cat_item(idx);
    if (trailer_aberto() && !trailer_cheia() && trailer_tocando() &&
        trailer_dono() == TRAILER_DONO_HOME && ciA && ciA->imdb[0] &&
        !strcmp(trailer_dono_imdb(), ciA->imdb)) {
      if (!ajustes_trailer_auto()) {
        printf("[trailer] detalhe: trailer do cartaz nao continua (Trailer automatico desligado)\n");
        fflush(stdout);
      } else {
        GfxRect telaA = { 0, 0, NV_TELA_W, NV_TELA_H };
        adotou = trailer_continuar(telaA, 1);
        if (adotou) {
          trailer_marcar_dono(TRAILER_DONO_DETALHE, ciA->imdb);
          // Ja tocando: sem esperar a arte apagar, e sem o modo cinema de
          // cara (a pessoa abriu para LER a pagina; o trailer segue atras).
          trailerTentado = 1; trailerFade = 1.0f; trailerCinema.tocavaAntes = 1;
          printf("[trailer] detalhe: continua o trailer do cartaz com som (%s)\n", ciA->imdb);
          fflush(stdout);
        }
      }
    }
#endif
    if (!adotou) trailer_fechar(); }
  revistaVista = cat_revisao();
  // A PAGINA PEDE A PROPRIA LISTA. Quem pedia era so app.c, e so quando o alvo
  // de fontes MUDA: reabrir a serie que esta tocando (pela ilha, pelo mini
  // player) tem o mesmo alvo, e a pagina abria com a faixa vazia e sem pedido
  // nenhum — sem os cartoes de episodio (TCL do dono, 2.0.3).
  epGerConferido = 0;
  // Guarda identidade e copia ANTES de qualquer republicacao. Ver revalidarIdx.
  arteFixa[0] = logoFixo[0] = logoCatalogoFixo[0] = 0;
  arteFixaPoster = 0;   // arte nova por abertura
  memset(&revFundo, 0, sizeof revFundo);
  { const CatItem *ci0 = cat_item(idx);
    idxImdb[0] = 0; idxTemCopia = 0;
    if (ci0) {
      snprintf(idxImdb, sizeof idxImdb, "%s", ci0->imdb);
      idxCopia = *ci0; idxTemCopia = 1;
    } }
  faroldetalhe_abrir(idx, SDL_GetTicks());
  { const CatItem *ci0 = cat_item(idx);
    artehero_logo_sessao_iniciar(ci0);
    const char *logo = logoDe(idx);
    GLuint tex = logo ? tex_obter_logo_larg_qualquer(logo, NV_DETW_LOGO_MAXW) : 0;
    titulo_tempo_logo(&detalheTempo, "detalhe", logo, tex, 0);
  }
  // Nota do Trakt, comentarios e relacionados. Pedido na ABERTURA e nao no
  // desenho: as abas so aparecem depois que o dado chega, e pedir no desenho
  // faria a barra de abas surgir com o titulo ja na tela.
  //
  // SEM `if (imdb[0])`: titulo sem id tambem passa por extras_pedir, que e
  // quem zera o que o titulo anterior publicou (issue #60, ver extras.c).
  { const CatItem *ci = cat_item(idx);
    extrasSerie = ehSerie();
    extras_pedir(ci ? ci->imdb : "", extrasSerie, ci ? ci->tmdb : 0);
    // Pedir agora e o que deixa o trailer pronto quando a pagina assentar.
    // Apple nos dois alvos; IMDb na LG e, na Samsung, so pelo servico de
    // recomendacoes (a API exige Referer, que o navegador nao deixa por, e o
    // CORS dela so aceita imdb.com — #136).
    if (trailer_suportado() && ci && ci->imdb[0]) {
      traileryt_sondar();
      trailerapple_pedir(ci->imdb, ci->titulo, ci->meta, ehSerie());
      if (!trailerfonte_tizen() || trailerfonte_imdb_tizen()) trailerimdb_pedir(ci->imdb);
    }
    if (ci && ci->imdb[0]) {
      char base[24];
      size_t k = 0;
      while (ci->imdb[k] && ci->imdb[k] != ':' && k + 1 < sizeof base) {
        base[k] = ci->imdb[k];
        k++;
      }
      base[k] = 0;
      if (base[0]) recomenda_resenhas_pedir(base);
    }
  }
  // A aba marcada tem de ser a da temporada de "Continuar assistindo", nao a
  // do primeiro episodio da serie. Issue #43: abrindo pela fileira com S2E2 em
  // andamento a aba acendia sempre "Temporada 1" (o primeiro episodio
  // carregado) — e o dono, ao descer para a fileira de episodios, via a coluna
  // ZERAR por irParaTemporada (comentario ali: "trocar de aba REINICIA a
  // fileira"), o que empurrava o foco de volta para a temporada em exibicao —
  // que como a aba tinha sido a errada, era a 1, e ele lia isso como
  // "voltou para T1E1". A raiz e a mesma nos dois: nada aqui perguntava pelo
  // progresso.
  //
  // Mesma prioridade do botao "Retomar" (ver episodioAlvo, servida em
  // episodioPadrao): o progresso local em CatItem, que ja chega com o
  // titulo — sem depender do /shows/<id>/progress/watched, que ainda nao
  // respondeu neste instante.
  temporada = 0;
  epAncora = 0;
  epEscolhido = 0;
  comentEp = 0;  // Every title opens on show comments, never a previous episode.
  comEpT = comEpE = 0;
  comPicando = 0;
  { const CatItem *ci0 = cat_item(idx);
    int t = 0, e = 0, achou = 0;
    achou = episodioPadrao(&t, &e, NULL);
    if (achou && ci0) {
      int k, n = cat_n_episodios(idx), i, col = 0, achouCol = -1;
      for (k = 0; k < ci0->nTemporadas; k++)
        if (ci0->temporadas[k] == t) { temporada = k; break; }
      for (i = 0; i < n; i++) {
        const CatEp *ep = cat_episodio(idx, i);
        if (!ep || ep->temporada != t) continue;
        if (ep->episodio == e) { achouCol = col; break; }
        col++;
      }
      if (achouCol >= 0) epAncora = achouCol;
    } }
  int cols[N_SECOES]; for (int i = 0; i < N_SECOES; i++) cols[i] = secaoColunas(i);
  focus_iniciar(&foco, N_SECOES, cols);
  // SEM ISTO, descer do hero (foco.coluna = 0, linha mais abaixo) e trocar de
  // aba (irParaTemporada) reescrevem os dois valores acima com zero antes que
  // o usuario mexa em qualquer coisa — colunaLembrada e a MEMORIA que
  // focus_mover consulta ao entrar numa fileira (focus.c:26), e ela nasce
  // zerada pelo memset de focus_iniciar. Semea-la aqui e o unico jeito de a
  // pagina lembrar onde o progresso estava.
  foco.colunaLembrada[SEC_TEMPORADAS] = colTemp(temporada);
  foco.colunaLembrada[SEC_EPISODIOS]  = epAncora;
  if (heroSpecAtivo()) {
    foco.colunaLembrada[SEC_PROGTEMP] = foco.colunaLembrada[SEC_NOTAS] = epAncora;
    foco.colunaLembrada[SEC_ABAS_INFO] = ehSerie() ? 2 : 1;
  }
  memset(animFoco, 0, sizeof animFoco);
  memset(serverActionFocus, 0, sizeof serverActionFocus);
  memset(serverChipFocus, 0, sizeof serverChipFocus);
  versaoFoco=0;
  travaFoco=0;
  colListaEntrada=0;

  memset(alvoScrollSec,0,sizeof alvoScrollSec);
  memset(scrollSec, 0, sizeof scrollSec); memset(velSec, 0, sizeof velSec);
  memset(revEp, 0, sizeof revEp); memset(revRel, 0, sizeof revRel);
  if (restaurarVolta) {
    int k=nVolta;
    nivel=voltaEstado[k].nivel; botao=voltaEstado[k].botao;
    foco.fileira=voltaEstado[k].fileira; foco.coluna=voltaEstado[k].coluna;
    memcpy(foco.colunaLembrada,voltaEstado[k].colunas,sizeof voltaEstado[k].colunas);
    temporada=voltaEstado[k].temporada; abaInfo=voltaEstado[k].aba;
    scrollY=voltaEstado[k].y; pg=nivel ? 1 : 0; restaurarVolta=0;
    cbPrepararVolta(voltaEstado[k].cbSec, voltaEstado[k].cbItem, voltaEstado[k].cbAba);
  }
}

void detail_fechar(void) {
  musicaui_fechar();
  pessoaBuscaCancelar();
  pediuRelogio = 0;
  detEpAlvoT = 0;
  detEpAlvoE = 0;
  sinopse_fechar();
  heroSpecFecharOverlays();
  if (!aberto || saindo) return;
#ifdef NV_TPK
  trailerYoutubeCancelar();
#endif
  faroldetalhe_fechar();
  pessoaAberta = 0; creditotoca_limpar(&tocaCredito);
  nivel = 0;
  saindo = 1;
  pedReproduzir = 0; pedDoInicio = 0; pedReproduzirExterno = 0;
}

// SECO: o proximo detail_atualizar ja a encerra (o mesmo fim da mola de
// saida, com o logo restaurado), sem a pagina recolher por cima da home.
void detail_fechar_seco(void) {
  musicaui_fechar();
  pessoaBuscaCancelar();
  pediuRelogio = 0;
  detEpAlvoT = 0;
  detEpAlvoE = 0;
  sinopse_fechar();
  heroSpecFecharOverlays();
  if (!aberto) return;
#ifdef NV_TPK
  trailerYoutubeCancelar();
#endif
  faroldetalhe_fechar();
  pessoaAberta = 0; creditotoca_limpar(&tocaCredito);
  nivel = 0;
  saindo = 1;
  pedReproduzir = 0; pedDoInicio = 0; pedReproduzirExterno = 0;
  t = 0.0f;
}

void detail_mostrar_pessoa(long tmdb, const char *nome, const char *foto) {
  pessoaBuscaCancelar();
  if (!aberto || tmdb <= 0) return;
  pessoa_pedir(tmdb, nome ? nome : "", foto ? foto : "");
  pessoaAberta = 1;
  pessoaFoco = 0;
  pessoaLinha = 0;
  filmo_abrir();
#ifdef NV_TOUCH_UI
  toquerol_limpar(&toquePessoa); toquePessoaOffset = 0;
#endif
}

int detail_pessoa_estado(void) { return !aberto || !pessoaAberta ? 0 : filmo_saindo() ? 2 : 1; }

static int pessoaResolver(void *arg) {
  struct PessoaBusca *b = arg;
  b->id = desc_buscar_pessoa(b->nome, b->titulo,
                            !strcmp(b->tipo, "movie") ? "movie" : "tv");
  SDL_AtomicSet(&b->pronta, 1);
  if (SDL_AtomicDecRef(&b->refs)) free(b);
  return 0;
}

static void pessoaBuscaAtualizar(void) {
  struct PessoaBusca *b = pessoaBusca;
  if (!b) return;
  const CatItem *ci = cat_item(idx);
  int atual = aberto && !saindo && b->geracao == pessoaGeracao && ci &&
              !strcmp(ci->imdb, b->imdb) && !strcmp(ci->tipo, b->tipo);
  if (!SDL_AtomicGet(&b->pronta)) {
    if (atual) ilha_atividade(i18n("Carregando…"), -1.0f);
    return;
  }
  pessoaBusca = NULL;
  if (atual) {
    if (b->id > 0) {
      if (cat_elenco_tmdb(idx, b->imdb, b->tipo, b->nome, b->id))
        detail_mostrar_pessoa(b->id, b->nome, b->foto);
    } else if (!b->id) {
      ilha_avisar("det-elenco-sem-pagina", ILHA_INFO, "aj_user-round-x",
                  i18n("Esta pessoa não tem página ainda"), 4000u, 0);
    } else {
      ilha_avisar("det-elenco-falha", ILHA_ERRO, NULL,
                  i18n("Não foi possível agora. Tente novamente."), 4000u, 0);
    }
  }
  if (SDL_AtomicDecRef(&b->refs)) free(b);
}

static void pessoaBuscar(const CatItem *ci, int coluna) {
  if (pessoaBusca) return;
  struct PessoaBusca *b = calloc(1, sizeof *b);
  if (!b) return;
  SDL_AtomicSet(&b->refs, 2); // Main thread and worker each own one reference.
  b->geracao = pessoaGeracao;
  b->titulo = ci->tmdb;
  snprintf(b->imdb, sizeof b->imdb, "%s", ci->imdb);
  snprintf(b->tipo, sizeof b->tipo, "%s", ci->tipo);
  snprintf(b->nome, sizeof b->nome, "%s", ci->elenco[coluna].nome);
  snprintf(b->foto, sizeof b->foto, "%s", ci->elenco[coluna].foto);
  pessoaBusca = b;
  ilha_atividade(i18n("Carregando…"), -1.0f);
  SDL_Thread *fio = SDL_CreateThread(pessoaResolver, "nv-pessoa-busca", b);
  if (fio) SDL_DetachThread(fio);
  else {
    b->id = -1;
    SDL_AtomicSet(&b->pronta, 1);
    SDL_AtomicDecRef(&b->refs);
  }
}


// Guarda quem e cada cartao, enquanto os indices ainda sao os da fileira.
static void carGuardar(void) {
  int k;
  carRev = cat_revisao();
  for (k = 0; k < carN; k++) {
    const CatItem *c = cat_item(carIdx[k]);
    snprintf(carImdb[k], sizeof carImdb[k], "%s", c ? c->imdb : "");
    snprintf(carTipo[k], sizeof carTipo[k], "%s", c ? c->tipo : "");
  }
}

// O CATALOGO FOI REPUBLICADO: cada cartao volta a apontar para o seu titulo.
// O aberto segue `idx`, que revalidarIdx ja acertou. Quem saiu do catalogo fica
// em -1 (a placa neutra; carPasso o pula) e volta se uma publicacao o trouxer.
static void carRevalidar(void) {
  unsigned rev = cat_revisao();
  int k, n;
  if (!carro || (rev == carRev && carIdx[carAplicado] == idx)) return;
  n = cat_n();
  if (n < 1) return;   // no meio de uma troca: a publicacao que vem confere de novo
  carRev = rev;
  for (k = 0; k < carN; k++) {
    const CatItem *c;
    if (k == carAplicado) { carIdx[k] = idx; continue; }
    if (!carImdb[k][0]) continue;
    c = carIdx[k] >= 0 && carIdx[k] < n ? cat_item(carIdx[k]) : NULL;
    if (c && !strcmp(c->imdb, carImdb[k]) && !strcmp(c->tipo, carTipo[k])) continue;
    carIdx[k] = cat_indice_por_imdb_tipo(carImdb[k], carTipo[k]);
    // Tipo incerto ("anime", vazio): vale o id, como na pagina.
    if (carIdx[k] < 0 && strcmp(carTipo[k], "movie") && strcmp(carTipo[k], "series"))
      carIdx[k] = cat_indice_por_imdb(carImdb[k]);
  }
  if (carIdx[carPos] < 0) carPos = carAplicado;
}

void detail_abrir(const HomeItem *it) {
  int replacing = aberto && !saindo;
  if (!replacing) { nVolta = 0; voltando = 0; }
  maisAcoes = 0; acoesVis = acoesVel = 0; acoesJuntos = 0;
  memset(&f10RetFoco, 0, sizeof f10RetFoco);
  int pos = -1, n = 0;
  // CARROSSEL: so quando a pagina NASCE de um cartaz de fileira da Dinamica
  // (o item aberto e o focado na home). Trocar de titulo por dentro (credito,
  // "Mais como este") e os outros caminhos de abertura seguem como sempre.
  carro = 0;
  if (!detalheRetrato() && !(aberto && !saindo) && it && ajustes_home_layout() == HOME_LAYOUT_DINAMICA)
    n = home_fileira_titulos(carIdx, CAR_MAX, &pos);
  if (n > 0 && pos >= 0 && carIdx[pos] == it->indice) {
    carro = 1; carN = n; carPos = carAplicado = pos; carBotaoFim = 0; carFocou = 0; carEsperaRect = 0;
    carOff = (float)pos; carVel = 0.0f; cartao = 1.0f; cartaoVel = 0.0f;
    memset(carPre, 0, sizeof carPre);
    carGuardar();
    carCheia = 0; carTxt = 1.0f; carTxtVel = 0.0f;
    carOrigem = it->rect;
    if (carOrigem.w < 8.0f || carOrigem.h < 8.0f)
      carOrigem = (GfxRect){ NV_TELA_W * 0.5f - 124.0f, NV_TELA_H * 0.5f - 186.0f, 248.0f, 372.0f };
    printf("[carrossel] abre %d/%d da fileira\n", pos + 1, n); fflush(stdout);
  }
  abrirInterno(it);
  // Quem abre o detalhe por fora do roteador de app.c (ilha, player, pos-play)
  // tambem fica sem a lista de episodios; pedir aqui e idempotente.
  if (it) desc_episodios_garantir(it->indice);
  if (replacing) { t = pg = 1.0f; heroSobreEm = SDL_GetTicks(); } // Switch titles directly without exposing Home.
}

// Monta a pagina do titulo que a tira deixou em cena. Adiada ate a tira
// quase assentar (ver detail_atualizar): segurar a seta atravessa a fileira
// sem pedir extras, trailer e logo de cada titulo do caminho.
static int nBotoes(void);
static void carAplicar(void) {
  const CatItem *ci;
  HomeItem it;
  float t0 = t;
  if (!carro || carAplicado == carPos) return;
  ci = cat_item(carIdx[carPos]);
  if (!ci) { carPos = carAplicado; return; }
  memset(&it, 0, sizeof it);
  it.indice = carIdx[carPos];
  it.rect = carOrigem;
  it.arte = ci->poster[0] ? ci->poster : ci->backdrop;
  it.titulo = ci->titulo; it.genero = ci->genero; it.meta = ci->meta;
  abrirInterno(&it);
  t = t0;                       // a pagina ja esta aberta: nao reabre
  carAplicado = carPos;
  botao = carBotaoFim ? nBotoes() - 1 : 0;
  if (botao < 0) botao = 0;
  printf("[carrossel] titulo %d/%d: %s\n", carPos + 1, carN, ci->titulo); fflush(stdout);
}
// PRE-BUSCA DOS VIZINHOS (+1, depois -1): meta e lista de episodios prontas
// antes de o foco chegar (C9, 2.0.3: "[meta]" e "[desc]" saiam na chegada).
// So com o titulo em cena assentado e sem pedido proprio em voo; um fio de
// cada vez e uma tentativa por titulo e por abertura (rede fora nao vira laco).
static void carPreBuscar(void) {
  static const int passo[2] = { 1, -1 };
  static int ligada = -1;
  int j;
  // So para medir (A/B na bancada): NUVIO_CARROSSEL_PREBUSCA=0 desliga. Nao e ajuste.
  if (ligada < 0) { const char *e = getenv("NUVIO_CARROSSEL_PREBUSCA"); ligada = !(e && e[0] == '0'); }
  if (!ligada) return;
  if (desc_episodios_carregando(carIdx[carPos])) return;
  for (j = 0; j < 2; j++) {
    int k = carPos + passo[j], r;
    if (k < 0 || k >= carN || carPre[k] || carIdx[k] < 0) continue;
    r = desc_episodios_precarregar(carIdx[k]);
    if (r < 0) return;
    carPre[k] = 1;
    if (r > 0) {
      const CatItem *ci = cat_item(carIdx[k]);
      printf("[carrossel] pre-busca %d/%d: %s\n", k + 1, carN, ci ? ci->titulo : "");
      fflush(stdout);
      return;
    }
  }
}
static void carPasso(int d) {
  if (carCheia || nivel > 0) return;
  int novo = carPos + d;
  while (novo >= 0 && novo < carN && carIdx[novo] < 0) novo += d;
  if (novo < 0 || novo >= carN) return;
#ifdef NV_TPK
  trailerYoutubeCancelar();
#endif
  carPos = novo;
  carBotaoFim = d > 0;
  // O TRAILER DO CARTAO PARA NA HORA: nada de plano preso atras da tira de
  // filme. O titulo novo espera o seu tempo de novo (abrirInterno zera a
  // tentativa quando a tira chega).
  if (trailer_aberto() && !trailer_cheia()) trailer_fechar();
  trailerDesde = 0; trailerTentado = 0;
#ifdef NV_ANDROID
  memset(&trailerPreparo, 0, sizeof trailerPreparo);
#endif
#ifndef __EMSCRIPTEN__
  trailerYtFalhou = 0; trailerAutoQual = 0;
#endif
  trailerFade = 0.0f; trailerCartaoPend = -1;
}

// A janela do cartao em cena NESTE quadro: cartao <-> tela cheia (cartao) e
// cartaz da fileira <-> cartao (abrir/fechar, t).
static GfxRect carBuraco(float *raioPx) {
  GfxRect c = { CAR_X, CAR_Y, NV_TELA_W - 2.0f * CAR_X, NV_TELA_H - CAR_Y - CAR_BAIXO };
  float k = layout_desktop_ativo() ? 0 : cartao, s = anim_politica_reduzida ? 1.0f : suave(t), r;
  GfxRect h = { c.x * k, c.y * k, NV_TELA_W + (c.w - NV_TELA_W) * k, NV_TELA_H + (c.h - NV_TELA_H) * k };
  r = CAR_RAIO * k;
  if (s < 0.9999f) {
    // A home entrega o cartaz em pixels da tela; aqui e a camada de texto.
    GfxRect o = { ANC(carOrigem.x), ANC(carOrigem.y), ANC(carOrigem.w), ANC(carOrigem.h) };
    h.x = o.x + (h.x - o.x) * s;
    h.y = o.y + (h.y - o.y) * s;
    h.w = o.w + (h.w - o.w) * s;
    h.h = o.h + (h.h - o.h) * s;
    r = CAR_RAIO_HOME + (r - CAR_RAIO_HOME) * s;
  }
  if (raioPx) *raioPx = r;
  return h;
}
// O carrossel desenha o fundo neste quadro (folha + cartoes)? Na pagina cheia
// assentada volta o desenho de sempre (desenhaArteDetalhe), que e o mesmo
// pixel com a janela do tamanho da tela.
// Mais curta que paginaOpac: e a home sob a folha que pesa na C9.
static float carFolha(void) { return anim_suave(t / 0.45f); }
static int carDesenhaFundo(void) {
  return carro && (cartao > 0.002f || suave(t) < 0.999f || saindo);
}

int detail_aberto(void) { return aberto; }
// Roteiro: andamento so na memoria do titulo aberto (cat_aplicar_progresso nao
// grava arquivo nem conta). Prova o Hero e o Progresso do filme sem tocar.
void detail_teste_progresso(double posSeg, double durSeg) {
  if (aberto && idx >= 0) cat_aplicar_progresso(idx, posSeg, durSeg, 0, 0);
}
unsigned detail_ciclo(void) { return (aberto && !saindo) ? ciclo : 0u; }
// Os modais do hero [spec] (reacao de hoje, confirmacao, ficha) poem o veu
// sobre a pagina inteira: a ilha do relogio fica por baixo (ilha_coberta).
int detail_cobre_ilha(void) {
  return aberto && heroSpecAtivo() && (dethero_nota_aberta() || rewatchui_confirmar_aberta() ||
                                       sinopse_ficha_aberta() || sinopse_comentario_aberto() ||
                                       sinopse_frase_aberta());
}
int detail_relogio_oculto(void) {
  return musicaui_visivel() || (aberto && carro && !carCheia && nivel == 0 && !estiloVitrine());
}
// CB-23/CB-24: a pilula do relogio mora no canto do cartao (72 da direita, 36 do
// topo) e acompanha a janela ate a margem da pagina. Chamar depois de
// ilha_posicionar.
void detail_relogio_ancorar(void) {
  float k = aberto && carro && estiloVitrine() && layout_tv_ativo() ? cartao * suave(t) : 0.0f;
  if (k <= 0.002f) return;
  // Chamada fora da camada de texto: a conta sai em pixels da tela e vai na unidade da ilha.
  ilha_ancorar((NV_TELA_W - REL_MARGEM_D - (CAR_X + CAR_RELOGIO_D - REL_MARGEM_D) * k) / gfx_escala_txt(),
               (REL_TOPO + (CAR_Y + CAR_RELOGIO_Y - REL_TOPO) * k) / gfx_escala_txt(), 1);
}
// #407: detail_pediu_social saiu (CIMA no topo nao abre mais o painel); a
// accessor fica para o linkage e diz 0, para o caminho de app.c nao crescer
// um #ifdef a mais por causa de um atalho que nao existe mais.
int detail_pediu_social(void) { return 0; }

// 0..1 de quanto o detalhe ja tomou a tela. A home le isto para DESCER as
// fileiras enquanto ele entra: e o movimento que o dono descreve como "so os
// posters descem". Fica aqui e nao numa variavel compartilhada porque a mola
// que o produz e a mesma do desenho — dois relogios diferentes descasariam.
// No carrossel a home NAO desce: o cartaz abre por cima dela, que fica parada
// por baixo da folha ate ser coberta.
float detail_progresso(void) { return aberto && !carro ? t : 0.0f; }

static int epAntes(const CatEp *a, const CatEp *b) {
  return a->temporada < b->temporada || (a->temporada == b->temporada && a->episodio < b->episodio);
}

// The episode after the last one watched, in watch order. The list is not
// kept in that order, so both are searched for. Episodes not aired yet are
// left out: caught up on a show still airing, Play would open one with no
// sources. One without a date counts as aired, unless one still to air comes
// before it (One-Punch Man: S3E13 and E14 dated, E15 on without a date).
//
// It also runs on the early list (epsParciais), before the add-on's final
// list arrives. On a show whose add-on list renumbers the seasons (anime:
// Bleach's Thousand-Year Blood War is S2 in the early list and S17 in the
// final one), marks numbered for one list can point at other episodes in
// the other, and Play may show a wrong episode until the final list
// replaces the early one.
static int proximoDosVistosContar(const CatItem *ci, long long agora, int *temp, int *epis) {
  const CatEp *ultimo = NULL, *prox = NULL, *futuro = NULL, *semData = NULL;
  int n = vistoep_conhecido(ci->imdb) ? cat_n_episodios(idx) : 0, i;
  for (i = 0; i < n; i++) {
    const CatEp *x = cat_episodio(idx, i);
    if (!x || x->temporada <= 0 || x->episodio <= 0 ||
        vistoep_estado(ci->imdb, x->temporada, x->episodio) != 1) continue;
    if (!ultimo || x->temporada > ultimo->temporada ||
        (x->temporada == ultimo->temporada && x->episodio > ultimo->episodio))
      ultimo = x;
  }
  for (i = 0; ultimo && i < n; i++) {
    const CatEp *x = cat_episodio(idx, i);
    if (!x || x->temporada <= 0 || x->episodio <= 0 ||
        x->temporada < ultimo->temporada ||
        (x->temporada == ultimo->temporada && x->episodio <= ultimo->episodio)) continue;
    { long long estreia = prox_episodio_data_ms(x);
      const CatEp **p = estreia == PROX_SEM_DATA ? &semData : estreia > agora ? &futuro : &prox;
      if (!*p || epAntes(x, *p)) *p = x; }
  }
  if (semData && (!futuro || epAntes(semData, futuro)) && (!prox || epAntes(semData, prox))) prox = semData;
  if (!prox) return 0;
  if (temp) *temp = prox->temporada;
  if (epis) *epis = prox->episodio;
  return 1;
}

// The hero asks for Play's episode several times a frame, and the count above
// looks up every episode's mark (a scan of all marks each): about 2 ms per
// call with One Piece and a big history on a PC. The answer is kept until a
// mark, the episode list or the minute changes (the minute: an episode that
// airs becomes playable), the same way the season graph keeps its own.
static int proximoDosVistos(const CatItem *ci, int *temp, int *epis) {
  static struct {
    int valido, idx, n, achou, t, e;
    unsigned verEps, revVistos;
    long long minuto;
    char imdb[sizeof ((CatItem *)0)->imdb];
  } c;
  long long agora = (long long)time(NULL) * 1000LL;
  // Read before counting: a change made while counting leaves the saved
  // numbers behind, and the next call counts again.
  unsigned verEps = cat_versao_episodios(), revVistos = vistoep_revisao();
  int n = cat_n_episodios(idx);
  if (!c.valido || c.idx != idx || c.n != n || c.verEps != verEps ||
      c.revVistos != revVistos || c.minuto != agora / 60000 || strcmp(c.imdb, ci->imdb)) {
    c.achou = proximoDosVistosContar(ci, agora, &c.t, &c.e);
    c.idx = idx; c.n = n; c.verEps = verEps; c.revVistos = revVistos;
    c.minuto = agora / 60000;
    snprintf(c.imdb, sizeof c.imdb, "%s", ci->imdb);
    c.valido = 1;
  }
  if (!c.achou) return 0;
  if (temp) *temp = c.t;
  if (epis) *epis = c.e;
  return 1;
}

// Temporada e episodio EM FOCO, para quem for pedir fonte.
//
// Sem isto o addons_buscar recebia so o imdb da serie e cravava ":1:1" — e por
// isso as fontes eram sempre as do episodio 1, qualquer que fosse o escolhido.
// Devolve 0 quando o foco nao esta na fileira de episodios; nesse caso quem
// chama cai no primeiro episodio da temporada em exibicao, que e o que a tela
// mostra em cima.
// ONDE O DONO PAROU, ou onde ele deve comecar.
//
// Default priority: rewatch session, explicit server episode, in-progress
// episode, local/remote next unwatched, then first regular episode.
// episodioAlvo() handles deliberate row selection separately.
//
// O comentario que existia aqui dizia que o catalogo nativo "nao guarda quais
// episodios ja foram vistos". Nao guarda mesmo, mas extras_ep_visto() sabe
// desde que o painel de notas por episodio foi feito — a afirmacao ficou velha
// e o botao seguiu apontando para T1E1 em serie ja comecada, que foi o que o
// dono relatou.
//
// `origem` (opcional) devolve 1 = foco, 2 = retomar, 3 = proximo, 0 = primeiro.
void detail_selecionar_episodio(int temporada, int episodio) {
  if (episodio > 0 && temporada >= 0) {
    detEpAlvoT = temporada;
    detEpAlvoE = episodio;
  } else {
    detEpAlvoT = 0;
    detEpAlvoE = 0;
  }
}

static int episodioPadrao(int *temp, int *epis, int *origem) {
  const CatItem *ci = cat_item(idx);
  const CatEp *ep;
  int ft = 0, fe = 0;
  if (origem) *origem = 0;
  if (detEpAlvoE > 0 && detEpAlvoT >= 0) {
    if (temp) *temp = detEpAlvoT;
    if (epis) *epis = detEpAlvoE;
    if (origem) *origem = 1;
    return 1;
  }
  if (cat_episodio_fixado_item(idx, &ft, &fe, NULL, 0) && fe > 0 && ft >= 0) {
    if (temp) *temp = ft;
    if (epis) *epis = fe;
    if (origem) *origem = 1;
    return 1;
  }
  if (ci && rewatch_ativa(ci->imdb)) {
    int pct = 0, nEps;
    const CatEp *eps = cat_episodios(idx, &nEps);
    if (!rewatch_alvo(ci->imdb, eps, nEps, temp, epis, &pct)) return 0;
    if (origem) *origem = pct ? 2 : 3;
    return 1;
  }
  // Server playlist entries carry an explicit episode, including unwatched ones.
  if (ci && jfid_e(ci->imdb) && ci->temporada > 0 && ci->episodio > 0) {
    if (temp) *temp = ci->temporada;
    if (epis) *epis = ci->episodio;
    if (origem) *origem = ci->progresso > 0 && ci->progresso < ajustes_cw_concluido() ? 2 : 1;
    return 1;
  }
  // Em andamento: o item do "Continuar assistindo" traz temporada e episodio.
  if (ci && ci->progresso > 0 && ci->progresso < ajustes_cw_concluido() && ci->temporada >= 0 && ci->episodio > 0 &&
      !extras_ep_visto(ci->temporada, ci->episodio)) {
    if (temp) *temp = ci->temporada;
    if (epis) *epis = ci->episodio;
    if (origem) *origem = 2;
    return 1;
  }
  // Local history works before the asynchronous progress response arrives.
  // An episode marked "not watched" past where the person is (an old stray
  // mark, unmarked again) does not jump Play ahead: the episode after the
  // last watched one wins when it comes first. Kaiju No. 8: S2E1..6 watched,
  // S2E11 unmarked, Play is S2E7. An unmarked S1E3 inside S1E1..10 watched
  // still gives S1E3.
  { int t, e;
    if (ci && vistoep_primeiro_nao_visto(ci->imdb, &t, &e)) {
      int pt, pe;
      if (proximoDosVistos(ci, &pt, &pe) && (pt < t || (pt == t && pe < e))) {
        t = pt; e = pe;
      }
      if (temp) *temp = t;
      if (epis) *epis = e;
      if (origem) *origem = 3;
      return 1;
    }
    if (extras_proximo_episodio(&t, &e)) {
      if (temp) *temp = t;
      if (epis) *epis = e;
      if (origem) *origem = 3;
      return 1;
    }
  }
  { int t, i, nt = extras_progresso_pronto() ? extras_n_temporadas() : 0;
    for (t = 0; t < nt; t++) {
      int tn = extras_temporada_numero(t), ne = extras_n_eps(t);
      for (i = 0; i < ne; i++) {
        int en = extras_ep_numero(t, i);
        if (en > 0 && !extras_ep_visto(tn, en)) {
          if (temp) *temp = tn;
          if (epis) *epis = en;
          if (origem) *origem = 3;
          return 1;
        }
      }
    } }
  // Only watched marks, no progress from Trakt: episodes finished on this
  // device or marked by hand, or Simkl's history. Without this, finishing
  // S1E1..4 left Play on S1E1.
  if (ci && proximoDosVistos(ci, temp, epis)) {
    if (origem) *origem = 3;
    return 1;
  }
  // No history or everything watched: start from the first regular episode.
  ep = primeiroEpRegular();
  if (!ep) return 0;
  if (temp) *temp = ep->temporada;
  if (epis) *epis = ep->episodio;
  return 1;
}

static int episodioAlvo(int *temp, int *epis, int *origem) {
  const CatItem *ci = cat_item(idx);
  const CatEp *ep = foco.fileira == SEC_EPISODIOS && nivel > 0
                    ? cat_episodio(idx, epAbsoluto(foco.coluna)) : NULL;
  if (!ep) return episodioPadrao(temp, epis, origem);
  if (temp) *temp = ep->temporada;
  if (epis) *epis = ep->episodio;
  if (origem) *origem = (ci && ci->progresso > 0 && ci->progresso < ajustes_cw_concluido() &&
                         ci->temporada == ep->temporada && ci->episodio == ep->episodio) ? 2 : 1;
  return 1;
}

// Seed again when history or episodes arrive, until the user browses the rows.
static void sincronizarEpisodioPadrao(void) {
  const CatItem *ci = cat_item(idx);
  int t, e, k, c;
  if (epEscolhido || !ehSerie() || !ci) return;
  if (nivel > 0) { epEscolhido = 1; return; }
  if (!episodioPadrao(&t, &e, NULL)) return;
  for (k = 0; k < ci->nTemporadas; k++) if (ci->temporadas[k] == t) break;
  if (k >= ci->nTemporadas) return;
  temporada = k;
  foco.colunaLembrada[SEC_TEMPORADAS] = colTemp(k);
  for (c = 0; c < epVisiveis(); c++) {
    const CatEp *ep = cat_episodio(idx, epAbsoluto(c));
    if (ep && ep->episodio == e) {
      epAncora = c;
      foco.colunaLembrada[SEC_EPISODIOS] = c;
      if (heroSpecAtivo()) foco.colunaLembrada[SEC_PROGTEMP] = foco.colunaLembrada[SEC_NOTAS] = c;
      break;
    }
  }
}

// Episodio que os COMENTARIOS seguem: o ultimo pisado pelo foco; antes de o
// foco passar pela fileira, o mesmo alvo do botao de reproduzir.
static int episodioDosComentarios(int *temp, int *epis) {
  if (foco.fileira != SEC_EPISODIOS && comEpT > 0 && comEpE > 0) {
    *temp = comEpT; *epis = comEpE; return 1;
  }
  return episodioAlvo(temp, epis, NULL);
}

// De volta a pilula "Episódio" com o episodio que o foco pisou (comEpT/comEpE
// seguem o foco na fileira de episodios, ver detail_atualizar).
static void comentariosVoltar(void) {
  // Captura o episodio focado AQUI: o laco SDL processa todos os eventos antes
  // de detail_atualizar, entao Direita + OK no mesmo lote deixava comEpT/comEpE
  // um episodio atras. A coluna lembrada tambem e a que a reabertura usa.
  if (foco.fileira == SEC_EPISODIOS) {
    const CatEp *ep = cat_episodio(idx, epAbsoluto(foco.coluna));
    if (ep) { comEpT = ep->temporada; comEpE = ep->episodio; }
    epAncora = foco.coluna;
    foco.colunaLembrada[SEC_EPISODIOS] = foco.coluna;
  }
  comPicando = 0;
  comentEp = 1;
  foco.fileira = SEC_COMENTARIOS;
  foco.coluna = 1;
}

static void comentariosEscolher(void) {
  int n = foco.nColunas[SEC_EPISODIOS], k, c;
  const CatItem *ci = cat_item(idx);
  if (n <= 0) return;
  // Voltar das temporadas deixa a pagina em outra temporada que a confirmada:
  // reabrir volta para a do episodio de comEpT/comEpE.
  if (comEpT > 0 && ci && ci->nTemporadas > 0 && temporadaEm(temporada) != comEpT)
    for (k = 0; k < ci->nTemporadas; k++)
      if (ci->temporadas[k] == comEpT) {
        temporada = k;
        irParaTemporada(k, 0);
        foco.colunaLembrada[SEC_TEMPORADAS] = colTemp(k);
        n = foco.nColunas[SEC_EPISODIOS] = epVisiveis();
        for (c = 0; c < n; c++) {
          const CatEp *e = cat_episodio(idx, epAbsoluto(c));
          if (e && e->episodio == comEpE) { epAncora = c; foco.colunaLembrada[SEC_EPISODIOS] = c; break; }
        }
        break;
      }
  comPicando = 1;
  foco.fileira = SEC_EPISODIOS;
  foco.coluna = foco.colunaLembrada[SEC_EPISODIOS];
  if (foco.coluna < 0 || foco.coluna >= n) foco.coluna = n - 1 < epAncora ? n - 1 : epAncora;
  ilha_avisar("det-com-ep", ILHA_INFO, "aj_list-video",
              i18n("Escolha a temporada e o episódio e aperte OK"), 6000u, 0);
}

int detail_ep_foco(int *temp, int *epis) {
  if (!aberto) return 0;
  return episodioAlvo(temp, epis, NULL);
}

int detail_assentado(void) {
  return aberto && !saindo && t > 0.985f && nivel == 0;
}

// Retangulo do backdrop NESTE quadro e a opacidade com que ele sai. Uma conta
// so, usada por detail_cobre_tela e por detail_desenhar — se as duas
// divergirem, a home some um quadro antes de a arte cobrir e a tela pisca.
// A PAGINA COBRE A TELA DE TRAS EM UM MOVIMENTO SO: a arte, a base dela e os
// veus sobem juntos em ~7 quadros e o texto entra por cima (fase2). Era
// `suave(t) * 3`, que ja vale 1 no primeiro quadro: a home sumia de uma vez, a
// tela ficava escura ate o texto entrar, e na volta os veus saiam antes da
// arte, que se apagava num quadro no fim. A home desenha por baixo so enquanto
// isto nao chega a 1.
static float paginaOpac(void) { return anim_suave(t / 0.65f); }
static void backdropRect(GfxRect *r, float *opac) {
  float opaca = paginaOpac(), s = anim_politica_reduzida ? 1.0f : opaca;   // reduzido: so a opacidade anda
  GfxRect de;
  home_hero_rect(&de.x, &de.y, &de.w, &de.h);
  r->x = de.x + (0.0f - de.x) * s;
  r->y = de.y + (0.0f - de.y) * s;
  r->w = de.w + (NV_TELA_W - de.w) * s;
  r->h = de.h + (NV_TELA_H - de.h) * s;
  *opac = opaca;
}

int detail_cobre_tela(void) {
  // O backdrop e FULL-BLEED: assim que ele termina de crescer, nao sobra um
  // pixel da tela anterior. Desenhar a home por baixo custava um quadro inteiro
  // de preenchimento a toa — medido em 42 ms no pior quadro.
  //
  // A CONDICAO ERA `suave(t) > 0.995`, que so e verdade em t > 0,83: a home
  // continuava sendo desenhada em 83% da abertura, e e nessa janela que estava
  // o jank medido no aparelho (clr=38,3ms com CPU ociosa — GPU afogada por
  // preenchimento, home + fundo chapado + backdrop, tres camadas de tela cheia
  // ou mais).
  //
  // Agora a pergunta e a certa: o retangulo do backdrop ja alcancou as quatro
  // bordas E ja esta opaco? Os dois chegam juntos em t = 0,65 (paginaOpac): a
  // home fica por baixo ~7 quadros, sem o chao chapado entre as duas (ver
  // detalheFundo). Quando a origem NAO cobre (hero em faixa, ou o detalhe aberto da
  // busca), a conta responde `nao` e a home continua desenhada: e por isso que
  // isto e uma medida de cobertura e nao um limiar novo em `t`.
  if (!aberto) return 0;
  // Carrossel: a folha opaca cobre a tela inteira (ver carFolha). Na SAIDA a
  // home e desenhada sob a folha so nos primeiros quadros: e o desenho dela que
  // diz onde o cartaz do titulo em cena ficou (home_item_focado), e o cartao
  // encolhe ate ele. Desenha-la a saida inteira custava 40-58 ms por quadro na
  // C9 (medido, 01/10): home + folha misturada + cartao.
  if (carro) return !(saindo && carEsperaRect > 0) && carFolha() >= 0.999f;
  { GfxRect r; float opac;
    backdropRect(&r, &opac);
    if (opac < 0.999f) return 0;
    return r.x <= 0.5f && r.y <= 0.5f &&
           r.x + r.w >= NV_TELA_W - 0.5f && r.y + r.h >= NV_TELA_H - 0.5f;
  }
}

// --- tabela "Detalhes do Filme" ---------------------------------------------
//
// Uma linha por campo COM VALOR. Campo vazio nao vira linha com traco: some.
// Essa e a mesma regra que desenhaAvaliacoes ja usa para fonte sem nota, e e o
// que impede a tabela de virar um formulario meio preenchido quando o TMDB nao
// tem o dado.
typedef struct { const char *chave; char valor[168]; } LinhaDet;

// "111" -> "1h51"; "47" -> "47min". A ficha do mockup v2 traz a forma
// COMPACTA de duracao, a mesma da linha de meta do hero.
static void duracaoTexto(int min, char *dst, size_t tam) {
  desc_duracao_min_curta(min, dst, tam);
}

static int montarDetalhes(LinhaDet *o, int max) {
  int n = 0;
  const CatItem *ci = cat_item(idx);

  #define DET_POE(K, S) do {                                   \
    if ((n) < (max) && (S) && (S)[0]) {                        \
      o[n].chave = (K);                                        \
      snprintf(o[n].valor, sizeof o[n].valor, "%s", (S));      \
      n++;                                                     \
    } } while (0)

  // A FICHA do mockup v2: Original, No Brasil, Estreia, Duração, Idioma (na
  // serie, Canal e Episódios no lugar de No Brasil/Duração). A classificacao
  // mora na linha do cabecalho das Notas; pais e status saem — o mockup e
  // explicito sobre o que cada linha diz.
  if (ajustes_det_fonte_antecipada()) {
    int est = FA_NADA, idx = stream_antecipada(&est);
    if (idx >= 0 && est == FA_OK) {
      const Stream *s = stream_item(idx);
      char buf[320] = "";
      if (s) {
        VaiTocar vt = {0};
        vt_descrever(s, &vt);
        vt_nome_amigavel(&vt, buf, sizeof buf);
        if (vt.tamanho[0]) {
          char tmp[sizeof buf];
          snprintf(tmp, sizeof tmp, "%s · %s", buf, vt.tamanho);
          snprintf(buf, sizeof buf, "%s", tmp);
        }
        if (s->provedor[0]) {
          char tmp[sizeof buf];
          snprintf(tmp, sizeof tmp, "%s%s%s", buf, buf[0] ? " · " : "", s->provedor);
          snprintf(buf, sizeof buf, "%s", tmp);
        }
      }
      DET_POE("Fonte preparada", buf[0] ? buf : NULL);
    }
  }
  DET_POE("Original", extras_titulo_original());
  { const char *orig = extras_titulo_original();
    DET_POE("No Brasil", ci && ci->titulo[0] && strcmp(ci->titulo, orig) ? ci->titulo : NULL); }
  if (ehSerie()) {
    // CANAL: a primeira NETWORK da resposta do TMDB (rede e a marca de
    // estudio rede=1); serie sem rede nao ganha linha.
    int i, ne = extras_n_estudios();
    for (i = 0; i < ne; i++)
      if (extras_estudio_rede(i)) { DET_POE("Canal", extras_estudio_nome(i)); break; }
  }
  { char dt[48]; desc_data_extenso(extras_ficha_lancamento(), dt, sizeof dt);
    DET_POE("Estreia", dt); }
  if (!ehSerie()) { char d[32]; duracaoTexto(extras_ficha_duracao(), d, sizeof d);
    DET_POE("Duração", d); }
  if (ehSerie()) {
    int t, eps = 0, temps = extras_n_temporadas();
    for (t = 0; t < temps; t++) eps += extras_n_eps(t);
    if (temps > 0) { char ep[64];
      snprintf(ep, sizeof ep, i18n(temps == 1 ? "%d · %d temporada" : "%d · %d temporadas"), eps, temps);
      DET_POE("Episódios", ep); } }
  if (extras_idioma_original()[0]) DET_POE("Idioma", i18n(ling_nome(extras_idioma_original())));
  // A direcao ja esta no hero ("Direção David Frankel"), como no mockup.
  // Os campos do Wikidata (orcamento, bilheteria...) entram na ficha quando a
  // consulta das frases ja voltou: no mockup e a mesma tabela.
  { int i, nf = seriefrases_n_fatos();
    for (i = 0; i < nf; i++) DET_POE(seriefrases_fato_rotulo(i), seriefrases_fato_valor(i)); }

  #undef DET_POE
  return n;
}

static int nLinhasDetalhe(void) {
  LinhaDet l[NV_DETF_DET_MAXL];
  return montarDetalhes(l, NV_DETF_DET_MAXL);
}

// Altura do CONTEUDO de uma secao (sem o cabecalho). Serve ao empilhamento do
// filme e ao culling. Antes cada numero destes vivia cravado no meio do
// desenho, e uma secao nova herdava a altura do elenco em silencio.
static float secaoAlvo(int r) {
  if (heroSpecAtivo()) return nivel && foco.fileira == r && !rolagemTransitando();
  if (layout_desktop_ativo()) return 1.f;
  // Temporadas continuam acesas enquanto o foco esta nos episodios.
  if (r == SEC_TEMPORADAS && (ajustes_home_layout() == HOME_LAYOUT_MODERNA ||
                              (nivel >= 1 && foco.fileira == SEC_EPISODIOS))) return 1.f;
  return nivel>=1 && foco.fileira!=r ? .42f : 1.f;
}
static int epModerno(void) {
#ifdef NV_DESKTOP_UI
  if (layout_desktop_ativo()) return 0;
#endif
  return ajustes_home_layout() == HOME_LAYOUT_MODERNA;
}
static int epApple(void) {
#ifdef NV_DESKTOP_UI
  if (layout_desktop_ativo()) return 1;
#endif
  return ajustes_home_layout() != HOME_LAYOUT_PADRAO;
}
// 2.1 4A: o CARTAO de episodio e o mesmo na TV em Padrao/Moderna/Dinamica,
// mas os layouts continuam donos das posicoes da pagina. Nao misturar os dois
// testes: epApple/epModerno falam de pagina; epCartao4A fala do cartao.
static int epCartao4A(void) {
#ifdef NV_DESKTOP_UI
  if (layout_desktop_ativo()) return 0;
#endif
  return 1;
}
static float epTempH(void) {
#ifdef NV_DESKTOP_UI
  if (layout_desktop_ativo()) return 48;
#endif
  return epModerno() ? NV_DETP_TEMP_H : 60.0f;
}
static float epCardW(void) {
#ifdef NV_DESKTOP_UI
  if (layout_desktop_ativo()) return (NV_TELA_W-NV_DETP_X-ANC(48)-3*24)/4;
#endif
  return epCartao4A() ? 420.0f : NV_DETP_EP_W;
}
static float epCardH(void) {
#ifdef NV_DESKTOP_UI
  if (layout_desktop_ativo()) return epCardW()*9/16+200;
#endif
  return epCartao4A() ? 414 : NV_DETP_EP_H;   // 4A: miniatura + duas linhas
}
static float epCardPasso(void) {
#ifdef NV_DESKTOP_UI
  if (layout_desktop_ativo()) return epCardW()+24;
#endif
  return epCartao4A() ? 452 : NV_DETP_EP_PASSO;
}
static float epThumbH(void) {
#ifdef NV_DESKTOP_UI
  if (layout_desktop_ativo()) return epCardW()*9/16;
#endif
  return epCartao4A() ? 236.0f : NV_DETP_EP_THUMB_H;
}
static float epAppleExtra(void) { return epCartao4A() ? epCardH() - 414.0f : 0.0f; }
// Bloco das Notas na serie (cabecalho + fileira + vao), que empurra abas e
// elenco; 0 enquanto as notas nao chegaram.
// Topo do cabecalho: fundo dos cartoes de episodio + o vao antes das notas (60,
// o mesmo de vaoAntes).
// O GRAFICO DE TEMPORADAS ("Seu progresso") vem antes das Notas e as empurra.
static float progTopoSerie(void) { return epRowY() + epCardH() + 60.0f; }
static float progBloco(void) {
  return secaoN(SEC_PROGTEMP) > 0 ? alturaSecao(SEC_PROGTEMP) + 60.0f : 0.0f;
}
static float notasTopoSerie(void) { return progTopoSerie() + progBloco(); }
// Fim das Notas (= topo dos Numeros da temporada, que vem logo depois).
static float numerosTopoSerie(void) {
  float y = notasTopoSerie();
  if (secaoN(SEC_NOTAS) > 0)
    y += NV_DETF_CAB_H + NV_DETF_CAB_GAP + alturaSecao(SEC_NOTAS) + NV_DETF_SEC_GAP;
  return y;
}
// Notas + Numeros da temporada empurram abas e elenco juntos.
static float notasBloco(void) {
  float fim;
  if (!ehSerie() || (secaoN(SEC_NOTAS) <= 0 && secaoN(SEC_NUMEROS) <= 0 &&
                     secaoN(SEC_PROGTEMP) <= 0)) return 0.0f;
  fim = numerosTopoSerie();
  if (secaoN(SEC_NUMEROS) > 0) fim += alturaSecao(SEC_NUMEROS) + NV_DETF_SEC_GAP;
  return fim - NV_DETP_G_ABAS - epAppleExtra();
}
static float epExtraAltura(void) { return epAppleExtra() + notasBloco(); }
static float epTempY(void) { return conteudoSec[SEC_TEMPORADAS]; }
static float epRowY(void) { return conteudoSec[SEC_EPISODIOS]; }
static float epAbasY(void) { return (epApple() ? 1758.0f : NV_DETP_ABA_Y) + epExtraAltura() + epDyFone; }
static float epElencoY(void) { return conteudoSec[SEC_ELENCO]; }
static float serieGrupo(int r) {
  static const float glass[] = { NV_DETP_G_TEMP, NV_DETP_G_EP, NV_DETP_G_ABAS, NV_DETP_G_ELENCO };
  static const float apple[] = { 1080.0f, 1194.0f, 1680.0f, 1749.0f };
  return (epApple() ? apple : glass)[r];
}

static float alturaSecao(int r) {
  if (heroSpecAtivo() && r != SEC_TEMPORADAS) return NV_TELA_H;
  switch (r) {
    case SEC_TEMPORADAS: return epTempH();
    case SEC_EPISODIOS:  return epCardH();
    case SEC_ABAS_INFO:  return NV_DETP_ABA_H;
    case SEC_ELENCO:     return NV_DETF_EL_ALT;
    case SEC_TRAILERS:     return NV_DETF_TR_ALT;
    case SEC_RELACIONADOS: return REL_CARD_H + 92.0f;   // cartaz + titulo/ano
    // Um mini card so, qualquer que seja o tamanho da saga.
    case SEC_COLECAO:      return COL_CARD_H;
    // + o cabecalho: sem ele a secao seguinte ("Detalhes do Filme") era
    // empilhada usando so a altura dos cartoes e saia POR CIMA deles.
    case SEC_COMENTARIOS:  return alturaCabComentarios() + COM_CARD_H;
    case SEC_ESTUDIOS:    return EST_CARD_H;
    case SEC_DETALHES:    return ceilf(nLinhasDetalhe()/(detalheRetrato() ? 2.0f : 3.0f))*132;
    // As duas sob demanda: a CHAMADA enquanto ninguem entrou (titulo +
    // procedencia + custo, tres linhas) e a altura MEDIDA no ultimo desenho
    // depois disso.
    // NUMEROS DA TEMPORADA: altura fixa, carregando ou nao (os cartoes dizem
    // o estado por dentro), entao os dados chegam sem deslocar a pagina.
    case SEC_AUD_ARCO:  return serieaud_bloco_altura();
    case SEC_AUD_RADAR:
    case SEC_AUD_DIGITAL: return 0.0f;
    case SEC_FRASES:    return 300;
    case SEC_NOTAS:     return notaAltura();
    case SEC_NOTAS_EP:  return 0.0f;
    case SEC_PROGTEMP: {
      const TgDados *td = tgraf_dados(idx);
      return tgraf_existe(td) ? tgraf_altura_dados(td) : 0.0f;
    }
    case SEC_MUSICAS:   return MUS_H;
  }
  return 0.0f;
}

// A nota que um episodio pode MOSTRAR, ja dentro da preferencia da pessoa:
// IMDb e TMDB passam pelo ajuste de fonte e a reserva de extras fecha quando
// as duas estao desligadas. Todo desenho de nota de episodio (cartao, grafico
// do progresso, resumo) passa por aqui — caminho que le o campo direto mostra
// nota que a pessoa desligou.
static int notaEpVisivelFonte(const CatEp *ep, int *fonteOut) {
  if (!ep) return 0;
  if (ep->notaImdb > 0 && ajustes_nota_episodio(EX_IMDB)) {
    if (fonteOut) *fonteOut = EX_IMDB;
    return ep->notaImdb;
  }
  if (ep->nota > 0 && ajustes_nota_episodio(EX_TMDB)) {
    if (fonteOut) *fonteOut = EX_TMDB;
    return ep->nota;
  }
  // A reserva casa a nota do extras PELO NUMERO do episodio. Passar a coluna
  // para notasCatNota interpretava a posicao do catalogo na enumeracao unida
  // (extras primeiro), e uma ordem ou uma lista diferente punha no cartao a
  // nota de outro episodio.
  // A reserva tambem respeita a preferencia: com as notas de episodio
  // desligadas nas duas fontes o cartao nao mostra nota vinda de lado nenhum —
  // sem a trava, desligar a opcao nao tirava a nota da tela.
  // A trava cobre as TRES fontes: a reserva do extras e Trakt (endpoint
  // seasons do api.trakt.tv), e na configuracao "seguir a linha do titulo" com
  // so Trakt ligada IMDb/TMDB ficam desligadas — sem o EX_TRAKT aqui a reserva
  // morria junto e as notas de episodio sumiam da tela (revisao da ponta
  // 4e7c4b809).
  if (!ajustes_nota_episodio(EX_IMDB) && !ajustes_nota_episodio(EX_TMDB) &&
      !ajustes_nota_episodio(EX_TRAKT)) return 0;
  // A reserva guarda as duas cadeias separadas por episodio (Trakt pura +
  // TMDB). A preferencia escolhe por fonte efetiva: com as duas ligadas manda
  // a do Trakt (a fusao historica); com so uma ligada mostra a dela — mesmo
  // quando as duas fontes tem nota para o mesmo episodio — e nenhuma nota de
  // fonte desligada aparece (revisao da ponta 8c05c2373).
  int et = notasExtraTemp(ep->temporada);
  if (et >= 0) for (int k = 0; k < extras_n_eps(et); k++)
    if (extras_ep_numero(et, k) == ep->episodio) {
      int nt = extras_ep_nota_trakt(et, k), nm = extras_ep_nota_tmdb(et, k);
      if (nt > 0 && ajustes_nota_episodio(EX_TRAKT)) {
        if (fonteOut) *fonteOut = EX_TRAKT;
        return nt;
      }
      if (nm > 0 && ajustes_nota_episodio(EX_TMDB)) {
        if (fonteOut) *fonteOut = EX_TMDB;
        return nm;
      }
      return 0;
    }
  return 0;
}
static int notaEpVisivel(const CatEp *ep) {
  return notaEpVisivelFonte(ep, NULL);
}
static int rolagemNota(int c) {
  return notaEpVisivel(cat_episodio(idx, epAbsoluto(c)));
}

static int rolagemTemNotasEp(void) {
  int t = temporadaEm(temporada);
  epListaAtualizar();
  if ((epLista.notaTmdb && ajustes_nota_episodio(EX_TMDB)) ||
      (epLista.notaImdb && ajustes_nota_episodio(EX_IMDB))) return 1;
  if (!ajustes_nota_episodio(EX_IMDB) && !ajustes_nota_episodio(EX_TMDB) &&
      !ajustes_nota_episodio(EX_TRAKT)) return 0;
  int fonte = notasExtraTemp(t);
  // Mesma trava por entrada do notaEpVisivelFonte: so nota de fonte ligada
  // abre a fileira de Ratings.
  for (int i=0; fonte>=0 && i<extras_n_eps(fonte); i++) {
    int nt = extras_ep_nota_trakt(fonte,i), nm = extras_ep_nota_tmdb(fonte,i);
    if ((nt > 0 && ajustes_nota_episodio(EX_TRAKT)) || (nm > 0 && ajustes_nota_episodio(EX_TMDB))) return 1;
  }
  return 0;
}

static int rolagemNotasBase(void) {
  if (ehSerie() && rolagemTemNotasEp() && secaoN(SEC_EPISODIOS)) return secaoN(SEC_EPISODIOS);
  return notaMedia()->n ? nNotasTiles() : 0;
}

// Depois das notas, as colunas de Ratings percorrem os episódios em Números.
static int rolagemColunaNumeros(int c) { return c - rolagemNotasBase(); }

static int paginaEstilo(void);
static int secaoN(int r) {
  const CatItem *ci = cat_item(idx);
  if (heroSpecAtivo()) {
    switch (r) {
      // O seletor nao some com a temporada vazia: esconder as abas quando a
      // temporada escolhida nao tem episodios listados deixava a pessoa presa
      // nela, sem caminho de volta para uma temporada com episodios.
      // +1: a coluna trailing (lembrete de temporada ou interruptor de
      // spoilers) que o input e o rotuloTemporada ja esperam — sem ela na
      // contagem a coluna existia no codigo mas ninguem alcancava pelo controle.
      case SEC_TEMPORADAS: return ehSerie() && nTemporadasReais() ? nTemporadasReais() + colTemp(0) + 1 : 0;
      case SEC_EPISODIOS: case SEC_PROGTEMP: return ehSerie() ? (int)fminf(epVisiveis(), N_ITENS) : 0;
      // ORBITA sem a secao de notas e sem o menu "Sobre <titulo>" no meio
      // (dono, 17/12/2026: "tira esse dois do orbit"). Vazias, saem do
      // empilhamento e do D-pad.
      case SEC_ABAS_INFO: return paginaEstilo() == PAGINA_ESTILO_ORBITA ? 0 : N_ABAS_ROLAGEM - !ehSerie();
      case SEC_NOTAS: return paginaEstilo() == PAGINA_ESTILO_ORBITA ? 0 : rolagemNotasBase() + secaoN(SEC_NUMEROS);
      case SEC_ELENCO: return ci ? ci->nElenco : 0;
      case SEC_MUSICAS: return mus_faixas(ci ? ci->imdb : "", musTemp());
      default: break;
    }
  }
  switch (r) {
    case SEC_TEMPORADAS:
      // Filme nao tem temporada: a fileira SOME em vez de mostrar abas que nao
      // levam a lugar nenhum. E o que o web faz — a `.series-season-row` so
      // existe no layout de serie.
      if (!ehSerie()) return 0;
      return nTemps() > 0 ? nTemps()+1+1+temLembreteTemporada() : 0;
    case SEC_EPISODIOS: {
      int q = epVisiveis();
      if (q <= 0) return 0;
      return q < N_ITENS ? q : N_ITENS;
    }
    // Uma aba so = barra escondida, como o `tabItems.length > 1` do web.
    // FILME NAO TEM ABAS: a pagina de filme empilha as secoes com cabecalho
    // proprio, entao a barra de abas nao entra. Sem esta guarda o filme ficava
    // com as duas coisas ao mesmo tempo — a barra E os cabecalhos.
    case SEC_ABAS_INFO: {
      if (epModerno()) return 0;
      int n;
      if (!ehSerie()) return 0;
      n = nAbasInfo();
      return n > 1 ? n : 0;
    }
    // A FILEIRA DE BAIXO E A ABA ESCOLHIDA, nao "o elenco". Este slot desenha
    // elenco, cartazes de "Mais como este", cartoes de nota, a colecao ou os
    // comentarios — desenhaSecao troca o conteudo no lugar. Se a contagem
    // continuasse sendo so a do elenco, escolher outra aba deixava a fileira com
    // o numero errado de colunas, e uma guarda no evento BLOQUEAVA descer para
    // ela por completo: dava para mexer nas abas e em mais nada.
    //
    // Sem elenco a secao nao existe — nao ha reserva. O `N_ELENCO` que ficava
    // aqui como padrao enchia a fileira com seis nomes de demonstracao mesmo num
    // titulo que o app nao sabe quem estrela.
    case SEC_ELENCO: {
      int n;
      switch (abaIdDe(abaInfo)) {
        case ABA_AVALIACOES:   n = nAvaliaveis();           break;
        case ABA_RELACIONADOS: n = extras_n_relacionados(); break;
        // O mesmo mini card do filme: uma coluna so, o OK abre a lista.
        case ABA_COLECAO:      n = extras_n_colecao() > 1 ? 1 : 0; break;
        // O cartao de comentario nao se escolhe um a um; o que RECEBE foco sao
        // as duas pilulas do seletor "Série | Episódio". Em filme nao ha
        // episodio: sobra uma coluna so, para o foco poder pousar na fileira e
        // a pagina rolar ate os cartoes.
        case ABA_COMENTARIOS:  n = ehSerie() ? 2 : 1; break;
        default:               n = (ci && ci->nElenco > 0) ? ci->nElenco : 0;
      }
      return n < NV_DETF_EL_MAX ? n : NV_DETF_EL_MAX;
    }
    // Recomendacoes e Detalhes so existem em FILME — na serie o mesmo
    // conteudo vive atras das ABAS. Trailers existem nos dois (#123).
    //
    // Estas duas ultimas eram justamente o que se perdeu ao tirar as abas do
    // filme: os dados sempre estiveram la (o log mostra "coment=8 rel=12"),
    // mas sem aba e sem secao nao havia como chegar neles.
    case SEC_TRAILERS:
      // A FILEIRA do mockup v2 ("trailers e extras"): trailer oficial,
      // trailer 2, bastidores, cena — cada card com o nome e a miniatura que
      // o TMDB devolve. O #417 dizia que no nativo todo cartao tocava o MESMO
      // trailer do titulo e por isso so existia um; a decisao aprovada agora
      // e a fileira inteira (README §2), e o OK de cada card segue passando
      // por trailerFonte(k), que resolve o que de fato toca.
      return extras_n_trailers();
    case SEC_RELACIONADOS: {
      int n;
      n = extras_n_relacionados();
      return n < N_ITENS ? n : N_ITENS;
    }
    // A COLECAO DO FILME NAO TINHA ONDE APARECER (#194). belongs_to_collection
    // so existe em filme, e a aba ABA_COLECAO so vive na barra de abas, que e
    // so da serie (SEC_ABAS_INFO devolve 0 em filme): o pedido saia, o log dizia
    // "colecao ... -> 3" e a pagina nao mostrava nada. Aqui ela e secao propria,
    // como as recomendacoes. UMA coluna: e um mini card so, e o OK abre a
    // lista da saga (desenhaListaColecao). "> 1" pela mesma razao da aba: a
    // colecao inclui o proprio filme, e uma parte so seria ele mesmo.
    case SEC_COLECAO:
      // Nas duas paginas: no filme e a linha do tempo "Do mesmo autor"; na
      // serie e o UNIVERSO (mockup v2, entre elenco e trailers).
      return extras_n_colecao() > 1 ? 1 : 0;
    // MUSICAS: uma coluna (o painel inteiro), so quando a trilha chegou.
    case SEC_MUSICAS:
      return musEstadoAtual(NULL) == MUS_PRONTO ? 1 : 0;
    // Comentario nao se escolhe um a um: UMA coluna, so para o foco pousar e a
    // pagina rolar ate os cartoes.
    // COMENTARIOS EXISTEM NOS DOIS. Na referencia a secao do Trakt fica
    // EMPILHADA abaixo da fileira de elenco tambem na serie — nao e uma aba.
    // Aqui ela so existia em filme, e na serie vivia atras de uma aba que a
    // referencia nao tem; o dono viu isso como "falta a secao do trakt na de
    // series".
    //
    // Colunas: as duas pilulas do seletor "Série | Episódio" na serie; em filme
    // nao ha episodio, entao sobra uma coluna so para o foco pousar.
    case SEC_COMENTARIOS: {
      int nc = nCartoesCom();
      if (nc <= 0 && extras_n_comentarios() <= 0) return 0;
      return nPilulasCom() + nc + 1;
    }
    // Produtoras (filme) e redes+produtoras (serie) vindos do TMDB. Cada logo
    // e uma coluna focavel que abre o browse da entidade — o mesmo caminho das
    // pastas sinteticas TMDB das colecoes.
    case SEC_ESTUDIOS: return extras_n_estudios()<N_ITENS ? extras_n_estudios() : N_ITENS;
    // A tabela e UMA coluna focavel, nao uma por linha: o D-pad desce ate ela,
    // ela rola para a tela e pronto. Zero colunas faria focus_mover PULA-LA
    // (focus.c:25) e a secao viraria inalcancavel — logo, tambem irrolavel.
    case SEC_DETALHES:
      return nLinhasDetalhe() > 0 ? 1 : 0;
    // NUMEROS DA TEMPORADA: UMA COLUNA POR EPISODIO da temporada escolhida
    // (ate o teto de pedidos do modulo, SA_EP_MAX). Esquerda/direita anda pelos
    // episodios e o mesmo episodio fica em foco nos tres cartoes
    // (serieaud_selecionar). A contagem sai de extras.h e nao do modulo de
    // audiencia: ela precisa existir ANTES do primeiro pedido, senao a fileira
    // teria zero colunas, focus_mover pularia por cima dela e o pedido (que sai
    // quando o foco ENTRA) nunca poderia ser disparado.
    //
    // Sem a lista de episodios do Trakt o bloco NAO EXISTE: as notas por
    // episodio e os numeros dos episodios saem todos do
    // `seasons?extended=episodes,full`.
    case SEC_AUD_ARCO: {
      int t = audTemp(), n;
      if (t < 0) {
        n = notasDados()->nTemp ? notasCatNEps(temporada) : 0;
        return n < SA_EP_MAX ? n : SA_EP_MAX;
      }
      int pos = 0, num = extras_temporada_numero(t);
      const NotasSecao *s = notasDados();   // once: it goes through all the seasons itself
      while (pos < s->nTemp && s->tempNum(pos) != num) pos++;
      n = pos < s->nTemp ? s->nEps(pos) : 0;
      return n < SA_EP_MAX ? n : SA_EP_MAX;
    }
    case SEC_AUD_RADAR:
    case SEC_AUD_DIGITAL:
      return 0;
    // UMA COLUNA SO, sempre, e por dois motivos que puxam para o mesmo lado:
    //
    //   as frases sao uma lista VERTICAL (como a aba "Coleção"), entao o que
    //   anda entre elas e cima/baixo tratado em detail_evento, nao a coluna; e
    //
    //   a contagem NAO PODE depender de seriefrases_n(). Ela e 0 antes de
    //   alguem entrar (nada foi pedido) e volta a 0 nos titulos sem pagina no
    //   Wikiquote — que sao a MAIORIA das series (medido: 2 de 12; nos filmes,
    //   11 de 14 tem). Se a contagem caisse a zero depois de carregar, a secao
    //   sumiria DEBAIXO do foco que acabou de entrar nela, que e o pior
    //   desfecho possivel para o D-pad.
    //
    // Entao a secao fica, e quem responde pelo vazio e o desenho: os dois
    // paineis dizem, cada um com a frase do proprio modulo, que a fonte nao tem
    // aquele titulo. Vazio dito e informacao; secao que desaparece e defeito.
    // Ainda assim ela nao existe sem IMDb id: sem ele nao ha o que perguntar
    // nem ao Wikidata nem ao Wikiquote, e a frase de vazio seria sobre uma
    // consulta que nunca aconteceu.
    case SEC_FRASES:
      return ci && ci->imdb[0] && frasesAberta ? seriefrases_n() : 0;
    // Each visible source, summary and personal/social card takes focus.
    case SEC_NOTAS:
      return heroServidor() ? 0 : nNotasTiles();
    // A grade de episodios virou o cartao "Notas por episodio" do bloco acima.
    case SEC_NOTAS_EP:
      return 0;
    // SEU PROGRESSO: uma coluna por temporada do grafico; esquerda/direita
    // anda nelas e OK leva a fileira de episodios para aquela temporada.
    case SEC_PROGTEMP: {
      const TgDados *d;
      if (!ehSerie()) return 0;
      d = tgraf_dados(idx);
      return tgraf_existe(d) ? (d->n < N_ITENS ? d->n : N_ITENS) : 0;
    }
  }
  return 0;
}

// O botao primario e UM SO, e ele TROCA DE ROTULO conforme o estado:
// "Reproduzir" quando nunca foi aberto, "Retomar TxEy" quando ha progresso.
//
// O segundo botao ("Assistir do comeco") voltou pela issue #46: aparece so
// quando ha progresso que o player retomaria — primario "Retomar", secundario
// "do comeco". Sem progresso ele nao existe e a linha fica como antes.
// QUANTOS CIRCULARES, e a resposta depende do tipo. MEDIDO nas duas capturas
// do aparelho: o FILME ("Ma") tem tres — mais, olho de "ja assisti" e trailer —
// e a SERIE ("Lioness") tem DOIS, sem o olho. Faz sentido e nao e descuido da
// referencia: "assistido" numa serie e por episodio, e a lista de episodios
// logo abaixo ja marca isso um a um; um olho no hero teria de significar "a
// serie inteira", que nao e coisa que o Trakt guarde por titulo.
//
// Este arquivo desenhava TRES nos dois casos.
static int temInicio(void) {
  const CatItem *ci = cat_item(idx);
  if (!ci) return 0;
  // O MESMO criterio do player (player.c: retomarPct): progresso guardado
  // abaixo do Percentual assistido (ajustes_cw_concluido, 90 de fabrica). Em serie, so quando o episodio-alvo e o "Retomar" — com um
  // episodio em foco na fileira (origem 1) o primario toca AQUELE episodio e
  // nao ha retomada a desfazer.
  if (!ehSerie()) return ci->progresso > 0 && ci->progresso < ajustes_cw_concluido();
  { int t0 = 0, e0 = 0, de = 0;
    return episodioAlvo(&t0, &e0, &de) && de == 2; }
}
// "RECOMENDAR A UM AMIGO" — hoje uma linha da ilha "Mais opcoes" (detmais.h).
//
// SO EXISTE SE O PACOTE TEM O SERVICO. Sem NUVIO_REC_URL compilada,
// recomenda_ativo() e 0 e o botao nao aparece — a mesma regra do item de menu
// do cartaz e da aba Social, e pelo mesmo motivo: o dono publica builds sem a
// URL, e um circular que so da erro e pior que circular nenhum.
//
// E so em filme e serie, como o item de menu: canal e evento nao tem IMDb
// estavel para o amigo abrir do outro lado.
static int temRecomendar(void) {
  const CatItem *ci = cat_item(idx);
  if (!recomenda_ativo() || !ci || !ci->imdb[0]) return 0;
  return !strcmp(ci->tipo, "movie") || !strcmp(ci->tipo, "series");
}
// O BOTAO "LEMBRAR-ME", e as duas condicoes para ele existir.
//
// SO EM SERIE COM DATA FUTURA. Serie encerrada, cancelada ou sem data
// anunciada nao ganha botao: um "Lembrar-me" que nao tem dia para lembrar e
// exatamente a promessa vazia que este trabalho existe para nao fazer.
//
// E UM CIRCULAR, e o rotulo saiu. Pedido do dono depois de ver a captura da
// pilula: "aqui ser so o relogio e quando tiver ativo ele ficar um verdinho
// bonito". A objecao antiga a um circular era que nao havia glifo proprio —
// deixou de valer quando o despertador entrou no pacote de arte, e ele e o
// unico glifo da linha que se MEXE, entao a 3 m ele e o mais facil de achar, e
// nao o mais dificil.
//
// O ESTADO continua dito em palavra, e nao so em cor: com o botao em foco, a
// linha logo acima dele (a mesma que diz "Proximo episodio T3E9 · em 3 dias")
// passa a dizer o nome e o estado do botao. Ver a nota em desenhaLembrete: este
// app nao tem canal de leitura de tela, e todo circular dele e mudo — esta e a
// unica superficie onde um nome cabia sem empurrar a grade medida no aparelho.
static int temLembrar(void) {
  const CatItem *ci = cat_item(idx);
  if (!ehSerie() || !ci || !ci->imdb[0]) return 0;
  return agenda_pode_lembrar(ci->imdb);
}
static const char *rotuloLembrar(void) {
  const CatItem *ci = cat_item(idx);
  return i18n(ci && agenda_lembrete(ci->imdb) ? "Lembrete ativo" : "Lembrar-me");
}
// Instante em que o dono ligou o lembrete, para o despertador tocar inteiro
// no quadro seguinte ao OK. 0 = nao houve troca nesta sessao.
static Uint32 lembreteEm;
// "TROCAR ARTE" (#142): linha da ilha "Mais opcoes" (detmais.h). So
// filme e serie com id — e o id que guarda a escolha (arteescolha.h), e canal
// e evento nao tem backdrop de fonte nenhuma para escolher.
static int temArte(void) {
  const CatItem *ci = cat_item(idx);
  if (!ci || (!ci->imdb[0] && ci->tmdb <= 0)) return 0;
  return !strcmp(ci->tipo, "movie") || !strcmp(ci->tipo, "series");
}
// "ASSISTIR TRAILER" (#234): a primeira linha da ilha "Mais opcoes". So
// existe quando ha trailer para tocar (fonte conhecida na ordem do ajuste, ou
// um trailer do YouTube onde o navegador e o caminho) — sem fonte o botao some
// em vez de prometer o que nao toca. Independe do "Trailer automatico": com o
// autoplay desligado e justamente quando a pessoa o procura.
static int temTrailer(void) {
  const CatItem *ci = cat_item(idx);
  if (!ci || (strcmp(ci->tipo, "movie") && strcmp(ci->tipo, "series"))) return 0;
#ifdef NV_TRAILERIO
  const int ajuste = trailerfonte_ajuste();
  if ((ajuste == TRF_AUTO || ajuste == TRF_TRAILERIO) &&
      trailerio_id(ci->imdb, ci->tipo)) return 1;
#endif
  if (trailer_suportado() && trailerFonte(0, NULL, 1, NULL, NULL)) return 1;
  return extras_n_trailers() > 0;
}
// "EXPLORAR" (Explorar 2.0): linha da ilha "Mais opcoes". Abre a toca
// do coelho neste titulo (explorar.h); so filme e serie, que sao o que a
// vizinhanca sabe cruzar.
static int temExplorar(void) {
  const CatItem *ci = cat_item(idx);
  if (!ci || !ci->titulo[0]) return 0;
  return !strcmp(ci->tipo, "movie") || !strcmp(ci->tipo, "series");
}
// "ASSISTIR JUNTOS" (Watch Together): o ULTIMO circular, depois do explorar.
// So com o servico social no pacote e a conta ligada (juntos_disponivel), e so
// filme e serie: a sala sincroniza pelo IMDb.
static int temTravar(void) {
  return ehSerie() && travaui_disponivel();
}
static int temJuntos(void) {
  const CatItem *ci = cat_item(idx);
  if (!juntos_disponivel() || !ci || !ci->imdb[0] || strncmp(ci->imdb, "tt", 2)) return 0;
  return !strcmp(ci->tipo, "movie") || !strcmp(ci->tipo, "series");
}
// "MAIS OPCOES" (dono, 06/10/2026: "muitos botoes na pagina de titulos"): o
// trailer, o Explorar, o Trocar arte e o Recomendar sairam da linha e moram
// na ilha do circular "..." (detmais.h), o ULTIMO da linha. Ele so existe
// quando ha ao menos uma delas — senao seria um botao que abre nada.
static int paginaObra(CatItem *saida);
static void maisDisponiveis(int d[DMAIS_N]) {
  const CatItem *cm = cat_item(idx);
  int tv = !detalheRetrato();
  // Mark/Unmark: o estado da OBRA da pagina (a mesma copia que a escolha usa),
  // nao o do slot relido — o filme homonimo nao decide a linha da serie.
  CatItem obra;
  const CatItem *cv = paginaObra(&obra) ? &obra : cm;
  memset(d, 0, sizeof(int) * DMAIS_N);
  d[DMAIS_VISTO] = tv && cv && !cat_visto(cv);
  d[DMAIS_VISTO_SAI] = tv && cv && cat_visto(cv);
  d[DMAIS_NOTA] = tv && cm;
  d[DMAIS_TRAILER] = temTrailer();
  d[DMAIS_EXPLORAR] = temExplorar();
  d[DMAIS_ARTE] = temArte();
  d[DMAIS_RECOMENDAR] = temRecomendar();
  const CatItem *ci = cat_item(idx);
  int rw = ci && ehSerie() && ci->imdb[0];
  d[DMAIS_REWATCH] = rw && !rewatch_ativa(ci->imdb);
  d[DMAIS_REWATCH_FIM] = rw && rewatch_ativa(ci->imdb);
  const char *sin = sinopseDe(idx);
  d[DMAIS_SINOPSE] = sin && sin[0];
  d[DMAIS_INICIO] = !detalheRetrato() && temInicio();
  d[DMAIS_LEMBRAR] = !detalheRetrato() && temLembrar();
  d[DMAIS_JUNTOS] = !detalheRetrato() && temJuntos();
  d[DMAIS_TRAVAR] = !detalheRetrato() && temTravar();
  { const CqTrilha *ts[1];
    d[DMAIS_TRILHA] = ci && cqd_trilhas_de(ci->imdb, ci->tipo, ts, 1) > 0; }
  d[DMAIS_RESENHA_CELULAR] = ci && ci->imdb[0] && companion_disponivel();
  // Sense/Farol continua disponivel na composicao; o hero [spec] apenas
  // reorganiza as acoes estruturais do titulo.
  { int ativo = perfis_ativo ? perfis_ativo() : 0;
    int podeGosto = ci && ci->imdb[0] &&
      (farolsinal_recomendar && farolsinal_recomendar()) &&
      !(perfil_ajustes_travados && perfil_ajustes_travados(ativo));
    d[DMAIS_COMPARAR] = (ci && ci->imdb[0] && farolcompara_abrir_titulos != NULL) ? 1 : 0;
    d[DMAIS_MAIS_ASSIM] = podeGosto ? 1 : 0;
    d[DMAIS_NAO_PARA_MIM] = podeGosto ? 1 : 0; }
  // HERO [spec] (Fluxo 02, YZKiZ): Sources e Add to a list abrem a ilha; o
  // Trailer e o Rate viraram circulares da linha e saem dela. Page style
  // espera a rota do Lote 5 (fica indisponivel ate la).
  if (heroSpecAtivo()) {
    d[DMAIS_FONTES] = cm != NULL;
    for (int p = 0; p < 3; p++) d[DMAIS_PLEX + p] = cm != NULL && (servidoresDisponiveis & (1 << p));
    // CB-22 (qIBtq): Assistir Juntos ja e um circular da linha (16/12).
    if (estiloVitrine()) d[DMAIS_JUNTOS] = 0;
    { CatItem ob;
      d[DMAIS_LISTA] = paginaObra(&ob) && ctx_listas_disponivel_item(&ob); }
    d[DMAIS_TRAILER] = 0;
    d[DMAIS_NOTA] = 0;
    // Lote 5 (P-01): a linha "Page style" passa a existir — e o atalho do
    // menu para a mesma escolha de Settings › Appearance › Title page.
    d[DMAIS_ESTILO] = 1;
    // Sense/Farol: o comparativo de gosto sai do menu da prancha (NLM7t) —
    // "More like this" e o Explorar, nao o Compare do Farol.
    d[DMAIS_COMPARAR] = 0;
    // Cinema B: o menu nao repete o que a tela ja mostra. Assistido tem botao
    // na mesma linha; a sinopse so entra quando o hero a cortou.
    if (estiloVitrine()) {
      d[DMAIS_VISTO] = d[DMAIS_VISTO_SAI] = 0;
      if (!dethero_sinopse_cortada()) d[DMAIS_SINOPSE] = 0;
      // "Mais assim" e "Nao e pra mim" sao as reacoes do botao Avaliar; a
      // resenha pelo celular esta em "Escrever resenha" na secao de resenhas,
      // que so existe quando ja ha alguma.
      d[DMAIS_MAIS_ASSIM] = d[DMAIS_NAO_PARA_MIM] = 0;
      if (extras_n_comentarios() > 0) d[DMAIS_RESENHA_CELULAR] = 0;
    }
  }
}
static int temMais(void) {
  int d[DMAIS_N], i;
  maisDisponiveis(d);
  for (i = 0; i < DMAIS_N; i++) if (d[i]) return 1;
  return 0;
}
static int heroSpecLinha(int *v);
static int nBotoesTodos(void) {
  // HERO [spec]: Continue · Save · Mark as watched · Trailer · Rate · More.
  if (heroSpecAtivo()) { int v[8]; return heroSpecLinha(v); }
#ifdef NV_DESKTOP_UI
  if (layout_desktop_ativo()) return 2 + temTrailer() + (temMais() ? 1 : 0);
#endif
  if (!detalheRetrato()) return 2 + (temMais() ? 1 + (maisAcoes ? 1 + temJuntos() : 0) : 0);
  return (ehSerie() ? 3 : 4) + (temInicio() ? 1 : 0) + (temLembrar() ? 1 : 0)
         + (temMais() ? 1 : 0) + (temJuntos() ? 1 : 0) + (temTravar() ? 1 : 0);
}

// O hero das capsulas de servidor vale so fora da TV (Mobile e layout de
// computador). Na TV o titulo que esta no Plex/Jellyfin/Emby usa o MESMO hero
// [spec] dos outros: a disponibilidade vai no fim da meta (dethero.h,
// `servidores`) e as fontes de cada servidor no "..." (DMAIS_PLEX..DMAIS_EMBY).
static int heroServidor(void) {
  if (!servidoresDisponiveis || detalheRetrato() || carro) return 0;
#ifdef NV_TOUCH_UI
  if (layout_modo_mobile()) return 1;
#endif
  return layout_desktop_ativo();
}
// O HERO [spec] DO FLUXO 02 (dethero.h), por MODO explicito: so a interface de
// TV (nunca a Mobile, nem em paisagem com NV_TOUCH_UI, nem o layout de Mac). Aberta pelo cartaz da Home Dinamica (carrossel), a
// pagina vira o hero [spec] assim que o cartao esticou para a tela cheia
// (carCheia): o cartao da fileira continua o do carrossel.
static int heroSpecAtivo(void) {
#ifdef NV_TOUCH_UI
  if (layout_modo_mobile()) return 0;
#endif
  // CINEMA B (CB-23): no estilo Vitrine o cartao do carrossel ja e o Hero
  // (a coluna dentro da janela, 120 = DHV_X); o ajuste e lido direto porque paginaEstilo()
  // depende desta funcao.
  return !detalheRetrato() && !layout_desktop_ativo() &&
         (!carro || carCheia || ajustes_pagina_estilo() == PAGINA_ESTILO_VITRINE);
}
// OS ESTILOS DE PAGINA (Fluxo 02, Lote 5 · P-01 Kfdu2): Orbit (0) e a base —
// tudo nela ja existe. Tabs (1), Stage (2) e Showcase (3) entram so com o que
// difere do A: a cadeia de Back, o cartaz da arte e o primeiro foco. A opcao
// vem do perfil (Settings › Page style, "paginaEstiloLocal") e so se aplica
// a pagina de TV [spec]; fora dela o valor e ignorado.
static int paginaEstilo(void) {
  if (!heroSpecAtivo()) return PAGINA_ESTILO_ORBITA;
  int v = ajustes_pagina_estilo();
  return v >= PAGINA_ESTILO_TABS && v <= PAGINA_ESTILO_VITRINE ? v : PAGINA_ESTILO_ORBITA;
}
// Stage: o palco emoldurado na tela (iqYfG — margens de 48/96, cantos da arte
// redondos; a interface senta dentro da moldura a partir de x 160).
static int estiloPalco(void) { return paginaEstilo() == PAGINA_ESTILO_PALCO; }
static int estiloTabs(void) { return paginaEstilo() == PAGINA_ESTILO_TABS; }
static int estiloVitrine(void) { return paginaEstilo() == PAGINA_ESTILO_VITRINE; }
static int rolagemTransitando(void) { return rolagemDoHero && rolagemEntrada < .99f; }

static int acoesAgrupadas(void) {
  return 0;
}

static int nBotoes(void) {
  return acoesAgrupadas() && !maisAcoes ? 2 + (temInicio() ? 1 : 0) : nBotoesTodos();
}

// Que ACAO esta na posicao `n` da linha. As acoes tem numeros fixos (0
// primario, 1 lista, 2 assistido, 3 fontes, 4 inicio) porque detail_evento
// decide por eles; o que muda com o tipo e quais posicoes existem. Sem esta
// traducao, na serie o segundo circular (que e o de fontes) dispararia
// "marcar assistido". Quando temInicio, a posicao 1 e o secundario de texto
// e os circulares escorregam um para a direita.
enum { ACAO_PRIMARIO = 0, ACAO_LISTA = 1, ACAO_ASSISTIDO = 2, ACAO_FONTES = 3,
       ACAO_INICIO = 4, ACAO_RECOMENDAR = 5, ACAO_LEMBRAR = 6, ACAO_ARTE = 7,
       ACAO_TRAILER = 8, ACAO_EXPLORAR = 9, ACAO_MAIS = 10, ACAO_JUNTOS = 11, ACAO_NOTA = 12,
       ACAO_TRAVAR = 13 };
static int acaoEm(int n) {
  if (n == 0) return ACAO_PRIMARIO;
  if (heroSpecAtivo()) {
    int v[8], k = heroSpecLinha(v);
    return n >= 0 && n < k ? v[n] : ACAO_MAIS;
  }
#ifdef NV_DESKTOP_UI
  if (layout_desktop_ativo()) {
    if (temTrailer()) { if (n==1) return ACAO_TRAILER; n--; }
    return n==1 ? ACAO_LISTA : ACAO_MAIS;
  }
#endif
  if (!detalheRetrato()) {
    if (n == 1) return ACAO_LISTA;
    if (maisAcoes && n == 2) return ACAO_NOTA;
    if (maisAcoes && temJuntos() && n == 3) return ACAO_JUNTOS;
    return ACAO_MAIS;
  }
  if (temInicio()) {
    if (n == 1) return ACAO_INICIO;
    n--;
  }
  if (acoesAgrupadas() && n > 0) {
    if (n == 1) return ACAO_LISTA;
    n--;
  }
  // O "Lembrar-me" e o SEGUNDO botao de texto, e o desconto vem antes da conta
  // dos circulares — pela mesma razao que o de temInicio: sem ele a posicao de
  // um circular escorregaria e o OK dispararia a acao do vizinho.
  if (temLembrar()) {
    if (n == 1) return ACAO_LEMBRAR;
    n--;
  }
  if (acoesAgrupadas() && n > 0) n++; // skip the list action already used as group anchor
  if (temTravar() && n == (ehSerie() ? 3 : 4) + (temMais() ? 1 : 0) + (temJuntos() ? 1 : 0))
    return ACAO_TRAVAR;
  if (temJuntos() && n == (ehSerie() ? 3 : 4) + (temMais() ? 1 : 0)) return ACAO_JUNTOS;
  // O "..." E O ULTIMO DA LINHA e a conferencia vem ANTES do salto da serie:
  // com 3 circulares numa serie, a ultima posicao e n == 3, e a regra de
  // baixo devolveria 4 — que e ACAO_INICIO, o botao de texto.
  if (temMais() && n == (ehSerie() ? 3 : 4)) return ACAO_MAIS;
  if (n >= 2 && ehSerie()) return n + 1;   // serie pula o olho
  return n;
}

// Toca o trailer `k` em TELA CHEIA (o OK numa miniatura da fileira e o botao
// "Assistir trailer" da linha de acoes passam por aqui). Voltar fecha o trailer
// (trailer_evento) e a pagina continua com o mesmo foco.
// O trailer da sessao em tela cheia (indice em extras): a moldura ZnzeM diz
// qual e ("Trailer k of n" e o nome), nao sempre o primeiro.
// O QUE A TELA CHEIA TOCA DE FATO (a moldura ZnzeM): publicado em trailer.c
// (trailer_definir_fonte). So quando a fonte e o proprio video do cartao k (o
// YouTube do cartao, no .wgt) o "Trailer k of n" vale; IMDb e Apple resolvem o
// trailer pelo TITULO, seja qual for o cartao.
static char trailerCheioNome[96];
static void trailerCheioFonte(int fonte, int k) {
  const CatItem *ci = cat_item(idx);
  const char *nome = NULL;
  if (fonte == TRF_YOUTUBE && k >= 0 && k < extras_n_trailers()) nome = extras_trailer_nome(k);
  else if (fonte == TRF_IMDB && ci && ci->imdb[0]) (void)trailerimdb_url(ci->imdb, &nome);
  trailer_definir_fonte(fonte, nome, fonte == TRF_YOUTUBE ? k : -1);
}
#ifdef NV_TPK
// #1334: o nome no botao vem do video do TMDB. No OK, prefira esse
// mesmo id quando ha como toca-lo no idioma pedido.
static int trailerPrefereCartao(int k) {
  return trailerfonte_ajuste() == TRF_AUTO && extras_trailer_idioma_preferido(k) > 0 &&
         extras_trailer_yt(k)[0];
}
#endif
static int tocarTrailerCheioSom(int k, int som) {
#ifndef __EMSCRIPTEN__
  int ignorarCartao = 0;
#endif
#ifdef NV_TPK
  ignorarCartao = trailerYoutubeIgnoraCartao;
  trailerYoutubeIgnoraCartao = 0;
  if (!ignorarCartao) {
    trailerYoutubePendente = 0;
    trailerYoutubePedido = 0;
    trailerYoutubeFallbackK = -1;
    trailerYoutubeFallbackCiclo = 0;
    trailerYoutubeSom = 0;
  }
  const int preferido = trailerPrefereCartao(k);
  const int local = trailerfonte_yt_local();
  // O OK no video localizado pede som mesmo com a previa automatica muda.
  if (preferido && local) som = 1;
  if (preferido && !local && !ignorarCartao && extras_tpk_youtube_disponivel()) {
    if (!extras_tpk_youtube_resultado_disponivel()) {
      extras_trailer_abrir(k);
      trailer_fechar();
      trailerTentado = 1;
      trailerCartaoPend = -1;
      return 1;
    }
    int pedido = trailerYoutubeNovoPedido();
    trailerYoutubePendente = 1;
    trailerYoutubePedido = pedido;
    trailerYoutubeK = k;
    trailerYoutubeCiclo = ciclo;
    trailerYoutubeSom = som;
    if (extras_tpk_youtube_abrir_trailer(k, pedido)) {
      trailer_fechar();
      trailerTentado = 1;
      trailerCartaoPend = -1;
      return 1;
    }
    trailerYoutubePendente = 0;
    trailerYoutubePedido = 0;
    trailerYoutubeSom = 0;
  }
#endif
#ifndef __EMSCRIPTEN__
  // Specific trailer card k > 0 in SEC_TRAILERS: play that card's YouTube video
  // directly via the local Vetro resolver when active, rather than title trailer 0.
  if (k > 0 && trailer_suportado() && trailerfonte_yt_local() &&
      k < extras_n_trailers() && extras_trailer_yt(k)[0]) {
    GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
    if (trailer_abrir_yt_local(k, tela, som)) {
      trailerTentado = 1;
      trailerCartaoPend = ignorarCartao ? -1 : k;
      (void)trailer_sem_fonte();
      return 1;
    }
  }
#endif
#ifdef NV_TRAILERIO
  const int ajuste = trailerfonte_ajuste();
  if (ajuste == TRF_AUTO || ajuste == TRF_TRAILERIO) {
    const CatItem *ci = cat_item(idx);
    if (ci && trailerio_id(ci->imdb, ci->tipo)) {
      GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
      if (trailer_abrir_trailerio(ci->imdb, ci->tipo, tela, som, ajuste == TRF_AUTO)) {
        trailerTentado = 1;   // a fonte efetiva sai de trailer.c quando o video abrir
        trailerCartaoPend = ajuste == TRF_AUTO && !ignorarCartao ? k : -1;   // "Trailerio" alone never falls to YouTube
        (void)trailer_sem_fonte();
        return 1;
      }
    }
  }
#endif
  int qual = 0;
  int ytTipo = TRYT_TIPO_DESCONHECIDO;
  int aguardando = 0;
  const char *u = trailer_suportado() ? trailerFonte(k, &qual, 1, &ytTipo, &aguardando) : NULL;
  if (u) {
    GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
#ifndef __EMSCRIPTEN__
    video_definir_cabecalhos(NULL);
    video_definir_dv(0);
    video_definir_mp4(qual == TRF_IMDB ||
                      (qual == TRF_YOUTUBE && ytTipo == TRYT_TIPO_MP4));
#endif
    trailer_abrir(u, tela, som, 1);
    trailerCheioFonte(qual, k);
#ifdef __EMSCRIPTEN__
    trailerEtapa = qual;
    trailerDublado = qual == TRF_YOUTUBE;
    trailerEtapaCheia = 1;
    trailerPrazo = SDL_GetTicks() + NV_TRAILER_PREPARA_MS;
#endif
    return 1;
  }
#ifdef __EMSCRIPTEN__
  // SAMSUNG: NUNCA o navegador (#136). O window.open do wgt trocava a
  // pagina do proprio app pelo youtube.com/watch — tocava, mas sem Voltar
  // para o Nuvio. Sem fonte na ordem do ajuste (ex.: "IMDb" fixo e o
  // titulo sem IMDb), o cartao focado ainda e um video do YouTube: toca
  // AQUI, em tela cheia, e o Voltar fecha (trailer_evento).
  else if (trailer_suportado() && k < extras_n_trailers() &&
           extras_trailer_yt(k)[0]) {
    GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
    trailerEtapa = 0; trailerPrazo = 0;
    trailer_abrir(extras_trailer_yt(k), tela, ajustes_trailer_som(), 1);
    trailerCheioFonte(TRF_YOUTUBE, k);
    return 1;
  }
#else
  else if (trailer_suportado() && trailerfonte_yt_local() &&
           k >= 0 && k < extras_n_trailers() && extras_trailer_yt(k)[0]) {
    GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
    if (trailer_abrir_yt_local(k, tela, som)) {
      trailerTentado = 1;
      trailerCartaoPend = k;
      (void)trailer_sem_fonte();
      return 1;
    } else {
      if (!ignorarCartao) extras_trailer_abrir(k);
    }
  }
  else if (!ignorarCartao) extras_trailer_abrir(k);
#endif
  return aguardando ? -1 : 0;
}
static int tocarTrailerCheio(int k) {
  return tocarTrailerCheioSom(k, ajustes_trailer_som());
}

#ifdef NV_TPK
static void trailerYoutubeFallbackAtualizar(void) {
  int k = trailerYoutubeFallbackK;
  if (k < 0) return;
  if (!aberto || saindo || trailerYoutubeFallbackCiclo != ciclo) {
    trailerYoutubeFallbackK = -1;
    trailerYoutubeFallbackCiclo = 0;
    return;
  }
  trailerYoutubeIgnoraCartao = 1;
  if (tocarTrailerCheioSom(k, trailerYoutubeSom) != -1) {
    trailerYoutubeFallbackK = -1;
    trailerYoutubeFallbackCiclo = 0;
    trailerYoutubeSom = 0;
  }
}

static void trailerYoutubeAtualizar(void) {
  int accepted = 0;
  if (trailerYoutubePendente) {
    int pedido = trailerYoutubePedido;
    if (!aberto || saindo || trailerYoutubeCiclo != ciclo) {
      (void)extras_tpk_youtube_resultado(pedido, &accepted);
      trailerYoutubePendente = 0;
      trailerYoutubePedido = 0;
    } else if (extras_tpk_youtube_resultado(pedido, &accepted)) {
      int k = trailerYoutubeK;
      trailerYoutubePendente = 0;
      trailerYoutubePedido = 0;
      if (!accepted) {
        trailerYoutubeFallbackK = k;
        trailerYoutubeFallbackCiclo = ciclo;
      } else trailerYoutubeSom = 0;
    }
  }
  trailerYoutubeFallbackAtualizar();
}
#endif

#ifdef __EMSCRIPTEN__
static void trailerEscada(Uint32 agora, int topo) {
  // O PRAZO. Tocou: o prazo morre (buffering depois de `playing` nao e
  // falha). Nao tocou a tempo, ou o elemento deu erro (trailer_atualizar
  // ja fechou e marcou trailer_falhou): loga e passa para a PROXIMA fonte da
  // ordem do ajuste que tem trailer — em Automatico, Apple -> IMDb ->
  // YouTube (o erro 153 do embed chega como -3 e anda na hora, #136); com
  // uma fonte fixa nao ha proxima e fica a arte. Tela cheia (trailerEtapaCheia)
  // entra tambem, fora do topo, e reabre em tela cheia.
  // trailerEtapa: 0 nada, TRF_* a fonte aberta, -1 acabou.
  if (trailerEtapa > 0) {
    int venceu = trailer_aberto() && (trailerEtapaCheia || !trailer_cheia()) && !trailer_tocando() &&
                 trailerPrazo && (Sint32)(agora - trailerPrazo) >= 0;
    int errou = !trailer_aberto() && trailer_falhou();
    if (trailer_aberto() && trailer_tocando()) trailerPrazo = 0;
    if ((venceu || errou) && (topo || trailerEtapaCheia)) {
      // A PROXIMA DA ORDEM QUE TEM TRAILER: Apple -> IMDb -> YouTube na
      // Samsung (#136). Uma fonte da ordem sem trailer para o titulo e
      // pulada, nao encerra a fila.
      int (*depois)(int, int, int) = trailerDublado ? trailerfonte_depois_dublado : trailerfonte_depois;
      int prox = depois(trailerfonte_ajuste(), trailerfonte_tizen(), trailerEtapa);
      const char *seg = NULL;
      while (prox && !(seg = trailerUrlDaFonte(prox)))
        prox = depois(trailerfonte_ajuste(), trailerfonte_tizen(), prox);
      printf("[trailer] detalhe: %s %d ms (%s, estado %d), %s%s\n",
             errou ? "erro em" : "sem playing em", NV_TRAILER_PREPARA_MS,
             trailerfonte_nome(trailerEtapa), trailer_estado(),
             seg ? "tenta " : "fica a arte", seg ? trailerfonte_nome(prox) : "");
      fflush(stdout);
      if (trailer_aberto()) trailer_fechar();
      if (seg) {
        GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
        trailer_abrir(seg, tela, ajustes_trailer_som(), trailerEtapaCheia);
        trailerCheioFonte(prox, 0);
        trailerEtapa = prox;
        trailerPrazo = agora + NV_TRAILER_PREPARA_MS;
      } else { trailerEtapa = -1; trailerPrazo = 0; }
    } else if (!trailer_aberto() && !errou) {
      trailerEtapa = 0; trailerPrazo = 0;   // fechou por fim ou por navegacao
    }
  }
}
#endif

// ---- segurar OK numa lista da pagina (ctxlista.h) -------------------------
// A celula em foco aceita o menu? Filmografia e saga: sempre que ha obra (o
// titulo fora do catalogo e pedido e o menu abre quando ele chega).
// Recomendacoes: a fileira com o foco nela.
static int listaAceitaMenu(void) {
  if (colListaAberta)
    return colListaFoco >= 0 && colListaFoco < extras_n_colecao() &&
           extras_colecao_tmdb(colListaFoco) > 0;
  if (pessoaAberta)
    return pessoaFoco >= 0 && pessoaFoco < pessoa_n_creditos() &&
           (pessoa_credito_imdb(pessoaFoco)[0] || pessoa_credito_tmdb(pessoaFoco) > 0);
  return nivel >= 1 && foco.fileira == SEC_RELACIONADOS && !focoAmigos &&
         foco.coluna >= 0 && foco.coluna < extras_n_relacionados() &&
         extras_relacionado_imdb(foco.coluna)[0];
}

// 1 se o menu abriu ou foi pedido (abre quando o titulo chegar).
static int menuNaLista(void) {
  if (colListaAberta) {
    long t = extras_colecao_tmdb(colListaFoco);
    int idx = ctxlista_indice(NULL, t);
    if (idx >= 0) return ctxlista_abrir(idx, colFocoRect, colFocoArte);
    return ctxlista_pedir(NULL, t, "movie", extras_colecao_titulo(colListaFoco),
                          extras_colecao_ano(colListaFoco),
                          extras_colecao_poster(colListaFoco), colFocoRect, colFocoArte);
  }
  if (pessoaAberta) {
    const char *id = pessoa_credito_imdb(pessoaFoco);
    long t = pessoa_credito_tmdb(pessoaFoco);
    int idx = ctxlista_indice(id, t);
    if (idx >= 0) return ctxlista_abrir(idx, pesFocoRect, pesFocoArte);
    return ctxlista_pedir(id, t, pessoa_credito_tipo(pessoaFoco),
                          pessoa_credito_titulo(pessoaFoco), pessoa_credito_ano(pessoaFoco),
                          pessoa_credito_poster(pessoaFoco), pesFocoRect, pesFocoArte);
  }
  { const char *id = extras_relacionado_imdb(foco.coluna);
    long t = !strncmp(id, "tmdb:", 5) ? atol(id + 5) : 0;
    int idx = ctxlista_indice(id, t);
    if (idx >= 0) return ctxlista_abrir(idx, relFocoRect, relFocoArte);
    return ctxlista_pedir(t > 0 ? "" : id, t, ehSerie() ? (t > 0 ? "tv" : "series") : "movie",
                          extras_relacionado_titulo(foco.coluna),
                          extras_relacionado_ano(foco.coluna),
                          extras_relacionado_poster(foco.coluna), relFocoRect, relFocoArte);
  }
}

// O OK numa obra da filmografia (toque curto): abre o titulo.
static void abrirCredito(void) {
  // Abre o titulo, quando ele for um dos que o catalogo ja tem meta.
  // Quem troca de fato e o roteador (app.c) — daqui so sai o pedido.
  //
  // Keep the person page visible until the router opens the title.
  const char *id = pessoa_credito_imdb(pessoaFoco);
  int alvo = id[0] ? cat_indice_por_imdb(id) : -1;
  creditotoca_limpar(&tocaCredito);   // outro pedido: a intencao do anterior cai
  if (alvo >= 0) { pedAbrir = alvo; }
  // Nao esta no catalogo: busca o meta e abre quando chegar. Quem
  // termina o trabalho e o roteador, que ja acompanha o resultado.
  // O credito quase nunca traz imdb_id, entao o caminho normal e pelo
  // id do TMDB.
  else if (id[0]) {
    desc_pedir_titulo_semente(id, 0, pessoa_credito_tipo(pessoaFoco),
                              pessoa_credito_titulo(pessoaFoco), pessoa_credito_ano(pessoaFoco),
                              pessoa_credito_poster(pessoaFoco));
  }
  else if (pessoa_credito_tmdb(pessoaFoco) > 0) {
    desc_pedir_titulo_semente("", pessoa_credito_tmdb(pessoaFoco),
                              pessoa_credito_tipo(pessoaFoco),
                              pessoa_credito_titulo(pessoaFoco), pessoa_credito_ano(pessoaFoco),
                              pessoa_credito_poster(pessoaFoco));
  }
}

// ---- HERO [spec] DO FLUXO 02 · LOTE 1 (dethero.h) -------------------------
// Onde cada acao ficou no ultimo quadro (ancora do Rate e do More, toque).
static DetHeroSaida heroSpecSaida;
static int heroSpecAcao(int acao) {
  switch (acao) {
    case ACAO_LISTA:     return DET_HERO_SALVAR;
    case ACAO_ASSISTIDO: return DET_HERO_ASSISTIDO;
    case ACAO_TRAILER:   return DET_HERO_TRAILER;
    case ACAO_JUNTOS:    return DET_HERO_JUNTOS;
    case ACAO_NOTA:      return DET_HERO_NOTA;
    case ACAO_MAIS:      return DET_HERO_MAIS;
  }
  return DET_HERO_CONTINUAR;
}
// O episodio do primario (serie). 0 no filme ou sem episodio conhecido.
static int heroSpecEpisodio(int *t, int *e) {
  int de = 0;
  *t = *e = 0;
  // T0 e a temporada de especiais: vale como qualquer outra (episodios.c).
  if (!ehSerie() || !episodioAlvo(t, e, &de) || *t < 0 || *e <= 0) { *t = *e = 0; return 0; }
  return 1;
}
// A LINHA DO HERO [spec], na ordem da prancha. Mark e Rate de SERIE so existem
// com um episodio valido: sem ele (episodios ainda chegando) gravariam no
// titulo e na nota da serie. Filme: sempre (o alvo e o titulo).
static int heroSpecLinha(int *v) {
  int n = 0, t, e, alvo = !ehSerie() || heroSpecEpisodio(&t, &e);
  v[n++] = ACAO_PRIMARIO;
  v[n++] = ACAO_LISTA;
  if (alvo) v[n++] = ACAO_ASSISTIDO;
  // CINEMA B (pendencia 17, 16/12/2026): Assistir Juntos no lugar do Trailer,
  // so com a conta social ligada; sem ela a linha fica com quatro acoes. O
  // trailer mora na secao Trailers.
  if (estiloVitrine()) { if (temJuntos()) v[n++] = ACAO_JUNTOS; }
  else if (temTrailer()) v[n++] = ACAO_TRAILER;
  // Rate existe sempre: com episodio elegivel mira o episodio; sem ele mira a
  // serie (filme mira o filme). Nao ha controle separado para a serie quando
  // ha episodio — o alvo e um so por desenho do dono do lote.
  v[n++] = ACAO_NOTA;
  if (temMais()) v[n++] = ACAO_MAIS;
  return n;
}
// "S2:E2" no idioma da UI (a chave "%s T%d:E%d" com o prefixo vazio).
static void heroSpecEpRotulo(char *dst, size_t n, int t, int e) {
  char tmp[48];
  const char *p = tmp;
  snprintf(tmp, sizeof tmp, i18n("%s T%d:E%d"), "", t, e);
  while (*p == ' ') p++;
  snprintf(dst, n, "%s", p);
}
// Ha ponto salvo (retomada em andamento) no titulo aberto.
// O PONTO QUE O PLAYER RETOMARIA (player.c, retomarPct), no episodio que o
// primario toca: filme, o progresso abaixo do Percentual assistido
// (ajustes_cw_concluido); serie, o do catalogo SO para o mesmo episodio, ou o
// parcial da reassistida (rewatch_parcial_de) quando ela esta ativa. % (0 =
// do inicio); t/e = o episodio (0/0 no filme).
static int heroSpecRetomadaPct(int *t, int *e) {
  const CatItem *ci = cat_item(idx);
  int tt = 0, ee = 0, de = 0, conc = ajustes_cw_concluido();
  if (t) *t = 0;
  if (e) *e = 0;
  if (!ci || !ci->imdb[0]) return 0;
  if (!ehSerie()) return ci->progresso > 0 && ci->progresso < conc ? ci->progresso : 0;
  if (!episodioAlvo(&tt, &ee, &de) || tt < 0 || ee <= 0) return 0;
  if (t) *t = tt;
  if (e) *e = ee;
  if (rewatch_ativa(ci->imdb)) {
    int rt = 0, re = 0, rp = 0;
    // O criterio de ENTRADA do player (player.c: rewatch_parcial_de no mesmo
    // episodio, sem teto): o hero oferece o mesmo ponto que o player retoma.
    return rewatch_parcial_de(ci->imdb, &rt, &re, &rp) && rt == tt && re == ee && rp > 0 ? rp : 0;
  }
  return ci->progresso > 0 && ci->progresso < conc && ci->temporada == tt && ci->episodio == ee ? ci->progresso : 0;
}
static int heroSpecPontoSalvo(void) { return heroSpecRetomadaPct(NULL, NULL) > 0; }
// O pedido da confirmacao de Start over (vcR3S), consumido UMA vez por quadro:
// teclado, toque e clique chegam aqui igual. So age se o alvo que a
// confirmacao apresentou ainda e o do primario (titulo e episodio).
// O ALVO TRAVADO do pedido de reproducao da confirmacao (Start over/Resume):
// titulo, episodio e ciclo da pagina, ate a abertura do player (app.c), como o
// episodio travado da rota de Sources (pedFontesT/E).
// O TIPO vai junto do IMDb: o filme homonimo republicado no slot entre o OK e
// o roteador nao e a obra do pedido (detail_ancorar_obra resolve ou descarta).
static char pedAlvoImdb[64], pedAlvoTipo[16];
static int pedAlvoT, pedAlvoE, pedAlvoTem, pedAlvoOrbita;
static unsigned pedAlvoCiclo;
// A OBRA DA CONFIRMACAO, fixada NA ABERTURA dela (o gesto em "Play from the
// beginning"): id, tipo normalizado (a obra da pagina, paginaObra), T/E e o
// ciclo da pagina. O pedido leva ESTA identidade ate a entrega: o slot relido
// no quadro do KEYUP pode ja ser outra copia de mesmo id (o "show" homonimo no
// lugar do filme realocado), e o tipo dele nao vale.
static struct { int tem, t, e, orbita; unsigned ciclo; char imdb[64], tipo[16]; } confObra;
static int maisMesmaObra(const CatItem *agora, const char *baseId, const char *baseTipo);
static int paginaObra(CatItem *saida);
static void confObraFixarEx(const CatItem *ci, int t, int e, int orbita) {
  CatItem ob;
  memset(&confObra, 0, sizeof confObra);
  if (!ci || !ci->imdb[0]) return;
  snprintf(confObra.imdb, sizeof confObra.imdb, "%s", ci->imdb);
  snprintf(confObra.tipo, sizeof confObra.tipo, "%s", ci->tipo);
  if (paginaObra(&ob) && idbase_mesmo(ob.imdb, ci->imdb) && ob.tipo[0])
    snprintf(confObra.tipo, sizeof confObra.tipo, "%s", ob.tipo);
  confObra.t = t; confObra.e = e; confObra.orbita = orbita;
  confObra.ciclo = detail_ciclo(); confObra.tem = 1;
}
static void confObraFixar(const CatItem *ci, int t, int e) { confObraFixarEx(ci, t, e, 0); }
static void heroSpecConfirmacao(void) {
  char alvo[64];
  int p = rewatchui_confirmar_pedido(), t = 0, e = 0, ct, ce, tem = confObra.tem;
  const CatItem *ci = cat_item(idx);
  if (p == RWC_NADA) return;
  confObra.tem = 0;
  if (!tem || !rewatchui_confirmar_alvo(alvo, sizeof alvo, &t, &e) || strcmp(alvo, confObra.imdb) ||
      t != confObra.t || e != confObra.e || !confObra.ciclo || confObra.ciclo != detail_ciclo()) {
    printf("[detail] confirmacao sem a obra da abertura (%s): pedido descartado\n", tem ? confObra.imdb : "-");
    fflush(stdout);
    return;
  }
  // O slot ainda e a obra da abertura: o alvo apresentado tem de ser o do
  // primario agora (titulo e episodio). O slot virou OUTRA copia (o homonimo
  // republicado entre o KEYUP e este quadro): o pedido segue com a obra da
  // abertura e o roteador a ancora (detail_ancorar_obra) ou o descarta.
  // Quando a confirmacao nasceu da ORBITA (episodio visto, E-06), o episodio
  // apresentado nao precisa ser o do primario do hero — so a obra.
  if (ci && maisMesmaObra(ci, confObra.imdb, confObra.tipo) && !confObra.orbita) {
    if (!heroSpecEpisodio(&ct, &ce)) ct = ce = 0;
    if (ct != t || ce != e) return;
  }
  snprintf(pedAlvoImdb, sizeof pedAlvoImdb, "%s", confObra.imdb);
  snprintf(pedAlvoTipo, sizeof pedAlvoTipo, "%s", confObra.tipo);
  pedAlvoT = t; pedAlvoE = e; pedAlvoCiclo = confObra.ciclo; pedAlvoTem = 1;
  pedAlvoOrbita = confObra.orbita;
  if (p == RWC_RECOMECAR) pedDoInicio = 1;
  else if (p == RWC_RETOMAR) { pedReproduzir = PED_RETOMAR_CONFIRMADO; pedReproduzirExterno = 0; }
}
// Os minutos que faltam do ponto salvo; 0 sem ponto salvo ou sem duracao.
// "1 h 32 min", "2 h", "45 min": a duracao corrida do filme (CF-01, CF-02).
static void duracaoEspacada(int min, char *dst, size_t n) {
  if (min >= 60 && min % 60) snprintf(dst, n, i18n("%d h %d min"), min / 60, min % 60);
  else if (min >= 60) snprintf(dst, n, i18n("%d h"), min / 60);
  else snprintf(dst, n, i18n("%d min"), min);
}
// Duracao do filme em minutos: a ficha do TMDB, senao a do catalogo.
static int filmeMinTotal(void) {
  char ano[32], dur[64];
  if (extras_ficha_duracao() > 0) return extras_ficha_duracao();
  partirMeta(fichaDe(idx), ano, sizeof ano, dur, sizeof dur);
  return minutosDe(dur);
}
// Um restante igual ou maior que a duracao pode vir de outra versao
// do filme. Nesse caso a capa e a fita usam o percentual do mesmo ponto.
static double filmePosSeg(double durSeg, int restanteMin, int pct) {
  if (restanteMin > 0 && restanteMin * 60.0 < durSeg)
    return durSeg - restanteMin * 60.0;
  return durSeg * pct / 100.0;
}
static int filmeVistoMin(int total, int restanteMin, int pct) {
  return (int)(filmePosSeg(total * 60.0, restanteMin, pct) / 60.0 + 0.5);
}
static int heroSpecRestanteMin(void) {
  const CatItem *ci = cat_item(idx);
  int pct = heroSpecRetomadaPct(NULL, NULL), min = 0;
  if (!ci || pct <= 0) return 0;
  // restanteMin e do ponto do catalogo; na reassistida o ponto e outro.
  if (!rewatch_ativa(ci->imdb)) min = ci->restanteMin;
  if (!ehSerie()) {
    int total = filmeMinTotal();
    if (total > 0) return total - filmeVistoMin(total, min, pct);
    return min > 0 ? min : 0;
  }
  if (min <= 0) {
    char ano[32], dur[64];
    partirMeta(fichaDe(idx), ano, sizeof ano, dur, sizeof dur);
    min = (minutosDe(dur) * (100 - pct) + 99) / 100;
  }
  return min > 0 ? min : 0;
}
// "S2:E2 · The Afterhours" na serie (o nome so quando e o episodio do ponto
// salvo); o titulo no filme.
static void heroSpecKickerDe(char *dst, size_t n, int temEp, int t, int e) {
  const CatItem *ci = cat_item(idx);
  char ep[48];
  dst[0] = 0;
  if (!ci) return;
  if (!temEp) { snprintf(dst, n, "%s", tituloDe(idx) ? tituloDe(idx) : ""); return; }
  heroSpecEpRotulo(ep, sizeof ep, t, e);
  if (ci->nomeEpisodio[0] && ci->temporada == t && ci->episodio == e)
    snprintf(dst, n, "%s · %s", ep, ci->nomeEpisodio);
  else snprintf(dst, n, "%s", ep);
}
static void heroSpecKicker(char *dst, size_t n) {
  int t, e, tem = heroSpecEpisodio(&t, &e);
  heroSpecKickerDe(dst, n, tem, t, e);
}
// O alvo da reacao de hoje, CONGELADO ao abrir: o texto do painel e a gravacao
// usam o mesmo episodio, mesmo que os extras mudem o primario no meio.
static int heroSpecNotaTemEp, heroSpecNotaT, heroSpecNotaE;
// O episodio que a linha "Sources for S2:E2" mostrou ao abrir o More.
static int heroSpecMaisT, heroSpecMaisE;
// O INSTANTANEO DO MORE: a copia da obra desta pagina (id + tipo juntos, da
// mesma leitura sob a trava) e o T/E apresentado, feitos na ABERTURA do More.
// "Add to a list" grava esta obra: o filme de mesmo id republicado no slot
// da serie (ou outra obra qualquer) nunca e adotado na escolha.
static struct { int tem, t, e; CatItem copia; } maisSnap;
static int maisMesmoTipo(const char *a, const char *b) {
  if (!strcmp(a, b)) return 1;
  return (!strcmp(a, "series") || !strcmp(a, "show")) && (!strcmp(b, "series") || !strcmp(b, "show"));
}
static int maisEhSerie(const char *t) { return !strcmp(t, "series") || !strcmp(t, "show"); }
// A MESMA OBRA, com o tipo da `base` (o da abertura) ou a confirmacao dele: o
// mesmo tipo, serie dos dois lados, ou o /meta confirmando como SERIE o que o
// catalogo dizia incerto ("anime", vazio) — a mesma pagina. Filme nunca entra
// no lugar de um tipo incerto nem de uma serie.
static int maisTipoDaObra(const char *agora, const char *base) {
  if (maisMesmoTipo(agora, base)) return 1;
  return strcmp(base, "movie") && !maisEhSerie(base) && maisEhSerie(agora);
}
static int maisMesmaObra(const CatItem *agora, const char *baseId, const char *baseTipo) {
  if (!agora || !baseId[0] || strcmp(agora->imdb, baseId)) return 0;
  return maisTipoDaObra(agora->tipo, baseTipo);
}
// A copia do slot so vale se e a obra da pagina (idxImdb + o tipo da copia
// da abertura, ou a confirmacao dele); senao, a propria copia da abertura.
static void maisInstantaneo(int t, int e) {
  CatItem agora;
  memset(&maisSnap, 0, sizeof maisSnap);
  maisSnap.t = t; maisSnap.e = e;
  if (!idxImdb[0]) return;
  if (cat_copiar_item(idx, &agora) && !strcmp(agora.imdb, idxImdb) &&
      (!idxTemCopia || maisMesmaObra(&agora, idxImdb, idxCopia.tipo))) {
    maisSnap.copia = agora; maisSnap.tem = 1;
  } else if (idxTemCopia && idxCopia.imdb[0]) {
    maisSnap.copia = idxCopia; maisSnap.tem = 1;
  }
}
#ifdef NV_SHOT_HOOKS
// Costura de teste, so leitura, INTENCIONAL no release como os demais
// detail_shot_*: a nota de episodio efetiva na coluna e a fonte dela, para a
// prova objetiva da preferencia por fonte (revisao da ponta 8c05c2373).
int detail_shot_nota_ep(int col, int *fonte) {
  return notaEpVisivelFonte(cat_episodio(idx, epAbsoluto(col)), fonte);
}
int detail_shot_mais_snap(char *id, size_t n, char *tipo, size_t nt, int *t, int *e) {
  if (id && n) snprintf(id, n, "%s", maisSnap.tem ? maisSnap.copia.imdb : "");
  if (tipo && nt) snprintf(tipo, nt, "%s", maisSnap.tem ? maisSnap.copia.tipo : "");
  if (t) *t = maisSnap.t;
  if (e) *e = maisSnap.e;
  return maisSnap.tem;
}
#endif
// A OBRA DO INSTANTANEO NA ESCOLHA: a copia da abertura do More, ou o slot de
// agora se e a mesma obra (mesmo id e tipo, ou o tipo incerto confirmado
// serie). 0 sem instantaneo: a escolha nao age.
// A MESMA OBRA, AGORA: o slot da pagina se ainda e ela; senao a SERIE de mesmo
// id confirmada em OUTRO slot (a republicacao a levou dali), nunca o filme
// homonimo; sem nenhuma, a propria `base`. Disponibilidade e acao das linhas
// do More passam por aqui: a linha que aparece e a que age sobre a mesma copia.
// Uma copia de tipo INCERTO ("anime", vazio) no slot nao encerra a busca: a
// serie confirmada de mesmo id em outro slot vem antes dela (o slot de origem
// pode conservar o "anime" enquanto o /meta confirmou a serie em outro lugar).
static void obraAgora(const CatItem *base, CatItem *saida) {
  CatItem agora;
  *saida = *base;
  if (cat_copiar_item(idx, &agora) && maisMesmaObra(&agora, base->imdb, base->tipo)) {
    *saida = agora;
    if (!strcmp(agora.tipo, "movie") || maisEhSerie(agora.tipo)) return;   // tipo certo: e ela
  }
  // A serie pela IDENTIDADE CANONICA (cat_copiar_serie_canonica): a copia do
  // Continuar assistindo com o episodio no id ("tt..:2:2", a com poster) nao
  // tapa a serie de id exato noutro slot, e sem esta a copia com sufixo serve
  // com o id do titulo. A mesma busca na disponibilidade e na acao.
  if (strcmp(base->tipo, "movie") && cat_copiar_serie_canonica(base->imdb, &agora) &&
      idbase_mesmo(agora.imdb, base->imdb) && maisEhSerie(agora.tipo) && maisMesmaObra(&agora, agora.imdb, base->tipo))
    *saida = agora;
}
static int maisCopiaAtual(CatItem *saida) {
  if (!maisSnap.tem) return 0;
  obraAgora(&maisSnap.copia, saida);
  return 1;
}
// A obra da pagina sem instantaneo do More (a disponibilidade fora da
// abertura dele, e a folha de fontes aberta pela ficha): a mesma regra de
// maisInstantaneo, sem gravar nada. 0 sem pagina com identidade.
static int paginaObra(CatItem *saida) {
  CatItem agora;
  if (!idxImdb[0]) return 0;
  // A MESMA resolucao da acao (obraAgora): o slot, se e a obra, so como base
  // — de tipo incerto, a serie confirmada em outro slot vence.
  if (cat_copiar_item(idx, &agora) && !strcmp(agora.imdb, idxImdb) &&
      (!idxTemCopia || maisMesmaObra(&agora, idxImdb, idxCopia.tipo))) { obraAgora(&agora, saida); return 1; }
  if (!idxTemCopia || !idxCopia.imdb[0]) return 0;
  obraAgora(&idxCopia, saida);
  return 1;
}
// A OBRA DE UM PEDIDO (id + tipo) NA PAGINA AGORA, para o roteador (app.c):
// o slot da pagina se ainda e ela; senao a mesma obra realocada noutro slot
// (a pagina passa a apontar para la); senao -1 — o pedido nao pode ser
// provado e cai. Nunca o filme homonimo no lugar da serie, nem o contrario.
int detail_ancorar_obra(const char *imdb, const char *tipo) {
  const CatItem *c;
  int i, m, achou = -1;
  if (!aberto || saindo || !imdb || !imdb[0] || !tipo || strcmp(imdb, idxImdb)) return -1;
  c = cat_item(idx);
  if (c && !strcmp(c->imdb, imdb) && maisMesmaObra(c, imdb, tipo)) return idx;
  m = cat_n();
  for (i = 0; i < m; i++) {
    c = cat_item(i);
    if (!c || strcmp(c->imdb, imdb) || !maisMesmaObra(c, imdb, tipo)) continue;
    if (achou < 0 || (maisEhSerie(c->tipo) && cat_n_episodios(i) > 0 && cat_n_episodios(achou) <= 0)) achou = i;
  }
  if (achou < 0) {
    c = cat_item(idx);
    printf("[detail] pedido para %s/%s: a obra nao esta no catalogo (slot %d e %s/%s)\n", imdb, tipo, idx,
           c ? c->imdb : "-", c ? c->tipo : "-");
    fflush(stdout);
    return -1;
  }
  printf("[detail] pedido para %s/%s: a obra saiu do slot %d para %d\n", imdb, tipo, idx, achou);
  fflush(stdout);
  idx = achou;
  return idx;
}
int detail_copia_obra(CatItem *saida) {
  if (!saida || !aberto || saindo) return 0;
  return paginaObra(saida);
}
// O pedido do olho com a intencao fixada AGORA (1 marcar, 0 desmarcar).
static void pedirAssistido(const char *id, const char *tipo, int marcar) {
  pedAssistido = 1;
  pedAssistidoIntencao = marcar ? 1 : 0;
  snprintf(pedAssistidoId, sizeof pedAssistidoId, "%s", id ? id : "");
  snprintf(pedAssistidoTipo, sizeof pedAssistidoTipo, "%s", tipo ? tipo : "");
}
static int cbAtivo(void);   // cinemab.inc
static void heroSpecAbrirMais(void) {
  int d[DMAIS_N], t, e;
  char fontes[64];
  heroSpecMaisT = heroSpecMaisE = 0;
  if (heroSpecEpisodio(&t, &e)) {
    snprintf(fontes, sizeof fontes, i18n("Fontes de T%d:E%d"), t, e);
    heroSpecMaisT = t; heroSpecMaisE = e;
  } else snprintf(fontes, sizeof fontes, "%s", i18n("Fontes"));
  maisInstantaneo(heroSpecMaisT, heroSpecMaisE);
  detmais_definir_fontes(fontes);
  maisDisponiveis(d);
  detmais_estilo_cb(cbAtivo());
  detmais_abrir(d);
}

// O QUE A ILHA "MAIS OPCOES" ESCOLHEU (detmais.h). Eram os ramos dos quatro
// circulares que sairam da linha; o comportamento de cada um e o mesmo.
// `doMais` = a escolha veio da ilha do More (teclado ou menu nativo): age sobre
// o INSTANTANEO da abertura dele. 0 = a barra (detail_acao_barra), a pagina.
static void executarMais(int dm, int doMais) {
  if ((dm == DMAIS_VISTO || dm == DMAIS_VISTO_SAI) && doMais) {
    // MARK AS WATCHED DO MORE: a obra (id + tipo) do instantaneo, nunca o slot
    // relido (o filme homonimo republicado no meio). A MODALIDADE e a da linha
    // escolhida para ESSA obra: o roteador alterna pelo estado dela, entao
    // "Marcar" com ela ja vista (ou "Desmarcar" sem ela vista) nao age.
    CatItem copia;
    int visto;
    if (!maisCopiaAtual(&copia) || !copia.imdb[0]) return;
    visto = cat_visto(&copia);
    if ((dm == DMAIS_VISTO) == (visto != 0)) {
      printf("[detail] More: %s ja esta %s; nada a alternar\n", copia.imdb, visto ? "visto" : "nao visto");
      fflush(stdout);
      return;
    }
    // A linha escolhida E a intencao: Mark = marcar, Unmark = desmarcar.
    pedirAssistido(copia.imdb, copia.tipo, dm == DMAIS_VISTO);
  } else if (dm == DMAIS_VISTO || dm == DMAIS_VISTO_SAI) {
    // A barra (o olho que alterna): a intencao e o contrario do que o olho
    // mostra NESTE toque, fixada aqui.
    const CatItem *ci = cat_item(idx);
    pedirAssistido(ci ? ci->imdb : "", ci ? ci->tipo : "", !(ci && cat_visto(ci)));
  } else if (dm == DMAIS_NOTA) {
    notaAbrir();
  } else if (dm == DMAIS_FONTES) {
    // "Sources for S2:E2": a folha do episodio que a linha mostrou, travado no
    // pedido (detail_pediu_fontes_ep), nao o foco que a pagina tiver depois.
    pedFontes = 1;
    pedFontesT = heroSpecMaisT; pedFontesE = heroSpecMaisE;
  } else if (detmais_servidor(dm) >= 0) {
    // As fontes de UM servidor (a capsula Plex/Jellyfin/Emby de antes): a
    // folha do episodio apresentado, ja na aba dele (detail_fonte_servidor).
    pedFontes = 1; fonteServidorPedida = detmais_servidor(dm);
    pedFontesT = heroSpecMaisT; pedFontesE = heroSpecMaisE;
  } else if (dm == DMAIS_LISTA) {
    // "Add to a list" e o seletor de listas do menu do cartaz, nunca o "+":
    // com o titulo salvo, o "+" o tiraria da watchlist.
    // A OBRA DO INSTANTANEO DO MORE (id + tipo da abertura): o slot de agora
    // so entra se e a MESMA obra (o mesmo tipo, ou o /meta confirmando serie);
    // o filme homonimo, ou outra obra, fica de fora e vale a copia da abertura.
    { CatItem copia;
      if (maisCopiaAtual(&copia)) ctx_abrir_listas_item(&copia); }
  } else if (dm == DMAIS_INICIO) {
    // HERO [spec] (vcR3S): com ponto salvo, pergunta antes de recomecar — o
    // ponto existe mesmo sem duracao conhecida (a frase muda, a pergunta nao).
    char kick[200];
    int t = 0, e = 0;
    const CatItem *ci = cat_item(idx);
    if (heroSpecAtivo() && heroSpecPontoSalvo()) {
      heroSpecEpisodio(&t, &e);
      heroSpecKicker(kick, sizeof kick);
      confObraFixar(ci, t, e);
      rewatchui_confirmar_abrir(ci->imdb, kick, heroSpecRestanteMin(), t, e);
    } else pedDoInicio = 1;
  } else if (dm == DMAIS_LEMBRAR) {
    const CatItem *ci = cat_item(idx);
    if (ci && ci->imdb[0]) {
      agenda_alternar_lembrete(ci->imdb);
      lembreteEm = SDL_GetTicks();
    }
  } else if (dm == DMAIS_TRAVAR) {
    trailer_fechar();
    travaui_abrir(cat_item(idx), idx);
  } else if (dm == DMAIS_JUNTOS) {
    int t = 0, e = 0;
    f10SalvarFocoDetalhe();
    trailer_fechar();
    if (ehSerie()) episodioAlvo(&t, &e, NULL);
    juntosui_abrir_folha(idx, t, e);
  } else if (dm == DMAIS_REWATCH || dm == DMAIS_REWATCH_FIM) {
    rewatchui_abrir(cat_item(idx), RW_ORIGEM_TITULO, 0, 0);
  } else if (dm == DMAIS_TRILHA) {
    const CatItem *ci = cat_item(idx);
    if (ci) trilhas_abrir_titulo(ci->imdb, ci->tipo);
  } else if (dm == DMAIS_RESENHA_CELULAR) {
    acionarEscreverNoCelular();
  } else if (dm == DMAIS_SINOPSE) {
    const CatItem *ci = cat_item(idx);
    if (heroSpecAtivo() && ci) {
      // NjJ50: a ficha do titulo, ancorada na coluna do hero.
      char meta[256], c1[256], c2[384], ano[32], dur[64];
      int i, n = 0;
      partirMeta(fichaDe(idx), ano, sizeof ano, dur, sizeof dur);
      meta[0] = 0;
      { const char *g = generoDe(idx), *p = g ? strstr(g, "\xc2\xb7") : NULL;
        if (p) { p += 2; while (*p == ' ') p++; snprintf(meta, sizeof meta, "%s", p); } }
      if (ano[0]) snprintf(meta + strlen(meta), sizeof meta - strlen(meta), "%s%s", meta[0] ? " · " : "", ano);
      if (ehSerie() && extras_n_temporadas() > 0) {
        char q[48];
        int vistos = 0, total = 0;
        snprintf(q, sizeof q, i18n(extras_n_temporadas() == 1 ? "%d temporada" : "%d temporadas"),
                 extras_n_temporadas());
        snprintf(meta + strlen(meta), sizeof meta - strlen(meta), "%s%s", meta[0] ? " · " : "", q);
        extras_progresso_serie(&vistos, &total);
        if (total > 0) {
          snprintf(q, sizeof q, i18n(total == 1 ? "%d episódio" : "%d episódios"), total);
          snprintf(meta + strlen(meta), sizeof meta - strlen(meta), " · %s", q);
        }
      }
      c1[0] = c2[0] = 0;
      if (ci->direcao[0]) snprintf(c1, sizeof c1, i18n(ehSerie() ? "Criado por %s" : "Dirigido por %s"), ci->direcao);
      if (ci->nElenco > 0) {
        char nomes[300] = "";
        for (i = 0; i < ci->nElenco && n < 5; i++) {
          if (!ci->elenco[i].nome[0]) continue;
          snprintf(nomes + strlen(nomes), sizeof nomes - strlen(nomes), "%s%s", n ? ", " : "", ci->elenco[i].nome);
          n++;
        }
        if (n) snprintf(c2, sizeof c2, i18n("Estrelando %s"), nomes);
      }
      sinopse_abrir_ficha(i18n(ehSerie() ? "Sobre a série" : "Sobre o filme"), ci->titulo, meta,
                          sinopseDe(idx), c1, c2);
    } else sinopse_abrir(ci ? ci->titulo : "", sinopseDe(idx));
  } else if (dm == DMAIS_TRAILER) {
    tocarTrailerCheio(0);
  } else if (dm == DMAIS_EXPLORAR) {
    // O roteador (app.c) fecha a pagina e abre a toca neste titulo.
    trailer_fechar();
    pedExplorar = 1;
  } else if (dm == DMAIS_ESTILO) {
    // Lote 5 (P-01): o atalho do More para Settings › Page style. O roteador
    // (app.c) fecha a pagina e abre Ajustes com o foco nessa opcao.
    trailer_fechar();
    pedEstiloPagina = 1;
  } else if (dm == DMAIS_ARTE) {
    // A tela de escolha come o teclado ate fechar (topo de detail_evento).
    trailer_fechar();
    trocaarte_abrir(cat_item(idx));
  } else if (dm == DMAIS_RECOMENDAR) {
    // A MESMA MODAL DO MENU DO CARTAZ, e nao uma segunda copia dela: ver
    // recenviar.h. Aberta, ela fica acima desta tela no roteador de app.c e
    // recebe o D-pad ate fechar.
    const CatItem *ci = cat_item(idx);
    if (ci) recenviar_abrir(ci);
  } else if (dm == DMAIS_MAIS_ASSIM) {
    const CatItem *ci = cat_item(idx);
    int ativo = perfis_ativo ? perfis_ativo() : 0;
    if (ci && (!perfil_ajustes_travados || !perfil_ajustes_travados(ativo)) &&
        farolsinal_recomendar && farolsinal_recomendar()) {
      CatItem item = *ci;
      if (farolsinal_mais_assim) farolsinal_mais_assim(&item);
      ilha_avisar("farol-gosto", ILHA_OK, "check", i18n(FT_ANOTADO), 4000u, 0);
    }
  } else if (dm == DMAIS_NAO_PARA_MIM) {
    static CatItem recusaUndo;
    const CatItem *ci = cat_item(idx);
    int ativo = perfis_ativo ? perfis_ativo() : 0;
    if (ci && (!perfil_ajustes_travados || !perfil_ajustes_travados(ativo)) &&
        farolsinal_recomendar && farolsinal_recomendar()) {
      IlhaAcao a;
      static char obra[96];
      recusaUndo = *ci;
      if (farolsinal_recusar) farolsinal_recusar(&recusaUndo);
      if (farol_recusar_titulo) farol_recusar_titulo(recusaUndo.imdb);
      memset(&a, 0, sizeof a);
      a.icone = "aj_eye-off";
      a.frase = i18n(FT_NAO_MOSTRO_MAIS);
      a.cab = i18n("Não mostro mais"); a.linha = ilhaobra_linha(&recusaUndo, obra, sizeof obra);
      a.titulo = recusaUndo.titulo;
      a.thumb = recusaUndo.poster;
      a.arte = recusaUndo.backdrop;
      a.tipo = ILHA_OK;
      a.desfazer = detDesfazerNaoEParaMim;
      a.ctx = &recusaUndo;
      a.ctxN = sizeof recusaUndo;
      if (ilhaacao_feita) ilhaacao_feita(&a);
    }
  } else if (dm == DMAIS_COMPARAR) {
    if (ctx_comparar_somar) ctx_comparar_somar(idx, cat_item(idx));
  }
}

// A IDENTIDADE DA ACAO EM FOCO, nao o indice: o trailer pode chegar depois da
// abertura e entra ANTES de Rate e More na linha. Quem estava em Rate continua
// em Rate (o indice anda junto), e o OK resolve a acao do quadro atual.
// So corrige quando a LINHA mudou debaixo do mesmo indice (o quadro anterior
// deixou `botao` ali com outra acao); o indice que a pessoa moveu vale como esta.
static int heroSpecFocoAcao = -1, heroSpecFocoBotao = -1;
static void heroSpecManterFoco(void) {
  int b, n;
  if (!heroSpecAtivo() || nivel != 0) { heroSpecFocoAcao = heroSpecFocoBotao = -1; return; }
  n = nBotoes();
  if (heroSpecFocoAcao >= 0 && botao == heroSpecFocoBotao &&
      (botao >= n || acaoEm(botao) != heroSpecFocoAcao))
    for (b = 0; b < n; b++) if (acaoEm(b) == heroSpecFocoAcao) { botao = b; break; }
  if (botao >= n) botao = n > 0 ? n - 1 : 0;
  heroSpecFocoBotao = botao;
  heroSpecFocoAcao = n > 0 ? acaoEm(botao) : -1;
}
// O OK curto numa acao do hero [spec] que nao e o primario.
// O alvo que o hero mostra AGORA (a pagina conferida pela propria identidade):
// id, tipo e o episodio do primario.
static void heroSpecAlvo(HeroAlvo *a) {
  const CatItem *ci;
  memset(a, 0, sizeof *a);
  revalidarIdx();
  ci = cat_item(idx);
  if (!ci || !ci->imdb[0] || (idxImdb[0] && strcmp(ci->imdb, idxImdb))) return;
  snprintf(a->imdb, sizeof a->imdb, "%s", ci->imdb);
  snprintf(a->tipo, sizeof a->tipo, "%s", ci->tipo);
  a->temEp = heroSpecEpisodio(&a->t, &a->e);
  a->tem = 1;
}
static int focoPrimario(void) {
  return nivel == 0 && botao == 0 && !focoVersao && !focoTrava && !focoAmigos &&
         focoServidor < 0 && !faroldetalhe_focado();
}
static int pedidoReproducaoAtual(void);
static void armarPrimario(void) {
  NvPerfilSessao perfil = nv_perfil_sessao_ler();
  heroSpecAlvo(&okAlvo);
  // Progresso sozinho nao identifica o que retomar. Enquanto o tipo ou
  // episodio nao estiver definido, conservar o Play comum do primeiro OK.
  if (okAlvo.tem && (!strcmp(okAlvo.tipo, "movie") ||
      (maisEhSerie(okAlvo.tipo) && okAlvo.temEp)) && temInicio()) {
    okAlvo.cicloRetomar = detail_ciclo();
    okAlvo.perfilRetomar = perfil;
  }
}
static void pedirPlayPrimario(void) {
  pedReproduzirExterno = 0;
  pedReproduzir = PED_PLAY;
  if (okAlvo.tem && okAlvo.cicloRetomar) {
    pedRetomarAlvo = okAlvo;
    pedReproduzir = PED_RETOMAR_PRIMARIO;
    (void)pedidoReproducaoAtual(); // o historico pode ter mudado com o OK descido
  }
}
// O OK curto numa acao do hero [spec] que nao e o primario. `alvo` = o titulo
// do gesto (heroSpecAlvo no KEYDOWN); NULL ou vazio = o que a pagina mostra agora.
static void heroSpecAgir(int acao, const HeroAlvo *alvoGesto) {
  const CatItem *ci;
  HeroAlvo agora;
  revalidarIdx();   // a pagina segue a propria identidade antes de comparar
  ci = cat_item(idx);
  const HeroAlvo *a = alvoGesto && alvoGesto->tem ? alvoGesto : (heroSpecAlvo(&agora), &agora);
  int serie = a->tem && !strcmp(a->tipo, "series");
  if (acao == ACAO_LISTA) pedMarcar = 1;
  else if (acao == ACAO_ASSISTIDO) {
    // Serie: o circular diz "Mark S2:E2 as watched" e marca SO esse episodio
    // (o ponto de retomada dos outros fica), pela IDENTIDADE do gesto. O titulo
    // inteiro continua na linha "Mark as watched" do More. Filme: o titulo e o
    // alvo (o pedido leva o id do gesto; o roteador confere). Serie sem
    // episodio valido: nada (o historico do titulo e da linha do More).
    // REASSISTIDA ativa: o circular REGISTRA a revista do episodio (sempre
    // "marcar"; gravarLote leva ao rewatch_registrar), como a linha "Mark as
    // rewatched" do menu de episodios — nunca o Unmark do historico original.
    if (!a->tem) return;
    if (serie && a->temEp) {
      const int m = rewatch_ativa(a->imdb) || vistoep_estado(a->imdb, a->t, a->e) != 1;
      episodios_marcar_episodio_id(a->imdb, a->tipo, a->t, a->e, m);
      ilha_avisar("assistido", ILHA_OK, m ? "aj_check-check" : "aj_x",
                  i18n(m ? "Marcado como assistido" : "Marcado como não assistido"), 3000u, 0);
    }
    else if (!serie && ci && !strcmp(ci->imdb, a->imdb) && !strcmp(ci->tipo, a->tipo))
      pedirAssistido(a->imdb, a->tipo, !cat_visto(ci));
  }
  else if (acao == ACAO_TRAILER) tocarTrailerCheio(0);
  else if (acao == ACAO_JUNTOS) {
    // CINEMA B: a folha da sala no episodio a continuar (o mesmo caminho do
    // botao Juntos da linha antiga).
    int t0 = 0, e0 = 0, de = 0;
    trailer_fechar();
    if (ehSerie()) episodioAlvo(&t0, &e0, &de);
    juntosui_abrir_folha(idx, t0, e0);
  } else if (acao == ACAO_NOTA) {
    // O alvo da nota: o episodio do gesto ("imdb:T:E", nota so do episodio,
    // nunca a da serie) ou o filme ("imdb"). O painel so abre se a pagina
    // ainda mostra ESSE titulo; texto e gravacao usam o mesmo alvo.
    char chave[96];
    if (!a->tem || !ci || strcmp(ci->imdb, a->imdb) || strcmp(ci->tipo, a->tipo)) return;
    heroSpecNotaTemEp = serie && a->temEp;
    heroSpecNotaT = a->t; heroSpecNotaE = a->e;
    if (heroSpecNotaTemEp) {
      char id[64];
      idbase_copiar(a->imdb,id,sizeof id);
      snprintf(chave,sizeof chave,"%s:%d:%d",id,a->t,a->e);
    } else snprintf(chave, sizeof chave, "%s", a->imdb);
    dethero_nota_abrir(chave, a->imdb, heroSpecSaida.botao[DET_HERO_NOTA]);
  } else if (acao == ACAO_MAIS) heroSpecAbrirMais();
}
// Os overlays do hero [spec] fecham ao sair ou trocar de titulo (nada deles
// sobrevive a outra pagina).
static void heroSpecFecharOverlays(void) {
  okLimpar();
  pedAlvoTem = 0;
  confObra.tem = 0;
  dethero_nota_fechar();
  rewatchui_confirmar_fechar();
  (void)rewatchui_confirmar_pedido();
}

// O DESPACHO COMUM (app_evento) e quem cancela um gesto de OK do hero: outra
// tecla com o OK descido. Ele pergunta a tecla fisica armada aqui e manda
// cancelar; a partir dai ele engole essa tecla ate o KEYUP dela, em qualquer
// camada (barra lateral, ilha do relogio, overlays).
int detail_ok_tecla_armada(void) { return aberto && okDesceEm ? (okTecla ? okTecla : -1) : 0; }
void detail_ok_cancelar(void) { okLimpar(); }

#ifdef NV_SHOT_HOOKS
static void rolagemMedirFoco(char *dst, size_t n);
float detail_shot_rolagem(void) { return rolagemEntrada; }
// Lote 6 (movimento): a mola do hero assentada mede o fade de 120 ms no
// movimento reduzido; o alvo da orbita (coluna * passo) prova a rotacao.
float detail_shot_pg(void) { return pg; }
float detail_shot_scroll_episodios(void) { return scrollSec[SEC_EPISODIOS]; }
float detail_shot_palco_respirar(void) { return palcoRespirarShot; }
void detail_shot_foco(char *dst, size_t n) {
  static const char *const reacao[] = { "Amei", "Curti", "Não é para mim", "Lembrete" };
  dst[0] = 0;
  if (!aberto || trailer_cheia() || sinopse_aberta()) return;
  if (dethero_nota_aberta()) { snprintf(dst, n, "%s", i18n(reacao[dethero_nota_foco()])); return; }
  if (rewatchui_confirmar_aberta()) {
    snprintf(dst, n, "%s", i18n(rewatchui_confirmar_foco() == RWC_BOTAO_RECOMECAR ? "Recomeçar" : "Retomar"));
    return;
  }
  if (detmais_aberto()) {
    // So com a ilha assentada ha linha focavel; durante a mola, nada.
    if (detmais_pronto()) snprintf(dst, n, "%s", i18n(detmais_rotulo(detmais_acao(detmais_foco()))));
    return;
  }
  // A ilha nao tem rotulo na pagina: um identificador, nao texto de interface.
  if (ilha_relogio_focado()) { snprintf(dst, n, "#ilha-relogio"); return; }
  if (nivel != 0) {
    if (heroSpecAtivo() && !rolagemTransitando()) rolagemMedirFoco(dst, n);
    return;
  }
  if (!heroSpecAtivo()) return;
  switch (acaoEm(botao)) {
    case ACAO_PRIMARIO: {
      int t, e, de = 0;
      if (heroSpecEpisodio(&t, &e)) { episodioAlvo(&t, &e, &de);
        snprintf(dst, n, i18n("%s T%d:E%d"), i18n(de == 2 ? "Continuar" : "Assistir"), t, e); }
      else snprintf(dst, n, "%s", i18n("Assistir"));
      break; }
    case ACAO_LISTA:     snprintf(dst, n, "%s", i18n("Salvar")); break;
    case ACAO_ASSISTIDO: snprintf(dst, n, "%s", i18n("Marcar como assistido")); break;
    case ACAO_TRAILER:   snprintf(dst, n, "%s", i18n("Trailer")); break;
    case ACAO_NOTA:      snprintf(dst, n, "%s", i18n("Avaliar")); break;
    case ACAO_MAIS:      snprintf(dst, n, "%s", i18n("Mais opções")); break;
  }
}
#endif

void detail_acao_barra(int acao) {
  if (!detail_aberto()) return;
  if (acao == DETAIL_BARRA_FONTES) pedFontes = 1;
  else if (acao == DETAIL_BARRA_TRAILER) executarMais(DMAIS_TRAILER, 0);
  else if (acao == DETAIL_BARRA_VISTO) executarMais(DMAIS_VISTO, 0);
  else if (acao == DETAIL_BARRA_LISTA) pedMarcar = 1;
}

int detail_trailer_a_caminho(void) {
  const CatItem *ci = cat_item(idx);
  if (!aberto || !ci) return 0;
#ifdef NV_TRAILERIO
  { const int ajuste = trailerfonte_ajuste();
    if ((ajuste == TRF_AUTO || ajuste == TRF_TRAILERIO) && trailerio_id(ci->imdb, ci->tipo)) return 0; }
#endif
  if (trailer_suportado()) {
    if (trailerFonte(0, NULL, 1, NULL, NULL)) return 0;
    if (!trailerapple_respondeu(ci->imdb) || !trailerimdb_respondeu(ci->imdb)) return 1;
  }
  return extras_n_trailers() < 1 && extras_carregando();
}

// VITRINE x PONTEIRO (revisao da ponta 8c05c2373): o deslocamento que mantem
// o cartao focado dentro da margem direita existe para o controle remoto. Com
// o foco vindo do ponteiro (hover/toque), mover a fileira desloca o alvo de
// debaixo do cursor parado — o clique caia no cartao vizinho. vitrinePtrFoco
// marca a origem do foco na vitrine; vitrineDx congela enquanto a origem for
// o ponteiro. Qualquer seta do remoto devolve o mando ao controle.
static int vitrinePtrFoco;
static float vitrineDx;
// Cinema B: o estilo Vitrine em secoes de tela inteira (cinema-b.md).
// Abre o «ver tudo» da produtora/rede i (vertudo, fonte TMDB COMPANY ou
// NETWORK). 1 quando abriu; sem id numerico nao ha o que pedir.
static int abrirEstudio(int i) {
  static ColFolder pasta;
  static ColSource pastaFontes[COL_SOURCE_MAX];   // a pasta so aponta (#255)
  long tmdbId = extras_estudio_tmdb(i);
  if (tmdbId > 0) {
    memset(&pasta, 0, sizeof pasta);
    memset(pastaFontes, 0, sizeof pastaFontes);
    pasta.sources = pastaFontes;
    snprintf(pasta.title, sizeof pasta.title, "%s",
             extras_estudio_nome(i));
    snprintf(pasta.sources[0].prov, sizeof pasta.sources[0].prov, "tmdb");
    snprintf(pasta.sources[0].tmdbTipo, sizeof pasta.sources[0].tmdbTipo,
             "%s", extras_estudio_rede(i) ? "NETWORK" : "COMPANY");
    pasta.sources[0].tmdbId = tmdbId;
    snprintf(pasta.sources[0].midia, sizeof pasta.sources[0].midia,
             "%s", ehSerie() ? "TV" : "MOVIE");
    // CF-20/CS-09: canal e produtora abrem com os mais populares primeiro (sem
    // ordem pedida, o /discover de TV vinha por data de estreia).
    if (estiloVitrine())
      snprintf(pasta.sources[0].ordenar, sizeof pasta.sources[0].ordenar, "popularity.desc");
    pasta.nSources = 1;
    // Cinema B: a grade do estudio/canal (CF-20, CS-09) com o logo no topo.
    vertudo_estilo_cb(estiloVitrine(), extras_estudio_logo(i));
    vertudo_colecao(&pasta);
    // Route/draw the existing browser above Detail until Back closes it.
    // Parent focus and its scroll springs remain intact underneath.
    studioBrowse = 1;
    return 1;
  }
  return 0;
}
#include "cinemab.inc"
int detail_cinema_b(void) { return cbAtivo(); }

// [quadro] do main: a pagina rolando para o heroi (sobe) ou para as fileiras.
// No Cinema B a troca de secao pode acontecer sem alterar pg ou velY.
const char *detail_transicao(void) {
  if (!aberto) return "-";
  if (cbAtivo()) {
    if (cbVis > 0 && cbVis < 1) return nivel ? "desce" : "sobe";
    if (nivel && (cbSaida > 0 || cbArteT < 1 || cbChegaT < CB_CHEGA_S || (cbMenuW > 0.0f && cbMenuW < 1.0f))) return "secao";
  }
  if (fabsf(pg - alvoPg) <= 0.02f && fabsf(velY) < 5.0f) return "-";
  return alvoPg < pg || velY < 0.0f ? "sobe" : "desce";
}

static void detail_evento_(const SDL_Event *e) {
  // OUTRA TECLA COM O OK DESCIDO CANCELA O GESTO: a seta muda o foco (ou o
  // nivel: Baixo do hero vai as fileiras) e a soltura do OK nao pode agir no
  // alvo novo. O OK seguinte arma de novo. Perda de foco da janela tambem.
  // (O despacho comum ja cancelou e engole a tecla: aqui so por quem chama a
  // pagina direto, sem app_evento.)
  if (okgesto_perdeu_foco(e) ||
      (okDesceEm && e->type == SDL_KEYDOWN && !okgesto_tecla_ok(e->key.keysym.sym)))
    okLimpar();
  if (e->type == SDL_KEYDOWN) {
    SDL_Keycode kv = e->key.keysym.sym;
    if (kv == SDLK_LEFT || kv == SDLK_RIGHT || kv == SDLK_UP || kv == SDLK_DOWN)
      vitrinePtrFoco = 0;
  }
  if (musicaui_visivel()) { if (musicaui_aberta()) musicaui_evento(e); return; }
  if (cbRwEvento(e)) return;   // Cinema B: leitura e escrita da resenha (CB-14b, CB-14c)
  pediuRelogio = 0;
  int leitorAberto=sinopse_aberta();
  if (!leitorAberto || !sinopse_comentario_aberto()) comLeitor=-1;
  if (!leitorAberto || !sinopse_frase_aberta()) fraseLeitor=-1;
  if (okgesto_filtrar(&comLeitorGesto,e,lowerList==1 || comLeitor>=0 ? 0 : -1,0)) return;
  if (leitorAberto) {
    if (comLeitor>=0 && e->type==SDL_KEYDOWN &&
        (e->key.keysym.sym==SDLK_LEFT || e->key.keysym.sym==SDLK_RIGHT)) {
      comAbrirLeitor(comLeitorEp,comLeitor+(e->key.keysym.sym==SDLK_RIGHT ? 1 : -1));
    } else if (fraseLeitor>=0 && e->type==SDL_KEYDOWN &&
        (e->key.keysym.sym==SDLK_LEFT || e->key.keysym.sym==SDLK_RIGHT)) {
      fraseAbrirLeitor(fraseLeitor+(e->key.keysym.sym==SDLK_RIGHT ? 1 : -1));
    } else sinopse_evento(e);
    if (!sinopse_aberta()) { comLeitor=-1; fraseLeitor=-1; }
    return;
  }
  // HERO [spec]: a reacao de hoje (BExHu) e a confirmacao de Start over
  // (vcR3S) comem o teclado enquanto abertas.
  if (dethero_nota_aberta()) { dethero_nota_evento(e); return; }
  if (rewatchui_confirmar_aberta()) { rewatchui_confirmar_evento(e); return; }
  if (pessoaAberta && nv_tecla_voltar(e)) creditotoca_limpar(&tocaCredito);   // desistiu: se o titulo ainda abrir, nao toca
  if (pessoaAberta) { filmo_evento(e); return; }
#ifdef NV_TOUCH_UI
  toqueDetalheSincronizarModo();
#endif
  if (corpoSobArte()) {
    if (trocaarte_aberto()) trocaarte_evento(e);
    return;
  }
#ifdef NV_TOUCH_UI
  if (toquerol_navegacao(e)) {
    toquerol_limpar(&toqueLower);
    toquerol_limpar(&toqueDetalhe); toquerol_limpar(&toqueColecao); toquerol_limpar(&toquePessoa);
    for (int r = 0; r < N_SECOES; r++) toquerol_limpar(&toqueSec[r]);
  }
#endif
  if (saindo) return;
  if (studioBrowse && vertudo_aberta()) {
    vertudo_evento(e);
    if (!vertudo_aberta()) studioBrowse=0;
    return;
  }
  if (lowerList || lowerEnter>.01f) {
    if (!lowerList || e->type!=SDL_KEYDOWN) return;
    int k=e->key.keysym.sym;
    int n=lowerList==2 ? seriefrases_n() : lowerCount();
    if (k==SDLK_ESCAPE || k==SDLK_AC_BACK || k==SDLK_BACKSPACE ||
        e->key.keysym.scancode==NV_SCANCODE_BACK) lowerList=0;
    else if (k==SDLK_DOWN && lowerCursor+1<n) lowerCursor++;
    else if (k==SDLK_UP && lowerCursor>0) lowerCursor--;
    else if (lowerList==1 && !e->key.repeat && (k==SDLK_RETURN || k==SDLK_KP_ENTER))
      comAbrirLeitor(lowerFeed(),lowerCursor);
    return;
  }
  // The shared rating island owns every event until it closes.
  if (reacao_aberta()) {
    if (e->type==SDL_KEYDOWN && e->key.keysym.sym==SDLK_DELETE) reacao_fechar();
    else reacao_evento(e, 1);
    return;
  }
  if (comInteiro>=0) {
    if (e->type==SDL_KEYDOWN && (e->key.keysym.sym==SDLK_LEFT || e->key.keysym.sym==SDLK_RIGHT)) {
      comAbrir(comInteiro+(e->key.keysym.sym==SDLK_RIGHT ? 1 : -1));
      return;
    }
    if (e->type==SDL_KEYDOWN && (e->key.keysym.sym==SDLK_ESCAPE ||
        e->key.keysym.sym==SDLK_AC_BACK || e->key.keysym.sym==SDLK_BACKSPACE ||
        e->key.keysym.sym==SDLK_RETURN || e->key.keysym.scancode==NV_SCANCODE_BACK)) comInteiro=-1;
    return;
  }
  // CARROSSEL ANDANDO: as setas laterais continuam andando pela fileira (a
  // pagina do titulo do meio do caminho nem chegou a ser montada); qualquer
  // outra tecla monta a pagina do titulo em cena antes de agir nela.
  if (carro && !carCheia && carAplicado != carPos && e->type == SDL_KEYDOWN && nivel == 0) {
    SDL_Keycode kc = e->key.keysym.sym;
    if (kc == SDLK_RIGHT) { carPasso(1); return; }
    if (kc == SDLK_LEFT)  { carPasso(-1); return; }
    if (!(kc == SDLK_ESCAPE || kc == SDLK_AC_BACK || kc == SDLK_BACKSPACE ||
          kc == SDLK_DELETE || e->key.keysym.scancode == NV_SCANCODE_BACK))
      carAplicar();
  }
  // TRAILER EM TELA CHEIA come o teclado: OK pausa, Voltar fecha. O autoplay
  // no fundo nao passa por aqui — ele nao tem teclado, a pagina continua a
  // dela, e qualquer coisa que tire a pagina do topo o fecha (detail_atualizar).
  // Cinema B: Voltar na tela cheia que saiu da previa devolve a previa muda.
  if (cbTrVoltarCheia(e)) return;
  if (trailer_cheia() && trailer_evento(e)) return;
  // "TROCAR ARTE" COME TUDO enquanto aberta (#142): e a coisa mais recente na
  // tela, e o Voltar dela fecha so ela.
  if (trocaarte_aberto()) { trocaarte_evento(e); return; }
  // A LISTA DOS AMIGOS (OK na ilha de amigos) e modal enquanto aberta.
  if (amtui_aberta()) { amtui_evento(e); return; }
  // "MAIS OPCOES" aberta come o teclado; o OK nela devolve a acao.
  if (detmais_aberto()) {
    int dm = detmais_evento(e);
    if (dm >= 0) executarMais(dm, 1);
    return;
  }
  // Keep focus on More until its closing surface is most of the way back.
  if (detmais_visivel() >= .5f) return;
  // MODO CINEMA: a primeira tecla so devolve o bloco de texto (o trailer
  // segue); Voltar fecha o trailer e fica na pagina.
  if (trailerCinema.oculta && e->type == SDL_KEYDOWN && !e->key.repeat) {
    SDL_Keycode kc = e->key.keysym.sym;
    trailercinema_tecla(&trailerCinema);
    if (kc == SDLK_AC_BACK || kc == SDLK_ESCAPE || kc == SDLK_BACKSPACE || kc == SDLK_DELETE ||
        e->key.keysym.scancode == NV_SCANCODE_BACK) trailer_fechar();
    return;
  }

  // O MENU DE VISTO COME OS EVENTOS. Mesma regra da ficha da pessoa logo
  // abaixo: e a coisa mais recente na tela e e para ela que a pessoa olha.
  if (episodios_menu_aberto()) {
    episodios_menu_evento(e);
    // "Fontes deste episodio" e a porta que a pressao longa tomou do card:
    // antes dela, qualquer OK ali abria as fontes.
    if (episodios_menu_pediu_fontes()) {
      episodios_menu_fontes(&pedFontesT, &pedFontesE);
      pedFontes = 1;
    }
    // "Play" (E-08, TV): trava o episodio do menu e pede a reproducao, pelo
    // mesmo caminho do OK no card.
    if (episodios_menu_pediu_play()) {
      int mt = 0, me = 0;
      if (episodios_menu_fontes(&mt, &me)) {
        detail_selecionar_episodio(mt, me);
        pedReproduzir = 1; pedReproduzirExterno = 0;
      }
    }
    return;
  }

  // A FICHA DA PESSOA come os eventos enquanto esta aberta. Ela e outra tela e
  // nao uma secao desta: deixar a tela de titulo continuar respondendo por
  // baixo faria a seta mover duas coisas ao mesmo tempo.
  //
  // O `return` no fim deste bloco e o que faz isso valer. Ele ja existia, mas a
  // chave que o abria englobava TAMBEM os dois blocos abaixo — as setas em
  // "Avaliações" e a navegacao/OK de "Mais como este" e "Coleção" estavam
  // dentro de `if (pessoaAberta)` exigindo `!pessoaAberta`, ou seja, nunca
  // rodavam. Era por isso que nao dava para andar nem abrir nada nas
  // recomendacoes: o codigo estava escrito e era inalcancavel.
  // SEGURAR OK NA FILMOGRAFIA, NA LISTA DA SAGA OU NAS RECOMENDACOES = o menu do
  // cartaz. Filmografia e saga sao telas proprias: o gesto decide na soltura.
  // Nas Recomendacoes o resto da pagina segue como estava (OK no KEYDOWN arma o
  // okDesceEm); aqui so se mede o limiar, que detail_atualizar dispara.
  { int r = ctxhold_evento(&holdLista, e, listaAceitaMenu());
    if (r == CTXH_LONGO) {
      if (menuNaLista()) { okLimpar(); return; }
      r = CTXH_TOQUE;
    }
    if (colListaAberta || pessoaAberta) {
      if (r == CTXH_CONSUMIDO) return;
      if (r == CTXH_TOQUE) {
        if (colListaAberta) abrirParteColecao(); else abrirCredito();
        return;
      }
    } }
  if (colListaAberta) { eventoListaColecao(e); return; }
  if (pessoaAberta) {
    if (e->type != SDL_KEYDOWN) return;
    { int n = pessoa_n_creditos();
      switch (e->key.keysym.sym) {
        // Coluna 0 da filmografia: a barra lateral por cima (dono, 03/10);
        // antes a ESQUERDA voltava para o ultimo da linha de cima.
        case SDLK_LEFT:
          if (pessoaFoco % pessoaColunas() == 0) pediuMenu = 1;
          else pessoaFoco--;
          return;
        case SDLK_RIGHT: if (pessoaFoco + 1 < n) pessoaFoco++; return;
        case SDLK_UP:
          if (pessoaFoco >= pessoaColunas()) pessoaFoco -= pessoaColunas();
          if (pessoaFoco / pessoaColunas() < pessoaLinha) pessoaLinha--;
          return;
        case SDLK_DOWN:
          if (pessoaFoco + pessoaColunas() < n) pessoaFoco += pessoaColunas();
          // A grade ROLA quando o foco passa da segunda linha visivel. Duas
          // linhas cabem na tela; a terceira em diante entra empurrando.
          if (pessoaFoco / pessoaColunas() > pessoaLinha + 1) pessoaLinha++;
          return;
        case SDLK_ESCAPE:
        case SDLK_BACKSPACE:
        case SDLK_DELETE:
        case SDLK_AC_BACK: pessoaAberta = 0; return;
        case SDLK_RETURN:
        case SDLK_KP_ENTER: abrirCredito(); return;
        default: break;
      } }
    if (e->key.keysym.scancode == NV_SCANCODE_BACK) pessoaAberta = 0;
    return;
  }
  // Cinema B: no hero, Baixo abre as secoes; nelas, todas as teclas sao dele.
  if (cbAtivo() && !lowerList && !studioBrowse && comInteiro < 0 && !amtui_aberta() &&
      !sinopse_aberta() && !episodios_menu_aberto() && cbEvento(e)) return;
    // A aba "Mais como este" e uma LISTA VERTICAL dentro da fileira do elenco.
  // Enquanto ela estiver aberta, cima/baixo andam nela em vez de trocar de
  // fileira — e o mesmo que o web faz, onde a lista tem foco proprio.
  // No painel de notas por episodio, esquerda/direita trocam de TEMPORADA.
  if (e->type == SDL_KEYDOWN && foco.fileira == SEC_ELENCO && !pessoaAberta &&
      abaIdDe(abaInfo) == ABA_AVALIACOES && ehSerie() &&
      extras_n_temporadas() > 0) {
    int nt = extras_n_temporadas();
    // Os graficos abaixo trocam junto, na hora, se ja estavam abertos.
    if (e->key.keysym.sym == SDLK_RIGHT && ratTemp + 1 < nt) { ratTemp++; if (audAberta) abrirAudiencia(); return; }
    if (e->key.keysym.sym == SDLK_LEFT  && ratTemp > 0)      { ratTemp--; if (audAberta) abrirAudiencia(); return; }
  }

  // "Colecao" na serie: o MESMO mini card do filme, e o OK abre a lista.
  // "Mais como este" continua a fileira horizontal de cartazes.
  if (e->type == SDL_KEYDOWN && foco.fileira == SEC_ELENCO && !pessoaAberta &&
      (abaIdDe(abaInfo) == ABA_RELACIONADOS || abaIdDe(abaInfo) == ABA_COLECAO)) {
    int col = (abaIdDe(abaInfo) == ABA_COLECAO);
    int n = col ? 1 : extras_n_relacionados();
    if (n > 7) n = 7;
    switch (e->key.keysym.sym) {
      case SDLK_RIGHT: if (!col && relFoco + 1 < n) { relFoco++; return; } break;
      case SDLK_LEFT:  if (!col && relFoco > 0)     { relFoco--; return; } break;
      case SDLK_RETURN:
      case SDLK_KP_ENTER: {
        if (col) {
          abrirListaColecao();
        } else {
          const char *id = extras_relacionado_imdb(relFoco);
          // "tmdb:<id>" = recomendacao do TMDB (tmdb_use_more_like_this): nao
          // tem imdb ate a meta chegar, entao abre pelo id do TMDB direto.
          if (!strncmp(id, "tmdb:", 5))
            desc_pedir_titulo_semente("", atol(id + 5), ehSerie() ? "tv" : "movie",
                                      extras_relacionado_titulo(relFoco), extras_relacionado_ano(relFoco),
                                      extras_relacionado_poster(relFoco));
          else {
            int alvo = cat_indice_por_imdb(id);
            if (alvo >= 0) pedAbrir = alvo;
            else if (id[0]) desc_pedir_titulo_semente(id, 0, ehSerie() ? "series" : "movie", extras_relacionado_titulo(relFoco),
                                                      extras_relacionado_ano(relFoco),
                                                      extras_relacionado_poster(relFoco));
          }
        }
        return; }
      default: break;
    }
    // CIMA no primeiro item e BAIXO no ultimo caem no comportamento normal e
    // saem da lista — senao o foco fica preso nela.
  }



  if (e->type == SDL_KEYDOWN && (e->key.keysym.sym == SDLK_RETURN ||
                                 e->key.keysym.sym == SDLK_KP_ENTER)) {
    if (!okDesceEm) {
      okDesceEm = SDL_GetTicks();
      okTecla = okgesto_id(e);
      okBloqueadoEntrada = heroSpecAtivo() && rolagemTransitando();
      okAcaoArmada = nivel == 0 && heroSpecAtivo() && !focoVersao && focoServidor < 0 && !focoAmigos &&
                     !faroldetalhe_focado() ? acaoEm(botao) : -1;
      if (focoPrimario()) {
#ifdef NV_TPK
        okPrimarioTpk = tpkteclas_inicio_ok(e, okDesceEm, ponteiro_ok_longo());
#endif
        armarPrimario();
      } else if (okAcaoArmada >= 0) heroSpecAlvo(&okAlvo);
      else okAlvo.tem = 0;
    }
    return;
  }
  if (e->type == SDL_KEYUP && (e->key.keysym.sym == SDLK_RETURN ||
                               e->key.keysym.sym == SDLK_KP_ENTER)) {
    Uint32 dur;
    // SOLTAR sem ter PRESSIONADO nao e clique. Sem esta guarda o detalhe
    // reproduzia sozinho ao ser aberto: o OK apertado na home entrega o KEYDOWN
    // a home (que abre o detalhe) e o KEYUP JA CHEGA AQUI, com nivel 0 e botao
    // 0 — que e exatamente "Reproduzir". Da para ver como o dono descreveu:
    // "clica num titulo e ele ja clica duas vezes e inicia".
    //
    // Antes isto nao aparecia porque o botao morava no nivel 1 e o KEYUP orfao
    // caia em nenhum caso. Passar os botoes para o nivel 0 (que e onde o web os
    // poe) descobriu o defeito que ja existia.
    if (!okDesceEm) return;
    // A soltura de OUTRA tecla fisica de OK nao conclui este gesto.
    if (okTecla && okgesto_id(e) != okTecla) return;
    if (okBloqueadoEntrada) { okLimpar(); return; }
    if (rolagemReacao>=0 && !rolagemReacaoValida(foco.coluna)) {
      rolagemReacao=-1;
      okLimpar();
      return;
    }
    dur = ponteiro_ok_longo() ? NV_HOLD_MS : SDL_GetTicks() - okDesceEm;
#ifdef NV_TPK
    TpkInicioOk inicioPrimario = okPrimarioTpk;
#endif
    // Solto o OK, "Solte para abrir opcoes" sai ja: os 400 ms do vencimento dela
    // passavam por cima da folha de Fontes abrindo.
    if (dur >= 150u) ilha_atividade("", -1.0f);
    { int armada = okAcaoArmada;
      HeroAlvo alvo = okAlvo;
      okLimpar();
      okAcaoArmada = armada; okAlvo = alvo; }
    if (nivel == 0 && focoVersao) {
      if (topoFonteDisponivel()) pedFontes = 1;
      else focoVersao=0;
    } else if (nivel == 0 && focoTrava) {
      const CatItem *ciTr = cat_item(idx);
      if (ehSerie() && ciTr && ciTr->imdb[0] &&
          travaui_chip_texto(ciTr->imdb, NULL, 0, NULL, NULL)) {
        trailer_fechar();
        travaui_abrir(ciTr, idx);
      } else {
        focoTrava = 0;
      }
    } else if (nivel == 0 && focoServidor >= 0) { pedFontes = 1; fonteServidorPedida = focoServidor; }
    else if (nivel == 0 && focoAmigos) {
      // A lista do que cada amigo achou, AQUI (dono, 06/10/2026), e nao mais a
      // aba Atividade do painel — que repetia so "viu".
      AmigosTitulo at;
      int ut, ue;
      if (amigosDoTitulo(&at)) {
        ultimoEpisodio(&ut, &ue);
        amtui_abrir(&at, ut, ue, tituloDe(idx));
      }
    } else if (nivel == 0 && faroldetalhe_focado()) {
      long pTmdb = 0; int elCol = -1;
      char pNome[96], pFoto[256];
      int seloTipo = -1; int32_t seloId = 0; char seloFio[64];
      int ac = faroldetalhe_ativar_id(&pTmdb, &elCol, pNome, sizeof pNome, pFoto,
                                      sizeof pFoto, &seloTipo, seloFio,
                                      sizeof seloFio, &seloId);
      if (ac == FD_ACAO_PESSOA) {
        const CatItem *ci = cat_item(idx);
        if (pTmdb > 0) detail_mostrar_pessoa(pTmdb, pNome, pFoto);
        else if (ci && elCol >= 0 && elCol < ci->nElenco) pessoaBuscar(ci, elCol);
        else { trailer_fechar(); pedExplorar = 1; }
      } else if (ac == FD_ACAO_EXPLORAR) {
        trailer_fechar();
        pedExplorar = 1;
        pedExplorarSelo = seloTipo;
        pedExplorarSeloId = seloId;
        snprintf(pedExplorarFio, sizeof pedExplorarFio, "%s", seloFio);
      }
    } else if (nivel == 0) {
      // Ordem FIXA: primario, adicionar a lista, marcar como visto, fontes.
      //
      // O botao do olho caia no `else` e abria a folha de FONTES — ele nunca
      // marcou nada, apesar do icone. Agora tem pedido proprio.
      int acao = acaoEm(botao);
      if (heroSpecAtivo() && okAcaoArmada >= 0) {
        // A acao armada no KEYDOWN; se ela saiu da linha no meio, nada.
        int b, existe = 0;
        for (b = 0; b < nBotoes(); b++) if (acaoEm(b) == okAcaoArmada) existe = 1;
        acao = okAcaoArmada;
        okAcaoArmada = -1;
        if (!existe) return;
      }
      okAcaoArmada = -1;
      if (heroSpecAtivo() && acao != ACAO_PRIMARIO) {
        // Hero [spec]: segurar uma acao que nao e o primario nao faz nada.
        if (det_ok_soltar(0, dur, NV_HOLD_MS) == DET_OK_AGIR) heroSpecAgir(acao, &okAlvo);
        okAlvo.tem = 0;
      } else if (acao == ACAO_PRIMARIO) {
        const CatItem *ci = cat_item(idx);
        int total = 0, vistos = 0;
        extras_progresso_serie(&vistos, &total);
#ifdef NV_TPK
        dur = tpkteclas_duracao_ok(inicioPrimario, e, SDL_GetTicks(), ponteiro_ok_longo(), dur);
#endif
        if (heroSpecAtivo() ? det_ok_soltar(1, dur, NV_HOLD_MS) == DET_OK_FONTES : dur >= NV_HOLD_MS)
          pedFontes = 1;
        else if (ci && ehSerie() && rewatch_ativa(ci->imdb) &&
                 !episodioAlvo(NULL, NULL, NULL))
          rewatchui_abrir(ci, RW_ORIGEM_TITULO, 0, 0);
        else if (ci && ehSerie() && !rewatch_ativa(ci->imdb) && total > 0 && vistos >= total)
          rewatchui_abrir(ci, RW_ORIGEM_TITULO, 0, 0);
        else pedirPlayPrimario();

#ifdef NV_DESKTOP_UI
      } else if (acao == ACAO_TRAILER && layout_desktop_ativo()) {
        tocarTrailerCheio(0);
#endif
      } else if (acao == ACAO_INICIO) {
        // "Assistir do comeco" (issue #46): mesmo caminho do primario, mas o
        // roteador zera a retomada DESTA sessao depois de armar o episodio.
        pedDoInicio = 1;
      } else if (acao == ACAO_LEMBRAR) {
        // Liga/desliga na hora e GRAVA. Nao ha confirmacao nem folha: o estado
        // volta no proprio rotulo do botao, que e o unico lugar onde o dono
        // vai procurar por ele.
        const CatItem *ci = cat_item(idx);
        if (ci && ci->imdb[0]) {
          agenda_alternar_lembrete(ci->imdb);
          lembreteEm = SDL_GetTicks();
        }
      } else if (acao == ACAO_LISTA) {
        pedMarcar = 1;
      } else if (acao == ACAO_NOTA) {
        notaAbrir();
      } else if (acao == ACAO_ASSISTIDO) {
        const CatItem *ci = cat_item(idx);
        pedirAssistido(ci ? ci->imdb : "", ci ? ci->tipo : "", !(ci && cat_visto(ci)));
      } else if (acao == ACAO_TRAVAR) {
        trailer_fechar();
        travaui_abrir(cat_item(idx), idx);
      } else if (acao == ACAO_JUNTOS) {
        // A folha "Assistir juntos" (juntosui) para o episodio do primario.
        int t0 = 0, e0 = 0, de = 0;
        f10SalvarFocoDetalhe();
        trailer_fechar();
        if (ehSerie()) episodioAlvo(&t0, &e0, &de);
        juntosui_abrir_folha(idx, t0, e0);
      } else if (acao == ACAO_MAIS) {
        int d[DMAIS_N];
        maisInstantaneo(0, 0);
        maisDisponiveis(d);
        detmais_estilo_cb(cbAtivo());
        detmais_abrir(d);
      } else {
        pedFontes = 1;
      }
    } else if (heroSpecAtivo() && (rolagemTransitando() || !secaoN(foco.fileira))) {
      return;
    } else if (heroSpecAtivo() && foco.fileira == SEC_ABAS_INFO) {
      if (dur < NV_HOLD_MS) rolagemAbrirAba();
    } else if (heroSpecAtivo() && foco.fileira == SEC_NOTAS && rolagemColunaNumeros(foco.coluna) >= 0) {
      return;
    } else if (heroSpecAtivo() && foco.fileira == SEC_NOTAS && rolagemTemNotasEp() && secaoN(SEC_EPISODIOS)) {
      if (rolagemReacao >= 0) {
        if (dur < NV_HOLD_MS) rolagemReacaoAtivar(foco.coluna,rolagemReacao);
        return;
      }
      const CatEp *ep = cat_episodio(idx, epAbsoluto(foco.coluna));
      const CatItem *ci = cat_item(idx);
      if (ci && ep && dur < NV_HOLD_MS) {
        HeroAlvo alvo;
        heroSpecAlvo(&alvo);
        alvo.temEp = 1; alvo.t = ep->temporada; alvo.e = ep->episodio;
        heroSpecAgir(ACAO_NOTA, &alvo);
      }
    } else if (foco.fileira == SEC_NOTAS) {
      // The summary has no OK action; retain the personal/friends actions.
      int c=foco.coluna-(notaMedia()->n>0 ? 1 : 0), nf=0;
      while (notaFonte(nf)>=0) nf++;
      if (c==nf) notaAbrir();
      else if (c>nf) pedAmigos=1;
    } else if (foco.fileira == SEC_RELACIONADOS) {
      // Recomendacoes de filme e serie: abre do catalogo quando ja temos
      // meta, senao pede pelo tipo correto e o roteador
      // termina quando chegar. "tmdb:<id>" = recomendacao do TMDB.
      const char *id = extras_relacionado_imdb(foco.coluna);
      if (!strncmp(id, "tmdb:", 5))
        desc_pedir_titulo_semente("", atol(id + 5), ehSerie() ? "tv" : "movie",
                                  extras_relacionado_titulo(foco.coluna), extras_relacionado_ano(foco.coluna),
                                  extras_relacionado_poster(foco.coluna));
      else {
        int alvo = id[0] ? cat_indice_por_imdb(id) : -1;
        if (alvo >= 0) pedAbrir = alvo;
        else if (id[0]) desc_pedir_titulo_semente(id, 0, ehSerie() ? "series" : "movie", extras_relacionado_titulo(foco.coluna),
                                                  extras_relacionado_ano(foco.coluna),
                                                  extras_relacionado_poster(foco.coluna));
      }
    } else if (foco.fileira == SEC_MUSICAS) {
      const CatItem *ci = cat_item(idx);
      static MusAlbum album;
      if (!heroSpecAtivo()) musAbrir();
      // OK curto toca a previa da faixa (ou abre o album quando ela nao tem);
      // OK SEGURADO abre o album sempre — sem ele, um album com todas as
      // faixas tocaveis ficava sem caminho pelo controle: o curto so tocava e
      // o longo nao fazia nada.
      else if (ci && musEstadoAtual(&album) == MUS_PRONTO &&
               (dur >= NV_HOLD_MS ||
                (dur < NV_HOLD_MS && !musicaui_previa_faixa(&album,ci->imdb,musTemp(),foco.coluna))))
        musAbrir();
    } else if (foco.fileira == SEC_COLECAO) {
      abrirListaColecao();
    } else if (foco.fileira == SEC_PROGTEMP) {
      if (heroSpecAtivo()) {
        const CatEp *ep = cat_episodio(idx,epAbsoluto(foco.coluna));
        if (!ep || dur >= NV_HOLD_MS) return;
        foco.colunaLembrada[SEC_PROGTEMP] = foco.coluna;
        foco.fileira = SEC_EPISODIOS;
        epAncora = foco.colunaLembrada[SEC_EPISODIOS] = foco.coluna;
        if (ajustes_fonte_manual()) {
          pedFontes = 1; pedFontesT = ep->temporada; pedFontesE = ep->episodio;
        } else { pedReproduzir = 1; pedReproduzirExterno = 0; }
      } else progAbrirTemporada(foco.coluna);
    } else if (foco.fileira == SEC_TEMPORADAS && ehShuffle(foco.coluna)) {
      // Botao de episodio aleatorio: toque curto ou longo, o gesto e o mesmo.
      tocarAleatorio();
    } else if (foco.fileira==SEC_TEMPORADAS && foco.coluna>=colTemp(nTemporadasReais())) {
      if (temporadaLembrete(foco.coluna)) {
        const CatItem *ci=cat_item(idx); if (ci) agenda_alternar_lembrete(ci->imdb);
      } else { ajustes_detalhe_alternar_spoilers(); epRevelaT=epRevelaE=-1; }
    } else if (foco.fileira == SEC_TEMPORADAS && dur >= NV_HOLD_MS) {
      // PRESSAO LONGA NA ABA: o menu da temporada (issue #108, "Pressing
      // 'Season' brings up option to mark all as watched"). O toque curto
      // continua trocando de aba — e o gesto de todo dia, e o de marcar a
      // temporada inteira nao pode sair por engano num OK comum. A aba
      // segurada passa a ser a escolhida, para os checks que mudarem estarem
      // na lista que aparece por tras.
      temporada = posTemp(foco.coluna);
      irParaTemporada(temporada, 0);
      episodios_menu_temporada(idx, temporadaEm(posTemp(foco.coluna)));
    } else if (foco.fileira == SEC_TEMPORADAS) {
      // Trocar de aba BUSCA a temporada. Antes so mudava o realce e a lista
      // continuava a mesma, o que fazia a aba parecer quebrada.
      temporada = posTemp(foco.coluna);
      irParaTemporada(temporada, 1);
    } else if (foco.fileira == SEC_ELENCO && abaIdDe(abaInfo) == ABA_ELENCO) {
      // OK num rosto abre a FILMOGRAFIA da pessoa. E o `openCastDetail` do web
      // (metaDetailsScreen.js:6165); aqui o OK no elenco nao fazia nada.
      const CatItem *ci = cat_item(idx);
      if (ci && foco.coluna >= 0 && foco.coluna < ci->nElenco) {
        if (ci->elenco[foco.coluna].tmdb > 0)
          detail_mostrar_pessoa(ci->elenco[foco.coluna].tmdb,
                                ci->elenco[foco.coluna].nome,
                                ci->elenco[foco.coluna].foto);
        else pessoaBuscar(ci, foco.coluna);
      }
    } else if (foco.fileira == SEC_ABAS_INFO) {
      abaInfo = foco.coluna;
    } else if (foco.fileira == SEC_COMENTARIOS && foco.coluna < nPilulasCom()) {
      // "Série | Episódio": a pilula escolhe a fonte dos cartoes (ver a nota
      // em detail_atualizar sobre por que nao e ao passar o foco).
      comentEp = foco.coluna;
      // Segurar OK em "Episódio": escolher temporada e episodio nas proprias
      // fileiras da pagina; o OK de la devolve o foco para ca.
      if (comentEp && dur >= NV_HOLD_MS) comentariosEscolher();
    } else if (foco.fileira == SEC_FRASES ||
               (foco.fileira == SEC_COMENTARIOS && foco.coluna-nPilulasCom()==nCartoesCom())) {
      // Fluxo 02 (Lote 4, x22br): no hero [spec] a frase abre o leitor cheio,
      // sem a lista de baixo — Esq/Dir dentro dele trocam de frase.
      if (heroSpecAtivo() && foco.fileira == SEC_FRASES && foco.coluna < seriefrases_n()) {
        fraseAbrirLeitor(foco.coluna);
      } else {
      lowerList=foco.fileira==SEC_FRASES ? 2 : 1;
      lowerCursor=lowerList==2 ? foco.coluna : 0;
      lowerScroll=lowerScrollVel=lowerTarget=0;
#ifdef NV_TOUCH_UI
      toquerol_limpar(&toqueLower);
#endif
      if (lowerList==1 && !(ehSerie() && comentEp)) {
        const CatItem *ci=cat_item(idx);
        if (ci) extras_pedir_comentarios_ep(ci->imdb,0,0);
      }
      }
    } else if (foco.fileira == SEC_COMENTARIOS) {
      int ep=ehSerie() && comentEp, c=foco.coluna-nPilulasCom();
      if (!heroSpecAtivo()) comAbrir(c);
      else if (!extras_comentario_spoiler(ep,c)) comAbrirLeitor(ep,c);
    } else if (foco.fileira == SEC_TRAILERS) {
      // OK num trailer. Onde ha pagina (Samsung), o trailer toca AQUI, em
      // tela cheia e com som, atras do canvas (trailer.h) — era o #82: o
      // navegador da TV abria por cima e a pessoa nao sabia voltar. Na LG
      // continua o navegador do webOS: o app nativo nao tem onde embutir um
      // player do YouTube.
      //
      // Som: so onde a fonte tem (LG). Na Samsung a tela cheia e muda — a
      // Apple la e so video e o dono nao quer troca para o YouTube por som.
      // No .tpk a tela cheia tem som, e por isso o IMDb (MP4 com audio) vem
      // antes da Apple (so video) em Automatico — trailerFonte(..., 1), #178.
      tocarTrailerCheio(foco.coluna);
    } else if (foco.fileira == SEC_ESTUDIOS) {
      // OK num logo abre o browse daquela produtora/rede no vertudo — e a
      // mesma pasta sintetica TMDB que as colecoes usam (issue #44), montada
      // na hora. Sem id numerico nao ha endpoint para chamar: o OK nao faz
      // nada em vez de adivinhar pelo nome.
      //
      // vertudo_colecao guarda o PONTEIRO da pasta, nao uma copia — por isso a
      // struct e estatica e nao local.
      abrirEstudio(foco.coluna);
    } else if (foco.fileira == SEC_EPISODIOS) {
      // PRESSAO LONGA ABRE O MENU DE VISTO; o toque curto continua abrindo as
      // fontes, que e o que este card sempre fez.
      //
      // "marcar este / ate aqui / a temporada inteira" existia desde a 1.0.25 e
      // era INALCANCAVEL daqui: o menu so vivia dentro da folha de episodios, e
      // a folha so abre de dentro do player. Quem estava na pagina de detalhe —
      // que e onde qualquer um iria procurar — segurava o card e via as fontes.
      const CatEp *ep = cat_episodio(idx, epAbsoluto(foco.coluna));
      if (comPicando) {
        if (!ep || !travaui_abrir_espera_ep(idx, ep->temporada, ep->episodio))
          comentariosVoltar();
      } else if (dur >= NV_HOLD_MS && ep && travaui_abrir_espera_ep(idx, ep->temporada, ep->episodio)) {
      } else if (dur >= NV_HOLD_MS && epOculto(ep)) {
        epRevelaT = ep->temporada; epRevelaE = ep->episodio;
      } else if (dur >= NV_HOLD_MS && ep)
        episodios_menu_visto(idx, ep->temporada, ep->episodio, ep->nome);
      else
      {
        // ORBITA V2 (Fluxo 02, E-06): episodio JA VISTO pede "Play from the
        // beginning" antes de recomecar. A confimacao e a mesma do More
        // (vcR3S), com o alvo travado no episodio do card — nao no primario.
        const CatItem *ciEp = cat_item(idx);
        if (heroSpecAtivo() && ep && ciEp && dur < NV_HOLD_MS &&
            vistoep_estado(ciEp->imdb, ep->temporada, ep->episodio) == 1 &&
            !(ciEp->progresso > 0 && ciEp->temporada == ep->temporada && ciEp->episodio == ep->episodio) &&
            !rewatch_ativa(ciEp->imdb)) {
          char kick[200], erot[48];
          heroSpecEpRotulo(erot, sizeof erot, ep->temporada, ep->episodio);
          if (ep->nome[0]) snprintf(kick, sizeof kick, "%s · %s", erot, ep->nome);
          else snprintf(kick, sizeof kick, "%s", erot);
          confObraFixarEx(ciEp, ep->temporada, ep->episodio, 1);
          rewatchui_confirmar_abrir(ciEp->imdb, kick, 0, ep->temporada, ep->episodio);
          return;
        }
        // ISSUE #57, SEGUNDA VOLTA. O toque curto no card do episodio abria a
        // folha de fontes SEMPRE — e este e o card em que uma pessoa aperta OK
        // para retomar uma serie. "Retomar" acabava em "escolha um link de
        // novo", que e a descricao do relator palavra por palavra.
        //
        // A PRIMEIRA CORRECAO SO VALEU PARA METADE DAS PESSOAS, e o relator
        // voltou dizendo que o defeito continuava. Ela tocava direto apenas
        // quando havia fonte LEMBRADA (fontepref_tem), e fontepref_guardar() e
        // chamado num unico lugar: quando a pessoa escolhe a fonte NA MAO, na
        // folha (app.c, em stream_folha_escolheu). O que o automatico escolhe
        // nao vira preferencia, de proposito. Ou seja: quem nunca abriu a folha
        // nunca tinha preferencia, caia no `else` e via a folha de novo — a
        // condicao da correcao excluia exatamente quem mais reclamava.
        //
        // Agora toca sempre, que e o que "Retomar" quer dizer. Se o app sabe
        // escolher fonte sozinho na PRIMEIRA reproducao, sabe escolher na
        // retomada; nao ha nada a perguntar aqui. A lembrada, quando existe,
        // continua indo para a frente da fila de verificacao em app.c.
        //
        // A FOLHA NAO FICOU INALCANCAVEL, que era a razao de ela estar neste
        // toque: o hold neste mesmo card abre o menu do episodio, que tem
        // "Fontes deste episodio" (episodios.c), e o hold no botao primario
        // abre a folha do titulo (ver o ramo de NV_HOLD_MS acima). Quem quer
        // trocar de fonte tem dois caminhos; quem quer continuar vendo tem o
        // toque curto, que e o caso comum.
        if (ajustes_fonte_manual() && ep) {
          pedFontes = 1;
          // O card e o alvo, mesmo com o foco ja fora da fileira quando a
          // folha fechar — a escolha tem de tocar ESTE episodio (#513).
          // Sem CatEp (foco alem da lista) nao ha episodio para travar.
          pedFontesT = ep->temporada; pedFontesE = ep->episodio;
        } else { pedReproduzir = 1; pedReproduzirExterno = 0; }
      }
    }
    return;
  }

  if (e->type != SDL_KEYDOWN) return;
  SDL_Keycode k = e->key.keysym.sym;

  if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE ||
      k == SDLK_DELETE) {
    pessoaBuscaCancelar();
    if (comPicando) comentariosVoltar();
    else if (acoesAgrupadas() && maisAcoes && nivel == 0) { maisAcoes = 0; botao = temInicio() ? 1 : 0; }
    else if (focoVersao) { focoVersao = 0; botao = 0; }
    else if (focoTrava) { focoTrava = 0; botao = 0; }
    else if (faroldetalhe_focado()) { faroldetalhe_focar(0); botao = 0; }

    else if (nivel && heroSpecAtivo()) {
      // A CADEIA DE BACK DE CADA ESTILO (Fluxo 02, Lote 5): Tabs e Showcase
      // sobem item -> barra de abas -> hero -> fora; Orbit e Stage vao direto
      // ao hero (no palco, Cima de qualquer fileira volta a ele).
      // A aba vazia aberta (B-05) e o degrau "item" das Tabs/Showcase: o 1o
      // Back fecha so o painel e o foco fica no chip; o 2o volta ao hero.
      if ((estiloTabs() || estiloVitrine()) && foco.fileira == SEC_ABAS_INFO && rolagemAba >= 0) {
        rolagemAba = rolagemReacao = -1;
      } else if ((estiloTabs() || estiloVitrine()) && foco.fileira != SEC_ABAS_INFO) {
        int origem = foco.fileira;
        foco.colunaLembrada[foco.fileira] = foco.coluna;
        foco.fileira = SEC_ABAS_INFO;
        // A aba que corresponde a fileira de onde a pessoa veio (Back de
        // Episodes pousa no chip Episodes, nao no lembrado de outra secao).
        int chip = -1;
        for (int a = 0; a < N_ABAS_ROLAGEM; a++)
          if (rolagemSecaoDaAba(a) == origem) { chip = a; break; }
        foco.coluna = chip >= 0 ? chip : foco.colunaLembrada[SEC_ABAS_INFO];
        if (foco.coluna >= secaoColunas(SEC_ABAS_INFO)) foco.coluna = secaoColunas(SEC_ABAS_INFO) - 1;
        if (foco.coluna < 0) foco.coluna = 0;
        rolagemAba = rolagemReacao = -1;
      } else {
        foco.colunaLembrada[foco.fileira] = foco.coluna;
        nivel = botao = rolagemDoHero = 0;
        rolagemAba = rolagemReacao = -1;
      }
    }
    else if (carro && carCheia) carCheia = 0;   // tela cheia no topo -> cartao
    else if (trilhaVolta == nVolta) {
      trilhaVolta = -1;
      trilhas_voltar_do_titulo();
      if (nVolta > 0) { pedAbrir = voltaPilha[--nVolta]; voltando = 1; restaurarVolta = 1; }
      else { saindo = 1; pediuMenu = 0; pedReproduzir = 0; pedDoInicio = 0; pedReproduzirExterno = 0; }
    }
    else if (nVolta > 0) { pedAbrir = voltaPilha[--nVolta]; voltando = 1; restaurarVolta=1; }   // volta ao titulo de onde veio
    else { saindo = 1; pediuMenu = 0; pedReproduzir = 0; pedDoInicio = 0; pedReproduzirExterno = 0; }   // Voltar nao abre um menu pedido antes
    return;
  }
  if (nivel == 0 && heroSpecAtivo()) {
    // HERO [spec]: uma linha so, sem wrap. Cima foca a ilha do relogio;
    // Esquerda no primario pede o menu lateral; Baixo entra nas secoes.
    focoVersao = 0; focoTrava = 0; focoServidor = -1; focoAmigos = 0;
    if (faroldetalhe_focado()) faroldetalhe_focar(0);
    if (k == SDLK_UP) { if (!e->key.repeat && detail_relogio_navegavel()) pediuRelogio = 1; return; }
    // CB-23 · cartao do carrossel: passando da ponta da linha, o titulo
    // vizinho da fileira; Baixo so estica o cartao ate o Hero (M-13).
    if (k == SDLK_RIGHT) {
      if (carro && !carCheia && botao >= nBotoes() - 1) { carPasso(1); return; }
      botao = det_mover(botao, nBotoes(), 1); return;
    }
    if (k == SDLK_LEFT) {
      if (botao > 0) botao = det_mover(botao, nBotoes(), -1);
      else if (carro && !carCheia && carPos > 0) carPasso(-1);
      else if (!(carro && !carCheia)) pediuMenu = 1;
      return;
    }
    if (k == SDLK_DOWN && carro && !carCheia) { carCheia = 1; return; }
    if (k != SDLK_DOWN) return;
    sincronizarEpisodioPadrao();
    epEscolhido = 1;
    for (int o = 0; o < N_ORDEM; o++) {
      int r = ordemSecoes()[o];
      if (r == SEC_TEMPORADAS) continue;
      if (secaoPresente(r)) {
        int alvo = foco.colunaLembrada[r];
        if (alvo >= secaoColunas(r)) alvo = secaoColunas(r) - 1;
        if (alvo < 0) alvo = 0;
      // SHOWCASE (Lote 5 · L3G4Tb): a entrada em Episodes cai no PROXIMO A
      // VER, nao no episodio lembrado — a vitrine sempre abre no que falta.
      if (estiloVitrine() && r == SEC_EPISODIOS) {
        const CatItem *ci = cat_item(idx);
        for (int q = 0; q < epVisiveis(); q++) {
          const CatEp *ep = cat_episodio(idx, epAbsoluto(q));
          if (ep && ci && vistoep_estado(ci->imdb, ep->temporada, ep->episodio) != 1) { alvo = q; break; }
        }
      }
        foco.fileira = r; foco.coluna = alvo; nivel = 1;
        rolagemDestino = topoSec[r];
        rolagemDoHero = rolagemDestino > 0 && scrollY < 1 && !anim_politica_reduzida;
        rolagemEntrada = rolagemDoHero ? 0 : 1;
        break;
      }
    }
    return;
  }
  if (nivel == 0) {
    if (faroldetalhe_focado() && faroldetalhe_n_selos() <= 0) faroldetalhe_focar(0);
    int estavaFarol = faroldetalhe_focado();
    if (estavaFarol) {
      if (faroldetalhe_tecla(k, &pediuMenu)) return;
      if (k == SDLK_UP) {
        AmigosTitulo at;
        const CatItem *ciTr = cat_item(idx);
        int temTr = ehSerie() && ciTr && ciTr->imdb[0] &&
                    travaui_chip_texto(ciTr->imdb, NULL, 0, NULL, NULL);
        faroldetalhe_focar(0);
        if ((detalheRetrato() || heroServidor()) && amigosDoTitulo(&at)) focoAmigos = 1;
        else if (servidoresDisponiveis) {
          for (int p = 0; p < 3; p++) if (servidoresDisponiveis & (1 << p)) { focoServidor = p; break; }
        } else if (topoVersao() && topoFonteDisponivel()) focoVersao = 1;
        else if (temTr) focoTrava = 1;
        return;
      }
      if (k != SDLK_DOWN) return;
      { int temSec = 0;
        for (int o = 0; o < N_ORDEM; o++) {
          int r = ordemSecoes()[o];
          if (ehSerie() && r == SEC_TEMPORADAS && secaoColunas(SEC_EPISODIOS) > 0) r = SEC_EPISODIOS;
          if (secaoColunas(r) > 0) { temSec = 1; break; }
        }
        if (!temSec) return;
        faroldetalhe_focar(0); }
    }
    int temTravaChip = 0;
    { const CatItem *ciTr = cat_item(idx);
      temTravaChip = ehSerie() && ciTr && ciTr->imdb[0] &&
                     travaui_chip_texto(ciTr->imdb, NULL, 0, NULL, NULL); }
    int estavaVersao=focoVersao;
    if (focoVersao && !topoFonteDisponivel()) focoVersao=0;
    if (focoVersao) {
      if (k == SDLK_UP) { focoVersao = 0; botao = 0; return; }
      if (k == SDLK_DOWN) {
        focoVersao = 0;
        if (temTravaChip && !heroServidor() && travaRect.w > 0.0f &&
            travaRect.y > versaoRect.y + 10.0f) {
          focoTrava = 1;
          return;
        }
      } else if (k == SDLK_RIGHT) {
        focoVersao = 0;
        if (temTravaChip && !heroServidor()) focoTrava = 1;
        else botao = 1;
        return;
      } else return;
    }
    int estavaTrava = focoTrava;
    if (focoTrava && !temTravaChip) focoTrava = 0;
    if (focoTrava) {
      if (k == SDLK_UP) {
        focoTrava = 0;
        if (!heroServidor() && versaoRect.w > 0.0f && travaRect.y > versaoRect.y + 10.0f)
          focoVersao = 1;
        else if (heroServidor() && servidoresDisponiveis) {
          for (int p = 0; p < 3; p++) if (servidoresDisponiveis & (1 << p)) { focoServidor = p; break; }
        }
        return;
      }
      if (k == SDLK_LEFT) {
        if (!heroServidor() && topoVersao() && topoFonteDisponivel() &&
            versaoRect.w > 0.0f && travaRect.y <= versaoRect.y + 10.0f) {
          focoTrava = 0; focoVersao = 1; return;
        }
        pediuMenu = 1;
        return;
      }
      if (k != SDLK_DOWN) return;
      focoTrava = 0;
    }
    if (k == SDLK_DOWN && !estavaFarol && !estavaVersao && !estavaTrava &&
        !servidoresDisponiveis && topoVersao() && topoFonteDisponivel() &&
        !(carro && !carCheia)) {
      focoVersao = 1; return;
    }
    if (k == SDLK_DOWN && !estavaFarol && !estavaVersao && !estavaTrava &&
        !servidoresDisponiveis && temTravaChip && !(carro && !carCheia)) {
      focoTrava = 1; return;
    }
    int desceuServidor = (focoServidor >= 0 || focoAmigos) && k == SDLK_DOWN;
    if (focoServidor >= 0) {
      if (k == SDLK_UP) { focoServidor = -1; return; }
      if (k == SDLK_LEFT || k == SDLK_RIGHT) {
        int step = k == SDLK_LEFT ? -1 : 1;
        for (int p = focoServidor + step; p >= 0 && p < 3; p += step) if (servidoresDisponiveis & (1 << p)) { focoServidor = p; break; }
        return;
      }
      if (k != SDLK_DOWN) return;
      focoServidor = -1;
      if (temTravaChip) { focoTrava = 1; return; }
    } else if (k == SDLK_DOWN && !estavaFarol && !estavaTrava && servidoresDisponiveis && !focoAmigos) {
      for (int p = 0; p < 3; p++) if (servidoresDisponiveis & (1 << p)) { focoServidor = p; return; }
    }
    // CIMA na ilha de amigos volta ao botao em que estava; BAIXO entra nas secoes;
    // ESQUERDA pede o menu lateral como o primeiro botao.
    if (focoAmigos) {
      if (k == SDLK_UP) {
        focoAmigos = 0;
        if (heroServidor() && temTravaChip) focoTrava = 1;
        else for (int p = 0; p < 3; p++) if (servidoresDisponiveis & (1 << p)) { focoServidor = p; break; }
        return;
      }
      if (k == SDLK_LEFT) { pediuMenu = 1; return; }
      if (k != SDLK_DOWN) return;
      focoAmigos = 0;
    } else if (k == SDLK_DOWN && !estavaFarol && !estavaTrava && !(carro && !carCheia)) {
      AmigosTitulo at;
      if ((detalheRetrato() || heroServidor()) && amigosDoTitulo(&at)) { focoAmigos = 1; return; }
    }
    if (k == SDLK_DOWN && !estavaFarol && !heroServidor() && !(carro && !carCheia) &&
        faroldetalhe_focar(1)) return;
    // #407: CIMA no alto da pagina NAO abre mais o painel de Salvos/Avisos.
    // O atalho de cef8c3e8 (alcançar o painel sem tecla AZUL) ficou
    // redundante com o relogio clicavel e com o CH+/AZUL, e a seta no topo da
    // pagina abrindo um menu surpreendia (relato #407, Samsung).
    // #407: CIMA agora FOCA a ilha do relogio; so o OK abre o painel dela.
    if (k == SDLK_UP && !e->key.repeat && detail_relogio_navegavel()) { pediuRelogio = 1; return; }
    // CARROSSEL: a primeira seta para baixo so estica o cartao (ver carCheia).
    if (k == SDLK_DOWN && carro && !carCheia) { carCheia = 1; return; }
    // After leaving a server chip or the friends card, enter sections without resolving from Play.
    if (!estavaFarol && !estavaVersao && !estavaTrava && !desceuServidor && !(carro && !carCheia) &&
        (detalheRetrato() || (k != SDLK_LEFT && k != SDLK_RIGHT)) && navigationMove(k)) return;
    if (k == SDLK_DOWN) {
      sincronizarEpisodioPadrao();
      epEscolhido = 1;
      // Descer do hero cai na primeira fileira FOCAVEL. Num filme nao ha
      // temporadas nem episodios, e parar numa fileira vazia deixava o D-pad
      // sem resposta. Tem de ser secaoColunas e nao secaoN: os trailers sao
      // DESENHADOS mas nao aceitam foco, e um filme sem elenco pousaria neles.
      //
      // A COLUNA VEM DA MEMORIA, nao de zero. Issue #43: cravar 0 aqui jogava
      // fora a temporada e o episodio que detail_abrir semeou em
      // colunaLembrada — a fileira de temporadas abria sempre na primeira aba,
      // e ela e quem trocaria a lista de episodios para a temporada errada no
      // proximo quadro (ver o sincronizador em detail_atualizar).
      for (int o = 0; o < N_ORDEM; o++) {
        int r = ordemSecoes()[o];
        if (ehSerie() && r==SEC_TEMPORADAS && secaoColunas(SEC_EPISODIOS)>0) r=SEC_EPISODIOS;
        if (secaoColunas(r) > 0) {
          int alvo = foco.colunaLembrada[r];
          if (alvo >= secaoColunas(r)) alvo = secaoColunas(r) - 1;
          if (alvo < 0) alvo = 0;
          foco.fileira = r; foco.coluna = alvo; nivel = 1;
          break;
        } }
    }
    else if (k == SDLK_RIGHT) {
      // Carrossel: mais um direita na ponta da linha de botoes e o PROXIMO
      // titulo da fileira (o mesmo gesto do app da Apple).
      if (!detalheRetrato() && botao == 1 && temMais()) maisAcoes = 1;
      if (botao < nBotoes() - 1) botao++;
      else if (carro && !carCheia) carPasso(1);
    }
    else if (k == SDLK_LEFT)  {
      // ESQUERDA no primeiro botao pede a barra lateral, que abre POR CIMA
      // da pagina (app.c). Um toque so. No carrossel ela e o titulo
      // ANTERIOR; so no primeiro da fileira pede a barra.
      if (botao > 0) botao--;
      else if (carro && !carCheia && carPos > 0) carPasso(-1);
      else if (!(carro && carCheia)) pediuMenu = 1;
    }
    if (!detalheRetrato()) maisAcoes = nivel == 0 && botao >= 2;
    else if (acoesAgrupadas()) maisAcoes = nivel == 0 && botao >= 1 + (temInicio() ? 1 : 0);
    return;
  }
  if (heroSpecAtivo()) {
    int episodioNota = foco.fileira == SEC_NOTAS && rolagemColunaNumeros(foco.coluna) < 0 &&
                       rolagemTemNotasEp() && secaoN(SEC_EPISODIOS);
    if (!episodioNota || (rolagemReacao>=0 && !rolagemReacaoValida(foco.coluna))) rolagemReacao = -1;
    if (rolagemReacao >= 0 && (k == SDLK_LEFT || k == SDLK_RIGHT)) {
      rolagemReacao = det_mover(rolagemReacao,DETHERO_NOTA_N,k==SDLK_RIGHT ? 1 : -1);
      return;
    }
    if (rolagemReacao >= 0 && k == SDLK_UP) { rolagemReacao = -1; return; }
    if (episodioNota && k == SDLK_DOWN && rolagemReacao < 0 && !rolagemTransitando() &&
        rolagemArmarReacao(foco.coluna,-1)) return;
    if (k == SDLK_DOWN) rolagemReacao = -1;
    if (k == SDLK_LEFT || k == SDLK_RIGHT) {
      if (foco.fileira != SEC_TEMPORADAS || k == SDLK_RIGHT || foco.coluna > colTemp(0))
        focus_mover(&foco, k == SDLK_RIGHT ? 1 : -1, 0);
    } else if (k == SDLK_DOWN && rolagemAba >= 0) {
      if (secaoPresente(rolagemSecaoDaAba(foco.coluna))) rolagemAbrirAba();
    } else if (k == SDLK_DOWN) moverFileira(1);
    else if (k == SDLK_UP) {
      if (rolagemAba >= 0) rolagemAba = -1;
      // Antes de assentar em Episodes, Cima desfaz a entrada do hero.
      // A pílula só é o passo anterior depois que Episodes assentou.
      else if ((rolagemTransitando() && foco.fileira == SEC_EPISODIOS) || !moverFileira(-1)) {
        // Tabs e Showcase (Lote 5): Cima da primeira secao para na barra de
        // abas, um degrau antes do hero — o mesmo degrau do Back.
        if ((estiloTabs() || estiloVitrine()) && foco.fileira != SEC_ABAS_INFO) {
          int origem = foco.fileira;
          foco.colunaLembrada[foco.fileira] = foco.coluna;
          foco.fileira = SEC_ABAS_INFO;
          int chip = -1;
          for (int a = 0; a < N_ABAS_ROLAGEM; a++)
            if (rolagemSecaoDaAba(a) == origem) { chip = a; break; }
          foco.coluna = chip >= 0 ? chip : foco.colunaLembrada[SEC_ABAS_INFO];
          if (foco.coluna >= secaoColunas(SEC_ABAS_INFO)) foco.coluna = secaoColunas(SEC_ABAS_INFO) - 1;
          if (foco.coluna < 0) foco.coluna = 0;
          return;
        }
        foco.colunaLembrada[foco.fileira] = foco.coluna;
        nivel = botao = rolagemDoHero = focoTrava = 0;
      }
    }
    return;
  }
  // Ratings grid: UP/DOWN step a row of cards before leaving the section.
  if (foco.fileira == SEC_NOTAS && (k == SDLK_UP || k == SDLK_DOWN)) {
    int c=notaVizinho(foco.coluna, k==SDLK_DOWN ? 1 : -1);
    if (c>=0) { foco.coluna=c; return; }
  }
  // A guarda que existia aqui bloqueava DESCER das abas sempre que a aba
  // escolhida nao fosse "Criador e elenco" — e com isso trancava o acesso a
  // "Mais como este", "Coleção" e "Comentários", cujo codigo de navegacao ja
  // estava escrito logo acima e nunca era alcancado.
  //
  // Nao e mais preciso: secaoN devolve a contagem DA ABA ATIVA, entao a fileira
  // ou tem colunas de verdade (e o foco pousa no que esta desenhado) ou tem
  // zero, e focus_mover pula sozinho.
  // FILEIRA DE EPISODIOS DE SERIE: a fileira e horizontal, entao esquerda/
  // direita ANDAM pelos episodios e, na PONTA, passam para a temporada vizinha
  // (dono, 03/10: trocar de temporada so apertando para os lados em cima do
  // episodio). Direita no ultimo -> primeiro da proxima; esquerda no primeiro
  // -> ultimo da anterior. Na primeira/ultima temporada nada muda (esquerda no
  // primeiro da T1 continua pedindo o menu lateral).
  if (ehSerie() && foco.fileira == SEC_EPISODIOS && (k == SDLK_LEFT || k == SDLK_RIGHT) &&
      detail_ep_borda(k == SDLK_RIGHT ? 1 : -1)) return;
  // Section paging and carousel gestures precede rectangle navigation.
  if (navigationMove(k)) return;
  if (k == SDLK_RIGHT) {
    if (!focus_mover(&foco, 1, 0) && parDir(foco.fileira) >= 0 &&
        foco.nColunas[parDir(foco.fileira)] > 0) {
      foco.colunaLembrada[foco.fileira] = foco.coluna;
      foco.fileira = parDir(foco.fileira); foco.coluna = 0;
    }
  }
  else if (k == SDLK_LEFT)  {
    if (!focus_mover(&foco, -1, 0)) {
      int e2 = parEsq(foco.fileira);
      if (e2 >= 0 && foco.nColunas[e2] > 0) {
        foco.fileira = e2;
        foco.coluna = foco.nColunas[e2] - 1;
      } else pediuMenu = 1;
    }
  }
  else if (k == SDLK_DOWN)  moverFileira(1);
  else if (k == SDLK_UP) {
    if (!moverFileira(-1)) {
      const CatItem *ciTr = cat_item(idx);
      int temTr = ehSerie() && ciTr && ciTr->imdb[0] &&
                  travaui_chip_texto(ciTr->imdb, NULL, 0, NULL, NULL);
      nivel=0; botao=0;
      if (heroSpecAtivo()) {
        focoVersao=0; focoTrava=0;
      } else if (!heroServidor() && !(carro && !carCheia) && faroldetalhe_focar(1)) {
        focoVersao=0; focoTrava=0;
      } else if (topoVersao() && topoFonteDisponivel()) {
        focoVersao=1; focoTrava=0;
      } else if (temTr) {
        focoTrava=1; focoVersao=0;
      } else {
        focoVersao=0; focoTrava=0;
      }
    }
  }
}

// Pilulas de "Producao": largura pelo nome; quebram linha na largura da
// coluna da secao (no filme, a metade direita da linha Ficha | Producao).
// Logo da produtora/rede: altura fixa na pilula; a largura sai da proporcao do
// arquivo (3:1 ate baixar) e e limitada. 0 = sem logo, a pilula leva o nome.
#define EST_LOGO_H 30.0f
#define EST_LOGO_WMAX 190.0f
static int estLogoDim(int c, float *w, float *h) {
  const char *logo = extras_estudio_logo(c);
  float ap;
  if (!logo[0]) return 0;
  ap = tex_aspecto(logo);
  if (ap <= 0.0f) ap = 3.0f;
  *h = EST_LOGO_H; *w = *h * ap;
  if (*w > EST_LOGO_WMAX) { *w = EST_LOGO_WMAX; *h = *w / ap; }
  return 1;
}
static float estLargura(int c) {
  float lw, lh;
  int w;
  if (estLogoDim(c, &lw, &lh)) return lw + EST_PAD * 2.0f;
  w = txt_largura(TXT_G18M, extras_estudio_nome(c));
  if (w > 420) w = 420;
  return (float)w + EST_PAD * 2.0f;
}
static float estColuna(void) {
  return ehSerie() ? NV_TELA_W - NV_DETP_X * 2 : wSec[SEC_ESTUDIOS];
}
static void estPosicao(int c, float *x, float *y) {
  float px = 0.0f, py = 0.0f, lim = estColuna();
  for (int k = 0; k <= c; k++) {
    float w = estLargura(k);
    if (px > 0.0f && px + w > lim) { px = 0.0f; py += EST_CARD_H + EST_GAP; }
    if (k == c) break;
    px += w + EST_GAP;
  }
  *x = px; *y = py;
}
static float estAltura(void) {
  int n = extras_n_estudios();
  float x, y;
  if (n <= 0) return 0.0f;
  if (n > N_ITENS) n = N_ITENS;
  estPosicao(n - 1, &x, &y);
  return y + EST_CARD_H;
}
// Deslocamento vertical do item dentro da secao (so as pilulas quebram linha).
static float yItem(int r, int c) { (void)r; (void)c; return 0; }

// Largura do item e passo horizontal de cada fileira. Temporada e aba de
// informacao tem largura VARIAVEL (saem do texto), e por isso o passo delas nao
// e uma constante como a do episodio.
static float larguraItem(int r, int c) {
  switch (r) {
    case SEC_TEMPORADAS:  return larguraTemporada(c);
    case SEC_MUSICAS:      return MUS_W;
    case SEC_EPISODIOS:   return epCardW();
    case SEC_ABAS_INFO:   return larguraAbaInfo(c);
    case SEC_TRAILERS:     return NV_DETF_TR_W;
    case SEC_RELACIONADOS: return REL_CARD_W;
    case SEC_NOTAS: return notaLargura(c);
    case SEC_COMENTARIOS:
      return (c < nPilulasCom()) ? larguraPilulaCom(rotuloPilulaCom(c)) : COM_CARD_W;
    // A tabela e um bloco so, da largura da divisoria. Cair no `default` daria
    // a ela a largura de um avatar de elenco, e o culling horizontal cortaria
    // a tabela fora da tela.
    case SEC_ESTUDIOS:    return EST_CARD_W;
    case SEC_DETALHES:    return larguraDetalhes();
    // Bloco unico da largura do conteudo: os graficos e os dois paineis de
    // frases ocupam a faixa inteira. Cair no `default` daria a eles a largura
    // de um avatar e o recorte horizontal cortaria tudo fora da tela.
    case SEC_AUD_ARCO:
    case SEC_AUD_RADAR:
    case SEC_AUD_DIGITAL:
    case SEC_NOTAS_EP:
    case SEC_PROGTEMP:
    case SEC_FRASES:      return 760;
    case SEC_COLECAO:     return COL_CARD_W;
    default:              return NV_DETP_EL_W;
  }
}
// x do item `c` DENTRO da fileira (antes da rolagem horizontal).
static float xItem(int r, int c) {
  if (r == SEC_NOTAS) return NV_DETP_X + notaX(c);
  float x = NV_DETP_X;
  // Cards de passo fixo: multiplicar. Somar um a um tornava o desenho
  // quadratico numa temporada longa.
  if (r == SEC_EPISODIOS) return c > 0 ? x + (float)c * epCardPasso() : x;
  for (int k = 0; k < c; k++) {
    if (r == SEC_ELENCO)    { x += NV_DETP_EL_PASSO; continue; }
    if (r == SEC_COLECAO) { x+=COL_CARD_W; continue; }
    if (r == SEC_TRAILERS)  { x += NV_DETF_TR_PASSO;  continue; }
    if (r == SEC_RELACIONADOS) { x += REL_CARD_W + REL_CARD_GAP; continue; }
    if (r == SEC_ESTUDIOS)     { x += EST_CARD_W + EST_GAP; continue; }
    if (r == SEC_FRASES)       { x += 784; continue; }
    if (r == SEC_COMENTARIOS) {
      // As pilulas somam largura + vao; os CARTOES recomecam em NV_DETP_X
      // porque ficam numa LINHA de baixo. xItem deixa de ser monotonico nesta
      // fileira, e nao ha problema: a rolagem horizontal so consulta a coluna
      // FOCADA, nunca a sequencia inteira.
      int np = nPilulasCom();
      if (c <= np) x += larguraPilulaCom(rotuloPilulaCom(k)) + COM_PILL_GAP;
      else if (k >= np) x = NV_DETP_X + (float)(c - np) * (COM_CARD_W + COM_CARD_GAP);
      continue;
    }
    if (r == SEC_DETALHES)  { continue; }   // coluna unica: sempre em NV_DETP_X
    // Audiencia tem uma coluna por EPISODIO, mas elas nao sao itens lado a
    // lado: sao posicoes dentro de um grafico que ocupa a faixa inteira. Todas
    // comecam em NV_DETP_X, e quem marca a escolhida e serieaud_selecionar.
    // Frases idem, com a coluna unica.
    if (EH_AUD(r) || r == SEC_FRASES || r == SEC_NOTAS || r == SEC_NOTAS_EP ||
        r == SEC_PROGTEMP) continue;
    if (r == SEC_TEMPORADAS) x += larguraTemporada(k) + NV_DETP_TEMP_GAP;
    else x += larguraAbaInfo(k) + NV_DETP_ABA_SEP * 2 + 9.0f;  // 9 = largura do "|"
  }
  if (epModerno() && r==SEC_TEMPORADAS && c>=colTemp(nTemporadasReais()) && !temporadaLembrete(c))
    x = fmaxf(1624, x);
  return x;
}

// Reconta as colunas de cada secao a cada quadro.
//
// O focus_iniciar do detail_abrir congela nColunas com o que EXISTE NA HORA da
// abertura — e os episodios, as temporadas e o elenco chegam DA REDE, segundos
// depois. Com a contagem parada em zero o focus_mover recusa qualquer passo
// lateral (`novo < nColunas[fileira]` nunca passa), que e o defeito relatado:
// "a lista de episodios nao mexe para os lados".
//
// Sai cedo quando nada mudou, entao custa N comparacoes de inteiro. Mesmo
// padrao do sincronizarFileiras() da home, pela mesma razao: quem preenche o
// catalogo e outro fio.
// Quantas colunas da secao aceitam FOCO. Nem sempre e o mesmo que secaoN, que
// diz quantas se DESENHA.
//
// Trailers e o caso: os cards aparecem, mas nao recebem foco. Este port nao tem
// reprodutor de YouTube, e a regra ja escrita duas vezes neste codigo — o botao
// de trailer removido do hero, o glifo do YouTube trocado no terceiro circular
// — e que um controle que promete o que nao cumpre e pior que a ausencia dele.
// Pular a fileira nao esconde nada: ao descer do Elenco para os Detalhes a
// rolagem passa por cima dos trailers e eles ficam visiveis no caminho.
static int secaoColunas(int r) {
  if (r == SEC_NUMEROS && heroSpecAtivo()) return 0;
  // TRAILERS SAO FOCAVEIS. Eles ficaram fora do foco por um tempo, pelo
  // argumento de que este port nao toca YouTube e um controle que promete o
  // que nao cumpre e pior que a ausencia dele — a mesma regra que tirou o botao
  // de trailer do hero.
  //
  // O dono pediu o contrario, e tem razao no caso: pular a fileira inteira
  // impede ate de PERCORRER os trailers para ler os nomes, e "nao consigo
  // navegar nos trailers" e um defeito maior que um OK sem efeito. O card
  // continua sem acao ao apertar OK enquanto nao houver reprodutor.
  return secaoN(r);
}

static void sincronizarColunas(void) {
  int r, mudou = 0;
  for (r = 0; r < N_SECOES; r++) {
    int n = secaoColunas(r);
    if (foco.nColunas[r] != n) { foco.nColunas[r] = n; mudou = 1; }
  }
  if (!mudou) return;
  if (heroSpecAtivo() && nivel && foco.nColunas[foco.fileira] > 0 && foco.fileira != SEC_EPISODIOS)
    foco.coluna = (int)fminf(foco.coluna, foco.nColunas[foco.fileira] - 1);
  if (nivel>=1 && foco.fileira>=0 && foco.fileira<N_SECOES &&
      foco.nColunas[foco.fileira]==0 && foco.fileira!=SEC_EPISODIOS) {
    if (!moverFileira(1) && !moverFileira(-1)) { nivel=0; botao=0; }
  }
  // A LISTA VAZIA E TRANSITORIA, E GRAMPEAR NELA PERDIA O EPISODIO (#102).
  // cat_definir_tudo zera nEps de proposito a cada republicacao da descoberta,
  // entao a fileira fica em zero por alguns quadros; grampear a coluna a 0 ai
  // jogava o foco no primeiro episodio da temporada e epAncora copiava o zero
  // logo a seguir — e o carrossel "voltava sozinho para o E1" enquanto a pessoa
  // lia o menu por cima. Enquanto nao ha episodios, a coluna fica onde estava;
  // quando voltam, ela e RELOCALIZADA pelo numero do episodio guardado em
  // comEpT/comEpE, que e estavel e sobrevive a troca do bloco do catalogo.
  if (foco.nColunas[SEC_EPISODIOS] < 1) return;
  if (comEpT > 0 && comEpE > 0) {
    int c, n = foco.nColunas[SEC_EPISODIOS];
    for (c = 0; c < n; c++) {
      const CatEp *e = cat_episodio(idx, epAbsoluto(c));
      if (e && e->temporada == comEpT && e->episodio == comEpE) {
        if (foco.fileira == SEC_EPISODIOS) foco.coluna = c;
        epAncora = c;
        break;
      }
    }
  }
  if (foco.coluna >= foco.nColunas[foco.fileira])
    foco.coluna = foco.nColunas[foco.fileira] > 0
                ? foco.nColunas[foco.fileira] - 1 : 0;
}

// O INDICE NAO E ESTAVEL, E ESTA TELA VIVE MINUTOS.
//
// `idx` e uma posicao no vetor do catalogo, e cat_definir_tudo TROCA O BLOCO
// INTEIRO (tres pontos em descoberta.c). Toda republicacao com esta tela aberta
// fazia o indice apontar para quem passou a ocupar aquela posicao — e o
// resultado era a pagina de titulo trocando sozinha para outro filme.
//
// MEDIDO NO RELATO, e as tres partes dele batem com esta causa: "pisca" e a
// troca do bloco; "abre um titulo diferente" e o novo ocupante; "primeiro abre
// algo de Continuar assistindo" porque aqueles itens ocupam as PRIMEIRAS
// posicoes do catalogo, entao um titulo aberto de la tem indice 0..7, que e
// justamente a faixa que a republicacao reescreve primeiro. E "depois de alguns
// minutos parado" e o sync periodico, que roda a cada cinco.
//
// O player nao sofria disso porque o sync nao roda com ele aberto — pensaram
// nele e nao nesta tela. Issue #16.
//
// A identidade estavel e o imdb. Quando o titulo some do catalogo (o catalogo
// novo pode nao trazer a fileira de onde ele veio), a copia guardada na abertura
// volta por cat_acrescentar: melhor reinseri-lo do que deixar a tela mostrando
// outra obra.
static void revalidarIdx(void) {
  const CatItem *ci;
  int novo;
  if (!idxImdb[0]) return;
  ci = cat_item(idx);
  if (ci && !strcmp(ci->imdb, idxImdb)) return;      // caso comum: nada mudou
  novo = cat_indice_por_imdb(idxImdb);
  if (novo < 0 && idxTemCopia) novo = cat_acrescentar(&idxCopia);
  if (novo < 0) return;                              // sem para onde ir: fica
  // O MESMO TITULO NA MESMA POSICAO, so com o id escrito de outro jeito: o
  // card de serie carrega o episodio ("tt0052520:1:32") e a copia que ficou
  // nesta posicao nao, ou o contrario. cat_indice_por_imdb casa os dois
  // (mesmoTitulo) e devolve o proprio idx — nao houve remontagem nenhuma.
  // Antes, o strcmp acima falhava em TODO quadro e a linha abaixo saia 20 a
  // 40 vezes por segundo: no D1, 3400 linhas a cada 5 min (ids 15821..15897,
  // "tt20285780 saiu de 0 para 0"; 15747, "475 para 475"), o que enchia os
  // 200 KB do registro e apagava todo o resto do log. O id guardado NAO e
  // trocado pelo da tela: entre o cat_item acima e a busca pode ter caido uma
  // republicacao, e adotar o id lido ali seria adotar outro titulo.
  if (novo == idx) return;
  printf("[detail] catalogo remontou: %s saiu de %d para %d\n",
         idxImdb, idx, novo);
  fflush(stdout);
  idx = novo;
}

// O foco esta numa fileira da PRIMEIRA tela? Na serie, temporadas e episodios
// ficam no heroi (mockup "detalhe-retomar"): a pagina fica no topo, com a arte.
static int focoNoTopo(void) { return 0; }

#ifdef NV_TOUCH_UI
static void trailerDetalheTela(void) {
  if (trailer_aberto() && (trailer_cheia() || trailer_dono() != TRAILER_DONO_HOME))
    trailer_rect((GfxRect){0, 0, NV_TELA_W, NV_TELA_H});
}
static int toqueDetalheRolar(const PonteiroRolagem *e) {
  int r = 0;
  if (!aberto || saindo || pessoaAberta || colListaAberta || lowerList || studioBrowse || trailer_cheia() || corpoSobArte()) return 0;
  if (e->eixoY) r = toquerol_evento(&toqueDetalhe, e);
  else {
    if (e->fase == PONT_ROL_INICIO) {
      toqueSecAtiva = -1;
      for (int i = 0; i < N_SECOES; i++) if (toquerol_evento(&toqueSec[i], e)) { toqueSecAtiva = i; r = 1; break; }
    } else if (toqueSecAtiva >= 0) r = toquerol_evento(&toqueSec[toqueSecAtiva], e);
  }
  if (r) {
#ifdef NV_DESKTOP_UI
    ponteiro_scroll_offset(e->eixoY?-1:toqueSecAtiva,-1,
      e->eixoY?scrollY:toqueSecAtiva>=0?scrollSec[toqueSecAtiva]:0);
#endif
    toqueDetalhe.livre = 1; velY = 0;
    if (toqueSecAtiva >= 0) velSec[toqueSecAtiva] = 0;
    if (e->eixoY) { nivel = 1; carCheia = 1; }
    ctxhold_cancelar(&holdLista); okLimpar();
  }
  return r;
}
static int toqueColecaoRolar(const PonteiroRolagem *e) {
  int r;
  if (!colListaAberta) return 0;
  r = toquerol_evento(&toqueColecao, e);
  if (r) { colListaVel = 0; ctxhold_cancelar(&holdLista); okLimpar(); }
  return r;
}
static int toquePessoaRolar(const PonteiroRolagem *e) {
  int r;
  if (!pessoaAberta) return 0;
  r = toquerol_evento(&toquePessoa, e);
  if (r) { ctxhold_cancelar(&holdLista); okLimpar(); }
  return r;
}
static void toqueColecaoFocar(int i, int b) { (void)b; colListaFoco = i; }
static void toquePessoaFocar(int i, int b) { (void)b; pessoaFoco = i; }
#endif

static float blocoAnt[3] = { -1.0f, -1.0f, -1.0f };   // Notas / Numeros / Progresso no quadro anterior

#ifdef NV_ANDROID
static void trailerNavegacao(const SDL_Event *e, int estava, unsigned anterior) {
  SDL_Keycode k = e->type == SDL_KEYDOWN ? e->key.keysym.sym : 0;
  if (okgesto_perdeu_foco(e)) trailerPreparo.voltou = 0;
  if (k != SDLK_LEFT && k != SDLK_RIGHT && k != SDLK_UP && k != SDLK_DOWN) return;
  if (anterior != ciclo || !focoPrimario()) trailerPreparo.voltou = 0;
  else if (!estava) {
    trailerPreparo.voltou = 1;
    trailerPreparo.desde = SDL_GetTicks();
  }
}
// A ficha JA abre em Assistir. So conta voltar a ele com uma seta, e ficar
// ali por meio segundo. O OK longo e de Fontes, o curto confirma no KEYUP.
static int trailerIntencaoPlay(Uint32 agora) {
  if (!aberto || saindo || pedFontes || sobMenu || pediuMenu || pediuRelogio ||
      trailer_cheia() || trailerCartaoPend >= 0 || cbTrPrevia()) return 0;
  if (pedReproduzir && !pedReproduzirExterno) return 1;
  return trailerPreparo.voltou && (Sint32)(agora - trailerPreparo.desde) >= 500 &&
         !okDesceEm && layout_tv_ativo() && detail_assentado() && focoPrimario() &&
         !pessoaAberta && !colListaAberta && !ilha_relogio_focado() &&
         !detail_cobre_ilha() && detail_relogio_navegavel() && !ctx_aberto();
}
void detail_trailer_preparo(unsigned token) { trailerPreparo.token = token; }

static int trailerPreservarPreparo(Uint32 agora) {
  if (!trailerPreparo.token) return 0;
  if (player_precarregar_estado(trailerPreparo.token) <= 0) trailerPreparo.token = 0;
  if (!trailerPreparo.token || !trailerIntencaoPlay(agora)) return 0;
  trailerTentado = 1;
  return 1;
}
static void trailerRegistrarAuto(void) {
  trailerPreparo.geracao = trailer_aberto() ? trailer_geracao() : 0;
  // abrirPosicao invalida o token ja na chamada, antes de postar no Android.
  if (trailerPreparo.token && player_precarregar_estado(trailerPreparo.token) != 0)
    trailerPreparo.token = 0;
}
int detail_trailer_prioriza_play(void) {
  return trailerPreparo.geracao && trailer_aberto() &&
         trailer_geracao() == trailerPreparo.geracao && trailer_dono() != TRAILER_DONO_HOME &&
         trailerIntencaoPlay(SDL_GetTicks());
}
int detail_trailer_ceder_preparo(unsigned token) {
  if (!detail_trailer_prioriza_play()) return 0;
  // Um buffer criado antes da previa so pode ser reposto se foi o que esta
  // abertura descartou. Um token valido ou uma falha nao sao motivo de retry.
  if (token && (token != trailerPreparo.token || player_precarregar_estado(token) != 0)) return 0;
  // MemAvailable consulta /proc. Uma leitura por gesto, nunca por quadro.
  if (memlog_pouca_memoria()) { trailerPreparo.voltou = 0; return 0; }
  trailer_fechar();
  memset(&trailerPreparo, 0, sizeof trailerPreparo);
  trailerTentado = 1;
  trailerAutoQual = 0;  // fechar de proposito nao arma o fallback do YouTube
  trailerFade = 0.0f;
  trailercinema_zerar(&trailerCinema);
  return 1;
}
#endif

static void detail_atualizar_(float dt, Uint32 agora) {
  if (musicaui_visivel()) { musicaui_atualizar(agora); return; }
  if (nivel && foco.fileira == SEC_MUSICAS && !saindo) {
    if (heroSpecAtivo() && musEstadoAtual(NULL)==MUS_PRONTO) musicaui_preparar_previa();
    musicaui_atualizar(agora);
  } else musicaui_previa_sair();
  heroSpecConfirmacao();
  f10RestaurarFocoDetalheSeVoltou();
  heroSpecManterFoco();
  // A escolha do menu nativo do macOS chega aqui direto (detmais.h).
  { int dm = detmais_pediu_nativa(); if (dm >= 0) executarMais(dm, 1); }
  // M-16 reduzido: a lista abre de uma vez em $motion-fade-reduced-ms.
  if (anim_politica_reduzida) { float alvo = colListaAberta ? 1.0f : 0.0f, p = dt * 1000.0f / NV_MOTION_FADE_REDUCED_MS;
    colListaEntrada = alvo > colListaEntrada ? fminf(alvo, colListaEntrada + p) : fmaxf(alvo, colListaEntrada - p); }
  // Superficie, e nao foco: o 1o quadro fica abaixo de 25%; a saida e mais rapida.
  else colListaEntrada=anim_mola(colListaEntrada,colListaAberta ? 1 : 0,dt,NV_MOLA_TELA*(colListaAberta ? 1.5f : 1.8f));
  lowerEnter=anim_clamp(anim_mola(lowerEnter,lowerList ? 1 : 0,dt,NV_MOLA_TELA*(lowerList ? 1.5f : 1.8f)),0,1);
#ifdef NV_TOUCH_UI
  if (toquerol_livre(&toqueLower)) { lowerScroll=layout_scroll_assentar(lowerScroll,toqueLower.minimo,toqueLower.maximo,dt); lowerTarget=lowerScroll; lowerScrollVel=0; }
  else
#endif
  lowerScroll=anim_mola2(&lowerScrollVel,lowerScroll,lowerTarget,dt,NV_MOLA2_SCROLL);
  for (int i=0;i<N_ITENS;i++) {
    if (i!=lowerCursor && lowerFocus[i]==0.0f) continue;
    lowerFocus[i]=anim_mola(lowerFocus[i],i==lowerCursor ? 1 : 0,dt,NV_MOLA_FOCO);
    if (i!=lowerCursor && lowerFocus[i]<0.001f) lowerFocus[i]=0.0f;
  }
  if (studioBrowse && !vertudo_aberta()) studioBrowse=0;
  if (lowerList==1 && lowerCursor>=lowerCount()-2 && lowerFeed() && extras_comentarios_ep_tem_mais())
    extras_comentarios_ep_mais();
  if (aberto) {
    revalidarIdx();
    unsigned version = servidores_fileiras_versao();
    if (srvAvailabilityIndex != idx || srvAvailabilityVersion != version) {
      const CatItem *item = cat_item(idx);
      servidoresDisponiveis = 0;
      for (int p = 0; item && p < 3; p++)
        if (servidores_contem_item(item, p)) servidoresDisponiveis |= 1 << p;
      srvAvailabilityIndex = idx; srvAvailabilityVersion = version;
    }
  }
  pessoaBuscaAtualizar();
#ifdef NV_TOUCH_UI
  toqueDetalheSincronizarModo();
#endif
  // `agora` ficou sem uso quando o repouso da troca de temporada saiu (ver a
  // nota mais abaixo). Fica na assinatura porque ela e a mesma de todas as
  // telas e app.c chama todas do mesmo jeito.
  (void)agora;
  episodios_menu_atualizar(dt);   // as molas do menu de visto / painel da temporada
  if (aberto && episodios_menu_visivel()) {
    int t, e;
    if (episodios_menu_trocou(&t, &e)) {
      for (int c=0; c<nTemporadasReais(); c++) if (temporadaEm(c)==t) temporada=c;
      for (int c=0; c<epVisiveis(); c++) {
        const CatEp *ep=cat_episodio(idx,epAbsoluto(c));
        if (ep && ep->temporada==t && ep->episodio==e) {
          epAncora=foco.coluna=foco.colunaLembrada[SEC_EPISODIOS]=c;
          foco.colunaLembrada[SEC_TEMPORADAS]=colTemp(temporada);
          break;
        }
      }
    }
  }
  if (!aberto) { blocoAnt[0] = blocoAnt[1] = blocoAnt[2] = -1.0f; return; }
#ifdef NV_TPK
  trailerYoutubeAtualizar();
#endif
  if (pessoaAberta) {
    if (filmo_atualizar(dt)) pessoaAberta = 0;
    int toca = filmo_tocar(), credit = filmo_titulo();
    if (credit >= 0) {
      pessoaFoco = credit; abrirCredito();
      if (toca) creditotoca_armar(&tocaCredito, pessoa_credito_imdb(credit), pessoa_credito_tmdb(credit), pessoa_credito_tipo(credit));
    }
  }
  if (pessoaAberta && pessoa_falhou()) {
    pessoaAberta = 0;
    ilha_avisar("det-elenco-sem-pagina", ILHA_INFO, "aj_user-round-x",
                i18n("Esta pessoa não tem página ainda"), 4000u, 0);
  }
#ifdef NV_TOUCH_UI
  trailerDetalheTela();
  if (detalheRetrato() && carro) {
    carCheia = 1; cartao = carTxt = cartaoVel = carTxtVel = 0;
  }
#endif
  // SAINDO: interrompe os dois fios antes mesmo de a mola terminar. Chamar todo
  // quadro nao custa nada (e um flag sob mutex) e evita precisar de uma borda:
  // `saindo` tambem e ligado por caminhos que nao passam pelo Voltar, como o
  // OK num estudio, que abre o vertudo e deixa esta tela para tras.
  if (saindo) { pessoaBuscaCancelar(); serieaud_fechar(); seriefrases_fechar(); trocaarte_fechar(); }
  if (colListaAberta) {
    // A linha em foco mira ~35% da altura, como o resto do app rola.
    float passo = COLL_LIN_H + COLL_LIN_GAP;
    int n = extras_n_colecao();
    float alvo = (float)colListaFoco * passo - (NV_TELA_H * 0.35f - colecaoTopo());
    float maxY = (float)n * passo - (NV_TELA_H - colecaoTopo() - 60.0f);
    if (maxY < 0.0f) maxY = 0.0f;
    if (alvo > maxY) alvo = maxY;
    if (alvo < 0.0f) alvo = 0.0f;
#ifdef NV_TOUCH_UI
    if (toqueColecao.livre) { colListaScroll = layout_scroll_assentar(colListaScroll, 0, maxY,dt); colListaVel = 0; }
    else
#endif
    colListaScroll = anim_mola2(&colListaVel, colListaScroll, alvo, dt, NV_MOLA2_SCROLL);
  }
  revalidarIdx();
  carRevalidar();
  { int ft = 0, fe = 0, ocultarQuali = 0;
    if (ehSerie() && !episodioAlvo(&ft, &fe, NULL)) ft = fe = 0;
    { VaiTocar vtLoc;
      const CatItem *ciVt = cat_item(idx);
      if (ciVt && ciVt->imdb[0]) vt_montar(&vtLoc, ciVt->imdb, ft, fe);
      else memset(&vtLoc, 0, sizeof vtLoc);
      ocultarQuali = (vtLoc.tem && (vtLoc.res[0] || vtLoc.hdr[0] || vtLoc.audio[0]) &&
                      (heroServidor() || topoVersao())); }
    faroldetalhe_ocultar_qualidade(ocultarQuali);
    faroldetalhe_atualizar(idx, ft, fe, dt, agora);
    faroldetalhe_retomada(idx);
    if (faroldetalhe_focado() && faroldetalhe_n_selos() <= 0) faroldetalhe_focar(0); }
  trocaarte_atualizar(dt);
  // OK NA TELA DE ESCOLHA: a arte congelada na abertura (arteFixa/logoFixo)
  // e justamente a que a pessoa acabou de trocar. Solta e pede de novo — com a
  // escolha gravada, artehero ja devolve a nova.
  if (trocaarte_consumir_mudanca()) {
    arteFixa[0] = logoFixo[0] = logoCatalogoFixo[0] = 0;
    arteFixaPoster = 0;
    artehero_logo_sessao_iniciar(cat_item(idx));
  }
  // TRAILER AUTOMATICO, mudo, no lugar da arte (dono, 20/09/2026: "trailer
  // autoplay direto na interface"). Comeca NV_TRAILER_ESPERA_MS depois de a
  // pagina assentar, uma vez por abertura, e so enquanto a pagina esta no
  // topo com o heroi a mostra: rolar, abrir uma ficha, um menu ou sair fecha
  // o video e a arte volta. Em tela cheia (botao) a regra e outra: so o
  // teclado fecha.
#ifndef __EMSCRIPTEN__
  // The native search (Apple TV, IMDb, Trailerio, or local YouTube resolver)
  // found nothing: the card's YouTube trailer opens via platform fallback.
  if (trailerCartaoPend >= 0 && !trailer_aberto()) {
    int k = trailerCartaoPend;
    trailerCartaoPend = -1;
    if (trailer_sem_fonte() && !saindo) extras_trailer_abrir(k);
  }
#endif
  if (trailer_suportado()) {
    int topo = !saindo && nivel == 0 && !pessoaAberta && !episodios_menu_aberto() &&
               !trocaarte_aberto() &&
               !pedReproduzir && !pedFontes && !player_aberto() &&
               pg < 0.05f && scrollY < 1.0f &&
               // CARROSSEL (dono, 01/10: "coloque pra tocar dentro do card"):
               // o trailer toca no cartao, mas so com a tira parada no titulo
               // montado e a abertura assentada. O plano e de TELA CHEIA, como
               // a arte (GFX_JANELA: a arte nunca escala, o cartao e uma janela
               // sobre ela); o cartao e o furo arredondado (carFundo). Esticar
               // para a tela cheia so aumenta o furo: o plano nao se move.
               !(carro && (carAplicado != carPos || fabsf(carOff - (float)carPos) > 0.02f)) &&
               // Animacoes reduzidas: o cartao fica com a arte (sem video).
               !(carro && cartao > 0.01f && ajustes_animacoes_reduzidas());
    if (!detail_assentado() || !topo) { if (!trailer_cheia()) trailerDesde = 0; }
    else if (!trailerDesde) trailerDesde = agora;
    // A previa da secao Trailers do Cinema B toca fora do topo de proposito.
    if (trailer_aberto() && !trailer_cheia() && !topo && !cbTrPrevia()) trailer_fechar();
    if (saindo && trailer_aberto()) trailer_fechar();
#ifdef NV_ANDROID
    if (trailerPreparo.voltou && (!topo || !focoPrimario() || sobMenu ||
        ilha_relogio_focado() || trailer_cheia() || trailerCinema.oculta)) trailerPreparo.voltou = 0;
#endif
    if (!trailer_aberto() && !trailerTentado && trailerDesde && topo &&
        agora - trailerDesde >= NV_TRAILER_ESPERA_MS &&
        ajustes_trailer_auto()) {
      int qual = 0;
      int ytTipo = TRYT_TIPO_DESCONHECIDO;
      const char *u = trailerFonte(0, &qual, 0, &ytTipo, NULL);
#ifdef NV_ANDROID
      if (u && trailerPreservarPreparo(agora)) u = NULL;
#endif
      if (u) {
        GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
        trailerTentado = 1;
        video_definir_cabecalhos(NULL);
        video_definir_dv(0);
        video_definir_mp4(qual == TRF_IMDB ||
                          (qual == TRF_YOUTUBE && ytTipo == TRYT_TIPO_MP4));
        trailer_abrir(u, tela, ajustes_trailer_som(), 0);
#ifdef NV_ANDROID
        trailerRegistrarAuto();
#endif
        trailerCheioFonte(qual, 0);   // o autoplay tambem diz o que toca (promovido, a moldura le)
#ifdef __EMSCRIPTEN__
        // A etapa e a FONTE aberta (TRF_*), para o prazo saber qual e a
        // proxima na ordem do ajuste (trailerfonte_depois).
        trailerEtapa = qual;
        trailerDublado = qual == TRF_YOUTUBE;
        trailerEtapaCheia = 0;
        trailerPrazo = agora + NV_TRAILER_PREPARA_MS;
#else
        trailerAutoQual = qual;
#endif
      }
    }
#ifdef __EMSCRIPTEN__
    if (!saindo) trailerEscada(agora, topo);
#else
    if (!saindo && topo && !trailer_aberto() && trailer_falhou() &&
        trailerAutoQual == TRF_YOUTUBE && !trailerYtFalhou) {
      trailerYtFalhou = 1;
      trailerAutoQual = 0;
      trailerTentado = 0;
    }
#endif
    // trailer_mostra_video: no .tpk a arte fica ate o recorte do zoom
    // assentar (#178); na LG e no .wgt e sempre 1.
    { float alvo = (trailer_aberto() && trailer_tocando() && trailer_mostra_video()) ? 1.0f : 0.0f;
      // No cartao o bloco de texto fica: o modo cinema e da tela cheia.
      // A previa da secao Trailers do Cinema B nao esconde nada nem come tecla.
      int toca = alvo > 0.5f && !trailer_cheia() && !(carro && cartao > 0.01f) && !cbTrPrevia();
      trailerFade = cbFunde(trailerFade, alvo, dt, NV_MOLA_SCROLL);
      float anterior=trailerCinema.v;
      trailercinema_passo(&trailerCinema, toca, dt, ajustes_animacoes_reduzidas());
      if (heroSpecAtivo()) { trailerCinema.v=anterior; cinemaPasso(dt); } }
  }
  // O CATALOGO TROCOU: OS EPISODIOS FORAM JUNTO, E NINGUEM OS REPEDIA.
  //
  // cat_definir_tudo zera as faixas de episodio de proposito — os indices
  // mudaram e uma faixa antiga apontaria para outro titulo. Mas quem estava com
  // uma serie ABERTA perdia a secao inteira, e nada a reconstruia: o pedido so
  // sai em app.c quando a pagina abre.
  //
  // MEDIDO na C9: "Os Aspones" publica os 7 episodios aos 13,4 s
  // (`[desc] ... 7 episodios publicados`), o ciclo de descoberta termina com
  // `[desc] catalogo montado com 292 titulos`, e dali em diante a secao some —
  // o D-pad pula de "Temporadas" direto para as abas, porque secao com zero
  // colunas e intransponivel (focus.c). Para quem esta olhando, a pagina de uma
  // serie simplesmente nao tem onde ver os episodios.
  //
  // Repedir e barato: a meta ja esta no cache de disco (metaCacheObter), entao
  // isto nao volta a rede. E desc_episodios sai sozinho se a faixa ja existir.
  { const CatItem *ci = cat_item(idx);
    if (ci && ehSerie() != extrasSerie) {
      extrasSerie = ehSerie();
      extras_pedir(ci->imdb, extrasSerie, ci->tmdb);
    } }
  // TAMBEM QUANDO SO A GERACAO DAS FAIXAS ANDOU (cat_geracao_episodios): a
  // volta do vetor de episodios apaga a lista sem subir a revisao. E na
  // abertura (epGerConferido = 0), sem esperar alguem republicar.
  { unsigned rev = cat_revisao(), eg = cat_geracao_episodios();
    if (rev != revistaVista || eg != epGerVista || !epGerConferido) {
      revistaVista = rev; epGerVista = eg; epGerConferido = 1;
      if (ehSerie() && cat_n_episodios(idx) < 1 && !desc_episodios_carregando(idx)) {
        const CatItem *ci = cat_item(idx);
        desc_episodios(idx, ci ? ci->temporada : 0);
      }
    } }
  sincronizarEpisodioPadrao();
  sincronizarColunas();
  // Solta o pedido de episodios que ficou guardado por ter chegado com outro
  // carregamento em voo.
  desc_episodios_pendente();
  auditoriaEpisodios();

  // TROCA DE TEMPORADA PELO MOVIMENTO DO FOCO, nao pelo OK.
  //
  // A fileira de temporadas e um SELETOR na referencia: andar com o direcional
  // ja troca a lista de episodios. Aqui a troca so acontecia dentro do OK, e o
  // dono, passando pelas pilulas, via a lista NAO mudar — o que ele descreveu
  // como "demora para atualizar quando troca de temporada". Nao demorava: nao
  // acontecia.
  //
  // Com REPOUSO, pela mesma razao do heroi (NV_HERO_REPOUSO_MS): varrer quatro
  // temporadas de ponta a ponta dispararia quatro consultas das quais so a
  // ultima interessa. Espera o foco parar e so entao troca.
  // SEM REPOUSO, e o repouso foi embora junto com a razao dele. Ele existia
  // para nao disparar quatro consultas ao varrer quatro abas de ponta a ponta;
  // hoje trocar de aba nao consulta nada, so muda quais episodios a fileira
  // mostra. Esperar meio segundo para trocar uma VISTA e a propria "demora ao
  // trocar de temporada" que o repouso tentava evitar.
  if (nivel >= 1 && foco.fileira == SEC_TEMPORADAS) {
    if (!ehShuffle(foco.coluna) && posTemp(foco.coluna) >= 0 &&
        posTemp(foco.coluna) < nTemporadasReais() && posTemp(foco.coluna) != temporada) {
      temporada = posTemp(foco.coluna);
      irParaTemporada(temporada, 0);
    }
  } else if (foco.fileira == SEC_EPISODIOS) {
    // Andar pelos episodios move a ancora junto: voltando para as abas, a
    // fileira nao pula de volta para o episodio de onde a aba a deixou.
    epAncora = foco.coluna;
    { const CatEp *ep = cat_episodio(idx, epAbsoluto(foco.coluna));
      if (ep) {
        if (comEpT!=ep->temporada || comEpE!=ep->episodio) memset(comRevelados[1],0,sizeof comRevelados[1]);
        comEpT = ep->temporada; comEpE = ep->episodio;
      } }
  }

  // "Seu progresso" entra pela coluna da temporada escolhida na pagina.
  if (!heroSpecAtivo() && ehSerie() && foco.fileira != SEC_PROGTEMP) {
    int c = tgraf_coluna(tgraf_dados(idx), temporadaEm(temporada));
    if (c >= 0) foco.colunaLembrada[SEC_PROGTEMP] = c;
  }

  // Saiu das fileiras de temporada/episodio sem confirmar: desfaz o modo.
  if (comPicando && foco.fileira != SEC_EPISODIOS && foco.fileira != SEC_TEMPORADAS)
    comPicando = 0;
  // Primeira vez que o foco chega na pilula "Episódio" (por perfil): a ilha diz
  // que segurar OK escolhe temporada e episodio. O rotulo "Segure OK" ao lado
  // da pilula e a versao permanente.
  // A dispensa so e gravada depois de a ilha MOSTRAR (ilha_mostrou): com a fila
  // cheia ela descarta o aviso, e o perfil nunca mais veria a dica.
  if (comDicaPend && ilha_mostrou(COM_DICA_CHAVE)) { avisodisp_por(COM_DICA_CHAVE); comDicaPend = 0; }
  if (nivel >= 1 && foco.fileira == SEC_COMENTARIOS && ehSerie() && foco.coluna == 1 &&
      nPilulasCom() > 1 && !avisodisp_tem(COM_DICA_CHAVE)) {
    if (!comDicaPend) {
      ilha_avisar(COM_DICA_CHAVE, ILHA_INFO, "aj_list-video",
                  i18n("Segure OK em Episódio para escolher a temporada e o episódio"), 6000u, 0);
      comDicaPend = 1;
    }
  } else comDicaPend = 0;

  // SELETOR DE COMENTARIOS: a fonte troca no OK, NAO ao passar o foco.
  //
  // Trocava ao passar (#78, Owlphibia: "the TV Show option not being able to
  // scroll through"): as pilulas e os cartoes sao UMA fileira, entao chegar
  // aos cartoes da serie obrigava a atravessar a pilula "Episódio" — que ja
  // trocava a fonte no caminho. Os cartoes da serie eram inalcancaveis. Pior:
  // `comentEp = foco.coluna` tambem corria nos cartoes (coluna 2, 3...) e
  // qualquer valor nao-zero le como "episodio".
  //
  // O pedido do episodio continua saindo a cada quadro em que a fonte e a do
  // episodio: e barato (o modulo sai na hora quando ja tem aquele T/E) e segue
  // o episodio em foco na fileira la de cima sem borda de "mudou".
  if (nivel >= 1 && foco.fileira == SEC_COMENTARIOS && ehSerie()) {
    if (comentEp) {
      const CatItem *ci = cat_item(idx);
      int t = 0, ep = 0;
      if (ci && episodioDosComentarios(&t, &ep) && t > 0 && ep > 0)
        extras_pedir_comentarios_ep(ci->imdb, t, ep);
    }
  }

  // OS DOIS PEDIDOS SOB DEMANDA. Ver a nota em audAberta: saem quando o FOCO
  // ENTRA na secao, nunca na abertura da pagina.
  //
  // Repetir e barato de proposito — os dois modulos saem na hora quando ja
  // estao no mesmo titulo (e na mesma temporada, no caso da audiencia) —, entao
  // chamar por quadro enquanto o foco esta aqui e a forma mais simples de nao
  // precisar de uma borda de "entrou agora" que erra quando o catalogo remonta.
  if (nivel >= 1 && (foco.fileira == SEC_NUMEROS ||
      (heroSpecAtivo() && foco.fileira == SEC_NOTAS && rolagemColunaNumeros(foco.coluna) >= 0))) {
    // AS NOTAS JA ESTAO NA MAO. Vem do mesmo `seasons?extended=episodes,full`
    // que desenha as pastilhas da aba "Avaliações"; so a retencao custa pedido.
    abrirAudiencia();
    serieaud_selecionar(foco.fileira == SEC_NUMEROS ? foco.coluna : rolagemColunaNumeros(foco.coluna));
  }
  // TROCAR DE TEMPORADA LA EM CIMA MEXE EM DUAS COISAS AQUI EMBAIXO.
  //
  // 1. FECHA a audiencia de volta para a chamada. O modulo guarda uma temporada
  //    por vez; sem isto as bandas continuariam desenhando os graficos da
  //    temporada ANTERIOR sob o titulo da nova — um grafico com a cara certa e
  //    os numeros de outra coisa, que e o defeito que serieaud.h manda evitar
  //    acima de todos.
  //
  // 2. LEVA JUNTO a grade de pastilhas da aba "Avaliações" (`ratTemp`). Ela tem
  //    um seletor de temporada PROPRIO, que nascia sempre na primeira e nunca
  //    ouvia as pilulas do topo da pagina. Isso passou despercebido enquanto
  //    ela era a unica coisa da aba; com os graficos logo abaixo dela viraram
  //    duas leituras da mesma temporada, lado a lado, discordando — visivel na
  //    captura como "T1" aceso na grade e "E1..E13 da T2" no arco. As pilulas do
  //    topo sao a escolha da PAGINA; quem estiver dentro da aba continua livre
  //    para espiar outra temporada com esquerda/direita.
  //
  // E A CONCILIACAO NAO PODE DEPENDER SO DA TROCA. O `agoraT != audTempVista`
  // dispara uma vez, no primeiro quadro da pagina — e nesse instante a lista do
  // Trakt quase sempre AINDA NAO CHEGOU (extras_n_temporadas() = 0), entao
  // audTemp() devolve -1, ratTemp fica em 0 e, como o numero da temporada nao
  // muda mais, a conciliacao nunca mais roda. Com uma serie cuja lista do Trakt
  // comeca em "Especiais" (temporada 0) — ou que simplesmente nao tem a T1 —, o
  // indice 0 aponta para outra temporada, e a grade volta a discordar das
  // pilulas exatamente como antes da correcao acima. A captura escondia isso
  // porque o duble de extras responde no quadro zero; a rede nao.
  //
  // `ratSinc` marca que a conciliacao chegou a acontecer com dado na mao. Quem
  // entra na aba e anda com esquerda/direita continua livre: aquilo escreve
  // ratTemp sem mexer nesta marca, e ela so e rearmada quando a PAGINA troca de
  // temporada.
  if (ehSerie()) {
    int agoraT = temporadaEm(temporada);
    if (agoraT != audTempVista) {
      audTempVista = agoraT;
      if (audTempAberta != agoraT) audAberta = 0;
      ratSinc = 0;
    }
    if (!ratSinc) {
      int t = audTemp();
      if (t >= 0) { ratTemp = t; ratSinc = 1; }
    }
  }
  musPedir();   // Idempotent: request once per title/season.
  // No filme a linha Colecao | Frases aparece com a pagina rolando ate ela:
  // a consulta sai quando o foco chega a "Mais como este" ou abaixo.
  if ((heroSpecAtivo() && nivel >= 1) || (nivel >= 1 && (foco.fileira == SEC_FRASES ||
      foco.fileira == SEC_RELACIONADOS || foco.fileira == SEC_COLECAO ||
      foco.fileira == SEC_COMENTARIOS || foco.fileira == SEC_DETALHES || foco.fileira == SEC_ESTUDIOS))) {
    const CatItem *ci = cat_item(idx);
    if (ci && ci->imdb[0]) { seriefrases_abrir(ci->imdb); frasesAberta = 1; }
  }

  // Release distant image rows after scrolling; text and the fifty-cell grid
  // stay allocation-free. Never evict images while an overlay uses them.
  static Uint32 trimAt;
  // Na rolagem [spec], Ratings e Quotes reaproveitam stills e retratos das
  // fileiras distantes. O orçamento LRU do tex_cache administra essas artes.
  if (!heroSpecAtivo() && !detalheRetrato() && !pessoaAberta && !colListaAberta && agora-trimAt>=500) {
    trimAt=agora;
    const CatItem *ci=cat_item(idx);
    const int rows[]={SEC_ELENCO,SEC_EPISODIOS,SEC_TRAILERS,SEC_COLECAO,SEC_RELACIONADOS};
    for (int k=0;k<5;k++) {
      int r=rows[k]; float y=conteudoSec[r]-scrollY;
      if (y<=NV_TELA_H*3 && y+alturaSecao(r)>=-NV_TELA_H*2) continue;
      for (int c=0;c<secaoN(r);c++) {
        const CatEp *ep=r==SEC_EPISODIOS ? cat_episodio(idx,epAbsoluto(c)) : NULL;
        const char *url=r==SEC_ELENCO && ci ? ci->elenco[c].foto :
          ep ? ep->thumb : r==SEC_TRAILERS ? extras_trailer_miniatura(c) :
          r==SEC_COLECAO ? extras_colecao_poster(c) : r==SEC_RELACIONADOS ? extras_relacionado_poster(c) : NULL;
        // The title backdrop may also be a trailer or episode fallback.
        const char *hero=arteDe(idx), *logo=logoDe(idx);
        if (url && url[0] && (!hero || strcmp(url,hero)) && (!logo || strcmp(url,logo)))
          tex_esquecer(url);
      }
    }
  }

  // DEPOIS de sincronizarColunas, nao antes: o empilhamento pergunta a secaoN
  // quem tem conteudo, e secaoN olha dados que chegam da rede. Recalcular com a
  // contagem do quadro anterior deixaria o layout um quadro atrasado — visivel
  // como um tranco quando o elenco ou os trailers chegam.
  recalcularLayout();
  // Sem a arte decodificada a pagina cobriria a Home com a base escura e so
  // depois acenderia. Por ate 300 ms ela avanca devagar, com a Home ainda a
  // vista, e solta assim que a arte chega.
  { static float espera;
    const char *arte = arteDe(idx);
    float k = NV_MOLA_TELA;
    if (t <= 0.0f) espera = 0.0f;
    if (saindo) k *= 1.6f;
    else if (!carro && t < 0.5f && espera < 0.3f && arte && !tex_obter_hero(arte) && !tex_falhou(arte)) {
      espera += dt;
      k *= 0.3f;
    }
    // Reduzido: a fusao de 120 ms termina em paginaOpac() = 1 (t = 0,65).
    t = anim_politica_reduzida ? cbRampa(t, saindo ? 0.0f : 1.0f, dt * 0.65f, 1.0f) : anim_mola(t, saindo ? 0.0f : 1.0f, dt, k); }
  // Rigidez propria: o web leva 0.8s para apagar o backdrop (cubic-bezier
  // .4,0,.2,1), e a mola de NV_MOLA_TELA assenta em ~330ms.
  // Temporadas e episodios da serie moram na PRIMEIRA tela (Glass UI): com o
  // foco neles a pagina nao rola e a arte nao apaga.
  // A VOLTA ao topo (de Notas, Elenco...) reacende a arte no dobro da
  // velocidade: enquanto a pagina e a arte cheia se cruzam, a TV pinta quase
  // cinco telas por quadro e cai para 40 FPS (medido na TCL, 05/10). A ida
  // continua com o tempo do web.
  { alvoPg = nivel >= 1 && !focoNoTopo() ? 1.0f : 0.0f;
    // B-02/RYnu5: nas Tabs e na vitrine o foco na barra de abas NAO e a pagina
    // rolada — o hero fica ao fundo (pg 0) com a barra fixa na base. So as
    // fileiras de conteudo sobem.
    if (heroSpecAtivo() && (estiloTabs() || estiloVitrine()) && nivel >= 1 &&
        foco.fileira == SEC_ABAS_INFO && rolagemAba < 0) alvoPg = 0.0f;
#ifdef NV_TOUCH_UI
    if (toqueDetalhe.livre) alvoPg = scrollY > 1.0f ? 1.0f : 0.0f;
#endif
    if (heroSpecAtivo() && anim_politica_reduzida) {
      float passo = dt * 1000 / NV_MOTION_FADE_REDUCED_MS;
      pg += anim_clamp(alvoPg-pg,-passo,passo);
    } else pg = anim_mola(pg, alvoPg, dt, alvoPg < pg ? NV_MOLA_PAGINA * 2.0f : NV_MOLA_PAGINA); }
  if (carro) {
    int k;
    carOff = anim_mola2(&carVel, carOff, (float)carPos, dt, CAR_MOLA);
    cartao = anim_mola2(&cartaoVel, cartao, (nivel >= 1 || carCheia) ? 0.0f : 1.0f, dt, CAR_MOLA_PAG);
    carTxt = anim_mola2(&carTxtVel, carTxt, (nivel >= 1 || carCheia) ? 0.0f : 1.0f, dt, CAR_MOLA_PAG);
    if (ajustes_animacoes_reduzidas()) { carTxt = (nivel >= 1 || carCheia) ? 0.0f : 1.0f; carTxtVel = 0.0f; }
    // Monta a pagina do titulo novo quando a tira esta chegando: o texto dele
    // entra enquanto o cartao assenta, e nao depois.
    if (carAplicado != carPos && fabsf(carOff - (float)carPos) < 0.25f && !saindo)
      carAplicar();
    // ARTE DOS VIZINHOS PRE-CARREGADA: dois para cada lado, para o passo
    // seguinte ja encontrar a foto na tira. So o titulo em cena e URGENTE: os
    // vizinhos eram pedidos urgentes tambem, e o hero de quem chegava entrava
    // em FIFO atras deles (a chegada o promove e ele fura a fila).
    for (k = carPos - 2; k <= carPos + 2; k++) {
      const char *a = (k >= 0 && k < carN && carIdx[k] >= 0) ? arteDe(carIdx[k]) : NULL;
      if (a) (void)(k == carPos ? tex_obter_hero(a) : tex_obter_hero_quente(a));
    }
    if (carAplicado == carPos && !saindo && !carCheia) carPreBuscar();
    // VOLTA: a fileira recebe o titulo em cena e o cartao encolhe ate o cartaz
    // dele, que a home volta a desenhar (detail_cobre_tela = 0 saindo).
    if (saindo) {
      HomeItem hi;
      if (!carFocou) { home_focar_titulo(carIdx[carPos]); carFocou = 1; carEsperaRect = 3; }
      else if (carEsperaRect > 0) carEsperaRect--;
      if (home_item_focado(&hi) && hi.rect.w > 8.0f && hi.rect.h > 8.0f) carOrigem = hi.rect;
    }
  }
  if (saindo && t < 0.02f) {
    // O fio do TMDB pode trocar ou limpar o logo no catalogo enquanto o detalhe
    // mostra logoFixo; ao voltar, o hero lia o catalogo novo (vazio ou FALHOU)
    // e caia no nome escrito. Restaura o caminho que funcionou na abertura.
    if (logoCatalogoFixo[0] && idxImdb[0]) {
      int i = cat_indice_por_imdb(idxImdb);
      if (i >= 0) {
        const CatItem *c = cat_item(i);
        int ruim = !c || !c->logo[0];
        if (!ruim) {
          const char *u = artehero_url_logo(c->logo);
          ruim = !u || tex_falhou(u);
        }
        if (ruim && c) {
          CatItem e = *c;
          snprintf(e.logo, sizeof e.logo, "%s", logoCatalogoFixo);
          cat_atualizar_item(i, &e);
        }
      }
    }
    aberto = 0; saindo = 0; pedReproduzir = 0; pedDoInicio = 0; pedReproduzirExterno = 0; t = 0.0f; carro = 0; trailer_fechar(); return;
  }

  // SEGURAR OK SEM RESPOSTA NA TELA (dono, 06/10): na home o cartao ganha a
  // barra "Segure para opcoes"; aqui o menu do episodio, o da temporada e as
  // fontes do botao principal so abriam ao soltar, sem nada mostrando que o
  // gesto estava contando. A barra mora na ilha do relogio (ilha_atividade):
  // a pagina nao tem um retangulo de foco unico, e a ilha e o lugar do 2.0
  // para estado em andamento. Os primeiros 150 ms nao contam: e um toque.
  // E-08: o menu do episodio engole o KEYUP que zeraria o gesto — sem limpar
  // aqui a pilula "Solte para abrir opcoes 100%" continuava renovada para
  // sempre por cima do menu aberto.
  if (episodios_menu_aberto_qualquer()) {
    // ...e some NA HORA: ilha.c é território de outra pista, então o
    // cancelamento vai pela API pública — um texto vazio desliga a pilula
    // no próximo quadro, sem esperar os 400 ms do vencimento. Vale também
    // quando o KEYUP zerou o gesto antes deste quadro (é o caso do harness:
    // o menu abre no SOLTE e a pilula de 100% ficava congelada na captura).
    if (okDesceEm) okLimpar();
    ilha_atividade("", -1.0f);
  }
  if (okDesceEm && !okBloqueadoEntrada && !ctx_aberto()) {
    Uint32 dur = agora - okDesceEm;
    int alvoHold = (nivel >= 1 && (foco.fileira == SEC_EPISODIOS || foco.fileira == SEC_TEMPORADAS)) ||
                   (nivel >= 1 && foco.fileira == SEC_COMENTARIOS && ehSerie() && foco.coluna == 1) ||
                   (nivel == 0 && !focoAmigos && acaoEm(botao) == ACAO_PRIMARIO);
    if (alvoHold && dur >= 150u) {
      float p = (float)(dur - 150u) / (float)(NV_HOLD_MS - 150);
      if (p > 1.0f) p = 1.0f;
      const CatEp *epF = nivel >= 1 && foco.fileira == SEC_EPISODIOS
                         ? cat_episodio(idx, epAbsoluto(foco.coluna)) : NULL;
      const CatItem *ciF = epF ? cat_item(idx) : NULL;
      int trav = epF && ciF && ciF->imdb[0] &&
                 travaui_segura(ciF->imdb, idx, epF->temporada, epF->episodio, NULL, NULL);
      int revelar = epF && !trav && epOculto(epF);
      ilha_atividade(i18n(revelar ? "Segure OK para revelar" :
                          p >= 1.0f ? "Solte para abrir opções" : "Segure para opções"), p);
    }
  }

  // SEGUROU OK NUMA LISTA ATE O LIMIAR: o menu do cartaz, com o dedo ainda no
  // botao. okDesceEm zera: o KEYUP vai ao menu, nao a pagina.
  if (!ctx_aberto() && ctxhold_passo(&holdLista, agora, 1) && menuNaLista()) {
    ctxhold_cancelar(&holdLista);
    okLimpar();
  }

  if (!detalheRetrato()) {
    maisAcoes = nivel == 0 && botao >= 2 && !focoVersao && !focoTrava && !focoAmigos &&
                focoServidor < 0 && !pediuRelogio && !pediuMenu;
    if (maisAcoes) acoesJuntos = temJuntos();
    if (!detmais_cobre())
      acoesVis = det_mola(&acoesVel, acoesVis, maisAcoes ? 1 : 0, dt, 16);
  }
  versaoFoco=anim_mola(versaoFoco,focoVersao ? 1 : 0,dt,NV_MOLA_FOCO);
  travaFoco=anim_mola(travaFoco,focoTrava ? 1 : 0,dt,NV_MOLA_FOCO);
  for (int i = 0; i < 3; i++) {
    float action = nivel == 0 && focoServidor < 0 && !focoAmigos && !focoVersao && !focoTrava && botao == i ? 1 : 0;
    float chip = nivel == 0 && focoServidor == i ? 1 : 0;
    serverActionFocus[i] = anim_mola(serverActionFocus[i], action, dt,
        action > serverActionFocus[i] ? NV_MOLA_FOCO : NV_MOLA_DESFOCO);
    serverChipFocus[i] = anim_mola(serverChipFocus[i], chip, dt,
        chip > serverChipFocus[i] ? NV_MOLA_FOCO : NV_MOLA_DESFOCO);
  }
  for (int r = 0; r < N_SECOES; r++) {
    int n = secaoN(r);
    for (int c = 0; c < n && c < N_ITENS; c++) {
      float alvo = (nivel >= 1 && !rolagemTransitando() && focus_indice(&foco, r, c)) ? 1.0f : 0.0f;
      if (alvo == 0.0f && animFoco[r][c] == 0.0f) continue;
      animFoco[r][c]=anim_politica_reduzida ? alvo : anim_mola(animFoco[r][c],alvo,dt,
        heroSpecAtivo() ? NV_MOTION_FOCUS_K : alvo ? NV_MOLA_FOCO : NV_MOLA_DESFOCO);
      // A mola so se aproxima de zero: encosta, para o atalho acima valer.
      if (alvo == 0.0f && animFoco[r][c] < 0.001f) animFoco[r][c] = 0.0f;
    }
  }
  for (int r = 0; r < N_SECOES; r++) {
    float alvo = secaoAlvo(r);
    secA[r] = anim_politica_reduzida ? alvo : anim_mola(secA[r], alvo, dt, NV_MOLA_FOCO);
  }

  // --- rolagem HORIZONTAL da fileira focada ---------------------------------
  // Duas regras, as duas do fonte do web (`getHorizontalTrackScrollLeft`): a
  // fileira de episodios ENCOSTA o card focado na margem esquerda; as demais so
  // rolam o necessario, com 24px de folga nas bordas.
  {
    int r = foco.fileira;
    if (r >= 0 && r < N_SECOES && secaoN(r) > 0 && (!heroSpecAtivo() || !rolagemTemOrbit(r))) {
      float x = xItem(r, foco.coluna) - NV_DETP_X;
      float w = larguraItem(r, foco.coluna);
      float vista = NV_TELA_W - NV_DETP_X * 2;
      float alvo = scrollSec[r];
      if (r == SEC_EPISODIOS && !epModerno()) alvo = x;
      else if (r == SEC_EPISODIOS) {
        if (x<alvo) alvo=x;
        else if (x+w>alvo+vista) alvo=x+w-vista;
      } else {
        // Pilula focada: a fileira volta ao inicio. As pilulas nao rolam junto
        // com os cartoes (elas ficam numa linha propria, fixa), entao deixar o
        // scroll de um cartao antigo pendurado esconderia o primeiro cartao
        // assim que o foco subisse para o seletor.
        if (r == SEC_COMENTARIOS && foco.coluna < nPilulasCom()) alvo = 0.0f;
        // As duas secoes de painel NUNCA rolam na horizontal: a coluna e uma
        // posicao DENTRO de um desenho de largura fixa, nao um item que possa
        // sair da tela. Sem esta linha a regra geral abaixo empurrava a secao
        // inteira 24 px para a esquerda assim que o foco saia da coluna 0.
        // NOTAS is a 3-per-row grid that always fits the width.
        else if (EH_AUD(r) || r == SEC_NOTAS_EP ||
                 r == SEC_PROGTEMP || r == SEC_NOTAS) alvo = 0.0f;
        else if (foco.coluna == 0) alvo = 0.0f;
        else if (x + w > alvo + vista - 24.0f) alvo = x + w - vista + 24.0f;
        else if (x < alvo + 24.0f)             alvo = x - 24.0f;
      }
      if (alvo < 0.0f) alvo = 0.0f;
#ifdef NV_TOUCH_UI
      if (!toqueSec[r].livre)
#endif
      alvoScrollSec[r] = alvo;
    }
    // A fileira de episodios rola ATRAS da aba de temporada mesmo sem o foco:
    // e o que da ao seletor a resposta visual que ele perdeu ao deixar de
    // arrastar o foco junto.
    if (r != SEC_EPISODIOS && secaoN(SEC_EPISODIOS) > 0 &&
#ifdef NV_TOUCH_UI
        !toqueSec[SEC_EPISODIOS].livre &&
#endif
        epAncora < foco.nColunas[SEC_EPISODIOS]) {
      float x = xItem(SEC_EPISODIOS, epAncora) - NV_DETP_X;
      float ax=scrollSec[SEC_EPISODIOS], vista=NV_TELA_W-NV_DETP_X*2;
      if (x<ax) ax=x;
      else if (x+epCardW()>ax+vista) ax=x+epCardW()-vista;
      if (ax < 0.0f) ax = 0.0f;
      alvoScrollSec[SEC_EPISODIOS] = ax;
    } }
  for (int r=0;r<N_SECOES;r++) {
#ifdef NV_TOUCH_UI
    if (toqueSec[r].livre) { scrollSec[r]=layout_scroll_assentar(scrollSec[r],toqueSec[r].minimo,toqueSec[r].maximo,dt); alvoScrollSec[r]=scrollSec[r]; velSec[r]=0; continue; }
#endif
    if (heroSpecAtivo() && rolagemTemOrbit(r)) {
      int c = r == foco.fileira ? foco.coluna : foco.colunaLembrada[r];
      alvoScrollSec[r] = c * 460.0f;
      if (rolagemTransitando()) scrollSec[r] = alvoScrollSec[r];
    }
    scrollSec[r]=anim_mola2_reduzida(&velSec[r],scrollSec[r],alvoScrollSec[r],dt,
                                    NV_MOLA2_SCROLL,anim_politica_reduzida);
  }

  // --- rolagem VERTICAL -----------------------------------------------------
  // O topo do grupo focado vai para 33% da altura util (40% nas abas). E a
  // regra do web, e nao um "rola o necessario": conferida nos quatro grupos.
  // NOTAS CHEGANDO TARDE (rede) nao pode empurrar o que o foco esta olhando:
  // a secao nasce ACIMA de quase tudo, entao tudo abaixo dela desce o bloco
  // inteiro. Se o foco esta abaixo, a rolagem anda junto (a fileira focada fica
  // onde estava na tela) em vez de a mola arrastar a pagina depois.
  // O MESMO vale para os NUMEROS DA TEMPORADA (serie), que nascem logo abaixo
  // das Notas quando a lista de episodios do Trakt chega.
  if (!heroSpecAtivo()) { static const int BLOCOS[3] = { SEC_NOTAS, SEC_NUMEROS, SEC_PROGTEMP };
    int kb;
    for (kb = 0; kb < 3; kb++) {
      int sec = BLOCOS[kb];
      float bloco = secaoN(sec) > 0
          ? conteudoSec[sec] - topoSec[sec] + alturaSecao(sec) + NV_DETF_SEC_GAP
          : 0.0f;
      if (blocoAnt[kb] >= 0.0f && bloco != blocoAnt[kb] && nivel >= 1) {
        const int *ordem = ordemSecoes();
        int o, depois = 0, visto = 0;
        for (o = 0; o < N_ORDEM; o++) {
          if (ordem[o] == sec) visto = 1;
          else if (ordem[o] == foco.fileira) { depois = visto; break; }
        }
        if (depois
#ifdef NV_TOUCH_UI
            && !toqueDetalhe.livre
#endif
           ) scrollY += bloco - blocoAnt[kb];
      }
      blocoAnt[kb] = bloco;
    } }
  float alvoY = 0.0f;
  if (nivel >= 1 && foco.fileira >= 0 && foco.fileira < N_SECOES && !focoNoTopo()) {
    // Mira o topo do CONTEUDO (o trilho), nao o do grupo: o cabecalho da secao
    // fica acima e entra na tela junto, de graca. E o que focusInList faz no
    // web — `target.closest(".movie-cast-track, ...")`.
    float maxY = docFim - NV_TELA_H;
    alvoY = conteudoSec[foco.fileira] - NV_TELA_H * alvoSec[foco.fileira];
    // B-02: a barra de abas das Tabs/vitrine nao rola o documento — o hero
    // fica ao fundo e a barra e desenhada fixa pela estiloBarraAbas. Com uma
    // aba aberta (rolagemAba >= 0) a rolagem vale normalmente.
    if (heroSpecAtivo() && (estiloTabs() || estiloVitrine()) &&
        foco.fileira == SEC_ABAS_INFO && rolagemAba < 0) alvoY = 0.0f;
    // PALCO: no seletor de secoes, o chip de uma secao com conteudo (fora
    // Episodes, que o palco desenha fixo) mira a rolagem nela, como se o foco
    // estivesse dentro dela — a secao em cena entra na tela com o seletor.
    { int palco = palcoSecaoEmCena();
      if (foco.fileira == SEC_ABAS_INFO && rolagemAba < 0 && palco >= 0 &&
          palco != SEC_EPISODIOS && secaoPresente(palco))
        alvoY = conteudoSec[palco] - NV_TELA_H * alvoSec[palco]; }
    if (!heroSpecAtivo() && epModerno() && (foco.fileira==SEC_EPISODIOS || foco.fileira==SEC_TEMPORADAS)) alvoY=topoSec[SEC_TEMPORADAS]-130;
    // AS FRASES SAO UMA LISTA ALTA DENTRO DE UMA FILEIRA SO, e a rolagem desta
    // pagina so sabe mirar o TOPO da fileira focada. Com seis citacoes o painel
    // passa da altura da tela e as ultimas ficariam abaixo da dobra, escolhidas
    // pelo D-pad e invisiveis — o mesmo defeito que obrigou a audiencia a virar
    // tres fileiras, que aqui nao da para resolver do mesmo jeito porque as
    // citacoes sao uma lista, nao tres blocos com nome proprio.
    //
    // Entao a fileira PANORAMIZA: o alvo desliza do topo ate o fim do painel
    // conforme a escolha desce. Proporcional, e nao por citacao, porque a
    // altura de cada uma depende de quantas linhas a fala ocupou e o unico
    // numero que o modulo devolve e o TOTAL.
    if (alvoY > maxY) alvoY = maxY;
    if (alvoY < 0.0f) alvoY = 0.0f;
  }
#ifdef NV_TOUCH_UI
  if (toqueDetalhe.livre) { scrollY = layout_scroll_assentar(scrollY, 0, fmaxf(0, docFim - NV_TELA_H),dt); velY = 0; }
  else
#endif
  {
    scrollY=anim_mola2_reduzida(&velY,scrollY,alvoY,dt,NV_MOLA2_SCROLL,anim_politica_reduzida);
  }
  if (rolagemDoHero) {
    rolagemEntrada = anim_clamp(scrollY / rolagemDestino, 0, 1);
    if (rolagemEntrada >= .99f || anim_politica_reduzida) rolagemDoHero = 0;
    rolagemPouso = anim_politica_reduzida;
  } else rolagemPouso = cbRampa(rolagemPouso, 1, dt, 240);
}

// ---------------------------------------------------------------------------
// HERO
// ---------------------------------------------------------------------------
// Nada aqui e sobreposicao num cartao: a tela e full-bleed, a coluna comeca em
// x=72 e a pilha e ancorada na BASE (`.detail-hero-section` e um flex column
// com `justify-content: flex-end`). Empilhar de cima para baixo faz o bloco
// inteiro subir e descer conforme o tamanho da sinopse; no web ele fica preso
// na base e so o topo se move.






// COR DE FOCO dos botoes do hero: a cor de realce dos Ajustes, e a tinta do
// texto/glifo por cima dela — escura sobre realce claro, branca sobre realce
// escuro (luminancia Rec.709, o mesmo degrau das pilulas de comentario). O
// dono (20/09/2026): "nenhum botao ta ficando com a cor do accent; o texto
// tem que ser branco ou preto dependendo da cor". Os botoes estavam cravados
// em #f5f5f5/#111, a regra de layout.h (foco = preenchimento na cor de
// realce) nao chegava aqui.
static float tintaBotao;   // tinta do rotulo do primario, decidida junto do fundo
static float focoAcento(float *r, float *g, float *b) {
  return ajustes_acento_tinta(r, g, b);
}

// BRILHO DIFUSO POR TRAS DO BOTAO EM FOCO: a luz da pilula do menu lateral
// (21/09/2026) — GFX_SOMBRA na cor de realce com 0,9x a altura de folga e
// alpha 0,35. So o botao focado a tem, entao e uma mancha por tela; para o
// Play sao ~0,07 tela de preenchimento, longe de mudar a conta da pagina.
static void luzFoco(GfxRect r, float a) {
  if (!detalheRetrato()) return;
  // A luz da tabela de botoes (botoes.h), para ser a MESMA do menu do cartaz
  // e dos cartoes — o Play nao tem luz propria.
  botao_luz(r, 1.0f, a);
}

// PROGRESSO NO BOTAO DE RETOMAR, no estilo do app da Apple TV (dono,
// 12/10/2026): triangulo, trilho curto com o quanto ja foi visto e o tempo que
// falta. -1 = botao sem trilho. Vale so para o primario, ligado em volta dele.
static int primarioPct = -1;
#define NV_DETW2_TRILHO_W 56.0f
#define NV_DETW2_TRILHO_H  5.0f

// "142 min", "2h 22min", "1 h 53 min" -> minutos; 0 quando nao da para ler.
static int minutosDe(const char *s) {
  int total = 0, v;
  if (!s) return 0;
  while (*s) {
    if (*s < '0' || *s > '9') { s++; continue; }
    v = 0;
    while (*s >= '0' && *s <= '9') v = v * 10 + (*s++ - '0');
    while (*s == ' ') s++;
    total += (*s == 'h' || *s == 'H') ? v * 60 : v;
  }
  return total;
}

static void desenhaDicaBotao(GfxRect rc, const char *texto, float a) {
  TxtLinha label = txt_linha_corta(TXT_CAPTION2, texto, 232, 235, 240, 255,
                                   NV_DETW2_TEXTO_W - 28.0f);
  float w = label.w + 28.0f, h = 34.0f;
  GfxRect pill = { rc.x + (rc.w - w) * 0.5f, rc.y - h - 14.0f, w, h };
  if (pill.x < NV_DETW2_X) pill.x = NV_DETW2_X;
  plrui_botao_repouso(pill, a);
  txt_desenhar_alpha(label, pill.x + 14.0f, pill.y + (h - label.h) * .5f, a);
}

// focado: 0..1 focus spring (hero row), 1 = focused; portrait keeps its boolean look.
static void desenhaBotao(GfxRect r, const char *rot, int icone, float focado, float a) {
#ifdef NV_DESKTOP_UI
  if (layout_desktop_ativo()) {
    int play=icone==ACAO_PRIMARIO;
    gfx_cor(r,.5f,play ? .95f : 1,play ? .015f : 1,play ? .16f : 1,
            (play ? 1 : .10f+.10f*focado)*a);
    if (!rot) gfx_icone((GfxRect){r.x+14,r.y+14,20,20},"aj_ellipsis",1,1,1,a);
    else {
      TxtLinha l=txt_linha(TXT_G20M,rot,243,242,239,255);
      float group=l.w+(play ? 22 : 0), x=r.x+(r.w-group)*.5f;
      if (play) gfx_rect((GfxRect){x,r.y+(r.h-14)*.5f,12,14},0,GFX_PLAY,0,0,0,0,1,1,1,a);
      txt_desenhar_alpha(l,x+(play ? 22 : 0),r.y+(r.h-l.h)*.5f,a);
    }
    if (focado>.01f) gfx_anel(r,.5f,1,1,1,1,.25f*focado*a);
    return;
  }
#endif
  // FOCO E TAMANHO, NAO ANEL.
  //
  // Aqui havia duas marcas de foco empilhadas e as duas falhavam no botao
  // primario: primeiro um gfx_cor 8px maior — que PREENCHE, nao contorna — e
  // logo depois o GFX_ANEL. Num botao que ja e branco a pilula preenchida se
  // funde com ele e o resultado e um botao branco 8px maior, que nao le como
  // "selecionado" e sim como "o botao mudou de forma". Era o defeito relatado.
  //
  // O aparelho resolve por escala: o item focado cresce com o centro parado, os
  // fatores estao em NV_DETW2_FOCO_*, e nao ha anel nenhum em captura alguma.
  // No circular a escala vem acompanhada da inversao de cor, que ja existia.
  int circular = (rot == NULL);
  if (detalheRetrato() ? focado > 0.5f : focado > 0.0f) {
    float sx = detalheRetrato() ? (circular ? NV_DETW2_FOCO_SY : NV_DETW2_FOCO_SX) : 1.0f + 0.04f * focado;
    float sy = detalheRetrato() ? NV_DETW2_FOCO_SY : 1.0f + 0.04f * focado;
    float cx = r.x + r.w * 0.5f, cy = r.y + r.h * 0.5f;
    r.w *= sx; r.h *= sy;
    r.x = cx - r.w * 0.5f; r.y = cy - r.h * 0.5f;
    if (detalheRetrato()) foco_anel(r, NV_RAIO_PILL, 1.0f, a);
  }
  if (circular) {
    float ic;
    // A PELE E A DA TABELA (botoes.h, 21/09/2026): repouso 0.14/0.15/0.17 e
    // nao #222, foco realce + tinta + luz. O tamanho (escala no foco) e o
    // glifo continuam daqui.
    if (!detalheRetrato()) {
      // 2.1 4A (.btn.foco): em foco a pilula cheia no realce com a tinta de
      // contraste, e nao branca: com a reserva rosa o Assistir saia branco ao
      // lado da pilula de temporada rosa. No tema Branco nada muda.
      float ar, ag, ab, ti = focoAcento(&ar, &ag, &ab);
      gfx_cor(r,.5f,1,1,1,.12f * (1.0f - focado)*a);
      gfx_cor(r,.5f,ar,ag,ab,focado*a);
      ic=.953f + (ti - .953f) * focado;
    } else if (ajustes_vidro()) {
      // Vidro: o mesmo disco de botao_disco (branco cheio em foco, glifo escuro).
      gfx_vidro_painel(r, NV_RAIO_PILL, 0.55f, a);
      gfx_vidro_pilula_cheia(r, NV_RAIO_PILL, focado > 0.5f ? 1.0f : 0.0f, a);
      ic = focado > 0.5f ? (float)gfx_vidro_tinta(1.0f) / 255.0f : 1.0f;
    } else
    if (focado > 0.5f) { float fr, fg, fb; ic = focoAcento(&fr, &fg, &fb);
                  luzFoco(r, a);
                  gfx_cor(r, NV_RAIO_PILL, fr, fg, fb, a); }
    else { ic = 1.0f; gfx_cor(r, NV_RAIO_PILL, 0.14f, 0.15f, 0.17f, a); }
    // Os tres glifos do web: biblioteca (+), assistido (olho) e trailer
    // (placa do YouTube). Sao SVG la e nao existem na familia embarcada, entao
    // vem do shader — ver GFX_OLHO e GFX_FONTES. Antes eram "+" e dois "...",
    // que nao diziam o que os botoes faziam.
    float cx = r.x + r.w * 0.5f, cy = r.y + r.h * 0.5f;
    // ICONES DE VERDADE, do art/icones (SVG do app web rasterizados). Antes
    // cada glifo era desenhado a mao no shader — um "+" de dois retangulos, um
    // olho de dois discos, tres barras — e cada um era uma aproximacao do
    // original. Agora e o arquivo, e a cor vem daqui pelo GFX_MARCA.
    //
    // Proporcao glifo/circulo MEDIDA no aparelho: o "+" mede 32 dentro do
    // circulo de 96 em repouso e 36 dentro do de 110 focado — 0,333 nos dois.
    // Estava 0,45, de uma captura solta, e o glifo quase encostava na borda.
    // Sai de `r` (ja escalado) para que o icone cresca junto com o botao.
    float g = r.w * NV_DETW2_CIRC_GLIFO;
    GfxRect ig = { cx - g * 0.5f, cy - g * 0.5f, g, g };
    if (icone == 1) {
      // O botao de lista troca o + por check quando o titulo ja esta salvo;
      // olho fica reservado ao controle separado de assistido logo ao lado.
      // O estado vem de ci->naLista, atualizado pelo mesmo fluxo do botao.
      const CatItem *ci = cat_item(idx);
      gfx_icone(ig, (ci && ci->naLista) ? "check" : "mais", ic, ic, ic, a);
    } else if (icone == 2) {
      // ASSISTIDO: olho aberto quando ja viu, olho riscado quando nao. Antes o
      // icone era sempre o mesmo e nao dizia estado nenhum — era so um enfeite
      // que o dono nao conseguia ler ("avisar o que foi visto").
      // O ESTADO E O DE cat_visto (#212), o mesmo do selo do cartaz: antes era
      // so `progresso >= 90`, e filme visto em outro aparelho (ou marcado pelo
      // menu do cartaz, que zera o progresso) ficava com o olho riscado.
      gfx_icone(ig, "check", ic, ic, ic, a);
    } else if (icone == ACAO_NOTA) {
      gfx_icone(ig, "aj_star", ic, ic, ic, a);
    } else if (icone == ACAO_TRAVAR) {
      // CADEADO do Lucide: aberto = "Travar", fechado = a serie ja esta travada.
      const CatItem *ci = cat_item(idx);
      gfx_icone(ig, ci && travaui_tem_trava(ci->imdb) ? "aj_lock" : "aj_lock-open", ic, ic, ic, a);
    } else if (icone == ACAO_JUNTOS) {
      gfx_icone(ig, "aj_users", ic, ic, ic, a);
    } else if (icone == ACAO_MAIS) {
      // RETICENCIAS do Lucide: o "tem mais aqui" de qualquer interface.
      gfx_icone(ig, "aj_ellipsis", ic, ic, ic, a);
    } else {
      gfx_icone(ig, "fontes", ic, ic, ic, a);
    }
    return;
  }
  // Primario: branco com texto preto nos DOIS estados. Conferido nas duas
  // capturas do aparelho — o miolo mede (255,255,255) focado e em repouso, e o
  // que muda entre eles e so o tamanho (321x94 -> 357,6x107,8), ja aplicado em
  // `r` la em cima.
  // PILULA BRANCA LIMPA. Aqui o botao INTEIRO era a barra de progresso: a parte
  // que faltava assistir recebia um veu preto a 30%, recortado no ponto do
  // progresso. A intencao era boa e o recorte estava certo, mas o resultado
  // lia como BOTAO DESABILITADO — uma pilula branca com dois tercos apagados
  // parece controle inativo, nao "16% assistido". Foi o que o dono viu: "esse
  // retomar ta muito feio, nem parece o mesmo app".
  //
  // A referencia nao faz isso: o botao e branco limpo e o progresso vive na
  // LINHA DE TEXTO logo acima, que este arquivo ja desenha ("Retomada
  // disponivel  16%  Episodio T2E1"). O veu era redundante alem de feio —
  // dizia com tinta o que a linha ja diz com palavra.
  // Em repouso branco com tinta preta (a referencia); em FOCO a cor de realce
  // com a tinta que contrasta com ela (focoAcento).
  // A PELE E A DA TABELA (botoes.h, 21/09/2026): o primario em repouso e a
  // superficie 0.14/0.15/0.17 com texto 235, e nao a pilula branca da
  // referencia web — branco em repouso e branco em foco (tema padrao) eram
  // o mesmo botao em dois tamanhos, e o Play brigava com o botao em foco.
  { float tinta = 235.0f / 255.0f, fr = 0.14f, fg = 0.15f, fb = 0.17f;
    if (!detalheRetrato()) {
      // 2.1 4A (.btn.foco): em foco a pilula cheia no realce com a tinta de
      // contraste, e nao branca: com a reserva rosa o Assistir saia branco ao
      // lado da pilula de temporada rosa. No tema Branco nada muda.
      float ar, ag, ab, ti = focoAcento(&ar, &ag, &ab);
      gfx_cor(r,.5f,1,1,1,.12f * (1.0f - focado)*a);
      gfx_cor(r,.5f,ar,ag,ab,focado*a);
      tinta=.953f + (ti - .953f) * focado;
    } else if (ajustes_vidro()) {
      // Play: vidro com lavagem e aro do realce em repouso; em foco, a pilula
      // cheia na cor do realce (branca no tema padrao).
      gfx_vidro_painel_acento(r, NV_RAIO_PILL, 0.55f, a);
      gfx_vidro_pilula_cheia(r, NV_RAIO_PILL, focado > 0.5f ? 1.0f : 0.0f, a);
      tinta = focado > 0.5f ? (float)gfx_vidro_tinta(1.0f) / 255.0f : tinta;
    } else {
    if (focado > 0.5f) { tinta = focoAcento(&fr, &fg, &fb); luzFoco(r, a); }
    gfx_cor(r, NV_RAIO_PILL, fr, fg, fb, a); }
    tintaBotao = tinta; }

  // Triangulo 28x30 e vao de 21 ate a tinta do rotulo, medidos no aparelho
  // (x=150..177 e rotulo em 200, dentro da pilula 96..417).
  //
  // O grupo icone+rotulo e CENTRADO na pilula em vez de ancorado no padding
  // esquerdo: focada, a pilula cresce e o rotulo nao — SDL_ttf rasteriza num
  // corpo fixo e nao ha estilo de 28pt na tabela de text.c, que e arquivo de
  // outro agente. Ancorado a esquerda, o texto ficaria visivelmente fora de
  // centro no estado focado; centrado, a folga sobra igual dos dois lados.
  { float s = r.h / (detalheRetrato() ? NV_DETW2_BTN_H : NV_DET21_BTN_H);   // TV: 20x22 play, 14 gap at h72
    float iw = NV_DETW2_BTN_ICONE_W * s, ih = NV_DETW2_BTN_ICONE_H * s;
    int c = (int)(tintaBotao * 255.0f + 0.5f);
    TxtLinha l = detalheRetrato() ?
      txt_linha_corta(TXT_DET_BOTAO, rot, c, c, c, 255,
                      r.w - NV_DETW2_BTN_PADX * 2 - iw - NV_DETW2_BTN_GAPI * s) :
      txt_linha(TXT_DET_BOTAO, rot, c, c, c, 255);
    float tw = primarioPct >= 0 ? NV_DETW2_TRILHO_W * s + NV_DETW2_BTN_GAPI * s : 0.0f;
    float grupo = iw + NV_DETW2_BTN_GAPI * s + tw + l.w;
    float x = r.x + (r.w - grupo) * 0.5f;
    GfxRect tri = { x, r.y + (r.h - ih) * 0.5f, iw, ih };
    gfx_rect(tri, 0, GFX_PLAY, 0, 0, 0, 0.0f, tintaBotao, tintaBotao, tintaBotao, a);
    if (primarioPct >= 0) {
      float th = NV_DETW2_TRILHO_H * s;
      GfxRect t = { x + iw + NV_DETW2_BTN_GAPI * s, r.y + (r.h - th) * 0.5f,
                    NV_DETW2_TRILHO_W * s, th };
      gfx_cor(t, 0.5f, tintaBotao, tintaBotao, tintaBotao, 0.30f * a);
      t.w *= (float)primarioPct / 100.0f;
      if (t.w < th) t.w = th;
      gfx_cor(t, 0.5f, tintaBotao, tintaBotao, tintaBotao, a);
    }
    txt_desenhar_alpha(l, x + iw + NV_DETW2_BTN_GAPI * s + tw,
                       r.y + (r.h - l.h) * 0.5f, a); }
}

// Botao secundario: 345x96, raio 64, fundo #222 e texto branco; focado, fundo
// #f5f5f5 e texto #111, com o mesmo anel de 4px. Nao tem icone — no web e so o
// rotulo, e por isso a largura sai de `texto + 2 x 34` e nao da conta do
// primario.
static void desenhaSecundario(GfxRect r, const char *rot, int focado, float a) {
  // A PELE DO SECUNDARIO DA TABELA (botoes.h): contorno de 1,5 px a 22 % em
  // repouso, realce + tinta + luz em foco. A largura e a altura continuam
  // as medidas desta tela.
  if (focado) foco_anel(r, NV_RAIO_PILL, 1.0f, a);   // so com "Foco no cartaz" ligado
  if (detalheRetrato()) {
    botao_pilula(r, "", NULL, focado ? 1.0f : 0.0f, 0, 0, a);
    int c = focado ? (int)(ajustes_acento_tinta(NULL, NULL, NULL) * 255.0f) : 235;
    if (ajustes_vidro()) c = gfx_vidro_tinta(focado ? 1.0f : 0.0f);
    TxtLinha l = txt_linha_corta(TXT_DET_BOTAO, rot, c, c, c, 255, r.w - NV_DETW_BTN2_PADX * 2);
    txt_desenhar_alpha(l, r.x + (r.w - l.w) * .5f, r.y + (r.h - l.h) * .5f, a);
  } else botao_pilula(r, rot, NULL, focado ? 1.0f : 0.0f, 0, 0, a);
}

// Largura do botao primario: padding 54 + icone 28 + vao 21 + texto. A conta e
// a mesma do aparelho e fecha na medida: com "Assistir T1:E1" (tinta 162) da
// 319 contra os 321 lidos na captura. Um rotulo maior cresce a pilula em vez de
// estourar por baixo do texto.
static float larguraPrimario(const char *rot) {
  TxtLinha l = txt_linha(TXT_DET_BOTAO, rot, 0, 0, 0, 255);
  float w = NV_DETW2_BTN_PADX * 2 + NV_DETW2_BTN_ICONE_W + NV_DETW2_BTN_GAPI + l.w;
  if (primarioPct >= 0) w += NV_DETW2_TRILHO_W + NV_DETW2_BTN_GAPI;
  return detalheRetrato() ? fminf(w, (larguraTextoHero() - NV_DETW2_BTN_GAP) * .5f) : w;
}
static float larguraSecundario(const char *rot) {
  TxtLinha l = txt_linha(TXT_DET_BOTAO, rot, 255, 255, 255, 255);
  float w = NV_DETW_BTN2_PADX * 2 + l.w;
  return detalheRetrato() ? fminf(w, (larguraTextoHero() - NV_DETW2_BTN_GAP) * .5f) : w;
}

// O BOTAO DO LEMBRETE — so o relogio, e verde quando esta armado.
//
// Era uma pilula com o despertador e o rotulo "Lembrar-me" / "Lembrete ativo".
// O dono olhou a captura e pediu o contrario: "aqui ser so o relogio e quando
// tiver ativo ele ficar um verdinho bonito". Entao ele passou a ser um CIRCULO
// do mesmo diametro dos vizinhos (96, NV_DETW2_CIRC) — a linha de acoes tem uma
// gramatica so, e um botao de forma propria ali le como peca de outro app.
//
// TRES ESTADOS DE SUPERFICIE, e nenhum deles depende so de cor:
//   desligado, em repouso  circulo #222 e relogio claro, parado, sem ondas
//   LIGADO,    em repouso  circulo ESMERALDA e relogio escuro, tremendo, com
//                          as ondas de som ao lado
//   em foco                circulo claro preenchido e relogio escuro, a mesma
//                          regra dos outros circulares (ver desenhaBotao: o
//                          aparelho marca foco por ESCALA mais inversao de cor,
//                          e nao por anel)
// Quem nao distingue verde de cinza le o estado pelas ONDAS e pelo tremor, que
// so existem com o lembrete ligado. Numa TV a tres metros essa redundancia nao
// e formalidade: o verde e o cinza tem quase a mesma luminancia em quem enxerga
// pouca cor, e ai a unica diferenca que resta e a forma.
//
// O VERDE E O ESMERALDA #66bb6a DA PALETA DE ACENTOS, nao um verde novo — a
// mesma regra que o selo do Social ja segue. Ver agendaui_cor_lembrete: sobre a
// superficie clara do foco ele entra escurecido, porque cheio daria 2,2:1 e
// sumiria.
//
// O NOME DO BOTAO. Este app nao tem canal de leitura de tela (nao ha TTS, nao
// ha voice guidance), e TODOS os circulares dele — mais, assistido, fontes,
// recomendar — sao mudos: foi o que se achou procurando "como os outros icones
// se nomeiam". Em vez de repetir isso, o nome saiu na LINHA DE ESTADO logo
// acima da fileira, que com o botao em foco passa a dizer o nome e o estado.
// E o unico lugar com espaco medido: a grade do hero vem do aparelho e uma
// legenda sob o circulo encostaria na linha de apoio a 4px.
// O GLIFO USA A MEDIDA DA FILEIRA, 0,333, e nao mais um 0,42 proprio.
//
// O 0,42 existia porque o despertador antigo, so de contorno, parecia menor que
// o "+" cheio ao lado. A conta mostrou que a compensacao andava para o lado
// errado: com o icone velho (4762 px de tinta no arquivo de 128, contra 2923 da
// nuvem e 3582 do aviao), 0,42 punha 472 px2 de tinta dentro do circulo de 96,
// contra 182 da nuvem e 223 do aviao. O botao nao estava pequeno, estava
// gritando. Com o desenho novo (4054 px, ver lembrete.svg) o mesmo 0,333 dos
// vizinhos da 253 px2 — dentro da faixa deles, que vai de 118 ("+") a 316
// (olho). Um numero a menos, e o que sobrou e o que a fileira ja usava.
static void desenhaLembrete(GfxRect r, int ligado, int focado, float a) {
  float cr, cg, cb, g;
  int claro = focado || ligado;
  if (focado) {
    float cx = r.x + r.w * 0.5f, cy = r.y + r.h * 0.5f;
    r.w *= NV_DETW2_FOCO_SY; r.h *= NV_DETW2_FOCO_SY;
    r.x = cx - r.w * 0.5f; r.y = cy - r.h * 0.5f;
  }
  if (focado) {
    // Cor de realce, como os vizinhos. `claro` passa a dizer se a SUPERFICIE
    // e clara — e disso que agendaui_cor_lembrete escolhe o verde escurecido
    // ou o cheio; sem lembrete armado o glifo e a tinta de contraste.
    float fr, fg, fb, t = focoAcento(&fr, &fg, &fb);
    luzFoco(r, a);
    gfx_cor(r, NV_RAIO_PILL, fr, fg, fb, a);
    claro = t < 0.5f;
    // Glifo na tinta que contrasta com o realce, armado ou nao: o estado vai
    // pelas ondas e pelo tremor, nao pela cor.
    cr = cg = cb = t; goto glifo;
  } else if (ligado) {
    // ARMADO SEM FOCO: disco CHEIO na cor de realce, sem contorno, glifo na
    // tinta de contraste — igual ao foco, so que no tamanho de repouso. O
    // anel branco fino que esteve aqui um dia "ficou feio" (dono, 21/09/2026),
    // e o disco verde anterior nao conversava com nenhuma cor da tela. As
    // ondas e o tremor do despertador continuam dizendo o estado.
    float fr, fg, fb, t = focoAcento(&fr, &fg, &fb);
    gfx_cor(r, NV_RAIO_PILL, fr, fg, fb, a);
    cr = cg = cb = t;
    goto glifo;
  } else gfx_cor(r, NV_RAIO_PILL, 0.133f, 0.133f, 0.133f, a);
  agendaui_cor_lembrete(ligado, claro, &cr, &cg, &cb);
glifo:
  g = r.w * NV_DETW2_CIRC_GLIFO;
  { GfxRect ic = { r.x + (r.w - g) * 0.5f, r.y + (r.h - g) * 0.5f, g, g };
    agendaui_despertador(ic, ligado, cr, cg, cb, a, SDL_GetTicks(), lembreteEm); }
}

// Ano solto do campo `meta` ("2025 · 1 h 54 min" -> "2025" e "1 h 54 min").
void partirMeta(const char *meta, char *ano, size_t na, char *resto, size_t nr) {
  ano[0] = 0; resto[0] = 0;
  if (!meta || !meta[0]) return;
  const char *sep = strstr(meta, "\xc2\xb7");        // U+00B7
  if (!sep) { snprintf(ano, na, "%s", meta); return; }
  size_t n = (size_t)(sep - meta);
  while (n && (meta[n-1] == ' ')) n--;
  if (n >= na) n = na - 1;
  memcpy(ano, meta, n); ano[n] = 0;
  const char *r = sep + 2;
  while (*r == ' ') r++;
  snprintf(resto, nr, "%s", r);
}

// Selo do IMDb: 60x30, raio 4, amarelo #f6c700 com "IMDb" preto dentro; a nota
// vem 8px depois, em rgb(179,179,179) — a MESMA cor do resto da linha, e nao
// branca. Medido nas duas capturas do aparelho (selo em x=628..687 na serie e
// 714..773 no filme, sempre y=938..967).
//
// NAO e o 109x60 que este arquivo trazia do web: la o logo tem 60 de ALTURA e
// aqui o selo inteiro tem 30. Com o valor do web o selo ficava do dobro do
// tamanho da linha em que vive.
//
// A marca continua DESENHADA (retangulo + texto) e nao rasterizada do SVG: o
// app nao empacota SVG e o arquivo nao entra sem reinstalar o ipk. E o unico
// ponto do selo que nao e 1:1.
//
// A nota sai com VIRGULA decimal ("7,8"), como na referencia — o "%.1f" do C
// escreve ponto e a linha inteira e em portugues.
static float desenhaSeloImdb(float x, float yCentro, int nota, float a) {
  if (nota <= 0) return 0.0f;
  return badge_imdb(x, yCentro - BADGE_H * 0.5f, nota, 0, a);
}

// Ponto separador: disco de 6, e nao a barrinha de 1x14 do web. Sao dois usos
// com a MESMA forma e cores diferentes, e a diferenca de cor e o que agrupa a
// linha: entre generos ele e rgb(179,179,179) (a cor do proprio texto, porque
// ali ele e um "•" da frase) e entre GRUPOS e rgb(128,128,128), mais apagado.
static void desenhaPonto(float x, float yCentro, float lum, float a) {
  GfxRect pt = { x, yCentro - NV_DETW2_PONTO_D * 0.5f,
                 NV_DETW2_PONTO_D, NV_DETW2_PONTO_D };
  gfx_cor(pt, 0.5f, lum, lum, lum, a);
}

// O LOGO SOZINHO, no canto inferior esquerdo, como o outro app faz enquanto o
// trailer toca: metade do tamanho do logo do heroi, base a 96 px do fundo.
static void logoCinema(float a) {
  const char *arqLogo = logoDe(idx);
  GLuint texLogo = arqLogo ? tex_obter_logo_larg_qualquer(arqLogo, larguraLogoHero()) : 0;
  float baseY = trailercinema_base();
  if (a <= 0.005f || ajustes_esconder_logo_trailer()) return;
  if (texLogo) {
    float asp = tex_aspecto(arqLogo);
    float h, w;
    trailercinema_logo(asp, &w, &h);
    gfx_tex_aspect_atual = 0.0f;
    { GfxModo m = tex_marca_escura(arqLogo) ? GFX_MARCA : GFX_TEXTO;
      gfx_rect((GfxRect){ NV_DETW2_X, baseY - h, w, h }, texLogo, m, 0, 0, 0, 0.0f, 1, 1, 1, a); }
  } else {
    const CatItem *ci = cat_item(idx);
    const char *nome = ci ? ci->titulo : NULL;
    if (nome && nome[0]) {
      TxtLinha t2 = txt_linha_corta(TXT_TITULO2, nome, 255, 255, 255, 255, larguraLogoHero() * 0.5f);
      txt_desenhar_alpha(t2, NV_DETW2_X, baseY - t2.h, a);
    }
  }
}

// --- TEXTO INTEIRO NA ABERTURA (#172) ----------------------------------------
//
// COMO A PAGINA ABRIA: detail_abrir zera `t`; o fundo sobe com suave(t) e o
// bloco de texto (heroWeb) com fase2() = suave((t-0.45)/0.55), ou seja, so a
// partir da metade da animacao. So que heroWeb pedia as linhas AQUI, no quadro
// em que ja eram desenhadas: o rasterizador (text.c) tem orcamento por quadro,
// e o que estourava voltava vazio e entrava num quadro depois. Resultado: o
// bloco subia com linhas faltando e o resto ia aparecendo palavra a palavra.
//
// Agora (a) o bloco e DESENHADO desde o primeiro quadro com opacidade quase nula,
// o que rasteriza as linhas enquanto a animacao roda; (b) o portao (textogate.h)
// so revela quando nenhuma linha do bloco ficou pendente — ou em 400 ms, o que
// vier primeiro — e revela TUDO junto, num esvanecimento de 180 ms.
static TextoGate gateHero;
// Sinopse: o que foi desenhado por ultimo, para esvanecer entre o antigo e o
// novo (ingles -> localizado, item raso -> completo) em vez de trocar de uma vez.
static char   sinVisto[900], sinAnt[900];
static int    sinVistoInit;
static Uint32 sinTrocaDesde;
static float  hSinVis;            // altura reservada, suavizada
static int    hSinInit;
static Uint32 hSinTick;
// FAIXA "VAI TOCAR" (2.1): a fonte que o automatico escolheria agora. Refeita
// a cada 250 ms (ou ao mudar o alvo do botao primario) e a altura reservada
// assenta suave, para a chegada da lista de fontes nao dar salto no hero.
#define DET_VAI_GAP 18.0f
static Uint32 vaiTocarEm;
static int    vaiTocarIdx = -1, vaiTocarT, vaiTocarE;
static float  hVaiVis;
static Uint32 hVaiTick;
static int    metaEsqVisto;       // o esqueleto da linha de meta foi mostrado
static Uint32 metaChegouEm;
static Uint32 heroDesde;          // page open: start of the hero enter wave

// 2.1 mock enter (detalhe21/v2 heroRender): meta, Play, circles, version chip
// and synopsis each fade in (460 ms ease-in-out) and rise 24 px (700 ms
// expo-out), 45 ms apart, from 200 ms after open. Back keeps the block motion.
static float heroOnda(float i, float *dy) {
  float ms = (float)(Uint32)(SDL_GetTicks() - heroDesde) - 200.0f - 45.0f * i;
  if (saindo || anim_politica_reduzida) { *dy = 0.0f; return 1.0f; }
  float k = anim_clamp(ms / 460.0f, 0.0f, 1.0f);
  *dy = 24.0f * exp2f(-10.0f * anim_clamp(ms / 700.0f, 0.0f, 1.0f));
  return k < 0.5f ? 2.0f * k * k : 1.0f - 2.0f * (1.0f - k) * (1.0f - k);
}
// Hero action focus as a spring (fill, ink and 1.04 scale ease), not a jump.
static float focoBotao(int i, int alvo) {
  static float v[16];
  static Uint32 tick[16];
  if (i < 0 || i >= 16) return (float)alvo;
  Uint32 ag = SDL_GetTicks();
  float dt = tick[i] ? (float)(Uint32)(ag - tick[i]) * 0.001f : 0.0f;
  tick[i] = ag;
  v[i] = anim_politica_reduzida ? (float)alvo :
         anim_mola(v[i], (float)alvo, dt > 0.05f ? 0.05f : dt, alvo ? NV_MOLA_FOCO : NV_MOLA_DESFOCO);
  return v[i];
}

static void topoEstadoTexto(char *dst, size_t n, int durMin, int pessoal) {
  // A linha da PESSOA no mockup v2: "Nunca visto · 2h36 · termina às 22:47"
  // ou "Parou em T1E3 · faltam 18 min · termina às 20:29". A duracao abre a
  // linha quando nao ha estado melhor para contar; "termina às" fecha sempre.
  const CatItem *ci = cat_item(idx);
  if (!n) return;
  dst[0] = 0;
  if (!ci) return;
  if (pessoal) {
    int st = 0, ep = 0, de = 0;
    if (ehSerie() && episodioAlvo(&st, &ep, &de) && ci->progresso > 0)
      snprintf(dst, n, i18n("Parou em T%d:E%d"), st, ep);
    else if (ehSerie() && episodioAlvo(&st, &ep, &de) && de == 2)
      snprintf(dst, n, i18n("%s T%d:E%d"), i18n("Retomar"), st, ep);
    else if (ci->progresso > 0 && ci->progresso < ajustes_cw_concluido())
      snprintf(dst, n, "%s", i18n("Retomar"));
    else if (cat_visto(ci)) snprintf(dst, n, "%s", i18n("Assistido"));
    else if (cat_historico_estado_id(ci->imdb,ci->tipo)==0)
      snprintf(dst, n, "%s", i18n("Nunca visto"));
    if (!ehSerie() && durMin > 0) {
      char curta[32];
      desc_duracao_min_curta(durMin, curta, sizeof curta);
      size_t k = strlen(dst);
      snprintf(dst + k, n - k, "%s%s", k ? " · " : "", curta);
    }
    if (ci->restanteMin > 0) {
      char falta[64];
      snprintf(falta, sizeof falta, i18n("faltam %d min"), ci->restanteMin);
      size_t k = strlen(dst);
      snprintf(dst + k, n - k, "%s%s", k ? " · " : "", falta);
    }
  }
  if (ci->restanteMin > 0 || (!ehSerie() && durMin > 0)) {
    // O mockup v2 escreve "termina às" em minusculas na pagina do titulo.
    char h[16], fim[160];
    int minutos = ci->restanteMin > 0 ? ci->restanteMin : durMin;
    time_t t2 = time(NULL) + (time_t)(minutos * 60.0);
    struct tm lf;
    localtime_r(&t2, &lf);
    hora_tela(h, sizeof h, &lf);
    snprintf(fim, sizeof fim, i18n("termina \xc3\xa0s %s"), h);
    size_t k = strlen(dst);
    snprintf(dst + k, n - k, "%s%s", k ? " · " : "", fim);
  }
}

static int topoFonteDisponivel(void) {
  const CatItem *ci=cat_item(idx); char alvo[96]; int st=0,ep=0;
  if (!ci || !ci->imdb[0]) return 0;
  if (!vaiTocar.tem) return 1;
  if (ehSerie()) episodioAlvo(&st,&ep,NULL);
  if (st>0 && ep>0) snprintf(alvo,sizeof alvo,"%s:%d:%d",ci->imdb,st,ep);
  else snprintf(alvo,sizeof alvo,"%s",ci->imdb);
  return stream_lista_do_alvo(alvo);
}

static void heroReiniciar(void) {
  textogate_reiniciar(&gateHero);
  notasui_reiniciar();
  serieaud_bloco_reiniciar();
  tgraf_reiniciar();
  sinVisto[0] = sinAnt[0] = 0; sinVistoInit = 0; sinTrocaDesde = 0;
  hSinVis = 0.0f; hSinInit = 0; hSinTick = 0;
  memset(&vaiTocar, 0, sizeof vaiTocar); vaiTocarEm = 0; vaiTocarIdx = -1;
  hVaiVis = 0.0f; hVaiTick = 0;
  metaEsqVisto = 0; metaChegouEm = 0;
  heroDesde = SDL_GetTicks();
}

#define DET_SIN_ESQ_LINHAS   3      // linhas que o esqueleto da sinopse reserva
#define DET_TROCA_MS      200.0f
// Barras arredondadas no lugar de um texto que ainda nao chegou. Tom discreto
// (mesma familia do esqueleto das secoes) e o mesmo gfx_esqueleto do resto do
// app, com a luz passando.
static void esqueletoTexto(float x, float y, float larg, float h, float a) {
  if (a <= 0.005f) return;
  gfx_esqueleto((GfxRect){ x, y, larg, h }, 0.5f, 0.30f, 0.30f, 0.33f, 0.50f * a);
}
static void esqueletoSinopse(float x, float y, float a) {
  static const float frac[DET_SIN_ESQ_LINHAS] = { 1.0f, 0.94f, 0.58f };
  for (int i = 0; i < DET_SIN_ESQ_LINHAS; i++)
    esqueletoTexto(x, y + i * NV_DETW2_LD_SIN + 8.0f,
                   larguraTextoHero() * frac[i], 18.0f, a);
}

// O bloco do heroi anda junto com o cartao do carrossel (heroDx; 0 fora dele).
// Todo x do bloco nasce de NV_DETW2_X, entao deslocar a coluna e deslocar o
// bloco inteiro — sem tocar nas medidas do resto da pagina.
#pragma push_macro("NV_DETW2_X")
#undef NV_DETW2_X
#define NV_DETW2_X ((layout_desktop_ativo()?ANC(ajustes_conteudo_x()-28):heroServidor()?ANC(96.0f):96.0f) + heroDx)
// Unknown language is not evidence of a mismatch. Keep a loaded logo clean;
// only a confirmed foreign image needs a caption. Missing images keep text.
static int mostrarNomeLogo(const CatItem *ci, const char *url, int loaded,
                           const char *language) {
  if (!url || !url[0]) return !loaded;
  if (!ci || !url || !language || !ci->logoIdiomaUrl[0] ||
      !ci->logoIdioma[0] || !strcmp(ci->logoIdioma, "und")) return 0;
  const char *actual = strrchr(url, '/');
  const char *known = strrchr(ci->logoIdiomaUrl, '/');
  // TMDB size variants share the same image path; other hosts do not.
  int same = !strcmp(url, ci->logoIdiomaUrl) ||
    (!strncmp(url, "https://image.tmdb.org/t/p/", 27) &&
     !strncmp(ci->logoIdiomaUrl, "https://image.tmdb.org/t/p/", 27) &&
     actual && known && !strcmp(actual, known));
  return same && strncmp(ci->logoIdioma, language, 2) != 0;
}
// ---- iPhone Duo (tela externa fechada, retrato) ---------------------------
// Coluna centrada na area de conteudo (largura - barra do sistema): logo,
// pilula + discos, chip de qualidade, sinopse em 2 linhas e 2 linhas de meta.
// Medidas em pt do mock (466 pt de largura) via retPt; texto no fator proprio.
static void retTxtCentro(TxtEstilo e, const char *s, int r, int g, int b,
                         float cxEh, float ycEh, float fator, float maxwEh, float a) {
  float eh = gfx_escala(), f = retFator(fator), k = retEm(f, eh);
  TxtLinha l = txt_linha_corta(e, s, r, g, b, 255, maxwEh * k);
  txt_desenhar_alpha(l, cxEh * k - l.w * 0.5f, ycEh * k - l.h * 0.5f, a);
  gfx_escala_sair(eh);
}

// Quebra gulosa em ate 2 linhas (escala corrente); a 2a leva reticencias.
static void retDuasLinhas(TxtEstilo e, const char *s, float maxw, char l1[200], char l2[200]) {
  char *dst[2] = { l1, l2 };
  l1[0] = l2[0] = 0;
  const char *p = s;
  for (int li = 0; li < 2 && *p; li++) {
    char *d = dst[li]; d[0] = 0;
    while (*p == ' ') p++;
    while (*p) {
      const char *fim = strchr(p, ' '); size_t n = fim ? (size_t)(fim - p) : strlen(p);
      char t[200]; size_t cur = strlen(d);
      if (cur + 1 + n >= sizeof t) break;
      memcpy(t, d, cur); if (cur) t[cur++] = ' ';
      memcpy(t + cur, p, n); t[cur + n] = 0;
      if (cur && txt_largura(e, t) > maxw) break;
      memcpy(d, t, cur + n + 1);
      p += n; while (*p == ' ') p++;
    }
    if (li == 1 && *p) {   // sobrou texto: reticencias
      size_t n = strlen(d);
      while (n && txt_largura(e, d) + txt_largura(e, "\xe2\x80\xa6") > maxw) {
        while (n && d[n-1] != ' ') n--;
        if (n) d[--n] = 0;
      }
      strcat(d, "\xe2\x80\xa6");
    }
  }
}

// Linha 1 da meta (selo, generos, ano, temporadas/duracao, IMDb + RT). Retorna
// a largura; desenha em x (escala corrente) quando `desenha`.
static float retMeta1(const CatItem *ci, const char *ano, const char *dur,
                      float x0, float yc, float maxw, float a, int desenha) {
  float x = x0;
  float aa = desenha ? a : 0.0f;
  int algo = 0;
  if (ci) x += badges_desenhar(badges_provedor(ci->provNome), x, yc - 14, 400, 28, aa);
  const char *g = generoDe(idx);
  const char *p = g ? strstr(g, "\xc2\xb7") : NULL;
  while (p) {
    char termo[80]; size_t n;
    p += 2; while (*p == ' ') p++;
    const char *fim = strstr(p, "\xc2\xb7");
    n = fim ? (size_t)(fim - p) : strlen(p);
    while (n && p[n-1] == ' ') n--;
    if (n && n < sizeof termo) {
      memcpy(termo, p, n); termo[n] = 0;
      if (algo) { desenhaPonto(x + (NV_DETW2_BULLET_SEP*0.4f), yc, 0.702f, aa);
                  x += (NV_DETW2_BULLET_SEP*0.4f) * 2 + (NV_DETW2_PONTO_D*0.6f); }
      TxtLinha lt = txt_linha(TXT_DET_META_GEN, termo, 179, 179, 179, 255);
      txt_desenhar_alpha(lt, x, yc - lt.h * 0.5f, aa);
      x += lt.w; algo = 1;
    }
    p = fim;
  }
  const float pontoW = (NV_DETW2_SEP*0.4f) * 2 + (NV_DETW2_PONTO_D*0.6f);
  char col[64]; col[0] = 0;
  if (ehSerie()) { int t = nTemporadasReais();
    if (t > 0) snprintf(col, sizeof col, i18n(t == 1 ? "%d temporada" : "%d temporadas"), t); }
  else snprintf(col, sizeof col, "%s", dur);
  const char *itens[2] = { ano, col };
  for (int i = 0; i < 2; i++) {
    if (!itens[i][0]) continue;
    if (algo) { desenhaPonto(x + (NV_DETW2_SEP*0.4f), yc, 0.502f, aa); x += pontoW; }
    TxtLinha l = txt_linha(TXT_DET_META_FORTE, itens[i], 255, 255, 255, 255);
    txt_desenhar_alpha(l, x, yc - l.h * 0.5f, aa);
    x += l.w; algo = 1;
  }
  { const char *cert = classificacaoDe(ci);
    if (cert[0]) {
      if (algo) { desenhaPonto(x + (NV_DETW2_SEP*0.4f), yc, 0.502f, aa); x += pontoW; }
      if (desenha) x += badge_desenhar(x, yc - BADGE_H * 0.5f, cert, BADGE_NEUTRO, aa);
      else x += badge_largura(cert);
      algo = 1;
    } }
  { unsigned char q[EX_NFONTES] = {0}; NotasPlano plano;
    q[EX_IMDB] = (unsigned char)ajustes_nota_titulo(EX_IMDB);
    q[EX_TOMATOES] = (unsigned char)ajustes_nota_titulo(EX_TOMATOES);
    notasui_planejar(&plano, notasDados()->cru, maxw - (x - x0), algo ? pontoW : 0.0f, q);
    if (plano.n > 0) {
      if (algo) { desenhaPonto(x + (NV_DETW2_SEP*0.4f), yc, 0.502f, aa); x += pontoW; }
      if (desenha) x = notasui_desenhar_linha(&plano, x, yc, a);
      else x += notasui_plano_largura(&plano, 0.0f);
    } }
  return x - x0;
}

static void heroFone(float a, float desloc) {
  const CatItem *ci = cat_item(idx);
  const float eh = gfx_escala();
  const Uint32 agoraH = SDL_GetTicks();
  const float cx = (NV_TELA_W - ANC(nv_inset_d)) * 0.5f;
  const float sobe = (saindo ? (1.0f - a) * 26.0f : 0.0f) + desloc;
  const float contentW = NV_TELA_W - ANC(nv_inset_d);
  versaoRect = (GfxRect){0};
  travaRect = (GfxRect){0};
  maisAncora = (GfxRect){0};
  char travaTxtF[96] = "";
  int travaPerfisF[TRAVA_MEMBROS], nTravaPerfisF = 0;
  int temTravaF = ehSerie() && ci && ci->imdb[0] &&
                  travaui_chip_texto(ci->imdb, travaTxtF, sizeof travaTxtF,
                                     travaPerfisF, &nTravaPerfisF);

  char ano[32], dur[64]; int durMin = 0;
  partirMeta(fichaDe(idx), ano, sizeof ano, dur, sizeof dur);
  { char cru[64]; snprintf(cru, sizeof cru, "%s", dur);
    durMin = minutosDe(cru);
    desc_duracao_txt(cru, dur, sizeof dur);
    if (durMin > 0) desc_duracao_min_curta(durMin, dur, sizeof dur); }
  const char *sin = sinopseDe(idx);

  { int vt_t = 0, vt_e = 0;
    if (ehSerie() && !episodioAlvo(&vt_t, &vt_e, NULL)) vt_t = vt_e = 0;
    if (vaiTocarIdx != idx || vaiTocarT != vt_t || vaiTocarE != vt_e || (Uint32)(agoraH - vaiTocarEm) > 250u) {
      if (ci && ci->imdb[0]) vt_montar(&vaiTocar, ci->imdb, vt_t, vt_e);
      else memset(&vaiTocar, 0, sizeof vaiTocar);
      vaiTocarIdx = idx; vaiTocarT = vt_t; vaiTocarE = vt_e; vaiTocarEm = agoraH; } }

  // --- logo ---
  const char *arqLogo = logoDe(idx);
  const char *nome = mostrarNomeLogo(ci, arqLogo && tex_falhou(arqLogo) ? NULL : arqLogo,
                                    0, desc_tmdb_idioma()) ? tituloDe(idx) : NULL;
  GLuint texLogo = arqLogo ? tex_obter_logo_larg(arqLogo, retPt(243) * 1.04f) : 0;
  titulo_tempo_logo(&detalheTempo, "detalhe", arqLogo, texLogo, 0);
  if (a > 0.05f) titulo_tempo_info(&detalheTempo, "detalhe", ci, 0);
  const float baseLogo = retPt(372) + sobe;
  float aLogo = a;
  { static char logoVisto[600]; static Uint32 logoDesde;
    if (texLogo) {
      if (!arqLogo || strcmp(logoVisto, arqLogo)) {
        snprintf(logoVisto, sizeof logoVisto, "%s", arqLogo ? arqLogo : "");
        logoDesde = SDL_GetTicks(); }
      float f = (float)(SDL_GetTicks() - logoDesde) / 260.0f;
      if (f < 1.0f) aLogo *= f < 0 ? 0 : f;
    } else logoVisto[0] = 0; }
  if (texLogo) {
    float asp = tex_aspecto(arqLogo); if (asp <= 0.0f) asp = 2.5f;
    float h = retPt(98), w = h * asp, wMax = retPt(243);
    if (w > wMax) { w = wMax; h = w / asp; }
    GfxRect r = { cx - w * 0.5f, baseLogo - h, w, h };
    int zoom = !saindo && !anim_politica_reduzida && !gfx_transformado();
    if (zoom) {
      float ms = (float)(SDL_GetTicks() - heroDesde);
      float k = anim_clamp(ms / 500.0f, 0, 1);
      aLogo *= k < .5f ? 2*k*k : 1 - 2*(1-k)*(1-k);
      float sL = 1.0f + 0.04f * exp2f(-10.0f * anim_clamp(ms / 900.0f, 0, 1));
      gfx_transformar(r.x, r.y + r.h, sL, 0, 0);
    }
    GfxModo m = tex_marca_escura(arqLogo) ? GFX_MARCA : GFX_TEXTO;
    gfx_tex_aspect_atual = 0.0f;
    gfx_rect(r, texLogo, m, 0,0,0,0.0f, 1,1,1, aLogo);
    if (zoom) gfx_sem_transformar();
    titulo_tempo_logo(&detalheTempo, "detalhe", arqLogo, texLogo, aLogo > 0.05f);
  } else if (nome) {
    retTxtCentro(TXT_TITULO2, nome, 255,255,255, cx, baseLogo - retPt(45), 1.0f, contentW - retPt(32), a);
  }

  // --- pilula + discos ---
  char rot[48]; int retomando = 0;
  { int t=0,e=0,de=0;
    if (ehSerie() && episodioAlvo(&t,&e,&de) && t>0 && e>0 && de>=2)
      { snprintf(rot,sizeof rot,i18n("%s T%d:E%d"),i18n(de==2?"Retomar":"Próximo"),t,e); retomando=(de==2); }
    else { snprintf(rot,sizeof rot,"%s",det_rotulo_primario(ci?ci->progresso:0, ajustes_cw_concluido())); retomando=!ehSerie(); } }
  (void)retomando;
  if (ci && ehSerie() && rewatch_ativa(ci->imdb)) { int t=0,e=0; if (episodioAlvo(&t,&e,NULL)) snprintf(rot,sizeof rot,i18n("Reassistindo T%dE%d"),t,e); }
  else if (ci && ehSerie()) { int total=0,vistos=0; extras_progresso_serie(&vistos,&total); if (total>0 && vistos>=total) snprintf(rot,sizeof rot,"%s",i18n("Reassistir do início")); }

  int n = nBotoes();
  if (botao >= n) botao = n - 1;
  int iLista = -1, iMais = -1;
  for (int i = 1; i < n; i++) { int ac = acaoEm(i);
    if (ac == ACAO_LISTA && iLista < 0) iLista = i;
    else if (ac == ACAO_MAIS && iMais < 0) iMais = i; }
  const float dC = retPt(55), gapD = retPt(12.5f), pw = retPt(221);
  const float yRow = retPt(395) + sobe;
  const float rowW = pw + (dC + gapD) * ((iLista >= 0) + (iMais >= 0));
  float x0 = cx - rowW * 0.5f;
  { float dy, k = heroOnda(0.0f, &dy);
    GfxRect rp = { x0, yRow + dy, pw, dC };
    float f = focoBotao(0, nivel == 0 && !focoVersao && !focoTrava && botao == 0);
    float aP = a * k;
    rp = detalheEscala(rp, f, NV_DETW2_FOCO_SX - 1.0f);
    int tb = botao_superficie(rp, 1.0f, aP);
    float t = tb / 255.0f, s = rp.h / NV_DETW2_BTN_H;
    float iw = NV_DETW2_BTN_ICONE_W * s, ih = NV_DETW2_BTN_ICONE_H * s, gi = NV_DETW2_BTN_GAPI * s;
    float fG = retFator(0.8f), kG = retEm(fG, eh);
    TxtLinha lb = txt_linha_corta(TXT_DET_BOTAO, rot, tb,tb,tb,255, (rp.w - NV_DETW2_BTN_PADX*2*s - iw - gi) * kG);
    float lw = lb.w / kG, x = rp.x + (rp.w - (iw + gi + lw)) * 0.5f;
    txt_desenhar_alpha(lb, (x + iw + gi) * kG, (rp.y + rp.h * 0.5f) * kG - lb.h * 0.5f, aP);
    gfx_escala_sair(eh);
    gfx_rect((GfxRect){x, rp.y + (rp.h - ih) * 0.5f, iw, ih}, 0, GFX_PLAY, 0,0,0,0.0f, t,t,t, aP);
    primarioPct = -1;
    if (aP > 0.3f) ponteiro_alvo(rp.x, rp.y, rp.w, fmaxf(rp.h, retPt(44)), ponteiroDetalhe, NULL, -1, 0);
  }
  { int idxs[2] = { iLista, iMais }; float xd = x0 + pw + gapD;
    for (int j = 0; j < 2; j++) { int nb = idxs[j]; if (nb < 0) continue;
      float dy, k = heroOnda(0.5f * nb, &dy);
      GfxRect rc = { xd, yRow + dy, dC, dC };
      desenhaBotao(rc, NULL, acaoEm(nb), focoBotao(nb, nivel == 0 && !focoVersao && !focoTrava && botao == nb), a * k);
      if (acaoEm(nb) == ACAO_MAIS) maisAncora = rc;
      if (a * k > 0.3f) ponteiro_alvo(rc.x, rc.y, rc.w, fmaxf(rc.h, retPt(44)), ponteiroDetalhe, NULL, -1, nb);
      xd += dC + gapD; } }

  // --- chip de qualidade ---
  if (vaiTocar.tem) {
    char texto[240]; VaiTocar compact = vaiTocar; compact.idiomas[0] = 0;
    vt_chip_texto(&compact, texto, sizeof texto);
    float f = retFator(0.63f), k = retEm(f, eh);
    TxtLinha q = txt_linha(TXT_ILHA_SUB, texto, 225,227,232,255);
    float qw = q.w / k, ch = retPt(24), dot = retPt(6), pad = retPt(10);
    float cw = qw + dot + retPt(6) + pad * 2, yc = retPt(478) + sobe;
    float xc = cx - cw * 0.5f;
    txt_desenhar_alpha(q, (xc + pad + dot + retPt(6)) * k, yc * k - q.h * 0.5f, a);
    gfx_escala_sair(eh);
    plrui_material_plano((GfxRect){xc, yc - ch * 0.5f, cw, ch}, ch * 0.5f, a);
    gfx_cor((GfxRect){xc + pad, yc - dot * 0.5f, dot, dot}, 0.5f, 0.30f, 0.85f, 0.45f, a);
    // o texto foi desenhado antes do fundo: redesenha por cima
    f = retFator(0.63f); k = retEm(f, eh);
    txt_desenhar_alpha(q, (xc + pad + dot + retPt(6)) * k, yc * k - q.h * 0.5f, a);
    gfx_escala_sair(eh);
  }

  if (temTravaF) {
    float yc = (vaiTocar.tem ? retPt(506) : retPt(478)) + sobe;
    float f = retFator(0.60f), k = retEm(f, eh);
    float d = retPt(16), ic = retPt(12), pad = retPt(10), ch = retPt(24);
    int nVis = nTravaPerfisF > 4 ? 4 : nTravaPerfisF;
    float rostosW = nVis > 0 ? d + d * 0.72f * (float)(nVis - 1) : 0.0f;
    float fixoW = pad + ic + retPt(6) + (rostosW > 0.0f ? rostosW + retPt(6) : 0.0f) + pad;
    int ink = focoTrava ? ajustes_tinta_foco() : 236;
    TxtLinha lt = txt_linha_corta(TXT_ILHA_APOIO, travaTxtF, ink, ink, ink, 255,
                                  (contentW - retPt(32) - fixoW) * k);
    float cw = fixoW + lt.w / k;
    float xc = cx - cw * 0.5f;
    gfx_escala_sair(eh);
    travaRect = (GfxRect){xc, yc - ch * 0.5f, cw, ch};
    plrui_material_plano(travaRect, ch * 0.5f, a);
    if (travaFoco > 0.01f) plrui_pilula_foco(travaRect, travaFoco * a);
    gfx_icone((GfxRect){xc + pad, yc - ic * 0.5f, ic, ic}, "aj_lock",
              ink / 255.0f, ink / 255.0f, ink / 255.0f, a);
    if (nVis > 0) travaui_rostos(xc + pad + ic + retPt(6), yc - d * 0.5f, d, travaPerfisF, nVis, a);
    f = retFator(0.60f); k = retEm(f, eh);
    txt_desenhar_alpha(lt, (xc + fixoW - pad) * k, yc * k - lt.h * 0.5f, a);
    gfx_escala_sair(eh);
    if (a > 0.3f) ponteiro_alvo(travaRect.x, travaRect.y, travaRect.w, fmaxf(travaRect.h, retPt(44)), ponteiroDetalhe, NULL, -6, 0);
  }
  float travaShift = (temTravaF && vaiTocar.tem) ? retPt(28) : 0.0f;

  // --- sinopse em 2 linhas ---
  if (sin && sin[0]) {
    float f = retFator(0.49f), k = retEm(f, eh);
    char l1[200], l2[200];
    float maxwEh = fminf(retPt(340), contentW - retPt(32));
    retDuasLinhas(TXT_DET_SIN, sin, maxwEh * k, l1, l2);
    gfx_escala_sair(eh);
    if (l1[0]) retTxtCentro(TXT_DET_SIN, l1, 190,190,190, cx, retPt(522) + sobe + travaShift, 0.49f, maxwEh, a);
    if (l2[0]) retTxtCentro(TXT_DET_SIN, l2, 190,190,190, cx, retPt(538) + sobe + travaShift, 0.49f, maxwEh, a);
  }

  // --- meta ---
  { const float y1 = retPt(575) + sobe + travaShift, y2 = retPt(600) + sobe + travaShift;
    const float maxwEh = contentW - retPt(16);
    float f = retFator(0.47f), k = retEm(f, eh);
    float maxw = maxwEh * k;
    float w1 = retMeta1(ci, ano, dur, 0, 0, maxw, a, 0);
    retEm(f, eh);
    retMeta1(ci, ano, dur, cx * k - w1 * 0.5f, y1 * k, maxw, a, 1);
    { unsigned char q[EX_NFONTES] = {0}; NotasPlano plano;
      for (int f = 0; f < EX_NFONTES; f++)
        q[f] = (f != EX_IMDB && f != EX_TOMATOES) ? (unsigned char)ajustes_nota_titulo(f) : 0;
      retEm(f, eh);
      notasui_planejar(&plano, notasDados()->cru, maxw, 0.0f, q);
      if (plano.n > 0) {
        float w2 = notasui_plano_largura(&plano, 0.0f);
        notasui_desenhar_linha(&plano, cx * k - w2 * 0.5f, y2 * k, a);
      } }
    gfx_escala_sair(eh); }
}

// A ETIQUETA DO CIRCULAR DE ASSISTIDO (o que heroSpecAgir faz no OK): na
// reassistida, "Mark as rewatched" (registra a revista, como o menu de
// episodios); fora dela, Unmark do episodio visto ou Mark do episodio.
static void heroSpecEtiquetaAssistido(char *dst, size_t n) {
  const CatItem *ci = cat_item(idx);
  int t = 0, e = 0;
  if (heroSpecEpisodio(&t, &e)) {
    if (ci && rewatch_ativa(ci->imdb)) snprintf(dst, n, "%s", i18n("Marcar como revisto"));
    else if (ci && vistoep_estado(ci->imdb, t, e) == 1) snprintf(dst, n, "%s", i18n("Desmarcar este episódio"));
    else snprintf(dst, n, i18n("Marcar T%d:E%d como assistido"), t, e);
  } else snprintf(dst, n, "%s", i18n("Marcar como assistido"));
}
#ifdef NV_SHOT_HOOKS
void detail_shot_etiqueta_assistido(char *dst, size_t n) { heroSpecEtiquetaAssistido(dst, n); }
#endif
// O HERO [spec] (srj7l..rMVS2): monta o DetHeroDados do titulo aberto e
// desenha pela mesma funcao que o harness das pranchas usa.
static int heroSpec(float a, float desloc, int sala) {
  const CatItem *ci = cat_item(idx);
  DetHeroDados d;
  char prim[96], meta[256], nota[16], prog[320], resta[32], falta[64], kick[200];
  char etqAss[96], etqTr[192], ano[32], dur[64];
  const char *arq = logoDe(idx);
  int b, n = nBotoes(), t, e, nt;
  memset(&d, 0, sizeof d);
  if (arq && !tex_falhou(arq)) {
    GLuint tex = tex_obter_logo_larg(arq, 640.0f);
    if (tex) { d.logo = tex; d.logoAspecto = tex_aspecto(arq); d.logoMarca = tex_marca_escura(arq); }
  }
  d.titulo = tituloDe(idx);
  // Meta: generos (sem o tipo), ano, temporadas e classificacao indicativa.
  partirMeta(fichaDe(idx), ano, sizeof ano, dur, sizeof dur);
  meta[0] = 0;
  { const char *g = generoDe(idx), *p = g ? strstr(g, "\xc2\xb7") : NULL;
    // O primeiro pedaco so sai quando e o ROTULO DO TIPO ("Movie"/"TV Show" e
    // os originais "Filme"/"Programa de TV" do pacote). Catalogo de addon que
    // ja chega sem o tipo ("Crime · Drama") fica inteiro — o ref da prancha
    // comeca em "Crime".
    int ehTipo = 0;
    if (p) {
      size_t n = (size_t)(p - g);
      while (n && (g[n-1] == ' ')) n--;
      char pedaco[48];
      if (n < sizeof pedaco) {
        memcpy(pedaco, g, n); pedaco[n] = 0;
        ehTipo = !strcmp(pedaco, "Filme") || !strcmp(pedaco, "Programa de TV") ||
                 !strcmp(pedaco, i18n("Filme")) || !strcmp(pedaco, i18n("Programa de TV"));
      }
    }
    const char *ini = g;
    if (p && ehTipo) { ini = p + 2; while (*ini == ' ') ini++; }
    if (ini) snprintf(meta, sizeof meta, "%s", ini);
    // CB-01/CF-01: dois generos no hero; a lista inteira fica em Sobre.
    if (estiloVitrine()) {
      char *q = strstr(meta, " \xc2\xb7 ");
      if (q) q = strstr(q + 4, " \xc2\xb7 ");
      if (q) *q = 0;
    } }
  if (ano[0]) snprintf(meta + strlen(meta), sizeof meta - strlen(meta), "%s%s", meta[0] ? " · " : "", ano);
  nt = ehSerie() ? extras_n_temporadas() : 0;
  if (estiloVitrine()) nt = temporadasSemEspeciais();   // CB-01: "2 temporadas"
  if (nt > 0) {
    char q[48];
    snprintf(q, sizeof q, i18n(nt == 1 ? "%d temporada" : "%d temporadas"), nt);
    // Na prancha em ingles o fragmento e titular ("2 Seasons"); o i18n guarda
    // a forma corrida ("2 seasons") para uso no meio de frase. Ajusta so aqui.
    if (!strcmp(idioma_iso(ajustes_idioma()), "en")) {
      char *w = q;
      while (*w && ((*w >= '0' && *w <= '9') || *w == ' ')) w++;
      if (*w >= 'a' && *w <= 'z') *w = (char)(*w - 'a' + 'A');
    }
    snprintf(meta + strlen(meta), sizeof meta - strlen(meta), "%s%s", meta[0] ? " · " : "", q);
  }
  if (!ehSerie() && estiloVitrine() && filmeMinTotal() > 0) {   // CF-01: "2017 · 2 h 44 min"
    char q[32];
    duracaoEspacada(filmeMinTotal(), q, sizeof q);
    snprintf(meta + strlen(meta), sizeof meta - strlen(meta), "%s%s", meta[0] ? " · " : "", q);
  }
  // No Cinema B a classificacao mora em Sobre e em Detalhes (CB-06, CS-08).
  { const char *cert = estiloVitrine() ? "" : classificacaoDe(ci);
    size_t usado = strlen(meta), sep = usado ? strlen(" · ") : 0;
    size_t precisa = strlen(cert) + sep + 1;
    if (cert[0] && precisa <= sizeof meta - usado)
      snprintf(meta + usado, sizeof meta - usado, "%s%s", usado ? " · " : "", cert); }
  d.meta = meta;
  nota[0] = 0;
  if (notaDe(idx) > 0) badge_nota_texto(nota, sizeof nota, notaDe(idx));
  d.imdb = nota;
  // CB-01/CF-01: no Cinema B o destaque segue Ajustes > Notas no titulo, na
  // ordem da pessoa, com no maximo tres.
  if (estiloVitrine()) {
    static NotasPlano plano;
    unsigned char q[EX_NFONTES] = {0};
    int i, f;
    for (i = 0; i < 3 && (f = notaFonte(i)) >= 0; i++) q[f] = 1;
    notasui_planejar(&plano, notasDados()->cru, 900.0f, 0.0f, q);
    d.notas = &plano;
  }
  d.servidores = servidoresDisponiveis;
  // Primario: a regra da TV (Continue/Watch + episodio; reassistida).
  if (heroSpecEpisodio(&t, &e)) {
    int de = 0;
    episodioAlvo(&t, &e, &de);
    // STAGE (iqYfG): o episodio sai do primario e vira a pilula grudada nele
    // ("S2:E2 · 22m left"), entao o botao le so "Continue". Orbit/Tabs/
    // Showcase mantem o rotulo com o episodio (Lotes 1/2).
    if (estiloPalco()) snprintf(prim, sizeof prim, "%s", i18n(de == 2 ? "Continuar" : "Assistir"));
    else snprintf(prim, sizeof prim, i18n("%s T%d:E%d"), i18n(de == 2 ? "Continuar" : "Assistir"), t, e);
  } else snprintf(prim, sizeof prim, "%s", i18n(heroSpecPontoSalvo() ? "Continuar" : "Assistir"));
  if (ci && ehSerie() && rewatch_ativa(ci->imdb)) {
    int rt = 0, re = 0;
    if (episodioAlvo(&rt, &re, NULL)) snprintf(prim, sizeof prim, i18n("Reassistindo T%dE%d"), rt, re);
  } else if (ci && ehSerie()) {
    int total = 0, vistos = 0;
    extras_progresso_serie(&vistos, &total);
    if (total > 0 && vistos >= total) snprintf(prim, sizeof prim, "%s", i18n("Reassistir do início"));
  }
  d.primario = prim;
  for (b = 0; b < n; b++) d.tem[heroSpecAcao(acaoEm(b))] = 1;
  d.salvo = ci && ci->naLista;
  { int vt = 0, ve = 0;
    d.visto = ci && (heroSpecEpisodio(&vt, &ve) ? vistoep_estado(ci->imdb, vt, ve) == 1 : cat_visto(ci)); }
  d.etiqueta[DET_HERO_SALVAR] = i18n("Salvar na biblioteca");
  heroSpecEtiquetaAssistido(etqAss, sizeof etqAss);
  d.etiqueta[DET_HERO_ASSISTIDO] = etqAss;
  snprintf(etqTr, sizeof etqTr, "%s",
           extras_n_trailers() > 0 && extras_trailer_nome(0)[0] ? extras_trailer_nome(0) : i18n("Trailer"));
  d.etiqueta[DET_HERO_TRAILER] = etqTr;
  d.etiqueta[DET_HERO_JUNTOS] = i18n("Assistir Juntos");
  d.etiqueta[DET_HERO_NOTA] = i18n(ehSerie() ? "Avaliar o episódio de hoje" : "Avaliar");
  d.etiqueta[DET_HERO_MAIS] = i18n("Mais opções");
  // Progresso: "S2:E2 · The Afterhours · 22m left" e o trilho.
  { int rm = heroSpecRestanteMin();
    resta[0] = 0;
    if (rm > 0 && rm < 60) snprintf(resta, sizeof resta, i18n("faltam %dmin"), rm);
    else if (rm >= 60) snprintf(resta, sizeof resta, i18n("faltam %dh%02d"), rm / 60, rm % 60); }
  prog[0] = 0;
  d.progressoPct = -1.0f;
  d.chipEp = NULL;
  if (resta[0] && ci) {
    heroSpecKicker(kick, sizeof kick);
    snprintf(falta, sizeof falta, "%s", resta);
    snprintf(prog, sizeof prog, "%s%s%s", kick, kick[0] ? " · " : "", falta);
    d.progressoPct = (float)heroSpecRetomadaPct(NULL, NULL) / 100.0f;
    // STAGE: a linha+trilho debaixo dos botoes nao existe no palco — a
    // retomada mora na pilula grudada no primario, sem duplicar a leitura.
    if (estiloPalco()) {
      int tt = 0, ee = 0;
      char rot[48];
      static char chip[160];
      rot[0] = 0;
      if (heroSpecEpisodio(&tt, &ee)) heroSpecEpRotulo(rot, sizeof rot, tt, ee);
      snprintf(chip, sizeof chip, "%s%s%s", rot, rot[0] ? " · " : "", falta);
      d.chipEp = chip;
      prog[0] = 0;
      d.progressoPct = -1.0f;
    }
  }
  // CINEMA B (CB-01): o episodio a esquerda e "27 min restantes" a direita.
  { static char dir[48];
    d.progressoDir = NULL;
    if (estiloVitrine() && resta[0] && ci) {
      int rm = heroSpecRestanteMin();
      heroSpecKicker(kick, sizeof kick);
      snprintf(prog, sizeof prog, "%s", kick);
      if (rm >= 60) snprintf(dir, sizeof dir, i18n("%dh%02d restantes"), rm / 60, rm % 60);
      else snprintf(dir, sizeof dir, i18n("%d min restantes"), rm);
      // Filme (CF-01): "Parou em 1 h 32 min" e "1 h 12 min restantes".
      if (!ehSerie() && filmeMinTotal() > 0) {
        char q[32];
        int vis = filmeMinTotal() - rm;
        duracaoEspacada(vis > 0 ? vis : 0, q, sizeof q);
        snprintf(prog, sizeof prog, i18n("Parou em %s"), q);
        duracaoEspacada(rm, q, sizeof q);
        snprintf(dir, sizeof dir, i18n("%s restantes"), q);
      }
      d.progressoDir = dir;
    } }
  d.progresso = prog;
  d.sinopse = sinopseDe(idx);
  d.vitrine = estiloVitrine();
  d.filme = !ehSerie();
  if (sala) {
    float dy;
    dethero_desenhar(&d, 0.0f, NULL);      // so mede: a ancora e a da pagina do titulo
    dy = dethero_sala_dy(d.progressoPct >= 0 && d.progresso && d.progresso[0]);
    logotitulo_desenhar(ci, tituloDe(idx), TXT_CB_96B, ANC(120.0f), 478 + dy, 640, 106, 760, a);
    { GfxTransforma ant = gfx_transforma_ler();
      gfx_transformar_sobre(0, 0, 1, 0, dy);
      dethero_meta_sala_notas(meta, d.notas, a);
      gfx_transforma_por(ant); }
    return 1;
  }
  // Com um overlay do hero aberto (nota, confirmacao, ficha) o foco mora nele:
  // a linha fica em repouso e sem etiqueta (BExHu, vcR3S, NjJ50).
  { int relogio = ilha_relogio_focado() || dethero_nota_aberta() || rewatchui_confirmar_aberta() ||
                  sinopse_aberta();
    for (b = 0; b < n; b++)
      d.foco[heroSpecAcao(acaoEm(b))] = focoBotao(b, nivel == 0 && !relogio && botao == b);
    d.focoEtiqueta = nivel == 0 && !relogio ? heroSpecAcao(acaoEm(botao)) : -1; }
  d.maisOculto = detmais_cobre();
  { // STAGE: o bloco do hero senta DENTRO da moldura (x 160 contra 120).
    // CB-23/24 · cartao do carrossel: a coluna segue heroDx (o voo, a tira
    // de titulos e a mola do texto carTxt, ja com os 72 da borda do cartao;
    // o desloc ja traz os 64 que ela sobe). heroDx conta a coluna antiga em
    // 96; a do Hero e 120 (DHV_X). Uma transformacao so.
    float dx = (estiloPalco() ? 40.0f : 0.0f) + (carro ? heroDx - (ANC(120.0f) - 96.0f) * carTxt : 0.0f);
    int move = (dx != 0.0f || desloc != 0.0f) && !gfx_transformado();
    if (move) gfx_transformar(0, 0, 1, dx, desloc);
    dethero_desenhar(&d, a, &heroSpecSaida);
    if (move) gfx_sem_transformar(); }
  for (b = 0; b < DET_HERO_N; b++) {
    heroSpecSaida.botao[b].y += desloc;
    if (estiloPalco()) heroSpecSaida.botao[b].x += 40.0f;
    if (carro) heroSpecSaida.botao[b].x += heroDx - (ANC(120.0f) - 96.0f) * carTxt;
  }
  maisAncora = heroSpecSaida.botao[DET_HERO_MAIS];
  // A abertura do player continua este quadro: o logo vai ao centro e a linha
  // de progresso se curva ate virar o anel (sem linha, o Play vira o anel).
  { float dx = (estiloPalco() ? 40.0f : 0.0f) + (carro ? heroDx - (ANC(120.0f) - 96.0f) * carTxt : 0.0f);
    GfxRect lg = heroSpecSaida.logo, tr = heroSpecSaida.trilho;
    lg.x += dx; lg.y += desloc; tr.x += dx; tr.y += desloc;
    if (a > 0.3f) {
      player_morph_de(lg, heroSpecSaida.botao[DET_HERO_CONTINUAR]);
      if (tr.w > 0.0f) player_morph_linha(tr, d.progressoPct, heroSpecSaida.trilhoCor);
    } }
  if (a > 0.3f)
    for (b = 0; b < n; b++) {
      GfxRect r = heroSpecSaida.botao[heroSpecAcao(acaoEm(b))];
      if (r.w > 0.0f) ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroDetalhe, NULL, -1, b);
    }
  return 0;
}

int detail_hero_sala(const char *imdb) {
  const CatItem *ci = aberto ? cat_item(idx) : NULL;
  size_t n = ci ? strlen(ci->imdb) : 0;
  if (!n || !imdb || strncmp(ci->imdb, imdb, n) || (imdb[n] && imdb[n] != ':') || !heroSpecAtivo()) return 0;
  return heroSpec(1, 0, 1);
}
// Os overlays do hero [spec], por cima de tudo da pagina.
static void heroSpecOverlays(void) {
  if (dethero_nota_aberta()) {
    DetHeroNota n;
    char kick[200];
    const CatItem *ci = cat_item(idx);
    heroSpecKickerDe(kick, sizeof kick, heroSpecNotaTemEp, heroSpecNotaT, heroSpecNotaE);
    n.kicker = kick;
    n.pergunta = i18n(ehSerie() ? "Como foi o episódio de hoje?" : "Avaliar");
    n.sinoLigado = ci && ci->imdb[0] && agenda_lembrete(ci->imdb);
    dethero_nota_desenhar(&n, 1.0f);
  }
  if (rewatchui_confirmar_aberta()) rewatchui_confirmar_desenhar(1.0f);
}

static void heroWeb(float a, float desloc) {
  if (a <= 0.005f) return;
  if (heroSpecAtivo()) { heroSpec(a, desloc, 0); return; }
  if (detalheRetratoFone() && !heroServidor()) { heroFone(a, desloc); return; }
  const CatItem *ci = cat_item(idx);

  char ano[32], dur[64];
  int durMin = 0;   // minutos do filme, lidos do texto cru (antes da traducao)
  partirMeta(fichaDe(idx), ano, sizeof ano, dur, sizeof dur);
  { char cru[64]; snprintf(cru, sizeof cru, "%s", dur);
    durMin = minutosDe(cru);
    desc_duracao_txt(cru, dur, sizeof dur);   // "142 min" -> forma do idioma da UI
    // A linha de meta do hero usa a forma COMPACTA do mockup v2 ("2h36");
    // o texto que nao e numero+unidade sai como veio, sem traducao dupla.
    if (durMin > 0) desc_duracao_min_curta(durMin, dur, sizeof dur); }

  const char *sin = sinopseDe(idx);

  // --- ORDEM DA COLUNA, como a referencia do dono -----------------------------
  //
  // De cima para baixo: logo, linha de meta (ano, temporadas, classificacao),
  // generos, quem dirigiu, sinopse, linha de retomada e por fim os BOTOES.
  //
  // Antes os botoes vinham logo abaixo do logo e generos/classificacao caiam no
  // rodape, o que separava a informacao do titulo em dois blocos com a acao no
  // meio. Na referencia tudo que DESCREVE o titulo vem junto e a acao fecha o
  // bloco — foi isso que o dono pediu ao comparar as duas telas.
  //
  // Continua ancorado na BASE: a sinopse muda de altura conforme o texto, e
  // ancorar no topo faria o botao dancar de titulo para titulo.
  // A ACAO VEM LOGO ABAIXO DO LOGO, e todo o texto que DESCREVE o titulo vem
  // junto, embaixo dela.
  //
  // Estava ao contrario: as acoes fechavam o bloco, com ~500 px de texto acima
  // delas — o unico alvo interativo da tela era o mais distante do topo. MEDIDO
  // na referencia (TCL, 1920x1080): logo 311..473, ACOES 509..608, apoio
  // 640..685, sinopse 700..900, meta 938..970, classificacao/pais 1003..1045.
  //
  // Isto NAO reintroduz o defeito que motivou a ordem antiga. Aquele era a
  // informacao PARTIDA EM DOIS — parte acima da acao, parte no rodape. Aqui a
  // acao sobe e o texto desce INTEIRO, num bloco so. As proprias constantes
  // deste arquivo ja descreviam esta ordem (NV_DETW_GAP_ACOES e literalmente
  // "acoes -> Diretor:"); o codigo e que tinha derivado do token sheet.
  //
  // Continua empilhando DE BAIXO PARA CIMA e ancorado na base: a sinopse muda
  // de altura com o texto, e ancorar no topo faria o bloco inteiro dancar de
  // titulo para titulo. Isso ficou CONFIRMADO no aparelho: entre a serie (5
  // linhas de sinopse) e o filme (4) as duas linhas de meta caem exatamente nos
  // mesmos y (938 e 999) e a ULTIMA linha de sinopse tambem — o que cresce para
  // cima e o resto da pilha.
  //
  // A GRADE NOVA, medida na TCL: acoes 512..606, apoio 649..675, sinopse em
  // passo de 40 terminando com a tinta em 890, meta 1 (generos/data/IMDb)
  // 938..968 e meta 2 (selo de contorno + pais) 999..1048.
  //
  // A LINHA DE GENEROS SOLTA DEIXOU DE EXISTIR: no aparelho os generos abrem a
  // primeira linha de meta, e ano e nota vem depois deles, separados por ponto.
  // Aqui eram duas linhas — uma so com generos, outra com ano e duracao — e o
  // selo do IMDb ficava sozinho encostado na borda direita da tela, a meio
  // metro do bloco de texto a que pertence.
  // A linha "Retomada disponivel N% Episodio TxEy" saiu (dono, 12/10/2026):
  // o progresso agora e uma barra dentro do proprio botao de retomar.
  float temRetom = 0.0f;
  float hSin = 0.0f;
  if (sin) hSin = txt_bloco_corta(heroServidor() ? TXT_CAPTION : TXT_DET_SIN, sin, 255, 255, 255, -1.0f, 0.0f,
                            larguraTextoHero(), heroServidor() ? 34 : NV_DETW2_LD_SIN, 0.0f,
                            NV_DETW2_SIN_LINHAS);
  // DADO A CAMINHO: sinopse e meta chegam da rede depois que a pagina abre.
  // Enquanto o pedido esta em voo desenha-se o ESQUELETO do texto no lugar e
  // RESERVA-SE a altura dele; quando o texto chega ele esvanece por cima e a
  // altura assenta suave — sem isso o logo e os botoes davam um salto do tamanho
  // da sinopse. Teto de 6 s apos a revelacao: um pedido que nunca volta nao
  // deixa a pagina pulsando para sempre.
  Uint32 agoraH = SDL_GetTicks();
  int gateAberto = textogate_aberto(&gateHero);
  // (conta tambem com o portao fechado: a altura ja nasce reservada, senao ela
  // cresceria de 0 durante a propria revelacao)
  int chegando = (!gateAberto || (Uint32)(agoraH - gateHero.pronto) < 6000u) &&
                 (desc_episodios_carregando(idx) || extras_carregando());
  int esqSin = !sin && chegando;
  { // troca de texto -> esvanece
    const char *atual = sin ? sin : "";
    if (sinVistoInit && strcmp(atual, sinVisto) != 0 && gateAberto &&
        !anim_politica_reduzida) {
      snprintf(sinAnt, sizeof sinAnt, "%s", sinVisto);
      sinTrocaDesde = agoraH ? agoraH : 1u;
    }
    if (!sinVistoInit || strcmp(atual, sinVisto) != 0)
      snprintf(sinVisto, sizeof sinVisto, "%s", atual);
    sinVistoInit = 1;
  }
  { float alvo = sin ? hSin : (esqSin ? DET_SIN_ESQ_LINHAS * NV_DETW2_LD_SIN : 0.0f);
    float dt = hSinTick ? (float)(Uint32)(agoraH - hSinTick) : 0.0f;
    hSinTick = agoraH;
    if (dt > 100.0f) dt = 100.0f;
    if (!hSinInit || anim_politica_reduzida || !gateAberto) hSinVis = alvo;
    else {
      hSinVis += (alvo - hSinVis) * (1.0f - expf(-dt / 90.0f));
      if (fabsf(alvo - hSinVis) < 0.5f) hSinVis = alvo;
    }
    hSinInit = 1;
    hSin = layout_desktop_ativo() ? fmaxf(alvo,hSinVis) : hSinVis; }
  const char *arqLogo = logoDe(idx);
  const char *nome = mostrarNomeLogo(ci, arqLogo && tex_falhou(arqLogo) ? NULL : arqLogo,
                                    0, desc_tmdb_idioma()) ? tituloDe(idx) : NULL;
  int nomeAbaixo = nome && arqLogo && !tex_falhou(arqLogo) && !heroServidor();
  TxtEstilo nomeEstilo = nomeAbaixo || detalheRetrato() ? TXT_DET_META2 : TXT_TITULO1;
  float nomePasso = nomeAbaixo || detalheRetrato() ? 34.0f : 82.0f;
  float hNome = nome ? txt_bloco(nomeEstilo, nome, 255, 255, 255,
                                -1, 0, larguraLogoHero(), nomePasso, 0, 0) : 0;
  float hCaption = nomeAbaixo ? hNome + 16.0f : 0;
  char travaTxt[96] = "";
  int travaPerfis[TRAVA_MEMBROS], nTravaPerfis = 0;
  int temTravaChip = ehSerie() && ci && ci->imdb[0] &&
                     travaui_chip_texto(ci->imdb, travaTxt, sizeof travaTxt,
                                        travaPerfis, &nTravaPerfis);
  // UMA LINHA DE META SO (dono, 12/10/2026): a de baixo (selo de
  // classificacao/status, pais, direcao) saiu e a duracao do filme subiu para
  // a linha dos generos. O bloco inteiro desce o que ela ocupava.
  float yMeta1 = topoPessoal() ? 540.0f : 548.0f;
  float ySin = ((topoVersao() || temTravaChip) ? 784.0f : 726.0f) + 4.0f;
  AmigosTitulo amg;
  int temAmg = heroServidor() ? amigosDoTitulo(&amg) : 0;
  if (heroServidor()) {
    yMeta1 = ANC(NV_DETW2_BASE) - NV_DETW2_M1_H;
    ySin = yMeta1 - NV_DETW2_GAP_SIN - hSin;
  }
  if (!temAmg) focoAmigos = 0;

  float hAcoesExtra = detalheRetrato() ? NV_DETW2_CIRC + NV_DETW2_BTN_GAP : 0;
  // Faixa "Vai tocar": embaixo dos botoes (e da ilha de amigos), reservada na
  // pilha de baixo para cima como a ilha. Alvo = o mesmo episodio do botao
  // primario, para a faixa e o botao nunca falarem de episodios diferentes.
  float hVai;
  { const CatItem *ciVt = cat_item(idx);
    int vt_t = 0, vt_e = 0;
    if (ehSerie() && !episodioAlvo(&vt_t, &vt_e, NULL)) vt_t = vt_e = 0;
    if (vaiTocarIdx != idx || vaiTocarT != vt_t || vaiTocarE != vt_e ||
        (Uint32)(agoraH - vaiTocarEm) > 250u) {
      if (ciVt && ciVt->imdb[0]) vt_montar(&vaiTocar, ciVt->imdb, vt_t, vt_e);
      else memset(&vaiTocar, 0, sizeof vaiTocar);
      vaiTocarIdx = idx; vaiTocarT = vt_t; vaiTocarE = vt_e; vaiTocarEm = agoraH;
    }
    { float alvo = ((topoFonteDisponivel() && topoVersao()) || temTravaChip) ? 56.0f + DET_VAI_GAP : 0.0f;
      float dt = hVaiTick ? (float)(Uint32)(agoraH - hVaiTick) : 0.0f;
      hVaiTick = agoraH;
      if (dt > 100.0f) dt = 100.0f;
      if (anim_politica_reduzida) hVaiVis = alvo;
      else {
        hVaiVis += (alvo - hVaiVis) * (1.0f - expf(-dt / 90.0f));
        if (fabsf(alvo - hVaiVis) < 0.5f) hVaiVis = alvo;
      }
      hVai = hVaiVis; } }
  char srvQuality[240] = "";
  float srvQualityW = 0;
  if (heroServidor() && vaiTocar.tem) {
    VaiTocar compact = vaiTocar;
    compact.idiomas[0] = compact.tamanho[0] = 0;
    vt_chip_texto(&compact, srvQuality, sizeof srvQuality);
    srvQualityW = txt_linha(TXT_ILHA_SUB, srvQuality, 225, 227, 232, 255).w +
      txt_linha(TXT_ILHA_SUB, i18n("Vai tocar"), 158, 158, 158, 255).w + 62;
  }
  float srvH = servidoresDisponiveis ? 68.0f : 0.0f;
  float yAcoes = heroServidor() ? ySin - NV_DETW2_GAP_ACOES - NV_DETW2_BTN_H -
    56 - 24 - (temTravaChip ? 46.0f : 0.0f) : 600.0f;
  // BLOCO DE LINHAS DE ESTADO, empilhado de baixo para cima logo acima dos
  // botoes. Sao duas, e a ordem tem razao: a retomada explica o BOTAO e fica
  // colada nele; a agenda ("Próximo episódio T2E5 · em 3 dias") explica o
  // TITULO e fica acima dela.
  //
  // A agenda so ocupa altura quando existe frase. Serie sem registro ainda, ou
  // registro sem data e sem situacao conhecida, nao empurra nada — a linha
  // some, e o hero fica exatamente como era.
  char agLinha[200] = "";
  { const CatItem *ciAg = cat_item(idx);
    if (detalheRetrato() && ehSerie() && ciAg && ciAg->imdb[0])
      agenda_frase(ciAg->imdb, agLinha, sizeof agLinha);
    else if (detalheRetrato() && ciAg && !strcmp(ciAg->tipo, "movie") && temLembrar())
      snprintf(agLinha, sizeof agLinha, "%s", rotuloLembrar()); }
  char pessoal[256];
  topoEstadoTexto(pessoal,sizeof pessoal,durMin,topoPessoal());
  if (!topoPessoal() || heroServidor()) pessoal[0] = 0;
  if (pessoal[0]) temRetom = 1.0f;
  // NO SEU SERVIDOR (servidores locais F1): o titulo existe num servidor
  // pessoal deste perfil. A consulta e o indice em memoria, sem rede.
  char srvLinha[220] = "";
  { const CatItem *ciS = cat_item(idx);
    SrvAchado sa;
    if (ciS && ciS->imdb[0] && servidores_info(ciS->imdb, ciS->tipo, &sa)) {
      const char *q = sa.altura >= 2160 ? "4K" : sa.altura >= 1080 ? "1080p" : sa.altura >= 720 ? "720p" : "";
      const char *h = sa.hdr == SRVIDX_HDR_DV ? "Dolby Vision" : sa.hdr == SRVIDX_HDR_HDR10P ? "HDR10+" :
                      sa.hdr == SRVIDX_HDR_HDR10 ? "HDR10" : sa.hdr == SRVIDX_HDR_HLG ? "HLG" : "";
      snprintf(srvLinha, sizeof srvLinha, "%s \xc2\xb7 %s%s%s%s%s", i18n("No seu servidor"), sa.servidor,
               q[0] ? " \xc2\xb7 " : "", q, h[0] ? " " : "", h);
    } }
  float yEstado = yAcoes - NV_DETW_GAP_RETOM;
  float yRetom = yEstado, yAgenda = yEstado;
  if (temRetom > 0.0f) { yEstado -= NV_DETW_RETOM_H; yRetom = yEstado; }
  if (agLinha[0]) { yEstado -= carro ? 46.0f : NV_DETW_RETOM_H; yAgenda = yEstado; }
  yRetom = heroServidor() ? yAcoes - 46.0f : 494.0f;
  // 2.1 TV (owner, 25/10/2026): the info sits at the BOTTOM like 2.0.8 — logo,
  // Play + Save + More, source, synopsis and metadata — stacked up from
  // NV_DET21_FIM, just above the first section kicker.
  float hFarol = (!heroServidor() && !(carro && !carCheia)) ?
                 faroldetalhe_altura(larguraTextoHero()) : 0.0f;
  float yFarol = 0.0f;
  float yVers = 716.0f;
  if (!detalheRetrato() && !heroServidor()) {
    float y = layout_desktop_ativo() ? NV_TELA_H * .66f : ANC(NV_DET21_FIM);

    float hP = (pessoal[0] ? 30.0f : 0.0f) + (srvLinha[0] ? 30.0f : 0.0f);
    if (hP > 0.0f) { yRetom = y - hP; y = yRetom - 8.0f; }
    yMeta1 = y - NV_DETW2_M1_H;
    ySin = yMeta1 - NV_DET21_GAP - hSin;
    float sourceHeight = layout_desktop_ativo() && ((topoVersao() && topoFonteDisponivel()) || temTravaChip) ? fmaxf(hVai, 56) : hVai;
    if (hFarol > 0.0f) {
      yFarol = ySin - NV_DET21_GAP - hFarol;
      yAcoes = yFarol - NV_DET21_GAP - NV_DET21_BTN_H - sourceHeight;
    } else {
      yAcoes = ySin - NV_DET21_GAP - NV_DET21_BTN_H - sourceHeight;
    }
    yVers = yAcoes + NV_DET21_BTN_H + 12;
  } else if (hFarol > 0.0f && detalheRetrato() && !heroServidor()) {
    yFarol = ySin;
    ySin += hFarol + 16.0f;
  }

#ifdef NV_DESKTOP_UI
  // Approved Mac board: compact hero above a complete four-card episode row.
  if (layout_desktop_ativo() && !heroServidor()) {
    yAcoes = NV_TELA_H * .2633f;
    yVers = yAcoes + 64;
    ySin = yAcoes + 136 + hCaption;
    if (hFarol > 0.0f) { yFarol = ySin; ySin += hFarol + 16.0f; }
    hSin = sin ? txt_bloco_corta(TXT_G20M,sin,243,242,239,-1,0,
                                 larguraTextoHero(),30,0,3) : 90;
    yMeta1 = ySin + fmaxf(90,hSin) + 20;
    yRetom = yMeta1 + 66;
  }
#endif

  // Sobe alguns pixels enquanto entra: continua o movimento da arte em vez de
  // aparecer pronto no lugar. `desloc` e a rolagem do documento.
  float sobe = (saindo ? (1.0f - a) * 26.0f : 0.0f) + desloc;
  float dyP, kP = heroOnda(0, &dyP), dyS, kS = heroOnda(1, &dyS);
  float dyM, kM = heroOnda(2, &dyM), dyV, kV = heroOnda(3, &dyV);
  yMeta1 += sobe + dyM; ySin += sobe + dyS;
  yRetom += sobe; yAgenda += sobe; yAcoes += sobe; yEstado += sobe;

  // --- logo -----------------------------------------------------------------
  // O logo e desenhado com 261 de largura mas a arte de origem costuma vir bem
  // maior; o teto de 960 ja bastaria, mas quando a mesma arte tambem serve ao
  // hero o item e promovido — por isso passa pelo mesmo caminho.
  // tex_obter_larg com a largura que o logo OCUPA, e nao tex_obter (teto
  // generico): com a URL unica de artehero_url_logo_larg o card aberto ja
  // decodificou este mesmo arquivo em ~370 px, e o cache so entrega uma
  // TV requests the final width plus focus/entry growth. Keep the native-size
  // title fallback until that decode is ready; never stretch a cached small logo.
  GLuint texLogo = arqLogo ? tex_obter_logo_larg(arqLogo, larguraLogoHero() * 1.04f) : 0;
  titulo_tempo_logo(&detalheTempo, "detalhe", arqLogo, texLogo, 0);
  if (a > 0.05f) titulo_tempo_info(&detalheTempo, "detalhe", ci, 0);
  float baseLogo = (heroServidor() ? 410.0f + sobe : detalheRetrato() ? (topoPessoal() ? 470.0f : 520.0f) + sobe :
                    yAcoes - NV_DET21_GAP - hCaption);
  float espacoLogo = baseLogo - 110.0f - (!nomeAbaixo ? hNome : 0);
  if (espacoLogo < 0) espacoLogo = 0;
  static char  logoVisto[600];
  static Uint32 logoDesde;
  float aLogo = a;
  if (texLogo) {
    if (!arqLogo || strcmp(logoVisto, arqLogo)) {
      snprintf(logoVisto, sizeof logoVisto, "%s", arqLogo ? arqLogo : "");
      logoDesde = SDL_GetTicks();
    }
    { float f = (float)(SDL_GetTicks() - logoDesde) / 260.0f;
      if (f < 1.0f) aLogo *= f < 0.0f ? 0.0f : f; }
  } else logoVisto[0] = 0;
  GfxRect morphLogo = {0};   // Last visible TV logo for the existing A3/B3 opening.
  float srvTitleH = heroServidor() ? txt_bloco_corta(TXT_TITULO1, tituloDe(idx),
    243, 242, 239, -1, 0, 700, 76, 0, 2) : 0;
  if (heroServidor()) {
    txt_bloco_corta(TXT_TITULO1, tituloDe(idx), 243, 242, 239, NV_DETW2_X,
                    yAcoes - 58 - srvTitleH, 700, 76, a, 2);
  } else if (texLogo) {
    float asp = tex_aspecto(arqLogo);
    if (asp <= 0.0f) asp = 2.5f;
    // ALTURA ASSENTA SUAVE: o espaco do logo depende do que esta empilhado
    // embaixo (sinopse, amigos, retomar, agenda). Quando uma dessas linhas
    // aparecia ou sumia, o logo trocava de tamanho num quadro ("cresce do
    // nada", dono, 05/10). Agora persegue o alvo como a altura da sinopse.
#ifdef NV_DESKTOP_UI
    if (layout_desktop_ativo() && !heroServidor()) baseLogo = yAcoes - 44 - hCaption;
#endif
    static float hLogoVis;
    static Uint32 hLogoTick;
    static char hLogoDe[600];
    float hAlvo = fminf(detalheRetrato() ? (topoPessoal() ? 170.0f : 190.0f) : 228.0f, espacoLogo);
#ifdef NV_DESKTOP_UI
    if (layout_desktop_ativo() && !heroServidor()) hAlvo = 142;
#endif
    { Uint32 agoraL = SDL_GetTicks();
      float dtL = hLogoTick ? (float)(Uint32)(agoraL - hLogoTick) : 0.0f;
      hLogoTick = agoraL;
      if (dtL > 100.0f) dtL = 100.0f;
      if (strcmp(hLogoDe, arqLogo) || hLogoVis <= 0.0f || anim_politica_reduzida) hLogoVis = hAlvo;
      else {
        hLogoVis += (hAlvo - hLogoVis) * (1.0f - expf(-dtL / 90.0f));
        if (fabsf(hAlvo - hLogoVis) < 0.5f) hLogoVis = hAlvo;
      }
      snprintf(hLogoDe, sizeof hLogoDe, "%s", arqLogo); }
    float h = hLogoVis, w = h * asp;
    if (w > larguraLogoHero()) { w = larguraLogoHero(); h = w / asp; }
    GfxRect r = { NV_DETW2_X, baseLogo - h, w, h };
    morphLogo = r;
    gfx_tex_aspect_atual = 0.0f;   // o logo ja vem na proporcao certa
    // LOGO PRETO VIRA BRANCO. O TMDB serve a mesma marca em versao clara e
    // escura e NAO diz qual e qual — nao ha campo para isso, e o ranking do
    // proprio app web ordena so por idioma e nota. Quando cai a escura, ela
    // aparece preta sobre um backdrop escuro e o titulo some da tela: foi o que
    // aconteceu com "The Invite".
    //
    // A decisao e por MEDIDA, nao por regra fixa: tex_luminancia devolve a
    // media dos pixels opacos, calculada uma vez na thread de decode. So a arte
    // realmente escura e tingida; logo claro ou COLORIDO (o dourado, o
    // vermelho) passa intacto pelo GFX_TEXTO, porque chapa-lo de branco seria
    // trocar um defeito por outro.
    //
    // -1 = ainda carregando: trata como clara e nao tinge. Errar para o lado de
    // nao mexer na arte e o certo enquanto nao se sabe.
    { GfxModo m = tex_marca_escura(arqLogo) ? GFX_MARCA : GFX_TEXTO;
      if (r.w > 0 && r.h > 0) {
        // Mock enter: logo fades in 500 ms and settles from 1.04 at its base-left.
        float ms = (float)(Uint32)(SDL_GetTicks() - heroDesde), sL = 1.0f;
        int zoom = !saindo && !anim_politica_reduzida && !gfx_transformado();
        if (zoom) { float k = anim_clamp(ms / 500.0f, 0.0f, 1.0f);
                    aLogo *= k < 0.5f ? 2.0f * k * k : 1.0f - 2.0f * (1.0f - k) * (1.0f - k);
                    sL = 1.0f + 0.04f * exp2f(-10.0f * anim_clamp(ms / 900.0f, 0.0f, 1.0f));
                    gfx_transformar(r.x, r.y + r.h, sL, 0, 0); }
        gfx_rect(r, texLogo, m, 0, 0, 0, 0.0f, 1, 1, 1, aLogo);
        if (zoom) gfx_sem_transformar();
        titulo_tempo_logo(&detalheTempo, "detalhe", arqLogo, texLogo, aLogo > 0.05f);
      } }
  } else if (nome && !nomeAbaixo) {
    txt_bloco(nomeEstilo, nome, 255, 255, 255, NV_DETW2_X,
              detalheRetrato() ? baseLogo - fminf(NV_DETW_LOGO_H, espacoLogo) - hNome : baseLogo - hNome,
              larguraLogoHero(), nomePasso, a, 0);
  }

  // --- botoes ---------------------------------------------------------------
  // Em FLUXO, com 24px entre vizinhos — nao os 63 que vinham do web. MEDIDO no
  // aparelho: pilula 96..417, circulos com centro em 488,5 e 608,5 (passo 120,
  // diametro 96), o que da 23,5 e 24 de vao. Os circulos sao 96 e nao 84, e
  // ficam 1px mais altos que a pilula (511..606 contra 512..606), o que na
  // pratica e o mesmo centro vertical — e assim que ficam alinhados aqui.
  //
  // Dois estados do rotulo, medidos: "Retomar T2E3" quando ha progresso,
  // "Reproduzir" quando nao ha. (O web tem um terceiro, "Proximo T2E4", que sai
  // do proximo episodio nao assistido — o catalogo nativo nao guarda quais
  // episodios ja foram vistos, entao esse estado nao tem de onde vir.)
  // TRES estados, como o web: "Retomar TxEy" (em andamento), "Próximo TxEy"
  // (primeiro nao assistido) e "Reproduzir" (nunca aberto). O terceiro estado
  // era dado como impossivel aqui; e possivel desde que extras_ep_visto existe.
  char rot[48];
  int retomando = 0;
  { int t = 0, e = 0, de = 0;
    if (ehSerie() && episodioAlvo(&t, &e, &de) && t > 0 && e > 0 && de >= 2)
      // i18n NO FORMATO E NA PALAVRA. A frase montada nunca casa com uma chave
      // (ver idioma.h), entao traduzir so no desenho deixava "Retomar T1E1" em
      // portugues com a interface em ingles — o issue #12. O T/E tambem muda:
      // em ingles a abreviacao e S/E.
      { snprintf(rot, sizeof rot, i18n("%s T%d:E%d"),
                 i18n(de == 2 ? "Retomar" : "Próximo"), t, e);
        retomando = de == 2; }
    else { snprintf(rot, sizeof rot, "%s",
                    det_rotulo_primario(ci ? ci->progresso : 0, ajustes_cw_concluido()));
           retomando = !ehSerie(); } }
  if (!detalheRetrato()) {
    if (ehSerie()) {
      int st=0, ep=0;
      episodioAlvo(&st,&ep,NULL);
      snprintf(rot,sizeof rot,i18n("%s T%d:E%d"),i18n(retomando ? "Continuar" : "Assistir"),st,ep);
    } else snprintf(rot,sizeof rot,"%s",i18n(retomando && ci && ci->progresso>0 ? "Continuar" : "Assistir"));
  }
  // REASSISTIDA (rewatch.h): serie concluida com reassistida ativa muda o
  // primario para o episodio da rodada; toda vista, vira "Reassistir do início".
  if (ci && ehSerie() && rewatch_ativa(ci->imdb)) {
    int t=0,e=0;
    if (episodioAlvo(&t,&e,NULL)) { snprintf(rot,sizeof rot,i18n("Reassistindo T%dE%d"),t,e); retomando = 0; }
  } else if (ci && ehSerie()) {
    int total = 0, vistos = 0;
    extras_progresso_serie(&vistos, &total);
    if (total > 0 && vistos >= total) snprintf(rot,sizeof rot,"%s",i18n("Reassistir do início"));
  }
  // Retomando com progresso: trilho no botao e, no lugar de "Retomar", o tempo
  // que falta, como o app da Apple TV ("1 h 51 min"). Serie mantem o TxEy na
  // frente. Sem duracao conhecida o rotulo fica como estava.
  primarioPct = -1;
  if (detalheRetrato() && retomando && ci && ci->progresso > 0 && ci->progresso < 100) {
    int total = durMin;   // serie: a duracao do episodio que a ficha traz ("54 min")
    primarioPct = ci->progresso;
    if (total > 0) {
      int falta = (total * (100 - ci->progresso) + 99) / 100;
      char tf[32];
      desc_duracao_min(falta > 0 ? falta : 1, tf, sizeof tf);
      if (ehSerie()) {
        int t = 0, e = 0, de = 0;
        if (episodioAlvo(&t, &e, &de) && t > 0 && e > 0) {
          char ep[16];
          snprintf(ep, sizeof ep, i18n("T%dE%d"), t, e);
          snprintf(rot, sizeof rot, "%s · %s", ep, tf);
        }
      } else snprintf(rot, sizeof rot, "%s", tf);
    }
  }

#ifdef NV_DESKTOP_UI
  if (layout_desktop_ativo()) {
    int farolFoc = faroldetalhe_focado();
    float x=NV_DETW2_X;
    for (int i=0;i<nBotoes();i++) {
      int action=acaoEm(i);
      const char *label=action==ACAO_PRIMARIO ? rot : action==ACAO_TRAILER ? i18n("Trailer") :
        action==ACAO_LISTA ? i18n(ci && ci->naLista ? "Salvo" : "Salvar") : NULL;
      float w=label ? txt_linha(TXT_G20M,label,243,242,239,255).w + (i ? 56 : 100) : 48;
      GfxRect r={x,yAcoes,w,48};
      desenhaBotao(r,label,action,focoBotao(i,nivel==0 && !focoVersao && !focoTrava && !farolFoc && botao==i),a);
      if (action==ACAO_MAIS) maisAncora=r;
      if (a>.3f) ponteiro_alvo(r.x,r.y,r.w,r.h,ponteiroDetalhe,NULL,-1,i);
      x+=w+18;
    }
  } else
#endif
  if (!detalheRetrato()) {
    float x = NV_DETW2_X, p = anim_clamp(acoesVis, 0, 1);
    float step = NV_DET21_CIRC + NV_DET21_BTN_GAP;
    int extras = 1 + acoesJuntos;
    int heroFocus = nivel == 0 && !focoVersao && !focoTrava && !focoAmigos && focoServidor < 0 && !faroldetalhe_focado();
    for (int i = 0; i < 2; i++) {
      GfxRect r = {x, yAcoes, i ? NV_DET21_CIRC : larguraPrimario(rot), NV_DET21_BTN_H};
      float dy, k = heroOnda(.5f * i, &dy);
      r.y += dy;
      desenhaBotao(r, i ? NULL : rot, i ? ACAO_LISTA : ACAO_PRIMARIO,
                   focoBotao(i, heroFocus && botao == i), a * k);
      if (!i) player_morph_de(morphLogo, r);
      if (a > .3f) ponteiro_alvo(r.x,r.y,r.w,r.h,ponteiroDetalhe,NULL,-1,i);
      if (i && heroFocus && botao == i)
        desenhaDicaBotao(r,i18n(ci && ci->naLista ? "Remover da biblioteca" : "Adicionar à biblioteca"),a);
      x += r.w + NV_DET21_BTN_GAP;
    }
    // Reveal under the moving More pill; its hit target survives the collapse.
    for (int i = 0; i <= extras; i++) {
      int more = i == extras, action = more ? ACAO_MAIS : i ? ACAO_JUNTOS : ACAO_NOTA;
      int button = more && !maisAcoes ? 2 : 2 + i;
      GfxRect r = {x + i * step * p, yAcoes, NV_DET21_CIRC, NV_DET21_CIRC};
      if (more) r.x = x + extras * step * p;
      float f = focoBotao(2+i, heroFocus && botao == button && (more || maisAcoes));
      if (more) {
        float grow = 1 + .04f * f;
        maisAncora = (GfxRect){r.x-r.w*(grow-1)*.5f,r.y-r.h*(grow-1)*.5f,r.w*grow,r.h*grow};
      }
      if (!more || !detmais_cobre())
        desenhaBotao(r,NULL,action,f,a * (more ? 1 : p));
      if (heroFocus && botao == button && (more || maisAcoes) &&
          !detmais_cobre())
        desenhaDicaBotao(r,i18n(more ? "Mais opções" : i ? "Assistir Juntos" : "Avaliar"),a*(more ? 1 : p));
      if (a > .3f && (more || (maisAcoes && p > .85f)))
        ponteiro_alvo(r.x,r.y,r.w,r.h,ponteiroDetalhe,NULL,-1,button);
    }
  } else {
  { int tv = !detalheRetrato();   // 2.1 TV: the 2.0.8 sizes (owner, 25/10/2026)
    float hBtn = tv ? NV_DET21_BTN_H : NV_DETW2_BTN_H, dC = tv ? NV_DET21_CIRC : NV_DETW2_CIRC;
    float gBtn = tv ? NV_DET21_BTN_GAP : NV_DETW2_BTN_GAP;
    float cyBtn = yAcoes + hBtn * 0.5f;
    if (acoesAgrupadas()) {
      int grupo = 1 + (temInicio() ? 1 : 0);
      maisAcoes = nivel == 0 && botao >= grupo;
    }
    int nb = 0, n = nBotoes();
    // Trocar de titulo com o foco no ultimo circular de um FILME e cair numa
    // serie deixaria `botao` = 3 numa linha de 3 botoes: nenhum apareceria
    // focado e o OK nao acharia acao. Fixa aqui, no desenho, que e por onde
    // todo quadro passa.
    if (botao >= n) botao = n - 1;
    float bx = NV_DETW2_X;
    GfxRect rp = heroAcaoRect(&bx, &cyBtn, larguraPrimario(rot), hBtn);
    rp.y += dyP;
    desenhaBotao(rp, rot, 0, focoBotao(nb, nivel == 0 && !focoVersao && !focoTrava && botao == nb), a * kP);
    rp.y -= dyP;
    primarioPct = -1;   // os outros botoes nao tem trilho
    if (a > 0.3f) ponteiro_alvo(rp.x, rp.y, rp.w, rp.h, ponteiroDetalhe, NULL, -1, nb);
    bx += rp.w + gBtn; nb++;
    if (detalheRetrato() && temInicio()) {
      // "Assistir do comeco" entre o primario e os circulares (issue #46).
      const char *rotIni = i18n("Assistir do começo");
      int selIni = nivel == 0 && botao == nb;
      static float inicioExp, inicioRot;
      static Uint32 inicioTick;
      static int inicioIdx = -1;
      Uint32 tick = SDL_GetTicks();
      float dtIni = inicioTick ? (float)(Uint32)(tick - inicioTick) : 0;
      if (dtIni > 80) dtIni = 80;
      if (inicioIdx != idx) { inicioExp = inicioRot = 0; inicioIdx = idx; }
      inicioTick = tick;
      // A LARGURA ABRE PRIMEIRO e o ROTULO entra DEPOIS, inteiro (anim_expande,
      // #205, 1fbf2ac25). Cortado pela largura em crescimento, o texto parecia
      // estar sendo digitado na hora.
      anim_expande(&inicioExp, &inicioRot, selIni ? 1.0f : 0.0f,
                   dtIni * 0.001f, 160.0f, 120.0f);
      float fechado = acoesAgrupadas() ? NV_DETW2_CIRC : larguraSecundario(rotIni);
      float abertoIni = larguraSecundario(rotIni) + 44.0f;
      GfxRect rs = { bx, cyBtn-fechado*.5f,
        acoesAgrupadas() ? fechado+(abertoIni-fechado)*anim_suave(inicioExp) : fechado,
        acoesAgrupadas() ? NV_DETW2_CIRC : NV_DETW2_BTN_H };
      rs.y = cyBtn - rs.h*.5f;
      if (detalheRetrato()) rs = heroAcaoRect(&bx, &cyBtn, rs.w, rs.h);
      if (acoesAgrupadas()) {
        botao_pilula(rs, "", NULL, selIni ? 1.0f : 0.0f, 0, 0, a);
        float tinta = selIni ? ajustes_acento_tinta(NULL,NULL,NULL) : 235.0f/255.0f;
        gfx_icone((GfxRect){rs.x+22,rs.y+(rs.h-28)*.5f,28,28},
                  "aj_rotate-ccw-clock", tinta,tinta,tinta,a);
        // Rotulo INTEIRO, sem corte: inicioRot so existe com a largura no fim.
        if (inicioRot > 0.003f) {
          int cor = (int)(tinta*255);
          TxtLinha label = txt_linha(TXT_DET_BOTAO,rotIni,cor,cor,cor,255);
          txt_desenhar_alpha(label,rs.x+64,rs.y+(rs.h-label.h)*.5f,a*inicioRot);
        }
      } else desenhaSecundario(rs, rotIni, selIni, a);
      if (a > 0.3f) ponteiro_alvo(rs.x, rs.y, rs.w, rs.h, ponteiroDetalhe, NULL, -1, nb);
      bx += rs.w + NV_DETW2_BTN_GAP; nb++;
    }
    if (detalheRetrato() && temLembrar() && !acoesAgrupadas()) {
      const CatItem *ciL = cat_item(idx);
      GfxRect rs = { bx, cyBtn - NV_DETW2_CIRC * 0.5f,
                     NV_DETW2_CIRC, NV_DETW2_CIRC };
      if (detalheRetrato()) rs = heroAcaoRect(&bx, &cyBtn, rs.w, rs.h);
      desenhaLembrete(rs, ciL && agenda_lembrete(ciL->imdb),
                      nivel == 0 && botao == nb, a);
      if (a > 0.3f) ponteiro_alvo(rs.x, rs.y, rs.w, rs.h, ponteiroDetalhe, NULL, -1, nb);
      bx += NV_DETW2_CIRC + NV_DETW2_BTN_GAP; nb++;
    }
    if (acoesAgrupadas()) {
      static float reveal, revealVelocity;
      static Uint32 revealTick;
      static int revealIdx = -1;
      Uint32 now = SDL_GetTicks();
      float elapsed = revealTick ? (float)(Uint32)(now-revealTick) : 0;
      if (elapsed > 80) elapsed = 80;
      if (revealIdx != idx) { reveal = revealVelocity = 0; revealIdx = idx; }
      revealTick = now;
      reveal = ajustes_animacoes_reduzidas() ? (float)maisAcoes :
        anim_mola2(&revealVelocity,reveal,maisAcoes ? 1.0f : 0.0f,elapsed*.001f,16.0f);
      float progress = anim_clamp(reveal,0,1);
      int first = nb;
      GfxRect anchor = {bx,cyBtn-NV_DETW2_CIRC*.5f,NV_DETW2_CIRC,NV_DETW2_CIRC};
      // Draw outgoing circles behind Add, then keep the anchor in front.
      for (int j=nBotoesTodos()-1; j>first; j--) {
        float stagger = anim_clamp((progress-(j-first-1)*.045f)/.78f,0,1);
        if (stagger < .005f) continue;
        GfxRect rc = {bx+(j-first)*(NV_DETW2_CIRC+NV_DETW2_BTN_GAP)*stagger,
          anchor.y,NV_DETW2_CIRC,NV_DETW2_CIRC};
        int action = acaoEm(j), selected = nivel == 0 && botao == j;
        if (action == ACAO_LEMBRAR)
          desenhaLembrete(rc,ci && agenda_lembrete(ci->imdb),selected,a*stagger);
        else desenhaBotao(rc,NULL,action,selected,a*stagger);
        if (selected && action == ACAO_TRAVAR && stagger > .85f)
          desenhaDicaBotao(rc, i18n(ci && travaui_tem_trava(ci->imdb) ? "Gerenciar trava" : "Travar série"), a);
        if (selected && action == ACAO_JUNTOS && stagger > .85f)
          desenhaDicaBotao(rc, i18n("Assistir Juntos"), a);
        if (action == ACAO_MAIS) maisAncora = rc;
        if (maisAcoes && a > .3f && stagger > .85f)
          ponteiro_alvo(rc.x,rc.y,rc.w,rc.h,ponteiroDetalhe,NULL,-1,j);
      }
      desenhaBotao(anchor,NULL,ACAO_LISTA,nivel == 0 && botao == first,a);
      if (a > .3f) ponteiro_alvo(anchor.x,anchor.y,anchor.w,anchor.h,ponteiroDetalhe,NULL,-1,first);
    } else for (; nb < n; nb++) {
      GfxRect rc = { bx, cyBtn - dC * 0.5f, dC, dC };
      if (detalheRetrato()) rc = heroAcaoRect(&bx, &cyBtn, rc.w, rc.h);
      { float dyC, kC = heroOnda(0.5f * nb, &dyC);   // right behind Play
        GfxRect rw = { rc.x, rc.y + dyC, rc.w, rc.h };
        desenhaBotao(rw, NULL, acaoEm(nb), focoBotao(nb, nivel == 0 && !focoVersao && !focoTrava && botao == nb), a * kC); }
      if (nivel == 0 && botao == nb && acaoEm(nb) == ACAO_TRAVAR) {
        const CatItem *cT = cat_item(idx);
        desenhaDicaBotao(rc, i18n(cT && travaui_tem_trava(cT->imdb) ? "Gerenciar trava" : "Travar série"), a);
      }
      if (nivel == 0 && botao == nb && acaoEm(nb) == ACAO_JUNTOS)
        desenhaDicaBotao(rc, i18n("Assistir Juntos"), a);
      if (acaoEm(nb) == ACAO_MAIS) maisAncora = rc;
      if (a > 0.3f) ponteiro_alvo(rc.x, rc.y, rc.w, rc.h, ponteiroDetalhe, NULL, -1, nb);
      bx += dC + gBtn;
    }
  }

  // --- ILHA DE AMIGOS, logo abaixo dos botoes ----------------------------------
  }
  if (temAmg) {
    static const float ANEL[3] = { 0.075f, 0.08f, 0.095f };
    float y0 = yAcoes + NV_DETW2_BTN_H + hAcoesExtra + srvH + hCaption + NV_DETW_AMIGOS_GAP;
    float d = 52.0f, pad = (NV_DETW_AMIGOS_H - d) * 0.5f;
    int foc = nivel == 0 && focoAmigos;
    char l1[200], l2[220];
    TxtLinha t1, t2;
    float pw, larg, tintaF = ajustes_acento_tinta(NULL, NULL, NULL);
    int c1 = foc ? (int)(tintaF * 255.0f) : 255, c2 = foc ? (int)(tintaF * 255.0f * 0.85f) : 179;
    int nr = amg.n < 3 ? amg.n : 3, ut, ue;
    // Informacao UTIL e nao so "viu" (dono, 06/10/2026): quem recomendou, o
    // que acharam, ate onde foram — e embaixo o que nao coube na manchete.
    ultimoEpisodio(&ut, &ue);
    amigostitulo_resumo(&amg, ut, ue, (long long)time(NULL), l1, sizeof l1, l2, sizeof l2);
    t1 = txt_linha_corta(TXT_DET_META2, l1, c1, c1, c1, 255, larguraTextoHero() - 200.0f);
    t2 = txt_linha_corta(TXT_HERO_META, l2, c2, c2, c2, 255, larguraTextoHero() - 200.0f);
    pw = d + d * 0.71f * (float)(nr - 1);
    larg = pad + pw + 18.0f + (t1.w > t2.w ? t1.w : t2.w) + 30.0f;
    { GfxRect ilha = { heroServidor() ? ANC(1000) : NV_DETW2_X, heroServidor() ? ySin : y0, larg, NV_DETW_AMIGOS_H };
      y0 = ilha.y;
      if (foc) plrui_pilula_foco(ilha, a);
      else if (heroServidor()) plrui_material_plano(ilha, NV_DETW_AMIGOS_H * 0.5f, a);
      else plrui_material(ilha, NV_DETW_AMIGOS_H * 0.5f, 0, a);
      svd_amigos_pilha(ilha.x + pad, y0 + pad, d, &amg, nr, 1, ANEL, a);
      { float tx = ilha.x + pad + pw + 18.0f;
        float bloco = t1.h + 2.0f + t2.h, ty = y0 + (NV_DETW_AMIGOS_H - bloco) * 0.5f;
        txt_desenhar_alpha(t1, tx, ty, a);
        txt_desenhar_alpha(t2, tx, ty + t1.h + 2.0f, a * (foc ? 0.9f : 0.8f)); }
      if (a > 0.3f) ponteiro_alvo(ilha.x, ilha.y, ilha.w, ilha.h, ponteiroDetalhe, NULL, -1, DET_PTR_AMIGOS); } }

  // Same target and source description as Play; no extra resolver or decoder.
  versaoRect = (GfxRect){0};
  travaRect = (GfxRect){0};
  if (heroServidor() && vaiTocar.tem) {
    GfxRect quality = {NV_DETW2_X, yAcoes + NV_DETW2_BTN_H + 12, srvQualityW, 56};
    plrui_material_plano(quality, 28, a);
    TxtLinha label = txt_linha(TXT_ILHA_SUB, i18n("Vai tocar"), 158, 158, 158, 255);
    TxtLinha value = txt_linha(TXT_ILHA_SUB, srvQuality, 225, 227, 232, 255);
    txt_desenhar_alpha(label, quality.x + 20, quality.y + (56 - label.h) * .5f, a);
    txt_desenhar_alpha(value, quality.x + 42 + label.w, quality.y + (56 - value.h) * .5f, a);
  } else if (topoVersao() && topoFonteDisponivel() && hVai > 1.0f) {
    char texto[240];
    VaiTocar compact = vaiTocar;
    compact.idiomas[0] = 0;
    if (compact.estado != FA_OK) compact.tamanho[0] = 0;
    vt_chip_texto(&compact, texto, sizeof texto);
    if (!texto[0]) snprintf(texto,sizeof texto,"%s",i18n("Fontes"));
    float yV = yVers + sobe + dyV, aV = a * kV;
    int ink = (int)(160 + 38 * versaoFoco);
    TxtLinha quality = txt_linha_corta(TXT_ILHA_APOIO,texto,ink,ink,ink,255,larguraTextoHero()-40);
    versaoRect = (GfxRect){NV_DETW2_X,yV+12,quality.w+40,32};
#ifdef NV_DESKTOP_UI
    if (layout_desktop_ativo()) {
      versaoRect.y=yV; versaoRect.w+=24;
      gfx_cor(versaoRect,.15f,1,1,1,(.09f+.08f*versaoFoco)*aV);
      txt_desenhar_alpha(quality,versaoRect.x+12,versaoRect.y+(versaoRect.h-quality.h)*.5f,aV);
      gfx_icone((GfxRect){versaoRect.x+versaoRect.w-26,versaoRect.y+8,16,16},"aj_chevron-down",.85f,.85f,.85f,aV);
    } else {
#endif
    gfx_cor(versaoRect,.25f,1,1,1,.12f*versaoFoco*aV);
    int estado = vaiTocar.tem && vaiTocar.estado != FA_NADA ? vaiTocar.estado : FA_RUIM;
    vtui_estado_ponto(estado,versaoRect.x+8,versaoRect.y+11,aV);
    txt_desenhar_alpha(quality,versaoRect.x+28,versaoRect.y+(versaoRect.h-quality.h)*.5f,aV);
#ifdef NV_DESKTOP_UI
    }
#endif
    if (aV>.3f) ponteiro_alvo(versaoRect.x,versaoRect.y,versaoRect.w,versaoRect.h,ponteiroDetalhe,NULL,-4,0);
  }
  if (temTravaChip) {
    float aV = heroServidor() ? a : (a * kV);
    float d = 22.0f, iconW = 16.0f, padX = 12.0f, ch = 36.0f;
    int nVis = nTravaPerfis > 4 ? 4 : nTravaPerfis;
    float rostosW = nVis > 0 ? d + d * 0.72f * (float)(nVis - 1) : 0.0f;
    float fixoW = padX + iconW + 8.0f + (rostosW > 0.0f ? rostosW + 8.0f : 0.0f) + padX;
    float chipX = NV_DETW2_X;
    float chipY = heroServidor()
        ? (yAcoes + NV_DETW2_BTN_H + hAcoesExtra + 12.0f + 56.0f + 10.0f)
        : (yVers + sobe + dyV + 10.0f);
    if (!heroServidor() && versaoRect.w > 0.0f) {
      float inlineX = versaoRect.x + versaoRect.w + 14.0f;
      if (NV_DETW2_X + larguraTextoHero() - inlineX >= fixoW + 180.0f) {
        chipX = inlineX;
      } else {
        chipX = NV_DETW2_X;
        chipY = versaoRect.y + versaoRect.h + 8.0f;
      }
    }
    float maxChipW = NV_DETW2_X + larguraTextoHero() - chipX;
    if (maxChipW > fixoW + 40.0f) {
      int ink = focoTrava ? ajustes_tinta_foco() : 236;
      TxtLinha lt = txt_linha_corta(TXT_ILHA_APOIO, travaTxt, ink, ink, ink, 255, maxChipW - fixoW);
      travaRect = (GfxRect){chipX, chipY, fixoW + lt.w, ch};
      plrui_material_plano(travaRect, ch * 0.5f, aV);
      if (travaFoco > 0.01f) plrui_pilula_foco(travaRect, travaFoco * aV);
      gfx_icone((GfxRect){chipX + padX, chipY + (ch - iconW) * 0.5f, iconW, iconW},
                "aj_lock", ink / 255.0f, ink / 255.0f, ink / 255.0f, aV);
      if (nVis > 0)
        travaui_rostos(chipX + padX + iconW + 8.0f, chipY + (ch - d) * 0.5f, d,
                       travaPerfis, nVis, aV);
      txt_desenhar_alpha(lt, chipX + fixoW - padX, chipY + (ch - lt.h) * 0.5f, aV);
      if (aV > 0.3f)
        ponteiro_alvo(travaRect.x, travaRect.y, travaRect.w, travaRect.h,
                      ponteiroDetalhe, NULL, -6, 0);
    }
  }
  if (pessoal[0]) {
    // A LINHA DA PESSOA do mockup v2: ponto do acento, primeiro pedaco em
    // claro ("Nunca visto", "Parou em T1E3") e o resto cinza. O ponto e o
    // mesmo do chip de versao em cima, 10px na margem esquerda.
    const char *sep = strstr(pessoal, "\xc2\xb7");
    char pedaco[96];
    const char *resto = "";
    if (sep && sep > pessoal) {
      size_t n1 = (size_t)(sep - pessoal);
      while (n1 > 0 && pessoal[n1-1] == ' ') n1--;
      snprintf(pedaco, sizeof pedaco, "%.*s", (int)n1, pessoal);
      while (*sep == ' ' || (unsigned char)*sep == 0xc2 || (unsigned char)*sep == 0xb7) sep++;
      resto = sep;
    } else snprintf(pedaco, sizeof pedaco, "%s", pessoal);
    float ar, ag, ab; ajustes_acento(&ar, &ag, &ab);
    gfx_cor((GfxRect){NV_DETW2_X + 11, yRetom + 15, 10, 10}, .5f, ar, ag, ab, a);
    TxtLinha l1 = txt_linha_corta(TXT_DET_META2, pedaco, 233, 231, 226, 255, larguraTextoHero() - 40);
    txt_desenhar_alpha(l1, NV_DETW2_X + 40, yRetom, a);
    if (resto && resto[0]) {
      TxtLinha l2 = txt_linha_corta(TXT_DET_META2, resto, 225, 227, 232, 255,
                                    larguraTextoHero() - 40 - l1.w - 18);
      TxtLinha dot=txt_linha(TXT_DET_META2," · ",225,227,232,255);
      txt_desenhar_alpha(dot,NV_DETW2_X+40+l1.w,yRetom,a);
      txt_desenhar_alpha(l2, NV_DETW2_X + 40 + l1.w + dot.w, yRetom, a);
    }
    if (srvLinha[0]) {
      TxtLinha ls = txt_linha_corta(TXT_DET_META2, srvLinha, 190, 194, 202, 255, larguraTextoHero());
      txt_desenhar_alpha(ls, NV_DETW2_X, yRetom + 30.0f, a * 0.95f);
    }
  } else if (srvLinha[0]) {
    TxtLinha ls = txt_linha_corta(TXT_DET_META2, srvLinha, 190, 194, 202, 255, larguraTextoHero());
    txt_desenhar_alpha(ls, NV_DETW2_X, yRetom, a * 0.95f);
  }

  // --- linha da AGENDA ------------------------------------------------------
  // Cor de realce e nao branco: e a unica linha do hero que fala de uma data
  // FUTURA, e a 3 m ela precisa se separar da retomada logo abaixo sem virar
  // um segundo titulo. O texto ja vem traduzido e por extenso de agenda.c —
  // nao ha segundo formatador de data neste arquivo.
  if (agLinha[0]) {
    float ar, ag, ab;
    // COM O DESPERTADOR EM FOCO, esta linha deixa de falar do TITULO e passa a
    // falar do BOTAO — nome, estado e o que ele realmente faz. E a legenda que
    // um circular mudo nao tem onde por, e cai justamente no ponto para onde o
    // olho ja foi: 37px acima do botao que acabou de receber o foco.
    //
    // A frase do mecanismo vem junto de proposito. Numa TV nao ha notificacao —
    // nem webOS nem Tizen entregam nada a um app fechado — e "Lembrar-me"
    // sozinho promete um aviso que nao existe. A tela Agenda ja diz isto uma
    // vez; aqui e onde a duvida nasce.
    char leg[220];
    int emFoco = nivel == 0 && temLembrar() && acaoEm(botao) == ACAO_LEMBRAR;
    int ligado = 0;
    { const CatItem *ciL = cat_item(idx);
      ligado = ciL && ciL->imdb[0] && agenda_lembrete(ciL->imdb); }
    if (emFoco) {
      snprintf(leg, sizeof leg, "%s \xc2\xb7 %s", rotuloLembrar(),
               i18n("o aviso aparece quando você abrir o app no dia"));
    } else {
      snprintf(leg, sizeof leg, "%s", agLinha);
    }
    if (carro && !emFoco) {
      TxtLinha label = txt_linha_corta(TXT_CAPTION2, leg, 232, 235, 240, 255,
                                      larguraTextoHero() - 28.0f);
      float w = label.w + 28.0f, h = 34.0f;
      // O TEXTO do selo na margem do texto, como logo e sinopse (dono,
      // 12/10/2026); o fundo sai 14px para a esquerda, como o foco do botao.
      GfxRect pill = {NV_DETW2_X - 14.0f, yAgenda, w, h};
      ajustes_acento(&ar, &ag, &ab);
      gfx_cor(pill, .5f, ar, ag, ab, .16f*a);
      gfx_cor((GfxRect){pill.x+1, pill.y+1, pill.w-2, pill.h-2}, .5f,
              .075f, .08f, .095f, .76f*a);
      txt_desenhar_alpha(label, pill.x + 14.0f,
                        pill.y + (h-label.h)*.5f, a);
    } else {
    // SEMPRE BRANCA (dono, 21/09/2026: "mantenha o texto sempre em branco").
    // Era a cor de realce — rosa sobre cascalho laranja nao se le.
    ar = ag = ab = 1.0f;
    (void)ligado;
    { TxtLinha l = txt_linha_corta(TXT_CAPTION, leg, (int)(ar * 255.0f + 0.5f),
                                   (int)(ag * 255.0f + 0.5f),
                                   (int)(ab * 255.0f + 0.5f), 255,
                                   larguraTextoHero());
      txt_desenhar_alpha(l, NV_DETW2_X, yAgenda + (NV_DETW_RETOM_H - l.h) * 0.5f, a); }
    }
  }

  // Availability chips use the same source picker as the Sources action.
  if (servidoresDisponiveis) {
    const char *names[] = {"Plex","Jellyfin","Emby"};
    const char *logos[] = {"deploy/app/art/marcas/plex.png","deploy/app/art/marcas/jellyfin.png","deploy/app/art/marcas/emby.png"};
    float x = NV_DETW2_X, y = yAcoes + NV_DETW2_BTN_H + hAcoesExtra + 12;
    if (heroServidor() && vaiTocar.tem) {
      x += srvQualityW + 12;
    }
    for (int p = 0; p < 3; p++) if (servidoresDisponiveis & (1 << p)) {
      GfxRect chip = {x,y,180,56}; int sel = nivel == 0 && focoServidor == p;
      plrui_material_plano(chip, chip.h * .5f, a);
      plrui_pilula_foco(chip, serverChipFocus[p] * a);
      int ink = sel ? ajustes_tinta_foco() : 243;
      GLuint mark = tex_obter_larg(logos[p],28);
      if (mark) gfx_rect((GfxRect){x+16,y+14,28,28},mark,GFX_MARCA,0,0,0,0,ink/255.f,ink/255.f,ink/255.f,a);
      else gfx_icone((GfxRect){x+16,y+14,28,28},"aj_server",ink/255.f,ink/255.f,ink/255.f,a);
      TxtLinha name = txt_linha(TXT_ILHA_SUB,names[p],ink,ink,ink,255);
      txt_desenhar_alpha(name,x+56,y+(56-name.h)*.5f,a);
      if (a > .3f) ponteiro_alvo(x,y,180,56,ponteiroServidor,NULL,p,0);
      x += 192;
    }
  }

  // A confirmed foreign image keeps its localized caption after actions.
  // Reserve it even before decode; missing artwork uses the complete name
  // in the artwork slot, without truncating it.
  if (nomeAbaixo)
    txt_bloco(TXT_DET_META2, nome, 255, 255, 255, NV_DETW2_X,
               heroServidor() ? 412 + sobe : detalheRetrato() ? yAcoes + NV_DETW2_BTN_H + hAcoesExtra + srvH + 16.0f :
               baseLogo + 12.0f, larguraLogoHero(), 34, a, 0);

  if (hFarol > 0.0f) {
    faroldetalhe_desenhar(NV_DETW2_X, yFarol + sobe + dyS,
                          larguraTextoHero(), a * kS,
                          a > 0.3f ? ponteiroDetalhe : NULL, -5);
  }

  // --- sinopse --------------------------------------------------------------
  { float f = 1.0f, aS = a * kS;
    TxtEstilo style = heroServidor() ? TXT_CAPTION : TXT_DET_SIN;
    float leading = heroServidor() ? 34 : NV_DETW2_LD_SIN;
#ifdef NV_DESKTOP_UI
    if (layout_desktop_ativo() && !heroServidor()) { style=TXT_G20M; leading=30; }
#endif
    if (sinTrocaDesde) {
      f = (float)(Uint32)(agoraH - sinTrocaDesde) / DET_TROCA_MS;
      if (f >= 1.0f) { f = 1.0f; sinTrocaDesde = 0; }
      else f = revela_saida(f);
    }
    if (f < 1.0f) {   // o que saiu esvanece por baixo do que entra
      if (sinAnt[0]) txt_bloco_corta(style, sinAnt, 255, 255, 255, NV_DETW2_X, ySin,
                               larguraTextoHero(), leading, aS * (1.0f - f),
                               NV_DETW2_SIN_LINHAS);
      else esqueletoSinopse(NV_DETW2_X, ySin, aS * (1.0f - f));
    }
    if (sin) txt_bloco_corta(style, sin, 243, 242, 239, NV_DETW2_X, ySin,
                       larguraTextoHero(), leading, aS * f * (heroServidor() ? 1 : .84f),
                       NV_DETW2_SIN_LINHAS);
    else if (esqSin) esqueletoSinopse(NV_DETW2_X, ySin, aS * f); }

  // --- meta linha 1: generos • generos  ·  ano  ·  [IMDb] nota ---------------
  //
  // Uma linha so, na ordem do aparelho. O selo do IMDb entra AQUI, no fim dos
  // grupos, e nao encostado na borda direita da tela: ele estava orfao, a mais
  // de 1000px do texto de que faz parte, porque o valor herdado era
  // NV_DETW_DIR.
  //
  // Dois pontos separadores diferentes, e a diferenca de cor e o que agrupa a
  // linha — ver desenhaPonto.
  // 2.1 TV: this is the 2.0.8 line (genres, year, runtime, the rating sources
  // picked in Ajustes > Notas no título), now at the hero bottom.
  const float aHero = a * kM;
  if (detalheRetrato()) gfx_recorte(96, 0, larguraTextoHero(), NV_TELA_H);
  float fMeta = 1.0f;
  { const char *g0 = generoDe(idx);
    int vazia = !ano[0] && !(ci && ci->nota > 0) &&
                !(g0 && strstr(g0, "\xc2\xb7"));
    if (vazia && chegando && gateAberto) metaEsqVisto = 1;
    if (!vazia && metaEsqVisto) { metaEsqVisto = 0; metaChegouEm = agoraH ? agoraH : 1u; }
    if (metaChegouEm) {
      fMeta = (float)(Uint32)(agoraH - metaChegouEm) / DET_TROCA_MS;
      if (fMeta >= 1.0f || anim_politica_reduzida) { fMeta = 1.0f; metaChegouEm = 0; }
      else fMeta = revela_saida(fMeta);
    }
    if (vazia && chegando) {
      float yb = yMeta1 + (NV_DETW2_M1_H - 22.0f) * 0.5f;
      esqueletoTexto(NV_DETW2_X, yb, 230.0f, 22.0f, aHero);
      esqueletoTexto(NV_DETW2_X + 254.0f, yb, 96.0f, 22.0f, aHero);
    } else if (fMeta < 1.0f) {
      float yb = yMeta1 + (NV_DETW2_M1_H - 22.0f) * 0.5f;
      esqueletoTexto(NV_DETW2_X, yb, 230.0f, 22.0f, aHero * (1.0f - fMeta));
      esqueletoTexto(NV_DETW2_X + 254.0f, yb, 96.0f, 22.0f, aHero * (1.0f - fMeta));
    } }
  if (!heroServidor()) {
    float a = aHero * fMeta;   // o texto de meta entra esvanecendo quando chega
    float x = NV_DETW2_X, yc = yMeta1 + NV_DETW2_M1_H * 0.5f;
    const CatItem *badgeItem=cat_item(idx);
#ifdef NV_DESKTOP_UI
    if (!layout_desktop_ativo())
#endif
    if(badgeItem)x+=badges_desenhar(badges_provedor(badgeItem->provNome),x,yc-14,150,28,a);
    int algo = 0;
    // GENEROS sem o primeiro campo. `genero` vem do catalogo como
    // "Programa de TV · Ação · Aventura" e o primeiro trecho e sempre o TIPO
    // (ver catalogo.c:539) — a referencia nao o mostra na linha de meta, so os
    // generos. Cada um vira um trecho proprio com o "•" entre eles.
    const char *g = generoDe(idx);
    if (g) {
      const char *p = strstr(g, "\xc2\xb7");
      while (p) {
        char termo[80]; size_t n;
        p += 2; while (*p == ' ') p++;
        const char *fim = strstr(p, "\xc2\xb7");
        n = fim ? (size_t)(fim - p) : strlen(p);
        while (n && p[n-1] == ' ') n--;
        if (n && n < sizeof termo) {
          memcpy(termo, p, n); termo[n] = 0;
          if (algo) {
            desenhaPonto(x + NV_DETW2_BULLET_SEP, yc, 0.702f, a);   // 179
            x += NV_DETW2_BULLET_SEP * 2 + NV_DETW2_PONTO_D;
          }
          TxtLinha lt = txt_linha(layout_desktop_ativo() ? TXT_G20M : TXT_DET_META_GEN, termo, 179, 179, 179, 255);
          txt_desenhar_alpha(lt, x, yc - lt.h * 0.5f, a);
          x += lt.w; algo = 1;
        }
        p = fim;
      }
    }
#ifdef NV_DESKTOP_UI
    if (layout_desktop_ativo()) { x=NV_DETW2_X; yc+=32; algo=0; }
#endif
    // ANO. Em serie a referencia escreve "2023-" e em filme a data cheia; o
    // catalogo so guarda o ano nos dois casos (descoberta.c corta o travessao
    // da serie de proposito), entao sai o ano. Vazio quando o metadado ainda
    // nao chegou — e ai o grupo inteiro some, sem valor de reserva.
    if (ano[0]) {
      if (algo) { desenhaPonto(x + NV_DETW2_SEP, yc, 0.502f, a);    // 128
                  x += NV_DETW2_SEP * 2 + NV_DETW2_PONTO_D; }
      TxtLinha la = txt_linha(layout_desktop_ativo() ? TXT_G20M : TXT_DET_META_FORTE, ano, 255, 255, 255, 255);
      txt_desenhar_alpha(la, x, yc - la.h * 0.5f, a);
      x += la.w; algo = 1;
    }
    // DURACAO so em FILME: em serie o campo e a contagem de temporadas, que
    // as abas logo abaixo ja mostram.
    if (ehSerie()) {
      int temps = nTemporadasReais();
      if (temps > 0) {
        if (algo) { desenhaPonto(x + NV_DETW2_SEP, yc, 0.502f, a);
                    x += NV_DETW2_SEP * 2 + NV_DETW2_PONTO_D; }
        char col[32];
        snprintf(col,sizeof col,i18n(temps==1 ? "%d temporada" : "%d temporadas"),temps);
        TxtLinha lt = txt_linha(layout_desktop_ativo() ? TXT_G20M : TXT_DET_META_FORTE, col, 255, 255, 255, 255);
        txt_desenhar_alpha(lt, x, yc - lt.h * 0.5f, a);
        x += lt.w; algo = 1;
      }
    }
    if (!ehSerie() && dur[0]) {
      if (algo) { desenhaPonto(x + NV_DETW2_SEP, yc, 0.502f, a);
                  x += NV_DETW2_SEP * 2 + NV_DETW2_PONTO_D; }
      TxtLinha ld = txt_linha(layout_desktop_ativo() ? TXT_G20M : TXT_DET_META_FORTE, dur, 255, 255, 255, 255);
      txt_desenhar_alpha(ld, x, yc - ld.h * 0.5f, a);
      x += ld.w; algo = 1;
      // 2.1 mock: "termina às 22:47" right after the runtime.
      char fim[160];
      topoEstadoTexto(fim, sizeof fim, durMin, 0);
      if (fim[0] && !topoPessoal() && !detalheRetrato()) {
        desenhaPonto(x + NV_DETW2_SEP, yc, 0.502f, a);
        x += NV_DETW2_SEP * 2 + NV_DETW2_PONTO_D;
        TxtLinha lf = txt_linha(TXT_DET_META_GEN, fim, 179, 179, 179, 255);
        txt_desenhar_alpha(lf, x, yc - lf.h * 0.5f, a);
        x += lf.w;
      }
    }
    { const char *cert = classificacaoDe(ci);
      if (cert[0]) {
        if (algo) { desenhaPonto(x + NV_DETW2_SEP, yc, 0.502f, a);
                    x += NV_DETW2_SEP * 2 + NV_DETW2_PONTO_D; }
        x += badge_desenhar(x, yc - BADGE_H * 0.5f, cert, BADGE_NEUTRO, a);
        algo = 1;
      } }
    // NOTAS DA LINHA: as fontes que a pessoa escolheu em Ajustes > Notas no
    // titulo, cada uma com a marca e a escala do proprio site (IMDb 7,8;
    // Rotten Tomatoes 87%; Metacritic num quadrado colorido). De fabrica sao as
    // mesmas de sempre: IMDb, Rotten Tomatoes, Trakt. Quando a linha nao cabe
    // saem primeiro as menos importantes (notasfontes.c) — nunca estoura.
    { NotasPlano plano;
      float pontoW = NV_DETW2_SEP * 2 + NV_DETW2_PONTO_D;
      // TV: the line may run past the synopsis column, as in 2.0.8.
      notasui_planejar(&plano, notasDados()->cru,
                       NV_DETW2_X + (detalheRetrato() ? larguraTextoHero() : 1400.0f) - x,
                       algo ? pontoW : 0.0f, NULL);
      if (plano.n > 0) {
        if (algo) { desenhaPonto(x + NV_DETW2_SEP, yc, 0.502f, a);
                    x += pontoW; }
        x = notasui_desenhar_linha(&plano, x, yc, a);
        algo = 1;
      }
    }
    // Sem nota dada a pessoa nao tem "Sua nota": o item some em vez de
    // mostrar um traco solto.
    { char mine[96], value[24];
      const CatItem *ciNota = cat_item(idx);   // NULL durante a troca do catalogo
      int n = ciNota ? notaMinha() : 0;
      if (n && !servidoresDisponiveis) {  // hide until rated; server titles show the card
        snprintf(value, sizeof value, "%d.%d", n / 2, n % 2 * 5); plrui_decimal(value);
        snprintf(mine, sizeof mine, "%s  %s", i18n("Sua nota"), value);
        float ar, ag, ab;
        ajustes_acento(&ar, &ag, &ab);
        x += 24;
        gfx_icone((GfxRect){x, yc - 10, 20, 20}, "pl_star", ar, ag, ab, a);
        x += 28 + plrui_kicker(mine, x + 28, yc - 9, 208, 195, 181, a);
      }
    }
    // QUANTO DA SERIE VOCE JA VIU, no fim da linha de meta.
    //
    // Fica AQUI e nao no bloco de estado logo acima dos botoes porque aquilo
    // fala do PROXIMO PASSO ("Retomada disponivel 42%", "Proximo episodio
    // T3E9") e isto fala da OBRA, como o ano e as notas ao lado. Sao dois
    // assuntos e o hero ja empilha linhas demais.
    //
    // ZERO PEDIDO A MAIS: os dois contadores vem do topo da mesma resposta de
    // /shows/<id>/progress/watched que a marca de "visto" no card do episodio
    // ja baixa. Ver extras_progresso_serie.
    //
    // NAO APARECE quando o historico ainda nao chegou nem quando a serie nao
    // estreou — 0% ali seria uma afirmacao sobre nada, e o denominador do
    // Trakt ("aired") ja desconta o que ainda vai ao ar. Tambem nao aparece em
    // filme, onde a pergunta e outra e a barra de retomada ja responde.
    if (ehSerie()) {
      int vis = 0, exib = 0;
      if (extras_progresso_serie(&vis, &exib)) {
        char pct[48];
        int p100 = (vis * 200 + exib) / (exib * 2);   // arredonda, sem float
        snprintf(pct, sizeof pct, i18n("%d%% assistido · %d de %d"),
                 p100, vis, exib);
        { TxtLinha lp = txt_linha(TXT_DET_SIN, pct, 179, 179, 179, 255);
          if (x + NV_DETW2_SEP * 2 + NV_DETW2_PONTO_D + lp.w
              <= NV_DETW2_X + larguraTextoHero()) {
            desenhaPonto(x + NV_DETW2_SEP, yc, 0.502f, a);
            x += NV_DETW2_SEP * 2 + NV_DETW2_PONTO_D;
            txt_desenhar_alpha(lp, x, yc - lp.h * 0.5f, a);
            x += lp.w;
          } }
      }
    }
  }

  if (heroServidor()) {
    char heading[180];
    snprintf(heading, sizeof heading, "%s · %s · %s", ano, generoDe(idx), dur);
    plrui_kicker(heading, NV_DETW2_X, yAcoes - 96 - srvTitleH, 163, 167, 175, a);
    float mx = NV_DETW2_X, my = yMeta1;
    { const char *cert = classificacaoDe(ci);
      if (cert[0]) {
        TxtLinha age = txt_linha(TXT_CAPTION2, cert, 179, 182, 188, 255);
        txt_desenhar_alpha(age, mx, my, a); mx += age.w + 24;
      } }
    if (vaiTocar.tem && !strcmp(vaiTocar.res, "4K")) marca_formato(FMT_4K, mx, my, 24, 1, 1, 1, a);
  }
  if (detalheRetrato()) gfx_sem_recorte();
}
#pragma pop_macro("NV_DETW2_X")

// ---------------------------------------------------------------------------
// PAGINA: temporadas, episodios, abas de informacao, elenco
// ---------------------------------------------------------------------------

// Numero REAL da temporada na posicao `c`. Serie que comeca na 2 (o que
// acontece quando o Cinemeta nao tem a 1) mostrava "Temporada 1" apontando para
// a 2, e a lista abaixo nao batia com o rotulo.
static int temporadaEm(int c) {
  const CatItem *ci = cat_item(idx);
  if (ci && ci->nTemporadas > 0)
    return (c >= 0 && c < ci->nTemporadas) ? ci->temporadas[c] : ci->temporadas[0];
  return c + 1;
}
static int temLembreteTemporada(void) {
  const CatItem *ci=cat_item(idx);
  const AgItem *ag=ci ? agenda_registro(ci->imdb) : NULL;
  return ag && ag->temporada>0 && ag->episodio==1 && agenda_pode_lembrar(ci->imdb);
}
static void rotuloTemporada(int c, char *dst, size_t n) {
  if (c>=colTemp(nTemporadasReais())) {
    if (temporadaLembrete(c)) {
      const CatItem *ci=cat_item(idx);
      const AgItem *ag=ci ? agenda_registro(ci->imdb) : NULL;
      snprintf(dst,n,i18n("Temporada %d"),ag ? ag->temporada : temporadaEm(posTemp(c)));
    } else snprintf(dst,n,"%s",i18n("Sem spoilers"));
    return;
  }
  int s = temporadaEm(posTemp(c));
  if (s == 0) snprintf(dst, n, "Especiais");
  else snprintf(dst, n, i18n("Temporada %d"), s);
}
// Episodios da temporada na posicao `c` (a contagem do segmentado).
static int epsDaTemporada(int c) {
  int alvo = temporadaEm(posTemp(c)), n = cat_n_episodios(idx), i, q = 0;
  for (i = 0; i < n; i++) {
    const CatEp *e = cat_episodio(idx, i);
    if (e && e->temporada == alvo) q++;
  }
  return q;
}
// Item do SEGMENTADO (.sg do mockup): 19/600 com 20 de cada lado e a
// contagem de episodios em 16 depois de 9 px.
static float larguraTemporada(int c) {
#ifdef NV_DESKTOP_UI
  if (layout_desktop_ativo() && ehShuffle(c)) return 48;
#endif
  if (ehShuffle(c)) return NV_DETP_TEMP_H;
  if (!epModerno()) {
    char rot[32]; rotuloTemporada(c, rot, sizeof rot);
#ifdef NV_DESKTOP_UI
    if (layout_desktop_ativo()) return txt_linha(TXT_G20M,rot,255,255,255,255).w+NV_DETP_TEMP_PADX*2;
#endif
    return txt_linha(TXT_CALLOUT, rot, 255, 255, 255, 255).w + NV_DETP_TEMP_PADX * 2;
  }
  if (c < colTemp(nTemporadasReais())) {
    char rot[32]; rotuloTemporada(c, rot, sizeof rot);
    return txt_largura(TXT_G22M, rot) + 76.0f;
  }
  return 200;
}
// As abas da serie no SEGMENTADO do Glass UI (DESIGN.md §5: substitui abas
// com separador), o mesmo das temporadas: 19/600, 20 de cada lado.
static float larguraAbaInfo(int i) {
  TxtLinha l = txt_linha(TXT_PLR_CORPO, ABA_ROTULO[abaIdDe(i)], 255, 255, 255, 255);
  return l.w;
}

// ESTE EPISODIO AINDA NAO FOI AO AR?
//
// O `videos` do Cinemeta lista a temporada INTEIRA, incluindo o que ainda vai
// estrear — e ate agora a lista desenhava esses episodios exatamente como um
// que voce so nao viu. O card convidava a abrir o que nao existe: OK levava a
// uma busca de fontes que nunca acha nada, e o unico sinal na tela era a
// AUSENCIA do selo de nota do Trakt, que e o mesmo estado de uma serie obscura
// que ninguem avaliou. Dois estados diferentes desenhados igual, que e o
// defeito que este arquivo ja corrigiu tres vezes noutros lugares.
//
// A FONTE E `next_episode_to_air` DO TMDB, e ela nao custa pedido nenhum: vem
// no mesmo corpo /tv/<id> que a pagina ja baixa para redes, temporadas e "mais
// como este" (ver a nota de agenda em extras.h). O que ela diz e a POSICAO do
// proximo episodio a estrear; dai para a frente, na ordem (temporada,
// episodio), nada foi ao ar.
//
// POR QUE NAO PELA DATA DO PROPRIO EPISODIO, que seria o caminho obvio:
// CatEp.data ja chega FORMATADA por extenso ("24 de setembro de 2026") porque
// e assim que a referencia a mostra, e o ISO e descartado no parse. Voltar dela
// para uma data exigiria reconhecer nome de mes — em portugues E em ingles,
// porque a formatacao passa por i18n. Comparar posicao de episodio e exato e
// nao depende de idioma.
//
// SEM AGENDA NAO SE AFIRMA NADA. Serie encerrada, TMDB sem o campo ou resposta
// que ainda nao chegou devolvem 0, e ai todo episodio volta a ser um episodio
// comum. Dizer "nao exibido" sem fonte seria inventar metadado, que e o que o
// PRODUCT.md proibe e o que ja tirou daqui a classificacao "14" cravada.
static int epNaoExibido(const CatEp *ep) {
  int t = extras_agenda_temporada(), e = extras_agenda_episodio();
  if (!ep || t <= 0 || e <= 0) return 0;
  if (ep->temporada != t) return ep->temporada > t;
  return ep->episodio >= e;
}

// O QUE A FILEIRA DE TEMPORADAS NAO DIZIA.
//
// As pilulas eram "Temporada 1 | Temporada 2 | Temporada 3" e mais nada. Quem
// chega numa serie de cinco temporadas nao tem como saber, sem descer e contar
// cards, quantos episodios cada uma tem, quanto ja viu de cada uma, nem que a
// atual ainda esta no ar. As tres respostas ja estao NA MEMORIA — o catalogo de
// episodios, o mapa do vistoep e a agenda do TMDB —, e nenhuma custa pedido.
//
// POR QUE UMA LINHA E NAO UM SEGUNDO ANDAR DENTRO DA PILULA: a pilula e 269x83
// MEDIDA na referencia, com uma linha de 32; enfiar um segundo texto la dentro
// obrigaria a crescer a peca (e a fileira inteira com ela) para dizer de cinco
// temporadas o que so interessa da escolhida. E o resumo mudaria de largura a
// cada temporada, fazendo as pilulas vizinhas dancarem quando o foco andasse.
//
// POR QUE ACIMA DAS PILULAS E NAO ENTRE ELAS E OS CARDS: entre as duas fileiras
// sobram 43 px (1243 -> 1286) e o anel de foco do card come 4 deles; uma linha
// de 23 px ali fica a 5 px do anel, espremida entre dois blocos grandes. Acima
// sobram ~130 px — e a vaga do cabecalho "Temporadas" que foi removido por
// repetir o rotulo das pilulas. Este texto nao repete nada.
//
// E ELE ACOMPANHA O FOCO, nao o OK: `temporada` e reescrita a partir da coluna
// focada a cada quadro (detail_atualizar), entao varrer a fileira com o D-pad
// vai contando cada temporada enquanto passa. Era exatamente a informacao que
// faltava na hora de escolher.
static void contarTemporada(int *total, int *vistos, int *futuros, int *sabe) {
  const CatItem *ci = cat_item(idx);
  int alvo = temporadaEm(temporada), n = cat_n_episodios(idx), i;
  *total = *vistos = *futuros = 0;
  // TRI-ESTADO, e e o ponto todo: vistoep separa "nao viu" de "nao sabemos"
  // (ver vistoep.h). Sem mapa desta serie a linha NAO escreve "0 assistidos" —
  // ela omite a clausula, porque zero seria uma afirmacao sobre o que ninguem
  // nos contou. O mesmo motivo pelo qual o card nao desenha um selo de "nao
  // assistido" enquanto o Trakt nao responde.
  *sabe = ci && ci->imdb[0] && vistoep_conhecido(ci->imdb);
  for (i = 0; i < n; i++) {
    const CatEp *e = cat_episodio(idx, i);
    if (!e || e->temporada != alvo) continue;
    (*total)++;
    // Nao exibido GANHA de visto: um episodio que ainda vai ao ar nao pode
    // entrar na conta do que voce assistiu, mesmo que o mapa diga que sim (o
    // Trakt aceita marcar qualquer coisa). Sem esta ordem o mesmo episodio
    // seria contado duas vezes e a soma das clausulas passaria do total.
    if (epNaoExibido(e)) { (*futuros)++; continue; }
    if (*sabe && vistoep_estado(ci->imdb, e->temporada, e->episodio) == 1)
      (*vistos)++;
  }
}

// Largura do trilho inteiro do segmentado (itens + vaos + folga).
static float larguraSegTemporadas(void) {
  int c, n = secaoN(SEC_TEMPORADAS);
  float w = DET_SEG_PAD * 2.0f;
  for (c = 0; c < n; c++) w += larguraTemporada(c) + (c ? NV_DETP_TEMP_GAP : 0.0f);
  return w;
}

// O resumo da temporada escolhida fica acima das pilulas, como na 1.7.4.
// A coluna fixa preserva a leitura mesmo quando as temporadas rolam.
static void resumoTemporada(float x, float yPilulas, float a) {
  char linha[224];
  int total = 0, vistos = 0, futuros = 0, sabe = 0;
  int alvo = temporadaEm(temporada);
  size_t k = 0;
  contarTemporada(&total, &vistos, &futuros, &sabe);
  if (total <= 0) return;
  // Com historico a linha e uma FRACAO ("2 de 8 assistidos"), a mesma forma
  // da linha de progresso do heroi; sem historico sobra o total — zero vistos
  // seria afirmar o que ninguem nos contou (vistoep e tri-estado).
  if (sabe)
    // A linha do mockup v2: "Temporada 1 · 2 de 10 vistos · faltam 8 · 6h50".
    // A conta dos "faltam" desconta o que ainda vai ao ar, e o tempo e a soma
    // das duracoes dos episodios por ver (minutosDe le o mesmo texto do card).
    { int alvoNum = alvo, minRest = 0, i, nEp = cat_n_episodios(idx);
      const CatItem *ciC = cat_item(idx);
      for (i = 0; ciC && i < nEp; i++) {
        const CatEp *e = cat_episodio(idx, i);
        if (!e || e->temporada != alvoNum || epNaoExibido(e)) continue;
        if (vistoep_estado(ciC->imdb, e->temporada, e->episodio) != 1)
          minRest += minutosDe(e->duracao);
      }
      k += (size_t)snprintf(linha + k, sizeof linha - k,
                            i18n("Temporada %d · %d de %d vistos"), alvoNum, vistos, total);
      if (total - futuros - vistos > 0)
        k += (size_t)snprintf(linha + k, sizeof linha - k,
                              i18n(" · faltam %d"), total - futuros - vistos);
      if (minRest > 0) { char dtxt[24]; desc_duracao_min_curta(minRest, dtxt, sizeof dtxt);
        k += (size_t)snprintf(linha + k, sizeof linha - k, " \xc2\xb7 %s", dtxt); } }
  else
    k += (size_t)snprintf(linha + k, sizeof linha - k,
                          i18n(total == 1 ? "%d episódio" : "%d episódios"),
                          total);
  if (futuros > 0)
    snprintf(linha + k, sizeof linha - k,
             i18n(futuros == 1 ? " · %d ainda não exibido"
                               : " · %d ainda não exibidos"), futuros);
  { TxtLinha l = txt_linha(TXT_DET_META2, linha, 190, 192, 200, 255);
#ifdef NV_DESKTOP_UI
    if (layout_desktop_ativo()) txt_desenhar_alpha(l,NV_TELA_W-ANC(48)-l.w,yPilulas-44,a*.7f);
    else
#endif
    if (epModerno()) txt_desenhar_alpha(l,NV_TELA_W-96-l.w,yPilulas-44,a*.55f);
    else txt_desenhar_alpha(l,x,yPilulas-NV_DETP_TEMP_RESUMO_DY-l.h,a); }
}

// O TRILHO do segmentado, desenhado uma vez por fileira antes dos itens:
// branco 6% no vidro, #1D1E23 no solido (plrui_seg).
static void trilhoTemporadas(float y, float a) {
  GfxRect tr = { NV_DETP_X - scrollSec[SEC_TEMPORADAS], y - DET_SEG_PAD,
                 larguraSegTemporadas(), NV_DETP_TEMP_H + DET_SEG_PAD * 2.0f };
  if (ajustes_vidro()) gfx_cor(tr, 0.5f, 1, 1, 1, 0.06f * a);
  else gfx_cor(tr, 0.5f, 0.114f, 0.118f, 0.137f, a);
}

static void cartaoVidro(GfxRect r, float f, float a) {
  float raio = 24.0f / r.h;
  if (!ajustes_vidro()) return;
  if (layout_tv_ativo()) {
    gfx_material_tv(r, raio, GFX_MAT_CONTROLE, a);
  } else {
    gfx_cor(r, raio, 1, 1, 1, 0.07f * a);
    gfx_vidro_aro(r, raio, 1.0f, 1, 1, 1, 0.12f * a);
    gfx_vidro_luz(r, raio, a);
  }
  if (f > 0.005f) {   // B2 focus: ink fill #F3F2EF + the ring
    gfx_cor(r, raio, 0.953f, 0.949f, 0.937f, f * a);
    plrui_linha_foco(r, 24.0f, f * a);
  }
}

static void desenhaShuffle(GfxRect r, float f, float a) {
  float fr, fg, fb, ti = ajustes_acento_tinta(&fr, &fg, &fb);
  float raio = 0.5f, base = 0.133f, ic = 0.70f + (ti - 0.70f) * f;
  GfxRect ig = { r.x + r.w * 0.26f, r.y + r.h * 0.26f, r.w * 0.48f, r.h * 0.48f };
  foco_anel(r, raio, f, a);
  if (ajustes_vidro()) { gfx_vidro_painel(r, raio, 0.4f, a); gfx_vidro_pilula_cheia(r, raio, f, a); }
  else gfx_cor(r, raio, base + (fr - base) * f, base + (fg - base) * f, base + (fb - base) * f, a);
  gfx_icone(ig, "aj_shuffle", ic, ic, ic, a);
  // Sem dica de texto no foco: o dono pediu (16/10/2026) so o icone.
}

// Item do segmentado de temporadas (Glass UI, mockup "detalhe-retomar"). Tres
// estados, nenhum deles contorno: nada (so texto a 55%), ESCOLHIDA (branco
// 14% / #34363E, texto branco) e FOCADA (pilula cheia no acento com a luz,
// tinta de contraste). A contagem de episodios vai ao lado, em 16 a 35%.
static float temporadaBrilho(int sel) {
  return !sel ? 0.0f : epCartao4A() && nivel >= 1 && foco.fileira == SEC_EPISODIOS ? 1.0f : .6f;
}
static float temporadaFocoVisual(int sel, float f) {
  return sel && epCartao4A() && nivel >= 1 && foco.fileira == SEC_EPISODIOS ? 1.0f : f;
}
static void desenhaTemporada(GfxRect r, int c, float f, float a) {
  char rot[32]; rotuloTemporada(c,rot,sizeof rot);
  int real=c<colTemp(nTemporadasReais()) && !ehShuffle(c), sel=real && posTemp(c)==temporada;
  float ar,ag,ab; ajustes_acento(&ar,&ag,&ab);
  float fr, fg, fb, ti = ajustes_acento_tinta(&fr, &fg, &fb);
  f = temporadaFocoVisual(sel, f);
  if (epModerno()) {
    gfx_cor(r, .5f, 1, 1, 1, (sel ? .14f : 0)*a);
    if (ajustes_vidro()) gfx_vidro_pilula_cheia(r, .5f, f, a);
    else gfx_cor(r, .5f, fr, fg, fb, anim_clamp(f, 0, 1)*a);
  } else {
    float luz=temporadaBrilho(sel);
    float br=sel ? fr*luz : .133f, bg=sel ? fg*luz : .133f, bb=sel ? fb*luz : .133f;
    foco_anel(r, .5f, f, a);
    if (ajustes_vidro()) {
      if (sel) gfx_vidro_painel_acento(r,.5f,.5f,a); else gfx_vidro_painel(r,.5f,.4f,a);
      gfx_vidro_pilula_cheia(r,.5f,f,a);
    } else gfx_cor(r,.5f,br+(fr-br)*f,bg+(fg-bg)*f,bb+(fb-bb)*f,a);
  }
  int ink=f>.5f ? (int)(ti*255+.5f) : sel ? 243 : 160;
  if (!real && !temporadaLembrete(c)) {
    if (!epModerno()) {
      TxtLinha l=txt_linha(layout_desktop_ativo() ? TXT_G20M : TXT_CALLOUT,rot,ink,ink,ink,255);
      txt_peso(l,r.x+(r.w-l.w)*.5f,r.y+(r.h-l.h)*.5f,a,.5f);
      return;
    }
    TxtLinha l=txt_linha(TXT_G20M,rot,ink,ink,ink,255);
    txt_desenhar_alpha(l,r.x+8,r.y+16,a);
    GfxRect sw={r.x+r.w-62,r.y+13,56,30};
    int on=ajustes_desfocar_nao_assistidos();
    gfx_cor(sw,.5f,on ? ar : .2f,on ? ag : .2f,on ? ab : .2f,a);
    gfx_cor((GfxRect){sw.x+(on ? 30 : 4),sw.y+4,22,22},.5f,1,1,1,a);
    return;
  }
  if (temporadaLembrete(c)) {
    const CatItem *ci=cat_item(idx);
    const AgItem *ag=ci ? agenda_registro(ci->imdb) : NULL;
    if (!ag) return;
    char label[48]; snprintf(label,sizeof label,"T%d · %.4s",ag->temporada,ag->dataProx);
    gfx_icone((GfxRect){r.x+18,r.y+17,22,22},"aj_bell",ink/255.f,ink/255.f,ink/255.f,a);
    txt_desenhar_alpha(txt_linha(TXT_G22M,label,ink,ink,ink,255),r.x+52,r.y+16,a);
    return;
  }
  if (!epModerno()) {
    if (!epApple()) {
      const TgDados *d=tgraf_dados(idx);
      int pc=real ? tgraf_coluna(d,temporadaEm(posTemp(c))) : -1;
      if (pc>=0 && d->sabe && d->t[pc].exibidos>0) {
        GfxRect bar={r.x+22,r.y+r.h-8,r.w-44,3};
        gfx_cor(bar,.5f,1,1,1,.12f*a);
        bar.w*=d->t[pc].vistos/(float)d->t[pc].exibidos;
        gfx_cor(bar,.5f,fr,fg,fb,a);
      }
    }
    int color=ajustes_vidro() ? (f>.5f ? (int)(ti*255+.5f) : sel ? 245 : 179)
                             : (sel || f>.5f) ? (int)(ti*255+.5f) : 179;
    TxtLinha l=txt_linha(layout_desktop_ativo() ? TXT_G20M : TXT_CALLOUT,rot,color,color,color,255);
    txt_peso(l,r.x+(r.w-l.w)*.5f,r.y+(r.h-l.h)*.5f,a,.5f);
    return;
  }
  GfxRect ring={r.x+18,r.y+16,24,24}; gfx_anel(ring,.5f,3,1,1,1,.18f*a);
  const TgDados *d=tgraf_dados(idx); int pc=real ? tgraf_coluna(d,temporadaEm(posTemp(c))) : -1;
  if (pc>=0 && d->sabe && d->t[pc].exibidos>0 && d->t[pc].vistos>0) {
    // ANEL DE PROGRESSO da aba (mockup v2): o arco cresce com a fracao
    // vistos/exibidos da temporada, no acento.
    float fracao=(float)d->t[pc].vistos/(float)d->t[pc].exibidos;
    if (fracao>1.0f) fracao=1.0f;
    if (fracao>0.0f) gfx_arco(ring,3.0f,0.0f,fracao,ar,ag,ab,a);
  }
  TxtLinha l=txt_linha(TXT_G22M,rot,ink,ink,ink,255);
  txt_desenhar_alpha(l,r.x+52,r.y+(56-l.h)*.5f,a);
}

// CARTAO DE EPISODIO NO GLASS UI (mockup "detalhe-retomar", 03/10): a still
// de 400x225 (raio 20) e o texto ABAIXO dela — kicker "EPISÓDIO n · 56min",
// o nome em 24/600 e, so no focado, a sinopse em duas linhas. O FOCO NAO E
// ANEL: o cartao sobe 10 px, a still cresce 4% a partir da base e ganha a
// sombra caida (0 22 50 .6). Assistido e um DISCO de 34 no canto da still; o
// progresso e o trilho de 4 px na base dela, no acento.
static void veuEpisodio(GfxRect th, float a) {
  float raio = NV_DETP_EP_RAIO / th.h;
  if (raio > 0.5f) raio = 0.5f;
  if (raio > 0.5f * th.w / th.h) raio = 0.5f * th.w / th.h;
  gfx_rect(th, 0, GFX_VEU_CARD, 0, 0, 0, raio, 0, 0, 0, a);
}

// O SELO DE NOTA DO EPISODIO: o LOGO da fonte e o numero em NEGRITO (dono,
// 08/10). Era "• Trakt 8.1": a palavra em 15 px cinza e o numero em Regular —
// o que se lia primeiro era o nome do servico, e a nota, que e a informacao,
// vinha depois e mais fraca. O logo diz a fonte sem leitura (o disco vermelho,
// o letreiro azul) e sobra peso para o numero. `fonte` e EX_TRAKT ou EX_TMDB.
static float desenhaNotaEpisodio(float x, float y, int fonte, int nota, float a) {
  char valor[12];
  float ar, ag, ab;
  TxtLinha lv;
  GfxRect selo;
  const float pad = 9.0f, gap = 8.0f, hm = fonte == EX_TMDB ? 19.0f : 20.0f;
  float wm;
  if (nota <= 0) return 0.0f;
  snprintf(valor, sizeof valor, idioma_ponto_decimal(ajustes_idioma()) ? "%d.%d" : "%d,%d",
           nota / 10, nota % 10);
  lv = txt_linha(TXT_G21B, valor, 242, 245, 250, 255);
  wm = notasui_marca_largura(fonte, hm);
  selo = (GfxRect){ x, y, pad + wm + gap + lv.w + pad + 2.0f, 30.0f };
  ajustes_acento(&ar, &ag, &ab);
  // Fundo quase-preto com uma lavagem mínima do accent: a marca continua
  // discreta sobre a foto e deixa de parecer um bloco cinza genérico.
  if (ajustes_vidro()) gfx_vidro_painel(selo, 0.5f, 0.6f, a);
  else
  gfx_cor(selo, 0.5f, .055f + ar * .06f, .062f + ag * .06f,
          .078f + ab * .07f, .94f * a);
  notasui_marca(fonte, x + pad, y + selo.h * .5f, hm, a);
  txt_desenhar_alpha(lv, x + pad + wm + gap, y + (selo.h - lv.h) * .5f, a);
  return selo.w + 12.0f;
}

static void desenhaAssistidoEpisodio(GfxRect th, float a) {
  // O VISTO DO 2.1 4A (tv.css .visto): disco escuro de 30 px no canto da
  // miniatura com o check branco. Era uma pilula "Assistido" com disco verde,
  // que cobria um terco da arte e trazia uma cor fora do tema.
  GfxRect disco = {th.x + th.w - 30 - 10, th.y + 10, 30, 30};
  gfx_cor(disco, .5f, .039f, .039f, .047f, .72f * a);
  gfx_icone((GfxRect){disco.x + 6, disco.y + 6, 18, 18}, "check", 1, 1, 1, a);
}

// A NOTA DO USUARIO NO EPISODIO (reacao.h): estrela + "4,5", embaixo do selo
// "Assistido", no mesmo canto da miniatura.
static void desenhaMinhaNotaEpisodio(GfxRect th, const char *imdb, int temp, int epi, float a) {
  char id[40], tx[16];
  int n;
  TxtLinha l;
  float w, x, y;
  snprintf(id, sizeof id, "%s:%d:%d", imdb, temp, epi);
  n = reacao_nota(id);
  if (n <= 0) return;
  snprintf(tx, sizeof tx, "%d.%d", n / 2, (n % 2) * 5);
  plrui_decimal(tx);
  l = txt_linha(TXT_G18M, tx, 243, 242, 239, 255);
  w = 14 + 20 + 8 + (float)l.w + 14;
  x = th.x + th.w - w - 18;
  y = th.y + 18 + 46 + 10;
  float ar, ag, ab;
  ajustes_acento(&ar, &ag, &ab);
  gfx_cor((GfxRect){x, y, w, 40}, .5f, .071f, .075f, .086f, .96f * a);
  gfx_icone((GfxRect){x + 14, y + 10, 20, 20}, "pl_star-f", ar, ag, ab, a);
  txt_desenhar_alpha(l, x + 42, y + (40 - (float)l.h) * .5f, a);
}

// Join only known fields; shared by the row and the menu summary.
static void epMeta(char *dst, size_t n, const char *a, const char *b, const char *c) {
  if (!dst || !n) return;
  dst[0] = 0;
  const char *parts[] = {a, b, c};
  for (int i = 0; i < 3; i++) if (parts[i] && parts[i][0]) {
    size_t used = strlen(dst);
    if (used + strlen(parts[i]) + (used ? strlen(" · ") : 0) >= n) break;
    snprintf(dst + used, n - used, "%s%s", used ? " · " : "", parts[i]);
  }
}

static int epCatalogoTempEp(int t, int e) {
  for (int i = 0; i < cat_n_episodios(idx); i++) {
    const CatEp *p = cat_episodio(idx, i);
    if (p && p->temporada == t && p->episodio == e) return i;
  }
  return -1;
}

static void desenhaEpisodioEm(GfxRect r, int c, float f, float a, Uint32 agora, int resumo) {
  int mt = 0, me = 0, abs = epAbsoluto(c);
  if (resumo && episodios_menu_fontes(&mt, &me)) {
    int hit = epCatalogoTempEp(mt, me);
    if (hit >= 0) abs = hit;
  }
  const CatEp *ep = cat_episodio(idx, abs);
  // Catalog refresh can empty the row under an open menu: draw nothing until
  // the episode is back rather than invent one.
  if (!ep) return;
  GfxRect th = { r.x, r.y, r.w, epThumbH() };
  float raioTh = NV_DETP_EP_RAIO / epThumbH();

  // Foco: no web e um box-shadow na MINIATURA, nao no card, e nao ha escala
  // nenhuma (`transform: none`). A cor acompanha o accent escolhido — o anel
  // branco fixo fazia esta fileira destoar justamente quando o resto da tela
  // ja seguia o tema.
  // FOCO COMO O DA HOME (focoprof.h): anel so com "Foco no cartaz" ligado;
  // desligado, a miniatura cresce com a animacao do foco. O brilho e o
  // realce de profundidade seguem os mesmos Ajustes (Episodios).
  GfxRect thLayout = th;
  // EPISODIO EM FOCO COMO NO 2.1 4A (tv.css .cz.foco): a miniatura SOBE, com
  // escala 1.08 e a sombra caida, sem placa atras e sem aro. So no cartao
  // epApple da TV (o moderno e o desktop tem o foco deles logo abaixo).
  int ep4a = epCartao4A();
  if (ep4a && f > .005f) {
    float k = .08f * anim_clamp(f, 0, 1);
    th.x -= th.w * k * .5f; th.y -= th.h * k * .5f; th.w *= 1.0f + k; th.h *= 1.0f + k;
    gfx_vidro_elevacao(th, f, a);
  }
#ifdef NV_DESKTOP_UI
  if (layout_desktop_ativo()) th=detalheFoco(th,raioTh,f,.025f,a);
  else
#endif
  if (!epCartao4A() && epModerno() && !detalheRetrato()) th=detalheFoco(th,raioTh,f,.05f,a);
  else if (!epCartao4A()) { foco_anel(th, raioTh, f, a); th = foco_zoom(th, f); }

  const CatItem *serie = cat_item(idx);
  const char *arte = (ep && ep->thumb[0]) ? ep->thumb
                     : (serie && serie->backdrop[0] ? serie->backdrop : NULL);
  GLuint t2 = arte ? tex_obter_larg(arte, th.w) : 0;
  // STILL QUE NAO EXISTE NEM NO METAHUB NEM NO TMDB (One Piece da 2a
  // temporada em diante, 23/09): o card nao fica cinza, leva o fundo da serie
  // — o numero e o nome do episodio ja estao no texto por cima. O still
  // continua sendo pedido acima, para o recuo do tex_cache tentar de novo.
  if (!t2 && ep && ep->thumb[0] && arte == ep->thumb && tex_falhou(arte) && serie) {
    const char *reserva = serie->backdrop[0] ? serie->backdrop
                        : (serie->poster[0] ? serie->poster : NULL);
    GLuint t3 = reserva ? tex_obter_larg(reserva, th.w) : 0;
    if (t3) { arte = reserva; t2 = t3; }
  }
  float aArte = (c >= 0 && c < DET_REV_EP) ? revela_arte(&revEp[c], t2 != 0, agora) : 1.0f;
  // TRAVA DE SERIE (travaui.h): episodio alem do limite de quem esta a frente.
  // Miniatura SEMPRE borrada (independe do ajuste abaixo), sinopse escondida e
  // um cadeado no meio da miniatura.
  int travaQuem[8], travaN = 0;
  int travado = ep && serie && serie->imdb[0] &&
                travaui_segura(serie->imdb, idx, ep->temporada, ep->episodio, travaQuem, &travaN);
  // DESFOCAR NAO ASSISTIDOS (blurUnwatchedEpisodes, #133). O ajuste existia na
  // tela e na conta e nada o lia — o card saia nitido em toda plataforma.
  // "Nao assistido" e tudo que o mapa NAO afirma como visto: inclusive o "nao
  // sei" (-1) de quem nao tem Trakt ou cujo historico ainda nao chegou. Aqui o
  // erro seguro e o contrario do check: desfocar um episodio que a pessoa ja
  // viu custa nada; mostrar nitido o que ela pediu para esconder e o spoiler.
  if (t2 && (travado || epOculto(ep))) {
    GLuint tb = gfx_desfocado(t2, arte);
    // Copia ainda nao gerada (no maximo duas por quadro): o fundo do card, e
    // nunca a arte nitida por um quadro.
    if (tb) t2 = tb;
    else { t2 = 0; arte = NULL; }
  }
  if (t2) {
    if (aArte < 0.999f) gfx_cor(th, raioTh, 0.133f, 0.133f, 0.133f, a);
    gfx_tex_aspect_atual = tex_aspecto(arte);
    // Sem o fio claro do GFX_CARD na miniatura em foco (uBorda): o episodio
    // sobe por escala e sombra, sem aro (Glass UI 2.0).
    gfx_borda_foco_atual = 0.0f;
    gfx_rect(th, t2, GFX_CARD, f, 0, 0, raioTh, 0, 0, 0, a * aArte);
    gfx_borda_foco_atual = 1.0f;
    gfx_tex_aspect_atual = 0.0f;
  } else if (arte && !tex_falhou(arte))
    gfx_esqueleto(th, raioTh, 0.133f, 0.133f, 0.133f, a);
  else gfx_cor(th, raioTh, 0.133f, 0.133f, 0.133f, a);
#ifdef NV_DESKTOP_UI
  if (!layout_desktop_ativo())
#endif
  // 4A: nada escrito sobre a miniatura, entao sem o veu de leitura
  if (!ep4a && (!epModerno() || detalheRetrato())) veuEpisodio(th,a);
  if (epModerno() && !resumo) gfx_cor(th, raioTh, 0, 0, 0, .30f * (1 - anim_clamp(f, 0, 1)) * a);
  // vidro: aro fino na miniatura em repouso; a que esta em foco sobe sem fio
  if (!layout_tv_ativo() && ajustes_vidro()) gfx_vidro_aro(th, raioTh, 1.5f, 1, 1, 1, 0.14f * (ep4a ? 1.0f - anim_clamp(f, 0, 1) : 1.0f) * a);

  // A mesma fonte que o menu modifica: desconhecido (-1) nao recebe selo.
  // A lavagem e leve para preservar a arte; texto e estado sao desenhados depois.
  if (ep && serie && serie->imdb[0] &&
      vistoep_estado(serie->imdb, ep->temporada, ep->episodio) == 1) {
    if (!epModerno() || detalheRetrato()) gfx_cor(th, raioTh, 0, 0, 0, .12f * a);
    int vezes = rewatch_vezes(serie->imdb, ep->temporada, ep->episodio);
    if (vezes > 1) {
      char selo[16]; snprintf(selo,sizeof selo,"%dx",vezes);
      badge_desenhar(th.x+th.w-badge_largura(selo)-18,th.y+18,selo,BADGE_REALCE,a);
    } else desenhaAssistidoEpisodio(th, a);
  }
  if (travado) {
    // O CADEADO no meio da miniatura borrada: e o mesmo do botao "Travar".
    GfxRect d = { th.x + (th.w - 72.0f) * .5f, th.y + (th.h - 72.0f) * .5f, 72.0f, 72.0f };
    gfx_cor(th, raioTh, 0, 0, 0, .22f * a);
    gfx_cor(d, .5f, .055f, .059f, .071f, .72f * a);
    gfx_icone((GfxRect){ d.x + 21.0f, d.y + 21.0f, 30.0f, 30.0f }, "aj_lock", .95f, .95f, .95f, a);
  }
  // A mesma janela de recarga de resumoTemporada: serie pode vir NULL aqui e
  // desenhaMinhaNotaEpisodio monta a chave com snprintf("%s"). idxImdb ja
  // guarda a identidade do item aberto, entao a nota nem pisca.
  desenhaMinhaNotaEpisodio(th, serie ? serie->imdb : idxImdb,
                           ep->temporada, ep->episodio, a);
  th = thLayout;   // o texto abaixo segue a caixa de repouso

  // NADA DE RESERVA INVENTADA. Aqui as quatro linhas caiam numa tabela de
  // demonstracao (nome, duracao, data e sinopse de "Shrinking"), entao um
  // episodio sem dado nao aparecia vazio: aparecia com o TEXTO DE OUTRA SERIE,
  // indistinguivel de informacao real. Campo ausente agora fica ausente, e o
  // desenho abaixo ja omite cada pedaco que vier vazio.
  const char *epNome = (ep && ep->nome[0] && !travado && !epOculto(ep)) ? ep->nome : NULL;
  char travaEsp[96] = "";
  if (travado) travaui_esperando(travaQuem, travaN, travaEsp, sizeof travaEsp);
  char epDurTxt[32] = "";
  if (ep && ep->duracao[0]) desc_duracao_txt(ep->duracao, epDurTxt, sizeof epDurTxt);
  const char *epDur  = epDurTxt[0] ? epDurTxt : NULL;
  const char *epData = (ep && ep->data[0])    ? ep->data    : NULL;
  const char *epSin = travado ? (travaEsp[0] ? travaEsp : NULL) :
                      epOculto(ep) ? i18n("Segure OK para revelar") :
                      (ep && ep->sinopse[0]) ? ep->sinopse : NULL;
  int epNum = ep ? ep->episodio : c + 1;

  if ((resumo || !epCartao4A()) && epModerno() && !detalheRetrato()) {
    int col=nivel>=1 && foco.fileira==SEC_EPISODIOS ? foco.coluna : foco.colunaLembrada[SEC_EPISODIOS];
    if (!resumo) { if (c!=col) return; }
    if (ep && serie && serie->temporada==ep->temporada && serie->episodio==ep->episodio && serie->progresso>0) {
      float ar,ag,ab; ajustes_acento(&ar,&ag,&ab);
      gfx_cor((GfxRect){r.x,r.y+232,r.w*serie->progresso/100.0f,4},0,ar,ag,ab,a);
    }
    float x=resumo ? r.x + 18.0f : 96, yy=r.y+268;
    float textW=resumo ? fmaxf(48.0f, r.w - 36.0f) : 1100;
    char title[240],meta[240];
    snprintf(title,sizeof title,"%d · %s",epNum,epNome ? epNome : i18n("Episódio"));
    float titleH = txt_bloco_corta(TXT_G30M,title,243,242,239,x,yy,textW,36,a,2);
    float metaY = yy + fmaxf(36, titleH) + 10;
    epMeta(meta,sizeof meta,epDur,epData,NULL);
    // Resumed episode, as the mock: "52 min · faltam 18 min · termina às 20:29".
    if (ep && serie && serie->temporada==ep->temporada && serie->episodio==ep->episodio &&
        serie->progresso>0 && serie->restanteMin>0) {
      char h[16]; struct tm lf; time_t t2=time(NULL)+(time_t)serie->restanteMin*60;
      localtime_r(&t2,&lf); hora_tela(h,sizeof h,&lf);
      size_t k=strlen(meta);
      k+=snprintf(meta+k,sizeof meta-k,"%s",meta[0] ? " · " : "");
      k+=snprintf(meta+k,sizeof meta-k,i18n("faltam %d min"),serie->restanteMin);
      if (k<sizeof meta) { snprintf(meta+k,sizeof meta-k," · "); k=strlen(meta);
                           snprintf(meta+k,sizeof meta-k,i18n("termina \xc3\xa0s %s"),h); }
    }
    float metaH = txt_bloco_corta(TXT_G22M,meta,243,242,239,x,metaY,textW,30,a*.55f,2);
    float sinY = metaY + fmaxf(30, metaH) + 12;
    if (epSin) txt_bloco_corta(TXT_DET_META2,epSin,243,242,239,x,sinY,textW,36,a*.84f,resumo ? 4 : 3);
    if (vaiTocar.tem && (!resumo || (vaiTocar.temporada == ep->temporada && vaiTocar.episodio == ep->episodio))) {
      char source[200]; epMeta(source,sizeof source,vaiTocar.res,vaiTocar.hdr,vaiTocar.audio);
      float sourceY = resumo ? sinY + 4*36 + 12 : r.y+464;
      float cr,cg,cb; ajustes_acento(&cr,&cg,&cb);   // mock: accent dot like the hero chip
      if (source[0]) {
        gfx_cor((GfxRect){x+11,sourceY+8,10,10},.5f,cr,cg,cb,a);
        txt_bloco_corta(TXT_G22M,source,243,242,239,x+40,sourceY,textW-40,30,a*.86f,2);
      }
    }
    return;
  }
#ifdef NV_DESKTOP_UI
  if (layout_desktop_ativo()) {
    float textY=r.y+epThumbH()+18;
    char number[32]; snprintf(number,sizeof number,i18n("EPISÓDIO %d"),epNum);
    txt_desenhar_alpha(txt_linha(TXT_CAPTION2,number,164,169,176,255),r.x,textY,a);
    char fallback[40]; snprintf(fallback,sizeof fallback,i18n("Episódio %d"),epNum);
    txt_desenhar_alpha(txt_linha_corta(TXT_G22M,epNome ? epNome : fallback,243,242,239,255,r.w),r.x,textY+28,a);
    if (epSin) txt_bloco_corta(TXT_G20M,(!travado && epOculto(ep)) ? i18n("Sem spoilers") : epSin,
                               171,177,185,r.x,textY+62,r.w,26,a,2);
    char footer[180],remaining[64]="";
    int current=serie && ep && serie->progresso>0 && serie->temporada==ep->temporada && serie->episodio==ep->episodio;
    if (current && serie->restanteMin>0) snprintf(remaining,sizeof remaining,i18n("faltam %d min"),serie->restanteMin);
    const char *date=epData;
    if (date && !ajustes_data_completa() && strlen(date)>=4) date+=strlen(date)-4;
    epMeta(footer,sizeof footer,current && remaining[0] ? NULL : date,
           current && remaining[0] ? remaining : epDur,epNaoExibido(ep) ? i18n("NÃO EXIBIDO") : NULL);
    txt_desenhar_alpha(txt_linha_corta(TXT_CAPTION2,footer,165,171,180,255,r.w),r.x,textY+126,a);
    if (current) {
      GfxRect track={th.x+16,th.y+th.h-10,th.w-32,4};
      gfx_cor(track,.5f,1,1,1,.25f*a);
      track.w*=serie->progresso/100.f; gfx_cor(track,.5f,1,1,1,.85f*a);
    }
    if (ep && serie && vt_pular_ligado()) {
      int mk=vt_marcas_episodio(serie->imdb,ep->temporada,ep->episodio);
      if (mk) vtui_chips_episodio(mk,th.x+12,th.y+th.h-38,a);
    }
    return;
  }
#endif
  if (epCartao4A()) {
    // O CARTAO DO 2.1 4A (design/2.1/titulo.html): sob a miniatura so "N · Nome"
    // e a linha "47 min" com os selos de pular; o progresso e um trilho no
    // realce dentro da miniatura e o visto e o selo no canto dela (acima). Sem
    // kicker, sinopse nem data: a sinopse do episodio em foco mora no painel.
    float textX = r.x, textW = r.w;
    float textY = r.y + epThumbH() + 18.0f;
    int watched = serie && ep &&
      vistoep_estado(serie->imdb, ep->temporada, ep->episodio) == 1;
    int current = serie && ep && serie->temporada == ep->temporada &&
      serie->episodio == ep->episodio;
    int progress = 0;
    if (!watched && ep) {
      progress = current && serie ? serie->progresso
                                  : extras_ep_progresso(ep->temporada, ep->episodio);
    }
    int tint = 204 + (int)(39.0f * anim_clamp(f, 0, 1));   // 80% em repouso, cheio em foco
    char title[240], line[96] = "";
    if (progress > 0 && progress < 100) {
      float ar, ag, ab, k = .08f * anim_clamp(f, 0, 1);
      GfxRect z = { th.x - th.w * k * .5f, th.y - th.h * k * .5f, th.w * (1.0f + k), th.h * (1.0f + k) };
      GfxRect track = { z.x + 12.0f, z.y + z.h - 10.0f - 5.0f, z.w - 24.0f, 5.0f };
      ajustes_acento(&ar, &ag, &ab);
      // 4A (.cz::after): o trilho fica sobre um veu escuro da base. Sem ele a
      // parte vazia some quando a still e clara.
      gfx_veu_base(z, raioTh, .30f, .55f * a);
      gfx_cor(track, .5f, 1, 1, 1, .22f * a);
      track.w *= progress / 100.0f; gfx_cor(track, .5f, ar, ag, ab, a);
    }
    if (epNome) snprintf(title, sizeof title, "%d · %s", epNum, epNome);
    else snprintf(title, sizeof title, i18n("Episódio %d"), epNum);
    txt_desenhar_alpha(txt_linha_corta(TXT_ILHA_ITEM, title, tint, tint, tint, 255, textW),
                       textX, textY, a);
    if (travado && travaEsp[0]) snprintf(line, sizeof line, "%s", travaEsp);
    else if (epNaoExibido(ep)) {
      const char *date = epData;
      if (date && !ajustes_data_completa() && strlen(date) >= 4) date += strlen(date) - 4;
      if (date) snprintf(line, sizeof line, i18n("sai %s"), date);
      else snprintf(line, sizeof line, "%s", i18n("NÃO EXIBIDO"));
    } else if (current && progress > 0 && progress < 100 && serie && serie->restanteMin > 0)
      snprintf(line, sizeof line, i18n("faltam %d min"), serie->restanteMin);
    else if (epDur) snprintf(line, sizeof line, "%s", epDur);
    { TxtLinha l = txt_linha_corta(TXT_CAPTION, line, 243, 242, 239, 255, textW);
      float ly = textY + 36.0f;
      if (line[0]) txt_desenhar_alpha(l, textX, ly, .40f * a);
      if (!epNaoExibido(ep) && ep && serie && serie->imdb[0] && vt_pular_ligado()) {
        int mk = vt_marcas_episodio(serie->imdb, ep->temporada, ep->episodio);
        if (mk) vtui_chips_episodio(mk, textX + (line[0] ? l.w + 10.0f : 0.0f), ly + 2.0f, a);
      } }
    return;
  }

  float tx = r.x + NV_DETP_EP_PAD;
  float epTextoW = resumo ? fmaxf(48.0f, r.w - 2.0f * NV_DETP_EP_PAD)
                        : NV_DETP_EP_TEXTO_W;

  // Ausencia de check nao afirma que o historico ja chegou. Evita um selo
  // "nao assistido" inventado enquanto o Trakt ainda esta consultando.

  // Selo "EPISÓDIO n": caixa de 43 de altura, raio 12, fundo escuro
  // translucido, texto em caixa alta.
  //
  // Voltou a ser "EPISÓDIO n" e nao "T2E4". A forma curta entrou por uma
  // captura antiga do dono, mas a referencia no aparelho escreve "EPISÓDIO 1"
  // por extenso — e o argumento de que a forma curta "diz de que temporada e"
  // nao se sustenta: o card so aparece dentro da aba da temporada escolhida,
  // que esta desenhada logo acima dele.
  { char cab[24];
    float xs = tx;
    snprintf(cab, sizeof cab, i18n("EPISÓDIO %d"), epNum);
    { TxtLinha l = txt_linha(TXT_CAPTION2, cab, 255, 255, 255, 255);
      float w = l.w + NV_DETP_EP_SELO_PADX * 2;
      GfxRect s = { xs, r.y + NV_DETP_EP_SELO_Y, w, NV_DETP_EP_SELO_H };
      if (ajustes_vidro()) gfx_vidro_painel(s, 12.0f / NV_DETP_EP_SELO_H, 0.6f, a);
      else
      gfx_cor(s, 12.0f / NV_DETP_EP_SELO_H, 0.05f, 0.05f, 0.06f, 0.78f * a);
      txt_peso(l, s.x + NV_DETP_EP_SELO_PADX,
               s.y + (NV_DETP_EP_SELO_H - l.h) * 0.5f, a, 1.0f);
      xs += w + NV_DETP_EP_SELO_GAP; }

    // AINDA NAO FOI AO AR: um segundo selo, colado no primeiro.
    //
    // POR QUE UM SELO PREENCHIDO EM AMBAR e nao um card apagado: a 3 metros uma
    // diferenca de opacidade entre cards vizinhos nao se le — e nesta tela ela
    // ainda brigaria com o anel de foco, que e a outra coisa que muda o brilho
    // de um card. Superficie preenchida com texto escuro e o mesmo vocabulario
    // de foco desta base (DESIGN.md secao 5), e o ambar #F5C74D e a posicao que
    // a paleta de dado reserva para "atencao sem alarme" — nao e vermelho, que
    // diria erro, nem verde, que diria pronto.
    //
    // A PALAVRA DEPENDE DO QUE HA PARA LER. Com data, o selo diz so "ESTREIA" e
    // quem carrega o quando e a data ja desenhada na direita do rodape, na
    // MESMA coluna de todos os outros cards — repetir a data aqui dentro seria
    // escrever a mesma coisa duas vezes no mesmo card, e a versao longa
    // ("ESTREIA 24 DE SETEMBRO DE 2026") passa de 350 px e briga com o selo do
    // numero dentro dos 576 de texto. Sem data nao ha nada na direita para o
    // "ESTREIA" apontar, e ai o selo precisa se bastar: "NÃO EXIBIDO".
    if (epNaoExibido(ep)) {
      const char *rot = epData ? i18n("ESTREIA") : i18n("NÃO EXIBIDO");
      const int vid = ajustes_vidro();
      // Vidro: o ambar vira lavagem + aro e texto ambar (a cor ainda diz "atencao").
      TxtLinha l = vid ? txt_linha(TXT_CAPTION2, rot, 245, 199, 77, 255)
                       : txt_linha(TXT_CAPTION2, rot, 20, 20, 20, 255);
      float w = l.w + NV_DETP_EP_SELO_PADX * 2;
      GfxRect s = { xs, r.y + NV_DETP_EP_SELO_Y, w, NV_DETP_EP_SELO_H };
      if (vid) { gfx_cor(s, 12.0f / NV_DETP_EP_SELO_H, 0.961f, 0.780f, 0.302f, 0.14f * a);
                 gfx_anel(s, 12.0f / NV_DETP_EP_SELO_H, 1.5f, 0.961f, 0.780f, 0.302f, 0.6f * a); }
      else
      gfx_cor(s, 12.0f / NV_DETP_EP_SELO_H, 0.961f, 0.780f, 0.302f, a);
      // Mesmo peso extra do selo vizinho: sao a mesma peca tipografica, e o
      // texto escuro sobre superficie clara ja parece mais grosso do que e
      // (a regra optica de text.c), entao 1.0 e o teto aqui.
      txt_peso(l, s.x + NV_DETP_EP_SELO_PADX,
               s.y + (NV_DETP_EP_SELO_H - l.h) * 0.5f, a, 1.0f);
    } }

  // Titulo: 32/800. O 800 nao existe na familia embarcada e o 32 so existe em
  // Regular na tabela de estilos, entao vem de tres passadas.
  // Sem nome do episodio, "Episodio N" — que e um rotulo VERDADEIRO, deduzido
  // do numero, e nao o titulo de outra serie.
  { char reserva[32];
    const char *nome = epNome;
    if (!nome) { snprintf(reserva, sizeof reserva, i18n("Episódio %d"), epNum);
                 nome = reserva; }
    TxtLinha l = txt_linha_corta(TXT_PLR_CORPO, nome, 255, 255, 255, 255,
                                 epTextoW);
    txt_peso(l, tx, r.y + NV_DETP_EP_TIT_Y, a, 1.4f); }

  // Sinopse: tres linhas, como a referencia, com truncamento do bloco.
  // Sem sinopse o espaco
  // fica vazio: melhor um card com menos texto que um card com texto errado.
  // TXT_CAPTION (22/400) e nao TXT_DET_SIN (26), dono 08/10: no corpo do card a
  // sinopse da pagina pesava tanto quanto o titulo e empurrava o nome, os logos
  // e as notas em negrito para segundo plano. E o estilo que a sinopse ja usa no
  // card do layout Apple (logo acima), com a entrelinha dele (NV_LD_CAPTION).
  if (epSin)
    txt_bloco_corta(TXT_CAPTION, epSin, 255, 255, 255, tx,
                    r.y + NV_DETP_EP_SIN_Y, epTextoW,
                    NV_DETP_EP_LD_SIN, a * 0.9f, 3);

  // Meta: relogio + duracao + data, 20/400 rgb(179,179,179), com 38 de folga
  // entre os dois blocos.
  { float x = tx, y = r.y + NV_DETP_EP_META_Y;
    // Relogio de 28x28. O glifo do web e um disco CHEIO em rgb(179,179,179) com
    // os ponteiros VAZADOS — o `path` do SVG recorta o L do ponteiro do disco.
    // Aqui o vazado sai pintando os ponteiros de preto por cima: naquele ponto
    // da miniatura o veu ja esta em 0.95, entao o que estaria atras do recorte e
    // praticamente preto. Desenhar os ponteiros na MESMA cor do disco, como
    // estava, some com eles e deixa so uma bolinha cinza.
    // O relogio so entra COM a duracao ao lado. Sozinho ele nao e um icone, e
    // um rotulo sem valor: um disco cinza solto no canto do card, que le como
    // defeito de desenho.
    if (epDur) {
      float cx = x + NV_DETP_EP_ICONE * 0.5f, cy = y + NV_DETP_EP_ICONE * 0.5f;
      GfxRect aro = { x, y, NV_DETP_EP_ICONE, NV_DETP_EP_ICONE };
      GfxRect pv = { cx - 1.5f, cy - 8, 3, 9.5f };
      GfxRect ph = { cx - 1.5f, cy - 1.5f, 8, 3 };
      gfx_rect(aro, 0, GFX_ANEL, 0, 2.0f / NV_DETP_EP_ICONE, 0, 0.5f,
               0.76f, 0.77f, 0.79f, a);
      gfx_cor(pv, 0.0f, 0.76f, 0.77f, 0.79f, a);
      gfx_cor(ph, 0.0f, 0.76f, 0.77f, 0.79f, a);
      x += NV_DETP_EP_ICONE + 8.0f;
      { TxtLinha ld = txt_linha(TXT_CAPTION2, epDur, 179, 179, 179, 255);
        txt_desenhar_alpha(ld, x, y, a); x += ld.w + 16; }
    }
    // Extras fornece avaliacao Trakt por episodio, nao IMDb. Nunca usar
    // a nota da serie ou o selo de outro provedor neste rodape.
    int nota = 0;
    if (ep) for (int st = 0; st < extras_n_temporadas(); st++) {
      if (extras_temporada_numero(st) != ep->temporada) continue;
      for (int ei = 0; ei < extras_n_eps(st); ei++)
        if (extras_ep_numero(st, ei) == ep->episodio) {
          nota = extras_ep_nota(st, ei); break;
        }
      break;
    }
    if (nota > 0)
      x += desenhaNotaEpisodio(x, y - 4, EX_TRAKT, nota, a);
    // O voto do TMDB entra AO LADO do do Trakt, no mesmo selo compacto
    // (issue #87). Sao fontes diferentes — o logo diz qual e qual, e um
    // episodio pode ter uma, a outra ou as duas.
    if (ep && ep->nota > 0)
      x += desenhaNotaEpisodio(x, y - 4, EX_TMDB, ep->nota, a);
    // CHIPS A/R/C (2.1): so com "Pular" ligado e so do episodio cujas marcas o
    // intro.c ja tem em cache (vt_marcas_episodio). Cabem entre a meta e a data;
    // sem lugar, saem — a data e a duracao ganham.
    { int mk = (ep && serie && serie->imdb[0] && vt_pular_ligado())
               ? vt_marcas_episodio(serie->imdb, ep->temporada, ep->episodio) : 0;
      if (mk) {
        float cw = vtui_chips_episodio(mk, -1.0f, 0, a), reserva = 0;
        if (epData) {
          const char *d0 = epData;
          size_t n0 = strlen(epData);
          if (!ajustes_data_completa() && n0 >= 4) d0 = epData + n0 - 4;
          reserva = txt_linha_corta(TXT_CAPTION2, d0, 179, 179, 179, 255, 400.0f).w + 16.0f;
        }
        if (x + cw + reserva <= r.x + r.w - NV_DETP_EP_PAD) {
          vtui_chips_episodio(mk, x, y + (NV_DETP_EP_ICONE - VTUI_CHIP_H) * 0.5f, a);
          x += cw + 16.0f;
        }
      } }
    // A DATA vai para a direita do card, como na referencia: a esquerda fica so
    // a duracao, e as duas deixam de disputar a mesma linha corrida.
    if (epData) {
      const char *data = epData;
      size_t nData = strlen(epData);
      if (!ajustes_data_completa() && nData >= 4) data = epData + nData - 4;
      float disponivel = r.x + r.w - NV_DETP_EP_PAD - x;
      if (disponivel > 48) {
        TxtLinha lf = txt_linha_corta(TXT_CAPTION2, data, 179, 179, 179, 255, disponivel);
        txt_desenhar_alpha(lf, r.x + r.w - NV_DETP_EP_PAD - lf.w, y, a);
      }
    } }

  // Barra de progresso: 576x8 a 16px da base da miniatura, trilho
  // rgba(0,0,0,0.45) e preenchimento rgb(158,158,158). So aparece entre 2% e
  // 98% — e o mesmo intervalo do web, e e o que faz um episodio recem-comecado
  // nao ganhar uma barra de largura zero.
  { int prog = 0;
    const CatItem *ci = cat_item(idx);
    if (ci && ci->progresso > 0 && ep && ci->temporada == ep->temporada &&
        ci->episodio == ep->episodio) prog = ci->progresso;
    else if (ep) prog = extras_ep_progresso(ep->temporada, ep->episodio);
    if (prog > 2 && prog < 98) {
      GfxRect tr = { tx, r.y + NV_DETP_EP_BARRA_Y, epTextoW,
                     NV_DETP_EP_BARRA_H };
      // Anda do valor que esta tela mostrava ate o novo (revela.h): na volta
      // do player a barra do episodio cresce ate onde a pessoa parou.
      // prog pode vir de extras_ep_progresso() com ci == NULL (item ausente na
      // janela da recarga); revela_progresso aceita chave vazia e idxImdb ja
      // guarda a identidade do item aberto.
      float mostra = revela_progresso(ci ? ci->imdb : idxImdb,
                                      ep->temporada, ep->episodio,
                                      (float)prog, SDL_GetTicks());
      GfxRect at = { tr.x, tr.y, tr.w * (mostra / 100.0f), tr.h };
      gfx_cor(tr, 0.5f, 0, 0, 0, 0.45f * a);
      gfx_cor(at, 0.5f, 0.62f, 0.62f, 0.62f, a);
    } }
}

static void desenhaEpisodio(GfxRect r, int c, float f, float a, Uint32 agora) {
  desenhaEpisodioEm(r, c, f, a, agora, 0);
}

// Abas de informacao: texto puro, sem pilula. Escolhida (ou focada) em branco,
// as outras em #808080; o divisor "|" e 32/700 #808080. O foco no web e
// `transform: scale(1.03)` — o unico lugar desta tela que escala.
static void desenhaAbaInfo(float x, float y, int i, float f, float a) {
  int sel = (i == abaInfo);
  int base = sel ? 255 : 128;
  int cor = (int)(base + (255 - base) * f);
  TxtLinha l = txt_linha(TXT_PLR_CORPO, ABA_ROTULO[abaIdDe(i)], cor, cor, cor, 255);
  txt_peso(l, x, y + (NV_DETP_ABA_H - l.h) * 0.5f, a, 0.5f + f * 0.6f);
}

// Elenco: avatar redondo de 140 ALINHADO A ESQUERDA do card de 220 (nao
// centralizado, que era o desenho anterior), nome 26/500 rgb(179,179,179) e
// papel 21/400 rgb(128,128,128) abaixo dele.
// --- card de TRAILER ---------------------------------------------------------
//
// Miniatura 520x292 raio 24, selo de play ao centro, nome embaixo e o tipo em
// cinza. A miniatura vem de img.youtube.com por URL previsivel, e tex_obter
// baixa e cacheia sozinho — nao ha codigo de rede aqui.
//
// E focavel e OK abre o video no app nativo da plataforma: navegador do webOS
// (luna-send), aba do Tizen (window.open) ou browser do desktop (open).
//
// FOCO (23/09/2026, o dono: "hoje nao mostra que esta selecionado"): o anel na
// cor de realce em volta da MINIATURA, o mesmo do card de episodio logo acima
// na pagina — e o mesmo tipo de card (video com legenda embaixo), entao o foco
// tem de ser o mesmo. `f` e a animacao do foco da secao (animFoco).
static void desenhaTrailer(float x, float y, int c, float f, float a) {
  const char *mini = extras_trailer_miniatura(c);
  GfxRect v = { x, y, NV_DETF_TR_W, NV_DETF_TR_VIDEO_H };
  float raio = NV_DETF_TR_RAIO / NV_DETF_TR_VIDEO_H;   // fracao do MENOR lado
  GLuint tex = (mini && mini[0]) ? tex_obter_larg(mini, NV_DETF_TR_W) : 0;

  v=detalheFoco(v,raio,f,.05f,a);

  if (tex) {
    gfx_tex_aspect_atual = tex_aspecto(mini);
    gfx_rect(v, tex, GFX_CARD, f, 0, 0, raio, 1, 1, 1, a);
    gfx_tex_aspect_atual = 0.0f;
  } else {
    gfx_cor(v, raio, 0.13f, 0.13f, 0.13f, a);
  }

  // Selo de play: disco escuro e o triangulo por cima, centrados na miniatura.
  { float d = NV_DETF_TR_PLAY_D;
    GfxRect disco = { v.x + 20,
                      v.y + v.h - d - 18, d, d };
    GfxRect tri   = { disco.x + d * 0.34f, disco.y + d * 0.28f,
                      d * 0.36f, d * 0.44f };
    gfx_cor(disco, 0.5f, 0.0f, 0.0f, 0.0f, a * 0.48f);
    gfx_anel(disco,.5f,1.5f,1,1,1,.6f*a);
    gfx_rect(tri, 0, GFX_PLAY, 0, 0, 0, 0.0f, 1, 1, 1, a); }

  { TxtLinha ln = txt_linha_corta(TXT_G22M, extras_trailer_nome(c),
                                  245, 248, 255, 255, NV_DETF_TR_W);
    txt_desenhar_alpha(ln, x, y + NV_DETF_TR_NOME_DY, a); }

}

// --- tabela "Detalhes do Filme" ---------------------------------------------
//
// Duas colunas: chave em cinza a esquerda, valor em branco numa coluna FIXA.
// A coluna do valor nao segue a largura da chave — se seguisse, cada linha
// comecaria num x diferente e a tabela serrilharia. Divisoria de 1px sob cada
// linha menos a ultima, como na referencia.
//
// Recebe `f` so para saber se a secao esta focada: a tabela nao tem item a
// item, entao o foco nela e a propria secao, e o realce e sutil de proposito —
// nao ha o que escolher aqui, so o que ler.
// GLASS UI (mockup "Detalhe", .ficha): chave 17 a 45% numa coluna de 220,
// valor 20 a 100%, linha de 57 com o fio de 1 px a 7% embaixo de cada uma.
static void desenhaDetalhes(float x, float y, float f, float a) {
  LinhaDet l[NV_DETF_DET_MAXL];
  int n = montarDetalhes(l, NV_DETF_DET_MAXL), i;
  for (i = 0; i < n; i++) {
    float ly = y + i * NV_DETF_DET_LINHA;
    float yc = ly + NV_DETF_DET_LINHA * 0.5f;
    TxtLinha lk = txt_linha(TXT_DET_META2, l[i].chave, 150, 154, 163, 255);
    TxtLinha lv = txt_linha_corta(TXT_DET_META, l[i].valor, 235, 238, 245, 255,
                                  larguraDetalhes() - NV_DETF_DET_CHAVE_W);
    txt_desenhar_alpha(lk, x, yc - lk.h * 0.5f, a * 0.9f);
    txt_desenhar_alpha(lv, x + NV_DETF_DET_CHAVE_W, yc - lv.h * 0.5f, a);
    if (i < n - 1) {
      GfxRect d = { x, ly + NV_DETF_DET_LINHA - 1.0f, larguraDetalhes(), 1.0f };
      gfx_cor(d, 0.0f, 1, 1, 1, a * (0.10f + 0.06f * f));
    }
  }
}

static int elencoVistoEm(long pessoa) {
  if (pessoa<=0) return -1;
  for (int i=0; i<cat_n(); i++) {
    const CatItem *c=cat_item(i);
    if (i==idx || !c || !cat_visto(c)) continue;
    for (int k=0; k<c->nElenco; k++) if (c->elenco[k].tmdb==pessoa) return i;
  }
  return -1;
}

static void elencoMonograma(const char *nome, char *dst, size_t n) {
  if (!n) return;
  dst[0]=0;
  if (!nome || !nome[0]) return;
  const char *last=strrchr(nome,' ');
  const char *partes[2]={nome,last && last[1] ? last+1 : NULL};
  size_t usados=0;
  for (int i=0; i<2 && partes[i]; i++) {
    size_t bytes=1;
    while (partes[i][bytes] && ((unsigned char)partes[i][bytes]&0xc0)==0x80) bytes++;
    if (usados+bytes>=n) break;
    memcpy(dst+usados,partes[i],bytes); usados+=bytes; dst[usados]=0;
  }
}

static void desenhaElenco(float x, float y, int c, float f, float a) {
  if (a > 0.05f) titulo_tempo_info(&detalheTempo, "detalhe", cat_item(idx), 1);
  const CatItem *ci = cat_item(idx);
  const char *nome = NULL, *papel = NULL, *foto = NULL;
  if (ci && c < ci->nElenco) {
    nome = ci->elenco[c].nome;
    papel = ci->elenco[c].papel;
    if (ci->elenco[c].foto[0]) foto = ci->elenco[c].foto;
  }
  if (ci && ci->nElenco > 0 && c >= ci->nElenco) return;
  // SEM ELENCO NAO SE INVENTA ELENCO. Aqui havia uma reserva cravada
  // (`ELENCO[c % N_ELENCO]`) que preenchia a fileira com o elenco de
  // "Shrinking" — e o resultado era o Homem-Aranha creditando Jason Segel e
  // Harrison Ford, com cara de dado real. Mesmo defeito do "14" que estava
  // cravado em descoberta.c: valor de demonstracao exibido como informacao.
  //
  // A fileira nem chega aqui sem dado, porque secaoN devolve 0 (e focus_mover
  // pula fileira vazia). Este `return` e a segunda tranca.
  if (!nome || !nome[0]) return;

  if (epApple() && f > .005f) {
    float top = y + NV_DETP_EL_AVATAR + NV_DETP_EL_NOME_DY - 8;
    GfxRect info = {x-12,top,NV_DETP_EL_W+24,76};
    gfx_cor(info,18.0f/info.h,.19f,.21f,.23f,.6f*f*a);
  }
  GfxRect av = {x,y,190,254};
  // Foco da Home (focoprof.h): anel so com o ajuste ligado, senao o avatar
  // cresce; a profundidade segue o ajuste de Elenco.
  av=detalheFoco(av,18.0f/254,f,.05f,a);
  GLuint t2 = foto ? tex_obter_larg(foto, NV_DETP_EL_AVATAR) : 0;
  if (t2) {
    gfx_tex_aspect_atual = tex_aspecto(foto);
    // GFX_AVATAR faz o cover e a mascara radial no mesmo passe. GFX_CARD
    // arredondava o retangulo, mas preservava a logica de enquadramento de
    // cartaz — sobravam faixas e a foto nao ocupava o circulo inteiro.
    gfx_rect(av, t2, GFX_CARD, 0, 0, 0, 18.0f/254, 1, 1, 1, a);
    gfx_tex_aspect_atual = 0.0f;
  } else {
    // Sem foto, a inicial sobre #222 (#303030 com foco) — e o que o web faz
    // com `.movie-cast-avatar-fallback`.
    float lum = 0.133f + 0.055f * f;
    gfx_cor(av, 18.0f/254, lum, lum, lum, a);
    char ini[12]; elencoMonograma(nome, ini, sizeof ini);
    TxtLinha li = txt_linha(TXT_TITULO3, ini, 210, 212, 220, 255);
    txt_desenhar_alpha(li, av.x + (av.w - li.w) * 0.5f,
                       av.y + (av.h - li.h) * 0.5f, a * 0.9f);
  }
  if (nivel>=1 && foco.fileira==SEC_ELENCO && foco.coluna==c &&
      ajustes_detalhe_elenco_visto()) {
    static int indice=-1, coluna=-1, visto=-1; static Uint32 quando;
    Uint32 agora=SDL_GetTicks();
    if (indice!=idx || coluna!=c || agora-quando>1000) {
      visto=elencoVistoEm(ci->elenco[c].tmdb); indice=idx; coluna=c; quando=agora;
    }
    const CatItem *obra=visto>=0 ? cat_item(visto) : NULL;
    if (obra) {
      char frase[256]; snprintf(frase,sizeof frase,i18n("Você viu em %s"),obra->titulo);
      txt_desenhar_alpha(txt_linha_corta(TXT_CAPTION2,frase,180,185,195,255,1700),
                         NV_DETP_X,y+NV_DETP_EL_AVATAR+NV_DETP_EL_NOME_DY+78,a);
    }
  }
  // Mock credit line, right-aligned: dim labels, bright names.
  if (c==0 && (ci->direcao[0] || extras_livro_autor()[0])) {
    const char *seg[4]={ci->direcao[0] ? i18n("Direção") : "",ci->direcao,
                        extras_livro_autor()[0] ? i18n("Livro") : "",extras_livro_autor()};
    TxtLinha l[4],sep=txt_linha(TXT_G20M,"·",243,242,239,140); float w=0,xc;
    for (int k=0;k<4;k++) {
      l[k]=txt_linha(TXT_G20M,seg[k],243,242,239,k&1 ? 233 : 140);
      if (seg[k][0]) w+=l[k].w+(k&1 ? 0 : 8);
    }
    if (seg[1][0] && seg[3][0]) w+=sep.w+24;
    xc=NV_TELA_W-96-w;
    for (int k=0;k<4;k++) {
      if (!seg[k][0]) continue;
      if (k==2 && seg[1][0]) { txt_desenhar_alpha(sep,xc+12,y-48,a); xc+=sep.w+24; }
      txt_desenhar_alpha(l[k],xc,y-48,a); xc+=l[k].w+(k&1 ? 0 : 8);
    }
  }
  float yn = y + NV_DETP_EL_AVATAR + NV_DETP_EL_NOME_DY;
  TxtLinha ln = txt_linha_corta(TXT_G22M,nome,243,242,239,255,NV_DETP_EL_W);
  txt_desenhar_alpha(ln,x,yn,a);
  if (papel && papel[0]) {
    TxtLinha lp = txt_linha_corta(TXT_CAPTION2, papel, epApple()?166:128, epApple()?172:128, epApple()?180:128, 255,
                                  NV_DETP_EL_W);
    txt_desenhar_alpha(lp,x,yn+NV_DETP_EL_PAPEL_DY,a*.95f);
  }
}

// Aba "Avaliacoes". No web (metaDetailsScreen.js:3699) sao dois cartoes lado a
// lado, IMDb e TMDB: .movie-rating-card de 160x120, raio 14, fundo
// rgba(18,23,31,.9) com borda de 1px a 16%, logo de 56x28 em cima e o valor em
// 34/800 embaixo; quando o dado falta o cartao mostra "-".
//
// DIVERGENCIA ANOTADA: em SERIE o web troca isto por um painel de avaliacoes
// POR EPISODIO (renderSeriesRatingsPanel), com seletor de temporada. Este port
// nao tem nota por episodio em fonte nenhuma — o Cinemeta nao devolve — entao
// serie mostra os mesmos dois cartoes do filme. Nao e a tela do web; e o que o
// dado permite, e mostrar dois cartoes certos e melhor que uma grade vazia.
#define AVAL_CARD_W  160.0f
#define AVAL_CARD_H  120.0f
#define AVAL_CARD_GAP 16.0f
// Contorno de 1px a 16%, em quatro faixas: nao ha helper de borda no gfx e
// este mesmo desenho serve o cartao de nota e o de comentario.
// `raio` em PIXEIS; a conversao para a fracao do menor lado que o gfx espera e
// feita aqui. Passar 14 direto (o raio do CSS) fazia o SDF saturar e o cartao
// saia de canto reto — o valor do gfx e fracao, nao pixel.
// RAIO DE CARTAZ, em fracao do menor lado — o SDF do shader e normalizado.
//
// Existe porque cinco pontos deste arquivo faziam `NV_RAIO_CARD / largura`, e
// NV_RAIO_CARD JA E UMA FRACAO (0,055). Dividir de novo pela largura dava
// ~0,0003, ou seja canto reto: era por isso que os cartazes de "Recomendações"
// e as fotos da filmografia saiam quadrados enquanto os da home eram
// arredondados. O valor vem do mesmo `posterCardCornerRadiusDp` da home, para
// as duas telas terem o mesmo canto.
// O DIVISOR E A ALTURA, e isto foi conferido no shader, nao deduzido: em
// FS_SDF (gfx.c) o fragmento faz `p = (uv - 0.5) * vec2(asp, 1.0)` e
// `b = vec2(0.5*asp, 0.5) - r`, ou seja a meia-extensao vertical e sempre 0,5 e
// o `r` e medido contra ela. Dividir pelo MENOR LADO, como estava aqui, so
// acerta em retangulo mais largo que alto; num cartaz (retrato) o menor lado e
// a LARGURA, e pedir 24/largura sobre uma altura maior pedia um canto bem mais
// fechado que os 24 px que o comentario dizia garantir. O teto e metade da
// LARGURA medida na mesma escala, senao um retangulo mais largo que alto
// termina com canto reto na horizontal e redondo na vertical.
static float raioCartaz(float w, float h) {
  if (h <= 0.0f) return NV_RAIO_CARD;
  { float r = ajustes_raio_poster_px() / h;
    float teto = 0.5f * w / h;
    if (r > 0.5f)  r = 0.5f;
    if (r > teto)  r = teto;
    return r; }
}

// `raio` chega em PIXEIS e sai em fracao da ALTURA, pela mesma razao escrita
// em raioCartaz: o `r` do SDF e medido contra a meia-altura. Aqui o retangulo e
// deitado, entao o menor lado era a altura e a conta antiga dava o mesmo
// resultado por acidente — o teto pela largura e que faltava.
static void moldura(GfxRect r, float raio, float a) {
  float teto = r.h > 0.0f ? 0.5f * r.w / r.h : 0.5f;
  raio = r.h > 0.0f ? raio / r.h : 0.0f;
  if (raio > 0.5f) raio = 0.5f;
  if (raio > teto) raio = teto;
  // SUPERFICIE ESCURA TINGIDA, um degrau acima do fundo. O cinza #2D2D2D da
  // primeira versao competia com os graficos e fazia esta aba parecer um modal
  // separado; o navy quase-preto mantem a hierarquia sem virar uma placa.
  if (ajustes_vidro()) {
    if (layout_tv_ativo()) gfx_material_tv(r, raio, GFX_MAT_ILHA, a);
    else gfx_vidro_painel(r, raio, 0.5f, a);
    return;
  }
  gfx_cor(r, raio, 0.082f, 0.094f, 0.118f, 0.92f * a);
  // SEM FIO DE CONTORNO. Havia aqui um anel branco a 14% que existia para
  // "fechar" o cartao sobre a arte de fundo — o dono mandou tirar em 16/09
  // ("tirar esse contorno daqui tb"), e ele estava contra a regra: nesta tela
  // contorno so aparece onde preencher e impossivel, e aqui o preenchimento
  // #151820 ja separa o cartao do fundo sozinho.
}

// Disco com a inicial (o .av do mockup), na cor que o nome sorteia.
static void avatarInicial(GfxRect d, const char *nome, TxtEstilo e, float a) {
  static const float COR[6][3] = { { 0.239f, 0.545f, 0.761f }, { 0.761f, 0.239f, 0.420f },
    { 0.478f, 0.498f, 0.569f }, { 0.541f, 0.361f, 0.761f }, { 0.761f, 0.439f, 0.239f },
    { 0.239f, 0.639f, 0.420f } };
  unsigned h = 5381u; const unsigned char *p;
  char ini[8] = "?";
  for (p = (const unsigned char *)(nome ? nome : ""); *p; p++) h = h * 33u + *p;
  if (nome && nome[0]) {
    int n = 1;
    if ((unsigned char)nome[0] >= 0xC0) while (n < 4 && ((unsigned char)nome[n] & 0xC0) == 0x80) n++;
    memcpy(ini, nome, (size_t)n); ini[n] = 0;
    if (n == 1 && ini[0] >= 'a' && ini[0] <= 'z') ini[0] = (char)(ini[0] - 32);
  }
  { const float *c = COR[h % 6u];
    gfx_cor(d, 0.5f, c[0], c[1], c[2], a); }
  { TxtLinha l = txt_linha(e, ini, 255, 255, 255, 255);
    txt_desenhar_alpha(l, d.x + (d.w - (float)l.w) * 0.5f, d.y + (d.h - (float)l.h) * 0.5f, a); }
}

// Cartao de nota: a MARCA em cima e o valor embaixo, como o .movie-rating-card
// do web (logo 56x28, valor 34/800). As marcas sao os proprios arquivos do app
// web convertidos para PNG em art/marcas — desenhar um retangulo colorido com
// as iniciais, que era o que estava aqui, fica com cara de esboco ao lado de
// componentes que usam arte de verdade.
static void cartaoNota(float x, float y, int fonte, const char *marca,
                       const char *valor, float a) {
  GfxRect card = { x, y, AVAL_CARD_W, AVAL_CARD_H };
  const char *cam = marca;
  GLuint t;
  moldura(card, 14.0f, a);
  // Marca desenhada (MyAnimeList, Roger Ebert, MDBList): sem arquivo, `marca`
  // vem NULL e a caixa da marca e preenchida por notasui.
  t = cam ? tex_obter(cam) : 0;
  { TxtLinha lv = txt_linha(TXT_TITULO3, valor, 245, 248, 255, 255);
    float hLogo = 28.0f, hBloco = hLogo + 12.0f + lv.h;
    float yb = y + (AVAL_CARD_H - hBloco) * 0.5f;
    if (t) {
      float ap = tex_aspecto(cam);
      float w;
      if (ap <= 0.0f) ap = 2.0f;
      w = hLogo * ap;
      if (w > 96.0f) { w = 96.0f; hLogo = w / ap; }
      { GfxRect rl = { x + (AVAL_CARD_W - w) * 0.5f, yb, w, hLogo };
        // GFX_CARD e nao GFX_TEXTO: o modo de texto pinta a forma com a COR
        // dada e joga fora o RGB da textura — o logo do IMDb sairia como uma
        // silhueta branca. Aqui a marca tem de manter a cor dela.
        gfx_tex_aspect_atual = 0.0f;
        gfx_rect(rl, t, GFX_CARD, 0, 0, 0, 0.0f, 0, 0, 0, a); }
    }
    if (!cam)
      notasui_marca_cartao(fonte, 0, x + AVAL_CARD_W * 0.5f, yb + 14.0f, 28.0f, a);
    txt_desenhar_alpha(lv, x + (AVAL_CARD_W - lv.w) * 0.5f, yb + 28.0f + 12.0f, a);
  }
}

// A FILEIRA de notas, na ordem do web: trakt, imdb, tmdb, tomatoes, audience,
// metacritic, letterboxd. So entra a fonte que TEM nota — o web faz o mesmo
// (`.filter(([,,value]) => value != null)`), e uma fileira de "-" nao informa
// nada. IMDb vem do catalogo quando o mdbList nao respondeu por ele.
// PASTILHA DE NOTA DE EPISODIO. As cores e as faixas sao as do web
// (ratingToneClass, metaDetailsScreen.js:912, e as regras
// .series-episode-rating-chip.*): >=9 excelente, >=8 otimo, >=7.5 bom,
// >=7 misto, >=6 ruim, >0 pessimo. O numero e a nota do Trakt, nao do IMDb.
static void corDaNota(int notaDec, float *r, float *g, float *b, float *tx) {
  float rr, gg, bb, t;
  if      (notaDec >= 90) { rr=0.078f; gg=0.643f; bb=0.302f; t=0.97f; }  /* #14a44d */
  else if (notaDec >= 80) { rr=0.180f; gg=0.733f; bb=0.404f; t=0.97f; }  /* #2ebb67 */
  else if (notaDec >= 75) { rr=0.243f; gg=0.722f; bb=0.400f; t=0.97f; }  /* #3eb866 */
  else if (notaDec >= 70) { rr=0.906f; gg=0.706f; bb=0.196f; t=0.10f; }  /* #e7b432 */
  else if (notaDec >= 60) { rr=0.906f; gg=0.298f; bb=0.235f; t=0.97f; }  /* #e74c3c */
  else if (notaDec >  0)  { rr=0.388f; gg=0.224f; bb=0.455f; t=0.97f; }  /* #633974 */
  else                    { rr=0.925f; gg=0.816f; bb=0.239f; t=0.09f; }  /* #ecd03d */
  *r = rr; *g = gg; *b = bb; *tx = t;
}

#define RAT_PIL_W    86.0f
#define RAT_PIL_H    62.0f
#define RAT_PIL_GAP  10.0f
#define RAT_TEMP_H   38.0f
#define RAT_TEMP_GAP 10.0f

// Painel de SERIE: fileira de temporadas e a grade de pastilhas por episodio.
// E o renderSeriesRatingsPanel do web, que ate agora nao tinha fonte aqui — a
// aba de serie caia nos mesmos cartoes do filme.
static void desenhaNotasEpisodio(float x, float y, float a) {
  int nt = extras_n_temporadas(), t, i, ne, primeira = 0, cabem;
  if (ratTemp >= nt) ratTemp = 0;
  // JANELA: com mais temporadas do que cabem na faixa (South Park tem 27,
  // #79) a fileira mostra um trecho com a escolhida dentro, em vez de
  // desenhar chips fora da tela.
  cabem = (int)((NV_TELA_W - NV_DETP_X * 2 + RAT_TEMP_GAP) / (58.0f + RAT_TEMP_GAP));
  if (cabem < 1) cabem = 1;
  if (nt > cabem) {
    primeira = ratTemp - cabem / 2;
    if (primeira > nt - cabem) primeira = nt - cabem;
    if (primeira < 0) primeira = 0;
  }
  for (t = primeira; t < nt && t < primeira + cabem; t++) {
    char rot[8];
    float bx = x + (t - primeira) * (58.0f + RAT_TEMP_GAP);
    GfxRect r = { bx, y, 58.0f, RAT_TEMP_H };
    int sel = (t == ratTemp);
    snprintf(rot, sizeof rot, "T%d", extras_temporada_numero(t));
    gfx_cor(r, 0.5f, 1, 1, 1, (sel ? 0.28f : 0.14f) * a);
    { TxtLinha l = txt_linha(TXT_DET_META2, rot, 241, 247, 254, 255);
      txt_desenhar_alpha(l, bx + (58.0f - l.w) * 0.5f,
                         y + (RAT_TEMP_H - l.h) * 0.5f, a); }
  }
  ne = extras_n_eps(ratTemp);
  { float gy = y + RAT_TEMP_H + 18.0f;
    for (i = 0; i < ne; i++) {
      float gx = x + i * (RAT_PIL_W + RAT_PIL_GAP);
      int nd = extras_ep_nota(ratTemp, i);
      float cr, cg, cb, tx;
      char ep[8], nv[8];
      if (gx + RAT_PIL_W > NV_TELA_W - NV_DETP_X) break;
      corDaNota(nd, &cr, &cg, &cb, &tx);
      gfx_cor((GfxRect){ gx, gy, RAT_PIL_W, RAT_PIL_H }, 14.0f / RAT_PIL_H,
              cr, cg, cb, a);
      snprintf(ep, sizeof ep, "E%d", extras_ep_numero(ratTemp, i));
      if (nd > 0) { snprintf(nv, sizeof nv, "%.1f", nd / 10.0f); idioma_decimal_texto(nv, ajustes_idioma()); }
      else        snprintf(nv, sizeof nv, "-");
      // 14/700 no rotulo e 28/800 no valor, do web
      // (.series-episode-rating-ep e .series-episode-rating-val). TXT_TITULO3 e
      // 48 e estourava a pastilha de 62 — o "E1" era empurrado para fora dela.
      { int c = (int)(tx * 255.0f);
        TxtLinha le = txt_linha(TXT_MINI, ep, c, c, c, 255);
        TxtLinha lv = txt_linha(TXT_ROW_TITULO, nv, c, c, c, 255);
        float h = le.h + 2.0f + lv.h;
        float yb = gy + (RAT_PIL_H - h) * 0.5f;
        txt_desenhar_alpha(le, gx + (RAT_PIL_W - le.w) * 0.5f, yb, a);
        txt_desenhar_alpha(lv, gx + (RAT_PIL_W - lv.w) * 0.5f, yb + le.h + 2.0f, a); }
    } }
}

static void desenhaAvaliacoes(float x, float y, float a) {
  int i, col = 0;
  for (i = 0; i < EX_NFONTES; i++) {
    int v = extras_nota(i);
    char txt[8];
    // Sem mdbList o IMDb ainda vem do catalogo, que guarda 0..100; no vetor a
    // escala e "cru x 10", e para o imdb o cru e 0..10.
    if (i == EX_IMDB && !v && ajustes_mdblist_fonte(EX_IMDB)) v = notaDe(idx);
    if (!v) continue;
    // Na escala do site (notasfontes.c): 87%, 7,8, 72 — o Metacritic nao leva
    // "%" e o Letterboxd e de 0 a 5.
    nf_texto(i, v, !ajustes_idioma_ingles(), 0, txt, sizeof txt);
    cartaoNota(x + col * (AVAL_CARD_W + AVAL_CARD_GAP), y, i,
               (i == EX_MAL || i == EX_EBERT || i == EX_MDBSCORE) ? NULL
               : i == EX_METAUSER ? extras_caminho_marca_nome("metacritic")
               : extras_caminho_marca(i), txt, a);
    col++;
  }
}

// Aba "Mais como este": /related do Trakt. Uma coluna de titulos com o ano, e
// nao os posteres do web — o related do Trakt devolve identificador e nome, e
// buscar poster para doze titulos so para pintar esta aba custaria doze
// pedidos de rede a cada abertura. O que a aba precisa responder e "o que mais
// se parece com isto", e o nome responde.
// "Mais como este" em CARTAZES, e nao em lista de texto: e assim que o web
// mostra (renderPreviewRail) e e o que o dono pediu ao ver a lista crua. O
// poster vem do proprio Trakt, com `extended=images` no /related — buscar arte
// noutro servico seria um pedido por titulo so para pintar esta aba.
// Cast and recommendations occupy independent rows for movies and series.
// Only the recommendations row owns its horizontal focus.
static int relNaLista(void) {
  return foco.fileira == SEC_RELACIONADOS;
}
static int relIndice(void) {
  return foco.coluna;
}

static int relacionadoVisto(int c) {
  const char *id=extras_relacionado_imdb(c);
  int i=id && id[0] ? cat_indice_por_imdb(id) : -1;
  return i>=0 && cat_visto(cat_item(i));
}

static void desenhaRelacionados(float x, float y, float a, int primeiro, int limite) {
  int n = extras_n_relacionados(), i;
  int naLista = relNaLista();
  int foc = relIndice();
  for (i = primeiro; i < n && i < limite && i < EX_REL_MAX; i++) {
    float cx = x + (i - primeiro) * (REL_CARD_W + REL_CARD_GAP);
    GfxRect r = { cx, y, REL_CARD_W, REL_CARD_H };
    int aceso = naLista && i == foc;
    // POSTER PERSONALIZADO (posterprov.h): o relacionado so tem o id (tt ou
    // tmdb:N); o tipo e o do titulo aberto (o Trakt e o TMDB devolvem o mesmo).
    const char *po = posterprov_card(extras_relacionado_imdb(i), 0,
                                     ehSerie() ? "series" : "movie",
                                     extras_relacionado_poster(i));
    const char *ano = extras_relacionado_ano(i);
    GLuint t = po[0] ? tex_obter_larg(po, REL_CARD_W) : 0;
    float raio = raioCartaz(REL_CARD_W, REL_CARD_H);
    if (aceso) { relFocoRect = r; snprintf(relFocoArte, sizeof relFocoArte, "%s", po); }
    float fRel = i<N_ITENS ? animFoco[SEC_RELACIONADOS][i] : 0;
    r=detalheFoco(r,raio,fRel,.05f,a);
    { float aArte = revela_arte(&revRel[i], t != 0, SDL_GetTicks());
      if (t) {
        if (aArte < 0.999f) gfx_cor(r, raio, 0.133f, 0.133f, 0.133f, a);
        gfx_tex_aspect_atual = tex_aspecto(po);
        gfx_rect(r, t, GFX_CARD, fRel, 0, 0, raio, 0, 0, 0, a * aArte);
        gfx_tex_aspect_atual = 0.0f;
      } else if (po[0] && !tex_falhou(po)) {
        gfx_esqueleto(r, raio, 0.133f, 0.133f, 0.133f, a);
      } else {
        gfx_cor(r, raio, 0.133f, 0.133f, 0.133f, a);
      } }
    if (relacionadoVisto(i)) {
      GfxRect disco={r.x+r.w-40,r.y+12,28,28};
      gfx_cor(disco,.5f,.09f,.12f,.13f,a);
      gfx_icone((GfxRect){disco.x+6,disco.y+6,16,16},"check",.8f,.9f,.85f,a);
    }
    if (!aceso) continue;
    { int c = 243;
      TxtLinha lt = txt_linha_corta(TXT_G22M, extras_relacionado_titulo(i),
                                    c, c, c, 255, REL_CARD_W);
      txt_desenhar_alpha(lt,cx,y+REL_CARD_H+18,a);
      if (ano[0]) {
        int cy = aceso ? 174 : 156;
        TxtLinha la = txt_linha(TXT_ANO_CARTAZ, ano, cy, cy + 2, cy + 9, 255);
        txt_desenhar_alpha(la,cx,y+REL_CARD_H+50,
                           a * 0.95f);
      } }
  }
}

// Cartao de produtora/rede: logo TMDB centralizado quando ha, nome quando nao
// — o `.detail-company-card` do web faz a mesma escolha (img ou span). O card
// e FOCAVEL e o OK abre o browse da entidade (mesma pasta sintetica TMDB das
// colecoes).
// O CARTAO DE REDE/ESTUDIO. Tres defeitos numa captura so ("tem logo cagada no
// network and studios"), e os tres tinham a mesma raiz: o logo era desenhado
// com GFX_CARD.
//
// 1. GFX_CARD IGNORA O ALFA DA TEXTURA — ele le so o RGB e recorta pelo SDF.
//    Logo de marca vem quase sempre recortado sobre transparencia, entao o que
//    aparecia era o RGB do fundo transparente (preto, na maioria dos PNG) como
//    se fosse desenho. Era o "quadrado" em volta das letras.
// 2. GFX_CARD faz OVER-SCAN de 3% em cada borda, reserva de parallax que so
//    faz sentido em cartaz. Num wordmark isso come a margem que o proprio
//    arquivo reserva, e a arte sai com as pontas cortadas.
// 3. GFX_CARD ESCURECE a arte em 20% quando `foco` e 0 (`cor *= 0.80`). Logo de
//    marca tem cor propria; escurecer inventa outra.
//
// GFX_ARTE resolve os tres: RGB e alfa inteiros, recortados pela mesma mascara
// arredondada, sem over-scan e sem ganho. O recorte monocromatico continua no
// GFX_MARCA; como a superficie em foco permanece escura, a marca segue clara
// enquanto o cartao recebe o accent configuravel.
static void desenhaEstudio(float x, float y, int i, float f, float a) {
  GfxRect r0 = { x, y, EST_CARD_W, EST_CARD_H };
  GfxRect r = foco_zoom(r0, f);
  const char *logo = extras_estudio_logo(i);
  const float raio = 14.0f / EST_CARD_H;
  GLuint t;
  // MESMO FOCO DOS OUTROS CARTOES DA PAGINA (focoprof.h): anel so com "Foco no
  // cartaz" ligado, senao o cartao cresce; profundidade pelo ajuste de
  // cartazes. Antes o foco aqui era um preenchimento no acento (ou o vidro de
  // realce) que "Mais como este" e o Elenco nao tem — na Moderna o estudio era
  // o unico cartao da pagina com outra linguagem de foco (dono, 03/10/2026).
  // REPOUSO = a mesma superficie neutra dos demais (moldura).
  // Sem anel o foco nao pode ser so o crescimento de 6 % num cartao de logo:
  // sobe para a superficie clara neutra das linhas em foco (plrui_linha_foco),
  // sem acento, sem halo.
  foco_anel(r0, raio, f, a);
  moldura(r, 14.0f, a);
  if (f > 0.01f) plrui_linha_foco(r, 14.0f, f * a);
  // Logo pedido pela largura com que o cartao desenha (h=52, w<=204; cap 256
  // com a folga cobrindo o crescimento do foco) — o 640 unico decodificava um
  // wordmark inteiro para 52 px de altura. Ver tests/artemenor.c.
  t = logo[0] ? tex_obter_larg(logo, EST_CARD_W - 36.0f) : 0;
  if (t) {
    float ap = tex_aspecto(logo), w, h, fr, fg, fb;
    int recorte;
    if (ap <= 0.0f) ap = 3.0f;
    h = 64.0f; w = h * ap;
    if (w > EST_CARD_W - 36.0f) { w = EST_CARD_W - 36.0f; h = w / ap; }
    recorte = tex_cor_fundo(logo, &fr, &fg, &fb) != 1;
    { float k = r.w / EST_CARD_W;
      GfxRect rl = { r.x + (r.w - w * k) * 0.5f,
                     r.y + (r.h - h * k) * 0.38f, w * k, h * k };
      gfx_tex_aspect_atual = 0.0f;
      // Logo recortado sempre branco; logo com fundo proprio fica como veio.
      if (recorte) {
        float tom = 0.93f;
        gfx_rect(rl, t, GFX_MARCA, 0, 0, 0, 0.0f, tom, tom, tom, a);
      } else {
        gfx_rect(rl, t, GFX_ARTE, 0, 0, 0, 8.0f / h, 1, 1, 1, a);
      } }
  } else {
    int c = f > 0.5f ? 245 : 208;
    TxtLinha ln = txt_linha_corta(TXT_ILHA_NOME, extras_estudio_nome(i),
                                  c, c, 220, 255,
                                  EST_CARD_W - 28.0f);
    txt_desenhar_alpha(ln, r.x + (r.w - ln.w) * 0.5f,
                       r.y + (r.h - ln.h) * 0.5f, a * 0.95f);
  }
  if (t) {
    TxtLinha name=txt_linha_corta(TXT_ILHA_NOME,extras_estudio_nome(i),235,238,245,255,r.w-32);
    txt_desenhar_alpha(name,r.x+(r.w-name.w)*.5f,r.y+r.h-46,a);
  }
}

// "1999–2003" (ou so "1999") a partir dos anos das partes; "" sem ano nenhum.
static void anosColecao(char *buf, size_t tam) {
  int n = extras_n_colecao(), i, lo = 0, hi = 0;
  for (i = 0; i < n; i++) {
    int v = atoi(extras_colecao_ano(i));
    if (v <= 0) continue;
    if (!lo || v < lo) lo = v;
    if (v > hi) hi = v;
  }
  if (!lo) buf[0] = 0;
  else if (lo == hi) snprintf(buf, tam, "%d", lo);
  else snprintf(buf, tam, "%d\xe2\x80\x93%d", lo, hi);
}

// "3 filmes  ·  1999–2003". "filmes" ja existe na tabela de idiomas.
static void metaColecao(char *buf, size_t tam) {
  char anos[16];
  anosColecao(anos, sizeof anos);
  snprintf(buf, tam, "%d %s%s%s", extras_n_colecao(), i18n("filmes"),
           anos[0] ? "  \xc2\xb7  " : "", anos);
}

// Parte da colecao que e o titulo aberto, ou -1.
static int parteAtualColecao(void) {
  const CatItem *ci = cat_item(idx);
  int n = extras_n_colecao(), i;
  if (!ci || ci->tmdb <= 0) return -1;
  for (i = 0; i < n; i++)
    if (extras_colecao_tmdb(i) == ci->tmdb) return i;
  return -1;
}

// Cartaz com canto do app, esqueleto enquanto baixa e placa neutra sem arte.
static void cartazColecao(GfxRect r, const char *po, float a) {
  GLuint t = po[0] ? tex_obter_larg(po, r.w) : 0;
  float raio = raioCartaz(r.w, r.h);
  if (t) {
    gfx_tex_aspect_atual = tex_aspecto(po);
    gfx_rect(r, t, GFX_CARD, 1.0f, 0, 0, raio, 0, 0, 0, a);
    gfx_tex_aspect_atual = 0.0f;
  } else if (po[0] && !tex_falhou(po)) {
    gfx_esqueleto(r, raio, 0.133f, 0.133f, 0.133f, a);
  } else {
    gfx_cor(r, raio, 0.133f, 0.133f, 0.133f, a);
  }
}

// MINI CARD DA COLECAO (#194, 2a volta). Era uma lista de nomes soltos; o dono
// pediu "em forma de mini card com artwork", diferente da fileira de
// recomendados. Um cartao so: o BACKDROP da colecao no fundo (veu de leitura a
// esquerda assado no GFX_VITRINE), o nome e "N filmes · anos" a esquerda e os
// cartazes das primeiras partes em ESCADA a direita. Sem backdrop, a escada
// sozinha sobre a superficie neutra ja diz "isto e uma saga". O foco e o da
// miniatura de trailer (anel na cor de realce) ou o contorno do vidro.
// GLASS UI (mockup "Detalhe", "Coleção"): bloco .gl de 300 com a arte da
// colecao por baixo de um veu que escurece a esquerda (110deg, 92% ate 35%),
// o nome em 40/800, a meta a 60%, a pilula "Ver coleção" e dois cartazes de
// 130x195 em leque a direita. Foco: a pilula vira o botao no acento (o OK
// abre a lista da saga) e o bloco sobe um degrau, sem anel.
// Music section opens the album as a modal that grows out of this card.
static GfxRect musicaOrigem;
static void musAbrir(void) {
  static MusAlbum al;
  const CatItem *ci = cat_item(idx);
  if (!ci || musEstadoAtual(&al) != MUS_PRONTO) return;
  float scale=gfx_escala();
  musicaui_origem((GfxRect){musicaOrigem.x*scale,musicaOrigem.y*scale,musicaOrigem.w*scale,musicaOrigem.h*scale});
  musicaui_abrir(&al, ci->imdb, ci->titulo, atoi(ci->meta), musTemp());
}

// MUSICAS: estado de "guardada" lido do arquivo uma vez por (titulo,temp) e
// o QR gerado uma vez por URL; o quadro so desenha.
static void desenhaMusicas(float x, float y, float f, float a) {
  static MusAlbum al;
  if (musEstadoAtual(&al) != MUS_PRONTO) return;
  GfxRect r = {x,y,MUS_W,MUS_H};
  musicaOrigem=r;
  GLuint capa=tex_obter_larg(al.capa,MUS_CAPA);
  GLuint ambiente=musicaui_ambiente(al.capa);
  if (ajustes_vidro()) cartaoVidro(r,0,a);
  gfx_cor(r,24.0f/MUS_H,.04f,.05f,.07f,a);
  if (ambiente) gfx_rect(r,ambiente,GFX_ARTE,0,0,0,24.0f/MUS_H,0,0,0,a*(ajustes_vidro() ? .9f : 1));
  gfx_anel(r,24.0f/MUS_H,1,1,1,1,.09f*a);
  gfx_rect((GfxRect){x+19,y+40,MUS_CAPA+26,MUS_CAPA+26},0,GFX_SOMBRA,.3f,0,0,.08f,0,0,0,.65f*a);
  if (capa) gfx_rect((GfxRect){x+28,y+46,MUS_CAPA,MUS_CAPA},capa,GFX_ARTE,0,0,0,12.0f/MUS_CAPA,0,0,0,a);
  float tx = x+MUS_CAPA+60, tw = MUS_W-MUS_CAPA-92;
  char kick[128], faixas[48];
  snprintf(faixas,sizeof faixas,i18n("%d faixas"),al.n);
  snprintf(kick,sizeof kick,"%s · %s",i18n("Trilha sonora original"),faixas);
  TxtLinha l = txt_linha_corta(TXT_G20M,kick,220,224,232,255,tw);
  txt_desenhar_alpha(l,tx,y+28,a);
  txt_bloco_corta(TXT_TITULO3,al.titulo,243,242,239,tx,y+64,tw,46,a,2);
  l = txt_linha_corta(TXT_G22M,al.artista,220,224,232,255,tw);
  txt_desenhar_alpha(l,tx,y+164,a);
  GfxRect pil = {tx,y+MUS_H-80,botao_largura(i18n("Abrir álbum"),"aj_audio-lines",0),52};
  botao_pilula_sem_aro(pil,i18n("Abrir álbum"),"aj_audio-lines",f,0,0,a);
}

static void desenhaColecao(float x, float y, float f, float a) {
  GfxRect r = { x, y, COL_CARD_W, COL_CARD_H };
  float raio = COL_CARD_RAIO / COL_CARD_H;
  const char *fundo = extras_colecao_fundo();
  GLuint t = fundo[0] ? tex_obter_larg(fundo, COL_CARD_W) : 0;
  int n = extras_n_colecao(), k, nCapas;
  float capaX = x + COL_CARD_W - COL_CARD_PAD - COL_CAPA_W, textoW;

  // Anel so com "Foco no cartaz" ligado (focoprof.h); vidro usa o cartao de
  // vidro como anel, por cima da arte, logo abaixo.
  if (!ajustes_vidro()) foco_anel(r, raio, f, a);
  // Match the other B2 cards: tint, rim and top light over the shared backdrop.
  else cartaoVidro(r, 0, a);
  if (t) {
    gfx_tex_aspect_atual = tex_aspecto(fundo);
    // Glass: art at 0.8 so the shared backdrop shows through it.
    gfx_rect(r, t, GFX_VITRINE, 1.0f, 0.5f, 0.0f, raio, 0.30f, 0, 0,
             ajustes_vidro() ? a * 0.8f : a);
    gfx_tex_aspect_atual = 0.0f;
  } else {
    if (!ajustes_vidro()) moldura(r, COL_CARD_RAIO, a);
    if (fundo[0] && !tex_falhou(fundo)) gfx_esqueleto(r, raio, 0.12f, 0.12f, 0.13f, a * 0.6f);
  }
  if (ajustes_vidro()) foco_anel(r, raio, f, a);

  // Escada: de tras para a frente, para a primeira parte ficar por cima.
  nCapas = n < 3 ? n : 3;
  for (k = nCapas - 1; k >= 0; k--) {
    float esc = 1.0f - 0.10f * (float)k;
    float w = COL_CAPA_W * esc, h = COL_CAPA_H * esc;
    GfxRect c = { capaX - COL_CAPA_DX * (float)k + (COL_CAPA_W - w),
                  y + (COL_CARD_H - h) * 0.5f, w, h };
    GfxRect sombra = { c.x - 3.0f, c.y - 3.0f, c.w + 6.0f, c.h + 6.0f };
    gfx_cor(sombra, raioCartaz(sombra.w, sombra.h), 0, 0, 0, a * 0.45f);
    cartazColecao(c, extras_colecao_poster(k), a * (1.0f - 0.18f * (float)k));
  }

  // Texto a esquerda, centrado na vertical do cartao.
  textoW = capaX - COL_CAPA_DX * (float)(nCapas > 1 ? nCapas - 1 : 0)
         - 28.0f - (x + COL_CARD_PAD);
  { char meta[64];
    TxtLinha lm;
    float yt = y + COL_CARD_PAD + 6.0f;
    metaColecao(meta, sizeof meta);
    lm = txt_linha_corta(TXT_DET_META2, meta, 205, 210, 220, 255, textoW);
    { float h = txt_bloco_corta(TXT_TITULO3, extras_colecao_nome(),
                                250, 251, 255, x + COL_CARD_PAD, yt, textoW,
                                52.0f, a, 2);
      txt_desenhar_alpha(lm, x + COL_CARD_PAD, yt + h + 14.0f, a * 0.95f); } }

  // PILULA "Ver coleção" (mockup Glass UI "Detalhe"): em repouso um vidro
  // neutro, em foco o botao no ACENTO com a tinta de foco — o sinal de foco que
  // existe com o anel ligado ou desligado, e o que diz que o OK abre a saga.
  { float ar, ag, ab, pf = f < 0.0f ? 0.0f : (f > 1.0f ? 1.0f : f);
    TxtLinha lr = txt_linha(TXT_DET_META2, i18n("Ver coleção"), 255, 255, 255, 255);
    GfxRect pil = { x + COL_CARD_PAD, y + COL_CARD_H - COL_CARD_PAD - 48.0f,
                    lr.w + 52.0f, 48.0f };
    float tin = (float)ajustes_tinta_foco() / 255.0f;
    ajustes_acento(&ar, &ag, &ab);
    gfx_cor(pil, 0.5f, 1.0f, 1.0f, 1.0f, 0.14f * (1.0f - pf) * a);
    if (pf > 0.01f) gfx_cor(pil, 0.5f, ar, ag, ab, pf * a);
    txt_desenhar_tom(lr, pil.x + 26.0f, pil.y + (pil.h - lr.h) * 0.5f, anim_mistura(.922f, tin, pf),
                     anim_mistura(.933f, tin, pf), anim_mistura(.961f, tin, pf), a); }
}


// TELA DE LISTA DA COLECAO. A saga inteira, na ordem de lancamento (extras ja
// ordena), uma parte por linha: cartaz, titulo, ano e nota, e a sinopse curta.
// A parte que e o titulo aberto leva "Você está aqui". Fundo = o backdrop da
// colecao dissolvido no fundo da pagina (o mesmo GFX_VITRINE do destaque da
// home, numa passada so), a coluna da esquerda apresenta a colecao.
static void abrirListaColecao(void) {
  int atual = parteAtualColecao();
  if (extras_n_colecao() < 1) return;
  colListaAberta = 1;
#ifdef NV_TOUCH_UI
  toquerol_limpar(&toqueColecao);
#endif
  colListaFoco = atual >= 0 ? atual : 0;
  { float passo = COLL_LIN_H + COLL_LIN_GAP;
    float alvo = (float)colListaFoco * passo - (NV_TELA_H * 0.35f - colecaoTopo());
    colListaScroll = alvo > 0.0f ? alvo : 0.0f;
    colListaVel = 0.0f; }
}

// O OK numa parte da saga (toque curto). A parte traz so o id do TMDB: o
// caminho e o mesmo do credito de um ator. OK na parte que ja esta aberta so
// fecha a lista.
static void abrirParteColecao(void) {
  long t = extras_colecao_tmdb(colListaFoco);
  if (colListaFoco != parteAtualColecao() && t > 0)
    desc_pedir_titulo_tmdb(t, "movie");
  colListaAberta = 0;
}

static void eventoListaColecao(const SDL_Event *e) {
  int n = extras_n_colecao(), k;
  if (cbAtivo() && cbListaTecla(e)) return;
  if (e->type != SDL_KEYDOWN) return;
  k = e->key.keysym.sym;
  if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE ||
      e->key.keysym.scancode == NV_SCANCODE_BACK) { colListaAberta = 0; return; }
  // A lista e vertical: ESQUERDA nao tinha uso e agora pede a barra lateral
  // por cima, como a borda de qualquer fileira da pagina (dono, 03/10).
  if (k == SDLK_LEFT) { pediuMenu = 1; return; }
  if (k == SDLK_DOWN && colListaFoco + 1 < n) colListaFoco++;
  else if (k == SDLK_UP) { if (colListaFoco > 0) colListaFoco--; else pediuRelogio = 1; }
  else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) abrirParteColecao();
}

static void desenhaListaColecao(float a) {
  GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
  const char *fundo = extras_colecao_fundo();
  GLuint tf = fundo[0] ? tex_obter(fundo) : 0;
  int n = extras_n_colecao(), atual = parteAtualColecao(), i;
  GfxRect areaLista = colecaoListaRect();
  float lx = areaLista.x, lw = areaLista.w;
  float passo = COLL_LIN_H + COLL_LIN_GAP;

  // FUNDO DA LISTA: SEMPRE Frost ou arte borrada, nunca a arte crua ("em
  // colecoes deixa o fundo sempre frost ou blur, ta feio assim", 04/10/2026).
  // Ajustes > Fundo = Frost fica Frost; qualquer outro vira a arte borrada da
  // colecao (fundo.c: a arte desfocada), e sem a arte ainda cai no Frost.
  { int modo = fundo_modo() == FUNDO_FROST ? FUNDO_FROST : FUNDO_BORRADA;
    if (modo == FUNDO_BORRADA && (!fundo[0] || !tf))
      modo = FUNDO_FROST;
    gfx_cor(tela, 0.0f, NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B, a);
    fundo_desenhar_modo(modo, tela, 0.0f, fundo, a);
  }

  // --- coluna da colecao --------------------------------------------------
  { const char *capa = extras_colecao_capa();
    GfxRect rc = { NV_DETP_X, COLL_TOPO, 240.0f, 360.0f };
    float y, tx = NV_DETP_X, tw = COLL_ESQ_W;
    if (detalheRetrato()) {
      rc.w = COLL_PO_W; rc.h = COLL_PO_H;
      tx += rc.w + 32.0f; tw = NV_TELA_W - NV_DETP_X - tx;
    }
    char meta[64];
    if (!capa[0]) capa = extras_colecao_poster(0);
    cartazColecao(rc, capa, a);
    y = rc.y + rc.h + 30.0f;
    if (detalheRetrato()) y = COLL_TOPO;
    y += txt_bloco_corta(TXT_TITULO3, extras_colecao_nome(), 250, 251, 255,
                         tx, y, tw, 56.0f, a, 3) + 10.0f;
    metaColecao(meta, sizeof meta);
    { TxtLinha lm = txt_linha_corta(TXT_DET_META2, meta, 175, 180, 190, 255, tw);
      txt_desenhar_alpha(lm, tx, y, a);
      y += lm.h + 20.0f; }
    if (extras_colecao_sinopse()[0])
      txt_bloco_corta(TXT_DET_META2, extras_colecao_sinopse(), 190, 195, 205,
                      tx, y, tw, 32.0f, a * 0.9f, detalheRetrato() ? 3 : 7);
  }

  // --- partes -----------------------------------------------------------
#ifdef NV_TOUCH_UI
  { float area = areaLista.h;
    toquerol_vincular(&toqueColecao, areaLista, gfx_escala(),
                     0, n * passo - area, 1, &colListaScroll);
    ponteiro_rolagem(toqueColecaoRolar);
    gfx_recorte(lx, areaLista.y, lw, area); }
#endif
  for (i = 0; i < n; i++) {
    float ly = colecaoTopo() + (float)i * passo - colListaScroll;
    GfxRect lin = { lx, ly, lw, COLL_LIN_H };
    int foc = (i == colListaFoco);
    float f = foco_vivo(&colListaFoco, i, foc);
    float tx = lx + 13.0f + COLL_PO_W + 32.0f, tw = lx + lw - 32.0f - tx, ty;
    if (ly + COLL_LIN_H < 0.0f || ly > NV_TELA_H) continue;
#ifdef NV_TOUCH_UI
    ponteiro_alvo_faixa(lx, ly, lw, COLL_LIN_H, colecaoTopo(), NV_TELA_H - 60,
                       toqueColecaoFocar, NULL, i, 0);
#endif
    if (f < 1) moldura(lin, 20.0f, a * 0.55f * (1 - f));
    if (f > 0) plrui_linha_foco(lin, 20.0f, a * f);   // a mesma linha em foco dos Ajustes/Agenda
    { GfxRect rp = { lx + 13.0f, ly + (COLL_LIN_H - COLL_PO_H) * 0.5f,
                     COLL_PO_W, COLL_PO_H };
      if (foc) { colFocoRect = rp; snprintf(colFocoArte, sizeof colFocoArte, "%s", extras_colecao_poster(i)); }
      cartazColecao(rp, extras_colecao_poster(i), a); }
    ty = ly + 30.0f;
    { float c = (232 + 23 * f) / 255;
      float wSelo = 0.0f;
      TxtLinha lsel = { 0 };
      if (i == atual) {
        lsel = txt_linha(TXT_CAPTION2, "Você está aqui", 0, 0, 0, 255);
        wSelo = lsel.w + 28.0f + 16.0f;
      }
      { TxtLinha lt = txt_linha_corta(TXT_ROW_TITULO, extras_colecao_titulo(i),
                                      255, 255, 255, 255, tw - wSelo);
        txt_desenhar_tom(lt, tx, ty, c, c, c, a);
        if (i == atual) {
          float ar, ag, ab;
          int tin;
          GfxRect pil = { tx + lt.w + 16.0f, ty + (lt.h - 36.0f) * 0.5f,
                          lsel.w + 28.0f, 36.0f };
          ajustes_acento(&ar, &ag, &ab);
          tin = ajustes_tinta_foco();
          gfx_cor(pil, 0.5f, ar, ag, ab, a);
          lsel = txt_linha(TXT_CAPTION2, "Você está aqui", tin, tin, tin, 255);
          txt_desenhar_alpha(lsel, pil.x + 14.0f, pil.y + (pil.h - lsel.h) * 0.5f, a);
        }
        ty += lt.h + 12.0f; } }
    // Ano e nota do TMDB na mesma linha, a estrela no amarelo das notas.
    { const char *ano = extras_colecao_ano(i);
      int nota = extras_colecao_nota(i);
      float mx = tx;
      if (ano[0]) {
        TxtLinha la = txt_linha(TXT_DET_META2, ano, 175, 180, 190, 255);
        txt_desenhar_alpha(la, mx, ty, a);
        mx += la.w + 22.0f;
      }
      if (nota > 0) {
        char nb[8];
        GfxRect ic = { mx, ty + 3.0f, 22.0f, 22.0f };
        TxtLinha ln;
        snprintf(nb, sizeof nb, idioma_ponto_decimal(ajustes_idioma()) ? "%d.%d" : "%d,%d", nota / 10, nota % 10);
        ln = txt_linha(TXT_DET_META2, nb, 175, 180, 190, 255);
        gfx_icone(ic, "aj_star", 0.96f, 0.77f, 0.09f, a);
        txt_desenhar_alpha(ln, mx + 30.0f, ty, a);
      }
      ty += 40.0f; }
    if (extras_colecao_sinopse_parte(i)[0])
      txt_bloco_corta(TXT_DET_META2, extras_colecao_sinopse_parte(i),
                      foc ? 205 : 170, foc ? 210 : 175, foc ? 220 : 185,
                      tx, ty, tw, 31.0f, a, 3);
  }
#ifdef NV_TOUCH_UI
  gfx_sem_recorte();
#endif
}

// Aba "Comentarios": /comments/likes do Trakt, os mais curtidos primeiro. Uma
// linha com o usuario e as curtidas, e o texto quebrado embaixo.
// Comentarios em CARTOES lado a lado, com a mesma moldura dos cartoes de nota,
// para nao ficarem como texto solto no meio de uma tela feita de componentes.
// Cartao de comentario NO FORMATO DA REFERENCIA. MEDIDO na TCL: 722x466, vao
// de 25, canto ~20. O que havia aqui era 560x240 com o nome e as curtidas na
// MESMA linha — o cartao cabia tres linhas de texto e cortava o resto, e a nota
// de quem comentou nao aparecia.
//
// A referencia separa em tres blocos, e a ordem importa: NOME sozinho no topo,
// TEXTO no meio ocupando o que sobra, e um rodape "10/10  17 curtidas" colado
// na base. Ler o nome, decidir se interessa e so entao ler — nessa ordem.
// Cabecalho da secao, como na referencia: o WORDMARK do trakt, "Comentários" ao
// lado, "Avaliações do Trakt" abaixo, e o seletor "Série | Episódio".
//
// Nada disto existia — os cartoes apareciam soltos, sem dizer de onde vinham
// nem que havia dois conjuntos. O seletor nao e enfeite: comentario de EPISODIO
// e outra consulta no Trakt, e sem ele metade do conteudo era inalcancavel.
#define COM_PILL_H    64.0f
#define COM_PILL_PAD  34.0f
// Altura do cabecalho, medida do mesmo jeito que cabecalhoComentarios a
// percorre: 46 do titulo + 44 do subtitulo + as pilulas (so em serie) + 28 de
// respiro. Vem de uma funcao e nao de uma constante justamente porque a de
// filme e menor — cravar um numero so faria uma das duas ficar errada.
// BASE DA ABA ATIVA na serie: o y ABSOLUTO onde o conteudo do slot de
// SEC_ELENCO termina.
//
// Existe porque esse slot desenha coisas de alturas MUITO diferentes conforme a
// aba: o elenco tem ~230, mas "Mais como este" tem cartaz de 318 mais o rotulo.
// A secao do Trakt era empilhada a partir da altura do ELENCO sempre, entao ao
// escolher "Recomendações" os cartazes desciam por cima dela. Nao da para usar
// uma altura so: usar a maior afastaria o Trakt do elenco sem motivo, e usar a
// menor e o defeito que o dono viu.
static float baseDaAbaAtiva(void) {
  // Elenco e desenhado no proprio epElencoY(); as outras abas em EL_Y + 40
  // (o `yAba` de desenhaSecao). Sao dois pontos de partida diferentes.
  switch (abaIdDe(abaInfo)) {
    case ABA_RELACIONADOS:
      return epElencoY() + 40.0f + REL_CARD_H + 12.0f
           + NV_DETP_EL_LINHA * 2.0f;          // titulo + ano sob o cartaz
    case ABA_AVALIACOES:
      if (ehSerie() && extras_n_temporadas() > 0)
        return epElencoY() + 40.0f + RAT_TEMP_H + 18.0f + RAT_PIL_H;
      return epElencoY() + 40.0f + AVAL_CARD_H;
    case ABA_COLECAO:
      return epElencoY() + 40.0f + COL_CARD_H;
    default:
      return epElencoY() + NV_DETP_EL_AVATAR + NV_DETP_EL_NOME_DY
           + NV_DETP_EL_PAPEL_DY + NV_DETP_EL_LINHA * 2.0f;
  }
}

static float alturaCabComentarios(void) { return 48; }

// Rotulos do seletor, em escopo de arquivo: a contagem de colunas e a largura
// de item precisam deles fora do desenho.
static const char *COM_ROT[2] = { "Série", "Episódio" };
// A pilula do episodio DIZ qual episodio: "Episódio · T1E3". Sem isso a pessoa
// nao tem como saber que os cartoes seguem o episodio em foco na fileira la de
// cima (pedido do dono, #78). O texto ja sai traduzido pedaco a pedaco porque
// a linha montada nao esta na tabela de idioma.
static const char *rotuloPilulaCom(int k) {
  static char buf[64];
  int t = 0, ep = 0;
  if (k != 1) return COM_ROT[0];
  if (episodioDosComentarios(&t, &ep) && t > 0 && ep > 0) {
    char te[24];
    snprintf(te, sizeof te, i18n("T%dE%d"), t, ep);
    snprintf(buf, sizeof buf, "%s  \xc2\xb7  %s", i18n(COM_ROT[1]), te);
    return buf;
  }
  return COM_ROT[1];
}

// A fileira de comentarios tem DUAS naturezas em sequencia: as pilulas do
// seletor (so em serie) e, depois delas, os CARTOES.
//
// Os cartoes precisavam virar colunas: eles eram desenhados tres e ponto, sem
// foco, entao os outros cinco que o Trakt manda (EX_COMENT_MAX = 8) eram
// inalcancaveis — foi o "nao tava dando pra navegar nos comentarios".
static int nPilulasCom(void) { return 0; }
static int nCartoesCom(void) {
  int n = (ehSerie() && comentEp) ? extras_n_comentarios_ep()
                                 : extras_n_comentarios();
  return n > EX_COMENT_MAX ? EX_COMENT_MAX : n;
}

static int lowerFeed(void) {
  const CatItem *ci=cat_item(idx);
  if (ehSerie() && comentEp) return 1;
  return ci && extras_comentarios_ep_do(ci->imdb,0,0) && extras_n_comentarios_ep()>0;
}
static int lowerCount(void) { return lowerFeed() ? extras_n_comentarios_ep() : nCartoesCom(); }

static float larguraPilulaCom(const char *rot) {
  TxtLinha l = txt_linha(TXT_PLR_CORPO, rot, 255, 255, 255, 255);
  return l.w + COM_PILL_PAD * 2;
}

// Desenha o cabecalho e devolve o Y onde os CARTOES comecam.
static float cabecalhoComentarios(float x, float y, float a) {
  char caps[160]; idioma_maiusc_em(ajustes_idioma(),caps,sizeof caps,i18n("O que estão dizendo"));
  txt_tracking(TXT_G20M,caps,243,242,239,x,y,a*.6f,3.6f);
  return y+48;
  float yy = y;
  // O cabecalho .dh do mockup: "O que estão dizendo" em 34/700, o complemento
  // "avaliações no Trakt" a 45% e a contagem a direita a 40%. Era o wordmark
  // do Trakt com o subtitulo embaixo — dois titulos para uma coisa so.
  { int daSerie = !(ehSerie() && comentEp);
    int n = daSerie ? extras_n_comentarios() : extras_n_comentarios_ep();
    TxtLinha lc = txt_linha(TXT_LOG_T34, i18n("O que estão dizendo"), 243, 242, 239, 255);
    TxtLinha ls = txt_linha(TXT_G18R, i18n("avaliações no Trakt"), 243, 242, 239, 115);
    float base = yy + NV_DETF_CAB_H, yl = base - (float)lc.h;
    txt_desenhar_alpha(lc, x, yl, a);
    txt_desenhar_alpha(ls, x + (float)lc.w + 16.0f, yl + (float)lc.h - (float)ls.h - 4.0f, a);
    if (n > 0) {
      char b[12]; snprintf(b, sizeof b, "%d", n);
      { TxtLinha ln = txt_linha(TXT_ILHA_NUM, b, 243, 242, 239, 102);
        txt_desenhar_alpha(ln, NV_TELA_W - NV_DETP_X - (float)ln.w,
                           yl + (float)lc.h - (float)ln.h - 4.0f, a); } }
    yy = base + NV_DETF_CAB_GAP; }

  // As duas pilulas. Em FILME so existe a da serie — nao ha episodio —, entao a
  // fileira inteira some em vez de mostrar um controle morto.
  if (ehSerie()) {
    float px = x;
    int k;
    int fileira = SEC_COMENTARIOS;
    for (k = 0; k < 2; k++) {
      float w = larguraPilulaCom(rotuloPilulaCom(k));
      GfxRect r = { px, yy, w, COM_PILL_H };
      // MEDIDO na referencia: a pilula ESCOLHIDA e BRANCA com texto escuro, e a
      // outra e #2D2D2D com texto branco. E o oposto das pilulas de temporada,
      // onde a escolhida continua escura e so o texto embranquece — sao dois
      // componentes com regras proprias, e eu tinha aplicado a regra errada
      // aqui.
      //
      // Por isso o FOCO nao pode ser a inversao: a inversao ja e o estado
      // "escolhida". Fica o anel branco, que e a outra linguagem de foco do app
      // e nao colide com nada.
      float f = k < N_ITENS ? animFoco[fileira][k] : 0.0f;
      int sel = (comentEp == k);
      // FOCO: anel branco na pilula ESCURA, CRESCIMENTO na pilula branca.
      //
      // Anel branco em volta de preenchimento branco deixa uma folga escura
      // entre os dois, e essa folga e o "halo estranho" — dois brancos
      // separados por uma linha preta, que nao le como foco nem como selecao.
      // Na pilula ja invertida o foco se marca pelo TAMANHO, que e a mesma
      // linguagem medida nos botoes circulares do heroi.
      //
      // REVISTO em 16/09/2026 (regra de NV_COR_FOCO, layout.h): o FOCO e a
      // pilula preenchida na cor de realce com texto escuro, sem anel. A
      // pilula ESCOLHIDA sem foco marca-se pela borda #6e6e6e (3,9:1 sobre
      // o fundo) — "onde voce esta" e "onde esta o foco" sao
      // duas coisas, e branco e so a segunda. Antes a escolhida era branca e
      // a focada tinha anel; com o foco tambem branco seriam dois brancos.
      // CORRIGIDO em 16/09/2026, o dono olhando a captura: "aqui tem que ser
      // fill quando selecionado e nao o contorno". A escolhida-sem-foco era
      // contorno #6e6e6e, e contorno e justamente o que a regra proibe.
      //
      // Os TRES estados viraram tres PREENCHIMENTOS da mesma familia, como a
      // barra de abas da Biblioteca: realce cheio na focada, realce a 60% na
      // escolhida em repouso, #2D2D2D na que nao e nenhuma das duas. Sao tres
      // degraus de brilho bem separados, e nenhum deles e um anel.
      { float cresce = 1.0f + 0.07f * f;
        float dw = r.w * (cresce - 1.0f), dh = r.h * (cresce - 1.0f);
        GfxRect rc = { r.x - dw * 0.5f, r.y - dh * 0.5f, r.w + dw, r.h + dh };
        float lum = 0.176f;                     // #2D2D2D
        foco_anel(rc, NV_RAIO_PILL, f, a);      // so com "Foco no cartaz" ligado
        if (ajustes_vidro()) {
          if (sel) gfx_vidro_painel_acento(rc, NV_RAIO_PILL, 0.5f, a);
          else gfx_vidro_painel(rc, NV_RAIO_PILL, 0.4f, a);
          gfx_vidro_pilula_cheia(rc, NV_RAIO_PILL, f, a);
        } else {
        gfx_cor(rc, NV_RAIO_PILL, lum, lum, lum, a);
        if (f > 0.01f) { float ar, ag, ab; ajustes_acento(&ar, &ag, &ab);
                         gfx_cor(rc, NV_RAIO_PILL, ar, ag, ab, f * a); }
        else if (sel) { float ar, ag, ab; ajustes_acento(&ar, &ag, &ab);
                        gfx_cor(rc, NV_RAIO_PILL, ar * 0.6f, ag * 0.6f,
                                ab * 0.6f, a); }
        }
        r = rc; }
      // A TINTA DO TEXTO E CALCULADA, nao cravada: a cor de realce e escolha
      // da pessoa nos Ajustes, e com um realce escuro o preto sobre os 60%
      // dele seria o mesmo defeito de contraste ao contrario. Luminancia
      // Rec.709 da superficie que o texto vai pisar, em DEGRAU no meio da
      // mola (f > 0.5) porque a linha ja rasterizada nao muda de cor.
      { float ar, ag, ab, ls; int cor;
        ajustes_acento(&ar, &ag, &ab);
        if (f > 0.5f)   ls = 0.2126f*ar + 0.7152f*ag + 0.0722f*ab;
        else if (sel)   ls = (0.2126f*ar + 0.7152f*ag + 0.0722f*ab) * 0.6f;
        else            ls = 0.176f;
        cor = (ls > 0.55f) ? 17 : 255;
        if (f > 0.5f) cor = ajustes_tinta_foco();   // a tinta do acento (claros: escura)
        if (ajustes_vidro()) cor = f > 0.5f ? gfx_vidro_tinta(1.0f) : 255;   // so o foco e cheio
        { TxtLinha l = txt_linha(TXT_PLR_CORPO, rotuloPilulaCom(k), cor, cor, cor, 255);
          txt_peso(l, r.x + (r.w - l.w) * 0.5f, r.y + (r.h - l.h) * 0.5f, a, 0.5f); } }
      px += w + COM_PILL_GAP;
    }
    // O gesto (segurar OK) so aparece na ilha, na primeira vez (COM_DICA_CHAVE).
    yy += COM_PILL_H + 28.0f;
  }
  return yy;
}

static void desenhaComentarios(float x, float y, float a) {
  int daSerie = !(ehSerie() && comentEp);
  int n = nCartoesCom();
  int i;
  y = cabecalhoComentarios(x, y, a);
  // Carregando e "nao ha" sao a MESMA lista vazia; sem separar os dois o
  // episodio parecia nunca ter comentario nenhum.
  if (n == 0) {
    const char *msg = (!daSerie && extras_comentarios_ep_carregando())
                    ? "Carregando comentários…"
                    : "Nenhum comentário ainda.";
    TxtLinha l = txt_linha(TXT_DET_META2, msg, 150, 154, 163, 255);
    txt_desenhar_alpha(l, x, y, a * 0.9f);
    return;
  }
  // TODOS os cartoes, nao tres: os outros que o Trakt manda ficavam
  // inalcancaveis. Quem limita o que aparece e o recorte lateral abaixo, e quem
  // traz os de fora da tela e a rolagem horizontal da fileira.
  for (i = 0; i <= n; i++) {
    float cx = x + i * (COM_CARD_W + COM_CARD_GAP) - scrollSec[SEC_COMENTARIOS];
    GfxRect card = { cx, y, COM_CARD_W, COM_CARD_H };
    int foc = (nivel >= 1 && foco.fileira == SEC_COMENTARIOS &&
               foco.coluna - nPilulasCom() == i);
    float px, larg;
    // Fora da tela dos dois lados: nem desenha. Sao ate 8 cartoes de 722 px, e
    // pintar os que ninguem ve custa preenchimento num aparelho onde ele e o
    // recurso escasso.
    if (cx > NV_TELA_W || cx + COM_CARD_W < 0.0f) continue;
    char rodape[64];
    px = cx + COM_PAD; larg = COM_CARD_W - COM_PAD * 2;
    // FOCO PREENCHIDO, NAO CONTORNADO. Era um anel na cor de realce em volta
    // do cartao; o dono mandou tirar o contorno daqui tambem. O cartao em foco
    // vira a superficie clara #F5F5F5 e as tres linhas de texto invertem —
    // mesma lingua do resto do app (folha de fontes, painel lateral, Agenda).
    //
    // A troca e em DEGRAU e nao interpolada: `txt_linha` guarda a linha ja
    // rasterizada na cor pedida, entao uma cor que varia por quadro seria uma
    // entrada nova de cache por quadro.
    float fc=i+nPilulasCom()<N_ITENS ? animFoco[SEC_COMENTARIOS][i+nPilulasCom()] : 0;
    GfxRect zoom=foco_zoom(card,fc);
    int group=!gfx_transformado();
    if (group) gfx_transformar(cx+COM_CARD_W*.5f,y+COM_CARD_H*.5f,zoom.w/card.w,0,0);
    moldura(card,20,a);
    plrui_linha_foco(card,20,fc*a);
    if (i==n) {
      gfx_icone((GfxRect){cx+COM_CARD_W*.5f-18,y+52,36,36},"aj_chevron-right",.9f,.92f,.96f,a);
      TxtLinha more=txt_linha(TXT_ILHA_NOME,i18n("Ver todos os comentários"),243,242,239,255);
      txt_desenhar_alpha(more,cx+(COM_CARD_W-more.w)*.5f,y+114,a);
      if (group) gfx_sem_transformar();
      continue;
    }
    int tintaEsc = 1;   // tinta escura sobre o foco (realce claro); 0 = clara
    // Vidro: o cartao em foco segue translucido (contorno no realce), entao o
    // texto NAO inverte; `focCor` e o "foco cheio" das cores abaixo.
    const int focCor = 0;
    if (0) {  float fr, fg, fb; tintaEsc = ajustes_acento_tinta(&fr, &fg, &fb) < 0.5f;
      gfx_cor(card, 20.0f / (COM_CARD_W < COM_CARD_H ? COM_CARD_W
                                                     : COM_CARD_H),
              fr, fg, fb, a); }

    // ETIQUETA DE IDIOMA ("EN") quando o comentario NAO esta no idioma da
    // interface: o texto e de uma pessoa e nao se traduz, mas a pessoa fica
    // sabendo por que ele esta em outra lingua. Os do idioma dela vem primeiro
    // (extras.c) e nao levam etiqueta.
    const char *lingCom = daSerie ? extras_comentario_lingua(i)
                                  : extras_comentario_ep_lingua(i);
    float larguraTag = 0.0f;
    if (lingCom[0]) {
      char tag[8]; size_t q;
      for (q = 0; q < sizeof tag - 1 && lingCom[q]; q++)
        tag[q] = (char)((lingCom[q] >= 'a' && lingCom[q] <= 'z') ? lingCom[q] - 32 : lingCom[q]);
      tag[q] = 0;
      { TxtLinha lt = txt_linha(TXT_CAPTION2, tag,
                                foc ? (tintaEsc ? 88 : 215) : 132, foc ? (tintaEsc ? 90 : 216) : 138,
                                foc ? (tintaEsc ? 96 : 222) : 150, 255);
        txt_desenhar_alpha(lt, px + larg - lt.w, y + COM_PAD + 6.0f, a * 0.9f);
        larguraTag = lt.w + 14.0f; }
    }
    { TxtLinha lu = txt_linha_corta(TXT_G22M,
                                    daSerie ? extras_comentario_usuario(i)
                                            : extras_comentario_ep_usuario(i),
                                    focCor ? (tintaEsc ? 17 : 255) : 238, focCor ? (tintaEsc ? 17 : 255) : 241,
                                    focCor ? (tintaEsc ? 20 : 255) : 248, 255, larg - larguraTag);
      txt_desenhar_alpha(lu,px+58,y+30,a);
      int rating=daSerie ? extras_comentario_nota(i) : extras_comentario_ep_nota(i);
      if (rating>0) { char score[24]; snprintf(score,sizeof score,"%d",rating);
        TxtLinha ls=txt_linha(TXT_G18R,score,243,242,239,140);
        float sx=cx+COM_CARD_W-26-ls.w;
        gfx_icone((GfxRect){sx-26,y+34,20,20},"aj_star",.8f,.82f,.86f,a);
        txt_desenhar_alpha(ls,sx,y+32,a); }
      GfxRect av={px,y+22,44,44}; gfx_cor(av,.5f,.62f,.83f,.78f,a);
      const char *user=daSerie ? extras_comentario_usuario(i) : extras_comentario_ep_usuario(i);
      char ini[12]; elencoMonograma(user,ini,sizeof ini);
      TxtLinha initial=txt_linha(TXT_G18M,ini,17,17,17,255);
      txt_desenhar_alpha(initial,av.x+(44-initial.w)*.5f,av.y+(44-initial.h)*.5f,a); }

    // O texto para ANTES do rodape: sem o teto de linhas ele passava por cima
    // das curtidas. 6 linhas de 30 terminam em 246; o rodape comeca em 288.
    if (comOculto(i)) {
      for (int k=0; k<3; k++) gfx_cor((GfxRect){px,y+96+k*30,larg-k*60,14},.5f,.25f,.27f,.29f,a);
      txt_desenhar_alpha(txt_linha(TXT_CAPTION2,"Contém spoiler · OK para ler",200,203,210,255),px,y+176,a);
    } else {
      const char *text=daSerie ? extras_comentario_texto(i) : extras_comentario_ep_texto(i);
      txt_addon_previa(TXT_G22M,text,px,y+84,larg,195,a*.95f,0.0f,NV_TELA_H);
    }

    { int nota = daSerie ? extras_comentario_nota(i)
                         : extras_comentario_ep_nota(i);
      int cur  = daSerie ? extras_comentario_curtidas(i)
                         : extras_comentario_ep_curtidas(i);
      if (nota > 0)
        snprintf(rodape, sizeof rodape, i18n("%d/10   %d curtidas"), nota, cur);
      else
        snprintf(rodape, sizeof rodape, i18n("%d curtidas"), cur);
      { TxtLinha lr = txt_linha(TXT_CAPTION2, rodape,
                                foc ? (tintaEsc ? 88 : 215) : 132, foc ? (tintaEsc ? 90 : 216) : 138,
                                foc ? (tintaEsc ? 96 : 222) : 150, 255);
        (void)lr; } }
    if (group) gfx_sem_transformar();
  }
}

// --- AS DUAS SECOES SOB DEMANDA ---------------------------------------------
//
// A CHAMADA: o que a secao mostra antes de alguem entrar nela. Tres linhas na
// MESMA tipografia e nos MESMOS vaos que o cabecalho dos dois modulos usa
// (TXT_HEADLINE, depois TXT_DET_META2), para o titulo nao dar um pulo quando o
// painel de verdade nascer por cima dela — so o corpo aparece embaixo.
//
// A terceira linha diz o CUSTO. Nao e desculpa tecnica vazada para a tela: e a
// resposta a pergunta que o desenho levanta sozinho ("por que isto esta vazio
// se tudo o mais ja carregou?"). O mesmo que a secao de comentarios responde
// com o seletor "Série | Episódio", que tambem so busca quando escolhido.
static float desenhaChamada(float x, float y, const char *titulo,
                            const char *fonte, const char *custo, float a) {
  // No Glass UI o titulo e o do cabecalho de secao (34/700) e as duas linhas
  // de apoio em 18 a 55% e 40%.
  TxtLinha lt = txt_linha(TXT_LOG_T34, i18n(titulo), 243, 242, 239, 255);
  TxtLinha lf = txt_linha_corta(TXT_G18R, i18n(fonte), 243, 242, 239, 140,
                                NV_TELA_W - NV_DETP_X * 2);
  TxtLinha lc = txt_linha_corta(TXT_G18R, i18n(custo), 243, 242, 239, 102,
                                NV_TELA_W - NV_DETP_X * 2);
  txt_desenhar_alpha(lt, x, y, a);
  txt_desenhar_alpha(lf, x, y + lt.h + 6.0f, a * 0.95f);
  txt_desenhar_alpha(lc, x, y + lt.h + 6.0f + lf.h + 10.0f, a * 0.9f);
  return lt.h + 6.0f + lf.h + 10.0f + lc.h;
}

// NUMEROS DA TEMPORADA (so serie): os tres cartoes de serieaud_bloco, com o
// episodio em foco = a coluna focada (ou a ultima lembrada, com o foco fora).
static SaBloco dadosNumeros(int sel) {
  SaBloco b;
  int t = audTemp();
  int numero = t < 0 ? temporadaEm(temporada) : extras_temporada_numero(t);
  memset(&b, 0, sizeof b);
  b.temporada = numero;
  b.tempIdx = 0;
  const NotasSecao *notas = notasDados();   // once, as in secaoN
  while (b.tempIdx < notas->nTemp && notas->tempNum(b.tempIdx) != numero) b.tempIdx++;
  b.sel = sel;
  if (b.sel < 0 || b.sel >= secaoN(SEC_NUMEROS)) b.sel = 0;
  b.selEp = notasDados()->epNum(b.tempIdx, b.sel);
  b.aberto = t >= 0 && audAberta && audTempAberta == b.temporada;
  if (heroSpecAtivo() && (t < 0 || !extras_n_eps(t))) b.aberto = -1;
  b.notas = notasDados();
  return b;
}

static void desenhaNumeros(float x, float y, float a, int sel) {
  SaBloco b = dadosNumeros(sel);
  serieaud_bloco(x, y, &b, a);
}

// FRASES A ESQUERDA, FICHA A DIREITA. Sao duas fontes diferentes (Wikiquote e
// Wikidata) com coberturas MUITO diferentes — 11 de 14 filmes tem frases, 2 de
// 12 series; a ficha do Wikidata quase sempre tem algum campo —, e e por isso
// que elas ficam lado a lado e nao uma sob a outra: a coluna da direita e o que
// impede a secao de ser uma tela inteira com uma linha de "nao tem" no meio.
static GfxRect frasesColuna(float x, float y, float hq, int fatos) {
  if (detalheRetrato())
    return (GfxRect){x, y + (fatos ? hq + 48.0f : 0), NV_TELA_W - NV_DETP_X * 2, 0};
  return (GfxRect){x + (fatos ? FR_COL_W + FR_COL_GAP : 0), y,
    fatos ? NV_TELA_W - NV_DETP_X * 2 - FR_COL_W - FR_COL_GAP : FR_COL_W, 0};
}
static float desenhaFrases(float x, float y, float a) {
  // 1.7.4: o componente antigo (frases | ficha de producao), em filme e serie.
  GfxRect q = frasesColuna(x, y, 0, 0), f;
  float hq, hf;
  if (!frasesAberta)
    return desenhaChamada(x, y, "Frases e ficha de produção",
                          "Wikiquote e Wikidata — nada escrito por nós",
                          "Duas consultas: carrega quando você desce até aqui",
                          a);
  hq = seriefrases_desenhar(q);
  f = frasesColuna(x, y, hq, 1);
  hf = seriefrases_desenhar_fatos(f);
  if (detalheRetrato()) return hq + 48.0f + hf;
  return hq > hf ? hq : hf;
}

// PONTEIRO (#99). r < 0 = botao `c` do hero (nivel 0); senao secao r, coluna
// c (nivel 1) — as mesmas variaveis que as setas mexem em detail_evento.
static void ponteiroDetalhe(int r, int c) {
  if (corpoSobArte() || ((r==SEC_COMENTARIOS || r==SEC_FRASES) && rolagemTransitando())) return;
#ifdef NV_DESKTOP_UI
  // Hover updates identity without asking the document or row to scroll.
  if (ponteiro_mouse()) {
    toqueDetalhe.livre=1; velY=0;
    if(r>=0 && r<N_SECOES) toqueSec[r].livre=1;
  }
#endif
  if (r==-6) { nivel=0; focoVersao=0; focoTrava=1; focoAmigos=0; focoServidor=-1; return; }
  focoTrava=0;
  if (r==-5) { nivel=0; focoVersao=0; focoAmigos=0; focoServidor=-1; faroldetalhe_ponteiro(c); return; }
  faroldetalhe_focar(0);
  if (r==-4) { nivel=0; focoVersao=1; focoAmigos=0; focoServidor=-1; return; }
  focoVersao=0;
  if (r == -2) { ponteiroServidor(c,0); return; }
  if (r < 0 && c == DET_PTR_AMIGOS) { nivel = 0; focoAmigos = 1; return; }
  if (r < 0) {
    rolagemReacao = -1;
    focoAmigos = 0; focoServidor = -1;
    if (c < 0 || c >= nBotoes()) return;
    nivel = 0; botao = c;
    if (!detalheRetrato()) maisAcoes = c >= 2;
    return;
  }
  if (lowerList || studioBrowse || r >= N_SECOES || c < 0 || c >= secaoColunas(r)) return;
  if (r != SEC_ABAS_INFO) rolagemAba = -1;
  rolagemReacao = -1;
  nivel = 1;
  foco.fileira = r; foco.coluna = c; foco.colunaLembrada[r] = c;
  vitrinePtrFoco = (r == SEC_ABAS_INFO);
}
// Altura da area clicavel de um item da secao; 0 = secao que o ponteiro nao
// foca por item (desenho unico, lista interna com foco proprio).
static struct {GfxRect rect;int row,col;} navigation[512];
static int navigationCount;
#undef ponteiro_alvo
static void navigationTarget(float x,float y,float w,float h,PonteiroFn fn,PonteiroFn activate,int row,int col){
  if((fn==ponteiroDetalhe||fn==ponteiroServidor)&&navigationCount<512&&x<NV_TELA_W&&y<NV_TELA_H&&x+w>0&&y+h>0){
    float left=fmaxf(0,x),top=fmaxf(0,y);
    navigation[navigationCount].rect=(GfxRect){left,top,fminf(x+w,NV_TELA_W)-left,fminf(y+h,NV_TELA_H)-top};navigation[navigationCount].row=fn==ponteiroServidor?-2:row;navigation[navigationCount++].col=fn==ponteiroServidor?row:col;
  }
  ponteiro_alvo(x,y,w,h,fn,activate,row,col);
}
#define ponteiro_alvo navigationTarget
static int navigationMove(SDL_Keycode key){
  // Section order and saved columns must survive clipping and scroll motion.
  if(nivel && (key==SDLK_UP || key==SDLK_DOWN || foco.fileira==SEC_TEMPORADAS ||
      foco.fileira==SEC_COMENTARIOS || foco.fileira==SEC_FRASES || foco.fileira==SEC_ESTUDIOS))return 0;
  if(key!=SDLK_UP&&key!=SDLK_DOWN&&key!=SDLK_LEFT&&key!=SDLK_RIGHT)return 0;
  GfxRect rects[512];int current=-1;
  for(int i=0;i<navigationCount;i++){rects[i]=navigation[i].rect;if(navigation[i].row==(nivel?foco.fileira:focoServidor>=0?-2:focoTrava?-6:focoVersao?-4:-1)&&navigation[i].col==(nivel?foco.coluna:focoServidor>=0?focoServidor:focoTrava||focoVersao?0:botao))current=i;}
  int next=focus_rect_nearest(rects,navigationCount,current,(key==SDLK_RIGHT)-(key==SDLK_LEFT),(key==SDLK_DOWN)-(key==SDLK_UP));
  if(next<0||next==current)return 0;
  ponteiroDetalhe(navigation[next].row,navigation[next].col);return 1;
}
static float alturaAlvo(int r) {
  switch (r) {
    case SEC_TEMPORADAS: return epTempH();
    case SEC_EPISODIOS:  return epCardH();
    case SEC_ABAS_INFO:  return NV_DETP_ABA_H;
    case SEC_TRAILERS:   return NV_DETF_TR_VIDEO_H;
    case SEC_ESTUDIOS:   return EST_CARD_H;
    case SEC_RELACIONADOS: return REL_CARD_H + 72.0f;
    case SEC_COLECAO:    return COL_CARD_H;
    case SEC_NOTAS:      return notaAltura();
    case SEC_MUSICAS:    return MUS_H;
    case SEC_ELENCO:     return NV_DETP_EL_AVATAR + 90.0f;
    case SEC_COMENTARIOS: return 80;
    default:             return 0.0f;
  }
}

// CABECALHO DE SECAO do Glass UI (.dh do mockup): o nome em 34/700, um
// complemento em 17 a 45% logo depois ("e equipe") e a contagem a direita em
// 16 a 40%. `base` e a BASE da linha (o conteudo comeca NV_DETF_CAB_GAP abaixo).
static void cabecalhoSecao(int r, const char *cab, float x, float base, float a) {
  TxtLinha lc = txt_linha(TXT_LOG_T34, cab, 243, 242, 239, 255);
  float yl = base - (float)lc.h;
  const char *comp = r == SEC_ELENCO ? "e equipe" : r == SEC_FRASES ? "Wikiquote" : NULL;
  txt_desenhar_alpha(lc, x, yl, a);
  if (comp) {
    TxtLinha ls = txt_linha(TXT_G18R, i18n(comp), 243, 242, 239, 115);
    txt_desenhar_alpha(ls, x + (float)lc.w + 16.0f, yl + (float)lc.h - (float)ls.h - 4.0f, a);
  }
  { int n = r == SEC_TRAILERS ? secaoN(r) : 0;
    if (n > 0) {
      char b[12]; snprintf(b, sizeof b, "%d", n);
      { TxtLinha ln = txt_linha(TXT_ILHA_NUM, b, 243, 242, 239, 102);
        txt_desenhar_alpha(ln, NV_TELA_W - NV_DETP_X - (float)ln.w,
                           yl + (float)lc.h - (float)ln.h - 4.0f, a); }
    } }
}

// D-pad vertical na pagina: na serie e o enum (focus_mover); no FILME e a
// ORDEM_FILME, com a mesma regra de pular fileira sem coluna e de lembrar a
// coluna de cada fileira. Devolve 1 se moveu.
static int moverFileira(int dy) {
  int o, pos = -1;
  const int *ordem = ordemSecoes();
  for (o = 0; o < N_ORDEM; o++) if (ordem[o] == foco.fileira) pos = o;
  if (pos < 0) return focus_mover(&foco, 0, dy);
  for (o = pos + dy; o >= 0 && o < N_ORDEM; o += dy) {
    int r = ordem[o];
    if (foco.nColunas[r] > 0 && (!heroSpecAtivo() || r != SEC_TEMPORADAS || foco.fileira == SEC_EPISODIOS)) {
      int alvo = foco.colunaLembrada[r];
      if (foco.fileira==SEC_EPISODIOS && r==SEC_TEMPORADAS) alvo=colTemp(temporada);
      foco.colunaLembrada[foco.fileira] = foco.coluna;
      if (alvo >= foco.nColunas[r]) alvo = foco.nColunas[r] - 1;
      if (alvo < 0) alvo = 0;
      foco.fileira = r; foco.coluna = alvo;
      return 1;
    }
  }
  return 0;
}

// Anchor season menus to their tab. Episode menus cover the original row;
// Detail reuses its renderer in a reserved summary column beside the actions.
// All menu rectangles are virtual; Detail uses UI-scaled pixels.
static GfxRect menuOrigem;
static int     menuOrigemCol;
static float   menuOrigemF, menuOrigemA;
static void desenhaEpisodio(GfxRect r, int c, float f, float a, Uint32 agora);
static void menuDeVisto(Uint32 agora) {
  if (!episodios_menu_visivel()) { episodios_menu_desenhar(); return; }
  if (foco.fileira == SEC_EPISODIOS && !episodios_menu_painel() && !heroSpecAtivo()) {
    int mt = 0, me = 0, col = foco.coluna;
    if (episodios_menu_fontes(&mt, &me)) {
      for (int c0 = 0; c0 < epVisiveis(); c0++) {
        const CatEp *e0 = cat_episodio(idx, epAbsoluto(c0));
        if (e0 && e0->temporada == mt && e0->episodio == me) { col = c0; break; }
      }
    }
    { float x = xItem(SEC_EPISODIOS, col) - scrollSec[SEC_EPISODIOS];
      float y = epRowY() - scrollY;
      menuOrigem = (GfxRect){ x, y, epCardW(), epCardH() };
      menuOrigemCol = col;
      menuOrigemF = animFoco[SEC_EPISODIOS][col];
      menuOrigemA = 1.0f; }
  }
  if (menuOrigem.w > 8.0f && (foco.fileira == SEC_EPISODIOS || foco.fileira == SEC_TEMPORADAS)) {
    float e = gfx_escala_ui() / gfx_escala_txt();   // menuOrigem ja esta na camada de texto
    episodios_menu_ancora((GfxRect){ menuOrigem.x / e, menuOrigem.y / e, menuOrigem.w / e, menuOrigem.h / e });
  }
  episodios_menu_desenhar();
  if (menuOrigem.w <= 8.0f) return;
  if (episodios_menu_painel()) desenhaTemporada(menuOrigem, colTemp(menuOrigemCol), menuOrigemF, menuOrigemA);
  else if (foco.fileira == SEC_EPISODIOS) {
    GfxRect summary;
    if (episodios_menu_resumo(&summary)) {
      float e = gfx_escala_ui();
      summary = (GfxRect){summary.x*e, summary.y*e, summary.w*e, summary.h*e};
      // The menu rectangle is already in real pixels; do not scale it twice.
      ESCALA_REAL_INI();
      float scale = summary.w / 420.0f;
      int dir;
      float fade=fabsf(2*episodios_menu_transicao(&dir)-1);
      float content=anim_clamp(episodios_menu_anim(),0,1)*fade*fade*(3-2*fade);
      int clip = ajustes_home_layout() == HOME_LAYOUT_DINAMICA;
      GfxRecorteAnt anterior;
      if (clip) anterior = gfx_recorte_dentro(summary.x, summary.y, summary.w, summary.h);
      gfx_transformar(summary.x, summary.y, scale, dir*8*(1-fade), 0);
      summary.w=420; summary.h=740;
      desenhaEpisodioEm(summary, menuOrigemCol, 0, content, agora, 1);
      gfx_sem_transformar();
      if (clip) gfx_recorte_voltar(anterior);
      ESCALA_REAL_FIM();
    }
  }
  menuOrigem.w = 0.0f;   // so vale a caixa do quadro em que a peca foi desenhada
}

static float secaoAlpha(int r) { return secA[r]; }
// PALCO (D-02/D-05): a secao em cena e a do foco — ou a do chip em que a
// pessoa esta no seletor de secoes, ou a da aba aberta. -1 = fora do palco.
static int palcoSecaoEmCena(void) {
  if (!heroSpecAtivo() || !estiloPalco() || nivel < 1) return -1;
  if (foco.fileira == SEC_ABAS_INFO) return rolagemSecaoDaAba(foco.coluna);
  if (rolagemAba >= 0) return rolagemAba;
  return foco.fileira != SEC_TEMPORADAS ? foco.fileira : -1;
}
// Shared reveal (revela.h): alpha plus the NV_ENTRA_DY lift, 70 ms per screen
// row, so the sections on screen at the open arrive as a wave and the ones
// scrolled into view later still enter instead of popping in.
static float secaoEntra(int r, Uint32 agora) {
  float y = conteudoSec[r] - scrollY;
  if (heroSpecAtivo()) {
    // O palco desenha a secao em cena em coordenadas fixas (episodios, painel
    // vazio, seletor): ela nao depende da rolagem do documento, que fica na
    // linha Sobre enquanto o foco anda pelos chips do seletor.
    int palco = palcoSecaoEmCena();
    if (palco == SEC_EPISODIOS && secaoPresente(SEC_EPISODIOS)) return r == SEC_EPISODIOS;
    if (palco >= 0 && !secaoPresente(palco)) return r == SEC_ABAS_INFO;
    if (palco >= 0 && foco.fileira == SEC_ABAS_INFO) return r == palco;
    y = topoSec[r] - scrollY;
    return r != SEC_TEMPORADAS && secaoPresente(r) && y < NV_TELA_H && y + alturaSecao(r) > 0;
  }
  if (!secVisto[r] && y - 80 < NV_TELA_H && y + alturaSecao(r) > 0)
    secVisto[r] = (agora + (Uint32)revela_onda_atraso(0, (int)(fmaxf(y, 0) / 270.0f))) | 1u;
  return secVisto[r] ? revela_entra(secVisto[r], 0, agora) : 0.0f;
}

// Wikiquote supplies the speaker (and sometimes episode in that credit).
// Add the actor only when this title's cast contains that character.
static void quoteCredit(int i,char *out,size_t cap) {
  const char *who=seriefrases_quem(i);
  const CatItem *ci=cat_item(idx);
  snprintf(out,cap,"%s",who[0] ? who : "Wikiquote");
  for (int c=0;ci && c<ci->nElenco;c++) {
    const char *role=ci->elenco[c].papel;
    if (role[0] && who[0] && (!strcmp(role,who) || strstr(who,role))) {
      snprintf(out,cap,"%s · %s",who,ci->elenco[c].nome); break;
    }
  }
}

static void desenhaRodape(int r,float a) {
  float y=conteudoSec[r]-scrollY;
  if (y>NV_TELA_H || y+alturaSecao(r)<0) return;
  if (!heroSpecAtivo()) {
    const char *title=r==SEC_FRASES ? "Frases" : "Ficha técnica";
    char caps[100]; idioma_maiusc_em(ajustes_idioma(),caps,sizeof caps,i18n(title));
    txt_tracking(TXT_G20M,caps,243,242,239,96,y-48,a*.6f,3.6f);
  }
  if (r==SEC_FRASES) {
    for (int i=0;i<secaoN(r);i++) {
      GfxRect card={xItem(r,i)-scrollSec[r],y,760,300};
      if (card.x>NV_TELA_W || card.x+card.w<0) continue;
      float f=animFoco[r][i];
      if (a>.3f) navigationTarget(card.x,card.y,card.w,card.h,ponteiroDetalhe,NULL,r,i);
      GfxRect zoom=foco_zoom(card,f);
      int group=!gfx_transformado();
      if (group) gfx_transformar(card.x+380,y+150,zoom.w/card.w,0,0);
      moldura(card,22,a); plrui_linha_foco(card,22,f*a);
      char text[1200],credit[256];
      snprintf(text,sizeof text,"“%s”",seriefrases_texto(i)); quoteCredit(i,credit,sizeof credit);
      txt_bloco_corta(TXT_LOG_T34,text,243,242,239,card.x+32,y+30,696,44,a,4);
      txt_desenhar_alpha(txt_linha_corta(TXT_ILHA_NOME,credit,186,193,204,255,696),card.x+32,y+222,a);
      txt_desenhar_alpha(txt_linha(TXT_G20M,i18n("OK para ver todas as frases"),160,170,184,255),card.x+32,y+264,a);
      if (group) gfx_sem_transformar();
    }
  } else {
    LinhaDet rows[NV_DETF_DET_MAXL]; int n=montarDetalhes(rows,NV_DETF_DET_MAXL);
    float h=alturaSecao(r), width=NV_TELA_W-NV_DETP_X*2;
    int cols=detalheRetrato() ? 2 : 3;
    float gap=48, cell=(width-gap*(cols-1))/cols;
    for (int i=0;i<n;i++) {
      float x=NV_DETP_X+(i%cols)*(cell+gap), cy=y+(i/cols)*132;
      char label[168]; idioma_maiusc_em(ajustes_idioma(),label,sizeof label,i18n(rows[i].chave));
      txt_tracking(TXT_ILHA_HORA,label,243,242,239,x,cy,a*.48f,1.8f);
      txt_bloco_corta(TXT_ILHA_CORPO,rows[i].valor,243,242,239,x,cy+32,cell,32,a,2);
    }
    if (a>.3f) navigationTarget(NV_DETP_X,y,width,h,ponteiroDetalhe,NULL,r,0);
  }
}

// Both lists retain the parent row/column. Closing only changes their spring
// target, so Back plays the full exit and returns to that same card.
#ifdef NV_TOUCH_UI
static int toqueLowerRolar(const PonteiroRolagem *e) {
  if (!lowerList) return 0;
  int r=toquerol_evento(&toqueLower,e);
  if (r) { lowerTarget=lowerScroll; lowerScrollVel=0; }
  return r;
}
static void toqueLowerFocar(int i,int unused) { (void)unused; lowerCursor=i; }
static void toqueLowerFechar(int unused,int unused2) {
  (void)unused; (void)unused2; lowerList=0;
}
#endif
static void desenhaLowerList(float a) {
  int quotes=lowerList==2 || (!lowerList && foco.fileira==SEC_FRASES);
  int n=quotes ? seriefrases_n() : lowerCount();
  float s=lowerEnter;
  ponteiro_camada();
  gfx_cor((GfxRect){0,0,NV_TELA_W,NV_TELA_H},0,0,0,0,.30f*a*s);
  int portrait=detalheRetrato();
  GfxRect sheet=portrait ? (GfxRect){48,48,NV_TELA_W-96,NV_TELA_H-96} : (GfxRect){120,48,1680,984};
  gfx_transformar(NV_TELA_W/2,NV_TELA_H/2,.96f+.04f*s,0,24*(1-s));
  gfx_cor(sheet,30.0f/sheet.h,.07f,.075f,.085f,.94f*a*s);
  plrui_material(sheet,30,0,a*s);
  txt_desenhar_alpha(txt_linha(TXT_ILHA_TITULO,i18n(quotes ? "Frases" : "Comentários"),243,242,239,255),sheet.x+48,84,a*s);
  txt_desenhar_alpha(txt_linha(TXT_ILHA_SUB,i18n("Voltar para fechar"),180,188,200,255),sheet.x+sheet.w-(portrait ? 380 : 350),98,a*s);
  GfxRect clip={sheet.x+36,166,sheet.w-72,sheet.h-166};
  float textWidth=clip.w-128;
#ifdef NV_TOUCH_UI
  int freeScroll=toquerol_livre(&toqueLower);
#endif
  gfx_recorte(clip.x,clip.y,clip.w,clip.h);
  float cy=clip.y;
  for (int i=0;i<n;i++) {
    int ep=lowerFeed();
    const char *text=quotes ? seriefrases_texto(i) : extras_comentario_spoiler(ep,i) ? i18n("Contém spoiler · OK para ler") :
      ep ? extras_comentario_ep_texto(i) : extras_comentario_texto(i);
    char credit[256];
    if (quotes) quoteCredit(i,credit,sizeof credit);
    else snprintf(credit,sizeof credit,"%s",ep ? extras_comentario_ep_usuario(i) : extras_comentario_usuario(i));
    // Measure the same wrapping used below; quotes are never truncated here.
    float th=txt_bloco(TXT_LOG_T34,text,243,242,239,-10000,-10000,textWidth,44,0,200);
    float h=fmaxf(180,th+104);
    if (i==lowerCursor
#ifdef NV_TOUCH_UI
        && !freeScroll
#endif
    ) {
      float top=cy-clip.y,bottom=top+h;
      if (top<lowerTarget) lowerTarget=top;
      else if (bottom>lowerTarget+clip.h) lowerTarget=bottom-clip.h;
    }
    GfxRect row={sheet.x+48,cy-lowerScroll,clip.w-24,h-16};
    if (row.y+row.h>clip.y && row.y<clip.y+clip.h) {
#ifdef NV_TOUCH_UI
      if (lowerList && layout_modo_mobile())
        ponteiro_alvo_faixa(row.x,row.y,row.w,row.h,clip.y,clip.y+clip.h,toqueLowerFocar,NULL,i,0);
#endif
      plrui_linha_foco(row,20,(i<N_ITENS ? lowerFocus[i] : i==lowerCursor ? 1 : 0)*a*s);
      txt_desenhar_alpha(txt_linha_corta(TXT_ILHA_NOME,credit,174,185,200,255,textWidth),row.x+32,row.y+22,a*s);
      txt_bloco(TXT_LOG_T34,text,243,242,239,row.x+32,row.y+64,textWidth,44,a*s,200);
    }
    cy+=h;
  }
  lowerTarget=fmaxf(0,fminf(lowerTarget,cy-clip.y-clip.h));
  gfx_sem_recorte();
#ifdef NV_TOUCH_UI
  if (lowerList && layout_modo_mobile()) {
    toquerol_vincular(&toqueLower,clip,gfx_escala(),0,cy-clip.y-clip.h,1,&lowerScroll);
    ponteiro_rolagem(toqueLowerRolar);
    ponteiro_alvo(sheet.x+sheet.w-400,64,364,80,NULL,toqueLowerFechar,0,0);
    if (lowerList==1 && lowerScroll+clip.h>=cy-clip.y-180 && lowerFeed() && extras_comentarios_ep_tem_mais())
      extras_comentarios_ep_mais();
  }
#endif
  gfx_sem_transformar();
}

#include "homem6.h"
#include "detail_rolagem.inc"

// A BARRA DE ABAS DO ESTILO TABS (Fluxo 02, Lote 5 · xVVYl/RYnu5): os mesmos
// chips da linha "Sobre", ancorados na BASE do hero enquanto o foco esta nele
// (nivel 0). Depois que a rolagem entra, a linha canonica dentro do documento
// assume — a barra fixa e so a ponte entre o hero e a primeira secao. Toque
// e foco usam a propria fileira SEC_ABAS_INFO, que ja existe.
static void estiloBarraAbas(float a) {
  if ((!estiloTabs() && !estiloVitrine()) || rolagemTransitando()) return;
  // Com o foco dentro de uma fileira de conteudo a barra fixa sai: quem manda
  // e a linha canonica da secao dentro do documento. Na barra (ou no hero)
  // ela fica — e e la que o foco da aba vive nas Tabs/vitrine.
  if (nivel && foco.fileira != SEC_ABAS_INFO) return;
  if (nivel && rolagemAba >= 0) return;
  // S-01/S-03 (pWA1G/eMZh8): na vitrine a barra são os 7 cartões ricos com
  // prévia, não os chips de texto — eles substituem o chip como um todo.
  if (estiloVitrine()) { vitrineCartoes(a); return; }
  // B-03/B-04 (nGLkT): a ilha "Mais opções" sobe por cima da página — a barra
  // fixa de abas sai de cena enquanto ela está visível (abertura, aberta e
  // saída), como nas pranchas; o mesmo portão do botão More do hero.
  if (detmais_cobre()) return;
  const int n = N_ABAS_ROLAGEM - !ehSerie();
  float largura[N_ABAS_ROLAGEM], total = 12 + (n - 1) * NV_SP_ICON_LABEL;
  for (int c = 0; c < n; c++) {
    largura[c] = txt_largura(ROL_TXT(LABEL), rolagemRotulo(rolagemSecaoDaAba(c))) + 2 * NV_SP_BLOCKS;
    total += largura[c];
  }
  float escala = fminf(1, ROL_W / total);
  float y = NV_TELA_H - NV_SP_TV_SAFE - 68.0f;
  rolagemCor((GfxRect){ ROL_X, y, total * escala, 68 }, NV_R_PILL, NV_C_GLASS_SEG, a);
  float x = ROL_X + 6;
  for (int c = 0; c < n; c++) {
    GfxRect chip = { x, y + 6, largura[c] * escala, 56 };
    rolagemAbaChip(c, chip, foco_vivo(&foco, SEC_ABAS_INFO * 1000 + c, nivel && focus_indice(&foco, SEC_ABAS_INFO, c)), a);
    ponteiro_alvo(chip.x, chip.y, chip.w, chip.h, ponteiroDetalhe, NULL, SEC_ABAS_INFO, c);
    x += chip.w + NV_SP_ICON_LABEL;
  }
}

static void desenhaSecao(int r, float a, Uint32 agora) {
  if (corpoSobArte()) return;
  if (heroSpecAtivo() && desenhaRolagem(r, a)) return;
  if (r==SEC_FRASES || r==SEC_DETALHES) {
    if (secaoN(r)>0) desenhaRodape(r,a*secaoAlpha(r));
    return;
  }
  a *= secaoAlpha(r);
  if (r == SEC_EPISODIOS && episodios_menu_visivel() && !episodios_menu_painel())
    a *= 1 - anim_clamp(episodios_menu_anim(), 0, 1);
  int n = secaoN(r);
  // Aba de informacao que nao seja "Criador e elenco": o web TROCA o conteudo
  // da secao (avaliacoes por episodio, fileira de similares, trailer). Nenhum
  // desses dados existe no catalogo nativo, e o web mostra exatamente esta
  // linha quando o dado falta (`.series-insight-empty`).
  //
  // Trocar, e nao sobrepor: na primeira captura do aparelho a mensagem saia POR
  // CIMA dos avatares do elenco, e as duas coisas ficavam ilegiveis.
  { int aba = abaIdDe(abaInfo);
    float yAba = epElencoY() - scrollY + 40.0f;
    if (r == SEC_ELENCO && aba == ABA_AVALIACOES) {
      // Serie com notas por episodio mostra o painel do web; o resto (filme, ou
      // serie sem essa fonte) cai nos cartoes de nota.
      if (ehSerie() && extras_n_temporadas() > 0)
        desenhaNotasEpisodio(NV_DETP_X, yAba, a);
      else
        desenhaAvaliacoes(NV_DETP_X, yAba, a);
      return;
    }
    if (r == SEC_ELENCO && aba == ABA_RELACIONADOS) {
      desenhaRelacionados(NV_DETP_X, yAba, a, 0, 7); return;
    }
    if (r == SEC_ELENCO && aba == ABA_COLECAO) {
      desenhaColecao(NV_DETP_X, yAba,
                     foco.fileira == SEC_ELENCO ? animFoco[SEC_ELENCO][0] : 0.0f, a);
      return;
    }
    if (r == SEC_ELENCO && aba == ABA_COMENTARIOS) {
      desenhaComentarios(NV_DETP_X, yAba, a); return;
    } }
  if (n <= 0) return;
  // FILME le o layout empilhado; SERIE mantem as coordenadas medidas. Note que
  // na serie o topo do GRUPO e o y de DESENHO sao numeros diferentes (o grupo
  // de temporadas comeca em 1080 e a pilula e desenhada em 1160), por isso as
  // duas constantes coexistem em vez de uma sair da outra.
  float y=conteudoSec[r]-scrollY;

#ifdef NV_TOUCH_UI
  if (!(EH_AUD(r) || r == SEC_FRASES || r == SEC_NOTAS || r == SEC_NOTAS_EP || r == SEC_PROGTEMP)) {
    float fim = 0.0f, topo = fmaxf(0.0f, y), base = fminf(NV_TELA_H, y + alturaSecao(r));
    for (int i = 0; i < n; i++) fim = fmaxf(fim, xItem(r, i) + larguraItem(r, i));
    toquerol_vincular(&toqueSec[r], (GfxRect){NV_DETP_X, topo, NV_TELA_W - NV_DETP_X * 2, fmaxf(0, base - topo)},
                     gfx_escala(), 0, fim - (NV_TELA_W - NV_DETP_X), 0, &scrollSec[r]);
  }
#endif

  // TITULO DA SECAO ("Temporadas", "Elenco"), como a referencia. O port nao
  // tinha cabecalho nenhum e as fileiras apareciam soltas, sem dizer o que
  // eram. Fica ACIMA da fileira e some junto com ela na rolagem.
  // So "Temporadas". A fileira de elenco ja e rotulada pela ABA acima dela
  // ("Criador e elenco"), e um cabecalho "Elenco" logo abaixo dela dizia a
  // mesma coisa duas vezes — na primeira tentativa os dois ainda se
  // sobrepunham.
  // Na SERIE so "Temporadas": a fileira de elenco ja e rotulada pela aba
  // "Criador e elenco" logo acima, e um cabecalho "Elenco" abaixo dela dizia a
  // mesma coisa duas vezes. No FILME nao ha abas, entao cada secao carrega o
  // proprio nome — que e o que torna a pagina legivel sem a barra.
  //
  // Na SERIE nao ha cabecalho NENHUM. Havia "Temporadas" acima da fileira de
  // pilulas; a referencia no aparelho nao tem: a pilula "Temporada 1" ja diz o
  // que a fileira e, e o rotulo acima dela repetia a palavra duas vezes em
  // linhas seguidas. No FILME cada secao continua carregando o proprio nome,
  // porque la nao existe a barra de abas para dizer o que e o que.
  {
    const char *cab = heroSpecAtivo() ? NULL : cabecalhoDe(r);
    if (cab) {
      char caps[160]; idioma_maiusc_em(ajustes_idioma(),caps,sizeof caps,i18n(cab));
      txt_tracking(TXT_G20M,caps,243,242,239,NV_DETP_X,y-48,a*.6f,3.6f);
    }
    const char *dica = dicaSecao(r);
    if (dica) {
      TxtLinha l = txt_linha(TXT_G20M,i18n(dica),243,242,239,140);
      // Comments draw their own kicker at y (cards below it): same baseline here.
      txt_desenhar_alpha(l,NV_TELA_W-96-l.w,y-(r == SEC_COMENTARIOS ? -2 : 46),a*.85f);
    } }
  { float alt = alturaSecao(r);
    if (y > NV_TELA_H || y + alt < -40.0f) return; }

  // O resumo da temporada ESCOLHIDA, acima das pilulas. Depois do culling (ele
  // desenha acima de `y`, dentro da mesma faixa) e antes do laco de colunas,
  // porque nao pertence a nenhuma pilula: e uma linha por FILEIRA. Em filme
  // secaoN(SEC_TEMPORADAS) ja devolveu 0 e nao se chega aqui.
  if (r == SEC_TEMPORADAS) {
#ifdef NV_DESKTOP_UI
    if (layout_desktop_ativo()) {
      char caps[100]; idioma_maiusc_em(ajustes_idioma(),caps,sizeof caps,i18n("Episódios"));
      txt_tracking(TXT_G20M,caps,243,242,239,NV_DETP_X,y-44,a*.9f,0);
    }
#endif
    if (epModerno()) {
      char caps[100]; idioma_maiusc_em(ajustes_idioma(),caps,sizeof caps,i18n("Episódios"));
      txt_tracking(TXT_G20M,caps,243,242,239,96,y-44,a*.6f,3.6f);
    }
    resumoTemporada(NV_DETP_X,y,a);
  }
  // O grafico e UM desenho; as colunas focaveis sao posicoes dentro dele.
  if (r == SEC_PROGTEMP) {
    const TgDados *td = tgraf_dados(idx);
    if (tgraf_existe(td))
      tgraf_desenhar(td, NV_DETP_X, y, NV_TELA_W - NV_DETP_X * 2,
                     nivel >= 1 && foco.fileira == SEC_PROGTEMP ? foco.coluna : -1,
                     temporadaEm(temporada), a, agora);
    return;
  }

  if (r==SEC_NOTAS) desenhaNotasTiles(NV_DETP_X-scrollSec[r],y,a);
  if (r==SEC_COMENTARIOS) desenhaComentarios(NV_DETP_X,y,a);
  for (int c = 0; c < n && c < N_ITENS; c++) {
    float f = animFoco[r][c];
    float x = xItem(r, c) - scrollSec[r];
    float w = larguraItem(r, c);
    if (x > NV_TELA_W || x + w < -w) continue;
    if (a > 0.3f && c < secaoColunas(r) && alturaAlvo(r) > 0.0f)
      ponteiro_alvo(x, r==SEC_NOTAS ? y+notaY(c) : y,
                    w, r==SEC_NOTAS ? notaAlturaCel(c) : alturaAlvo(r), ponteiroDetalhe, NULL, r, c);
    switch (r) {
      case SEC_TEMPORADAS: {
        GfxRect b = { x, y, w, epTempH() };
        if (ehShuffle(c)) { desenhaShuffle(b, f, a); break; }
        if (foco.fileira == r && c == foco.coluna) { menuOrigem = b; menuOrigemCol = posTemp(c); menuOrigemF = f; menuOrigemA = a; }
        desenhaTemporada(b, c, f, a); break;
      }
      case SEC_EPISODIOS: {
        GfxRect b = { x, y, epCardW(), epCardH() };
        if (foco.fileira == r && c == foco.coluna) { menuOrigem = b; menuOrigemCol = c; menuOrigemF = f; menuOrigemA = a; }
        desenhaEpisodio(b, c, f, a, agora); break;
      }
      case SEC_ABAS_INFO: {
        desenhaAbaInfo(x, y, c, f, a);
        if (c + 1 < n) {
          TxtLinha d = txt_linha(TXT_PLR_CORPO, "|", 128, 128, 128, 255);
          txt_peso(d, x + w + NV_DETP_ABA_SEP,
                   y + (NV_DETP_ABA_H - d.h) * 0.5f, a, 1.4f);
        }
        break;
      }
      case SEC_TRAILERS: desenhaTrailer(x, y, c, f, a); break;
      // Reaproveitam o desenho que ja servia as ABAS da serie: e o mesmo
      // conteudo, so que agora numa secao propria em vez de atras de uma aba.
      case SEC_RELACIONADOS:
        if (relacionadosCarregando()) {
          if (c == 0) desenhaEsqueletoRelacionados(y, a);
        } else desenhaRelacionados(x, y, a, c, c + 1);
        break;
      case SEC_COLECAO:
        if (c==0) desenhaColecao(x,y,f,a);
        break;
      case SEC_MUSICAS:
        if (c == 0) desenhaMusicas(x, y, f, a);
        break;
      case SEC_COMENTARIOS: break;
      // UMA VEZ SO, e nao uma por coluna: as colunas destas duas sao posicoes
      // dentro de um desenho unico (o episodio em destaque, a frase em
      // destaque), como os cartazes de "Mais como este" no filme. A altura
      // medida volta para o empilhamento do proximo quadro.
      case SEC_AUD_ARCO:
        if (c == 0) desenhaNumeros(NV_DETP_X, y, a,
                                   nivel && foco.fileira == r ? foco.coluna : foco.colunaLembrada[r]);
        break;
      case SEC_FRASES:
        if (c == 0) frasesAlt = desenhaFrases(NV_DETP_X, y, a);
        break;
      case SEC_NOTAS:
        // Horizontal scroll brings each source and Friends into view.
        break;
      case SEC_ESTUDIOS:
        desenhaEstudio(x, y, c, f, a);
        break;
      case SEC_DETALHES: desenhaDetalhes(x, y, f, a); break;
      default: desenhaElenco(x, y, c, f, a); break;
    }
  }

}

// A estrutura da pagina aparece enquanto o Cinemeta responde. Nao entra em
// secaoN(): esqueleto nao recebe foco nem inventa itens. Ele ocupa exatamente
// as coordenadas finais de temporadas/episodios, de modo que a resposta apenas
// preenche os blocos e nao desloca a pagina sob o controle remoto.
static void desenhaEsqueletoEpisodios(float a) {
  int c;
  float yt, ye;
  if (!ehSerie() || cat_n_episodios(idx) > 0 ||
      !desc_episodios_carregando(idx)) return;
  yt = epTempY() - scrollY;
  ye = epRowY() - scrollY;

  if (yt < NV_TELA_H && yt + NV_DETP_TEMP_H > 0) {
    for (c = 0; c < 3; c++) {
      float w = c == 0 ? 238.0f : 214.0f;
      GfxRect p = { NV_DETP_X + c * 276.0f, yt, w, NV_DETP_TEMP_H };
      gfx_cor(p, 0.5f, 0.17f, 0.18f, 0.20f, a * 0.62f);
    }
  }
  if (ye < NV_TELA_H && ye + epCardH() > 0) {
    for (c = 0; c < 3; c++) {
      float x = NV_DETP_X + c * epCardPasso();
      GfxRect card = { x, ye, epCardW(), epCardH() };
      GfxRect selo = { x + NV_DETP_EP_PAD, ye + NV_DETP_EP_SELO_Y,
                       108.0f, NV_DETP_EP_SELO_H };
      GfxRect titulo = { x + NV_DETP_EP_PAD, ye + NV_DETP_EP_TIT_Y,
                         292.0f, 25.0f };
      GfxRect sin1 = { x + NV_DETP_EP_PAD, ye + NV_DETP_EP_SIN_Y,
                       NV_DETP_EP_TEXTO_W, 18.0f };
      GfxRect sin2 = { sin1.x, sin1.y + NV_DETP_EP_LD_SIN, 420.0f, 18.0f };
      gfx_cor(card, NV_DETP_EP_RAIO / epCardH(),
              0.105f, 0.11f, 0.12f, a * 0.82f);
      gfx_cor(selo, 0.48f, 0.19f, 0.20f, 0.22f, a * 0.70f);
      gfx_cor(titulo, 0.5f, 0.25f, 0.26f, 0.28f, a * 0.62f);
      gfx_cor(sin1, 0.5f, 0.20f, 0.21f, 0.23f, a * 0.52f);
      gfx_cor(sin2, 0.5f, 0.20f, 0.21f, 0.23f, a * 0.52f);
    }
  }
}

// RECOMENDACOES do filme: cinco cartazes e a linha de titulo, nas coordenadas
// finais. Mesma regra do esqueleto de episodios — ocupa exatamente o lugar que
// o conteudo vai ocupar, para a chegada da resposta so preencher.
static void desenhaEsqueletoRelacionados(float y, float a) {
  int c;
  if (y > NV_TELA_H || y + REL_CARD_H < -40.0f) return;
  for (c = 0; c < 5; c++) {
    float x = NV_DETP_X + c * (REL_CARD_W + REL_CARD_GAP);
    GfxRect card = { x, y, REL_CARD_W, REL_CARD_H };
    GfxRect tit  = { x, y + REL_CARD_H + 12.0f, REL_CARD_W * 0.82f, 20.0f };
    GfxRect ano  = { x, y + REL_CARD_H + 40.0f, 62.0f, 15.0f };
    if (x + REL_CARD_W > NV_TELA_W - NV_DETP_X) break;
    gfx_cor(card, raioCartaz(REL_CARD_W, REL_CARD_H), 0.133f, 0.133f, 0.133f, a * 0.82f);
    gfx_cor(tit, 0.5f, 0.22f, 0.23f, 0.25f, a * 0.55f);
    gfx_cor(ano, 0.5f, 0.20f, 0.21f, 0.23f, a * 0.45f);
  }
}

// Mesma ideia para o ELENCO do filme: seis avatares e as duas linhas de texto
// nas coordenadas finais, com o cabecalho "Elenco" no lugar dele.
static void desenhaEsqueletoElenco(float a) {
  if (!elencoCarregando()) return;
  float y = conteudoSec[SEC_ELENCO] - scrollY;
  if (y > NV_TELA_H || y + NV_DETF_EL_ALT < -40.0f) return;
  { TxtLinha lc = txt_linha(TXT_HEADLINE, "Elenco", 245, 248, 255, 255);
    txt_desenhar_alpha(lc, NV_DETP_X, y - lc.h - NV_DETF_CAB_GAP, a); }
  for (int c = 0; c < 6; c++) {
    float x = NV_DETP_X + c * NV_DETP_EL_PASSO;
    GfxRect av = { x + (NV_DETP_EL_W-NV_DETP_EL_AVATAR)*.5f, y, NV_DETP_EL_AVATAR, NV_DETP_EL_AVATAR };
    GfxRect nome = { x, y + NV_DETP_EL_AVATAR + NV_DETP_EL_NOME_DY + 4.0f,
                     c % 2 ? 150.0f : 184.0f, 20.0f };
    GfxRect papel = { x, nome.y + NV_DETP_EL_PAPEL_DY, 110.0f, 16.0f };
    gfx_cor(av, 0.5f, 0.17f, 0.18f, 0.20f, a * 0.62f);
    gfx_cor(nome, 0.5f, 0.22f, 0.23f, 0.25f, a * 0.55f);
    gfx_cor(papel, 0.5f, 0.20f, 0.21f, 0.23f, a * 0.45f);
  }
}

// FICHA DA PESSOA — a tela que o web chama de castDetailScreen. Ocupa a tela
// inteira sobre um fundo opaco, com a foto e a bio a esquerda e a filmografia
// em cartoes de poster a direita. Nao ha layout medido do web para copiar aqui
// (a tela do web e uma pagina rolavel de largura fluida), entao as medidas
// seguem as que esta tela ja usa: gutter de 96, poster de 212x318, cartao com
// o mesmo raio dos outros.

static void desenhaPessoa(float a) {
  filmo_desenhar(a);
  return;
#if 0 /* legacy cast grid — replaced by filmo 2.1 on TV and desktop */
  GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
  gfx_cor(tela, 0.0f, NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B, a);

  // Foto pedida pela largura com que desenha (PES_FOTO_W=280, cap 352) — o
  // 640 unico decodificava o retrato inteiro para 280 de cartao. Ver
  // tests/artemenor.c.
  { GLuint t = pessoa_foto()[0] ? tex_obter_larg(pessoa_foto(), PES_FOTO_W) : 0;
    GfxRect r = { NV_DETP_X, 96.0f, PES_FOTO_W, PES_FOTO_H };
    if (t) {
      gfx_tex_aspect_atual = tex_aspecto(pessoa_foto());
      gfx_rect(r, t, GFX_CARD, 0, 0, 0, raioCartaz(PES_FOTO_W, PES_FOTO_H), 0, 0, 0, a);
      gfx_tex_aspect_atual = 0.0f;
    } else {
      gfx_cor(r, raioCartaz(PES_FOTO_W, PES_FOTO_H), 0.13f, 0.13f, 0.13f, a);
    } }

  { float y = 96.0f + PES_FOTO_H + 32.0f;
    TxtLinha ln = txt_linha_corta(TXT_TITULO3, pessoa_nome(), 245, 248, 255, 255,
                                  PES_FOTO_W);
    txt_desenhar_alpha(ln, NV_DETP_X, y, a);
    y += ln.h + 10.0f;
    if (pessoa_area()[0]) {
      TxtLinha la = txt_linha(TXT_DET_META2, pessoa_area(), 150, 154, 163, 255);
      txt_desenhar_alpha(la, NV_DETP_X, y, a * 0.9f);
      y += la.h + 18.0f;
    }
    if (pessoa_bio()[0])
      txt_bloco(TXT_DET_META2, pessoa_bio(), 190, 195, 205, NV_DETP_X, y,
                PES_FOTO_W, 32.0f, a * 0.9f, 6);
  }

  { int n = pessoa_n_creditos(), i;
    float x0 = PES_COL_X;
    TxtLinha lt = txt_linha(TXT_HEADLINE, "Filmografia", 245, 248, 255, 255);
    txt_desenhar_alpha(lt, x0, 96.0f, a);
#ifdef NV_TOUCH_UI
    float topo = 96.0f + lt.h + 28.0f, area = NV_TELA_H - 24.0f - topo;
    if (!toquePessoa.livre) toquePessoaOffset = pessoaLinha * (PES_CARD_H + 92.0f);
    toquerol_vincular(&toquePessoa, (GfxRect){x0, topo, NV_TELA_W - x0, area}, gfx_escala(),
                     0, ((n + pessoaColunas() - 1) / pessoaColunas()) * (PES_CARD_H + 92.0f) - area, 1, &toquePessoaOffset);
    ponteiro_rolagem(toquePessoaRolar);
    gfx_recorte(x0 - 16.0f, topo - 16.0f, NV_TELA_W - x0 + 32.0f, area + 16.0f);
#endif
    for (i = 0; i < n; i++) {
      int col = i % pessoaColunas(), lin = i / pessoaColunas();
      float x = x0 + col * (PES_CARD_W + PES_CARD_GAP);
      float y = 96.0f + lt.h + 28.0f + (lin - pessoaLinha) * (PES_CARD_H + 92.0f);
#ifdef NV_TOUCH_UI
      y = topo + lin * (PES_CARD_H + 92.0f) - toquePessoaOffset;
      if (y + PES_CARD_H + 92.0f < topo || y > topo + area) continue;
#else
      if (lin < pessoaLinha) continue;
#endif
      GfxRect r = { x, y, PES_CARD_W, PES_CARD_H };
      const char *po = pessoa_credito_poster(i);
      GLuint t = po[0] ? tex_obter_larg(po, PES_CARD_W) : 0;
#ifdef NV_TOUCH_UI
      ponteiro_alvo_faixa(r.x, r.y, r.w, PES_CARD_H + 92.0f, topo, topo + area, toquePessoaFocar, NULL, i, 0);
#else
      if (y + PES_CARD_H > NV_TELA_H - 24.0f) break;
#endif
      if (i == pessoaFoco) { pesFocoRect = r; snprintf(pesFocoArte, sizeof pesFocoArte, "%s", po); }
      // Foco da Home (focoprof.h): anel so com o ajuste ligado, senao cresce.
      { float fp = i == pessoaFoco ? 1.0f : 0.0f;
        foco_anel(r, raioCartaz(PES_CARD_W, PES_CARD_H), fp, a);
        r = foco_zoom(r, fp); }
#ifdef NV_DESKTOP_UI
      gfx_recorte(x0, topo, NV_TELA_W - x0, area);
#endif
      if (t) {
        gfx_tex_aspect_atual = tex_aspecto(po);
        gfx_rect(r, t, GFX_CARD, i == pessoaFoco ? 1.0f : 0.0f, 0, 0,
                 raioCartaz(PES_CARD_W, PES_CARD_H), 0, 0, 0, a);
        gfx_tex_aspect_atual = 0.0f;
      } else {
        gfx_cor(r, raioCartaz(PES_CARD_W, PES_CARD_H), 0.13f, 0.13f, 0.13f, a);
      }
      { TxtLinha lc = txt_linha_corta(TXT_DET_META2, pessoa_credito_titulo(i),
                                      230, 234, 242, 255, PES_CARD_W);
        txt_desenhar_alpha(lc, x, y + PES_CARD_H + 12.0f, a);
        { const char *ano = pessoa_credito_ano(i);
          const char *pap = pessoa_credito_papel(i);
          char sub[96];
          snprintf(sub, sizeof sub, "%s%s%s", ano,
                   (ano[0] && pap[0]) ? "  \xc2\xb7  " : "", pap);
          if (sub[0]) {
            TxtLinha ls = txt_linha_corta(TXT_MINI, sub, 140, 144, 153, 255,
                                          PES_CARD_W);
            txt_desenhar_alpha(ls, x, y + PES_CARD_H + 12.0f + lc.h + 6.0f,
                               a * 0.9f);
          } } }
    }
#ifdef NV_TOUCH_UI
    gfx_sem_recorte();
#endif
  }
#endif
}


// A ARTE BORRADA NA PAGINA DO TITULO (fundo.c: a arte desfocada) leva um veu
// mais forte que os 28% dos Ajustes: aqui o texto do heroi (titulo, sinopse,
// generos) fica direto sobre ela, e uma arte clara desfocada deixava o texto
// cinza sobre cinza claro (captura de tests/fluidez_perf.sh, cenario borrada).
// Era 55% e na C9 a pagina ficava bem mais escura que os Ajustes com o mesmo
// fundo (dono, 05/10: "nos Ajustes ta melhor"). 36%: um pouco acima dos 28%.
#define DET_VEU_BORRADA 0.36f

// Keep an accent-tinted veil until the actual backdrop can fade in.
static void fundoEsperaArte(GfxRect r, float alpha) {
  if (alpha <= .004f) return;
  float cr, cg, cb;
  ajustes_acento(&cr, &cg, &cb);
  gfx_cor(r, 0, NV_COR_FUNDO_R + cr * .12f,
          NV_COR_FUNDO_G + cg * .12f, NV_COR_FUNDO_B + cb * .12f, alpha);
}

// FOLHA + TIRA DE CARTOES do carrossel. A folha e um gfx_cor opaco de tela
// cheia, que gfx_rect transforma em glClear; cada cartao e UM quad opaco
// (GFX_JANELA) com os cantos no SDF. Na abertura a folha sobe sobre a home e
// a janela cresce do cartaz da fileira ate o cartao.
static int fundoCarEspecial(void) {
  const char *arte = arteDe(idx);
  int modo = fundo_modo();
  // Cinema B: a pagina assentada mostra a arte limpa em qualquer Fundo
  // (detalheFundo); o cartao dela tambem.
  if (estiloVitrine() && heroSpecAtivo() && arte && tex_obter_hero(arte) && !arteDetalheEhPoster(idx)) return 0;
  return modo == FUNDO_FROST || (modo == FUNDO_BORRADA && arte && tex_obter_hero(arte) && !arteDetalheEhPoster(idx));
}
// CB-23/CB-24: no Cinema B o cartao e uma janela sobre o hero, com os MESMOS
// veus da pagina (dethero_veus) presos a arte. Nao ha troca de veu ao esticar.
static int carVeusCb(void) {
  return carDesenhaFundo() && estiloVitrine() && heroSpecAtivo() && !fundoCarEspecial();
}
// A arte do hero que chega depois da pagina acende tambem em movimento reduzido
// (e fusao de cena); revela_arte a poria inteira num quadro.
static float heroArteChega(int tem) {
  int red = anim_politica_reduzida;
  float a;
  anim_politica_reduzida = 0;
  a = revela_arte(&revFundo, tem, SDL_GetTicks());
  anim_politica_reduzida = red;
  return a;
}
static void carFundo(void) {
  int veusCb = carVeusCb();
  float s = suave(t), raio, passo, veuPag, veu, a;
  GfxRect h = carBuraco(&raio), tela = { 0, 0, NV_TELA_W, NV_TELA_H };
  float expandida = 1.0f - cartao, chao = veusCb ? 0.0f : expandida, salvaAmb = nv_ambiente_forca;
  const char *arteAtual = arteDe(idx);
  GLuint texAtual = arteAtual ? tex_obter_hero(arteAtual) : 0;
  float arteAlpha = heroArteChega(texAtual != 0);
  int k;
  int comTrailer = trailerFade > 0.005f && trailer_aberto() && !trailer_cheia();
  int especial = !comTrailer && fundoCarEspecial();
  // A FOLHA FECHA EM UM TERCO DA ABERTURA (e abre so no ultimo terco da
  // volta): e quando ela fica opaca que a home deixa de ser desenhada, e home +
  // folha misturada + cartoes no mesmo quadro passava de 40 ms na C9 (medido,
  // 01/10). O video da Apple faz o mesmo: a home some em dois quadros.
  gfx_cor(tela, 0.0f,
          CAR_FOLHA_R + (NV_COR_FUNDO_R - CAR_FOLHA_R) * chao,
          CAR_FOLHA_G + (NV_COR_FUNDO_G - CAR_FOLHA_G) * chao,
          CAR_FOLHA_B + (NV_COR_FUNDO_B - CAR_FOLHA_B) * chao, carFolha());
  passo = h.w + CAR_VAO;
  a = carFolha();
  // A folha cinza vira a base da pagina enquanto o cartao cresce. Assim o
  // GFX_JANELA encontra os mesmos pixels sob a arte ao chegar ao detalhe;
  // a pagina assentada continua usando uma unica passada de arte.
  if (chao > 0.0f) {   // no Cinema B (CB-24) a folha segue lisa ate a janela cobrir a tela
    if (especial) {
      fundo_borrada_veu(DET_VEU_BORRADA);
      fundo_desenhar_modo(fundo_modo(), tela, 0.0f, arteAtual, expandida * a);
      fundo_borrada_veu(-1.0f);
      if (pg > 0.005f) gfx_cor(tela, 0.0f, 0.043f, 0.047f, 0.055f, 0.55f * pg * expandida * a);
      nv_ambiente_forca = 1.0f;
    } else gfx_ambiente(expandida * a);
  }
  if (!especial && !comTrailer)
    fundoEsperaArte(tela, chao * a * (1.0f - arteAlpha));
  // Hero [spec]: a pagina assentada nao tem o veu do cartao, so os veus da
  // prancha (dethero_veus). O do cartao some enquanto os da pagina entram
  // (detail_desenhar), para o quadro em que o cartao assenta ser o mesmo pixel.
  veuPag = especial ? 1.0f : heroSpecAtivo() ? 0.0f : (1.0f - pg) * ajustes_detalhe_veu();
  veu = veusCb ? 0.0f : veuPag + (CAR_VEU - veuPag) * cartao;
  gfx_janela_atual[0] = h.x / NV_TELA_W; gfx_janela_atual[1] = h.y / NV_TELA_H;
  gfx_janela_atual[2] = h.w / NV_TELA_W; gfx_janela_atual[3] = h.h / NV_TELA_H;
  carRevalidar();   // `idx` pode ter andado entre a atualizacao e o desenho
  for (k = 0; k < carN; k++) {
    GfxRect r = { h.x + ((float)k - carOff) * passo, h.y, h.w, h.h };
    const char *arte;
    GLuint tex;
    if (r.x >= NV_TELA_W || r.x + r.w <= 0.0f) continue;
    arte = carIdx[k] >= 0 ? arteDe(carIdx[k]) : NULL;
    tex = arte ? (k == carPos || k == carAplicado ? tex_obter_hero(arte) : tex_obter_hero_quente(arte)) : 0;
    // Os VIZINHOS entram tarde na abertura e saem cedo na volta: por cima da
    // home meio apagada, um cartao grande a meia forca le como borrao.
    { float ak = k == carAplicado ? a : anim_clamp((s - 0.55f) * 2.2f, 0.0f, 1.0f);
      if (ak <= 0.004f) continue;
      // TRAILER NO CARTAO: furo com os cantos do cartao (fora dele a folha
      // opaca fica), a arte apaga por cima com trailerFade quando o primeiro
      // quadro chega, e o veu sozinho (cor r=0) segue por cima do video.
      if (k == carAplicado && trailerFade > 0.005f && trailer_aberto() && !trailer_cheia()) {
        gfx_furo_raio(r, raio / r.h);
        gfx_tex_aspect_atual = tex ? tex_aspecto(arte) : 0.0f;
        if (tex && trailerFade < 0.995f)
          gfx_rect(r, tex, GFX_JANELA, veu, 0.85f * pg, 1.0f - cartao, raio / r.h, 1, 1, 1, ak * (1.0f - trailerFade));
        if (veusCb && cartao<=.01f) cinemaPintar(ak);
        else if (veusCb) dethero_veus_janela(r, raio, r.x - h.x, ak);
        else gfx_rect(r, 0, GFX_JANELA,
                 veu * (1.0f - 0.85f * trailercinema_t(&trailerCinema) * expandida),
                 0.85f * pg, expandida, raio / r.h, 0, 0, 0, ak * trailerFade);
        continue;
      }
      if (!tex && veusCb) {   // a placa dos vizinhos nas pranchas: $bg-neutral
        gfx_cor(r, raio / r.h, GFX_TOK_RGB(NV_C_BG_NEUTRAL), ak * cartao);
        continue;
      }
      if (!tex) {
        // Frost permanece sem arte; nos demais modos o placeholder converge
        // para o mesmo chao do detalhe, inclusive se a imagem ainda decodifica.
        if (especial) gfx_cor(r, raio / r.h, 0.16f, 0.17f, 0.19f, ak * cartao);
        else gfx_cor(r, raio / r.h,
                     NV_COR_FUNDO_R + (0.16f - NV_COR_FUNDO_R) * cartao,
                     NV_COR_FUNDO_G + (0.17f - NV_COR_FUNDO_G) * cartao,
                     NV_COR_FUNDO_B + (0.19f - NV_COR_FUNDO_B) * cartao, ak * cartao);
        continue;
      }
      if (k == carAplicado) ak *= arteAlpha;
      gfx_tex_aspect_atual = tex_aspecto(arte);
      if (arteDetalheEhPoster(carIdx[k]) && expandida > 0.0f) {
        // O cartaz reserva converge para o mesmo encaixe contido da pagina.
        // Duas artes apenas durante esta transicao; assentado usa o detalhe.
        gfx_rect(r, tex, GFX_JANELA, veu, (especial ? pg : 0.85f * pg), expandida,
                 raio / r.h, 1, 1, 1, ak * cartao);
        desenhaArteDetalhe(r, tex, arte, 1,
                          ak * expandida * (1.0f - (especial ? pg : 0.85f * pg)), pg);
        continue;
      }
      if (veusCb && !especial &&
          dethero_janela(r, tex, gfx_tex_aspect_atual, raio, r.x - h.x, 0.85f * pg, expandida, ak)) continue;
      gfx_rect(r, tex, GFX_JANELA, veu, (especial ? pg : 0.85f * pg), expandida,
               raio / r.h, 1, 1, 1, ak * (especial ? 1.0f - 0.002f * expandida : 1.0f));
      if (veusCb) dethero_veus_janela(r, raio, r.x - h.x, ak); }
  }
  nv_ambiente_forca = salvaAmb;
  gfx_tex_aspect_atual = 0.0f;
  gfx_janela_atual[0] = gfx_janela_atual[1] = 0.0f;
  gfx_janela_atual[2] = gfx_janela_atual[3] = 1.0f;
}

// The shared rating island opens through OK on Rate or Your rating.
// 2.1: the corner hint sat on the first section header (Classificação, season
// summary); the mock's "Sua nota" tile is the prompt, so only the open card draws.
static void reacaoPendente(float s) {
  (void)s;
  if (reacao_detalhe_visivel()) reacao_detalhe_dica(cat_item(idx), 0.0f);
}

// O FUNDO DA PAGINA DO TITULO, inteiro, numa funcao so.
//
// Tudo o que pinta ATRAS do conteudo passa por aqui: o chao #0D0D0D (quando a
// home ainda aparece por baixo), a arte do titulo com a vinheta, o apagar para
// 15% quando a pagina rola, o furo do trailer de fundo e o carrossel da
// Dinamica. E o caso "Arte" do ajuste Fundo (Arte / Arte borrada / Frost) que
// esta nascendo em outro ramo (fundo.h, fundo_desenhar): quando os dois se
// juntarem, a troca e AQUI e em mais lugar nenhum. O conteudo da pagina nao
// depende da arte nitida para ter contraste — o veu de leitura do heroi
// (veuLeitura) e desenhado por cima, fora desta funcao.
// Retorna 1 apenas se o snapshot ja trouxe tambem os veus do hero.
// A arte trocada com a pagina aberta (previa de "Trocar arte") funde sobre a que
// estava: a nova so chega aqui com a textura pronta. Devolve quanto da nova ja
// cobre; < 1 pede a antiga por baixo.
#define ARTE_CRUZA_MS 200.0f
static struct { char de[600], para[600]; int idx, poster; Uint32 em; } arteCruza = { .idx = -1 };
// "Trocar arte": o texto da pagina sai na primeira metade, e so entao a folha
// escreve o logo e a grade no mesmo lugar.
static float trocaSaiTexto(void) { return anim_clamp(1.0f - 2.2f * trocaarte_visivel(), 0.0f, 1.0f); }
static float arteCruzaPasso(const char *arte, int poster, int tem) {
  if (!arte || !tem) return 1.0f;
  if (arteCruza.idx != idx || strcmp(arteCruza.para, arte)) {
    int mesma = arteCruza.idx == idx && !poster && !arteCruza.poster && arteCruza.para[0];
    snprintf(arteCruza.de, sizeof arteCruza.de, "%s", mesma ? arteCruza.para : "");
    snprintf(arteCruza.para, sizeof arteCruza.para, "%s", arte);
    arteCruza.idx = idx; arteCruza.poster = poster; arteCruza.em = SDL_GetTicks();
  }
  if (!arteCruza.de[0]) return 1.0f;
  float t = (SDL_GetTicks() - arteCruza.em) / (anim_politica_reduzida ? FUSAO_REDUZIDA_MS : ARTE_CRUZA_MS);
  if (t >= 1.0f || !tex_obter_hero(arteCruza.de)) { arteCruza.de[0] = 0; return 1.0f; }
  return t * t * (3.0f - 2.0f * t);
}
static int detalheFundo(float s) {
  // No hero [spec] em tela cheia a arte (ou a base que a espera) ja cobre tudo:
  // o chao seria mais uma tela pintada enquanto a home ainda esta por baixo.
  float opac = paginaOpac();
  GfxRect origem;
  home_hero_rect(&origem.x, &origem.y, &origem.w, &origem.h);
  int cheia = heroSpecAtivo() && origem.x <= 0.5f && origem.y <= 0.5f &&
              origem.x + origem.w >= NV_TELA_W - 0.5f && origem.y + origem.h >= NV_TELA_H - 0.5f;
  if (!cheia && !detail_cobre_tela() && !carDesenhaFundo()) {
    GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
    gfx_cor(tela, 0.0f, NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B, opac);   // #0d0d0d, o fundo do web
    // Imersiva: a MESMA luz que main.c pinta depois do clear, subindo junto
    // com o fundo. Sem ela, no quadro em que o detalhe passa a cobrir a tela
    // (a home deixa de ser desenhada) a luz de baixo aparecia de uma vez.
    gfx_ambiente(opac);
  }
  gfx_sem_recorte();

  // --- backdrop full-bleed --------------------------------------------------
  // A arte ocupa a tela desde o primeiro quadro e so ganha opacidade (o hero
  // da home ja mostrava a mesma arte: o fundo CONTINUA, nao troca). Quem se
  // move sao as fileiras da home, que descem (home_desenhar le
  // detail_progresso).
  //
  // AJUSTES > FUNDO (fundo.h), como no mockup Glass UI (quadro "Detalhe"):
  //   Arte          a arte nitida; ao rolar ela SAI (o mockup rola a arte para
  //                 fora e o resto da pagina fica no #0b0c0e liso);
  //   Arte borrada  a arte desfocada atras de tudo, e a arte nitida no topo
  //                 a direita, vazando nas bordas (a mascara do .hero); ao
  //                 rolar as cores ficam, sob um veu (o .dt-cobre do imersivo);
  //   Frost         a superficie fosca no acento, com a mesma arte no topo.
  // Os tres levam o veu de leitura por cima (veuLeitura, fora daqui).
  GfxRect alvo; float aEntrada;
  backdropRect(&alvo, &aEntrada);
  const char *arte = arteDe(idx);
  if (carDesenhaFundo()) { carFundo(); return 0; }
  // The zoom and settled page share the same base, background mode and veil.
  // Keep the tinted base while artwork decodes; reveal it without a black frame.
  if (!detalheRetrato() && !heroServidor()) {
    if (heroSpecAtivo()) alvo.y -= rolagemSubida();
    else {
      alvo.y -= scrollY * .32f;
      aEntrada *= anim_clamp(1.0f - scrollY / 1800.0f, 0, 1);
    }
  }
  int artePoster = arteDetalheEhPoster(idx);
  int modo = fundo_modo();
  // Com o trailer de fundo tocando, o video e o hero: o caminho de sempre.
  int comTrailer = trailerFade > 0.005f && trailer_aberto() && !trailer_cheia();
  // Backdrop em tela cheia: pede o teto de 1920.
  GLuint tex = arte ? tex_obter_hero(arte) : 0;
  // Chegou com a pagina mal comecando: quem a acende e a propria entrada.
  if (tex && opac < 0.15f) revFundo.esperou = 0;
  float arteAlpha = heroArteChega(tex != 0);
  float cruza = comTrailer ? 1.0f : arteCruzaPasso(arte, artePoster, tex != 0);
  if (pg > 0.01f && !detail_cobre_tela()) {
    GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
    gfx_cor(tela, 0.0f, NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B, pg);
  }
  // HERO [spec] (srj7l): no topo a arte e LIMPA (cover, sem a vinheta legada) e
  // Os veus da prancha são aplicados depois da arte. A rolagem preserva o
  // backdrop disponível e o desenho de reserva cobre a falta de imagem.
  if (heroSpecAtivo() && !comTrailer && tex && !artePoster) {
    if (cbAtivo() && !saindo && s == 1.0f &&
        !rolagemTransitando() && arteAlpha == 1.0f && aEntrada == 1.0f && cruza == 1.0f &&
        alvo.x == 0 && alvo.y == 0 && alvo.w == NV_TELA_W && alvo.h == NV_TELA_H &&
        cinemaVeu == 0 &&
        gfx_fundo_fixo_tom(tex, tex_aspecto(arte), -1, veuTemperatura(), cbFundoFixo)) return 1;
    fundoEsperaArte(alvo, aEntrada * (1.0f - arteAlpha));
    if (cruza < 1.0f) desenhaArteDetalhe(alvo, tex_obter_hero(arteCruza.de), arteCruza.de, 0, arteAlpha * aEntrada, pg);
    desenhaArteDetalhe(alvo, tex, arte, 0, arteAlpha * aEntrada * cruza, pg);
    return 0;
  }
  // Frost independe da textura; a arte e apenas a camada opcional do topo.
  if (modo == FUNDO_ARTE || comTrailer ||
      (modo != FUNDO_FROST && (artePoster || !tex))) {
    if (!comTrailer) fundoEsperaArte(alvo, aEntrada * (1.0f - arteAlpha));
    if (tex && cruza < 1.0f)
      desenhaArteDetalhe(alvo, tex_obter_hero(arteCruza.de), arteCruza.de, 0, arteAlpha * aEntrada * (1.0f - 0.85f * pg), pg);
    if (tex) desenhaArteDetalhe(alvo, tex, arte, artePoster,
                               arteAlpha * aEntrada * cruza * (1.0f - 0.85f * pg), pg);
    return 0;
  }
  { GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
    fundo_borrada_veu(DET_VEU_BORRADA);
    fundo_desenhar_modo(modo, tela, 0.0f, arte, aEntrada);
    fundo_borrada_veu(-1.0f);
    // Ao rolar: o veu do .dt-cobre do imersivo (50-60%) por cima das cores.
    if (pg > 0.005f) gfx_cor(tela, 0.0f, 0.043f, 0.047f, 0.055f, 0.55f * pg * aEntrada); }
  // A arte nitida do topo, vazando nas bordas (o GFX_DETALHE com o caminho
  // "vazar": alfa = 1 - vinheta, em vez de misturar no #0d0d0d).
  if (tex && (1.0f - pg) * aEntrada > 0.005f) {
    if (artePoster) {
      desenhaArteDetalhe(alvo, tex, arte, 1, aEntrada * (1.0f - pg), pg);
      return 0;
    }
    float salva = nv_ambiente_forca;
    nv_ambiente_forca = 1.0f;
    gfx_tex_aspect_atual = tex_aspecto(arte);
    // ALFA 1 NO TOPO PARADO: com o fundo (a luz imersiva, ou o Frost adiado,
    // gfx_luz_canal_adiar) ainda intacto embaixo, o GFX_DETALHE le o fundo pelo
    // uAmb e sai OPACO numa passada so — o fundo deixa de ser uma tela pintada
    // e a arte, uma tela misturada por cima (TCL, 2.0.1: topo da pagina a
    // ~30 fps, clr 22 ms + swap 21 ms). O teto de 0,998 que havia aqui
    // obrigava o caminho misturado; sem fundo intacto o caminho continua o
    // misturado (o "vazar"), com alfa 1 em vez de 0,998.
    gfx_rect(alvo, tex, GFX_DETALHE, 1.0f, 0, 1, 0.0f, 0, 0, 0, arteAlpha * aEntrada * (1.0f - pg));
    gfx_tex_aspect_atual = 0.0f;
    nv_ambiente_forca = salva;
  }
  return 0;
}

// A ILHA "MAIS OPCOES" por cima da pagina, ancorada no "..." onde ele foi
// desenhado neste quadro. Rolou a pagina (nivel 1) com ela fechando: some.
static void maisDesenhar(void) {
  if (detmais_aberto() && nivel != 0) detmais_fechar();
  detmais_estilo_cb(cbAtivo());   // CB-22: a caixa do Cinema B
  detmais_desenhar(maisAncora, trocaSaiTexto());
}

static void detail_desenhar_(Uint32 agora) {
#ifdef NV_TOUCH_UI
  toqueDetalheSincronizarModo();
#endif
  if (!aberto) return;
  amigostitulo_atualizar();   // barato: so remonta quando o feed social mudou
  // COR VIVA: a pagina do titulo manda na cor, acima da home que pode estar
  // desenhada por baixo (a prioridade resolve o mesmo quadro). A chave e a
  // MESMA arte que o fundo pede em tela cheia logo abaixo.
  { const char *cv = arteDe(idx), *lg = logoDe(idx);
    if (cv) corviva_definir(cv, CORVIVA_DETALHE);
    if (lg) corviva_definir_logo(lg, CORVIVA_DETALHE); }
  float s = suave(t), a2 = fase2();

  // TRAILER EM TELA CHEIA: a tela inteira e furo, nada da pagina por cima.
  // No .tpk, ate o recorte do zoom assentar (trailer_mostra_video, #178),
  // preto opaco no lugar do furo: o plano ja pode ter o quadro inteiro com
  // tarja, e ele e que nao deve aparecer. Na LG e no .wgt, o furo de sempre.
  if (trailer_cheia()) {
    GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
    gfx_sem_recorte();
    if (trailer_mostra_video()) gfx_furo(tela);
    else gfx_cor(tela, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
    { const CatItem *ct = cat_item(idx);
      // Cinema B (CB-10): a moldura da secao Trailers, quando o video veio dela.
      if (cbTrailerCheia()) {}
      // Hero [spec] (ZnzeM): a moldura nova, com a busca de 10 s nas dicas,
      // em todo alvo nativo (webOS incluso: a moldura mede pela tela ativa).
      else if (heroSpecAtivo()) {
        float osd = foco_vivo_k(&trailerCheioNome, 0, trailer_osd_visivel(), 16.0f);
        if (osd > .002f) {
          DetHeroTrailer tr;
          tr.serie = ct ? ct->titulo : "";
          { char nm[96];
            int kk = -1, f = trailer_fonte_tocando(nm, sizeof nm, &kk);
            snprintf(trailerCheioNome, sizeof trailerCheioNome, "%s", nm[0] ? nm : i18n("Trailer"));
            tr.nome = trailerCheioNome;
            tr.k = f == TRF_YOUTUBE && kk >= 0 ? kk + 1 : 0;
            tr.n = f == TRF_YOUTUBE && kk >= 0 ? extras_n_trailers() : 0; }
          tr.pos = trailer_posicao(); tr.dur = video_duracao();
          tr.pausado = trailer_pausado();
          dethero_trailer_moldura(&tr, osd);
        }
      } else
      trailer_osd_desenhar(ct ? ct->titulo : "", 1.0f); }
    return;
  }
#ifdef NV_TOUCH_UI
  for (int r = 0; r < N_SECOES; r++) toqueSec[r].regiao.w = 0;
  toquerol_vincular(&toqueDetalhe, (GfxRect){0, 0, NV_TELA_W, NV_TELA_H}, gfx_escala(),
                   0, docFim - NV_TELA_H, 1, &scrollY);
  if (t > .99f && !saindo) ponteiro_rolagem(toqueDetalheRolar);
#endif
  float cbVisHero = cbVis;
  int secaoCb = cbAtivo() && !corpoSobArte() ? cbIniciarQuadro() : -1;
  if (secaoCb >= 0 && cbVis == 1.0f && nivel && !saindo && !carDesenhaFundo() &&
      !gfx_transformado() && gfx_opacidade_grupo == 1.0f && !gfx_modos_desligados) {
    // cbFundo comeca com uma base opaca de tela inteira. Manter a textura
    // do hero quente para a volta, sem repintar a arte e os veus escondidos.
    gfx_sem_recorte();
    const char *hero = arteDe(idx);
    GLuint tex = hero ? tex_obter_hero(hero) : 0;
    heroArteChega(tex != 0);
  } else {
    int veusFixos = detalheFundo(s);
    float veus = carro ? carFolha() : paginaOpac();   // os veus andam presos a arte
    if (heroSpecAtivo() && !carDesenhaFundo()) rolagemVeus(veus, veusFixos);
    else if (heroSpecAtivo() && !fundoCarEspecial() && !carVeusCb()) cinemaPintar(veus * anim_suave(1.0f - cartao));
  }
  if (heroSpecAtivo() && !estiloPalco() && !estiloVitrine() && !rolagemTransitando() && pg > .85f)
    rolagemLogo(a2 * rolagemPouso * anim_clamp((pg-.85f)/.15f,0,1));
#ifdef NV_DESKTOP_UI
  if (layout_desktop_ativo() && !heroServidor() && !carDesenhaFundo() && trailerFade<.005f) {
    // The Mac board keeps art above the fold and a quiet floor under captions.
    // Use the existing dithered scrims and honor the background darkness setting.
    float veil=s*ajustes_detalhe_veu(), edge=fmaxf(0,NV_TELA_H*.75f-scrollY);
    gfx_veu_css((GfxRect){0,0,NV_TELA_W,NV_TELA_H},2,1,.78f,.82f*veil);
    gfx_veu_css((GfxRect){0,-scrollY,NV_TELA_W,NV_TELA_H*.75f},0,0,.65f,.98f*veil);
    gfx_cor((GfxRect){0,edge,NV_TELA_W,NV_TELA_H-edge},0,0,0,0,.98f*veil);
  }
#endif
  if (heroServidor()) {
    // Full-screen reading scrim follows the page reveal and scroll.
    gfx_cor((GfxRect){0, 0, NV_TELA_W, NV_TELA_H}, 0,
            .025f, .031f, .038f, .44f * s * (1 - pg));
  }
  // O veu de leitura do heroi: fora do fundo, para valer sobre qualquer fundo
  // (arte nitida, borrada ou frost). Sai com a rolagem, com o modo cinema do
  // trailer e no cartao do carrossel (que tem o veu proprio).


  // O hero ROLA com o documento: ele nao some nem e substituido por um
  // cabecalho fixo. Era isso que fazia a pagina do port parecer outra tela em
  // vez da mesma tela rolada.
  // O conteudo SOBE para o lugar enquanto aparece, no lugar de so surgir: e a
  // contraparte do texto da home, que desce e apaga. Junto, le como um bloco
  // trocando de arranjo, que e o que o dono pediu.
  { float c = trailercinema_t(&trailerCinema);
    // Modo cinema: o bloco desce 220 px enquanto apaga; o logo pequeno entra
    // no canto de baixo. As duas molas sao a mesma, entao o cruzamento e limpo.
    // Com "Trocar arte" aberta o texto da pagina sai e fica a arte: o que se
    // escolhe e o fundo, e ele precisa da tela (a tela desenha o logo).
    float ta = trocaarte_visivel();
    // PORTAO (#172): ver gateHero. Ate revelar, o bloco e desenhado com opacidade
    // ~0 so para rasterizar as linhas; `pend` diz quantas o orcamento recusou.
    float gh = textogate_aberto(&gateHero) ? 1.0f : 0.0f;
    { int pend0 = txt_pendentes;
      float k = (1.0f - c) * trocaSaiTexto();
      if (heroSpecAtivo()) k *= 1.0f-c;
      if (gh > 0.0f) {
        float f = textogate_passo(&gateHero, 0, SDL_GetTicks());
        if (heroSobreEm) {
          float falta = (float)(SDL_GetTicks() - heroSobreEm), espera = anim_politica_reduzida ? 60.0f : 110.0f;
          float e = anim_clamp((falta - espera) / (anim_politica_reduzida ? 60.0f : 150.0f), 0.0f, 1.0f);
          if (e >= 1.0f) heroSobreEm = 0;
          f *= e * e * (3.0f - 2.0f * e);
        }
        float aCar = 1.0f, dyCar = 0.0f;
        if (carro) {
          // O texto e do titulo MONTADO e anda com o cartao dele na tira:
          // apaga conforme se afasta do centro e entra quando o novo assenta.
          float raio, passo;
          GfxRect hb = carBuraco(&raio);
          passo = hb.w + CAR_VAO;
          // hb.x - CAR_X*cartao e so o voo da abertura (0 assentado); o lugar
          // do texto segue carTxt: expandir leva a coluna para a margem
          // da pagina, junto com a arte.
          heroDx = (hb.x - CAR_X * cartao) + ((float)carAplicado - carOff) * passo +
                   (CAR_X + CAR_TEXTO_PAD - 96.0f) * carTxt;
          dyCar = (heroSpecAtivo() ? NV_TELA_H - CAR_BAIXO - CAR_TEXTO_BASE - dethero_piso()
                                   : -CAR_TEXTO_SOBE) * carTxt;
          aCar = anim_clamp(1.0f - fabsf(carOff - (float)carAplicado) * 4.0f, 0.0f, 1.0f);
        }
        // 2.1 TV: the bottom-anchored info would peek at the top edge once the
        // first section is focused (scroll 870); it fades out on the way up.
        float aRola = detalheRetrato() ? 1.0f : anim_clamp(1.0f - (scrollY - 500.0f) / 340.0f, 0.0f, 1.0f);
        float dyHero = -scrollY;
        if (heroSpecAtivo()) {
          dyHero = -rolagemSubida();
          aRola = rolagemTransitando() ? anim_clamp(1-rolagemEntrada/.4f,0,1) : 1-pg;
          if (nivel && !rolagemTransitando() && !anim_politica_reduzida) aRola = 0;
          // Cinema B: o hero apaga sob a secao, sem rolar.
          if (cbAtivo()) {   // M-18: o bloco sobe 48 px e some antes de a secao assentar
            dyHero = anim_politica_reduzida ? 0.0f : -cbVis * 2.0f * (float)NV_MOTION_ENTER_DY;
            aRola = anim_clamp(1.0f - cbVis * (anim_politica_reduzida ? 2.0f : 1.6f), 0.0f, 1.0f);
          }
          // B-02/RYnu5: com o foco na barra de abas das Tabs/vitrine o hero
          // NAO apaga — ele e o fundo vivo da barra (pg fica em 0).
          if (nivel && (estiloTabs() || estiloVitrine()) && foco.fileira == SEC_ABAS_INFO &&
              rolagemAba < 0 && pg < .05f) aRola = 1.0f;
        }
        // B-01/S-01 (UWN9a): nas Tabs e na vitrine o hero sobe 100 px em
        // repouso, abrindo a faixa da barra/cartoes na base sem cobrir a
        // sinopse. A rolagem continua mandando assim que entra.
        // O erguimento vale no hero E na barra de abas: com o foco nos chips a
        // sinopse nao pode invadir a faixa da barra (RYnu5) — o bloco inteiro
        // sobe os mesmos 100 px. So a rolagem o devolve.
        // Tabs: o hero sobe 100 px em repouso e com o foco na barra, abrindo
        // a faixa dos chips sem cobrir a sinopse. Na vitrine NAO: a coluna
        // pWA1G ancora no topo (y 190) por si mesma, e os cartoes ricos da
        // base nunca disputam com ela.
        float dyEstilo = heroSpecAtivo() && estiloTabs() &&
                         (!nivel || (foco.fileira == SEC_ABAS_INFO && rolagemAba < 0)) ? -100.0f : 0.0f;
        heroWeb(a2 * k * f * aCar * aRola, dyHero + dyEstilo + (saindo ? (1.0f - a2) * NV_TELA_H * 0.05f : 0.0f) + c * NV_CINEMA_DESCE + dyCar);
        heroDx = 0.0f;
      } else {
        heroWeb(NV_TXTGATE_AQUECER, -scrollY + NV_TELA_H * 0.05f);
        textogate_passo(&gateHero, txt_pendentes - pend0,
                        SDL_GetTicks());
      } }
    if (c > 0.005f) logoCinema(c * a2);
    if (ta > 0.005f) trocaarte_desenhar(logoDe(idx)); }


  if (corpoSobArte()) return;
  // Cinema B: uma secao por tela por cima do hero; as camadas modais seguem.
  if (cbAtivo()) {
    // CB-24: no carrossel a dica de Episodios so entra no fim da abertura
    // (de 60 % da janela em diante).
    if (!nivel && cbVisHero < 0.999f)
      cbDicaHero(a2 * (1.0f - cbVisHero) * trocaSaiTexto() * (carro ? anim_clamp((1.0f - cartao - 0.6f) / 0.4f, 0.0f, 1.0f) : 1.0f));
    cbDesenhar(secaoCb);
    if (pessoaAberta) { ponteiro_camada(); desenhaPessoa(s); }
    if (colListaAberta || colListaEntrada > .005f) { ponteiro_camada(); cbListaSaga(s); }   // CB-12 · CF-13
    if (cbRwTeclado && teclado_aberto()) { ponteiro_camada(); teclado_desenhar(agora); }   // CB-14c
    if (episodios_menu_aberto()) ponteiro_camada();
    if (lowerList || lowerEnter>.005f) desenhaLowerList(s);
    if (studioBrowse && vertudo_aberta()) { ponteiro_camada(); vertudo_desenhar(agora); }
    menuDeVisto(agora);
    maisDesenhar();
    reacaoPendente(s);
    if (amtui_aberta()) { ponteiro_camada(); amtui_desenhar(agora); }
    heroSpecOverlays();
    if (sinopse_aberta()) sinopse_desenhar();
    return;
  }
  if (corpoOculto(ehSerie())) {
    if (pessoaAberta) { ponteiro_camada(); desenhaPessoa(s); }
    if (colListaAberta) { ponteiro_camada(); desenhaListaColecao(s); }
    if (episodios_menu_aberto()) ponteiro_camada();
    maisDesenhar();
    reacaoPendente(s);
    if (amtui_aberta()) { ponteiro_camada(); amtui_desenhar(agora); }
    heroSpecOverlays();
    if (sinopse_aberta()) sinopse_desenhar();
    return;
  }
  if (!heroSpecAtivo()) {
    desenhaEsqueletoEpisodios(a2 > pg ? a2 : pg);
    desenhaEsqueletoElenco(corpoAlpha(a2));
  }
  // As duas fileiras da primeira tela da serie entram com o heroi, e nao com
  // a rolagem (pg fica em 0 com o foco nelas).
  { float aTopo = a2 * (1.0f - trailercinema_t(&trailerCinema)) * trocaSaiTexto();
    for (int r = 0; r < N_SECOES; r++) {
      float e = secaoEntra(r, agora);
      if (e <= 0.0f) continue;
      int sobe = e < .999f && !gfx_transformado();
      if (sobe) gfx_transformar(0, 0, 1, 0, (1 - e) * NV_ENTRA_DY);
      desenhaSecao(r, e * ((ehSerie() && (r == SEC_TEMPORADAS || r == SEC_EPISODIOS))
                      ? (aTopo > corpoAlpha(a2) ? aTopo : corpoAlpha(a2)) : corpoAlpha(a2)), agora);
      if (sobe) gfx_sem_transformar();
    } }
  // POR CIMA de tudo: a ficha e outra tela, nao uma secao desta.
  // O ponteiro (#99) nao alcanca a pagina por baixo de nenhuma das duas.
  if (pessoaAberta) { ponteiro_camada(); desenhaPessoa(s); }
  if (colListaAberta || colListaEntrada>.005f) {
    float previousAlpha=gfx_opacidade_grupo;
    ponteiro_camada();
    gfx_transformar(NV_TELA_W*.5f,NV_TELA_H*.5f,.96f+.04f*colListaEntrada,0,24*(1-colListaEntrada));
    gfx_opacidade_grupo*=colListaEntrada;
    desenhaListaColecao(s);
    gfx_opacidade_grupo=previousAlpha; gfx_sem_transformar();
  }
  // E o menu de visto por cima da ficha tambem: ele e o ultimo a abrir.
  if (episodios_menu_aberto()) ponteiro_camada();
  if (lowerList || lowerEnter>.005f) desenhaLowerList(s);
  if (studioBrowse && vertudo_aberta()) { ponteiro_camada(); vertudo_desenhar(agora); }
  if (comInteiro>=0) {
    int ep=ehSerie() && comentEp;
    GfxRect folha={240+(NV_TELA_W-NV_LAYOUT_REAL_W)*0.5f,220+(NV_TELA_H-NV_LAYOUT_REAL_H)*0.5f,1440,640};
    gfx_cor((GfxRect){0,0,NV_TELA_W,NV_TELA_H},0,0,0,0,.42f*s);
    plrui_material(folha,30,0,s);
    const char *nome=ep ? extras_comentario_ep_usuario(comInteiro) : extras_comentario_usuario(comInteiro);
    const char *texto=ep ? extras_comentario_ep_texto(comInteiro) : extras_comentario_texto(comInteiro);
    txt_desenhar_alpha(txt_linha(TXT_HEADLINE,nome,240,242,246,255),folha.x+48,folha.y+40,s);
    txt_bloco(TXT_DET_META2,texto,220,224,232,folha.x+48,folha.y+110,folha.w-96,36,s,12);
  }
  menuDeVisto(agora);
  maisDesenhar();
  reacaoPendente(s);
  if (amtui_aberta()) { ponteiro_camada(); amtui_desenhar(agora); }
  // Tabs e Showcase: a barra de abas/entradas fixa na base do hero. No hero
  // (nivel 0) ela e a ponte para as secoes; depois da entrada, a linha
  // canonica dentro do documento assume.
  if ((estiloTabs() || estiloVitrine()) && heroSpecAtivo()) estiloBarraAbas(a2);
  heroSpecOverlays();
  if (sinopse_aberta()) sinopse_desenhar();
}

static void ultimoEpisodio(int *t, int *e) {
  int nt, ti;
  *t = *e = 0;
  if (!ehSerie()) return;
  nt = extras_n_temporadas();
  for (ti = nt - 1; ti >= 0; ti--) {
    int num = extras_temporada_numero(ti), ne = extras_n_eps(ti);
    if (num <= 0 || ne <= 0) continue;     // especiais (T0) nao fecham a serie
    *t = num; *e = extras_ep_numero(ti, ne - 1);
    return;
  }
}

// Revalidated on every read, not only in detail_atualizar: app.c reads the
// index for the source search and Play earlier in the same frame, and a
// catalogue rebuild in between left it on whoever took the old slot for that
// frame (another title's sources, then Play started that title).
int detail_indice(void) { if (aberto) revalidarIdx(); return idx; }
int detail_tem_servidores(void) { return aberto && servidoresDisponiveis; }
static int retomadaMesmoAlvo(int confirmado) {
  if (!detail_ciclo() || confirmado != pedAlvoTem) return 0;
  if (!confirmado && !nv_perfil_fonte_atual(pedRetomarAlvo.perfilRetomar)) return 0;
  const char *id = confirmado ? pedAlvoImdb : pedRetomarAlvo.imdb;
  const char *tipo = confirmado ? pedAlvoTipo : pedRetomarAlvo.tipo;
  unsigned origem = confirmado ? pedAlvoCiclo : pedRetomarAlvo.cicloRetomar;
  const CatItem *ci = cat_item(detail_indice());
  if (origem != detail_ciclo() || !id[0] || strcmp(idxImdb, id) ||
      !maisMesmaObra(ci, id, tipo) ||
      (idxTemCopia && !maisMesmaObra(ci, idxImdb, idxCopia.tipo))) return 0;
  int tt = confirmado ? pedAlvoT : pedRetomarAlvo.t;
  int ee = confirmado ? pedAlvoE : pedRetomarAlvo.e;
  if (!strcmp(tipo, "movie")) return tt == 0 && ee == 0 && (confirmado || temInicio());
  if (!maisEhSerie(tipo) || tt < 0 || ee <= 0) return 0;
  // O episodio confirmado na orbita e o alvo travado que o roteador recebe,
  // mesmo quando o primario do hero aponta para outro episodio.
  if (confirmado && pedAlvoOrbita) return 1;
  int atualT, atualE, de;
  return ehSerie() && episodioAlvo(&atualT, &atualE, &de) && tt == atualT && ee == atualE &&
         (confirmado || de == 2); // mesmo criterio de temInicio, na mesma leitura do T/E
}
// O Retomar do primario segue o foco. Se perdeu a identidade do gesto, ele
// expira por inteiro. Uma confirmacao ja tem alvo travado e o roteador ainda
// pode reancorar a obra em outro slot. O Play comum nunca passa por esse filtro.
static int pedidoReproducaoAtual(void) {
  if (pedReproduzir == PED_RETOMAR_PRIMARIO && !retomadaMesmoAlvo(0)) {
    pedReproduzir = 0;
    pedReproduzirExterno = 0;
  }
  return pedReproduzir;
}
int detail_retomar_explicito(void) {
  if (pedReproduzirExterno || pedDoInicio) return 0;
  if (pedReproduzir == PED_RETOMAR_CONFIRMADO) return retomadaMesmoAlvo(1);
  return pedidoReproducaoAtual() == PED_RETOMAR_PRIMARIO;
}
const char *detail_fala_pendente(void) { return pedReproduzir == 2 ? seriefrases_texto(cbCiFoco) : NULL; }
int detail_pediu_reproduzir(void) {
  int v = pedidoReproducaoAtual();
  pedReproduzir = 0;
  pedReproduzirExterno = 0;
  return v && aberto && !saindo;
}
// Pedido de reproducao vindo de FORA da tela (OK no card de "Continuar
// assistindo", issue #93): o quadro seguinte cai no mesmo ramo de
// detail_pediu_reproduzir do app.c, com a pagina ja aberta por baixo.
// Preserve an already-queued Detail user Play over router requests.
void detail_pedir_reproduzir(void) { if (aberto && !saindo && !pedReproduzir) { pedReproduzir = 1; pedReproduzirExterno = 1; } }
// "Do inicio" pedido de fora (O3-01): o quadro seguinte consome em app.c.
void detail_pedir_do_inicio(void) { if (aberto && !saindo) pedDoInicio = 1; }
int detail_pedido_usuario_pendente(void) {
  return aberto && !saindo && ((pedidoReproducaoAtual() && !pedReproduzirExterno) || pedDoInicio);
}
extern __attribute__((weak)) void farolsinal_uso_limpar_alvo(const CatItem *ci);

int detail_pediu_abrir(void) {
  int v = pedAbrir;
  pedAbrir = -1;
  if (v >= 0 && farolsinal_uso_limpar_alvo) farolsinal_uso_limpar_alvo(NULL);
  return v;
}
int detail_credito_episodio(int *temp, int *epis) {
  int origem = 0, reassistindo;
  if (!aberto || saindo || pessoaAberta) return -1;
  if (!episodioPadrao(temp, epis, &origem)) return 0;
  // Episodio pedido (1), parado no meio (2) ou reassistida aberta valem na hora.
  // O primeiro da serie (0) e o que sai das marcas desta TV (3) so depois que o
  // Trakt respondeu: as marcas podem ser so parte do historico, e quem parou em
  // T3E5 recomecaria em T1E1 ou logo depois do ultimo visto aqui.
  // Reassistida sem nada feito ainda e o primeiro da lista, como o caso 0.
  if (origem == 1 || origem == 2) return 2;
  reassistindo = rewatch_ativa(cat_item(idx)->imdb);
  if (!reassistindo && trakt_ativo() && !extras_progresso_pronto() && extras_carregando()) return 0;
  return origem == 3 && (!reassistindo || rewatch_feitos(cat_item(idx)->imdb) > 0) ? 2 : 1;
}
int detail_credito_toca(const CatItem *c) {
  return creditotoca_tomar(&tocaCredito, c ? c->imdb : NULL, c ? c->tmdb : 0, c ? c->tipo : NULL);
}
void detail_trilha_notar(void) { trilhaPendente = 1; }
void detail_volta_notar(int novo) {
  int trilha = trilhaPendente;
  trilhaPendente = 0;
  if (trilha) trilhaVolta = nVolta;
  if (voltando) { voltando = 0; return; }       // esta troca E a volta: nao empilha
  if (!aberto || saindo || (!trilha && novo == idx) || idx < 0) return;
  if (nVolta == (int)(sizeof voltaPilha / sizeof *voltaPilha)) {
    memmove(voltaPilha, voltaPilha + 1, sizeof voltaPilha - sizeof *voltaPilha);
    memmove(voltaEstado,voltaEstado+1,sizeof voltaEstado-sizeof *voltaEstado);
    nVolta--;
  }
  voltaEstado[nVolta].fileira=foco.fileira; voltaEstado[nVolta].coluna=foco.coluna;
  voltaEstado[nVolta].nivel=nivel; voltaEstado[nVolta].botao=botao;
  voltaEstado[nVolta].temporada=temporada; voltaEstado[nVolta].aba=abaInfo;
  voltaEstado[nVolta].cbSec = cbAtivo() ? cbSecao() : -1;
  voltaEstado[nVolta].cbItem = cbItemSecao();
  voltaEstado[nVolta].cbAba = cbAtivo() ? cbAbaSecao() : 0;
  voltaEstado[nVolta].y=scrollY;
  memcpy(voltaEstado[nVolta].colunas,foco.colunaLembrada,sizeof voltaEstado[nVolta].colunas);
  voltaPilha[nVolta++] = idx;
  if (trilha) trilhaVolta = nVolta;
}
// Consume only on the same title that received the request.
// O pedido com a identidade: id e tipo do titulo em que ele foi feito, se a
// pagina ainda e esse titulo (a mesma regra de detail_pediu_assistido).
int detail_pediu_assistido_alvo(char *imdb, size_t n, char *tipo, size_t nt) {
  return detail_pediu_assistido_intencao(imdb, n, tipo, nt, NULL);
}
int detail_pediu_assistido_intencao(char *imdb, size_t n, char *tipo, size_t nt, int *marcar) {
  const CatItem *ci;
  int v = pedAssistido, intencao = pedAssistidoIntencao;
  char id[sizeof pedAssistidoId], tp[sizeof pedAssistidoTipo];
  if (marcar) *marcar = -1;
  // CHAMADO A CADA QUADRO (app.c): sem pedido, ou com a ficha fechada, nada
  // mais — nem revalidarIdx, que com a ficha fechada poderia reinserir no
  // catalogo o ultimo titulo aberto (cat_acrescentar da copia).
  if (!v) return 0;
  pedAssistido = 0; pedAssistidoIntencao = -1;
  snprintf(id, sizeof id, "%s", pedAssistidoId);
  snprintf(tp, sizeof tp, "%s", pedAssistidoTipo);
  pedAssistidoId[0] = pedAssistidoTipo[0] = 0;
  if (!aberto || saindo) return 0;
  revalidarIdx();
  ci = cat_item(idx);
  // A OBRA DA PAGINA (id + tipo da abertura, ou o tipo incerto confirmado
  // serie), nao o slot relido: o filme homonimo republicado no indice nao e
  // esta pagina, e a serie dela segue valendo pelo pedido.
  if (idxImdb[0] && idxTemCopia) {
    if (strcmp(idxImdb, id) || (tp[0] && !maisTipoDaObra(tp, idxCopia.tipo))) return 0;
  } else if (!ci || strcmp(ci->imdb, id) || (tp[0] && strcmp(ci->tipo, tp))) return 0;
  if (imdb && n) snprintf(imdb, n, "%s", id);
  if (tipo && nt) snprintf(tipo, nt, "%s", tp[0] ? tp : idxTemCopia ? idxCopia.tipo : ci ? ci->tipo : "");
  if (marcar) *marcar = intencao;
  return 1;
}
int detail_pediu_assistido(void) {
  const CatItem *ci;
  int v = pedAssistido;
  char id[sizeof pedAssistidoId];
  pedAssistido = 0; pedAssistidoIntencao = -1;
  snprintf(id, sizeof id, "%s", pedAssistidoId);
  pedAssistidoId[0] = 0;
  ci = cat_item(idx);
  return v && ci && !strcmp(ci->imdb, id);
}
int detail_pediu_marcar(void)     { int v = pedMarcar;     pedMarcar = 0;     return v; }
int detail_pediu_amigos(char *imdb, size_t tam) {
  const CatItem *c = cat_item(idx);
  if (!pedAmigos) return 0;
  pedAmigos = 0;
  if (imdb && tam) snprintf(imdb, tam, "%s", c ? c->imdb : "");
  return 1;
}
int detail_fonte_servidor(void) { int p = fonteServidorPedida; fonteServidorPedida = -1; return p; }
int detail_pediu_fontes(void)     { int v = pedFontes;     pedFontes = 0;     return v; }
int detail_pediu_relogio(void) { int p = pediuRelogio; pediuRelogio = 0; return p; }
static void f10SalvarFocoDetalhe(void) {
  int n = nBotoes();
  f10RetFoco.ativo = 1;
  f10RetFoco.nivel = nivel;
  f10RetFoco.botao = botao;
  f10RetFoco.heroAcao = (nivel == 0 && botao >= 0 && botao < n) ? acaoEm(botao) : -1;
  f10RetFoco.maisAcoes = maisAcoes;
  f10RetFoco.fileira = foco.fileira;
  f10RetFoco.coluna = foco.coluna;
  f10RetFoco.focoVersao = focoVersao;
  f10RetFoco.focoTrava = focoTrava;
  f10RetFoco.focoAmigos = focoAmigos;
  f10RetFoco.focoServidor = focoServidor;
}

static void f10RestaurarFocoDetalheSeVoltou(void) {
  int n, b;
  if (!f10RetFoco.ativo || !aberto || saindo) return;
  if (juntosui_aberta() || !juntosui_cobre_ilha()) return;
  nivel = f10RetFoco.nivel;
  maisAcoes = f10RetFoco.maisAcoes;
  focoVersao = f10RetFoco.focoVersao;
  focoTrava = f10RetFoco.focoTrava;
  focoAmigos = f10RetFoco.focoAmigos;
  focoServidor = f10RetFoco.focoServidor;
  pediuRelogio = 0;
  n = nBotoes();
  if (f10RetFoco.heroAcao >= 0) {
    int achou = -1;
    for (b = 0; b < n; b++) {
      if (acaoEm(b) == f10RetFoco.heroAcao) { achou = b; break; }
    }
    botao = achou >= 0 ? achou : (f10RetFoco.botao < n ? f10RetFoco.botao : (n > 0 ? n - 1 : 0));
  } else {
    botao = (f10RetFoco.botao >= 0 && f10RetFoco.botao < n) ? f10RetFoco.botao : (n > 0 ? n - 1 : 0);
  }
  if (f10RetFoco.fileira >= 0 && f10RetFoco.fileira < N_SECOES) {
    int q = secaoN(f10RetFoco.fileira);
    foco.fileira = f10RetFoco.fileira;
    foco.coluna = (q > 0 && f10RetFoco.coluna >= 0)
                ? (f10RetFoco.coluna < q ? f10RetFoco.coluna : q - 1)
                : 0;
  }
  f10RetFoco.ativo = 0;
}

int detail_relogio_navegavel(void) {
  return aberto && !musicaui_visivel() && !saindo && !sinopse_aberta() && !corpoSobArte() &&
         !trailer_cheia() && !trocaarte_aberto() && !reacao_aberta() &&
         !amtui_aberta() && !detmais_aberto() && !episodios_menu_aberto() &&
         !lowerList && !studioBrowse &&
         !trailerCinema.oculta && !juntosui_cobre_ilha();
}
// O episodio travado com o pedido, se havia um card/menu por tras dele.
// 0/0 = a folha e do titulo (hold no primario, botao "..."): sem trava.
int detail_pediu_fontes_ep(int *t, int *e) {
  int tt = pedFontesT, te = pedFontesE;
  pedFontesT = pedFontesE = 0;
  if (t) *t = tt; if (e) *e = te;
  return tt >= 0 && te > 0;
}
int detail_pediu_explorar(void)   { int v = pedExplorar;   pedExplorar = 0;
                                    pedExplorarSelo = -1; pedExplorarSeloId = 0;
                                    pedExplorarFio[0] = 0; return v; }
int detail_pediu_estilo_pagina(void) { int v = pedEstiloPagina; pedEstiloPagina = 0; return v; }
// Versao com destino: devolve o tipo do selo (FP_SELO_*), o id e o fio que o
// Farol resolveu, para o roteador abrir a toca filtrada (FAROL46B/F).
int detail_pediu_explorar_selo_id(int *tipo, char *fio, size_t capFio, int32_t *seloId) {
  int v = pedExplorar;
  pedExplorar = 0;
  if (tipo) *tipo = pedExplorarSelo;
  if (fio && capFio) snprintf(fio, capFio, "%s", pedExplorarFio);
  if (seloId) *seloId = pedExplorarSeloId;
  pedExplorarSelo = -1;
  pedExplorarSeloId = 0;
  pedExplorarFio[0] = 0;
  return v;
}
int detail_pediu_explorar_selo(int *tipo, char *fio, size_t capFio) {
  return detail_pediu_explorar_selo_id(tipo, fio, capFio, NULL);
}
// "Reproduzir desde o inicio" ainda cai no mesmo caminho do primario: o
// roteador so sabe abrir o player no ponto salvo. Consumir o pedido aqui evita
// que ele fique pendurado.
int detail_pediu_alvo_travado(char *imdb, size_t n, int *t, int *e, unsigned *ciclo) {
  return detail_pediu_alvo_travado_obra(imdb, n, NULL, 0, t, e, ciclo);
}
int detail_pediu_alvo_travado_obra(char *imdb, size_t n, char *tipo, size_t nt, int *t, int *e, unsigned *ciclo) {
  int v = pedAlvoTem;
  pedAlvoTem = 0;
  if (!v) return 0;
  if (tipo && nt) snprintf(tipo, nt, "%s", pedAlvoTipo);
  if (imdb && n) snprintf(imdb, n, "%s", pedAlvoImdb);
  if (t) *t = pedAlvoT;
  if (e) *e = pedAlvoE;
  if (ciclo) *ciclo = pedAlvoCiclo;
  return 1;
}
int detail_pediu_do_inicio(void) {
  int v = pedDoInicio;
  pedDoInicio = 0;
  if (v && pedReproduzir) pedReproduzir = PED_PLAY;
  return v && aberto && !saindo;
}

// Uma vez por pedido: a pagina saiu por ESQUERDA e quer a barra lateral no
// lugar. app.c le depois de detail_aberto() virar 0.
int detail_pediu_menu(void) { int v = pediuMenu; pediuMenu = 0; return v; }
int detail_pediu_contas(void) { int v = pediuContas; pediuContas = 0; return v; }
// A barra lateral abriu/fechou por cima da pagina. O trailer no fundo NAO fecha
// (fecharia e so voltaria do comeco, com a espera inteira): fica mudo enquanto
// a barra esta aberta e recupera o som que tinha quando ela fecha.
// trailer_continuar so troca volume/retangulo da MESMA fonte, sem reabrir.
void detail_sob_menu(int sim) {
  sim = sim && aberto;
  if (sim == sobMenu) return;
  sobMenu = sim;
  if (!trailer_aberto() || trailer_cheia()) { if (sim) somAntesMenu = 0; return; }
  if (sim) {
    somAntesMenu = trailer_com_som();
    if (somAntesMenu) trailer_continuar(trailer_retangulo(), 0);
  } else if (somAntesMenu) {
    trailer_continuar(trailer_retangulo(), 1);
    somAntesMenu = 0;
  }
}
int detail_sob_menu_ativo(void) { return sobMenu; }

// ESCALA DE TEXTO E COMPONENTES (escala.h): as entradas publicas ligam a camada
// de texto; o corpo mede NV_TELA_W/H na tela virtual dela.
#define DET_INI() TXT_INI()
void detail_evento(const SDL_Event *e) {
  DET_INI();
#ifdef NV_ANDROID
  int estava = e->type == SDL_KEYDOWN && focoPrimario();
  unsigned anterior = ciclo;
#endif
  detail_evento_(e);
#ifdef NV_ANDROID
  trailerNavegacao(e, estava, anterior);
#endif
  TXT_FIM();
}
void detail_atualizar(float dt, Uint32 agora) { DET_INI(); detail_atualizar_(dt, agora); TXT_FIM(); }
void detail_desenhar(Uint32 agora) {
  navigationCount=0; DET_INI(); detail_desenhar_(agora);
  if (musicaui_visivel()) musicaui_desenhar(agora);
  TXT_FIM();
}
