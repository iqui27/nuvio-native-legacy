#include "sense_movimento.h"
#include "sensememo.h"
#include "farolfio.h"
#include "senseluz.h"
#include "relogiocap.h"
#include "amigoslista.h"
#include "ilha.h"
#include "senseacao.h"
#include "senseoverlay.h"
#include "arteurl.h"
// Painel "Salvos" — a camada da direita que a tecla AZUL abre. Ver salvospainel.h
// para o que ele substituiu e por que.
//
// O QUE ELE MOSTRA, e a decisao nao e obvia: a UNIAO das tres fontes de "quero
// ver", nao so a lista local. As tres caem na mesma marca (`CatItem.naLista`):
// a watchlist do Trakt (descoberta.c), a biblioteca da conta (contalib.c) e a
// lista local (salvos.c). A aba "Salvos" da tela de Biblioteca ja mostra essa
// uniao, e duas telas chamadas "Salvos" mostrando conjuntos diferentes seria
// exatamente o defeito que o app irmao teve com quatro botoes "+".
//
// A lista local entra por fora do catalogo de proposito. Ela guarda titulo,
// poster e meta no proprio arquivo (ver salvos.h), entao o painel se desenha no
// primeiro quadro do arranque — antes de a descoberta responder. Sem isso o
// atalho mais rapido do controle abriria vazio por ~20 s toda vez que a TV
// liga, que e justamente quando alguem aperta.
#include "salvospainel.h"
#include "focovivo.h"
#include "buscanorm.h"
#include "anos.h"
#include "desktop_native.h"
#include "home.h"
#include "trailer.h"
#include "cwretido.h"
#include "salvos.h"
#include "salvosorg.h"
#include "modal21_topo.h"
#include "teclado.h"
#include "simkl.h"
#include "simklauth.h"
#include "recomenda.h"
#include "atividade.h"
#include "avisos.h"
#include "agenda.h"
#include "agendaui.h"
#include "lembrete.h"
#include "homefil.h"
#include "recenviar.h"
#include "pessoas.h"
#include "catalogo.h"
#include "ctxmenu.h"
#include "gfx.h"
#include "plrui.h"
#include "text.h"
#include "tex_cache.h"
#include "anim.h"
#include "movimento.h"
#include "layout.h"
#include "segurar.h"
#include "okgesto.h"
#include "ajustes.h"
#include "corviva.h"
#include "ponteiro.h"
#include "rolagemtoque.h"
#include "idioma.h"
#include "botoes.h"
#include "socialvis.h"
#include "juntos.h"
#include "juntosui.h"
#include "juntosmotor.h"
#include "nv_ticks.h"
#include "avatar_kit.h"
#include "svdesenho.h"
#include "recresp.h"
#include "reacao.h"
#define NV_ESCALA_TELA   // o arquivo inteiro mede pela tela virtual (escala.h)
#include "escala.h"
#include "extras.h"
#include "perfis.h"
#include "dados.h"
#include "addons.h"
#include "debrid.h"
#include "redesaude.h"
#include "farol.h"
#include "farolrec.h"
#include "farolsinal.h"
#include "sensesaude.h"
#include "farolacha.h"
#include "faroltexto.h"
#include "farolconsent.h"
#include "roteiro.h"
#include "farolacao_rede.h"
#include "farolacao_addon.h"
#include "perfilinfantil.h"
#include "seguro.h"
#include "nv_tokens.h"
#include "f06_mov.h"
#include "descoberta.h"
#include "progresso.h"
#include "ilha.h"
#include "ilhasalvar.h"
#include "ilhaacao.h"
#include "tirarremoto.h"
#include "perfisessao.h"
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>

extern int  tirarremoto_capturar(TirarRemotoPedido *, const char *) NV_PERFIL_OPCIONAL;
extern void tirarremoto_executar_pedido(const TirarRemotoPedido *, const char *, int) NV_PERFIL_OPCIONAL;

// Dock D1 (B7 Salvos): (1120, 40), largura 760, conteudo 696, recuo 32,
// altura medida pelo conteudo ate o teto seguro y=1032 (NV_TELA_H - 48).
#include "telefoneui.h"
#include "modal21.h"
#include "tela21.h"
#include "dockpapel.h"
#define SENSE_FILTROS_H 48.0f   // a faixa de filtros do Sense
static int painelAmigos(void);
#define SP_X          (painelAmigos() ? (float)NV_SP_TV_SAFE : NV_TELA_W - SP_W - NV_SP_COLUMNS)
#define SP_W          telefoneui_largura(MODAL21_FOLHA_LISTA_W, NV_TELA_W, NV_SP_COLUMNS)
#define SP_Y          (painelAmigos() ? (float)NV_SP_TV_SAFE : (float)NV_SP_COLUMNS)
#define SP_TETO_BASE  (NV_TELA_H - (float)NV_SP_TV_SAFE)
#define SP_H_MAX      (992.0f + NV_TELA_H - NV_LAYOUT_REAL_H)   /* D1: teto 48 px acima do pe (992 a 100%) */
#define SP_H_MIN      280.0f
#define SP_H          SP_H_MAX
#define SP_RAIO       ((float)NV_R_PANEL_LG)   /* pranchas de 22/12: $r-panel-lg (32) */
// A GRAMATICA DO MOCKUP APROVADO ("Glass UI — ilha", tela 3; o CSS esta em
// design/glass-ilha/glass-ilha.html), em px de 1080p e RELATIVA AO TOPO E A
// ESQUERDA DO PAINEL — o mockup poe a ilha a 40 da borda e a folha de Fontes
// real a 24, entao o que se copia e a distancia de dentro, nao a absoluta:
//   Header order: labeled tabs first, then the kicker and selected tab title.
//   Keep the sheet, row geometry and social destinations from the social merge.
//   Back and LEFT at the edge close the sheet; no close button.
//   lista      217 do topo; linhas de 26 a 26 das bordas, raio 22, 18/22 de
//              recuo; secao 22 bold com um fio de 1 px a 8 % embaixo
#define SP_RECUO      32.0f
#define SP_PAD        SP_RECUO
#define SP_PAD_BASE   24.0f
#define SP_INTERNO    (SP_W - SP_PAD * 2.0f)
#define SP_LINHA_X      32.0f   // do painel a superficie da linha (VdQGs: margem 32)
#define SP_LINHA_W    (SP_W - SP_LINHA_X * 2.0f)
#define SP_LINHA_PADX   22.0f
#define SP_LINHA_RAIO   20.0f   /* v2: $r-tile 20 */
// Keep the summary and title below the top tab row.
// CABECALHO (D1, 23/12): uma linha de 56 a 32 do topo com o nome da aba e a faixa
// de icones, sem resumo nem contadores, igual em toda a Dock.
static void pessoaTexto(float x0, float y, float h, float larg, const char *nome, const char *sub, float v, float a);
static void addTecla(SDL_Keycode k, int voltar, int repete);
#define SP_CAB_Y       (SP_Y + 32.0f)
#define SP_CAB_H       56.0f
#define SP_TIT_Y       (SP_CAB_Y + 4.0f)
// ABAS. Elas so existem quando o servico de recomendacoes foi compilado
// (recomenda_ativo); sem ele o painel e exatamente o que era, sem uma linha a
// mais de cromo para uma funcao que nao existe naquele pacote.
// Keep all destinations and tab editing in the same navigation order.
#define SP_ABAS_Y      (SP_CAB_Y + 3.0f)   /* pilula de 50 em repouso, centrada na linha */
#define SP_ABAS_H        52.0f
#define SP_ABAS_X       42.0f
// AR DO FOCO entre o recorte da lista e a primeira linha. A superficie da linha
// focada comeca no `y` da linha, e a lista comecava exatamente no topo do
// recorte: a primeira linha em foco — e qualquer linha que a rolagem alinhava
// ao topo — saia com a borda de cima reta, sem os cantos (foto do dono, 01/10,
// aba Social com vidro; medido no tests/spainel_foco_shot). O conteudo comeca
// SP_FOCO_AR abaixo do recorte e a rolagem guarda o mesmo ar em cima e embaixo
// da linha focada.
#define SP_FOCO_AR      (painelAmigos() ? 0.f : 14.0f)
/* O conteudo comeca 16 abaixo do cabecalho (y174 com resumo, y144 sem); o
   recorte da lista abre SP_FOCO_AR antes dele. */
#define SP_LISTA_Y     (SP_CAB_Y + SP_CAB_H + 16.0f - 14.0f)
// ALTURA PELO CONTEUDO (D1 ZaUJW, regra geral): cada aba mede onde o conteudo
// termina (spFim/senseFim, sem a rolagem) e o painel fica com esse fim + 24,
// piso 360 (624 em lista ou grade que rola), teto 992. spAltAtual anda ate o
// alvo em ~240 ms (spainel_atualizar); reduzido: na hora. A base da lista e o
// fundo do painel menos os 24 livres.
static float spAltura(void);
static float spAlturaAlvo(void);
static float painelAltura(void);
static float senseFim, spFim, spAltAtual = 992.0f;
static int spPisoLista;
#define SP_LISTA_BASE  (SP_Y + spAltura() - 24.0f)
static void agBotao(GfxRect *r, const char *ic, const char *rot, float f, float a);
static float agBotaoLargura(const char *ic, const char *rot);
static float desenhaVazioDock(float dx, const char *ic, float tam, const char *tit, const char *txt,
                              const char *icB, const char *rotB, float f, float a);
// O ARO DE FOCO (2 px claro) so aparece com "Contorno do vidro" ligado (dono,
// 14/12/2026): desligado, o foco e so o preenchimento.
#define spAroFoco(r, raio, w, ...) \
  do { if (ajustes_vidro_contorno()) gfx_anel((r), (raio), (w), __VA_ARGS__); } while (0)
// A LINHA DE SALVOS: cartaz 2:3 de 64x96 com 18 px de recuo em cima e
// embaixo, a mesma altura de ritmo das linhas do feed (capa 52x76 e 114). O
// cartaz de 92x138 de antes fazia a aba Salvos parecer outra tela ao lado da
// Atividade.
/* D1-01 (vgCDw, 23/12): linha 696 x 124,
   padding 14/16, poster 64 x 96 r12 ($r-compact), texto em +98, passo 148
   (24 de ar). Agrupada (D1-09 Sf7XR): passo 124 dentro do grupo, 24 entre um
   grupo e o rotulo seguinte. */
#define SV_LINHA_H     124.0f
#define SV_PAD_V        14.0f
#define SV_PAD_H        16.0f
#define SV_POSTER_W     64.0f
#define SV_POSTER_H     96.0f
#define SV_TEXTO_X      98.0f
#define SV_BARRA_H       4.0f   /* a barra ocupa a largura do texto (588) */
#define SV_SEC_H1       33.0f   /* "Continuar · 2" 21/600 (25) + 8 ate a linha */
#define SV_SEC_H        49.0f   /* + 16: com os 8 do passo dao os 24 entre grupos */
#define SP_LINHA_SALVO SV_LINHA_H
#define SP_PASSO       (SP_LINHA_SALVO + 24.0f)
#define SP_PASSO_GRUPO (SP_LINHA_SALVO + 8.0f)
// ROTULO DE SECAO ("Hoje", "Continuar"): 22 bold em branco, 10 px ate um fio
// de 1 px a 8 % de borda a borda da LINHA, e 6 px ate a primeira linha. Acima,
// 6 px na primeira secao da lista e 22 nas outras (.sec do mockup, margem 6 e
// "margin-top:22px" na segunda). Era CAPTION 22 cinza com 24 de ar: lia como
// nota de rodape, nao como divisao.
#define SP_SECAO_AR1     6.0f
#define SP_SECAO_AR     22.0f
#define SP_SECAO_TXT    27.0f   // a altura da linha de 22 px
#define SP_SECAO_H     (SP_SECAO_AR + SP_SECAO_TXT + 10.0f + 1.0f + 6.0f)
#define SP_SECAO_H1    (SP_SECAO_AR1 + SP_SECAO_TXT + 10.0f + 1.0f + 6.0f)
// A LINHA DA ILHA (ver linhaIlhaRet e andaresIlha, mais abaixo).
#define SPI_CAP_W      62.0f   /* phv02: poster 62x93, raio 10 */
#define SPI_CAP_H      93.0f
#define SPI_CAP_RAIO   10.0f
#define SPI_FG_R 243
#define SPI_FG_G 242
#define SPI_FG_B 239
// VEU (D1, dois materiais): $bg-neutral a 45 % no Vidro, com a Home nitida atras
// e o desfoque so dentro do painel; a 78 % no Solido, sem blur.
#define SP_VEU_VIDRO  0.45f
#define SP_VEU_SOLIDO 0.78f
#define SP_VEU   (ajustes_vidro() ? SP_VEU_VIDRO : SP_VEU_SOLIDO)
// O FOCO APAGA NA MESMA MOLA EM QUE ACENDE (docs/ui-direto/MOVIMENTO.md). A saida
// em 50 ms vinha de quando a linha era um bloco cheio no realce e parecia deixar
// rastro; com a superficie neutra ela lia como um corte: a luz sumia de uma linha
// antes de chegar na outra. A 10 linhas/s a de tras ja esta em 8 % no passo seguinte.
#define NV_MOLA_VEU_ABA 12.0f   // o veu do Sense acompanha a troca de aba (~200 ms)

// Teto de linhas do painel. ERA 200, com a lista local podendo ter 300 e a
// conta mais 200: o que passasse de 200 sumia do painel sem aviso, e como a
// lista local vem primeiro na ordem de insercao, sumia justamente o mais novo.
// Agora cabe tudo que pode existir (lista local + catalogo inteiro); o vetor de
// linhas mora no heap e cresce so ate o que a lista de verdade tem.
#define SP_MAX (SALVOS_MAX + CAT_CAP_MAX)

// Linha ja resolvida: o desenho nao volta ao catalogo nem a lista local por
// quadro.
//
// OS TEXTOS SAO COPIADOS, E NAO APONTADOS — e isto derrubou o app na TV.
//
// A primeira versao guardava `const char *titulo` apontando para dentro do
// CatItem, com um comentario afirmando que a memoria era estavel. Nao e: o
// vetor `itens` de catalogo.c e do heap e TROCA DE BLOCO a cada republicacao
// (cat_definir_tudo/cat_acrescentar_lote fazem malloc do bloco novo e liberam o
// antigo). O proprio catalogo.c documenta isso na linha da troca e segura UM
// bloco velho em `lixo` justamente porque alguem ja leu memoria liberada ali —
// mas uma folga de um bloco nao salva quem guarda o ponteiro por varios ciclos.
//
// Na TV o resultado foi core dump de 218 MB alguns segundos depois do arranque,
// quando o segundo ciclo de sync republicou o catalogo (o log parava logo apos
// "[contalib] biblioteca da conta aplicada"). No Mac, sem conta, o catalogo
// nunca era republicado e nada acontecia — o defeito so existia com dados reais.
//
// Copiar custa ~1300 bytes por linha (o poster tem 2048, #433), no heap e do
// tamanho da lista real. E o preco de nao depender do tempo de vida de um
// bloco que outro modulo troca sem avisar.
typedef struct {
  char  titulo[160], poster[NV_ARTE_URL_MAX], meta[96];   // poster: o de CatItem (#361)
  char  id[24];
  int   serie;
  int   nota;
  int   progresso, temporada, episodio, restanteMin;
  long long quandoS;      // 0 = veio do Trakt/conta, nao sabemos quando entrou
  // ORGANIZACAO (salvosorg.h). `fundo` e a arte 16:9 do catalogo, para o
  // estilo paisagem; vazio cai no cartaz. `tipoG` e o grupo de tipo (SPT_*),
  // `cat` a categoria da pessoa (0 = nenhuma), `orig` a posicao na ordem de
  // sempre — o desempate de toda ordenacao, para a lista nunca dancar.
  char  fundo[512];
  int   ano, tipoG, cat, orig;
  // ONDE A CELULA MORA, relativo ao topo do conteudo e a esquerda da coluna.
  // Calculado na reconstrucao (montarLayout), nunca por quadro: o desenho, a
  // rolagem e o D-pad perguntam ao mesmo lugar. `fila` e a linha visual —
  // na grade varias celulas dividem a mesma.
  float lx, ly, lw, lh;
  int   fila;
} SPLinha;
// Tipos para "Agrupar por tipo", na ordem das secoes.
enum { SPT_FILME = 0, SPT_SERIE, SPT_COLECAO, SPT_CANAL, SPT_N };

static SPLinha *linhas;
static int nLinhas, capLinhas;

// Vaga para `n` linhas. Cresce dobrando ate SP_MAX; 0 quando nao ha memoria, e
// quem chama para de acrescentar (a lista fica curta, mas nao corrompe).
static int garantirLinhas(int n) {
  SPLinha *novo;
  int cap;
  if (n <= capLinhas) return 1;
  if (n > SP_MAX) return 0;
  cap = capLinhas ? capLinhas * 2 : 64;
  while (cap < n) cap *= 2;
  if (cap > SP_MAX) cap = SP_MAX;
  novo = (SPLinha *)realloc(linhas, sizeof *linhas * (size_t)cap);
  if (!novo) return 0;
  linhas = novo;
  capLinhas = cap;
  return 1;
}
static int nCont;            // quantas das primeiras linhas sao "Continuar"

// A ABA SOCIAL. `foco == SP_FOCO_ABAS` e a linha de cima, onde esquerda e
// direita trocam de aba; do zero para baixo o D-pad e o de sempre. Uma linha
// de foco "fora da lista" em vez de um modo separado porque o resto do painel
// (rolagem, animacao de foco, recorte) continua valendo sem mudanca nenhuma.
// A ABA AVISOS e a central de avisos (avisos.h) dentro deste painel, para
// abrir quando se quiser e nao so no toast. Existe SEMPRE; a Social so com o
// servico de recomendacoes.
// ATIVIDADE (02/10/2026, tela B do desenho aprovado): o feed dos amigos
// agrupado por dia, entre Salvos e a antiga Social — que passou a se chamar
// AMIGOS, porque e isso que ela lista (recomendacoes recebidas, sugestoes e a
// lista de amigos). O nome interno SP_ABA_SOCIAL ficou: e o mesmo conteudo.
// AGENDA (07/10): os proximos episodios das series seguidas, do mesmo modulo
// (agenda.h) da tela Agenda. O id e o numero que vai para o arquivo de abas do
// perfil: nunca renumerar, so acrescentar.
enum { SP_ABA_SALVOS = 0, SP_ABA_ATIVIDADE = 1, SP_ABA_SOCIAL = 2, SP_ABA_AVISOS = 3,
       SP_ABA_AGENDA = 4, SP_ABA_SENSE = 5, SP_ABA_N = 6 };
#define SP_FOCO_ABAS (-1)
// CONTRATO D1 (y7du9): o ↑ que sai do conteudo para no TITULO (pilula de foco,
// D1-08) antes das abas; ↓/Voltar na faixa devolvem o foco a ORIGEM.
static int focoTitulo, focoOrigem = 0;
static int avisosCol;   /* Avisos: 1 = foco no X (D5-06) */
static int avisosConf;  /* D5-07: 0, 1 = Cancelar, 2 = Dispensar todos */
static int foco;
// As medidas da lista de Avisos no estilo da Dock (o mesmo modo do desenho).
static float avColT;   /* a passagem linha <-> X */
static float animFoco[SP_MAX], animFocoV[SP_MAX];
// O FOCO DA DOCK E UMA MOLA SO (motion_nuvio.h): quem ganha chega 9 px do lado da seta e
// passa do ponto de leve; quem perde volta sem repique. OK afunda, a ponta da lista resiste.
static float focoVem, focoVemV, focoLim, focoLimV, focoToque, focoToqueV, focoSoma;
static void focoPonta(int dir);
static void focoPontaX(int dir);
static int senseChipVizinho(int c, int d);
#define ACOES_N 5
static float senseBotao[ACOES_N], senseBotaoV[ACOES_N], senseAbre[ACOES_N], senseAbreV[ACOES_N];   // foco e nome aberto das acoes da sugestao
static int   respSalvosN;         // O1-09: quantos Salvos respondem no lugar do servidor
static SenseLuz campoLuz;         // o fio de luz do campo enquanto o Sense pensa
static FarolFio senseFio;          // D8-16: o que a pessoa ja viu e quem liga ao titulo da sugestao
static int   senseFioModo(void);
static int   senseRecusa;         // D8-21: o cartao pergunta o que nao combinou
static int   senseRec, senseRecN, senseCampoCol;   // D8-20: os pedidos recentes no lugar do conteudo; 1 = foco no botao do campo
static SenseMemoPedido senseRecP[SENSEMEMO_PEDIDOS];
static char  senseNotaTxt[160], senseNotaImdb[24];   // D8-22: o que foi anotado, com Desfazer por 10 s
static float senseNotaMs;
#define SENSE_NOTA_MS 10000.0f
static int   senseNotaVale(void);
static void  senseNotaFim(void);
static float limX, limXV;        // o mesmo limite, na horizontal (filtros e acoes)
static int linhaAcao(void);
static void senseMotivos(int abre);
static int  senseTemRecentes(void);
static void senseDesfazerRecusa(void), senseRecusar(int motivo);
static int  senseRecModo(void), senseRowNota(void);
static int   focoDe = -9, focoAbaDe = -1;
static Uint32 agSinoEm;           // quando o lembrete da linha mudou (o sino balanca)
static int   acaoCol;             // 1 = o foco esta na acao da linha (Agenda, Amigos)
static float sedaFase, sedaVel, sedaEntra, sedaEntraV, sedaAtivo, sedaAtivoV, sedaFio = 1.0f;
static void sedaPasso(float dt);
static Uint32 focoEm;             // quando o item atual ganhou o foco (a barra se desenha a partir daqui)
static void avDock(int on) {
  avisos_lista_estilo_dock(on, on ? avisosCol : 0);
  avisos_lista_confirmar(on ? avisosConf : 0);
  avisos_lista_animar(on ? animFoco : NULL, on ? SP_MAX : 0, on ? avColT : 0.0f, on ? ctx_painel_t() : 0.0f);
}
static float avDockY(int i) { float v; avDock(1); v = avisos_lista_y(i, foco); avDock(0); return v; }
static float avDockH(int i) { float v; avDock(1); v = avisos_lista_altura_linha(i, foco); avDock(0); return v; }
static int aba;
static RecItem recs[REC_MAX];
static int nRecs;
// "ASSISTIDAS" (dono, 03/10): a rec marcada com "Ja assisti" (ou concluida no
// player) desce para um grupo proprio no fim das recomendacoes. Retrato de
// recresp.h na reconstrucao; `recResp` e a resposta dada (para a 3a linha).
static unsigned char recVista[REC_MAX];
static RecResp recResp[REC_MAX];
static unsigned rrRev;

// A ABA SOCIAL DEIXOU DE SER UMA LISTA SO. Ela tem agora quatro tipos de linha
// com ALTURAS DIFERENTES, e por isso existe este vetor em vez de um indice
// direto na lista de recomendacoes: a rolagem, o foco e o desenho tem de
// concordar sobre onde comeca a linha `i`, e a unica forma de garantir isso e
// as tres perguntarem ao MESMO lugar.
//
//   SPS_CONSENT_NAO / _SIM  as duas respostas da pergunta de primeira entrada
//   SPS_REC                 uma recomendacao recebida
//   SPS_SUG                 alguem que a pessoa talvez conheca
//   SPS_ADICIONAR           "Adicionar um amigo"
//   SPS_APARECER            o interruptor de "apareco para os outros?"
//
// COM A PERGUNTA NA TELA A LISTA TEM SO DUAS LINHAS, as duas respostas. Nao e
// uma tela separada com laco proprio: o D-pad, a rolagem, a animacao de foco e
// o recorte do painel ja funcionam para linhas, e uma segunda maquina de estado
// para duas pilulas divergiria da primeira na primeira correcao.
//   SPS_ENCONTRAR           "Encontrar pessoas" (busca, perfil, pedidos; pessoas.c)
//   SPS_AMIGO               um contato ja adicionado (foto + nome), sob o
//                           cabecalho "Seus amigos" (dono, 20/09/2026)
enum { SPS_CONSENT_NAO = 0, SPS_CONSENT_SIM, SPS_REC, SPS_SUG,
       SPS_ADICIONAR, SPS_APARECER, SPS_AMIGO, SPS_ENCONTRAR,
       // QUEM VE O QUE EU ASSISTO (socialsrv, recomenda_alcance): as tres
       // respostas da pergunta, a linha que reabre a pergunta e o nome.
       SPS_ALC_0, SPS_ALC_1, SPS_ALC_2, SPS_ALCANCE, SPS_NOME,
       // F08: o Trakt ligado a este perfil (unir / separar). So existe com o
       // servidor que sabe ("identidade1") e com algo a dizer.
       SPS_IDENT,
       // F08: Simkl (so com login nesta TV ou ja ligado) e Letterboxd (usuario
       // DECLARADO, o servidor nao confere). Mesma gramatica da linha do Trakt.
       SPS_SIMKL, SPS_LETTERBOXD,
       // PEDIDOS DE AMIZADE RECEBIDOS (06/10, relato do dono: "o pessoal ta
       // adicionando e nao ta aparecendo para aceitar"). Ate aqui o unico
       // lugar para aceitar era o modal da pilula, que vive 10 s, e uma pagina
       // dentro de Encontrar pessoas; esta aba so mostrava "(N)" no fim da
       // lista. Agora os pedidos abrem a aba, cada um com Aceitar e Recusar.
       SPS_PEDIDO,
       // "Ver mais pessoas": abre as sugestoes cortadas (amigoslista.h).
       SPS_MAIS, SPS_JUNTOS, SPS_JUNTOS_X, SPS_JUNTOS_CODIGO, SPS_GRUPO_ESCOLHER, SPS_ALC_OK,
       // "Ver as 6 indicações" (D1-11) e "Quem vê sua atividade" (D6-06).
       SPS_REC_MAIS, SPS_VISIVEL };
// A API do alcance e do nome so existe no socialsrv (branch agente/socialsrv).
// Ate o merge as linhas ficam desligadas; NV_SOCIAL_V2_UI liga so a tela (o
// teste de captura o usa com a API de mentira).
#if defined(NV_SOCIAL_V2) || defined(NV_SOCIAL_V2_UI)
#define SP_V2 1
#else
#define SP_V2 0
#endif
typedef struct { unsigned char tipo; short idx; } SPSocial;
#define SP_SOCIAL_MAX (REC_MAX + REC_SUGESTOES_MAX + REC_CONTATOS_MAX + REC_PEDIDOS_MAX + 16)
static SPSocial social[SP_SOCIAL_MAX];
static int nSocial;
static RecSugestao sugs[REC_SUGESTOES_MAX];
static int nSugs;
static int sugAberto;   // 1 = a pessoa pediu todas as sugestoes
static int recAberto;   // 1 = pediu todas as indicacoes (D1-11 mostra tres)
// A PAGINA "ADICIONAR AMIGO" (D6-05): 0 fechada; senao aberta, com o foco em addFoco.
enum { AD_CAMPO = 0, AD_CELULAR, AD_FALAR, AD_N };
static int addAberto, addFoco;
static float animAdd[AD_N];
static RecContato ctts[REC_CONTATOS_MAX];
static int nCtts;
// Pedidos recebidos (copia, como as outras listas). `pedCol` = a pilula em
// foco na linha do pedido: 0 Aceitar, 1 Recusar (→ e ← trocam). `pedFeito` =
// os handles ja respondidos nesta sessao: a linha some NA HORA do OK, sem
// esperar a volta do servidor (recomenda.c tira da caixa quando ela chega).
static RecPessoa peds[REC_PEDIDOS_MAX];
static int nPeds, pedCol;
// O SEGMENTO EM FOCO no controle de "quem ve" (← →); -1 = o valor de agora.
static int alcCol = -1;
static char pedFeito[REC_PEDIDOS_MAX][16];
static int nPedFeito;
static int pedJaFeito(const char *pub) {
  int i;
  for (i = 0; i < nPedFeito; i++) if (!strcmp(pedFeito[i], pub)) return 1;
  return 0;
}
// Retrato do estado do consentimento na ultima reconstrucao. O fio de rede pode
// adotar um "sim" respondido em OUTRA TV no meio de um ciclo (ver a
// reconciliacao em recomenda.c), e sem esta marca a pergunta continuaria na
// tela depois de ja ter sido respondida.
static int consentEstado = -1;
static int amigosTv, alcProposto = REC_ALCANCE_NAO_PERGUNTADO;
// S-37 pode vir direto de Juntos. A pergunta empresta as linhas de Salvos,
// mas Voltar descarta as escolhas ainda não confirmadas dessa sessão.
static struct {
  int ativo, resposta, aparecer, alcance, proposta;
  NvPerfilSessao sessao;
  char conta[96];
} consentGrupo;
// O roteador observa as teclas desde a tela de origem. Cada ação social
// acompanha apenas as que recebeu pressionadas ou que começaram nela.
static OkGesto okEntradaSocial, okAcaoSocial;
// O nivel na ultima reconstrucao, e 1 enquanto a pessoa reabriu a pergunta.
#if SP_V2
static int alcEstado = -2, escolhendoAlcance;
// A linha do Trakt ligado: o que a reconstrucao viu (situacao*8 + op) e o
// segundo OK que separa (o primeiro so pergunta).
// identConfirma guarda (tipo da linha + 1) que espera o segundo OK; 0 = nenhuma.
static int identVisto = -1, identConfirma, identSeparando;
static int identChave(void) {
  int k = recomenda_identidade_situacao() * 8 + recomenda_identidade_op();
  k = k * 4 + recomenda_identidade_estado(REC_IDENT_SIMKL);
  k = k * 8 + recomenda_identidade_op_de(REC_IDENT_SIMKL);
  k = k * 4 + recomenda_identidade_estado(REC_IDENT_LETTERBOXD);
  k = k * 8 + recomenda_identidade_op_de(REC_IDENT_LETTERBOXD);
  return k;
}
// Simkl/Letterboxd: a linha existe quando da para ligar, ja esta ligada, ou
// ainda ha um aviso do ultimo pedido para ler (depois do OK ela some, se for o caso).
static int identServicoVisivel(int prov) {
  int e = recomenda_identidade_estado(prov), op = recomenda_identidade_op_de(prov);
  return e == REC_IDENT_E_PODE || e == REC_IDENT_E_LIGADO ||
         (op != REC_IDENT_OP_NADA && op != REC_IDENT_OP_OK && e != REC_IDENT_E_INDISPONIVEL) ||
         op == REC_IDENT_OP_SEM_SERVICO;
}
#endif

// A LINHA DO AMIGO SABE O QUE ELE ESTA FAZENDO (tela A, 02/10/2026): o indice
// dele no modelo do social (socialvis.h; -1 = sem atividade) e se ha uma
// recomendacao MINHA para ele, que ganha a cadeia "Voce mandou X › viu ›
// gostou" e por isso uma linha mais alta. Refeito com a lista (reconstruirSocial)
// e quando o modelo muda.
static short cttSv[REC_CONTATOS_MAX];
static unsigned char cttCadeia[REC_CONTATOS_MAX];
static unsigned svRevSocial = ~0u;

// A ABA ATIVIDADE (tela B): o feed de socialvis, uma linha por evento, com o
// rotulo do dia ("Agora", "Hoje", "Ontem", a data, "Recentes") antes da
// primeira linha de cada dia. Os rotulos sao montados aqui, uma vez por
// mudanca do modelo, e nao por quadro.
static int nAtv;
// AGENDA: os proximos episodios e as estreias dos filmes salvos, mais a linha
// final "Abrir a agenda completa". So entra o que tem data de hoje em diante; o
// resto (sem data, encerradas) e assunto da tela Agenda. O indice de serie e o
// de agenda_lista(); o de filme e negativo, -1 - indice de agenda_filme().
#define SPAG_MAX 24
#define SPAG_H    96.0f   /* D1-13 YLor7: linha de 96 (cartao 654x89) */
#define SPAG_GRUPO 48.0f  /* cabecalho "ESTA SEMANA" */
#define SPAG_DY  (-16.0f) /* o cabecalho de grupo de 48 comeca colado no cabecalho (YLor7: y158) */
static int agIdx[SPAG_MAX];
static int agFilmes;           // quantos dos nAg sao filme: o cabecalho nao os chama de episodio
static int nAg;
static int agVer = -1;
// AGENDA COMPLETA, MES A MES (D7-02 F2Kkx): a segunda pagina da aba, dentro da
// Dock. agMesLin 0 = Voltar, 1 = os tres filtros, 2+ = os titulos.
#define AGMES_ROW_H  83.0f
#define AGMES_PASSO  93.0f
#define AGMES_MES_H  34.0f
#define AGMES_TOPO  (SP_Y + 236.0f)
static int agMes, agMesLin, agMesChip, agMesFiltro, nAgMes;
static int agMesIdx[AG_MAX];
static float agMesAnim[AG_MAX + 4], agMesRol, agMesRolV;
static int temPedidoAgenda, temPedidoExplorar;
// D3/D4: filtro por categoria (-1 = Todas; 0 = Sem categoria; >0 = id) e a
// folha "Gerenciar categorias" (gerLin = linha, n = "Nova categoria";
// gerCol 0 = Renomear, 1 = Excluir).
static int catFiltro = -1, gerCats, gerLin, gerCol;
static int  acharOn;        // D2-07: a faixa de Salvos virou o campo de achar
static char acharTxt[48];
// Contados ANTES do filtro tirar as outras linhas: por categoria e no total.
static int catTotal[SORG_CAT_MAX], nSalvosTodos;
static int temPedidoGrupo;
// Cabecalho de DATA antes da primeira linha de cada dia (como a tela Agenda):
// altura do cabecalho que precede a linha `i`, 0 quando o dia nao muda.
static float agAntes(int i);
// EDITAR ABAS: `editando` troca a lista por uma folha com uma linha por aba
// (ligar/desligar, subir, descer). `editLin` = linha, `editCol` = botao.
static int editando, editLin, editCol;
// A ultima mudanca de lugar da folha: que aba andou (-1 = nenhuma) e para que
// lado, para a linha dizer "Subiu uma posicao"/"Desceu uma posicao" (D1-04).
static int editMovAba = -1, editMovDir;
// Foco de cada botao e lugar de cada linha, pelas mesmas molas da lista.
static float editAnim[SP_ABA_N][3], editLugar[SP_ABA_N];
// O lapis da faixa tem foco proprio (foco == SP_FOCO_ABAS e editLapis).
static int editLapis;
static unsigned char atvDia[SV_EVENTOS_MAX];
static char atvRot[SV_EVENTOS_MAX][32];
static unsigned atvRev = ~0u;
// O perfil pedido pela linha do amigo (spainel_pediu_perfil).
static char pedidoPerfil[96];
static float pedidoPerfilRolagem;
static int pedidoPerfilDeContato;
static int temPedidoPerfil;

// Alturas das linhas novas. A recomendacao mantem SP_POSTER_H + SPS_GAP, que e
// exatamente o SP_PASSO de antes — a aba nao mudou de ritmo, so ganhou vizinhos.
// AMIGO E MAIS COMPACTO: ele nao tem poster, selo nem botao, so identidade e a
// ultima atividade. Dar a ele os mesmos 112px da sugestao fazia uma linha
// simples parecer um cartao de destaque.
// GLASS UI (mockup "ilha" tela 3): as linhas se ENCOSTAM — so a focada tem
// superficie, e os 18 px de recuo de cada uma ja sao o ar entre os textos.
// Pessoa e recomendacao tem os tres andares do mockup (114); sugestao tem dois
// (92); as acoes sao chips de 56 com 8 de ar em cima e embaixo; as caixas de
// ajuste tem 92 com 6 de ar (a caixa aparece em repouso, entao precisa de vao
// para nao encostar na vizinha).
#define SPS_GAP          0.0f
#define SPS_H_CONSENT   84.0f
#define SPS_H_ACAO      72.0f
// CONTAS LIGADAS EM UMA FILEIRA (06/10, "tudo mais junto"): tres ladrilhos
// lado a lado e, embaixo, a frase do ladrilho em foco. A altura e da FILEIRA
// e fica na primeira linha do grupo; as outras duas valem 0 (socialAlt).
#define SPS_H_CONTAS   150.0f
// A linha da Atividade: rosto, cartaz e tres linhas de texto (D1-10 phv02).
#define SPA_H        105.0f   /* phv02: linha de 105, passo 121 */
#define SPA_VAO       16.0f
#define SPA_DIA       44.0f   /* rotulo do dia (28) + 16 */

static int aberto, foco, marcaCatN = -1;
static float entrada, scrollY;
// O MOVIMENTO e o da ilha (movimento.h). `entradaP` e a mola da abertura SEM
// recorte (o repique e o "pulo" da forma); `entrada` e a mesma coisa em 0..1.
static float entradaP, entradaV;
// B0-M1.3 (Fluxo 06): entrada 280 ms (ENTRA06), saida 200 ms (SAI06), veu/blur
// 200 ms linear; em movimento reduzido caixa/veu imediatos + fade 120 ms.
#define SP_MOV_ENTRA_MS    280u
#define SP_MOV_SAI_MS      200u
#define SP_MOV_PILULA_MS   360u   /* I1: recolher um pedido na pilula do relogio */
#define SP_MOV_VEU_MS      200u
#define SP_MOV_REDUZIDO_MS ((uint32_t)NV_MOTION_FADE_REDUCED_MS)
#define SP_MOV_DESLIZE_PX  64.0f
static int      movAtivo;
static uint32_t movClock;
static Uint32   movAgoraAnt;
static int      movAgoraTem;
static uint32_t movInicioMs;
static uint32_t movTravaMs;
static int      movReduzido;
static Faixa06  movPainel;
static Faixa06  movVeu;
static int      okBloqAteSoltar;
static int      faixaExpandida;
static int      spUltimoVidro = -1;
static int      spUltimoBlurUsado;
static float    spUltimoVeuAlfa;

static int spEntradaTravada(void) {
  return movAtivo && aberto && (uint32_t)(movClock - movInicioMs) < movTravaMs;
}
static float spVeuFator(void) {
  return movAtivo ? anim_clamp(valor06(movVeu, movClock), 0.0f, 1.0f) : entrada;
}
static int teclaOkHeldNow(void) {
  int nKeys = 0;
  const Uint8 *st = SDL_GetKeyboardState(&nKeys);
  if (!st) return 0;
  return (SDL_SCANCODE_RETURN < nKeys && st[SDL_SCANCODE_RETURN]) ||
         (SDL_SCANCODE_KP_ENTER < nKeys && st[SDL_SCANCODE_KP_ENTER]) ||
         (SDL_SCANCODE_SPACE < nKeys && st[SDL_SCANCODE_SPACE]);
}
static float spPainelDx(void);
// TROCA DE CONTEUDO. O corpo que sai e pintado uma vez num alvo proprio (corpoAnt) e se
// apaga em SP_CORPO_SAI_MS; o novo acende por cima desde o primeiro quadro, entao a tela
// nunca passa pelo vazio.
//   ABA e folha Editar: os dois corpos e os dois titulos viajam juntos, na mola do corpo
//   (trocaX), para o lado contrario ao da aba nova. Correndo pelas abas a posicao e a
//   velocidade seguem de onde estavam, sem parada entre uma e outra.
//   PAGINA, FILTRO, FORMULARIO: fusao no lugar (regra 5 de docs/ui-direto/MOVIMENTO.md).
// Opacidade e altura do painel saem de um relogio so (trocaMs) e acabam em SP_TROCA_MS.
// No seletor a aba nova acende no lugar dela enquanto a antiga apaga: nenhuma pilula corre
// por baixo dos icones. Com movimento reduzido nada desliza.
#define SP_TROCA_MS        220.0f
#define SP_CORPO_ENTRA_MS  180.0f
#define SP_CORPO_SAI_MS     80.0f
static float trocaT = 1.0f;      // 0 a 1 em SP_TROCA_MS (120 ms com movimento reduzido)
static float trocaMs = 1000.0f;
static GfxMini corpoAnt;
static int   corpoAntTem;
static float corpoAntA;          // quanto o corpo que sai ja aparecia quando foi pintado
static void corpoAntGuardar(void);
static void trocaCorpo(void);
#define SP_TROCA_DESLIZE  72.0f  // quanto a lista anda ao trocar de aba
#define SP_TITULO_DESLIZE 28.0f
static int   trocaDir;           // 0 = fusao no lugar
static float trocaX, trocaXV;    // onde esta o corpo novo, em viagens inteiras: 1 = entra pela direita, 0 = no lugar
static float corpoAntX;          // o corpo que sai anda colado no novo, a esta distancia dele
static void corpoAntSoltar(void) { gfx_mini_liberar(&corpoAnt); corpoAntTem = 0; }
static float trocaEntra(void) {
  if (trocaT >= 1.0f) return 1.0f;
  if (ajustes_animacoes_reduzidas()) return trocaT;
  float u = 1.0f - anim_clamp(trocaMs / SP_CORPO_ENTRA_MS, 0.0f, 1.0f);
  return 1.0f - u * u * u;
}
static float trocaSai(void) {
  if (trocaT >= 1.0f) return 0.0f;
  return ajustes_animacoes_reduzidas() ? 1.0f - trocaT : 1.0f - anim_clamp(trocaMs / SP_CORPO_SAI_MS, 0.0f, 1.0f);
}
static char tituloAnt[96];
// O cabecalho em foco: a faixa de abas aberta (D1-09) e o titulo em pilula
// (D1-08), cada um na mola do foco. focoMemoria e quanto a linha de origem fica
// marcada enquanto o controle esta la em cima.
static float animFaixa, animTitulo;
static float focoMemoria(void) {
  return foco != SP_FOCO_ABAS || editLapis ? 0.0f : animFaixa > animTitulo ? animFaixa : animTitulo;
}
// Velocidade da rolagem de 2a ordem (anim_mola2): partida macia, como na home.
static float velY;
static int spPreparou;      // o ultimo quadro pagou uma copia da abertura
static Uint32 spTeclaEm;   // a ultima tecla dentro do painel
static unsigned spTeclaGer;  // tecla que mexeu no painel sem fecha-lo
#ifdef NV_TOUCH_UI
static ToqueRolagem toquePainel, toquePop, toqueEditar;
typedef struct {
  unsigned token;
  int tipo, indice, perfil, estado, operacao, confirma;
  char id[128];
} SpToqueSocial;
static SpToqueSocial toqueSocial[SP_SOCIAL_MAX];
static unsigned toqueSocialToken;
static float toqueEditarOffset;
static float toquePainelMax(void);
static int toquePainelRolar(const PonteiroRolagem *e);
static int toquePopRolar(const PonteiroRolagem *e);
static int toqueEditarRolar(const PonteiroRolagem *e);
#endif
// POSICAO DA BOLA DO INTERRUPTOR, 0 = desligado, 1 = ligado. E estado PROPRIO
// e nao uma leitura direta de recomenda_aparecer() por um motivo que e a razao
// de ser desta linha inteira: o deslize e a unica coisa na tela que responde
// "o OK MUDOU alguma coisa" em vez de "o OK ABRIU alguma coisa". Sem ele o
// desenho pularia entre dois retratos e voltaria a ser um botao.
// -1 = ainda nao lido; a primeira atualizacao assenta sem deslizar do nada.
static float animSw = -1.0f;
static char  pedido[24];
static int   temPedido;

// SEGURAR OK NUMA LINHA DE "SALVOS" abre o menu do cartaz (ctxmenu.c, modo
// painel): remover, mais informacoes, assistido. O toque curto continua
// abrindo o titulo — mas agora na SOLTURA, e nao no KEYDOWN: so no KEYUP se
// sabe quanto o dedo ficou. E a mesma medida da home e da Agenda (NV_HOLD_MS),
// e o menu abre NO LIMIAR, com o dedo ainda no botao, como na home: esperar a
// soltura deixaria a barra cheia na tela sem nada acontecer.
// 0 = nenhum OK afundado numa linha. So a aba Salvos arma; as outras abas
// continuam decidindo no KEYDOWN, porque nelas nao ha o que segurar.
static Uint32 okDesde;
// O FOCO SEGUE A REMOCAO. Ao abrir o menu, o painel guarda o titulo e o que vem
// logo depois dele; quando a lista remontar sem o titulo, o foco vai para o
// seguinte — e nao para "o mesmo indice", que depois de uma remocao pelo Trakt
// (a linha local sai antes, a copia do catalogo so no 2xx) apontaria para
// outra coisa no meio do caminho.
static char   menuId[24], menuProximo[24];
#ifdef NV_TOUCH_UI
static int toqueInlineAcao;
static char toqueInlineId[sizeof menuId];
#endif
// O FOCO SEGUE O TITULO MOVIDO. Mover para uma categoria (com a lista agrupada
// por categoria) muda a posicao dele; o foco vai junto, na reconstrucao.
static char   seguirId[24];

int spainel_aberto(void)  { return aberto; }
static int abaExiste(int a);
static void trocarAba(int nova);
static void pilRecolher(void);   // a Dock encolhe para a pilula enquanto o Sense pensa
static int  pilPensa, pilSolta, pilNasce;   // pilNasce: a Dock cresce de um pedido
static int teclaOk(SDL_Keycode k);
static int nVisiveis(void);
static int filtroVazio(void);
#define SP_FOCO_BARRA  (-2)   /* a barra de opcoes, entre as abas e a lista */
int spainel_aba_atual(void) { return aba; }
int spainel_foco_indice(void) { return foco; }
void spainel_ir_aba(int a) {
  if (!aberto) spainel_abrir();
  if (a < SP_ABA_SALVOS || a >= SP_ABA_N || !abaExiste(a)) return;
  if (a != aba) trocarAba(a);
  foco = nVisiveis() > 0 ? 0 : SP_FOCO_ABAS;
}
void spainel_abrir_titulo(const char *imdb) {
  int i, n;
  spainel_ir_aba(SP_ABA_ATIVIDADE);
  if (aba != SP_ABA_ATIVIDADE || !imdb || !imdb[0]) return;
  socialvis_atualizar();
  n = socialvis_n_eventos();
  for (i = 0; i < n; i++) {
    const SvEvento *ev = socialvis_evento(i);
    if (ev && !strcmp(ev->imdb, imdb)) { foco = i; break; }
  }
}
static char pedidoJuntos[96];
static int  temPedidoJuntos;
int spainel_pediu_juntos(char *id, size_t tam) {
  if (!temPedidoJuntos) return 0;
  temPedidoJuntos = 0;
  snprintf(id, tam, "%s", pedidoJuntos);
  return pedidoJuntos[0] != 0;
}
int spainel_pediu_perfil(char *id, size_t tam) {
  if (!temPedidoPerfil) return 0;
  temPedidoPerfil = 0;
  pedidoPerfilDeContato = aba == SP_ABA_SOCIAL && foco >= 0 && foco < nSocial && social[foco].tipo == SPS_AMIGO;
  pedidoPerfilRolagem = scrollY;
  if (id && tam) snprintf(id, tam, "%s", pedidoPerfil);
  return 1;
}
int spainel_pediu_explorar(void) { int v = temPedidoExplorar; temPedidoExplorar = 0; return v; }
// D4-06/D4-07 (Bqjig/Nnf4H): sem Simkl ligado nesta TV, o fim dos Salvos
// convida a ligar ("Sua lista do Simkl" + Ligar o Simkl). E uma
// linha a mais (indice nLinhas, ou 1 no vazio), so a pilula recebe foco.
static int temPedidoSimkl;
int spainel_pediu_simkl(void) { int v = temPedidoSimkl; temPedidoSimkl = 0; return v; }
#define SP_SIMKL_H 178.0f   /* D4-06/07 */
static int simklCartao(void) {
  if (aba != SP_ABA_SALVOS || seguro_perfil_ativo()) return 0;
  if (simklauth_token()[0]) return 0;
  return !simkl_aviso_sem_vinculo(ajustes_salvos_no_simkl());
}
static int simklIdx(void) { return nLinhas == 0 ? 1 : nLinhas; }
static void desenhaSimklCartao(float x0, float y, float a);
int spainel_pediu_agenda(void) {
  if (!temPedidoAgenda) return 0;
  temPedidoAgenda = 0;
  return 1;
}
int spainel_pediu_grupo(void) {
  if (!temPedidoGrupo) return 0;
  temPedidoGrupo = 0;
  return 1;
}

// --- ABA SENSE (Generative UI + Saúde da TV) --------------------------------
enum { SPSENSE_CH_AGORA = 0, SPSENSE_CH_CURTO, SPSENSE_CH_NAO_VI, SPSENSE_CH_SAUDE, SPSENSE_CH_N };
#define SPSENSE_CALIBRAR_H 196.0f   /* D8-03 vzlyD */
#define SPSENSE_SAUDE_MAX  (ADDONS_MAX + 4)

enum { SPSR_HERO = 0, SPSR_CHIPS, SPSR_RESUMO, SPSR_SERVICO, SPSR_ACOES, SPSR_GOSTO, SPSR_TABELA, SPSR_OUTROS, SPSR_MUDOU };
typedef struct {
  int   tipo;
  int   servIdx;
  float h;
} SpSenseRow;

static int senseChip, senseChipCol = 1, senseFootCol, senseSofaCol, senseSaudeCol;
// D8-11..14 (NEYGp): ABERTURA PERSONALIZADA. Uma composicao escolhida entre
// quatro formatos fechados; o conteudo so muda em nova abertura, troca de
// filtro ou "Outra sugestao" (nunca por quadro nem ao voltar de uma ficha).
// As cartas guardam IDs e textos (copias), nunca ponteiros de CatItem.
enum { SFMT_NENHUM = -1, SFMT_DESTAQUE = 0, SFMT_DUPLA, SFMT_RETOMAR, SFMT_CLIMAS, SFMT_NEUTRO };
typedef struct { char imdb[64], titulo[160], meta[96], sinopse[240], arte[512], poster[512], genero[64], clima[48]; int catIdx, min, prog, temp, ep, restMin, motivo, serie; } SenseCarta;
static SenseCarta senseCartas[3];
static int senseFmt = SFMT_NENHUM, senseCartasN, senseFmtHist[2] = { -1, -1 }, senseWhy, senseContCol;
static int pedidoRetT, pedidoRetE;   /* D8-13: episodio pedido pela retomada */
static FarolAchado sensePicks[24];   /* gera os elegiveis antes de limitar (SENSE.md, composicao) */
static Uint32 senseWhyT;   /* D8-15/16: troca em 160 ms */
static int sensePickN;
static unsigned sensePickRev;
static unsigned sensePickSeed = 6178273u;
static int sensePedido, sensePedidoArg;
static int senseCmpIdx[3], senseCmpN;
static char senseFrase[256];
static int senseFraseVoltou;
// A RESPOSTA DO SENSE DENTRO DA DOCK (O1-02 a O1-07 e I1-08). A Dock pede,
// acompanha e mostra; o motor continua em senseacao.c. O que nao cabe num cartao
// (comparar, sofa, TV, mix, escolha guiada, lista a confirmar) vai para o
// overlay com a mesma resposta (SP_SENSE_RESPOSTA).
enum { RESP_NADA = 0, RESP_PENSANDO, RESP_PRONTO, RESP_FEITO, RESP_DESFEITO, RESP_ERRO, RESP_VAZIO, RESP_RETORNO,
       RESP_LISTA, RESP_LISTA_FALHA, RESP_LISTA_DESFEITA,   /* O8: varios titulos numa lista */
       RESP_PECA };   /* series, pessoas e sagas (Fluxo 13): sensepecaui.inc */
static int respEst, respCol, respWhy, respTit;   /* respTit: qual dos titulos da resposta */
static SenseResposta respR;
static SenseCarta respCarta;
static char respFrase[SENSE_FRASE_MAX], respPedido[SENSE_FRASE_MAX];
static Uint32 respT;
static void senseRespLimpar(int guardaFrase);
// A PECA (sensepecaui.inc). pcPens: o pedido em andamento procura uma; pcTemAnt: ha outra saindo.
static int pcPens, pcTemAnt, pcCabSeco;
static PecaPedido pcPed;
static int   pcModo(void) { return respEst == RESP_PECA || (respEst == RESP_PENSANDO && pcPens); }
static int   pcTemFoco(void), pcPediu(void), pcTecla(SDL_Keycode k), pcVoltar(void);
static float pcAltura(void);
static void  pcChegou(void), pcDesistir(void), pcOk(void), pcPonteiro(int linha, int col), pcPasso(float dt), pcRenomear(const char *nome);
static SenseSaudeLinha senseSaude[SPSENSE_SAUDE_MAX];
static float senseSaudeRolar;   /* D8-05: rolagem extra pedida por Baixo sem acao abaixo */
static float topoDe(int i);
static float listaBase(void);
static float listaTopo(void);
static int             senseSaudeN;
static unsigned        senseSaudeRev;
static time_t          senseSaudeUltTs;
static SpSenseRow      senseSaudeRows[SPSENSE_SAUDE_MAX + 6];
static int             senseSaudeRowsN;
static int             senseSaudeAcoesRow = 3;
static char            senseMudouChave[64];
static int             senseMudouHdr;

static SenseMov movimentoCartas = { .alvo = -1 };
static Uint32 senseTrocaT;
static float senseAnimFoco(int row) {
  if (row >= 0 && row < SP_MAX) return animFoco[row];
  return (aberto && aba == SP_ABA_SENSE && row == foco) ? 1.0f : 0.0f;
}

// Linha com mais de um controle: cada um acende e apaga no proprio lugar.
static float senseFocoCol(int row, int col, int atual) {
  static char dono;
  return foco_vivo(&dono, row * 16 + col, aberto && foco == row && atual == col);
}

static const char *senseSaudeEstadoChave(SenseSaudeEstado e) {
  switch (e) {
    case SENSE_SAUDE_OK:              return FT_SENSE_SAUDE_OK;
    case SENSE_SAUDE_LENTO:           return FT_SENSE_SAUDE_LENTO;
    case SENSE_SAUDE_FORA:            return FT_SENSE_SAUDE_FORA;
    case SENSE_SAUDE_DESLIGADO:       return FT_SENSE_SAUDE_DESLIGADO;
    case SENSE_SAUDE_NAO_CONFIGURADO: return FT_SENSE_SAUDE_NAO_CONFIGURADO;
    case SENSE_SAUDE_OFFLINE:         return FT_SENSE_SAUDE_OFFLINE;
    case SENSE_SAUDE_SEM_MEDIDA:
    default:                          return FT_SENSE_SAUDE_SEM_MEDIDA;
  }
}

static int senseTemDesfazer(void) {
  return farolacao_rede_hdr_desligado_ativo() || farolacao_addon_isolados_n() > 0;
}

/* D8-03 "Depois": esconde o cartao de calibracao deste perfil ate o app
 * reabrir. O rascunho do Escolha 5 fica (so descarte explicito o limpa). */
static int senseCalAdiadoPerfil = -1, senseCalCol;
static int sensePrecisaCalibrar(void) {
  if (respEst) return 0;
  FarolGosto m;
  if (senseChip == SPSENSE_CH_SAUDE) return 0;
  if (senseCalAdiadoPerfil >= 0 && senseCalAdiadoPerfil == perfis_ativo()) return 0;
  if (!farolsinal_recomendar() || perfil_infantil_ativo() || seguro_perfil_ativo())
    return 0;
  if (!farolsinal_modelo(&m)) return 0;
  return roteiro_perfil_frio() || farolrec_nivel(&m) == 0;
}

static void reconstruirSenseSaude(void) {
  senseSaudeN = sensesaude_listar(senseSaude, SPSENSE_SAUDE_MAX, &senseSaudeRev);
  if (senseSaudeN < 0) senseSaudeN = 0;
  if (senseSaudeN > SPSENSE_SAUDE_MAX) senseSaudeN = SPSENSE_SAUDE_MAX;
  senseSaudeUltTs = time(NULL);

  /* D8-05/06 (G82tr/x9v8Q): campo, resumo com Diagnosticar/Avaliar TV, um
     cartao por servico com problema, a tabela dos saudaveis (com a mediana em
     barra), a dos demais (sem medida, desligado, nao configurado) e "O que o
     Sense mudou" com Desfazer. So as acoes recebem foco. */
  { int nOk = 0, nOut = 0;
    senseSaudeRowsN = 0;
    senseMudouChave[0] = 0;
    senseMudouHdr = 0;
    for (int i = 0; i < senseSaudeN; i++)
      if (senseSaude[i].origem == SENSE_SAUDE_ADDON && senseSaude[i].quarentena &&
          senseSaude[i].estado != SENSE_SAUDE_OFFLINE && senseSaude[i].chave[0]) {
        snprintf(senseMudouChave, sizeof senseMudouChave, "%s", senseSaude[i].chave);
        break;
      }
    if (!senseMudouChave[0] && farolacao_rede_hdr_desligado_ativo()) senseMudouHdr = 1;
    senseSaudeRows[senseSaudeRowsN++] = (SpSenseRow){ SPSR_HERO, -1, 64.0f };
    senseSaudeRows[senseSaudeRowsN++] = (SpSenseRow){ SPSR_CHIPS, -1, SENSE_FILTROS_H };
    senseSaudeAcoesRow = senseSaudeRowsN;
    senseSaudeRows[senseSaudeRowsN++] = (SpSenseRow){ SPSR_RESUMO, -1, 197.0f };
    for (int i = 0; i < senseSaudeN; i++) {
      const SenseSaudeLinha *ln = &senseSaude[i];
      if (sensesaude_linha_fora(ln) || ln->estado == SENSE_SAUDE_LENTO)
        senseSaudeRows[senseSaudeRowsN++] = (SpSenseRow){ SPSR_SERVICO, i, 82.0f };
      else if (ln->estado == SENSE_SAUDE_OK) nOk++;
      else nOut++;
    }
    if (nOk > 0) senseSaudeRows[senseSaudeRowsN++] = (SpSenseRow){ SPSR_TABELA, -1, 48.0f + 64.0f * (float)nOk };
    if (nOut > 0) senseSaudeRows[senseSaudeRowsN++] = (SpSenseRow){ SPSR_OUTROS, -1, 48.0f + 64.0f * (float)nOut };
    if (senseTemDesfazer()) senseSaudeRows[senseSaudeRowsN++] = (SpSenseRow){ SPSR_MUDOU, -1, 213.0f }; }
  if (senseSaudeCol > 1) senseSaudeCol = 1;
}

static int senseSaudeFocavel(int i) {
  int t, si;
  if (i < 0 || i >= senseSaudeRowsN) return 0;
  t = senseSaudeRows[i].tipo; si = senseSaudeRows[i].servIdx;
  if (t == SPSR_HERO || t == SPSR_CHIPS || t == SPSR_RESUMO || t == SPSR_MUDOU) return 1;
  return t == SPSR_SERVICO && si >= 0 && si < senseSaudeN &&
         senseSaude[si].origem == SENSE_SAUDE_ADDON && senseSaude[si].quarentena && senseSaude[si].chave[0];
}
static int senseSaudeVizinho(int de, int d) {
  for (int i = de + d; i >= 0 && i < senseSaudeRowsN; i += d) if (senseSaudeFocavel(i)) return i;
  return -1;
}

static void reconstruirSense(void) {
  FarolAchaTipo t = senseChip == SPSENSE_CH_CURTO ? FA_CURTO
                  : senseChip == SPSENSE_CH_NAO_VI ? FA_NAO_VI
                  : FA_SURPRESA;
  unsigned rev = 0;
  if (senseChip == SPSENSE_CH_SAUDE) {
    sensePickN = 0;
    sensePickRev = cat_revisao();
    reconstruirSenseSaude();
    return;
  }
  sensePickN = farolacha_listar_rev(t, FAROL_ACHA_CURTO_PADRAO, sensePicks, (int)(sizeof sensePicks / sizeof sensePicks[0]), sensePickSeed, &rev);
  sensePickRev = rev;
}

// COMPOSICAO SIMPLES (D8-01..10 spq0P; SENSE.md 5 "Neutro"): perfil sem sinal
// de gosto verificavel (recomendacoes desligadas, sem modelo, nivel 0,
// infantil ou protegido) abre com o campo em largura total, filtros em
// pilula com "Me ajuda a escolher?" primeiro e o cartao "Para agora" de 3
// cartazes, sem saudacao, acoes nem atalhos.
static int senseSimplesCache = -1;
static void senseCompor(int outra);
static int shotFmt = -1;   /* so NV_SHOT_HOOKS muda: forca um formato para a foto */
#ifdef NV_SHOT_HOOKS
static int shotSimples = -1;
static void senseSelecionarChip(int ch);
static int senseRowCont(void);
void spainel_shot_simples(int v) { shotSimples = v; senseSimplesCache = -1; senseCompor(0); }
/* D8-15/16: Destaque com "Curtos para hoje"; why = 1 abre os motivos. Foco no 2o botao. */
int spainel_shot_destaque(int why) {
  shotFmt = SFMT_DESTAQUE;
  if (!why) senseSelecionarChip(1);
  shotFmt = -1;
  if (senseFmt != SFMT_DESTAQUE) return 0;
  senseContCol = 1; senseWhy = why; senseWhyT = 0;
  foco = senseRowCont();
  return 1;
}
#endif
static int senseSimples(void) {
  if (respEst) return 0;
#ifdef NV_SHOT_HOOKS
  if (shotSimples >= 0) return shotSimples;
#endif
  if (senseSimplesCache < 0) {
    FarolGosto m;
    int sinal = farolsinal_recomendar() && !perfil_infantil_ativo() && !seguro_perfil_ativo() &&
                farolsinal_modelo(&m) && farolrec_nivel(&m) > 0 && !roteiro_perfil_frio();
    senseSimplesCache = !sinal;
  }
  return senseSimplesCache;
}
static int sensePrecisaCalibrar(void);
// spq0P/vzlyD: na composicao simples o cartao de calibracao fica entre o
// campo e os filtros (campo, avisos, filtros, conteudo — SENSE.md 5).
/* D8-04 (d6AEN): aviso de Saude entre o campo e os filtros quando algum
 * servico esta fora, lento, em quarentena ou o Sense mexeu no HDR. */
static SenseSaudeLinha senseAvLin[SPSENSE_SAUDE_MAX];
static int senseAvN = -1;
static unsigned senseAvRev;
static Uint32 senseAvT;
static int senseAvisoSaude(void) {
  unsigned rev = 0;
  int prob = 0;
  if (senseChip == SPSENSE_CH_SAUDE || perfil_infantil_ativo()) return 0;
  if (senseAvN < 0 || SDL_GetTicks() - senseAvT > 2000u) {
    (void)sensesaude_listar(NULL, 0, &rev);
    if (senseAvN < 0 || rev != senseAvRev) {
      senseAvN = sensesaude_listar(senseAvLin, SPSENSE_SAUDE_MAX, &senseAvRev);
      if (senseAvN < 0) senseAvN = 0;
      if (senseAvN > SPSENSE_SAUDE_MAX) senseAvN = SPSENSE_SAUDE_MAX;
    }
    senseAvT = SDL_GetTicks();
  }
  for (int i = 0; i < senseAvN; i++)
    if (sensesaude_linha_fora(&senseAvLin[i]) || senseAvLin[i].estado == SENSE_SAUDE_LENTO) prob = 1;
  return prob || farolacao_rede_hdr_desligado_ativo();
}
/* D8-02 (zVlMY): perfil que so permitiu "So nesta TV" ve o aviso do modo
 * local no mesmo lugar do aviso de Saude. Saude tem prioridade: e o que
 * pede acao agora. 1 = Saude, 2 = so nesta TV. */
enum { SENSE_AV_NADA = 0, SENSE_AV_SAUDE = 1, SENSE_AV_LOCAL = 2 };
static int senseAvisoTipo(void) {
  if (senseChip == SPSENSE_CH_SAUDE || perfil_infantil_ativo()) return SENSE_AV_NADA;
  if (senseAvisoSaude()) return SENSE_AV_SAUDE;
  if (farolconsent_estado() == FAROL_CONSENT_SO_TV) return SENSE_AV_LOCAL;
  return SENSE_AV_NADA;
}
#ifdef NV_SHOT_HOOKS
static int shotAviso = -1;
void spainel_shot_aviso_saude(int v) { shotAviso = v; }
#define SENSE_AVISO_TIPO() (respEst ? SENSE_AV_NADA : shotAviso >= 0 ? shotAviso : senseAvisoTipo())
#else
#define SENSE_AVISO_TIPO() (respEst ? SENSE_AV_NADA : senseAvisoTipo())
#endif
#define SENSE_AVISO() (SENSE_AVISO_TIPO() != SENSE_AV_NADA)
static int senseNAv(void) { return SENSE_AVISO() + sensePrecisaCalibrar(); }
/* SENSE.md 5: campo, avisos aplicaveis, filtros, conteudo — nos dois formatos. A nota de
 * recusa (D8-22) entra entre os filtros e o conteudo. */
static int senseFioModo(void) { return senseWhy && !respEst && senseFmt == SFMT_DESTAQUE && senseCartasN > 0 && senseFio.nEv > 0; }
static int senseRecModo(void) { return senseRec && !respEst && senseRecN > 0; }
static int senseNotaVale(void) { return senseNotaMs > 0.0f && !respEst && !senseRecModo() && senseChip != SPSENSE_CH_SAUDE && senseCartasN > 0; }
static int senseIniCont(void) { return 2 + senseNAv() + senseNotaVale(); }
static int senseRowNota(void) { return senseNotaVale() ? senseIniCont() - 1 : -10; }
static int senseRowAviso(void) { return SENSE_AVISO() && !senseRecModo() ? 1 : -10; }
static int senseRowChips(void) { return senseRecModo() || pcModo() ? -10 : 1 + senseNAv(); }
static int senseRowCal(void) { return 1 + SENSE_AVISO(); }
static int senseNLinhas(void) {
  int cal;
  if (senseRecModo()) return 1 + senseRecN;
  if (pcModo()) return respEst == RESP_PECA && !pcTemFoco() ? 1 : 2;   /* campo e a peca */
  if (respEst) return 4;   /* campo, filtros, cartao, atalhos */
  if (senseChip == SPSENSE_CH_SAUDE) {
    if (senseSaudeRowsN <= 0) reconstruirSenseSaude();
    return senseSaudeRowsN;
  }
  cal = senseNAv();
  if (senseSimples()) return senseIniCont() + (senseCartasN > 0 ? 1 : 0) + (cal ? 0 : 2);   /* com aviso, so o cartao (d6AEN) */
  return senseIniCont() + (senseCartasN > 0 ? 1 : 0) + 1 + 1;   /* conteudo, acoes, rodape (D8 NEYGp) */
}

static int sensePrecisaCalibrar(void);
// UM SO CABECALHO (23/12): saudacao, campo, filtros e conteudo nos mesmos
// lugares em toda a aba, com ou sem resposta. Nada pula ao trocar de estado.
#define SENSE_CAMPO_Y  180.0f
#define SENSE_VAO       16.0f
static float respY(int i) {
  static const float Y[4] = { SENSE_CAMPO_Y, 260.0f, 324.0f, 842.0f };
  if (pcModo() && i > 0) return SENSE_CAMPO_Y + 84.0f;
  return Y[i < 0 ? 0 : i > 3 ? 3 : i];
}
static float respH(int i) { return i > 0 && pcModo() ? pcAltura() : i == 0 ? 64.0f : i == 1 ? SENSE_FILTROS_H : i == 2 ? 502.0f : 60.0f; }
static float senseAntes(int i) {
  int saude = senseChip == SPSENSE_CH_SAUDE;
  if (i == 0) return SP_Y + SENSE_CAMPO_Y - listaTopo() - SP_FOCO_AR;
  if (respEst) return respY(i) - respY(i - 1) - respH(i - 1);
  if (senseRecModo()) return i == 1 ? 22.0f : 6.0f;
  if (saude) {
    int t = i < senseSaudeRowsN ? senseSaudeRows[i].tipo : SPSR_MUDOU;
    if (t == SPSR_CHIPS || t == SPSR_RESUMO) return SENSE_VAO;
    if (t == SPSR_SERVICO) return senseSaudeRows[i - 1].tipo == SPSR_SERVICO ? 8.0f : 18.0f;
    return t == SPSR_MUDOU ? 18.0f : 16.0f;
  }
  if (i == senseRowAviso() || (sensePrecisaCalibrar() && i == senseRowCal())) return 16.0f;
  return 16.0f;
}

static float senseAltLinha(int i) {
  int cal = senseNAv();
  if (respEst) return respH(i);
  if (senseRecModo()) return i == 0 ? 64.0f : 62.0f;
  if (i == senseRowNota()) return 60.0f;
  float nota = i == 0 && senseFraseVoltou && senseFrase[0] ? 69.0f : 0.0f;   /* D8-08 */
  if (senseChip == SPSENSE_CH_SAUDE) {
    if (senseSaudeRowsN <= 0) reconstruirSenseSaude();
    return (i >= 0 && i < senseSaudeRowsN) ? senseSaudeRows[i].h + nota : 56.0f;
  }
  if (i == 0) return 64.0f + nota;
  if (i == senseRowAviso()) return SENSE_AVISO_TIPO() == SENSE_AV_LOCAL ? 183.0f : 203.0f;
  if (sensePrecisaCalibrar() && i == senseRowCal()) return SPSENSE_CALIBRAR_H;
  if (i == senseRowChips()) return SENSE_FILTROS_H;
  (void)cal;
  if (senseCartasN > 0 && i == senseIniCont()) return senseFmt == SFMT_NEUTRO ? 411.0f : 444.0f;
  if (i == senseNLinhas() - 2) return 46.0f;
  return senseSimples() ? 61.0f : 72.0f;
}

int spainel_sense_desfazer_saude_alvo(const char *chave, int hdr) {
  /* O cartao descreve uma intervencao por vez. O alvo vem do cartao e e
     revalidado aqui: uma quarentena nova nunca herda o Desfazer da anterior. */
  if (chave && chave[0]) {
    if (!farolacao_addon_isolado(chave, NULL)) return 0;
    return farolacao_addon_desfazer(chave);
  }
  if (hdr) {
    if (!farolacao_rede_hdr_desligado_ativo()) return 0;
    return farolacao_rede_desfazer_hdr();
  }
  return 0;
}
static void senseDesfazerSaude(void) {
  if (senseMudouChave[0]) (void)spainel_sense_desfazer_saude_alvo(senseMudouChave, 0);
  else if (senseMudouHdr) (void)spainel_sense_desfazer_saude_alvo(NULL, 1);
}
void spainel_sense_desfazer_saude(void) { senseDesfazerSaude(); }   /* D8-09: o Desfazer do painel */

/* D8-07/08 (VkLgt/G175v): o campo aceita digitacao; Enviar so com frase;
 * ao voltar do painel a frase fica e uma nota diz isso. */
const char *spainel_sense_frase(void) { return senseFrase[0] ? senseFrase : respFrase; }
static void senseApagarUltimo(void) {
  size_t n = strlen(senseFrase);
  while (n > 0) { unsigned char c = (unsigned char)senseFrase[--n]; senseFrase[n] = 0; if ((c & 0xC0) != 0x80) break; }
  if (!senseFrase[0]) senseFraseVoltou = 0;
}
int spainel_pediu_sense(int *arg) {
  if (!sensePedido) return 0;
  int v = sensePedido;
  if (arg) *arg = sensePedidoArg;
  sensePedido = 0;
  sensePedidoArg = 0;
  return v;
}

int spainel_sense_comparar_indices(int *catIndices, int max) {
  if (!catIndices || max <= 0) return 0;
  int n = senseCmpN < max ? senseCmpN : max;
  for (int i = 0; i < n; i++) catIndices[i] = senseCmpIdx[i];
  return n;
}

void spainel_abrir_sense(void) {
  spainel_ir_aba(SP_ABA_SENSE);
}

static void juntar(char *dst, size_t tam, const char *parte);
// O 1o genero de verdade (pula o TIPO, "Filme"/"Série"/"Movie"...).
static void senseGeneroN(const CatItem *ci, int k, char *g, size_t tam) {
  /* "Movie  ·  Horror  ·  Science Fiction": o separador vem com 1 ou 2
     espacos; corta no ponto e apara, e pula o rotulo de tipo. */
  const char *gs = ci->genero;
  g[0] = 0;
  while (gs && *gs) {
    const char *sep = strstr(gs, "\xc2\xb7"), *a = gs, *b = sep ? sep : gs + strlen(gs);
    while (a < b && *a == ' ') a++;
    while (b > a && b[-1] == ' ') b--;
    size_t n = (size_t)(b - a);
    static const char *const TIPOS[] = { "Filme", "Movie", "Série", "Series", "TV Show", "Programa de TV" };
    int ehTipo = n == 0;
    for (size_t t = 0; t < sizeof TIPOS / sizeof TIPOS[0] && !ehTipo; t++)
      ehTipo = n == strlen(TIPOS[t]) && !strncmp(a, TIPOS[t], n);
    if (!ehTipo) { const char *f = i18n("Filme"), *sr = i18n("Série");
      ehTipo = (n == strlen(f) && !strncmp(a, f, n)) || (n == strlen(sr) && !strncmp(a, sr, n)); }
    if (!ehTipo && k-- == 0) { snprintf(g, tam, "%.*s", (int)(n < tam - 1 ? n : tam - 1), a); return; }
    gs = sep ? sep + 2 : NULL;
  }
}
// D8-14: a expressao curta de clima, so pelo genero (nao inventa gosto).
// strcasestr e extensao GNU que a toolchain da webOS nao declara (o build
// ARM da C9 parava aqui).
static const char *senseAcha(const char *h, const char *n) {
  size_t ln = strlen(n);
  for (; *h; h++) if (!strncasecmp(h, n, ln)) return h;
  return ln ? NULL : h;
}
static const char *senseClima(const char *g) {
  if (senseAcha(g, "fic") || senseAcha(g, "sci")) return "Se perder";
  if (senseAcha(g, "terror") || senseAcha(g, "horror")) return "Sentir um arrepio";
  if (senseAcha(g, "suspense") || senseAcha(g, "thriller") || senseAcha(g, "crime")) return "Ir mais fundo";
  if (senseAcha(g, "comédia") || senseAcha(g, "comedy")) return "Rir um pouco";
  if (senseAcha(g, "romance")) return "Algo leve";
  if (senseAcha(g, "aventura") || senseAcha(g, "adventure") || senseAcha(g, "ação") || senseAcha(g, "action")) return "Ir longe";
  if (senseAcha(g, "anima")) return "Para todos";
  if (senseAcha(g, "drama")) return "Sentir junto";
  if (senseAcha(g, "document")) return "Descobrir";
  return "Outro clima";
}
static void senseGenero(const CatItem *ci, char *g, size_t tam) { senseGeneroN(ci, 0, g, tam); }
// WS2py: a dupla precisa de propostas que se diferenciam. Cada cartao leva
// o clima de um genero que o outro nao tem; sem isso o par nao serve.
static int senseClimaDe(const CatItem *ci, const CatItem *outro, const char *evita) {
  char g[64];
  for (int k = 0; k < 6; k++) {
    senseGeneroN(ci, k, g, sizeof g);
    if (!g[0]) break;
    const char *c = senseClima(g);
    int doOutro = 0;
    if (!strcmp(c, "Outro clima") || (evita && !strcmp(c, evita))) continue;
    for (int j = 0; j < 6 && !doOutro; j++) {
      char h[64];
      senseGeneroN(outro, j, h, sizeof h);
      if (!h[0]) break;
      doOutro = !strcmp(senseClima(h), c);
    }
    if (!doOutro) return k;
  }
  return -1;
}
static void senseCarta(const CatItem *ci, int idx, int minutos, SenseCarta *c) {
  int ano = nv_ano_meta(ci->meta);
  char dur[32] = "";
  memset(c, 0, sizeof *c);
  snprintf(c->imdb, sizeof c->imdb, "%s", ci->imdb);
  snprintf(c->titulo, sizeof c->titulo, "%s", ci->titulo[0] ? ci->titulo : ci->imdb);
  snprintf(c->sinopse, sizeof c->sinopse, "%s", ci->sinopse);
  snprintf(c->arte, sizeof c->arte, "%s", ci->backdrop);
  snprintf(c->poster, sizeof c->poster, "%s", ci->poster);
  senseGenero(ci, c->genero, sizeof c->genero);
  snprintf(c->clima, sizeof c->clima, "%s", senseClima(c->genero));
  c->catIdx = idx; c->min = minutos;
  c->serie = !strcmp(ci->tipo, "series");
  if (minutos > 0) {
    if (minutos >= 60) snprintf(dur, sizeof dur, "%d h %d min", minutos / 60, minutos % 60);
    else snprintf(dur, sizeof dur, "%d min", minutos);
  }
  c->meta[0] = 0;
  // Serie (D8-15, O1-03): "2005 · Série · 24 min por episódio".
  if (c->serie) {
    if (ano > 0) snprintf(c->meta, sizeof c->meta, "%d", ano);
    juntar(c->meta, sizeof c->meta, i18n("Série"));
    if (minutos > 0) snprintf(dur, sizeof dur, i18n("%d min por episódio"), minutos);
    juntar(c->meta, sizeof c->meta, minutos > 0 ? dur : c->genero);
    return;
  }
  if (ano > 0) { char ab[8]; snprintf(ab, sizeof ab, "%d", ano); juntar(c->meta, sizeof c->meta, ab); }
  juntar(c->meta, sizeof c->meta, dur);
  juntar(c->meta, sizeof c->meta, c->genero);
}
// D8-12: na dupla a meta e "1 h 46 min · Romance", sem o ano.
static void senseSemAno(char *m) {
  char *p = strstr(m, " \xc2\xb7 ");
  if (p && p - m == 4 && m[0] >= '0' && m[0] <= '9') memmove(m, p + 4, strlen(p + 4) + 1);
}
// A COMPOSICAO: os formatos viaveis com os dados de agora; "outra" pula o
// formato atual e a mesma escolha. Retomar (D8-13) so com uma janela de tempo
// informada nesta sessao, que a Dock ainda nao recebe: nao entra.
static int senseFora(const CatItem *ci) {   // recusado nesta TV (D8-21)
  char g[64];
  if (!ci || !ci->imdb[0]) return 0;
  senseGenero(ci, g, sizeof g);
  return sensememo_recusado(perfis_ativo(), ci->imdb, g, (long long)time(NULL));
}
static void senseCompor(int outra) {
  SenseCarta cand[4][3];
  int nC[4] = { 0, 0, 0, 0 }, k, f, melhor = -1;
  unsigned custo = 1000;
  if (senseChip == SPSENSE_CH_SAUDE) return;
  senseSimplesCache = -1;
  if (senseSimples()) {
    int n = 0;
    for (k = 0; k < sensePickN && n < 3; k++) {
      const CatItem *ci = farolacha_item(&sensePicks[k], sensePickRev);
      if (ci && ci->imdb[0] && ci->poster[0] && !senseFora(ci)) { senseCarta(ci, sensePicks[k].indice, sensePicks[k].minutos, &senseCartas[n]); senseCartas[n++].motivo = sensePicks[k].motivo; }
    }
    senseFmt = n > 0 ? SFMT_NEUTRO : SFMT_NENHUM;
    senseCartasN = n;
    if (senseContCol >= n) senseContCol = 0;
    movimentoCartas = (SenseMov){ .alvo = -1 };
    if (outra) { senseTrocaT = SDL_GetTicks(); sedaVel += 1.2f; }
    return;
  }
  // Destaque: o 1o palpite com arte panoramica.
  for (k = 0; k < sensePickN && !nC[SFMT_DESTAQUE]; k++) {
    const CatItem *ci = farolacha_item(&sensePicks[k], sensePickRev);
    if (ci && ci->imdb[0] && ci->backdrop[0] && !senseFora(ci)) { senseCarta(ci, sensePicks[k].indice, sensePicks[k].minutos, &cand[SFMT_DESTAQUE][0]); cand[SFMT_DESTAQUE][0].motivo = sensePicks[k].motivo; nC[SFMT_DESTAQUE] = 1; }
  }
  // Climas (f7PxmB): tres palpites com propostas de clima diferentes, na
  // ordem dos palpites; sem genero conhecido o palpite nao entra.
  { int n3 = 0;
    for (k = 0; k < sensePickN && n3 < 3; k++) {
      const CatItem *ci = farolacha_item(&sensePicks[k], sensePickRev);
      SenseCarta c;
      int rep = 0;
      if (!ci || !ci->imdb[0] || !ci->poster[0] || senseFora(ci)) continue;
      senseCarta(ci, sensePicks[k].indice, sensePicks[k].minutos, &c);
      if (!c.genero[0] || !strcmp(c.clima, "Outro clima")) continue;
      for (int q = 0; q < n3; q++)
        if (!strcmp(cand[SFMT_CLIMAS][q].clima, c.clima) || !strcmp(cand[SFMT_CLIMAS][q].imdb, c.imdb)) rep = 1;
      if (rep) continue;
      c.motivo = sensePicks[k].motivo;
      cand[SFMT_CLIMAS][n3++] = c;
    }
    if (n3 == 3) nC[SFMT_CLIMAS] = 3; }
  // Dupla: dois filmes SALVOS e nao comecados com o mesmo genero (so no
  // filtro "Para agora": os outros filtros tem regra que a lista nao sabe).
  if (senseChip == SPSENSE_CH_AGORA) {
    int n = cat_n(), a0 = -1, i, j, desl = (int)(sensePickSeed % 7u);
    char g0[64], g1[64];
    for (i = 0; i < n && nC[SFMT_DUPLA] < 2; i++) {
      const CatItem *ci = cat_item((i + desl) % n);
      if (!ci || !ci->naLista || ci->progresso > 0 || strcmp(ci->tipo, "movie") || !ci->imdb[0] || !ci->poster[0] || senseFora(ci)) continue;
      senseGenero(ci, g0, sizeof g0);
      if (!g0[0]) continue;
      for (j = i + 1; j < n; j++) {
        const CatItem *cj = cat_item((j + desl) % n);
        if (!cj || !cj->naLista || cj->progresso > 0 || strcmp(cj->tipo, "movie") || !cj->imdb[0] || !cj->poster[0] || senseFora(cj)) continue;
        if (!strcmp(cj->imdb, ci->imdb)) continue;
        senseGenero(cj, g1, sizeof g1);
        if (strcmp(g0, g1)) continue;
        { int ki = senseClimaDe(ci, cj, NULL), kj;
          char gi[64], gj[64];
          if (ki < 0) continue;
          senseGeneroN(ci, ki, gi, sizeof gi);
          kj = senseClimaDe(cj, ci, senseClima(gi));
          if (kj < 0) continue;
          senseGeneroN(cj, kj, gj, sizeof gj);
          senseCarta(ci, (i + desl) % n, farolacha_minutos_meta(ci->meta), &cand[SFMT_DUPLA][0]);
          senseCarta(cj, (j + desl) % n, farolacha_minutos_meta(cj->meta), &cand[SFMT_DUPLA][1]);
          senseSemAno(cand[SFMT_DUPLA][0].meta); senseSemAno(cand[SFMT_DUPLA][1].meta);
          snprintf(cand[SFMT_DUPLA][0].clima, sizeof cand[SFMT_DUPLA][0].clima, "%s", senseClima(gi));
          snprintf(cand[SFMT_DUPLA][1].clima, sizeof cand[SFMT_DUPLA][1].clima, "%s", senseClima(gj)); }
        nC[SFMT_DUPLA] = 2; a0 = i;
        break;
      }
    }
    (void)a0;
  }
  // Retomar (D8-13): so com a janela explicita da sessao; dois episodios de
  // series diferentes em andamento (0 < progresso < 100) cujo restante cabe
  // nela (em segundos). Sem um par, o formato nao existe.
  { int jan = senseacao_janela_segundos();
    if (jan > 0) {
      int r, nf = cat_n_fileiras();
      for (r = 0; r < nf && nC[SFMT_RETOMAR] < 2; r++) {
        const CatFileira *fl = cat_fileira(r);
        int i;
        if (!fl || strcmp(fl->chave, "continue_watching")) continue;
        for (i = fl->ini; i < fl->ini + fl->n && nC[SFMT_RETOMAR] < 2; i++) {
          const CatItem *ci = cat_item(i);
          int rs = ci ? (ci->restanteSeg > 0 ? ci->restanteSeg : ci->restanteMin * 60) : 0;
          if (!ci || !ci->imdb[0] || ci->progresso <= 0 || ci->progresso >= 100 || rs <= 0) continue;
          if (prog_adiado_vence_em(ci->imdb, ci->tipo, ci->retomadoMs, ci->progresso)) continue;
          /* gMBJy: dois EPISODIOS de series diferentes; filme nao entra */
          if (strcmp(ci->tipo, "series") || ci->temporada <= 0 || ci->episodio <= 0) continue;
          if (rs > jan) continue;   /* 35 min: 2100 s cabe, 2101 s nao */
          if (nC[SFMT_RETOMAR] == 1 && !strcmp(cand[SFMT_RETOMAR][0].imdb, ci->imdb)) continue;
          { SenseCarta *c = &cand[SFMT_RETOMAR][nC[SFMT_RETOMAR]];
            char m[96];
            senseCarta(ci, i, 0, c);
            c->prog = ci->progresso; c->temp = ci->temporada; c->ep = ci->episodio; c->restMin = (rs + 59) / 60;   /* arredonda para cima so na exibicao */
            if (ci->temporada > 0 && ci->episodio > 0) snprintf(m, sizeof m, i18n("T%d E%d   \xc2\xb7   %d min restantes"), ci->temporada, ci->episodio, c->restMin);
            else snprintf(m, sizeof m, i18n("%d min restantes"), c->restMin);
            snprintf(c->meta, sizeof c->meta, "%s", m);
            nC[SFMT_RETOMAR]++; }
        }
      }
      if (nC[SFMT_RETOMAR] < 2) nC[SFMT_RETOMAR] = 0;
    }
  }
  for (f = 0; f < 4; f++) {
    int mesma = 0;
    unsigned c;
    if (!nC[f]) continue;
    if (f == senseFmt && senseCartasN == nC[f]) {
      mesma = 1;
      for (k = 0; k < nC[f]; k++) if (strcmp(cand[f][k].imdb, senseCartas[k].imdb)) mesma = 0;
    }
    if (outra && mesma) continue;
    if (shotFmt >= 0) { if (f == shotFmt) { melhor = f; break; } continue; }
    c = 8u * (unsigned)(f == senseFmtHist[0]) + 4u * (unsigned)(f == senseFmtHist[1]) + 2u * (unsigned)mesma + (unsigned)f;
    if (c < custo) { custo = c; melhor = f; }
  }
  if (melhor < 0) { if (!outra) { senseFmt = SFMT_NENHUM; senseCartasN = 0; } return; }
  senseFmt = melhor;
  senseCartasN = nC[melhor];
  for (k = 0; k < senseCartasN; k++) senseCartas[k] = cand[melhor][k];
  senseFmtHist[1] = senseFmtHist[0]; senseFmtHist[0] = melhor;
  senseWhy = 0; senseContCol = 0;
  movimentoCartas = (SenseMov){ .alvo = -1 };
  if (outra) { senseTrocaT = SDL_GetTicks(); sedaVel += 1.2f; }
}
// A fileira de acoes (D8): Outra sugestao, Comparar (dupla/climas com os
// itens validos no catalogo) e Ver mais. Devolve n e preenche os tipos.
enum { SACAO_OUTRA, SACAO_CMP, SACAO_VER };
static int senseAcoes(int *t) {
  int n = 0, k, cmp = (senseFmt == SFMT_DUPLA || senseFmt == SFMT_CLIMAS) && senseCartasN >= 2;
  for (k = 0; k < senseCartasN && cmp; k++) if (senseCartas[k].catIdx < 0) cmp = 0;
  if (senseFmt != SFMT_DESTAQUE) t[n++] = SACAO_OUTRA;   /* no cartao unico ela mora nas acoes dele */
  if (cmp) t[n++] = SACAO_CMP;
  t[n++] = SACAO_VER;
  return n;
}
static int senseRowCont(void) { return pcModo() ? 1 : respEst ? 2 : senseRecModo() ? -10 : senseCartasN > 0 ? senseIniCont() : -1; }
static int senseRowPe(void);
static int senseRowAcoes(void) { return respEst || senseRecModo() || (senseSimples() && senseNAv()) ? -10 : senseIniCont() + (senseCartasN > 0 ? 1 : 0); }
static int senseRowPe(void) { return pcModo() ? -10 : respEst ? 3 : senseRowAcoes() < 0 ? -10 : senseRowAcoes() + 1; }   /* sofa, familia, gosto */
// Ao mudar o catalogo: as cartas que sumiram refazem a composicao.
static void senseValidarCartas(void) {
  int k;
  for (k = 0; k < senseCartasN; k++)
    if (cat_indice_por_imdb(senseCartas[k].imdb) < 0) { senseCompor(0); return; }
}

static void senseSelecionarChip(int ch) {
  int nosFiltros = respEst && foco == 1;
  if (ch < 0 || ch >= SPSENSE_CH_N) return;
  if (ch != senseChip || respEst) { trocaCorpo(); sedaVel += 1.2f; }
  senseRecusa = senseRec = senseCampoCol = 0; senseNotaMs = 0.0f;
  senseRespLimpar(0);
  senseChip = ch;
  senseChipCol = ch + 1;   /* a coluna 0 e "3 perguntas" */
  sensePickSeed += 2654435769u;
  reconstruirSense();
  senseCompor(0);
  scrollY = 0.0f;
  velY = 0.0f;
  /* D8-05: ao entrar na Saude o foco vai a Diagnosticar */
  senseSaudeRolar = 0.0f;
  if (nosFiltros) foco = senseRowChips();
  if (ch == SPSENSE_CH_SAUDE) { foco = senseSaudeAcoesRow; senseSaudeCol = 0; }
}

// --- O1 NA DOCK ----------------------------------------------------------------
enum { RESP_AC_NADA = 0, RESP_AC_CANCELAR, RESP_AC_TENTAR, RESP_AC_SAUDE, RESP_AC_DESFAZER, RESP_AC_SALVOS, RESP_AC_VOLTAR,
       RESP_AC_SUG, RESP_AC_ASSISTIR, RESP_AC_PORQUE, RESP_AC_OUTRA, RESP_AC_MAIS, RESP_AC_LISTA, RESP_AC_REFAZER, RESP_AC_SAIR, RESP_AC_SALVAR };
static int senseSalva(const SenseCarta *c);
static int pedidoSalvar, temPedidoSalvar;
typedef struct { const char *rot; int acao, arg; } RespBotao;
#define RESP_BOTOES 5
static SenseCarta respSalvos[3];
static const SenseBloco *respBloco(SenseBlocoTipo t) {
  int i;
  for (i = 0; i < respR.nBlocos; i++) if (respR.blocos[i].tipo == t) return &respR.blocos[i];
  return NULL;
}
static int respBotoes(RespBotao *b) {
  int n = 0, i;
  switch (respEst) {
    case RESP_PENSANDO: b[n++] = (RespBotao){ "Cancelar pedido", RESP_AC_CANCELAR, 0 }; break;
    case RESP_FEITO:
      if (respR.undoDisponivel) b[n++] = (RespBotao){ FT_ACAO_DESFAZER, RESP_AC_DESFAZER, 0 };
      b[n++] = (RespBotao){ "Abrir Salvos", RESP_AC_SALVOS, 0 }; break;
    case RESP_DESFEITO: b[n++] = (RespBotao){ "Voltar à resposta", RESP_AC_VOLTAR, 0 }; break;
    case RESP_ERRO:
      b[n++] = (RespBotao){ "Tentar de novo", RESP_AC_TENTAR, 0 };
      b[n++] = (RespBotao){ "Ver saúde da TV", RESP_AC_SAUDE, 0 }; break;
    case RESP_LISTA:
      b[n++] = (RespBotao){ "Abrir lista", RESP_AC_LISTA, 0 };
      if (respR.undoDisponivel) b[n++] = (RespBotao){ FT_ACAO_DESFAZER, RESP_AC_DESFAZER, 0 };
      break;
    case RESP_LISTA_FALHA:
      b[n++] = (RespBotao){ "Tentar de novo", RESP_AC_REFAZER, 0 };
      b[n++] = (RespBotao){ "Cancelar", RESP_AC_SAIR, 0 }; break;
    case RESP_LISTA_DESFEITA: b[n++] = (RespBotao){ "Outra sugestão", RESP_AC_OUTRA, 0 }; break;
    case RESP_VAZIO:
      for (i = 0; i < respR.nSugestoes && n < 3; i++)
        if (respR.sugestoes[i][0]) b[n++] = (RespBotao){ respR.sugestoes[i], RESP_AC_SUG, i };
      if (!n) b[n++] = (RespBotao){ "Outra sugestão", RESP_AC_OUTRA, 0 };
      break;
    case RESP_PRONTO: case RESP_RETORNO:
      b[n++] = (RespBotao){ "Assistir", RESP_AC_ASSISTIR, 0 };
      b[n++] = (RespBotao){ respWhy ? "Voltar" : "Por que este?", RESP_AC_PORQUE, 0 };
      if (respWhy) break;
      b[n++] = (RespBotao){ senseSalva(&respCarta) ? "Salvo" : "Salvar", RESP_AC_SALVAR, 0 };
      b[n++] = (RespBotao){ "Outra sugestão", RESP_AC_OUTRA, 0 };
      b[n++] = (RespBotao){ FT_SENSE_VER_MAIS, RESP_AC_MAIS, 0 };
      break;
    default: break;
  }
  return n;
}
// O1-09: sem servidor, a propria TV responde com o que ja esta em Salvos e ainda nao foi
// comecado. So filme com duracao conhecida: o cartao diz ate que horas ele vai.
static void respSalvosAchar(void) {
  int i, n = cat_n();
  respSalvosN = 0;
  for (i = 0; i < n && respSalvosN < 3; i++) {
    const CatItem *ci = cat_item(i);
    int m;
    if (!ci || !ci->imdb[0] || !ci->poster[0] || strcmp(ci->tipo, "movie") || ci->progresso > 0) continue;
    if (!ci->naLista && !salvos_tem(ci->imdb)) continue;
    if ((m = farolacha_minutos_meta(ci->meta)) <= 0) continue;
    { int k, rep = 0; for (k = 0; k < respSalvosN; k++) rep |= !strcmp(respSalvos[k].imdb, ci->imdb); if (rep) continue; }
    senseCarta(ci, i, m, &respSalvos[respSalvosN++]);
  }
}
static void senseRespMudar(int est) {
  if (est == RESP_ERRO) respSalvosAchar(); else respSalvosN = 0;
  respEst = est; respCol = 0; respWhy = 0; pcPens = 0;
  senseWhy = 0; senseFraseVoltou = 0;
  respT = SDL_GetTicks();
  scrollY = velY = 0.0f;
}
// Sai do modo resposta. `guardaFrase`: o pedido volta para o campo (D8-08).
static void senseRespLimpar(int guardaFrase) {
  if (!respEst) return;
  if (respEst == RESP_PENSANDO) senseacao_cancelar();
  if (guardaFrase && respFrase[0]) {
    snprintf(senseFrase, sizeof senseFrase, "%s", respFrase);
    senseFraseVoltou = 1;
  }
  respEst = RESP_NADA; respCol = respWhy = 0;
  senseTrocaT = SDL_GetTicks();
}
static int respCartaDe(const SenseTitulo *t) {
  int ci = t->imdb[0] ? cat_indice_por_imdb(t->imdb) : t->catIndice;
  const CatItem *it = ci >= 0 ? cat_item(ci) : NULL;
  if (it) {
    int m = farolacha_minutos_meta(it->meta);
    senseCarta(it, ci, m > 0 ? m : 0, &respCarta);
  } else {
    memset(&respCarta, 0, sizeof respCarta);
    respCarta.catIdx = -1;
    snprintf(respCarta.imdb, sizeof respCarta.imdb, "%s", t->imdb);
    snprintf(respCarta.titulo, sizeof respCarta.titulo, "%s", t->titulo);
    snprintf(respCarta.poster, sizeof respCarta.poster, "%s", t->poster);
    snprintf(respCarta.arte, sizeof respCarta.arte, "%s", t->backdrop);
    respCarta.serie = !strcmp(t->tipo, "series");
    snprintf(respCarta.meta, sizeof respCarta.meta, "%s", t->ano);
    juntar(respCarta.meta, sizeof respCarta.meta, i18n(respCarta.serie ? "Série" : "Filme"));
  }
  if (!respCarta.sinopse[0]) snprintf(respCarta.sinopse, sizeof respCarta.sinopse, "%s", t->sinopse);
  return respCarta.titulo[0] != 0;
}
// Grava a lista pedida. Sem gravar, a resposta fica guardada como estava: Tentar
// de novo usa os mesmos titulos (O8-04).
static int respListaCriar(void) {
  static SenseResposta antes;
  antes = respR;
  if (senseacao_overlay_lista(respR.geracao, 1)) { senseacao_overlay_estado(&respR); return 1; }
  respR = antes;
  senseRespMudar(RESP_LISTA_FALHA);
  return 0;
}
// A categoria da lista e quantos titulos dela estao mesmo gravados nela.
static int respListaCat(int *quantos) {
  const SenseBloco *ac = respBloco(SENSE_B_ACAO);
  int id = 0, n = 0, i;
  for (i = 0; ac && i < sorg_n_categorias() && !id; i++) {
    const char *nm = sorg_categoria_nome_id(sorg_categoria_id(i));
    if (nm && !strcasecmp(nm, ac->acaoAlvo[0] ? ac->acaoAlvo : "Sense")) id = sorg_categoria_id(i);
  }
  for (i = 0; ac && id && i < ac->nTitulos; i++) n += sorg_categoria_de(ac->titulos[i].imdb) == id;
  if (quantos) *quantos = n;
  return id;
}
// O8-03: Salvos por categoria, no 1o titulo da lista nova. O agrupamento de antes
// volta quando a visita acaba, e o selo "Nova" some com ela.
static void reconstruir(void);
static int listaNovaCat, listaNovaGrupo = -1;
static Uint32 listaNovaT;   /* o contorno verde dos titulos novos some em 1,7 s */
static void listaNovaFim(void) {
  if (listaNovaGrupo >= 0) sorg_definir_grupo(listaNovaGrupo);
  listaNovaCat = 0; listaNovaGrupo = -1;
}
static void listaNovaAbrir(int id) {
  int i, g = sorg_grupo();
  senseRespLimpar(0);
  trocarAba(SP_ABA_SALVOS);
  listaNovaCat = id; listaNovaT = SDL_GetTicks();
  if (g != SORG_GRUPO_CATEGORIA) { listaNovaGrupo = g; sorg_definir_grupo(SORG_GRUPO_CATEGORIA); }
  catFiltro = -1;
  reconstruir();
  foco = 0;
  for (i = 0; i < nLinhas; i++) if (linhas[i].cat == id) { foco = i; break; }
}
// Le a resposta do motor e escolhe o estado da Dock. 0 = so cabe no overlay.
static int senseRespLer(void) {
  SenseEstado e = senseacao_overlay_estado(&respR);
  const SenseBloco *ac, *ti;
  if (e == SENSE_EST_PENSANDO) {
    if (respEst != RESP_PENSANDO) { senseRespMudar(RESP_PENSANDO); pcPens = senseacao_peca_pensando(&pcPed) == 1; pcTemAnt = 0; }
    return 1;
  }
  if (e == SENSE_EST_PRONTO && respR.peca.tipo) { pcChegou(); return 1; }
  pcDesistir();
  if (e == SENSE_EST_ERRO) { senseRespMudar(RESP_ERRO); return 1; }
  if (e != SENSE_EST_PRONTO) { respEst = RESP_NADA; return 1; }
  ac = respBloco(SENSE_B_ACAO); ti = respBloco(SENSE_B_TITULOS);
  if (ac) {
    if (ac->acaoTipo != SENSE_AC_CRIAR_LISTA || ac->nTitulos < 1 || ac->acaoBloqueada) return 0;
    // Pedir a lista ja e o consentimento (23/12): a Dock grava e oferece Desfazer.
    if (!ac->acaoExecutada && !ac->acaoDesfeita && !respListaCriar()) return 1;
    ac = respBloco(SENSE_B_ACAO);
    if (!ac) return 0;
    if (ac->nTitulos > 1) { senseRespMudar(ac->acaoDesfeita ? RESP_LISTA_DESFEITA : RESP_LISTA); return 1; }
    respCartaDe(&ac->titulos[0]);
    senseRespMudar(ac->acaoDesfeita ? RESP_DESFEITO : RESP_FEITO);
    return 1;
  }
  if (respR.nBlocos == 1 && ti && ti->nTitulos > 0) {
    respTit = 0;
    if (!respCartaDe(&ti->titulos[0])) return 0;
    senseRespMudar(RESP_PRONTO);
    return 1;
  }
  // Texto COM obra e a ficha de um titulo no palco (O2-01), nao busca vazia.
  if (respR.nBlocos == 1 && !strcmp(respR.intencao, "buscar") &&
      ((respR.blocos[0].tipo == SENSE_B_TEXTO && !respR.blocos[0].nTitulos) || ti)) {
    senseRespMudar(RESP_VAZIO);
    return 1;
  }
  return 0;
}
static void respParaOverlay(void) {
  respEst = RESP_NADA;
  snprintf(senseFrase, sizeof senseFrase, "%s", respFrase);   /* na volta o pedido esta no campo (D8-08) */
  sensePedido = SP_SENSE_RESPOSTA; sensePedidoArg = 0;
  aberto = 0;
}
// `txt` e o que a pessoa le; `ped` e o que o motor recebe (a chave em pt de uma
// sugestao, ou a propria frase).
static void senseRespPedir(const char *txt, const char *ped) {
  char a[SENSE_FRASE_MAX], b[SENSE_FRASE_MAX];
  snprintf(a, sizeof a, "%s", txt); snprintf(b, sizeof b, "%s", ped);
  if (!b[0]) return;
  if (!perfil_infantil_ativo()) sensememo_pedido(perfis_ativo(), a, (long long)time(NULL));
  senseacao_pedir(b);
  snprintf(respFrase, sizeof respFrase, "%s", a);
  snprintf(respPedido, sizeof respPedido, "%s", b);
  if (pcPediu()) { senseFrase[0] = 0; senseRec = senseCampoCol = 0; return; }
  senseFrase[0] = 0; senseRec = senseCampoCol = 0;
  senseRespMudar(RESP_PENSANDO);
  foco = 2;
  pilRecolher();
}
// A resposta que nasceu na escuta da ilha (O1-01) volta para a Dock. 0 = fica no
// overlay.
int spainel_sense_assumir(const char *frase) {
  SenseEstado e = senseacao_overlay_estado(&respR);
  if (e == SENSE_EST_LIVRE) return 0;
  // Falado em Saude da TV: sai do filtro, como a frase digitada. Nele a Dock
  // so acompanha a saude, e a resposta nao teria onde aparecer.
  if (senseChip == SPSENSE_CH_SAUDE) senseSelecionarChip(SPSENSE_CH_AGORA);
  snprintf(respFrase, sizeof respFrase, "%s", frase ? frase : "");
  snprintf(respPedido, sizeof respPedido, "%s", respFrase);
  if (respFrase[0] && !perfil_infantil_ativo()) sensememo_pedido(perfis_ativo(), respFrase, (long long)time(NULL));
  senseFrase[0] = 0; senseRec = senseCampoCol = 0;
  foco = 2;
  if (!senseRespLer()) { respEst = RESP_NADA; return 0; }
  if (pcModo()) foco = senseNLinhas() - 1;
  if (respEst == RESP_PENSANDO) pilRecolher();
  return 1;
}
// I1-08: a volta da escolha guiada ("3 perguntas") com o resultado dela no cartao.
void spainel_sense_voltou_perguntas(const SenseResposta *r) {
  const SenseBloco *ti;
  if (!r) return;
  respR = *r;
  ti = respBloco(SENSE_B_TITULOS);
  if (!ti || ti->nTitulos < 1 || !respCartaDe(&ti->titulos[0])) return;
  respTit = 0;
  respFrase[0] = respPedido[0] = 0;
  senseRespMudar(RESP_RETORNO);
  foco = senseRowChips(); senseChipCol = 0;
}
static void senseRespTick(void) {
  if (respEst == RESP_PENSANDO && !senseRespLer()) respParaOverlay();
}
static void senseRespOk(void) {
  RespBotao b[RESP_BOTOES];
  int n = respBotoes(b);
  if (respEst == RESP_ERRO && respSalvosN) {
    if (respCol < respSalvosN) { snprintf(pedido, sizeof pedido, "%s", respSalvos[respCol].imdb); temPedido = 1; aberto = 0; return; }
    respCol -= respSalvosN;
  }
  if (respCol < 0 || respCol >= n) return;
  switch (b[respCol].acao) {
    case RESP_AC_CANCELAR: senseRespLimpar(1); foco = 0; return;
    case RESP_AC_TENTAR: senseRespPedir(respFrase, respPedido); return;
    case RESP_AC_SAUDE: senseRespLimpar(1); senseSelecionarChip(SPSENSE_CH_SAUDE); return;
    case RESP_AC_DESFAZER:
      if (senseacao_desfazer()) { int l = respEst == RESP_LISTA; senseacao_overlay_estado(&respR); senseRespMudar(l ? RESP_LISTA_DESFEITA : RESP_DESFEITO); }
      return;
    case RESP_AC_LISTA: { int id = respListaCat(NULL); if (id) listaNovaAbrir(id); return; }
    case RESP_AC_REFAZER:
      senseacao_overlay_refazer(&respR);
      if (respListaCriar()) senseRespMudar(RESP_LISTA);
      return;
    case RESP_AC_SAIR: senseRespLimpar(0); foco = 0; return;
    case RESP_AC_SALVOS: senseRespLimpar(0); trocarAba(SP_ABA_SALVOS); foco = 0; return;
    case RESP_AC_VOLTAR:
      if (senseacao_voltar_resposta() && senseRespLer() && respEst) return;
      senseRespLimpar(0); foco = 0;
      return;
    case RESP_AC_SUG: { char k[80]; snprintf(k, sizeof k, "%s", respR.sugestoes[b[respCol].arg]); senseRespPedir(i18n(k), k); return; }
    case RESP_AC_ASSISTIR:
      if (!respCarta.imdb[0]) return;
      snprintf(pedido, sizeof pedido, "%s", respCarta.imdb);
      temPedido = 1; aberto = 0;
      return;
    case RESP_AC_SALVAR:
      if (respCarta.catIdx >= 0) { pedidoSalvar = respCarta.catIdx; temPedidoSalvar = 1; }
      return;
    case RESP_AC_PORQUE: respWhy = !respWhy; respT = SDL_GetTicks(); return;
    case RESP_AC_OUTRA: {
      const SenseBloco *ti = respEst == RESP_PRONTO || respEst == RESP_RETORNO ? respBloco(SENSE_B_TITULOS) : NULL;
      if (ti && ti->nTitulos > 1) {
        respTit = (respTit + 1) % ti->nTitulos;
        respCartaDe(&ti->titulos[respTit]);
        respWhy = 0; respT = SDL_GetTicks();
        return;
      }
      trocaCorpo();
      senseRespLimpar(0);
      sensePickSeed += 2654435769u;
      reconstruirSense();
      senseCompor(1);
      foco = senseRowCont() >= 0 ? senseRowCont() : 0;
      return; }
    case RESP_AC_MAIS:
      if (respEst == RESP_PRONTO) { respParaOverlay(); return; }
      senseRespLimpar(0);
      sensePedido = SP_SENSE_VER_MAIS;
      sensePedidoArg = senseChip == SPSENSE_CH_CURTO ? FA_CURTO : senseChip == SPSENSE_CH_NAO_VI ? FA_NAO_VI : FA_SURPRESA;
      aberto = 0;
      return;
    default: return;
  }
}

static int senseTemRecentes(void) {
  if (senseFrase[0] || perfil_infantil_ativo()) return 0;
  senseRecN = sensememo_pedidos(perfis_ativo(), senseRecP, SENSEMEMO_PEDIDOS);
  return senseRecN > 0;
}
int spainel_pediu_salvar(int *idx) {
  int v = temPedidoSalvar;
  temPedidoSalvar = 0;
  if (v && idx) *idx = pedidoSalvar;
  return v;
}
// Outra sugestao: o filme troca, a Seda da um impulso e o foco fica em Outra sugestao, que
// pode ter mudado de lugar (no cartao unico ela mora nas acoes dele).
static void senseOutra(void) {
  trocaCorpo();
  sensePickSeed += 2654435769u;
  reconstruirSense();
  senseCompor(1);
  if (senseFmt == SFMT_DESTAQUE) { foco = senseRowCont(); senseContCol = 3; }
  else if (senseRowAcoes() >= 0) { foco = senseRowAcoes(); senseFootCol = 0; }
  else if (foco >= senseNLinhas()) foco = senseNLinhas() - 1;
}
// "NAO E PARA MIM" (D8-21): 0 = Ja vi, 1 = Hoje nao, 2 = Nao me interessa. Uma tecla anota,
// troca o filme e deixa o Desfazer por 10 s, com a sugestao de antes guardada.
static SenseCarta senseAntesC[3];
static int senseAntesN, senseAntesFmt;
static void senseRecusar(int motivo) {
  SenseCarta c = senseCartas[0];
  char g[64];
  memcpy(senseAntesC, senseCartas, sizeof senseAntesC);
  senseAntesN = senseCartasN; senseAntesFmt = senseFmt;
  sensememo_recusar(perfis_ativo(), c.imdb, c.genero, SENSEMEMO_JA_VI + motivo, (long long)time(NULL));
  snprintf(g, sizeof g, "%s", c.genero);
  if (g[0] >= 'A' && g[0] <= 'Z' && g[1] >= 'a') g[0] = (char)(g[0] + 32);
  if (motivo == 1 && g[0]) snprintf(senseNotaTxt, sizeof senseNotaTxt, i18n("Hoje, nada de %s"), g);
  else if (motivo == 1) snprintf(senseNotaTxt, sizeof senseNotaTxt, "%s", i18n("Hoje não"));
  else snprintf(senseNotaTxt, sizeof senseNotaTxt, i18n(motivo == 0 ? "Você já viu %s" : "Sem %s daqui em diante"), c.titulo);
  snprintf(senseNotaImdb, sizeof senseNotaImdb, "%s", c.imdb);
  senseRecusa = 0; senseWhyT = 0;
  senseNotaMs = SENSE_NOTA_MS;
  senseOutra();
  if (!strcmp(senseCartas[0].imdb, c.imdb)) senseCompor(0);   // sem outra opcao: o recusado sai mesmo assim
  if (senseRowCont() >= 0) { foco = senseRowCont(); senseContCol = 0; }
  else { foco = 0; senseNotaMs = 0.0f; }
}
static void senseDesfazerRecusa(void) {
  sensememo_desfazer(perfis_ativo(), senseNotaImdb);
  trocaCorpo();
  memcpy(senseCartas, senseAntesC, sizeof senseCartas);
  senseCartasN = senseAntesN; senseFmt = senseAntesFmt;
  senseNotaMs = 0.0f; senseTrocaT = SDL_GetTicks(); sedaVel += 1.2f;
  foco = senseRowCont(); senseContCol = 0;
}
// O prazo acabou: a linha some e o foco nao fica num lugar que saiu.
static void senseNotaFim(void) {
  int linha = senseRowNota();
  senseNotaMs = 0.0f;
  if (aba == SP_ABA_SENSE && linha >= 0 && foco >= linha) { if (foco > linha) foco--; else { foco = senseRowCont(); senseContCol = 0; } }
}
// Abre e fecha o "Por que este?". Com prova (farolfio.h) ele vira a pagina do fio, no corpo
// inteiro da Dock; sem ela, a explicacao curta dentro do proprio cartao.
static void senseMotivos(int abre) {
  const CatItem *ci = abre && senseCartas[0].catIdx >= 0 ? cat_item(senseCartas[0].catIdx) : NULL;
  int era = senseFioModo();
  if (abre) { memset(&senseFio, 0, sizeof senseFio); if (!ci || strcmp(ci->imdb, senseCartas[0].imdb) || !farolfio_de(perfis_ativo() > 0 ? perfis_ativo() : 1, ci, &senseFio)) senseFio.nEv = 0; }
  if (abre ? senseFio.nEv > 0 : era) { trocaCorpo(); sedaVel += 1.2f; }
  senseWhy = abre; senseWhyT = SDL_GetTicks();
  if (senseFioModo()) { senseContCol = 0; scrollY = velY = 0.0f; }
}
static void okSense(void) {
  int nl = senseNLinhas();
  if (foco < 0 || foco >= nl) return;
  if (foco == 0 && senseCampoCol && !senseFrase[0] && senseTemRecentes()) {   /* D8-20 */
    trocaCorpo();
    senseRespLimpar(0);
    if (senseChip == SPSENSE_CH_SAUDE) senseSelecionarChip(SPSENSE_CH_AGORA);
    senseRec = 1; senseCampoCol = 0; foco = 1;
    return;
  }
  if (senseRecModo() && foco >= 1 && foco <= senseRecN) { char f[160]; snprintf(f, sizeof f, "%s", senseRecP[foco - 1].frase); senseRespPedir(f, f); return; }
  if (foco == senseRowNota()) { senseDesfazerRecusa(); return; }
  if (foco == 0) {
    if (senseFrase[0]) {   /* O1-02: a Dock pensa aqui mesmo */
      if (senseChip == SPSENSE_CH_SAUDE) { char f[256]; snprintf(f, sizeof f, "%s", senseFrase); senseSelecionarChip(SPSENSE_CH_AGORA); senseRespPedir(f, f); }
      else senseRespPedir(senseFrase, senseFrase);
      return;
    }
    senseRespLimpar(0);
    sensePedido = SP_SENSE_PEDIR;
    sensePedidoArg = senseChip;
    aberto = 0;
    return;
  }
  if (foco == senseRowChips()) {
    /* "3 perguntas" abre a escolha guiada (O7); os outros filtram */
    if (senseChipCol == 0) { senseRespLimpar(0); sensePedido = SP_SENSE_PERGUNTAS; sensePedidoArg = 0; aberto = 0; return; }
    senseSelecionarChip(senseChipCol - 1);
    return;
  }
  if (senseChip == SPSENSE_CH_SAUDE) {
    if (senseSaudeRowsN <= 0) reconstruirSenseSaude();
    if (foco < 0 || foco >= senseSaudeRowsN) return;
    { int rt = senseSaudeRows[foco].tipo, si = senseSaudeRows[foco].servIdx;
      if (rt == SPSR_SERVICO) {   /* Retomar: revalida e atualiza; nunca toca */
        if (si >= 0 && si < senseSaudeN && senseSaude[si].origem == SENSE_SAUDE_ADDON &&
            senseSaude[si].quarentena && senseSaude[si].chave[0] && sensesaude_retomar_addon(senseSaude[si].chave)) {
          reconstruirSenseSaude();
          if (!senseSaudeFocavel(foco)) { foco = senseSaudeAcoesRow; senseSaudeCol = 0; }
        }
        return;
      }
      if (rt == SPSR_MUDOU) {   /* D8-06: desfaz e volta a Diagnosticar */
        senseDesfazerSaude();
        reconstruirSenseSaude();
        foco = senseSaudeAcoesRow; senseSaudeCol = 0;
        return;
      }
      if (rt == SPSR_RESUMO) {
        sensePedido = senseSaudeCol == 1 ? SP_SENSE_AVALIAR_TV : SP_SENSE_DIAGNOSTICAR;
        sensePedidoArg = 0;
        aberto = 0;
        return;
      } }
    return;
  }
  if (pcModo()) { pcOk(); return; }
  if (respEst && foco == senseRowCont()) { senseRespOk(); return; }
  if (foco == senseRowAviso()) {
    if (SENSE_AVISO_TIPO() == SENSE_AV_LOCAL) {   /* D8-02: Rever permissao */
      sensePedido = SP_SENSE_GOSTO; sensePedidoArg = 2; aberto = 0;
      return;
    }
    senseSelecionarChip(SPSENSE_CH_SAUDE);   /* D8-04: Ver saude da TV */
    return;
  }
  {
    int cal = sensePrecisaCalibrar();
    if (cal && foco == senseRowCal() && senseCalCol == 1) {   /* D8-03: Depois */
      senseCalAdiadoPerfil = perfis_ativo();
      senseCalCol = 0;
      foco = senseRowChips();
      senseChipCol = senseChip + 1;   /* o filtro ativo */
      return;
    }
    if (cal && foco == senseRowCal()) {
      sensePedido = SP_SENSE_ESCOLHA5;
      sensePedidoArg = 0;
      aberto = 0;
      return;
    }
    if (foco == senseRowCont()) {
      // Destaque: Assistir abre o titulo (o fluxo de reproducao mora na
      // ficha); Por que este? alterna a linha do motivo. Dupla e climas: OK
      // abre a ficha do cartao.
      int k = senseFmt == SFMT_DESTAQUE ? 0 : senseContCol;
      if (senseRecusa) { senseRecusar(senseContCol); return; }
      if (senseFmt == SFMT_DESTAQUE && senseContCol == 1) { senseMotivos(!senseWhy); return; }
      if (senseFmt == SFMT_DESTAQUE && senseContCol == 2) {   /* Salvar, sem sair da Dock */
        if (senseCartas[0].catIdx >= 0) { pedidoSalvar = senseCartas[0].catIdx; temPedidoSalvar = 1; }
        return;
      }
      if (senseFmt == SFMT_DESTAQUE && senseContCol == 3) { senseRecusa = 1; senseContCol = 1; senseWhyT = SDL_GetTicks(); return; }   /* D8-21 */
      if (k >= 0 && k < senseCartasN && senseCartas[k].imdb[0]) {
        snprintf(pedido, sizeof pedido, "%s", senseCartas[k].imdb);
        temPedido = 1;
        if (senseFmt == SFMT_RETOMAR) { pedidoRetT = senseCartas[k].temp; pedidoRetE = senseCartas[k].ep; }
        aberto = 0;
      }
      return;
    }
    if (foco == senseRowAcoes()) {
      int t[3], n = senseAcoes(t), c = senseFootCol < n ? senseFootCol : n - 1;
      if (t[c] == SACAO_OUTRA) { senseOutra(); return; }
      if (t[c] == SACAO_CMP) {
        senseCmpN = 0;
        for (int i = 0; i < senseCartasN && senseCmpN < 3; i++) senseCmpIdx[senseCmpN++] = senseCartas[i].catIdx;
        sensePedido = SP_SENSE_COMPARAR;
        sensePedidoArg = senseChip;
        aberto = 0;
        return;
      }
      sensePedido = SP_SENSE_VER_MAIS;
      sensePedidoArg = senseChip == SPSENSE_CH_CURTO ? FA_CURTO
                     : senseChip == SPSENSE_CH_NAO_VI ? FA_NAO_VI : FA_SURPRESA;
      aberto = 0;
      return;
    }
    if (foco == senseRowPe()) {
      senseRespLimpar(0);
      if (senseSofaCol == 2) { sensePedido = SP_SENSE_GOSTO; sensePedidoArg = 0; aberto = 0; return; }
      sensePedido = (senseSofaCol == 0) ? SP_SENSE_SOFA : SP_SENSE_FAMILIA;
      sensePedidoArg = (senseSofaCol == 1) ? 1 : 0;
      aberto = 0;
      return;
    }
  }
  sensePedido = SP_SENSE_GOSTO;
  sensePedidoArg = 0;
  aberto = 0;
}
int spainel_visivel(void) {
  return aberto || entrada > 0.002f || (movAtivo && spVeuFator() > 0.002f);
}

static int painelAmigos(void) {
  return amigosTv && aba == SP_ABA_SOCIAL && !editando && spainel_visivel();
}
int spainel_mostra_relogio(void) { return painelAmigos(); }

// Resume the existing list after its title closes; retain tab, row and scroll.
void spainel_voltar_titulo(void) {
  aberto = 1;
  okDesde = 0;
  okBloqAteSoltar = teclaOkHeldNow();
  if (movAtivo) {
    int red = ajustes_animacoes_reduzidas();
    movReduzido = red;
    movInicioMs = movClock;
    movTravaMs = red ? SP_MOV_REDUZIDO_MS : SP_MOV_ENTRA_MS;
    alvo06(&movPainel, movClock, 1.0f, red ? SP_MOV_REDUZIDO_MS : SP_MOV_ENTRA_MS,
           red ? LINEAR06 : ENTRA06);
    if (red) movVeu = (Faixa06){ 1.0f, 1.0f, movClock, 0u, LINEAR06 };
    else alvo06(&movVeu, movClock, 1.0f, SP_MOV_VEU_MS, LINEAR06);
  }
}

const char *spainel_pediu_abrir(void) {
  if (!temPedido) return NULL;
  temPedido = 0;
  return pedido;
}
// D8-13: o OK numa retomada pede o episodio exato; o app revalida o ID e o
// episodio no catalogo antes de tocar.
int spainel_pediu_retomar(int *t, int *e) {
  if (pedidoRetT <= 0 || pedidoRetE <= 0) return 0;
  if (t) *t = pedidoRetT;
  if (e) *e = pedidoRetE;
  pedidoRetT = pedidoRetE = 0;
  return 1;
}

static int ehSerie(const char *tipo, int nTemporadas) {
  return (tipo && !strcmp(tipo, "series")) || nTemporadas > 0;
}

// O QUE A LISTA MONTADA VIU: as revisoes do catalogo e da lista local no
// instante da reconstrucao. Reconstruir quando uma delas sobe, e so entao.
//
// ERA `cat_n() != marcaCatN || catTrocou()` — contagem e o id do item 0. O
// retrato tinha dois defeitos opostos: nao via mudanca de MARCA (um titulo
// salvo pela conta com o painel aberto nao aparecia) e, quando disparava, a
// reconstrucao andava pelo catalogo inteiro. Com as revisoes a pergunta por
// quadro e comparar dois inteiros, e a reconstrucao so acontece quando ha o
// que mostrar de diferente (tests/salvospainel.sh conta quantas vezes).
static unsigned marcaRevCat, marcaRevSalvos, marcaRevOrg, marcaRevRet, marcaRevAdi;
static int reconstrucoes, fundosPintados, marcaFonte = -1;
int spainel_n_reconstrucoes(void) { return reconstrucoes; }
int spainel_n_fundos(void) { return fundosPintados; }
static int listaVelha(void) {
  sorg_carregar();   // troca de perfil sobe a revisao da organizacao
  return marcaFonte != ajustes_fonte_biblioteca() || marcaCatN < 0 || sorg_revisao() != marcaRevOrg || cat_revisao_itens() != marcaRevCat ||
         salvos_revisao() != marcaRevSalvos || cat_n() != marcaCatN ||
         cw_retido_rev() != marcaRevRet || prog_adiado_rev() != marcaRevAdi;
}

// Monta a lista visivel. A uniao (lista local + catalogo) vem de salvos_uniao,
// e a reordenacao e daqui:
//   1. a lista LOCAL, na ordem de insercao (ela existe mesmo sem catalogo);
//   2. cada TITULO que o catalogo tem marcado como naLista e ainda nao entrou;
//   3. os itens COM progresso sobem para o topo, virando a secao "Continuar".
// A reordenacao e uma insercao estavel: dentro de cada secao a ordem das duas
// passadas e preservada, senao a lista dancaria a cada reconstrucao.
//
// A DEDUPLICACAO NAO E MAIS DAQUI. Ela era um strcmp dos ids ja postos
// (`jaTem`), e o catalogo guarda a serie com progresso como "tt123:1:2" ao lado
// do "tt123" da lista local e da conta: Widows Bay aparecia duas vezes, as duas
// no mesmo episodio, porque a linha local puxava o progresso daquela copia e a
// copia entrava de novo por conta propria. salvos_uniao compara por titulo, e e
// a mesma regra que tests/salvos.sh cobra.
static int tipoGrupo(const char *tipo, const char *id, int serie);
static int anoDe(const char *meta);
static void organizar(void);
// O QUE ACABOU DE SER VISTO ENTRA EM "CONTINUAR" (dono, 03/10: "as coisas que
// acabei de ver nao tao aparecendo no social, na parte saved; tem que aparecer
// ele com a barra e o tempo"). A uniao (salvos_uniao) so leva o que esta
// SALVO — a lista local e o que a conta marcou naLista —, entao um filme
// comecado sem "+" nunca virava linha, e um salvo da conta cujo progresso so
// existe na copia da fileira Continuar assistindo (sem a marca) ficava sem
// barra. Aqui a fileira "continue_watching" do catalogo, que e onde o progresso
// local, o da conta e o do Trakt ja chegam juntos (descoberta.c), completa a
// lista: titulo novo vira linha com a barra e o tempo; titulo ja listado sem
// progresso ganha o da fileira. So itens com progresso: o "proximo episodio"
// sem nada visto e assunto da home, nao de "Continuar".
static void preencherDoCat(SPLinha *l, const CatItem *c) {
  l->progresso = c->progresso;
  l->temporada = c->temporada;
  l->episodio  = c->episodio;
  l->restanteMin = c->restanteMin;
  if (c->nota > 0) l->nota = c->nota;
  if (c->poster[0]) snprintf(l->poster, sizeof l->poster, "%s", c->poster);
  if (c->meta[0])   snprintf(l->meta, sizeof l->meta, "%s", c->meta);
  if (ehSerie(c->tipo, c->nTemporadas)) l->serie = 1;
  if (c->backdrop[0]) snprintf(l->fundo, sizeof l->fundo, "%s", c->backdrop);
}
static void vistosAgora(void) {
  int r, nf = cat_n_fileiras(), base = nLinhas;
  for (r = 0; r < nf; r++) {
    const CatFileira *f = cat_fileira(r);
    int k;
    if (!f || strcmp(f->chave, "continue_watching")) continue;
    for (k = f->ini; k < f->ini + f->n; k++) {
      const CatItem *c = cat_item(k);
      int j, achou = -1;
      SPLinha *l;
      if (!c || !c->imdb[0] || c->progresso <= 0) continue;
      // UM LUGAR SO (cwretido.h): o que o cartao da ilha / a faixa "Retomar
      // agora" segura so vira linha daqui quando sair de la.
      if (cw_retido_exclui(c->imdb)) continue;
      if (prog_adiado_vence_em(c->imdb, c->tipo, c->retomadoMs, c->progresso)) continue;
      for (j = 0; j < nLinhas && achou < 0; j++)
        if (salvos_mesmo_titulo(linhas[j].id, c->imdb)) achou = j;
      if (achou >= 0) {
        // Ja listado: so completa a barra de quem nao tinha (os acrescentados
        // aqui ja vieram com a copia mais recente da fileira).
        if (achou < base && linhas[achou].progresso <= 0) preencherDoCat(&linhas[achou], c);
        continue;
      }
      if (nLinhas >= SP_MAX || !garantirLinhas(nLinhas + 1)) return;
      l = &linhas[nLinhas++];
      memset(l, 0, sizeof *l);
      snprintf(l->id, sizeof l->id, "%s", c->imdb);
      snprintf(l->titulo, sizeof l->titulo, "%s", c->titulo);
      preencherDoCat(l, c);
      l->tipoG = tipoGrupo(c->tipo, l->id, l->serie);
      l->ano = anoDe(l->meta);
      l->cat = sorg_categoria_de(l->id);
    }
    break;
  }
}

static void reconstruir(void) {
  static SalvosEntrada *uniao;
  static int capUniao;
  int i, n, escrita = 0;
  // As revisoes sao lidas ANTES de ler a lista: se a descoberta mudar o
  // catalogo no meio desta reconstrucao, a revisao guardada fica velha e o
  // quadro seguinte reconstroi de novo, em vez de guardar a nova e perder a
  // mudanca.
  unsigned revCat = cat_revisao_itens(), revSalvos = salvos_revisao();
  int catN = cat_n();
  reconstrucoes++;
  nLinhas = 0;
  n = salvos_n() + cat_n();
  if (n > SP_MAX) n = SP_MAX;
  if (n > capUniao) {
    SalvosEntrada *novo = (SalvosEntrada *)realloc(uniao, sizeof *uniao * (size_t)n);
    if (novo) { uniao = novo; capUniao = n; }
  }
  n = salvos_uniao(uniao, capUniao);
  for (i = 0; i < n && nLinhas < SP_MAX; i++) {
    const SalvoItem *s = uniao[i].local >= 0 ? salvos_item(uniao[i].local) : NULL;
    const CatItem *c = uniao[i].cat >= 0 ? cat_item(uniao[i].cat) : NULL;
    SPLinha *l;
    if (!s && !c) continue;
    if (!garantirLinhas(nLinhas + 1)) break;
    l = &linhas[nLinhas++];
    memset(l, 0, sizeof *l);
    if (s) {
      snprintf(l->id, sizeof l->id, "%s", s->id);
      snprintf(l->titulo, sizeof l->titulo, "%s", s->titulo);
      snprintf(l->poster, sizeof l->poster, "%s", s->poster);
      snprintf(l->meta, sizeof l->meta, "%s", s->meta);
      l->nota   = s->nota;
      l->quandoS = s->quandoS;
      l->serie  = ehSerie(s->tipo, 0);
    } else {
      snprintf(l->id, sizeof l->id, "%s", c->imdb);
      snprintf(l->titulo, sizeof l->titulo, "%s", c->titulo);
      snprintf(l->poster, sizeof l->poster, "%s", c->poster);
      snprintf(l->meta, sizeof l->meta, "%s", c->meta);
      l->nota   = c->nota;
    }
    // O PROGRESSO SO EXISTE NO CATALOGO. A lista local guarda o que e dela
    // (titulo, poster, quando entrou); posicao de retomada e de progresso.c e
    // muda sem passar por aqui. Guardar uma copia envelheceria em minutos.
    if (c) preencherDoCat(l, c);
    l->tipoG = tipoGrupo(s ? s->tipo : c->tipo, l->id, l->serie);
    l->ano = anoDe(l->meta);
    l->cat = sorg_categoria_de(l->id);
  }
  vistosAgora();
  for (i = 0; i < nLinhas; i++) linhas[i].orig = i;
  // A ORDEM DE SEMPRE era: a uniao na ordem acima e, por cima, quem tem
  // progresso subindo para "Continuar". Agora a ordem e o agrupamento sao da
  // pessoa (salvosorg.h) — e o padrao dos dois reproduz exatamente aquilo.
  for (i = 0; i < nLinhas; i++) if (linhas[i].progresso > 0) escrita++;
  nCont = escrita;
  organizar();
  marcaRevOrg = sorg_revisao();
  marcaCatN = catN;
  marcaRevCat = revCat;
  marcaRevSalvos = revSalvos;
  marcaFonte = ajustes_fonte_biblioteca();
  marcaRevRet = cw_retido_rev();
  marcaRevAdi = prog_adiado_rev();
  // O FOCO DAS ABAS (-1) NAO E UM FOCO FORA DA FAIXA. Sem esta guarda, uma
  // reconstrucao com a lista vazia jogaria o foco de volta para a linha 0, que
  // nao existe, e a linha de abas perderia o anel debaixo do dedo.
  if (menuId[0] && foco >= 0) {
    // Com o menu do painel no ar (ou acabando de sair), o foco vai por
    // IDENTIDADE: fica no titulo enquanto ele existir, e cai no seguinte quando
    // ele sair. A animacao de foco nao e zerada — a linha que chega ao lugar
    // acende pela mola, sem piscar.
    int achou = -1, prox = -1;
    for (i = 0; i < nLinhas; i++) {
      if (achou < 0 && salvos_mesmo_titulo(linhas[i].id, menuId)) achou = i;
      if (prox < 0 && menuProximo[0] && salvos_mesmo_titulo(linhas[i].id, menuProximo)) prox = i;
    }
    if (achou >= 0) foco = achou;
    else if (prox >= 0) foco = prox;
  }
  if (seguirId[0] && foco >= 0) {
    for (i = 0; i < nLinhas; i++)
      if (salvos_mesmo_titulo(linhas[i].id, seguirId)) { foco = i; break; }
    seguirId[0] = 0;
  }
  // So a aba Salvos: nas outras `foco` conta as linhas DELAS, e o catalogo
  // chegando por tras puxaria o dedo para outra linha.
  if (aba == SP_ABA_SALVOS && foco >= 0 && foco >= nVisiveis())
    foco = nVisiveis() > 0 ? nVisiveis() - 1 : filtroVazio() ? SP_FOCO_BARRA : 0;
}

// --- ORGANIZAR: grupos, ordem e o lugar de cada celula ------------------------
//
// Tudo isto roda NA RECONSTRUCAO, e so nela: a lista muda quando o catalogo, a
// lista local ou a organizacao mudam (as tres revisoes de listaVelha), e entre
// uma mudanca e outra o quadro so le `ly`/`lh` prontos. Com 300 salvos a conta
// inteira e uma ordenacao de 300 indices — nada que apareca num quadro.

// Secoes da lista montada: o rotulo e onde ele mora. `vazia` = categoria sem
// titulo nenhum, que ainda assim aparece (com uma dica no lugar das celulas):
// quem acabou de criar "Kids" tem de ver "Kids" na tela.
#define SP_SECOES_MAX (SORG_CAT_MAX + 8)
typedef struct { float y; char rot[SORG_NOME_MAX + 8]; int vazia, n, cat; } SPSecao;
static SPSecao secoes[SP_SECOES_MAX];
static int nSecoes;
static float alturaConteudo;

// As medidas dos tres estilos. A coluna util e SP_INTERNO (696).
//   LISTA     a de sempre: cartaz 92x138 e texto ao lado, passo SP_PASSO.
//   GRADE     4 cartazes por fila, 159x238, titulo embaixo. 4 e nao 5: a 3 m,
//             um cartaz de 130 px ja nao deixa ler o titulo de baixo.
//   PAISAGEM  2 cartoes 16:9 por fila, 338x190, titulo e linha de apoio.
// D2-02 (E5vOSP): grade de 3 colunas de 212 a 30 uma da outra, cartaz
// 212x318 (raio 14) e titulo 21/600 em +326; fileira a cada 375. D2-03
// (A28yM4): paisagem de 2 colunas de 336 a 24, arte 336x189 (raio 14), titulo
// 21/600 em +194 e apoio 20/500 em +224; fileira a cada 264. As duas usam a
// coluna de 696 da prancha (x+32).
#define SPG_COLS        3
#define SPG_VAO        30.0f
#define SPG_W         212.0f
#define SPG_H         351.0f
#define SPG_PASSO     375.0f
/* D2-04 (L040BX): a grade agrupada por categoria usa cartazes de 124x186, cinco
   por fileira, sem titulo; 37 do rotulo aos cartazes e 24 ate o rotulo seguinte. */
#define SPQ_COLS        5
#define SPQ_VAO        16.0f
#define SPQ_W         124.0f
#define SPQ_H         186.0f
#define SPQ_PASSO     202.0f
#define SPQ_SEC_H1     37.0f
#define SPQ_SEC_H      45.0f
#define SPP_COLS        2
#define SPP_VAO        24.0f
#define SPP_W         336.0f
#define SPP_IMG_H     189.0f
#define SPP_H         248.0f
#define SPP_PASSO     264.0f
#define SPC_DX        (32.0f - SP_PAD)   /* grade/paisagem: coluna de x+32 */
// Altura da frase de uma categoria vazia, abaixo do rotulo.
#define SP_VAZIA_H     48.0f

// O que o tipo do catalogo diz, reduzido aos quatro grupos que a pessoa ve.
// Canal: os addons de TV declaram "tv" ou "channel", e o id de canal do app e
// "cs:channel:..." (ver idbase.h). Colecao: o tipo pode chegar cortado em 8
// bytes ("collect"), entao basta o prefixo.
static int tipoGrupo(const char *tipo, const char *id, int serie) {
  if (tipo && (!strcmp(tipo, "tv") || !strcmp(tipo, "channel"))) return SPT_CANAL;
  if (id && !strncmp(id, "cs:", 3)) return SPT_CANAL;
  if (tipo && !strncmp(tipo, "coll", 4)) return SPT_COLECAO;
  if (serie) return SPT_SERIE;
  return SPT_FILME;
}

// O ano da meta ("2002", "2022 · 3 temporadas"): o primeiro numero de quatro
// digitos entre 1900 e 2099. 0 quando a meta nao traz ano.
static int anoDe(const char *meta) {
  const char *p;
  if (!meta) return 0;
  for (p = meta; *p; p++) {
    if (p[0] >= '0' && p[0] <= '9' && p[1] >= '0' && p[1] <= '9' &&
        p[2] >= '0' && p[2] <= '9' && p[3] >= '0' && p[3] <= '9' &&
        !(p[4] >= '0' && p[4] <= '9') && (p == meta || !(p[-1] >= '0' && p[-1] <= '9'))) {
      int a = (p[0] - '0') * 1000 + (p[1] - '0') * 100 + (p[2] - '0') * 10 + (p[3] - '0');
      if (a >= 1900 && a <= 2099) return a;
    }
  }
  return 0;
}

// Em que secao a linha cai, no agrupamento atual. Numero menor = mais acima.
static int grupoDe(const SPLinha *l, int g) {
  if (g == SORG_GRUPO_PROGRESSO) return l->progresso > 0 ? 0 : 1;
  if (g == SORG_GRUPO_TIPO) return l->tipoG;
  if (g == SORG_GRUPO_CATEGORIA) {
    int k = l->cat ? sorg_categoria_indice(l->cat) : -1;
    return k >= 0 ? k : SORG_CAT_MAX;   // "Sem categoria" fecha a lista
  }
  return 0;
}

// Quanto falta, para "Menos tempo restante": o minuto quando ha, senao o
// percentual que falta (escala alta, para cair depois de quem tem minuto).
static int restanteDe(const SPLinha *l) {
  if (l->progresso <= 0) return 1 << 30;
  if (l->restanteMin > 0) return l->restanteMin;
  return 100000 + (100 - l->progresso);
}

static int ordemAtual, grupoAtual;
static int compara(const void *pa, const void *pb) {
  const SPLinha *a = &linhas[*(const int *)pa], *b = &linhas[*(const int *)pb];
  int ga = grupoDe(a, grupoAtual), gb = grupoDe(b, grupoAtual), d = 0;
  if (ga != gb) return ga - gb;
  switch (ordemAtual) {
    case SORG_ORDEM_RECENTES:
      // Do Trakt ou da conta nao sabemos quando entrou (quandoS 0): depois.
      d = (b->quandoS > a->quandoS) - (b->quandoS < a->quandoS);
      break;
    case SORG_ORDEM_NOME: d = strcasecmp(a->titulo, b->titulo); break;
    case SORG_ORDEM_ANO:  d = b->ano - a->ano; break;
    case SORG_ORDEM_NOTA: d = b->nota - a->nota; break;
    case SORG_ORDEM_RESTANTE: {
      int ra = restanteDe(a), rb = restanteDe(b);
      d = (ra > rb) - (ra < rb);
      break; }
    default: break;
  }
  // O DESEMPATE E A ORDEM DE SEMPRE: qsort nao e estavel, e sem isto dois
  // titulos sem ano trocariam de lugar a cada reconstrucao.
  return d ? d : a->orig - b->orig;
}

// Rotulo da secao `g` no agrupamento atual. Passa por i18n no desenho
// (txt_linha), exceto o nome de categoria, que e da pessoa.
static void rotuloGrupo(int g, char *dst, size_t tam) {
  static const char *tipos[SPT_N] = { "Filmes", "Séries", "Coleções", "Canais" };
  if (grupoAtual == SORG_GRUPO_PROGRESSO)
    snprintf(dst, tam, "%s", g == 0 ? "Continuar" : (nCont > 0 ? "Salvos" : "Sua lista"));
  else if (grupoAtual == SORG_GRUPO_TIPO)
    snprintf(dst, tam, "%s", g >= 0 && g < SPT_N ? tipos[g] : "Sua lista");
  else if (grupoAtual == SORG_GRUPO_CATEGORIA) {
    const char *n = g < SORG_CAT_MAX ? sorg_categoria_nome_id(sorg_categoria_id(g)) : NULL;
    snprintf(dst, tam, "%s", n ? n : (sorg_n_categorias() > 0 ? "Sem categoria" : "Sua lista"));
  } else snprintf(dst, tam, "%s", "Sua lista");
}

static int novaSecao(float y, int g, int vazia) {
  SPSecao *sc;
  if (nSecoes >= SP_SECOES_MAX) return 0;
  sc = &secoes[nSecoes++];
  sc->y = y;
  sc->vazia = vazia;
  sc->n = 0;
  rotuloGrupo(g, sc->rot, sizeof sc->rot);
  sc->cat = grupoAtual == SORG_GRUPO_CATEGORIA && g >= 0 && g < SORG_CAT_MAX ? sorg_categoria_id(g) : 0;
  return 1;
}

static int expIdx(void);
#define SP_FAIXA_H 150.0f
static float expExtra(void);
static float expExtraBloco(void);
// Poe cada linha no lugar: secoes, filas, colunas.
/* atualizacao 15/12 §3: a troca de estilo dissolve o layout antigo no novo
   em 240 ms. montarLayout guarda a geometria de antes da troca. */
typedef struct { float lx, ly, lw, lh; } SPGeo;
static SPGeo *geoVelha;
static int geoVelhaN, geoVelhaCap, geoVelhaEstilo = -1, layoutEstilo = -1;
static Uint32 geoVelhaT0;
static int gradeMini(void) {
  return sorg_estilo() == SORG_ESTILO_GRADE && grupoAtual == SORG_GRUPO_CATEGORIA;
}
static void montarLayout(void) {
  int estilo = sorg_estilo(), cols = 1, i, col = 0, fila = -1, gAnt = -999;
  if (layoutEstilo >= 0 && layoutEstilo != estilo && nLinhas > 0 && !ajustes_animacoes_reduzidas()) {
    if (nLinhas > geoVelhaCap) {
      SPGeo *g = realloc(geoVelha, sizeof *g * (size_t)nLinhas);
      if (g) { geoVelha = g; geoVelhaCap = nLinhas; }
    }
    if (nLinhas <= geoVelhaCap) {
      for (i = 0; i < nLinhas; i++)
        geoVelha[i] = (SPGeo){ linhas[i].lx, linhas[i].ly, linhas[i].lw, linhas[i].lh };
      geoVelhaN = nLinhas; geoVelhaEstilo = layoutEstilo; geoVelhaT0 = SDL_GetTicks();
      if (!geoVelhaT0) geoVelhaT0 = 1;
    }
  }
  layoutEstilo = estilo;
  int catVazias = grupoAtual == SORG_GRUPO_CATEGORIA;
  int proximaCat = 0;   // categorias vazias entram na ordem, entre as cheias
  int agrupada = grupoAtual != SORG_GRUPO_NENHUM, mini = gradeMini(), soTv = simklCartao();
  float w = SP_INTERNO, h = SP_LINHA_SALVO, passo = agrupada ? SP_PASSO_GRUPO : SP_PASSO, vao = 0.0f, y = 0.0f;
  float sec1 = mini ? SPQ_SEC_H1 : SV_SEC_H1, secN = mini ? SPQ_SEC_H : SV_SEC_H;
  if (mini) { cols = SPQ_COLS; w = SPQ_W; h = SPQ_H; passo = SPQ_PASSO; vao = SPQ_VAO; }
  else if (estilo == SORG_ESTILO_GRADE) { cols = SPG_COLS; w = SPG_W; h = SPG_H; passo = SPG_PASSO; vao = SPG_VAO; }
  else if (estilo == SORG_ESTILO_PAISAGEM) { cols = SPP_COLS; w = SPP_W; h = SPP_H; passo = SPP_PASSO; vao = SPP_VAO; }
  // O cartaz em foco sobe ate 12 px: o rotulo do grupo guarda esse ar para nao ser tocado.
  if (cols > 1 && (agrupada || soTv)) { sec1 += 8.0f; secN += 8.0f; }
  nSecoes = 0;
  for (i = 0; i < nLinhas; i++) {
    SPLinha *l = &linhas[i];
    int g = grupoDe(l, grupoAtual);
    if (g != gAnt) {
      if (col > 0) { y += passo; col = 0; }
      // As categorias criadas e ainda vazias que vem antes desta secao.
      if (catVazias)
        for (; proximaCat < sorg_n_categorias() && proximaCat < g; proximaCat++) {
          novaSecao(y, proximaCat, 1);
          y += (y <= 0.0f ? sec1 : secN) + SP_VAZIA_H;
        }
      if (catVazias && g < SORG_CAT_MAX) proximaCat = g + 1;
      // Sem agrupamento nao ha rotulo (D1-01): a primeira linha abre a lista.
      // Com o convite do Simkl no fim, ela diz de onde sao: "Salvos nesta TV" (D4-06).
      if (agrupada || soTv) {
        novaSecao(y, g, 0);
        if (!agrupada) snprintf(secoes[nSecoes - 1].rot, sizeof secoes[0].rot, "%s", "Salvos nesta TV");
        y += y <= 0.0f ? sec1 : secN;
      }
      gAnt = g;
    }
    if (nSecoes > 0) secoes[nSecoes - 1].n++;
    if (col == 0) fila++;
    l->lx = (float)col * (w + vao) + (cols > 1 ? SPC_DX : 0.0f);
    l->ly = y;
    l->lw = w;
    l->lh = h;
    l->fila = fila;
    if (++col >= cols) { col = 0; y += passo; }
  }
  if (col > 0) y += passo;
  if (catVazias)
    for (; proximaCat < sorg_n_categorias(); proximaCat++) {
      novaSecao(y, proximaCat, 1);
      y += (y <= 0.0f ? sec1 : secN) + SP_VAZIA_H;
    }
  // O ultimo passo traz o ar da linha seguinte, que nao existe.
  if (nLinhas > 0 && !(catVazias && nSecoes > 0 && secoes[nSecoes - 1].vazia)) y -= passo - h;
  alturaConteudo = y > 0.0f ? y : 0.0f;
}

static void organizar(void) {
  static int *idx;
  static int capIdx;
  SPLinha *tmp;
  int i;
  ordemAtual = sorg_ordem();
  grupoAtual = sorg_grupo();
  // "Por categoria" sem nenhuma categoria criada e o mesmo que nenhum grupo:
  // uma secao "Sem categoria" sozinha nao diz nada.
  if (grupoAtual == SORG_GRUPO_CATEGORIA && sorg_n_categorias() < 1) grupoAtual = SORG_GRUPO_NENHUM;
  memset(catTotal, 0, sizeof catTotal);
  nSalvosTodos = nLinhas;
  for (i = 0; i < nLinhas; i++) {
    int c = linhas[i].cat ? sorg_categoria_indice(linhas[i].cat) : -1;
    if (c >= 0 && c < SORG_CAT_MAX) catTotal[c]++;
  }
  // Filtro por categoria (D3): so as linhas da categoria escolhida ficam.
  if (catFiltro >= 0 && (catFiltro == 0 || sorg_categoria_indice(catFiltro) >= 0)) {
    int k = 0;
    for (i = 0; i < nLinhas; i++) if (sorg_categoria_de(linhas[i].id) == catFiltro) linhas[k++] = linhas[i];
    nLinhas = k;
  } else catFiltro = -1;
  if (acharOn && acharTxt[0]) {   // D2-07: sem acento e sem caixa, em qualquer ponto do titulo
    char q[96], t[320];
    int k = 0;
    busca_normalizar(acharTxt, q, sizeof q);
    for (i = 0; i < nLinhas; i++) { busca_normalizar(linhas[i].titulo, t, sizeof t); if (strstr(t, q)) linhas[k++] = linhas[i]; }
    nLinhas = k;
  }
  if (nLinhas > 1 && (ordemAtual != SORG_ORDEM_SALVOU || grupoAtual != SORG_GRUPO_NENHUM)) {
    if (nLinhas > capIdx) {
      int *n = (int *)realloc(idx, sizeof *idx * (size_t)nLinhas);
      if (n) { idx = n; capIdx = nLinhas; }
    }
    tmp = nLinhas <= capIdx ? (SPLinha *)malloc(sizeof *tmp * (size_t)nLinhas) : NULL;
    if (tmp) {
      for (i = 0; i < nLinhas; i++) idx[i] = i;
      qsort(idx, (size_t)nLinhas, sizeof *idx, compara);
      for (i = 0; i < nLinhas; i++) tmp[i] = linhas[idx[i]];
      memcpy(linhas, tmp, sizeof *tmp * (size_t)nLinhas);
      free(tmp);
    }
  }
  montarLayout();
}

// Na pergunta que veio de Juntos a navegação se limita às respostas.
static int temAbas(void) { return !consentGrupo.ativo; }
// "RECURSOS SOCIAIS" (opcao dos Ajustes que desliga o lado social do app): com
// ela desligada as abas Atividade e Amigos NAO EXISTEM — somem da faixa e nem
// aparecem em Editar, para ninguem ligar o que nao funciona. Um unico ponto de
// decisao: a opcao "Recursos sociais" do perfil (ajustes_social).
static int recursosSociais(void) { return ajustes_social(); }
// A Social so existe com o servico; sem ele as abas sao Salvos e Avisos.
static int temSocial(void) { return recursosSociais() && recomenda_ativo(); }
// A Atividade existe quando ha de onde ela vir: o servico, ou o Trakt ja ter
// trazido gente (socialvis.h).
static int temAtividade(void) {
  return recursosSociais() &&
         (temSocial() || socialvis_n_eventos() > 0 || socialvis_n_amigos() > 0);
}
// A aba PODE existir neste pacote/estado (nao e o que a pessoa escolheu ver).
static int abaExiste(int a) {
  if (a == SP_ABA_SOCIAL) return temSocial();
  if (a == SP_ABA_ATIVIDADE) return temAtividade();
  if (a == SP_ABA_SENSE) return 1;
  return a >= SP_ABA_SALVOS && a < SP_ABA_N;
}

// AS ABAS DE CADA PERFIL (07/10, "Editar"): quais aparecem e em que ordem,
// guardado por perfil em salvos-abas-p<N>.txt, uma linha "aba<TAB>id<TAB>0|1"
// por aba, na ordem da faixa. Id de aba que o arquivo nao conhece (uma versao
// futura acrescentou uma) entra no fim, ligada; id repetido ou invalido e
// ignorado. O arquivo e por TV de proposito: perfil e quem decide, nao a conta.
static int abaOrdem[SP_ABA_N] = { SP_ABA_SENSE, SP_ABA_SALVOS, SP_ABA_ATIVIDADE, SP_ABA_SOCIAL, SP_ABA_AVISOS, SP_ABA_AGENDA };
static unsigned char abaLiga[SP_ABA_N] = { 1, 1, 1, 1, 1, 1 };
static int abaPerfil = -1;
static const char *abasArquivo(void) {
  static char nome[40];
  int p = perfis_ativo();
  snprintf(nome, sizeof nome, "salvos-abas-p%d.txt", p > 0 ? p : 1);
  return nome;
}
/* D1-01 (rodada 21): a abertura e na ULTIMA aba usada, nao na primeira da
   faixa. Gravada na mesma folha das abas, por perfil; -1 = nunca usada. */
static int abaUltima = -1;
// Avisos so marca lido quem foi VISTO: a troca para fora da aba (e o fechar)
// exigem ao menos um quadro renderizado com ela ativa. Aberturas com destino
// (atalho de amigos do titulo, ir_aba) passam pela aba lembrada sem nenhum
// quadro — sem este portao, a passagem marcava tudo como lido sem mostrar,
// e a ilha derrubava o cartao de estreia ainda nao lida.
static int avisosVisto;
static int abaPos(int a);
static void abasGravar(void);
#define SP_ABAS_V2 "# nuvio salvos-abas v2\n"
static void abasPadrao(void) {
  static const int PADRAO[SP_ABA_N] = {
    SP_ABA_SENSE, SP_ABA_SALVOS, SP_ABA_ATIVIDADE, SP_ABA_SOCIAL, SP_ABA_AVISOS, SP_ABA_AGENDA
  };
  int i;
  for (i = 0; i < SP_ABA_N; i++) {
    abaOrdem[i] = PADRAO[i];
    abaLiga[PADRAO[i]] = 1;
  }
}
// O Sense e a primeira aba da faixa e nasce ligado (pranchas de 22/12).
static void abaSenseNaFrente(void) {
  int i;
  for (i = abaPos(SP_ABA_SENSE); i > 0; i--) abaOrdem[i] = abaOrdem[i - 1];
  abaOrdem[0] = SP_ABA_SENSE;
  abaLiga[SP_ABA_SENSE] = 1;
}
static void abasCarregar(void) {
  int p = perfis_ativo(), n = 0, i, antigo;
  int visto[SP_ABA_N] = { 0 };
  char *b, *linha, *prox;
  if (p == abaPerfil) return;
  abaPerfil = p;
  abasPadrao();
  abaUltima = -1;   /* D1-01: a ultima aba e do perfil, nunca atravessa troca */
  b = dados_ler(abasArquivo());
  if (!b) return;
  antigo = strncmp(b, SP_ABAS_V2, sizeof SP_ABAS_V2 - 1) != 0;
  for (linha = b; linha && *linha; linha = prox) {
    char *fim = strchr(linha, '\n');
    int id, on;
    prox = fim ? fim + 1 : NULL;
    if (fim) *fim = 0;
    if (sscanf(linha, "ultima\t%d", &id) == 1) {
      if (id >= 0 && id < SP_ABA_N) abaUltima = id;
      continue;
    }
    if (sscanf(linha, "aba\t%d\t%d", &id, &on) != 2) continue;
    if (id < 0 || id >= SP_ABA_N || visto[id]) continue;
    visto[id] = 1;
    abaOrdem[n++] = id;
    abaLiga[id] = on != 0;
  }
  for (i = 0; i < SP_ABA_N; i++)
    if (!visto[i]) {
      abaOrdem[n++] = i;
      abaLiga[i] = 1;
    }
  free(b);
  // MIGRACAO UNICA (DS-01): as versoes anteriores gravaram o Sense no fim e
  // desligado pelo padrao delas, e nao da para separar isso de uma escolha. A
  // folha v1 traz o Sense para a frente uma vez e vira v2; dai em diante vale o
  // que a pessoa decidir em Editar.
  if (antigo) { abaSenseNaFrente(); abasGravar(); }
}
static void abasGravar(void) {
  char b[256];
  size_t k = (size_t)snprintf(b, sizeof b, "%s", SP_ABAS_V2);
  int i;
  for (i = 0; i < SP_ABA_N; i++)
    k += (size_t)snprintf(b + k, sizeof b - k, "aba\t%d\t%d\n", abaOrdem[i], abaLiga[abaOrdem[i]] ? 1 : 0);
  if (abaUltima >= 0)
    k += (size_t)snprintf(b + k, sizeof b - k, "ultima\t%d\n", abaUltima);
  dados_gravar(abasArquivo(), b);
}
// Ligada: existe e a pessoa quer ver.
static int abaLigada(int a) { return a >= 0 && a < SP_ABA_N && abaExiste(a) && abaLiga[a]; }
static int algumaLigada(void) {
  int i;
  for (i = 0; i < SP_ABA_N; i++) if (abaLigada(i)) return 1;
  return 0;
}
// Na faixa: ligada, a aba aberta (uma notificacao pode abrir uma que a pessoa
// escondeu, e a faixa nao pode perder a aba em que ela esta) ou, se nada esta
// ligado (a social caiu e era tudo o que havia), Salvos.
static int abaNaFaixa(int a) {
  return abaLigada(a) || (a == aba && abaExiste(a)) || (!algumaLigada() && a == SP_ABA_SALVOS);
}
static int abaPos(int a) {
  int i;
  for (i = 0; i < SP_ABA_N; i++) if (abaOrdem[i] == a) return i;
  return 0;
}
static int proximaAba(int de, int dir) {
  int i = abaPos(de) + dir;
  for (; i >= 0 && i < SP_ABA_N; i += dir)
    if (abaNaFaixa(abaOrdem[i])) return abaOrdem[i];
  return de;
}
static int primeiraAba(void) {
  int i;
  for (i = 0; i < SP_ABA_N; i++) if (abaLigada(abaOrdem[i])) return abaOrdem[i];
  return SP_ABA_SALVOS;
}

// A lista desta TV esta vazia e a do Simkl ainda vem: "sua lista esta vazia"
// seria mentira ate a primeira leitura do Plan to Watch.
static int salvosCarregando(void) {
  return aba == SP_ABA_SALVOS && nSalvosTodos == 0 && simklauth_token()[0] &&
         !simkl_plantowatch_pronto() && simkl_biblioteca_carregando();
}

// O FILTRO DEU EM NADA ("Infantil · 0", ou o ultimo titulo saiu da categoria):
// a lista nao esta vazia, so nao ha o que mostrar aqui. A barra continua, senao
// a pessoa ficaria com "Sua lista está vazia" e sem o chip que tira o filtro.
static int filtroVazio(void) {
  return aba == SP_ABA_SALVOS && (catFiltro >= 0 || (acharOn && acharTxt[0])) && nLinhas == 0 && nSalvosTodos > 0;
}

// Quantas linhas a aba corrente desenha. Uma funcao so para as duas, senao a
// rolagem e o desenho divergem na primeira mudanca.
static int nVisiveis(void) {
  if (aba == SP_ABA_SENSE) return senseNLinhas();
  // A ABA SOCIAL TEM SEMPRE UMA LINHA A MAIS: "Adicionar um amigo".
  //
  // Vazia, ela era uma frase dizendo que nao havia nada e mais nada — o D-pad
  // nao tinha para onde descer, e esse e exatamente o estado em que o dono
  // ficou preso (1 pessoa registrada, 0 contatos no servidor). Cheia, a tela
  // de amigos so seria alcancavel pelo menu de um cartaz — ou seja, para
  // adicionar alguem era preciso escolher um filme primeiro.
  if (aba == SP_ABA_SOCIAL) return nSocial;
  if (aba == SP_ABA_AVISOS) return avisos_lista_linhas();   // + "Dispensar todos"
  if (aba == SP_ABA_ATIVIDADE) return nAtv > 0 ? nAtv : 1;   // vazia: "Encontrar amigos" (D5-04)
  if (aba == SP_ABA_AGENDA) return nAg > 0 ? nAg + 1 : agenda_atualizando() ? 0 : rede_saude_offline() ? 1 : 2;   // + "Abrir a agenda completa"; vazio: Ir para Salvos + Abrir; carregando: nada (D7-04)
  if (salvosCarregando() || filtroVazio()) return 0;                      // D7-04
  if (aba == SP_ABA_SALVOS && nLinhas == 0) return 1 + simklCartao();     // D4-05: "Abrir o Explorar" (+ Simkl, D4-07)
  if (aba == SP_ABA_SALVOS) return nLinhas + simklCartao();                // D4-06
  return nLinhas;
}

// A BARRA DE OPCOES (Ordenar, Agrupar, Estilo, categorias) mora entre as abas
// e a lista, e empurra a lista SP_OPC_EXTRA para baixo so quando existe.
#define SP_OPC_Y     (SP_CAB_Y + SP_CAB_H + (aba == SP_ABA_SOCIAL ? 16.0f : 24.0f))   /* vgCDw: chips em y182; OK9s4: 174 */
#define SP_INTERNO_D2 696.0f
#define SP_OPC_H     (aba == SP_ABA_SOCIAL ? 40.0f : acharOn && aba == SP_ABA_SALVOS ? 60.0f : 44.0f)   /* vgCDw: 44; OK9s4: 40 */
#define SP_OPC_EXTRA (SP_OPC_Y + SP_OPC_H + (aba == SP_ABA_SOCIAL ? 16.0f : 24.0f) - 14.0f - SP_LISTA_Y)   /* 1a linha em y250; OK9s4: y230 */
static int temBarra(void);
static int barraSemRede(void);
static float barraAltura(void);
// S-30/31, Vay9V e yNwyP. Toda a área usada no desenho também entra no
// cálculo de foco, de rolagem e dos limites do ponteiro.
#define SP_AM_PAD       NV_SP_FLOW00_INSET
#define SP_AM_TOPO      (SP_AM_PAD + NV_SP_TV_SAFE + NV_SP_BLOCKS)
#define SP_AM_LEGENDA   19.f
#define SP_AM_TITULO    34.f
#define SP_AM_TEXTO     29.f
#define SP_AM_PASSO     (SPS_H_ACAO + NV_SP_ICON_LABEL)
#define SP_AM_SECAO     (2 * NV_SP_BLOCKS + SP_AM_LEGENDA - NV_SP_ICON_LABEL)
#define SP_AM_VISIVEIS  7
static float listaTopo(void) {
  if (painelAmigos()) return SP_Y + SP_AM_TOPO + (temBarra() ? SP_OPC_EXTRA : 0);
  if (!temBarra()) return SP_LISTA_Y;
  if (barraSemRede()) return SP_LISTA_Y + 90.0f;   /* D7-06: aviso de 80 + 10 */
  return telefoneui_ativo() ? SP_OPC_Y + barraAltura() + 12 : SP_LISTA_Y + SP_OPC_EXTRA;
}
// Dock D1 (B7): sem rodape de atalhos legado; altura dinamica ate y=1032.
static int temRodape(void) {
  // D1 (cBWLB/SEik7): "Dicas só sob demanda; não aparecem sozinhas" — a Dock
  // da prancha nao tem rodape de dicas em nenhuma aba.
  return 0;
}
// D1-12: com um aviso so o painel fecha a 9 px de "Dispensar todos" (378).
static int avisoUnico(void) { return aba == SP_ABA_AVISOS && !editando && !avisosConf && avisos_lista_n() == 1; }
static float listaBase(void) {
  if (painelAmigos()) return SP_Y + spAltura() - SP_AM_PAD;
  if (avisoUnico()) return SP_LISTA_BASE + 14.0f;
  return temRodape() ? (SP_Y + spAltura() - 64.0f) : SP_LISTA_BASE;
}

// 1 enquanto a pergunta de primeira entrada esta na tela.
static int consentindo(void);
static int perguntandoAlcance(void);
static int consentindo(void) {
  int i = !consentGrupo.ativo && juntos_banner() ? 2 : 0;
  return aba == SP_ABA_SOCIAL && nSocial > i && social[i].tipo == SPS_CONSENT_NAO;
}
// 1 enquanto a pergunta do nivel (alcance) esta na tela.
static int perguntandoAlcance(void) {
  int i = !consentGrupo.ativo && juntos_banner() ? 2 : 0;
  return aba == SP_ABA_SOCIAL && nSocial > i && social[i].tipo == SPS_ALC_0;
}

static int bannerVisto;
static int juntosDispVisto = -1;
static int spsConta(int t) { return t == SPS_IDENT || t == SPS_SIMKL || t == SPS_LETTERBOXD; }
// AS INDICACOES VIRAM ESTANTE (D6-03/07) quando a aba abre com um pedido ou uma
// sessao esperando resposta: quatro cartazes por fila. Fora disso sao a lista
// de D1-11. Por pessoa, sempre lista: o nome de cada uma abre o grupo dela.
#define SPS_ESTANTE  4
static int recEstante(void) {
  return nRecs > 0 && (nPeds > 0 || bannerVisto) && !telefoneui_ativo() &&
         sorg_social() != SORG_SOCIAL_PESSOA;
}
// Quantas indicacoes cabem antes de "Ver as N indicações".
static int recVisiveis(void) {
  int cap = recEstante() ? SPS_ESTANTE : 3;
  if (recAberto || sorg_social() == SORG_SOCIAL_PESSOA || nRecs <= cap) return nRecs;
  return cap;
}
// O PRIMEIRO ALVO DA FILA DE `i`. Os botoes da sessao, as respostas das duas
// perguntas e os cartazes da estante dividem a mesma fila: a altura e do
// primeiro e os outros custam zero.
static int socialIni(int i) {
  int t, k = 0;
  if (i <= 0 || i >= nSocial) return i;
  t = social[i].tipo;
  if (t == SPS_JUNTOS_X) return i - 1;
  if (telefoneui_ativo() || painelAmigos()) return i;
  if (t == SPS_CONSENT_SIM) return i - 1;
  if (t == SPS_ALC_1 || t == SPS_ALC_2) return i - (t - SPS_ALC_0);
  if (t == SPS_REC && recEstante()) {
    while (i - k > 0 && social[i - k - 1].tipo == SPS_REC) k++;
    return i - k % SPS_ESTANTE;
  }
  return i;
}
static float socialAlt(int i) {
  if (i < 0 || i >= nSocial || socialIni(i) != i) return 0.0f;
  if (painelAmigos()) {
    switch (social[i].tipo) {
      case SPS_GRUPO_ESCOLHER: case SPS_ENCONTRAR: case SPS_NOME: case SPS_APARECER:
      case SPS_ALC_0: case SPS_ALC_1: case SPS_ALC_2: return SP_AM_PASSO;
      case SPS_ALC_OK: return NV_PESSOAS_CONTROLE_H;
    }
  }
  switch (social[i].tipo) {
    case SPS_JUNTOS:    return 252.0f;  /* E4GPI6: cartao de 228 + 24 */
    case SPS_REC:       return recEstante() ? 316.0f : 100.0f;   /* E4GPI6: 292 + 24; OK9s4: 84 + 16 */
    case SPS_REC_MAIS:  return 48.0f;   /* OK9s4: 24 + 24 */
    case SPS_SUG:
    case SPS_PEDIDO:    return 84.0f;   /* bFgq2, xlbGl: 76 + 8 */
    case SPS_AMIGO:     return 81.0f;   /* xlbGl: 73 + 8 */
    case SPS_ENCONTRAR: return 94.0f;   /* OK9s4: cartao de 78 + 16 */
    case SPS_NOME:      return 136.0f;  /* OK9s4: a metade de cima do cartao de 271 */
    case SPS_ALCANCE:   return 151.0f;  /* a de baixo (135) + 16 */
    case SPS_VISIVEL:   return 84.0f;   /* DLpQA */
    case SPS_APARECER:  return 81.0f;
    case SPS_IDENT:
    case SPS_SIMKL:
    case SPS_LETTERBOXD: return 84.0f;
    case SPS_CONSENT_NAO: case SPS_CONSENT_SIM:
    case SPS_ALC_0: case SPS_ALC_1: case SPS_ALC_2:
      return telefoneui_ativo() ? SPS_H_CONSENT : 56.0f;
    default:            return 68.0f;   /* pilula de 56 + 12 */
  }
}

// O ar antes da linha `i`: o que falta para 24 entre um grupo e o seguinte (cada
// linha ja traz o proprio vao no fim) mais o cabecalho, quando `i` abre secao.
static float socialTopo(void);
#ifdef NV_TOUCH_UI
static float socialPerguntaTelefone(float dx, float y0, float a, int alcance);
#endif
static float socialPergunta(float dx, float y0, float a, int alcance);
static float socialFolga(int i) {
  if (i <= 0) return temBarra() ? 0.0f : 8.0f;   /* D6: o primeiro cabecalho em y152 */
  switch (social[i - 1].tipo) {
    case SPS_JUNTOS_X: case SPS_REC_MAIS: case SPS_ENCONTRAR: case SPS_ALCANCE: return 0.0f;
    case SPS_REC:       return recEstante() ? 0.0f : 8.0f;
    case SPS_ADICIONAR: case SPS_JUNTOS_CODIGO: case SPS_GRUPO_ESCOLHER:
    case SPS_MAIS:      return 12.0f;
    default:            return 16.0f;
  }
}
// O cabecalho da secao que `i` abre; 0 = a linha continua a de cima.
static float socialCab(int i) {
  int t = social[i].tipo, ant = i > 0 ? social[i - 1].tipo : -1;
  if (t == SPS_REC) {
    int a = social[i].idx, b = i > 0 ? social[i - 1].idx : 0;
    if (ant != SPS_REC) return recEstante() ? 37.0f : 40.0f;
    if (recEstante()) return 0.0f;
    if (recVista[a] != recVista[b]) return 40.0f;
    if (recVista[a] || sorg_social() != SORG_SOCIAL_PESSOA) return 0.0f;
    return strcmp(recs[a].de, recs[b].de) ? 40.0f : 0.0f;
  }
  if (t == SPS_VISIVEL) return 75.0f;
  if (spsConta(t)) return spsConta(ant) ? 0.0f : 32.0f;
  if (t == SPS_PEDIDO || t == SPS_SUG || t == SPS_AMIGO) return ant == t ? 0.0f : 32.0f;
  return 0.0f;
}
static float socialAntes(int i) {
  int t, ant;
  float cab;
  if (i < 0 || i >= nSocial || socialIni(i) != i) return 0.0f;
  t = social[i].tipo;
  ant = i > 0 ? social[i - 1].tipo : -1;
  if (painelAmigos()) {
    if (t == SPS_ALC_OK) return SP_AM_PAD - NV_SP_ICON_LABEL;
    return 0.0f;
  }
  if (t == SPS_CONSENT_NAO || t == SPS_ALC_0) return bannerVisto ? socialPergunta(-1.0f, 0.0f, 0.0f, t == SPS_ALC_0) : 0.0f;
  if (t == SPS_CONSENT_SIM || t == SPS_ALC_1 || t == SPS_ALC_2) return 0.0f;
  cab = socialCab(i);
  if (cab > 0.0f) return cab + (ant == SPS_REC && t == SPS_REC ? 8.0f : socialFolga(i));
  // As pilulas e os cartoes que nao abrem secao so pedem o ar quando vem depois
  // de uma lista.
  if (i == 0) return temBarra() ? 0.0f : 8.0f;
  if ((t == SPS_ADICIONAR || t == SPS_NOME || t == SPS_ENCONTRAR || t == SPS_JUNTOS_CODIGO) &&
      ant != SPS_ADICIONAR && ant != SPS_JUNTOS_CODIGO) return socialFolga(i);
  return 0.0f;
}

// O texto de privacidade precisa caber inteiro também nos idiomas que
// ocupam mais de duas linhas. A medição acompanha a montagem da pergunta.
static float alturaAjudaAlcance;
static float amigosAjudaAlcance(float x, float y, float a) {
  return txt_bloco_corta_bruto(NV_PE_FONTE(BODY),
                  i18n("Seus amigos veem o que você salvou e assistiu. Dá para mudar quando quiser."),
                  GFX_TOK_BYTES(NV_C_GLASS_FG_66), x, y + NV_SP_FLOW00_HAIRLINE,
                  SP_LINHA_W, SP_AM_TEXTO, GFX_TOK_A(NV_C_GLASS_FG_66) * a, 0);
}

// Altura do bloco de texto que abre a lista e nao recebe foco.
static float socialTopo(void) {
  if (aba != SP_ABA_SOCIAL || bannerVisto) return 0.0f;
#ifdef NV_TOUCH_UI
  if (telefoneui_ativo() && (consentindo() || perguntandoAlcance()))
    return socialPerguntaTelefone(0, 0, 0, perguntandoAlcance());
#endif
  if (consentindo()) return socialPergunta(-1.0f, 0.0f, 0.0f, 0);
  if (painelAmigos() && perguntandoAlcance())
    return SP_AM_LEGENDA + SP_AM_TITULO + alturaAjudaAlcance + 3 * NV_SP_BLOCKS;
  if (perguntandoAlcance()) return socialPergunta(-1.0f, 0.0f, 0.0f, 1);
  // Com pedido esperando, o texto de "nenhuma recomendacao" sai: os pedidos
  // sao a primeira coisa da aba, e o codigo continua em "Adicionar um amigo".
  return 0.0f;   // a aba vazia nao tem texto proprio: o cartao e o botao dizem o que fazer
}

// Copia a lista de recomendacoes para dentro do painel. COPIA, e nao ponteiro:
// a lista de recomenda.c vive atras de um mutex que o fio de rede reescreve, e
// e exatamente o erro que derrubou este arquivo antes (ver a nota longa em
// SPLinha).
// A caixa de pedidos mudou desde a ultima montagem (o fio de rede releu, ou
// um aceite pela ilha tirou alguem): conta e handles, na ordem.
static int pedidosMudaram(void) {
  int i, n = recomenda_n_pedidos(), k = 0;
  RecPessoa p;
  for (i = 0; i < n; i++) {
    if (!recomenda_pedido(i, &p) || !p.pub[0] || pedJaFeito(p.pub)) continue;
    if (k >= nPeds || strcmp(peds[k].pub, p.pub)) return 1;
    k++;
  }
  return k != nPeds;
}

static void reconstruirSocial(void) {
  int i;
  nRecs = 0;
  nSugs = 0;
  nCtts = 0;
  nPeds = 0;
  nSocial = 0;
  consentEstado = -1;
  amigosTv = 0;
  consentEstado = consentGrupo.ativo ? consentGrupo.proposta : recomenda_aparecer();
  bannerVisto = !consentGrupo.ativo && juntos_banner();
  juntosDispVisto = juntos_disponivel();
  if (bannerVisto) {
    social[nSocial++].tipo = SPS_JUNTOS;
    social[nSocial++].tipo = SPS_JUNTOS_X;
  }

  // A PERGUNTA VEM ANTES DE TUDO, e ela e a lista inteira enquanto durar. Nao e
  // um cartaz por cima de uma lista que da para ler por baixo: o pedido foi
  // "quando entrar a primeira vez, perguntar", e uma pergunta que se pode
  // ignorar rolando a tela nao foi feita.
  //
  // O "NAO" VEM PRIMEIRO. E a resposta padrao, e a primeira linha e a que
  // recebe o foco quando o D-pad desce — quem apertar OK duas vezes sem ler
  // acaba em "nao", que e o unico lado em que errar nao custa nada a ninguem.
  if (consentEstado == REC_APARECER_NAO_PERGUNTADO) {
    social[nSocial].tipo = SPS_CONSENT_NAO; social[nSocial].idx = 0; nSocial++;
    social[nSocial].tipo = SPS_CONSENT_SIM; social[nSocial].idx = 0; nSocial++;
    return;
  }
#if SP_V2
  // A SEGUNDA PERGUNTA, a do NIVEL: quem ve o que eu assisto. Nada sai da TV
  // antes da resposta (recomenda.h, REC_ALCANCE_NAO_PERGUNTADO), entao ela vem
  // antes da lista como a primeira — e o "Ninguem" e a primeira linha, pelo
  // mesmo motivo do "Nao" de la.
  // A folha do Fluxo 07 fica para a pergunta que vem de Juntos (S-37). A aba da
  // Dock e a de D1-11 e D6.
  amigosTv = consentGrupo.ativo && !telefoneui_ativo() && !layout_desktop_ativo() && !bannerVisto && juntosDispVisto;
  int nivel = recomenda_alcance();
  if (nivel != alcEstado || !amigosTv) alcProposto = REC_ALCANCE_NAO_PERGUNTADO;
  alcEstado = nivel;
  if (alcEstado == REC_ALCANCE_NAO_PERGUNTADO || escolhendoAlcance) {
    social[nSocial].tipo = SPS_ALC_0; social[nSocial].idx = 0; nSocial++;
    social[nSocial].tipo = SPS_ALC_1; social[nSocial].idx = 0; nSocial++;
    social[nSocial].tipo = SPS_ALC_2; social[nSocial].idx = 0; nSocial++;
    if (amigosTv) {
      alturaAjudaAlcance = fmaxf(2 * SP_AM_TEXTO, amigosAjudaAlcance(0, 0, 0));
      social[nSocial++].tipo = SPS_ALC_OK;
    }
    return;
  }
#endif

  for (i = 0; i < REC_MAX && nRecs < REC_MAX; i++)
    if (recomenda_item(i, &recs[nRecs])) nRecs++;
    else break;
  // POR PESSOA (salvosorg.h): as recomendacoes de cada um juntas, as pessoas
  // em ordem de nome e, dentro de cada uma, a ordem de chegada de sempre.
  // Insercao estavel: sao no maximo REC_MAX (60) linhas.
  if (sorg_social() == SORG_SOCIAL_PESSOA) {
    int j;
    for (i = 1; i < nRecs; i++) {
      RecItem t = recs[i];
      for (j = i; j > 0; j--) {
        int d = strcasecmp(recs[j - 1].deNome, t.deNome);
        if (!d) d = strcmp(recs[j - 1].de, t.de);
        if (d <= 0) break;
        recs[j] = recs[j - 1];
      }
      recs[j] = t;
    }
  }
  // AS ASSISTIDAS VAO PARA O FIM, em grupo proprio, sem mudar a ordem dentro
  // de cada metade (particao estavel).
  rrRev = recresp_revisao();
  { RecItem tmp[REC_MAX];
    int k = 0, pass;
    for (pass = 0; pass < 2; pass++)
      for (i = 0; i < nRecs; i++) {
        int v = recresp_assistida(recs[i].id);
        if (v == pass) tmp[k++] = recs[i];
      }
    memcpy(recs, tmp, sizeof recs[0] * (size_t)nRecs);
    for (i = 0; i < nRecs; i++) {
      memset(&recResp[i], 0, sizeof recResp[i]);
      recResp[i].reacao = RECRESP_SEM_REACAO;
      recresp_ler(recs[i].id, &recResp[i]);
      recVista[i] = (unsigned char)(recResp[i].assistida ? 1 : 0);
    } }
  for (i = 0; i < REC_SUGESTOES_MAX && nSugs < REC_SUGESTOES_MAX; i++)
    if (recomenda_sugestao(i, &sugs[nSugs])) nSugs++;
    else break;

  // A ORDEM: o que espera resposta abre a aba (sessao, pedidos e, com eles, as
  // indicacoes em estante, D6-03/07); depois o cartao de quem eu sou, a porta
  // de adicionar pessoas e as indicacoes em lista (D1-11); as sugestoes e os
  // amigos (D6-04); e "Como os outros veem você" com as contas (D6-06).
  { int np = recomenda_n_pedidos();
    for (i = 0; i < np && nPeds < REC_PEDIDOS_MAX; i++)
      if (recomenda_pedido(i, &peds[nPeds]) && peds[nPeds].pub[0] && !pedJaFeito(peds[nPeds].pub)) nPeds++;
    for (i = 0; i < nPeds && nSocial < SP_SOCIAL_MAX; i++)
      social[nSocial++] = (SPSocial){ .tipo = SPS_PEDIDO, .idx = (short)i }; }
  for (int parte = 0; parte < 2; parte++) {
    if (parte == !recEstante()) {
      int nr = recVisiveis();
      for (i = 0; i < nr && nSocial < SP_SOCIAL_MAX; i++)
        social[nSocial++] = (SPSocial){ .tipo = SPS_REC, .idx = (short)i };
      if (nr < nRecs && nSocial < SP_SOCIAL_MAX) social[nSocial++] = (SPSocial){ .tipo = SPS_REC_MAIS };
    }
    if (parte == 0 && nSocial + 2 < SP_SOCIAL_MAX) {
#if SP_V2
      social[nSocial++] = (SPSocial){ .tipo = SPS_NOME };
      social[nSocial++] = (SPSocial){ .tipo = SPS_ALCANCE };
#endif
      social[nSocial++] = (SPSocial){ .tipo = SPS_ENCONTRAR };
    }
  }
  // OS AMIGOS JA ADICIONADOS, com foto, antes de "Adicionar um amigo": a aba
  // dizia o codigo e oferecia adicionar, mas nunca mostrava QUEM ja estava
  // na lista.
  nCtts = recomenda_contatos(ctts, REC_CONTATOS_MAX);
  svRevSocial = socialvis_revisao();
  for (i = 0; i < nCtts; i++) {
    cttSv[i] = (short)socialvis_amigo_indice(ctts[i].id);
    cttCadeia[i] = (unsigned char)socialvis_ultima_enviada(ctts[i].id, NULL);
  }
  { int nv = amigoslista_sug_visiveis(nSugs, sugAberto);
    for (i = 0; i < nv && nSocial < SP_SOCIAL_MAX; i++)
      social[nSocial++] = (SPSocial){ .tipo = SPS_SUG, .idx = (short)i };
    if (nv < nSugs && nSocial < SP_SOCIAL_MAX) social[nSocial++] = (SPSocial){ .tipo = SPS_MAIS }; }
  // QUEM ESTA ASSISTINDO SOBE na lista de amigos.
  { unsigned char vivo[REC_CONTATOS_MAX];
    int ordem[REC_CONTATOS_MAX], k;
    for (i = 0; i < nCtts; i++) {
      const SvAmigo *am = (cttSv[i] >= 0) ? socialvis_amigo(cttSv[i]) : NULL;
      vivo[i] = (unsigned char)(am && am->agora && am->nTit > 0);
    }
    amigoslista_ordem(vivo, nCtts, ordem);
    for (k = 0; k < nCtts && nSocial < SP_SOCIAL_MAX; k++)
      social[nSocial++] = (SPSocial){ .tipo = SPS_AMIGO, .idx = (short)ordem[k] }; }
  if (nSocial + 4 < SP_SOCIAL_MAX) {
    social[nSocial++] = (SPSocial){ .tipo = SPS_ADICIONAR };
    if (juntosDispVisto) {
      social[nSocial++] = (SPSocial){ .tipo = SPS_JUNTOS_CODIGO };
      social[nSocial++] = (SPSocial){ .tipo = SPS_GRUPO_ESCOLHER };
    }
  }
  // "COMO OS OUTROS VEEM VOCÊ" (D6-06): quem ve a atividade, a busca de perfil e
  // as contas vinculadas, nesta ordem, fecham a aba.
  if (nSocial + 1 < SP_SOCIAL_MAX) {
#if SP_V2
    social[nSocial++] = (SPSocial){ .tipo = SPS_VISIVEL };
#endif
    social[nSocial++] = (SPSocial){ .tipo = SPS_APARECER };
  }
#if SP_V2
  // O TRAKT NESTE PERFIL (F08). Sem servidor novo, ou sem as duas contas no
  // aparelho e nada ligado, a linha nao existe: nao ha o que oferecer.
  identVisto = identChave();
  { int sit = recomenda_identidade_situacao(), op = recomenda_identidade_op();
    if ((sit == REC_IDENT_PODE_UNIR || sit == REC_IDENT_UNIDA ||
         op == REC_IDENT_OP_CONFLITO || (op == REC_IDENT_OP_FALHA && sit != REC_IDENT_INDISPONIVEL)) &&
        nSocial < SP_SOCIAL_MAX) {
      social[nSocial].tipo = SPS_IDENT; social[nSocial].idx = 0; nSocial++;
    } }
  if (identServicoVisivel(REC_IDENT_SIMKL) && nSocial < SP_SOCIAL_MAX) {
    social[nSocial].tipo = SPS_SIMKL; social[nSocial].idx = 0; nSocial++;
  }
  if (identServicoVisivel(REC_IDENT_LETTERBOXD) && nSocial < SP_SOCIAL_MAX) {
    social[nSocial].tipo = SPS_LETTERBOXD; social[nSocial].idx = 0; nSocial++;
  }
#endif
}

void spainel_voltar_amigo(const char *id) {
  if (!temSocial()) return;
  // O menu de uma atividade ou recomendação também abre o perfil. Nesse
  // caso, Voltar retoma a própria atividade, sem trocar de aba.
  if (!pedidoPerfilDeContato) { spainel_voltar_titulo(); return; }
  pedidoPerfilDeContato = 0;
  spainel_ir_aba(SP_ABA_SOCIAL);
  int primeiro = -1;
  for (int i = 0; i < nSocial; ++i) {
    if (social[i].tipo != SPS_AMIGO) continue;
    if (primeiro < 0) primeiro = i;
    if (id && !strcmp(id, ctts[social[i].idx].id)) {
      foco = i;
      scrollY = pedidoPerfilRolagem;
      velY = 0;
      return;
    }
  }
  if (primeiro >= 0) foco = primeiro;
}

static int contaGrupoDisponivel(void) {
  return SP_V2 && temSocial() && juntos_disponivel() && perfis_item_ativo() &&
         !perfil_infantil_ativo() && recomenda_meu_id()[0];
}

static int consentimentoGrupoAtual(void) {
  return nv_perfil_sessao_atual(consentGrupo.sessao) && contaGrupoDisponivel() &&
         !strcmp(consentGrupo.conta, recomenda_meu_id()) &&
         consentGrupo.aparecer == recomenda_aparecer() && consentGrupo.alcance == recomenda_alcance();
}

int spainel_consentir_grupo(void) {
  if (consentGrupo.ativo) return 0;
  if (!contaGrupoDisponivel() || consentGrupo.resposta) return -1;
  int aparecer = recomenda_aparecer(), alcance = recomenda_alcance();
  if (aparecer < REC_APARECER_NAO_PERGUNTADO || aparecer > REC_APARECER_SIM ||
      alcance < REC_ALCANCE_NAO_PERGUNTADO || alcance > REC_ALCANCE_AMIGOS2) return -1;
  int decidido = aparecer != REC_APARECER_NAO_PERGUNTADO && alcance != REC_ALCANCE_NAO_PERGUNTADO;
  if (!decidido && aberto) return -1;
  // Com as permissões salvas, Grupo abre direto em Iniciar. O OK que trouxe
  // a pessoa de Juntos ou Salvos só poderá votar depois da própria soltura.
  okAcaoSocial = okEntradaSocial;
  if (decidido) return 1;
  consentGrupo.ativo = 1;
  consentGrupo.sessao = nv_perfil_sessao_ler();
  snprintf(consentGrupo.conta, sizeof consentGrupo.conta, "%s", recomenda_meu_id());
  consentGrupo.proposta = consentGrupo.aparecer = aparecer;
  consentGrupo.alcance = alcance;
  spainel_abrir();
  return 0;
}

int spainel_resposta_grupo(void) {
  int resposta = consentGrupo.resposta;
  consentGrupo.resposta = 0;
  return resposta;
}

void spainel_cancelar_consentimento_grupo(void) {
  if (!consentGrupo.ativo && !consentGrupo.resposta) return;
  if (consentGrupo.ativo) spainel_fechar();
  consentGrupo.resposta = 0;
  entrada = entradaP = entradaV = 0;
  movAtivo = 0;
}

static void confirmarConsentimentoGrupo(void) {
  // Uma resposta recebida de outra TV também invalida o rascunho anterior.
  if (!consentimentoGrupoAtual() || consentGrupo.proposta == REC_APARECER_NAO_PERGUNTADO ||
      (consentGrupo.alcance == REC_ALCANCE_NAO_PERGUNTADO && alcProposto == REC_ALCANCE_NAO_PERGUNTADO)) {
    spainel_fechar();
    return;
  }
  if (consentGrupo.aparecer == REC_APARECER_NAO_PERGUNTADO)
    recomenda_responder_aparecer(consentGrupo.proposta == REC_APARECER_SIM);
  if (consentGrupo.alcance == REC_ALCANCE_NAO_PERGUNTADO)
    recomenda_responder_alcance(alcProposto);
  int confirmado = recomenda_aparecer() == consentGrupo.proposta &&
                   recomenda_alcance() == (consentGrupo.alcance == REC_ALCANCE_NAO_PERGUNTADO ?
                                           alcProposto : consentGrupo.alcance);
  spainel_fechar();
  if (confirmado) consentGrupo.resposta = 1;
}

void spainel_voltar_grupo(void) {
  if (!temSocial() || !juntos_disponivel()) return;
  spainel_ir_aba(SP_ABA_SOCIAL);
  for (int i = 0; i < nSocial; ++i) {
    if (social[i].tipo == SPS_GRUPO_ESCOLHER) { foco = i; break; }
  }
}

static void reconstruirAtividade(void) {
  int i;
  atvRev = socialvis_revisao();
  nAtv = socialvis_n_eventos();
  if (nAtv > SV_EVENTOS_MAX) nAtv = SV_EVENTOS_MAX;
  for (i = 0; i < nAtv; i++)
    atvDia[i] = (unsigned char)socialvis_dia(socialvis_evento(i), atvRot[i], sizeof atvRot[i]);
}
// O rotulo do dia antes da linha `i`, quando o dia muda.
static float atvAntes(int i) {
  if (i < 0 || i >= nAtv) return 0.0f;
  if (i == 0) return SPA_DIA;
  return (atvDia[i] != atvDia[i - 1] || strcmp(atvRot[i], atvRot[i - 1])) ? SPA_DIA : 0.0f;
}

static const AgItem *agItem(int i) { return i >= 0 ? agenda_lista(i) : agenda_filme(-1 - i); }

// GRUPOS DA AGENDA NA DOCK (D1-13 e D7-01): hoje, amanha, o resto desta semana
// (ate domingo), a proxima semana e mais adiante.
// Filme nao tem temporada nem episodio: e o que separa os filtros de D7-02.
static int agEhFilme(const AgItem *it) { return it && it->temporada <= 0 && it->episodio <= 0; }
// O que tem data de hoje em diante, series e filmes numa ordem so. `filtro`: 0
// tudo, 1 series, 2 filmes. As duas listas ja vem por data; no mesmo dia a
// serie sai antes.
static int agJuntar(int *idx, int max, int filtro) {
  int s = 0, f = 0, n = 0, ns = agenda_n(), nf = agenda_filmes_n();
  while (n < max && (s < ns || f < nf)) {
    const AgItem *a = s < ns ? agenda_lista(s) : NULL, *b = f < nf ? agenda_filme(f) : NULL, *it;
    int d = a && a->dataProx[0] ? agenda_dias(a->dataProx) : AG_SEM_DATA, i, filme;
    if (s < ns && (d == AG_SEM_DATA || d < 0)) { s++; continue; }
    if (!b || (a && strcmp(a->dataProx, b->dataProx) <= 0)) { it = a; i = s++; }
    else { it = b; i = -1 - f++; }
    filme = agEhFilme(it);
    if (filtro && filme != (filtro == 2)) continue;
    idx[n++] = i;
  }
  return n;
}
static int agMesChave(const AgItem *it) { return it ? agenda_ano(it->dataProx) * 12 + agenda_mes(it->dataProx) : 0; }
static float agMesY(int i) {
  float y = 0.0f;
  for (int k = 0; k <= i && k < nAgMes; k++) {
    if (k > 0) y += AGMES_PASSO;
    if (k == 0 || agMesChave(agItem(agMesIdx[k])) != agMesChave(agItem(agMesIdx[k - 1]))) y += AGMES_MES_H;
  }
  return y;
}
static void reconstruirAgMes(void) {
  nAgMes = agJuntar(agMesIdx, AG_MAX, agMesFiltro);
  if (agMesLin > 1 + nAgMes) agMesLin = nAgMes > 0 ? 1 + nAgMes : 1;
}
static int agGrupoDe(const AgItem *it) {
  int d = it ? agenda_dias(it->dataProx) : AG_SEM_DATA, hoje, resto;
  if (!it || d == AG_SEM_DATA) return 5;
  if (d <= 1) return d <= 0 ? 0 : 1;
  hoje = agenda_semana(agenda_hoje());          // 0 = domingo
  resto = hoje > 0 ? 7 - hoje : 0;              // dias ate o domingo que fecha a semana
  return d <= resto ? 2 : d <= resto + 7 ? 3 : 4;
}
static float agAntes(int i) {
  if (i < 0 || i >= nAg) return 0.0f;
  if (i == 0 || agGrupoDe(agItem(agIdx[i])) != agGrupoDe(agItem(agIdx[i - 1])))
    return SPAG_GRUPO;
  return 0.0f;
}

static void reconstruirAgenda(void) {
  agenda_montar();
  nAg = agJuntar(agIdx, SPAG_MAX, 0);
  agFilmes = 0;
  for (int i = 0; i < nAg; i++) agFilmes += agEhFilme(agItem(agIdx[i]));
  agVer = agenda_versao();
  if (agMes) reconstruirAgMes();
}

static const char *rotuloAba(int i);
// O titulo que o cabecalho mostra agora (a aba aberta, ou a folha Editar).
static const char *tituloAgora(void) {
  if (editando) return i18n("Editar abas");
  if (aba == SP_ABA_SENSE) return "Sense";   /* D8-11: o titulo e so "Sense" */
  return i18n(rotuloAba(aba));
}
static int posNaFaixa(int id) {
  int i;
  for (i = 0; i < SP_ABA_N; i++) if (abaOrdem[i] == id) return i;
  return 0;
}
static int trocaSoCorpo;   // a pagina muda e o titulo da aba fica (D7-02)
// Arma a troca: guarda o titulo e o corpo de agora (saem) e zera o relogio. So com o
// painel de pe; aberto de vez nao ha o que animar. `dir` e o lado de onde a aba nova
// entra (1 direita, -1 esquerda); 0 funde no lugar.
static void trocaDeslizar(int dir) {
  trocaDir = dir;
  corpoAntX = 0.0f;
  if (!dir || ajustes_animacoes_reduzidas()) return;
  corpoAntX = trocaX - (float)dir;
  trocaX = (float)dir;
}
static void trocaIniciar(int dir) {
  if (!aberto || entrada < 0.9f) { trocaT = 1.0f; trocaX = trocaXV = 0.0f; return; }
  if (trocaT < 0.02f) {          // ja armada neste quadro (Editar -> outra aba)
    if (dir && !trocaDir) trocaDeslizar(dir);
    return;
  }
  snprintf(tituloAnt, sizeof tituloAnt, "%s", tituloAgora());
  corpoAntGuardar();
  trocaDeslizar(dir);
  trocaT = 0.0f; trocaMs = 0.0f; trocaSoCorpo = 0;
}
// O conteudo muda dentro da mesma aba: o titulo fica.
static void trocaCorpo(void) {
  int armada = trocaT < 0.02f;
  trocaIniciar(0);
  if (!armada) trocaSoCorpo = 1;
}
static void agMesAbrir(void) {
  trocaCorpo();
  agMes = 1; agMesLin = 2; agMesChip = agMesFiltro = 0;
  agMesRol = agMesRolV = 0.0f;
  memset(agMesAnim, 0, sizeof agMesAnim);
  reconstruirAgMes();
}
static void agMesFechar(void) {
  trocaCorpo();
  agMes = 0; foco = nAg;                 /* de volta em "Abrir agenda completa" */
}
static void agMesOk(void) {
  if (agMesLin == 0) agMesFechar();
  else if (agMesLin == 1) {
    if (agMesFiltro == agMesChip) return;
    trocaCorpo();
    agMesFiltro = agMesChip; agMesRol = agMesRolV = 0.0f;
    reconstruirAgMes();
  } else if (agMesLin - 2 < nAgMes) {
    const AgItem *it = agItem(agMesIdx[agMesLin - 2]);
    if (!it || !it->imdb[0]) return;
    snprintf(pedido, sizeof pedido, "%s", it->imdb);
    temPedido = 1; aberto = 0;
  }
}
static void trocarAba(int nova) {
  if (!temAbas() || nova == aba) return;
  alcProposto = REC_ALCANCE_NAO_PERGUNTADO;
  trocaIniciar(posNaFaixa(nova) >= posNaFaixa(aba) ? 1 : -1);
  if (aba == SP_ABA_AVISOS && avisosVisto) avisos_marcar_lidos();
  if (aba == SP_ABA_SALVOS) listaNovaFim();
  aba = nova; agMes = acaoCol = 0;
  avisosCol = avisosConf = 0; avColT = 0.0f;
  if (nova == SP_ABA_AVISOS) avisosVisto = 0;   // a visita nova so conta lida depois de renderizar
  if (acharOn) { acharOn = 0; acharTxt[0] = 0; marcaCatN = -1; }
  /* D1-01: lembra a ultima aba usada; a proxima abertura volta nela. */
  if (nova != abaUltima) { abaUltima = nova; abasGravar(); }
  foco = SP_FOCO_ABAS;
  scrollY = 0.0f; velY = 0.0f;
#ifdef NV_TOUCH_UI
  toquerol_limpar(&toquePainel);
  memset(toqueSocial, 0, sizeof toqueSocial);
#endif
  memset(animFoco, 0, sizeof animFoco);
  editLapis = 0;
  if (aba == SP_ABA_AGENDA) { agenda_atualizar_seguidas(); reconstruirAgenda(); }
  if (aba == SP_ABA_SENSE) { reconstruirSense(); }
  if (aba == SP_ABA_ATIVIDADE) { socialvis_atualizar(); reconstruirAtividade(); }
  if (aba == SP_ABA_SOCIAL) {
    // CONSULTA IMEDIATA ao entrar, para nao mostrar lista velha; e o selo some
    // porque a pessoa esta olhando justamente para ela.
    //
    // A ORDEM IMPORTA: a copia acontece ANTES de marcar como vistas, entao o
    // SELO da aba zera e os PONTOS das linhas ficam. Sao coisas diferentes —
    // o selo responde "ha algo novo?" e o ponto responde "qual delas e nova?",
    // e apagar os dois no mesmo instante deixaria a pessoa olhando uma lista
    // sem saber por que foi avisada. Na proxima abertura do painel a copia ja
    // le visto=1 e os pontos somem sozinhos.
    recomenda_pedir_agora();
    reconstruirSocial();
    // COM A PERGUNTA NA TELA NADA E MARCADO COMO LIDO. A lista esta atras dela:
    // apagar o selo agora diria "voce ja viu" sobre uma lista que ninguem viu,
    // e o aviso nao voltaria.
    if (!consentindo()) recomenda_marcar_vistas();
  }
}

// --- BARRA DE OPCOES, ESCOLHAS E CATEGORIAS -------------------------------
//
// O CONTROLE REMOTO DECIDE O DESENHO. Quatro pilulas numa fila so, cada uma
// dizendo o que vale agora ("Ordenar / Recentes"): o D-pad chega nelas subindo
// da lista, e o OK abre uma escolha curta por cima do painel — a lista de
// opcoes com a atual marcada. Nada de menu dentro de menu para ordenar: duas
// teclas e o efeito ja esta na lista, embaixo.
//
// A ESCOLHA ("pop") E UMA SO, para tudo: ordenar, agrupar, estilo, a lista de
// categorias, o que fazer com uma, a confirmacao de excluir e o "Mover para"
// que vem do menu do cartaz. Uma maquina so para sete usos, pela mesma razao
// do teclado.h: duas que fazem a mesma coisa divergem na primeira correcao.
enum { SPB_ORDEM = 0, SPB_GRUPO, SPB_ESTILO, SPB_CATEG, SPB_ACHAR, SPB_N };
static int   barraFoco;
// ACHAR EM SALVOS (D2-07): a lupa abre a faixa; no lugar dos chips fica o campo, com Falar e
// Pelo celular ao lado. Cada letra filtra a lista na hora. Voltar limpa e devolve os chips.
enum { ACH_CAMPO = 0, ACH_VOZ, ACH_CELULAR, ACH_N };
static int  acharModo(void) { return acharOn && aba == SP_ABA_SALVOS; }
static void acharLigar(int on);
static void acharOk(int k);
// A ordem na tela: a lupa vem primeiro, mas o numero dela e o ultimo (nada foi renumerado).
static int barraNumerada(void) { return aba != SP_ABA_SALVOS || acharOn || telefoneui_ativo(); }
static int barraPos(int k) { return barraNumerada() ? k : k == SPB_ACHAR ? 0 : k + 1; }
static int barraEm(int pos) { return barraNumerada() ? pos : pos == 0 ? SPB_ACHAR : pos - 1; }
static float animBarra[SPB_N], animBarraV[SPB_N];

static const char *ORDEM_CURTO[SORG_ORDEM_N] = {
  "Adicionados", "Recentes", "A–Z", "Ano", "Nota", "Tempo restante" };
// As opcoes da escolha aberta (D3-01..03), na ordem em que a prancha as lista.
static const char *ORDEM_LONGO[SORG_ORDEM_N] = {
  "Mais antigos", "Recentes", "A–Z", "Ano de lançamento", "Nota", "Tempo restante" };
static const unsigned char ORDEM_POP[SORG_ORDEM_N] = {
  SORG_ORDEM_RECENTES, SORG_ORDEM_SALVOU, SORG_ORDEM_NOME, SORG_ORDEM_ANO, SORG_ORDEM_NOTA, SORG_ORDEM_RESTANTE };
static const char *GRUPO_CURTO[SORG_GRUPO_N] = {
  "Progresso", "Tipo", "Categoria", "Sem grupos" };
static const char *GRUPO_LONGO[SORG_GRUPO_N] = { "Progresso", "Tipo", "Categoria", "Nenhum" };
static const char *GRUPO_APOIO[SORG_GRUPO_N] = {
  "Continuar ou não começados", "Filme, série, coleção ou canal", NULL, NULL };
static const unsigned char GRUPO_POP[SORG_GRUPO_N] = {
  SORG_GRUPO_NENHUM, SORG_GRUPO_CATEGORIA, SORG_GRUPO_TIPO, SORG_GRUPO_PROGRESSO };
static const char *ESTILO_CURTO[SORG_ESTILO_N] = { "Lista", "Grade", "Paisagem" };
static const char *ESTILO_ICONE[SORG_ESTILO_N] = {
  "aj_list", "aj_layout-grid", "aj_rectangle-horizontal" };
static const char *SOCIAL_CURTO[SORG_SOCIAL_N] = { "Recentes", "Por pessoa" };
static const char *SOCIAL_LONGO[SORG_SOCIAL_N] = {
  "Mais recentes primeiro", "Agrupar por pessoa" };

static int barraSemRede(void);
static int temBarra(void) {
  if (aba == SP_ABA_SALVOS) return nLinhas > 0 || filtroVazio();
  if (aba == SP_ABA_SOCIAL) return !consentindo() && !perguntandoAlcance() && nRecs >= 2;
  return barraSemRede();
}
static int nChips(void) {
  if (acharModo()) return teclado_modo_existe(TECLADO_MODO_FALAR) ? ACH_N : 2;
  return aba == SP_ABA_SALVOS ? telefoneui_ativo() ? SPB_ACHAR : SPB_N : 1;
}
static int acharItem(int k) { return k > 0 && nChips() < ACH_N ? ACH_CELULAR : k; }
// SEM REDE COM COPIA NA TELA (D7-06): a faixa de opcoes da lugar ao aviso com
// "Tentar", e a lista segue com o que ja tinha chegado. redeBoaEm = a ultima
// vez que a rede respondeu com o app aberto.
static time_t redeBoaEm;
static int barraSemRede(void) {
  return ((aba == SP_ABA_ATIVIDADE && nAtv > 0) || (aba == SP_ABA_AGENDA && nAg > 0)) && rede_saude_offline();
}
static void redeTentar(void) {
  if (aba == SP_ABA_AGENDA) agenda_atualizar_seguidas();
  else { recomenda_pedir_agora(); socialvis_atualizar(); }
}

enum { POP_NADA = 0, POP_ORDEM, POP_GRUPO, POP_ESTILO, POP_SOCIAL, POP_CATS,
       POP_CAT_ACOES, POP_EXCLUIR, POP_MOVER, POP_ALCANCE };
#define POP_MAX (SORG_CAT_MAX + 4)
// ESCOLHA ABERTA (D3-01..04, D4-04, D6-06): 14 de margem, titulo de 34 e
// opcoes de 52 (74 com a segunda linha) a 5 uma da outra.
#define POP_LINHA_H   52.0f
#define POP_LINHA_H2  74.0f
#define POP_LINHA_VAO  5.0f
#define POP_PAD       14.0f
static GfxRect popChipR;      /* o chip dono do pop (D3: o pop nasce dele) */
static int popDoChip, popChipPedido;
#define POP_VISIVEIS   8
typedef struct {
  char rot[SORG_NOME_MAX + 40];
  const char *icone, *apoio;
  int  valor, marcado;
} PopLinha;
static PopLinha popL[POP_MAX];
static int   pop, popN, popFoco, popCat;
static float popEntrada, popRol, popAnim[POP_MAX];
static float popFimY;         /* a base da escolha aberta: o painel cresce ate ela */
static char  popTitulo[200], popSub[200], popItem[24];

static int popPergunta(int p) {
  return p == POP_EXCLUIR && layout_tv_ativo() && NV_TELA_W >= MODAL21_PERGUNTA_W;
}
static int perguntaCategoriaTV(void) { return popPergunta(pop); }
// A escolha que esta na tela: a aberta, ou a ultima enquanto ainda se apaga.
static int popUlt;
static int popVis(void) { return pop ? pop : popEntrada > 0.001f ? popUlt : POP_NADA; }

// O TECLADO DO APP (teclado.h) para nome de categoria: letras, numeros,
// espaco e hifen. A primeira letra sai maiuscula (sorg_nome_limpo).
enum { TK_NADA = 0, TK_CRIAR, TK_MOVER, TK_RENOMEAR, TK_NOME_SOCIAL, TK_LETTERBOXD, TK_ACHAR, TK_FILEIRA };
static int tecladoPara;
static const char *ALFA_NOME = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 -";
#define SP_NOME_LETRAS 24

static void popLinha(const char *rot, const char *icone, int valor, int marcado) {
  PopLinha *l;
  if (popN >= POP_MAX) return;
  l = &popL[popN++];
  snprintf(l->rot, sizeof l->rot, "%s", rot);
  l->icone = icone;
  l->apoio = NULL;
  l->valor = valor;
  l->marcado = marcado;
}
static float popLinhaAlt(int i) { return popL[i].apoio ? POP_LINHA_H2 : POP_LINHA_H; }
// Onde a opcao `i` comeca dentro da lista; com i == popN, a altura dela toda.
static float popLinhaTopo(int i) {
  float y = 0.0f;
  int k;
  for (k = 0; k < i && k < popN; k++) y += popLinhaAlt(k) + POP_LINHA_VAO;
  return i >= popN && popN > 0 ? y - POP_LINHA_VAO : y;
}
static float popJanela(void) {
  float tot = popLinhaTopo(popN), teto = (float)POP_VISIVEIS * (POP_LINHA_H + POP_LINHA_VAO) - POP_LINHA_VAO;
  return tot < teto ? tot : teto;
}
static float popTopoLista(void) { return (pop == POP_ALCANCE ? 43.0f : POP_PAD + 39.0f) + (popSub[0] ? 26.0f : 0.0f); }
static float popLargura(void) {
  switch (pop) {
    case POP_ORDEM: case POP_SOCIAL: return 352.0f;
    case POP_ESTILO:  return 312.0f;
    case POP_CATS:    return 368.0f;
    case POP_MOVER:   return 432.0f;
    case POP_ALCANCE: return 344.0f;
    default:          return 410.0f;
  }
}

// Quantos salvos estao na categoria `id`, com ou sem filtro aplicado.
static int contaNaCategoria(int id) {
  int i = sorg_categoria_indice(id);
  return i >= 0 && i < SORG_CAT_MAX ? catTotal[i] : 0;
}

static void popAbrir(int tipo) {
  popDoChip = popChipPedido; popChipPedido = 0;
  int i, k;
  char b[SORG_NOME_MAX + 40];
  pop = popUlt = tipo;
  popN = 0;
  popTitulo[0] = popSub[0] = 0;
  switch (tipo) {
    case POP_ORDEM:
      snprintf(popTitulo, sizeof popTitulo, "%s", "Ordenar por");
      for (i = 0; i < SORG_ORDEM_N; i++) popLinha(ORDEM_LONGO[ORDEM_POP[i]], NULL, ORDEM_POP[i], ORDEM_POP[i] == sorg_ordem());
      break;
    case POP_GRUPO:
      snprintf(popTitulo, sizeof popTitulo, "%s", "Agrupar por");
      for (i = 0; i < SORG_GRUPO_N; i++) {
        popLinha(GRUPO_LONGO[GRUPO_POP[i]], NULL, GRUPO_POP[i], GRUPO_POP[i] == sorg_grupo());
        popL[popN - 1].apoio = GRUPO_APOIO[GRUPO_POP[i]];
      }
      break;
    case POP_ESTILO:
      snprintf(popTitulo, sizeof popTitulo, "%s", "Estilo");
      for (i = 0; i < SORG_ESTILO_N; i++)
        popLinha(ESTILO_CURTO[i], ESTILO_ICONE[i], i, i == sorg_estilo());
      break;
    case POP_SOCIAL:
      snprintf(popTitulo, sizeof popTitulo, "%s", "Organizar recomendações");
      for (i = 0; i < SORG_SOCIAL_N; i++) popLinha(SOCIAL_LONGO[i], NULL, i, i == sorg_social());
      break;
    case POP_CATS:
      // D3 (MUDANCA): OK numa categoria FILTRA, com "Todas" no topo; Renomear e
      // Excluir moram em "Gerenciar" (D4-01).
      snprintf(popTitulo, sizeof popTitulo, "%s", "Categorias");
      popLinha("Todas", NULL, -2, catFiltro < 0);
      for (i = 0; i < sorg_n_categorias(); i++) {
        int id = sorg_categoria_id(i), n = contaNaCategoria(id);
        const char *nome = sorg_categoria_nome_id(id);
        snprintf(b, sizeof b, "%s \xc2\xb7 %d", nome ? nome : "", n);
        popLinha(b, NULL, id, catFiltro == id);
      }
      popLinha("Nova categoria", "aj_plus", -1, 0);
      popLinha("Gerenciar categorias", "aj_settings-2", -3, 0);
      break;
    case POP_CAT_ACOES:
      { const char *nome = sorg_categoria_nome_id(popCat);
        snprintf(popTitulo, sizeof popTitulo, "%s", nome ? nome : ""); }
      popLinha("Renomear", "aj_keyboard", 1, 0);
      popLinha("Excluir categoria", NULL, 2, 0);
      break;
    case POP_EXCLUIR:
      { const char *nome = sorg_categoria_nome_id(popCat);
        const char *formato = perguntaCategoriaTV() ? i18n("Excluir a categoria “%s”?") : i18n("Excluir \xe2\x80\x9c%s\xe2\x80\x9d?");
        snprintf(popTitulo, sizeof popTitulo, formato, nome ? nome : ""); }
      { int n = contaNaCategoria(popCat);
        if (perguntaCategoriaTV() && n > 1) snprintf(popSub, sizeof popSub, i18n("Os %d títulos continuarão em Salvos."), n);
        else if (perguntaCategoriaTV() && n == 1) snprintf(popSub, sizeof popSub, "%s", i18n("O título continuará em Salvos."));
        else if (!perguntaCategoriaTV()) snprintf(popSub, sizeof popSub, "%s", i18n("Os títulos continuam nos Salvos, só saem da categoria.")); }
      popLinha("Cancelar", NULL, 0, 0);
      popLinha("Apagar", NULL, 1, 0);
      break;
    case POP_MOVER: {
      int atual = sorg_categoria_de(popItem);
      const char *tit = "";
      for (i = 0; i < nLinhas; i++)
        if (salvos_mesmo_titulo(linhas[i].id, popItem)) { tit = linhas[i].titulo; break; }
      if (tit[0]) snprintf(popTitulo, sizeof popTitulo, i18n("Mover “%s” para"), tit);
      else snprintf(popTitulo, sizeof popTitulo, "%s", i18n("Mover para categoria"));
      for (i = 0; i < sorg_n_categorias(); i++) {
        int id = sorg_categoria_id(i);
        const char *nome = sorg_categoria_nome_id(id);
        popLinha(nome ? nome : "", "aj_folder", id, id == atual);
      }
      popLinha("Sem categoria", "aj_folder", 0, atual == 0);
      popLinha("Nova categoria", "aj_plus", -1, 0);
      break; }
    case POP_ALCANCE: {
      // D6-06: quem ve a atividade, escolhido na propria linha.
      static const char *ROT[3] = { "Ninguém", "Amigos", "Amigos de amigos" };
      static const char *IC[3] = { "aj_lock", "aj_users", "aj_users" };
      static const unsigned char ORD[3] = { 1, 2, 0 };
      snprintf(popTitulo, sizeof popTitulo, "%s", "Quem vê sua atividade");
      for (i = 0; i < 3; i++) popLinha(ROT[ORD[i]], IC[ORD[i]], ORD[i], ORD[i] == recomenda_alcance());
      break; }
    default: pop = POP_NADA; return;
  }
  // O foco nasce na opcao que vale agora; sem nenhuma marcada, na primeira.
  popFoco = 0;
  for (k = 0; k < popN; k++) if (popL[k].marcado) { popFoco = k; break; }
  // "Excluir" nunca nasce com o foco: OK duas vezes sem ler cancela.
  if (tipo == POP_EXCLUIR) popFoco = 0;
  popRol = 0.0f;
#ifdef NV_TOUCH_UI
  toquerol_limpar(&toquePop);
#endif
  popEntrada = popFimY = 0.0f;
  memset(popAnim, 0, sizeof popAnim);
}

// A PAGINA DA CATEGORIA (D3-05 criar, D4-02 renomear): o nome num campo e as
// acoes embaixo. O teclado abre por cima logo na entrada; ao concluir, o nome
// volta para o campo com o foco em Criar (ou Salvar), que e quem grava.
enum { CF_CAMPO = 0, CF_OK, CF_A, CF_B, CF_N };
static int  catForm, catFormFoco;
static char catFormTxt[SORG_NOME_MAX];
static float animForm[CF_N];
static float animGer[SORG_CAT_MAX + 1][2];   // Renomear e Excluir de cada linha de D4-01
// CF_A/CF_B: Falar e Pelo celular ao criar (so os modos que o aparelho tem);
// ao renomear, CF_A e Cancelar.
static int catFormTem(int c) {
  if (c <= CF_OK) return 1;
  if (catForm == TK_RENOMEAR) return c == CF_A;
  return teclado_modo_existe(c == CF_A ? TECLADO_MODO_FALAR : TECLADO_MODO_CELULAR);
}
static void catFormTeclado(void) {
  tecladoPara = catForm;
  teclado_abrir_com(catForm == TK_RENOMEAR ? "Renomear categoria" : "Nova categoria",
                    "Ex.: Fim de semana, Kids. Até 24 letras.",
                    SP_NOME_LETRAS, ALFA_NOME, catFormTxt);
  teclado_aceitar_utf8(1);
}
static void tecladoNome(int para, const char *inicial) {
  pop = POP_NADA;
  if (layout_tv_ativo()) {
    trocaCorpo();
    catForm = para; catFormFoco = CF_CAMPO;
    snprintf(catFormTxt, sizeof catFormTxt, "%s", inicial ? inicial : "");
    memset(animForm, 0, sizeof animForm);
    catFormTeclado();
    return;
  }
  tecladoPara = para;
  teclado_abrir_com(para == TK_RENOMEAR ? "Renomear categoria" : "Nova categoria",
                    "Ex.: Fim de semana, Kids. Até 24 letras.",
                    SP_NOME_LETRAS, ALFA_NOME, inicial);
  teclado_aceitar_utf8(1);
}

#ifdef NV_DESKTOP_UI
// Offline proof: the production "Nova categoria" field.
void spainel_desktop_preview_categoria(void) { tecladoNome(TK_CRIAR, NULL); }
#endif

// OK numa opcao da escolha aberta.
static void popOk(void) {
  int v;
  if (popFoco < 0 || popFoco >= popN) return;
  v = popL[popFoco].valor;
  switch (pop) {
    case POP_ORDEM:  if (v != (int)sorg_ordem()) trocaCorpo(); sorg_definir_ordem(v);  pop = POP_NADA; break;
    case POP_GRUPO:  if (v != (int)sorg_grupo()) trocaCorpo(); sorg_definir_grupo(v);  pop = POP_NADA; break;
    case POP_ESTILO:
      sorg_definir_estilo(v);
      pop = POP_NADA;
      // A lista trocou de forma: a rolagem recomeca de onde o foco esta.
      memset(animFoco, 0, sizeof animFoco);
      break;
    case POP_SOCIAL:
      if (v != (int)sorg_social()) trocaCorpo();
      sorg_definir_social(v);
      pop = POP_NADA;
      reconstruirSocial();
      break;
    case POP_CATS:
      if (v == -1) tecladoNome(TK_CRIAR, NULL);
      else if (v == -3) { trocaCorpo(); pop = POP_NADA; gerCats = 1; gerLin = 0; gerCol = 0; }
      else { trocaCorpo(); catFiltro = v == -2 ? -1 : v; pop = POP_NADA; reconstruir(); foco = SP_FOCO_BARRA; }
      break;
    case POP_CAT_ACOES:
      if (v == 1) tecladoNome(TK_RENOMEAR, sorg_categoria_nome_id(popCat));
      else popAbrir(POP_EXCLUIR);
      break;
    case POP_EXCLUIR:
      if (v == 1) { sorg_excluir_categoria(popCat); if (catFiltro == popCat) catFiltro = -1; pop = POP_NADA;
                    if (gerLin >= sorg_n_categorias()) gerLin = sorg_n_categorias(); }
      else if (gerCats) pop = POP_NADA;
      else popAbrir(POP_CATS);
      break;
    case POP_MOVER:
      if (v < 0) { tecladoNome(TK_MOVER, NULL); break; }
      sorg_mover(popItem, v);
      snprintf(seguirId, sizeof seguirId, "%s", popItem);
      pop = POP_NADA;
      break;
#if SP_V2
    case POP_ALCANCE:
      if (v != recomenda_alcance()) { recomenda_responder_alcance(v); printf("[amigos] quem ve: %d\n", v); }
      pop = POP_NADA;
      break;
#endif
    default: pop = POP_NADA; break;
  }
}

static void popVoltar(void) {
  if (pop == POP_EXCLUIR && gerCats) pop = POP_NADA;   /* D4: Voltar = Cancelar */
  else if (pop == POP_CAT_ACOES || pop == POP_EXCLUIR) popAbrir(POP_CATS);
  else pop = POP_NADA;
}

static void popEvento(const SDL_Event *e) {
  SDL_Keycode k;
  if (e->type != SDL_KEYDOWN) return;
  k = e->key.keysym.sym;
  if (perguntaCategoriaTV()) {
    if (e->key.repeat && (k == SDLK_LEFT || k == SDLK_RIGHT || k == SDLK_DOWN)) return;
    if (k == SDLK_RIGHT) { popFoco = 1; return; }
    if (k == SDLK_LEFT && popFoco == 1) { popFoco = 0; return; }
  }
  if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE ||
      k == SDLK_DELETE || k == SDLK_LEFT || e->key.keysym.scancode == NV_SCANCODE_BACK) {
    popVoltar(); return;
  }
  if (k == SDLK_DOWN) { if (popFoco + 1 < popN) popFoco++; return; }
  if (k == SDLK_UP)   { if (popFoco > 0) popFoco--; return; }
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
    if (!e->key.repeat) popOk();
    return;
  }
}

static void acharFiltrar(const char *t) {
  if (!strcmp(acharTxt, t ? t : "")) return;
  snprintf(acharTxt, sizeof acharTxt, "%s", t ? t : "");
  reconstruir();
  if (foco >= 0) foco = nLinhas > 0 ? 0 : SP_FOCO_BARRA;
}
static void acharOk(int k) {
  tecladoPara = TK_ACHAR;
  teclado_abrir_com("Achar em Salvos", "Nome do filme ou da série", (int)sizeof acharTxt - 1,
                    "abcdefghijklmnopqrstuvwxyz0123456789 -", acharTxt);
  teclado_aceitar_utf8(1);
  teclado_permitir_vazio(1);
  teclado_ao_lado(SP_X);
  if (k == ACH_VOZ) teclado_iniciar_modo(TECLADO_MODO_FALAR);
  else if (k == ACH_CELULAR) teclado_iniciar_modo(TECLADO_MODO_CELULAR);
}
static void acharLigar(int on) {
  if (acharOn == on) return;
  acharOn = on;
  foco = SP_FOCO_BARRA; barraFoco = on ? ACH_CAMPO : SPB_ACHAR;
  memset(animBarra, 0, sizeof animBarra); memset(animBarraV, 0, sizeof animBarraV);
  if (on) acharOk(ACH_CAMPO); else acharFiltrar("");
}
// OK numa pilula da barra.
static void chipOk(void) {
  if (barraSemRede()) { redeTentar(); return; }
  popChipPedido = 1;
  if (aba == SP_ABA_SOCIAL) { popAbrir(POP_SOCIAL); return; }
  if (acharModo()) { popChipPedido = 0; acharOk(acharItem(barraFoco)); return; }
  if (barraFoco == SPB_ACHAR) { popChipPedido = 0; acharLigar(1); return; }
  switch (barraFoco) {
    case SPB_ORDEM:  popAbrir(POP_ORDEM);  break;
    case SPB_GRUPO:  popAbrir(POP_GRUPO);  break;
    case SPB_ESTILO: popAbrir(POP_ESTILO); break;
    default:
      // Sem nenhuma categoria a lista de categorias so teria "Nova": vai
      // direto ao teclado.
      if (sorg_n_categorias() < 1) tecladoNome(TK_CRIAR, NULL);
      else popAbrir(POP_CATS);
      break;
  }
  popChipPedido = 0;
}

// Cria ou renomeia de verdade.
static void categoriaGravar(int para, const char *t) {
  int id;
  if (para == TK_RENOMEAR) { sorg_renomear_categoria(popCat, t); return; }
  if ((id = sorg_criar_categoria(t)) == 0) return;
  if (para == TK_MOVER) {
    sorg_mover(popItem, id);
    snprintf(seguirId, sizeof seguirId, "%s", popItem);
    return;
  }
  // QUEM CRIA A CATEGORIA PELA BARRA QUER VE-LA: a lista passa a ser agrupada
  // por categoria, e "Kids" aparece vazia. Mover pelo menu do cartaz nao troca
  // o agrupamento: a linha ganha o selo da categoria, que basta como resposta.
  sorg_definir_grupo(SORG_GRUPO_CATEGORIA);
}
static void catFormFechar(void) {
  int para = catForm;
  trocaCorpo();
  catForm = 0;
  if (para == TK_CRIAR && !gerCats) { foco = SP_FOCO_BARRA; barraFoco = SPB_CATEG; }
}
static void catFormOk(void) {
  switch (catFormFoco) {
    case CF_CAMPO: catFormTeclado(); return;
    case CF_OK:
      if (!catFormTxt[0]) { catFormFoco = CF_CAMPO; catFormTeclado(); return; }
      categoriaGravar(catForm, catFormTxt);
      catFormFechar();
      return;
    default:
      if (catForm == TK_RENOMEAR) { catFormFechar(); return; }
      catFormTeclado();
      teclado_iniciar_modo(catFormFoco == CF_A ? TECLADO_MODO_FALAR : TECLADO_MODO_CELULAR);
      return;
  }
}
static void catFormTecla(SDL_Keycode k, int voltar, int repete) {
  int c = catFormFoco;
  if (voltar) {
    // Sem nome novo gravado: quem veio do "Mover para" volta a escolha.
    int para = catForm;
    catFormFechar();
    if (para == TK_MOVER) popAbrir(POP_MOVER);
    return;
  }
  if (k == SDLK_UP) { catFormFoco = CF_CAMPO; return; }
  if (k == SDLK_DOWN) { if (c == CF_CAMPO) catFormFoco = CF_OK; return; }
  if (k == SDLK_LEFT)  { while (--c > CF_CAMPO) if (catFormTem(c)) { catFormFoco = c; break; } return; }
  if (k == SDLK_RIGHT) { if (c > CF_CAMPO) while (++c < CF_N) if (catFormTem(c)) { catFormFoco = c; break; } return; }
  if ((k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) && !repete) catFormOk();
}

// O que o teclado devolveu. Chamado por quadro enquanto ha pedido pendente.
static void tecladoResultado(void) {
  int r;
  const char *t;
  if (!tecladoPara || teclado_aberto()) return;
  r = teclado_resultado();
  if (r == TECLADO_NADA) return;
  t = teclado_texto();
  if (tecladoPara == TK_ACHAR) {   // Voltar no teclado mantem o que ja filtrou; sem nada escrito, voltam os chips
    if (r == TECLADO_PRONTO) acharFiltrar(t);
    tecladoPara = TK_NADA;
    if (!acharTxt[0]) acharLigar(0);
    else if (nLinhas > 0) foco = 0;
    return;
  }
  if (tecladoPara == TK_FILEIRA) {   // o nome da fileira que o Sense criou
    if (r == TECLADO_PRONTO) pcRenomear(t);
    tecladoPara = TK_NADA;
    return;
  }
#if SP_V2
  // O NOME PARA OS AMIGOS: vazio volta ao nome do perfil (recomenda.h).
  if (tecladoPara == TK_NOME_SOCIAL) {
    if (r == TECLADO_PRONTO && t) recomenda_definir_nome(t);
    tecladoPara = TK_NADA;
    return;
  }
  // O USUARIO DO LETTERBOXD: declarado. Vazio ou curto demais nao faz nada.
  if (tecladoPara == TK_LETTERBOXD) {
    if (r == TECLADO_PRONTO && t && t[0]) { recomenda_identidade_letterboxd_declarar(t); reconstruirSocial(); }
    tecladoPara = TK_NADA;
    return;
  }
#endif
  if (catForm) {
    if (r == TECLADO_PRONTO && t && t[0]) {
      snprintf(catFormTxt, sizeof catFormTxt, "%s", t);
      catFormFoco = CF_OK;
    }
    tecladoPara = TK_NADA;
    return;
  }
  if (r == TECLADO_PRONTO && t && t[0]) categoriaGravar(tecladoPara, t);
  tecladoPara = TK_NADA;
}

// A celula da fila de cima ou de baixo mais perto, na horizontal, da focada.
// Na lista e a vizinha; na grade e a da mesma coluna (ou a ultima da fila,
// quando a fila de baixo e mais curta).
static int celulaVizinha(int de, int dir) {
  int i, melhor = -1, alvo;
  float cx, md = 1e9f;
  if (de < 0 || de >= nLinhas) return -1;
  alvo = linhas[de].fila + dir;
  cx = linhas[de].lx + linhas[de].lw * 0.5f;
  for (i = de + dir; i >= 0 && i < nLinhas; i += dir) {
    float d;
    if (dir > 0 ? linhas[i].fila > alvo : linhas[i].fila < alvo) break;
    if (linhas[i].fila != alvo) continue;
    d = linhas[i].lx + linhas[i].lw * 0.5f - cx;
    if (d < 0) d = -d;
    if (d < md) { md = d; melhor = i; }
  }
  /* D2-06: a ultima fila da grade incompleta alinha a esquerda. Caindo nela,
     Baixo vai ao ULTIMO cartao dela (nao ao mais proximo da coluna de origem):
     e o que a pessoa enxerga como "o fim da grade". So vale descendo e so
     quando a fila de destino e a ultima e esta incompleta. */
  if (dir > 0 && melhor >= 0) {
    int ultima = -1, ultimaCel = -1, nUltima = 0;
    int cols = sorg_estilo() == SORG_ESTILO_GRADE ? SPG_COLS
             : sorg_estilo() == SORG_ESTILO_PAISAGEM ? SPP_COLS : 1;
    for (i = 0; i < nLinhas; i++) if (linhas[i].fila > ultima) ultima = linhas[i].fila;
    if (linhas[melhor].fila == ultima) {
      for (i = 0; i < nLinhas; i++)
        if (linhas[i].fila == ultima) { nUltima++; ultimaCel = i; }
      if (nUltima > 0 && nUltima < cols && ultimaCel >= 0) melhor = ultimaCel;
    }
  }
  return melhor;
}

// Pedido de "Mover para categoria" vindo do menu do cartaz.
static void popAbrirMover(const char *imdb) {
  snprintf(popItem, sizeof popItem, "%s", imdb);
  popAbrir(POP_MOVER);
}

// Nascer da ilha (salvospainel.h). `origem` e fixa durante a abertura; o
// destino da volta e renovado por quadro, porque a pilula pode ter mudado de
// largura (o cartao alternou) enquanto o painel estava aberto.
static int deIlha, destinoOk;
static GfxRect origem, destino;
// D8 -> O1 usa o mesmo recorte da abertura da ilha. O alvo nao depende
// do cartao que estiver alternando no relogio durante o fechamento.
static int morfSense;
static float tempoSense;
// O destino e o relogio de repouso de verdade (ilha_relogio_repouso), e nao
// uma caixa fixa: a escuta acontece dentro da propria pilula.
static GfxRect ilhaSense(void) {
  GfxRect r = ilha_relogio_repouso();
  if (r.w < 8.0f) r = (GfxRect){ NV_TELA_W - REL_MARGEM_D / gfx_escala_txt() - REL_W, REL_TOPO / gfx_escala_txt(), REL_W, REL_H };
  return r;
}
void spainel_recolher_sense(void) {
  if (telefoneui_ativo() || ajustes_animacoes_reduzidas()) {
    morfSense = 0;
    entrada = entradaP = entradaV = 0;
    return;
  }
  deIlha = morfSense = 1;
  tempoSense = 0;
  origem = ilhaSense();
}
float spainel_revelar_sense(void) {
  return morfSense && !aberto ? anim_clamp(1.0f - entrada / .20f, 0, 1) : 1;
}
void spainel_retomar_sense(void) {
  spainel_voltar_titulo();
  senseFraseVoltou = senseFrase[0] != 0;   /* D8-08 */
  if (telefoneui_ativo() || ajustes_animacoes_reduzidas()) {
    morfSense = 0;
    entradaP = entrada = 1;
    entradaV = 0;
    return;
  }
  if (!morfSense) tempoSense = 1;
  origem = ilhaSense();
  deIlha = morfSense = 1;
}

// A PILULA ENQUANTO PENSA (dono, 28/12/2026). Pedido feito, a Dock encolhe para a
// pilula do relogio e a tela de baixo volta a valer; a resposta cresce da pilula.
// `pilPensa`: ha um pedido da Dock na pilula. `pilSolta`: a pessoa foi mexer na tela;
// dai em diante nada abre sozinho, a pilula avisa e espera.
static void pilRecolher(void) {
  int red = ajustes_animacoes_reduzidas();
  if (telefoneui_ativo() || consentGrupo.ativo) return;
  pilPensa = 1; pilSolta = pilNasce = 0;
  if (!aberto) return;   // falado na escuta: a pilula ja e a forma da tela
  aberto = 0;
  okDesde = 0; pop = POP_NADA; faixaExpandida = 0;
  deIlha = !red; morfSense = 0;
  origem = ilhaSense();
  movReduzido = red; movAtivo = 1;
  movPainel = (Faixa06){ entrada, 0.0f, movClock, red ? SP_MOV_REDUZIDO_MS : SP_MOV_PILULA_MS,
                         red ? LINEAR06 : SAI06 };
  movVeu = (Faixa06){ spVeuFator(), 0.0f, movClock, red ? SP_MOV_REDUZIDO_MS : SP_MOV_SAI_MS, LINEAR06 };
}
// A Dock volta como estava, crescendo da pilula a partir da pose atual.
static void pilCrescer(void) {
  int red = ajustes_animacoes_reduzidas();
  float veu = movAtivo ? spVeuFator() : entrada;
  pilPensa = pilSolta = 0; pilNasce = 1;
  if (entrada <= 0.002f) gfx_modal_blur_invalidar();
  if (entrada < 0.35f) { pcTemAnt = 0; pcCabSeco = 1; }   // o que havia antes ja saiu da tela
  aberto = 1;
  okDesde = 0; okBloqAteSoltar = teclaOkHeldNow();
  morfSense = 0; deIlha = !red;
  origem = destinoOk ? destino : ilhaSense();
  movAtivo = 1; movReduzido = red;
  movInicioMs = movClock;
  movTravaMs = red ? SP_MOV_REDUZIDO_MS : SP_MOV_ENTRA_MS;
  movPainel = (Faixa06){ entrada, 1.0f, movClock, movTravaMs, red ? LINEAR06 : ENTRA06 };
  movVeu = red ? (Faixa06){ 1.0f, 1.0f, movClock, 0u, LINEAR06 }
               : (Faixa06){ veu, 1.0f, movClock, SP_MOV_VEU_MS, LINEAR06 };
}
// O conteudo da pilula entra por cima da caixa que termina de fechar: nunca ha caixa vazia.
float spainel_ilha_revelar(void) {
  if (!pilPensa || aberto || !spainel_visivel()) return 0.0f;
  return anim_clamp(((movReduzido ? 1.0f : 0.45f) - entrada) / 0.40f, 0.0f, 1.0f);
}
int spainel_ilha_estado(char *txt, size_t tam) {
  static SenseResposta r;
  SenseEstado e;
  if (txt && tam) txt[0] = 0;
  if (!pilPensa || aberto) return 0;
  e = senseacao_overlay_estado(&r);
  if (e == SENSE_EST_PENSANDO) {
    if (txt) { snprintf(txt, tam, "%s", respFrase); sensepeca_maiuscula(txt, 0); }
    return 1;
  }
  if (e == SENSE_EST_ERRO) return 3;
  if (e != SENSE_EST_PRONTO) return 0;
  if (txt) snprintf(txt, tam, "%s", r.peca.tipo && r.peca.linha[0] ? r.peca.linha : r.fala[0] ? r.fala : i18n("Resposta pronta"));
  return 2;
}
int spainel_ilha_abrir(void) {
  if (!pilPensa || aberto) return 0;
  if (senseacao_overlay_estado(&respR) != SENSE_EST_PENSANDO && !senseRespLer()) {
    pilPensa = pilSolta = 0;
    respParaOverlay();   // so cabe no palco; o app abre por spainel_pediu_sense
    return 1;
  }
  pilCrescer();
  return 1;
}
void spainel_ilha_largar(void) {
  if (!pilPensa) return;
  pilPensa = pilSolta = 0;
  if (!aberto) respEst = RESP_NADA;
}
// `pode`: a tela de baixo esta livre (sem player, menu, teclado ou folha por cima).
void spainel_ilha_passo(int pode) {
  SenseEstado e;
  if (!pilPensa || aberto) return;
  e = senseacao_overlay_estado(&respR);
  if (e == SENSE_EST_LIVRE) { spainel_ilha_largar(); return; }
  if (e != SENSE_EST_PENSANDO && !pilSolta && pode) spainel_ilha_abrir();
}
// Enquanto ninguem saiu do lugar a pilula e dona de OK e Voltar; andar pela tela a solta.
int spainel_ilha_evento(const SDL_Event *e) {
  SDL_Keycode k;
  if (!pilPensa || pilSolta || aberto || !e) return 0;
  if (e->type == SDL_KEYUP) return teclaOk(e->key.keysym.sym);
  if (e->type != SDL_KEYDOWN) return 0;
  k = e->key.keysym.sym;
  if (teclaOk(k)) return 1;
  if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE || k == SDLK_DELETE ||
      e->key.keysym.scancode == NV_SCANCODE_BACK) {
    if (e->key.repeat) return 1;
    if (!pcVoltar()) { senseRespLimpar(1); foco = 0; }
    pilCrescer();
    return 1;
  }
  if (!e->key.repeat) pilSolta = 1;
  return 0;
}

void spainel_abrir_de(float x, float y, float w, float h) {
  if (aberto) return;
  spainel_abrir();
  deIlha = 1;
  origem = (GfxRect){ x, y, w, h };
}

void spainel_recolher_para(int ok, float x, float y, float w, float h) {
  destinoOk = ok;
  if (ok) destino = (GfxRect){ x, y, w, h };
}

int spainel_da_ilha(void) { return deIlha && spainel_visivel(); }

void spainel_abrir(void) {
  int red;
  float veuIni;
  if (aberto) return;
  pilNasce = 0;
  if (pilPensa) { if (respEst == RESP_PENSANDO) senseacao_cancelar(); pilPensa = pilSolta = 0; }
  deIlha = morfSense = 0;
  aberto = 1;
  respEst = RESP_NADA;
#ifdef NV_TOUCH_UI
  toquerol_limpar(&toquePainel); toquerol_limpar(&toquePop);
  memset(toqueSocial, 0, sizeof toqueSocial);
#endif
  foco = 0; sugAberto = 0; recAberto = 0; addAberto = 0;
  alcProposto = REC_ALCANCE_NAO_PERGUNTADO;
  pedCol = acaoCol = 0; alcCol = -1;
  okDesde = 0;
  okBloqAteSoltar = teclaOkHeldNow();
  faixaExpandida = 0;
  menuId[0] = menuProximo[0] = 0;
  seguirId[0] = 0;
  pop = POP_NADA;
  barraFoco = 0;
  if (acharOn) { acharOn = 0; acharTxt[0] = 0; marcaCatN = -1; }
  memset(animBarra, 0, sizeof animBarra);
  abasCarregar();
  editando = 0; editLapis = 0; agMes = 0;
  aba = SP_ABA_SALVOS;
  scrollY = 0.0f; velY = 0.0f;
  memset(animFoco, 0, sizeof animFoco);
  // B0-M1.3: entrada 280 ms (ENTRA06) + veu/blur 200 ms linear; em reduzido
  // posiciona caixa e veu de imediato e aplica fade de 120 ms.
  red = ajustes_animacoes_reduzidas();
  veuIni = movAtivo ? spVeuFator() : entrada;
  if (entrada <= 0.002f) gfx_modal_blur_invalidar();
  movAtivo = 1;
  movReduzido = red;
  movInicioMs = movClock;
  movTravaMs = red ? SP_MOV_REDUZIDO_MS : SP_MOV_ENTRA_MS;
  movPainel = (Faixa06){ entrada, 1.0f, movClock,
                         red ? SP_MOV_REDUZIDO_MS : SP_MOV_ENTRA_MS,
                         red ? LINEAR06 : ENTRA06 };
  if (red) movVeu = (Faixa06){ 1.0f, 1.0f, movClock, 0u, LINEAR06 };
  else movVeu = (Faixa06){ veuIni, 1.0f, movClock, SP_MOV_VEU_MS, LINEAR06 };
  // O INTERRUPTOR ABRE NO ESTADO, e nao deslizando ate ele. A resposta pode ter
  // sido reconciliada com o servidor (respondida em OUTRA TV) com o painel
  // fechado; sem isto a pessoa abriria o painel e veria a bola andar sozinha,
  // que le como "alguem acabou de mexer aqui".
  animSw = -1.0f;
  if (consentGrupo.ativo) {
    // A consulta temporária não altera a última aba nem marca avisos lidos.
    aba = SP_ABA_SOCIAL;
    trocaT = 1.f; trocaX = trocaXV = 0.0f;
    reconstruirSocial();
    return;
  }
  reconstruir();
  // AUDITORIA (tools/auditoria-release.sh): o smoke do Mac le esta linha.
  printf("[spainel] aberto: %d salvos (lista local %d)\n", nLinhas, salvos_n());
  fflush(stdout);
  reconstruirSocial();
  reconstruirAgenda();
  reconstruirSense();
  senseCompor(0);   /* D8: nova abertura escolhe a composicao */
  /* D1-01/D1-02 (rodada 21): a abertura e na ULTIMA aba usada; se ela foi
     desligada ou esta indisponivel, cai na primeira ligada; sem nenhuma,
     Salvos. A gravacao em trocarAba nao corre aqui porque a aba ja e a
     lembrada — nao ha troca de verdade numa abertura. */
  { int destino = (abaUltima >= 0 && abaLigada(abaUltima)) ? abaUltima : primeiraAba();
    if (destino != SP_ABA_SALVOS) {
      trocarAba(destino);
    }
    if (nVisiveis() == 0) foco = SP_FOCO_ABAS;
    else foco = 0;
    faixaExpandida = 0;
  }
}

void spainel_fechar(void) {
  int red = ajustes_animacoes_reduzidas();
  if (consentGrupo.ativo) {
    memset(&consentGrupo, 0, sizeof consentGrupo);
    consentGrupo.resposta = -1;
    alcProposto = REC_ALCANCE_NAO_PERGUNTADO;
  }
  if (aberto && aba == SP_ABA_AVISOS && avisosVisto) avisos_marcar_lidos();
  senseRespLimpar(1);
  pilPensa = pilSolta = 0;
  listaNovaFim();
  avisosCol = avisosConf = 0;
  pop = POP_NADA;
  aberto = 0;
  okDesde = 0;
  faixaExpandida = 0;
  movReduzido = red;
  if (movAtivo) {
    alvo06(&movPainel, movClock, 0.0f, red ? SP_MOV_REDUZIDO_MS : SP_MOV_SAI_MS,
           red ? LINEAR06 : SAI06);
    alvo06(&movVeu, movClock, 0.0f, red ? SP_MOV_REDUZIDO_MS : SP_MOV_SAI_MS,
           LINEAR06);
  }
}

// Altura ate o TOPO da linha `i`, contando o cabecalho de cada secao. Nao e
// `i * SP_PASSO`: o rotulo "Não começados" empurra tudo que vem depois dele, e
// sem contar esse empurrao a rolagem para a linha focada erra por 54px — o
// suficiente para o card focado ficar meio escondido atras do cabecalho.
static float topoDe(int i) {
  float y;
  if (aba == SP_ABA_SALVOS && nLinhas == 0) return i == 1 ? 273.0f + 56.0f + 28.0f : 273.0f;   /* D4-05: a pilula; D4-07: o cartao do Simkl */
  // A ABA SOCIAL SOMA LINHA A LINHA, e nao multiplica por um passo fixo: as
  // linhas dela tem quatro alturas diferentes. Era `i * SP_PASSO` enquanto
  // todas eram recomendacoes; com uma sugestao de 112px no meio, a multiplicacao
  // erraria a partir dali e a rolagem pararia o foco meio fora da janela.
  if (aba == SP_ABA_SOCIAL) {
    int k;
    i = socialIni(i);
    y = socialTopo();
    for (k = 0; k < i && k < nSocial; k++)
      y += socialAntes(k) + socialAlt(k) + SPS_GAP;
    return y + socialAntes(i);
  }
  if (aba == SP_ABA_SENSE) {
    int k, nl = senseNLinhas();
    y = 0.0f;
    for (k = 0; k < i && k < nl; k++) y += senseAntes(k) + senseAltLinha(k);
    return y + senseAntes(i);
  }
  if (aba == SP_ABA_AVISOS) return avDockY(i);
  if (aba == SP_ABA_ATIVIDADE) {
    int k;
    y = 0.0f;
    for (k = 0; k < i && k < nAtv; k++) y += atvAntes(k) + SPA_H + SPA_VAO;
    return y + atvAntes(i);
  }
  if (aba == SP_ABA_AGENDA) {
    int k;
    y = 0.0f;
    for (k = 0; k < i && k < nAg; k++) y += agAntes(k) + SPAG_H;
    if (i < nAg) return y + agAntes(i) + SPAG_DY;
    if (nAg == 0) return i == 0 ? 223.0f + SPAG_DY : 295.0f + SPAG_DY;   /* WTHCY */
    return y + 10.0f + SPAG_DY;
  }
  // Rotulo da primeira secao, sempre; mais o de "Não começados" para quem vem
  // depois dele. Com nCont == 0 nao existe segunda secao — a unica que aparece
  // e "Sua lista", e o segundo termo tem de ser zero para todo mundo.
  // Salvos: o lugar que montarLayout ja calculou (secoes, filas da grade).
  if (aba == SP_ABA_SALVOS && i == nLinhas && simklCartao()) return alturaConteudo + 24.0f;
  return (i >= 0 && i < nLinhas) ? linhas[i].ly : 0.0f;
}

// Uma linha de Salvos em foco, ou seja, algo que o OK longo pode segurar.
static int linhaSeguravel(void) {
  return aba == SP_ABA_SALVOS && foco >= 0 && foco < nLinhas;
}

// UMA LINHA DAS ABAS ATIVIDADE/AMIGOS que o OK longo segura: titulo do feed,
// recomendacao recebida ou amigo (dono, 03/10: "falta o menu contextual na
// aba activity e friends").
static int linhaSocialSeguravel(void) {
  if (aba == SP_ABA_ATIVIDADE) {
    const SvEvento *ev = foco >= 0 ? socialvis_evento(foco) : NULL;
    return ev && ev->imdb[0];
  }
  if (aba == SP_ABA_SOCIAL && foco >= 0 && foco < nSocial)
    return (social[foco].tipo == SPS_REC && social[foco].idx >= 0 && social[foco].idx < nRecs) ||
           (social[foco].tipo == SPS_AMIGO && social[foco].idx >= 0 && social[foco].idx < nCtts);
  return 0;
}

// O QUE AS EXTRAS DO MENU SOCIAL FAZEM. O menu (ctxmenu.c) so devolve o
// indice; a acao e a linha ficam guardadas aqui ate ele responder.
enum { SPX_ASSISTI = 1, SPX_RESPONDER, SPX_PERFIL, SPX_REMOVER,
       SPX_AV_DISPENSAR, SPX_AV_LEMBRETE, SPX_AV_TODOS };
static int      menuSxAcao[CTX_EXTRAS_MAX];
static RecItem  menuSxRec;
static char     menuSxPessoa[96], menuSxNome[64];
static char     menuAvId[72], menuAvImdb[24];

// SEGURAR OK NUMA LINHA DA ABA AVISOS (06/10, "muito alerta sem dispensar"):
// o mesmo menu das outras abas, so com as acoes do aviso — Dispensar, Remover
// lembrete (estreia com o lembrete ligado) e Dispensar todos. O toque curto
// continua abrindo o alvo, agora decidido na soltura. Dispensar tira a linha e
// grava a chave por perfil (avisodisp.h); o lembrete da serie so sai com
// "Remover lembrete", que tambem dispensa o aviso daquele episodio.
// Depois de dispensar: o foco fica na linha que tomou o lugar, na ultima, ou
// sobe para as abas quando a lista esvaziou.
static void focoAvisosValido(void) {
  int k = avisos_lista_linhas();
  if (foco < 0) return;
  if (k <= 0) foco = temAbas() ? SP_FOCO_ABAS : 0;
  else if (foco >= k) foco = k - 1;
}
static int linhaAvisoSeguravel(void) {
  return aba == SP_ABA_AVISOS && foco >= 0 && foco < avisos_lista_n();
}
// "T1 E1", ou so "T2" quando o evento e da temporada (D1-10).
static void atvEp(const SvEvento *e, char *dst, size_t tam) {
  dst[0] = 0;
  if (e->temporada > 0 && e->episodio > 0) snprintf(dst, tam, i18n("T%d E%d"), e->temporada, e->episodio);
  else if (e->temporada > 0) snprintf(dst, tam, i18n("T%d"), e->temporada);
}
// A ancora do menu do OK longo e a linha em foco; refeita a cada quadro para o
// menu acompanhar a lista que abre o vao ou rola (D5-08).
static void menuAncorar(void) {
  float h;
  if (aba == SP_ABA_AVISOS) h = avDockH(foco) - 8.0f - 122.0f * ctx_painel_t();
  else if (aba == SP_ABA_ATIVIDADE) h = SPA_H;
  else h = foco >= 0 && foco < nSocial ? socialAlt(foco) : 76.0f;
  ctx_painel_ancora((GfxRect){ SP_X + 32.0f, listaTopo() + SP_FOCO_AR - scrollY + topoDe(foco), 696.0f, h });
}
static void abrirMenuAvisos(void) {
  CatItem c;
  CtxExtra ex[CTX_EXTRAS_MAX];
  int n = 0;
  static const CtxExtra DISP = { "Dispensar", "aj_x", 0, NULL, NULL, NULL };
  static const CtxExtra LEMB = { "Remover lembrete", "aj_bell-off", 0, NULL, NULL, NULL };
  if (!linhaAvisoSeguravel()) return;
  memset(&c, 0, sizeof c);
  if (!avisos_lista_item(foco, menuAvId, sizeof menuAvId, c.titulo, sizeof c.titulo,
                         menuAvImdb, sizeof menuAvImdb)) return;
  // D5-08: "Remover lembrete" primeiro (foco), depois "Dispensar".
  if (menuAvImdb[0]) { menuSxAcao[n] = SPX_AV_LEMBRETE; ex[n++] = LEMB; }
  menuSxAcao[n] = SPX_AV_DISPENSAR; ex[n++] = DISP;
  { const AgItem *ag = menuAvImdb[0] ? agenda_registro(menuAvImdb) : NULL;   // o aviso traz o episodio; a legenda, a serie
    char leg[260];
    if (menuAvImdb[0]) snprintf(leg, sizeof leg, i18n("Lembrete de %s ativo"), ag && ag->titulo[0] ? ag->titulo : c.titulo);
    else snprintf(leg, sizeof leg, "%s", c.titulo);
    ctx_painel_titulo(leg, 1); }
  menuAncorar();
  ctx_abrir_social(&c, ex, n);
}

static void abrirMenuSocial(void) {
  CatItem c;
  CtxExtra ex[CTX_EXTRAS_MAX];
  int n = 0;
  static char perfilRot[120];
  CtxExtra PERFIL = { "Ver perfil", "aj_user", 0, NULL, NULL, NULL };
  // "Já assisti" TOMA O LUGAR de "Marcar como assistido": faz o historico da
  // conta e so depois marca a rec e abre o cartao (juntaAssistido, ctxmenu.h).
  static const CtxExtra ASSISTI = { "Já assisti", "check", 0, NULL, NULL, NULL, 1 };
  static const CtxExtra RESPONDER = { "Responder", "aj_users", 0, NULL, NULL, NULL };
  static const CtxExtra REMOVER = { "Remover amigo", "aj_x", 1, "Amigos",
    "Remover %s dos amigos?",
    "O vínculo é desfeito nos dois lados e as recomendações não lidas dessa pessoa somem." };
  if (!linhaSocialSeguravel()) return;
  memset(&c, 0, sizeof c);
  memset(&menuSxRec, 0, sizeof menuSxRec);
  menuSxPessoa[0] = menuSxNome[0] = 0;
  if (aba == SP_ABA_ATIVIDADE) {
    const SvEvento *ev = socialvis_evento(foco);
    snprintf(c.imdb, sizeof c.imdb, "%s", ev->imdb);
    snprintf(c.tipo, sizeof c.tipo, "%s", ev->tipo[0] ? ev->tipo : "movie");
    snprintf(c.titulo, sizeof c.titulo, "%s", ev->titulo);
    snprintf(c.poster, sizeof c.poster, "%s", ev->poster[0] ? ev->poster : ev->arte);
    if (ev->pessoaId[0]) {
      snprintf(menuSxPessoa, sizeof menuSxPessoa, "%s", ev->pessoaId);
      snprintf(perfilRot, sizeof perfilRot, i18n("Ver perfil de %s"), ev->pessoaNome);
      PERFIL.rot = perfilRot;
      menuSxAcao[n] = SPX_PERFIL; ex[n++] = PERFIL;
    }
  } else if (social[foco].tipo == SPS_REC) {
    const RecItem *r = &recs[social[foco].idx];
    menuSxRec = *r;
    snprintf(c.imdb, sizeof c.imdb, "%s", r->imdb);
    snprintf(c.tipo, sizeof c.tipo, "%s", r->tipo[0] ? r->tipo : "movie");
    snprintf(c.titulo, sizeof c.titulo, "%s", r->titulo);
    snprintf(c.poster, sizeof c.poster, "%s", r->poster);
    c.nota = r->nota;
    if (!recVista[social[foco].idx]) { menuSxAcao[n] = SPX_ASSISTI; ex[n++] = ASSISTI; }
    else if (!recResp[social[foco].idx].respondida) { menuSxAcao[n] = SPX_RESPONDER; ex[n++] = RESPONDER; }
    if (r->de[0]) {
      snprintf(menuSxPessoa, sizeof menuSxPessoa, "%s", r->de);
      menuSxAcao[n] = SPX_PERFIL; ex[n++] = PERFIL;
    }
    // O titulo aberto a partir daqui (toque) leva a origem.
    atividade_marcar_origem(r->id, r->imdb, r->deNome);
  } else {
    const RecContato *ct = &ctts[social[foco].idx];
    rec_nome_exibicao(c.titulo, sizeof c.titulo, ct->nome, ct->id);
    snprintf(c.poster, sizeof c.poster, "%s", ct->avatar);
    snprintf(menuSxPessoa, sizeof menuSxPessoa, "%s", ct->id);
    snprintf(menuSxNome, sizeof menuSxNome, "%s", c.titulo);
    menuSxAcao[n] = SPX_PERFIL; ex[n++] = PERFIL;
    menuSxAcao[n] = SPX_REMOVER; ex[n++] = REMOVER;
  }
  // A legenda e a frase da linha (D5-02/D5-03) ou o nome do amigo.
  { char leg[260] = "";
    if (aba == SP_ABA_ATIVIDADE) {
      const SvEvento *ev = socialvis_evento(foco);
      char ep[24];
      atvEp(ev, ep, sizeof ep);
      snprintf(leg, sizeof leg, "%s %s %s%s%s", ev->pessoaNome, i18n(socialvis_verbo(ev)), ev->titulo, ep[0] ? " \xc2\xb7 " : "", ep);
    } else snprintf(leg, sizeof leg, "%s", c.titulo);
    ctx_painel_titulo(leg, 0); }
  menuAncorar();
  ctx_abrir_social(&c, ex, n);
}

// A extra escolhida no menu social (por quadro, em spainel_atualizar).
static void extraSocial(int k) {
  if (k < 0 || k >= CTX_EXTRAS_MAX) return;
  switch (menuSxAcao[k]) {
    case SPX_ASSISTI:
      recresp_marcar_assistida(menuSxRec.id);
      recomenda_pedir_agora();
      reconstruirSocial();
      /* fall through: "se quiser, responder" — o mesmo cartao dos creditos */
    case SPX_RESPONDER:
      reacao_rec_abrir(menuSxRec.id, menuSxRec.imdb, menuSxRec.titulo, menuSxRec.tipo,
                       menuSxRec.poster, menuSxRec.deNome, SP_X + SP_W * 0.5f);
      break;
    case SPX_PERFIL:
      if (menuSxPessoa[0]) {
        snprintf(pedidoPerfil, sizeof pedidoPerfil, "%s", menuSxPessoa);
        temPedidoPerfil = 1;
        aberto = 0;
      }
      break;
    case SPX_REMOVER:
      if (menuSxPessoa[0]) { recomenda_remover_contato(menuSxPessoa); reconstruirSocial(); }
      if (foco >= nSocial) foco = nSocial > 0 ? nSocial - 1 : 0;
      break;
    case SPX_AV_LEMBRETE:
      // Desliga o lembrete (so se ainda ligado: alternar religaria) e cai no
      // dispensar: o aviso daquele episodio tambem sai.
      if (menuAvImdb[0] && agenda_lembrete(menuAvImdb) == 1) agenda_alternar_lembrete(menuAvImdb);
      /* fall through */
    case SPX_AV_DISPENSAR:
      if (menuAvId[0]) avisos_dispensar(menuAvId);
      focoAvisosValido();
      break;
    case SPX_AV_TODOS:
      avisos_dispensar_todos();
      focoAvisosValido();
      break;
    default: break;
  }
}

// D2-05: o OK longo (e a tecla Menu) no titulo salvo expande o cartao no menu
// vertical do ctxmenu. A linha vira um CatItem com o que o painel sabe dela; o
// menu troca pela copia do catalogo quando ela existe.
static void abrirMenuModo(void) {
  CatItem c;
  const SPLinha *l;
  if (aba == SP_ABA_ATIVIDADE || aba == SP_ABA_SOCIAL) { abrirMenuSocial(); return; }
  if (aba == SP_ABA_AVISOS) { abrirMenuAvisos(); return; }
  if (!linhaSeguravel()) return;
  l = &linhas[foco];
  memset(&c, 0, sizeof c);
  snprintf(c.imdb, sizeof c.imdb, "%s", l->id);
  snprintf(c.tipo, sizeof c.tipo, "%s", l->serie ? "series" : "movie");
  snprintf(c.titulo, sizeof c.titulo, "%s", l->titulo);
  snprintf(c.poster, sizeof c.poster, "%s", l->poster);
  snprintf(c.meta, sizeof c.meta, "%s", l->meta);
  c.nota = l->nota;
  c.progresso = l->progresso;
  c.temporada = l->temporada;
  c.episodio = l->episodio;
  c.restanteMin = l->restanteMin;
  snprintf(menuId, sizeof menuId, "%s", l->id);
  // O seguinte, ou o anterior quando a linha e a ultima: para onde o foco vai
  // se o titulo sair da lista.
  menuProximo[0] = 0;
  if (foco + 1 < nLinhas) snprintf(menuProximo, sizeof menuProximo, "%s", linhas[foco + 1].id);
  else if (foco > 0) snprintf(menuProximo, sizeof menuProximo, "%s", linhas[foco - 1].id);
  ctx_inline_pedir(1);
  ctx_abrir_salvo(&c);
}

/* A recomendacao (AV_REC) pede o Salvos POR NOME. Com o painel aberto,
   "abrir o Salvos" e trocar de aba aqui mesmo — o mesmo contrato do pedido
   de amizade (retorno 2: o painel fica aberto, so troca de aba). Fechar e
   deixar a reabertura generica cair na aba lembrada (D1-01) devolvia a
   pessoa para a propria aba de Avisos: o ato pedia Salvos e nunca chegava
   la. Devolve 1 quando a entrega aconteceu aqui (e o hospedeiro NAO fecha).
   Fora do painel (central), quem nomeia o destino no reabrir e o app.c. */
static int avisosEntregaSalvosInplace(void) {
  if (avisos_pediu_espiar() != AVISOS_ABRIR_SALVOS) return 0;
  if (!temAbas() || !abaExiste(SP_ABA_SALVOS)) return 0;
  avisos_pediu();   // consome aqui: entregue, sem repassar a reabertura generica
  reconstruir();    // a recomendacao pode ter chegado com o painel ja aberto
  trocarAba(SP_ABA_SALVOS);
  foco = nVisiveis() > 0 ? 0 : SP_FOCO_ABAS;
  return 1;
}
// O toque curto de sempre: entrega o IMDb e fecha, app.c abre o titulo.
static void okSocial(void);
static void abrirLinha(void) {
  if (aba == SP_ABA_SALVOS && simklCartao() && foco == simklIdx()) { temPedidoSimkl = 1; aberto = 0; return; }
  if (aba == SP_ABA_SALVOS && nLinhas == 0) { temPedidoExplorar = 1; aberto = 0; return; }
  if (aba == SP_ABA_ATIVIDADE || aba == SP_ABA_SOCIAL) { okSocial(); return; }
  if (aba == SP_ABA_AVISOS) { if (avisos_lista_ok(foco) == 1 && !avisosEntregaSalvosInplace()) spainel_fechar(); return; }
  if (foco >= 0 && foco < nLinhas) {
    snprintf(pedido, sizeof pedido, "%s", linhas[foco].id);
    temPedido = 1;
    aberto = 0;
  }
}

// O TOQUE CURTO nas abas Atividade e Amigos: o que o KEYDOWN fazia antes de
// essas linhas ganharem o menu do OK longo (agora decidido na soltura).
static void okSocial(void) {
  if (aba == SP_ABA_ATIVIDADE) {
    const SvEvento *ev = nAtv > 0 ? socialvis_evento(foco) : NULL;
    if (nAtv == 0) { pessoas_abrir(); return; }
    if (ev && ev->imdb[0]) {
      snprintf(pedido, sizeof pedido, "%s", ev->imdb);
      temPedido = 1;
      aberto = 0;
    }
    return;
  }
  if (aba == SP_ABA_SOCIAL) {
    if (foco < 0 || foco >= nSocial) return;
    switch (social[foco].tipo) {
      case SPS_JUNTOS:
        if (juntos_reentrar()) spainel_fechar();
        return;
      case SPS_JUNTOS_X:
        juntos_banner_dispensar();
        reconstruirSocial();
        foco = 0;
        return;
      case SPS_CONSENT_NAO:
      case SPS_CONSENT_SIM:
        if (consentGrupo.ativo) {
          consentGrupo.proposta = social[foco].tipo == SPS_CONSENT_SIM ? REC_APARECER_SIM : REC_APARECER_NAO;
          if (consentGrupo.alcance != REC_ALCANCE_NAO_PERGUNTADO) {
            confirmarConsentimentoGrupo();
            return;
          }
        } else recomenda_responder_aparecer(social[foco].tipo == SPS_CONSENT_SIM);
        reconstruirSocial();
        // A LISTA COMECA DO TOPO depois da resposta. Manter o foco na linha 1
        // deixaria o dedo em cima de uma sugestao que a pessoa nem viu
        // aparecer, e o proximo OK a adicionaria como contato.
        foco = 0;
        scrollY = 0.0f; velY = 0.0f;
        memset(animFoco, 0, sizeof animFoco);
        if (!consentGrupo.ativo) recomenda_marcar_vistas();
        return;
      case SPS_SUG:
        // UMA ACAO, como o pedido pediu: o OK vincula. O servidor recalcula
        // as sugestoes antes de aceitar, entao um id que ja nao esta na lista
        // (a pessoa revogou entre a tela e o OK) volta recusado.
        if (social[foco].idx >= 0 && social[foco].idx < nSugs)
          recomenda_adicionar_sugerido(sugs[social[foco].idx].id);
        reconstruirSocial();
        if (foco >= nSocial) foco = nSocial > 0 ? nSocial - 1 : 0;
        return;
      case SPS_MAIS:
        trocaCorpo();
        sugAberto = 1;
        reconstruirSocial();
        if (foco >= nSocial) foco = nSocial > 0 ? nSocial - 1 : 0;
        return;
      case SPS_PEDIDO:
        // UM OK RESPONDE. O pedido sai da lista na hora; se o fio social
        // estiver ocupado (outra operacao em voo), nada e marcado e o OK
        // pode ser repetido.
        if (social[foco].idx >= 0 && social[foco].idx < nPeds) {
          const RecPessoa *p = &peds[social[foco].idx];
          int ok = pedCol ? recomenda_recusar(p->pub) : recomenda_aceitar(p->pub);
          if (ok) {
            if (nPedFeito == REC_PEDIDOS_MAX) {
              memmove(pedFeito[0], pedFeito[1], sizeof pedFeito[0] * (REC_PEDIDOS_MAX - 1));
              nPedFeito--;
            }
            snprintf(pedFeito[nPedFeito++], sizeof pedFeito[0], "%s", p->pub);
            printf("[amigos] pedido %s na aba Amigos\n", pedCol ? "recusado" : "aceito");
            pedCol = 0;
            reconstruirSocial();
            if (foco >= nSocial) foco = nSocial > 0 ? nSocial - 1 : 0;
          }
        }
        return;
      case SPS_ADICIONAR:
      case SPS_ENCONTRAR:
        // D6-05: a pagina de adicionar mora na propria Dock. A busca em si abre
        // por cima dela e Voltar devolve o foco aqui.
        if (telefoneui_ativo()) { pessoas_abrir(); return; }
        trocaCorpo();
        addAberto = 1; addFoco = AD_CAMPO;
        memset(animAdd, 0, sizeof animAdd);
        animAdd[AD_CAMPO] = 1.0f;
        return;
      case SPS_REC_MAIS:
        trocaCorpo();
        recAberto = 1;
        reconstruirSocial();
        return;
      case SPS_JUNTOS_CODIGO:
        spainel_fechar();
        if (juntos_ativo()) {
          if (juntos_no_player()) juntosui_sala_abriu();
          else juntos_reentrar();
        } else {
          juntosui_abrir_codigo();
        }
        return;
      case SPS_GRUPO_ESCOLHER:
        spainel_fechar();
        temPedidoGrupo = 1;
        return;
      case SPS_AMIGO:
        // O PERFIL DO AMIGO (amigoperfil.h). app.c abre e o painel fecha.
        if (social[foco].idx >= 0 && social[foco].idx < nCtts) {
          snprintf(pedidoPerfil, sizeof pedidoPerfil, "%s", ctts[social[foco].idx].id);
          temPedidoPerfil = 1;
          aberto = 0;
        }
        return;
#if SP_V2
      case SPS_ALC_0:
      case SPS_ALC_1:
      case SPS_ALC_2:
        alcProposto = social[foco].tipo - SPS_ALC_0;
        if (painelAmigos()) { foco = nSocial - 1; return; }
        /* fall through */
      case SPS_ALC_OK:
        // Só a confirmação explícita grava o nível. Chegar a Concluir
        // pelas setas sem escolher nada devolve o foco a Ninguém.
        if (alcProposto == REC_ALCANCE_NAO_PERGUNTADO) { foco = 0; return; }
        if (consentGrupo.ativo) { confirmarConsentimentoGrupo(); return; }
        recomenda_responder_alcance(alcProposto);
        alcProposto = REC_ALCANCE_NAO_PERGUNTADO;
        escolhendoAlcance = 0;
        reconstruirSocial();
        foco = 0;
        scrollY = 0.0f; velY = 0.0f;
        memset(animFoco, 0, sizeof animFoco);
        return;
      case SPS_VISIVEL:
        popDoChip = 1;
        popAbrir(POP_ALCANCE);
        return;
      case SPS_ALCANCE: {
        // OS TRES SEGMENTOS (06/10): OK confirma o que o cursor marca. Sem
        // cursor (OK direto), ele so acende no valor de agora — trocar de
        // nivel continua sendo escolher lendo a frase, nao um OK que gira.
        int n = recomenda_alcance();
        if (alcCol < 0) { alcCol = (n >= 0 && n <= 2) ? n : 0; return; }
        if (alcCol != n) {
          recomenda_responder_alcance(alcCol);
          printf("[amigos] quem ve: %d\n", alcCol);
        }
        return; }
      case SPS_IDENT: {
        // UNIR E UM OK; SEPARAR SAO DOIS. Separar nao desfaz o que ja foi
        // fundido (o contrato diz) e e a direcao que da trabalho de voltar.
        int sit = recomenda_identidade_situacao();
        if (recomenda_identidade_op() == REC_IDENT_OP_INDO) return;
        if (sit == REC_IDENT_UNIDA) {
          if (identConfirma != SPS_IDENT + 1) { identConfirma = SPS_IDENT + 1; return; }
          identConfirma = 0; identSeparando = 1;
          recomenda_identidade_separar();
        } else if (sit == REC_IDENT_PODE_UNIR) {
          identSeparando = 0;
          recomenda_identidade_unir();
        } else recomenda_identidade_op_limpar();
        reconstruirSocial();
        return; }
      case SPS_SIMKL: {
        // O token e o do Simkl em Ajustes: nunca e pedido de novo aqui.
        int op = recomenda_identidade_op_de(REC_IDENT_SIMKL), e;
        if (op == REC_IDENT_OP_INDO) return;
        if (op == REC_IDENT_OP_CONFLITO || op == REC_IDENT_OP_RECUSADO || op == REC_IDENT_OP_SEM_SERVICO) {
          recomenda_identidade_op_limpar_de(REC_IDENT_SIMKL);
          reconstruirSocial();
          return;
        }
        recomenda_identidade_op_limpar_de(REC_IDENT_SIMKL);
        e = recomenda_identidade_estado(REC_IDENT_SIMKL);
        if (e == REC_IDENT_E_LIGADO) {
          if (identConfirma != SPS_SIMKL + 1) { identConfirma = SPS_SIMKL + 1; return; }
          identConfirma = 0; identSeparando = 1;
          recomenda_identidade_simkl_separar();
        } else if (e == REC_IDENT_E_PODE) {
          identSeparando = 0;
          recomenda_identidade_simkl_unir();
        }
        reconstruirSocial();
        return; }
      case SPS_LETTERBOXD: {
        int op = recomenda_identidade_op_de(REC_IDENT_LETTERBOXD), e;
        if (op == REC_IDENT_OP_INDO) return;
        if (op == REC_IDENT_OP_CONFLITO || op == REC_IDENT_OP_RECUSADO) {
          recomenda_identidade_op_limpar_de(REC_IDENT_LETTERBOXD);
          reconstruirSocial();
          return;
        }
        recomenda_identidade_op_limpar_de(REC_IDENT_LETTERBOXD);
        e = recomenda_identidade_estado(REC_IDENT_LETTERBOXD);
        if (e == REC_IDENT_E_LIGADO) {
          if (identConfirma != SPS_LETTERBOXD + 1) { identConfirma = SPS_LETTERBOXD + 1; return; }
          identConfirma = 0; identSeparando = 1;
          recomenda_identidade_letterboxd_separar();
          reconstruirSocial();
        } else if (e == REC_IDENT_E_PODE) {
          identSeparando = 0;
          tecladoPara = TK_LETTERBOXD;
          teclado_abrir_com("Seu usuário no Letterboxd",
                            "Só você vê. O servidor não confere se é seu.",
                            30, "abcdefghijklmnopqrstuvwxyz0123456789_", "");
        }
        return; }
      case SPS_NOME:
        tecladoPara = TK_NOME_SOCIAL;
        teclado_abrir_com("Como você aparece",
                          "Seu nome para os amigos. Vazio usa o nome do perfil.",
                          32, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 -'", recomenda_minha_exibicao());
        teclado_aceitar_utf8(1);
        teclado_permitir_vazio(1);
        return;
#else
      case SPS_ALC_0: case SPS_ALC_1: case SPS_ALC_2: case SPS_ALC_OK: case SPS_ALCANCE: case SPS_NOME: case SPS_IDENT:
      case SPS_SIMKL: case SPS_LETTERBOXD:
        return;
#endif
      case SPS_APARECER:
        // MUDAR DE IDEIA CUSTA UM OK, nos dois sentidos. Sem confirmacao de
        // proposito: desligar e a direcao segura, e pedir "tem certeza?" para
        // sair de uma lista e o padrao que faz as pessoas desistirem de sair.
        recomenda_responder_aparecer(recomenda_aparecer() != REC_APARECER_SIM);
        reconstruirSocial();
        return;
      default:
        // A ACAO QUE IMPORTA E ABRIR O TITULO, e o contrato para isso ja
        // existe: o painel entrega o IMDb e app.c resolve. Ele nao conhece
        // detail.c nem a descoberta, exatamente como antes.
        if (social[foco].idx >= 0 && social[foco].idx < nRecs) {
          snprintf(pedido, sizeof pedido, "%s", recs[social[foco].idx].imdb);
          atividade_marcar_origem(recs[social[foco].idx].id, recs[social[foco].idx].imdb,
                                  recs[social[foco].idx].deNome);
          temPedido = 1;
          aberto = 0;
        }
        return;
    }
  }
}

static int teclaOk(SDL_Keycode k) {
  return k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE;
}

// --- EDITAR ABAS -----------------------------------------------------------
//
// Uma linha por aba que existe agora (a social fora do ar nem aparece), na
// ordem da faixa. Tres botoes por linha: ligar/desligar (o olho), subir e
// descer; ← → andam entre eles e OK age. Uma aba tem de ficar ligada, sempre:
// o olho da ultima nao desliga. Cada mudanca ja grava (por perfil).
static int editIds(int *ids) {
  int i, n = 0;
  for (i = 0; i < SP_ABA_N; i++) if (abaExiste(abaOrdem[i])) ids[n++] = abaOrdem[i];
  return n;
}
static int nLigadas(void) {
  int i, n = 0;
  for (i = 0; i < SP_ABA_N; i++) if (abaLigada(i)) n++;
  return n;
}
static void abrirEditar(void) {
  trocaIniciar(1);
  editando = 1; editLin = 0; editCol = 0; editLapis = 0; editMovAba = -1;
  { int ids[SP_ABA_N], n = editIds(ids);
    memset(editAnim, 0, sizeof editAnim);
    for (int i = 0; i < n; i++) editLugar[ids[i]] = (float)i;
    if (n > 0) editAnim[ids[0]][0] = 1.0f; }
#ifdef NV_TOUCH_UI
  toquerol_limpar(&toqueEditar); toqueEditarOffset = 0;
#endif
}
static float conteudoAltura(void) {
  if (editando) {
    int ids[SP_ABA_N], n = editIds(ids);
    return 6.0f + (float)n * 68.0f + 18.0f + NV_CTRL_H;
  }
  if (aba == SP_ABA_SALVOS) {
    float h;
    if (nLinhas <= 0) return 320.0f;
    h = alturaConteudo;
    if (expIdx() >= 0) h += sorg_estilo() == SORG_ESTILO_LISTA ? expExtra() : expExtraBloco();
    return h;
  }
  if (aba == SP_ABA_ATIVIDADE) {
    if (nAtv <= 0) return 140.0f;
    return topoDe(nAtv - 1) + SPA_H;
  }
  if (aba == SP_ABA_SOCIAL) {
    if (nSocial <= 0) return 140.0f;
    {
      int last = nSocial - 1;
      float h = topoDe(last);
      float aLast = spsConta(social[last].tipo) ? SPS_H_CONTAS : socialAlt(last);
      return h + aLast;
    }
  }
  if (aba == SP_ABA_AVISOS) {
    int n = avisos_lista_linhas();
    if (n <= 0) return 120.0f;
    return avDockY(n);
  }
  if (aba == SP_ABA_AGENDA) {
    return topoDe(nAg) + SPS_H_ACAO;
  }
  if (aba == SP_ABA_SENSE) {
    int nl = senseNLinhas();
    if (nl <= 0) return 200.0f;
    return topoDe(nl - 1) + senseAltLinha(nl - 1);
  }
  return 240.0f;
}


static float painelAltura(void) {
  float topo = editando ? (SP_LISTA_Y + SP_FOCO_AR) : (listaTopo() + SP_FOCO_AR);
  float h = (topo - SP_Y) + conteudoAltura() + SP_FOCO_AR + SP_PAD_BASE;
  if (h < SP_H_MIN) h = SP_H_MIN;
  if (h > SP_H_MAX) h = SP_H_MAX;
  return h;
}

static float spPainelDx(void) {
  if (deIlha) return 0.0f;
  if (painelAmigos()) return movReduzido ? 0.f : -(1.f - entrada) * SP_MOV_DESLIZE_PX;
  if (movAtivo) return movReduzido ? 0.0f : (1.0f - entrada) * SP_MOV_DESLIZE_PX;
  return (1.0f - entrada) * (NV_TELA_W - SP_X);
}

static void fecharEditar(void) {
  trocaIniciar(-1);
  editando = 0;
  // D1-05: o 1o Voltar salva e deixa a faixa expandida com o foco no lapis; o
  // 2o recolhe e leva o foco ao 1o alvo do conteudo; o 3o fecha a Dock.
  foco = SP_FOCO_ABAS; editLapis = 1; focoTitulo = 0; focoOrigem = 0; faixaExpandida = 1;
  // Se a aba aberta foi desligada, a faixa vai para uma que sobrou.
  if (!abaLigada(aba) && algumaLigada()) trocarAba(primeiraAba());
  editLapis = 1;
  scrollY = 0.0f; velY = 0.0f;
}
static void editarAtivar(void) {
  int ids[SP_ABA_N], n = editIds(ids);
    int id;
    if (editLin >= n) editLin = n - 1;
    if (editLin < 0) return;
    id = ids[editLin];
    if (editCol == 0) {
      if (abaLiga[id] && nLigadas() <= 1) return;   // a ultima fica
      abaLiga[id] = !abaLiga[id];
      abasGravar();
    } else {
      int viz = editLin + (editCol == 1 ? -1 : 1);
      if (viz >= 0 && viz < n) {
        int pa = abaPos(id), pb = abaPos(ids[viz]), t = abaOrdem[pa];
        abaOrdem[pa] = abaOrdem[pb]; abaOrdem[pb] = t;
        editMovAba = id; editMovDir = viz < editLin ? -1 : 1;
        editLin = viz;
        abasGravar();
      }
    }
}
static void editarTecla(SDL_Keycode k) {
  int ids[SP_ABA_N], n = editIds(ids);
  if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE || k == SDLK_DELETE) {
    fecharEditar(); return;
  }
  // Cima/Baixo escolhem a aba (mesma coluna); Esq/Dir andam entre olho,
  // Subir e Descer. Sem linha "Concluir": o Voltar salva (D1 hTwh0).
  if (k == SDLK_UP) { if (editLin > 0) { editLin--; editMovAba = -1; } return; }
  if (k == SDLK_DOWN) { if (editLin < n - 1) { editLin++; editMovAba = -1; } return; }
  if (k == SDLK_LEFT) { if (editCol > 0) editCol--; return; }
  if (k == SDLK_RIGHT) { if (editCol < 2) editCol++; return; }
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) editarAtivar();
}

// Troca de aba pelas setas com o foco NA LISTA: o foco cai no mesmo indice da
// aba nova se ele existe, senao no primeiro item (trocarAba o poe nas abas).
static void trocarAbaDaLista(int d) {
  int antes = foco, nova = proximaAba(aba, d);
  trocarAba(nova);
  faixaExpandida = 0;
  if (aba == nova && nVisiveis() > 0) foco = antes < nVisiveis() ? antes : 0;
}
// ← e → na ponta de uma fileira passam de aba, em qualquer aba (dono, 28/12/2026).
// So com um aperto novo: segurar a tecla corre a fileira e para na ponta.
static int spRepete;
static void abaPelaBorda(int d) {
  if (foco < 0 || spRepete || !temAbas() || ctx_aberto() || proximaAba(aba, d) == aba) { focoPontaX(d); return; }
  acaoCol = pedCol = senseCampoCol = 0; alcCol = -1; okDesde = 0;
  trocarAbaDaLista(d);
}
static int focoEmConsentimento(void) {
  if (!aberto || aba != SP_ABA_SOCIAL || editando || pop ||
      tecladoPara || foco < 0 || foco >= nSocial) return 0;
  int tipo = social[foco].tipo;
  return tipo == SPS_CONSENT_NAO || tipo == SPS_CONSENT_SIM ||
         (tipo >= SPS_ALC_0 && tipo <= SPS_ALC_2) || tipo == SPS_ALC_OK;
}

// Fora da pergunta e da passagem para Grupo, o OK de outras telas
// continua chegando inteiro aos respectivos gestos longos.
int spainel_gesto(const SDL_Event *e) {
  if (!e) return 0;
  int retido = okgesto_filtrar(&okEntradaSocial, e, 0, 0);
  int acao = okgesto_filtrar(&okAcaoSocial, e, -1, 0);
  if (okgesto_perdeu_foco(e) && focoEmConsentimento()) okBloqAteSoltar = 0;
  return e->type == SDL_KEYDOWN && (acao || (retido && focoEmConsentimento()));
}

// Que acao a linha em foco oferece: 1 = lembrete (Agenda), 2 = assistir junto (Amigos), 0 = nenhuma.
static int linhaAcao(void) {
  if (foco < 0) return 0;
  if (aba == SP_ABA_AGENDA && foco < nAg) return agendaui_dock_sino(agItem(agIdx[foco])) ? 1 : 0;
  if (aba == SP_ABA_SOCIAL && foco < nSocial && social[foco].tipo == SPS_AMIGO && social[foco].idx >= 0 && social[foco].idx < nCtts &&
      cttSv[social[foco].idx] >= 0) {
    const SvAmigo *am = socialvis_amigo(cttSv[social[foco].idx]);
    return am && am->agora && am->nTit > 0 ? 2 : 0;
  }
  return 0;
}
static void acaoLinhaOk(void) {
  switch (linhaAcao()) {
    case 1: {
      const AgItem *it = agItem(agIdx[foco]);
      char id[24];
      if (!it || !it->imdb[0]) return;
      snprintf(id, sizeof id, "%s", it->imdb);
      agenda_alternar_lembrete(id);
      reconstruirAgenda();
      agSinoEm = SDL_GetTicks();
      for (int i = 0; i < nAg; i++) { const AgItem *k = agItem(agIdx[i]); if (i == foco && k && !strcmp(k->imdb, id)) return; }
      for (int i = 0; i < nAg; i++) { const AgItem *k = agItem(agIdx[i]); if (k && !strcmp(k->imdb, id)) { foco = i; break; } }
      if (foco >= nVisiveis()) foco = nVisiveis() - 1;
      return; }
    case 2:
      snprintf(pedidoJuntos, sizeof pedidoJuntos, "%s", ctts[social[foco].idx].id);
      temPedidoJuntos = 1;
      aberto = 0;
      return;
    default: acaoCol = 0;
  }
}
static void spainel_evento_interno(const SDL_Event *e) {
  if (!e) return;
  if (e->type == SDL_KEYDOWN) spTeclaEm = SDL_GetTicks();
  if (e->type != SDL_KEYDOWN) spainel_gesto(e);
#ifdef NV_TOUCH_UI
  if (toquerol_navegacao(e)) { toquerol_limpar(&toquePainel); toquerol_limpar(&toquePop); toquerol_limpar(&toqueEditar); }
#endif
  SDL_Keycode k;
  int ehBack;
  if (!aberto) return;
  // O CARTAO "O QUE ACHOU?" de uma rec ("Ja assisti") e modal sobre o painel,
  // com o teclado dele por cima.
  if (reacao_painel_aberta()) { reacao_evento(e, 0); return; }
  // O teclado e a escolha aberta ficam POR CIMA da lista: a tecla e deles.
  if (teclado_aberto()) { teclado_evento(e); return; }
  if (pop) { popEvento(e); return; }
  if (e->type == SDL_KEYDOWN &&
      okgesto_filtrar(&okAcaoSocial, e, focoEmConsentimento() ? 0 : -1, 0)) return;
  // A SOLTURA DO OK numa linha de Salvos: curto abre o titulo, longo abre o
  // menu (se spainel_atualizar ainda nao o abriu no limiar — um quadro lento
  // ou um teste sem quadro). Soltura sem o KEYDOWN daqui nao e clique: e o OK
  // que fechou o menu do cartaz, ou o que abriu o painel por outra porta.
  if (e->type == SDL_KEYUP) {
    if (teclaOk(e->key.keysym.sym)) {
      if (okBloqAteSoltar) {
        okBloqAteSoltar = 0;
        okDesde = 0;
        return;
      }
      if (spEntradaTravada()) {
        okDesde = 0;
        return;
      }
      if (okDesde) {
        Uint32 dur = ponteiro_ok_longo() ? NV_HOLD_MS : SDL_GetTicks() - okDesde;
        okDesde = 0;
        if (dur >= NV_HOLD_MS) { abrirMenuModo(); ctx_ok_solto(); }
        else abrirLinha();
      }
    }
    return;
  }
  if (e->type == SDL_TEXTINPUT && aba == SP_ABA_SENSE && (foco == 0 || foco == SP_FOCO_ABAS)) {
    size_t u = strlen(senseFrase), add = strlen(e->text.text);
    if (u + add + 1 < sizeof senseFrase) { memcpy(senseFrase + u, e->text.text, add + 1); }
    foco = 0; senseFraseVoltou = 0;
    return;
  }
  if (e->type != SDL_KEYDOWN) return;
  spRepete = e->key.repeat != 0;
  /* D8-07: com frase no campo focado, Apagar edita (Voltar e Esc continuam saindo) */
  if (aba == SP_ABA_SENSE && foco == 0 && senseFrase[0] &&
      (e->key.keysym.sym == SDLK_BACKSPACE || e->key.keysym.sym == SDLK_DELETE)) { senseApagarUltimo(); return; }
  k = e->key.keysym.sym;
  ehBack = (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE ||
            k == SDLK_DELETE || e->key.keysym.scancode == NV_SCANCODE_BACK);
  // B0-M1.3: Back no meio da abertura reverte limpo de imediato; demais teclas
  // ficam travadas ate 280 ms (normal) / 120 ms (reduzido), bloqueando OK retido.
  if (spEntradaTravada()) {
    if (ehBack) { spainel_fechar(); return; }
    if (teclaOk(k)) okBloqAteSoltar = 1;
    return;
  }
  if (editando) { editarTecla(k); return; }
  if (consentGrupo.ativo && (ehBack || !consentimentoGrupoAtual())) {
    spainel_fechar();
    return;
  }
  if (ehBack && painelAmigos() && perguntandoAlcance() && alcProposto != REC_ALCANCE_NAO_PERGUNTADO) {
    foco = alcProposto;
    alcProposto = REC_ALCANCE_NAO_PERGUNTADO;
    return;
  }
  if (catForm) { catFormTecla(k, ehBack, e->key.repeat); return; }
  if (addAberto) { addTecla(k, ehBack, e->key.repeat); return; }
  if (gerCats) {
    int n = sorg_n_categorias();
    if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE || k == SDLK_DELETE ||
        e->key.keysym.scancode == NV_SCANCODE_BACK) {
      trocaCorpo();
      gerCats = 0; foco = SP_FOCO_BARRA; barraFoco = SPB_CATEG; return;   /* volta ao chip Categorias */
    }
    if (k == SDLK_UP) { if (gerLin > 0) gerLin--; return; }
    if (k == SDLK_DOWN) { if (gerLin < n) gerLin++; if (gerLin >= n) gerCol = 0; return; }
    if (k == SDLK_LEFT) { gerCol = 0; return; }
    if (k == SDLK_RIGHT) { if (gerLin < n) gerCol = 1; return; }
    if (teclaOk(k) && !e->key.repeat) {
      if (gerLin >= n) { tecladoNome(TK_CRIAR, NULL); return; }
      popCat = sorg_categoria_id(gerLin);
      if (gerCol == 0) tecladoNome(TK_RENOMEAR, sorg_categoria_nome_id(popCat));
      else popAbrir(POP_EXCLUIR);
    }
    return;
  }
  if (agMes) {                                                    /* D7-02 */
    if (ehBack) { agMesFechar(); return; }
    if (k == SDLK_UP) { if (agMesLin > 0) agMesLin--; return; }
    if (k == SDLK_DOWN) { if (agMesLin < 1 + nAgMes) agMesLin++; return; }
    if (k == SDLK_LEFT) { if (agMesLin == 1 && agMesChip > 0) agMesChip--; return; }
    if (k == SDLK_RIGHT) { if (agMesLin == 1 && agMesChip < 2) agMesChip++; return; }
    if (teclaOk(k) && !e->key.repeat) agMesOk();
    return;
  }
  // Qualquer outra tecla no meio desfaz o gesto, como na home (observarHold).
  if (!teclaOk(k)) okDesde = 0;
  else if (okBloqAteSoltar && !focoEmConsentimento()) return;
  // Voltar desfaz uma camada por vez: confirmacao de aviso, recorte da Saude,
  // motivos do Sense, faixa de abas e so entao a Dock.
  if (aba == SP_ABA_AVISOS && avisosConf && ehBack) { avisosConf = 0; return; }   /* D5-07 */
  if (aba == SP_ABA_SENSE && senseChip == SPSENSE_CH_SAUDE && foco >= 0 && ehBack) {
    /* D8-05: Voltar sai da Saude para os filtros (Para agora) */
    senseSelecionarChip(SPSENSE_CH_AGORA);
    senseChipCol = 1;
    foco = senseRowChips();
    return;
  }
  if (aba == SP_ABA_SENSE && respEst && ehBack) {
    if (pcVoltar()) return;
    // Voltar desfaz uma camada: os motivos, depois a resposta (o pedido volta ao
    // campo), e so entao a Dock.
    if (respWhy) { respWhy = 0; respCol = 1; respT = SDL_GetTicks(); return; }
    senseRespLimpar(1);
    foco = 0;
    return;
  }
  if (aba == SP_ABA_SENSE && senseRec && ehBack) { senseRec = 0; foco = 0; senseCampoCol = 1; trocaCorpo(); return; }   /* D8-20 */
  if (aba == SP_ABA_SENSE && senseRecusa && ehBack) { senseRecusa = 0; senseWhyT = SDL_GetTicks(); senseContCol = 3; return; }   /* D8-21 */
  if (senseWhy && ehBack) {
    /* D8-16: Voltar recolhe os motivos antes de fechar a Dock; foco em Por que este? */
    senseMotivos(0); senseContCol = 1; return;
  }
  if (ehBack && acharModo() && foco != SP_FOCO_ABAS) { acharLigar(0); return; }   /* D2-07 */
  if (ehBack) {
    // D1: Voltar com a faixa expandida RECOLHE e devolve o foco a origem;
    // so com a faixa recolhida ele fecha a Dock. Aba sem linha e sem barra
    // (Avisos vazio) nao tem origem: ali Voltar fecha, ou o foco ficaria preso.
    if ((faixaExpandida || (temAbas() && foco == SP_FOCO_ABAS)) && (nVisiveis() > 0 || temBarra())) {
      faixaExpandida = 0; editLapis = 0; focoTitulo = 0;
      if (nVisiveis() > 0) foco = 0;
      else { foco = SP_FOCO_BARRA; if (barraFoco >= nChips()) barraFoco = 0; }
      return;
    }
    spainel_fechar(); return;
  }
  if (k == SDLK_MENU || k == SDLK_APPLICATION) {
    if (!e->key.repeat && (linhaSeguravel() || linhaSocialSeguravel() || linhaAvisoSeguravel())) {
      okDesde = 0;
      abrirMenuModo(); ctx_ok_solto();
    }
    return;
  }
  // ESQUERDA NA LINHA DE ABAS NAO FECHA SE HA PARA ONDE IR. Fora dela, e fora
  // da primeira aba, ela continua sendo "sair pela borda" — o gesto que
  // perfil.c ja tinha nesta posicao.
  // D5-07: com a confirmacao aberta, Esq/Dir escolhem, OK decide e Voltar
  // cancela; o resto nao anda.
  if (aba == SP_ABA_AVISOS && avisosConf) {
    if (k == SDLK_LEFT) avisosConf = 1;
    else if (k == SDLK_RIGHT) avisosConf = 2;
    else if (teclaOk(k) && !e->key.repeat) {
      if (avisosConf == 2) { avisos_dispensar_todos(); avisosConf = 0; foco = temAbas() ? SP_FOCO_ABAS : 0; }
      else avisosConf = 0;
    } else if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE || e->key.keysym.scancode == NV_SCANCODE_BACK)
      avisosConf = 0;
    return;
  }
  if (aba == SP_ABA_AVISOS && foco == avisos_lista_n() && avisos_lista_n() > 0 && teclaOk(k) && !e->key.repeat) {
    avisosConf = 1; return;   /* D5-07: "Dispensar todos" pede confirmacao */
  }
  // AVISOS (D5-06): Dir no aviso vai ao X (Dispensar), Esq volta.
  if ((k == SDLK_LEFT || k == SDLK_RIGHT) && aba == SP_ABA_AVISOS && foco >= 0 && foco < avisos_lista_n()) {
    if (k == SDLK_RIGHT) { if (avisosCol) abaPelaBorda(1); else avisosCol = 1; return; }
    if (avisosCol) { avisosCol = 0; return; }
  }
  // A ACAO DA LINHA (Agenda e Amigos): → entra nela, ← volta para a linha.
  if (k == SDLK_RIGHT && !acaoCol && linhaAcao()) { acaoCol = 1; okDesde = 0; return; }
  if ((k == SDLK_LEFT || k == SDLK_RIGHT) && acaoCol) { if (k == SDLK_LEFT) acaoCol = 0; else abaPelaBorda(1); return; }
  if (teclaOk(k) && acaoCol) {
    if (!e->key.repeat) acaoLinhaOk();
    return;
  }
  // Na linha do pedido, ← e → escolhem entre Aceitar e Recusar.
  if ((k == SDLK_LEFT || k == SDLK_RIGHT) && aba == SP_ABA_SOCIAL && foco >= 0 &&
      foco < nSocial && social[foco].tipo == SPS_PEDIDO) {
    if (k == SDLK_RIGHT && !pedCol) pedCol = 1;
    else if (k == SDLK_LEFT && pedCol) pedCol = 0;
    else abaPelaBorda(k == SDLK_RIGHT ? 1 : -1);
    return;
  }
#if SP_V2
  // No controle de "quem ve", ← e → andam pelos tres segmentos; na ponta, trocam de aba.
  if ((k == SDLK_LEFT || k == SDLK_RIGHT) && aba == SP_ABA_SOCIAL && foco >= 0 &&
      foco < nSocial && social[foco].tipo == SPS_ALCANCE) {
    int cur = recomenda_alcance();
    if (alcCol < 0) alcCol = (cur >= 0 && cur <= 2) ? cur : 0;
    if (k == SDLK_RIGHT) { if (alcCol < 2) alcCol++; else abaPelaBorda(1); }
    else if (alcCol > 0) alcCol--;
    else abaPelaBorda(-1);
    return;
  }
#endif
  if (aba == SP_ABA_SENSE && foco == 1 && pcModo() && (k == SDLK_LEFT || k == SDLK_RIGHT || k == SDLK_UP || k == SDLK_DOWN) && pcTecla(k)) return;
  // Filas com mais de um alvo (sessao, respostas, estante): ← e → andam nela.
  if ((k == SDLK_LEFT || k == SDLK_RIGHT) && aba == SP_ABA_SOCIAL && foco >= 0 && foco < nSocial) {
    int g = socialIni(foco), n = foco + (k == SDLK_RIGHT ? 1 : -1);
    if (n >= 0 && n < nSocial && socialIni(n) == g) { foco = n; return; }
    if (g != foco || (foco + 1 < nSocial && socialIni(foco + 1) == g)) { abaPelaBorda(k == SDLK_RIGHT ? 1 : -1); return; }
  }
  if ((k == SDLK_LEFT || k == SDLK_RIGHT) && aba == SP_ABA_SENSE && foco >= 0) {
    int d = k == SDLK_RIGHT ? 1 : -1;
    int *col = NULL, n = 0, c;   // a coluna da fileira em foco e quantas ela tem
    if (foco == 0) {   /* o botao da direita do campo: os pedidos recentes */
      col = &senseCampoCol; n = !senseRec && senseTemRecentes() ? 2 : 1;
    } else if (foco == senseRowChips() && !senseRecModo()) {
      if ((c = senseChipVizinho(senseChipCol, d)) >= 0) senseChipCol = c; else abaPelaBorda(d);
      return;
    } else if (senseChip == SPSENSE_CH_SAUDE) {   /* D8-05: as duas acoes do resumo */
      if (foco == senseSaudeAcoesRow) { col = &senseSaudeCol; n = 2; }
    } else if (senseRecModo() || foco == senseRowNota()) {
      ;
    } else if (sensePrecisaCalibrar() && foco == senseRowCal()) {   /* D8-03: Continuar | Depois */
      col = &senseCalCol; n = 2;
    } else if (respEst && foco == senseRowCont()) {
      RespBotao rb[RESP_BOTOES];
      col = &respCol; n = respBotoes(rb) + (respEst == RESP_ERRO ? respSalvosN : 0);
    } else if (foco == senseRowCont()) {
      col = &senseContCol; n = senseFmt == SFMT_DESTAQUE ? senseRecusa ? 3 : senseWhy ? 2 : 4 : senseCartasN;
      if (senseContCol + d >= 0 && senseContCol + d < n) senseWhy = senseWhy && senseFmt == SFMT_DESTAQUE;
    } else if (foco == senseRowAcoes()) {
      int t[3];
      col = &senseFootCol; n = senseAcoes(t);
    } else if (foco == senseRowPe()) {
      col = &senseSofaCol; n = 3;
    }
    if (col && *col + d >= 0 && *col + d < n) *col += d; else abaPelaBorda(d);
    return;
  }
  if (k == SDLK_LEFT) {
    if (temAbas() && foco == SP_FOCO_ABAS && editLapis) { editLapis = 0; return; }
    if (temAbas() && foco == SP_FOCO_ABAS && focoTitulo) return;   // o titulo e a ponta
    if (temAbas() && foco == SP_FOCO_ABAS && proximaAba(aba, -1) != aba) {
      trocarAba(proximaAba(aba, -1)); return;
    }
    if (temAbas() && foco == SP_FOCO_ABAS) { focoTitulo = 1; return; }   // 1a aba -> titulo
    // Na barra e na grade a esquerda anda; so na primeira coluna ela sai.
    if (foco == SP_FOCO_BARRA && barraPos(barraFoco) > 0) { barraFoco = barraEm(barraPos(barraFoco) - 1); return; }
    if (aba == SP_ABA_SALVOS && foco > 0 && foco < nLinhas &&
        linhas[foco - 1].fila == linhas[foco].fila) { foco--; return; }
    // COM O FOCO NA LISTA a esquerda (na primeira coluna) volta uma aba.
    if (foco >= 0 && temAbas() && !ctx_aberto() && proximaAba(aba, -1) != aba) { trocarAbaDaLista(-1); return; }
    spainel_fechar(); return;
  }
  if (k == SDLK_RIGHT) {
    if (temAbas() && foco == SP_FOCO_ABAS && editLapis) return;
    if (temAbas() && foco == SP_FOCO_ABAS && focoTitulo) {
      focoTitulo = 0;               // D1-09: do titulo a → entra nas abas e troca
      int p = proximaAba(aba, 1);
      if (p != aba) trocarAba(p); else editLapis = 1;
    }
    else if (temAbas() && foco == SP_FOCO_ABAS) {
      int p = proximaAba(aba, 1);
      if (p != aba) trocarAba(p);
      else editLapis = 1;           // da ultima aba o D-pad vai para o lapis (Editar)
    }
    else if (foco == SP_FOCO_BARRA) { if (barraPos(barraFoco) + 1 < nChips()) barraFoco = barraEm(barraPos(barraFoco) + 1); }
    else if (aba == SP_ABA_SALVOS && foco >= 0 && foco + 1 < nLinhas &&
             linhas[foco + 1].fila == linhas[foco].fila) foco++;
    // COM O FOCO NA LISTA a direita (na ultima coluna) avanca uma aba.
    else if (foco >= 0 && temAbas() && !ctx_aberto() && proximaAba(aba, 1) != aba) trocarAbaDaLista(1);
    return;
  }
  if ((k == SDLK_DOWN || k == SDLK_UP) && aba == SP_ABA_SENSE && foco >= 0 && senseFioModo()) { focoPonta(k == SDLK_DOWN ? 1 : -1); return; }   /* D8-16: so ha as duas acoes; Voltar sai */
  if (k == SDLK_DOWN || k == SDLK_UP) {
    pedCol = 0; alcCol = -1; avisosCol = 0; senseCampoCol = 0;
    if (senseRecusa && aba == SP_ABA_SENSE) { senseRecusa = 0; senseWhyT = SDL_GetTicks(); senseContCol = 3; }   /* sair da pergunta sem responder */
    if (aba == SP_ABA_SENSE && respEst == RESP_ERRO && respSalvosN && foco == 2) {   /* cartazes em cima, botoes embaixo */
      if (k == SDLK_DOWN && respCol < respSalvosN) { respCol = respSalvosN; return; }
      if (k == SDLK_UP && respCol >= respSalvosN) { respCol = 0; return; }
    }
  }
  /* D8-05: na Saude so as acoes recebem foco; Cima do campo vai as abas */
  if (aba == SP_ABA_SENSE && senseChip == SPSENSE_CH_SAUDE && foco >= 0 && (k == SDLK_DOWN || (k == SDLK_UP && foco > 0))) {
    int v = senseSaudeVizinho(foco, k == SDLK_DOWN ? 1 : -1);
    if (k == SDLK_UP && senseSaudeRolar > 0.0f) { senseSaudeRolar = fmaxf(0.0f, senseSaudeRolar - 240.0f); return; }
    if (v >= 0) { if (v == senseSaudeAcoesRow && foco < v) senseSaudeCol = 0; foco = v; senseSaudeRolar = 0.0f; }
    else if (k == SDLK_DOWN && nVisiveis() > 0) {
      float fim = topoDe(nVisiveis() - 1) + senseAltLinha(nVisiveis() - 1) + 2.0f * SP_FOCO_AR;
      float janela = listaBase() - listaTopo(), maxR = fim - janela;
      senseSaudeRolar = fminf(senseSaudeRolar + 240.0f, fmaxf(0.0f, maxR));
    }
    return;
  }
  // D8-13: as duas retomadas sao uma pilha vertical dentro da linha.
  if (aba == SP_ABA_SENSE && !respEst && senseFmt == SFMT_RETOMAR && foco == senseRowCont()) {
    if (k == SDLK_DOWN && senseContCol == 0 && senseCartasN > 1) { senseContCol = 1; return; }
    if (k == SDLK_UP && senseContCol == 1) { senseContCol = 0; return; }
  }
  // Cima e baixo passam de uma fila a outra; entre filas da estante a coluna fica.
  if ((k == SDLK_DOWN || k == SDLK_UP) && aba == SP_ABA_SOCIAL && foco >= 0 && foco < nSocial) {
    int g = socialIni(foco), col = foco - g, n = foco;
    if (k == SDLK_DOWN) {
      while (n < nSocial && socialIni(n) == g) n++;
      if (n >= nSocial) { focoPonta(1); return; }
    } else if (g > 0) n = socialIni(g - 1);
    else { foco = 0; n = -1; }
    if (n >= 0) {
      if (social[n].tipo == SPS_REC && social[g].tipo == SPS_REC)
        while (col-- > 0 && n + 1 < nSocial && socialIni(n + 1) == socialIni(n)) n++;
      foco = n;
      return;
    }
  }
  if (k == SDLK_DOWN) {
    if (foco == SP_FOCO_ABAS) {
      // D1: ↓ recolhe a faixa e devolve o foco ao alvo de onde ele veio.
      editLapis = 0; focoTitulo = 0; faixaExpandida = 0;
      if (focoOrigem == SP_FOCO_BARRA && temBarra()) { foco = SP_FOCO_BARRA; if (barraFoco >= nChips()) barraFoco = 0; }
      else if (focoOrigem >= 0 && focoOrigem < nVisiveis()) foco = focoOrigem;
      else if (temBarra()) { foco = SP_FOCO_BARRA; if (barraFoco >= nChips()) barraFoco = 0; }
      else if (nVisiveis() > 0) foco = 0;
      return;
    }
    if (foco == SP_FOCO_BARRA) { if (nVisiveis() > 0) foco = 0; return; }
    if (aba == SP_ABA_SALVOS) {
      int v = celulaVizinha(foco, 1);
      if (v >= 0) foco = v;
      else if (simklCartao() && foco < simklIdx()) foco = simklIdx();   /* D4-06/07 */
      else focoPonta(1);
      return;
    }
    if (foco + 1 < nVisiveis()) foco++;
    else focoPonta(1);
    return;
  }
  if (k == SDLK_UP) {
    // DE CIMA DA LISTA SOBE PARA A BARRA (se ha) E DAI PARA AS ABAS, e nao
    // para lugar nenhum. Sem isto a unica forma de trocar de aba seria fechar
    // e reabrir o painel.
    // Sem abas a barra e o topo: CIMA para nela.
    if (foco == SP_FOCO_BARRA) { if (temAbas()) { focoOrigem = SP_FOCO_BARRA; focoTitulo = 1; foco = SP_FOCO_ABAS; faixaExpandida = 1; } return; }
    if (foco == SP_FOCO_ABAS) return;
    if (aba == SP_ABA_SALVOS && foco < nLinhas) {
      int v = celulaVizinha(foco, -1);
      if (v >= 0) { foco = v; return; }
      if (temBarra()) foco = SP_FOCO_BARRA;
      else if (temAbas()) { focoOrigem = foco; focoTitulo = 1; foco = SP_FOCO_ABAS; faixaExpandida = 1; }
      return;
    }
    if (foco == 0 && temAbas()) {
      if (temBarra()) foco = SP_FOCO_BARRA;
      else { focoOrigem = 0; focoTitulo = 1; foco = SP_FOCO_ABAS; faixaExpandida = 1; }
      return;
    }
    if (foco > 0) foco--;
    return;
  }
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
    if (foco == SP_FOCO_BARRA) { if (!e->key.repeat) chipOk(); return; }
    if (foco == SP_FOCO_ABAS) {
      // OK na linha de abas alterna, para quem nao descobriu a seta.
      if (editLapis) { abrirEditar(); return; }
      if (focoTitulo) return;   /* OK no titulo nao troca de aba (D1) */
      { int p = proximaAba(aba, 1); trocarAba(p == aba ? primeiraAba() : p); }
      return;
    }
    if (aba == SP_ABA_AVISOS && avisosCol && foco >= 0 && foco < avisos_lista_n()) {
      // D5-09/10: Dispensar vira Desfazer por 5 s; so depois a linha sai (avisos_lista_passo).
      if (!e->key.repeat) { if (avisos_lista_pendente() == foco) avisos_lista_desfazer(); else avisos_lista_dispensar_com_volta(foco); }
      return;
    }
    if (aba == SP_ABA_AVISOS) {
      // Linha de aviso: curto abre, longo abre o menu (soltura/limiar). A
      // ultima, "Dispensar todos", age ja: nao ha o que segurar.
      if (linhaAvisoSeguravel()) {
        if (!e->key.repeat && !okDesde) { okDesde = SDL_GetTicks(); if (!okDesde) okDesde = 1; }
        return;
      }
      if (!e->key.repeat && avisos_lista_ok(foco) == 1 && !avisosEntregaSalvosInplace()) spainel_fechar();
      focoAvisosValido();
      return;
    }
    if (aba == SP_ABA_AGENDA) {
      if (e->key.repeat) return;
      if (foco >= 0 && foco < nAg) {
        const AgItem *it = agItem(agIdx[foco]);
        if (it && it->imdb[0]) {
          snprintf(pedido, sizeof pedido, "%s", it->imdb);
          temPedido = 1;
          aberto = 0;
        }
      } else if (nAg == 0 && foco == 0 && rede_saude_offline()) {
        redeTentar();                      /* D7-05 */
      } else if (nAg == 0 && foco == 0) {
        trocarAba(SP_ABA_SALVOS);          /* D7-03: Ir para Salvos */
      } else if (nAg > 0) agMesAbrir();        /* D7-02, dentro da Dock */
      else if (foco == 1) { temPedidoAgenda = 1; aberto = 0; }   /* sem datas: a tela cheia lista as series paradas */
      return;
    }
    if (aba == SP_ABA_SENSE) {
      if (!e->key.repeat) okSense();
      return;
    }
    // ATIVIDADE E AMIGOS: titulo e amigo tem menu (OK longo); o resto decide
    // no KEYDOWN, como sempre.
    if (aba == SP_ABA_ATIVIDADE || aba == SP_ABA_SOCIAL) {
      if (linhaSocialSeguravel()) {
        if (!e->key.repeat && !okDesde) { okDesde = SDL_GetTicks(); if (!okDesde) okDesde = 1; }
        return;
      }
      if (!e->key.repeat) okSocial();
      return;
    }
    // A decisao fica para a soltura (ou para o limiar, em spainel_atualizar).
    // A repeticao automatica do controle nao rearma: o relogio e do primeiro
    // KEYDOWN.
    if (linhaSeguravel() && !e->key.repeat && !okDesde) {
      okDesde = SDL_GetTicks();
      if (!okDesde) okDesde = 1;
    }
    // "Ligar o Simkl" nao e titulo: nao tem OK longo, entao decide na descida.
    if (simklCartao() && foco == simklIdx()) { if (!e->key.repeat) abrirLinha(); return; }
    if (aba == SP_ABA_SALVOS && nLinhas == 0 && !filtroVazio() && foco == 0 && !e->key.repeat) abrirLinha();
    return;
  }
}

void spainel_evento(const SDL_Event *e) {
  const int estava = aberto;
  spainel_evento_interno(e);
  // A tecla que FECHA nao muda a pose reaberta; contar ela invalidaria a folha
  // em toda reabertura. Qualquer tecla que deixa a Dock aberta pode mudar foco,
  // rolagem, aba ou conteudo, entao vale como revisao.
  if (e && e->type == SDL_KEYDOWN && estava && aberto) spTeclaGer++;
}

void spainel_atualizar(float dt, Uint32 agora) {
  int i;
  float alvo, topo, base;
  uint32_t passoMs = 0u;
  if (dt > 0.0f) {
    float msf = dt * 1000.0f;
    if (msf > 2000.0f) msf = 2000.0f;
    passoMs = (uint32_t)(msf + 0.5f);
    if (passoMs == 0u) passoMs = 1u;
  } else if (movAgoraTem) {
    uint32_t d = (uint32_t)(agora - movAgoraAnt);
    if (d <= 2000u) passoMs = d;
  }
  movAgoraAnt = agora;
  movAgoraTem = 1;
  // O quadro que pagou a copia da Home, o desfoque ou a folha demora; a mola nao cobra essa
  // demora, senao a forma pulava de 20 % para 50 % (C9, 25/12).
  const float dtEntra = spPreparou ? fminf(dt, 1.0f / 60.0f) : dt;
  if (spPreparou && passoMs > 17u) passoMs = 17u;
  spPreparou = 0;
  movClock += passoMs;

  // "Abrir" das acoes em linha (D2-05): o mesmo que o OK curto no cartao.
  if (consentGrupo.ativo && !consentimentoGrupoAtual()) spainel_fechar();
  if (aberto && !consentGrupo.ativo && ctx_pediu_abrir_painel()) abrirLinha();
  // A altura da Dock segue o conteudo (D1), no mesmo tempo da troca de conteudo; na
  // abertura (o painel ainda nascendo) e no modo reduzido vai direto ao alvo.
  /* atualizacao 15/12 §3: SP_TROCA_MS com 1-(1-t)^3; alvo novo no meio parte do
     valor corrente (sem enfileirar). Reduzido: quadro final. */
  { static float altDe, altPara = -1.0f, altT = 1.0f;
    float ha = spAlturaAlvo();
    if (entrada < 0.35f || ajustes_animacoes_reduzidas()) { spAltAtual = altDe = altPara = ha; altT = 1.0f; }
    else {
      if (fabsf(ha - altPara) > 0.25f) { altDe = spAltAtual; altPara = ha; altT = 0.0f; }
      altT += dt * 1000.0f / SP_TROCA_MS;
      if (altT >= 1.0f) { altT = 1.0f; spAltAtual = altPara; }
      else { float u = 1.0f - altT; spAltAtual = altDe + (altPara - altDe) * (1.0f - u * u * u); }
    } }
  // A barra de "Segure OK" do menu do cartaz, centrada no painel enquanto ele e
  // dono do D-pad; fora dele, no centro da tela como sempre.
  ctx_centro_dica(aberto &&
                  (aba == SP_ABA_SALVOS || aba == SP_ABA_ATIVIDADE || aba == SP_ABA_SOCIAL ||
                   aba == SP_ABA_AVISOS || aba == SP_ABA_AGENDA)
                  ? SP_X + SP_W * 0.5f : -1.0f);
  reacao_painel_atualizar(dt, agora);
  if (!aberto && reacao_painel_aberta()) reacao_fechar();
  if (!aberto) {
    okDesde = 0;
    if (movAtivo && movPainel.ate > 0.5f) {
      int red = ajustes_animacoes_reduzidas();
      movReduzido = red;
      alvo06(&movPainel, movClock, 0.0f, red ? SP_MOV_REDUZIDO_MS : SP_MOV_SAI_MS,
             red ? LINEAR06 : SAI06);
      alvo06(&movVeu, movClock, 0.0f, red ? SP_MOV_REDUZIDO_MS : SP_MOV_SAI_MS,
             LINEAR06);
    }
  }
  if (!aberto) avisos_lista_passo(dt, 0);
  if (!aberto && entrada < 0.002f && (!movAtivo || spVeuFator() < 0.002f)) {
    if (entrada != 0.0f) entrada = 0.0f;
    entradaP = entradaV = 0.0f; movAtivo = 0; trocaT = 1.0f; trocaX = trocaXV = 0.0f;
    deIlha = morfSense = 0; faixaExpandida = 0;
      gfx_modal_blur_invalidar();
    return;
  }
  // O catalogo pode ter sido republicado com o painel aberto (a descoberta faz
  // isso varias vezes por ciclo), e a conta pode ter marcado um titulo. Sem
  // reconstruir, a lista continuaria a do instante da abertura. Ver listaVelha:
  // a pergunta por quadro sao duas revisoes, e nao um retrato do catalogo.
  if (aberto && listaVelha()) reconstruir();
  if (aberto && !consentGrupo.ativo && aba == SP_ABA_SOCIAL &&
      (bannerVisto != juntos_banner() || juntosDispVisto != juntos_disponivel()))
    reconstruirSocial();
  // O teclado de nome de categoria e o que ele devolveu.
  if (tecladoPara) {
    teclado_atualizar(dt, agora);
    if (tecladoPara == TK_ACHAR && teclado_aberto()) acharFiltrar(teclado_texto());   // cada letra filtra
    tecladoResultado();
  }
  // "Mover para categoria" no menu do cartaz: a escolha abre aqui, por cima
  // do painel, com as categorias da pessoa.
  { const char *id = ctx_pediu_categoria();
    if (id && aberto) popAbrirMover(id); }
  // A barra some quando deixa de fazer sentido (a lista esvaziou, a Social
  // ficou com uma recomendacao so): o foco nao pode ficar num lugar que nao
  // e mais desenhado.
  if (foco == SP_FOCO_BARRA && !temBarra()) foco = SP_FOCO_ABAS;
  if (barraFoco >= nChips()) barraFoco = nChips() - 1;
  // O LIMIAR DO OK LONGO, com o dedo ainda no botao (ver okDesde).
  if (aberto && !spEntradaTravada() &&
      segurar_venceu(SDL_GetTicks(), okDesde, "salvos")) {
    okDesde = 0;
    abrirMenuModo();
  }
  // A acao da linha social escolhida no menu ("Ja assisti", "Ver perfil"...).
  { int k = ctx_pediu_extra();
    if (k >= 0 && aberto) extraSocial(k); }
  // "Ja assisti"/resposta mudou (aqui, no player ou pelo fio): a lista remonta
  // e a rec desce para "Assistidas".
  if (aberto && aba == SP_ABA_SOCIAL && rrRev != recresp_revisao() && !reacao_painel_aberta()) {
    int f = foco;
    reconstruirSocial();
    foco = f < nSocial ? f : (nSocial > 0 ? nSocial - 1 : 0);
  }
  // O menu saiu e a lista ja remontou o que tinha de remontar: o foco volta a
  // ser por indice, como sempre.
  if (menuId[0] && !ctx_aberto() && !listaVelha()) menuId[0] = menuProximo[0] = 0;
  // A LISTA SOCIAL TAMBEM MUDA COM O PAINEL ABERTO: o fio de recomenda.c sonda
  // a cada 60 s, e uma recomendacao que chega enquanto a aba esta na tela tem
  // de aparecer. A copia e barata (memcpy de ate 60 registros) e so acontece
  // com a aba Social visivel.
  // A LISTA SOCIAL TAMBEM MUDA COM O PAINEL ABERTO, e agora por tres motivos e
  // nao um: chegou recomendacao, chegou (ou saiu) sugestao, ou a resposta sobre
  // aparecer foi reconciliada com o servidor — esta ultima acontece quando a
  // pessoa respondeu SIM em outra TV e o registro deste aparelho adotou a
  // resposta. Sem ela a pergunta continuaria na tela ja respondida.
  if (aberto && aba == SP_ABA_SENSE) {
    if (senseChip == SPSENSE_CH_SAUDE) {
      unsigned revNow = 0;
      time_t agoraTs = time(NULL);
      (void)sensesaude_listar(NULL, 0, &revNow);
      if (senseSaudeRowsN <= 0 || revNow != senseSaudeRev || agoraTs - senseSaudeUltTs >= 60) {
        reconstruirSenseSaude();
        if (foco >= nVisiveis()) foco = nVisiveis() > 0 ? nVisiveis() - 1 : SP_FOCO_ABAS;
      }
    } else if (respEst) {
      senseRespTick();
    } else if (sensePickRev != cat_revisao()) {
      reconstruirSense();
      senseValidarCartas();
      if (foco >= nVisiveis()) foco = nVisiveis() > 0 ? nVisiveis() - 1 : SP_FOCO_ABAS;
    }
  }
  // O aviso dispensado sai quando o prazo de desfazer vence, ou quando a Dock fecha.
  { int k = avisos_lista_passo(dt, aberto && aba == SP_ABA_AVISOS);
    if (k >= 0 && aba == SP_ABA_AVISOS) {
      if (k == foco) avisosCol = 0;
      if (foco > k) foco--;
      if (foco >= avisos_lista_n()) foco = avisos_lista_n() > 0 ? avisos_lista_n() - 1 : temAbas() ? SP_FOCO_ABAS : 0;
    } }
  if (!rede_saude_offline()) redeBoaEm = time(NULL);
  if (aberto && (aba == SP_ABA_SOCIAL || aba == SP_ABA_ATIVIDADE)) socialvis_atualizar();
  if (aberto && agVer != agenda_versao()) {
    reconstruirAgenda();
    if (aba == SP_ABA_AGENDA && foco >= nVisiveis()) foco = nVisiveis() > 0 ? nVisiveis() - 1 : SP_FOCO_ABAS;
  }
  if (aberto && aba == SP_ABA_ATIVIDADE && atvRev != socialvis_revisao()) {
    reconstruirAtividade();
    if (foco >= nVisiveis()) foco = nVisiveis() - 1;
  }
#if SP_V2
  // O "OK de novo para separar" vale so enquanto o foco esta na linha.
  if (identConfirma && !(aberto && aba == SP_ABA_SOCIAL && foco >= 0 && foco < nSocial &&
                         social[foco].tipo + 1 == identConfirma)) identConfirma = 0;
#endif
  if (aberto && !consentGrupo.ativo && aba == SP_ABA_SOCIAL &&
      (nRecs != recomenda_n() || nSugs != recomenda_n_sugestoes() || pedidosMudaram() ||
       consentEstado != recomenda_aparecer() || svRevSocial != socialvis_revisao()
#if SP_V2
       || (consentEstado != REC_APARECER_NAO_PERGUNTADO && alcEstado != recomenda_alcance())
       || (consentEstado != REC_APARECER_NAO_PERGUNTADO && identVisto != identChave())
#endif
       )) {
    reconstruirSocial();
    if (foco >= nVisiveis()) foco = nVisiveis() > 0 ? nVisiveis() - 1 : 0;
  }

  // A abertura do Sense morph usa seu proprio tempo; a Dock comum usa a
  // Faixa06 (280/200 ms), com fallback da mola em testes legados.
  if (morfSense) {
    tempoSense = sense_tempo(tempoSense, dt, aberto, ajustes_animacoes_reduzidas());
    entradaV = 0;
    entradaP = sense_expansao(tempoSense);
    if (aberto && tempoSense <= 0) morfSense = 0;
    entrada = anim_clamp(entradaP, 0.0f, 1.0f);
  } else if (movAtivo) {
    entrada = anim_clamp(valor06(movPainel, movClock), 0.0f, 1.0f);
    entradaP = entrada;
    entradaV = 0.0f;
  } else {
    entradaP = mov_mola_assenta(&entradaV, entradaP, aberto ? 1.0f : 0.0f, dtEntra, MOV_MODAL_W, MOV_MODAL_Z);
    entrada = anim_clamp(entradaP, 0.0f, 1.0f);
  }
  sedaPasso(dt);
  trocaMs = fminf(1000.0f, trocaMs + dt * 1000.0f);
  trocaT = fminf(1.0f, trocaT + dt * 1000.0f / (ajustes_animacoes_reduzidas() ? (float)SP_MOV_REDUZIDO_MS : SP_TROCA_MS));
  if (ajustes_animacoes_reduzidas()) trocaX = trocaXV = 0.0f;
  else trocaX = mov_mola_assenta(&trocaXV, trocaX, 0.0f, dt, MOV_CORPO_W, MOV_CORPO_Z);
  for (i = 0; i < nVisiveis() && i < SP_MAX; i++) {
    float a = (aberto && i == foco) ? 1.0f : 0.0f;
    if (ajustes_animacoes_reduzidas()) { animFoco[i] = a; animFocoV[i] = 0.0f; }
    else animFoco[i] = mov_mola_assenta(&animFocoV[i], animFoco[i], a, dt, 22.0f, a > 0.5f ? 0.72f : 1.0f);
  }
  { int red = ajustes_animacoes_reduzidas(), mesma = focoAbaDe == aba;
    float s = 0.0f;
    if (foco != focoDe || !mesma) {
      focoVem = focoVemV = 0.0f;
      if (mesma && foco >= 0 && focoDe >= 0 && !red) focoVem = foco > focoDe ? -NV_MV_FOCO_VEM : NV_MV_FOCO_VEM;
      if (foco != focoDe) acaoCol = 0;
      focoDe = foco; focoAbaDe = aba; focoEm = SDL_GetTicks();
    }
    focoVem = red ? 0.0f : mov_mola_assenta(&focoVemV, focoVem, 0.0f, dt, 20.0f, 0.86f);
    focoLim = red ? 0.0f : mov_mola_assenta(&focoLimV, focoLim, 0.0f, dt, 20.0f, 0.86f);
    if (aba == SP_ABA_SENSE) pcPasso(dt);
    for (i = 0; i < ACOES_N; i++) {
      float al = aberto && aba == SP_ABA_SENSE && (respEst || senseFmt == SFMT_DESTAQUE) && foco >= 0 && foco == senseRowCont() && (respEst ? respCol : senseContCol) == i ? 1.0f : 0.0f;
      senseBotao[i] = red ? al : mov_mola_assenta(&senseBotaoV[i], senseBotao[i], al, dt, 22.0f, al > 0.5f ? 0.72f : 1.0f);
      senseAbre[i] = red ? al : mov_mola_assenta(&senseAbreV[i], senseAbre[i], al, dt, 18.0f, 0.90f);
    }
    limX = red ? 0.0f : mov_mola_assenta(&limXV, limX, 0.0f, dt, 20.0f, 0.86f);
    focoToque = red ? 0.0f : mov_mola_assenta(&focoToqueV, focoToque, okDesde ? 1.0f : 0.0f, dt, okDesde ? 38.0f : 26.0f, okDesde ? 1.0f : 0.5f);
    for (i = 0; i < nVisiveis() && i < SP_MAX; i++) s += anim_clamp(animFoco[i], 0, 1);
    focoSoma = anim_clamp(s, 0, 1); }
  // D5-06: o foco escorrega da linha para o X na mola do foco.
  if (acaoCol && !linhaAcao()) acaoCol = 0;
  { int col = aba == SP_ABA_AVISOS ? avisosCol : acaoCol;
    static float avColV;
    avColT = ajustes_animacoes_reduzidas() ? (float)col : mov_mola_assenta(&avColV, avColT, (float)col, dt, 18.0f, 0.90f); }
  if (ctx_do_painel() && foco >= 0) menuAncorar();
  // A BOLA DO INTERRUPTOR, na mesma mola do foco (NV_MOLA_FOCO, 95% em 120 ms):
  // as duas coisas acontecem no mesmo OK e tempos diferentes leriam como bug.
  //
  // COM ANIMACOES REDUZIDAS ELE SALTA, e continua legivel — o estado esta na
  // POSICAO e no preenchimento, nunca no movimento. O deslize so acrescenta a
  // leitura de "isto MUDOU", que e um ganho para quem pode ve-lo e nao uma
  // condicao para entender o controle.
  { float alvoSw = (temAbas() && recomenda_aparecer() == REC_APARECER_SIM)
                   ? 1.0f : 0.0f;
    if (animSw < 0.0f) animSw = alvoSw;   // primeira leitura: assenta sem deslizar
    animSw = ajustes_animacoes_reduzidas()
           ? alvoSw : anim_mola(animSw, alvoSw, dt, NV_MOLA_FOCO); }
  for (i = 0; i < SPB_N; i++) {
    float a = (aberto && foco == SP_FOCO_BARRA && i == barraFoco && !pop) ? 1.0f : 0.0f;
    animBarra[i] = ajustes_animacoes_reduzidas() ? a
      : mov_mola_assenta(&animBarraV[i], animBarra[i], a, dt, 22.0f, a > 0.5f ? 0.72f : 1.0f);
  }
  { float af = aberto && (editando || (foco == SP_FOCO_ABAS && !focoTitulo)) ? 1.0f : 0.0f;
    float at = aberto && foco == SP_FOCO_ABAS && focoTitulo && !editando ? 1.0f : 0.0f;
    int red = ajustes_animacoes_reduzidas();
    animFaixa = red ? af : anim_mola(animFaixa, af, dt, NV_MOLA_FOCO);
    animTitulo = red ? at : anim_mola(animTitulo, at, dt, NV_MOLA_FOCO); }
  if (agMes) {
    int red = ajustes_animacoes_reduzidas(), sel = agMesLin == 0 ? 0 : agMesLin == 1 ? 1 + agMesChip : 2 + agMesLin;
    float jan = SP_Y + SP_H - 24.0f - AGMES_TOPO, al = agMesRol, fimL = nAgMes > 0 ? agMesY(nAgMes - 1) + AGMES_ROW_H : 0.0f;
    for (i = 0; i < 4 + nAgMes; i++) {
      float a = aberto && i == sel ? 1.0f : 0.0f, *v = &agMesAnim[i];
      *v = red ? a : anim_mola(*v, a, dt, NV_MOLA_FOCO);
    }
    if (agMesLin >= 2 && nAgMes > 0) {
      float t = agMesY(agMesLin - 2), b = t + AGMES_ROW_H + (agMesLin - 2 < nAgMes - 1 ? 24.0f : 0.0f);
      if (b - al > jan) al = b - jan;
      if (t - AGMES_MES_H < al) al = t - AGMES_MES_H;
    } else al = 0.0f;
    al = fminf(al, fmaxf(0.0f, fimL - jan));
    if (al < 0.0f) al = 0.0f;
    agMesRol = anim_mola2_reduzida(&agMesRolV, agMesRol, al, dt, NV_MOLA2_SCROLL, red);
  }
  if (gerCats) for (i = 0; i < 2 * (SORG_CAT_MAX + 1); i++) {
    float *v = &animGer[i / 2][i % 2];
    float a = aberto && !pop && !catForm && i / 2 == gerLin && i % 2 == gerCol ? 1.0f : 0.0f;
    *v = ajustes_animacoes_reduzidas() ? a : anim_mola(*v, a, dt, NV_MOLA_FOCO);
  }
  if (editando) {
    int ids[SP_ABA_N], n = editIds(ids);
    for (i = 0; i < n; i++) {
      float *l = &editLugar[ids[i]];
      *l = ajustes_animacoes_reduzidas() ? (float)i : anim_mola(*l, (float)i, dt, NV_MOLA_FOCO);
      for (int c = 0; c < 3; c++) {
        float *v = &editAnim[ids[i]][c], a = aberto && i == editLin && c == editCol ? 1.0f : 0.0f;
        *v = ajustes_animacoes_reduzidas() ? a : anim_mola(*v, a, dt, NV_MOLA_FOCO);
      }
    }
  }
  if (addAberto) for (i = 0; i < AD_N; i++) {
    float a = aberto && !pessoas_aberto() && i == addFoco ? 1.0f : 0.0f;
    animAdd[i] = ajustes_animacoes_reduzidas() ? a
      : anim_mola(animAdd[i], a, dt, NV_MOLA_FOCO);
  }
  if (catForm) for (i = 0; i < CF_N; i++) {
    float a = aberto && !tecladoPara && i == catFormFoco ? 1.0f : 0.0f;
    animForm[i] = ajustes_animacoes_reduzidas() ? a
      : anim_mola(animForm[i], a, dt, NV_MOLA_FOCO);
  }
  if (!pop && popEntrada > 0.0f) popEntrada = anim_rampa(popEntrada, 0.0f, dt, 100.0f);
  // A ESCOLHA: entra em 140 ms e sai em 100, o foco na mola de sempre, e a lista dela rola
  // o minimo para a opcao focada caber (sete categorias ja passam da janela).
  if (pop) {
    float alvoR = popRol, topoR = popLinhaTopo(popFoco), janela = popJanela();
    popEntrada = anim_rampa(popEntrada, 1.0f, dt, 140.0f);
    for (i = 0; i < popN && i < POP_MAX; i++) {
      float a = i == popFoco ? 1.0f : 0.0f;
      popAnim[i] = ajustes_animacoes_reduzidas() ? a
        : anim_mola(popAnim[i], a, dt, NV_MOLA_FOCO);
    }
    if (topoR + popLinhaAlt(popFoco) - alvoR > janela) alvoR = topoR + popLinhaAlt(popFoco) - janela;
    if (topoR < alvoR) alvoR = topoR;
#ifdef NV_TOUCH_UI
    if (!toquerol_livre(&toquePop))
#endif
    popRol = ajustes_animacoes_reduzidas() ? alvoR : anim_mola(popRol, alvoR, dt, NV_MOLA_FOCO);
  }
  // Rola o MINIMO para a linha focada caber inteira, como a grade da
  // Biblioteca. Alinhar a focada ao topo joga o cabecalho para fora na primeira
  // descida e a pessoa perde de vista em que painel esta.
#ifdef NV_TOUCH_UI
  float escalaScroll = gfx_escala();
  if (telefoneui_ativo()) gfx_escala_sair(gfx_escala_ui());
#endif
  alvo = scrollY;
  if (foco == SP_FOCO_ABAS || foco == SP_FOCO_BARRA) alvo = 0.0f;
  else if (nVisiveis() > 0 && foco >= 0 && foco < nVisiveis()) {
    float janela = listaBase() - listaTopo();
    topo = topoDe(foco);
    // A ALTURA DA LINHA FOCADA, e nao SP_POSTER_H sempre: na aba Social a linha
    // pode ter 84, 112 ou 138px, e usar a maior empurraria a rolagem 54px alem
    // do necessario num interruptor de 104.
    base = topo + (aba == SP_ABA_SENSE ? senseAltLinha(foco)
                 : aba == SP_ABA_SOCIAL ? socialAlt(socialIni(foco))
                 : aba == SP_ABA_ATIVIDADE ? SPA_H
                 : aba == SP_ABA_AGENDA ? (foco < nAg ? SPAG_H : 56.0f)
                 : aba == SP_ABA_AVISOS ? avDockH(foco)
                 : (aba == SP_ABA_SALVOS && foco == simklIdx() && simklCartao()) ? SP_SIMKL_H
                 : (nLinhas > 0 && foco < nLinhas) ? linhas[foco].lh : 56.0f);
    // A linha aberta (acordeao) cresce para baixo: ela inteira tem de caber.
    if (aba == SP_ABA_SALVOS && expIdx() == foco) {
      if (sorg_estilo() == SORG_ESTILO_LISTA) base += expExtra();
      else base = topo + (gradeMini() ? SPQ_PASSO : sorg_estilo() == SORG_ESTILO_GRADE ? SPG_PASSO : SPP_PASSO) - 12.0f + expExtraBloco();
#ifdef NV_TOUCH_UI
      if (telefoneui_ativo()) {
        GfxRect acao;
        int atual = ctx_inline_foco_rect(SP_LINHA_W, SP_FAIXA_H, &acao);
        if (atual && (atual != toqueInlineAcao || strcmp(toqueInlineId, menuId))) {
          toquerol_limpar(&toquePainel); toqueInlineAcao = atual;
          snprintf(toqueInlineId, sizeof toqueInlineId, "%s", menuId);
        }
        if (atual && base - topo + 2 * SP_FOCO_AR > janela) {
          float inicio = topo;
          if (sorg_estilo() != SORG_ESTILO_LISTA)
            inicio += (sorg_estilo() == SORG_ESTILO_GRADE ? SPG_PASSO : SPP_PASSO) - 12;
          topo = inicio + acao.y; base = topo + acao.h;
        }
      }
#endif
    }
    // O ar do foco nas duas pontas: o conteudo ja nasce SP_FOCO_AR abaixo do
    // recorte (ver SP_FOCO_AR), entao em cima basta `topo` e embaixo sao dois.
    if (base + 2.0f * SP_FOCO_AR - alvo > janela) alvo = base + 2.0f * SP_FOCO_AR - janela;
    if (topo - alvo < 0.0f) alvo = topo;
    /* D8-05: Baixo depois da ultima acao rola a lista (os rotulos nao tem foco) */
    if (aba == SP_ABA_SENSE && senseChip == SPSENSE_CH_SAUDE) alvo += senseSaudeRolar;
    // O fim do conteudo manda: com tudo dentro do painel, descer o foco nao rola.
    if (aba == SP_ABA_SENSE)
      alvo = fminf(alvo, fmaxf(0.0f, senseFim - (SP_Y + SP_H - (senseChip == SPSENSE_CH_SAUDE ? 36.0f : 24.0f))));
    else if (aba != SP_ABA_SOCIAL && spFim > 0.0f)
      alvo = fminf(alvo, fmaxf(0.0f, spFim - (SP_Y + SP_H - 24.0f)));
  }
  if (alvo < 0.0f) alvo = 0.0f;
#ifdef NV_TOUCH_UI
  if (toquerol_livre(&toquePainel)) { scrollY = toquerol_clamp(scrollY, 0, toquePainelMax()); velY = 0; }
  else
#endif
  scrollY = anim_mola2_reduzida(&velY, scrollY, alvo, dt, NV_MOLA2_SCROLL,
                                ajustes_animacoes_reduzidas());
#ifdef NV_TOUCH_UI
  if (!ctx_inline_painel_ativo()) { toqueInlineAcao = 0; toqueInlineId[0] = 0; }
  gfx_escala_sair(escalaScroll);
#endif
}

// "Salvo há 2 horas". A FRASE INTEIRA passa por i18n como FORMATO, nao montada
// de pedacos: "há" e "atrás" trocam de lugar na traducao e uma frase remendada
// aqui sairia "2 horas ago" em ingles.
static void quandoTexto(char *dst, size_t tam, long long quandoS) {
  long long agora = (long long)time(NULL);
  long long d = agora - quandoS;
  if (quandoS <= 0) { dst[0] = 0; return; }
  if (d < 0) d = 0;
  if (d < 90)            snprintf(dst, tam, "%s", i18n("Salvo agora"));
  else if (d < 5400)     snprintf(dst, tam, i18n("Salvo há %d min"), (int)(d / 60));
  else if (d < 172800)   snprintf(dst, tam, i18n("Salvo há %d h"),   (int)(d / 3600));
  else                   snprintf(dst, tam, i18n("Salvo há %d dias"),(int)(d / 86400));
}

// O foco chega como uma mola, mas a superficie nao precisa obedecer a uma
// reta. A smoothstep deixa os primeiros pixels assentarem no fundo escuro e
// segura o ultimo brilho do accent — uma entrada mais "material" sem criar
// overshoot ou uma animacao mais longa.
static float focoVisual(float f) {
  f = anim_clamp(f, 0.0f, 1.0f);
  return f * f * (3.0f - 2.0f * f);
}

// Tinta a meio caminho entre duas do mesmo tom (as fracoes de $glass-fg): quem
// muda e o alfa, entao a linha de texto pronta serve para o caminho todo.
static unsigned tintaEntre(unsigned de, unsigned ate, float k) {
  unsigned out = 0;
  for (int d = 24; d >= 0; d -= 8)
    out |= (unsigned)(anim_mistura((float)((de >> d) & 255u), (float)((ate >> d) & 255u), anim_clamp(k, 0.0f, 1.0f)) + 0.5f) << d;
  return out;
}

// GLASS UI (dono, 02/10, mockup "ilha" tela 3): FOCO DE LINHA = SUPERFICIE UM
// DEGRAU MAIS CLARA, nos dois materiais — branco a 12 % sobre o vidro, cinza
// opaco sobre o solido. Sem aro, sem bloco cheio no acento e por isso SEM
// inverter o texto: a linha focada segue com as cores de repouso, e o acento
// fica para o estado (a barra de "nao lida", o ponto ao vivo, o selo da aba).
// Em repouso a linha nao tem superficie nenhuma: ela mora direto na ilha, como
// as linhas da folha de Fontes. focoTexto continua existindo para os chips e
// botoes (botaoSup), que sao FOCO DE BOTAO e esses sim invertem.
static float focoTexto(float f) { (void)f; return 0.0f; }

// --- A GRAMATICA DAS PRANCHAS DA DOCK (Fluxo 04, 22/12) ----------------------
// Neutra: tinta em $glass-fg e as fracoes dela, superficies em $glass-*, foco
// de linha em $solid-row-focus / $glass-row-focus. Azul e roxo so onde a prancha
// desenha: a marca do Sense, o veu de seda, o campo fluido e a saudacao.
static float dkRaio(GfxRect r, float px) {
  float m = (r.w < r.h ? r.w : r.h) * 0.5f;
  if (r.h <= 0.0f) return 0.0f;
  return (px < m ? px : m) / r.h;
}
// Cor escrita na prancha que nao tem token ($...): bytes RGBA.
#define DK_COR(r, g, b, a) (((unsigned)(r) << 24) | ((unsigned)(g) << 16) | ((unsigned)(b) << 8) | (unsigned)(a))
static void dkFundo(GfxRect r, float raioPx, unsigned cor, float a) {
  if (dkPapel > 0.5f) cor = dp_fundo(cor);
  gfx_cor(r, dkRaio(r, raioPx), GFX_TOK_RGB(cor), GFX_TOK_A(cor) * a);
}
static void dkAro(GfxRect r, float raioPx, float esp, unsigned cor, float a) {
  gfx_anel(r, dkRaio(r, raioPx), esp, GFX_TOK_RGB(cor), GFX_TOK_A(cor) * a);
}
// Branco translucido com o alfa em 0..255, como a prancha escreve (#FFFFFFaa).
static void dkBranco(GfxRect r, float raioPx, int alfa, float a) {
  if (dkPapel > 0.5f) { dkFundo(r, raioPx, DP_ALFA(NV_C_DOCK_FOLHA_1, alfa), a); return; }
  gfx_cor(r, dkRaio(r, raioPx), 1, 1, 1, GFX_HEXBYTE_F(alfa) * a);
}
static void dkAroBranco(GfxRect r, float raioPx, int alfa, float a) {
  gfx_anel(r, dkRaio(r, raioPx), 1.0f, 1, 1, 1, GFX_HEXBYTE_F(alfa) * a);
}
static void dkIcone(const char *nome, float x, float y, float tam, unsigned cor, float a) {
  if (dkPapel > 0.5f) cor = dp_tinta(cor);
  gfx_icone((GfxRect){ x, y, tam, tam }, nome, GFX_TOK_RGB(cor), GFX_TOK_A(cor) * a);
}
// A caixa de texto da prancha comeca 1 px acima da nossa (a linha da SDL_ttf traz
// um a mais em cima): medido sobrepondo D1-01 e D1-11 em 20, 21, 22 e 26.
#define DK_SOBE 1.0f
// Texto no corte de TEXTO da Inter, que e o das pranchas ($font-ui). `s` ja vem
// traduzido. O alfa da tinta entra no desenho: a linha rasterizada e uma so por
// cor. maxW <= 0 nao corta. Devolve a largura.
static TxtLinha dkLinha(int corpo, int peso, const char *s, unsigned cor, float maxW) {
  TxtEstilo e = txt_papel_vod(corpo, peso);
  return maxW > 0.0f ? txt_linha_corta_bruta(e, s, GFX_TOK_BYTES(cor), 255, maxW)
                     : txt_linha_bruta(e, s, GFX_TOK_BYTES(cor), 255);
}
static float dkTexto(int corpo, int peso, const char *s, unsigned cor, float x, float y, float maxW, float a) {
  TxtLinha t;
  if (!s || !s[0]) return 0.0f;
  if (dkPapel > 0.5f) cor = dp_tinta(cor);
  t = dkLinha(corpo, peso, s, cor, maxW);
  txt_desenhar_alpha(t, x, y - DK_SOBE, GFX_TOK_A(cor) * a);
  return (float)t.w;
}
// O mesmo, centrado na altura da caixa que comeca em y.
static float dkTextoEm(int corpo, int peso, const char *s, unsigned cor, float x, float y, float h,
                       float maxW, float a) {
  TxtLinha t;
  if (!s || !s[0]) return 0.0f;
  if (dkPapel > 0.5f) cor = dp_tinta(cor);
  t = dkLinha(corpo, peso, s, cor, maxW);
  txt_desenhar_alpha(t, x, y + (h - (float)t.h) * 0.5f - DK_SOBE, GFX_TOK_A(cor) * a);
  return (float)t.w;
}
static float dkLargura(int corpo, int peso, const char *s) {
  return s && s[0] ? (float)dkLinha(corpo, peso, s, NV_C_GLASS_FG, 0.0f).w : 0.0f;
}
// Paragrafo com quebra: o passo entre linhas e o da Inter (1,21 do corpo).
static float dkBloco(int corpo, int peso, const char *s, unsigned cor, float x, float y, float larg,
                     float a, int linhas) {
  if (dkPapel > 0.5f) cor = dp_tinta(cor);
  return txt_bloco_corta_bruto(txt_papel_vod(corpo, peso), s, GFX_TOK_BYTES(cor), x, y - DK_SOBE, larg,
                               ceilf((float)corpo * 1.21f), GFX_TOK_A(cor) * a, linhas);
}
// Titulo de exibicao com o espacamento negativo da prancha. Sem lugar para a
// palavra inteira, corta com reticencias (sem espacamento).
static float dkTitulo(int corpo, int peso, const char *s, unsigned cor, float x, float y, float maxW,
                      float ls, float a) {
  TxtEstilo e = txt_papel_vod(corpo, peso);
  float w = txt_tracking(e, s, GFX_TOK_BYTES(cor), -1.0f, 0.0f, 1.0f, ls);
  if (maxW > 0.0f && w > maxW) return dkTexto(corpo, peso, s, cor, x, y, maxW, a);
  if (x != -1.0f) txt_tracking(e, s, GFX_TOK_BYTES(cor), x, y, GFX_TOK_A(cor) * a, ls);
  return w;
}
// Titulo de exibicao em varias linhas (D6-01/02): quebra por palavra com o
// espacamento negativo ja contado. A quebra fica guardada por frase; so o
// desenho repete por quadro. Devolve a altura.
static float dkTituloBloco(int corpo, const char *s, float x, float y, float larg, float passo, float ls, float a) {
  static struct { char de[160]; float larg; int n; char l[3][160]; } g[2];
  static int vez;
  int k, n;
  for (k = 0; k < 2; k++) if (!strcmp(g[k].de, s) && g[k].larg == larg) break;
  if (k == 2) {
    const char *p = s;
    k = vez; vez ^= 1;
    memset(&g[k], 0, sizeof g[k]);
    snprintf(g[k].de, sizeof g[k].de, "%s", s);
    g[k].larg = larg;
    for (n = 0; n < 3 && *p; n++) {
      size_t ok = 0, i;
      for (i = 1; ; i++) {
        if (p[i - 1] == 0) break;
        if (p[i] == ' ' || p[i] == 0) {
          char t[160];
          size_t c = 0, u;
          snprintf(t, sizeof t, "%.*s", (int)i, p);
          for (u = 0; t[u]; u++) if (((unsigned char)t[u] & 0xC0) != 0x80) c++;
          // txt_largura, e nao txt_tracking: a medida do segundo depende do
          // orcamento de linhas do quadro e a quebra ficaria guardada errada.
          if (ok && n < 2 && (float)txt_largura(txt_papel_vod(corpo, 600), t) + ls * (float)c > larg) break;
          ok = i;
        }
      }
      snprintf(g[k].l[n], sizeof g[k].l[n], "%.*s", (int)ok, p);
      p += ok;
      while (*p == ' ') p++;
    }
    g[k].n = n;
  }
  if (a > 0.0f) for (n = 0; n < g[k].n; n++)
    dkTitulo(corpo, 600, g[k].l[n], NV_C_TEXT_PRIMARY, x, y + passo * (float)n, larg, ls, a);
  return passo * (float)g[k].n;
}
// A SOMBRA CURTA do item em foco (#00000038, y6, blur18).
static void dkSombraFoco(GfxRect r, float raioPx, float a) {
  unsigned al = (unsigned)(56.0f * anim_clamp(a, 0.0f, 1.0f) + 0.5f);
  if (al) gfx_sombra_caixa(r, raioPx, 0.0f, 6.0f, 18.0f, al);
}
// FOCO DE LINHA nos dois materiais. No vidro a sombra fica de fora: por baixo de
// uma superficie translucida ela apareceria dentro da propria linha.
//
// A POSE: o conteudo e o papel sobem juntos, os vizinhos abrem 3 px, e o valor e sempre
// inteiro em repouso para o texto nao assentar em meio pixel. `linhaArma` antes de desenhar a
// linha `i` e `linhaSolta` depois; quem abre a pose e superficieItem, com o retangulo da
// linha: a moldura em volta (Seu perfil) fica parada. O alvo do ponteiro nao se move.
#define DOCK_SOBE     3.0f
#define DOCK_VIZINHO  3.0f
static GfxTransforma poseAnt;
static int   poseI = -1;
static float poseOp;
// A seta alem da ponta: a linha cede e volta.
static void focoPonta(int dir) { if (!ajustes_animacoes_reduzidas()) focoLimV += (float)dir * NV_MV_LIMITE_V; }
static void focoPontaX(int dir) { if (!ajustes_animacoes_reduzidas()) limXV += (float)dir * NV_MV_LIMITE_V; }
static float focoDaLinha(int i) { return i >= 0 && i < SP_MAX ? animFoco[i] : 0.0f; }
static void linhaArma(int i) {
  poseI = i; poseAnt = gfx_transforma_ler(); poseOp = gfx_opacidade_grupo; dkPapel = 0.0f;
  if (!ajustes_foco_branco() && foco >= 0) gfx_opacidade_grupo *= 1.0f - 0.30f * (1.0f - anim_clamp(focoDaLinha(i), 0, 1)) * focoSoma;
}
static void linhaErgue(GfxRect r) {
  int i = poseI;
  float x = focoDaLinha(i), s = 1.0f, dy;
  if (i < 0 || ajustes_animacoes_reduzidas()) return;
  dy = -DOCK_SOBE * x + DOCK_VIZINHO * (focoDaLinha(i - 1) - focoDaLinha(i + 1));
  if (!ajustes_foco_branco()) s += fminf(NV_MV_FOCO_BOTAO - 1.0f, 32.0f / fmaxf(r.w, 1.0f)) * x;
  if (i == foco) { dy += focoVem + focoLim; s *= 1.0f - 0.022f * focoToque; }
  gfx_transformar_sobre(r.x + r.w * 0.5f, r.y + r.h * 0.5f, s, 0.0f, dy);
}
static void linhaSolta(void) {
  gfx_transforma_por(poseAnt); gfx_opacidade_grupo = poseOp;
  poseI = -1; dkPapel = 0.0f;
}
// Imagem e rosto da linha em foco chegam perto: 1,06 e 1,16.
static GfxRect dkPerto(GfxRect r, float x, float k) {
  float e = ajustes_animacoes_reduzidas() ? 0.0f : (k - 1.0f) * x;
  return (GfxRect){ r.x - r.w * e * 0.5f, r.y - r.h * e * 0.5f, r.w * (1.0f + e), r.h * (1.0f + e) };
}
// 0..1: o foco esta na ACAO da linha (→), e nao na linha. A linha fica cinza: branco e onde
// voce esta, cinza e de onde voce veio.
static float acaoT(int i) { return i == foco ? avColT : 0.0f; }
static void superficieItem(GfxRect r, float raio, float f, float a) {
  float v = poseI >= 0 ? dp_acende(f, poseI == foco) : focoVisual(f), px = raio * (r.w < r.h ? r.w : r.h);
  float c = poseI >= 0 ? anim_clamp(acaoT(poseI), 0, 1) : 0.0f;
  linhaErgue(r);
  if (v <= .001f || a <= .001f) return;
  if (c > 0.001f) gfx_cor(r, raio, 1, 1, 1, 0.13f * v * c * a);
  if (c < 0.999f) {
    dkSombraFoco(r, px, v * (1.0f - c) * a);
    foco_papel(r, px, v * (1.0f - c) * a);
  }
  // SEGURAR OK ENCHE A LINHA (D2-08): a faixa cruza ate o menu abrir. Toque curto nao mostra nada.
  if (poseI >= 0 && poseI == foco && okDesde && c < 0.5f) {
    float t = ((float)(SDL_GetTicks() - okDesde) - 160.0f) / ((float)NV_HOLD_MS - 160.0f);
    if (t > 0.0f) {
      GfxRecorteAnt q = gfx_recorte_dentro(r.x, r.y - 1.0f, r.w * fminf(t, 1.0f), r.h + 2.0f);
      if (ajustes_foco_branco()) gfx_cor(r, raio, GFX_TOK_RGB(NV_C_DOCK_SEGURAR), v * a);
      else gfx_cor(r, raio, 1, 1, 1, 0.16f * v * a);
      gfx_recorte_voltar(q);
    }
  }
  if (ajustes_foco_branco()) dkPapel = v * (1.0f - c);
  spAroFoco(r, raio, 2.0f, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), v * a);
}
// FOCO DE BOTAO: repouso em $glass-chip; em foco a pilula clara #F4F5F7 com a
// tinta #101828 (D3-05 Criar, D4-05 Abrir o Explorar).
#define DK_BTN_FOCO NV_C_HOME21_C_F4F5F7FF
#define DK_BTN_TINTA 0x10, 0x18, 0x28
#define DK_TINTA_ESC(al) DK_COR(0x10, 0x18, 0x28, al)
#define RESP_TINTA DK_TINTA_ESC(0xFF)
// O MATERIAL DOS BOTOES: em repouso vidro #FFFFFF1C com um fio de luz so em cima; em foco
// o branco com um degrade minimo. Filtro escolhido: #FFFFFF40.
#define DK_VIDRO     NV_C_DOCK_VIDRO
#define DK_ESCOLHIDO NV_C_DOCK_ESCOLHIDO
static void dkFio(GfxRect r, float raioPx, float a) {
  GfxRecorteAnt q;
  if (a <= .004f || dkPapel > 0.5f) return;
  q = gfx_recorte_dentro(r.x - 1.0f, r.y - 1.0f, r.w + 2.0f, r.h * 0.5f + 1.0f);
  gfx_anel(r, dkRaio(r, raioPx), 1.0f, 1, 1, 1, 0.13f * a);
  gfx_recorte_voltar(q);
}
static void dkFolha(GfxRect r, float raioPx, float a) {
  const float pos[2] = { 0.0f, 1.0f };
  unsigned al = (unsigned)(255.0f * anim_clamp(a, 0, 1) + 0.5f);
  const unsigned cor[2] = { DP_ALFA(NV_C_DOCK_FOLHA_1, al), DP_ALFA(NV_C_DOCK_FOLHA_2, al) };
  gfx_degrade(r, fminf(raioPx, fminf(r.w, r.h) * 0.5f), 0, 2, pos, cor);
}
#define DK_BTN_TINTA_F GFX_HEXBYTE_F(0x10), GFX_HEXBYTE_F(0x18), GFX_HEXBYTE_F(0x28)
static void botaoSup(GfxRect r, float raio, float f, float a) {
  float v = focoVisual(f), px = raio * (r.w < r.h ? r.w : r.h);
  dkFundo(r, px, DK_VIDRO, (1.0f - v) * a);
  dkFio(r, px, (1.0f - v) * a);
  if (v <= .001f) return;
  dkSombraFoco(r, px, v * a);
  dkFolha(r, px, v * a);
}
// Rotulo de botao: 21/500 em repouso e 21/600 na tinta escura em foco. A troca
// e por alfa, porque a cor faz parte da chave do cache de texto.
static void dkRotuloBotao(const char *s, float x, float y, float h, float maxW, float v, float a) {
  if (v < 0.999f) dkTextoEm(21, 500, s, NV_C_TEXT_PRIMARY, x, y, h, maxW, a * (1.0f - v));
  if (v > 0.001f) {
    TxtLinha t = maxW > 0.0f ? txt_linha_corta_bruta(TXT_VOD_21S, s, DK_BTN_TINTA, 255, maxW)
                             : txt_linha_bruta(TXT_VOD_21S, s, DK_BTN_TINTA, 255);
    txt_desenhar_alpha(t, x, y + (h - (float)t.h) * 0.5f - DK_SOBE, a * v);
  }
}
// FOCO DE SEGMENTO (aba da faixa, chip de opcao, nivel de alcance, botao redondo da
// edicao): a mesma pilula clara do botao, sem a sombra porque ele mora num trilho.
// Era um aro de 2 px (D1-09, D1-03); o dono pediu o foco padrao do app (24/12).
static void dkFocoSeg(GfxRect r, float raioPx, float v, float a) {
  if (v > .001f && a > .001f) dkFolha(r, raioPx, v * a);
}
static void dkIconeFoco(const char *ic, float x, float y, float tam, unsigned cor, float v, float a);
// CAMPO DE TEXTO EM FOCO (dono, 26/12): nunca branco. O vidro acende, a letra segue branca e
// o icone ganha um disco branco. `d` e o diametro do disco, encostado na esquerda.
static void dkCampo(GfxRect r, float raioPx, const char *ic, float d, float v, float a) {
  const float pos[2] = { 0.0f, 1.0f };
  unsigned c0 = (unsigned)(255.0f * GFX_TOK_A(NV_C_DOCK_CAMPO_1) * v * a + 0.5f), c1 = (unsigned)(255.0f * GFX_TOK_A(NV_C_DOCK_CAMPO_2) * v * a + 0.5f);
  const unsigned cor[2] = { DP_ALFA(NV_C_DOCK_CAMPO_1, c0), DP_ALFA(NV_C_DOCK_CAMPO_2, c1) };
  GfxRect q = { r.x + (r.h - d) * 0.5f, r.y + (r.h - d) * 0.5f, d, d };
  if (v > .001f) {
    dkSombraFoco(r, raioPx, v * a);
    gfx_degrade(r, fminf(raioPx, r.h * 0.5f), 0, 2, pos, cor);
    dkFio(r, raioPx, 2.0f * v * a);
    dkFolha(q, d * 0.5f, v * a);
  }
  dkIconeFoco(ic, q.x + (d - 22.0f) * 0.5f, q.y + (d - 22.0f) * 0.5f, 22.0f, NV_C_GLASS_FG_88, v, a);
}
// Texto e icone que cruzam da tinta de repouso para a escura do foco, por alfa.
static float dkTextoFoco(int corpo, int peso, const char *s, unsigned cor, float x, float y, float h,
                         float maxW, float v, float a) {
  float w = dkTextoEm(corpo, peso, s, cor, x, y, h, maxW, a * (1.0f - v));
  if (v > 0.001f) dkTextoEm(corpo, peso, s, RESP_TINTA, x, y, h, maxW, a * v);
  return w;
}
static void dkIconeFoco(const char *ic, float x, float y, float tam, unsigned cor, float v, float a) {
  if (v < 0.999f) dkIcone(ic, x, y, tam, cor, a * (1.0f - v));
  if (v > 0.001f) dkIcone(ic, x, y, tam, RESP_TINTA, a * v);
}
static void dkIconeBotao(const char *ic, float x, float y, float tam, float v, float a) {
  if (v < 0.999f) dkIcone(ic, x, y, tam, NV_C_TEXT_PRIMARY, a * (1.0f - v));
  if (v > 0.001f) gfx_icone((GfxRect){ x, y, tam, tam }, ic, DK_BTN_TINTA_F, a * v);
}

// CAIXA ALTA ESPACADA (".kick" do mockup: 15 bold, 0,14 em): o kicker do
// cabecalho e o rotulo dos chips. A mesma conta de caixaAlta em streams.c —
// i18n antes da caixa alta, porque a tabela de idioma guarda a frase normal.
// x = -1 so mede.
static float caixaAltaIlha(const char *s, int r, int g, int b, float x, float y, float a) {
  char up[200];
  size_t k;
  snprintf(up, sizeof up, "%s", i18n(s));
  for (k = 0; up[k]; k++)
    if (up[k] >= 'a' && up[k] <= 'z') up[k] = (char)(up[k] - 32);
    else if ((unsigned char)up[k] == 0xC3 && up[k + 1] && (unsigned char)up[k + 1] >= 0xA0 &&
             (unsigned char)up[k + 1] <= 0xBE) { up[k + 1] = (char)((unsigned char)up[k + 1] - 0x20); k++; }
  return txt_tracking(TXT_MINI, up, r, g, b, x, y, a, 2.1f);
}
static float secaoAlt(int primeira) { return primeira ? SP_SECAO_H1 : SP_SECAO_H; }
// ROTULO DE SECAO das laterais que emprestam esta casca (spainel_lateral_secao):
// 21/600 em $glass-fg e um fio que fecha a linha.
static void desenhaSecao(float x, float y, const char *rotulo, float a, int primeira) {
  float ty = y + (primeira ? SP_SECAO_AR1 : SP_SECAO_AR);
  float w = dkTexto(21, 600, i18n(rotulo), NV_C_GLASS_FG, x + SP_PAD, ty, SP_INTERNO, a);
  dkBranco((GfxRect){ x + SP_PAD + w + 12.0f, ty + 12.0f, SP_INTERNO - w - 12.0f, 1.0f }, 0.0f, 0x1D, a);
}


// A cor do disco de uma pessoa (D1-10/11), sempre a mesma para o mesmo id.
static unsigned dkCorPessoa(const char *id) {
  static const unsigned C[4] = { DK_COR(0x98, 0x52, 0x38, 0xFF), DK_COR(0x31, 0x5F, 0x96, 0xFF),
                                 DK_COR(0x6B, 0x6B, 0x6E, 0xFF), DK_COR(0xAD, 0x5E, 0x34, 0xFF) };
  unsigned h = 2166136261u;
  for (; id && *id; id++) h = (h ^ (unsigned char)*id) * 16777619u;
  return C[(h >> 7) & 3];
}

// --- A LINHA DA ILHA ---------------------------------------------------------
// Uma gramatica so para tudo que tem rosto ou capa (feed, recomendacao, amigo,
// sugestao, aviso): a superficie de 26 a 26 das bordas, raio 22, 18/22 de
// recuo; o rosto de 52 a esquerda, 18 px, o texto em ate tres andares e, quando
// ha, a CAPA 52x76 A DIREITA. Os andares, do CSS do mockup:
//   nome    24 semibold, branco a 88 % (100 % no foco) + o verbo 24 regular a 55 %
//   titulo  19 regular a 62 %, 4 px abaixo
//   quando  15 regular a 38 %, 4 px abaixo
// A tinta e a cor do mockup (#f3f2ef) com ALFA, e nao um cinza opaco: sobre o
// vidro o texto secundario deixa a arte passar do mesmo jeito que no CSS, e a
// chave do cache de texto continua uma so por cor.
static TxtLinha txtIlha(TxtEstilo e, const char *s, float maxW) {
  return txt_linha_corta(e, s, SPI_FG_R, SPI_FG_G, SPI_FG_B, 255, maxW);
}
// O apoio de uma linha: sobre o papel fica como esta (a tinta ja vira); no Discreto clareia.
static unsigned dkApoio(unsigned cor, float f) {
  return ajustes_foco_branco() ? cor : tintaEntre(cor, NV_C_GLASS_FG, focoVisual(f));
}
// A superficie da linha: so no foco (as linhas moram direto na ilha).
static GfxRect linhaIlhaRet(float dx, float y, float h) {
  return (GfxRect){ SP_X + dx + SP_LINHA_X, y, SP_LINHA_W, h };
}
// Nome + verbo na mesma linha de base. O nome atravessa de 88 % para branco
// cheio com o foco, como ".row.foco" do mockup; o verbo fica a 55 %.
static float nomeVerboEst(TxtEstilo es, const char *nome, const char *verbo, float x, float y,
                          float larg, float v, float a) {
  TxtLinha n = txtIlha(es, nome, larg * 0.6f);
  TxtLinha nb = txt_linha_corta(es, nome, 255, 255, 255, 255, larg * 0.6f);
  txt_desenhar_alpha(n, x, y, a * 0.88f * (1.0f - v));
  txt_desenhar_alpha(nb, x, y, a * v);
  if (verbo && verbo[0] && larg - (float)n.w - 7.0f > 40.0f) {
    TxtLinha vb = txtIlha(TXT_ILHA_CORPO, verbo, larg - (float)n.w - 7.0f);
    txt_desenhar_alpha(vb, x + (float)n.w + 7.0f, y, a * 0.55f);
  }
  return (float)n.w;
}
static float nomeVerbo(const char *nome, const char *verbo, float x, float y, float larg,
                       float v, float a) {
  return nomeVerboEst(TXT_ILHA_NOME, nome, verbo, x, y, larg, v, a);
}
// Os tres andares a partir de `tx`, centrados na altura `h` da linha quando
// faltam andares (o mockup centra o bloco ao lado do rosto, align-items).
static void andaresIlha(float tx, float y, float h, float larg, float v, float a,
                        const char *nome, const char *verbo, const char *l2, const char *l3) {
  // phv02: nome 22/700 + verbo, titulo 20/500 branco, hora 16/400 #999EAC;
  // andares de 27/24/19 com 5 entre eles, bloco centrado na linha.
  float bloco = 27.0f + (l2 && l2[0] ? 29.0f : 0.0f) + (l3 && l3[0] ? 24.0f : 0.0f);
  float ty = y + (h - bloco) * 0.5f;
  nomeVerbo(nome, verbo, tx, ty, larg, v, a);
  ty += 27.0f + 5.0f;
  if (l2 && l2[0]) {
    txt_desenhar_alpha(txtIlha(TXT_ILHA_SUB, l2, larg), tx, ty, a);
    ty += 24.0f + 5.0f;
  }
  if (l3 && l3[0]) txt_desenhar_alpha(txtIlha(TXT_ILHA_HORA, l3, larg), tx, ty, a * 0.62f);
}
// O ROSTO: a foto, ou o disco na cor da pessoa com a inicial em 20 bold
// (".av" do mockup). rec_avatar desenha a inicial no CALLOUT de 28, grande
// demais para o disco de 52 — entao a letra dele vai em branco (" ") e a
// inicial e escrita aqui. AO VIVO o anel vermelho e o ponto continuam: e
// estado, e estado e o que leva cor na ilha.
// O avatar do Nuvio e um PNG quadrado de fundo transparente: disco na cor da
// pessoa e a figura 1/16 para dentro (OK9s4: 42 em 48), pelo alfa da textura.
// Foto que nao e quadrada nao tem figura solta e enche o disco (cover).
static void dkRosto(GfxRect r, GLuint foto, const char *url, unsigned disco, float a) {
  float asp = tex_aspecto(url), in = r.w / 16.0f;
  int quadrada = asp > 0.98f && asp < 1.02f;
  // O rosto do Nuvio e um recorte solto, sem disco de cor (dono, 26/12). Foto continua no disco.
  if (!quadrada) dkFundo(r, r.w * 0.5f, disco, a);
  if (quadrada) r = (GfxRect){ r.x + in, r.y + in, r.w - 2.0f * in, r.h - 2.0f * in };
  if (quadrada) gfx_rect(r, foto, GFX_ARTE, 0, 0, 0, 0.5f, 1, 1, 1, a);
  else gfx_arte_cover(r, foto, asp, r.h * 0.5f, 0, a);
}
static void rostoIlha(GfxRect r, const char *url, const char *nome, const char *id,
                      int vivo, float a, Uint32 agora) {
  GLuint foto = (url && url[0]) ? tex_obter_larg(url, (int)r.w) : 0;
  if (vivo) gfx_anel_fora(r, 0.5f, 3.0f, 3.0f, SVD_VIVO_R, SVD_VIVO_G, SVD_VIVO_B, a);
  if (foto) dkRosto(r, foto, url, dkCorPessoa(id && id[0] ? id : nome), a);
  else rec_avatar(r, url, " ", id && id[0] ? id : nome, a);
  if (!foto) {
    char ini[8];
    size_t z = 1;
    TxtLinha l;
    if (!nome || !nome[0]) nome = "?";
    while (z < 4 && (nome[z] & 0xc0) == 0x80) z++;
    memcpy(ini, nome, z);
    ini[z] = 0;
    if (ini[0] >= 'a' && ini[0] <= 'z') ini[0] = (char)(ini[0] - 32);
    l = txt_linha(TXT_ILHA_INICIAL, ini, 255, 255, 255, 255);
    txt_desenhar_alpha(l, r.x + (r.w - l.w) * 0.5f, r.y + (r.h - l.h) * 0.5f, a);
  }
  if (vivo) {
    float pd = r.w * 0.26f;
    svd_ponto_vivo(r.x + r.w * 0.5f + r.w * 0.5f * 0.7071f,
                   r.y + r.h * 0.5f + r.w * 0.5f * 0.7071f, pd, pd * 0.18f, a, agora);
  }
}
// A CAPA A DIREITA (".cap"): 52x76, raio 9, com o recuo de 22 da linha.
// A arte ENCHE a caixa (cover), recortada pelo raio: um cartaz que chega
// em outra proporcao (arte 16:9 no lugar do 2:3) sairia com faixas pretas
// dentro da capa, que e o que a primeira captura mostrou.
// `larg`: a largura de repouso. Crescendo no foco, a textura pedida nao muda.
static void capaArteLarg(GfxRect r, const char *url, float raioPx, float larg, float a) {
  GLuint tex = url && url[0] ? tex_obter_larg(url, (int)larg) : 0;
  if (tex) gfx_arte_cover(r, tex, tex_aspecto(url), raioPx, 0, a);
  else gfx_cor(r, dkRaio(r, raioPx), NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, a);
}
static void capaArte(GfxRect r, const char *url, float raioPx, float a) { capaArteLarg(r, url, raioPx, r.w, a); }
// A arte DEITADA de uma recomendacao: o fundo do titulo no catalogo, ou o da
// metahub pelo id do IMDb (a mesma regra de artemetahub.h). Se ela falhar, o
// cartaz recortado no mesmo quadro — o cartao continua deitado, de proposito.
static void capaDeitadaIlha(GfxRect c, const char *imdb, const char *poster, float a) {
  char arte[512] = "";
  int k = imdb && imdb[0] ? cat_indice_por_imdb(imdb) : -1;
  const CatItem *it = k >= 0 ? cat_item(k) : NULL;
  if (it && it->backdrop[0]) snprintf(arte, sizeof arte, "%s", it->backdrop);
  else if (imdb && !strncmp(imdb, "tt", 2))
    snprintf(arte, sizeof arte, "https://images.metahub.space/background/medium/%s/img", imdb);
  capaArte(c, arte[0] && !tex_falhou(arte) ? arte : poster, SPI_CAP_RAIO, a);
}
static void capaIlha(float dx, float y, float h, const char *url, float a) {
  GfxRect c = { SP_X + dx + SP_LINHA_X + SP_LINHA_W - SP_LINHA_PADX - SPI_CAP_W,
                y + (h - SPI_CAP_H) * 0.5f, SPI_CAP_W, SPI_CAP_H };
  capaArte(c, url, SPI_CAP_RAIO, a);
}
// Junta `parte` ao fim de `dst` com " · ".
static void juntar(char *dst, size_t tam, const char *parte) {
  size_t k = strlen(dst);
  if (!parte || !parte[0] || k + 1 >= tam) return;
  snprintf(dst + k, tam - k, "%s%s", k ? " \xc2\xb7 " : "", parte);
}

// `dx` e o deslocamento da animacao de entrada. Ele PRECISA chegar ate aqui: as
// linhas sao desenhadas em coordenada absoluta, e sem somar o mesmo `dx` do
// painel elas ficariam paradas no lugar final enquanto a moldura ainda desliza
// — o conteudo apareceria antes da caixa que o contem.
static const char *tipoRotulo(const SPLinha *l) {
  switch (l->tipoG) {
    case SPT_CANAL:   return "Canal";
    case SPT_COLECAO: return "Coleção";
    case SPT_SERIE:   return "Série";
    default:          return "Filme";
  }
}


// O APOIO de uma linha: "T2 E4 · 22 min restantes" em progresso, "Filme · 2016 ·
// 116 min" fora dele, com a categoria no fim quando a lista nao esta agrupada
// por ela.
static int linhaPonto(const SPLinha *l, char *meta, size_t tam) {
  meta[0] = 0;
  if (l->progresso > 0) {
    if (l->temporada > 0 && l->episodio > 0 && l->restanteMin > 0)
      snprintf(meta, tam, i18n("T%d E%d · %d min restantes"), l->temporada, l->episodio, l->restanteMin);
    else if (l->temporada > 0 && l->episodio > 0)
      snprintf(meta, tam, i18n("T%d E%d"), l->temporada, l->episodio);
    else if (l->restanteMin > 0)
      snprintf(meta, tam, i18n("%d min restantes"), l->restanteMin);
  }
  return meta[0] != 0;
}
static void linhaMeta(const SPLinha *l, char *meta, size_t tam) {
  if (linhaPonto(l, meta, tam)) {
    // D1-01: fora dos grupos a linha diz o que e ("Série · T2 E4 · 22 min
    // restantes"); sob "Continuar" (D1-09) so o ponto em que parou.
    if (grupoAtual == SORG_GRUPO_NENHUM) {
      char p[128];
      snprintf(p, sizeof p, "%s", meta);
      snprintf(meta, tam, "%s", i18n(tipoRotulo(l)));
      juntar(meta, tam, p);
    }
    return;
  }
  juntar(meta, tam, i18n(tipoRotulo(l)));
  juntar(meta, tam, l->meta);
  if (l->cat && grupoAtual != SORG_GRUPO_CATEGORIA)
    juntar(meta, tam, sorg_categoria_nome_id(l->cat));
}

// A LINHA EXPANDIDA (acordeao): o indice da linha aberta e o quanto ela cresce.
static int expIdx(void) {
  int i;
  if (ctx_inline_t() < 0.003f || !menuId[0]) return -1;
  for (i = 0; i < nLinhas; i++) if (!strcmp(linhas[i].id, menuId)) return i;
  return -1;
}
#define SPX_W    696.0f
#define SPX_TOPO 162.0f
static float spxAltura(void) { return SPX_TOPO + ctx_inline_altura(SPX_W, 0.0f); }
static float expExtra(void) { float h = spxAltura() - SP_LINHA_SALVO; return (h > 0 ? h : 0) * ctx_inline_t(); }
static float expExtraBloco(void) { return (spxAltura() + 8.0f) * ctx_inline_t(); }
// D2-05 (i7Rsy2 solido / gy00G vidro): o OK longo EXPANDE o cartao num menu
// vertical de 696 (raio 26, #212124 ou $glass-modal, fio branco 15,7 %): faixa de
// 162 com a arte e o degrade da esquerda, titulo 34/600, apoio 21/500 e o
// progresso de 226x5; embaixo, o bloco de acoes do ctxmenu. As linhas de baixo
// descem; a lista rola para mostrar o menu inteiro.
static void desenhaCartaoMenu(const SPLinha *l, float x, float y, float a) {
  float e = ctx_inline_t(), H = SP_LINHA_SALVO + (spxAltura() - SP_LINHA_SALVO) * e;
  float ca = e < 0.45f ? 0.0f : (e - 0.45f) / 0.55f;
  GfxRect c = { x, y, SPX_W, H };
  if (ajustes_vidro())
    gfx_vidro_ou_solido(c, 26.0f / c.h, GFX_VIDRO_DENS_MODAL, a,
                        GFX_HEXBYTE_F(0x21), GFX_HEXBYTE_F(0x21), GFX_HEXBYTE_F(0x24), 0.94f);
  else {
    gfx_sombra_caixa(c, 26.0f, 0.0f, 12.0f, 36.0f, (unsigned)(0x66 * a));
    gfx_cor(c, 26.0f / c.h, GFX_HEXBYTE_F(0x21), GFX_HEXBYTE_F(0x21), GFX_HEXBYTE_F(0x24), a);
  }
  { GfxRecorteAnt ant = gfx_recorte_dentro(x, y, SPX_W, SPX_TOPO < H ? SPX_TOPO : H);
    GfxRect arte = { x, y, SPX_W, SPX_TOPO + 30.0f };
    const float pos[3] = { 0.0f, 0.32f, 0.7f };
    const unsigned base = DK_COR(0x12, 0x19, 0x26, 0);   // o azul-noite da prancha
    const unsigned cor[3] = { base | (unsigned)(255.0f * a), base | (unsigned)(238.0f * a), base };
    capaArte(arte, l->fundo[0] ? l->fundo : l->poster, 26.0f, a);
    gfx_degrade(arte, 26.0f, 1, 3, pos, cor);
    gfx_recorte_voltar(ant); }
  dkAroBranco(c, 26.0f, 0x28, a);
  { char meta[192];
    linhaMeta(l, meta, sizeof meta);
    dkTitulo(34, 600, l->titulo, NV_C_TEXT_PRIMARY, x + 30.0f, y + 36.0f, 400.0f, -0.7f, a);
    dkTexto(21, 500, meta, NV_C_GLASS_FG_88, x + 30.0f, y + 87.0f, 400.0f, a);
    if (l->progresso > 0) {
      GfxRect tr = { x + 30.0f, y + 122.0f, 226.0f, 5.0f };
      dkFundo(tr, 999.0f, NV_C_GLASS_SEG_ON, a);
      dkFundo((GfxRect){ tr.x, tr.y, tr.w * (float)l->progresso / 100.0f, tr.h }, 999.0f, NV_C_GLASS_FG, a);
    } }
  if (ca > 0.0f) ctx_inline_desenhar(x, y + SPX_TOPO, SPX_W, 0.0f, a * ca);
}
static void desenhaBlocoAberto(int i, float dx, float y, float a) {
  desenhaCartaoMenu(&linhas[i], SP_X + dx + 32.0f, y + 8.0f, a);
}
static void desenhaLinhaAberta(int i, float dx, float y, float a) {
  desenhaCartaoMenu(&linhas[i], SP_X + dx + 32.0f, y, a);
}

// GRADE DE POSTERES: o cartaz e o titulo embaixo. A superficie so existe no
// foco — em repouso a grade e so arte, que e o ponto do estilo.
// FOCO DE CARTAZ, o do app inteiro: a arte cresce 1,08 com a sombra neutra
// $flow00-shadow (y18, blur 40), sem aro nem luz colorida; os outros a 83 %.
// O cartaz grande (Dupla, Climas) cresce menos: ate 12 px por lado, para nao
// encostar nos filtros de cima nem no cartao vizinho.
static float dkCartazCresce(float h) { return fminf(0.06f, 24.0f / h); }
// As VIZINHAS da que tem foco escurecem com um veu na propria imagem: por transparencia o
// fundo vazava por elas. Sem foco na lista, nenhuma escurece.
static void dkVeuVizinha(GfxRect r, float raioPx, float v, float a) {
  float k = (1.0f - v) * focoSoma;
  if (k > .004f) gfx_cor(r, dkRaio(r, raioPx), GFX_TOK_RGB(NV_C_DOCK_VEU), 0.40f * k * a);
}
static GfxRect dkCartazFoco(GfxRect r, float raioPx, float v, float a) {
  float c = dkCartazCresce(r.h) * v;
  unsigned al = (unsigned)((float)(NV_C_FLOW00_SHADOW & 255u) * anim_clamp(v * a, 0.0f, 1.0f) + 0.5f);
  r.x -= r.w * c * 0.5f; r.y -= r.h * c * 0.5f;
  r.w *= 1.0f + c; r.h *= 1.0f + c;
  if (al) gfx_sombra_caixa(r, raioPx, 0.0f, 18.0f, 40.0f, (NV_C_FLOW00_SHADOW & ~255u) | al);
  return r;
}
// Quanto a base do cartaz desce ao crescer: o titulo de baixo acompanha.
static float dkCartazDesce(float h, float v) { return h * dkCartazCresce(h) * 0.5f * v; }
static void rotuloCelula(const char *s, float x, float y, float w, float v, float a) {
  if (v < 0.999f) dkTexto(21, 600, s, NV_C_TEXT_PRIMARY, x, y, w, a * (1.0f - v));
  if (v > 0.001f) dkTexto(21, 700, s, NV_C_TEXT_PRIMARY, x, y, w, a * v);
}
static void desenhaCelulaGrade(int i, float dx, float y, float a) {
  const SPLinha *l = &linhas[i];
  float v = focoVisual(animFoco[i]);
  float x = SP_X + dx + SP_PAD + l->lx, w = l->lw, h = l->lw * 1.5f;
  GfxRect poster = dkCartazFoco((GfxRect){ x, y, w, h }, 14.0f, v, a);
  capaArteLarg(poster, l->poster, 14.0f, w, a);
  dkVeuVizinha(poster, 14.0f, v, a);
  spAroFoco(poster, 14.0f / poster.h, 2.0f, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), v * a);
  if (!gradeMini()) rotuloCelula(l->titulo, x, y + h + 8.0f + dkCartazDesce(h, v), w, v, a);
}

// CARTOES PAISAGEM: a arte 16:9 do catalogo (o cartaz recortado quando ela
// nao veio), o titulo e uma linha de apoio — o que falta, quando ha progresso;
// senao tipo e ano.
static void desenhaCelulaPaisagem(int i, float dx, float y, float a) {
  const SPLinha *l = &linhas[i];
  float v = focoVisual(animFoco[i]);
  float x = SP_X + dx + SP_PAD + l->lx;
  char apoio[192];
  GfxRect img = dkCartazFoco((GfxRect){ x, y, SPP_W, SPP_IMG_H }, 14.0f, v, a);
  capaArteLarg(img, l->fundo[0] ? l->fundo : l->poster, 14.0f, SPP_W, a);
  dkVeuVizinha(img, 14.0f, v, a);
  spAroFoco(img, 14.0f / img.h, 2.0f, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), v * a);
  // D2-03: so o dado ("T2 E4 · 22 min restantes", "2016 · 116 min").
  if (!linhaPonto(l, apoio, sizeof apoio)) snprintf(apoio, sizeof apoio, "%s", l->meta[0] ? l->meta : i18n(tipoRotulo(l)));
  y += dkCartazDesce(SPP_IMG_H, v);
  rotuloCelula(l->titulo, x, y + SPP_IMG_H + 5.0f, SPP_W, v, a);
  dkTexto(20, 500, apoio, NV_C_GLASS_FG_66, x, y + SPP_IMG_H + 35.0f, SPP_W, a);
}

// A LINHA DE SALVOS, na gramatica da ilha: o cartaz e a coisa (fica a
// esquerda, onde o feed poe o rosto), o titulo em 24 semibold, o que ele e em
// 19 a 62 % ("Série · 2016 · IMDb 8,7 · Kids") e o andar de baixo em 15 —
// quando foi salvo, ou o trilho fino com o que falta. Os SELOS em pilula
// (tipo, ano, IMDb amarelo) sairam: o mockup escreve qualidade como texto, e
// tres pilulas por linha eram o "menos polido" que o dono apontou.
static int linhaDono;
static void desenhaLinhaAberta(int i, float dx, float y, float a);
static void desenhaBlocoAberto(int i, float dx, float y, float a);
// A LINHA DE SALVOS (D1-01 vgCDw): cartaz de 64x96, titulo 26/600, o apoio em
// 20/500 $glass-fg-66 e, em progresso, a barra de 4 na largura do texto.
static int linhaDono;
static void desenhaLinhaAberta(int i, float dx, float y, float a);
static void desenhaBlocoAberto(int i, float dx, float y, float a);
static void desenhaLinha(int i, float dx, float y, float a) {
  const SPLinha *l = &linhas[i];
  float rx = SP_X + dx + SP_LINHA_X, tx = rx + SV_TEXTO_X, tw = SP_LINHA_W - SV_TEXTO_X - SV_PAD_H;
  char meta[256];
  GfxRect r = { rx, y, SP_LINHA_W, SV_LINHA_H };
  GfxRect poster = { rx + SV_PAD_H, y + SV_PAD_V, SV_POSTER_W, SV_POSTER_H };
  // Sem duracao confiavel, nem barra nem estimativa.
  int barra = l->progresso > 0 && l->progresso < 100 && l->restanteMin > 0;
  if (i == expIdx() && !linhaDono) {
    desenhaLinhaAberta(i, dx, y, a);
    return;
  }
  if (!linhaDono) {
    superficieItem(r, SP_LINHA_RAIO / SV_LINHA_H, animFoco[i], a);
    // D1-09: com o controle no cabecalho, a linha para onde o Baixo volta fica
    // marcada em $glass-seg. Vindo dos chips, e a primeira.
    if (i == (focoOrigem > 0 ? focoOrigem : 0) && focoMemoria() > 0.01f)
      dkFundo(r, SP_LINHA_RAIO, NV_C_GLASS_SEG, focoMemoria() * a);
  }
  capaArteLarg(dkPerto(poster, linhaDono ? 0.0f : animFoco[i], 1.06f), l->poster, (float)NV_R_COMPACT, SV_POSTER_W, a);
  linhaMeta(l, meta, sizeof meta);
  { float ty = y + (barra ? 28.0f : 32.0f);
    dkTexto(25, 500, l->titulo, NV_C_TEXT_PRIMARY, tx, ty, tw, a);
    dkTexto(20, 500, meta, dkApoio(NV_C_GLASS_FG_66, linhaDono ? 0.0f : animFoco[i]), tx, ty + 35.0f, tw, a);
    if (barra) {
      GfxRect t = { tx, ty + 63.0f, tw, SV_BARRA_H };
      float w = tw * (float)l->progresso / 100.0f;
      dkFundo(t, 999.0f, NV_C_GLASS_SEG_ON, a);
      // O GESTO DE SALVOS: a barra se desenha em 900 ms quando a linha ganha o foco.
      if (i == foco && !linhaDono && !ajustes_animacoes_reduzidas()) w *= anim_suave(anim_clamp((float)(SDL_GetTicks() - focoEm) / 900.0f, 0, 1));
      t.w = w < SV_BARRA_H ? SV_BARRA_H : roundf(w);
      dkFundo(t, 999.0f, dkPapel > 0.5f ? DP_TINTA(255) : NV_C_HOME21_C_A4BBFF, a);
    } }
}

// Uma linha da aba Social: cartaz, titulo, a CARA e o nome de quem mandou,
// filme-ou-serie, a nota do IMDb, a frase — e, quando ainda nao foi lida, a
// barra de acento na borda esquerda.
//
// O cartaz e a MESMA tex_cache do resto do app; a recomendacao guarda a URL do
// poster, a do avatar e a nota no proprio arquivo (recomenda.h), entao a linha
// se desenha sem depender do catalogo. ISSO E O PONTO: o titulo recomendado
// costuma NAO estar no catalogo de quem recebe — se a nota fosse procurada
// ali, ela apareceria justamente nas linhas em que menos importa.
//
// AS QUATRO FAIXAS, dentro dos 138px do cartaz:
//   +0    titulo                       (TXT_CALLOUT, 28)
//   +38   disco de 30 + "Nome · há 2 h"
//   +76   selos: [Filme] [IMDb 8,3]    (REC_SELO_H = 30)
//   +108  a frase entre aspas          (TXT_CAPTION, 22)

// `linha` e a posicao na lista da aba (de onde sai a animacao de foco) e `idx`
// a posicao na lista de recomendacoes. Os dois coincidem hoje — as
// recomendacoes vem primeiro — e sao parametros separados para que continuem
// coincidindo por construcao e nao por sorte no dia em que algo entrar antes.
static void desenhaRecLinha(int linha, int idx, float dx, float y, float a, Uint32 agora) {
  const RecItem *r = &recs[idx];
  float f = (linha >= 0 && linha < SP_MAX) ? animFoco[linha] : 0.0f;
  float x0 = SP_X + dx + 32.0f, tx = x0 + 74.0f;
  char l3[320];
  int pct, te, ee, est;
  superficieItem((GfxRect){ x0, y, 696.0f, 84.0f }, SP_LINHA_RAIO / 84.0f, f, a);
  // "NAO LIDA" e um ponto claro antes do rosto (B7-03).
  if (!r->visto) dkFundo((GfxRect){ x0 + 1.0f, y + 38.0f, 8.0f, 8.0f }, 4.0f, NV_C_GLASS_FG, a);
  rostoIlha(dkPerto((GfxRect){ x0 + 12.0f, y + 18.0f, 48.0f, 48.0f }, f, 1.16f), r->deAvatar, r->deNome, r->de, 0, a, agora);
  capaDeitadaIlha((GfxRect){ x0 + 548.0f, y + 4.0f, 136.0f, 77.0f }, r->imdb, r->poster, a);
  // QUANDO, O MEU ESTADO NO QUE ME MANDARAM (tela A: "Você começou · T1E3")
  // e a frase dele entre aspas.
  rec_quando_texto(l3, sizeof l3, r->criado);
  if (l3[0] >= 'a' && l3[0] <= 'z') l3[0] = (char)(l3[0] - 32);
  est = socialvis_meu_estado(r->imdb, &pct, &te, &ee);
  if (recVista[idx]) {
    const RecResp *rr = &recResp[idx];
    juntar(l3, sizeof l3, i18n("Você assistiu"));
    juntar(l3, sizeof l3, rr->reacao == 1 ? i18n("Gostou") : rr->reacao == 0 ? i18n("Mais ou menos")
                         : rr->reacao == -1 ? i18n("Não gostou") : "");
    if (rr->texto[0]) {
      char fr[96];
      snprintf(fr, sizeof fr, "\xe2\x80\x9c%s\xe2\x80\x9d", rr->texto);
      juntar(l3, sizeof l3, fr);
    }
  } else if (est == 2) juntar(l3, sizeof l3, i18n("Você viu"));
  else if (est == 1) {
    char d[64];
    if (te > 0 && ee > 0) {
      char ep[24];
      snprintf(ep, sizeof ep, i18n("T%dE%d"), te, ee);
      snprintf(d, sizeof d, "%s %s", i18n("Você começou"), ep);
    } else snprintf(d, sizeof d, "%s %d%%", i18n("Você começou"), pct);
    juntar(l3, sizeof l3, d);
  }
  { const char *frase = rec_frase(r);
    if (frase[0]) {
      char fr[200];
      snprintf(fr, sizeof fr, "\xe2\x80\x9c%s\xe2\x80\x9d", frase);
      juntar(l3, sizeof l3, fr);
    } }
  { float nw = dkTexto(21, 700, r->deNome, NV_C_GLASS_FG, tx, y + 2.0f, 340.0f, a);
    dkTexto(21, 400, i18n("indicou"), NV_C_GLASS_FG_66, tx + nw + 6.0f, y + 2.0f, 460.0f - nw - 6.0f, a);
    dkTexto(21, 500, r->titulo, NV_C_GLASS_FG, tx, y + 30.0f, 460.0f, a);
    dkTexto(20, 400, l3, NV_C_GLASS_FG_62, tx, y + 58.0f, 460.0f, a); }
}

// A LINHA DE ABAS. Sem animacao de cor de proposito: a cor faz parte da chave
// do cache de linhas de text.c, e uma cor por quadro cria uma rasterizacao TTF
// e uma textura GL por quadro — estourado o orcamento, a linha simplesmente
// NAO E DESENHADA (ver a nota longa em ctxmenu.c). O foco aparece no anel, que
// e geometria e nao custa texto.
// Largura da faixa de abas, para a contagem do cabecalho parar antes dela.
// AS ABAS SAO UM SELETOR SEGMENTADO (Glass UI, mockup "ilha" tela 3; o mesmo
// seletor de addon da folha de Fontes): um conteiner pilula em branco a 5 %
// (solido: cinza opaco), a aba aberta num segmento um degrau mais claro e, com
// o D-pad na faixa, esse segmento vira a pilula cheia no acento (foco de botao).
// Era rotulo solto com um traco de acento embaixo da aba aberta: lia como
// texto, nao como controle, e o traco gastava o acento num estado que a
// superficie ja diz.
#define SP_SEG_PAD   4.0f
static const char *rotuloAba(int i) {
  return i == SP_ABA_SENSE ? "Sense"
       : i == SP_ABA_SALVOS ? "Salvos" : i == SP_ABA_ATIVIDADE ? "Atividade"
       : i == SP_ABA_SOCIAL ? "Amigos" : i == SP_ABA_AGENDA ? "Agenda" : "Avisos";
}
// MARCA DO SENSE: a estrela de quatro pontas vazada no disco branco-azul
// (sense-o1-mark-v1), a mesma da ilha e do Para agora. Sem shader, o glifo.
static void senseMarca(GfxRect r, float a) {
  if (!gfx_sense_fluxo(r, r.w * 0.5f, 0.0f, 5, a))
    gfx_icone(r, "aj_sparkle", 1, 1, 1, a);
}
static const char *iconeAba(int i) {
  return i == SP_ABA_SENSE ? "aj_sparkles"
       : i == SP_ABA_SALVOS ? "aj_bookmark" : i == SP_ABA_ATIVIDADE ? "aj_activity"
       : i == SP_ABA_SOCIAL ? "aj_users" : i == SP_ABA_AGENDA ? "aj_calendar" : "aj_bell";
}
// PONTEIRO (#99) NA FAIXA DE ABAS, NA BARRA DE CHIPS E NAS LINHAS DAS OUTRAS
// ABAS. Tudo pelas variaveis das setas: passar por cima da faixa poe o foco
// nela (SP_FOCO_ABAS; o lapis com editLapis), um chip poe SP_FOCO_BARRA e
// barraFoco, uma linha de Atividade/Agenda/Avisos/Amigos poe `foco`. O clique
// numa aba TROCA para ela (a seta tambem troca na hora, sem OK); no lapis, num
// chip ou numa linha, o clique e o OK de sempre. So com o painel assentado
// (spPont, em desenharPainel) e sem escolha, teclado ou edicao por cima.
static int spPont;
static int spPontVale(void) { return aberto && !pop && !tecladoPara && !editando && !ctx_aberto(); }
#ifdef NV_TOUCH_UI
/* The identity is stable across redraws, but a changed request, profile or
 * account state cannot inherit an older target's action. */
static int toqueSocialAtual(int i, SpToqueSocial *s) {
  if (i < 0 || i >= nSocial) return 0;
  memset(s, 0, sizeof *s);
  s->tipo = social[i].tipo; s->indice = social[i].idx; s->perfil = perfis_ativo();
  if (s->tipo == SPS_PEDIDO) {
    if (s->indice < 0 || s->indice >= nPeds || !peds[s->indice].pub[0] || pedJaFeito(peds[s->indice].pub)) return 0;
    snprintf(s->id, sizeof s->id, "%s", peds[s->indice].pub);
    return 1;
  }
#if SP_V2
  if (s->tipo == SPS_ALCANCE) { s->estado = recomenda_alcance(); return 1; }
  if (spsConta(s->tipo)) {
    s->confirma = identConfirma;
    if (s->tipo == SPS_IDENT) {
      s->estado = recomenda_identidade_situacao(); s->operacao = recomenda_identidade_op();
      snprintf(s->id, sizeof s->id, "%s", recomenda_identidade_trakt());
    } else {
      int prov = s->tipo == SPS_SIMKL ? REC_IDENT_SIMKL : REC_IDENT_LETTERBOXD;
      s->estado = recomenda_identidade_estado(prov); s->operacao = recomenda_identidade_op_de(prov);
      if (prov == REC_IDENT_LETTERBOXD)
        snprintf(s->id, sizeof s->id, "%s", recomenda_identidade_usuario_letterboxd());
    }
    return 1;
  }
#endif
  return 0;
}
static int toqueSocialPode(void) {
  return telefoneui_ativo() && spPontVale() && aba == SP_ABA_SOCIAL &&
         entrada > .999f && trocaT >= .999f && !reacao_painel_aberta() && !teclado_aberto();
}
static int toqueSocialVale(int i, int b) {
  SpToqueSocial atual, anterior;
  if (!toqueSocialPode() || b < 3 || i < 0 || i >= nSocial ||
      toqueSocial[i].token != (unsigned)b / 3 || !toqueSocialAtual(i, &atual)) return 0;
  anterior = toqueSocial[i]; anterior.token = 0;
  if ((atual.tipo == SPS_PEDIDO && b % 3 > 1) || (spsConta(atual.tipo) && b % 3)) return 0;
  return !memcmp(&atual, &anterior, sizeof atual);
}
static void toqueSocialFocar(int i, int b) {
  if (!toqueSocialVale(i, b)) return;
  foco = i; editLapis = 0; okDesde = 0;
  if (social[i].tipo == SPS_PEDIDO) pedCol = b % 3;
  else if (social[i].tipo == SPS_ALCANCE) alcCol = b % 3;
}
static void toqueSocialAtivar(int i, int b) {
  if (!toqueSocialVale(i, b)) return;
  toqueSocialFocar(i, b);
  okSocial();
}
static void toqueSocialAlvo(int i, int coluna, GfxRect r) {
  SpToqueSocial atual, anterior;
  if (!spPont || !toqueSocialPode() || !toqueSocialAtual(i, &atual)) return;
  anterior = toqueSocial[i]; anterior.token = 0;
  if (!toqueSocial[i].token || memcmp(&atual, &anterior, sizeof atual)) {
    if (++toqueSocialToken > 100000000u) toqueSocialToken = 1;
    atual.token = toqueSocialToken; toqueSocial[i] = atual;
  }
  ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, listaTopo(), listaBase(),
                     toqueSocialFocar, toqueSocialAtivar, i, (int)toqueSocial[i].token * 3 + coluna);
}
static float toquePainelMax(void) {
  int n = nVisiveis(), i = n - 1;
  float fim = 0;
  if (aba == SP_ABA_SALVOS) {
    fim = alturaConteudo;
    if (expIdx() >= 0) fim += sorg_estilo() == SORG_ESTILO_LISTA ? expExtra() : expExtraBloco();
  } else if (n > 0) {
    fim = topoDe(i);
    if (aba == SP_ABA_SOCIAL) fim += socialAlt(socialIni(i));
    else if (aba == SP_ABA_SENSE) fim += senseAltLinha(i);
    else if (aba == SP_ABA_ATIVIDADE) fim += SPA_H;
    else if (aba == SP_ABA_AGENDA) fim += 56.0f;
    else if (aba == SP_ABA_AVISOS) fim += avDockH(i);
  }
  return fmaxf(0, fim + 2 * SP_FOCO_AR - (listaBase() - listaTopo()));
}
static int toquePainelRolar(const PonteiroRolagem *e) {
  int r;
  if (!spPontVale() && !(telefoneui_ativo() && aberto && !pop && !tecladoPara &&
      !editando && !reacao_painel_aberta() && ctx_inline_painel_ativo())) return 0;
  r = toquerol_evento(&toquePainel, e);
  if (r) { velY = 0; okDesde = 0; }
  return r;
}
static int toquePopRolar(const PonteiroRolagem *e) {
  if (!aberto || !pop) return 0;
  return toquerol_evento(&toquePop, e);
}
static int toqueEditarRolar(const PonteiroRolagem *e) {
  if (!aberto || !editando) return 0;
  return toquerol_evento(&toqueEditar, e);
}
static void toquePopFocar(int i, int b) { (void)b; if (i >= 0 && i < popN) popFoco = i; }
static void toquePopOk(int i, int b) { toquePopFocar(i, b); popOk(); }
#endif
static void ponteiroAbasFoco(int i, int lapis) {
  (void)i;
  if (!spPontVale() || !temAbas() || (foco == SP_FOCO_ABAS && editLapis == lapis)) return;
  foco = SP_FOCO_ABAS; editLapis = lapis; faixaExpandida = 1;
}
static void ponteiroAbaAbrir(int i, int b) {
  (void)b;
  if (!spPontVale() || !temAbas() || i < 0 || i >= SP_ABA_N || !abaNaFaixa(i)) return;
  if (i != aba) trocarAba(i);
  foco = SP_FOCO_ABAS; editLapis = 0; faixaExpandida = 1;
}
static void ponteiroLapisAbrir(int i, int b) {
  (void)i; (void)b;
  if (!spPontVale() || !temAbas()) return;
  abrirEditar();
}
static void ponteiroAgMes(int lin, int chip) { agMesLin = lin; if (lin == 1) agMesChip = chip; }
static void ponteiroAgMesOk(int lin, int chip) { ponteiroAgMes(lin, chip); agMesOk(); }
static void ponteiroChip(int k, int b) {
  (void)b;
  if (!spPontVale() || !temBarra() || k < 0 || k >= nChips() || (foco == SP_FOCO_BARRA && barraFoco == k)) return;
  foco = SP_FOCO_BARRA; barraFoco = k; editLapis = 0; faixaExpandida = 0;
}
static void ponteiroLinhaAba(int i, int b) {
  if (aba == SP_ABA_AVISOS && avisosConf) { if (b == 1 || b == 2) avisosConf = b; return; }   /* D5-07 */
  if (!spPontVale() || aba == SP_ABA_SALVOS || i < 0 || i >= nVisiveis() || i == foco) return;
  foco = i; editLapis = 0; faixaExpandida = 0;
}

// A FAIXA DE ABAS na linha do titulo, a direita dele: um seletor segmentado
// compacto (icone + contagem), a aba aberta num segmento um degrau mais claro
// e, com o D-pad na faixa, esse segmento vira a pilula clara com a tinta escura
// (foco de botao). O NOME da aba aberta e o titulo grande; as outras se leem pelo
// icone e pela posicao. No fim, o lapis (Editar). Sem animacao de cor de
// proposito: a cor faz parte da chave do cache de linhas de text.c.
// BARRA DE ABAS DA PRANCHA (D1/D8-11, MCmkG): pilula de 50 de altura com 5 de
// margem, itens de 44x40 a 2 px um do outro, icones de 21 (a marca do Sense em
// 24). Sem cor de realce nem aro; com o foco na barra o item ativo vira a pilula clara.
#define D1_ITEM_W 44.0f
#define D1_ITEM_H 40.0f
#define D1_GAP     2.0f
#define D1_PAD     5.0f
static int abasD1N(void) {
  int n = editando ? 0 : 1;   /* o lapis (some na edicao, D1-03) */
  for (int pos = 0; pos < SP_ABA_N; pos++) if (abaNaFaixa(abaOrdem[pos])) n++;
  return n;
}
// FAIXA DE ABAS (D1-07 em repouso, D1-09 aberta). Em repouso: pilula de 50 com
// 5 de margem, segmentos de 44x40 a 2 um do outro e icones de 21 em $glass-fg-66;
// a aba ativa em $glass-seg-on com o icone em $glass-fg. Com o foco nela a faixa
// abre: 56 de altura, segmentos de 50x46 e o segmento em foco na pilula clara. As
// duas medidas se misturam na mola do foco (animFaixa).
static float faixaMist(float repouso, float aberta) { return repouso + (aberta - repouso) * animFaixa; }
// Quanto a aba esta aberta (0 a 1): acende e apaga no lugar.
static float abaAcesa(int i) {
  static char dono;
  return foco_vivo(&dono, i, !editando && i == aba);
}
static float abasLarguraD1(void) {
  int n = abasD1N();
  return D1_PAD * 2.0f + (float)n * faixaMist(D1_ITEM_W, 50.0f) + (float)(n - 1) * D1_GAP;
}
// O simbolo do Sense fica FORA da imagem pronta da Dock (folhaPreparar): na C9
// (Mali-G71) ele saia da pintura da folha como um quadrado cheio em 13% dos
// preparos, e a copia repetia o defeito em toda reabertura. Ali so se guarda o
// lugar dele, e a abertura o desenha vivo por cima da imagem.
static int folhaPintando;
static GfxRect folhaSense;     // na pose final, sem deslize; w = 0: sem simbolo
static void desenhaAbas(float dx, float a, float larguraDisp) {
  static char donoFoco;
  (void)larguraDisp;
  const float w0 = abasLarguraD1(), h0 = faixaMist(50.0f, 56.0f);
  const float iw = faixaMist(D1_ITEM_W, 50.0f), ih = faixaMist(D1_ITEM_H, 46.0f);
  const float x0 = SP_X + dx + SP_W - 32.0f - w0, y0 = SP_CAB_Y + (SP_CAB_H - h0) * 0.5f;
  GfxRect caixa = { x0, y0, w0, h0 };
  dkFundo(caixa, 32.0f, NV_C_GLASS_SEG, a);
  dkAroBranco(caixa, 32.0f, 0x14, a);
  float x = x0 + D1_PAD;
  for (int pos = 0; pos <= SP_ABA_N; pos++) {
    int lapis = (pos == SP_ABA_N);
    int i = lapis ? -1 : abaOrdem[pos];
    if (!lapis && !abaNaFaixa(i)) continue;
    if (lapis && editando) continue;
    int focada = foco == SP_FOCO_ABAS && !focoTitulo && !editando && (lapis ? editLapis : (i == aba && !editLapis));
    float liga = lapis ? 0.0f : abaAcesa(i), fz = foco_vivo(&donoFoco, lapis ? SP_ABA_N : i, focada);
    GfxRect p = { x, y0 + D1_PAD, iw, ih };
    if (spPont) ponteiro_alvo(p.x, y0, p.w, h0, ponteiroAbasFoco,
                              lapis ? ponteiroLapisAbrir : ponteiroAbaAbrir, i, lapis);
    if (liga > 0.004f) dkFundo(p, 24.0f, NV_C_GLASS_SEG_ON, a * liga * (1.0f - fz));
    dkFocoSeg(p, 24.0f, fz, a);
    unsigned tinta = tintaEntre(NV_C_GLASS_FG_66, NV_C_GLASS_FG, liga);
    float py = p.y + (p.h - 21.0f) * 0.5f, ix = p.x + (p.w - 21.0f) * 0.5f;
    if (i == SP_ABA_SENSE && folhaPintando) folhaSense = (GfxRect){ ix - dx, py, 21.0f, 21.0f };
    else if (i == SP_ABA_SENSE) senseMarca((GfxRect){ ix, py, 21.0f, 21.0f }, a);
    else dkIconeFoco(lapis ? "aj_pencil" : iconeAba(i), ix, py, 21.0f, tinta, fz, a);
    x += p.w + D1_GAP;
  }
}

// A BARRA DE OPCOES. Cada pilula diz O QUE ela muda (rotulo pequeno em cima)
// e O QUE VALE AGORA (embaixo, na tinta principal): "Ordenar / Recentes". A
// ultima e a porta das categorias. Mesma superficie e mesmo foco das linhas,
// e por isso o mesmo vidro quando o vidro esta ligado.
static void chipTextos(int k, const char **cap, const char **val, const char **icone,
                       char *buf, size_t tam) {
  *cap = NULL; *val = NULL; *icone = NULL;
  if (aba == SP_ABA_SOCIAL) { *cap = "Organizar"; *val = SOCIAL_CURTO[sorg_social()]; return; }
  switch (k) {
    case SPB_ORDEM:  *cap = "Ordenar"; *val = ORDEM_CURTO[sorg_ordem()]; break;
    case SPB_GRUPO:  *cap = "Agrupar"; *val = GRUPO_CURTO[sorg_grupo()]; break;
    case SPB_ESTILO: *cap = "Estilo";  *val = ESTILO_CURTO[sorg_estilo()];
                     *icone = ESTILO_ICONE[sorg_estilo()]; break;
    default:
      if (sorg_n_categorias() < 1) { *val = "Nova categoria"; *icone = "mais"; }
      else {
        *cap = "Categorias";
        snprintf(buf, tam, "%d", sorg_n_categorias());
        *val = buf; *icone = "aj_folders";
      }
      break;
  }
}
/* atualizacao 15/12 §1 (IGnHx): o chip de uma linha mostra o valor atual
   com icone e seta: Recentes, Sem grupos, Lista/Grade, Categorias. */
// CHIP DA FAIXA DE OPCOES (D1-01): 44 de altura, recuo de 14, texto 20/500. O
// de ordenar fica em $glass-seg-on com as setas na frente; os outros mostram o
// valor atual e a seta de abrir; sem nenhuma categoria criada, o ultimo e so
// "+ Categoria", sem fundo.
typedef struct { const char *val, *icone; int seta, cheio, vazado; } ChipD1;
static ChipD1 chipD1(int k) {
  ChipD1 c = { "", NULL, 1, 0, 0 };
  if (aba == SP_ABA_SOCIAL) { c.val = SOCIAL_CURTO[sorg_social()]; c.icone = "aj_arrow-up-down"; c.cheio = 1; return c; }
  switch (k) {
    case SPB_ACHAR:  c.icone = "aj_search"; c.seta = 0; break;
    case SPB_ORDEM:  c.val = ORDEM_CURTO[sorg_ordem()]; c.icone = "aj_arrow-up-down"; c.seta = 0; c.cheio = 1; break;
    case SPB_GRUPO:  c.val = GRUPO_CURTO[sorg_grupo()]; break;
    case SPB_ESTILO: c.val = ESTILO_CURTO[sorg_estilo()]; break;
    default:
      if (sorg_n_categorias() < 1) { c.val = "Categoria"; c.icone = "aj_plus"; c.seta = 0; c.vazado = 1; }
      else {   // como os outros, o valor de agora: com filtro, a categoria escolhida
        const char *cat = catFiltro > 0 ? sorg_categoria_nome_id(catFiltro) : NULL;
        c.val = cat && cat[0] ? cat : "Categorias";
      }
      break;
  }
  return c;
}

#ifdef NV_TOUCH_UI
static float barraTelefone(GfxRect *rects) {
  float x = 0, y = 0, altura = 0;
  for (int k = 0; k < nChips(); k++) {
    const char *cap, *val, *icone; char buf[24];
    chipTextos(k, &cap, &val, &icone, buf, sizeof buf);
    TxtLinha t = txt_linha(TXT_ILHA_SEG, i18n(val), 0, 0, 0, 255);
    float w = t.w, cw = cap ? caixaAltaIlha(cap, 0, 0, 0, -1, 0, 0) : 0;
    if (cw > w) w = cw;
    w = fminf(SP_INTERNO, w + 44 + (icone ? 30 : 0));
    float livre = w - 44 - (icone ? 30 : 0), lead = t.h + 2;
    float th = t.w > livre ? txt_bloco(TXT_ILHA_SEG, i18n(val), 0, 0, 0, -1, 0, livre, lead, 0, 0) : t.h;
    float h = fmaxf(SP_OPC_H, th + (cap ? 19 : 0) + 16);
    if (x > 0 && x + w > SP_INTERNO) { x = 0; y += altura + NV_CTRL_VAO; altura = 0; }
    if (rects) rects[k] = (GfxRect){SP_X + SP_PAD + x, SP_OPC_Y + y, w, h};
    x += w + NV_CTRL_VAO; if (h > altura) altura = h;
  }
  return y + altura;
}
#endif
static float barraAltura(void) {
#ifdef NV_TOUCH_UI
  if (telefoneui_ativo()) return barraTelefone(NULL);
#endif
  return SP_OPC_H;
}

// Os chips da ilha (".chip" do mockup): 56 de altura, branco a 8 % (solido
// #24262c), o valor em 19 semibold a 85 % e o rotulo do que ele muda em
// caixa alta pequena a 45 % por cima — "ORDENAR / Recentes". Foco = pilula
// cheia no acento (botaoSup), como os chips da folha de Fontes.
/* atualizacao 15/12 §1: faixa de chips D2. Altura 44, intervalo 10, chip =
   14 + icone 20 + 8 + valor 18/500 + 8 + seta 16 + 14. Em excesso a faixa
   rola para mostrar o chip focado inteiro; recorte sem fade sobre o rotulo. */
static float barraRol, barraRolV;
// Em excesso a faixa rola para mostrar o chip focado inteiro.
static float barraRol, barraRolV;
static float chipD1Largura(int k) {
  ChipD1 c = chipD1(k);
  if (!c.val[0]) return SP_OPC_H;   // so o icone: redondo
  return 28.0f + dkLargura(20, 500, i18n(c.val)) + (c.icone ? 22.0f : 0.0f) + (c.seta ? 20.0f : 0.0f);
}
// O CAMPO DE ACHAR: 60 de altura, a contagem a direita, Falar e Pelo celular redondos.
static void desenhaAchar(float dx, float a) {
  int n = nChips();
  float x0 = SP_X + dx + 32.0f, w = SP_INTERNO_D2 - (float)(n - 1) * 72.0f, v = focoVisual(animBarra[ACH_CAMPO]), lw = -3.0f, cw;
  GfxRect cp = { x0, SP_OPC_Y, w, 60.0f };
  char q[48];
  dkFundo(cp, 30.0f, DK_VIDRO, (1.0f - v) * a);
  dkFio(cp, 30.0f, (1.0f - v) * a);
  dkCampo(cp, 30.0f, "aj_search", 44.0f, v, a);
  snprintf(q, sizeof q, i18n("%d de %d"), nLinhas, nSalvosTodos);
  cw = dkLargura(20, 500, q);
  dkTextoEm(20, 500, q, NV_C_GLASS_FG_88, cp.x + w - 24.0f - cw, cp.y, cp.h, 0.0f, a);
  if (acharTxt[0]) lw = dkTextoEm(25, 600, acharTxt, NV_C_TEXT_PRIMARY, cp.x + 68.0f, cp.y, cp.h, w - 68.0f - cw - 48.0f, a);
  else dkTextoEm(21, 500, i18n("Achar em Salvos"), NV_C_GLASS_FG_66, cp.x + 72.0f, cp.y, cp.h, 0.0f, a);
  dkBranco((GfxRect){ cp.x + 71.0f + lw, cp.y + 15.0f, 3.0f, 30.0f }, 2.0f, 0xFF, v * a);
  if (spPont) ponteiro_alvo(cp.x, cp.y, cp.w, cp.h, ponteiroChip, NULL, 0, 0);
  for (int k = 1; k < n; k++) {
    GfxRect b = { x0 + SP_INTERNO_D2 - 60.0f - (float)(n - 1 - k) * 72.0f, cp.y, 60.0f, 60.0f };
    float f = animBarra[k];
    if (spPont) ponteiro_alvo(b.x, b.y, b.w, b.h, ponteiroChip, NULL, k, 0);
    botaoSup(dkPerto(b, f, 1.06f), 0.5f, f, a);
    dkIconeBotao(acharItem(k) == ACH_VOZ ? "aj_mic" : "aj_smartphone", b.x + 18.5f, b.y + 18.5f, 23.0f, focoVisual(f), a);
  }
}
static void desenhaBarraD1(float dx, float a) {
  int k, n = nChips();
  float xs[SPB_N], ws[SPB_N], tot = 0.0f, alvo = barraRol;
  if (acharModo()) { desenhaAchar(dx, a); return; }
  for (int p = 0; p < n; p++) { k = barraEm(p); ws[k] = chipD1Largura(k); xs[k] = tot; tot += ws[k] + 8.0f; }
  tot -= 8.0f;
  if (tot <= SP_INTERNO_D2) alvo = 0.0f;
  else if (barraFoco >= 0 && barraFoco < n) {
    if (xs[barraFoco] + ws[barraFoco] - alvo > SP_INTERNO_D2) alvo = xs[barraFoco] + ws[barraFoco] - SP_INTERNO_D2;
    if (xs[barraFoco] < alvo) alvo = xs[barraFoco];
    if (alvo > tot - SP_INTERNO_D2) alvo = tot - SP_INTERNO_D2;
  }
  barraRol = ajustes_animacoes_reduzidas() || anim_dt_quadro <= 0.0f ? alvo
           : anim_mola2(&barraRolV, barraRol, alvo, anim_dt_quadro, NV_MOLA2_SCROLL);
  if (fabsf(alvo - barraRol) < 0.5f) barraRol = alvo;
  float x0 = SP_X + dx + 32.0f;
  GfxRecorteAnt rAnt = gfx_recorte_dentro(x0 - 2.0f, SP_OPC_Y - 4.0f, SP_INTERNO_D2 + 4.0f, SP_OPC_H + 8.0f);
  for (k = 0; k < n; k++) {
    ChipD1 c = chipD1(k);
    // O chip dono da escolha: a pilula clara apaga na mola enquanto ele acende.
    float dono = popDoChip && k == barraFoco ? anim_suave(popEntrada) : 0.0f;
    int aberto1 = pop && popDoChip && k == barraFoco;
    float v = focoVisual(animBarra[k]), tx;
    GfxRect r = { x0 + xs[k] - barraRol, SP_OPC_Y, ws[k], SP_OPC_H };
    unsigned tinta = c.cheio ? NV_C_GLASS_FG : tintaEntre(NV_C_GLASS_FG_88, NV_C_GLASS_FG, dono);
    if (spPont) ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroChip, NULL, k, 0);
    if (k == barraFoco) popChipR = r;
    { float cheio = c.cheio ? 1.0f : dono;
      dkFundo(r, 999.0f, DK_ESCOLHIDO, a * (1.0f - v) * cheio);
      if (!c.vazado) {
        dkFundo(r, 999.0f, DK_VIDRO, a * (1.0f - v) * (1.0f - cheio));
        dkFio(r, 999.0f, a * (1.0f - v));
      } }
    // Cada chip sobe no lugar, com o conteudo dele.
    GfxTransforma tr = gfx_transforma_ler();
    if (!ajustes_animacoes_reduzidas()) gfx_transformar_sobre(r.x + r.w * 0.5f, r.y + r.h * 0.5f, 1.0f + fminf(0.06f, 6.0f / r.w) * animBarra[k], 0, 0);
    dkFocoSeg(r, 999.0f, v, a);
    if (!c.val[0]) { dkIconeFoco(c.icone, r.x + (r.w - 20.0f) * 0.5f, r.y + (r.h - 20.0f) * 0.5f, 20.0f, tinta, v, a); gfx_transforma_por(tr); continue; }
    tx = r.x + 14.0f;
    if (c.icone) { dkIconeFoco(c.icone, tx, r.y + 14.0f, 16.0f, tinta, v, a); tx += 22.0f; }
    tx += dkTextoFoco(20, 500, i18n(c.val), tinta, tx, r.y, r.h, 0.0f, v, a);
    if (c.seta) dkIconeFoco(aberto1 ? "aj_chevron-up" : "aj_chevron-down", tx + 6.0f, r.y + 15.0f, 14.0f,
                            tintaEntre(NV_C_GLASS_FG_66, NV_C_GLASS_FG, dono), v, a);
    gfx_transforma_por(tr);
  }
  gfx_recorte_voltar(rAnt);
}
static void desenhaSemRede(float dx, float a) {
  GfxRect c = { SP_X + dx + 32.0f, SP_LISTA_Y + SP_FOCO_AR, 696.0f, 80.0f };
  const char *rot = i18n("Tentar");
  GfxRect b = { 0, c.y + 12.0f, agBotaoLargura("aj_rotate-cw", rot), 56.0f };
  char t[160];
  b.x = c.x + c.w - 16.0f - b.w;
  dkBranco(c, 20.0f, 0x08, a);
  dkAroBranco(c, 20.0f, 0x14, a);
  dkIcone("aj_cloud-off", c.x + 16.0f, c.y + 30.0f, 20.0f, NV_C_PRESSURE_WARN, a);
  if (redeBoaEm) {
    char h[16];
    struct tm tm;
    localtime_r(&redeBoaEm, &tm);
    snprintf(h, sizeof h, "%02d:%02d", tm.tm_hour, tm.tm_min);
    snprintf(t, sizeof t, i18n("Sem conexão. Mostrando o que foi salvo às %s."), h);
  } else snprintf(t, sizeof t, "%s", i18n("Sem conexão. Mostrando o que já estava salvo."));
  { float larg = b.x - 12.0f - (c.x + 48.0f);
    int duas = dkLargura(21, 400, t) > larg;
    dkBloco(21, 400, t, NV_C_GLASS_FG_66, c.x + 48.0f, c.y + (duas ? 14.0f : 27.0f), larg, a, 2); }
  agBotao(&b, "aj_rotate-cw", rot, animBarra[0], a);
  popChipR = b;
  if (spPont) ponteiro_alvo(b.x, b.y, b.w, b.h, ponteiroChip, NULL, 0, 0);
}
static void desenhaBarra(float dx, float a) {
  if (barraSemRede()) { desenhaSemRede(dx, a); return; }
#ifdef NV_TOUCH_UI
  if (!telefoneui_ativo())
#endif
  { desenhaBarraD1(dx, a); return; }
  float x = SP_X + dx + SP_PAD;
  int k, n = nChips(), tf = ajustes_tinta_foco();
  float tinta = ajustes_acento_tinta(NULL, NULL, NULL);
  float nat[SPB_N] = {0}, ws[SPB_N] = {0}, padX = 22.0f;
#ifdef NV_TOUCH_UI
  GfxRect phoneChips[SPB_N];
  if (telefoneui_ativo()) barraTelefone(phoneChips);
  else
#endif
  if (n > 0) {
    float tot = 0.0f, gap = NV_CTRL_VAO;
    float maxTot = SP_INTERNO - (float)(n - 1) * gap;
    for (k = 0; k < n; k++) {
      const char *cap, *val, *icone;
      char buf[24];
      float cw = 0.0f;
      chipTextos(k, &cap, &val, &icone, buf, sizeof buf);
      TxtLinha vr = txt_linha(TXT_ILHA_SEG, i18n(val), SPI_FG_R, SPI_FG_G, SPI_FG_B, 255);
      float tw = (float)vr.w;
      if (cap) { cw = caixaAltaIlha(cap, 255, 255, 255, -1.0f, 0.0f, 1.0f); if (cw > tw) tw = cw; }
      nat[k] = tw + 44.0f + (icone ? 30.0f : 0.0f);
      ws[k] = nat[k];
      tot += nat[k];
    }
    if (tot > maxTot && tot > 1.0f) {
      float excess = tot - maxTot;
      float padSave = (float)n * 16.0f;
      if (excess <= padSave) {
        padX = 22.0f - excess / (float)(2 * n);
        for (k = 0; k < n; k++) ws[k] = nat[k] - (22.0f - padX) * 2.0f;
      } else {
        padX = 14.0f;
        float totReduced = tot - padSave;
        float scale = totReduced > 1.0f ? maxTot / totReduced : 1.0f;
        for (k = 0; k < n; k++) ws[k] = (nat[k] - 16.0f) * scale;
      }
    }
  }
  for (k = 0; k < n; k++) {
    const char *cap, *val, *icone;
    char buf[24];
    float f = animBarra[k], v = focoVisual(f), w, ix;
    TxtLinha vr, vf;
    GfxRect r;
    chipTextos(k, &cap, &val, &icone, buf, sizeof buf);
    w = ws[k];
    float maxTxt = w - padX * 2.0f - (icone ? 30.0f : 0.0f);
    if (maxTxt < 20.0f) maxTxt = 20.0f;
#ifdef NV_TOUCH_UI
    if (telefoneui_ativo()) {
      vr = txt_linha(TXT_ILHA_SEG, i18n(val), SPI_FG_R, SPI_FG_G, SPI_FG_B, 255);
      vf = txt_linha(TXT_ILHA_SEG, i18n(val), tf, tf, tf, 255);
      r = phoneChips[k]; r.x += dx; x = r.x; w = r.w;
      ix = x + 22.0f;
    } else
#endif
    {
      vr = txt_linha_corta(TXT_ILHA_SEG, i18n(val), SPI_FG_R, SPI_FG_G, SPI_FG_B, 255, maxTxt);
      vf = txt_linha_corta(TXT_ILHA_SEG, i18n(val), tf, tf, tf, 255, maxTxt);
      r = (GfxRect){ x, SP_OPC_Y, w, SP_OPC_H };
      ix = x + padX;
    }
    if (spPont) ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroChip, NULL, k, 0);
    if (k == barraFoco) popChipR = r;
    botaoSup(r, 0.5f, f, a);
    if (icone) {
      float ic = anim_mistura(.85f * 243.0f / 255.0f, tinta, v);
      gfx_icone((GfxRect){ ix, r.y + (r.h - 22.0f) * 0.5f, 22.0f, 22.0f },
                icone, ic, ic, ic, a);
      ix += 30.0f;
    }
#ifdef NV_TOUCH_UI
    if (telefoneui_ativo()) {
      float larg = w - 44 - (icone ? 30 : 0), lead = vr.h + 2;
      int blocoLongo = vr.w > larg;
      float vh = blocoLongo ? txt_bloco(TXT_ILHA_SEG, i18n(val), 0, 0, 0, -1, 0, larg, lead, 0, 0) : vr.h;
      float ty = r.y + (r.h - vh - (cap ? 19 : 0)) * .5f;
      if (cap) {
        caixaAltaIlha(cap, 255, 255, 255, ix, ty, a * .45f * (1 - v));
        caixaAltaIlha(cap, tf, tf, tf, ix, ty, a * .8f * v); ty += 19;
      }
      if (blocoLongo) {
        txt_bloco(TXT_ILHA_SEG, i18n(val), SPI_FG_R, SPI_FG_G, SPI_FG_B, ix, ty, larg, lead, a * .85f * (1 - v), 0);
        txt_bloco(TXT_ILHA_SEG, i18n(val), tf, tf, tf, ix, ty, larg, lead, a * v, 0);
      } else {
        txt_desenhar_alpha(vr, ix, ty, a * .85f * (1 - v));
        txt_desenhar_alpha(vf, ix, ty, a * v);
      }
      continue;
    }
#endif
    if (cap) {
      float bloco = 18.0f + 1.0f + (float)vr.h;
      float ty = r.y + (r.h - bloco) * 0.5f;
      // O rotulo em caixa alta nao cruza para a tinta do foco por alfa: ele
      // e desenhado duas vezes (repouso a 45 %, foco na tinta), como o valor.
      caixaAltaIlha(cap, 255, 255, 255, ix, ty, a * 0.45f * (1.0f - v));
      caixaAltaIlha(cap, tf, tf, tf, ix, ty, a * 0.8f * v);
      txt_desenhar_alpha(vr, ix, ty + 19.0f, a * 0.85f * (1.0f - v));
      txt_desenhar_alpha(vf, ix, ty + 19.0f, a * v);
    } else {
      float ty = r.y + (r.h - (float)vr.h) * 0.5f;
      txt_desenhar_alpha(vr, ix, ty, a * 0.85f * (1.0f - v));
      txt_desenhar_alpha(vf, ix, ty, a * v);
    }
    x += w + NV_CTRL_VAO;
  }
}

// G04 (clfiG/cj5X5). O alvo pertence à categoria que estava na tela ao desenhar.
static int alvoExcluirCat(int i, int cat) {
  return aberto && perguntaCategoriaTV() && cat == popCat && i >= 0 && i < popN;
}

static void focoExcluirCat(int i, int cat) {
  if (alvoExcluirCat(i, cat)) popFoco = i;
}

static void okExcluirCat(int i, int cat) {
  if (!alvoExcluirCat(i, cat)) return;
  popFoco = i;
  popOk();
}


// A ESCOLHA ABERTA (D3-01..04, D4-04, D6-06): cartao #202023 de raio 24 com fio
// #FFFFFF24 e a sombra do painel, 12 abaixo do chip que a abriu. O titulo em
// 21/600 $glass-fg-66 e as opcoes em 20/500; a focada na superficie de linha em
// foco com 20/600, e a que vale agora leva o check. Nasce do dono: 0,96 -> 1 e
// fade; reduzido, so o fade.
static void desenhaPopAberto(float a, int saindo);
static void desenhaPop(float a) {
  int real = pop;
  if (!popVis()) return;
  pop = popVis();
  desenhaPopAberto(a, !real);
  if (!real) pop = POP_NADA;
}
static void desenhaPopAberto(float a, int saindo) {
  float e, h, w, x, y, topoL, janela;
  int i;
#if defined(NV_DESKTOP_UI) && defined(__APPLE__)
  if(layout_desktop_ativo() && pop!=POP_EXCLUIR) {
    if(saindo) return;
    DesktopMenuItem items[POP_MAX];
    for(int k=0;k<popN;k++) items[k]=(DesktopMenuItem){i18n(popL[k].rot),"slider.horizontal.3",k+1,popL[k].marcado,0};
    SDL_Window *window=SDL_GL_GetCurrentWindow();int ww=1280,hh=800;
    if(window) SDL_GetWindowSize(window,&ww,&hh);
    int selected=desktop_native_menu(items,popN,ponteiro_x()*ww/NV_TELA_W,ponteiro_y()*hh/NV_TELA_H);
    if(selected>0 && selected<=popN) {popFoco=selected-1;popOk();} else pop=POP_NADA;
    return;
  }
#endif
  if (perguntaCategoriaTV()) return;   // a pergunta de excluir mora na propria lista (D4-03)
  if (!saindo) ponteiro_camada();   // a escolha aberta tem o teclado: a lista de tras nao vale
  e = anim_suave(popEntrada) * a;
  topoL = popTopoLista();
  janela = popJanela();
  w = popLargura();
  h = topoL + janela + POP_PAD;
  if (popDoChip && popChipR.w > 0.0f) {
    x = popChipR.x; y = popChipR.y + popChipR.h + 12.0f;
    if (x + w > SP_X + SP_W - 32.0f) x = popChipR.x + popChipR.w - w;
  } else { x = SP_X + SP_W - 32.0f - w; y = SP_Y + 180.0f; }
  // D6-06: a escolha de quem ve nasce sobre a linha dona, 21 acima dela.
  if (pop == POP_ALCANCE && foco >= 0) { x = SP_X + SP_W - 32.0f - w; y = listaTopo() + SP_FOCO_AR - scrollY + topoDe(foco) - 21.0f; }
  if (!saindo) popFimY = y + h;
  if (y + h > SP_Y + SP_H - 24.0f) y = SP_Y + SP_H - 24.0f - h;
  { float k = ajustes_animacoes_reduzidas() ? 1.0f : 0.96f + 0.04f * anim_suave(popEntrada);
    float cx = popDoChip && pop != POP_ALCANCE ? x : x + w;
    x = cx + (x - cx) * k; y = y + (1.0f - k) * -10.0f; w *= k; h *= k; }
  { GfxRect r = { x, y, w, h };
    unsigned som = (unsigned)(102.0f * anim_clamp(e, 0.0f, 1.0f) + 0.5f);
    gfx_sombra_caixa(r, 24.0f, 0.0f, 20.0f, 60.0f, som);
    dkFundo(r, 24.0f, pop == POP_ALCANCE ? NV_C_SOLID_CHIP : NV_C_HOME21_C_202023, e);
    dkAroBranco(r, 24.0f, 0x24, e); }
  if (pop == POP_ALCANCE)
    dkTexto(20, 500, i18n(popTitulo), NV_C_GLASS_FG_66, x + POP_PAD, y + POP_PAD, w - 28.0f, e);
  else dkTextoEm(21, 600, i18n(popTitulo), NV_C_GLASS_FG_66, x + POP_PAD, y + POP_PAD, 34.0f, w - 28.0f, e);
  if (popSub[0]) dkTexto(20, 400, popSub, NV_C_GLASS_FG_66, x + POP_PAD, y + 46.0f, w - 28.0f, e);
  gfx_recorte(x, y + topoL - 4.0f, w, janela + 8.0f);
#ifdef NV_TOUCH_UI
  toquerol_vincular(&toquePop, (GfxRect){x, y + topoL, w, janela}, gfx_escala(),
                   0, popLinhaTopo(popN) - janela, 1, &popRol);
  if (e > .99f) ponteiro_rolagem(toquePopRolar);
#endif
  for (i = 0; i < popN; i++) {
    float lh = popLinhaAlt(i), ry = y + topoL + popLinhaTopo(i) - popRol, v = focoVisual(popAnim[i]);
    GfxRect r = { x + POP_PAD, ry, w - 2.0f * POP_PAD, lh };
    float tx = r.x + 16.0f, larg, ty;
    const char *rot = i18n(popL[i].rot);
    if (ry + lh < y + topoL - 4.0f || ry > y + topoL + janela + 4.0f) continue;
#ifdef NV_TOUCH_UI
    if (e > .99f) ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, y + topoL, y + topoL + janela, toquePopFocar, toquePopOk, i, 0);
#endif
    // Em foco, a faixa clara com tinta escura do menu do titulo (ctxmenu).
    if (v > 0.001f) dkFolha(r, 14.0f, v * e);
    if (popL[i].icone) { dkIconeFoco(popL[i].icone, tx, ry + (lh - 20.0f) * 0.5f, 20.0f, NV_C_GLASS_FG_88, v, e); tx += 32.0f; }
    larg = r.x + r.w - 16.0f - tx - (popL[i].marcado ? 32.0f : 0.0f);
    ty = popL[i].apoio ? ry + 11.0f : ry + 14.0f;
    if (v < 0.999f) dkTexto(20, 500, rot, NV_C_GLASS_FG_88, tx, ty, larg, e * (1.0f - v));
    if (v > 0.001f) dkTexto(20, 600, rot, RESP_TINTA, tx, ty, larg, e * v);
    if (popL[i].apoio) {
      if (v < 0.999f) dkTexto(20, 400, i18n(popL[i].apoio), NV_C_GLASS_FG_66, tx, ry + 39.0f, larg, e * (1.0f - v));
      if (v > 0.001f) dkTexto(20, 400, i18n(popL[i].apoio), DK_TINTA_ESC(0xB3), tx, ry + 39.0f, larg, e * v);
    }
    if (popL[i].marcado) dkIconeFoco("aj_check", r.x + r.w - 36.0f, ry + (lh - 20.0f) * 0.5f, 20.0f, NV_C_GLASS_FG_88, v, e);
  }
  gfx_sem_recorte();
}

// A PAGINA DE NOME DA CATEGORIA (D3-05 e D4-02).
static void desenhaCatForm(float dx, float a) {
  int ren = catForm == TK_RENOMEAR, c;
  float x0 = SP_X + dx + 32.0f, y = SP_Y + (ren ? 162.0f : 203.0f), x = x0;
  static const char *ROT[2][CF_N] = {
    { NULL, "Criar", "Falar", "Pelo celular" }, { NULL, "Salvar", "Cancelar", NULL } };
  static const char *IC[2][CF_N] = {
    { NULL, "aj_check", "aj_mic", "aj_smartphone" }, { NULL, "aj_check", NULL, NULL } };
  GfxRect cp = { x0, y, 696.0f, 64.0f };
  dkTitulo(28, 600, i18n(ren ? "Renomear categoria" : "Nova categoria"), NV_C_TEXT_PRIMARY,
           x0, SP_Y + 112.0f, 696.0f, -0.65f, a);
  if (!ren) dkTexto(21, 400, i18n("Ao criar, seus salvos serão agrupados por categoria."), NV_C_GLASS_FG_66,
                    x0, SP_Y + 162.0f, 696.0f, a);
  { float v = focoVisual(animForm[CF_CAMPO]);
    dkFundo(cp, 18.0f, DK_COR(0x0D, 0x0D, 0x10, 0xBF), a * (1.0f - v));
    dkAroBranco(cp, 18.0f, 0x35, a * (1.0f - v));
    dkCampo(cp, 18.0f, "aj_keyboard", 44.0f, v, a);
    if (catFormTxt[0]) dkTextoEm(21, 600, catFormTxt, NV_C_TEXT_PRIMARY, x0 + 70.0f, y, 64.0f, 606.0f, a);
    else dkTextoEm(21, 400, i18n("Nome da categoria"), tintaEntre(NV_C_GLASS_FG_66, NV_C_GLASS_FG_88, v), x0 + 70.0f, y, 64.0f, 606.0f, a); }
  y += 80.0f;
  for (c = CF_OK; c < CF_N; c++) {
    GfxRect r = { x, y, 0, 56.0f };
    if (!catFormTem(c)) continue;
    agBotao(&r, IC[ren][c], i18n(ROT[ren][c]), animForm[c], a);
    x += r.w + 12.0f;
  }
  spPisoLista = 0; spFim = y + 56.0f + 71.0f;
}

// O CABECALHO DE UMA SECAO DE AMIGOS (D1-11 e D6): 20/500 $glass-fg-66 com a
// contagem quando a prancha a escreve. As indicacoes em estante usam 21/500
// $text-primary e "Como os outros veem você", 28/600 com uma linha de apoio.
static void desenhaSocialCab(int i, float dx, float y, float a) {
  float x0 = SP_X + dx + 32.0f;
  char rot[160];
  const char *nome = NULL;
  int n = -1;
  if (socialCab(i) <= 0.0f) return;
  switch (social[i].tipo) {
    case SPS_PEDIDO: nome = i18n("Pedidos de amizade"); n = nPeds; break;
    case SPS_SUG:    nome = i18n("Sugestões"); break;
    case SPS_AMIGO:  nome = i18n("Amigos"); n = nCtts; break;
    case SPS_REC:
      if (recEstante()) {
        dkTexto(21, 500, i18n("Indicações de amigos"), NV_C_TEXT_PRIMARY, x0, y, 696.0f, a);
        return;
      }
      nome = recVista[social[i].idx] ? i18n("Assistidas")
           : sorg_social() == SORG_SOCIAL_PESSOA ? recs[social[i].idx].deNome : i18n("Indicações de amigos");
      break;
    case SPS_VISIVEL:
      dkTitulo(28, 600, i18n("Como os outros veem você"), NV_C_TEXT_PRIMARY, x0, y, 696.0f, -0.65f, a);
      dkTexto(21, 400, i18n("Escolha quem vê sua atividade."), NV_C_GLASS_FG_66, x0, y + 42.0f, 696.0f, a);
      return;
    default: nome = i18n("Contas vinculadas"); break;
  }
  if (n >= 0) snprintf(rot, sizeof rot, "%s \xc2\xb7 %d", nome, n);
  else snprintf(rot, sizeof rot, "%s", nome);
  dkTexto(20, 500, rot, NV_C_GLASS_FG_66, x0, y, 696.0f, a);
}

// AS DUAS PERGUNTAS DE PRIMEIRA ENTRADA (D6-02 e, depois dela, D6-01): tres
// rostos do kit do Nuvio, a pergunta em 38/600, o que muda com a resposta em
// 21/400 e as respostas em fila (desenhaResposta). A primeira resposta e a que
// nao mostra nada a ninguem e nasce com o foco: OK duas vezes sem ler nao
// publica nada. Devolve a altura ate a fila; dx == -1 so mede.
static float socialPergunta(float dx, float y0, float a, int alcance) {
  static const unsigned TINTA[3] = { NV_C_SENSE_BLUE, NV_C_PRESSURE_OK, NV_C_PRESSURE_WARN };
  const char *tit = alcance ? "Quem pode ver o que você assiste?" : "Quer aparecer nas sugestões de amizade?";
  const char *txt = alcance
    ? "Até você escolher, sua atividade fica privada. Você pode mudar isso depois em “Como os outros veem você”."
    : "O Nuvio pode sugerir seu perfil a amigos de amigos. Você escolhe separadamente quem pode ver o que assiste.";
  int mede = dx == -1.0f, k;
  float x0 = SP_X + (mede ? 0.0f : dx) + 32.0f, y = y0 + (temBarra() ? 0.0f : 8.0f) + 64.0f;
  if (mede) a = 0.0f;
  else for (k = 0; k < 3; k++) {
    GfxRect c = { x0 + 100.0f * (float)k, y, 88.0f, 88.0f };
    char cam[512];
    GLuint t;
    snprintf(cam, sizeof cam, "%s/avatares-v1/exemplo-%d.png", avatar_kit_dir_atual(), k + 1);
    dkFundo(c, 44.0f, NV_C_GLASS_CHIP, a);
    dkFundo(c, 44.0f, TINTA[k], 0.42f * a);
    dkAro(c, 44.0f, 1.0f, NV_C_GLASS_DIVIDER, a);
    t = tex_obter(cam);
    if (t) gfx_rect((GfxRect){ c.x + 6.0f, c.y + 6.0f, 76.0f, 76.0f }, t, GFX_ARTE, 0, 0, 0, 0.5f, 1, 1, 1, a);
  }
  y += 104.0f;
  y += dkTituloBloco(38, i18n(tit), x0, y, 696.0f, 41.0f, -1.2f, a) + 16.0f;
  y += dkBloco(21, 400, i18n(txt), NV_C_GLASS_FG_66, x0, y, 696.0f, a, 4) + 16.0f;
  return y - y0;
}


// UMA RESPOSTA da pergunta: a pilula de acao, em fila.
static void desenhaResposta(int i, float dx, float y, float a) {
  static const struct { int tipo; const char *rot, *ic; } R[5] = {
    { SPS_CONSENT_NAO, "Agora não", NULL }, { SPS_CONSENT_SIM, "Permitir sugestões", "aj_check" },
    { SPS_ALC_0, "Ninguém", NULL }, { SPS_ALC_1, "Amigos", NULL }, { SPS_ALC_2, "Amigos de amigos", NULL } };
  float x = SP_X + dx + 32.0f, f = i < SP_MAX ? animFoco[i] : 0.0f;
  int j, k, eu = 0;
  GfxRect r = { 0, y, 0, 56.0f };
  for (j = socialIni(i); j <= i; j++)
    for (k = 0; k < 5; k++) if (R[k].tipo == social[j].tipo) {
      if (j < i) x += agBotaoLargura(R[k].ic, i18n(R[k].rot)) + 12.0f; else eu = k;
    }
  r.x = x;
  agBotao(&r, R[eu].ic, i18n(R[eu].rot), f, a);
  if (spPont) ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, listaTopo(), listaBase(), ponteiroLinhaAba, NULL, i, 0);
}
// Uma pilula de acao sozinha na linha (D6-04 "Encontrar ou adicionar amigo").
static void desenhaPilula(int i, float dx, float y, float a, const char *ic, const char *rot) {
  GfxRect r = { SP_X + dx + 32.0f, y, 0, 56.0f };
  agBotao(&r, ic, i18n(rot), i < SP_MAX ? animFoco[i] : 0.0f, a);
}
// "Ver as 6 indicações" (D1-11): 20/500 com a seta, 12 de recuo.
static void desenhaRecMais(int i, float dx, float y, float a) {
  float f = i < SP_MAX ? animFoco[i] : 0.0f, x = SP_X + dx + 44.0f, w;
  char rot[96];
  snprintf(rot, sizeof rot, i18n("Ver as %d indicações"), nRecs);
  w = dkLargura(20, 500, rot);
  { GfxRect r = { x - 12.0f, y - 8.0f, w + 46.0f, 40.0f };
    float v = focoVisual(f);
    dkSombraFoco(r, 20.0f, v * a);
    dkFocoSeg(r, 20.0f, v, a);
    dkTexto(20, 500, rot, NV_C_GLASS_FG, x, y, 0.0f, a * (1.0f - v));
    if (v > 0.001f) dkTexto(20, 500, rot, RESP_TINTA, x, y, 0.0f, a * v);
    dkIconeFoco("aj_chevron-right", x + w + 5.0f, y + 4.0f, 17.0f, NV_C_GLASS_FG, v, a); }
}
// A INDICACAO EM CARTAZ (D6-03/07): 148x222, o titulo em 18/600 e quem indicou.
static void desenhaRecCartaz(int i, int col, int idx, float dx, float y, float a) {
  const RecItem *r = &recs[idx];
  float f = i < SP_MAX ? animFoco[i] : 0.0f, v = focoVisual(f);
  GfxRect c = { SP_X + dx + 32.0f + 172.0f * (float)col, y, 148.0f, 222.0f };
  char q[120];
  if (spPont) ponteiro_alvo_faixa(c.x, y, c.w, 292.0f, listaTopo(), listaBase(), ponteiroLinhaAba, NULL, i, 0);
  { GfxRect g = dkCartazFoco(c, 14.0f, v, a);
    capaArteLarg(g, r->poster, 14.0f, c.w, a);
    dkVeuVizinha(g, 14.0f, v, a); }
  y += dkCartazDesce(c.h, v);
  dkTitulo(18, 600, r->titulo, NV_C_TEXT_PRIMARY, c.x, y + 232.0f, 148.0f, -0.45f, a);
  rostoIlha((GfxRect){ c.x, y + 264.0f, 28.0f, 28.0f }, r->deAvatar, r->deNome, r->de, 0, a, 0);
  snprintf(q, sizeof q, "%s %s", r->deNome, i18n("indicou"));
  dkTexto(15, 500, q, NV_C_GLASS_FG_66, c.x + 34.0f, y + 269.0f, 114.0f, a);
}
// A estante inteira, com o cartaz em foco por ultimo: a sombra dele cai por igual
// nos dois vizinhos.
static void desenhaRecEstante(int g, float dx, float y, float a) {
  for (int passe = 0; passe < 2; passe++)
    for (int k = g; k < nSocial && socialIni(k) == g && social[k].tipo == SPS_REC; k++)
      if ((k < SP_MAX && animFoco[k] > 0.004f) == passe) desenhaRecCartaz(k, k - g, social[k].idx, dx, y, a);
}
// A SESSAO EM ANDAMENTO (D6-07): cartao de 228 com a arte, quem abriu, o titulo,
// o ponto em que a sala esta e as duas acoes.
static void desenhaSessao(int i, float dx, float y, float a, Uint32 agora) {
  const JsMotor *m = juntos_motor();
  const JsMembro *dono = NULL;
  const char *eps, *tit = juntos_titulo();
  char l2[240], l3[160] = "";
  float x0 = SP_X + dx + 32.0f, tx = x0 + 232.0f;
  GfxRect c = { x0, y, 696.0f, 228.0f }, b = { x0 + 24.0f, y + 148.0f, 0, 56.0f };
  int k, t = 0, e = 0;
  dkFundo(c, 24.0f, NV_C_SOLID_CHIP, a);
  for (k = 0; m && k < m->sala.n; k++) if (m->sala.m[k].anf) dono = &m->sala.m[k];
  capaArte((GfxRect){ x0 + 24.0f, y + 24.0f, 192.0f, 108.0f }, m ? m->sala.poster : "", 14.0f, a);
  if (dono) rostoIlha((GfxRect){ tx, y + 35.0f, 30.0f, 30.0f }, dono->av, dono->nome, dono->id, 0, a, agora);
  dkTexto(20, 500, i18n("Sessão em andamento"), NV_C_GLASS_FG_66, tx + (dono ? 38.0f : 0.0f), y + 38.0f, 400.0f, a);
  if (dono) snprintf(l2, sizeof l2, i18n("%s está assistindo a %s"), dono->nome, tit);
  else snprintf(l2, sizeof l2, "%s", tit);
  dkTexto(21, 500, l2, NV_C_TEXT_PRIMARY, tx, y + 69.0f, 440.0f, a);
  eps = m ? strchr(m->sala.ep, ':') : NULL;
  if (eps && sscanf(eps, ":%d:%d", &t, &e) == 2 && t > 0 && e > 0) snprintf(l3, sizeof l3, i18n("T%d E%d"), t, e);
  if (m && m->sala.rel.estado != JSE_LOBBY && m->sala.rel.estado != JSE_FIM) {
    int s = (int)jsm_pos_alvo(m, (double)nv_ticks64());
    char hms[24], pt[96];
    if (s < 0) s = 0;
    if (s >= 3600) snprintf(hms, sizeof hms, "%d:%02d:%02d", s / 3600, s / 60 % 60, s % 60);
    else snprintf(hms, sizeof hms, "%d:%02d", s / 60, s % 60);
    snprintf(pt, sizeof pt, i18n("Entre no mesmo ponto, aos %s"), hms);
    juntar(l3, sizeof l3, pt);
  }
  if (l3[0]) dkTexto(20, 500, l3, NV_C_GLASS_FG_66, tx, y + 98.0f, 440.0f, a);
  for (k = 0; k < 2; k++) {
    agBotao(&b, k ? NULL : "aj_play", i18n(k ? "Agora não" : "Entrar"), i + k < SP_MAX ? animFoco[i + k] : 0.0f, a);
    if (spPont) ponteiro_alvo_faixa(b.x, b.y, b.w, b.h, listaTopo(), listaBase(), ponteiroLinhaAba, NULL, i + k, 0);
    b.x += b.w + 12.0f; b.w = 0;
  }
}
#ifdef NV_TOUCH_UI
static float socialPerguntaTelefone(float dx, float y0, float a, int alcance) {
  const char *cons[] = {
    "Se você aceitar, quem já te segue no Trakt e os amigos dos seus amigos passam a ver seu nome e sua foto numa lista de sugestões, e podem te adicionar como contato.",
    "Eles não veem o que você assiste, o que você salvou nem o que você recomendou. Nada disso sai desta TV.",
    "Se você recusar, continua recebendo e enviando recomendações do mesmo jeito. Você só não aparece na lista de ninguém.",
    "Dá para mudar essa resposta quando quiser, no fim desta aba."};
  const char *alc[] = {
    "Seus amigos podem ver o que você está assistindo, o que terminou e do que gostou. Nada sai desta TV antes de você escolher.",
    "Amigos dos seus amigos veem só o título e a ação, sem a sua foto.",
    "Dá para mudar quando quiser, no fim desta aba."};
  float x = a > 0 ? SP_X + dx + SP_PAD : -1, y = y0 + 8;
  float lead = txt_linha(TXT_ILHA_NOME, "Ag", 0, 0, 0, 255).h + 2;
  y += txt_bloco(TXT_ILHA_NOME, alcance ? "Quem vê o que você assiste?" : "Aparecer para outras pessoas?",
                 243, 242, 239, x, y, SP_INTERNO, lead, a, 0) + 18;
  int n = alcance ? 3 : 4;
  for (int i = 0; i < n; i++) {
    float alfa = i < n - 2 ? .62f : i == n - 2 ? .5f : .42f;
    y += txt_bloco(TXT_ILHA_SUB, alcance ? alc[i] : cons[i], 243, 242, 239,
                   x, y, SP_INTERNO, 27, a * alfa, 0);
    if (i + 1 < n) y += alcance ? 14 : 18;
  }
  return y - y0 + 20;
}
#endif


// UMA LINHA DE "COMO OS OUTROS VEEM VOCÊ" (D6-06): disco de 48 em
// $solid-row-focus com o icone de 22, o nome e o estado por extenso.
static void visivelLinha(int i, float dx, float y, float h, const char *ic, const char *nome, const char *sub,
                         float larg, float a) {
  float x0 = SP_X + dx + 32.0f, f = i < SP_MAX ? animFoco[i] : 0.0f;
  GfxRect d = { x0 + 14.0f, y + (h - 48.0f) * 0.5f, 48.0f, 48.0f };
  superficieItem((GfxRect){ x0, y, 696.0f, h }, SP_LINHA_RAIO / h, f, a);
  dkFundo(d, 24.0f, DK_VIDRO, a);
  dkIcone(ic, d.x + 13.0f, d.y + 13.0f, 22.0f, NV_C_TEXT_PRIMARY, a);
  pessoaTexto(x0, y, h, larg, nome, sub, focoVisual(f), a);
}
// A pilula do fim da linha, so de leitura: a linha inteira e o alvo.
static float visivelPilula(float dx, float y, float h, const char *ic, const char *rot, unsigned fundo, float a) {
  float w = agBotaoLargura(ic, rot);
  GfxRect r = { SP_X + dx + 32.0f + 682.0f - w, y + (h - 56.0f) * 0.5f, w, 56.0f };
  dkFundo(r, 28.0f, fundo, a);
  if (ic) dkIcone(ic, r.x + 24.0f, r.y + 18.0f, 20.0f, NV_C_TEXT_PRIMARY, a);
  dkTextoEm(21, 500, rot, NV_C_TEXT_PRIMARY, r.x + 24.0f + (ic ? 30.0f : 0.0f), r.y, r.h, 0.0f, a);
  return r.x;
}
static void desenhaVisivel(int i, float dx, float y, float a) {
  static const char *ROT[3] = { "Ninguém", "Amigos", "Amigos de amigos" };
  int n = recomenda_alcance();
  const char *rot;
  float w;
  if (n < 0 || n > 2) n = 0;
  rot = i18n(ROT[n]);
  w = agBotaoLargura(n ? "aj_users" : "aj_lock", rot);
  visivelLinha(i, dx, y, 76.0f, "aj_eye", i18n("Quem vê sua atividade"), rot, 604.0f - w - 16.0f, a);
  visivelPilula(dx, y, 76.0f, n ? "aj_users" : "aj_lock", rot,
                tintaEntre(NV_C_SOLID_ROW_FOCUS, NV_C_GLASS_SEG_ON, focoVisual(animFoco[i < SP_MAX ? i : 0])), a);
  // A escolha nasce por cima da pilula, com a borda direita na da coluna.
  if (foco == i) popChipR = (GfxRect){ SP_X + dx + 727.0f, y - 33.0f, 1.0f, 0.0f };
}
// "BUSCA DE PERFIL": o interruptor de 56x32, $green ligado e $glass-seg-on
// desligado, com o botao de 24. A posicao do botao diz o estado sem a cor, e o
// apoio o escreve por extenso. OK inverte na hora.
static void desenhaAparecer(int i, float dx, float y, float alt, float a) {
  float h = 73.0f, lig = animSw < 0.0f ? 0.0f : anim_clamp(animSw, 0.0f, 1.0f);
  GfxRect t = { SP_X + dx + 32.0f + 626.0f, y + 20.5f, 56.0f, 32.0f };
  GfxRect b = { t.x + 4.0f + 24.0f * lig, t.y + 4.0f, 24.0f, 24.0f };
  (void)alt;
  visivelLinha(i, dx, y, h, "aj_radio", i18n("Busca de perfil"),
               i18n(recomenda_aparecer() == REC_APARECER_SIM ? "Seu perfil aparece na busca"
                                                             : "Seu perfil não aparece na busca"), 532.0f, a);
  if (lig < 1.0f) dkFundo(t, 16.0f, NV_C_GLASS_SEG_ON, (1.0f - lig) * a);
  dkFundo(t, 16.0f, NV_C_PRESSURE_OK, lig * a);
  dkFundo(b, 12.0f, NV_C_TEXT_PRIMARY, a);
}


// =============================================================================
// AMIGOS, 06/10 (dono): "vamos melhorar esses 2 botoes", "nao da pra ver
// direito quando alguem te adicionou", "o 'como voce aparece' precisa de
// destaque, e o 'quem ve o que voce assiste' tambem", e os botoes de unir
// Trakt/Simkl/Letterboxd "cada um fazendo quase a mesma coisa" — um cartao
// por servico, com a cor dele, e uma animacao de juntar a cor do Nuvio com a
// do servico quando liga.
// =============================================================================

// Botao redondo de 48 (x, user-plus, play, lixeira), com icone de 20.
static void circBotao(GfxRect r, const char *ic, float f, float a) {
  float v = focoVisual(f);
  botaoSup(r, 0.5f, f, a);
  dkIconeBotao(ic, r.x + (r.w - 20.0f) * 0.5f, r.y + (r.h - 20.0f) * 0.5f, 20.0f, v, a);
}
// Duas linhas de uma fila (D4-01, D6-*): nome 21/600 em x+78 e apoio 20/500 em
// $glass-fg-66 29 abaixo, o bloco centrado na altura `h`.
// `v`: foco da linha inteira, que clareia o apoio sobre a superficie acesa.
static void pessoaTexto(float x0, float y, float h, float larg, const char *nome, const char *sub, float v, float a) {
  float ty = y + (h - (sub && sub[0] ? 53.0f : 25.0f)) * 0.5f;
  dkTexto(21, 600, nome, NV_C_TEXT_PRIMARY, x0 + 78.0f, ty, larg, a);
  if (sub && sub[0]) dkTexto(20, 500, sub, dkApoio(NV_C_GLASS_FG_66, v), x0 + 78.0f, ty + 29.0f, larg, a);
}

// "ADICIONAR PESSOAS" (D1-11): cartao de 78 com o disco de 46 #303033, a seta e,
// com pedidos esperando, quantos sao.
static void desenhaPorta(int i, float dx, float y, float alt, float a) {
  float f = (i >= 0 && i < SP_MAX) ? animFoco[i] : 0.0f;
  int np = recomenda_n_pedidos();
  GfxRect r = { SP_X + dx + 32.0f, y, 696.0f, 78.0f };
  GfxRect d = { r.x + 16.0f, r.y + 16.0f, 46.0f, 46.0f };
  float fim = r.x + 647.0f;
  (void)alt;
  dkBranco(r, 18.0f, 0x08, a);
  dkAroBranco(r, 18.0f, 0x14, a);
  superficieItem(r, 18.0f / r.h, f, a);
  dkFundo(d, 23.0f, DK_VIDRO, a);
  dkIcone("aj_user-plus", d.x + 11.5f, d.y + 11.5f, 23.0f, NV_C_GLASS_FG, a);
  if (np > 0) {
    char b[16];
    float nw;
    GfxRect p;
    snprintf(b, sizeof b, "%d", np > 99 ? 99 : np);
    nw = dkLargura(20, 600, b);
    p = (GfxRect){ fim - nw - 24.0f, r.y + 23.0f, nw + 24.0f, 32.0f };
    dkFundo(p, 16.0f, NV_C_GLASS_SEG_ON, a);
    dkTextoEm(20, 600, b, NV_C_GLASS_FG, p.x + 12.0f, p.y, p.h, 0.0f, a);
    fim = p.x - 12.0f;
  }
  dkTexto(21, 600, i18n("Adicionar pessoas"), NV_C_GLASS_FG, r.x + 74.0f, r.y + 12.0f, fim - r.x - 74.0f, a);
  dkTexto(20, 400, i18n("Busque por nome ou @usuário ou use um código."),
          dkApoio(NV_C_GLASS_FG_66, f),
          r.x + 74.0f, r.y + 42.0f, fim - r.x - 74.0f, a);
  dkIcone("aj_chevron-right", r.x + 659.0f, r.y + 29.0f, 21.0f, NV_C_GLASS_FG_66, a);
}

// O nome do nivel em tres segmentos, e a frase do que cada um faz.
static const char *ALC_SEG[3] = { "Ninguém", "Amigos", "Amigos de amigos" };
static const char *ALC_FRASE[3] = {
  "Nada do que você assiste sai desta TV.",
  "Seus amigos veem o que você assiste, termina e gosta.",
  "Amigos de amigos veem o título e a ação, mas não a sua foto." };

// "SEU PERFIL" (D1-11): um cartao de 696x271 que reune a previa do que os amigos
// veem (OK edita o nome) e, embaixo, quem pode ver o que voce assiste
// (desenhaAlcanceSeg, a linha seguinte).
static void desenhaPrevia(int i, float dx, float y, float alt, float a, Uint32 agora) {
  float f = (i >= 0 && i < SP_MAX) ? animFoco[i] : 0.0f, v = focoVisual(f);
  GfxRect r = { SP_X + dx + 32.0f, y, 696.0f, 271.0f };
  GfxRect m = { r.x + 16.0f, r.y + 52.0f, 664.0f, 72.0f };
  const ContaPerfil *pf = perfis_item_ativo();
  RecPerfil eu;
  char nome[96], l2[160];
  (void)alt;
  dkBranco(r, 20.0f, 0x08, a);
  dkAroBranco(r, 20.0f, 0x14, a);
  dkTexto(20, 500, i18n("Seu perfil"), NV_C_GLASS_FG_66, r.x + 16.0f, r.y + 16.0f, 300.0f, a);
  if (v > 0.01f) {
    const char *dica = i18n("OK para editar o nome");
    dkTexto(20, 400, dica, NV_C_GLASS_FG_66, r.x + 680.0f - dkLargura(20, 400, dica), r.y + 16.0f, 0.0f, v * a);
  }
  snprintf(nome, sizeof nome, "%s", recomenda_meu_nome()[0] ? recomenda_meu_nome()
                                   : (pf && pf->nome[0] ? pf->nome : i18n("Nome do perfil")));
  memset(&eu, 0, sizeof eu);
  recomenda_perfil(&eu);
  if (eu.apelido[0]) snprintf(l2, sizeof l2, "@%s", eu.apelido);
  else snprintf(l2, sizeof l2, "%s", i18n("Ainda sem @apelido"));
  superficieItem(m, 14.0f / m.h, f, a);
  rostoIlha(dkPerto((GfxRect){ m.x + 14.0f, m.y + 12.0f, 48.0f, 48.0f }, f, 1.16f), pf ? pf->avatarUrl : "", nome, "eu", 0, a, agora);
  dkTexto(22, 700, nome, NV_C_GLASS_FG, m.x + 74.0f, m.y + 10.0f, 540.0f, a);
  dkTexto(20, 400, l2, NV_C_GLASS_FG_66, m.x + 74.0f, m.y + 38.0f, 540.0f, a);
  dkIcone("aj_pencil", m.x + 630.0f, m.y + 26.0f, 20.0f, NV_C_GLASS_FG_66, a);
}

// QUEM PODE VER O QUE VOCE ASSISTE: tres segmentos. ← → andam, OK escolhe. O de
// agora fica aceso com o check; o cursor e a pilula clara. Embaixo,
// a frase do segmento sob o cursor: a pessoa le o que vai mudar ANTES do OK.
static void desenhaAlcanceSeg(int i, float dx, float y, float alt, float a) {
  float f = (i >= 0 && i < SP_MAX) ? animFoco[i] : 0.0f, v = focoVisual(f);
  int cur = recomenda_alcance(), sel, k;
  GfxRect t = { SP_X + dx + 48.0f, y + 37.0f, 664.0f, 46.0f };
  float sw = (t.w - 8.0f) / 3.0f;
  (void)alt;
  if (cur < 0 || cur > 2) cur = 0;
  sel = (v > 0.5f && alcCol >= 0 && alcCol <= 2) ? alcCol : cur;
  dkTexto(21, 600, i18n("Quem pode ver o que você assiste?"), NV_C_GLASS_FG, t.x, y, 664.0f, a);
  dkFundo(t, 23.0f, NV_C_GLASS_SEG, a);
  for (k = 0; k < 3; k++) {
    GfxRect sg = { t.x + 4.0f + sw * (float)k, t.y + 4.0f, sw, 38.0f };
    int aceso = k == cur;
    float vk = focoVisual(foco_vivo(&alcCol, k, aberto && foco == i && alcCol == k));
    unsigned cor = aceso ? NV_C_GLASS_FG : NV_C_GLASS_FG_66;
    const char *rot = i18n(ALC_SEG[k]);
    float lw = fminf(dkLargura(20, 600, rot), sw - (aceso ? 39.0f : 16.0f)), lx = sg.x + (sg.w - lw - (aceso ? 23.0f : 0.0f)) * 0.5f;
    if (aceso) dkFundo(sg, 19.0f, DK_ESCOLHIDO, a * (1.0f - vk));
    dkFocoSeg(sg, 19.0f, vk, a);
    if (aceso) { dkIconeFoco("aj_check", lx, sg.y + 10.5f, 17.0f, NV_C_GLASS_FG, vk, a); lx += 23.0f; }
    dkTextoFoco(20, 600, rot, cor, lx, sg.y, sg.h, sw - (aceso ? 39.0f : 16.0f), vk, a);
#ifdef NV_TOUCH_UI
    toqueSocialAlvo(i, k, sg);
#endif
  }
  dkTexto(20, 400, i18n(ALC_FRASE[sel]), NV_C_GLASS_FG_66, t.x, y + 95.0f, 664.0f, a);
}

// --- CONTAS LIGADAS ----------------------------------------------------------
// A cor de cada servico (a do logo) e o arquivo da marca em art/marcas. O
// Simkl nao tem arte no repositorio: o nome dele vai escrito, em caixa alta,
// num ladrilho na cor escolhida para ele.
typedef struct { const char *nome, *marca; float r, g, b; } SpServico;
static const SpServico SERVICO[3] = {
  { "Trakt",      "trakt",      0.929f, 0.110f, 0.141f },   // #ED1C24
  { "Simkl",      NULL,         0.118f, 0.427f, 0.878f },   // azul, sem arte oficial no repo
  { "Letterboxd", "letterboxd", 0.000f, 0.600f, 0.290f },   // o verde do logo, escurecido
};
static const char *SERVICO_FRASE[3] = {
  "Junta amigos e atividade do Trakt a este perfil",
  "Confirma que a conta Simkl é sua, neste perfil",
  "Seu usuário do Letterboxd no perfil. Só você vê" };
#define CONTA_ANIM_MS 800u
static int contaAntes[3] = { -1, -1, -1 };
static Uint32 contaLigouEm[3];

static int contaServico(int tipo) { return tipo == SPS_IDENT ? 0 : tipo == SPS_SIMKL ? 1 : 2; }
static float suave(float x) { x = x < 0 ? 0 : x > 1 ? 1 : x; return x * x * (3.0f - 2.0f * x); }


// UMA CONTA VINCULADA (D6-06): o elo no disco, o nome, o estado por extenso e a
// pilula. Os recados de erro e o segundo OK de separar vao no apoio da linha.
//
// A ANIMACAO DE VINCULAR (0,8 s): um ponto claro sai do elo e um na cor do
// servico sai da pilula; encontram-se no meio (0-45 %), viram um so (40-60 %) e
// ele entra na pilula, que passa a "Vinculada" (50-100 %). Com movimento
// reduzido so a pilula troca, em fade.
static void desenhaConta(int i, float dx, float y, float alt, float a, Uint32 agora) {
  int sv = contaServico(social[i].tipo), ligado = 0, indo = 0;
  int reduz = ajustes_animacoes_reduzidas() || anim_politica_reduzida || gfx_efeitos_minimos();
  const char *sub = SERVICO_FRASE[sv], *pilula = "Vincular", *ic = "aj_link";
  char buf[160];
  float t = 1.0f, h = 76.0f, w, px, x0 = SP_X + dx + 32.0f;
  (void)alt;
  sub = i18n(sub);
#if SP_V2
  int op;
  if (sv == 0) {
    int sit = recomenda_identidade_situacao();
    op = recomenda_identidade_op();
    ligado = sit == REC_IDENT_UNIDA;
    if (ligado) { snprintf(buf, sizeof buf, i18n("%s \xc2\xb7 histórico e avaliações"), recomenda_identidade_trakt()); sub = buf; }
    if (ligado && identConfirma == SPS_IDENT + 1) sub = i18n("OK de novo para separar. O que já foi unido continua aqui");
    if (op == REC_IDENT_OP_CONFLITO) sub = i18n("Essa conta Trakt já está em outro perfil");
    else if (op == REC_IDENT_OP_FALHA) sub = i18n("Não foi possível. OK para tentar de novo");
  } else {
    int prov = sv == 1 ? REC_IDENT_SIMKL : REC_IDENT_LETTERBOXD;
    int tipo = sv == 1 ? SPS_SIMKL : SPS_LETTERBOXD;
    op = recomenda_identidade_op_de(prov);
    ligado = recomenda_identidade_estado(prov) == REC_IDENT_E_LIGADO;
    if (sv == 1) sub = i18n(ligado ? "Ligado a este perfil" : "Sessão iniciada nesta TV");
    if (ligado && sv == 2) {
      snprintf(buf, sizeof buf, i18n("@%s · informado por você, só você vê"), recomenda_identidade_usuario_letterboxd());
      sub = buf;
    }
    if (ligado && identConfirma == tipo + 1) {
      if (sv == 2) { snprintf(buf, sizeof buf, i18n("OK de novo para remover @%s"), recomenda_identidade_usuario_letterboxd()); sub = buf; }
      else sub = i18n("OK de novo para separar. O que já foi unido continua aqui");
    }
    if (op == REC_IDENT_OP_SEM_SERVICO) sub = i18n("O servidor ainda não oferece o Simkl");
    else if (op == REC_IDENT_OP_CONFLITO)
      sub = sv == 1 ? i18n("Essa conta Simkl já está em outro perfil") : i18n("Não foi possível. OK para tentar de novo");
    else if (op == REC_IDENT_OP_RECUSADO)
      sub = sv == 1 ? i18n("O Simkl não aceitou o login desta TV. Entre de novo em Ajustes")
                    : i18n("Não foi possível. OK para tentar de novo");
    else if (op == REC_IDENT_OP_FALHA) sub = i18n("Não foi possível. OK para tentar de novo");
  }
  indo = op == REC_IDENT_OP_INDO;
  if (indo) sub = i18n(identSeparando ? "Separando…" : "Ligando…");
  if (ligado) { pilula = (identConfirma == social[i].tipo + 1) ? "Separar" : "Vinculada"; ic = "aj_check"; }
  if (op == REC_IDENT_OP_FALHA || op == REC_IDENT_OP_CONFLITO || op == REC_IDENT_OP_RECUSADO) { pilula = "Tentar de novo"; ic = "aj_rotate-cw"; }
#else
  (void)buf;
#endif
  if (contaAntes[sv] == 0 && ligado) contaLigouEm[sv] = agora ? agora : 1;
  contaAntes[sv] = ligado;
  if (ligado && contaLigouEm[sv]) {
    t = (float)(agora - contaLigouEm[sv]) / (float)CONTA_ANIM_MS;
    if (t >= 1.0f) { contaLigouEm[sv] = 0; t = 1.0f; }
  }
#ifdef NV_TOUCH_UI
  toqueSocialAlvo(i, 0, (GfxRect){ x0, y, 696.0f, h });
#endif
  w = agBotaoLargura(ic, i18n(pilula));
  visivelLinha(i, dx, y, h, "aj_link", SERVICO[sv].nome, sub, 588.0f - w, a);
  px = visivelPilula(dx, y, h, ic, i18n(pilula),
                     tintaEntre(NV_C_GLASS_CHIP, NV_C_GLASS_SEG_ON, focoVisual(i < SP_MAX ? animFoco[i] : 0.0f)),
                     a * (reduz ? suave(t / 0.4f) : 0.35f + 0.65f * suave((t - 0.5f) / 0.5f)));
  if (indo) {
    // VINCULANDO: o ponto do Nuvio e o do servico, um em volta do outro.
    float ang = reduz ? 0.0f : (float)(agora % 900u) / 900.0f * 6.2832f, ox = px - 22.0f, oy = y + h * 0.5f;
    dkFundo((GfxRect){ ox + cosf(ang) * 7.0f - 4.0f, oy + sinf(ang) * 7.0f - 4.0f, 8, 8 }, 4.0f, NV_C_GLASS_FG, a);
    gfx_cor((GfxRect){ ox - cosf(ang) * 7.0f - 4.0f, oy - sinf(ang) * 7.0f - 4.0f, 8, 8 }, 0.5f, SERVICO[sv].r, SERVICO[sv].g, SERVICO[sv].b, a);
  }
  if (ligado && !reduz && t < 0.62f) {
    float sa = x0 + 38.0f, sb = px + w - 26.0f, mx = px + w * 0.5f, my = y + h * 0.5f;
    float e = 1.0f - powf(1.0f - (t / 0.45f > 1.0f ? 1.0f : t / 0.45f), 3.0f);
    float junta = suave((t - 0.40f) / 0.20f), some = 1.0f - suave((t - 0.50f) / 0.12f);
    if (junta < 1.0f) {
      float rad = 10.0f + 4.0f * e, xa = sa + (mx - sa) * e, xb = sb + (mx - sb) * e;
      dkFundo((GfxRect){ xa - rad, my - rad, rad * 2, rad * 2 }, rad, NV_C_GLASS_FG, (1 - junta) * a);
      gfx_cor((GfxRect){ xb - rad, my - rad, rad * 2, rad * 2 }, 0.5f, SERVICO[sv].r, SERVICO[sv].g, SERVICO[sv].b, (1 - junta) * a);
    }
    if (junta > 0.0f) {
      float rad = 14.0f + 12.0f * junta;
      gfx_cor((GfxRect){ mx - rad, my - rad, rad * 2, rad * 2 }, 0.5f, SERVICO[sv].r, SERVICO[sv].g, SERVICO[sv].b, some * junta * a);
    }
  }
}

// A PAGINA "ADICIONAR AMIGO" (D6-05): o campo que abre a busca, o meu codigo e
// as duas entradas do teclado sem digitar.
static int addTem(int c) {
  return c == AD_CAMPO || teclado_modo_existe(c == AD_CELULAR ? TECLADO_MODO_CELULAR : TECLADO_MODO_FALAR);
}
static void addTecla(SDL_Keycode k, int voltar, int repete) {
  int c = addFoco;
  if (voltar) { trocaCorpo(); addAberto = 0; return; }
  if (k == SDLK_UP) { addFoco = AD_CAMPO; return; }
  if (k == SDLK_DOWN) { if (c == AD_CAMPO) while (++c < AD_N) if (addTem(c)) { addFoco = c; break; } return; }
  if (k == SDLK_LEFT)  { while (--c > AD_CAMPO) if (addTem(c)) { addFoco = c; break; } return; }
  if (k == SDLK_RIGHT) { if (c > AD_CAMPO) while (++c < AD_N) if (addTem(c)) { addFoco = c; break; } return; }
  if (teclaOk(k) && !repete)
    pessoas_abrir_busca(c == AD_CELULAR ? TECLADO_MODO_CELULAR : c == AD_FALAR ? TECLADO_MODO_FALAR : 0);
}
static void desenhaAdicionar(float dx, float a) {
  static const char *ROT[AD_N] = { NULL, "Pelo celular", "Falar" }, *IC[AD_N] = { NULL, "aj_qr-code", "aj_mic" };
  float x0 = SP_X + dx + 32.0f, y = SP_Y + 162.0f, x = x0 + 24.0f, v = focoVisual(animAdd[AD_CAMPO]);
  const char *cod = recomenda_meu_codigo();
  GfxRect cp = { x0, y, 696.0f, 56.0f }, c = { x0, y + 72.0f, 696.0f, 260.0f };
  int k;
  dkTitulo(28, 600, i18n("Adicionar amigo"), NV_C_TEXT_PRIMARY, x0, SP_Y + 112.0f, 696.0f, -0.65f, a);
  dkFundo(cp, 28.0f, DK_VIDRO, (1.0f - v) * a);
  dkFio(cp, 28.0f, (1.0f - v) * a);
  dkCampo(cp, 28.0f, "aj_search", 40.0f, v, a);
  dkTextoEm(21, 600, i18n("Nome ou código do amigo"), tintaEntre(NV_C_GLASS_FG_66, NV_C_GLASS_FG_88, v), x0 + 62.0f, y, 56.0f, 618.0f, a);
  dkBranco(c, 22.0f, 0x09, a);
  dkAroBranco(c, 22.0f, 0x15, a);
  dkTexto(20, 500, i18n("Seu código"), NV_C_GLASS_FG_66, x0 + 24.0f, c.y + 24.0f, 648.0f, a);
  dkTitulo(46, 600, cod[0] ? cod : "\xe2\x80\x94", NV_C_TEXT_PRIMARY, x0 + 24.0f, c.y + 55.0f, 648.0f, -1.25f, a);
  dkBloco(21, 400, i18n("Compartilhe o código ou escolha “Pelo celular” para mostrar o QR Code."), NV_C_GLASS_FG_66,
          x0 + 24.0f, c.y + 118.0f, 648.0f, a, 2);
  for (k = AD_CELULAR; k < AD_N; k++) {
    GfxRect r = { x, c.y + 180.0f, 0, 56.0f };
    if (!addTem(k)) continue;
    agBotao(&r, IC[k], i18n(ROT[k]), animAdd[k], a);
    x += r.w + 12.0f;
  }
  spPisoLista = 0; spFim = c.y + 262.0f;
}

// Uma sugestao (D6-04): a cara, o nome, POR ONDE ela chegou e a acao. Em foco a
// acao e a pilula "Adicionar"; em repouso, o disco de 48. A origem separa
// "alguem que voce talvez conheca" de "um estranho que o app resolveu mostrar".
static void desenhaSugLinha(int i, int idx, float dx, float y, float a, Uint32 agora) {
  const RecSugestao *sg = &sugs[idx];
  float f = (i >= 0 && i < SP_MAX) ? animFoco[i] : 0.0f, v = focoVisual(f);
  float x0 = SP_X + dx + 32.0f, w = agBotaoLargura("aj_user-plus", i18n("Adicionar"));
  char origem[128];
  rec_sugestao_origem(origem, sizeof origem, sg);
  rostoIlha((GfxRect){ x0 + 14.0f, y + 14.0f, 48.0f, 48.0f }, sg->avatar, sg->nome, sg->id, 0, a, agora);
  if (v > 0.001f) {
    GfxRect p = { x0 + 682.0f - w, y + 10.0f, w, 56.0f };
    agBotao(&p, "aj_user-plus", i18n("Adicionar"), f, a * v);
  }
  if (v < 0.999f) circBotao((GfxRect){ x0 + 634.0f, y + 14.0f, 48.0f, 48.0f }, "aj_user-plus", 0.0f, a * (1.0f - v));
  pessoaTexto(x0, y, 76.0f, v > 0.5f ? 588.0f - w : 540.0f, sg->nome, origem, 0.0f, a);
}

// Um PEDIDO DE AMIZADE (D6-03): Aceitar e o X redondo (Recusar). O foco anda
// entre os dois por `pedCol`.
static void desenhaPedidoLinha(int i, int idx, float dx, float y, float a, Uint32 agora) {
  const RecPessoa *pp = &peds[idx];
  float x0 = SP_X + dx + 32.0f, w = agBotaoLargura("aj_check", i18n("Aceitar"));
  const char *nome = pp->apelido[0] ? pp->apelido : (pp->nome[0] ? pp->nome : "?");
  GfxRect xb = { x0 + 634.0f, y + 14.0f, 48.0f, 48.0f };
  GfxRect p = { xb.x - 16.0f - w, y + 10.0f, w, 56.0f };
  rostoIlha((GfxRect){ x0 + 14.0f, y + 14.0f, 48.0f, 48.0f }, pp->avatar, nome, pp->pub, 0, a, agora);
  pessoaTexto(x0, y, 76.0f, p.x - 16.0f - (x0 + 78.0f), nome, pp->bio[0] ? pp->bio : i18n("Quer ser seu amigo"), 0.0f, a);
  agBotao(&p, "aj_check", i18n("Aceitar"), foco_vivo(&pedCol, i * 2, aberto && foco == i && pedCol == 0), a);
  circBotao(xb, "aj_x", foco_vivo(&pedCol, i * 2 + 1, aberto && foco == i && pedCol == 1), a);
#ifdef NV_TOUCH_UI
  toqueSocialAlvo(i, 0, p);
  toqueSocialAlvo(i, 1, xb);
#endif
}

// UM AMIGO (D6-04): o rosto (anel e ponto se esta vendo agora), o nome e o que
// ele fez por ultimo; vendo agora, o play redondo. OK abre o perfil dele.
static void desenhaAmigoLinha(int i, int idx, float dx, float y, float a, Uint32 agora) {
  const RecContato *c = &ctts[idx];
  float f = (i >= 0 && i < SP_MAX) ? animFoco[i] : 0.0f;
  float x0 = SP_X + dx + 32.0f, h = 73.0f, larg = 604.0f;
  const SvAmigo *am = (cttSv[idx] >= 0) ? socialvis_amigo(cttSv[idx]) : NULL;
  int vivo = am && am->agora && am->nTit > 0;
  char linha2[260];
  superficieItem((GfxRect){ x0, y, 696.0f, h }, SP_LINHA_RAIO / h, f, a);
  rostoIlha(dkPerto((GfxRect){ x0 + 14.0f, y + 13.0f, 48.0f, 48.0f }, f, 1.16f),
            am ? am->avatar : c->avatar, c->nome, c->id, 0, a, agora);
  // Quem assiste agora tem a acao na propria linha (D6-08): → e OK chamam para assistir junto.
  if (vivo) larg = 604.0f - dp_acao(x0 + 684.0f, y + 0.5f * h, "aj_play", i18n("Assistir junto"), acaoT(i), 0.0f, 0.0f, a) - 12.0f;
  if (am && am->nTit > 0) {
    char st[160];
    const SvEvento *e = &am->tit[0];
    socialvis_status(e, st, sizeof st);
    if (vivo) {
      const char *resto = strstr(st, " \xc2\xb7 ");
      snprintf(linha2, sizeof linha2, "%s \xc2\xb7 %s%s", i18n("Agora"), e->titulo, resto ? resto : "");
    } else snprintf(linha2, sizeof linha2, "%s%s%s", e->titulo, st[0] ? " \xc2\xb7 " : "", st);
  } else snprintf(linha2, sizeof linha2, "%s", i18n("Ainda sem atividade"));
  if (vivo) {   // o ponto verde vai com a frase, e nao num aro em volta do rosto
    dkFundo((GfxRect){ x0 + 78.0f, y + 49.0f, 9.0f, 9.0f }, 4.5f, NV_C_DOCK_ASSISTINDO, a);
    dkTexto(21, 600, c->nome, NV_C_TEXT_PRIMARY, x0 + 78.0f, y + (h - 53.0f) * 0.5f, larg, a);
    dkTexto(20, 500, linha2, dkApoio(NV_C_GLASS_FG_66, f), x0 + 96.0f, y + (h - 53.0f) * 0.5f + 29.0f, larg - 18.0f, a);
  } else pessoaTexto(x0, y, h, larg, c->nome, linha2, focoVisual(f), a);
  // O SELO DE CRIADOR logo depois do nome, quando cabe.
  if (rec_selo_pessoa_largura(c->selo) > 0.0f) {
    float nw = fminf(dkLargura(21, 600, c->nome), larg);
    if (nw + 12.0f + rec_selo_pessoa_largura(c->selo) <= larg)
      rec_selo_pessoa(x0 + 78.0f + nw + 12.0f, y + 10.0f + (25.0f - BADGE_H) * 0.5f, c->selo, a);
  }
}

// ATIVIDADE VAZIA (D5-04): diz o que vai aparecer e oferece o caminho.
static float desenhaAtividadeVazia(float dx, float a) {
  return desenhaVazioDock(dx, "aj_activity", 56.0f, "Nenhuma atividade ainda",
                          "Veja aqui o que você e seus amigos assistiram a cada dia.",
                          "aj_user-plus", "Encontrar amigos", animFoco[0], a);
}
// O DIA (D1-10): 21/600 em $glass-fg e o fio #313134 ate a borda.
static void desenhaDia(float x, float y, const char *rot, float a) {
  float w = dkTexto(21, 600, rot, NV_C_GLASS_FG, x + 32.0f, y + 2.0f, 600.0f, a);
  dkFundo((GfxRect){ x + 32.0f + w + 12.0f, y + 14.0f, 696.0f - w - 12.0f, 1.0f }, 0.0f, DK_COR(0x31, 0x31, 0x34, 0xFF), a);
}

// UMA LINHA DO FEED (D1-10): 105 de altura, o rosto de 48, tres linhas (nome
// 22/700 com o verbo 20/400, o titulo 20/500 e quando 20/400) e o cartaz de
// 62x93 a direita. O verbo e chave de i18n inteira; a frase com o nome dentro
// nunca seria.
static const char *metaEspacada(const char *m, int mais, char *d, size_t tam);
static void desenhaAtvLinha(int i, float dx, float y, float a, Uint32 agora) {
  const SvEvento *e = socialvis_evento(i);
  float f = (i >= 0 && i < SP_MAX) ? animFoco[i] : 0.0f;
  float x0 = SP_X + dx + 32.0f, tx = x0 + 78.0f, larg = 524.0f;
  char linha[220], ep[24], q[48], tit[220];
  if (!e) return;
  superficieItem((GfxRect){ x0, y, 696.0f, SPA_H }, 16.0f / SPA_H, f, a);
  // O GESTO DA ATIVIDADE: o rosto e o cartaz chegam 3 px mais perto um do outro.
  rostoIlha(dkPerto((GfxRect){ x0 + 14.0f + 3.0f * f, y + 28.5f, 48.0f, 48.0f }, f, 1.16f),
            e->pessoaAvatar, e->pessoaNome, e->pessoaId, e->acao == SV_AGORA, a, agora);
  capaArteLarg(dkPerto((GfxRect){ x0 + 620.0f - 3.0f * f, y + 6.0f, SPI_CAP_W, SPI_CAP_H }, f, 1.06f), e->poster[0] ? e->poster : e->arte, SPI_CAP_RAIO, SPI_CAP_W, a);
  atvEp(e, ep, sizeof ep);
  if (ep[0]) snprintf(tit, sizeof tit, "%s \xc2\xb7 %s", e->titulo, ep);
  else snprintf(tit, sizeof tit, "%s", e->titulo);
  // QUANDO, e o que o cartao da home tambem diria: "faltam 12 min".
  socialvis_quando(e->quando, q, sizeof q);
  linha[0] = 0;
  if (e->acao == SV_AGORA && e->restanteMin > 0)
    snprintf(linha, sizeof linha, i18n("faltam %d min"), e->restanteMin);
  // A NOTA DO TRACKER, quando houve: a linha diz o que a pessoa achou, nao so
  // que viu. (A saida do player, "parou aos 18%", nao chega mais ao feed.)
  else if (e->nota > 0)
    snprintf(linha, sizeof linha, i18n("Nota %d/10"), (e->nota + 5) / 10);
  juntar(linha, sizeof linha, q);
  { float nw = dkTexto(22, 700, e->pessoaNome, NV_C_GLASS_FG, tx, y + 10.0f, larg * 0.6f, a);
    dkTexto(20, 400, i18n(socialvis_verbo(e)), dkApoio(NV_C_GLASS_FG_66, f), tx + nw + 7.0f, y + 12.0f, larg - nw - 7.0f, a);
    dkTexto(20, 500, tit, NV_C_GLASS_FG, tx, y + 42.0f, larg, a);
    if (linha[0]) dkTexto(20, 400, metaEspacada(linha, 1, tit, sizeof tit), dkApoio(NV_C_GLASS_FG_62, f), tx, y + 71.0f, larg, a); }
}

// PILULA DE ACAO (D3-05, D4-*, D5-04, D7-*): 56 de altura, 24 de recuo, icone
// de 20 e 10 ate o rotulo. r->w == 0: a largura sai do texto; r->x < 0: centra
// em -r->x. A largura nao muda com o foco, para a fila nao andar.
static float agBotaoLargura(const char *ic, const char *rot) {
  return ceilf(48.0f + (ic ? 30.0f : 0.0f) + dkLargura(21, 600, rot));
}
static void agBotao(GfxRect *r, const char *ic, const char *rot, float f, float a) {
  float v = focoVisual(f), tx;
  if (r->w <= 0.0f) r->w = agBotaoLargura(ic, rot);
  if (r->x < 0.0f) r->x = -r->x - r->w * 0.5f;
  botaoSup(*r, 0.5f, f, a);
  tx = r->x + 24.0f;
  if (ic) { dkIconeBotao(ic, tx, r->y + (r->h - 20.0f) * 0.5f, 20.0f, v, a); tx += 30.0f; }
  dkRotuloBotao(rot, tx, r->y, r->h, r->x + r->w - 22.0f - tx, v, a);
}
// Cabecalho de grupo da Agenda: 48 de altura, o rotulo 20/500 e o fio #313134.
static void agGrupo(float dx, float y, int g, int primeiro, float a) {
  static const char *NOME[6] = { "Hoje", "Amanhã", "Esta semana", "Próxima semana", "Mais adiante", "Sem data prevista" };
  float x0 = SP_X + dx + 32.0f, w;
  char hoje[96];
  const char *rot = i18n(NOME[g < 0 || g > 5 ? 5 : g]);
  if (g == 0) { agendaui_dock_hoje(hoje, sizeof hoje); rot = hoje; }   /* D7-01: "Hoje · Sexta-feira, 4 de dezembro" */
  dkFundo((GfxRect){ x0 + 15.0f, y, 2.0f, SPAG_GRUPO }, 0.0f,
          primeiro ? NV_C_HOME21_C_131417 : DK_COR(0x43, 0x43, 0x46, 0xFF), a);
  w = dkTexto(20, 500, rot, NV_C_GLASS_FG_66, x0 + 42.0f, y + 12.0f, 500.0f, a);
  dkFundo((GfxRect){ x0 + 52.0f + w, y + 24.0f, 644.0f - w, 1.0f }, 0.0f, DK_COR(0x31, 0x31, 0x34, 0xFF), a);
}
static void agLinha(float dx, float y, const AgItem *it, int i, float f, float a) {
  float x0 = SP_X + dx + 32.0f, tx = x0 + 194.0f, tw = 432.0f - 190.0f * anim_clamp(acaoT(i), 0, 1), epw;
  int prox = i == 0, ultimo = i == nAg - 1, sino;
  char data[200], ep[32];
  unsigned trilho = DK_COR(0x43, 0x43, 0x46, 0xFF);
  GfxRect d = { x0 + 7.5f, y + 39.5f, 17.0f, 17.0f }, ar = { x0 + 52.0f, y + 13.0f, 126.0f, 71.0f };
  dkFundo((GfxRect){ x0 + 15.0f, y, 2.0f, 41.0f }, 0.0f, prox ? NV_C_HOME21_C_539AC1 : trilho, a);
  if (!ultimo) dkFundo((GfxRect){ x0 + 15.0f, y + 55.0f, 2.0f, 41.0f }, 0.0f, trilho, a);
  dkFundo(d, 8.5f, prox ? NV_C_HOME21_C_F6F6FA : NV_C_HOME21_C_181A20, a);
  dkAro(d, 8.5f, 3.0f, prox ? NV_C_HOME21_C_539AC1 : NV_C_HOME21_C_62656D, a);
  superficieItem((GfxRect){ x0 + 42.0f, y + 4.0f, 654.0f, 89.0f }, 16.0f / 89.0f, f, a);
  agendaui_dock_arte(ar, it, 10.0f, a);
  agendaui_dock_textos(it, data, sizeof data, ep, sizeof ep);
  epw = ep[0] ? dkLargura(20, 500, ep) + 10.0f : 0.0f;
  { float nw = dkTexto(22, 700, it && it->titulo[0] ? it->titulo : i18n("Série"), NV_C_GLASS_FG, tx, y + 20.0f, tw - epw, a);
    dkTexto(20, 500, ep, dkApoio(NV_C_GLASS_FG_66, f), tx + nw + 10.0f, y + 22.0f, 0.0f, a); }
  dkTexto(21, 400, data, dkApoio(NV_C_GLASS_FG_66, f), tx, y + 52.0f, tw, a);
  sino = agendaui_dock_sino(it);
  // O LEMBRETE NA PROPRIA LINHA (D7-07): → entra no sino e o OK liga ou desliga. O sino
  // balanca uma vez ao ligar.
  if (sino) {
    float t = (float)(SDL_GetTicks() - agSinoEm) / 1000.0f, giro = 0.0f;
    if (i == foco && agSinoEm && sino == 2 && t < 1.2f && !ajustes_animacoes_reduzidas()) giro = 0.34f * sinf(19.6f * t) * expf(-4.0f * t);
    if (sino == 2 || i == foco) dp_acao(x0 + 684.0f, y + 48.5f, sino == 2 ? "aj_bell-ring" : "aj_bell",
                                        i18n(sino == 2 ? "Remover lembrete" : "Lembrar"), acaoT(i), 0.0f, giro, a * (sino == 2 ? 1.0f : anim_clamp(f, 0, 1)));
  }
}
static float cartaoEstado(float dx, float y, const char *ic, const char *tit, const char *txt,
                          const char *ic1, const char *rot1, const char *ic2, const char *rot2, float a);
// AGENDA COMPLETA (D7-02): Voltar de 48 com o rotulo 21/500, os filtros de 56 e
// as linhas de 83 por mes (arte 112x63, titulo 21/600, dia e rede 20/500).
static void desenhaAgMes(float dx, float a) {
  static const char *F[3] = { "Tudo", "Séries", "Filmes" };
  float x0 = SP_X + dx + 32.0f, x = x0, y, base = listaBase();
  GfxRect v = { x0, SP_Y + 112.0f, 48.0f, 48.0f };
  circBotao(v, "aj_arrow-left", agMesAnim[0], a);
  if (spPont) ponteiro_alvo(v.x, v.y, v.w, v.h, ponteiroAgMes, ponteiroAgMesOk, 0, 0);
  dkTexto(21, 500, i18n("Agenda completa"), NV_C_TEXT_PRIMARY, x0 + 60.0f, SP_Y + 124.0f, 600.0f, a);
  for (int k = 0; k < 3; k++) {
    const char *rot = i18n(F[k]);
    float f = agMesAnim[1 + k], fv = focoVisual(f);
    GfxRect r = { x, SP_Y + 170.0f, ceilf(48.0f + dkLargura(21, 500, rot)), 56.0f };
    if (k == agMesFiltro) dkFundo(r, 28.0f, DK_ESCOLHIDO, a * (1.0f - fv));
    else { dkFundo(r, 28.0f, DK_VIDRO, a * (1.0f - fv)); dkFio(r, 28.0f, a * (1.0f - fv)); }
    if (fv > 0.001f) botaoSup(r, 0.5f, f, a * fv);
    dkRotuloBotao(rot, r.x + 24.0f, r.y, r.h, 0.0f, fv, a);
    if (spPont) ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroAgMes, ponteiroAgMesOk, 1, k);
    x += r.w + 12.0f;
  }
  spPisoLista = 1;
  y = AGMES_TOPO - agMesRol;
  if (nAgMes == 0) {
    spFim = cartaoEstado(dx, y, "aj_calendar-days", "Nada previsto",
                         "Siga uma série ou salve um filme que ainda não estreou. Os próximos episódios aparecem aqui.",
                         NULL, NULL, NULL, NULL, a);
    return;
  }
  { GfxRecorteAnt rAnt = gfx_recorte_dentro(SP_X + dx, AGMES_TOPO - 6.0f, SP_W, base - AGMES_TOPO + 6.0f);
    for (int i = 0; i < nAgMes; i++) {
      const AgItem *it = agItem(agMesIdx[i]);
      int mes = i == 0 || agMesChave(it) != agMesChave(agItem(agMesIdx[i - 1]));
      char tit[220], ep[32], sub[120];
      if (!it) continue;
      if (mes) {
        if (y + AGMES_MES_H > AGMES_TOPO - 6.0f && y < base) {
          agendaui_dock_mes(it, sub, sizeof sub);
          dkTexto(20, 500, sub, NV_C_GLASS_FG_66, x0, y, 696.0f, a);
        }
        y += AGMES_MES_H;
      }
      if (y + AGMES_ROW_H > AGMES_TOPO - 6.0f && y < base) {
        GfxRect r = { x0, y, 696.0f, AGMES_ROW_H };
        superficieItem(r, 16.0f / AGMES_ROW_H, agMesAnim[4 + i], a);
        agendaui_dock_arte((GfxRect){ x0 + 14.0f, y + 10.0f, 112.0f, 63.0f }, it, 14.0f, a);
        agendaui_dock_dia(it, sub, sizeof sub, ep, sizeof ep);
        snprintf(tit, sizeof tit, ep[0] ? "%s \xc2\xb7 %s" : "%s", it->titulo[0] ? it->titulo : i18n("Série"), ep);
        dkTexto(21, 600, tit, NV_C_TEXT_PRIMARY, x0 + 142.0f, y + 15.0f, 540.0f, a);
        dkTexto(20, 500, sub, NV_C_GLASS_FG_66, x0 + 142.0f, y + 44.0f, 540.0f, a);
        dkPapel = 0.0f;
        if (spPont) ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, AGMES_TOPO, base, ponteiroAgMes, ponteiroAgMesOk, 2 + i, 0);
      }
      y += AGMES_PASSO;
    }
    gfx_recorte_voltar(rAnt); }
  spFim = y - (AGMES_PASSO - AGMES_ROW_H) - 10.0f + agMesRol;   /* painel de 680 na prancha */
}
// CARTAO DE ESTADO (D7-03/05): 696 em $glass-chip, raio 32, com o icone de 40, o
// titulo 21/500, a frase 21/400 em ate duas linhas e as acoes, tudo centrado.
// Devolve a base do cartao.
static float cartaoEstado(float dx, float y, const char *ic, const char *tit, const char *txt,
                          const char *ic1, const char *rot1, const char *ic2, const char *rot2, float a) {
  float x0 = SP_X + dx + 32.0f, cx = x0 + 348.0f, h = rot2 ? 387.0f : rot1 ? 315.0f : 243.0f;
  dkFundo((GfxRect){ x0, y, 696.0f, h }, 32.0f, NV_C_GLASS_CHIP, a);
  dkIcone(ic, cx - 20.0f, y + 48.0f, 40.0f, NV_C_GLASS_FG_88, a);
  { float w = dkLargura(21, 500, i18n(tit));
    dkTexto(21, 500, i18n(tit), NV_C_TEXT_PRIMARY, w > 632.0f ? x0 + 32.0f : cx - w * 0.5f, y + 104.0f, 632.0f, a); }
  txt_bloco_centro_bruto(txt_papel_vod(21, 400), i18n(txt), GFX_TOK_BYTES(NV_C_GLASS_FG_66), x0 + 32.0f, y + 145.0f, 632.0f, 25.0f,
                         GFX_TOK_A(NV_C_GLASS_FG_66) * a, 2);
  for (int k = 0; k < 2; k++) {
    const char *rot = k ? rot2 : rot1;
    GfxRect b = { -cx, y + 211.0f + 72.0f * (float)k, 0, 56.0f };
    if (!rot) break;
    agBotao(&b, k ? ic2 : ic1, i18n(rot), animFoco[k], a);
    if (spPont) ponteiro_alvo(b.x, b.y, b.w, b.h, ponteiroLinhaAba, NULL, k, 0);
  }
  return y + h;
}
static float desenhaAgendaVazia(float dx, float y, float a) {
  if (rede_saude_offline())
    return cartaoEstado(dx, y, "aj_cloud-off", "Não foi possível carregar a agenda",
                        "As datas dos próximos episódios não chegaram do catálogo. Seus salvos e o player continuam funcionando.",
                        "aj_rotate-cw", "Tentar de novo", NULL, NULL, a);
  return cartaoEstado(dx, y, "aj_calendar-days", "Nada previsto",
                      "Siga uma série ou salve um filme que ainda não estreou. Os próximos episódios aparecem aqui.",
                      "aj_bookmark", "Ir para Salvos", "aj_calendar-days", "Abrir agenda completa", a);
}

// A FOLHA DE EDITAR ABAS (D1-03..06): apoio 21/400 em y152, linhas de 696x68
// (raio 20, passo 76) a partir de y185, icone de 22 em x+20, nome 21/600 em x+62
// e tres botoes redondos de 46 (olho, Subir, Descer) em x+522/580/638. A linha
// do foco e $glass-info; a que acabou de andar ganha o fio e a segunda linha
// ("Subiu uma posicao"), e a unica que sobrou ligada explica por que o olho dela
// e um cadeado. No fim, "Voltar para salvar" ja no passo das linhas.
#define SPE_LIN_H   68.0f
#define SPE_PASSO   76.0f
#define SPE_BTN     46.0f
#define SPE_TOPO   (SP_Y + 145.0f)
#ifdef NV_TOUCH_UI
static void toqueEditarFocar(int i, int b) { editLin = i; editCol = b; }
static void toqueEditarOk(int i, int b) { toqueEditarFocar(i, b); editarAtivar(); }
#endif
static void editBotao(GfxRect r, const char *ic, float f, int sem, unsigned cor, float a) {
  float v = focoVisual(f);
  dkFundo(r, r.h * 0.5f, sem ? DK_COR(0xFF, 0xFF, 0xFF, 0x04) : NV_C_GLASS_INFO, a * (1.0f - v));
  dkAroBranco(r, r.h * 0.5f, 0x0F, a * (1.0f - v));
  dkFocoSeg(r, r.h * 0.5f, v, a);
  dkIconeFoco(ic, r.x + 12.0f, r.y + 12.0f, 22.0f, sem ? NV_C_GLASS_FG_32 : cor, v, a);
}
static void desenhaEditar(float dx, float a) {
  int ids[SP_ABA_N], n = editIds(ids), i, c;
  float x0 = SP_X + dx + 32.0f, y;
#ifdef NV_TOUCH_UI
  (void)toqueEditarRolar;   /* a folha cabe inteira: nao rola */
#endif
  dkTexto(21, 400, i18n("Mostre, oculte ou reordene as abas."), NV_C_GLASS_FG_66, x0, SP_Y + 112.0f, 696.0f, a);
  for (i = 0; i < n; i++) {
    int id = ids[i], lig = abaLiga[id], trava = lig && nLigadas() <= 1, naLinha = i == editLin;
    float al = a * (lig ? 1.0f : 0.55f);
    const char *sub = naLinha && id == editMovAba ? (editMovDir < 0 ? "Subiu uma posição" : "Desceu uma posição")
                    : naLinha && trava ? "A última aba precisa ficar ativa" : NULL;
    GfxRect lr;
    y = SPE_TOPO + editLugar[id] * SPE_PASSO;
    lr = (GfxRect){ x0, y, 696.0f, SPE_LIN_H };
    if (naLinha) {
      dkFundo(lr, 20.0f, NV_C_GLASS_INFO, a);
      if (id == editMovAba) dkAro(lr, 20.0f, 1.0f, NV_C_GLASS_DIVIDER, a);
    }
    if (id == SP_ABA_SENSE) senseMarca((GfxRect){ x0 + 20.0f, y + 23.0f, 22.0f, 22.0f }, al);
    else dkIcone(iconeAba(id), x0 + 20.0f, y + 23.0f, 22.0f, NV_C_TEXT_PRIMARY, al);
    if (sub) {
      dkTexto(21, 600, i18n(rotuloAba(id)), NV_C_TEXT_PRIMARY, x0 + 62.0f, y + 8.0f, 448.0f, a);
      dkTexto(20, 500, i18n(sub), NV_C_GLASS_FG_88, x0 + 62.0f, y + 37.0f, 448.0f, a);
    } else dkTexto(21, 600, i18n(rotuloAba(id)), NV_C_TEXT_PRIMARY, x0 + 62.0f, y + 22.0f, 448.0f, a);
    for (c = 0; c < 3; c++) {
      GfxRect r = { x0 + 522.0f + (float)c * 58.0f, y + 11.0f, SPE_BTN, SPE_BTN };
      int sem = (c == 1 && i == 0) || (c == 2 && i == n - 1);
      const char *ic = c == 1 ? "aj_arrow-up" : c == 2 ? "aj_arrow-down"
                     : trava ? "aj_lock-keyhole" : lig ? "aj_eye" : "aj_eye-off";
#ifdef NV_TOUCH_UI
      if (aberto && entrada > .999f && trocaT > .999f) ponteiro_alvo(r.x, r.y, r.w, r.h, toqueEditarFocar, toqueEditarOk, i, c);
#endif
      editBotao(r, ic, editAnim[id][c], sem, c == 0 && !lig ? NV_C_GLASS_FG_62 : NV_C_GLASS_FG_88, a);
    }
  }
  y = SPE_TOPO + (float)n * SPE_PASSO;
  dkIcone("aj_corner-down-left", x0 + 12.0f, y + 9.0f, 18.0f, NV_C_GLASS_FG_66, a);
  dkTexto(20, 500, i18n("Voltar para salvar"), NV_C_GLASS_FG_66, x0 + 38.0f, y + 6.0f, 600.0f, a);
  spPisoLista = 0;
  spFim = y + 51.0f;   /* D1-03: painel de 676 com as seis abas */
}

// O CARTAO DE EXCLUIR (D4-03), no lugar da linha da categoria: 696x201, #28282B
// com fio #FFFFFF18, disco vermelho de 48, a pergunta 24/600 e as duas respostas.
#define CAT_EXC_H 201.0f
static void desenhaExcluirCat(float x0, float y, float a) {
  GfxRect c = { x0, y, 696.0f, CAT_EXC_H }, d = { x0 + 24.0f, y + 24.0f, 48.0f, 48.0f };
  float x = x0 + 24.0f;
  dkFundo(c, 22.0f, DK_COR(0x28, 0x28, 0x2B, 0xFF), a);
  dkAroBranco(c, 22.0f, 0x18, a);
  dkFundo(d, 24.0f, DK_COR(0xFF, 0x79, 0x79, 0x1C), a);
  dkIcone("aj_trash-2", d.x + 13.0f, d.y + 13.0f, 22.0f, NV_C_PRESSURE_CRIT, a);
  dkTextoEm(24, 600, popTitulo, NV_C_TEXT_PRIMARY, d.x + 64.0f, d.y, 48.0f, c.w - 112.0f, a);
  dkTexto(21, 400, popSub, NV_C_GLASS_FG_66, x, y + 84.0f, 648.0f, a);
  for (int i = 0; i < 2 && i < popN; i++) {
    const char *rot = i18n(popL[i].rot), *ic = i ? "aj_trash-2" : NULL;
    float v = focoVisual(popAnim[i]);
    GfxRect r = { x, y + 121.0f, agBotaoLargura(ic, rot), 56.0f };
    if (i == 0) agBotao(&r, ic, rot, popAnim[i], a);
    else {
      // Excluir em repouso e a pilula avermelhada; em foco, a mesma dos botoes.
      dkFundo(r, 28.0f, DK_COR(0xF8, 0x75, 0x75, 0x17), a * (1.0f - v));
      if (v > 0.001f) { dkSombraFoco(r, 28.0f, v * a); dkFundo(r, 28.0f, DK_BTN_FOCO, v * a); }
      dkIcone(ic, r.x + 24.0f, r.y + 18.0f, 20.0f, DK_COR(0xFF, 0xB4, 0xB4, 0xFF), a * (1.0f - v));
      if (v > 0.001f) dkIconeBotao(ic, r.x + 24.0f, r.y + 18.0f, 20.0f, 1.0f, a * v);
      dkTextoEm(21, 500, rot, DK_COR(0xFF, 0xB4, 0xB4, 0xFF), r.x + 54.0f, r.y, r.h, 0.0f, a * (1.0f - v));
      if (v > 0.001f) dkRotuloBotao(rot, r.x + 54.0f, r.y, r.h, 0.0f, 1.0f, a * v);
    }
    if (a > 0.99f) ponteiro_alvo(r.x, r.y, r.w, r.h, focoExcluirCat, okExcluirCat, i, popCat);
    x += r.w + 12.0f;
  }
}

// GERENCIAR CATEGORIAS (D4-01): titulo 28/600 em y152, apoio 21/400 e linhas de
// 76 (passo 84) a partir de y227 com o disco da pasta, nome e contagem,
// "Renomear" e a lixeira. No fim, "Nova categoria". Com a pergunta de excluir
// aberta (D4-03) as linhas ficam em 73 e sem os botoes, e a da categoria da
// lugar ao cartao.
static void desenhaGerCats(float dx, float a) {
  int n = sorg_n_categorias(), i, exc = perguntaCategoriaTV();
  float x0 = SP_X + dx + 32.0f, y = SP_Y + 187.0f, alt = exc ? 73.0f : 76.0f;
  dkTitulo(28, 600, i18n("Categorias"), NV_C_TEXT_PRIMARY, x0, SP_Y + 112.0f, 696.0f, -0.65f, a);
  dkTexto(21, 400, i18n("As categorias aparecem na ordem de criação."), NV_C_GLASS_FG_66, x0, SP_Y + 154.0f, 696.0f, a);
  if (exc) ponteiro_camada();
  for (i = 0; i < n; i++) {
    int id = sorg_categoria_id(i), c = contaNaCategoria(id);
    const char *nome = sorg_categoria_nome_id(id), *ren = i18n("Renomear");
    char sub[48];
    float yd = y + (alt - 48.0f) * 0.5f, w = agBotaoLargura("aj_pencil", ren);
    GfxRect d = { x0 + 14.0f, yd, 48.0f, 48.0f }, p = { x0 + 618.0f - w, y + 10.0f, w, 56.0f };
    if (exc && id == popCat) {
      desenhaExcluirCat(x0, y, a * (ajustes_animacoes_reduzidas() ? 1.0f : anim_suave(popEntrada)));
      y += CAT_EXC_H + 8.0f;
      continue;
    }
    if (c > 0) snprintf(sub, sizeof sub, i18n(c == 1 ? "%d título" : "%d títulos"), c);
    else snprintf(sub, sizeof sub, "%s", i18n("Sem títulos"));
    dkFundo(d, 24.0f, NV_C_GLASS_CHIP, a);
    dkIcone("aj_folder", d.x + 13.0f, d.y + 13.0f, 22.0f, NV_C_TEXT_PRIMARY, a);
    pessoaTexto(x0, y, alt, exc ? 604.0f : p.x - 16.0f - (x0 + 78.0f), nome ? i18n(nome) : "", sub, 0.0f, a);
    if (!exc) {
      agBotao(&p, "aj_pencil", ren, animGer[i][0], a);
      circBotao((GfxRect){ x0 + 634.0f, y + 14.0f, 48.0f, 48.0f }, "aj_trash-2", animGer[i][1], a);
    }
    y += alt + 8.0f;
  }
  spPisoLista = 1; spFim = y;
  if (!exc) {
    GfxRect b = { x0, y, 0, 56.0f };
    agBotao(&b, "aj_plus", i18n("Nova categoria"), animGer[n < SORG_CAT_MAX ? n : SORG_CAT_MAX][0], a);
    spFim = b.y + 56.0f;
  }
}

// O CONVITE DO SIMKL (D4-06/07): cartao de 178 com a corrente, o titulo 21/500, a
// frase 21/400 e "Ligar o Simkl".
static void desenhaSimklCartao(float x0, float y, float a) {
  GfxRect c = { x0, y, 696.0f, SP_SIMKL_H };
  int k = simklIdx() < SP_MAX ? simklIdx() : 0;
  dkBranco(c, 22.0f, 0x09, a);
  dkAroBranco(c, 22.0f, 0x15, a);
  dkIcone("aj_link", c.x + 24.0f, c.y + 25.0f, 24.0f, NV_C_TEXT_PRIMARY, a);
  dkTexto(21, 500, i18n("Sua lista do Simkl"), NV_C_TEXT_PRIMARY, c.x + 64.0f, c.y + 24.0f, 600.0f, a);
  dkTexto(21, 400, i18n("Conecte o Simkl para ver o que salvou em outros dispositivos."), NV_C_GLASS_FG_66,
          c.x + 24.0f, c.y + 61.0f, 648.0f, a);
  { GfxRect b = { c.x + 24.0f, c.y + 98.0f, 0, 56.0f };
    agBotao(&b, "aj_qr-code", i18n("Ligar o Simkl"), animFoco[k], a);
    if (spPont) ponteiro_alvo(b.x, b.y, b.w, b.h, ponteiroLinhaAba, NULL, simklIdx(), 0); }
}
// ESTADO VAZIO da Dock (D4-05, D5-04): o icone em y208, a frase 38/600 e o apoio
// 21/400, com a acao embaixo. `y0` e o topo do icone; devolve a base da pilula.
static float desenhaVazioDock(float dx, const char *ic, float tam, const char *tit, const char *txt,
                              const char *icB, const char *rotB, float f, float a) {
  float x0 = SP_X + dx + 32.0f, y = SP_Y + 168.0f;
  dkIcone(ic, x0, y, tam, NV_C_GLASS_FG_88, a);
  y += tam + 16.0f;
  dkTitulo(38, 600, i18n(tit), NV_C_TEXT_PRIMARY, x0, y - 2.5f, 696.0f, -1.2f, a);
  y += 57.0f;
  y += dkBloco(21, 400, i18n(txt), NV_C_GLASS_FG_66, x0, y, 696.0f, a, 3) - 26.0f + 25.0f + 16.0f;
  if (rotB) {
    GfxRect b = { x0, y, 0, 56.0f };
    agBotao(&b, icB, i18n(rotB), f, a);
    if (spPont) ponteiro_alvo(b.x, b.y, b.w, b.h, ponteiroLinhaAba, NULL, 0, 0);
  }
  return y + 56.0f;
}
// CARREGANDO (D7-04): quatro linhas com a forma do que vem, em $glass-chip com
// os ossos em $solid-row-focus, e a frase embaixo. O foco fica na faixa de abas
// (nVisiveis = 0). Devolve a base do conteudo.
static float desenhaEsqueleto(float dx, float y, float lw, float lh, float raio, const char *txt, float a) {
  float x0 = SP_X + dx + 32.0f, tx = x0 + 30.0f + lw;
  for (int k = 0; k < 4; k++) {
    dkFundo((GfxRect){ x0, y, 696.0f, 104.0f }, 16.0f, NV_C_GLASS_CHIP, a);
    dkFundo((GfxRect){ x0 + 14.0f, y + (104.0f - lh) * 0.5f, lw, lh }, raio, NV_C_SOLID_ROW_FOCUS, a);
    dkFundo((GfxRect){ tx, y + 33.0f, 260.0f, 16.0f }, 8.0f, NV_C_SOLID_ROW_FOCUS, a);
    dkFundo((GfxRect){ tx, y + 59.0f, 160.0f, 12.0f }, 6.0f, NV_C_SOLID_ROW_FOCUS, a);
    y += 114.0f;
  }
  dkTexto(20, 500, i18n(txt), NV_C_GLASS_FG_66, x0, y, 696.0f, a);
  return y + 58.0f;
}
static float desenhaSalvosCarregando(float dx, float a) {
  static const float C[3][2] = { { 0.0f, 150.0f }, { 162.0f, 120.0f }, { 294.0f, 130.0f } };
  for (int k = 0; k < 3; k++)
    dkFundo((GfxRect){ SP_X + dx + 32.0f + C[k][0], SP_Y + 112.0f, C[k][1], 48.0f }, 24.0f, NV_C_GLASS_CHIP, a);
  return desenhaEsqueleto(dx, SP_Y + 170.0f, 56.0f, 84.0f, 16.0f, "Carregando seus salvos…", a);
}
static void desenhaVazio(float dx, float a) {
  // DESTINO SIMKL SEM VINCULO (issue #110): "sua lista esta vazia" seria lido
  // como "o Plan to Watch esta vazio". O que falta e o vinculo, e e isso que sai.
  const char *semSimkl = simkl_aviso_sem_vinculo(ajustes_salvos_no_simkl());
  desenhaVazioDock(dx, "aj_bookmark-plus", 54.0f, semSimkl ? semSimkl : "Sua lista está vazia",
                   semSimkl ? "O + salva no Plan to Watch do Simkl, e ele ainda não está vinculado nesta TV."
                            : "Salve filmes e séries no Explorar para encontrá-los aqui.",
                   "aj_compass", "Abrir o Explorar", animFoco[0], a);
}

// 1 = o veu ja esta no fundo (a copia parada foi pintada com ele).
static int veuNoFundo;

// Veu em tela real inteira. No Solido ele entra na mesma passada da copia de
// spainel_fundo; no Vidro e um retangulo por cima da Home nitida.
static void veuInteiro(float alfa) {
  ESCALA_REAL_INI();
  gfx_cor((GfxRect){ 0, 0, NV_LAYOUT_REAL_W, 1080.0f }, 0.0f, GFX_TOK_RGB(NV_C_BG_NEUTRAL), alfa);
  ESCALA_REAL_FIM();
}

// O FUNDO PARADO. Com o painel inteiro na tela (a entrada terminou), o que
// esta atras dele — a home escurecida pelo veu — nao muda de um quadro para o
// outro: nao ha foco la, o trailer do destaque fecha com o painel aberto e a
// troca de arte do destaque so acontece no desenho da home. Entao ele e pintado
// UMA vez no FBO do snapshot (gfx_snap), e dali em diante o quadro e a copia
// (uma textura de tela cheia, sem SDF), o veu na mesma passada e o painel.
//
// O PORQUE, MEDIDO na C9 do dono (24/09/2026): home sozinha a 60 fps; com o
// painel aberto 52-54 fps, `clr` de 21-30 ms nos piores quadros (o glClear
// esperando a GPU terminar o anterior) e fill=4,80x. A home inteira, mais um
// veu de tela cheia, mais o painel, eram redesenhados a cada quadro para
// mostrar uma imagem parada a 42 % de brilho — e gfx.c ja registrava que duas
// camadas de tela cheia derrubam a Mali-G71 para ~40 fps.
//
// `podeParar` e de quem chama (app.c: so na home, sem menu, detalhe ou outra
// camada no meio). `rev` e o que invalida a copia — app.c passa cat_revisao,
// que sobe quando as fileiras de baixo mudam. Sem FBO, ou com o painel
// entrando ou saindo, `fundo` e desenhado direto, como sempre foi.
// A COPIA E REFEITA TRES VEZES NOS PRIMEIROS SEGUNDOS (0,4 s, 1,5 s e 4 s
// depois da primeira) e depois fica. Arte da home que ainda estava subindo
// quando o painel abriu — um cartaz, o fundo do destaque logo depois do
// arranque — ficaria congelada como esqueleto; tres pinturas a mais custam
// tres quadros no ritmo de antes, e so na abertura.
//
// A COPIA TAMBEM E REFEITA ENQUANTO SAIU FALTANDO ARTE (relato do dono, 03/10:
// "quando a sidebar social ta aberta, depois de um tempo a home some e so
// volta quando eu fecho"). Parada, a home nao e desenhada, entao a arte dela
// esfria no cache e e a primeira a ser despejada quando as capas e os rostos
// do painel entram. Ate ai a copia segura a imagem. Mas a primeira
// republicacao do catalogo (Continuar assistindo refeito, sync) sobe
// cat_revisao, a copia e repintada com o cache sem a arte da home — e ficava
// assim: os pedidos daquele unico quadro caducavam (pedido velho, tex_cache.c)
// e nada mais repintava. REPRODUZIDO em tests/spainel_fundo_tempo.sh: arte
// nova no cache + republicar = 60 % -> 3 % de conteudo na faixa da home.
// Agora, se a pintura teve pedido sem textura (tex_n_falta), ela e refeita a
// cada SP_FUNDO_FALTA_MS — abaixo dos 200 ms que fazem um pedido caducar — ate
// sair inteira, com um teto para arte que nunca chega.
// O PISO DO PAINEL. Medido na TCL (24/12/2026): Sense 37 fps e Atividade 40,
// com a CPU em 3 ms e a troca em 19 — GPU presa em preenchimento. A copia da
// Home, o veu, a sombra, o vidro, a tinta e o fio somavam ~4 telas por quadro
// para mostrar a mesma imagem. Com o painel assentado (dois quadros iguais em
// tudo o que entra na chave) a tela e copiada e o quadro passa a ser a copia
// mais o que se mexe: a seda do Sense, o cabecalho e o corpo.
typedef struct {
  float caixa[4], raio, veu, entrada, real[2], escala;
  float opacidade, amb, luz[3];
  unsigned geracao, contexto;
  int vidro, amigos, leves, minimos, fosco, contorno;
} SpPiso;
static SpPiso pisoChave, pisoAnterior;
// SO EM VOLTA DO PAINEL. Com o painel opaco e parado no lugar, o fundo, o veu e a sombra
// embaixo dele nunca se veem, e na Mali eram eles que perdiam quadro enquanto a altura
// mudava (sem copia do piso, tudo e repintado). Sao pintados em quatro faixas ao redor do
// miolo; os cantos arredondados ficam fora dele. Os mesmos pixels (tests/spainel_piso.c).
static int fundoVazado;        // o fundo deste quadro saiu com o miolo vazio
static GfxRect fundoMiolo;
static unsigned blurGeracao;   // a copia do fundo de que saiu o desfoque do Vidro
static int painelMiolo(GfxRect *m, int vid, int temBlur);
static int foraN(const GfxRect *m) { return m->w > 0.0f ? 4 : 1; }
static void foraRecorte(const GfxRect *m, int k) {
  if (m->w <= 0.0f) return;
  if (k == 0)      gfx_recorte(0.0f, 0.0f, NV_TELA_W, m->y);
  else if (k == 1) gfx_recorte(0.0f, m->y + m->h, NV_TELA_W, NV_TELA_H - m->y - m->h);
  else if (k == 2) gfx_recorte(0.0f, m->y, m->x, m->h);
  else             gfx_recorte(m->x + m->w, m->y, NV_TELA_W - m->x - m->w, m->h);
}
static void foraFim(const GfxRect *m) { if (m->w > 0.0f) gfx_sem_recorte(); }
static unsigned pisoGerMeu;
static int pisoPronto, pisoNaTela, pisoUsado, fundoParado, pisosCopiados, pisoDesligado;
int  spainel_n_pisos(void) { return pisosCopiados; }
int  spainel_no_piso(void) { return pisoUsado; }
static int pisoSemCopia;
void spainel_piso_teste(int ligado) { pisoDesligado = !ligado; pisoSemCopia = ligado == 2; pisoPronto = 0; }
// A ABERTURA. Enquanto o painel entra, a Home era redesenhada inteira sob um
// veu de tela cheia a cada quadro, e no fim dela era pintada mais uma vez na
// copia. Agora a copia limpa sai no primeiro quadro e o veu cresce na mesma
// passada que a desenha; quando o painel para, ela ja esta pronta. Com a
// pagina deslizando ou o trailer na tela vale o caminho antigo.
// No Vidro com desfoque o primeiro quadro sai sem veu, para o desfoque do
// painel ser tirado dele uma vez so.
static int copiaLimpa;   // 1 = o veu do Solido entra na passada que desenha a copia
static int viagemVidro;  // copia da abertura no Vidro: 1 = limpa na tela, 2 = ja com o veu
// O FECHAMENTO sobre a mesma copia: a Home fica na pose dela enquanto o painel
// esta aberto (home_painel_aberto), entao a viva so precisa voltar quando ele
// some ou quando alguem mexe nela.
static int fechaOk;
void spainel_entrada_fora(void) { fechaOk = 0; }
// A FOLHA PRONTA. Durante a abertura nada dentro do painel se mexe, mas sombra, vidro e
// conteudo eram pintados de novo a cada quadro: 23 ms por quadro na C9 e 27 na TCL, um
// quadro sim outro nao perdido (25/12). O painel e pintado uma vez no lugar final, direto
// na textura, e a abertura leva so essa imagem: o deslize a carrega, e o crescer a partir da ilha
// abre uma janela sobre ela (o conteudo aparece no lugar, como antes). Tecla, troca de aba ou outra altura no meio
// voltam ao desenho vivo, que esta na mesma pose.
static GfxMini folha;
static int folhaOk, folhaUso, folhaPintando, folhaDesligada, folhaAba, folhaVid, folhasUsadas;
static Uint32 folhaTentouEm;
static float folhaH;
static int folhaTelaW, folhaTelaH;
static unsigned folhaCtx;
static unsigned folhaRev, folhaTecla;
static unsigned folhaRevSalvos, folhaRevCatItens, folhaRevOrg, folhaRevRet, folhaRevAdi, folhaAgendaVer;
static int folhaCatN, folhaFonte;
// A parte central da chave: a ASSINATURA do conteudo montado (spAssinatura,
// mais abaixo). Idioma, tema/destaque e aparencia do vidro entram separados
// porque mudam o que se ve sem mudar o conteudo. Tempos relativos ("ha 5 min")
// envelhecem parados: nas abas que os mostram a chave carrega o minuto —
// Avisos nao tem horario nenhum e fica fora.
static unsigned long long folhaAss;
static int folhaIdioma, folhaFosco, folhaContorno, folhaTempoBalde, folhaCorViva, folhaFundoAcento;
static int folhaFocoEstilo, folhaFocoBranco, folhaSemRede;
static float folhaOpacidade, folhaAcentoR, folhaAcentoG, folhaAcentoB;
static int folhaTempoBaldeAgora(void) {
  return (aba == SP_ABA_ATIVIDADE || aba == SP_ABA_SOCIAL) ? (int)(time(NULL) / 60) : 0;
}
static int folhaFoco;
static float folhaScroll;
static Uint32 folhaQuando;
static int fundoViajando;      // a tela tem so a copia da Home: da para pinta-la de novo
static unsigned spFundoRev;
void spainel_folha_teste(int ligada) { folhaDesligada = !ligada; }
int  spainel_na_folha(void) { return folhaUso; }
int  spainel_n_folhas(void) { return folhasUsadas; }
static float copiaVeu(void) {
  if (copiaLimpa) return SP_VEU_SOLIDO * spVeuFator();
  return viagemVidro == 2 ? SP_VEU_VIDRO * spVeuFator() : 0.0f;
}
static void fundoCopia(void) { gfx_snap_desenhar_veu(GFX_TOK_RGB(NV_C_BG_NEUTRAL), copiaVeu()); }
// O painel esta parado para quem olha: nenhuma tecla ha pouco e nenhuma aba
// deslizando. Repintar o fundo no meio de um movimento e um tranco.
#define SP_QUIETO_MS 350
static int spQuieto(void) {
  return trocaT >= 1.0f && trocaX == 0.0f && SDL_GetTicks() - spTeclaEm >= SP_QUIETO_MS;
}
static const Uint32 SP_FUNDO_REFAZ_MS[] = { 400, 1500, 4000 };
#define SP_FUNDO_FALTA_MS   150
#define SP_FUNDO_FALTA_MAX  80     /* ~12 s de tentativas por invalidacao */
void spainel_fundo(int podeParar, unsigned rev, void (*fundo)(void *), void *ctx) {
  spFundoRev = rev;
  static int pronto, refeitas, faltou, tentativas, copiaPreta, prontoVidro = -1;
  static unsigned fundoGeracao;
#ifdef NV_TOUCH_UI
  static float fundoW, fundoH;
  if (fundoW != NV_LAYOUT_REAL_W || fundoH != NV_LAYOUT_REAL_H) {
    if (pronto) gfx_modal_blur_invalidar();
    pronto = refeitas = faltou = tentativas = copiaPreta = 0;
    fundoW = NV_LAYOUT_REAL_W; fundoH = NV_LAYOUT_REAL_H;
  }
#endif
  if (pronto && fundoGeracao != gfx_snap_geracao()) {
    pronto = refeitas = faltou = tentativas = copiaPreta = 0;
    gfx_modal_blur_invalidar();
  }
  static unsigned revPronto;
  static Uint32 desde, pintadoEm;
  static unsigned viagemGer, viagemRev;
  static int viagemOk, viagemFaltou, fechaMat;
  static unsigned fechaGer, fechaRev;
  // S-30/31 compõem o véu em degradê sobre o fundo limpo nos dois materiais.
  int vid = ajustes_vidro() != 0 || painelAmigos();
  // Vidro sem desfoque (aparelho que nao aguenta): nada precisa do fundo limpo, e o veu
  // vai assado como no Solido. Era uma camada de tela inteira a mais por quadro.
  int assado = !vid || (!painelAmigos() && !gfx_modal_blur_possivel());
  // A mola cruza o 1 ainda andando: a copia espera a caixa parar.
  int parado = podeParar && aberto && entrada >= 0.999f && fabsf(entradaV) < 0.08f && spVeuFator() >= 0.999f &&
               gfx_snap_ok() && !gfx_snap_ativo();
  const char *motivo = "";
  if (aberto) fechaOk = 0;
  else if ((pronto || viagemOk) && !painelAmigos() && !copiaPreta) {
    fechaOk = 1;
    fechaGer = pronto ? fundoGeracao : viagemGer;
    fechaRev = pronto ? revPronto : viagemRev;
    fechaMat = pronto ? prontoVidro : vid * 2 + assado;
  }
  if (fechaOk && (!podeParar || entrada < 0.002f || rev != fechaRev || fechaGer != gfx_snap_geracao() ||
                  fechaMat != vid * 2 + assado || home_rolando() || trailer_aberto() || !gfx_snap_ok() || gfx_snap_ativo()))
    fechaOk = 0;
  if (!parado) {
    if (pronto && vid && aberto) gfx_modal_blur_invalidar();   // fechando, o painel segue no mesmo desfoque
    pronto = 0; refeitas = 0; faltou = 0; tentativas = 0;
  }
  if (pronto && prontoVidro != vid * 2 + assado) {
    pronto = 0; tentativas = 0; refeitas = 0;
    gfx_modal_blur_invalidar();
    motivo = "material";
  }
  // A copia saiu preta (ver gfx_snap_vazio): enquanto o painel estiver aberto
  // a home e desenhada direto, como antes do fundo parado.
  if (!aberto) copiaPreta = 0;
  if (copiaPreta) parado = 0;
  else if (rev != revPronto && pronto) {
    pronto = 0; tentativas = 0; refeitas = 0; motivo = "revisao";
  }
  else if (rev != revPronto) { pronto = 0; tentativas = 0; }
  else if (pronto && faltou && tentativas < SP_FUNDO_FALTA_MAX && spQuieto() &&
           SDL_GetTicks() - pintadoEm >= SP_FUNDO_FALTA_MS) {
    pronto = 0;
    tentativas++;
    motivo = "arte faltando";
  }
  else if (pronto && refeitas < (int)(sizeof SP_FUNDO_REFAZ_MS / sizeof *SP_FUNDO_REFAZ_MS) && spQuieto() &&
           SDL_GetTicks() - desde >= SP_FUNDO_REFAZ_MS[refeitas]) {
    pronto = 0;
    refeitas++;
    motivo = "tempo";
  }
  if (parado && !pronto && !motivo[0]) motivo = "abertura";
  viagemVidro = fundoViajando = 0;
  if (!aberto || !podeParar || copiaPreta || painelAmigos()) viagemOk = 0;
  // Chegou: a copia da viagem serve como esta.
  if (parado && !pronto && viagemOk && viagemGer == gfx_snap_geracao() && viagemRev == rev && motivo[0] == 'a') {
    pronto = 1; copiaLimpa = assado; motivo = "";
    prontoVidro = vid * 2 + assado; revPronto = rev; fundoGeracao = viagemGer;
    faltou = viagemFaltou;
    desde = pintadoEm = SDL_GetTicks();
  }
  if (parado) viagemOk = 0;
  pisoNaTela = 0; fundoVazado = 0;
  fundoParado = parado;
  if (!parado) pisoPronto = 0;
  // So a propria copia: a folha dos Ajustes usa a mesma textura (ajustes_folha.inc).
  if (!aberto && entrada < 0.002f && pisoGerMeu) { if (gfx_piso_geracao() == pisoGerMeu) gfx_piso_liberar(); pisoGerMeu = 0; }
  // No modo Vidro com desfoque o snap guarda o fundo limpo (sem veu assado): o blur do miolo
  // sai dele e o veu entra em desenharPainel, igual com podeParar=0/1.
  veuNoFundo = parado && assado;
  if (parado && pronto) {
    home_fileiras_vistas(SDL_GetTicks());
    // Com outra altura a copia nao serve: nem chega a ser pintada.
    if (pisoPronto && gfx_piso_ok() && gfx_piso_geracao() == pisoGerMeu && fabsf(pisoChave.caixa[3] - spAltura()) < 0.01f &&
        pisoChave.geracao == gfx_snap_geracao() &&
        pisoChave.contexto == gfx_ctx_geracao()) {
      gfx_piso_desenhar();
      pisoNaTela = 1;
    } else {
      fundoVazado = painelMiolo(&fundoMiolo, ajustes_vidro() != 0,
                                blurGeracao == gfx_snap_geracao() && gfx_modal_blur_manter() != 0);
      for (int k = 0; k < foraN(&fundoMiolo); k++) { foraRecorte(&fundoMiolo, k); fundoCopia(); }
      foraFim(&fundoMiolo);
    }
    return;
  }
  if (fechaOk) {
    copiaLimpa = assado;
    if (!assado) viagemVidro = blurGeracao == fechaGer && gfx_modal_blur_manter() ? 2 : 1;
    veuNoFundo = assado || viagemVidro == 2;
    fundoCopia();
    return;
  }
  if (!parado && aberto && podeParar && !copiaPreta && !painelAmigos() &&
      gfx_snap_ok() && !gfx_snap_ativo()) {
    int vale = viagemOk && viagemGer == gfx_snap_geracao() && viagemRev == rev;
    if (!vale && !home_rolando() && !trailer_aberto()) {
      unsigned faltas0 = tex_n_falta;
      gfx_snap_comecar();
      gfx_sem_recorte();
      glClearColor(NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B, 1.0f);
      glClear(GL_COLOR_BUFFER_BIT);
      if (fundo) fundo(ctx);
      gfx_sem_recorte();
      // A leitura espera a GPU: uma vez por contexto aqui; as repinturas leem sempre.
      { static unsigned conferido; int mx = 0;
        if (conferido != gfx_ctx_geracao()) { copiaPreta = gfx_snap_vazio(&mx); if (!copiaPreta) conferido = gfx_ctx_geracao(); } }
      gfx_snap_terminar();
      viagemFaltou = tex_n_falta != faltas0;
      viagemGer = gfx_snap_geracao(); viagemRev = rev;
      vale = viagemOk = !copiaPreta;
      spPreparou = 1;
    }
    if (vale) {
      copiaLimpa = assado;
      // Sem o desfoque desta copia na mao, ela sai limpa e desenharPainel o tira da tela.
      if (!assado) viagemVidro = blurGeracao == viagemGer && gfx_modal_blur_manter() ? 2 : 1;
      veuNoFundo = assado || viagemVidro == 2;
      fundoVazado = veuNoFundo && painelMiolo(&fundoMiolo, vid, 1);
      for (int k = 0; fundoVazado && k < foraN(&fundoMiolo); k++) { foraRecorte(&fundoMiolo, k); fundoCopia(); }
      if (fundoVazado) foraFim(&fundoMiolo); else fundoCopia();
      fundoViajando = 1;
      return;
    }
  }
  if (parado) {
    copiaLimpa = assado;
    gfx_snap_comecar();
    gfx_sem_recorte();
    glClearColor(NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
  }
  { unsigned faltas0 = tex_n_falta;
    if (fundo) fundo(ctx);
    faltou = tex_n_falta != faltas0; }
  if (parado && motivo[0] && (motivo[0] != 'a' || motivo[1] != 'r' || tentativas == 1 ||
                              tentativas == SP_FUNDO_FALTA_MAX)) {
    printf("[spainel] fundo repintado: motivo=%s rev=%u faltou=%d por-tempo=%d tentativas=%d%s\n",
           motivo, rev, faltou, refeitas, tentativas,
           tentativas == SP_FUNDO_FALTA_MAX && faltou ? " (DESISTIU: arte ainda faltando)" : "");
    fflush(stdout);
  }
  if (parado) {
    int mx = 0;
    gfx_sem_recorte();
    if (gfx_snap_vazio(&mx)) {
      copiaPreta = 1;
      printf("[spainel] copia parada saiu PRETA (max=%d): desenhando a home direto\n", mx);
      fflush(stdout);
    }
    gfx_snap_terminar();
    fundoGeracao = gfx_snap_geracao();
    if (copiaPreta) {
      veuNoFundo = 0; pronto = 0; fundoParado = 0;
      if (vid) gfx_modal_blur_invalidar();
      if (fundo) fundo(ctx);
      return;
    }
    if (vid) gfx_modal_blur_invalidar();
    fundoCopia();
    if (!refeitas) desde = SDL_GetTicks();
    pintadoEm = SDL_GetTicks();
    pronto = 1;
    prontoVidro = vid * 2 + assado;
    revPronto = rev;
    fundosPintados++;
  }
}

// O RECORTE DO MORPH. Nascendo da ilha, o painel e um retangulo que cresce da
// pilula ate SP_X/SP_W; o conteudo fica no lugar FINAL e aparece por dentro do
// retangulo, sem ser escalado (nenhuma textura nova, nenhum FBO: o mesmo
// desenho de sempre com um recorte). Todo recorte de dentro do painel passa
// por aqui para nao vazar do retangulo enquanto ele cresce.
static int morfOn;
static GfxRect morfR;
static void spRecorte(float x, float y, float w, float h) {
  if (morfOn) {
    float x1 = x + w, y1 = y + h, mx1 = morfR.x + morfR.w, my1 = morfR.y + morfR.h;
    if (x < morfR.x) x = morfR.x;
    if (y < morfR.y) y = morfR.y;
    if (x1 > mx1) x1 = mx1;
    if (y1 > my1) y1 = my1;
    w = x1 - x; h = y1 - y;
  }
  gfx_recorte(x, y, w, h);
}
#define gfx_recorte spRecorte

static void desenharPainel(Uint32 agora);
static void spainel_desenharCorpo_(Uint32 agora);
// Camada ampliada (escala.h): o corpo desenha na tela virtual.
void spainel_desenhar(Uint32 agora) {
  { ESCALA_INI();
    spainel_desenharCorpo_(agora);
    ESCALA_FIM(); }
  reacao_painel_desenhar(agora);   // "Ja assisti" -> "O que achou?" (reacao.h)
}
static void spainel_desenharCorpo_(Uint32 agora) {
  desenharPainel(agora);
  /* Visto de verdade: o alfa do CONTEUDO, nao da entrada — na abertura pela
     ilha (deIlha) a lista fica totalmente transparente ate entrada 0,45, e um
     quadro nada visivel nao pode contar como lido. */
  { float aCont = entrada;
    if (deIlha) {
      aCont = morfSense ? (entrada - .14f) / .83f : pilNasce ? (entrada - 0.15f) / 0.60f : (entrada - 0.45f) / 0.55f;
      aCont = aCont < 0.0f ? 0.0f : aCont > 1.0f ? 1.0f : aCont;
    }
    if (aberto && aba == SP_ABA_AVISOS && aCont >= 0.5f) avisosVisto = 1; }
  if (entrada < 0.002f) return;
  // POR CIMA DE TUDO DO PAINEL: menu Mais interno, escolha aberta e teclado.
  desenhaPop(entrada);
  if (tecladoPara) teclado_desenhar(agora);
}

// PONTEIRO (#99) NA LISTA DE TITULOS. O titulo sob o cursor ganha o foco
// pela mesma variavel das setas; o OK do clique segue o caminho de sempre
// (abrir; segurado, o menu do cartaz).
static void ponteiroTitulo(int i, int b) {
  (void)b;
  if (!spPontVale() || aba == SP_ABA_SOCIAL || i < 0 || i >= nLinhas) return;
  foco = i;
  faixaExpandida = 0;
}

static void ponteiroSenseFoco(int linha, int col) {
  if (!spPontVale() || aba != SP_ABA_SENSE) return;
  foco = linha;
  editLapis = 0;
  if (pcModo() && linha > 0) { foco = 1; pcPonteiro(linha, col); return; }
  if (linha == 0) { senseCampoCol = col && senseTemRecentes(); return; }
  if (linha == senseRowChips()) senseChipCol = col;
  else if (sensePrecisaCalibrar() && linha == senseRowCal()) senseCalCol = col > 1 ? 1 : col;
  else if (senseChip == SPSENSE_CH_SAUDE && linha == senseSaudeAcoesRow) senseSaudeCol = col > 1 ? 1 : col;
  else if (respEst && linha == senseRowCont()) respCol = col;
  else if (senseChip != SPSENSE_CH_SAUDE && linha == senseRowCont()) senseContCol = col;
  else if (senseChip != SPSENSE_CH_SAUDE && linha == senseRowAcoes()) senseFootCol = col;
  else if (senseChip != SPSENSE_CH_SAUDE && linha == senseRowPe()) senseSofaCol = col;
}

// ALTURA PELO CONTEUDO (D1/D8-11: "altura = conteudo + 24; piso 360"). O
// fim do conteudo e medido no quadro anterior, sem a rolagem.
static float spAlturaAlvo(void) {
  if (painelAmigos()) {
    float limite = SP_AM_VISIVEIS * SP_AM_PASSO + SP_AM_SECAO - NV_SP_ICON_LABEL;
    return listaTopo() - SP_Y + fminf(conteudoAltura(), limite) + SP_AM_PAD;
  }
  float fim = (aba == SP_ABA_SENSE && !editando) ? senseFim : spFim;
  float piso = (spPisoLista && !editando) ? 624.0f : aba == SP_ABA_SENSE && pcModo() ? SP_H_MIN : 360.0f, h;
  if (fim <= SP_Y) return painelAltura();
  h = fim - SP_Y + 24.0f;
  // A escolha aberta cabe inteira no painel mesmo com a lista curta.
  if (pop && popFimY > 0.0f && !perguntaCategoriaTV() && popFimY + 24.0f - SP_Y > h) h = popFimY + 24.0f - SP_Y;
  return h < piso ? piso : (h > SP_H ? SP_H : h);
}
static float spAltura(void) { return spAltAtual; }
// --- O PALCO DO SENSE (D1-02/07, D8-01..08 e D8-11..16) ----------------------
// Neutro como o resto da Dock: o azul e o roxo ficam no campo fluido, no veu de
// seda, na saudacao e na luz do cartao em foco, que e onde a prancha os desenha.
// Degrade com o alfa do painel por cima do alfa de cada parada.
static void dkDegrade(GfxRect r, float raioPx, int horiz, int n, const float *pos, const unsigned *cor, float a) {
  unsigned c[4];
  int i;
  if (a <= 0.002f) return;
  for (i = 0; i < n && i < 4; i++)
    c[i] = (cor[i] & ~255u) | (unsigned)((float)(cor[i] & 255u) * anim_clamp(a, 0.0f, 1.0f) + 0.5f);
  gfx_degrade(r, raioPx, horiz, n, pos, c);
}
static void senseFocoLinha(GfxRect r, float raioPx, float f, float a) {
  float m = r.w < r.h ? r.w : r.h;
  superficieItem(r, (raioPx < m * 0.5f ? raioPx : m * 0.5f) / m, f, a);
}
// O relogio do fluxo: seed da composicao + segundos*(1-still)*0.58.
static float senseFaseAgora(void) {
  static const float SEEDS[4] = { 0.0f, 1.65f, 3.3f, 4.95f };
  float seed = senseFmt >= 0 && senseFmt < 4 ? SEEDS[senseFmt] : 0.0f;
  float still = ajustes_animacoes_reduzidas() ? 1.0f : 0.0f;
  return seed + (float)SDL_GetTicks() / 1000.0f * (1.0f - still) * 0.58f;
}
#define senseClipTopo (SP_Y + 86.0f + fminf(scrollY, 8.0f))   /* logo abaixo das abas; rolando, no topo do campo */

// Pilula de acao dentro de um cartao do Sense: em foco, a pilula clara com a
// tinta escura. A largura sai em r->w.
static void sensePilula(GfxRect *r, const char *ic, const char *rot, int peso, float pad, float f, float a) {
  float v = focoVisual(f), tx = r->x + pad + (ic ? 30.0f : 0.0f), tw = dkLargura(21, peso, rot);
  r->w = tx - r->x + tw + pad;
  botaoSup(*r, 0.5f, f, a);
  if (ic && v < 0.999f) dkIcone(ic, r->x + pad, r->y + (r->h - 20.0f) * 0.5f, 20.0f, NV_C_GLASS_FG_88, a * (1.0f - v));
  if (ic && v > 0.001f) gfx_icone((GfxRect){ r->x + pad, r->y + (r->h - 20.0f) * 0.5f, 20.0f, 20.0f }, ic, DK_BTN_TINTA_F, a * v);
  if (v < 0.999f) dkTextoEm(21, peso, rot, NV_C_GLASS_FG, tx, r->y, r->h, 0.0f, a * (1.0f - v));
  if (v > 0.001f) dkTextoEm(21, peso, rot, DK_COR(0x10, 0x18, 0x29, 0xFF), tx, r->y, r->h, 0.0f, a * v);
}

// O CAMPO DO SENSE. Repouso: #0B1120 com um fio. Em foco ele NUNCA fica branco: acende por
// dentro, do microfone para a direita, com a letra branca e o microfone num disco branco.
static void senseCampo(GfxRect r, float f, float a) {
  float p = focoVisual(f);
  const float pos[4] = { 0.0f, 0.36f, 0.75f, 1.0f }, p2[2] = { 0.0f, 0.5f };
  const unsigned cor[4] = { NV_C_SENSE_CAMPO_1, NV_C_SENSE_CAMPO_2, NV_C_SENSE_CAMPO_3, NV_C_SENSE_CAMPO_4 };
  const unsigned c2[2] = { NV_C_SENSE_CAMPO_LUZ, DP_ALFA(NV_C_SENSE_CAMPO_LUZ, 0) };
  dkFundo(r, 32.0f, NV_C_SENSE_CAMPO_FUNDO, a * (1.0f - p));
  dkAroBranco(r, 32.0f, 0x1F, a * (1.0f - p));
  if (p < .001f) return;
  gfx_sombra_caixa(r, 32.0f, 0.0f, 8.0f, 22.0f, (unsigned)(90.0f * a * p + 0.5f));
  dkDegrade(r, 32.0f, 1, 4, pos, cor, a * p);
  dkDegrade(r, 32.0f, 0, 2, p2, c2, a * p);
}
// O microfone: solto em repouso, no disco branco de 48 em foco.
static void senseMicro(GfxRect r, float f, float a) {
  float p = focoVisual(f), d = 48.0f * (0.72f + 0.28f * anim_clamp(f, 0, 1.2f));
  GfxRect q = { r.x + 32.0f - d * 0.5f, r.y + 32.0f - d * 0.5f, d, d };
  if (p > .001f) dkFolha(q, d * 0.5f, a * p);
  dkIconeFoco("aj_mic", r.x + 21.0f, r.y + 21.0f, 22.0f, NV_C_GLASS_FG, p, a);
}
// D8-07: a frase digitada em 21/500, com o cursor quando o campo tem foco; vazio
// mostra o convite em 26/600. O Enviar acende so com frase.
static void senseDesenharFrase(GfxRect r, float tx, float maxW, float f, float a) {
  if (senseFrase[0]) {
    float w = dkTextoEm(21, 500, senseFrase, NV_C_GLASS_FG, tx, r.y, r.h, maxW, a);
    if (f > 0.5f && (ajustes_animacoes_reduzidas() || (SDL_GetTicks() / 530u) % 2u == 0u))
      dkFundo((GfxRect){ tx + w + 2.0f, r.y + r.h * 0.5f - 12.0f, 2.0f, 24.0f }, 0.0f, NV_C_GLASS_FG, a);
  } else dkTexto(26, 600, i18n("Pergunte ao Sense"), NV_C_GLASS_FG, tx, r.y + 17.0f, maxW, a);
}
static void senseDesenharEnviar(GfxRect b, float f, float a) {
  (void)f;
  if (senseFrase[0]) {
    dkFolha(b, 20.0f, a);
    dkIcone("aj_arrow-up", b.x + 10.0f, b.y + 10.0f, 20.0f, RESP_TINTA, a);
    return;
  }
  dkFundo(b, 20.0f, NV_C_SENSE_BOTAO, a);
  dkIcone("aj_arrow-up", b.x + 10.0f, b.y + 10.0f, 20.0f, NV_C_SENSE_BOTAO_SETA, a);
}
// Saudacao de 28 e o apoio de 20, nos mesmos lugares em toda a aba.
static void senseCabecalho(float lx, float y0, float w, const char *h, const char *p, float a) {
  dkTitulo(28, 600, h, NV_C_GLASS_FG, lx, y0 + 98.0f, w, -0.7f, a);
  dkTexto(20, 400, p, NV_C_GLASS_FG_88, lx, y0 + 136.0f, w, a);
}
static void senseLinhaCampo(GfxRect r, float a) {
  static float cT, cV;
  int red = ajustes_animacoes_reduzidas(), rec = !respEst && senseTemRecentes();
  float f = senseFocoCol(0, 0, 0), col = senseCampoCol ? 1.0f : 0.0f;
  cT = red || anim_dt_quadro <= 0.0f ? col : mov_mola_assenta(&cV, cT, col, anim_dt_quadro, 18.0f, 0.90f);
  if (respFrase[0] && !senseFrase[0] && pcModo()) {
    // A pergunta fica no campo com a marca do Sense; a direita, o microfone para a proxima.
    GfxRect m = { r.x + 20.0f, r.y + 18.0f, 28.0f, 28.0f }, b = { r.x + r.w - 52.0f, r.y + 12.0f, 40.0f, 40.0f };
    char fr[sizeof respFrase];
    float v = focoVisual(f);
    if (spPont) ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, senseClipTopo, SP_LISTA_BASE, ponteiroSenseFoco, NULL, 0, 0);
    senseCampo(r, f, a);
    sense_luz_desenhar(&campoLuz, r, 32.0f, red, a);
    if (!sense_marca_desenhar(&campoLuz, m, red, a)) senseMarca(m, a);
    snprintf(fr, sizeof fr, "%s", respFrase); sensepeca_maiuscula(fr, 0);
    dkTextoEm(25, 600, fr, NV_C_GLASS_FG, r.x + 62.0f, r.y, r.h, r.w - 62.0f - 68.0f, a);
    dkFundo(b, 20.0f, NV_C_SENSE_BOTAO, a * (1.0f - v));
    dkFocoSeg(b, 20.0f, v, a);
    dkIconeFoco("aj_mic", b.x + 10.0f, b.y + 10.0f, 20.0f, NV_C_SENSE_BOTAO_ICONE, v, a);
    return;
  }
  if (respFrase[0] && !senseFrase[0] && (respEst == RESP_PENSANDO || (respEst == RESP_ERRO && respSalvosN))) {
    // O pedido fica no campo, sobre o fio de luz do Sense, com o simbolo girando.
    dkFundo(r, 32.0f, NV_C_SENSE_CAMPO_FUNDO, a);
    dkAroBranco(r, 32.0f, 0x1F, a);
    sense_luz_desenhar(&campoLuz, r, 32.0f, red, a);
    if (!sense_marca_desenhar(&campoLuz, (GfxRect){ r.x + 20.0f, r.y + 18.0f, 28.0f, 28.0f }, red, a)) senseMarca((GfxRect){ r.x + 20.0f, r.y + 18.0f, 28.0f, 28.0f }, a);
    { char fr[sizeof respFrase]; snprintf(fr, sizeof fr, "%s", respFrase); if (pcPens) sensepeca_maiuscula(fr, 0);
      dkTextoEm(25, 600, fr, NV_C_GLASS_FG, r.x + 62.0f, r.y, r.h, r.w - 90.0f, a); }
    if (spPont) ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, senseClipTopo, SP_LISTA_BASE, ponteiroSenseFoco, NULL, 0, 0);
    return;
  }
  f *= 1.0f - anim_clamp(cT, 0, 1);
  if (spPont) ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, senseClipTopo, SP_LISTA_BASE, ponteiroSenseFoco, NULL, 0, 0);
  senseCampo(r, f, a);
  if (senseFrase[0]) senseDesenharFrase(r, r.x + 20.0f, r.w - 84.0f, f, a);   /* D8-07: digitando, sem microfone */
  else {
    senseMicro(r, f, a);
    senseDesenharFrase(r, r.x + 54.0f + 16.0f * focoVisual(f), r.w - 146.0f, f, a);
  }
  if (rec) {   /* sem frase para enviar, o botao mostra os pedidos recentes */
    float v = focoVisual(cT * focoVisual(senseFocoCol(0, 0, 0)));
    GfxRect b = dkPerto((GfxRect){ r.x + r.w - 48.0f, r.y + 12.0f, 40.0f, 40.0f }, v, 1.10f);
    if (spPont) ponteiro_alvo_faixa(b.x, b.y, b.w, b.h, senseClipTopo, SP_LISTA_BASE, ponteiroSenseFoco, NULL, 0, 1);
    dkFundo(b, 20.0f, NV_C_SENSE_BOTAO, a * (1.0f - v));
    dkFocoSeg(b, 20.0f, v, a);
    dkIconeFoco("aj_history", b.x + (b.w - 20.0f) * 0.5f, b.y + (b.h - 20.0f) * 0.5f, 20.0f, NV_C_SENSE_BOTAO_ICONE, v, a);
  } else senseDesenharEnviar((GfxRect){ r.x + r.w - 48.0f, r.y + 12.0f, 40.0f, 40.0f }, f, a);
}
// FILTROS de ponta a ponta, com "3 perguntas" na frente. O aplicado tem a linha
// de 2; o que tem o foco vira pilula clara e abre lugar para si (ejLNw).
// A coluna do foco (senseChipCol) guarda o numero de sempre: 0 = 3 perguntas, 1..3 = filtros,
// 4 = Saude. Na tela os filtros vem primeiro e as duas portas ficam na ponta direita.
static int senseChipPos(int c) { return c == 0 ? SPSENSE_CH_N - 1 : c == SPSENSE_CH_N ? SPSENSE_CH_N : c - 1; }
static int senseChipEm(int p) { return p == SPSENSE_CH_N - 1 ? 0 : p == SPSENSE_CH_N ? SPSENSE_CH_N : p + 1; }
static int senseChipVizinho(int c, int d) {   /* -1 = ponta da fileira */
  int p = senseChipPos(c) + d;
  return p < 0 || p > SPSENSE_CH_N ? -1 : senseChipEm(p);
}
static const char *const SENSE_CH_ROT[SPSENSE_CH_N] = { FT_SENSE_PARA_AGORA, "Curto para hoje", FT_INTENCAO_NAO_VI, FT_SENSE_SAUDE_TV };
// OS FILTROS (26/12): uma faixa com os tres, e a pilula do escolhido desliza entre eles. 3
// perguntas e Saude da TV sao PORTAS redondas de 48, porque abrem outra coisa: em foco elas
// crescem para a esquerda e dizem o nome. O ponto ambar avisa que a Saude pede atencao.
static void senseLinhaFiltros(float lx, float y, float w, int row, float a) {
  static float px, pw, pxV, pwV;      // a pilula do escolhido
  static int   nasceu;
  static const int PORTA[2] = { 0, SPSENSE_CH_N };
  static const char *const IC[2] = { "aj_compass", "aj_tv-minimal" };
  float lp[2], ab[2], x, faixa, soma = 0.0f, tx[3], tw[3], livre, alvoX = 0.0f, alvoW = 0.0f, tem = 0.0f, dt = anim_dt_quadro;
  int red = ajustes_animacoes_reduzidas(), k;
  for (k = 0; k < 2; k++) {
    static float o[2], oV[2];
    float alvo = aberto && foco == row && senseChipCol == PORTA[k] ? 1.0f : 0.0f;
    o[k] = red || dt <= 0.0f ? alvo : mov_mola_assenta(&oV[k], o[k], alvo, dt, 18.0f, 0.90f);
    ab[k] = anim_clamp(o[k], 0.0f, 1.1f);
    lp[k] = 48.0f + ab[k] * (dkLargura(20, 600, i18n(k ? FT_SENSE_SAUDE_TV : FT_SENSE_TRES_PERGUNTAS)) + 26.0f);
  }
  faixa = w - lp[0] - lp[1] - 20.0f;
  for (k = 0; k < 3; k++) { tw[k] = dkLargura(20, 600, i18n(SENSE_CH_ROT[k])); soma += tw[k]; }
  livre = fmaxf(0.0f, (faixa - 8.0f - soma) / 3.0f);
  x = lx + 4.0f;
  dkFundo((GfxRect){ lx, y, faixa, 48.0f }, 24.0f, NV_C_DOCK_TRILHO, a);
  dkFio((GfxRect){ lx, y, faixa, 48.0f }, 24.0f, 0.5f * a);
  for (k = 0; k < 3; k++) {
    tx[k] = x;
    if (senseChip == k) { alvoX = x - lx; alvoW = tw[k] + livre; tem = 1.0f; }
    x += tw[k] + livre;
  }
  if (tem > 0.0f) {
    if (!nasceu || red || dt <= 0.0f) { px = alvoX; pw = alvoW; pxV = pwV = 0.0f; nasceu = 1; }
    px = mov_mola_assenta(&pxV, px, alvoX, dt, 16.0f, 0.86f);
    pw = mov_mola_assenta(&pwV, pw, alvoW, dt, 16.0f, 0.86f);
    { GfxRect p = { lx + px, y + 4.0f, pw, 40.0f };
      float v = focoVisual(senseFocoCol(row, senseChip + 1, senseChipCol));
      dkFundo(p, 20.0f, NV_C_DOCK_ATIVO, a * (1.0f - v));
      dkFio(p, 20.0f, a * (1.0f - v)); }
  } else nasceu = 0;
  for (k = 0; k < 3; k++) {
    float f = senseFocoCol(row, k + 1, senseChipCol), v = focoVisual(f), lim = foco == row && senseChipCol == k + 1 ? limX : 0.0f;
    GfxRect p = dkPerto((GfxRect){ tx[k] + lim, y + 4.0f, tw[k] + livre, 40.0f }, f, 1.03f);
    const char *rot = i18n(SENSE_CH_ROT[k]);
    if (spPont) ponteiro_alvo_faixa(tx[k], y, tw[k] + livre, 48.0f, senseClipTopo, SP_LISTA_BASE, ponteiroSenseFoco, NULL, row, k + 1);
    if (v > 0.001f) { dkSombraFoco(p, 20.0f, v * a); dkFocoSeg(p, 20.0f, v, a); }
    dkTextoFoco(20, 600, rot, senseChip == k ? NV_C_GLASS_FG : NV_C_GLASS_FG_66, tx[k] + lim + livre * 0.5f, y, 48.0f, 0.0f, v, a);
  }
  x = lx + faixa + 12.0f;
  for (k = 0; k < 2; k++) {
    int c = PORTA[k], liga = k && senseChip == SPSENSE_CH_SAUDE;
    float f = senseFocoCol(row, c, senseChipCol), v = focoVisual(f), let = anim_clamp((ab[k] - 0.45f) / 0.55f, 0, 1);
    GfxRect p = { x + (foco == row && senseChipCol == c ? limX : 0.0f), y, lp[k], 48.0f };
    if (spPont) ponteiro_alvo_faixa(x, y, lp[k], 48.0f, senseClipTopo, SP_LISTA_BASE, ponteiroSenseFoco, NULL, row, c);
    dkFundo(p, 24.0f, liga ? DK_ESCOLHIDO : NV_C_SENSE_PORTA, a * (1.0f - v));
    dkFio(p, 24.0f, a * (1.0f - v));
    if (v > 0.001f) { dkSombraFoco(p, 24.0f, v * a); dkFocoSeg(p, 24.0f, v, a); }
    dkIconeFoco(IC[k], p.x + 13.5f, y + 13.5f, 21.0f, NV_C_GLASS_FG, v, a);
    if (let > 0.0f) dkTextoEm(20, 600, i18n(k ? FT_SENSE_SAUDE_TV : FT_SENSE_TRES_PERGUNTAS), RESP_TINTA, p.x + 44.0f, y, 48.0f, 0.0f, let * v * a);
    if (k && senseAvisoSaude()) dkFundo((GfxRect){ p.x + 29.0f, y + 9.0f, 11.0f, 11.0f }, 5.5f, NV_C_SENSE_ATENCAO, a);
    x += lp[k] + 8.0f;
  }
}
static const char *senseSaudacaoHora(void);
static void senseSaudacaoNome(char *s, size_t tam) {
  const ContaPerfil *pf = perfis_item_ativo();
  if (pf && pf->nome[0]) snprintf(s, tam, "%s, %s.", i18n(senseSaudacaoHora()), pf->nome);
  else snprintf(s, tam, "%s.", i18n(senseSaudacaoHora()));
}
// D8-08: ao voltar do painel do Sense o pedido continua no campo, e a nota diz.
static float senseDesenharNota(float x, float y, float w, float a) {
  static int vivo;
  static Uint32 t0;
  if (!senseFraseVoltou || !senseFrase[0]) { vivo = 0; return y; }
  if (!vivo) { vivo = 1; t0 = SDL_GetTicks(); }
  if (!ajustes_animacoes_reduzidas()) {   /* entra em 180 ms (atualizacao de 15/12) */
    float u = (float)(SDL_GetTicks() - t0) / 180.0f;
    if (u < 1.0f) a *= 1.0f - (1.0f - u) * (1.0f - u) * (1.0f - u);
  }
  { GfxRect n = { x, y + 24.0f, w, 45.0f };
    dkFundo(n, NV_R_CARD, NV_C_GLASS_CHIP, a);
    dkIcone("aj_corner-up-left", n.x + 16.0f, n.y + 13.0f, 20.0f, NV_C_GLASS_FG_88, a);
    dkTexto(21, 400, i18n("Seu pedido continua no campo."), NV_C_GLASS_FG_66, n.x + 48.0f, n.y + 10.0f, w - 64.0f, a); }
  return y + 69.0f;
}
// A caixa dos avisos do Sense: #FFFFFF08, fio, raio 20, icone e titulo.
static void senseCaixaAviso(GfxRect cr, const char *ic, unsigned corIc, const char *tit, int peso, float pad, int fio, float a) {
  dkBranco(cr, 20.0f, 0x08, a);
  dkAroBranco(cr, 20.0f, fio, a);
  dkIcone(ic, cr.x + pad, cr.y + pad + 2.0f, 22.0f, corIc, a);
  dkTexto(21, peso, tit, NV_C_TEXT_PRIMARY, cr.x + pad + 34.0f, cr.y + pad, cr.w - 2.0f * pad - 34.0f, a);
}
// D8-03: Escolha 5.
static void senseDesenharCalibrar(GfxRect cr, int row, float a) {
  int n = senseacao_escolha5_contagem(), falta, c;
  char tit[96];
  if (n < 0) n = 0;
  if (n > 5) n = 5;
  falta = 5 - n;
  if (falta == 1) snprintf(tit, sizeof tit, "%s", i18n("Escolha 5 · Falta 1 título"));
  else snprintf(tit, sizeof tit, i18n("Escolha 5 · Faltam %d títulos"), falta);
  senseCaixaAviso(cr, "aj_sparkles", NV_C_TEXT_PRIMARY, tit, 500, 24.0f, 0x14, a);
  dkTexto(21, 400, i18n("Escolha 5 títulos para o Sense conhecer melhor seu gosto."), NV_C_GLASS_FG_66, cr.x + 24.0f, cr.y + 61.0f, cr.w - 48.0f, a);
  { GfxRect tr = { cr.x + 24.0f, cr.y + 98.0f, cr.w - 48.0f, 6.0f };
    dkBranco(tr, 3.0f, 0x24, a);
    if (n > 0) dkFundo((GfxRect){ tr.x, tr.y, tr.w * (float)n / 5.0f, 6.0f }, 3.0f, DK_COR(0x85, 0xC8, 0xF4, 0xFF), a); }
  { float bx = cr.x + 24.0f;
    for (c = 0; c < 2; c++) {
      GfxRect b = { bx, cr.y + 116.0f, 0.0f, 56.0f };
      sensePilula(&b, c ? NULL : "aj_arrow-right", i18n(c ? "Mais tarde" : "Continuar"), c ? 500 : 600, 24.0f, senseFocoCol(row, c, senseCalCol), a);
      if (spPont) ponteiro_alvo_faixa(b.x, b.y, b.w, b.h, senseClipTopo, SP_LISTA_BASE, ponteiroSenseFoco, NULL, row, c);
      bx += b.w + 12.0f;
    } }
}
// D8-02: o Sense sem o servidor.
static void senseDesenharAvisoLocal(GfxRect cr, int row, float a) {
  GfxRect b = { cr.x + 20.0f, cr.y + 115.0f, 0.0f, 48.0f };
  senseCaixaAviso(cr, "aj_tv", NV_C_TEXT_PRIMARY, i18n("O Sense funciona só nesta TV"), 500, 20.0f, 0x14, a);
  dkBloco(21, 400, i18n("Este perfil não autorizou o servidor. As conversas e o Escolha 5 ficam só nesta TV."),
          NV_C_GLASS_FG_66, cr.x + 20.0f, cr.y + 55.0f, cr.w - 40.0f, a, 2);
  sensePilula(&b, "aj_info", i18n("Rever permissão"), 500, 24.0f, senseAnimFoco(row), a);
}
// D1-07 e D8-04: o que o Sense fez nesta TV, com o atalho para a Saude.
static void senseDesenharAviso(GfxRect cr, int row, float a) {
  char tit[160] = "", corpo[240] = "";
  int nFora = 0, nLento = 0, iF = -1, iL = -1, iQ = -1;
  if (SENSE_AVISO_TIPO() == SENSE_AV_LOCAL) { senseDesenharAvisoLocal(cr, row, a); return; }
  for (int i = 0; i < senseAvN; i++) {
    if (sensesaude_linha_fora(&senseAvLin[i])) { nFora++; if (iF < 0) iF = i; }
    else if (senseAvLin[i].estado == SENSE_SAUDE_LENTO) { nLento++; if (iL < 0) iL = i; }
    if (senseAvLin[i].quarentena && senseAvLin[i].estado != SENSE_SAUDE_OFFLINE && iQ < 0) iQ = i;
  }
  if (nFora == 1 && nLento == 1) snprintf(tit, sizeof tit, i18n("%s está lento e %s está fora do ar"), senseAvLin[iL].nome, senseAvLin[iF].nome);
  else if (nFora + nLento == 1) snprintf(tit, sizeof tit, i18n(nFora ? "%s está fora do ar" : "%s está lento"), senseAvLin[nFora ? iF : iL].nome);
  else if (nFora + nLento > 1) snprintf(tit, sizeof tit, i18n("%d serviços precisam de atenção"), nFora + nLento);
  else snprintf(tit, sizeof tit, "%s", i18n("O Sense ajustou esta TV"));
  if (iQ >= 0) {
    // A HORA sai do prazo: toda quarentena dura FAAD_ISOLA_S. A do HDR nao fica
    // gravada, entao a frase so data o isolamento.
    time_t ini = time(NULL) + (time_t)senseAvLin[iQ].restamS - (time_t)FAAD_ISOLA_S; struct tm tmI; char hi[16] = "";
    if (localtime_r(&ini, &tmI)) strftime(hi, sizeof hi, "%H:%M", &tmI);
    snprintf(corpo, sizeof corpo, i18n(farolacao_rede_hdr_desligado_ativo()
      ? "O Sense desativou o HDR e, às %s, isolou o %s. Você pode desfazer isso em Saúde da TV."
      : "Às %s, o Sense isolou o %s. Você pode desfazer isso em Saúde da TV."), hi, senseAvLin[iQ].nome);
  }
  else if (farolacao_rede_hdr_desligado_ativo()) snprintf(corpo, sizeof corpo, "%s", i18n("O Sense desativou o HDR. Você pode desfazer isso em Saúde da TV."));
  else snprintf(corpo, sizeof corpo, "%s", i18n("Veja os detalhes e diagnostique na Saúde."));
  senseCaixaAviso(cr, "aj_activity", NV_C_PRESSURE_WARN, tit, 600, 24.0f, 0x12, a);
  dkBloco(21, 400, corpo, NV_C_GLASS_FG_88, cr.x + 24.0f, cr.y + 61.0f, cr.w - 48.0f, a, 2);
  { GfxRect b = { cr.x + 24.0f, cr.y + 123.0f, 0.0f, 56.0f };
    sensePilula(&b, "aj_arrow-right", i18n("Ver saúde da TV"), 600, 24.0f, senseAnimFoco(row), a); }
}
// A LUZ DO CARTAO EM FOCO (D8-12..14 [motion]): um fio de luz curto por fora,
// violeta de um lado e azul do outro, e a linha que some nas pontas embaixo.
// O j-esimo cartao a desenhar: o de maior foco fica por ultimo, por cima dos vizinhos.
static int senseOrdem(int j, int n, const float *pesos) {
  int ult = 0;
  for (int k = 1; k < n && k < 3; k++) if (pesos[k] > pesos[ult]) ult = k;
  return j == n - 1 ? ult : j >= ult ? j + 1 : j;
}
static void senseEscurece(GfxRect r, float raioPx, float v, float a) {
  if (v > .001f) dkFundo(r, raioPx, NV_C_DOCK_VEU, .40f * v * a);
}
static void senseLinhaServico(GfxRect r, int row, const SenseSaudeLinha *ln, float a) {
  int fora = ln->estado == SENSE_SAUDE_FORA || ln->quarentena;
  unsigned tinta = fora ? DK_COR(0xFF, 0xAA, 0xA9, 0xFF) : DK_COR(0xFF, 0xD1, 0x8E, 0xFF);
  const float pos[2] = { 0.0f, 1.0f };
  const unsigned cor[2] = { fora ? DK_COR(0x35, 0x23, 0x2D, 0xFF) : DK_COR(0x30, 0x28, 0x22, 0xFF), DK_COR(0x1B, 0x1B, 0x1E, 0xFF) };
  float fimTxt = r.x + r.w - 20.0f;
  char sub[96] = "";
  dkDegrade(r, 20.0f, 1, 2, pos, cor, a);
  dkAro(r, 20.0f, 1.0f, (tinta & ~255u) | (fora ? 0x25 : 0x21), a);
  dkFundo((GfxRect){ r.x + 20.0f, r.y + 20.0f, 42.0f, 42.0f }, 21.0f, (tinta & ~255u) | 0x19, a);
  dkIcone(fora ? "aj_circle-alert" : "aj_timer", r.x + 30.0f, r.y + 30.0f, 22.0f, tinta, a);
  if (ln->quarentena && ln->restamS > 0) {
    time_t fim = time(NULL) + (time_t)ln->restamS; struct tm tmF; char hf[16] = "";
    if (localtime_r(&fim, &tmF)) strftime(hf, sizeof hf, "%H:%M", &tmF);
    snprintf(sub, sizeof sub, i18n("Fora do ar · Isolado até %s"), hf);
  } else snprintf(sub, sizeof sub, "%s", i18n(fora ? "Fora do ar" : "Resposta lenta"));
  if (senseSaudeFocavel(row)) {
    GfxRect b = { r.x, r.y + 16.0f, 0.0f, 50.0f };
    b.x = r.x + r.w - 20.0f - (72.0f + dkLargura(21, 600, i18n(FT_SENSE_SAUDE_RETOMAR)));
    sensePilula(&b, "aj_play", i18n(FT_SENSE_SAUDE_RETOMAR), 600, 21.0f, senseAnimFoco(row), a);
    if (spPont) ponteiro_alvo_faixa(b.x, b.y, b.w, b.h, senseClipTopo, SP_LISTA_BASE, ponteiroSenseFoco, NULL, row, 0);
    fimTxt = b.x - 16.0f;
  } else if (ln->respostas > 0) {
    char ms[24];
    float w;
    snprintf(ms, sizeof ms, i18n("%u ms"), ln->medianaMs);
    w = dkLargura(20, 600, ms);
    dkTextoEm(20, 600, ms, tinta, r.x + r.w - 20.0f - w, r.y, r.h, 0.0f, a);
    fimTxt = r.x + r.w - 36.0f - w;
  }
  dkTexto(21, 600, ln->nome, NV_C_GLASS_FG, r.x + 78.0f, r.y + 15.0f, fimTxt - r.x - 78.0f, a);
  dkTexto(20, 500, sub, tinta, r.x + 78.0f, r.y + 44.0f, fimTxt - r.x - 78.0f, a);
}
static void senseTabelaServicos(GfxRect r, int ok, float a) {
  const unsigned verde = DK_COR(0x78, 0xDF, 0xBC, 0xFF);
  const char *dir = i18n(ok ? "Tempo de resposta" : "Situação");
  int k = 0;
  dkFundo(r, 22.0f, NV_C_SOLID_CHIP, a);
  dkAroBranco(r, 22.0f, 0x12, a);
  if (ok) dkIcone("aj_circle-check", r.x + 22.0f, r.y + 15.0f, 19.0f, verde, a);
  dkTexto(20, 600, i18n(ok ? "Serviços em dia" : "Outros serviços"), ok ? verde : NV_C_GLASS_FG_88, r.x + (ok ? 51.0f : 22.0f), r.y + 12.0f, 380.0f, a);
  dkTexto(20, 500, dir, NV_C_GLASS_FG_66, r.x + r.w - 22.0f - dkLargura(20, 500, dir), r.y + 12.0f, 0.0f, a);
  for (int i = 0; i < senseSaudeN; i++) {
    const SenseSaudeLinha *ln = &senseSaude[i];
    int ehOk = ln->estado == SENSE_SAUDE_OK && !ln->quarentena;
    int ehProb = sensesaude_linha_fora(ln) || ln->estado == SENSE_SAUDE_LENTO;
    float ly = r.y + 48.0f + 64.0f * (float)k;
    if (ehProb || ehOk != ok) continue;
    dkBranco((GfxRect){ r.x, ly, r.w, 1.0f }, 0.0f, 0x0E, a);
    if (ok) dkIcone("aj_check", r.x + 22.0f, ly + 23.0f, 19.0f, verde, a);
    dkTexto(20, 500, ln->nome, NV_C_GLASS_FG, r.x + (ok ? 59.0f : 22.0f), ly + 20.0f, 327.0f, a);
    if (ok && ln->respostas > 0) {   /* a barra inteira vale 1 s */
      static const float pos[2] = { 0.0f, 1.0f };
      static const unsigned cor[2] = { DK_COR(0x71, 0xCB, 0xCC, 0xFF), DK_COR(0x91, 0xE2, 0xC2, 0xFF) };
      GfxRect tr = { r.x + 404.0f, ly + 29.0f, 168.0f, 6.0f };
      float fr = (float)ln->medianaMs / 1000.0f;
      char ms[24];
      dkBranco(tr, 3.0f, 0x12, a);
      dkDegrade((GfxRect){ tr.x, tr.y, fmaxf(6.0f, tr.w * (fr > 1.0f ? 1.0f : fr)), 6.0f }, 3.0f, 1, 2, pos, cor, a);
      snprintf(ms, sizeof ms, i18n("%u ms"), ln->medianaMs);
      dkTexto(21, 500, ms, NV_C_GLASS_FG_88, r.x + r.w - 22.0f - dkLargura(21, 500, ms), ly + 20.0f, 0.0f, a);
    } else {   /* sem amostra: sem barra numerica */
      const char *est = i18n(senseSaudeEstadoChave(ln->estado));
      dkTexto(20, 500, est, NV_C_GLASS_FG_66, r.x + r.w - 22.0f - dkLargura(20, 500, est), ly + 20.0f, 0.0f, a);
    }
    k++;
  }
}
// O cartao de resumo e o do que mudou: azul-marinho com a luz do Sense.
static void senseCartaoLuz(GfxRect r, unsigned c0, unsigned c1, unsigned fio, float a) {
  const float pos[2] = { 0.0f, 1.0f };
  const unsigned cor[2] = { c0, c1 };
  dkDegrade(r, 24.0f, 1, 2, pos, cor, a);
  gfx_sense_fluxo(r, 24.0f, senseFaseAgora(), 2, 0.30f * a);
  dkAro(r, 24.0f, 1.0f, fio, a);
}
static void senseResumoSaude(GfxRect r, int row, float a) {
  int nOk, nTot, probs, k = 0, c;
  char kick[64], head[160];
  SenseSaudeConta ct;
  SenseSaudeSituacao sit = sensesaude_situacao(senseSaude, senseSaudeN, rede_saude_offline(), &ct);
  nOk = ct.ok; nTot = ct.total; probs = ct.fora + ct.lento;
  senseCartaoLuz(r, DK_COR(0x18, 0x22, 0x38, 0xFF), DK_COR(0x15, 0x1A, 0x2D, 0xFF), DK_COR(0xFF, 0xFF, 0xFF, 0x15), a);
  dkIcone("aj_activity", r.x + 22.0f, r.y + 28.0f, 22.0f, NV_C_GLASS_FG_88, a);
  /* sem leitura nenhuma, "0 de 8 em dia" pareceria defeito */
  if (nTot > 0 && sit != SENSE_SAUDE_SIT_OFFLINE && sit != SENSE_SAUDE_SIT_SEM_MEDIDAS) {
    float px = r.x + r.w - 22.0f - (float)nTot * 19.0f + 4.0f;
    for (int q = 0; q < 4 * senseSaudeN; q++) {   /* em dia, sem medida, lento e fora, nesta ordem */
      static const unsigned COR[4] = { DK_COR(0x78, 0xDF, 0xBC, 0xFF), NV_C_GLASS_FG_45, DK_COR(0xFF, 0xD1, 0x8E, 0xFF), DK_COR(0xFF, 0xAA, 0xA9, 0xFF) };
      const SenseSaudeLinha *ln = &senseSaude[q % senseSaudeN];
      SenseSaudeEstado e = ln->estado;
      int classe = sensesaude_linha_fora(ln) ? 3 : e == SENSE_SAUDE_LENTO ? 2 : e == SENSE_SAUDE_OK ? 0 : 1;
      unsigned cor = COR[classe];
      if (e == SENSE_SAUDE_DESLIGADO || e == SENSE_SAUDE_NAO_CONFIGURADO || classe != q / senseSaudeN) continue;
      dkFundo((GfxRect){ px + (float)k * 19.0f, r.y + 35.0f, 15.0f, 9.0f }, 4.0f, cor, a);
      k++;
    }
    snprintf(kick, sizeof kick, i18n("%d de %d em dia"), nOk, nTot);
    px -= 10.0f + dkLargura(20, 500, kick);
    dkTexto(20, 500, kick, NV_C_GLASS_FG, px, r.y + 27.0f, 0.0f, a);
    dkTexto(21, 600, i18n(FT_SENSE_SAUDE_TV), NV_C_GLASS_FG_88, r.x + 54.0f, r.y + 27.0f, px - r.x - 66.0f, a);
  } else dkTexto(21, 600, i18n(FT_SENSE_SAUDE_TV), NV_C_GLASS_FG_88, r.x + 54.0f, r.y + 27.0f, r.w - 76.0f, a);
  if (sit == SENSE_SAUDE_SIT_OFFLINE) snprintf(head, sizeof head, "%s", i18n("A TV está sem internet"));
  else if (sit == SENSE_SAUDE_SIT_VAZIO) snprintf(head, sizeof head, "%s", i18n("Nenhum serviço configurado"));
  else if (sit == SENSE_SAUDE_SIT_TUDO_CERTO) snprintf(head, sizeof head, "%s", i18n("Tudo em dia"));
  else if (sit == SENSE_SAUDE_SIT_SEM_MEDIDAS) snprintf(head, sizeof head, "%s", i18n("Ainda não há medidas"));
  else if (sit == SENSE_SAUDE_SIT_PARCIAL) snprintf(head, sizeof head, "%s", i18n("Sem problemas no que foi medido"));
  else if (probs == 1) snprintf(head, sizeof head, "%s", i18n("Um serviço precisa de atenção"));
  else if (probs == 2) snprintf(head, sizeof head, "%s", i18n("Dois serviços precisam de atenção"));
  else snprintf(head, sizeof head, i18n("%d serviços precisam de atenção"), probs);
  dkTitulo(32, 600, head, DK_COR(0xF4, 0xF7, 0xFF, 0xFF), r.x + 22.0f, r.y + 64.0f, r.w - 44.0f, -0.9f, a);
  { float bx = r.x + 22.0f;
    for (c = 0; c < 2; c++) {
      GfxRect b = { bx, r.y + 118.0f, 0.0f, 50.0f };
      sensePilula(&b, c ? "aj_monitor" : "aj_scan-line", i18n(c ? "Verificar TV" : FT_SENSE_DIAGNOSTICAR), 600, 21.0f, senseFocoCol(row, c, senseSaudeCol), a);
      if (spPont) ponteiro_alvo_faixa(b.x, b.y, b.w, b.h, senseClipTopo, SP_LISTA_BASE, ponteiroSenseFoco, NULL, row, c);
      bx += b.w + 12.0f;
    } }
}
static void senseMudou(GfxRect r, int row, float a) {
  char corpo[240] = "";
  GfxRect b = { r.x + 24.0f, r.y + 139.0f, 0.0f, 50.0f };
  senseCartaoLuz(r, DK_COR(0x19, 0x26, 0x3E, 0xFF), DK_COR(0x18, 0x1B, 0x30, 0xFF), NV_C_GLASS_SEG, a);
  dkTexto(26, 600, i18n("O que o Sense mudou"), NV_C_GLASS_FG, r.x + 24.0f, r.y + 24.0f, r.w - 48.0f, a);
  for (int i = 0; i < senseSaudeN && !corpo[0]; i++)
    if (senseSaude[i].quarentena && senseSaude[i].estado != SENSE_SAUDE_OFFLINE) {
      time_t fim = time(NULL) + (time_t)senseSaude[i].restamS; struct tm tmF; char hf[16] = "";
      if (localtime_r(&fim, &tmF)) strftime(hf, sizeof hf, "%H:%M", &tmF);
      snprintf(corpo, sizeof corpo, i18n("O %s parou de responder. O Sense o pausou até %s. Para tentar agora, escolha Desfazer."), senseSaude[i].nome, hf);
    }
  if (!corpo[0] && farolacao_rede_hdr_desligado_ativo())
    snprintf(corpo, sizeof corpo, "%s", i18n("O Sense desligou o HDR para o vídeo não travar. Desfaça para ligar de novo."));
  dkBloco(21, 400, corpo, NV_C_GLASS_FG_88, r.x + 24.0f, r.y + 71.0f, r.w - 48.0f, a, 2);
  sensePilula(&b, "aj_undo-2", i18n(FT_ACAO_DESFAZER), 600, 21.0f, senseAnimFoco(row), a);
  if (spPont) ponteiro_alvo_faixa(b.x, b.y, b.w, b.h, senseClipTopo, SP_LISTA_BASE, ponteiroSenseFoco, NULL, row, 0);
}
// A meta dos cartoes do palco com o respiro da prancha entre as partes.
static const char *metaEspacada(const char *m, int mais, char *d, size_t tam) {
  size_t k = 0;
  for (; *m && k + 6 < tam; m++) {
    if ((unsigned char)m[0] == 0xC2 && (unsigned char)m[1] == 0xB7 && k && d[k - 1] == ' ' && m[2] == ' ' && m[3] != ' ' && (k < 2 || d[k - 2] != ' ')) {
      k += (size_t)snprintf(d + k, tam - k, "%*s\xc2\xb7%*s", mais, "", mais, "");
      m++;
    } else d[k++] = *m;
  }
  d[k] = 0;
  return d;
}
static const char *senseMetaLarga(const char *m, char *d, size_t tam) { return metaEspacada(m, 2, d, tam); }
// D8-11 e D8-15/16: o destaque. Filme ocupa o cartao com a arte; serie mostra a
// arte em cima e o texto sobre o cartao. "Por que?" recolhe a arte para 144.
// AS ACOES DA SUGESTAO: 56 de altura, na largura do cartao. Assistir ocupa o que sobra; as
// duas ultimas sao so o icone e abrem o nome no foco. Com os motivos abertos, Assistir e Voltar.
static int senseSalva(const SenseCarta *c) {
  int i = c->imdb[0] ? cat_indice_por_imdb(c->imdb) : -1;
  const CatItem *it = i >= 0 ? cat_item(i) : NULL;
  return salvos_tem(c->imdb) || (it && it->naLista);
}
// `mini`: a partir de qual acao fica so o icone. `larga`: a primeira ocupa o que sobra.
static void acoesFaixa(GfxRect r, const char *const *rot, const char *const *ic, int n, int mini, int larga, int linhaF, int col, int row, float a) {
  float w[ACOES_N], x = r.x, resto = r.w - 10.0f * (float)(n - 1);
  int k;
  for (k = larga ? 1 : 0; k < n; k++) {
    float cheia = 20.0f + 22.0f + 10.0f + dkLargura(22, 600, rot[k]) + 24.0f;
    w[k] = k < mini ? cheia : 56.0f + (cheia - 56.0f) * anim_clamp(senseAbre[k], 0.0f, 1.05f);
    resto -= w[k];
  }
  float fecha = 0.0f;   /* 0..1: a segunda virando so o icone */
  if (larga) {
    // Se o nome aberto nao cabe ao lado da segunda, ela fecha inteira, no mesmo passo em que
    // ele abre. A conta usa as larguras finais, para a decisao nao mudar no meio do caminho.
    float min0 = 32.0f + dkLargura(22, 600, rot[0]) + 20.0f;
    for (k = mini; k < n; k++) {
      float cheia = 76.0f + dkLargura(22, 600, rot[k]), soma = min0 + 76.0f + dkLargura(22, 600, rot[1]) + cheia + 56.0f * (float)(n - mini - 1) + 10.0f * (float)(n - 1);
      if (n > mini && soma > r.w) fecha = fmaxf(fecha, anim_clamp(senseAbre[k], 0, 1));
    }
    if (fecha > 0.0f) { float f0 = (w[1] - 56.0f) * fecha; w[1] -= f0; resto += f0; }
    w[0] = fmaxf(resto, min0);
  }
  for (k = 0; k < n; k++) {
    int f1 = linhaF && col == k, lg = larga && !k;
    float f = linhaF ? senseBotao[k] : 0.0f, v = focoVisual(f), let = k == 1 && fecha > 0.0f ? anim_clamp(1.0f - 2.0f * fecha, 0, 1) : k < mini ? 1.0f : anim_clamp((senseAbre[k] - 0.45f) / 0.55f, 0, 1);
    GfxRect b = { x + (f1 ? limX : 0.0f), r.y, w[k], r.h }, g = b;
    float cx = lg ? b.x + (w[0] - 32.0f - dkLargura(22, 600, rot[0])) * 0.5f : b.x + anim_mistura(17.0f, 20.0f, let);
    if (!ajustes_animacoes_reduzidas()) { g.y -= 2.0f * f; g.x -= 2.0f * f; g.w += 4.0f * f; g.h += 4.0f * f; }
    if (f1) { g.x += 4.0f * focoToque; g.w -= 8.0f * focoToque; g.y += 2.0f * focoToque; g.h -= 4.0f * focoToque; }
    if (spPont) ponteiro_alvo_faixa(b.x, b.y, b.w, b.h, senseClipTopo, SP_LISTA_BASE, ponteiroSenseFoco, NULL, row, k);
    botaoSup(g, 0.5f, f, a);
    dkIconeFoco(ic[k], cx, b.y + 17.0f, 22.0f, NV_C_GLASS_FG, v, a);
    if (let > 0.0f) dkTextoFoco(22, 600, rot[k], NV_C_GLASS_FG, cx + 32.0f, b.y, b.h, 0.0f, v, let * a);
    x += w[k] + 10.0f;
  }
}
static void senseAcoesCartao(GfxRect r, const SenseCarta *c, int emRow, int row, float a) {
  int salva = senseSalva(c);
  const char *rot[4] = { i18n("Assistir"), i18n(senseWhy ? "Voltar" : "Por que este?"), i18n(salva ? "Salvo" : "Salvar"), i18n("Outra sugestão") };
  const char *ic[4] = { "aj_play", senseWhy ? "aj_chevron-left" : "aj_sparkles", salva ? "aj_check" : "aj_bookmark", "aj_refresh-cw" };
  if (senseRecusa) {   /* D8-21: os tres motivos no lugar das acoes */
    const char *m[3] = { i18n("Já vi este"), i18n("Hoje não"), i18n("Não me interessa") };
    static const char *const mi[3] = { "aj_check", "aj_moon", "aj_ban" };
    acoesFaixa(r, m, mi, 3, 3, 0, emRow, senseContCol, row, a);
    return;
  }
  acoesFaixa(r, rot, ic, senseWhy ? 2 : 4, 2, 1, emRow, senseContCol, row, a);
}
static void senseDestaque(GfxRect r, const SenseCarta *c, const float *pesos, int emRow, int row, Uint32 agora, float a) {
  int reduzido = ajustes_animacoes_reduzidas(), b2;
  float cheia = c->serie ? 228.0f : 436.0f, uW = 1.0f, aTx, artH;
  int mostraWhy;
  char m2[160];
  if (!reduzido && senseWhyT && agora - senseWhyT < 160u) uW = (float)(agora - senseWhyT) / 160.0f;
  aTx = a * (uW < 0.5f ? 1.0f - uW * 2.0f : uW * 2.0f - 1.0f);
  mostraWhy = uW < 0.5f ? !senseWhy : senseWhy;
  artH = senseWhy ? 144.0f + (cheia - 144.0f) * (1.0f - uW) : 144.0f + (cheia - 144.0f) * uW;
  dkFundo(r, 26.0f, DK_COR(0x13, 0x14, 0x17, 0xFF), a);
  { const char *url = c->arte[0] ? c->arte : c->poster;
    GLuint tex = url[0] ? tex_obter_larg(url, (int)r.w) : 0;
    if (tex) gfx_arte_cover((GfxRect){ r.x + 1.0f, r.y, r.w - 2.0f, artH - 1.0f }, tex, tex_aspecto(url), 26.0f, artH < 380.0f, a); }
  if (artH > 380.0f) {
    const float pos[4] = { 0.0f, 0.38f, 0.68f, 1.0f };
    const unsigned cor[4] = { NV_C_HOME21_C_060A131F, NV_C_HOME21_C_060A1359, NV_C_HOME21_C_070B16C9, NV_C_HOME21_C_05080FF5 };
    dkDegrade(r, 26.0f, 0, 4, pos, cor, a);
  } else {
    float k = artH / r.h;
    const float pos[4] = { 0.0f, 0.26f * k, k, 1.0f }, p2[2] = { 0.0f, 1.0f };
    const unsigned cor[4] = { DK_COR(0x16, 0x16, 0x19, 0x0C), DK_COR(0x16, 0x16, 0x19, 0x24), DK_COR(0x16, 0x16, 0x19, 0xFF), DK_COR(0x13, 0x14, 0x17, 0xFF) };
    const unsigned c2[2] = { DK_COR(0x16, 0x16, 0x19, 0xEF), DK_COR(0x16, 0x16, 0x19, 0x00) };
    dkDegrade(r, 26.0f, 0, 4, pos, cor, a);
    if (artH < cheia - 1.0f) dkDegrade((GfxRect){ r.x, r.y, r.w, artH }, 26.0f, 1, 2, p2, c2, a * (cheia - artH) / (cheia - 144.0f));
  }
  if (!mostraWhy && c->serie) {
    dkTitulo(34, 600, c->titulo, NV_C_GLASS_FG, r.x + 26.0f, r.y + 200.0f, r.w - 52.0f, -0.9f, aTx);
    dkTexto(21, 500, senseMetaLarga(c->meta, m2, sizeof m2), NV_C_GLASS_FG_66, r.x + 28.0f, r.y + 252.0f, r.w - 56.0f, aTx);
    dkBloco(21, 400, c->sinopse, NV_C_GLASS_FG_88, r.x + 28.0f, r.y + 291.0f, r.w - 180.0f, aTx, 2);
  } else if (!mostraWhy) {
    dkTitulo(40, 600, c->titulo, NV_C_GLASS_FG, r.x + 26.0f, r.y + 234.0f, r.w - 52.0f, -0.85f, aTx);
    dkTexto(21, 500, senseMetaLarga(c->meta, m2, sizeof m2), NV_C_GLASS_FG_88, r.x + 28.0f, r.y + 290.0f, r.w - 56.0f, aTx);
    dkBloco(20, 500, c->sinopse, NV_C_GLASS_FG, r.x + 28.0f, r.y + 321.0f, r.w - 56.0f, aTx, 1);
  } else {
    char mot[200] = "", fim[48] = "", ini[16] = "", dur[24] = "", sinal[160] = "";
    const char *filtro = i18n(SENSE_CH_ROT[senseChip >= 0 && senseChip < SPSENSE_CH_N ? senseChip : 0]);
    float sy = r.y + 233.0f;
    if (c->min > 0) {
      time_t t0 = time(NULL), t1 = t0 + (time_t)c->min * 60; struct tm tm0, tm1;
      localtime_r(&t0, &tm0); localtime_r(&t1, &tm1);
      strftime(ini, sizeof ini, "%H:%M", &tm0);
      { char hf[16]; strftime(hf, sizeof hf, "%H:%M", &tm1); snprintf(fim, sizeof fim, i18n("Fim às %s"), hf); }
      snprintf(dur, sizeof dur, i18n("%d min"), c->min);
      snprintf(mot, sizeof mot, i18n(c->serie ? "Você escolheu “%s”. Este episódio dura %d min." : "Você escolheu “%s”. Este filme dura %d min."), filtro, c->min);
    } else snprintf(mot, sizeof mot, i18n("Você escolheu “%s”."), filtro);
    if (c->motivo & FA_MOT_NAO_VI) snprintf(sinal, sizeof sinal, "%s", i18n(c->serie ? "Você ainda não começou esta série neste perfil." : "Você ainda não começou este filme neste perfil."));
    else if (c->motivo & FA_MOT_SALVO) snprintf(sinal, sizeof sinal, "%s", i18n("Está na sua lista."));
    else if (c->motivo & FA_MOT_NOTA) snprintf(sinal, sizeof sinal, "%s", i18n("Bem avaliado no catálogo."));
    else if (c->motivo & FA_MOT_SURPRESA) snprintf(sinal, sizeof sinal, "%s", i18n("Sorteado entre os títulos que cabem neste filtro."));
    dkTitulo(28, 600, c->titulo, NV_C_GLASS_FG, r.x + 26.0f, r.y + 89.0f, r.w - 52.0f, -0.9f, aTx);
    dkIcone("aj_sparkles", r.x + 26.0f, r.y + 148.0f, 26.0f, NV_C_GLASS_FG_88, aTx);
    dkTitulo(32, 600, i18n("Por que este?"), NV_C_GLASS_FG, r.x + 64.0f, r.y + 142.0f, r.w - 90.0f, -0.9f, aTx);
    dkTexto(21, 400, mot, NV_C_GLASS_FG_88, r.x + 26.0f, r.y + 189.0f, r.w - 52.0f, aTx);
    if (c->min > 0) {   /* inicio, duracao e fim numa linha do tempo */
      GfxRect bx = { r.x + 26.0f, r.y + 233.0f, r.w - 52.0f, 70.0f };
      float wi = dkLargura(24, 600, ini), wf = dkLargura(21, 600, fim), wd = dkLargura(21, 600, dur);
      float l0 = bx.x + 54.0f + wi + 19.0f, fx = bx.x + bx.w - wf, l1, mid;
      const unsigned trilha = DK_COR(0x77, 0x97, 0xC9, 0xFF), ponto = DK_COR(0xA6, 0xC9, 0xFF, 0xFF);
      fx -= 1.0f; l1 = fx - 21.0f; mid = (l0 + l1) * 0.5f + 5.0f;
      dkFundo(bx, 19.0f, DK_COR(0x93, 0xBA, 0xFF, 0x13), aTx);
      dkIcone("aj_clock-3", bx.x + 18.0f, bx.y + 23.0f, 24.0f, NV_C_GLASS_FG_88, aTx);
      dkTexto(24, 600, ini, NV_C_GLASS_FG, bx.x + 54.0f, bx.y + 20.0f, 0.0f, aTx);
      dkTexto(21, 600, dur, NV_C_GLASS_FG, mid - wd * 0.5f, bx.y + 22.0f, 0.0f, aTx);
      dkTexto(21, 600, fim, NV_C_GLASS_FG, fx, bx.y + 22.0f, 0.0f, aTx);
      dkFundo((GfxRect){ l0, bx.y + 34.0f, mid - wd * 0.5f - 26.0f - l0, 3.0f }, 1.5f, trilha, aTx);
      dkFundo((GfxRect){ mid + wd * 0.5f + 26.0f, bx.y + 34.0f, l1 - mid - wd * 0.5f - 26.0f, 3.0f }, 1.5f, trilha, aTx);
      dkFundo((GfxRect){ l0 - 3.0f, bx.y + 31.0f, 9.0f, 9.0f }, 4.5f, ponto, aTx);
      dkFundo((GfxRect){ l1 - 9.0f, bx.y + 31.0f, 9.0f, 9.0f }, 4.5f, ponto, aTx);
      sy = r.y + 320.0f;
    }
    if (sinal[0]) {
      dkIcone("aj_circle-play", r.x + 28.0f, sy + 2.0f, 23.0f, DK_COR(0x96, 0xDC, 0xC7, 0xFF), aTx);
      dkTexto(20, 500, sinal, NV_C_GLASS_FG_88, r.x + 64.0f, sy, r.w - 90.0f, aTx);
    }
  }
  (void)pesos; (void)b2;
  senseAcoesCartao((GfxRect){ r.x + 26.0f, r.y + 364.0f, r.w - 52.0f, 56.0f }, c, emRow, row, a);
}

// --- A RESPOSTA NA DOCK (O1-02 a O1-07, I1-08) ----------------------------------
static const char *senseSaudacaoHora(void) {
  time_t t = time(NULL);
  struct tm tm;
  int h = localtime_r(&t, &tm) ? tm.tm_hour : 20;
  return h < 12 ? "Bom dia" : h < 18 ? "Boa tarde" : "Boa noite";
}
// Manchete e linha de apoio de cada estado.
static void respManchete(char *h, size_t th, char *p, size_t tp) {
  const SenseBloco *ac = respBloco(SENSE_B_ACAO);
  const char *lista = ac ? ac->acaoAlvo : "";
  int serie = respCarta.serie;
  h[0] = p[0] = 0;
  switch (respEst) {
    case RESP_PENSANDO:
      if (SDL_GetTicks() - respT > 3000u) {   /* O1-08: a espera passou do normal */
        snprintf(h, th, "%s", i18n("Demorando mais que o normal"));
        snprintf(p, tp, "%s", i18n("Se o servidor não responder, uso o que já está nesta TV.")); break;
      }
      snprintf(h, th, "%s", i18n(senseAcha(respFrase, "curt") || senseAcha(respFrase, "short") ? "Buscando algo curto…" : "Buscando para você…"));
      snprintf(p, tp, "%s", i18n("Estou conferindo o que você ainda não viu.")); break;
    case RESP_FEITO:
      snprintf(h, th, i18n(serie ? "Salvei a série em %s." : "Salvei o filme em %s."), lista);
      snprintf(p, tp, "%s", i18n(serie ? "Abra Salvos para encontrar a série." : "Abra Salvos para encontrar o filme.")); break;
    case RESP_DESFEITO:
      snprintf(h, th, i18n(serie ? "Removi a série de %s." : "Removi o filme de %s."), lista);
      snprintf(p, tp, "%s", i18n("Seus outros títulos continuam na lista.")); break;
    case RESP_ERRO:
      if (respSalvosN) {
        snprintf(h, th, "%s", i18n("Achei nos seus Salvos"));
        snprintf(p, tp, "%s", i18n("O servidor não respondeu. Estes já estavam nesta TV.")); break;
      }
      snprintf(h, th, "%s", i18n("Não consegui me conectar."));
      snprintf(p, tp, "%s", i18n("Seu pedido continua aqui.")); break;
    case RESP_LISTA:
      snprintf(h, th, "%s", i18n("Lista criada."));
      snprintf(p, tp, "%s", i18n("Ela já está em Salvos.")); break;
    case RESP_LISTA_FALHA:
      snprintf(h, th, "%s", i18n("Não consegui criar a lista."));
      snprintf(p, tp, "%s", i18n("Nada mudou em Salvos.")); break;
    case RESP_LISTA_DESFEITA:
      snprintf(h, th, "%s", i18n("Removi a lista."));
      snprintf(p, tp, "%s", i18n("Salvos voltou a ser como era.")); break;
    case RESP_VAZIO:
      snprintf(h, th, "%s", i18n(respR.vazio == SENSE_VAZIO_NAO_SEI ? "Não entendi. Tente de novo."
                             : respR.vazio == SENSE_VAZIO_CARREGANDO ? "Catálogo ainda carregando"
                             : respR.vazio == SENSE_VAZIO_PERFIL ? "Indisponível neste perfil"
                             : respR.vazio == SENSE_VAZIO_SEM_PAR ? "Nada encontrado" : "Vamos mudar os filtros?"));
      if (respFrase[0]) snprintf(p, tp, i18n("Você pediu “%s”."), respFrase);
      break;
    default:   /* pronto e retorno */
      senseSaudacaoNome(h, th);
      if (respCarta.serie && respCarta.min > 0) snprintf(p, tp, i18n("Que tal um episódio de %d minutos?"), respCarta.min);
      else if (respCarta.min > 0 && respCarta.min < 60) snprintf(p, tp, i18n("Que tal um filme de %d minutos?"), respCarta.min);
      else snprintf(p, tp, "%s", i18n("Uma sugestão do Sense para agora."));
      break;
  }
}
// Botao do cartao: pilula de 56; em foco, papel com a tinta escura (O1-04).
static float respBotao(float x, float y, const char *rot, int col, float f, float a) {
  float v = focoVisual(f);
  GfxRect r = { x, y, 48.0f + dkLargura(22, 600, rot), 56.0f };
  if (spPont) ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, senseClipTopo, SP_LISTA_BASE, ponteiroSenseFoco, NULL, 2, col);
  botaoSup(r, 0.5f, f, a);
  spAroFoco(r, 0.5f, 2.0f, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), v * a);
  if (v < 0.999f) dkTextoEm(22, 600, rot, NV_C_GLASS_FG, x + 24.0f, y, 56.0f, 0.0f, a * (1.0f - v));
  if (v > 0.001f) dkTextoEm(22, 600, rot, RESP_TINTA, x + 24.0f, y, 56.0f, 0.0f, a * v);
  return r.w;
}
// As acoes da resposta: as mesmas da sugestao, com Ver mais no fim (O1-03 e I1-08).
static void respAcoesTitulo(GfxRect c, float y, float f, float a) {
  static const char *const IC[RESP_BOTOES] = { "aj_play", "aj_sparkles", "aj_bookmark", "aj_refresh-cw", "aj_layout-grid" };
  RespBotao b[RESP_BOTOES];
  int n = respBotoes(b), k;
  const char *rot[RESP_BOTOES], *ic[RESP_BOTOES];
  for (k = 0; k < n; k++) {
    rot[k] = i18n(b[k].rot);
    ic[k] = k == 1 && respWhy ? "aj_chevron-left" : b[k].acao == RESP_AC_SALVAR && senseSalva(&respCarta) ? "aj_check" : IC[k];
  }
  acoesFaixa((GfxRect){ c.x + 26.0f, y, c.w - 52.0f, 56.0f }, rot, ic, n, 2, 1, f > 0.004f, respCol, 2, a);
}
static void respIndicador(GfxRect c, float a) {
  GfxRect i = { c.x + 308.0f, c.y + 74.0f, 80.0f, 80.0f };
  if (respEst == RESP_ERRO) { dkIcone("aj_wifi-off", i.x, i.y, 80.0f, NV_C_GLASS_FG_88, a); return; }
  if (respEst == RESP_LISTA_FALHA) { dkIcone("aj_save-off", i.x, i.y, 80.0f, NV_C_GLASS_FG_88, a); return; }
  if (respEst == RESP_LISTA_DESFEITA) { dkIcone("aj_undo-2", i.x, i.y, 80.0f, NV_C_GLASS_FG_88, a); return; }
  if (respEst == RESP_VAZIO) { dkIcone("aj_list-filter", i.x, i.y, 80.0f, NV_C_GLASS_FG_88, a); return; }
  // Pensando: tres quartos de aro girando; parado no movimento reduzido.
  { float giro = ajustes_animacoes_reduzidas() ? 0.0f : fmodf((float)SDL_GetTicks() / 1000.0f, 1.0f);
    gfx_arco((GfxRect){ i.x + 6.7f, i.y + 6.7f, 66.6f, 66.6f }, 6.7f, 0.25f + giro, 0.78f,
             GFX_TOK_RGB(NV_C_GLASS_FG_88), GFX_TOK_A(NV_C_GLASS_FG_88) * a); }
}
static void respSeloEm(GfxRect d, float risco, float a) {   /* b4bJ5z: ciano para verde; `risco` = quanto do certo ja se desenhou */
  const float pos[2] = { 0.0f, 1.0f };
  const unsigned cor[2] = { DK_COR(0x12, 0xF2, 0xFF, 0xFF), DK_COR(0x3D, 0xDC, 0x84, 0xFF) };
  dkDegrade(d, d.w * 0.5f, 1, 2, pos, cor, a);
  if (risco >= 1.0f) { dkIcone("aj_check", d.x + d.w * 0.25f, d.y + d.h * 0.25f, d.w * 0.5f, NV_C_BG_NEUTRAL, a); return; }
  if (risco > 0.0f) {
    GfxRecorteAnt ant = gfx_recorte_dentro(d.x, d.y, d.w * (0.25f + 0.5f * risco), d.h);
    dkIcone("aj_check", d.x + d.w * 0.25f, d.y + d.h * 0.25f, d.w * 0.5f, NV_C_BG_NEUTRAL, a);
    gfx_recorte_voltar(ant);
  }
}
// O8-02: os titulos gravados em leque e o selo. Cada capa cai 26 em 420 ms, 60 ms
// depois da anterior; o selo cresce com mola quando a ultima pousa.
static void respLeque(GfxRect c, float a) {
  const SenseBloco *ac = respBloco(SENSE_B_ACAO);
  int n = ac ? ac->nTitulos : 0, k, red = ajustes_animacoes_reduzidas();
  float t = red ? 10.0f : (float)(SDL_GetTicks() - respT) / 1000.0f, passo, s;
  if (n > 6) n = 6;
  if (n < 1) return;
  passo = n <= 5 ? 104.0f : 416.0f / (float)(n - 1);
  { const float R = 1.35f * c.w;   /* a luz de conclusao, atras do selo */
    GfxRecorteAnt ant = gfx_recorte_dentro(c.x, c.y, c.w, c.h);
    gfx_luz_canto(c, 24.0f / c.h, c.x + c.w * 0.89f - c.x, c.h * 0.235f, R * 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_2FE0A5), 0.20f * anim_clamp(t / 0.6f, 0.0f, 1.0f) * a);
    gfx_recorte_voltar(ant); }
  for (k = n - 1; k >= 0; k--) {
    const SenseTitulo *ti = &ac->titulos[k];
    int ci = ti->imdb[0] ? cat_indice_por_imdb(ti->imdb) : -1;
    const CatItem *it = ci >= 0 ? cat_item(ci) : NULL;
    float u = anim_clamp((t - 0.06f * (float)k) / 0.42f, 0.0f, 1.0f), e = 1.0f - (1.0f - u) * (1.0f - u) * (1.0f - u);
    GfxRect r = { c.x + 26.0f + passo * (float)k, c.y + 28.0f - 26.0f * (1.0f - e), 120.0f, 180.0f };
    gfx_sombra_caixa(r, 14.0f, 4.0f, 6.0f, 18.0f, (unsigned)(110.0f * e * a + 0.5f));
    capaArte(r, it && it->poster[0] ? it->poster : ti->poster, 14.0f, e * a);
  }
  s = anim_clamp((t - 0.06f * (float)n - 0.18f) / 0.42f, 0.0f, 1.0f);
  if (s > 0.0f) {
    float g = red ? 1.0f : 1.0f - expf(-6.2f * s) * cosf(5.4f * s), d = 64.0f * g;
    float cx = c.x + 622.0f, cy = c.y + 118.0f, q = red ? 9.0f : s * 0.42f, tr = t - 0.06f * (float)n - 0.28f;
    if (q >= 0.42f) q = fmaxf(0.42f, t - 0.06f * (float)n - 0.18f);
    respSeloEm((GfxRect){ cx - d * 0.5f, cy - d * 0.5f, d, d }, red ? 1.0f : anim_clamp((q - 0.16f) / 0.34f, 0.0f, 1.0f), anim_clamp(s * 3.0f, 0.0f, 1.0f) * a);
    if (!red && tr > 0.0f && tr < 0.98f) {      /* o anel abre em 750 ms e o feixe cruza em 900 */
      float k = anim_clamp(tr / 0.75f, 0.0f, 1.0f), R = 32.0f + 90.0f * (1.0f - (1.0f - k) * (1.0f - k) * (1.0f - k)), w = anim_clamp((tr - 0.08f) / 0.9f, 0.0f, 1.0f);
      GfxRecorteAnt ant = gfx_recorte_dentro(c.x, c.y, c.w, c.h);
      const float fp[3] = { 0.0f, 0.5f, 1.0f };
      const unsigned fc[3] = { DK_COR(0x8F, 0xF0, 0xD2, 0x00), DK_COR(0x8F, 0xF0, 0xD2, 0x24), DK_COR(0x8F, 0xF0, 0xD2, 0x00) };
      gfx_anel((GfxRect){ cx - R, cy - R, R * 2.0f, R * 2.0f }, 0.5f, 3.5f, GFX_TOK_RGB(NV_C_PRESSURE_OK), 0.8f * (1.0f - k) * a);
      if (w > 0.0f && w < 1.0f) dkDegrade((GfxRect){ c.x - 160.0f + (c.w + 160.0f) * w, c.y, 160.0f, c.h }, 0.0f, 1, 3, fp, fc, a);
      gfx_recorte_voltar(ant);
    }
  }
}
static float respPeso[3];
static void respPesos(float f) {
  static char dono;
  for (int i = 0; i < 3; i++) respPeso[i] = foco_vivo(&dono, i, f > 0.5f && respCol == i);
}
static void respCartao(GfxRect c, float f, float a) {
  int pronto = respEst == RESP_PRONTO, g = respEst == RESP_RETORNO, n, k;
  int titulo = pronto || g || respEst == RESP_FEITO || respEst == RESP_DESFEITO;
  RespBotao b[RESP_BOTOES];
  char m[160];
  float x = c.x + 26.0f;
  if (!(respEst == RESP_ERRO && respSalvosN)) { dkBranco(c, 24.0f, 0x07, a); dkAroBranco(c, 24.0f, 0x13, a); }
  // Troca de estado e de sugestao: o miolo dissolve em 200 ms, como nas cartas.
  if (!ajustes_animacoes_reduzidas() && SDL_GetTicks() - respT < 200u) {
    float u = (float)(SDL_GetTicks() - respT) / 200.0f;
    a *= u * u * (3.0f - 2.0f * u);
  }
  if (titulo) {
    const char *url = respCarta.arte[0] ? respCarta.arte : respCarta.poster;
    GLuint tex = url[0] ? tex_obter_larg(url, (int)c.w) : 0;
    const float pos[3] = { 0.65f, 0.9f, 1.0f };
    const unsigned cor[3] = { DK_COR(0x1C, 0x1C, 0x1F, 0x00), DK_COR(0x1C, 0x1C, 0x1F, 0xA6), DK_COR(0x1C, 0x1C, 0x1F, 0xFF) };
    GfxRect ar = { c.x, c.y, c.w, 228.0f };
    // A arte nao tem borda suave nos lados: 1 px para dentro nao vaza do cartao.
    if (tex) gfx_arte_cover((GfxRect){ c.x + 1.0f, c.y, c.w - 2.0f, 227.0f }, tex, tex_aspecto(url), 24.0f, 1, a);
    dkDegrade(ar, 0.0f, 0, 3, pos, cor, a);
  } else if (respEst == RESP_LISTA) respLeque(c, a);
  else if (!(respEst == RESP_ERRO && respSalvosN)) respIndicador(c, a);   /* a Seda do painel ja passa por tras do cartao */
  if (pronto || g) {
    dkTitulo(34, 600, respCarta.titulo, NV_C_GLASS_FG, x, c.y + 232.0f, c.w - 52.0f, -1.25f, a);
    dkTexto(21, 500, senseMetaLarga(respCarta.meta, m, sizeof m), NV_C_GLASS_FG_88, x + 2.0f, c.y + 281.0f, c.w - 56.0f, a);
    if (respWhy) {
      const SenseBloco *ti = respBloco(SENSE_B_TITULOS);
      char mot[240];
      if (g && ti && ti->corpo[0]) snprintf(mot, sizeof mot, i18n("Você pediu “%s”."), ti->corpo);   /* as respostas dadas */
      else if (g && ti && ti->cabecalho[0]) snprintf(mot, sizeof mot, "%s", ti->cabecalho);
      else if (pronto && ti && respTit < ti->nTitulos && ti->titulos[respTit].motivo[0]) snprintf(mot, sizeof mot, "%s", ti->titulos[respTit].motivo);
      else if (pronto && respFrase[0]) snprintf(mot, sizeof mot, i18n("Você pediu “%s”."), respFrase);
      else snprintf(mot, sizeof mot, "%s", i18n("Sorteado entre os títulos que cabem neste filtro."));
      dkIcone("aj_sparkles", x + 2.0f, c.y + 324.0f, 22.0f, NV_C_GLASS_FG_88, a);
      dkBloco(21, 400, mot, NV_C_GLASS_FG_88, x + 36.0f, c.y + 323.0f, c.w - 96.0f, a, 2);
    } else dkBloco(21, 400, respCarta.sinopse, NV_C_GLASS_FG_88, x + 2.0f, c.y + 323.0f, c.w - 180.0f, a, 2);
    respAcoesTitulo(c, c.y + 418.0f, f, a);
    return;
  }
  { const char *t = "", *p = "";
    int prazo = !strcmp(respR.intencao, "prazo_servidor");
    switch (respEst) {
      case RESP_LISTA: {
        static char nm[160], g[96];
        const SenseBloco *ac = respBloco(SENSE_B_ACAO);
        int q = 0;
        respListaCat(&q);
        snprintf(nm, sizeof nm, "%s", ac && ac->acaoAlvo[0] ? ac->acaoAlvo : "Sense");
        if (q > 0) snprintf(g, sizeof g, "%d %s  \xc2\xb7  %s", q, i18n(q == 1 ? "título" : "títulos"), i18n("Guardada em Salvos"));
        else snprintf(g, sizeof g, "%s", i18n("Guardada em Salvos"));
        t = nm; p = g; break; }
      case RESP_LISTA_FALHA: t = i18n("A gravação falhou"); p = i18n("Os títulos continuam escolhidos. Tente de novo."); break;
      case RESP_LISTA_DESFEITA: t = i18n("Lista removida"); p = i18n("Os títulos que já estavam salvos continuam lá."); break;
      case RESP_PENSANDO: t = i18n("Procurando sugestões"); p = i18n("Vou verificar a duração e o seu histórico."); break;
      case RESP_FEITO: t = respCarta.titulo; p = i18n(respCarta.serie ? "A série foi adicionada à sua lista." : "O filme foi adicionado à sua lista."); break;
      case RESP_DESFEITO: t = respCarta.titulo; p = i18n("Você pode voltar à sugestão anterior."); break;
      case RESP_ERRO:
        t = i18n(prazo ? "O servidor não respondeu" : "O Sense não conseguiu responder agora");
        p = i18n(prazo ? "Após 5,5 s, também não encontrei uma opção local." : "Também não encontrei uma opção local."); break;
      default:
        t = respR.nBlocos && respR.blocos[0].tipo == SENSE_B_TEXTO && respR.blocos[0].cabecalho[0] ? respR.blocos[0].cabecalho : i18n("Nenhum título novo");
        p = respR.nBlocos && respR.blocos[0].corpo[0] ? respR.blocos[0].corpo : ""; break;
    }
    if (respEst != RESP_ERRO || !respSalvosN) {
    dkTitulo(34, 600, t, NV_C_GLASS_FG, x, c.y + 232.0f, c.w - (respEst == RESP_FEITO ? 142.0f : 52.0f), -1.25f, a);
    dkBloco(21, 400, p, NV_C_GLASS_FG_88, x + 2.0f, c.y + 283.0f, c.w - (respEst == RESP_FEITO ? 144.0f : 60.0f), a, 3); } }
  if (respEst == RESP_FEITO) {   /* o selo do Feito (b4bJ5z) */
    respSeloEm((GfxRect){ c.x + 606.0f, c.y + 240.0f, 64.0f, 64.0f }, ajustes_animacoes_reduzidas() ? 1.0f : anim_clamp((float)(SDL_GetTicks() - respT) / 340.0f - 0.47f, 0.0f, 1.0f), a);
  }
  n = respBotoes(b);
  if (respEst == RESP_ERRO && respSalvosN) {
    float bx = c.x;
    respPesos(f);
    for (int j = 0; j < respSalvosN; j++) {
      int i = senseOrdem(j, respSalvosN, respPeso);
      const SenseCarta *s = &respSalvos[i];
      float v = respPeso[i], tot = respPeso[0] + respPeso[1] + respPeso[2];
      GfxRect pr = { c.x + 242.0f * (float)i, c.y + 18.0f, 212.0f, 318.0f }, g = dkCartazFoco(pr, 16.0f, v, a);
      char hf[16], mf[96];
      time_t t1 = time(NULL) + (time_t)s->min * 60; struct tm tm1;
      if (spPont) ponteiro_alvo_faixa(pr.x, pr.y, pr.w, pr.h, senseClipTopo, SP_LISTA_BASE, ponteiroSenseFoco, NULL, 2, i);
      capaArteLarg(g, s->poster, 16.0f, pr.w, a);
      senseEscurece(g, 16.0f, tot - v, a);
      localtime_r(&t1, &tm1); strftime(hf, sizeof hf, "%H:%M", &tm1);
      snprintf(mf, sizeof mf, i18n("%d min, até %s"), s->min, hf);
      dkTexto(21, 600, s->titulo, NV_C_GLASS_FG, pr.x + 4.0f, c.y + 360.0f, 204.0f, a);
      dkTexto(19, 500, mf, NV_C_GLASS_FG_66, pr.x + 4.0f, c.y + 390.0f, 204.0f, a);
    }
    for (k = 0; k < n; k++) bx += respBotao(bx, c.y + 434.0f, i18n(b[k].rot), respSalvosN + k, respCol == respSalvosN + k ? f : 0.0f, a) + 12.0f;
    return;
  }
  for (k = 0; k < n; k++) {
    const char *rot = i18n(b[k].rot);
    if (k && x + 40.0f + dkLargura(22, 600, rot) > c.x + c.w - 26.0f) break;
    x += respBotao(x, c.y + 418.0f, rot, k, respCol == k ? f : 0.0f, a) + 14.0f;
  }
}
// ATALHOS do rodape: sofa, familia e gosto. `fio` = a linha acima deles.
static void senseAtalhos(float lx, float y, float w, int row, int fio, float a) {
  static const char *const IC[3] = { "aj_users", "aj_sparkles", "aj_sliders-horizontal" };
  const char *rot[3] = { i18n(FT_SENSE_SOFA_QUEM), i18n("Em família"), i18n(FT_SENSE_SEU_GOSTO) };
  float xs[3] = { lx, lx + 316.0f, lx + 541.0f };
  int c;
  if (fio) dkBranco((GfxRect){ lx, y - 15.0f, w, 1.0f }, 0.0f, 0x1D, a);
  for (c = 0; c < 3; c++) {
    float tw = dkLargura(20, 500, rot[c]), ix = c == 2 ? 6.0f : 4.0f, f = senseFocoCol(row, c, senseSofaCol), v = focoVisual(f);
    GfxRect r = { xs[c], y, ix + 30.0f + tw + 12.0f, 48.0f }, al;
    if (c == 2 && r.x + r.w > lx + w) r.x = lx + w - r.w;
    al = (GfxRect){ r.x - 8.0f, r.y, r.w + 8.0f, r.h };
    if (spPont) ponteiro_alvo_faixa(al.x, al.y, al.w, al.h, senseClipTopo, SP_LISTA_BASE, ponteiroSenseFoco, NULL, row, c);
    if (v > 0.001f) { dkSombraFoco(al, 24.0f, v * a); dkFundo(al, 24.0f, DK_BTN_FOCO, v * a); }
    dkIcone(IC[c], r.x + ix, r.y + 13.0f, 22.0f, NV_C_GLASS_FG_88, a * (1.0f - v));
    dkTexto(20, 500, rot[c], fio ? NV_C_GLASS_FG_88 : NV_C_GLASS_FG_66, r.x + ix + 30.0f, r.y + 12.0f, 0.0f, a * (1.0f - v));
    dkIcone(IC[c], r.x + ix, r.y + 13.0f, 22.0f, RESP_TINTA, a * v);
    dkTexto(20, 500, rot[c], RESP_TINTA, r.x + ix + 30.0f, r.y + 12.0f, 0.0f, a * v);
  }
}
#include "sensepecaui.inc"
static void desenhaSenseResp(float dx, float a) {
  float lx = SP_X + dx + 32.0f, w = SP_W - 64.0f, y0 = SP_Y - scrollY;
  char h[200], p[320];
  if (pcModo()) { desenhaSensePeca(dx, a); return; }
  gfx_recorte(SP_X + dx, senseClipTopo, SP_W, SP_LISTA_BASE - senseClipTopo);
  respManchete(h, sizeof h, p, sizeof p);
  senseCabecalho(lx, y0, w, h, p, a);
  senseLinhaCampo((GfxRect){ lx, y0 + respY(0), w, 64.0f }, a);
  senseLinhaFiltros(lx, y0 + respY(1), w, 1, a);
  respCartao((GfxRect){ lx, y0 + respY(2), w, 502.0f }, senseAnimFoco(2), a);
  senseAtalhos(lx, y0 + respY(3) + 9.0f, w, 3, 0, a);
  senseFim = SP_Y + 914.0f;
  gfx_sem_recorte();
}

// "Hoje", "Ontem", o dia da semana ou a data (D8-20).
static void senseQuando(char *d, size_t tam, long long quando) {
  static const char *const DIA[7] = { "Domingo", "Segunda", "Terça", "Quarta", "Quinta", "Sexta", "Sábado" };
  time_t q = (time_t)quando, n = time(NULL);
  struct tm a, b;
  int dias;
  d[0] = 0;
  if (!localtime_r(&q, &a) || !localtime_r(&n, &b)) return;
  a.tm_hour = b.tm_hour = 12; a.tm_min = b.tm_min = a.tm_sec = b.tm_sec = 0;
  dias = (int)((difftime(mktime(&b), mktime(&a)) + 43200.0) / 86400.0);
  if (dias <= 0) snprintf(d, tam, "%s", i18n("Hoje"));
  else if (dias == 1) snprintf(d, tam, "%s", i18n("Ontem"));
  else if (dias < 7) snprintf(d, tam, "%s", i18n(DIA[a.tm_wday]));
  else snprintf(d, tam, i18n("há %d dias"), dias);
}
// "POR QUE ESTE?" COM O FIO (D8-16): o que a pessoa ja viu, quem liga, e o titulo. O fio se
// acende em 1,15 s e cada peca chega quando ele passa por ela. A fita e a da Home
// (gfx_sense_fio); o caminho e o da prancha, em pixels do bloco de 696 x 300.
static void fioCub(float *o, int *n, const float *c, float ox, float oy, int q) {
  float x0 = o[(*n - 1) * 2], y0 = o[(*n - 1) * 2 + 1];
  for (int i = 1; i <= q && *n < GFX_FIO_MAX; i++) {
    float t = (float)i / (float)q, u = 1.0f - t, b = 3 * u * u * t, d = 3 * u * t * t, e = t * t * t, z = u * u * u;
    o[*n * 2] = z * x0 + b * (ox + c[0]) + d * (ox + c[2]) + e * (ox + c[4]);
    o[*n * 2 + 1] = z * y0 + b * (oy + c[1]) + d * (oy + c[3]) + e * (oy + c[5]);
    ++*n;
  }
}
static void fioCartaz(GfxRect r, const char *url, float raio, float k, float a) {
  float e = 0.86f + 0.14f * k;
  GfxRect g = { r.x + r.w * (1.0f - e) * 0.5f, r.y + r.h * (1.0f - e) * 0.5f, r.w * e, r.h * e };
  if (k <= 0.004f) return;
  gfx_sombra_caixa(g, raio, 0.0f, 10.0f, 26.0f, (unsigned)(80.0f * a * k));
  capaArteLarg(g, url, raio, r.w, a * k);
}
static void desenhaSenseFio(float dx, float a) {
  static const float C1[6] = { 140, 156, 150, 96, 176, 104 };
  static const float C2[5][6] = { { 318, 150, 326, 168, 340, 150 }, { 356, 128, 340, 88, 356, 60 }, { 372, 28, 424, 26, 440, 60 },
                                  { 456, 96, 420, 150, 452, 168 }, { 468, 176, 478, 172, 490, 172 } };
  static const float EM[4] = { 0.0f, 0.20f, 0.50f, 0.88f };
  static float o[GFX_FIO_MAX * 2];
  const SenseCarta *c = &senseCartas[0];
  float lx = SP_X + dx + 32.0f, y0 = SP_Y - scrollY, fy = y0 + 180.0f, w = SP_W - 64.0f, y;
  float t = (float)(SDL_GetTicks() - senseWhyT) / 1000.0f, p, q, ent[4];
  int red = ajustes_animacoes_reduzidas(), dois = senseFio.nEv > 1, n = 1, i, row = senseRowCont();
  char h[200], sub[160], fr[420];
  if (red) t = 9.0f;
  p = suave(t / 1.15f); q = suave((t - 1.15f) / 0.80f);
  for (i = 0; i < 4; i++) ent[i] = red ? 1.0f : suave((p - EM[i]) / 0.16f);
  gfx_recorte(SP_X + dx, senseClipTopo, SP_W, SP_LISTA_BASE - senseClipTopo);
  snprintf(h, sizeof h, i18n("Por que %s?"), c->titulo);
  if (senseFio.liga == FFIO_PESSOA) snprintf(sub, sizeof sub, i18n(dois ? "%s está nos três." : "%s está nos dois."), senseFio.quem);
  else snprintf(sub, sizeof sub, i18n("Em comum: %s."), senseFio.quem);
  senseCabecalho(lx, y0, w, h, sub, a);

  if (dois) { o[0] = lx + 100.0f; o[1] = fy + 126.0f; fioCub(o, &n, C1, lx, fy, 24); o[n * 2] = lx + 288.0f; o[n * 2 + 1] = fy + 116.0f; n++; }
  else { o[0] = lx + 280.0f; o[1] = fy + 114.0f; }
  for (i = 0; i < 5; i++) fioCub(o, &n, C2[i], lx, fy, 22);
  gfx_sense_fio(o, n, 1.6f, 4.0f, p, p < 1.0f ? p : q, p < 1.0f ? 0.95f : q < 1.0f ? 0.95f * sinf(3.14159f * q) : 0.0f, a);

  for (i = 0; i < 2; i++) {
    const FarolFioProva *e = &senseFio.ev[dois ? i : 0];
    GfxRect cr = { lx + (i ? 176.0f : 0.0f), fy + (i ? 20.0f : 46.0f), 112.0f, 168.0f };
    char nt[80];
    if (!i && !dois) continue;
    fioCartaz(cr, e->poster, 12.0f, ent[i], a);
    if (e->nota10 > 0) snprintf(nt, sizeof nt, i18n("Você deu nota %d"), e->nota10); else snprintf(nt, sizeof nt, "%s", i18n("Você assistiu"));
    dkTexto(18, 600, e->titulo, NV_C_GLASS_FG, cr.x, cr.y + 178.0f, 164.0f, a * ent[i]);
    dkTexto(17, 500, nt, NV_C_GLASS_FG_66, cr.x, cr.y + 202.0f, 164.0f, a * ent[i]);
  }
  { GfxRect d = { lx + 352.0f, fy + 44.0f, 92.0f, 92.0f };   /* quem liga: a foto, ou o simbolo do elo */
    GLuint tx = senseFio.foto[0] ? tex_obter_larg(senseFio.foto, 92) : 0;
    float k = ent[2], al = a * k;
    d = (GfxRect){ d.x + 46.0f * (1.0f - k) * 0.2f, d.y + 46.0f * (1.0f - k) * 0.2f, 92.0f * (0.8f + 0.2f * k), 92.0f * (0.8f + 0.2f * k) };
    if (tx) gfx_arte_cover(d, tx, tex_aspecto(senseFio.foto), d.h * 0.5f, 0, al);
    else {
      gfx_cor(d, 0.5f, GFX_TOK_RGB(NV_C_SENSE_SEM_FOTO), al);
      dkIcone(senseFio.liga == FFIO_PESSOA ? "aj_user-round" : senseFio.liga == FFIO_TEMA ? "aj_tag" : "aj_heart", d.x + d.w * 0.5f - 20.0f, d.y + d.h * 0.5f - 20.0f, 40.0f, NV_C_SENSE_ANOTADO, al);
    } }
  { GfxRect alvo = { lx + 486.0f, fy, 196.0f, 294.0f };      /* o titulo se acende quando o fio chega */
    fioCartaz(alvo, c->poster[0] ? c->poster : c->arte, 16.0f, 0.55f + 0.45f * ent[3], a);
    if (ent[3] < 0.999f) dkFundo(alvo, 16.0f, NV_C_DOCK_VEU, 0.45f * (1.0f - ent[3]) * a); }

  { const FarolFioProva *u = &senseFio.ev[senseFio.nEv - 1];
    if (dois && !senseFio.ev[0].terminou && !u->terminou) snprintf(fr, sizeof fr, i18n("Porque você gostou de %s e %s."), senseFio.ev[0].titulo, u->titulo);
    else snprintf(fr, sizeof fr, i18n(u->terminou ? "Porque você terminou %s." : "Porque você gostou de %s."), u->titulo); }
  y = fy + 324.0f;
  { float al = a * (red ? 1.0f : suave((t - 0.6f) / 0.26f)), alt = txt_bloco_corta_bruto(TXT_VOD_30B, fr, GFX_TOK_BYTES(NV_C_GLASS_FG), lx, y - DK_SOBE, w, 37.0f, GFX_TOK_A(NV_C_GLASS_FG) * al, 2);
    y += fmaxf(alt, 37.0f) + 12.0f;
    if (c->min > 0) {
      char hf[16], f[96];
      time_t t1 = time(NULL) + (time_t)c->min * 60; struct tm tm1;
      localtime_r(&t1, &tm1); strftime(hf, sizeof hf, "%H:%M", &tm1);
      snprintf(f, sizeof f, i18n("Termina às %s se começar agora"), hf);
      dkIcone("aj_clock-3", lx, y + 2.0f, 22.0f, NV_C_SENSE_ANOTADO, al);
      dkTexto(21, 500, f, NV_C_GLASS_FG_88, lx + 35.0f, y, w - 35.0f, al); y += 37.0f;
    }
    if (senseSalva(c)) {
      dkIcone("aj_bookmark", lx, y + 2.0f, 22.0f, NV_C_SENSE_ANOTADO, al);
      dkTexto(21, 500, i18n("Na sua lista"), NV_C_GLASS_FG_88, lx + 35.0f, y, w - 35.0f, al); y += 37.0f;
    } }
  { const char *rot[2] = { i18n("Assistir"), i18n("Voltar") };
    static const char *const ic[2] = { "aj_play", "aj_chevron-left" };
    y += 10.0f;
    acoesFaixa((GfxRect){ lx, y, w, 56.0f }, rot, ic, 2, 2, 0, foco == row, senseContCol, row, a);
    y += 56.0f; }
  senseFim = y + 6.0f + scrollY;   /* o botao em foco passa 2 px do proprio lugar */
  gfx_sem_recorte();
}
static void desenhaSense(float dx, float a, Uint32 agora) {
  float y = listaTopo() + SP_FOCO_AR - scrollY, base = listaBase();
  // Coluna da prancha: 32 das bordas, 696 de largura (MCmkG).
  float lx = SP_X + dx + 32.0f, wFull = SP_W - 64.0f;
  int row = 0, saude = senseChip == SPSENSE_CH_SAUDE, simples = senseSimples();
  if (respEst) { desenhaSenseResp(dx, a); return; }
  if (senseFioModo()) { desenhaSenseFio(dx, a); return; }

  // A aba Sense recorta mais alto: a saudacao mora acima do topo da lista.
  gfx_recorte(SP_X + dx, senseClipTopo, SP_W, base - senseClipTopo);

  // SAUDACAO E MOTIVO (D8-11..14): so afirma o que os dados garantem.
  { const ContaPerfil *pf = perfis_item_ativo();
    const char *mot = "";
    char s[160], vir[80] = "";
    if (pf && pf->nome[0]) snprintf(vir, sizeof vir, ", %s", pf->nome);
    senseSaudacaoNome(s, sizeof s);
    if (saude) {
      SenseSaudeSituacao st = sensesaude_situacao(senseSaude, senseSaudeN, rede_saude_offline(), NULL);
      mot = i18n(st == SENSE_SAUDE_SIT_TUDO_CERTO ? "Seus serviços respondem bem." : "Veja como estão seus serviços.");
    } else if (simples) mot = i18n(senseCartasN == 3 ? "Três ideias para agora." : senseCartasN > 0 ? "Uma sugestão do Sense para agora." : "Escolha um destes filtros.");
    else switch (senseFmt) {
      case SFMT_DESTAQUE: mot = i18n(senseCartas[0].serie && senseChip == SPSENSE_CH_CURTO ? "Que tal um episódio curto hoje?" : "Uma sugestão do Sense para agora."); break;
      case SFMT_DUPLA:    snprintf(s, sizeof s, "%s%s?", i18n("Qual dos dois"), vir); mot = i18n("Dois filmes que você salvou, do mesmo gênero."); break;
      case SFMT_CLIMAS:   snprintf(s, sizeof s, "%s%s?", i18n("Qual é o clima"), vir); mot = i18n("Três sugestões dos seus gêneros favoritos."); break;
      case SFMT_RETOMAR:  { char fim[84]; snprintf(fim, sizeof fim, "%s?", vir);
                            snprintf(s, sizeof s, i18n("Tem %d minutos%s"), (senseacao_janela_segundos() + 59) / 60, fim); }
        mot = i18n("Dá tempo de terminar um destes episódios."); break;
      default:            snprintf(s, sizeof s, "%s", i18n("O que combina com hoje?")); mot = i18n("Escolha um destes filtros."); break;
    }
    if (senseRecModo()) mot = i18n("Repita um dos seus últimos pedidos.");
    else if (senseRecusa) { snprintf(s, sizeof s, "%s", i18n("O que não combinou?")); mot = i18n("Uma tecla e eu troco o filme."); }
    senseCabecalho(lx, SP_Y - scrollY, wFull, s, mot, a); }

  { float ry = y + senseAntes(0);
    if (ry + 64.0f >= senseClipTopo && ry <= SP_LISTA_BASE) senseLinhaCampo((GfxRect){ lx, ry, wFull, 64.0f }, a);
    y = senseDesenharNota(lx, ry + 64.0f, wFull, a); }

  if (senseRecModo()) {   /* D8-20: os ultimos pedidos, na lista da Dock */
    for (row = 1; row <= senseRecN; row++) {
      GfxRect r = { lx, y + senseAntes(row), wFull, 62.0f };
      char q[48];
      if (spPont) ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, senseClipTopo, SP_LISTA_BASE, ponteiroSenseFoco, NULL, row, 0);
      senseQuando(q, sizeof q, senseRecP[row - 1].quando);
      linhaArma(row);
      superficieItem(r, 18.0f / r.h, focoDaLinha(row), a);
      dkIcone("aj_history", r.x + 20.0f, r.y + 20.0f, 22.0f, NV_C_GLASS_FG_66, a);
      { float qw = dkLargura(19, 500, q);
        dkTextoEm(22, 600, senseRecP[row - 1].frase, NV_C_GLASS_FG, r.x + 57.0f, r.y, r.h, wFull - 57.0f - qw - 44.0f, a);
        dkTextoEm(19, 500, q, NV_C_GLASS_FG_66, r.x + wFull - 20.0f - qw, r.y, r.h, 0.0f, a); }
      linhaSolta();
      y = r.y + r.h;
    }
    senseFim = y + scrollY;
    gfx_sem_recorte();
    return;
  }

  if (!saude && SENSE_AVISO()) {
    int rA = senseRowAviso();
    float ryA = y + senseAntes(rA);
    GfxRect cr = { lx, ryA, wFull, senseAltLinha(rA) };
    if (spPont) ponteiro_alvo_faixa(cr.x, cr.y, cr.w, cr.h, senseClipTopo, SP_LISTA_BASE, ponteiroSenseFoco, NULL, rA, 0);
    senseDesenharAviso(cr, rA, a);
    y = ryA + cr.h;
  }
  if (!saude && sensePrecisaCalibrar()) {
    int rC = senseRowCal();
    float ryC = y + senseAntes(rC);
    senseDesenharCalibrar((GfxRect){ lx, ryC, wFull, SPSENSE_CALIBRAR_H }, rC, a);
    y = ryC + SPSENSE_CALIBRAR_H;
  }

  { int rCh = senseRowChips();
    float ry = y + senseAntes(rCh);
    senseLinhaFiltros(lx, ry, wFull, rCh, a);
    y = ry + SENSE_FILTROS_H; }

  if (!saude && senseNotaVale()) {   /* D8-22: o que ficou anotado, com volta */
    int rN = senseRowNota();
    GfxRect n = { lx, y + senseAntes(rN), wFull, 60.0f };
    float e = ajustes_animacoes_reduzidas() ? 1.0f : anim_suave(fminf(1.0f, (SENSE_NOTA_MS - senseNotaMs) / 220.0f)), fN = anim_clamp(senseAnimFoco(rN), 0, 1);
    if (spPont) ponteiro_alvo_faixa(n.x, n.y, n.w, n.h, senseClipTopo, SP_LISTA_BASE, ponteiroSenseFoco, NULL, rN, 0);
    dkFundo(n, 30.0f, NV_C_DOCK_NOTA, a * e);
    dkIcone("aj_check", n.x + 22.0f, n.y + 19.5f, 21.0f, NV_C_SENSE_ANOTADO, a * e);
    dkTextoEm(21, 600, senseNotaTxt, NV_C_GLASS_FG, n.x + 56.0f, n.y, n.h, wFull - 270.0f, a * e);
    dp_acao(n.x + n.w - 6.0f, n.y + 30.0f, "aj_undo-2", i18n("Desfazer"), 1.0f, senseNotaMs / SENSE_NOTA_MS, 0.0f, a * e * fN);
    if (fN < 0.999f) {   /* em repouso, vidro com o nome */
      float lw = dkLargura(21, 600, i18n("Desfazer"));
      GfxRect b = { n.x + n.w - 6.0f - 66.0f - lw, n.y + 6.0f, 66.0f + lw, 48.0f };
      dkFundo(b, 24.0f, DK_VIDRO, a * e * (1.0f - fN));
      gfx_arco((GfxRect){ b.x + 14.0f, b.y + 14.0f, 20.0f, 20.0f }, 3.0f, 0.0f, senseNotaMs / SENSE_NOTA_MS, 1, 1, 1, 0.9f * a * e * (1.0f - fN));
      dkTextoEm(21, 600, i18n("Desfazer"), NV_C_GLASS_FG, b.x + 44.0f, b.y, b.h, 0.0f, a * e * (1.0f - fN));
    }
    y = n.y + n.h;
  }

  row = saude ? 2 : senseIniCont();
  if (saude) {
    // SAUDE DA TV (D8-05/06): resumo, servicos com problema, os que estao em dia
    // e o que o Sense mudou. So as acoes recebem foco.
    if (senseSaudeRowsN <= 0) reconstruirSenseSaude();
    for (; row < senseSaudeRowsN; row++) {
      const SpSenseRow *sr = &senseSaudeRows[row];
      GfxRect r = { lx, y + senseAntes(row), wFull, sr->h };
      y = r.y + r.h;
      if (y < senseClipTopo || r.y > SP_LISTA_BASE) continue;
      if (sr->tipo == SPSR_RESUMO) senseResumoSaude(r, row, a);
      else if (sr->tipo == SPSR_SERVICO) senseLinhaServico(r, row, &senseSaude[sr->servIdx], a);
      else if (sr->tipo == SPSR_TABELA || sr->tipo == SPSR_OUTROS) senseTabelaServicos(r, sr->tipo == SPSR_TABELA, a);
      else if (sr->tipo == SPSR_MUDOU) senseMudou(r, row, a);
    }
  } else {
    // CONTEUDO: um dos formatos da composicao. O cartao em foco cresce com a sombra
    // neutra, como todo cartaz do app; os outros baixam.
    if (senseCartasN > 0) {
      float ry = y + senseAntes(row), aAntes = a, pesos[3], total;
      int emRow = foco == row, reduzido = ajustes_animacoes_reduzidas(), k;
      char m2[160];
      // Nova selecao: as cartas dissolvem em 200 ms (reduzido: direto). Dentro de uma
      // troca de corpo a fusao ja e a dela.
      if (!reduzido && trocaT >= 1.0f && agora - senseTrocaT < 200u) {
        float u = (float)(agora - senseTrocaT) / 200.0f;
        a *= u * u * (3.0f - 2.0f * u);
      }
      sense_pesos(&movimentoCartas, emRow ? senseContCol : -1, agora, reduzido, pesos);
      total = pesos[0] + pesos[1] + pesos[2];
      if (senseFmt == SFMT_NEUTRO) {   /* D1-02: o cartao do filtro */
        GfxRect cr = { lx, ry, wFull, 411.0f };
        dkBranco(cr, 24.0f, 0x07, a);
        dkAroBranco(cr, 24.0f, 0x13, a);
        for (int j = 0; j < senseCartasN; j++) {
          k = senseOrdem(j, senseCartasN, pesos);
          const SenseCarta *c = &senseCartas[k];
          GfxRect pr = { lx + 24.0f + 226.0f * (float)k, ry + 24.0f, 196.0f, 294.0f };
          float v = pesos[k];
          if (spPont) ponteiro_alvo_faixa(pr.x, pr.y, pr.w, pr.h, senseClipTopo, SP_LISTA_BASE, ponteiroSenseFoco, NULL, row, k);
          { GfxRect g = dkCartazFoco(pr, 14.0f, v, a); capaArteLarg(g, c->poster, 14.0f, pr.w, a); senseEscurece(g, 14.0f, total - v, a); }
          pr.y += dkCartazDesce(pr.h, v);
          dkTexto(21, 600, c->titulo, NV_C_TEXT_PRIMARY, pr.x, pr.y + 304.0f, pr.w, a);
          if (c->min > 0) {
            char g[64];
            snprintf(g, sizeof g, "%s", c->genero);
            if (g[0] >= 'A' && g[0] <= 'Z' && g[1] >= 'a') g[0] = (char)(g[0] + 32);
            snprintf(m2, sizeof m2, i18n("%d min"), c->min);
            juntar(m2, sizeof m2, g);
            { char *sp = strrchr(m2, ' ');   /* "ficção científica" nao cabe: fica "ficção" */
              if (sp && strchr(g, ' ') && dkLargura(20, 500, m2) > pr.w) *sp = 0; }
          } else snprintf(m2, sizeof m2, "%s", c->meta);
          dkTexto(20, 500, m2, NV_C_GLASS_FG_66, pr.x, pr.y + 339.0f, pr.w, a);
        }
      } else if (senseFmt == SFMT_DESTAQUE)
        senseDestaque((GfxRect){ lx, ry, wFull, 436.0f }, &senseCartas[0], pesos, emRow || total > .001f, row, agora, a);
      else if (senseFmt == SFMT_DUPLA) {   /* D8-12 */
        for (int j = 0; j < senseCartasN && j < 2; j++) {
          k = senseOrdem(j, senseCartasN < 2 ? senseCartasN : 2, pesos);
          const SenseCarta *c = &senseCartas[k];
          GfxRect r = { lx + (float)k * 355.0f, ry, 341.0f, 434.0f };
          const float pos[3] = { 0.0f, 0.55f, 1.0f };
          const unsigned cor[3] = { NV_C_HOME21_C_09112100, NV_C_HOME21_C_060B1440, NV_C_HOME21_C_070A10FD };
          float v = pesos[k], tw = dkLargura(20, 600, i18n(c->clima));
          int duas = dkLargura(25, 600, c->titulo) > 297.0f;
          if (spPont) ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, senseClipTopo, SP_LISTA_BASE, ponteiroSenseFoco, NULL, row, k);
          r = dkCartazFoco(r, 26.0f, v, a);
          capaArteLarg(r, c->poster[0] ? c->poster : c->arte, 26.0f, 341.0f, a);
          dkDegrade(r, 26.0f, 0, 3, pos, cor, a);
          dkFundo((GfxRect){ r.x + 14.0f, r.y + 14.0f, tw + 32.0f, 32.0f }, 16.0f, NV_C_GLASS_MODAL, a);
          dkTexto(20, 600, i18n(c->clima), NV_C_GLASS_FG, r.x + 29.0f, r.y + 20.0f, r.w - 60.0f, a);
          dkBloco(25, 600, c->titulo, NV_C_GLASS_FG, r.x + 18.0f, r.y + r.h - (duas ? 114.0f : 85.0f), 297.0f, a, 2);
          dkTexto(20, 500, senseMetaLarga(c->meta, m2, sizeof m2), NV_C_GLASS_FG_88, r.x + 18.0f, r.y + r.h - 44.0f, r.w - 36.0f, a);
          senseEscurece(r, 26.0f, total - v, a);
        }
      } else if (senseFmt == SFMT_RETOMAR) {   /* D8-13 */
        for (k = 0; k < senseCartasN && k < 2; k++) {
          const SenseCarta *c = &senseCartas[k];
          GfxRect r = { lx, ry + (float)k * 224.0f, wFull, 210.0f }, pb;
          float v = pesos[k];
          if (spPont) ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, senseClipTopo, SP_LISTA_BASE, ponteiroSenseFoco, NULL, row, k);
          dkBranco(r, 24.0f, 0x0B, a * (1.0f - v));
          senseFocoLinha(r, 24.0f, v, a);   /* e uma linha: a superficie clara de sempre */
          capaArte((GfxRect){ r.x, r.y, 237.0f, r.h }, c->arte[0] ? c->arte : c->poster, 16.0f, a);
          dkTexto(27, 600, c->titulo, NV_C_GLASS_FG, r.x + 258.0f, r.y + 49.0f, 360.0f, a);
          dkTexto(21, 500, c->meta, NV_C_GLASS_FG_88, r.x + 259.0f, r.y + 92.0f, 360.0f, a);
          { GfxRect tr = { r.x + 259.0f, r.y + 138.0f, 347.0f, 6.0f };
            dkBranco(tr, 3.0f, 0x25, a);
            dkFundo((GfxRect){ tr.x, tr.y, tr.w * (float)c->prog / 100.0f, tr.h }, 3.0f, dkPapel > 0.5f ? DP_TINTA(255) : NV_C_GLASS_FG, a); }
          pb = (GfxRect){ r.x + 625.0f, r.y + 80.0f, 48.0f, 48.0f };
          dkBranco(pb, 24.0f, 0x15, a);
          dkIcone("aj_play", pb.x + 14.0f, pb.y + 14.0f, 20.0f, NV_C_GLASS_FG, a);
          dkPapel = 0.0f;
          senseEscurece(r, 24.0f, total - v, a);
        }
      } else if (senseFmt == SFMT_CLIMAS) {   /* D8-14 */
        for (int j = 0; j < senseCartasN && j < 3; j++) {
          k = senseOrdem(j, senseCartasN, pesos);
          const SenseCarta *c = &senseCartas[k];
          GfxRect r = { lx + (float)k * 236.0f, ry, 224.0f, 386.0f };
          const float pos[3] = { 0.0f, 0.65f, 1.0f };
          const unsigned cor[3] = { NV_C_HOME21_C_09112100, NV_C_HOME21_C_060B142B, NV_C_HOME21_C_050914F9 };
          float v = pesos[k];
          if (spPont) ponteiro_alvo_faixa(r.x, r.y, r.w, r.h + 40.0f, senseClipTopo, SP_LISTA_BASE, ponteiroSenseFoco, NULL, row, k);
          r = dkCartazFoco(r, 22.0f, v, a);
          capaArteLarg(r, c->poster[0] ? c->poster : c->arte, 22.0f, 224.0f, a);
          dkDegrade(r, 22.0f, 0, 3, pos, cor, a);
          dkTexto(25, 600, i18n(c->clima), NV_C_GLASS_FG, r.x + 14.0f, r.y + r.h - 53.0f, r.w - 28.0f, a);
          senseEscurece(r, 22.0f, total - v, a);
          dkTexto(20, 500, c->titulo, NV_C_GLASS_FG, lx + (float)k * 236.0f + 2.0f, ry + 403.0f + dkCartazDesce(386.0f, v), 220.0f, a);
        }
      }
      y = ry + senseAltLinha(row);
      row++;
      a = aAntes;
    }

    if (senseRowAcoes() >= 0) {
      // ACOES: Outra sugestao em pilula; Comparar e Ver mais so com icone e texto.
      { float ry = y + senseAntes(row), bx = lx;
        int t[3], n = senseAcoes(t), c;
        for (c = 0; c < n; c++) {
          int outra = t[c] == SACAO_OUTRA;
          const char *rot = i18n(outra ? "Outra sugestão" : t[c] == SACAO_CMP ? (senseCartasN == 2 ? "Comparar os dois" : "Comparar os três") : FT_SENSE_VER_MAIS);
          const char *ic = outra ? "aj_refresh-cw" : t[c] == SACAO_CMP ? "aj_scale" : "aj_compass";
          float pad = outra ? 18.0f : 2.0f, f = senseFocoCol(row, c, senseFootCol);
          GfxRect br = { bx, ry, pad * 2.0f + 32.0f + dkLargura(21, 600, rot), 46.0f };
          GfxRect al = outra ? br : (GfxRect){ br.x - 12.0f, br.y, br.w + 24.0f, br.h };
          if (spPont) ponteiro_alvo_faixa(al.x, al.y, al.w, al.h, senseClipTopo, SP_LISTA_BASE, ponteiroSenseFoco, NULL, row, c);
          float v = focoVisual(f);
          if (outra) { dkFundo(br, 23.0f, DK_VIDRO, a * (1.0f - v)); dkFio(br, 23.0f, a * (1.0f - v)); }
          if (v > 0.001f) { dkSombraFoco(al, 23.0f, v * a); dkFocoSeg(al, 23.0f, v, a); }
          dkIcone(ic, br.x + pad, br.y + 12.0f, 22.0f, NV_C_GLASS_FG_88, a * (1.0f - v));
          dkTexto(21, 600, rot, NV_C_GLASS_FG, br.x + pad + 32.0f, br.y + 11.0f, 0.0f, a * (1.0f - v));
          dkIcone(ic, br.x + pad, br.y + 12.0f, 22.0f, RESP_TINTA, a * v);
          dkTexto(21, 600, rot, RESP_TINTA, br.x + pad + 32.0f, br.y + 11.0f, 0.0f, a * v);
          bx += br.w + 24.0f;
        }
        y = ry + 46.0f;
        row++; }
      { float ry = y + senseAntes(row);
        senseAtalhos(lx, ry + 15.0f, wFull, row, 1, a);
        y = ry + senseAltLinha(row);
        row++; }
    }
  }

  senseFim = y + scrollY;
  gfx_sem_recorte();
  if (saude && senseFim > base + 1.0f) {   /* D8-05: a barra de rolagem na margem */
    GfxRect tr = { SP_X + dx + 742.0f, SP_Y + 104.0f, 4.0f, base - SP_Y - 104.0f };
    float tot = senseFim - tr.y, h = fmaxf(48.0f, tr.h * tr.h / tot), max = tot - tr.h;
    dkFundo(tr, 2.0f, NV_C_GLASS_CHIP, a);
    dkFundo((GfxRect){ tr.x, tr.y + (tr.h - h) * anim_clamp(max > 0.0f ? scrollY / max : 0.0f, 0.0f, 1.0f), 4.0f, h }, 2.0f, DK_COR(0xBF, 0xCE, 0xFF, 0x60), a);
  }
}

static void spDesenhaFadeInferior(float xp, float base, float ph, float a, int vid, int usaBlur) {
  float topo = listaTopo();
  float maxAlt = base - topo;
  float sobra = topo + SP_FOCO_AR - scrollY + conteudoAltura() - base;
  if (aba == SP_ABA_AGENDA && !editando) sobra = spFim - (agMes ? agMesRol : scrollY) - base;
  if (aba == SP_ABA_SENSE && !editando && senseFioModo()) return;   /* a pagina do fio cabe inteira */
  if (morfOn || sobra <= 1.0f || a <= 0.002f || maxAlt <= 1.0f) return;
  float alt = 44.0f;
  if (alt > maxAlt) alt = maxAlt;
  float k = anim_clamp(sobra / 8.0f, 0.0f, 1.0f) * a;
  // A cor da base do painel em cada material: o fim do degrade no Solido e o
  // $glass-modal no Vidro.
  unsigned tok = vid ? NV_C_GLASS_MODAL : NV_C_HOME21_C_0F1012;
  unsigned rgb = tok & (~0u << 8);
  const float stops[] = { 0.0f, 0.35f, 0.75f, 0.96f };
  unsigned a1 = (unsigned)(0.35f * k * 255.0f + 0.5f);
  unsigned a2 = (unsigned)(0.75f * k * 255.0f + 0.5f);
  unsigned a3 = (unsigned)(1.00f * k * 255.0f + 0.5f);
  if (a1 > 255u) a1 = 255u;
  if (a2 > 255u) a2 = 255u;
  if (a3 > 255u) a3 = 255u;
  const unsigned cores[] = { rgb, rgb | a1, rgb | a2, rgb | a3 };
  gfx_recorte(SP_X + xp, topo, SP_W, maxAlt);
  gfx_degrade((GfxRect){ SP_X + xp + 6.0f, base - alt, SP_W - 12.0f, alt + 1.0f },
              0.0f, 0, 4, stops, cores);
  gfx_sem_recorte();
  if (vid && usaBlur) {
    float folga = (SP_Y + ph - 6.0f) - base;
    if (folga > 10.0f) folga = 10.0f;
    if (folga > 1.0f) {
      const float fpos[] = { 0.0f, 1.0f };
      const unsigned fcor[] = { rgb | a3, rgb };
      gfx_recorte(SP_X + xp, base, SP_W, folga);
      gfx_degrade((GfxRect){ SP_X + xp + 6.0f, base, SP_W - 12.0f, folga },
                  0.0f, 0, 2, fpos, fcor);
      gfx_sem_recorte();
    }
  }
}

// Fluxo 07. O véu horizontal preserva a cena no lado livre. Só o painel
// recebe o desfoque do material de vidro.
static void amigosVeu(float a) {
  static const float pos[] = {0, 1};
  unsigned fundo = NV_C_BG & ~255u;
  unsigned cores[] = {fundo | (unsigned)(.50f * 255.f * a + .5f),
                      fundo | (unsigned)(.80f * 255.f * a + .5f)};
  ESCALA_REAL_INI();
  gfx_degrade((GfxRect){0, 0, NV_LAYOUT_REAL_W, NV_LAYOUT_REAL_H}, 0, 1, 2, pos, cores);
  ESCALA_REAL_FIM();
}

static void amigosFolha(GfxRect r, float raio, float a) {
  if (!gfx_efeitos_minimos())
    gfx_sombra_caixa(r, raio * r.h, 0, NV_SP_BLOCKS, SP_AM_PAD * 2,
                     (unsigned)(GFX_TOK_A(NV_C_BIBLIO_DEPTH) * a * 255.f));
  if (ajustes_vidro()) {
    int semAro = gfx_vidro_sem_aro;
    gfx_vidro_sem_aro = 1;
    gfx_vidro_material(r, raio, GFX_VIDRO_DENS_MODAL, a);
    gfx_vidro_sem_aro = semAro;
    // A receita modal da TV já escurece a cena. O restante da tinta
    // de $glass-modal mantém o contraste das legendas sobre arte clara.
    gfx_cor(r, raio, GFX_TOK_RGB(NV_C_GLASS_MODAL), GFX_TOK_A(NV_C_GLASS_MODAL) * .65f * a);
  } else {
    gfx_cor(r, raio, GFX_TOK_RGB(NV_C_GLASS_SOLID), a);
  }
}

static float amigosTexto(TxtEstilo papel, const char *texto, float x, float cy,
                         float w, unsigned cor, float a) {
  TxtLinha l = txt_linha_corta_bruta(papel, texto, GFX_TOK_BYTES(cor), 255, w);
  txt_desenhar_alpha(l, x, cy - l.h * .5f, GFX_TOK_A(cor) * a);
  return l.w;
}

static void amigosPergunta(float x, float y, float a) {
  char passo[64];
  snprintf(passo, sizeof passo, i18n("Passo %d de %d"), 2, 2);
  amigosTexto(NV_PE_FONTE(CAPTION), passo, x, y + SP_AM_LEGENDA * .5f, SP_LINHA_W, NV_C_GLASS_FG_66, a);
  y += SP_AM_LEGENDA + NV_SP_BLOCKS;
  amigosTexto(NV_PE_FONTE(TITLE), i18n("Quem vê o que você assiste?"), x, y + SP_AM_TITULO * .5f,
              SP_LINHA_W, NV_C_GLASS_FG, a);
  y += SP_AM_TITULO + NV_SP_BLOCKS;
  amigosAjudaAlcance(x, y, a);
}

static void amigosInterruptor(float x, float cy, float a) {
  const float pad = NV_SP_ICON_LABEL, h = SP_AM_PAD, d = h - 2 * pad;
  float lig = anim_clamp(animSw, 0.f, 1.f), cr, cg, cb;
  GfxRect trilho = {x, cy - h * .5f, 2 * d + pad, h};
  ajustes_acento(&cr, &cg, &cb);
  if (lig < 1.f)
    gfx_cor(trilho, NV_RAIO_PILL, GFX_TOK_RGB(NV_C_GLASS_FG_32), GFX_TOK_A(NV_C_GLASS_FG_32) * a);
  gfx_cor(trilho, NV_RAIO_PILL, cr, cg, cb, lig * a);
  GfxRect bola = {x + pad + (trilho.w - d - 2 * pad) * lig, trilho.y + pad, d, d};
  gfx_cor(bola, NV_RAIO_PILL, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), a);
}

static void amigosConcluir(int i, float dx, float y, float f, float a) {
  const char *texto = i18n("Concluir");
  float w = fminf(SP_LINHA_W, pessoas_botao_largura(texto, "aj_check", f));
  GfxRect r = {SP_X + dx + SP_AM_PAD, y, w, NV_PESSOAS_CONTROLE_H};
  if (spPont) ponteiro_alvo_faixa(r.x, y, w, r.h, listaTopo(), listaBase(), ponteiroLinhaAba, NULL, i, 0);
  pessoas_botao(r, texto, "aj_check", f, a);
}

static int amigosLinha(int i, float dx, float y, float a) {
  const char *rotulo, *sub = NULL, *icone = NULL;
  const RecContato *contato = NULL;
  const SvAmigo *am = NULL;
  const float ic = NV_TXT_NUM_SIZE;
  float f = focoVisual(i < SP_MAX ? animFoco[i] : 0.f);
  int tipo = social[i].tipo, idx = social[i].idx;
  GfxRect r = {SP_X + dx + SP_AM_PAD, y, SP_LINHA_W, SPS_H_ACAO};
  float cy = y + r.h * .5f, x = r.x + NV_SP_BLOCKS, fim = r.x + r.w - NV_SP_BLOCKS;
  char buf[320];
  switch (tipo) {
    case SPS_ALC_OK: amigosConcluir(i, dx, y, f, a); return 1;
    case SPS_ALC_0:
      rotulo = i18n("Ninguém"); sub = i18n("Só você vê"); icone = "aj_lock"; break;
    case SPS_ALC_1:
      rotulo = i18n("Amigos"); sub = i18n("Recomendado"); icone = "aj_users"; break;
    case SPS_ALC_2:
      rotulo = i18n("Amigos de amigos"); icone = "aj_globe"; break;
    case SPS_GRUPO_ESCOLHER:
      rotulo = i18n("Escolher em grupo");
      sub = i18n("Noite em Grupo com quem está na sala"); icone = "aj_users"; break;
    case SPS_ENCONTRAR:
      rotulo = i18n("Adicionar pessoas"); icone = "aj_user-plus"; break;
    case SPS_NOME: {
      const ContaPerfil *pf = perfis_item_ativo();
      const char *nome = recomenda_meu_nome();
      int nivel = recomenda_alcance();
      const char *alcance = nivel == REC_ALCANCE_AMIGOS2 ? i18n("Amigos de amigos") :
                            nivel == REC_ALCANCE_AMIGOS ? i18n("Amigos") : i18n("Ninguém");
      if (!nome[0]) nome = pf && pf->nome[0] ? pf->nome : i18n("Nome do perfil");
      snprintf(buf, sizeof buf, "%s · %s", nome, alcance);
      rotulo = i18n("Como você aparece"); sub = buf; icone = "aj_eye"; break;
    }
    case SPS_APARECER:
      rotulo = i18n("Aparecer para outras pessoas"); icone = "aj_globe"; break;
    case SPS_AMIGO: {
      if (idx < 0 || idx >= nCtts || cttCadeia[idx]) return 0;
      contato = &ctts[idx];
      rotulo = contato->nome;
      am = cttSv[idx] >= 0 ? socialvis_amigo(cttSv[idx]) : NULL;
      if (am && am->nTit > 0) {
        const SvEvento *ev = &am->tit[0];
        long long dias = ((long long)time(NULL) - ev->quando) / 86400;
        if (am->agora) snprintf(buf, sizeof buf, i18n("assistindo %s"), ev->titulo);
        else if (dias >= 7 && dias < 14) snprintf(buf, sizeof buf, "%s", i18n("há 1 semana"));
        else socialvis_quando(ev->quando, buf, sizeof buf);
        sub = buf;
      } else sub = i18n("Ainda sem atividade");
      break;
    }
    default: return 0;
  }
  if (spPont) ponteiro_alvo_faixa(r.x, y, r.w, r.h, listaTopo(), listaBase(), ponteiroLinhaAba, NULL, i, 0);
  if (f > .001f && !gfx_foco_placa(r, NV_R_TILE / r.h, f, a)) {
    unsigned cor = ajustes_vidro() ? NV_C_GLASS_ROW_FOCUS : NV_C_SOLID_ROW_FOCUS;
    if (!gfx_efeitos_minimos())
      gfx_sombra_caixa(r, NV_R_TILE, 0, NV_SP_BUTTONS, SP_AM_PAD, (unsigned)(a * f * 64.f));
    gfx_cor(r, NV_R_TILE / r.h, GFX_TOK_RGB(cor), GFX_TOK_A(cor) * f * a);
  }
  if (tipo == SPS_APARECER) {
    fim -= 2 * NV_SP_BLOCKS + NV_SP_ICON_LABEL;
    amigosInterruptor(fim, cy, a);
    fim -= NV_SP_ITEMS;
  } else if (tipo >= SPS_ALC_0 && tipo <= SPS_ALC_2 && alcProposto == tipo - SPS_ALC_0) {
    float cr, cg, cb;
    ajustes_acento_marca(&cr, &cg, &cb);
    gfx_icone((GfxRect){fim - ic, cy - ic * .5f, ic, ic}, "aj_check", cr, cg, cb, a);
    fim -= ic + NV_SP_ITEMS;
  }
  unsigned tinta = tintaEntre(NV_C_GLASS_FG_88, NV_C_GLASS_FG, f);
  if (contato) {
    static const unsigned cores[] = {NV_C_PROFILE_2, NV_C_PROFILE_3, NV_C_PROFILE_4, NV_C_PROFILE_5, NV_C_PROFILE_6};
    const char *url = am && am->avatar[0] ? am->avatar : contato->avatar;
    const float d = NV_SP_TV_SAFE;
    pessoas_avatar((GfxRect){x, cy - d * .5f, d, d}, url, rotulo,
                   cores[idx % (sizeof cores / sizeof cores[0])], NV_PE_FONTE(MIN), a);
    x += d + NV_SP_ITEMS;
  } else {
    gfx_icone((GfxRect){x, cy - ic * .5f, ic, ic}, icone, GFX_TOK_RGB(tinta), GFX_TOK_A(tinta) * a);
    x += ic + NV_SP_ITEMS;
  }
  float nomeY = sub ? cy - (SP_AM_LEGENDA + NV_SP_ICON_LABEL) * .5f : cy;
  float nomeW = amigosTexto(NV_PE_FONTE(BODY_L), rotulo, x, nomeY, fim - x, tinta, a);
  if (contato) {
    float selo = rec_selo_pessoa_largura(contato->selo);
    if (selo > 0 && x + nomeW + NV_SP_BUTTONS + selo <= fim)
      rec_selo_pessoa(x + nomeW + NV_SP_BUTTONS, nomeY - BADGE_H * .5f, contato->selo, a);
  }
  if (sub) amigosTexto(NV_PE_FONTE(CAPTION), sub, x, cy + (NV_TXT_BODY_L_SIZE * .5f + NV_SP_ICON_LABEL),
                       fim - x, NV_C_GLASS_FG_66, a);
  return 1;
}

static void painelSolido(GfxRect p, float raioPx, float a) {
  // A prancha gira o degrade de baixo para cima: a parada 0 e a BASE.
  const float pos[3] = { 0.0f, 0.22f, 1.0f };
  unsigned al = (unsigned)(255.0f * anim_clamp(a, 0.0f, 1.0f));
  const unsigned cor[3] = { (NV_C_HOME21_C_1A1B1F & 0xFFFFFF00u) | al, (NV_C_HOME21_C_131417 & 0xFFFFFF00u) | al,
                            (NV_C_HOME21_C_0F1012 & 0xFFFFFF00u) | al };
  gfx_degrade(p, raioPx, 0, 3, pos, cor);
}
static void desenharCorpo(float xp, float x, float a, Uint32 agora);
// O retangulo que o painel cobre por inteiro. O Vidro so e opaco com o desfoque; so com o
// buffer em 1x ou 2x as faixas encostam sem sobra nem falta.
static GfxRect formaMorf(float *raioPx) {
  GfxRect o = (morfSense || aberto || !destinoOk) ? origem : destino, f;
  float e = entradaP < 0.0f ? 0.0f : entradaP, rIni = o.h * 0.5f;
  f.x = o.x + (SP_X - o.x) * e;  f.y = o.y + (SP_Y - o.y) * e;
  f.w = o.w + (SP_W - o.w) * e;  f.h = o.h + (spAltura() - o.h) * e;
  *raioPx = rIni + ((painelAmigos() ? NV_R_ISLAND : SP_RAIO) - rIni) * (e > 1.0f ? 1.0f : e);
  return f;
}
static float formaAlfa(void) { return entrada > 0.08f || (pilPensa && !aberto) ? 1.0f : entrada / 0.08f; }
static int folhaServe(void);
static int painelMiolo(GfxRect *m, int vid, int temBlur) {
  float esc = gfx_px_por_unidade(), rec = ceilf(SP_RAIO * 0.3f) + 2.0f;
  memset(m, 0, sizeof *m);
  if (!pisoDesligado && deIlha && folhaServe() && formaAlfa() >= 1.0f && NV_LAYOUT_REAL_W == NV_TELA_W && (esc == 1.0f || esc == 2.0f)) {
    float r; const GfxRect f = formaMorf(&r);
    rec = ceilf(fminf(r, f.h * 0.5f) * 0.3f) + 2.0f;
    float x0 = ceilf(f.x) + rec, y0 = ceilf(f.y) + rec, x1 = floorf(f.x + f.w) - rec, y1 = floorf(f.y + f.h) - rec;
    if (x1 - x0 < 64.0f || y1 - y0 < 64.0f) return 0;
    *m = (GfxRect){ x0, y0, x1 - x0, y1 - y0 };
    return 1;
  }
  if (pisoDesligado || !fundoParado || entrada < 0.999f || morfOn || painelAmigos() || spAltura() < 4.0f * SP_RAIO ||
      NV_LAYOUT_REAL_W != NV_TELA_W || (esc != 1.0f && esc != 2.0f) ||
      (vid && (!temBlur || !ajustes_vidro_fosco()))) return 0;
  float x0 = ceilf(SP_X) + rec, y0 = ceilf(SP_Y) + rec;
  *m = (GfxRect){ x0, y0, floorf(SP_X + SP_W) - rec - x0, floorf(SP_Y + spAltura()) - rec - y0 };
  return 1;
}
static SpPiso pisoAgora(GfxRect p, float raio, float vf, int vid) {
  SpPiso k;
  memset(&k, 0, sizeof k);
  k.caixa[0] = p.x; k.caixa[1] = p.y; k.caixa[2] = p.w; k.caixa[3] = p.h;
  k.raio = raio; k.veu = vf; k.entrada = entrada;
  k.real[0] = NV_LAYOUT_REAL_W; k.real[1] = NV_LAYOUT_REAL_H; k.escala = gfx_escala();
  k.opacidade = ajustes_vidro_opacidade(); k.amb = nv_ambiente_forca;
  memcpy(k.luz, nv_luz_viva, sizeof k.luz);
  k.geracao = gfx_snap_geracao(); k.contexto = gfx_ctx_geracao();
  k.vidro = vid; k.amigos = painelAmigos();
  k.leves = gfx_efeitos_leves(); k.minimos = gfx_efeitos_minimos();
  k.fosco = ajustes_vidro_fosco(); k.contorno = ajustes_vidro_contorno();
  return k;
}
// Veu e painel acabaram de sair inteiros. Igual ao quadro anterior = assentou:
// copia. Um painel andando nunca copia, porque a chave muda a cada quadro; com a aba
// ainda deslizando a copia espera, para nao custar um quadro no meio do movimento.
static void pisoGuardar(const SpPiso *k) {
  if (folhaPintando) return;   // a pintura da folha nao conta como quadro estavel
  int igual = !memcmp(k, &pisoAnterior, sizeof *k);
  pisoAnterior = *k;
  if (pisoDesligado || pisoSemCopia || !fundoParado || !igual || morfOn || trocaT < 1.0f || trocaX != 0.0f) return;
  if (pisoPronto && gfx_piso_geracao() == pisoGerMeu && !memcmp(k, &pisoChave, sizeof *k)) return;
  if (!gfx_piso_copiar()) return;
  pisoGerMeu = gfx_piso_geracao();
  pisoChave = *k; pisoPronto = 1; pisosCopiados++;
}
// SOMBRA DO PAINEL, da prancha: #00000066, y20, blur60. Ela alcanca 90 px (3 sigma) para cada
// lado da borda; mais para dentro e uma cor so. No Vidro sem desfoque o painel deixa ver a
// sombra embaixo dele: a conta por pixel fica na moldura e o miolo sai chapado.
static void spSombra(GfxRect p, float raio, float a, int vid, GfxRect vazio) {
  const float dy = 20.0f, blur = 60.0f, ar = 1.5f * blur;
  float as = anim_clamp(a, 0.0f, 1.0f), esc = gfx_px_por_unidade();
  unsigned cor = (unsigned)(102.0f * as);
  int liso = (vid || folhaUso) && vazio.w <= 0.0f && (esc == 1.0f || esc == 2.0f) && NV_LAYOUT_REAL_W == NV_TELA_W &&
             gfx_escala() == 1.0f && p.w > 2.0f * ar + 8.0f && p.h > 2.0f * ar + 8.0f && !gfx_efeitos_minimos();
  if (liso) {
    float x0 = ceilf(p.x + ar), y0 = ceilf(p.y + dy + ar);
    vazio = (GfxRect){ x0, y0, floorf(p.x + p.w - ar) - x0, floorf(p.y + dy + p.h - ar) - y0 };
  }
  for (int k = 0; k < foraN(&vazio); k++) {
    foraRecorte(&vazio, k);
    gfx_sombra_caixa_sob(p, raio, 0.0f, dy, blur, cor, vid || folhaUso ? 0.0f : a);
  }
  foraFim(&vazio);
  if (liso) gfx_cor(vazio, 0.0f, 0.0f, 0.0f, 0.0f, (float)cor / 255.0f);
}
// O tempo da Seda. Parada em repouso: entrar na aba, trocar o filtro ou a sugestao da um
// impulso que se gasta sozinho; ouvir e pensar mantem a dobra andando.
static void sedaPasso(float dt) {
  if (senseNotaMs > 0.0f && (senseNotaMs -= dt * 1000.0f) <= 0.0f) { senseNotaMs = 0.1f; senseNotaFim(); }
  if (!aberto) { senseRecusa = senseRec = senseCampoCol = 0; senseNotaMs = 0.0f; }
  { SenseLuzEstado e = aba != SP_ABA_SENSE ? SL_REPOUSO : respEst == RESP_PENSANDO ? SL_PENSANDO : respEst == RESP_PECA || (respEst == RESP_ERRO && respSalvosN) ? SL_PRONTO : SL_REPOUSO;
    if (!campoLuz.alvo[SL_BASE] && !campoLuz.x[SL_BASE]) sense_luz_zera(&campoLuz);
    if (e != campoLuz.estado) sense_luz_estado(&campoLuz, e, 0.0f);
    sense_luz_passo(&campoLuz, dt, 0.0f, ajustes_animacoes_reduzidas()); }
  int liga = aberto && aba == SP_ABA_SENSE && !editando, red = ajustes_animacoes_reduzidas();
  float vivo = liga && respEst == RESP_PENSANDO ? 1.0f : 0.0f;
  static int ligada;
  if (liga && !ligada) sedaVel += 1.5f;
  ligada = liga;
  if (!aberto && entrada < 0.002f) { sedaEntra = sedaEntraV = sedaAtivo = sedaAtivoV = sedaVel = 0.0f; return; }
  if (!aberto) return;   // fechando, a cor vai embora com o painel
  sedaEntra = red ? anim_rampa(sedaEntra, (float)liga, dt, 120.0f) : mov_mola_assenta(&sedaEntraV, sedaEntra, (float)liga, dt, liga ? 5.2f : 8.5f, 1.0f);
  if (red) { sedaVel = 0.0f; sedaAtivo = 0.0f; return; }
  sedaAtivo = mov_mola_assenta(&sedaAtivoV, sedaAtivo, vivo, dt, 5.0f, 1.0f);
  sedaVel += (1.1f * vivo - sedaVel) * (1.0f - expf(-1.1f * dt));
  if (vivo < 0.5f && sedaVel < 0.02f) sedaVel = 0.0f;
  sedaFase += sedaVel * dt;
  if (sedaFase > 6283.0f) sedaFase -= 6283.0f;
}

static void desenharPainel(Uint32 agora);
static GfxRect folhaLugar(void) { return (GfxRect){ SP_X, SP_Y, SP_W, ceilf(spAltura()) }; }
static int folhaCabe(void) {
  return !folhaDesligada && !folhaPintando && aberto && !morfSense && !painelAmigos() && !pop &&
         !(entradaP == 1.0f && entradaV == 0.0f) &&   // ate a mola parar: passando do ponto a forma ainda anda

         !tecladoPara && !corpoAntTem && trocaT >= 1.0f && trocaX == 0.0f;
}
// A chave tem de cobrir TUDO o que a pintura le: a pose (aba, foco, rolagem,
// altura, vidro, tecla, geracoes) e o CONTEUDO. O conteudo e o mesmo retrato
// de listaVelha() — salvos, itens do catalogo, organizacao, continuar-retido,
// fonte da biblioteca e contagem — mais a versao da agenda (o fio dela termina
// depois do preparo e 'Nada previsto' congelava no lugar de 'Carregando').
// Sem isto a folha servia a lista velha: remover/salvar com a Dock fechada,
// progresso mudado e capa de item novo nao apareciam na reabertura.
// ASSINATURA DO CONTEUDO MONTADO (FNV-1a). A chave da folha nao conta eventos
// (reconstrucao na abertura, reescrita igual) nem lista gatilhos campo a
// campo: ela resume o que a aba mostra — ids, textos, progresso, lembretes,
// datas. Mudou o conteudo, muda a assinatura; remontou igual, fica igual.
static unsigned long long spH1(unsigned long long h, const void *p, size_t n) {
  const unsigned char *b = (const unsigned char *)p;
  size_t i;
  for (i = 0; i < n; i++) { h ^= b[i]; h *= 1099511628211ULL; }
  return h;
}
static unsigned long long spHs(unsigned long long h, const char *s) { return spH1(h, s, strlen(s) + 1); }
static unsigned long long spHi(unsigned long long h, long long v) { return spH1(h, &v, sizeof v); }

static unsigned long long spAssinatura(void) {
  unsigned long long h = 1469598103934665603ULL;
  int i;
  h = spHi(h, aba);
  if (aba == SP_ABA_SALVOS) {
    h = spHi(h, nLinhas);
    for (i = 0; i < nLinhas; i++) {
      const SPLinha *l = &linhas[i];
      h = spHs(h, l->id); h = spHs(h, l->titulo); h = spHs(h, l->meta);
      h = spHi(h, l->progresso); h = spHi(h, l->temporada); h = spHi(h, l->episodio);
      h = spHi(h, l->restanteMin); h = spHi(h, l->nota); h = spHi(h, l->ano);
      h = spHi(h, l->tipoG); h = spHi(h, l->cat); h = spHi(h, l->serie);
    }
  } else if (aba == SP_ABA_AGENDA) {
    // A virada do dia muda "Hoje"/"Amanha" sem reconstrucao nenhuma. Tem de
    // ser o dia CIVIL do aparelho (agenda_hoje, localtime): time()/86400 e o
    // dia UTC, que vira as 21h no Brasil — a folha servia "Amanha" quando o
    // texto vivo ja dizia "Hoje". E de quebra respeita hojeForcado dos testes.
    h = spHs(h, agenda_hoje());
    h = spHi(h, nAg);
    for (i = 0; i < nAg; i++) {
      const AgItem *it = agItem(agIdx[i]);
      if (!it) continue;
      h = spHs(h, it->imdb); h = spHs(h, it->titulo); h = spHs(h, it->dataProx);
      h = spHi(h, it->temporada); h = spHi(h, it->episodio);
      h = spHi(h, it->lembrete); h = spHi(h, it->situacao);
    }
  } else if (aba == SP_ABA_AVISOS) {
    h ^= avisos_lista_assinatura(); h *= 1099511628211ULL;
  } else if (aba == SP_ABA_ATIVIDADE) {
    h = spHi(h, nAtv);
    for (i = 0; i < nAtv; i++) { h = spHs(h, atvRot[i]); h = spHi(h, atvDia[i]); }
    h = spHi(h, (long long)socialvis_revisao());
  } else if (aba == SP_ABA_SOCIAL) {
    // Social nao e tipo/idx nem contagem: a linha mostra o CONTEUDO de cada
    // item (sync troca nomes e titulos com a mesma contagem), o estado do
    // cartao de perfil e a sessao Juntos. Entra tudo que o desenho le.
    const JsMotor *jm = juntos_motor();
    h = spHi(h, nSocial);
    for (i = 0; i < nSocial; i++) { h = spHi(h, social[i].tipo); h = spHi(h, social[i].idx); }
    h = spHi(h, nRecs);
    for (i = 0; i < nRecs; i++) {
      const RecItem *r = &recs[i];
      h = spHi(h, r->id); h = spHi(h, r->criado);
      h = spHs(h, r->de); h = spHs(h, r->deNome); h = spHs(h, r->deAvatar);
      h = spHs(h, r->imdb); h = spHs(h, r->titulo); h = spHs(h, r->ano);
      h = spHs(h, r->poster);
      h = spHi(h, r->modelo); h = spHs(h, r->texto);
      h = spHi(h, r->nota); h = spHi(h, r->visto); h = spHi(h, recVista[i]);
      h = spHi(h, recResp[i].reacao);
    }
    h = spHi(h, nSugs);
    for (i = 0; i < nSugs; i++) {
      const RecSugestao *s = &sugs[i];
      h = spHs(h, s->id); h = spHs(h, s->nome); h = spHs(h, s->avatar);
      h = spHs(h, s->origem); h = spHs(h, s->viaNome); h = spHs(h, s->selo);
    }
    h = spHi(h, nCtts);
    for (i = 0; i < nCtts; i++) {
      const RecContato *c = &ctts[i];
      h = spHs(h, c->id); h = spHs(h, c->nome); h = spHs(h, c->avatar);
      h = spHs(h, c->origem); h = spHs(h, c->apelido); h = spHs(h, c->selo);
      h = spHi(h, c->nIds); h = spHi(h, cttSv[i]); h = spHi(h, cttCadeia[i]);
    }
    h = spHi(h, nPeds);
    for (i = 0; i < nPeds; i++) {
      const RecPessoa *p = &peds[i];
      h = spHs(h, p->pub); h = spHs(h, p->apelido); h = spHs(h, p->avatar);
      h = spHs(h, p->vendo); h = spHs(h, p->nome); h = spHs(h, p->selo);
      h = spHs(h, p->bio);
      h = spHs(h, p->relacao); h = spHi(h, p->emComum); h = spHi(h, p->motivo);
    }
    // O cartao de quem eu sou: perfil publicado, apelido/bio/foto, o meu
    // codigo, aparecer/alcance/identidade e os estados ja colhidos na
    // reconstrucao.
    { RecPerfil pf;
      memset(&pf, 0, sizeof pf);
      if (recomenda_perfil(&pf)) {
        h = spHi(h, pf.publicado); h = spHs(h, pf.apelido); h = spHs(h, pf.bio);
        h = spHi(h, (long long)pf.generos); h = spHi(h, pf.foto);
        h = spHi(h, pf.recentes); h = spHi(h, pf.ativ);
      } else h = spHi(h, -1); }
    h = spHs(h, recomenda_meu_codigo());
    h = spHs(h, recomenda_meu_nome());
    { const ContaPerfil *pa = perfis_item_ativo();
      if (pa) { h = spHs(h, pa->nome); h = spHs(h, pa->avatarUrl); h = spHs(h, pa->corHex); }
      else h = spHi(h, -1); }
    h = spHi(h, consentEstado); h = spHi(h, recomenda_aparecer());
    h = spHi(h, recomenda_alcance()); h = spHi(h, identVisto);
    h = spHi(h, bannerVisto); h = spHi(h, juntosDispVisto);
    // A sessao Juntos em andamento: a geracao so sobe em conexao/saida, entao
    // o retrato entra campo a campo — mesmo conjunto que desenhaSessao le:
    // poster, episodio, estado e cada membro (id, nome, avatar, anfitriao).
    h = spHi(h, (long long)juntos_sessao_gen());
    h = spHs(h, juntos_titulo());
    if (jm && jm->temSala) {
      int km;
      h = spHs(h, jm->sala.poster); h = spHs(h, jm->sala.ep);
      h = spHi(h, jm->sala.rel.estado); h = spHi(h, jm->sala.n);
      for (km = 0; km < jm->sala.n; km++) {
        const JsMembro *mm = &jm->sala.m[km];
        h = spHs(h, mm->id); h = spHs(h, mm->nome); h = spHs(h, mm->av);
        h = spHi(h, mm->anf); h = spHi(h, mm->on);
      }
      // A posicao em segundos so entra quando o cartao a desenha (tocando ou
      // pausado): em lobby/fim ela nao aparece e resumir o relogio aqui
      // repintaria o painel parado 1x/s a toa. Quando aparece, a folha nao
      // serve mesmo — estaria velha em segundos, como deve ser.
      if (bannerVisto && jm->sala.rel.estado != JSE_LOBBY && jm->sala.rel.estado != JSE_FIM)
        h = spHi(h, (long long)(int)jsm_pos_alvo(jm, (double)nv_ticks64()));
    } else h = spHi(h, -1);
    h = spHi(h, (long long)socialvis_revisao()); h = spHi(h, (long long)recresp_revisao());
  } else if (aba == SP_ABA_SENSE) {
    h = spHi(h, senseCartasN);
    for (i = 0; i < senseCartasN && i < 3; i++) {
      h = spHs(h, senseCartas[i].imdb); h = spHs(h, senseCartas[i].titulo);
      h = spHi(h, senseCartas[i].prog); h = spHi(h, senseCartas[i].motivo);
    }
    // A saude remonta em ciclo: linhas iguais tem de dar a mesma assinatura —
    // por isso se resume o CONTEUDO (estado de cada servico), nunca a remontagem.
    h = spHi(h, senseSaudeRowsN);
    for (i = 0; i < senseSaudeRowsN; i++) { h = spHi(h, senseSaudeRows[i].tipo); h = spHi(h, senseSaudeRows[i].servIdx); }
    for (i = 0; i < senseSaudeN; i++) {
      h = spHs(h, senseSaude[i].chave); h = spHi(h, senseSaude[i].estado);
      h = spHi(h, senseSaude[i].origem); h = spHi(h, senseSaude[i].quarentena);
    }
    h = spHs(h, senseMudouChave); h = spHi(h, senseMudouHdr);
    // A saudacao ("Bom dia, Rafa.") vira no meio do dia parado — hora E nome
    // do perfil, pela mesma funcao que compoe o texto pintado.
    { char saud[160];
      senseSaudacaoNome(saud, sizeof saud);
      h = spHs(h, saud); }
  }
  return h;
}

static int folhaMesma(void) {
  int w, h;
  gfx_tamanho_tela(&w, &h);
  if (w != folhaTelaW || h != folhaTelaH) return 0;
  float acR = 0.0f, acG = 0.0f, acB = 0.0f;
  ajustes_acento(&acR, &acG, &acB);
  // A copia so nasce a 100 %: trocado o Tamanho da interface, ela mostraria o painel antigo encolhido.
  return NV_LAYOUT_REAL_W == NV_TELA_W && folhaAba == aba && folhaTecla == spTeclaGer && folhaCtx == gfx_ctx_geracao() && folhaRev == spFundoRev &&
         folhaFoco == foco && fabsf(folhaScroll - scrollY) < 0.01f &&
         folhaVid == (ajustes_vidro() != 0) && fabsf(folhaH - spAltura()) < 0.01f &&
         folhaRevSalvos == salvos_revisao() && folhaRevCatItens == cat_revisao_itens() &&
         folhaRevOrg == sorg_revisao() && folhaRevRet == cw_retido_rev() && folhaRevAdi == prog_adiado_rev() &&
         folhaCatN == cat_n() && folhaFonte == ajustes_fonte_biblioteca() &&
         folhaAgendaVer == agenda_versao() &&
         folhaAss == spAssinatura() &&
         folhaIdioma == ajustes_idioma() && fabsf(folhaOpacidade - ajustes_vidro_opacidade()) < 0.001f &&
         folhaFosco == ajustes_vidro_fosco() && folhaContorno == ajustes_vidro_contorno() &&
         folhaCorViva == ajustes_cor_viva() && folhaFundoAcento == ajustes_fundo_acento() &&
         folhaAcentoR == acR && folhaAcentoG == acG && folhaAcentoB == acB &&
         folhaFocoEstilo == ajustes_foco_estilo() && folhaFocoBranco == ajustes_foco_branco() &&
         folhaSemRede == barraSemRede() &&
         folhaTempoBalde == folhaTempoBaldeAgora();
}
int spainel_folha_valida(void) { return folhaOk && folhaMesma(); }   // testes: cache atualmente reutilizavel
static int folhaServe(void) { return folhaOk && folhaMesma() && folhaCabe(); }
// A preparacao NAO e a abertura: ela acontece uma vez com o painel ja aberto,
// parado e sem tecla recente. A textura fica valida quando ele fecha; caber ou
// nao neste quadro e decisao da proxima abertura, nao invalidacao.
static int folhaPreparavel(void) {
  static Uint32 desde;
  static unsigned tecla0, ctx0, rev0;
  static int aba0, vid0, foco0;
  static float h0, scroll0;
  const int vid = ajustes_vidro() != 0;
  // Escala de interface (TPK 115% etc.): o preparo da folha recusa a pintura com
  // a camada ampliada ativa, e sem este gate o painel repintava inteiro a cada
  // 1 s para sempre sem a folha nunca existir.
  // DECISAO DO DONO: a folha so existe no Solido. Na C9 o preparo no Vidro
  // engasga 65-75 ms por pausa (com a espera de 250 ms) por ~3 fps de ganho —
  // nao paga. Para religar no Vidro basta tirar o !vid desta linha.
  int parado = !folhaDesligada && !folhaPintando && aberto && !morfSense && !painelAmigos() && !pop &&
               entrada >= 0.999f && entradaP == 1.0f && entradaV == 0.0f &&
               !tecladoPara && !corpoAntTem && trocaT >= 1.0f && trocaX == 0.0f &&
               fundoParado && spQuieto() && (!vid || gfx_modal_blur_possivel()) &&
               gfx_escala() == 1.0f && !vid;
  int mesma = tecla0 == spTeclaGer && ctx0 == gfx_ctx_geracao() && rev0 == spFundoRev &&
              aba0 == aba && vid0 == (ajustes_vidro() != 0) && foco0 == foco &&
              fabsf(h0 - spAltura()) < 0.01f && fabsf(scroll0 - scrollY) < 0.01f;
  Uint32 agora;
  if (!parado) { desde = 0; return 0; }
  agora = SDL_GetTicks();
  if (!desde || !mesma) {
    tecla0 = spTeclaGer; ctx0 = gfx_ctx_geracao(); rev0 = spFundoRev;
    aba0 = aba; vid0 = ajustes_vidro() != 0; foco0 = foco;
    h0 = spAltura(); scroll0 = scrollY;
    desde = agora ? agora : 1;
    return 0;
  }
  return agora - desde >= 250u;
}
static void painelSeda(GfxRect p, float raioForma, float as, int vid) {
  static GfxPanoCache assada;
  GfxPano q = { p.w, fminf(p.h, 640.0f), 1.7f + sedaFase, anim_clamp(sedaEntra, 0, 1), sedaAtivo, vid ? 0.62f : 1.0f, sedaFio };
  float op = as;
  if (ajustes_animacoes_reduzidas()) { op *= q.entra; q.entra = 1.0f; q.ativo = 0.0f; q.fase = 1.7f; }
  if (sedaEntra > 0.002f) gfx_sense_pano_assado(&assada, p, raioForma * p.h, &q, op);
}

static void painelConteudo(float x, float a, float al, Uint32 agora);
int gfx_folha_assar(GfxMini *m, GfxRect r, void (*pintar)(int, Uint32), Uint32 agora);

// O deslize usa a direita. A ilha mistura a esquerda (material e seda)
// com a direita (mais titulo, abas e corpo) conforme o conteudo aparece.
// O Solido sem cantos cobre o fundo inteiro. Veu, sombra e fio ficam na tela.
static void folhaPintar(int cheia, Uint32 agora) {
  GfxRect p = { SP_X, SP_Y, SP_W, spAltura() };
  if (!cheia) p.x -= p.w;
  painelSolido(p, 0.0f, 1.0f);
  painelSeda(p, 0.0f, 1.0f, 0);
  if (cheia) painelConteudo(0.0f, 1.0f, trocaEntra(), agora);
}

static void folhaPreparar(Uint32 agora, int vid) {
  if (folhaDesligada || folhaPintando || folhaOk) return;
  if (!folhaPreparavel()) return;
  if (folhaTentouEm && SDL_GetTicks() - folhaTentouEm < 1000u) return;
  unsigned faltas0 = tex_n_falta;
  const float e = entrada, ep = entradaP;
  entrada = entradaP = 1.0f;
  folhaPintando = 1;
  folhaSense.w = 0.0f;
  morfOn = spPont = 0;
  int assada = vid ? -1 : gfx_folha_assar(&folha, folhaLugar(), folhaPintar, agora);
  folhaOk = assada > 0;
  if (assada < 0) {
    // FBO indisponivel, geometria incompativel ou Vidro (se o gate for reaberto).
    const int pisoEstava = pisoNaTela;
    pisoNaTela = 0;
    fundoCopia();
    desenharPainel(agora);
    gfx_sem_recorte();
    if (folhaOk && tex_n_falta == faltas0) folhaOk = gfx_folha_copiar(&folha, folhaLugar(), 1);
    fundoCopia();
    pisoNaTela = pisoEstava;
    if (pisoNaTela) gfx_piso_desenhar();
  }
  entrada = e; entradaP = ep;
  folhaPintando = 0;
  // Arte ainda a caminho: nunca publicar uma folha parcial.
  if (tex_n_falta != faltas0) folhaOk = 0;
  if (!folhaOk) { folhaTentouEm = SDL_GetTicks(); return; }
  folhaTentouEm = 0;
  folhaAba = aba; folhaVid = vid; folhaTecla = spTeclaGer; folhaH = spAltura();
  gfx_tamanho_tela(&folhaTelaW, &folhaTelaH);
  folhaRev = spFundoRev; folhaFoco = foco; folhaScroll = scrollY;
  folhaRevSalvos = salvos_revisao(); folhaRevCatItens = cat_revisao_itens();
  folhaRevOrg = sorg_revisao(); folhaRevRet = cw_retido_rev(); folhaRevAdi = prog_adiado_rev();
  folhaCatN = cat_n(); folhaFonte = ajustes_fonte_biblioteca();
  folhaAgendaVer = agenda_versao();
  folhaAss = spAssinatura();
  folhaIdioma = ajustes_idioma(); folhaOpacidade = ajustes_vidro_opacidade();
  folhaFosco = ajustes_vidro_fosco(); folhaContorno = ajustes_vidro_contorno();
  folhaCorViva = ajustes_cor_viva(); folhaFundoAcento = ajustes_fundo_acento();
  ajustes_acento(&folhaAcentoR, &folhaAcentoG, &folhaAcentoB);
  folhaFocoEstilo = ajustes_foco_estilo(); folhaFocoBranco = ajustes_foco_branco();
  folhaSemRede = barraSemRede();
  folhaTempoBalde = folhaTempoBaldeAgora();
  folhaQuando = SDL_GetTicks();
  folhasUsadas++;
  spPreparou = 1;
}
// 1 = o painel deste quadro e a folha pronta. A primeira abertura segue no
// caminho vivo; a copia nasce depois, num quadro estavel, e serve as reaberturas.
static int folhaPronta(void) {
  if (folhaDesligada || folhaPintando) return 0;
  if (folhaOk) {
    if (folhaMesma()) return folhaServe();
    folhaOk = 0;
  }
  return 0;
}
static void desenharPainel(Uint32 agora) {
  float a = entrada, vf = spVeuFator(), x, al = trocaEntra();
  float ph = spAltura();
  float raioPainel = painelAmigos() ? NV_R_ISLAND : SP_RAIO;
  float raioForma = ph > 1.0f ? raioPainel / ph : 0.0f;   // fracao da ALTURA
  const int vid = ajustes_vidro() != 0;
  GLuint blurTex = 0;
  GfxRect forma = { SP_X, SP_Y, SP_W, spAltura() };
  // Mesmo um preparo sem arte pode ter alocado o FBO. Os nomes do
  // contexto anterior nao podem ser reutilizados nem apagados no novo.
  if (folhaCtx != gfx_ctx_geracao()) {
    folhaCtx = gfx_ctx_geracao();
    folha = (GfxMini){0};
    folhaOk = 0;
  }
  folhaPreparar(agora, vid);
  if (raioForma > 0.5f) raioForma = 0.5f;
  morfOn = 0;
  spPont = 0;
  if (corpoAnt.tex && (trocaMs >= 1000.0f || entrada < 0.2f)) corpoAntSoltar();
  if (entrada < 0.002f && vf < 0.002f) return;
  spPont = !folhaPintando && entrada > 0.999f && trocaT >= 0.999f && spPontVale();

  // B0-M1.3: deslocamento +64->0 (0 imediato em movimento reduzido);
  // ou morph a partir da ilha do relogio quando aberto por spainel_abrir_de().
  x = spPainelDx();
  if (deIlha) {
    float rf;
    forma = formaMorf(&rf);
    raioForma = forma.h > 1.0f ? rf / forma.h : 0.0f;
    if (raioForma > 0.5f) raioForma = 0.5f;
    x = 0.0f;
    a = morfSense ? (entrada - .14f) / .83f : pilNasce ? (entrada - 0.15f) / 0.60f : (entrada - 0.45f) / 0.55f;
    a = a < 0.0f ? 0.0f : a > 1.0f ? 1.0f : a;
    morfOn = entrada < 0.999f;
    morfR = forma;
  }

  if (folhaPintando) raioForma = 0.0f;   // a janela da folha faz os cantos e o fio
  const GfxRect caixa = deIlha ? forma : (GfxRect){ SP_X + x, SP_Y, SP_W, spAltura() };
  const SpPiso piso = pisoAgora(caixa, raioForma, vf, vid);
  int noPiso = pisoNaTela && !memcmp(&piso, &pisoChave, sizeof piso);
  // A copia que esta na tela ja nao serve: volta o fundo limpo e pinta tudo.
  if (pisoNaTela && !noPiso) { fundoCopia(); pisoPronto = 0; }
  pisoNaTela = 0; pisoUsado = noPiso;
  GfxRect miolo;
  // Com o fundo vazado o desfoque nao pode ser capturado da tela: vale o que ja existe da
  // mesma copia. Se nesse meio-tempo ele se foi, o fundo inteiro volta antes da captura.
  if (fundoVazado) {
    if (vid) blurTex = gfx_modal_blur_manter();
    painelMiolo(&miolo, vid, blurTex != 0);
    if (memcmp(&miolo, &fundoMiolo, sizeof miolo)) { fundoCopia(); fundoVazado = 0; }
  }
  if (!fundoVazado) {
    memset(&miolo, 0, sizeof miolo);
    if (vid && !noPiso && !painelAmigos()) {
      if (viagemVidro == 2 && !(blurTex = gfx_modal_blur_manter())) {   // o desfoque se foi: volta a copia limpa
        viagemVidro = 1; veuNoFundo = 0;
        fundoCopia();
      }
      // Fechando, a folha que encolhe fica com o desfoque que ja tinha: tirar outro da Home
      // a cada quadro custava uma copia da tela e duas passadas.
      const int fecha = !aberto && blurGeracao && (blurTex = gfx_modal_blur_manter()) != 0;
      if (!blurTex) blurTex = (!gfx_efeitos_leves() && !gfx_efeitos_minimos()) ? gfx_modal_blur_obter() : 0;
      if (!fecha) blurGeracao = (fundoParado || viagemVidro) && blurTex ? gfx_snap_geracao() : 0;
    }
  }
  fundoVazado = 0;
  const int pronta = folhaUso = folhaPronta();

  // MATERIAL: no Vidro a Home fica nitida sob um veu de 45 % e so o miolo do
  // painel usa o blur compartilhado do modal. A Home continua congelada no snap,
  // entao o veu e um retangulo cheio, sem textura.
  if (noPiso) {
    /* o veu ja esta na copia */
  } else if (painelAmigos()) {
    amigosVeu(vf);
    spUltimoVidro = vid;
    spUltimoBlurUsado = 0; // Só o material da folha desfoca. O véu não usa o blur de tela.
    spUltimoVeuAlfa = .8f * vf;
  } else if (vid) {
    // Sem textura de blur (efeitos leves) o painel nao separa sozinho da Home:
    // vale o veu do Solido.
    spUltimoVeuAlfa = (blurTex ? SP_VEU_VIDRO : SP_VEU_SOLIDO) * vf;
    if (!veuNoFundo) {
      for (int k = 0; k < foraN(&miolo); k++) { foraRecorte(&miolo, k); veuInteiro(spUltimoVeuAlfa); }
      foraFim(&miolo);
    }
    spUltimoVidro = 1;
    spUltimoBlurUsado = blurTex != 0;
  } else {
    if (!veuNoFundo) veuInteiro(SP_VEU_SOLIDO * vf);
    spUltimoVidro = 0;
    spUltimoBlurUsado = 0;
    spUltimoVeuAlfa = SP_VEU_SOLIDO * vf;
  }
  gfx_vidro_cobrir();
  if (entrada < 0.002f) return;
  if (aberto && !folhaPintando) ponteiro_camada();

  // Painel flutuante escuro e neutro; o veu separa a camada do conteudo sem
  // uma luz decorativa colorida competindo com posters e selos.
  if (painelAmigos()) {
    GfxRect painel = deIlha ? forma : (GfxRect){SP_X + x, SP_Y, SP_W, spAltura()};
    if (noPiso) { if (vid) gfx_vidro_registrar(painel); }
    else { amigosFolha(painel, raioForma, deIlha ? entrada : a); pisoGuardar(&piso); }
  } else { GfxRect p = { SP_X + x, SP_Y, SP_W, spAltura() };
    float as = a;
    if (deIlha) { p = forma; as = formaAlfa(); }
    if (noPiso) { if (vid) gfx_vidro_registrar(p); }
    else {
    // O PAINEL E UMA ILHA (Glass UI, mockup tela 3), no material da folha de
    // Fontes: sombra curta, miolo de vidro ou solido e uma luz larga e fraca
    // no canto de cima. Sem aro decorativo; o traco fino so separa a ilha.
    spSombra(p, raioPainel, as, vid, miolo);
    if (pronta) {
      // O veu do Sense nao anda enquanto a imagem dele esta parada: senao saltaria na troca.
      const Uint32 t = SDL_GetTicks();
      gfx_sense_relogio_segurar(t - folhaQuando);
      folhaQuando = t;
      if (vid) gfx_vidro_registrar(p);
      GfxRect lugar = folhaLugar();
      lugar.x += x;
      gfx_folha_desenhar(&folha, p, lugar, raioForma * p.h, deIlha ? a : 1.0f, as);
      for (int k = 0; k < foraN(&miolo); k++) {
        foraRecorte(&miolo, k);
        gfx_anel(p, raioForma, 1.0f, GFX_TOK_RGB(NV_C_GLASS_SEG), GFX_TOK_A(NV_C_GLASS_SEG) * as);
      }
      foraFim(&miolo);
      if (folhaSense.w > 0.0f) {   // preso a janela que cresce, com o alfa do conteudo
        gfx_recorte(p.x, p.y, p.w, p.h);
        senseMarca((GfxRect){ folhaSense.x + x, folhaSense.y, folhaSense.w, folhaSense.h }, deIlha ? a * as : as);
        gfx_sem_recorte();
      }
      return;
    }
    if (vid) {
      if (blurTex) {
        GLuint antFonte = gfx_vidro_fonte_fixa(blurTex);
        gfx_vidro_folha(p, raioForma, as);
        gfx_vidro_fonte_fixa(antFonte);
      } else {
        gfx_vidro_folha(p, raioForma, as);
      }
      // A folha compartilhada deixa passar mais da Home do que a Dock das
      // pranchas: a tinta $glass-modal inteira vai por cima do desfoque.
      gfx_cor(p, raioForma, GFX_TOK_RGB(NV_C_GLASS_MODAL), GFX_TOK_A(NV_C_GLASS_MODAL) * as);
    }
    // SOLIDO: #1A1B1F no topo -> #131417 a 22 % -> #0F1012 na base, neutro. O fio
    // e $glass-seg nos dois materiais; no vidro quem enche e $glass-modal sobre
    // o fundo desfocado.
    if (!vid) painelSolido(p, raioForma * p.h, as);
    if (!folhaPintando) gfx_anel(p, raioForma, 1.0f, GFX_TOK_RGB(NV_C_GLASS_SEG), GFX_TOK_A(NV_C_GLASS_SEG) * as);
    pisoGuardar(&piso);
    }
    /* A SEDA, so na aba Sense: nasce no icone da faixa ao entrar e volta para ele ao sair.
       As outras abas sao neutras. */
    painelSeda(p, raioForma, as, vid);
    if (morfSense) gfx_sense_fluxo(p, raioForma*p.h, senseFaseAgora(), 2, as*(1-entrada));
  }

  if (folhaPintando) folhaOk = gfx_folha_copiar(&folha, folhaLugar(), 0);
  if (morfSense && a < .001f) return;
  painelConteudo(x, a, al, agora);
}

static void painelConteudo(float x, float a, float al, Uint32 agora) {
  // Tudo daqui para baixo fica preso ao painel: sem o recorte, a lista rolada
  // desenha por cima do cabecalho e por baixo da borda inferior.
  gfx_recorte(SP_X + x, SP_Y, SP_W, spAltura());

  const char *senseOnde = NULL;
  if (aba == SP_ABA_SENSE) {
    // D8-11 (vdHFo): sem kicker; o "Only on this TV" vira um chip sob o titulo.
    senseOnde = i18n(perfil_infantil_ativo() ? FT_GOSTO_LLM_SO_ESTA_TV
                : (farolconsent_llm_ativo() ? FT_SENSE_SERVIDOR_ATIVO : FT_GOSTO_LLM_SO_ESTA_TV));
  }
  // Reuse the same localized title for the incoming and outgoing animation.
  if (painelAmigos() && foco != SP_FOCO_ABAS) {
    float tx = SP_X + x + SP_AM_PAD, ty = SP_Y + SP_AM_PAD;
    amigosTexto(TXT_VOD_40B, i18n("Amigos"), tx, ty + NV_SP_TV_SAFE * .5f, SP_LINHA_W, NV_C_GLASS_FG, al * a);
    if (spPont && temAbas()) ponteiro_alvo(tx, ty, SP_LINHA_W, NV_SP_TV_SAFE, ponteiroAbasFoco, ponteiroAbaAbrir, aba, 0);
  } else {
    float maxT = temAbas() ? SP_W - 64.0f - abasLarguraD1() - 20.0f : SP_INTERNO;
    float tx = SP_X + x + 32.0f, ta = trocaSoCorpo ? a : a * al;
    float des = trocaX * SP_TITULO_DESLIZE, desAnt = des + corpoAntX * SP_TITULO_DESLIZE;
    if (!trocaSoCorpo && tituloAnt[0] && trocaSai() > 0.0f) {   /* leva a tinta e o recuo da pilula */
      float v = focoVisual(animTitulo), to = a * trocaSai();
      dkTitulo(40, 700, tituloAnt, NV_C_GLASS_FG, tx + 16.0f * v + desAnt, SP_TIT_Y, maxT, -0.7f, to * (1.0f - v));
      if (v > 0.001f) dkTitulo(40, 700, tituloAnt, RESP_TINTA, tx + 16.0f * v + desAnt, SP_TIT_Y, maxT, -0.7f, to * v);
    }
    if (editando) {
      // D1-03: o lapis de 26 e "Editar abas" em 40/700, 36 a direita dele.
      dkIcone("aj_pencil", tx, SP_CAB_Y + 15.0f, 26.0f, NV_C_GLASS_FG, ta);
      dkTitulo(40, 700, tituloAgora(), NV_C_GLASS_FG, tx + 36.0f + des, SP_TIT_Y,
               maxT - 36.0f, -0.7f, ta);
    } else {
      // D1-08: o titulo em foco entra numa pilula de 56 (raio 28), com 16 de
      // recuo dos dois lados. O texto anda junto na mesma mola.
      float v = focoVisual(animTitulo);
      if (v > 0.001f) {
        float tw = dkTitulo(40, 700, tituloAgora(), NV_C_GLASS_FG, -1.0f, 0.0f, 0.0f, -0.7f, 1.0f);
        GfxRect pt = { tx, SP_CAB_Y, tw + 32.0f, SP_CAB_H };
        dkSombraFoco(pt, 28.0f, v * a);
        dkFocoSeg(pt, 28.0f, v, a);
      }
      dkTitulo(40, 700, tituloAgora(), NV_C_GLASS_FG, tx + 16.0f * v + des, SP_TIT_Y, maxT, -0.7f, ta * (1.0f - v));
      if (v > 0.001f) dkTitulo(40, 700, tituloAgora(), RESP_TINTA, tx + 16.0f * v + des, SP_TIT_Y, maxT, -0.7f, ta * v);
      if (aba == SP_ABA_SENSE && pcModo()) senseOnde = respEst == RESP_PECA && !respR.peca.rede ? i18n(FT_GOSTO_LLM_SO_ESTA_TV) : NULL;
      if (aba == SP_ABA_SENSE && senseOnde && ((!senseSimples() && senseChip != SPSENSE_CH_SAUDE) || SENSE_AVISO_TIPO() == SENSE_AV_LOCAL)) {
        // D8-11: "Só nesta TV" encostado na faixa, enquanto ela nao abre.
        float lw = dkLargura(20, 500, senseOnde), lx2 = SP_X + x + SP_W - 32.0f - abasLarguraD1() - 14.0f - lw;
        dkTextoEm(20, 500, senseOnde, NV_C_GLASS_FG_66, lx2, SP_CAB_Y, SP_CAB_H, 0.0f, ta * (1.0f - animFaixa));
      }
    }
    if (temAbas()) desenhaAbas(x, a, SP_W - 2.0f * SP_ABAS_X);
  }
  if (corpoAntTem)
    gfx_mini_desenhar(&corpoAnt, (GfxRect){ SP_X + x + (trocaX + corpoAntX) * SP_TROCA_DESLIZE, SP_Y, SP_W, SP_H }, 0.0f, a * corpoAntA * trocaSai());
  desenharCorpo(x, x + trocaX * SP_TROCA_DESLIZE, a * al, agora);
}
// So o corpo da aba (ou da folha que a cobre), dentro do recorte de quem chama.
static void desenharCorpo(float xp, float x, float a, Uint32 agora) {
  float base = listaBase(), y;
  int i;
  if (catForm && !editando) {
    desenhaCatForm(x, a);
    gfx_sem_recorte();
    return;
  }
  if (addAberto && !editando) {
    desenhaAdicionar(x, a);
    gfx_sem_recorte();
    return;
  }
  if (agMes && !editando) {
    desenhaAgMes(x, a);
    gfx_sem_recorte();
    return;
  }
  if (gerCats && !editando) {
    desenhaGerCats(x, a);
    gfx_sem_recorte();
    return;
  }
  if (editando) {
    desenhaEditar(x, a);
    gfx_sem_recorte();
    return;
  }
#ifdef NV_TOUCH_UI
  toquerol_vincular(&toquePainel, (GfxRect){SP_X + x, listaTopo(), SP_W, base - listaTopo()},
                   gfx_escala(), 0, toquePainelMax(), 1, &scrollY);
  if (spPont || (telefoneui_ativo() && aberto && !pop && !tecladoPara && !editando && ctx_inline_painel_ativo()))
    ponteiro_rolagem(toquePainelRolar);
#endif
  if (temBarra()) desenhaBarra(x, a);
  // Com uma escolha aberta sobre a lista ela recua a 45 % (D3-01), e volta com ela.
  { int p = popVis();
    if (p && p != POP_ALCANCE && !popPergunta(p)) a *= 1.0f - 0.55f * anim_suave(popEntrada); }

  if (aba == SP_ABA_SENSE) {
    desenhaSense(x, a, agora);
  } else if (aba == SP_ABA_ATIVIDADE) {
    gfx_recorte(SP_X + xp, listaTopo(), SP_W, base - listaTopo());
    y = listaTopo() + SP_FOCO_AR - scrollY;
    if (nAtv == 0) spFim = desenhaAtividadeVazia(x, a) + 134.0f;   /* D5-04: painel de 552 */
    for (i = 0; i < nAtv; i++) {
      float cab = atvAntes(i);
      if (cab > 0.0f) {
        if (y + cab >= listaTopo() && y <= base)
          desenhaDia(SP_X + x, y, atvRot[i], a);
        y += cab;
      }
      if (y + SPA_H >= listaTopo() && y <= base) {
        if (spPont) ponteiro_alvo_faixa(SP_X + x + SP_LINHA_X, y, SP_LINHA_W, SPA_H, listaTopo(), base,
                                        ponteiroLinhaAba, NULL, i, 0);
        linhaArma(i); desenhaAtvLinha(i, x, y, a, agora); linhaSolta();
      }
      y += SPA_H + SPA_VAO;
    }
    spPisoLista = nAtv > 0;
    if (nAtv > 0) spFim = y - SPA_VAO + 10.0f + scrollY;   /* D1-10: painel de 890 */
    gfx_sem_recorte();
  } else if (aba == SP_ABA_AGENDA) {
    // AGENDA DA DOCK (D1-13 YLor7 + D7): fio do tempo de 32 (traco de 2 em
    // x+15, ponto de 14 no meio da linha), cabecalho de grupo com fio ate a
    // borda, linha de 96 com cartao 654x89 em x+42. O 1o item e o proximo:
    // trecho e aro do ponto em #539AC1, miolo #F6F6FA.
    float topoA = listaTopo() + SP_FOCO_AR + SPAG_DY;
    gfx_recorte(SP_X + xp, topoA, SP_W, base - topoA);
    y = topoA - scrollY;
    if (nAg == 0 && agenda_atualizando()) spFim = desenhaEsqueleto(x, SP_Y + 112.0f, 126.0f, 71.0f, 10.0f, "Carregando a agenda…", a);
    else if (nAg == 0) spFim = desenhaAgendaVazia(x, SP_Y + 112.0f, a) + (rede_saude_offline() ? 33.0f : 3.0f);
    for (i = 0; i < nAg; i++) {
      float cab = agAntes(i);
      if (cab > 0.0f) {
        if (y + cab >= topoA && y <= base) agGrupo(x, y, agGrupoDe(agItem(agIdx[i])), i == 0, a);
        y += cab;
      }
      if (spPont && y + SPAG_H >= topoA && y <= base)
        ponteiro_alvo_faixa(SP_X + x + 32.0f, y, 696.0f, SPAG_H, topoA, base, ponteiroLinhaAba, NULL, i, 0);
      if (y + SPAG_H >= topoA && y <= base)
        { linhaArma(i); agLinha(x, y, agItem(agIdx[i]), i, focoDaLinha(i), a); linhaSolta(); }
      y += SPAG_H;
    }
    if (nAg > 0) {
      GfxRect br = { SP_X + x + 32.0f, y + 10.0f, 0, 56.0f };
      agBotao(&br, "aj_calendar-days", i18n("Abrir agenda completa"), animFoco[nAg < SP_MAX ? nAg : 0], a);
      if (spPont) ponteiro_alvo_faixa(br.x, br.y, br.w, br.h, topoA, base, ponteiroLinhaAba, NULL, nAg, 0);
      spFim = y + 10.0f + 56.0f + scrollY;
    }
    spPisoLista = nAg > 0;
    gfx_sem_recorte();
  } else if (aba == SP_ABA_AVISOS) {
    gfx_recorte(SP_X + xp, listaTopo(), SP_W, base - listaTopo());
    avDock(1);
    avisos_lista_desenhar_ptr(SP_X + x + 32.0f, listaTopo() + SP_FOCO_AR - scrollY, 696.0f, a, foco,
                              spPont ? ponteiroLinhaAba : NULL, listaTopo(), base);
    avDock(0);
    spPisoLista = avisos_lista_n() > 1;
    spFim = listaTopo() + SP_FOCO_AR + (avisos_lista_n() > 0 ? avDockY(avisos_lista_linhas()) : 60.0f)
          + (avisosConf ? 42.0f : avisoUnico() ? -14.0f : 0.0f);
    gfx_sem_recorte();
  } else if (aba == SP_ABA_SOCIAL) {
    gfx_recorte(SP_X + xp, listaTopo(), SP_W, base - listaTopo());
    y = listaTopo() + SP_FOCO_AR - scrollY;
    // O BLOCO DE TEXTO ROLA COM A LISTA, e nao fica preso no topo: ele explica
    // a lista que vem logo abaixo, e um texto fixo com linhas passando por
    // baixo dele leria como duas telas empilhadas.
    if (painelAmigos() && perguntandoAlcance()) amigosPergunta(SP_X + x + SP_AM_PAD, y, a);
    else if (!bannerVisto && (consentindo() || perguntandoAlcance())) {
#ifdef NV_TOUCH_UI
      if (telefoneui_ativo()) socialPerguntaTelefone(x, y, a, perguntandoAlcance());
      else
#endif
      socialPergunta(x, y, a, perguntandoAlcance());
    }
    y += socialTopo();
    for (i = 0; i < nSocial; i++) {
      float alt = socialAlt(i), cab = socialAntes(i), yv, av;
      int g = socialIni(i);
      if (cab > 0.0f) {
        if (bannerVisto && i == 2 && (consentindo() || perguntandoAlcance())) socialPergunta(x, y, a, perguntandoAlcance());
        else if (!painelAmigos() && y + cab >= listaTopo() && y <= base) desenhaSocialCab(i, x, y + cab - socialCab(i), a);
        y += cab;
      }
      // Os alvos da mesma fila desenham na altura do primeiro.
      yv = g == i ? y : y - socialAlt(g);
      av = g == i ? alt : socialAlt(g);
      // Fora da janela nao custa texto nem textura — mesma razao da lista de
      // Salvos logo abaixo.
      if (yv + av >= listaTopo() && yv <= base) {
        if (painelAmigos() && amigosLinha(i, x, y, a)) {
          y += alt + SPS_GAP;
          continue;
        }
        // Quem tem mais de um alvo registra os seus no proprio desenho.
        if (spPont && g == i && !(i + 1 < nSocial && socialIni(i + 1) == g) &&
            !(telefoneui_ativo() && (social[i].tipo == SPS_PEDIDO || social[i].tipo == SPS_ALCANCE)))
          ponteiro_alvo_faixa(SP_X + x + SP_LINHA_X, y, SP_LINHA_W, alt, listaTopo(), base,
                              ponteiroLinhaAba, NULL, i, 0);
        linhaArma(i);
        switch (social[i].tipo) {
          case SPS_JUNTOS: desenhaSessao(i, x, yv, a, agora); break;
          case SPS_JUNTOS_X: break;   /* desenhado com o cartao */
          case SPS_REC_MAIS: desenhaRecMais(i, x, yv, a); break;
          case SPS_REC:
            if (recEstante()) { if (g == i) desenhaRecEstante(g, x, yv, a); }
            else desenhaRecLinha(i, social[i].idx, x, yv, a, agora);
            break;
          case SPS_SUG: desenhaSugLinha(i, social[i].idx, x, y, a, agora); break;
          case SPS_PEDIDO: desenhaPedidoLinha(i, social[i].idx, x, y, a, agora); break;
          case SPS_AMIGO: desenhaAmigoLinha(i, social[i].idx, x, y, a, agora); break;
          case SPS_ENCONTRAR: desenhaPorta(i, x, yv, alt, a); break;
          case SPS_ADICIONAR:
            desenhaPilula(i, x, yv, a, "aj_search", "Encontrar ou adicionar amigo");
            break;
          case SPS_JUNTOS_CODIGO: desenhaPilula(i, x, yv, a, "aj_users", "Entrar com código"); break;
          case SPS_GRUPO_ESCOLHER: desenhaPilula(i, x, yv, a, "aj_users", "Escolher em grupo"); break;
          case SPS_MAIS: desenhaPilula(i, x, yv, a, "aj_plus", "Ver mais pessoas"); break;
          case SPS_APARECER: desenhaAparecer(i, x, yv, alt, a); break;
          case SPS_CONSENT_NAO: case SPS_CONSENT_SIM:
          case SPS_ALC_0: case SPS_ALC_1: case SPS_ALC_2:
            desenhaResposta(i, x, yv, a);
            break;
#if SP_V2
          case SPS_ALCANCE: desenhaAlcanceSeg(i, x, y, alt, a); break;
          case SPS_VISIVEL: desenhaVisivel(i, x, y, a); break;
          case SPS_NOME: desenhaPrevia(i, x, y, alt, a, agora); break;
          case SPS_IDENT:
          case SPS_SIMKL:
          case SPS_LETTERBOXD:
            desenhaConta(i, x, y, alt, a, agora);
            break;
#endif   // sem SP_V2 essas linhas nem existem (reconstruirSocial)
          default: break;
        }
        linhaSolta();
      }
      y += alt + SPS_GAP;
    }
    spPisoLista = 0;
    spFim = y + scrollY + (consentindo() ? 134.0f : perguntandoAlcance() && !painelAmigos() ? 151.0f : -8.0f);
    gfx_sem_recorte();
  } else if (salvosCarregando()) {
    spPisoLista = 0;
    spFim = desenhaSalvosCarregando(x, a); gfx_sem_recorte();
  } else if (filtroVazio()) {   /* D2-04: a secao vazia, sozinha */
    const char *cat = sorg_categoria_nome_id(catFiltro);
    char rot[SORG_NOME_MAX + 8];
    y = listaTopo() + SP_FOCO_AR;
    if (acharModo() && acharTxt[0]) {
      char m[160];
      snprintf(m, sizeof m, i18n("Nada com “%s” nos seus Salvos."), acharTxt);
      dkTexto(21, 500, m, NV_C_TEXT_PRIMARY, SP_X + x + 32.0f, y, SP_INTERNO_D2, a);
      dkTexto(21, 400, i18n("Tente outra parte do nome."), NV_C_GLASS_FG_66, SP_X + x + 32.0f, y + 33.0f, SP_INTERNO_D2, a);
      spPisoLista = 0; spFim = y + 33.0f + 26.0f;
      gfx_sem_recorte();
      return;
    }
    snprintf(rot, sizeof rot, "%s \xc2\xb7 0", cat ? cat : i18n("Sem categoria"));
    dkTexto(21, 500, rot, NV_C_TEXT_PRIMARY, SP_X + x + 32.0f, y, SP_INTERNO_D2, a);
    dkTexto(21, 400, i18n("Nenhum título nesta categoria."), NV_C_GLASS_FG_66, SP_X + x + 32.0f, y + 33.0f, SP_INTERNO_D2, a);
    spPisoLista = 0; spFim = y + 33.0f + 26.0f;
    gfx_sem_recorte();
  } else if (nLinhas == 0) {
    desenhaVazio(x, a);
    spPisoLista = 0;
    spFim = SP_Y + 392.0f + 136.0f;   /* D4-05: painel de 552 */
    if (simklCartao()) {
      desenhaSimklCartao(SP_X + x + 32.0f, SP_Y + 432.0f, a);
      spFim = SP_Y + 432.0f + SP_SIMKL_H + 68.0f;   /* D4-07: painel de 702 */
    }
    gfx_sem_recorte();
  } else {
    // A lista rola dentro da propria janela, com um segundo recorte: o cabecalho
    // fica de fora dele e por isso nunca e coberto por um card subindo.
    gfx_recorte(SP_X + xp, listaTopo(), SP_W, base - listaTopo());
    y = listaTopo() + SP_FOCO_AR - scrollY;

    // OS ROTULOS DAS SECOES, onde montarLayout os pos. A categoria vazia leva
    // a dica de como por algo nela, no lugar das celulas que ainda nao tem.
    // Com um titulo aberto, as secoes ABAIXO dele descem junto com as linhas
    // (o mesmo `extra` do laco de linhas); sem isso o rotulo ("Salvos")
    // ficava na posicao fechada, por cima do cartao aberto.
    { int exs = expIdx();
      float extras = exs >= 0 ? (sorg_estilo() == SORG_ESTILO_LISTA ? expExtra() : expExtraBloco()) : 0.0f;
      for (i = 0; i < nSecoes; i++) {
        float sy = y + secoes[i].y + (exs >= 0 && secoes[i].y > linhas[exs].ly ? extras : 0.0f);
        int mini = gradeMini(), prim = secoes[i].y <= 0.0f;
        float sa = mini ? (prim ? SPQ_SEC_H1 : SPQ_SEC_H) : (prim ? SV_SEC_H1 : SV_SEC_H);
        float sh = sa + (secoes[i].vazia ? SP_VAZIA_H : 0.0f), ry = sy + (prim ? 0.0f : mini ? 8.0f : 16.0f);
        char rot[200];
        if (sy + sh < listaTopo() || sy > base) continue;
        // D1-09: "Continuar · 2" em 21/600 $glass-fg-88. D2-04: o nome da
        // categoria em 21/500 $text-primary com a contagem, zero inclusive.
        if (secoes[i].n > 0 || secoes[i].vazia) snprintf(rot, sizeof rot, "%s \xc2\xb7 %d", i18n(secoes[i].rot), secoes[i].n);
        else snprintf(rot, sizeof rot, "%s", i18n(secoes[i].rot));
        dkTexto(21, mini ? 500 : 600, rot, mini ? NV_C_TEXT_PRIMARY : NV_C_GLASS_FG_88, SP_X + x + 32.0f, ry, SP_INTERNO_D2, a);
        if (listaNovaCat && secoes[i].cat == listaNovaCat) {   /* O8-03: some na proxima visita */
          float lw = dkLargura(21, mini ? 500 : 600, rot), nw = dkLargura(18, 600, i18n("Nova"));
          GfxRect sn = { SP_X + x + 32.0f + lw + 12.0f, ry - 1.0f, nw + 20.0f, 28.0f };
          dkFundo(sn, 14.0f, DK_COR(0x3D, 0xDC, 0x84, 0x29), a);
          dkTextoEm(18, 600, i18n("Nova"), DK_COR(0x8F, 0xEB, 0xC0, 0xFF), sn.x + 10.0f, sn.y, sn.h, 0.0f, a);
        }
        if (secoes[i].vazia)
          dkTexto(21, 400, i18n("Nenhum título nesta categoria."), NV_C_GLASS_FG_66, SP_X + x + 32.0f, ry + 33.0f, SP_INTERNO_D2, a);
      }
    }
    { int estilo = sorg_estilo();
      int ex = expIdx();
      int lista = estilo == SORG_ESTILO_LISTA;
      /* atualizacao 15/12 §3: troca de estilo por dissolucao em 240 ms com
         1-(1-t)^3: o layout antigo sai enquanto o novo entra. Foco logico ja
         no alvo. Reduzido: direto (montarLayout nao guarda o antigo). */
      float aEst = 1.0f;
      if (geoVelhaT0) {
        float t = (float)(SDL_GetTicks() - geoVelhaT0) / 240.0f;
        if (t >= 1.0f || ajustes_animacoes_reduzidas() || geoVelhaN != nLinhas) geoVelhaT0 = 0;
        else aEst = 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);
      }
      if (geoVelhaT0 && aEst < 1.0f) {
        float av = a * (1.0f - aEst);
        for (i = 0; i < nLinhas; i++) {
          SPLinha guarda = linhas[i];
          float cy = y + geoVelha[i].ly;
          if (cy + geoVelha[i].lh < listaTopo() || cy > base) continue;
          linhas[i].lx = geoVelha[i].lx; linhas[i].ly = geoVelha[i].ly;
          linhas[i].lw = geoVelha[i].lw; linhas[i].lh = geoVelha[i].lh;
          if (geoVelhaEstilo == SORG_ESTILO_GRADE) desenhaCelulaGrade(i, x, cy, av);
          else if (geoVelhaEstilo == SORG_ESTILO_PAISAGEM) desenhaCelulaPaisagem(i, x, cy, av);
          else { linhaDono = 1; desenhaLinha(i, x, cy, av); linhaDono = 0; }
          linhas[i] = guarda;
        }
      }
      float extra = ex >= 0 ? (lista ? expExtra() : expExtraBloco()) : 0.0f;
      // Em cartazes, o que tem foco e pintado por ultimo: cresce por cima dos vizinhos.
      for (int passe = lista ? 1 : 0; passe < 2; passe++) for (i = 0; i < nLinhas; i++) {
        if (!lista && (i < SP_MAX && animFoco[i] > 0.004f) != passe) continue;
        float cy = y + linhas[i].ly +
                   (ex >= 0 && (lista ? i > ex : linhas[i].fila > linhas[ex].fila) ? extra : 0.0f);
        // Fora da janela nao custa texto nem textura: numa lista de 200 titulos
        // rasterizar as 195 invisiveis estouraria o orcamento de linhas por
        // quadro de text.c e as visiveis sairiam EM BRANCO (ver ctxmenu.c).
        if (cy + linhas[i].lh < listaTopo() || cy > base) continue;
        { GfxRect ra = lista ? linhaIlhaRet(x, cy, linhas[i].lh)
                             : (GfxRect){ SP_X + x + SP_PAD + linhas[i].lx, cy, linhas[i].lw, linhas[i].lh };
          if (listaNovaCat && linhas[i].cat == listaNovaCat && !ajustes_animacoes_reduzidas() && agora - listaNovaT < 1700u) {
            float v = 1.0f - (float)(agora - listaNovaT) / 1700.0f;
            gfx_anel((GfxRect){ ra.x - 3.0f, ra.y - 3.0f, ra.w + 6.0f, ra.h + 6.0f }, 21.0f / (fminf(ra.w, ra.h) + 6.0f), 3.0f,
                     GFX_TOK_RGB(NV_C_PRESSURE_OK), v * v * (3.0f - 2.0f * v) * a);
          }
#ifdef NV_TOUCH_UI
          if (spPont && (!telefoneui_ativo() || !ctx_inline_painel_ativo()))
#else
          if (spPont)
#endif
          ponteiro_alvo_faixa(ra.x, ra.y, ra.w, ra.h, listaTopo(), base, ponteiroTitulo, NULL, i, 0); }
        // Com o menu aberto (D2-05) os outros cartoes ficam a 66 %.
        { float ai = ((ex >= 0 && i != ex) ? a * (1.0f - 0.34f * ctx_inline_t()) : a) * aEst;
        if (estilo == SORG_ESTILO_GRADE) desenhaCelulaGrade(i, x, cy, ai);
        else if (estilo == SORG_ESTILO_PAISAGEM) desenhaCelulaPaisagem(i, x, cy, ai);
        else { linhaArma(i); desenhaLinha(i, x, cy, ai); linhaSolta(); } }
      }
      if (ex >= 0 && !lista) {
        float passo = gradeMini() ? SPQ_PASSO : estilo == SORG_ESTILO_GRADE ? SPG_PASSO : SPP_PASSO;
        desenhaBlocoAberto(ex, x, y + linhas[ex].ly + passo - 12.0f, a);
      }
      spPisoLista = 1;
      spFim = listaTopo() + SP_FOCO_AR + alturaConteudo + extra +
              (lista || gradeMini() ? -6.0f : 30.0f);   /* D1-01: painel de 904; na grade o titulo passa da celula */
      if (simklCartao()) {
        float cy = y + alturaConteudo + extra + 24.0f;
        if (cy < base && cy + SP_SIMKL_H > listaTopo()) desenhaSimklCartao(SP_X + x + 32.0f, cy, a);
        spFim += 24.0f + SP_SIMKL_H + 40.0f;
      }
    }
    gfx_sem_recorte();
  }
  // O esvanecer da base mora sobre o material do painel: fora dele (corpoAnt) nao ha o que cobrir.
  if (!painelAmigos() && !gfx_mini_ativo())
    spDesenhaFadeInferior(xp, base, spAltura(), a, ajustes_vidro() != 0, spUltimoBlurUsado);
}
// Pinta o corpo que esta saindo, antes de ele mudar. O alvo tem sempre o tamanho do
// painel inteiro: correndo pelas abas nenhuma textura e recriada.
static void corpoAntGuardar(void) {
  float esc = gfx_px_por_unidade(), grupo = gfx_opacidade_grupo;
  int pont = spPont;
  corpoAntA = trocaEntra();
  corpoAntTem = 0;
  if (gfx_mini_ativo() || gfx_snap_ativo()) return;
  if (!gfx_mini_alvo(&corpoAnt, (int)(SP_W * esc + 0.5f), (int)(SP_H * esc + 0.5f))) return;
  gfx_mini_comecar(&corpoAnt, SP_X, SP_Y, esc);
  gfx_opacidade_grupo = 1.0f; spPont = 0;
  desenharCorpo(0.0f, 0.0f, 1.0f, SDL_GetTicks());
  gfx_opacidade_grupo = grupo; spPont = pont;
  if (!gfx_mini_ativo()) return;
  gfx_mini_terminar();
  corpoAntTem = 1;
}

const char *spainel_foco_social(void) {
  if (aba != SP_ABA_SOCIAL || foco < 0 || foco >= nSocial) return "";
  switch (social[foco].tipo) {
    case SPS_PEDIDO: return "pedido";
    case SPS_ENCONTRAR: return "encontrar";
    case SPS_JUNTOS_CODIGO: return "juntos_codigo";
    case SPS_GRUPO_ESCOLHER: return "grupo_escolher";
    case SPS_CONSENT_NAO: return "consent_aparecer_nao";
    case SPS_CONSENT_SIM: return "consent_aparecer_sim";
    case SPS_ALC_0: return "consent_ninguem";
    case SPS_ALC_1: return "consent_amigos";
    case SPS_ALC_2: return "consent_amigos2";
    case SPS_ALC_OK: return "consent_concluir";
    case SPS_ADICIONAR: return "adicionar";
    case SPS_NOME: return "previa";
    case SPS_ALCANCE: return "alcance";
    case SPS_IDENT: return "trakt";
    case SPS_SIMKL: return "simkl";
    case SPS_LETTERBOXD: return "letterboxd";
    case SPS_APARECER: return "aparecer";
    case SPS_AMIGO: return "amigo";
    case SPS_REC: return "rec";
    case SPS_SUG: return "sug";
    case SPS_MAIS: return "mais";
    default: return "outra";
  }
}

int spainel_n_continuar(void) { if (listaVelha()) reconstruir(); return nCont; }

// THE SHELL FOR OTHER SIDEBARS (Watch Together on CH+, owner 26/10): the same
// veil, island material, kicker, title, sections and focus rows as above, so a
// second sidebar never drifts from this one. No tabs, no list of its own.
void spainel_lateral(float e, const char *kick, const char *titulo, SpLateralCorpo corpo, void *u) {
  float x = (1.0f - e) * (NV_TELA_W - SP_X);
  GfxRect p = { SP_X + x, SP_Y, SP_W, SP_H };
  const int vid = ajustes_vidro();
  if (e < 0.002f) return;
  ESCALA_INI();
  { ESCALA_REAL_INI();
    gfx_cor((GfxRect){ 0, 0, NV_LAYOUT_REAL_W, 1080.0f }, 0.0f,
            GFX_TOK_RGB(NV_C_BG_NEUTRAL), SP_VEU * e);
    ESCALA_REAL_FIM(); }
  gfx_vidro_cobrir();
  gfx_sombra_caixa_sob(p, SP_RAIO, 0.0f, 20.0f, 60.0f, (unsigned)(102.0f * anim_clamp(e, 0.0f, 1.0f)),
                       vid ? 0.0f : e);
  if (vid) {
    gfx_vidro_folha(p, dkRaio(p, SP_RAIO), e);
    dkFundo(p, SP_RAIO, NV_C_GLASS_MODAL, e);
  }
  else painelSolido(p, SP_RAIO, e);
  dkAro(p, SP_RAIO, 1.0f, NV_C_GLASS_SEG, e);
  gfx_recorte(p.x, p.y, p.w, p.h);
  dkTexto(20, 500, i18n(kick), NV_C_GLASS_FG_66, p.x + SP_PAD, SP_Y + 32.0f, SP_INTERNO, e);
  dkTitulo(40, 700, i18n(titulo), NV_C_GLASS_FG, p.x + SP_PAD, SP_Y + 66.0f, SP_INTERNO, -0.7f, e);
  { float ty = SP_Y + 120.0f;
    corpo((GfxRect){ p.x + SP_PAD, ty, SP_INTERNO, SP_Y + SP_H - 24.0f - ty }, e, u); }
  gfx_sem_recorte();
  ESCALA_FIM();
}

float spainel_lateral_secao(GfxRect area, float y, const char *rotulo, float a, int primeira) {
  desenhaSecao(area.x - SP_PAD, y, rotulo, a, primeira);
  return secaoAlt(primeira);
}

void spainel_lateral_linha(GfxRect area, float y, float h, float f, float a) {
  GfxRect r = { area.x - SP_PAD + SP_LINHA_X, y, SP_LINHA_W, h };
  superficieItem(r, SP_LINHA_RAIO / r.h, f, a);
  dkPapel = 0.0f;   // quem empresta a linha escreve com a propria tinta
}
