#include "logotitulo.h"
#include "episodios.h"
#include "ajustes.h"   /* ajustes_acento: a cor do check da confirmacao */
#include "idioma.h"
#include "catalogo.h"
#include "idbase.h"
#include "descoberta.h"
#include "extras.h"
#include "gfx.h"
#include "tex_cache.h"
#include "text.h"
#include "sinopse.h"
#include "layout.h"
#include "teclavoltar.h"
#include "anim.h"
#include "padrao_nuvio.h"
#include "detail_troca.inc"
#include "vistoep.h"
#include "rewatch.h"
#include "sync.h"
#include "vistonao.h"
#include "visto.h"
#include "simkl.h"   // SMK_LOTE_MAX: menor limite de envio dos destinos
#include "botoes.h"
#include <stdio.h>
#include <string.h>
#include "ponteiro.h"
#include "rolagemtoque.h"
#include "telefoneui.h"
#include "perfisessao.h"

extern void diariofontes_marcar_manual(const char *id, const char *tipo,
                                       int temporada, int episodio,
                                       const char *titulo, int ano,
                                       const char *poster) NV_PERFIL_OPCIONAL;
extern int  diariofontes_ano(const char *meta) NV_PERFIL_OPCIONAL;
#include "plrui.h"
#include "progresso.h"
#include "plrilha.h"
#include "ctxmenu.h"
#include "epcoment.h"
#include "reacao.h"
#include "movimento.h"
#include "idiomacod.h"   // idioma_maiusc_em: divisores SEASON n / THIS EPISODE
#include "travaui.h"
#define NV_ESCALA_TELA   // o arquivo inteiro mede pela tela virtual (escala.h)
#include "escala.h"
#include "folhaplr.h"
#include "player.h"
#include "tex_cache.h"
#include "ajustes.h"

// OS EPISODIOS NO PLAYER NASCEM DA ILHA DO RELOGIO (pedido do dono, 03/10),
// como Audio e Legendas (faixas.c, plrilha.h): a pilula da hora cresce ate a
// lista e a linha dela fica de cabecalho. Era uma folha colada na direita.
// Corpo de EP_W: kicker com a serie + "Episodios" e o disco de fechar, o
// segmentado das temporadas, EP_VIS linhas de EP_ROW (still 240x135 com o
// progresso e o disco de assistido sobre ela) e o rodape com a posicao e a
// dica do "Segure OK". O menu de visto continua MODAL, dentro da ilha.
#define EP_W     820.0f
#define EP_PAD_X  18.0f
#define EP_PAD_Y  22.0f
#define EP_TIT_H  42.0f
#define EP_SEG_H  54.0f
#define EP_ROW   160.0f
// Linhas a vista: 4, ou menos quando a ilha nao cabe na altura da tela virtual
// (escala.h: 3 em 120%, 2 em 150%). O miolo fixo da ilha sao 251, a pilula da
// hora por cima ~60, e as margens de cima e de baixo.
static int epVis(void) {
  int n = (int)((NV_TELA_H - 48.0f - 40.0f - 60.0f - 251.0f) / 160.0f);
  return n > 4 ? 4 : n < 2 ? 2 : n;
}
#define EP_VIS    epVis()
#define EP_PE_H   47.0f
#define EP_VAZIO 120.0f
static int aberto, titulo, atualT, atualE, temporada, foco, grupo;
static int pedidoT, pedidoE;
static float anim, scroll;
// Velocidade da rolagem de 2a ordem (anim_mola2): partida macia, como na home.
static float velScroll;
// TROCAR DE TEMPORADA: a lista antiga sai e a nova entra no lugar (detail_troca.inc).
static CbTroca epTroca = CB_TROCA_PRONTA;
static int epAntes;          // a temporada que sai
static float epAntesScroll;
static float segFoc;         // o foco na fileira de temporadas
#ifdef NV_TOUCH_UI
static ToqueRolagem toqueEp, toqueEpTemporadas;
static float toqueEpTemporadasOffset;
static int toqueEpRolar(const PonteiroRolagem *e);
#endif
static int localizarAtual;
// ONDE O FOCO TEM DE ESTAR, POR NUMERO DE EPISODIO — issue #102.
//
// `foco` e uma LINHA, e linha depende da lista existir. Quando o catalogo
// remonta com a folha aberta (cat_definir_tudo zera nEps de proposito, e a
// descoberta republica sozinha de tempos em tempos), a lista fica vazia por
// alguns quadros: o clamp la embaixo puxava `foco` para 0 e, quando os
// episodios voltavam, a folha estava no primeiro da temporada. E exatamente o
// "volta sozinho para o E1 se a pessoa demorar" do relato — o que segura a
// pessoa parada e o menu de visto por cima, nao ele que causa o salto.
//
// Guardando o NUMERO do episodio o foco sobrevive ao desaparecimento da lista:
// quando ela volta, a linha e reencontrada.
static int alvoE;
// A ROLAGEM DO PRIMEIRO QUADRO E A FINAL, sem mola — a outra metade do #102.
// A folha nascia com scroll=0 e a mola levava ate o episodio atual: para quem
// olha, ela "carrega no E1 e depois salta". Abrir ja no lugar nao e animacao
// mais rapida, e animacao nenhuma.
static int semMolaScroll;

// --- MENU DE VISTO -----------------------------------------------------------
//
// Segurar OK numa linha abre. Este episodio, ate aqui e a temporada inteira
// usam o mesmo lote (vistoep.h), com o sentido dado pelo episodio em foco.
// Daqui em diante so DESMARCA: aparece se ha visto do foco para a frente.
// VM_FONTES so aparece quando o menu e aberto DE FORA (da pagina de detalhe):
// la o toque curto no card ja abre as fontes e a pressao longa passou a abrir
// este menu, entao ele precisa carregar a porta que tomou. Dentro da folha de
// episodios a opcao nao existe — quem abriu a folha veio do player e ja tem
// fonte tocando; oferece-la ali seria uma linha que nao leva a lugar nenhum.
enum { VM_ESTE = 0, VM_ATE, VM_TEMP, VM_FONTES, VM_DAQUI, VM_SINOPSE, VM_NOTA, VM_COMENT, VM_N };
// Fluxo 02 E-08: o menu do episodio na pagina de detalhe de TV ganha uma
// composicao propria (ZdKVs): Play em primeiro, grupos "SEASON n" e "THIS
// EPISODE" como cabecalhos nao focaveis e painel unico ao lado do cartao.
// VM_PLAY so existe na variante de TV; VM_GRUPO_T/VM_GRUPO_E sao divisores,
// nunca foco nem acao.
#define VM_PLAY     100
#define VM_GRUPO_T  101
#define VM_GRUPO_E  102
// A variante de TV: tela grande, fora de desktop e de telefone. O painel da
// temporada (vmModoTemp) e o menu dentro da folha do player nao mudam.
static int vmTv(void) { return !layout_desktop_ativo() && !layout_modo_mobile(); }
static int vmAcoes[VM_N + 4], vmN; // linhas visiveis -> gesto (daqui em diante e opcional)
// O MENU DA TEMPORADA (issue #108, "Pressing 'Season' brings up option to mark
// all as watched"): o mesmo cartao, aberto pela ABA e nao por um episodio, com
// so as duas linhas que o dono pediu. vmModoTemp escolhe qual dos dois; as
// opcoes sao indices proprios porque nao ha "este" nem "ate aqui" numa aba.
enum { VT_MARCAR = 0, VT_DESMARCAR, VT_N };
static int vmModoTemp;
static int vmQuantos[VM_N];   // tamanho do lote de cada opcao, da abertura
static int montarLote(int idx, int modo, int t, int e, VistoPar *saida, int max);
// Consulta a faixa inteira; a aplicacao limita o gesto e os envios.
#define VM_LOTE VE_LOTE_MAX
static int vmAberto, vmFoco, vmVisto;      // vmVisto: o sentido do gesto
static Uint32 vmDesde;                     // relogio da pressao longa
static int vmSegurando, vmConsumir;
// CONFIRMACAO NA TELA DEPOIS DE APLICAR: o menu nao some no mesmo quadro; por
// FEITO_MS ele mostra um check e "N episodios marcados" e so entao fecha. Sem
// isto a unica prova de que o OK entrou era procurar o "Visto" na lista, e o
// #70 mostrou que a pessoa apertava de novo.
#define FEITO_MS 900
static int vmFeito, vmFeitoN, vmFeitoVisto; static Uint32 vmFeitoAte;

// O ALVO DO MENU E EXPLICITO, e nao lido do estado da folha.
//
// Ele dependia de `titulo`, `foco`, `temporada` e epLinha(foco) — tudo interno
// desta tela —, e por isso so podia existir dentro dela. Guardando o alvo o
// menu passa a servir tambem a pagina de detalhe, onde a folha nem esta aberta.
static int  vmIdx = -1, vmT, vmE;
static char vmNome[120], vmSinopse[420];
// O TITULO, e nao so a posicao (#190). `titulo` e `vmIdx` sao indices no
// catalogo, e o catalogo e refeito com a folha aberta — a refacao de
// "Continuar assistindo" roda com o player tocando. A mesma posicao passava a
// ser de outra serie, e a folha listava os episodios dela ("Attack on Titan
// trocado por Knights of Guinevere no menu de episodios"). Guardado na
// abertura e conferido por revalidar() antes de cada uso.
// O TIPO do titulo do menu, guardado com o id: o filme de MESMO id
// republicado no slot da serie nao e o titulo do menu (a escrita o recusa,
// cat_titulo_episodios_copiar confere id E tipo sob a trava).
static char idTitulo[64], vmId[64], vmTipo[16];
// A COPIA INTEIRA da abertura (o mesmo instantaneo de vmId/vmTipo). Efeito
// persistente que precisa do titulo (a nota do episodio) usa ESTA copia com
// vmT/vmE, nunca cat_item(vmIdx): o slot pode ser de outra serie agora.
static CatItem vmCopia;
static void guardarId(char *dst, size_t tam, int idx) {
  const CatItem *ci = cat_item(idx);
  snprintf(dst, tam, "%s", ci ? ci->imdb : "");
}
static void revalidar(void) {
  int i;
  if (idTitulo[0] && (i = cat_indice_vivo(titulo, idTitulo)) >= 0) titulo = i;
  if (vmId[0]) {
    const CatItem *c = cat_item(vmIdx);
    // So uma DICA de indice: a copia da escrita confere id + tipo sob a trava.
    if (!c || strcmp(c->imdb, vmId) || strcmp(c->tipo, vmTipo)) {
      i = vmTipo[0] ? cat_indice_por_imdb_tipo(vmId, vmTipo) : -1;
      if (i < 0) i = cat_indice_vivo(vmIdx, vmId);
      if (i >= 0) vmIdx = i;
    }
  }
}
// A MINIATURA DO EPISODIO, resolvida UMA vez na abertura. O cartao mostra a
// arte do episodio de que ele fala — sem ela o menu e quatro linhas de texto
// que poderiam ser de qualquer titulo. Procurar no catalogo a cada quadro
// custaria uma varredura por episodio 60 vezes por segundo para desenhar uma
// imagem que nao muda enquanto o menu estiver aberto.
static int  vmSo;        // 1 = aberto sozinho, sobre outra tela
static int  vmFontesPed; // consumido por episodios_menu_pediu_fontes()
static int  vmPlayPed;   // consumido por episodios_menu_pediu_play() (E-08)
// O MENU E DESENHADO POR ctxmenu.c (ctx_menu_desenhar): a mesma ilha do menu do
// cartaz, com as mesmas medidas. Aqui ficam so o que escrever e as molas.
// TUDO MONTADO NA ABERTURA — rotulos, cabecalho, largura — e nao a cada quadro:
// o texto so muda quando o menu abre ou a acao termina.
static char     vmRot[VM_N + 4][120], vmCab[160], vmMsg[120];
static CtxLinha vmLin[VM_N + 4];
// A arte e o meta do episodio alvo, resolvidos na abertura junto da sinopse:
// o cabecalho da E-08 mostra a miniatura e "Season n · 46m · 2 April 2026".
static char     vmThumb[512], vmEpMeta[160];
// "a · b · c" sem as partes vazias (a epMeta de detail.c, que e privada).
static void vmJuntarMeta(char *dst, size_t n, const char *a, const char *b, const char *c) {
  if (!dst || !n) return;
  dst[0] = 0;
  const char *parts[] = {a, b, c};
  for (int i = 0; i < 3; i++) if (parts[i] && parts[i][0]) {
    size_t used = strlen(dst);
    if (used + strlen(parts[i]) + (used ? 3u : 0u) >= n) break;
    snprintf(dst + used, n - used, "%s%s", used ? " · " : "", parts[i]);
  }
}
static int vmOpcoes(void);
// Linha e acao de verdade (nunca um divisor de grupo).
static int vmEhAcao(int modo) { return modo < VM_N || modo == VM_PLAY; }
static int vmFocavel(int i) { return i >= 0 && i < vmOpcoes() && vmEhAcao(vmAcoes[i]); }
static int vmPrimeiroFoco(void) {
  for (int i = 0; i < vmOpcoes(); i++) if (vmFocavel(i)) return i;
  return 0;
}
static int vmComentEstado;
static int vmTroca, vmDirecao;
static float vmTransicao=1;
static CatEp vmPendente;
static int vmMudar;
static const CatEp *vmVizinho(int dir) {
  const CatEp *best=NULL;
  for (int i=0;i<cat_n_episodios(vmIdx);i++) {
    const CatEp *ep=cat_episodio(vmIdx,i);
    if (!ep) continue;
    int order=ep->temporada==vmT ? ep->episodio-vmE : ep->temporada-vmT;
    if ((dir>0 && order<=0) || (dir<0 && order>=0)) continue;
    if (!best || (dir>0 ? (ep->temporada<best->temporada || (ep->temporada==best->temporada && ep->episodio<best->episodio))
                        : (ep->temporada>best->temporada || (ep->temporada==best->temporada && ep->episodio>best->episodio)))) best=ep;
  }
  return best;
}
static char vmComentContagem[24];
static float    vmLarg;
static float vmTituloEscala=1, vmTituloLarg;
static float    vmAnim, vmAnimV, vmFocoAnim[VM_N + 4];
// DE ONDE O MENU SAIU, na tela virtual: o card do episodio (a ilha nasce ao
// lado dele, como a do cartaz) ou a ABA da temporada (que se abre em painel).
// Quem abriu avisa a cada quadro (episodios_menu_ancora); sem ancora, o meio.
static GfxRect  vmAncora;
static int      vmTemAncora;
static GfxRect  vmResumo;
static GfxRect  vmCaixa;       // a caixa aberta do ultimo quadro (teste)
static int      vmTemCaixa;

static int vmOpcoes(void) { return vmModoTemp ? VT_N : vmN; }
// A ABA QUE SE ABRE: o menu da temporada, aberto sobre a pagina de titulo com a
// aba por ancora. Dentro da ilha do player a "aba" e um segmentado da propria
// ilha, e la o menu da temporada e a ilha comum.
static int vmPainel(void) { return vmModoTemp && vmSo && vmTemAncora; }

// Os rotulos do menu aberto. O NUMERO NO ROTULO: "marcar 7 episodios" e outra
// decisao que "marcar 1". Sai do MESMO montarLote da acao, contado na abertura.
static void montarRotulos(void) {
  int i, n = vmOpcoes();
  for (i = 0; i < n; i++) {
    int modo = vmAcoes[i];
    int quantos = vmModoTemp ? vmQuantos[VM_TEMP] : modo < VM_N ? vmQuantos[modo] : 0;
    const char *ic;
    if (vmModoTemp) {
      snprintf(vmRot[i], sizeof vmRot[i], i == VT_MARCAR ? i18n("Marcar temporada como assistida (%d)")
                                                         : i18n("Desmarcar temporada (%d)"), quantos);
      ic = i == VT_MARCAR ? "aj_eye" : "aj_eye-off";
    } else if (modo == VM_PLAY) {
      snprintf(vmRot[i], sizeof vmRot[i], "%s", i18n("Reproduzir"));
      ic = "aj_play";
    } else if (modo == VM_GRUPO_T) {
      snprintf(vmRot[i], sizeof vmRot[i], i18n("Temporada %d"), vmT);
      ic = NULL;
    } else if (modo == VM_GRUPO_E) {
      snprintf(vmRot[i], sizeof vmRot[i], "%s", i18n("Este episódio"));
      ic = NULL;
    } else if (modo == VM_ESTE) {
      snprintf(vmRot[i], sizeof vmRot[i], "%s", vmVisto ? i18n(rewatch_ativa(vmId) ? "Marcar como revisto" : "Marcar este episódio") : i18n("Desmarcar este episódio"));
      ic = vmVisto ? "aj_eye" : "aj_eye-off";
    } else if (modo == VM_ATE) {
      snprintf(vmRot[i], sizeof vmRot[i], quantos == 1 ? i18n("Até aqui (%d episódio)") : i18n("Até aqui (%d episódios)"), quantos);
      ic = "pl_skip-forward";
    } else if (modo == VM_DAQUI) {
      snprintf(vmRot[i], sizeof vmRot[i], "%s", i18n("Desmarcar daqui em diante"));
      ic = "aj_eye-off";
    } else if (modo == VM_TEMP) {
      snprintf(vmRot[i], sizeof vmRot[i], quantos == 1 ? i18n("Temporada inteira (%d episódio)") : i18n("Temporada inteira (%d episódios)"), quantos);
      ic = "aj_list-video";
    } else if (modo == VM_NOTA) {
      snprintf(vmRot[i], sizeof vmRot[i], "%s", i18n("Sua nota"));
      ic = "aj_star";
    } else if (modo == VM_COMENT) {
      snprintf(vmRot[i], sizeof vmRot[i], "%s", i18n("Comentários"));
      ic = "aj_message-square";
    } else if (modo == VM_SINOPSE) {
      snprintf(vmRot[i], sizeof vmRot[i], "%s", i18n("Ler sinopse"));
      ic = "aj_file-text";
    } else {
      snprintf(vmRot[i], sizeof vmRot[i], "%s", i18n("Fontes deste episódio"));
      ic = "aj_layers";
    }
    vmLin[i].rot = vmRot[i]; vmLin[i].icone = ic;
  }
  if (vmModoTemp) snprintf(vmCab, sizeof vmCab, i18n("Temporada %d"), vmT);
  else snprintf(vmCab, sizeof vmCab, i18n("T%dE%d · %s"), vmT, vmE, vmNome);
  vmLarg = ctx_menu_largura(vmLin, n);
  vmTituloLarg=0;
}

#ifdef NV_SHOT_HOOKS
// Capturas: roda logo depois da copia da abertura (onde uma publicacao de
// outro fio cairia antes de qualquer releitura do slot).
static void (*shotAoAbrirMenu)(void);
void episodios_shot_ao_abrir_menu(void (*f)(void)) { shotAoAbrirMenu = f; }
void episodios_shot_menu_id(char *id, size_t n, char *tipo, size_t nt) {
  if (id && n) snprintf(id, n, "%s", vmAberto ? vmId : "");
  if (tipo && nt) snprintf(tipo, nt, "%s", vmAberto ? vmTipo : "");
}
#endif
static int montarLoteDe(int idx, const char *id, const char *tipo, int modo, int t, int e,
                        VistoPar *saida, int max, CatItem *copia);
// O mesmo tipo pedido: o mesmo texto, ou serie dos dois lados ("show").
static int menuMesmoTipo(const char *a, const char *b) {
  if (!strcmp(a, b)) return 1;
  return (!strcmp(a, "series") || !strcmp(a, "show")) && (!strcmp(b, "series") || !strcmp(b, "show"));
}
// Abre o menu para um episodio qualquer. `t` e o NUMERO da temporada, nao o
// indice da aba: quem chama de fora nao tem abas.
// A IDENTIDADE DO MENU SAI DE UMA COPIA SO: id e tipo do MESMO instantaneo
// (cat_copiar_item, sob a trava) que o resto da abertura le. Reler o slot
// para o id e usar o tipo da primeira leitura juntava duas series diferentes
// quando uma publicacao caia no meio. `idEsp`/`tipoEsp` = o titulo do gesto
// (a folha: idTitulo; a troca de episodio do proprio menu: vmId/vmTipo);
// outro titulo no slot = o menu nao abre.
static void menuAbrir(int idx, const char *idEsp, const char *tipoEsp, int t, int e, const char *nome, int so) {
  CatItem cp;
  if (!cat_copiar_item(idx, &cp) || !cp.imdb[0]) return;
#ifdef NV_SHOT_HOOKS
  if (shotAoAbrirMenu) shotAoAbrirMenu();
#endif
  if ((idEsp && idEsp[0] && !idbase_mesmo(cp.imdb, idEsp)) ||
      (tipoEsp && tipoEsp[0] && !menuMesmoTipo(cp.tipo, tipoEsp))) {
    printf("[episodios] menu: o slot %d e %s/%s, nao %s/%s; nao abre\n", idx, cp.imdb, cp.tipo,
           idEsp ? idEsp : "", tipoEsp ? tipoEsp : "");
    fflush(stdout);
    return;
  }
  vmIdx = idx; vmT = t; vmE = e; vmSo = so; vmModoTemp = 0;
  vmComentEstado = -2; vmTransicao=1; vmTroca=vmMudar=0;
  // A E-08 da TV nao tem painel de comentarios: nada a pedir nem a navegar.
  if (so && e > 0 && !vmTv()) epcoment_abrir(cp.imdb, t, e);
  snprintf(vmId, sizeof vmId, "%s", cp.imdb);
  snprintf(vmTipo, sizeof vmTipo, "%s", cp.tipo);
  vmCopia = cp;
  snprintf(vmNome, sizeof vmNome, "%s", nome ? nome : "");
  vmTemAncora = 0;
  // O SENTIDO SAI DO ESTADO: quem esta olhando um episodio visto quer
  // desmarcar. Desconhecido (-1) conta como nao visto.
  vmVisto = rewatch_ativa(cp.imdb) ? 1 : vistoep_estado(cp.imdb, t, e) == 1 ? 0 : 1;
  // vmConsumir FICA EM ZERO. O menu abre no KEYUP da pressao longa — o OK que
  // o abriu ja foi SOLTO quando se chega aqui — e com 1 o proximo KEYDOWN, que
  // e a escolha de verdade, era engolido como se fosse esse soltar. Era o
  // "precisa apertar duas vezes em toda opcao" do #70, desde o dia em que o
  // menu nasceu; a regra de ctxmenu.c que isto copiava abre no KEYDOWN, e la
  // consumir o soltar faz sentido.
  vmAberto = 1; vmFoco = 0; vmConsumir = 0; vmFontesPed = 0; vmPlayPed = 0;
  vmFeito = 0;
  vmQuantos[VM_ESTE] = 1;
  vmQuantos[VM_ATE]  = montarLoteDe(idx, vmId, vmTipo, VM_ATE, t, e, NULL, 0, NULL);
  vmQuantos[VM_TEMP] = montarLoteDe(idx, vmId, vmTipo, VM_TEMP, t, e, NULL, 0, NULL);
  vmQuantos[VM_FONTES] = 0;
  vmN = 0;
  // A ORDEM E-08 na TV: Play · Sources · Mark this episode · Up to here, o
  // grupo SEASON n (Whole season, Unmark from here on) e o grupo THIS EPISODE
  // (Your rating, Read synopsis). VM_DAQUI so entra se ha posteriores vistos,
  // como sempre. Fora da TV a ordem historica nao muda.
  int tv = so && vmTv();
  int temDaqui = 0;
  { VistoPar lote[VM_LOTE];
    int n = montarLoteDe(idx, vmId, vmTipo, VM_DAQUI, t, e, lote, VM_LOTE, NULL), i;
    vmQuantos[VM_DAQUI] = n;
    for (i = 0; i < n; i++)
      if (vistoep_estado(cp.imdb, lote[i].temporada, lote[i].episodio) == 1) { temDaqui = 1; break; }
  }
  vmSinopse[0] = 0;
  vmThumb[0] = 0;
  vmEpMeta[0] = 0;
  int temSinopse = 0;
  if (e > 0) {
    for (int i = 0; i < cat_n_episodios(idx); i++) {
      const CatEp *ep = cat_episodio(idx, i);
      if (ep && ep->temporada == t && ep->episodio == e) {
        snprintf(vmSinopse, sizeof vmSinopse, "%s", ep->sinopse);
        snprintf(vmThumb, sizeof vmThumb, "%s", ep->thumb);
        if (vmTv()) {
          char data[64];
          desc_data_extenso(ep->dataIso, data, sizeof data);
          vmJuntarMeta(vmEpMeta, sizeof vmEpMeta, ep->duracao, data, NULL);
        }
        break;
      }
    }
  }
  temSinopse = vmSinopse[0] != 0;
  if (tv) {
    // Sem arte nem VM_COMENT nesta composicao: o painel e um so, ao lado do
    // cartao. Os comentarios continuam acessiveis pela orbita de Comments.
    vmAcoes[vmN++] = VM_PLAY;
    vmAcoes[vmN++] = VM_FONTES;
    vmAcoes[vmN++] = VM_ESTE;
    vmAcoes[vmN++] = VM_ATE;
    vmAcoes[vmN++] = VM_GRUPO_T;
    vmAcoes[vmN++] = VM_TEMP;
    if (temDaqui) vmAcoes[vmN++] = VM_DAQUI;
    vmAcoes[vmN++] = VM_GRUPO_E;
    vmAcoes[vmN++] = VM_NOTA;
    if (temSinopse) vmAcoes[vmN++] = VM_SINOPSE;
  } else {
    vmAcoes[vmN++] = VM_ESTE;
    vmAcoes[vmN++] = VM_ATE;
    if (temDaqui) vmAcoes[vmN++] = VM_DAQUI;
    vmAcoes[vmN++] = VM_TEMP;
    if (so && e > 0) vmAcoes[vmN++] = VM_NOTA;
    if (so) vmAcoes[vmN++] = VM_FONTES;
    if (temSinopse) vmAcoes[vmN++] = VM_SINOPSE;
  }
  montarRotulos();
  float fixedWidth=vmLarg;
  // Abre do zero: a mola de um menu que acabou de fechar nao e a deste.
  vmAnim = vmAnimV = 0.0f;
  memset(vmFocoAnim, 0, sizeof vmFocoAnim);
  vmMsg[0] = 0;
  montarRotulos(); vmLarg=fixedWidth;
  // E-08: o foco inicial e o Play (a primeira linha de acao); os divisores de
  // grupo nunca recebem foco.
  vmFoco = vmPrimeiroFoco();
}

// UP from the first action focuses the header. LEFT/RIGHT there navigates
// episodes; RIGHT on an action still enters reviews. Boundaries never wrap.
static void vmNavegar(int dir) {
  if (vmTransicao<1) return; // Held keys must not restart a transition before it can advance.
  const CatEp *ep=vmVizinho(dir);
  if (!ep) return;
  vmPendente=*ep; vmMudar=1; vmDirecao=dir;
  vmTransicao=(ajustes_animacoes_reduzidas() || anim_politica_reduzida)?1:0;
}

static int nTemporadas(void) {
  const CatItem *c = cat_item(titulo);
  return c && c->nTemporadas > 0 ? c->nTemporadas : 1;
}
static int numTemporada(int i) {
  const CatItem *c = cat_item(titulo);
  return c && c->nTemporadas > 0 ? c->temporadas[i] : atualT;
}
static const CatEp *epLinha(int linha) {
  int n = cat_n_episodios(titulo);
  for (int i = 0, j = 0; i < n; i++) {
    const CatEp *ep = cat_episodio(titulo, i);
    if (ep && ep->temporada == numTemporada(temporada) && j++ == linha) return ep;
  }
  return NULL;
}
static void epTrocaPara(int nova) {
  if (nova != temporada && cbTrocaVai(&epTroca)) { epAntes = temporada; epAntesScroll = scroll; }
  temporada = nova;
}
static int nLinhas(void) {
  int n = 0;
  for (int i=0;i<cat_n_episodios(titulo);i++) {
    const CatEp *e=cat_episodio(titulo,i);
    if(e && e->temporada==numTemporada(temporada)) n++;
  }
  return n;
}
// O LOTE SAI DO CATALOGO E DO MAPA, JUNTOS.
//
// Antes saia so do mapa (vistoep_temporada / vistoep_ate_aqui), e o mapa so
// ENUMERA a serie quando o Trakt respondeu /shows/<id>/progress/watched. Sem
// Trakt ele so conhece o que a conta disse que foi visto — entao "Temporada
// inteira" mostrava "(0 episodios)" e o OK nao fazia nada. Era a metade
// episodica do "sem o traktv nao ta dando o watched".
//
// O catalogo (Cinemeta `videos`) lista os episodios que existem; o mapa
// acrescenta o que o Trakt conhece e o catalogo nao (especiais). Episodio que
// AINDA NAO FOI AO AR fica fora (a agenda do TMDB da visita, a mesma regra de
// epNaoExibido em detail.c): marcar como visto o que nao saiu e o erro que o
// Trakt aceita calado. Temporada 0 do catalogo fica fora do "ate aqui" — o
// especial so entra se o mapa o trouxer, como ja era.
//
// `saida` NULA = so contar, como em vistoep.h; o rotulo precisa do numero.
// A regra mora em vistoep_lote (pura, com teste); aqui so se junta o catalogo.
// O LOTE DE UM INSTANTANEO COERENTE: o titulo e os T/E da faixa dele copiados
// juntos (cat_titulo_episodios_copiar, sob as travas do catalogo), conferidos
// pelo `id` que o menu guardou. Nenhum slot e lido depois: quem grava recebe
// `copia` (o mesmo titulo dos T/E). 0 = o slot ja nao e esse titulo.
static int montarLoteDe(int idx, const char *id, const char *tipo, int modo, int t, int e,
                        VistoPar *saida, int max, CatItem *copia) {
  static VistoPar cat[VM_LOTE];
  static short te[VM_LOTE][2];
  CatItem local;
  int i, nc = 0;
  if (!copia) copia = &local;
  if (!cat_titulo_episodios_copiar(idx, id, tipo, copia, te, VM_LOTE, &nc) || !copia->imdb[0]) return 0;
  if (modo == VM_ESTE) {
    if (saida && max > 0) { saida[0].temporada = (short)t; saida[0].episodio = (short)e; }
    return 1;
  }
  for (i = 0; i < nc; i++) { cat[i].temporada = te[i][0]; cat[i].episodio = te[i][1]; }
  return vistoep_lote(copia->imdb, modo == VM_DAQUI ? VE_LOTE_DAQUI :
                      modo == VM_ATE ? VE_LOTE_ATE : VE_LOTE_TEMPORADA, t, e, cat, nc,
                      extras_agenda_temporada(), extras_agenda_episodio(),
                      saida, max);
}
// Contagens dos rotulos (sem gravar): o titulo do slot agora.
static int montarLote(int idx, int modo, int t, int e, VistoPar *saida, int max) {
  const CatItem *ci = cat_item(idx);
  char id[64], tp[16];
  if (!ci || !ci->imdb[0]) return 0;
  snprintf(id, sizeof id, "%s", ci->imdb);
  snprintf(tp, sizeof tp, "%s", ci->tipo);
  return montarLoteDe(idx, id, tp, modo, t, e, saida, max, NULL);
}

// Aplica o gesto: monta o lote, muda o local na hora, e manda o resto para um
// fio (visto.c — Trakt, Simkl e conta, o que estiver vinculado). Devolve 0
// quando nao ha nada a fazer — e o caso de marcar o que ja esta marcado, que
// nao deve gastar uma requisicao.
//
// SO VAI O QUE MUDOU. Antes o lote inteiro ia quando algo mudava, para o caso
// de o mapa dizer "visto" por um destino (Trakt) e o outro (Simkl) nao saber.
// Mas o /sync/history do Trakt sem watched_at CRIA UM PLAY NOVO "DE AGORA" por
// episodio: "Ate aqui" em T2E5 re-postava a T1 inteira (Silo, 08/10, 15 em vez
// de 1). Agora vistoep_aplicar devolve so os episodios cujo estado mudou; um
// de estado DESCONHECIDO (mapa vazio, sem Trakt lido) conta como mudou, que e o
// caso em que o remoto ainda precisa do reparo. Pedidos em lotes por destino,
// nunca por episodio. Desmarcar idem: so sai quem estava visto. Nada mudou: nada sai.
static const char *nomeModo(int modo) {
  return modo == VM_ESTE ? "este" : modo == VM_ATE ? "ate aqui" :
         modo == VM_DAQUI ? "daqui em diante" : "temporada";
}
// Weak: a few tests link this file with a stand-in for the map.
extern __attribute__((weak)) int vistoep_so_simkl(const char *imdb, int temporada, int episodio);
static int eSoSimkl(const char *imdb, VistoPar p) {
  return vistoep_so_simkl && vistoep_so_simkl(imdb, p.temporada, p.episodio);
}
// A ESCRITA DE UM LOTE, so pela IDENTIDADE (id + tipo copiados por quem pede):
// vistoep, o fechamento da retomada (prog), a reassistida e o envio aos
// destinos. Nenhum slot do catalogo e lido aqui: o catalogo pode ser
// republicado pelo fio da descoberta a qualquer momento. `dica` (indice, -1 =
// nenhum) so serve ao envio do Trakt, que confere o par (indice, id) SOB a
// trava do catalogo (cat_episodio_tvdb): ocupante trocado = sem tvdb, nunca
// outro titulo. O video_id do episodio vem por id (cat_id_stream_por_id).
static int gravarLote(const char *imdb, const char *tipo, int dica, VistoPar *lote, int n, int visto,
                      const char *modo, int t, int e) {
  VistoPar envio[VM_LOTE], todos[VM_LOTE];
  unsigned char tem[VM_LOTE] = {0};   // the episode is on Simkl, and nowhere else
  int mudou, ja = 0, nSo = 0;
  if (!imdb || !imdb[0] || n < 1) return 0;
  // Faixa grande: so o que falta mudar, para o proximo gesto poder avancar.
  if (n > VISTONAO_MAX) {
    int k = 0;
    for (int i = 0; i < n && k < VISTONAO_MAX; i++)
      if (vistoep_estado(imdb, lote[i].temporada, lote[i].episodio) != visto ||
          (visto && eSoSimkl(imdb, lote[i])))
        lote[k++] = lote[i];
    n = k;
  }
  if (n < 1) return 0;
  // Watched on Simkl alone: already marked here, but the other services still
  // need it. Simkl itself does not. Asked before the gesture makes it everyone's.
  if (visto && !rewatch_ativa(imdb))
    for (int i = 0; i < n; i++) nSo += tem[i] = (unsigned char)eSoSimkl(imdb, lote[i]);
  mudou = vistoep_aplicar(imdb, lote, n, visto, envio, &ja);
  prog_adiar_marcou(imdb, "series");   // marcar nao desfaz o "Adiar por 7 dias"
  // #698: marked watched ends the resume, even if the map already said watched.
  // Complete the row like the player does: deleting it lets an old cloud row return.
  if (visto) {
    int fechou = 0;
    for (int i = 0; i < n; i++) {
      ProgRegistro pr;
      char chave[192];
      char videoId[64] = "";
      prog_chave(chave, sizeof chave, imdb, lote[i].temporada, lote[i].episodio);
      if (prog_por_chave(chave, &pr) && pr.posSeg < pr.durSeg) {
        cat_id_stream_por_id(imdb, lote[i].temporada, lote[i].episodio, videoId, sizeof videoId);
        if (prog_gravar_local_video(imdb,
                                    lote[i].temporada, lote[i].episodio,
                                    pr.durSeg, pr.durSeg, -1,
                                    videoId[0] ? videoId : NULL)) fechou = 1;
      }
    }
    if (fechou) { sync_sujar_progresso(); desc_refazer_continuar(); }
  }
  if (visto && rewatch_ativa(imdb)) {
    memcpy(envio,lote,sizeof lote[0]*(size_t)n);
    mudou=n;
    for (int i=0;i<n;i++) rewatch_registrar(imdb,lote[i].temporada,lote[i].episodio);
    sync_sujar_progresso();
    desc_refazer_continuar();
  }
  printf("[visto] menu: %s %s %s S%dE%d: %d enviados, %d ja estavam\n",
         modo, visto ? "marcar" : "desmarcar", imdb, t, e, mudou, ja);
  if (nSo) printf("[visto] menu: %d only on Simkl, sent to the other services\n", nSo);
  fflush(stdout);
  if (!mudou && !nSo) return 0;
  if (visto && mudou) {
    printf("[visto] marcado por episodios-manual pos=0 dur=0 assistido=0s id=%s n=%d\n", imdb, mudou); fflush(stdout);
    if (diariofontes_marcar_manual) {
      const char *tipoEp = (tipo && tipo[0]) ? tipo : "series";
      CatItem copiaEp;
      int temCopiaEp = cat_copiar_por_id(imdb, tipoEp, &copiaEp);
      int anoEp = (temCopiaEp && diariofontes_ano) ? diariofontes_ano(copiaEp.meta) : 0;
      for (int i = 0; i < mudou; i++) {
        diariofontes_marcar_manual(imdb, tipoEp,
                                   envio[i].temporada, envio[i].episodio,
                                   temCopiaEp ? copiaEp.titulo : "", anoEp,
                                   temCopiaEp ? copiaEp.poster : "");
      }
    }
  }
  // One gesture, in the batch's order, whoever each episode still has to reach.
  int total = 0;
  for (int i = 0, k = 0; nSo && i < n; i++) {
    // What changed goes to all: Simkl's mark can have left between the two looks.
    int novo = k < mudou && envio[k].temporada == lote[i].temporada && envio[k].episodio == lote[i].episodio;
    if (!tem[i] && !novo) continue;
    k += novo;
    todos[total] = lote[i]; tem[total++] = !novo;
  }
  for (int i = 0; i < (nSo ? total : mudou); i += SMK_LOTE_MAX) {
    int qtd = (nSo ? total : mudou) - i;
    if (qtd > SMK_LOTE_MAX) qtd = SMK_LOTE_MAX;
    if (nSo) visto_episodios_item_simkl(dica, imdb, tipo && tipo[0] ? tipo : "series",
                                        todos + i, tem + i, qtd, visto, visto_destinos());
    else visto_episodios_item(dica, imdb, tipo && tipo[0] ? tipo : "series",
                         envio + i, qtd, visto, visto_destinos());
  }
  return nSo ? total : mudou;
}
static int aplicarVisto(int modo, int visto) {
  CatItem copia;
  VistoPar lote[VM_LOTE];
  int n;
  // O titulo do menu e a faixa COPIADOS juntos e conferidos pelo id guardado na
  // abertura; dali em diante a escrita so usa a copia.
  revalidar();
  // A TEMPORADA DO EPISODIO (vmT), e nao a da aba selecionada. Sao a mesma
  // coisa dentro da folha, e fora dela nao ha aba nenhuma. Titulo e faixa do
  // MESMO instantaneo, conferido pelo id E tipo da abertura (vmId, vmTipo):
  // o mesmo id com outro tipo no slot (filme homonimo) = nada gravado.
  n = montarLoteDe(vmIdx, vmId, vmTipo, modo, vmT, vmE, lote, VM_LOTE, &copia);
  if (n < 1) return 0;
  return gravarLote(copia.imdb, copia.tipo, vmIdx, lote, n, visto, nomeModo(modo), vmT, vmE);
}

// Abre o menu da TEMPORADA `t` (numero, nao indice de aba). O foco nasce em
// "Desmarcar" so quando a temporada inteira ja esta vista: e o unico caso em
// que marcar nao mudaria nada.
static void menuAbrirTemporada(int idx, const char *idEsp, int t, int so) {
  CatItem cp;
  VistoPar lote[VM_LOTE];
  int n, i, vistos = 0;
  if (!cat_copiar_item(idx, &cp) || !cp.imdb[0] || t < 0) return;
  vmAberto = 0;
  menuAbrir(idx, idEsp, NULL, t, 0, cp.titulo, so);
  if (!vmAberto) return;
  vmModoTemp = 1;
  n = montarLoteDe(idx, vmId, vmTipo, VM_TEMP, t, 0, lote, VM_LOTE, NULL);
  for (i = 0; i < n; i++)
    if (vistoep_estado(vmId, lote[i].temporada, lote[i].episodio) == 1) vistos++;
  vmFoco = (n > 0 && vistos == n) ? VT_DESMARCAR : VT_MARCAR;
  montarRotulos();
}

void episodios_abrir(int idx, int t, int e) {
#ifdef NV_TOUCH_UI
  toquerol_limpar(&toqueEp); toquerol_limpar(&toqueEpTemporadas); toqueEpTemporadasOffset = 0;
#endif
  titulo = idx; atualT = t; atualE = e; aberto = 1;
  guardarId(idTitulo, sizeof idTitulo, idx);
  temporada = foco = 0; grupo = 1; pedidoE = 0; scroll = 0; epTroca = (CbTroca)CB_TROCA_PRONTA;
  segFoc = 0.0f;
  vmAberto = 0; vmSegurando = 0; vmConsumir = 0;
  localizarAtual = 1; alvoE = e; semMolaScroll = 1;
  for (int i = 0; i < nTemporadas(); i++) if (numTemporada(i) == t) temporada = i;
  for (int i = 0; i < nLinhas(); i++) if (epLinha(i)->episodio == e) foco = i;
  desc_episodios(titulo, t);
}
int episodios_aberto(void) { return aberto; }
float episodios_anim(void) { return anim; }
int   episodios_foco_linha(void) { return foco; }
float episodios_rolagem(void) { return scroll; }
void episodios_fechar(void) { aberto = 0; sinopse_fechar(); }
int  episodios_titulo(void) { revalidar(); return titulo; }
int episodios_escolheu(int *t, int *e) {
  if (!pedidoE) return 0;
  *t = pedidoT; *e = pedidoE; pedidoE = 0; return 1;
}
// O menu em si, separado de quem o hospeda: a folha chama daqui, e a pagina de
// detalhe chama por episodios_menu_evento(). As duas regras abaixo o menu do
// cartaz aprendeu do jeito dificil (ver ctxmenu.c): repeticao automatica nunca
// e uma segunda escolha, e o OK que ABRIU o menu nao escolhe nada.
// O MENU, DESENHADO ONDE MANDAREM. Dentro da folha ele e centrado sobre a
// COLUNA dela (centrar em NV_TELA_W poria o menu sobre o vazio da esquerda,
// longe do episodio a que se refere); aberto sobre a pagina de detalhe, a
// caixa e a tela inteira. A altura sai do numero de opcoes, que muda com isso.
// PONTEIRO (#99) no menu de visto: opcao sob o cursor ganha o foco (vmFoco,
// o mesmo de cima/baixo), clique e o OK, clique fora fecha o menu.
static void ponteiroVmOpcao(int i, int b) { (void)b; if (i >= 0 && i < vmOpcoes()) { vmFoco = i; epcoment_menu(); } }
static void ponteiroVmFora(int a, int b) { (void)a; (void)b; vmAberto = 0; if (vmSo && !vmModoTemp) extras_comentarios_ep_cancelar(); }

// O MENU DE VISTO (segurar OK) E A ILHA DO MENU DO CARTAZ (ctxmenu.c): o nome
// "T1E4 · nome", embaixo o que o gesto faz ("Marcar como assistido") e as
// acoes nas mesmas linhas de 60. Era um cartao proprio de 800 com a still no
// cabecalho e rodape de teclas (dono, 08/10: "padronizar com o menu de
// contexto"). No player ele fica DENTRO da ilha dos episodios (`area` e o
// retangulo dela, que o desenho ja recorta), logo abaixo do cabecalho; sobre a
// pagina de titulo, ao lado do card do episodio, que a pagina redesenha por
// cima do veu — o mesmo arranjo do cartaz na home.
//
// A CONFIRMACAO mora na linha de apoio do cabecalho, como o estado da escrita
// no menu do cartaz, e as linhas apagam: nao ha mais o que escolher.
#define VM_TOPO_ILHA 104.0f   // do topo da ilha ao modal: o cabecalho (64) + 40
#define VM_BORDA      48.0f   // margem minima da tela, a do menu do cartaz
static float menuAltura(void) { return ctx_menu_altura(vmOpcoes()) + (vmSo && !vmModoTemp ? 30 : 0); }
static float menuLargura(float cabe) { return vmLarg < cabe ? vmLarg : cabe; }

// As molas do menu: a de abertura e a do foco de cada linha. O painel da
// temporada anda na mola da pilula da ilha (movimento.h) — a forma repica um
// pouco, o texto nao —; o menu comum, na das telas, como o do cartaz.
static void menuAtualizar(float dt) {
  int i, red = ajustes_animacoes_reduzidas();
  if (vmTransicao<1) { vmTransicao+=dt/.180f; if (red || anim_politica_reduzida || vmTransicao>1) vmTransicao=1; }
  if (vmMudar && vmTransicao>=.5f) {
    CatEp next=vmPendente; GfxRect anchor=vmAncora; int has=vmTemAncora;
    float phase=vmTransicao, width=vmLarg, opening=vmAnim;
    extras_comentarios_ep_cancelar();
    // O episodio vizinho e do MESMO titulo do menu (id + tipo guardados);
    // o slot com outro titulo fecha o menu em vez de trocar de serie.
    { char id[sizeof vmId], tp[sizeof vmTipo];
      snprintf(id, sizeof id, "%s", vmId); snprintf(tp, sizeof tp, "%s", vmTipo);
      revalidar();
      vmAberto = 0; vmMudar = 0;
      menuAbrir(vmIdx, id, tp, next.temporada, next.episodio, next.nome, 1); }
    vmLarg=width; vmAnim=opening; vmFoco=-1; vmTemAncora=has; vmAncora=anchor;
    vmTroca=1; vmTransicao=phase;
  }
  if (vmAberto && vmSo && !vmModoTemp && !vmTv()) {
    epcoment_atualizar(dt);
    int n = extras_n_comentarios_ep();
    if (!n && extras_comentarios_ep_carregando()) n=-1;
    // Na composicao E-08 da TV nao ha painel lateral de comentarios nem a
    // linha "Comentarios": o painel e um so. A contagem dinamica so remonta
    // as linhas na composicao antiga (desktop / fora da TV).
    if (n != vmComentEstado) {
      if (vmN && vmAcoes[vmN - 1] == VM_COMENT) vmN--;
      if (n != 0) vmAcoes[vmN++] = VM_COMENT;
      if (vmFoco >= vmN) vmFoco = vmN - 1;
      vmComentEstado = n;
      if (n < 0) snprintf(vmComentContagem, sizeof vmComentContagem, "%s", "…");
      else snprintf(vmComentContagem, sizeof vmComentContagem, "%d", n);
      float width=vmLarg; montarRotulos(); vmLarg=width;
    }
  }
  float alvo = vmAberto ? 1.0f : 0.0f;
  // E-08 / movimento reduzido (Fluxo 02, Lote 6): na TV o menu NAO salta para
  // o estado final — entra e sai num fade de 120 ms, como o More.
  if (vmTv() && vmSo && !vmModoTemp) {
    if (red || anim_politica_reduzida) {
      float passo = dt / 0.120f;
      vmAnim += (vmAberto ? passo : -passo);
      if (vmAnim < 0.0f) vmAnim = 0.0f;
      if (vmAnim > 1.0f) vmAnim = 1.0f;
      vmAnimV = 0.0f;
    } else vmAnim = anim_mola(vmAnim, alvo, dt, NV_MOLA_TELA);
  }
  else if (red) { vmAnim = alvo; vmAnimV = 0.0f; }
  else if (vmPainel()) {
    vmAnim = mov_mola_assenta(&vmAnimV, vmAnim, alvo, dt, MOV_PILULA_W, MOV_PILULA_Z);
    if (vmAnim < 0.0f) { vmAnim = 0.0f; vmAnimV = 0.0f; }
  } else vmAnim = anim_mola(vmAnim, alvo, dt, NV_MOLA_TELA);
  for (i = 0; i < VM_N + 4; i++) {
    float f = vmAberto && !vmFeito && i == vmFoco ? 1.0f : 0.0f;
    vmFocoAnim[i] = red ? f : anim_mola(vmFocoAnim[i], f, dt, NV_MOLA_FOCO);
  }
}
static int menuVisivel(void) { return vmAberto || vmAnim > 0.01f; }

// --- A COMPOSICAO E-08 (TV): PAINEL UNICO AO LADO DO CARTAO -----------------
//
// ZdKVs: sem o resumo gigante nem o painel de comentarios — a pagina de
// detalhe ja mostra o episodio atras do veu. O painel de 560 traz o
// cabecalho com a arte do episodio, as linhas agrupadas (SEASON n / THIS
// EPISODE) e o Play em acento. O foco das linhas comuns e o preenchimento
// $glass-row-focus; o Play focado e a pilula de acento com o brilho dela.
#define VMTV_LINHA    56.0f
#define VMTV_GRUPO    40.0f
#define VMTV_PAD      24.0f
#define VMTV_CAB      108.0f
#define VMTV_W        560.0f

static float menuTvAltura(void) {
  float h = 2.0f * VMTV_PAD + VMTV_CAB;
  for (int i = 0; i < vmOpcoes(); i++)
    h += vmEhAcao(vmAcoes[i]) ? VMTV_LINHA + 4.0f : VMTV_GRUPO;
  return h;
}

static void menuTvDesenhar(GfxRect area, float a) {
  int i;
  float mh = menuTvAltura(), MW = VMTV_W;
  GfxRect m = { NV_TELA_W - VM_BORDA - MW, 0, MW, mh };
  (void)area;
  m.y = (NV_TELA_H - mh) * 0.5f;
  if (vmTemAncora) {
    float aoLado = vmAncora.x + vmAncora.w + 24.0f;
    if (aoLado + MW <= NV_TELA_W - VM_BORDA) m.x = aoLado;
    else if (vmAncora.x - 24.0f - MW >= VM_BORDA) m.x = vmAncora.x - 24.0f - MW;
    m.y = vmAncora.y - 40.0f;
    if (m.y + mh > NV_TELA_H - VM_BORDA) m.y = NV_TELA_H - VM_BORDA - mh;
    if (m.y < VM_BORDA) m.y = VM_BORDA;
  }
  if (vmAberto && ponteiro_ativo() && a > .5f) {
    ponteiro_camada();
    if (!vmFeito) ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, ponteiroVmFora, 0, 0);
    ponteiro_alvo(m.x, m.y, m.w, m.h, NULL, NULL, 0, 0);
  }
  vmCaixa = m; vmTemCaixa = 1;
  vmResumo = (GfxRect){0};
  // O veu deixa a orbita respirar atras (E-08): mais claro que o do cartaz.
  // O CARTAO FOCADO FICA POR CIMA DELE (ZdKVs): a pessoa nunca perde de
  // vista qual episodio o menu comanda — o veu e desenhado em quatro faixas
  // em volta da ancora, nunca sobre ela.
  if (vmTemAncora && vmAncora.w > 8.0f) {
    GfxRect c = vmAncora;
    gfx_cor((GfxRect){ 0, 0, NV_TELA_W, c.y }, 0, 0, 0, 0, 0.78f * a);
    gfx_cor((GfxRect){ 0, c.y + c.h, NV_TELA_W, NV_TELA_H - c.y - c.h }, 0, 0, 0, 0, 0.78f * a);
    gfx_cor((GfxRect){ 0, c.y, c.x, c.h }, 0, 0, 0, 0, 0.78f * a);
    gfx_cor((GfxRect){ c.x + c.w, c.y, NV_TELA_W - c.x - c.w, c.h }, 0, 0, 0, 0, 0.78f * a);
  } else gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, 0, 0, 0, 0.78f * a);
  ctx_menu_ilha(m, 32.0f, a);
  float x = m.x + VMTV_PAD, y = m.y + VMTV_PAD, w = m.w - 2.0f * VMTV_PAD;
  // CABECALHO: arte do episodio em retrato do still, titulo forte e meta.
  { GfxRect art = { x, y, 100, 72 };
    GLuint t = vmThumb[0] ? tex_obter_larg(vmThumb, art.w) : 0;
    if (t) {
      gfx_tex_aspect_atual = tex_aspecto(vmThumb);
      gfx_rect(art, t, GFX_CARD, 0, 0, 0, 12.0f / art.h, 0, 0, 0, a);
      gfx_tex_aspect_atual = 0.0f;
    } else gfx_cor(art, 12.0f / art.h, 0.051f, 0.059f, 0.075f, a);   // $glass-tinta
    char tituloEp[200];
    snprintf(tituloEp, sizeof tituloEp, "E%d · %s", vmE, vmNome);
    txt_desenhar_alpha(txt_linha_corta_bruta(txt_papel(NV_TXT_TITLE_SIZE, NV_TXT_TITLE_WEIGHT),
        tituloEp, 243, 242, 239, 255, w - 124.0f), x + 124.0f, y + 8.0f, a);
    char meta[220], temporada[64];
    snprintf(temporada, sizeof temporada, i18n("Temporada %d"), vmT);
    vmJuntarMeta(meta, sizeof meta, temporada, vmEpMeta[0] ? vmEpMeta : NULL, NULL);
    txt_desenhar_alpha(txt_linha_corta_bruta(txt_papel(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT),
        meta, 163, 161, 156, 255, w - 124.0f), x + 124.0f, y + 8.0f + 34.0f, 0.66f * a);
  }
  y += VMTV_CAB;
  if (vmFeito) {
    float tinr, ting, tinb, ti = ajustes_acento_tinta(&tinr, &ting, &tinb);
    int tin = (int)(ti * 255.0f + 0.5f);
    gfx_icone((GfxRect){ x, y + 10.0f, 24.0f, 24.0f }, "aj_check", ti, ti, ti, a);
    txt_desenhar_alpha(txt_linha_corta_bruta(txt_papel(NV_TXT_BODY_L_SIZE, NV_TXT_BODY_L_WEIGHT),
        vmMsg, tin, tin, tin, 255, w - 42.0f), x + 42.0f, y + 8.0f, a);
    return;
  }
  for (i = 0; i < vmOpcoes(); i++) {
    int modo = vmAcoes[i];
    if (!vmEhAcao(modo)) {
      // DIVISOR DE GRUPO: a legenda em caixa alta, sem foco, com a fileira
      // fina de cima como no desenho.
      char caps[160];
      idioma_maiusc_em(ajustes_idioma(), caps, sizeof caps, vmRot[i]);
      if (y > m.y + VMTV_PAD + VMTV_CAB)
        gfx_cor((GfxRect){ x, y - 4.0f, w, 1.0f }, 0, 1, 1, 1, 0.08f * a);
      TxtLinha g = txt_linha_corta_bruta(txt_papel(NV_TXT_MIN_SIZE, NV_TXT_MIN_WEIGHT),
                                         caps, 163, 161, 156, 255, w);
      txt_desenhar_alpha(g, x, y + (VMTV_GRUPO - g.h) * 0.5f, 0.62f * a);
      y += VMTV_GRUPO;
      continue;
    }
    GfxRect r = { x, y, w, VMTV_LINHA };
    if (vmAberto && a > .5f) ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroVmOpcao, NULL, i, 0);
    if (modo == VM_PLAY) {
      // Play em acento com brilho quando focada; em repouso, a mesma pilula
      // apagada em vidro.
      float f = vmFocoAnim[i], cr, cg, cb;
      ajustes_acento(&cr, &cg, &cb);
      unsigned tinta = tintafoco(NV_C_GLASS_FG);
      brilhofoco(r, r.h / 2.0f, 12, NV_BLUR_SURFACE, f * a);
      if (f < 1.0f) ctx_menu_linha(r, vmLin[i].rot, vmLin[i].icone, 0.0f, focoPassoA(0, f) * a, -1.0f);
      if (f > 0.0f) {
        gfx_cor(r, 0.5f, cr, cg, cb, f * a);
        gfx_icone((GfxRect){ r.x + 18.0f, r.y + (r.h - 22.0f) * 0.5f, 22.0f, 22.0f },
                  vmLin[i].icone, GFX_TOK_RGB(tinta), f * a);
        TxtLinha t = linhaTinta(txt_papel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_S_WEIGHT), i18n(vmLin[i].rot), tinta, r.w - 70.0f);
        linhaPintar(t, tinta, r.x + 18.0f + 22.0f + 14.0f, r.y + (r.h - t.h) * 0.5f, f * a);
      }
    } else {
      ctx_menu_linha(r, vmLin[i].rot, vmLin[i].icone, vmFocoAnim[i], a, -1.0f);
    }
    y += VMTV_LINHA + 4.0f;
  }
}

// A ABA DA TEMPORADA SE ABRE EM PAINEL (dono, 08/10): segurar OK numa aba nao
// chama um modal no meio da tela — o PREENCHIMENTO DA PROPRIA ABA (a pilula
// cheia do foco, no realce) cresce para baixo e para o lado, na mesma mola, ate
// virar o painel que guarda as acoes da temporada. Nao e uma superficie nova
// por baixo dela: e a aba aumentando. Ela continua no lugar, de cabecalho (a
// pagina a redesenha por cima, com o mesmo preenchimento), e as linhas acendem
// no fim do caminho, recortadas pelo preenchimento enquanto ele cresce, na
// TINTA DO REALCE (ajustes_acento_tinta): escura sobre o realce claro, clara
// sobre o escuro — a mesma que o rotulo da aba usa.
//
// O resumo "N de M assistidos" NAO entra: a pagina ja o mostra logo acima das
// abas, e repetido ao lado da aba era a mesma frase duas vezes.
//
// CUSTO: um retangulo cheio, duas linhas e uma frase. Sem veu de tela cheia — a
// pagina continua inteira por tras, e o que diz "modal" e o foco ter saido dela.
#define PT_PAD   10.0f    // da borda do painel a aba e as linhas
#define PT_RAIO  30.0f
static GfxRect painelFinal(void) {
  float passo = ctx_menu_passo();
  GfxRect f = { vmAncora.x - PT_PAD, vmAncora.y - PT_PAD, vmLarg,
                PT_PAD + vmAncora.h + PT_PAD + (float)VT_N * passo + PT_PAD - 4.0f };
  if (f.w < vmAncora.w + PT_PAD * 2.0f) f.w = vmAncora.w + PT_PAD * 2.0f;
  if (f.x + f.w > NV_TELA_W - VM_BORDA) f.x = NV_TELA_W - VM_BORDA - f.w;
  if (f.x < VM_BORDA) f.x = VM_BORDA;
  return f;
}
static void painelDesenhar(float a) {
  GfxRect c = vmAncora, f = painelFinal(), r;
  float e = vmAnim, ec = anim_clamp(e, 0.0f, 1.0f), raio, ca, passo = ctx_menu_passo();
  float fr, fg, fb, ti = ajustes_acento_tinta(&fr, &fg, &fb);
  int i, tin = (int)(ti * 255.0f + 0.5f);
  r.x = c.x + (f.x - c.x) * e; r.y = c.y + (f.y - c.y) * e;
  r.w = c.w + (f.w - c.w) * e; r.h = c.h + (f.h - c.h) * e;
  raio = c.h * 0.5f + (PT_RAIO - c.h * 0.5f) * ec;
  if (raio > r.h * 0.5f) raio = r.h * 0.5f;
  ca = anim_clamp((e - 0.6f) / 0.4f, 0.0f, 1.0f) * a;
  if (vmAberto && e > 0.5f && ponteiro_ativo()) {
    ponteiro_camada();
    if (!vmFeito) ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, ponteiroVmFora, 0, 0);
    ponteiro_alvo(f.x, f.y, f.w, f.h, NULL, NULL, 0, 0);
  }
  vmCaixa = f; vmTemCaixa = 1;
  // O PREENCHIMENTO DA ABA EM FOCO, o mesmo de desenhaTemporada (detail.c):
  // pilula cheia de vidro, ou o realce chapado. Opaco desde o primeiro quadro —
  // no comeco ele E a aba.
  { float rr = raio / (r.h > 1.0f ? r.h : 1.0f);
    if (ajustes_vidro()) gfx_vidro_pilula_cheia(r, rr, 1.0f, a);
    else gfx_cor(r, rr, fr, fg, fb, a); }
  if (ca < 0.01f) return;
  gfx_recorte(r.x, r.y, r.w, r.h);
  { float y0 = f.y + PT_PAD + c.h + PT_PAD - (1.0f - ca / (a > 0.01f ? a : 1.0f)) * 14.0f;
    if (vmFeito) {
      // A confirmacao no lugar das linhas: o check e a frase, e o painel fecha.
      // A frase ("12 episódios marcados como assistidos") e mais comprida que
      // um rotulo: quebra em ate duas linhas, no meio da area das duas opcoes.
      float lx = f.x + PT_PAD + 20.0f, tw = f.w - PT_PAD * 2.0f - 20.0f - 24.0f - 18.0f - 20.0f;
      float area = (float)VT_N * passo - 4.0f;
      int duas = (float)txt_largura(TXT_PG_ROTULO, vmMsg) > tw;
      float th = duas ? 60.0f : 30.0f, ty = y0 + (area - th) * 0.5f;
      gfx_icone((GfxRect){ lx, y0 + (area - 24.0f) * 0.5f, 24.0f, 24.0f }, "aj_check", ti, ti, ti, ca);
      txt_bloco_corta(TXT_PG_ROTULO, vmMsg, tin, tin, tin, lx + 24.0f + 18.0f, ty, tw, 30.0f, ca, 2);
    } else for (i = 0; i < VT_N; i++) {
      GfxRect ln = { f.x + PT_PAD, y0 + (float)i * passo, f.w - PT_PAD * 2.0f, passo - 4.0f };
      if (vmAberto && e > 0.5f) ponteiro_alvo(ln.x, ln.y, ln.w, ln.h, ponteiroVmOpcao, NULL, i, 0);
      ctx_menu_linha(ln, vmLin[i].rot, vmLin[i].icone, vmFocoAnim[i], ca, ti);
    } }
  gfx_sem_recorte();
}

static void menuDesenhar(GfxRect area, float a0) {
  float a = a0 * anim_clamp(vmAnim, 0.0f, 1.0f), mh, MW;
  const char *meta;
  GfxRect m;
  vmTemCaixa = 0;
  vmResumo = (GfxRect){0};
  if (!menuVisivel()) return;
  if (vmFeito && SDL_GetTicks() >= vmFeitoAte) { vmAberto = 0; vmFeito = 0; }
  if (vmPainel()) { painelDesenhar(a0); return; }
  if (a < 0.01f) return;
  if (vmSo && !vmModoTemp && vmTv()) { menuTvDesenhar(area, a); return; }
  mh = menuAltura();
  MW = menuLargura(area.w - 40.0f);
  m = (GfxRect){ area.x + (area.w - MW) * 0.5f, area.y + VM_TOPO_ILHA, MW, mh };
  if (vmSo) {
    m.y = (area.h - mh) * 0.5f;
    // AO LADO DO CARD, alinhada ao topo dele, e inteira dentro da tela.
    if (vmTemAncora) {
      m.x = area.w > NV_TELA_W ? vmAncora.x + vmAncora.w + 24.0f : ctx_menu_ao_lado(vmAncora, MW);
      m.y = vmAncora.y;
      if (m.y + mh > area.h - VM_BORDA) m.y = area.h - VM_BORDA - mh;
      if (m.y < VM_BORDA) m.y = VM_BORDA;
      // Entra deslizando 16 px a partir do lado do card, como a do cartaz.
      m.x += (1.0f - a) * (m.x < vmAncora.x ? 16.0f : -16.0f);
    }
  }
  GfxRect comentarios = {0};
  if (vmSo && !vmModoTemp) {
    // Keep panel on the right even when the anchor sits at the screen edge.
    float pw = 676.0f, ph = 624.0f;
    if (pw + MW + 24 > area.w - 2 * VM_BORDA) pw = area.w - 2 * VM_BORDA - MW - 24;
    if (ph > area.h - 2 * VM_BORDA) ph = area.h - 2 * VM_BORDA;
    if (m.x + MW + 24 + pw > area.w - VM_BORDA) m.x = area.w - VM_BORDA - MW - 24 - pw;
    if (m.y + ph > area.h - VM_BORDA) m.y = area.h - VM_BORDA - ph;
    float panelY=vmTemAncora ? vmAncora.y : (area.h-ph)*.5f;
    if (panelY+ph>area.h-VM_BORDA) panelY=area.h-VM_BORDA-ph;
    if (panelY<VM_BORDA) panelY=VM_BORDA;
    comentarios = (GfxRect){m.x + MW + 24, panelY, pw, ph};
  }
  if (vmSo && !vmModoTemp) {
    // One complete still/summary, actions, reviews: stable at either row edge.
    float gap=24, summaryW=420, total=summaryW+gap+MW+gap+676;
    float left=(area.w-total)*.5f;
    float top=fmaxf(VM_BORDA,(area.h-fmaxf(mh,740))*.5f);
    vmResumo=(GfxRect){left,top,summaryW,740};
    m.x=left+summaryW+gap; m.y=top;
    comentarios=(GfxRect){m.x+MW+gap,top,676,624};
    if (vmTemAncora && ajustes_home_layout() == HOME_LAYOUT_DINAMICA) {
      float t = anim_clamp(vmAnim, 0.0f, 1.0f);
      vmResumo.x = vmAncora.x + (vmResumo.x - vmAncora.x) * t;
      vmResumo.y = vmAncora.y + (vmResumo.y - vmAncora.y) * t;
      vmResumo.w = vmAncora.w + (vmResumo.w - vmAncora.w) * t;
      vmResumo.h = vmAncora.h + (vmResumo.h - vmAncora.h) * t;
      m.x = vmAncora.x + vmAncora.w + (m.x - vmAncora.x - vmAncora.w) * t;
      m.y = vmAncora.y + (m.y - vmAncora.y) * t;
      comentarios.x = m.x + MW + gap;
      comentarios.y = m.y;
    }
  }
  if (vmAberto && ponteiro_ativo() && a > .5f) {
    ponteiro_camada();
    if (!vmFeito) ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, ponteiroVmFora, 0, 0);
    ponteiro_alvo(m.x, m.y, m.w, m.h, NULL, NULL, 0, 0);
  }
  vmCaixa = m; vmTemCaixa = 1;
  // Sobre a pagina, o veu do menu do cartaz; dentro da ilha do player (que ja
  // recorta), so o bastante para a lista sair de cena.
  if (vmSo) { ESCALA_INI(); ctx_menu_veu(a); ESCALA_FIM(); }
  else gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, 0, 0, 0, 0.55f * a);
  if (vmFeito) meta = vmMsg;
  else if (vmModoTemp) meta = vmCopia.titulo;
  else if (vmFoco<0) meta = "← / →";
  else if (vmAcoes[vmFoco] == VM_COMENT) meta = extras_comentarios_ep_tmdb() ? "TMDB · reviews da série" : "Comentários do Trakt";
  else if (vmAcoes[vmFoco] == VM_SINOPSE) meta = "Ler sinopse";
  else if (vmAcoes[vmFoco] == VM_NOTA) meta = "Sua nota";
  else meta = vmAcoes[vmFoco] != VM_DAQUI && vmVisto ? "Marcar como assistido" : "Desmarcar como assistido";
  float content=a;
  if (vmSo && !vmModoTemp) {
    float fade=fabsf(2*vmTransicao-1);
    content*=fade*fade*(3-2*fade);
    ctx_menu_ilha(m,24,a);
    if (vmFoco<0) gfx_cor((GfxRect){m.x+14,m.y+14,m.w-28,96},.22f,1,1,1,.12f*content);
    float slide=vmDirecao*8*(1-fade), hx=m.x+34+slide;
    // Two complete title lines; no ellipsis. Reserve their height for every episode.
    if (vmTituloLarg!=m.w) {
      vmTituloLarg=m.w; vmTituloEscala=1;
      while (txt_bloco(TXT_ILHA_NOME,vmCab,243,242,239,0,0,(m.w-68)/vmTituloEscala,28,0,0)>56)
        vmTituloEscala*=.95f;
    }
    gfx_transformar(hx,m.y+26,vmTituloEscala,0,0);
    txt_bloco(TXT_ILHA_NOME,vmCab,243,242,239,hx,m.y+26,(m.w-68)/vmTituloEscala,28,content,2);
    gfx_sem_transformar();
    txt_desenhar_alpha(txt_linha(TXT_ILHA_APOIO,vmFoco<0?meta:i18n(meta),243,242,239,255),hx,m.y+86,plrui_apoio(GFX_TOK_A(NV_C_GLASS_FG_66))*content);
    for (int i=0;i<vmOpcoes();i++) {
      GfxRect line={m.x+14,m.y+123+i*ctx_menu_passo(),m.w-28,60};
      if (vmAberto && !vmFeito && a>.5f) ponteiro_alvo(line.x,line.y,line.w,line.h,ponteiroVmOpcao,NULL,i,0);
      line.x+=slide;
      ctx_menu_linha(line,vmLin[i].rot,vmLin[i].icone,vmFocoAnim[i],content*(vmFeito?.35f:1),1);
    }
  } else ctx_menu_desenhar(m, vmCab, i18n(meta), plrui_apoio(vmFeito ? 0.8f : GFX_TOK_A(NV_C_GLASS_FG_66)), vmLin, vmOpcoes(), vmFocoAnim,
                    vmFeito ? 0.35f : 1.0f, a, vmAberto && !vmFeito ? ponteiroVmOpcao : NULL, NULL);
  if (comentarios.w > 0) {
    if (vmN && vmAcoes[vmN - 1] == VM_COMENT) {
      TxtLinha v = txt_linha(TXT_G18R, vmComentContagem, 180, 181, 187, 255);
      txt_desenhar_alpha(v, m.x + m.w - 34 - v.w, m.y + 123 + (vmN - 1) * ctx_menu_passo() + (60 - v.h) * .5f, content);
    }
    if (vmAberto && ponteiro_ativo()) ponteiro_alvo(comentarios.x, comentarios.y, comentarios.w, comentarios.h, NULL, NULL, 0, 0);
    ctx_menu_ilha(comentarios,24,a);
    epcoment_desenhar(comentarios, content);
  }
}

// A frase da confirmacao, montada quando a acao termina.
static void menuFeito(int n, int visto) {
  vmFeitoN = n; vmFeitoVisto = visto;
  if (n < 1) snprintf(vmMsg, sizeof vmMsg, "%s", i18n("Nada a mudar: já estava assim"));
  else if (visto) snprintf(vmMsg, sizeof vmMsg, n == 1 ? i18n("%d episódio marcado como assistido") : i18n("%d episódios marcados como assistidos"), n);
  else snprintf(vmMsg, sizeof vmMsg, n == 1 ? i18n("%d episódio desmarcado") : i18n("%d episódios desmarcados"), n);
  vmFeito = 1; vmFeitoAte = SDL_GetTicks() + FEITO_MS;
}

static void menuEvento(const SDL_Event *ev) {
  SDL_Keycode ko = ev->key.keysym.sym;
  int ehOk = (ko == SDLK_RETURN || ko == SDLK_KP_ENTER || ko == SDLK_SPACE);
  if (ev->type == SDL_KEYUP && ehOk) { vmConsumir = 0; return; }
  if (ev->type != SDL_KEYDOWN) return;
  if (ehOk && (ev->key.repeat || vmConsumir)) return;
  if (vmSo && !vmModoTemp && !vmFeito) {
    if (!vmTv() && epcoment_evento(ev)) return;
    if (vmFoco<0 && (ko==SDLK_RIGHT || ko==SDLK_LEFT)) {
      if (!ev->key.repeat) vmNavegar(ko==SDLK_RIGHT?1:-1);
      return;
    }
    if (ko == SDLK_RIGHT) {
      if (!vmTv() && epcoment_entrar()) for (int i = 0; i < vmN; i++) if (vmAcoes[i] == VM_COMENT) vmFoco = i;
      return;
    }
    if (ko == SDLK_LEFT) return;
  }
  if (ko == SDLK_UP)   {
    // Sem wrap e pulando os divisores de grupo da E-08. Na TV o cabecalho
    // nao e um alvo (a E-08 nao tem navegacao por cabecalho): para no Play.
    int piso = vmTv() ? 0 : (vmSo && !vmModoTemp ? -1 : 0);
    for (int alvo = vmFoco - 1; alvo >= piso; alvo--)
      if (alvo < 0 || vmFocavel(alvo)) { vmFoco = alvo; break; }
    return;
  }
  if (ko == SDLK_DOWN) {
    for (int alvo = vmFoco + 1; alvo < vmOpcoes(); alvo++)
      if (vmFocavel(alvo)) { vmFoco = alvo; break; }
    return;
  }
  if (vmFeito) { vmAberto = 0; vmFeito = 0; return; }   // qualquer tecla encerra a confirmacao
  if (ehOk) {
    if (vmModoTemp) {
      int v = vmFoco == VT_MARCAR;
      menuFeito(aplicarVisto(VM_TEMP, v), v);
      return;
    }
    if (vmFoco<0) { vmFoco=0; return; }
    int modo = vmAcoes[vmFoco], v = modo == VM_DAQUI ? 0 : vmVisto;
    if (modo == VM_PLAY) {
      // E-08: Play fecha o menu e pede a reproducao do episodio do MENU
      // (vmT/vmE), nao do foco que a pagina tiver — o consumo e em detail.c.
      vmPlayPed = 1; vmAberto = 0;
      if (vmSo && !vmModoTemp) extras_comentarios_ep_cancelar();
      return;
    }
    if (!vmEhAcao(modo)) return;   // divisor de grupo: OK nao faz nada
    if (modo == VM_COMENT) { epcoment_entrar(); return; }
    if (modo == VM_NOTA) {
      // A obra e o episodio da ABERTURA (copia vinculada a vmId/vmTipo/vmT/vmE);
      // copia que nao e mais a do menu = nada (cancela), nunca o slot relido.
      if (!strcmp(vmCopia.imdb, vmId) && !strcmp(vmCopia.tipo, vmTipo) && vmT >= 0 && vmE > 0)
        reacao_episodio_abrir(&vmCopia, vmT, vmE);
      else {
        printf("[episodios] nota: copia %s/%s nao e a do menu %s/%s T%dE%d; cancelada\n",
               vmCopia.imdb, vmCopia.tipo, vmId, vmTipo, vmT, vmE);
        fflush(stdout);
      }
      vmAberto = 0; return;
    }
    if (modo == VM_FONTES) { vmFontesPed = 1; vmAberto = 0; return; }
    if (modo == VM_SINOPSE) { sinopse_abrir(vmNome, vmSinopse); vmAberto = 0; return; }
    menuFeito(aplicarVisto(modo, v), v);
    return;
  }
  vmAberto = 0;
  if (vmSo && !vmModoTemp) extras_comentarios_ep_cancelar(); // Back cancels pending pages.
}

static int epTv(void);
void episodios_evento(const SDL_Event *ev) {
#ifdef NV_TOUCH_UI
  if (toquerol_navegacao(ev)) { toquerol_limpar(&toqueEp); toquerol_limpar(&toqueEpTemporadas); }
#endif
  if (!aberto) return;
  revalidar();
  if (sinopse_aberta()) { sinopse_evento(ev); return; }
  { SDL_Keycode ko = ev->key.keysym.sym;
    int ehOk = (ko == SDLK_RETURN || ko == SDLK_KP_ENTER || ko == SDLK_SPACE);

    // O MENU COME A TECLA ENQUANTO ESTA NO AR. Mesma regra do menu do cartaz:
    // ele e a coisa mais recente na tela e e para ela que a pessoa esta
    // olhando.
    if (vmAberto) { menuEvento(ev); return; }

    // PRESSAO LONGA NA ABA DA TEMPORADA (issue #108): abre o menu da temporada.
    // O toque curto continua descendo para a lista, e passou para o KEYUP pelo
    // mesmo motivo da linha de episodio abaixo — so o soltar conhece a duracao.
    if (ehOk && grupo == 0) {
      if (ev->type == SDL_KEYDOWN && !ev->key.repeat) {
        vmSegurando = 1; vmDesde = SDL_GetTicks(); return;
      }
      if (ev->type == SDL_KEYUP) {
        int foiAqui = vmSegurando;
        Uint32 dur = ponteiro_ok_longo() ? NV_HOLD_MS : (foiAqui ? SDL_GetTicks() - vmDesde : 0);
        vmSegurando = 0;
        if (!foiAqui) return;
        if (dur >= NV_HOLD_MS) { menuAbrirTemporada(titulo, idTitulo, numTemporada(temporada), 0); return; }
        grupo = 1;
        if (!nLinhas()) desc_episodios(titulo, numTemporada(temporada));
        return;
      }
    }
    // PRESSAO LONGA SOBRE UMA LINHA DE EPISODIO. So no grupo da lista: em cima
    // do cabecalho nao ha episodio para marcar.
    if (ehOk && grupo == 1) {
      if (ev->type == SDL_KEYDOWN && !ev->key.repeat) {
        vmSegurando = 1; vmDesde = SDL_GetTicks(); return;
      }
      if (ev->type == SDL_KEYUP) {
        // A GUARDA OLHA SE FOI PRESSIONADO AQUI, e nao a duracao. Soltar sem
        // ter pressionado nesta camada nao e clique — a de cima pode ter
        // fechado no KEYDOWN e o KEYUP vazar para ca; e a mesma guarda que
        // home.c, detail.c e ctxmenu.c ja tem, pelo mesmo defeito.
        //
        // TESTAR `dur != 0` NO LUGAR DISSO ENGOLE O TOQUE RAPIDO: descida e
        // subida no mesmo milissegundo dao dur=0, que e legitimo. Foi assim na
        // primeira versao, e tests/player.sh pegou na primeira rodada.
        int foiAqui = vmSegurando;
        Uint32 dur = ponteiro_ok_longo() ? NV_HOLD_MS : (foiAqui ? SDL_GetTicks() - vmDesde : 0);
        vmSegurando = 0;
        if (!foiAqui) return;
        if (dur >= NV_HOLD_MS) {
          const CatEp *e2 = epLinha(foco);
          if (e2) menuAbrir(titulo, idTitulo, NULL, e2->temporada, e2->episodio, e2->nome, 0);
          return;
        }
        // TOQUE CURTO ABRE O EPISODIO, e a acao acontece AQUI e nao no ramo
        // antigo la embaixo: o KEYUP e o unico momento que conhece a DURACAO, e
        // e ela que separa abrir de segurar. Deixar isso para o KEYDOWN faria a
        // pressao longa nunca existir, porque o episodio ja teria aberto.
        { const CatEp *e2 = epLinha(foco);
          if (e2) {
            if (e2->temporada != atualT || e2->episodio != atualE) {
              pedidoT = e2->temporada; pedidoE = e2->episodio;
            }
            aberto = 0;
          } }
        return;
      }
    }
    if (ev->type == SDL_KEYUP) { vmSegurando = 0; return; }
  }
  if (ev->type != SDL_KEYDOWN) return;
  SDL_Keycode k = ev->key.keysym.sym;
  // O OK JA FOI DECIDIDO NO KEYUP acima (e o unico jeito de conhecer a
  // DURACAO). Deixar o KEYDOWN cair no ramo antigo abriria o episodio antes de
  // a pressao longa poder existir.
  if ((k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) && grupo >= 0)
    return;
  if(k==SDLK_r) { desc_episodios(titulo,numTemporada(temporada)); return; }
  if (nv_tecla_voltar(ev)) {
    if (!ev->key.repeat) aberto = 0;
    return;
  }
  int nt = nTemporadas(), n = nLinhas();
  if (k == SDLK_UP) { if (grupo == 1 && foco > 0) foco--; else grupo--; }
  if (k == SDLK_DOWN) { if (grupo < 1) grupo++; else if (foco < n - 1) foco++; }
  if (grupo < -1) grupo = -1;
  if (grupo < 0 && epTv()) grupo = 0;   // a folha nova nao tem o disco de fechar
  // ESQUERDA/DIREITA TROCAM DE TEMPORADA TAMBEM COM O FOCO NUM EPISODIO (dono,
  // 03/10): a lista e vertical, entao os lados nao tem outro uso ali. O foco
  // continua na lista (no primeiro episodio da temporada nova); nas pontas
  // (primeira/ultima temporada) nada acontece.
  if (grupo >= 0 && (k == SDLK_LEFT || k == SDLK_RIGHT)) {
    int nova = temporada + (k == SDLK_RIGHT ? 1 : -1);
    if (nova >= 0 && nova < nt) {
      epTrocaPara(nova); foco = 0; scroll = 0;
      // TROCAR DE ABA E UM PEDIDO EXPLICITO de recomecar a lista: aqui o topo
      // e o lugar certo, e o alvo passa a ser o primeiro episodio da temporada
      // nova (o sincronizador em episodios_atualizar o escreve no proximo
      // quadro, quando a lista ja e a dela).
      localizarAtual = 0; semMolaScroll = 1;
      desc_episodios(titulo, numTemporada(temporada));
    }
  }
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
    if (grupo == -1) aberto = 0;
    else if (grupo == 0) {
      grupo = 1;
      if (!n) desc_episodios(titulo,numTemporada(temporada));
    }
    else {
      const CatEp *ep = epLinha(foco);
      if (ep) {
        if (ep->temporada != atualT || ep->episodio != atualE) {
          pedidoT = ep->temporada; pedidoE = ep->episodio;
        }
        aberto = 0;
      }
    }
  }
}
void episodios_atualizar(float dt) {
  anim = anim_mola(anim, aberto ? 1 : 0, dt, NV_MOLA_TELA);
  if (!vmSo) menuAtualizar(dt);   // o menu sobre a pagina anda em episodios_menu_atualizar
  if(!aberto && anim<.005f) return;
  revalidar();
  desc_episodios_pendente();
  int n = nLinhas();
  // A LISTA SUMIU: NAO E "VOLTE PARA O COMECO", E "ESPERE" — issue #102.
  // Rearma a localizacao em vez de deixar o clamp abaixo zerar o foco; quem
  // sabe onde a pessoa estava e alvoE, e ele nao depende da lista.
  if (!n) localizarAtual = 1;
  else if (localizarAtual) {
    for (int i = 0; i < n; i++) {
      const CatEp *l = epLinha(i);
      if (l && l->episodio == alvoE) { foco = i; break; }
    }
    // SEM MOLA no quadro em que a linha e encontrada: a lista chegou depois da
    // folha abrir, e animar daqui e o salto que o relato descreve.
    // A PRIMEIRA LINHA E A ANTERIOR A QUE TOCA (mockup do Glass UI): a pessoa
    // ve de onde veio e o que vem, e o foco fica na segunda linha.
    localizarAtual = 0; semMolaScroll = 1;
#ifdef NV_TOUCH_UI
    if (!toquerol_livre(&toqueEp))
#endif
    scroll = foco > 0 ? (float)(foco - 1) * EP_ROW : 0.0f;
  }
  if (foco >= n) foco = n > 0 ? n - 1 : 0;
  // O ALVO SEGUE O FOCO enquanto a lista existe — e assim que andar com o
  // direcional (ou trocar de aba) atualiza o que sera reencontrado depois.
  if (n) { const CatEp *l = epLinha(foco); if (l) alvoE = l->episodio; }
  float area = EP_VIS * EP_ROW;
  float max = n * EP_ROW - area;
  float alvo = scroll;
  if(foco*EP_ROW<scroll) alvo=foco*EP_ROW;
  if((foco+1)*EP_ROW>scroll+area) alvo=(foco+1)*EP_ROW-area;
  if (alvo > max) alvo = max;
  if (alvo < 0) alvo = 0;
  #ifdef NV_TOUCH_UI
  if (toquerol_livre(&toqueEp)) { scroll = toquerol_clamp(scroll, 0.0f, max > 0 ? max : 0); velScroll = 0.0f; }
  else
  #endif
  if (semMolaScroll) { scroll = alvo; velScroll = 0.0f; }
  else scroll = anim_mola2(&velScroll, scroll, alvo, dt, NV_MOLA2_SCROLL);
  semMolaScroll = 0;
  segFoc = anim_politica_reduzida ? (grupo == 0 ? 1.0f : 0.0f) : anim_mola(segFoc, grupo == 0 ? 1.0f : 0.0f, dt, NV_MOLA_FOCO);
  cbTrocaPasso(&epTroca, dt);
}
// PONTEIRO (#99) na folha: linha e "Fechar" focam como as setas; a aba de
// temporada troca so no CLIQUE (trocar ao passar por cima recarregaria a lista
// debaixo da mao). Clicar fora do painel fecha.
static void ponteiroEpLinha(int i, int b) { (void)b; if (i >= 0 && i < nLinhas()) { grupo = 1; foco = i; } }
static void ponteiroEpFechar(int a, int b) { (void)a; (void)b; grupo = -1; }
static void ponteiroEpFora(int a, int b) { (void)a; (void)b; aberto = 0; }
static void ponteiroEpTemporada(int i, int b) {
  (void)b;
  if (i < 0 || i >= nTemporadas()) return;
  grupo = 0;
  if (i == temporada) return;
  epTrocaPara(i); foco = 0; scroll = 0;
#ifdef NV_TOUCH_UI
  toquerol_limpar(&toqueEp);
#endif
  localizarAtual = 0; semMolaScroll = 1;
  desc_episodios(titulo, numTemporada(temporada));
}

// O CORPO DA ILHA: o mesmo desenho que a folha tinha — material, foco e
// segmentado de plrui.h, sem contorno —, agora dentro do retangulo que a ilha
// da. O que esta tocando leva o equalizador no acento; so a linha focada abre
// a sinopse.
static void equalizador(float x, float yb, float a) {
  float ar, ag, ab;
  static const float H[3] = { 6.0f, 12.0f, 8.0f };
  int i;
  ajustes_acento(&ar, &ag, &ab);
  for (i = 0; i < 3; i++) gfx_cor((GfxRect){ x + i * 5.0f, yb - H[i], 3.0f, H[i] }, 0.0f, ar, ag, ab, a);
}

static float alturaLista(void) {
  int n = nLinhas(), v = n < EP_VIS ? n : EP_VIS;
  return v > 0 ? v * EP_ROW : EP_VAZIO;
}
static float alturaCorpo(void) {
  float h = EP_PAD_Y + EP_TIT_H + 14.0f + EP_SEG_H + 14.0f + alturaLista() + 14.0f + EP_PE_H + EP_PAD_Y;
  // Com o menu de visto aberto a ilha tem de caber o modal inteiro.
  if (vmAberto && !vmSo) {
    float m = VM_TOPO_ILHA - 64.0f + menuAltura() + 40.0f;
    if (m > h) h = m;
  }
  return h;
}

static void linhaEp(int i, const CatItem *ci, float lx, float lw, float y, float topo, float base,
                    int ptr, float a) {
  const CatEp *ep = epLinha(i);
  // A linha em foco acende e a anterior apaga, cada uma no seu lugar.
  float selF = foco_vivo(&epTroca, ep ? ep->temporada * 1000 + ep->episodio : -1, aberto && grupo == 1 && i == foco);
  int sel = selF > 0.5f;
  PLRUI_SOBRE_FOCO(sel);
  int vid = ajustes_vidro();
  GfxRect row = { lx, y, lw, EP_ROW - 4.0f };
  // A LISTA SOME NA BASE (mask-image do mockup): as linhas que entram no
  // rodape apagam nos ultimos 70 px em vez de cortar seco.
  float fade = anim_clamp((base - (y + 30.0f)) / 70.0f, 0.0f, 1.0f), ra = a * fade;
  if (!ep) return;
  if (ptr) {
    float t = y < topo ? topo : y;
    float b = y + row.h > base ? base : y + row.h;
    if (b > t) ponteiro_alvo(row.x, t, row.w, b - t, ponteiroEpLinha, NULL, i, 0);
  }
  if (selF > 0.005f) plrui_foco_lista_f(row, 22.0f, ra * selF, selF);
  const char *arte = ep->thumb[0] ? ep->thumb : (ci ? ci->backdrop : "");
  GLuint tex = tex_obter_larg(arte, 240);
  // Still que nao existe (nem metahub nem TMDB): o fundo da serie.
  if (!tex && ep->thumb[0] && tex_falhou(ep->thumb) && ci) {
    const char *res = ci->backdrop[0] ? ci->backdrop : ci->poster;
    GLuint t3 = res[0] ? tex_obter_larg(res, 240) : 0;
    if (t3) { arte = res; tex = t3; }
  }
  GfxRect tr = { lx + 12.0f, y + 10.0f, 240.0f, 135.0f };
  int atual = ep->temporada == atualT && ep->episodio == atualE;
  int visto = ci ? vistoep_estado(ci->imdb, ep->temporada, ep->episodio) : -1;
  int travQuem[8], travN = 0;
  int travado = ci && ci->imdb[0] &&
    travaui_segura(ci->imdb, titulo, ep->temporada, ep->episodio, travQuem, &travN);
  if (vid) gfx_cor(tr, 16.0f / 135.0f, 1, 1, 1, 0.06f * ra);
  else gfx_cor(tr, 16.0f / 135.0f, 0.125f, 0.129f, 0.153f, ra);
  // TRAVA DE SERIE: nunca mostra still nitida, titulo nem sinopse quando travado.
  if (tex && travado) {
    GLuint tb = gfx_desfocado(tex, arte);
    tex = tb ? tb : 0;
  } else if (tex && ajustes_desfocar_nao_assistidos() && !atual && visto != 1) {
    tex = gfx_desfocado(tex, arte);
  }
  if (tex) { gfx_tex_aspect_atual = tex_aspecto(arte); gfx_rect(tr, tex, GFX_CARD, 0, 0, 0, 16.0f / 135.0f, 0, 0, 0, ra); gfx_tex_aspect_atual = 0; }
  // O PROGRESSO NA STILL: o ponto salvo deste episodio, branco; no que esta
  // tocando, no acento.
  if (!travado) {
    char chave[96]; ProgRegistro pr;
    if (ci && visto != 1) {
      prog_chave(chave, sizeof chave, ci->imdb, ep->temporada, ep->episodio);
      if (prog_por_chave(chave, &pr) && pr.durSeg > 1.0 && pr.posSeg > 1.0) {
        float f = (float)(pr.posSeg / pr.durSeg), ar, ag, ab;
        if (f > 1.0f) f = 1.0f;
        if (atual) ajustes_acento(&ar, &ag, &ab); else ar = ag = ab = 1.0f;
        plrui_trilho((GfxRect){ tr.x + 10.0f, tr.y + tr.h - 14.0f, tr.w - 20.0f, 4.0f }, f, ar, ag, ab, ra);
      } } }
  if (travado) {
    gfx_cor(tr, 16.0f / 135.0f, 0.04f, 0.045f, 0.06f, 0.52f * ra);
    float dc = 44.0f;
    GfxRect d = { tr.x + (tr.w - dc) * 0.5f, tr.y + (tr.h - dc) * 0.5f, dc, dc };
    if (vid) gfx_vidro_chip(d, 0.5f, 0.78f, ra);
    else gfx_cor(d, 0.5f, 0.082f, 0.086f, 0.102f, 0.92f * ra);
    gfx_icone((GfxRect){ d.x + 12.0f, d.y + 12.0f, 20.0f, 20.0f }, "aj_lock", 1, 1, 1, 0.92f * ra);
  } else if (visto == 1) {
    // O ASSISTIDO e um disco com o check sobre a still.
    GfxRect d = { tr.x + tr.w - 44.0f, tr.y + 10.0f, 34.0f, 34.0f };
    if (vid) gfx_vidro_chip(d, 0.5f, 0.78f, ra);
    else gfx_cor(d, 0.5f, 0.082f, 0.086f, 0.102f, ra);
    gfx_icone((GfxRect){ d.x + 8.0f, d.y + 8.0f, 18.0f, 18.0f }, "pl_check", 1, 1, 1, ra);
  }
  { float tx = tr.x + tr.w + 20.0f, w = row.x + row.w - 16.0f - tx, ty = y + 14.0f;
    char num[48], estado[96], dur[32];
    snprintf(num, sizeof num, i18n("Episódio %d"), ep->episodio);
    plrui_kicker(num, tx, ty, 243, 242, 239, ra * (gfx_sobre_claro ? 0.74f : 0.42f));
    ty += 22.0f;
    if (travado) {
      travaui_esperando(travQuem, travN, estado, sizeof estado);
      { TxtLinha l = txt_linha_corta(TXT_ILHA_NOME, estado[0] ? estado : num, 243, 242, 239, 255, w);
        txt_desenhar_alpha(l, tx, ty, ra * (.88f + .12f * selF)); }
    } else {
      { TxtLinha l = txt_linha_corta(TXT_ILHA_NOME, ep->nome[0] ? ep->nome : num, 243, 242, 239, 255, w);
        txt_desenhar_alpha(l, tx, ty, ra * (.88f + .12f * selF)); ty += (float)l.h + 6.0f; }
      desc_duracao_txt(ep->duracao, dur, sizeof dur);   // "45 min" -> forma do idioma da UI
      if (atual) {
        float ar, ag, ab;
        ajustes_acento(&ar, &ag, &ab);
        equalizador(tx, ty + 15.0f, ra);
        plrui_kicker("Reproduzindo agora", tx + 22.0f, ty + 1.0f, (int)(ar * 255), (int)(ag * 255), (int)(ab * 255), ra);
      } else {
        if (visto == 1) snprintf(estado, sizeof estado, "%s%s%s", i18n("Assistido"), dur[0] ? " \xc2\xb7 " : "", dur);
        else snprintf(estado, sizeof estado, "%s%s%s", ep->data, ep->data[0] && dur[0] ? " \xc2\xb7 " : "", dur);
        txt_desenhar_alpha(txt_linha_corta(TXT_ILHA_APOIO, estado, 243, 242, 239, gfx_sobre_claro ? 200 : 128, w), tx, ty, ra);
      }
      ty += 20.0f + 8.0f;
      if (selF > 0.02f && ep->sinopse[0])
        sinopse_bloco_corta(TXT_ILHA_APOIO, ep->sinopse, 243, 242, 239, tx, ty, w, 23.0f, ra * (gfx_sobre_claro ? 0.78f : 0.5f) * selF, 2);
    }
  }
}

#ifdef NV_TOUCH_UI
static int toqueEpRolar(const PonteiroRolagem *e) {
  int r;
  if (!aberto || vmAberto) return 0;
  r = toquerol_evento(e->eixoY ? &toqueEp : &toqueEpTemporadas, e);
  if (r) { if (e->eixoY) velScroll = 0.0f; vmSegurando = 0; }
  return r;
}
static float toqueEpTemporada(int i, int desenhar, float x, float y, float a) {
  char nome[40], numero[16];
  const char *rot[1] = {nome};
  int t = numTemporada(i), n = 0, cont[1], sel = i == temporada, foc = sel && grupo == 0;
  float sw;
  for (int k = 0; k < cat_n_episodios(titulo); k++) {
    const CatEp *e = cat_episodio(titulo, k);
    if (e && e->temporada == t) n++;
  }
  cont[0] = n > 0 ? n : -1;
  snprintf(nome, sizeof nome, i18n("Temporada %d"), t);
  sw = plrui_seg(rot, cont, 1, -1, 0, -1, 0, a);
  if (desenhar) {
    int cor = foc ? plrui_tinta() : 243;
    TxtLinha lt = txt_linha(TXT_ILHA_SEG, nome, cor, cor, cor, foc || sel ? 255 : 140);
    GfxRect r = {x + 5, y + 5, sw - 10, 44};
    /* plrui_seg reserves negative x for measurement; draw the moving pill
     * explicitly so a partly visible pill also renders left of the origin. */
    gfx_cor((GfxRect){x, y, sw, 54}, .5f, .114f, .118f, .137f, a);
    if (foc) plrui_pilula_foco(r, a);
    else if (sel) gfx_cor(r, .5f, .204f, .212f, .243f, a);
    txt_desenhar_alpha(lt, x + 25, y + 5 + (44 - lt.h) * .5f, a);
    if (n > 0) {
      TxtLinha ln;
      snprintf(numero, sizeof numero, "%d", n);
      ln = txt_linha(TXT_ILHA_NUM, numero, cor, cor, cor, foc ? 150 : 89);
      txt_desenhar_alpha(ln, x + 25 + lt.w + 9, y + 5 + (44 - lt.h) * .5f + lt.h - ln.h - 1, a);
    }
  }
  return sw;
}
#endif
static void corpoIlha(GfxRect c, float a, void *u) {
  const CatItem *ci;
  GfxRect ilha = { c.x, c.y - 64.0f, c.w, c.h + 64.0f };
  float x0 = c.x + EP_PAD_X, w = c.w - EP_PAD_X * 2.0f, y = c.y + EP_PAD_Y, topo, base;
  int ptr, n, i;
  (void)u;
  revalidar();
  ci = cat_item(titulo);
  ptr = aberto && a > .5f && !vmAberto && ponteiro_ativo();
  plrilha_rect(&ilha);
  if (ptr) {
    ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, ponteiroEpFora, 0, 0);
    ponteiro_alvo(ilha.x, ilha.y, ilha.w, ilha.h, NULL, NULL, 0, 0);
  }
  // CABECALHO: kicker com a serie, "Episodios"; o fechar e um disco (grupo -1).
  txt_desenhar_alpha(txt_linha(TXT_ILHA_PERGUNTA, "Episódios", 243, 242, 239, 255), x0 + 10.0f, y, a);
  { GfxRect d = { x0 + w - 10.0f - 56.0f, y - 7.0f, 56.0f, 56.0f };
    int f = grupo == -1;
    float k = f ? plrui_tinta() / 255.0f : 0.85f;
    if (f) plrui_pilula_foco(d, a); else plrui_botao_repouso(d, a);
    gfx_icone((GfxRect){ d.x + 16.0f, d.y + 16.0f, 24.0f, 24.0f }, "pl_x", k, k, k, a);
    if (ptr) ponteiro_alvo(d.x, d.y, d.w, d.h, ponteiroEpFechar, NULL, 0, 0); }
  y += EP_TIT_H + 14.0f;
  // TEMPORADAS no segmentado, com a contagem de episodios das que a lista ja
  // tem; uma janela que cabe na ilha, comecando antes da selecionada.
#ifdef NV_TOUCH_UI
  if (telefoneui_ativo()) {
    float total = 0, selecionada = 0, vista = w - 20.0f, sx = x0 + 10;
    GfxRect regiao = {sx, y, vista, EP_SEG_H};
    for (i = 0; i < nTemporadas(); i++) {
      if (i == temporada) selecionada = total;
      total += toqueEpTemporada(i, 0, 0, 0, a) + 4;
    }
    if (!toquerol_livre(&toqueEpTemporadas)) toqueEpTemporadasOffset = fminf(selecionada, fmaxf(0, total - vista));
    toquerol_vincular(&toqueEpTemporadas, regiao, gfx_escala(), 0, total - vista, 0, &toqueEpTemporadasOffset);
    gfx_recorte(sx, y, vista, EP_SEG_H);
    sx -= toqueEpTemporadasOffset;
    for (i = 0; i < nTemporadas(); i++) {
      float sw, l, d;
      sw = toqueEpTemporada(i, 1, sx, y, a);
      l = fmaxf(sx, regiao.x); d = fminf(sx + sw, regiao.x + regiao.w);
      if (ptr && d > l) {
        ponteiro_alvo(l, y + 5, d - l, 44, NULL, ponteiroEpTemporada, i, 0);
        ponteiro_alvo_segurar(ponteiroEpTemporada);
      }
      sx += sw + 4;
    }
    gfx_recorte(ilha.x, ilha.y, ilha.w, ilha.h);
  } else
#endif
    { const char *rot[8];
    char nomes[8][40], nums[8][16];
    int ns = 0, ini = temporada > 1 ? temporada - 1 : 0;
    float totW = 0.0f;
    for (i = ini; i < nTemporadas() && ns < 4; i++) {
      int t = numTemporada(i), k, cc = 0;
      snprintf(nomes[ns], sizeof nomes[ns], i18n("Temporada %d"), t);
      for (k = 0; k < cat_n_episodios(titulo); k++) { const CatEp *e = cat_episodio(titulo, k); if (e && e->temporada == t) cc++; }
      if (cc > 0) snprintf(nums[ns], sizeof nums[ns], "%d", cc); else nums[ns][0] = 0;
      float aw = pn_aba_w(nomes[ns], nums[ns][0] ? nums[ns] : NULL);
      if (totW + (ns ? 8.0f : 0.0f) + aw > w - 20.0f) break;
      totW += (ns ? 8.0f : 0.0f) + aw;
      rot[ns] = nomes[ns];
      ns++;
    }
    { float xx = x0 + 10.0f;
      int ant = pn_ilha; pn_ilha = 1;
      for (i = 0; i < ns; i++) {
        const char *nsTxt = nums[i][0] ? nums[i] : NULL;
        float sw = pn_aba_w(rot[i], nsTxt);
        int sel = (temporada - ini) == i;
        pn_aba((GfxRect){ xx, y + 5.0f, sw, PN_FINO_H }, rot[i], nsTxt, sel ? 1.0f : 0.0f, sel ? segFoc : 0.0f, a);
        if (ptr) {
          ponteiro_alvo(xx, y + 5.0f, sw, PN_FINO_H, NULL, ponteiroEpTemporada, ini + i, 0);
          ponteiro_alvo_segurar(ponteiroEpTemporada);
        }
        xx += sw + 8.0f;
      }
      pn_ilha = ant; } }
  y += EP_SEG_H + 14.0f;
  topo = y; base = y + alturaLista();
  n = nLinhas();
  #ifdef NV_TOUCH_UI
  toquerol_vincular(&toqueEp, (GfxRect){c.x, topo, c.w, base - topo},
                   gfx_escala(), 0.0f, n * EP_ROW - (base - topo), 1, &scroll);
  if (ptr && telefoneui_ativo()) ponteiro_rolagem(toqueEpRolar);
  #endif
  gfx_recorte(c.x, topo - 4.0f, c.w, base - topo + 4.0f);
  if (epTroca.sai > 0.0f) {
    int t = temporada, fo = foco;
    temporada = epAntes; foco = -1;
    for (i = 0; i < nLinhas(); i++) {
      float yl = topo + i * EP_ROW - epAntesScroll;
      if (yl + EP_ROW < topo || yl > base) continue;
      linhaEp(i, ci, x0, w, yl, topo, base, 0, a * epTroca.sai);
    }
    temporada = t; foco = fo;
  }
  for (i = 0; i < n; i++) {
    float yl = topo + i * EP_ROW - scroll;
    if (yl + EP_ROW < topo || yl > base) continue;
    linhaEp(i, ci, x0, w, yl, topo, base, ptr, a * anim_suave(epTroca.ent));
  }
  if (!n) txt_bloco(TXT_ILHA_TEXTO, desc_episodios_carregando(titulo) ?
    "Carregando episódios…" : "Episódios indisponíveis. Selecione a temporada e pressione OK para tentar novamente.",
    196, 198, 204, x0 + 10.0f, topo + 12.0f, w - 20.0f, 30, a, 3);
  gfx_recorte(ilha.x, ilha.y, ilha.w, ilha.h);   // de volta ao recorte da ilha
  y = base + 14.0f;
  // RODAPE sob um fio: "4 de 8 episodios" e a dica do gesto (pressao longa
  // nao se descobre sozinha num D-pad).
  gfx_cor((GfxRect){ x0, y, w, 1.0f }, 0.0f, 1, 1, 1, 0.07f * a);
  { float yc = y + 16.0f + 15.0f;
    if (n) {
      char contador[48];
      snprintf(contador, sizeof contador, i18n("%d de %d episódios"), foco + 1, n);
      { TxtLinha l = txt_linha(TXT_ILHA_APOIO, contador, 243, 242, 239, 115);
        txt_desenhar_alpha(l, x0 + 10.0f, yc - (float)l.h * 0.5f, a); }
    }
    if (!vmAberto && (grupo == 0 || (n && grupo == 1))) {
      const char *k[1] = { "Segure OK" };
      const char *rt[1] = { grupo == 0 ? "Marcar a temporada" : "Marcar como assistido" };
      plrui_dicas(k, rt, 1, x0 + w - 10.0f, yc, 1, a);
    } }
  // O MENU DE VISTO: modal dentro da ilha, por cima da lista.
  if (!vmSo) menuDesenhar(ilha, a);
}

#include "episodios_tv.inc"

static void episodios_desenharCorpo_(void);
// Camada ampliada (escala.h): o corpo desenha na tela virtual.
void episodios_desenhar(void) {
  ESCALA_INI();
  episodios_desenharCorpo_();
  ESCALA_FIM();
}
static void episodios_desenharCorpo_(void) {
  if (anim < .005f) return;
  revalidar();
  // O video fica sem veu cheio: so o degrade do lado da ilha, como nas faixas.
  gfx_veu_css((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, plrilha_direita() ? 3 : 2, 1.38f, 1.0f, 0.42f * anim);
  if (!aberto) return;   // fechando: a ilha encolhe com o ultimo corpo
  { PlrIlhaPedido p;
    memset(&p, 0, sizeof p);
    p.w = EP_W;
    p.h = alturaCorpo();
    p.corpo = corpoIlha;
    if (epTv()) {
      static char tit[200]; const CatItem *ci = cat_item(titulo);
      snprintf(tit, sizeof tit, "%s%s%s", i18n("Episódios"), ci && ci->titulo[0] ? "  \xc2\xb7  " : "", ci ? ci->titulo : "");
      p.w = EPT_W; p.h = epTvAltura(); p.corpo = epTvCorpo; p.direita = tit; p.cabFontes = 1; p.semFim = 1;
    }
    p.modal = vmAberto && !vmSo;
    plrilha_pedir(&p); }
}

// --- O MENU SOZINHO, SOBRE OUTRA TELA ----------------------------------------
//
// A pagina de detalhe usa isto. Ver o comentario de VM_FONTES: la o toque curto
// no card abre as fontes e a pressao longa passou a abrir este menu, entao ele
// carrega a porta que tomou.
// O CIRCULAR "MARK S2:E2 AS WATCHED" DO HERO [spec] (Fluxo 02): o mesmo
// aplicarVisto(VM_ESTE) da linha "Marcar este episodio", com o alvo fixado
// pelo chamador e sem abrir o menu. O alvo do menu (vmIdx/vmT/vmE) volta como
// estava: o menu aberto por outro caminho nao perde o dele.
int episodios_marcar_episodio(int idxCat, int temporada, int episodio, int visto) {
  CatItem copia;
  VistoPar par;
  if (!cat_copiar_item(idxCat, &copia) || !copia.imdb[0] || temporada < 0 || episodio <= 0) return 0;   // T0 = especiais
  par.temporada = (short)temporada; par.episodio = (short)episodio;
  return gravarLote(copia.imdb, copia.tipo, idxCat, &par, 1, visto ? 1 : 0, "este", temporada, episodio);
}

// O mesmo, pela IDENTIDADE (id + tipo) que quem pediu mostrava: o indice e
// resolvido aqui, na hora da escrita, e conferido; titulo fora do catalogo, nada.
// Nenhum slot: o id, o tipo e o T/E sao os do gesto ate a escrita (gravarLote).
// O indice resolvido aqui e so a dica do Trakt, conferida sob a trava.
int episodios_marcar_episodio_id(const char *imdb, const char *tipo, int temporada, int episodio, int visto) {
  VistoPar par;
  char id[64], tp[8];
  if (!imdb || !imdb[0] || temporada < 0 || episodio <= 0) return 0;   // T0 = especiais
  snprintf(id, sizeof id, "%s", imdb);
  snprintf(tp, sizeof tp, "%s", tipo ? tipo : "");
  par.temporada = (short)temporada; par.episodio = (short)episodio;
  return gravarLote(id, tp, cat_indice_por_imdb_tipo(id, tp), &par, 1, visto ? 1 : 0, "este", temporada, episodio);
}

void episodios_menu_visto(int idxCat, int temporada, int episodio,
                          const char *nome) {
  menuAbrir(idxCat, NULL, NULL, temporada, episodio, nome, 1);
}
void episodios_menu_temporada(int idxCat, int temporada) {
  menuAbrirTemporada(idxCat, NULL, temporada, 1);
}
int  episodios_lote(int idxCat, int temporada, VistoPar *saida, int max) {
  return montarLote(idxCat, VM_TEMP, temporada, 0, saida, max);
}
int  episodios_menu_modo_temporada(void) { return vmAberto && vmModoTemp; }
int  episodios_menu_aberto(void) { return vmAberto && vmSo; }
int  episodios_menu_visivel(void) { return vmSo && menuVisivel(); }
int  episodios_menu_painel(void) { return vmSo && menuVisivel() && vmPainel(); }
void episodios_menu_atualizar(float dt) { if (vmSo) menuAtualizar(dt); }
int  episodios_menu_caixa(GfxRect *r) { if (vmTemCaixa && r) *r = vmCaixa; return vmTemCaixa; }
int episodios_menu_resumo(GfxRect *r) {
  if (vmResumo.w <= 0 || !menuVisivel()) return 0;
  if (r) *r=vmResumo;
  return 1;
}
float episodios_menu_anim(void) { return vmAnim; }
int  episodios_menu_foco(void) { return vmFoco; }
int episodios_menu_trocou(int *t,int *e) {
  if (!vmTroca) return 0; vmTroca=0; *t=vmT; *e=vmE; return 1;
}
float episodios_menu_transicao(int *dir) { *dir=vmDirecao; return vmTransicao; }
void episodios_menu_ancora(GfxRect r) {
  if (!vmSo || !menuVisivel() || r.w < 8.0f || r.h < 8.0f) return;
  if (!vmTemAncora || vmModoTemp) vmAncora = r;
  vmTemAncora = 1;
}
int  episodios_menu_aberto_qualquer(void) { return vmAberto; }
void episodios_menu_evento(const SDL_Event *e) {
  if (vmAberto && vmSo) { revalidar(); menuEvento(e); }
}
static void episodios_menu_desenharCorpo_(void);
// Camada ampliada (escala.h): o corpo desenha na tela virtual.
void episodios_menu_desenhar(void) {
  ESCALA_INI();
  episodios_menu_desenharCorpo_();
  ESCALA_FIM();
}
static void episodios_menu_desenharCorpo_(void) {
  if (vmAberto && vmSo) revalidar();
  if (vmSo) {
    float scale = gfx_escala(), fitted = scale;
    GfxRect anchor = vmAncora;
    if (!vmModoTemp) {
      fitted=fminf(scale,(NV_LAYOUT_REAL_W-96.0f)/(420+24+vmLarg+24+676));
      fitted=fminf(fitted,(NV_LAYOUT_REAL_H-96.0f)/fmaxf(menuAltura(),740));
      gfx_escala_sair(fitted);
      if (vmTemAncora && fitted != scale && ajustes_home_layout() == HOME_LAYOUT_DINAMICA)
        vmAncora = (GfxRect){anchor.x*scale/fitted, anchor.y*scale/fitted,
                             anchor.w*scale/fitted, anchor.h*scale/fitted};
    }
    menuDesenhar((GfxRect){0, 0, NV_LAYOUT_REAL_W / fitted, NV_LAYOUT_REAL_H / fitted}, 1.0f);
    if (vmTemCaixa && fitted != scale)
      vmCaixa = (GfxRect){vmCaixa.x * fitted / scale, vmCaixa.y * fitted / scale,
                          vmCaixa.w * fitted / scale, vmCaixa.h * fitted / scale};
    if (vmResumo.w > 0 && fitted != scale)
      vmResumo=(GfxRect){vmResumo.x*fitted/scale,vmResumo.y*fitted/scale,
                         vmResumo.w*fitted/scale,vmResumo.h*fitted/scale};
    vmAncora = anchor;
    gfx_escala_sair(scale);
  }
}
int  episodios_menu_pediu_fontes(void) { int v = vmFontesPed; vmFontesPed = 0; return v; }
// E-08: "Play" do menu do episodio na TV. detail.c consome, trava o episodio
// do menu (episodios_menu_fontes devolve o mesmo alvo) e pede a reproducao.
int  episodios_menu_pediu_play(void) { int v = vmPlayPed; vmPlayPed = 0; return v; }
// O EPISODIO QUE O MENU ALMOFAVA quando "Fontes deste episodio" foi pedido.
// A folha abre por cima da pagina e rouba o foco do teclado: quando a pessoa
// escolhe, detail_ep_foco ja nao ve o card — sem esta entrega o player
// montava o alvo do episodio em ANDAMENTO, nao do escolhido (#513).
int  episodios_menu_fontes(int *temporada, int *episodio) {
  if (temporada) *temporada = vmT;
  if (episodio)  *episodio = vmE;
  return vmT >= 0 && vmE > 0;
}

#ifdef NV_SHOT_HOOKS
// Capturas: o menu de visto do episodio em foco, como a pressao longa abre.
void episodios_shot_menu(void) {
  const CatEp *e = epLinha(foco);
  if (e) menuAbrir(titulo, idTitulo, NULL, e->temporada, e->episodio, e->nome, 0);
}
// Capturas: o foco numa linha da lista.
void episodios_shot_foco(int linha) { grupo = 1; foco = linha; }
#endif
