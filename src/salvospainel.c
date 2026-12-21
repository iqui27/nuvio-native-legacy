#include "sense_movimento.h"
#include "amigoslista.h"
#include "ilha.h"
#include "senseacao.h"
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
#include "anos.h"
#include "desktop_native.h"
#include "home.h"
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
#include "ponteiro.h"
#include "rolagemtoque.h"
#include "idioma.h"
#include "botoes.h"
#include "socialvis.h"
#include "juntos.h"
#include "juntosui.h"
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
static int painelAmigos(void);
#define SP_X          (painelAmigos() ? (float)NV_SP_TV_SAFE : NV_TELA_W - SP_W - NV_SP_COLUMNS)
#define SP_W          telefoneui_largura(MODAL21_FOLHA_LISTA_W, NV_TELA_W, NV_SP_COLUMNS)
#define SP_Y          (painelAmigos() ? (float)NV_SP_TV_SAFE : (float)NV_SP_COLUMNS)
#define SP_TETO_BASE  (NV_TELA_H - (float)NV_SP_TV_SAFE)
#define SP_H_MAX      992.0f   /* D1: teto em y1032 (992) */
#define SP_H_MIN      280.0f
#define SP_H          SP_H_MAX
#define SP_RAIO        38.0f   /* atualizacao 15/12 §1: raio 38 */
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
#define SP_LINHA_INT_X (SP_LINHA_X + SP_LINHA_PADX)
#define SP_LINHA_INT_W (SP_LINHA_W - SP_LINHA_PADX * 2.0f)
#define SP_LINHA_RAIO   20.0f   /* v2: $r-tile 20 */
// Keep the summary and title below the top tab row.
// D1 DA PRANCHA (VdQGs; dono, 14/12/2026): kicker e titulo no topo, as abas
// em icones NA MESMA LINHA do titulo, alinhadas a direita.
// Com kicker (vgCDw): kicker y72, titulo y101, abas y99. Sem (MCmkG): 77/75.
static int spComKicker;
#define SP_KICK_Y      (SP_Y + 32.0f)
#define SP_TIT_Y       (SP_Y + (spComKicker ? 61.0f : 37.0f))
// ABAS. Elas so existem quando o servico de recomendacoes foi compilado
// (recomenda_ativo); sem ele o painel e exatamente o que era, sem uma linha a
// mais de cromo para uma funcao que nao existe naquele pacote.
// Keep all destinations and tab editing in the same navigation order.
#define SP_ABAS_Y      (SP_Y + (spComKicker ? 59.0f : 35.0f))   /* pilula de 50 */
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
/* atualizacao 15/12 §1 (FIqiM): sem kicker; chips em y152 (local 112),
   conteudo em y222 (local 182). */
#define SP_LISTA_Y     (SP_Y + 102.0f)
// ALTURA PELO CONTEUDO (D1 ZaUJW, regra geral): cada aba mede onde o conteudo
// termina (spFim/senseFim, sem a rolagem) e o painel fica com esse fim + 24,
// piso 360 (624 em lista ou grade que rola), teto 992. spAltAtual anda ate o
// alvo em ~240 ms (spainel_atualizar); reduzido: na hora. A base da lista e o
// fundo do painel menos os 24 livres.
static float spAltura(void);
static float spAlturaAlvo(void);
static float painelAltura(void);
static float senseFim, spFim, spAltAtual = SP_H;
static int spPisoLista;
#define SP_LISTA_BASE  (SP_Y + spAltura() - 24.0f)
static void agBotao(GfxRect *r, const char *ic, const char *rot, float f, float a);
// O ARO DE FOCO (2 px claro) so aparece com "Contorno do vidro" ligado (dono,
// 14/12/2026): desligado, o foco e so o preenchimento.
#define spAroFoco(r, raio, w, cr, cg, cb, ca) \
  do { if (ajustes_vidro_contorno()) gfx_anel((r), (raio), (w), (cr), (cg), (cb), (ca)); } while (0)
// A LINHA DE SALVOS: cartaz 2:3 de 64x96 com 18 px de recuo em cima e
// embaixo, a mesma altura de ritmo das linhas do feed (capa 52x76 e 114). O
// cartaz de 92x138 de antes fazia a aba Salvos parecer outra tela ao lado da
// Atividade.
#define SP_POSTER_W     64.0f   // vgCDw: 64x96
#define SP_POSTER_H     96.0f
#define SP_LINHA_PADY   10.0f   // vgCDw: linha de 116
/* Piloto v2 (DXgyV/dL87H, coesao solido+vidro): linha 696 x 124, padding
   14/16, poster 64 x 96 r12 ($r-compact), texto em x local 98 (16+64+18),
   passo 144 (124 + 20 de ar, o gap do pai vertical da prancha). */
#define SV_LINHA_H     124.0f
#define SV_PAD_V        14.0f
#define SV_PAD_H        16.0f
#define SV_POSTER_W     64.0f
#define SV_POSTER_H     96.0f
#define SV_TEXTO_X      98.0f
#define SV_BARRA_W     200.0f
#define SV_BARRA_H       6.0f
#define SV_SEC_H1       25.0f   /* "Continuar · 2" 16/500 + 8 ate a linha */
#define SV_SEC_H        43.0f   /* + 18 de ar acima nas seguintes */
#define SP_LINHA_SALVO SV_LINHA_H
// O passo e linha + 20 de ar: o gap do pai vertical da prancha v2
// (DXgyV/dL87H). Em repouso as linhas nao tem superficie; o ar entre os
// textos sai do respiro 14/16 de cada uma.
#define SP_PASSO       (SP_LINHA_SALVO + 20.0f)   /* v2: 20 de ar entre linhas */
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
#define SP_TEXTO_X    (SP_PAD + SP_POSTER_W + 16.0f)   /* vgCDw: texto em x1246 */
#define SP_TEXTO_W    (SP_INTERNO - SP_POSTER_W - 16.0f)
// Barra de progresso do card de retomada: o trilho fino do mockup, com o que
// FALTA ao lado ("T3E4 · 43 min restantes"), que e o dado que importa.
#define SP_BARRA_W     168.0f
#define SP_BARRA_LABEL_GAP 14.0f
#define SP_BARRA_H       5.0f
// A LINHA DA ILHA (ver linhaIlhaRet e andaresIlha, mais abaixo).
#define SPI_H         105.0f   // phv02: 12,5 + 27 + 5 + 24 + 5 + 19 + 12,5
#define SPI_H2         92.0f   // dois andares: 18 + 29 + 4 + 23 + 18
#define SPI_AV         48.0f   /* phv02: avatar 48 */
#define SPI_AV_GAP     16.0f   /* texto em x1230 */
#define SPI_CAP_W      62.0f   /* phv02: poster 62x93, raio 10 */
#define SPI_CAP_H      93.0f
#define SPI_CAP_RAIO   10.0f
// A RECOMENDACAO E UM CARTAO DEITADO (dono, F08): arte 16:9 na altura da capa.
#define SPI_CAPD_W    135.0f
#define SPI_FG_R 243
#define SPI_FG_G 242
#define SPI_FG_B 239
// Veus B7: Vidro 42% sobre backdrop desfocado (24 px); Solido 85% sem blur.
#define SP_VEU_VIDRO  0.42f
#define SP_VEU_SOLIDO 0.85f
#define SP_VEU   (ajustes_vidro() ? SP_VEU_VIDRO : SP_VEU_SOLIDO)
// O RASTRO. A linha focada aqui e um bloco inteiro na cor de realce, e nao um
// anel: com a mesma mola nos dois sentidos (95 % em 120 ms) e a tecla presa
// descendo a ~10 linhas/s, duas ou tres linhas acima da focada ainda estavam
// acesas pela metade — uma cauda de pilulas atras do foco. E a explicacao
// mais provavel para o "deixando rastro" do dono (24/09/2026), somada ao
// ritmo irregular de 52 fps; nao foi conferida na TV. A que perde o foco
// apaga em ~50 ms (95 %);
// a que ganha continua na mola do app. A mola e exp(-k*dt): o tempo e o mesmo
// a 60 ou a 30 quadros por segundo.
#define SP_MOLA_DESFOCO 60.0f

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
  // As duas legendas da barra de retomada, montadas na reconstrucao e nao a
  // cada quadro: dependem so do progresso, que so muda com o catalogo (e ai
  // a lista e reconstruida). A rasterizacao ja era cacheada em text.c — o log
  // da C9 dizia "texto 0.0ms em 0 linhas" com o painel aberto —; isto poupa
  // os snprintf e as buscas de i18n de cada linha visivel.
  char  txtRestante[96], txtVisto[96];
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
static float avDockY(int i) { float v; avisos_lista_estilo_dock(1, avisosCol); avisos_lista_confirmar(avisosConf); v = avisos_lista_y(i, foco); avisos_lista_estilo_dock(0, 0); avisos_lista_confirmar(0); return v; }
static float avDockH(int i) { float v; avisos_lista_estilo_dock(1, avisosCol); avisos_lista_confirmar(avisosConf); v = avisos_lista_altura_linha(i, foco); avisos_lista_estilo_dock(0, 0); avisos_lista_confirmar(0); return v; }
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
       SPS_MAIS, SPS_JUNTOS, SPS_JUNTOS_X, SPS_JUNTOS_CODIGO, SPS_GRUPO_ESCOLHER, SPS_ALC_OK };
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
#define SPS_ALC_TOPO 205.0f   // medido na captura com o corpo da ilha (19/27)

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
// AGENDA: indices em agenda_lista() dos proximos episodios, mais a linha final
// "Abrir a agenda completa". So entram series com data de estreia de hoje em
// diante; o resto (sem data, encerradas) e assunto da tela Agenda.
#define SPAG_MAX 24
#define SPAG_H    96.0f   /* D1-13 YLor7: linha de 96 (cartao 654x89) */
#define SPAG_GRUPO 48.0f  /* cabecalho "ESTA SEMANA" */
#define SPAG_DY  (-30.0f) /* a lista nasce em y+112 (YLor7), 30 acima das outras */
#if 0
#define SPAG_H_VELHO 120.0f   // 116 da linha + 4: a mesma da tela Agenda (agendaui)
#endif
#define SPAG_VAZIO_H 150.0f   // o texto de "nada a caminho", antes do botao
static int agIdx[SPAG_MAX];
static int nAg;
static int agVer = -1;
static int temPedidoAgenda, temPedidoExplorar;
// D3/D4: filtro por categoria (-1 = Todas; 0 = Sem categoria; >0 = id) e a
// folha "Gerenciar categorias" (gerLin = linha, n = "Nova categoria";
// gerCol 0 = Renomear, 1 = Excluir).
static int catFiltro = -1, gerCats, gerLin, gerCol;
static int temPedidoGrupo;
// Cabecalho de DATA antes da primeira linha de cada dia (como a tela Agenda):
// altura do cabecalho que precede a linha `i`, 0 quando o dia nao muda.
static float agAntes(int i);
// EDITAR ABAS: `editando` troca a lista por uma folha com uma linha por aba
// (ligar/desligar, subir, descer). `editLin` = linha, `editCol` = botao.
static int editando, editLin, editCol;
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
#define SPS_H_SUG      SPI_H2
#define SPS_H_AMIGO    SPI_H
#define SPS_H_ACAO      72.0f
#define SPS_H_APARECER 104.0f
// AS DUAS PORTAS PARA GENTE NOVA (dono, 06/10: "vamos melhorar esses 2
// botoes"): cartoes com icone num disco, nome e o que cada uma faz — eram
// chips de 56 iguais no fim da lista. Abrem a aba logo abaixo dos pedidos.
#define SPS_H_PORTA     88.0f
// "COMO VOCE APARECE" e "QUEM VE O QUE VOCE ASSISTE" (dono, 06/10: "precisa
// de destaque"): a previa do cartao que os outros veem e o controle de tres
// segmentos, cada um com a frase do que ele faz.
#define SPS_H_PREVIA   128.0f
#define SPS_H_ALCANCE  184.0f
// CONTAS LIGADAS (Trakt, Simkl, Letterboxd): cada servico um cartao com a
// marca, a cor dele quando ligado e a animacao de ligar (identAnim*).
#define SPS_H_CONTA    112.0f
// CONTAS LIGADAS EM UMA FILEIRA (06/10, "tudo mais junto"): tres ladrilhos
// lado a lado e, embaixo, a frase do ladrilho em foco. A altura e da FILEIRA
// e fica na primeira linha do grupo; as outras duas valem 0 (socialAlt).
#define SPS_H_CONTAS   150.0f
#define SPS_CONTA_H     96.0f
// Alturas dos dois blocos de texto que NAO sao linha e por isso nao recebem
// foco: o enunciado da pergunta e a explicacao do estado vazio. Sao constantes
// e nao medidas porque a rolagem precisa delas ANTES do desenho — e as duas
// foram conferidas na captura, que e o unico juiz util aqui.
#define SPS_CONSENT_TOPO 345.0f
#define SPS_VAZIO_TOPO   280.0f

// O INTERRUPTOR DE "APARECER". As medidas sao para TRES METROS, e nao copiadas
// de um telefone.
//
// A conta: numa TV de 55" a 3 m, 80 px ainda deixam a trilha claramente
// distinguivel, mas tiram o peso de um controle de telefone ampliado. Como o
// foco da TV transforma a linha inteira em alvo, o switch pode ser visualmente
// compacto sem reduzir a area de acao.
//
// A bola e 30 px com 5 px de folga de cada lado: continua legivel e deixa a
// capsula respirar sem competir com o titulo.
#define SPS_SW_W        80.0f
#define SPS_SW_H        40.0f
#define SPS_SW_PAD       5.0f
#define SPS_SW_BOLA    (SPS_SW_H - SPS_SW_PAD * 2.0f)
#define SPS_SW_GAP      24.0f   // do fim do texto ate a trilha
// VAO EXTRA ANTES DO INTERRUPTOR. Os 18 px de SPS_GAP separam linhas do MESMO
// tipo; aqui a lista de gente e de acoes acaba e comeca um ajuste que fica.
// Sao 10 px, e nao um cabecalho de secao: um rotulo ali repetiria o titulo da
// propria linha, que e exatamente o ar de formulario que se quer evitar.
#define SPS_SEP_APARECER 10.0f
// A linha da Atividade: rosto, cartaz e tres linhas de texto. MAIOR que a
// linha da ilha (dono, 03/10: "na aba activity eu to achando muito pequeno o
// poster; vamos tentar primeiro aumentando o texto e o poster"): capa 72x106
// em vez de 52x76 e o texto na escala _L da lista com capa dos Salvos.
#define SPA_H        142.0f
#define SPA_AV        60.0f
#define SPA_CAP_W     72.0f
#define SPA_CAP_H    106.0f
#define SPA_CAP_RAIO  11.0f
// A cadeia sob a linha do amigo: a pilula (SVD_CHIP_H) e o ar ate ela.
#define SPS_CADEIA_H    0.0f   // a cadeia virou o terceiro andar da linha

static int aberto, foco, marcaCatN = -1;
static float entrada, scrollY;
// O MOVIMENTO e o da ilha (movimento.h). `entradaP` e a mola da abertura SEM
// recorte (o repique e o "pulo" da forma); `entrada` e a mesma coisa em 0..1.
static float entradaP, entradaV;
// B0-M1.3 (Fluxo 06): entrada 280 ms (ENTRA06), saida 200 ms (SAI06), veu/blur
// 200 ms linear; em movimento reduzido caixa/veu imediatos + fade 120 ms.
#define SP_MOV_ENTRA_MS    280u
#define SP_MOV_SAI_MS      200u
#define SP_MOV_VEU_MS      200u
#define SP_MOV_REDUZIDO_MS ((uint32_t)NV_MOTION_FADE_REDUCED_MS)
#define SP_MOV_DESLIZE_PX  64.0f
#define SP_MAIS_ENTRA_MS   160u
#define SP_MAIS_SAI_MS     120u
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

// Menu "Mais" interno de Salvos (B7-07 / B7-08): sempre solido (0 blur) nos
// dois materiais, 704x216 (3 itens) ou 704x152 (2 itens sem progresso),
// ancorado sob o item real (invertendo acima se faltar espaco ate y=1032) e
// com foco exclusivo em Categoria (zero 2o foco ativo atras).
enum {
  SP_MAIS_CATEGORIA = 0,
  SP_MAIS_REMOVER,
  SP_MAIS_TIRAR_CONT,
  SP_MAIS_MAX
};
#define SP_MAIS_PAD_X   12.0f
#define SP_MAIS_PAD_Y   16.0f
#define SP_MAIS_ROW_H   ((float)NV_CTRL_H)
#define SP_MAIS_GAP      8.0f
#define SP_MAIS_PASSO   (SP_MAIS_ROW_H + SP_MAIS_GAP)
#define SP_MAIS_ANC_GAP  8.0f
#define SP_MAIS_RAIO    ((float)NV_R_CONTAINER)
#define SP_MAIS_ROW_R   ((float)NV_R_CARD)
static int      maisAberto;
static int      maisFoco;
static int      maisN;
static int      maisAcoes[SP_MAIS_MAX];
static int      maisItemIdx = -1;
static int      maisInvertido;
static char     maisImdb[24];
static char     maisTitulo[160];
static char     maisPoster[NV_ARTE_URL_MAX];
static char     maisMeta[96];
static int      maisSerie, maisNota, maisProgresso, maisTemp, maisEp, maisRestante;
static Faixa06  maisFade;
static float    maisAnim[SP_MAIS_MAX];
static GfxRect  maisRectAtual;
static int      maisSolidoUsado;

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
static void maisFecharImediato(void) {
  maisAberto = 0;
  maisFade = (Faixa06){ 0.0f, 0.0f, movClock, 0u, LINEAR06 };
  maisN = 0;
}
static float spPainelDx(void);
// TROCA DE ABA (e de/para a folha Editar): `trocaT` vai de 0 a 1 na mola do
// corpo; a lista entra deslizando do lado em que a aba nova esta (`trocaDir`),
// o titulo antigo sai para o lado oposto e a pilula do seletor anda ate a aba
// nova na mola da pilula.
static float trocaT = 1.0f, trocaV;
static int trocaDir;
static char tituloAnt[96];
static float pilX, pilXv, pilW, pilWv, pilAlvoX, pilAlvoW;
static int pilIni;     // 0 = a pilula ainda nao tem posicao (cola no alvo)
#define SP_TROCA_DESLIZE 72.0f   // quanto a lista anda ao entrar
#define SP_TITULO_DESLIZE 28.0f
// Velocidade da rolagem de 2a ordem (anim_mola2): partida macia, como na home.
static float velY;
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
static float animFoco[SP_MAX];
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
static int nVisiveis(void);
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
// convida a ligar ("Sua lista do Simkl mora aqui" + Conectar Simkl). E uma
// linha a mais (indice nLinhas, ou 1 no vazio), so a pilula recebe foco.
static int temPedidoSimkl;
int spainel_pediu_simkl(void) { int v = temPedidoSimkl; temPedidoSimkl = 0; return v; }
#define SP_SIMKL_H 174.0f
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
// ESTRUTURA DA PRANCHA D8-11 (MCmkG-props, dono 14/12/2026): blocos de 96/42/
// 96/54/68, grupos separados por 18 e itens de um grupo por 12.
#define SPSENSE_HERO_H      96.0f
#define SPSENSE_CHIP_H      42.0f
#define SPSENSE_PICK_H      96.0f
#define SPSENSE_FOOT_H      54.0f
#define SPSENSE_SAUDE_H    131.0f   /* D8-04/05: cartao de aviso sem botao */
#define SPSENSE_SERV_H      60.0f   /* G82tr: linha 56 + 4 */
#define SPSENSE_GOSTO_H     68.0f
#define SPSENSE_SOFA_H      54.0f
#define SPSENSE_CALIBRAR_H 194.0f   /* D8-03 vzlyD */
#define SPSENSE_SAUDE_MAX  (ADDONS_MAX + 4)

enum { SPSR_HERO = 0, SPSR_CHIPS, SPSR_RESUMO, SPSR_SERVICO, SPSR_ACOES, SPSR_GOSTO, SPSR_TABELA, SPSR_OUTROS, SPSR_MUDOU };
typedef struct {
  int   tipo;
  int   servIdx;
  float h;
} SpSenseRow;

static int senseHeroCol, senseChip, senseChipCol, senseFootCol, senseSofaCol, senseSaudeCol;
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
static SenseSaudeLinha senseSaude[SPSENSE_SAUDE_MAX];
static float senseSaudeRolar;   /* D8-05: rolagem extra pedida por Baixo sem acao abaixo */
static float topoDe(int i);
static float listaBase(void);
static float listaTopo(void);
static int             senseSaudeN;
static unsigned        senseSaudeRev;
static time_t          senseSaudeUltTs;
static SpSenseRow      senseSaudeRows[SPSENSE_SAUDE_MAX + 5];
static int             senseSaudeRowsN;
static int             senseSaudeAcoesRow = 3;
static char            senseMudouChave[64];
static int             senseMudouHdr;

static SenseMov movimentoCartas = { .alvo = -1 };
static Uint32 senseTrocaT;
static GfxRect senseZoom(GfxRect r, float f, int poster) {
  float ampliacao = f*(poster ? .029f : .018f);
  r.x -= r.w*ampliacao*.5f;
  r.y -= r.h*ampliacao*.5f + f*(poster ? 3 : 1);
  r.w *= 1 + ampliacao;
  r.h *= 1 + ampliacao;
  return r;
}
static float senseAnimFoco(int row) {
  if (row >= 0 && row < SP_MAX) return animFoco[row];
  return (aberto && aba == SP_ABA_SENSE && row == foco) ? 1.0f : 0.0f;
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
      if (senseSaude[i].origem == SENSE_SAUDE_ADDON && senseSaude[i].quarentena && senseSaude[i].chave[0]) {
        snprintf(senseMudouChave, sizeof senseMudouChave, "%s", senseSaude[i].chave);
        break;
      }
    if (!senseMudouChave[0] && farolacao_rede_hdr_desligado_ativo()) senseMudouHdr = 1;
    senseSaudeRows[senseSaudeRowsN++] = (SpSenseRow){ SPSR_HERO, -1, 56.0f };
    senseSaudeAcoesRow = senseSaudeRowsN;
    senseSaudeRows[senseSaudeRowsN++] = (SpSenseRow){ SPSR_RESUMO, -1, 187.0f };
    for (int i = 0; i < senseSaudeN; i++) {
      const SenseSaudeLinha *ln = &senseSaude[i];
      if (ln->estado == SENSE_SAUDE_FORA || ln->estado == SENSE_SAUDE_LENTO || ln->quarentena)
        senseSaudeRows[senseSaudeRowsN++] = (SpSenseRow){ SPSR_SERVICO, i, 74.0f };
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
  if (t == SPSR_HERO || t == SPSR_RESUMO || t == SPSR_MUDOU) return 1;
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
    if (senseAvLin[i].estado == SENSE_SAUDE_FORA || senseAvLin[i].estado == SENSE_SAUDE_LENTO || senseAvLin[i].quarentena) prob = 1;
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
#define SENSE_AVISO_TIPO() (shotAviso >= 0 ? shotAviso : senseAvisoTipo())
#else
#define SENSE_AVISO_TIPO() senseAvisoTipo()
#endif
#define SENSE_AVISO() (SENSE_AVISO_TIPO() != SENSE_AV_NADA)
static int senseNAv(void) { return SENSE_AVISO() + sensePrecisaCalibrar(); }
/* SENSE.md 5: campo, avisos aplicaveis, filtros, conteudo — nos dois formatos. */
static int senseRowAviso(void) { return SENSE_AVISO() ? 1 : -10; }
static int senseRowChips(void) { return 1 + senseNAv(); }
static int senseRowCal(void) { return 1 + SENSE_AVISO(); }
static int senseNLinhas(void) {
  int cal;
  if (senseChip == SPSENSE_CH_SAUDE) {
    if (senseSaudeRowsN <= 0) reconstruirSenseSaude();
    return senseSaudeRowsN;
  }
  cal = senseNAv();
  if (senseSimples()) return 2 + cal + (senseCartasN > 0 ? 1 : 0);
  return 2 + cal + (senseCartasN > 0 ? 1 : 0) + 1 + 1;   /* conteudo, acoes, rodape (D8 NEYGp) */
}

static int sensePrecisaCalibrar(void);
static float senseAntes(int i) {
  // Ritmo da prancha: 18 entre grupos (cartoes, chips, resultados, atalhos,
  // preferencias) e 12 entre itens do mesmo grupo.
  // D8 NEYGp: o campo nasce 90 abaixo do topo da lista (a saudacao mora
  // acima dele), 18 entre os grupos e 16 antes do rodape.
  if (senseChip == SPSENSE_CH_SAUDE) {   /* G82tr: 24 entre grupos, 16 entre cartoes de servico */
    if (i == 0) return senseSimples() ? -14.0f : 26.0f;   /* sem saudacao: o campo 16 abaixo do cabecalho */
    if (i > 0 && i < senseSaudeRowsN && senseSaudeRows[i].tipo == SPSR_SERVICO &&
        senseSaudeRows[i - 1].tipo == SPSR_SERVICO) return 16.0f;
    return 24.0f;
  }
  if (senseSimples()) return i == 0 ? -12.0f : 24.0f;   /* o cartao e os filtros: mesmo ritmo */   /* spq0P: campo 69 abaixo das abas, 24 entre grupos */
  if (i == 0) return 90.0f;
  if (i == 1 || i == 2) return 18.0f;
  if (senseChip == SPSENSE_CH_SAUDE) return 12.0f;
  return i == senseNLinhas() - 1 ? 16.0f : 18.0f;
}

static float senseAltLinha(int i) {
  int cal;
  if (senseChip == SPSENSE_CH_SAUDE) {
    if (senseSaudeRowsN <= 0) reconstruirSenseSaude();
    return (i >= 0 && i < senseSaudeRowsN) ? senseSaudeRows[i].h : 56.0f;
  }
  if (i == 0 && senseFraseVoltou && senseFrase[0]) return (senseSimples() || senseChip == SPSENSE_CH_SAUDE ? 56.0f : 64.0f) + 56.0f;   /* G175v: nota */
  if (senseSimples() && (i == 0 || i == senseRowChips())) return 56.0f;
  if (i == 0) return 64.0f;
  if (i == senseRowAviso()) return 199.0f;   /* d6AEN */
  cal = senseNAv();
  if (sensePrecisaCalibrar() && i == senseRowCal()) return SPSENSE_CALIBRAR_H;
  if (i == senseRowChips()) return 42.0f;
  if (senseCartasN > 0 && i == 2 + cal && senseFmt == SFMT_NEUTRO) return 447.0f;
  if (senseCartasN > 0 && i == 2 + cal)
    return senseFmt == SFMT_DESTAQUE ? 404.0f : senseFmt == SFMT_DUPLA || senseFmt == SFMT_RETOMAR ? 402.0f : 395.0f;
  if (i == senseNLinhas() - 2) return 46.0f;
  return 65.0f;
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
const char *spainel_sense_frase(void) { return senseFrase; }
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
  if (ano > 0) { char ab[8]; snprintf(ab, sizeof ab, "%d", ano); juntar(c->meta, sizeof c->meta, ab); }
  juntar(c->meta, sizeof c->meta, dur);
  juntar(c->meta, sizeof c->meta, c->genero);
}
// A COMPOSICAO: os formatos viaveis com os dados de agora; "outra" pula o
// formato atual e a mesma escolha. Retomar (D8-13) so com uma janela de tempo
// informada nesta sessao, que a Dock ainda nao recebe: nao entra.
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
      if (ci && ci->imdb[0] && ci->poster[0]) { senseCarta(ci, sensePicks[k].indice, sensePicks[k].minutos, &senseCartas[n]); senseCartas[n++].motivo = sensePicks[k].motivo; }
    }
    senseFmt = n > 0 ? SFMT_NEUTRO : SFMT_NENHUM;
    senseCartasN = n;
    if (senseContCol >= n) senseContCol = 0;
    movimentoCartas = (SenseMov){ .alvo = -1 };
    if (outra) senseTrocaT = SDL_GetTicks();
    return;
  }
  // Destaque: o 1o palpite com arte panoramica.
  for (k = 0; k < sensePickN && !nC[SFMT_DESTAQUE]; k++) {
    const CatItem *ci = farolacha_item(&sensePicks[k], sensePickRev);
    if (ci && ci->imdb[0] && ci->backdrop[0]) { senseCarta(ci, sensePicks[k].indice, sensePicks[k].minutos, &cand[SFMT_DESTAQUE][0]); cand[SFMT_DESTAQUE][0].motivo = sensePicks[k].motivo; nC[SFMT_DESTAQUE] = 1; }
  }
  // Climas (f7PxmB): tres palpites com propostas de clima diferentes, na
  // ordem dos palpites; sem genero conhecido o palpite nao entra.
  { int n3 = 0;
    for (k = 0; k < sensePickN && n3 < 3; k++) {
      const CatItem *ci = farolacha_item(&sensePicks[k], sensePickRev);
      SenseCarta c;
      int rep = 0;
      if (!ci || !ci->imdb[0] || !ci->poster[0]) continue;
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
      if (!ci || !ci->naLista || ci->progresso > 0 || strcmp(ci->tipo, "movie") || !ci->imdb[0] || !ci->poster[0]) continue;
      senseGenero(ci, g0, sizeof g0);
      if (!g0[0]) continue;
      for (j = i + 1; j < n; j++) {
        const CatItem *cj = cat_item((j + desl) % n);
        if (!cj || !cj->naLista || cj->progresso > 0 || strcmp(cj->tipo, "movie") || !cj->imdb[0] || !cj->poster[0]) continue;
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
          senseCarta(ci, (i + desl) % n, 0, &cand[SFMT_DUPLA][0]);
          senseCarta(cj, (j + desl) % n, 0, &cand[SFMT_DUPLA][1]);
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
  if (outra) senseTrocaT = SDL_GetTicks();
}
// A fileira de acoes (D8): Outra sugestao, Comparar (dupla/climas com os
// itens validos no catalogo) e Ver mais. Devolve n e preenche os tipos.
enum { SACAO_OUTRA, SACAO_CMP, SACAO_VER };
static int senseAcoes(int *t) {
  int n = 0, k, cmp = (senseFmt == SFMT_DUPLA || senseFmt == SFMT_CLIMAS) && senseCartasN >= 2;
  for (k = 0; k < senseCartasN && cmp; k++) if (senseCartas[k].catIdx < 0) cmp = 0;
  t[n++] = SACAO_OUTRA;
  if (cmp) t[n++] = SACAO_CMP;
  t[n++] = SACAO_VER;
  return n;
}
static int senseRowCont(void) { return senseCartasN > 0 ? 2 + senseNAv() : -1; }
static int senseRowAcoes(void) { return senseSimples() ? -10 : 2 + senseNAv() + (senseCartasN > 0 ? 1 : 0); }
// Ao mudar o catalogo: as cartas que sumiram refazem a composicao.
static void senseValidarCartas(void) {
  int k;
  for (k = 0; k < senseCartasN; k++)
    if (cat_indice_por_imdb(senseCartas[k].imdb) < 0) { senseCompor(0); return; }
}

static void senseSelecionarChip(int ch) {
  if (ch < 0 || ch >= SPSENSE_CH_N) return;
  senseChip = ch;
  senseChipCol = ch;
  sensePickSeed += 2654435769u;
  reconstruirSense();
  senseCompor(0);
  scrollY = 0.0f;
  velY = 0.0f;
  /* D8-05: ao entrar na Saude o foco vai a Diagnosticar */
  senseSaudeRolar = 0.0f;
  if (ch == SPSENSE_CH_SAUDE) { foco = senseSaudeAcoesRow; senseSaudeCol = 0; }
}

static void okSense(void) {
  int nl = senseNLinhas();
  if (foco < 0 || foco >= nl) return;
  if (foco == 0) {
    sensePedido = (senseHeroCol == 0 || senseSimples()) ? (senseFrase[0] ? SP_SENSE_FRASE : SP_SENSE_PEDIR) : SP_SENSE_PERGUNTAS;
    sensePedidoArg = senseChip;
    aberto = 0;
    return;
  }
  if (foco == senseRowChips()) {
    if (senseSimples()) {
      /* spq0P: a 1a pilula e "Me ajuda a escolher?" (escolha guiada O7) */
      if (senseChipCol == 0) { sensePedido = SP_SENSE_PERGUNTAS; sensePedidoArg = 0; aberto = 0; return; }
      senseSelecionarChip(senseChipCol - 1);
      senseChipCol = senseChip + 1;
      return;
    }
    senseSelecionarChip(senseChipCol);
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
      senseChipCol = senseSimples() ? senseChip + 1 : senseChip;   /* o filtro ativo */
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
      if (senseFmt == SFMT_DESTAQUE && senseContCol == 1) { senseWhy = !senseWhy; senseWhyT = SDL_GetTicks(); return; }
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
      if (t[c] == SACAO_OUTRA) {
        sensePickSeed += 2654435769u;
        reconstruirSense();
        senseCompor(1);
        { int t2[3], n2 = senseAcoes(t2); if (senseFootCol >= n2) senseFootCol = 0; }
        return;
      }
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
    if (foco == senseRowAcoes() + 1) {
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
static unsigned marcaRevCat, marcaRevSalvos, marcaRevOrg, marcaRevRet;
static int reconstrucoes, fundosPintados, marcaFonte = -1;
int spainel_n_reconstrucoes(void) { return reconstrucoes; }
int spainel_n_fundos(void) { return fundosPintados; }
static int listaVelha(void) {
  sorg_carregar();   // troca de perfil sobe a revisao da organizacao
  return marcaFonte != ajustes_fonte_biblioteca() || marcaCatN < 0 || sorg_revisao() != marcaRevOrg || cat_revisao_itens() != marcaRevCat ||
         salvos_revisao() != marcaRevSalvos || cat_n() != marcaCatN ||
         cw_retido_rev() != marcaRevRet;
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
static void legendasDaBarra(SPLinha *l);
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
  for (i = 0; i < nLinhas; i++) { legendasDaBarra(&linhas[i]); linhas[i].orig = i; }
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
  if (foco >= 0 && foco >= nLinhas) foco = nLinhas > 0 ? nLinhas - 1 : 0;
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
typedef struct { float y; char rot[SORG_NOME_MAX + 8]; int vazia, n; } SPSecao;
static SPSecao secoes[SP_SECOES_MAX];
static int nSecoes;
static float alturaConteudo;

// As medidas dos tres estilos. A coluna util e SP_INTERNO (696).
//   LISTA     a de sempre: cartaz 92x138 e texto ao lado, passo SP_PASSO.
//   GRADE     4 cartazes por fila, 159x238, titulo embaixo. 4 e nao 5: a 3 m,
//             um cartaz de 130 px ja nao deixa ler o titulo de baixo.
//   PAISAGEM  2 cartoes 16:9 por fila, 338x190, titulo e linha de apoio.
// D2-02 (E5vOSP): grade de 3 colunas de 212 a 30 uma da outra, cartaz
// 212x318 (raio 14) e titulo 21/600 10 abaixo; fileira a cada 377. D2-03
// (A28yM4): paisagem de 2 colunas de 336 a 24, arte 336x189 (raio 14), titulo
// 21/600 em +199 e apoio 16/500 #C1CBD9 em +234; fileira a cada 277. As duas
// usam a coluna de 696 da prancha (x+32), e nao o recuo de 46 da lista.
#define SPG_COLS        3
#define SPG_VAO        30.0f
#define SPG_W         212.0f
#define SPG_POSTER_H  318.0f
#define SPG_H         353.0f
#define SPG_PASSO     377.0f
#define SPP_COLS        2
#define SPP_VAO        24.0f
#define SPP_W         336.0f
#define SPP_IMG_H     189.0f
#define SPP_H         253.0f
#define SPP_PASSO     277.0f
#define SPC_DX        (32.0f - SP_PAD)   /* grade/paisagem: coluna de x+32 */
// Altura da dica de uma categoria vazia, abaixo do rotulo.
#define SP_VAZIA_H     64.0f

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
  float w = SP_INTERNO, h = SP_LINHA_SALVO, passo = SP_PASSO, vao = 0.0f, y = 0.0f;
  if (estilo == SORG_ESTILO_GRADE) { cols = SPG_COLS; w = SPG_W; h = SPG_H; passo = SPG_PASSO; vao = SPG_VAO; }
  else if (estilo == SORG_ESTILO_PAISAGEM) { cols = SPP_COLS; w = SPP_W; h = SPP_H; passo = SPP_PASSO; vao = SPP_VAO; }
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
          y += (y <= 0.0f ? SV_SEC_H1 : SV_SEC_H) + SP_VAZIA_H;
        }
      if (catVazias && g < SORG_CAT_MAX) proximaCat = g + 1;
      novaSecao(y, g, 0);
      y += y <= 0.0f ? SV_SEC_H1 : SV_SEC_H;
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
      y += (y <= 0.0f ? SV_SEC_H1 : SV_SEC_H) + SP_VAZIA_H;
    }
  alturaConteudo = y;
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
  // Filtro por categoria (D3): so as linhas da categoria escolhida ficam.
  if (catFiltro >= 0 && (catFiltro == 0 || sorg_categoria_indice(catFiltro) >= 0)) {
    int k = 0;
    for (i = 0; i < nLinhas; i++) if (sorg_categoria_de(linhas[i].id) == catFiltro) linhas[k++] = linhas[i];
    nLinhas = k;
  } else catFiltro = -1;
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
static int abaOrdem[SP_ABA_N] = { SP_ABA_SALVOS, SP_ABA_ATIVIDADE, SP_ABA_SOCIAL, SP_ABA_AVISOS, SP_ABA_AGENDA, SP_ABA_SENSE };
static unsigned char abaLiga[SP_ABA_N] = { 1, 1, 1, 1, 1, 0 };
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
static void abasPadrao(void) {
  static const int PADRAO[SP_ABA_N] = {
    SP_ABA_SALVOS, SP_ABA_ATIVIDADE, SP_ABA_SOCIAL, SP_ABA_AVISOS, SP_ABA_AGENDA, SP_ABA_SENSE
  };
  int i;
  for (i = 0; i < SP_ABA_N; i++) {
    abaOrdem[i] = PADRAO[i];
    abaLiga[PADRAO[i]] = (PADRAO[i] == SP_ABA_SENSE) ? 0 : 1;
  }
}
static void abasCarregar(void) {
  int p = perfis_ativo(), n = 0, i;
  int visto[SP_ABA_N] = { 0 };
  char *b, *linha, *prox;
  if (p == abaPerfil) return;
  abaPerfil = p;
  abasPadrao();
  abaUltima = -1;   /* D1-01: a ultima aba e do perfil, nunca atravessa troca */
  b = dados_ler(abasArquivo());
  if (!b) return;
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
      abaLiga[i] = (i == SP_ABA_SENSE) ? 0 : 1;
    }
  free(b);
}
static void abasGravar(void) {
  char b[256];
  size_t k = (size_t)snprintf(b, sizeof b, "# nuvio salvos-abas v1\n");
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
  if (aba == SP_ABA_ATIVIDADE) return nAtv;
  if (aba == SP_ABA_AGENDA) return nAg > 0 ? nAg + 1 : (agenda_atualizando() ? 0 : 2);   // + "Abrir a agenda completa"; vazio: Ir para Salvos + Abrir; carregando: nada (D7-04)
  if (aba == SP_ABA_SALVOS && nLinhas == 0) return 1 + simklCartao();     // D4-05: "Abrir o Explorar" (+ Simkl, D4-07)
  if (aba == SP_ABA_SALVOS) return nLinhas + simklCartao();                // D4-06
  return nLinhas;
}

// A BARRA DE OPCOES (Ordenar, Agrupar, Estilo, categorias) mora entre as abas
// e a lista, e empurra a lista SP_OPC_EXTRA para baixo so quando existe.
#define SP_FOCO_BARRA  (-2)
#define SP_OPC_Y     (SP_LISTA_Y + 10.0f)   /* vgCDw: chips em y178 */
#define SP_INTERNO_D2 696.0f
#define SP_OPC_H      44.0f   /* atualizacao 15/12 §1: chips de 44 */
#define SP_OPC_EXTRA (SP_OPC_Y + SP_OPC_H + 12.0f - SP_LISTA_Y)
static int temBarra(void);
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
  return telefoneui_ativo() ? SP_OPC_Y + barraAltura() + 12 : SP_LISTA_Y + SP_OPC_EXTRA;
}
// Dock D1 (B7): sem rodape de atalhos legado; altura dinamica ate y=1032.
static int temRodape(void) {
  // D1 (cBWLB/SEik7): "Dicas só sob demanda; não aparecem sozinhas" — a Dock
  // da prancha nao tem rodape de dicas em nenhuma aba.
  return 0;
}
static float listaBase(void) {
  if (painelAmigos()) return SP_Y + spAltura() - SP_AM_PAD;
  return temRodape() ? (SP_Y + spAltura() - 64.0f) : SP_LISTA_BASE;
}

// 1 enquanto a pergunta de primeira entrada esta na tela.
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
static float socialAlt(int i) {
  if (i < 0 || i >= nSocial) return 0.0f;
  if (painelAmigos()) {
    switch (social[i].tipo) {
      case SPS_GRUPO_ESCOLHER: case SPS_ENCONTRAR: case SPS_NOME: case SPS_APARECER:
      case SPS_ALC_0: case SPS_ALC_1: case SPS_ALC_2: return SP_AM_PASSO;
      case SPS_ALC_OK: return NV_PESSOAS_CONTROLE_H;
    }
  }
  switch (social[i].tipo) {
    case SPS_JUNTOS: return 142;
    case SPS_JUNTOS_X: return NV_CTRL_H;
    case SPS_JUNTOS_CODIGO: return SPS_H_ACAO;
    case SPS_GRUPO_ESCOLHER: return SPS_H_ACAO;
    case SPS_REC:       return 97.0f;   /* OK9s4: linha 81 + 16 */
    case SPS_SUG:       return 76.0f;   /* xlbGl: 68 + 8 */
    case SPS_PEDIDO:    return 84.0f;   /* bFgq2: 76 + 8 */
    case SPS_AMIGO:     return 76.0f +
                          ((social[i].idx >= 0 && social[i].idx < REC_CONTATOS_MAX &&
                            cttCadeia[social[i].idx]) ? SPS_CADEIA_H : 0.0f);
    case SPS_ADICIONAR: return 91.0f;   /* cartao 75 + 16 */
    case SPS_MAIS:      return 76.0f;
    case SPS_ENCONTRAR: return 91.0f;
    case SPS_APARECER:  return SPS_H_APARECER;
    case SPS_ALCANCE:   return 160.0f;  /* OK9s4: cartao de 260 + 16, com a previa */
    case SPS_NOME:      return 116.0f;
    case SPS_IDENT:
    case SPS_SIMKL:
    case SPS_LETTERBOXD:
      return (i > 0 && spsConta(social[i - 1].tipo)) ? 0.0f : SPS_H_CONTAS;
    default:            return SPS_H_CONSENT;
  }
}

// Espaco ANTES da linha `i`, quando houver. Sao dois casos, e so um deles
// carrega texto:
//   SPS_SUG  o cabecalho que separa as recomendacoes das sugestoes. Sem ele,
//            um nome desconhecido apareceria logo abaixo de uma recomendacao
//            de um amigo e leria como remetente.
//   SPS_APARECER  vao mudo. Ver SPS_SEP_APARECER.
// Quem desenha tem de olhar o tipo para saber se escreve o rotulo — um vao
// mudo com o cabecalho das sugestoes por cima seria pior que vao nenhum.
static float socialTopo(void);
#ifdef NV_TOUCH_UI
static float socialPerguntaTelefone(float dx, float y0, float a, int alcance);
#endif
static float socialAntes(int i) {
  // A PRIMEIRA SECAO DA LISTA tem 6 px de ar, e nao 22 (ver SP_SECAO_AR1).
  // Cabecalho de secao da aba (OK9s4): 15/600 #AEB3C0 em caixa alta, 16 de
  // ar em cima e 16 ate a 1a linha (o 1o da lista sem o ar de cima).
  float sh = (i == 0 && socialTopo() <= 0.0f) ? 34.0f : 50.0f;
  if (i < 0 || i >= nSocial) return 0.0f;
  if (painelAmigos()) {
    if (social[i].tipo == SPS_APARECER) return 0.f;
    if (social[i].tipo == SPS_ALC_OK) return SP_AM_PAD - NV_SP_ICON_LABEL;
    if (social[i].tipo == SPS_AMIGO && (!i || social[i - 1].tipo != SPS_AMIGO)) return SP_AM_SECAO;
  }
  if (bannerVisto && i == 2) {
    if (social[i].tipo == SPS_CONSENT_NAO) return SPS_CONSENT_TOPO;
    if (social[i].tipo == SPS_ALC_0) return SPS_ALC_TOPO;
  }
  // POR PESSOA: um rotulo com o nome de quem mandou antes da primeira
  // recomendacao de cada pessoa.
  if (social[i].tipo == SPS_REC && recVista[social[i].idx]) {
    if (i == 0 || social[i - 1].tipo != SPS_REC || !recVista[social[i - 1].idx]) return sh;
    return 0.0f;
  }
  if (social[i].tipo == SPS_REC && sorg_social() == SORG_SOCIAL_PESSOA) {
    if (i == 0 || social[i - 1].tipo != SPS_REC) return sh;
    return strcmp(recs[social[i].idx].de, recs[social[i - 1].idx].de) ? sh : 0.0f;
  }
  // "RECOMENDADOS POR AMIGOS" antes da 1a recomendacao (OK9s4).
  if (social[i].tipo == SPS_REC) return (i == 0 || social[i - 1].tipo != SPS_REC) ? sh : 0.0f;
  if (social[i].tipo == SPS_APARECER) return SPS_SEP_APARECER;
  // As secoes de ajuste ganham rotulo: "Voce para os outros" antes da previa
  // e "Contas ligadas" antes do primeiro servico.
  if (social[i].tipo == SPS_NOME) return 0.0f;   // o cartao abre a aba, sem rotulo
  if (spsConta(social[i].tipo)) return (i == 0 || !spsConta(social[i - 1].tipo)) ? sh : 0.0f;
  // As portas abrem a aba quando nao ha pedido; depois dos pedidos, um vao.
  if (social[i].tipo == SPS_ENCONTRAR) return 0.0f;
  if (social[i].tipo != SPS_SUG && social[i].tipo != SPS_AMIGO && social[i].tipo != SPS_PEDIDO) return 0.0f;
  return (i == 0 || social[i - 1].tipo != social[i].tipo) ? sh : 0.0f;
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
  if (consentindo()) return SPS_CONSENT_TOPO;
  if (painelAmigos() && perguntandoAlcance())
    return SP_AM_LEGENDA + SP_AM_TITULO + alturaAjudaAlcance + 3 * NV_SP_BLOCKS;
  if (perguntandoAlcance()) return SPS_ALC_TOPO;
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
  amigosTv = !telefoneui_ativo() && !layout_desktop_ativo() && !bannerVisto && juntosDispVisto;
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

#if SP_V2
  // VOCE PARA OS OUTROS: a previa de como os amigos te veem e o nivel de
  // quem ve o que voce assiste, num cartao so, ANTES dos pedidos.
  if (amigosTv) {
    social[nSocial++] = (SPSocial){.tipo = SPS_GRUPO_ESCOLHER};
    social[nSocial++] = (SPSocial){.tipo = SPS_ENCONTRAR};
    social[nSocial++] = (SPSocial){.tipo = SPS_NOME};
    social[nSocial++] = (SPSocial){.tipo = SPS_APARECER};
  } else if (nSocial + 1 < SP_SOCIAL_MAX) {
    social[nSocial].tipo = SPS_NOME; social[nSocial].idx = 0; nSocial++;
    social[nSocial].tipo = SPS_ALCANCE; social[nSocial].idx = 0; nSocial++;
  }
#endif
  // OS PEDIDOS ABREM A LISTA: sao a unica coisa da aba que espera uma
  // resposta de quem esta olhando.
  { int np = recomenda_n_pedidos();
    for (i = 0; i < np && nPeds < REC_PEDIDOS_MAX; i++)
      if (recomenda_pedido(i, &peds[nPeds]) && peds[nPeds].pub[0] && !pedJaFeito(peds[nPeds].pub)) nPeds++;
    for (i = 0; i < nPeds && nSocial < SP_SOCIAL_MAX; i++) {
      social[nSocial].tipo = SPS_PEDIDO; social[nSocial].idx = (short)i; nSocial++;
    } }
  // UM BOTAO SO para gente nova: busca por nome/@apelido e codigo de amigo.
  if (!amigosTv && nSocial < SP_SOCIAL_MAX) {
    social[nSocial].tipo = SPS_ENCONTRAR; social[nSocial].idx = 0; nSocial++;
  }
  if (!amigosTv && juntosDispVisto && nSocial < SP_SOCIAL_MAX) {
    social[nSocial].tipo = SPS_JUNTOS_CODIGO; social[nSocial].idx = 0; nSocial++;
  }
  if (!amigosTv && juntosDispVisto && nSocial < SP_SOCIAL_MAX) {
    social[nSocial].tipo = SPS_GRUPO_ESCOLHER; social[nSocial].idx = 0; nSocial++;
  }
  for (i = 0; i < nRecs && nSocial < SP_SOCIAL_MAX; i++) {
    social[nSocial].tipo = SPS_REC; social[nSocial].idx = (short)i; nSocial++;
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
  // QUEM ESTA ASSISTINDO SOBE; os amigos vem ANTES das sugestoes, que sao a
  // parte secundaria e se cortam em amigoslista.h.
  { unsigned char vivo[REC_CONTATOS_MAX];
    int ordem[REC_CONTATOS_MAX], nv, k;
    for (i = 0; i < nCtts; i++) {
      const SvAmigo *am = (cttSv[i] >= 0) ? socialvis_amigo(cttSv[i]) : NULL;
      vivo[i] = (unsigned char)(am && am->agora && am->nTit > 0);
    }
    amigoslista_ordem(vivo, nCtts, ordem);
    for (k = 0; k < nCtts && nSocial < SP_SOCIAL_MAX; k++) {
      social[nSocial].tipo = SPS_AMIGO; social[nSocial].idx = (short)ordem[k]; nSocial++;
    }
    nv = amigoslista_sug_visiveis(nSugs, sugAberto);
    for (i = 0; i < nv && nSocial < SP_SOCIAL_MAX; i++) {
      social[nSocial].tipo = SPS_SUG; social[nSocial].idx = (short)i; nSocial++;
    }
    if (nv < nSugs && nSocial < SP_SOCIAL_MAX) {
      social[nSocial].tipo = SPS_MAIS; social[nSocial].idx = 0; nSocial++;
    } }
  // O INTERRUPTOR FECHA A ABA, e nao mora em Ajustes. Ele responde uma pergunta
  // que so faz sentido olhando para esta lista ("quem me ve?"), e quem quiser
  // mudar de ideia vai procura-lo onde a pergunta foi feita. A alternativa em
  // Ajustes esta descrita no relatorio; as duas podem coexistir.
  // O interruptor fica ANTES das contas: "Contas ligadas" fecha a aba.
  if (amigosTv && nSocial + 1 < SP_SOCIAL_MAX) {
    // Mantém o controle de alcance e a entrada por código acessíveis na lista.
    social[nSocial++] = (SPSocial){.tipo = SPS_ALCANCE};
    social[nSocial++] = (SPSocial){.tipo = SPS_JUNTOS_CODIGO};
  } else if (nSocial < SP_SOCIAL_MAX) {
    social[nSocial].tipo = SPS_APARECER; social[nSocial].idx = 0; nSocial++;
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
  if (i == 0) return SP_SECAO_H1;
  return (atvDia[i] != atvDia[i - 1] || strcmp(atvRot[i], atvRot[i - 1])) ? SP_SECAO_H : 0.0f;
}

static float agAntes(int i) {
  if (i < 0 || i >= nAg) return 0.0f;
  if (i == 0 || agendaui_painel_grupo_de(agenda_lista(agIdx[i])) !=
                agendaui_painel_grupo_de(agenda_lista(agIdx[i - 1])))
    return SPAG_GRUPO;
  return 0.0f;
}

static void reconstruirAgenda(void) {
  int i, n;
  agenda_montar();
  n = agenda_n();
  nAg = 0;
  for (i = 0; i < n && nAg < SPAG_MAX; i++) {
    const AgItem *it = agenda_lista(i);
    int d;
    if (!it || !it->dataProx[0]) continue;
    d = agenda_dias(it->dataProx);
    if (d == AG_SEM_DATA || d < 0) continue;
    agIdx[nAg++] = i;
  }
  agVer = agenda_versao();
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
// Arma a transicao: guarda o titulo de agora (sai) e recomeca a mola do corpo.
// So com o painel de pe; aberto de vez nao ha o que animar.
static void trocaIniciar(int dir) {
  if (!aberto || entrada < 0.9f) { trocaT = 1.0f; trocaV = 0.0f; return; }
  if (trocaT < 0.02f) return;   // ja armada neste quadro (Editar -> outra aba)
  snprintf(tituloAnt, sizeof tituloAnt, "%s", tituloAgora());
  trocaDir = dir < 0 ? -1 : 1; trocaT = 0.0f; trocaV = 0.0f;
}
static void trocarAba(int nova) {
  if (!temAbas() || nova == aba) return;
  alcProposto = REC_ALCANCE_NAO_PERGUNTADO;
  trocaIniciar(posNaFaixa(nova) >= posNaFaixa(aba) ? 1 : -1);
  if (aba == SP_ABA_AVISOS && avisosVisto) avisos_marcar_lidos();
  aba = nova;
  if (nova == SP_ABA_AVISOS) avisosVisto = 0;   // a visita nova so conta lida depois de renderizar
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
enum { SPB_ORDEM = 0, SPB_GRUPO, SPB_ESTILO, SPB_CATEG, SPB_N };
static int   barraFoco;
static float animBarra[SPB_N];

static const char *ORDEM_CURTO[SORG_ORDEM_N] = {
  "Mais antigos", "Recentes", "Nome", "Ano", "Nota", "Restante" };
static const char *ORDEM_LONGO[SORG_ORDEM_N] = {
  "Salvos mais antigos primeiro", "Salvos mais recentes primeiro", "Nome (A–Z)",
  "Ano (mais novo primeiro)", "Nota do IMDb", "Menos tempo restante" };
static const char *GRUPO_CURTO[SORG_GRUPO_N] = {
  "Progresso", "Tipo", "Categoria", "Sem grupos" };
static const char *GRUPO_LONGO[SORG_GRUPO_N] = {
  "Continuar e não começados", "Tipo: filmes, séries, coleções, canais",
  "Minhas categorias", "Sem agrupar" };
static const char *ESTILO_CURTO[SORG_ESTILO_N] = { "Lista", "Grade", "Paisagem" };
static const char *ESTILO_LONGO[SORG_ESTILO_N] = {
  "Lista com capa", "Grade de pôsteres", "Cartões paisagem" };
static const char *ESTILO_ICONE[SORG_ESTILO_N] = {
  "aj_rows-3", "aj_layout-dashboard", "aj_images" };
static const char *SOCIAL_CURTO[SORG_SOCIAL_N] = { "Recentes", "Por pessoa" };
static const char *SOCIAL_LONGO[SORG_SOCIAL_N] = {
  "Mais recentes primeiro", "Agrupar por pessoa" };

static int temBarra(void) {
  if (aba == SP_ABA_SALVOS) return nLinhas > 0;
  if (aba == SP_ABA_SOCIAL) return !consentindo() && !perguntandoAlcance() && nRecs >= 2;
  return 0;
}
static int nChips(void) { return aba == SP_ABA_SALVOS ? SPB_N : 1; }

enum { POP_NADA = 0, POP_ORDEM, POP_GRUPO, POP_ESTILO, POP_SOCIAL, POP_CATS,
       POP_CAT_ACOES, POP_EXCLUIR, POP_MOVER };
#define POP_MAX (SORG_CAT_MAX + 4)
#define POP_LINHA_H   52.0f   /* D3 Nbd3m: opcao 328x52, passo 58 */
#define POP_LINHA_VAO  6.0f
static GfxRect popChipR;      /* o chip dono do pop (D3: o pop nasce dele) */
static int popDoChip, popChipPedido;
#define POP_VISIVEIS   8
typedef struct {
  char rot[SORG_NOME_MAX + 40];
  const char *icone;
  int  valor, marcado;
} PopLinha;
static PopLinha popL[POP_MAX];
static int   pop, popN, popFoco, popCat;
static float popEntrada, popRol, popAnim[POP_MAX];
static char  popTitulo[200], popSub[200], popItem[24];

static int perguntaCategoriaTV(void) {
  return pop == POP_EXCLUIR && layout_tv_ativo() && NV_TELA_W >= MODAL21_PERGUNTA_W;
}

// O TECLADO DO APP (teclado.h) para nome de categoria: letras, numeros,
// espaco e hifen. A primeira letra sai maiuscula (sorg_nome_limpo).
enum { TK_NADA = 0, TK_CRIAR, TK_MOVER, TK_RENOMEAR, TK_NOME_SOCIAL, TK_LETTERBOXD };
static int tecladoPara;
static const char *ALFA_NOME = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 -";
#define SP_NOME_LETRAS 24

static void popLinha(const char *rot, const char *icone, int valor, int marcado) {
  PopLinha *l;
  if (popN >= POP_MAX) return;
  l = &popL[popN++];
  snprintf(l->rot, sizeof l->rot, "%s", rot);
  l->icone = icone;
  l->valor = valor;
  l->marcado = marcado;
}

// Quantos titulos da lista montada estao na categoria `id`.
static int contaNaCategoria(int id) {
  int i, n = 0;
  for (i = 0; i < nLinhas; i++) if (linhas[i].cat == id) n++;
  return n;
}

static void popAbrir(int tipo) {
  popDoChip = popChipPedido; popChipPedido = 0;
  int i, k;
  char b[SORG_NOME_MAX + 40];
  pop = tipo;
  popN = 0;
  popTitulo[0] = popSub[0] = 0;
  switch (tipo) {
    case POP_ORDEM:
      snprintf(popTitulo, sizeof popTitulo, "%s", "Ordenar por");
      for (i = 0; i < SORG_ORDEM_N; i++) popLinha(ORDEM_LONGO[i], NULL, i, i == sorg_ordem());
      break;
    case POP_GRUPO:
      snprintf(popTitulo, sizeof popTitulo, "%s", "Agrupar por");
      for (i = 0; i < SORG_GRUPO_N; i++) popLinha(GRUPO_LONGO[i], NULL, i, i == sorg_grupo());
      break;
    case POP_ESTILO:
      snprintf(popTitulo, sizeof popTitulo, "%s", "Estilo de exibição");
      for (i = 0; i < SORG_ESTILO_N; i++)
        popLinha(ESTILO_LONGO[i], ESTILO_ICONE[i], i, i == sorg_estilo());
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
        snprintf(b, sizeof b, "%s  ·  %d", nome ? nome : "", n);
        popLinha(b, NULL, id, catFiltro == id);
      }
      popLinha("Nova categoria", "aj_plus", -1, 0);
      popLinha("Gerenciar", "aj_pencil", -3, 0);
      break;
    case POP_CAT_ACOES:
      { const char *nome = sorg_categoria_nome_id(popCat);
        snprintf(popTitulo, sizeof popTitulo, "%s", nome ? nome : ""); }
      popLinha("Renomear", "aj_keyboard", 1, 0);
      popLinha("Excluir categoria", NULL, 2, 0);
      break;
    case POP_EXCLUIR:
      { const char *nome = sorg_categoria_nome_id(popCat);
        const char *formato = perguntaCategoriaTV() ? i18n("Apagar “%s”?") : i18n("Excluir \xe2\x80\x9c%s\xe2\x80\x9d?");
        snprintf(popTitulo, sizeof popTitulo, formato, nome ? nome : ""); }
      snprintf(popSub, sizeof popSub, "%s", "Os títulos continuam nos Salvos, só saem da categoria.");
      popLinha("Cancelar", NULL, 0, 0);
      popLinha(perguntaCategoriaTV() ? "Excluir categoria" : "Excluir", NULL, 1, 0);
      if (perguntaCategoriaTV()) gfx_modal_blur_invalidar();
      break;
    case POP_MOVER: {
      int atual = sorg_categoria_de(popItem);
      const char *tit = "";
      for (i = 0; i < nLinhas; i++)
        if (salvos_mesmo_titulo(linhas[i].id, popItem)) { tit = linhas[i].titulo; break; }
      snprintf(popTitulo, sizeof popTitulo, "%s", "Mover para categoria");
      snprintf(popSub, sizeof popSub, "%s", tit);
      for (i = 0; i < sorg_n_categorias(); i++) {
        int id = sorg_categoria_id(i);
        const char *nome = sorg_categoria_nome_id(id);
        popLinha(nome ? nome : "", "aj_folders", id, id == atual);
      }
      popLinha("Sem categoria", NULL, 0, atual == 0);
      popLinha("Nova categoria", "mais", -1, 0);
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
  popEntrada = 0.0f;
  memset(popAnim, 0, sizeof popAnim);
}

static void tecladoNome(int para, const char *inicial) {
  tecladoPara = para;
  pop = POP_NADA;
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
    case POP_ORDEM:  sorg_definir_ordem(v);  pop = POP_NADA; break;
    case POP_GRUPO:  sorg_definir_grupo(v);  pop = POP_NADA; break;
    case POP_ESTILO:
      sorg_definir_estilo(v);
      pop = POP_NADA;
      // A lista trocou de forma: a rolagem recomeca de onde o foco esta.
      memset(animFoco, 0, sizeof animFoco);
      break;
    case POP_SOCIAL:
      sorg_definir_social(v);
      pop = POP_NADA;
      reconstruirSocial();
      break;
    case POP_CATS:
      if (v == -1) tecladoNome(TK_CRIAR, NULL);
      else if (v == -3) { pop = POP_NADA; gerCats = 1; gerLin = 0; gerCol = 0; }
      else { catFiltro = v == -2 ? -1 : v; pop = POP_NADA; reconstruir(); foco = SP_FOCO_BARRA; }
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

// OK numa pilula da barra.
static void chipOk(void) {
  popChipPedido = 1;
  if (aba == SP_ABA_SOCIAL) { popAbrir(POP_SOCIAL); return; }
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

// O que o teclado devolveu. Chamado por quadro enquanto ha pedido pendente.
static void tecladoResultado(void) {
  int r, id;
  const char *t;
  if (!tecladoPara || teclado_aberto()) return;
  r = teclado_resultado();
  if (r == TECLADO_NADA) return;
  t = teclado_texto();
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
  if (r == TECLADO_PRONTO && t && t[0]) {
    if (tecladoPara == TK_RENOMEAR) sorg_renomear_categoria(popCat, t);
    else if ((id = sorg_criar_categoria(t)) != 0) {
      if (tecladoPara == TK_MOVER) {
        sorg_mover(popItem, id);
        snprintf(seguirId, sizeof seguirId, "%s", popItem);
      }
      // QUEM CRIA A CATEGORIA PELA BARRA QUER VE-LA: a lista passa a ser
      // agrupada por categoria, e "Kids" aparece vazia, com a dica de como
      // por algo nela. Mover pelo menu do cartaz nao troca o agrupamento —
      // a linha ganha o selo da categoria, que basta como resposta.
      else sorg_definir_grupo(SORG_GRUPO_CATEGORIA);
    }
  }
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
  if (r.w < 8.0f) r = (GfxRect){ 1856.0f - 190.0f, 32.0f, 190.0f, 60.0f };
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
  deIlha = morfSense = 0;
  aberto = 1;
#ifdef NV_TOUCH_UI
  toquerol_limpar(&toquePainel); toquerol_limpar(&toquePop);
  memset(toqueSocial, 0, sizeof toqueSocial);
#endif
  foco = 0; sugAberto = 0;
  alcProposto = REC_ALCANCE_NAO_PERGUNTADO;
  pedCol = 0; alcCol = -1;
  okDesde = 0;
  okBloqAteSoltar = teclaOkHeldNow();
  faixaExpandida = 0;
  maisFecharImediato();
  menuId[0] = menuProximo[0] = 0;
  seguirId[0] = 0;
  pop = POP_NADA;
  barraFoco = 0;
  memset(animBarra, 0, sizeof animBarra);
  abasCarregar();
  editando = 0; editLapis = 0;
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
    trocaT = 1.f; trocaV = 0.f;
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
  maisFecharImediato();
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
    while (i > 0 && i < nSocial && spsConta(social[i].tipo) && spsConta(social[i - 1].tipo)) i--;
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
  if (aba == SP_ABA_AVISOS) return avDockY(i) + SPAG_DY;
  if (aba == SP_ABA_ATIVIDADE) {
    int k;
    y = 0.0f;
    for (k = 0; k < i && k < nAtv; k++) y += atvAntes(k) + SPA_H + SPS_GAP;
    return y + atvAntes(i);
  }
  if (aba == SP_ABA_AGENDA) {
    int k;
    y = 0.0f;
    for (k = 0; k < i && k < nAg; k++) y += agAntes(k) + SPAG_H;
    if (i < nAg) return y + agAntes(i) + SPAG_DY;
    if (nAg == 0) return i == 0 ? 207.0f + SPAG_DY : 279.0f + SPAG_DY;   /* WTHCY */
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
static void abrirMenuAvisos(void) {
  CatItem c;
  CtxExtra ex[CTX_EXTRAS_MAX];
  int n = 0;
  static const CtxExtra DISP = { "Dispensar", "aj_x", 0, NULL, NULL, NULL };
  static const CtxExtra LEMB = { "Remover lembrete", "aj_bell", 0, NULL, NULL, NULL };
  static const CtxExtra TODOS = { "Dispensar todos", "aj_x", 0, NULL, NULL, NULL };
  if (!linhaAvisoSeguravel()) return;
  memset(&c, 0, sizeof c);
  if (!avisos_lista_item(foco, menuAvId, sizeof menuAvId, c.titulo, sizeof c.titulo,
                         menuAvImdb, sizeof menuAvImdb)) return;
  // D5-08: "Remover lembrete" primeiro (foco), depois "Dispensar".
  if (menuAvImdb[0]) { menuSxAcao[n] = SPX_AV_LEMBRETE; ex[n++] = LEMB; }
  menuSxAcao[n] = SPX_AV_DISPENSAR; ex[n++] = DISP;
  (void)TODOS;
  ctx_painel_ancora((GfxRect){ SP_X + 32.0f, listaTopo() + SP_FOCO_AR + SPAG_DY - scrollY + avDockY(foco), 696.0f, avDockH(foco) - 8.0f });
  ctx_abrir_social(&c, ex, n);
}

static void abrirMenuSocial(void) {
  CatItem c;
  CtxExtra ex[CTX_EXTRAS_MAX];
  int n = 0;
  static const CtxExtra PERFIL = { "Ver perfil", "aj_users", 0, NULL, NULL, NULL };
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
  { float rh = aba == SP_ABA_ATIVIDADE ? SPA_H : (foco >= 0 && foco < nSocial ? socialAlt(foco) : 76.0f);
    ctx_painel_ancora((GfxRect){ SP_X + 32.0f, listaTopo() + SP_FOCO_AR - scrollY + topoDe(foco), 696.0f, rh }); }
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

static void maisAbrir(int viaHold);

// Abre o menu de opcoes da linha focada. Em Salvos (B7) abre o menu "Mais"
// interno (sem acoplamento com ctxmenu.c); nas abas sociais/avisos mantem o
// menu social ja existente.
static void abrirMenuModo(int viaHold) {
  if (aba == SP_ABA_ATIVIDADE || aba == SP_ABA_SOCIAL) { abrirMenuSocial(); return; }
  if (aba == SP_ABA_AVISOS) { abrirMenuAvisos(); return; }
  if (!linhaSeguravel()) return;
  maisAbrir(viaHold);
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
    const SvEvento *ev = socialvis_evento(foco);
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
        // A TELA DE AMIGOS. O painel FICA ABERTO atras: a modal e uma camada
        // por cima dele e Voltar devolve o foco aqui, em vez de jogar a
        // pessoa de volta na home.
        recenviar_abrir_amigos();
        return;
      case SPS_ENCONTRAR:
        // Como a tela de amigos: o painel FICA aberto atras da modal.
        pessoas_abrir();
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
  editando = 1; editLin = 0; editCol = 0; editLapis = 0;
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
    return avisos_lista_y(n - 1, foco) + avisos_lista_altura_linha(n - 1, foco);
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

typedef struct {
  char imdb[64];
  char chave[192];
  int ocultar;
  TirarRemotoPedido pedido;
} SpTirarRemoto;

static void *spFioTirarRemoto(void *u) {
  SpTirarRemoto *tr = (SpTirarRemoto *)u;
  if (tirarremoto_executar_pedido) tirarremoto_executar_pedido(&tr->pedido, tr->chave, tr->ocultar);
  else tirarremoto_executar(tr->imdb, tr->chave, tr->ocultar);
  memset(tr, 0, sizeof *tr);
  free(tr);
  return NULL;
}

static void spTirarRemotoEmFio(SpTirarRemoto *tr) {
  pthread_t t;
  if (!tr) return;
  if (tirarremoto_capturar && !tirarremoto_capturar(&tr->pedido, tr->imdb)) { free(tr); return; }
  if (pthread_create(&t, NULL, spFioTirarRemoto, tr) == 0) { pthread_detach(t); return; }
  free(tr);
}

static const char *maisIcone(int acao) {
  if (acao == SP_MAIS_CATEGORIA) return "aj_folder";
  if (acao == SP_MAIS_REMOVER) return "aj_bookmark";
  return "aj_x";
}

static const char *maisRotulo(int acao) {
  if (acao == SP_MAIS_CATEGORIA) return i18n("Categoria");
  if (acao == SP_MAIS_REMOVER) return i18n("Remover dos Salvos");
  return i18n("Tirar de Continuar");
}

static void maisMontarCatItem(CatItem *c) {
  int idx;
  memset(c, 0, sizeof *c);
  idx = maisImdb[0] ? cat_indice_por_imdb(maisImdb) : -1;
  if (idx >= 0 && cat_item(idx)) {
    *c = *cat_item(idx);
    if (!c->titulo[0]) snprintf(c->titulo, sizeof c->titulo, "%s", maisTitulo);
    if (!c->poster[0]) snprintf(c->poster, sizeof c->poster, "%s", maisPoster);
    return;
  }
  snprintf(c->imdb, sizeof c->imdb, "%s", maisImdb);
  snprintf(c->tipo, sizeof c->tipo, "%s", maisSerie ? "series" : "movie");
  snprintf(c->titulo, sizeof c->titulo, "%s", maisTitulo);
  snprintf(c->poster, sizeof c->poster, "%s", maisPoster);
  snprintf(c->meta, sizeof c->meta, "%s", maisMeta);
  c->nota = maisNota;
  c->progresso = maisProgresso;
  c->temporada = maisTemp;
  c->episodio = maisEp;
  c->restanteMin = maisRestante;
}

static GfxRect maisCalcularRect(float dx, int *outInvertido) {
  float w = SP_W - 56.0f;
  int n = maisN > 0 ? maisN : 2;
  float h = SP_MAIS_PAD_Y * 2.0f + (float)n * SP_MAIS_ROW_H + (float)(n - 1) * SP_MAIS_GAP;
  float x = SP_X + dx + (SP_W - w) * 0.5f;
  float itemTop = listaTopo() + SP_FOCO_AR;
  float itemH = SP_LINHA_SALVO;
  float y;
  int inv = 0;
  if (maisItemIdx >= 0 && maisItemIdx < nLinhas) {
    itemTop = listaTopo() + SP_FOCO_AR - scrollY + linhas[maisItemIdx].ly;
    itemH = linhas[maisItemIdx].lh;
    if (itemTop < listaTopo()) itemTop = listaTopo();
    if (itemTop + itemH > listaBase()) itemTop = listaBase() - itemH;
  }
  y = itemTop + itemH + SP_MAIS_ANC_GAP;
  if (y + h > SP_TETO_BASE) {
    y = itemTop - SP_MAIS_ANC_GAP - h;
    inv = 1;
  }
  if (y < SP_Y + 8.0f) y = SP_Y + 8.0f;
  if (y + h > SP_TETO_BASE) y = SP_TETO_BASE - h;
  if (outInvertido) *outInvertido = inv;
  return (GfxRect){ x, y, w, h };
}

static void maisAbrir(int viaHold) {
  const SPLinha *l;
  int red = ajustes_animacoes_reduzidas();
  if (!linhaSeguravel()) return;
  l = &linhas[foco];
  maisItemIdx = foco;
  snprintf(maisImdb, sizeof maisImdb, "%s", l->id);
  snprintf(maisTitulo, sizeof maisTitulo, "%s", l->titulo);
  snprintf(maisPoster, sizeof maisPoster, "%s", l->poster);
  snprintf(maisMeta, sizeof maisMeta, "%s", l->meta);
  maisSerie = l->serie;
  maisNota = l->nota;
  maisProgresso = l->progresso;
  maisTemp = l->temporada;
  maisEp = l->episodio;
  maisRestante = l->restanteMin;
  snprintf(menuId, sizeof menuId, "%s", l->id);
  menuProximo[0] = 0;
  if (foco + 1 < nLinhas) snprintf(menuProximo, sizeof menuProximo, "%s", linhas[foco + 1].id);
  else if (foco > 0) snprintf(menuProximo, sizeof menuProximo, "%s", linhas[foco - 1].id);

  maisN = 0;
  maisAcoes[maisN++] = SP_MAIS_CATEGORIA;
  maisAcoes[maisN++] = SP_MAIS_REMOVER;
  if (l->progresso > 0) maisAcoes[maisN++] = SP_MAIS_TIRAR_CONT;

  maisFoco = 0;
  maisAberto = 1;
  maisSolidoUsado = 0;
  memset(maisAnim, 0, sizeof maisAnim);
  maisAnim[0] = 1.0f;
  maisFade = (Faixa06){ 0.0f, 1.0f, movClock, red ? SP_MOV_REDUZIDO_MS : SP_MAIS_ENTRA_MS,
                        red ? LINEAR06 : ENTRA06 };
  maisRectAtual = maisCalcularRect(spPainelDx(), &maisInvertido);
  if (viaHold) okBloqAteSoltar = 1;
}

static void maisFechar(void) {
  int red = ajustes_animacoes_reduzidas();
  if (!maisAberto) return;
  maisAberto = 0;
  alvo06(&maisFade, movClock, 0.0f, red ? SP_MOV_REDUZIDO_MS : SP_MAIS_SAI_MS,
         red ? LINEAR06 : SAI06);
}

static void maisExecutar(void) {
  int acao;
  if (!maisAberto || maisFoco < 0 || maisFoco >= maisN) return;
  acao = maisAcoes[maisFoco];
  if (acao == SP_MAIS_CATEGORIA) {
    char alvoId[24];
    snprintf(alvoId, sizeof alvoId, "%s", maisImdb);
    maisFechar();
    popAbrirMover(alvoId);
    return;
  }
  if (acao == SP_MAIS_REMOVER) {
    CatItem c;
    int idx;
    maisMontarCatItem(&c);
    idx = c.imdb[0] ? cat_indice_por_imdb(c.imdb) : -1;
    salvos_definir(&c, 0);
    atividade_salvo(&c, 0);
    (void)ilhasalvar_remoto_fila(&c, 0);
    ilhasalvar_aviso(&c, 0);
    if (idx >= 0) cat_definir_na_lista(idx, 0);
    if (c.imdb[0]) cat_definir_na_lista_imdb(c.imdb, 0);
    desc_remontar_fileiras();
    maisFechar();
    reconstruir();
    return;
  }
  if (acao == SP_MAIS_TIRAR_CONT) {
    CatItem c;
    int idx, temp, ep;
    SpTirarRemoto *tr;
    maisMontarCatItem(&c);
    idx = c.imdb[0] ? cat_indice_por_imdb(c.imdb) : -1;
    temp = c.temporada ? c.temporada : maisTemp;
    ep = c.episodio ? c.episodio : maisEp;
    if (idx >= 0) cat_zerar_progresso(idx);
    if (c.imdb[0]) {
      cat_tirar_continuar(c.imdb);
      (void)desc_tirar_continuar(c.imdb, temp, ep);
      prog_marcar_removido(c.imdb);
      prog_ocultar_continuar(c.imdb);
      simkl_playback_remover(c.imdb);
      tr = (SpTirarRemoto *)calloc(1, sizeof *tr);
      if (tr) {
        snprintf(tr->imdb, sizeof tr->imdb, "%s", c.imdb);
        prog_chave(tr->chave, sizeof tr->chave, c.imdb, temp, ep);
        tr->ocultar = 1;
        spTirarRemotoEmFio(tr);
      }
    }
    {
      IlhaAcao a;
      memset(&a, 0, sizeof a);
      a.icone = "aj_x";
      a.frase = i18n("Removido de Continuar assistindo");
      a.titulo = c.titulo;
      a.tipo = ILHA_INFO;
      ilhaacao_feita(&a);
    }
    maisFechar();
    reconstruir();
  }
}

static void maisEvento(const SDL_Event *e) {
  SDL_Keycode k;
  if (!maisAberto || !e) return;
  if (e->type == SDL_KEYUP) {
    if (teclaOk(e->key.keysym.sym)) okBloqAteSoltar = 0;
    return;
  }
  if (e->type != SDL_KEYDOWN) return;
  k = e->key.keysym.sym;
  if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE ||
      k == SDLK_DELETE || e->key.keysym.scancode == NV_SCANCODE_BACK ||
      k == SDLK_LEFT || k == SDLK_MENU || k == SDLK_APPLICATION) {
    maisFechar();
    return;
  }
  if (k == SDLK_UP) { if (maisFoco > 0) maisFoco--; return; }
  if (k == SDLK_DOWN) { if (maisFoco + 1 < maisN) maisFoco++; return; }
  if (teclaOk(k)) {
    if (e->key.repeat || okBloqAteSoltar) return;
    maisExecutar();
  }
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
  if (k == SDLK_UP) { if (editLin > 0) editLin--; return; }
  if (k == SDLK_DOWN) { if (editLin < n - 1) editLin++; return; }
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
static int focoEmConsentimento(void) {
  if (!aberto || aba != SP_ABA_SOCIAL || editando || maisAberto || pop ||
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

void spainel_evento(const SDL_Event *e) {
  if (!e) return;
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
  if (maisAberto) { maisEvento(e); return; }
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
        if (dur >= NV_HOLD_MS) abrirMenuModo(0);
        else abrirLinha();
      }
    }
    return;
  }
  if (e->type == SDL_TEXTINPUT && aba == SP_ABA_SENSE && (foco == 0 || foco == SP_FOCO_ABAS)) {
    size_t u = strlen(senseFrase), add = strlen(e->text.text);
    if (u + add + 1 < sizeof senseFrase) { memcpy(senseFrase + u, e->text.text, add + 1); }
    foco = 0; senseHeroCol = 0; senseFraseVoltou = 0;
    return;
  }
  if (e->type != SDL_KEYDOWN) return;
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
  if (gerCats) {
    int n = sorg_n_categorias();
    if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE || k == SDLK_DELETE ||
        e->key.keysym.scancode == NV_SCANCODE_BACK) {
      gerCats = 0; foco = SP_FOCO_BARRA; barraFoco = nChips() - 1; return;   /* volta ao chip Categorias */
    }
    if (k == SDLK_UP) { if (gerLin > 0) gerLin--; return; }
    if (k == SDLK_DOWN) { if (gerLin < n) gerLin++; return; }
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
  // Qualquer outra tecla no meio desfaz o gesto, como na home (observarHold).
  if (!teclaOk(k)) okDesde = 0;
  else if (okBloqAteSoltar && !focoEmConsentimento()) return;
  // Voltar desfaz uma camada por vez: confirmacao de aviso, recorte da Saude,
  // motivos do Sense, faixa de abas e so entao a Dock.
  if (aba == SP_ABA_AVISOS && avisosConf && ehBack) { avisosConf = 0; return; }   /* D5-07 */
  if (aba == SP_ABA_SENSE && senseChip == SPSENSE_CH_SAUDE && foco >= 0 && ehBack) {
    /* D8-05: Voltar sai da Saude para os filtros (Para agora) */
    senseSelecionarChip(SPSENSE_CH_AGORA);
    senseChipCol = senseSimples() ? 1 : 0;
    foco = senseRowChips();
    return;
  }
  if (senseWhy && ehBack) {
    /* D8-16: Voltar recolhe os motivos antes de fechar a Dock; foco em Por que este? */
    senseWhy = 0; senseWhyT = SDL_GetTicks(); senseContCol = 1; return;
  }
  if (ehBack) {
    // D1: Voltar com a faixa expandida RECOLHE e devolve o foco a origem;
    // so com a faixa recolhida ele fecha a Dock.
    if (faixaExpandida || (temAbas() && foco == SP_FOCO_ABAS)) {
      faixaExpandida = 0; editLapis = 0; focoTitulo = 0;
      if (nVisiveis() > 0) foco = 0;
      else if (temBarra()) { foco = SP_FOCO_BARRA; if (barraFoco >= nChips()) barraFoco = 0; }
      return;
    }
    spainel_fechar(); return;
  }
  if (k == SDLK_MENU || k == SDLK_APPLICATION) {
    if (!e->key.repeat && (linhaSeguravel() || linhaSocialSeguravel() || linhaAvisoSeguravel())) {
      okDesde = 0;
      abrirMenuModo(0);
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
    if (k == SDLK_RIGHT) { avisosCol = 1; return; }
    if (avisosCol) { avisosCol = 0; return; }
  }
  // Na linha do pedido, ← e → escolhem entre Aceitar e Recusar.
  if ((k == SDLK_LEFT || k == SDLK_RIGHT) && aba == SP_ABA_SOCIAL && foco >= 0 &&
      foco < nSocial && social[foco].tipo == SPS_PEDIDO) {
    if (k == SDLK_RIGHT) pedCol = 1;
    else if (pedCol) pedCol = 0;
    return;
  }
#if SP_V2
  // No controle de "quem ve", ← e → andam pelos tres segmentos sem trocar de aba.
  if ((k == SDLK_LEFT || k == SDLK_RIGHT) && aba == SP_ABA_SOCIAL && foco >= 0 &&
      foco < nSocial && social[foco].tipo == SPS_ALCANCE) {
    int cur = recomenda_alcance();
    if (alcCol < 0) alcCol = (cur >= 0 && cur <= 2) ? cur : 0;
    if (k == SDLK_RIGHT) { if (alcCol < 2) alcCol++; }
    else if (alcCol > 0) alcCol--;
    return;
  }
#endif
  // As contas ligadas sao uma fileira: ← → andam entre os ladrilhos.
  if ((k == SDLK_LEFT || k == SDLK_RIGHT) && aba == SP_ABA_SOCIAL && foco >= 0 && foco < nSocial &&
      spsConta(social[foco].tipo)) {
    int d = k == SDLK_RIGHT ? 1 : -1;
    if (foco + d >= 0 && foco + d < nSocial && spsConta(social[foco + d].tipo)) foco += d;
    return;
  }
  if ((k == SDLK_LEFT || k == SDLK_RIGHT) && aba == SP_ABA_SENSE && foco >= 0) {
    int d = k == SDLK_RIGHT ? 1 : -1;
    if (senseChip == SPSENSE_CH_SAUDE) {   /* D8-05: so o resumo tem duas acoes lado a lado */
      if (foco == senseSaudeAcoesRow) { int nc = senseSaudeCol + d; if (nc >= 0 && nc <= 1) senseSaudeCol = nc; }
      return;
    }
    if (foco == 0) {
      int nc = senseHeroCol + d;
      if (nc >= 0 && nc <= (senseSimples() ? 0 : 1)) { senseHeroCol = nc; return; }
      if (senseSimples()) return;
    } else if (sensePrecisaCalibrar() && foco == senseRowCal()) {   /* D8-03: Continuar | Depois */
      int nc = senseCalCol + d;
      if (nc >= 0 && nc <= 1) senseCalCol = nc;
      return;
    } else if (foco == senseRowChips()) {
      int nc = senseChipCol + d;
      if (nc >= 0 && nc < SPSENSE_CH_N + (senseSimples() ? 1 : 0)) { senseChipCol = nc; return; }
    } else if (senseChip == SPSENSE_CH_SAUDE) {
      if (foco == senseSaudeAcoesRow) { int nc = senseSaudeCol + d; if (nc >= 0 && nc <= 1) senseSaudeCol = nc; }
      return;
    } else if (senseChip != SPSENSE_CH_SAUDE && foco == senseRowCont()) {
      int nc = senseContCol + d, max = senseFmt == SFMT_DESTAQUE ? 2 : senseCartasN;
      if (nc >= 0 && nc < max) { senseContCol = nc; senseWhy = senseWhy && senseFmt == SFMT_DESTAQUE; return; }
      return;   /* D8: Esq/Dir param na borda */
    } else if (senseChip != SPSENSE_CH_SAUDE && foco == senseRowAcoes()) {
      int t[3], n = senseAcoes(t), nc = senseFootCol + d;
      if (nc >= 0 && nc < n) senseFootCol = nc;
      return;
    } else if (senseChip != SPSENSE_CH_SAUDE && foco == senseRowAcoes() + 1) {
      int nc = senseSofaCol + d;
      if (nc >= 0 && nc <= 2) senseSofaCol = nc;
      return;
    }
  }
  if (k == SDLK_LEFT) {
    if (temAbas() && foco == SP_FOCO_ABAS && editLapis) { editLapis = 0; return; }
    if (temAbas() && foco == SP_FOCO_ABAS && focoTitulo) return;   // o titulo e a ponta
    if (temAbas() && foco == SP_FOCO_ABAS && proximaAba(aba, -1) != aba) {
      trocarAba(proximaAba(aba, -1)); return;
    }
    if (temAbas() && foco == SP_FOCO_ABAS) { focoTitulo = 1; return; }   // 1a aba -> titulo
    // Na barra e na grade a esquerda anda; so na primeira coluna ela sai.
    if (foco == SP_FOCO_BARRA && barraFoco > 0) { barraFoco--; return; }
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
    else if (foco == SP_FOCO_BARRA) { if (barraFoco + 1 < nChips()) barraFoco++; }
    else if (aba == SP_ABA_SALVOS && foco >= 0 && foco + 1 < nLinhas &&
             linhas[foco + 1].fila == linhas[foco].fila) foco++;
    // COM O FOCO NA LISTA a direita (na ultima coluna) avanca uma aba.
    else if (foco >= 0 && temAbas() && !ctx_aberto() && proximaAba(aba, 1) != aba) trocarAbaDaLista(1);
    return;
  }
  if (k == SDLK_DOWN || k == SDLK_UP) { pedCol = 0; alcCol = -1; avisosCol = 0; }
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
  if (aba == SP_ABA_SENSE && senseFmt == SFMT_RETOMAR && foco == senseRowCont()) {
    if (k == SDLK_DOWN && senseContCol == 0 && senseCartasN > 1) { senseContCol = 1; return; }
    if (k == SDLK_UP && senseContCol == 1) { senseContCol = 0; return; }
  }
  // Dentro da fileira de contas, cima e baixo SAEM dela (a ordem do D-pad e a
  // do desenho: os tres ladrilhos sao uma linha).
  if ((k == SDLK_DOWN || k == SDLK_UP) && aba == SP_ABA_SOCIAL && foco > 0 && foco < nSocial &&
      spsConta(social[foco].tipo)) {
    if (k == SDLK_UP) { while (foco > 0 && spsConta(social[foco - 1].tipo)) foco--; }
    else { while (foco + 1 < nSocial && spsConta(social[foco + 1].tipo)) foco++; }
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
      return;
    }
    if (foco + 1 < nVisiveis()) foco++;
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
      // D5-06: Dispensar tira a linha; o foco fica na seguinte (o mesmo indice)
      // ou na anterior se era a ultima. O lembrete e preservado.
      if (!e->key.repeat) { avisos_lista_dispensar(foco); avisosCol = 0;
        if (foco >= avisos_lista_n()) foco = avisos_lista_n() - 1;
        if (avisos_lista_n() <= 0) foco = temAbas() ? SP_FOCO_ABAS : 0; }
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
        const AgItem *it = agenda_lista(agIdx[foco]);
        if (it && it->imdb[0]) {
          snprintf(pedido, sizeof pedido, "%s", it->imdb);
          temPedido = 1;
          aberto = 0;
        }
      } else if (nAg == 0 && foco == 0) {
        trocarAba(SP_ABA_SALVOS);          /* D7-03: Ir para Salvos */
      } else if (foco == (nAg > 0 ? nAg : 1)) { temPedidoAgenda = 1; aberto = 0; }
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
    if (aba == SP_ABA_SALVOS && nLinhas == 0 && foco == 0 && !e->key.repeat) abrirLinha();
    return;
  }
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
  movClock += passoMs;

  // "Abrir" das acoes em linha (D2-05): o mesmo que o OK curto no cartao.
  if (consentGrupo.ativo && !consentimentoGrupoAtual()) spainel_fechar();
  if (aberto && !consentGrupo.ativo && ctx_pediu_abrir_painel()) abrirLinha();
  // A altura da Dock segue o conteudo (D1): ~240 ms ate assentar; na abertura
  // (o painel ainda nascendo) e no modo reduzido vai direto ao alvo.
  /* atualizacao 15/12 §3: 240 ms com 1-(1-t)^3; alvo novo no meio parte do
     valor corrente (sem enfileirar). Reduzido: quadro final. */
  { static float altDe, altPara = -1.0f, altT = 1.0f;
    float ha = spAlturaAlvo();
    if (entrada < 0.35f || ajustes_animacoes_reduzidas()) { spAltAtual = altDe = altPara = ha; altT = 1.0f; }
    else {
      if (fabsf(ha - altPara) > 0.25f) { altDe = spAltAtual; altPara = ha; altT = 0.0f; }
      altT += dt / 0.24f;
      if (altT >= 1.0f) { altT = 1.0f; spAltAtual = altPara; }
      else { float u = 1.0f - altT; spAltAtual = altDe + (altPara - altDe) * (1.0f - u * u * u); }
    } }
  // A barra de "Segure OK" do menu do cartaz, centrada no painel enquanto ele e
  // dono do D-pad; fora dele, no centro da tela como sempre.
  ctx_centro_dica(aberto && !maisAberto &&
                  (aba == SP_ABA_SALVOS || aba == SP_ABA_ATIVIDADE || aba == SP_ABA_SOCIAL ||
                   aba == SP_ABA_AVISOS || aba == SP_ABA_AGENDA)
                  ? SP_X + SP_W * 0.5f : -1.0f);
  reacao_painel_atualizar(dt, agora);
  if (!aberto && reacao_painel_aberta()) reacao_fechar();
  if (!aberto) {
    okDesde = 0;
    if (maisAberto) maisFecharImediato();
    if (movAtivo && movPainel.ate > 0.5f) {
      int red = ajustes_animacoes_reduzidas();
      movReduzido = red;
      alvo06(&movPainel, movClock, 0.0f, red ? SP_MOV_REDUZIDO_MS : SP_MOV_SAI_MS,
             red ? LINEAR06 : SAI06);
      alvo06(&movVeu, movClock, 0.0f, red ? SP_MOV_REDUZIDO_MS : SP_MOV_SAI_MS,
             LINEAR06);
    }
  }
  if (!aberto && entrada < 0.002f && (!movAtivo || spVeuFator() < 0.002f)) {
    if (entrada != 0.0f) entrada = 0.0f;
    entradaP = entradaV = 0.0f; movAtivo = 0; pilIni = 0; trocaT = 1.0f; trocaV = 0.0f;
    deIlha = morfSense = 0; faixaExpandida = 0;
    maisFecharImediato();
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
  if (tecladoPara) { teclado_atualizar(dt, agora); tecladoResultado(); }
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
  if (aberto && !maisAberto && !spEntradaTravada() &&
      segurar_venceu(SDL_GetTicks(), okDesde, "salvos")) {
    okDesde = 0;
    abrirMenuModo(1);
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
  if (menuId[0] && !ctx_aberto() && !maisAberto && !listaVelha()) menuId[0] = menuProximo[0] = 0;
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
    } else if (sensePickRev != cat_revisao()) {
      reconstruirSense();
      senseValidarCartas();
      if (foco >= nVisiveis()) foco = nVisiveis() > 0 ? nVisiveis() - 1 : SP_FOCO_ABAS;
    }
  }
  if (aberto && (aba == SP_ABA_SOCIAL || aba == SP_ABA_ATIVIDADE)) socialvis_atualizar();
  if (aberto && agVer != agenda_versao()) {
    reconstruirAgenda();
    if (aba == SP_ABA_AGENDA && foco >= nVisiveis()) foco = nVisiveis() > 0 ? nVisiveis() - 1 : SP_FOCO_ABAS;
  }
  if (aberto && aba == SP_ABA_ATIVIDADE && atvRev != socialvis_revisao()) {
    reconstruirAtividade();
    if (foco >= nAtv) foco = nAtv > 0 ? nAtv - 1 : SP_FOCO_ABAS;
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
    entradaP = mov_mola_assenta(&entradaV, entradaP, aberto ? 1.0f : 0.0f, dt, MOV_MODAL_W, MOV_MODAL_Z);
    entrada = anim_clamp(entradaP, 0.0f, 1.0f);
  }
  trocaT = mov_mola_assenta(&trocaV, trocaT, 1.0f, dt, MOV_CORPO_W, MOV_CORPO_Z);
  if (pilIni) {
    pilX = mov_mola_assenta(&pilXv, pilX, pilAlvoX, dt, MOV_PILULA_W, MOV_PILULA_Z);
    pilW = mov_mola_assenta(&pilWv, pilW, pilAlvoW, dt, MOV_PILULA_W, MOV_PILULA_Z);
  }
  for (i = 0; i < nVisiveis() && i < SP_MAX; i++) {
    float a = (aberto && !maisAberto && i == foco) ? 1.0f : 0.0f;
    animFoco[i] = ajustes_animacoes_reduzidas()
      ? a
      : anim_mola(animFoco[i], a, dt,
                  a > animFoco[i] ? NV_MOLA_FOCO : SP_MOLA_DESFOCO);
  }
  for (i = 0; i < SP_MAIS_MAX; i++) {
    float a = (maisAberto && i == maisFoco) ? 1.0f : 0.0f;
    maisAnim[i] = ajustes_animacoes_reduzidas()
      ? a
      : anim_mola(maisAnim[i], a, dt,
                  a > maisAnim[i] ? NV_MOLA_FOCO : SP_MOLA_DESFOCO);
  }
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
    float a = (aberto && !maisAberto && foco == SP_FOCO_BARRA && i == barraFoco && !pop) ? 1.0f : 0.0f;
    animBarra[i] = ajustes_animacoes_reduzidas() ? a
      : anim_mola(animBarra[i], a, dt, a > animBarra[i] ? NV_MOLA_FOCO : SP_MOLA_DESFOCO);
  }
  // A ESCOLHA: entra em 140 ms, o foco na mola de sempre, e a lista dela rola
  // o minimo para a opcao focada caber (sete categorias ja passam da janela).
  if (pop) {
    float alvoR = popRol, topoR = (float)popFoco * (POP_LINHA_H + POP_LINHA_VAO);
    float janela = (float)POP_VISIVEIS * (POP_LINHA_H + POP_LINHA_VAO);
    popEntrada = anim_rampa(popEntrada, 1.0f, dt, 140.0f);
    for (i = 0; i < popN && i < POP_MAX; i++) {
      float a = i == popFoco ? 1.0f : 0.0f;
      popAnim[i] = ajustes_animacoes_reduzidas() ? a
        : anim_mola(popAnim[i], a, dt, a > popAnim[i] ? NV_MOLA_FOCO : SP_MOLA_DESFOCO);
    }
    if (topoR + POP_LINHA_H - alvoR > janela) alvoR = topoR + POP_LINHA_H - janela;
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
                 : aba == SP_ABA_SOCIAL ? (spsConta(social[foco].tipo) ? SPS_H_CONTAS : socialAlt(foco))
                 : aba == SP_ABA_ATIVIDADE ? SPA_H
                 : aba == SP_ABA_AGENDA ? (foco < nAg ? SPAG_H : 56.0f)
                 : aba == SP_ABA_AVISOS ? avDockH(foco)
                 : (aba == SP_ABA_SALVOS && foco == simklIdx() && simklCartao()) ? SP_SIMKL_H
                 : (nLinhas > 0 && foco < nLinhas) ? linhas[foco].lh : 56.0f);
    // A linha aberta (acordeao) cresce para baixo: ela inteira tem de caber.
    if (aba == SP_ABA_SALVOS && expIdx() == foco) {
      if (sorg_estilo() == SORG_ESTILO_LISTA) base += expExtra();
      else base = topo + (sorg_estilo() == SORG_ESTILO_GRADE ? SPG_PASSO : SPP_PASSO) - 12.0f + expExtraBloco();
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

// O catalogo guarda a posicao como percentual e o restante em minutos. Com
// os dois valores presentes, esta e uma aproximacao honesta da parte ja vista:
// restante * p / (100 - p). Nao usamos p=100 (divisao por zero) nem inventamos
// minutos quando a fonte so trouxe o percentual.
static int minutosAssistidosAprox(const SPLinha *l) {
  int p = l ? l->progresso : 0;
  if (p <= 0 || p >= 100 || l->restanteMin <= 0) return 0;
  return (int)(((float)l->restanteMin * (float)p /
                (100.0f - (float)p)) + 0.5f);
}

static void restanteTexto(char *dst, size_t tam, const SPLinha *l) {
  if (l->temporada > 0 && l->episodio > 0 && l->restanteMin > 0)
    snprintf(dst, tam, i18n("T%dE%d · %d min restantes"),
             l->temporada, l->episodio, l->restanteMin);
  else if (l->temporada > 0 && l->episodio > 0)
    snprintf(dst, tam, i18n("T%dE%d · retomar"), l->temporada, l->episodio);
  else if (l->restanteMin > 0)
    snprintf(dst, tam, i18n("%d min restantes"), l->restanteMin);
  else
    snprintf(dst, tam, "%s", i18n("Retomar"));
}

static void legendasDaBarra(SPLinha *l) {
  int vistoMin;
  l->txtRestante[0] = l->txtVisto[0] = 0;
  if (l->progresso <= 0) return;
  restanteTexto(l->txtRestante, sizeof l->txtRestante, l);
  vistoMin = minutosAssistidosAprox(l);
  if (vistoMin > 0) {
    char mins[80];
    snprintf(mins, sizeof mins, i18n("%d min assistidos"), vistoMin);
    snprintf(l->txtVisto, sizeof l->txtVisto, "≈%s", mins);
  } else {
    snprintf(l->txtVisto, sizeof l->txtVisto, i18n("%d%% assistido"), l->progresso);
  }
}


// O foco chega como uma mola, mas a superficie nao precisa obedecer a uma
// reta. A smoothstep deixa os primeiros pixels assentarem no fundo escuro e
// segura o ultimo brilho do accent — uma entrada mais "material" sem criar
// overshoot ou uma animacao mais longa.
static float focoVisual(float f) {
  f = anim_clamp(f, 0.0f, 1.0f);
  return f * f * (3.0f - 2.0f * f);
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

static void superficieItem(GfxRect r, float raio, float f, float a) {
  float v = focoVisual(f);
  if (v <= .001f || a <= .001f) return;
  // LINHA FOCADA DA PRANCHA (VdQGs, 6 de 9 telas): #2D3853 com aro #E5EDFF de
  // 2 px, fixo — sem cor de realce nem placa do perfil (dono, 14/12/2026).
  gfx_cor(r, raio, GFX_TOK_RGB(NV_C_HOME21_C_2D3853), v * a);
  spAroFoco(r, raio, 2.0f, 0.898f, 0.929f, 1.0f, v * a);
  return;
  if (gfx_foco_placa(r, raio, v, a)) return;
  if (ajustes_vidro()) {
    gfx_cor(r, raio, GFX_TOK_RGB(NV_C_GLASS_ROW_FOCUS), GFX_TOK_A(NV_C_GLASS_ROW_FOCUS) * v * a);
    return;
  }
  gfx_rect((GfxRect){ r.x - 14.0f, r.y - 2.0f, r.w + 28.0f, r.h + 30.0f }, 0, GFX_SOMBRA,
           1.0f, 0, 0, 0.5f, GFX_TOK_RGB(NV_C_BIBLIO_DEPTH), .30f * v * a);
  gfx_cor(r, raio, GFX_TOK_RGB(NV_C_SOLID_ROW_FOCUS), v * a);
  { float rp = raio * (r.h < r.w ? r.h : r.w);
    gfx_cor((GfxRect){ r.x + rp, r.y, r.w - 2.0f * rp, 1.0f }, 0.0f,
            GFX_TOK_RGB(NV_C_TEXT_PRIMARY), .06f * v * a); }
}

// CAIXA DE AJUSTE (o interruptor de aparecer, nivel e nome): precisa de um
// fundo em repouso, senao o interruptor boia sem dizer onde a linha comeca.
// Um degrau abaixo do foco: branco a 5 % no vidro, cinza opaco no solido.
static void superficieCaixa(GfxRect r, float raio, float f, float a) {
  if (ajustes_vidro()) gfx_cor(r, raio, 1, 1, 1, .05f * a);
  else gfx_cor(r, raio, GFX_TOK_RGB(NV_C_HOME21_C_191A1E), a);
  superficieItem(r, raio, f, a);
}

// FOCO DE BOTAO (chips da barra, "Adicionar um amigo", as respostas do
// consentimento): o mesmo chipFolha da folha de Fontes. Repouso em branco a
// 8 % (vidro) ou cinza opaco (solido); foco = pilula CHEIA no acento — no
// vidro gfx_vidro_pilula_cheia, no solido com a luz de botao atras — e o texto
// vai para ajustes_tinta_foco (quem chama usa focoVisual, nao focoTexto).
static void botaoSup(GfxRect r, float raio, float f, float a) {
  float v = focoVisual(f), ar, ag, ab;
  if (ajustes_vidro()) gfx_cor(r, raio, 1, 1, 1, .08f * (1.0f - v) * a);
  else gfx_cor(r, raio, GFX_TOK_RGB(NV_C_HOME21_C_24262B), (1.0f - v) * a);
  if (v <= .001f) return;
  if (ajustes_vidro()) { gfx_vidro_pilula_cheia(r, raio, v, a); return; }
  ajustes_acento(&ar, &ag, &ab);
  botao_luz(r, v * .55f, a);
  gfx_cor(r, raio, ar, ag, ab, v * a);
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
static void desenhaSecao(float x, float y, const char *rotulo, float a, int primeira) {
  TxtLinha t = txt_linha_corta(TXT_ILHA_SECAO, rotulo, 243, 242, 239, 255, SP_INTERNO);
  float ty = y + (primeira ? SP_SECAO_AR1 : SP_SECAO_AR);
  txt_desenhar_alpha(t, x + SP_PAD, ty, a);
  gfx_cor((GfxRect){ x + SP_LINHA_X, ty + SP_SECAO_TXT + 10.0f, SP_LINHA_W, 1.0f }, 0.0f,
          1.0f, 1.0f, 1.0f, 0.08f * a);
}

// Secao com a contagem ao lado (a digito, sem chave de i18n nova), em tinta fraca.
static void desenhaSecaoN(float x, float y, int n, const char *rotulo, float a, int primeira) {
  desenhaSecao(x, y, rotulo, a, primeira);
  if (n > 0) {
    char num[16];
    TxtLinha t = txt_linha_corta(TXT_ILHA_SECAO, rotulo, 243, 242, 239, 255, SP_INTERNO);
    TxtLinha c;
    snprintf(num, sizeof num, "%d", n);
    c = txt_linha(TXT_ILHA_SECAO, num, 243, 242, 239, 255);
    txt_desenhar_alpha(c, x + SP_PAD + (float)t.w + 14.0f,
                       y + (primeira ? SP_SECAO_AR1 : SP_SECAO_AR), a * 0.45f);
  }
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
static void rostoIlha(GfxRect r, const char *url, const char *nome, const char *id,
                      int vivo, float a, Uint32 agora) {
  GLuint foto = (url && url[0]) ? tex_obter_larg(url, (int)r.w) : 0;
  if (vivo) gfx_anel_fora(r, 0.5f, 3.0f, 3.0f, SVD_VIVO_R, SVD_VIVO_G, SVD_VIVO_B, a);
  rec_avatar(r, url, foto ? nome : " ", id && id[0] ? id : nome, a);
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
static void capaArte(GfxRect r, const char *url, float raioPx, float a) {
  GLuint tex = url && url[0] ? tex_obter_larg(url, (int)r.w) : 0;
  float raio = raioPx / (r.w < r.h ? r.w : r.h);
  if (tex) {
    gfx_tex_aspect_atual = tex_aspecto(url);
    gfx_card_forcar_cover_atual = 1.0f;
    gfx_rect(r, tex, GFX_CARD, 0.0f, 0.0f, 0.0f, raio, 0, 0, 0, a);
    gfx_card_forcar_cover_atual = 0.0f;
    gfx_tex_aspect_atual = 0.0f;
  } else {
    gfx_cor(r, raio, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, a);
  }
}
// A arte DEITADA de uma recomendacao: o fundo do titulo no catalogo, ou o da
// metahub pelo id do IMDb (a mesma regra de artemetahub.h). Se ela falhar, o
// cartaz recortado no mesmo quadro — o cartao continua deitado, de proposito.
static void capaDeitadaIlha(float dx, float y, float h, const char *imdb, const char *poster, float a) {
  GfxRect c = { SP_X + dx + SP_LINHA_X + SP_LINHA_W - SP_LINHA_PADX - SPI_CAPD_W,
                y + (h - SPI_CAP_H) * 0.5f, SPI_CAPD_W, SPI_CAP_H };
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
// Nota do IMDb em texto ("IMDb 8,1"), com o separador do idioma.
static void notaTexto(char *dst, size_t tam, int nota) {
  if (nota <= 0) { dst[0] = 0; return; }
  snprintf(dst, tam, idioma_ponto_decimal(ajustes_idioma()) ? "IMDb %d.%d" : "IMDb %d,%d",
           nota / 10, nota % 10);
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

// A barra fina de progresso POR CIMA da arte (grade e paisagem): a mesma
// leitura da home, trilho escuro e preenchimento na cor de realce.
static void barraSobreArte(GfxRect arte, int progresso, float a) {
  float p = anim_clamp(progresso / 100.0f, 0.0f, 1.0f), pr, pg, pb;
  GfxRect t = { arte.x + 10.0f, arte.y + arte.h - 14.0f, arte.w - 20.0f, 5.0f };
  GfxRect c = t;
  if (progresso <= 0) return;
  pr = GFX_HEXBYTE_F(0xA4); pg = GFX_HEXBYTE_F(0xBB); pb = 1.0f;   /* 15/12: #A4BBFF, nunca o accent */
  c.w = t.w * p;
  if (ajustes_vidro()) gfx_vidro_chip(t, 0.5f, 0.55f, a);
  else gfx_cor(t, 0.5f, 0.0f, 0.0f, 0.0f, 0.55f * a);
  if (c.w > t.h) gfx_cor(c, 0.5f, pr, pg, pb, a);
}

// A arte de uma celula: textura pela largura de desenho (tex_obter_larg, a
// nota longa em desenhaLinha), recortada em `cover`, ou o esqueleto.
static void arteCelula(GfxRect r, const char *url, float raio, float a) {
  GLuint tex = url && url[0] ? tex_obter_larg(url, (int)r.w) : 0;
  if (tex) {
    gfx_tex_aspect_atual = tex_aspecto(url);
    gfx_card_forcar_cover_atual = 1.0f;
    gfx_rect(r, tex, GFX_CARD, 0.0f, 0.0f, 0.0f, raio, 0, 0, 0, a);
    gfx_card_forcar_cover_atual = 0.0f;
    gfx_tex_aspect_atual = 0.0f;
  } else {
    gfx_cor(r, raio, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, a);
  }
}

// A LINHA EXPANDIDA (acordeao): o indice da linha aberta e o quanto ela cresce.
static int expIdx(void) {
  int i;
  if (ctx_inline_t() < 0.003f || !menuId[0]) return -1;
  for (i = 0; i < nLinhas; i++) if (!strcmp(linhas[i].id, menuId)) return i;
  return -1;
}
// D2-05 (KiqvC): o OK longo EXPANDE o cartao num menu vertical. Cartao de
// 696 (raio 26, #1C222E, aro branco 15,7 %): faixa de 162 com a arte e o
// degrade #121926 da esquerda (100 % -> 93 % em 32 % -> 0 em 70 %), titulo
// 34/600, meta 18/500 #EBF0FB e o progresso 226x5; embaixo, o bloco de acoes do
// ctxmenu. As linhas de baixo descem; a lista rola para mostrar o menu inteiro.
#define SPX_W    696.0f
#define SPX_TOPO 162.0f
static float spxAltura(void) { return SPX_TOPO + ctx_inline_altura(SPX_W, 0.0f); }
static float expExtra(void) { float h = spxAltura() - SP_LINHA_SALVO; return (h > 0 ? h : 0) * ctx_inline_t(); }
static float expExtraBloco(void) { return (spxAltura() + 8.0f) * ctx_inline_t(); }
static void desenhaCartaoMenu(const SPLinha *l, float x, float y, float a) {
  float e = ctx_inline_t(), H = SP_LINHA_SALVO + (spxAltura() - SP_LINHA_SALVO) * e;
  float ca = e < 0.45f ? 0.0f : (e - 0.45f) / 0.55f;
  GfxRect c = { x, y, SPX_W, H };
  /* D2-05/D2-05B (KiqvC/gy00G): o cartao do menu e #1C222E opaco no solido e
     $glass-modal (blur) no vidro — mesma geometria, dois materiais, como o
     painel. */
  if (ajustes_vidro()) {
    gfx_vidro_ou_solido(c, 26.0f / c.h, GFX_VIDRO_DENS_MODAL, a, GFX_TOK_RGB(NV_C_HOME21_C_1C222E), 0.94f);
    gfx_anel(c, 26.0f / c.h, 1.0f, 1, 1, 1, 0.141f * a);
  } else {
    gfx_cor(c, 26.0f / c.h, GFX_TOK_RGB(NV_C_HOME21_C_1C222E), a);
    gfx_anel(c, 26.0f / c.h, 1.0f, 1, 1, 1, 0.157f * a);
  }
  { GfxRecorteAnt ant = gfx_recorte_dentro(x, y, SPX_W, SPX_TOPO < H ? SPX_TOPO : H);
    GfxRect arte = { x, y, SPX_W, SPX_TOPO + 30.0f };
    const float pos[3] = { 0.0f, 0.32f, 0.7f };
    const unsigned cor[3] = { NV_C_HOME21_C_121926FF, NV_C_HOME21_C_121926EE, NV_C_HOME21_C_12192600 };
    capaArte(arte, l->fundo[0] ? l->fundo : l->poster, 26.0f, a);
    gfx_degrade((GfxRect){ x, y, SPX_W, SPX_TOPO }, 0.0f, 1, 3, pos, cor);
    gfx_recorte_voltar(ant); }
  { char meta[192];
    TxtLinha t = txt_linha_corta(TXT_V2_36B, l->titulo, 255, 255, 255, 255, 400.0f);
    if (l->progresso > 0 && l->txtRestante[0]) snprintf(meta, sizeof meta, "%s", l->txtRestante);
    else if (l->ano > 0) snprintf(meta, sizeof meta, "%s · %d", i18n(tipoRotulo(l)), l->ano);
    else snprintf(meta, sizeof meta, "%s", i18n(tipoRotulo(l)));
    txt_desenhar_alpha(t, x + 30.0f, y + 37.0f, a);
    txt_desenhar_alpha(txt_linha_corta(TXT_G18M, meta, 0xEB, 0xF0, 0xFB, 255, 400.0f), x + 30.0f, y + 88.0f, a);
    if (l->progresso > 0) {
      GfxRect tr = { x + 30.0f, y + 120.0f, 226.0f, 5.0f };
      gfx_cor(tr, 0.5f, 1, 1, 1, 0.141f * a);
      gfx_cor((GfxRect){ tr.x, tr.y, tr.w * (float)l->progresso / 100.0f, tr.h }, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_A4BBFF), a);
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
static void focoSombraD2(GfxRect r, float raio, float k) {
  unsigned al = (unsigned)(0x70 * (k < 0.0f ? 0.0f : k > 1.0f ? 1.0f : k));
  if (al) gfx_sombra_caixa(r, raio, 0.0f, 5.0f, 24.0f, 0x80ACFF00u | al);
}
static void desenhaCelulaGrade(int i, float dx, float y, float a) {
  const SPLinha *l = &linhas[i];
  float f = maisAberto ? 0.0f : animFoco[i];
  float x = SP_X + dx + SP_PAD + l->lx;
  GfxRect poster = { x, y, SPG_W, SPG_POSTER_H };
  /* atualizacao 15/12 D2-02 (E5vOSP): foco = sombra #80ACFF70, y+5, blur
     24, sem aro nem superficie. */
  if (f > 0.01f) focoSombraD2(poster, 14.0f, focoVisual(f) * a);
  arteCelula(poster, l->poster, 14.0f / poster.h, a);
  gfx_anel(poster, 14.0f / poster.h, 1.0f, 1, 1, 1, 0.11f * a);
  /* E5vOSP: a grade nao desenha barra de progresso sobre o poster — o
     andamento aparece na Lista e no cartao do menu. E o foco, alem da sombra,
     leva o aro fino claro da prancha (o anel visivel no poster focado). */
  if (f > 0.01f) spAroFoco(poster, 14.0f / poster.h, 2.0f, 0.918f, 0.941f, 1.0f, focoVisual(f) * a);
  { TxtLinha t = txt_linha_corta(f > 0.5f ? TXT_G21BB : TXT_G21S, l->titulo, 255, 255, 255, 255, SPG_W);
    txt_desenhar_alpha(t, x, y + SPG_POSTER_H + 8.0f, a); }
}

// CARTOES PAISAGEM: a arte 16:9 do catalogo (o cartaz recortado quando ela
// nao veio), o titulo e uma linha de apoio — o que falta, quando ha progresso;
// senao tipo e ano.
static void desenhaCelulaPaisagem(int i, float dx, float y, float a) {
  const SPLinha *l = &linhas[i];
  float f = maisAberto ? 0.0f : animFoco[i];
  float x = SP_X + dx + SP_PAD + l->lx;
  char apoio[192];
  GfxRect img = { x, y, SPP_W, SPP_IMG_H };
  if (f > 0.01f) focoSombraD2(img, 14.0f, focoVisual(f) * a);   /* A28yM4 */
  arteCelula(img, l->fundo[0] ? l->fundo : l->poster, 14.0f / img.h, a);
  gfx_anel(img, 14.0f / img.h, 1.0f, 1, 1, 1, 0.11f * a);
  /* A28yM4: idem a grade — sem barra sobre a arte; o que falta ja esta na
     linha de apoio ("44 min restantes"). Foco com o aro fino da prancha. */
  if (f > 0.01f) spAroFoco(img, 14.0f / img.h, 2.0f, 0.918f, 0.941f, 1.0f, focoVisual(f) * a);
  if (l->progresso > 0 && l->txtRestante[0]) snprintf(apoio, sizeof apoio, "%s", l->txtRestante);
  else if (l->ano > 0) snprintf(apoio, sizeof apoio, "%s · %d", i18n(tipoRotulo(l)), l->ano);
  else snprintf(apoio, sizeof apoio, "%s", i18n(tipoRotulo(l)));
  txt_desenhar_alpha(txt_linha_corta(TXT_G21B, l->titulo, 255, 255, 255, 255, SPP_W), x, y + SPP_IMG_H + 5.0f, a);
  txt_desenhar_alpha(txt_linha_corta(TXT_M6_CAP, apoio, 0xC1, 0xCB, 0xD9, 255, SPP_W), x, y + SPP_IMG_H + 40.0f, a);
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
static void desenhaLinha(int i, float dx, float y, float a) {
  const SPLinha *l = &linhas[i];
  float f = maisAberto ? 0.0f : animFoco[i], v = focoVisual(f);
  float rx = SP_X + dx + SP_LINHA_X, tx = rx + SV_TEXTO_X, tw = SP_LINHA_W - SV_TEXTO_X - SV_PAD_H;
  char buf[192], meta[256];
  GfxRect poster = { rx + SV_PAD_H, y + SV_PAD_V, SV_POSTER_W, SV_POSTER_H };
  if (i == expIdx() && !linhaDono) {
    desenhaLinhaAberta(i, dx, y, a);
    return;
  }
  /* Piloto v2: foco = superficie cheia do material, sem filete (D2-01) —
     $solid-row-focus no solido, $glass-row-focus no vidro. */
  if (!linhaDono && v > 0.001f) {
    if (ajustes_vidro())
      gfx_cor((GfxRect){ rx, y, SP_LINHA_W, SV_LINHA_H }, SP_LINHA_RAIO / SV_LINHA_H,
              GFX_TOK_RGB(NV_C_GLASS_ROW_FOCUS), GFX_TOK_A(NV_C_GLASS_ROW_FOCUS) * v * a);
    else
      gfx_cor((GfxRect){ rx, y, SP_LINHA_W, SV_LINHA_H }, SP_LINHA_RAIO / SV_LINHA_H,
              GFX_TOK_RGB(NV_C_SOLID_ROW_FOCUS), v * a);
  }

  // PELA LARGURA DE DESENHO, e nao tex_obter (ver tex_cache.h). Esqueleto
  // visivel enquanto o cartaz nao chega.
  capaArte(poster, l->poster, 12.0f, a);   /* v2: $r-compact */

  /* Em progresso com duracao confiavel: "T2 E4 · 22 min restantes" e o
     trilho 200 x 6 (#FFFFFF24, preenchimento #A4BBFF, round(200 x pos/dur)).
     Sem duracao, nem barra nem estimativa. */
  int barra = l->progresso > 0 && l->progresso < 100 && l->restanteMin > 0;
  meta[0] = 0;
  if (l->progresso > 0) {
    if (l->temporada > 0 && l->episodio > 0 && l->restanteMin > 0)
      snprintf(meta, sizeof meta, i18n("T%d E%d · %d min restantes"), l->temporada, l->episodio, l->restanteMin);
    else if (l->temporada > 0 && l->episodio > 0)
      snprintf(meta, sizeof meta, i18n("T%d E%d"), l->temporada, l->episodio);
    else if (l->restanteMin > 0)
      snprintf(meta, sizeof meta, i18n("%d min restantes"), l->restanteMin);
  }
  if (!meta[0]) {
    juntar(meta, sizeof meta, i18n(tipoRotulo(l)));
    juntar(meta, sizeof meta, l->meta);
    if (l->cat && grupoAtual != SORG_GRUPO_CATEGORIA)
      juntar(meta, sizeof meta, sorg_categoria_nome_id(l->cat));
  }
  /* Piloto v2: titulo no papel de linha ($txt-row 25/500), meta no corpo
     ($txt-body 21/400) — os NV_TXT_* direto, sem mudar os TXT_* globais. */
  { TxtLinha tt = txt_linha_corta(TXT_PAPEL_ROW, l->titulo, 0xF5, 0xF7, 0xFF, 255, tw);
    TxtLinha tm = txt_linha_corta(TXT_PAPEL_BODY, meta, 0xC1, 0xCB, 0xD9, 255, tw);
    float bloco = (float)tt.h + 4.0f + (float)tm.h + (barra ? 8.0f + SV_BARRA_H : 0.0f);
    float ty = y + (SV_LINHA_H - bloco) * 0.5f;
    txt_desenhar_alpha(tt, tx, ty, a);
    ty += (float)tt.h + 4.0f;
    txt_desenhar_alpha(tm, tx, ty, a * 0.92f);
    ty += (float)tm.h + 8.0f;
    if (barra) {
      float w = roundf(SV_BARRA_W * (float)l->progresso / 100.0f);
      gfx_cor((GfxRect){ tx, ty, SV_BARRA_W, SV_BARRA_H }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_SEG), GFX_TOK_A(NV_C_GLASS_SEG) * a);
      if (w >= SV_BARRA_H) gfx_cor((GfxRect){ tx, ty, w, SV_BARRA_H }, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_A4BBFF), a);
    } }
  (void)buf;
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
  float f = (linha >= 0 && linha < SP_MAX && !maisAberto) ? animFoco[linha] : 0.0f, v = focoVisual(f);
  float dotPad = !r->visto ? 8.0f : 0.0f;
  float px = SP_X + dx + SP_LINHA_INT_X + dotPad, tx = px + SPI_AV + SPI_AV_GAP;
  float larg = SP_X + dx + SP_LINHA_X + SP_LINHA_W - SP_LINHA_PADX - SPI_CAPD_W - 18.0f - tx;
  char l2[256], l3[320], q[64], nota[24];
  int pct, te, ee, est;
  const float RH = 81.0f;   /* OK9s4: linha de 81, passo 97 */
  { GfxRect c = { SP_X + dx + 32.0f, y, 696.0f, RH };
    superficieItem(c, SP_LINHA_RAIO / c.h, f, a); }
  // "NAO LIDA" E UM PONTO DE ACENTO com folga visivel antes do avatar (B7-03).
  if (!r->visto) {
    float ar, ag, ab;
    ajustes_acento(&ar, &ag, &ab);
    gfx_cor((GfxRect){ SP_X + dx + SP_LINHA_X + 7.0f, y + RH * 0.5f - 4.0f, 8.0f, 8.0f },
            0.5f, ar, ag, ab, a);
  }
  // O MESMO ROSTO DA ATIVIDADE: quem mandou e o que distingue uma linha da
  // outra antes de qualquer leitura (o pedido original do dono), e a linha
  // diz a frase do feed — "Gustavo te mandou" — como a primeira do mockup.
  rostoIlha((GfxRect){ SP_X + dx + 44.0f, y + 16.5f, 48.0f, 48.0f },
            r->deAvatar, r->deNome, r->de, 0, a, agora);
  capaDeitadaIlha(dx, y, RH, r->imdb, r->poster, a);
  // TITULO · FILME OU SERIE · NOTA: o tipo e a nota continuam (a linha nao
  // dizia se era um filme de duas horas ou oito temporadas), agora em texto.
  // A nota vem do proprio RecItem: o titulo recomendado costuma NAO estar no
  // catalogo de quem recebe.
  snprintf(l2, sizeof l2, "%s", r->titulo);
  juntar(l2, sizeof l2, i18n(r->tipo[0] && !strncmp(r->tipo, "series", 6) ? "Série" : "Filme"));
  notaTexto(nota, sizeof nota, r->nota);
  juntar(l2, sizeof l2, nota);
  // QUANDO, O MEU ESTADO NO QUE ME MANDARAM (tela A: "Você começou · T1E3")
  // e a frase dele entre aspas — o andar de baixo do mockup, a 38 %.
  rec_quando_texto(q, sizeof q, r->criado);
  snprintf(l3, sizeof l3, "%s", q);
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
    est = 0;
  } else
  if (est == 2) juntar(l3, sizeof l3, i18n("Você viu"));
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
  (void)px;
  andaresIlha(SP_X + dx + 106.0f, y, RH, larg, v, a, r->deNome, i18n("te mandou"), l2, l3);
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
#define SP_SEG_VAO   4.0f
#define SP_SEG_ICO  20.0f   // o icone Lucide da aba (compacto D1)
#define SP_SEG_PX   11.0f   // recuo lateral de cada segmento
#define SP_SEG_NUM   6.0f
static const char *rotuloAba(int i) {
  return i == SP_ABA_SENSE ? "Sense"
       : i == SP_ABA_SALVOS ? "Salvos" : i == SP_ABA_ATIVIDADE ? "Atividade"
       : i == SP_ABA_SOCIAL ? "Amigos" : i == SP_ABA_AGENDA ? "Agenda" : "Avisos";
}
// MARCA DO SENSE (prancha D8-11): disco azul com a estrela de quatro pontas
// em branco. Aproxima o sense-o1-mark-v1 (shader) parado.
static void senseMarca(GfxRect r, float a) {
  gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_5C80F2), a);
  float k = r.w * 0.62f;
  gfx_icone((GfxRect){ r.x + (r.w - k) * 0.5f, r.y + (r.h - k) * 0.5f, k, k }, "aj_sparkle", 1, 1, 1, a);
}
static const char *iconeAba(int i) {
  return i == SP_ABA_SENSE ? "aj_sparkles"
       : i == SP_ABA_SALVOS ? "aj_bookmark" : i == SP_ABA_ATIVIDADE ? "aj_activity"
       : i == SP_ABA_SOCIAL ? "aj_users" : i == SP_ABA_AGENDA ? "aj_calendar" : "aj_bell";
}
// A CONTAGEM AO LADO DO ICONE (".sg .n" do mockup), 16 px a 35 %. O que ha de
// NOVO (recomendacao recebida, aviso nao lido) e estado: o numero passa a ser o
// das novidades e vai no acento. `*novo` diz qual dos dois. 0 = sem numero.
static int contaDaAba(int i, int *novo) {
  int n;
  *novo = 0;
  if (i == SP_ABA_SALVOS) return nLinhas;
  if (i == SP_ABA_SOCIAL) {
    // PEDIDO DE AMIZADE CONTA COMO NOVIDADE da aba (06/10): o numero aceso no
    // acento e o primeiro sinal, antes de abrir, de que alguem te adicionou.
    if ((n = recomenda_n_novas() + recomenda_n_pedidos()) > 0) { *novo = 1; return n; }
    return socialvis_n_amigos();
  }
  if (i == SP_ABA_AVISOS) {
    if ((n = avisos_n_novos()) > 0) { *novo = 1; return n; }
    return avisos_lista_n();
  }
  if (i == SP_ABA_AGENDA) return nAg;
  return 0;
}
static float segLarguraModo(int i, TxtLinha *num, int cor, int comNum, int comTexto) {
  int novo = 0, n = comNum ? contaDaAba(i, &novo) : 0;
  char b[16];
  num->w = 0; num->h = 0; num->tex = 0;
  if (n > 0) {
    float ar, ag, ab;
    snprintf(b, sizeof b, "%d", n > 99 ? 99 : n);
    ajustes_acento(&ar, &ag, &ab);
    *num = novo ? txt_linha(TXT_ILHA_NUM, b, (int)(ar * 255), (int)(ag * 255), (int)(ab * 255), 255)
                : txt_linha(TXT_ILHA_NUM, b, cor, cor, cor, 255);
  }
  float baseW = comTexto ? (float)txt_linha(TXT_ILHA_SEG, i18n(rotuloAba(i)), cor, cor, cor, 255).w : 20.0f;
  float numW = num->w > 0 ? (novo ? fmaxf(22.0f, (float)num->w + 12.0f) : (float)num->w) : 0.0f;
  return baseW + SP_SEG_PX * 2.0f + (numW > 0.0f ? SP_SEG_NUM + numW : 0.0f);
}
#define SP_SEG_LAPIS (SP_SEG_ICO + SP_SEG_PX * 2.0f)
// Largura da faixa. Com 6 abas, se todos os rotulos nao couberem na largura
// disponivel (escalas maiores / idiomas longos), a aba ativa mantem o rotulo
// e as inativas recolhem para o icone, mantendo a faixa dentro da ilha.
static float abasLarguraModo(int todasContagens, int todosTextos) {
  float w = SP_SEG_PAD * 2.0f - SP_SEG_VAO + SP_SEG_LAPIS + SP_SEG_VAO;
  int i;
  for (i = 0; i < SP_ABA_N; i++) {
    TxtLinha n;
    int id = abaOrdem[i];
    if (!abaNaFaixa(id)) continue;
    w += segLarguraModo(id, &n, 255, todasContagens || id == aba, todosTextos) + SP_SEG_VAO;
  }
  return w;
}

// PONTEIRO (#99) NA FAIXA DE ABAS, NA BARRA DE CHIPS E NAS LINHAS DAS OUTRAS
// ABAS. Tudo pelas variaveis das setas: passar por cima da faixa poe o foco
// nela (SP_FOCO_ABAS; o lapis com editLapis), um chip poe SP_FOCO_BARRA e
// barraFoco, uma linha de Atividade/Agenda/Avisos/Amigos poe `foco`. O clique
// numa aba TROCA para ela (a seta tambem troca na hora, sem OK); no lapis, num
// chip ou numa linha, o clique e o OK de sempre. So com o painel assentado
// (spPont, em desenharPainel) e sem escolha, teclado ou edicao por cima.
static int spPont;
static int spPontVale(void) { return aberto && !pop && !maisAberto && !tecladoPara && !editando && !ctx_aberto(); }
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
    if (aba == SP_ABA_SOCIAL) fim += socialAlt(i);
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
static void ponteiroChip(int k, int b) {
  (void)b;
  if (!spPontVale() || !temBarra() || k < 0 || k >= nChips() || (foco == SP_FOCO_BARRA && barraFoco == k)) return;
  foco = SP_FOCO_BARRA; barraFoco = k; editLapis = 0; faixaExpandida = 0;
}
static void ponteiroLinhaAba(int i, int b) {
  (void)b;
  if (!spPontVale() || aba == SP_ABA_SALVOS || i < 0 || i >= nVisiveis() || i == foco) return;
  foco = i; editLapis = 0; faixaExpandida = 0;
}
static void ponteiroMaisFoco(int i, int b) {
  (void)b;
  if (!maisAberto || i < 0 || i >= maisN) return;
  maisFoco = i;
}
static void ponteiroMaisOk(int i, int b) {
  (void)b;
  if (!maisAberto || i < 0 || i >= maisN) return;
  maisFoco = i;
  maisExecutar();
}

// A FAIXA DE ABAS na linha do titulo, a direita dele: um seletor segmentado
// compacto (icone + contagem), a aba aberta num segmento um degrau mais claro
// e, com o D-pad na faixa, esse segmento vira a pilula cheia no acento (foco
// de botao). O NOME da aba aberta e o titulo grande; as outras se leem pelo
// icone e pela posicao. No fim, o lapis (Editar). Sem animacao de cor de
// proposito: a cor faz parte da chave do cache de linhas de text.c.
// BARRA DE ABAS DA PRANCHA (D1/D8-11, MCmkG): pilula de 50 de altura com 5 de
// margem, itens de 44x40 a 2 px um do outro, icones de 21 (a marca do Sense em
// 24), aba ativa num disco #2F3C61 com aro #A4BBFF discreto. Sem cor de
// realce; com o foco na barra o item ativo ganha o aro claro de 2 px.
#define D1_ITEM_W 44.0f
#define D1_ITEM_H 40.0f
#define D1_GAP     2.0f
#define D1_PAD     5.0f
static int abasD1N(void) {
  int n = editando ? 0 : 1;   /* o lapis (some na edicao, D1-03) */
  for (int pos = 0; pos < SP_ABA_N; pos++) if (abaNaFaixa(abaOrdem[pos])) n++;
  return n;
}
static int contaDaAba(int i, int *novo);
// Aba ativa com contagem: icone em +15,5 e numero 16/600 em +42,5 (vgCDw), e a
// pilula cresce com o numero (12 de folga a direita); piso 68.
static float abaAtivaW(int cont) {
  char b[8]; snprintf(b, sizeof b, "%d", cont > 99 ? 99 : cont);
  TxtLinha tn = txt_linha(TXT_ILHA_NUM, b, 0xD5, 0xED, 0xFF, 255);
  float w = 42.5f + (float)tn.w + 12.0f;
  return w < 68.0f ? 68.0f : w;
}
static float abasLarguraD1(void) {
  int n = abasD1N(), nv = 0;
  float extra = 0.0f;
  /* v2-2: a pilula da aba ativa cresce com o selo de contagem — a largura da
     faixa inteira precisa saber, senao o lapis sai pelo lado de fora. */
  if (!editando) { int c0 = contaDaAba(aba, &nv);
    if (c0 > 0) extra = abaAtivaW(c0) - D1_ITEM_W; }
  return D1_PAD * 2.0f + (float)n * D1_ITEM_W + (float)(n - 1) * D1_GAP + extra;
}
static void desenhaAbas(float dx, float a, float larguraDisp) {
  (void)larguraDisp;
  const float w0 = abasLarguraD1(), h0 = 50.0f;
  const float x0 = SP_X + dx + SP_W - 32.0f - w0, y0 = SP_ABAS_Y;
  GfxRect caixa = { x0, y0, w0, h0 };
  gfx_cor(caixa, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_080B10), 0.37f * a);
  gfx_anel(caixa, 0.5f, 1.0f, 1, 1, 1, 0.078f * a);
  float x = x0 + D1_PAD;
  for (int pos = 0; pos <= SP_ABA_N; pos++) {
    int lapis = (pos == SP_ABA_N);
    int i = lapis ? -1 : abaOrdem[pos];
    if (!lapis && !abaNaFaixa(i)) continue;
    if (lapis && editando) continue;
    int ativa = !lapis && i == aba;
    int focada = !maisAberto && foco == SP_FOCO_ABAS && !focoTitulo && !editando && (lapis ? editLapis : (ativa && !editLapis));
    int abaCont = 0, novoC = 0;
    /* v2-2 (Sf7XR/vgCDw): o selo de contagem volta na aba ativa — icone a
       +15,5 e o numero 16/600 #D5EDFF a +42,5; a pilula cresce com o numero
       (12 de folga), piso 68. Sem contagem a aba fica so o icone, 44 x 40. */
    if (ativa) abaCont = contaDaAba(i, &novoC);
    GfxRect p = { x, y0 + D1_PAD, abaCont > 0 ? abaAtivaW(abaCont) : D1_ITEM_W, D1_ITEM_H };
    if (spPont) ponteiro_alvo(p.x, y0, p.w, h0, ponteiroAbasFoco,
                              lapis ? ponteiroLapisAbrir : ponteiroAbaAbrir, i, lapis);
    if (ativa) {
      pilAlvoX = p.x; pilAlvoW = p.w;
      if (!pilIni) { pilX = pilAlvoX; pilW = pilAlvoW; pilXv = pilWv = 0.0f; pilIni = 1; }
      GfxRect d = { pilX, p.y, pilW, p.h };
      gfx_cor(d, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_2F3C61), a);
      gfx_anel(d, 0.5f, 1.0f, GFX_TOK_RGB(NV_C_HOME21_C_A4BBFF), 0.21f * a);
      if (focada) spAroFoco(d, 0.5f, 2.0f, 0.918f, 0.941f, 1.0f, a);
    } else if (focada) {
      gfx_cor(p, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_2C3956), a);
      spAroFoco(p, 0.5f, 2.0f, 0.918f, 0.941f, 1.0f, a);
    }
    float c = ativa || focada ? 0.96f : 0.706f, cg = ativa || focada ? 0.96f : 0.737f, cb = ativa || focada ? 0.98f : 0.792f;
    if (i == SP_ABA_SENSE) senseMarca((GfxRect){ p.x + 10.0f, p.y + 8.0f, 24.0f, 24.0f }, a);
    else if (ativa) gfx_icone((GfxRect){ p.x + (abaCont > 0 ? 15.5f : 11.5f), p.y + 9.5f, 21.0f, 21.0f },
                              iconeAba(i), 0.643f, 0.733f, 1.0f, a);
    else gfx_icone((GfxRect){ p.x + 11.5f, p.y + 9.5f, 21.0f, 21.0f },
                   lapis ? "aj_pencil" : iconeAba(i), c, cg, cb, a);
    if (ativa && abaCont > 0) {   /* vgCDw: "5" em 16/600 #D5EDFF ao lado */
      char b[8]; snprintf(b, sizeof b, "%d", abaCont > 99 ? 99 : abaCont);
      TxtLinha tn = txt_linha(TXT_ILHA_NUM, b, 0xD5, 0xED, 0xFF, 255);
      txt_desenhar_alpha(tn, p.x + 42.5f, p.y + (p.h - (float)tn.h) * 0.5f, a);
    }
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
static void chipD2(int k, const char **val, const char **icone) {
  if (aba == SP_ABA_SOCIAL) { *val = SOCIAL_CURTO[sorg_social()]; *icone = "aj_arrow-up-down"; return; }
  switch (k) {
    case SPB_ORDEM:  *val = ORDEM_CURTO[sorg_ordem()]; *icone = "aj_arrow-up-down"; break;
    case SPB_GRUPO:  *val = GRUPO_CURTO[sorg_grupo()]; *icone = "aj_layers"; break;
    case SPB_ESTILO: *val = ESTILO_CURTO[sorg_estilo()];
                     *icone = sorg_estilo() == SORG_ESTILO_LISTA ? "aj_list" : ESTILO_ICONE[sorg_estilo()]; break;
    default:         *val = "Categorias"; *icone = "aj_folder"; break;
  }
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
static float barraRol;
static float chipD2Largura(int k) {
  const char *val, *icone;
  chipD2(k, &val, &icone);
  TxtLinha t = txt_linha(TXT_G20M, i18n(val), 255, 255, 255, 255);
  return 80.0f + (float)t.w;
}
static void desenhaBarraD2(float dx, float a) {
  int k, n = nChips();
  float xs[SPB_N], ws[SPB_N], tot = 0.0f, alvo = barraRol;
  for (k = 0; k < n; k++) { ws[k] = chipD2Largura(k); xs[k] = tot; tot += ws[k] + 10.0f; }
  tot -= 10.0f;
  if (tot <= SP_INTERNO_D2) alvo = 0.0f;
  else if (barraFoco >= 0 && barraFoco < n) {
    if (xs[barraFoco] + ws[barraFoco] - alvo > SP_INTERNO_D2) alvo = xs[barraFoco] + ws[barraFoco] - SP_INTERNO_D2;
    if (xs[barraFoco] < alvo) alvo = xs[barraFoco];
    if (alvo > tot - SP_INTERNO_D2) alvo = tot - SP_INTERNO_D2;
  }
  barraRol = ajustes_animacoes_reduzidas() ? alvo : barraRol + (alvo - barraRol) * 0.25f;
  if (fabsf(alvo - barraRol) < 0.5f) barraRol = alvo;
  float x0 = SP_X + dx + 32.0f;
  GfxRecorteAnt rAnt = gfx_recorte_dentro(x0, SP_OPC_Y - 4.0f, SP_INTERNO_D2, SP_OPC_H + 8.0f);
  for (k = 0; k < n; k++) {
    const char *val, *icone;
    float f = animBarra[k], v = focoVisual(f);
    GfxRect r = { x0 + xs[k] - barraRol, SP_OPC_Y, ws[k], SP_OPC_H };
    chipD2(k, &val, &icone);
    if (spPont) ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroChip, NULL, k, 0);
    if (k == barraFoco) popChipR = r;
    /* repouso $glass-chip 8 % com fio 7 % (prancha v2: $glass-chip #FFFFFF14 sobre painel ~ $glass-seg com aro leve); foco #2C3853 fixo, sem accent do perfil */
    gfx_cor(r, 0.5f, 1, 1, 1, 0.078f * a * (1.0f - v));
    gfx_anel(r, 0.5f, 1.0f, 1, 1, 1, 0.07f * a * (1.0f - v));
    /* Piloto v2 (DXgyV): chip focado = pilula $solid-row-focus cheia, a
       mesma superficie do foco de linha — nao o #2C3853 antigo. */
    if (v > 0.001f) gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_SOLID_ROW_FOCUS), v * a);
    float ic = .85f * 243.0f / 255.0f + (1.0f - .85f * 243.0f / 255.0f) * v;
    gfx_icone((GfxRect){ r.x + 14.0f, r.y + 12.0f, 20.0f, 20.0f }, icone, ic, ic, ic, a);
    TxtLinha vr = txt_linha(TXT_G20M, i18n(val), SPI_FG_R, SPI_FG_G, SPI_FG_B, 255);
    TxtLinha vf = txt_linha(TXT_G20M, i18n(val), 255, 255, 255, 255);
    float ty = r.y + (r.h - (float)vr.h) * 0.5f;
    txt_desenhar_alpha(vr, r.x + 42.0f, ty, a * 0.92f * (1.0f - v));
    txt_desenhar_alpha(vf, r.x + 42.0f, ty, a * v);
    gfx_icone((GfxRect){ r.x + r.w - 30.0f, r.y + 14.0f, 16.0f, 16.0f }, "aj_chevron-down", ic, ic, ic, a * 0.8f);
  }
  gfx_recorte_voltar(rAnt);
}
static void desenhaBarra(float dx, float a) {
#ifdef NV_TOUCH_UI
  if (!telefoneui_ativo())
#endif
  { desenhaBarraD2(dx, a); return; }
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
    float f = maisAberto ? 0.0f : animBarra[k], v = focoVisual(f), w, ix;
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

// Menu "Mais" interno de Salvos (B7-07 / B7-08): sempre solido (0 blur) nos
// dois materiais, 704x216 (3 itens) ou 704x152 (2 itens), foco exclusivo em
// Categoria (sem 2o foco ativo atras) e ponteiro isolado por ponteiro_camada().
static void desenhaMais(float a) {
  float am, raioCaixa;
  GfxRect caixa;
  int i;
  if (!maisAberto && valor06(maisFade, movClock) < 0.002f) return;
  am = anim_clamp(valor06(maisFade, movClock), 0.0f, 1.0f) * a;
  if (am < 0.002f) return;
  if (maisAberto) ponteiro_camada();
  caixa = maisCalcularRect(spPainelDx(), &maisInvertido);
  maisRectAtual = caixa;
  raioCaixa = (caixa.w < caixa.h ? caixa.w : caixa.h);
  raioCaixa = raioCaixa > 1.0f ? SP_MAIS_RAIO / raioCaixa : 0.0f;
  if (raioCaixa > 0.5f) raioCaixa = 0.5f;
  gfx_sombra_sob((GfxRect){ caixa.x - 16.0f, caixa.y - 6.0f, caixa.w + 32.0f, caixa.h + 36.0f },
                 1.0f, 0.0f, 0.5f, GFX_TOK_RGB(NV_C_BIBLIO_DEPTH), 0.55f * am,
                 caixa, SP_MAIS_RAIO, am);
  maisSolidoUsado = 1;
  gfx_cor(caixa, raioCaixa, GFX_TOK_RGB(NV_C_GLASS_SOLID), am);
  gfx_anel(caixa, raioCaixa, 1.0f, GFX_TOK_RGB(NV_C_GLASS_DIVIDER), GFX_TOK_A(NV_C_GLASS_DIVIDER) * am);
  for (i = 0; i < maisN; i++) {
    float ry = caixa.y + SP_MAIS_PAD_Y + (float)i * SP_MAIS_PASSO;
    GfxRect row = { caixa.x + SP_MAIS_PAD_X, ry, caixa.w - SP_MAIS_PAD_X * 2.0f, SP_MAIS_ROW_H };
    float raioRow = row.h > 1.0f ? SP_MAIS_ROW_R / row.h : 0.0f;
    float f = maisAberto ? maisAnim[i] : 0.0f;
    float v = focoVisual(f);
    const char *lbl = maisRotulo(maisAcoes[i]);
    if (maisAberto && am > 0.9f)
      ponteiro_alvo(row.x, row.y, row.w, row.h, ponteiroMaisFoco, ponteiroMaisOk, i, 0);
    if (v > 0.001f)
      gfx_cor(row, raioRow, GFX_TOK_RGB(NV_C_BIBLIO_ROW_SOLID), v * am);
    gfx_icone((GfxRect){ row.x + 20.0f, row.y + (row.h - 22.0f) * 0.5f, 22.0f, 22.0f },
              maisIcone(maisAcoes[i]), GFX_TOK_RGB(NV_C_TEXT_PRIMARY), (0.78f + 0.22f * v) * am);
    {
      float tw = row.w - 76.0f;
      TxtLinha rep = txt_linha_corta(TXT_ILHA_ITEM, lbl, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, tw);
      TxtLinha foc = txt_linha_corta(TXT_ILHA_NOME, lbl, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255, tw);
      txt_desenhar_alpha(rep, row.x + 56.0f, row.y + (row.h - (float)rep.h) * 0.5f,
                         0.88f * (1.0f - v) * am);
      txt_desenhar_alpha(foc, row.x + 56.0f, row.y + (row.h - (float)foc.h) * 0.5f,
                         v * am);
    }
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

static void desenhaExcluirCat(float a) {
  const float pad = MODAL21_FOLHA_MARGEM, w = MODAL21_PERGUNTA_W - 2.0f * pad;
  const float linha = 29.0f;
  float th = txt_bloco_corta(TXT_PAPEL_BODY_L, popSub, GFX_TOK_BYTES(NV_C_GLASS_FG),
                              0, 0, w, linha, 0, 4);
  // A prancha reserva duas linhas para o aviso. A tradução pode precisar de mais.
  float h = 2.0f * pad + 40.0f + NV_SP_BLOCKS + fmaxf(2.0f * linha, th) + NV_SP_COLUMNS + MODAL21_BOTAO_H;
  GfxRect m = { (NV_TELA_W - MODAL21_PERGUNTA_W) * 0.5f, roundf((NV_TELA_H - h) * 0.5f),
                MODAL21_PERGUNTA_W, h };
  modal21_desenhar_fundo((GfxRect){0, 0, NV_TELA_W, NV_TELA_H}, m, NV_R_ISLAND, a);
  modal21_cabecalho_relogio(m, pad, m.y + pad, popTitulo, a);
  float x = m.x + pad;
  txt_bloco_corta(TXT_PAPEL_BODY_L, popSub, GFX_TOK_BYTES(NV_C_GLASS_FG),
                  x, m.y + pad + 40.0f + NV_SP_BLOCKS, w, linha, a * GFX_TOK_A(NV_C_GLASS_FG_66), 4);
  float nat[2] = { modal21_botao_largura(popL[0].rot, NULL), modal21_botao_largura(popL[1].rot, NULL) };
  float larg[2];
  modal21_botoes_dividir(w, 2, nat, larg);
  for (int i = 0; i < 2; i++) {
    GfxRect r = { x, m.y + h - pad - MODAL21_BOTAO_H, larg[i], MODAL21_BOTAO_H };
    modal21_botao(r, popL[i].rot, NULL, i == popFoco, i ? MODAL21_BTN_PERIGO : MODAL21_BTN_NORMAL, a);
    if (a > 0.99f) ponteiro_alvo(r.x, r.y, r.w, r.h, focoExcluirCat, okExcluirCat, i, popCat);
    x += r.w + MODAL21_BOTAO_GAP;
  }
}

// A ESCOLHA por cima do painel: um veu sobre a lista, a folha no centro do
// painel com o titulo, a frase de apoio e as opcoes. A atual leva o "check".
static void desenhaPop(float a) {
  float e, h, w, x, y, topoL, janela, ph, menorLado, raioP;
  int i, vis, algumIcone;
  if (!pop) return;
#if defined(NV_DESKTOP_UI) && defined(__APPLE__)
  if(layout_desktop_ativo() && pop!=POP_EXCLUIR) {
    DesktopMenuItem items[POP_MAX];
    for(int k=0;k<popN;k++) items[k]=(DesktopMenuItem){i18n(popL[k].rot),"slider.horizontal.3",k+1,popL[k].marcado,0};
    SDL_Window *window=SDL_GL_GetCurrentWindow();int ww=1280,hh=800;
    if(window) SDL_GetWindowSize(window,&ww,&hh);
    int selected=desktop_native_menu(items,popN,ponteiro_x()*ww/NV_TELA_W,ponteiro_y()*hh/NV_TELA_H);
    if(selected>0 && selected<=popN) {popFoco=selected-1;popOk();} else pop=POP_NADA;
    return;
  }
#endif
  ponteiro_camada();   // a escolha aberta tem o teclado: a lista de tras nao vale
  e = anim_suave(popEntrada) * a;
  if (perguntaCategoriaTV()) { desenhaExcluirCat(e); return; }
  ph = spAltura();
  menorLado = SP_W < ph ? SP_W : ph;
  raioP = menorLado > 1.0f ? SP_RAIO / menorLado : 0.0f;
  if (raioP > 0.5f) raioP = 0.5f;
  vis = popN < POP_VISIVEIS ? popN : POP_VISIVEIS;
  janela = (float)vis * (POP_LINHA_H + POP_LINHA_VAO) - POP_LINHA_VAO;
  // D3-01 (A4foX, atualizacao da prancha): POP de 352 (raio 24, #202023, aro branco 14 %, sombra 0,20
  // blur 60 a 40 %) logo abaixo do chip dono (8 de ar), cabecalho 16/500
  // #C1CBD9 em +16, opcoes 328x52 em pilula a partir de +41, passo 58, texto
  // 21/600, check de 20 na marcada. Nasce do chip: 0,96 -> 1 e fade (200 ms);
  // reduzido, so o fade. Sem chip dono (Mover, Excluir...), centrado.
  topoL = 41.0f + (popSub[0] ? 26.0f : 0.0f);
  w = 352.0f;
  h = topoL + janela + 16.0f;
  if (popDoChip && popChipR.w > 0.0f) { x = popChipR.x; y = popChipR.y + popChipR.h + 8.0f; }
  else { x = SP_X + (SP_W - w) * 0.5f; y = SP_Y + (spAltura() - h) * 0.42f; }
  if (y + h > SP_Y + spAltura() - 24.0f) y = SP_Y + spAltura() - 24.0f - h;
  // A lista de tras esmaece (45 %).
  gfx_cor((GfxRect){ SP_X, SP_Y + 200.0f, SP_W, spAltura() - 200.0f }, 0.0f, GFX_TOK_RGB(NV_C_HOME21_C_14171D), 0.55f * e);
  { float k = ajustes_animacoes_reduzidas() ? 1.0f : 0.96f + 0.04f * anim_suave(popEntrada);
    float cx = popDoChip ? x : x + w * 0.5f;
    x = cx + (x - cx) * k; y = y + (1.0f - k) * -10.0f; w *= k; h *= k; }
  { GfxRect r = { x, y, w, h };
    gfx_rect((GfxRect){ x - 30.0f, y - 10.0f, w + 60.0f, h + 80.0f }, 0, GFX_SOMBRA,
             1.0f, 0, 0, 0.5f, 0, 0, 0, .40f * e);
    gfx_cor(r, 24.0f / h, GFX_TOK_RGB(NV_C_HOME21_C_202023), e);
    gfx_anel(r, 24.0f / h, 1.0f, 1, 1, 1, 0.141f * e); }
  { TxtLinha t = txt_linha_corta(TXT_G21B, popTitulo, 0xF3, 0xF2, 0xEF, 255, w - 32.0f);
    txt_desenhar_alpha(t, x + 16.0f, y + 16.0f, e * 0.66f); }
  if (popSub[0]) {
    TxtLinha t = txt_linha_corta(TXT_M6_CAP_FORTE, popSub, 0xC1, 0xCB, 0xD9, 255, w - 32.0f);
    txt_desenhar_alpha(t, x + 16.0f, y + 42.0f, e * 0.7f);
  }
  { int k; algumIcone = 0; for (k = 0; k < popN; k++) if (popL[k].icone) algumIcone = 1; }
  gfx_recorte(x, y + topoL - 4.0f, w, janela + 8.0f);
#ifdef NV_TOUCH_UI
  toquerol_vincular(&toquePop, (GfxRect){x, y + topoL, w, janela}, gfx_escala(),
                   0, popN * (POP_LINHA_H + POP_LINHA_VAO) - POP_LINHA_VAO - janela, 1, &popRol);
  if (e > .99f) ponteiro_rolagem(toquePopRolar);
#endif
  for (i = 0; i < popN; i++) {
    float ry = y + topoL + (float)i * (POP_LINHA_H + POP_LINHA_VAO) - popRol;
    float f = popAnim[i], tx = x + 32.0f;
    GfxRect r = { x + 16.0f, ry, w - 32.0f, POP_LINHA_H };
    if (ry + POP_LINHA_H < y + topoL - 4.0f || ry > y + topoL + janela + 4.0f) continue;
#ifdef NV_TOUCH_UI
    if (e > .99f) ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, y + topoL, y + topoL + janela, toquePopFocar, toquePopOk, i, 0);
#endif
    if (f > 0.01f) {
      /* D3-01 (A4foX): opcao em foco = pilula $solid-row-focus cheia, sem
         filete — a mesma superficie do foco de linha do piloto v2. Raio 14
         na linha de 52 (na prancha r:14 absoluto). */
      gfx_cor(r, 14.0f / r.h, GFX_TOK_RGB(NV_C_SOLID_ROW_FOCUS), f * e);
    }
    if (popL[i].icone) gfx_icone((GfxRect){ tx, ry + (POP_LINHA_H - 20.0f) * 0.5f, 20.0f, 20.0f },
                                 popL[i].icone, 1, 1, 1, e);
    if (algumIcone) tx += 30.0f;
    { TxtLinha t = txt_linha_corta(popL[i].marcado ? TXT_G20B : TXT_G20M, i18n(popL[i].rot), 0xF3, 0xF2, 0xEF, 255, r.x + r.w - 44.0f - tx);
      txt_desenhar_alpha(t, tx, ry + (POP_LINHA_H - (float)t.h) * 0.5f, popL[i].marcado ? e : e * 0.88f); }
    if (popL[i].marcado)
      gfx_icone((GfxRect){ r.x + r.w - 36.0f, ry + (POP_LINHA_H - 20.0f) * 0.5f, 20.0f, 20.0f }, "aj_check", 1, 1, 1, e);
  }
  gfx_sem_recorte();
}

// O ESTADO VAZIO DIZ POR QUE ESTA VAZIO, e nao so que esta.
//
// A versao anterior dizia "quando um amigo mandar um filme, ele aparece aqui",
// que e verdade e nao ajuda em nada: o dono tinha ZERO contatos e a tela nao
// dava nenhuma pista de que faltava um passo — o vinculo do Trakt so alcanca
// quem JA usa o servico, e em 15/09/2026 isso eram zero pessoas. Aqui a tela
// diz a razao, mostra o codigo que ele precisa ditar e oferece a porta.
// Devolve o y logo abaixo do texto, para a linha-botao nascer colada nele em
// vez de boiar no fim do painel.
// A PERGUNTA DO NIVEL (alcance), por extenso. Mesma forma da pergunta de
// aparecer: o que cada resposta faz, sem sermao, e onde mudar depois.
static void desenhaAlcancePergunta(float dx, float y0, float a) {
#ifdef NV_TOUCH_UI
  if (telefoneui_ativo()) { socialPerguntaTelefone(dx, y0, a, 1); return; }
#endif
  float x = SP_X + dx + SP_PAD, y = y0 + 8.0f;
  { TxtLinha t = txt_linha(TXT_ILHA_NOME, "Quem vê o que você assiste?", 243, 242, 239, 255);
    txt_desenhar_alpha(t, x, y, a); y += t.h + 18.0f; }
  y += txt_bloco(TXT_ILHA_SUB,
      "Seus amigos podem ver o que você está assistindo, o que terminou e do que gostou. Nada sai desta TV antes de você escolher.",
      243, 242, 239, x, y, SP_INTERNO, 27.0f, a * 0.62f, 4) + 14.0f;
  y += txt_bloco(TXT_ILHA_SUB,
      "Amigos dos seus amigos veem só o título e a ação, sem a sua foto.",
      243, 242, 239, x, y, SP_INTERNO, 27.0f, a * 0.5f, 2) + 14.0f;
  txt_bloco(TXT_ILHA_SUB, "Dá para mudar quando quiser, no fim desta aba.",
            243, 242, 239, x, y, SP_INTERNO, 27.0f, a * 0.42f, 2);
}

__attribute__((unused)) static void desenhaSocialVazio(float dx, float y0, float a) {
  float x = SP_X + dx + SP_PAD;
  float y = y0 + 8.0f;
  const char *cod = recomenda_meu_codigo();
  { TxtLinha t = txt_linha(TXT_ILHA_NOME, "Nenhuma recomendação ainda",
                           243, 242, 239, 255);
    txt_desenhar_alpha(t, x, y, a); y += t.h + 14.0f; }
  // EM BLOCO: a coluna do painel tem 688px e a frase tem duas oracoes; numa
  // linha so, a captura saiu cortada no meio.
  y += txt_bloco(TXT_ILHA_SUB,
      "Quando alguém da sua lista te recomendar um filme ou série, ele aparece aqui.",
      243, 242, 239, x, y, SP_INTERNO, 27.0f, a * 0.5f, 3) + 22.0f;
  if (cod[0]) {
    // O CODIGO TAMBEM AQUI, e nao so na tela de amigos: este e o painel que o
    // dono abre com uma tecla, e ditar seis caracteres ao telefone e a acao que
    // resolve uma lista vazia sem depender de ninguem ter aceitado aparecer.
    TxtLinha r = txt_linha(TXT_ILHA_SUB, "Seu código", 243, 242, 239, 255);
    TxtLinha c = txt_linha(TXT_TITULO2, cod, 243, 242, 239, 255);
    txt_desenhar_alpha(r, x, y, a * 0.45f);
    y += r.h + 6.0f;
    txt_desenhar_alpha(c, x, y, a);
    y += c.h + 20.0f;
  }
  { TxtLinha t = txt_linha_corta(TXT_ILHA_SUB,
        "Peça o código do seu amigo e adicione-o abaixo.",
        243, 242, 239, 255, SP_INTERNO);
    txt_desenhar_alpha(t, x, y, a * 0.42f); }
}

// A PERGUNTA DA PRIMEIRA ENTRADA, por extenso.
//
// AS QUATRO FRASES SAO A FUNCAO INTEIRA, e a ordem delas foi escolhida: o que
// os OUTROS passam a ver vem primeiro, o que eles NAO veem vem logo depois, o
// preco de recusar (nenhum) vem em terceiro e a reversibilidade fecha. Quem ler
// so a primeira ja sabe o essencial; quem ler ate o fim nao encontra nenhuma
// ressalva que contradiga o comeco. Nao ha frase aqui que o codigo nao cumpra:
// o servidor so guarda nome, foto e contatos, e a consulta de sugestao filtra
// por `descobrivel = 1` nos DOIS ramos justamente para esta lista ser verdade.
static void desenhaConsentimento(float dx, float y0, float a) {
#ifdef NV_TOUCH_UI
  if (telefoneui_ativo()) { socialPerguntaTelefone(dx, y0, a, 0); return; }
#endif
  float x = SP_X + dx + SP_PAD;
  float y = y0 + 8.0f;
  // TXT_ILHA_NOME E NAO TXT_TITULO2. Com o titulo grande a pergunta saiu da
  // captura como "Aparecer para outras pessoa" — 688px de coluna nao cabem uma
  // frase de 29 caracteres naquele corpo, e um enunciado cortado ao meio e
  // pior que um enunciado menor.
  { TxtLinha t = txt_linha(TXT_ILHA_NOME, "Aparecer para outras pessoas?",
                           243, 242, 239, 255);
    txt_desenhar_alpha(t, x, y, a); y += t.h + 18.0f; }
  y += txt_bloco(TXT_ILHA_SUB,
      "Se você aceitar, quem já te segue no Trakt e os amigos dos seus amigos passam a ver seu nome e sua foto numa lista de sugestões, e podem te adicionar como contato.",
      243, 242, 239, x, y, SP_INTERNO, 27.0f, a * 0.62f, 4) + 18.0f;
  y += txt_bloco(TXT_ILHA_SUB,
      "Eles não veem o que você assiste, o que você salvou nem o que você recomendou. Nada disso sai desta TV.",
      243, 242, 239, x, y, SP_INTERNO, 27.0f, a * 0.62f, 3) + 18.0f;
  y += txt_bloco(TXT_ILHA_SUB,
      "Se você recusar, continua recebendo e enviando recomendações do mesmo jeito. Você só não aparece na lista de ninguém.",
      243, 242, 239, x, y, SP_INTERNO, 27.0f, a * 0.5f, 3) + 18.0f;
  txt_bloco(TXT_ILHA_SUB,
      "Dá para mudar essa resposta quando quiser, no fim desta aba.",
      243, 242, 239, x, y, SP_INTERNO, 27.0f, a * 0.42f, 2);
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

// Uma linha-botao compacta: pilula que inverte no foco, com um subtitulo
// opcional. A altura e menor que a de um card porque isto e uma acao da lista,
// nao conteudo para consumir a tela.
// Acao compacta da lista. A caixa neutra permanece visivel em repouso e recebe
// o mesmo foco tonal dos cartoes: sem contorno fino e sem glow, que em 1080p
// viravam um aro luminoso ao redor de uma acao pequena. `sub` e mantido porque
// a assinatura atende os dois antigos chamadores.
static void desenhaBotaoLinha(int i, float dx, float y, float alt, float a,
                              const char *titulo, const char *sub,
                              const char *icone, int primario) {
  float f = (i >= 0 && i < SP_MAX && !maisAberto) ? animFoco[i] : 0.0f;
  float v = focoVisual(f), tinta = ajustes_acento_tinta(NULL, NULL, NULL);
  int tintaFoco = ajustes_tinta_foco();
  float h = NV_CTRL_H;
  TxtLinha repouso, foco;
  float grupo, x0, w;
  GfxRect r;
  (void)sub; (void)primario;
  // O CHIP DA ILHA (".chip": 56 de altura, 19 semibold a 85 %, 22 de recuo),
  // e nao mais a pilula de 25 px da tela de detalhe: as acoes da lista sao do
  // mesmo tamanho que os chips da folha de Fontes e da barra de Salvos. O
  // primario nao ganha corpo maior — e o foco que diz onde o OK cai.
  repouso = txt_linha(TXT_ILHA_SEG, titulo, SPI_FG_R, SPI_FG_G, SPI_FG_B, 255);
  foco = txt_linha(TXT_ILHA_SEG, titulo, tintaFoco, tintaFoco, tintaFoco, 255);
  grupo = (float)repouso.w + ((icone && icone[0]) ? 20.0f + 10.0f : 0.0f);
  w = grupo + 44.0f;
  if (w > SP_INTERNO) w = SP_INTERNO;
  r = (GfxRect){ SP_X + dx + SP_PAD, y + (alt - h) * 0.5f, w, h };
  botaoSup(r, 0.5f, f, a);
  x0 = r.x + 22.0f;
  if (icone && icone[0]) {
    float ic = anim_mistura(.85f * 243.0f / 255.0f, tinta, v);
    gfx_icone((GfxRect){ x0, r.y + (r.h - 20.0f) * 0.5f, 20.0f, 20.0f }, icone, ic, ic, ic, a);
    x0 += 30.0f;
  }
  txt_desenhar_alpha(repouso, x0, r.y + (r.h - (float)repouso.h) * 0.5f, a * 0.85f * (1.0f - v));
  txt_desenhar_alpha(foco, x0, r.y + (r.h - (float)foco.h) * 0.5f, a * v);
}

// O INTERRUPTOR DE "APARECER PARA OUTRAS PESSOAS", e por que ele deixou de ser
// mais uma desenhaBotaoLinha.
//
// O DEFEITO: ele era a MESMA pilula, do MESMO tamanho, com o MESMO foco
// invertido de "Adicionar um amigo" e das duas respostas do consentimento. Mas
// "Adicionar um amigo" e uma ACAO — o OK abre um teclado e alguma coisa
// acontece — e isto aqui e um ESTADO que fica, o interruptor de privacidade da
// aba inteira. Duas especies de coisa com a mesma silhueta significa que, do
// sofa, nao da para saber se o OK vai FAZER ou vai MUDAR. Num controle de
// privacidade esse e o pior lugar possivel para ficar ambiguo.
//
// O QUE FOI REJEITADO, e por que:
//
// 1. A CONVENCAO DE AJUSTES — rotulo a esquerda e o valor em texto a direita
//    ("Ligado"/"Desligado", V_LIGA em ajustes.c:135). Rejeitada por tres
//    razoes, e a primeira e a que decide: la o valor a direita e uma COLUNA —
//    TODA linha da tela tem uma, e e a coluna que faz uma palavra ser lida como
//    valor. Aqui seria uma palavra solta na margem direita de uma lista de
//    posteres e de rostos, sem nenhuma outra na mesma prumada; ela leria como
//    um pedaco do subtitulo. Segunda: em Ajustes o OK ENTRA EM EDICAO e sao
//    ESQUERDA/DIREITA que trocam o valor (o bloco `emEdicao` em ajustes.c:2051).
//    Aqui o OK inverte na hora. Vestir a roupa de Ajustes com outro gesto e
//    defeito pior que o que se esta corrigindo. Terceira: "Ligado" nao diz o
//    que esta ligado.
// 2. TRILHA SEMPRE EM COR DE ESTADO, como num telefone. A trilha desligada
//    fica cinza neutro e a ligada usa o accent; a bola branca e a posicao
//    mantem a leitura mesmo quando o foco altera a luminancia da linha.
// 3. ESQUERDA = desligar, DIREITA = ligar. Rejeitada: ESQUERDA ja significa
//    "sair do painel" nesta camada (ver spainel_evento), gesto herdado de
//    perfil.c. Um interruptor em que um lado inverte e o outro fecha a tela
//    inteira e pior que interruptor sem lados.
// 4. UMA PALAVRA AO LADO DA BOLA ("Sim"/"Nao"). Rejeitada: se o controle diz o
//    estado, a palavra e a segunda coisa dizendo a mesma coisa — e duas coisas
//    dizendo o mesmo e o que da cara de formulario a uma linha.
//
// COMO O ESTADO E LIDO: a POSICAO da bola (48 px de percurso, ~35' de arco a
// 3 m) e a diferenca entre a trilha neutra e a trilha accent. A bola permanece
// branca para que o foco nao troque o significado da cor.
//
// QUAL LADO E O SEGURO, sem sermao. O padrao — e a resposta que o produto
// defende — e NAO aparecer, e esse e o lado da trilha VAZIA. Ligar acende
// alguma coisa; desligado nao ha nada aceso. A assimetria esta na fisica do
// interruptor, e nao num aviso, num alerta ou numa cor de perigo: o dono ja
// recusou copy moralista neste app e um interruptor que repreende e a mesma
// coisa desenhada.
static void desenhaAparecer(int i, float dx, float y, float alt, float a) {
  GfxRect r = { SP_X + dx + SP_PAD, y, SP_INTERNO, alt };
  GfxRect trilho, bola;
  float f = (i >= 0 && i < SP_MAX && !maisAberto) ? animFoco[i] : 0.0f;
  float ar, ag, ab, ti = ajustes_acento_tinta(&ar, &ag, &ab);
  int esc = focoTexto(f) >= 0.5f;
  int c1 = esc ? ajustes_tinta_foco() : 240;
  int c2 = esc ? ajustes_tinta_foco2() : 168;
  // Clamp de seguranca: animSw nasce em -1 e so assenta na primeira
  // atualizacao. Um quadro desenhado antes dela (o painel abre e desenha no
  // mesmo quadro) deslocaria a bola para fora da capsula.
  float lig = animSw < 0.0f ? 0.0f : anim_clamp(animSw, 0.0f, 1.0f);
  float largTexto = SP_LINHA_W - 2.0f * SP_LINHA_PADX - SPS_SW_W - SPS_SW_GAP;
  const char *sub = recomenda_aparecer() == REC_APARECER_SIM
      // O SUBTITULO PAROU DE REPETIR O ESTADO. Ele dizia "Sim, voce aparece
      // nas sugestoes de quem te conhece" / "Nao, voce nao aparece na lista de
      // ninguem", que era a unica coisa na linha dizendo ligado ou desligado —
      // agora quem diz isso e o interruptor. Sobrou para o subtitulo o que o
      // interruptor NAO consegue dizer: ligado, QUEM passa a te achar; e
      // desligado, o que voce NAO perde por recusar (nada) — que e a mesma
      // promessa que a pergunta de primeira entrada ja faz, nas mesmas
      // palavras, e a duvida real de quem esta com o dedo em cima.
      //
      // AS DUAS TEM 36 CARACTERES, e isso foi medido e nao estimado: a coluna
      // de texto tem 520 px (688 - 32 - 32 - 80 de trilha - 24 de vao) e o
      // TXT_CAPTION de 22 px gasta ~10,8 px por caractere aqui. "Voce continua
      // recebendo e enviando recomendacoes" pedia ~511 px e saiu da PRIMEIRA
      // captura como "Voce continua recebendo e enviando…", com a palavra que
      // importa cortada fora. "Trocando" diz os dois sentidos numa palavra e
      // guarda o substantivo.
      ? "Quem te conhece te acha nas sugestões"
      : "Você continua trocando recomendações";

  // A CAIXA DA ILHA: a mesma borda e o mesmo raio das linhas (26/22), 6 px
  // de ar em cima e embaixo dentro da altura da linha, o titulo em 24
  // semibold e o subtitulo em 19 a 62 % — os dois andares de cima do mockup.
  r.x = SP_X + dx + SP_LINHA_X; r.w = SP_LINHA_W; r.y = y + 6.0f; r.h = alt - 12.0f;
  superficieCaixa(r, SP_LINHA_RAIO / r.h, f, a);
  (void)c1; (void)c2;
  { TxtLinha t = txtIlha(TXT_ILHA_NOME, "Aparecer para outras pessoas", largTexto);
    TxtLinha s = txtIlha(TXT_ILHA_SUB, sub, largTexto);
    float ty = r.y + (r.h - 56.0f) * 0.5f;
    txt_desenhar_alpha(t, r.x + SP_LINHA_PADX, ty, a * (0.88f + 0.12f * focoVisual(f)));
    txt_desenhar_alpha(s, r.x + SP_LINHA_PADX, ty + 33.0f, a * 0.62f); }

  // A TRILHA. Raio 0,5 numa caixa 80x40: o teto 0,5*w/h vale 1,0, entao os
  // 0,5 passam inteiros e as pontas saem em semicirculo de 20 px. Capsula de
  // verdade, e nao "quase".
  //
  // OS 32 px DE RECUO SAO OS MESMOS DO TEXTO. Sem eles a capsula encostava na
  // borda da pilula — apareceu na primeira captura e parecia a linha cortada.
  trilho.x = r.x + r.w - SP_LINHA_PADX - SPS_SW_W;
  trilho.y = r.y + (r.h - SPS_SW_H) * 0.5f;
  trilho.w = SPS_SW_W;
  trilho.h = SPS_SW_H;
  //
  // DESLIGADA A TRILHA E UM ANEL, e nao uma capsula chapada de alfa baixo. A
  // primeira versao pintava tinta a 16% e MEDI o resultado na captura: a
  // capsula saia em 76 sobre uma linha de 45, ou seja 1,56:1 — e em foco, 209
  // sobre 245, 1,41:1. Nos dois casos a capsula praticamente nao existia, e
  // sem ela a bola clara a esquerda flutua sem dizer que ha um percurso.
  //
  // O ANEL E EXATO, e nao GFX_ANEL: aquele modo sai losangudo (squircle) em
  // diametro pequeno. Duas formas CONCENTRICAS preenchidas dao um anel exato,
  // com 4 px de espessura e centro preservado mesmo depois da compactacao.
  // A regra assentada e simples: trilho cinza quando desligado, accent quando
  // ligado. Durante a animacao a mistura evita um salto de luminancia.
  // O INTERRUPTOR (dono, 21/09/2026): trilho na COR DE REALCE ligado, cinza
  // desligado, bola clara. A regra que faz isso valer em toda combinacao e
  // "a bola contrasta com o trilho e o trilho com a linha":
  //   linha em repouso  desligado: trilho branco a 30 %, bola branca
  //                     ligado:    trilho realce, bola na TINTA do realce
  //                                (branca sobre rosa, escura sobre branco)
  //   linha em foco     desligado: trilho tinta a 25 %, bola tinta
  //   (superficie=realce) ligado:  trilho tinta cheia, bola na cor de realce
  // Sem isso, realce sobre realce sumia na linha em foco e bola branca sumia
  // sobre trilho branco no tema padrao.
  { float tr, tg, tb, ta;
    if (esc) { tr = tg = tb = ti; ta = anim_mistura(0.25f, 1.0f, lig); }
    else { tr = anim_mistura(0.30f, ar, lig); tg = anim_mistura(0.30f, ag, lig);
           tb = anim_mistura(0.30f, ab, lig); ta = 1.0f; }
    gfx_cor(trilho, 0.5f, tr, tg, tb, ta * a); }

  // A BOLA. Quadrada com raio 0,5 = circulo EXATO pelo SDF (com asp = 1 a
  // funcao vira length(p) - 0,5). Nao e GFX_ANEL: aquele sai losangudo em
  // diametro pequeno, e aqui nem ha anel — sao dois discos preenchidos, que e
  // a saida que gfx.h ja recomenda.
  bola.w = SPS_SW_BOLA;
  bola.h = SPS_SW_BOLA;
  bola.x = trilho.x + SPS_SW_PAD +
           (SPS_SW_W - SPS_SW_PAD * 2.0f - SPS_SW_BOLA) * lig;
  bola.y = trilho.y + SPS_SW_PAD;
  // A bola e sempre branca; a sombra curta conserva a leitura sobre a linha
  // clara quando o foco esta ativo.
  { GfxRect sombra = { bola.x - 2.0f, bola.y - 2.0f,
                       bola.w + 4.0f, bola.h + 4.0f };
    float br, bg, bb;
    // Em DEGRAU no meio do percurso (um interruptor de verdade vira, nao
    // esmaece): interpolada, a bola passaria pela cor do trilho e sumiria.
    if (esc) { if (lig > 0.5f) { br = ar; bg = ag; bb = ab; } else br = bg = bb = ti; }
    else     { if (lig > 0.5f) br = bg = bb = ti; else br = bg = bb = 0.96f; }
    gfx_cor(sombra, 0.5f, 0.0f, 0.0f, 0.0f, 0.18f * a);
    gfx_cor(bola, 0.5f, br, bg, bb, a); }
}


// =============================================================================
// AMIGOS, 06/10 (dono): "vamos melhorar esses 2 botoes", "nao da pra ver
// direito quando alguem te adicionou", "o 'como voce aparece' precisa de
// destaque, e o 'quem ve o que voce assiste' tambem", e os botoes de unir
// Trakt/Simkl/Letterboxd "cada um fazendo quase a mesma coisa" — um cartao
// por servico, com a cor dele, e uma animacao de juntar a cor do Nuvio com a
// do servico quando liga.
// =============================================================================

// O rotulo de secao no ACENTO: so o dos pedidos de amizade, que esperam uma
// resposta de quem esta olhando.
// CABECALHO DE SECAO DE AMIGOS (OK9s4 nrAXf): 15/600 #AEB3C0 caixa alta.
static void socialSecao(float x, float y, const char *rotulo, float a, int primeira) {
  caixaAltaIlha(rotulo, 0xAE, 0xB3, 0xC0, x + 32.0f, y + (primeira ? 0.0f : 16.0f), a);
}
// Botao redondo de 48 (x, user-plus, play): branco 5,1 %; foco #2D3853 + aro.
static void circBotao(GfxRect r, const char *ic, float f, float a) {
  gfx_cor(r, 0.5f, 1, 1, 1, 0.051f * a * (1.0f - f));
  if (f > 0.01f) {
    gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_2D3853), f * a);
    spAroFoco(r, 0.5f, 2.0f, GFX_HEXBYTE_F(0xE5), GFX_HEXBYTE_F(0xED), 1.0f, f * a);
  }
  gfx_icone((GfxRect){ r.x + 14.0f, r.y + 14.0f, 20.0f, 20.0f }, ic, 1, 1, 1, a);
}
// Linha de pessoa do D6 (bFgq2/xlbGl): disco de 48 em x+14, nome 21/600 em
// x+78 e apoio 16/500 #C1CBD9 29 abaixo, bloco centrado na altura `h`.
static void pessoaTexto(float x0, float y, float h, float larg, const char *nome, const char *sub, float a) {
  TxtLinha t = txt_linha_corta(TXT_G21B, nome, 255, 255, 255, 255, larg);
  float ty = y + (h - (sub && sub[0] ? 48.0f : 25.0f)) * 0.5f;
  txt_desenhar_alpha(t, x0 + 78.0f, ty, a);
  if (sub && sub[0]) {
    TxtLinha s2 = txt_linha_corta(TXT_M6_CAP_FORTE, sub, 0xC1, 0xCB, 0xD9, 255, larg);
    txt_desenhar_alpha(s2, x0 + 78.0f, ty + 29.0f, a);
  }
}
static void desenhaSecaoAcento(float x, float y, const char *rotulo, float a, int primeira) {
  float ar, ag, ab;
  TxtLinha t;
  float ty = y + (primeira ? SP_SECAO_AR1 : SP_SECAO_AR);
  ajustes_acento(&ar, &ag, &ab);
  t = txt_linha_corta(TXT_ILHA_SECAO, rotulo, (int)(ar * 255), (int)(ag * 255), (int)(ab * 255), 255, SP_INTERNO);
  txt_desenhar_alpha(t, x + SP_PAD, ty, a);
  gfx_cor((GfxRect){ x + SP_LINHA_X, ty + SP_SECAO_TXT + 10.0f, SP_LINHA_W, 1.0f }, 0.0f, ar, ag, ab, 0.45f * a);
}

// AS DUAS PORTAS. Cartao inteiro (nao chip): o icone num disco no acento,
// o nome e uma linha do que a porta faz, e a seta de "abre outra tela". O
// numero de pedidos esperando vai na porta de Encontrar pessoas, que tambem
// os mostra no topo.
static void desenhaPorta(int i, float dx, float y, float alt, float a) {
  // "Adicionar pessoas" (OK9s4 QLbv2): cartao 696x75 raio 18, branco 3,1 % com
  // aro 7,8 %; disco de 46 #223545 com user-plus #A4BBFF; titulo 21/600, apoio
  // 17/400 #B9BBC5 e a seta a direita. Contagem de pedidos numa pilula.
  float f = (i >= 0 && i < SP_MAX && !maisAberto) ? animFoco[i] : 0.0f;
  int np = recomenda_n_pedidos();
  GfxRect r = { SP_X + dx + 32.0f, y, 696.0f, 75.0f };
  GfxRect d = { r.x + 16.0f, r.y + 14.5f, 46.0f, 46.0f };
  float fim = r.x + r.w - 37.0f;
  (void)alt;
  gfx_cor(r, 18.0f / r.h, 1, 1, 1, 0.031f * a);
  gfx_anel(r, 18.0f / r.h, 1.0f, 1, 1, 1, 0.078f * a);
  superficieItem(r, 18.0f / r.h, f, a);
  gfx_cor(d, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_223545), a);
  gfx_icone((GfxRect){ d.x + 11.5f, d.y + 11.5f, 23.0f, 23.0f }, "aj_user-plus", GFX_HEXBYTE_F(0xA4), GFX_HEXBYTE_F(0xBB), 1.0f, a);
  if (np > 0) {
    char b[16];
    TxtLinha n;
    GfxRect p;
    snprintf(b, sizeof b, "%d", np > 99 ? 99 : np);
    n = txt_linha(TXT_ILHA_NUM, b, 0x10, 0x19, 0x34, 255);
    p = (GfxRect){ fim - (float)n.w - 24.0f, r.y + (r.h - 32.0f) * 0.5f, (float)n.w + 24.0f, 32.0f };
    gfx_cor(p, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_A4BBFF), a);
    txt_desenhar_alpha(n, p.x + 12.0f, p.y + (p.h - n.h) * 0.5f, a);
    fim = p.x - 12.0f;
  }
  { float lw = fim - (r.x + 74.0f);
    TxtLinha t = txt_linha_corta(TXT_G21B, i18n("Adicionar pessoas"), 0xF6, 0xF6, 0xFA, 255, lw);
    TxtLinha sb = txt_linha_corta(TXT_G18R, i18n("Busque por nome ou @apelido, ou use um código."), 0xB9, 0xBB, 0xC5, 255, lw);
    txt_desenhar_alpha(t, r.x + 74.0f, r.y + 12.0f, a);
    txt_desenhar_alpha(sb, r.x + 74.0f, r.y + 42.0f, a); }
  gfx_icone((GfxRect){ r.x + 659.0f, r.y + 27.0f, 21.0f, 21.0f }, "aj_chevron-right", GFX_HEXBYTE_F(0xB9), GFX_HEXBYTE_F(0xBB), GFX_HEXBYTE_F(0xC5), a);
}

// O nome do nivel em tres segmentos, e a frase do que cada um faz.
static const char *ALC_SEG[3] = { "Ninguém", "Amigos", "Amigos de amigos" };
static const char *ALC_FRASE[3] = {
  "Nada do que você assiste sai desta TV.",
  "Seus amigos veem o que você assiste, termina e gosta.",
  "Amigos dos seus amigos veem só o título e a ação, sem a sua foto." };

// COMO VOCE APARECE: a PREVIA do cartao que os amigos veem (rosto, nome,
// @apelido) dentro de uma caixa propria, com o nivel de agora num selo. OK
// edita o nome, como antes.
static void desenhaPrevia(int i, float dx, float y, float alt, float a, Uint32 agora) {
  // "Perfil e privacidade" (OK9s4 GOem9): UM cartao 696x260 (raio 20, branco
  // 3,1 %, aro 7,8 %) com a previa e o controle de nivel (a linha seguinte).
  float f = (i >= 0 && i < SP_MAX && !maisAberto) ? animFoco[i] : 0.0f, v = focoVisual(f);
  GfxRect r = { SP_X + dx + 32.0f, y, 696.0f, 260.0f };
  const ContaPerfil *pf = perfis_item_ativo();
  RecPerfil eu;
  char nome[96], l2[160];
  (void)alt;
  gfx_cor(r, 20.0f / r.h, 1, 1, 1, 0.031f * a);
  gfx_anel(r, 20.0f / r.h, 1.0f, 1, 1, 1, 0.078f * a);
  caixaAltaIlha("Como você aparece", 0xAE, 0xB3, 0xC0, r.x + 16.0f, r.y + 16.5f, a);
  if (v > 0.5f) {
    TxtLinha h = txt_linha(TXT_M6_CAP_FORTE, i18n("OK para mudar o nome"), 0xB9, 0xBB, 0xC5, 255);
    txt_desenhar_alpha(h, r.x + r.w - 16.0f - (float)h.w, r.y + 16.0f, a);
  }
  snprintf(nome, sizeof nome, "%s", recomenda_meu_nome()[0] ? recomenda_meu_nome()
                                   : (pf && pf->nome[0] ? pf->nome : i18n("Nome do perfil")));
  memset(&eu, 0, sizeof eu);
  recomenda_perfil(&eu);
  if (eu.apelido[0]) snprintf(l2, sizeof l2, "@%s", eu.apelido);
  else snprintf(l2, sizeof l2, "%s", i18n("Ainda sem @apelido"));
  { GfxRect m = { r.x + 16.0f, r.y + 47.0f, 664.0f, 69.0f };
    GfxRect av = { m.x + 14.0f, m.y + 10.5f, 48.0f, 48.0f };
    superficieItem(m, 14.0f / m.h, f, a);
    rostoIlha(av, pf ? pf->avatarUrl : "", nome, "eu", 0, a, agora);
    txt_desenhar_alpha(txt_linha_corta(TXT_PAPEL_T22B, nome, 0xF6, 0xF6, 0xFA, 255, 520.0f), m.x + 74.0f, m.y + 10.0f, a);
    txt_desenhar_alpha(txt_linha_corta(TXT_G18R, l2, 0xB9, 0xBB, 0xC5, 255, 520.0f), m.x + 74.0f, m.y + 38.0f, a);
    gfx_icone((GfxRect){ m.x + 630.0f, m.y + 24.5f, 20.0f, 20.0f }, "aj_pencil", GFX_HEXBYTE_F(0xB9), GFX_HEXBYTE_F(0xBB), GFX_HEXBYTE_F(0xC5), a); }
}

// QUEM VE O QUE VOCE ASSISTE: tres segmentos. ← → andam, OK escolhe. O
// segmento de agora fica aceso; com o foco, o cursor vai no acento. Embaixo,
// a frase do segmento sob o cursor — a pessoa le o que vai mudar ANTES do OK.
static void desenhaAlcanceSeg(int i, float dx, float y, float alt, float a) {
  // OK9s4: pergunta 21/600 em +12; trilho 664x46 raio 24 #24252B em +49; tres
  // segmentos de 217 (raio 21); o escolhido #393D47 com check #A4BBFF e texto
  // #F6F6FA; os outros 17/600 #B9BBC5. Com o foco, o cursor e #2D3853 + aro.
  // Frase 17/400 #B9BBC5 em +107.
  float f = (i >= 0 && i < SP_MAX && !maisAberto) ? animFoco[i] : 0.0f, v = focoVisual(f);
  int cur = recomenda_alcance(), sel, k;
  float x0 = SP_X + dx + 32.0f;
  GfxRect t = { x0 + 16.0f, y + 49.0f, 664.0f, 46.0f };
  float sw = (t.w - 8.0f) / 3.0f;
  (void)alt;
  if (cur < 0 || cur > 2) cur = 0;
  sel = (v > 0.5f && alcCol >= 0 && alcCol <= 2) ? alcCol : cur;
  if (!painelAmigos() && y < listaTopo()) {
    GfxRect c = { x0, y - 116.0f, 696.0f, 260.0f };
    gfx_cor(c, 20.0f / c.h, 1, 1, 1, 0.031f * a);
  }
  txt_desenhar_alpha(txt_linha_corta(TXT_G21B, i18n("Quem vê o que você assiste?"), 0xF6, 0xF6, 0xFA, 255, 600.0f),
                     x0 + 16.0f, y + 12.0f, a);
  gfx_cor(t, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_24252B), a);
  for (k = 0; k < 3; k++) {
    GfxRect sg = { t.x + 4.0f + sw * (float)k, t.y + 4.0f, sw, 38.0f };
    int cursor = v > 0.5f && k == sel, aceso = k == cur;
    TxtLinha l = txt_linha_corta(TXT_LOG_18B, i18n(ALC_SEG[k]), aceso || cursor ? 0xF6 : 0xB9, aceso || cursor ? 0xF6 : 0xBB,
                                 aceso || cursor ? 0xFA : 0xC5, 255, sw - 40.0f);
    float lw = (float)l.w + (aceso ? 23.0f : 0.0f), lx = sg.x + (sg.w - lw) * 0.5f;
    if (cursor) { gfx_cor(sg, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_2D3853), a);
                  spAroFoco(sg, 0.5f, 2.0f, GFX_HEXBYTE_F(0xE5), GFX_HEXBYTE_F(0xED), 1.0f, a); }
    else if (aceso) gfx_cor(sg, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_393D47), a);
    if (aceso) { gfx_icone((GfxRect){ lx, sg.y + 10.5f, 17.0f, 17.0f }, "aj_check", GFX_HEXBYTE_F(0xA4), GFX_HEXBYTE_F(0xBB), 1.0f, a); lx += 23.0f; }
    txt_desenhar_alpha(l, lx, sg.y + (sg.h - (float)l.h) * 0.5f, a);
#ifdef NV_TOUCH_UI
    toqueSocialAlvo(i, k, sg);
#endif
  }
  txt_desenhar_alpha(txt_linha_corta(TXT_G18R, i18n(ALC_FRASE[sel]), 0xB9, 0xBB, 0xC5, 255, 664.0f),
                     x0 + 16.0f, y + 107.0f, a);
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

// O ladrilho da marca, 64x64.
static void contaMarca(int sv, GfxRect d, float a) {
  if (SERVICO[sv].marca) {
    const char *cam = extras_caminho_marca_nome(SERVICO[sv].marca);
    GLuint tex = cam ? tex_obter(cam) : 0;
    if (tex) gfx_rect(d, tex, GFX_TEXTO, 0, 0, 0, 0, 1, 1, 1, a);
    return;
  }
  // O letreiro do Simkl e branco sobre preto: o ladrilho escuro separa a
  // marca do cartao, que fica na cor do servico quando ligado.
  gfx_cor(d, 0.28f, GFX_TOK_RGB(NV_C_HOME21_C_0B0D10), a);
  { TxtLinha l = txt_linha(TXT_ILHA_HORA, "SIMKL", 255, 255, 255, 255);
    if ((float)l.w > d.w - 6.0f) l = txt_linha(TXT_ILHA_NOME, "S", 255, 255, 255, 255);   // ladrilho pequeno: so a inicial
    txt_desenhar_alpha(l, d.x + (d.w - (float)l.w) * 0.5f, d.y + (d.h - (float)l.h) * 0.5f, a); }
}

// Um cartao por servico. Estados: para ligar (superficie neutra, "Ligar"),
// ligando (dois pontos, o do Nuvio e o do servico, girando na pilula),
// ligado (o cartao inteiro na cor do servico, "Ligado" com o check), e os
// recados de erro/confirmacao de antes, na linha de baixo.
//
// A ANIMACAO DE LIGAR (<= 0,8 s, so retangulos arredondados): um disco no
// acento do Nuvio sai da marca, um na cor do servico sai da pilula; os dois
// se encontram no meio (0-45 %), viram um so que troca de cor e cresce
// (40-60 %), e dele o cartao se enche da cor do servico (50-100 %). Com
// animacoes reduzidas, so o preenchimento aparecendo.
static void desenhaConta(int i, float dx, float y, float alt, float a, Uint32 agora) {
  float f = (i >= 0 && i < SP_MAX && !maisAberto) ? animFoco[i] : 0.0f, v = focoVisual(f);
  int sv = contaServico(social[i].tipo), ligado = 0, indo = 0, tf = ajustes_tinta_foco();
  const char *sub = SERVICO_FRASE[sv], *pilula = "Ligar";
  char buf[160];
  float ar, ag, ab, cr = SERVICO[sv].r, cg = SERVICO[sv].g, cb = SERVICO[sv].b;
  float encher = 0.0f, t = 1.0f;
  // UM LADRILHO de uma fileira de ate tres (06/10): col/n dizem onde ele cai.
  int col = 0, n = 1, j;
  GfxRect fila, r, d;
  GfxRect p;
  TxtLinha pr, pf;
  (void)alt;
  for (j = i; j > 0 && spsConta(social[j - 1].tipo); j--) col++;
  for (j = i - col; j < nSocial && spsConta(social[j].tipo); j++) n = j - (i - col) + 1;
  // As linhas 2 e 3 do grupo chegam com o y da fileira JA somado a altura dela.
  if (col > 0) y -= SPS_H_CONTAS;
  fila = (GfxRect){ SP_X + dx + SP_LINHA_X, y + 6.0f, SP_LINHA_W, SPS_CONTA_H };
  { float gap = 12.0f, tw = (fila.w - gap * (float)(n - 1)) / (float)n;
    r = (GfxRect){ fila.x + (tw + gap) * (float)col, fila.y, tw, fila.h }; }
#ifdef NV_TOUCH_UI
  toqueSocialAlvo(i, 0, r);
#endif
  d = (GfxRect){ r.x + 16.0f, r.y + (r.h - 48.0f) * 0.5f, 48.0f, 48.0f };
  int reduz = ajustes_animacoes_reduzidas() || anim_politica_reduzida || gfx_efeitos_minimos();
#if SP_V2
  int op;
  if (sv == 0) {
    int sit = recomenda_identidade_situacao();
    op = recomenda_identidade_op();
    ligado = sit == REC_IDENT_UNIDA;
    if (ligado) { snprintf(buf, sizeof buf, i18n("Ligado como @%s"), recomenda_identidade_trakt()); sub = buf; }
    if (ligado && identConfirma == SPS_IDENT + 1) sub = i18n("OK de novo para separar. O que já foi unido continua aqui");
    if (op == REC_IDENT_OP_CONFLITO) sub = i18n("Essa conta Trakt já está em outro perfil");
    else if (op == REC_IDENT_OP_FALHA) sub = i18n("Não foi possível. OK para tentar de novo");
  } else {
    int prov = sv == 1 ? REC_IDENT_SIMKL : REC_IDENT_LETTERBOXD;
    int tipo = sv == 1 ? SPS_SIMKL : SPS_LETTERBOXD;
    op = recomenda_identidade_op_de(prov);
    ligado = recomenda_identidade_estado(prov) == REC_IDENT_E_LIGADO;
    if (ligado && sv == 1) sub = i18n("Ligado a este perfil");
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
  if (ligado) pilula = (identConfirma == social[i].tipo + 1) ? "Separar" : "Unida";
  if (op == REC_IDENT_OP_FALHA || op == REC_IDENT_OP_CONFLITO || op == REC_IDENT_OP_RECUSADO) pilula = "Tentar de novo";
#else
  (void)buf; (void)indo;
#endif
  // A virada para ligado comeca a animacao (vista pelo desenho: o painel so
  // anima o que esta na tela).
  if (contaAntes[sv] == 0 && ligado) contaLigouEm[sv] = agora ? agora : 1;
  contaAntes[sv] = ligado;
  if (ligado) {
    encher = 1.0f;
    if (contaLigouEm[sv]) {
      t = (float)(agora - contaLigouEm[sv]) / (float)CONTA_ANIM_MS;
      if (t >= 1.0f) { contaLigouEm[sv] = 0; t = 1.0f; }
      encher = reduz ? suave(t / 0.4f) : suave((t - 0.5f) / 0.5f);
    }
  }
  ajustes_acento(&ar, &ag, &ab);
  superficieCaixa(r, SP_LINHA_RAIO / r.h, f, a);
  // O CARTAO NA COR DO SERVICO, crescendo do meio enquanto anima.
  if (encher > 0.0f) {
    float cx = r.x + r.w * 0.5f, cy = r.y + r.h * 0.5f;
    float w = reduz ? r.w : 40.0f + (r.w - 40.0f) * encher, h = reduz ? r.h : 40.0f + (r.h - 40.0f) * encher;
    GfxRect c = { cx - w * 0.5f, cy - h * 0.5f, w, h };
    float raio = (SP_LINHA_RAIO + (28.0f - SP_LINHA_RAIO) * (1.0f - encher)) / h;
    gfx_cor(c, raio > 0.5f ? 0.5f : raio, cr, cg, cb, (reduz ? encher : 1.0f) * 0.62f * a);
    // O foco sobre a cor: um fio claro por dentro da borda.
    if (v > 0.01f && encher >= 1.0f && ajustes_vidro_contorno()) gfx_anel_fora(r, SP_LINHA_RAIO / r.h, 0.0f, 3.0f, 1, 1, 1, 0.9f * v * a);
  }
  contaMarca(sv, d, a);
  // O ESTADO NO LADRILHO: uma linha sob o nome ("Ligar", "Unida"...). A frase
  // longa (erro, "OK de novo para separar") vai na legenda sob a fileira,
  // para o ladrilho em foco.
  { char rotP[64];
    snprintf(rotP, sizeof rotP, "%s", i18n(pilula));
    pr = txt_linha(TXT_ILHA_SUB, rotP, SPI_FG_R, SPI_FG_G, SPI_FG_B, 255);
    pf = txt_linha(TXT_ILHA_SUB, rotP, 255, 255, 255, 255); }
  { float tx = d.x + d.w + 12.0f, lw = r.x + r.w - 12.0f - tx, ty = r.y + (r.h - 56.0f) * 0.5f, ix = tx;
    int unida = ligado && !indo && !strcmp(pilula, "Unida");
    txt_desenhar_alpha(txtIlha(TXT_ILHA_NOME, SERVICO[sv].nome, lw), tx, ty, a);
    if (unida) { gfx_icone((GfxRect){ tx, ty + 36.0f, 20.0f, 20.0f }, "aj_check", 1, 1, 1, a); ix = tx + 26.0f; }
    if (indo) {
      // LIGANDO: o ponto do Nuvio e o do servico girando um em volta do outro.
      float ang = (float)(agora % 900u) / 900.0f * 6.2832f, ox = tx + 10.0f, oy = ty + 46.0f;
      if (reduz) ang = 0.0f;
      gfx_cor((GfxRect){ ox + cosf(ang) * 6.0f - 4.0f, oy + sinf(ang) * 6.0f - 4.0f, 8, 8 }, 0.5f, ar, ag, ab, a);
      gfx_cor((GfxRect){ ox - cosf(ang) * 6.0f - 4.0f, oy - sinf(ang) * 6.0f - 4.0f, 8, 8 }, 0.5f, cr, cg, cb, a);
      ix = tx + 28.0f;
    }
    txt_desenhar_alpha(pr, ix, ty + 36.0f, a * (ligado ? 0.9f : 0.6f) * (1.0f - v));
    txt_desenhar_alpha(pf, ix, ty + 36.0f, a * v); }
  p = (GfxRect){ r.x + r.w * 0.5f - 20.0f, r.y + r.h * 0.5f - 20.0f, 40.0f, 40.0f };   // para a animacao
  // A LEGENDA da fileira: a frase do ladrilho em foco, uma vez por fileira.
  if (v > 0.5f) {
    TxtLinha lg = txtIlha(TXT_ILHA_SUB, sub, fila.w - 8.0f);
    txt_desenhar_alpha(lg, fila.x + 4.0f, fila.y + fila.h + 12.0f, a * 0.7f);
  }
  // OS DOIS DISCOS SE JUNTANDO, por cima de tudo (dura menos de meio segundo).
  if (ligado && !reduz && t < 0.62f) {
    float mx = r.x + r.w * 0.5f, my = r.y + r.h * 0.5f;
    float sa = d.x + d.w * 0.5f, sb = r.x + r.w - 26.0f;
    float e = 1.0f - powf(1.0f - (t / 0.45f > 1.0f ? 1.0f : t / 0.45f), 3.0f);
    float junta = suave((t - 0.40f) / 0.20f);
    float some = 1.0f - suave((t - 0.50f) / 0.12f);
    if (junta < 1.0f) {
      float rad = 10.0f + 4.0f * e, xa = sa + (mx - sa) * e, xb = sb + (mx - sb) * e;
      gfx_cor((GfxRect){ xa - rad * 2, my - rad * 2, rad * 4, rad * 4 }, 0.5f, ar, ag, ab, 0.22f * (1 - junta) * a);
      gfx_cor((GfxRect){ xb - rad * 2, my - rad * 2, rad * 4, rad * 4 }, 0.5f, cr, cg, cb, 0.22f * (1 - junta) * a);
      gfx_cor((GfxRect){ xa - rad, my - rad, rad * 2, rad * 2 }, 0.5f, ar, ag, ab, (1 - junta) * a);
      gfx_cor((GfxRect){ xb - rad, my - rad, rad * 2, rad * 2 }, 0.5f, cr, cg, cb, (1 - junta) * a);
    }
    if (junta > 0.0f) {
      float rad = 14.0f + 12.0f * junta;
      float mr = ar + (cr - ar) * junta, mg = ag + (cg - ag) * junta, mb = ab + (cb - ab) * junta;
      gfx_cor((GfxRect){ mx - rad * 1.8f, my - rad * 1.8f, rad * 3.6f, rad * 3.6f }, 0.5f, mr, mg, mb, 0.25f * some * a);
      gfx_cor((GfxRect){ mx - rad, my - rad, rad * 2, rad * 2 }, 0.5f, mr, mg, mb, some * a);
    }
  }
}

// Uma sugestao: a cara, o nome, POR ONDE ela chegou, e a pilula que diz o que
// o OK faz.
//
// A LINHA DA ORIGEM NAO E ENFEITE — e ela que separa "alguem que voce talvez
// conheca" de "um estranho que o app resolveu mostrar". Sem "Segue no Trakt" ou
// "Amigo de Gustavo", a resposta honesta a "quem e essa pessoa?" seria "nao
// sei", e a de quem esta olhando seria recusar.
static void desenhaSugLinha(int i, int idx, float dx, float y, float a, Uint32 agora) {
  // xlbGl: linha 68; em foco a acao vira a pilula "Adicionar" (foco nela), fora
  // do foco um disco de 48 com user-plus.
  const RecSugestao *sg = &sugs[idx];
  float f = (i >= 0 && i < SP_MAX && !maisAberto) ? animFoco[i] : 0.0f, v = focoVisual(f);
  float x0 = SP_X + dx + 32.0f;
  char origem[128];
  rec_sugestao_origem(origem, sizeof origem, sg);
  rostoIlha((GfxRect){ x0 + 14.0f, y + 10.0f, 48.0f, 48.0f }, sg->avatar, sg->nome, sg->id, 0, a, agora);
  if (v > 0.5f) {
    GfxRect p = { x0, y + 6.0f, 0, 56.0f };
    { TxtLinha tl = txt_linha(TXT_G21B, i18n("Adicionar"), 255, 255, 255, 255); p.w = 54.0f + (float)tl.w + 24.0f; }
    p.x = x0 + 682.0f - p.w;
    agBotao(&p, "aj_user-plus", i18n("Adicionar"), f, a);
    pessoaTexto(x0, y, 68.0f, p.x - 16.0f - (x0 + 78.0f), sg->nome, origem, a);
  } else {
    circBotao((GfxRect){ x0 + 634.0f, y + 10.0f, 48.0f, 48.0f }, "aj_user-plus", 0.0f, a);
    pessoaTexto(x0, y, 68.0f, 540.0f, sg->nome, origem, a);
  }
}

// Linha de um PEDIDO DE AMIZADE: o rosto, o apelido, a bio (ou o aviso de
// que recusar nao avisa) e as duas pilulas. A pilula em foco e a de `pedCol`;
// fora do foco as duas ficam em repouso.
static void desenhaPedidoLinha(int i, int idx, float dx, float y, float a, Uint32 agora) {
  // bFgq2: linha 76; pilula "Aceitar" (check) e o X redondo (Recusar). O foco
  // anda entre os dois por `pedCol`.
  const RecPessoa *pp = &peds[idx];
  float f = (i >= 0 && i < SP_MAX && !maisAberto) ? animFoco[i] : 0.0f;
  float x0 = SP_X + dx + 32.0f;
  const char *nome = pp->apelido[0] ? pp->apelido : (pp->nome[0] ? pp->nome : "?");
  GfxRect xb = { x0 + 634.0f, y + 14.0f, 48.0f, 48.0f };
  GfxRect p = { x0, y + 10.0f, 0, 56.0f };
  { TxtLinha tl = txt_linha(TXT_G21B, i18n("Aceitar"), 255, 255, 255, 255); p.w = 54.0f + (float)tl.w + 24.0f; }
  p.x = xb.x - 16.0f - p.w;
  rostoIlha((GfxRect){ x0 + 14.0f, y + 14.0f, 48.0f, 48.0f }, pp->avatar, nome, pp->pub, 0, a, agora);
  pessoaTexto(x0, y, 76.0f, p.x - 16.0f - (x0 + 78.0f), nome, pp->bio[0] ? pp->bio : i18n("Quer ser seu amigo"), a);
  agBotao(&p, "aj_check", i18n("Aceitar"), pedCol == 0 ? f : 0.0f, a);
  circBotao(xb, "aj_x", pedCol == 1 ? f : 0.0f, a);
#ifdef NV_TOUCH_UI
  toqueSocialAlvo(i, 0, p);
  toqueSocialAlvo(i, 1, xb);
#endif
}

// Linha de um AMIGO JA ADICIONADO, na gramatica do feed: o rosto (anel
// vermelho e ponto se esta vendo agora), o nome, o que ele esta fazendo e, a
// direita, a capa do titulo dele. Sem acao alem de abrir o perfil.
static void desenhaAmigoLinha(int i, int idx, float dx, float y, float a, Uint32 agora) {
  const RecContato *c = &ctts[idx];
  float f = (i >= 0 && i < SP_MAX && !maisAberto) ? animFoco[i] : 0.0f, v = focoVisual(f);
  // xlbGl: linha 68 (raio 16) com o disco de 48, nome 21/600 e o que ele faz
  // em 16/500; vendo agora, o play redondo a direita.
  float x0 = SP_X + dx + 32.0f, alt = 68.0f, larg = 604.0f;
  const SvAmigo *am = (cttSv[idx] >= 0) ? socialvis_amigo(cttSv[idx]) : NULL;
  int vivo = am && am->agora && am->nTit > 0;
  char linha2[260], linha3[300];
  { GfxRect r = { x0, y, 696.0f, alt };
    superficieItem(r, 16.0f / alt, f, a); }
  rostoIlha((GfxRect){ x0 + 14.0f, y + 10.0f, 48.0f, 48.0f },
            am ? am->avatar : c->avatar, c->nome, c->id, vivo, a, agora);
  if (vivo) { larg = 540.0f; circBotao((GfxRect){ x0 + 634.0f, y + 10.0f, 48.0f, 48.0f }, "aj_play", 0.0f, a); }
  // O QUE ELE ESTA FAZENDO (tela A, 02/10/2026), do modelo do social: "Agora ·
  // The Bear · T3E4 · faltam 12 min", ou "Project Hail Mary · Terminou e
  // gostou · ontem". Sem atividade, "Ainda sem atividade" — a FONTE (Trakt)
  // nao e escrita aqui, fica no perfil.
  if (am && am->nTit > 0) {
    char st[160];
    const SvEvento *e = &am->tit[0];
    socialvis_status(e, st, sizeof st);
    if (vivo) {
      const char *resto = strstr(st, " \xc2\xb7 ");
      snprintf(linha2, sizeof linha2, "%s \xc2\xb7 %s%s", i18n("Agora"), e->titulo,
               resto ? resto : "");
    } else snprintf(linha2, sizeof linha2, "%s \xc2\xb7 %s", e->titulo, st);
  } else snprintf(linha2, sizeof linha2, "%s", i18n("Ainda sem atividade"));
  // A CADEIA DO QUE EU MANDEI ("Voce mandou X › viu › gostou") e o andar de
  // baixo, em texto como o resto da ilha — eram pilulas coloridas que o
  // mockup nao tem.
  linha3[0] = 0;
  if (cttCadeia[idx]) {
    SvEnviada m;
    if (socialvis_ultima_enviada(c->id, &m)) {
      snprintf(linha3, sizeof linha3, i18n("Você mandou %s"), m.titulo);
      { size_t k = strlen(linha3);
        snprintf(linha3 + k, sizeof linha3 - k, " \xe2\x80\xba %s",
                 socialvis_enviada_rotulo(&m, NULL));
      }
    }
  }
  (void)v; (void)linha3;
  pessoaTexto(x0, y, alt, larg, c->nome, linha2, a);
  // O SELO DE CRIADOR logo depois do nome, quando cabe.
  if (rec_selo_pessoa_largura(c->selo) > 0.0f) {
    float nw = (float)txt_linha_corta(TXT_G21B, c->nome, 255, 255, 255, 255, larg).w;
    float ty = y + (alt - (linha2[0] ? 48.0f : 25.0f)) * 0.5f;
    if (nw + 12.0f + rec_selo_pessoa_largura(c->selo) <= larg)
      rec_selo_pessoa(x0 + 78.0f + nw + 12.0f, ty + (25.0f - BADGE_H) * 0.5f, c->selo, a);
  }
}

// A ATIVIDADE VAZIA: diz o que vai aparecer e de onde, sem prometer dado que
// ainda nao existe.
static void desenhaAtividadeVazia(float dx, float y0, float a) {
  float x = SP_X + dx + SP_PAD, y = y0 + 8.0f;
  TxtLinha t = txt_linha(TXT_ILHA_NOME, "Nada por aqui ainda", 243, 242, 239, 255);
  txt_desenhar_alpha(t, x, y, a);
  y += (float)t.h + 14.0f;
  txt_bloco(TXT_ILHA_SUB,
      "Quando seus amigos começarem, terminarem ou gostarem de um título, aparece aqui.",
      243, 242, 239, x, y, SP_INTERNO, 27.0f, a * 0.5f, 3);
}

// UMA LINHA DO FEED (tela B): o rosto, o cartaz e tres linhas — "Marina esta
// vendo", "The Bear · T3E4" e quando. O nome e o verbo sao DUAS linhas de
// texto lado a lado (o verbo e chave de i18n inteira; a frase com o nome
// dentro nunca seria). Mesma superficie e mesmo foco das outras linhas.
static void desenhaAtvLinha(int i, float dx, float y, float a, Uint32 agora) {
  const SvEvento *e = socialvis_evento(i);
  float f = (i >= 0 && i < SP_MAX && !maisAberto) ? animFoco[i] : 0.0f, v = focoVisual(f);
  float px = SP_X + dx + SP_LINHA_INT_X, tx = px + SPA_AV + SPI_AV_GAP;
  float larg = SP_X + dx + SP_LINHA_X + SP_LINHA_W - SP_LINHA_PADX - SPA_CAP_W - 18.0f - tx;
  char linha[220], ep[24], q[48], tit[220];
  if (!e) return;
  { GfxRect r = linhaIlhaRet(dx, y, SPA_H);
    superficieItem(r, SP_LINHA_RAIO / r.h, f, a); }
  rostoIlha((GfxRect){ px, y + (SPA_H - SPA_AV) * 0.5f, SPA_AV, SPA_AV },
            e->pessoaAvatar, e->pessoaNome, e->pessoaId, e->acao == SV_AGORA, a, agora);
  { GfxRect c = { SP_X + dx + SP_LINHA_X + SP_LINHA_W - SP_LINHA_PADX - SPA_CAP_W,
                  y + (SPA_H - SPA_CAP_H) * 0.5f, SPA_CAP_W, SPA_CAP_H };
    capaArte(c, e->poster[0] ? e->poster : e->arte, SPA_CAP_RAIO, a); }
  socialvis_ep(e, ep, sizeof ep);
  if (ep[0]) snprintf(tit, sizeof tit, "%s \xc2\xb7 %s", e->titulo, ep);
  else snprintf(tit, sizeof tit, "%s", e->titulo);
  // QUANDO, e o que o cartao da home tambem diria: "faltam 12 min", "aos 18 %".
  socialvis_quando(e->quando, q, sizeof q);
  linha[0] = 0;
  if (e->acao == SV_AGORA && e->restanteMin > 0)
    snprintf(linha, sizeof linha, i18n("faltam %d min"), e->restanteMin);
  // A NOTA DO TRACKER, quando houve: a linha diz o que a pessoa achou, nao so
  // que viu. (A saida do player, "parou aos 18%", nao chega mais ao feed.)
  else if (e->nota > 0)
    snprintf(linha, sizeof linha, i18n("Nota %d/10"), (e->nota + 5) / 10);
  juntar(linha, sizeof linha, q);
  // OS TRES ANDARES NA ESCALA _L (28 / 22 / 17), centrados na linha de 142.
  { float ty = y + (SPA_H - (34.0f + 5.0f + 27.0f + 5.0f + 21.0f)) * 0.5f;
    nomeVerboEst(TXT_ILHA_NOME_L, e->pessoaNome, socialvis_verbo(e), tx, ty, larg, v, a);
    ty += 34.0f + 5.0f;
    txt_desenhar_alpha(txtIlha(TXT_ILHA_SUB_L, tit, larg), tx, ty, a * 0.62f);
    ty += 27.0f + 5.0f;
    if (linha[0]) txt_desenhar_alpha(txtIlha(TXT_ILHA_HORA_L, linha, larg), tx, ty, a * 0.38f); }
}

// Pilula de acao da Agenda (BVFzv/WTHCY): 56 de altura, icone de 20 em +24,
// texto 21/500 em +54, 24 de folga; repouso branco 5,1 %, foco #2D3853 com aro.
// Se r->w == 0 a largura sai do texto; r->x < 0 centraliza em -r->x.
static void agBotao(GfxRect *r, const char *ic, const char *rot, float f, float a) {
  TxtLinha t = txt_linha(TXT_G21B, rot, 255, 255, 255, 255);
  if (r->w <= 0.0f) r->w = 54.0f + (float)t.w + 24.0f;
  if (r->x < 0.0f) r->x = -r->x - r->w * 0.5f;
  gfx_cor(*r, 0.5f, 1, 1, 1, 0.051f * a * (1.0f - f));
  if (f > 0.01f) {
    gfx_cor(*r, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_2D3853), f * a);
    spAroFoco(*r, 0.5f, 2.0f, GFX_HEXBYTE_F(0xE5), GFX_HEXBYTE_F(0xED), 1.0f, f * a);
  }
  gfx_icone((GfxRect){ r->x + 24.0f, r->y + 18.0f, 20.0f, 20.0f }, ic, 1, 1, 1, a);
  txt_desenhar_alpha(t, r->x + 54.0f, r->y + (r->h - (float)t.h) * 0.5f, a);
}
static void agGrupo(float dx, float y, int g, int primeiro, float a) {
  float x0 = SP_X + dx + 32.0f, w;
  const char *nome = g == 0 ? "Hoje" : g == 1 ? "Esta semana" : g == 2 ? "Mais tarde" : "Sem data prevista";
  gfx_cor((GfxRect){ x0 + 15.0f, y, 2.0f, SPAG_GRUPO }, 0.0f,
          primeiro ? GFX_HEXBYTE_F(0x13) : GFX_HEXBYTE_F(0x41), primeiro ? GFX_HEXBYTE_F(0x14) : GFX_HEXBYTE_F(0x43),
          primeiro ? GFX_HEXBYTE_F(0x17) : GFX_HEXBYTE_F(0x4D), a);
  w = caixaAltaIlha(nome, 0xAE, 0xB3, 0xC0, x0 + 42.0f, y + 15.0f, a);
  gfx_cor((GfxRect){ x0 + 42.0f + w + 10.0f, y + 23.5f, 696.0f - 52.0f - w, 1.0f }, 0.0f,
          GFX_TOK_RGB(NV_C_HOME21_C_30323A), a);
}
static void agLinha(float dx, float y, const AgItem *it, int i, float f, float a) {
  float x0 = SP_X + dx + 32.0f;
  int prox = i == 0, ultimo = i == nAg - 1;
  char data[200], ep[32];
  float tr = prox ? GFX_HEXBYTE_F(0x53) : GFX_HEXBYTE_F(0x41), tg = prox ? GFX_HEXBYTE_F(0x9A) : GFX_HEXBYTE_F(0x43),
        tb = prox ? GFX_HEXBYTE_F(0xC1) : GFX_HEXBYTE_F(0x4D);
  gfx_cor((GfxRect){ x0 + 15.0f, y, 2.0f, 41.0f }, 0.0f, tr, tg, tb, a);
  if (!ultimo) gfx_cor((GfxRect){ x0 + 15.0f, y + 55.0f, 2.0f, 41.0f }, 0.0f, GFX_TOK_RGB(NV_C_HOME21_C_41434D), a);
  { GfxRect d = { x0 + 9.0f, y + 41.0f, 14.0f, 14.0f };
    if (prox) { gfx_cor(d, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_F6F6FA), a);
                gfx_anel(d, 0.5f, 3.0f, GFX_TOK_RGB(NV_C_HOME21_C_539AC1), a); }
    else { gfx_cor(d, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_181A20), a);
           gfx_anel(d, 0.5f, 3.0f, GFX_TOK_RGB(NV_C_HOME21_C_62656D), a); } }
  { GfxRect c = { x0 + 42.0f, y + 3.5f, 654.0f, 89.0f };
    superficieItem(c, 16.0f / c.h, f, a); }
  { GfxRect ar = { x0 + 52.0f, y + 12.5f, 126.0f, 71.0f };
    agendaui_dock_arte(ar, it, 10.0f, a);
    gfx_anel(ar, 10.0f / ar.h, 1.0f, 1, 1, 1, 0.11f * a); }
  agendaui_dock_textos(it, data, sizeof data, ep, sizeof ep);
  { float tx = x0 + 194.0f, tw = 448.0f;
    TxtLinha te = txt_linha(TXT_G18M, ep, 0xB9, 0xBB, 0xC5, 255);
    TxtLinha tt = txt_linha_corta(TXT_PAPEL_T22B, it && it->titulo[0] ? it->titulo : i18n("Série"),
                                  0xF6, 0xF6, 0xFA, 255, ep[0] ? tw - (float)te.w - 10.0f : tw);
    TxtLinha tm = txt_linha_corta(TXT_G18R, data, 0xB9, 0xBB, 0xC5, 255, tw);
    txt_desenhar_alpha(tt, tx, y + 21.0f, a);
    if (ep[0]) txt_desenhar_alpha(te, tx + (float)tt.w + 10.0f, y + 21.0f + ((float)tt.h - (float)te.h) * 0.5f + 1.0f, a);
    txt_desenhar_alpha(tm, tx, y + 53.0f, a); }
  { int sino = agendaui_dock_sino(it);
    if (sino == 2) gfx_icone((GfxRect){ x0 + 658.0f, y + 37.0f, 22.0f, 22.0f }, "aj_bell-ring", GFX_HEXBYTE_F(0xA4), GFX_HEXBYTE_F(0xBB), 1.0f, a);
    else if (sino == 1) gfx_icone((GfxRect){ x0 + 658.0f, y + 37.0f, 22.0f, 22.0f }, "aj_bell",
                                  GFX_HEXBYTE_F(0xB9), GFX_HEXBYTE_F(0xBB), GFX_HEXBYTE_F(0xC5), a); }
}
// AGENDA VAZIA (D7-03 WTHCY): cartao 696x383 (raio 32, branco 5,1 %) com o
// calendario de 40, "Nada previsto" 21/500, a frase 19/400 #C1CBD9 e duas
// pilulas centradas: Ir para Salvos (foco inicial) e Abrir agenda completa.
static void desenhaAgendaVazia(float dx, float y, float a) {
  float x0 = SP_X + dx + 32.0f, cx = x0 + 348.0f;
  GfxRect c = { x0, y, 696.0f, 383.0f };
  gfx_cor(c, 32.0f / c.h, 1, 1, 1, 0.051f * a);
  gfx_icone((GfxRect){ cx - 20.0f, y + 48.0f, 40.0f, 40.0f }, "aj_calendar-days", GFX_HEXBYTE_F(0xF3), GFX_HEXBYTE_F(0xF2), GFX_HEXBYTE_F(0xEF), 0.878f * a);
  { TxtLinha t1 = txt_linha(TXT_G21B, i18n("Nada previsto"), 255, 255, 255, 255);
    TxtLinha t2 = txt_linha_corta(TXT_ILHA_SUB, i18n("Siga uma série ou salve um filme que ainda não estreou. Os próximos episódios aparecem aqui."),
                                  0xC1, 0xCB, 0xD9, 255, 600.0f);
    txt_desenhar_alpha(t1, cx - t1.w * 0.5f, y + 104.0f, a);
    txt_desenhar_alpha(t2, cx - t2.w * 0.5f, y + 140.0f, a); }
  { GfxRect b1 = { -cx, y + 207.0f, 0, 56.0f }, b2 = { -cx, y + 279.0f, 0, 56.0f };
    agBotao(&b1, "aj_bookmark", i18n("Ir para Salvos"), foco == 0 ? focoVisual(animFoco[0]) : 0.0f, a);
    agBotao(&b2, "aj_calendar-days", i18n("Abrir agenda completa"), foco == 1 ? focoVisual(animFoco[1]) : 0.0f, a);
    if (spPont) { ponteiro_alvo(b1.x, b1.y, b1.w, b1.h, ponteiroLinhaAba, NULL, 0, 0);
                  ponteiro_alvo(b2.x, b2.y, b2.w, b2.h, ponteiroLinhaAba, NULL, 1, 0); } }
}

// A FOLHA DE EDITAR ABAS (D1-03..06, x8Mpg/G6BKUj/p3qUQ5): subtitulo 18/400
// #B9BBC5 em y+112, linhas de 696x68 (raio 16, passo 76) a partir de y+142,
// icone de 22 em x+20, nome 21/600 em x+62 e tres botoes redondos de 46 (olho,
// Subir, Descer) em x+522/580/638. Botao: branco 4,7 % com aro branco 5,9 %;
// indisponivel (ponta da ordem) 1,6 % com icone #62636A; foco #425586 com aro
// branco de 2 e icone #F6F6FA. Linha com o foco: branco 4,7 % e aro 7,8 %.
// Aba desligada: olho cortado #999EAC e icone da aba a 55 %. A ultima ligada
// mostra o cadeado no lugar do olho. No fim, "Voltar salva" (corner-down-left
// 18 + 17/500 #B9BBC5) 8 px abaixo da ultima linha. Sem botao Concluir: o
// Voltar salva (hTwh0).
#define SPE_LIN_H   68.0f
#define SPE_PASSO   76.0f
#define SPE_BTN     46.0f
#define SPE_TOPO   (SP_Y + 156.0f)   /* topo unico: titulo em y+61 */
#ifdef NV_TOUCH_UI
static void toqueEditarFocar(int i, int b) { editLin = i; editCol = b; }
static void toqueEditarOk(int i, int b) { toqueEditarFocar(i, b); editarAtivar(); }
#endif
static void editBotao(GfxRect r, const char *ic, int foc, int sem, float icr, float icg, float icb, float a) {
  if (foc) {
    gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_425586), a);
    spAroFoco(r, 0.5f, 2.0f, 1, 1, 1, a);
    icr = icg = GFX_HEXBYTE_F(0xF6); icb = GFX_HEXBYTE_F(0xFA);
  } else {
    gfx_cor(r, 0.5f, 1, 1, 1, (sem ? 0.016f : 0.047f) * a);
    gfx_anel(r, 0.5f, 1.0f, 1, 1, 1, 0.059f * a);
    if (sem) { icr = icg = GFX_HEXBYTE_F(0x62); icb = GFX_HEXBYTE_F(0x6A); }
  }
  gfx_icone((GfxRect){ r.x + 12.0f, r.y + 12.0f, 22.0f, 22.0f }, ic, icr, icg, icb, a);
}
static void desenhaEditar(float dx, float a) {
  int ids[SP_ABA_N], n = editIds(ids), i, c;
  float x0 = SP_X + dx + 32.0f, y = SPE_TOPO;
#ifdef NV_TOUCH_UI
  (void)toqueEditarRolar;   /* a folha cabe inteira: nao rola */
#endif
  { TxtLinha st = txt_linha(TXT_G18R, i18n("Mostre, oculte ou reordene as abas."), 0xB9, 0xBB, 0xC5, 255);
    txt_desenhar_alpha(st, x0, SP_Y + 120.0f, a); }
  for (i = 0; i < n; i++) {
    int id = ids[i], lig = abaLiga[id], trava = lig && nLigadas() <= 1;
    GfxRect lr = { x0, y, 696.0f, SPE_LIN_H };
    if (i == editLin) {
      gfx_cor(lr, 16.0f / SPE_LIN_H, 1, 1, 1, 0.047f * a);
      gfx_anel(lr, 16.0f / SPE_LIN_H, 1.0f, 1, 1, 1, 0.078f * a);
    }
    if (id == SP_ABA_SENSE) senseMarca((GfxRect){ x0 + 20.0f, y + 23.0f, 22.0f, 22.0f }, a * (lig ? 1.0f : 0.55f));
    else gfx_icone((GfxRect){ x0 + 20.0f, y + 23.0f, 22.0f, 22.0f }, iconeAba(id), 1, 1, 1, a * (lig ? 1.0f : 0.55f));
    { TxtLinha t = txt_linha_corta(TXT_G21B, i18n(rotuloAba(id)), 255, 255, 255, 255, 440.0f);
      txt_desenhar_alpha(t, x0 + 62.0f, y + (SPE_LIN_H - (float)t.h) * 0.5f, a); }
    for (c = 0; c < 3; c++) {
      GfxRect r = { x0 + 522.0f + (float)c * 58.0f, y + 11.0f, SPE_BTN, SPE_BTN };
      int foc = (i == editLin && c == editCol);
      int sem = (c == 1 && i == 0) || (c == 2 && i == n - 1);
#ifdef NV_TOUCH_UI
      if (aberto && entrada > .999f && trocaT > .999f) ponteiro_alvo(r.x, r.y, r.w, r.h, toqueEditarFocar, toqueEditarOk, i, c);
#endif
      if (c == 0) {
        if (trava) editBotao(r, "aj_lock-keyhole", foc, 0, GFX_HEXBYTE_F(0xF6), GFX_HEXBYTE_F(0xF6), GFX_HEXBYTE_F(0xFA), a);
        else if (lig) editBotao(r, "aj_eye", foc, 0, GFX_HEXBYTE_F(0xE0), GFX_HEXBYTE_F(0xE2), GFX_HEXBYTE_F(0xEA), a);
        else editBotao(r, "aj_eye-off", foc, 0, GFX_HEXBYTE_F(0x99), GFX_HEXBYTE_F(0x9E), GFX_HEXBYTE_F(0xAC), a);
      } else {
        editBotao(r, c == 1 ? "aj_arrow-up" : "aj_arrow-down", foc, sem,
                  GFX_HEXBYTE_F(0xE0), GFX_HEXBYTE_F(0xE2), GFX_HEXBYTE_F(0xEA), a);
      }
    }
    y += SPE_PASSO;
  }
  // "Voltar salva": 8 px abaixo da ultima linha (o passo ja traz os 8).
  { TxtLinha t = txt_linha(TXT_G18M, i18n("Voltar salva"), 0xB9, 0xBB, 0xC5, 255);
    gfx_icone((GfxRect){ x0 + 12.0f, y + 9.0f, 18.0f, 18.0f }, "aj_corner-down-left",
              GFX_HEXBYTE_F(0xB9), GFX_HEXBYTE_F(0xBB), GFX_HEXBYTE_F(0xC5), a);
    txt_desenhar_alpha(t, x0 + 38.0f, y + (36.0f - (float)t.h) * 0.5f, a);
    spPisoLista = 0;
    spFim = y + 36.0f; }
}

// GERENCIAR CATEGORIAS (D4-01 v5bTVz): "Categorias" 28/600 em y+112, apoio
// 19/400 #C1CBD9 em +154, linhas de 696x76 (passo 84) a partir de +185: disco
// de 48 #2F3C61 com a pasta, nome 21/600 e contagem 16/500; "Renomear" em
// pilula (lapis) e a lixeira num disco de 48. No fim, "Nova categoria".
static void desenhaGerCats(float dx, float a) {
  int n = sorg_n_categorias(), i;
  // Guarde a seleção para a volta sem acender a lixeira atrás da pergunta.
  int linhaAtiva = pop == POP_NADA ? gerLin : -1;
  float x0 = SP_X + dx + 32.0f, y = SP_Y + 185.0f;
  txt_desenhar_alpha(txt_linha(TXT_PAPEL_T22B, i18n("Categorias"), 255, 255, 255, 255), x0, SP_Y + 114.0f, a);
  txt_desenhar_alpha(txt_linha(TXT_ILHA_SUB, i18n("Categorias na ordem em que foram criadas."), 0xC1, 0xCB, 0xD9, 255), x0, SP_Y + 154.0f, a);
  for (i = 0; i < n; i++) {
    int id = sorg_categoria_id(i), c = contaNaCategoria(id);
    const char *nome = sorg_categoria_nome_id(id);
    char sub[48];
    GfxRect d = { x0 + 14.0f, y + 14.0f, 48.0f, 48.0f };
    GfxRect p = { x0 + 459.0f, y + 10.0f, 159.0f, 56.0f };
    if (c > 0) snprintf(sub, sizeof sub, i18n(c == 1 ? "%d título" : "%d títulos"), c);
    else snprintf(sub, sizeof sub, "%s", i18n("vazia"));
    gfx_cor(d, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_2F3C61), a);
    gfx_anel(d, 0.5f, 1.0f, GFX_TOK_RGB(NV_C_HOME21_C_A4BBFF), 0.208f * a);
    gfx_icone((GfxRect){ d.x + 13.0f, d.y + 13.0f, 22.0f, 22.0f }, "aj_folder", 1, 1, 1, a);
    pessoaTexto(x0, y, 76.0f, 365.0f, nome ? nome : "", sub, a);
    agBotao(&p, "aj_pencil", i18n("Renomear"), (i == linhaAtiva && gerCol == 0) ? 1.0f : 0.0f, a);
    circBotao((GfxRect){ x0 + 634.0f, y + 14.0f, 48.0f, 48.0f }, "aj_trash-2", (i == linhaAtiva && gerCol == 1) ? 1.0f : 0.0f, a);
    y += 84.0f;
  }
  { GfxRect b = { x0, y + 8.0f, 0, 56.0f };
    agBotao(&b, "aj_plus", i18n("Nova categoria"), linhaAtiva >= n ? 1.0f : 0.0f, a);
    spPisoLista = 0; spFim = b.y + 56.0f; }
}

static void desenhaSimklCartao(float x0, float y, float a) {
  GfxRect c = { x0, y, SP_W - 64.0f, SP_SIMKL_H };
  int fo = foco == simklIdx();
  gfx_cor(c, 20.0f / c.h, 1, 1, 1, 0.06f * a);
  gfx_icone((GfxRect){ c.x + 24.0f, c.y + 24.0f, 20.0f, 20.0f }, "aj_link", GFX_HEXBYTE_F(0xF3), GFX_HEXBYTE_F(0xF2), GFX_HEXBYTE_F(0xEF), a);
  txt_desenhar_alpha(txt_linha(TXT_G21B, i18n("Sua lista do Simkl mora aqui"), 255, 255, 255, 255), c.x + 56.0f, c.y + 20.0f, a);
  txt_desenhar_alpha(txt_linha_corta(TXT_G18R, i18n("Conecte o Simkl para trazer o que você salvou em outros aparelhos."),
                                     0xC1, 0xCB, 0xD9, 255, c.w - 48.0f), c.x + 24.0f, c.y + 58.0f, a);
  { GfxRect b = { c.x + 24.0f, c.y + 98.0f, 0, 52.0f };
    agBotao(&b, "aj_qr-code", i18n("Conectar Simkl"), fo ? focoVisual(animFoco[simklIdx() < SP_MAX ? simklIdx() : 0]) : 0.0f, a);
    if (spPont) ponteiro_alvo(b.x, b.y, b.w, b.h, ponteiroLinhaAba, NULL, simklIdx(), 0); }
}
static void desenhaVazio(float dx, float a) {
  // D4-05 (gSbcZ): marcador de 56 em y+208, "Nada salvo por enquanto." 46/600,
  // apoio 19/400 #C1CBD9 e a pilula "Abrir o Explorar" (bussola) com o foco.
  if (!simkl_aviso_sem_vinculo(ajustes_salvos_no_simkl())) {
    float x0 = SP_X + dx + 32.0f;
    gfx_icone((GfxRect){ x0, SP_Y + 208.0f, 56.0f, 56.0f }, "aj_bookmark", GFX_HEXBYTE_F(0xF3), GFX_HEXBYTE_F(0xF2), GFX_HEXBYTE_F(0xEF), 0.878f * a);
    txt_desenhar_alpha(txt_linha(TXT_LOG_T34, i18n("Nada salvo por enquanto."), 255, 255, 255, 255), x0, SP_Y + 280.0f, a);
    txt_desenhar_alpha(txt_linha(TXT_ILHA_SUB, i18n("Os títulos que você salvar aparecem aqui."), 0xC1, 0xCB, 0xD9, 255), x0, SP_Y + 346.0f, a);
    { GfxRect b = { x0, SP_Y + 385.0f, 0, 56.0f };
      agBotao(&b, "aj_compass", i18n("Abrir o Explorar"), foco == 0 ? focoVisual(animFoco[0]) : 0.0f, a);
      if (spPont) ponteiro_alvo(b.x, b.y, b.w, b.h, ponteiroLinhaAba, NULL, 0, 0); }
    return;
  }
  float cx = SP_X + dx + SP_W * 0.5f;
  // DESTINO SIMKL SEM VINCULO (issue #110): a lista vazia muda seria lida como
  // "o Plan to Watch esta vazio". O que falta e o vinculo, e e isso que sai.
  const char *semSimkl = simkl_aviso_sem_vinculo(ajustes_salvos_no_simkl());
  TxtLinha t1 = txt_linha(TXT_ILHA_NOME, semSimkl ? semSimkl : "Nada salvo por enquanto",
                          243, 242, 239, 255);
  TxtLinha t2 = txt_linha_corta(TXT_ILHA_SUB,
      semSimkl ? "O + salva no Plan to Watch do Simkl, e ele ainda não está vinculado nesta TV."
               : "Aperte + em um filme ou série e ele aparece aqui.",
      243, 242, 239, 255, SP_INTERNO);
  gfx_icone((GfxRect){ cx - 30.0f, listaTopo() + 140.0f, 60.0f, 60.0f },
            "mais", 0.55f, 0.57f, 0.62f, a);
  txt_desenhar_alpha(t1, cx - t1.w * 0.5f, listaTopo() + 232.0f, a);
  txt_desenhar_alpha(t2, cx - t2.w * 0.5f, listaTopo() + 278.0f, a * 0.42f);
}

// 1 = o veu ja esta no fundo (a copia parada foi pintada com ele).
static int veuNoFundo;

// Veu em tela real inteira: usado para o modo Solido (85%, 0 blur), inclusive
// dentro do snapshot de spainel_fundo.
static void veuInteiro(void) {
  float vf = spVeuFator();
  ESCALA_REAL_INI();
  gfx_cor((GfxRect){ 0, 0, NV_LAYOUT_REAL_W, 1080.0f }, 0.0f, 0.0f, 0.0f, 0.0f, SP_VEU_SOLIDO * vf);
  ESCALA_REAL_FIM();
}

// O FUNDO PARADO. Com o painel inteiro na tela (a entrada terminou), o que
// esta atras dele — a home escurecida pelo veu — nao muda de um quadro para o
// outro: nao ha foco la, o trailer do destaque fecha com o painel aberto e a
// troca de arte do destaque so acontece no desenho da home. Entao ele e pintado
// UMA vez no FBO do snapshot (gfx_snap), com o veu por cima, e dali em diante o
// quadro e a copia (uma textura de tela cheia, sem SDF) e o painel.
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
static const Uint32 SP_FUNDO_REFAZ_MS[] = { 400, 1500, 4000 };
#define SP_FUNDO_FALTA_MS   150
#define SP_FUNDO_FALTA_MAX  80     /* ~12 s de tentativas por invalidacao */
void spainel_fundo(int podeParar, unsigned rev, void (*fundo)(void *), void *ctx) {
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
  // S-30/31 compõem o véu em degradê sobre o fundo limpo nos dois materiais.
  int vid = ajustes_vidro() != 0 || painelAmigos();
  int parado = podeParar && aberto && entrada >= 0.999f && spVeuFator() >= 0.999f &&
               gfx_snap_ok() && !gfx_snap_ativo();
  const char *motivo = "";
  if (!parado) {
    if (pronto && vid) gfx_modal_blur_invalidar();
    pronto = 0; refeitas = 0; faltou = 0; tentativas = 0;
  }
  if (pronto && prontoVidro != vid) {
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
  else if (pronto && faltou && tentativas < SP_FUNDO_FALTA_MAX &&
           SDL_GetTicks() - pintadoEm >= SP_FUNDO_FALTA_MS) {
    pronto = 0;
    tentativas++;
    motivo = "arte faltando";
  }
  else if (pronto && refeitas < (int)(sizeof SP_FUNDO_REFAZ_MS / sizeof *SP_FUNDO_REFAZ_MS) &&
           SDL_GetTicks() - desde >= SP_FUNDO_REFAZ_MS[refeitas]) {
    pronto = 0;
    refeitas++;
    motivo = "tempo";
  }
  if (parado && !pronto && !motivo[0]) motivo = "abertura";
  // No modo Vidro o snap guarda o fundo limpo (sem veu assado) para o blur de
  // 24 px + veu 42% rodar em desenharPainel de forma identica com podeParar=0/1.
  veuNoFundo = parado && !vid;
  if (parado && pronto) { home_fileiras_vistas(SDL_GetTicks()); gfx_snap_desenhar(); return; }
  if (parado) {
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
    if (!vid) veuInteiro();
    gfx_sem_recorte();
    if (gfx_snap_vazio(&mx)) {
      copiaPreta = 1;
      printf("[spainel] copia parada saiu PRETA (max=%d): desenhando a home direto\n", mx);
      fflush(stdout);
    }
    gfx_snap_terminar();
    fundoGeracao = gfx_snap_geracao();
    if (copiaPreta) {
      veuNoFundo = 0; pronto = 0;
      if (vid) gfx_modal_blur_invalidar();
      if (fundo) fundo(ctx);
      return;
    }
    if (vid) gfx_modal_blur_invalidar();
    gfx_snap_desenhar();
    if (!refeitas) desde = SDL_GetTicks();
    pintadoEm = SDL_GetTicks();
    pronto = 1;
    prontoVidro = vid;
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
      aCont = morfSense ? (entrada - .14f) / .83f : (entrada - 0.45f) / 0.55f;
      aCont = aCont < 0.0f ? 0.0f : aCont > 1.0f ? 1.0f : aCont;
    }
    if (aberto && aba == SP_ABA_AVISOS && aCont >= 0.5f) avisosVisto = 1; }
  if (entrada < 0.002f) return;
  // POR CIMA DE TUDO DO PAINEL: menu Mais interno, escolha aberta e teclado.
  desenhaMais(entrada);
  desenhaPop(entrada);
  if (tecladoPara) teclado_desenhar(agora);
}

// PONTEIRO (#99) NA LISTA DE TITULOS. O titulo sob o cursor ganha o foco
// pela mesma variavel das setas; o OK do clique segue o caminho de sempre
// (abrir; segurado, o menu do cartaz).
static void ponteiroTitulo(int i, int b) {
  (void)b;
  if (!aberto || pop || maisAberto || tecladoPara || aba == SP_ABA_SOCIAL || editando || i < 0 || i >= nLinhas) return;
  foco = i;
  faixaExpandida = 0;
}

static void ponteiroSenseFoco(int linha, int col) {
  if (!spPontVale() || aba != SP_ABA_SENSE) return;
  foco = linha;
  editLapis = 0;
  if (linha == 0) senseHeroCol = col;
  else if (linha == senseRowChips()) senseChipCol = col;
  else if (sensePrecisaCalibrar() && linha == senseRowCal()) senseCalCol = col > 1 ? 1 : col;
  else if (senseChip == SPSENSE_CH_SAUDE && linha == senseSaudeAcoesRow) senseSaudeCol = col > 1 ? 1 : col;
  else if (senseChip != SPSENSE_CH_SAUDE && linha == senseRowCont()) senseContCol = col;
  else if (senseChip != SPSENSE_CH_SAUDE && linha == senseRowAcoes()) senseFootCol = col;
  else if (senseChip != SPSENSE_CH_SAUDE && linha == senseRowAcoes() + 1) senseSofaCol = col;
}

static void desenhaSenseAurora(GfxRect p, float raioForma, float a, Uint32 agora) {
  float ph = ajustes_animacoes_reduzidas() ? 0.0f : (float)agora * 0.0007f;
  float dx1 = p.w * (0.22f + 0.06f * sinf(ph));
  float dx2 = p.w * (0.78f + 0.06f * cosf(ph * 0.85f));
  gfx_luz_canto(p, raioForma, dx1, 18.0f, p.w * 0.58f, 0.071f, 0.949f, 1.0f, 0.14f * a);
  gfx_luz_canto(p, raioForma, dx2, 34.0f, p.w * 0.56f, 0.541f, 0.231f, 1.0f, 0.12f * a);
  gfx_luz_canto(p, raioForma, p.w * 0.52f, 8.0f, p.w * 0.44f, 0.886f, 0.302f, 1.0f, 0.07f * a);
}

// ALTURA PELO CONTEUDO (D1/D8-11: "altura = conteudo + 24; piso 360"). O
// fim do conteudo e medido no quadro anterior, sem a rolagem.
static float spAlturaAlvo(void) {
  if (painelAmigos()) {
    float limite = SP_AM_VISIVEIS * SP_AM_PASSO + SP_AM_SECAO - NV_SP_ICON_LABEL;
    return listaTopo() - SP_Y + fminf(conteudoAltura(), limite) + SP_AM_PAD;
  }
  float fim = (aba == SP_ABA_SENSE && !editando) ? senseFim : spFim;
  float piso = (spPisoLista && !editando) ? 624.0f : 360.0f, h;
  if (fim <= SP_Y) return painelAltura();
  h = fim - SP_Y + 24.0f;
  return h < piso ? piso : (h > SP_H ? SP_H : h);
}
static float spAltura(void) { return spAltAtual; }
// FOCO FIXO DA ABA SENSE (dono, 14/12/2026: "tirar esse accent, deixar o
// fixo"): o estado da prancha (Ask Sense focado) — indigo #2C3956 com aro
// #EAF0FF de 2 px — no lugar da cor de realce do perfil. `base` e o fundo em
// repouso (0 = nenhum).
static void senseFoco(GfxRect r, float raio, float f, float a, float base) {
  float k = f < 0.0f ? 0.0f : f > 1.0f ? 1.0f : f;
  if (base > 0.0f && k < 1.0f) gfx_cor(r, raio, 1, 1, 1, base * (1.0f - k) * a);
  if (k > 0.004f) {
    gfx_cor(r, raio, GFX_TOK_RGB(NV_C_HOME21_C_2C3956), k * a);
    spAroFoco(r, raio, 2.0f, 0.918f, 0.941f, 1.0f, k * a);
  }
}
#define botaoSup(r, raio, f, a)        senseFoco(r, raio, f, a, 0.063f)
#define superficieItem(r, raio, f, a)  senseFoco(r, raio, f, a, 0.0f)
#define superficieCaixa(r, raio, f, a) senseFoco(r, raio, f, a, 0.051f)
// O relogio do fluxo: seed da composicao + segundos*(1-still)*0.58.
static float senseFaseAgora(void) {
  static const float SEEDS[4] = { 0.0f, 1.65f, 3.3f, 4.95f };
  float seed = senseFmt >= 0 && senseFmt < 4 ? SEEDS[senseFmt] : 0.0f;
  float still = ajustes_animacoes_reduzidas() ? 1.0f : 0.0f;
  return seed + (float)SDL_GetTicks() / 1000.0f * (1.0f - still) * 0.58f;
}
#define senseClipTopo (SP_Y + 86.0f)   /* 15/12: logo abaixo das abas (y35+50) */
/* D8-07 (VkLgt): a frase digitada em branco, com o cursor quando o campo tem
 * foco; vazio mostra o convite. O Enviar acende so com frase. */
static void senseDesenharFrase(GfxRect r, float tx, float maxW, float f, float a) {
  if (senseFrase[0]) {
    TxtLinha t = txt_linha_corta_bruta(TXT_G21B, senseFrase, 0xFA, 0xFB, 0xFF, 255, maxW);
    txt_desenhar_alpha(t, tx, r.y + (r.h - (float)t.h) * 0.5f, a);
    if (f > 0.5f && (SDL_GetTicks() / 530u) % 2u == 0u)
      gfx_cor((GfxRect){ tx + (float)t.w + 2.0f, r.y + r.h * 0.5f - 13.0f, 2.0f, 26.0f }, 0, 1, 1, 1, a);
  } else
    txt_desenhar_alpha(txt_linha(TXT_G21B, i18n(FT_SENSE_PEDIR), 0xF3, 0xF2, 0xEF, 168), tx, r.y + (r.h - 25.0f) * 0.5f, a);
}
static void senseDesenharEnviar(GfxRect b, float a) {
  if (senseFrase[0]) {
    gfx_cor(b, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_C9D6FF), a);
    gfx_icone((GfxRect){ b.x + 10.0f, b.y + 10.0f, 20.0f, 20.0f }, "aj_arrow-up", GFX_HEXBYTE_F(0x10), GFX_HEXBYTE_F(0x19), GFX_HEXBYTE_F(0x34), a);
  } else {
    gfx_cor(b, 0.5f, 1, 1, 1, 0.051f * a);
    gfx_icone((GfxRect){ b.x + 10.0f, b.y + 10.0f, 20.0f, 20.0f }, "aj_arrow-up", GFX_HEXBYTE_F(0xF3), GFX_HEXBYTE_F(0xF2), GFX_HEXBYTE_F(0xEF), 0.451f * a);
  }
}
/* D8-08 (G175v): ao voltar do painel, "Sua frase continua no campo." */
static float senseDesenharNota(float x, float y, float w, float a) {
  /* atualizacao 15/12 §3: o aviso entra em 180 ms (reduzido: direto). */
  static int vivo;
  static Uint32 t0;
  if (!senseFraseVoltou || !senseFrase[0]) { vivo = 0; return y; }
  if (!vivo) { vivo = 1; t0 = SDL_GetTicks(); }
  if (!ajustes_animacoes_reduzidas()) {
    float u = (float)(SDL_GetTicks() - t0) / 180.0f;
    if (u < 1.0f) a *= 1.0f - (1.0f - u) * (1.0f - u) * (1.0f - u);
  }
  { GfxRect n = { x, y + 12.0f, w, 40.0f };
    gfx_cor(n, 12.0f / n.h, 1, 1, 1, 0.05f * a);
    gfx_icone((GfxRect){ n.x + 14.0f, n.y + 10.0f, 20.0f, 20.0f }, "aj_corner-up-left", GFX_HEXBYTE_F(0xC8), GFX_HEXBYTE_F(0xD0), GFX_HEXBYTE_F(0xE0), a);
    txt_desenhar_alpha(txt_linha(TXT_G18M, i18n("Sua frase continua no campo."), 0xC8, 0xD0, 0xE0, 255), n.x + 44.0f, n.y + 9.0f, a); }
  return y + 56.0f;
}

/* D8-03 (vzlyD fPd2q): 696x194, raio 20, branco 3,1 %, aro 7,8 %; titulo
 * 21/500 com o que falta, apoio 19/400 #C1CBD9, barra 648x6 (trilho branco
 * 14 %, cheio #85C8F4 pelo rascunho do perfil) e Continuar | Depois. */
static void senseDesenharCalibrar(GfxRect cr, int row, float a) {
  int n = senseacao_escolha5_contagem(), falta;
  char tit[96];
  float vC = focoVisual(senseAnimFoco(row));
  if (n < 0) n = 0;
  if (n > 5) n = 5;
  falta = 5 - n;
  if (falta == 1) snprintf(tit, sizeof tit, "%s", i18n("Escolha 5 · falta 1 título"));
  else snprintf(tit, sizeof tit, i18n("Escolha 5 · faltam %d títulos"), falta);
  gfx_cor(cr, 20.0f / cr.h, 1, 1, 1, 0.031f * a);
  gfx_anel(cr, 20.0f / cr.h, 1.0f, 1, 1, 1, 0.078f * a);
  gfx_icone((GfxRect){ cr.x + 24.0f, cr.y + 25.5f, 22.0f, 22.0f }, "aj_sparkles", 1, 1, 1, a);
  txt_desenhar_alpha(txt_linha_corta(TXT_HERO_META, tit, 255, 255, 255, 255, cr.w - 82.0f), cr.x + 58.0f, cr.y + 24.0f, a);
  txt_desenhar_alpha(txt_linha_corta(TXT_ILHA_SUB, i18n("Com 5 títulos o Sense entende melhor seu gosto. Leva um minuto."),
                                     0xC1, 0xCB, 0xD9, 255, cr.w - 48.0f), cr.x + 24.0f, cr.y + 61.0f, a);
  { GfxRect tr = { cr.x + 24.0f, cr.y + 96.0f, cr.w - 48.0f, 6.0f };
    gfx_cor(tr, 0.5f, 1, 1, 1, 0.141f * a);
    if (n > 0) gfx_cor((GfxRect){ tr.x, tr.y, tr.w * (float)n / 5.0f, 6.0f }, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_85C8F4), a); }
  { GfxRect b = { cr.x + 24.0f, cr.y + 114.0f, 0, 56.0f };
    agBotao(&b, "aj_arrow-right", i18n("Continuar"), foco == row && senseCalCol == 0 ? vC : 0.0f, a);
    { TxtLinha t = txt_linha(TXT_G21B, i18n("Depois"), 255, 255, 255, 255);
      float f = foco == row && senseCalCol == 1 ? vC : 0.0f;
      GfxRect d = { b.x + b.w + 12.0f, b.y, 24.0f + (float)t.w + 24.0f, 56.0f };
      gfx_cor(d, 0.5f, 1, 1, 1, 0.051f * a * (1.0f - f));
      if (f > 0.01f) {
        gfx_cor(d, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_2D3853), f * a);
        spAroFoco(d, 0.5f, 2.0f, GFX_HEXBYTE_F(0xE5), GFX_HEXBYTE_F(0xED), 1.0f, f * a);
      }
      txt_desenhar_alpha(t, d.x + 24.0f, d.y + (d.h - (float)t.h) * 0.5f, a); } }
}

static void senseDesenharAvisoLocal(GfxRect cr, int row, float a) {
  /* zVlMY: 696x199, raio 20, branco 3 %; icone de TV, titulo 21/500,
   * corpo 19/400 #C1CBD9 e "Rever permissao" com o icone de info. */
  float vC = focoVisual(senseAnimFoco(row));
  gfx_cor(cr, 20.0f / cr.h, 1, 1, 1, 0.031f * a);
  gfx_anel(cr, 20.0f / cr.h, 1.0f, 1, 1, 1, 0.078f * a);
  gfx_icone((GfxRect){ cr.x + 24.0f, cr.y + 25.5f, 22.0f, 22.0f }, "aj_tv", GFX_HEXBYTE_F(0xC9), GFX_HEXBYTE_F(0xD6), GFX_HEXBYTE_F(0xFF), a);
  txt_desenhar_alpha(txt_linha_corta(TXT_HERO_META, i18n("O Sense está rodando só nesta TV"), 255, 255, 255, 255, cr.w - 82.0f),
                     cr.x + 58.0f, cr.y + 24.0f, a);
  txt_bloco(TXT_ILHA_SUB, i18n("Você não permitiu o servidor neste perfil. O histórico de conversa e o Escolha 5 ficam só nesta TV."),
            0xC1, 0xCB, 0xD9, cr.x + 24.0f, cr.y + 61.0f, cr.w - 48.0f, 23.0f, a, 2);
  { GfxRect b = { cr.x + 24.0f, cr.y + 119.0f, 0, 56.0f };
    agBotao(&b, "aj_info", i18n("Rever permissão"), vC, a); }
}

static void senseDesenharAviso(GfxRect cr, int row, float a) {
  char tit[160] = "", corpo[240] = "";
  if (SENSE_AVISO_TIPO() == SENSE_AV_LOCAL) { senseDesenharAvisoLocal(cr, row, a); return; }
  int nFora = 0, nLento = 0, iF = -1, iL = -1, iQ = -1;
  float vC = focoVisual(senseAnimFoco(row));
  for (int i = 0; i < senseAvN; i++) {
    if (senseAvLin[i].estado == SENSE_SAUDE_FORA || senseAvLin[i].quarentena) { nFora++; if (iF < 0) iF = i; }
    else if (senseAvLin[i].estado == SENSE_SAUDE_LENTO) { nLento++; if (iL < 0) iL = i; }
    if (senseAvLin[i].quarentena && iQ < 0) iQ = i;
  }
  if (nFora == 1 && nLento == 1) snprintf(tit, sizeof tit, i18n("%s está lento e %s está fora"), senseAvLin[iL].nome, senseAvLin[iF].nome);
  else if (nFora + nLento == 1) snprintf(tit, sizeof tit, i18n(nFora ? "%s está fora do ar" : "%s está lento"), senseAvLin[nFora ? iF : iL].nome);
  else if (nFora + nLento > 1) snprintf(tit, sizeof tit, i18n("%d serviços precisam de atenção"), nFora + nLento);
  else snprintf(tit, sizeof tit, "%s", i18n("O Sense ajustou esta TV"));
  if (iQ >= 0 && farolacao_rede_hdr_desligado_ativo())
    snprintf(corpo, sizeof corpo, i18n("O Sense desligou o HDR e isolou %s. Você pode desfazer na Saúde."), senseAvLin[iQ].nome);
  else if (iQ >= 0) snprintf(corpo, sizeof corpo, i18n("O Sense isolou %s. Você pode desfazer na Saúde."), senseAvLin[iQ].nome);
  else if (farolacao_rede_hdr_desligado_ativo()) snprintf(corpo, sizeof corpo, "%s", i18n("O Sense desligou o HDR. Você pode desfazer na Saúde."));
  else snprintf(corpo, sizeof corpo, "%s", i18n("Veja os detalhes e diagnostique na Saúde."));
  gfx_cor(cr, 20.0f / cr.h, 1, 1, 1, 0.031f * a);
  gfx_anel(cr, 20.0f / cr.h, 1.0f, 1, 1, 1, 0.078f * a);
  gfx_icone((GfxRect){ cr.x + 24.0f, cr.y + 25.5f, 22.0f, 22.0f }, "aj_activity", GFX_HEXBYTE_F(0xE8), GFX_HEXBYTE_F(0xA8), GFX_HEXBYTE_F(0x4B), a);
  txt_desenhar_alpha(txt_linha_corta(TXT_HERO_META, tit, 255, 255, 255, 255, cr.w - 82.0f), cr.x + 58.0f, cr.y + 24.0f, a);
  txt_bloco(TXT_ILHA_SUB, corpo, 0xC1, 0xCB, 0xD9, cr.x + 24.0f, cr.y + 61.0f, cr.w - 48.0f, 23.0f, a, 2);
  { GfxRect b = { cr.x + 24.0f, cr.y + 119.0f, 0, 56.0f };
    agBotao(&b, "aj_arrow-right", i18n("Ver saúde da TV"), vC, a); }
}

static void desenhaSense(float dx, float a, Uint32 agora) {
  static const char *const CH_ROT[SPSENSE_CH_N] = {
    FT_SENSE_PARA_AGORA, FT_INTENCAO_CURTO, FT_INTENCAO_NAO_VI, FT_SENSE_SAUDE_TV
  };
  float y = listaTopo() + SP_FOCO_AR - scrollY;
  float base = listaBase();
  // Coluna da prancha: 32 das bordas, 696 de largura (MCmkG).
  float lx = SP_X + dx + 32.0f, wFull = SP_W - 64.0f;
  int tf = 245;              /* texto em foco: branco fixo, sem realce */
  float tinta = 0.96f;
  int nl = senseNLinhas(), row = 0;

  // A aba Sense recorta mais alto: a saudacao mora acima do topo da lista.
  gfx_recorte(SP_X + dx, senseClipTopo, SP_W, base - senseClipTopo);
  (void)agora;

  // SAUDACAO E MOTIVO (D8 NEYGp l3r8eF): 40/600 com o nome no degrade lilas
  // e o motivo 20/400 #CCD6EB, acima do campo. So afirma o que os dados
  // garantem (sem "voce gostou" sem evidencia).
  if (!senseSimples() && senseChip != SPSENSE_CH_SAUDE) { float yc = y + senseAntes(0);
    const ContaPerfil *pf = perfis_item_ativo();
    const char *nome = pf && pf->nome[0] ? pf->nome : "";
    time_t agoraT = time(NULL);
    struct tm tmL;
    char pre[96], mot[200];
    int hora = localtime_r(&agoraT, &tmL) ? tmL.tm_hour : 20;
    const char *sauda = hora < 12 ? "Bom dia" : hora < 18 ? "Boa tarde" : "Boa noite";
    mot[0] = 0;
    switch (senseChip == SPSENSE_CH_SAUDE ? -2 : senseFmt) {
      case SFMT_DESTAQUE: snprintf(pre, sizeof pre, "%s%s", i18n(sauda), nome[0] ? ", " : "."); snprintf(mot, sizeof mot, "%s", i18n("Uma sugestão do Sense para agora.")); break;
      case SFMT_DUPLA:    snprintf(pre, sizeof pre, "%s%s", i18n("Uma escolha difícil"), nome[0] ? ", " : "."); snprintf(mot, sizeof mot, "%s", i18n("Dois filmes que você salvou, do mesmo gênero.")); break;
      case SFMT_CLIMAS:   snprintf(pre, sizeof pre, "%s%s", i18n("Qual é o clima"), nome[0] ? ", " : "?"); snprintf(mot, sizeof mot, "%s", i18n("Três escolhas de gêneros diferentes.")); break;
      case SFMT_RETOMAR:  snprintf(pre, sizeof pre, i18n("Tem %d minutos%s"), (senseacao_janela_segundos() + 59) / 60, nome[0] ? ", " : "?"); snprintf(mot, sizeof mot, "%s", i18n("Dá tempo de terminar um destes episódios.")); break;
      case -2:            snprintf(pre, sizeof pre, "%s", i18n("Saúde da TV")); nome = ""; break;
      default:            snprintf(pre, sizeof pre, "%s", i18n("O que combina com hoje?")); nome = ""; snprintf(mot, sizeof mot, "%s", i18n("Escolha um destes filtros.")); break;
    }
    { TxtLinha t1 = txt_linha(TXT_ILHA_TITULO, pre, 255, 255, 255, 255);
      float nx = lx + (float)t1.w;
      txt_desenhar_alpha(t1, lx, yc - 89.0f, a);
      if (nome[0]) {
        char nb[96];
        snprintf(nb, sizeof nb, "%s%s", nome, senseFmt == SFMT_CLIMAS || senseFmt == SFMT_RETOMAR ? "?" : ".");
        txt_desenhar_alpha(txt_linha_corta(TXT_ILHA_TITULO, nb, 0xCC, 0xB5, 0xFF, 255, wFull - (float)t1.w), nx, yc - 89.0f, a);
      }
      if (mot[0]) txt_desenhar_alpha(txt_linha_corta(TXT_ILHA_SUB, mot, 0xCC, 0xD6, 0xEB, 255, wFull), lx, yc - 35.0f, a); } }

  // Row 0: o campo "Ask Sense" 480x64 (o mesmo fluxo de luz, field 1) e
  // "3 questions" 204x64. O campo fica vivo; fora do foco a cor baixa.
  if (senseSimples() || senseChip == SPSENSE_CH_SAUDE) {
    /* spq0P: campo 696 x 56 em pilula; foco = #2D3853 com aro (Contorno) */
    float ry = y + senseAntes(0);
    GfxRect r = { lx, ry, wFull, 56.0f };
    float f = foco == 0 ? animFoco[0] : 0.0f;
    if (spPont) ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, senseClipTopo, SP_LISTA_BASE, ponteiroSenseFoco, NULL, 0, 0);
    /* vzlyD/d6AEN "Input · repouso": fora do foco o campo e vidro da ilha
     * (#0E0F12 80 % + fio 7,8 %); com o foco acende a luz do Sense (field 1). */
    /* atualizacao 15/12 §2: campo = #0A101FEE r32 + fluido (phase 0, 5,6 s,
     * sem reinicio na tecla), sem contorno no foco; o foco so sobe a luz. */
    gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_0A101F), (GFX_HEXBYTE_F(0xEE)) * a);
    if (!gfx_sense_material(r, 32.0f < r.h * 0.5f ? 32.0f : r.h * 0.5f, GFX_SM_FLUIDO,
                            ajustes_animacoes_reduzidas() ? 1.0f : 0.0f, 0, 0, a * (0.72f + 0.28f * f)))
      gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_2D3853), a * f);
    if (!senseFrase[0]) gfx_icone((GfxRect){ r.x + 20.0f, r.y + 17.0f, 22.0f, 22.0f }, "aj_mic", GFX_HEXBYTE_F(0xF3), GFX_HEXBYTE_F(0xF2), GFX_HEXBYTE_F(0xEF), 0.878f * a);
    senseDesenharFrase(r, r.x + (senseFrase[0] ? 20.0f : 54.0f), r.w - 54.0f - 64.0f, f, a);
    senseDesenharEnviar((GfxRect){ r.x + r.w - 48.0f, r.y + 8.0f, 40.0f, 40.0f }, a);
    y = ry + 56.0f;
    y = senseDesenharNota(lx, y, wFull, a);
  } else
  { float ry = y + senseAntes(0);
    for (int col = 0; col < 2; col++) {
      GfxRect r = col == 0 ? (GfxRect){ lx, ry, 480.0f, 64.0f } : (GfxRect){ lx + 492.0f, ry, 204.0f, 64.0f };
      int foc = (foco == 0 && senseHeroCol == col);
      float f = foc ? animFoco[0] : 0.0f;
      if (r.y + r.h >= senseClipTopo && r.y <= SP_LISTA_BASE) {
        if (spPont) ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, senseClipTopo, SP_LISTA_BASE, ponteiroSenseFoco, NULL, 0, col);
        if (col == 0) {
          gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_0A101F), (GFX_HEXBYTE_F(0xEE)) * a);
          if (!gfx_sense_material(r, 32.0f, GFX_SM_FLUIDO, ajustes_animacoes_reduzidas() ? 1.0f : 0.0f,
                                  0, 0, a * (0.72f + 0.28f * f)))
            gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_30456F), a);
          if (!senseFrase[0]) gfx_icone((GfxRect){ r.x + 24.0f, r.y + 21.0f, 22.0f, 22.0f }, "aj_mic", GFX_HEXBYTE_F(0xB6), GFX_HEXBYTE_F(0xC9), 1.0f, a);
          if (senseFrase[0]) {   /* VkLgt: digitando, sem microfone */
            senseDesenharFrase(r, r.x + 24.0f, r.w - 24.0f - 64.0f, f, a);
            senseDesenharEnviar((GfxRect){ r.x + r.w - 52.0f, r.y + 12.0f, 40.0f, 40.0f }, a);
          } else {
            txt_desenhar_alpha(txt_linha(TXT_G21B, i18n(FT_SENSE_PEDIR), 0xF5, 0xF7, 0xFF, 255), r.x + 62.0f, r.y + 19.5f, a);
            gfx_icone((GfxRect){ r.x + 436.0f, r.y + 19.0f, 26.0f, 26.0f }, "aj_audio-lines", 1, 1, 1, a);
          }
        } else {
          gfx_cor(r, 0.5f, 1, 1, 1, 0.063f * a * (1.0f - f));
          if (f > 0.01f) { gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_30456F), f * a);
                           spAroFoco(r, 0.5f, 2.0f, GFX_HEXBYTE_F(0xEA), GFX_HEXBYTE_F(0xF0), 1.0f, f * a); }
          gfx_icone((GfxRect){ r.x + 24.0f, r.y + 21.0f, 22.0f, 22.0f }, "aj_compass", GFX_HEXBYTE_F(0xB6), GFX_HEXBYTE_F(0xC9), 1.0f, a);
          txt_desenhar_alpha(txt_linha(TXT_G21B, i18n(FT_SENSE_TRES_PERGUNTAS), 0xF5, 0xF7, 0xFF, 255), r.x + 62.0f, r.y + 19.5f, a);
        }
      }
    }
    y = ry + 64.0f;
    y = senseDesenharNota(lx, y, wFull, a);
  }

  // Row 1: filtros em texto (Filtros rapidos VXdSr): 18/500 #B4BDD1; o
  // aplicado 18/600 #C7DAFF com traco de 2 #A8C3FF embaixo; com o foco do
  // controle, a pilula #30456F (independente do traco).
  if (SENSE_AVISO() && senseChip != SPSENSE_CH_SAUDE) {
    int rA = senseRowAviso();
    float ryA = y + senseAntes(rA);
    GfxRect cr = { lx, ryA, wFull, 199.0f };
    if (spPont) ponteiro_alvo_faixa(cr.x, cr.y, cr.w, cr.h, senseClipTopo, SP_LISTA_BASE, ponteiroSenseFoco, NULL, rA, 0);
    senseDesenharAviso(cr, rA, a);
    y = ryA + 199.0f;
  }
  if (sensePrecisaCalibrar() && senseChip != SPSENSE_CH_SAUDE) {
    /* vzlyD: calibracao entre o campo e os filtros */
    int rC = senseRowCal();
    float ryC = y + senseAntes(rC);
    GfxRect cr = { lx, ryC, wFull, SPSENSE_CALIBRAR_H };
    if (spPont) {
      ponteiro_alvo_faixa(cr.x + 24.0f, ryC + 114.0f, 168.0f, 56.0f, senseClipTopo, SP_LISTA_BASE, ponteiroSenseFoco, NULL, rC, 0);
      ponteiro_alvo_faixa(cr.x + 204.0f, ryC + 114.0f, 99.0f, 56.0f, senseClipTopo, SP_LISTA_BASE, ponteiroSenseFoco, NULL, rC, 1);
    }
    senseDesenharCalibrar(cr, rC, a);
    y = ryC + SPSENSE_CALIBRAR_H;
  }
  if (senseChip == SPSENSE_CH_SAUDE) {
    /* G82tr: a Saude nao tem a fileira de filtros (Voltar volta a eles) */
  } else if (senseSimples()) {
    /* spq0P: pilulas 40 (17/500, recuo 15, vao 8) num trilho que rola atras
       da seta; o ativo #2F3C61 com fio #A4BBFF a 21 %. */
    int rCh = senseRowChips();
    float ry = y + senseAntes(rCh), py = ry + 8.0f, wTrilho = wFull - 48.0f, xs[SPSENSE_CH_N + 1], ws[SPSENSE_CH_N + 1], tot = 0.0f;
    int nCh = SPSENSE_CH_N + 1;
    static float rolChips;
    for (int c = 0; c < nCh; c++) {
      const char *rot = c == 0 ? i18n("Me ajuda a escolher?") : i18n(CH_ROT[c - 1]);
      ws[c] = (float)txt_largura(TXT_V2_18, rot) + 30.0f;
      xs[c] = tot; tot += ws[c] + 8.0f;
    }
    { float alvo = rolChips;
      if (foco == rCh) {
        if (xs[senseChipCol] - alvo < 0.0f) alvo = xs[senseChipCol];
        if (xs[senseChipCol] + ws[senseChipCol] - alvo > wTrilho) alvo = xs[senseChipCol] + ws[senseChipCol] - wTrilho;
      }
      rolChips = alvo; }
    gfx_recorte(lx, ry, wTrilho, 56.0f);
    for (int c = 0; c < nCh; c++) {
      GfxRect r = { lx + xs[c] - rolChips, py, ws[c], 40.0f };
      int ativo = c > 0 && senseChip == c - 1, emFoco = (foco == rCh && senseChipCol == c);
      float f = emFoco ? animFoco[rCh] : 0.0f;
      const char *rot = c == 0 ? i18n("Me ajuda a escolher?") : i18n(CH_ROT[c - 1]);
      if (r.x < lx - 0.5f || r.x + r.w > lx + wTrilho + 0.5f) continue;   /* spq0P: nenhum rotulo corta */
      if (spPont) ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, senseClipTopo, SP_LISTA_BASE, ponteiroSenseFoco, NULL, rCh, c);
      /* a prancha renderizada: texto, o ativo com traco claro embaixo; foco = pilula #30456F */
      if (f > 0.01f) { gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_30456F), f * a);
                       spAroFoco(r, 0.5f, 2.0f, GFX_HEXBYTE_F(0xE5), GFX_HEXBYTE_F(0xED), 1.0f, f * a); }
      { TxtLinha t = txt_linha(TXT_V2_18, rot, ativo ? 0xFF : 0xE4, ativo ? 0xFF : 0xE8, ativo ? 0xFF : 0xF0, 255);
        txt_desenhar_alpha(t, r.x + 15.0f, r.y + (40.0f - (float)t.h) * 0.5f, a);
        if (ativo) gfx_cor((GfxRect){ r.x + 11.0f, r.y + 38.0f, (float)t.w + 8.0f, 2.0f }, 0.0f, GFX_TOK_RGB(NV_C_HOME21_C_A8C3FF), a); }
    }
    gfx_recorte(SP_X + dx, senseClipTopo, SP_W, SP_LISTA_BASE - senseClipTopo);
    if (tot - 8.0f > wTrilho) {
      GfxRect sr = { lx + wFull - 40.0f, py, 40.0f, 40.0f };
      gfx_cor(sr, 0.5f, 1, 1, 1, 0.09f * a);
      gfx_icone((GfxRect){ sr.x + 11.5f, sr.y + 11.5f, 17.0f, 17.0f }, rolChips + wTrilho < tot - 9.0f ? "aj_chevron-right" : "aj_chevron-left", 1, 1, 1, a);
    }
    y = ry + 56.0f;
  } else
  { int rCh = senseRowChips();
    float ry = y + senseAntes(rCh), cx = lx + 4.0f;
    for (int c = 0; c < SPSENSE_CH_N; c++) {
      int ativo = (senseChip == c), emFoco = (foco == rCh && senseChipCol == c);
      float f = emFoco ? animFoco[rCh] : 0.0f;
      TxtLinha t = txt_linha(ativo ? TXT_G18M : TXT_G18M, i18n(CH_ROT[c]), ativo ? 0xC7 : 0xB4, ativo ? 0xDA : 0xBD, ativo ? 0xFF : 0xD1, 255);
      GfxRect r = { cx - 10.0f, ry, (float)t.w + 20.0f, 42.0f };
      if (r.y + r.h >= senseClipTopo && r.y <= SP_LISTA_BASE) {
        if (spPont) ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, senseClipTopo, SP_LISTA_BASE, ponteiroSenseFoco, NULL, rCh, c);
        if (f > 0.01f) { gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_30456F), f * a);
                         spAroFoco(r, 0.5f, 2.0f, GFX_HEXBYTE_F(0xEA), GFX_HEXBYTE_F(0xF0), 1.0f, f * a); }
        txt_desenhar_alpha(t, cx, ry + 10.0f, a);
        if (ativo) gfx_cor((GfxRect){ cx, ry + 40.0f, (float)t.w, 2.0f }, 0.0f, GFX_TOK_RGB(NV_C_HOME21_C_A8C3FF), a);
      }
      cx += (float)t.w + 22.0f;
    }
    y = ry + 42.0f;
  }

  row = senseChip != SPSENSE_CH_SAUDE ? 2 + senseNAv() : 2;
  if (senseChip == SPSENSE_CH_SAUDE) {
    /* D8-05/06 (G82tr/x9v8Q) — Saude da TV na Dock. */
    int nOk = 0, nTot = 0, nFora = 0, nLento = 0;
    int offline = rede_saude_offline();
    if (senseSaudeRowsN <= 0) { reconstruirSenseSaude(); nl = senseNLinhas(); }
    for (int i = 0; i < senseSaudeN; i++) {
      SenseSaudeEstado e = senseSaude[i].estado;
      if (e == SENSE_SAUDE_DESLIGADO || e == SENSE_SAUDE_NAO_CONFIGURADO) continue;
      nTot++;
      if (e == SENSE_SAUDE_OK && !senseSaude[i].quarentena) nOk++;
      else if (e == SENSE_SAUDE_FORA || senseSaude[i].quarentena) nFora++;
      else if (e == SENSE_SAUDE_LENTO) nLento++;
    }
    for (row = 1; row < senseSaudeRowsN; row++) {
      const SpSenseRow *sr = &senseSaudeRows[row];
      float ry = y + senseAntes(row);
      GfxRect r = { lx, ry, wFull, sr->h };
      y = ry + sr->h;
      if (r.y + r.h < listaTopo() || r.y > SP_LISTA_BASE) continue;
      if (sr->tipo == SPSR_RESUMO) {
        /* resumo: degrade azul-marinho com a luz do Sense, raio 20 */
        int probs = nFora + nLento;
        char kick[64], head[120];
        const float pos[2] = { 0.0f, 1.0f };
        const unsigned cor[2] = { NV_C_HOME21_C_1B2A40F2, NV_C_HOME21_C_141B2BF2 };
        gfx_degrade(r, 20.0f, 0, 2, pos, cor);
        gfx_sense_fluxo(r, 20.0f, senseFaseAgora(), 2, 0.45f * a);
        gfx_anel(r, 20.0f / r.h, 1.0f, 1, 1, 1, 0.08f * a);
        gfx_icone((GfxRect){ r.x + 24.0f, r.y + 23.0f, 22.0f, 22.0f }, "aj_activity", GFX_HEXBYTE_F(0xB8), GFX_HEXBYTE_F(0xCC), GFX_HEXBYTE_F(0xF5), a);
        txt_desenhar_alpha(txt_linha(TXT_G18M, i18n(FT_SENSE_SAUDE_TV), 0xB8, 0xCC, 0xF5, 255), r.x + 56.0f, r.y + 23.0f, a);
        if (nTot > 0) {   /* "6 de 8 saudaveis" e um ponto por servico */
          float dx2 = r.x + r.w - 24.0f - (float)nTot * 18.0f + 4.0f;
          int k = 0;
          for (int i = 0; i < senseSaudeN; i++) {
            SenseSaudeEstado e = senseSaude[i].estado;
            unsigned c = 0x7FE3C4u;
            if (e == SENSE_SAUDE_DESLIGADO || e == SENSE_SAUDE_NAO_CONFIGURADO) continue;
            if (e == SENSE_SAUDE_FORA || senseSaude[i].quarentena) c = 0xF5A3A3u;
            else if (e == SENSE_SAUDE_LENTO) c = 0xF3C27Au;
            else if (e != SENSE_SAUDE_OK) c = 0x5A6476u;
            gfx_cor((GfxRect){ dx2 + (float)k * 18.0f, r.y + 30.0f, 14.0f, 8.0f }, 0.5f,
                    (float)(c >> 16) / 255.0f, (float)((c >> 8) & 255u) / 255.0f, (float)(c & 255u) / 255.0f, a);
            k++;
          }
          snprintf(kick, sizeof kick, i18n("%d de %d saudáveis"), nOk, nTot);
          { TxtLinha tk = txt_linha(TXT_M6_CAP_FORTE, kick, 0xE6, 0xEA, 0xF2, 255);
            txt_desenhar_alpha(tk, dx2 - 12.0f - (float)tk.w, r.y + 34.0f - (float)tk.h * 0.5f, a); }
        }
        if (offline) snprintf(head, sizeof head, "%s", i18n("Sem conexão com a internet"));
        else if (nTot == 0) snprintf(head, sizeof head, "%s", i18n("Nenhum serviço configurado"));
        else if (probs == 0 && nOk == nTot) snprintf(head, sizeof head, "%s", i18n("Tudo certo nesta TV"));
        else if (probs == 0) snprintf(head, sizeof head, "%s", i18n("Sem problemas no que foi medido"));
        else if (probs == 1) snprintf(head, sizeof head, "%s", i18n("Um serviço precisa de atenção"));
        else snprintf(head, sizeof head, i18n("%d serviços precisam de atenção"), probs);
        txt_desenhar_alpha(txt_linha_corta(TXT_G30B, head, 0xF6, 0xF7, 0xFB, 255, r.w - 48.0f), r.x + 24.0f, r.y + 58.0f, a);
        { float bx = r.x + 22.0f;
          for (int c = 0; c < 2; c++) {
            const char *rot = i18n(c ? FT_SENSE_TV_AVALIAR : FT_SENSE_DIAGNOSTICAR);
            int fb = foco == row && senseSaudeCol == c;
            float f = fb ? senseAnimFoco(row) : 0.0f;
            int ti = f > 0.5f ? 0x10 : 0xF6;
            TxtLinha tl = txt_linha(TXT_G21B, rot, ti, ti + (f > 0.5f ? 8 : 1), ti + (f > 0.5f ? 0x1A : 5), 255);
            GfxRect br = { bx, r.y + 113.0f, 24.0f + 22.0f + 10.0f + (float)tl.w + 24.0f, 50.0f };
            if (spPont) ponteiro_alvo_faixa(br.x, br.y, br.w, br.h, listaTopo(), SP_LISTA_BASE, ponteiroSenseFoco, NULL, row, c);
            gfx_cor(br, 0.5f, GFX_HEXBYTE_F(0x2A) + (0xEE - 0x2A) / 255.0f * f, GFX_HEXBYTE_F(0x2F) + (0xF2 - 0x2F) / 255.0f * f,
                    GFX_HEXBYTE_F(0x3D) + (0xFF - 0x3D) / 255.0f * f, a);
            if (f > 0.05f) spAroFoco(br, 0.5f, 2.0f, 1, 1, 1, f * a);
            gfx_icone((GfxRect){ br.x + 24.0f, br.y + 14.0f, 22.0f, 22.0f }, c ? "aj_monitor" : "aj_scan",
                      ti / 255.0f, (ti + (f > 0.5f ? 8 : 1)) / 255.0f, (ti + (f > 0.5f ? 0x1A : 5)) / 255.0f, a);
            txt_desenhar_alpha(tl, br.x + 56.0f, br.y + (br.h - (float)tl.h) * 0.5f, a);
            bx += br.w + 12.0f;
          } }
      } else if (sr->tipo == SPSR_SERVICO) {
        const SenseSaudeLinha *ln = &senseSaude[sr->servIdx];
        int fora = ln->estado == SENSE_SAUDE_FORA || ln->quarentena;
        unsigned fundo = fora ? (NV_C_HOME21_C_2B1F28 >> 8) : (NV_C_HOME21_C_29251F >> 8), tinta = fora ? (NV_C_HOME21_C_F5A3A3 >> 8) : (NV_C_HOME21_C_F3C27A >> 8);
        float tr = (float)(tinta >> 16) / 255.0f, tg = (float)((tinta >> 8) & 255u) / 255.0f, tb = (float)(tinta & 255u) / 255.0f;
        char sub[96] = "";
        float fimTxt = r.x + r.w - 20.0f;
        gfx_cor(r, 16.0f / r.h, (float)(fundo >> 16) / 255.0f, (float)((fundo >> 8) & 255u) / 255.0f, (float)(fundo & 255u) / 255.0f, 0.96f * a);
        gfx_anel(r, 16.0f / r.h, 1.0f, 1, 1, 1, 0.07f * a);
        gfx_cor((GfxRect){ r.x + 20.0f, r.y + 17.0f, 40.0f, 40.0f }, 0.5f, tr, tg, tb, 0.12f * a);
        gfx_icone((GfxRect){ r.x + 30.0f, r.y + 27.0f, 20.0f, 20.0f }, fora ? "aj_circle-alert" : "aj_timer", tr, tg, tb, a);
        if (ln->quarentena && ln->restamS > 0) {
          time_t fim = time(NULL) + (time_t)ln->restamS; struct tm tmF; char hf[16] = "";
          if (localtime_r(&fim, &tmF)) strftime(hf, sizeof hf, "%H:%M", &tmF);
          snprintf(sub, sizeof sub, i18n("Fora · em quarentena até %s"), hf);
        } else snprintf(sub, sizeof sub, "%s", i18n(fora ? "Fora do ar" : "Resposta lenta"));
        if (senseSaudeFocavel(row)) {   /* Retomar */
          float f = foco == row ? senseAnimFoco(row) : 0.0f;
          int ti = f > 0.5f ? 0x10 : 0xF6;
          TxtLinha tl = txt_linha(TXT_G21B, i18n(FT_SENSE_SAUDE_RETOMAR), ti, ti + (f > 0.5f ? 8 : 1), ti + (f > 0.5f ? 0x1A : 5), 255);
          GfxRect br = { 0, r.y + 12.0f, 24.0f + 20.0f + 10.0f + (float)tl.w + 24.0f, 50.0f };
          br.x = r.x + r.w - 16.0f - br.w;
          if (spPont) ponteiro_alvo_faixa(br.x, br.y, br.w, br.h, listaTopo(), SP_LISTA_BASE, ponteiroSenseFoco, NULL, row, 0);
          gfx_cor(br, 0.5f, GFX_HEXBYTE_F(0x2A) + (0xEE - 0x2A) / 255.0f * f, GFX_HEXBYTE_F(0x2F) + (0xF2 - 0x2F) / 255.0f * f,
                  GFX_HEXBYTE_F(0x3D) + (0xFF - 0x3D) / 255.0f * f, a);
          if (f > 0.05f) spAroFoco(br, 0.5f, 2.0f, 1, 1, 1, f * a);
          gfx_icone((GfxRect){ br.x + 24.0f, br.y + 15.0f, 20.0f, 20.0f }, "aj_play", ti / 255.0f, ti / 255.0f, ti / 255.0f, a);
          txt_desenhar_alpha(tl, br.x + 54.0f, br.y + (br.h - (float)tl.h) * 0.5f, a);
          fimTxt = br.x - 16.0f;
        } else if (ln->respostas > 0) {
          char ms[24];
          snprintf(ms, sizeof ms, i18n("%u ms"), ln->medianaMs);
          { TxtLinha tm = txt_linha(TXT_G21B, ms, (int)(tr * 255), (int)(tg * 255), (int)(tb * 255), 255);
            txt_desenhar_alpha(tm, r.x + r.w - 20.0f - (float)tm.w, r.y + (r.h - (float)tm.h) * 0.5f, a);
            fimTxt = r.x + r.w - 36.0f - (float)tm.w; }
        }
        txt_desenhar_alpha(txt_linha_corta(TXT_G21B, ln->nome, 0xF6, 0xF7, 0xFB, 255, fimTxt - r.x - 78.0f), r.x + 78.0f, r.y + 14.0f, a);
        txt_desenhar_alpha(txt_linha_corta(TXT_M6_CAP_FORTE, sub, (int)(tr * 255), (int)(tg * 255), (int)(tb * 255), 255, fimTxt - r.x - 78.0f), r.x + 78.0f, r.y + 42.0f, a);
      } else if (sr->tipo == SPSR_TABELA || sr->tipo == SPSR_OUTROS) {
        int ok = sr->tipo == SPSR_TABELA, k = 0;
        unsigned maxMs = sensesaude_prazo_ref_ms() / 4u;
        if (maxMs < 400u) maxMs = 400u;
        gfx_cor(r, 20.0f / r.h, GFX_TOK_RGB(NV_C_HOME21_C_161C29), 0.96f * a);
        gfx_anel(r, 20.0f / r.h, 1.0f, 1, 1, 1, 0.06f * a);
        if (ok) gfx_icone((GfxRect){ r.x + 24.0f, r.y + 15.0f, 18.0f, 18.0f }, "aj_circle-check", GFX_HEXBYTE_F(0x6E), GFX_HEXBYTE_F(0xE7), GFX_HEXBYTE_F(0xB7), a);
        txt_desenhar_alpha(txt_linha(TXT_G18M, i18n(ok ? "Serviços saudáveis" : "Outros serviços"), ok ? 0x6E : 0xC8, ok ? 0xE7 : 0xD0, ok ? 0xB7 : 0xE0, 255),
                           r.x + (ok ? 52.0f : 24.0f), r.y + 13.0f, a);
        { TxtLinha th = txt_linha(TXT_M6_CAP_FORTE, i18n(ok ? "Tempo de resposta" : "Situação"), 0xA9, 0xB4, 0xC8, 255);
          txt_desenhar_alpha(th, r.x + r.w - 24.0f - (float)th.w, r.y + 24.0f - (float)th.h * 0.5f, a); }
        for (int i = 0; i < senseSaudeN; i++) {
          const SenseSaudeLinha *ln = &senseSaude[i];
          int ehOk = ln->estado == SENSE_SAUDE_OK && !ln->quarentena;
          int ehProb = ln->estado == SENSE_SAUDE_FORA || ln->estado == SENSE_SAUDE_LENTO || ln->quarentena;
          float ly = r.y + 48.0f + 64.0f * (float)k;
          if (ehProb || ehOk != ok) continue;
          gfx_cor((GfxRect){ r.x, ly, r.w, 1.0f }, 0, 1, 1, 1, 0.06f * a);
          if (ok) gfx_icone((GfxRect){ r.x + 24.0f, ly + 23.0f, 18.0f, 18.0f }, "aj_check", GFX_HEXBYTE_F(0x6E), GFX_HEXBYTE_F(0xE7), GFX_HEXBYTE_F(0xB7), a);
          txt_desenhar_alpha(txt_linha_corta(TXT_HERO_META, ln->nome, 0xF6, 0xF7, 0xFB, 255, 320.0f), r.x + (ok ? 60.0f : 24.0f), ly + 32.0f - 13.0f, a);
          if (ok && ln->respostas > 0) {
            char ms[24]; float fr = (float)ln->medianaMs / (float)maxMs;
            GfxRect tr2 = { r.x + 404.0f, ly + 29.0f, 168.0f, 6.0f };
            if (fr > 1.0f) fr = 1.0f;
            gfx_cor(tr2, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_2A3142), a);
            gfx_cor((GfxRect){ tr2.x, tr2.y, fmaxf(10.0f, tr2.w * fr), 6.0f }, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_76E0C8), a);
            snprintf(ms, sizeof ms, i18n("%u ms"), ln->medianaMs);
            { TxtLinha tm = txt_linha(TXT_G18M, ms, 0xDD, 0xE3, 0xEE, 255);
              txt_desenhar_alpha(tm, r.x + r.w - 24.0f - (float)tm.w, ly + 32.0f - (float)tm.h * 0.5f, a); }
          } else {   /* sem amostra: sem barra numerica */
            TxtLinha tm = txt_linha(TXT_M6_CAP_FORTE, i18n(senseSaudeEstadoChave(ln->estado)), 0xA9, 0xB4, 0xC8, 255);
            txt_desenhar_alpha(tm, r.x + r.w - 24.0f - (float)tm.w, ly + 32.0f - (float)tm.h * 0.5f, a);
          }
          k++;
        }
      } else if (sr->tipo == SPSR_MUDOU) {
        float f = foco == row ? senseAnimFoco(row) : 0.0f;
        int ti = f > 0.5f ? 0x10 : 0xF6;
        char corpo[240] = "";
        const float pos[2] = { 0.0f, 1.0f };
        const unsigned cor[2] = { NV_C_HOME21_C_1B2A40F2, NV_C_HOME21_C_141B2BF2 };
        gfx_degrade(r, 20.0f, 0, 2, pos, cor);
        gfx_sense_fluxo(r, 20.0f, senseFaseAgora(), 2, 0.40f * a);
        gfx_anel(r, 20.0f / r.h, 1.0f, 1, 1, 1, 0.08f * a);
        senseMarca((GfxRect){ r.x + 24.0f, r.y + 28.0f, 26.0f, 26.0f }, a);
        txt_desenhar_alpha(txt_linha(TXT_PAPEL_T28M, i18n("O que o Sense mudou"), 0xF6, 0xF7, 0xFB, 255), r.x + 62.0f, r.y + 41.0f - 15.0f, a);
        for (int i = 0; i < senseSaudeN && !corpo[0]; i++)
          if (senseSaude[i].quarentena) {
            time_t fim = time(NULL) + (time_t)senseSaude[i].restamS; struct tm tmF; char hf[16] = "";
            if (localtime_r(&fim, &tmF)) strftime(hf, sizeof hf, "%H:%M", &tmF);
            snprintf(corpo, sizeof corpo, i18n("O Sense pausou %s até %s porque ele parou de responder. Desfaça para tentar de novo agora."), senseSaude[i].nome, hf);
          }
        if (!corpo[0] && farolacao_rede_hdr_desligado_ativo())
          snprintf(corpo, sizeof corpo, "%s", i18n("O Sense desligou o HDR para o vídeo não travar. Desfaça para ligar de novo."));
        txt_bloco(TXT_ILHA_SUB, corpo, 0xD6, 0xDB, 0xE6, r.x + 24.0f, r.y + 72.0f, r.w - 48.0f, 26.0f, a, 2);
        { TxtLinha tl = txt_linha(TXT_G21B, i18n(FT_ACAO_DESFAZER), ti, ti + (f > 0.5f ? 8 : 1), ti + (f > 0.5f ? 0x1A : 5), 255);
          GfxRect br = { r.x + 24.0f, r.y + 136.0f, 24.0f + 20.0f + 10.0f + (float)tl.w + 24.0f, 50.0f };
          if (spPont) ponteiro_alvo_faixa(br.x, br.y, br.w, br.h, listaTopo(), SP_LISTA_BASE, ponteiroSenseFoco, NULL, row, 0);
          gfx_cor(br, 0.5f, GFX_HEXBYTE_F(0x2A) + (0xEE - 0x2A) / 255.0f * f, GFX_HEXBYTE_F(0x2F) + (0xF2 - 0x2F) / 255.0f * f,
                  GFX_HEXBYTE_F(0x3D) + (0xFF - 0x3D) / 255.0f * f, a);
          if (f > 0.05f) spAroFoco(br, 0.5f, 2.0f, 1, 1, 1, f * a);
          gfx_icone((GfxRect){ br.x + 24.0f, br.y + 15.0f, 20.0f, 20.0f }, "aj_rotate-ccw", ti / 255.0f, ti / 255.0f, ti / 255.0f, a);
          txt_desenhar_alpha(tl, br.x + 54.0f, br.y + (br.h - (float)tl.h) * 0.5f, a); }
      }
    }
    row = senseSaudeRowsN;
  } else {
    // CONTEUDO: um dos formatos da composicao (D8-11 destaque, D8-12 dupla,
    // D8-14 climas). Foco: so o cartao ou o botao focado fica cheio; os
    // outros baixam (o aro claro so com Contorno do vidro).
    if (senseCartasN > 0) {
      // D8 nova selecao: as cartas novas dissolvem em 200 ms (reduzido: direto).
      float aAntes = a;
      if (!ajustes_animacoes_reduzidas() && agora - senseTrocaT < 200u) {
        float u = (float)(agora - senseTrocaT) / 200.0f;
        a *= u * u * (3.0f - 2.0f * u);
      }
      float ry = y + senseAntes(row);
      int emRow = (foco == row);
      int reduzido = ajustes_animacoes_reduzidas();
      if (senseFmt == SFMT_NEUTRO) {
        /* spq0P: cartao 696 x 447 (raio 20, branco 3 % + fio 8 %), titulo do
           filtro 21/500, cartazes 196 x 294 raio 14 passo 226, titulo 21/600 e
           meta 16/500 #C1CBD9. */
        GfxRect cr = { lx, ry, wFull, 447.0f };
        gfx_cor(cr, 20.0f / cr.h, 1, 1, 1, 0.031f * a);
        gfx_anel(cr, 20.0f / cr.h, 1.0f, 1, 1, 1, 0.078f * a);
        txt_desenhar_alpha(txt_linha(TXT_HERO_META, i18n(CH_ROT[senseChip >= 0 && senseChip < SPSENSE_CH_N ? senseChip : 0]), 255, 255, 255, 255), lx + 24.0f, ry + 24.0f, a);
        for (int k = 0; k < senseCartasN; k++) {
          const SenseCarta *c = &senseCartas[k];
          GfxRect pr = { lx + 24.0f + 226.0f * (float)k, ry + 65.0f, 196.0f, 294.0f };
          int fo = emRow && senseContCol == k;
          float f = fo ? animFoco[row] : 0.0f;
          GLuint t = c->poster[0] ? tex_obter_larg(c->poster, pr.w) : 0;
          if (spPont) ponteiro_alvo_faixa(pr.x, pr.y, pr.w, pr.h, senseClipTopo, SP_LISTA_BASE, ponteiroSenseFoco, NULL, row, k);
          if (f > 0.01f) gfx_vidro_elevacao(pr, f, 1.0f);
          if (t) gfx_rect(pr, t, GFX_CARD, f, 0.0f, 0.0f, 14.0f / pr.h, 1.0f, 1, 1, a);
          else gfx_cor(pr, 14.0f / pr.h, GFX_TOK_RGB(NV_C_SOLID_INFO), a);
          gfx_anel(pr, 14.0f / pr.h, 1.0f, 1, 1, 1, 0.11f * a);
          if (f > 0.01f) spAroFoco(pr, 14.0f / pr.h, 2.0f, GFX_HEXBYTE_F(0xEA), GFX_HEXBYTE_F(0xF0), 1.0f, f * a);
          txt_desenhar_alpha(txt_linha_corta(TXT_G21B, c->titulo, 255, 255, 255, 255, pr.w), pr.x, pr.y + 304.0f, a);
          txt_desenhar_alpha(txt_linha_corta(TXT_M6_CAP_FORTE, c->meta, 0xC1, 0xCB, 0xD9, 255, pr.w), pr.x, pr.y + 339.0f, a);
        }
        y = ry + 447.0f;
        row++;
        a = aAntes;
        goto senseFimConteudo;
      }
      float pesos[3];
      sense_pesos(&movimentoCartas, emRow ? senseContCol : -1, agora, reduzido, pesos);
      float total = pesos[0]+pesos[1]+pesos[2];
      if (senseFmt == SFMT_DESTAQUE) {
        const SenseCarta *c = &senseCartas[0];
        GfxRect r = { lx, ry, wFull, 404.0f };
        // grad 0 graus do Pencil = escuro EMBAIXO: em gfx_degrade (de cima
        // para baixo) as paradas vao invertidas.
        /* Piloto v2 (UuMC9/gfPpk): gradiente de leitura mais fundo — quase
           transparente no topo, 35 % a 0,38, 79 % a 0,68 e 96 % na base, para
           titulo/meta/botoes lerem sobre arte clara (a nevoa de A Chegada). */
        const float pos[4] = { 0.0f, 0.38f, 0.68f, 1.0f };
        const unsigned cor[4] = { NV_C_HOME21_C_060A131F, NV_C_HOME21_C_060A1359, NV_C_HOME21_C_070B16C9, NV_C_HOME21_C_05080FF5 };
        /* D8-15/16 (s2Onom/HBHMU): Por que este? reduz a arte de 404 para 112,
           o fundo do cartao fica #101728 e entram motivo, horario e um sinal.
           160 ms: o texto anterior sai antes do novo entrar. */
        float uW = 1.0f;
        if (!reduzido && senseWhyT && agora - senseWhyT < 160u) uW = (float)(agora - senseWhyT) / 160.0f;
        float aTx = a * (uW < 0.5f ? 1.0f - uW * 2.0f : uW * 2.0f - 1.0f);
        int mostraWhy = uW < 0.5f ? !senseWhy : senseWhy;
        float artH = senseWhy ? 112.0f + (404.0f - 112.0f) * (1.0f - uW) : 112.0f + (404.0f - 112.0f) * uW;
        if (reduzido) artH = senseWhy ? 112.0f : 404.0f;
        gfx_cor(r, 26.0f / r.h, GFX_TOK_RGB(NV_C_HOME21_C_101728), a);
        { GfxRect ar = { r.x, r.y, r.w, artH };
          GfxRecorteAnt ant = gfx_recorte_dentro(ar.x, ar.y, ar.w, ar.h);
          capaArte(r, c->arte[0] ? c->arte : c->poster, 26.0f, a);
          if (artH < 403.0f) {   /* a arte curta desbota para o fundo do cartao */
            const float p2[2] = { 0.0f, 1.0f };
            const unsigned c2[2] = { 0x10172800u, 0x101728F8u };
            gfx_degrade((GfxRect){ r.x, r.y, r.w, artH }, 26.0f, 0, 2, p2, c2);
          } else gfx_degrade(r, 26.0f, 0, 4, pos, cor);
          gfx_recorte_voltar(ant); }
        if (!mostraWhy) {
          txt_desenhar_alpha(txt_linha_corta(TXT_NOV_TITULO, c->titulo, 0xFA, 0xFB, 0xFF, 255, wFull - 52.0f), r.x + 26.0f, r.y + 192.0f, aTx);
          txt_desenhar_alpha(txt_linha_corta(TXT_G18M, c->meta, 0xE2, 0xE8, 0xF5, 255, wFull - 56.0f), r.x + 28.0f, r.y + 258.0f, aTx);
          txt_bloco_corta(TXT_HERO_META, c->sinopse, 0xFA, 0xFB, 0xFF, r.x + 28.0f, r.y + 289.0f, wFull - 200.0f, 24.0f, aTx, 1);
        } else {
          char mot[200] = "", fim[48] = "", ini[16] = "", dur[24] = "", sinal[160] = "";
          const char *filtro = i18n(CH_ROT[senseChip >= 0 && senseChip < SPSENSE_CH_N ? senseChip : 0]);
          if (c->min > 0) {
            time_t t0 = time(NULL); struct tm tm0, tm1; time_t t1 = t0 + (time_t)c->min * 60;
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
          txt_desenhar_alpha(txt_linha_corta(TXT_G21B, c->titulo, 0xFA, 0xFB, 0xFF, 255, wFull - 52.0f), r.x + 26.0f, r.y + 62.0f, aTx);
          gfx_icone((GfxRect){ r.x + 26.0f, r.y + 126.0f, 26.0f, 26.0f }, "aj_sparkles", GFX_HEXBYTE_F(0xA4), GFX_HEXBYTE_F(0xBB), 1.0f, aTx);
          { TxtLinha tq = txt_linha(TXT_SENSE_TIT, i18n("Por que este?"), 0xFA, 0xFB, 0xFF, 255);
            txt_desenhar_alpha(tq, r.x + 64.0f, r.y + 140.0f - (float)tq.h * 0.5f, aTx); }
          { TxtLinha tm = txt_linha_corta(TXT_G18M, mot, 0xE2, 0xE8, 0xF5, 255, wFull - 52.0f);
            txt_desenhar_alpha(tm, r.x + 26.0f, r.y + 172.0f - (float)tm.h * 0.5f, aTx); }
          float sy = r.y + 236.0f;
          if (c->min > 0) {   /* caixa 644 x 68 #1A2338: inicio -- duracao -- fim */
            GfxRect bx = { r.x + 26.0f, r.y + 202.0f, wFull - 52.0f, 68.0f };
            gfx_cor(bx, 14.0f / bx.h, GFX_TOK_RGB(NV_C_HOME21_C_1A2338), aTx);
            float cy = bx.y + bx.h * 0.5f;
            gfx_icone((GfxRect){ bx.x + 18.0f, cy - 11.0f, 22.0f, 22.0f }, "aj_clock", GFX_HEXBYTE_F(0xA4), GFX_HEXBYTE_F(0xBB), 1.0f, aTx);
            TxtLinha ti = txt_linha(TXT_G21B, ini, 0xFA, 0xFB, 0xFF, 255);
            txt_desenhar_alpha(ti, bx.x + 54.0f, cy - (float)ti.h * 0.5f, aTx);
            TxtLinha tf = txt_linha(TXT_G18M, fim, 0xFA, 0xFB, 0xFF, 255);
            float fx = bx.x + bx.w - 14.0f - (float)tf.w;
            txt_desenhar_alpha(tf, fx, cy - (float)tf.h * 0.5f, aTx);
            TxtLinha td = txt_linha(TXT_G18M, dur, 0xC9, 0xD6, 0xF5, 255);
            float l0 = bx.x + 54.0f + (float)ti.w + 18.0f, l1 = fx - 26.0f, mid = (l0 + l1) * 0.5f;
            txt_desenhar_alpha(td, mid - (float)td.w * 0.5f, cy - (float)td.h * 0.5f, aTx);
            gfx_cor((GfxRect){ l0, cy - 1.0f, mid - (float)td.w * 0.5f - 26.0f - l0, 2.0f }, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_8FB0F0), aTx);
            gfx_cor((GfxRect){ mid + (float)td.w * 0.5f + 26.0f, cy - 1.0f, l1 - (mid + (float)td.w * 0.5f + 26.0f), 2.0f }, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_8FB0F0), aTx);
            gfx_cor((GfxRect){ l0 - 4.0f, cy - 4.0f, 8.0f, 8.0f }, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_B8CCFF), aTx);
            gfx_cor((GfxRect){ l1 - 4.0f, cy - 4.0f, 8.0f, 8.0f }, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_B8CCFF), aTx);
            sy = r.y + 300.0f;
          }
          if (sinal[0]) {
            gfx_icone((GfxRect){ r.x + 38.0f, sy - 10.0f, 20.0f, 20.0f }, "aj_circle-play", GFX_HEXBYTE_F(0x5F), GFX_HEXBYTE_F(0xD3), GFX_HEXBYTE_F(0xB0), aTx);
            TxtLinha ts = txt_linha_corta(TXT_G18M, sinal, 0xE2, 0xE8, 0xF5, 255, wFull - 90.0f);
            txt_desenhar_alpha(ts, r.x + 64.0f, sy - (float)ts.h * 0.5f, aTx);
          }
        }
        for (int b2 = 0; b2 < 2; b2++) {
          const char *rot = i18n(b2 == 0 ? "Assistir" : (senseWhy ? "Voltar" : "Por que este?"));
          TxtLinha t = txt_linha(TXT_G21B, rot, 0x10, 0x18, 0x2A, 255);
          TxtLinha tw = txt_linha(TXT_G21B, rot, 0xFA, 0xFB, 0xFF, 255);
          float bx = r.x + 26.0f + (b2 ? 178.0f : 0.0f);
          GfxRect br = { bx, r.y + 336.0f, 18.0f + 28.0f + (float)t.w + 18.0f + (b2 && senseWhy ? 24.0f : 0.0f), 48.0f };
          int fb = emRow && senseContCol == b2;
          if (spPont) ponteiro_alvo_faixa(br.x, br.y, br.w, br.h, senseClipTopo, SP_LISTA_BASE, ponteiroSenseFoco, NULL, row, b2);
          br = senseZoom(br, reduzido ? 0 : pesos[b2], 0);
          if (fb) { gfx_cor(br, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_F4F7FF), a);
                    spAroFoco(br, 0.5f, 2.0f, GFX_HEXBYTE_F(0xA4), GFX_HEXBYTE_F(0xBB), 1.0f, a); }
          /* v2: o secundario fora de foco e placa escura translucida
             (#0A101FBF), legivel sobre arte clara — nunca branco a 12 %. */
          else gfx_cor(br, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_0A101FBF), GFX_TOK_A(NV_C_HOME21_C_0A101FBF) * a);
          gfx_icone((GfxRect){ br.x + 18.0f, br.y + 14.0f, 20.0f, 20.0f }, b2 == 0 ? "aj_play" : (senseWhy ? "aj_chevron-left" : "aj_sparkles"),
                    fb ? GFX_HEXBYTE_F(0x10) : 1.0f, fb ? GFX_HEXBYTE_F(0x18) : 1.0f, fb ? GFX_HEXBYTE_F(0x2A) : 1.0f, a);
          txt_desenhar_alpha(fb ? t : tw, br.x + 46.0f, br.y + (br.h - (float)t.h) * 0.5f, a);
        }
      } else if (senseFmt == SFMT_DUPLA) {
        for (int k = 0; k < senseCartasN && k < 2; k++) {
          const SenseCarta *c = &senseCartas[k];
          GfxRect r = { lx + (float)k * 355.0f, ry, 341.0f, 402.0f };
          const float pos[3] = { 0.0f, 0.55f, 1.0f };
          const unsigned cor[3] = { NV_C_HOME21_C_09112100, NV_C_HOME21_C_060B1440, NV_C_HOME21_C_070A10FD };
          float realce = pesos[k];
          if (spPont) ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, senseClipTopo, SP_LISTA_BASE, ponteiroSenseFoco, NULL, row, k);
          r = senseZoom(r, reduzido ? 0 : realce, 1);
          capaArte(r, c->arte[0] ? c->arte : c->poster, 26.0f, a);
          gfx_degrade(r, 26.0f, 0, 3, pos, cor);
          gfx_cor(r, 26.0f/r.h, 0, 0, 0, .27f*a*(total-realce));
          if (realce > .001f) {
            gfx_luz_canto(r, 26.0f/r.h, r.w*.6f, 0, r.w, .42f,.62f,1,.21f*a*realce);
            gfx_cor((GfxRect){r.x+r.w*.38f,r.y+r.h+5,r.w*.24f,3},.5f,GFX_TOK_RGB(NV_C_HOME21_C_BDD4FF),a*realce);
          }
          { TxtLinha tg = txt_linha(TXT_M6_CAP_FORTE, i18n(c->clima), 0xFA, 0xFB, 0xFF, 255);
            GfxRect tag = { r.x + 14.0f, r.y + 14.0f, (float)tg.w + 30.0f, 32.0f };
            gfx_cor(tag, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_080D19), 0.745f * a);
            txt_desenhar_alpha(tg, tag.x + 15.0f, tag.y + (32.0f - (float)tg.h) * 0.5f, a); }
          txt_desenhar_alpha(txt_linha_corta(TXT_PAPEL_T22B, c->titulo, 0xFA, 0xFB, 0xFF, 255, r.w - 36.0f), r.x + 18.0f, r.y + 317.0f, a);
          { char m2[96]; snprintf(m2, sizeof m2, "%s", c->genero);
            txt_desenhar_alpha(txt_linha_corta(TXT_M6_CAP_FORTE, m2, 0xDD, 0xE5, 0xF4, 255, r.w - 36.0f), r.x + 18.0f, r.y + 358.0f, a); }
        }
      } else if (senseFmt == SFMT_RETOMAR) {
        // D8-13 (gMBJy): duas linhas 696x194 (raio 24, branco 4,3 %), vao 14:
        // cena 237x194, serie 22/700, "T2 E4 · 22 min restantes" #C4CDDF,
        // progresso 347x6 (#ABC5FF) e o play num disco de 48.
        for (int k = 0; k < senseCartasN && k < 2; k++) {
          const SenseCarta *c = &senseCartas[k];
          GfxRect r = { lx, ry + (float)k * 208.0f, wFull, 194.0f };
          GfxRect cena = { r.x, r.y, 237.0f, 194.0f };
          int fc = emRow && senseContCol == k;
          if (spPont) ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, senseClipTopo, SP_LISTA_BASE, ponteiroSenseFoco, NULL, row, k);
          gfx_cor(r, 24.0f / r.h, 1, 1, 1, 0.043f * a);
          if (fc) { gfx_cor(r, 24.0f / r.h, GFX_TOK_RGB(NV_C_HOME21_C_30456F), a);
                    spAroFoco(r, 24.0f / r.h, 2.0f, GFX_HEXBYTE_F(0xEA), GFX_HEXBYTE_F(0xF0), 1.0f, a); }
          capaArte(cena, c->arte[0] ? c->arte : c->poster, 16.0f, a);
          txt_desenhar_alpha(txt_linha_corta(TXT_PAPEL_T22B, c->titulo, 0xFA, 0xFB, 0xFF, 255, 360.0f), r.x + 258.0f, r.y + 41.0f, a);
          txt_desenhar_alpha(txt_linha_corta(TXT_ILHA_SUB, c->meta, 0xC4, 0xCD, 0xDF, 255, 360.0f), r.x + 259.0f, r.y + 84.0f, a);
          { GfxRect tr = { r.x + 259.0f, r.y + 130.0f, 347.0f, 6.0f };
            gfx_cor(tr, 0.5f, 1, 1, 1, 0.145f * a);
            gfx_cor((GfxRect){ tr.x, tr.y, tr.w * (float)c->prog / 100.0f, tr.h }, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_ABC5FF), a); }
          { GfxRect pb = { r.x + 625.0f, r.y + 72.0f, 48.0f, 48.0f };
            gfx_cor(pb, 0.5f, 1, 1, 1, 0.082f * a);
            gfx_icone((GfxRect){ pb.x + 14.0f, pb.y + 14.0f, 20.0f, 20.0f }, "aj_play", 1, 1, 1, a); }
        }
      } else if (senseFmt == SFMT_CLIMAS) {
        for (int k = 0; k < senseCartasN && k < 3; k++) {
          const SenseCarta *c = &senseCartas[k];
          GfxRect r = { lx + (float)k * 236.0f, ry, 224.0f, 354.0f };
          const float pos[3] = { 0.0f, 0.65f, 1.0f };
          const unsigned cor[3] = { NV_C_HOME21_C_09112100, NV_C_HOME21_C_060B142B, NV_C_HOME21_C_050914F9 };
          float realce = pesos[k];
          if (spPont) ponteiro_alvo_faixa(r.x, r.y, r.w, r.h + 40.0f, senseClipTopo, SP_LISTA_BASE, ponteiroSenseFoco, NULL, row, k);
          r = senseZoom(r, reduzido ? 0 : realce, 1);
          capaArte(r, c->poster[0] ? c->poster : c->arte, 22.0f, a);
          gfx_degrade(r, 22.0f, 0, 3, pos, cor);
          gfx_cor(r, 22.0f/r.h, 0, 0, 0, .27f*a*(total-realce));
          if (realce > .001f) {
            gfx_luz_canto(r, 22.0f/r.h, r.w*.6f, 0, r.w, .42f,.62f,1,.21f*a*realce);
            gfx_cor((GfxRect){r.x+r.w*.38f,r.y+r.h+5,r.w*.24f,3},.5f,GFX_TOK_RGB(NV_C_HOME21_C_BDD4FF),a*realce);
          }
          txt_desenhar_alpha(txt_linha_corta(TXT_PAPEL_T22B, i18n(c->clima), 0xFA, 0xFB, 0xFF, 255, r.w - 28.0f), r.x + 14.0f, r.y + 301.0f, a);
          txt_desenhar_alpha(txt_linha_corta(TXT_HERO_META, c->titulo, 0xFA, 0xFB, 0xFF, 255, r.w - 4.0f), r.x + 2.0f, r.y + 371.0f, a);
        }
      }
      y = ry + senseAltLinha(row);
      row++;
      a = aAntes;
    }

    senseFimConteudo:;
    if (!senseSimples()) {
    // ACOES (eOUW5): Outra sugestao (pilula #A6BEFF a 10 %), Comparar e Ver
    // mais (sem fundo); icones 22 #B6C9FF, texto 19/600.
    { float ry = y + senseAntes(row), bx = lx;
      int t[3], n = senseAcoes(t);
      for (int c = 0; c < n; c++) {
        const char *rot = i18n(t[c] == SACAO_OUTRA ? "Outra sugestão"
                              : t[c] == SACAO_CMP ? (senseCartasN == 2 ? "Comparar os dois" : "Comparar os três") : FT_SENSE_VER_MAIS);
        const char *ic = t[c] == SACAO_OUTRA ? "aj_refresh-cw" : t[c] == SACAO_CMP ? "aj_scale" : "aj_compass";
        TxtLinha tl = txt_linha(TXT_G21B, rot, t[c] == SACAO_OUTRA ? 0xC7 : 0xF5, t[c] == SACAO_OUTRA ? 0xD7 : 0xF7, 0xFF, 255);
        GfxRect br = { bx, ry, 18.0f + 32.0f + (float)tl.w + 18.0f, 46.0f };
        int fb = foco == row && senseFootCol == c;
        if (spPont) ponteiro_alvo_faixa(br.x, br.y, br.w, br.h, senseClipTopo, SP_LISTA_BASE, ponteiroSenseFoco, NULL, row, c);
        if (t[c] == SACAO_OUTRA && !fb) gfx_cor(br, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_A6BEFF), 0.098f * a);
        if (fb) { gfx_cor(br, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_30456F), a);
                  spAroFoco(br, 0.5f, 2.0f, GFX_HEXBYTE_F(0xEA), GFX_HEXBYTE_F(0xF0), 1.0f, a); }
        gfx_icone((GfxRect){ br.x + 18.0f, br.y + 12.0f, 22.0f, 22.0f }, ic, GFX_HEXBYTE_F(0xB6), GFX_HEXBYTE_F(0xC9), 1.0f, a);
        txt_desenhar_alpha(tl, br.x + 50.0f, br.y + (br.h - (float)tl.h) * 0.5f, a);
        bx += br.w + 8.0f;
      }
      y = ry + 46.0f;
      row++;
    }

    // RODAPE (U3sJC): divisor branco a 11 % e os tres atalhos na mesma linha
    // (Sofa, Familia, Seu gosto), icone 22 #B6C9FF e texto 17/500 #D3DAEC.
    { float ry = y + senseAntes(row);
      static const char *const IC[3] = { "aj_users", "aj_sparkles", "aj_sliders-horizontal" };
      const char *rot[3] = { i18n(FT_SENSE_SOFA_QUEM), i18n(FT_SENSE_FAMILIA_NOITE), i18n(FT_SENSE_SEU_GOSTO) };
      float xs[3] = { lx, lx + 326.0f, lx + 542.0f };
      gfx_cor((GfxRect){ lx, ry, wFull, 1.0f }, 0.0f, 1, 1, 1, 0.114f * a);
      for (int c = 0; c < 3; c++) {
        TxtLinha tl = txt_linha(TXT_V2_18, rot[c], 0xD3, 0xDA, 0xEC, 255);
        GfxRect br = { xs[c], ry + 14.5f, 4.0f + 22.0f + 8.0f + (float)tl.w + 8.0f, 48.0f };
        int fb = foco == row && senseSofaCol == c;
        if (c == 2) br.x = lx + wFull - br.w;
        if (spPont) ponteiro_alvo_faixa(br.x, br.y, br.w, br.h, senseClipTopo, SP_LISTA_BASE, ponteiroSenseFoco, NULL, row, c);
        if (fb) { gfx_cor(br, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_30456F), a);
                  spAroFoco(br, 0.5f, 2.0f, GFX_HEXBYTE_F(0xEA), GFX_HEXBYTE_F(0xF0), 1.0f, a); }
        gfx_icone((GfxRect){ br.x + 4.0f, br.y + 13.0f, 22.0f, 22.0f }, IC[c], GFX_HEXBYTE_F(0xB6), GFX_HEXBYTE_F(0xC9), 1.0f, a);
        txt_desenhar_alpha(tl, br.x + 34.0f, br.y + (br.h - (float)tl.h) * 0.5f, a);
      }
      y = ry + 65.0f;
      row++;
    }
    }   /* !senseSimples() */
  }

  // Final Row: Seu gosto privacy footer (so no modo Saude; nos formatos ele
  // mora no rodape de tres atalhos)
  senseFim = y + scrollY;
  if (senseChip == SPSENSE_CH_SAUDE && row < nl) {
    float ryg = y + senseAntes(row);
    senseFim = ryg + SPSENSE_GOSTO_H + scrollY;
    GfxRect gr = { lx, ryg, wFull, SPSENSE_GOSTO_H };
    if (gr.y + gr.h >= listaTopo() && gr.y <= base) {
      if (spPont) ponteiro_alvo_faixa(gr.x, gr.y, gr.w, gr.h, listaTopo(), base,
                                      ponteiroSenseFoco, NULL, row, 0);
      superficieCaixa(gr, SP_LINHA_RAIO / gr.h, senseAnimFoco(row), a);
      gfx_icone((GfxRect){ gr.x + 22.0f, gr.y + (gr.h - 22.0f) * 0.5f, 22.0f, 22.0f },
                "aj_sliders-horizontal", 0.9f, 0.92f, 0.96f, a * 0.88f);
      const char *rotG = i18n(FT_SENSE_SEU_GOSTO);
      const char *modoG = i18n(perfil_infantil_ativo() ? FT_GOSTO_LLM_SO_ESTA_TV
                             : (farolconsent_llm_ativo() ? FT_SENSE_SERVIDOR_ATIVO : FT_GOSTO_LLM_SO_ESTA_TV));
      TxtLinha tg = txt_linha(TXT_ILHA_SEG, rotG, SPI_FG_R, SPI_FG_G, SPI_FG_B, 255);
      TxtLinha tm = txt_linha(TXT_ILHA_HORA, modoG, 180, 225, 255, 255);
      txt_desenhar_alpha(tg, gr.x + 56.0f, gr.y + (gr.h - (float)tg.h) * 0.5f, a * 0.92f);
      gfx_icone((GfxRect){ gr.x + gr.w - 40.0f, gr.y + (gr.h - 18.0f) * 0.5f, 18.0f, 18.0f },
                "aj_chevron-right", 0.70f, 0.82f, 1.0f, a * 0.85f);
      txt_desenhar_alpha(tm, gr.x + gr.w - 52.0f - (float)tm.w, gr.y + (gr.h - (float)tm.h) * 0.5f, a * 0.85f);
    }
  }
  gfx_sem_recorte();
}
#undef botaoSup
#undef superficieItem
#undef superficieCaixa

static void spDesenhaFadeInferior(float xp, float base, float ph, float a, int vid, int usaBlur) {
  float topo = listaTopo();
  float maxAlt = base - topo;
  float sobra = topo + SP_FOCO_AR - scrollY + conteudoAltura() - base;
  if (morfOn || sobra <= 1.0f || a <= 0.002f || maxAlt <= 1.0f) return;
  float alt = 44.0f;
  if (alt > maxAlt) alt = maxAlt;
  float k = anim_clamp(sobra / 8.0f, 0.0f, 1.0f) * a;
  unsigned tok = (vid && !usaBlur) ? NV_C_GLASS_MODAL : NV_C_GLASS_SOLID;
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
  float f = focoVisual(i < SP_MAX && !maisAberto ? animFoco[i] : 0.f);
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
    GfxRecorteAnt ant = gfx_recorte_dentro(r.x, r.y, r.w, NV_BORDER_FLOW00_FIELD);
    gfx_anel(r, NV_R_TILE / r.h, NV_BORDER_FLOW00_HAIRLINE, GFX_TOK_RGB(NV_C_STROKE_SOFT),
             GFX_TOK_A(NV_C_STROKE_SOFT) * f * a);
    gfx_recorte_voltar(ant);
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
  unsigned tinta = f > .5f ? NV_C_GLASS_FG : NV_C_GLASS_FG_88;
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

static void desenharPainel(Uint32 agora) {
  float a = entrada, vf = spVeuFator(), x, y, xp, xl, al;
  float ph = spAltura();
  float menorLado = SP_W < ph ? SP_W : ph;
  float raioPainel = painelAmigos() ? NV_R_ISLAND : SP_RAIO;
  float raioForma = menorLado > 1.0f ? raioPainel / menorLado : 0.0f;
  int i;
  const int vid = ajustes_vidro() != 0;
  GLuint blurTex = 0;
  char buf[160];
  GfxRect forma = { SP_X, SP_Y, SP_W, spAltura() };
  if (raioForma > 0.5f) raioForma = 0.5f;
  morfOn = 0;
  spPont = 0;
  if (entrada < 0.002f && vf < 0.002f) return;
  spPont = entrada > 0.999f && trocaT >= 0.999f && spPontVale();

  // B0-M1.3: deslocamento +64->0 (0 imediato em movimento reduzido);
  // ou morph a partir da ilha do relogio quando aberto por spainel_abrir_de().
  x = spPainelDx();
  if (deIlha) {
    GfxRect o = (morfSense || aberto || !destinoOk) ? origem : destino;
    float e = entradaP < 0.0f ? 0.0f : entradaP;
    float rFim = raioPainel, rIni = o.h * 0.5f, ec = e > 1.0f ? 1.0f : e;
    float menorF;
    forma.x = o.x + (SP_X - o.x) * e;  forma.y = o.y + (SP_Y - o.y) * e;
    forma.w = o.w + (SP_W - o.w) * e;  forma.h = o.h + (spAltura() - o.h) * e;
    menorF = forma.w < forma.h ? forma.w : forma.h;
    raioForma = menorF > 1.0f ? (rIni + (rFim - rIni) * ec) / menorF : 0.0f;
    if (raioForma > 0.5f) raioForma = 0.5f;
    x = 0.0f;
    a = morfSense ? (entrada - .14f) / .83f : (entrada - 0.45f) / 0.55f;
    a = a < 0.0f ? 0.0f : a > 1.0f ? 1.0f : a;
    morfOn = entrada < 0.999f;
    morfR = forma;
  }

  // Material runtime (B7): vidro usa o blur compartilhado do modal quando ele
  // existe; sem ele cai no veu solido. O desenho da Home continua congelado no
  // snap, entao o veu nao custa uma passada extra por quadro.
  if (painelAmigos()) {
    amigosVeu(vf);
    spUltimoVidro = vid;
    spUltimoBlurUsado = 0; // Só o material da folha desfoca. O véu não usa o blur de tela.
    spUltimoVeuAlfa = .8f * vf;
  } else if (vid) {
    blurTex = (!gfx_efeitos_leves() && !gfx_efeitos_minimos()) ? gfx_modal_blur_obter() : 0;
    if (blurTex) {
      ESCALA_REAL_INI();
      gfx_rect((GfxRect){ 0.0f, 0.0f, NV_LAYOUT_REAL_W, 1080.0f }, blurTex, GFX_SNAP,
               SP_VEU_VIDRO, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, vf);
      ESCALA_REAL_FIM();
      spUltimoVidro = 1;
      spUltimoBlurUsado = 1;
      spUltimoVeuAlfa = SP_VEU_VIDRO * vf;
    } else {
      ESCALA_REAL_INI();
      gfx_cor((GfxRect){ 0.0f, 0.0f, NV_LAYOUT_REAL_W, 1080.0f }, 0.0f,
              0.0f, 0.0f, 0.0f, SP_VEU_SOLIDO * vf);
      ESCALA_REAL_FIM();
      spUltimoVidro = 1;
      spUltimoBlurUsado = 0;
      spUltimoVeuAlfa = SP_VEU_SOLIDO * vf;
    }
  } else {
    if (!veuNoFundo) veuInteiro();
    spUltimoVidro = 0;
    spUltimoBlurUsado = 0;
    spUltimoVeuAlfa = SP_VEU_SOLIDO * vf;
  }
  gfx_vidro_cobrir();
  if (entrada < 0.002f) return;
  if (aberto) ponteiro_camada();

  // Painel flutuante escuro e neutro; o veu separa a camada do conteudo sem
  // uma luz decorativa colorida competindo com posters e selos.
  if (painelAmigos()) {
    GfxRect painel = deIlha ? forma : (GfxRect){SP_X + x, SP_Y, SP_W, spAltura()};
    amigosFolha(painel, raioForma, deIlha ? entrada : a);
  } else { GfxRect p = { SP_X + x, SP_Y, SP_W, spAltura() };
    float as = a;
    if (deIlha) { p = forma; as = entrada > 0.08f ? 1.0f : entrada / 0.08f; }
    // O PAINEL E UMA ILHA (Glass UI, mockup tela 3), no material da folha de
    // Fontes: sombra curta, miolo de vidro ou solido e uma luz larga e fraca
    // no canto de cima. Sem aro decorativo; o traco fino so separa a ilha.
    gfx_sombra_sob((GfxRect){ p.x - 18.0f, p.y - 8.0f, p.w + 36.0f, p.h + 40.0f }, 1.0f, 0, 0.5f,
                   0, 0, 0, .38f * as, p, raioForma * p.h, vid ? 0.0f : .98f * as);
    if (vid) {
      if (blurTex) {
        GLuint antFonte = gfx_vidro_fonte_fixa(blurTex);
        gfx_vidro_folha(p, raioForma, as);
        gfx_vidro_fonte_fixa(antFonte);
      } else {
        gfx_vidro_folha(p, raioForma, as);
      }
    }
    // Atualizacao 15/12 §1: painel solido, degrade 0 grau (de baixo para
    // cima) #0D1018 0% -> #101521 78% -> #151C2C 100%; de cima para baixo
    // fica #151C2C 0 -> #101521 22% -> #0D1018. Aro #FFFFFF1F (12,2%) 1 px.
    /* Piloto v2 (b7qQgY): painel solido #0F1012 no topo -> #131417 a 78 % ->
       #1A1B1F na base (na prancha rotation 180, primeiro em cima); aro
       $glass-seg 1 px e sombra — o vidro e que ganha background_blur. */
    if (!vid) { const float pos[3] = { 0.0f, 0.78f, 1.0f };
      unsigned al = (unsigned)(250.0f * as);
      const unsigned cor[3] = { (NV_C_HOME21_C_0F1012 & 0xFFFFFF00u) | al, (NV_C_HOME21_C_131417 & 0xFFFFFF00u) | al, (NV_C_HOME21_C_1A1B1F & 0xFFFFFF00u) | al };
      gfx_degrade(p, raioForma * p.h, 0, 3, pos, cor); }
    gfx_anel(p, raioForma, 1.0f, GFX_TOK_RGB(NV_C_GLASS_SEG), GFX_TOK_A(NV_C_GLASS_SEG) * as);
    /* atualizacao 15/12 §2: veu = seda field 0, 760x300 no topo, sob o
     * conteudo. Opacidade por aba: D8 1; D2-D4 (Salvos) 0,38; D5-D6
     * (Atividade, Avisos, Amigos) 0,32; D7 Agenda nunca automatico.
     * still=1 no reduzido. */
    /* Piloto v2 (nota 5): veu contido no topo, 240 px e 0,85 na aba Sense —
       nunca atras dos chips; as outras abas mantem a escala da atualizacao
       15/12 (Salvos 0,38; sociais 0,32; Agenda nunca). */
    { float opVeu = aba == SP_ABA_SENSE ? 0.85f : aba == SP_ABA_SALVOS ? 0.38f
                  : aba == SP_ABA_AGENDA ? 0.0f : 0.32f;
      if (editando) opVeu = 0.0f;
      if (opVeu > 0.0f)
        gfx_sense_material((GfxRect){ p.x, p.y, p.w, 240.0f < p.h ? 240.0f : p.h }, raioForma * p.h,
                           GFX_SM_SEDA, ajustes_animacoes_reduzidas() ? 1.0f : 0.0f, 0, 0, as * opVeu); }
    if (morfSense) gfx_sense_fluxo(p, raioForma*p.h, senseFaseAgora(), 2, as*(1-entrada));
    if (!vid) gfx_luz_canto(p, raioForma, p.w * .25f, -p.h * .25f, p.w * .9f, 1, 1, 1, .04f * as);
    (void)desenhaSenseAurora;   /* D8-11: painel azul-marinho liso, sem aurora */
  }

  if (morfSense && a < .001f) return;
  // Tudo daqui para baixo fica preso ao painel: sem o recorte, a lista rolada
  // desenha por cima do cabecalho e por baixo da borda inferior.
  gfx_recorte(SP_X + x, SP_Y, SP_W, spAltura());

  // The localized summary and selected tab title sit below the tab row.
  // Translate the summary parts, not their joined text (see metaTexto).
  // recomenda_n() E NAO nRecs: com a pergunta de consentimento na tela a lista
  // local esta vazia de proposito, e escrever "0 recomendações" ao lado de uma
  // aba com o selo em 2 seria o painel se contradizendo em dois centimetros.
  const char *senseOnde = NULL;
  if (aba == SP_ABA_SENSE) {
    // D8-11 (vdHFo): sem kicker; o "Only on this TV" vira um chip sob o titulo.
    senseOnde = i18n(perfil_infantil_ativo() ? FT_GOSTO_LLM_SO_ESTA_TV
                : (farolconsent_llm_ativo() ? FT_SENSE_SERVIDOR_ATIVO : FT_GOSTO_LLM_SO_ESTA_TV));
    buf[0] = 0;
  }
  else if (aba == SP_ABA_SOCIAL) {
    int n = recomenda_n(), np = recomenda_n_pedidos();
    if (np == 1) snprintf(buf, sizeof buf, "%s", i18n("1 pedido de amizade"));
    else if (np > 1) snprintf(buf, sizeof buf, i18n("%d pedidos de amizade"), np);
    else snprintf(buf, sizeof buf, "%d %s", n,
                  i18n(n == 1 ? "recomendação" : "recomendações"));
  }
  else if (aba == SP_ABA_ATIVIDADE) {
    int nv = socialvis_n_ao_vivo();
    if (nv > 0) snprintf(buf, sizeof buf, "%d %s", nv, i18n("assistindo agora"));
    else {
      // Sem ninguem ao vivo, quantos amigos ha; sem amigos no modelo (o feed
      // pode vir so de recomendacoes), o nome da aba — "0 amigos" em cima de
      // uma lista cheia seria o painel se contradizendo.
      int na = socialvis_n_amigos();
      if (na > 0) snprintf(buf, sizeof buf, "%d %s", na, i18n(na == 1 ? "amigo" : "amigos"));
      else snprintf(buf, sizeof buf, "%s", i18n("Atividade"));
    }
  }
  else if (aba == SP_ABA_AVISOS) {
    int n = avisos_lista_n(), nv = avisos_n_novos();
    if (nv > 0) snprintf(buf, sizeof buf, i18n("%d avisos · %d novos"), n, nv);
    else snprintf(buf, sizeof buf, "%d %s", n, i18n(n == 1 ? "aviso" : "avisos"));
  }
  else if (aba == SP_ABA_AGENDA) {
    if (nAg == 0) snprintf(buf, sizeof buf, "%s", i18n("Agenda"));
    else if (nAg == 1) snprintf(buf, sizeof buf, "%s", i18n("1 próximo episódio"));
    else snprintf(buf, sizeof buf, i18n("%d próximos episódios"), nAg);
  }
  else if (nCont > 0) {
    snprintf(buf, sizeof buf, "%d %s \xc2\xb7 %d %s", nLinhas,
             i18n(nLinhas == 1 ? "título" : "títulos"),
             nCont, i18n("para retomar"));
  }
  else snprintf(buf, sizeof buf, "%d %s", nLinhas, i18n(nLinhas == 1 ? "título" : "títulos"));
  if (editando) buf[0] = 0;   /* D1-03: a folha tem o proprio subtitulo */
  // Topo UNICO em todas as abas (dono, 14/12/2026: a faixa nao pode mudar de
  // altura entre Sense e Salvos): a linha do resumo sempre existe — no Sense
  // ela leva o chip "Only on this TV", na edicao fica vazia.
  spComKicker = 0;   /* atualizacao 15/12: topo sem kicker em todas as abas */
  xp = x;
  // A TROCA DE ABA (e de/para a folha Editar). `tt` e a mola do corpo, `ft` o
  // fade curto (some na primeira metade do deslize). O resumo e o titulo novos
  // entram do lado da aba nova, o titulo antigo sai para o outro; so alfa e
  // posicao, as linhas de texto ficam no cache de text.c.
  { float tt = trocaT, ft = anim_clamp(tt / 0.55f, 0.0f, 1.0f);
    if (spComKicker) caixaAltaIlha(buf, SPI_FG_R, SPI_FG_G, SPI_FG_B,
                  SP_X + x + 32.0f + (float)trocaDir * SP_TITULO_DESLIZE * 0.5f * (1.0f - tt),
                  SP_KICK_Y, a * 0.85f * ft);   /* #A9B7C9 cheio (vgCDw) */
    // O que vem abaixo (barra de opcoes e lista) entra deslizando.
    xl = (float)trocaDir * SP_TROCA_DESLIZE * (1.0f - tt);
    al = ft; }
  // Reuse the same localized title for the incoming and outgoing animation.
  if (painelAmigos() && foco != SP_FOCO_ABAS) {
    float tx = SP_X + x + SP_AM_PAD, ty = SP_Y + SP_AM_PAD;
    amigosTexto(TXT_VOD_40B, i18n("Amigos"), tx, ty + NV_SP_TV_SAFE * .5f, SP_LINHA_W, NV_C_GLASS_FG, al * a);
    if (spPont && temAbas()) ponteiro_alvo(tx, ty, SP_LINHA_W, NV_SP_TV_SAFE, ponteiroAbasFoco, ponteiroAbaAbrir, aba, 0);
  } else { float maxT = temAbas() && !editando ? SP_W - 64.0f - abasLarguraD1() - 20.0f : SP_INTERNO;
    TxtLinha t = txt_linha_corta(TXT_ILHA_TITULO,
                                 tituloAgora(),
                                 SPI_FG_R, SPI_FG_G, SPI_FG_B, 255, editando ? SP_INTERNO : maxT);
    { float tt = trocaT;
      if (tt < 0.999f && tituloAnt[0]) {
        TxtLinha o = txt_linha_corta(TXT_ILHA_TITULO, tituloAnt, SPI_FG_R, SPI_FG_G, SPI_FG_B, 255, maxT);
        float fo = 1.0f - anim_clamp(tt / 0.35f, 0.0f, 1.0f);
        if (fo > 0.0f) txt_desenhar_alpha(o, SP_X + x + 32.0f - (float)trocaDir * SP_TITULO_DESLIZE * tt,
                                          SP_TIT_Y, a * fo);
      }
      // D1-08: titulo focado vira pilula (#2C3956, contorno claro de 2 px) e
      // ganha o chevron de 20 a direita — so com o foco no titulo (W8vEpV):
      // ele avisa que <-/-> ja trocam de aba sem precisar entrar na faixa.
      if (foco == SP_FOCO_ABAS && focoTitulo && !editando) {
        GfxRect pt = { SP_X + x + 32.0f - 16.0f, SP_TIT_Y - 4.0f, (float)t.w + 32.0f, (float)t.h + 8.0f };
        gfx_cor(pt, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_2C3956), a);
        spAroFoco(pt, 0.5f, 2.0f, 0.918f, 0.941f, 1.0f, a);
        gfx_icone((GfxRect){ pt.x + pt.w + 4.0f, pt.y + (pt.h - 20.0f) * 0.5f, 20.0f, 20.0f },
                  "aj_chevron-right", 0.878f, 0.914f, 1.0f, a);
      }
      // D1-03: na edicao o lapis de 26 (#FFFFFF) fica no lugar do glifo, em x+32
      // y+47, e o titulo "Editar abas" (38/700) comeca em x+68.
      { float tx = editando ? 36.0f : 0.0f, ta = a * anim_clamp((tt - 0.2f) / 0.5f, 0.0f, 1.0f);
        if (editando) gfx_icone((GfxRect){ SP_X + x + 32.0f, SP_TIT_Y + ((float)t.h - 26.0f) * 0.5f, 26.0f, 26.0f },
                                "aj_pencil", 1, 1, 1, ta);
        if (aba == SP_ABA_SENSE && !editando) {
        // D8 NEYGp (pttTo): glifo de 31 + "Sense" 30/600 alinhados a faixa,
        // e o modo ("Only on this TV") 15/500 #C6CFE0 encostado nela.
        float cy = SP_ABAS_Y + 25.0f;
        TxtLinha ts = txt_linha(TXT_G30B, "Sense", 0xF6, 0xF7, 0xFB, 255);
        /* atualizacao 15/12 (spq0P/MCmkG): "Sense" 30/600 sem glifo, em x+32 */
        txt_desenhar_alpha(ts, SP_X + x + 32.0f, cy - (float)ts.h * 0.5f, ta);
        if (senseOnde) {
          TxtLinha lo = txt_linha(TXT_M6_CAP_FORTE, senseOnde, 0xC6, 0xCF, 0xE0, 255);
          txt_desenhar_alpha(lo, SP_X + x + SP_W - 32.0f - abasLarguraD1() - 16.0f - (float)lo.w, cy - (float)lo.h * 0.5f, ta);
        }
      } else if (!editando) {
        /* atualizacao 15/12 §1: titulo 30 na linha das abas (FIqiM) */
        TxtLinha t30 = txt_linha_corta(TXT_G30B, tituloAgora(), SPI_FG_R, SPI_FG_G, SPI_FG_B, 255, maxT);
        txt_desenhar_alpha(t30, SP_X + x + 32.0f + (float)trocaDir * SP_TITULO_DESLIZE * (1.0f - tt),
                           SP_ABAS_Y + 25.0f - (float)t30.h * 0.5f, ta);
      } else
      txt_desenhar_alpha(t, SP_X + x + 32.0f + tx + (float)trocaDir * SP_TITULO_DESLIZE * (1.0f - tt),
                           SP_TIT_Y, ta); } }
    if (temAbas()) desenhaAbas(x, a, SP_W - 2.0f * SP_ABAS_X);
    if (0 && senseOnde && !editando) {
      TxtLinha lo = txt_linha(TXT_ILHA_HORA, senseOnde, SPI_FG_R, SPI_FG_G, SPI_FG_B, 255);
      float cy = SP_KICK_Y - 2.0f, cx = SP_X + x + 32.0f;   /* na linha do resumo (topo unico) */
      senseMarca((GfxRect){ cx, cy, 20.0f, 20.0f }, a);
      txt_desenhar_alpha(lo, cx + 28.0f, cy + (20.0f - (float)lo.h) * 0.5f, a);
    } }
  float base = listaBase();
  x = xp + xl; a *= al;   // dai para baixo e o corpo, que desliza na troca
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

  if (aba == SP_ABA_SENSE) {
    desenhaSense(x, a, agora);
  } else if (aba == SP_ABA_ATIVIDADE) {
    gfx_recorte(SP_X + xp, listaTopo(), SP_W, base - listaTopo());
    y = listaTopo() + SP_FOCO_AR - scrollY;
    if (nAtv == 0) desenhaAtividadeVazia(x, y, a);
    for (i = 0; i < nAtv; i++) {
      float cab = atvAntes(i);
      if (cab > 0.0f) {
        if (y + cab >= listaTopo() && y <= base)
          desenhaSecao(SP_X + x, y, atvRot[i], a, i == 0);
        y += cab;
      }
      if (y + SPA_H >= listaTopo() && y <= base) {
        if (spPont) ponteiro_alvo_faixa(SP_X + x + SP_LINHA_X, y, SP_LINHA_W, SPA_H, listaTopo(), base,
                                        ponteiroLinhaAba, NULL, i, 0);
        desenhaAtvLinha(i, x, y, a, agora);
      }
      y += SPA_H + SPS_GAP;
    }
    spPisoLista = nAtv > 0;
    spFim = (nAtv > 0 ? y - SPS_GAP : y + 300.0f) + scrollY;
    gfx_sem_recorte();
  } else if (aba == SP_ABA_AGENDA) {
    // AGENDA DA DOCK (D1-13 YLor7 + D7): fio do tempo de 32 (traco de 2 em
    // x+15, ponto de 14 no meio da linha), cabecalho de grupo 15/600 #AEB3C0 com
    // fio #30323A ate a borda, linha de 96 com cartao 654x89 em x+42. O 1o item
    // e o proximo: trecho e aro do ponto em #539AC1, miolo #F6F6FA.
    float topoA = listaTopo() + SPAG_DY;
    gfx_recorte(SP_X + xp, topoA, SP_W, base - topoA);
    y = topoA + SP_FOCO_AR - scrollY;
    if (nAg == 0 && agenda_atualizando()) {
      // D7-04 (pUOy5): esqueleto com a altura esperada das linhas (#2F3C61 com
      // aro #A4BBFF a 21 %) e "Carregando a agenda…" 16/500 #C1CBD9; o foco
      // fica na faixa de abas (nVisiveis = 0).
      int k;
      float yk = y;
      for (k = 0; k < 4; k++) {
        GfxRect c = { SP_X + x + 74.0f, yk + 3.5f, 654.0f, 89.0f };
        GfxRect ar = { c.x + 10.0f, c.y + 9.0f, 126.0f, 71.0f };
        gfx_cor((GfxRect){ SP_X + x + 47.0f, yk, 2.0f, SPAG_H }, 0.0f, GFX_TOK_RGB(NV_C_HOME21_C_41434D), a * 0.6f);
        gfx_cor(c, 16.0f / c.h, 1, 1, 1, 0.051f * a);
        gfx_cor(ar, 10.0f / ar.h, GFX_TOK_RGB(NV_C_HOME21_C_2F3C61), a);
        gfx_cor((GfxRect){ c.x + 152.0f, c.y + 24.0f, 260.0f, 16.0f }, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_2F3C61), a);
        gfx_cor((GfxRect){ c.x + 152.0f, c.y + 52.0f, 160.0f, 12.0f }, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_2F3C61), a);
        yk += SPAG_H + 10.0f;
      }
      txt_desenhar_alpha(txt_linha(TXT_M6_CAP_FORTE, i18n("Carregando a agenda…"), 0xC1, 0xCB, 0xD9, 255),
                         SP_X + x + 32.0f, yk + 10.0f, a);
      spFim = yk + 29.0f + scrollY;
    }
    else if (nAg == 0) desenhaAgendaVazia(x, y, a);
    for (i = 0; i < nAg; i++) {
      float cab = agAntes(i);
      if (cab > 0.0f) {
        if (y + cab >= topoA && y <= base) agGrupo(x, y, agendaui_painel_grupo_de(agenda_lista(agIdx[i])), i == 0, a);
        y += cab;
      }
      if (spPont && y + SPAG_H >= topoA && y <= base)
        ponteiro_alvo_faixa(SP_X + x + 32.0f, y, 696.0f, SPAG_H, topoA, base, ponteiroLinhaAba, NULL, i, 0);
      if (y + SPAG_H >= topoA && y <= base)
        agLinha(x, y, agenda_lista(agIdx[i]), i, (i < SP_MAX) ? focoVisual(animFoco[i]) : 0.0f, a);
      y += SPAG_H;
    }
    if (nAg > 0) {
      GfxRect br = { SP_X + x + 32.0f, y + 10.0f, 0, 56.0f };
      agBotao(&br, "aj_calendar-days", i18n("Abrir agenda completa"), animFoco[nAg < SP_MAX ? nAg : 0] * (foco == nAg), a);
      if (spPont) ponteiro_alvo_faixa(br.x, br.y, br.w, br.h, topoA, base, ponteiroLinhaAba, NULL, nAg, 0);
      spFim = y + 10.0f + 56.0f + scrollY;
    } else if (!agenda_atualizando()) spFim = topoA + SP_FOCO_AR + 383.0f;
    spPisoLista = nAg > 0;
    gfx_sem_recorte();
  } else if (aba == SP_ABA_AVISOS) {
    gfx_recorte(SP_X + xp, listaTopo() + SPAG_DY, SP_W, base - listaTopo() - SPAG_DY);
    avisos_lista_estilo_dock(1, avisosCol); avisos_lista_confirmar(avisosConf);
    avisos_lista_desenhar_ptr(SP_X + x + 32.0f, listaTopo() + SP_FOCO_AR + SPAG_DY - scrollY, 696.0f, a, foco,
                              spPont ? ponteiroLinhaAba : NULL, listaTopo() + SPAG_DY, base);
    avisos_lista_estilo_dock(0, 0); avisos_lista_confirmar(0);
    spPisoLista = 0;
    avisos_lista_estilo_dock(1, avisosCol); avisos_lista_confirmar(avisosConf);
    spFim = listaTopo() + SP_FOCO_AR + SPAG_DY + (avisos_lista_n() > 0 ? avisos_lista_y(avisos_lista_linhas(), foco) : 60.0f);
    avisos_lista_estilo_dock(0, 0); avisos_lista_confirmar(0);
    gfx_sem_recorte();
  } else if (aba == SP_ABA_SOCIAL) {
    gfx_recorte(SP_X + xp, listaTopo(), SP_W, base - listaTopo());
    y = listaTopo() + SP_FOCO_AR - scrollY;
    // O BLOCO DE TEXTO ROLA COM A LISTA, e nao fica preso no topo: ele explica
    // a lista que vem logo abaixo, e um texto fixo com linhas passando por
    // baixo dele leria como duas telas empilhadas.
    if (!bannerVisto && consentindo()) desenhaConsentimento(x, y, a);
    else if (painelAmigos() && perguntandoAlcance()) amigosPergunta(SP_X + x + SP_AM_PAD, y, a);
    else if (!bannerVisto && perguntandoAlcance()) desenhaAlcancePergunta(x, y, a);
    y += socialTopo();
    for (i = 0; i < nSocial; i++) {
      float alt = socialAlt(i);
      float cab = socialAntes(i);
      if (cab > 0.0f) {
        if (bannerVisto && i == 2 && consentindo()) desenhaConsentimento(x, y, a);
        else if (bannerVisto && i == 2 && perguntandoAlcance()) desenhaAlcancePergunta(x, y, a);
        // So a secao das sugestoes tem rotulo; o vao do interruptor e mudo.
        if (social[i].tipo == SPS_PEDIDO && y + cab >= listaTopo() && y <= base) {
          char rotPed[96];
          snprintf(rotPed, sizeof rotPed, i18n("Pedidos de amizade (%d)"), nPeds);
          socialSecao(SP_X + x, y, rotPed, a, cab < 40.0f);
        }
        if (painelAmigos() && social[i].tipo == SPS_AMIGO && y + cab >= listaTopo() && y <= base) {
          char total[64];
          if (nCtts == 1) snprintf(total, sizeof total, "%s", i18n("1 amigo"));
          else snprintf(total, sizeof total, i18n("%d amigos"), nCtts);
          amigosTexto(NV_PE_FONTE(CAPTION), total, SP_X + x + SP_AM_PAD,
                      y + cab - NV_SP_BLOCKS - SP_AM_LEGENDA * .5f, SP_LINHA_W, NV_C_GLASS_FG_66, a);
        } else if ((social[i].tipo == SPS_SUG || social[i].tipo == SPS_AMIGO || social[i].tipo == SPS_NOME ||
             spsConta(social[i].tipo)) &&
            y + cab >= listaTopo() && y <= base)
          { char rs[120];
            int nn = social[i].tipo == SPS_SUG ? nSugs : social[i].tipo == SPS_AMIGO ? nCtts : 0;
            const char *rr = social[i].tipo == SPS_NOME ? "Você para os outros"
                       : spsConta(social[i].tipo) ? "Contas ligadas"
                       : social[i].tipo == SPS_SUG ? "Pessoas que você talvez conheça" : "Seus amigos";
            if (nn > 0) snprintf(rs, sizeof rs, "%s \xc2\xb7 %d", i18n(rr), nn);
            else snprintf(rs, sizeof rs, "%s", i18n(rr));
            socialSecao(SP_X + x, y, rs, a, cab < 40.0f); }
        // Por pessoa: o nome de quem mandou abre o grupo dele.
        if (social[i].tipo == SPS_REC && y + cab >= listaTopo() && y <= base)
          socialSecao(SP_X + x, y, recVista[social[i].idx] ? i18n("Assistidas")
                                   : sorg_social() == SORG_SOCIAL_PESSOA ? recs[social[i].idx].deNome
                                   : i18n("Recomendados por amigos"),
                       a, cab < 40.0f);
        y += cab;
      }
      // Fora da janela nao custa texto nem textura — mesma razao da lista de
      // Salvos logo abaixo.
      { float yv = y, av = alt;
        if (spsConta(social[i].tipo)) { av = SPS_H_CONTAS; if (i > 0 && spsConta(social[i - 1].tipo)) yv -= SPS_H_CONTAS; }
      if (yv + av >= listaTopo() && yv <= base) {
        if (painelAmigos() && amigosLinha(i, x, y, a)) {
          y += alt + SPS_GAP;
          continue;
        }
        // Phone multi-action rows register their exact controls in the draw
        // helper; the whole-row Return would select the previous column.
        if (spPont && !spsConta(social[i].tipo) &&
            !(telefoneui_ativo() && (social[i].tipo == SPS_PEDIDO || social[i].tipo == SPS_ALCANCE)))
          ponteiro_alvo_faixa(SP_X + x + SP_LINHA_X, y, SP_LINHA_W, alt, listaTopo(), base,
                              ponteiroLinhaAba, NULL, i, 0);
        switch (social[i].tipo) {
          case SPS_JUNTOS: {
            const JsMotor *m = juntos_motor();
            char sub[240];
            snprintf(sub, sizeof sub, "%s · %d %s", juntos_titulo(), m ? m->sala.n : 0, i18n("pessoas"));
            GfxRect r = linhaIlhaRet(x, y, alt);
            superficieItem(r, SP_LINHA_RAIO / alt, animFoco[i], a);
            gfx_icone((GfxRect){ r.x + 22, y + 20, 32, 32 }, "aj_users", 1, 1, 1, a);
            txt_desenhar_alpha(txtIlha(TXT_ILHA_NOME, i18n("Sessão em andamento"), SP_INTERNO - 52), r.x + 70, y + 16, a);
            txt_desenhar_alpha(txtIlha(TXT_ILHA_META, sub, SP_INTERNO - 52), r.x + 70, y + 54, a * .7f);
            txt_desenhar_alpha(txtIlha(TXT_ILHA_SEG, i18n("Voltar à sessão"), SP_INTERNO - 52), r.x + 70, y + 96, a);
            break;
          }
          case SPS_JUNTOS_X:
            desenhaBotaoLinha(i, x, y, alt, a, "Dispensar", NULL, "aj_x", 0);
            break;
          case SPS_REC: desenhaRecLinha(i, social[i].idx, x, y, a, agora); break;
          case SPS_SUG: desenhaSugLinha(i, social[i].idx, x, y, a, agora); break;
          case SPS_PEDIDO: desenhaPedidoLinha(i, social[i].idx, x, y, a, agora); break;
          case SPS_AMIGO: desenhaAmigoLinha(i, social[i].idx, x, y, a, agora); break;
          case SPS_ENCONTRAR:
          case SPS_ADICIONAR:
            desenhaPorta(i, x, y, alt, a);
            break;
          case SPS_JUNTOS_CODIGO:
            desenhaBotaoLinha(i, x, y, alt, a, i18n("Entrar com código"), NULL, "aj_users", 0);
            break;
          case SPS_GRUPO_ESCOLHER:
            desenhaBotaoLinha(i, x, y, alt, a, i18n("Escolher em grupo"), NULL, "aj_users", 0);
            break;
          case SPS_MAIS:
            desenhaBotaoLinha(i, x, y, alt, a, "Ver mais pessoas", NULL, NULL, 0);
            break;
          case SPS_APARECER:
            // NAO e desenhaBotaoLinha, e a diferenca e o ponto todo desta
            // linha. Ver a nota longa em desenhaAparecer.
            desenhaAparecer(i, x, y, alt, a);
            break;
          case SPS_CONSENT_SIM:
            desenhaBotaoLinha(i, x, y, alt, a, "Sim, pode me mostrar", NULL, NULL, 1);
            break;
          case SPS_ALC_0:
            desenhaBotaoLinha(i, x, y, alt, a, "Ninguém", NULL, NULL, 0);
            break;
          case SPS_ALC_1:
            desenhaBotaoLinha(i, x, y, alt, a, "Só meus amigos", NULL, NULL, 1);
            break;
          case SPS_ALC_2:
            desenhaBotaoLinha(i, x, y, alt, a, "Amigos e amigos deles", NULL, NULL, 0);
            break;
#if SP_V2
          case SPS_ALCANCE: desenhaAlcanceSeg(i, x, y, alt, a); break;
          case SPS_NOME: desenhaPrevia(i, x, y, alt, a, agora); break;
          case SPS_IDENT:
          case SPS_SIMKL:
          case SPS_LETTERBOXD:
            desenhaConta(i, x, y, alt, a, agora);
            break;
#endif   // sem SP_V2 essas linhas nem existem (reconstruirSocial)
          default:
            desenhaBotaoLinha(i, x, y, alt, a, "Não, não quero aparecer", NULL, NULL, 0);
            break;
        }
      }
      }
      y += alt + SPS_GAP;
    }
    spPisoLista = 0;
    spFim = y - SPS_GAP + scrollY;
    gfx_sem_recorte();
  } else if (nLinhas == 0) {
    desenhaVazio(x, a);
    spPisoLista = 0;
    spFim = SP_Y + 441.0f;
    if (simklCartao()) {
      desenhaSimklCartao(SP_X + x + 32.0f, SP_Y + 385.0f + 56.0f + 28.0f, a);
      spFim = SP_Y + 385.0f + 56.0f + 28.0f + SP_SIMKL_H;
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
        float sa = secoes[i].y <= 0.0f ? SV_SEC_H1 : SV_SEC_H;
        float sh = sa + (secoes[i].vazia ? SP_VAZIA_H : 0.0f);
        if (sy + sh < listaTopo() || sy > base) continue;
        /* atualizacao 15/12 (FIqiM): "Continuar · 2" em 16/500 #AEB6C6, sem
           fios nem acento. */
        { char rot[200];
          if (secoes[i].n > 0) snprintf(rot, sizeof rot, "%s \xc2\xb7 %d", i18n(secoes[i].rot), secoes[i].n);
          else snprintf(rot, sizeof rot, "%s", i18n(secoes[i].rot));
          txt_desenhar_alpha(txt_linha_corta(TXT_M6_CAP, rot, 0xAE, 0xB6, 0xC6, 255, SP_INTERNO_D2),
                             SP_X + x + 32.0f, sy + (secoes[i].y <= 0.0f ? 0.0f : 18.0f), a); }
        if (secoes[i].vazia) {
          TxtLinha t = txtIlha(TXT_ILHA_SUB,
              "Vazia. Segure OK num título e escolha \xe2\x80\x9cMover para categoria\xe2\x80\x9d.",
              SP_INTERNO);
          txt_desenhar_alpha(t, SP_X + x + SP_PAD, sy + sa + 6.0f, a * 0.5f);
        }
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
      for (i = 0; i < nLinhas; i++) {
        float cy = y + linhas[i].ly +
                   (ex >= 0 && (lista ? i > ex : linhas[i].fila > linhas[ex].fila) ? extra : 0.0f);
        // Fora da janela nao custa texto nem textura: numa lista de 200 titulos
        // rasterizar as 195 invisiveis estouraria o orcamento de linhas por
        // quadro de text.c e as visiveis sairiam EM BRANCO (ver ctxmenu.c).
        if (cy + linhas[i].lh < listaTopo() || cy > base) continue;
        { GfxRect ra = lista ? linhaIlhaRet(x, cy, linhas[i].lh)
                             : (GfxRect){ SP_X + x + SP_PAD + linhas[i].lx, cy, linhas[i].lw, linhas[i].lh };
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
        else desenhaLinha(i, x, cy, ai); }
      }
      if (ex >= 0 && !lista) {
        float passo = estilo == SORG_ESTILO_GRADE ? SPG_PASSO : SPP_PASSO;
        desenhaBlocoAberto(ex, x, y + linhas[ex].ly + passo - 12.0f, a);
      }
      spPisoLista = 1;
      spFim = listaTopo() + SP_FOCO_AR + alturaConteudo + extra;
      if (simklCartao()) {
        float cy = y + alturaConteudo + extra + 24.0f;
        if (cy < base && cy + SP_SIMKL_H > listaTopo()) desenhaSimklCartao(SP_X + x + 32.0f, cy, a);
        spFim += 24.0f + SP_SIMKL_H;
      }
    }
    gfx_sem_recorte();
  }
  if (!painelAmigos()) spDesenhaFadeInferior(xp, base, ph, a, vid, blurTex != 0);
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
    gfx_cor((GfxRect){ 0, 0, NV_LAYOUT_REAL_W, 1080.0f }, 0.0f, 0, 0, 0, SP_VEU * e);
    ESCALA_REAL_FIM(); }
  gfx_vidro_cobrir();
  gfx_sombra_sob((GfxRect){ p.x - 18.0f, p.y - 8.0f, p.w + 36.0f, p.h + 40.0f }, 1.0f, 0, 0.5f,
                 0, 0, 0, .38f * e, p, SP_RAIO / SP_W * p.h, vid ? 0.0f : .98f * e);
  if (vid) gfx_vidro_folha(p, SP_RAIO / SP_W, e);
  else gfx_cor(p, SP_RAIO / SP_W, GFX_TOK_RGB(NV_C_GLASS_SOLID), e);
  if (!vid) gfx_luz_canto(p, SP_RAIO / SP_W, p.w * .25f, -p.h * .25f, p.w * .9f, 1, 1, 1, .04f * e);
  gfx_recorte(p.x, p.y, p.w, p.h);
  caixaAltaIlha(kick, SPI_FG_R, SPI_FG_G, SPI_FG_B, p.x + SP_PAD, SP_Y + 40.0f, e * 0.45f);
  txt_desenhar_alpha(txt_linha_corta(TXT_ILHA_TITULO, titulo, SPI_FG_R, SPI_FG_G, SPI_FG_B, 255, SP_INTERNO),
                     p.x + SP_PAD, SP_Y + 62.0f, e);
  corpo((GfxRect){ p.x + SP_PAD, SP_LISTA_Y, SP_INTERNO, SP_LISTA_BASE - SP_LISTA_Y }, e, u);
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
}
