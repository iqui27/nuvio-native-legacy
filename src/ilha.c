#include "arteurl.h"
// A ilha do relogio — ver ilha.h.
//
// CUSTO, porque a C9 e o teto: por quadro sao no maximo uma sombra do tamanho
// da pilula (+ folga), a pilula, uma luz de canto do tamanho dela, um icone (ou
// um rosto e uma mini capa) e as linhas de texto. Nada de tela cheia, nada de
// FBO, nenhuma textura nova alem das de texto — que o cache de text.c ja guarda
// por string.
//
// SEM A VIRADA DO MINUTO (02/10). O numero velho subia e o novo vinha de baixo
// em 320 ms; o dono aprovou todos os estados do mockup MENOS esse: o minuto
// troca seco. Saiu o estado (horaAnt/horaT) e as duas linhas extras por virada.
#include "horafmt.h"
#include "ilha.h"
#include "ilha_voo.h"
#include "ajustes.h"
#include "anim.h"
#include "movimento.h"
#include "f07_motion.h"
#include "okgesto.h"
#include "botoes.h"
#include "ponteiro.h"
#include "tex_cache.h"
#include "gfx.h"
#include "senseluz.h"
#include "layout.h"
#include "nv_tokens.h"
#include "menu.h"
#include "relogiocap.h"
#include "recomenda.h"
#include "salvosintro.h"
#include "text.h"
#include "central.h"
#include "sinopse.h"
#include "plrui.h"
#include "modal21.h"
#include "modal21_topo.h"
#include "relogiofim.h"
#include "desempenho.h"
#include "trailer.h"
#include "idioma.h"
#include "idiomacod.h"
#define NV_ESCALA_TELA   // o arquivo inteiro mede pela tela virtual (escala.h)
#include "escala.h"
#include "telefoneui.h"
#include "rolagemtoque.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

enum { M_RELOGIO = 0, M_AVISO, M_ATIVIDADE, M_CARTAO };

typedef struct {
  char chave[80], icone[32], texto[240];
  int tipo, tecla, prior, grupo, vivo, cartao;
  int conta;                    // quantos avisos este representa ("N avisos novos")
  unsigned ms, ordem, revisao;           // ordem: chegada, para o FIFO dentro da prioridade
  char rosto[256], rostoNome[64], capa[NV_ARTE_URL_MAX], meta[64];
  int temModal, abrir;
  IlhaModal modal;
  char titulo[120], kicker[48], dica[64];   // o aviso v2 (ilha.h, IlhaAvisoEx)
  int acao;
  int ponto, dispensavel;       // presenca do Farol (ilha.h, IlhaAvisoEx)
  int comHora;                  // P-19 (ilha.h, IlhaAvisoEx)
} Aviso;

#define FILA 6
static Aviso fila[FILA];
static int nFila;
static Aviso cur;               // o da tela (valido se temCur)
static int temCur;
static Uint32 curAte;           // 0 = ainda nao apareceu (o prazo conta do 1o quadro)
static Aviso mostraA;           // o aviso DESENHADO (pode atrasar o da vez)
static unsigned ordemSeq;

static char atvTexto[160], atvTitulo[96], atvDetalhes[640];
static int modalAtividade;
static IlhaAtvCarga atvCarga;   // etapa aponta para atvDetalhes
static int atvTemCarga;
static float atvBarraA;         // preenchimento animado da barra do painel
static float ilhaDtQuadro = 1.0f / 60.0f; // dt do quadro atual (para anim_mola dentro de desenharModal)
static float atvProg = -1.0f;
static int  atvV2;              // ilha_atividade_ex: o desenho de 72
static char atvIcone[32];       // "" = o ponto que respira
static Uint32 atvVisto;         // SDL_GetTicks da ultima renovacao

static int relogioQuer, relogioCliquePermitido = 1;
static int relogioFocado;
// Bolinha de acento no relogio em repouso: "ha enquete aberta" (enquete.c).
static int pontoEnquete;
static int pontoPediu;
#define PONTO_ENQ 10.0f
static int ancDef, ancDir;
static float ancX, ancY;

// Mola da forma e do conteudo.
static float W, vW, H, vH, A;
static float conteudoA;
static float relogioFocoA;   // o aro do relogio: acende e apaga, nao pisca
// O conteudo novo nasce do tamanho da pilula e cresce com ela (0 fora da troca;
// 1 crescendo, -1 encolhendo). mostraLarg e a largura em que ele assenta.
static int   entrando;
static float mostraLarg;
#define CONTEUDO_SAI_S   0.080f
#define CONTEUDO_ENTRA_S 0.160f
static int   mostra = -1;               // o que esta DESENHADO (pode atrasar o alvo)
static char  mostraChave[80];
// MEDIDOR DE DESEMPENHO NA ILHA (desempenho.h): a forma no relogio DESENHADO
// (dsMostra, troca junto com `mostra`) e a do alvo deste quadro (dsVez). Ao
// lado de um cartao so cabe o Minimo (dsCartao), e so se a pilula nao passar
// de DS_CARTAO_MAX.
static int dsMostra, dsVez, dsCartao;
#define DS_CARTAO_MAX 1180.0f
static Uint32 ultQuadro;
// O ULTIMO QUADRO EM QUE A PILULA APARECEU DE FATO. ultQuadro anda a cada
// ilha_desenhar, ate coberta; ultDesenho so anda depois de passar pelo
// `if (coberta) ... return` e zera enquanto ela esta coberta ou apagada.
// E a prova de "aviso visivel" do Voltar dispensavel (ilha_evento_dispensar).
static Uint32 ultDesenho;

// O relogio: troca seco, sem animacao (ver o topo).
static char hora[12];
static time_t horaSeg;

// Cartoes persistentes (ilha.h) e o que a pilula mostra deles.
static IlhaCartao cartoes[ILHA_N_CARTOES];
static int temCartao[ILHA_N_CARTOES];
static int cartaoVez = -1;              // o da vez neste quadro (-1 = nenhum)
static IlhaCartao mostraC;              // o DESENHADO (pode atrasar o da vez)
static int mostraQual;
static int coberta;            // 0, 1 (seco) ou ILHA_FUNDE
static float descobertaA = 1.0f;
static GfxRect ultRect;
static int ultRectOk;

// O modal: a pilula cresce ate ele (modalT 0 -> 1, a mesma mola da forma).
// Dois donos: um CARTAO (modalAviso = 0, modalC/modalQual) ou um AVISO com
// modal proprio (modalAviso = 1, modalM/modalChave).
static int modalAberto, modalQual, modalFoco, modalAviso;
static IlhaCartao modalC;
static IlhaModal modalM;
static char modalChave[80];
static float modalT, modalV, modalFocoA[ILHA_MODAL_BOTOES];
// O CORPO PEDIDO (ilha_corpo): vale um quadro; o ultimo fica para a saida.
static int corpoPed, corpoSemSombra;
static float corpoW, corpoH, corpoT, corpoV;
static float corpoWa, corpoHa, corpoVw, corpoVh;   // o tamanho na mola (o pedido muda)
static IlhaCorpo corpoFn;
static GfxRect corpoR;   // the animated island rect the body is drawn into
static void *corpoU;
static Uint32 modalDesde;
static int pedido, pedidoQual;
static IlhaCartao pedidoC;
static int avPedido;
static char avPedidoChave[80];
static int avDispensou;               // ilha_aviso_dispensado (Voltar)
static char avDispensouChave[80];
static float modalAvisoH = 414.0f;   // altura do modal de aviso (layoutModalAviso)
// Onde cada botao do aviso foi desenhado, quando eles passam de uma linha
// (modalBotoesLinhas): Cima e Baixo trocam de linha por aqui.
static int modalBotaoLinhas = 1;
static GfxRect modalBotaoR[ILHA_MODAL_BOTOES];
#ifdef NV_TOUCH_UI
static ToqueRolagem toqueModal;
static float toqueModalY;
static void modalToqueReiniciar(void) {
  toqueModalY = 0; memset(&toqueModal, 0, sizeof toqueModal);
}
static int modalToqueRolar(const PonteiroRolagem *e) {
  return modalAberto ? toquerol_evento(&toqueModal, e) : 0;
}
#endif
static int   modalAvisoMedido;       // 0 = medir no proximo quadro

// MINIMIZAR NA ILHA (ilha_minimizar): o quadro do video encolhe ate a mini capa.
static int voo;                  // 1 = em voo
static float vooT;              // 0 -> 1, sem repique
static Uint32 vooDesde;
static GfxRect vooAlvo;
static int vooAlvoOk;
static char vooArte[NV_ARTE_URL_MAX], vooCapa[NV_ARTE_URL_MAX];
// DISSOLVER (Android, sessao retida): o video parado continua no plano de
// baixo, entao o primeiro quadro do voo e ELE (a tela inteira transparente) e
// a arte + home entram por cima em VOO_DISSOLVE_MS, ja encolhendo. Sem isso o
// voo nascia com o still em tela cheia: um corte do quadro do filme para o
// fundo do titulo. (Copiar o quadro real com PixelCopy levou 603-724 ms na
// TCL, 02/10: lento demais para a saida.)
#define VOO_DISSOLVE_MS 150u
static int vooDissolve;
// MOVIMENTO REDUZIDO (M12b): sem voo; a Home aparece em 120 ms com a pilula ja
// pousada. vooFade = pedido, e o relogio comeca no primeiro quadro desenhado.
static int vooFade;
static Uint32 vooFadeDesde, vooFadePedido;
// SALVAR (ilha_salvar): a capa voa ate o icone do aviso "salvar-aviso".
#define SALVAR_CHAVE ILHA_ACAO_CHAVE
static int svooQuer, svoo;           // quer = pedido a espera do aviso na tela
static float svooT, svooIconeA = 1.0f;
static Uint32 svooDesde;
static GfxRect svooDe;
static char svooPoster[NV_ARTE_URL_MAX];
static Uint32 pousouEm;          // o pulso da pilula conta daqui
static Uint32 altBase;           // a alternancia dos cartoes conta daqui
static Uint32 cartaoMudouEm;
static int cartaoCiclo = -1;
static IlhaFade fadeVis, fadeModal, fadeCorpo;
static Uint32 conteudoDesde;
static int reduziu;
// Reduzido: a pilula apaga neste comeco do fade e o painel acende no resto
// (e ao contrario ao fechar). Um de cada vez, sem corte e sem um sobre o outro.
#define REDUZ_TROCA 0.34f
static struct {
  int alvo, cartao;
  Uint32 desde;
  unsigned revisao;
  char chave[sizeof mostraChave];
} okPilula;
static int modalOkTecla, modalOkFoco = -1;

// T4, só na TV. O prazo de D-12 e a animação usam o mesmo relógio de
// quadros visíveis. O OK pertence ao botão que já estava ativo ao pressionar.
typedef struct {
  F07Folha folha;
  float faseMs;
  Uint32 tempo;
  int inicio, pausada;
} PerguntaDiario;
static PerguntaDiario d12;
static int janelaSuspensa;

static int perguntaDiario(void) {
  return modalAviso && modalM.cabecalho == 2 && layout_tv_ativo() && !telefoneui_ativo();
}

static int perguntaPronta(void) {
  return !perguntaDiario() || (modalAberto && !coberta && !janelaSuspensa && !d12.pausada &&
         !d12.inicio && !d12.folha.dir && d12.folha.v >= 1.0f);
}

static void passoPergunta(Uint32 delta, int reduz) {
  F07Folha *f = &d12.folha;
  if (d12.inicio || d12.pausada || janelaSuspensa) delta = 0;
  d12.pausada = coberta || janelaSuspensa;
  if (d12.pausada) modalOkFoco = -1;
  if (modalAberto) {
    d12.tempo += delta;
    if (modalM.prazoMs && d12.tempo >= modalM.prazoMs) ilha_modal_fechar(0);
  }
  float duracao = reduz ? F07_REDUZIDO_MS : modalAberto ? F07_T1_ABRE_MS : F07_T1_FECHA_MS;
  if (d12.inicio || (f->dir && f->red != reduz)) {
    f07_folha_ir(f, modalAberto, reduz);
    d12.faseMs = f->q * duracao;
    d12.inicio = 0;
  } else d12.faseMs += (float)delta;
  // A expo arredonda para 1 antes de 320 ms. O foco só nasce no fim
  // do tempo, mesmo com um quadro perdido ou o cronômetro perto de virar.
  if (f->dir) {
    f->q = f07_c01(d12.faseMs / duracao);
    f->v = f07_folha_valor_(f->dir, reduz, f->q);
    if (f->q >= 1.0f) f->dir = 0;
  }
}


enum { OK_NADA, OK_AVISO, OK_ATIVIDADE, OK_CARTAO, OK_PONTO, OK_SALVOS };
static int atividadeViva(Uint32 agora);

void ilha_ok_cancelar(void) {
  if (okPilula.alvo == OK_CARTAO) altBase += SDL_GetTicks() - okPilula.desde;
  okPilula.alvo = OK_NADA;
}

static int priorDoTipo(int tipo) {
  return tipo == ILHA_ERRO ? ILHA_P1 : tipo == ILHA_ACENTO ? ILHA_P2 : ILHA_P3;
}

// O "SEM INTERNET" E UM ESTADO, NAO UM ALERTA: ilhasinais.c o poe como P1 de
// 60 min na chave "rede". Com a regra "P1 nao cede", a confirmacao de uma
// acao do usuario (Nao e para mim, Salvar, Assistido — com o Desfazer) ficava
// ate uma hora atras dele, sem nunca aparecer. Tres regras:
//   - na fila ele fica DEPOIS dos P1 de verdade (addon, conta, reproducao) e
//     antes dos P2/P3 (classeFila); com a fila cheia, nunca tira um P1 real;
//   - ele nao fura a acao do usuario, e a acao o fura;
//   - ele nunca fica na tela com uma acao esperando na fila (cederAcao, ao
//     fim de toda entrada e em proximo), nem quando muda na propria tela;
//   - com a fila cheia, a acao aceita nao e despejada (rankDespejo): sem
//     vaga, sai o aviso passivo; nunca um P1 real.
// Um P1 de verdade continua sem ser furado pela acao.
static int redePassiva(const Aviso *a) {
  return !strcmp(a->chave, "rede") && a->prior == ILHA_P1;
}
static int acaoDoUsuario(const Aviso *a) { return !strcmp(a->chave, SALVAR_CHAVE); }
// A classe na fila: P1 real (2) < "Sem internet" passivo (3) < P2 (4) < P3 (6).
static int classeFila(const Aviso *a) { return redePassiva(a) ? 3 : a->prior * 2; }
// Quem sai da fila cheia: o de rank mais alto (o mais novo entre iguais).
// P1 real (4) < acao do usuario (5) < "Sem internet" passivo (6) < P2 (8) < P3 (12).
static int rankDespejo(const Aviso *a) {
  if (acaoDoUsuario(a) && a->prior > ILHA_P1) return 5;
  return redePassiva(a) ? 6 : a->prior * 4;
}

const char *ilha_forte(char *dst, size_t tam, const char *s) {
  snprintf(dst, tam, ILHA_FORTE "%s" ILHA_FORTE, s ? s : "");
  return dst;
}

// Quantos avisos esperam (o "+N"): o "N avisos novos" conta pelos que juntou.
static int esperando(void) {
  int i, k = 0;
  for (i = 0; i < nFila; i++) k += fila[i].conta > 0 ? fila[i].conta : 1;
  return k;
}

// Entra na fila na ORDEM DE PRIORIDADE (P1 na frente), chegada dentro dela.
// Cheia: sai o de rankDespejo mais alto (sem acao nem aviso passivo na fila,
// e o ultimo: a prioridade mais baixa e mais nova); se o que chega e ainda
// mais baixo que ele, quem fica de fora e o que chega.
static void enfileirar(const Aviso *a) {
  int i, v = 0, c = classeFila(a);
  if (nFila == FILA) {
    for (i = 1; i < nFila; i++)
      if (rankDespejo(&fila[i]) > rankDespejo(&fila[v]) ||
          (rankDespejo(&fila[i]) == rankDespejo(&fila[v]) && fila[i].ordem > fila[v].ordem)) v = i;
    if (rankDespejo(&fila[v]) < rankDespejo(a)) return;
    memmove(fila + v, fila + v + 1, sizeof fila[0] * (size_t)(nFila - v - 1));
    nFila--;
  }
  for (i = nFila; i > 0 && (classeFila(&fila[i - 1]) > c ||
                            (classeFila(&fila[i - 1]) == c && fila[i - 1].ordem > a->ordem)); i--)
    fila[i] = fila[i - 1];
  fila[i] = *a;
  nFila++;
}

// O "SEM INTERNET" DA TELA DA LUGAR a `novo`: volta para a fila com o prazo
// que faltava (ja foi lido; nao recomeca a hora). Vencido, nao volta.
static void tirarRede(const Aviso *novo) {
  Aviso r = cur;
  int lido = curAte != 0;
  Sint32 resta = lido ? (Sint32)(curAte - SDL_GetTicks()) : 0;
  cur = *novo; temCur = 1; curAte = 0;
  if (lido) {
    if (resta <= 0) return;
    r.ms = (unsigned)resta;
  }
  enfileirar(&r);
}

// A ACAO DO USUARIO NAO ESPERA O "SEM INTERNET": se ele esta na tela e ha
// uma acao na fila (a rede caiu com ela pendente, ou ela chegou atras de um
// P1 de verdade que ja saiu), ela entra ja e ele volta para a fila.
static int cederAcao(void) {
  int i;
  Aviso a;
  if (!temCur || !redePassiva(&cur)) return 0;
  for (i = 0; i < nFila && !acaoDoUsuario(&fila[i]); i++) {}
  if (i == nFila) return 0;
  a = fila[i];
  memmove(fila + i, fila + i + 1, sizeof fila[0] * (size_t)(nFila - i - 1));
  nFila--;
  tirarRede(&a);
  return 1;
}

// OS AVISOS DA CENTRAL QUE ESPERAM VIRAM UM SO. Chamado a cada entrada: com
// dois ou mais grupo = 1 na fila, eles saem e entra "N avisos novos" (a mesma
// chave e o mesmo prazo do toast da central de antes), que abre a lista. Um so
// esperando continua dizendo o assunto.
#define CHAVE_CENTRAL "avisos"
static void juntarCentral(void) {
  int i, j, k = 0, soma = 0;
  unsigned ordem = 0;
  Aviso m;
  for (i = 0; i < nFila; i++) if (fila[i].grupo) { if (!k++) ordem = fila[i].ordem; soma += fila[i].conta; }
  if (k < 2) return;
  for (i = j = 0; i < nFila; i++) if (!fila[i].grupo) fila[j++] = fila[i];
  nFila = j;
  memset(&m, 0, sizeof m);
  snprintf(m.chave, sizeof m.chave, "%s", CHAVE_CENTRAL);
  snprintf(m.icone, sizeof m.icone, "sino");
  snprintf(m.texto, sizeof m.texto, soma == 1 ? i18n("%d aviso novo") : i18n("%d avisos novos"), soma);
  m.tipo = ILHA_ACENTO; m.prior = ILHA_P2; m.grupo = 1; m.conta = soma;
  m.tecla = 1; m.ms = 20000u; m.ordem = ordem; m.revisao = ++ordemSeq;
  enfileirar(&m);
}

static void avisarEx(const IlhaAvisoEx *e) {
  static unsigned seq;
  Aviso a;
  int i;
  if (!e || !e->texto || !e->texto[0]) return;
  memset(&a, 0, sizeof a);
  // Sem chave, uma propria: dois avisos avulsos nunca se fundem.
  if (e->chave && e->chave[0]) snprintf(a.chave, sizeof a.chave, "%s", e->chave);
  else snprintf(a.chave, sizeof a.chave, "#%u", ++seq);
  snprintf(a.icone, sizeof a.icone, "%s", e->icone ? e->icone : "");
  snprintf(a.texto, sizeof a.texto, "%s", e->texto);
  snprintf(a.rosto, sizeof a.rosto, "%s", e->rosto ? e->rosto : "");
  snprintf(a.rostoNome, sizeof a.rostoNome, "%s", e->rostoNome ? e->rostoNome : "");
  snprintf(a.capa, sizeof a.capa, "%s", e->capa ? e->capa : "");
  snprintf(a.meta, sizeof a.meta, "%s", e->meta ? e->meta : "");
  a.tipo = e->tipo; a.ms = e->ms ? e->ms : 4000u;
  a.prior = e->prior ? e->prior : priorDoTipo(e->tipo);
  a.grupo = e->grupo; a.vivo = e->vivo; a.cartao = e->cartao; a.conta = 1;
  a.tecla = e->tecla || e->modal || e->cartao;
  if (e->modal) { a.temModal = 1; a.modal = *e->modal; a.abrir = e->abrir; }
  snprintf(a.titulo, sizeof a.titulo, "%s", e->titulo ? e->titulo : "");
  snprintf(a.kicker, sizeof a.kicker, "%s", e->kicker ? e->kicker : "");
  snprintf(a.dica, sizeof a.dica, "%s", e->dica ? e->dica : "");
  a.acao = e->acao;
  if (a.acao) a.tecla = 1;
  a.ponto = e->ponto; a.dispensavel = e->dispensavel; a.comHora = e->comHora;
  a.ordem = a.revisao = ++ordemSeq;
  if (!temCur || !strcmp(cur.chave, a.chave) ||
      (a.prior == ILHA_P1 && cur.prior > ILHA_P1 && !(redePassiva(&a) && acaoDoUsuario(&cur))) ||
      (acaoDoUsuario(&a) && redePassiva(&cur))) ilha_ok_cancelar();
  // Mesma chave na tela: troca no lugar e renova o prazo.
  if (temCur && !strcmp(cur.chave, a.chave)) {
    a.ordem = cur.ordem;
    cur = a;
    if (curAte) curAte = SDL_GetTicks() + a.ms;
    return;
  }
  // Mesma chave na fila: troca no lugar, se continua na mesma classe e nao e
  // a acao que vai furar o "Sem internet". Senao sai dali (com a ordem de
  // chegada) e entra de novo abaixo: o "Internet de volta" (P3) nao fica na
  // vaga de P1 do "Sem internet", e a acao pendente vai direto para a tela.
  for (i = 0; i < nFila; i++)
    if (!strcmp(fila[i].chave, a.chave)) {
      a.ordem = fila[i].ordem;
      if (classeFila(&fila[i]) == classeFila(&a) &&
          !(acaoDoUsuario(&a) && temCur && redePassiva(&cur))) { fila[i] = a; return; }
      memmove(fila + i, fila + i + 1, sizeof fila[0] * (size_t)(nFila - i - 1));
      nFila--;
      break;
    }
  if (!temCur) { cur = a; temCur = 1; curAte = 0; return; }
  // FURA A FILA: um P1 com algo menos urgente na tela entra ja. O que estava
  // volta para a frente da fila (a ordem dele e a mais antiga) e reaparece
  // com o prazo inteiro — cortado no meio, ele nao foi lido. MENOS o da
  // central: esse ja apareceu, continua na lista de avisos, e o mockup mostra
  // o erro com "+2" (so os que esperavam) e depois "2 avisos novos".
  // O "Sem internet" nao fura a acao do usuario: espera ela acabar.
  if (a.prior == ILHA_P1 && cur.prior > ILHA_P1 && !(redePassiva(&a) && acaoDoUsuario(&cur))) {
    if (!cur.grupo) enfileirar(&cur);
    cur = a; curAte = 0;
    juntarCentral();
    return;
  }
  // A ACAO DO USUARIO TIRA O "SEM INTERNET" DA TELA (tirarRede). Voltando a
  // rede antes, ilhasinais troca a mesma chave "rede" na fila ("Internet de
  // volta" ou ilha_retirar): o aviso velho nao reaparece.
  if (acaoDoUsuario(&a) && redePassiva(&cur)) {
    tirarRede(&a);
    juntarCentral();
    return;
  }
  enfileirar(&a);
  juntarCentral();
}

// Toda entrada termina com o invariante: o "Sem internet" nao fica na tela
// com uma acao esperando — nem quando e ele que muda na propria tela (o
// "Internet de volta" virando "Sem internet" de novo, com o Salvar na fila).
void ilha_avisar_ex(const IlhaAvisoEx *e) {
  avisarEx(e);
  if (cederAcao()) ilha_ok_cancelar();
}

void ilha_avisar(const char *chave, int tipo, const char *icone,
                 const char *texto, unsigned ms, int tecla) {
  IlhaAvisoEx e;
  memset(&e, 0, sizeof e);
  e.chave = chave; e.tipo = tipo; e.icone = icone; e.texto = texto; e.ms = ms; e.tecla = tecla;
  ilha_avisar_ex(&e);
}

static void proximo(void) {
  temCur = 0;
  if (nFila > 0) {
    cur = fila[0];
    memmove(fila, fila + 1, sizeof fila[0] * (size_t)(nFila - 1));
    nFila--;
    temCur = 1; curAte = 0;
    cederAcao();   // o P1 real vem antes do "Sem internet" pela classeFila
  }
}

static void retirarDaVezEFila(const char *chave) {
  int i, j;
  for (i = j = 0; i < nFila; i++)
    if (strcmp(fila[i].chave, chave)) fila[j++] = fila[i];
  nFila = j;
  if (temCur && !strcmp(cur.chave, chave)) proximo();
}

void ilha_retirar(const char *chave) {
  if (!chave || !chave[0]) return;
  retirarDaVezEFila(chave);
  if (modalAberto && modalAviso && !strcmp(modalChave, chave))
    ilha_modal_fechar(1);
  if (avPedido && !strcmp(avPedidoChave, chave)) avPedido = 0;
}

// AS CHAVES QUE APARECERAM (ilha_mostrou). Um anel curto: quem pergunta o faz
// a cada 2 s (ilhasinais.c), muito antes de 16 avisos passarem.
#define MOSTRADOS 16
static char mostrados[MOSTRADOS][sizeof(((Aviso *)0)->chave)];
static int nMostrados;
static void marcarMostrado(const char *chave) {
  if (nMostrados == MOSTRADOS) {
    memmove(mostrados[0], mostrados[1], sizeof mostrados[0] * (MOSTRADOS - 1));
    nMostrados--;
  }
  snprintf(mostrados[nMostrados++], sizeof mostrados[0], "%s", chave);
}
int ilha_mostrou(const char *chave) {
  int i, achou = 0;
  if (!chave) return 0;
  for (i = 0; i < nMostrados; ) {
    if (!strcmp(mostrados[i], chave)) {
      memmove(mostrados[i], mostrados[i + 1], sizeof mostrados[0] * (size_t)(nMostrados - i - 1));
      nMostrados--; achou = 1;
    } else i++;
  }
  return achou;
}
// O AVISO DA VEZ ENTRA NA TELA: o prazo comeca a contar e a chave vira "dita".
// COBERTA (o painel de Salvos nascido da pilula, o cartao da atualizacao) o
// prazo NAO comeca e, se ja corria, fica parado: antes ele vencia por baixo
// do painel e o pedido de amizade sumia sem ninguem ter lido.
static void vezNaTela(Uint32 agora, Uint32 antes) {
  if (!temCur) return;
  if (coberta || (layout_tv_ativo() && (modalAberto || modalT > 0.01f || corpoT > 0.01f))) {
    if (curAte && antes) curAte += agora - antes;
    return;
  }
  if (!curAte && (!layout_tv_ativo() || (mostra == M_AVISO && mostraA.revisao == cur.revisao && conteudoA > 0.5f))) { curAte = agora + cur.ms; marcarMostrado(cur.chave); }
}

int ilha_tem(const char *chave) {
  int i;
  if (!chave) return 0;
  if (temCur && !strcmp(cur.chave, chave)) return 1;
  for (i = 0; i < nFila; i++) if (!strcmp(fila[i].chave, chave)) return 1;
  return 0;
}

const char *ilha_aviso_vez(void) { return temCur ? cur.chave : ""; }
int ilha_esperando(void) { return esperando(); }

void ilha_retirar_grupo(void) {
  int i, j;
  for (i = j = 0; i < nFila; i++) if (!fila[i].grupo) fila[j++] = fila[i];
  nFila = j;
  if (temCur && cur.grupo) proximo();
}

int ilha_tecla_central(void) {
  // O episodio novo abre o modal da ESTREIA; sem o cartao na pilula (relogio
  // desligado), a mesma tecla cai na central, onde o item esta.
  int cartaoNaPilula = cur.cartao > 0 && cur.cartao <= ILHA_N_CARTOES && temCartao[cur.cartao - 1];
  return temCur && curAte && cur.tecla && !cur.temModal && !cur.acao && !cartaoNaPilula && A > 0.5f &&
         (!layout_tv_ativo() || (!coberta && ultDesenho && mostra == M_AVISO &&
                                 cur.revisao == mostraA.revisao));
}

int ilha_aviso_pediu(char *chave, size_t tam) {
  int o = avPedido;
  if (!o) return 0;
  avPedido = 0;
  if (chave && tam) snprintf(chave, tam, "%s", avPedidoChave);
  return o;
}

int ilha_aviso_dispensado(char *chave, size_t tam) {
  if (!avDispensou) return 0;
  avDispensou = 0;
  if (chave && tam) snprintf(chave, tam, "%s", avDispensouChave);
  return 1;
}

static unsigned acaoPrazoProx;
void ilha_acao_prazo(unsigned ms) { acaoPrazoProx = ms; }
void ilha_acao(const char *icone, const char *texto, int tipo, const char *poster,
               const GfxRect *de, const IlhaModal *modal) {
  IlhaAvisoEx e;
  if (!texto || !texto[0]) { acaoPrazoProx = 0; return; }
  memset(&e, 0, sizeof e);
  e.chave = SALVAR_CHAVE; e.icone = icone && icone[0] ? icone : "check"; e.texto = texto;
  e.tipo = tipo;
  e.ms = acaoPrazoProx ? acaoPrazoProx : 6000u;
  acaoPrazoProx = 0;
  e.modal = modal;
  if (layout_tv_ativo()) {
    e.capa = poster;   // qjN8q: a capa pousa e fica na pilula, no lugar do icone
    if (modalAviso && !strcmp(modalChave, SALVAR_CHAVE)) ilha_modal_fechar(1);
    if (avPedido && !strcmp(avPedidoChave, SALVAR_CHAVE)) avPedido = 0;
  }
  ilha_avisar_ex(&e);
  svoo = 0; svooIconeA = 1.0f;
  svooQuer = 0;
  if (poster && poster[0] && !anim_politica_reduzida && !ajustes_animacoes_reduzidas()) {
    snprintf(svooPoster, sizeof svooPoster, "%s", poster);
    svooDe = de ? *de : (GfxRect){ NV_TELA_W * 0.5f - 75.0f, 520.0f, 150.0f, 225.0f };
    svooQuer = 1;
  }
}

void ilha_atividade_ex(const char *texto, float progresso, const char *icone) {
  ilha_atividade(texto, progresso);
  if (!icone) return;
  atvV2 = 1;
  snprintf(atvIcone, sizeof atvIcone, "%s", icone);
}

void ilha_atividade(const char *texto, float progresso) {
  snprintf(atvTexto, sizeof atvTexto, "%s", texto ? texto : "");
  atvProg = progresso;
  atvV2 = 0; atvIcone[0] = 0;
  atvVisto = SDL_GetTicks();
  if (!atvVisto) atvVisto = 1;
}

void ilha_atividade_detalhes(const char *titulo, const char *texto) {
  snprintf(atvTitulo, sizeof atvTitulo, "%s", titulo ? titulo : "");
  snprintf(atvDetalhes, sizeof atvDetalhes, "%s", texto ? texto : "");
  atvTemCarga = 0;
}
void ilha_atividade_carga(const IlhaAtvCarga *c) {
  if (!c) { atvTemCarga = 0; return; }
  atvCarga = *c;
  atvCarga.etapa = atvDetalhes;
  atvTemCarga = 1;
}
int ilha_atividade_expansivel(void) { return atvDetalhes[0] && atvVisto && SDL_GetTicks() - atvVisto < 400u; }

static float relogioNu;
static unsigned relogioNuQ;
void ilha_relogio_nu(float k) { relogioNu = anim_clamp(k, 0.0f, 1.0f); relogioNuQ = anim_quadro_id; }
void ilha_relogio_visivel(int visivel) {
  relogioQuer = visivel;
  if (visivel) return;
  relogioFocado = 0;
  // O AVISO NAO DEPENDE DO RELOGIO: o toque armado nele segue ate o KEYUP.
  if (okPilula.alvo != OK_AVISO) ilha_ok_cancelar();
}
// O corpo da pilula na TV: $glass-island por cima do vidro borrado, na mesma
// dose da folha das perguntas (plrui_folha_leitura). Sem ela a pilula da Home
// pegava a cor da arte; nas pranchas ela le escura em qualquer fundo.
static void ilhaEscura(GfxRect r, float raio, float a) {
  if (layout_tv_ativo() && ajustes_vidro() && a > 0.002f) gfx_cor(r, raio, GFX_TOK_RGB(NV_C_GLASS_ISLAND), 0.58f * a);
}
static void desenharFocoRelogio(GfxRect r, float raio, float alpha) {
  // O aro sai com a pilula que cresce, em vez de sumir no primeiro quadro dela.
  alpha *= relogioFocoA * anim_clamp(1.0f - 4.0f * fmaxf(modalT, corpoT), 0.0f, 1.0f);
  if (!relogioQuer || alpha <= 0.002f) return;
  if (layout_tv_ativo())
    gfx_anel_fora(r, raio, 0.0f, NV_SP_ICON_LABEL + 2 * NV_FOCUS_RING_W,
                  GFX_TOK_RGB(NV_C_BG_NEUTRAL), alpha);
  gfx_anel_fora(r, raio, NV_SP_ICON_LABEL, NV_FOCUS_RING_W, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), alpha);
}
void ilha_relogio_focar(int foco) {
  relogioFocado = !!foco;
  if (!foco) ilha_ok_cancelar();
}
int ilha_relogio_focado(void) { return relogioFocado; }
void ilha_relogio_clicavel(int clicavel) { relogioCliquePermitido = clicavel != 0; }
void ilha_ponto_enquete(int aberto) { pontoEnquete = aberto ? 1 : 0; if (!pontoEnquete) pontoPediu = 0; }
int  ilha_ponto_pediu(void) { int p = pontoPediu; pontoPediu = 0; return p; }

void ilha_cartao(int qual, const IlhaCartao *c) {
  if (qual < 0 || qual >= ILHA_N_CARTOES) return;
  if (okPilula.alvo == OK_CARTAO && okPilula.cartao == qual &&
      (!c || strcmp(okPilula.chave, c->chave))) ilha_ok_cancelar();
  if (!c) { temCartao[qual] = 0; return; }
  cartoes[qual] = *c;
  temCartao[qual] = 1;
}

void ilha_cartao_invalidar(int qual) {
  if (qual < 0 || qual >= ILHA_N_CARTOES) return;
  if (okPilula.alvo == OK_CARTAO && okPilula.cartao == qual) ilha_ok_cancelar();
  temCartao[qual] = 0;
  memset(&cartoes[qual], 0, sizeof cartoes[qual]);
  if (cartaoVez == qual) cartaoVez = -1;
  // A pilula conserva uma copia durante a troca de conteudo. Ela tambem
  // pertence a quem saiu e nao pode dissolver sobre a tela da outra pessoa.
  if (mostraQual == qual) {
    if (mostra == M_CARTAO) { mostra = -1; conteudoA = 0.0f; mostraChave[0] = 0; }
    memset(&mostraC, 0, sizeof mostraC);
  }
  if (!modalAviso && !modalAtividade && modalQual == qual) {
    ilha_modal_fechar(1);
    memset(&modalC, 0, sizeof modalC);
  }
  if (pedido && pedidoQual == qual) {
    pedido = 0;
    memset(&pedidoC, 0, sizeof pedidoC);
  }
  if (qual == ILHA_VIVO) {
    voo = vooDissolve = vooAlvoOk = vooFade = 0; pousouEm = 0;
    vooArte[0] = vooCapa[0] = 0;
  }
}

// QUAL CARTAO E O DA VEZ. Com os dois, alternam a cada ILHA_ALTERNA_MS: a
// sessao interrompida e a estreia sao as duas "o que eu faco agora", e nenhuma
// deve esconder a outra para sempre. Um so: ele.
static int cartaoDaVez(Uint32 agora) {
  int q[ILHA_N_CARTOES], n = 0, i;
  for (i = 0; i < ILHA_N_CARTOES; i++) if (temCartao[i]) q[n++] = i;
  if (!n) { cartaoCiclo = -1; return -1; }
  if (!layout_tv_ativo()) return q[((agora - altBase) / ILHA_ALTERNA_MS) % (unsigned)n];
  if (okPilula.alvo == OK_CARTAO) {
    cartaoMudouEm = agora;
    return cartaoCiclo = okPilula.cartao;
  }
  if (cartaoCiclo < 0 || !temCartao[cartaoCiclo]) { cartaoCiclo = q[0]; cartaoMudouEm = agora; }
  if (!relogioQuer || coberta || temCur || atividadeViva(agora) || ilha_modal_visivel() || corpoT > 0.01f)
    cartaoMudouEm = agora;
  if (agora - cartaoMudouEm >= ILHA_ALTERNA_MS) {
    for (i = 0; q[i] != cartaoCiclo; i++) {}
    cartaoCiclo = q[(i + 1) % n];
    cartaoMudouEm = agora;
  }
  return cartaoCiclo;
}

int ilha_cartao_na_tela(void) { return relogioQuer && cartaoVez >= 0; }

int ilha_janela_suspensa(void) { return janelaSuspensa; }

void ilha_ciclo_evento(const SDL_Event *e) {
  // Uma janela minimizada pode ficar sem quadros até a restauração.
  // A perda já invalida o gesto. Na volta, descarte o tempo sem desenho.
  if (okgesto_perdeu_foco(e)) {
    ilha_ok_cancelar();
    modalOkTecla = 0;
    modalOkFoco = -1;
    janelaSuspensa = 1;
    d12.pausada = 1;
  } else if (e->type == SDL_APP_DIDENTERFOREGROUND ||
#if defined(NV_WEBOS) || defined(NV_TPK)
             // O relançamento nem sempre entrega um evento de janela.
             // Hosts TPK antigos só avisavam a pausa, sem a volta.
             (e->type == SDL_KEYDOWN && !e->key.repeat) ||
#endif
             (e->type == SDL_WINDOWEVENT &&
              (e->window.event == SDL_WINDOWEVENT_RESTORED ||
               e->window.event == SDL_WINDOWEVENT_SHOWN ||
               e->window.event == SDL_WINDOWEVENT_FOCUS_GAINED))) {
    if (janelaSuspensa) d12.pausada = 1;
    janelaSuspensa = 0;
  }
}

void ilha_coberta(int c) {
  coberta = c;
  if (c) ilha_ok_cancelar();
}

int ilha_rect(float *x, float *y, float *w, float *h) {
  if (!ultRectOk) return 0;
  *x = ultRect.x; *y = ultRect.y; *w = ultRect.w; *h = ultRect.h;
  return 1;
}

// Geometria da mini capa do F11-29, a mesma que desenharModal usa.
static GfxRect vivoCapa(GfxRect m) { return (GfxRect){ m.x + 28.0f, m.y + 88.0f, 168.0f, 96.0f }; }
// A capa no instante do Retomar: o modal ja recolhe quando o app consome o
// pedido, e e dali que o player cresce. Vale ate o fechar seco do app.
static GfxRect capaPedida;
static int capaPedidaOk;
int ilha_vivo_capa_rect(float *x, float *y, float *w, float *h) {
  GfxRect c;
  if (!modalAberto && capaPedidaOk) {
    *x = capaPedida.x; *y = capaPedida.y; *w = capaPedida.w; *h = capaPedida.h;
    return 1;
  }
  if (!modalAberto || modalAviso || modalAtividade || modalQual != ILHA_VIVO || !ultRectOk ||
      !layout_tv_ativo() || telefoneui_ativo()) return 0;
  c = vivoCapa(ultRect);
  *x = c.x; *y = c.y; *w = c.w; *h = c.h;
  return 1;
}

// --- o modal ---------------------------------------------------------------------
// ESTREIA: Assistir · Depois · Dispensar. O par aprovado em 02/10 era
// Assistir / Depois, com "Depois" recolhendo SEM marcar e o cartao ficando na
// pilula — e ficava ate a pessoa abrir a serie (dono, 06/10: "o lembrete de
// serie so sai se eu entrar na serie"). Agora "Depois" tira o cartao ate o app
// fechar e "Dispensar" tira de vez aquele episodio (ver ILHA_PEDIU_* em ilha.h).
// AMIGO: Ver tambem · Detalhes · Fechar, o A5 de oportunidades.md.
static int vivoRetida;
void ilha_vivo_retida_definir(int retida) { vivoRetida = retida; }
int ilha_retomar_focado(IlhaCartao *c) {
  if (!modalAberto || modalAviso || modalAtividade || modalQual != ILHA_VIVO || modalFoco != 0) return 0;
  if (c) *c = modalC;
  return 1;
}
static int modalAvisoLista(const IlhaModal *m) {
  return m->opcoes > 0 && m->nBotoes > m->opcoes && layout_tv_ativo() && !telefoneui_ativo();
}
static int nBotoes(void) {
  if (modalAtividade) return 1;
  if (modalAviso) return modalM.nBotoes < 1 ? 1 : modalM.nBotoes > ILHA_MODAL_BOTOES ? ILHA_MODAL_BOTOES : modalM.nBotoes;
  return modalQual == ILHA_JUNTOS ? 1 : 3;
}
static const char *rotuloBotao(int i) {
  if (modalAtividade) return i18n("Fechar");
  if (modalAviso) return modalM.botao[i];
  if (modalQual == ILHA_ESTREIA) return i == 0 ? i18n("Assistir") : i == 1 ? i18n("Depois") : i18n("Dispensar");
  if (modalQual == ILHA_JUNTOS) return i18n("Voltar à sessão");
  if (i == 0) return modalQual == ILHA_AMIGO ? i18n("Ver também") : i18n("Retomar");
  if (i == 1) return i18n("Detalhes");
  return i18n("Dispensar");   // a mesma palavra do menu do cartao "Retomar agora"
}
static int modalResumo(void);
static const char *iconeBotao(int i) {
  // o782PK: escolha unica (enquete). O circulo da opcao em foco vira o visto.
  if (modalAviso && i == modalFoco && !strcmp(modalM.botaoIcone[i], "aj_circle")) return "aj_check";
  if (modalAviso) return modalM.botaoIcone[i][0] ? modalM.botaoIcone[i] : NULL;
  if (i == 0) return modalQual == ILHA_JUNTOS && layout_tv_ativo() ? "aj_users" : layout_tv_ativo() ? "aj_play" : "play";
  if (modalQual == ILHA_ESTREIA) return i == 1 ? "aj_clock" : "aj_x";
  if (i == 1) return "aj_info";
  if (modalQual == ILHA_VIVO && i == 2) return "aj_x";
  if (i == 2 && modalResumo()) return "aj_x";
  return NULL;
}
static int modalTemSalvos(void) {
  if (modalAtividade) return 0;
  if (modalAviso) return modalM.salvos;
  if (modalQual == ILHA_JUNTOS) return 0;
  if (modalQual == ILHA_VIVO && layout_tv_ativo() && !telefoneui_ativo()) return 0;
  return 1;
}
static int modalEstiloBotao(int idx) {
  if (!modalAviso || idx < 0 || idx >= ILHA_MODAL_BOTOES) return MODAL21_BTN_NORMAL;
  return modalM.botaoEstilo[idx];
}
static int modalBotaoDesabilitado(int idx) {
  return modalEstiloBotao(idx) == MODAL21_BTN_DESABILITADO;
}
// A Folha de opcoes (I02): lista vertical, entao cima e baixo tambem andam.
static int modalLista(void) {
  return modalAviso && modalAvisoLista(&modalM);
}
// O botao da linha de cima (dir -1) ou de baixo (1) mais perto do foco; -1 = nao ha.
static int modalBotaoNaLinha(int dir) {
  int n = nBotoes(), melhor = -1;
  float md = 0.0f, cf = modalBotaoR[modalFoco].x + modalBotaoR[modalFoco].w * 0.5f;
  float yq = modalBotaoR[modalFoco].y + (float)dir * (MODAL21_BOTAO_H + MODAL21_BOTAO_GAP);
  for (int i = 0; i < n; i++) {
    float d = fabsf(modalBotaoR[i].x + modalBotaoR[i].w * 0.5f - cf);
    if (modalBotaoDesabilitado(i) || fabsf(modalBotaoR[i].y - yq) > 1.0f) continue;
    if (melhor < 0 || d < md) { melhor = i; md = d; }
  }
  return melhor;
}
// Os botoes do aviso em `w`: lado a lado quando cabem e, se nao, em mais linhas —
// uma opcao de voto nunca sai cortada. `dividir` = os de cada linha repartem a
// largura (a Pergunta). Devolve a altura do bloco.
static float modalBotoesLinhas(float x, float y, float w, int dividir, GfxRect *r) {
  float nat[ILHA_MODAL_BOTOES] = {0}, larg[ILHA_MODAL_BOTOES] = {0}, bx = x;
  int linha[ILHA_MODAL_BOTOES] = {0}, n = nBotoes(), nl;
  for (int i = 0; i < n; i++)
    nat[i] = larg[i] = fminf(w, modal21_botao_largura(rotuloBotao(i), dividir ? NULL : iconeBotao(i)));
  nl = modalAviso ? modal21_botoes_linhas(w, n, nat, linha) : 1;
  for (int i = 0, j; dividir && i < n; i = j) {
    for (j = i; j < n && linha[j] == linha[i]; j++) ;
    modal21_botoes_dividir(w, j - i, nat + i, larg + i);
  }
  for (int i = 0; i < n; i++) {
    if (i && linha[i] != linha[i - 1]) bx = x;
    r[i] = (GfxRect){ bx, y + (float)linha[i] * (MODAL21_BOTAO_H + MODAL21_BOTAO_GAP), larg[i], MODAL21_BOTAO_H };
    bx += larg[i] + MODAL21_BOTAO_GAP;
  }
  return (float)nl * (MODAL21_BOTAO_H + MODAL21_BOTAO_GAP) - MODAL21_BOTAO_GAP;
}
static void modalBotoesGuardar(const GfxRect *r, float alt) {
  memcpy(modalBotaoR, r, sizeof modalBotaoR);
  modalBotaoLinhas = alt > MODAL21_BOTAO_H + 1.0f ? 2 : 1;
}
static int modalPrimeiroHabilitado(int pref) {
  int n = nBotoes();
  if (pref >= 0 && pref < n && !modalBotaoDesabilitado(pref)) return pref;
  for (int i = 0; i < n; i++) if (!modalBotaoDesabilitado(i)) return i;
  return 0;
}

#ifdef NV_PLAYER_DEBUG
static void testePasso(void);
#endif
static void abrirCartao(int qual) {
#ifdef NV_TOUCH_UI
  modalToqueReiniciar();
#endif
  modalAtividade = 0;
  modalAberto = 1;
  modalAviso = 0;
  modalQual = qual;
  modalC = cartoes[qual];
  modalFoco = 0;
  modalDesde = SDL_GetTicks();
  memset(modalFocoA, 0, sizeof modalFocoA);
}

int ilha_modal_abrir(void) {
  if (modalAberto || !relogioQuer) return 0;
#ifdef NV_TOUCH_UI
  modalToqueReiniciar();
#endif
  modalAtividade = ilha_atividade_expansivel();
  if (layout_tv_ativo()) {
    if (temCur || mostra == M_AVISO) return 0;
    modalAtividade = mostra == M_ATIVIDADE && modalAtividade;
    if (!modalAtividade && (atividadeViva(SDL_GetTicks()) || mostra != M_CARTAO || mostraQual < 0 ||
        !temCartao[mostraQual] || strcmp(mostraC.chave, cartoes[mostraQual].chave))) return 0;
  }
  if (!modalAtividade && cartaoVez < 0) return 0;
  if (!modalAtividade) abrirCartao(layout_tv_ativo() ? mostraQual : cartaoVez);
  else { atvBarraA = 0.0f; modalAberto = 1; modalAviso = 0; modalFoco = 0; modalDesde = SDL_GetTicks(); memset(modalFocoA, 0, sizeof modalFocoA); }
  return 1;
}

static void abrirModalAviso(const char *chave, const IlhaModal *modal);
static int abrirDoAviso(void);
int ilha_aviso_abrir(void) { return abrirDoAviso(); }

// O AVISO NA TELA ABRE O SEU MODAL (AZUL/CH+ ou o clique): a pilula cresce
// dele e, em geral, o aviso sai da fila — respondido, ele nao volta quando o
// modal recolhe. A excecao opt-in e a confirmacao com Desfazer marcada com
// `voltarMantem`: ela fica na pilula ate um botao responder, porque Voltar so
// recolhe o modal. Com `cartao`, o modal e o do cartao (o episodio novo abre
// a estreia).
static int abrirDoAviso(void) {
  if (modalAberto || !temCur || !curAte) return 0;
  modalAtividade = 0;
  if (cur.cartao > 0 && cur.cartao <= ILHA_N_CARTOES && temCartao[cur.cartao - 1]) {
    abrirCartao(cur.cartao - 1);
    proximo();
    return 1;
  }
  // AVISO COM ACAO (a atualizacao: o cartao dela nasce da propria pilula):
  // quem pos decide, pelo contrato dos botoes do modal (ilha_aviso_pediu).
  if (cur.acao) {
    avPedido = 1;
    snprintf(avPedidoChave, sizeof avPedidoChave, "%s", cur.chave);
    proximo();
    return 1;
  }
  if (!cur.temModal) return 0;
  {
    int manter = cur.modal.voltarMantem;
    abrirModalAviso(cur.chave, &cur.modal);
    if (!manter) proximo();
  }
  return 1;
}

static void abrirModalAviso(const char *chave, const IlhaModal *modal) {
#ifdef NV_TOUCH_UI
  modalToqueReiniciar();
#endif
  float anterior = perguntaDiario() ? d12.folha.v : 0.0f;
  d12 = (PerguntaDiario){ .folha.v = anterior, .inicio = 1 };
  modalOkFoco = -1;
  modalAberto = 1;
  modalAviso = 1;
  modalAvisoMedido = 0;
  modalAtividade = 0;
  modalM = *modal;
  snprintf(modalChave, sizeof modalChave, "%s", chave);
  {
    int ini = modalM.focoInicial;
    if (!strncmp(chave, "juntos:c:", 9) && modalM.nBotoes >= 2 && ini == 0 && !layout_tv_ativo()) ini = 1;
    modalFoco = modalPrimeiroHabilitado(ini);
  }
  modalDesde = SDL_GetTicks();
  memset(modalFocoA, 0, sizeof modalFocoA);
}

int ilha_ponto_abrir(const char *chave, const IlhaModal *modal) {
  if (modalAberto || coberta || temCur || !pontoEnquete || !relogioQuer || mostra != M_RELOGIO) return 0;
  abrirModalAviso(chave, modal);
  return 1;
}

static int avisoInterativo(void) {
  int q = cur.cartao - 1;
  return cur.temModal || cur.acao || (relogioQuer && q >= 0 && q < ILHA_N_CARTOES && temCartao[q]);
}

// O ajuste do relogio vale para o relogio em repouso e os cartoes dele; o
// aviso na pilula aparece (e atende) com ele desligado tambem.
static int alvoOk(void) {
  Uint32 agora = SDL_GetTicks();
  if (modalAberto || coberta || !ultDesenho ||
      A <= 0.5f || modalT > 0.01f || corpoT > 0.01f) return OK_NADA;
  if (temCur) {
    if (!curAte || (Sint32)(agora - curAte) >= 0 || mostra != M_AVISO || cur.revisao != mostraA.revisao)
      return OK_NADA;
    return avisoInterativo() || ilha_tecla_central() ? OK_AVISO : OK_NADA;
  }
  if (!relogioQuer) return OK_NADA;
  if (atividadeViva(agora))
    return mostra == M_ATIVIDADE && ilha_atividade_expansivel() ? OK_ATIVIDADE : OK_NADA;
  if (mostra == M_CARTAO) {
    if (mostraQual >= 0 && temCartao[mostraQual] && !strcmp(mostraC.chave, cartoes[mostraQual].chave))
      return OK_CARTAO;
    return OK_NADA;
  }
  if (mostra != M_RELOGIO || cartaoVez >= 0) return OK_NADA;
  return pontoEnquete ? OK_PONTO : OK_SALVOS;
}

int ilha_ok_tem_acao(void) {
  int alvo = alvoOk();
  return alvo == OK_CARTAO || alvo == OK_ATIVIDADE || alvo == OK_PONTO ||
         (alvo == OK_AVISO && avisoInterativo());
}

int ilha_ok_aviso(void) { return alvoOk() == OK_AVISO && avisoInterativo(); }

void ilha_ok_armar(void) {
  ilha_ok_cancelar();
  okPilula.alvo = alvoOk();
  okPilula.desde = SDL_GetTicks();
  okPilula.cartao = mostraQual;
  okPilula.revisao = cur.revisao;
  snprintf(okPilula.chave, sizeof okPilula.chave, "%s", mostraC.chave);
}

int ilha_ok_soltar(void) {
  int alvo = okPilula.alvo == alvoOk() ? okPilula.alvo : OK_NADA;
  if (alvo == OK_AVISO && okPilula.revisao != cur.revisao) alvo = OK_NADA;
  ilha_ok_cancelar();
  if (alvo == OK_AVISO) {
    if (!abrirDoAviso() && ilha_tecla_central()) return ILHA_OK_CENTRAL;
  } else if (alvo == OK_ATIVIDADE || alvo == OK_CARTAO) ilha_modal_abrir();
  else if (alvo == OK_PONTO) pontoPediu = 1;
  else if (alvo == OK_SALVOS) return ILHA_OK_SALVOS;
  return ILHA_OK_CONSUMIDO;
}

void ilha_modal_fechar(int seco) {
  if (perguntaDiario() && modalAberto) d12.inicio = 1;
  modalAberto = 0;
  modalOkFoco = -1;
  if (seco) {
    modalT = 0.0f; modalV = 0.0f; fadeModal = (IlhaFade){0};
    modalAviso = 0; modalChave[0] = 0;
    capaPedidaOk = 0;
  }
}

int ilha_modal_aberto(void) { return modalAberto; }
int ilha_modal_visivel(void) {
  return modalAberto || (perguntaDiario() ? d12.folha.v > 0.0f : modalT > 0.01f);
}
int ilha_modal_teste_foco(void) { return modalAberto && perguntaPronta() ? modalFoco : -1; }

#ifdef NV_SHOT_HOOKS
const char *ilha_shot_modal_texto(void) {
  if (!modalAberto || !modalAviso) return "";
  return modalM.texto[0] ? modalM.texto : modalM.linha;
}
#endif

static void pedir(int o) {
  pedido = o; pedidoC = modalC; pedidoQual = modalQual;
  capaPedidaOk = 0;
  if (o == ILHA_PEDIU_TOCAR)
    capaPedidaOk = ilha_vivo_capa_rect(&capaPedida.x, &capaPedida.y, &capaPedida.w, &capaPedida.h);
}

int ilha_pediu(IlhaCartao *c, int *qual) {
  int o = pedido;
  if (!o) return 0;
  pedido = 0;
  if (c) *c = pedidoC;
  if (qual) *qual = pedidoQual;
  return o;
}

static void acionar(int i) {
  if (modalAtividade) { ilha_modal_fechar(0); return; }
  if (modalBotaoDesabilitado(i)) return;
  if (modalAviso) {
    // Quem pos o aviso decide o que o botao faz (ilha_aviso_pediu). O aviso
    // opt-in e o unico que ficou na pilula enquanto o modal estava aberto: um
    // botao o responde de vez; Voltar, que nao passa aqui, so recolhe.
    if (modalM.voltarMantem)
      retirarDaVezEFila(modalChave);
    avPedido = i + 1;
    snprintf(avPedidoChave, sizeof avPedidoChave, "%s", modalChave);
    ilha_modal_fechar(0);
    return;
  }
  if (i == 0) { pedir(ILHA_PEDIU_TOCAR); ilha_modal_fechar(0); }
  else if (modalQual == ILHA_ESTREIA && i == 1) {
    // "Depois": o cartao sai da pilula ate a proxima sessao (ilhacart_adiar).
    pedir(ILHA_PEDIU_DEPOIS);
    temCartao[modalQual] = 0;
    ilha_modal_fechar(0);
  }
  else if (i == 1) { pedir(ILHA_PEDIU_DETALHES); ilha_modal_fechar(0); }
  else {
    // "Fechar" tira o cartao: o modal recolhe para uma pilula que ja nao o tem.
    pedir(ILHA_PEDIU_DISPENSAR);
    temCartao[modalQual] = 0;
    ilha_modal_fechar(0);
  }
}

static void voltarModal(void) {
  if (modalAberto && perguntaDiario() && modalM.nBotoes == 2) acionar(1); // Agora não
  else ilha_modal_fechar(0);
}

static int teclaAzul(SDL_Keycode k, int sc) {
  return k == SDLK_s || sc == NV_SCANCODE_BLUE || sc == NV_SCANCODE_CH_UP || k == SDLK_PAGEUP;
}

int ilha_evento(const SDL_Event *e) {
  SDL_Keycode k;
  int sc;
  if (layout_tv_ativo()) {
    int id = okgesto_id(e);
    if (okgesto_perdeu_foco(e)) { modalOkTecla = 0; modalOkFoco = -1; }
    if (id && (modalAberto || modalOkTecla == id)) {
      if (e->type == SDL_KEYDOWN && !e->key.repeat && !modalOkTecla) {
        modalOkTecla = id;
        modalOkFoco = perguntaPronta() ? modalFoco : -1;
      } else if (e->type == SDL_KEYUP && modalOkTecla == id) {
        int confirmar = modalAberto && perguntaPronta() && modalOkFoco == modalFoco;
        modalOkTecla = 0;
        modalOkFoco = -1;
        if (confirmar) acionar(modalFoco);
      }
      return 1;
    }
  }
  if (!modalAberto) {
    if (layout_tv_ativo()) return 0;
    // AZUL/CH+ COM UM AVISO QUE TEM MODAL NA TELA: a pilula cresce dele. A
    // tecla da central (aviso sem modal) segue para avisos_evento.
    if (e->type == SDL_KEYDOWN && !e->key.repeat &&
        teclaAzul(e->key.keysym.sym, e->key.keysym.scancode) &&
        A > 0.5f && mostra == M_AVISO && abrirDoAviso())
      return 1;
    // VOLTAR NUM AVISO DISPENSAVEL: nao roda aqui. Este handler chega antes
    // das camadas que cobrem a pilula (avisos, spot, painel, player — ver a
    // ordem de desenho em app.c), e dispensar um aviso que ninguem esta
    // vendo engole o Voltar da camada ativa. Quem toca isso e
    // ilha_evento_dispensar, chamada DEPOIS de todas elas.
    // AZUL/CH+ COM A BOLINHA NO RELOGIO PARADO: reabre a enquete. Quem a tem
    // (enquete.c) le o pedido por ilha_ponto_pediu e poe o convite de novo.
    if (e->type == SDL_KEYDOWN && !e->key.repeat && pontoEnquete && relogioQuer &&
        teclaAzul(e->key.keysym.sym, e->key.keysym.scancode) &&
        A > 0.5f && mostra == M_RELOGIO) {
      pontoPediu = 1;
      return 1;
    }
    return 0;
  }
  if (e->type != SDL_KEYDOWN) return e->type == SDL_KEYUP;
  k = e->key.keysym.sym; sc = e->key.keysym.scancode;
  if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE ||
      sc == NV_SCANCODE_BACK || (k == SDLK_DELETE && perguntaDiario())) {
    voltarModal();
    return 1;
  }
  if (!perguntaPronta()) return 1;
  if (modalLista()) {
    if (k == SDLK_UP) k = SDLK_LEFT;
    else if (k == SDLK_DOWN) k = SDLK_RIGHT;
    else if (k == SDLK_LEFT || k == SDLK_RIGHT) return 1;
  }
  if (e->key.repeat && k != SDLK_LEFT && k != SDLK_RIGHT) return 1;
  if ((k == SDLK_UP || k == SDLK_DOWN) && modalAviso && modalBotaoLinhas > 1) {
    int cand = modalBotaoNaLinha(k == SDLK_UP ? -1 : 1);
    if (cand >= 0) { modalFoco = cand; modalOkFoco = -1; }
    return 1;
  }
  if (k == SDLK_LEFT) {
    int cand = modalFoco - 1;
    while (cand >= 0 && modalBotaoDesabilitado(cand)) cand--;
    if (cand >= 0 && cand != modalFoco) { modalFoco = cand; modalOkFoco = -1; }
    return 1;
  }
  // A DIREITA DO ULTIMO BOTAO (ou a AZUL de novo) e o painel de Salvos, que
  // nasce do proprio modal. A seta para o lado e o gesto natural: o painel
  // mora a direita da tela. So nos modais que mostram "Salvos ›".
  if (k == SDLK_RIGHT) {
    int nb = nBotoes(), cand = modalFoco + 1;
    while (cand < nb && modalBotaoDesabilitado(cand)) cand++;
    if (cand < nb && cand != modalFoco) { modalFoco = cand; modalOkFoco = -1; }
    else if (!modalAtividade && modalTemSalvos()) pedir(ILHA_PEDIU_SALVOS);
    return 1;
  }
  // A MESMA JANELA DE 400 ms do atalho em app.c: o controle manda a AZUL
  // segurada como KEYDOWNs separados, e o segundo levaria direto ao painel.
  if (k == SDLK_s || sc == NV_SCANCODE_BLUE) {
    if (modalAtividade) ilha_modal_fechar(0);
    else if (modalTemSalvos() && SDL_GetTicks() - modalDesde >= 400u) pedir(ILHA_PEDIU_SALVOS);
    return 1;
  }
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
    if (!modalBotaoDesabilitado(modalFoco)) acionar(modalFoco);
    return 1;
  }
  return 1;
}

// Magic Remote: passar por cima foca, o clique chega como OK (ponteiro.h).
static void pontFoco(int i, int b) {
  (void)b;
  if (modalAberto && perguntaPronta() && !modalBotaoDesabilitado(i) && modalFoco != i) {
    modalFoco = i; modalOkFoco = -1;
  }
}
static void pontAtivar(int i, int b) {
  (void)b;
  if (modalAberto && perguntaPronta() && !modalBotaoDesabilitado(i)) acionar(i);
}
static void pontFora(int a, int b) { (void)a; (void)b; voltarModal(); }
static void pontSalvos(int a, int b) { (void)a; (void)b; if (modalAberto) pedir(ILHA_PEDIU_SALVOS); }
// Magic Remote: o clique no relogio parado abre o painel de Salvos/Avisos
// (o mesmo pedido do modal; app.c o atende de qualquer tela fora do player).
static void pontRelogio(int a, int b) {
  (void)a; (void)b;
  pedido = ILHA_PEDIU_SALVOS; pedidoQual = -1; memset(&pedidoC, 0, sizeof pedidoC);
}
static void pontPilula(int a, int b) { (void)a; (void)b; ilha_modal_abrir(); }
static void pontAviso(int a, int b) { (void)a; (void)b; abrirDoAviso(); }

void ilha_ancorar(float x, float y, int daDireita) {
  ancDef = 1; ancX = x; ancY = y; ancDir = daDireita;
}

// Na TV ha UMA capsula: as medidas de relogiocap.h, em todas as telas. O medidor
// e os avisos continuam no compositor da Ilha e preservam a area do ponteiro.
/* Com o Sense na pilula (IDRAT/U6h8j/ZaJR6/x5FexH) os vaos em volta do fio e do
   disco sao os mesmos da capsula. */
#define SENSE_VAO    REL_GAP
static int clockProfile,clockSettings;

typedef struct { float padE, padD, vao, fioH, avatar, horaMin, h; } RelogioMed;
static RelogioMed relogioMed(void) {
  if (!layout_tv_ativo()) return (RelogioMed){ 22.0f, 22.0f, 18.0f, 20.0f, 38.0f, 0.0f, NV_ILHA_H };
  return (RelogioMed){ REL_PAD, REL_PAD, REL_GAP, REL_FIO, REL_AV, REL_VAGA, REL_H };
}
/* A hora: a da capsula na TV; fora dela o corpo de sempre. */
static TxtEstilo horaEstilo(void) { return layout_tv_ativo() ? rel_estilo() : TXT_PG_RELOGIO; }
/* A altura da pilula e onde ela mora, sem depender da tela aberta. */
static float pilH(void) { return layout_tv_ativo() ? REL_H : NV_ILHA_H; }
static float pilTopo(void) { return layout_tv_ativo() ? REL_TOPO : NV_ILHA_Y; }
static float pilMargemD(void) { return layout_tv_ativo() ? REL_MARGEM_D : NV_ILHA_MARGEM_D; }
/* O topo da folha que cresce da pilula em `y`: 4 px acima dela na TV. */
static float pilTopoFolha(float y) { return layout_tv_ativo() ? y - (REL_TOPO - MODAL21_FOLHA_TOPO) / gfx_escala_txt() : y; }
/* A vaga da hora: fixa na TV, para a pilula nao mudar de largura a cada minuto. */
static float horaVaga(float w) { return layout_tv_ativo() ? rel_vaga(w) : fmaxf(relogioMed().horaMin, w); }

void ilha_posicionar(int guia) {
  clockSettings = guia == 3;
  // Na TV toda tela mostra a mesma capsula, no mesmo canto, com o avatar.
  clockProfile = layout_tv_ativo() || guia == 2 || clockSettings;
  if (layout_tv_ativo())
    ilha_ancorar(NV_TELA_W - nv_inset_d - REL_MARGEM_D / gfx_escala_txt(),
                 nv_inset_t + REL_TOPO / gfx_escala_txt(), 1);
  else if (clockSettings) ilha_ancorar(NV_TELA_W - nv_inset_d - 32.0f / gfx_escala_txt(), nv_inset_t + 24.0f / gfx_escala_txt(), 1);
  else if (clockProfile) ilha_ancorar(48.0f / gfx_escala_txt(), 36.0f / gfx_escala_txt(), 0);
  else ilha_ancorar(NV_TELA_W - nv_inset_d - NV_ILHA_MARGEM_D / gfx_escala_txt(), nv_inset_t + NV_ILHA_Y / gfx_escala_txt(), 1);
}

// COM SINAL: quem renova a atividade chama SDL_GetTicks DEPOIS de o quadro ter
// pegado o seu `agora` (app.c pega no comeco do quadro), entao atvVisto pode
// estar 1-2 ms A FRENTE. Sem sinal, `agora - atvVisto` dava ~4 bilhoes e a
// atividade "morria" no quadro em que o milissegundo virava — a pilula
// alternava entre a atividade e o relogio (visto na captura do "Sincronizando
// a conta…", 02/10).
static int atividadeViva(Uint32 agora) {
  return atvVisto && atvTexto[0] && (Sint32)(agora - atvVisto) < 400;
}

int ilha_ocupada(void) { return temCur || atividadeViva(SDL_GetTicks()); }

// VOLTAR NUM AVISO DISPENSAVEL (o do Farol, issue 20): a pilula fecha ja, e
// quem o pos sabe (ilha_aviso_dispensado). app_evento chama isto DEPOIS de
// todas as camadas que se desenham por cima da ilha (avisos, cartoes,
// spotlight, paineis) e do player: um Voltar que nenhuma delas quis pode
// dispensar o aviso — mas so com a pilula na tela DE FATO (ultDesenho),
// nao atras do painel de Salvos, do cartao da atualizacao ou dentro dos
// primeiros quadros de uma tela opaca. Sem aviso dispensavel devolve 0 e o
// Voltar segue para a tela.
int ilha_evento_dispensar(const SDL_Event *e) {
  if (modalAberto || e->type != SDL_KEYDOWN || e->key.repeat) return 0;
  if (temCur && curAte && cur.dispensavel &&
      mostra == M_AVISO && !strcmp(mostraA.chave, cur.chave) && A > 0.5f &&
      ultDesenho && SDL_GetTicks() - ultDesenho < 250u &&
      (e->key.keysym.sym == SDLK_AC_BACK || e->key.keysym.sym == SDLK_ESCAPE ||
       e->key.keysym.sym == SDLK_BACKSPACE || e->key.keysym.scancode == NV_SCANCODE_BACK)) {
    avDispensou = 1;
    snprintf(avDispensouChave, sizeof avDispensouChave, "%s", cur.chave);
    proximo();
    return 1;
  }
  return 0;
}

// MOLA SUBAMORTECIDA (zeta 0,68): passa um pouco do alvo e volta, que e o
// "pulo" da Dynamic Island. As molas de anim.h sao criticas de proposito (sem
// repique) — aqui o repique E o efeito, e so na forma, nunca no texto.
// w mais baixo = mais devagar. Pilula ~0,45 s ate assentar; modal ~0,7 s
// (o dono achou 15 rad/s rapido demais: "ta abrindo muito rapido a ilha").
#define ILHA_MOLA_W   MOV_PILULA_W
#define ILHA_MOLA_Z   MOV_PILULA_Z
#define MODAL_MOLA_W  MOV_MODAL_W
#define MODAL_MOLA_Z  MOV_MODAL_Z
// A mola mora em movimento.h (a Central e o painel Social andam nela tambem).
static float molaIlhaWZ(float *v, float x, float alvo, float dt, float w, float z) {
  return mov_mola(v, x, alvo, dt, w, z);
}
static float molaIlha(float *v, float x, float alvo, float dt) {
  return molaIlhaWZ(v, x, alvo, dt, ILHA_MOLA_W, ILHA_MOLA_Z);
}

// A COR DO TIPO, que pinta o icone e a luz do canto. INFO e ACENTO saiam
// iguais (mapa.md, secao 10: "a diferenca existe so no nome"). Agora, como no
// mockup aprovado: INFO e NEUTRO (icone branco, luz branca, a mesma do relogio
// — e um estado, nao uma novidade), ACENTO leva a cor de destaque, OK o verde e
// ERRO o vermelho. Acento so para estado que pede olhar.
static void corDoTipo(int tipo, float *r, float *g, float *b) {
  if (layout_tv_ativo() && (tipo == ILHA_ERRO || tipo == ILHA_OK)) {
    unsigned c = tipo == ILHA_ERRO ? NV_C_STATUS_RED : NV_C_STATUS_GREEN;
    *r = GFX_TOK_R(c); *g = GFX_TOK_G(c); *b = GFX_TOK_B(c);
    return;
  }
  if (tipo == ILHA_ERRO) { *r = 1.0f; *g = 0.45f; *b = 0.42f; return; }
  if (tipo == ILHA_OK)   { *r = 0.40f; *g = 0.86f; *b = 0.56f; return; }
  if (tipo == ILHA_INFO) { *r = 0.95f; *g = 0.95f; *b = 0.94f; return; }
  ajustes_acento(r, g, b);
}

static const char *iconeDo(const Aviso *a) {
  if (a->icone[0]) return a->icone;
  if (a->tipo == ILHA_OK) return "check";
  if (a->tipo == ILHA_ERRO) return "aj_triangle-alert";
  return "sino";
}

// O minuto troca SECO (ver o topo): sem guardar o anterior, sem animacao.
static void atualizarHora(void) {
  time_t t = time(NULL);
  struct tm lt;
  if (t == horaSeg) return;
  horaSeg = t;
  if (!localtime_r(&t, &lt)) return;
  hora_tela(hora, sizeof hora, &lt);
}

#define PAD_E   22.0f
#define PAD_D   22.0f   // A27: island pad 22/22
#define ICONE   28.0f
#define VAO     12.0f
#define TECLA   38.0f
#define ROSTO   36.0f
#define MINI_W  30.0f
#define MINI_H  44.0f
#define DUO_SOBRE 8.0f          // a capa entra 8 px por cima do rosto
#define PONTO_VIVO 10.0f

// O PONTO DE ENQUETE. Na TV ele mora FORA da pilula, a esquerda (EZv63: disco
// escuro de 18 com o miolo de 10 no acento, a 4 da pilula; 16 com o aro do foco,
// wYHpz). Fora da TV segue dentro dela, depois da hora.
#define PONTO_ENQ_ARO 18.0f
#define PONTO_ENQ_VAO  4.0f
static float pontoEnqueteW(void) {
  if (!pontoEnquete) return 0.0f;
  return layout_tv_ativo() ? PONTO_ENQ_ARO + PONTO_ENQ_VAO : 12.0f + PONTO_ENQ;
}

// Largura da pilula em repouso, para o menu do topo reservar (TOPO_RELOGIO):
// a hora + o ponto de enquete + o MEDIDOR DE DESEMPENHO quando ligado — sem
// ele a barra do topo cobre a ilha que cresceu ~200 px a esquerda. Em Menor/
// Grande o corpo por baixo pode ser mais largo que a linha (Grande: GR_W).
float ilha_relogio_largura(void) {
  int ds = desempenho_forma();
  float w, bw, bh;
  atualizarHora();
  { RelogioMed m = relogioMed();
    w = m.padE + m.padD + horaVaga((float)txt_largura(horaEstilo(), hora));
    if (layout_tv_ativo()) w += m.vao * 2.0f + 1.0f + m.avatar; }
  w += pontoEnqueteW() + desempenho_linha_w(ds);
  desempenho_corpo_tam(ds, &bw, &bh);
  if (bw > w) w = bw;
  return w * gfx_escala_ui();
}

// --- a frase com enfase --------------------------------------------------------
// "Ana recomendou Fallout": o nome e o titulo em negrito (TXT_ILHA_FORTE, o
// mesmo corpo do TXT_BODY em Bold), o resto em Medium. Uma textura por trecho,
// lado a lado; o cache de text.c guarda cada uma. O teto de NV_ILHA_TEXTO_MAX
// vale para a frase inteira: o trecho que estoura e cortado com reticencias e
// o que vem depois nao entra.
//
// O ESPACO NA EMENDA: a textura de um trecho nao leva o espaco da ponta ("Você
// e " sai do rasterizador como "Você e"), entao o espaco que separa um trecho
// do outro e medido a parte (a largura de "a a" menos a de "aa") e somado aqui.
#define FRASE_TRECHOS 8
typedef struct { TxtLinha l[FRASE_TRECHOS]; float x[FRASE_TRECHOS]; int n; float w, h; } Frase;
static float larguraEspaco(void) {
  static float e = -1.0f;
  if (layout_tv_ativo()) return 5.0f;   // o espaco da Inter 22/500
  if (e < 0.0f) {
    e = (float)(txt_largura(TXT_BODY, "a a") - txt_largura(TXT_BODY, "aa"));
    if (e <= 0.0f) e = 7.0f;
  }
  return e;
}
static void fraseMontar(Frase *f, const char *s, float maxW) {
  const char *p = s;
  int forte = 0;
  float vao = 0.0f;
  f->n = 0; f->w = 0.0f; f->h = 0.0f;
  while (p && *p && f->n < FRASE_TRECHOS) {
    const char *q = strchr(p, ILHA_FORTE[0]);
    size_t len = q ? (size_t)(q - p) : strlen(p);
    const char *ini = p;
    if (len && *ini == ' ') { vao = larguraEspaco(); while (len && *ini == ' ') { ini++; len--; } }
    if (len) {
      char seg[240];
      TxtEstilo es = layout_tv_ativo() ? TXT_PAPEL_BODY_L : forte ? TXT_ILHA_FORTE : TXT_BODY;
      int fimEsp = 0;
      float resta;
      TxtLinha l;
      while (len && ini[len - 1] == ' ') { len--; fimEsp = 1; }
      if (len >= sizeof seg) len = sizeof seg - 1;
      memcpy(seg, ini, len); seg[len] = 0;
      if (f->n == 0) vao = 0.0f;
      resta = maxW - f->w - vao;
      if (resta < 8.0f) break;
      l = layout_tv_ativo() ? txt_linha(es, seg, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255)
                            : txt_linha(es, seg, 240, 242, 246, 255);
      if ((float)l.w > resta)
        l = layout_tv_ativo() ? txt_linha_corta(es, seg, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255, resta)
                              : txt_linha_corta(es, seg, 240, 242, 246, 255, resta);
      f->x[f->n] = f->w + vao;
      f->l[f->n++] = l;
      f->w += vao + (float)l.w;
      if ((float)l.h > f->h) f->h = (float)l.h;
      vao = fimEsp ? larguraEspaco() : 0.0f;
      if (f->w >= maxW - 1.0f) break;
    }
    if (!q) break;
    forte = !forte;
    p = q + 1;
  }
}
static void fraseDesenhar(const Frase *f, float x, float yc, float a) {
  int i;
  for (i = 0; i < f->n; i++)
    txt_desenhar_alpha(f->l[i], x + f->x[i], yc - (float)f->l[i].h * 0.5f, a);
}

// O ROSTO de 36 (ou o do modal): a foto, ou a inicial num disco com a cor da
// pessoa — rec_avatar, o MESMO desenho da aba Social, para a mesma pessoa ter
// a mesma cor nas duas superficies.
static void rostoEm(GfxRect r, const char *url, const char *nome, float a) {
  // A letra acompanha o disco: 15 Bold no de 28-36, 28 no de 64, 48 Bold no
  // de 150 (o mockup: 13-16/700, 26/700, 60/700).
  int es = r.w >= 100.0f ? TXT_TITULO3 : r.w == 56.0f && layout_tv_ativo() ? TXT_PAPEL_BODY_L : r.w >= 48.0f ? TXT_CALLOUT
         : r.w >= 44.0f && layout_tv_ativo() ? TXT_PAPEL_LABEL_S : TXT_MINI;
  rec_avatar_estilo(r, url, nome && nome[0] ? nome : "?", nome, a, es);
}
static void capaEm(GfxRect r, const char *url, float a) {
  // "-" = lugar de capa sem url (o duo do cartao do amigo): so o esqueleto.
  GLuint tex = url && url[0] && strcmp(url, "-") ? tex_obter_larg(url, r.w) : 0;
  if (tex) {
    gfx_tex_aspect_atual = tex_aspecto(url);
    gfx_rect(r, tex, GFX_CARD, 0.0f, 0.0f, 0.0f, 6.0f / r.h, 0, 0, 0, a);
    gfx_tex_aspect_atual = 0.0f;
  } else gfx_cor(r, 6.0f / r.h, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, a);
}
static int temRosto(const Aviso *v) { return v->rosto[0] || v->rostoNome[0]; }
// AVISO NA TV (K8uny, FQXVs, qjN8q): rosto de 40 e capa lado a lado com 12 de
// vao; rosto e capa entram a 8 da borda (a folga em volta na capsula de 56), o icone a 22; a direita sobram 26.
#define AV_ROSTO 40.0f
#define AV_PAD_LEAD 8.0f
#define AV_PAD_D 26.0f
static float avisoPadE(const Aviso *v) {
  return layout_tv_ativo() && (temRosto(v) || v->capa[0]) ? AV_PAD_LEAD : PAD_E;
}
static float avisoPadD(void) { return layout_tv_ativo() ? AV_PAD_D : PAD_D; }
static float larguraLead(const Aviso *v) {
  if (layout_tv_ativo() && temRosto(v)) return AV_ROSTO + (v->capa[0] ? VAO + MINI_W : 0.0f);
  if (temRosto(v) && v->capa[0]) return ROSTO + MINI_W - DUO_SOBRE;
  if (temRosto(v)) return ROSTO;
  if (v->capa[0]) return MINI_W;
  return ICONE;
}
// O "duo" (rosto + capa) e o rosto sozinho; a capa sozinha; ou o icone.
static void desenharLead(const Aviso *v, float x, float yc, float a) {
  float cr, cg, cb;
  if (layout_tv_ativo() && temRosto(v)) {
    rostoEm((GfxRect){ x, yc - AV_ROSTO * 0.5f, AV_ROSTO, AV_ROSTO }, v->rosto, v->rostoNome, a);
    if (v->capa[0]) capaEm((GfxRect){ x + AV_ROSTO + VAO, yc - MINI_H * 0.5f, MINI_W, MINI_H }, v->capa, a);
    return;
  }
  if (temRosto(v)) {
    GfxRect ro = { x, yc - ROSTO * 0.5f, ROSTO, ROSTO };
    if (v->capa[0]) {
      // O anel escuro em volta do rosto separa os dois onde a capa encosta.
      gfx_rect((GfxRect){ ro.x - 3.0f, ro.y - 3.0f, ROSTO + 6.0f, ROSTO + 6.0f }, 0, GFX_DISCO,
               0, 0, 0, 0, 0.055f, 0.058f, 0.068f, 0.9f * a);
    }
    rostoEm(ro, v->rosto, v->rostoNome, a);
    if (v->capa[0]) capaEm((GfxRect){ x + ROSTO - DUO_SOBRE, yc - MINI_H * 0.5f, MINI_W, MINI_H }, v->capa, a);
    return;
  }
  if (v->capa[0]) { capaEm((GfxRect){ x, yc - MINI_H * 0.5f, MINI_W, MINI_H }, v->capa, a); return; }
  corDoTipo(v->tipo, &cr, &cg, &cb);
  // A capa que voa (ilha_salvar) pousa AQUI: o icone nasce por baixo dela.
  // A capa em voo pousa NESTE lugar: o slot fica preenchido o tempo inteiro
  // (o icone nao some; a capa se dissolve sobre ele e sai no fim do voo).
  gfx_icone((GfxRect){ x, yc - ICONE * 0.5f, ICONE, ICONE }, iconeDo(v), cr, cg, cb,
            v->tipo == ILHA_INFO ? a * 0.86f : a);
  // A PRESENCA DO FAROL (ALMA 4): o ponto que respira no canto de cima do
  // icone, na cor do tipo, recortado do icone por um aro do material da
  // pilula (#121316 no solido). Animacoes reduzidas: parado, sem mola.
  if (v->ponto) {
    float p = v->ponto == ILHA_PONTO_ENQUETE || ajustes_animacoes_reduzidas() || anim_politica_reduzida ? 1.0f
              : 0.60f + 0.40f * sinf((float)SDL_GetTicks() * (6.2831853f / 1400.0f));
    float d = 9.0f, px = x + ICONE - d * 0.35f, py = yc - ICONE * 0.5f - d * 0.15f;
    float fr = 0.071f, fg = 0.075f, fb = 0.086f;          // #121316
    if (ajustes_vidro()) { fr = 0.055f; fg = 0.058f; fb = 0.068f; }
    gfx_rect((GfxRect){ px - 3.0f, py - 3.0f, d + 6.0f, d + 6.0f }, 0, GFX_DISCO,
             0, 0, 0, 0, fr, fg, fb, 0.92f * a);
    gfx_rect((GfxRect){ px - 3.0f, py - 3.0f, d + 6.0f, d + 6.0f }, 0, GFX_DISCO,
             0, 0, 0, 0, cr, cg, cb, 0.22f * a * p);
    gfx_cor((GfxRect){ px, py, d, d }, 0.5f, cr, cg, cb, a * (0.55f + 0.45f * p));
  }
}

// --- o aviso v2 (duas linhas / com marca) e a atividade v2 ------------------------
// Mockup ajustes-v2 (03/10), quadros v2-upd-aviso, v2-upd-em-dia, v2-upd-ilha e
// v2-upd-procurando. Os recuos sao os do mockup, e nao PAD_E/PAD_D: a largura
// devolvida ja desconta a diferenca, para alvoW = PAD_E + PAD_D + largura dar a
// pilula certa e o desenho centrar o bloco inteiro (recuos inclusos).
#define V2_AV_H   84.0f
#define V2_ATV_H  72.0f
#define ATV_PONTO 10.0f
#define V2_BARRA 180.0f
// A TECLA "OK" do aviso (K8uny): selo de 41 x 24, raio 8, 16/600, sem aro.
static float larguraTeclaAviso(const Aviso *v) {
  if (!layout_tv_ativo() || (!v->temModal && !v->cartao && !v->acao)) return TECLA;
  return (float)txt_largura(TXT_PAPEL_CAPTION_STRONG, i18n("OK")) + 2.0f * NV_SP_IN_BADGE;
}
static void desenharTeclaAviso(const Aviso *v, float x, float yc, float a) {
  if (!layout_tv_ativo() || (!v->temModal && !v->cartao && !v->acao)) {
    sintro_tecla_atalho(x, yc - TECLA * 0.5f, TECLA, a);
    return;
  }
  TxtLinha ok = txt_linha(TXT_PAPEL_CAPTION_STRONG, i18n("OK"), GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255);
  GfxRect chip = { x, yc - NV_SP_BLOCKS * 0.5f, larguraTeclaAviso(v), NV_SP_BLOCKS };
  gfx_cor(chip, 8.0f / chip.h, GFX_TOK_RGB(NV_C_GLASS_CHIP), GFX_TOK_A(NV_C_GLASS_CHIP) * a);
  txt_desenhar_alpha(ok, x + (chip.w - ok.w) * 0.5f, yc - ok.h * 0.5f, a);
}
static int avisoV2(const Aviso *v) { return v->titulo[0] || v->kicker[0]; }
static float v2PadE(const Aviso *v) { return v->titulo[0] ? 16.0f : 22.0f; }
#define V2_PAD_D 30.0f
// Verde e vermelho do mockup v2 (#4cc38a, #e5534b) para o disco e a marca.
static void corV2(int tipo, float *r, float *g, float *b) {
  if (tipo == ILHA_OK)   { *r = 0.298f; *g = 0.765f; *b = 0.541f; return; }
  if (tipo == ILHA_ERRO) { *r = 0.898f; *g = 0.325f; *b = 0.294f; return; }
  corDoTipo(tipo, r, g, b);
}
static float kickerV2(const char *s, float x, float y, float cr, float cg, float cb, float a) {
  char up[96];
  idioma_maiusc(up, sizeof up, s);
  return txt_tracking(TXT_AJ_CAPS13, up, (int)(cr * 255.0f), (int)(cg * 255.0f), (int)(cb * 255.0f),
                      x < 0.0f ? -10000.0f : x, y, x < 0.0f ? 0.0f : a, 2.0f);
}
typedef struct { TxtLinha t1, t2, dica; float kw; } LinhasV2;
// NA TV (dRqQn, Jo1Tn): o icone de 28 na cor do tipo, sem disco, e duas linhas,
// 22/600 em cima ("Em dia" ou o titulo) e 16/500 apagada embaixo.
static const char *iconeV2TV(const Aviso *v) {
  const char *ic = iconeDo(v);
  return v->tipo == ILHA_OK && !strcmp(ic, "check") ? "aj_circle-check" : ic;
}
static float larguraAvisoV2TV(const Aviso *v, LinhasV2 *L) {
  float w;
  memset(L, 0, sizeof *L);
  L->t1 = txt_linha_corta(TXT_PAPEL_BODY_L_STRONG, v->titulo[0] ? v->titulo : v->kicker,
                          GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255, NV_ILHA_TEXTO_MAX);
  L->t2 = txt_linha_corta(TXT_PAPEL_CAPTION, v->texto, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255, NV_ILHA_TEXTO_MAX);
  w = ICONE + VAO + (float)(L->t1.w > L->t2.w ? L->t1.w : L->t2.w);
  if (v->tecla) {
    L->dica = txt_linha(TXT_PAPEL_CAPTION, v->dica[0] ? v->dica : i18n("abre"), GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255);
    w += VAO + larguraTeclaAviso(v) + 6.0f + (float)L->dica.w;
  }
  return w + avisoPadD() - PAD_D;
}
static void desenharAvisoV2TV(const Aviso *v, GfxRect r, float a) {
  LinhasV2 L;
  float cw = larguraAvisoV2TV(v, &L), x = r.x + (r.w - cw - PAD_E - PAD_D) * 0.5f + PAD_E, yc = r.y + r.h * 0.5f;
  float cr, cg, cb;
  corDoTipo(v->tipo, &cr, &cg, &cb);
  gfx_icone((GfxRect){ x, yc - ICONE * 0.5f, ICONE, ICONE }, iconeV2TV(v), cr, cg, cb, a);
  x += ICONE + VAO;
  txt_desenhar_alpha(L.t1, x, yc - 10.0f - (float)L.t1.h * 0.5f, a);
  txt_desenhar_alpha(L.t2, x, yc + 15.0f - (float)L.t2.h * 0.5f, a * GFX_TOK_A(NV_C_GLASS_FG_66));
  if (v->tecla) {
    x += (float)(L.t1.w > L.t2.w ? L.t1.w : L.t2.w) + VAO;
    desenharTeclaAviso(v, x, yc, a);
    txt_desenhar_alpha(L.dica, x + larguraTeclaAviso(v) + 6.0f, yc - (float)L.dica.h * 0.5f, a * GFX_TOK_A(NV_C_GLASS_FG_66));
  }
}
static float larguraAvisoV2(const Aviso *v, LinhasV2 *L) {
  float disco = v->titulo[0] ? 56.0f : 40.0f, vao = v->titulo[0] ? 18.0f : 16.0f, col, w;
  if (layout_tv_ativo()) return larguraAvisoV2TV(v, L);
  memset(L, 0, sizeof *L);
  if (v->titulo[0]) {
    L->t1 = txt_linha_corta(TXT_G28B, v->titulo, 243, 242, 239, 255, NV_ILHA_TEXTO_MAX);
    L->t2 = txt_linha_corta(TXT_AJ_TEXTO, v->texto, 243, 242, 239, 255, NV_ILHA_TEXTO_MAX);
    col = (float)(L->t1.w > L->t2.w ? L->t1.w : L->t2.w);
  } else {
    float cr, cg, cb;
    corV2(v->tipo, &cr, &cg, &cb);
    L->kw = kickerV2(v->kicker, -1.0f, 0.0f, cr, cg, cb, 0.0f);
    L->t2 = txt_linha_corta(TXT_G28B, v->texto, 243, 242, 239, 255, NV_ILHA_TEXTO_MAX);
    col = (float)L->t2.w > L->kw ? (float)L->t2.w : L->kw;
  }
  w = disco + vao + col;
  if (v->tecla) {
    L->dica = txt_linha(TXT_AJ_TEXTO, v->dica[0] ? v->dica : i18n("abre"), 243, 242, 239, 255);
    w += 22.0f + TECLA + 10.0f + (float)L->dica.w;
  }
  return w + (v2PadE(v) - PAD_E) + (V2_PAD_D - PAD_D);
}
static void desenharAvisoV2(const Aviso *v, GfxRect r, float a) {
  LinhasV2 L;
  if (layout_tv_ativo()) { desenharAvisoV2TV(v, r, a); return; }
  float pe = v2PadE(v), tot = larguraAvisoV2(v, &L) + PAD_E + PAD_D;
  float x = r.x + (r.w - tot) * 0.5f + pe, yc = r.y + r.h * 0.5f, cr, cg, cb;
  float disco = v->titulo[0] ? 56.0f : 40.0f, ic = v->titulo[0] ? 26.0f : 22.0f;
  corV2(v->tipo, &cr, &cg, &cb);
  gfx_cor((GfxRect){ x, yc - disco * 0.5f, disco, disco }, 0.5f, cr, cg, cb,
          (v->tipo == ILHA_OK || v->tipo == ILHA_ERRO ? 0.18f : 0.22f) * a);
  gfx_icone((GfxRect){ x + (disco - ic) * 0.5f, yc - ic * 0.5f, ic, ic }, iconeDo(v), cr, cg, cb, a);
  x += disco + (v->titulo[0] ? 18.0f : 16.0f);
  if (v->titulo[0]) {
    txt_desenhar_alpha(L.t1, x, yc - 13.0f - (float)L.t1.h * 0.5f, a);
    txt_desenhar_alpha(L.t2, x, yc + 17.0f - (float)L.t2.h * 0.5f, a * 0.62f);
    x += (float)(L.t1.w > L.t2.w ? L.t1.w : L.t2.w);
  } else {
    TxtLinha k = txt_linha(TXT_AJ_CAPS13, "M", 255, 255, 255, 255);
    kickerV2(v->kicker, x, yc - 16.0f - (float)k.h * 0.5f, cr, cg, cb, a);
    txt_desenhar_alpha(L.t2, x, yc + 8.5f - (float)L.t2.h * 0.5f, a);
    x += (float)L.t2.w > L.kw ? (float)L.t2.w : L.kw;
  }
  if (v->tecla) {
    x += 22.0f;
    desenharTeclaAviso(v, x, yc, a);
    txt_desenhar_alpha(L.dica, x + TECLA + 10.0f, yc - (float)L.dica.h * 0.5f, a * 0.60f);
  }
}

typedef struct { Frase f; TxtLinha meta, mais, abre, hora; int nMais; } LinhasAviso;
// P-19 (sGVST): frase, 48, hora em 28, fio e avatar com as medidas do relogio.
#define AV_HORA_VAO 48.0f
static int avisoComHora(const Aviso *v) { return v->comHora && relogioQuer && layout_tv_ativo(); }
static float avisoHoraW(const TxtLinha *t) {
  RelogioMed med = relogioMed();
  return AV_HORA_VAO + fmaxf(med.horaMin, (float)t->w) + 2.0f * med.vao + 1.0f + med.avatar + med.padD - avisoPadD();
}
static void avisoHoraDesenhar(const TxtLinha *t, float x, float yc, float a) {
  RelogioMed med = relogioMed();
  x += AV_HORA_VAO;
  txt_desenhar_alpha(*t, x, yc - (float)t->h * 0.5f, a);
  x += fmaxf(med.horaMin, (float)t->w) + med.vao;
  gfx_cor((GfxRect){ x, yc - med.fioH * 0.5f, 1.0f, med.fioH }, 0.0f,
          GFX_TOK_RGB(NV_C_GLASS_SEG_ON), GFX_TOK_A(NV_C_GLASS_SEG_ON) * a);
  menu_avatar(x + 1.0f + med.vao, yc - med.avatar * 0.5f, med.avatar, a);
}
// Largura do aviso (sem o recuo) e as linhas dele. `nMais` = quantos esperam.
static float larguraAviso(const Aviso *v, int nMais, LinhasAviso *L) {
  float w = larguraLead(v) + VAO;
  if (avisoV2(v)) { LinhasV2 L2; memset(L, 0, sizeof *L); return larguraAvisoV2(v, &L2); }
  memset(&L->meta, 0, sizeof L->meta); memset(&L->mais, 0, sizeof L->mais);
  memset(&L->abre, 0, sizeof L->abre);
  fraseMontar(&L->f, v->texto, NV_ILHA_TEXTO_MAX);
  w += L->f.w;
  if (layout_tv_ativo()) {
    // K8uny: frase, 12, tecla OK, 6, "abre", 12, "+N" (selo de 28).
    w += avisoPadE(v) - PAD_E + avisoPadD() - PAD_D;
    if (v->meta[0]) {
      L->meta = txt_linha(TXT_PAPEL_CAPTION, v->meta, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255);
      w += VAO + (float)L->meta.w;
    }
    if (v->vivo) w += VAO + PONTO_VIVO;
    if (v->tecla) {
      L->abre = txt_linha(TXT_PAPEL_CAPTION, v->dica[0] ? v->dica : i18n("abre"), GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255);
      w += VAO + larguraTeclaAviso(v) + 6.0f + (float)L->abre.w;
    }
    L->nMais = nMais >= 2 ? nMais : 0;
    if (L->nMais) {
      char b[12];
      snprintf(b, sizeof b, "+%d", L->nMais);
      L->mais = txt_linha(TXT_PAPEL_CAPTION_STRONG, b, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255);
      w += VAO + (float)L->mais.w + 2.0f * NV_SP_FLOW00_CAPTION;
    }
    if (avisoComHora(v)) {
      L->hora = txt_linha(horaEstilo(), hora, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255);
      w += avisoHoraW(&L->hora);
    }
    return w;
  }
  if (v->meta[0]) {
    L->meta = txt_linha(TXT_CAPTION2, v->meta, 176, 180, 190, 255);
    w += VAO + (float)L->meta.w;
  }
  if (v->vivo) w += VAO + PONTO_VIVO;
  // "+N": SO COM DOIS OU MAIS esperando (mockup: "com mais de um esperando,
  // aparece +N"). Um so esperando entra logo depois e nao precisa de anuncio.
  L->nMais = nMais >= 2 ? nMais : 0;
  if (L->nMais) {
    char b[12];
    snprintf(b, sizeof b, "+%d", L->nMais);
    L->mais = txt_linha(TXT_MINI, b, 206, 206, 203, 255);
    w += 16.0f + ((float)L->mais.w + 16.0f < 30.0f ? 30.0f : (float)L->mais.w + 16.0f);
  }
  if (v->tecla) {
    // `dica` troca o "abre" (o Farol: "abre o Farol", ja traduzido).
    L->abre = txt_linha(TXT_CAPTION2, v->dica[0] ? v->dica : i18n("abre"), 176, 180, 190, 255);
    w += 18.0f + TECLA + 8.0f + (float)L->abre.w;
  }
  return w;
}

static void desenharAviso(const Aviso *v, GfxRect r, float a) {
  LinhasAviso L;
  float cw;
  if (avisoV2(v)) { desenharAvisoV2(v, r, a); return; }
  cw = larguraAviso(v, esperando(), &L);
  float x = r.x + (r.w - cw) * 0.5f, yc = r.y + r.h * 0.5f;
  if (layout_tv_ativo()) {
    const float apagado = a * GFX_TOK_A(NV_C_GLASS_FG_66);
    x += avisoPadE(v) - PAD_E;
    desenharLead(v, x, yc, a);
    x += larguraLead(v) + VAO;
    fraseDesenhar(&L.f, x, yc, a);
    x += L.f.w;
    if (v->meta[0]) {
      txt_desenhar_alpha(L.meta, x + VAO, yc - (float)L.meta.h * 0.5f, apagado);
      x += VAO + (float)L.meta.w;
    }
    if (v->vivo) {
      gfx_cor((GfxRect){ x + VAO, yc - PONTO_VIVO * 0.5f, PONTO_VIVO, PONTO_VIVO }, 0.5f, GFX_TOK_RGB(NV_C_V3_ERRO), a);
      x += VAO + PONTO_VIVO;
    }
    if (v->tecla) {
      x += VAO;
      desenharTeclaAviso(v, x, yc, a);
      x += larguraTeclaAviso(v) + 6.0f;
      txt_desenhar_alpha(L.abre, x, yc - (float)L.abre.h * 0.5f, apagado);
      x += (float)L.abre.w;
    }
    if (L.nMais) {
      GfxRect mais = { x + VAO, yc - 14.0f, (float)L.mais.w + 2.0f * NV_SP_FLOW00_CAPTION, 28.0f };
      gfx_cor(mais, 0.5f, GFX_TOK_RGB(NV_C_GLASS_SEG_ON), GFX_TOK_A(NV_C_GLASS_SEG_ON) * a);
      txt_desenhar_alpha(L.mais, mais.x + NV_SP_FLOW00_CAPTION, yc - (float)L.mais.h * 0.5f, a);
      x += VAO + mais.w;
    }
    if (avisoComHora(v)) avisoHoraDesenhar(&L.hora, x, yc, a);
    return;
  }
  desenharLead(v, x, yc, a);
  x += larguraLead(v) + VAO;
  fraseDesenhar(&L.f, x, yc, a);
  x += L.f.w;
  if (v->meta[0]) {
    x += VAO;
    txt_desenhar_alpha(L.meta, x, yc - (float)L.meta.h * 0.5f, a);
    x += (float)L.meta.w;
  }
  if (v->vivo) {
    x += VAO;
    gfx_cor((GfxRect){ x, yc - PONTO_VIVO * 0.5f, PONTO_VIVO, PONTO_VIVO }, 0.5f, GFX_TOK_RGB(NV_C_V3_ERRO), a);
    x += PONTO_VIVO;
  }
  if (v->tecla) {
    x += 18.0f;
    desenharTeclaAviso(v, x, yc, a);
    txt_desenhar_alpha(L.abre, x + TECLA + 8.0f, yc - (float)L.abre.h * 0.5f, a);
    x += TECLA + 8.0f + (float)L.abre.w;
  }
  if (L.nMais) {
    // O "+N" e a ULTIMA coisa da linha, depois do "(OK) opens" (mockups
    // K8uny e SqP1K do lote 5): contador na ponta direita da pilula.
    float cwM = (float)L.mais.w + 16.0f < 30.0f ? 30.0f : (float)L.mais.w + 16.0f;
    x += 16.0f;
    gfx_cor((GfxRect){ x, yc - 13.0f, cwM, 26.0f }, 0.5f, 1.0f, 1.0f, 1.0f, 0.12f * a);
    txt_desenhar_alpha(L.mais, x + (cwM - (float)L.mais.w) * 0.5f, yc - (float)L.mais.h * 0.5f, a);
  }
}

// Largura do relogio e da atividade (sem o recuo), e as linhas deles. O
// sufixo " · Details" da pilula de atividade e medido aqui e desenhado em
// desenharConteudo — medida e desenho sempre no mesmo quadro.
static TxtLinha atvDetLinha;
static float atvDetalhesW;
// O PEDIDO DO SENSE NA PILULA (Fluxo 04 I1/I2): marca do Sense + o pedido
// (pensando) ou o resumo com o chip OK (pronto), ou a nuvem cortada (erro),
// antes da hora, com o divisor. A hora e o avatar ficam onde estavam.
extern __attribute__((weak)) int senseui_ilha_estado(char *txt, size_t tam);
static int senseEst;
static char senseTxt[120];
static TxtLinha senseLin;
/* Medidas das pranchas I1/I2 (export de 22/12): marca de 32 (Feito e Erro: disco
   de 40), 14 ate o texto 22/600; 44 ate a capsula de 36 (OK, Desfazer; 18/600 com
   14 de recuo) ou 28 ate o fio; 14 de cada lado do fio. */
#define SENSE_MARCA    32.0f
#define SENSE_DISCO    40.0f
#define SENSE_TXT_FIO  28.0f
#define SENSE_TXT_CAPS 44.0f
#define SENSE_CAPS_H   36.0f
#define SENSE_CAPS_PAD 14.0f
static SenseLuz senseLuz;
static TxtLinha senseCaps;     /* rotulo da capsula do estado */
static float sensePreW;        /* largura do trecho antes da hora, medida por ultimo */
static float senseCapsula(float x, float yc, float a) {
  float w = SENSE_CAPS_PAD * 2.0f + (float)senseCaps.w;
  GfxRect c = { x, yc - SENSE_CAPS_H * 0.5f, w, SENSE_CAPS_H };
  /* $glass-seg-on; com a ilha focada (Cima ate ela) a capsula acende */
  gfx_cor(c, 0.5f, GFX_TOK_RGB(NV_C_GLASS_SEG_ON), GFX_TOK_A(NV_C_GLASS_SEG_ON) * anim_mistura(0.92f, 1.8f, relogioFocoA) * a);
  gfx_anel(c, 0.5f, 1.0f, GFX_TOK_RGB(NV_C_GLASS_SEG_ON), GFX_TOK_A(NV_C_GLASS_SEG_ON) * a);
  txt_desenhar_alpha(senseCaps, x + SENSE_CAPS_PAD, yc - (float)senseCaps.h * 0.5f, a);
  return w;
}
static void senseFio(float x, float yc, float a) {
  if (relogioQuer) gfx_cor((GfxRect){ x + SENSE_VAO, yc - REL_FIO * 0.5f, 1.0f, REL_FIO }, 0.0f,
                           GFX_TOK_RGB(NV_C_GLASS_SEG_ON), GFX_TOK_A(NV_C_GLASS_SEG_ON) * a);
}
static void senseFeito(float x, float yc, float a) {
  /* o simbolo fecha em disco em 420 ms e o certo se desenha de 160 a 500 */
  float pos[2] = { 0.0f, 1.0f }, t = ajustes_animacoes_reduzidas() ? 9.0f : senseLuz.t;
  float k = t >= 0.42f ? 1.0f : 1.0f - expf(-9.0f * t) * cosf(14.0f * t), d = SENSE_DISCO * k, m = x + SENSE_DISCO * 0.5f;
  float risco = anim_clamp((t - 0.16f) / 0.34f, 0.0f, 1.0f);
  unsigned al = (unsigned)(255.0f * (a > 1.0f ? 1.0f : a));
  unsigned cor[2] = { 0x12F2FF00u | al, 0x3DDC8400u | al };
  if (d > 1.0f) gfx_degrade((GfxRect){ m - d * 0.5f, yc - d * 0.5f, d, d }, d * 0.5f, 1, 2, pos, cor);
  if (risco > 0.0f) {
    GfxRecorteAnt ant = gfx_recorte_dentro(x + 8.0f, yc - 12.0f, 24.0f * risco, 24.0f);
    gfx_icone((GfxRect){ x + 8.0f, yc - 12.0f, 24.0f, 24.0f }, "aj_check", GFX_TOK_RGB(NV_C_BG_NEUTRAL), a);
    gfx_recorte_voltar(ant);
  }
  x += SENSE_DISCO + SENSE_VAO;
  txt_desenhar_alpha(senseLin, x, yc - (float)senseLin.h * 0.5f, a);
  x += (float)senseLin.w + SENSE_TXT_CAPS;
  x += senseCapsula(x, yc, a);
  senseFio(x, yc, a);
}
static float sensePrefixoW(void) {
  float w, fio = relogioQuer ? SENSE_VAO + 1.0f + SENSE_VAO : 0.0f;
  senseEst = senseui_ilha_estado ? senseui_ilha_estado(senseTxt, sizeof senseTxt) : 0;
  if (!senseEst || senseEst == 4) return sensePreW = 0.0f;
  if (senseEst == 3) return sensePreW = SENSE_DISCO + fio;
  senseLin = txt_linha_corta(TXT_PA_CAP, senseTxt, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, senseEst == 5 ? 270.0f : 310.0f);   /* 22/600 */
  w = (senseEst == 5 ? SENSE_DISCO : SENSE_MARCA) + SENSE_VAO + (float)senseLin.w;
  if (senseEst == 1) return sensePreW = w + (relogioQuer ? fio + SENSE_TXT_FIO - SENSE_VAO : 0.0f);
  senseCaps = txt_linha(TXT_PA_KBD, senseEst == 5 ? i18n("Desfazer") : "OK", GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
  return sensePreW = w + SENSE_TXT_CAPS + SENSE_CAPS_PAD * 2.0f + (float)senseCaps.w + fio;
}
// A LUZ E O SIMBOLO (senseluz.h): cada estado e um conjunto de medidas e a luz
// caminha de um para o outro. Reduzido: parada, com troca de 120 ms.
static Uint32 senseLuzEm;
// Um passo por quadro desenhado: o estado do pedido vira o estado da luz.
static void senseLuzAndar(void) {
  static const SenseLuzEstado MAPA[6] = { SL_REPOUSO, SL_PENSANDO, SL_PRONTO, SL_ERRO, SL_OUVINDO, SL_FEITO };
  Uint32 agora = SDL_GetTicks();
  SenseLuzEstado e = MAPA[senseEst >= 0 && senseEst < 6 ? senseEst : 0];
  if (!senseLuzEm || agora - senseLuzEm > 1000u) sense_luz_zera(&senseLuz);   /* voltou a aparecer */
  if (e != senseLuz.estado) sense_luz_estado(&senseLuz, e, 0.0f);
  sense_luz_passo(&senseLuz, senseLuzEm ? (float)(agora - senseLuzEm) / 1000.0f : 0.0f, 0.0f, ajustes_animacoes_reduzidas());
  senseLuzEm = agora ? agora : 1u;
}
static void senseGlifo(float x, float yc, float a) {
  int red = ajustes_animacoes_reduzidas();
  float u = red ? 1.0f : fminf(1.0f, senseLuz.t / 0.24f);
  GfxRect m = { x, yc - SENSE_MARCA * 0.5f, SENSE_MARCA, SENSE_MARCA };
  /* o simbolo so entra uma vez; de Pensando para Pronto ele fica */
  if (senseLuz.veio == SL_REPOUSO) a *= u * u * (3.0f - 2.0f * u);
  if (sense_marca_desenhar(&senseLuz, m, red, a)) return;
  gfx_cor(m, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_5C80F2), a);
  gfx_icone((GfxRect){ x + 6.0f, yc - 10.0f, 20.0f, 20.0f }, "aj_sparkle", 1, 1, 1, a);
}
static void sensePrefixo(float x, float yc, float a) {
  if (!senseEst) return;
  if (senseEst == 5) { senseFeito(x, yc, a); return; }
  if (senseEst == 4) { senseGlifo(x, yc, a); return; }   /* relogio desligado: so o glifo */
  if (senseEst == 3) {
    gfx_cor((GfxRect){ x, yc - SENSE_DISCO * 0.5f, SENSE_DISCO, SENSE_DISCO }, 0.5f, 1, 1, 1, 0.08f * a);
    gfx_icone((GfxRect){ x + 8.0f, yc - 12.0f, 24.0f, 24.0f }, "aj_cloud-off", GFX_TOK_RGB(NV_C_GLASS_FG), 0.878f * a);
    senseFio(x + SENSE_DISCO, yc, a);
    return;
  }
  senseGlifo(x, yc, a);
  x += SENSE_MARCA + SENSE_VAO;
  txt_desenhar_alpha(senseLin, x, yc - (float)senseLin.h * 0.5f, a);
  x += (float)senseLin.w;
  if (senseEst == 2) {
    x += SENSE_TXT_CAPS;
    x += senseCapsula(x, yc, a);
  } else x += SENSE_TXT_FIO - SENSE_VAO;
  senseFio(x, yc, a);
}
/* O rosto depois da hora: o do relogio com perfil e, na TV, sempre que o Sense
   esta na pilula (IDRAT, U6h8j, ZaJR6, x5FexH, aFASq, ZrH5R). */
static int relogioSenseTv(void) { return layout_tv_ativo() && relogioQuer && senseEst && senseEst != 4; }
static float relogioRostoW(void) {
  if (relogioSenseTv()) return SENSE_VAO + REL_AV;
  if (!clockProfile) return 0.0f;
  if (!layout_tv_ativo()) return 54.0f;
  { RelogioMed m = relogioMed(); return m.vao * 2.0f + 1.0f + m.avatar; }
}
static float larguraConteudo(int m, TxtLinha *t1, TxtLinha *t2) {
  float w;
  t1->w = t1->h = 0; t2->w = t2->h = 0;
  if (m == M_RELOGIO) {
    // Um corpo so em todas as telas (relogiocap.h na TV).
    RelogioMed med = relogioMed();
    if (layout_tv_ativo()) *t1 = txt_linha(horaEstilo(), hora, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255);
    else *t1 = txt_linha(horaEstilo(), hora, 244, 245, 248, 255);
    { float pw = sensePrefixoW();
      // Relogio desligado com o Sense na pilula: sem hora, enquete nem perfil;
      // a escuta (4) guarda a medida virtual de repouso para a faixa.
      if (!relogioQuer && senseEst && senseEst != 4) return pw; }
    float miolo = med.padE + med.padD - PAD_E - PAD_D + horaVaga((float)t1->w) + relogioRostoW();
    return sensePreW + miolo + (layout_tv_ativo() ? 0.0f : pontoEnqueteW());
  }
  if (layout_tv_ativo()) {
    // Fluxo 09: 22/500 nas tres formas. Sem icone (BLP7i) so o texto; com icone
    // (yJuTi) 28 + texto + porcentagem 16/600 e o trilho de 180 x 6 sob o texto;
    // a da Home (J7lfYx) leva o ponto branco e " · Detalhes" no mesmo corpo.
    w = avisoPadD() - PAD_D;
    *t1 = txt_linha_corta(TXT_PAPEL_BODY_L, atvTexto, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255, NV_ILHA_TEXTO_MAX);
    if (atvIcone[0]) w += ICONE + VAO;
    else if (!atvV2) w += ATV_PONTO + VAO;
    w += atvIcone[0] && atvProg >= 0.0f ? fmaxf((float)t1->w, V2_BARRA) : (float)t1->w;
    if (atvProg >= 0.0f) {
      char n[8];
      snprintf(n, sizeof n, "%d%%", (int)(atvProg * 100.0f + 0.5f));
      *t2 = txt_linha(TXT_PAPEL_CAPTION_STRONG, n, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
      w += VAO + (float)t2->w;
    }
    atvDetLinha.w = atvDetLinha.h = 0; atvDetalhesW = 0.0f;
    if (!atvV2 && ilha_atividade_expansivel()) {
      char det[48];
      snprintf(det, sizeof det, "· %s", i18n("Detalhes"));
      atvDetLinha = txt_linha(TXT_PAPEL_BODY_L, det, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255);
      atvDetalhesW = VAO + (float)atvDetLinha.w;
      w += atvDetalhesW;
    }
    return w;
  }
  if (atvV2) {
    // v2: recuo de 30 dos dois lados (a diferenca para PAD_E/PAD_D entra aqui).
    float extra = (30.0f - PAD_E) + (30.0f - PAD_D);
    if (!atvIcone[0]) {
      *t1 = txt_linha_corta(TXT_G28B, atvTexto, 243, 242, 239, 255, NV_ILHA_TEXTO_MAX);
      return 12.0f + 16.0f + (float)t1->w + extra;
    }
    *t1 = txt_linha_corta(TXT_G26B, atvTexto, 243, 242, 239, 255, NV_ILHA_TEXTO_MAX);
    w = 24.0f + 18.0f + (float)t1->w;
    if (atvProg >= 0.0f) {
      char n[8];
      snprintf(n, sizeof n, "%d%%", (int)(atvProg * 100.0f + 0.5f));
      *t2 = txt_linha(TXT_ILHA_CORPO, n, 243, 242, 239, 255);
      w += 18.0f + (float)t2->w;   // o trilho vai embaixo, na largura toda
    }
    return w + extra;
  }
  *t1 = txt_linha_corta(TXT_BODY, atvTexto, 236, 238, 244, 255, NV_ILHA_TEXTO_MAX);
  w = 12.0f + VAO + (float)t1->w;
  if (atvProg >= 0.0f) {
    char n[8];
    snprintf(n, sizeof n, "%d%%", (int)(atvProg * 100.0f + 0.5f));
    *t2 = txt_linha(TXT_CAPTION2, n, 176, 180, 190, 255);
    w += 14.0f + (float)t2->w;
  }
  return w;
}

// O MINUTO QUE VIRA: so os digitos que mudaram trocam (saem em 80 ms, entram em
// 160 ms subindo 6 px); o resto da hora nao se mexe. Sao as duas linhas inteiras
// com recorte, para o texto parado ser o mesmo pixel de sempre.
static void horaViva(TxtLinha nova, float x, float y, float a, Uint32 agora) {
  static char atual[sizeof hora], velha[sizeof hora];
  static Uint32 em, visto;
  static int n;
  int red = anim_politica_reduzida || ajustes_animacoes_reduzidas();
  if (strcmp(atual, hora)) {
    em = visto && agora - visto < 200u && strlen(atual) == strlen(hora) ? agora : 0;
    snprintf(velha, sizeof velha, "%s", atual);
    snprintf(atual, sizeof atual, "%s", hora);
    for (n = 0; atual[n] && atual[n] == velha[n]; n++) ;
  }
  visto = agora;
  float t = em ? (float)(agora - em) / 1000.0f : 1.0f;
  if (t >= CONTEUDO_SAI_S + CONTEUDO_ENTRA_S) { txt_desenhar_alpha(nova, x, y, a); return; }
  char pre[sizeof hora];
  snprintf(pre, sizeof pre, "%.*s", n, atual);
  float px = n ? (float)txt_largura(horaEstilo(), pre) : 0.0f, h = (float)nova.h;
  GfxRecorteAnt ant = gfx_recorte_dentro(x, y, px, h);
  txt_desenhar_alpha(nova, x, y, a);
  gfx_recorte_voltar(ant);
  int sai = t < CONTEUDO_SAI_S;
  float u = sai ? t / CONTEUDO_SAI_S : anim_suave((t - CONTEUDO_SAI_S) / CONTEUDO_ENTRA_S);
  TxtLinha l = sai ? txt_linha(horaEstilo(), velha, 255, 255, 255, 255) : nova;
  ant = gfx_recorte_dentro(x + px, y, (float)l.w - px + 4.0f, h);
  txt_desenhar_alpha(l, x, y + (red ? 0.0f : sai ? -6.0f * u : 6.0f * (1.0f - u)), a * (sai ? 1.0f - u : u));
  gfx_recorte_voltar(ant);
}

static void desenharConteudo(int m, GfxRect r, float a, Uint32 agora) {
  TxtLinha t1, t2;
  float cw, x, yc = r.y + r.h * 0.5f;
  if (a < 0.01f) return;
  if (m == M_AVISO) { desenharAviso(&mostraA, r, a); return; }
  cw = larguraConteudo(m, &t1, &t2);
  // Centrado na pilula: durante a mola o conteudo nao fica grudado num lado.
  x = r.x + (r.w - cw) * 0.5f;
  if (m == M_RELOGIO) {
    // Com o medidor: a hora e o trecho dele na mesma linha; em Menor/Grande a
    // linha sobe para o topo da ilha crescida e o corpo vai embaixo.
    float dw = desempenho_linha_w(dsMostra), bw, bh;
    desempenho_corpo_tam(dsMostra, &bw, &bh);
    if (bh > 0.0f) yc = r.y + pilH() * 0.5f;
    x = dsMostra == DS_GRANDE ? r.x + 28.0f : r.x + (r.w - cw - dw) * 0.5f;
    // A direita da TV a pilula cresce so para a esquerda: a hora e o rosto ficam
    // parados enquanto o trecho do Sense aparece ou some.
    if (layout_tv_ativo() && dsMostra == DS_DESLIGADO && r.x + r.w > NV_TELA_W * 0.75f)
      x = r.x + r.w - (PAD_E + PAD_D) * 0.5f - cw;
    { float pw = sensePreW;   /* o mesmo que larguraConteudo acabou de medir */
      if (!relogioQuer && senseEst) {
        if (senseEst == 4) sensePrefixo(r.x + (r.w - 32.0f) * 0.5f, yc, a);
        else sensePrefixo(r.x + (r.w - cw) * 0.5f, yc, a);
        return;
      }
      if (senseEst != 4) sensePrefixo(x, yc, a);
      x += pw; cw -= pw; }
    RelogioMed med = relogioMed();
    x += med.padE - PAD_E;
    cw += PAD_E + PAD_D - med.padE - med.padD;
    float vaga = horaVaga((float)t1.w);
    horaViva(t1, x + (vaga - (float)t1.w) * 0.5f, yc - (float)t1.h * 0.5f, a, agora);
    if (pontoEnquete && !layout_tv_ativo()) {
      float cr, cg, cb;
      ajustes_acento(&cr, &cg, &cb);
      gfx_cor((GfxRect){ x + (float)t1.w + 12.0f, yc - PONTO_ENQ * 0.5f, PONTO_ENQ, PONTO_ENQ }, 0.5f, cr, cg, cb, a);
    }
    desempenho_linha(dsMostra, x + vaga + (layout_tv_ativo() ? 0.0f : pontoEnqueteW()), yc, a);
    if (layout_tv_ativo() && (clockProfile || relogioSenseTv())) {
      /* disco colado no recuo direito; com o Sense o fio ja veio antes da hora */
      float avX = x + cw + dw - med.avatar;
      if (!relogioSenseTv())
        gfx_cor((GfxRect){ avX - med.vao - 1.0f, yc - med.fioH * 0.5f, 1.0f, med.fioH }, 0.0f,
                GFX_TOK_RGB(NV_C_GLASS_SEG_ON), GFX_TOK_A(NV_C_GLASS_SEG_ON) * a);
      menu_avatar_d21(avX, yc - med.avatar * 0.5f, med.avatar, a);
    } else if (clockProfile) {
      // O divisor no meio do vao de 18 entre a hora e o avatar (cw reserva
      // 18 + 36). Estava em cw-60, 6 px DENTRO do texto da hora.
      gfx_cor((GfxRect){x+cw-36-9.5f,yc-20,1,40},0,1,1,1,.14f*a);
      menu_avatar(x + cw - 36, yc - 18, 36, a);
    }
    if (bh > 0.0f) desempenho_corpo(dsMostra, (GfxRect){ r.x, r.y + pilH(), r.w, r.h - pilH() }, a);
    return;
  }
  if (layout_tv_ativo()) {
    int trilho = atvIcone[0] && atvProg >= 0.0f;
    float coluna = trilho ? fmaxf((float)t1.w, V2_BARRA) : (float)t1.w;
    if (atvIcone[0]) {
      gfx_icone((GfxRect){ x, yc - ICONE * 0.5f, ICONE, ICONE }, atvIcone, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), a);
      x += ICONE + VAO;
    } else if (!atvV2) {
      // O ponto que respira: "esta acontecendo", branco e sem halo.
      float p = ajustes_animacoes_reduzidas() ? 1.0f
              : 0.55f + 0.45f * sinf((float)agora * (2.0f * 3.14159265f / 1200.0f));
      gfx_cor((GfxRect){ x, yc - ATV_PONTO * 0.5f, ATV_PONTO, ATV_PONTO }, 0.5f, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), a * p);
      x += ATV_PONTO + VAO;
    }
    txt_desenhar_alpha(t1, x, yc - (trilho ? 6.0f : 0.0f) - (float)t1.h * 0.5f, a);
    if (trilho) {
      float pr = anim_clamp(atvProg, 0.0f, 1.0f);
      GfxRect tr = { x, yc + 13.5f, V2_BARRA, 6.0f };
      gfx_cor(tr, 0.5f, GFX_TOK_RGB(NV_C_GLASS_SEG_ON), GFX_TOK_A(NV_C_GLASS_SEG_ON) * a);
      if (tr.w * pr > tr.h) gfx_cor((GfxRect){ tr.x, tr.y, tr.w * pr, tr.h }, 0.5f, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), a);
    }
    x += coluna;
    if (atvProg >= 0.0f) {
      txt_desenhar_alpha(t2, x + VAO, yc - (float)t2.h * 0.5f, a * GFX_TOK_A(NV_C_GLASS_FG_88));
      x += VAO + (float)t2.w;
    }
    if (atvDetalhesW > 0.0f)
      txt_desenhar_alpha(atvDetLinha, x + VAO, yc - (float)atvDetLinha.h * 0.5f, a * GFX_TOK_A(NV_C_GLASS_FG_66));
    return;
  }
  if (atvV2) {
    float cr, cg, cb;
    x += ((30.0f - PAD_E) + (30.0f - PAD_D)) * 0.5f;   // o bloco medido inclui os recuos v2
    ajustes_acento(&cr, &cg, &cb);
    if (!atvIcone[0]) {
      plrui_respira(x + 6.0f, yc, 12.0f, agora, a);
      txt_desenhar_alpha(t1, x + 28.0f, yc - (float)t1.h * 0.5f, a);
      return;
    }
    gfx_icone((GfxRect){ x, yc - 20.0f, 24.0f, 24.0f }, atvIcone, cr, cg, cb, a);
    x += 24.0f + 18.0f;
    txt_desenhar_alpha(t1, x, yc - 8.0f - (float)t1.h, a);
    x += (float)t1.w;
    if (atvProg >= 0.0f) {
      // yJuTi do Pencil: porcentagem na ponta da linha e o trilho EMBAIXO,
      // na largura toda da pilula — nao esmagado ao lado do texto.
      txt_desenhar_alpha(t2, x + 18.0f, yc - 8.0f - (float)t2.h, a * 0.70f);
      plrui_trilho((GfxRect){ r.x + 30.0f, yc + 10.0f, cw - 16.0f, 6.0f }, atvProg, -1.0f, 0, 0, a);
    }
    return;
  }
  { float cr, cg, cb, p;
    ajustes_acento(&cr, &cg, &cb);
    // Ponto que respira: "esta acontecendo", sem girar nada. O halo fraco em
    // volta e o do mockup (o mesmo acento a 22%), num disco so.
    p = ajustes_animacoes_reduzidas() ? 1.0f
        : 0.55f + 0.45f * sinf((float)agora * (2.0f * 3.14159265f / 1200.0f));
    gfx_rect((GfxRect){ x - 5.0f, yc - 11.0f, 22.0f, 22.0f }, 0, GFX_DISCO, 0, 0, 0, 0, cr, cg, cb, 0.22f * a * p);
    gfx_cor((GfxRect){ x, yc - 6.0f, 12.0f, 12.0f }, 0.5f, cr, cg, cb, a * p);
    x += 12.0f + VAO;
    txt_desenhar_alpha(t1, x, yc - (float)t1.h * 0.5f, a);
    if (atvProg >= 0.0f) {
      float pr = atvProg > 1.0f ? 1.0f : atvProg;
      GfxRect trilho = { r.x + PAD_E, r.y + r.h - 11.0f, r.w - PAD_E - PAD_D, 3.0f };
      txt_desenhar_alpha(t2, x + (float)t1.w + 14.0f, yc - (float)t2.h * 0.5f, a);
      if (ajustes_vidro()) gfx_vidro_chip(trilho, 0.5f, 0.55f, a);
      else gfx_cor(trilho, 0.5f, 1.0f, 1.0f, 1.0f, 0.12f * a);
      if (trilho.w * pr > 3.0f)
        gfx_cor((GfxRect){ trilho.x, trilho.y, trilho.w * pr, 3.0f }, 0.5f, cr, cg, cb, a);
    } }
}

// --- o cartao na pilula --------------------------------------------------------
#define CT_TIT_MAX 300.0f
#define CT_CAPA_W   30.0f
#define CT_CAPA_H   44.0f
#define CT_VAO      14.0f
typedef struct { TxtLinha hora, tit, meta; float ds; } LinhasCartao;

// "T1E3 · 32 min restantes" / "T2E5 · hoje". O FORMATO passa por i18n inteiro
// quando existe; na estreia sao duas partes ja traduzidas juntadas por " · ",
// que nao e palavra.
static void statusVivo(const IlhaCartao *c, char *dst, size_t n) {
  if (c && c->durSeg > 1.0 && c->posSeg >= 0.0 && c->posSeg < c->durSeg) {
    char pos[24], dur[24], fim[RELOGIO_FIM_MAX], em[48], de[48];
    plrui_tempo(pos, sizeof pos, c->posSeg);
    plrui_tempo(dur, sizeof dur, c->durSeg);
    snprintf(em, sizeof em, i18n("em %s"), pos);
    snprintf(de, sizeof de, i18n("de %s"), dur);
    relogio_fim_ilha(fim, sizeof fim, time(NULL), c->durSeg - c->posSeg);
    snprintf(dst, n, "%s %s %s · %s", i18n("Pausado"), em, de, fim);
    return;
  }
  { int mi = c && c->restanteMin > 0 ? c->restanteMin : 1;
    snprintf(dst, n, i18n("%d min restantes"), mi); }
}

static void metaCartao(const IlhaCartao *c, int qual, char *b, size_t n) {
  if (qual == ILHA_JUNTOS) { snprintf(b, n, "%s", c->pessoa); return; }
  if (qual == ILHA_AMIGO) { snprintf(b, n, i18n("%s · agora"), c->titulo); return; }
  if (qual == ILHA_ESTREIA) {
    char te[32] = "";
    if (c->serie && c->t > 0 && c->e > 0) snprintf(te, sizeof te, i18n("T%dE%d"), c->t, c->e);
    if (te[0] && c->quando[0]) snprintf(b, n, "%s · %s", te, c->quando);
    else snprintf(b, n, "%s", te[0] ? te : c->quando);
    return;
  }
  { int m = c->restanteMin < 1 ? 1 : c->restanteMin;
    if (c->serie && c->t > 0 && c->e > 0) snprintf(b, n, i18n("T%dE%d · %d min restantes"), c->t, c->e, m);
    else snprintf(b, n, i18n("%d min restantes"), m); }
}

// NA TV (HIU93, 311x60): hora, 12, fio de 1 x 24, 12, capa 30x44 (ou o que o
// cartao traz), 12 e DUAS linhas de 16: o titulo em 600 e o meta apagado.
#define CTV_VAO 12.0f
static float leadCartaoTV(int qual) {
  return qual == ILHA_VIVO ? CT_CAPA_W : qual == ILHA_AMIGO ? AV_ROSTO + VAO + MINI_W : ICONE;
}
static float larguraCartao(const IlhaCartao *c, int qual, LinhasCartao *L) {
  char meta[96];
  float w;
  if (layout_tv_ativo()) {
    RelogioMed med = relogioMed();
    L->hora = txt_linha(horaEstilo(), hora, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255);
    L->tit = txt_linha_corta(TXT_PAPEL_CAPTION_STRONG, qual == ILHA_AMIGO ? c->pessoa : c->titulo,
                             GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255, CT_TIT_MAX);
    metaCartao(c, qual, meta, sizeof meta);
    L->meta = txt_linha_corta(TXT_PAPEL_CAPTION, meta, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255, CT_TIT_MAX);
    w = med.padE + med.padD - PAD_E - PAD_D + horaVaga((float)L->hora.w) + CTV_VAO + 1.0f + CTV_VAO + leadCartaoTV(qual) + VAO +
        (float)(L->tit.w > L->meta.w ? L->tit.w : L->meta.w);
    if (qual == ILHA_ESTREIA || qual == ILHA_AMIGO) w += VAO + PONTO_VIVO;
    L->ds = dsCartao ? desempenho_linha_w(DS_MINIMO) : 0.0f;
    if (L->ds > 0.0f && PAD_E + PAD_D + w + L->ds > DS_CARTAO_MAX) L->ds = 0.0f;
    return w + L->ds;
  }
  L->hora = txt_linha(TXT_PG_RELOGIO, hora, 244, 245, 248, 255);
  // No cartao do amigo o nome vai em destaque e o titulo vira a meta.
  L->tit = qual == ILHA_AMIGO
         ? txt_linha_corta(TXT_ILHA_FORTE, c->pessoa, 240, 242, 246, 255, CT_TIT_MAX)
         : txt_linha_corta(TXT_BODY, c->titulo, 240, 242, 246, 255, qual == ILHA_JUNTOS ? 500 : CT_TIT_MAX);
  metaCartao(c, qual, meta, sizeof meta);
  L->meta = txt_linha_corta(TXT_CAPTION2, meta, 176, 180, 190, 255, CT_TIT_MAX);
  w = (float)L->hora.w + CT_VAO * 2.0f + 1.5f +
      (qual == ILHA_VIVO ? CT_CAPA_W : qual == ILHA_AMIGO ? ROSTO + MINI_W - DUO_SOBRE : ICONE) + VAO +
      (float)L->tit.w + 10.0f + (float)L->meta.w;
  if (qual != ILHA_VIVO) w += 12.0f + 10.0f;   // o ponto de nao lido / de "agora"
  // O medidor em Minimo depois do cartao, so se a pilula ainda couber.
  L->ds = dsCartao ? desempenho_linha_w(DS_MINIMO) : 0.0f;
  if (L->ds > 0.0f && PAD_E + PAD_D + w + L->ds > DS_CARTAO_MAX) L->ds = 0.0f;
  return w + L->ds;
}

// Onde a mini capa fica numa pilula de retangulo r: o mesmo passo a passo de
// desenharCartao, e o alvo do voo (ilha_minimizar).
static GfxRect capaNaPilula(const IlhaCartao *c, GfxRect r) {
  LinhasCartao L;
  float cw = larguraCartao(c, ILHA_VIVO, &L);
  float x = r.x + (r.w - cw) * 0.5f + (float)L.hora.w + CT_VAO + 1.5f + CT_VAO;
  if (layout_tv_ativo())
    x = r.x + (r.w - cw) * 0.5f + relogioMed().padE - PAD_E + horaVaga((float)L.hora.w) + CTV_VAO + 1.0f + CTV_VAO;
  return (GfxRect){ x, r.y + r.h * 0.5f - CT_CAPA_H * 0.5f, CT_CAPA_W, CT_CAPA_H };
}

static void desenharCartao(const IlhaCartao *c, int qual, GfxRect r, float a) {
  LinhasCartao L;
  float cw = larguraCartao(c, qual, &L);
  float x = r.x + (r.w - cw) * 0.5f, yc = r.y + r.h * 0.5f, cr, cg, cb, xTexto;
  int barra = qual == ILHA_VIVO && c->progresso >= 0.0f;
  float yt = barra ? yc - 3.0f : yc;
  int tv = layout_tv_ativo();
  float vaoFio = tv ? CTV_VAO : CT_VAO;
  if (a < 0.01f) return;
  ajustes_acento(&cr, &cg, &cb);
  if (tv) x += relogioMed().padE - PAD_E;
  { float vaga = horaVaga((float)L.hora.w);
    txt_desenhar_alpha(L.hora, x + (vaga - (float)L.hora.w) * 0.5f, yc - (float)L.hora.h * 0.5f, a);
    x += vaga + vaoFio; }
  // Fio entre o relogio e o cartao: e a mesma pilula, com duas coisas dentro.
  if (tv) gfx_cor((GfxRect){ x, yc - 12.0f, 1.0f, 24.0f }, 0.0f, GFX_TOK_RGB(NV_C_GLASS_SEG_ON), GFX_TOK_A(NV_C_GLASS_SEG_ON) * a);
  else gfx_cor((GfxRect){ x, yc - 13.0f, 1.5f, 26.0f }, 0.0f, 1.0f, 1.0f, 1.0f, 0.22f * a);
  x += (tv ? 1.0f : 1.5f) + vaoFio;
  if (qual == ILHA_VIVO) {
    GfxRect capa = { x, yc - CT_CAPA_H * 0.5f, CT_CAPA_W, CT_CAPA_H };
    GLuint tex = c->poster[0] ? tex_obter_larg(c->poster, CT_CAPA_W) : 0;
    if (voo) {
      // Em voo a capa e o quadro que esta pousando: desenhar as duas dobraria.
    } else if (tex) {
      // COVER FORCADO: cartaz de addon quadrado ou deitado tambem preenche a
      // mini capa (recorta), nunca fica com faixas dentro dela.
      gfx_tex_aspect_atual = tex_aspecto(c->poster);
      gfx_card_forcar_cover_atual = 1.0f;
      gfx_rect(capa, tex, GFX_CARD, 0.0f, 0.0f, 0.0f, 6.0f / CT_CAPA_H, 0, 0, 0, a);
      gfx_card_forcar_cover_atual = 0.0f;
      gfx_tex_aspect_atual = 0.0f;
    } else gfx_cor(capa, 6.0f / CT_CAPA_H, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, a);
    x += CT_CAPA_W + VAO;
  } else if (qual == ILHA_AMIGO) {
    Aviso duo;
    memset(&duo, 0, sizeof duo);
    snprintf(duo.rosto, sizeof duo.rosto, "%s", c->rosto);
    snprintf(duo.rostoNome, sizeof duo.rostoNome, "%s", c->pessoa[0] ? c->pessoa : "?");
    snprintf(duo.capa, sizeof duo.capa, "%s", c->poster[0] ? c->poster : "-");
    desenharLead(&duo, x, yc, a);
    x += larguraLead(&duo) + VAO;
  } else {
    gfx_icone((GfxRect){ x, yc - ICONE * 0.5f, ICONE, ICONE }, qual == ILHA_JUNTOS ? "aj_users" : "aj_calendar", cr, cg, cb, a);
    x += ICONE + VAO;
  }
  if (tv) {
    float col = (float)(L.tit.w > L.meta.w ? L.tit.w : L.meta.w);
    txt_desenhar_alpha(L.tit, x, yc - 10.0f - (float)L.tit.h * 0.5f, a);
    txt_desenhar_alpha(L.meta, x, yc + 11.0f - (float)L.meta.h * 0.5f, a * GFX_TOK_A(NV_C_GLASS_FG_66));
    x += col;
    if (qual == ILHA_ESTREIA || qual == ILHA_AMIGO) {
      if (qual == ILHA_AMIGO) { cr = GFX_TOK_R(NV_C_V3_ERRO); cg = GFX_TOK_G(NV_C_V3_ERRO); cb = GFX_TOK_B(NV_C_V3_ERRO); }
      gfx_cor((GfxRect){ x + VAO, yc - PONTO_VIVO * 0.5f, PONTO_VIVO, PONTO_VIVO }, 0.5f, cr, cg, cb, a);
      x += VAO + PONTO_VIVO;
    }
    if (L.ds > 0.0f) desempenho_linha(DS_MINIMO, x, yc, a);
    return;
  }
  xTexto = x;
  txt_desenhar_alpha(L.tit, x, yt - (float)L.tit.h * 0.5f, a);
  x += (float)L.tit.w + 10.0f;
  txt_desenhar_alpha(L.meta, x, yt - (float)L.meta.h * 0.5f, a);
  x += (float)L.meta.w;
  if (qual == ILHA_ESTREIA)
    gfx_cor((GfxRect){ x + 12.0f, yc - 5.0f, 10.0f, 10.0f }, 0.5f, cr, cg, cb, a);
  else if (qual == ILHA_AMIGO)   // vermelho de "ao vivo", como no aviso
    gfx_cor((GfxRect){ x + 12.0f, yc - 5.0f, 10.0f, 10.0f }, 0.5f, GFX_TOK_RGB(NV_C_V3_ERRO), a);
  if (L.ds > 0.0f) desempenho_linha(DS_MINIMO, x + (qual != ILHA_VIVO ? 22.0f : 0.0f), yc, a);
  if (barra) {
    // A BARRA FINA vai sob o texto (nao sob a capa): ela mede o titulo.
    float pr = c->progresso > 1.0f ? 1.0f : c->progresso;
    GfxRect trilho = { xTexto, r.y + r.h - 12.0f, x - xTexto, 3.0f };
    if (ajustes_vidro()) gfx_vidro_chip(trilho, 0.5f, 0.55f, a);
    else gfx_cor(trilho, 0.5f, 1.0f, 1.0f, 1.0f, 0.14f * a);
    if (trilho.w * pr > 3.0f)
      gfx_cor((GfxRect){ trilho.x, trilho.y, trilho.w * pr, 3.0f }, 0.5f, cr, cg, cb, a);
  }
}

// --- o modal -----------------------------------------------------------------------
// Um cartao de 1120 x 414: a arte do episodio (16:9) a esquerda, logo ou
// titulo, T/E e nome, sinopse curta e o tempo a direita, os botoes embaixo.
// Mesmo canto da pilula: ancorada a esquerda cresce para a direita e para
// baixo, ancorada a direita cresce para a esquerda.
#define MD_W      1120.0f
#define MD_H       414.0f
#define MD_PAD      32.0f
#define MC_W       880.0f   // modal com cabecalho (layoutModalCabecalho)
#define MC_PERG_W  840.0f   // modal pergunta D-12 (E2GrNp)
#define MD_ARTE_W  480.0f
#define MD_ARTE_H  270.0f
#define MD_RAIO     NV_R_ISLAND_MODAL
#define MD_LOGO_W  380.0f
#define MD_LOGO_H   80.0f
#define AT_W       640.0f   // painel da atividade (Home loading)
#define AT_H       292.0f   // sumw7: 32 + titulo + add-ons + barra + dois quadros + botao + 21

static float modalSinopseExtra(void) {
  return !modalAviso && !modalAtividade && modalC.sinopse[0]
       ? fmaxf(0, sinopse_entrelinha(TXT_CAPTION, 30) - 30) : 0;
}

// CARTAO RESUMO DA TV (Fluxo 11, pranchas aofEg e Xhyec): a sessao minimizada, a estreia,
// o amigo assistindo e "Pegou no sono" usam o mesmo cartao.
#define MR_W       640.0f
#define MR_SONO_W  760.0f
static int modalResumo(void) {
  if (telefoneui_ativo() || !layout_tv_ativo() || modalAtividade) return 0;
  return modalAviso ? modalM.resumo : 1;
}
static float layoutModalResumo(GfxRect m, float a, int desenha);
// "Feito", recomendacao e as opcoes e o resultado da enquete (KwGrm, bNd7Y,
// kP22I, CfpGh, o782PK, TlcHt): na TV o aviso e a PILULA CRESCIDA, a mesma forma
// dos cartoes (1120 no topo). Os que perguntam (Juntos, convite da enquete,
// conta) seguem a Pergunta de 840 no centro.
static int avisoFormaIlha(void) {
  return layout_tv_ativo() && !telefoneui_ativo() && modalAviso && !modalM.cabecalho &&
         (modalM.salvos || modalM.resultado || (modalM.arte[0] && !strncmp(modalChave, "enquete:", 8)) ||
          !strcmp(modalChave, ILHA_ACAO_CHAVE));
}

static float larguraModalAviso(void) {
  if (!modalM.cabecalho) return MD_W;
  return modalM.cabecalho == 2 ? MC_PERG_W : MC_W;
}

static GfxRect modalAlvo(GfxRect p, int dir) {
  p.y = pilTopoFolha(p.y);
  int compacto = modalAtividade && atvTemCarga;
  if (modalResumo()) {
    float w = modalAviso ? MR_SONO_W : MR_W, h = layoutModalResumo((GfxRect){ 0, 0, w, 0 }, 0.0f, 0);
    if (modalAviso) return (GfxRect){ (NV_TELA_W - w) * 0.5f, roundf((NV_TELA_H - h) * 0.5f), w, h };
    float mx = dir ? p.x + p.w - w : p.x;
    if (mx + w > NV_TELA_W - 48.0f) mx = NV_TELA_W - 48.0f - w;
    return (GfxRect){ mx < 48.0f ? 48.0f : mx, p.y, w, h };
  }
  // I02 (opXol): Folha de 640 na mesma ancora das outras Ilhas largas.
  if (!compacto && modalLista()) {
    float mw = MODAL21_FOLHA_W;
    return (GfxRect){ (dir ? fminf(p.x + p.w + 16.0f, NV_TELA_W - (float)NV_SP_TV_SAFE) : NV_TELA_W - (float)NV_SP_TV_SAFE) - mw,
                      MODAL21_FOLHA_TOPO, mw, modalAvisoH };
  }
  if (!compacto && modalAviso && modalM.cabecalho != 2 && !avisoFormaIlha() && layout_tv_ativo() && !telefoneui_ativo())
    return (GfxRect){ (NV_TELA_W - MODAL21_PERGUNTA_W) * 0.5f,
                      roundf((NV_TELA_H - modalAvisoH) * 0.5f),
                      MODAL21_PERGUNTA_W, modalAvisoH };
  // F11-29 (P10): Ilha expandida minimizada na Home (640 x 313, ancorada em x1872/y31).
  if (!compacto && !modalAviso && !modalAtividade && modalQual == ILHA_VIVO &&
      layout_tv_ativo() && !telefoneui_ativo()) {
    float mw = MODAL21_FOLHA_W, mh = 313.0f;
    // Mesma ancora das outras Ilhas de 640 (1232,31), que e a da pilula.
    GfxRect m = { dir ? fminf(p.x + p.w + 16.0f, NV_TELA_W - (float)NV_SP_TV_SAFE) - mw : p.x, p.y, mw, mh };
    if (m.x + m.w > NV_TELA_W - 40.0f) m.x = NV_TELA_W - 40.0f - m.w;
    if (m.x < 40.0f) m.x = 40.0f;
    return m;
  }
  float mw = compacto ? AT_W : modalAviso && modalM.cabecalho ? larguraModalAviso() : MD_W;
  GfxRect m = { dir ? p.x + p.w - mw : p.x, p.y, mw, compacto ? AT_H : modalAviso ? modalAvisoH : MD_H };
  if (!telefoneui_ativo()) m.h += modalSinopseExtra();
  if (telefoneui_ativo()) {
    m.w = telefoneui_largura(mw, NV_TELA_W, 40);
    m.h = fminf(m.h, NV_TELA_H - 80);
    m.x = (NV_TELA_W - m.w) * .5f;
    m.y = fmaxf(40, fminf(m.y, NV_TELA_H - 40 - m.h));
    return m;
  }
  if (m.x + m.w > NV_TELA_W - 40.0f) m.x = NV_TELA_W - 40.0f - m.w;
  if (m.x < 40.0f) m.x = 40.0f;
  if (modalSinopseExtra() > 0) m.y = fmaxf(40, fminf(m.y, NV_TELA_H - 40 - m.h));
  return m;
}

// --- o modal de AVISO (generico) -------------------------------------------------
// A MESMA superficie do modal dos cartoes (1120 de largura, raio 30, recuo 32,
// botoes de 56 embaixo), com o lado esquerdo trocado conforme o assunto: a
// arte 480x270 (recomendacao: a capa do titulo, com o rosto de quem mandou no
// canto), o ROSTO de 150 (pedido de amizade) ou um LADRILHO de 150 com o icone
// (versao nova, Trakt, aviso do dono). A ALTURA SAI DO CONTEUDO: o modal do
// pedido de amizade nao tem por que ter os 414 do cartao com arte. E medida uma
// vez por abertura (desenha = 0) antes da mola, para a pilula crescer direto
// para o tamanho certo.
#define MG_LADO   150.0f
#define MG_TILE    96.0f   // ladrilho do icone (refs do Pencil: bem menor que o rosto)
static float arteLadoW(const char *url);
#ifdef NV_TOUCH_UI
/* Media and text share a scrollable body; the real action buttons stay
 * inside its bounded footer. The original TV renderer remains below. */
static float modalTelefone(GfxRect m, const IlhaModal *c, float a, int desenha, int ehSinopse) {
  float w = m.w - 64, x = m.x + 32, footer = 92, bx = 0, by = 0;
  GfxRect buttons[ILHA_MODAL_BOTOES];
  int n = nBotoes(), salvos = modalTemSalvos();
  for (int i = 0; i < n; i++) {
    float bw = fminf(w, plrui_botao_largura(rotuloBotao(i), iconeBotao(i)));
    if (bx > 0 && bx + bw > w) { bx = 0; by += 72; }
    buttons[i] = (GfxRect){x + bx, 0, bw, 60};
    buttons[i].y = by; bx += bw + 12;
  }
  footer += by + (salvos || c->rodape[0] ? 48 : 0);
  float area = fmaxf(60, m.h - footer - 32), y = m.y + 32;
  if (desenha) {
    float natural = modalTelefone(m, c, a, 0, ehSinopse);
    toqueModalY = toquerol_clamp(toqueModalY, 0, fmaxf(0, natural - footer - 32 - area));
  }
  float scroll = desenha ? toqueModalY : 0;
  if (desenha) {
    if (a > .3f) {
      ponteiro_camada();
      ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, pontFora, 0, 0);
      ponteiro_alvo(m.x, m.y, m.w, m.h, NULL, NULL, 0, 0);
    }
    gfx_recorte(x, m.y + 32, w, area);
  }
  y -= scroll;
  float ad = desenha ? a : 0;
  if (c->arte[0]) {
    float aw = fminf(w, arteLadoW(c->arte)), ah = aw / (arteLadoW(c->arte) / MD_ARTE_H);
    GfxRect r = {x, y, aw, ah}; GLuint tex = desenha ? tex_obter_larg(c->arte, aw) : 0;
    if (desenha) {
      gfx_tex_aspect_atual = tex_aspecto(c->arte);
      gfx_rect(r, tex, GFX_CARD, 0, 0, 0, 18 / ah, 0.1f, .1f, .12f, a);
      gfx_tex_aspect_atual = 0;
    }
    y += ah + 24;
  } else if (c->rosto[0] || c->rostoNome[0]) {
    if (desenha) rostoEm((GfxRect){x, y, MG_LADO, MG_LADO}, c->rosto, c->rostoNome, a);
    y += MG_LADO + 24;
  } else if (c->icone[0]) {
    if (desenha) gfx_icone((GfxRect){x, y, 40, 40}, c->icone, 1, 1, 1, a);
    y += 56;
  }
  const char *lines[] = {c->kicker, c->titulo, c->linha, c->nota, c->texto, c->fala};
  for (int i = 0; i < 6; i++) if (lines[i][0]) {
    TxtEstilo e = i == 1 ? TXT_TITULO3 : i == 0 ? TXT_MINI : TXT_CAPTION;
    float lead = i == 1 ? 52 : 30;
    if (ehSinopse && i == 4) { e = sinopse_estilo(e); lead = sinopse_entrelinha(TXT_CAPTION, lead); }
    y += txt_bloco_corta(e, lines[i], 243, 242, 239, x, y, w, lead, ad, 20) + 12;
  }
  for (int i = 0; i < 3 && c->lista[i][0]; i++) {
    y += txt_bloco_corta(TXT_CAPTION, c->lista[i], 243, 242, 239, x, y, w, 30, ad, 8) + 8;
    if (c->resultado) {
      float pct = anim_clamp(c->pct[i] / 100.0f, 0, 1);
      if (desenha) plrui_trilho((GfxRect){x, y, w, 6}, pct, -1, 0, 0, a);
      y += 20;
    }
  }
  for (int i = 0; i < 3 && c->chips[i][0]; i++)
    y += txt_bloco_corta(TXT_CAPTION, c->chips[i], 200, 202, 206, x, y, w, 30, ad, 3) + 8;
  if (!modalAviso && !modalAtividade && modalQual == ILHA_VIVO) {
    if (desenha) plrui_trilho((GfxRect){x, y, w, 6}, anim_clamp(modalC.progresso, 0, 1), -1, 0, 0, a);
    y += 22;
  }
  if (c->estado[0]) y += txt_bloco_corta(TXT_CAPTION, c->estado, 168, 170, 176, x, y, w, 30, ad, 3) + 8;
  float bodyH = y + scroll - (m.y + 32), natural = 32 + bodyH + footer;
  if (!desenha) return natural;
  gfx_sem_recorte();
  toquerol_vincular(&toqueModal, (GfxRect){x, m.y + 32, w, area}, gfx_escala(), 0, bodyH - area, 1, &toqueModalY);
  if (a > .3f) ponteiro_rolagem(modalToqueRolar);
  float footY = m.y + m.h - footer + 16;
  for (int i = 0; i < n; i++) {
    GfxRect r = buttons[i]; r.y += footY;
    if (modalFocoA[i] > .5f) plrui_pilula_foco(r, a); else plrui_botao_repouso(r, a);
    int cr = 243, cg = 242, cb = 239;
    if (modalFocoA[i] > .5f) cr = cg = cb = ajustes_tinta_foco();
    TxtLinha l = txt_linha_corta(TXT_G21B, rotuloBotao(i), cr, cg, cb, 255, r.w - 32);
    txt_desenhar_alpha(l, r.x + 16, r.y + (r.h - l.h) * .5f, a);
    if (a > .3f) ponteiro_alvo(r.x, r.y, r.w, r.h, pontFoco, pontAtivar, i, 0);
  }
  if (salvos || c->rodape[0]) {
    GfxRect r = {x, footY + by + 72, w, 40};
    TxtLinha l = txt_linha_corta(TXT_CAPTION2, salvos ? i18n("Salvos") : c->rodape, 176, 180, 190, 255, w);
    txt_desenhar_alpha(l, r.x, r.y + (40 - l.h) * .5f, a);
    if (salvos && a > .3f) ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, pontSalvos, 0, 0);
  }
  return natural;
}
#endif
// O foco do botao `i`, 0 a 1: placa, tinta e aro leem o mesmo valor.
static float focoModal(int i) {
  if (ajustes_animacoes_reduzidas() || anim_politica_reduzida) return i == modalFoco ? 1.0f : 0.0f;
  return anim_clamp(modalFocoA[i], 0.0f, 1.0f);
}
static void botaoModalTV(GfxRect r, int i, const char *ic, int est, float a) {
  modal21_botao_f(r, rotuloBotao(i), ic, focoModal(i), est, a);
  if (a > 0.3f && est != MODAL21_BTN_DESABILITADO)
    ponteiro_alvo(r.x, r.y, r.w, r.h, pontFoco, pontAtivar, i, 0);
}

// A tinta entre o repouso e o foco, para tingir uma linha branca ja pronta.
static void tomFoco(float *c, unsigned rep, unsigned foco, float f) {
  const float a[3] = { GFX_TOK_RGB(rep) }, b[3] = { GFX_TOK_RGB(foco) };
  for (int i = 0; i < 3; i++) c[i] = anim_mistura(a[i], b[i], modal21_tinta(f));
}

// I02 (opXol): a Folha "Onde o + salva?". Cabecalho das Folhas, texto, uma linha
// de 90 por destino (icone de 22, nome e explicacao) e o botao seguro embaixo.
static float layoutModalLista(GfxRect m, float a, int desenha) {
  const IlhaModal *c = &modalM;
  float x = m.x + MODAL21_FOLHA_PADX, w = m.w - 2.0f * MODAL21_FOLHA_PADX;
  float y = modal21_cabecalho_relogio(m, MODAL21_FOLHA_PADX, m.y + MODAL21_FOLHA_PADY, c->titulo, desenha ? a : 0.0f);
  y += txt_bloco_corta(TXT_PAPEL_BODY_L, c->texto, GFX_TOK_BYTES(NV_C_GLASS_FG), x, y, w, MODAL21_LINHA,
                       desenha ? a * GFX_TOK_A(NV_C_GLASS_FG_66) : 0.0f, 4) + 24.0f;
  if (desenha && a > 0.3f) {
    ponteiro_camada();
    ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, pontFora, 0, 0);
    ponteiro_alvo(m.x, m.y, m.w, m.h, NULL, NULL, 0, 0);
  }
  for (int i = 0; i < c->opcoes; i++) {
    GfxRect r = { x, y, w, 90.0f };
    if (desenha) {
      float f = focoModal(i), tom[3];
      if (f > 0.002f) gfx_material_tv(r, (float)NV_R_TILE / r.h, GFX_MAT_FOCO, a * f);
      tomFoco(tom, NV_C_GLASS_FG, gfx_mat_foco_tinta(), f);
      float suave = a * anim_mistura(GFX_TOK_A(NV_C_GLASS_FG_66), 0.72f, modal21_tinta(f));
      if (c->botaoIcone[i][0])
        gfx_icone((GfxRect){ r.x + 17.0f, r.y + 17.0f, 22.0f, 22.0f }, c->botaoIcone[i], tom[0], tom[1], tom[2], suave);
      TxtLinha n = txt_linha_corta(f > 0.5f ? TXT_PAPEL_BODY_L_STRONG : TXT_PAPEL_BODY_L, c->botao[i], 255, 255, 255, 255, w - 76.0f);
      txt_desenhar_tom(n, r.x + 56.0f, r.y + 28.0f - (float)n.h * 0.5f, tom[0], tom[1], tom[2], a);
      if (c->opcaoNota[i][0]) {
        TxtLinha d = txt_linha_corta(TXT_PAPEL_BODY_L, c->opcaoNota[i], 255, 255, 255, 255, w - 76.0f);
        txt_desenhar_tom(d, r.x + 56.0f, r.y + 60.5f - (float)d.h * 0.5f, tom[0], tom[1], tom[2], suave);
      }
      if (a > 0.3f) ponteiro_alvo(r.x, r.y, r.w, r.h, pontFoco, pontAtivar, i, 0);
    }
    y += 90.0f + (i + 1 < c->opcoes ? 4.0f : 0.0f);
  }
  y += MODAL21_FOLHA_BASE;
  if (desenha) {
    float lb = fmaxf((w - MODAL21_BOTAO_GAP) * 0.5f, fminf(w, modal21_botao_largura(rotuloBotao(c->opcoes), NULL)));
    botaoModalTV((GfxRect){ x, y, lb, MODAL21_BOTAO_H }, c->opcoes, NULL, MODAL21_BTN_NORMAL, a);
  }
  return y + MODAL21_BOTAO_H + MODAL21_FOLHA_BASE - m.y;
}

// A variante com cabecalho (IlhaModal.cabecalho): a ilha do relogio crescida (F09 Pergunta na TV).
// "21:20 | A" no canto direito de um cartao do player. Devolve o x da hora.
static float ilhaHoraAvatar(float dir, float yc, float a) {
  atualizarHora();
  return rel_desenhar(dir, yc, hora, a);
}

static float layoutModalCabecalho(GfxRect m, float a, int desenha) {
  const IlhaModal *c = &modalM;
  if (layout_tv_ativo() && !telefoneui_ativo()) {
    // Pergunta W1WJJ (d55FtS): 48 de margem, cabeçalho de 40, 24 até o texto em
    // linhas de 29, 36 até as ações de 60: e a do player (dormiu, F11-30).
    // As G e I do Fluxo 09 (GkdCj, bmJgC, ii1aC) guardam ações de 56 sem aro, a 40.
    int perigo = modalAviso && strncmp(modalChave, "dormiu:", 7) != 0;
    float pad = 48.0f, x = m.x + pad, cw = m.w - 2.0f * pad;
    float ad = desenha ? a : 0.0f;
    const char *cabTit = c->titulo[0] ? c->titulo : c->kicker;
    float y = m.y + pad + 40.0f + 24.0f;
    if (perigo) modal21_cabecalho_relogio(m, pad, m.y + pad, cabTit, ad);
    else if (ad > 0.002f) {
      // Mesmo topo das perguntas do player (F11-24/25): hora em $glass-fg, fio e avatar.
      float esq = ilhaHoraAvatar(m.x + m.w - pad, m.y + pad + 20.0f, ad);
      modal21_cabecalho((GfxRect){ m.x, m.y, esq - 20.0f + pad - m.x, m.h }, pad, m.y + pad,
                        cabTit, NULL, NULL, 0, ad);
    }
    if (c->texto[0]) {
      float th = txt_bloco_corta(TXT_PAPEL_BODY_L, c->texto, GFX_TOK_BYTES(NV_C_GLASS_FG),
                                 x, y, cw, 29.0f, ad * GFX_TOK_A(NV_C_GLASS_FG_66), 4);
      y += th;
    }
    y += perigo ? 40.0f : 36.0f;
    float by = y;
    float btnH = perigo ? MODAL21_BOTAO_H : 60.0f; // TpX3G 60 px (W1WJJ / P11)
    if (!desenha) return by + btnH + pad - m.y;
    if (a > 0.3f) {
      ponteiro_camada();
      ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, pontFora, 0, 0);
      ponteiro_alvo(m.x, m.y, m.w, m.h, NULL, NULL, 0, 0);
    }
    {
      int n = nBotoes();
      float natW[ILHA_MODAL_BOTOES] = {0}, outW[ILHA_MODAL_BOTOES] = {0};
      for (int i = 0; i < n; i++) natW[i] = modal21_botao_largura(rotuloBotao(i), iconeBotao(i));
      modal21_botoes_dividir(cw, n, natW, outW);
      float bx = x;
      for (int i = 0; i < n; i++) {
        const char *ic = iconeBotao(i);
        GfxRect r = { bx, by, outW[i], btnH };
        int est = modalEstiloBotao(i);
        botaoModalTV(r, i, ic, est, a);
        if (!perigo && focoModal(i) < 0.998f)
          gfx_anel(r, 0.5f, 1.0f, GFX_TOK_RGB(NV_C_GLASS_DIVIDER), GFX_TOK_A(NV_C_GLASS_DIVIDER) * a * (1.0f - focoModal(i)));
        bx += outW[i] + MODAL21_BOTAO_GAP;
      }
    }
    return by + btnH + pad - m.y;
  }
  float x = m.x + 36.0f, cw = m.w - 80.0f, y = m.y, th, by;
  float ad = desenha ? a : 0.0f;
  int i;
  th = txt_bloco_corta(TXT_AJ_TEXTO, c->texto, 0, 0, 0, x, -4000, cw, 30.0f, 0.0f, 3);
  if (desenha) {
    float cr, cg, cb, hx = m.x + 28.0f;
    char hora[16];
    time_t tt = time(NULL);
    struct tm tmv;
    localtime_r(&tt, &tmv);
    hora_tela(hora, sizeof hora, &tmv);
    corDoTipo(c->tipo == ILHA_ERRO ? ILHA_ERRO : ILHA_ACENTO, &cr, &cg, &cb);
    if (c->icone[0]) {
      gfx_icone((GfxRect){ hx, y + 20.0f, 24.0f, 24.0f }, c->icone, cr, cg, cb, ad);
      hx += 24.0f + 12.0f;
    }
    if (c->kicker[0]) {
      TxtLinha k = txt_linha(TXT_ILHA_NOME, c->kicker, 243, 242, 239, 255);
      txt_desenhar_alpha(k, hx, y + 32.0f - (float)k.h * 0.5f, ad);
      hx += (float)k.w + 12.0f;
      gfx_cor((GfxRect){ hx, y + 21.0f, 1.0f, 22.0f }, 0, 1, 1, 1, 0.18f * ad);
      hx += 1.0f + 12.0f;
    }
    { TxtLinha h = txt_linha(TXT_ILHA_NOME, hora, 243, 242, 239, 255);
      txt_desenhar_alpha(h, hx, y + 32.0f - (float)h.h * 0.5f, ad); }
    gfx_cor((GfxRect){ m.x, y + 63.0f, m.w, 1.0f }, 0, 1, 1, 1, 0.07f * ad);
  }
  y += 64.0f + 26.0f;
  { TxtLinha t = txt_linha_corta(TXT_LOG_T34, c->titulo, 243, 242, 239, 255, cw);
    if (desenha) txt_desenhar_alpha(t, x, y, ad);
    y += 41.0f + 14.0f; }
  if (desenha) txt_bloco_corta(TXT_AJ_TEXTO, c->texto, 243, 242, 239, x, y, cw, 30.0f, 0.62f * ad, 3);
  y += th + 28.0f;
  by = y;
  if (!desenha) return by + 60.0f + 32.0f - m.y;
  if (a > 0.3f) {
    ponteiro_camada();
    ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, pontFora, 0, 0);
    ponteiro_alvo(m.x, m.y, m.w, m.h, NULL, NULL, 0, 0);
  }
  { float bx = x;
    for (i = 0; i < nBotoes(); i++) {
      const char *rot = rotuloBotao(i), *ic = iconeBotao(i);
      float w = plrui_botao_largura(rot, ic);
      plrui_botao(bx, by, rot, ic, modalFocoA[i], a);
      if (a > 0.3f) ponteiro_alvo(bx, by, w, 60.0f, pontFoco, pontAtivar, i, 0);
      bx += w + BOTAO_GAP;
    } }
  return by + 60.0f + 32.0f - m.y;
}

// T4 (JO1x9). O cabeçalho não participa do fade do corpo. A linha de
// 38 px é fixa nos dois sentidos, inclusive no modo de movimento reduzido.
static void cabecalhoDiario(GfxRect m, float a) {
  rel_desenhar(m.x + m.w - REL_PAD, rel_linha(m.y), hora, a);
}

static float layoutDiarioTV(GfxRect m, float a, int desenha) {
  float x = m.x + 40.0f, y = m.y + 78.0f, w = m.w - 80.0f;
  float corpo = w - 40.0f;
  if (desenha) {
    float cr, cg, cb;
    ajustes_acento(&cr, &cg, &cb);
    gfx_icone((GfxRect){x, y + 1, 32, 32}, modalM.icone, cr, cg, cb, a);
    TxtLinha l = txt_linha_corta(TXT_VOD_28B, modalM.titulo, GFX_TOK_BYTES(NV_C_GLASS_FG),
                                 255, w - 48.0f);
    txt_desenhar_alpha(l, x + 48.0f, y + (34.0f - l.h) * .5f, a);
  }
  y += 50.0f;
  y += txt_bloco_corta(TXT_VOD_21R, modalM.texto, GFX_TOK_BYTES(NV_C_GLASS_FG_66),
                       x, desenha ? y : -4000.0f, corpo, 29.0f,
                       desenha ? a * GFX_TOK_A(NV_C_GLASS_FG_66) : 0.0f, 5);
  y += 24.0f;
  if (desenha) {
    int n = nBotoes(), pronta = perguntaPronta();
    float nat[ILHA_MODAL_BOTOES], larg[ILHA_MODAL_BOTOES], bx = x;
    // Mínimos de D-12. As traduções maiores crescem antes da distribuição.
    enum { D12_GUARDAR_W = 112, D12_AGORA_NAO_W = 144 };
    for (int i = 0; i < n; ++i) {
      float minimo = i == 0 ? D12_GUARDAR_W : D12_AGORA_NAO_W;
      nat[i] = fmaxf(minimo, modal21_botao_largura(rotuloBotao(i), NULL));
    }
    modal21_botoes_caber(w, n, nat, larg);
    for (int i = 0; i < n; ++i) {
      GfxRect r = {bx, y, larg[i], MODAL21_BOTAO_H};
      float f = pronta ? focoModal(i) : 0.0f, tom[3];
      if (f < 0.998f) {
        unsigned chip = ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP;
        gfx_cor(r, .5f, GFX_TOK_RGB(chip), GFX_TOK_A(chip) * a * (1.0f - f));
      }
      if (f > 0.002f) {
        float cr, cg, cb;
        ajustes_acento(&cr, &cg, &cb);
        gfx_cor(r, .5f, cr, cg, cb, a * f);
      }
      tomFoco(tom, NV_C_GLASS_FG, (ajustes_tinta_sobre_acento() << 8) | 255u, f);
      TxtLinha rot = txt_linha_corta(f > 0.5f ? TXT_VOD_22B : TXT_VOD_22M, rotuloBotao(i),
                                     255, 255, 255, 255, r.w - 24);
      txt_desenhar_tom(rot, bx + (r.w - rot.w) * .5f, y + (r.h - rot.h) * .5f, tom[0], tom[1], tom[2], a);
      if (pronta) ponteiro_alvo(bx, y, r.w, r.h, pontFoco, pontAtivar, i, 0);
      bx += r.w + MODAL21_BOTAO_GAP;
    }
  }
  y += MODAL21_BOTAO_H + 16.0f;
  if (desenha && modalM.prazoMs) {
    float resto = f07_c01(1.0f - (float)d12.tempo / (float)modalM.prazoMs);
    gfx_cor((GfxRect){x, y, corpo, 2}, 0, GFX_TOK_RGB(NV_C_GLASS_SEG), GFX_TOK_A(NV_C_GLASS_SEG) * a);
    if (resto > 0.0f)
      gfx_cor((GfxRect){x, y, corpo * resto, 2}, 0, GFX_TOK_RGB(NV_C_GLASS_FG_66), GFX_TOK_A(NV_C_GLASS_FG_66) * a);
  }
  return y + 2.0f + 40.0f - m.y;
}

// D-12 (E2GrNp / tzd90): 840 px, r=36, hora+avatar no topo direito, escudo 32 px + titulo, corpo, botoes, barra 15 s.
static float layoutModalPergunta(GfxRect m, float a, int desenha) {
  if (perguntaDiario()) return layoutDiarioTV(m, a, desenha);
  const IlhaModal *c = &modalM;
  float x = m.x + 48.0f, cw = m.w - 96.0f, y = m.y + 18.0f, th, by, barY;
  float ad = desenha ? a : 0.0f;
  int i;
  if (desenha) {
    atualizarHora();
    rel_desenhar(m.x + m.w - REL_PAD, rel_linha(m.y), hora, ad);
  }
  y = m.y + 68.0f;
  if (desenha && c->icone[0]) {
    float cr, cg, cb;
    corDoTipo(c->tipo == ILHA_ERRO ? ILHA_ERRO : ILHA_ACENTO, &cr, &cg, &cb);
    gfx_icone((GfxRect){ x, y + 3.0f, 32.0f, 32.0f }, c->icone, cr, cg, cb, ad);
  }
  {
    float tx = c->icone[0] ? x + 44.0f : x;
    float tw = c->icone[0] ? cw - 44.0f : cw;
    TxtLinha t = txt_linha_corta(TXT_LOG_T34, c->titulo, 243, 242, 239, 255, tw);
    if (desenha) txt_desenhar_alpha(t, tx, y, ad);
  }
  y += 48.0f;
  th = txt_bloco_corta(TXT_AJ_TEXTO, c->texto, 243, 242, 239, x, desenha ? y : -4000.0f, cw, 30.0f, 0.72f * ad, 4);
  y += th + 24.0f;
  by = y;
  barY = by + 60.0f + 22.0f;
  if (!desenha) return barY + 2.0f + 26.0f - m.y;
  if (a > 0.3f) {
    ponteiro_camada();
    ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, pontFora, 0, 0);
    ponteiro_alvo(m.x, m.y, m.w, m.h, NULL, NULL, 0, 0);
  }
  {
    float bx = x;
    for (i = 0; i < nBotoes(); i++) {
      const char *rot = rotuloBotao(i), *ic = iconeBotao(i);
      float w = plrui_botao_largura(rot, ic);
      plrui_botao(bx, by, rot, ic, modalFocoA[i], a);
      if (a > 0.3f) ponteiro_alvo(bx, by, w, 60.0f, pontFoco, NULL, i, 0);
      bx += w + 14.0f;
    }
  }
  if (c->prazoMs > 0) {
    Uint32 dec = SDL_GetTicks() - modalDesde;
    float frac = 1.0f - (float)dec / (float)c->prazoMs;
    if (frac < 0.0f) frac = 0.0f;
    if (frac > 1.0f) frac = 1.0f;
    gfx_cor((GfxRect){ x, barY, cw, 2.0f }, 0.5f, 1.0f, 1.0f, 1.0f, 0.14f * ad);
    if (frac > 0.005f) {
      gfx_cor((GfxRect){ x, barY, cw * frac, 2.0f }, 0.5f, 1.0f, 1.0f, 1.0f, 0.78f * ad);
    }
  }
  return barY + 2.0f + 26.0f - m.y;
}
// A moldura da arte do modal segue a PROPORCAO DA IMAGEM: paisagem (still,
// fundo) nos 480x270 de sempre; cartaz em pe (< 1) numa moldura 2:3 da mesma
// altura (180x270). Nunca um cartaz espremido/recortado dentro do 16:9.
static float arteLadoW(const char *url) {
  float asp = url && url[0] ? tex_aspecto(url) : 0.0f;
  return asp > 0.05f && asp < 1.0f ? MD_ARTE_H * (2.0f / 3.0f) : MD_ARTE_W;
}
// A PILULA CRESCIDA na TV (gSHzx, EzHTh, Y3eKNA, kP22I, KwGrm, bNd7Y): 32 de
// margem, a arte 480x270 (ou o cartaz 120x180 com a coluna no meio dele), a
// coluna com logo de 380x80, a linha forte, o texto em linhas de 28, o estado no
// pe da arte, e os botoes de 56 a 24 dela. Devolve a altura.
typedef struct {
  const char *arte, *logo, *titulo, *linha, *texto, *estado, *rosto, *rostoNome;
  int temRosto, ponto, salvos, resultado;   // ponto: 1 = acento, 2 = vermelho de "agora"
} PilulaCrescida;
#define PC_CARTAZ_W  120.0f
#define PC_CARTAZ_H  180.0f
static float layoutPilulaCrescida(GfxRect m, const PilulaCrescida *c, float a, int desenha) {
  float asp = c->arte && c->arte[0] ? tex_aspecto(c->arte) : 0.0f;
  int cartaz = asp > 0.05f && asp < 1.0f, semArte = !c->arte || !c->arte[0];
  float lw = semArte ? 0.0f : cartaz ? PC_CARTAZ_W : MD_ARTE_W, lh = semArte ? 0.0f : cartaz ? PC_CARTAZ_H : MD_ARTE_H;
  float ax = m.x + MD_PAD, ay = m.y + MD_PAD, cx = ax + lw + (semArte ? 0.0f : cartaz ? 24.0f : 32.0f);
  float cw = m.x + m.w - MD_PAD - cx, y = ay, by = ay + lh + 24.0f;
  if (semArte) {   // CfpGh e TlcHt: titulo, frase e, no resultado, as opcoes votadas
    float ad = desenha ? a : 0.0f;
    if (ad > 0.0f) {
      TxtLinha t = txt_linha_corta(TXT_PAPEL_TITLE, c->titulo, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255, cw);
      txt_desenhar_alpha(t, cx, y + 17.0f - (float)t.h * 0.5f, ad);
    }
    y += 34.0f;
    if (c->texto && c->texto[0]) {
      y += c->resultado ? 24.0f : 7.0f;
      y += txt_bloco_corta(c->resultado ? TXT_PAPEL_BODY : TXT_PAPEL_BODY_L, c->texto, GFX_TOK_BYTES(NV_C_GLASS_FG),
                           cx, y, cw, c->resultado ? 28.0f : 27.0f, ad * GFX_TOK_A(NV_C_GLASS_FG_88), 3);
    }
    for (int i = 0; c->resultado && i < 3 && modalM.lista[i][0]; i++) {
      int p = modalM.pct[i] < 0 ? 0 : modalM.pct[i] > 100 ? 100 : modalM.pct[i], meu = modalM.escolha == i + 1;
      y += i ? 24.0f : 20.0f;
      if (ad > 0.0f) {
        char pc[8], nome[160];
        float f = cw * (float)p / 100.0f;
        snprintf(pc, sizeof pc, "%d%%", p);
        snprintf(nome, sizeof nome, meu ? "%s · %s" : "%s", modalM.lista[i], i18n("seu voto"));
        TxtLinha n = txt_linha(TXT_PAPEL_CAPTION_STRONG, pc, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
        TxtLinha t = txt_linha_corta(meu ? TXT_PAPEL_BODY_L_STRONG : TXT_PAPEL_BODY_L, nome,
                                     GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255, cw - (float)n.w - 24.0f);
        GfxRect tr = { cx, y + 33.0f, cw, 6.0f };
        txt_desenhar_alpha(t, cx, y + (27.0f - (float)t.h) * 0.5f, meu ? ad : ad * GFX_TOK_A(NV_C_GLASS_FG_88));
        txt_desenhar_alpha(n, cx + cw - (float)n.w, y, ad * GFX_TOK_A(NV_C_GLASS_FG_88));
        gfx_cor(tr, 0.5f, GFX_TOK_RGB(NV_C_GLASS_SEG_ON), GFX_TOK_A(NV_C_GLASS_SEG_ON) * ad);
        if (f > 6.0f) {
          float r = GFX_TOK_R(NV_C_GLASS_FG), g = GFX_TOK_G(NV_C_GLASS_FG), b = GFX_TOK_B(NV_C_GLASS_FG);
          if (meu) ajustes_acento(&r, &g, &b);
          gfx_cor((GfxRect){ tr.x, tr.y, f, tr.h }, 0.5f, r, g, b, meu ? ad : ad * GFX_TOK_A(NV_C_GLASS_FG_66));
        }
      }
      y += 39.0f;
    }
    by = y + 24.0f;
  }
  GfxRect bot[ILHA_MODAL_BOTOES] = {{0}};
  float salvosW = c->salvos ? 20.0f + 6.0f + (float)txt_linha(TXT_PAPEL_LABEL_S, i18n("Salvos"), GFX_TOK_BYTES(NV_C_GLASS_FG), 255).w + 24.0f : 0.0f;
  float botH = modalBotoesLinhas(ax, by, m.w - 2.0f * MD_PAD - salvosW, 0, bot);
  if (!desenha) return by + botH + MD_PAD - m.y;
  if (a < 0.01f) return 0.0f;
  modalBotoesGuardar(bot, botH);
  if (!semArte) {
    GfxRect ra = { ax, ay, lw, lh };
    GLuint tex = c->arte && c->arte[0] ? tex_obter_larg(c->arte, lw) : 0;
    float r = (cartaz ? 12.0f : 18.0f) / lh;
    if (tex) {
      gfx_tex_aspect_atual = asp;
      gfx_rect(ra, tex, GFX_CARD, 0.0f, 0.0f, 0.0f, r, 0, 0, 0, a);
      gfx_tex_aspect_atual = 0.0f;
    } else gfx_cor(ra, r, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, a); }
  if (semArte) ;
  else if (cartaz) {   // titulo 28/700 e a frase, centrados na altura do cartaz
    y = ay + (lh - 34.0f - 7.0f - 27.0f) * 0.5f;
    TxtLinha t = txt_linha_corta(TXT_PAPEL_TITLE, c->titulo, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255, cw);
    txt_desenhar_alpha(t, cx, y + 17.0f - (float)t.h * 0.5f, a);
    y += 34.0f + 7.0f;
    const char *f = c->texto && c->texto[0] ? c->texto : c->linha;
    if (f && f[0])
      txt_bloco_corta(TXT_PAPEL_BODY_L, f, GFX_TOK_BYTES(NV_C_GLASS_FG), cx, y, cw, 27.0f, a * GFX_TOK_A(NV_C_GLASS_FG_88), 3);
    if (modalAviso && c->estado && c->estado[0]) {   // o prazo da enquete, no pe do cartaz
      TxtLinha e = txt_linha_corta(TXT_PAPEL_CAPTION_STRONG, c->estado, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, cw);
      txt_desenhar_alpha(e, cx, ay + lh - 10.0f - (float)e.h * 0.5f, a * GFX_TOK_A(NV_C_GLASS_FG_88));
    }
  } else {
    GLuint lt = c->logo && c->logo[0] ? tex_obter_larg_qualquer(c->logo, MD_LOGO_W) : 0;
    float al = lt ? tex_aspecto(c->logo) : 0.0f;
    if (lt && al > 0.0f) {   // contido e centrado na caixa de 380x80
      float h = MD_LOGO_H, w = h * al;
      if (w > MD_LOGO_W) { w = MD_LOGO_W; h = w / al; }
      gfx_tex_aspect_atual = 0.0f;
      gfx_rect((GfxRect){ cx + (MD_LOGO_W - w) * 0.5f, y + (MD_LOGO_H - h) * 0.5f, w, h }, lt,
               tex_marca_escura(c->logo) ? GFX_MARCA : GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, a);
      y += MD_LOGO_H;
    } else {
      // Sem logo, o nome; o longo quebra em duas linhas (DAK98).
      TxtLinha t = txt_linha(TXT_PAPEL_DISPLAY, c->titulo, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255);
      if ((float)t.w <= cw) { txt_desenhar_alpha(t, cx, y, a); y += (float)t.h; }
      else y += txt_bloco_corta(TXT_PAPEL_DISPLAY, c->titulo, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), cx, y, cw, (float)t.h * 1.02f, a, 2);
    }
    y += 12.0f;
    if (c->linha && c->linha[0]) {
      float lx = cx, alt = c->temRosto ? 36.0f : 27.0f;
      if (c->temRosto) { rostoEm((GfxRect){ cx, y, 36.0f, 36.0f }, c->rosto, c->rostoNome, a); lx += 36.0f + 12.0f; }
      TxtLinha t = txt_linha_corta(TXT_PAPEL_BODY_L_STRONG, c->linha, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255, cx + cw - lx);
      txt_desenhar_alpha(t, lx, y + (alt - (float)t.h) * 0.5f, a);
      y += alt + 12.0f;
    }
    float ye = ay + lh - 20.0f;
    if (c->texto && c->texto[0]) {
      float lead = sinopse_entrelinha(TXT_PAPEL_BODY, 28.0f);
      int linhas = (int)((ye - (c->estado && c->estado[0] ? 8.0f : -20.0f) - y) / lead);
      if (linhas > 3) linhas = 3;
      if (linhas >= 1)
        txt_bloco_corta(sinopse_estilo(TXT_PAPEL_BODY), c->texto, GFX_TOK_BYTES(NV_C_GLASS_FG), cx, y, cw, lead,
                        a * GFX_TOK_A(NV_C_GLASS_FG_88), linhas);
    }
    if (c->estado && c->estado[0]) {
      float ex = cx, yc = ye + 10.0f;
      if (c->ponto) {
        float r = GFX_TOK_R(NV_C_V3_ERRO), g = GFX_TOK_G(NV_C_V3_ERRO), b = GFX_TOK_B(NV_C_V3_ERRO);
        if (c->ponto == 1) ajustes_acento(&r, &g, &b);
        gfx_cor((GfxRect){ cx, yc - 4.0f, 8.0f, 8.0f }, 0.5f, r, g, b, a);
        ex += 8.0f + 12.0f;
      }
      TxtLinha t = txt_linha_corta(TXT_PAPEL_CAPTION_STRONG, c->estado, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, cx + cw - ex);
      txt_desenhar_alpha(t, ex, yc - (float)t.h * 0.5f, a * GFX_TOK_A(NV_C_GLASS_FG_88));
    }
  }
  if (a > 0.3f) {
    ponteiro_camada();
    ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, pontFora, 0, 0);
    ponteiro_alvo(m.x, m.y, m.w, m.h, NULL, NULL, 0, 0);
  }
  { float x;
    unsigned chip = ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP;
    for (int i = 0; i < nBotoes(); i++) { x = bot[i].x; by = bot[i].y;
      GfxRect r = { x, by, modal21_botao_largura(rotuloBotao(i), iconeBotao(i)), MODAL21_BOTAO_H };
      gfx_cor(r, 0.5f, GFX_TOK_RGB(chip), GFX_TOK_A(chip) * a * (1.0f - focoModal(i)));
      botaoModalTV(r, i, iconeBotao(i), modalAviso ? modalEstiloBotao(i) : MODAL21_BTN_NORMAL, a);
    } }
  if (c->resultado && c->estado && c->estado[0]) {   // total de votos e prazo, na ponta da linha do Ok
    TxtLinha t = txt_linha(TXT_PAPEL_LABEL_S, c->estado, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    txt_desenhar_alpha(t, m.x + m.w - MD_PAD - (float)t.w, by + (MODAL21_BOTAO_H - (float)t.h) * 0.5f,
                       a * GFX_TOK_A(NV_C_GLASS_FG_66));
  }
  if (c->salvos) {   // "Salvos" e a seta: o lado para onde a tecla leva
    float xr = m.x + m.w - MD_PAD, yc = by + MODAL21_BOTAO_H * 0.5f, ap = a * GFX_TOK_A(NV_C_GLASS_FG_66);
    TxtLinha t = txt_linha(TXT_PAPEL_LABEL_S, i18n("Salvos"), GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    float x0 = xr - 20.0f - 6.0f - (float)t.w;
    txt_desenhar_alpha(t, x0, yc - (float)t.h * 0.5f, ap);
    gfx_icone((GfxRect){ xr - 20.0f, yc - 10.0f, 20.0f, 20.0f }, "aj_chevron-right", GFX_TOK_RGB(NV_C_GLASS_FG), ap);
    if (a > 0.3f) ponteiro_alvo(x0 - 10.0f, by, xr - x0 + 20.0f, MODAL21_BOTAO_H, NULL, pontSalvos, 0, 0);
  }
  return m.h;
}

static float layoutModalAviso(GfxRect m, float a, int desenha) {
  const IlhaModal *c = &modalM;
#ifdef NV_TOUCH_UI
  if (telefoneui_ativo()) return modalTelefone(m, c, a, desenha, 0);
#endif
  if (modalResumo()) return layoutModalResumo(m, a, desenha);
  if (avisoFormaIlha()) {
    char linha[240];
    snprintf(linha, sizeof linha, "%s%s%s", c->rostoNome, c->rostoNome[0] && c->estado[0] ? " · " : "", c->estado);
    PilulaCrescida p = { .arte = c->arte, .logo = c->logo, .titulo = c->titulo, .linha = c->rostoNome[0] ? linha : c->linha,
                         .texto = c->fala[0] ? c->fala : c->texto, .rosto = c->rosto, .rostoNome = c->rostoNome,
                         .temRosto = c->rostoNome[0] != 0, .salvos = c->salvos, .resultado = c->resultado };
    if (c->resultado) {   // TlcHt: "Obrigado pelo voto" em cima, a pergunta embaixo, sem arte
      snprintf(linha, sizeof linha, "%s%s%s", c->estado, c->estado[0] && c->linha[0] ? " · " : "", c->linha);
      p.arte = ""; p.titulo = c->kicker; p.texto = c->titulo; p.estado = linha;
    } else if (!c->salvos && strcmp(modalChave, ILHA_ACAO_CHAVE)) { p.texto = c->rodape; p.estado = c->estado; }   // o782PK
    return layoutPilulaCrescida(m, &p, a, desenha);
  }
  if (desenha) modalBotaoLinhas = 1;
  if (c->cabecalho == 2) return layoutModalPergunta(m, a, desenha);
  if (c->cabecalho) return layoutModalCabecalho(m, a, desenha);
  if (modalLista()) return layoutModalLista(m, a, desenha);
  if (layout_tv_ativo()) {
    // I07 (EF7JT) capa de 96x144, I06 (FNpd5) rosto de 56: o texto fica centrado
    // no lado dele e as acoes saem 40 abaixo.
    float pad = MODAL21_PERGUNTA_PAD, x = m.x + pad, ad = desenha ? a : 0.0f;
    const char *cabTit = c->titulo[0] ? c->titulo : c->kicker;
    float y0 = modal21_cabecalho_relogio(m, pad, m.y + pad, cabTit, ad);
    int ehJuntos = !strncmp(modalChave, "juntos:c:", 9);
    int arte = c->arte[0] != 0;
    int rosto = !arte && (c->rosto[0] || c->rostoNome[0]);
    float ladoW = 0.0f, ladoH = 0.0f;
    if (arte) {
      float asp = tex_aspecto(c->arte);
      if (asp > 0.05f && asp < 1.0f) { ladoW = 96.0f; ladoH = 144.0f; }
      else { ladoW = 200.0f; ladoH = 112.0f; }
    } else if (rosto) {
      ladoW = 56.0f; ladoH = 56.0f;
    }
    float cx = x + (ladoW > 0.0f ? ladoW + (rosto ? 16.0f : 24.0f) : 0.0f);
    float cw = m.x + m.w - pad - cx;
    int ehPedido = !strncmp(modalChave, "pedido:", 7);
    float y = y0;
    if (ehJuntos && c->rostoNome[0]) {
      char deBuf[96];
      snprintf(deBuf, sizeof deBuf, i18n("De %s"), c->rostoNome);
      float hTexto = c->texto[0] ? 6.0f + txt_bloco_corta(TXT_PAPEL_BODY_L, c->texto, GFX_TOK_BYTES(NV_C_GLASS_FG),
                                                        cx, -4000.0f, cw, MODAL21_LINHA, 0.0f, 4) : 0.0f;
      y = y0 + fmaxf(0.0f, (ladoH - MODAL21_LINHA - hTexto) * 0.5f);
      TxtLinha td = txt_linha_corta(TXT_PAPEL_BODY_L, deBuf, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, cw);
      if (desenha) txt_desenhar_alpha(td, cx, y - 2.0f + (MODAL21_LINHA - (float)td.h) * 0.5f, ad);
      y += MODAL21_LINHA + 6.0f;
    } else if (ehPedido) {
      TxtLinha tn = txt_linha_corta(TXT_PAPEL_BODY_L, c->rostoNome, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, cw);
      TxtLinha tb = c->texto[0] ? txt_linha_corta(TXT_PAPEL_CAPTION, c->texto, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, cw)
                                : (TxtLinha){ 0 };
      float bloco = MODAL21_LINHA + (tb.h ? 22.0f : 0.0f);
      y = y0 + (ladoH - bloco) * 0.5f;
      if (desenha) {
        txt_desenhar_alpha(tn, cx, y + (MODAL21_LINHA - (float)tn.h) * 0.5f, ad);
        if (tb.h) txt_desenhar_alpha(tb, cx, y + MODAL21_LINHA + (22.0f - (float)tb.h) * 0.5f, ad * GFX_TOK_A(NV_C_GLASS_FG_66));
      }
      y += bloco;
    } else if (c->linha[0]) {
      TxtLinha tl = txt_linha_corta(TXT_PAPEL_BODY_L, c->linha, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, cw);
      if (desenha) txt_desenhar_alpha(tl, cx, y, ad * GFX_TOK_A(NV_C_GLASS_FG_66));
      y += (float)tl.h + 8.0f;
    }
    if (c->nota[0]) {
      TxtLinha tn = txt_linha_corta(TXT_PAPEL_CAPTION, c->nota, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, cw);
      if (desenha) txt_desenhar_alpha(tn, cx, y, ad * GFX_TOK_A(NV_C_GLASS_FG_66));
      y += (float)tn.h + 6.0f;
    }
    if (c->texto[0] && !ehPedido) {
      y += txt_bloco_corta(TXT_PAPEL_BODY_L, c->texto, GFX_TOK_BYTES(NV_C_GLASS_FG),
                           cx, y, cw, MODAL21_LINHA, desenha ? ad * GFX_TOK_A(NV_C_GLASS_FG_66) : 0.0f, 4);
    }
    if (c->fala[0]) {
      y += 12.0f;
      float fh = txt_bloco_corta(TXT_PAPEL_BODY, c->fala, GFX_TOK_BYTES(NV_C_GLASS_FG),
                                 cx + 18.0f, y, cw - 18.0f, 28.0f, desenha ? ad : 0.0f, 3);
      if (desenha) gfx_cor((GfxRect){ cx, y + 2.0f, 3.0f, fh - 4.0f }, 0.0f,
                           GFX_TOK_RGB(NV_C_GLASS_FG), GFX_TOK_A(NV_C_GLASS_DIVIDER) * ad);
      y += fh;
    }
    if (c->lista[0][0] && c->resultado) {
      y += 12.0f;
      for (int i = 0; i < 3 && c->lista[i][0]; i++) {
        char pc[16];
        int p = c->pct[i] < 0 ? 0 : c->pct[i] > 100 ? 100 : c->pct[i];
        float cr, cg, cb;
        snprintf(pc, sizeof pc, "%u%%", (unsigned)p);
        {
          unsigned ct = (c->escolha == i + 1) ? NV_C_GLASS_FG : NV_C_GLASS_FG_88;
          TxtLinha pn = txt_linha(TXT_PAPEL_CAPTION_STRONG, pc, GFX_TOK_BYTES(ct), 255);
          TxtLinha pt = txt_linha_corta(TXT_PAPEL_CAPTION, c->lista[i], GFX_TOK_BYTES(ct), 255, cw - (float)pn.w - 20.0f);
          if (desenha) {
            txt_desenhar_alpha(pt, cx, y, ad);
            txt_desenhar_alpha(pn, cx + cw - (float)pn.w, y, ad);
            ajustes_acento(&cr, &cg, &cb);
            gfx_cor((GfxRect){ cx, y + (float)pt.h + 8.0f, cw, 6.0f }, 0.5f,
                    GFX_TOK_RGB(NV_C_GLASS_DIVIDER), GFX_TOK_A(NV_C_GLASS_DIVIDER) * ad);
            if (p > 0) {
              float fw = cw * (float)p / 100.0f;
              if (fw < 6.0f) fw = 6.0f;
              gfx_cor((GfxRect){ cx, y + (float)pt.h + 8.0f, fw, 6.0f }, 0.5f, cr, cg, cb,
                      (c->escolha == i + 1 ? 1.0f : 0.55f) * ad);
            }
          }
          y += (float)pt.h + 28.0f;
        }
      }
    } else if (c->lista[0][0]) {
      y += 10.0f;
      for (int i = 0; i < 3 && c->lista[i][0]; i++) {
        TxtLinha lt = txt_linha_corta(TXT_PAPEL_CAPTION, c->lista[i], GFX_TOK_BYTES(NV_C_GLASS_FG), 255, cw - 20.0f);
        if (desenha) {
          gfx_cor((GfxRect){ cx + 4.0f, y + 12.0f - 3.0f, 6.0f, 6.0f }, 0.5f,
                  GFX_TOK_RGB(NV_C_GLASS_FG), 0.45f * ad);
          txt_desenhar_alpha(lt, cx + 18.0f, y + 12.0f - (float)lt.h * 0.5f, ad * GFX_TOK_A(NV_C_GLASS_FG_88));
        }
        y += 26.0f;
      }
    }
    if (c->chips[0][0] && !(ehPedido && c->texto[0])) {   // FNpd5: os gostos ja estao na frase
      float chx = cx;
      y += 12.0f;
      for (int i = 0; i < 3 && c->chips[i][0]; i++) {
        TxtLinha tc = txt_linha(TXT_PAPEL_CAPTION, c->chips[i], GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
        float w = (float)tc.w + 28.0f;
        if (chx + w > cx + cw) break;
        if (desenha) {
          unsigned chipTok = ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP;
          gfx_cor((GfxRect){ chx, y, w, 34.0f }, 0.5f, GFX_TOK_RGB(chipTok), GFX_TOK_A(chipTok) * ad);
          txt_desenhar_alpha(tc, chx + 14.0f, y + 17.0f - (float)tc.h * 0.5f, ad * GFX_TOK_A(NV_C_GLASS_FG_88));
        }
        chx += w + 10.0f;
      }
      y += 34.0f;
    }
    if (c->estado[0]) {
      TxtLinha ts = txt_linha_corta(TXT_PAPEL_CAPTION, c->estado, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, cw);
      y += 8.0f;
      if (desenha) txt_desenhar_alpha(ts, cx, y, ad * GFX_TOK_A(NV_C_GLASS_FG_66));
      y += (float)ts.h;
    }
    if (desenha && ladoW > 0.0f) {
      if (arte) {
        GfxRect ra = { x, y0, ladoW, ladoH };
        GLuint tex = tex_obter_larg(c->arte, ladoW);
        if (tex) {
          gfx_tex_aspect_atual = tex_aspecto(c->arte);
          gfx_rect(ra, tex, GFX_CARD, 0.0f, 0.0f, 0.0f, 12.0f / ladoH, 0, 0, 0, a);
          gfx_tex_aspect_atual = 0.0f;
        } else {
          gfx_cor(ra, 12.0f / ladoH, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, a);
        }
      } else if (rosto) {
        rostoEm((GfxRect){ x, y0, ladoW, ladoH }, c->rosto, c->rostoNome, a);
      }
    }
    float colFim = y;
    float ladoFim = y0 + ladoH;
    float corpoFim = colFim > ladoFim ? colFim : ladoFim;
    float by = corpoFim + MODAL21_ACOES_VAO;
    float rodapeGap = 0.0f, rodapeH = 0.0f;
    GfxRect bot[ILHA_MODAL_BOTOES] = {{0}};
    int temSalvos = c->salvos != 0;
    TxtLinha tr = { 0 }, tv = { 0 };
    float rodapeW = 0.0f;
    if (temSalvos) {
      tr = txt_linha(TXT_PAPEL_CAPTION, i18n("Salvos"), GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
      tv = txt_linha(TXT_PAPEL_BODY_L, "\xe2\x80\xba", GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
      rodapeW = (float)tr.w + 8.0f + (float)tv.w;
    }
    float areaW = m.w - 2.0f * pad - (rodapeW > 0.0f ? rodapeW + 24.0f : 0.0f);
    if (areaW < 120.0f) areaW = 120.0f;
    float botH = modalBotoesLinhas(x, by, areaW, 1, bot);
    if (!c->salvos && c->rodape[0] && !ehPedido) {
      rodapeGap = 14.0f;
      rodapeH = txt_bloco_corta(TXT_PAPEL_CAPTION, c->rodape, GFX_TOK_BYTES(NV_C_GLASS_FG),
                                x, by + botH + rodapeGap, m.w - 2.0f * pad, 24.0f,
                                desenha ? a * GFX_TOK_A(NV_C_GLASS_FG_66) : 0.0f, 2);
    }
    if (!desenha) return by + botH + rodapeGap + rodapeH + pad - m.y;
    modalBotoesGuardar(bot, botH);
    if (a > 0.3f) {
      ponteiro_camada();
      ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, pontFora, 0, 0);
      ponteiro_alvo(m.x, m.y, m.w, m.h, NULL, NULL, 0, 0);
    }
    {
      for (int i = 0; i < nBotoes(); i++) botaoModalTV(bot[i], i, NULL, modalEstiloBotao(i), a);
      if (temSalvos) {
        float xr = m.x + m.w - pad, yc = by + MODAL21_BOTAO_H * 0.5f;
        float x0 = xr - rodapeW;
        txt_desenhar_alpha(tr, x0, yc - (float)tr.h * 0.5f, a * GFX_TOK_A(NV_C_GLASS_FG_66));
        txt_desenhar_alpha(tv, xr - (float)tv.w, yc - (float)tv.h * 0.5f - 2.0f, a * GFX_TOK_A(NV_C_GLASS_FG_88));
        if (a > 0.3f) ponteiro_alvo(x0 - 10.0f, by, xr - x0 + 20.0f, MODAL21_BOTAO_H, NULL, pontSalvos, 0, 0);
      }
    }
    return by + botH + rodapeGap + rodapeH + pad - m.y;
  }
  float ax = m.x + MD_PAD, ay = m.y + MD_PAD;
  int arte = c->arte[0] != 0, rosto = !arte && (c->rosto[0] || c->rostoNome[0]);
  int tile = !arte && !rosto && c->icone[0];
  float ladoW = arte ? arteLadoW(c->arte) : rosto ? MG_LADO : tile ? MG_TILE : 0.0f;
  float ladoH = arte ? MD_ARTE_H : rosto ? MG_LADO : tile ? MG_TILE : 0.0f;
  float cx = ax + (ladoW > 0.0f ? ladoW + 32.0f : 0.0f), cw = m.x + m.w - MD_PAD - cx;
  float y, colH, corpoH, y0, by;
  float ad = desenha ? a : 0.0f;
  int i, passo;
  // Com o ROSTO a coluna fica centrada nele, e para isso ela e medida antes
  // (passo 0, alfa 0); com arte ou ladrilho ela vai no topo e o desenho e um
  // passo so.
  y0 = ay; colH = 0.0f;
  for (passo = desenha && rosto ? 0 : 1; passo < 2; passo++) {
    float aa = passo == 0 ? 0.0f : ad;
    int vale = passo == 1 && desenha;
    y = y0;
    if (c->kicker[0]) {
      char up[160];
      float kx = cx;
      idioma_maiusc(up, sizeof up, c->kicker);
      if (arte && (c->rosto[0] || c->rostoNome[0])) {
        if (vale) rostoEm((GfxRect){ cx, y - 5.0f, 28.0f, 28.0f }, c->rosto, c->rostoNome, aa);
        kx += 38.0f;
      }
      if (vale) txt_tracking(TXT_MINI, up, 124, 124, 124, kx, y, aa, 1.8f);
      y += 18.0f + 8.0f;
    }
    { TxtLinha t = txt_linha(TXT_TITULO3, c->titulo, 246, 247, 252, 255);
      if ((float)t.w <= cw) {
        if (vale) txt_desenhar_alpha(t, cx, y, aa);
        y += (float)t.h;
      } else {
        // Titulo que nao cabe em uma linha (a pergunta da enquete, "Voce nao vai
        // mais receber enquetes") quebra em ate duas, em vez de virar reticencias.
        y += txt_bloco_corta(TXT_TITULO3, c->titulo, 246, 247, 252, cx, y, cw, (float)t.h * 1.02f, vale ? aa : 0.0f, 2);
      } }
    if (arte && (c->rosto[0] || c->rostoNome[0])) {
      // Avatar + tempo na COLUNA ("Maya · 2 h ago"), nunca sobreposto na
      // miniatura 16:9 — a moldura da arte fica limpa.
      const char *meta = c->linha[0] ? c->linha : c->rostoNome;
      TxtLinha t = txt_linha_corta(TXT_ILHA_FORTE, meta, 246, 247, 252, 255, cw - 44.0f);
      y += 10.0f;
      if (vale) {
        rostoEm((GfxRect){ cx, y, 30.0f, 30.0f }, c->rosto, c->rostoNome, aa);
        txt_desenhar_alpha(t, cx + 42.0f, y + 15.0f - (float)t.h * 0.5f, aa);
      }
      y += 30.0f;
    }
    if (c->linha[0] && !(arte && (c->rosto[0] || c->rostoNome[0]))) {
      TxtLinha t = txt_linha_corta(TXT_DET_META2, c->linha, 190, 192, 198, 255, cw);
      y += 10.0f;
      if (vale) txt_desenhar_alpha(t, cx, y, aa);
      y += (float)t.h;
    }
    if (c->nota[0]) {
      TxtLinha t = txt_linha_corta(TXT_CAPTION2, c->nota, 128, 130, 136, 255, cw);
      y += 4.0f;
      if (vale) txt_desenhar_alpha(t, cx, y, aa);
      y += (float)t.h;
    }
    if (c->texto[0]) {
      y += 10.0f;
      y += txt_bloco_corta(TXT_CAPTION, c->texto, 176, 180, 190, cx, y, cw, 30.0f, vale ? aa : 0.0f, 3);
    }
    if (c->fala[0]) {
      float h;
      y += 14.0f;
      h = txt_bloco_corta(TXT_HERO_SIN, c->fala, 220, 221, 224, cx + 21.0f, y, cw - 21.0f, 30.0f, vale ? aa : 0.0f, 3);
      if (vale) gfx_cor((GfxRect){ cx, y + 2.0f, 3.0f, h - 4.0f }, 0.0f, 1.0f, 1.0f, 1.0f, 0.16f * aa);
      y += h;
    }
    if (c->lista[0][0] && c->resultado) {
      // RESULTADO DA ENQUETE: texto, porcentagem na ponta e o trilho de 6 px.
      y += 14.0f;
      for (i = 0; i < 3 && c->lista[i][0]; i++) {
        char pc[8];
        int p = c->pct[i] < 0 ? 0 : c->pct[i] > 100 ? 100 : c->pct[i];
        float pw, cr, cg, cb;
        snprintf(pc, sizeof pc, "%d%%", p);
        { TxtLinha n = txt_linha(TXT_CAPTION, pc, c->escolha == i + 1 ? 246 : 190, c->escolha == i + 1 ? 247 : 192, c->escolha == i + 1 ? 252 : 198, 255);
          TxtLinha t = txt_linha_corta(TXT_CAPTION, c->lista[i], c->escolha == i + 1 ? 246 : 190, c->escolha == i + 1 ? 247 : 192, c->escolha == i + 1 ? 252 : 198, 255, cw - (float)n.w - 24.0f);
          pw = (float)n.w;
          if (vale) {
            txt_desenhar_alpha(t, cx, y, aa);
            txt_desenhar_alpha(n, cx + cw - pw, y, aa);
            ajustes_acento(&cr, &cg, &cb);
            gfx_cor((GfxRect){ cx, y + (float)t.h + 8.0f, cw, 6.0f }, 0.5f, 1.0f, 1.0f, 1.0f, 0.12f * aa);
            if (p > 0) gfx_cor((GfxRect){ cx, y + (float)t.h + 8.0f, cw * (float)p / 100.0f < 6.0f ? 6.0f : cw * (float)p / 100.0f, 6.0f }, 0.5f, cr, cg, cb, (c->escolha == i + 1 ? 1.0f : 0.55f) * aa);
          }
          y += (float)t.h + 8.0f + 6.0f + 16.0f;
        }
      }
    } else if (c->lista[0][0]) {
      y += 12.0f;
      for (i = 0; i < 3 && c->lista[i][0]; i++) {
        TxtLinha t = txt_linha_corta(TXT_CAPTION, c->lista[i], 190, 192, 198, 255, cw - 22.0f);
        if (vale) {
          gfx_cor((GfxRect){ cx + 4.0f, y + 14.0f - 3.5f, 7.0f, 7.0f }, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_F2F2F0), 0.40f * aa);
          txt_desenhar_alpha(t, cx + 22.0f, y + 14.0f - (float)t.h * 0.5f, aa);
        }
        y += 28.5f;
      }
    }
    if (c->chips[0][0]) {
      float x = cx;
      y += 14.0f;
      for (i = 0; i < 3 && c->chips[i][0]; i++) {
        TxtLinha t = txt_linha(TXT_HERO_META, c->chips[i], 200, 202, 206, 255);
        float w = (float)t.w + 32.0f;
        if (x + w > cx + cw) break;
        if (vale) {
          gfx_cor((GfxRect){ x, y, w, 38.0f }, 0.5f, 1.0f, 1.0f, 1.0f, 0.08f * aa);
          txt_desenhar_alpha(t, x + 16.0f, y + 19.0f - (float)t.h * 0.5f, aa);
        }
        x += w + 10.0f;
      }
      y += 38.0f;
    }
    if (c->estado[0]) {
      TxtLinha t = txt_linha_corta(TXT_CAPTION2, c->estado, 168, 170, 176, 255, cw);
      // Na base da coluna (o margin-top:auto do mockup): alinhada ao pe da arte.
      float ye = ladoH > 0.0f && y0 + ladoH - (float)t.h > y + 12.0f ? y0 + ladoH - (float)t.h : y + 12.0f;
      if (vale) txt_desenhar_alpha(t, cx, ye, aa);
      y = ye + (float)t.h;
    }
    colH = y - y0;
    // Rosto: a coluna fica centrada nele (align-items:center no mockup).
    if (passo == 0 && rosto && colH < ladoH) y0 = ay + (ladoH - colH) * 0.5f;
  }
  corpoH = colH > ladoH ? colH : ladoH;
  by = ay + corpoH + 24.0f;
  if (!desenha) return MD_PAD + corpoH + 24.0f + BOTAO_H_SECUNDARIO + MD_PAD;
  // O lado esquerdo.
  if (arte) {
    GfxRect ra = { ax, ay, ladoW, MD_ARTE_H };
    GLuint tex = tex_obter_larg(c->arte, MD_ARTE_W);
    if (tex) {
      gfx_tex_aspect_atual = tex_aspecto(c->arte);
      gfx_rect(ra, tex, GFX_CARD, 0.0f, 0.0f, 0.0f, 18.0f / MD_ARTE_H, 0, 0, 0, a);
      gfx_tex_aspect_atual = 0.0f;
    } else gfx_cor(ra, 18.0f / MD_ARTE_H, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, a);
    // O rosto de quem mandou nao cobre a miniatura: vai na coluna, junto do
    // nome/tempo (ver o bloco "Avatar + tempo" na medicao acima).
  } else if (rosto) {
    rostoEm((GfxRect){ ax, ay, MG_LADO, MG_LADO }, c->rosto, c->rostoNome, a);
  } else if (tile) {
    // O icone do ladrilho no acento (versao nova, aviso do dono) e no
    // vermelho no erro (Trakt, queda), como no mockup.
    float cr, cg, cb;
    corDoTipo(c->tipo == ILHA_ERRO ? ILHA_ERRO : ILHA_ACENTO, &cr, &cg, &cb);
    gfx_cor((GfxRect){ ax, ay, MG_TILE, MG_TILE }, 26.0f / MG_TILE, 1.0f, 1.0f, 1.0f, 0.08f * a);
    gfx_icone((GfxRect){ ax + (MG_TILE - 38.0f) * 0.5f, ay + (MG_TILE - 38.0f) * 0.5f, 38.0f, 38.0f },
              c->icone, cr, cg, cb, a);
  }
  // Botoes. O ponteiro: o fundo inteiro fecha, o modal absorve, cada botao foca.
  if (a > 0.3f) {
    ponteiro_camada();
    ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, pontFora, 0, 0);
    ponteiro_alvo(m.x, m.y, m.w, m.h, NULL, NULL, 0, 0);
  }
  { float x = ax;
    for (i = 0; i < nBotoes(); i++) {
      const char *rot = rotuloBotao(i), *ic = iconeBotao(i);
      float w = plrui_botao_largura(rot, ic);
      GfxRect r = { x, by, w, BOTAO_H_SECUNDARIO };
      // O BOTAO DE ILHA do Glass UI (plrui_botao): repouso branco 8% (solido
      // #24262C), foco cheio no acento com a luz, sem aro.
      plrui_botao(x, by + (BOTAO_H_SECUNDARIO - 60.0f) * 0.5f, rot, ic, modalFocoA[i], a);
      if (a > 0.3f) ponteiro_alvo(r.x, r.y, r.w, r.h, pontFoco, NULL, i, 0);
      x += w + BOTAO_GAP;
    } }
  // Na ponta: "Salvos ›" (o lado para onde a seta leva) ou a nota do rodape.
  if (c->salvos || c->rodape[0]) {
    TxtLinha t = txt_linha(TXT_CAPTION2, c->salvos ? i18n("Salvos") : c->rodape, 150, 152, 158, 255);
    TxtLinha v = txt_linha(TXT_CALLOUT, "›", 176, 180, 190, 255);
    float xr = m.x + m.w - MD_PAD, yc = by + BOTAO_H_SECUNDARIO * 0.5f;
    float x0 = c->salvos ? xr - (float)v.w - 8.0f - (float)t.w : xr - (float)t.w;
    txt_desenhar_alpha(t, x0, yc - (float)t.h * 0.5f, a * 0.9f);
    if (c->salvos) {
      txt_desenhar_alpha(v, xr - (float)v.w, yc - (float)v.h * 0.5f - 2.0f, a * 0.9f);
      if (a > 0.3f) ponteiro_alvo(x0 - 10.0f, by, xr - x0 + 20.0f, BOTAO_H_SECUNDARIO, NULL, pontSalvos, 0, 0);
    }
  }
  return MD_PAD + corpoH + 24.0f + BOTAO_H_SECUNDARIO + MD_PAD;
}

static float layoutModalResumo(GfxRect m, float a, int desenha) {
  const IlhaCartao *c = &modalC;
  const char *cab, *arte, *t1; char t2[420] = "", t3[160] = "";
  float pad = 28.0f, x = m.x + pad, cw = m.w - 2.0f * pad, y, pr = -1.0f, lw = 192.0f, tx, tw, ty, ad = desenha ? a : 0.0f, asp;
  int ponto = !modalAviso;
  if (modalAviso) {
    cab = modalM.titulo; arte = modalM.arte; t1 = modalM.linha; pr = modalM.progresso;
    snprintf(t2, sizeof t2, "%s", modalM.texto); snprintf(t3, sizeof t3, "%s", modalM.estado);
  } else {
    arte = c->arte[0] ? c->arte : c->poster; t1 = c->titulo;
    cab = modalQual == ILHA_VIVO ? i18n("Pausado") : modalQual == ILHA_ESTREIA ? i18n("Epis\xc3\xb3" "dio novo") : c->pessoa;
    if (c->serie && c->t > 0 && c->e > 0) {
      if (c->epNome[0]) snprintf(t2, sizeof t2, i18n("T%dE%d \xc2\xb7 %s"), c->t, c->e, c->epNome);
      else snprintf(t2, sizeof t2, i18n("T%dE%d"), c->t, c->e);
    }
    if (modalQual == ILHA_VIVO) {
      int mi = c->restanteMin < 1 ? 1 : c->restanteMin; char h[16], f[64]; time_t fim = time(NULL) + mi * 60; struct tm q;
      localtime_r(&fim, &q); hora_tela(h, sizeof h, &q);
      snprintf(t3, sizeof t3, i18n("%d min restantes"), mi); snprintf(f, sizeof f, i18n("Termina \xc3\xa0s %s"), h);
      snprintf(t3 + strlen(t3), sizeof t3 - strlen(t3), "  \xc2\xb7  %s", f);
      pr = c->progresso;
    } else if (modalQual == ILHA_AMIGO) snprintf(t3, sizeof t3, i18n("%s \xc2\xb7 agora"), c->pessoa);
    else if (modalQual == ILHA_ESTREIA) snprintf(t3, sizeof t3, "%s", c->quando);
  }
  // Topo: o estado (ou a pergunta) e o relogio com o perfil.
  y = modal21_cabecalho_relogio(m, pad, m.y + pad, ponto ? "" : cab, ad);
  if (ponto) {
    float yc = m.y + pad + 17.0f, r = 0.30f, g = 0.82f, b = 0.47f;
    TxtLinha l = txt_linha_corta(TXT_PAPEL_LABEL_S, cab, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, cw - 200.0f);
    if (modalQual == ILHA_AMIGO) { r = 1.0f; g = 0.353f; b = 0.322f; }
    if (desenha) { gfx_cor((GfxRect){ x, yc - 5.0f, 10.0f, 10.0f }, 0.5f, r, g, b, ad); txt_desenhar_alpha(l, x + 20.0f, yc - (float)l.h * 0.5f, ad * GFX_TOK_A(NV_C_GLASS_FG_88)); }
  }
  // A cena, com o fio do que ja passou. Cartaz em pe fica em 2:3.
  asp = arte[0] ? tex_aspecto(arte) : 0.0f; if (asp > 0.05f && asp < 1.0f) lw = 72.0f;
  if (desenha) {
    GfxRect ra = { x, y, lw, 108.0f }; GLuint tex = arte[0] ? tex_obter_larg(arte, 480) : 0;
    if (tex) { gfx_tex_aspect_atual = asp; gfx_rect(ra, tex, GFX_CARD, 0.0f, 0.0f, 0.0f, 14.0f / 108.0f, 0, 0, 0, a); gfx_tex_aspect_atual = 0.0f; }
    else gfx_cor(ra, 14.0f / 108.0f, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, a);
    if (pr >= 0.0f) { float w = lw - 20.0f; gfx_cor((GfxRect){ x + 10.0f, y + 94.0f, w, 4.0f }, 0.5f, 1, 1, 1, 0.32f * a);
      gfx_cor((GfxRect){ x + 10.0f, y + 94.0f, fmaxf(4.0f, w * fminf(1.0f, pr)), 4.0f }, 0.5f, 1, 1, 1, a); }
  }
  tx = x + lw + 24.0f; tw = cw - lw - 24.0f; ty = y;
  if (t1[0]) { TxtLinha l = txt_linha_corta(modalAviso ? TXT_PAPEL_BODY_L_STRONG : TXT_PAPEL_TITLE, t1, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, tw); if (desenha) txt_desenhar_alpha(l, tx, ty, ad); ty += (float)l.h + 6.0f; }
  if (t2[0]) ty += txt_bloco_corta(TXT_PAPEL_BODY, t2, GFX_TOK_BYTES(NV_C_GLASS_FG), tx, ty, tw, 27.0f, ad * GFX_TOK_A(NV_C_GLASS_FG_88), modalAviso ? 2 : 1) + 6.0f;
  if (t3[0]) ty += txt_bloco_corta(TXT_PAPEL_LABEL_S, t3, GFX_TOK_BYTES(NV_C_GLASS_FG), tx, ty, tw, 24.0f, ad * GFX_TOK_A(NV_C_GLASS_FG_66), modalAviso ? 2 : 1);
  y = fmaxf(y + 108.0f, ty) + 20.0f;
  if (desenha) gfx_cor((GfxRect){ x, y, cw, 1.0f }, 0.0f, GFX_TOK_RGB(NV_C_GLASS_DIVIDER), GFX_TOK_A(NV_C_GLASS_DIVIDER) * a);
  y += 21.0f;
  if (desenha) {
    int n = nBotoes(); float nat[ILHA_MODAL_BOTOES] = {0}, w[ILHA_MODAL_BOTOES] = {0}, bx = x;
    if (a > 0.3f) { ponteiro_camada(); ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, pontFora, 0, 0); ponteiro_alvo(m.x, m.y, m.w, m.h, NULL, NULL, 0, 0); }
    for (int i = 0; i < n; i++) nat[i] = modal21_botao_largura(rotuloBotao(i), iconeBotao(i));
    modal21_botoes_dividir(cw, n, nat, w);
    for (int i = 0; i < n; i++) { GfxRect r = { bx, y, w[i], 60.0f }; modal21_botao(r, rotuloBotao(i), iconeBotao(i), i == modalFoco, MODAL21_BTN_NORMAL, a); if (a > 0.3f) ponteiro_alvo(r.x, r.y, r.w, r.h, pontFoco, modalAviso ? pontAtivar : NULL, i, 0); bx += w[i] + MODAL21_BOTAO_GAP; }
  }
  return y + 60.0f + pad - m.y;
}

// PAINEL DA CARGA DA HOME na TV (sumw7, I0slsC; 640x292): titulo e tempo, os
// add-ons com a contagem, a barra branca de 6, dois quadros de 60 e Fechar.
static void painelCargaTV(GfxRect m, float a) {
  const IlhaAtvCarga *k = &atvCarga;
  float x = m.x + MD_PAD, w = m.w - 2.0f * MD_PAD, dir = x + w, fraco = a * GFX_TOK_A(NV_C_GLASS_FG_66);
  float alvoB = !k->ativo ? 1.0f : k->total > 0 ? fminf(1.0f, (float)k->prontos / (float)k->total) : 0.18f;
  int quieto = anim_politica_reduzida || ajustes_animacoes_reduzidas();
  unsigned seg = k->ms / 1000u;
  char b[32];
  TxtLinha t;
  if (a < 0.01f) return;
  snprintf(b, sizeof b, "%u:%02u", seg / 60u, seg % 60u);
  t = txt_linha(TXT_PAPEL_CAPTION, b, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
  txt_desenhar_alpha(t, dir - (float)t.w, m.y + 49.5f - (float)t.h * 0.5f, fraco);
  t = txt_linha_corta(TXT_PAPEL_TITLE, atvTitulo, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255, w - (float)t.w - 24.0f);
  txt_desenhar_alpha(t, x, m.y + 49.5f - (float)t.h * 0.5f, a);
  t = txt_linha(TXT_PAPEL_CAPTION, i18n("Add-ons"), GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
  txt_desenhar_alpha(t, x, m.y + 92.5f - (float)t.h * 0.5f, fraco);
  snprintf(b, sizeof b, "%d / %d", k->prontos, k->total);
  t = txt_linha(TXT_PAPEL_CAPTION_STRONG, b, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255);
  txt_desenhar_alpha(t, dir - (float)t.w, m.y + 92.5f - (float)t.h * 0.5f, a);
  atvBarraA = quieto ? alvoB : anim_mola(atvBarraA, alvoB, ilhaDtQuadro, NV_MOTION_VEIL_K);
  { GfxRect tr = { x, m.y + 117.0f, w, 6.0f };
    float f = tr.w * anim_clamp(atvBarraA, 0.0f, 1.0f);
    gfx_cor(tr, 0.5f, GFX_TOK_RGB(NV_C_GLASS_SEG_ON), GFX_TOK_A(NV_C_GLASS_SEG_ON) * a);
    if (f > 6.0f) gfx_cor((GfxRect){ tr.x, tr.y, f, tr.h }, 0.5f, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), a);
    // A luz que varre o trecho cheio, so enquanto carrega.
    if (k->ativo && !quieto && f > 40.0f) {
      float lw = 70.0f, lx = tr.x - lw + (f + lw) * (float)(SDL_GetTicks() % 1400u) / 1400.0f;
      float l0 = fmaxf(lx, tr.x), l1 = fminf(lx + lw, tr.x + f);
      if (l1 - l0 > 4.0f) gfx_cor((GfxRect){ l0, tr.y, l1 - l0, tr.h }, 0.5f, GFX_TOK_RGB(NV_C_BG_NEUTRAL), 0.18f * a);
    } }
  for (int i = 0; i < 2; i++) {
    int v = i ? k->falhas : k->fileiras;
    GfxRect q = { x + (float)i * ((w - 16.0f) * 0.5f + 16.0f), m.y + 139.0f, (w - 16.0f) * 0.5f, 60.0f };
    unsigned chip = ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP;
    unsigned tom = i && v > 0 ? NV_C_STATUS_RED : NV_C_TEXT_PRIMARY;
    gfx_cor(q, 20.0f / q.h, GFX_TOK_RGB(chip), GFX_TOK_A(chip) * a);
    snprintf(b, sizeof b, "%d", v);
    t = txt_linha(TXT_PAPEL_TITLE, b, GFX_TOK_BYTES(tom), 255);
    txt_desenhar_alpha(t, q.x + 16.0f, m.y + 159.5f - (float)t.h * 0.5f, a);
    t = txt_linha(TXT_PAPEL_CAPTION, i18n(i ? "Falhas" : "Fileiras"), GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    txt_desenhar_alpha(t, q.x + 16.0f, m.y + 187.0f - (float)t.h * 0.5f, fraco);
  }
  if (a > 0.3f) {
    ponteiro_camada();
    ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, pontFora, 0, 0);
    ponteiro_alvo(m.x, m.y, m.w, m.h, NULL, NULL, 0, 0);
  }
  botaoModalTV((GfxRect){ x, m.y + 215.0f, modal21_botao_largura(rotuloBotao(0), NULL), MODAL21_BOTAO_H }, 0, NULL,
               MODAL21_BTN_NORMAL, a);
}

static void desenharModal(GfxRect m, float a) {
  const IlhaCartao *c = &modalC;
  if (modalAviso) { if (a >= 0.01f) layoutModalAviso(m, a, 1); return; }
#ifdef NV_TOUCH_UI
  if (telefoneui_ativo() && !modalAtividade) {
    IlhaModal mobile = {0};
    snprintf(mobile.titulo, sizeof mobile.titulo, "%s", c->titulo);
    snprintf(mobile.arte, sizeof mobile.arte, "%s", c->arte[0] ? c->arte : c->poster);
    snprintf(mobile.texto, sizeof mobile.texto, "%s", c->sinopse);
    if (c->serie && c->t > 0 && c->e > 0)
      snprintf(mobile.linha, sizeof mobile.linha, i18n("T%dE%d · %s"), c->t, c->e, c->epNome);
    if (modalQual == ILHA_VIVO)
      snprintf(mobile.estado, sizeof mobile.estado, i18n("%d min restantes"), c->restanteMin < 1 ? 1 : c->restanteMin);
    else if (modalQual == ILHA_JUNTOS)
      snprintf(mobile.estado, sizeof mobile.estado, "%s", c->pessoa);
    else if (modalQual == ILHA_AMIGO)
      snprintf(mobile.estado, sizeof mobile.estado, i18n("%s · agora"), c->pessoa);
    else snprintf(mobile.estado, sizeof mobile.estado, "%s", c->quando);
    modalTelefone(m, &mobile, a, 1, 1);
    return;
  }
#endif
  if (modalResumo()) { if (a >= 0.01f) layoutModalResumo(m, a, 1); return; }
  float ax = m.x + MD_PAD, ay = m.y + MD_PAD;
  // Cartaz em pe (o amigo assistindo traz so o poster) numa moldura 2:3, como
  // no modal de aviso; antes ia centrado no 16:9 com sobra preta dos lados.
  float ladoW = arteLadoW(c->arte[0] ? c->arte : c->poster);
  float cx = ax + ladoW + 32.0f, cw = m.x + m.w - MD_PAD - cx;
  float extraSin = modalSinopseExtra();
  float y = ay, by = ay + MD_ARTE_H + extraSin + 24.0f, sy, cr, cg, cb;
  int i;
  if (a < 0.01f) return;
  ajustes_acento(&cr, &cg, &cb);
  if (modalAtividade && atvTemCarga && layout_tv_ativo()) { painelCargaTV(m, a); return; }
  if (modalAtividade && atvTemCarga) {
    // PAINEL COMPACTO da carga da Home: titulo + etapa a esquerda, o tempo
    // como contador ao vivo (m:ss) a direita, a barra fina dos add-ons e dois
    // chips (Fileiras, Falhas). Sem botao: Voltar, OK ou tocar fora fecham.
    const IlhaAtvCarga *k = &atvCarga;
    int naTv = layout_tv_ativo();
    float pad = naTv ? NV_SP_BLOCKS : MD_PAD;
    float iw = m.w - pad * 2, x0 = m.x + pad, y0 = m.y + pad;
    unsigned seg = k->ms / 1000u;
    char tm[24], num[32];
    TxtLinha title = txt_linha_corta(TXT_CALLOUT, atvTitulo, 246, 247, 252, 255, iw - 150.0f);
    TxtLinha stage = txt_linha_corta(TXT_CAPTION, k->etapa, 190, 194, 204, 255, iw - 150.0f);
    snprintf(tm, sizeof tm, "%u:%02u", seg / 60u, seg % 60u);
    TxtLinha tl = txt_linha(TXT_TITULO3, tm, 246, 247, 252, 255);
    txt_desenhar_alpha(title, x0, y0, a);
    txt_desenhar_alpha(stage, x0, y0 + (float)title.h + 6.0f, a);
    txt_desenhar_alpha(tl, x0 + iw - (float)tl.w, y0 + ((float)(title.h + stage.h) + 6.0f - (float)tl.h) * 0.5f, a);
    float by0 = y0 + (float)title.h + (float)stage.h + 46.0f;
    { // "Add-ons  4 / 6" ACIMA da barra (referencias sumw7/WrR8i do lote):
      // a linha de contagem fecha o cabecalho e a barra nasce embaixo dela.
      TxtLinha ad = txt_linha(TXT_CAPTION2, i18n("Add-ons"), 176, 180, 190, 255);
      snprintf(num, sizeof num, "%d / %d", k->prontos, k->total);
      TxtLinha nl = txt_linha(TXT_CAPTION2, num, 226, 228, 234, 255);
      float ly = by0 - 14.0f - (float)ad.h;
      txt_desenhar_alpha(ad, x0, ly, a);
      txt_desenhar_alpha(nl, x0 + iw - (float)nl.w, ly, a); }
    GfxRect tr = { x0, by0, iw, 8.0f };
    float alvoB = k->total > 0 ? (float)k->prontos / (float)k->total : 0.0f;
    int quieto = anim_politica_reduzida || ajustes_animacoes_reduzidas();
    if (!k->ativo) alvoB = 1.0f;
    if (alvoB > 1.0f) alvoB = 1.0f;
    atvBarraA = quieto ? alvoB : anim_mola(atvBarraA, alvoB, ilhaDtQuadro, NV_MOTION_VEIL_K);
    if (ajustes_vidro()) gfx_vidro_chip(tr, 0.5f, 0.55f, a);
    else gfx_cor(tr, 0.5f, 1.0f, 1.0f, 1.0f, 0.14f * a);
    { float fw = tr.w * atvBarraA;
      if (k->ativo && k->total <= 0) fw = tr.w * 0.18f;
      if (fw > 8.0f) gfx_cor((GfxRect){ tr.x, tr.y, fw, tr.h }, 0.5f, cr, cg, cb, a);
      // A luz que varre o trecho cheio: so enquanto carrega.
      if (k->ativo && !quieto && fw > 40.0f) {
        float ph = (float)(SDL_GetTicks() % 1400u) / 1400.0f, lw = 70.0f;
        float lx = tr.x - lw + (fw + lw) * ph, lx1 = lx + lw;
        if (lx < tr.x) lx = tr.x;
        if (lx1 > tr.x + fw) lx1 = tr.x + fw;
        if (lx1 - lx > 4.0f) gfx_cor((GfxRect){ lx, tr.y, lx1 - lx, tr.h }, 0.5f, 1.0f, 1.0f, 1.0f, 0.38f * a);
      } }
    by0 += 8.0f + (naTv ? NV_SP_BUTTONS : 26.0f);
    { // Chips do mockup: numero grande em cima, rotulo apagado embaixo —
      // Fileiras carregadas e Falhas (a falha entra no vermelho), como nas
      // referencias sumw7/WrR8i do lote.
      const char *rot[2] = { i18n("Fileiras"), i18n("Falhas") };
      int val[2] = { k->fileiras, k->falhas }, c2;
      float cw2 = (iw - NV_SP_ITEMS) * 0.5f, ch2 = naTv ? 76.0f : 60.0f;
      for (c2 = 0; c2 < 2; c2++) {
        GfxRect chip = { x0 + c2 * (cw2 + 16.0f), by0, cw2, ch2 };
        int ruim = c2 == 1 && val[c2] > 0;
        TxtLinha lb = txt_linha(TXT_CAPTION2, rot[c2], 176, 180, 190, 255);
        snprintf(num, sizeof num, "%d", val[c2]);
        TxtLinha vl = txt_linha(TXT_CALLOUT, num, ruim ? 255 : 246, ruim ? 90 : 247, ruim ? 82 : 252, 255);
        gfx_cor(chip, 0.5f, 1.0f, 1.0f, 1.0f, 0.08f * a);
        if (naTv) {
          txt_desenhar_alpha(vl, chip.x + 20.0f, chip.y + 12.0f, a);
          txt_desenhar_alpha(lb, chip.x + 20.0f, chip.y + ch2 - 10.0f - (float)lb.h, a * 0.85f);
        } else {
          txt_desenhar_alpha(lb, chip.x + 24.0f, chip.y + (ch2 - (float)lb.h) * 0.5f, a);
          txt_desenhar_alpha(vl, chip.x + chip.w - 24.0f - (float)vl.w, chip.y + (ch2 - (float)vl.h) * 0.5f, a);
        }
      } }
    if (a > 0.3f) {
      ponteiro_camada();
      ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, pontFora, 0, 0);
      ponteiro_alvo(m.x, m.y, m.w, m.h, NULL, naTv ? NULL : pontFora, 0, 0);
    }
    if (naTv) {
      const char *rot = rotuloBotao(0);
      float yBotao = m.y + m.h - pad - BOTAO_H_SECUNDARIO;
      plrui_botao(x0, yBotao, rot, NULL, modalFocoA[0], a);
      if (a > 0.3f)
        ponteiro_alvo(x0, yBotao, plrui_botao_largura(rot, NULL), BOTAO_H_SECUNDARIO, pontFoco, NULL, 0, 0);
    }
    return;
  }
  if (modalAtividade) {
    GfxRect box = {ax, ay, 120, 120};
    gfx_cor(box, 0.22f, GFX_TOK_RGB(NV_C_HOME21_C_24262B), a);
    TxtLinha mark = txt_linha(TXT_TITULO3, "…", 190, 200, 220, 255);
    txt_desenhar_alpha(mark, ax + (120 - mark.w) * 0.5f, ay + 30, a);
    float tx = ax + 152, width = m.w - MD_PAD * 2 - 152;
    TxtLinha title = txt_linha_corta(TXT_TITULO3, atvTitulo, 246, 247, 252, 255, width);
    txt_desenhar_alpha(title, tx, ay, a);
    txt_bloco_corta(TXT_CAPTION, atvDetalhes, 190, 194, 204,
                    tx, ay + title.h + 18, width, 32, a, 6);
    GfxRect button = { ax, by, botao_largura(rotuloBotao(0), NULL, 1), BOTAO_H_SECUNDARIO };
    plrui_botao(button.x, button.y, rotuloBotao(0), NULL, modalFocoA[0], a);
    if (a > 0.3f) {
      ponteiro_camada();
      ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, pontFora, 0, 0);
      ponteiro_alvo(m.x, m.y, m.w, m.h, NULL, NULL, 0, 0);
      ponteiro_alvo(button.x, button.y, button.w, button.h, NULL, pontFora, 0, 0);
    }
    return;
  }
  // F11-29 (P10): Ilha expandida minimizada na Home (lW4N7 / WffIm).
  // Cabecalho com ponto verde + relogio/avatar, mini-capa 16:9 com barra de
  // progresso, titulo/ep/estado, hairline e trio TpX3G 60 px sem dicas soltas.
  if (!modalAtividade && modalQual == ILHA_VIVO && layout_tv_ativo() && !telefoneui_ativo()) {
    float pad = 28.0f, x0 = m.x + pad, y0 = m.y + 28.0f, iw = m.w - 2.0f * pad;
    // Cabecalho: ponto verde + "Em segundo plano · volta sem recarregar" | 21:20 | A
    { float yc = y0 + 20.0f, hx = ilhaHoraAvatar(m.x + m.w - pad, yc, a);
      // A sessao ja solta (prazo, trailer, "Manter o video" desligado) recarrega:
      // o cartao nao promete o contrario.
      if (vivoRetida) gfx_cor((GfxRect){ x0, yc - 5.0f, 10.0f, 10.0f }, 0.5f, GFX_TOK_RGB(NV_C_STATUS_GREEN), a);
      { TxtLinha st = txt_linha_corta(TXT_PAPEL_CAPTION_STRONG,
                                      vivoRetida ? i18n("Em segundo plano · volta sem recarregar") : i18n("Continuar assistindo"),
                                      GFX_TOK_BYTES(NV_C_GLASS_FG), 255, hx - x0 - 32.0f);
        txt_desenhar_alpha(st, x0 + (vivoRetida ? 20.0f : 0.0f), yc - (float)st.h * 0.5f, a * GFX_TOK_A(NV_C_GLASS_FG_88)); }
    }
    y0 += 60.0f;
    // Mini-capa 16:9 (168x96) + barra de progresso na base + titulo/ep/estado
    { const char *arte = c->arte[0] ? c->arte : c->poster;
      GfxRect capa = vivoCapa(m);
      GLuint tex = arte[0] ? tex_obter_larg(arte, capa.w) : 0;
      float pr = anim_clamp(c->progresso, 0.0f, 1.0f);
      if (tex) {
        gfx_tex_aspect_atual = tex_aspecto(arte);
        gfx_rect(capa, tex, GFX_CARD, 0.0f, 0.0f, 0.0f, (float)NV_R_CARD / capa.h, 0, 0, 0, a);
        gfx_tex_aspect_atual = 0.0f;
      } else {
        gfx_cor(capa, (float)NV_R_CARD / capa.h, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, a);
      }
      { GfxRect tr = { capa.x + 8.0f, capa.y + capa.h - 12.0f, capa.w - 16.0f, 4.0f };
        gfx_cor(tr, 0.5f, GFX_TOK_RGB(NV_C_FLOW00_PROGRESS_TRACK), GFX_TOK_A(NV_C_FLOW00_PROGRESS_TRACK) * a);
        if (tr.w * pr > 4.0f)
          gfx_cor((GfxRect){ tr.x, tr.y, tr.w * pr, tr.h }, 0.5f, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), a); }
      { float tx = capa.x + capa.w + 20.0f, tw = m.x + m.w - pad - tx, ty = y0 + 1.0f;
        TxtLinha lt = txt_linha_corta(TXT_PAPEL_TITLE, c->titulo, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255, tw);
        txt_desenhar_alpha(lt, tx, ty + 16.0f - (float)lt.h * 0.5f, a);
        ty += 38.0f;
        if (c->serie && c->t > 0 && c->e > 0) {
          char ep[200];
          if (c->epNome[0]) snprintf(ep, sizeof ep, i18n("T%dE%d · %s"), c->t, c->e, c->epNome);
          else snprintf(ep, sizeof ep, i18n("T%dE%d"), c->t, c->e);
          TxtLinha le = txt_linha_corta(TXT_PAPEL_BODY_L, ep, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, tw);
          txt_desenhar_alpha(le, tx, ty + 14.5f - (float)le.h * 0.5f, a * GFX_TOK_A(NV_C_GLASS_FG_88));
          ty += 35.0f;
        }
        { char st[RELOGIO_FIM_MAX + 96];
          statusVivo(c, st, sizeof st);
          TxtLinha ls = txt_linha_corta(TXT_PAPEL_CAPTION, st, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, tw);
          txt_desenhar_alpha(ls, tx, ty + 10.5f - (float)ls.h * 0.5f, a * GFX_TOK_A(NV_C_GLASS_FG_66)); } } }
    y0 += 96.0f + 20.0f;
    gfx_cor((GfxRect){ x0, y0, iw, 1.0f }, 0.0f, GFX_TOK_RGB(NV_C_GLASS_DIVIDER), GFX_TOK_A(NV_C_GLASS_DIVIDER) * a);
    y0 += 21.0f;
    if (a > 0.3f) {
      ponteiro_camada();
      ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, pontFora, 0, 0);
      ponteiro_alvo(m.x, m.y, m.w, m.h, NULL, NULL, 0, 0);
    }
    // Trio TpX3G 60 px: Retomar (foco inicial) / Detalhes / Dispensar, sem dicas soltas.
    { int n = nBotoes();
      float natW[ILHA_MODAL_BOTOES] = {0}, outW[ILHA_MODAL_BOTOES] = {0};
      for (i = 0; i < n; i++) natW[i] = modal21_botao_largura(rotuloBotao(i), iconeBotao(i));
      modal21_botoes_dividir(iw, n, natW, outW);
      float bx = x0;
      for (i = 0; i < n; i++) {
        const char *rot = rotuloBotao(i), *ic = i == 0 ? "aj_play" : iconeBotao(i);
        GfxRect r = { bx, y0, outW[i], 60.0f };
        modal21_botao_f(r, rot, ic, focoModal(i),
                      (i == 0 && modalQual == ILHA_VIVO) ? MODAL21_BTN_FOCO_BRANCO : MODAL21_BTN_NORMAL,
                      a);
        if (focoModal(i) < 0.998f)
          gfx_anel(r, 0.5f, 1.0f, GFX_TOK_RGB(NV_C_GLASS_DIVIDER), GFX_TOK_A(NV_C_GLASS_DIVIDER) * a * (1.0f - focoModal(i)));
        if (a > 0.3f) ponteiro_alvo(r.x, r.y, r.w, r.h, pontFoco, pontAtivar, i, 0);
        bx += outW[i] + MODAL21_BOTAO_GAP;
      } }
    return;
  }
  if (layout_tv_ativo() && !telefoneui_ativo()) {
    char linha[240] = "", estado[120] = "";
    PilulaCrescida p = { .arte = c->arte[0] ? c->arte : c->poster, .logo = c->logo, .titulo = c->titulo,
                         .linha = linha, .texto = c->sinopse, .estado = estado, .salvos = modalTemSalvos() };
    if (modalQual == ILHA_JUNTOS) snprintf(linha, sizeof linha, "%s", c->pessoa);
    else if (modalQual == ILHA_AMIGO) snprintf(linha, sizeof linha, i18n("%s · agora"), c->pessoa);
    else {
      if (c->serie && c->t > 0 && c->e > 0) {
        if (c->epNome[0]) snprintf(linha, sizeof linha, i18n("T%dE%d · %s"), c->t, c->e, c->epNome);
        else snprintf(linha, sizeof linha, i18n("T%dE%d"), c->t, c->e);
      }
      snprintf(estado, sizeof estado, "%s%s%s", i18n("Episódio novo"), c->quando[0] ? " · " : "", c->quando);
      p.ponto = 1;
    }
    layoutPilulaCrescida(m, &p, a, 1);
    return;
  }
  // A arte: o still do episodio quando ha, senao o fundo do titulo, senao o cartaz.
  { const char *arte = c->arte[0] ? c->arte : c->poster;
    GfxRect ra = { ax, ay, ladoW, MD_ARTE_H };
    GLuint tex = arte[0] ? tex_obter_larg(arte, MD_ARTE_W) : 0;
    if (tex) {
      gfx_tex_aspect_atual = tex_aspecto(arte);
      gfx_rect(ra, tex, GFX_CARD, 0.0f, 0.0f, 0.0f, 18.0f / MD_ARTE_H, 0, 0, 0, a);
      gfx_tex_aspect_atual = 0.0f;
    } else gfx_cor(ra, 18.0f / MD_ARTE_H, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, a); }
  // Logo do titulo (como a pagina do titulo), ou o nome.
  { GLuint lt = c->logo[0] ? tex_obter_larg_qualquer(c->logo, MD_LOGO_W) : 0;
    float asp = lt ? tex_aspecto(c->logo) : 0.0f;
    if (lt && asp > 0.0f) {
      float h = MD_LOGO_H, w = h * asp;
      GfxModo md = tex_marca_escura(c->logo) ? GFX_MARCA : GFX_TEXTO;
      if (w > MD_LOGO_W) { w = MD_LOGO_W; h = w / asp; }
      gfx_tex_aspect_atual = 0.0f;
      gfx_rect((GfxRect){ cx, y + MD_LOGO_H - h, w, h }, lt, md, 0, 0, 0, 0.0f, 1, 1, 1, a);
      y += MD_LOGO_H;
    } else {
      // Titulo longo sem logo quebra em ate duas linhas (mockup DAK98), em
      // vez de virar reticencias na primeira.
      TxtLinha t = txt_linha(TXT_TITULO3, c->titulo, 246, 247, 252, 255);
      if ((float)t.w <= cw) {
        txt_desenhar_alpha(t, cx, y, a);
        y += (float)t.h;
      } else {
        y += txt_bloco_corta(TXT_TITULO3, c->titulo, 246, 247, 252, cx, y, cw, (float)t.h * 1.02f, a, 2);
      }
    } }
  y += 14.0f;
  if (c->serie && c->t > 0 && c->e > 0) {
    char b[200];
    TxtLinha t;
    if (c->epNome[0]) snprintf(b, sizeof b, i18n("T%dE%d · %s"), c->t, c->e, c->epNome);
    else snprintf(b, sizeof b, i18n("T%dE%d"), c->t, c->e);
    t = txt_linha_corta(TXT_CALLOUT, b, 226, 228, 234, 255, cw);
    txt_desenhar_alpha(t, cx, y, a);
    y += (float)t.h + 10.0f;
  }
  // A linha de estado fica na base da arte; a sinopse usa o que sobra entre.
  { char b[120];
    TxtLinha t;
    if (modalQual == ILHA_VIVO) {
      int mi = c->restanteMin < 1 ? 1 : c->restanteMin;
      snprintf(b, sizeof b, i18n("%d min restantes"), mi);
    } else if (modalQual == ILHA_JUNTOS) snprintf(b, sizeof b, "%s", c->pessoa);
    else if (modalQual == ILHA_AMIGO) snprintf(b, sizeof b, i18n("%s · agora"), c->pessoa);
    else if (c->quando[0]) snprintf(b, sizeof b, "%s · %s", i18n("Episódio novo"), c->quando);
    else snprintf(b, sizeof b, "%s", i18n("Episódio novo"));
    t = txt_linha(TXT_CAPTION, b, 200, 204, 212, 255);
    sy = ay + MD_ARTE_H + extraSin - (float)t.h;
    if (modalQual == ILHA_JUNTOS) {
      txt_desenhar_alpha(t, cx, sy, a);
    } else if (modalQual == ILHA_ESTREIA || modalQual == ILHA_AMIGO) {
      // O ponto: acento no episodio novo, vermelho de "agora" no amigo.
      if (modalQual == ILHA_AMIGO) gfx_cor((GfxRect){ cx, sy + (float)t.h * 0.5f - 5.0f, 10.0f, 10.0f }, 0.5f, GFX_TOK_RGB(NV_C_V3_ERRO), a);
      else gfx_cor((GfxRect){ cx, sy + (float)t.h * 0.5f - 5.0f, 10.0f, 10.0f }, 0.5f, cr, cg, cb, a);
      txt_desenhar_alpha(t, cx + 20.0f, sy, a);
    } else {
      // O trilho de 220 primeiro e o tempo depois (mockup do player, 03/10).
      float pr = c->progresso < 0.0f ? 0.0f : c->progresso > 1.0f ? 1.0f : c->progresso;
      GfxRect tr = { cx, sy + (float)t.h * 0.5f - 2.0f, 220.0f, 4.0f };
      if (ajustes_vidro()) gfx_vidro_chip(tr, 0.5f, 0.55f, a);
      else gfx_cor(tr, 0.5f, 1.0f, 1.0f, 1.0f, 0.16f * a);
      if (tr.w * pr > 4.0f) gfx_cor((GfxRect){ tr.x, tr.y, tr.w * pr, 4.0f }, 0.5f, cr, cg, cb, a);
      txt_desenhar_alpha(t, cx + 220.0f + 14.0f, sy, a);
    } }
  if (c->sinopse[0]) {
    int linhas = (int)((sy - 12.0f - y) / 30.0f);
    if (linhas > 3) linhas = 3;
    if (linhas >= 1)
      sinopse_bloco_corta(TXT_CAPTION, c->sinopse, 176, 180, 190, cx, y, cw, 30.0f, a, linhas);
  }
  // Botoes. O ponteiro: o fundo inteiro fecha, o modal absorve, cada botao foca.
  if (a > 0.3f) {
    ponteiro_camada();
    ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, pontFora, 0, 0);
    ponteiro_alvo(m.x, m.y, m.w, m.h, NULL, NULL, 0, 0);
  }
  { float x = ax;
    for (i = 0; i < nBotoes(); i++) {
      const char *rot = rotuloBotao(i), *ic = iconeBotao(i);
      float w = plrui_botao_largura(rot, ic);
      GfxRect r = { x, by, w, BOTAO_H_SECUNDARIO };
      // O BOTAO DE ILHA do Glass UI (plrui_botao): repouso branco 8% (solido
      // #24262C), foco cheio no acento com a luz, sem aro.
      plrui_botao(x, by + (BOTAO_H_SECUNDARIO - 60.0f) * 0.5f, rot, ic, modalFocoA[i], a);
      if (a > 0.3f) ponteiro_alvo(r.x, r.y, r.w, r.h, pontFoco, NULL, i, 0);
      x += w + BOTAO_GAP;
    } }
  // "Salvos ›" na ponta: o lado para onde a seta leva. So nos modais que o
  // tem (modalTemSalvos): o JUNTOS e um botao so, sem saida para o painel.
  if (modalTemSalvos()) {
    TxtLinha t = txt_linha(TXT_CAPTION2, i18n("Salvos"), 176, 180, 190, 255);
    TxtLinha v = txt_linha(TXT_CALLOUT, "›", 176, 180, 190, 255);
    float xr = m.x + m.w - MD_PAD, yc = by + BOTAO_H_SECUNDARIO * 0.5f;
    float x0 = xr - (float)v.w - 8.0f - (float)t.w;
    txt_desenhar_alpha(t, x0, yc - (float)t.h * 0.5f, a * 0.9f);
    txt_desenhar_alpha(v, xr - (float)v.w, yc - (float)v.h * 0.5f - 2.0f, a * 0.9f);
    if (a > 0.3f) ponteiro_alvo(x0 - 10.0f, by, xr - x0 + 20.0f, BOTAO_H_SECUNDARIO, NULL, pontSalvos, 0, 0); }
}

// --- minimizar na ilha ----------------------------------------------------------
// Pedido do dono (02/10): "quando sair do filme, minimizasse para a ilha do
// relogio e voltasse para a home". O plano de video e hardware e nao se le de
// volta (LG), entao a transicao usa a arte do modal (still do
// episodio ou fundo do titulo): nasce em tela cheia e encolhe numa mola de 560 ms (ilha_voo.h)
// ate o retangulo exato da mini capa da pilula, onde troca para o
// cartaz que a capa mostra. A home aparece por tras com o veu preto apagando.
//
// CUSTO: a arte (1 quad), o cartaz no fim (1 quad, so no cruzamento), uma
// sombra do tamanho dela e o veu em ate 4 faixas AO REDOR da arte — nunca por
// baixo dela, entao em pixel nao ha uma tela cheia a mais sobre a home.
int ilha_minimizar(const char *fundoReserva) {
  const IlhaCartao *c = &cartoes[ILHA_VIVO];
  // relogioQuer ainda e o do ultimo quadro desenhado (o da pagina, antes do
  // player): quem vale e o do proximo, conferido em ilha_desenhar.
  if (!temCartao[ILHA_VIVO] || !ajustes_relogio_ligado()) return 0;
  altBase = SDL_GetTicks();
  cartaoCiclo = ILHA_VIVO; cartaoMudouEm = altBase;
  snprintf(vooArte, sizeof vooArte, "%s", c->arte[0] ? c->arte : fundoReserva ? fundoReserva : "");
  // A arte do episodio pode nunca ter sido decodificada nesta sessao (serie
  // aberta pelo Continuar): o fundo do titulo, que a pagina acabou de mostrar.
  if (vooArte[0] && !tex_obter_larg_qualquer(vooArte, 960.0f) && fundoReserva && fundoReserva[0])
    snprintf(vooArte, sizeof vooArte, "%s", fundoReserva);
  if (anim_politica_reduzida || ajustes_animacoes_reduzidas()) {
    voo = vooDissolve = 0; vooFade = 1; vooFadeDesde = 0; vooFadePedido = altBase;
    return 1;
  }
  snprintf(vooCapa, sizeof vooCapa, "%s", c->poster);
  vooDissolve = 0;
  // vooDesde = 0: o relogio do voo comeca no primeiro quadro DESENHADO. O
  // ultimo quadro da ilha foi antes do player, e um dt de minutos daria o
  // primeiro passo inteiro de uma vez.
  voo = 1; vooFade = 0; vooT = 0.0f; vooDesde = 0; vooAlvoOk = 0; pousouEm = 0;
  printf("[ilha] minimizar: %s -> mini capa\n", c->imdb);
  return 1;
}

int ilha_minimizando(void) { return voo; }

void ilha_minimizar_dissolver(int sim) {
  if (voo || vooFade) vooDissolve = sim ? 1 : 0;
  if (voo && sim) printf("[ilha] minimizar: dissolve a partir do video parado\n");
}

static void vooFim(const char *por, Uint32 agora) {
  if (!voo) return;
  voo = 0;
  altBase = agora;
  cartaoCiclo = ILHA_VIVO; cartaoMudouEm = agora;
  pousouEm = strcmp(por, "pousou") ? 0 : agora ? agora : 1;
  printf("[ilha] minimizar: fim (%s, %u ms)\n", por, vooDesde ? (unsigned)(agora - vooDesde) : 0u);
}

static float suave01(float a, float b, float x) {
  float t = (x - a) / (b - a);
  t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
  return t * t * (3.0f - 2.0f * t);
}

// O retangulo do quadro no instante t: tamanho e centro na MESMA fracao, em
// linha reta. A curva acelera e desacelera sem atravessar o destino: tamanho
// e centro chegam juntos, sem um cartaz grande sobre o texto da pilula.
static GfxRect vooRect(GfxRect alvo, float t, float *f) {
  return ilha_voo_rect(alvo, t, NV_TELA_W, NV_TELA_H, f);
}

// Veu: o preto do player apagando, so ao redor da arte.
static void vooVeu(GfxRect q, float a) {
  float W0 = (float)NV_TELA_W, H0 = (float)NV_TELA_H;
  float x0 = q.x < 0.0f ? 0.0f : q.x, x1 = q.x + q.w > W0 ? W0 : q.x + q.w;
  float y0 = q.y < 0.0f ? 0.0f : q.y, y1 = q.y + q.h > H0 ? H0 : q.y + q.h;
  if (a < 0.01f) return;
  if (y0 > 0.0f) gfx_cor((GfxRect){ 0, 0, W0, y0 }, 0.0f, 0, 0, 0, a);
  if (y1 < H0)   gfx_cor((GfxRect){ 0, y1, W0, H0 - y1 }, 0.0f, 0, 0, 0, a);
  if (x0 > 0.0f) gfx_cor((GfxRect){ 0, y0, x0, y1 - y0 }, 0.0f, 0, 0, 0, a);
  if (x1 < W0)   gfx_cor((GfxRect){ x1, y0, W0 - x1, y1 - y0 }, 0.0f, 0, 0, 0, a);
}

// COVER FORCADO: o retangulo passa de 16:9 para a proporcao da capa no fim,
// e o GFX_CARD trocava cover por contain (com faixas cinza) assim que a
// moldura fugia 25% da arte (issue #89) — no meio do voo a imagem pulava para
// uma tarja. Aqui ela recorta sempre; nunca estica nem ganha faixa.
static void vooTexEm(GLuint tex, float asp, GfxRect q, float raio, float a) {
  float antes = gfx_card_forcar_cover_atual;
  gfx_tex_aspect_atual = asp;
  gfx_card_forcar_cover_atual = 1.0f;
  gfx_rect(q, tex, GFX_CARD, 0.0f, 0.0f, 0.0f, raio, 0, 0, 0, a);
  gfx_card_forcar_cover_atual = antes;
  gfx_tex_aspect_atual = 0.0f;
}
static void vooArteEm(const char *url, GfxRect q, float raio, float a) {
  GLuint tex = url[0] ? tex_obter_larg_qualquer(url, 960.0f) : 0;
  if (a < 0.01f) return;
  if (tex) vooTexEm(tex, tex_aspecto(url), q, raio, a);
  else gfx_cor(q, raio, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, a);
}

// fase 0 = o veu (vai por baixo da pilula), 1 = o quadro (por cima dela).
static void desenharVoo(GfxRect pilulaFinal, int fase) {
  GfxRect q;
  float f, t = vooT, raioPx, cruza;
  if (!vooAlvoOk) {
    vooAlvo = capaNaPilula(&cartoes[ILHA_VIVO], pilulaFinal);
    vooAlvoOk = 1;
  }
  q = vooRect(vooAlvo, t, &f);
  // Veu: no primeiro quadro e o preto exato em volta do video (a tarja do
  // player); escurece a home de leve e se desfaz antes do pouso.
  if (fase == 0) { float v = 1.0f - suave01(0.0f, 0.7f, t); vooVeu(q, v * v); return; }
  // Canto: reto no primeiro quadro (igual ao player), arredonda cedo e
  // assenta no da capa (6 px), em pixels e nunca acima de meia altura.
  raioPx = 6.0f * f + 30.0f * suave01(0.0f, 0.25f, f) * (1.0f - f);
  if (raioPx > q.h * 0.5f) raioPx = q.h * 0.5f;
  if (f > 0.02f)
    gfx_rect((GfxRect){ q.x - 18.0f, q.y - 8.0f, q.w + 36.0f, q.h + 40.0f }, 0, GFX_SOMBRA,
             1.0f, 0, 0, 0.5f, 0, 0, 0, 0.40f * suave01(0.0f, 0.3f, f));
  // O cartaz entra enquanto o quadro assume a forma da capa: no pouso ja e ele.
  cruza = vooCapa[0] ? suave01(0.72f, 0.98f, t) : 0.0f;
  if (cruza < 0.99f) vooArteEm(vooArte, q, raioPx / q.h, 1.0f);
  if (cruza > 0.0f) vooArteEm(vooCapa, q, raioPx / q.h, cruza);
  // Por ultimo: tudo o que ja esta no quadro (home, veu, arte) entra em
  // fracao `d`, e o resto e o video parado no plano de baixo.
  if (vooDissolve && vooDesde) {
    float d = (float)(SDL_GetTicks() - vooDesde) / (float)VOO_DISSOLVE_MS;
    if (d >= 1.0f) vooDissolve = 0;
    else gfx_dissolver_tela(d * d * (3.0f - 2.0f * d));
  }
}

// O fade do reduzido. Com o video parado no plano de baixo (Android) o quadro
// inteiro entra por alfa; sem ele, a arte que abriria o voo (ou o preto)
// se apaga sobre a Home, com a pilula ja por cima. fase como em desenharVoo.
static void desenharVooFade(int fase, Uint32 agora) {
  float d;
  if (!vooFade) return;
  // Ilha coberta na saida: o pedido velho nao vira um piscar preto depois.
  if (!vooFadeDesde && SDL_GetTicks() - vooFadePedido > 500u) { vooFade = vooDissolve = 0; return; }
  if (!vooFadeDesde) vooFadeDesde = agora ? agora : 1;
  d = (float)(agora - vooFadeDesde) / (float)NV_MOTION_FADE_REDUCED_MS;
  if (d >= 1.0f) { vooFade = vooDissolve = 0; return; }
  if (fase == 0 && !vooDissolve) {
    GfxRect t = { 0, 0, NV_TELA_W, NV_TELA_H };
    if (vooArte[0] && tex_obter_larg_qualquer(vooArte, 960.0f)) vooArteEm(vooArte, t, 0.0f, 1.0f - d);
    else gfx_cor(t, 0.0f, 0, 0, 0, 1.0f - d);
  }
  else if (fase == 1 && vooDissolve) gfx_dissolver_tela(d);
}

static void vooPasso(Uint32 agora) {
  if (!voo) return;
  if (!vooDesde) { vooDesde = agora ? agora : 1; return; }
  vooT = ilha_voo_fracao(agora - vooDesde);
  if (vooT >= 1.0f) vooFim("pousou", agora);
}

// A capa de ilha_salvar em voo ate o icone do aviso. O relogio do voo comeca
// no primeiro quadro DESENHADO com o aviso na pilula (como o minimizar), e a
// capa se dissolve no icone nos ultimos 30% enquanto ele aparece por baixo.
static void salvarVoo(Uint32 agora, float x, float y, int dir) {
  LinhasAviso L;
  float cw, pw, f, raioPx;
  GfxRect pf, alvo, q;
  if (svooQuer && mostra == M_AVISO && !strcmp(mostraA.chave, SALVAR_CHAVE)) {
    svooQuer = 0; svoo = 1; svooT = 0.0f; svooDesde = 0; svooIconeA = 0.0f;
  }
  if (!svoo) { svooIconeA = 1.0f; return; }
  if (mostra != M_AVISO || strcmp(mostraA.chave, SALVAR_CHAVE)) { svoo = 0; svooIconeA = 1.0f; return; }
  if (!svooDesde) svooDesde = agora ? agora : 1;
  svooT = ilha_voo_fracao(agora - svooDesde);
  cw = larguraAviso(&mostraA, esperando(), &L);
  pw = PAD_E + PAD_D + cw;
  pf = (GfxRect){ dir ? x - pw : x, y, pw, layout_tv_ativo() ? pilH() : NV_ILHA_H_ABERTA };
  alvo = (GfxRect){ pf.x + (pf.w - cw) * 0.5f, pf.y + pf.h * 0.5f - ICONE * 0.5f, ICONE, ICONE };
  if (layout_tv_ativo() && mostraA.capa[0])
    alvo = (GfxRect){ alvo.x + avisoPadE(&mostraA) - PAD_E, pf.y + (pf.h - MINI_H) * 0.5f, MINI_W, MINI_H };
  q = ilha_voo_rect_de(svooDe, svooDe.w / svooDe.h, alvo, svooT, &f);
  // Com a capa ja no lugar do icone (TV) ela pousa inteira; so o fim se funde.
  svooIconeA = suave01(layout_tv_ativo() && mostraA.capa[0] ? 0.92f : 0.70f, 1.0f, svooT);
  raioPx = 12.0f + (ICONE * 0.25f - 12.0f) * f;
  if (svooT < 1.0f) {
    // qjN8q: a capa sai reta, inclina no meio do caminho e pousa reta.
    if (layout_tv_ativo()) gfx_girar(0.14f * sinf(3.1415927f * svooT), q.x + q.w * 0.5f, q.y + q.h * 0.5f);
    // Sombra caida curta, para a capa se descolar da tela de baixo.
    gfx_rect((GfxRect){ q.x - 10.0f, q.y - 2.0f, q.w + 20.0f, q.h + 22.0f }, 0, GFX_SOMBRA,
             1.0f, 0, 0, 0.5f, 0, 0, 0, 0.30f * (1.0f - svooIconeA));
    vooArteEm(svooPoster, q, raioPx / (q.h > 1.0f ? q.h : 1.0f), 1.0f - svooIconeA);
    if (layout_tv_ativo()) gfx_sem_girar();
  }
  if (svooT >= 1.0f) { svoo = 0; svooIconeA = 1.0f; pousouEm = agora ? agora : 1; }
}

void ilha_material_solido(GfxRect r, float raio, float expansao, float a) {
  const unsigned pilula = NV_C_ISLAND_SOLID_FILL;
  const unsigned modal = NV_C_GLASS_SOLID;
  float t = anim_clamp(expansao, 0.0f, 1.0f), repouso = 1.0f - t;
  gfx_cor(r, raio, GFX_TOK_R(pilula) * repouso + GFX_TOK_R(modal) * t,
          GFX_TOK_G(pilula) * repouso + GFX_TOK_G(modal) * t,
          GFX_TOK_B(pilula) * repouso + GFX_TOK_B(modal) * t,
          (GFX_TOK_A(pilula) * repouso + GFX_TOK_A(modal) * t) * a);
  gfx_anel(r, raio, (NV_BORDER_FLOW00_HAIRLINE + NV_BORDER_FLOW00_FIELD) * 0.5f,
           GFX_TOK_RGB(NV_C_ISLAND_SOLID_STROKE), GFX_TOK_A(NV_C_ISLAND_SOLID_STROKE) * repouso * a);
}

static void ilha_desenharCorpo_(Uint32 agora);
// Camada ampliada (escala.h): o corpo desenha na tela virtual.
void ilha_corpo(float w, float h, IlhaCorpo corpo, void *u) {
  corpoPed = 1; corpoW = w; corpoH = h; corpoFn = corpo; corpoU = u; corpoSemSombra = 0;
  if (modalAberto) ilha_modal_fechar(1);
}
float ilha_corpo_t(void) { return corpoT; }
GfxRect ilha_corpo_rect(void) { return corpoR; }
void ilha_corpo_sem_sombra(void) { corpoSemSombra = 1; }

// O RELOGIO EM REPOUSO medido sem mexer no estado da ilha (Fluxo 04, Ask
// Sense -> pilula): a ancora atual, PAD_E + conteudo + PAD_D, pilH(). E o
// destino do recolhimento da Dock e a caixa da escuta compacta.
GfxRect ilha_relogio_repouso(void) {
  TxtLinha t1, t2;
  float w = PAD_E + PAD_D + larguraConteudo(M_RELOGIO, &t1, &t2);
  float h = relogioMed().h;
  if (!ancDef) return (GfxRect){ NV_TELA_W - pilMargemD() - w, pilTopo(), w, h };
  return (GfxRect){ ancDir ? ancX - w : ancX, ancY, w, h };
}

// A hora da pilula em repouso, no lugar exato dela: com o corpo aberto e a
// pilula mostrando outra coisa (aviso, cartao), e ela que fica no cabecalho.
static void horaNoLugar(float x, int dir, float y, float a) {
  TxtLinha t1, t2;
  float w = PAD_E + PAD_D + larguraConteudo(M_RELOGIO, &t1, &t2);
  GfxRect r = { dir ? x - w : x, y, w, pilH() };
  if (a < 0.01f) return;
  r.h = relogioMed().h;
  txt_desenhar_alpha(t1, r.x + relogioMed().padE + sensePreW + (horaVaga((float)t1.w) - (float)t1.w) * 0.5f, r.y + (r.h - (float)t1.h) * 0.5f, a);
}

void ilha_desenhar(Uint32 agora) {
  float grupo = gfx_opacidade_grupo;
  ESCALA_INI();
  ilha_desenharCorpo_(agora);
  ESCALA_FIM();
  gfx_opacidade_grupo = grupo;
}
static void ilha_desenharCorpo_(Uint32 agora) {
  float dt = ultQuadro ? (float)(agora - ultQuadro) / 1000.0f : 1.0f / 60.0f;
  int alvo, vis, dir, trocando = 0;
  int reduz = layout_tv_ativo() && (anim_politica_reduzida || ajustes_animacoes_reduzidas());
  float alvoW, alvoH, x, y, alfaModal = 0.0f, alfaCorpo = 0.0f;
  TxtLinha t1, t2;
  GfxRect vooPf;
  Uint32 antes = ultQuadro;
  ultQuadro = agora;
  if (dt > 0.1f) dt = 0.1f;
  ilhaDtQuadro = anim_dt_quadro > 0.0f ? (anim_dt_quadro > 0.1f ? 0.1f : anim_dt_quadro) : dt;

  // Aviso vencido sai; o prazo so comeca a contar quando ele aparece.
  vezNaTela(agora, antes);
  if (temCur && curAte && !coberta && (Sint32)(agora - curAte) >= 0) { proximo(); vezNaTela(agora, antes); }
  // Aviso que pediu `abrir`: a pilula cresce ate o modal no primeiro quadro.
  if (!layout_tv_ativo() && temCur && cur.abrir && curAte) { cur.abrir = 0; abrirDoAviso(); }
  if ((!relogioQuer && okPilula.alvo != OK_AVISO) ||
      (okPilula.alvo != OK_AVISO && okPilula.alvo != OK_ATIVIDADE && atividadeViva(agora)))
    ilha_ok_cancelar();
  atualizarHora();

  cartaoVez = cartaoDaVez(agora);
  // EM VOO o cartao e o da sessao que acabou de sair; se ela sumiu, a pilula
  // saiu da tela ou o modal abriu por cima, o voo acaba seco.
  if (reduz) { svooQuer = svoo = 0; svooIconeA = 1.0f; }
  if (voo) {
    if (reduz) vooFim("reduzido", agora);
    else if (layout_tv_ativo() && (coberta || (temCur && cur.prior == ILHA_P1))) vooFim("coberto", agora);
    else if (!temCartao[ILHA_VIVO]) vooFim("cartao", agora);
    else if (!relogioQuer && vooDesde && agora - vooDesde > 200u) vooFim("relogio", agora);
    else if (modalAberto) vooFim("modal", agora);
    else cartaoVez = ILHA_VIVO;
  }
  // O MODAL DE CARTAO SO EXISTE COM O RELOGIO NA TELA. Saiu dela (o detalhe
  // abriu pelo "Retomar", outra camada entrou): some seco, sem recolher por
  // cima dela. O de AVISO nao depende do relogio — o aviso que o abriu aparece
  // em qualquer tela fora do player, e o modal dele tambem.
  if (perguntaDiario()) passoPergunta(agora - antes, reduz);
  else if (modalAviso && modalAberto && modalM.prazoMs > 0 && SDL_GetTicks() - modalDesde >= modalM.prazoMs) {
    ilha_modal_fechar(0);
  }
#ifdef NV_PLAYER_DEBUG
  testePasso();
#endif
  if (!relogioQuer && !modalAviso && (modalAberto || modalT > 0.0f)) ilha_modal_fechar(1);
  if (modalAviso && modalAberto && !modalAvisoMedido) {
    // Linha que o orcamento de texto do quadro recusou mede 0: mede de novo
    // no quadro seguinte, senao o modal nasceria curto para sempre.
    int antes = txt_pendentes;
    {
      float mwMed = modalLista() ? MODAL21_FOLHA_W : (!telefoneui_ativo() && layout_tv_ativo() && modalM.cabecalho != 2 && !avisoFormaIlha())
        ? MODAL21_PERGUNTA_W
        : telefoneui_largura(modalM.cabecalho ? larguraModalAviso() : MD_W, NV_TELA_W, 40);
      modalAvisoH = layoutModalAviso((GfxRect){ 0, 0, mwMed, MD_H }, 0.0f, 0);
    }
    modalAvisoMedido = txt_pendentes == antes;
  }
  alvo = temCur ? M_AVISO : atividadeViva(agora) ? M_ATIVIDADE
       : (relogioQuer && cartaoVez >= 0) ? M_CARTAO : M_RELOGIO;
  // O CORPO (ilha_corpo): a mola do modal; efeitos leves sem repique e mais
  // curta, minimos direto ao alvo.
  { int quer = corpoPed;
    float alvoC = quer ? 1.0f : 0.0f;
    corpoPed = 0;
    if (anim_politica_reduzida || ajustes_animacoes_reduzidas() || gfx_efeitos_minimos()) { corpoT = alvoC; corpoV = 0.0f; }
    else if (gfx_efeitos_leves()) corpoT = molaIlhaWZ(&corpoV, corpoT, alvoC, dt, MODAL_MOLA_W * 1.5f, 1.0f);
    else corpoT = molaIlhaWZ(&corpoV, corpoT, alvoC, dt, MODAL_MOLA_W, MODAL_MOLA_Z);
    if (!quer && corpoT < 0.01f) { corpoT = 0.0f; corpoV = 0.0f; }
    // O TAMANHO PEDIDO MUDA com o painel aberto (botao posto ou tirado, a
    // edicao): anda na mola da pilula em vez de saltar. Nascendo, ja e o alvo.
    if (corpoT <= 0.0f || corpoWa <= 0.0f || anim_politica_reduzida || ajustes_animacoes_reduzidas() || gfx_efeitos_minimos()) {
      corpoWa = corpoW; corpoHa = corpoH; corpoVw = corpoVh = 0.0f;
    } else {
      corpoWa = molaIlha(&corpoVw, corpoWa, corpoW, dt);
      corpoHa = molaIlha(&corpoVh, corpoHa, corpoH, dt);
    } }
  vis = alvo != M_RELOGIO || relogioQuer || central_segurar_progresso(agora) > 0.0f ||
        (senseui_ilha_estado && senseui_ilha_estado(NULL, 0)) ||
        (modalAviso && (modalAberto || modalT > 0.01f)) || corpoT > 0.0f;
  // O MEDIDOR so ocupa a ilha LIVRE: com aviso, atividade, modal, voo ou o
  // TRAILER tocando (destaque da home, pagina do titulo — dono no S18, 2.0.6)
  // ele sai (o pouso e os avisos nunca esperam por ele) e volta depois.
  { int ds = desempenho_forma(), livre = !modalAberto && modalT <= 0.0f && !voo && !trailer_tocando();
    dsVez = alvo == M_RELOGIO && livre ? ds : DS_DESLIGADO;
    dsCartao = alvo == M_CARTAO && livre && ds != DS_DESLIGADO; }
  // O que esta desenhado so troca quando o conteudo velho ja apagou (80 ms). O
  // novo entra em 160 ms JUNTO com a pilula que muda de forma, na escala dela:
  // esperar a largura assentar deixava a pilula vazia por ~180 ms.
  if (mostra < 0) { mostra = alvo; conteudoA = 0.0f; dsMostra = dsVez; }
  { static const char *const CH_DS[4] = { "", "ds1", "ds2", "ds3" };
    const char *ch = alvo == M_AVISO ? cur.chave : alvo == M_CARTAO ? cartoes[cartaoVez].chave : CH_DS[dsVez & 3];
    trocando = mostra != alvo || strcmp(mostraChave, ch);
    // EM VOO a pilula ja esta aberta com o cartao esperando o quadro (mockup
    // do player, "saida-voo"): a troca de conteudo nao espera o fade.
    if (trocando && voo && alvo == M_CARTAO) {
      mostra = alvo; conteudoA = 1.0f; trocando = 0; entrando = 0;
      snprintf(mostraChave, sizeof mostraChave, "%s", ch);
      mostraC = cartoes[cartaoVez]; mostraQual = cartaoVez;
    }
    // No reduzido o conteudo velho apaga em 48 ms, com a pilula parada, e o novo
    // acende nos 72 que faltam: trocar os dois num quadro deixava a pilula vazia.
    if (reduz && (!reduziu || A < 0.05f) && (trocando || !reduziu)) {
      mostra = alvo; conteudoDesde = agora; dsMostra = dsVez; trocando = 0;
      snprintf(mostraChave, sizeof mostraChave, "%s", ch);
    }
    if (trocando) {
      conteudoA -= reduz ? dt * 1000.0f / (NV_MOTION_FADE_REDUCED_MS * 0.4f) : dt / CONTEUDO_SAI_S;
      if (conteudoA < 0.02f) {
        mostra = alvo; conteudoA = 0.0f; dsMostra = dsVez; trocando = 0; entrando = reduz ? 0 : 2;
        conteudoDesde = agora - (Uint32)(dt * 1000.0f);   // ja acende neste quadro
        snprintf(mostraChave, sizeof mostraChave, "%s", ch);
        if (alvo == M_CARTAO) { mostraC = cartoes[cartaoVez]; mostraQual = cartaoVez; }
        if (alvo == M_AVISO) mostraA = cur;
      }
    } else if (alvo == M_CARTAO) { mostraC = cartoes[cartaoVez]; mostraQual = cartaoVez; }
    else if (alvo == M_AVISO) mostraA = cur;                       // texto trocado no lugar
  }

  alvoH = alvo == M_RELOGIO ? (clockSettings && !layout_tv_ativo() ? 56 : relogioMed().h) : NV_ILHA_H_ABERTA;
  // Na TV tudo o que cabe numa linha (hora, aviso, cartao, atividade, Sense) tem a
  // altura da capsula: ela so muda de largura (dono, 25/12/2026).
  if (layout_tv_ativo()) alvoH = pilH();
  else if (alvo == M_RELOGIO && senseEst && senseEst != 4) alvoH = NV_ILHA_H_ABERTA;
  if (alvo == M_AVISO && avisoV2(&cur)) alvoH = V2_AV_H;
  if (alvo == M_ATIVIDADE && atvV2 && !(layout_tv_ativo() && !atvIcone[0])) alvoH = V2_ATV_H;
  if (alvo == M_CARTAO) { LinhasCartao L; alvoW = PAD_E + PAD_D + larguraCartao(&cartoes[cartaoVez], cartaoVez, &L); }
  else if (alvo == M_AVISO) { LinhasAviso L; alvoW = PAD_E + PAD_D + larguraAviso(&cur, esperando(), &L); }
  else alvoW = PAD_E + PAD_D + larguraConteudo(alvo, &t1, &t2);
  if (alvo == M_RELOGIO && dsVez != DS_DESLIGADO) {
    float bw, bh;
    desempenho_corpo_tam(dsVez, &bw, &bh);
    alvoW += desempenho_linha_w(dsVez);
    if (dsVez == DS_GRANDE) alvoW = 28.0f * 2.0f + sensePreW + (float)t1.w + desempenho_linha_w(dsVez) + relogioRostoW();
    if (bw > alvoW) alvoW = bw;
    if (bh > 0.0f) alvoH = pilH() + bh;
  }
  if (vis && !trocando) mostraLarg = alvoW;
  if (vis && entrando == 2) entrando = alvoW >= W ? 1 : -1;
  // Sumindo, ela encolhe para uma gota antes de apagar (e nasce dela).
  if (!vis) entrando = 2;
  // A HORA da TV nao: outra tela pode desenhar a mesma hora no mesmo lugar, entao
  // ela so apaga e acende, na medida, e o par se le como uma hora parada.
  int soHoraTv = layout_tv_ativo() && alvo == M_RELOGIO && mostra == M_RELOGIO && dsVez == DS_DESLIGADO;
  if (soHoraTv && A < 0.01f) { W = alvoW; H = alvoH; vW = vH = 0.0f; conteudoA = 1.0f; entrando = 0; }
  if (!vis && !soHoraTv) alvoW = alvoH = pilH() * 0.6f;
  if (W <= 0.0f) { W = pilH() * 0.6f; H = W; }
  if (reduz) {
    if (!reduziu) {
      fadeVis = (IlhaFade){agora, A, A > 0.0f};
      fadeModal = (IlhaFade){agora, anim_clamp(modalT, 0.0f, 1.0f), modalT >= 1.0f};
      fadeCorpo = (IlhaFade){agora, anim_clamp(corpoT, 0.0f, 1.0f), corpoT >= 1.0f};
    }
    if (!trocando && (vis || A <= 0.0f)) { W = alvoW; H = alvoH; }
    vW = vH = 0.0f;
    A = ilha_fade_passo(&fadeVis, agora, vis);
    if (!trocando) conteudoA = anim_clamp((float)(agora - conteudoDesde) / (NV_MOTION_FADE_REDUCED_MS * 0.6f), 0.0f, 1.0f);
    alfaModal = ilha_fade_passo(&fadeModal, agora, modalAberto);
    alfaCorpo = ilha_fade_passo(&fadeCorpo, agora, corpoT > 0.0f);
    corpoT = alfaCorpo > REDUZ_TROCA ? 1.0f : 0.0f;
  } else {
    W = molaIlha(&vW, W, alvoW, dt);
    H = molaIlha(&vH, H, alvoH, dt);
    if (vis && !trocando && (W - alvoW) * (float)entrando > -0.5f) entrando = 0;
    A = anim_mola(A, vis ? 1.0f : 0.0f, dt, NV_MOLA_TELA);
  }
  reduziu = reduz;
  // TROCANDO DE AVISO PARA AVISO (mesmo modo, outra chave) o texto velho tem
  // de apagar ate o fim antes de o novo entrar: so uma das duas rampas anda por
  // quadro (visto no erro que fura a fila, 02/10).
  if (!reduz && mostra == alvo && vis && !trocando)
    // O aviso que abriu o modal ja saiu da fila: a hora so volta quando ele fechar.
    conteudoA = modalAberto && modalT < 1.0f ? conteudoA : fminf(1.0f, conteudoA + dt / CONTEUDO_ENTRA_S);
  relogioFocoA = modal21_foco(&relogioFocado, 0, relogioFocado);
  if (perguntaDiario()) {
    modalV = 0.0f;
    modalT = reduz ? (d12.folha.v > REDUZ_TROCA ? 1.0f : 0.0f) : d12.folha.v;
    alfaModal = d12.folha.v;
    fadeModal = (IlhaFade){agora, alfaModal, modalAberto};
  } else if (reduz) { modalT = alfaModal > REDUZ_TROCA ? 1.0f : 0.0f; modalV = 0.0f; }
  else modalT = molaIlhaWZ(&modalV, modalT, modalAberto ? 1.0f : 0.0f, dt, MODAL_MOLA_W, MODAL_MOLA_Z);
  if (!modalAberto && (perguntaDiario() ? d12.folha.v <= 0.0f : modalT < 0.01f)) {
    modalT = 0.0f; modalV = 0.0f;
    modalAviso = 0; modalChave[0] = 0;
  }
  for (int i = 0; i < ILHA_MODAL_BOTOES; i++)
    modalFocoA[i] = anim_mola(modalFocoA[i], (modalAberto || modalT > 0.0f) && i == modalFoco ? 1.0f : 0.0f, dt, MODAL21_FOCO_K);
  // POSICAO, num ponto so (ilha_ancorar ou o padrao, que e a direita).
  if (ancDef) { x = ancX; y = ancY; dir = ancDir; }
  else { x = NV_TELA_W - pilMargemD() / gfx_escala_txt(); y = pilTopo() / gfx_escala_txt(); dir = 1; }
  // Quem ancora em outro x (testes) desliza em vez de saltar; troca de lado ou
  // ilha apagada assenta seco.
  { static float xSuave; static int xDir = -1;
    if (reduz || dir != xDir || A < 0.01f || fabsf(xSuave - x) < 0.5f) { xSuave = x; xDir = dir; }
    else { xSuave = anim_mola(xSuave, x, dt, NV_MOLA_TELA); x = xSuave; } }
  // O alvo do voo e a pilula ASSENTADA (a mola da forma e mais rapida que a
  // do voo: quando o quadro pousa, ela ja esta la).
  { LinhasCartao Lv;
    float pw = voo ? PAD_E + PAD_D + larguraCartao(&cartoes[ILHA_VIVO], ILHA_VIVO, &Lv) : alvoW;
    GfxRect pf = { dir ? x - pw : x, y, pw, layout_tv_ativo() ? pilH() : NV_ILHA_H_ABERTA };
    vooPasso(agora);
    if (A < 0.01f && (!reduz || !vis)) {
      if (!vis && !soHoraTv) { mostra = alvo; dsMostra = dsVez; conteudoA = 0.0f; W = H = pilH() * 0.6f; vW = vH = 0.0f; }
      ancDef = 0; ultRectOk = 0; coberta = 0; ultDesenho = 0;
      if (voo) { desenharVoo(pf, 0); desenharVoo(pf, 1); }
      desenharVooFade(0, agora); desenharVooFade(1, agora);
      return;
    }
    if (voo) desenharVoo(pf, 0);
    desenharVooFade(0, agora);
    vooPf = pf; }
  ancDef = 0;
  { float w = W < H ? H : W, h = H < 8.0f ? 8.0f : H;
    int diario = perguntaDiario();
    if (diario) {
      // D-12 se ancora na cápsula do relógio mesmo se o aviso inicial
      // for mais largo. Respeita as margens seguras da TV.
      x = NV_TELA_W - nv_inset_d - REL_MARGEM_D / gfx_escala_txt();
      y = nv_inset_t + REL_TOPO / gfx_escala_txt();
      dir = 1;
      w = rel_largura(hora);
      h = REL_H;
    }
    GfxRect r = { dir ? x - w : x, y, w, h }, R = r;
    float raio = 0.5f, cr, cg, cb, fundo = 0.80f, solido = 0.86f, aPil = 1.0f, aMod = 0.0f, aHora = 0.0f;
    int repouso;
    float camadaA = A;
    // Crescida pelo medidor (Menor/Grande), o raio para em 32 px: a pilula
    // vira um cartao de cantos redondos, nao uma capsula.
    if (h > NV_ILHA_H_ABERTA) raio = 32.0f / h;
    // O MODAL E A MESMA PILULA CRESCIDA: um retangulo so que vai da forma da
    // pilula ate a do modal na mola subamortecida (o repique e o "pulo" da
    // Dynamic Island), com o raio em pixels indo de meia altura a MD_RAIO. O
    // texto da pilula apaga no comeco, o do modal entra no fim. Sao os mesmos
    // quads da pilula com outro tamanho: nenhuma camada de tela cheia.
    if (modalT > 0.0f) {
      GfxRect M = modalAlvo(r, dir);
      float t = modalT > 1.06f ? 1.06f : modalT, tr = t > 1.0f ? 1.0f : t, rpx;
      float mRaio = ((modalAviso && modalM.cabecalho == 2) ||
                     (modalAviso && modalM.cabecalho == 1 && layout_tv_ativo() && !telefoneui_ativo())) ? 36.0f : MD_RAIO;
      // Fluxo 09: Perguntas de 840 e Folha de 640 em 36; as pilulas crescidas em 32.
      if (modalAviso && layout_tv_ativo() && !telefoneui_ativo()) mRaio = avisoFormaIlha() ? (float)NV_R_PANEL_LG : (float)NV_R_ISLAND;
      else if (layout_tv_ativo() && !telefoneui_ativo() && (modalAtividade || modalQual != ILHA_VIVO)) mRaio = (float)NV_R_PANEL_LG;
      R.x = r.x + (M.x - r.x) * t; R.y = r.y + (M.y - r.y) * t;
      R.w = r.w + (M.w - r.w) * t; R.h = r.h + (M.h - r.h) * t;
      rpx = r.h * 0.5f + (mRaio - r.h * 0.5f) * tr;
      // O raio e fracao da ALTURA do retangulo (o SDF de gfx.c mede por ela).
      raio = rpx / (R.h > 1.0f ? R.h : 1.0f);
      fundo = 0.80f + 0.08f * tr;
      solido = 0.86f + 0.08f * tr;
      // Um sai quando o outro entra: o cartao nunca atravessa a tela vazio.
      aPil = 1.0f - modalT / 0.42f; if (aPil < 0.0f) aPil = 0.0f;
      aMod = (modalT - 0.38f) / 0.50f; aMod = aMod < 0.0f ? 0.0f : aMod > 1.0f ? 1.0f : aMod;
      if (anim_politica_reduzida || ajustes_animacoes_reduzidas()) { aPil = 0.0f; aMod = 1.0f; }
    }
    // O CORPO E A MESMA PILULA ESTICADA, como o modal: um retangulo so, da
    // pilula ao painel ancorado no canto dela. A hora (relogio sozinho) nao
    // apaga: fica onde esta e vira o cabecalho; o resto da pilula sai no
    // comeco e o corpo entra quando a forma ja esta perto do fim.
    else if (corpoT > 0.0f && corpoFn) {
      int soHora = mostra == M_RELOGIO && dsMostra == DS_DESLIGADO;
      float k3 = (corpoT - 0.08f) * 5.0f;
      GfxRect C = { dir ? x - corpoWa : x, pilTopoFolha(y), corpoWa, corpoHa };
      float t = corpoT > 1.06f ? 1.06f : corpoT, tr = t > 1.0f ? 1.0f : t, rpx;
      R.x = r.x + (C.x - r.x) * t; R.y = r.y + (C.y - r.y) * t;
      R.w = r.w + (C.w - r.w) * t; R.h = r.h + (C.h - r.h) * t;
      rpx = r.h * 0.5f + (MD_RAIO - r.h * 0.5f) * tr;
      raio = rpx / (R.h > 1.0f ? R.h : 1.0f);
      fundo = 0.80f + 0.08f * tr;
      solido = 0.86f + 0.08f * tr;
      // A hora passa a ser desenhada por horaNoLugar (no mesmo ponto): a da
      // pilula sai, a outra fica com o alfa que ela tinha, sem piscar.
      k3 = k3 < 0.0f ? 0.0f : k3 > 1.0f ? 1.0f : k3;
      aPil = soHora ? 0.0f : 1.0f - corpoT * 10.0f;
      if (aPil < 0.0f) aPil = 0.0f;
      aHora = soHora && conteudoA > k3 ? conteudoA : k3;
      // Reveal during the final 40% of growth; reverse on the same spring.
      aMod = fminf(anim_clamp(corpoT, 0.0f, 1.0f), anim_suave((corpoT - 0.60f) / 0.40f));
      if (anim_politica_reduzida || ajustes_animacoes_reduzidas() || gfx_efeitos_minimos())
        aMod = corpoT >= 0.5f ? 1.0f : 0.0f;
    }
    if (diario && (!reduz || modalT > 0.0f)) {
      aPil = 0.0f;
      aMod = reduz ? 1.0f : anim_suave((modalT - .60f) / .40f);
    }
    if (reduz) {
      if (modalT > 0.0f) { aMod = 1.0f; camadaA *= (alfaModal - REDUZ_TROCA) / (1.0f - REDUZ_TROCA); }
      else if (corpoT > 0.0f) { aMod = aHora = 1.0f; camadaA *= (alfaCorpo - REDUZ_TROCA) / (1.0f - REDUZ_TROCA); }
      else camadaA *= 1.0f - fmaxf(alfaModal, alfaCorpo) / REDUZ_TROCA;
    }
    // A PILULA RECEBE O QUADRO: depois do pouso ela cresce ~6% e assenta
    // (ilha_voo_pulso), em volta do proprio centro. So o vidro; o conteudo
    // fica onde estava, para o texto nao tremer.
    if (pousouEm && modalT <= 0.0f && !anim_politica_reduzida && !ajustes_animacoes_reduzidas()) {
      unsigned d = agora - pousouEm;
      float k = ilha_voo_pulso(d);
      if (d >= NV_ILHA_PULSO_MS) pousouEm = 0;
      else { float cx = R.x + R.w * 0.5f, cy = R.y + R.h * 0.5f;
             R.w *= k; R.h *= k; R.x = cx - R.w * 0.5f; R.y = cy - R.h * 0.5f; }
    }
    ultRect = R; ultRectOk = 1;
    repouso = modalT <= 0.0f && corpoT <= 0.0f;
    // Dentro da folha de uma pagina so o fundo da capsula sai; a hora e o avatar ficam.
    float camadaCheia = camadaA;
    if (repouso && relogioNu > 0.0f && relogioNuQ == anim_quadro_id) camadaA *= 1.0f - relogioNu;
    if (coberta == ILHA_FUNDE || (!coberta && descobertaA < 1.0f)) {
      descobertaA = anim_clamp(descobertaA + (coberta ? -dt : dt) * 1000.0f / NV_MOTION_FADE_REDUCED_MS, 0.0f, 1.0f);
      gfx_opacidade_grupo *= descobertaA;
    } else descobertaA = 1.0f;
    { int some = coberta && (coberta != ILHA_FUNDE || descobertaA <= 0.0f);
      if (coberta) ultDesenho = 0;
      if (some) { coberta = 0; return; } }
    // Passou pelo corte de cobertura: a pilula vai aparecer neste quadro.
    if (!coberta) ultDesenho = agora;
    coberta = 0;
    // O MODAL ESCURECE A TELA DE TRAS (veu do mockup, 45% vidro / 42% solido):
    // a captura 480x270 (<= 2 passadas) roda antes do veu e alimenta o morph.
    GLuint blurFonte = 0;
    if (modalT > 0.0f || corpoT > 0.0f || alfaModal > 0.0f || alfaCorpo > 0.0f) {
      float k = reduz ? fmaxf(alfaModal, alfaCorpo) : fmaxf(modalT, corpoT);
      if (k > 1.0f) k = 1.0f;
      int vidro = ajustes_vidro();
      if (vidro) blurFonte = gfx_modal_blur_obter();
      unsigned veuTok = vidro ? NV_C_VEU_PERGUNTA_VIDRO : NV_C_VEU_TELA_SOLIDO;
      gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f, 0, 0, 0, GFX_TOK_A(veuTok) * k * A);
      if (vidro) gfx_vidro_cobrir();
    }
    // Sombra caida, curta: separa a pilula de arte clara sem virar halo. No
    // modal ela cresce junto (e o tamanho dele + folga, nunca a tela).
    { float k = modalT > corpoT ? modalT : corpoT;
      k = k > 1.0f ? 1.0f : k < 0.0f ? 0.0f : k;
      if (!(corpoSemSombra && corpoT > 0.0f)) gfx_rect((GfxRect){ R.x - 16.0f - 24.0f * k, R.y - 6.0f - 10.0f * k,
                          R.w + 32.0f + 48.0f * k, R.h + 34.0f + 50.0f * k }, 0, GFX_SOMBRA,
               1.0f, 0, 0, 0.5f, 0, 0, 0, (0.34f + 0.16f * k) * camadaA); }
    // O QUADRO EM VOO fica ATRAS da pilula: o veu apaga sob ele e a capsula
    // (com a hora e a mini capa do pouso) passa por cima — nunca o video
    // cobrindo o relogio que e o destino dele.
    if (voo) desenharVoo(vooPf, 1);
    desenharVooFade(1, agora);
    // At rest (no modal, no body) the island is the A27 top chrome: the same
    // material and tint as the bar and the avatar chip (gfx_chrome).
    if (diario && !ajustes_vidro())
      gfx_cor(R, raio, GFX_TOK_RGB(NV_C_GLASS_SOLID), camadaA);
    else if (layout_tv_ativo() && !ajustes_vidro()) {
      ilha_material_solido(R, raio, fmaxf(modalT, corpoT), camadaA);
      if (modalQual == ILHA_VIVO && !modalAtividade && !modalAviso && modalT > 0.01f)   // F11-29
        gfx_cor(R, raio, GFX_TOK_RGB(NV_C_GLASS_MODAL), anim_clamp(modalT, 0.0f, 1.0f) * camadaA);
      else if (modalAviso && modalM.cabecalho == 1 && modalT > 0.01f) {                 // F11-30: #181A1F
        gfx_cor(R, raio, GFX_TOK_RGB(NV_C_SOLID_LOBBY_BG), anim_clamp(modalT, 0.0f, 1.0f) * camadaA);
        plrui_folha_leitura(R, raio * R.h, anim_clamp(modalT, 0.0f, 1.0f) * camadaA);
      }
    }
    else if (repouso && clockSettings && !layout_tv_ativo()) {
      if(ajustes_vidro())gfx_vidro_miolo(R,raio,.045f,.047f,.058f,.80f,camadaA);
      else gfx_cor(R,raio,GFX_TOK_RGB(NV_C_HOME21_C_0B0C0F),.96f*camadaA);
    } else if (repouso) {
      gfx_chrome(R, raio, camadaA);
      ilhaEscura(R, raio, camadaA);
    }
    else if (ajustes_vidro()) {
      int camAnt = gfx_vidro_camada;
      float mk = modalT > corpoT ? modalT : corpoT;
      float tr = mk > 1.0f ? 1.0f : mk < 0.0f ? 0.0f : mk;
      GLuint ant = blurFonte ? gfx_vidro_fonte_fixa(blurFonte) : 0;
      // Layer over page glass (Profile cards/buttons) so gfx.c does not flatten blur.
      gfx_vidro_camada = 1;
      gfx_vidro_material(R, raio, fundo, camadaA);
      if (diario) gfx_cor(R, raio, GFX_TOK_RGB(NV_C_GLASS_ISLAND), GFX_TOK_A(NV_C_GLASS_ISLAND) * camadaA);
      // F11-29: o cartao do player minimizado e $glass-modal sobre a Home.
      else if (modalQual == ILHA_VIVO && !modalAtividade && !modalAviso && modalT > 0.01f && layout_tv_ativo())
        gfx_cor(R, raio, GFX_TOK_RGB(NV_C_GLASS_MODAL), GFX_TOK_A(NV_C_GLASS_MODAL) * tr * camadaA);
      // Pergunta W1WJJ (F11-30): a mesma camada neutra das perguntas do player.
      // A mesma camada das perguntas do player em todo modal da ilha (pranchas
      // de 22/12: a folha e escura, a arte atras so tinge). Nasce da camada da
      // pilula, sem salto; no corpo de outra tela ela cede ao material dele.
      else if (layout_tv_ativo()) {
        ilhaEscura(R, raio, (1.0f - anim_clamp(corpoT, 0.0f, 1.0f)) * camadaA);
        if (modalT > 0.01f && !gfx_efeitos_leves() && !gfx_efeitos_minimos())
          gfx_luz_canto(R, raio, 0, 0, R.w * 0.8f, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), 0.07f * tr * camadaA);
      }
      if (blurFonte) gfx_vidro_fonte_fixa(ant);
      gfx_vidro_camada = camAnt;
      // Minimum dark readability backing matching t21_ilha_folha (non-TV only).
      if (!layout_tv_ativo() && tr > 0.01f) gfx_cor(R, raio, GFX_TOK_RGB(NV_C_GLASS_ISLAND), 0.91f * tr * camadaA);
    }
    else {
      // MATERIAL SOLIDO: a pilula em repouso tem de LER como pilula em paginas
      // escuras. Com 0,055 de cinza ela ficava igual ao fundo da pagina (0,051)
      // e ao escurecido da arte (perfil do amigo, pagina do titulo na TV do
      // dono: "o relogio nao tem pilula aqui"): fica no cinza dos cartoes
      // (~0,12) mais um fio claro, e volta ao escuro do modal ao crescer.
      float mk = modalT > corpoT ? modalT : corpoT;
      float trs = mk > 1.0f ? 1.0f : mk < 0.0f ? 0.0f : mk;
      if (modalAviso && modalT > 0.0f && layout_tv_ativo() && modalM.cabecalho != 2) {
        gfx_material_tv(R, raio, trs >= 0.5f ? GFX_MAT_MODAL : GFX_MAT_ILHA, camadaA);
      } else {
        float em = 1.0f - trs;
        float c0 = 0.055f + 0.065f * em, c1 = 0.058f + 0.066f * em, c2 = 0.068f + 0.075f * em;
        gfx_cor(R, raio, c0, c1, c2, (solido + 0.06f * em) * camadaA);
        float aro = 0.085f + 0.035f * (1.0f - em);
        if (em > 0.01f || modalT > 0.01f) gfx_anel(R, raio, 1.5f, 1.0f, 1.0f, 1.0f, aro * camadaA);
      }
    }
    camadaA = camadaCheia;
    /* I1/I2 (IDRAT/U6h8j/x5FexH): com o Sense na pilula o corpo INTEIRO vira o
       degrade azul -> lilas -> azul do Sense com a luz correndo (fase em
       segundos, sem parar) e o fio claro — na capsula R, antes do recorte do
       conteudo, para nao sobrar borda escura nas laterais. */
    /* I1-07 (YrPpl): o Feito fica na ilha padrao com a luz do glifo — verde
       $green 16,5 % e azul $sense-blue 12,1 % saindo da ponta esquerda. */
    /* 23/12 (MTIq8): um fio de luz para todos os estados, no lugar do fluido e
       da ilha-luz. Sem shader: so o corpo escuro com o fio de borda. */
    if (mostra == M_RELOGIO && modalT <= 0.0f && corpoT <= 0.0f && senseEst && senseEst != 4) {
      int red = ajustes_animacoes_reduzidas();
      float aS = camadaA * conteudoA * aPil;
      float rpx = raio <= 0.5f ? raio * R.h : raio;
      /* o corpo escuro vale para todos os estados: a luz so pinta a base */
      gfx_cor(R, raio, GFX_TOK_RGB(NV_C_HOME21_C_0A101F), (GFX_HEXBYTE_F(0xEE)) * aS);
      senseLuzAndar();
      sense_luz_desenhar(&senseLuz, R, rpx, red, aS);
      gfx_anel(R, raio, 1.0f, 1.0f, 1.0f, 1.0f, 0.10f * aS);   /* fio de 1 px; o aro aceso vem da luz */
    }
    desenharFocoRelogio(R, raio, camadaA);
    if (pontoEnquete && layout_tv_ativo() && mostra == M_RELOGIO && repouso) {
      float d = PONTO_ENQ_ARO, pa = camadaA * conteudoA, pr, pg, pb;
      float px = R.x - PONTO_ENQ_VAO - 12.0f * relogioFocoA - d, py = R.y + (R.h - d) * 0.5f;
      ajustes_acento(&pr, &pg, &pb);
      gfx_cor((GfxRect){ px, py, d, d }, 0.5f, GFX_TOK_RGB(NV_C_BG_NEUTRAL), pa);
      gfx_cor((GfxRect){ px + 4.0f, py + 4.0f, PONTO_ENQ, PONTO_ENQ }, 0.5f, pr, pg, pb, pa);
    }
    // AVISO CRITICO NA PILULA (mockup lote 5): a borda vermelha por dentro da
    // capsula, com o aro branco de foco por fora quando ha foco. So em repouso:
    // no modal a luz vermelha do canto ja marca o assunto.
    // Na TV critico e o erro que pede uma acao (K8uny: so abre com OK), com o
    // corpo tingido de vermelho; o erro que so informa (SqP1K) fica sem borda.
    if (repouso && mostra == M_AVISO && mostraA.tipo == ILHA_ERRO && (!layout_tv_ativo() || mostraA.tecla)) {
      float er, eg, eb;
      corDoTipo(ILHA_ERRO, &er, &eg, &eb);
      if (layout_tv_ativo()) {
        float resp = ajustes_animacoes_reduzidas() ? 1.0f : 1.0f + 0.35f * sinf((float)agora * (2.0f * 3.14159265f / 1100.0f));
        gfx_cor(R, raio, er, eg, eb, GFX_TOK_A(NV_C_STATUS_RED_TINT) * resp * camadaA);
        gfx_anel(R, raio, 2.0f, er, eg, eb, camadaA);
      } else gfx_anel(R, raio, 2.5f, er, eg, eb, 0.85f * camadaA);
    }
    // O "vidro": um brilho largo e fraco por cima, branco no relogio e na cor
    // do aviso quando ele abre.
    // INFO fica com a luz BRANCA do relogio, parada: e estado, nao novidade
    // (ver corDoTipo). No modal, a luz e a do assunto: vermelha so no erro (o
    // Trakt desconectado), branca no resto — como no mockup.
    { int tipoLuz = -1;
      float luz = 0.07f;
      if (modalT > 0.3f && modalAviso) tipoLuz = (!layout_tv_ativo() && modalM.tipo == ILHA_ERRO) ? ILHA_ERRO : -1;
      else if (mostra == M_AVISO && mostraA.tipo != ILHA_INFO) tipoLuz = mostraA.tipo;
      if (layout_tv_ativo()) tipoLuz = -1;   // pranchas: o icone leva a cor, a pilula nao
      if (tipoLuz >= 0) corDoTipo(tipoLuz, &cr, &cg, &cb);
      else { cr = cg = cb = 1.0f; }
      // Aberta, a luz RESPIRA a ~1 Hz (a mesma chamada do toast antigo): "tem
      // algo aqui" sem piscar, que num canto de TV le como defeito.
      if (tipoLuz >= 0)
        luz = ajustes_animacoes_reduzidas() || modalT > 0.3f ? 0.20f
              : 0.14f + 0.10f * (0.5f + 0.5f * sinf((float)agora * (2.0f * 3.14159265f / 1100.0f)));
      // Resting chrome has no white glow; expanded glass has the shared edge light.
      if (modalT > 0.3f && modalAviso && layout_tv_ativo()) luz = 0.0f;
      if (tipoLuz >= 0 || (!layout_tv_ativo() && !repouso && !ajustes_vidro()))
        if (luz > 0.0f) gfx_luz_canto(R, raio, R.w * 0.25f, -R.h * 0.9f, R.w * 0.85f, cr, cg, cb, luz * camadaA); }
    if (diario) {
      GfxRect m = modalAlvo(r, dir);
      cabecalhoDiario(m, A);
      ponteiro_camada();
      ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, modalAberto ? pontFora : NULL, 0, 0);
      ponteiro_alvo(m.x, m.y, m.w, m.h, NULL, NULL, 0, 0);
    }
    central_segurar_desenhar(R, raio, camadaA, agora);
    gfx_recorte(R.x + 6.0f, R.y, R.w - 12.0f, R.h);
    if (aPil > 0.0f) {
      // Trocando de forma, o conteudo acompanha a pilula em vez de ser cortado por ela.
      float s = 1.0f, cx = r.x + r.w * 0.5f, cy = r.y + r.h * 0.5f;
      if (!reduz && !voo && dsMostra == DS_DESLIGADO && (trocando || entrando) && mostraLarg > 1.0f)
        s = anim_clamp(r.w / mostraLarg, 0.2f, 1.0f);
      gfx_transformar(cx, cy, s, R.x + R.w * 0.5f - cx, repouso ? 0.0f : R.y - r.y);
      if (mostra == M_CARTAO) desenharCartao(&mostraC, mostraQual, r, camadaA * conteudoA * aPil);
      else desenharConteudo(mostra, r, camadaA * conteudoA * aPil, agora);
      gfx_sem_transformar();
    }
    if (aMod > 0.0f && modalT > 0.0f) {
      // O conteudo cresce com o cartao, preso ao topo dele: parado no lugar final
      // ele aparecia fatiado pela borda que ainda viajava.
      GfxRect M = modalAlvo(r, dir);
      if (!reduz && fabsf(R.w - M.w) > 0.5f)
        gfx_transformar(M.x, M.y, R.w / M.w, R.x - M.x, R.y - M.y);
      desenharModal(M, camadaA * aMod);
      gfx_sem_transformar();
    }
    if (corpoT > 0.0f && corpoFn && modalT <= 0.0f) {
      horaNoLugar(x, dir, y, camadaA * aHora);
      corpoR = R;
      if (aMod > 0.0f) corpoFn((GfxRect){ dir ? x - corpoWa : x, pilTopoFolha(y), corpoWa, corpoHa }, camadaA * aMod, corpoU);
    }
    gfx_sem_recorte();
    if (diario) { salvarVoo(agora, x, y, dir); return; }
    // Magic Remote: o clique na pilula com um cartao abre o modal.
    if (modalT <= 0.0f && corpoT <= 0.0f && (mostra == M_CARTAO || (mostra == M_ATIVIDADE && ilha_atividade_expansivel())) && camadaA > 0.5f) ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, pontPilula, 0, 0);
    if (modalT <= 0.0f && corpoT <= 0.0f && mostra == M_RELOGIO && relogioQuer && relogioCliquePermitido && camadaA > 0.5f) ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, pontRelogio, 0, 0);
    // E num aviso com modal (ou que abre um cartao), o mesmo clique abre o dele.
    if (modalT <= 0.0f && corpoT <= 0.0f && mostra == M_AVISO && temCur && (cur.temModal || cur.cartao || cur.acao) && camadaA > 0.5f)
      ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, pontAviso, 0, 0);
    salvarVoo(agora, x, y, dir); }
}

static int avisoDoAparelho(const Aviso *a) {
  return !strcmp(a->chave, "atualizacao") || !strcmp(a->chave, "rede") ||
         !strncmp(a->chave, "av:update:", 10) ||
         !strncmp(a->chave, "av:crash:", 9) ||
         !strncmp(a->chave, "av:canal:", 9);
}

void ilha_abrir_sessao(void) {
  Aviso aparelho[FILA + 1];
  int n = 0;
  if (temCur && avisoDoAparelho(&cur)) aparelho[n++] = cur;
  for (int i = 0; i < nFila; i++)
    if (avisoDoAparelho(&fila[i])) aparelho[n++] = fila[i];
  memset(fila, 0, sizeof fila); nFila = 0;
  memset(&cur, 0, sizeof cur); temCur = 0; curAte = 0;
  memset(&mostraA, 0, sizeof mostraA); mostra = -1; mostraChave[0] = 0;
  memset(mostrados, 0, sizeof mostrados); nMostrados = 0;
  for (int i = 0; i < n; i++) {
    if (!temCur) { cur = aparelho[i]; temCur = 1; }
    else enfileirar(&aparelho[i]);
  }
  // Os tres cartoes e suas copias levam titulos/rostos do perfil anterior.
  memset(cartoes, 0, sizeof cartoes); memset(temCartao, 0, sizeof temCartao);
  memset(&mostraC, 0, sizeof mostraC); cartaoVez = mostraQual = -1;
  memset(&modalC, 0, sizeof modalC); memset(&modalM, 0, sizeof modalM);
  modalAberto = modalAviso = modalAtividade = modalFoco = modalAvisoMedido = 0;
  modalQual = -1; modalChave[0] = 0; modalDesde = 0; modalT = modalV = 0.0f;
  d12 = (PerguntaDiario){0};
  memset(modalFocoA, 0, sizeof modalFocoA);
  pedido = avPedido = avDispensou = 0; pedidoQual = -1; avPedidoChave[0] = avDispensouChave[0] = 0;
  memset(&pedidoC, 0, sizeof pedidoC);
  atvTexto[0] = atvTitulo[0] = atvDetalhes[0] = atvIcone[0] = 0;
  atvVisto = 0; atvV2 = atvTemCarga = 0; atvProg = -1.0f; atvBarraA = 0.0f;
  memset(&atvCarga, 0, sizeof atvCarga);
  corpoPed = 0; corpoFn = NULL; corpoU = NULL;
  corpoW = corpoH = corpoT = corpoV = corpoWa = corpoHa = corpoVw = corpoVh = 0.0f;
  voo = vooDissolve = vooAlvoOk = svooQuer = svoo = 0;
  vooDesde = svooDesde = pousouEm = altBase = 0; vooT = svooT = 0.0f;
  vooArte[0] = vooCapa[0] = svooPoster[0] = 0; svooIconeA = 1.0f;
  pontoEnquete = pontoPediu = coberta = ultRectOk = relogioFocado = 0;
  entrando = 0; mostraLarg = relogioFocoA = 0.0f;
  okPilula.alvo = OK_NADA;
  cartaoCiclo = -1; cartaoMudouEm = conteudoDesde = 0;
  fadeVis = fadeModal = fadeCorpo = (IlhaFade){0}; reduziu = 0;
  modalOkFoco = -1;
  W = vW = H = vH = A = conteudoA = 0.0f; ultQuadro = ultDesenho = 0;
  dsMostra = dsVez = dsCartao = 0;
#ifdef NV_TOUCH_UI
  modalToqueReiniciar();
#endif
}

#ifdef NV_PLAYER_DEBUG
static int testeAviso; static IlhaCartao testeC; static int testeCartao;
void ilha_modal_abrir_teste(void) { testeAviso = 1; }
void ilha_cartao_teste(const IlhaCartao *c) { testeC = *c; testeCartao = 1; }
static void testePasso(void) {
  if (testeAviso && temCur && curAte && abrirDoAviso()) testeAviso = 0;
  if (testeCartao && relogioQuer) { cartoes[ILHA_VIVO] = testeC; temCartao[ILHA_VIVO] = 1; if (testeCartao == 1) { abrirCartao(ILHA_VIVO); testeCartao = 2; } }
}
#endif
