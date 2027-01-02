// Roteador de telas.
//
// Antes disto o main.c decidia entre home e detalhe com um if. Com menu, busca,
// biblioteca, ajustes e player, esse if viraria um emaranhado onde cada tela
// precisa saber das outras — e a regra de "quem come a tecla" ficaria espalhada
// por seis arquivos. Aqui existe uma tela CORRENTE e uma unica ordem de
// prioridade, escrita num lugar so.
//
// Ordem de quem recebe o D-pad, de cima para baixo:
//   1. player  — cobre a tela inteira
//   2. detalhe — camada sobre a tela corrente
//   3. menu    — camada sobre a tela corrente
//   4. a tela corrente (home, busca, biblioteca ou ajustes)
#include "mediaurl.h"
#include "arranque.h"
#include "celbotao.h"
#include "pecatv.h"
#include "salaui.h"
#include "sagas.h"
#include "central.h"
#include "estatvivoui.h"
#include "playinfo.h"
#include "teclado.h"
#include "ponteiro.h"
#include "app.h"
#include "trava.h"
#include "travarede.h"
#include "travaui.h"
#include "companion.h"
#include "tailnet.h"
#include "acertafotos.h"
#include "js.h"
#include "iptvfontes.h"
#include "companionui.h"
#include "tecladocel.h"
#include "digitarcel.h"
#include "grupo.h"
#include "grupoui.h"
#include "reacao.h"
#include "teclavoltar.h"
#include "creditotoca.h"
#include "cenas.h"
#include "deeplink.h"
#include "android.h"
#ifdef NV_ANDROID
#include "admin.h"
#endif
#include "telefoneui.h"
#include "diario.h"
#include "travajuntos.h"
#include "diariofontes.h"
#include "diarioperfil.h"
#include "diarionuvem.h"
#include "diariosimkl.h"
#include "diariotrakt.h"
#include "diarioui.h"
#include "dormiu.h"
#include "progresso.h"
#include "farolsinal.h"
#include "farolpeca.h"
#include "farol.h"
#include "faroltexto.h"
#include "farolcompor.h"
#include "farolescolha_rede.h"
#include "senseacao.h"
#include "senseui.h"
#include "avatar_kit.h"
#include "avatar_store.h"
#include "avatar_studio.h"
#include "p8_veu.h"
static GfxGrupo p8HomeGrupo;
static float p8HomeVista;   // quanto da Home ja aparece atras da escolha de perfil
extern __attribute__((weak)) int player_pediu_farol_acao(void);
extern __attribute__((weak)) void farol_sessao_reiniciar(void);
extern __attribute__((weak)) void farol_registrar_resultado(int acao, int ok);
#include "descanso.h"
#include "esmaecer.h"
#include "iconeapp.h"
#include "logoapp.h"
#include "registro.h"
#include "entrada_texto.h"
#include "espalha.h"
#include "addonsui.h"
#include "aiostreamsui.h"
#include "pluginsui.h"
#include "login.h"
#include "okgesto.h"
#include "sessao.h"
#include "perfis.h"
#include "audioext.h"
#include "pausao.h"
#include "fontevolta.h"
#include "rotahost.h"
#include "cacheboost.h"
#include "retomamorna.h"
#include "dados.h"
#include "fonteescolha.h"
#include "farolsonda.h"
#include "redesonda.h"
#include "fontesonda.h"
#include "fonteantecipa.h"
#include "fonteregra.h"
#include "linguas.h"
#include "proximopreparo.h"
#include "aquecer.h"
#include "addonstats.h"
#include "inicio.h"
#include "perfilsel.h"
#include "perfisessao.h"
#include "sync.h"
#include "traktauth.h"
#include "discord.h"
#include "simklauth.h"
#include "simkl.h"
#include "listas.h"
#include "text.h"
#include "tex_cache.h"
#include "memlog.h"
#include "mkvass.h"
#include "assrender.h"
#include "artehero.h"
#include "corviva.h"
#include "artemetahub.h"
#include "arteescolha.h"
#include "vertudo.h"
#include "guia.h"
#include "minhanoite.h"
#include "plrui.h"
#include "livetvdiag.h"
#include "proxyts.h"
#include "dvr.h"
#include "dvrregra.h"
#include "edremoto.h"
#include "webosver.h"
#include "livetv_regras.h"
#include "livestall.h"
#include "liveturbo.h"
#include "bufavanco.h"
#if NV_QUALIDADE_ADAPTAVEL
#include "qualadapt.h"
#endif
#include "guialembrete.h"   /* aviso do lembrete de programa do guia */
#include "epg.h"
#include "posplay.h"
#include "ctxmenu.h"
#include "rewatch.h"
#include "rewatchui.h"
#include "dethero.h"
#include "detmais.h"
#include "farolcompara.h"
#include "faroldica.h"
#include "sensecard.h"
#include "sensepag.h"
#include "usofil.h"
#include "farolgostoui.h"
#include "farolvozui.h"
#include "farolconsentui.h"
#include "farolenvioui.h"
#include "ctxlista.h"
#include "marco.h"
#include <string.h>
#include "home.h"
#include "fileiras.h"
#include "homefil.h"
#include "homeestado.h"
#include "trailer.h"
#include "detail.h"
#include "musicaui.h"
#include "menu.h"
#include "modal21.h"
#include "ios.h"
#include "busca.h"
#include "spotlight.h"
#include "biblioteca.h"
#include "buscasrec.h"
#include "srvsetup.h"
#include "explorar.h"
#include "paraagora.h"
#include "agendaui.h"
#include "esportesui.h"
#include "esportes.h"
#include "esportes_casar.h"
#include "agenda.h"
#include "agendaviso.h"
#include "perfil.h"
#include "caca.h"
#include "homekitapp.h"
#include "cacaui.h"
#include "salvos.h"
#include "contapend.h"
#include "vistonao.h"
#include "contalib.h"
#include "recomenda.h"
#include "atividade.h"
#include "recenviar.h"
#include "pessoas.h"
#include "salvospainel.h"
#include "salvosintro.h"
#include "novidades.h"
#include "novidades11.h"
#include "novidades12.h"
#include "novidades13.h"
#include "novidades131.h"
#include "novidades132.h"
#include "novidades133.h"
#include "novidades134.h"
#include "novidades139.h"
#include "novidades1312.h"
#include "novidades142.h"
#include "calibra.h"
#include "comecar.h"
#include "conquistas.h"
#include "conquistasdados.h"
#include "trilhas.h"
#include "novidades148.h"
#include "novidades170.h"
#include "novidades180.h"
#include "novidades20.h"
#include "novidades201.h"
#include "novidades202.h"
#include "novidades_cartao.h"
#include "resolver.h"
#include "dicascontrole.h"
#include "addonguia.h"
#include "apoio.h"
#include "telemetria.h"
#include "vtregenvio.h"
#include "avisos.h"
#include "ilha.h"
#include "ilhasalvar.h"
#include "ilhaacao.h"
#include "plrilha.h"
#include "sinopse.h"
#include "ilhacart.h"
#include "cwretido.h"
#include "ilhasinais.h"
#include "enquete.h"
#include "juntos.h"
#include "juntosui.h"
#include "recintro.h"
#include "atualizacao.h"
#include "pipintro.h"
#include "social.h"
#include "socialvis.h"
#include "amigoperfil.h"
#include "amigosfil.h"
#include "padrao_nuvio.h"
#include "ajustes.h"
#include "memtemp.h"
#include "ajustes_ux.h"
#include "anim.h"
#include "diagnostico.h"
#include "debrid.h"
#include "fontefalha.h"
#include "p2p.h"
#include "p2pmotor.h"
#include "lugares.h"
#include "perdifio.h"
#include "player.h"
#include "usbvideos.h"
#include "usbmedia.h"
#include "canallista.h"
#include "farolacao_rede.h"
#include "farolanel.h"
#include "farolconserto.h"
#include "farolacao_fonte.h"
#include "farolacao_audio.h"
#include "farolacao_addon.h"
#include "farolilha.h"
#include "dvtela.h"
#include "legsync.h"
#include "badges.h"
#include "streams.h"
#include "tbabrir.h"
#include "tbburn.h"
#include "streamfitdur.h"
#include "streamfitpassiva.h"
#include "vazao.h"
#include "stalker.h"
#include "xtream.h"
#include "m3u.h"
#include "guiav5ui.h"
#include "rede.h"
#include "redesaude.h"
#include "ts_sonda.h"
#include <unistd.h>
#include "ondever.h"
#include "fontepref.h"
#include "audiomemoria.h"
#include "fontesmortas.h"
#include "video.h"
#include "passo.h"
#ifdef NV_TPK
void video_tpk_cdn_arquivo(const char *url, int usenet, int item, int file);
#include "tpkborda.h"
#endif
#include "addons.h"
#include "legauto.h"
#include "idioma.h"
#include "descoberta.h"
#include "ilha_voo.h"
#include "colecoes.h"
#include "posterprov.h"
#include "proximo.h"
#include "trakt.h"
#include "visto.h"
#include "faixas.h"
#include "legenda2.h"
#include "ialegtrad.h"
#include "episodios.h"
#include <pthread.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <time.h>

// Link de debrid expira em minutos; um minuto e folga suficiente para o usuario
// apertar Reproduzir logo depois de abrir o titulo sem pagar uma busca a mais.
#define NV_LINK_VALIDO_MS 60000
// Uma URL pode responder bem a sonda e ainda assim travar quando o player
// abre o conteudo real. Filme nao passa pelo watchdog de canal, entao sem este
// prazo a tela fica em "carregando" para sempre e a pessoa precisa abrir a
// folha para escolher outra fonte na mao.
// (o prazo da abertura mora em inicio.h: 8 s sem sinal, 30 s com dado chegando)
#define VOD_FONTE_BUFFER_MS 30000
// QUANTAS FONTES O AUTOMATICO ENTREGA AO PLAYER NUMA REPRODUCAO: a primeira
// mais as de "Outra fonte se falhar" em Ajustes. Ate a 1.4.3 eram 8 fixas, e
// cada uma e um arquivo a mais na conta de debrid (issue #130).
#define VOD_FONTE_MAX_TENTATIVAS (1 + ajustes_fonte_repor())

// PORTA DE TESTE: "abrir:tt0121955" em /tmp/nuvio-key (main.c) abre o titulo
// pelo mesmo caminho de uma recomendacao ou aviso — sem navegar ate ele por
// setas. Chegar em South Park pela busca com o teclado da tela sao dezenas de
// teclas; aqui e uma linha.
static char abrirTeste[64];
void app_abrir_titulo(const char *imdb) {
  snprintf(abrirTeste, sizeof abrirTeste, "%s", imdb ? imdb : "");
}

void app_abrir_sessao_sala(void) { salaui_abrir(); }
void app_abrir_sense(const char *frase, int iniciarOuvindo) {
  if (!app_central_pode()) return;
  if (central_aberta()) central_fechar();
  if (frase && frase[0]) senseui_abrir_frase(frase);
  else senseui_abrir(iniciarOuvindo);
}

static int senseDockPedido;   // qual pedido da Dock abriu o Sense (SP_SENSE_*)
static int aguardandoFonte;
// ESCOLHA AUTOMATICA COM A LISTA AINDA ENCHENDO (#221). A busca publica cada
// addon que responde (addons.c); a escolha de VOD nao espera mais o ultimo.
// Ela sai quando a lista ja tem uma fonte boa o bastante pelos criterios de
// sempre (fonteauto_pode_decidir) ou quando passa o prazo de Ajustes ("Espera
// pelos add-ons"). Com fonte LEMBRADA neste titulo, o addon dela e esperado
// sem prazo: a escolha da pessoa nao e trocada por pressa.
//
// `autoEsperaN` > 0: a verificacao da lista parcial nao achou nenhuma que
// sirva e a busca ainda esta no ar; a proxima tentativa so sai quando a
// lista crescer alem disso (senao reconferia as mesmas a cada quadro).
static int autoEsperaN;
static void idBaseDoTitulo(char *dst, size_t tam);
static int prefFolhaN = -1;
// Por que a escolha automatica saiu com a lista ainda enchendo, para o log
// "[fonte] decisao em N ms (motivo)" (#202). Escrito por autoParcialPronto
// quando ela devolve 1.
static const char *autoMotivo = "";
static int escolhaDoNext(const char *base, char *prov, unsigned tam);
static int autoParcialPronto(void) {
  char base[24];
  const FontePref *fp;
  int prazo, lembrada = -1, prefPendente = 0;
  static int ultN = -1, ultLembrada = -1;
  static unsigned ultGeracao;
  if (!addons_busca_parcial() || player_id_canal()[0]) return 0;
  if (stream_n() < 1 || stream_n() <= autoEsperaN) return 0;
  if (stream_n_candidatas() < 1) return 0;
  idBaseDoTitulo(base, sizeof base);
  // 0 = Instantaneo, -1 = todos os addons (#202).
  prazo = ajustes_fonte_prazo_ms();
  // NEXT (dono, 16/10, como o Nuvio): a fonte com o bingeGroup EXATO da que
  // tocava vem primeiro e sai assim que chega. Enquanto o add-on dela ainda
  // pode responder (dentro do prazo; sempre com "todos os add-ons"), as outras
  // regras esperam; depois, a memoria do titulo como sempre.
  { char provNext[96];
    if (escolhaDoNext(base, provNext, sizeof provNext) && !(ajustes_fonte_manual() && ajustes_fonte_prioridade() == 3)) {
      static unsigned ultGerNext; static int ultNNext = -1, ultNext = -1;
      if (stream_n() != ultNNext || stream_lista_geracao() != ultGerNext) {
        ultNNext = stream_n(); ultGerNext = stream_lista_geracao();
        ultNext = fontepref_binge_tocando(base);
      }
      if (ultNext >= 0) {
        addons_definir_espera_decisao(prazo > 0 ? prazo : 0);
        if (stream_auto_pode_decidir(ultNext, 0, 0, prazo == 0)) {
          autoMotivo = "next: mesmo bingeGroup da fonte que tocava";
          return 1;
        }
        return 0;
      }
      if (prazo != 0 && !(prazo > 0 && addons_busca_ms() >= (unsigned)prazo) &&
          addons_pendente_nome(provNext) && stream_addon_no_escopo(provNext)) {
        addons_definir_espera_decisao(prazo > 0 ? prazo : 0);
        return 0;
      }
    }
  }
  // A MEMORIA EM VIGOR, a mao ou a do automatico (dono, 16/10): o add-on dela e
  // esperado antes de decidir, para um add-on lento nao fazer a escolha sair
  // sem ela. Com "escolher a fonte ao reproduzir" so a escolha a mao conta.
  fp = !base[0] ? NULL : ajustes_fonte_manual() ? fontepref_do_titulo(base) : fontepref_memoria(base);
  if (fp) {
    // fontepref_escolher escreve no log: uma vez por tamanho de lista.
    if (stream_n() != ultN || stream_lista_geracao() != ultGeracao) {
      ultN = stream_n(); ultGeracao = stream_lista_geracao();
      ultLembrada = fontepref_escolher(base);
    }
    lembrada = ultLembrada;
    // So vale esperar se o add-on dela pode dar fonte ao automatico. O prazo
    // da pessoa manda (dono, 16/10): Instantaneo nao espera, 3-30 s esperam
    // so ate o prazo, "todos os add-ons" espera ate o add-on responder.
    prefPendente = prazo != 0 && !(prazo > 0 && addons_busca_ms() >= (unsigned)prazo) &&
                   lembrada < 0 && addons_pendente_nome(fp->provedor) && stream_addon_no_escopo(fp->provedor);
  }
  // Escolher a mao: a folha abre com o que ja chegou e continua enchendo.
  if (ajustes_fonte_manual()) {
    if (!prefPendente) autoMotivo = "escolha manual: a folha abre com o que chegou";
    return !prefPendente;
  }
  // O prazo da pessoa e o limite do "lento": quem passa dele quase sempre nesta
  // TV, ou ficou mudo nas ultimas buscas, deixa de segurar a decisao. -1 ("todos
  // os add-ons") e a pessoa pedindo para esperar: ninguem sai, e a escolha so sai
  // quando todo add-on permitido respondeu (streams.c, esperaTodos).
  addons_definir_espera_decisao(prazo > 0 ? prazo : 0);
  { int passou = prazo > 0 && addons_busca_ms() >= (unsigned)prazo;
    int r = stream_auto_pode_decidir(lembrada, prefPendente, passou, prazo == 0);
    if (r)
      autoMotivo = lembrada >= 0 && !prefPendente ? "fonte lembrada deste titulo"
                 : passou ? "prazo de espera pelos add-ons"
                 : prazo == 0 ? "instantaneo"
                 : prazo < 0 ? "todos os add-ons permitidos responderam"
                 : addons_faltam(NULL, 0) > addons_faltam_decisivos()
                     ? "so faltam add-ons mudos ou lentos nesta TV"
                     : "fonte boa o bastante";
    return r; }
}
// Episodio que o card de "Continuar assistindo" ANUNCIAVA quando o OK pediu
// para tocar (issue #93). Armado no ramo home_pediu_tocar e consumido pelo
// ramo de detail_pediu_reproduzir, no lugar do episodioAlvo — que neste
// instante ainda nao tem a lista de episodios nem o "proximo" que
// continuar_desenhar calculou para desenhar o card.
static int cwTocarT, cwTocarE;
// Episodio da cena compartilhada aberta sem pedido de Play: vale so para a
// ficha do mesmo titulo, inclusive quando a descoberta fora do catalogo chega.
static int cenaPainelT, cenaPainelE;
static unsigned cenaPainelCiclo;
static char cenaPainelImdb[sizeof(((CatItem *)0)->imdb)];
static void cenaPainelLimpar(void);
// O pedido da confirmacao do hero [spec] segurado pela trava de serie
// (app_atualizar): alvo, intencao e ciclo da pagina, ate a liberacao.
static struct {
  int ativo, t, e, doInicio, deCw, retomarExplicito;
  unsigned ciclo;
  uint64_t sessao;
  char imdb[64], tipo[16];
} confPend;
// A INTENCAO "DO INICIO" DA SESSAO ABERTA (Start over): titulo (id + tipo),
// episodio e o ciclo da pagina. A escolha manual de fonte reabre o player
// (tocarFonteInterno -> reabrirTitulo -> player_abrir zera semRetomada); a
// intencao vale para o titulo EFETIVAMENTE reaberto (o indice que
// reabrirTitulo devolve, nao o de antes: o catalogo pode republicar o titulo
// em outro slot enquanto o player fecha) com o mesmo id/tipo/T/E/ciclo.
// Vale para a tentativa inicial do Start over e as trocas/retries ANTES de
// tocar (do inicio de novo). Depois de tocar de fato, a troca segue da
// posicao real (`tocou`/`pos`), com o ponto antigo ainda guardado.
// Outro titulo, episodio, ciclo ou pedido, a sessao fechada/abandonada e a
// entrada pelas Sources comuns da pagina a desfazem.
static struct { int ativo, t, e, tocou; unsigned ciclo; double pos; char imdb[64], tipo[16]; } inicioSessao;
static void inicioSessaoArmar(const CatItem *ci, int t, int e) {
  memset(&inicioSessao, 0, sizeof inicioSessao);
  if (!ci || !ci->imdb[0]) return;
  inicioSessao.ativo = 1; inicioSessao.t = t; inicioSessao.e = e; inicioSessao.ciclo = detail_ciclo();
  snprintf(inicioSessao.imdb, sizeof inicioSessao.imdb, "%s", ci->imdb);
  snprintf(inicioSessao.tipo, sizeof inicioSessao.tipo, "%s", ci->tipo);
}
static void inicioSessaoSoltar(const char *porque) {
  if (!inicioSessao.ativo) return;
  printf("[app] Start over: intencao descartada %s (%s T%dE%d)\n", porque, inicioSessao.imdb,
         inicioSessao.t, inicioSessao.e);
  fflush(stdout);
  memset(&inicioSessao, 0, sizeof inicioSessao);
}
// O mesmo tipo: o mesmo texto, ou serie dos dois lados ("series" = "show").
static int inicioMesmoTipo(const char *a, const char *b) {
  if (!strcmp(a, b)) return 1;
  return (!strcmp(a, "series") || !strcmp(a, "show")) && (!strcmp(b, "series") || !strcmp(b, "show"));
}
// O titulo da intencao e `ci`? O id pela base (a copia do Continuar
// assistindo escreve "tt..:T:E"), o tipo pela base (filme de mesmo id nao e a
// serie).
static int inicioMesmoTitulo(const CatItem *ci) {
  return inicioSessao.ativo && ci && idbase_mesmo(ci->imdb, inicioSessao.imdb) &&
         inicioMesmoTipo(ci->tipo, inicioSessao.tipo);
}
// A SESSAO REABERTA E O TITULO PEDIDO? Id base e tipo: o mesmo texto, os dois
// do mesmo tipo certo, ou um lado incerto ("anime", vazio — o /meta ainda
// confirma; o player promove o seu). Filme e serie certos nunca; e um pedido
// de episodio nunca e um filme certo.
static int reabertoCompativel(const CatItem *aberto, const CatItem *pedido, int t, int e) {
  int certoA, certoP;
  if (!aberto || !pedido || !pedido->imdb[0] || !idbase_mesmo(aberto->imdb, pedido->imdb)) return 0;
  if (t >= 0 && e > 0 && !strcmp(aberto->tipo, "movie")) return 0;
  if (!strcmp(aberto->tipo, pedido->tipo)) return 1;
  certoA = !strcmp(aberto->tipo, "movie") || !strcmp(aberto->tipo, "series") || !strcmp(aberto->tipo, "show");
  certoP = !strcmp(pedido->tipo, "movie") || !strcmp(pedido->tipo, "series") || !strcmp(pedido->tipo, "show");
  return !(certoA && certoP) || inicioMesmoTipo(aberto->tipo, pedido->tipo);
}
// `ci` = a COPIA da sessao EFETIVAMENTE reaberta (player_ultimo_titulo: o
// itemFixo do player, do perfil atual), nunca um slot relido do catalogo — a
// descoberta pode republicar de novo depois de player_abrir. T/E = os do pedido.
static int inicioSessaoVale(const CatItem *ci, int t, int e) {
  if (!inicioMesmoTitulo(ci)) return 0;
  if (t != inicioSessao.t || e != inicioSessao.e) return 0;
  return !inicioSessao.ciclo || inicioSessao.ciclo == detail_ciclo();
}
// START OVER ANTES DE FECHAR A SESSAO PARA UMA TROCA (fonte da folha, arquivo
// de "Arquivos desta fonte"): so a sessao VIVA da intencao a leva adiante.
// Tocou de fato? A troca segue da posicao real; o guarda (ponto antigo) e lido
// antes de fechar — se ja passou dele, a sessao e comum dali em diante.
static void inicioAntesDaTroca(void) {
  int sessaoViva = player_aberto() || player_mini_ativo();
  if (inicioSessao.ativo && !sessaoViva) inicioSessaoSoltar("[sem sessao aberta]");
  if (inicioSessao.ativo) {
    // A sessao que vai fechar tem de ser a da intencao (snapshot do player).
    CatItem antes;
    if (player_ultimo_titulo(&antes, NULL, NULL) && !inicioMesmoTitulo(&antes))
      inicioSessaoSoltar("[a sessao aberta e de outro titulo]");
  }
  if (inicioSessao.ativo) {
    double p = 0.0;
    int guarda;
    if (player_tocou_real(&p)) { inicioSessao.tocou = 1; inicioSessao.pos = p; }
    guarda = player_recomeco_ativo();
    if (inicioSessao.tocou && !guarda) inicioSessaoSoltar("[tocou e passou do ponto antigo]");
  }
}
#ifdef NV_SHOT_HOOKS
// Capturas: roda entre o fechamento do player e a reabertura da troca de fonte
// (onde o Continuar assistindo republica o catalogo de verdade).
static void (*shotAoFecharFonte)(void);
void app_shot_ao_fechar_fonte(void (*f)(void)) { shotAoFecharFonte = f; }
// Capturas: roda entre o indice resolvido por reabrirTitulo e o player_abrir
// (a janela em que outro fio pode republicar o slot ja escolhido).
static void (*shotAoReabrirIndice)(int indice);
void app_shot_ao_reabrir_indice(void (*f)(int indice)) { shotAoReabrirIndice = f; }
int app_shot_inicio_tocou(double *pos) {
  if (pos) *pos = inicioSessao.pos;
  return inicioSessao.ativo && inicioSessao.tocou;
}
#endif
#ifdef NV_SHOT_HOOKS
int app_shot_inicio_sessao(char *imdb, size_t n, int *t, int *e) {
  if (imdb && n) snprintf(imdb, n, "%s", inicioSessao.imdb);
  if (t) *t = inicioSessao.t;
  if (e) *e = inicioSessao.e;
  return inicioSessao.ativo;
}
#endif
#ifdef NV_SHOT_HOOKS
int app_shot_conf_pendente(char *imdb, size_t n, int *t, int *e, int *doInicio) {
  if (imdb && n) snprintf(imdb, n, "%s", confPend.imdb);
  if (t) *t = confPend.t;
  if (e) *e = confPend.e;
  if (doInicio) *doInicio = confPend.doInicio;
  return confPend.ativo;
}
#endif
static void cenaPainelArmar(const char *imdb, int t, int e);
static void cenaPainelAssociarFicha(const CatItem *ci);
static int cenaPainelParaFicha(const CatItem *ci, int *t, int *e);
static int homeAcaoDet = -1;   // home_pediu_acao_detalhe, esperando a pagina
static Uint32 homeAcaoDetEm;
static unsigned homeAcaoDetCiclo;   // a abertura da pagina a que a acao pertence
#define ACAO_DET_TRAILER_MS 8000u   // teto da espera pela fonte do trailer
// Chamar com a pagina recem-aberta.
static void acaoDetArmar(int acao) {
  homeAcaoDet = acao; homeAcaoDetEm = SDL_GetTicks(); homeAcaoDetCiclo = detail_ciclo();
}
static int cwRewatch = -1;
static int senseFontes;   // o diagnostico do Sense pediu a lista de fontes do player
static int senseTentar;   // e aqui, "Tentar de novo": reabrir a fonte da sessao
// O pedido de reproducao veio do card de Continuar assistindo (ou da ilha):
// "Reusar o ultimo link" toca a fonte guardada mesmo com "Escolher a fonte ao
// reproduzir" ligado — e o "Remember last selected source in Continue
// Watching" do Nuvio. Consumido pelo proximo "abrir: reproduzir pedido".
static int cwRetomar;
// Episode the source sheet was opened FOR (#513). Not cwTocar: that slot is
// rewritten every frame by Continue Watching, the island and the agenda, and
// the sheet stays up across frames (stream_folha_aberta eats the keys). A
// later writer used to replace the latched T/E before the pick, or stamp one
// onto a title-level sheet that had none.
static int folhaTocarT, folhaTocarE;
static void gravarFolhaTocar(int t, int e, int tem) {
  if (tem && t >= 0 && e > 0) { folhaTocarT = t; folhaTocarE = e; }
  else folhaTocarT = folhaTocarE = 0;
}
#ifdef NV_SHOT_HOOKS
// Capturas: o episodio que o roteador travou para a folha de fontes (so le).
int app_shot_folha_ep(int *t, int *e) { *t = folhaTocarT; *e = folhaTocarE; return folhaTocarE > 0; }
#endif
static int consumirFolhaTocar(int *t, int *e) {
  if (folhaTocarT < 0 || folhaTocarE <= 0) return 0;
  if (t) *t = folhaTocarT; if (e) *e = folhaTocarE;
  folhaTocarT = folhaTocarE = 0;
  return 1;
}
// O MESMO OK num card cujo episodio TERMINOU e cuja lista de episodios ainda
// nao chegou: a pagina abre e o toque fica esperando a lista para achar o
// proximo, em vez de recomecar o terminado. `cwEsperaItem` e uma copia: a
// fileira pode ser refeita enquanto a lista chega.
static int cwEspera;
static CatItem cwEsperaItem;
static Uint32 cwEsperaDesde;
#define CW_ESPERA_MS 15000u

// O pedido é da obra e do perfil que receberam o OK. O índice sozinho
// pode mudar de dono enquanto a lista de episódios está na rede.
typedef struct {
  Uint32 em;
  unsigned ciclo;
  uint64_t sessao;
  int perfil, ativo, retomar, t, e;
  char imdb[sizeof(((CatItem *)0)->imdb)], tipo[sizeof(((CatItem *)0)->tipo)];
} CwPedido;
static CwPedido cwPedido;
static CwPedido cwCapturar(const CatItem *ci, Uint32 em, int retomar) {
  CwPedido p = { .em = em, .ativo = 1, .retomar = retomar,
                 .sessao = perfis_sessao_geracao(), .perfil = perfis_ativo(),
                 .t = cwTocarT, .e = cwTocarE };
  if (ci) {
    snprintf(p.imdb, sizeof p.imdb, "%s", ci->imdb);
    snprintf(p.tipo, sizeof p.tipo, "%s", ci->tipo);
  }
  return p;
}
static void cwVincular(CwPedido p) {
  cwPedido = p;
  cwPedido.ciclo = detail_ciclo();
}
static int cwPedidoValido(void) {
  if (!cwPedido.ativo || !cwPedido.imdb[0] || !cwPedido.ciclo ||
      !detail_aberto() || cwPedido.ciclo != detail_ciclo() ||
      !perfis_fonte_atual(cwPedido.sessao) || cwPedido.perfil != perfis_ativo()) return 0;
  if (cwEspera && (strcmp(cwEsperaItem.tipo, cwPedido.tipo) ||
      !idbase_mesmo(cwEsperaItem.imdb, cwPedido.imdb))) return 0;
  const CatItem *ci = cat_item(detail_indice());
  return ci && !strcmp(ci->tipo, cwPedido.tipo) && idbase_mesmo(ci->imdb, cwPedido.imdb);
}
static void cwCancelar(void) {
  cwPedido = (CwPedido){0};
  cwRetomar = cwEspera = cwTocarT = cwTocarE = 0;
  cwRewatch = -1;
  cwEsperaDesde = 0;
  memset(&cwEsperaItem, 0, sizeof cwEsperaItem);
}
// Uma ação explícita da própria ficha é tratada antes desta função.
// Enquanto espera metadados, nenhuma solicitação externa herda o OK do cartão.
static int cwConsumir(int querTocar, int *retomar, Uint32 *pedidoEm) {
  if (!cwPedido.ativo) return querTocar;
  if (!cwPedidoValido() || (!querTocar && !cwEspera) ||
      (querTocar && (cwEspera || cwPedido.t != cwTocarT || cwPedido.e != cwTocarE))) {
    cwCancelar();
    return 0;
  }
  if (querTocar) {
    *retomar = cwPedido.retomar &&
      (strcmp(cwPedido.tipo, "series") || (cwPedido.t >= 0 && cwPedido.e > 0));
    if (*pedidoEm - cwPedido.em <= CW_ESPERA_MS + 1000u) *pedidoEm = cwPedido.em;
    cwPedido = (CwPedido){0};
  }
  return querTocar;
}
static void cwPedirEpisodio(void) {
  if (cwPedido.ativo) {
    cwPedido.t = cwTocarT;
    cwPedido.e = cwTocarE;
  }
  detail_pedir_reproduzir();
}
// Pending P2 Farol Tocar execution bound to Detail identity/cycle,
// explicit Play enqueue ownership, and session/profile generation until consumed.
static int farolPendExec;
static int farolPendPediu;
static unsigned farolPendCiclo;
static uint64_t farolPendSessao;
static int farolPendPerfil;
static char farolPendImdb[sizeof(((CatItem *)0)->imdb)];
static int farolPendT, farolPendE;

static void farolPendLimpar(void) {
  farolPendExec = 0;
  farolPendPediu = 0;
  farolPendCiclo = 0;
  farolPendSessao = 0;
  farolPendPerfil = 0;
  farolPendImdb[0] = 0;
  farolPendT = farolPendE = 0;
}

// A trava ja segurou o alvo explicito (cwTocar*/cena) desta ficha: o proximo
// pedido da propria ficha descarta esse alvo. Cena nova zera junto.
static int travaSegurouAlvo;

static void cenaPainelLimpar(void) {
  travaSegurouAlvo = 0;
  cenaPainelT = cenaPainelE = 0;
  cenaPainelCiclo = 0;
  cenaPainelImdb[0] = 0;
}

static void cenaPainelArmar(const char *imdb, int t, int e) {
  cenaPainelLimpar();
  if (!imdb || !imdb[0] || strlen(imdb) >= sizeof cenaPainelImdb || t < 0 || e <= 0) return;
  cenaPainelT = t; cenaPainelE = e;
  snprintf(cenaPainelImdb, sizeof cenaPainelImdb, "%s", imdb);
}

static void cenaPainelAssociarFicha(const CatItem *ci) {
  if (cenaPainelE <= 0) return;
  if (!ci || !ci->imdb[0] || strcmp(ci->imdb, cenaPainelImdb) || !detail_ciclo()) {
    cenaPainelLimpar();
    return;
  }
  // A cena pertence a visita que a armou: reabrir a mesma ficha NAO re-associa
  // ao ciclo novo — uma cena dispensada na folha de espera nao pode voltar a
  // travar o episodio na ficha reaberta.
  if (!cenaPainelCiclo) cenaPainelCiclo = detail_ciclo();
}

static int cenaPainelParaFicha(const CatItem *ci, int *t, int *e) {
  if (!ci || cenaPainelE <= 0 || !cenaPainelCiclo ||
      cenaPainelCiclo != detail_ciclo() || strcmp(ci->imdb, cenaPainelImdb)) return 0;
  if (t) *t = cenaPainelT;
  if (e) *e = cenaPainelE;
  return 1;
}

static void farolPendCancelar(void) {
  if (farolPendExec) cwCancelar();
  farolPendLimpar();
}

static int farolPendValido(void) {
  unsigned ciclo;
  const CatItem *det;
  if (!farolPendExec) return 0;
  if (!perfis_sessao_atual(farolPendSessao) || perfis_ativo() != farolPendPerfil) return 0;
  ciclo = detail_ciclo();
  if (!ciclo || ciclo != farolPendCiclo) return 0;
  det = cat_item(detail_indice());
  if (!det || !farolPendImdb[0] || !idbase_mesmo(det->imdb, farolPendImdb)) return 0;
  if (cwEspera == 2 && !idbase_mesmo(cwEsperaItem.imdb, farolPendImdb)) return 0;
  return 1;
}
// Retomar o episodio que o card nomeou (cwEspera 2): depois disto toca com a
// lista provisoria, ou com id IMDb pelo T/E do card, como o OK na pagina faria
// (log do dono 24/11: a lista final nao vinha e a pagina ficava parada).
#define CW_ESPERA_TT_MS 2500u
static pthread_t fioFonte;
static int fioFonteVivo;                  // 0 = canal escolheu sem o fio
static _Atomic int fonteEscolhida = -2;   // release/acquire entre verificacao e UI
// O create_link do Stalker bloqueia a rede. O pedido leva uma copia do id;
// nenhum fio de rede le player_id_canal(), que pode mudar durante um zap.
static _Atomic unsigned stalkerGeracao;
enum { FJOB_IDLE, FJOB_RUNNING, FJOB_DONE };
enum { FJOB_NONE, FJOB_ADDON, FJOB_NEXT_MANUAL, FJOB_CANAL, FJOB_STALKER, FJOB_PREPARO, FJOB_PROXIMA_VOD, FJOB_FALHA, FJOB_PREPARO_FALHA, FJOB_RENOVAR_VOD, FJOB_VARIANTES };
#define XT_VARIANTES_MAX 128
typedef struct {
  FonteFalhaConfig politica;
  DebridContexto debrid;
  uint64_t sessaoPerfil, rede;
  unsigned disponiveis, regras;
  int perfil, ajustes[23];
  char conta[256], qualidade[32], idioma[32];
} FontePreparoContexto;
static void preparoContexto(FontePreparoContexto *c) {
  memset(c, 0, sizeof *c);
  c->sessaoPerfil = nv_perfil_fonte_base();
  c->rede = stream_preparo_rede();
  if (!nv_perfil_fonte_travar(c->sessaoPerfil)) return;
  fontefalha_config(&c->politica);
  debrid_contexto_capturar(&c->debrid);
  c->perfil = perfis_ativo();
  snprintf(c->conta, sizeof c->conta, "%s", sessao_usuario());
  c->regras = fonteregra_versao();
  for (int s = 0; s < DEBRID_N; s++)
    if (debrid_servico_disponivel(s)) c->disponiveis |= 1u << s;
  int a[] = { ajustes_fonte_preparar(), ajustes_fonte_precarregar(), ajustes_fonte_manual(), ajustes_fonte_primeira(),
    ajustes_fonte_escopo(), ajustes_fonte_regex_modo(), ajustes_fonte_usar_outros(),
    ajustes_fonte_ordem_uso(), ajustes_fonte_prioridade(), ajustes_fonte_hdr(),
    ajustes_dolby_vision(), ajustes_dv_mkv(), ajustes_dolby_atmos(),
    ajustes_tamanho_min_gb(), ajustes_tamanho_max_gb(), ajustes_buffer_preset(),
    ajustes_cache_seek_mb(), ajustes_fonte_conferir_varias(), ajustes_fonte_tocar_conferindo(),
    ajustes_fonte_idioma_audio(), ajustes_fonte_ocultar(0), ajustes_fonte_ocultar(1), ajustes_fonte_ocultar(2) };
  _Static_assert(sizeof a == sizeof c->ajustes, "ajustes do preparo");
  memcpy(c->ajustes, a, sizeof a);
  const char *idioma = ajustes_fonte_idioma_audio() ? ling_audio() : "";
  snprintf(c->idioma, sizeof c->idioma, "%s", idioma ? idioma : "");
  snprintf(c->qualidade, sizeof c->qualidade, "%s", ajustes_qualidade());
  nv_perfil_sessao_destravar();
}
static int preparoContextoAtual(const FontePreparoContexto *c) {
  FontePreparoContexto agora, salvo = *c;
  preparoContexto(&agora);
  // Um resolvedor pode recusar o plano durante a propria escolha; essa
  // resposta faz parte da sessao, nao e uma mudanca de preferencia.
  agora.disponiveis = salvo.disponiveis = 0;
  // Uma busca nova invalida o transporte TLS antigo, mesmo com a mesma conta.
  return !memcmp(&salvo, &agora, sizeof agora);
}
typedef struct {
  _Atomic int estado;
  int tipo;
  int renovando;
  int resultado;
  Uint32 prazo;
  unsigned geracao;
  int depoisDe, tentativas, conferidas;
  int origemCurta;  // Capturada antes de iniciar o worker. -1 no prazo comum.
  int leve;         // rede fraca, com o filme tocando: so serve uma fonte leve.
  _Atomic int cancelarReserva;
  unsigned listaGeracao;
  FonteFalhaSessao *falha;
  DebridContexto debrid;
  int falhaEstado, servico, escolhida;
  uint64_t sessaoPerfil;
  unsigned preparoRodada;
  FontePreparoContexto contexto;
  int lembrada, catalogo, temporada, episodio, renovar;
  char id[80];
  char url[NV_MEDIA_URL_MAX];
  AddonsConsulta *consulta;
  Stream renovada;
  char tipoVod[16];
  GuiaVariante variantes[XT_VARIANTES_MAX];int nVariantes,nFontesVariantes;
  char varianteBase[NV_ADDON_URL_MAX],varianteTipo[16];
  Stream *fontesVariantes;
} FonteJob;
static FonteJob fonteJob;
static _Atomic unsigned preparoGeracao;
static int preparoRodando, preparoEspera, preparoLembradaPlay, preparoLembradaRod;
static struct {
  int tem, idx, lembrada, servico, linkRenovado, falhou;
  int catalogo, temporada, episodio, bufferTentou;
  unsigned lista, token, tokenDescartado;
  Uint32 quando;
  char alvo[64];
  FontePreparoContexto contexto;
  FonteFalhaSessao *falha;
} preparo;
static struct {
  int tem;
  char alvo[64];
  unsigned lista;
  Uint32 quando;
  FontePreparoContexto contexto;
} preparoUltimo;
// Só a posição da rota na lista e o contexto que a validou. Sem URL, token
// ou tentativa reservada. O Play ainda revalida a rota antes da rede.
static struct {
  int tem, indice, servico, total;
  unsigned lista, revisao, abas, disponiveis;
  uint64_t configuracao, sessaoPerfil;
  Uint32 quando;
  char alvo[64];
} preparoRota;
static int fonteDepoisDe, fonteRestantes; // pedido pendente; nunca mexer no job ativo
static unsigned fontePedidoGeracao;
typedef struct { uint64_t perfil; unsigned lista; } OrigemPedidoFonte;
static int fontePendenteTipo;
static int fontePendenteRenovando;
static unsigned fontePendenteGeracao;
static OrigemPedidoFonte fontePendenteOrigem;
static char fontePendenteId[80];
static int stalkerRenovando;

// WATCHDOG DE CANAL. A verificacao por fonte (stream_primeira_boa) custa ate
// ~20 s com candidatas mortas — medido no log: 4 delas estouraram o timeout e
// o canal abriu depois de 19 s de "carregando". Para TV ao vivo a lista do
// addon ja vem curada (FrostView manda FHD/HD/SD na ordem), entao o canal vai
// DIRETO para a primeira fonte e este par vigia: nao abriu em ~25 s ou o
// player marcou erro, tenta a proxima da lista sem pedir nada ao dono.
// Uma fonte classificada viva pode levar ~20 s ate o primeiro quadro; o watchdog
// de abertura tem folga para esse caso, limitado pelo teto absoluto abaixo.
// A folha foi aberta com um player ESPERANDO fonte (ajustes_fonte_manual).
// Serve para uma pergunta so: se ela fechar sem escolha, quem avisa o player?
// Sem isto, sair da folha com Voltar deixaria a tela em "carregando" para
// sempre — o pedido de fonte ja tinha sido consumido e ninguem mais viria.
static int    folhaParaTocar;
// Quantas renovacoes de link seguidas um canal de portal ganha antes de virar
// erro. Tres: um link que expirou renova na primeira; um portal fora do ar
// falha nas tres e para de tentar em ~36 s em vez de nunca.
#define CANAL_STALKER_TENTATIVAS 3
static int    stalkerTentativas;
static int    canalFonteIdx = -1;         // indice na lista de streams, -1 = fora
static NvLiveStall liveStall;             // vigia de trava do canal (livestall.h)
// Rota e cursor das tentativas da fonte atual (proxy de TS, #283).
static int    canalViaProxy;
static RotaTentativa canalPlano[ROTAHOST_TENTATIVAS];
static int canalPlanoN, canalPlanoIdx, canalTentativas, canalMemorizado;
static Uint32 canalFonteDesde;            // quando a fonte atual foi pedida
// So o automatico usa o fallback. Uma escolha manual e uma decisao explicita
// do dono e nao pode ser trocada por outra fonte por tras da tela.
static int    fonteVODAutomatica;
static int    fonteVODTentativas;
static int    fonteVODRetentou;
// O add-on de debrid pode entregar o link antes de o arquivo estar pronto.
// Uma espera por candidata, sem gastar outra vaga na politica de failover.
#define VOD_PREPARO_MS 6000u
static enum { PREPARO_LIVRE, PREPARO_ESPERANDO, PREPARO_REABERTO } vodPreparo;
static Uint32 vodPreparoDesde;
static int vodPreparoIndice;
static unsigned vodPreparoLista;
// Retomar pela fonte guardada em curso (tocarFonteGuardada); 0 = caminho normal.
static int    voltaAtiva;
static Stream voltaFonte;  // fonte aberta fora da lista; vive alem da conferencia
static int    guardadaTocando;  // o player esta com a fonte guardada (vigiarTravadaGuardada)
// O episodio que o Next abriu buscando (sem preparo): a escolha dele pensa
// primeiro no bingeGroup da fonte que tocava (escolhaDoNext).
static char buscaNextAlvo[64];
static int  fonteNextManualIdx = -1;
static Uint32 voltaDesde;
static Uint32 fonteVODDesde;
static Uint32 fonteManualDesde;   // OK na folha de Fontes: prazo ate o primeiro quadro
#ifdef NV_TPK
/* "The source didn't respond in time" shown by the manual-pick deadline
 * (owner 24/11/2026): when, which source, and the position once it plays
 * (-1 = not playing yet). The card goes when the video is really moving. */
static Uint32 erroPrazoEm;
static int erroPrazoIdx = -1;
static double erroPrazoBase = -1;
#endif
static FonteFalhaSessao *fonteFalha;
static unsigned fonteFalhaLista;
static int fonteFalhaEsperando, fonteFalhaN;
// O slot do worker pode ter outro dono quando a UI consumir a resposta.
static OrigemPedidoFonte fonteRespostaOrigem;
static int temRespostaVOD;
// A espera entre lotes (aguardandoFonte 1 depois de um lote que nao serviu)
// continua o MESMO pedido: a proxima decisao usa a sessao de quem apertou
// Play. Uma primeira busca nao tem origem e le a sessao corrente.
static OrigemPedidoFonte fonteParcialOrigem;
static int fonteParcial;
static void largarFonteParcial(void) {
  // O piso de crescimento pertence a esta espera, nunca ao pedido seguinte.
  if (fonteParcial) fonteParcial = autoEsperaN = 0;
}
static int fonteFalhaAutoHealMotivo;
// Este pedido prefere uma fonte mais leve, que caiba na rede, com o 5.1 dela.
static int fonteLeve, fonteLeveAgora;
static int fonteLeveAntes;   // o que valia para a fonte que segue tocando durante a conferencia
static unsigned fonteLevePedido;
// A falha real que esgotou a fila no worker: o cartao mostra ela, e nao um
// palpite sobre a lista (cache do debrid, conta sem plano).
static int fonteEsgotadaMotivo;
static int falhaVODOrientada;
// O motivo 2 tambem vale para o prazo normal. So a troca antecipada
// exige que a fonte que sobreviveu as sondas preserve a qualidade.
static int fonteCurtaOrigem = -1;
static unsigned fonteCurtaLista, fonteCurtaPedido;
static NvPerfilSessao fonteCurtaPerfil;
// A sonda do prazo curto não abre um segundo player. O primeiro continua
// recebendo dados até a confirmação da troca na mesma iteração da UI.
static int fonteCurtaMantida, fonteCurtaServico;
static Uint32 fonteCurtaDesde;
static char fonteCurtaUrl[NV_MEDIA_URL_MAX];
static void limparTrocaCurta(void) {
  fonteCurtaOrigem = -1;
  fonteCurtaMantida = 0;
  fonteCurtaUrl[0] = 0;
}
static int trocaCurtaPendente(void) {
  return fonteCurtaOrigem >= 0 && fonteCurtaPedido == fontePedidoGeracao;
}
// O pedido em curso quer uma fonte leve. Com fonteCurtaMantida, o filme atual
// segue tocando ate a nova passar na conferencia.
static int leveNoPedido(void) { return fonteLeve && fonteLevePedido == fontePedidoGeracao; }
static int fonteFalhaManual = -1;
static double fonteFalhaPos = -1.0;
static int vodRenovou;
static Uint32 vodRenovandoDesde;
static double vodRenovarPos;
// TOCAR ENQUANTO CONFERE (fonteantecipa.h): a candidata que o player abriu antes
// do veredito da conferencia (-1 = nenhuma) e o que valia antes de abrir, para
// desfazer sem perder a conta das tentativas.
static int    antAberta = -1;
static int    antPreAuto, antPreTent;
static Uint32 antPreDesde;
// QUEDA DA INTERNET DEPOIS DE ABRIR (segurarQuedaInternet).
#define QUEDA_VEREDITO_MS 25000u   // duas voltas da pergunta, com a conexao morta na primeira
static enum { QUEDA_NAO, QUEDA_PERGUNTANDO, QUEDA_SEM_INTERNET, QUEDA_DA_FONTE } queda;
static Uint32 quedaDesde;
static double quedaPos;
static char quedaUrl[NV_MEDIA_URL_MAX];
static unsigned quedaRespostas;
static int quedaPausada;   // a pessoa tinha pausado: a volta reabre pausada
// Esta fonte ja tocou nesta reproducao. video_fonte_tocou so existe na LG, e uma
// reabertura da mesma fonte o zera; este so zera quando entra outra fonte.
static int vodTocou;
static double vodTocouPos = -1.0, vodTocouSeg;
// A fonte da sessao era do automatico (tambem a escolhida a mao com a politica
// ligada) quando a lista foi recarregada: a travada dela continua trocando.
static int guardadaAutomatica;
static void vodTocouZerar(void) { vodTocou = quedaPausada = guardadaAutomatica = 0; vodTocouPos = -1.0; vodTocouSeg = 0.0; }
static void limparFonteVOD(void);
static void encerrarPedidoVencido(void);
static void desfazerAntecipada(const char *porque);
static int guiaVodIdx;   // o titulo que o Guia mandou tocar (V-19), mais abaixo
static int tocarParteGuardada(void);   // partes.h, mais abaixo
static int senseTentarAutoHeal(int motivo);
static int senseTentarAutoHealEsgotamento(int estado, int motivo);
static void senseEscalarErroVOD(int motivo);
// SO RESTA OUTRO CORTE (streams.h): a pergunta na ilha do player, ou a folha no
// Manual. `outroCorteResolvido` avisa quem chamou o Sense que ele ja resolveu.
static struct { NvPerfilSessao perfil; unsigned lista; int motivo; } outroCorte;
static int outroCorteResolvido;
static int restaOutroCorte(void);
static int resolverOutroCorte(int motivo);
static void avisarOutroCorte(void);
static void concluirProximaVOD(int resultado, int conferidas, unsigned lista);
static void senseAvancarConserto(Uint32 agora);
static void senseCancelarConserto(void);
static int farolExecutarAcaoApp(int acao, int persistir);
static void farolReabrirMesmaFonte(void);
static Uint32 inicioPrazoFonte(void);
static double posicaoRecuperacaoVOD(double pos, int falhou);
static int esperarRecuperacaoVOD(void);
static void avisarTrocaVOD(int silenciosa);
static void retentarFonteTocada(const char *url);
// FONTE PROVOU TOCAR: a posicao andou >= 2 s reais nesta candidata, seja qual for
// a duracao da midia e o estado de aguardandoFonte (automatica, manual, aberta
// antes do veredito). E a UNICA porta da marca de fonte morta: so se grava com
// ela falsa (marcarFonteMorta) e ela verdadeira apaga a marca. Pulos de posicao
// (retomada, seek) nao contam: so passos curtos entre quadros.
static int    provaAtual = -1, provaTocou, provaLimpa;
static unsigned provaGeracao;
static double provaPos = -1, provaSeg;
static void provaZerar(void) {
  provaAtual = -1; provaTocou = provaLimpa = 0; provaPos = -1; provaSeg = 0;
}
static int fonteProvouTocar(void) {
  double p;
  if (provaAtual != stream_atual() || provaGeracao != stream_lista_geracao()) {
    provaZerar();
    provaAtual = stream_atual(); provaGeracao = stream_lista_geracao();
  }
  if (provaTocou || !player_aberto() || player_id_canal()[0] || !video_pronto()) return provaTocou;
  p = video_pos();
  if (provaPos >= 0 && p > provaPos && p - provaPos <= 5.0) provaSeg += p - provaPos;
  provaPos = p;
  if (provaSeg >= 2.0) provaTocou = 1;
  return provaTocou;
}
static void marcarFonteMorta(int indice) {
  if (fonteProvouTocar()) stream_automatico_excluir(indice);
  else stream_vod_falhou(indice);
}
static void bingeDaFonteAtual(void);
// A fonte que vai para o player e outra candidata: a prova recomeca.
static void definirFonteVOD(const char *url) {
  if (stream_url_eh_nzb(url)) { player_erro_fonte(); return; }
  fonteVODRetentou = 0;
  guardadaTocando = 0;
  queda = QUEDA_NAO; vodTocouZerar();
  vodPreparo = PREPARO_LIVRE;
  vodRenovou = 0;
  bingeDaFonteAtual();
#if defined(NV_ANDROID) && NV_QUALIDADE_ADAPTAVEL
  if (!fonteLeve) video_rede_fraca(NULL);   // a marca e da fonte leve, nao da proxima
#endif
  provaZerar(); player_definir_fonte(url);
  // The early TorBox lookup at Play (tbabrir.h): the item is known if this
  // file never shows a picture. Nothing for a source that is not TorBox's.
  { const Stream *s = stream_atual() >= 0 ? stream_item(stream_atual()) : NULL;
    if (s && url && !strcmp(s->url, url)) tbabrir_procurar_cedo(s, "Play"); }
}
#define CANAL_FONTE_PRAZO_MS 25000
// PRAZO CURTO para fonte que JA PROVOU estar ruim. A conferencia de playlist
// (stream_canal_primeira_viva) classifica cada candidata antes de tocar; quando
// a escolhida e apenas "muda" — nao devolveu a playlist em 3 s — dar a ela os
// mesmos 25 s de uma fonte sadia e somar espera sobre espera. MEDIDO na LG num
// canal fora do ar, antes do aumento: 3 s de conferencia + 12 s de watchdog
// POR FONTE. A fonte VIVA recebe 25 s, pois pode levar ~20 s ate o quadro.
#define CANAL_FONTE_PRAZO_MUDA_MS 4000
// TRAVA DEPOIS DE ABRIR. Um canal ao vivo com 12 s de imagem congelada ja
// perdeu — ao contrario de um filme, nao ha nada para recuperar esperando: o
// que passou, passou. O prazo de trava continua em 12 s (independente dos
// 25 s de abertura): um pico de rede que enche o buffer de novo
// termina MUITO antes disso, entao o que sobrevive a 12 s nao e pico, e fonte
// morta. Baixar mais arrisca trocar de fonte num engasgo que ia passar.
#define CANAL_TRAVA_MS 12000
#define CANAL_ABRE_TETO_MS 45000   // com buffer cheio e sem quadro; ver o watchdog
// DADO CHEGANDO E DECODER MUDO, so no Xtream (#158). Nos registros 6311/6314
// (LG C4, webOS 11.2) e 6362/6372 (outra TV, outro provedor) o bufferRange
// subia (9 s, 36 s) sem NENHUM videoInfo, e o teto de 45 s acima era o unico
// prazo: 45 s por formato antes de tentar o outro, e o cartao de erro saia e
// era tirado de novo pelo "voltou a entregar". Nas TVs que tocam o mesmo tipo
// de canal o videoInfo chega ~3 s depois do resourceInfo (registro 7005:
// loadCompleted em 7,9 s). 15 s e o quintuplo disso. So Xtream: o caso
// medido de "abre devagar" (Meu Futebol, 18/09, 20 s ate o quadro) e de
// addon e fica com o teto longo de sempre.
#define CANAL_SEM_DECODER_MS 15000

static PerfilDados perfilPendente;
static int perfilSucesso;
static int perfilSemAtiv;
static unsigned perfilPendenteT9;
static int perfilPendentePerfil, perfilPendenteServico, perfilPendenteAno, perfilPendenteMes;
static unsigned long long perfilSimklCredencial;
static _Atomic int perfilCarga; // 0=ocioso, 1=rede, 2=snapshot pronto
static _Atomic unsigned perfilGeracao = 1;
static pthread_mutex_t perfilTrava = PTHREAD_MUTEX_INITIALIZER;
typedef struct { unsigned geracao; unsigned geracaoT9; int perfil; int servico; int ano; int mes; char conta[96]; int logado; } PerfilPedido;
static void *carregarPerfil(void *u) {
  PerfilPedido *pedido=u;
  PerfilDados novo={0};
  int sucesso=0, semAtiv=0;
  unsigned long long skCredencial=0;
  time_t agTs = time(NULL);
  struct tm tmAg;
  int mesAtualPedido = 1;
  if (pedido->ano > 0 && pedido->mes >= 1 && pedido->mes <= 12 && localtime_r(&agTs, &tmAg)) {
    mesAtualPedido = (pedido->ano == tmAg.tm_year + 1900 && pedido->mes == tmAg.tm_mon + 1);
  }
  // Fonte unificada do perfil: o Diario agrega Trakt, Simkl, cofre e
  // atividade desta TV, preservando nome e avatar do perfil ativo.
  int okDiario = (pedido->ano > 0 && pedido->mes >= 1 && pedido->mes <= 12)
               ? diario_perfil_dados_mes(pedido->perfil, pedido->ano, pedido->mes, &novo, (long long)agTs)
               : diario_perfil_dados(pedido->perfil, &novo, (long long)agTs);
  if(okDiario){
    const ContaPerfil *cp=perfis_item_ativo();
    if(cp){
      if(cp->nome[0]) snprintf(novo.nome,sizeof novo.nome,"%s",cp->nome);
      if(cp->avatarUrl[0]) snprintf(novo.avatar,sizeof novo.avatar,"%s",cp->avatarUrl);
    }
    sucesso=1;
  } else if (mesAtualPedido) {
    // Fallback para Trakt/Simkl quando o Diario ainda nao tem entradas locais.
    if (trakt_ativo()) sucesso=trakt_perfil(&novo);
    if (!sucesso && simkl_ativo()) {
      skCredencial=simklauth_credencial_copiar(NULL,0);
      sucesso=simkl_perfil(&novo);
    }
    if(sucesso){
      const ContaPerfil *cp=perfis_item_ativo();
      if(cp){
        if(!novo.nome[0] && cp->nome[0]) snprintf(novo.nome,sizeof novo.nome,"%s",cp->nome);
        if(!novo.avatar[0] && cp->avatarUrl[0]) snprintf(novo.avatar,sizeof novo.avatar,"%s",cp->avatarUrl);
      }
    }
  } else {
    semAtiv = 1;
  }
  pthread_mutex_lock(&perfilTrava);
  // A troca de conta/perfil invalida a resposta — entrar ou sair da conta
  // tambem, pois muda o dono do Diario. O worker termina, mas nunca publica
  // uma identidade antiga nem deixa um snapshot obsoleto na fila. Pedido
  // feito deslogado continua valendo se a sessao seguir deslogada: a tela
  // mostra o Diario local (ou o estado desconectado) em vez de carregar
  // para sempre — exigir sessao_logada() aqui deixava perfilCarga presa.
  if(pedido->geracao==atomic_load_explicit(&perfilGeracao,memory_order_acquire) &&
     atomic_load_explicit(&perfilCarga,memory_order_relaxed)==1 &&
     sessao_logada()==pedido->logado &&
     perfis_ativo()==pedido->perfil && !strcmp(sessao_usuario(),pedido->conta)){
    perfilSucesso=sucesso;
    perfilSemAtiv=semAtiv;
    perfilPendenteT9=pedido->geracaoT9;
    perfilPendentePerfil=pedido->perfil;
    perfilPendenteServico=pedido->servico;
    perfilPendenteAno=pedido->ano;
    perfilPendenteMes=pedido->mes;
    perfilSimklCredencial=skCredencial;
    if(sucesso) perfilPendente=novo;
    atomic_store_explicit(&perfilCarga,2,memory_order_release);
  }
  pthread_mutex_unlock(&perfilTrava);
  free(pedido);
  return NULL;
}
static void encerrarSocialDoPerfil(void);
static void celebracaoSaiuDoPlayer(void);
static void invalidarPerfil(void) {
  encerrarSocialDoPerfil();
  retomamorna_cancelar(); cacheboost_backend_quadro(0);
  player_descartar_retido();
  cacheboost_backend_descartar();   // #492: o trecho guardado do ultimo titulo era do perfil anterior
  ilhacart_esquecer_vivo();
  home_retomar_esquecer();
  atomic_fetch_add_explicit(&perfilGeracao,1,memory_order_acq_rel);
  atomic_store_explicit(&perfilCarga,0,memory_order_release);
  pthread_mutex_lock(&perfilTrava);memset(&perfilPendente,0,sizeof perfilPendente);perfilSucesso=0;pthread_mutex_unlock(&perfilTrava);
  perfil_definir_dados(NULL);
}
static void pedirPerfil(void) {
  pthread_t t;
  int ano = 0, mes = 0;
  int serv = perfil_servico_atual();
  int perf = perfis_ativo();
  unsigned t9;
  PerfilPedido *pedido;
  perfil_definir_carregando(1);
  perfil_mes_selecionado(&ano, &mes);
  t9 = perfil_geracao_t9();
  pedido=calloc(1,sizeof *pedido);
  if(!pedido){
    atomic_store(&perfilCarga,0);
    perfil_definir_estado_pedido(PERFIL_ESTADO_ERRO, "Não foi possível iniciar a consulta. Tente novamente.",
                                 perf, serv, ano, mes, t9);
    return;
  }
  pedido->geracao=atomic_fetch_add_explicit(&perfilGeracao,1,memory_order_acq_rel)+1u;
  pedido->geracaoT9=t9;
  pedido->perfil=perf;
  pedido->servico=serv;
  pedido->ano=ano;
  pedido->mes=mes;
  pedido->logado=sessao_logada();
  snprintf(pedido->conta,sizeof pedido->conta,"%s",sessao_usuario());
  atomic_store_explicit(&perfilCarga,1,memory_order_release);
  if (pthread_create(&t, NULL, carregarPerfil, pedido) == 0) pthread_detach(t);
  else {
    free(pedido);
    atomic_store(&perfilCarga,0);
    perfil_definir_estado_pedido(PERFIL_ESTADO_ERRO, "Não foi possível iniciar a consulta. Tente novamente.",
                                 perf, serv, ano, mes, t9);
  }
}

// A verificacao faz uma requisicao por fonte candidata e bloqueia; num fio
// proprio a tela segue em 60fps mostrando "Abrindo fonte".
static void *escolherFonte(void *u) {
  FonteJob *job = u;
  debrid_contexto_entrar(&job->debrid);
  // Ate 8: numa lista tipica de 12, as primeiras costumam ser do mesmo
  // provedor e falham juntas quando o arquivo nao esta em cache. Testar poucas
  // devolvia "nenhuma fonte serve" com fontes boas logo adiante. Sao 8 NO
  // MAXIMO e uma por vez, parando na primeira que serve; com "Primeira da
  // lista" streams.c reduz para 1 (issue #130).
  job->resultado = nv_perfil_fonte_atual(job->sessaoPerfil) &&
      job->listaGeracao == stream_lista_geracao()
      ? stream_primeira_boa_sessao(8, job->sessaoPerfil) : -1;
  debrid_contexto_sair();
  atomic_store_explicit(&job->estado, FJOB_DONE, memory_order_release);
  return NULL;
}
static void *escolherFonteNextManual(void *u) {
  FonteJob *job = u;
  debrid_contexto_entrar(&job->debrid);
  job->resultado = nv_perfil_fonte_atual(job->sessaoPerfil) &&
      job->listaGeracao == stream_lista_geracao()
      ? stream_verificar_indice_sessao(job->escolhida, job->sessaoPerfil) : -1;
  debrid_contexto_sair();
  atomic_store_explicit(&job->estado, FJOB_DONE, memory_order_release);
  return NULL;
}
// O MESMO PARA CANAL, fora do fio de desenho. stream_canal_primeira_viva
// cria os fios da sonda e os JOINTA — e era chamada direto do laco de
// desenho: cada canal aberto no guia custava ate CANAL_PRAZO_S (3 s) de tela
// parada, medido na C9 do dono (21/09/2026: `upd=3012` em todo canal, "o
// guia fica travando"). O prazo do watchdog e decidido aqui tambem, com a
// classe da escolhida, e lido pelo laco quando fonteEscolhida deixa de ser -2.
static Uint32 canalFontePrazo;
static int fonteJobCancelado(void *u);
static void *escolherProximaVOD(void *u) {
  FonteJob *job = u;
  debrid_contexto_entrar(&job->debrid);
  job->resultado = !fonteJobCancelado(job)
      ? stream_verificar_proxima_vod_pedido(job->depoisDe, job->tentativas, &job->conferidas,
                                           job->sessaoPerfil, job->listaGeracao,
                                           job->leve ? 4 : job->origemCurta >= 0 ? 1 : job->origemCurta == -3 ? 3 : job->origemCurta == -2 ? 2 : 0,
                                           fonteJobCancelado, job) : -1;
  debrid_contexto_sair();
  atomic_store_explicit(&job->estado, FJOB_DONE, memory_order_release);
  return NULL;
}
static int fonteJobCancelado(void *u) {
  FonteJob *job = u;
  if (job->origemCurta >= 0 && atomic_load_explicit(&job->cancelarReserva, memory_order_acquire)) return 1;
  if (job->tipo == FJOB_RENOVAR_VOD && (Sint32)(SDL_GetTicks() - job->prazo) >= 30000) return 1;
  if (!nv_perfil_fonte_atual(job->sessaoPerfil)) return 1;
  if (job->tipo == FJOB_PREPARO || job->tipo == FJOB_PREPARO_FALHA)
    return job->preparoRodada != atomic_load_explicit(&preparoGeracao, memory_order_acquire);
  return job->geracao != atomic_load_explicit(&stalkerGeracao, memory_order_acquire);
}
static void *renovarFonteVod(void *u) {
  FonteJob *job = u;
  debrid_contexto_entrar(&job->debrid);
  job->resultado = stream_vod_renovar(job->consulta, job->id, job->tipoVod,
      job->depoisDe, job->listaGeracao, fonteJobCancelado, job, &job->renovada)
      ? job->depoisDe : -1;
  debrid_contexto_sair();
  atomic_store_explicit(&job->estado, FJOB_DONE, memory_order_release);
  return NULL;
}
static void *escolherFonteFalha(void *u) {
  FonteJob *job = u;
  debrid_contexto_entrar(&job->debrid);
  if (job->renovar) {
    job->resultado = stream_falha_renovar(job->escolhida, job->listaGeracao, job->servico,
                       fonteJobCancelado, job, job->url, sizeof job->url)
                       ? job->escolhida : -1;
    job->falhaEstado = job->resultado >= 0 ? FONTEFALHA_PROXIMA : FONTEFALHA_FIM;
    if (job->resultado >= 0 && job->falha)
      fontefalha_url_registrar(job->falha, job->url);
    else if (job->falha && !fonteJobCancelado(job)) {
      // A mesma rota expirou/falhou ao renovar. A proxima continua a sessao
      // preparada, sem devolver as vagas nem repetir os pares anteriores.
      job->falhaEstado = stream_falha_verificar(job->falha, job->listaGeracao, -1,
                          fonteJobCancelado, job, &job->resultado, &job->servico,
                          job->url, sizeof job->url);
    } else if (!job->falha && !fonteJobCancelado(job))
      job->resultado = stream_primeira_boa_sessao(8, job->sessaoPerfil);
  } else job->falhaEstado = stream_falha_verificar_pedido(job->falha, job->listaGeracao, job->escolhida,
                      fonteJobCancelado, job, &job->resultado, &job->servico,
                      job->url, sizeof job->url, job->leve ? FONTE_LEVE_SO : job->origemCurta);
  debrid_contexto_sair();
  atomic_store_explicit(&job->estado, FJOB_DONE, memory_order_release);
  return NULL;
}
static void *escolherFonteCanal(void *u) {
  FonteJob *job = u;
  int e;
  e = perfis_fonte_atual(job->sessaoPerfil) ? stream_canal_primeira_viva_sessao(8, job->sessaoPerfil) : -1;
  job->prazo = (e >= 0 && !stream_canal_prazo_longo(e))
                  ? CANAL_FONTE_PRAZO_MUDA_MS : CANAL_FONTE_PRAZO_MS;
  // -1 so acontece quando TODAS responderam dizendo que nao tem segmento.
  // Ai nao ha o que tentar, mas a primeira da lista com o watchdog ainda e
  // melhor que uma tela de erro sem nenhuma tentativa.
  if (e < 0 && perfis_fonte_atual(job->sessaoPerfil)) e = stream_automatico_canal();
  job->resultado = e;
  atomic_store_explicit(&job->estado, FJOB_DONE, memory_order_release);
  return NULL;
}
/* Resolve a UI-thread snapshot; network workers never read the guide arrays. */
static void *escolherVariantes(void *u) {
  FonteJob *job=u;Stream *all=NULL;int count=0;
  for(int i=0;i<job->nVariantes&&!fonteJobCancelado(job);i++){
    GuiaVariante *v=&job->variantes[i];Stream *found=NULL;int n=0;
    if(stalker_e_id(v->id)){
      found=calloc(1,sizeof *found);
      if(found&&stalker_resolver_sessao(v->id,found->url,sizeof found->url,job->sessaoPerfil)){
        snprintf(found->provedor,sizeof found->provedor,"stalker");found->fileIdx=-1;n=1;
      }
    }else n=addons_consultar_sessao(v->id,job->varianteTipo,job->varianteBase,4,fonteJobCancelado,job,&found,job->sessaoPerfil);
    if(n>0&&n<=4096-count){
      Stream *next=realloc(all,(size_t)(count+n)*sizeof *next);
      if(next){all=next;for(int k=0;k<n;k++){
        snprintf(found[k].canalVariante,sizeof found[k].canalVariante,"%s",v->id);
        char label[192];snprintf(label,sizeof label,"%.100s · %.80s",v->nome,found[k].rotulo);
        snprintf(found[k].rotulo,sizeof found[k].rotulo,"%s",label);
      }memcpy(all+count,found,(size_t)n*sizeof *found);count+=n;}
    }
    free(found);
  }
  job->fontesVariantes=all;job->nFontesVariantes=count;job->resultado=count?0:-1;
  atomic_store_explicit(&job->estado,FJOB_DONE,memory_order_release);return NULL;
}
static void *escolherFonteStalker(void *u) {
  FonteJob *job = u;
  char url[NV_MEDIA_URL_MAX];
  int ok = perfis_fonte_atual(job->sessaoPerfil) && (m3u_e_id(job->id)
    ? m3u_resolver_sessao(job->id, url, sizeof url, job->sessaoPerfil, job->renovando)
    : stalker_resolver_sessao(job->id, url, sizeof url, job->sessaoPerfil));
  // O worker publica somente no seu job. O consumidor confere a geracao e o
  // id depois do acquire; nenhuma resposta velha toca o mailbox da sessao
  // corrente.
  snprintf(job->url, sizeof job->url, "%s", ok ? url : "");
  job->resultado = ok ? 0 : -1;
  atomic_store_explicit(&job->estado, FJOB_DONE, memory_order_release);
  return NULL;
}
static unsigned novaGeracaoFonte(void) {
  temRespostaVOD = 0;
  largarFonteParcial();
  return atomic_fetch_add_explicit(&stalkerGeracao, 1, memory_order_acq_rel) + 1;
}
static void limparFontePendente(void) {
  fontePendenteTipo = FJOB_NONE;
  fontePendenteRenovando = 0;
  fontePendenteGeracao = 0;
  fontePendenteOrigem = (OrigemPedidoFonte){0};
  fontePendenteId[0] = 0;
}
static void limparFonteVOD(void) {
  fontefalha_sessao_liberar(fonteFalha); fonteFalha = NULL;
  temRespostaVOD = 0;
  largarFonteParcial();
  fonteFalhaEsperando = fonteFalhaN = 0;
  fonteFalhaAutoHealMotivo = fonteEsgotadaMotivo = 0;
  limparTrocaCurta(); fonteCurtaDesde = 0;
  fonteFalhaManual = -1;
  fonteFalhaPos = -1.0; fonteFalhaLista = 0;
  fonteLeve = 0;
  vodRenovou = 0; vodRenovandoDesde = 0;
  antAberta = -1;
  fonteVODAutomatica = 0;
  voltaAtiva = guardadaTocando = 0;
  memset(&voltaFonte, 0, sizeof voltaFonte);
#ifdef NV_ANDROID
  stream_contexto_guardado(NULL);
#endif
  buscaNextAlvo[0] = 0;
  fonteNextManualIdx = -1;
  fonteVODTentativas = 0;
  fonteVODRetentou = 0;
  vodPreparo = PREPARO_LIVRE;
  provaZerar();
  fonteVODDesde = 0;
  fonteManualDesde = 0;
  queda = QUEDA_NAO; vodTocouZerar();
  player_definir_tentativa(0, 0);
  // Fonte limpa, fluxo novo: o pedido do Guia nao vale para a proxima lista.
  guiaVodIdx = -1;
}
static int jobDeTrocaVOD(int tipo) {
  return tipo == FJOB_FALHA || tipo == FJOB_PROXIMA_VOD;
}
static int jobDeEntradaVOD(int tipo) {
  return tipo == FJOB_ADDON || tipo == FJOB_NEXT_MANUAL;
}
static OrigemPedidoFonte origemPedidoFonte(void) {
  return (OrigemPedidoFonte){nv_perfil_sessao_ler(), stream_lista_geracao()};
}
static int iniciarFonteJob(int tipo, unsigned geracao, const char *id, int renovando,
                           OrigemPedidoFonte origem) {
  FonteJob *job = &fonteJob;
  if (fioFonteVivo || atomic_load_explicit(&job->estado, memory_order_acquire) != FJOB_IDLE)
    return 1; // single-flight: o chamador agenda e o polling inicia depois
  job->tipo = FJOB_NONE;
  job->renovando = 0;
  job->resultado = -1;
  job->prazo = 0;
  job->geracao = 0;
  job->id[0] = 0;
  job->url[0] = 0;
  job->tipo = tipo;
  job->renovando = renovando;
  job->geracao = geracao;
  job->depoisDe = fonteDepoisDe;
  job->tentativas = fonteRestantes;
  job->conferidas = 0;
  atomic_store_explicit(&job->cancelarReserva, 0, memory_order_relaxed);
  job->listaGeracao = origem.lista;
  job->sessaoPerfil = origem.perfil;
  job->leve = jobDeTrocaVOD(tipo) && trocaCurtaPendente() && leveNoPedido();
  // Um pedido que aguardou o slot continua pertencendo a lista de origem.
  job->origemCurta = jobDeTrocaVOD(tipo) && trocaCurtaPendente() ? fonteCurtaOrigem
                     : jobDeTrocaVOD(tipo) && fonteFalhaAutoHealMotivo && fonteLeve ? -3   // uma que caiba na rede
                     : jobDeTrocaVOD(tipo) && fonteFalhaAutoHealMotivo == 4 ? -2 : -1;   // -2: rede lenta
  if (job->origemCurta >= 0 && (job->listaGeracao != fonteCurtaLista ||
      !nv_perfil_fonte_mesma(job->sessaoPerfil, fonteCurtaPerfil) || stream_atual() != job->origemCurta ||
      (tipo == FJOB_PROXIMA_VOD && job->depoisDe != job->origemCurta))) return -1;
  memset(&job->debrid, 0, sizeof job->debrid);
  debrid_contexto_capturar(&job->debrid);
  job->falha = NULL; job->falhaEstado = FONTEFALHA_FIM;
  job->servico = FONTEFALHA_DIRETA;
  job->escolhida = tipo == FJOB_NEXT_MANUAL ? fonteNextManualIdx : fonteFalhaManual;
  job->renovar = 0;
  job->preparoRodada = 0;
  job->consulta = NULL;
  job->fontesVariantes=NULL;job->nFontesVariantes=job->nVariantes=0;
  if(tipo==FJOB_VARIANTES){
    job->nVariantes=guia_variantes(id,job->variantes,XT_VARIANTES_MAX);
    snprintf(job->varianteBase,sizeof job->varianteBase,"%s",guia_canal_origem());
    snprintf(job->varianteTipo,sizeof job->varianteTipo,"%s",guia_canal_tipo());
  }
  if (tipo == FJOB_RENOVAR_VOD) {
    const CatItem *c = cat_item(player_indice());
    if (!c || !(job->consulta = addons_consulta_capturar())) return -1;
    snprintf(job->tipoVod, sizeof job->tipoVod, "%s", c->tipo);
    job->prazo = vodRenovandoDesde;
  }
  if (tipo == FJOB_FALHA) {
    if (!fonteFalha || fonteFalhaLista != job->listaGeracao ||
        !(job->falha = fontefalha_sessao_clonar(fonteFalha))) return -1;
  }
  if (tipo == FJOB_PREPARO || tipo == FJOB_PREPARO_FALHA) {
    preparoContexto(&job->contexto);
    job->preparoRodada = atomic_load_explicit(&preparoGeracao, memory_order_acquire);
    job->lembrada = preparoLembradaRod;
    job->catalogo = detail_indice(); job->temporada = job->episodio = 0;
    detail_ep_foco(&job->temporada, &job->episodio);
    const Stream *s = preparo.tem ? stream_item(preparo.idx) : NULL;
    job->renovar = preparo.tem && !preparo.falhou && preparo.lista == job->listaGeracao &&
                   preparo.lembrada == job->lembrada && s && s->infoHash[0] &&
                   stream_filtro_permite(s) &&
                   preparoContextoAtual(&preparo.contexto) && id && !strcmp(preparo.alvo, id);
    job->escolhida = job->renovar ? preparo.idx : -1;
    if (job->renovar) job->servico = preparo.servico;
    if (tipo == FJOB_PREPARO_FALHA) {
      // Cada worker e dono da sua sessao; o Play recebe este mesmo estado
      // depois da rede, incluindo candidatas recusadas e vagas consumidas.
      int continuar = preparo.tem && preparo.falha && preparo.lista == job->listaGeracao &&
                      preparo.lembrada == job->lembrada && preparoContextoAtual(&preparo.contexto) &&
                      id && !strcmp(preparo.alvo, id);
      FonteFalhaSessao *base = continuar ? preparo.falha :
          fontefalha_sessao_nova(&job->contexto.politica, job->contexto.disponiveis, job->lembrada);
      job->falha = fontefalha_sessao_clonar(base);
      if (!continuar) fontefalha_sessao_liberar(base);
      if (!job->falha) return -1;
    }
  }
  if (id) snprintf(job->id, sizeof job->id, "%s", id);
  if (!nv_perfil_fonte_atual(job->sessaoPerfil) ||
      ((tipo == FJOB_PREPARO || tipo == FJOB_PREPARO_FALHA) &&
       !nv_perfil_fonte_mesma(job->contexto.sessaoPerfil, job->sessaoPerfil))) {
    fontefalha_sessao_liberar(job->falha); job->falha = NULL;
    addons_consulta_liberar(job->consulta); job->consulta = NULL;
    return -1;
  }
  atomic_store_explicit(&job->estado, FJOB_RUNNING, memory_order_release);
  if (pthread_create(&fioFonte, NULL,
                     tipo == FJOB_VARIANTES ? escolherVariantes :
                     tipo == FJOB_RENOVAR_VOD ? renovarFonteVod :
                     tipo == FJOB_STALKER ? escolherFonteStalker :
                     tipo == FJOB_CANAL ? escolherFonteCanal :
                     (tipo == FJOB_FALHA || tipo == FJOB_PREPARO_FALHA || job->renovar) ? escolherFonteFalha :
                     tipo == FJOB_PROXIMA_VOD ? escolherProximaVOD :
                     tipo == FJOB_NEXT_MANUAL ? escolherFonteNextManual : escolherFonte,
                     job) != 0) {
    atomic_store_explicit(&job->estado, FJOB_IDLE, memory_order_release);
    fontefalha_sessao_liberar(job->falha); job->falha = NULL;
    addons_consulta_liberar(job->consulta); job->consulta = NULL;
    return -1;
  }
  fioFonteVivo = 1;
  return 0;
}
static int pedirFonteJobNaOrigem(int tipo, unsigned geracao, const char *id, int renovando,
                                 OrigemPedidoFonte origem) {
  // Toda escolha de VOD abre uma rodada nova da fonte aberta antes do veredito.
  if (tipo == FJOB_ADDON || tipo == FJOB_PREPARO || tipo == FJOB_PROXIMA_VOD) fa_nova_rodada();
  int r = iniciarFonteJob(tipo, geracao, id, renovando, origem);
  if (r == 1) {
    fontePendenteTipo = tipo;
    fontePendenteRenovando = renovando;
    fontePendenteGeracao = geracao;
    fontePendenteOrigem = origem;
    snprintf(fontePendenteId, sizeof fontePendenteId, "%s", id ? id : "");
    return 1;
  }
  if (r < 0) return -1;
  return 0;
}
static int pedirFonteJob(int tipo, unsigned geracao, const char *id, int renovando) {
  OrigemPedidoFonte origem = fonteParcial && (jobDeEntradaVOD(tipo) || tipo == FJOB_FALHA)
      ? fonteParcialOrigem : origemPedidoFonte();
  int r = pedirFonteJobNaOrigem(tipo, geracao, id, renovando, origem);
  // FJOB_FALHA tambem inicia a reproducao com politica ativa, antes de qualquer troca.
  if (r < 0 && (jobDeEntradaVOD(tipo) || tipo == FJOB_FALHA) &&
      !nv_perfil_fonte_atual(origem.perfil))
    encerrarPedidoVencido();
  return r;
}
static int adotarPoliticaFonte(FonteFalhaSessao *sessao, int manual) {
  limparTrocaCurta();
  fonteFalhaAutoHealMotivo = 0;
  fontefalha_sessao_liberar(fonteFalha); fonteFalha = sessao;
  fonteFalhaLista = stream_lista_geracao(); fonteFalhaPos = -1.0;
  fonteFalhaEsperando = fonteFalhaN = 0; fonteFalhaManual = manual;
  return fonteFalha != NULL;
}
static int iniciarPoliticaFonte(int preferida, int manual) {
  FonteFalhaConfig cfg;
  unsigned disponiveis = 0;
  fontefalha_config(&cfg);
  for (int servico = 0; servico < DEBRID_N; servico++)
    if (debrid_servico_disponivel(servico)) disponiveis |= 1u << servico;
  return adotarPoliticaFonte(fontefalha_sessao_nova(&cfg, disponiveis, preferida),
                             manual ? preferida : -1);
}
// Assume a previa da decisao parcial, quando existe.
static void iniciarPoliticaAutomatica(int lembrada, unsigned geracao, FonteFalhaSessao *previa) {
  preparoEspera = 0;
  int pronta = previa ? adotarPoliticaFonte(previa, -1) : iniciarPoliticaFonte(lembrada, 0);
  if (pronta && pedirFonteJob(FJOB_FALHA, geracao, NULL, 0) >= 0)
    return;
  int avisar = aguardandoFonte == 2;
  aguardandoFonte = 0;
  limparFonteVOD();
  if (avisar) player_erro_fonte();
}
// A escolha manual abre com a politica armada quando fontefalha_ativa():
// a URL resolvida pela folha entra na sessao como primeira tentativa e a
// falha de playback segue para a proxima candidata (#784). Sem isto a
// escolha a dedo caia em player_erro_fonte() sem nunca consultar a fila.
static int armarPoliticaFonteAberta(int indice, int manual, const char *url) {
  if (!fontefalha_ativa() || indice < 0 || !url || !*url) return 0;
  if (!fonteFalha && !iniciarPoliticaFonte(indice, manual)) return 0;
  if (!stream_falha_semear_manual(fonteFalha, indice, fonteFalhaLista, url))
    return 0;
  fonteVODAutomatica = 1;
  fonteVODTentativas = fontefalha_tentativas(fonteFalha);
  fonteVODDesde = inicioPrazoFonte();
  player_definir_tentativa(fonteVODTentativas, fontefalha_teto(fonteFalha));
  return 1;
}
#include "catalogo.h"
#include "gfx.h"
#include "catalogo.h"
#include "layout.h"
#include "segurar.h"
#include "servidores.h"
#include "plex.h"
#include "srvidx.h"
#include "partes.h"
#include "partescartao.h"
#include "intro.h"
#include "logrede.h"
#include "extras.h"
#include "perfilinfantil.h"
#include "perfilregras.h"
#include "casa_app.h"
#include <stdio.h>

static Tela tela = TELA_HOME;
static int tituloDoPainel;
static int filmoDaDock;   // a filmografia veio da resposta do Sense: -1 = pedida, n + 1 = na pagina do titulo n
static int emblemaDaTrilha;
static void voltarAoPainel(void) {
  if (tituloDoPainel && detail_aberto()) tituloDoPainel = 2;
  else if (tituloDoPainel == 2 && !player_aberto()) {
    tituloDoPainel = 0;
    spainel_voltar_titulo();
  }
}
#if defined(NV_LINUX_DESKTOP) || defined(NV_DESKTOP_RELEASE)
static int uiPreview;
#else
#define uiPreview 0
#endif
static int sair = 0;

// Nome curto da tela em cena, para o log de campo ("[gpu-modos] lento: ...
// tela=episodios"). O que fica POR CIMA vence: painel de Fontes, Episodios e
// Faixas sobre o player, Salvos, menu e detalhe sobre a home. Sem isto a linha
// de FPS baixo nao diz em que tela a TV caiu, e nao ha como separar o custo do
// vidro em Episodios do custo em qualquer outra. So letras minusculas e '-'.
const char *app_tela_nome(void) {
  static const char *const NOMES[] = {
    "login", "escolha-perfil", "home", "explorar", "guia", "busca", "biblioteca", "perfil",
    "ajustes", "diagnostico", "player", "social", "addons", "agenda", "livetv-diag", "plugins", "caca", "esportes",
    "diario"
  };
  if (senseui_aberto()) return "sense";
  if (stream_folha_aberta()) return "fontes";
  if (episodios_aberto()) return "episodios";
  if (faixas_aberta()) return "faixas";
  if (spainel_aberto()) return "salvos";
  if (menu_aberto()) return "menu";
  if (tela == TELA_HOME && detail_aberto()) return "detalhe";
  if ((unsigned)tela < sizeof NOMES / sizeof *NOMES) return NOMES[tela];
  return "?";
}
static int saiuPorEsquerda, saiuPorCima;   // a ultima tecla foi ESQUERDA ou CIMA (ver app_evento)
// A barra e uma camada de navegacao, mas nao pode disputar o Guia de TV nem
// um canal minimizado. Manter a regra aqui evita que cada tela invente sua
// propria nocao de PiP/Guia.
static int sidebar_permitida(void) {
  return (layout_desktop_ativo() || tela != TELA_GUIA) && !player_mini_ativo();
}
#ifdef NV_TOUCH_UI
static int sidebarToquePode(void) {
  return layout_modo_mobile() && sidebar_permitida() && !menu_aberto() && !player_aberto() &&
         !central_aberta() && !senseui_aberto() && !ilha_modal_aberto() && !celb_aberto() &&
         !ctx_aberto() && !spainel_aberto() && app_central_pode();
}
static void sidebarToqueAbrirTela(Tela origem) {
  if (!sidebarToquePode() || tela != origem || detail_aberto() || vertudo_aberta()) return;
  saiuPorEsquerda = saiuPorCima = 0;
  menu_abrir();
}
#define SIDEBAR_TOQUE_TELA(nome, origem) static void nome(void) { sidebarToqueAbrirTela(origem); }
SIDEBAR_TOQUE_TELA(sidebarToqueHome, TELA_HOME)
SIDEBAR_TOQUE_TELA(sidebarToqueExplorar, TELA_EXPLORAR)
SIDEBAR_TOQUE_TELA(sidebarToqueBusca, TELA_BUSCA)
SIDEBAR_TOQUE_TELA(sidebarToqueBiblioteca, TELA_BIBLIOTECA)
SIDEBAR_TOQUE_TELA(sidebarToquePerfil, TELA_PERFIL)
SIDEBAR_TOQUE_TELA(sidebarToqueAjustes, TELA_AJUSTES)
SIDEBAR_TOQUE_TELA(sidebarToqueDiagnostico, TELA_DIAGNOSTICO)
SIDEBAR_TOQUE_TELA(sidebarToqueSocial, TELA_SOCIAL)
SIDEBAR_TOQUE_TELA(sidebarToqueAddons, TELA_ADDONS)
SIDEBAR_TOQUE_TELA(sidebarToqueAgenda, TELA_AGENDA)
SIDEBAR_TOQUE_TELA(sidebarToqueEsportes, TELA_ESPORTES)
SIDEBAR_TOQUE_TELA(sidebarToqueLiveTVDiag, TELA_LIVETV_DIAG)
SIDEBAR_TOQUE_TELA(sidebarToquePlugins, TELA_PLUGINS)
SIDEBAR_TOQUE_TELA(sidebarToqueDiario, TELA_DIARIO)
#undef SIDEBAR_TOQUE_TELA
static void sidebarToqueDetalhe(void) {
  if (!sidebarToquePode() || !detail_aberto()) return;
  saiuPorEsquerda = saiuPorCima = 0;
  menu_abrir_sobre(1);
}
static void sidebarToqueLista(void) {
  if (!sidebarToquePode() || !vertudo_aberta() || detail_aberto()) return;
  saiuPorEsquerda = saiuPorCima = 0;
  menu_abrir_sobre(0);
}
static void sidebarToqueRegistrar(int contexto) {
  PonteiroBordaFn fn = NULL;
  if (!sidebarToquePode()) return;
  if (contexto == 1 && detail_aberto()) fn = sidebarToqueDetalhe;
  else if (contexto == 2 && vertudo_aberta() && !detail_aberto()) fn = sidebarToqueLista;
  else if (contexto == 0 && !detail_aberto() && !vertudo_aberta()) {
    switch (tela) {
      case TELA_HOME: fn = sidebarToqueHome; break;
      case TELA_EXPLORAR: fn = sidebarToqueExplorar; break;
      case TELA_BUSCA: fn = sidebarToqueBusca; break;
      case TELA_BIBLIOTECA: fn = sidebarToqueBiblioteca; break;
      case TELA_PERFIL: fn = sidebarToquePerfil; break;
      case TELA_AJUSTES: fn = sidebarToqueAjustes; break;
      case TELA_DIAGNOSTICO: fn = sidebarToqueDiagnostico; break;
      case TELA_SOCIAL: fn = sidebarToqueSocial; break;
      case TELA_ADDONS: fn = sidebarToqueAddons; break;
      case TELA_AGENDA: fn = sidebarToqueAgenda; break;
      case TELA_ESPORTES: fn = sidebarToqueEsportes; break;
      case TELA_LIVETV_DIAG: fn = sidebarToqueLiveTVDiag; break;
      case TELA_PLUGINS: fn = sidebarToquePlugins; break;
      case TELA_DIARIO: fn = sidebarToqueDiario; break;
      default: break;
    }
  }
  if (fn) ponteiro_borda_esquerda(120.0f, fn);
}
#endif
// perfis_ativo() no instante em que a tela de escolha abriu. So serve para uma
// pergunta: a pessoa TROCOU de perfil, ou confirmou o mesmo? Agora que a tela
// aparece a cada arranque, confirmar o mesmo perfil e o caso comum — e recarga
// (invalidar o Trakt, reaplicar ajustes, um ciclo de sync inteiro de ~8
// requisicoes) num perfil que nao mudou seria pagar o preco da troca em toda
// abertura do app.
static int perfilAntes = 1;
// 1 quando a conta entrou AGORA pelo login (0 = sessao restaurada do disco).
// O Comecar da 2.1 (comecar.h) decide o que mostrar com isto.
static int loginNovo;
static uint64_t perfilSessaoAplicada;
static char perfilDirArte[512];
// Quando a troca de perfil comecou a preparar a home nova. Ver o teto abaixo.
static Uint32 trocaPerfilDesde;
// Teto da espera pela home do perfil novo. A rede lenta nunca prende a pessoa
// na tela de escolha mais do que isto; passado ele, a home abre como estiver.
#define TROCA_PERFIL_TETO_MS 6000

// O detalhe precisa do retangulo REAL de onde o card saiu para o voo comecar
// dali. Cada tela que abre um titulo entrega o seu; quando nenhuma entrega
// (caso do menu ou de um indice vindo de fora), cai para a tela inteira.
// `exigeArte` = 0 para o pos-play e a grade (abriam mesmo sem arte);
// `descartarRetido` = 0 so no pos-play (nunca descartou a sessao retida).
static int podeAbrirPorIndice(const CatItem *c) {
  return c && (c->backdrop[0] || c->poster[0]);
}

static void trocaCongelar(void);
// Sala aberta e "Escolher um filme": a escolha pede a troca ao servidor.
// Serie vai no episodio do item (o de retomada), ou no primeiro.
static int juntosTrocarPara(const CatItem *ci) {
  int t = 0, e = 0;
  if (!juntos_trocando_titulo()) return 0;
  if (!ci) return 1;
  if (!strcmp(ci->tipo, "series") && !strchr(ci->imdb, ':')) {
    t = ci->temporada > 0 ? ci->temporada : 1;
    e = ci->episodio > 0 ? ci->episodio : 1;
  }
  // Consumir a escolha inclusive na recusa. So o retrato da sala abre o titulo.
  juntos_confirmar_titulo(ci->imdb, t, e, ci->titulo, ci->poster);
  return 1;
}
static int abrirTitulo(const HomeItem *it, int exigeArte, int descartarRetido) {
  // Só a troca da sala consulta o catálogo aqui: quem abriu já leu o item.
  if (it && juntos_trocando_titulo() && juntosTrocarPara(cat_item(it->indice))) return 0;
  if (!it || (exigeArte && !it->arte)) return 0;
  if (farolPendExec) farolPendCancelar();
  // Uma pagina nova pode abrir trailer no mesmo plano. Retomar na ilha ja
  // foi tratado antes deste caminho, sem passar pela pagina nem por fontes.
  if (descartarRetido) player_descartar_retido();
  // Discovery serves native tmdb: ids through Nuvio, including titles with
  // no IMDb mapping. Open the existing card and let its metadata load there.
  // De um titulo para outro (relacionado, credito, voltar): a pagina que sai se
  // funde na nova, em vez de cortar para o fundo vazio ate a arte chegar.
  if (detail_aberto()) trocaCongelar();
  detail_abrir(it);
  cenaPainelAssociarFicha(it->indice >= 0 ? cat_item(it->indice) : NULL);
  return 1;
}

static int abrirItemPorIndice(int i, const CatItem *c) {
  if (!podeAbrirPorIndice(c)) return 0;
  // Reassistir e Comparar podem abrir outra ficha no mesmo quadro da espera
  // do cartão. Só a abertura aceita substitui o pedido do ciclo anterior.
  if (cwPedido.ativo) cwCancelar();
  HomeItem it;
  GfxRect tudo = { 0, 0, NV_TELA_W, NV_TELA_H };
  // O `it` e da PILHA e esta funcao preenchia todos os campos MENOS o indice —
  // que ia como lixo. Como a biblioteca e a busca abrem por aqui, qualquer
  // titulo escolhido nelas levava ao mesmo filme. A home nao sofria porque ela
  // entrega o HomeItem inteiro, ja com o indice.
  //
  // O campo existe exatamente por causa deste defeito, e o comentario dele em
  // home.h ja avisava: "faltava, e por isso o detalhe abria sempre o item 0".
  // Zerar a struct antes garante que o proximo campo novo nasca definido em vez
  // de repetir a historia.
  memset(&it, 0, sizeof it);
  it.indice = i;
  it.rect = tudo;
  it.arte = c->backdrop[0] ? c->backdrop : c->poster;
  it.titulo = c->titulo;
  it.genero = c->genero;
  it.meta = c->meta;
  return abrirTitulo(&it, 1, 1);
}

static int abrirPorIndice(int i) {
  // Uma leitura só: o catálogo pode ser republicado entre duas consultas.
  const CatItem *c = cat_item(i);
  if (juntosTrocarPara(c)) return 0;
  return abrirItemPorIndice(i, c);
}

static int abrirFarolPedido(const FarolAchaPedido *p) {
  int tentativa;
  if (!p) return 0;
  for (tentativa = 0; tentativa < 6; tentativa++) {
    unsigned rev = 0;
    int idx = resolver_resolver_pedido(p, &rev);
    const CatItem *c, *c2;
    HomeItem it;
    GfxRect tudo = { 0, 0, NV_TELA_W, NV_TELA_H };
    int telaAntes = (int)tela;
    int dIdx;
    const CatItem *cd;
    if (idx < 0) return 0;
    c = cat_item(idx);
    if (!c || cat_revisao() != rev || !resolver_pedido_bate(c, p)) continue;
    memset(&it, 0, sizeof it);
    it.indice = idx;
    it.rect = tudo;
    it.arte = c->backdrop[0] ? c->backdrop : (c->poster[0] ? c->poster : NULL);
    it.titulo = c->titulo;
    it.genero = c->genero;
    it.meta = c->meta;
    abrirTitulo(&it, 0, 1);
    c2 = cat_item(idx);
    dIdx = detail_aberto() ? detail_indice() : -1;
    cd = dIdx >= 0 ? cat_item(dIdx) : NULL;
    if (cat_revisao() != rev || !c2 || c2 != c || !resolver_pedido_bate(c2, p) ||
        (detail_aberto() && (!cd || !resolver_pedido_bate(cd, p)))) {
      if (detail_aberto()) detail_fechar_seco();
      if ((int)tela != telaAntes) tela = telaAntes;
      continue;
    }
    return detail_aberto();
  }
  return 0;
}

#include "buscafala.inc"

// Consume the panel request through the same title route as other screens.
// Titulo aberto pelo painel ou pelo aviso: se um amigo mandou uma cena dele,
// o Play abre naquele instante (cenas.h), como pelo cartao.
static int armarCenaRecebida(const char *imdb, int *outT, int *outE) {
  int t = 0, e = 0, seg = 0, dur = 0;
  cenaPainelLimpar();
  if (outT) *outT = 0;
  if (outE) *outE = 0;
  if (recomenda_cena_de(imdb, &t, &e, &seg, &dur)) {
    cenas_armar(imdb, t, e, seg, dur);
    cenaPainelArmar(imdb, t, e);
    if (outT) *outT = t;
    if (outE) *outE = e;
    return 1;
  }
  return 0;
}
static int perfilPermiteReproduzir(int indice);
static void abrirTituloDoPainel(void) {
  if (player_aberto()) return;
  const char *alvo = spainel_pediu_abrir();
  int rt = 0, re = 0, ret;
  if (!alvo || !alvo[0]) return;
  ret = spainel_pediu_retomar(&rt, &re);
  tituloDoPainel = 1;
  armarCenaRecebida(alvo, NULL, NULL);
  int k = cat_indice_por_imdb(alvo);
  if (detail_aberto()) detail_fechar_seco();
  if (k >= 0) {
    const CatItem *c = cat_item(k);
    abrirPorIndice(k);
    /* D8-13: retoma o episodio exato pelo ponto salvo, so se o catalogo
       ainda tem esse episodio em andamento (revalida antes de tocar) */
    if (ret && c && c->temporada == rt && c->episodio == re && c->progresso > 0 && c->progresso < 100 &&
        detail_aberto() && perfilPermiteReproduzir(k)) {
      cwEspera = 0; cwRewatch = -1;
      cwTocarT = rt; cwTocarE = re; cwRetomar = 1;
      cwVincular(cwCapturar(c, SDL_GetTicks(), 1));
      detail_pedir_reproduzir();
      printf("[sense] retomar T%dE%d de %s\n", rt, re, alvo); fflush(stdout);
    }
  } else desc_pedir_titulo(alvo);
}

// "Detalhes" e "Ver filmes" da folha de acao feita (ilhaacao.h). Do lado de fora do
// player; de outra pagina de titulo, a de baixo fecha seca, como no painel.
static void abrirDaFolha(void) {
  char alvo[96];
  int p = ilhaacao_pediu_abrir(alvo, sizeof alvo);
  const CatItem *ci = detail_aberto() ? cat_item(detail_indice()) : NULL;
  ilhaacao_pagina(player_aberto() ? "*" : ci ? ci->imdb : "");
  if (!p || player_aberto()) return;
  if (p == ILHAACAO_ABRE_CACA) {
    int i = caca_por_chave(alvo);
    if (i >= 0) { ponteiro_ocultar(); conquistas_abrir_jornadas(i); }
    return;
  }
  int k = cat_indice_por_imdb(alvo);
  if (detail_aberto()) detail_fechar_seco();
  if (k >= 0) abrirPorIndice(k);
  else desc_pedir_titulo(alvo);
}

typedef struct {
  const char *imdb, *tipo, *titulo, *poster;
  int t, e;
} AmigoTitCand;

static int coletarCandsAmigo(const SvPerfil *sv, AmigoTitCand *out, int max) {
  int i, n = 0;
  for (i = 0; i < sv->nMandou && n < max; i++)
    out[n++] = (AmigoTitCand){ sv->mandou[i].imdb, "", sv->mandou[i].titulo, sv->mandou[i].poster, 0, 0 };
  for (i = 0; i < sv->nGostou && n < max; i++)
    out[n++] = (AmigoTitCand){ sv->gostou[i].imdb, sv->gostou[i].tipo, sv->gostou[i].titulo, sv->gostou[i].poster,
                               sv->gostou[i].temporada, sv->gostou[i].episodio };
  for (i = 0; i < sv->nAssistindo && n < max; i++)
    out[n++] = (AmigoTitCand){ sv->assistindo[i].imdb, sv->assistindo[i].tipo, sv->assistindo[i].titulo, sv->assistindo[i].poster,
                               sv->assistindo[i].temporada, sv->assistindo[i].episodio };
  for (i = 0; i < sv->nResenhas && n < max; i++)
    out[n++] = (AmigoTitCand){ sv->resenhas[i].imdb, sv->resenhas[i].midia, "", "", 0, 0 };
  for (i = 0; i < sv->a.nTit && n < max; i++)
    out[n++] = (AmigoTitCand){ sv->a.tit[i].imdb, sv->a.tit[i].tipo, sv->a.tit[i].titulo, sv->a.tit[i].poster,
                               sv->a.tit[i].temporada, sv->a.tit[i].episodio };
  return n;
}

static int acharTituloAmigo(const char *pid, int soSerie, int *jtOut, int *jeOut) {
  SvPerfil sv;
  AmigoTitCand cands[40];
  int i, n;
  if (jtOut) *jtOut = 0;
  if (jeOut) *jeOut = 0;
  if (!pid || !pid[0] || !socialvis_perfil(pid, &sv)) return -1;
  n = coletarCandsAmigo(&sv, cands, 40);
  for (i = 0; i < n; i++) {
    int idx;
    const CatItem *ci;
    if (!cands[i].imdb || !cands[i].imdb[0]) continue;
    idx = cat_indice_por_imdb(cands[i].imdb);
    if (idx < 0) continue;
    ci = cat_item(idx);
    if (!ci) continue;
    if (soSerie && strcmp(ci->tipo, "series")) continue;
    if (!strcmp(ci->tipo, "series")) {
      if (jtOut) *jtOut = cands[i].t > 0 ? cands[i].t : 1;
      if (jeOut) *jeOut = cands[i].e > 0 ? cands[i].e : 1;
    }
    return idx;
  }
  for (i = 0; i < n; i++) {
    CatItem seed = {0};
    int idx;
    const char *tp = (cands[i].tipo && cands[i].tipo[0]) ? cands[i].tipo : "movie";
    if (!cands[i].imdb || strncmp(cands[i].imdb, "tt", 2) != 0) continue;
    if (soSerie && strcmp(tp, "series")) continue;
    snprintf(seed.imdb, sizeof seed.imdb, "%s", cands[i].imdb);
    snprintf(seed.tipo, sizeof seed.tipo, "%s", tp);
    snprintf(seed.titulo, sizeof seed.titulo, "%s",
             (cands[i].titulo && cands[i].titulo[0]) ? cands[i].titulo : cands[i].imdb);
    if (cands[i].poster && cands[i].poster[0])
      snprintf(seed.poster, sizeof seed.poster, "%s", cands[i].poster);
    arte_metahub_preencher(&seed);
    idx = cat_acrescentar(&seed);
    if (idx >= 0) {
      if (!strcmp(seed.tipo, "series")) {
        if (jtOut) *jtOut = cands[i].t > 0 ? cands[i].t : 1;
        if (jeOut) *jeOut = cands[i].e > 0 ? cands[i].e : 1;
      }
      return idx;
    }
  }
  return -1;
}

// Monta o id que os addons esperam. Para serie e "tt1234567:temporada:episodio";
// sem os dois numeros a resposta volta VAZIA com HTTP 200, e era por isso que o
// addons_buscar cravava ":1:1" — o que fazia toda a serie mostrar as fontes do
// episodio 1, qualquer que fosse o escolhido.
static void idDoAlvo(const CatItem *ci, char *dst, size_t n) {
  int t = 0, e = 0;
  if (!ci) { if (n) dst[0] = 0; return; }
  // A sheet opened for a specific episode owns its target until it closes.
  // Focus beneath the sheet can resolve back to the resume/default episode.
  if (!strcmp(ci->tipo, "series") && stream_folha_aberta() && folhaTocarT >= 0 && folhaTocarE > 0) {
    cat_id_stream(detail_indice(), folhaTocarT, folhaTocarE, dst, (unsigned)n);
    return;
  }
  if (!strcmp(ci->tipo, "series") && detail_ep_foco(&t, &e) && t >= 0 && e > 0)
    // cat_id_stream: "tt:T:E" no IMDb; o id do video do addon nos demais
    // ("kitsu:41370:5"). Os dois callers passam o item do detalhe.
    cat_id_stream(detail_indice(), t, e, dst, (unsigned)n);
  else
    snprintf(dst, n, "%s", ci->imdb);
}

// A tela de Diagnostico foi aberta pelo cartao da 1.4.2, nao por Ajustes.
static int diagDaHome;
static int ltdDoGuia;

// O perfil do amigo aberto pelo DUELO do Perfil e Stats: Voltar nele volta ao
// Perfil, nao a home. Qualquer outra troca de tela esquece.
static int socialDoPerfil;
static char amigoDoPainel[96];
static int amigoDePessoas, pessoasSobrePainel;
static NvPerfilSessao sessaoDoPainel;

typedef enum { GRUPO_SEM_ORIGEM, GRUPO_SALVOS, GRUPO_JUNTOS, GRUPO_PERFIL } OrigemGrupo;
static struct { OrigemGrupo origem; Tela tela; NvPerfilSessao sessao; int consentindo; } voltaGrupo;

static int compRestritoAtual(void) {
  return tela == TELA_LOGIN || tela == TELA_ESCOLHA_PERFIL ||
         !login_concluido() || !perfilsel_concluido() ||
         perfil_infantil_ativo() || travaui_pin_ativo();
}

// S-21 é uma explicação local. Não abre uma sessão nem autoriza comandos.
static int podeVerBloqueioCelular(void) {
  return tela == TELA_PERFIL && login_concluido() && perfilsel_concluido() &&
         perfil_infantil_ativo() && !travaui_pin_ativo();
}

static int celularesPermitidos(void) {
  if (companionui_bloqueio()) return podeVerBloqueioCelular();
  return !compRestritoAtual() && sessao_logada();
}

static int grupoNaSessaoAtual(void) {
  return voltaGrupo.tela == tela && voltaGrupo.sessao == nv_perfil_sessao_ler() &&
         !compRestritoAtual() && sessao_logada();
}

// S-36 permite escolher localmente, sem aceitar votos de outra sala.
static int grupoAceitaComando(const char *sala, const char *codigo) {
  return grupoui_aberta() && grupoNaSessaoAtual() && codigo && *codigo &&
         (!*sala || !strcasecmp(sala, codigo));
}

static void fecharGrupo(void) {
  if (voltaGrupo.consentindo) spainel_cancelar_consentimento_grupo();
  voltaGrupo.consentindo = 0;
  voltaGrupo.origem = GRUPO_SEM_ORIGEM;
  if (grupoui_visivel()) grupoui_fechar_imediato();
}

// Só Voltar que fecha a página devolve a origem. Sair da sugestão, do
// sorteio ou da votação continua dentro de Grupo, sem perder o foco.
static void voltarGrupo(void) {
  OrigemGrupo origem = voltaGrupo.origem;
  voltaGrupo.origem = GRUPO_SEM_ORIGEM;
  if (!grupoNaSessaoAtual()) return;
  if (origem == GRUPO_SALVOS) spainel_voltar_grupo();
  if (origem == GRUPO_JUNTOS) juntosui_voltar_grupo();
}

static void abrirGrupoDe(OrigemGrupo origem) {
  if (voltaGrupo.consentindo || grupoui_aberta()) return;
  if (compRestritoAtual() || !sessao_logada()) {
    if (perfil_infantil_ativo())
      ilha_avisar("grupo:inf", ILHA_INFO, "aj_users",
                  i18n("Disponível apenas em perfis adultos."), 3500u, 0);
    else if (login_concluido() && perfilsel_concluido() && !travaui_pin_ativo())
      ilha_avisar("grupo:auth", ILHA_INFO, "aj_users",
                  i18n("Ligue a conta Nuvio e o Social para assistir junto"), 3500u, 0);
    return;
  }
  voltaGrupo.origem = origem;
  voltaGrupo.tela = tela;
  voltaGrupo.sessao = nv_perfil_sessao_ler();
  // As duas origens passam pelas mesmas perguntas de Amigos.
  if (origem == GRUPO_SALVOS && spainel_aberto()) spainel_fechar();
  int resposta = spainel_consentir_grupo();
  if (resposta < 0) {
    voltarGrupo();
    ilha_avisar("grupo:auth", ILHA_INFO, "aj_users",
                i18n("Ligue a conta Nuvio e o Social para assistir junto"), 3500u, 0);
    return;
  }
  if (!resposta) { voltaGrupo.consentindo = 1; return; }
  if (grupoNaSessaoAtual()) grupoui_abrir();
  else fecharGrupo();
}

static void continuarGrupo(void) {
  if (!voltaGrupo.consentindo) return;
  if (!grupoNaSessaoAtual()) { fecharGrupo(); return; }
  int resposta = spainel_resposta_grupo();
  if (!resposta) return;
  voltaGrupo.consentindo = 0;
  if (resposta < 0) voltarGrupo();
  else grupoui_abrir();
}

// T-04 é superior à Ilha e à Jornada, inclusive no quadro de saída
// em que a Pergunta já descartou a própria tela.
static int eventoTrava(const SDL_Event *e) {
  if (tela == TELA_LOGIN || tela == TELA_ESCOLHA_PERFIL) return 0;
  if (!travaui_aberta() && !travaui_transicao_ativa()) return 0;
  travaui_evento(e);
  return 1;
}

static void encerrarSocialDoPerfil(void) {
  // Uma troca de sessão pode selecionar de novo o mesmo índice de perfil.
  // Nem o QR antigo nem a linha selecionada devem reaparecer nesse caso.
  amigoDoPainel[0] = 0;
  amigoDePessoas = pessoasSobrePainel = 0;
  pessoas_fechar_imediato();
  socialDoPerfil = 0;
  if (companionui_aberta() || companionui_folha_fechando()) companionui_fechar_imediato();
  fecharGrupo();
  celebracaoSaiuDoPlayer();
  conquistas_aviso_fechar();
}

static int loginRetornoTela = -1;
static char perfilFocoRetorno[48];
// A Caca aberta pelo Perfil volta para o Perfil (como o perfil do amigo).
static int cacaDoPerfil;

static struct { Tela page; int menu, profile; } routeHistory[32];
static int routeCount, routeOpening;
static int appLiveTvPermitida(void) {
  return !perfil_infantil_ativo() && ajustes_perfil_livetv(perfis_ativo());
}

static const char *appLiveTvMotivo(void) {
  return perfil_infantil_ativo()
    ? i18n("Perfil infantil: sem TV ao vivo")
    : i18n("TV ao vivo desativada neste perfil.");
}

static void appAbrirTelaInicialPerfil(void);
static void trocaCongelar(void);
static void trocaCongelarTudo(void);
static void trocaSoltar(void);
static int  trocaAtiva(void);
static int  appTratarTeclaCor(const SDL_Event *e, int contexto);
static void abrirTelaFilha(Tela nova);
static void trocarTela(Tela nova) {
  tituloDoPainel = 0;
  if (nova == tela) return;
#ifdef NV_DESKTOP_UI
  // Every desktop Guide entry retains its parent through the existing Back stack.
  if(nova==TELA_GUIA && !routeOpening && appLiveTvPermitida()){abrirTelaFilha(nova);return;}
  // Child overlays keep the current parent; page destinations select themselves.
  if(nova==TELA_ESPORTES) menu_definir_destino(MENU_ESPORTES);
  else if(nova==TELA_GUIA) menu_definir_destino(MENU_GUIA);
  else if(nova==TELA_BUSCA) menu_definir_destino(MENU_BUSCAR);
  else if(nova==TELA_BIBLIOTECA && menu_destino()!=MENU_LISTAS && menu_destino()!=MENU_SERVIDORES) menu_definir_destino(MENU_BIBLIOTECA);
#endif
  if ((nova == TELA_GUIA || nova == TELA_ESPORTES) && !appLiveTvPermitida()) {
    glem_aviso_curto(appLiveTvMotivo());
    return;
  }
  // O guia nao tem menu nem a ilha do app (a hora e dele): os dois saem com a cena.
  if (nova == TELA_GUIA && !layout_desktop_ativo()) trocaCongelarTudo();
  else if (nova != TELA_PLAYER) trocaCongelar();
  ponteiro_ocultar();
  player_duck_conquista(0.0f);
  juntosui_cancelar_pressao_foco();
  if(!routeOpening)routeCount=0;
  if (nova != TELA_SOCIAL) {
    if (amigoDePessoas && !routeOpening) {
      pessoas_fechar_imediato();
      amigoDePessoas = pessoasSobrePainel = 0;
    }
    socialDoPerfil = 0;
    amigoDoPainel[0] = 0;
  }
  if (grupoui_visivel() || voltaGrupo.consentindo) fecharGrupo();
  if (nova != TELA_CACA) cacaDoPerfil = 0;
  if (tela == TELA_AJUSTES) { if(routeOpening)ajustes_suspender();else ajustes_encerrar(); }
  if (tela == TELA_LIVETV_DIAG) livetvdiag_encerrar();
  if (tela == TELA_GUIA && nova != TELA_GUIA) {
    if (player_mini_no_guia_ativo()) player_fechar_mini();
    g5ui_close();
  }
  // Stop Profile updates while away; child routes retain focus for Back.
  if (tela == TELA_PERFIL) { if(routeOpening)perfil_suspender();else perfil_fechar(); }
  if (tela == TELA_ESPORTES) esportesui_fechar();
  if (tela == TELA_DIARIO && nova != TELA_DIARIO) diarioui_fechar();
  // #318: a tela piscava e congelava logo depois de uma troca de tela
  // (Android). A linha fica para o proximo relato, com teto: as 120 primeiras
  // trocas e depois no maximo uma a cada 10 s.
  { static int nTr; static Uint32 ultTr; Uint32 agTr = SDL_GetTicks();
    if (nTr < 120 || agTr - ultTr >= 10000) {
      nTr++; ultTr = agTr;
      printf("[transicao] tela %d -> %d t=%u\n", (int)tela, (int)nova, (unsigned)agTr);
    } }
  tela = nova;
  // Cada tela zera o proprio estado ao ser aberta: voltar para a busca com o
  // texto de duas navegacoes atras seria lixo, nao memoria util.
  switch (tela) {
    case TELA_EXPLORAR:   explorar_iniciar();   break;
    case TELA_GUIA:       guia_abrir();         break;
    case TELA_BUSCA:      busca_iniciar();      break;
    case TELA_BIBLIOTECA: srvsetup_ligar_biblioteca(); sagas_ligar(); biblioteca_iniciar(); break;
    case TELA_AGENDA:     agendaui_iniciar();   break;
    case TELA_ESPORTES:   esportesui_iniciar(); break;
    case TELA_PERFIL:     perfil_abrir(); pedirPerfil(); diarionuvem_perguntar_se_preciso(); break;
    case TELA_DIARIO:     if (!diarioui_aberto()) diarioui_abrir(); break;
    case TELA_AJUSTES:    ajustes_iniciar();    break;
    case TELA_DIAGNOSTICO: diagnostico_iniciar(); break;
    case TELA_LIVETV_DIAG: livetvdiag_iniciar(); break;
    default: break;
  }
}

void app_abrir_byok_editor(void) {
  if (central_aberta()) central_fechar();
  if (senseui_aberto()) senseui_fechar();
  ajustes_abrir_byok_editor();
  menu_ir(MENU_AJUSTES);
  if (tela != TELA_AJUSTES) trocarTela(TELA_AJUSTES);
}

#ifdef NV_DESKTOP_UI
// Offline proof uses the production routers, never an alternate renderer.
void app_desktop_preview(const char *screen) {
  if (!uiPreview) return;
  if (!strcmp(screen,"filmography")) {
    vertudo_fechar_seco();menu_fechar();
    if(!detail_aberto()) { int title=cat_indice_por_imdb("tt12637874");if(title>=0)abrirPorIndice(title); }
    detail_mostrar_pessoa(525,"Christopher Nolan","");return;
  }
  detail_fechar_seco(); vertudo_fechar_seco(); conquistas_ocultar(); menu_fechar();
  if (!strcmp(screen,"home")) { menu_ir(MENU_INICIO); trocarTela(TELA_HOME); home_ir_topo(); }
  else if (!strcmp(screen,"profiles")) { tela=TELA_ESCOLHA_PERFIL; perfilAntes=perfis_ativo(); perfilsel_iniciar(); }
  else if (!strcmp(screen,"search")) { menu_ir(MENU_BUSCAR); trocarTela(TELA_BUSCA); }
  else if (!strcmp(screen,"library")) { menu_ir(MENU_BIBLIOTECA); trocarTela(TELA_BIBLIOTECA); }
  else if (!strcmp(screen,"lists")) { menu_definir_destino(MENU_LISTAS); trocarTela(TELA_BIBLIOTECA); biblioteca_abrir_listas(); }
  else if (!strcmp(screen,"settings")) { menu_ir(MENU_AJUSTES); trocarTela(TELA_AJUSTES); }
  else if (!strncmp(screen,"settings:",9)) { ajustes_abrir_na_secao(atoi(screen+9)); menu_ir(MENU_AJUSTES); trocarTela(TELA_AJUSTES); }
  else if (!strncmp(screen,"form:",5)) {
    // Text-field proof over Settings: a URL field, a password, a free-text name.
    menu_ir(MENU_AJUSTES); trocarTela(TELA_AJUSTES); teclado_contexto("TV ao vivo");
    if (!strcmp(screen+5,"password")) { teclado_abrir_com("Senha Xtream","",TECLADO_MAX,"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._-@!#$%&*+=",NULL); teclado_tipo(TECLADO_TIPO_SENHA); }
    else if (!strcmp(screen+5,"name")) teclado_abrir_com("Nome da conta","",95,"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 .-",NULL);
    else teclado_abrir_com("Servidor Xtream","",TECLADO_MAX,"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.:-/?=&%~_",NULL);
  }
  else if (!strcmp(screen,"sources")) {
    // Explicit offline fixture. Never read account data or request real streams.
    const char *data=getenv("NUVIO_DADOS");
    if(!data || !*data || !getenv("NV_CAPTURA_DIR")) return;
    int title=cat_indice_por_imdb("tt12637874");
    if(title<0) return;
    menu_definir_destino(MENU_BIBLIOTECA);abrirPorIndice(title);
    static Stream sources[20];
    memset(sources,0,sizeof sources);
    for(int i=0;i<20;i++) {
      Stream *s=&sources[i];
      snprintf(s->provedor,sizeof s->provedor,"%s",i<2?"AIOStreams":"Torrentio");
      snprintf(s->rotulo,sizeof s->rotulo,"%s",i==0?"4K WEB-DL Dolby Vision HEVC":i==1?"4K WEB-DL HDR HEVC":i<18?"4K REMUX HDR10 Atmos":"1080p WEB-DL HEVC");
      snprintf(s->url,sizeof s->url,"http://127.0.0.1:9/offline-%d.mkv",i);
      s->altura=i<18?2160:1080;s->dolbyVision=i==0;s->fileIdx=-1;s->emCache=1;
      s->tamanhoMB=i==0?6042:i==1?7578:14541-i*40;
      s->badges=badges_detectar(s->rotulo);
    }
    stream_definir_alvo("tt12637874:1:3");stream_definir_lista(sources,20);
    stream_folha_nome(cat_item(title)->titulo);stream_folha_item(title);
    stream_folha_contexto("Fallout · T1:E3 · A cabeça");stream_folha_abrir();
  }
  else if (!strcmp(screen,"guide")) { trocarTela(TELA_GUIA); }
  else if (!strcmp(screen,"sports")) { trocarTela(TELA_ESPORTES); }
  else if (!strcmp(screen,"profile") || !strcmp(screen,"perfil")) { menu_ir(MENU_PERFIL); trocarTela(TELA_PERFIL); }
  else if (!strcmp(screen,"profile-sobre") || !strcmp(screen,"perfil-sobre")) { menu_ir(MENU_PERFIL); trocarTela(TELA_PERFIL); perfil_abrir_aba(1); }
  else if (!strcmp(screen,"diary") || !strcmp(screen,"diario")) { menu_ir(MENU_PERFIL); ponteiro_ocultar(); diarioui_abrir(); trocarTela(TELA_DIARIO); }
  else if (!strcmp(screen,"achievements")) { menu_definir_destino(MENU_CONQUISTAS); ponteiro_ocultar(); conquistas_abrir_grade(); }
  else if (!strcmp(screen,"collapse")) menu_desktop_alternar();
  else if (!strcmp(screen,"expand")) menu_desktop_expandir();
  else if (!strcmp(screen,"streaming")) menu_ir(MENU_STREAMING);
#ifdef __APPLE__
  else if (!strcmp(screen,"category")) { spainel_abrir(); spainel_desktop_preview_categoria(); }
  else if (!strcmp(screen,"confirm")) { menu_ir(MENU_INICIO); trocarTela(TELA_HOME); ctx_desktop_preview_confirmar(cat_indice_por_imdb("tt12637874")); }
#endif
}
#endif
static void abrirTelaFilha(Tela nova) {
  if(nova==tela)return;
  if((nova==TELA_GUIA || nova==TELA_ESPORTES) && !appLiveTvPermitida()){trocarTela(nova);return;}
  int parentMenu=menu_destino();
#ifdef NV_DESKTOP_UI
  if(nova==TELA_GUIA && parentMenu==MENU_GUIA)parentMenu=menu_destino_anterior();
#endif
  if(routeCount<32){routeHistory[routeCount].page=tela;routeHistory[routeCount].menu=parentMenu;routeHistory[routeCount++].profile=perfis_ativo();}
  // Suspended pages retain their own focus and scroll until Back resumes them.
  routeOpening=1;trocarTela(nova);routeOpening=0;
}
// Um aviso da colecao leva a outra tela. A colecao (e o detalhe, quando ela
// abriu de um estudio dele) fica por cima da tela da vez e come o controle: os
// dois fecham, como num destino do menu. A copia sai antes, com ela na tela.
static void colecaoSairPara(void) {
  trocaCongelar();
  if (detail_aberto()) detail_fechar_seco();
  vertudo_fechar_seco();
}
static void voltarTela(void) {
  if(routeCount && routeHistory[routeCount-1].profile==perfis_ativo()){
    trocaCongelar();
    ponteiro_ocultar();
    if(tela==TELA_AJUSTES)ajustes_encerrar();
    if(tela==TELA_PERFIL)perfil_fechar();
    routeCount--;tela=routeHistory[routeCount].page;
    menu_definir_destino(routeHistory[routeCount].menu);
    if(tela==TELA_AJUSTES)ajustes_retomar();
    else if(tela==TELA_BIBLIOTECA)biblioteca_retomar();
    else if(tela==TELA_PERFIL)perfil_retomar();
    else if(tela==TELA_GUIA)guia_abrir();   // o Guia fecha ao sair: Voltar abre de novo
    return;
  }
  routeCount=0;trocarTela(TELA_HOME);menu_definir_destino(MENU_INICIO);
}

// S-13 aberto por Pessoas. O cartão pode vir da busca no Hub ou de
// Encontrar pessoas em Salvos. Conserve a página e a linha atrás da ficha.
static int abrirAmigoDePessoas(void) {
  char id[96];
  if (!pessoas_pediu_amigo(id, sizeof id)) return 0;
  if (compRestritoAtual() || !sessao_logada()) {
    pessoas_fechar_imediato();
    return 1;
  }
  if (tela == TELA_SOCIAL || routeCount >= (int)(sizeof routeHistory / sizeof *routeHistory)) {
    pessoas_voltar_amigo();
    return 1;
  }
  amigoDePessoas = 1;
  pessoasSobrePainel = spainel_aberto();
  if (pessoasSobrePainel) spainel_fechar();
  sessaoDoPainel = nv_perfil_sessao_ler();
  amigoperfil_abrir(id);
  abrirTelaFilha(TELA_SOCIAL);
  return 1;
}

static void voltarAmigoDePessoas(void) {
  int valida = routeCount && routeHistory[routeCount - 1].profile == perfis_ativo() &&
               nv_perfil_sessao_atual(sessaoDoPainel);
  int painel = pessoasSobrePainel;
  amigoDePessoas = pessoasSobrePainel = 0;
  voltarTela();
  if (!valida || compRestritoAtual() || !sessao_logada()) {
    pessoas_fechar_imediato();
    return;
  }
  if (painel) spainel_voltar_titulo();
  pessoas_voltar_amigo();
}

static int episodioNaSala(int titulo, int t, int e) {
  const CatItem *c = cat_item(titulo);
  char alvo[64] = "";
  if (!juntos_ativo()) return 0;
  if (c) snprintf(alvo, sizeof alvo, "%s:%d:%d", c->imdb, t, e);
  return juntos_ao_proximo(alvo);
}

static void alvoPlayer(char *alvo, size_t tam) {
  const CatItem *c = cat_item(player_indice());
  int t, e;
  player_episodio_atual(&t, &e);
  // Canal no ar: o id congelado na abertura vence o indice, que uma
  // republicacao do catalogo ja pode ter apontado para outro item.
  if (player_id_canal()[0]) { snprintf(alvo,tam,"%s",player_id_canal()); return; }
  if (!c) { alvo[0] = 0; return; }
  if (t >= 0 && e > 0) cat_id_stream(player_indice(), t, e, alvo, (unsigned)tam);
  else snprintf(alvo,tam,"%s",c->imdb);
}
// --- StreamFit runtime and passive gate (F03) -------------------------------
// RUNTIME OF THE EXACT TARGET, from metadata the catalog already parsed. Asked
// by the sources sheet when it opens (UI thread) with the id it will classify;
// answers only when that id is the one the player or the detail would request
// (alvoPlayer / idDoAlvo — the same functions that stamp stream_definir_alvo),
// so another title or episode never lends its runtime. Movie: the Cinemeta/addon
// "runtime" kept in CatItem.meta. Episode: that episode's own runtime (the
// /meta video or TMDB season episode), never the show's or a season total.
static double fitRuntimeItem(int indice, int t, int e) {
  const CatItem *c = cat_item(indice);
  if (!c) return 0;
  if (t >= 0 && e > 0) {
    int n = cat_n_episodios(indice);
    for (int k = 0; k < n; k++) {
      const CatEp *ep = cat_episodio(indice, k);
      if (ep && ep->temporada == t && ep->episodio == e) return streamfitdur_texto(ep->duracao);
    }
    return 0;
  }
  return !strcmp(c->tipo, "movie") ? streamfitdur_meta_filme(c->meta) : 0;
}
static double fitRuntimeMeta(const char *alvo) {
  char a[64];
  int t = 0, e = 0;
  if (!alvo || !*alvo) return 0;
  if (player_aberto() && !player_id_canal()[0]) {
    alvoPlayer(a, sizeof a);
    if (!strcmp(a, alvo)) { player_episodio_atual(&t, &e); return fitRuntimeItem(player_indice(), t, e); }
  }
  { const CatItem *ci = cat_item(detail_indice());
    idDoAlvo(ci, a, sizeof a);
    if (ci && !strcmp(a, alvo)) {
      if (!strcmp(ci->tipo, "series") && !(detail_ep_foco(&t, &e) && t >= 0 && e > 0)) return 0;
      return fitRuntimeItem(detail_indice(), t, e);
    }
  }
  return 0;
}
// REAL MEDIA DURATION of the player's own source (player_duracao_midia), for
// the player's exact target. A new file or target clears the previous media
// duration first; metadata of that target stays. Every frame, cheap.
static void acertaFotosPasso(Uint32 agora) {   // Ajustes › Acertar a miniatura
  char a[64], c[96];
  int t = 0, e = 0;
  if (!player_aberto() || player_id_canal()[0]) { acertafotos_passo(NULL, 0, 0, agora); return; }
  alvoPlayer(a, sizeof a); player_episodio_atual(&t, &e);
  snprintf(c, sizeof c, "%s:%d:%d", a, t, e);
  acertafotos_passo(c, player_posicao_filme_seg(), player_pausado(), agora);
}
static void fitDuracaoMidia(void) {
  static char ultAlvo[64];
  static unsigned long ultUrl;
  static int enviado;
  char alvo[64];
  unsigned long h = 5381;
  double d;
  if (!player_aberto() || player_id_canal()[0]) return;
  alvoPlayer(alvo, sizeof alvo);
  for (const char *p = video_url_atual(); p && *p; p++) h = h * 33 + (unsigned char)*p;
  if (strcmp(alvo, ultAlvo) || h != ultUrl) {
    if (ultAlvo[0] && enviado) stream_fit_duracao(ultAlvo, 0, SF_DUR_MEDIA);
    snprintf(ultAlvo, sizeof ultAlvo, "%s", alvo);
    ultUrl = h; enviado = 0;
  }
  if (!enviado && alvo[0] && !vazao_url_aviso(video_url_atual()) && player_duracao_midia(&d)) {
    stream_fit_duracao(alvo, d, SF_DUR_MEDIA);
    enviado = 1;
  }
}
// PASSIVE TELEMETRY GATE: only the Android backend session that is the
// player's real source may feed StreamFit. Trailer, channel, warning clip,
// paused-in-mini or idle pipeline: generation 0, every window is stale.
static void fitPassivaPermitir(void) {
#ifdef NV_ANDROID
  int ok = player_aberto() && !player_id_canal()[0] && player_com_video() &&
           !vazao_url_aviso(video_url_atual());
  streamfitpassiva_permitir(ok ? video_android_sessao() : 0);
#endif
}

static void origemFontes(const CatItem *c) {
  char base[NV_ADDON_URL_MAX] = "";
  // tmdb:/tvdb: tambem e de todos: o addon do catalogo nao e o dono das fontes.
  if (c && !idbase_e_imdb(c->imdb) && !idbase_e_global(c->imdb))
    addons_base_por_id_copiar(c->origem, base, sizeof base);
  addons_definir_origem(base);
}

static void buscarParaPlayerModo(int renovar) {
  char alvo[64]; alvoPlayer(alvo,sizeof alvo);
  const char *idC = player_id_canal();
  // Episodio novo abre um ciclo novo de fontes. A fonte automatica do
  // episodio anterior nao pode contaminar o watchdog nem a lista de exclusao.
  limparFonteVOD();
  autoEsperaN = 0;
  // CARIMBA O ALVO ANTES DE PEDIR (issue #101). A lista que voltar passa a
  // saber de que episodio ela e; sem isto ninguem consegue distinguir "a lista
  // do E6" de "a lista do E5 que ninguem invalidou". Ver streams.h.
  stream_definir_alvo(alvo);
  if (idC[0]) {
    // SEM LEGENDA DE ADDON NO CANAL: o id do canal ia ao OpenSubtitles como
    // "movie" (Recarregar da folha). As do canal sao as do fluxo (faixas.c).
    const char *tipo = player_tipo_canal();
    if (!tipo[0]) tipo = "tv";
    if (renovar) addons_buscar_renovar(alvo,tipo); else addons_buscar(alvo,tipo);
    return;
  }
  {
    const CatItem *c = cat_item(player_indice());
    if (c && alvo[0] && !usbvideos_e_id(c->imdb)) {
      servidores_dica(alvo, c->titulo, srvidx_ano_de(c->meta));   // last match rule of the servers
      origemFontes(c);
      if (renovar) addons_buscar_renovar(alvo,c->tipo); else addons_buscar(alvo,c->tipo);
      addons_buscar_legendas(alvo,c->tipo);
    }
  }
}
static void buscarParaPlayer(void) { buscarParaPlayerModo(0); }

// RENOVA POR IDADE **E POR DONO** (issue #101).
//
// O alvo tambem mudou: era idDoAlvo(), o episodio EM FOCO na pagina, e
// quem toca nem sempre e ele — "Retomar" e o card de Continuar assistindo
// abrem outro episodio (cwTocar/episodioDoDetalhe), e a busca saia para um id
// diferente do que ia reproduzir. alvoPlayer le o episodio ja definitivo,
// depois de player_abrir.
//
// E a condicao deixou de ser so o relogio: a lista podia ter 3 s de vida
// e ser do episodio anterior, e ai nada a refazia. Idade cobre o link
// assinado que expira; o dono cobre o episodio errado. Sao duas coisas.
static void renovarListaDoPlayer(void) {
  const CatItem *ci = cat_item(player_indice());
  char alvoP[64]; alvoPlayer(alvoP, sizeof alvoP);
  if (ci && ci->imdb[0] && !usbvideos_e_id(ci->imdb) && alvoP[0] &&
      (stream_idade_ms() > NV_LINK_VALIDO_MS || !stream_lista_do_alvo(alvoP))) {
    printf("fonte: lista com %ums%s, renovando (%s)\n",
           (unsigned)stream_idade_ms(),
           stream_lista_do_alvo(alvoP) ? "" : " e de outro alvo", alvoP);
    stream_definir_alvo(alvoP);
    servidores_dica(alvoP, ci->titulo, srvidx_ano_de(ci->meta));
    origemFontes(ci);
    addons_buscar(alvoP, ci->tipo);
  }
}

// RETOMAR PELA FONTE QUE ESTAVA TOCANDO (fontevolta.h).
//
// O caminho de sempre e: busca em todos os addons, verificacao, abertura. Com
// a fonte da ultima sessao boa deste titulo/episodio guardada (mesma conta,
// mesmo perfil, link dentro da validade), a abertura vai DIRETO nela — o seek
// para o ponto salvo e o mesmo de qualquer abertura (retomarPct no player).
// A busca nos addons continua saindo, mas em segundo plano: e ela que enche a
// folha de Fontes e que fica pronta para o recuo abaixo.
//
// O RECUO e silencioso: conferencia em paralelo que falha (4xx/5xx, endereco
// de aviso), erro do player, clipe curto no lugar do titulo, ou o prazo
// FONTEVOLTA_PRAZO_MS sem abrir — o video para, a tela continua em "abrindo
// fonte" e a escolha normal assume (aguardandoFonte = 1), com a lista que a
// busca de fundo ja trouxe ou esta trazendo.
// A URL QUE O PLAYER RECEBE PARA UMA FONTE DE CANAL (#283).
//
// Relato #283 (QNED70B e NanoCell, 2.0.1): os canais dos addons nao tocam na
// LG e tocam no Mi Stick. Nos registros 41889/41909/41918/42119/42328 (mesma
// conta, webOS 11.2 e 6.5) o padrao e o do #158 no Xtream: a playlist do addon
// e viva para a sonda, o uMS recebe o load, ganha VDEC, enche 4-8 s de buffer
// e o decoder nunca anuncia (`buffer=4.0s decoder=0 ... 21061ms`, Fenix TV), ou
// o servidor recusa os pedidos do motor HLS do uMS (`server error:40404`, `203
// AV Type Not Founded`) numa playlist que a sonda, com os cabecalhos do addon,
// leu viva. O Xtream ja passa pelo proxy de TS desde o #158 e toca; os canais
// de addon iam sempre direto.
//
// Agora a fonte HTTP de canal de addon que nao e arquivo (.mp4/.mkv) vai pelo
// proxy, com os cabecalhos do addon em todo pedido (playlist e segmentos). O
// proxy redireciona o que ja e TS continuo ou nao e playlist, entao o caminho
// que ja tocava nao muda. Desligado em Ajustes > Live TV, como no Xtream.
static const char *urlCanalRota(const Stream *s, char *buf, size_t n) {
  const char *id = player_id_canal();
  canalViaProxy = 0;
  if (!s) return "";
  // Toda troca de fonte do guia passa aqui, inclusive a do watchdog.
  video_definir_cabecalhos(s->cabecalhos);
  if (xtream_url_limitada(s->url)) return s->url;
  int salvoProxy = guia_proxy_do_canal(id, -1);
  int lembrado = rotahost_rota(s->url);
  int usarProxy = salvoProxy < 0 ? (lembrado < 0 ? ajustes_livetv_proxy() : lembrado) : salvoProxy;
  // A source-specific diagnostic overrides the direct continuous-TS shortcut.
  if (salvoProxy == 1 && proxyts_disponivel() &&
      proxyts_candidata(s->url, s->mp4) &&
      strlen(s->url) + strlen(PROXYTS_PREFIXO) < n) {
    proxyts_definir_cabecalhos(s->cabecalhos);
    snprintf(buf, n, "%s%s", PROXYTS_PREFIXO, s->url);
    canalViaProxy = 1;
    return buf;
  }
  // Confirmed TS already plays directly; avoid another probe and a local 302.
  if (s->tsContinuo) {
    proxyts_definir_cabecalhos("");
    return s->url;
  }
  if (!strncmp(s->url, PROXYTS_PREFIXO, strlen(PROXYTS_PREFIXO))) {
    // Xtream: the list already selected the proxy route.
    canalViaProxy = 1;
    proxyts_definir_cabecalhos(s->cabecalhos);
    return s->url;
  }
  if (id[0] && !xtream_e_id(id) && !stalker_e_id(id) && usarProxy &&
      proxyts_disponivel() && proxyts_candidata(s->url, s->mp4) &&
      strlen(s->url) + strlen(PROXYTS_PREFIXO) < n) {
    proxyts_definir_cabecalhos(s->cabecalhos);
    snprintf(buf, n, "%s%s", PROXYTS_PREFIXO, s->url);
    canalViaProxy = 1;
    printf("[canal] fonte de addon pelo proxy-ts%s\n",
           s->cabecalhos[0] ? ", com os cabecalhos do addon" : "");
    fflush(stdout);
    return buf;
  }
  proxyts_definir_cabecalhos("");
  return s->url;
}

// A rota que vale para os outros canais do host. "Direto" so conta quando o proxy
// tambem servia a esta fonte: TS continuo e canal fixado em direto iriam assim de
// todo jeito, e lembrar isso tiraria o proxy (e a pausa) dos canais HLS vizinhos.
static int rotaAprendida(const Stream *s) {
  const char *origem = s->url;
  if (canalViaProxy) return 1;
  if (!strncmp(origem, PROXYTS_PREFIXO, strlen(PROXYTS_PREFIXO))) origem += strlen(PROXYTS_PREFIXO);
  return s->tsContinuo || !proxyts_disponivel() || !proxyts_candidata(origem, s->mp4) ||
         xtream_url_limitada(origem) || !guia_proxy_do_canal(player_id_canal(), -1) ? -1 : 0;
}

// O que Ajustes diz da rota dos canais. Quando muda, o que se lembrava de cada
// host foi aprendido com outra rota. No Android o proxy so existe para a pausa.
static int ajusteRotaCanal(void) {
#ifdef NV_ANDROID
  return ajustes_livetv_proxy() && ajustes_timeshift_local();
#else
  return ajustes_livetv_proxy();
#endif
}

static const char *urlCanal(const Stream *s, char *buf, size_t n) {
  const char *url = urlCanalRota(s, buf, n);
  const char *id = player_id_canal();
  if (!s) return url;
  const char *origem = s->url;
  if (!strncmp(origem, PROXYTS_PREFIXO, strlen(PROXYTS_PREFIXO))) origem += strlen(PROXYTS_PREFIXO);
  player_modo_canal_tentativa(-1);
  RotaPlanoEntrada entrada = {
    s->url, proxyts_disponivel() && proxyts_candidata(origem, s->mp4) && !xtream_url_limitada(origem),
    guia_proxy_do_canal(id, -1), ajustes_livetv_proxy(),
    guia_modo_do_canal(id, -1), ajustes_livetv_modo(), nv_webos_major() > 0
  };
  canalPlanoN = rotahost_plano(&entrada, canalPlano, ROTAHOST_TENTATIVAS);
  canalPlanoIdx = 0;
  canalMemorizado = 0;
  // Os atalhos de TS continuo e de listas ja roteadas continuam soberanos.
  if (canalPlanoN) {
    canalPlano[0].rota = canalViaProxy;
    if (canalPlanoN > 1 && canalPlano[1].modo == canalPlano[0].modo)
      canalPlano[1].rota = !canalViaProxy;
    if (canalPlanoN > 1 && canalPlano[canalPlanoN - 1].modo != canalPlano[0].modo)
      canalPlano[canalPlanoN - 1].rota = canalViaProxy;
    player_modo_canal_tentativa(canalPlano[0].modo);
    printf("[canal] source %d: tentativa 1/%d modo=%d rota=%s\n",
           stream_atual(), canalPlanoN, canalPlano[0].modo, canalViaProxy ? "proxy" : "direto");
  }
  // Log only source class, host and header names; values may contain credentials.
  {
    const char *u = s->url;
    if (!strncmp(u, PROXYTS_PREFIXO, strlen(PROXYTS_PREFIXO))) u += strlen(PROXYTS_PREFIXO);
    const char *host = strstr(u, "://"); host = host ? host + 3 : "";
    size_t hn = strcspn(host, "/?#");
    const char *at = memchr(host, '@', hn);
    if (at) { hn -= (size_t)(at + 1 - host); host = at + 1; }
    char names[256] = ""; size_t used = 0;
    for (const char *p = s->cabecalhos; *p;) {
      size_t len = strcspn(p, "\r\n"), key = strcspn(p, ":\r\n");
      if (key < len && key && key < 96) {
        int valid = 1;
        for (size_t j = 0; j < key; j++)
          if (!((p[j] >= 'A' && p[j] <= 'Z') || (p[j] >= 'a' && p[j] <= 'z') || p[j] == '-')) valid = 0;
        if (valid && used + key + 2 < sizeof names)
          used += (size_t)snprintf(names + used, sizeof names - used, "%s%.*s", used ? "," : "", (int)key, p);
      }
      p += len; while (*p == '\r' || *p == '\n') p++;
    }
    printf("[guia] attempt type=%s host=%.*s route=%s headers=%s status=pending\n",
           xtream_e_id(id) ? "xtream" : (guia_e_m3u(id) || m3u_e_id(id) || !strncmp(id, "g5live:", 7)) ? "m3u" : "addon",
           (int)hn, host, canalViaProxy ? "proxy" : "direct", names[0] ? names : "none");
  }
  return url;
}

// Return whether the current guide source was retried before advancing.
static int retentarCanal(void) {
  const Stream *mesma = stream_item(canalFonteIdx);
  if (!mesma || canalTentativas >= ROTAHOST_TETO_CANAL || canalPlanoIdx >= canalPlanoN) return 0;
  int redir = canalViaProxy && proxyts_redirecionou();
  int semDados = video_buffer_fim() <= 0.5;
  int modoFalhou = canalPlano[canalPlanoIdx].modo;
  while (++canalPlanoIdx < canalPlanoN) {
    static char url[NV_MEDIA_URL_MAX + 128];
    RotaTentativa t = canalPlano[canalPlanoIdx];
    if (redir && !t.rota) continue;
    if (semDados && ((!canalViaProxy && t.rota) || t.modo != modoFalhou)) continue;
    const char *origem = mesma->url;
    if (!strncmp(origem, PROXYTS_PREFIXO, strlen(PROXYTS_PREFIXO))) origem += strlen(PROXYTS_PREFIXO);
    if (strlen(origem) + strlen(PROXYTS_PREFIXO) >= sizeof url) return 0;
    canalViaProxy = t.rota;
    video_definir_cabecalhos(mesma->cabecalhos);
    proxyts_definir_cabecalhos(t.rota ? mesma->cabecalhos : "");
    snprintf(url, sizeof url, "%s%s", t.rota ? PROXYTS_PREFIXO : "", origem);
    player_modo_canal_tentativa(t.modo);
    video_definir_modo_live(t.modo);
    canalFonteDesde = SDL_GetTicks();
    canalTentativas++;
    canalMemorizado = 0;
    printf("[canal] source %d: tentativa %d/%d modo=%d rota=%s\n",
           canalFonteIdx, canalPlanoIdx + 1, canalPlanoN, t.modo, t.rota ? "proxy" : "direto");
    player_definir_fonte(url);
    return 1;
  }
  return 0;
}

static int tocarFonteGuardada(int deCw) {
  Stream s;
  char alvo[64];
  Uint32 started = SDL_GetTicks();
  // #618: a fresh automatic choice must use the add-on's current order.
  // Keep the saved link intact for the other selection modes.
  if (ajustes_fonte_prioridade() == 3) return 0;
  // "Escolher a fonte ao reproduzir": a URL da ultima sessao nao toca
  // sozinha. A folha e quem escolhe (detail_pediu_fontes, e o #62 quando a
  // lista chega). O Retomar do Continuar assistindo pede reproducao e cai
  // aqui tambem — com o ajuste ligado ele espera a folha, como o Play.
  // Do card de Continuar assistindo com "Reusar o ultimo link": a fonte
  // guardada toca mesmo com a folha pedida ao reproduzir.
  if (!fontevolta_toca_guardada(ajustes_fonte_manual() && !(deCw && ajustes_link_reusar()),
                                player_id_canal()[0], player_aberto()))
    return 0;
  alvoPlayer(alvo, sizeof alvo);
  if (!alvo[0] || !fontevolta_pegar(alvo, sessao_usuario(), perfis_ativo(), SDL_GetTicks(), &s))
    return 0;
  if (!stream_filtro_permite(&s)) return 0;
  if (fontesmortas_idade(&s) >= 0) {
    fontevolta_esquecer_alvo(alvo, sessao_usuario(), perfis_ativo(), "fonte falhou antes");
    return 0;
  }
  if (servidores_tem(alvo, "movie") || servidores_tem(alvo, "series")) return 0;
  marco("abrir: fonte guardada, sem busca");
  // Tocava com o audio de outra fonte: volta com ele e com a mesma sincronia.
  { static FontevoltaAudio a;
    if (fontevolta_audio(alvo, sessao_usuario(), perfis_ativo(), &a)) {
      audioext_alvo(alvo);
      audioext_retomar(a.url, a.cabecalhos, a.nome, a.idioma, a.faixa, a.offsetMs, a.velocidadePpm);
    } }
  stream_definir_atual(-1);
  voltaFonte = s;
#ifdef NV_TPK
  tbburn_fonte_guardada(s.url, s.hashTorrent[0] ? s.hashTorrent : s.infoHash, s.arquivo, s.tamanhoBytes);
  printf("[tbburn] saved last link record: hashTorrent %s, infoHash %s, file name %s, size %s\n",
         strlen(s.hashTorrent) == 40 ? "yes" : s.hashTorrent[0] ? "not 40 hex" : "none",
         strlen(s.infoHash) == 40 ? "yes" : s.infoHash[0] ? "not 40 hex" : "none",
         s.arquivo[0] ? "yes" : "none", s.tamanhoBytes ? "yes" : "none");
  fflush(stdout);
#endif
#ifdef NV_ANDROID
  stream_contexto_guardado(&s);
#endif
  video_definir_dv(s.dolbyVision);
  video_definir_cabecalhos(s.cabecalhos);
  video_definir_mp4(stream_e_mp4(&s));
  definirFonteVOD(s.url);
  printf("[t] CW local source opened in %u ms; verification async\n",
         (unsigned)(SDL_GetTicks() - started));
  fflush(stdout);
  fontevolta_conferir_fonte(&s);
  preparoEspera = 0; // A late preflight result must not replace local resume.
  voltaAtiva = guardadaTocando = 1;
  voltaDesde = SDL_GetTicks();
  /* Log 18 (owner 23/11/2026): an earlier Play (E03) closed while its source
   * search was still on its way left aguardandoFonte at 1. E09 then opened
   * from its saved link, and when E09's background search finished the
   * automatic pick reopened the same source: E09 started over at 0 s. The
   * saved link plays now, so nothing waits for a decision. */
  if (aguardandoFonte) {
    printf("[fonte] saved link plays: a source wait left from an earlier Play is cleared (no reopen when the search ends)\n");
    fflush(stdout);
    aguardandoFonte = 0;
  }
  return 1;
}
// Test hook for tests/detail_ep_fonte.c. Same function the router calls.
int app_teste_tocar_guardada(void) { return tocarFonteGuardada(0); }
// Test hooks for tests/detail_ep_fonte_trava.c.
void app_teste_cw_tocar(int t, int e) { cwTocarT = t; cwTocarE = e; }
void app_teste_gravar_folha(int t, int e, int tem) { gravarFolhaTocar(t, e, tem); }
int app_teste_consumir_folha(int *t, int *e) { return consumirFolhaTocar(t, e); }
static void vigiarFonteGuardada(void) {
  FontevoltaSinais g = {0};
  const char *motivo = NULL;
  Uint32 desde;
  if (!voltaAtiva || (voltaAtiva == 2 && player_mini_ativo())) return;
  if (!player_aberto() || player_quer_sair() || player_id_canal()[0] || aguardandoFonte) {
    voltaAtiva = 0; return;
  }
  { int d;
    g.falhou = video_falhou() || player_fonte_falhou();
    g.pronto = video_pronto();
    g.duracao = video_duracao();
    g.carregando = player_carregando();
#ifdef NV_ANDROID
    g.quadro = video_quadro_visto();
#endif
    g.conferencia = fontevolta_conferencia();
    g.desdeMs = desde = SDL_GetTicks() - voltaDesde;
    // A saved link has no stream-list index. Keep its recovery watcher
    // after opening so later failures return to normal provider/add-on selection.
    if (voltaAtiva == 2 && !g.falhou) return;
    d = fontevolta_decidir(&g, &motivo);
    if (d == FV_ABRIU) {
      printf("[voltafonte] abriu em %u ms sem busca\n", (unsigned)desde);
      fflush(stdout);
      voltaAtiva = 2;
      return;
    } }
  if (!motivo) return;
  // Ja tinha aberto, e a troca de fonte esta desligada em Ajustes: o cartao de
  // erro, como numa fonte da lista. Sem isto o filme congelava sem aviso.
  if (voltaAtiva == 2 && !fontefalha_ativa() && !ajustes_fonte_repor()) {
    char alvo[64];
    alvoPlayer(alvo, sizeof alvo);
    voltaAtiva = guardadaTocando = 0;
    fontevolta_esquecer_alvo(alvo, sessao_usuario(), perfis_ativo(), motivo);
    if (!player_fonte_falhou()) player_erro_fonte();
    return;
  }
  printf("[voltafonte] recuo para a busca: %s (%u ms)\n", motivo, (unsigned)desde);
  fflush(stdout);
  marco("abrir: fonte guardada falhou, busca normal");
  voltaAtiva = 0;
  player_inicio_motivo(g.falhou || g.pronto || g.conferencia == FV_FALHOU ? PM_FALHA : PM_PRAZO);
  // Sonda isolada so recua; a marca exige erro, clipe curto ou prazo do player.
  if (g.falhou || (g.pronto && g.duracao > 1.0 && g.duracao < 120.0) ||
      (g.carregando && !g.quadro && desde > FONTEVOLTA_PRAZO_MS)) {
    Stream s; char alvo[64];
    alvoPlayer(alvo, sizeof alvo);
    if (!vodTocou && !fonteProvouTocar() &&   // recarregar a lista zera a prova, nao vodTocou
        fontevolta_pegar(alvo, sessao_usuario(), perfis_ativo(), SDL_GetTicks(), &s))
      fontesmortas_marcar(&s);
  }
  { char alvo[64]; alvoPlayer(alvo, sizeof alvo);
    fontevolta_esquecer_alvo(alvo, sessao_usuario(), perfis_ativo(), motivo); }
  if (fonteFalhaPos > 0.0) player_definir_retomada_fonte(fonteFalhaPos);
  esperarRecuperacaoVOD();
  limparFonteVOD();
  renovarListaDoPlayer();
  aguardandoFonte = 1;
}
// ID BASE DO TITULO EM JOGO, sem ":temporada:episodio".
//
// E a chave da preferencia de fonte, e ela e DO TITULO de proposito: o issue
// #56 pede que o episodio seguinte continue na fonte do anterior, entao um
// registro por episodio nao serviria para nada — ele so existiria depois de a
// pessoa ja ter escolhido naquele episodio.
//
// Canal ao vivo nao tem preferencia: a lista dele e outra a cada zapeada, o
// "provedor" e o mesmo para todos os canais do addon, e ali quem manda e o
// watchdog de fonte morta. Devolve vazio, e vazio desliga tudo isto.
static void idBaseDoTitulo(char *dst, size_t tam) {
  const CatItem *c;
  if (tam) dst[0] = 0;
  if (player_id_canal()[0]) return;
  c = cat_item(player_aberto() && !juntosui_escolhendo_filme() ? player_indice() : detail_indice());
  if (!c || !c->imdb[0]) return;
  fontepref_id_base(c->imdb, dst, (unsigned)tam);
}

// O nome que a folha de Fontes poe no titulo de cada linha: o do item que
// idBaseDoTitulo usa (o player aberto, senao o detalhe). Canal fica sem nome
// e a folha cai no addon.
// A IDENTIDADE DA FOLHA DE FONTES, fixada quando ela abre: a obra (id + tipo)
// e o T/E para quem ela foi aberta — a sessao do player (o snapshot de
// player_abrir), ou a obra da pagina (detail_copia_obra), nunca o slot relido.
// `marca` e a geracao da folha: vai com a folha (stream_folha_marca), volta
// com a escolha em "Arquivos desta fonte" e e conferida antes da entrega.
// Escolha de uma folha anterior (outra marca) e obsoleta e cai.
typedef struct { int tem; CatItem c; int t, e; unsigned marca; } FolhaIdent;
static FolhaIdent folhaIdent;
static unsigned folhaMarcas;
static void folhaIdentAgora(FolhaIdent *f) {
  int doPlayer = player_aberto() && !juntosui_escolhendo_filme();
  memset(f, 0, sizeof *f);
  if (player_id_canal()[0]) return;
  if (doPlayer) {
    f->tem = player_ultimo_titulo(&f->c, NULL, NULL);
    player_episodio_atual(&f->t, &f->e);
  } else {
    f->tem = detail_copia_obra(&f->c);
    if (folhaTocarE > 0) { f->t = folhaTocarT; f->e = folhaTocarE; }
    else detail_ep_foco(&f->t, &f->e);
  }
  if (!f->c.imdb[0]) f->tem = 0;
}
static void folhaIdentFixar(void) {
  folhaIdentAgora(&folhaIdent);
  folhaIdent.marca = ++folhaMarcas;
  if (!folhaIdent.marca) folhaIdent.marca = ++folhaMarcas;
  stream_folha_marca(folhaIdent.marca);
}
static void nomeParaFolha(void) {
  folhaIdentFixar();
  const CatItem *c = player_id_canal()[0] ? NULL
                   : cat_item(player_aberto() && !juntosui_escolhendo_filme() ? player_indice() : detail_indice());
  stream_folha_nome(c ? c->titulo : "");
  stream_folha_canal(player_id_canal()[0] != 0 || (c && nv_tipo_canal(c->tipo)));
  stream_folha_item(c ? (player_aberto() && !juntosui_escolhendo_filme() ? player_indice() : detail_indice()) : -1);
}

static void episodioDoDetalhe(void) {
  int t=0,e=0;
  detail_ep_foco(&t,&e);
  player_definir_episodio(t,e);
}

// Canal de portal Stalker: a fonte NAO vem de addon, e o link e de uso unico.
//
// Cada reproducao pede um `create_link` novo. Guardar a URL seria o unico erro
// que este caminho nao perdoa: ela vale minutos, e o que sobrevive a pausa, ao
// zap e a reabertura do app e o `cmd`, que mora em stalker.c.
//
// Bloqueia ~200-600 ms na TV, no fio de desenho. E o mesmo custo que o ramo de
// addon ao lado ja paga: stream_canal_primeira_viva cria fios e os JOINTA
// aqui, gastando ate meio segundo por fonte morta. Uma requisicao e menos que
// isso, e o canal nao abre sem ela de qualquer jeito.
static int montarCanalStalker(const char *id, const char *url) {
  Stream s;
  if (!id || !id[0] || !url || !url[0]) return -1;
  memset(&s, 0, sizeof s);
  snprintf(s.url, sizeof s.url, "%s", url);
  snprintf(s.rotulo, sizeof s.rotulo, "%s", m3u_e_id(id) ? "M3U" : "Portal IPTV");
  snprintf(s.provedor, sizeof s.provedor, "%s", m3u_e_id(id) ? "m3u" : "stalker");
  if (m3u_e_id(id)) m3u_cabecalhos(id, s.cabecalhos, sizeof s.cabecalhos);
  s.fileIdx = -1;
  stream_definir_lista(&s, 1);
  return 0;
}

// Canal Xtream: a URL e estavel e nasce do cadastro (ver xtream.h). Nao vai a
// rede; e o mesmo formato de lista de UMA fonte do portal Stalker.
//
// DUAS FONTES, .m3u8 e .ts (#158), na ordem de xtream_formatos: o que a conta
// declara em allowed_output_formats e o que ja tocou nesta sessao. A troca
// de uma para a outra e o watchdog de canal de sempre (fonte morta ->
// proxima), sem caminho novo. Um painel que nao gera HLS para um canal
// responde "Media Not Found" no .m3u8 e toca no .ts.
// AS FONTES DE UM CANAL XTREAM: o mesmo canal em cada formato que a conta
// aceita (xtream_formatos) e, com a Live TV > Resolucao principal, as OUTRAS
// RESOLUCOES do mesmo canal na lista ("CINEMAX FHD" / "CINEMAX HD", ver
// guia_variantes). A da resolucao escolhida vai primeiro; se nao abrir, o
// watchdog passa para a seguinte. Em Automatica o canal escolhido vai primeiro
// e as variantes ficam de reserva.
static int resolverCanalXtream(void) {
  GuiaVariante v[XT_VARIANTES_MAX], ord[XT_VARIANTES_MAX];
  const char *ext[2];
  int k = xtream_formatos_canal(player_id_canal(), ext), i, j, n = 0, nv, no = 0;
  int alvo = nv_res_opcao_altura(ajustes_livetv_resolucao());
  nv = guia_variantes(player_id_canal(), v, XT_VARIANTES_MAX);
  if (nv < 1) {
    snprintf(v[0].id, sizeof v[0].id, "%s", player_id_canal());
    v[0].nome[0] = 0; v[0].altura = 0; nv = 1;
  }
  if (ajustes_livetv_agrupar()) { memcpy(ord,v,(size_t)nv*sizeof *v);no=nv; }
  else {
    for (j = 0; j < nv; j++) if (nv_res_preferida(v[j].altura, alvo)) ord[no++] = v[j];
    for (j = 0; j < nv; j++) if (!nv_res_preferida(v[j].altura, alvo)) ord[no++] = v[j];
  }
  // Ate 3 fontes por variante que existe (proxy + 2 formatos). As 3 x
  // XT_VARIANTES_MAX fixas eram 6,3 MiB; stream_definir_lista copia a lista.
  const int cap = 3 * no;
  Stream *s NV_TEMP = calloc((size_t)cap, sizeof *s);
  if (!s) return -1;
  for (j = 0; j < no; j++)
    for (i = 0; i < k && n < cap; i++) {
      char url[NV_MEDIA_URL_MAX];
      const char *f = !strcmp(ext[i], "ts") ? "TS" : "HLS";
      if (!xtream_url_formato(ord[j].id, ext[i], url, sizeof url)) continue;
      // PROXY DE TS (#158, proxyts.h): a primeira fonte de cada variante vai
      // pelo proxy local — HLS (ou .ts que o painel responde com playlist) vira
      // TS continuo; o que ja e TS continuo o proxy redireciona direto. As
      // fontes diretas ficam atras, de reserva.
      int inicio = n;
      int salvoProxy = guia_proxy_do_canal(player_id_canal(), -1);
      int lembrado = rotahost_rota(url);
      int incluirProxy = salvoProxy < 0 ? (lembrado >= 0 || ajustes_livetv_proxy()) : salvoProxy;
      if (!i && !xtream_conexoes_limitadas() && incluirProxy && proxyts_disponivel() && n < cap - 1) {
        snprintf(s[n].url, sizeof s[n].url, "%s%s", PROXYTS_PREFIXO, url);
        if (strcmp(ord[j].id, player_id_canal()) && ord[j].nome[0])
          snprintf(s[n].rotulo, sizeof s[n].rotulo, "Xtream (%s, proxy) · %s", f, ord[j].nome);
        else snprintf(s[n].rotulo, sizeof s[n].rotulo, "Xtream (%s, proxy)", f);
        snprintf(s[n].provedor, sizeof s[n].provedor, "%s", "xtream");
        snprintf(s[n].canalVariante, sizeof s[n].canalVariante, "%s", ord[j].id);
        s[n].altura = ord[j].altura;
        s[n].fileIdx = -1;
        n++;
      }
      snprintf(s[n].url, sizeof s[n].url, "%s", url);
      if (strcmp(ord[j].id, player_id_canal()) && ord[j].nome[0])
        snprintf(s[n].rotulo, sizeof s[n].rotulo, "Xtream (%s) · %s", f, ord[j].nome);
      else snprintf(s[n].rotulo, sizeof s[n].rotulo, "Xtream (%s)", f);
      snprintf(s[n].provedor, sizeof s[n].provedor, "%s", "xtream");
      snprintf(s[n].canalVariante, sizeof s[n].canalVariante, "%s", ord[j].id);
      s[n].altura = ord[j].altura;
      s[n].fileIdx = -1;
      n++;
      if (n - inicio == 2 && salvoProxy < 0 && lembrado == 0 &&
          !(ajustes_timeshift_local() && ajustes_livetv_proxy())) {
        Stream tmp = s[inicio]; s[inicio] = s[inicio + 1]; s[inicio + 1] = tmp;
      }
    }
  if (!n) return -1;
  if (nv > 1 || alvo)
    printf("[livetv] xtream: %d variante(s) do canal, %d fonte(s); resolucao principal %dp, primeira %s\n",
           nv, n, alvo, s[0].rotulo);
  stream_definir_lista(s, n);
  return 0;
}

// CANAL DE LISTA M3U (M9): UMA fonte, a URL guardada no canal, com o
// User-Agent e o Referer da lista (|user-agent=, #EXTVLCOPT). O resto (proxy de
// TS, cabecalhos em todo pedido, fonte direto de reserva) e o caminho de canal
// de addon (urlCanal). A URL pode ter usuario e senha: nunca vai para o log.
static int resolverCanalM3u(void) {
  GuiaVariante variants[XT_VARIANTES_MAX];
  int count=guia_variantes(player_id_canal(),variants,XT_VARIANTES_MAX),n=0;
  if(count<1){snprintf(variants[0].id,sizeof variants[0].id,"%s",player_id_canal());variants[0].nome[0]=0;count=1;}
  Stream *sources NV_TEMP=calloc((size_t)count,sizeof *sources);
  if(!sources)return -1;
  for(int i=0;i<count;i++){
    Stream *s=&sources[n];char ua[256],ref[256];
    if(!guia_m3u_canal(variants[i].id,s->url,sizeof s->url,ua,sizeof ua,ref,sizeof ref))continue;
    size_t u=0;
    if(ua[0])u+=(size_t)snprintf(s->cabecalhos+u,sizeof s->cabecalhos-u,"User-Agent: %s\n",ua);
    if(ref[0])snprintf(s->cabecalhos+u,sizeof s->cabecalhos-u,"Referer: %s\n",ref);
    snprintf(s->rotulo,sizeof s->rotulo,"M3U · %s",variants[i].nome);
    snprintf(s->provedor,sizeof s->provedor,"m3u");
    snprintf(s->canalVariante,sizeof s->canalVariante,"%s",variants[i].id);
    s->altura=nv_res_do_texto(variants[i].nome);s->mp4=strstr(s->url,".mp4")!=NULL;s->fileIdx=-1;n++;
  }
  if(!n)return -1;
  stream_definir_lista(sources,n);
  return 0;
}

// O CARTAO DE ERRO DO CANAL XTREAM diz o que se sabe (#158). O generico
// "nao foi possivel abrir a fonte" era tudo o que a pessoa via — e no registro
// 6314 nem isso ficava, porque o "voltou a entregar" tirava o cartao. A conta
// (xtream_conta_ler, no fio do guia) explica os casos em que NENHUM canal
// toca; o erro do pipeline, o deste canal.
static void motivoCanalXtream(char *t, size_t nt, char *d, size_t nd) {
  XtreamConta c;
  const char *err = video_erro_texto();
  int aviso = xtream_conta_canal(player_id_canal(), &c) ? xtream_conta_aviso(&c, (long long)time(NULL)) : XA_NADA;
  // SO UM FORMATO TENTADO (#158, registro 13776): a conta declara
  // allowed_output_formats=["ts"], a lista do canal tem uma fonte so, e o
  // cartao dizia "nao abriu em HLS nem em TS" sem HLS nenhum ter sido pedido.
  const char *ext[2], *umFormato = NULL;
  if (xtream_formatos_canal(player_id_canal(), ext) == 1) umFormato = !strcmp(ext[0], "ts") ? "TS" : "HLS";
  if (aviso == XA_EXPIRADA) {
    snprintf(t, nt, "%s", i18n("A assinatura Xtream venceu."));
    snprintf(d, nd, "%s", i18n("Renove com o seu provedor. Os canais voltam sozinhos depois disso."));
  } else if (aviso == XA_DESATIVADA || aviso == XA_RECUSOU) {
    snprintf(t, nt, "%s", i18n("O provedor desativou esta conta Xtream."));
    snprintf(d, nd, "%s", i18n("Fale com o seu provedor ou confira o cadastro em Ajustes."));
  } else if ((xtream_conexoes_limitadas() && aviso == XA_TELAS_CHEIAS) || (xtream_conexoes_limitadas() && err &&
             (strstr(err, "403") || strstr(err, "458") || strstr(err, "509")))) {
    snprintf(t, nt, "%s", i18n("Esta linha está em uso em outra tela"));
    snprintf(d, nd, "%s", i18n("Feche o Xtream em outro aparelho e tente de novo."));
  } else if (aviso == XA_TELAS_CHEIAS) {
    snprintf(t, nt, i18n("Todas as telas da conta Xtream estão em uso (%d de %d)."), c.conexoes, c.maxConexoes);
    snprintf(d, nd, "%s", i18n("Feche o Xtream em outro aparelho e tente de novo."));
  } else if (err && err[0]) {
    snprintf(t, nt, "%s", i18n("O provedor não entregou este canal."));
    if (umFormato) snprintf(d, nd, i18n("Resposta do servidor: %s. A conta só permite %s."), err, umFormato);
    else snprintf(d, nd, i18n("Resposta do servidor: %s. HLS e TS foram tentados."), err);
  } else {
    if (umFormato) snprintf(t, nt, i18n("O canal não abriu em %s."), umFormato);
    else snprintf(t, nt, "%s", i18n("O canal não abriu em HLS nem em TS."));
    snprintf(d, nd, "%s", i18n("O vídeo chegou, mas a TV não começou a tocar. Envie o registro em Ajustes."));
  }
}
static void erroCanalXtream(void) {
  char t[160], d[200];
  motivoCanalXtream(t, sizeof t, d, sizeof d);
  player_erro_fonte_motivo(t, d);
}
// O QUE O PROVEDOR MANDA DE VERDADE (#158). Quando o canal Xtream morre por
// "dado chegando e decoder mudo" e nao ha outra fonte, o pipeline e fechado e
// um fio le o comeco do mesmo .ts e a playlist .m3u8 do mesmo canal, e escreve
// no registro: e TS? que codecs a PMT declara? o SPS e 10 bits? a .m3u8 existe
// mesmo com allowed_output_formats=ts? Na C4 do pasha o uMS fica 45 s com 36 s
// de buffer sem nunca dizer o que recebeu (registro 14195), e outro app na
// mesma TV toca o canal — sem isto nao ha como saber o que muda. So diagnostico:
// nada aqui decide reproducao. Uma vez por canal; o pipeline fecha antes porque
// a conta tem 1 tela so (telas=0/1) e uma segunda conexao seria recusada.
static void *sondarCanalXtreamFio(void *u) {
  char *id = u, url[NV_MEDIA_URL_MAX], fin[NV_MEDIA_URL_MAX], r[600];
  long n = 0;
  int st = 0, er = 0;
  char *b;
  sleep(1);
  if (xtream_url_formato(id, "ts", url, sizeof url)) {
    fin[0] = 0;
    b = rede_baixar_trecho_st(url, 8, 0, 786431, &n, &st, &er, fin, sizeof fin);
    if (b && n > 0) {
      TsSonda ts;
      ts_sondar((const unsigned char *)b, n, &ts);
      ts_resumo(&ts, r, sizeof r);
    } else memcpy(r, "-", 2);
    printf("[xtream] sonda ts: HTTP %d curl=%d %ld B%s | %s\n", st, er, n,
           fin[0] && strcmp(fin, url) ? " (redirecionado)" : "", r);
    free(b);
  }
  if (xtream_url_formato(id, "m3u8", url, sizeof url)) {
    int linhas = 0, ts = 0;
    n = 0; st = 0; er = 0;
    b = rede_baixar_trecho_st(url, 6, 0, 65535, &n, &st, &er, NULL, 0);
    if (b && n > 0) {
      const char *q;
      for (q = b; q && *q; q = strchr(q, '\n')) {
        if (*q == '\n') q++;
        if (!*q) break;
        if (*q != '#') { linhas++; if (strstr(q, ".ts")) ts++; }
      }
    }
    printf("[xtream] sonda m3u8: HTTP %d curl=%d %ld B, %s, %d entrada(s) (%d .ts)\n", st, er, n,
           b && n >= 7 && !strncmp(b, "#EXTM3U", 7) ? "comeca com #EXTM3U" : "NAO e playlist",
           linhas, ts);
    free(b);
  }
  fflush(stdout);
  free(id);
  return NULL;
}
static void sondarCanalXtream(const char *id) {
  static char ultimo[80];
  pthread_t t;
  char *c;
  if (!id || !id[0] || !strcmp(ultimo, id) || xtream_conexoes_limitadas()) return;
  snprintf(ultimo, sizeof ultimo, "%s", id);
  c = strdup(id);
  if (!c) return;
  if (pthread_create(&t, NULL, sondarCanalXtreamFio, c) == 0) pthread_detach(t);
  else free(c);
}
// CANAL QUE NAO ABRE NA PREVIA DO GUIA (ou no PiP): a miniatura sai e a ilha
// diz qual canal falhou e por que. Era quieta para tudo que nao fosse Xtream —
// na TCL (23/12) um M3U com 403/404 ficou 3,4 s sem nada e sumiu sem uma
// palavra. `motivo` NULL usa o que se sabe do canal.
#define AVISO_PREVIA "previa-canal"
static void falhaCanalMini(const char *motivo) {
  char t[160], d[200], nome[96], txt[300];
  if (!motivo || !motivo[0]) {
    if (xtream_e_id(player_id_canal())) motivoCanalXtream(t, sizeof t, d, sizeof d);
    else snprintf(t, sizeof t, "%s", i18n("Nenhuma fonte deste canal abriu agora"));
    motivo = t;
  }
  if (player_titulo_canal()[0])
    snprintf(txt, sizeof txt, "%s \xc2\xb7 %s", ilha_forte(nome, sizeof nome, player_titulo_canal()), motivo);
  else snprintf(txt, sizeof txt, "%s", motivo);
  player_fechar_mini();
  { IlhaAvisoEx av = {0};
    av.chave = AVISO_PREVIA; av.tipo = ILHA_ERRO; av.texto = txt; av.ms = 4500u; av.comHora = 1;
    ilha_avisar_ex(&av); }
}

// Preparar a fonte ao abrir o titulo (ver prepararAoAbrir, mais abaixo).
static void preparoGuardar(FonteJob *job);
static int  preparoUsar(const char *alvoPlay, int lembrada, int *idx);
static int preparoEmCurso(const char *alvo, int lembrada);
static void preparoVigiar(void);
static void preparoInvalidar(void);

// A primeira sonda pode falhar e deixar uma alternativa inferior. Valide
// antes de publicar a URL e de novo se a lista mudar ate o consumo pela UI.
static int trocaCurtaValida(int destino) {
  if (destino < 0 || !nv_perfil_fonte_atual(fonteCurtaPerfil) || stream_atual() != fonteCurtaOrigem) return 0;
#if defined(NV_ANDROID) && NV_QUALIDADE_ADAPTAVEL
  if (leveNoPedido()) return stream_troca_leve(fonteCurtaLista, fonteCurtaOrigem, destino);
#endif
  return stream_troca_sem_perda(fonteCurtaLista, fonteCurtaOrigem, destino);
}
// O -1 sozinho devolveria a escolha ao seletor do novo perfil. Encerrar
// a espera sem adotar a URL nem as tentativas da copia do worker.
static void encerrarPedidoVencido(void) {
  aguardandoFonte = fonteFalhaEsperando = fonteFalhaAutoHealMotivo = fonteEsgotadaMotivo = 0;
  temRespostaVOD = 0;
  largarFonteParcial();
  fonteNextManualIdx = -1;
  fonteEscolhida = -1;
  fonteVODAutomatica = 0;
  fonteVODDesde = fonteManualDesde = 0;
  limparTrocaCurta();
  if ((player_aberto() || player_mini_ativo()) && !player_quer_sair()) {
    // O erro e do pedido. O guia de addons nao tem um provedor a corrigir.
    falhaVODOrientada = 1;
    player_erro_fonte();
  }
}
static int origemCurtaMudou(void) {
  return fonteCurtaOrigem >= 0 &&
         (!nv_perfil_fonte_atual(fonteCurtaPerfil) || stream_atual() != fonteCurtaOrigem ||
          stream_lista_geracao() != fonteCurtaLista);
}
static void recusarTrocaCurta(void) {
  // Uma troca de perfil nunca abre a folha da conta anterior.
  if (!nv_perfil_fonte_atual(fonteCurtaPerfil)) { encerrarPedidoVencido(); return; }
  aguardandoFonte = fonteFalhaEsperando = fonteFalhaAutoHealMotivo = fonteEsgotadaMotivo = 0;
  temRespostaVOD = 0;
  fonteEscolhida = -1;
  if (fonteCurtaMantida && !origemCurtaMudou()) {
    // A fonte original continua abrindo. Não reiniciar seu relógio nem
    // tentar outra previsão a cada quadro até o prazo normal.
    fonteLeve = fonteLeveAntes;
    limparTrocaCurta();
    return;
  }
  // Nao entregar uma falha curta a busca parcial, ao Sense ou a outra
  // tentativa sem a restricao. A folha ja oferece a escolha explicita.
  limparFonteVOD();
  if ((player_aberto() || player_mini_ativo()) && !player_quer_sair()) senseEscalarErroVOD(2);
}
// Uma troca de lista no mesmo perfil ainda oferece a escolha manual
// no prazo curto. Uma troca de perfil nunca abre a folha da conta anterior.
static int validarOrigemVOD(OrigemPedidoFonte origem) {
  if (!nv_perfil_fonte_atual(origem.perfil)) encerrarPedidoVencido();
  else if (origem.lista == stream_lista_geracao()) return 1;
  else if (fonteNextManualIdx >= 0) {
    // Next manual sem correspondencia segue para a folha, nunca para outra URL.
    fonteEscolhida = -1;
    aguardandoFonte = 2;
    // So a folha passa para a nova lista. Revalidar a sessao ate o consumo.
    fonteRespostaOrigem = (OrigemPedidoFonte){origem.perfil, stream_lista_geracao()};
    temRespostaVOD = 1;
  } else if (trocaCurtaPendente()) recusarTrocaCurta();
  else encerrarPedidoVencido();
  return 0;
}
// Conferida a cada quadro da espera entre lotes e de novo depois do marco.
// A sessao vem antes da lista: quando ela vence, addons.c tambem esvazia a
// lista. Com a sessao valida, a mesma busca pode republicar a lista com outra
// geracao (progRepublicar); a escolha recomeca nela, sem o piso antigo.
static int fonteParcialValida(void) {
  if (!fonteParcial) return 1;
  if (!nv_perfil_fonte_atual(fonteParcialOrigem.perfil)) {
    encerrarPedidoVencido();
    return 0;
  }
  if (fonteParcialOrigem.lista != stream_lista_geracao()) largarFonteParcial();
  return 1;
}
static int descartarFonteJobVencido(FonteJob *job) {
  if (nv_perfil_fonte_atual(job->sessaoPerfil)) return 0;
  // A sessao pode vencer com o player aberto. Se ha um sucessor, so
  // ele decide o destino da espera depois de liberar o slot antigo.
  if ((jobDeTrocaVOD(job->tipo) || jobDeEntradaVOD(job->tipo)) &&
      aguardandoFonte == 2 && fonteEscolhida == -2 &&
      job->geracao == fontePedidoGeracao &&
      job->geracao == atomic_load_explicit(&stalkerGeracao, memory_order_acquire) &&
      (!fontePendenteTipo || fontePendenteGeracao != job->geracao)) {
    if (job->tipo == FJOB_ADDON && antAberta >= 0) {
      // A UI decide se ainda ha um video real em curso, sem adotar o resultado.
      fonteRespostaOrigem = (OrigemPedidoFonte){job->sessaoPerfil, job->listaGeracao};
      temRespostaVOD = 1;
      fonteEscolhida = -1;
    } else encerrarPedidoVencido();
  }
  fontefalha_sessao_liberar(job->falha); job->falha = NULL;
  addons_consulta_liberar(job->consulta); job->consulta = NULL;
  free(job->fontesVariantes); job->fontesVariantes = NULL;
  return 1;
}
static int validarOrigemEntregaVOD(void) {
  if (!temRespostaVOD) return 1;
  if (antAberta >= 0 &&
      (!nv_perfil_fonte_atual(fonteRespostaOrigem.perfil) ||
       fonteRespostaOrigem.lista != stream_lista_geracao()))
    desfazerAntecipada("pedido vencido");
  return validarOrigemVOD(fonteRespostaOrigem);
}

// Um unico worker pode existir. O fio de desenho so junta depois de DONE;
// enquanto RUNNING, uma troca invalida por geracao e agenda o pedido seguinte.
// Assim Xtream (sincrono) nao espera Stalker e addon nao reutiliza o handle.
static void processarFonteJob(void) {
  FonteJob *job = &fonteJob;
  int tipo, renovando, resultado, estado, mesmoId = 1;
  Uint32 prazo;
  unsigned geracao;
  char id[80], url[NV_MEDIA_URL_MAX];
  int aplicar;
  if (!fioFonteVivo ||
      atomic_load_explicit(&job->estado, memory_order_acquire) != FJOB_DONE)
    return;
  pthread_join(fioFonte, NULL);
  fioFonteVivo = 0;
  estado = atomic_load_explicit(&job->estado, memory_order_relaxed);
  (void)estado;
  tipo = job->tipo; renovando = job->renovando; resultado = job->resultado;
  prazo = job->prazo; geracao = job->geracao;
  snprintf(id, sizeof id, "%s", job->id);
  snprintf(url, sizeof url, "%s", job->url);
  atomic_store_explicit(&job->estado, FJOB_IDLE, memory_order_release);
  if (descartarFonteJobVencido(job)) goto iniciarPendente;
  if (tipo == FJOB_PREPARO || tipo == FJOB_PREPARO_FALHA) {
    // Resposta do preparo (ver prepararAoAbrir): guarda, e se o Play ja estava
    // esperando por ela, entrega no ato. Nunca passa pelo bloco generico.
    if (job->preparoRodada == atomic_load_explicit(&preparoGeracao, memory_order_acquire))
      preparoRodando = 0;
    preparoGuardar(job);
    if (preparoEspera) {
      char alvoP[64];
      int idx;
      preparoEspera = 0;
      alvoPlayer(alvoP, sizeof alvoP);
      if (aguardandoFonte == 2 && preparoUsar(alvoP, preparoLembradaPlay, &idx)) {
        fonteEscolhida = idx;
        limparFontePendente();   // o pedido normal que esperava na fila nao e mais preciso
        printf("[fonte] preparada ao abrir: o Play esperou por ela e abriu\n");
        fflush(stdout);
      } else if (aguardandoFonte == 2) {
        // O resultado obsoleto/falho sai uma unica vez. O Play prossegue
        // pelo caminho frio e nunca espera por um worker ja recolhido.
        if (fontefalha_ativa()) {
          if (!iniciarPoliticaFonte(preparoLembradaPlay, 0)) fonteEscolhida = -1;
          else {
            fontePendenteTipo = FJOB_FALHA;
          }
        } else { fa_nova_rodada(); fontePendenteTipo = FJOB_ADDON; }
        fontePendenteGeracao = fontePedidoGeracao;
        fontePendenteOrigem = fonteParcial ? fonteParcialOrigem :
            (OrigemPedidoFonte){job->sessaoPerfil, stream_lista_geracao()};
        fontePendenteRenovando = 0; fontePendenteId[0] = 0;
      }
    }
    fontefalha_sessao_liberar(job->falha); job->falha = NULL;
  }
  aplicar = geracao == fontePedidoGeracao &&
            geracao == atomic_load_explicit(&stalkerGeracao, memory_order_acquire);
  if (tipo == FJOB_PREPARO || tipo == FJOB_PREPARO_FALHA) aplicar = 0;
  if (jobDeEntradaVOD(tipo) && fontePendenteTipo && fontePendenteGeracao == geracao)
    aplicar = 0;
  if (aplicar && aguardandoFonte == 2 && (jobDeTrocaVOD(tipo) || jobDeEntradaVOD(tipo))) {
    temRespostaVOD = 1;
    fonteRespostaOrigem = (OrigemPedidoFonte){job->sessaoPerfil, job->listaGeracao};
    int espera = tipo == FJOB_FALHA && job->falhaEstado == FONTEFALHA_ESPERAR;
    int mesma = job->origemCurta == fonteCurtaOrigem && !origemCurtaMudou() &&
                job->listaGeracao == fonteCurtaLista;
    int recusar = jobDeTrocaVOD(tipo) && trocaCurtaPendente() &&
        (!mesma || atomic_load_explicit(&job->cancelarReserva, memory_order_acquire) ||
         (!espera && !trocaCurtaValida(resultado)));
    if (descartarFonteJobVencido(job)) goto iniciarPendente;
    if (recusar) {
      // A cota pertence à sessão, mesmo se nenhuma reserva responder.
      if (mesma && fonteCurtaMantida) {
        if (tipo == FJOB_FALHA && fonteFalha && job->falha && fonteFalhaLista == fonteCurtaLista) {
          fontefalha_sessao_liberar(fonteFalha);
          fonteFalha = job->falha; job->falha = NULL;
        } else if (tipo == FJOB_PROXIMA_VOD) fonteVODTentativas += job->conferidas;
      }
      fontefalha_sessao_liberar(job->falha); job->falha = NULL;
      recusarTrocaCurta();
      goto iniciarPendente;
    }
  }
  if (tipo == FJOB_RENOVAR_VOD) {
    if (aplicar && vodRenovandoDesde && aguardandoFonte == 2 &&
        player_aberto() && !player_quer_sair()) {
      aguardandoFonte = 0; vodRenovandoDesde = 0;
      if (resultado >= 0 && addons_consulta_atual(job->consulta) &&
          stream_vod_renovada_aplicar(resultado, job->listaGeracao,
                                     &job->renovada, job->sessaoPerfil)) {
        const Stream *s = stream_item(resultado);
        stream_definir_atual_automatico(resultado);
        video_definir_cabecalhos(s->cabecalhos);
        player_definir_retomada_fonte(vodRenovarPos);
        player_inicio_motivo(PM_REPETE);
        definirFonteVOD(s->url);
        vodRenovou = 1;
        fonteVODDesde = fonteManualDesde = inicioPrazoFonte();
      } else player_erro_fonte_motivo(i18n("A fonte não respondeu a tempo."), NULL);
    }
    addons_consulta_liberar(job->consulta); job->consulta = NULL;
  } else if (tipo == FJOB_FALHA) {
    aplicar = aplicar && fonteFalha && job->listaGeracao == fonteFalhaLista &&
              job->listaGeracao == stream_lista_geracao() &&
              (player_aberto() || player_mini_ativo()) && !player_quer_sair();
    if (aplicar) {
      int espera = job->falhaEstado == FONTEFALHA_ESPERAR;
      // A publicacao trava a sessao e pode recusar uma troca de perfil.
      // So adotar o orcamento do clone depois dessa verificacao.
      int curta = trocaCurtaPendente(); // a confirmacao publica o link depois
      int aceita = !espera && !curta && resultado >= 0 &&
          stream_falha_aplicar_sessao(resultado, job->listaGeracao, job->servico, url, job->sessaoPerfil);
      if (descartarFonteJobVencido(job)) goto iniciarPendente;
      fontefalha_sessao_liberar(fonteFalha);
      fonteFalha = job->falha; job->falha = NULL;
      fonteFalhaEsperando = espera;
      fonteFalhaN = stream_n();
      if (!espera && curta) {
        // A mesma linha pode ganhar outro link. Não substituir o link em
        // uso se a original responder entre esta coleta e o consumo.
        fonteCurtaServico = job->servico;
        snprintf(fonteCurtaUrl, sizeof fonteCurtaUrl, "%s", url);
        fonteEscolhida = resultado;
      } else fonteEscolhida = espera ? -2 : (aceita ? resultado : -1);
      if (!fonteFalhaEsperando) {
        int motivo = fonteFalhaAutoHealMotivo;
        fonteFalhaAutoHealMotivo = 0;
        if (fonteEscolhida < 0 && trocaCurtaPendente()) recusarTrocaCurta();
        else if (fonteEscolhida < 0) {
          // Antes do Sense: ao escalar ele mesmo abre a folha.
          int guarda = job->falhaEstado == FONTEFALHA_FIM && motivo > 0 &&
                       !addons_busca_parcial() && !stream_folha_aberta();
          if (!senseTentarAutoHealEsgotamento(job->falhaEstado, motivo) && guarda)
            fonteEsgotadaMotivo = motivo;
        }
      }
    } else if (geracao == fontePedidoGeracao &&
               geracao == atomic_load_explicit(&stalkerGeracao, memory_order_acquire) &&
               aguardandoFonte == 2) {
      // Lista substituida durante a rede: nunca deixar o player esperando
      // uma resposta rejeitada nem abrir um indice da lista anterior.
      fonteEscolhida = -1;
    }
    fontefalha_sessao_liberar(job->falha); job->falha = NULL;
  } else if (tipo == FJOB_STALKER) {
    const char *idAtual = player_id_canal();
    int atual=stream_atual();
    const Stream *variante=stream_item(atual);
    int agrupado=renovando && variante && variante->canalVariante[0];
    mesmoId = idAtual[0] && !strcmp(id, agrupado ? variante->canalVariante : idAtual);
    if (renovando) {
      int sessao = (player_aberto() || player_mini_ativo()) && !player_quer_sair();
      Stream renovada;
      if(agrupado){renovada=*variante;snprintf(renovada.url,sizeof renovada.url,"%s",url);}
      if (aplicar && mesmoId && sessao && resultado == 0 && url[0] &&
          (agrupado ? stream_vod_renovada_aplicar(atual,job->listaGeracao,&renovada,job->sessaoPerfil)
                    : montarCanalStalker(id, url) == 0)) {
        int indice=agrupado?atual:0;
        const Stream *s = stream_item(indice);
        stalkerRenovando = 0;
        stalkerTentativas++;
        stream_definir_atual(indice);
        canalFonteIdx = indice;
        canalFonteDesde = SDL_GetTicks();
        canalViaProxy = 0;
        if (s) {
          static char viaProxy[NV_MEDIA_URL_MAX + 128];
          player_definir_fonte(urlCanal(s, viaProxy, sizeof viaProxy));
        }
        marco("canal: link renovado");
      } else if (aplicar && mesmoId) {
        stalkerRenovando = 0;
        canalFonteIdx = agrupado ? atual : -1;
        if (agrupado) stalkerTentativas = CANAL_STALKER_TENTATIVAS;
        else if (sessao) {
          if (player_mini_ativo()) falhaCanalMini(NULL);
          else player_erro_fonte();
        }
      }
      aplicar = 0; // renovacao ja foi aplicada aqui, nunca no bloco generico
    } else if (aplicar && mesmoId &&
               (player_aberto() || player_mini_ativo()) && !player_quer_sair() &&
               resultado == 0 && url[0] &&
               montarCanalStalker(id, url) == 0) {
      fonteEscolhida = 0;
      canalFontePrazo = CANAL_FONTE_PRAZO_MS;
    } else if (aplicar) {
      fonteEscolhida = -1;
    }
  } else if (tipo == FJOB_VARIANTES) {
    if(aplicar){
      stream_definir_lista(job->fontesVariantes,job->nFontesVariantes);
      fonteEscolhida=job->nFontesVariantes?0:-1;
      canalFontePrazo=CANAL_FONTE_PRAZO_MS;
    }
    free(job->fontesVariantes);job->fontesVariantes=NULL;
  } else if (aplicar && tipo == FJOB_PROXIMA_VOD) {
    concluirProximaVOD(resultado, job->conferidas, job->listaGeracao);
  } else if (aplicar) {
    fonteEscolhida = tipo == FJOB_NEXT_MANUAL &&
                     job->listaGeracao != stream_lista_geracao()
                      ? -1 : resultado;
    if (tipo == FJOB_CANAL) canalFontePrazo = prazo;
  }
iniciarPendente:
  // O job antigo foi recolhido. Só agora o slot pode receber o pedido que
  // ficou pendente durante a troca; uma geracao nova torna o pendente obsoleto.
  if (fontePendenteTipo &&
      (fontePendenteRenovando || aguardandoFonte == 2) &&
      fontePendenteGeracao == fontePedidoGeracao &&
      fontePendenteGeracao == atomic_load_explicit(&stalkerGeracao, memory_order_acquire)) {
    int pTipo = fontePendenteTipo, pRenovando = fontePendenteRenovando;
    unsigned pGeracao = fontePendenteGeracao;
    int origemVOD = jobDeTrocaVOD(pTipo) || jobDeEntradaVOD(pTipo);
    OrigemPedidoFonte origem = origemVOD ? fontePendenteOrigem : origemPedidoFonte();
    char pId[80];
    snprintf(pId, sizeof pId, "%s", fontePendenteId);
    limparFontePendente();
    if (origemVOD && !validarOrigemVOD(origem)) return;
    // O worker anterior pode ter publicado depois que o sucessor entrou na fila.
    if (pTipo == FJOB_ADDON) fa_nova_rodada();
    if (iniciarFonteJob(pTipo, pGeracao, pId, pRenovando, origem) < 0) {
      if (origemVOD && !validarOrigemVOD(origem)) return;
      if (pRenovando) stalkerRenovando = 0;
      else if (trocaCurtaPendente()) recusarTrocaCurta();
      else fonteEscolhida = -1;
    }
  }
}
static void cancelarFonteSeSaiu(void) {
  // Voltar pode chegar antes de o worker iniciar ou depois de ele publicar
  // DONE. Invalide a troca desta sessao nos dois casos, sem cancelar o PiP.
  int proximaVOD = aguardandoFonte == 2 &&
      (temRespostaVOD ||
       (fioFonteVivo && (fonteJob.tipo == FJOB_PROXIMA_VOD || jobDeEntradaVOD(fonteJob.tipo)) &&
        fonteJob.geracao == fontePedidoGeracao) ||
       fontePendenteTipo == FJOB_PROXIMA_VOD || jobDeEntradaVOD(fontePendenteTipo));
  // O link expirado tambem pode ser renovado sem politica de provedores.
  // Ao sair, o prazo dessa consulta nao pode sobreviver a reproducao.
  // Entre dois lotes nao ha worker, mas o pedido continua em curso.
  int recuperandoVOD = fonteFalha || proximaVOD || vodRenovandoDesde ||
                       (fonteParcial && aguardandoFonte);
  int jobSessao = (fioFonteVivo && (fonteJob.tipo == FJOB_STALKER || fonteJob.tipo == FJOB_FALHA ||
                                                  fonteJob.tipo == FJOB_RENOVAR_VOD)) ||
                   fontePendenteTipo == FJOB_STALKER || fontePendenteTipo == FJOB_FALHA ||
                   fontePendenteTipo == FJOB_RENOVAR_VOD || recuperandoVOD;
  if (jobSessao &&
      (player_quer_sair() || (!player_aberto() && !player_mini_ativo()))) {
    novaGeracaoFonte();
    stalkerRenovando = 0;
    fonteEscolhida = -1;
    canalFonteIdx = -1;
    limparFontePendente();
    if (recuperandoVOD) { aguardandoFonte = 0; limparFonteVOD(); }
    // POST de metadados do servidor P2P EXTERNO ("Sem limite" = 7 dias):
    // Voltar tem de cortar na hora, nao so quando o motor embutido esta de pe.
    p2p_cancelar();
  }
}

static int motivoDebridExpiracao(char *motivo, size_t n) {
  int proxima = -1;
  DebridStatusConta aviso, primeiro = {0};
  for (int q = 0; q < DEBRID_N; q++) {
    if (!debrid_aviso_expiracao(q, &aviso)) continue;
    if (aviso.expirado) {
      snprintf(motivo, n, "%s", i18n("Sua conta de debrid expirou — renove o plano em seu provedor"));
      return 1;
    }
    if (aviso.data[0] && (proxima < 0 || aviso.tempoExpiracao < primeiro.tempoExpiracao)) {
      proxima = q;
      primeiro = aviso;
    }
  }
  if (proxima < 0) return 0;
  char vencimento[96];
  snprintf(vencimento, sizeof vencimento, i18n("premium até %s"), primeiro.data);
  snprintf(motivo, n, "%s · %s", debrid_servico_nome(proxima), vencimento);
  return 1;
}

// NENHUMA FONTE, COM A CAUSA NO CARTAO (issue #112). Antes daqui saia sempre
// o cartao generico: "Nao foi possivel abrir a fonte / Abra Fontes para
// escolher outra opcao" — num canal cuja lista veio vazia, nada foi aberto e
// a folha de Fontes estaria vazia, entao as duas frases mandavam a pessoa a
// um lugar sem saida. No registro 1647 (Samsung) foram oito canais assim e o
// relato foi "tela preta". A causa ja existia para a folha de fontes
// (addons_motivo_vazio); aqui ela vira o titulo do cartao. Sem causa
// conhecida (lista do cache, ou houve fonte e nenhuma serviu) o canal ainda
// ganha uma frase de canal, e o filme fica com a generica.
static Uint32 cartaoSemResposta;   // saiu antes de o detector decidir
static const char *erroSemFonte(void) {
  char motivo[160];
  const char *dica = NULL;
  int canal = player_id_canal()[0] != 0;
  int semPlano = debrid_sem_plano();
  if (canal && player_mini_ativo()) {
    falhaCanalMini(addons_motivo_vazio(motivo, sizeof motivo) ? motivo : NULL);
    return NULL;
  }
  if (!canal && stream_filtro_bloqueou()) {
    player_erro_fonte_motivo(i18n("Nenhuma fonte passa pelos filtros"),
        i18n("Revise os filtros em Fontes e addons."));
    playetapa_log(PE_FILTRO, stream_n(), 0);
    return NULL;
  }
  // CONTA DE DEBRID SEM PLANO vem antes de tudo: e a causa que a pessoa pode
  // resolver, e "nenhuma fonte serve" sozinho a mandava procurar outra fonte
  // do mesmo servico (registros 1731-1774). O aviso fica marcado como dado.
  PlayEtapa etapa = PE_DESCONHECIDA;
  int vazio = 0;
  if (semPlano && !canal) {
    etapa = PE_PLANO;
    (void)debrid_sem_plano_novo();
    player_erro_fonte_motivo(i18n(debrid_sem_plano_frase(semPlano)),
        i18n("Abra Fontes para escolher uma fonte direta."));
  } else if (!canal && debrid_fora_de_cache() > 0) {
    // NENHUMA SERVIU E HAVIA TORRENT FORA DE CACHE (o "P2P" do TorBox). O
    // automatico nao manda baixar — so toca o que esta pronto —, mas a folha
    // manda. Sem esta frase a pessoa lia "nenhuma fonte" numa lista cheia.
    etapa = PE_CACHE;
    player_erro_fonte_motivo(i18n("As fontes torrent desta lista não estão no cache do debrid"),
        i18n("Abra Fontes e escolha uma: o serviço começa a baixar."));
  } else if (!canal && p2p_ativo() && !debrid_ativo() && stream_qtd_torrents() > 0) {
    // So ha torrent na lista e o automatico nao toca P2P (sem peers a TV
    // ficaria parada). A folha toca.
    etapa = PE_P2P;
    player_erro_fonte_motivo(i18n("As fontes desta lista são P2P (torrent)"),
        i18n("Abra Fontes e escolha uma: ela toca pelo servidor P2P."));
  } else if (!canal && stream_torrents_para_p2p() > 0) {
    // #486/#505: fontes descartadas por falta de debrid ou por P2P desligado
    // (o notWebReady do .tpk — debrid nao o traz de volta). So com a lista
    // realmente vazia: com fonte direta que nao serviu, o motivo dela vale.
    if (stream_n() == 0) {
      etapa = PE_P2P;
      snprintf(motivo, sizeof motivo, "%s", i18n("As fontes desta lista são P2P (torrent)"));
      player_erro_fonte_motivo(motivo, i18n("Ligue o P2P em Ajustes ou conecte uma conta de debrid."));
    } else player_erro_fonte();
  } else if ((vazio = addons_motivo_vazio_dica(motivo, sizeof motivo, &dica)) != 0) {
    etapa = vazio == 2 ? PE_OFFLINE : addons_etapa_vazio();
    if (etapa == PE_SEM_RESPOSTA) { cartaoSemResposta = SDL_GetTicks(); if (!cartaoSemResposta) cartaoSemResposta = 1; }
    player_erro_fonte_motivo(motivo, dica ? dica : canal
        ? i18n("Escolha outro canal no guia ou tente de novo mais tarde.")
        : i18n("Abra Fontes para escolher outra opção ou recarregar."));
  } else if (canal)
    player_erro_fonte_motivo(i18n("Nenhuma fonte deste canal abriu agora"),
        i18n("Escolha outro canal no guia ou tente de novo mais tarde."));
  else if (motivoDebridExpiracao(motivo, sizeof motivo))
    player_erro_fonte_motivo(i18n("Não foi possível abrir a fonte"), motivo);
  else player_erro_fonte();
  playetapa_log(etapa, stream_n(), 0);
  return dica;
}

// Falha imediata: a busca acaba antes dos 5 s de sondarEsperaFonte. Pergunta se
// ha internet com o cartao ja na tela, sem segurar nada, e corrige a causa.
static void perguntarInternet(Uint32 agora);
static void vigiarCartaoSemResposta(void) {
  Uint32 agora = SDL_GetTicks();
  if (!cartaoSemResposta) return;
  if (aguardandoFonte || !player_fonte_falhou() || agora - cartaoSemResposta >= 2 * REDESONDA_ESPERA_MS) {
    cartaoSemResposta = 0; return;
  }
  perguntarInternet(agora);
  char motivo[160];
  const char *dica = NULL;
  if (rede_saude_offline() && addons_motivo_vazio_dica(motivo, sizeof motivo, &dica) == 2) {
    player_erro_fonte_corrigir(motivo, dica);
    cartaoSemResposta = 0;
  }
}

// TORRENT SEM URL ESCOLHIDO A DEDO — o "P2P" do TorBox.
//
// A folha entregava a escolha a player_definir_fonte(s->url), e num torrent
// que so tem infoHash a url e VAZIA: player_definir_fonte volta calado e o
// player fica em "carregando" para sempre. Registros 1739 (1.4.1) e 2325
// (1.4.3): "fonte escolhida: Torrentio 1080p" e nenhum "[video] URL" depois.
// So o automatico passava pelo debrid — e o automatico, de proposito, so toca
// o que esta em cache. Um torrent fora de cache no TorBox, portanto, nao
// tocava por caminho nenhum.
//
// Aqui a escolha vai a debrid_resolver_escolhido NUM FIO PROPRIO (a rede do
// debrid leva segundos, e a TV nao pode parar de desenhar), que manda o
// servico baixar o que nao tem. Terminado: toca. Ainda baixando: o cartao
// diz quem baixa e quanto falta, em vez da tela parada.
//
// UM FIO POR VEZ, como o de fonte. Uma escolha nova com um em curso fica
// PENDENTE e sai quando o anterior termina; `torrentSessao` sobe a cada
// escolha, e a resposta que chega de uma escolha velha e descartada.
typedef struct {
  _Atomic int estado;           // 0 livre, 1 rodando, 2 pronto
  int indice, resultado, pct;
  unsigned geracaoLista, sessao;
  uint64_t sessaoPerfil;
  DebridContexto debrid;
  char url[NV_MEDIA_URL_MAX], servico[32];
} TorrentJob;
static TorrentJob torrentJob;
static pthread_t fioTorrent;
static int fioTorrentVivo;
static unsigned torrentSessao;
static int torrentPendente = -1;
static unsigned torrentPendenteGeracao;
static uint64_t guiaTorrentRepetir; /* Explicit mode action may retry a previously withheld hash. */

static void *resolverTorrentEscolhido(void *u) {
  TorrentJob *j = u;
  debrid_contexto_entrar(&j->debrid);
  j->resultado = perfis_fonte_atual(j->sessaoPerfil) ? stream_resolver_escolhida(j->indice, j->geracaoLista, j->url,
                                           sizeof j->url, j->servico,
                                           sizeof j->servico, &j->pct) : 0;
  debrid_contexto_sair();
  atomic_store_explicit(&j->estado, 2, memory_order_release);
  return NULL;
}
static int iniciarTorrentJob(int indice, unsigned geracaoLista) {
  TorrentJob *j = &torrentJob;
  if (fioTorrentVivo) {
    // #775: o pedido velho NAO segura a fila — com "Sem limite" o POST de
    // metadados do servidor externo podia durar 7 dias. Cancela e colhe o
    // worker (a resposta tardia sai com sessao velha e e descartada).
    if (atomic_load_explicit(&j->estado, memory_order_acquire) == 2) {
      pthread_join(fioTorrent, NULL);
      fioTorrentVivo = 0;
      atomic_store_explicit(&j->estado, 0, memory_order_release);
    } else {
      p2p_cancelar();
      p2pmotor_cancelar();
      torrentPendente = indice;
      torrentPendenteGeracao = geracaoLista;
      return 1;
    }
  }
  j->indice = indice; j->geracaoLista = geracaoLista; j->sessao = torrentSessao;
  j->sessaoPerfil = perfis_sessao_geracao();
  j->resultado = 0; j->pct = -1; j->url[0] = 0; j->servico[0] = 0;
  memset(&j->debrid, 0, sizeof j->debrid);
  debrid_contexto_capturar(&j->debrid);
  atomic_store_explicit(&j->estado, 1, memory_order_release);
  if (pthread_create(&fioTorrent, NULL, resolverTorrentEscolhido, j) != 0) {
    atomic_store_explicit(&j->estado, 0, memory_order_release);
    return -1;
  }
  fioTorrentVivo = 1;
  return 0;
}
// A escolha manual de um torrent: abre o player em "carregando" (quem chama
// ja abriu) e pede a url ao debrid.
static void pedirTorrentEscolhido(int indice) {
  torrentSessao++;
  torrentPendente = -1;
  p2p_cancelar();
  // #784: a escolha manual de torrent inicia a MESMA politica do automatico.
  // Sem fonteFalha, uma URL resolvida que morre na hora de tocar acabava em
  // "fonte nao respondeu" sem candidata seguinte — o failover nunca chegava
  // a quem escolheu a dedo fora do primeiro indice.
  if (fontefalha_ativa()) {
    if (!iniciarPoliticaFonte(indice, 1))
      printf("[fonte] politica manual do torrent nao abriu\n");
  }
  if (iniciarTorrentJob(indice, stream_lista_geracao()) < 0) {
    player_erro_fonte();
    return;
  }
  // Sem debrid, quem responde e o servidor P2P, que espera peers: dizer que
  // pode levar meio minuto evita a pessoa achar que travou.
  const Stream *escolhida = stream_item(indice);
  if (p2p_usa_motor() && (!debrid_ativo() || (escolhida &&
      addonmodo_get(escolhida->addonIdentidade) == AM_P2P)))
    addonguia_abrir(AG_INICIANDO, stream_ordem_addon(indice), NULL);
  else if (!debrid_ativo() && p2p_ativo())
    player_toast_ex(i18n("Pedindo o torrent ao servidor P2P… pode levar até um minuto"), 30000, "aj_download", PLR_TOM_INFO);
  else
    player_toast_ex(i18n("Pedindo o torrent ao serviço de debrid…"), 5000, "aj_download", PLR_TOM_INFO);
}
// MOTOR P2P EMBUTIDO (p2pmotor.h), a cada quadro e ANTES de qualquer return
// de app_atualizar (login, perfis e outras telas saem cedo de la). So le
// atomicos e pega a trava curta do motor: a vigia (disco/RAM/statvfs) e o
// destroy rodam em fios proprios.
static void vigiarMotorP2p(void) {
  int m;
  // #334/#205: limite e destino do cache valem na proxima subida do motor.
  p2pmotor_definir_limite_mb(ajustes_p2p_limite_mb());
  p2pmotor_definir_usb(ajustes_p2p_usb());
  // Sem p2pmotor_disponivel() aqui: no .tpk ele abre a libnuvio_engine.so
  // (dlopen), e isso so deve acontecer quando alguem pede P2P. ativo() e
  // motivo_parada() so leem estado.
  // Player fechado (nem cheio nem mini): nada de baixar/compartilhar com
  // ninguem assistindo. Pedido em curso e cancelado (sai em <= 20 ms); depois
  // que ele sai, o motor para em fio solto e o cache e apagado.
  if (!p2pmotor_segurado() && !player_aberto() && !player_mini_ativo()) {
    // Motor embutido E servidor externo: o POST de metadados do externo nao
    // depende de p2pmotor_ativo() (e 0 la), mas prende o fioTorrent por dias.
    if (fioTorrentVivo) { if (p2pmotor_ativo()) p2pmotor_cancelar(); p2p_cancelar(); }
    else if (p2pmotor_ativo()) p2pmotor_parar_fundo();
  }
  // A vigia parou o motor com o filme tocando: dizer por que.
  if ((m = p2pmotor_motivo_parada()) && player_aberto()) {
    if (m == P2P_ERR_RAM)
      player_erro_fonte_motivo(i18n("O P2P passou do limite de memória"),
          i18n("O vídeo parou para proteger o app. Abra Fontes para escolher outra opção."));
    else if (m == P2P_ERR_DISCO)
      player_erro_fonte_motivo(i18n("Não foi possível medir o espaço livre da TV"),
          i18n("Sem essa medida o P2P não baixa nada. Abra Fontes para escolher outra opção."));
    else {
      // #334: dizer os numeros. Com janela o motor so para aqui quando
      // o sistema de arquivos nao abre buraco (FAT/exFAT) e vale o teto duro;
      // "escolha uma fonte menor" sem o tamanho nao explicava por que.
      uint64_t tam = 0, teto = 0, livre = 0;
      char corpo[300];
      p2pmotor_arquivo_atual(&tam, &teto, &livre);
      if (tam > 0 && teto > 0) {
        snprintf(corpo, sizeof corpo,
                 i18n("O vídeo tem %.1f GB e o P2P só pode guardar %.1f GB nesta TV (%.1f GB livres). Escolha uma fonte menor ou mude o limite em Ajustes > P2P."),
                 (double)tam / 1073741824.0, (double)teto / 1073741824.0, (double)livre / 1073741824.0);
        player_erro_fonte_motivo(i18n("O P2P encheu o espaço livre da TV"), corpo);
      } else
        player_erro_fonte_motivo(i18n("O P2P encheu o espaço livre da TV"),
            i18n("O vídeo parou para não lotar a TV. Escolha uma fonte menor."));
    }
  }
}
static void processarTorrentJob(void) {
  TorrentJob *j = &torrentJob;
  int valido;
  if (!fioTorrentVivo ||
      atomic_load_explicit(&j->estado, memory_order_acquire) != 2)
    return;
  pthread_join(fioTorrent, NULL);
  fioTorrentVivo = 0;
  atomic_store_explicit(&j->estado, 0, memory_order_release);
  // A resposta so vale para a MESMA escolha, na mesma lista, com o player
  // ainda esperando por ela: um episodio novo, outra fonte escolhida ou o
  // player fechado no meio fazem a resposta velha nao tocar nada.
  valido = perfis_fonte_atual(j->sessaoPerfil) && j->sessao == torrentSessao && player_aberto() && !player_quer_sair() &&
           stream_atual() == j->indice && stream_lista_geracao() == j->geracaoLista;
  if (valido) {
    if (addonguia_aberto()) addonguia_fechar();
    if (j->resultado == 1 && j->url[0]) {
      definirFonteVOD(j->url);
      // Com a politica manual aberta (#784), a URL resolvida entra nela: se
      // falhar ao tocar, o watchdog segue para a proxima candidata da sessao.
      if (fonteFalha) {
        // Semeia com o servico que resolveu de verdade (ou a rota direta):
        // a proxima candidata nao repete o mesmo par torrent+servico.
        if (armarPoliticaFonteAberta(j->indice, 1, j->url)) {
          // O link ja aberto pela folha conta como tentativa consumida.
          fonteVODTentativas = fontefalha_tentativas(fonteFalha);
          player_definir_tentativa(fonteVODTentativas, fontefalha_teto(fonteFalha));
        } else fontefalha_url_registrar(fonteFalha, j->url);
      }
      if (!player_id_canal()[0]) fonteManualDesde = inicioPrazoFonte();
    } else if (j->resultado == DEBRID_BAIXANDO) {
      addonguia_abrir(AG_DEBRID, stream_ordem_addon(j->indice), NULL);
      addonguia_progresso(j->servico, j->pct);
      if (!fontefalha_ativa() && !player_id_canal()[0]) marcarFonteMorta(j->indice);
      char titulo[160];
      const char *serv = j->servico[0] ? j->servico : "debrid";
      if (j->pct >= 0)
        snprintf(titulo, sizeof titulo, i18n("O %s está baixando este torrent (%d%%)"),
                 serv, j->pct);
      else
        snprintf(titulo, sizeof titulo, i18n("O %s está baixando este torrent"), serv);
      player_erro_fonte_motivo(titulo,
          i18n("Ele fica na sua conta: escolha esta fonte de novo em alguns minutos."));
      // E A ILHA DIZ DE NOVO NA HOME (02/10, mockup "Fonte baixando no
      // debrid"): o cartao do player some com o Voltar, e o aviso espera na
      // fila da ilha ate a pilula voltar a aparecer.
      { const CatItem *pc = cat_item(player_indice());
        ilhasinais_debrid_baixando(serv, pc ? pc->titulo : NULL); }
    } else if (j->resultado == STREAM_P2P_FALHOU) {
      // O SERVIDOR P2P respondeu por ultimo (o debrid nao resolveu ou nao
      // existe), entao o motivo que a pessoa precisa e o dele: cada um tem um
      // conserto diferente (endereco, torrent sem peers, arquivo errado).
      switch (p2p_ultimo_erro()) {
        case P2P_ERR_SERVIDOR:
          player_erro_fonte_motivo(i18n("Servidor P2P sem resposta"),
              i18n("Confira o endereço e se o servidor está ligado, em Ajustes > Avançado."));
          break;
        case P2P_ERR_NAO_STREMIO:
          player_erro_fonte_motivo(i18n("O endereço respondeu, mas não é um servidor Stremio"),
              i18n("Confira o endereço e a porta (11470) em Ajustes > Avançado."));
          break;
        case P2P_ERR_SEM_PEERS:
          player_erro_fonte_motivo(i18n("Este torrent não tem peers agora"),
              i18n("Os dados não chegaram a tempo. Escolha outra fonte ou tente mais tarde."));
          break;
        case P2P_ERR_SEM_VIDEO:
          player_erro_fonte_motivo(i18n("Este torrent não tem arquivo de vídeo"),
              i18n("Abra Fontes para escolher outra opção."));
          break;
        case P2P_ERR_MOTOR:
          player_erro_fonte_motivo(i18n("O P2P desta TV não iniciou"),
              i18n("Abra Fontes para escolher outra opção."));
          break;
        case P2P_ERR_SEM_ESPACO: {
          // #334: recusado antes de tocar porque nem a janela minima cabe:
          // os numeros (o arquivo e maior que o teto). Sem tamanho = faltou
          // o minimo de 256 MB ao subir.
          uint64_t tam = 0, teto = 0, livre = 0;
          char corpo[300];
          p2pmotor_arquivo_atual(&tam, &teto, &livre);
          if (tam > 0 && teto > 0 && tam > teto) {
            snprintf(corpo, sizeof corpo,
                     i18n("O vídeo tem %.1f GB e o P2P só pode guardar %.1f GB nesta TV (%.1f GB livres). Escolha uma fonte menor ou mude o limite em Ajustes > P2P."),
                     (double)tam / 1073741824.0, (double)teto / 1073741824.0, (double)livre / 1073741824.0);
            player_erro_fonte_motivo(i18n("Falta espaço livre na TV para o P2P"), corpo);
          } else
            player_erro_fonte_motivo(i18n("Falta espaço livre na TV para o P2P"),
                i18n("O P2P precisa de 256 MB livres. Abra Fontes para escolher outra opção."));
          break;
        }
        case P2P_ERR_DISCO:
          player_erro_fonte_motivo(i18n("Não foi possível medir o espaço livre da TV"),
              i18n("Sem essa medida o P2P não baixa nada. Abra Fontes para escolher outra opção."));
          break;
        case P2P_ERR_CANCELADO:
          break;   // outra escolha/fechamento ja cuidou da tela
        default:
          player_erro_fonte_motivo(i18n("O servidor P2P não abriu este torrent"),
              i18n("Abra Fontes para escolher outra opção."));
      }
    } else if (j->resultado == 0 && debrid_sem_plano()) {
      player_erro_fonte_motivo(i18n(debrid_sem_plano_frase(debrid_sem_plano())),
          i18n("Abra Fontes para escolher uma fonte direta."));
    } else if (j->resultado == 0) {
      if (!player_id_canal()[0]) marcarFonteMorta(j->indice);
      player_erro_fonte_motivo(i18n("O serviço de debrid não abriu este torrent"),
          i18n("O problema é do serviço de debrid, não do app. Abra Fontes e tente outra fonte."));
    } else {
      player_erro_fonte();
    }
  }
  if (torrentPendente >= 0) {
    int i = torrentPendente;
    torrentPendente = -1;
    if (iniciarTorrentJob(i, torrentPendenteGeracao) < 0 && player_aberto())
      player_erro_fonte();
  }
}

// Filme/serie nao tem o watchdog de canal porque nao ha troca de emissora.
// Ainda assim a sonda de URL nao prova que o decoder vai aceitar o arquivo:
// alguns links respondem HTTP 200 e o uMS fica em load sem erro. Se o
// automatico caiu nesse caso, tira a candidata da fila e verifica a proxima;
// escolha manual fica intacta.
// A preparacao usa o mesmo seletor do Play. Quando ha failover, a sessao
// inteira atravessa o worker e o cache: abrir nao reinicia vagas nem pares
// tentados. O buffer nativo e opcional e pertence ao token deste alvo.
static void preparoLimparCache(int cancelar) {
#ifdef NV_ANDROID
  if (cancelar && preparo.token) player_precarregar_cancelar(preparo.token);
#else
  (void)cancelar;
#endif
  fontefalha_sessao_liberar(preparo.falha);
  memset(&preparo, 0, sizeof preparo);
}
static int preparoAtivo(void) {
  return ajustes_fonte_preparar() || ajustes_fonte_precarregar();
}
static void preparoInvalidar(void) {
  memset(&preparoRota, 0, sizeof preparoRota);
  atomic_fetch_add_explicit(&preparoGeracao, 1, memory_order_acq_rel);
  preparoLimparCache(1);
  if (preparoEspera && aguardandoFonte == 2) aguardandoFonte = 1;
  preparoEspera = preparoRodando = 0;
  memset(&preparoUltimo, 0, sizeof preparoUltimo);
}
static int preparoBufferPronto(void) {
#ifdef NV_ANDROID
  return preparo.token && player_precarregar_estado(preparo.token) == 2;
#else
  return 0;
#endif
}
static void preparoObservarBuffer(void) {
#ifdef NV_ANDROID
  if (preparo.tem && preparo.token) {
    int estado = player_precarregar_estado(preparo.token);
    if (estado > 0) return;
    // Rede, prazo ou outro video descartaram o buffer. Solta junto a busca
    // MKV. So a previa que o substituiu pode repor este token, uma vez.
    if (!estado) preparo.tokenDescartado = preparo.token;
    player_precarregar_cancelar(preparo.token); preparo.token = 0;
    if (!estado) return;
    if (preparo.lista != stream_lista_geracao() || !preparoContextoAtual(&preparo.contexto)) return;
    preparo.falhou = 1;
    if (preparo.falha) fontefalha_marcar_aberta(preparo.falha);
    else stream_automatico_excluir(preparo.idx);
  }
#endif
}
static int preparoVale(const char *alvo, int lembrada) {
  preparoObservarBuffer();
  if (!preparo.tem || !preparoAtivo() || ajustes_fonte_manual() ||
      preparo.falhou || !preparoContextoAtual(&preparo.contexto)) return 0;
  // Uma escolha esgotada tambem e um resultado: Play mostra o erro sem
  // refazer os links que este mesmo snapshot acabou de recusar.
  if (preparo.idx < 0 && preparo.falha)
    return !strcmp(preparo.alvo, alvo) && preparo.lista == stream_lista_geracao() &&
           preparo.lembrada == lembrada && stream_idade_ms() <= FA_LINK_VALE_MS &&
           SDL_GetTicks() - preparo.quando <= FA_PREPARADA_VALE_MS;
  FaPreparada p = { preparo.alvo, preparo.lista, preparo.lembrada, preparo.idx,
                    SDL_GetTicks() - preparo.quando };
  FaAgora a = { alvo, stream_lista_geracao(), lembrada, stream_n(),
               stream_automatico_disponivel(preparo.idx), stream_idade_ms() };
  return fa_preparada_vale_buffer(&p, &a, preparoBufferPronto(), preparo.linkRenovado);
}
// A sonda pode terminar com um trailer no video. A ficha so cede a previa
// automatica por intencao de Play. Reusa a escolha e o prazo da mesma sonda.
static void preparoBufferTentar(void) {
#ifdef NV_ANDROID
  char alvo[64];
  if (!preparo.tem || preparo.idx < 0 || preparo.token ||
      (preparo.bufferTentou && (!preparo.tokenDescartado || !trailer_aberto())) ||
      (trailer_aberto() && !detail_trailer_prioriza_play()) ||
      !ajustes_fonte_precarregar() || ajustes_fonte_manual() || player_aberto() ||
      player_mini_ativo() || player_retido() || !detail_aberto() ||
      detail_indice() != preparo.catalogo) return;
  idDoAlvo(cat_item(detail_indice()), alvo, sizeof alvo);
  if (!preparoVale(alvo, preparo.lembrada) ||
      !nv_perfil_fonte_atual(preparo.contexto.sessaoPerfil)) return;
  if (trailer_aberto()) {
    const Stream *s = stream_item(preparo.idx);
    if (!s || !s->url[0] || xtream_url_limitada(s->url) ||
        !detail_trailer_ceder_preparo(preparo.tokenDescartado)) return;
    preparo.tokenDescartado = 0;
    preparo.bufferTentou = 0;
  }
  if (video_ativo() || !nv_perfil_fonte_travar(preparo.contexto.sessaoPerfil)) return;
  preparo.bufferTentou = 1;
  unsigned token = player_precarregar_novo_token();
  int criado = player_precarregar_fonte(preparo.catalogo, preparo.temporada,
                                       preparo.episodio, preparo.idx, token);
  nv_perfil_sessao_destravar();
  // A criacao so enfileira legenda/JNI, sem HTTP ou espera de worker. Se o
  // ator mudar ao sair, cancelar o token depois de liberar a trava do perfil.
  if (!nv_perfil_fonte_atual(preparo.contexto.sessaoPerfil)) {
    if (criado) player_precarregar_cancelar(token);
    return;
  }
  if (criado) {
    preparo.token = token;
    detail_trailer_preparo(token);
  }
#endif
}
static int preparoEmCurso(const char *alvo, int lembrada) {
  FonteJob *j = &fonteJob;
  return preparoRodando && fioFonteVivo &&
         nv_perfil_fonte_atual(j->sessaoPerfil) &&
         (j->tipo == FJOB_PREPARO || j->tipo == FJOB_PREPARO_FALHA) &&
         j->preparoRodada == atomic_load_explicit(&preparoGeracao, memory_order_acquire) &&
         j->listaGeracao == stream_lista_geracao() && j->lembrada == lembrada &&
         !strcmp(j->id, alvo) && preparoContextoAtual(&j->contexto);
}
static void preparoVigiar(void) {
  if (preparoRota.tem && (!nv_perfil_fonte_atual(preparoRota.sessaoPerfil) ||
      preparoRota.lista != stream_lista_geracao() || !preparoAtivo() || ajustes_fonte_manual() ||
      (!detail_aberto() && !player_aberto()) || SDL_GetTicks() - preparoRota.quando >= 1000u))
    preparoRota.tem = 0;
  const FontePreparoContexto *c = NULL;
  const char *esperado = NULL;
  unsigned lista = 0;
  char alvo[64] = "";
  if (preparoRodando && fioFonteVivo) {
    c = &fonteJob.contexto; esperado = fonteJob.id; lista = fonteJob.listaGeracao;
  } else if (preparo.tem) {
    c = &preparo.contexto; esperado = preparo.alvo; lista = preparo.lista;
  } else if (preparoUltimo.tem) {
    c = &preparoUltimo.contexto; esperado = preparoUltimo.alvo; lista = preparoUltimo.lista;
  }
  if (!c) return;
  if (preparoEspera && player_aberto() && !player_quer_sair()) alvoPlayer(alvo, sizeof alvo);
  else if (detail_aberto() && !player_aberto() && !player_mini_ativo())
    idDoAlvo(cat_item(detail_indice()), alvo, sizeof alvo);
  if (!alvo[0] || strcmp(alvo, esperado) || lista != stream_lista_geracao() ||
      !stream_lista_do_alvo(alvo) || !preparoAtivo() || ajustes_fonte_manual() ||
      !preparoContextoAtual(c)) preparoInvalidar();
}
static void preparoGuardar(FonteJob *j) {
  char alvo[64] = "";
  if (preparoEspera && player_aberto() && !player_quer_sair()) alvoPlayer(alvo, sizeof alvo);
  else if (detail_aberto() && !player_aberto() && !player_mini_ativo())
    idDoAlvo(cat_item(detail_indice()), alvo, sizeof alvo);
  if (!nv_perfil_fonte_atual(j->sessaoPerfil) ||
      j->preparoRodada != atomic_load_explicit(&preparoGeracao, memory_order_acquire) ||
      j->listaGeracao != stream_lista_geracao() || strcmp(alvo, j->id) ||
      !stream_lista_do_alvo(j->id) || !preparoAtivo() || ajustes_fonte_manual() ||
      !preparoContextoAtual(&j->contexto)) return;
  if (j->resultado < 0 && !j->falha) { preparoLimparCache(1); return; }
  if (j->url[0] && !stream_falha_aplicar_sessao(j->resultado, j->listaGeracao, j->servico, j->url,
                                              j->sessaoPerfil)) return;
  preparoLimparCache(1);
  snprintf(preparo.alvo, sizeof preparo.alvo, "%s", j->id);
  preparo.lista = j->listaGeracao; preparo.idx = j->resultado; preparo.lembrada = j->lembrada;
  preparo.servico = j->servico; preparo.contexto = j->contexto;
  preparo.catalogo = j->catalogo; preparo.temporada = j->temporada; preparo.episodio = j->episodio;
  preparo.falha = j->falha; j->falha = NULL;
  preparo.quando = SDL_GetTicks(); preparo.tem = 1;
  const Stream *s = stream_item(preparo.idx);
  preparo.linkRenovado = s && s->infoHash[0];
  preparoBufferTentar();
  printf("[fonte] preparada ao abrir: \"%s\" (%d)\n", s ? s->rotulo : "?", preparo.idx);
  fflush(stdout);
}
// Consome antes de player_abrir: a adocao sobrevive ao video_parar daquela
// abertura. A espera de MKV em curso conserva o seu prazo original; a ponte
// nativa so transfere os bytes se eles estiverem prontos.
static int preparoUsar(const char *alvoPlay, int lembrada, int *idx) {
  if (!preparo.tem) return 0;
  int vale = preparoVale(alvoPlay, lembrada);
  if (preparo.falhou && preparoRodando) return 0;
  int continuar = preparo.falhou && preparo.falha && preparoAtivo() && !ajustes_fonte_manual() &&
                  !strcmp(preparo.alvo, alvoPlay) && preparo.lista == stream_lista_geracao() &&
                  preparo.lembrada == lembrada && preparoContextoAtual(&preparo.contexto);
  if (!vale && !continuar) { preparoInvalidar(); return 0; }
  if (!nv_perfil_fonte_travar(preparo.contexto.sessaoPerfil)) { preparoInvalidar(); return 0; }
  *idx = continuar ? -2 : preparo.idx;
  if (preparo.falha) {
    fontefalha_sessao_liberar(fonteFalha);
    fonteFalha = preparo.falha; preparo.falha = NULL;
    fonteFalhaLista = preparo.lista; fonteFalhaManual = -1;
    limparTrocaCurta();
    fonteFalhaPos = -1.0; fonteFalhaEsperando = fonteFalhaN = 0;
  }
#ifdef NV_ANDROID
  if (preparo.token) {
    if (player_precarregar_estado(preparo.token) > 0) player_precarregar_adotar(preparo.token);
    else player_precarregar_cancelar(preparo.token);
  }
#endif
  preparo.token = 0;
  preparoLimparCache(0);
  atomic_fetch_add_explicit(&preparoGeracao, 1, memory_order_acq_rel);
  preparoRodando = preparoEspera = 0;
  memset(&preparoUltimo, 0, sizeof preparoUltimo);
  nv_perfil_sessao_destravar();
  return 1;
}
// O recuperador escolhe primeiro o serviço, depois o add-on e só então a
// fonte. A fila comum (autoParcialPronto) não prova que esta rota venceria.
// Aqui o vencedor e todos os add-ons de prioridade igual ou maior precisam
// ter fechado suas respostas, inclusive a busca por IDs alternativos.
static int origemFalhaFechada(const FonteFalhaSessao *sessao, const FonteFalhaConfig *cfg,
                              const Stream *s, const AddonAba *abas, int nAbas) {
  if (!s || !s->addonChave[0] || s->addonOrdem < 0 || s->addonOrdem >= ADDONS_MAX) return 0;
  int uso = ajustes_fonte_ordem_uso();
  int rank = uso ? fonteregra_ordem_rank(s->provedor) :
                   fontefalha_prioridade_addon(sessao, s->addonChave, s->addonOrdem);
  int fechada = 0;
  // O desempate usa a pontuação de todas as fontes da faixa. Só a ordem
  // estrita prova aqui que uma futura resposta não mudará a primeira escolha.
  if (uso && (uso != FR_ORDEM_ESTRITA || rank < 0 || rank >= FR_ORDEM_SEM ||
              addons_origem_extra_ativa())) return 0;
  // Plugins podem anunciar suas abas depois da primeira resposta. Sem ordem
  // própria vêm após os add-ons. Com ordem, só o primeiro é incontestável.
  if (cfg->addons && rank > 0 && addons_origem_extra_ativa()) return 0;
  for (int i = 0; i < nAbas; i++) {
    const AddonAba *a = &abas[i];
    if (a->ordem == s->addonOrdem) {
      if (a->estado != ADDON_ABA_PRONTO || strcmp(a->chave, s->addonChave)) return 0;
      fechada = 1;
    }
    if (a->estado == ADDON_ABA_BUSCANDO) {
      if (uso && !a->nome[0]) return 0;
      int outra = uso ? fonteregra_ordem_rank(a->nome) :
                        fontefalha_prioridade_addon(sessao, a->chave, a->ordem);
      if (outra <= rank) return 0;
    }
  }
  return fechada;
}
// A mesma instrumentação nas três compilações. 0 aguarda a coleta com
// recuperação, 1 decide no Play e 2 também classifica localmente na ficha.
// O automático sem recuperação e a escolha manual seguem a política do perfil.
#ifndef NV_PLAY_PARCIAL_RECUPERACAO
#define NV_PLAY_PARCIAL_RECUPERACAO 2
#endif
#if NV_PLAY_PARCIAL_RECUPERACAO < 0 || NV_PLAY_PARCIAL_RECUPERACAO > 2
#error "NV_PLAY_PARCIAL_RECUPERACAO deve ser 0, 1 ou 2"
#endif
static FonteFalhaSessao *previaFalhaParcial(const char *alvo, const char *base, int ficha) {
  if (!NV_PLAY_PARCIAL_RECUPERACAO || (ficha && NV_PLAY_PARCIAL_RECUPERACAO < 2)) return NULL;
  static unsigned ultG, ultRev, ultAbas;
  static int ultN = -1, ultFicha;
  static Uint32 ultQuando;
  if ((ficha && !preparoAtivo()) || !addons_busca_parcial() || player_id_canal()[0] || ajustes_fonte_manual() ||
      ajustes_fonte_prazo_ms() < 0 || !fontefalha_ativa() || !alvo[0] || !base[0] ||
      !stream_lista_do_alvo(alvo) || !stream_lista_do_alvo_atual() ||
      (buscaNextAlvo[0] && !strcmp(buscaNextAlvo, alvo)) ||
      stream_preferida() >= 0 || fontepref_memoria(base) || servidores_casamento_ativo()) return NULL;
  int total = stream_n();
  // A prévia roda na UI. Para listas extensas, a fila continua exclusiva do
  // worker. No mesmo estado uma negativa não recalcula a fila a cada quadro.
  if (total < 1 || total > 256) return NULL;
  unsigned g = stream_lista_geracao(), rev = stream_lista_revisao(), abasRev = addons_parcial_rev();
  Uint32 agora = SDL_GetTicks();
  if (ultFicha == ficha && ultG == g && ultN == total && ultRev == rev && ultAbas == abasRev &&
      agora - ultQuando < 250u) return NULL;
  ultFicha = ficha;
  ultG = g; ultN = total; ultRev = rev; ultAbas = abasRev; ultQuando = agora;
  AddonAba abas[ADDONS_MAX];
  int nAbas = addons_parcial_abas(abas, ADDONS_MAX);
  if (!nAbas) return NULL;
  // PRONTO e a publicação da última leva entram sob a mesma trava. Drenar
  // DEPOIS de copiar as abas cobre a janela em que ela já entrou na fila
  // mas ainda não foi anexada à lista física.
  addons_drenar();
  if (g != stream_lista_geracao() || total != stream_n() || rev != stream_lista_revisao() ||
      abasRev != addons_parcial_rev()) return NULL;
  FontePreparoContexto ctx;
  preparoContexto(&ctx);
  if (!ctx.politica.addons && !ctx.politica.provedores) return NULL;
  int reutilizar = preparoRota.tem && preparoRota.lista == g && preparoRota.total == total &&
      preparoRota.revisao == rev && preparoRota.abas == abasRev && agora - preparoRota.quando < 1000u &&
      preparoRota.sessaoPerfil == ctx.sessaoPerfil && preparoRota.disponiveis == ctx.disponiveis &&
      !strcmp(preparoRota.alvo, alvo) && preparoRota.configuracao == stream_preparo_config_atual();
  if (ficha && reutilizar) return NULL;
  FonteFalhaSessao *s = fontefalha_sessao_nova(&ctx.politica, ctx.disponiveis, -1);
  int idx = preparoRota.indice, servico = preparoRota.servico, qualidade = 0;
  preparoRota.tem = 0;
  if (!s || (!reutilizar && (!stream_falha_previa_parcial(s, g, &idx, &servico, &qualidade) || !qualidade)) ||
      !origemFalhaFechada(s, &ctx.politica, stream_item(idx), abas, nAbas) ||
      g != stream_lista_geracao() || total != stream_n() || rev != stream_lista_revisao() ||
      abasRev != addons_parcial_rev() || !nv_perfil_fonte_atual(ctx.sessaoPerfil) ||
      (!ficha && !fontefalha_limitar_parcial(s, idx, servico))) {
    fontefalha_sessao_liberar(s);
    return NULL;
  }
  // Mesmo um GET em URL direta ou marcada como em cache pode criar arquivo
  // no debrid ou ocupar uma sessão. Na ficha apenas classificar localmente.
  if (ficha) {
    preparoRota.lista = g; preparoRota.total = total; preparoRota.revisao = rev;
    preparoRota.abas = abasRev; preparoRota.sessaoPerfil = ctx.sessaoPerfil;
    preparoRota.disponiveis = ctx.disponiveis; preparoRota.configuracao = stream_preparo_config_atual();
    preparoRota.indice = idx; preparoRota.servico = servico;
    snprintf(preparoRota.alvo, sizeof preparoRota.alvo, "%s", alvo);
    preparoRota.quando = agora; preparoRota.tem = 1;
    fontefalha_sessao_liberar(s);
    return NULL;
  }
  autoMotivo = reutilizar ? "preparo_revalidado" : "prioridade_com_recuperacao";
  return s;
}
static int decisaoParcialPronta(FonteFalhaSessao **previa) {
  if (player_id_canal()[0]) return 0;
  if (!fontefalha_ativa()) return autoParcialPronto();
  if (!NV_PLAY_PARCIAL_RECUPERACAO) return 0;
  if (ajustes_fonte_manual() || ajustes_fonte_prazo_ms() < 0) return 0;
  char alvo[64], base[24];
  alvoPlayer(alvo, sizeof alvo);
  if (fioFonteVivo) return 0;
  idBaseDoTitulo(base, sizeof base);
  *previa = previaFalhaParcial(alvo, base, 0);
  return *previa != NULL;
}
static int politicaPodeRetomar(void) {
  if (!fontefalha_lista_parcial(fonteFalha))
    return stream_n() != fonteFalhaN || addons_estado() != ADD_BUSCANDO;
  if (addons_estado() == ADD_BUSCANDO) return 0;
  fontefalha_lista_completa(fonteFalha);
  return 1;
}
static void retomarPoliticaFonte(void) {
  if (!fonteFalha || !fonteFalhaEsperando || !temRespostaVOD || aguardandoFonte != 2) return;
  OrigemPedidoFonte origem = fonteRespostaOrigem;
  if (!validarOrigemVOD(origem)) return;
  if (!politicaPodeRetomar()) return;
  fonteFalhaEsperando = 0;
  if (pedirFonteJobNaOrigem(FJOB_FALHA, fontePedidoGeracao, NULL, 0, origem) < 0 &&
      validarOrigemVOD(origem)) {
    if (trocaCurtaPendente()) recusarTrocaCurta();
    else fonteEscolhida = -1;
  }
}
static void prepararAoAbrir(void) {
  char alvo[64], base[24];
  FontePreparoContexto contexto;
  const CatItem *ci;
  unsigned g;
  int lembrada;
  if (!preparoAtivo() || ajustes_fonte_manual() || player_aberto() || player_mini_ativo() ||
      player_retido() || aguardandoFonte || !detail_aberto() || preparoRodando) return;
  int parcial = addons_estado() == ADD_BUSCANDO;
  if (parcial && NV_PLAY_PARCIAL_RECUPERACAO < 2) return;
  if (stream_n() < 1 || (parcial ? !fontefalha_ativa() : stream_n_candidatas() < 1)) return;
  ci = cat_item(detail_indice());
  if (!ci || !ci->imdb[0] || !nv_tipo_vod(ci->tipo)) return;
  idDoAlvo(ci, alvo, sizeof alvo);
  if (!stream_lista_do_alvo(alvo)) return;
  g = stream_lista_geracao();
  idBaseDoTitulo(base, sizeof base);
  if (parcial) {
    if (preparo.tem) { preparoObservarBuffer(); return; }
    if (fioFonteVivo || preparoUltimo.tem || stream_idade_ms() > FA_LINK_VALE_MS) return;
    (void)previaFalhaParcial(alvo, base, 1);
    return;
  }
  preparoRota.tem = 0;
  // Runs every frame on the detail page: pick (and log) once per list, title
  // and preference change, not 60 times a second.
  // The 1 s refresh follows verification marking a source dead in place.
  { static char ultBase[24]; static unsigned ultG, ultRev; static Uint32 ultT;
    static int ultN = -1, ultLembrada = -1;
    if (ultN != stream_n() || ultG != g || ultRev != fontepref_revisao() || strcmp(ultBase, base) ||
        SDL_GetTicks() - ultT > 1000) {
      ultLembrada = base[0] ? fontepref_escolher(base) : -1;
      ultN = stream_n(); ultG = g; ultRev = fontepref_revisao(); ultT = SDL_GetTicks();
      snprintf(ultBase, sizeof ultBase, "%s", base);
    }
    lembrada = ultLembrada; }
  preparoContexto(&contexto);
  if (preparoVale(alvo, lembrada)) { preparoBufferTentar(); return; }
  if (!preparo.falhou && preparoUltimo.tem && preparoUltimo.lista == g && !strcmp(preparoUltimo.alvo, alvo) &&
      !memcmp(&preparoUltimo.contexto, &contexto, sizeof contexto) &&
      SDL_GetTicks() - preparoUltimo.quando < FA_RENOVAR_INTERVALO_MS) return;
  const Stream *s = preparo.tem ? stream_item(preparo.idx) : NULL;
  int mesmoNativo = preparo.tem && !preparo.falhou && preparo.lista == g && preparo.lembrada == lembrada &&
                    !strcmp(preparo.alvo, alvo) && preparoContextoAtual(&preparo.contexto) &&
                    s && s->infoHash[0];
  // URL assinada de addon nao ganha vida nova por uma sonda tardia. Busca
  // real renova a lista; hash nativo renova somente a mesma rota cache-only.
  if (!mesmoNativo && !(preparo.falhou && preparo.falha && s && s->infoHash[0]) &&
      stream_idade_ms() > FA_LINK_VALE_MS) {
    preparoInvalidar();
    preparoUltimo.tem = 1; preparoUltimo.lista = g; preparoUltimo.quando = SDL_GetTicks();
    preparoUltimo.contexto = contexto;
    snprintf(preparoUltimo.alvo, sizeof preparoUltimo.alvo, "%s", alvo);
    // LISTA VELHA NAO E MOTIVO PARA PERGUNTAR A TODOS OS ADDONS DE NOVO SOZINHO
    // (PR #567): esta funcao roda a cada quadro com a pagina do titulo aberta
    // e a folha de Fontes esvaziava e enchia de novo no meio da escolha. O
    // Play renova a lista velha; "perguntar de novo" segue manual.
    printf("[fonte] preparo: lista com %u s, nao renova sozinho (o Play renova)\n",
           (unsigned)(stream_idade_ms() / 1000u));
    return;
  }
  stream_preferir(lembrada); preparoLembradaRod = lembrada;
  int tipo = fontefalha_ativa() ? FJOB_PREPARO_FALHA : FJOB_PREPARO;
  if (iniciarFonteJob(tipo, g, alvo, 0, origemPedidoFonte()) != 0) return;
  preparoUltimo.tem = 1; preparoUltimo.lista = g; preparoUltimo.quando = SDL_GetTicks();
  preparoUltimo.contexto = contexto;
  snprintf(preparoUltimo.alvo, sizeof preparoUltimo.alvo, "%s", alvo);
  preparoRodando = 1;
  marco("fonte: preparando ao abrir o titulo");
}
// Next e uma intencao explicita (botao ou contagem que ja disparou). Enquanto
// o worker independente termina, o episodio atual continua sendo o dono do
// video/progresso; nunca resolve a mesma escolha outra vez no caminho frio.
static struct {
  int tem, t, e, apontar;
  unsigned geracao;
  Uint32 inicio;
  uint64_t sessaoPerfil;
  ProximoOrigem origem;
  char atual[64], alvo[64];
} proximoIntento;
int app_proximo_pendente(void) { return proximoIntento.tem; }
// 1 quando a escolha em curso e a do Next com uma fonte tocando para seguir
// (bingeGroup); *prov recebe o add-on dela.
static int escolhaDoNext(const char *base, char *prov, unsigned tam) {
  char alvo[64];
  if (!buscaNextAlvo[0] || !base[0] || player_id_canal()[0]) return 0;
  alvoPlayer(alvo, sizeof alvo);
  return !strcmp(alvo, buscaNextAlvo) && fontepref_tocando_de(base, prov, tam, NULL, 0);
}
// REPRODUZIR NA PAGINA DO SERIAL LOGO DEPOIS DO FIM (dono, 25/11): o episodio
// terminou, a pagina ficou (o fim nao leva a home) e o botao aponta o
// seguinte. O toque curto vale como o Next: uma fonte com o bingeGroup ou a
// release EXATA da que acabou de tocar sai sozinha; sem ela, a folha de
// sempre. So a que tocou NESTE processo (nada da escolha guardada) e so o
// episodio seguinte ao que terminou; segurar OK no botao continua abrindo a
// folha (detail_pediu_fontes).
static void detalheSeguirDepoisDoFim(const char *alvo) {
  char base[24];
  if (!alvo || !strchr(alvo, ':') || player_id_canal()[0]) return;
  if (!player_proximo_do_concluido(alvo)) return;
  idBaseDoTitulo(base, sizeof base);
  if (!base[0] || fontepref_tocando_semear(base) != 1) return;
  snprintf(buscaNextAlvo, sizeof buscaNextAlvo, "%s", alvo);
  printf("[detail] %s: next episode after the one that just finished: follows its source, like Next\n", alvo);
  fflush(stdout);
}
// Closing the player does not hold the catalog (fecharSessao itself starts a
// Continue Watching rebuild), so the index taken before it can slide or the
// title can leave (#697). Copy before closing, reopen from the copy.
static CatItem reabrirCopia;
// Minha noite (minhanoite.h): a marca da sessao no ar, lida ANTES de fechar. So
// uma sessao aberta a entrega; um titulo aberto do zero nao herda nada.
static int reabrirMn, reabrirPassiva;
static void reabrirGuardar(int titulo) {
  const CatItem *c = cat_item(titulo);
  int mesmo = player_indice() == titulo;   // outro titulo nao herda a marca
  reabrirMn = mesmo && player_minha_noite(); reabrirPassiva = mesmo && player_passivo();
  if (c) reabrirCopia = *c; else memset(&reabrirCopia, 0, sizeof reabrirCopia);
}
static int reabrirTitulo(int titulo) {
  int i = cat_indice_reabrir(titulo, &reabrirCopia);
  int mn = reabrirMn, passiva = reabrirPassiva;
  // Reabrir a mesma sessao nao e um gesto; a marca vale para UMA reabertura.
  reabrirMn = reabrirPassiva = 0;
  if (i >= 0) {
#ifdef NV_SHOT_HOOKS
    if (shotAoReabrirIndice) shotAoReabrirIndice(i);
#endif
    if (mn && passiva) player_passivo_armar();
    player_abrir(i, NULL);
    if (mn) player_passivo_repor(mn, passiva);
  }
  return i;
}
static void abrirProximoEpisodio(int t, int e, int apontar) {
  Uint32 pedidoEm = SDL_GetTicks();
  uint64_t sessaoEntrada = nv_perfil_sessao_ler();
  int titulo = player_indice();
  char atual[64], alvo[64];
  int esperou = proximoIntento.tem;
  ProximoOrigem origem = proximoIntento.origem;
  alvoPlayer(atual, sizeof atual);
  // A publicacao pode mover a mesma obra durante a espera. A mudanca de
  // video, episodio ou sessao, por outro lado, revoga o pedido antigo.
  if (!(esperou ? proximopreparo_origem_atual(&origem, titulo)
                : proximopreparo_fixar_origem(&origem, titulo)) ||
      !cat_id_stream(titulo, t, e, alvo, sizeof alvo) || !alvo[0] ||
      (esperou && (proximoIntento.t != t || proximoIntento.e != e ||
                   strcmp(atual, proximoIntento.atual) || strcmp(alvo, proximoIntento.alvo)))) {
    memset(&proximoIntento, 0, sizeof proximoIntento);
    proximopreparo_cancelar();
    player_episodio_pedido_liberar(); return;
  }
  if (esperou) pedidoEm = proximoIntento.inicio;
  uint64_t sessaoPerfil = esperou ? proximoIntento.sessaoPerfil : sessaoEntrada;
  ProximoPreparoResultado preparada = {0};
  int pronta = proximopreparo_consumir(alvo, &preparada);
  if (!nv_perfil_fonte_atual(sessaoPerfil) ||
      (pronta && (!nv_perfil_fonte_mesma(preparada.sessaoPerfil, sessaoPerfil) ||
                  preparada.temporada != t || preparada.episodio != e))) {
    proximopreparo_liberar_resultado(&preparada);
    memset(&proximoIntento, 0, sizeof proximoIntento); proximopreparo_cancelar();
    player_episodio_pedido_liberar();
    return;
  }
  if (!pronta && proximopreparo_em_curso(alvo)) {
    if (!proximoIntento.tem || strcmp(proximoIntento.alvo, alvo))
      player_toast_ex(i18n("Abrindo fonte"), 1500, "aj_loader", PLR_TOM_INFO);
    proximoIntento.tem = 1; proximoIntento.origem = origem;
    proximoIntento.t = t; proximoIntento.e = e; proximoIntento.apontar = apontar;
    proximoIntento.geracao = proximopreparo_geracao();
    proximoIntento.inicio = pedidoEm;
    proximoIntento.sessaoPerfil = sessaoPerfil;
    snprintf(proximoIntento.atual, sizeof proximoIntento.atual, "%s", atual);
    snprintf(proximoIntento.alvo, sizeof proximoIntento.alvo, "%s", alvo);
    return;
  }
  memset(&proximoIntento, 0, sizeof proximoIntento);
  reabrirGuardar(titulo);
  // A conta pode mudar num worker depois de consumir. So adotar os bytes
  // sob o mesmo ator; nao segurar esta trava ao salvar/fechar o player.
  if (!proximopreparo_mesma_serie(&reabrirCopia, origem.imdb, origem.tipo) ||
      !nv_perfil_fonte_travar(sessaoPerfil)) {
    proximopreparo_liberar_resultado(&preparada); proximopreparo_cancelar();
    player_episodio_pedido_liberar();
    return;
  }
#ifdef NV_ANDROID
  unsigned tokenAdotado = pronta ? preparada.token : 0;
  if (pronta && preparada.token) {
    player_precarregar_adotar(preparada.token); preparada.token = 0;
  }
#endif
  nv_perfil_sessao_destravar();
  // Consumir/adotar vem antes do encerramento: posplay_fechar e video_parar
  // so podem cancelar os trabalhos que ainda pertencem ao episodio antigo.
  diagnostico_cancelar_vazao();
#ifdef NV_TPK
  tbburn_manter_proximo();
#endif
  player_inicio_saida(PS_PROXIMO);
  player_encerrar();
  celebracaoSaiuDoPlayer();
  (void)player_proximo_do_concluido(NULL);
  limparFonteVOD();
  player_inicio_pedido(pedidoEm, PLR_INICIO_PROXIMO, pronta && preparada.indiceFonte >= 0 && !esperou, esperou);
  if (!nv_perfil_fonte_atual(sessaoPerfil) || (titulo = reabrirTitulo(titulo)) < 0) {
    player_inicio_cancelar();
#ifdef NV_ANDROID
    if (tokenAdotado) player_precarregar_cancelar(tokenAdotado);
#endif
    proximopreparo_liberar_resultado(&preparada); proximopreparo_cancelar();
    return;
  }
  // Fechar pode republicar o catalogo outra vez. O retrato da nova sessao
  // e o slot que recebera o progresso precisam corresponder ao pedido.
  CatItem reaberta;
  int mesmaSerie = player_ultimo_titulo(&reaberta, NULL, NULL) &&
                   proximopreparo_mesma_serie(&reaberta, origem.imdb, origem.tipo);
  if (mesmaSerie) player_definir_episodio(t, e);
  titulo = player_indice();
  // Abrir/fechar nao seguram a trava de identidade. Conferir outra vez antes
  // de publicar a lista e seu orcamento como uma unica transferencia curta.
  if (!mesmaSerie || !proximopreparo_mesma_serie(cat_item(titulo), origem.imdb, origem.tipo) ||
      !nv_perfil_fonte_travar(sessaoPerfil)) {
#ifdef NV_ANDROID
    if (tokenAdotado) player_precarregar_cancelar(tokenAdotado);
#endif
    proximopreparo_liberar_resultado(&preparada); proximopreparo_cancelar();
    player_encerrar();
    return;
  }
  // O caminho pronto dispensa addons_buscar, que normalmente atualiza este
  // alvo. Os recuos futuros tambem devem capturar o episodio que abriu.
  debrid_definir_episodio(t, e);
  // A ordem conserva o progresso do episodio anterior e nao transfere seu
  // percentual para o proximo. O painel precisa apontar o novo episodio.
  if (apontar) cat_apontar_episodio(titulo, t, e);
  if (pronta) {
    unsigned listaAntes = stream_lista_geracao();
    stream_definir_alvo(alvo);
    stream_definir_lista_idade(preparada.fontes, preparada.n, preparada.idadeMs);
    // O setter conserva a lista anterior se faltar memoria. Nunca transferir
    // indices/politica do Next para aquela lista ou adotar seu buffer depois.
    if (stream_lista_geracao() == listaAntes || stream_n() != preparada.n ||
        !stream_lista_do_alvo(alvo)) {
      // Nao repetir automaticamente os links ja cobrados do snapshot. A
      // abertura falha sem fonte, e a lista antiga tambem sai da folha.
      stream_definir_lista(NULL, 0);
      aguardandoFonte = 0; fonteEscolhida = -1;
      nv_perfil_sessao_destravar();
#ifdef NV_ANDROID
      if (tokenAdotado) player_precarregar_cancelar(tokenAdotado);
#endif
      proximopreparo_liberar_resultado(&preparada);
      player_erro_fonte();
      return;
    }
    fonteFalha = preparada.politica; preparada.politica = NULL;
    fonteFalhaLista = stream_lista_geracao();
    fonteFalhaManual = -1; fonteFalhaPos = -1.0;
    limparTrocaCurta();
    fonteFalhaEsperando = fonteFalhaN = 0;
    fontePedidoGeracao = novaGeracaoFonte(); limparFontePendente();
    fonteEscolhida = preparada.indiceFonte; aguardandoFonte = 2;
    if (fonteEscolhida == -2 && fonteFalha &&
        pedirFonteJob(FJOB_FALHA, fontePedidoGeracao, NULL, 0) < 0) fonteEscolhida = -1;
    nv_perfil_sessao_destravar();
    const CatItem *ci = cat_item(titulo);
    if (ci) addons_buscar_legendas(alvo, ci->tipo);
    proximopreparo_liberar_resultado(&preparada);
    marco("proximo episodio: fonte preparada");
  } else {
    nv_perfil_sessao_destravar();
    marco("proximo episodio: buscando fontes");
    buscarParaPlayer();
    // A busca limpa o alvo anterior junto com o estado da fonte.
    snprintf(buscaNextAlvo, sizeof buscaNextAlvo, "%s", alvo);
    if (!tocarParteGuardada() && !(ajustes_link_reusar() && tocarFonteGuardada(0))) aguardandoFonte = 1;
  }
}
static void proximoPreparoPasso(void) {
  // O gesto novo tem prioridade sobre uma contagem ja entregue. O worker
  // fica para o roteador consumir se for o mesmo Next, ou cancelar no Anterior.
  if (player_transporte_pedido_pendente()) {
    memset(&proximoIntento, 0, sizeof proximoIntento);
    return;
  }
  char atual[64] = "";
  if (player_aberto() && !player_quer_sair() && !player_id_canal()[0]) alvoPlayer(atual, sizeof atual);
  proximopreparo_passo(atual);
  if (!proximoIntento.tem) return;
  if (!atual[0] || strcmp(atual, proximoIntento.atual) ||
      !proximopreparo_origem_atual(&proximoIntento.origem, player_indice()) ||
      proximoIntento.geracao != proximopreparo_geracao() ||
      !nv_perfil_fonte_atual(proximoIntento.sessaoPerfil)) {
    memset(&proximoIntento, 0, sizeof proximoIntento); proximopreparo_cancelar();
    player_episodio_pedido_liberar();
  } else if (!proximopreparo_em_curso(proximoIntento.alvo))
    abrirProximoEpisodio(proximoIntento.t, proximoIntento.e, proximoIntento.apontar);
}
// AQUECER CONEXOES (aquecer.h). Sem efeito no .wgt (o navegador cuida das dele).
// Na pagina do titulo: a API do debrid; quando a lista de fontes chega ou cresce:
// o host de cada uma das primeiras. Nunca resolve link nem cria arquivo.
static void aquecerAoAbrirTitulo(void) {
#ifndef __EMSCRIPTEN__
  const char *api[4];
  int n;
  if (!ajustes_fonte_aquecer()) return;
  n = debrid_origens(api, 4);
  if (n > 0) aquecer_pedir(api, n);
#endif
}
static void aquecerQuandoChegarem(void) {
#ifndef __EMSCRIPTEN__
  static int visto = -1;
  int sn;
  if (!detail_aberto() || player_aberto() || aguardandoFonte || !ajustes_fonte_aquecer()) { visto = -1; return; }
  sn = stream_n();
  if (sn == visto) return;
  visto = sn;
  if (sn > 0) {
    char u[6][256];
    const char *p[6];
    int k, q = stream_urls_para_aquecer(u, 6);
    for (k = 0; k < q; k++) p[k] = u[k];
    if (q > 0) aquecer_pedir(p, q);
  }
#endif
}
// TOCAR ENQUANTO CONFERE. O fio que confere publica a primeira candidata da
// fila (streams.c); aqui ela entra no player na hora, SEM esperar o veredito.
// Mesmo estado de uma fonte automatica aberta (fonteVODAutomatica, a contagem
// de tentativas e o relogio dos 15 s sem sinal), so que aguardandoFonte fica em
// 2 ate o veredito: e ele que impede o resto do app de trocar a fonte por baixo.
static void abrirAntecipada(int i) {
  const Stream *s = stream_item(i);
  if (!s || !s->url[0]) return;
  printf("[fonte] tocando enquanto confere: \"%s\" (%d)\n", s->rotulo, i);
  fflush(stdout);
  marco("fonte: tocando enquanto confere");
  if (fioFonteVivo && fonteJob.tipo == FJOB_ADDON &&
      (fonteJob.geracao != fontePedidoGeracao || fonteJobCancelado(&fonteJob) ||
       fonteJob.listaGeracao != stream_lista_geracao())) return;
  antPreAuto = fonteVODAutomatica; antPreTent = fonteVODTentativas; antPreDesde = fonteVODDesde;
  antAberta = i;
  stream_definir_atual(i);
  video_definir_dv(s->dolbyVision);
  video_definir_cabecalhos(s->cabecalhos);
  video_definir_mp4(stream_e_mp4(s));
  definirFonteVOD(s->url);
  player_inicio_conferencia(1);
  fonteVODAutomatica = 1;
  fonteVODTentativas++;
  fonteVODDesde = inicioPrazoFonte();
  player_definir_tentativa(fonteVODTentativas, VOD_FONTE_MAX_TENTATIVAS);
}
// A candidata aberta nao serve (veredito, erro do player ou outra escolhida):
// o player volta a "abrindo fonte" e a conta volta ao que era. A fila segue.
static void desfazerAntecipada(const char *porque) {
  if (antAberta < 0) return;
  printf("[fonte] aberta antes do veredito e descartada: %s (%d)\n", porque, antAberta);
  fflush(stdout);
  antAberta = -1;
  if (player_aberto()) { player_inicio_motivo(PM_FALHA); player_voltar_a_esperar(); }
  fonteVODAutomatica = antPreAuto; fonteVODTentativas = antPreTent; fonteVODDesde = antPreDesde;
  player_definir_tentativa(antPreTent, antPreTent ? VOD_FONTE_MAX_TENTATIVAS : 0);
}
static void vigiarAntecipada(void) {
  int est = FA_NADA, i;
  if (fonteFalha || trocaCurtaPendente()) return;
  if (aguardandoFonte != 2 || fonteEscolhida != -2 || player_id_canal()[0] ||
      !player_aberto() || player_quer_sair()) {
    if (antAberta >= 0 && aguardandoFonte != 2) antAberta = -1;
    return;
  }
  // A publicacao anterior nunca autoriza um Next manual ou um sucessor na fila.
  if (fonteNextManualIdx >= 0 || fontePendenteTipo) return;
  i = stream_antecipada(&est);
  switch (fa_acao(antAberta, i, est, video_falhou() || player_fonte_falhou())) {
    case FA_ACAO_ABRIR: abrirAntecipada(i); break;
    case FA_ACAO_DESFAZER_VEREDITO: desfazerAntecipada("a conferencia reprovou"); break;
    case FA_ACAO_DESFAZER_PLAYER:
      printf("[fonte] erro do player antes do veredito: %s\n", video_erro_texto());
#ifdef NV_ANDROID
      stream_automatico_erro_decoder(antAberta, video_erro_decoder_codigo(), 0);
#endif
      fa_player_falhou(antAberta);
      marcarFonteMorta(antAberta);
      stream_automatico_excluir_irmas(antAberta);
      desfazerAntecipada("o player errou primeiro");
      break;
    default: break;
  }
}
// Pede a verificacao da proxima candidata automatica, com a sessao do player
// aberta. 0 quando nem deu para pedir (ja mostrou o erro).
static int pedirProximaFonteVOD(int depoisDe, int motivo) {
  unsigned geracao = novaGeracaoFonte();
  if (motivo != 2 && !(motivo == 4 && fonteLeveAgora)) limparTrocaCurta();
  if (!fonteCurtaMantida) juntos_preferir_reserva();
  fonteFalhaAutoHealMotivo = motivo;
  fonteLeveAntes = fonteLeve;
  fonteLeve = fonteLeveAgora; fonteLeveAgora = 0;
  fonteLevePedido = geracao;
  fonteEsgotadaMotivo = 0;
  fonteCurtaPedido = geracao;
  fonteCurtaDesde = fonteCurtaMantida ? fonteVODDesde : 0;
  aguardandoFonte = 2;
  fontePedidoGeracao = geracao;
  fonteEscolhida = -2;
  limparFontePendente();
  OrigemPedidoFonte origem = origemPedidoFonte();
  int tipo = fonteFalha ? FJOB_FALHA : FJOB_PROXIMA_VOD;
  if (fonteFalha) fonteFalhaEsperando = 0;
  else {
    fonteDepoisDe = depoisDe;
    fonteRestantes = VOD_FONTE_MAX_TENTATIVAS - fonteVODTentativas;
    if (fonteRestantes < 1) fonteRestantes = 1;
  }
  if (pedirFonteJobNaOrigem(tipo, geracao, NULL, 0, origem) >= 0) return 1;
  if (!validarOrigemVOD(origem)) return 0;
  if (trocaCurtaPendente()) { recusarTrocaCurta(); return 0; }
  aguardandoFonte = 0;
  limparFonteVOD();
  player_erro_fonte();
  return 0;
}
// O titulo tocando desmente a marca, mesmo depois de o vigia vencer.
// A duracao real desta sessao rejeita clipes de aviso e o trailer do detalhe.
// Clipe de aviso (duracao conhecida e curta) tambem anda, mas nao e o titulo.
// Vai tocar (4.2): este resultado veio depois de uma troca automatica de fonte?
static int vtregTrocou(void) {
  // Os dois contadores incluem a tentativa atual: a primeira fonte vale 1.
  return fonteFalha ? fontefalha_tentativas(fonteFalha) > 1 : fonteVODTentativas > 1;
}
static void registrarFonteVODTocando(void) {
  double d = video_duracao();
  if (player_arquivo_usb() || player_quer_sair() || video_falhou() || !fonteProvouTocar()) return;
#ifdef NV_ANDROID
  // Quem sai depois de assistir reabre sem nova sonda. Pausa e espera nao contam.
  static Uint32 renovou;
  int original = 1;
#if NV_QUALIDADE_ADAPTAVEL
  original = !qa_ativa();   // a versao menor em cena nao prova o arquivo original
#endif
  if (original && provaLimpa && SDL_GetTicks() - renovou >= 5000u && video_tocando() && !video_bufferando_ms()) {
    renovou = SDL_GetTicks();
    stream_prova_renovar(stream_atual());
  }
#endif
  if (provaLimpa || (d > 1.0 && d < 120.0)) return;
  provaLimpa = 1;
  stream_vod_tocou(stream_atual());
  vtregenvio_resultado(VTR_TOCOU, vtregTrocou());
}

// SONDA DEPOIS DA RECUSA DO PLAYER (#364, fontesonda.h). O player nativo
// recusou a URL no preparo (erro de conexao): repete o pedido pelo nosso
// cliente, FORA do fio de quadro, e escreve uma linha so, sem caminho nem query.
// Uma vez por URL.
typedef struct { char url[NV_MEDIA_URL_MAX]; char cab[512]; } SondaRecusa;
static void *sondarRecusaFio(void *u) {
  SondaRecusa *p = u;
  const char *vetor[8];
  char *l, *ctx = NULL, fim[NV_MEDIA_URL_MAX], mime[96], linha[400];
  int nc = 0, http = 0, ok;
  long corpo = -1;
  Uint32 t0 = SDL_GetTicks();
  fim[0] = 0; mime[0] = 0;
  for (l = strtok_r(p->cab, "\n", &ctx); l && nc < 7; l = strtok_r(NULL, "\n", &ctx)) vetor[nc++] = l;
  vetor[nc] = NULL;
  ok = rede_url_final_tipo(p->url, 6, nc ? vetor : NULL, fim, sizeof fim, &http,
                           mime, sizeof mime, &corpo);
  // O pedido nao conta os saltos: 1 = "houve ao menos um" quando o destino mudou.
  fontesonda_linha(linha, sizeof linha, ok && fim[0] ? fim : p->url, http,
                   ok && fim[0] && strcmp(fim, p->url) ? 1 : 0, mime,
                   (unsigned)(SDL_GetTicks() - t0));
  printf("%s\n", linha);
  fflush(stdout);
  free(p);
  return NULL;
}
static void sondarAposRecusa(void) {
#ifndef __EMSCRIPTEN__
  static char ultima[NV_MEDIA_URL_MAX];
  const char *url = video_url_atual();
  const Stream *s;
  SondaRecusa *p;
  pthread_t t;
  if (!url || !*url || rede_url_local(url) || xtream_url_limitada(url) || !fontesonda_erro_conexao(video_erro_texto())) return;
  if (!strcmp(url, ultima)) return;
  snprintf(ultima, sizeof ultima, "%s", url);
  s = stream_atual() >= 0 ? stream_item(stream_atual()) : NULL;
  p = calloc(1, sizeof *p);
  if (!p) return;
  snprintf(p->url, sizeof p->url, "%s", url);
  if (s) snprintf(p->cab, sizeof p->cab, "%s", s->cabecalhos);
  if (pthread_create(&t, NULL, sondarRecusaFio, p) == 0) pthread_detach(t);
  else free(p);
#endif
}
// ---------------------------------------------------------------- partes
// UM ARQUIVO DE DENTRO DA FONTE, E O FILME EM PARTES (partes.h).
//
// Tres caminhos chegam aqui, e os tres pedem o link do CDN ao TorBox num fio
// (partes_link_pedir) com o player em "abrindo fonte":
//   - escolha em "Arquivos desta fonte" (segurar OK na folha): abrirParte;
//   - fim de uma parte com a seguinte na sessao: o link sai 60 s antes do fim
//     e a troca acontece no fim do fluxo;
//   - Retomar com um ponto guardado (tocarParteGuardada): a mesma parte, no
//     mesmo ponto. Falhou? A escolha normal assume, com a busca de fundo.
// A fonte escolhida a mao que nao abre mostra o cartao de erro e NAO marca o
// link do addon como morto: o arquivo e outro.
enum { PF_NADA = 0, PF_LINK, PF_RETOMAR, PF_ABRINDO, PF_TOCANDO };
static int parteFase;
static int parteRetomada;           // o arquivo aberto veio do ponto guardado
static double partePos = -1;        // onde abrir dentro do arquivo (-1 = do inicio)
static Uint32 parteDesde, parteGuardouEm;
static char parteUrl[NV_MEDIA_URL_MAX];
static int parteMp4, parteRenovou;   // .mp4; links novos pedidos depois de tocar
static PartesLista parteArqLista;    // o item do arquivo tocando (sessao ou nao)
static int parteArqK = -1;
// A IDENTIDADE (id + tipo + T/E) a que o pedido de link do TorBox esta
// vinculado: a do titulo reaberto na escolha, ou a da sessao no Retomar da
// parte guardada. A entrega confere a sessao aberta contra ela; outra = cai.
// `ger` e a GERACAO DE FOLHA (folhaMarcas) em que o pedido saiu: uma folha de
// Fontes aberta depois (mesmo da mesma obra e do mesmo T/E) invalida o pedido
// — o link antigo nao e entregue no lugar da escolha nova. Fechar/trocar/
// cancelar zeram o pedido inteiro (parteZerar).
static struct { int tem; CatItem c; int t, e; unsigned ger; } parteIdent;
// A FONTE QUE TOCA E UMA PARTE? Arquivo bem mais curto que o titulo (o aviso
// de duracao, player_parece_parte): pergunta ao TorBox pelos outros arquivos
// do item, uma vez por link. Com 2 partes ou mais, a sessao liga sem reabrir
// nada (o link do addon continua tocando) e a parte seguinte entra no fim.
static char parteAutoUrl[NV_MEDIA_URL_MAX];
static int parteAutoEsperando;
static int parteProx = -1, parteProxFase;   // 0 nada, 1 pedido, 2 pronto, 3 falhou, 4 ultima tentativa
static Uint32 parteProxDesde;
static char parteProxUrl[NV_MEDIA_URL_MAX];
static double parteFimPos = -1;
static Uint32 parteFimDesde;
static Uint32 parteProxProntoEm;       // quando o link adiantado da seguinte chegou
static int parteContagemFeita;         // a contagem desta parte ja subiu
static int parteForcar;                // 1 "Assistir agora": troca ja; 2 contagem vencida: espera a busca
static int parteSalto = -1, parteSaltoUsaProx;
static double parteSaltoPos = -1;
static Uint32 parteSaltoDesde;
static int parteFimArqFeito;           // a fileira do fim deste arquivo ja subiu
static double parteSaltoDepois = -1;   // salto pela barra: abre do inicio, busca no 1o quadro
static const char *parteFimComo = "end of stream";

static void parteAviso(int k) {
  const PartesLista *l = partes_sessao_lista();
  char t[64];
  if (!l || partes_numero(l, k) <= 0) return;
  snprintf(t, sizeof t, i18n("Parte %d de %d"), partes_numero(l, k), partes_principais(l));
  player_toast_ex(t, 3500, "aj_film", PLR_TOM_INFO);
}
static int nomeMp4(const char *nome) {
  size_t L = nome ? strlen(nome) : 0;
  return L > 4 && (!strcasecmp(nome + L - 4, ".mp4") || !strcasecmp(nome + L - 4, ".m4v"));
}
static void parteZerar(void) {
  parteFase = PF_NADA; parteRetomada = 0; partePos = -1; parteRenovou = 0; parteArqK = -1;
  memset(&parteIdent, 0, sizeof parteIdent);
  parteSalto = -1; parteForcar = 0; parteContagemFeita = 0; parteFimArqFeito = 0; parteFimPos = -1;
  parteSaltoDepois = -1;
  // A deteccao automatica e "uma vez por link" DENTRO de uma reproducao:
  // reabrir o mesmo filme (o mesmo link reusado) pergunta de novo (log da TV,
  // 23/10: a 2a abertura tocou a parte 1 sem sessao e o fim dela marcou o
  // filme como concluido).
  parteAutoUrl[0] = 0; parteAutoEsperando = 0;
  partescartao_fechar();
  parteUrl[0] = 0; parteProx = -1; parteProxFase = 0; parteProxUrl[0] = 0;
  partes_link_cancelar();
  partes_arquivo_limpar();
  player_fim_proprio(0);   // a special's own ending must not outlive its session
}
// Entrega o link ao player: sempre sem o ponto do catalogo (ele e o do FILME
// inteiro, partes_virtual), com o ponto DENTRO do arquivo quando ha.
#ifdef NV_SHOT_HOOKS
static int shotParteEntregas;
#endif
static void parteTocar(const char *url, double pos) {
#ifdef NV_SHOT_HOOKS
  shotParteEntregas++;
#endif
  player_do_inicio();
  if (pos > 1.0) player_definir_retomada_fonte(pos);
  snprintf(parteUrl, sizeof parteUrl, "%s", url);
  video_definir_cabecalhos("");
  video_definir_mp4(parteMp4);
  definirFonteVOD(url);
#ifdef NV_TPK
  video_tpk_cdn_arquivo(url, parteArqLista.usenet, parteArqLista.item,
                        parteArqK >= 0 && parteArqK < parteArqLista.n ? parteArqLista.arq[parteArqK].id : -1);
#endif
  parteFase = PF_ABRINDO; parteDesde = SDL_GetTicks(); parteGuardouEm = 0;
  parteProx = -1; parteProxFase = 0; parteProxUrl[0] = 0;
  parteFimArqFeito = 0; parteFimPos = -1; parteForcar = 0;
  // O arquivo e das partes: nao e mais a escolha do automatico.
  fonteVODAutomatica = 0; fonteVODDesde = 0; fonteManualDesde = 0;
  // O arquivo que toca: a saida do player guarda o ponto dele (partes.h).
  if (parteArqK >= 0 && parteArqK < parteArqLista.n) {
    char a[64];
    alvoPlayer(a, sizeof a);
    partes_arquivo_definir(a, parteArqLista.usenet, parteArqLista.item, parteArqLista.arq[parteArqK].id);
    // Especial/OVA/extra sem sessao: o fim e a fileira dos arquivos da fonte.
    player_fim_proprio(!partes_sessao_de(a) && parteArqLista.n > 1 &&
                       parteArqLista.arq[parteArqK].tipo != PARTE_EP);
  }
}
static int perfilPermiteReproduzir(int indice);
#ifdef NV_SHOT_HOOKS
// Capturas: quantos links de arquivo a escolha em "Arquivos desta fonte" pediu
// ao TorBox (o pedido sai so depois da identidade reaberta conferida).
static int shotPartePedidos;
int app_shot_parte_pedidos(void) { return shotPartePedidos; }
// Capturas: quantos links de arquivo chegaram ao player (parteTocar).
int app_shot_parte_entregas(void) { return shotParteEntregas; }
// Capturas: a fase do pedido de arquivo (PF_*; 0 = nada) e o ponto dentro do
// arquivo com que ele abriria (partePos; -1 = do inicio).
int app_shot_parte_fase(double *pos) { if (pos) *pos = partePos; return parteFase; }
// Capturas: o pedido de link fica `ms` mais velho (o prazo de 30 s vence no
// proximo vigiarPartes, sem esperar o relogio).
void app_shot_parte_envelhecer(Uint32 ms) { parteDesde -= ms; }
// Capturas: o player esperando a escolha normal de fonte (o recuo do Retomar).
int app_shot_aguardando_fonte(void) { return aguardandoFonte; }
void app_shot_escolher_parte(int fonte, const PartesLista *l, int k);
#endif
static void abrirParte(int fonte, const PartesLista *l, int k, const FolhaIdent *ident) {
  int titulo = player_aberto() ? player_indice() : detail_indice();
  if (!perfilPermiteReproduzir(titulo)) { aguardandoFonte = 0; folhaParaTocar = 0; return; }
  const Stream *s = stream_item(fonte);
  Stream escolhida;
  CatItem pedido;
  char alvo[64];
  int t = 0, e = 0, serie, manterInicio = 0;
  PartesPonto pt;
  if (!l || k < 0 || k >= l->n) return;
  // Sem a fonte do addon (o Retomar abriu a parte guardada direto): o arquivo
  // abre do mesmo jeito, so sem a "fonte que tocava" para voltar.
  if (s) escolhida = *s;
  else { memset(&escolhida, 0, sizeof escolhida); fonte = -1; }
  s = &escolhida;
  aguardandoFonte = 0;
  senseCancelarConserto();
  limparFonteVOD();
  // A IDENTIDADE DO GESTO veio com a escolha (a da folha, fixada quando ela
  // abriu: a sessao do player ou a obra da pagina, com o T/E dela), nunca o
  // slot relido agora — o catalogo pode ter republicado o indice com o filme
  // homonimo. Serie ou nao sai DELA.
  reabrirGuardar(titulo);
  consumirFolhaTocar(NULL, NULL);
  if (ident && ident->tem && ident->c.imdb[0]) {
    reabrirCopia = ident->c;
    t = ident->t; e = ident->e;
  } else memset(&reabrirCopia, 0, sizeof reabrirCopia);
  pedido = reabrirCopia;
  if (!pedido.imdb[0]) {
    // Sem identidade, a reabertura cairia no ocupante do slot: nada abre.
    printf("[partes] file pick: no title identity for slot %d; nothing opens\n", titulo);
    fflush(stdout);
    return;
  }
  serie = !strcmp(pedido.tipo, "series") || !strcmp(pedido.tipo, "show");
  // START OVER da sessao viva segue para o arquivo do MESMO episodio (o guarda
  // do ponto antigo), lido ANTES de fechar, como na troca de fonte.
  inicioAntesDaTroca();
  // Save the old file's resume point without completing a manual source switch.
  int retomarSala = juntos_no_player();
  if (player_aberto()) { player_inicio_motivo(PM_PESSOA); player_encerrar_fonte(); }
  parteZerar();
  if (serie) {
    const ParteArq *a = &l->arq[k];
    if (a->episodio > 0 && a->tipo != PARTE_EXTRA) {
      if (a->temporada > 0 || a->temporadaZero || a->tipo == PARTE_ESPECIAL) t = a->temporada;
      e = a->episodio;
    } else if (k != l->atual || a->tipo != PARTE_EP) t = e = -1;
  }
  diagnostico_cancelar_vazao();
  if ((titulo = reabrirTitulo(titulo)) < 0) { inicioSessaoSoltar("[arquivo: titulo nao reabriu]"); return; }
  // O TITULO REALMENTE REABERTO, ANTES DE QUALQUER ENTREGA: outro id, ou o
  // mesmo id com outro tipo (o filme no lugar da serie), e a escolha cai — o
  // arquivo do episodio do gesto nunca e pedido para outra identidade.
  { CatItem aberto;
    int temAberto = player_ultimo_titulo(&aberto, NULL, NULL);
    if (!temAberto || !reabertoCompativel(&aberto, &pedido, t, e)) {
      printf("[partes] file pick: reopened %s/%s is not %s/%s T%dE%d; pick dropped\n",
             temAberto ? aberto.imdb : "?", temAberto ? aberto.tipo : "?", pedido.imdb, pedido.tipo, t, e);
      fflush(stdout);
      inicioSessaoSoltar("[arquivo: identidade incompativel]");
      player_encerrar();
      return;
    }
    // START OVER: o arquivo do MESMO titulo/episodio/ciclo rearma o guarda
    // (player_abrir o zerou) ANTES do episodio; outro episodio ou outra obra
    // desfaz a intencao. A comparacao do guarda na saida e nos checkpoints e
    // a de sempre (posicao/duracao reais do arquivo, ou virtuais da sessao de
    // partes do filme).
    if (inicioSessaoVale(&aberto, t, e)) {
      player_recomecar();
      manterInicio = 1;
      printf("[partes] file pick: Start over kept (%s T%dE%d, %s %.0f s)\n", inicioSessao.imdb, t, e,
             inicioSessao.tocou ? "from" : "from the start,", inicioSessao.tocou ? inicioSessao.pos : 0.0);
      fflush(stdout);
    } else if (inicioSessao.ativo) inicioSessaoSoltar("[arquivo de outra identidade ou episodio]");
    // A IDENTIDADE A QUE O LINK FICA VINCULADO, conferida na entrega, com a
    // geracao da folha da escolha (a de agora: a marca ja foi conferida).
    parteIdent.tem = 1; parteIdent.c = aberto; parteIdent.t = t; parteIdent.e = e;
    parteIdent.ger = folhaMarcas; }
  if (retomarSala) juntos_retomar_player(0);
  player_definir_episodio(t, e);
  stream_definir_atual(fonte);
  if (fonte >= 0) voltaFonte = escolhida;
  torrentSessao++;
  p2pmotor_cancelar();
  p2p_cancelar();
  p2pmotor_parar_fundo();
  video_definir_dv(s->dolbyVision);
  alvoPlayer(alvo, sizeof alvo);
  // O MESMO ARQUIVO do ponto guardado continua de onde parou; outro comeca.
  // START OVER mantido: nunca o ponto guardado (a pessoa recomecou); o arquivo
  // do episodio sozinho segue da posicao real se a sessao ja tinha tocado.
  if (manterInicio) partePos = serie && inicioSessao.tocou ? inicioSessao.pos : -1;
  else if (partes_ponto_pegar(alvo, sessao_usuario(), perfis_ativo(), &pt) &&
      pt.item == l->item && pt.usenet == l->usenet && pt.arquivo == l->arq[k].id)
    partePos = pt.pos;
  // SERIE: o pacote da temporada tem os episodios como "partes", mas episodio
  // seguinte e o Next de sempre. Num episodio o arquivo escolhido (um OVA, um
  // especial) toca sozinho, sem sessao de partes.
  if (serie) partes_sessao_parar("series episode: the file plays alone");
  else partes_sessao_iniciar(alvo, l, k);
  // Outro arquivo que o do ponto guardado: o ponto antigo nao vale mais. Com
  // o Start over mantido, o ponto fica (o guarda protege o que existia).
  if (partePos < 0 && !manterInicio) partes_ponto_esquecer(alvo, sessao_usuario(), perfis_ativo());
  if (!partes_lista_copiar(&parteArqLista, l)) { parteZerar(); return; }
  parteArqK = k;
  parteMp4 = nomeMp4(l->arq[k].nome);
  // O prazo de 30 s do link conta DAQUI. Sem isto ele contava de um relogio
  // velho e, minutos depois da primeira abertura, toda escolha "vencia" no
  // primeiro quadro (log da TV, 16/10: "no link from TorBox in 30 s" na hora,
  // e o link chegando 1 s depois).
  parteDesde = SDL_GetTicks();
  parteFase = PF_LINK;
#ifdef NV_SHOT_HOOKS
  shotPartePedidos++;
#endif
  partes_link_pedir(l->usenet, l->item, l->arq[k].id, 0);
  marco("abrir: arquivo da fonte (partes)");
  printf("[partes] playing file %d of %d from source #%d (%s, %s)%s\n", k + 1, l->n, fonte,
         l->arq[k].extra ? "extra" : "part", l->usenet ? "usenet" : "torrent",
         partePos > 1 ? ", from the saved point" : "");
  fflush(stdout);
}
// A ESCOLHA EM "ARQUIVOS DESTA FONTE" (streams.c): ela volta com a geracao da
// folha em que foi feita. So a folha cuja identidade foi fixada na abertura
// (folhaIdent, mesma marca) entrega; escolha de uma folha anterior, ou de uma
// folha sem identidade, e obsoleta e cai sem fechar nem pedir nada.
static void consumirEscolhaParte(void) {
  int pf, pk;
  unsigned marca;
  static PartesLista pl;
  if (!stream_partes_escolheu_marca(&pf, &pl, &pk, &marca)) return;
  if (!marca || marca != folhaIdent.marca || !folhaIdent.tem) {
    printf("[partes] file pick from sheet %u, open sheet is %u (%s): stale, dropped\n", marca, folhaIdent.marca,
           folhaIdent.tem ? folhaIdent.c.imdb : "no identity");
    fflush(stdout);
    consumirFolhaTocar(NULL, NULL);
    return;
  }
  abrirParte(pf, &pl, pk, &folhaIdent);
}
// RETOMAR NA PARTE GUARDADA. 1 = assumiu a abertura (o link vem num fio).
static int tocarParteGuardada(void) {
  PartesPonto p;
  char alvo[64];
  if (ajustes_fonte_manual() || !partes_disponivel() || player_id_canal()[0] || !player_aberto()) return 0;
  alvoPlayer(alvo, sizeof alvo);
  if (!alvo[0] || !partes_ponto_pegar(alvo, sessao_usuario(), perfis_ativo(), &p)) return 0;
  // "Do inicio" (ou o ponto do catalogo ja zerado): o filme comeca na parte 1
  // pela escolha normal, e o ponto da parte nao vale mais.
  // START OVER CONFIRMADO (o guarda do ponto antigo armado, player_recomecar):
  // o MESMO contrato do checkpoint, da troca de parte e da saida — o ponto do
  // arquivo FICA enquanto o guarda vale (sair cedo, o Retomar reabre o mesmo
  // arquivo no ponto de antes). Passou do ponto antigo em outra fonte, a
  // saida/checkpoint do player o soltam (arquivoAntigoSoltar).
  if (player_sem_retomada()) {
    if (player_recomeco_ativo()) {
      printf("[partes] Start over: the saved file point (%.0f s) stays under the guard\n", p.pos);
      fflush(stdout);
      return 0;
    }
    partes_ponto_esquecer(alvo, sessao_usuario(), perfis_ativo());
    return 0;
  }
  if (debrid_tb_disponivel() <= 0) return 0;
  parteZerar();
  limparFonteVOD();
  stream_definir_atual(-1);
  // O link fica vinculado a sessao que pediu (id + tipo + T/E).
  if ((parteIdent.tem = player_ultimo_titulo(&parteIdent.c, NULL, NULL)))
    player_episodio_atual(&parteIdent.t, &parteIdent.e);
  parteIdent.ger = folhaMarcas;
  parteFase = PF_RETOMAR; parteRetomada = 1; partePos = p.pos; parteDesde = SDL_GetTicks();
  partes_link_pedir(p.usenet, p.item, p.arquivo, 1);
  marco("abrir: parte guardada, sem busca");
  printf("[partes] resume: opening the saved part at %.0f s\n", p.pos);
  fflush(stdout);
  if (aguardandoFonte) {   // log 18: same leftover as in tocarFonteGuardada
    printf("[fonte] saved part plays: a source wait left from an earlier Play is cleared\n");
    fflush(stdout);
    aguardandoFonte = 0;
  }
  return 1;
}
// Nao deu na parte guardada: a escolha normal assume, com a busca de fundo
// que ja saiu (renovarListaDoPlayer / buscarParaPlayer antes daqui).
static void parteRecuar(const char *porque) {
  char alvo[64];
  alvoPlayer(alvo, sizeof alvo);
  printf("[partes] resume falls back to the normal pick: %s\n", porque);
  fflush(stdout);
  partes_ponto_esquecer(alvo, sessao_usuario(), perfis_ativo());
  partes_sessao_parar(porque);
  parteZerar();
  player_inicio_motivo(PM_FALHA);
  player_voltar_a_esperar();
  limparFonteVOD();
  aguardandoFonte = 1;
}
static void parteFalhou(const char *porque) {
  printf("[partes] the file did not open: %s\n", porque);
  fflush(stdout);
  if (parteRetomada) { parteRecuar(porque); return; }
  partes_sessao_parar("file did not open");
  parteZerar();
  if (!player_fonte_falhou()) player_erro_fonte_motivo(i18n("Não foi possível abrir este arquivo"), NULL);
}
// O FIM DE UMA PARTE. O fim de fluxo da TV (video_terminou) nem sempre chega:
// depois de um seek para o ultimo segundo a Samsung fica parada em 1532.03 de
// 1532 s, "tocando", sem evento (log da TV, 23/10, filme em 4 partes). Vale
// tambem a posicao parada nos ultimos 3 s por 2 s (o .tpk consulta a posicao
// devagar: 1,3 s num log), sem pausa da pessoa; bufferizando ali, 4 s.
static int parteNoFim(double d, double pos) {
  Uint32 parado;
  // Busca em curso, reconexao ou posicao segurada pela reabertura: o que o
  // host devolve e a posicao de ANTES do pedido. Parada perto do fim, ela
  // virava "fim parado" e trocava de arquivo no meio do seek (voltar de
  // 1498/1500 s). video_busca_em_voo cobre o .tpk inteiro: seek enviado e
  // nao confirmado, seek segurado pela sonda do mkvfix e a posMantida do
  // reabrindo; player_buscando cobre o arrasto da barra em qualquer alvo.
  if (player_buscando() || video_reconectando()
#ifdef NV_TPK
      || video_busca_em_voo()
#endif
      ) { parteFimPos = -1; return 0; }
  if (video_terminou()) {
    parteFimComo = "end of stream";
    return !(d > 120 && pos < d - 90);
  }
  if (!(d > 1.0) || !video_pronto() || video_falhou() || pos < d - 3.0 || player_pausa_pessoa()) {
    parteFimPos = -1;
    return 0;
  }
  if (parteFimPos < 0 || fabs(pos - parteFimPos) > 0.05) {
    parteFimPos = pos; parteFimDesde = SDL_GetTicks();
    return 0;
  }
  parado = SDL_GetTicks() - parteFimDesde;
  if (parado < 2000u || (video_bufferando_ms() && parado < 4000u)) return 0;
  parteFimComo = "stopped at the end";
  return 1;
}
// A switch asked early ("Start now", or the credits countdown) whose link did
// not come: the part still plays, so keep it and try again at the real end.
// Returns 1 when that is the case (the caller does not fail the session).
static int parteForcarSegue(double d, double pos) {
  if (!parteForcar || parteNoFim(d, pos)) return 0;
  parteForcar = 0;
  printf("[partes] next part: no link yet, the current part keeps playing\n");
  fflush(stdout);
  return 1;
}
// A parte de verdade antes de `k` (extras fora), ou -1.
static int parteAnterior(const PartesLista *l, int k) {
  for (int i = k - 1; l && i >= 0; i--) if (!l->arq[i].extra) return i;
  return -1;
}
// ONDE OS CREDITOS DESTA PARTE COMECAM: capitulo do proprio arquivo, ou
// AniSkip (anime). O TheIntroDB e o do FILME inteiro e nao vale para uma
// parte. Fora da janela (antes da metade, mais de 15 min, colado no fim): 0.
static double parteCreditos(double d) {
  double c = video_creditos();
  if (c <= 1.0 && intro_creditos_aniskip()) c = intro_creditos_seg();
  if (!(c > 1.0) || !(d > 120.0) || c < d * 0.5 || d - c > 900.0 || c >= d - 3.0) return 0;
  return c;
}
// TROCA para a parte `k` da sessao, com o link na mao; `pos` dentro dela
// (-1 = do inicio). O ponto do Retomar passa a ser dela.
static void parteTrocarPara(const PartesLista *sl, const char *alvo, int k, const char *url, double pos) {
  char u[NV_MEDIA_URL_MAX];
  PartesPonto pt = { sl->usenet, sl->item, sl->arq[k].id, pos > 1.0 ? pos : 0 };
  snprintf(u, sizeof u, "%s", url);
  // Com o Start over ainda antes do ponto antigo, o ponto do Retomar fica.
  int guarda = player_recomeco_ativo();
  partes_sessao_ir(k);
  if (!guarda) partes_ponto_guardar(alvo, sessao_usuario(), perfis_ativo(), &pt);
  parteRetomada = 0; parteRenovou = 0;
  parteArqK = k; parteMp4 = nomeMp4(sl->arq[k].nome);
  parteFimPos = -1; parteForcar = 0; parteContagemFeita = 0;
  partescartao_fechar();
  player_voltar_a_esperar();
  // Arquivo novo, faixas novas: a legenda automatica roda de novo e aplica a
  // escolha lembrada (log da TV, 23/10: a parte 2 mostrava a marca na
  // legenda, mas nada na tela ate escolher de novo).
  faixas_reiniciar();
  // ABRE DO INICIO E BUSCA DEPOIS (log da TV, 23/10): aberto direto no meio,
  // a TV leu 50-70 MB do comeco do arquivo antes do quadro (12-20 s); do
  // inicio o quadro vem em ~7 s e a busca, com o indice, e rapida.
  parteTocar(u, -1);
  parteSaltoDepois = pos > 1.0 ? pos : -1;
  parteAviso(k);
}
// SALTO PARA OUTRA PARTE (botao do OSD, ou a barra do filme inteiro): pede o
// link dela; a parte atual segue tocando ate ele chegar. Um por vez.
static void parteSaltar(int k, double pos, const char *motivo) {
  const PartesLista *sl = partes_sessao_lista();
  if (!sl || k < 0 || k >= sl->n || parteSalto >= 0) return;
  parteSalto = k; parteSaltoPos = pos; parteSaltoDesde = SDL_GetTicks();
  parteSaltoUsaProx = k == parteProx && parteProxFase == 2;
  if (!parteSaltoUsaProx) {
    // O pedido toma o lugar do link adiantado da seguinte (um so por vez).
    partes_link_pedir(sl->usenet, sl->item, sl->arq[k].id, 0);
    parteProxFase = 0; parteProx = -1; parteProxUrl[0] = 0;
  }
  printf("[partes] %s: part %d of %d%s%s\n", motivo, partes_numero(sl, k), partes_principais(sl),
         pos > 1.0 ? " at the chosen point" : "", parteSaltoUsaProx ? " (link ready)" : "");
  fflush(stdout);
}
// 1 enquanto ha salto pendente (o resto da sessao espera).
static int parteSaltoVigiar(const PartesLista *sl, const char *alvo) {
  static char u[NV_MEDIA_URL_MAX];
  int r, k = parteSalto;
  if (k < 0) return 0;
  if (parteSaltoUsaProx) {
    snprintf(u, sizeof u, "%s", parteProxUrl);
    parteSalto = -1;
    player_inicio_motivo(PM_PESSOA);
    parteTrocarPara(sl, alvo, k, u, parteSaltoPos);
    return 1;
  }
  r = partes_link_estado(u, sizeof u, NULL);
  if (r == 0 && SDL_GetTicks() - parteSaltoDesde <= 30000u) return 1;
  if (r != 1) {
    printf("[partes] no link for part %d: staying on this part\n", partes_numero(sl, k));
    fflush(stdout);
    parteSalto = -1;
    player_toast_ex(i18n("Não foi possível abrir esta parte"), 4000, "aj_triangle-alert", PLR_TOM_FALHA);
    return 1;
  }
  parteSalto = -1;
  player_inicio_motivo(PM_PESSOA);
  parteTrocarPara(sl, alvo, k, u, parteSaltoPos);
  return 1;
}
// Abre o arquivo `k` da lista que esta tocando, como a escolha em "Arquivos
// desta fonte" (a fileira do fim de um especial).
static void abrirArquivoDaLista(int k) {
  static PartesLista copia;
  if (!partes_lista_copiar(&copia, &parteArqLista) || k < 0 || k >= copia.n) return;
  FolhaIdent agora;
  printf("[partes] file %d of %d picked in the end-of-file bar\n", k + 1, copia.n);
  fflush(stdout);
  folhaIdentAgora(&agora);   // a sessao que toca (player aberto)
  abrirParte(stream_atual(), &copia, k, &agora);
}
// FIM DE UM ESPECIAL / OVA / EXTRA aberto pela lista (sem sessao de partes):
// nos creditos (ou 30 s antes do fim), a fileira dos outros arquivos da fonte.
// Sem contagem e sem tocar sozinho (dono, 23/10).
static void vigiarFimDoArquivo(void) {
  double d = video_duracao(), pos = video_pos(), ini;
  int resp;
  if (parteArqK < 0 || parteArqK >= parteArqLista.n || parteArqLista.n < 2 ||
      parteArqLista.arq[parteArqK].tipo == PARTE_EP) return;
  resp = partescartao_pedido();
  if (resp >= 0 && resp < parteArqLista.n && resp != parteArqK) { abrirArquivoDaLista(resp); return; }
  if (parteFase != PF_TOCANDO || !video_pronto() || !(d > 60.0)) return;
  ini = video_creditos();
  if (ini <= 1.0) ini = intro_creditos_seg();
  if (!(ini > d * 0.5) || ini >= d - 2.0 || d - ini > 900.0) ini = d - 30.0;
  if (pos < ini - 5.0) {
    if (partescartao_modo_arquivos()) partescartao_fechar();
    parteFimArqFeito = 0;
    return;
  }
  if (!parteFimArqFeito && pos >= ini) {
    parteFimArqFeito = 1;
    partescartao_arquivos(&parteArqLista, parteArqK);
    printf("[partes] end of file %d of %d: showing the source's other files\n", parteArqK + 1, parteArqLista.n);
    fflush(stdout);
  }
}
static void vigiarPartes(void) {
  char alvo[64];
  static char url[NV_MEDIA_URL_MAX];
  static PartesLista l;   // ~13 KB: fora da pilha, como as listas de partes.c
  int r;
  if (parteFase == PF_NADA) {
    // Sessao sem player (saiu) ou de outro alvo (outro titulo/episodio).
    if (partes_sessao_lista()) {
      if (!player_aberto()) { if (!player_quer_sair()) partes_sessao_parar("player closed"); }
      else { alvoPlayer(alvo, sizeof alvo); if (!partes_sessao_de(alvo)) partes_sessao_parar("another title"); }
    }
    if (!partes_disponivel() || !player_aberto() || player_quer_sair() || player_id_canal()[0]) {
      parteAutoEsperando = 0;
      return;
    }
    { const Stream *fs = stream_atual() >= 0 ? stream_item(stream_atual()) : NULL;
      const CatItem *ci = cat_item(player_indice());
      int et = 0, ee = 0;
      player_episodio_atual(&et, &ee);
      if (!parteAutoEsperando && fs && ci && !strcmp(ci->tipo, "movie") && !(et > 0 && ee > 0) && player_parece_parte() && video_pronto() && !video_falhou() &&
          video_duracao() >= 600.0 &&
          video_url_atual()[0] && strcmp(parteAutoUrl, video_url_atual()) &&
          (!strncmp(fs->url, "http", 4) || fs->infoHash[0]) && debrid_tb_disponivel() > 0) {
        snprintf(parteAutoUrl, sizeof parteAutoUrl, "%s", video_url_atual());
        parteAutoEsperando = 1;
        printf("[partes] the playing file is much shorter than the title: asking TorBox for the other parts\n");
        fflush(stdout);
        { const CatItem *ci = cat_item(player_indice());
          partes_pedir(fs, ci ? ci->titulo : ""); }
      }
      if (parteAutoEsperando) {
        int e = partes_resultado_de(fs, &l);
        if (e == PARTES_BUSCANDO || e == PARTES_ADICIONANDO) return;
        parteAutoEsperando = 0;
        // So com o arquivo que toca achado de verdade (nunca a "melhor copia").
        if (e != PARTES_PRONTO || !fs || strcmp(parteAutoUrl, video_url_atual()) || video_falhou() ||
            l.atual < 0 || l.arq[l.atual].extra || partes_principais(&l) < 2 || !strcmp(l.como, "best match")) return;
        alvoPlayer(alvo, sizeof alvo);
        partes_sessao_iniciar(alvo, &l, l.atual);
        if (!partes_sessao_de(alvo)) return;
        player_confirmar_partes();
        if (!partes_lista_copiar(&parteArqLista, &l)) { parteFalhou("file list allocation failed"); return; }
        parteArqK = l.atual; parteMp4 = nomeMp4(l.arq[l.atual].nome);
        partes_arquivo_definir(alvo, l.usenet, l.item, l.arq[l.atual].id);
        snprintf(parteUrl, sizeof parteUrl, "%s", video_url_atual());
        parteFase = PF_TOCANDO; parteGuardouEm = 0; parteRenovou = 0;
        parteProx = -1; parteProxFase = 0; parteProxUrl[0] = 0;
        // Confirmed multipart identity has canceled the duration warning.
        if (!player_aviso_duracao_ativo()) {
          char t[128];
          snprintf(t, sizeof t, i18n("Esta fonte tem %d partes: elas tocam em sequência"), partes_principais(&l));
          player_toast_ex(t, 6000, "aj_film", PLR_TOM_INFO);
        }
      } }
    return;
  }
  // SAINDO: a saida do player ainda vai gravar o ponto da parte (partesVirt,
  // partes_arquivo_de). Parar a sessao aqui apagava os dois antes da hora
  // (log da TV, 23/10: "parts session off: player closed" ANTES do fechamento,
  // e a parte 1 de 4 fechou como um filme de 25 min "concluido"). So depois
  // que o player fechou.
  // A animacao de saida zera player_aberto() ANTES do fecharSessao (log da
  // TV, 23/10: "parts session off" antes do "[visto] encerramento", e a parte
  // 2 sem ponto nem Continuar). pediuSair so cai no fecharSessao.
  if (player_quer_sair()) return;
  if (!player_aberto() || player_id_canal()[0]) {
    partes_sessao_parar("player closed");
    parteZerar();
    return;
  }
  if (parteFase == PF_LINK || parteFase == PF_RETOMAR) {
    // A GERACAO E A IDENTIDADE DO PEDIDO VEM ANTES DE QUALQUER EFEITO: a
    // entrega, mas tambem a falha e o prazo de 30 s. Um pedido obsoleto (outra
    // folha aberta depois dele, mesmo da mesma obra e do mesmo T/E; ou a
    // sessao aberta agora e outra obra/episodio) cai calado: sem cartao de
    // erro, sem mudar o foco, sem apagar o ponto guardado e sem o recuo para
    // a escolha normal — o callback atrasado de A nao age sobre B.
    if (parteIdent.tem) {
      CatItem ab;
      int pt = 0, pe = 0, tem;
      // OUTRA FOLHA ABRIU depois do pedido (a mesma obra e o mesmo T/E nao
      // bastam): o link e da escolha anterior e cai.
      if (parteIdent.ger != folhaMarcas) {
        printf("[partes] link for %s/%s T%dE%d asked under sheet %u, sheet %u opened since; dropped\n",
               parteIdent.c.imdb, parteIdent.c.tipo, parteIdent.t, parteIdent.e, parteIdent.ger, folhaMarcas);
        fflush(stdout);
        partes_sessao_parar("stale file link (newer sheet)");
        parteZerar();
        return;
      }
      tem = player_ultimo_titulo(&ab, &pt, &pe);
      if (!tem || !reabertoCompativel(&ab, &parteIdent.c, parteIdent.t, parteIdent.e) ||
          (parteIdent.e > 0 && (pt != parteIdent.t || pe != parteIdent.e))) {
        printf("[partes] link for %s/%s T%dE%d with %s/%s T%dE%d open; dropped\n", parteIdent.c.imdb,
               parteIdent.c.tipo, parteIdent.t, parteIdent.e, tem ? ab.imdb : "?", tem ? ab.tipo : "?", pt, pe);
        fflush(stdout);
        partes_sessao_parar("stale file link");
        parteZerar();
        return;
      }
    }
    r = partes_link_estado(url, sizeof url, &l);
    if (r == 0) {
      if (SDL_GetTicks() - parteDesde > 30000u) {
        if (parteFase == PF_RETOMAR) parteRecuar("no link from TorBox in 30 s");
        else parteFalhou("no link from TorBox in 30 s");
      }
      return;
    }
    if (r != 1) {
      if (parteFase == PF_RETOMAR) parteRecuar("TorBox gave no link");
      else parteFalhou("TorBox gave no link");
      return;
    }
    if (parteFase == PF_RETOMAR) {
      int rt = 0, re = 0;
      const CatItem *ci = cat_item(player_indice());
      alvoPlayer(alvo, sizeof alvo);
      if (l.atual < 0) { parteRecuar("the saved file is gone"); return; }
      // Episodio: o arquivo toca sozinho, como na escolha (abrirParte).
      player_episodio_atual(&rt, &re);
      if (!(ci && !strcmp(ci->tipo, "series")) && !(rt > 0 && re > 0))
        partes_sessao_iniciar(alvo, &l, l.atual);
      if (!partes_lista_copiar(&parteArqLista, &l)) { parteRecuar("file list allocation failed"); return; }
      parteArqK = l.atual;
      parteMp4 = nomeMp4(l.arq[l.atual].nome);
    }
    parteTocar(url, partePos);
    { int k = partes_sessao_indice(); if (k >= 0) parteAviso(k); }
    return;
  }
  if (parteFase == PF_ABRINDO) {
    if (video_pronto() && video_pos() > 0.25 && !video_falhou()) {
      parteFase = PF_TOCANDO;
      printf("[partes] the file plays (%u ms)\n", (unsigned)(SDL_GetTicks() - parteDesde));
      if (parteSaltoDepois > 1.0) {
        printf("[partes] jumping to %.0f s in the part (opened from the start)\n", parteSaltoDepois);
        player_buscar_para(parteSaltoDepois);
      }
      parteSaltoDepois = -1;
      fflush(stdout);
      return;
    }
    // O falhou do video anterior fica ate o video novo abrir: so vale o deste link.
    if ((video_ativo() && video_falhou() && !strcmp(video_url_atual(), parteUrl)) || player_fonte_falhou())
      parteFalhou(video_erro_texto()[0] ? video_erro_texto() : "player error");
    else if (SDL_GetTicks() - parteDesde > 45000u)
      parteFalhou("no picture in 45 s");
    return;
  }
  // LINK DO CDN VENCIDO (pausa longa, ou horas de filme): o link do TorBox nao
  // se renova seguindo o mesmo endereco, como o do addon. Erro depois de ter
  // tocado = pede um link novo do MESMO arquivo e reabre no ponto. Duas vezes
  // por arquivo; depois, o cartao de erro de sempre.
  if (video_ativo() && video_falhou() && !strcmp(video_url_atual(), parteUrl) && parteArqK >= 0 &&
      parteArqK < parteArqLista.n) {
    if (parteRenovou >= 2) { parteFalhou(video_erro_texto()[0] ? video_erro_texto() : "player error"); return; }
    parteRenovou++;
    partePos = video_pos();
    printf("[partes] the player failed after playing (%s): asking TorBox for a fresh link, reopening at %.0f s\n",
           video_erro_texto()[0] ? video_erro_texto() : "player error", partePos);
    fflush(stdout);
    { int ren = parteRenovou; double pos = partePos;
      player_inicio_motivo(PM_REPETE);
      player_voltar_a_esperar();
      parteFase = PF_LINK; parteDesde = SDL_GetTicks();
      partePos = pos; parteRenovou = ren;
      parteIdent.ger = folhaMarcas;   // o link novo do MESMO arquivo, pedido agora
      partes_link_pedir(parteArqLista.usenet, parteArqLista.item, parteArqLista.arq[parteArqK].id, 0); }
    return;
  }
  // O player passou a tocar OUTRO link (o automatico pulou a fonte, outro
  // caminho reabriu): a sessao era daquele arquivo.
  if (video_url_atual()[0] && strcmp(video_url_atual(), parteUrl)) {
    partes_sessao_parar("the player plays another link");
    parteZerar();
    return;
  }
  alvoPlayer(alvo, sizeof alvo);
  // O ponto para o Retomar, a cada 60 s tocando, de QUALQUER arquivo aberto
  // pela lista (episodio solto tambem); a saida grava o ultimo.
  // START OVER: o MESMO guarda do progresso geral (player_guarda_arquivo, o
  // recomecoSegura da sessao, na posicao virtual do filme em partes). Antes do
  // ponto antigo o ponto do arquivo nao desce — senao o Retomar abriria o
  // arquivo no ponto baixo, por cima do progresso que o guarda protegeu.
  { PartesPonto pt;
    double pos = video_pos();
    if (video_pronto() && pos > 1 && SDL_GetTicks() - parteGuardouEm > 60000u &&
        partes_arquivo_de(alvo, &pt) && !player_guarda_arquivo()) {
      pt.pos = pos;
      partes_ponto_guardar(alvo, sessao_usuario(), perfis_ativo(), &pt);
      parteGuardouEm = SDL_GetTicks();
    } }
  // ESPECIAL / OVA ABERTO PELA LISTA (sem sessao de partes): no fim, a
  // fileira com os outros arquivos da fonte (partescartao.h), sem contagem.
  if (!partes_sessao_de(alvo)) { vigiarFimDoArquivo(); return; }
  {
    const PartesLista *sl = partes_sessao_lista();
    int k = partes_sessao_indice(), prox = partes_seguinte(sl, k);
    double d = video_duracao(), pos = video_pos();
    // BOTOES DO OSD (Parte anterior / Proxima parte) e saltos pela barra.
    { int pp = player_pediu_parte(), sk;
      double sp;
      if (pp < 0) { int ant = parteAnterior(sl, k); if (ant >= 0) parteSaltar(ant, -1, "previous part button"); }
      else if (pp > 0 && prox >= 0) parteSaltar(prox, -1, "next part button");
      if (player_pediu_salto_parte(&sk, &sp)) parteSaltar(sk, sp, "whole-movie bar"); }
    // A duracao real desta parte: a barra do filme inteiro troca a estimativa.
    if (parteFase == PF_TOCANDO && video_pronto() && d > 1.0) partes_duracao_real(k, d);
    if (parteSaltoVigiar(sl, alvo)) return;
    if (prox < 0) return;   // ultima parte: o fim e o do filme
    if (parteProx != prox) {
      parteProx = prox; parteProxFase = 0; parteProxUrl[0] = 0;
      parteContagemFeita = 0; partescartao_fechar();
    }
    // O LINK DA SEGUINTE sai logo que a parte toca (os botoes e a contagem nao
    // esperam rede); pronto ha mais de 20 min, sai de novo (o link do TorBox
    // vence): the Next part button and the credits countdown use it before
    // the last minute too.
    if (parteProxFase == 0 && parteFase == PF_TOCANDO && video_pronto() && pos > 3.0) {
      partes_link_pedir(sl->usenet, sl->item, sl->arq[prox].id, 0);
      parteProxFase = 1; parteProxDesde = SDL_GetTicks();
    }
    if (parteProxFase == 2 && SDL_GetTicks() - parteProxProntoEm > 20u * 60000u) {
      partes_link_pedir(sl->usenet, sl->item, sl->arq[prox].id, 0);
      parteProxFase = 1; parteProxDesde = SDL_GetTicks();
    }
    if (parteProxFase == 1 || parteProxFase == 4) {
      r = partes_link_estado(parteProxUrl, sizeof parteProxUrl, NULL);
      if (r == 1) { parteProxFase = 2; parteProxProntoEm = SDL_GetTicks(); }
      else if (r == -1 || r == -2) {
        if (parteProxFase == 4 && !parteForcarSegue(d, pos)) { parteFalhou("no link for the next part"); return; }
        parteProxFase = 3;
      }
    }
    // CONTAGEM NOS CREDITOS DA PARTE (capitulo do arquivo ou AniSkip; o
    // TheIntroDB descreve o filme inteiro, nao a parte). Sem marcador, nada:
    // a troca e no fim.
    { double cred = parteCreditos(d);
      int resp = partescartao_pedido();
      if (resp == PC_PEDIDO_AGORA) { parteForcar = 1; parteFimComo = "countdown"; }
      else if (resp == PC_PEDIDO_VENCEU) { parteForcar = 2; parteFimComo = "countdown"; }
      if (cred > 0 && pos < cred - 5.0) {
        // Voltou para antes dos creditos: a contagem pode voltar.
        if (partescartao_modo_contagem()) partescartao_fechar();
        parteContagemFeita = 0;
      } else if (ajustes_proximo_auto() && cred > 0 && !parteContagemFeita && !parteForcar && pos >= cred && pos < d - 3.0 &&
                 video_pronto() && !player_carregando()) {
        parteContagemFeita = 1;
        partescartao_contagem(partes_numero(sl, prox), partes_principais(sl), SDL_GetTicks(),
                              ajustes_proximo_contagem());
        printf("[partes] part %d credits at %.0f s of %.0f s: countdown to part %d\n",
               partes_numero(sl, k), cred, d, partes_numero(sl, prox));
        fflush(stdout);
      } }
    // Fim de verdade: o fluxo acabou PERTO do fim do arquivo. Um fim de fluxo
    // no meio e queda de rede, que a reconexao do video cuida.
    if (!parteForcar && !parteNoFim(d, pos)) return;
    // A troca disparada pela contagem (vencida sozinha) espera uma busca ou
    // reconexao assentar: no .tpk a posicao segurada pela reabertura e a de
    // antes do pedido, e trocar de arquivo no meio do seek perdia as duas
    // coisas. O "Assistir agora" da pessoa (parteForcar 1) troca na hora.
    if (parteForcar == 2 &&
        (player_buscando() || video_reconectando()
#ifdef NV_TPK
         || video_busca_em_voo()
#endif
        )) return;
    if (parteProxFase == 0 || parteProxFase == 3) {
      // Fim sem o link (fluxo curto, ou o pedido falhou): pede agora, uma vez.
      if (parteProxFase == 3) {
        printf("[partes] next part: the early link failed, asking again\n");
        fflush(stdout);
      }
      partes_link_pedir(sl->usenet, sl->item, sl->arq[prox].id, 0);
      parteProxFase = 4; parteProxDesde = SDL_GetTicks();
      return;
    }
    if (parteProxFase == 1 || parteProxFase == 4) {
      if (SDL_GetTicks() - parteProxDesde > 30000u) {
        parteProxFase = 0;
        if (!parteForcarSegue(d, pos)) parteFalhou("no link for the next part");
      }
      return;
    }
    // parteProxFase == 2: troca para a parte seguinte.
    printf("[partes] part %d ended (%s): playing part %d of %d\n", partes_numero(sl, k),
           parteFimComo, partes_numero(sl, prox), partes_principais(sl));
    fflush(stdout);
    { char u[NV_MEDIA_URL_MAX];
      snprintf(u, sizeof u, "%s", parteProxUrl);
      parteTrocarPara(sl, alvo, prox, u, -1); }
  }
}
// TORBOX / ALLDEBRID / REAL-DEBRID FILE THAT NEVER SHOWS A PICTURE (tbabrir.h, owner 25/11/2026, from
// subtitle-rewrite's burn-in start without the transcoding): a player error
// before the first frame, or the opening deadline, on a TorBox source. Once
// per file per playback the source is held ("opening source") while
// tbabrir.c removes the stuck item, adds the hash again and asks for a fresh
// link; that link reopens at the same point. Anything else (not TorBox, no
// hash and not in the account, TorBox refusing, 12 s without an answer) goes
// back to the usual path: the automatic's next source, or the error card of a
// manual pick.
#define TB_REC_PRAZO_MS 12000u
static void guardarPosicaoFonteFalha(void);
static void registrarFalhaVOD(int motivo) {
#ifdef NV_ANDROID
  player_fonte_largada();   // com a politica de falha ativa a fonte nao passa por stream_automatico_excluir
#endif
  // Vai tocar (4.2): o registro anonimo desta falha, antes de o pipeline parar.
  int dec = 0;
#ifdef NV_ANDROID
  if (motivo == 1) dec = video_erro_decoder_codigo();
#endif
  vtregenvio_falha(motivo, video_fonte_tocou(), dec, vtregTrocou());
  player_inicio_motivo((PlayMotivo)motivo);   // antes do erro: 4 nao soma como erro
  player_inicio_falha();
}
static struct {
  int fase, manual, servico, indice;
  unsigned pedido, lista;
  NvPerfilSessao perfil;
  Uint32 desde;
  double pos;
} tbRec;
static char tbTentados[8][700];
static int tbTentadosN, tbRecForcarMotivo;
static int tbRecuperarComecar(int manual, const char *porque) {
  int at = stream_atual();
  const Stream *s = at >= 0 ? stream_item(at) : NULL;
  char k[700];
  if (tbRec.fase || !s || video_fonte_tocou() || (tbRec.servico = tbabrir_servico(s)) < 0) return 0;
  tbabrir_chave(k, sizeof k, s->url, s->hashTorrent[0] ? s->hashTorrent : s->infoHash, s->arquivo, s->tamanhoBytes);
  if (!k[0]) return 0;
  for (int i = 0; i < tbTentadosN; i++) if (!strcmp(tbTentados[i], k)) return 0;
  snprintf(tbTentados[tbTentadosN % 8], sizeof tbTentados[0], "%s", k);
  if (tbTentadosN < 8) tbTentadosN++;
  tbRec.perfil = nv_perfil_sessao_ler();
  tbRec.indice = at; tbRec.lista = stream_lista_geracao();
  tbRec.pedido = atomic_load_explicit(&stalkerGeracao, memory_order_acquire);
  if (!tbabrir_recuperar(s, video_url_atual())) return 0;
  if (!manual && fonteCurtaOrigem >= 0) registrarFalhaVOD(2);
  printf("[tbabrir] source %d (\"%s\") showed no picture (%s): asking %s to recover the file, the source waits\n",
         at, s->rotulo, porque, debrid_servico_nome(tbRec.servico));
  fflush(stdout);
  guardarPosicaoFonteFalha();
  tbRec.fase = 1; tbRec.manual = manual; tbRec.desde = SDL_GetTicks();
  tbRec.pos = fonteFalhaPos > 1.0 ? fonteFalhaPos : -1.0;
  player_voltar_a_esperar();
  return 1;
}
static int recuperacaoVencida(void) {
  return !nv_perfil_fonte_atual(tbRec.perfil) || stream_atual() != tbRec.indice ||
         stream_lista_geracao() != tbRec.lista;
}
// Com o mesmo perfil, a troca curta ainda oferece a escolha manual.
static void encerrarRecuperacaoVencida(void) {
  if (fonteCurtaOrigem >= 0) recusarTrocaCurta();
  else encerrarPedidoVencido();
}
static void vigiarTbRecuperar(void) {
  char url[4096], motivo[160] = "";
  int r, manual;
  // Um link pode fechar e reabrir o player no mesmo quadro. O titulo novo
  // nao herda a URL recuperada nem a falha pendente do pedido anterior.
  if (!player_aberto() || ((tbRec.fase || tbRecForcarMotivo) &&
      tbRec.pedido != atomic_load_explicit(&stalkerGeracao, memory_order_acquire))) {
    if (tbRec.fase) tbabrir_cancelar();
    tbRec.fase = 0; tbTentadosN = 0; tbRecForcarMotivo = 0;
    return;
  }
  if (!tbRec.fase) return;
  if (player_quer_sair() || player_id_canal()[0]) { tbabrir_cancelar(); tbRec.fase = 0; return; }
  if (recuperacaoVencida()) {
    tbabrir_cancelar(); tbRec.fase = 0; tbTentadosN = 0;
    encerrarRecuperacaoVencida();
    return;
  }
  r = tbabrir_resultado(url, sizeof url, motivo, sizeof motivo);
  // 12 s (owner 25/11: the 30 s of burn-in was for TorBox's transcoder; a
  // direct file needs none). Delete + add + the 3.5 s look + one fresh list
  // read is ~6-8 s; an early lookup hit skips the first list read.
  if (r == 0 && SDL_GetTicks() - tbRec.desde < TB_REC_PRAZO_MS) return;
  if (r == 0 || r == -2) {
    tbabrir_cancelar();
    if (r == 0) snprintf(motivo, sizeof motivo, "no answer from %s in 12 s", debrid_servico_nome(tbRec.servico));
    else snprintf(motivo, sizeof motivo, "the request was lost");
    r = -1;
  }
  manual = tbRec.manual;
  tbRec.fase = 0;
  if (r == 1) {
    printf("[tbabrir] reopening the source on %s's fresh link%s\n", debrid_servico_nome(tbRec.servico),
           tbRec.pos > 1.0 ? " at the same point" : "");
    fflush(stdout);
    if (tbRec.pos > 1.0) player_definir_retomada_fonte(tbRec.pos);
    video_definir_cabecalhos("");   // the add-on's headers are not the debrid CDN's
    limparTrocaCurta();
    player_inicio_motivo(PM_REPETE);
    definirFonteVOD(url);
    if (manual) fonteManualDesde = inicioPrazoFonte();
    else fonteVODDesde = inicioPrazoFonte();
    return;
  }
  printf("[tbabrir] %s recovery gave up (%s): the usual source failure\n", debrid_servico_nome(tbRec.servico), motivo);
  fflush(stdout);
  if (manual) {
    marcarFonteMorta(stream_atual());
    player_erro_fonte_motivo(i18n("A fonte não respondeu a tempo."), NULL);
  } else tbRecForcarMotivo = fonteCurtaOrigem >= 0 ? 2 : 1;
}

// ESCOLHA MANUAL QUE NAO ABRE: prazo ate o primeiro quadro (fontevolta.h).
// Vence -> o erro de fonte do player, com "A fonte nao respondeu" e as saidas
// de sempre. O automatico ja tem o proprio prazo (tentarProximaFonteVOD).
#if defined(NV_ANDROID) && NV_QUALIDADE_ADAPTAVEL
// A troca de qualidade reabre a MESMA fonte no meio do filme: sem prazo novo, o
// antigo, contado do comeco, venceria no quadro seguinte e desfaria a troca.
static void renovarPrazoAdaptavel(void) {
  static unsigned vista;
  unsigned t = qa_trocas();
  if (t == vista) return;
  vista = t;
  if (!player_aberto() || player_id_canal()[0] || aguardandoFonte != 0) return;
  if (!fonteVODAutomatica) fonteManualDesde = inicioPrazoFonte();
  else if (fonteVODDesde) fonteVODDesde = inicioPrazoFonte();
}
// A versao menor nao abriu no prazo: se o original estava vivo, volta a ele.
static int menorNaoAbriu(void) { return qa_ativa() && qa_erro_menor(rede_saude_offline()); }
// Na rede fraca, outra fonte que caiba nela e guarde o 5.1. Serve a qualquer
// servico, tambem ao que nao converte (TorBox sem o plano Pro).
#define LEVE_ENTRE_MS 20000u   // so desce: nao ha vai e volta, e a rede pode cair mais
static Uint32 leveTrocou;
static int levePronta(int falha) {
  int teto, surround;
  if (!falha && leveTrocou && SDL_GetTicks() - leveTrocou < LEVE_ENTRE_MS) return 0;
  if (!fonteFalha && fonteVODTentativas >= VOD_FONTE_MAX_TENTATIVAS) return 0;
  if (!qa_fonte_leve(falha, &teto, &surround) || (falha && !surround)) return 0;
  if (!stream_tem_leve(fonteFalha, stream_lista_geracao(), stream_atual(), teto, surround)) return 0;
  printf("[qualidade] outra fonte: teto=%d kbps surround=%d falha=%d\n", teto, surround, falha);
  leveTrocou = SDL_GetTicks();
  return 1;
}
#else
static void renovarPrazoAdaptavel(void) {}
static int menorNaoAbriu(void) { return 0; }
#endif
static void vigiarAberturaManual(void) {
  FontevoltaSinais g;
  Uint32 desde;
  renovarPrazoAdaptavel();
  registrarFonteVODTocando();
  if (!fonteManualDesde || tbRec.fase) return;
#ifdef NV_TPK
  if (video_tpk_queimar_abrindo()) { fonteManualDesde = inicioPrazoFonte(); return; }
#endif
  if (!player_aberto() || player_quer_sair() || player_id_canal()[0] ||
      fonteVODAutomatica || aguardandoFonte != 0) {
    fonteManualDesde = 0; return;
  }
  // Progresso encerra a abertura mesmo sem duracao.
  if (fonteProvouTocar() || (!video_falhou() && video_pronto() && video_pos() > 0.25)) {
    fonteManualDesde = 0; return;
  }
  desde = SDL_GetTicks() - fonteManualDesde;
  memset(&g, 0, sizeof g);
  g.falhou = video_falhou() || player_fonte_falhou();
  g.pronto = video_pronto() && video_pos() > 0.25;
  g.carregando = player_carregando();
#ifdef NV_ANDROID
  g.quadro = video_quadro_visto();
#endif
  g.desdeMs = desde;
  // Erro do player no preparo (Media3 2004 etc., video_android.c): sem isto a
  // tela ficava em "Abrindo fonte" ate o prazo, ou para sempre.
  if (g.falhou) {
    fontesonda_recusa(video_url_atual(), video_erro_texto(), 0);
    fflush(stdout);
    sondarAposRecusa();
    if (tbRecuperarComecar(1, video_erro_texto()[0] ? video_erro_texto() : "player error")) return;
    fonteManualDesde = 0;
    marcarFonteMorta(stream_atual());
    if (!player_fonte_falhou()) player_erro_fonte();   // the cause comes from the player error
    return;
  }
  if (!fontevolta_abertura_vencida(&g, FONTE_MANUAL_PRAZO_MS) &&
      !(desde > FONTE_MANUAL_PRAZO_MS && !g.pronto)) return;
  if (menorNaoAbriu()) return;
  if (tbRecuperarComecar(1, "opening deadline")) return;
  printf("[fonte] escolha manual nao abriu em %u ms: erro de fonte\n", (unsigned)desde);
  fflush(stdout);
  fonteManualDesde = 0;
  marcarFonteMorta(stream_atual());
  player_erro_fonte_motivo(i18n("A fonte não respondeu a tempo."), NULL);
#ifdef NV_TPK
  erroPrazoEm = inicioPrazoFonte(); erroPrazoIdx = stream_atual(); erroPrazoBase = -1;
#endif
}
// PRAZO DE ABERTURA (#202, inicio.h): 15 s sem nenhum sinal de vida, 30 s com
// dado chegando — e o curto so quando a proxima candidata nao e pior que esta
// (nunca baixar a qualidade por pressa; sem proxima, 30 s).
static int aberturaVencida(Uint32 desde) {
  InicioAbertura g;
  int at;
  // Arquivo aberto pelas partes: o prazo e o delas (45 s, so erro, sem trocar
  // de fonte). Log da TV, 23/10: a parte 3 aberta no meio levou 20 s e o
  // prazo de 15 s do automatico trocou para outra fonte, desfazendo a sessao.
  if (parteFase != PF_NADA) return 0;
  if (!player_carregando() || desde <= INICIO_ABRE_SEM_SINAL_MS || video_fonte_tocou()) return 0;
  // O CAMINHO DO DV ABRINDO nao e fonte muda: o nosso demux abre o arquivo de
  // novo (22,8 s numa fonte lenta da C9, 08/10) e tem o recuo proprio (fonte
  // lenta ou que nao abre volta ao player da TV, video_dv_recuo_consumir).
  if (video_dv_ativo()) return 0;
  at = stream_atual();
  memset(&g, 0, sizeof g);
  g.desdeMs = desde;
  g.dadoChegando = video_pronto() || video_buffer_fim() > 0.5;
  const Stream *s = stream_item(at);
  g.pesado = s && (s->badges & (badges_bit("r-4k") | badges_bit("v-dv")));
#ifdef NV_ANDROID
  g.quadro = video_quadro_visto();
#endif
#if defined(NV_ANDROID) || defined(NV_TPK)
  // Trilhas do player ja provam resposta antes do primeiro quadro (DV na TCL).
  g.dadoChegando |= video_n_audio() > 0 || video_n_legenda() > 0;
#endif
  // Deixe a ponte entregar os dados iniciais antes de acionar o fallback.
  unsigned prazoSonda = (unsigned)stream_usenet_sonda_s(s) * 1000u;
  if (desde <= prazoSonda || g.quadro) return 0;
  if (desde <= INICIO_ABRE_COM_DADO_MS) {
    if ((fonteCurtaDesde && fonteCurtaDesde == fonteVODDesde &&
         fonteCurtaPedido == fontePedidoGeracao && fonteCurtaLista == stream_lista_geracao()) ||
        g.dadoChegando || g.pesado || fonteFalhaManual >= 0 ||
        (!fonteFalha && fonteVODTentativas >= VOD_FONTE_MAX_TENTATIVAS)) return 0;
    // Uma resposta positiva dispara a troca neste quadro. Memorize apenas
    // a negativa e invalide-a inclusive em listas novas de tamanho igual.
    static int ultima = -1, tentativas = -1, rotaAnterior;
    static unsigned pedido, revisao, listaAnterior;
    static Uint32 abertura;
    unsigned rev = stream_lista_revisao(), geracao = stream_lista_geracao();
    int rota = fonteFalha ? 1 + addons_busca_parcial() : 0;
    if (ultima == at && tentativas == fonteVODTentativas && pedido == fontePedidoGeracao &&
        listaAnterior == geracao && revisao == rev && abertura == fonteVODDesde && rotaAnterior == rota) return 0;
    g.proximaSemPerda = fonteFalha
        ? stream_falha_proxima_sem_perda(fonteFalha, fonteFalhaLista)
        : stream_proxima_sem_perda(at);
    if (!g.proximaSemPerda) {
      ultima = at; tentativas = fonteVODTentativas; pedido = fontePedidoGeracao;
      listaAnterior = geracao; revisao = rev; abertura = fonteVODDesde; rotaAnterior = rota;
      return 0;
    }
  }
  unsigned prazo = inicio_abre_prazo_ms(&g);
  if (prazo < prazoSonda) prazo = prazoSonda;
  if (desde <= prazo || !inicio_abre_vencida(&g)) return 0;
  printf("[fonte] sem sinal de abertura em %u ms (prazo %u ms%s)\n", (unsigned)desde,
         prazo, g.proximaSemPerda ? ", proxima nao e pior" : "");
  fflush(stdout);
  return 1;
}
// A EXPLICACAO DA ESPERA NA ILHA (#202, inicio.h). Por quadro enquanto o cartao
// "Abrindo fonte" esta de pe: o que a abertura esta esperando, em palavras, para
// a pessoa mudar "Espera pelos add-ons" / "Escolha da fonte" se quiser. So
// texto e a dica OK > Ajustes: nunca segura nem decide nada.
// (strcasestr e extensao GNU que a toolchain da webOS nao declara.)
static int contemSemCaixa(const char *h, const char *n) {
  size_t ln = strlen(n);
  for (; *h; h++) if (!strncasecmp(h, n, ln)) return 1;
  return 0;
}
static int fonteViaDebrid(const Stream *s) {
  char u[160];
  if (!s) return 0;
  if (s->infoHash[0]) return 1;
  snprintf(u, sizeof u, "%s", s->url);
  return contemSemCaixa(u, "debrid") || contemSemCaixa(u, "torbox") ||
         contemSemCaixa(u, "premiumize") || contemSemCaixa(u, "/resolve/");
}
static void atualizarMotivoInicio(void) {
  static int ultMotivo = -1;
  static char ultTxt[112];
  InicioSinais sn;
  AddonsInicioInfo ai;
  char txt[112];
  const Stream *st = NULL;
  int m;
  txt[0] = 0;
  if (!player_aberto() || player_id_canal()[0] || !player_carregando() || player_quer_sair() ||
      player_outro_corte_aberta()) {
    if (ultTxt[0]) { ultTxt[0] = 0; ultMotivo = -1; player_definir_motivo_inicio(""); }
    return;
  }
  // Esperando a internet: nem tentativa nem debrid explicam a espera.
  if (queda == QUEDA_SEM_INTERNET) {
    snprintf(ultTxt, sizeof ultTxt, "%s", i18n("Conexão caiu, reconectando…")); ultMotivo = -1;
    player_definir_motivo_inicio(ultTxt);
    return;
  }
  memset(&sn, 0, sizeof sn);
  memset(&ai, 0, sizeof ai);
  // Com a candidata ja aberta antes do veredito (antAberta) a espera e de ABRIR:
  // a conferencia corre por tras e nao e o que a pessoa esta esperando.
  sn.fase = aguardandoFonte == 1 ? INI_FASE_BUSCA
          : aguardandoFonte == 2 && antAberta < 0 ? INI_FASE_VERIFICA : INI_FASE_ABRE;
  sn.desdeMs = sn.fase == INI_FASE_ABRE && fonteVODDesde ? SDL_GetTicks() - fonteVODDesde
                                                          : player_aberto_ha_ms();
  sn.tentativa = fonteVODAutomatica ? fonteVODTentativas : 1;
  if (sn.fase == INI_FASE_BUSCA) {
    addons_inicio_info(&ai);
    sn.pendentes = ai.pendentes; sn.pendenteMudo = ai.pendenteMudo; sn.semResposta = ai.semResposta;
    sn.fontesChegaram = stream_n() > 0;
  } else if (sn.fase == INI_FASE_ABRE) {
    st = stream_item(stream_atual());
    sn.viaDebrid = fonteViaDebrid(st);
  }
  m = inicio_motivo(&sn);
  switch (m) {
    case INI_ESPERA_UM:
      snprintf(txt, sizeof txt, i18n("Esperando %s (lento)"), ai.pendente); break;
    case INI_ESPERA_MUDO:
      snprintf(txt, sizeof txt, i18n("%s não respondeu da última vez"), ai.pendente); break;
    case INI_ESPERA_VARIOS:
      snprintf(txt, sizeof txt, i18n("Esperando %d add-ons"), sn.pendentes); break;
    case INI_NAO_RESPONDEU:
      snprintf(txt, sizeof txt, i18n("%s não respondeu"), ai.semRespostaNome); break;
    case INI_VERIFICANDO:
      snprintf(txt, sizeof txt, "%s", i18n("Verificando a fonte…")); break;
    case INI_FALLBACK:
      snprintf(txt, sizeof txt, "%s", fonteLeve ? i18n("Rede lenta. Qualidade reduzida") : i18n("Fonte falhou, tentando a próxima")); break;
    case INI_ABRINDO_DEBRID: {
      char q[16];
      if (st && st->altura >= 2160) snprintf(q, sizeof q, "4K");
      else if (st && st->altura > 0) snprintf(q, sizeof q, "%dp", st->altura);
      else q[0] = 0;
      if (q[0]) snprintf(txt, sizeof txt, i18n("Abrindo %s pelo debrid…"), q);
      else snprintf(txt, sizeof txt, "%s", i18n("Abrindo pelo debrid…"));
      break; }
    default: break;
  }
  player_definir_motivo_inicio(txt);
  // O que a ilha disse vai para o log uma vez por mudanca: e como se prova, num
  // registro, o que a pessoa viu esperando.
  if (m != ultMotivo || strcmp(txt, ultTxt)) {
    ultMotivo = m;
    snprintf(ultTxt, sizeof ultTxt, "%s", txt);
    if (txt[0]) { printf("[fonte] ilha: %s (%u ms)\n", txt, (unsigned)sn.desdeMs); fflush(stdout); }
  }
}
// A FONTE DO AUTOMATICO TOCOU: vira a preferencia do titulo quando nao ha
// escolha a mao em vigor (fontepref.h, a memoria do automatico). So depois de
// o video estar pronto e andando — uma fonte que foi escolhida e falhou na
// conferencia, ou que o player nao abriu, nunca chega aqui. Serie apenas
// (filme: "Reusar o ultimo link"). Uma vez por fonte/lista.
static void lembrarAutomatica(void) {
  static int ultAtual = -1;
  static unsigned ultGer;
  int t = 0, e = 0, at;
  if (!fonteVODAutomatica || player_id_canal()[0] || !player_aberto() || player_quer_sair() ||
      aguardandoFonte != 0 || !video_pronto() || video_pos() < 3.0 ||
      video_falhou() || player_fonte_falhou()) return;
  at = stream_atual();
  if (at < 0 || (at == ultAtual && stream_lista_geracao() == ultGer)) return;
  player_episodio_atual(&t, &e);
  if (t < 0 || e <= 0) return;
  ultAtual = at; ultGer = stream_lista_geracao();
  { char base[24];
    idBaseDoTitulo(base, sizeof base);
    if (base[0]) fontepref_auto_guardar(base, stream_item(at)); }
}
// O BINGEGROUP DA FONTE QUE TOCA, para a faixa de audio exata (audiomemoria.h):
// copiado aqui, no fio do app, a cada troca de fonte ou de lista. A escolha do
// audio no Android roda no fio do Kotlin e nao pode ler a lista de fontes.
static void bingeDaFonteAtual(void) {
  int at = stream_atual();
  const Stream *s = at >= 0 ? stream_item(at) : NULL;
  if (!s && voltaFonte.url[0]) s = &voltaFonte;
  audioesc_fonte_binge(s ? s->bingeGroup : "");
}

// A FONTE QUE ESTA TOCANDO, para o Next (fontepref.h, dono 16/10, como o
// Nuvio): qualquer fonte de episodio — do automatico, a mao, ou o link
// reusado — depois de pronta e andando 3 s. So na RAM.
static void lembrarTocando(void) {
  static const Stream *ultS;
  static unsigned ultGer;
  static char ultAlvo[64];
  char alvo[64], base[24];
  const Stream *s;
  int t = 0, e = 0;
  if (player_id_canal()[0] || !player_aberto() || player_quer_sair() || aguardandoFonte != 0 ||
      !video_pronto() || video_pos() < 3.0 || video_falhou() || player_fonte_falhou()) return;
  s = stream_item(stream_atual());
  if (!s && voltaFonte.url[0]) s = &voltaFonte;
  if (!s) return;
  alvoPlayer(alvo, sizeof alvo);
  if (s == ultS && stream_lista_geracao() == ultGer && !strcmp(alvo, ultAlvo)) return;
  player_episodio_atual(&t, &e);
  if (t < 0 || e <= 0) return;
  ultS = s; ultGer = stream_lista_geracao();
  snprintf(ultAlvo, sizeof ultAlvo, "%s", alvo);
  idBaseDoTitulo(base, sizeof base);
  if (base[0]) fontepref_tocando(base, s);
}
static void guardarPosicaoFonteFalha(void) {
  // Keep the last valid position for both manual and automatic VOD. A
  // reopening backend may temporarily report zero, so skip recovery frames.
  // While a lighter source is being checked the current one keeps playing.
  if (player_aberto() && !player_quer_sair() && !player_id_canal()[0] &&
      (aguardandoFonte == 0 || (fonteCurtaMantida && leveNoPedido())) && video_pronto() && !video_reconectando() &&
      !video_falhou() && !player_fonte_falhou()) {
    double pos = posicaoRecuperacaoVOD(video_pos(), 0);
    if (pos >= 0.0 && isfinite(pos)) fonteFalhaPos = pos;
  }
}
// A INTERNET CAIU E O PLAYER DESISTIU DE RECONECTAR. A fonte nao tem culpa:
// trocar, marcar como morta ou buscar outra so gastaria as alternativas, que
// tambem nao abrem. Um filme que ja tinha tocado espera a internet e reabre a
// MESMA fonte no mesmo ponto. 1 = segurando, os vigias de fonte nao decidem.
// Recusa do servidor (HTTP) e formato chegaram pela internet: seguem o de sempre.
// As partes de um filme tem recuperacao propria (vigiarPartes).
static void perguntarInternet(Uint32 agora);
static void notarVodTocou(void) {
  double p;
  if (vodTocou || !(player_aberto() || player_mini_ativo()) || player_id_canal()[0] || aguardandoFonte ||
      !video_pronto() || !video_tocando() || video_reconectando() || video_falhou()) return;
  p = video_pos();
  if (vodTocouPos >= 0.0 && p > vodTocouPos && p - vodTocouPos <= 5.0) vodTocouSeg += p - vodTocouPos;
  vodTocouPos = p;
  if (vodTocouSeg >= 0.5) vodTocou = 1;
}
static int segurarQuedaInternet(void) {
  Uint32 agora = SDL_GetTicks();
  int causa;
  notarVodTocou();
  if (!(player_aberto() || (queda == QUEDA_SEM_INTERNET && player_mini_ativo())) ||
      player_quer_sair() || player_id_canal()[0] || aguardandoFonte ||
      parteFase != PF_NADA || tbRec.fase) { queda = QUEDA_NAO; return 0; }
  if (queda == QUEDA_SEM_INTERNET) {
    perguntarInternet(agora);
    if (rede_saude_offline()) return 1;
    printf("[fonte] internet de volta em %u ms: reabrindo a mesma fonte em %.0f s\n",
           (unsigned)(agora - quedaDesde), quedaPos);
    fflush(stdout);
    queda = QUEDA_NAO;
    if (quedaPos >= 0.0) { fonteFalhaPos = quedaPos; player_definir_retomada_fonte(quedaPos); }
    player_inicio_motivo(PM_INTERNET);
    player_definir_fonte(quedaUrl);
    // Prazo de abertura inteiro, com quem ja cuidava desta fonte.
    if (fonteVODAutomatica) fonteVODDesde = inicioPrazoFonte();
    else if (guardadaTocando) {
      voltaAtiva = 1; voltaDesde = inicioPrazoFonte();
      fontevolta_conferir_fonte(&voltaFonte);
    } else fonteManualDesde = inicioPrazoFonte();
    return 1;
  }
  if (quedaPausada && video_pronto() && !player_carregando()) { quedaPausada = 0; player_pausar(1); }
  // Enquanto o player tenta sozinho a pergunta ja corre: ao desistir, ha resposta.
  if (video_reconectando()) {
    if (vodTocou) perguntarInternet(agora);
    queda = QUEDA_NAO;
    return 0;
  }
  if (!video_falhou() || player_fonte_falhou()) { queda = QUEDA_NAO; return 0; }
  if (queda == QUEDA_DA_FONTE) return 0;
  causa = fontesonda_causa(video_erro_texto(), NULL);
  if (!vodTocou || causa == FS_CAUSA_HTTP || causa == FS_CAUSA_FORMATO) {
    queda = QUEDA_DA_FONTE; return 0;
  }
  if (queda == QUEDA_NAO) { queda = QUEDA_PERGUNTANDO; quedaDesde = agora; quedaRespostas = redesonda_respostas(); }
  perguntarInternet(agora);
  if (!rede_saude_offline()) {
    // Um endereco que respondeu DEPOIS da queda prova que ha internet.
    if (redesonda_respostas() != quedaRespostas ||
        agora - quedaDesde >= QUEDA_VEREDITO_MS) { queda = QUEDA_DA_FONTE; return 0; }
    return 1;
  }
  { const char *url = player_fonte_url();
    if (!url || !*url || strlen(url) >= sizeof quedaUrl) { queda = QUEDA_DA_FONTE; return 0; }
    snprintf(quedaUrl, sizeof quedaUrl, "%s", url); }
  quedaPos = posicaoRecuperacaoVOD(video_pos(), 1);
  if (!isfinite(quedaPos)) quedaPos = fonteFalhaPos;
  queda = QUEDA_SEM_INTERNET;
  quedaPausada |= player_pausa_pessoa() && !juntos_no_player();   // na sala quem pausa e ela
  printf("[fonte] sem internet em %.0f s: a mesma fonte espera a volta\n", quedaPos);
  fflush(stdout);
  if (quedaPos >= 0.0) player_definir_retomada_fonte(quedaPos);
  if (!esperarRecuperacaoVOD())
    player_toast_ex(i18n("Conexão caiu, reconectando…"), 3000, "aj_wifi-off", PLR_TOM_LIMITE);
  return 1;
}
// One fresh addon query per interrupted VOD; silent workers have a deadline.
static void renovarVodInterrompido(void) {
  if (vodRenovandoDesde) {
    if ((Sint32)(SDL_GetTicks() - vodRenovandoDesde) >= 30000) {
      novaGeracaoFonte(); limparFontePendente();
      vodRenovandoDesde = 0; aguardandoFonte = 0;
      player_erro_fonte_motivo(i18n("A fonte não respondeu a tempo."), NULL);
    }
    return;
  }
  if (vodRenovou && video_pronto() && !video_falhou() &&
      video_pos() >= vodRenovarPos + 10.0) vodRenovou = 0;
  if (vodRenovou || fonteFalhaPos <= 0.0 || !video_falhou() ||
      !player_aberto() || player_quer_sair() || player_id_canal()[0] ||
      aguardandoFonte || player_fonte_falhou()) return;
  int causa = fontesonda_causa(video_erro_texto(), NULL);
  if (causa != FS_CAUSA_REDE && causa != FS_CAUSA_HTTP) return;
  char alvo[64]; alvoPlayer(alvo, sizeof alvo);
  fonteDepoisDe = stream_atual();
  if (fonteDepoisDe < 0 || !alvo[0] ||
      partes_sessao_lista() || parteFase != PF_NADA) return;
  double pos = -1.0;
#ifdef NV_ANDROID
  // Android retains the exact failure point through failed reopens.
  pos = video_pos();
#endif
  vodRenovou = 1; vodRenovarPos = posicaoRecuperacaoVOD(pos, 1);
  unsigned geracao = novaGeracaoFonte();
  vodRenovandoDesde = inicioPrazoFonte();
  aguardandoFonte = 2; fontePedidoGeracao = geracao; fonteEscolhida = -2;
  limparFontePendente();
  if (!esperarRecuperacaoVOD())
    player_toast_ex(i18n("Conexão caiu, reconectando…"), 3000, "aj_wifi-off", PLR_TOM_LIMITE);
  if (pedirFonteJob(FJOB_RENOVAR_VOD, geracao, alvo, 0) < 0) {
    vodRenovandoDesde = 0; aguardandoFonte = 0;
    player_erro_fonte();
  }
}
static void recarregarFonteVOD(void) {
  uint64_t sessaoPerfil = nv_perfil_sessao_ler();
  if (!player_aberto() || player_quer_sair() || player_id_canal()[0] ||
      aguardandoFonte != 0 || !nv_perfil_fonte_atual(sessaoPerfil)) return;
  // Reabrir o pipeline pode chamar firmware; nao segurar a trava do perfil.
  // player_recarregar_vod faz a recarga E o rearm do farol: a reabertura da
  // fonte corrente grava FE_ABRIR e espera o FE_PRONTO da carga nova.
  int aceita = player_recarregar_vod();
  if (!nv_perfil_fonte_atual(sessaoPerfil)) return;
  if (!aceita) { player_toast_ex(i18n("Não deu para recarregar a fonte"), 3500, "aj_triangle-alert", PLR_TOM_FALHA); return; }
  // A mesma fonte ganha prazo para reabrir, sem recomecar seu orcamento,
  // refazer a escolha ou marcar o episodio como concluido.
  Uint32 agora = inicioPrazoFonte();
  if (fonteVODAutomatica) fonteVODDesde = agora;
  else fonteManualDesde = agora;
}
// Release rendering caches without cancelling the active subtitle reader:
// its bounded window must keep following playback after memory pressure.
static void aliviarMemoria(void) {
  tex_aliviar();
  txt_aliviar();
  assrender_aliviar();
  memlog_devolver();
}
static void abrirFonteManualDireta(const Stream *s) {
  novaGeracaoFonte(); limparFontePendente();
  aguardandoFonte = 0; preparoEspera = 0;
  limparFonteVOD();
  video_definir_dv(s->dolbyVision);
  video_definir_cabecalhos(s->cabecalhos);
  video_definir_mp4(stream_e_mp4(s));
  if (player_id_canal()[0]) {
    static char viaProxy[NV_MEDIA_URL_MAX + 128];
    definirFonteVOD(urlCanal(s, viaProxy, sizeof viaProxy));
  } else definirFonteVOD(s->url);
  // Failover tambem protege a escolha a dedo: se esta URL direta nao abrir,
  // a politica segue para a proxima candidata da lista (#784).
  if (!armarPoliticaFonteAberta(stream_atual(), 1, s->url)) {
    fonteVODAutomatica = 0;
    fonteVODDesde = 0;
  }
  fonteManualDesde = inicioPrazoFonte();
}
static int iniciarPreparoVOD(int atual, const char *erro) {
  int http;
  if (atual < 0 || atual == fonteFalhaManual || vodPreparo != PREPARO_LIVRE ||
      fonteVODRetentou || video_fonte_tocou()) return 0;
#ifdef NV_ANDROID
  if (video_quadro_visto()) return 0;
#endif
  // No webOS, por exemplo, 40403 significa HTTP 403.
  if (fontesonda_causa(erro, &http) != FS_CAUSA_HTTP || http != 404) return 0;
  const Stream *s = stream_item(atual);
  if (!s || !s->url[0] || !(s->debridServico > 0 || s->emCache || s->cacheNativo) ||
      tbabrir_servico(s) >= 0) return 0;
  vodPreparo = PREPARO_ESPERANDO;
  vodPreparoDesde = SDL_GetTicks();
  vodPreparoIndice = atual;
  vodPreparoLista = stream_lista_geracao();
  if (!esperarRecuperacaoVOD())
    player_toast_ex(i18n("O debrid ainda prepara o arquivo. Nova tentativa em segundos."), 5000, "aj_download", PLR_TOM_INFO);
  return 1;
}
static int aguardarPreparoVOD(void) {
  if (vodPreparo != PREPARO_ESPERANDO) return 0;
  Uint32 agora = SDL_GetTicks();
  if (agora - vodPreparoDesde < VOD_PREPARO_MS) return 1;
  vodPreparo = PREPARO_REABERTO;
  if (vodPreparoIndice != stream_atual() || vodPreparoLista != stream_lista_geracao()) return 0;
  const Stream *s = stream_item(vodPreparoIndice);
  if (!s || !s->url[0]) return 0;
  // A mesma candidata: definirFonteVOD zeraria o limite de uma tentativa.
  player_inicio_motivo(PM_REPETE);
  player_definir_fonte(s->url);
  fonteVODDesde = inicioPrazoFonte();
  return 1;
}
// Uma imagem ou um primeiro sinal de progresso da fonte atual vence a
// corrida com a reserva. Aplicam-se os mesmos sinais do prazo de abertura.
static int origemCurtaRespondeu(void) {
  if (leveNoPedido()) return 0;   // ela ja tocava: o motivo e a rede, nao a abertura
  if (video_fonte_tocou() || video_reconectando() || video_dv_ativo()) return 1;
  if (video_falhou() || player_fonte_falhou()) return 0;
  if (!player_carregando() || video_pronto() || video_buffer_fim() > 0.5) return 1;
#ifdef NV_ANDROID
  if (video_quadro_visto()) return 1;
#endif
#if defined(NV_ANDROID) || defined(NV_TPK)
  if (video_n_audio() > 0 || video_n_legenda() > 0) return 1;
#endif
  return 0;
}
// A UI lê o player. O worker recebe só o pedido de parar, sem tocar nos
// objetos de vídeo. Uma chamada que já entrou na rede pode terminar.
static void observarOrigemCurta(void) {
  if (!fonteCurtaMantida || !trocaCurtaPendente() || aguardandoFonte != 2 ||
      fonteEscolhida != -2 || (!origemCurtaMudou() && !origemCurtaRespondeu())) return;
  if (fioFonteVivo && fonteJob.geracao == fonteCurtaPedido && fonteJob.origemCurta >= 0) {
    atomic_store_explicit(&fonteJob.cancelarReserva, 1, memory_order_release);
  } else {
    if (fontePendenteGeracao == fonteCurtaPedido) limparFontePendente();
    recusarTrocaCurta();
  }
}
static int memoriaParaReabrir(void) {
  if (memlog_pode_reabrir(memlog_livre_mb, aliviarMemoria)) return 1;
  printf("[mem] fonte falhou com %ld MB livres: sem nova tentativa\n", memlog_livre_mb());
  fflush(stdout);
  encerrarPedidoVencido();
  return 0;
}
static void confirmarTrocaCurta(void) {
  if (aguardandoFonte != 2 || !trocaCurtaPendente() || fonteEscolhida == -2) return;
  if (fonteCurtaPedido != atomic_load_explicit(&stalkerGeracao, memory_order_acquire) ||
      !(player_aberto() || player_mini_ativo()) || player_quer_sair() ||
      !trocaCurtaValida(fonteEscolhida) ||
      (fonteCurtaMantida && ((fonteCurtaDesde != fonteVODDesde && !leveNoPedido()) || origemCurtaRespondeu()))) {
    // concluirProximaVOD já contou as verificações anteriores, não a final.
    if (!fonteFalha && fonteCurtaMantida && fonteEscolhida >= 0 && !origemCurtaMudou())
      fonteVODTentativas++;
    recusarTrocaCurta();
    return;
  }
  int falhou = fonteCurtaMantida && (video_falhou() || player_fonte_falhou());
  if (falhou && !memoriaParaReabrir()) return;
  // A sessão pode vencer durante a própria conferência da troca.
  if (!nv_perfil_fonte_atual(fonteCurtaPerfil)) {
    recusarTrocaCurta();
    return;
  }
  if (fonteFalha && !stream_falha_aplicar_sessao(fonteEscolhida, fonteCurtaLista, fonteCurtaServico,
                                                fonteCurtaUrl, fonteCurtaPerfil)) {
    recusarTrocaCurta();
    return;
  }
  if (fonteCurtaMantida) {
    registrarFalhaVOD(falhou ? 1 : leveNoPedido() ? 4 : 2);
    guardarPosicaoFonteFalha();
    if (fonteFalhaPos >= 0.0) player_definir_retomada_fonte(fonteFalhaPos);
    if (!fonteFalha) stream_automatico_excluir(fonteCurtaOrigem);
    juntos_preferir_reserva();
    int silenciosa = esperarRecuperacaoVOD();
    if (leveNoPedido()) avisarTrocaVOD(silenciosa);
  }
  limparTrocaCurta();
}
static void validarEntregaVOD(void) {
  if (aguardandoFonte != 2 || fonteEscolhida == -2 || !validarOrigemEntregaVOD()) return;
  confirmarTrocaCurta();
}

// Travada por muito tempo é falha real e desce de qualidade como as outras.
// O arquivo adiado também é saída: o filme já não anda. Sem nenhuma rota
// restante o filme fica como está, sem cartão de erro. A negativa vale por um segundo: a tela pergunta a cada quadro.
static int travadaTemProxima(void) {
  static Uint32 negou;
  static unsigned negouLista;
  Uint32 agora = SDL_GetTicks();
  if (!fonteFalha) return 1;
  if (negou && negouLista == fonteFalhaLista && agora - negou < 1000u) return 0;
  int tem = stream_falha_tem_saida(fonteFalha, fonteFalhaLista);
  negou = tem ? 0 : agora ? agora : 1;
  negouLista = fonteFalhaLista;
  return tem;
}
// Pergunta se ha internet. Alem dos dois enderecos publicos vai um add-on da
// pessoa. Quem respondeu fica; quem falhou da a vez ao seguinte. Revezar sempre
// faria um add-on fora do ar piscar "sem internet" e o prazo da troca nunca fechar.
static void perguntarInternet(Uint32 agora) {
  static unsigned vez;
  static Uint32 trocou;
  if (!trocou || agora - trocou >= REDESONDA_CADENCIA_MS) {
    char origem[160] = "";
    int n = addons_n();
    trocou = agora ? agora : 1;
    if (redesonda_extra_falhou()) vez++;
    for (int i = 0; i < n; i++, vez++)
      if (addons_ativo((int)(vez % (unsigned)n)) &&
          redesonda_origem(addons_base((int)(vez % (unsigned)n)), origem, sizeof origem)) break;
    redesonda_extra(origem);
  }
  redesonda_passo(agora);
}
// 1 = trocar, 0 = nada a fazer, -1 = o buffer ainda anda, espera por ele.
// Antes de a fonte abrir quem decide e aberturaVencida: Android e TPK contam o
// primeiro buffer como travada, e um 4K que leva 50 s para abrir seria
// descartado. Parado pela pessoa ou sem internet tambem nao e culpa da fonte.
// `livre` e o ultimo instante assim: o prazo inteiro recomeca dele, para a
// contagem velha nao trocar a fonte no quadro em que ela abre ou a rede volta.
static int travadaPedeTroca(void) {
  static Uint32 livre;
  Uint32 agora = SDL_GetTicks();
  unsigned ms = video_bufferando_ms();
  int abriu = video_fonte_tocou() || !player_carregando();
#ifdef NV_ANDROID
  abriu |= video_quadro_visto();
#endif
  int offline = rede_saude_offline(), semInternet = ms && offline;
  // O filme so fala com o host da fonte, que sozinho nao prova nada: pergunta
  // a outros dois. Sem internet continua perguntando, mesmo que o filme ja
  // tenha voltado a andar, para o sinal nao ficar velho.
  if (abriu && !player_pausa_pessoa() && (offline || ms >= REDESONDA_ESPERA_MS)) perguntarInternet(agora);
  if (!abriu || player_pausa_pessoa() || semInternet) {
    livre = agora ? agora : 1;
    return 0;
  }
  if (!ms) livre = 0;
  if (ms <= VOD_FONTE_BUFFER_MS || (livre && agora - livre <= VOD_FONTE_BUFFER_MS)) return 0;
#ifdef NV_ANDROID
  // Segura a troca so enquanto o fim do buffer ANDA (bufavanco.h), por fonte.
  // Para VOD no Android, a borda vem de VideoStats.bufferSeg.
  { static BufAvanco av; VideoStats vs;
    video_estatisticas(&vs);
    if (bufavanco_segura(&av, fonteVODDesde ? fonteVODDesde : voltaDesde, ms, agora,
                         bufavanco_borda(video_pos(), vs.bufferSeg))) return fonteFalha ? 0 : -1;
  }
#endif
  return travadaTemProxima();
}
// Espera longa pela busca: com um add-on so o detector nunca via dois hosts.
static void sondarEsperaFonte(void) {
  static Uint32 desde;
  Uint32 agora = SDL_GetTicks();
  if (aguardandoFonte != 1 || addons_estado() != ADD_BUSCANDO) desde = 0;
  else if (!desde) desde = agora ? agora : 1;
  else if (agora - desde >= REDESONDA_ESPERA_MS) perguntarInternet(agora);
}
// A fonte falhou, a troca automatica esta ligada e a fila so tem outro corte.
static int restaOutroCorte(void) {
  if (!fonteFalha && (!ajustes_fonte_repor() || fonteVODTentativas >= VOD_FONTE_MAX_TENTATIVAS)) return 0;
  return stream_resta_outro_corte(fonteFalha, stream_lista_geracao(), stream_atual());
}
// So ha outro corte na lista pela metade: o mesmo corte ainda pode chegar. A
// decisao seguinte (processada como a da lista parcial) escolhe ou pergunta.
static int esperarOutroCorte(void) {
  if (fonteFalha || fonteCurtaOrigem >= 0 || !ajustes_fonte_repor() || fonteVODTentativas >= VOD_FONTE_MAX_TENTATIVAS ||
      !stream_outro_corte_por_ora(stream_lista_geracao(), stream_atual())) return 0;
  int silenciosa = esperarRecuperacaoVOD();
  autoEsperaN = stream_n();
  fonteParcialOrigem = origemPedidoFonte();
  fonteParcial = 1;
  fonteVODDesde = 0;
  aguardandoFonte = 1;
  if (!silenciosa) player_toast_ex(i18n("Fonte falhou, tentando a próxima"), 3000, "aj_refresh-cw", PLR_TOM_LIMITE);
  return 1;
}
static void avisarOutroCorte(void) {
  player_toast_ex(i18n("Fonte falhou. Tentando outro corte"), 3000, "aj_refresh-cw", PLR_TOM_LIMITE);
}
// Antes de pedir a proxima. Com a pergunta ou o Manual pela frente nao ha troca
// a anunciar; em "Perguntar" a sala segue como sempre.
static void avisarTrocaVOD(int silenciosa) {
  if (fonteLeve) {
    player_toast_ex(i18n("Rede lenta. Qualidade reduzida"), 3500, "aj_refresh-cw", PLR_TOM_LIMITE);
    return;
  }
  int v = ajustes_outro_corte(), resta = restaOutroCorte();
  if (resta && v == OUTRO_CORTE_AUTOMATICO) avisarOutroCorte();
  else if (!silenciosa && (!resta || (v == OUTRO_CORTE_PERGUNTAR && juntos_no_player())))
    player_toast_ex(i18n("Fonte falhou, tentando a próxima"), 3000, "aj_refresh-cw", PLR_TOM_LIMITE);
}
static void registrarOutroCorte(const char *acao) {
  printf("[fonte] outro_corte acao=%s\n", acao);
  fflush(stdout);
}
static void folhaOutroCorte(void) {
  fonteVODAutomatica = 0;
  folhaParaTocar = 1;
  player_inicio_folha();
  stream_folha_aviso(i18n("Só restaram fontes de outro corte. Escolha uma."));
  if (!stream_folha_aberta()) { nomeParaFolha(); stream_folha_abrir(); }
}
// Cabe perguntar (ou abrir a folha) em vez do erro? Na sala, em partes e sem
// internet nunca. Chamar antes de stream_definir_atual(-1): o corte de
// referencia e o da fonte que falhou.
static int cabeOutroCorte(void) {
  return ajustes_outro_corte() != OUTRO_CORTE_AUTOMATICO && player_aberto() && !player_quer_sair() &&
         !player_id_canal()[0] && !juntos_no_player() && parteFase == PF_NADA && !partes_sessao_lista() &&
         !rede_saude_offline() && restaOutroCorte();
}
// 1 = resolvido, sem cartao de erro: o filme para no ponto e a pessoa decide.
static int resolverOutroCorte(int motivo) {
  if (player_outro_corte_aberta()) return 1;
  if (!cabeOutroCorte()) return 0;
  guardarPosicaoFonteFalha();
  if (fonteFalhaPos >= 0.0) player_definir_retomada_fonte(fonteFalhaPos);
  (void)esperarRecuperacaoVOD();
  limparTrocaCurta();
  aguardandoFonte = 0;
  fonteVODDesde = fonteManualDesde = 0;
  fonteEsgotadaMotivo = 0;
  outroCorteResolvido = 1;
  if (ajustes_outro_corte() == OUTRO_CORTE_MANUAL) { folhaOutroCorte(); return 1; }
  outroCorte.perfil = nv_perfil_sessao_ler();
  outroCorte.lista = stream_lista_geracao();
  outroCorte.motivo = motivo;
  if (!player_outro_corte_perguntar()) { folhaOutroCorte(); return 1; }
  registrarOutroCorte("perguntou");
  return 1;
}
static void atenderOutroCorte(void) {
  int r = player_outro_corte_resposta();
  if (!r || !player_aberto() || player_quer_sair()) return;
  registrarOutroCorte(r == PLR_OUTRO_CORTE_AUTOMATICO ? "automatico" : r == PLR_OUTRO_CORTE_MANUAL ? "manual" : "voltar");
  if (r != PLR_OUTRO_CORTE_VOLTAR)
    ajustes_definir_outro_corte(r == PLR_OUTRO_CORTE_AUTOMATICO ? OUTRO_CORTE_AUTOMATICO : OUTRO_CORTE_MANUAL);
  // Outro perfil ou outra lista: o que se perguntou nao vale mais.
  if (!nv_perfil_fonte_atual(outroCorte.perfil) || outroCorte.lista != stream_lista_geracao()) {
    fonteVODAutomatica = 0;
    folhaParaTocar = 1;
    if (!stream_folha_aberta()) { nomeParaFolha(); stream_folha_abrir(); }
    stream_folha_contexto(player_linha_episodio());
    return;
  }
  if (r != PLR_OUTRO_CORTE_AUTOMATICO) { folhaOutroCorte(); return; }
  if (fonteFalhaPos >= 0.0) player_definir_retomada_fonte(fonteFalhaPos);
  fonteVODAutomatica = 1;
  if (!pedirProximaFonteVOD(stream_atual(), outroCorte.motivo)) return;
  avisarOutroCorte();
  player_definir_tentativa(fonteFalha ? fontefalha_tentativas(fonteFalha) + 1 : fonteVODTentativas + 1,
                           fonteFalha ? fontefalha_teto(fonteFalha) : VOD_FONTE_MAX_TENTATIVAS);
}
static void tentarProximaFonteVOD(void) {
  Uint32 desde;
  fonteLeveAgora = 0;
  int atual, travada, motivo = 0;
  renovarPrazoAdaptavel();
  if (!fonteVODAutomatica || player_id_canal()[0] || !player_aberto() ||
      player_quer_sair() || aguardandoFonte != 0 || !fonteVODDesde || tbRec.fase) return;
  // As partes cuidam do proprio arquivo (prazo, link novo, erro): trocar de
  // fonte aqui desfaria a sessao (log da TV, 23/10).
  if (parteFase != PF_NADA) return;
  // Warning clips already stopped their pipeline: never reconnect or retry
  // that provider. Preserve the not-cached card when no alternative remains.
  if (player_fonte_fora_cache()) {
    // Uma prévia sem alternativa liberada ainda não é uma fila esgotada.
    // O aviso permanece visível até a UI recolher as respostas restantes.
    if (fontefalha_lista_parcial(fonteFalha)) return;
    atual = stream_atual();
    const Stream *s = stream_item(atual);
    stream_automatico_excluir_aviso(atual);
    if (fonteFalha && s && s->debridServico > 0)
      fontefalha_provedor_recusado(fonteFalha, s->debridServico - 1);
    int tem = fonteFalha ? stream_falha_tem_saida(fonteFalha, fonteFalhaLista)
                        : fonteVODTentativas < VOD_FONTE_MAX_TENTATIVAS &&
                          (stream_proxima_vod(atual) >= 0 || restaOutroCorte());
    if (!tem && esperarOutroCorte()) return;
    if (!tem) { fonteVODAutomatica = 0; return; }
    player_inicio_motivo(PM_FALHA);
    player_voltar_a_esperar();
    player_toast_ex(i18n("Fora do cache: o debrid está baixando. Volte em alguns minutos."), 7000, "aj_download", PLR_TOM_LIMITE);
    (void)pedirProximaFonteVOD(atual, 0);
    return;
  }
  // Rede caiu com o video andando: a mesma fonte esta sendo recarregada
  // (video_reconexao.h). So vira troca de fonte quando ela desistir (falhou).
  if (video_reconectando()) return;
  desde = SDL_GetTicks() - fonteVODDesde;
  if (aguardarPreparoVOD()) return;
  const char *err = video_erro_texto();
  int limitada = xtream_url_limitada(video_url_atual());
  if (limitada && err &&
      (strstr(err, "403") || strstr(err, "458") || strstr(err, "509"))) {
    fonteVODAutomatica = 0;
    player_erro_fonte();
    video_parar();
    return;
  }
  if (video_falhou() || player_fonte_falhou()) {
    fontesonda_recusa(video_url_atual(), err, 0);
    motivo = 1; sondarAposRecusa();
  }
  // Reloading a source that already played (Dolby Vision path handing back
  // to the TV player, track switch) is not a source that never opened: on
  // the C9 the 30 s deadline, counted from the first open, swapped a playing
  // film to another source and lost the position.
  // A conta de conexão única só pode iniciar a reserva depois da parada
  // da origem. O prazo comum e os erros reais continuam ativos.
  else if ((!limitada || desde > INICIO_ABRE_COM_DADO_MS) && aberturaVencida(desde)) {
    if (menorNaoAbriu()) return;
    motivo = 2;
  }
  else if ((travada = travadaPedeTroca()) > 0) motivo = 3;
  else if (travada < 0) return;
#ifdef NV_ANDROID
  // Playback StreamFit: this source cannot keep up while playing (slow
  // download vs declared bitrate, or rebuffers). Same path as the stall, but
  // only with a next candidate that keeps the quality: a slow film keeps
  // playing, never an error. If that candidate then fails its check, this
  // source is already closed and the usual order applies, lower quality last.
  else if (video_rede_lenta() &&
           (fonteFalha ? stream_falha_proxima_mesma(fonteFalha, fonteFalhaLista)
                       : fonteVODTentativas < VOD_FONTE_MAX_TENTATIVAS &&
                         stream_proxima_mesma(stream_atual()))) motivo = 4;
#if NV_QUALIDADE_ADAPTAVEL
  // Sem versao menor que sirva, a preventiva pede outra fonte antes de travar.
  else if (qa_quer_fonte_leve() && levePronta(0)) { motivo = 4; fonteLeveAgora = 1; }
#endif
#endif
  // The TorBox recovery gave up (vigiarTbRecuperar): the failure it held.
  int aposRecuperacao = tbRecForcarMotivo;
  if (aposRecuperacao) { motivo = aposRecuperacao; tbRecForcarMotivo = 0; }
  if (!motivo) return;
  atual = stream_atual();
#if defined(NV_ANDROID) && NV_QUALIDADE_ADAPTAVEL
  // Prototipo (qualadapt.h), caso (a): onde a regra de hoje ja pode baixar a
  // qualidade, uma versao menor do MESMO arquivo vem antes de outra fonte. So
  // com o filme aberto, sem erro de decoder e sem saida de mesma qualidade (a
  // mesma fonte que ainda nao foi retentada tambem e uma).
  // Rede lenta (4) nao e falha: o filme ainda anda. Vale a preventiva, que nao
  // perde o 5.1; se ela nao serve, a outra fonte da mesma qualidade.
  if (motivo == 4 && !aposRecuperacao && !fonteLeveAgora) {
    if (qa_rede_lenta()) return;
    fonteLeveAgora = levePronta(0);
    // A que toca ja e a leve, escolhida porque a rede nao aguenta mais. A proxima
    // da ordem de sempre seria mais pesada (TCL, 02/01/2027: de 6,5 a 12 Mb/s).
    if (!fonteLeveAgora && fonteLeve) return;
  }
  if ((motivo == 1 || motivo == 3) && !aposRecuperacao && !video_erro_decoder_codigo() &&
      (video_fonte_tocou() || video_quadro_visto() || fonteVODRetentou)) {
    int mesma = fonteFalha ? stream_falha_proxima_mesma(fonteFalha, fonteFalhaLista)
              : (motivo == 1 && atual >= 0 && !fonteVODRetentou) ||
                (fonteVODTentativas < VOD_FONTE_MAX_TENTATIVAS && stream_proxima_mesma(atual));
    // Antes do estereo: a versao convertida perde o 5.1, outra fonte que cabe nao.
    if ((!mesma || fonteLeve) && levePronta(1)) fonteLeveAgora = 1;
    else if (qa_falha_real(motivo == 3 ? (int)video_bufferando_ms() : 0, mesma)) {
      player_fonte_largada();   // o original falhou de verdade: reabrir pede sonda
      return;
    }
  }
#endif
  if (aposRecuperacao && recuperacaoVencida()) {
    encerrarRecuperacaoVencida();
    return;
  }
#if defined(NV_ANDROID) && NV_QUALIDADE_ADAPTAVEL
  if (motivo == 4 && fonteLeveAgora && atual >= 0) {
    // A conferencia leva segundos. O filme gasta a reserva enquanto isso, e so
    // para quando a fonte leve ja respondeu. Sem nenhuma boa, continua como esta.
    limparTrocaCurta();
    fonteCurtaOrigem = atual;
    fonteCurtaLista = stream_lista_geracao();
    fonteCurtaPerfil = nv_perfil_sessao_ler();
    fonteCurtaMantida = 1;
    (void)pedirProximaFonteVOD(atual, motivo);
    return;
  }
#endif
  if (!aposRecuperacao) {
    limparTrocaCurta();
    if (motivo == 2 && desde <= INICIO_ABRE_COM_DADO_MS && atual >= 0) {
      fonteCurtaOrigem = atual;
      fonteCurtaLista = stream_lista_geracao();
      fonteCurtaPerfil = nv_perfil_sessao_ler();
      if (tbRecuperarComecar(0, "opening deadline")) return;
      // Só antecipar a verificação. Enquanto ela roda a abertura atual
      // pode entregar a imagem. Não excluir a origem nem notificar falha.
      fonteCurtaMantida = 1;
      (void)pedirProximaFonteVOD(atual, motivo);
      return;
    }
    registrarFalhaVOD(motivo);
  }
  // #415 (LG G4, webOS 9): erro 600 com 4K tocando, 92 MB livres, e o app
  // reabria a fonte no mesmo instante — o webOS o fechou por memoria. Antes de
  // outro pipeline, solta o que der; ainda abaixo do piso, mostra o erro.
  if ((motivo == 1 || aposRecuperacao) && !memoriaParaReabrir()) return;

  // Uma recuperacao do mesmo arquivo pode durar mais 12 s. O pedido
  // original conserva sua lista e a restricao mesmo se cruzar os 30 s.
  if (!aposRecuperacao && (motivo == 1 || motivo == 2) &&
      tbRecuperarComecar(0, motivo == 2 ? "opening deadline" : video_erro_texto()[0] ? video_erro_texto() : "player error"))
    return;
  if (motivo == 1 && iniciarPreparoVOD(atual, err)) return;
  if (fonteFalha) {
#ifdef NV_ANDROID
    if (atual >= 0 && motivo == 1)
      stream_automatico_erro_decoder(atual, video_erro_decoder_codigo(), 0);
#endif
    // O backend pode zerar a posicao ao desistir de reconectar. A amostra do
    // ultimo quadro valido fica na sessao, antes de parar o pipeline.
    guardarPosicaoFonteFalha();
    if (fonteFalhaPos >= 0.0) player_definir_retomada_fonte(fonteFalhaPos);
    int silenciosa = esperarRecuperacaoVOD();
    if (pedirProximaFonteVOD(atual, motivo)) {
      avisarTrocaVOD(silenciosa);
      player_definir_tentativa(fontefalha_tentativas(fonteFalha) + 1, fontefalha_teto(fonteFalha));
      printf("[fonte] failover: fonte %d falhou (motivo=%d); verificando rota seguinte\n", atual, motivo);
    }
    return;
  }
  // A post-open player failure is not a dead URL. Retry this candidate once
  // without consuming another selection slot, then keep sibling links eligible.
  int abriu = video_fonte_tocou() || fonteVODRetentou;
#ifdef NV_ANDROID
  abriu |= video_quadro_visto();
#endif
  if (atual >= 0 && motivo == 1 && abriu && !fonteVODRetentou) {
    const Stream *s = stream_item(atual);
    if (s && s->url[0]) { retentarFonteTocada(s->url); return; }
  }
  guardarPosicaoFonteFalha();
  if (fonteFalhaPos >= 0.0) player_definir_retomada_fonte(fonteFalhaPos);
  if (atual >= 0) {
    if (abriu) stream_automatico_excluir(atual);
    else marcarFonteMorta(atual);
  }
  if (atual >= 0 && motivo == 1 && !abriu) {
#ifdef NV_ANDROID
    stream_automatico_erro_decoder(atual, video_erro_decoder_codigo(), 0);
#endif
    int k = stream_automatico_excluir_irmas(atual);
    if (k) printf("[fonte] automatico VOD pulou %d link(s) irmao(s) de %d\n", k, atual);
  }
  if (fonteVODTentativas >= VOD_FONTE_MAX_TENTATIVAS ||
      stream_proxima_vod(atual) < 0) {
    if (fonteCurtaOrigem >= 0) { recusarTrocaCurta(); return; }
    if (esperarOutroCorte()) return;
    outroCorteResolvido = 0;
    if (senseTentarAutoHeal(motivo) || outroCorteResolvido || resolverOutroCorte(motivo)) return;
    printf("[fonte] automatico VOD sem proxima candidata (motivo=%d, %d de %d)\n",
           motivo, fonteVODTentativas, VOD_FONTE_MAX_TENTATIVAS);
    fonteVODAutomatica = 0;
    // Stall / slow answer: point at the speed test before the user reports buffering.
    if (motivo == 2 || motivo == 3)
      player_erro_fonte_motivo(i18n(motivo == 2 ? "A fonte não respondeu a tempo." : "A fonte respondeu, mas não entregou dados suficientes."),
          i18n("Confira Ajustes > Esta TV > Teste de velocidade e veja se o arquivo é menor que o tamanho recomendado antes de relatar um problema de travamento."));
    else player_erro_fonte();
    folhaParaTocar = 1;
    player_inicio_folha();
    nomeParaFolha(); stream_folha_abrir();
    stream_folha_contexto(i18n("Abra Fontes para escolher outra opção ou recarregar."));
    return;
  }
  int silenciosa = esperarRecuperacaoVOD();
  if (!pedirProximaFonteVOD(atual, motivo)) return;
  avisarTrocaVOD(silenciosa);
  player_definir_tentativa(fonteVODTentativas + 1, VOD_FONTE_MAX_TENTATIVAS);
  printf("[fonte] automatico VOD descartou %d; verificando proxima (%d/%d)\n",
         atual, fonteVODTentativas + 1, VOD_FONTE_MAX_TENTATIVAS);
  marco("fonte VOD travou; tentando proxima");
}

// A FONTE GUARDADA (Continuar) toca sem indice na lista, entao o vigia acima nao
// a via: travada com internet boa, ela esperava para sempre. Aos mesmos 30 s ela
// vira a fonte automatica da lista e tentarProximaFonteVOD faz a troca, no mesmo
// ponto e na mesma ordem de qualidade. Sem outra fonte o filme fica como esta, e
// tambem com "Escolher a fonte ao reproduzir" ou com a troca desligada em Ajustes.
static void vigiarTravadaGuardada(void) {
  static Uint32 olhou, buscou;
  if (!guardadaTocando || fonteVODAutomatica || aguardandoFonte || player_id_canal()[0] ||
      !player_aberto() || player_quer_sair() || parteFase != PF_NADA || tbRec.fase ||
      video_reconectando() || video_falhou() || player_fonte_falhou() ||
      (ajustes_fonte_manual() && !guardadaAutomatica) ||
      (!fontefalha_ativa() && !ajustes_fonte_repor()) || travadaPedeTroca() <= 0) return;
  // Com a folha de Fontes aberta quem escolhe e a pessoa. Depois de
  // travadaPedeTroca, que segue medindo a internet enquanto isso.
  if (stream_folha_aberta()) return;
  Uint32 agora = SDL_GetTicks();
  if (olhou && agora - olhou < 1000u) return;
  olhou = agora ? agora : 1;
  char alvo[64];
  alvoPlayer(alvo, sizeof alvo);
  // Lista pela metade: a que travou pareceria sumida e poderia ser reescolhida.
  if (addons_estado() == ADD_BUSCANDO) return;
  if (!stream_lista_do_alvo(alvo)) {
    // A busca de fundo falhou: outra vez, sem parar o filme.
    if (!buscou || agora - buscou > 60000u) {
      buscou = agora ? agora : 1;
      renovarListaDoPlayer();
    }
    return;
  }
  int gemea, outra = stream_outra_vod(&voltaFonte, &gemea);
  guardarPosicaoFonteFalha();
  double pos = fonteFalhaPos;
  if (fontefalha_ativa()) {
    // A politica tem vetos e rotas proprios (outro debrid para o mesmo arquivo):
    // quem diz se ha para onde ir e a sessao dela, ja com a que travou contada.
    const Stream *s = stream_item(gemea);
    // Torrent resolvido pelo app nao tem URL na linha: a que toca e a dela.
    if (s && !s->url[0] && voltaFonte.debridServico > 0)
      (void)stream_falha_aplicar(gemea, stream_lista_geracao(), voltaFonte.debridServico - 1, voltaFonte.url);
    int armada = s ? armarPoliticaFonteAberta(gemea, 1, s->url) : iniciarPoliticaFonte(-1, 0);
    int saida = armada && stream_falha_tem_saida(fonteFalha, fonteFalhaLista);
    fonteFalhaPos = pos;
    if (!s || !saida) {
      fontefalha_sessao_liberar(fonteFalha); fonteFalha = NULL;
      fonteFalhaManual = -1; fonteVODAutomatica = 0;
      fonteVODTentativas = 0; fonteVODDesde = 0;
      player_definir_tentativa(0, 0);
      // Linha que a politica nao aceita segue a troca comum, se permitida.
      outra = s && !armada ? outra && ajustes_fonte_repor() : saida;
    }
  }
  if (!fonteFalha && !outra) return;
  if (gemea >= 0) {
    stream_definir_atual_automatico(gemea);
    if (!fonteFalha) fonteVODTentativas = 1;
    fonteVODAutomatica = 1;
    // O prazo de abertura e o veto do buffer seguem contando da abertura real.
    fonteVODDesde = voltaDesde ? voltaDesde : 1;
    voltaAtiva = guardadaTocando = 0;
    printf("[voltafonte] travada por mais de %u s: o vigia da lista assume\n", VOD_FONTE_BUFFER_MS / 1000u);
    fflush(stdout);
    fontevolta_esquecer_alvo(alvo, sessao_usuario(), perfis_ativo(), "travou");
    return;
  }
  fontevolta_esquecer_alvo(alvo, sessao_usuario(), perfis_ativo(), "travou");
  printf("[voltafonte] travada por mais de %u s e fora da lista: busca normal\n", VOD_FONTE_BUFFER_MS / 1000u);
  fflush(stdout);
  registrarFalhaVOD(3);
  if (fonteFalhaPos >= 0.0) player_definir_retomada_fonte(fonteFalhaPos);
  if (!esperarRecuperacaoVOD())
    player_toast_ex(i18n("Fonte falhou, tentando a próxima"), 3000, "aj_refresh-cw", PLR_TOM_LIMITE);
  limparFonteVOD();
  renovarListaDoPlayer();
  aguardandoFonte = 1;
}

static void atenderPedidoProximaFonte(void) {
  // Mesmo resolver/ranking da troca VOD. A trava de UMA vez mora no player;
  // sem candidata, conserva o video e o aviso (o OK abre a folha existente).
  if (!player_aberto() || player_quer_sair() || player_id_canal()[0] || aguardandoFonte != 0) return;
  int pedido = player_pediu_proxima_fonte();
  // O pulo AUTOMATICO obedece "Outra fonte se falhar" (Ajustes): esgotadas
  // as tentativas da reproducao, o que sobra e o aviso na tela — o OK do
  // usuario (pedido 1) continua abrindo a folha de fontes.
  // Outra obra no lugar do titulo e falha da fonte: uma qualidade menor do
  // titulo certo serve. Sem nenhuma, o aviso volta depois da contagem.
  if (pedido == 2 && fonteFalha) {
    // O arquivo e outra obra em qualquer debrid. A duracao do catalogo tambem
    // erra: sem outra rota a recusa cai e o filme segue; com ela o arquivo vira
    // o ultimo recurso e volta, uma vez, se todas as outras falharem.
    char id[NV_MEDIA_URL_MAX + 512];
    int atual = stream_atual();
    stream_falha_identidade(stream_item(atual), id, sizeof id);
    fontefalha_arquivo_recusado(fonteFalha, id, FONTEFALHA_RECUSADO);
    if (stream_falha_tem_proxima(fonteFalha, fonteFalhaLista)) {
      fontefalha_arquivo_recusado(fonteFalha, id, FONTEFALHA_ULTIMO_RECURSO);
      printf("[fonte] failover: fonte %d parece outra obra; verificando rota seguinte\n", atual);
      player_inicio_motivo(PM_FALHA);
      player_voltar_a_esperar();
      if (pedirProximaFonteVOD(atual, 0))
        player_definir_tentativa(fontefalha_tentativas(fonteFalha) + 1, fontefalha_teto(fonteFalha));
    } else {
      fontefalha_arquivo_recusado(fonteFalha, id, FONTEFALHA_ACEITO);
      player_duracao_sem_alternativa();
    }
    return;
  }
  if (pedido == 2 && fonteVODTentativas >= VOD_FONTE_MAX_TENTATIVAS) {
    player_duracao_sem_alternativa();
    return;
  }
  if (pedido && fonteFalha) {
    // O pedido explicito abre Fontes e nao gasta a politica de failover.
    nomeParaFolha(); stream_folha_abrir();
  } else if (pedido) {
    int atual = stream_atual();
    stream_automatico_recusar_arquivo(atual, 1);
    if (stream_proxima_vod(atual) >= 0) {
      printf("[fonte] duracao: descartou %d; tentando proxima (%s)\n",
             atual, pedido == 2 ? "automatico" : "OK");
      player_inicio_motivo(pedido == 2 ? PM_FALHA : PM_PESSOA);
      player_voltar_a_esperar();
      (void)pedirProximaFonteVOD(atual, 0);
    } else if (pedido == 1) {
      nomeParaFolha(); stream_folha_abrir();
    } else {
      stream_automatico_recusar_arquivo(atual, 0);
      player_duracao_sem_alternativa();
    }
  }
}

// TOCAR UM CANAL, direto — o "OK assiste" do guia e o zap do CH+/-.
//
// O guia entrega um CatItem pronto (id completo do addon, tipo "channel"):
// canal que ja passou pelo catalogo ganha o indice dele, os demais entram por
// cat_acrescentar — o player le tudo de cat_item. Reusa o mesmo encerramento
// do episodio seguinte: o fluxo antigo para antes de o novo pedir fonte, e
// aguardandoFonte=1 manda a escolha para stream_primeira_boa, como o
// Reproduzir do detalhe — sem folha de fontes no meio, que para um canal ao
// vivo so atrapalharia o zapear.
// ULTIMO CANAL (recall, M7): o canal que estava no ar antes do atual. Guardado
// em toda troca de canal; o "0" e o botao do OSD voltam a ele (e trocam de lugar).
static char ultCanalId[80], ultCanalNome[140], ultCanalBase[NV_ADDON_URL_MAX];
static char atualCanalBase[NV_ADDON_URL_MAX];
static void ultimoCanalDefinir(const char *id, const char *nome, const char *base) {
  snprintf(ultCanalId, sizeof ultCanalId, "%s", id);
  snprintf(ultCanalNome, sizeof ultCanalNome, "%s", nome);
  snprintf(ultCanalBase, sizeof ultCanalBase, "%s", base);
}
static void tocarCanal(const CatItem *it) {
  int ni;
  if (!appLiveTvPermitida()) {
    glem_aviso_curto(appLiveTvMotivo());
    return;
  }
  if (!it || !it->imdb[0] || !g5ui_check_channel(it)) return;
  if (player_aberto() && player_id_canal()[0] &&
      (strcmp(player_id_canal(), it->imdb) || strcmp(atualCanalBase, guia_canal_origem()))) {
    ultimoCanalDefinir(player_id_canal(), player_titulo_canal(), atualCanalBase);
  }
  snprintf(atualCanalBase, sizeof atualCanalBase, "%s", guia_canal_origem());
  ni = cat_indice_por_imdb(it->imdb);
  if (ni < 0) ni = cat_acrescentar(it);
  if (ni < 0) return;
  senseCancelarConserto();
  limparFonteVOD();
  if (player_aberto() || player_retido()) player_encerrar();
  diagnostico_cancelar_vazao();
  player_abrir(ni, NULL);
  // cat_acrescentar e cat_definir_tudo correm juntos: se uma republicacao
  // atravessou os dois, ni ja nao e o canal. A marca garante a sessao.
  player_marcar_canal(it);
  guia_marcar_origem_no_ar(it->imdb, atualCanalBase);
  novaGeracaoFonte();        // invalida qualquer resolver do canal anterior
  limparFontePendente();
  canalFonteIdx = -1;             // canal novo: watchdog arma de novo no fim da busca
  canalTentativas = canalPlanoN = canalPlanoIdx = canalMemorizado = 0;
  player_modo_canal_tentativa(-1);
  canalViaProxy = 0;
  stalkerTentativas = 0;          // canal novo: o teto de renovacao recomeca
  stalkerRenovando = 0;            // resposta de renovacao antiga sera descartada
  ilha_retirar(AVISO_PREVIA);
  // Canal de portal nao esta em addon nenhum: perguntar seria esperar o prazo
  // de todos eles para receber lista vazia, com a pessoa olhando "carregando".
  if (!stalker_e_id(it->imdb) && !xtream_e_id(it->imdb) && !guia_e_m3u(it->imdb) && !m3u_e_id(it->imdb) && strncmp(it->imdb, "g5live:", 7)) {
    // So o addon que publicou o canal responde por ele; ver alvoBase em
    // addons.c e o que o FrostView fora do ar custava.
    if(guia_tem_variantes(it->imdb)) {
      aguardandoFonte=2;fontePedidoGeracao=novaGeracaoFonte();fonteEscolhida=-2;
      if(pedirFonteJob(FJOB_VARIANTES,fontePedidoGeracao,it->imdb,0)<0)fonteEscolhida=-1;
      return;
    }
    addons_definir_origem(guia_canal_origem());
    addons_buscar(it->imdb, guia_canal_tipo());
    addons_definir_origem(NULL);
  }
  aguardandoFonte = 1;
  marco("guia: buscando fontes do canal");
  if (!canallista_aberta() && !player_mini_no_guia_ativo()) canallista_faixa();
}

// ---- MINHA NOITE (minhanoite.h) — "Ligou, tocou", pesquisa de mercado 4.1 ----
//
// O canal pessoal mora na ordem de zapping do guia, entre o ultimo e o
// primeiro canal de IPTV. A grade e a regra pura de minhanoite.c; aqui fica so
// a cola: juntar o que a pessoa tem em andamento, sintonizar pelo MESMO
// caminho de reproducao da pagina do titulo (fontes, legendas, trava, perfil
// infantil) e avisar o player que a sessao e passiva.
static int    mnArmado;            // a proxima abertura do player e do canal
static Uint32 mnArmadoEm;
static double mnFracao;
static char   mnTitulo[96];
static int    mnOferta, mnOfertaFoco;   // a folha do OK: 0 = ver do inicio, 1 = daqui
static Uint32 mnSintonizouEm;
static int    mnZapPedido;         // CH+/- apertado com a Minha noite no ar
static int    mnNoAr;              // quadro anterior: o player era da Minha noite
static int    mnAbriu;             // "Abrir tocando" ja teve a sua chance
static Uint32 mnAbrirDesde, mnAbrirUlt;
// TEMPO DE ZAP: do pedido ate a primeira imagem. Sai no log para medir o que
// a pesquisa pede ("zap rapido") antes de prometer qualquer numero.
static Uint32 zapT0;
static char   zapDe[80], zapPara[80];

// Conta e perfil escolhidos (ou o preview de interface, que nao tem conta).
static int mnAppPronto(void) {
#if defined(NV_LINUX_DESKTOP) || defined(NV_DESKTOP_RELEASE)
  if (uiPreview) return 1;   // uiPreview so existe no desktop
#endif
  return (login_concluido() || login_convidado_concluido() || sessao_convidado()) && perfilsel_concluido();
}

static void zapMarcar(const char *de, const char *para) {
  zapT0 = SDL_GetTicks();
  if (!zapT0) zapT0 = 1;
  snprintf(zapDe, sizeof zapDe, "%s", de && de[0] ? de : "-");
  snprintf(zapPara, sizeof zapPara, "%s", para && para[0] ? para : "-");
  printf("[zap] pedido: %s -> %s\n", zapDe, zapPara);
  fflush(stdout);
}
static void zapMedir(void) {
  Uint32 d;
  if (!zapT0) return;
  d = SDL_GetTicks() - zapT0;
  if (player_aberto() && video_pronto() && !player_carregando()) {
    printf("[zap] %s -> %s: imagem em %u ms\n", zapDe, zapPara, (unsigned)d);
    zapT0 = 0;
  } else if (d > 45000 || (!player_aberto() && !mnArmado && d > 3000)) {
    printf("[zap] %s -> %s: sem imagem depois de %u ms\n", zapDe, zapPara, (unsigned)d);
    zapT0 = 0;
  } else return;
  fflush(stdout);
}

// O CH+/-, o numero e o "ultimo canal" abrem sem passar pelo guia: o que esta em
// tela cheia com imagem e o que o "ultimo canal" acha depois de reabrir o app.
static void canalNoAr(void) {
  if (player_aberto() && player_id_canal()[0] && !player_mini_ativo() &&
      video_pronto() && !player_carregando()) guia_notar_no_ar(player_id_canal());
}

static long mnFuso(void) {
  time_t t = time(NULL);
  struct tm l = *localtime(&t), g = *gmtime(&t);
  int dias = l.tm_year != g.tm_year ? (l.tm_year > g.tm_year ? 1 : -1)
           : l.tm_yday != g.tm_yday ? (l.tm_yday > g.tm_yday ? 1 : -1) : 0;
  return dias * 86400L + (l.tm_hour - g.tm_hour) * 3600L + (l.tm_min - g.tm_min) * 60L;
}

// Continuar assistindo, series em andamento e a lista, do catalogo que ja
// esta na memoria: nenhuma viagem de rede. Devolve quantos titulos entraram.
static int mnMontar(MnFonte *f) {
  int lim = ajustes_cw_concluido(), n = cat_n(), i;
  mn_fonte_limpar(f);
  for (i = 0; i < n; i++) {
    const CatItem *c = cat_item(i);
    MnEntrada e;
    int serie;
    if (!c || !c->imdb[0] || jfid_e(c->imdb)) continue;
    serie = !strcmp(c->tipo, "series");
    if (!serie && strcmp(c->tipo, "movie")) continue;
    if (perfil_infantil_ativo() && !perfil_regra_classif(c->classificacao)) continue;
    memset(&e, 0, sizeof e);
    snprintf(e.id, sizeof e.id, "%s", c->imdb);
    snprintf(e.tipo, sizeof e.tipo, "%s", c->tipo);
    snprintf(e.titulo, sizeof e.titulo, "%.*s", (int)(sizeof e.titulo - 1), c->titulo);
    if (c->progresso > 0 && c->progresso < lim) {
      e.origem = MN_CONTINUAR;
      if (serie) { e.temporada = c->temporada; e.episodio = c->episodio; }
    } else if (serie && c->episodio > 0 && c->progresso >= lim) {
      // Episodio terminado: entra o SEGUINTE, e so quando a lista de episodios
      // ja e a definitiva (a mesma regra do Continuar assistindo direto).
      int k = cat_indice_titulo(c->imdb, i);
      ProxSugestao px;
      const CatEp *eps;
      int nEps;
      if (k < 0 || !cat_episodios_finais(k, c->imdb)) continue;
      eps = cat_episodios(k, &nEps);
      if (!prox_seguinte(c, eps, nEps, lim,
                         (long long)time(NULL) * 1000LL, &px)) continue;
      e.origem = MN_SERIE; e.temporada = px.temporada; e.episodio = px.episodio;
    } else if (c->naLista && c->progresso < lim) {
      e.origem = MN_LISTA;
      if (serie) { e.temporada = 1; e.episodio = 1; }
    } else continue;
    mn_fonte_juntar(f, &e);
  }
  return f->n;
}

#include "f05_mov.h"
#include "nv_tokens.h"

typedef struct {
  int gesto;
  const char *icone;
  char rotulo[80];
} MnAcao;

static char   mnSessId[64];
static int    mnSessT, mnSessE, mnSessDurS;
static int    mnOfertaPerfil = -1, mnOfertaCatIdx = -1, mnOfertaT, mnOfertaE;
static int    mnOfertaEngolirUp;
static Uint32 mnOfertaDesde, mnOfertaFechaEm;
static int    mnOfertaFechando;
static float  mnOfertaFechandoA;

static double mnPosicaoAtual(double *durOut) {
  float pd = player_duracao_seg(), pp = player_posicao_seg();
  double dur = 0.0, pos = 0.0;
  if (pd > 1.0f) {
    dur = (double)pd;
    pos = pp >= 1.0f ? (double)pp : (mnFracao > 0.005 ? mnFracao * dur : 0.0);
    if (pos > dur) pos = dur;
  } else if (mnSessDurS > 0) {
    dur = (double)mnSessDurS;
    pos = mnFracao > 0.005 ? mnFracao * dur : 0.0;
  } else if (pp >= 1.0f) {
    pos = (double)pp;
  }
  if (durOut) *durOut = dur;
  return pos;
}

static int mnTemPosicaoValida(void) {
  double dur = 0.0, pos = mnPosicaoAtual(&dur);
  return (mnFracao > 0.005 && mnFracao <= MN_ENTRADA_MAX) || pos >= 1.0;
}

// Par ordenado por acao (D-07): retomada (MN_GESTO_DAQUI) sempre em primeiro
// quando ha posicao valida; sem posicao valida, apenas "Ver do inicio".
static int mnMontarAcoes(MnAcao out[2]) {
  if (mnTemPosicaoValida()) {
    out[0].gesto = MN_GESTO_DAQUI;
    out[0].icone = "aj_play";
    snprintf(out[0].rotulo, sizeof out[0].rotulo, "%s", i18n("Continuar"));
    out[1].gesto = MN_GESTO_DO_INICIO;
    out[1].icone = "aj_skip-back";
    snprintf(out[1].rotulo, sizeof out[1].rotulo, "%s", i18n("Ver do início"));
    return 2;
  }
  out[0].gesto = MN_GESTO_DO_INICIO;
  out[0].icone = "aj_skip-back";
  snprintf(out[0].rotulo, sizeof out[0].rotulo, "%s", i18n("Ver do início"));
  return 1;
}

static float mnOfertaAlfaAtual(Uint32 agora) {
  if (mnOferta) {
    Uint32 dtMs = agora >= mnOfertaDesde ? agora - mnOfertaDesde : 0u;
    return (float)f05_reduzido_alfa((double)dtMs);
  }
  if (mnOfertaFechando) {
    Uint32 dtMs = agora >= mnOfertaFechaEm ? agora - mnOfertaFechaEm : 0u;
    float a = mnOfertaFechandoA * (1.0f - (float)f05_reduzido_alfa((double)dtMs));
    if (a <= 0.005f) { mnOfertaFechando = 0; return 0.0f; }
    return a;
  }
  return 0.0f;
}

static void mnOfertaAbrir(Uint32 agora) {
  int t = 0, ep = 0;
  if (!player_minha_noite() || !player_passivo()) return;
  player_episodio_atual(&t, &ep);
  mnOfertaPerfil = perfis_ativo();
  mnOfertaCatIdx = player_indice();
  mnOfertaT = t > 0 ? t : mnSessT;
  mnOfertaE = ep > 0 ? ep : mnSessE;
  mnOferta = 1;
  mnOfertaFoco = 0;
  mnOfertaFechando = 0;
  mnOfertaDesde = agora ? agora : SDL_GetTicks();
}

static void mnOfertaFechar(Uint32 agora) {
  if (!mnOferta) return;
  mnOfertaFechandoA = mnOfertaAlfaAtual(agora);
  mnOferta = 0;
  mnOfertaFechando = mnOfertaFechandoA > 0.01f;
  mnOfertaFechaEm = agora ? agora : SDL_GetTicks();
}

static int mnOfertaIdentidadeValida(void) {
  int t = 0, ep = 0;
  if (!player_aberto() || !player_minha_noite() || !player_passivo()) return 0;
  if (mnOfertaPerfil >= 0 && perfis_ativo() != mnOfertaPerfil) return 0;
  if (mnOfertaCatIdx >= 0 && player_indice() != mnOfertaCatIdx) return 0;
  player_episodio_atual(&t, &ep);
  if ((t > 0 || ep > 0) && (mnOfertaT > 0 || mnOfertaE > 0) &&
      (t != mnOfertaT || ep != mnOfertaE)) return 0;
  if (mnSessId[0]) {
    const CatItem *ci = cat_item(player_indice());
    if (ci && ci->imdb[0] && strcmp(ci->imdb, mnSessId)) return 0;
  }
  return 1;
}

static void mnPonteiroFoco(int i, int b) {
  MnAcao ac[2];
  int n;
  (void)b;
  if (!mnOferta) return;
  n = mnMontarAcoes(ac);
  if (i >= 0 && i < n) mnOfertaFoco = i;
}

// Sintoniza a Minha noite. `de` e o canal de onde veio o zap (log). 1 = pediu.
static int tocarMinhaNoite(const char *de) {
  MnFonte f;
  MnPrograma p;
  const MnEntrada *e;
  int k, manterGuia;
  if (!mnMontar(&f) || !mn_programa(&f, time(NULL), mnFuso(), &p)) {
    glem_aviso_curto(i18n("Minha noite está vazia: comece um título ou salve algo na sua lista."));
    printf("[minhanoite] vazia: nada em andamento nem na lista (pedido de %s)\n", de ? de : "-");
    fflush(stdout);
    return 0;
  }
  e = &f.e[p.indice];
  k = cat_indice_por_imdb_tipo(e->id, e->tipo);
  if (k < 0 || !perfilPermiteReproduzir(k)) return 0;
  zapMarcar(de, MN_ID);
  video_mv_parar_todos();
  // Entrando pelo chip 1107 do Guia, preserva o estado do Guia para restaurar 1107 ao sair.
  manterGuia = (tela == TELA_GUIA && de && !strcmp(de, "guia"));
  if (g5ui_active() && !manterGuia) g5ui_close();
  if (player_aberto() || player_retido() || player_mini_ativo()) player_encerrar();
  if (detail_aberto()) detail_fechar();
  abrirPorIndice(k);
  if (!detail_aberto()) { zapT0 = 0; return 0; }
  cwEspera = 0; cwRewatch = -1;
  cwTocarT = e->temporada; cwTocarE = e->episodio;
  mnArmado = 1; mnArmadoEm = SDL_GetTicks(); mnFracao = p.fracao;
  snprintf(mnTitulo, sizeof mnTitulo, "%s", e->titulo);
  snprintf(mnSessId, sizeof mnSessId, "%s", e->id);
  mnSessT = e->temporada;
  mnSessE = e->episodio;
  mnSessDurS = e->durSeg > 0 ? e->durSeg : (p.fim > p.ini ? (int)(p.fim - p.ini) : 0);
  detail_pedir_reproduzir();
  printf("[minhanoite] no ar: %s T%dE%d origem=%d bloco=%ld..%ld entrada=%.0f%% (%d titulos na grade)\n",
         e->id, e->temporada, e->episodio, e->origem, (long)p.ini, (long)p.fim,
         p.fracao * 100.0, f.n);
  fflush(stdout);
  return 1;
}

void app_minha_noite(int oferta) {
  if (!mnAppPronto()) return;
  // "minhanoite:oferta": abre a folha do OK com a sessao no ar, mesmo quando
  // outra camada do player esta com o teclado (no Linux o video e de mentira e
  // a sessao para na tela de fonte).
  if (oferta) { mnOfertaAbrir(SDL_GetTicks()); return; }
  if (aguardandoFonte != 2) tocarMinhaNoite("porta");
}

// O player acabou de abrir pelo caminho da pagina do titulo: se foi a Minha
// noite que pediu, a sessao nasce passiva e entra no meio do programa.
static void mnAoAbrirPlayer(int abrindoPassivo) {
  mnArmado = 0;
  if (!abrindoPassivo) return;
  player_passivo_abrir(mnFracao);
  mnOferta = 0; mnOfertaFoco = 0; mnOfertaFechando = 0; mnOfertaEngolirUp = 0;
  mnSintonizouEm = SDL_GetTicks();
}

static int mnTeclaCanal(const SDL_Event *e) {
  int sc;
  if (e->type != SDL_KEYDOWN || !player_aberto() || !player_minha_noite()) return 0;
  sc = e->key.keysym.scancode;
  return sc == NV_SCANCODE_CH_UP || sc == NV_SCANCODE_CH_DOWN ||
         e->key.keysym.sym == SDLK_PAGEUP || e->key.keysym.sym == SDLK_PAGEDOWN;
}

// As teclas da Minha noite, antes do player. 1 = consumiu.
static int mnEvento(const SDL_Event *e) {
  SDL_Keycode k;
  int sc, ok, voltar;
  if (e->type == SDL_KEYUP) {
    k = e->key.keysym.sym; sc = e->key.keysym.scancode;
    ok = k == SDLK_RETURN || k == SDLK_KP_ENTER;
    voltar = k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE || sc == NV_SCANCODE_BACK;
    if (mnOfertaEngolirUp && (ok || voltar)) { mnOfertaEngolirUp = 0; return 1; }
    return mnOferta ? 1 : 0;
  }
  if (e->type != SDL_KEYDOWN || !player_minha_noite()) return 0;
  k = e->key.keysym.sym; sc = e->key.keysym.scancode;
  if (sc == NV_SCANCODE_CH_UP || k == SDLK_PAGEUP)     { if (!e->key.repeat) mnZapPedido = 1;  return 1; }
  if (sc == NV_SCANCODE_CH_DOWN || k == SDLK_PAGEDOWN) { if (!e->key.repeat) mnZapPedido = -1; return 1; }
  if (!player_passivo()) return 0;
  ok = k == SDLK_RETURN || k == SDLK_KP_ENTER;
  voltar = k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE || sc == NV_SCANCODE_BACK;
  if (!mnOferta) {
    // O OK oferece; nao decide nada sozinho, nem sequestra overlays do player.
    if (ok && !e->key.repeat && !player_overlay_ativo()) { mnOfertaAbrir(SDL_GetTicks()); return 1; }
    return 0;
  }
  if (!mnOfertaIdentidadeValida()) { mnOfertaFechar(SDL_GetTicks()); return 1; }
  { MnAcao ac[2];
    int nAc = mnMontarAcoes(ac);
    if (mnOfertaFoco < 0 || mnOfertaFoco >= nAc) mnOfertaFoco = 0;
    if (k == SDLK_LEFT) { if (!e->key.repeat && mnOfertaFoco > 0) mnOfertaFoco--; return 1; }
    if (k == SDLK_RIGHT) { if (!e->key.repeat && mnOfertaFoco + 1 < nAc) mnOfertaFoco++; return 1; }
    if (ok) {
      if (!e->key.repeat) {
        mnOfertaEngolirUp = 1;
        if (mnOfertaIdentidadeValida()) {
          int gesto = ac[mnOfertaFoco].gesto;
          if (mn_conta(1, gesto)) player_passivo_assumir(gesto == MN_GESTO_DO_INICIO);
        }
        mnOfertaFechar(SDL_GetTicks());
      }
      return 1;
    }
    if (voltar) {
      if (!e->key.repeat) {
        mnOfertaEngolirUp = 1;
        mnOfertaFechar(SDL_GetTicks());
      }
      return 1;
    } }
  return 1;   // a folha e modal
}

// Por cima do player: o aviso de sintonia e a folha do OK (D-07).
static void mnDesenhar(Uint32 agora) {
  float a = 1.0f, oa;
  if (!player_visivel() || !player_minha_noite() || !player_passivo()) return;
  oa = mnOfertaAlfaAtual(agora);
  if (mnOferta || oa > 0.005f) {
    MnAcao ac[2];
    int nAc = mnMontarAcoes(ac), i;
    float w = 760.0f, h = 279.0f, x = 580.0f, y = 734.0f;
    float ar, ag, ab, bx, by, maxBw, gap = 12.0f;
    GfxRect painel = { x, y, w, h };
    GfxRect scrim = { 0.0f, 560.0f, NV_TELA_W, 520.0f };
    char tit[140], apoio[128];
    double dur = 0.0, pos = mnPosicaoAtual(&dur);
    int semAroAnt;
    TxtLinha t1, t2;
    if (mnOfertaFoco < 0 || mnOfertaFoco >= nAc) mnOfertaFoco = 0;
    ajustes_acento(&ar, &ag, &ab);
    gfx_veu_css(scrim, 0, 1.25f, 1.0f, 0.80f * oa);
    semAroAnt = gfx_vidro_sem_aro;
    gfx_vidro_sem_aro = 1;
    plrui_material(painel, (float)NV_R_PANEL_LG, 1, oa);
    gfx_vidro_sem_aro = semAroAnt;
    // Corpo da folha (YxTRE): degrade #242732 -> #13151C sobre o material.
    { const float pp[2] = { 0.0f, 1.0f };
      const unsigned pa = (unsigned)((ajustes_vidro() ? 0.96f : 1.0f) * oa * 255.0f + 0.5f);
      const unsigned pc[2] = { (NV_C_HOME21_C_212636 & ~255u) | pa, (NV_C_HOME21_C_14171D & ~255u) | pa };
      gfx_degrade(painel, (float)NV_R_PANEL_LG, 0, 2, pp, pc); }
    // Titulo da folha no acento clareado (60% de branco); a barra usa 50%.
    t1 = txt_linha(txt_papel_vod(21, 600), i18n("Minha noite"),
                   (int)(anim_mistura(ar, 1.0f, 0.6f) * 255.0f),
                   (int)(anim_mistura(ag, 1.0f, 0.6f) * 255.0f),
                   (int)(anim_mistura(ab, 1.0f, 0.6f) * 255.0f), 255);
    txt_desenhar_alpha(t1, x + 32.0f, y + 28.0f + (25.0f - (float)t1.h) * 0.5f, oa);
    if (mnOfertaT > 0 && mnOfertaE > 0) {
      char epTxt[32];
      snprintf(epTxt, sizeof epTxt, i18n("T%d E%d"), mnOfertaT, mnOfertaE);
      snprintf(tit, sizeof tit, "%s \xc2\xb7 %s", mnTitulo, epTxt);
    } else {
      snprintf(tit, sizeof tit, "%s", mnTitulo);
    }
    t2 = txt_linha_corta_bruta(txt_papel_vod(36, 700), tit, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, w - 64.0f);
    txt_desenhar_alpha(t2, x + 32.0f, y + 67.0f + (44.0f - (float)t2.h) * 0.5f, oa);
    apoio[0] = 0;
    if (mnTemPosicaoValida()) {
      char tPos[24], tFalta[48];
      float frac = dur > 0.0 ? (float)f05_sat(pos / dur) : (float)f05_sat(mnFracao);
      plrui_tempo(tPos, sizeof tPos, pos);
      if (dur > pos + 30.0) {
        int faltaMin = (int)((dur - pos + 30.0) / 60.0);
        if (faltaMin < 1) faltaMin = 1;
        snprintf(tFalta, sizeof tFalta, i18n("Faltam %d min"), faltaMin);
        snprintf(apoio, sizeof apoio, "%s %s \xc2\xb7 %s", i18n("Você parou em"), tPos, tFalta);
      } else {
        snprintf(apoio, sizeof apoio, "%s %s", i18n("Você parou em"), tPos);
      }
      { TxtLinha tApoio = txt_linha_corta_bruta(txt_papel_vod(21, 400), apoio,
                                                GFX_TOK_BYTES(NV_C_TEXT_SECONDARY), 255, w - 64.0f);
        txt_desenhar_alpha(tApoio, x + 32.0f, y + 125.0f + (25.0f - (float)tApoio.h) * 0.5f, oa); }
      { GfxRect tr = { x + 32.0f, y + 164.0f, w - 64.0f, 5.0f };
        unsigned trilho = ajustes_vidro() ? NV_C_GLASS_SEG_ON : NV_C_SOLID_SEG_ON;
        gfx_cor(tr, 0.5f, GFX_TOK_RGB(trilho), GFX_TOK_A(trilho) * oa);
        if (tr.w * frac >= tr.h)
          gfx_cor((GfxRect){ tr.x, tr.y, tr.w * frac, tr.h }, 0.5f, anim_mistura(ar, 1.0f, 0.5f),
                  anim_mistura(ag, 1.0f, 0.5f), anim_mistura(ab, 1.0f, 0.5f), oa); }
    }
    if (mnOferta && oa > 0.99f) ponteiro_camada();
    bx = x + 32.0f;
    by = y + 191.0f;
    maxBw = nAc > 1 ? (w - 64.0f - gap) * 0.5f : (w - 64.0f);
    for (i = 0; i < nAc; i++) {
      int foco = i == mnOfertaFoco;
      int ink = foco ? plrui_tinta() : (int)((NV_C_GLASS_FG >> 24) & 255u);
      float inkF = (float)ink / 255.0f;
      TxtLinha t = txt_linha_corta_bruta(txt_papel_vod(22, foco ? 700 : 500), ac[i].rotulo,
                                         ink, ink, ink, 255, maxBw - 76.0f);
      float bw = (float)t.w + 76.0f;
      float cx;
      GfxRect b;
      if (bw > maxBw) bw = maxBw;
      b = (GfxRect){ bx, by, bw, 56.0f };
      if (mnOferta && oa > 0.99f) ponteiro_alvo(b.x, b.y, b.w, b.h, mnPonteiroFoco, NULL, i, 0);
      if (foco) gfx_cor(b, 0.5f, ar, ag, ab, oa);
      else {
        unsigned tecla = ajustes_vidro() ? NV_C_GLASS_KEY : NV_C_SOLID_KEY;
        gfx_cor(b, 0.5f, GFX_TOK_RGB(tecla), GFX_TOK_A(tecla) * oa);
      }
      cx = b.x + 24.0f;
      gfx_icone((GfxRect){ cx, b.y + (b.h - 20.0f) * 0.5f, 20.0f, 20.0f },
                ac[i].icone, inkF, inkF, inkF, oa);
      txt_desenhar_alpha(t, cx + 28.0f, b.y + (b.h - (float)t.h) * 0.5f, oa);
      bx += bw + gap;
    }
    return;
  }
  // AVISO DE SINTONIA: 8 s dizendo que canal e este e o que o OK faz.
  if (agora - mnSintonizouEm < 8000) {
    MnAcao ac[2];
    char linha[220];
    TxtLinha t;
    GfxRect r;
    Uint32 d = agora - mnSintonizouEm;
    mnMontarAcoes(ac);
    a = d > 7400 ? (8000 - d) / 600.0f : 1.0f;
    snprintf(linha, sizeof linha, "%s  \xc2\xb7  %s  \xc2\xb7  %s: %s",
             i18n("Minha noite"), mnTitulo, i18n("OK"), ac[0].rotulo);
    t = txt_linha_corta_bruta(TXT_PG_ROTULO, linha, GFX_TOK_BYTES(NV_C_GLASS_FG), 255,
                              NV_TELA_W - 2.0f * 96.0f - 48.0f);
    r = (GfxRect){ 96.0f, 64.0f, t.w + 48.0f, 56.0f };
    gfx_vidro_ou_solido(r, 0.5f, GFX_VIDRO_DENS, a, GFX_TOK_RGB(NV_C_GLASS_SOLID), 0.92f);
    txt_desenhar_alpha(t, r.x + 24.0f, r.y + (r.h - t.h) * 0.5f, a);
  }
}

// Uma vez por quadro: zap a partir da Minha noite, o chip do guia, a volta
// para a Home e o "Abrir tocando".
static void mnAtualizar(Uint32 agora) {
  int noAr = player_aberto() && player_minha_noite();
  zapMedir();
  if (mnArmado && SDL_GetTicks() - mnArmadoEm > 5000) mnArmado = 0;
  if (tela == TELA_GUIA && g5ui_pediu_ajustes_tv()) { ajustes_abrir_na_tv(); abrirTelaFilha(TELA_AJUSTES); menu_definir_destino(MENU_AJUSTES); }
  if (tela == TELA_GUIA && guia_pediu_minha_noite() && aguardandoFonte != 2) tocarMinhaNoite("guia");
  if (mnOferta && !mnOfertaIdentidadeValida()) mnOfertaFechar(agora);
  if (mnZapPedido) {
    int dir = mnZapPedido;
    CatItem it;
    mnZapPedido = 0;
    if (noAr && mn_zap(1, 1, 0) == MN_ZAP_PONTA) {
      if (guia_zap_ponta(dir, &it)) {
        zapMarcar(MN_ID, it.imdb);
        if (detail_aberto()) detail_fechar();
        tocarCanal(&it);
        noAr = 0; mnNoAr = 0;
      } else {
        // Sem lista carregada (ou sem IPTV): a primeira tecla carrega, como no
        // zapping de canal.
        guia_carregar();
      }
    }
  }
  // VOLTAR LEVA A TELA DE ONDE VEIO: a pagina do titulo so serviu de caminho.
  // A marca passiva NAO e mexida aqui: o player ainda vai gravar a saida
  // (player_encerrar, mais abaixo no quadro) e e ela que segura esse registro.
  // Quem a zera e o proximo player_abrir.
  if (mnNoAr && !noAr && !player_aberto() && !mnArmado && detail_aberto()) detail_fechar();
  mnNoAr = noAr;
  if (!noAr) { mnOferta = 0; mnOfertaFechando = 0; mnOfertaEngolirUp = 0; }
  // ABRIR TOCANDO (Ajustes, desligado de fabrica): uma chance por abertura do
  // app, so com a Home parada e antes de a pessoa tocar no controle.
  if (!mnAbriu) {
    if (!ajustes_abrir_tocando()) { if (mnAppPronto()) mnAbriu = 1; }
    else if (tela == TELA_HOME && mnAppPronto() && !player_aberto() &&
             !player_mini_ativo() && !detail_aberto() && cat_n() > 0) {
      if (!mnAbrirDesde) mnAbrirDesde = agora ? agora : 1;
      if (agora - mnAbrirUlt >= 1000) {
        MnFonte f;
        mnAbrirUlt = agora;
        if (mnMontar(&f) > 0) { mnAbriu = 1; tocarMinhaNoite("abertura"); }
        else if (agora - mnAbrirDesde > 15000) {
          mnAbriu = 1;
          printf("[minhanoite] abrir tocando: nada em andamento nem na lista; fica a Home\n");
          fflush(stdout);
        }
      }
    }
  }
}

// O CANAL NO AR VAI PARA O GUIA, sem recarregar (25/09/2026). O mesmo fluxo
// muda so de retangulo: da tela cheia (ou do PiP de canto) para o preview
// 800x450, com a janela andando em degraus (player_minimizar_para_guia). O
// guia foca a linha do canal e deixa de seguir o foco com o preview — so OK
// em outro canal troca o que toca. E o caminho de: Voltar num canal aberto
// pelo guia, Azul na faixa do mini guia, e Guia na barra com o PiP no ar.
// UM TITULO, UM LUGAR (cwretido.h). Quem segura o titulo que acabou de sair
// do player: o cartao da ilha (relogio ligado) ou a faixa "Retomar agora"
// (desligado). Uma comparacao de string por quadro. O titulo SOLTO (cartao
// dispensado, vencido, trocado por outro titulo, relogio trocado) volta a
// valer em "Continuar assistindo" e vai para a FRENTE dela, no mesmo quadro e
// sem rede (cwfrente.h) — a home so remonta a fileira, sem refazer o resto.
static void cwRetidoSincronizar(void) {
  char antes[64];
  cw_retido_tambem_definir(ajustes_cw_retido_tambem());
  snprintf(antes, sizeof antes, "%s", cw_retido());
  if (!cw_retido_definir(cw_retido_escolher(ajustes_relogio_ligado(), ilhacart_vivo_imdb(),
                                            home_retomar_imdb())))
    return;
  if (antes[0] && !cw_retido_exclui(antes)) {
    int i = cat_indice_por_imdb(antes);
    if (i >= 0) desc_continuar_otimista(i);
  }
}

static void guiaComCanalNoAr(void) {
  char id[80];
  float x, y, w, h;
  if (!appLiveTvPermitida()) {
    glem_aviso_curto(appLiveTvMotivo());
    return;
  }
  snprintf(id, sizeof id, "%s", player_id_canal());
  guia_preview_rect(&x, &y, &w, &h);
  // Moving the current stream opens no connection, even on limited accounts.
  if (player_mini_ativo()) player_mini_no_guia(x, y, w, h);
  else player_minimizar_para_guia(x, y, w, h);
  if (tela != TELA_GUIA || !guia_aberta()) {
    if (tela == TELA_GUIA) guia_abrir();
    else trocarTela(TELA_GUIA);
  }
  guia_adotar_canal(id);
  printf("[guia] canal no ar foi para o preview, sem recarregar\n");
  fflush(stdout);
}

static void appAbrirTelaInicialPerfil(void) {
  avatar_studio_liberar_previas();
  if (p8HomeVista < 0.002f) trocaCongelar();   // ja vinha surgindo atras da escolha
  tela = TELA_HOME;
  menu_definir_destino(MENU_INICIO);
  if (ajustes_tela_inicial() == AJ_TELA_GUIA_AO_VIVO && appLiveTvPermitida() &&
      !ajustes_abrir_tocando()) {
    trocarTela(TELA_GUIA);
    if (tela == TELA_GUIA) menu_definir_destino(MENU_GUIA);
  }
}

static int appTeclaCorIndice(const SDL_Event *e, int *viaRemoto) {
  SDL_Keycode k;
  int sc;
  if (!e || e->type != SDL_KEYDOWN || e->key.repeat) return -1;
  k = e->key.keysym.sym;
  sc = (int)e->key.keysym.scancode;
  if (viaRemoto) *viaRemoto = 0;
  if (k == SDLK_F1) return AJ_COR_VERMELHA;
  if (k == SDLK_F2) return AJ_COR_VERDE;
  if (k == SDLK_F3) return AJ_COR_AMARELA;
  if (k == SDLK_F4) return AJ_COR_AZUL;
  if (viaRemoto) *viaRemoto = 1;
  if (sc == 486 /* NV_SCANCODE_RED */) return AJ_COR_VERMELHA;
  if (sc == NV_SCANCODE_GREEN)         return AJ_COR_VERDE;
  if (sc == NV_SCANCODE_YELLOW)        return AJ_COR_AMARELA;
  if (sc == NV_SCANCODE_BLUE)          return AJ_COR_AZUL;
  return -1;
}

static int appTratarTeclaCor(const SDL_Event *e, int contexto) {
  int viaRemoto = 0, cor = appTeclaCorIndice(e, &viaRemoto), acao;
  if (cor < 0) return 0;
  if (contexto == AJ_COR_CTX_PLAYER) {
    if (cor == AJ_COR_VERDE && ajustes_ram_verde()) return 0;
    acao = ajustes_tecla_cor(AJ_COR_CTX_PLAYER, cor);
    switch (acao) {
      case AJ_COR_PLR_NADA: return 0;
      case AJ_COR_PLR_ESTAT:
        if (estatvivo_aberto()) estatvivo_fechar();
        else estatvivo_abrir();
        return 1;
      case AJ_COR_PLR_ASPECTO:
        player_aspecto_ciclar();
        return 1;
      case AJ_COR_PLR_MINI_GUIA:
        if (!appLiveTvPermitida()) { glem_aviso_curto(appLiveTvMotivo()); return 1; }
        if (player_eh_canal()) {
          const char *id = player_id_canal();
          guia_overlay_abrir();
          if (id[0]) guia_focar_id(id);
        } else {
          player_encerrar();
          trocarTela(TELA_GUIA);
          if (tela == TELA_GUIA) menu_definir_destino(MENU_GUIA);
        }
        return 1;
      case AJ_COR_PLR_FAIXAS:
        faixas_abrir();
        return 1;
      case AJ_COR_PLR_CENTRAL:
        central_abrir();
        return 1;
      default: return 0;
    }
  }
  if (contexto == AJ_COR_CTX_GUIA) {
    (void)viaRemoto;
    // Quem digita num campo do Guia nao troca de tela nem favorita o canal de
    // tras: a tecla segue para o teclado, que e o dono da vez.
    if (teclado_aberto() || g5ui_digitando()) return 0;
    acao = ajustes_tecla_cor(AJ_COR_CTX_GUIA, cor);
    switch (acao) {
      case AJ_COR_GUIA_NADA: return 0;
      case AJ_COR_GUIA_FAVORITO: {
        const char *id = guia_id_focado();
        if (!appLiveTvPermitida()) { glem_aviso_curto(appLiveTvMotivo()); return 1; }
        if (id && id[0]) guia_alternar_favorito(id);
        return 1;
      }
      case AJ_COR_GUIA_ESPORTES:
      case AJ_COR_GUIA_MULTIVIEW: {
        const char *sub = acao == AJ_COR_GUIA_MULTIVIEW ? "multiview-2" : "esportes-ligas";
        if (!appLiveTvPermitida()) { glem_aviso_curto(appLiveTvMotivo()); return 1; }
        if (guia_overlay_aberta() && player_aberto() && player_id_canal()[0]) guiaComCanalNoAr();
        else if (tela != TELA_GUIA) {
          if (player_aberto()) player_encerrar();
          trocarTela(TELA_GUIA);
        }
        if (tela == TELA_GUIA) g5ui_open(sub);
        return 1;
      }
      case AJ_COR_GUIA_RECARREGAR:
        guia_recarregar(0);
        return 1;
      case AJ_COR_GUIA_DIAG:
        if (guia_overlay_aberta() && player_aberto()) player_encerrar();
        ltdDoGuia = 1;
        trocarTela(TELA_LIVETV_DIAG);
        return 1;
      default: return 0;
    }
  }
  return 0;
}

// A home carregou? Sem arte no pacote ela nao carrega, e ate agora isso
// DERRUBAVA o app: app_iniciar devolvia 0 e o main saia com codigo 1. Num
// pacote de dono isso nunca acontecia porque a arte ia junto; num pacote
// distribuivel, que nao pode levar arte nem credencial de ninguem, esse era o
// comportamento da PRIMEIRA execucao de todo mundo — o app abria e fechava,
// antes mesmo da tela de login.
static int homePronta;

static void trocarSalvosDePerfil(void) {
  int i, n = salvos_n();
  char (*antes)[24] = n > 0 ? malloc(sizeof *antes * (size_t)n) : NULL;
  for (i = 0; antes && i < n; i++)
    snprintf(antes[i], sizeof antes[i], "%s", salvos_item(i)->id);
  salvos_perfil(perfis_ativo());
  for (i = 0; antes && i < n; i++)
    if (!salvos_tem(antes[i])) cat_definir_na_lista_imdb(antes[i], 0);
  free(antes);
  salvos_aplicar_catalogo();
}

// Cada "+"/tirar (salvos_definir, de qualquer tela) entra no jornal da conta e
// sai num fio. Sem conta, contapend nao registra nada.
static void salvoParaConta(const CatItem *ci, int salvo) {
  if (!ci || !sessao_logada()) return;
  if (contapend_lista(ci->imdb, ci->tipo, ci->titulo, ci->poster, salvo))
    contapend_chutar();
}

// Finish under the outgoing identity. Selection advances the session epoch
// immediately afterwards; old jobs may finish but cannot update the new UI.
static void perfilEncerrarSessao(void) {
  audioext_perfil("");
  // End input capture before resetting the Home it belongs to. Hit targets
  // from the outgoing frame cannot activate under the destination profile.
  ponteiro_abrir_sessao();
  ctx_abrir_sessao();
  farolgostoui_abrir_sessao();
  estatvivo_fechar();
  celb_fechar();
  preparoInvalidar();
  proximopreparo_cancelar();
  memset(&proximoIntento, 0, sizeof proximoIntento);
  if (player_mini_ativo()) player_fechar_mini();
  if (player_aberto() || player_retido()) player_encerrar();
  player_descartar_retido();
  fontevolta_esquecer("nova sessao de perfil");
  trailer_fechar();
  p2pmotor_cancelar();
  p2p_cancelar();   // POST de metadados do servidor externo tambem morre com o perfil
  novaGeracaoFonte();
  fa_nova_rodada();
  limparFontePendente();
  limparFonteVOD();
  aguardandoFonte = autoEsperaN = 0;
  fonteEscolhida = -1;
  torrentSessao++;
  torrentPendente = -1;
  canalFonteIdx = -1;
  canalFonteDesde = 0;
  canalViaProxy = stalkerTentativas = stalkerRenovando = 0;
  canalTentativas = canalPlanoN = canalPlanoIdx = canalMemorizado = 0;
  player_modo_canal_tentativa(-1);
  memset(&liveStall, 0, sizeof liveStall);
  abrirTeste[0] = 0;
  tituloDoPainel = 0;
  cwCancelar();
  confPend.ativo = 0;
  farolPendLimpar();
  prefFolhaN = -1;
  if (detail_aberto()) detail_fechar_seco();
  stream_definir_lista(NULL, 0);
  if (vertudo_aberta()) vertudo_fechar_seco();
  spot_fechar();
  spainel_fechar();
  central_fechar();
  ilha_modal_fechar(1);
  invalidarPerfil();
  ilhasalvar_abrir_sessao();
  ilhaacao_abrir_sessao();
  agendaviso_abrir_sessao();
  ilha_abrir_sessao();
  farolcompor_trocar_perfil();
}

// O primeiro nome le diario-nomes.txt inteiro; no fio de tras nao custa quadro.
static void aquecerNomesDoDiario(void) { diario_nome("tt0", NULL, 0, NULL, NULL, 0); }

static void perfilAbrirSessao(int antes) {
  uint64_t sessao = perfis_sessao_geracao();
  // So o token mudou: a conta e o perfil sao os mesmos, e a busca de fontes, a
  // fonte que toca, as chaves do debrid e o audio externo continuam valendo.
  // Zerar tudo aqui parava o video no meio da conferencia e fazia o Play
  // terminar em erro com a fonte boa a caminho.
  int soToken = perfilSessaoAplicada && perfilSessaoAplicada != sessao &&
                nv_perfil_fonte_mesma(perfilSessaoAplicada, sessao);
  farolPendCancelar();
  char audioPerfil[64];
  snprintf(audioPerfil, sizeof audioPerfil, "%llu:%d", (unsigned long long)perfis_identidade_geracao(), perfis_ativo());
  audioext_perfil(audioPerfil);
  // All hooks reset live state or reload profile-owned files. They neither
  // reload artwork nor wait for the old profile's network requests.
  if (!soToken) addons_abrir_sessao();
  trakt_abrir_sessao();
  simkl_abrir_sessao();
  traktauth_trocar_perfil(perfis_ativo());
  simklauth_trocar_perfil(perfis_ativo());
  col_esquecer_perfil();
  // #488: a troca espera o ciclo da conta antes de montar a Home nova.
  if (antes > 0 && antes != perfis_ativo()) desc_esperar_conta();
  sync_abrir_sessao(antes);
  homeestado_iniciar();
  cat_cache_substituido();
  cat_ler_cache(perfilDirArte);
#if defined(NV_LINUX_DESKTOP) || defined(NV_DESKTOP_RELEASE)
  // A troca de perfil limpa o catálogo. Sem descoberta no preview, use os
  // dados do pacote quando não houver cache com fileiras para este perfil.
  if (uiPreview && cat_n_fileiras() == 0) {
    if (cat_n() == 0) cat_carregar(perfilDirArte);
    if (cat_n() > 0) {
      CatFileira local = { .chave = "preview_catalog", .n = cat_n() };
      snprintf(local.titulo, sizeof local.titulo, "%s", i18n("Catálogo"));
      cat_republicar_fileiras(&local, 1);
    }
  }
#endif
  if (soToken) debrid_renovar_sessao(sessao);
  else debrid_abrir_sessao(sessao);
  ajustes_provedores_abrir_sessao();
  trocarSalvosDePerfil();
  lst_abrir_sessao();
  agenda_iniciar();
  atividade_iniciar();
  recomenda_abrir_sessao();
  biblioteca_abrir_sessao();
  guia_abrir_sessao();
  esportes_abrir_sessao();
  avisos_abrir_sessao();
  home_abrir_sessao();
  menu_definir_destino(MENU_INICIO);
  saiuPorEsquerda = 0;
  ilhasinais_perfil_trocado();
  enquete_perfil_trocado();
  if (!soToken) juntos_perfil_trocado();   // a sala e a fonte dela sao da mesma pessoa
  simkl_biblioteca_iniciar();   // biblioteca Simkl: copia guardada + rede em 2o plano
  farolcompor_carregar_cache_home();
  // O diario do perfil novo carrega atras da escolha de perfil, e nao no
  // primeiro quadro da Home. O dono antes: arquivo de outra conta nao e lido.
  diario_dono(sessao_usuario());
  farolsinal_aquecer(aquecerNomesDoDiario);
  perfilSessaoAplicada = sessao;
}

// OS FILTROS DO JORNAL NO PULL DA CONTA (contalib.h): a linha de visto vai com
// o TIPO dela (contapend_visto_oculto_tipo) — o titulo do filme e o da serie
// de mesmo id sao julgados cada um pela entrada da sua obra.
static void ligarFiltrosConta(void) {
  contalib_filtros(contapend_lista_oculta, contapend_visto_oculto_tipo);
}
#ifdef NV_SHOT_HOOKS
void app_shot_ligar_filtros_conta(void) { ligarFiltrosConta(); }
#endif

static void (*focoAnterior)(const Stream *);
static void fonteEmFoco(const Stream *s) {
  tbabrir_procurar_cedo(s, "source focused 1 s");
  if (focoAnterior) focoAnterior(s);
}

static void onSegurarIlha(void) {
  // O atalho reabre o alvo da ilha (pedido recolhido) e nunca cancela.
  if (ajustes_segurar_ilha() == 0 && spainel_ilha_abrir()) return;
  if (ajustes_segurar_ilha() == 0) senseui_abrir(senseui_ilha_estado(NULL, 0) ? 0 : 1);
  else central_abrir();
}

static void dicaComparar(const char *imdb) {
  int idx0 = imdb && imdb[0] ? cat_indice_por_imdb(imdb) : -1;
  const CatItem *c0 = idx0 >= 0 ? cat_item(idx0) : NULL;
  int idx1 = -1;
  if (!c0) return;
  for (int r = 0; r < cat_n_fileiras() && idx1 < 0; r++) {
    const CatFileira *cf = cat_fileira(r);
    if (!cf || (strcmp(cf->chave, "farol_gosto1") && strcmp(cf->chave, "farol_gosto2"))) continue;
    for (int c = 0; c < cf->n; c++) {
      int k = cf->ini + c;
      const CatItem *ci = cat_item(k);
      if (ci && ci->imdb[0] && strcmp(ci->imdb, c0->imdb) &&
          !strcmp(ci->tipo, c0->tipo) && !cat_visto(ci)) { idx1 = k; break; }
    }
  }
  if (idx1 < 0) {
    for (int k = 0; k < cat_n(); k++) {
      const CatItem *ci = cat_item(k);
      if (ci && ci->imdb[0] && strcmp(ci->imdb, c0->imdb) &&
          !strcmp(ci->tipo, c0->tipo) && !cat_visto(ci)) { idx1 = k; break; }
    }
  }
  if (idx1 >= 0) {
    int idxs[2] = { idx0, idx1 };
    farolcompara_abrir_titulos(idxs, 2, NULL, 0);
  }
}

int app_iniciar(const char *dirArte) {
  juntosui_arte(dirArte);
  aioui_arte(dirArte);
  esportesui_recursos(dirArte);
  if (stream_foco_demorado != fonteEmFoco) focoAnterior = stream_foco_demorado;
  stream_foco_demorado = fonteEmFoco;   // the early TorBox lookup (tbabrir.h)
  // #415: MemAvailable abaixo do piso -> despeja texturas, mkvass, texto,
  // libass e heap; sem isto o aviso so rodava malloc_trim.
  memlog_quando_aviso(aliviarMemoria);
  // Series memory of the audio from another source (audioext.h): the file
  // functions once, as audioext.h asks; without them the rows lived in RAM only.
  audioext_definir_memoria_arquivo(dados_ler, dados_gravar, dados_apagar);
  legenda2_vincular_atraso(ajustes_leg2_atraso(), ajustes_leg2_definir_atraso);
  // A faixa de audio escolhida a mao fica gravada por perfil (audiomemoria.h).
  audioesc_definir_memoria(audiomem_ler, audiomem_gravar);
  perfis_ao_abrir_sessao(perfilEncerrarSessao);
  cat_cache_perfis(1);
  snprintf(perfilDirArte, sizeof perfilDirArte, "%s", dirArte ? dirArte : "");
  avatar_kit_dir(dirArte);
#if defined(NV_LINUX_DESKTOP) || defined(NV_DESKTOP_RELEASE)
  const char *preview = getenv("NUVIO_UI_PREVIEW");
  uiPreview = preview && !strcmp(preview, "1");
#endif
#ifdef NV_LINUX_DESKTOP
  // Linux has no OS link handler yet: NUVIO_DEEPLINK=<url> posts one at startup.
  if (getenv("NUVIO_DEEPLINK")) deeplink_postar(getenv("NUVIO_DEEPLINK"));
#endif
  // Antes de tudo que mexe na conta: o login e o sync criam os arquivos que o
  // Começar olha para saber se esta instalacao ja vem de uso anterior.
  comecar_marcar_dados();
  arranque_etapa("app_iniciar/ajustes_recursos");
  ajustes_recursos(dirArte);
  arranque_etapa("app_iniciar/login_recursos");
  login_recursos(dirArte);
  arranque_etapa("app_iniciar/diagnostico_recuperar_checkpoint");
  diagnostico_recuperar_checkpoint();
  arranque_etapa("app_iniciar/stream_fit_fonte_metadados");
  stream_fit_fonte_metadados(fitRuntimeMeta);
  arranque_etapa("app_iniciar/home_iniciar");
  homePronta = home_iniciar(dirArte);
  arranque_etapa("app_iniciar/novidades148_dir");
  novidades148_dir(dirArte);
  novidades170_dir(dirArte);
  novidades180_dir(dirArte);
  arranque_etapa("app_iniciar/novidades20_dir");
  novidades20_dir(dirArte);
  novidades201_dir(dirArte);
  novidades202_dir(dirArte);
  novcartao_dir(dirArte);
  arranque_etapa("app_iniciar/apoio_dir");
  apoio_dir(dirArte);
  if (!homePronta)
    printf("[app] sem arte no pacote: a home so aparece depois do primeiro sync\n");
  arranque_etapa("app_iniciar/menu_iniciar");
  menu_iniciar();
  arranque_etapa("app_iniciar/perfil_iniciar");
  perfil_iniciar();
  caca_iniciar();
  homekit_iniciar();
  faroldica_ao_comparar(dicaComparar);
  faroldica_ao_escolha(resolver_abrir_escolha);
  // ANTES do primeiro sync e da primeira descoberta: salvos_aplicar_catalogo
  // marca `naLista` no catalogo do cache, entao o painel e a Biblioteca ja
  // abrem certos no primeiro quadro. Ler depois faria a lista local piscar.
  // A LISTA E DO PERFIL (salvos-p<N>.txt); perfis_carregar_ativo ja rodou.
  salvos_perfil(perfis_ativo());
  arranque_etapa("app_iniciar/salvos_iniciar");
  salvos_iniciar();
  // O JORNAL DA CONTA (contapend.h): todo "+"/tirar vira entrada por perfil, e
  // o pull da biblioteca e dos vistos respeita o que a pessoa mudou aqui.
  salvos_ao_definir(salvoParaConta);
  ligarFiltrosConta();
  // DESMARCAR GANHA (vistonao.h): o que a pessoa desmarcou nesta TV fica
  // guardado por perfil e barra o "visto" de qualquer fonte (Trakt, conta,
  // jornal) que nao seja mais novo que o gesto. Antes da primeira leitura.
  vistoep_lapides(vistonao_barra, vistonao_gesto);
  // E o "a seguir" do Continuar assistindo recua para o primeiro desmarcado.
  desc_lapides_primeira(vistonao_primeira);
  // AS LISTAS FIXADAS, PELO MESMO MOTIVO E ANTES DA PRIMEIRA HOME. Uma lista do
  // Trakt que a Biblioteca levou para a Home so vira fileira quando lst_iniciar
  // reinjeta a pasta dela em colecoes.c; chamando isto so ao ABRIR a Biblioteca,
  // a fileira sumiria da home a cada reinicio ate a pessoa passar por la.
  arranque_etapa("app_iniciar/lst_iniciar");
  lst_iniciar();
  arranque_etapa("app_iniciar/agenda_iniciar");
  agenda_iniciar();
  // A FONTE LEMBRADA, do mesmo jeito e pelo mesmo motivo: ela e lida antes do
  // primeiro Reproduzir, que pode acontecer segundos depois do arranque quando
  // a pessoa abre direto no "Continuar assistindo".
  arranque_etapa("app_iniciar/ondever_iniciar");
  ondever_iniciar();
  arranque_etapa("app_iniciar/fontepref_iniciar");
  fontepref_iniciar();
  // "Reusar o ultimo link" ligado guarda os links no disco (fontevolta.h).
  fontevolta_definir_arquivo(dados_ler, dados_gravar, dados_apagar);
  rotahost_definir_arquivo(dados_ler, dados_gravar, dados_apagar);
  fontesmortas_iniciar();
  arranque_etapa("app_iniciar/addonstats_ler");
  addonstats_ler();   // #202: latencia de cada add-on NESTA TV (addonstats.h)
  // A ARTE ESCOLHIDA A MAO (#142) tambem, antes do primeiro destaque: sem ela
  // lida, o hero abriria na foto automatica e trocaria no quadro seguinte.
  arranque_etapa("app_iniciar/arteesc_iniciar");
  arteesc_iniciar();
  // MESMA RAZAO, OUTRA LISTA: o cache de recomendacoes guarda titulo e poster,
  // entao a aba Social do painel AZUL desenha no primeiro quadro, antes de
  // existir catalogo e antes de a rede responder. Isto nao abre conexao — quem
  // faz isso e recomenda_verificar, la embaixo, com a home ja de pe.
  arranque_etapa("app_iniciar/recomenda_iniciar");
  recomenda_iniciar();
  arranque_etapa("app_iniciar/ilhasinais_iniciar");
  ilhasinais_iniciar();  // a saude da rede passa a ouvir os pedidos (ilha, 02/10)
  farolacao_audio_quando_reabrir(farolReabrirMesmaFonte);
  resolver_ao_executar_extra(farolExecutarAcaoApp);
  senseacao_iniciar();
  central_ao_segurar(onSegurarIlha);
  arranque_etapa("app_iniciar/atividade_iniciar");
  atividade_iniciar();   // a fila de POST /v1/atividade que nao saiu (atividade.h)
  diario_dono(sessao_usuario());   // arquivo de outra conta nao e lido
  diario_iniciar();      // o Diario por perfil (diario.h), carregado sob demanda
  travajuntos_iniciar(); // Juntos: o episodio do player vira marca nos outros membros
  dormiu_definir_ativo(ajustes_dormiu());
  dormiu_iniciar();      // a sessao que morreu tocando vira suspeita de sono
  farolsinal_iniciar();  // os sinais da tabela 2.2 passam a alimentar o gosto
  farolsinal_busca(mapa_detalhe_json);  // a fila de fichas usa o transporte do mapa (FAROL38B)
  travarede_iniciar();   // trava de serie: arquivo da conta, fila e ouvinte do visto
  tecladocel_ligar();
  rede_definir_proxy(tailnet_proxy); proxyts_definir_local(tailnet_local); tailnet_arranque();   // a rede da casa, para quem conectou
  companion_iniciar();   // Nuvio Companion (pareamento celular + WebSocket + Web Push)
  grupo_iniciar();       // Escolher em grupo (/v1/grupo + /grupo/ws)
  // O envio da atividade segue o nivel de privacidade (alcance) do Social: a
  // funcao e chamada agora e a cada mudanca; "nao perguntado" chega como 0.
  recomenda_ao_mudar_alcance(atividade_definir_permitido);
  perfis_lembrar_ultimo_configurar(ajustes_lembrar_perfil());
  // Sem conta, o app abre no login. Com sessao gravada ele nem passa por ela —
  // pedir o codigo de novo a cada arranque seria o mesmo que nao ter gravado.
#if defined(NV_LINUX_DESKTOP) || defined(NV_DESKTOP_RELEASE)
  if (uiPreview) {
    tela = TELA_HOME;
    perfilAntes = perfis_ativo();
    addons_abrir_sessao();
    sync_iniciar();
    ajustes_provedores_abrir_sessao();
    perfilSessaoAplicada = perfis_sessao_geracao();
    perfis_manter_ativo();
    perfilsel_continuar_ativo();
    printf("[linux] UI preview: no account sync or video playback\n");
  } else
#endif
  // Recorte da entrada normal: a opcao de convidado fica fora da UI ate a
  // decisao de isolamento/migracao; o formato de dados ja gravado nao muda.
  if (sessao_logada()) {
    tela = TELA_HOME;
    // Com sessao gravada o ciclo comeca no arranque: e ele que traz os addons
    // e o Trakt da pessoa, sem os quais a home mostra so o que veio no pacote.
    perfilAntes = perfis_ativo();
    perfilAbrirSessao(perfilAntes);
    arranque_etapa("app_iniciar/sync_iniciar");
    sync_iniciar();
    // A ESCOLHA DE PERFIL ABRE AQUI, e nao daqui a alguns segundos.
    //
    // Ela ja aparecia em conta com mais de um perfil, mas so quando o sync
    // respondia: a home aparecia primeiro e era COBERTA depois — o pior dos
    // dois mundos, porque a pessoa via a lista de outro perfil por um instante.
    // Com o cache de perfis lido em perfis_carregar_ativo() a pergunta ja pode
    // ser feita no primeiro quadro.
    //
    // Isto NAO custa nada ao arranque medido: home_iniciar() ali em cima ja
    // montou a home do cache ("catalogo do cache na tela", 844 ms na TV) antes
    // desta linha, e o laco de atualizacao continua alimentando a home por tras
    // da tela de escolha. A tela e uma CAMADA na frente de uma home pronta, nao
    // uma etapa antes dela.
    if (perfis_precisa_escolher() || (layout_tv_ativo() && perfis_arranque_automatico_pronto())) {
      tela = TELA_ESCOLHA_PERFIL;
      perfilAntes = perfis_ativo();
      arranque_etapa("app_iniciar/perfilsel_iniciar");
      perfilsel_iniciar_arranque();
    } else {
      // NO CHOOSER = THE CHOICE IS ALREADY MADE (#228). A restored session
      // with one profile never passed through perfilsel, so its `concluido`
      // stayed 0 for the whole session, and home_trailer_passo (which requires
      // perfilsel_concluido) logged "autoplay gate=top-overlay" forever: the
      // hero and focused-poster trailers never started, while the title page
      // (no such guard) played. Registros 23154 (Q80A) and 41271 (S90C): one
      // profile, gate stuck on top-overlay. If the sync later finds a second
      // profile, the chooser opens via perfilsel_iniciar, which resets this.
      arranque_etapa("app_iniciar/perfilsel_continuar_ativo");
      perfilsel_continuar_ativo();
      appAbrirTelaInicialPerfil();
    }
  } else {
    tela = TELA_LOGIN;
    arranque_etapa("app_iniciar/login_iniciar");
    login_boot_iniciar();
    login_iniciar();
  }
  arranque_etapa("app_iniciar/fim");
  return 1;
}

// --- SPOTLIGHT (spotlight.h) ---------------------------------------------------
// Atalho: F6 (microfone traduzido por plataforma), F5 (amarela traduzida) e a
// AMARELA da LG direto — menos no Guia, onde ela alterna a vista. Nao abre por
// cima do player em tela cheia nem do painel de Salvos (que tem fundo parado
// proprio, no mesmo FBO).
static int spotAtalho(const SDL_Event *e) {
  SDL_Keycode k;
  if (e->type != SDL_KEYDOWN) return 0;
  k = e->key.keysym.sym;
  if (k == SPOT_TECLA_VOZ || k == SPOT_TECLA_ABRIR) return 1;
  // AMARELA e CH- abrem o Spotlight fora do guia; no guia o CH- e o salto de
  // categoria (guia.c). As dicas do controle ensinam CH+/CH- nas tres plataformas.
  return (e->key.keysym.scancode == NV_SCANCODE_YELLOW ||
          e->key.keysym.scancode == NV_SCANCODE_CH_DOWN) && tela != TELA_GUIA;
}
static int spotPode(void) {
  return tela != TELA_LOGIN && tela != TELA_ESCOLHA_PERFIL && !player_aberto() &&
         !spainel_aberto() && !guia_overlay_aberta() && !companionui_aberta() &&
         !grupoui_aberta();
}
// ASSISTIR assíncrono: Perfil, Diário, Sense e deep link abrem a página e já
// tocam. Fora do catálogo, espera o título chegar; se demorar, fica só a página.
static void tocarPagina(int t, int e, int inicio);
static struct { char id[64], tipo[12]; long tmdb; int t, e, inicio; Uint32 desde; unsigned entrada; } tocarQuando;   // tmdb: o titulo ainda sem IMDb

static void tocarQuandoLimpar(void) {
  memset(&tocarQuando, 0, sizeof tocarQuando);
}

static int tocarQuandoExpirou(void) {
  return tocarQuando.id[0] && SDL_GetTicks() - tocarQuando.desde >= 15000u;
}

static int tocarQuandoBate(const CatItem *c) {
  if (!c || !tocarQuando.id[0]) return 0;
  if (tocarQuando.tipo[0] && strcmp(c->tipo, tocarQuando.tipo)) return 0;
  if (!strcmp(c->imdb, tocarQuando.id)) return 1;
  return tocarQuando.tmdb > 0 && c->tmdb == tocarQuando.tmdb;
}

// detalheAntes marca navegação manual depois do pedido: a conclusão ainda pode
// abrir a página pedida, mas não dispara Play por cima do caminho da pessoa.
static int tocarQuandoAplicar(const CatItem *c, int detalheAntes, int detalheAberto) {
  if (!tocarQuando.id[0]) return 0;
  if (tocarQuandoExpirou()) { tocarQuandoLimpar(); return 0; }
  if (!tocarQuandoBate(c)) return 0;
  if (detalheAntes || esmaecer_entrada_geracao() != tocarQuando.entrada) {
    tocarQuandoLimpar();
    return 0;
  }
  if (!detalheAberto) return 0;
  tocarPagina(tocarQuando.t, tocarQuando.e, tocarQuando.inicio);
  tocarQuandoLimpar();
  return 1;
}

// LINK EXTERNO (deeplink.h, docs/deeplink.md): o titulo/busca/reproducao que
// outro app, o launcher ou o adb pediu. Fora do player e do detalhe de antes,
// como um clique do Spotlight. Titulo fora do catalogo so abre (a descoberta o
// busca num fio); o episodio pedido toca quando ele chega.
#ifdef NV_ANDROID
static DeepLink tvHomePending;
#endif
static void deeplinkAbrir(const DeepLink *d) {
  int k = -1, i;
#ifdef NV_ANDROID
  tvHomePending.tipo = DL_NENHUM;
  if (d->tvProfile) {
    const ContaPerfil *cpTv = perfis_item_ativo();
    if (d->tvProfile != perfis_ativo()) {
      glem_aviso_curto(i18n("Troque para o perfil daquele título para abrir."));
      return;
    }
    if (!ajustes_tv_home() || perfil_infantil_ativo() ||
        (cpTv && cpTv->temPin) || admin_perfil_pin_definido(perfis_ativo()))
      return;
    tvHomePending = *d;
  }
#endif
  farolPendCancelar();
  cwCancelar();
  tocarQuandoLimpar();
  // Invalidate outgoing source work before a new title can request Play.
  preparoInvalidar();
  novaGeracaoFonte();
  fa_nova_rodada();
  limparFontePendente();
  limparFonteVOD();
  aguardandoFonte = autoEsperaN = stalkerRenovando = 0;
  fonteEscolhida = -1;
  torrentSessao++;
  torrentPendente = -1;
  p2pmotor_cancelar();
  p2p_cancelar();
  if (player_aberto() || player_retido()) player_encerrar();
  if (detail_aberto()) detail_fechar_seco();
  if (spainel_aberto()) spainel_fechar();
  if (ctx_aberto()) ctx_abrir_sessao();
  if (menu_aberto()) menu_fechar();
  if (vertudo_aberta()) vertudo_fechar_seco();
  if (spot_aberto()) spot_fechar();
  if (farolcompara_aberto()) farolcompara_fechar();
  if (resolver_aberto()) resolver_fechar();
  if (d->tipo == DL_BUSCA) {
    trocarTela(TELA_BUSCA); menu_definir_destino(MENU_BUSCAR);
    busca_definir_consulta(d->consulta);
    return;
  }
  if (d->imdb[0]) k = cat_indice_por_imdb(d->imdb);
  else for (i = 0; i < cat_n() && k < 0; i++) {
    const CatItem *ci = cat_item(i);
    if (ci && ci->tmdb == d->tmdb && !strcmp(ci->tipo, d->serie ? "series" : "movie")) k = i;
  }
  cwTocarT = cwTocarE = 0; cwEspera = 0;
  if (d->tipo == DL_TOCAR && d->temInicio && d->imdb[0])   // ?t=: marcar cena
    cenas_armar(d->imdb, d->episodio > 0 ? d->temporada : 0, d->episodio, d->inicioSeg, 0);
  if (k >= 0) {
    if (abrirPorIndice(k) && d->tipo == DL_TOCAR) {
      if (d->episodio > 0) { cwTocarT = d->temporada; cwTocarE = d->episodio; }
      detail_pedir_reproduzir();
    }
#ifdef NV_ANDROID
    tvHomePending.tipo = DL_NENHUM;
#endif
  } else {
    if (d->tipo == DL_TOCAR) {
      tocarQuando.tmdb = d->tmdb;
      snprintf(tocarQuando.tipo, sizeof tocarQuando.tipo, "%s", d->serie ? "series" : "movie");
      if (d->imdb[0]) snprintf(tocarQuando.id, sizeof tocarQuando.id, "%s", d->imdb);
      else snprintf(tocarQuando.id, sizeof tocarQuando.id, "tmdb:%ld", d->tmdb);
      tocarQuando.t = d->temporada;
      tocarQuando.e = d->episodio;
      tocarQuando.inicio = 0;
      tocarQuando.desde = SDL_GetTicks();
      tocarQuando.entrada = esmaecer_entrada_geracao();
    }
    if (d->imdb[0]) desc_pedir_titulo(d->imdb);
    else desc_pedir_titulo_tmdb(d->tmdb, d->serie ? "tv" : "movie");
  }
}

static void spotAbrir(int voz) {
  static Uint32 ultimo;
  Uint32 t = SDL_GetTicks();
  // Segurar a tecla manda KEYDOWNs separados (ver a AZUL em app_evento): um so abre.
  if (t - ultimo < 400) return;
  ultimo = t;
  if (menu_aberto()) menu_fechar();
  if (ctx_aberto()) return;
#ifdef NV_DESKTOP_UI
  // Desktop types in the Search field; the Spotlight grid is a remote surface.
  (void)voz;
  if (detail_aberto()) detail_fechar();
  if (tela != TELA_BUSCA) menu_ir(MENU_BUSCAR);
  SDL_StartTextInput();
  return;
#endif
  spot_abrir(voz);
}
// Pessoa do TMDB esperando a pagina do titulo dela chegar (ver SPOT_PESSOA).
// Vale SPOT_PESSOA_PRAZO_MS: um titulo que chegue depois disso e outro pedido.
#define SPOT_PESSOA_PRAZO_MS 20000u
static SpotPedido spotPessoaDepois;
static Uint32 spotPessoaDesde;
// Abre a filmografia da pessoa: do Spotlight e da Busca (busca_pediu_pessoa).
static void abrirPessoa(const SpotPedido *pp) {
  SpotPedido p = *pp;
  // A pagina do titulo de onde a pessoa veio, com a filmografia por cima.
  if (p.indice >= 0) {
    if (abrirPorIndice(p.indice)) detail_mostrar_pessoa(p.tmdb, p.nome, p.arte);
    return;
  }
  // Pessoa do TMDB (spotpessoa.h): a filmografia mora na pagina de um
  // titulo, entao abre a do primeiro titulo pelo qual ela e conhecida.
  // No catalogo ja abre agora; fora dele a descoberta busca o meta e
  // trocaDeTituloSeSolicitada mostra a pessoa quando a pagina abrir.
  { int i, idx = -1;
    for (i = 0; i < cat_n() && idx < 0; i++) {
      const CatItem *ci = cat_item(i);
      if (ci && ci->tmdb == p.tituloTmdb && strcmp(ci->tipo, "channel")) idx = i;
    }
    if (idx >= 0) {
      if (abrirPorIndice(idx)) detail_mostrar_pessoa(p.tmdb, p.nome, p.arte);
    }
    else if (p.tituloTmdb > 0) {
      spotPessoaDepois = p;
      spotPessoaDesde = SDL_GetTicks();
      desc_pedir_titulo_tmdb(p.tituloTmdb, p.tituloTipo);
    } }
}
// O que a pessoa escolheu no Spotlight, ja com a caixa fechada.
// CANAL GUARDADO (lembrete, busca, ultimo canal) cujo add-on mudou de endereco
// enquanto o guia nao tinha lista: espera a lista dizer a base nova. Vale para
// a tela em que foi pedido; sair dela, trocar de canal ou de perfil cancela.
// Renovar o token zera o guia (perfilAbrirSessao): o pedido e do mesmo dono,
// entao a carga e o prazo recomecam.
#define CANAL_ESPERA_MS 12000u
static struct {
  int ativo, tela, ficha, player;
  Uint32 desde;
  uint64_t sessao, guia;   // quem pediu; a sessao do guia que esta carregando
  char id[80], nome[140], base[NV_ADDON_URL_MAX], noAr[80];
} canalEspera;
// 1 = `it` pronto para tocar, 0 = nao existe, -1 = esperando a lista.
static int canalGuardado(const char *id, const char *nome, const char *base, CatItem *it) {
  canalEspera.ativo = 0;
  int espera = guia_canal_espera_lista(id, nome, base, 1);
  if (espera < 0) { glem_aviso_curto(i18n("Indisponível agora")); return 0; }
  if (!espera) return guia_item_do_canal(id, nome, base, it);
  canalEspera.ativo = 1;
  canalEspera.tela = tela;
  canalEspera.ficha = detail_aberto();
  canalEspera.player = player_aberto();
  canalEspera.desde = SDL_GetTicks();
  canalEspera.sessao = nv_perfil_sessao_ler();
  canalEspera.guia = perfilSessaoAplicada;
  snprintf(canalEspera.id, sizeof canalEspera.id, "%s", id);
  snprintf(canalEspera.nome, sizeof canalEspera.nome, "%s", nome ? nome : "");
  snprintf(canalEspera.base, sizeof canalEspera.base, "%s", base);
  snprintf(canalEspera.noAr, sizeof canalEspera.noAr, "%s", player_id_canal());
  glem_aviso_curto(i18n("Carregando canais…"));
  return -1;
}
static void canalEsperaPasso(Uint32 agora) {
  CatItem it;
  if (!canalEspera.ativo) return;
  if (canalEspera.tela != tela || canalEspera.ficha != detail_aberto() ||
      canalEspera.player != player_aberto() || strcmp(canalEspera.noAr, player_id_canal()) ||
      !nv_perfil_fonte_atual(canalEspera.sessao)) { canalEspera.ativo = 0; return; }
  if (aguardandoFonte == 2) return;
  int recomecar = canalEspera.guia != perfilSessaoAplicada;
  if (recomecar) { canalEspera.guia = perfilSessaoAplicada; canalEspera.desde = agora; }
  int espera = guia_canal_espera_lista(canalEspera.id, canalEspera.nome, canalEspera.base, recomecar);
  if (espera > 0 && (Sint32)(agora - canalEspera.desde) < (Sint32)CANAL_ESPERA_MS) return;
  canalEspera.ativo = 0;
  if (!espera && guia_item_do_canal(canalEspera.id, canalEspera.nome, canalEspera.base, &it) &&
      appLiveTvPermitida() && g5ui_check_channel(&it)) {
    if (player_mini_ativo()) player_fechar_mini();
    tocarCanal(&it);
  } else glem_aviso_curto(i18n("Indisponível agora"));
}

static void spotAbrirPedido(SpotPedido p) {
  switch (p.tipo) {
    case SPOT_TITULO:
      abrirPorIndice(p.indice);
      break;
    case SPOT_PESSOA:
      abrirPessoa(&p);
      break;
    case SPOT_COLECAO: {
      const ColFolder *f = col_folder(p.indice);
      if (f) { detail_fechar(); vertudo_colecao(f); }
      break; }
    case SPOT_CATALOGO: {
      const CatFileira *cf = cat_fileira(p.indice);
      if (cf && cf->base[0]) { detail_fechar(); vertudo_abrir(cf->base, cf->tipo, cf->catId, cf->titulo); }
      break; }
    case SPOT_ADDONS:
      detail_fechar();
      addonsui_abrir();
      trocarTela(TELA_ADDONS);
      break;
    case SPOT_GUIA:
      if (tela != TELA_AJUSTES) { ajustes_abrir_no_guia(0); abrirTelaFilha(TELA_AJUSTES); menu_definir_destino(MENU_AJUSTES); }
      ajustes_guia_ir(p.indice);
      break;
    case SPOT_AJUSTE:
      detail_fechar();
      ajustes_abrir_opcao(p.indice);
      if (tela == TELA_AJUSTES) ajustes_iniciar();
      else abrirTelaFilha(TELA_AJUSTES);
      menu_definir_destino(MENU_AJUSTES);
      break;
    case SPOT_CANAL: {
      CatItem it;
      if (aguardandoFonte != 2 && canalGuardado(p.id, p.nome, p.base, &it) > 0) tocarCanal(&it);
      break; }
    default: break;
  }
  printf("[spotlight] escolheu tipo=%d\n", p.tipo);
  fflush(stdout);
}

static void spotAtender(void) {
  SpotPedido p;
  if (spot_pediu(&p)) spotAbrirPedido(p);
}

static void guiaAtender(void) {
  if (tela != TELA_AJUSTES) return;
  switch (ajustes_pediu_tela()) {
    case AJ_TELA_GUIA_TV: abrirTelaFilha(TELA_GUIA); menu_definir_destino(MENU_GUIA); break;
    case AJ_TELA_BIBLIOTECA: abrirTelaFilha(TELA_BIBLIOTECA); menu_definir_destino(MENU_BIBLIOTECA); break;
    case AJ_TELA_AGENDA: abrirTelaFilha(TELA_AGENDA); menu_definir_destino(MENU_AGENDA); break;
    case AJ_TELA_EXPLORAR: abrirTelaFilha(TELA_EXPLORAR); menu_definir_destino(MENU_EXPLORAR); break;
    case AJ_TELA_PERFIL: abrirTelaFilha(TELA_PERFIL); menu_definir_destino(MENU_PERFIL); break;
    default: break;
  }
}

int app_no_login(void) { return tela == TELA_LOGIN; }

int app_na_home(void) {
  return tela == TELA_HOME && homePronta && !player_aberto() && !detail_aberto() &&
         !novidades170_aberto() && !novidades180_aberto() && !novidades20_aberto() &&
         !novcartao_aberto() && !resolver_aberto() && !comecar_aberto() && !calibra_aberta() && !dicascontrole_ocupado();
}

// ONDE A AZUL/CH+ ABRE O PAINEL DE SALVOS/AVISOS (dono, 04/10: "tem que dar
// para abrir as notificacoes e a sidebar social da parte de titulos tambem e em
// outros lugares"). Antes so na Home. Agora tambem na pagina do titulo (e a
// ficha da pessoa, que vive nela), "Ver tudo"/colecao e nas telas de menu
// (Explorar, Busca, Biblioteca, Perfil, Social, Add-ons, Plugins, Agenda).
// Nunca sobre o player, o guia, Ajustes ou diagnosticos, e nunca com uma
// folha/menu do cartaz por cima: elas tem a tecla. A tecla "S" de teclado de
// Mac nao vale com um campo de texto ativo (e a letra, nao a AZUL).
static int azulPodeAbrirSalvos(const SDL_Event *e) {
  if (player_aberto() || player_mini_ativo() || menu_aberto() || ctx_aberto() ||
      faixas_aberta() || episodios_aberto() || stream_folha_aberta() ||
      guia_overlay_aberta() || pessoas_aberto() || recomenda_aberta() || recenviar_aberto() ||
      travaui_aberta() || companionui_aberta() || grupoui_aberta() || home_sair_modal_aberto())
    return 0;
  // So no teclado de verdade (Mac/desktop). No Android a AZUL, o CH+ e o
  // MENU/BOOKMARK CHEGAM como "s" (NuvioActivity/main.c) e o SDL pode deixar o
  // text input ligado: a regra recusava o atalho e o CH+ parou de abrir a ilha.
#ifndef NV_ANDROID
  if (e->key.keysym.sym == SDLK_s && e->key.keysym.scancode != NV_SCANCODE_BLUE &&
      SDL_IsTextInputActive()) return 0;
#endif
  switch (tela) {
    case TELA_HOME: case TELA_EXPLORAR: case TELA_BUSCA: case TELA_BIBLIOTECA:
    case TELA_PERFIL: case TELA_DIARIO: case TELA_SOCIAL: case TELA_ADDONS: case TELA_PLUGINS:
    case TELA_AGENDA: return 1;
    default: return 0;
  }
}

// Abre/fecha o painel de Salvos+Avisos pelo caminho da AZUL. `comModal` 0 e o
// "Cima na pagina do titulo": abre direto, sem o modal de cartao da ilha.
/* I1-02/F-04: o pedido do Sense recolhido na pilula do relogio. Qualquer
 * gesto que abriria o relogio (OK, AZUL/CH+, clique) abre a RESPOSTA: lista
 * de titulos no Explorar, o resto no overlay (pensando = Cancelar pedido,
 * erro = Tentar de novo). Devolve 1 quando atendeu. */
/* I1-02: a pilula mostra «OK» fora do player: na Home e na pagina do
 * titulo (o pedido pode nascer nela). Folhas, menus e o player sao donos da
 * tecla. */
// Roteiro "tocar <arquivo>": arquivo local no player sobre o 1o item do
// catalogo, so com o roteiro em "semrede" (nada sai para a conta; o progresso
// fica na copia de dados da prova). Estados do Sense no player (I2-04).
int roteiro_sem_rede(void) __attribute__((weak));
int roteiro_pediu_trocar_perfil(void) __attribute__((weak));
void app_roteiro_tocar(const char *url) {
  if (!url || !url[0] || !roteiro_sem_rede || !roteiro_sem_rede()) return;
  player_abrir(0, url);
  trocarTela(TELA_PLAYER);
}
int app_home_recebe_teclas(void);
static int ilhaPodeReceberOk(void) {
  if (app_home_recebe_teclas()) return 1;
  return detail_aberto() && !player_aberto() && !player_retido() && !ctx_aberto() && !menu_aberto() &&
         !spainel_aberto() && !ilha_modal_aberto() && !teclado_aberto() && !avisos_aberto() &&
         !faixas_aberta() && !episodios_aberto() && !stream_folha_aberta() && !central_aberta();
}
static int abrirSenseDaIlha(void) {
  int est = senseui_ilha_estado(NULL, 0);
  if (est < 1 || est > 3 || senseui_aberto()) return 0;
  if (spainel_ilha_abrir()) return 1;   // o pedido e da Dock: a resposta cresce nela
  if (est == 2) {
    char tit[160]; int idx[14];
    int n = senseui_ilha_resposta_titulos(tit, sizeof tit, idx, 14);
    if (n > 0) {
      GfxRect o = ilha_relogio_repouso();
      senseui_ilha_consumir();
      if (spainel_aberto()) spainel_fechar();
      trocarTela(TELA_EXPLORAR); menu_definir_destino(MENU_EXPLORAR);
      explorar_abrir_resposta(tit, idx, n, o);
      return 1;
    }
  }
  if (spainel_aberto()) spainel_fechar();
  senseui_abrir(0);
  return 1;
}
static void alternarSalvos(int comModal) {
  if (abrirSenseDaIlha()) return;
  static Uint32 ultimoToque;
  Uint32 agoraTecla = SDL_GetTicks();
  float ix, iy, iw, ih;
  if (agoraTecla - ultimoToque < 400) return;   // repeticao do firmware
  ultimoToque = agoraTecla;
  if (spainel_aberto()) spainel_fechar();
  else if (comModal && !layout_tv_ativo() && (ilha_cartao_na_tela() || ilha_atividade_expansivel()) && ilha_modal_abrir()) {}
  else if (ajustes_relogio_ligado() && ilha_rect(&ix, &iy, &iw, &ih)) spainel_abrir_de(ix, iy, iw, ih);
  else spainel_abrir();
}

// OK NA ILHA DE AMIGOS DA PAGINA DO TITULO (detail.c): o mesmo painel da tecla
// azul (nascendo da ilha do relogio quando ela esta na tela), ja na aba
// Atividade e no primeiro evento de amigo daquele titulo.
static void abrirSocialNoTitulo(const char *imdb) {
  float ix, iy, iw, ih;
  if (!spainel_aberto()) {
    if (ajustes_relogio_ligado() && ilha_rect(&ix, &iy, &iw, &ih)) spainel_abrir_de(ix, iy, iw, ih);
    else spainel_abrir();
  }
  spainel_abrir_titulo(imdb);
}

// O circular "Explorar" da pagina do titulo: a pagina fecha e a toca do coelho
// comeca nele. Voltar no primeiro degrau da toca pede a pagina de volta
// (explorar_pediu_abrir), com a grade de climas por baixo.
static void abrirExplorarNoTitulo(void) {
  MapaObra o;
  if (!mapa_obra_do_catalogo(detail_indice(), &o)) return;
  detail_fechar_seco();
  trocarTela(TELA_EXPLORAR);
  menu_definir_destino(MENU_EXPLORAR);
  explorar_abrir_titulo(&o);
}

// Entrada isolada do selo do Farol (FAROL46B): tema e genero abrem a toca ja
// filtrada pelo fio que o selo carrega; sem fio cai no caminho generico. O
// tipo do selo viaja com o fio: no Mapa, genero nao vira palavra-chave
// (FAROL46C). Fora dos trechos reservados urlCanalRota/retentarCanal/watchdog.
static void abrirExplorarSelo(int seloTipo, const char *seloFio, int32_t seloId) {
  MapaObra o;
  if ((!seloFio || !seloFio[0]) && (seloTipo != FP_SELO_GENERO || seloId <= 0)) {
    abrirExplorarNoTitulo();
    return;
  }
  if (!mapa_obra_do_catalogo(detail_indice(), &o)) return;
  detail_fechar_seco();
  trocarTela(TELA_EXPLORAR);
  menu_definir_destino(MENU_EXPLORAR);
  explorar_abrir_titulo_selo(&o, seloFio, seloTipo == FP_SELO_GENERO,
                             seloTipo == FP_SELO_GENERO ? (long)seloId : 0L);
}

// Foco por controle na ilha: cada pagina pede somente ao ultrapassar seu
// proprio topo. A geometria do ultimo desenho nao decide quem possui a tecla.
static int relogioCabe(void);
static int relogioCamadaAberta(void);
static struct {
  int ativo, okArmado, azulArmado, soAviso, detalhe, colecao, mobile;
  SDL_Keycode devolverTecla;
  Tela tela;
  NvPerfilSessao sessao;
  char imdb[160], tipo[32];
} relogioFoco;

static int relogioFocoMobile(void) {
#ifdef NV_TOUCH_UI
  return layout_modo_mobile();
#else
  return 0;
#endif
}
#ifdef NV_SHOT_HOOKS
// Capturas (Fluxo 02): PRE-CONDICAO de sessao — usuario logado, perfil escolhido
// e Home pronta — para o roteador real da ilha do relogio. So isto muda.
static int shotSessaoPronta;
void app_shot_sessao_pronta(void) { shotSessaoPronta = 1; homePronta = 1; }
#endif
// A PILULA LIVRE: sessao pronta e nenhuma camada por cima. Vale para o aviso
// interativo nela, com o relogio ligado ou nao em Ajustes.
static int ilhaPilulaLivre(void) {
  int sessaoPronta = mnAppPronto();
#ifdef NV_SHOT_HOOKS
  sessaoPronta = sessaoPronta || shotSessaoPronta;
#endif
  return relogioCabe() && sessaoPronta &&
      tela != TELA_LOGIN && tela != TELA_ESCOLHA_PERFIL &&
      !player_aberto() && !player_mini_ativo() && !menu_aberto() &&
      !spainel_aberto() && !central_aberta() && !ilha_modal_aberto() &&
      !registro_aberto() && !registro_envio_aberto() && !estatvivo_aberto() &&
      !spot_aberto() && !teclado_aberto() && !celb_aberto() && !avisos_aberto() &&
      !ctx_aberto() && !faixas_aberta() && !episodios_aberto() &&
      !stream_folha_aberta() && !guia_overlay_aberta() && !relogioCamadaAberta() &&
      !juntosui_cobre_ilha();
}
static int relogioFocoPermitido(void) {
  if (!ajustes_relogio_ligado() || !ilhaPilulaLivre()) return 0;
  if (detail_aberto()) return detail_relogio_navegavel();
  if (tela == TELA_AJUSTES) return ajustes_relogio_navegavel();
  if (tela == TELA_BUSCA) return busca_relogio_navegavel();
  if (tela == TELA_AGENDA && agendaui_menu_aberto()) return 0;
  return 1;
}
// AZUL/CH+ NUM AVISO INTERATIVO SEM O FOCO NO RELOGIO (relogio desligado em
// Ajustes, ou pagina em que ele nao recebe foco): o aviso na pilula livre
// atende o mesmo toque curto.
static int ilhaAvisoAtende(void) {
  return ilha_ok_aviso() && ilhaPilulaLivre() &&
      !(tela == TELA_AGENDA && agendaui_menu_aberto());
}
int app_relogio_em_foco(void) { return relogioFoco.ativo; }
static void relogioFocoLimpar(void) {
  relogioFoco.ativo = 0;
  relogioFoco.azulArmado = 0;
  relogioFoco.soAviso = 0;
  ilha_relogio_focar(0);
  // Um OK ja pressionado continua nosso ate soltar, mesmo se outra camada
  // aparecer: a soltura nao pode confirmar uma escolha nessa nova camada.
}
static int relogioFocoMesmoContexto(void) {
  const CatItem *c = detail_aberto() ? cat_item(detail_indice()) : NULL;
  return relogioFoco.tela == tela &&
      relogioFoco.sessao == nv_perfil_sessao_ler() &&
      relogioFoco.detalhe == detail_aberto() &&
      relogioFoco.colecao == vertudo_aberta() &&
      relogioFoco.mobile == relogioFocoMobile() &&
      !strcmp(relogioFoco.imdb, c ? c->imdb : "") &&
      !strcmp(relogioFoco.tipo, c ? c->tipo : "");
}
static void relogioFocoValidar(void) {
  if (relogioFoco.ativo && (!relogioFocoMesmoContexto() || !relogioFocoPermitido()))
    relogioFocoLimpar();
}
static int relogioFocoPedir(int pedido) {
  const CatItem *c;
  if (!pedido || !relogioFocoPermitido()) return 0;
  c = detail_aberto() ? cat_item(detail_indice()) : NULL;
  relogioFoco.ativo = 1;
  relogioFoco.tela = tela;
  relogioFoco.sessao = nv_perfil_sessao_ler();
  relogioFoco.detalhe = detail_aberto();
  relogioFoco.colecao = vertudo_aberta();
  relogioFoco.mobile = relogioFocoMobile();
  snprintf(relogioFoco.imdb, sizeof relogioFoco.imdb, "%s", c ? c->imdb : "");
  snprintf(relogioFoco.tipo, sizeof relogioFoco.tipo, "%s", c ? c->tipo : "");
  ilha_relogio_focar(1);
  return 1;
}
int senseui_ilha_desfazer(void);
static void relogioFocoAcionar(int acaoIlha) {
  SDL_Event atalho;
  SDL_zero(atalho);
  /* I1-07: com o Feito do Sense na ilha, o OK no relogio desfaz (o Desfazer
     da capsula) em vez de abrir a Dock. */
  if (acaoIlha == ILHA_OK_SALVOS && senseui_ilha_estado(NULL, 0) == 5 && senseui_ilha_desfazer()) return;
  atalho.type = SDL_KEYDOWN;
  atalho.key.keysym.sym = SDLK_s;
  atalho.key.keysym.scancode = NV_SCANCODE_BLUE;
  // O mesmo toque curto de CH+/AZUL: aviso/enquete tem prioridade sobre o
  // cartao de atividade, que por sua vez tem prioridade sobre Salvos.
  if (layout_tv_ativo()) {
    if (acaoIlha == ILHA_OK_CENTRAL) avisos_evento(&atalho);
    else if (acaoIlha == ILHA_OK_SALVOS) alternarSalvos(0);
  } else if (!ilha_evento(&atalho) && !avisos_evento(&atalho)) alternarSalvos(1);
}
static int relogioFocoEvento(const SDL_Event *e) {
  SDL_Keycode k;
  int ok;
  relogioFocoValidar();
  if (okgesto_perdeu_foco(e)) {
    relogioFoco.devolverTecla = 0;
    if (layout_tv_ativo()) { relogioFoco.okArmado = 0; ilha_evento(e); }
    relogioFocoLimpar();
    return 1;
  }
  if (e->type == SDL_MOUSEBUTTONDOWN || e->type == SDL_MOUSEWHEEL ||
      e->type == SDL_FINGERDOWN) {
    relogioFocoLimpar();
    return 0;
  }
  if (e->type != SDL_KEYDOWN && e->type != SDL_KEYUP) return 0;
  k = e->key.keysym.sym;
  if (e->key.keysym.scancode == NV_SCANCODE_BACK || k == SDLK_DELETE ||
      k == SDLK_AC_BACK || k == SDLK_BACKSPACE) k = SDLK_ESCAPE;
  ok = okgesto_id(e);
  // TOQUE CURTO DE AZUL/CH+ NA TV: o mesmo gesto do OK no relogio — o KEYDOWN
  // arma (app_evento, na chamada de relogioFocoPedir + ilha_ok_armar) e o
  // KEYUP solta e aciona a ilha. Antes disto o KEYUP caia na limpeza final e
  // o toque curto nunca abria o modal nem acionava o aviso da vez.
  { int azul = (k == SDLK_s || k == SDLK_PAGEUP) ? (int)k
             : e->key.keysym.scancode == NV_SCANCODE_BLUE ? NV_SCANCODE_BLUE
             : e->key.keysym.scancode == NV_SCANCODE_CH_UP ? NV_SCANCODE_CH_UP : 0;
    if (azul && relogioFoco.azulArmado) {
      if (e->type == SDL_KEYUP && azul == relogioFoco.azulArmado) {
        int acionar = relogioFoco.soAviso ? ilhaAvisoAtende()
                    : relogioFoco.ativo && relogioFocoPermitido();
        int acaoIlha = acionar ? ilha_ok_soltar() : ILHA_OK_CONSUMIDO;
        relogioFoco.azulArmado = 0;
        relogioFoco.soAviso = 0;
        if (!acionar || ilha_modal_aberto() || acaoIlha != ILHA_OK_CONSUMIDO)
          relogioFocoLimpar();
        if (acionar) relogioFocoAcionar(acaoIlha);
        return 1;
      }
      if (e->type == SDL_KEYDOWN && azul == relogioFoco.azulArmado) return 1;   // repete segurando: nosso
    } }
  if (ok && relogioFoco.okArmado) {
    if (e->type == SDL_KEYUP && ok == relogioFoco.okArmado) {
      int acionar = relogioFoco.ativo && relogioFocoPermitido();
      int naTv = layout_tv_ativo();
      int acaoIlha = acionar && naTv ? ilha_ok_soltar() : ILHA_OK_CONSUMIDO;
      relogioFoco.okArmado = 0;
      if (!naTv || !acionar || ilha_modal_aberto() || acaoIlha != ILHA_OK_CONSUMIDO)
        relogioFocoLimpar();
      if (acionar) relogioFocoAcionar(acaoIlha);
    }
    return 1;
  }
  if (k == relogioFoco.devolverTecla && relogioFoco.devolverTecla) {
    if (e->type == SDL_KEYUP) relogioFoco.devolverTecla = 0;
    return 1;
  }
  // Toque so do aviso (sem foco no relogio): outra tecla no meio cancela o
  // gesto e segue para a pagina, que continua dona da navegacao.
  if (relogioFoco.soAviso && e->type == SDL_KEYDOWN) {
    relogioFoco.azulArmado = relogioFoco.soAviso = 0;
    ilha_ok_cancelar();
  }
  if (!relogioFoco.ativo) return 0;
  if (ok) {
    if (e->type == SDL_KEYDOWN && !e->key.repeat) {
      relogioFoco.azulArmado = 0;
      relogioFoco.okArmado = ok;
      if (layout_tv_ativo()) ilha_ok_armar();
    }
    return 1;
  }
  if (k == SDLK_UP) {
    if (e->type == SDL_KEYDOWN && relogioFoco.azulArmado) {
      relogioFoco.azulArmado = 0;
      if (layout_tv_ativo()) ilha_ok_cancelar();
    }
    return 1;
  }
  if (k == SDLK_DOWN || k == SDLK_LEFT || k == SDLK_RIGHT ||
      k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE) {
    if (e->type == SDL_KEYDOWN) {
      relogioFoco.devolverTecla = k;
      relogioFocoLimpar();
    }
    return 1;
  }
  relogioFocoLimpar();
  return 0; // Os atalhos existentes continuam com seus donos.
}
static int relogioPedidoPagina(void) {
  switch (tela) {
    case TELA_EXPLORAR: return explorar_pediu_relogio();
    case TELA_BUSCA: return busca_pediu_relogio();
    case TELA_BIBLIOTECA: return biblioteca_pediu_relogio();
    case TELA_AGENDA: return agendaui_pediu_relogio();
    case TELA_ESPORTES: return esportesui_pediu_relogio();
    case TELA_PERFIL: return perfil_pediu_relogio();
    case TELA_DIARIO: return diarioui_pediu_relogio();
    case TELA_SOCIAL: return amigoperfil_pediu_relogio();
    case TELA_ADDONS: return addonsui_pediu_relogio();
    case TELA_PLUGINS: return pluginsui_pediu_relogio();
    case TELA_AJUSTES: return ajustes_pediu_relogio();
    case TELA_HOME: return home_pediu_relogio();
    default: return 0;
  }
}

#ifdef AJUSTES_TESTE
void app_teste_escolha_perfil(void) {
  tela = TELA_ESCOLHA_PERFIL;
  perfilsel_iniciar();
}
#endif

// O OK CANCELADO DA PAGINA DO TITULO (Fluxo 02): outra tecla com o OK do hero
// descido cancela o gesto; a tecla fisica fica engolida antes de toda camada.
static int okCanceladas[OKGESTO_TECLAS];
static int okCanceladoFiltrar(const SDL_Event *e) {
  int i, id;
  if (okgesto_perdeu_foco(e)) {
    memset(okCanceladas, 0, sizeof okCanceladas);
    if (detail_aberto()) detail_ok_cancelar();
    dethero_nota_soltar_ok();
    rewatchui_confirmar_soltar_ok();
    detmais_soltar_ok();
    return 0;
  }
  if (e->type != SDL_KEYDOWN && e->type != SDL_KEYUP) return 0;
  id = okgesto_id(e);
  if (id) {
    for (i = 0; i < OKGESTO_TECLAS; i++)
      if (okCanceladas[i] == id) { if (e->type == SDL_KEYUP) okCanceladas[i] = 0; return 1; }
    return 0;
  }
  if (e->type == SDL_KEYDOWN && detail_aberto()) {
    int t = detail_ok_tecla_armada();
    if (t) {
      detail_ok_cancelar();
      for (i = 0; i < OKGESTO_TECLAS && okCanceladas[i] && okCanceladas[i] != t; i++) {}
      if (i < OKGESTO_TECLAS && t > 0) okCanceladas[i] = t;
    }
  }
  return 0;
}

static void abrirEstiloPaginaDetalhe(void) {
  detail_fechar();
  ajustes_abrir_no_estilo_pagina();
  if (tela == TELA_AJUSTES) ajustes_iniciar();
  else abrirTelaFilha(TELA_AJUSTES);
  menu_definir_destino(MENU_AJUSTES);
}

static int appLembreteAdiado(void) {
  return travaui_aberta() || travaui_pin_ativo() || g5ui_camada_bloqueante() ||
         companionui_aberta() || home_sair_modal_aberto() ||
         rewatchui_confirmar_aberta() || player_duracao_divergente_aberta() || player_outro_corte_aberta();
}

// A página de Jornadas pode continuar na pilha sob o vídeo. O mesmo
// critério decide visibilidade, prioridade do controle e avanço do aviso.
static int conquistasEmPrimeiroPlano(void) {
  return emblemaDaTrilha || (!detail_aberto() && !desc_titulo_buscando() && !player_visivel());
}

static int celebracaoCoberta(void) {
  return ilha_janela_suspensa() || registro_aberto() || tela == TELA_LOGIN || tela == TELA_ESCOLHA_PERFIL ||
         (conquistas_aberto() && conquistasEmPrimeiroPlano()) || trilhas_aberta() ||
         (player_aberto() && !player_visivel()) || travaui_aberta() ||
         travaui_transicao_ativa() || companionui_aberta() || pessoas_aberto() ||
         grupoui_visivel() || recenviar_aberto() || recomenda_aberta() || musicaui_visivel();
}

// TRABALHO QUE PODE ESPERAR A MAO PARAR. Aplicar um ciclo de sync, ou montar as
// recomendacoes da Home do Android, toma dezenas de ms do fio de desenho: no meio
// de uma rolagem e um tranco. Espera meio segundo sem tecla, com um teto para nao
// ficar para sempre atras de quem navega sem parar.
#define MAO_PARADA_MS 600u
#define MAO_TETO_MS  5000u
static Uint32 maoEm;
// A ultima tecla apertada de novo: segurar repete o KEYDOWN, e ha controle que
// nao marca a repeticao.
static Uint32 teclaNovaEm;
static SDL_Keycode teclaPresa;
static void teclaNotar(const SDL_Event *e) {
  if (e->type == SDL_KEYUP) teclaPresa = 0;
  if (e->type != SDL_KEYDOWN) return;
  maoEm = SDL_GetTicks();
  if (!e->key.repeat && e->key.keysym.sym != teclaPresa) teclaNovaEm = maoEm;
  teclaPresa = e->key.keysym.sym;
}
static Uint32 pnOkEm;   // o ultimo OK: a placa em foco afunda (padrao_nuvio.h)
static int maoParada(Uint32 *ultimo, Uint32 agora) {
  // (Sint32): `agora` e o do inicio do quadro e a tecla pode ser mais nova.
  if (maoEm && (Sint32)(agora - maoEm) < (Sint32)MAO_PARADA_MS && agora - *ultimo < MAO_TETO_MS) return 0;
  *ultimo = agora;
  return 1;
}

// O OK DO PERFIL ESPERA O BOTAO AFUNDAR (docs/motion/README.md: 130 ms). O apertar e
// o soltar ficam guardados e saem juntos, na ordem. Outra tecla no meio solta os dois
// na hora: nada se perde e quem digita rapido nao espera.
static struct { SDL_Event e[2]; int n, soltando; Uint32 em; } okEspera;
static int okEsperaAqui(void) {
  if (ajustes_animacoes_reduzidas() || pn_fora || teclado_aberto() || ilha_modal_visivel() || menu_aberto() || player_aberto()) return 0;
  if (conquistas_aviso_aberto() || conquistas_toque_proprio()) return 0;
  return tela == TELA_PERFIL || tela == TELA_DIARIO || tela == TELA_SOCIAL || tela == TELA_CACA || pessoas_aberto() || grupoui_aberta();
}
static void okEsperaSoltar(void) {
  int n = okEspera.n;
  if (!n) return;
  okEspera.n = 0; okEspera.soltando = 1;
  for (int i = 0; i < n; i++) app_evento(&okEspera.e[i]);
  okEspera.soltando = 0;
}
static int okEsperaPegar(const SDL_Event *e) {
  int tecla = e->type == SDL_KEYDOWN || e->type == SDL_KEYUP;
  int ok = tecla && (e->key.keysym.sym == SDLK_RETURN || e->key.keysym.sym == SDLK_KP_ENTER || e->key.keysym.sym == SDLK_SELECT);
  if (okEspera.soltando) return 0;
  if (okEspera.n) {
    if (ok && e->type == SDL_KEYDOWN && e->key.repeat) return 1;
    if (ok && e->type == SDL_KEYUP && okEspera.n == 1) { okEspera.e[okEspera.n++] = *e; return 1; }
    if (tecla || e->type == SDL_MOUSEBUTTONDOWN || e->type == SDL_WINDOWEVENT || e->type == SDL_APP_WILLENTERBACKGROUND) okEsperaSoltar();
  }
  if (!ok || e->type != SDL_KEYDOWN || e->key.repeat || !okEsperaAqui()) return 0;
  okEspera.e[0] = *e; okEspera.n = 1; okEspera.em = SDL_GetTicks();
  return 1;
}

void app_evento(const SDL_Event *e) {
  if (e && e->type != SDL_KEYUP && e->type != SDL_WINDOWEVENT && !spainel_aberto()) spainel_entrada_fora();
  // Letras no campo da sala precedem os atalhos globais do player.
  if (e && juntosui_digitando() && (e->type == SDL_TEXTINPUT ||
      (e->type == SDL_KEYDOWN && !(e->key.keysym.mod & (KMOD_GUI | KMOD_CTRL)) &&
       ((e->key.keysym.sym >= 32 && e->key.keysym.sym < 127) || e->key.keysym.sym == SDLK_BACKSPACE))) &&
      juntosui_evento_sdl(e)) return;
  if (!okEspera.soltando) {
    teclaNotar(e);
    if (e->type == SDL_KEYDOWN && !e->key.repeat &&
        (e->key.keysym.sym == SDLK_RETURN || e->key.keysym.sym == SDLK_KP_ENTER || e->key.keysym.sym == SDLK_SELECT)) pnOkEm = maoEm;
  }
  if (okEsperaPegar(e)) return;
  if (e->type == SDL_KEYDOWN && (e->key.keysym.sym == SDLK_LEFT || e->key.keysym.sym == SDLK_RIGHT))
    modal21_botao_seta(e->key.keysym.sym == SDLK_LEFT ? -1 : 1);
  ilha_ciclo_evento(e);
  // A janela pode parar de receber quadros antes da próxima atualização.
  if (ilha_janela_suspensa()) conquistas_aviso_suspender(1);
  // Fluxo 10 (M8): perda de foco da janela / segundo plano cancela pressao de OK.
  if ((e->type == SDL_WINDOWEVENT &&
       (e->window.event == SDL_WINDOWEVENT_FOCUS_LOST ||
        e->window.event == SDL_WINDOWEVENT_HIDDEN ||
        e->window.event == SDL_WINDOWEVENT_MINIMIZED)) ||
      e->type == SDL_APP_WILLENTERBACKGROUND) {
    juntosui_cancelar_pressao_foco();
    if (grupoui_aberta()) grupoui_evento_sdl(e);
  }
  // OK segurado no Login e um gesto so ate o KEYUP, em qualquer tela
  // (okgesto.h). PRIMEIRO de tudo: nenhum atalho ou painel abaixo pode comer
  // o KEYUP ou o aviso de perda de foco que soltam o gesto.
  if (companionui_gesto(e)) return;
  if (spainel_gesto(e)) return;
  if (amigoperfil_gesto(e) || pessoas_gesto(e)) return;
  if (conquistas_aviso_ok_retido(e)) return;
  { static OkGesto okLogin;
    if (okgesto_filtrar(&okLogin, e, tela == TELA_LOGIN ? (int)TELA_LOGIN : -1, (int)tela))
      return;
    if (okCanceladoFiltrar(e)) return;
    // O Comecar segue o mesmo gesto para o OK e o Back, antes do teclado da TV
    // e do cartao do celular que ele hospeda (comecar.h).
    if (comecar_gesto(e)) return;
    if (perfilsel_gesto(e, tela == TELA_ESCOLHA_PERFIL)) return;
    // MINIMIZED so chega aqui para soltar o gesto (main.c): nada mais o via.
    if (e->type == SDL_WINDOWEVENT && e->window.event == SDL_WINDOWEVENT_MINIMIZED) return; }
#ifdef NV_TPK
  // O host entrega o ciclo em appEsperaVez sem superfície GL corrente.
  // A suspensão e o cancelamento dos gestos acima independem do desenho.
  if (e->type == SDL_APP_WILLENTERBACKGROUND || e->type == SDL_APP_DIDENTERFOREGROUND) return;
#endif
#ifdef NV_ANDROID
  if (e->type == SDL_APP_WILLENTERBACKGROUND)
    android_tv_home_agora(tela != TELA_LOGIN && tela != TELA_ESCOLHA_PERFIL);
#endif
  // Quem ja pegou o controle nao quer que o app troque de tela sozinho: a
  // primeira tecla na Home cancela o "Abrir tocando" desta abertura.
  if (e->type == SDL_KEYDOWN && !mnAbriu && mnAppPronto()) mnAbriu = 1;
#ifdef NV_DESKTOP_UI
  if (e->type == SDL_KEYDOWN && (e->key.keysym.mod & (KMOD_GUI | KMOD_CTRL)) && !teclado_aberto() && !player_aberto()) {
    if (e->key.keysym.sym == SDLK_b) { if (!e->key.repeat) menu_desktop_alternar(); return; }
    if (e->key.keysym.sym == SDLK_COMMA) {
      if (detail_aberto()) detail_fechar();
      if (tela != TELA_AJUSTES) menu_ir(MENU_AJUSTES);
      menu_fechar(); return;
    }
    if (e->key.keysym.sym == SDLK_f) {
      if (detail_aberto()) detail_fechar();
      if (tela != TELA_BUSCA) menu_ir(MENU_BUSCAR);
      menu_fechar(); SDL_StartTextInput(); return;
    }
  }
#endif
  if (musicaui_visivel()) {
    if (e->type == SDL_APP_WILLENTERBACKGROUND || e->type == SDL_APP_TERMINATING || e->type == SDL_QUIT)
      musicaui_fechar();
    else if (e->type == SDL_KEYDOWN || e->type == SDL_KEYUP) {
      musicaui_evento(e); return;
    }
  }
  static int backRetido;
  static Uint32 backUltimo;
  // Guard before any sheet/panel consumes Back. Flagged repeats are always held;
  // only a non-repeat after 1.5 s of silence recovers from a lost keyup.
  if ((e->type == SDL_KEYDOWN || e->type == SDL_KEYUP) && nv_tecla_voltar(e)) {
    Uint32 agora = SDL_GetTicks();
    if (e->type == SDL_KEYUP || !player_aberto()) backRetido = 0;
    else {
      int retido = e->key.repeat || (backRetido && agora - backUltimo < 1500u);
      backRetido = 1;
      backUltimo = agora;
      if (retido) return;
    }
  }
  // A-13. Só a primeira confirmação ou volta da Platina visível pode
  // preceder as camadas interativas. A segunda chega ao seu destinatário.
  if (conquistas_aviso_aberto()) {
    conquistas_aviso_suspender(celebracaoCoberta());
    if (conquistas_aviso_evento(e)) return;
  }
  // Measurement anchors: only with perf enabled and an authenticated profile.
  // D-pad scrolling still follows the real screen handlers.
  if (perftv_enabled && e->type == SDL_KEYDOWN && !e->key.repeat &&
      login_concluido() && perfilsel_concluido()) {
    SDL_Keycode k = e->key.keysym.sym;
    if (k == SDLK_F1 && !player_aberto()) {
      menu_fechar(); ctx_abrir_sessao(); estatvivo_fechar();
      detail_fechar_seco(); vertudo_fechar_seco();
      trocarTela(TELA_HOME); home_ir_topo(); return;
    }
    if (k == SDLK_F2 && !player_aberto()) {
      detail_fechar_seco(); vertudo_perf_cycle(); return;
    }
    if (k == SDLK_F3 && !player_aberto() && detail_aberto()) {
      // Waiting overlay only: never selects a source or starts playback.
      int i = detail_indice();
      if (i >= 0) { player_abrir(i, NULL); trocarTela(TELA_PLAYER); }
      return;
    }
    if (k == SDLK_F4 && app_na_home()) { home_perf_style_menu(); return; }
    if (k == SDLK_F11 && !player_aberto()) {
      menu_fechar(); detail_fechar_seco(); vertudo_fechar_seco();
      trocarTela(TELA_AJUSTES); return;
    }
    if (k == SDLK_F12 && player_aberto()) { estatvivo_abrir(); return; }
  }
  if (e->type == SDL_QUIT) { retomamorna_cancelar(); sair = 1; return; }
  // Minha noite: a folha do OK e modal enquanto esta aberta, e o CH+/- sai do
  // canal mesmo com a tela de fonte por cima (canal que nao abre tambem zapeia).
  if ((mnOferta || mnTeclaCanal(e)) && mnEvento(e)) return;
  if (dicascontrole_ocupado()) { dicascontrole_evento(e); return; }
  if (salaui_evento(e)) return;
  if (rewatchui_aberta()) { rewatchui_evento(e); return; }
  if (farolgostoui_aberto()) { farolgostoui_evento(e); return; }
  if (farolcompara_aberto()) { farolcompara_evento(e); return; }
  ilhacart_validar_identidade();
  // Qualquer gesto da pessoa: a atividade ao vivo da ilha conta 30 min daqui.
  if (e->type == SDL_KEYDOWN || e->type == SDL_MOUSEBUTTONDOWN || e->type == SDL_MOUSEWHEEL) {
    ilhacart_tecla(SDL_GetTicks());
    dormiu_tecla();   // "Pegou no sono": qualquer gesto fecha o vao sem tecla
  }
  if (player_aberto()) {
    switch (e->type) {
      case SDL_KEYDOWN: case SDL_MOUSEBUTTONDOWN: case SDL_MOUSEBUTTONUP: case SDL_MOUSEWHEEL:
      case SDL_FINGERDOWN: case SDL_FINGERMOTION: case SDL_FINGERUP:
      case SDL_CONTROLLERBUTTONDOWN: case SDL_JOYBUTTONDOWN: case SDL_JOYHATMOTION:
        pausao_activity(); break;
      default: break;
    }
  }
  if (relogioFocoEvento(e)) return;

  // A explicacao de primeira abertura bloqueia o restante da interface ate
  // ser reconhecida ou fechada. Ela aparece na Home, mas pertence ao fluxo de
  // Diagnostico e por isso precisa vir antes de qualquer atalho global.
  if (diagnostico_intro_aberto()) {
    diagnostico_intro_evento(e);
    return;
  }

  // O PAINEL DE LOG VEM ANTES DE TUDO, inclusive do login.
  //
  // Ele e uma ferramenta de diagnostico, e o momento em que mais se precisa
  // dela e justamente aquele em que o app esta preso numa tela — o travamento
  // que motivou o painel DOM do Tizen aconteceu NO LOGIN. Roteado depois do
  // login, a tecla vermelha nao chegaria ali e o painel seria inutil onde ele
  // mais importa. Enquanto aberto ele engole todo o teclado, incluindo o KEYUP
  // do toque que o abriu ou fechou (ver a nota da armadilha em registro.c).
#ifdef NV_ANDROID
  // O Info do controle Android chega como F9 (o painel de registro). Com a
  // folha de fontes aberta ele e dos DETALHES DA FONTE (#355); o registro
  // continua na tecla vermelha / Ajustes, e aberto ele ainda fecha o painel.
  if (e->type == SDL_KEYDOWN && e->key.keysym.sym == SDLK_F9 && stream_folha_aberta() &&
      !registro_aberto()) { stream_folha_evento(e); return; }
#endif
  if (player_aberto() && !stream_folha_aberta() && !faixas_aberta() &&
      !central_aberta() && !registro_aberto() && playinfo_event(e)) return;
  if (registro_evento(e)) return;
  // O painel de envio do registro (Ajustes > Enviar registro, ou o "Enviar
  // agora" do painel): modal, come o teclado enquanto aberto.
  if (registro_envio_evento(e)) return;
  // A CALIBRACAO recebe as teclas quando e ela que esta na tela, na mesma regra
  // de app_desenhar: antes das camadas que ela cobre, e nunca sob o player.
  if (calibra_aberta() && !player_aberto()) { calibra_evento(e); return; }
  if (companionui_aberta()) {
    if (!celularesPermitidos()) companionui_fechar_imediato();
    else if (tela == TELA_PERFIL && perfil_celulares_abertos()) perfil_evento(e);
    else companionui_evento(e);
    return;
  }
  if (grupoui_aberta()) {
    if (!grupoNaSessaoAtual()) {
      fecharGrupo();
      return;
    }
    if (grupoui_evento_sdl(e)) {
      if (!grupoui_aberta() && e->type == SDL_KEYDOWN && nv_tecla_voltar(e))
        voltarGrupo();
      return;
    }
  }
  // A CENTRAL DE CONTROLE (central.h, CH+ segurado) e uma camada: aberta, come
  // o teclado todo, por cima do player, das folhas e das ilhas.
  // A CENTRAL DE CONTROLE e o NUVIO SENSE OVERLAY (central.h / senseui.h):
  // abertos, comem o teclado todo por cima do player, das folhas e das ilhas.
  if (!senseui_aberto() && spainel_ilha_evento(e)) return;   // a Dock espera na pilula
  // I1-02: com uma resposta pronta recolhida na pilula, um OK NOVO na Home
  // reabre a resposta (e nao dispara a ficha sob o foco).
  if (!senseui_aberto() && e->type == SDL_KEYDOWN && !e->key.repeat &&
      (e->key.keysym.sym == SDLK_RETURN || e->key.keysym.sym == SDLK_KP_ENTER) &&
      ilhaPodeReceberOk() && senseui_ilha_estado(NULL, 0) == 2) {
    abrirSenseDaIlha();   /* F-04: titulos no Explorar, o resto no overlay */
    return;
  }
  if (senseui_aberto()) {
    senseui_evento(e);
    if (senseui_voltou_dock()) {
      spainel_retomar_sense();
      if (senseDockPedido == SP_SENSE_PERGUNTAS) spainel_sense_voltou_perguntas(senseui_guiada_resultado());   /* I1-08 */
      senseDockPedido = SP_SENSE_NADA;
    }
    return;
  }
  if (central_aberta()) { central_evento(e); return; }
  // WATCH TOGETHER (juntosui.h): a folha, o cartao da sala, a pergunta de
  // sair e a regua de reacoes sao camadas; e o OK segurado no player e dela.
  // Durante o fecho 180 × g0, a Pergunta descarta as teclas até o fim.
  if (eventoTrava(e)) return;
  if (juntosui_evento_sdl(e)) return;
  // Statistics owns input while focused. UP enters a pinned panel; Back/DOWN
  // return to the player. OK resizes, LEFT/RIGHT move it, UP unpins.
  // Com uma folha/aviso/overlay de pe ou foco no player que usa CIMA (barra,
  // "Pular abertura"), so o painel ABERTO come o teclado: o CIMA que o
  // focaria fica de quem esta na frente (a folha mora mais abaixo nesta fila).
  if (estatvivo_evento(e, faixas_aberta() || episodios_aberto() || stream_folha_aberta() ||
                        guia_overlay_aberta() || avisos_aberto() || player_cima_dele())) return;
  // O MODAL DA ILHA (ilha.h) e uma camada: aberto, come o teclado todo.
  if (ilha_evento(e)) return;
  // Na busca de pessoa em primeiro plano, S e texto. AZUL e CH+ continuam atalhos.
  if (layout_tv_ativo() && e->type == SDL_KEYDOWN && !e->key.repeat &&
      ((e->key.keysym.sym == SDLK_s &&
        !(conquistas_editando_pessoa() && !trilhas_aberta() &&
          (emblemaDaTrilha || (!detail_aberto() && !desc_titulo_buscando() && !player_visivel())))) ||
       e->key.keysym.sym == SDLK_PAGEUP ||
       e->key.keysym.scancode == NV_SCANCODE_BLUE || e->key.keysym.scancode == NV_SCANCODE_CH_UP) &&
      ilha_ok_tem_acao()) {
    // Mesmo gesto do OK no relogio: armado aqui, solto no KEYUP por
    // relogioFocoEvento — um toque curto abre o modal/aciona o aviso. Sem o
    // foco no relogio (desligado em Ajustes), so o aviso interativo atende.
    int soAviso = !relogioFocoPedir(1);
    if (!soAviso || ilhaAvisoAtende()) {
      relogioFoco.azulArmado = e->key.keysym.sym == SDLK_s || e->key.keysym.sym == SDLK_PAGEUP
                             ? (int)e->key.keysym.sym : e->key.keysym.scancode;
      relogioFoco.soAviso = soAviso;
      ilha_ok_armar();
      return;
    }
  }
  // A CENTRAL DE AVISOS vem logo depois do painel de log: com o toast na tela
  // AZUL/CH+ abrem a lista, e com a lista aberta ela come o teclado. Fora
  // desses dois estados ela nao toca em nada (ver avisos.h).
  if (avisos_evento(e)) return;
  // O CARTAO DO LEMBRETE DE PROGRAMA, em qualquer tela: com ele de pe as
  // setas laterais, o OK e o Voltar sao dele (ver guialembrete.h).
  // Durante PIN/confirmacao (trava ou Guia), o lembrete fica adiado e nunca
  // rouba teclas da camada bloqueante.
  if (!appLembreteAdiado() && glem_evento(e)) return;
  // O CARTAO DO CELULAR (celbotao.h), aberto de qualquer campo de texto: come
  // o teclado todo ate fechar.
  if (pecatv_evento(e)) return;
  if (celb_evento(e)) return;
  if (aioui_aberto()) { aioui_evento(e); return; }
  // A TRILHA (2.1), aberta pelas Conquistas ou pelo Detalhe: tela inteira,
  // antes das Conquistas, que a chamam. Voltar fecha e devolve a tela de baixo.
  if (trilhas_aberta()) { trilhas_evento(e); return; }
  // A TELA DE CONQUISTAS (2.1), aberta pelo Perfil: tela inteira, come o teclado.
  if (conquistas_aberto() && conquistasEmPrimeiroPlano()) {
    conquistas_evento(e); return;
  }
  // O GUIA DA 2.0 (novidades20.h) e tela inteira e come o teclado todo,
  // inclusive a AZUL (pula para o resumo). "Abrir o Guia de uso" leva a
  // Ajustes › Sobre e ajuda › Guia de uso.
  // O CARTAO DA 2.0.1 (novidades201.h): come o teclado todo; "Abrir a
  // Central" fecha o cartao e abre a Central de controle no lugar.
  // O DA 2.0.2 (novidades202.h) e igual, sem a Central.
  // O CARTAO DA VERSAO ATUAL (novidades_cartao.h, 2.0.3 em diante) tambem.
  // O COMECAR da 2.1 (comecar.h): primeiro uso guiado, tela inteira, come o
  // teclado todo. O tour do fim e o guia da 2.0 reaberto pelo pedido.
  if (sensecard_aberta()) { sensecard_evento(e); return; }
  if (sensepag_aberta()) { sensepag_evento(e); return; }
  if (comecar_aberto()) {
    comecar_evento(e);
    if (comecar_pedido() == COMECAR_PEDIU_TOUR) novidades20_abrir(loginNovo);
    return;
  }
  if (novcartao_aberto()) {
    novcartao_evento(e);
    return;
  }
  if (novidades202_aberto()) {
    novidades202_evento(e);
    return;
  }
  if (addonguia_aberto()) { addonguia_evento(e); return; }
  // RESOLVER UM PROBLEMA (2.1, resolver.h): tela inteira, come o teclado todo.
  // "Ver Fontes e addons" fecha a tela e abre Ajustes no lugar.
  if (resolver_aberto()) {
    int rped;
    FarolAchaPedido rpedAcha;
    resolver_evento(e);
    rped = resolver_pedido();
    if (rped == RESOLVER_PEDIU_FONTES) {
      menu_fechar();
      ajustes_abrir_na_espera_fonte();
      if (tela == TELA_AJUSTES) ajustes_iniciar();
      else trocarTela(TELA_AJUSTES);
      menu_definir_destino(MENU_AJUSTES);
    } else if (rped == RESOLVER_PEDIU_DIAGNOSTICO || rped == RESOLVER_PEDIU_VELOCIDADE) {
      menu_fechar();
      diagDaHome = tela != TELA_AJUSTES;
      if (rped == RESOLVER_PEDIU_VELOCIDADE) diagnostico_abrir_velocidade();
      trocarTela(TELA_DIAGNOSTICO);
    } else if (rped == RESOLVER_PEDIU_DEBRID) {
      // FAROL: "Abrir a conta de cache"/"Reconectar pelo celular" — a tela/QR
      // de login do debrid que ja existe (AG_CONECTAR). So associa AM_DEBRID
      // ao add-on de fontes que falhou (nunca cai no add-on 0 com lista trocada
      // ou add-on so de catalogo); ao voltar logado, AGP_REPETIR reabre o
      // titulo no ponto ou avisa que a conta reconectou.
      int ag = -1;
      uint64_t aid = player_ultimo_addon_farol();
      if (aid) {
        for (int a = 0; a < addons_n(); a++) {
          if (addonmodo_id(addons_base(a)) == aid && addons_fornece(a, ADD_STREAM)) {
            ag = a;
            break;
          }
        }
      }
      if (ag < 0 && player_aberto() && stream_atual() >= 0) {
        int cand = stream_ordem_addon(stream_atual());
        if (cand >= 0 && cand < addons_n() && addons_fornece(cand, ADD_STREAM))
          ag = cand;
      }
      if (addons_n() > 0) {
        menu_fechar();
        addonguia_reconectar_debrid(ag);
      } else {
        menu_fechar();
        ajustes_abrir_na_espera_fonte();
        if (tela == TELA_AJUSTES) ajustes_iniciar();
        else trocarTela(TELA_AJUSTES);
        menu_definir_destino(MENU_AJUSTES);
      }
    } else if (rped == RESOLVER_PEDIU_CONTAS) {
      menu_fechar();
      ajustes_abrir_no_trakt();
      if (tela == TELA_AJUSTES) ajustes_iniciar();
      else trocarTela(TELA_AJUSTES);
      menu_definir_destino(MENU_AJUSTES);
    } else if (rped == RESOLVER_PEDIU_PLAYER_EXT) {
      // FAROL: a fonte que falhou sai para o player externo instalado,
      // vinculada a tentativa diagnosticada.
      player_abrir_externo_tentativa(resolver_tentativa_externo());
    } else if (rped == RESOLVER_PEDIU_FAROL) {
      // FAROL34B + Sense: rede/cache/buffer/HDR vai direto para farolacao_rede;
      // fonte/audio/isolamento extra usa resolver_executar_extra (app.c).
      int ra = resolver_pedido_acao(), rp = resolver_pedido_persistir();
      if (ra == FAROL_A_RECONECTAR_REDE || ra == FAROL_A_LIMPAR_CACHE ||
          ra == FAROL_A_BUFFER_MAIOR || ra == FAROL_A_DESLIGAR_HDR)
        farolacao_rede_executar(ra, rp);
      else
        resolver_executar_extra(ra, rp);
    }
    if (resolver_pediu_abrir(&rpedAcha)) {
      if (abrirFarolPedido(&rpedAcha)) {
        resolver_fechar();
      } else {
        resolver_recarregar_achar();
      }
    }
    return;
  }
  if (novidades201_aberto()) {
    novidades201_evento(e);
    if (novidades201_pedido() == N201_PEDIU_CENTRAL && app_central_pode()) central_abrir();
    return;
  }
  if (novidades20_aberto()) {
    novidades20_evento(e);
    if (novidades20_pedido() == N20_PEDIU_GUIA) {
      menu_fechar();
      ajustes_abrir_no_guia(0);
      trocarTela(TELA_AJUSTES);
      menu_definir_destino(MENU_AJUSTES);
    }
    return;
  }

  // PORTA DE TESTE: F10 abre o Guia de TV de onde quer que o app esteja.
  //
  // Existe pelo mesmo motivo que "log" (F9) e "azul" (S) em main.c: exercitar
  // uma tela por injecao de tecla (/tmp/nuvio-key) sem depender de ONDE o foco
  // esta. Em 18/09 eu naveguei as cegas ate o guia tres vezes; nas tres o foco
  // caiu num card de filme e o OK marcou "A Captura" como assistido na conta
  // do dono. Uma tecla que vai direto elimina a classe inteira de acidente.
  // Android Guide/Menu and Tizen TV Guide also map to F10. During playback,
  // the live player or mini guide handles it below, preserving modal priority.
  if (e->type == SDL_KEYDOWN && e->key.keysym.sym == SDLK_F10 &&
#if defined(NV_LINUX_DESKTOP) || defined(NV_DESKTOP_RELEASE)
      (uiPreview || (login_concluido() && perfilsel_concluido())) && !player_aberto()) {
#else
      login_concluido() && perfilsel_concluido() && !player_aberto()) {
#endif
    menu_fechar();
    if (!appLiveTvPermitida()) {
      glem_aviso_curto(appLiveTvMotivo());
      return;
    }
    trocarTela(TELA_GUIA);
    menu_definir_destino(MENU_GUIA);
    return;
  }

  // O login vem antes de tudo, inclusive do player: enquanto nao ha conta o
  // resto do app nao tem dado nenhum para operar. A escolha de perfil vem logo
  // depois, porque e ela que define para QUEM o resto do app vai sincronizar.
  if (tela == TELA_LOGIN) {
    login_evento(e);
    if (loginRetornoTela >= 0 && login_pediu_voltar()) {
      Tela dest = (Tela)loginRetornoTela;
      loginRetornoTela = -1;
      login_permitir_voltar(0);
      teclado_esquecer();
      trocarTela(dest);
      if (dest == TELA_PERFIL && perfilFocoRetorno[0]) {
        perfil_focar_chave(perfilFocoRetorno);
        perfilFocoRetorno[0] = 0;
      }
    }
    return;
  }
  if (tela == TELA_ESCOLHA_PERFIL) { perfilsel_evento(e); return; }

  // O SPOTLIGHT ABERTO e dono de todo o teclado: e uma caixa modal por cima da
  // tela, e o que ele escolhe so e feito depois de ele fechar.
  if (spot_aberto()) { spot_evento(e); spotAtender(); return; }

  // ALTERNA O PAINEL DE SALVOS, COM REPOUSO — e o repouso e o conserto.
  //
  // A TECLA AZUL MUDOU DE DONO. Ate esta versao ela abria o painel "Sua
  // atividade" (perfil_abrir_lateral), um resumo de minutos assistidos. Agora
  // abre "Salvos". A troca foi pedida assim: o atalho mais rapido do controle
  // deve responder "o que eu guardei para ver?", que leva a uma acao, e nao
  // "quantos minutos assisti?", que e relatorio — e relatorio ganhou tela
  // inteira (MENU_PERFIL abre TELA_PERFIL direto). Quem apertava a AZUL por
  // habito e avisado uma vez pelo explicador de salvosintro.c.
  //
  // `!e->key.repeat` sozinho nao segura uma tecla SEGURADA num controle de TV.
  // A bandeira `repeat` do SDL vale para a repeticao que o PROPRIO SDL gera a
  // partir de um teclado; o firmware da TV manda a tecla segurada como uma
  // sequencia de KEYDOWNs SEPARADOS, cada um com repeat=0. Este bloco entao
  // alternava abre/fecha/abre/fecha varias vezes por segundo, e o que a pessoa
  // ve e o painel do nome dela "aparecendo e sumindo rapido demais para
  // escolher alguma coisa" — o relato do issue #11.
  //
  // 400 ms: acima do intervalo de repeticao de qualquer controle e bem abaixo
  // de dois toques deliberados. Vale para os dois sentidos (abrir e fechar),
  // porque o defeito nao distingue: o segundo evento e que sobra.
  //
  // CH+ NA LG (dono, 07/10: "junta o CH+ e o AZUL"): nas outras plataformas o
  // CH+ chega aqui como AZUL/"s" (main.c, remapCanal) e o toque curto sempre
  // abriu este painel; segurado abre a central. Na LG o CH+ curto so valia com
  // um cartao na ilha — e a AZUL era a unica porta. Agora o CH+ curto e o
  // mesmo toque, e segurado segue para a central (central.h). Com canal na
  // tela (zap, PiP) ele nao chega aqui: azulPodeAbrirSalvos recusa.
  //
  // COM O RELOGIO NA TELA a mesma tecla passa pela ilha (ilha.h, pedido do
  // dono de 01/10): com um cartao na pilula (atividade ao vivo, estreia) ela
  // abre o MODAL — e ai o CH+ tambem, como no toast da central —; sem cartao
  // o painel NASCE da pilula (spainel_abrir_de) em vez de entrar pela borda.
  // Relogio desligado: o de sempre.
  if(e->type==SDL_KEYDOWN && !e->key.repeat &&
     (e->key.keysym.sym==SDLK_s || e->key.keysym.scancode==NV_SCANCODE_BLUE ||
      e->key.keysym.scancode==NV_SCANCODE_CH_UP || e->key.keysym.sym==SDLK_PAGEUP) &&
     azulPodeAbrirSalvos(e)) {
    alternarSalvos(1);
    return;
  }

  // O EXPLICADOR DE PRIMEIRA VEZ E O MAIS ALTO de todos, depois do login. Ele
  // aparece uma unica vez e faz uma pergunta; qualquer coisa respondendo por
  // baixo dele moveria o foco de uma tela que a pessoa nem esta vendo.
  if (sintro_aberto()) { sintro_evento(e); return; }
  // O cartao de novidades e o outro "primeira vez": mesmo motivo, mesma altura.
  // A PERGUNTA DO PiP vem ANTES dele: ela decide o destino de um video que
  // esta no ar — o Voltar aqui escolhe "fechar o video", nao so fecha cartao.
  if (pipintro_aberto()) { pipintro_evento(e); return; }
  if (novidades_aberto()) { novidades_evento(e); return; }
  // O cartao da 1.1 vem logo depois, e come esquerda/direita como o do Social:
  // sao sete paginas, e deixar a tecla vazar moveria o foco da home debaixo
  // dele. O OK dele AVANCA e so fecha na ultima pagina — ver novidades11.c.
  if (novidades11_aberto()) { novidades11_evento(e); return; }
  if (novidades12_aberto()) { novidades12_evento(e); return; }
  if (novidades13_aberto()) { novidades13_evento(e); return; }
  if (novidades131_aberto()) { novidades131_evento(e); return; }
  if (novidades132_aberto()) { novidades132_evento(e); return; }
  if (novidades133_aberto()) { novidades133_evento(e); return; }
  if (novidades134_aberto()) { novidades134_evento(e); return; }
  if (novidades139_aberto()) { novidades139_evento(e); return; }
  // O DA 1.4.2 VEM ANTES DO DA 1.4, e so um dos dois aparece (ver
  // novidades142.c). "Rodar o diagnostico" abre a tela AQUI, no mesmo evento:
  // deixar para o quadro seguinte daria ao proximo cartao da fila (telemetria)
  // a chance de abrir por cima da tela nova.
  if (novidades142_aberto()) {
    novidades142_evento(e);
    if (novidades142_pediu_diagnostico()) {
      diagDaHome = 1;
      trocarTela(TELA_DIAGNOSTICO);
      menu_definir_destino(MENU_AJUSTES);
    }
    return;
  }
  // O DA 1.4.8 abre Ajustes (na cor) ou o teste de velocidade AQUI, no mesmo
  // evento, pelo mesmo motivo do da 1.4.2 logo acima.
  if (novidades148_aberto()) {
    novidades148_evento(e);
    switch (novidades148_pedido()) {
      case N148_PEDIU_COR:
        ajustes_abrir_na_cor();
        trocarTela(TELA_AJUSTES);
        menu_definir_destino(MENU_AJUSTES);
        break;
      case N148_PEDIU_VELOCIDADE:
        // Mesmo caminho do atalho de Ajustes, mas o Voltar devolve a home, de
        // onde a pessoa veio (diagDaHome), como o do cartao da 1.4.2.
        diagDaHome = 1;
        diagnostico_abrir_velocidade();
        trocarTela(TELA_DIAGNOSTICO);
        menu_definir_destino(MENU_AJUSTES);
        break;
      default: break;
    }
    return;
  }
  // O DA 1.7 (no lugar do da 1.6.6, que nunca saiu): "Abrir o Spotlight" fecha
  // o cartao e abre a busca por cima da home. Aqui, no mesmo evento, pelo
  // mesmo motivo do da 1.4.2 acima.
  // O DA 1.8.0, o unico cartao de primeira vez daqui em diante
  // (novidadesfila.h). "Abrir o guia" leva a Ajustes › Sobre e ajuda › Guia
  // de uso, com "Voltar às novidades"; "Vidro ou sólido" pousa na Interface de
  // vidro. Aqui, no mesmo evento, pelo mesmo motivo do da 1.4.2.
  if (novidades180_aberto()) {
    novidades180_evento(e);
    switch (novidades180_pedido()) {
      case N180_PEDIU_GUIA:
        ajustes_abrir_no_guia(1);
        trocarTela(TELA_AJUSTES);
        menu_definir_destino(MENU_AJUSTES);
        break;
      case N180_PEDIU_VIDRO:
        ajustes_abrir_no_vidro();
        trocarTela(TELA_AJUSTES);
        menu_definir_destino(MENU_AJUSTES);
        break;
      default: break;
    }
    return;
  }
  if (novidades170_aberto()) {
    novidades170_evento(e);
    if (novidades170_pedido() == N170_PEDIU_SPOT && spotPode()) spotAbrir(0);
    return;
  }
  if (novidades1312_aberto()) { novidades1312_evento(e); return; }
  if (telemetria_aberto()) { telemetria_evento(e); return; }
  // O explicador do Social e da mesma familia, e come esquerda/direita:
  // deixar a tecla vazar para a home moveria o foco dela debaixo do cartao.
  if (recintro_aberto()) { recintro_evento(e); return; }
  if (atualizacao_aberta()) { atualizacao_evento(e); return; }
  if (agendaviso_aberto()) {
    agendaviso_evento(e);
    AgItem aviso;
    if (agendaviso_tomar_filme(&aviso)) {
      int i = cat_indice_por_imdb_tipo(aviso.imdb, "movie");
      if (i < 0) {
        CatItem ci = {0};
        snprintf(ci.imdb, sizeof ci.imdb, "%s", aviso.imdb);
        snprintf(ci.tipo, sizeof ci.tipo, "movie");
        snprintf(ci.titulo, sizeof ci.titulo, "%s", aviso.titulo);
        snprintf(ci.poster, sizeof ci.poster, "%s", aviso.poster);
        i = cat_acrescentar(&ci);
      }
      if (i >= 0) {
        HomeItem it = {0}; it.indice = i;
        it.rect = (GfxRect){0, 0, NV_TELA_W, NV_TELA_H};
        abrirTitulo(&it, 0, 1);
      }
    }
    return;
  }
  if (recomenda_tecla(e)) return;
  // A MODAL DE RECOMENDAR fica acima do detalhe, do menu do cartaz e do
  // painel da tecla AZUL — as tres portas que a abrem. Abaixo do cartao de
  // aviso, que e uma pergunta sobre outra recomendacao.
  if (recenviar_aberto()) { recenviar_evento(e); return; }
  // ENCONTRAR PESSOAS (busca, perfil, pedidos): mesma altura da modal de
  // recomendar — abre da aba Social e de Ajustes, e devolve o foco a quem abriu.
  if (pessoas_aberto()) { pessoas_evento(e); return; }

  // A folha de fontes fica acima de tudo: ela e uma pergunta, e enquanto ela
  // esta em pe nada mais deve responder ao D-pad.
  if (faixas_aberta()) { faixas_evento(e); return; }
  if (episodios_aberto()) { episodios_evento(e); return; }
  if (stream_folha_aberta()) { stream_folha_evento(e); return; }
  if (canallista_atalhos_aberto() && canallista_evento(e)) return;
  // O OVERLAY DO GUIA fica acima do player: aberto, ele e quem recebe o D-pad
  // (e o KEYUP do OK longo que marca favorito — por isso esta guarda vem antes
  // do player e nao dentro do switch de telas).
  if (guia_overlay_aberta()) {
    if (appTratarTeclaCor(e, AJ_COR_CTX_GUIA)) return;
    guia_evento(e);
    return;
  }
  // MINI-PLAYER (PiP): o canal segue no canto POR TODA A HOME. Voltar numa
  // tela qualquer so a faz recuar um nivel e a miniatura segue no ar — so na
  // home, sem nada por cima, Voltar nao tem mais para onde ir e ai ele e do
  // PiP, fechando de vez (o gesto do mini-player do YouTube na TV). AZUL
  // devolve a tela cheia sem rebuscar fonte; CH+/- zapeia sem sair do canto.
  //
  // TELA_GUIA (bucket C / PiP no guia): Azul e CH+/- ja caem aqui ANTES de
  // guia_evento — restaurar e zapar com o guia tela cheia aberto. Voltar
  // continua com o guia (sair do guia, PiP segue), como um nivel de navegacao.
  if (player_mini_ativo() && !player_mini_no_guia_ativo() && e->type == SDL_KEYDOWN) {
    SDL_Keycode mk = e->key.keysym.sym;
    int msc = e->key.keysym.scancode;
    if ((mk == SDLK_AC_BACK || mk == SDLK_ESCAPE || mk == SDLK_BACKSPACE ||
         mk == SDLK_DELETE || msc == NV_SCANCODE_BACK) &&
        tela == TELA_HOME && !detail_aberto() && !spainel_aberto() &&
        !menu_aberto() && !ctx_aberto() && !vertudo_aberta()) {
      player_fechar_mini(); return;
    }
    if (mk == SDLK_s || msc == NV_SCANCODE_BLUE) { player_restaurar(); return; }
    if (msc == NV_SCANCODE_CH_UP || msc == NV_SCANCODE_CH_DOWN) {
      const char *id = player_id_canal();
      CatItem it;
      if (id[0] && aguardandoFonte != 2 &&
          guia_zap(id, msc == NV_SCANCODE_CH_UP ? 1 : -1, &it)) {
        player_manter_mini();
        tocarCanal(&it);
      }
      return;
    }
  }
  if (faixas_pilula_tecla(e)) return;
  // O PiP continua podendo acompanhar a navegacao, mas a barra nao pode
  // capturar o D-pad por cima dele. Se um canal foi minimizado enquanto a
  // barra estava em animacao, fecha a camada antes de devolver as teclas.
  if (player_mini_ativo() && menu_aberto()) {
    menu_fechar();
    return;
  }
  // A BARRA LATERAL VEM DE QUALQUER TELA (dono, 21/09/2026: "hoje ela so
  // funciona na home"), menos do guia e com o PiP aberto. Cada tela sai com
  // ESQUERDA quando nao ha mais para onde ir a esquerda; aqui, se a saida foi
  // por essa tecla, a home volta JA com a barra aberta em vez de exigir um
  // segundo ESQUERDA. `saiuPorEsquerda` e o que o bloco de sair le.
  if (e->type == SDL_KEYDOWN) {
    saiuPorEsquerda = (e->key.keysym.sym == SDLK_LEFT);
    saiuPorCima = (e->key.keysym.sym == SDLK_UP);
  }
  if (spotAtalho(e) && spotPode()) { spotAbrir(e->key.keysym.sym == SPOT_TECLA_VOZ); return; }
  if (player_visivel() && mnEvento(e)) return;
  if (player_visivel() && appTratarTeclaCor(e, AJ_COR_CTX_PLAYER)) return;
  if (player_visivel() && canallista_evento(e)) return;
  if (player_visivel()) { player_evento(e); return; }
  if (srvsetup_aberto()) { srvsetup_evento(e); return; }
  // A BARRA LATERAL POR CIMA DA PAGINA DO TITULO (dono, 03/10: "pode abrir por
  // cima"): ESQUERDA no comeco de uma fileira pede a barra e a pagina fica
  // viva embaixo. Aberta, a tecla e dela; recolhendo, ja volta para a pagina.
  // O PAINEL DE SALVOS/AVISOS POR CIMA DA PAGINA DO TITULO: aberto, a tecla e
  // dele; Voltar fecha e o foco da pagina fica onde estava (ela nao ve nada).
  if (detail_aberto() && spainel_aberto()) {
    if (ctx_aberto()) ctx_evento(e); else spainel_evento(e);
    return;
  }
  // O MENU DO CARTAZ ABERTO DE DENTRO DA PAGINA DO TITULO (segurar OK nas
  // Recomendacoes, na filmografia ou na lista da saga): modal, por cima dela.
  if (detail_aberto() && ctx_aberto()) { ctx_evento(e); return; }
  if (detail_aberto() && menu_aberto()) { menu_evento(e); relogioFocoPedir(menu_pediu_relogio()); return; }
  if (detail_aberto()) {
    detail_evento(e);
    // CIMA no alto da pagina (controle sem tecla colorida): o mesmo painel.
    { int pedido = detail_pediu_relogio();
      int social = detail_pediu_social();
      if (!relogioFocoPedir(pedido) && social && detail_aberto() && azulPodeAbrirSalvos(e))
        alternarSalvos(0);
    }
    // No MESMO evento, como a home: diferido um quadro, as teclas seguintes
    // do controle ainda cairiam na pagina.
    if (detail_aberto() && detail_pediu_contas()) {
      menu_fechar();
      ajustes_abrir_no_trakt();
      if (tela == TELA_AJUSTES) ajustes_iniciar();
      else trocarTela(TELA_AJUSTES);
      menu_definir_destino(MENU_AJUSTES);
    }
    if (detail_aberto() && detail_pediu_menu() && sidebar_permitida()) {
      menu_abrir_sobre(1);
      saiuPorEsquerda = saiuPorCima = 0;
    }
    { char im[24];
      if (detail_aberto() && detail_pediu_amigos(im, sizeof im)) abrirSocialNoTitulo(im); }
    { char fio[64];
      int seloTipo = -1;
      int32_t seloId = 0;
      if (detail_aberto() && detail_pediu_explorar_selo_id(&seloTipo, fio, sizeof fio, &seloId))
        abrirExplorarSelo(seloTipo, fio, seloId); }
    // More › Page style (Fluxo 02, P-01): a pagina fecha e Ajustes abre com o
    // foco na opcao, como o atalho de Ajustes da busca (SPOT_AJUSTE).
    if (detail_aberto() && detail_pediu_estilo_pagina()) abrirEstiloPaginaDetalhe();
    return;
  }
  // O MENU DO CARTAZ ABERTO PELO PAINEL (segurar OK numa linha de Salvos)
  // fica por cima dele: com os dois no ar, a tecla e do menu.
  if (spainel_aberto()) {
    if (ctx_aberto()) ctx_evento(e); else spainel_evento(e);
    return;
  }
  // O VOLTAR QUE DISPENSA O AVISO DA ILHA (o do Farol, issue 20) e o ultimo
  // da fila: todas as camadas que se desenham por cima da pilula — central,
  // folhas, cartoes, spotlight, painel de Salvos e o player — ja tiveram a
  // chance dele, e ilha_evento_dispensar so consome com a pilula visivel de
  // fato (nem coberta por ilha_coberta nem atras de uma tela opaca). Antes
  // ele ficava em ilha_evento, acima de todas elas, e engolia o Voltar que
  // fecharia a camada da frente (e dispensava um aviso que ninguem via).
  if (ilha_evento_dispensar(e)) return;
  if (menu_aberto())   { menu_evento(e); relogioFocoPedir(menu_pediu_relogio()); return; }
  // "Ver tudo" fica ENTRE a home e o detalhe: ela cobre a home e o detalhe
  // cobre ela. Por isso vem depois do detalhe e antes do roteamento por tela.
  // O menu do cartaz fica ACIMA de tudo que a home mostra: ele e modal.
  if (ctx_aberto())     { ctx_evento(e);     return; }
  if (vertudo_aberta()) {
    vertudo_evento(e);
    relogioFocoPedir(vertudo_pediu_relogio());
    // ESQUERDA na coluna 0 de "Ver tudo"/colecao: a barra por cima dela.
    // Por cima: DIREITA/Voltar voltam para a lista, um destino a fecha.
    if (vertudo_aberta() && vertudo_pediu_menu() && sidebar_permitida()) {
      menu_abrir_sobre(0);
      saiuPorEsquerda = saiuPorCima = 0;
    }
    return;
  }

  switch (tela) {
    case TELA_EXPLORAR:   explorar_evento(e);   break;
    case TELA_GUIA: {
      // Voltar fecha o guia dentro do proprio evento: a copia dele sai antes.
      SDL_Keycode gk = e->key.keysym.sym;
      int volta = e->type == SDL_KEYDOWN && !trocaAtiva() && guia_aberta() &&
                  (gk == SDLK_AC_BACK || gk == SDLK_ESCAPE || gk == SDLK_BACKSPACE || gk == SDLK_DELETE ||
                   e->key.keysym.scancode == NV_SCANCODE_BACK);
      if (volta) trocaCongelar();
      if (!appTratarTeclaCor(e, AJ_COR_CTX_GUIA)) guia_evento(e);
      if (volta && guia_aberta()) trocaSoltar();
      break;
    }
    case TELA_BUSCA:      busca_evento(e);      break;
    case TELA_BIBLIOTECA: biblioteca_evento(e); break;
    case TELA_AGENDA:     agendaui_evento(e);   break;
    case TELA_ESPORTES:   esportesui_evento(e); break;
    case TELA_PERFIL:     perfil_evento(e);     break;
    case TELA_DIARIO:
      diarioui_evento(e);
      break;
    case TELA_SOCIAL:     amigoperfil_evento(e); break;
    case TELA_CACA:       cacaui_evento(e);     break;
    case TELA_ADDONS:     addonsui_evento(e);   break;
    case TELA_PLUGINS:    pluginsui_evento(e);  break;
    case TELA_AJUSTES:    ajustes_evento(e);    break;
    case TELA_DIAGNOSTICO: diagnostico_evento(e); break;
    case TELA_LIVETV_DIAG: livetvdiag_evento(e); break;
    default:              home_evento(e);       break;
  }

  // Consome inclusive um pedido negado por teclado/modal: nunca o reproduz
  // depois que a camada fechar. A selecao da pagina permanece intacta.
  relogioFocoPedir(relogioPedidoPagina());

  // O menu abre AQUI, no mesmo evento que o pediu, e nao no proximo
  // app_atualizar. Diferido por um quadro, as teclas que vierem logo depois do
  // ESQUERDA — e num controle elas vem — sao entregues a tela de tras, que
  // ainda acha que e a dona do foco.
  int pedidoHome = tela == TELA_HOME ? home_pediu_menu() : 0;
  if (pedidoHome && sidebar_permitida()) {
    if (pedidoHome == HOME_MENU_RTL) menu_abrir_rtl();
    else menu_abrir();
    saiuPorEsquerda = saiuPorCima = 0;
  }
}

// A tela de detalhe pode pedir para abrir OUTRO titulo (um credito da
// filmografia de um ator, um item de "Mais como este"). Quem troca e aqui, e
// nao ela: reabrir a si mesma no meio do proprio desenho e o tipo de coisa que
// quebra em silencio, e o roteador ja e o unico lugar que sabe abrir titulo.
// O botao do olho: marcar como ASSISTIDO. Grava progresso cheio no arquivo do
// app e avisa o Trakt, que e a fonte que o dono usa nos outros aparelhos. Fica
// no roteador pelo mesmo motivo de tudo mais: e ele que conhece catalogo e
// Trakt, e a tela de detalhe nao precisa conhecer nenhum dos dois.
extern void cat_historico_definir_id(const char *imdb, const char *tipo, int visto);
static void marcarAssistidoSeSolicitado(void) {
  CatItem copia;
  const CatItem *c = &copia;
  char id[64], tipo[16];
  int marcar, visto, serie;
  // O TITULO DO PEDIDO (id + tipo) E A INTENCAO DO GESTO (marcar/desmarcar),
  // COPIADOS: o catalogo pode ser republicado pelo fio da descoberta no meio
  // desta funcao, e o historico pode sincronizar entre o OK e aqui.
  if (!detail_pediu_assistido_intencao(id, sizeof id, tipo, sizeof tipo, &marcar)) return;
  serie = !strcmp(tipo, "series") || !strcmp(tipo, "show");
  if (!cat_copiar_por_id(id, tipo, &copia) || !copia.imdb[0]) return;
  // Serie pedida e o que achou nao e serie (o filme homonimo): nada.
  if (serie && strcmp(copia.tipo, "series") && strcmp(copia.tipo, "show")) return;
  // Tipo incerto pedido ("anime", vazio): o filme certo de mesmo id nao e ele.
  if (!serie && tipo[0] && strcmp(tipo, "movie") && !strcmp(copia.tipo, "movie")) return;
  // Vai para o HISTORICO do Trakt (/sync/history, o endpoint de "assisti");
  // trakt_marcar (/scrobble/pause) devolvia em `durSeg <= 1.0` e o Trakt nunca
  // era informado.
  //
  // A INTENCAO VEM DO GESTO e e aplicada como valor (idempotente): Mark marca,
  // Unmark desmarca. Antes o roteador relia cat_visto e ALTERNAVA — uma
  // sincronizacao do historico entre o OK e este quadro fazia um Mark virar
  // Unmark. Ja no estado pedido, nada sai (nem um segundo play no Trakt).
  // Sem intencao (chamador legado): alterna pelo estado de agora, como antes.
  visto = cat_visto(c);
  if (marcar < 0) marcar = !visto;
  if ((visto != 0) == (marcar != 0)) {
    printf("[app] assistido: %s/%s ja esta %s; nada a fazer\n", id, tipo, visto ? "visto" : "nao visto");
    fflush(stdout);
    return;
  }
  { const double dur = 3600.0;
    if (marcar) {
      printf("[visto] marcado por detalhe-manual pos=3600 dur=3600 assistido=0s id=%s\n", c->imdb);
      fflush(stdout);
    }
    // FILME: o progresso (100%/0%) no arquivo e no espelho pela IDENTIDADE do
    // pedido (id + tipo), nunca por slot — a chave legada do filme segue
    // sendo a dele. SERIE sem T/E: NENHUM registro de progresso. O registro
    // de titulo sem episodio e o do FILME (progresso.c grava tipo "movie"):
    // gravar a serie ali criava ou substituia o progresso do filme homonimo,
    // e a conta o recebia como "filme concluido". O estado da serie inteira e
    // do historico por id + tipo (cat_visto le ele), as chaves de episodio
    // ficam como estao.
    if (!serie) cat_salvar_progresso_id(id, tipo, marcar ? dur : 0.0, dur, 0, 0, -1);
    // SIMKL E CONTA NUVIO tambem (visto.c), cada um se vinculado, pelo id +
    // tipo da copia do pedido. O historico do titulo — o que o menu do
    // cartaz le para dizer "Desmarcar" — e escrito NA HORA, com ou sem Trakt
    // (#212): o olho e o selo leem o historico; o 2xx do Trakt (trakt.c)
    // reescreve o mesmo valor.
    visto_titulo(c->imdb, c->tipo, c->temporadas, c->nTemporadas, marcar, visto_destinos());
    cat_historico_definir_id(c->imdb, c->tipo, marcar);
    if (marcar && !serie && c->imdb[0]) {
      diariofontes_marcar_manual(c->imdb, c->tipo[0] ? c->tipo : "movie",
                                 0, 0, c->titulo, diariofontes_ano(c->meta),
                                 c->poster);
    }
    ilha_avisar("assistido", ILHA_OK, marcar ? "aj_check-check" : "aj_x",
                i18n(marcar ? "Marcado como assistido" : "Marcado como não assistido"), 3000u, 0);
    printf("[app] assistido %s: %s\n", marcar ? "marcado" : "desmarcado", c->titulo); fflush(stdout); }
}

static void retomarSonoTitulo(const char *id, int t, int e, int seg, int dur) {
  char base[DIARIO_ID_MAX], rot[16], txt[160];
  int idx;
  double durReal;
  if (!id || !id[0]) return;
  diario_separar_id(id, base, sizeof base, NULL, NULL);
  if (!base[0]) snprintf(base, sizeof base, "%s", id);
  idx = cat_indice_por_imdb(base);
  if (idx < 0) idx = cat_indice_por_imdb(id);
  durReal = dur > 1 ? (double)dur : (seg > 0 ? (double)seg + 600.0 : 0.0);
  if (seg > 0 && durReal > 1.0) {
    if (idx >= 0) cat_salvar_progresso_ep(idx, (double)seg, durReal, t, e, 1);
    else prog_gravar_local(base, t, e, (double)seg, durReal, 1);
  }
  if (seg > 0) {
    dormiu_rotulo(seg, rot, sizeof rot);
    snprintf(txt, sizeof txt, i18n("Retomada em ~%s"), rot);
    ilha_avisar("dormiu-ok", ILHA_OK, "aj_rotate-ccw-clock", txt, 4000u, 0);
  }
  if (idx >= 0) abrirPorIndice(idx);
  else desc_pedir_titulo(base);
}

// CONTINUAR OU REVER UMA SERIE NA FICHA DA PESSOA: a que veio pela rede abre sem
// a lista de episodios, e tocar ja mandava o id cru da serie, que os addons leem
// como T1E1. O pedido espera na mesma vaga do card (cwEspera 3), entao qualquer
// outro pedido de tocar o derruba; Voltar ou outra pagina trocam o ciclo.
static unsigned cwEsperaCiclo;
static int cwEsperaPediuTemp;   // a temporada fora do teto ja foi pedida
static void creditoTocar(const CatItem *c, int serie) {
  if (!detail_aberto()) return;
  farolPendCancelar();
  cwCancelar();
  if (!serie) { detail_pedir_reproduzir(); return; }
  cwEsperaItem = *c;
  cwEsperaDesde = SDL_GetTicks();
  cwEsperaCiclo = detail_ciclo();
  cwEsperaPediuTemp = 0;
  cwEspera = 3;
  desc_episodios(detail_indice(), 0);   // a espera segura a busca de fontes, que os pediria
}
static void creditoEsperar(void) {
  int t = 0, e = 0, r = detail_credito_episodio(&t, &e), toca = 0;
  // player_visivel, nao player_aberto: ao escolher o titulo da sala do Assistir
  // Juntos o player segue aberto atras da pagina, e o pedido e para a sala.
  if (r < 0 || detail_ciclo() != cwEsperaCiclo || player_visivel() || detail_pedido_usuario_pendente()) {
    cwEspera = 0;
  } else if (SDL_GetTicks() - cwEsperaDesde > CW_ESPERA_MS) {
    printf("[pessoa] %s: sem episodio a tempo; fica so a pagina\n", cwEsperaItem.imdb);
    cwEspera = 0;
  } else if (r && cat_episodios_finais(detail_indice(), cwEsperaItem.imdb)) {
    toca = 1;
  } else if (r == 2) {
    // Acima de CAT_EP_MAX a lista nunca fica inteira: concluida a selecao, vale o
    // episodio que o historico nomeou. Se o teto o deixou de fora, pede a
    // temporada dele, como a aba da pagina faz (#787).
    int na = cat_episodio_na_cortada(detail_indice(), cwEsperaItem.imdb, t, e);
    toca = na == 2;
    if (na == 1 && !cwEsperaPediuTemp && !desc_episodios_carregando(detail_indice())) {
      cwEsperaPediuTemp = 1;
      desc_episodios(detail_indice(), t);
    }
  }
  if (toca) {
    cwEspera = 0;
    cwTocarT = t; cwTocarE = e;
    detail_pedir_reproduzir();
  }
}

static int tocarInicio;                  // o pedido desta pagina comeca do zero

static void tocarPagina(int t, int e, int inicio) {
  cwCancelar();
  if (t >= 0 && e > 0) { cwTocarT = t; cwTocarE = e; }
  tocarInicio = inicio;
  detail_pedir_reproduzir();
}

static void tocarPorId(const char *id, int t, int e, int inicio) {
  char base[DIARIO_ID_MAX];
  int idx;
  if (!id || !id[0]) return;
  diario_separar_id(id, base, sizeof base, NULL, NULL);
  if (!base[0]) snprintf(base, sizeof base, "%s", id);
  tocarQuandoLimpar();
  idx = cat_indice_por_imdb(base);
  if (idx >= 0) { if (abrirPorIndice(idx)) tocarPagina(t, e, inicio); return; }
  snprintf(tocarQuando.id, sizeof tocarQuando.id, "%s", base);
  tocarQuando.t = t; tocarQuando.e = e; tocarQuando.inicio = inicio;
  tocarQuando.desde = SDL_GetTicks();
  tocarQuando.entrada = esmaecer_entrada_geracao();
  desc_pedir_titulo(base);
}

// A PECA DO SENSE (Fluxo 13): o que a Dock pede e so o app sabe fazer. O titulo pode
// nao estar no catalogo: ai a descoberta o busca, como na filmografia de um ator.
static void salvarAlternarIndice(int idx);
static int pecaIndice(const PecaItem *e) {
  const char *tipo = e->tipo == PI_FILME ? "movie" : "series";
  int i = e->imdb[0] ? cat_indice_por_imdb(e->imdb) : -1;
  for (int k = 0; i < 0 && e->tmdb > 0 && k < cat_n(); k++) {
    const CatItem *c = cat_item(k);
    if (c && c->tmdb == e->tmdb && !strcmp(c->tipo, tipo)) i = k;
  }
  return i;
}
static int pecaIndiceOuCriar(const PecaItem *e) {
  CatItem s;
  int i = pecaIndice(e);
  if (i >= 0) return i;
  memset(&s, 0, sizeof s);
  if (e->imdb[0]) snprintf(s.imdb, sizeof s.imdb, "%s", e->imdb);
  else snprintf(s.imdb, sizeof s.imdb, "tmdb:%ld", e->tmdb);
  s.tmdb = e->tmdb;
  snprintf(s.tipo, sizeof s.tipo, "%s", e->tipo == PI_FILME ? "movie" : "series");
  snprintf(s.titulo, sizeof s.titulo, "%s", e->nome);
  snprintf(s.poster, sizeof s.poster, "%s", e->img);
  snprintf(s.backdrop, sizeof s.backdrop, "%s", e->fundo);
  if (e->ano) snprintf(s.meta, sizeof s.meta, "%d", e->ano);
  return cat_acrescentar(&s);
}
// 1 = a pagina ja abriu; 0 = a descoberta vai trazer.
static int pecaAbrir(const PecaItem *e, const PecaItem *obra) {
  const PecaItem *o = e->tipo == PI_EPISODIO ? obra : e;
  char ano[12] = "";
  int i = pecaIndice(o);
  tituloDoPainel = 1;   // Voltar devolve a Dock com a resposta
  if (detail_aberto()) detail_fechar_seco();
  if (i >= 0) return abrirPorIndice(i);
  if (o->ano) snprintf(ano, sizeof ano, "%d", o->ano);
  desc_pedir_titulo_semente(o->imdb, o->tmdb, o->tipo == PI_FILME ? "movie" : "tv", o->nome, ano, o->img);
  return 0;
}
static void pecaTocar(const PecaItem *e, const PecaItem *obra, int t, int ep) {
  const PecaItem *o = e->tipo == PI_EPISODIO ? obra : e;
  if (pecaAbrir(e, obra)) { tocarPagina(t, ep, 0); return; }
  if (o->imdb[0]) snprintf(tocarQuando.id, sizeof tocarQuando.id, "%s", o->imdb);
  else snprintf(tocarQuando.id, sizeof tocarQuando.id, "tmdb:%ld", o->tmdb);
  tocarQuando.tmdb = o->tmdb;
  snprintf(tocarQuando.tipo, sizeof tocarQuando.tipo, "%s", o->tipo == PI_FILME ? "movie" : "series");
  tocarQuando.t = t; tocarQuando.e = ep; tocarQuando.inicio = 0;
  tocarQuando.desde = SDL_GetTicks();
  tocarQuando.entrada = esmaecer_entrada_geracao();
}
static void pecaSalvar(const PecaResposta *r) {
  int i, n = r->tipo == PCT_CARTAZES ? r->nItens : 0, falta = 0;
  if (!n) { if ((i = pecaIndiceOuCriar(&r->cena)) >= 0) salvarAlternarIndice(i); return; }
  // A saga inteira: salva o que falta; com tudo salvo, tira tudo.
  for (int passo = 0; passo < 2; passo++)
    for (int k = 0; k < n; k++) {
      const CatItem *c;
      if ((i = pecaIndiceOuCriar(&r->item[k])) < 0 || !(c = cat_item(i))) continue;
      if (!passo) { falta |= !biblioteca_na_lista(i); continue; }
      if (biblioteca_na_lista(i) == falta) continue;
      biblioteca_alternar_lista(i);
      salvos_definir(c, falta);
      atividade_salvo(c, falta);
      if (c->imdb[0]) ilhasalvar_remoto_fila(c, falta);
      cat_definir_na_lista(i, falta);
    }
}
static void pecaDoSense(void) {
  PecaItem e;
  const PecaResposta *r;
  int ac = spainel_pediu_peca(&e, &r);
  if (!ac) return;
  switch (ac) {
    case PCA_SALVAR: pecaSalvar(r); return;
    case PCA_TOCAR: pecaTocar(&e, &r->cena, e.t, e.e); return;
    case PCA_EPISODIOS:
      if (pecaAbrir(&e, &r->cena) && e.e > 0) detail_selecionar_episodio(e.t, e.e);
      return;
    case PCA_SEQUENCIA: {   // o primeiro que falta ver; tudo visto, recomeca do primeiro
      int k = 0;
      while (k < r->nItens && cat_historico_estado_id(r->item[k].imdb, "movie") == 1) k++;
      if (r->nItens) pecaTocar(&r->item[k < r->nItens ? k : 0], &r->cena, 0, 0);
      return; }
    case PCA_FILMOGRAFIA: {
      SpotPedido p = { .indice = -1 };
      p.tmdb = e.tmdb; p.tituloTmdb = e.tituloTmdb;
      snprintf(p.tituloTipo, sizeof p.tituloTipo, "%s", e.tituloSerie ? "tv" : "movie");
      snprintf(p.nome, sizeof p.nome, "%s", e.nome);
      snprintf(p.arte, sizeof p.arte, "%s", e.img);
      tituloDoPainel = 1; filmoDaDock = -1;
      if (detail_aberto()) detail_fechar_seco();
      abrirPessoa(&p);
      return; }
    case PCA_COMPARAR: {
      int v[3], n = 0;
      for (int k = 0; k < r->nItens && n < 3; k++) { int i = pecaIndiceOuCriar(&r->item[k]); if (i >= 0) v[n++] = i; }
      if (n >= 2) farolcompara_abrir_titulos(v, n, NULL, 0);
      return; }
    default:
      if (e.tipo == PI_SERVICO) { (void)ondever_abrir(e.nome); return; }
      (void)pecaAbrir(&e, &r->cena);
      return;
  }
}

static void trocaDeTituloSeSolicitada(void) {
  int alvo;
  if (tocarQuandoExpirou()) tocarQuandoLimpar();
  alvo = detail_pediu_abrir();
  if (alvo >= 0) {
    const CatItem *c = cat_item(alvo);
    int toca = detail_credito_toca(c);   // Continuar ou Rever na ficha da pessoa
    if (podeAbrirPorIndice(c)) {
      detail_volta_notar(alvo); abrirItemPorIndice(alvo, c);
      if (toca) creditoTocar(c, toca == 2);
    }
    return;
  }
  // Titulo que veio de FORA do catalogo: a descoberta buscou o meta num fio e
  // avisa aqui quando ele entrou. Abrir no fio da rede seria mexer na tela de
  // outro fio; este e o unico lugar que abre titulo.
  // `buscando` e lido ANTES: o fio publica o indice e so depois baixa a bandeira.
  { int buscando = desc_titulo_buscando(), novo = desc_titulo_pronto();
    // Pedido de dentro do PLAYER (relacionado que nao esta no catalogo): o
    // detalhe abria por baixo do video e ninguem via — "clico e nao faz nada".
    // O caminho do titulo que JA esta no catalogo (posplay_pediu_titulo)
    // encerra o player antes; este faz o mesmo.
    // Pedido de um MENU (segurar OK numa lista): o titulo chegou, abre o menu.
    if (novo >= 0 && ctxlista_tomar(novo)) novo = -1;
    // Pedido de "Reproduzir" em item tmdb: do Ver tudo (B8): preserva intencao.
    if (novo >= 0 && vertudo_tomar_titulo_tmdb(novo)) novo = -1;
    if (novo < 0 && !buscando) detail_credito_toca(NULL);   // falhou ou foi para outro dono
    if (novo >= 0) {
      const CatItem *c = cat_item(novo);
      int toca = detail_credito_toca(c);
      int detalheAntes = detail_aberto();
      if (podeAbrirPorIndice(c)) {
        if (player_aberto() || player_retido()) player_encerrar();
        detail_volta_notar(novo);
        abrirItemPorIndice(novo, c);
        if (toca) creditoTocar(c, toca == 2);
        tocarQuandoAplicar(c, detalheAntes, detail_aberto());
#ifdef NV_ANDROID
        if (tvHomePending.tipo == DL_TOCAR && detail_aberto() &&
            tvHomePending.tvProfile == perfis_ativo() && ajustes_tv_home() && !perfil_infantil_ativo() &&
            !strcmp(c->imdb, tvHomePending.imdb) &&
            !strcmp(c->tipo, tvHomePending.serie ? "series" : "movie")) {
          cwTocarT = tvHomePending.temporada; cwTocarE = tvHomePending.episodio;
          detail_pedir_reproduzir();
        }
#endif
        if (spotPessoaDepois.tmdb > 0 &&
            SDL_GetTicks() - spotPessoaDesde < SPOT_PESSOA_PRAZO_MS)
          detail_mostrar_pessoa(spotPessoaDepois.tmdb, spotPessoaDepois.nome, spotPessoaDepois.arte);
      }
#ifdef NV_ANDROID
      tvHomePending.tipo = DL_NENHUM;
#endif
      spotPessoaDepois.tmdb = 0;
    } }
}

// EXTRAS DE LEGENDA DA FONTE QUE TOCA (#201). Quando o video de uma fonte de
// addon de fato comeca, a busca de legendas do titulo e refeita com o nome, o
// tamanho e o hash do arquivo (addons_legendas_fonte). Um ponto so, olhando o
// que toca, em vez de um aviso em cada caminho que escolhe fonte (automatica,
// manual, guardada, torrent resolvido): esquecer um deles seria o mesmo
// defeito de antes so naquele caminho. Esperar o video (player_com_video)
// tambem poupa a busca das candidatas que o automatico testa e descarta.
static void legendasDaFonte(void) {
  static char ultimo[NV_MEDIA_URL_MAX + 64];
  char chave[sizeof ultimo], alvo[64];
  const Stream *s;
  const CatItem *c;
  // A legenda automatica compara o release com este nome, entao ele vale desde
  // que o player abre (antes do primeiro quadro), nao so com video.
  s = stream_item(stream_atual());
  if (!s && voltaFonte.url[0]) s = &voltaFonte;
  legauto_fonte(player_aberto() && !player_id_canal()[0] && s ? s->arquivo : NULL);
  if (!player_aberto() || player_id_canal()[0] || !player_com_video()) return;
  c = cat_item(player_indice());
  if (!s || !c || !c->imdb[0]) return;
  alvoPlayer(alvo, sizeof alvo);
  if (!alvo[0]) return;
  snprintf(chave, sizeof chave, "%s|%s", alvo, s->url[0] ? s->url : s->infoHash);
  if (!strcmp(chave, ultimo)) return;
  snprintf(ultimo, sizeof ultimo, "%s", chave);
  int server = servidores_eh_fonte(s);
  addons_legendas_fonte(alvo, c->tipo, server ? "" : s->arquivo,
                        server ? 0 : (unsigned long long)s->tamanhoBytes,
                        server ? "" : s->videoHash, s->url, server || s->cabecalhos[0] != 0);
}

// TRAILER NO DESTAQUE: so com a home na frente de tudo. A lista e a mesma
// ordem de app_evento — o que come tecla antes da home tambem esta na frente
// dela na tela. Devolve NULL com a home no topo, ou o NOME do primeiro
// bloqueio: o registro dizia so "top-overlay" e escondeu por semanas que era a
// escolha de perfil que nunca concluia (#228).
static const char *homeTrailerBloqueio(void) {
  if (tela != TELA_HOME) return "screen";
  if (!homePronta) return "home-not-ready";
  if (!login_concluido()) return "login";
  if (!perfilsel_concluido()) return "profile-choice";
  if (player_aberto() || player_retido() || player_mini_ativo()) return "player";
  if (trilhas_aberta()) return "trails";
  if (detail_aberto()) return "detail";
  if (spainel_aberto()) return "saved-panel";
  if (menu_aberto() || ctx_aberto()) return "menu";
  if (vertudo_aberta()) return "see-all";
  if (avisos_aberto() || avisos_cartao_aberto()) return "notices";
  if (sintro_aberto() || pipintro_aberto() || recintro_aberto() || telemetria_aberto()) return "intro";
  if (calibra_aberta()) return "calibra";
  if (sensecard_aberta()) return "sense-card";
  if (sensepag_aberta()) return "sense-page";
  if (comecar_aberto()) return "comecar";
  if (conquistas_aberto()) return "achievements";
  if (novidades_aberto() || novidades11_aberto() || novidades12_aberto() ||
      novidades13_aberto() || novidades131_aberto() || novidades132_aberto() ||
      novidades133_aberto() || novidades134_aberto() || novidades139_aberto() || novidades1312_aberto() ||
      novidades142_aberto() || novidades148_aberto() || novidades170_aberto() || novidades180_aberto() ||
      novidades20_aberto() || novidades201_aberto() || novidades202_aberto() ||
      novcartao_aberto() || dicascontrole_ocupado()) return "whats-new";
  if (resolver_aberto()) return "resolver";
  if (atualizacao_aberta() || agendaviso_aberto()) return "update-notice";
  if (recomenda_aberta() || recenviar_aberto() || travaui_aberta() ||
      pessoas_aberto() || companionui_aberta() || grupoui_aberta()) return "recommend";
  if (faixas_aberta() || episodios_aberto() || stream_folha_aberta()) return "sheet";
  if (guia_overlay_aberta()) return "guide";
  if (registro_aberto()) return "log";
  return NULL;
}

static int perfilPermiteReproduzir(int indice) {
  if (!perfil_infantil_ativo()) return 1;
  const CatItem *ci = cat_item(indice);
  const char *cert = indice == detail_indice() ? extras_ficha_classificacao() : NULL;
  if (!cert || !*cert) cert = ci ? ci->classificacao : NULL;
  if (perfil_regra_classif(cert) && !perfil_regra_tempo(0)) return 1;
  glem_aviso_curto(i18n("Este título ultrapassa os limites deste perfil."));
  return 0;
}

static int juntosFontePendente = -1, juntosFontePedido;
static unsigned juntosFonteGeracao;
static char juntosFonteAlvo[64];

static int senseReabrindoAutomatico(void);
static void tocarFonteInterno(int fonte, int manual, int farolReabrir, double farolPos) {
  int navegando = juntosui_escolhendo_filme();
  // farolReabrir: o titulo alvo e SEMPRE o da reproducao — player_indice()
  // devolve o ultimo titulo mesmo com o player fechado (detail pode estar
  // apontando para outro, ex.: vindo dos Ajustes).
  int doPlayer = farolReabrir || (player_aberto() && !navegando);
  int alvo = doPlayer ? player_indice() : detail_indice(), t = 0, e = 0;
  if (!perfilPermiteReproduzir(alvo)) { aguardandoFonte = 0; folhaParaTocar = 0; return; }
  if (doPlayer) player_episodio_atual(&t, &e);
  else detail_ep_foco(&t, &e);
  if (manual) consumirFolhaTocar(&t, &e);
  if (travaui_abrir_espera(alvo, t, e)) { aguardandoFonte = 0; folhaParaTocar = 0; return; }
  if (navegando) {
    const JsMotor *m = juntos_motor();
    const CatItem *c = cat_item(alvo);
    char ep[64];
    if (!m || !m->temSala || !c) return;
    if (t > 0 && e > 0) snprintf(ep, sizeof ep, "%s:%d:%d", c->imdb, t, e);
    else snprintf(ep, sizeof ep, "%s", c->imdb);
    if (strcmp(ep, m->sala.ep)) {
      if (stream_item(fonte) && stream_lista_do_alvo(ep)) {
        int pedido = juntos_escolher_titulo(c->imdb, t, e, c->titulo, c->poster);
        if (!pedido) return;
        juntosFontePedido = pedido;
        juntosFontePendente = fonte;
        juntosFonteGeracao = stream_lista_geracao();
        snprintf(juntosFonteAlvo, sizeof juntosFonteAlvo, "%s", ep);
      }
      return;
    }
  }
  {
    const Stream *s = stream_item(fonte);
    if (manual) {
      if (manual == 1) senseCancelarConserto();
      if (partes_sessao_lista() || parteFase != PF_NADA) {
        char alvoP[64];
        // START OVER CONFIRMADO ainda antes do ponto antigo (o guarda vale): o
        // ponto do arquivo FICA — o mesmo contrato do checkpoint, da troca de
        // parte e da saida; sair cedo, o Retomar reabre o arquivo de antes. Passou
        // do ponto antigo, o guarda cai e a troca o esquece como sempre (e a saida
        // da outra fonte o solta: arquivoAntigoSoltar).
        if (player_aberto() && !player_recomeco_ativo()) {
          alvoPlayer(alvoP, sizeof alvoP);
          partes_ponto_esquecer(alvoP, sessao_usuario(), perfis_ativo());
        }
        partes_sessao_parar("another source picked"); parteZerar();
      }
      novaGeracaoFonte(); limparFontePendente(); preparoEspera = 0;
    } else if (farolReabrir) {
      novaGeracaoFonte(); limparFontePendente(); preparoEspera = 0;
    }
    folhaParaTocar = 0;
    printf("fonte escolhida: %s\n", s ? s->rotulo : "?");
    // Medicao: a escolha automatica da sala (manual 0) nao e um motivo aqui.
    if (s && doPlayer && (farolReabrir || manual))
      player_inicio_motivo(farolReabrir ? PM_REPARO : manual == 1 ? PM_PESSOA
                           : fonte == stream_atual() ? PM_REPETE : PM_REPARO);
    // GUARDAR A ESCOLHA, e SO a manual. O que o automatico escolhe nao vira
    // preferencia: quem nunca abriu esta folha continua com a regra da
    // pontuacao para sempre, que e a condicao de nao quebrar o app de quem
    // nunca escolheu nada.
    if (s && manual == 1) {
      char base[24];
      idBaseDoTitulo(base, sizeof base);
      if (base[0]) fontepref_guardar(base, s);
      // A MARCA DA FOLHA SEGUE A ESCOLHA NOVA. Sem esta linha, reabrir a folha
      // logo depois de trocar de fonte mostraria "Sua escolha anterior" na
      // fonte antiga — a tela contradizendo o que a pessoa acabou de fazer.
      stream_preferir(fonte);
    }
    if (s) video_definir_dv(s->dolbyVision);
    if (s) video_definir_cabecalhos(s->cabecalhos);
    if (s) {
      aguardandoFonte=0;
      limparFonteVOD();
      int titulo = alvo;
      reabrirGuardar(titulo);
      // A IDENTIDADE A REABRIR (id base + tipo): a da sessao do player quando
      // o alvo e ela (o snapshot de player_abrir), nunca o slot relido — o
      // catalogo pode ter republicado o indice com o filme homonimo.
      { CatItem daSessao;
        if (doPlayer && player_ultimo_titulo(&daSessao, NULL, NULL)) reabrirCopia = daSessao; }
      CatItem pedido = reabrirCopia;
      int retomarSala = juntos_no_player(); // Explicit in-session source switch/retry.
      // START OVER: so a sessao VIVA leva a intencao adiante (inicioAntesDaTroca).
      inicioAntesDaTroca();
      double recusado = farolReabrir ? player_ponto_recusado() : 0.0;   // antes do player_abrir zerar
      if (player_aberto()) {
        if (manual || farolReabrir) player_encerrar_fonte();
        else {
          player_inicio_manter();   // a sala escolhendo sozinha e o mesmo pedido
          player_encerrar();
        }
      }
      diagnostico_cancelar_vazao();
#ifdef NV_SHOT_HOOKS
      if (shotAoFecharFonte) shotAoFecharFonte();
#endif
      // A identidade da intencao sai do titulo EFETIVAMENTE reaberto.
      if ((titulo = reabrirTitulo(titulo)) < 0) { player_inicio_soltar(); return; }
      // O ALVO REALMENTE ABERTO, ANTES DE ENTREGAR A FONTE: outro id, ou o
      // mesmo id com outro tipo (filme no lugar da serie), invalida a troca —
      // a URL do episodio nunca vai para outra identidade.
      { CatItem aberto;
        int temAberto = player_ultimo_titulo(&aberto, NULL, NULL);
        // Canal ao vivo nao tem titulo de sessao (player_ultimo_titulo = 0): fica de fora.
        if (pedido.imdb[0] && !nv_tipo_canal(pedido.tipo) &&
            (!temAberto || !reabertoCompativel(&aberto, &pedido, t, e))) {
          printf("[app] escolha de fonte: aberto %s/%s nao e o pedido %s/%s T%dE%d; troca invalidada\n",
                 temAberto ? aberto.imdb : "?", temAberto ? aberto.tipo : "?", pedido.imdb, pedido.tipo, t, e);
          fflush(stdout);
          inicioSessaoSoltar("[identidade incompativel na troca de fonte]");
          player_encerrar();
          return;
        } }
      if (retomarSala) juntos_retomar_player(0);
      if (doPlayer) falaAoReabrirFonte(alvo, titulo);
      // START OVER sobrevive a escolha de fonte: a intencao da sessao (mesmo
      // id/tipo, episodio e ciclo) e reaplicada ANTES do episodio, para
      // player_definir_episodio nao carregar o ponto salvo.
      double inicioRetomar = -1.0;
      CatItem reaberto;
      int temReaberto = player_ultimo_titulo(&reaberto, NULL, NULL);
      if (temReaberto && inicioSessaoVale(&reaberto, t, e)) {
        player_recomecar();
        if (inicioSessao.tocou) inicioRetomar = inicioSessao.pos;
        printf("[app] escolha de fonte: Start over mantido (%s T%dE%d, %s %.0f s)\n", inicioSessao.imdb, t, e,
               inicioSessao.tocou ? "segue de" : "do inicio,", inicioSessao.tocou ? inicioSessao.pos : 0.0);
        fflush(stdout);
      } else if (inicioSessao.ativo) {
        printf("[app] escolha de fonte: reaberto %d = %s/%s T%dE%d ciclo %u (intencao %s/%s T%dE%d ciclo %u)\n",
               titulo, temReaberto ? reaberto.imdb : "?", temReaberto ? reaberto.tipo : "?", t, e, detail_ciclo(), inicioSessao.imdb,
               inicioSessao.tipo, inicioSessao.t, inicioSessao.e, inicioSessao.ciclo);
        inicioSessaoSoltar("[outra identidade na troca de fonte]");
      }
      player_definir_episodio(t,e);
      if (recusado > 0.0) player_repor_ponto_recusado(recusado);
      // Enquanto a busca da fala ainda esta ativa, o salto para a cena ainda
      // nao aconteceu: enfileirar o ponto antigo desfaria esse salto.
      if (inicioRetomar > 0.0 && !buscaFala.texto[0]) player_definir_retomada_fonte(inicioRetomar);
      if (farolReabrir && farolPos >= 0.0) player_definir_retomada_fonte(farolPos);
      if (!manual && !farolReabrir && juntos_no_player()) {
        player_do_inicio(); // The room clock restores position after load.
        fonteVODAutomatica = 1;
        fonteVODTentativas = 1;
        fonteVODDesde = inicioPrazoFonte();
      }
      if (farolReabrir && senseReabrindoAutomatico()) stream_definir_atual_automatico(fonte);
      else stream_definir_atual(fonte);
      if (juntos_no_player()) juntos_fonte_escolhida();
      // Qualquer escolha nova invalida a resposta de um torrent anterior; o
      // motor P2P corta o pedido velho ja (sem isso a escolha nova esperaria
      // ate 55 s na fila do fio unico).
      torrentSessao++;
      p2pmotor_cancelar();
      p2p_cancelar();
      if (s->infoHash[0] && (!s->url[0] ||
          (fontefalha_ativa() && !s->urlP2P && s->foraCache && debrid_ativo()))) {
        pedirTorrentEscolhido(fonte);
      } else {
        // Fonte direta: o torrent do motor (se havia) para de baixar.
        p2pmotor_parar_fundo();
        if (player_id_canal()[0]) canalTentativas++;
        if (manual || farolReabrir) abrirFonteManualDireta(s);
        else if (player_id_canal()[0]) {
          static char viaProxy[NV_MEDIA_URL_MAX + 128];
          video_definir_mp4(stream_e_mp4(s));
          player_definir_fonte(urlCanal(s, viaProxy, sizeof viaProxy));
        } else { video_definir_mp4(stream_e_mp4(s)); definirFonteVOD(s->url); }
        // FONTE QUE O ADDON MARCA COMO FORA DE CACHE ("⏳", "[TB download]"):
        // tocar o link e o que manda o servico baixar, e o que o addon devolve
        // enquanto baixa e um clipe de aviso de ~8 s (registros 1136, 2191,
        // 2501). O clipe fecha o player sem nada na tela; o aviso diz o que
        // esta acontecendo e o que fazer.
        if (s->foraCache)
          player_toast_ex(i18n("Fora do cache: o debrid está baixando. Volte em alguns minutos."), 9000, "aj_download", PLR_TOM_LIMITE);
      }
      // A abertura direta monta outra sessao de fontes. Se nem o primeiro
      // quadro chegar, o Sense ainda precisa do ponto deste mesmo episodio.
      if (farolReabrir && farolPos >= 0.0 && isfinite(farolPos) && !player_id_canal()[0])
        fonteFalhaPos = farolPos;
      if (juntos_precarregando()) {
        printf("[juntos] source: selected source delivered to player\n");
        juntosui_sala_abriu();
      }
      // Escolha manual num canal tambem entra no watchdog: fonte viva escolhida
      // a dedo pode morrer igual.
      if (player_id_canal()[0]) {
        canalFonteIdx = fonte; canalFonteDesde = SDL_GetTicks();
      }
    }
  }
}

static void tocarFonteEscolhida(int fonte, int manual) {
  tocarFonteInterno(fonte, manual, 0, -1.0);
}

static FarolConserto senseConserto;
static PlrRecuperacao senseEspera;
static int senseConsertoMotivo;
static int senseConsertoTitulo = -1;
static double senseConsertoPosAudio = -1.0;

static int senseReabrindoAutomatico(void) {
  return farol_conserto_estado(&senseConserto) == FCS_OBSERVANDO;
}

static void senseCancelarConserto(void) {
  if (farol_conserto_estado(&senseConserto) != FCS_OCIOSO)
    farol_conserto_cancelar(&senseConserto);
  senseConsertoMotivo = 0;
  senseEspera = (PlrRecuperacao){0};
  senseConsertoTitulo = -1;
  senseConsertoPosAudio = -1.0;
}

// Zero desarma o prazo. Nao arredondar um tick par para o futuro: a subtracao
// sem sinal no mesmo quadro faria a abertura vencer em 4.294.967.295 ms.
static Uint32 inicioPrazoFonte(void) {
  Uint32 agora = SDL_GetTicks();
  return agora ? agora : UINT32_MAX;
}

// O decoder pode zerar o relogio antes de perder o sinal de pronto. A amostra
// saudavel acompanha inclusive uma busca intencional para o inicio do video.
static double posicaoRecuperacaoVOD(double pos, int falhou) {
  // Pronto nao implica seek aplicado. Mesmo uma amostra positiva pode
  // ser o inicio da fonte nova, antes de chegar ao ponto prometido.
  double alvo = player_retomada_fonte_pendente();
  if (alvo >= 0.0 && isfinite(alvo)) return alvo;
  // Alguns decoders publicam os primeiros décimos de segundo após reiniciar
  // o relógio. Só uma amostra saudável pode confirmar um retrocesso.
  if (falhou && fonteFalhaPos >= 0.0 && pos < fonteFalhaPos) return fonteFalhaPos;
  if (isfinite(pos) && (pos > 0.0 || (pos == 0.0 && !falhou))) return pos;
  return fonteFalhaPos >= 0.0 ? fonteFalhaPos : pos;
}
// O player ainda conhece o ultimo quadro e o tempo de buffer antes de
// parar o pipeline. Depois da parada a mesma espera acompanha o job.
static int esperarRecuperacaoVOD(void) {
  int silenciosa = player_recuperacao_automatica().ativa;
  player_voltar_a_esperar();
  return silenciosa;
}

static void retentarFonteTocada(const char *url) {
  double pos = posicaoRecuperacaoVOD(video_pos(), 1);
  fonteVODRetentou = 1;
  if (pos >= 0.0 && isfinite(pos)) {
    // Se a reabertura falhar antes do primeiro quadro, a proxima fonte herda o ponto.
    fonteFalhaPos = pos;
    player_definir_retomada_fonte(pos);
  }
  esperarRecuperacaoVOD();
  player_inicio_motivo(PM_REPETE);
  player_definir_fonte(url);
  fonteVODDesde = inicioPrazoFonte();
}
static double farolPosicaoRetomada(void) {
  double pos = posicaoRecuperacaoVOD(video_pronto() ? video_pos() : -1.0,
                                    video_falhou() || player_fonte_falhou());
  if (!(pos >= 0.0 && isfinite(pos))) pos = player_posicao_seg();
  return pos >= 0.0 && isfinite(pos) ? pos : -1.0;
}

// O Sense pode fechar e reabrir o player inteiro. So restaura a espera
// apos tocarFonteInterno verificar a identidade do titulo e do episodio.
static void farolReabrirFonte(int fonte, int manual, double pos) {
  player_voltar_a_esperar();
  tocarFonteInterno(fonte, manual, 1, pos);
  if (senseEspera.ativa && senseReabrindoAutomatico() && player_aberto())
    player_recuperacao_restaurar(senseEspera);
}

static void farolReabrirMesmaFonte(void) {
  int atual = stream_atual();
  if (atual < 0 || !stream_item(atual)) return;
  farolReabrirFonte(atual, 0, farolPosicaoRetomada());
}

static int farolExecutarAcaoApp(int acao, int persistir) {
  if (farolacao_fonte_acao_valida(acao))
    return farolacao_fonte_executar(acao, persistir);
  if (acao == FAROL_A_CONVERTER_AUDIO || acao == FAROL_A_TROCAR_FAIXA ||
      acao == FAROL_A_ALIVIAR_REABRIR) {
    FarolFatos f;
    farol_fatos_ler(&f);
    return farolacao_audio_executar(acao, &f);
  }
  if (farolacao_rede_acao_valida(acao))
    return farolacao_rede_executar(acao, persistir);
  if (acao == FAROL_A_ISOLAR_ADDON) {
    int r = farolacao_addon_isolar_lento();
    if (r == FAAD_OK && player_aberto() && !player_id_canal()[0]) {
      if (!farolacao_fonte_executar(FAROL_A_PROXIMA_FONTE, 0)) {
        player_inicio_motivo(PM_REPARO);
        player_voltar_a_esperar();
        buscarParaPlayerModo(1);
        aguardandoFonte = 1;
      }
      return 1;
    }
    return r == FAAD_OK ? 1 : 0;
  }
  return 0;
}

static int senseExecutarConserto(int acao) {
  senseConsertoPosAudio = -1.0;
  if (farolacao_fonte_acao_valida(acao)) return farolacao_fonte_executar_auto(acao);
  // Refazer toda a busca descartaria o contexto de edição da sessão.
  if (acao == FAROL_A_ISOLAR_ADDON)
    return farolacao_addon_isolar_lento() == FAAD_OK && farolacao_fonte_executar_auto(FAROL_A_PROXIMA_FONTE);
  if (!farolExecutarAcaoApp(acao, 0)) return 0;
  if (acao == FAROL_A_LIMPAR_CACHE || acao == FAROL_A_RECONECTAR_REDE)
    farolReabrirMesmaFonte();
  else if (acao == FAROL_A_TROCAR_FAIXA) {
    player_limpar_erro_fonte();
    double pos = video_pos_amostra(NULL);
    senseConsertoPosAudio = isfinite(pos) && pos >= 0.0 ? pos : 0.0;
  }
  return 1;
}

static void senseEscalarErroVOD(int motivo) {
  const Stream *caiu = stream_item(stream_atual());
  fonteVODAutomatica = 0;
  if ((motivo == 2 || motivo == 3) && rede_saude_offline())
    player_erro_fonte_motivo(i18n("A TV está sem internet."),
        i18n("Confira a internet da TV e tente de novo, ou escolha outra fonte."));
  else if (motivo == 2 || motivo == 3)
    player_erro_fonte_motivo(i18n(motivo == 2 ? "A fonte não respondeu a tempo."
                                              : "A fonte respondeu, mas não entregou dados suficientes."),
        // A causa fica no titulo. So o torrent fora do cache que caiu troca o conselho.
        caiu && caiu->foraCache && !caiu->cacheNativo && debrid_fora_de_cache() > 0 ? i18n("As fontes torrent desta lista não estão no cache do debrid")
        : i18n("Confira Ajustes > Esta TV > Teste de velocidade e veja se o arquivo é menor que o tamanho recomendado antes de relatar um problema de travamento."));
  else
    player_erro_fonte();
  folhaParaTocar = 1;
  player_inicio_folha();
  nomeParaFolha();
  stream_folha_abrir();
  stream_folha_contexto(i18n("Abra Fontes para escolher outra opção ou recarregar."));
  playetapa_log((motivo == 2 || motivo == 3) && rede_saude_offline() ? PE_OFFLINE
                : motivo == 2 ? PE_TIMEOUT : motivo == 3 ? PE_BUFFER : PE_PLAYER,
                stream_n(), motivo);
}

static void senseAvancarConserto(Uint32 agora) {
  int st = farol_conserto_estado(&senseConserto);
  if (st == FCS_OCIOSO) return;
  if ((!player_aberto() && !player_retido()) || player_id_canal()[0] ||
      (senseConsertoTitulo >= 0 && player_indice() != senseConsertoTitulo)) {
    senseCancelarConserto();
    return;
  }
  double pos = video_pronto() && video_tocando() ? video_pos_amostra(NULL) : -1.0;
  if (senseConsertoPosAudio >= 0.0 && pos <= senseConsertoPosAudio) pos = -1.0;
  int passo = farol_conserto_passo(&senseConserto, agora, pos);
  if (passo == FCP_CONSERTOU) {
    int a = farol_conserto_acao(&senseConserto);
    if (!senseEspera.ativa)
      player_toast_ex(i18n(farol_conserto_frase_acao(a)), 5000u, "aj_sparkles", PLR_TOM_FEITO);
    (void)farolilha_conserto(a, 1);
    senseCancelarConserto();
  } else if (passo == FCP_EXECUTAR_ALT) {
    int altAcao = farol_conserto_acao(&senseConserto);
    senseEspera = player_recuperacao_automatica();
    if (senseExecutarConserto(altAcao)) {
      if (!senseEspera.ativa)
        player_toast_ex(i18n(FT_SENSE_AUTO_ARRUMANDO), 3500u, "aj_sparkles", PLR_TOM_INFO);
    } else {
      int m = senseConsertoMotivo;
      senseCancelarConserto();
      if (!resolverOutroCorte(m)) senseEscalarErroVOD(m);
    }
  } else if (passo == FCP_ESCALAR) {
    int m = senseConsertoMotivo;
    senseCancelarConserto();
    if (!resolverOutroCorte(m)) senseEscalarErroVOD(m);
  }
}

static int senseTentarAutoHeal(int motivo) {
  if (player_id_canal()[0] || !player_aberto() || player_quer_sair()) return 0;
  Uint32 agora = SDL_GetTicks();
  int st = farol_conserto_estado(&senseConserto);
  if (st == FCS_OBSERVANDO) {
    player_registrar_erro_farol_silencioso();
    senseAvancarConserto(agora);
    return farol_conserto_estado(&senseConserto) == FCS_OBSERVANDO ? 1 : 0;
  }
  if (st == FCS_ESCALOU) return 0;
  player_registrar_erro_farol_silencioso();
  int sint = (motivo == 2 || motivo == 3 || motivo == 4) ? RES_S_TRAVA : RES_S_NAO_COMECA;
  farol_julgar(sint);
  const FarolVeredito *v = farol_veredito();
  int acao = (v && v->regra) ? v->regra->acao : FAROL_A_NENHUMA;
  int alt = (v && v->regra) ? v->regra->acaoAlt : FAROL_A_NENHUMA;
  if (!farol_conserto_acao_automatica(acao)) {
    if (farol_conserto_acao_automatica(alt)) {
      acao = alt;
      alt = FAROL_A_NENHUMA;
    } else {
      acao = FAROL_A_NENHUMA;
    }
  }
  if (!farol_conserto_acao_automatica(alt) || alt == acao) alt = FAROL_A_NENHUMA;
  if (acao == FAROL_A_NENHUMA) acao = FAROL_A_FONTE_OUTRO_FORMATO;
  if (alt == FAROL_A_NENHUMA && motivo == 3 && !farolacao_rede_buffer_maior_ativo())
    alt = FAROL_A_BUFFER_MAIOR;
  else if (alt == FAROL_A_NENHUMA && acao != FAROL_A_FONTE_OUTRO_FORMATO)
    alt = FAROL_A_FONTE_OUTRO_FORMATO;
  if (!farol_conserto_iniciar(&senseConserto, acao, alt, agora, farolanel_seq())) return 0;
  senseEspera = player_recuperacao_automatica();
  int execOk = senseExecutarConserto(acao);
  if (!execOk && alt != FAROL_A_NENHUMA && farol_conserto_acao_automatica(alt)) {
    farol_conserto_cancelar(&senseConserto);
    if (!farol_conserto_iniciar(&senseConserto, alt, FAROL_A_NENHUMA, agora, farolanel_seq()))
      return 0;
    acao = alt;
    execOk = senseExecutarConserto(acao);
  }
  if (!execOk && acao != FAROL_A_BUFFER_MAIOR && motivo == 3 && !farolacao_rede_buffer_maior_ativo()) {
    farol_conserto_cancelar(&senseConserto);
    acao = FAROL_A_BUFFER_MAIOR;
    if (!farol_conserto_iniciar(&senseConserto, acao, FAROL_A_NENHUMA, agora, farolanel_seq()))
      return 0;
    execOk = senseExecutarConserto(acao);
  }
  if (!execOk) {
    senseCancelarConserto();
    return 0;
  }
  senseConsertoMotivo = motivo;
  senseConsertoTitulo = player_indice();
  if (!senseEspera.ativa)
    player_toast_ex(i18n(FT_SENSE_AUTO_ARRUMANDO), 3500u, "aj_sparkles", PLR_TOM_INFO);
  printf("[sense] auto-heal iniciou acao=%d alt=%d motivo=%d\n", acao, alt, motivo);
  fflush(stdout);
  return 1;
}

static int senseTentarAutoHealEsgotamento(int estado, int motivo) {
  if (estado != FONTEFALHA_FIM || !motivo || aguardandoFonte != 2) return 0;
  aguardandoFonte = 0;
  outroCorteResolvido = 0;
  if (senseTentarAutoHeal(motivo)) {
    fonteVODDesde = inicioPrazoFonte();
    return 1;
  }
  if (outroCorteResolvido) return 1;   // ele escalou e a pergunta ja esta no ar
  aguardandoFonte = 2;
  return 0;
}

// A verificacao das alternativas comuns tambem pode esgotar a lista no
// worker. So uma falha real da reproducao atual chega ao Sense. Uma escolha
// explicita, uma lista substituida ou ainda parcial seguem o fluxo original.
static void concluirProximaVOD(int resultado, int conferidas, unsigned lista) {
  int motivo = fonteFalhaAutoHealMotivo;
  fonteFalhaAutoHealMotivo = 0;
  if (lista != stream_lista_geracao()) { fonteEscolhida = -1; return; }
  fonteEscolhida = resultado;
  // O consumidor ja cobra a candidata final; somar as anteriores do job.
  if (conferidas > 1) fonteVODTentativas += conferidas - 1;
  if (resultado < 0 && motivo && !addons_busca_parcial() &&
      !stream_regra_bloqueou() && !stream_folha_aberta() &&
      !senseTentarAutoHealEsgotamento(FONTEFALHA_FIM, motivo))
    fonteEsgotadaMotivo = motivo;
}

// O guia toma o foco. Aguarde as tentativas do player e do Sense e deixe
// uma unica folha resolver a falha, inclusive depois de a pessoa voltar.
static void orientarFalhaVOD(void) {
  if ((!player_aberto() && !player_mini_ativo()) || player_quer_sair() ||
      player_id_canal()[0] || !player_fonte_falhou()) {
    falhaVODOrientada = 0;
    return;
  }
  if (!player_aberto() || falhaVODOrientada || aguardandoFonte || tbRec.fase || video_reconectando() ||
      vodPreparo == PREPARO_ESPERANDO || farol_conserto_estado(&senseConserto) == FCS_OBSERVANDO) return;
  falhaVODOrientada = 1;
  if (!stream_folha_aberta() && !addonguia_aberto()) addonguia_falha();
}

// WATCH TOGETHER: o titulo que a sala pediu (convidado entrando, ou a sala
// trocou de episodio) abre como o Reproduzir do detalhe; a fonte do convidado
// sai da impressao do release da sala (juntosfonte), nao do automatico.
static Uint32 juntosListaDesde;

static int grupoLocalizarOuAdicionar(const char *imdb, const char *titulo,
                                     const char *poster, const char *tipo) {
  int idx = (imdb && imdb[0]) ? cat_indice_por_imdb(imdb) : -1;
  int i, n;
  if (idx < 0 && titulo && titulo[0]) {
    n = cat_n();
    for (i = 0; i < n; i++) {
      const CatItem *c = cat_item(i);
      if (c && c->titulo[0] && strcasecmp(c->titulo, titulo) == 0) {
        idx = i;
        break;
      }
    }
  }
  if (idx < 0 && imdb && imdb[0]) {
    CatItem novo;
    memset(&novo, 0, sizeof novo);
    snprintf(novo.imdb, sizeof novo.imdb, "%s", imdb);
    snprintf(novo.titulo, sizeof novo.titulo, "%s", (titulo && titulo[0]) ? titulo : imdb);
    snprintf(novo.tipo, sizeof novo.tipo, "%s",
             (tipo && (!strcmp(tipo, "series") || !strcmp(tipo, "show"))) ? "series" : "movie");
    if (poster && poster[0]) snprintf(novo.poster, sizeof novo.poster, "%s", poster);
    idx = cat_acrescentar(&novo);
  }
  return idx;
}

static void juntosAbrirEFonte(Uint32 agora) {
  char imdb[24], titulo[160], poster[512], alvo[64];
  int t, e;
  if (!juntos_no_player()) juntosFontePendente = -1;
  if (juntosui_pediu_fechar_player()) player_sair();
  if (juntosui_pediu_reproduzir()) { farolPendCancelar(); detail_pedir_reproduzir(); }
  if (juntosui_pediu_escolher_filme()) {
    juntos_trocar_titulo();
    detail_fechar_seco();
    trocarTela(TELA_BUSCA);
  }
  continuarGrupo();
  if (juntosui_pediu_escolher_grupo()) abrirGrupoDe(GRUPO_JUNTOS);
  {
    char grImdb[32] = {0}, grTit[160] = {0};
    // Uma troca de perfil ou a abertura de um PIN entre o passo de Celulares
    // e o resultado da votação também invalida o pedido de Juntos.
    if (grupoui_aberta() && !grupoNaSessaoAtual()) fecharGrupo();
    if (grupoui_pediu_assistir_juntos(grImdb, sizeof grImdb, grTit, sizeof grTit)) {
      const GrupoMotor *gm = grupo_motor();
      const char *grPoster = "";
      const char *grTipo = "movie";
      int i, idx;
      if (gm) {
        for (i = 0; i < gm->nPilha; i++) {
          if ((grImdb[0] && strcmp(gm->pilha[i].imdb, grImdb) == 0) ||
              (!grImdb[0] && gm->vencedorIdx == i)) {
            grPoster = gm->pilha[i].poster;
            grTipo = gm->pilha[i].tipo == GR_TIPO_SERIES ? "series" : "movie";
            break;
          }
        }
      }
      idx = grupoLocalizarOuAdicionar(grImdb, grTit, grPoster, grTipo);
      if (idx >= 0) {
        fecharGrupo();
        if (!travaui_abrir_espera(idx, 0, 0)) juntosui_abrir_folha(idx, 0, 0);
      }
    }
  }
  if (juntos_pediu_abrir(imdb, sizeof imdb, &t, &e, titulo, sizeof titulo, poster, sizeof poster)) {
    int idx = cat_indice_por_imdb(imdb);
    if (idx < 0) {
      static CatItem novo;
      memset(&novo, 0, sizeof novo);
      snprintf(novo.imdb, sizeof novo.imdb, "%s", imdb);
      snprintf(novo.tipo, sizeof novo.tipo, "%s", t > 0 ? "series" : "movie");
      snprintf(novo.titulo, sizeof novo.titulo, "%s", titulo);
      snprintf(novo.poster, sizeof novo.poster, "%s", poster);
      idx = cat_acrescentar(&novo);
    }
    if (idx >= 0) {
      if (travaui_abrir_espera(idx, t, e)) {
        printf("[juntos] source: blocked by series lock\n");
        juntos_sair();
        return;
      }
      printf("[juntos] source: opening paused player\n");
      int escolherFonteSala = juntos_escolhendo_fonte();
      limparFonteVOD();
      if (player_aberto() || player_retido()) player_encerrar();
      diagnostico_cancelar_vazao();
      player_inicio_pedido(SDL_GetTicks(), PLR_INICIO_SALA, 0, 0);
      player_abrir(idx, NULL);
      juntos_retomar_player(escolherFonteSala); // Explicit room/Rejoin opening.
      // Fechar o player anterior (troca de titulo) derrubou a tela da sala por
      // juntos_ao_voltar: sem reabrir aqui, o carregamento aparecia como filme.
      if (juntos_precarregando()) juntosui_sala_abriu();
      if (t > 0 && e > 0) player_definir_episodio(t, e);
      if (juntos_fase() != JF_PREPARADO) player_do_inicio(); // guests follow room time
      renovarListaDoPlayer();
      juntosListaDesde = 0;
      alvoPlayer(alvo, sizeof alvo);
      if (juntosFontePendente >= 0 && juntosFontePedido == juntos_titulo_confirmado() &&
          !strcmp(alvo, juntosFonteAlvo) &&
          juntosFonteGeracao == stream_lista_geracao() && stream_lista_do_alvo(alvo)) {
        int fonte = juntosFontePendente;
        juntosFontePendente = -1;
        tocarFonteEscolhida(fonte, 1);
      } else {
        juntosFontePendente = -1;
        // A sala nova escolhe a fonte sozinha (dono, 29/12). A folha abria aqui
        // antes de chegar fonte alguma, invisivel sob o lobby e comendo as teclas;
        // quem quer trocar usa "Escolher fonte" nos ajustes da sala.
        if (!juntos_escolhendo_fonte() && !tocarFonteGuardada(0)) aguardandoFonte = 1;
      }
      printf("[juntos] abrindo o titulo da sala\n");
    }
  }
  // Preparo sem fonte que sirva: a sala diz isso e oferece "Escolher fonte",
  // em vez de ficar em "Carregando" para sempre.
  if (juntos_no_player() && juntos_fase() == JF_PREPARADO && player_aberto() &&
      !aguardandoFonte && player_fonte_falhou()) juntos_marcar_sem_fonte();
  if (juntos_escolhendo_fonte() && player_aberto() && aguardandoFonte != 2) {
    int n, i;
    Uint32 tAgora = agora ? agora : 1;
    alvoPlayer(alvo, sizeof alvo);
    n = stream_lista_do_alvo(alvo) ? stream_n() : 0;
    if (!juntosListaDesde) juntosListaDesde = tAgora;
    if (n > 0) {
      // juntos_escolher_fonte le a lista contigua; stream_item devolve dela.
      const Stream *base = stream_item(0);
      if (base && stream_item(n - 1) == base + (n - 1)) {
        i = juntos_escolher_fonte(base, n, tAgora, juntosListaDesde);
        if (i >= 0) tocarFonteEscolhida(i, 0);
      }
    } else if (addons_estado() == ADD_VAZIO ||
               (Uint32)(tAgora - juntosListaDesde) >= JUNTOS_FONTE_ESPERA_MS) {
      juntos_marcar_sem_fonte();
    }
  }
  if (juntos_pediu_trocar_fonte() && player_aberto()) {
    char alvoTroca[64];
    int atual = stream_atual();
    player_inicio_motivo(PM_PESSOA);
    alvoPlayer(alvoTroca, sizeof alvoTroca);
    if (atual >= 0) stream_automatico_excluir(atual);
    if (stream_lista_do_alvo(alvoTroca) && stream_n() > 0) {
      stream_preferir(-1);
      juntos_preferir_reserva();
      int reserva = stream_preferida();
      if (reserva >= 0 && reserva != atual && stream_item(reserva)) {
        tocarFonteEscolhida(reserva, 0);
      } else {
        int abriuProx = 0;
        if (stream_proxima_vod(atual) >= 0) {
          player_voltar_a_esperar();
          abriuProx = pedirProximaFonteVOD(atual, 0);
        }
        if (!abriuProx) {
          juntos_marcar_sem_fonte();
          limparFonteVOD();
          folhaParaTocar = 1;
          player_inicio_folha();
          nomeParaFolha();
          stream_folha_abrir();
        }
      }
    } else {
      limparFonteVOD();
      player_voltar_a_esperar();
      buscarParaPlayerModo(1);
      aguardandoFonte = 1;
    }
  }
}

#ifdef NV_SHOT_HOOKS
void app_shot_escolher_fonte(int fonte) { tocarFonteEscolhida(fonte, 1); }
void app_shot_escolher_parte(int fonte, const PartesLista *l, int k) {
  FolhaIdent agora;
  folhaIdentAgora(&agora);
  abrirParte(fonte, l, k, &agora);
}
void app_shot_consumir_parte(void) { consumirEscolhaParte(); }
void app_shot_vigiar_partes(void) { vigiarPartes(); }
void app_shot_abrir_folha(void) { nomeParaFolha(); stream_folha_abrir(); }
void app_shot_marcar_assistido(void);
void app_shot_marcar_assistido(void) { marcarAssistidoSeSolicitado(); }
void app_shot_juntos_abrir(Uint32 agora) { juntosAbrirEFonte(agora); }
#endif

static void atualizarFolha(float dt, Uint32 agora) {
  stream_folha_atualizar(dt, agora);
  // Picks consume the latch before this step; every other close discards it.
  if (!stream_folha_aberta()) gravarFolhaTocar(0, 0, 0);
}

// Android's live buffer end is unknown (zero). READY video that is actually
// playing again also proves recovery; audio alone or continued buffering does not.
#ifdef NV_TPK
/* Samsung (.tpk): video_buffer_fim() is always 0 there (the host only gives a
 * percent), so the check below never cleared a VOD card. Log 21 (owner
 * 24/11/2026): "the source didn't respond" stayed while the original played.
 * The deadline's card goes once the video is playing, not buffering, and has
 * moved 1.5 s; the source is no longer counted as failed. Real player errors
 * (video_falhou) keep the card. */
static void recuperarErroPrazoTpk(void) {
  double p;
  if (!erroPrazoEm) return;
  if (!player_fonte_falhou() || player_id_canal()[0] || video_falhou() ||
      (!player_aberto() && !player_mini_ativo()) || stream_atual() != erroPrazoIdx) {
    erroPrazoEm = 0; return;
  }
  if (!video_pronto() || !video_tocando() || video_bufferando_ms()) { erroPrazoBase = -1; return; }
  p = video_pos();
  if (erroPrazoBase < 0) { erroPrazoBase = p; return; }
  if (p - erroPrazoBase < 1.5) return;
  printf("[fonte] the source plays after all (%.1f s -> %.1f s, %u ms after the message): message removed, source not counted as failed\n",
         erroPrazoBase, p, (unsigned)(SDL_GetTicks() - erroPrazoEm));
  fflush(stdout);
  player_limpar_erro_fonte();
  stream_vod_tocou(erroPrazoIdx);
  stream_automatico_readmitir(erroPrazoIdx);
  erroPrazoEm = 0;
}
#endif
static void recuperarErroFonte(void) {
#ifdef NV_TPK
  recuperarErroPrazoTpk();
#endif
  if ((player_aberto() || player_mini_ativo()) && player_fonte_falhou() &&
      player_tem_video() && !video_falhou() &&
      (video_buffer_fim() > 0.5 ||
       (player_id_canal()[0] && video_tocando() && !video_bufferando_ms())) &&
      video_pronto()) {
    printf("[player] a fonte voltou a entregar (buffer %.1fs): tirando o erro da tela\n",
           video_buffer_fim());
    fflush(stdout);
    player_limpar_erro_fonte();
    canalFonteDesde = SDL_GetTicks();
  }
}

#include "companionfaixas.inc"
#include "companion_acento.inc"

// Acrescenta sem repetir: o celular escolhe pelo texto.
static void compListaPor(char itens[][COMP_TRACK_MAX], int cap, const char *s) {
  char t[COMP_TRACK_MAX];
  if (!s || !s[0]) return;
  compCopiar(t, sizeof t, s);
  for (int i = 0; i < cap; i++) {
    if (!itens[i][0]) { memcpy(itens[i], t, strlen(t) + 1); return; }
    if (!strcmp(itens[i], t)) return;
  }
}

#include "companion_cofre.inc"
static void companionPublicarEstado(void) {
  CompEstadoTela st;
  memset(&st, 0, sizeof st);
  st.perfil = perfis_ativo();
  {
    const ContaPerfil *pa = perfis_item_ativo();
    if (pa && pa->nome[0]) compCopiar(st.perfilNome, sizeof st.perfilNome, pa->nome);
  }
  st.infantil = perfil_infantil_ativo() ? 1 : 0;

  if (tela == TELA_LOGIN || !login_concluido() ||
      tela == TELA_ESCOLHA_PERFIL || !perfilsel_concluido()) {
    st.emEscolha = 1;
    compCopiar(st.tela, sizeof st.tela, "escolha");
    companion_publicar_estado(&st);
    return;
  }
  if (travaui_pin_ativo()) {
    st.pinAtivo = 1;
    compCopiar(st.tela, sizeof st.tela, "pin");
    companion_publicar_estado(&st);
    return;
  }
  if (st.infantil) {
    compCopiar(st.tela, sizeof st.tela, "infantil");
    companion_publicar_estado(&st);
    return;
  }

  companionAcento(&st);
  compCofreCampo(&st);

  if (companionui_busca_ativa()) {
    compCopiar(st.tela, sizeof st.tela, "busca");
    compCopiar(st.consulta, sizeof st.consulta, companionui_busca_consulta());
    companion_publicar_estado(&st);
    return;
  }
  if (spot_aberto()) {   // quem digita no celular ve o campo que esta na TV
    compCopiar(st.tela, sizeof st.tela, "busca");
    compCopiar(st.consulta, sizeof st.consulta, spot_consulta());
    companion_publicar_estado(&st);
    return;
  }
  if (player_aberto() && !juntosui_cobre_tela())
    compCopiar(st.tela, sizeof st.tela, "player");
  else if (juntos_ativo())
    compCopiar(st.tela, sizeof st.tela, "sala");
  else if (tela == TELA_BUSCA)
    compCopiar(st.tela, sizeof st.tela, "busca");
  else if (detail_aberto()) {
    const CatItem *dci = cat_item(detail_indice());
    compCopiar(st.tela, sizeof st.tela,
               (dci && !strcmp(dci->tipo, "series")) ? "serie" : "detalhe");
  } else if (grupoui_aberta()) {
    compCopiar(st.tela, sizeof st.tela, "grupo");
  } else {
    compCopiar(st.tela, sizeof st.tela, "home");
  }

  if (tela == TELA_BUSCA)
    compCopiar(st.consulta, sizeof st.consulta, busca_consulta());

  if (player_aberto() && !player_arquivo_usb()) {   // O30: o arquivo do pendrive nao vai ao celular
    if (player_eh_canal()) {
      compCopiar(st.titulo, sizeof st.titulo, player_titulo_canal());
    } else {
      const CatItem *pci = cat_item(player_indice());
      if (pci) {
        int ti = 0;
        compCopiar(st.titulo, sizeof st.titulo, pci->titulo);
        compCopiar(st.imdb, sizeof st.imdb, pci->imdb);
        compCopiar(st.poster, sizeof st.poster, pci->poster);
        if (!strcmp(pci->tipo, "series")) {
          int pt = 0, pe = 0;
          player_episodio_atual(&pt, &pe);
          if (pt > 0 && pe > 0) snprintf(st.ep, sizeof st.ep, "T%dE%d", pt, pe);
        }
        if (pci->imdb[0] && trava_da_serie(pci->imdb, trava_perfil_ativo(), &ti, 1) > 0)
          st.trava = 1;
      }
    }
    if (player_com_video()) {
      int la = faixas_legenda_ativa();
      int nEmb = video_n_legenda();
      int aa = video_audio_atual();
      st.tocando = player_vai_tocar() ? 1 : 0;   // na espera da fonte nova o celular oferece Pausar
      if (legenda2_estado() == LEG2_ATIVA)
        st.segundaLegenda = !legenda2_traduzida() ? 1 :
          (ialegtrad_cobre(player_posicao_legenda_efetiva()) ? 2 : 0);
      st.pos = (int)player_posicao_seg();
      st.dur = (int)player_duracao_seg();
      if (la >= 0 && la < nEmb) {
        const VideoFaixa *lf = video_legenda(la);
        if (lf) compCopiar(st.legenda, sizeof st.legenda, lf->rotulo[0] ? lf->rotulo : lf->idioma);
      } else if (la >= nEmb) {
        const Legenda *ext = addons_legenda(la - nEmb);
        if (ext && (ext->rotulo[0] || ext->idioma[0]))
          compCopiar(st.legenda, sizeof st.legenda, ext->rotulo[0] ? ext->rotulo : ext->idioma);
        else if (faixas_legenda_externa_id()[0])
          compCopiar(st.legenda, sizeof st.legenda, i18n("Externa"));
      }
      if (aa >= 0 && aa < video_n_audio()) {
        const VideoFaixa *af = video_audio(aa);
        if (af) compCopiar(st.audio, sizeof st.audio, af->rotulo[0] ? af->rotulo : af->idioma);
      }
      for (int i = 0; i < nEmb; i++) {
        const VideoFaixa *f = video_legenda(i);
        if (f) compListaPor(st.legendas, COMP_LISTA_FAIXAS, f->rotulo[0] ? f->rotulo : f->idioma);
      }
      for (int i = 0; i < addons_n_legendas(); i++) {
        const Legenda *lg = addons_legenda(i);
        if (lg) compListaPor(st.legendas, COMP_LISTA_FAIXAS, lg->rotulo[0] ? lg->rotulo : lg->idioma);
      }
      for (int i = 0; i < video_n_audio(); i++) {
        const VideoFaixa *f = video_audio(i);
        if (f) compListaPor(st.audios, COMP_LISTA_FAIXAS, f->rotulo[0] ? f->rotulo : f->idioma);
      }
    }
  } else if (detail_aberto()) {
    const CatItem *dci = cat_item(detail_indice());
    if (dci) {
      int ti = 0;
      compCopiar(st.titulo, sizeof st.titulo, dci->titulo);
      compCopiar(st.imdb, sizeof st.imdb, dci->imdb);
      compCopiar(st.poster, sizeof st.poster, dci->poster);
      if (dci->imdb[0] && trava_da_serie(dci->imdb, trava_perfil_ativo(), &ti, 1) > 0)
        st.trava = 1;
    }
  }

  {
    int si = player_aberto() ? (player_eh_canal() ? -1 : player_indice())
                             : (detail_aberto() ? detail_indice() : -1);
    if (si >= 0) st.salvo = biblioteca_na_lista(si) ? 1 : 0;
  }
  for (int i = 0; i < buscasrec_n(); i++)
    compListaPor(st.recentes, COMP_LISTA_RECENTES, buscasrec_termo(i));

  if (juntos_ativo()) {
    const JsMotor *jm = juntos_motor();
    compCopiar(st.salaId, sizeof st.salaId, juntos_id());
    if (jm) {
      compCopiar(st.salaCod, sizeof st.salaCod, jm->sala.codigo);
      st.salaMembros = jm->sala.n;
      st.salaMax = jm->sala.max;
    }
    if (!st.titulo[0]) compCopiar(st.titulo, sizeof st.titulo, juntos_titulo());
  }

  companion_publicar_estado(&st);
}

static int compPediuSala = 0;
static Uint32 compPediuSalaEm = 0;
static char compUltSalaUrl[200];
static char compUltSalaId[40];
static unsigned compUltSalaGen = 0u;
static char compPediuSalaNome[COMP_NOME_MAX];

static void compPassoSala(Uint32 agora) {
  static unsigned ultimaGeracaoQr;
  static Uint32 ultimaTentativa;
  if (!juntos_ativo() || !juntos_id()[0]) {
    compPediuSala = 0;
    compUltSalaUrl[0] = '\0';
    compUltSalaId[0] = '\0';
    compUltSalaGen = 0u;
    compPediuSalaNome[0] = '\0';
    return;
  }
  {
    const char *sidAtual = juntos_id();
    unsigned genAtual = juntos_sessao_gen();
    if (strcmp(sidAtual, compUltSalaId) != 0 || genAtual != compUltSalaGen) {
      compCopiar(compUltSalaId, sizeof compUltSalaId, sidAtual);
      compUltSalaGen = genAtual;
      compUltSalaUrl[0] = '\0';
      compPediuSala = 0;
      compPediuSalaNome[0] = '\0';
    }
  }
  if (compPediuSala && (Uint32)(agora - compPediuSalaEm) > 10000u) {
    compPediuSala = 0;
    compPediuSalaNome[0] = '\0';
  }

  {
    const char *url = juntos_url_celular();
    const char *bil = juntos_bilhete_celular();
    const char *sid = juntos_id();
    const char *chaveEnvio = (url && url[0]) ? url : bil;
    const char *alvoNome = juntos_alvo_celular_nome();
    if (alvoNome && alvoNome[0] && chaveEnvio && chaveEnvio[0] && sid && sid[0] &&
        strcmp(chaveEnvio, compUltSalaUrl) != 0) {
      // Aguarda o Companion voltar do push sem tentar enviar a cada quadro.
      Uint32 emissao = juntos_url_celular_em();
      if (emissao && (Uint32)(agora - emissao) >= 10000u) return;
      if (ultimaGeracaoQr == juntos_qr_gen() && (Uint32)(agora - ultimaTentativa) < 500u) return;
      ultimaGeracaoQr = juntos_qr_gen();
      ultimaTentativa = agora;
      const char *cod = (bil && bil[0]) ? bil : NULL;
      if (!cod && url && url[0]) {
        const char *p = strstr(url, sid);
        if (p) cod = p + strlen(sid);
      }
      // Um QR manual é só para leitura na TV. O bilhete Companion é de uso
      // único e segue apenas para o aparelho escolhido, nunca para a lista.
      if (cod && cod[0] &&
          juntos_entregar_bilhete_celular(sid, juntos_sessao_gen(), cod, compPediuSalaNome,
                                           companion_enviar_bilhete_sala)) {
        compCopiar(compUltSalaUrl, sizeof compUltSalaUrl, chaveEnvio);
        if (compPediuSala) {
          compPediuSala = 0;
          compPediuSalaNome[0] = '\0';
          ilha_avisar("companion", ILHA_OK, "aj_smartphone",
                      i18n("Convite enviado ao celular."), 2500u, 0);
        }
      }
    }
  }
}

static char compResCmdImdb[COMP_IMDB_MAX];
static int  compResCmdNota10;
static int  compResCmdSpoiler;
static int  compDiaCmdTotal;

// Salvar/remover da biblioteca com o aviso da ilha (companion e Explorar).
static void salvarAlternarIndice(int idx) {
  const CatItem *c = cat_item(idx);
  if (!c) return;
  {
          int entrar = !biblioteca_na_lista(idx);
          if (!ilhasalvar_perguntar(c, entrar)) {
            biblioteca_alternar_lista(idx);
            salvos_definir(c, entrar);
            atividade_salvo(c, entrar);
            if (c->imdb[0]) ilhasalvar_remoto_fila(c, entrar);
            cat_definir_na_lista(idx, entrar);
            if (entrar && c->imdb[0]) {
              if (ajustes_salvos_no_trakt() && trakt_ativo())
                cat_marcar_fonte_imdb(c->imdb, CAT_FONTE_TRAKT);
              if (ajustes_salvos_no_simkl() && simkl_ativo())
                cat_marcar_fonte_imdb(c->imdb, CAT_FONTE_SIMKL);
            }
            ilhasalvar_aviso(c, entrar);
            if (player_aberto() && !juntosui_cobre_tela())
              player_toast_ex(entrar ? i18n("Salvo na biblioteca") : i18n("Removido da biblioteca"),
                              2500u, entrar ? "aj_check" : "aj_bookmark-x", PLR_TOM_FEITO);
          }
        }
}

static void companionExecutarCmd(const CompCmd *cmd, Uint32 agora) {
  if (!cmd || compRestritoAtual()) return;
  switch (cmd->tipo) {
    case COMP_CMD_PLAY:
    case COMP_CMD_PAUSA:
      if (player_aberto() && player_com_video()) {
        int pausado = player_pausado();
        if ((cmd->tipo == COMP_CMD_PLAY && pausado) ||
            (cmd->tipo == COMP_CMD_PAUSA && !pausado)) {
          SDL_Event ev;
          memset(&ev, 0, sizeof ev);
          ev.type = SDL_KEYDOWN;
          ev.key.keysym.sym = SDLK_PAUSE;
          player_evento(&ev);
        } else if (cmd->tipo == COMP_CMD_PAUSA) player_pausar(1);   // parado so na espera da fonte nova: nao volta sozinho
      }
      break;
    case COMP_CMD_SEEK_REL:
      if (player_aberto() && player_com_video() && !player_eh_canal()) {
        double alvo = (double)player_posicao_seg() + (double)cmd->delta;
        if (alvo < 0.01) alvo = 0.01;
        player_buscar_para(alvo);
      }
      break;
    case COMP_CMD_SEEK:
      if (player_aberto() && player_com_video() && !player_eh_canal()) {
        double alvo = (double)cmd->pos;
        if (alvo < 0.01) alvo = 0.01;
        player_buscar_para(alvo);
      }
      break;
    case COMP_CMD_LEGENDA:
      compTrocarLegenda(cmd->valor);
      break;
    case COMP_CMD_AUDIO:
      compTrocarAudio(cmd->valor);
      break;
    case COMP_CMD_ABRIR_BUSCA:
      if (companionui_busca_comando(cmd->valor)) break;
      if (spot_aberto()) { if (cmd->valor[0]) spot_texto_externo(cmd->valor); break; }   // o campo aberto e o do Spotlight
      /* Ao sair pelo QR, feche também a sessão local e a camada que a abriu. */
      if (companionui_busca_folha()) {
        if (resolver_aberto()) resolver_fechar();
        else if (tela == TELA_EXPLORAR) explorar_encerrar();
      }
      if (companionui_aberta()) companionui_fechar();
      if (central_aberta()) central_fechar();
      if (spainel_aberto()) spainel_fechar();
      if (menu_aberto()) menu_fechar();
      if (player_aberto() || player_retido()) player_encerrar();
      if (detail_aberto()) detail_fechar_seco();
      trocarTela(TELA_BUSCA);
      menu_definir_destino(MENU_BUSCAR);
      if (cmd->valor[0]) busca_definir_consulta(cmd->valor);
      break;
    case COMP_CMD_ASSISTIR:
      if (!cmd->imdb[0]) {
        if (detail_aberto() && perfilPermiteReproduzir(detail_indice())) {
          if (companionui_aberta()) companionui_fechar();
          if (central_aberta()) central_fechar();
          detail_pedir_reproduzir();
        }
        break;
      }
      {
        int k = cat_indice_por_imdb(cmd->imdb);
        int epT = 0, epE = 0;
        if (k >= 0 && !perfilPermiteReproduzir(k)) break;
        if (cmd->valor[0]) sscanf(cmd->valor, "T%dE%d", &epT, &epE);
        if (detail_aberto() && !epE) {
          const CatItem *cur = cat_item(detail_indice());
          if (cur && !strcmp(cur->imdb, cmd->imdb)) {
            if (companionui_aberta()) companionui_fechar();
            if (central_aberta()) central_fechar();
            if (spainel_aberto()) spainel_fechar();
            detail_pedir_reproduzir();
            break;
          }
        }
        {
          DeepLink dl;
          memset(&dl, 0, sizeof dl);
          dl.tipo = DL_TOCAR;
          compCopiar(dl.imdb, sizeof dl.imdb, cmd->imdb);
          if (epT > 0 && epE > 0) {
            dl.temporada = epT;
            dl.episodio = epE;
          }
          if (companionui_aberta()) companionui_fechar();
          if (central_aberta()) central_fechar();
          deeplinkAbrir(&dl);
        }
      }
      break;
    case COMP_CMD_SALVAR:
      {
        int idx = cmd->imdb[0] ? cat_indice_por_imdb(cmd->imdb)
                               : (detail_aberto() ? detail_indice()
                                                  : (player_aberto() ? player_indice() : -1));
        salvarAlternarIndice(idx);
      }
      break;
    case COMP_CMD_PEDIR_SALA:
      if (juntos_ativo() && juntos_id()[0] &&
          (!cmd->salaId[0] || strcmp(cmd->salaId, juntos_id()) == 0) &&
          juntos_pedir_celular_para(cmd->celId, cmd->celNome)) {
        compUltSalaUrl[0] = '\0';
        compPediuSala = 1;
        compPediuSalaEm = agora;
        compCopiar(compPediuSalaNome, sizeof compPediuSalaNome, cmd->celNome);
      }
      break;
    case COMP_CMD_GRUPO_VOTAR: {
      const GrupoMotor *gm = grupo_motor();
      int v = cmd->delta;
      if (cmd->valor[0]) {
        if (strcmp(cmd->valor, "super") == 0 || strcmp(cmd->valor, "2") == 0) v = GR_VOTO_SUPER;
        else if (strcmp(cmd->valor, "topo") == 0 || strcmp(cmd->valor, "sim") == 0 ||
                 strcmp(cmd->valor, "like") == 0 || strcmp(cmd->valor, "1") == 0) v = GR_VOTO_TOPO;
        else if (strcmp(cmd->valor, "passo") == 0 || strcmp(cmd->valor, "passar") == 0 ||
                 strcmp(cmd->valor, "nao") == 0 || strcmp(cmd->valor, "-1") == 0) v = GR_VOTO_PASSO;
      }
      if (gm && gm->fase == GR_VOTANDO &&
          grupoAceitaComando(cmd->salaId, gm->codigo) &&
          (v == GR_VOTO_PASSO || v == GR_VOTO_TOPO || v == GR_VOTO_SUPER)) {
        const char *curImdb = (gm->cartaAtual >= 0 && gm->cartaAtual < gm->nPilha)
                              ? gm->pilha[gm->cartaAtual].imdb : "";
        if (!cmd->imdb[0] || (curImdb[0] && strcmp(cmd->imdb, curImdb) == 0)) {
          grupo_votar(v);
        } else {
          GrupoMotor *mut = grupo_motor_mut();
          if (mut) {
            int euIdx = -1, cIdx = -1, i;
            for (i = 0; i < mut->nMembros; i++) {
              if (mut->membros[i].eu) { euIdx = i; break; }
            }
            if (euIdx < 0 && mut->nMembros > 0) euIdx = 0;
            for (i = 0; i < mut->nPilha; i++) {
              if (strcmp(mut->pilha[i].imdb, cmd->imdb) == 0) { cIdx = i; break; }
            }
            if (euIdx >= 0 && cIdx >= 0)
              grupo_motor_registrar_voto_membro(mut, euIdx, cIdx, v);
          }
        }
      }
      break;
    }
    case COMP_CMD_GRUPO_ABRIR_SALA: {
      char imdbSel[32] = {0}, titSel[160] = {0}, posterSel[512] = {0}, tipoSel[16] = {0};
      const GrupoMotor *gm = grupo_motor();
      int idx;
      if (!gm || !grupoAceitaComando(cmd->salaId, gm->codigo)) break;
      if (cmd->imdb[0]) snprintf(imdbSel, sizeof imdbSel, "%s", cmd->imdb);
      if (cmd->valor[0]) snprintf(titSel, sizeof titSel, "%s", cmd->valor);
      if (gm && gm->vencedorIdx >= 0 && gm->vencedorIdx < gm->nPilha) {
        const GrupoCarta *vc = &gm->pilha[gm->vencedorIdx];
        if (!imdbSel[0]) snprintf(imdbSel, sizeof imdbSel, "%s", vc->imdb);
        if (!titSel[0]) snprintf(titSel, sizeof titSel, "%s", vc->titulo);
        snprintf(posterSel, sizeof posterSel, "%s", vc->poster);
        snprintf(tipoSel, sizeof tipoSel, "%s", vc->tipo == GR_TIPO_SERIES ? "series" : "movie");
      }
      if (imdbSel[0] || titSel[0]) {
        if (grupoui_aberta()) fecharGrupo();
        idx = grupoLocalizarOuAdicionar(imdbSel, titSel, posterSel, tipoSel);
        if (idx >= 0 && !travaui_abrir_espera(idx, 0, 0))
          juntosui_abrir_folha(idx, 0, 0);
      } else if (gm && gm->fase == GR_MATCH) {
        grupo_pedir_assistir();
      }
      break;
    }
    case COMP_CMD_RESENHA_ATUALIZADA: {
      char lbUsar[COMP_URL_MAX] = {0};
      const char *msg;
      if (cmd->imdb[0]) {
        snprintf(compResCmdImdb, sizeof compResCmdImdb, "%s", cmd->imdb);
        compResCmdNota10 = cmd->nota10;
        compResCmdSpoiler = cmd->spoiler ? 1 : 0;
        if (cmd->linkLb[0]) {
          snprintf(lbUsar, sizeof lbUsar, "%s", cmd->linkLb);
          diario_definir_flags(0, cmd->imdb, 0, 0, 0, DIARIO_F_REVIEW, 0);
        } else {
          companion_resenha_link_lb(cmd->imdb, lbUsar, sizeof lbUsar);
        }
        companion_definir_resenha(cmd->imdb, cmd->nota10, cmd->spoiler, lbUsar);
        recomenda_resenhas_pedir(cmd->imdb);
      }
      msg = cmd->linkLb[0] ? i18n("Link do Letterboxd salvo pelo celular")
                           : i18n("Resenha atualizada pelo celular");
      if (player_aberto() && !juntosui_cobre_tela())
        player_toast_ex(msg, 2500u, "aj_smartphone", PLR_TOM_FEITO);
      else
        ilha_avisar("companion", ILHA_OK, "aj_smartphone", msg, 2500u, 0);
      break;
    }
    case COMP_CMD_DIARIO_ATUALIZADO: {
      const char *msg = i18n("Diário atualizado pelo celular");
      if (cmd->total > 0) compDiaCmdTotal = cmd->total;
      diarionuvem_sincronizar_agora();
      if (cmd->imdb[0]) recomenda_resenhas_pedir(cmd->imdb);
      {
        int tot = diario_n_titulos(0);
        if (compDiaCmdTotal > tot) tot = compDiaCmdTotal;
        companion_definir_diario(tot);
      }
      if (player_aberto() && !juntosui_cobre_tela())
        player_toast_ex(msg, 2500u, "aj_smartphone", PLR_TOM_FEITO);
      else
        ilha_avisar("companion", ILHA_OK, "aj_smartphone", msg, 2500u, 0);
      break;
    }
    default:
      break;
  }
}

static const char *grupoFaseStr(GrupoFase f) {
  switch (f) {
    case GR_VOTANDO:   return "votando";
    case GR_MATCH:     return "match";
    case GR_DESEMPATE: return "desempate";
    default:           return "montando";
  }
}

static void companionSincronizarContexto(void) {
  static int  grAtivo, grMembros = -1, grProntos = -1;
  static char grCod[GR_CODIGO_MAX], grFase[24], grVenc[160];
  static int  resAtivo, resNota = -1, resSpoiler = -1;
  static char resImdb[COMP_IMDB_MAX], resLb[COMP_URL_MAX];
  static int  diaInit, diaTotal = -1;
  static unsigned diaGen;

  if (compRestritoAtual()) {
    if (grAtivo) {
      companion_definir_grupo("", "", "", 0, 0);
      grAtivo = 0; grCod[0] = grFase[0] = grVenc[0] = '\0'; grMembros = grProntos = -1;
    }
    if (resAtivo) {
      companion_definir_resenha("", 0, 0, "");
      resAtivo = 0; resImdb[0] = resLb[0] = '\0'; resNota = resSpoiler = -1;
    }
    if (diaInit && diaTotal != 0) {
      companion_definir_diario(0);
      diaTotal = 0;
    }
    compResCmdImdb[0] = '\0';
    compResCmdNota10 = compResCmdSpoiler = 0;
    compDiaCmdTotal = 0;
    return;
  }

  /* Grupo */
  {
    const GrupoMotor *gm = grupo_motor();
    if (grupoui_aberta() && gm && gm->codigo[0]) {
      const char *fase = grupoFaseStr(gm->fase);
      const char *venc = (gm->fase == GR_MATCH && gm->vencedorIdx >= 0 && gm->vencedorIdx < gm->nPilha)
                         ? gm->pilha[gm->vencedorIdx].titulo : "";
      int i, prontos = 0;
      for (i = 0; i < gm->nMembros; i++) if (gm->membros[i].pronto) prontos++;
      if (!grAtivo || strcmp(grCod, gm->codigo) != 0 || strcmp(grFase, fase) != 0 ||
          strcmp(grVenc, venc) != 0 || grMembros != gm->nMembros || grProntos != prontos) {
        companion_definir_grupo(gm->codigo, fase, venc, gm->nMembros, prontos);
        grAtivo = 1;
        snprintf(grCod, sizeof grCod, "%s", gm->codigo);
        snprintf(grFase, sizeof grFase, "%s", fase);
        snprintf(grVenc, sizeof grVenc, "%s", venc);
        grMembros = gm->nMembros;
        grProntos = prontos;
      }
    } else if (grAtivo) {
      companion_definir_grupo("", "", "", 0, 0);
      grAtivo = 0; grCod[0] = grFase[0] = grVenc[0] = '\0'; grMembros = grProntos = -1;
    }
  }

  /* Resenha no detalhe / player */
  {
    const char *curImdb = "";
    const CatItem *ci = NULL;
    if (player_aberto() && !juntosui_cobre_tela()) ci = cat_item(player_indice());
    else if (detail_aberto()) ci = cat_item(detail_indice());
    if (ci && ci->imdb[0] && !usbvideos_e_id(ci->imdb)) curImdb = ci->imdb;
    if (curImdb[0]) {
      int nota10 = reacao_nota(curImdb);
      int spoiler = strcmp(curImdb, compResCmdImdb) == 0 ? compResCmdSpoiler : 0;
      char lb[COMP_URL_MAX] = {0};
      if (!nota10) {
        DiarioTitulo dt;
        if (diario_titulo(0, curImdb, &dt)) nota10 = dt.nota10;
      }
      if (!nota10 && strcmp(curImdb, compResCmdImdb) == 0) nota10 = compResCmdNota10;
      companion_resenha_link_lb(curImdb, lb, sizeof lb);
      if (!resAtivo || strcmp(resImdb, curImdb) != 0 || resNota != nota10 ||
          resSpoiler != spoiler || strcmp(resLb, lb) != 0) {
        companion_definir_resenha(curImdb, nota10, spoiler, lb);
        resAtivo = 1;
        snprintf(resImdb, sizeof resImdb, "%s", curImdb);
        resNota = nota10;
        resSpoiler = spoiler;
        snprintf(resLb, sizeof resLb, "%s", lb);
      }
    } else if (resAtivo) {
      companion_definir_resenha("", 0, 0, "");
      resAtivo = 0; resImdb[0] = resLb[0] = '\0'; resNota = resSpoiler = -1;
    }
  }

  /* Diario */
  {
    unsigned g = diario_geracao(0);
    if (!diaInit || g != diaGen) {
      int tot = diario_n_titulos(0);
      if (compDiaCmdTotal > 0 && tot >= compDiaCmdTotal) compDiaCmdTotal = 0;
      if (compDiaCmdTotal > tot) tot = compDiaCmdTotal;
      if (!diaInit || tot != diaTotal) {
        companion_definir_diario(tot);
        diaTotal = tot;
      }
      diaGen = g;
      diaInit = 1;
    } else if (compDiaCmdTotal > diaTotal) {
      companion_definir_diario(compDiaCmdTotal);
      diaTotal = compDiaCmdTotal;
    }
  }
}

// Pendrive que entra ou sai (Armazenamento). O convite leva a escolher os usos; nada muda
// sozinho. Na LG o pendrive so aparece se ja estava na TV ao ligar, entao nao ha aviso la.
static void pendrivePasso(Uint32 agora) {
  int ev = ajustes_lugares_passo(agora, player_aberto());
  static char tam[40];
  Lugar l[LUGAR_N];
  if (ev > 0) {
    IlhaModal m;
    IlhaAvisoEx a;
    memset(&m, 0, sizeof m); memset(&a, 0, sizeof a);
    lugares_ler(l);
    snprintf(tam, sizeof tam, "%u GB", (unsigned)((l[LUGAR_USB].total + (512u << 20)) >> 30));
    snprintf(m.titulo, sizeof m.titulo, "%s", i18n("Pendrive novo"));
    snprintf(m.linha, sizeof m.linha, "%s", tam);
    snprintf(m.texto, sizeof m.texto, "%s", i18n("Pode guardar o cache de filmes, a pausa da TV ao vivo e uma cópia dos ajustes. Nada do que está nele muda."));
    snprintf(m.icone, sizeof m.icone, "aj_usb");
    m.nBotoes = 2;
    snprintf(m.botao[0], sizeof m.botao[0], "%s", i18n("Escolher usos"));
    snprintf(m.botao[1], sizeof m.botao[1], "%s", i18n("Agora não"));
    if (layout_tv_ativo()) {
      snprintf(m.kicker, sizeof m.kicker, "%s", i18n("Armazenamento"));
      snprintf(m.botaoIcone[0], sizeof m.botaoIcone[0], "aj_hard-drive");
      snprintf(m.botaoIcone[1], sizeof m.botaoIcone[1], "aj_clock");
    }
    a.chave = "pendrive"; a.tipo = ILHA_INFO; a.icone = "aj_usb"; a.texto = i18n("Pendrive novo"); a.meta = tam; a.ms = 9000u; a.modal = &m;
    ilha_avisar_ex(&a);
  } else if (ev < 0) {
    int k, n = dvr_listar_agendados(NULL, 0), gravando = 0;
    DvrAgendamento *g = n > 0 ? malloc((size_t)n * sizeof *g) : NULL;
    if (g) { n = dvr_listar_agendados(g, n); for (k = 0; k < n; k++) gravando |= g[k].estado == DVR_AG_GRAVANDO; free(g); }
    ilha_retirar("pendrive");
    if (gravando) ilha_avisar("pendrive-saiu", ILHA_INFO, "aj_usb", i18n("O pendrive saiu. A gravação continua nesta TV."), 7000u, 0);
  }
}
#include "companionconvite.inc"
static void companionPasso(float dt, Uint32 agora) {
  if ((companionui_aberta() || companionui_folha_fechando()) && !celularesPermitidos())
    companionui_fechar_imediato();
  if (grupoui_visivel() && !grupoNaSessaoAtual()) fecharGrupo();

  companion_atualizar(agora);
  // A porta do Perfil já avança T-01 e T8. As demais entradas são globais.
  if (tela != TELA_PERFIL || !perfil_celulares_abertos()) companionui_atualizar(dt, agora);
  if (companionui_digitar_conectou()) { digitarcel_chamar(); busca_celular_novo(); spot_celular_novo(); }
  companionSincronizarContexto();
  companionPublicarEstado();
  { int b = ilhasinais_pediu_digitar();   // o aviso aberto na ilha do relogio
    if (companionui_digitar_visita()) b = 3;   // o mesmo botao, na folha Conectar celular
    if (b == 1) digitarcel_chamar();
    else if (b == 2) { if (spot_aberto()) spot_teclado_da_tv(); else if (tela == TELA_BUSCA) busca_teclado_da_tv(); }
    else if (b == 3) { if (spot_aberto()) digitarcel_visita(CELB_SPOT, "Buscar"); else if (tela == TELA_BUSCA) digitarcel_visita(CELB_BUSCA, "Buscar filmes e séries"); } }
  compPassoSala(agora);

  if (!compRestritoAtual() && sessao_logada()) {
    CompConfirmacao conf;
    CompCmd cmd;
    if (!companionui_aberta() && !central_aberta() && !registro_aberto() && !tecladocel_aberta() &&
        !ajustes_celular_pareando() && companion_pegar_confirmacao(&conf)) {
      companionui_abrir_confirmacao(&conf);
    }
    while (companion_pegar_cmd(&cmd))
      companionExecutarCmd(&cmd, agora);
    compCofrePasso();
  }

  if (!companionui_aberta()) {
    char av[COMP_AVISO_MAX];
    while (companion_pegar_aviso(av, sizeof av)) {
      if (tecladocel_aberta()) continue;   // a folha ja conta o que aconteceu
      if (sessao_logada() && tela != TELA_LOGIN && tela != TELA_ESCOLHA_PERFIL) {
        if (central_aberta())
          central_avisar(av);
        else if (player_aberto() && !juntosui_cobre_tela())
          player_toast_ex(av, 3000u, "aj_smartphone", PLR_TOM_INFO);
        else
          ilha_avisar("companion", ILHA_INFO, "aj_smartphone", av, 3000u, 0);
      }
    }
  }
}

// O ROTEADOR DA PAGINA DO TITULO: os pedidos que detail.c deixa (reproduzir,
// do inicio com alvo travado, fontes, marcar, assistido...) viram player,
// folha de fontes e escritas aqui. E o bloco de app_atualizar, sem mudanca;
// separado para as capturas do Fluxo 02 chamarem o roteador real.
static void rotearDetalhe(void) {
  // Start over: a sessao fechada (ou abandonada antes de tocar) leva a intencao.
  if (inicioSessao.ativo && !player_aberto() && !player_mini_ativo()) inicioSessaoSoltar("[sessao fechada]");
  // Botoes do detalhe: quem sabe que existe player e biblioteca e o roteador,
  // nao a tela de detalhe.
  if (detail_aberto()) {
    // Reproduzir sem escolher = modo automatico: a regra do stream_automatico
    // (MP4 4K Dolby Vision primeiro, senao o primeiro da lista) decide sozinha.
    // Sem lista, o player abre sem video em vez de nao abrir — a tela dizendo
    // que nao ha fonte e melhor que um botao que parece nao responder.
    // Ao abrir um titulo, perguntar as fontes JA — a busca leva segundos e
    // esperar o usuario apertar Reproduzir para so entao comecar faria a
    // primeira reproducao parecer travada.
    // O gatilho e o ID, nao o indice do titulo. Com o indice, mudar de EPISODIO
    // nao repetia a busca e a lista continuava a do episodio anterior — meia
    // correcao seria pior que nenhuma, porque a tela mostraria fontes de um
    // episodio com o nome de outro.
    // E DE NOVO QUANDO A LISTA DE ADDONS MUDA. Medido na C9 (20/09/2026): o
    // titulo aberto 3 s depois do arranque consultava os 4 addons do pacote
    // ("total 0"), a lista da conta chegava aos 5 s com 12, e ninguem repetia
    // a consulta — a folha de fontes ficava vazia ate trocar de titulo.
    { static char ultimoAlvo[64] = "";
      static unsigned ultimaVersao = 0;
      int i = detail_indice();
      const CatItem *ci = cat_item(i);
      char alvo[64];
      int esperaFoco = 0;
      idDoAlvo(ci, alvo, sizeof alvo);
      // ANDAR PELOS EPISODIOS NAO E PEDIR FONTES (PR #567): trocar so o
      // episodio do mesmo titulo espera o foco parar 1,2 s nele; titulo novo,
      // folha de Fontes aberta ou lista de addons mudada buscam na hora.
      { static char pendAlvo[64];
        static Uint32 pendDesde;
        char b1[24], b2[24];
        fontepref_id_base(alvo, b1, sizeof b1);
        fontepref_id_base(ultimoAlvo, b2, sizeof b2);
        if (ultimoAlvo[0] && strcmp(alvo, ultimoAlvo) && !strcmp(b1, b2) && !stream_folha_aberta()) {
          if (strcmp(pendAlvo, alvo)) { snprintf(pendAlvo, sizeof pendAlvo, "%s", alvo); pendDesde = SDL_GetTicks(); }
          esperaFoco = SDL_GetTicks() - pendDesde < 1200u;
        } }
      if (
#ifdef NV_DESKTOP_UI
          !uiPreview &&
#endif
          detail_ciclo() && !cwEspera && !player_visivel() && aguardandoFonte != 2 && ci && ci->imdb[0] && !esperaFoco &&
          (strcmp(alvo, ultimoAlvo) || (detail_aberto() && ultimaVersao != addons_versao()))) {
        if (!strcmp(alvo, ultimoAlvo)) printf("[addons] lista mudou: refazendo a busca de fontes de %s\n", alvo);
        snprintf(ultimoAlvo, sizeof ultimoAlvo, "%s", alvo);
        ultimaVersao = addons_versao();
        // A FICHA (meta) SAI ANTES DAS FONTES (R2): a pagina espera a ficha, nao
        // a lista de streams; o pedido de fontes segue logo depois, em paralelo.
        // Episodios do titulo aberto, na temporada onde o dono parou. Sai da
        // rede na hora: guardar a lista de episodios de 40 titulos no pacote
        // envelhecia a cada temporada nova.
        // No FILME o mesmo fio busca o /meta/movie quando o catalogo ainda nao
        // tem elenco: e de la que saem atores, direcao e generos da pagina.
        // Tipo incerto ("anime" do AIOMetadata) tambem: e o /meta que diz se
        // e serie, mesmo quando o catalogo ja trouxe elenco.
        if (!strcmp(ci->tipo, "series") || strcmp(ci->tipo, "movie") ||
            ci->nElenco == 0 || desc_elenco_precisa_pessoas(ci)) desc_episodios(i, 0);
        { stream_definir_alvo(alvo); servidores_dica(alvo, ci->titulo, srvidx_ano_de(ci->meta)); origemFontes(ci); addons_buscar(alvo, ci->tipo); }
        aquecerAoAbrirTitulo();
        // Legendas do OpenSubtitles junto: sao dezenas por titulo e a busca
        // leva segundos. Pedir so quando o dono abre a folha de faixas faria
        // ele esperar de olho numa lista vazia.
        addons_buscar_legendas(alvo, ci->tipo);
      } }
    aquecerQuandoChegarem();
    prepararAoAbrir();
    // "Assistir do comeco" (issue #46) segue o MESMO caminho do primario; a
    // unica diferenca e a trava de retomada, armada depois de o episodio ficar
    // definitivo — player_do_inicio sobrevive as re-chamadas tardias de
    // player_definir_episodio.
    int doInicio = detail_pediu_do_inicio();
    int pedidoUsuario = detail_pedido_usuario_pendente();
    int retomarExplicito = detail_retomar_explicito();
    const char *falaPedido = detail_fala_pendente();
    int querTocar = detail_pediu_reproduzir() || doInicio;
    Uint32 pedidoPlayEm = querTocar ? SDL_GetTicks() : 0;
    char lImdb[64];
    int lT = 0, lE = 0;
    unsigned lCiclo = 0;
    int lib = travaui_pediu_liberacao(lImdb, sizeof lImdb, &lT, &lE, &lCiclo);
    if (lib && cwPedido.ativo) {
      // OK longo num episódio pode abrir a trava diretamente na ficha.
      // Ao liberar, vale o episódio confirmado, sem herdar o link do cartão.
      // Consuma também o índice antigo para não desviar o próximo Play.
      const CatItem *alvo = cat_item(detail_indice());
      (void)travaui_ultimo_liberado(NULL, NULL, NULL);
      if (querTocar && !pedidoUsuario && lCiclo && lCiclo == detail_ciclo() &&
          lT > 0 && lE > 0 && alvo && !strcmp(alvo->imdb, lImdb) && cwPedidoValido()) {
        cwCancelar();
        cwTocarT = lT; cwTocarE = lE;
      }
      lib = 0;
    }
    if (pedidoUsuario) tocarInicio = 0;
    if (querTocar && tocarInicio) { doInicio = 1; tocarInicio = 0; }
    if (pedidoUsuario) {
      cwCancelar();
      // Pedido da propria ficha (Reproduzir/do inicio): uma folha de espera
      // dispensada nao deixa resquicio — o episodio gravado em cwTocar* (ou o
      // da cena ja segurada) nao pode reativar a trava por cima do episodio
      // que a pessoa acabou de escolher. "Assistir mesmo assim" volta por
      // detail_pedir_reproduzir (externo) e mantem o alvo da folha.
      if (travaSegurouAlvo) cenaPainelLimpar();
      travaSegurouAlvo = 0;
    } else {
      querTocar = cwConsumir(querTocar, &retomarExplicito, &pedidoPlayEm);
    }
    if (farolPendExec) {
      unsigned cicloAtual = detail_ciclo();
      if (doInicio || pedidoUsuario) {
        cwEspera = 0; cwTocarT = cwTocarE = 0; cwRewatch = -1;
        cwEsperaDesde = 0; memset(&cwEsperaItem, 0, sizeof cwEsperaItem);
        farolPendLimpar();
      } else if (!cicloAtual || cicloAtual != farolPendCiclo) {
        farolPendCancelar();
      } else if (querTocar) {
        if (!farolPendPediu) {
          farolPendCancelar();
        } else if (!farolPendValido()) {
          querTocar = 0;
          cwTocarT = cwTocarE = 0;
          cwRewatch = -1;
          farolPendLimpar();
        } else if (farolPendE > 0) {
          cwTocarT = farolPendT;
          cwTocarE = farolPendE;
        }
      } else if (!cwEspera) {
        cwTocarT = cwTocarE = 0;
        cwRewatch = -1;
        farolPendLimpar();
      }
    }
    // ALVO TRAVADO DA CONFIRMACAO (Start over / Resume do hero [spec]): o
    // episodio que a pessoa viu na pergunta vale sobre o slot do Continuar
    // assistindo e a cena do painel; se a pagina trocou de ciclo ou de titulo
    // entre o pedido e aqui, o pedido cai (nada toca o titulo errado).
    // A TRAVA DE SERIE pode segurar esse pedido (abaixo): o alvo e a intencao
    // (recomecar ou retomar) ficam em `confPend` ate "Assistir mesmo assim",
    // que volta como um pedido comum (detail_pedir_reproduzir) — sem eles a
    // liberacao retomaria do ponto salvo e recalcularia o episodio.
    int confAplicado = 0;
    { char aImdb[64], aTipo[16] = "";
      int aT = 0, aE = 0;
      unsigned aCiclo = 0;
      const CatItem *ciA = cat_item(detail_indice());
      if (confPend.ativo && (!ciA || strcmp(ciA->imdb, confPend.imdb) || strcmp(ciA->tipo, confPend.tipo) ||
                             confPend.ciclo != detail_ciclo() || !perfis_fonte_atual(confPend.sessao) ||
                             pedidoUsuario))
        confPend.ativo = 0;   // outra pagina, outro titulo ou outro pedido da pessoa
      // A espera fechou SEM liberar (Voltar): a intencao morre com ela.
      if (confPend.ativo && !lib && !travaui_aberta()) confPend.ativo = 0;
      if (detail_pediu_alvo_travado_obra(aImdb, sizeof aImdb, aTipo, sizeof aTipo, &aT, &aE, &aCiclo) && querTocar) {
        // A OBRA DO PEDIDO (id + TIPO + ciclo + T/E) ATE A ACAO: republicado o
        // catalogo entre o OK e aqui, o slot da pagina pode ter o filme
        // homonimo. A pagina e ancorada na obra realocada; sem ela, cai.
        if (!aCiclo || aCiclo != detail_ciclo() || detail_ancorar_obra(aImdb, aTipo) < 0) {
          printf("[detail] pedido da confirmacao descartado: a pagina mudou ou a obra %s/%s nao esta mais aqui\n",
                 aImdb, aTipo);
          fflush(stdout);
          querTocar = 0; doInicio = 0;
        } else {
          confAplicado = 1;
          snprintf(confPend.imdb, sizeof confPend.imdb, "%s", aImdb);
          snprintf(confPend.tipo, sizeof confPend.tipo, "%s", aTipo);
          confPend.t = aT; confPend.e = aE; confPend.ciclo = aCiclo; confPend.doInicio = doInicio; confPend.deCw = cwRetomar;
          confPend.sessao = perfis_sessao_geracao();
          confPend.retomarExplicito = retomarExplicito;
          if (aE > 0) { cwTocarT = aT; cwTocarE = aE; cwRewatch = -1; cenaPainelLimpar(); }
        }
      } else if (confPend.ativo && querTocar && lib && !strcmp(lImdb, confPend.imdb) && lT == confPend.t &&
                 lE == confPend.e && lCiclo == confPend.ciclo && detail_ancorar_obra(confPend.imdb, confPend.tipo) < 0) {
        printf("[detail] liberacao da confirmacao descartada: a obra %s/%s nao esta mais aqui\n", confPend.imdb,
               confPend.tipo);
        fflush(stdout);
        querTocar = 0; doInicio = 0; confPend.ativo = 0;
      } else if (confPend.ativo && querTocar && lib && !strcmp(lImdb, confPend.imdb) && lT == confPend.t &&
                 lE == confPend.e && lCiclo == confPend.ciclo) {
        // A liberacao DESTA espera: o pedido externo herda o alvo e a intencao.
        confAplicado = 1;
        doInicio = confPend.doInicio; cwRetomar = confPend.deCw;
        retomarExplicito = confPend.retomarExplicito;
        if (confPend.e > 0) { cwTocarT = confPend.t; cwTocarE = confPend.e; cwRewatch = -1; cenaPainelLimpar(); }
        printf("[detail] confirmacao liberada pela trava: %s T%dE%d %s\n", confPend.imdb, confPend.t,
               confPend.e, doInicio ? "do inicio" : "retomar");
        fflush(stdout);
        confPend.ativo = 0;
      }
    }
    { int libIdx = -1, libT = 0, libE = 0;
      if (querTocar && travaui_ultimo_liberado(&libIdx, &libT, &libE)) {
        if (libIdx >= 0 && libIdx != detail_indice()) {
          retomarExplicito = cwRetomar = 0;
          abrirPorIndice(libIdx);
        }
        if (libT > 0 && libE > 0) {
          if (libT != cwTocarT || libE != cwTocarE) retomarExplicito = cwRetomar = 0;
          cwTocarT = libT; cwTocarE = libE;
        }
      } }
    const JsMotor *salaJ = juntos_motor();
    const CatItem *tituloJ = cat_item(detail_indice());
    if (querTocar && juntos_trocando_titulo() && tituloJ) {
      int tJ = 0, eJ = 0;
      detail_ep_foco(&tJ, &eJ);
      juntos_confirmar_titulo(tituloJ->imdb, tJ, eJ, tituloJ->titulo, tituloJ->poster);
      querTocar = 0;
    }
    if (querTocar && juntos_no_player() && tituloJ) {
      char alvoJ[64];
      int tJ = 0, eJ = 0;
      if (cwTocarT >= 0 && cwTocarE > 0) {
        tJ = cwTocarT; eJ = cwTocarE;
        cat_id_stream(detail_indice(), tJ, eJ, alvoJ, sizeof alvoJ);
        cwTocarT = cwTocarE = 0;
      } else {
        detail_ep_foco(&tJ, &eJ);
        idDoAlvo(tituloJ, alvoJ, sizeof alvoJ);
      }
      if (salaJ && salaJ->temSala && !strcmp(salaJ->sala.ep, alvoJ)) juntosui_sala_abriu();
      else
        juntos_escolher_titulo(tituloJ->imdb, tJ, eJ, tituloJ->titulo, tituloJ->poster);
      cwCancelar();
      querTocar = 0;
    }
    // TRAVA DE SERIE: o episodio alvo alem do limite (quem esta a frente
    // espera) nao toca: abre a folha de espera, que tem "Assistir mesmo assim".
    if (querTocar && aguardandoFonte != 2) {
      int travaT = 0, travaE = 0, bloqueado = 0;
      const CatItem *ciTrava = cat_item(detail_indice());
      if (cwTocarT > 0 && cwTocarE > 0) {
        travaT = cwTocarT; travaE = cwTocarE;
        bloqueado = travaui_abrir_espera_ep(detail_indice(), travaT, travaE);
      } else if (cenaPainelParaFicha(ciTrava, &travaT, &travaE) && travaE > 0) {
        bloqueado = travaui_segurar_detalhe_em(travaT, travaE);
      } else {
        bloqueado = travaui_segurar_detalhe();
      }
      if (bloqueado) {
        cwTocarT = cwTocarE = 0;
        querTocar = 0; travaSegurouAlvo = travaE > 0;
        // O pedido espera a liberacao com alvo e intencao, venha da confirmacao,
        // do botao da pagina, do Sense ou do card de retomada: senao "Assistir
        // mesmo assim" volta como reproducao comum. Sem episodio no pedido, a
        // trava segurou o do foco da pagina.
        if (!confAplicado && (doInicio || cwRetomar || retomarExplicito) && ciTrava) {
          snprintf(confPend.imdb, sizeof confPend.imdb, "%s", ciTrava->imdb);
          snprintf(confPend.tipo, sizeof confPend.tipo, "%s", ciTrava->tipo);
          confPend.t = travaT; confPend.e = travaE;
          if (travaE <= 0) detail_ep_foco(&confPend.t, &confPend.e);
          confPend.ciclo = detail_ciclo(); confPend.doInicio = doInicio; confPend.deCw = cwRetomar;
          confPend.sessao = perfis_sessao_geracao();
          confPend.retomarExplicito = retomarExplicito;
          confAplicado = 1;
        }
        if (confAplicado) confPend.ativo = 1;
        cwCancelar();
      }
    }
    // PERFIL INFANTIL (perfilinfantil.h): so classificacao livre ou ate 10 anos.
    if (querTocar && !perfilPermiteReproduzir(detail_indice())) {
      cwCancelar();
      querTocar = 0;
    }
    if (querTocar && aguardandoFonte != 2) {
      if (farolPendExec && !doInicio) { cwEspera = 0; farolPendLimpar(); }
      marco("abrir: reproduzir pedido");
      // A tela abre JA, no estado "abrindo fonte", e a escolha acontece depois.
      // Escolher antes deixaria o botao sem resposta por segundos, e escolher
      // sem verificar entregava o video de aviso do debrid — que toca normal e
      // por isso passa por sucesso.
      const CatItem *ci = cat_item(detail_indice());
      limparFonteVOD();
      char alvoPreparo[64], basePreparo[24];
      int idxPreparado = -1;
      idDoAlvo(ci, alvoPreparo, sizeof alvoPreparo);
      if (ci && cwTocarT >= 0 && cwTocarE > 0)
        cat_id_stream(detail_indice(), cwTocarT, cwTocarE, alvoPreparo, sizeof alvoPreparo);
      else if (ci) {
        int cenaT = 0, cenaE = 0;
        if (cenaPainelParaFicha(ci, &cenaT, &cenaE))
          cat_id_stream(detail_indice(), cenaT, cenaE, alvoPreparo, sizeof alvoPreparo);
      }
      idBaseDoTitulo(basePreparo, sizeof basePreparo);
      int lembradaPreparo = basePreparo[0] ? fontepref_escolher(basePreparo) : -1;
#ifdef NV_ANDROID
      if (doInicio && preparo.token) {
        player_precarregar_cancelar(preparo.token); preparo.token = 0;
      }
#endif
      // Do Continuar assistindo com "Reusar o ultimo link": a fonte guardada
      // vem antes da que a pagina preparou (tocarFonteGuardada abaixo).
      int deCw = cwRetomar; cwRetomar = 0;
      int usouPreparo = !ajustes_fonte_manual() && !(deCw && ajustes_link_reusar()) &&
                       preparoUsar(alvoPreparo, lembradaPreparo, &idxPreparado);
      // Armado antes da abertura: o proximo quadro nao cancela o worker
      // quando a pagina do titulo cede lugar ao player.
      if (!usouPreparo && preparoEmCurso(alvoPreparo, lembradaPreparo)) {
        preparoEspera = 1; preparoLembradaPlay = lembradaPreparo;
      }
      diagnostico_cancelar_vazao();
      int abrindoPassivo = mnArmado && SDL_GetTicks() - mnArmadoEm <= 5000;
      if (abrindoPassivo) player_passivo_armar();
      int continuar = !doInicio && !abrindoPassivo && ci && ci->imdb[0] && retomarExplicito;
      // "Continuar" já expressa a escolha. O Play comum mantém a pergunta P8.
      // #1307: a preferência do cartão foi capturada na origem do pedido.
      // O reuso do link (deCw) também existe em ações sem essa permissão.
      player_retomar_decidido(continuar ? ci->imdb : NULL);
      player_inicio_pedido(pedidoPlayEm, continuar ? PLR_INICIO_RETOMAR : PLR_INICIO_ASSISTIR, usouPreparo, preparoEspera);
      player_abrir(detail_indice(), NULL);
      episodioDoDetalhe();
      // CW direto (issue #93): o episodio que o card anunciava vale sobre o
      // que episodioAlvo resolveu — ele e a unica copia fiel do "T/E do card"
      // quando a lista de episodios ainda esta a caminho.
      if (cwTocarT >= 0 && cwTocarE > 0) {
        player_definir_episodio(cwTocarT, cwTocarE);
        cwTocarT = cwTocarE = 0;
      }
      // Cena do painel: so aplica no Play desta mesma pagina deste titulo.
      if (cenaPainelE > 0) {
        int cenaT = 0, cenaE = 0;
        if (cenaPainelParaFicha(ci, &cenaT, &cenaE))
          player_definir_episodio(cenaT, cenaE);
        cenaPainelLimpar();
      }
      if (cwRewatch >= 0) { player_rewatch(cwRewatch); cwRewatch=-1; }
      if (doInicio) {
        int sT = 0, sE = 0;
        player_recomecar(); cenas_armar(NULL, 0, 0, 0, 0);
        player_episodio_atual(&sT, &sE);
        inicioSessaoArmar(ci, sT, sE);
      } else if (!abrindoPassivo && falaPedido) {
        // Ver a cena: a busca salta e termina; a intencao precisa sobreviver
        // a reabertura do Sense/Farol e a troca manual de fonte.
        int sT = 0, sE = 0;
        player_episodio_atual(&sT, &sE);
        inicioSessaoArmar(ci, sT, sE);
      } else {
        inicioSessaoSoltar("[outro pedido]");   // outro pedido: outra intencao
        if (!abrindoPassivo && !falaPedido) cenas_aplicar_ao_abrir();
      }
      falaAoAbrir(!abrindoPassivo && !doInicio ? falaPedido : NULL, ci && ci->imdb[0]);
      mnAoAbrirPlayer(abrindoPassivo);
      // O episodio so fica definitivo DEPOIS de abrir o player. Refaça sempre
      // o pedido de legenda nesse ponto; a busca de prefetch pode ter comecado
      // no episodio anteriormente focado e o worker agora troca para o pedido
      // mais recente sem publicar resultados velhos.
      if (ci && ci->imdb[0]) {
        char alvoLeg[64]; alvoPlayer(alvoLeg, sizeof alvoLeg);
        addons_buscar_legendas(alvoLeg, ci->tipo);
      }
      // A busca de fontes sai SEMPRE (renovarListaDoPlayer): com a fonte
      // guardada ela corre em segundo plano e so serve a folha e ao recuo.
      char alvoDefinitivo[64]; alvoPlayer(alvoDefinitivo, sizeof alvoDefinitivo);
      // O ARQUIVO GUARDADO VENCE O PREPARO: um especial/OVA (ou uma parte)
      // aberto pela lista volta no MESMO arquivo, nao na fonte que a pagina
      // preparou para o titulo (log da TV, 23/10: o Play do especial abriu a
      // fonte lembrada do episodio, um arquivo de 4 min).
      { PartesPonto ptG;
        if (!doInicio && partes_disponivel() && debrid_tb_disponivel() > 0 &&
            partes_ponto_pegar(alvoDefinitivo, sessao_usuario(), perfis_ativo(), &ptG)) {
          if (usouPreparo) { limparFonteVOD(); usouPreparo = 0; }
          if (preparoEspera) {
            printf("[partes] Play: the saved file wins over the prepared source\n");
            fflush(stdout);
          }
          preparoEspera = 0;
        } }
      if (usouPreparo && !strcmp(alvoDefinitivo, alvoPreparo)) {
        fontePedidoGeracao = novaGeracaoFonte();
        limparFontePendente();
        fonteEscolhida = idxPreparado; aguardandoFonte = 2;
        if (idxPreparado == -2 && fonteFalha &&
            pedirFonteJob(FJOB_FALHA, fontePedidoGeracao, NULL, 0) < 0) fonteEscolhida = -1;
      } else {
        if (usouPreparo) limparFonteVOD();
        renovarListaDoPlayer();
        if (tocarParteGuardada() || tocarFonteGuardada(deCw)) { preparoEspera = 0; }
        else {
          aguardandoFonte = 1;
          if (!doInicio) detalheSeguirDepoisDoFim(alvoDefinitivo);
        }
      }
    } else if (farolPendExec && !doInicio && (querTocar || !cwEspera)) {
      cwTocarT = cwTocarE = 0;
      cwRewatch = -1;
      farolPendLimpar();
    }
    if (detail_pediu_marcar()) {
      // Alterna no Trakt E no espelho local. O estado de partida vem de
      // ci->naLista, que a descoberta preencheu com a watchlist de verdade;
      // sem ele o botao adicionava de novo um titulo que ja estava la.
      int i = detail_indice();
      const CatItem *c = cat_item(i);
      // A INTENCAO E CAPTURADA ANTES DE QUALQUER ESCRITA, e as tres escritas
      // usam o MESMO valor. Antes cada linha relia `c->naLista`, e a segunda
      // ja lia o campo que a primeira tinha mudado — o "+" mandava ao Trakt o
      // oposto do que gravava no espelho local sempre que a ordem mudasse. E a
      // mesma disciplina que ctxmenu.c ja aplica (e que o teste de contrato
      // cobra la).
      int entrar = c ? !biblioteca_na_lista(i) : 0;
      // Primeira vez: a ilha pergunta onde o + salva e grava DEPOIS (ilhasalvar.c).
      if (c && ilhasalvar_perguntar(c, entrar)) c = NULL;
      // LOCAL SEMPRE, e primeiro. E o unico destino que sobrevive ao
      // fechamento do app sem depender de conta nenhuma; ver salvos.h. Sem
      // isto, quem nao tem Trakt vinculado apertava "+" e nao guardava nada.
      if (c) salvos_definir(c, entrar);
      if (c) atividade_salvo(c, entrar);   // ev=salvo para o Social (atividade.h)
      // O provedor remoto passa pela fila duravel da ilha: ela serializa a
      // escrita com as retomadas, guarda a intencao final e assina a conta.
      if (c) ilhasalvar_remoto_fila(c, entrar);
      if (c) cat_definir_na_lista(i, entrar);
      // Marca de Origem do servico que recebeu o pedido, para o filtro da
      // Biblioteca ja mostrar o titulo sem esperar o proximo ciclo.
      if (c && entrar && c->imdb[0]) {
        if (ajustes_salvos_no_trakt() && trakt_ativo()) cat_marcar_fonte_imdb(c->imdb, CAT_FONTE_TRAKT);
        if (ajustes_salvos_no_simkl() && simkl_ativo()) cat_marcar_fonte_imdb(c->imdb, CAT_FONTE_SIMKL);
      }
      biblioteca_alternar_lista(i);
      if (c) ilhasalvar_aviso(c, entrar);   // o voo da capa e o "Salvo em ..." na ilha
    }
    if (detail_pediu_fontes()) {
      // Sources comum da pagina: outra entrada, nao a do Start over.
      inicioSessaoSoltar("[Sources da pagina]");
      // A lembrada e localizada ANTES de abrir, para a folha ja desenhar a
      // marca no primeiro quadro. E so uma varredura da lista em memoria.
      char base[24];
      int epT, epE;
      // O pedido pode trazer um episodio travado (toque no card com
      // "Escolher a fonte ao reproduzir", ou "Fontes deste episodio" no
      // menu, #513): a folha rouba o foco e detail_ep_foco passa a responder
      // pelo episodio EM ANDAMENTO. O episodio travado vai por folhaTocarT/E,
      // NAO por cwTocar: esse e o slot do Continuar assistindo e os ramos de
      // cima (card, ilha, agenda) o reescrevem no quadro seguinte, com a
      // folha ainda aberta (#513). Sem trava (folha do titulo) zera, senao
      // um "Assistir T2E5" da agenda colaria no pedido.
      int temEp = detail_pediu_fontes_ep(&epT, &epE);
      gravarFolhaTocar(epT, epE, temEp);
      // Do not expose the previous episode's list during the focus debounce.
      if (temEp) {
        const CatItem *ci = cat_item(detail_indice());
        char alvo[64];
        cat_id_stream(detail_indice(), epT, epE, alvo, sizeof alvo);
        if (ci && alvo[0] && !stream_lista_do_alvo(alvo)) {
          stream_invalidar("episode selected for sources");
          stream_definir_alvo(alvo);
          addons_buscar(alvo, ci->tipo);
        }
      }
      idBaseDoTitulo(base, sizeof base);
      stream_preferir(base[0] ? fontepref_escolher_manual(base) : -1);
      nomeParaFolha(); stream_folha_abrir();
      stream_folha_servidor(detail_fonte_servidor());
    }
    // Drena tambem em app_atualizar() (ex.: escolha via menu nativo detmais_pediu_nativa()).
    if (detail_pediu_estilo_pagina()) abrirEstiloPaginaDetalhe();
  }
}
#ifdef NV_SHOT_HOOKS
void app_shot_rotear_detalhe(void) { rotearDetalhe(); }
void app_shot_abrir_amigo(const char *pessoaId) {
  amigoperfil_abrir(pessoaId);
  trocarTela(TELA_SOCIAL);
}
#endif

// Guia (Fluxo 05 V-06/V-10): um episodio entra no player com a sua T/E antes
// da fonte — sem isso o progresso de S1E2 gravava por cima do de S1E1.
// O pedido e amarrado ao perfil, ao tipo e ao id carimbado da busca: a lista
// de outro fluxo (Home, outro titulo, outro perfil) nunca abre a folha VOD.
static int guiaVodIdx = -1, guiaVodT, guiaVodE;
static uint64_t guiaVodPerfil;
static char guiaVodAlvo[64], guiaVodBase[64], guiaVodTipo[16];
// Filme e serie com o mesmo id Xtream ("g5-xtream:77") sao titulos distintos;
// um tipo incerto (anime, legado) casa com qualquer um. "show" (Trakt) e
// "series" sao o mesmo tipo: o filme de mesmo id nunca reaproveita o slot dele.
static const char *guiaTipoBase(const char *tipo) {
  return !strcmp(tipo, "show") ? "series" : tipo;
}
static int guiaTipoCasa(const char *a, const char *b) {
  a = guiaTipoBase(a); b = guiaTipoBase(b);
  int ca = !strcmp(a, "movie") || !strcmp(a, "series");
  int cb = !strcmp(b, "movie") || !strcmp(b, "series");
  return !ca || !cb || !strcmp(a, b);
}
// «Assistir mesmo assim» (travaui) devolve so (indice, T, E): o contexto do
// Guia que a trava reteve fica aqui e volta pela mesma entrada, com a V-19.
static struct {
  int ativa, index, t, e;
  uint64_t perfil;
  CatItem item;
  char url[4096];
} guiaTrava;
// Guardar do arquivo usa uma conexao: com uma so na conta, espera a TV parar o canal.
static int dvrContaEmUso(const char *canalId) {
  return player_id_canal()[0] && (player_aberto() || player_mini_no_guia_ativo()) && dvrregra_conexoes(canalId) == 1;
}
static void guiaTocarVod(const CatItem *origem, const char *url) {
  CatItem item = *origem;
  ProgRegistro reg;
  char cid[64], chave[96], alvo[64];
  int ep;
  if (!strcmp(item.tipo, "show")) snprintf(item.tipo, sizeof item.tipo, "series");
  ep = !strcmp(item.tipo, "series") && item.temporada >= 0 && item.episodio > 0;
  int t = ep ? item.temporada : 0, e = ep ? item.episodio : 0;
  int index = cat_indice_por_imdb_tipo(item.imdb, item.tipo);
  if (index < 0) {
    const CatItem *c = cat_item(index = cat_indice_por_imdb(item.imdb));
    if (c && !guiaTipoCasa(c->tipo, item.tipo)) index = -1;
  }
  // O ponto salvo vem do disco (prog_por_chave): com o catalogo em memoria
  // vazio, o item novo chegava sem percentual e Retomar comecava do zero.
  prog_content_id(cid, sizeof cid, item.imdb, NULL, NULL);
  prog_chave(chave, sizeof chave, cid, t, e);
  item.progresso = prog_por_chave(chave, &reg) && reg.durSeg > 0.0
                     ? (int)(reg.posSeg * 100.0 / reg.durSeg) : 0;
  // Os itens "g5-" sao do Guia: a copia segue o episodio pedido (T/E, nome e
  // ponto), senao a sessao de E2 levava o nome e o percentual de E1.
  if (index >= 0 && !strncmp(item.imdb, "g5-", 3)) {
    const CatItem *c = cat_item(index);
    if (c) {
      CatItem copia = *c;
      copia.temporada = item.temporada; copia.episodio = item.episodio;
      snprintf(copia.nomeEpisodio, sizeof copia.nomeEpisodio, "%s", item.nomeEpisodio);
      if (item.titulo[0]) snprintf(copia.titulo, sizeof copia.titulo, "%s", item.titulo);
      copia.progresso = item.progresso;
      cat_atualizar_item_sem_abas(index, &copia);
    }
  }
  if (index < 0) index = cat_acrescentar(&item);
  if (index < 0) return;
  if (travaui_abrir_espera(index, t, e)) {
    if (origem != &guiaTrava.item) guiaTrava.item = *origem;
    if (url != guiaTrava.url) snprintf(guiaTrava.url, sizeof guiaTrava.url, "%s", url);
    guiaTrava.index = index; guiaTrava.t = t; guiaTrava.e = e;
    guiaTrava.perfil = nv_perfil_sessao_ler();
    guiaTrava.ativa = 1;
    return;
  }
  guiaTrava.ativa = 0;
  if (player_aberto() || player_retido()) player_encerrar();
  novaGeracaoFonte(); limparFontePendente(); limparFonteVOD();
  int recomecar = g5ui_play_recomecar();
  player_inicio_pedido(SDL_GetTicks(), PLR_INICIO_GUIA, 0, 0);
  player_abrir(index, NULL);
  if (ep) player_definir_episodio(t, e);
  if (recomecar) {
    int sT = 0, sE = 0;
    player_recomecar();
    player_episodio_atual(&sT, &sE);
    inicioSessaoArmar(cat_item(index), sT, sE);
  } else inicioSessaoSoltar("[outro pedido do Guia]");
  if (url[0]) { player_definir_fonte(url); return; }
  // O id do EPISODIO vai aos addons e carimba a lista (como buscarParaPlayerModo).
  alvo[0] = 0;
  if (ep) cat_id_stream(index, t, e, alvo, sizeof alvo);
  // Addon com id de video proprio "<base>:<T>:<E>" ("tmdb:1399:12:34",
  // "kitsu:41370:2:5", T0 incluido): o id exato do addon vale no pedido e no
  // carimbo da lista; so sem ele cat_id_stream sintetiza o alvo.
  if (ep && !idbase_e_imdb(item.imdb)) {
    const char *explicito = g5ui_play_alvo();
    size_t base = idbase_len(item.imdb);
    int xt = -1, xe = -1;
    idbase_episodio(explicito, &xt, &xe);
    if (explicito[0] && idbase_len(explicito) == base && !strncmp(explicito, item.imdb, base) &&
        xt == t && xe == e)
      snprintf(alvo, sizeof alvo, "%s", explicito);
  }
  if (!alvo[0]) snprintf(alvo, sizeof alvo, "%s", item.imdb);
  // O par T/E e o que o PLAYER guarda (a serie sem temporada entra como T1:E1),
  // nao o pedido: a V-19 compara com player_episodio_atual.
  guiaVodIdx = index; player_episodio_atual(&guiaVodT, &guiaVodE);
  guiaVodPerfil = nv_perfil_sessao_ler();
  snprintf(guiaVodAlvo, sizeof guiaVodAlvo, "%s", alvo);
  snprintf(guiaVodBase, sizeof guiaVodBase, "%s", item.imdb);
  snprintf(guiaVodTipo, sizeof guiaVodTipo, "%s", item.tipo);
  stream_definir_alvo(alvo);
  addons_definir_origem(guia_vod_origem(item.origem)); addons_buscar(alvo, item.tipo); addons_definir_origem(NULL);
  aguardandoFonte = 1;
}
// V-19: a lista do titulo que o Guia pediu chegou com a escolha manual
// ligada — a folha abre no modo VOD (VM13) em vez da folha do player.
static int guiaFolhaVod(void) {
  int t = 0, e = 0, pedido = guiaVodIdx;
  const CatItem *c;
  guiaVodIdx = -1;
  // O slot do titulo vivo muda quando o catalogo remonta (player_indice): vale
  // a identidade (id base + tipo), nao o indice guardado no pedido.
  if (pedido < 0 || !nv_perfil_fonte_atual(guiaVodPerfil) ||
      !stream_lista_do_alvo(guiaVodAlvo)) return 0;
  c = cat_item(player_indice());
  if (!c || !idbase_mesmo(c->imdb, guiaVodBase) || !guiaTipoCasa(c->tipo, guiaVodTipo)) return 0;
  player_episodio_atual(&t, &e);
  if (t != guiaVodT || e != guiaVodE) return 0;
  return g5ui_fontes_vod_atual();
}
// O30: O ARQUIVO DO PENDRIVE QUE TOCA. O ponto fica so nesta TV; a retirada para o
// video sem trocar de fonte. Nada daqui vai para conta, celular, Discord ou log.
#define USB_ABRIR_PRAZO_MS 30000u
// Android: tirar o pendrive com arquivo aberto pode matar o processo sem aviso.
#ifdef NV_ANDROID
#define USB_PONTO_MS 10000u
#else
#define USB_PONTO_MS 30000u
#endif
static struct {
  int ativa, saiu, avisou, pausado, abriu;
  char id[24], cam[USBMEDIA_CAMINHO];
  double pos, dur, gravado;
  Uint32 grava, desde, falhou;
} usbS;
static void usbGravar(void) {
  if (usbS.dur > 1.0 && fabs(usbS.pos - usbS.gravado) >= 1.0) {
    usbvideos_ponto_gravar(usbS.id, usbS.pos, usbS.dur, ajustes_cw_concluido());
    usbS.gravado = usbS.pos;
  }
}
static void usbPasso(Uint32 agora) {
  const CatItem *ci;
  double p, d;
  int pausado;
  if (player_pediu_lista_usb()) ajustes_usb_voltar_lista();
  if (!usbS.ativa) return;
  ci = player_aberto() ? cat_item(player_indice()) : NULL;
  if (!ci || strcmp(ci->imdb, usbS.id)) {
    if (!usbS.saiu) usbGravar();
    usbS.ativa = 0;
    return;
  }
  if (usbS.saiu) return;
  if (usbvideos_sumiu(usbS.cam, agora)) {
    usbGravar();
    usbS.saiu = 1;
    // A ilha so promete o ponto que esta no disco: retirado com a pergunta de
    // retomada no ar, vale o ponto antigo; sem ponto, nada.
    p = d = 0;
    if (!usbvideos_ponto_ler(usbS.id, &p, &d)) p = 0;
    player_pendrive_saiu(p);
    return;
  }
  if (player_ponto_local(&p, &d)) { usbS.pos = p; usbS.dur = d; usbS.abriu = 1; }
  pausado = player_pausado();
  if (agora - usbS.grava >= USB_PONTO_MS || (pausado && !usbS.pausado)) { usbS.grava = agora; usbGravar(); }
  usbS.pausado = pausado;
  // Com o arquivo no lugar, o que o aparelho nao toca e o aviso de erro de sempre.
  if (video_pronto()) usbS.abriu = 1;
  if (video_falhou() || (!usbS.abriu && agora - usbS.desde >= USB_ABRIR_PRAZO_MS)) {
    if (!usbS.falhou) usbS.falhou = agora | 1u;
    if (!usbS.avisou && agora - usbS.falhou >= 1500u && !player_fonte_falhou()) {
      usbS.avisou = 1;
      player_erro_fonte_motivo(i18n("Não foi possível abrir a fonte"), "");
    }
  } else usbS.falhou = 0;
}
static void usbComecar(const char *id, const char *cam) {
  memset(&usbS, 0, sizeof usbS);
  snprintf(usbS.id, sizeof usbS.id, "%s", id);
  snprintf(usbS.cam, sizeof usbS.cam, "%s", cam);
  usbS.desde = usbS.grava = SDL_GetTicks();
  usbS.ativa = 1;
  usbvideos_vigiar_de_novo();
}
// A entrada do Guia (por quadro em app_atualizar): o titulo que a pessoa deu
// OK no Guia vai ao player com a sua T/E.
static void guiaVodEntrada(void) {
  CatItem item; char url[4096];
  if (aguardandoFonte != 2 && g5ui_play(&item, url, sizeof url)) {
    if (player_mini_no_guia_ativo()) player_fechar_mini();   // a previa do Guia sai da frente
    video_definir_cabecalhos(g5ui_play_cabecalhos());
    guiaTocarVod(&item, url);
  }
  { char id[96], tit[160];   // uma gravacao, pelos Ajustes: o mesmo item que o Guia monta
    if (aguardandoFonte != 2 && ajustes_pediu_gravacao(id, sizeof id, tit, sizeof tit, url, sizeof url)) {
      memset(&item, 0, sizeof item);
      snprintf(item.imdb, sizeof item.imdb, "dvr:%s", id);
      snprintf(item.titulo, sizeof item.titulo, "%s", tit[0] ? tit : i18n("Gravação DVR"));
      snprintf(item.tipo, sizeof item.tipo, "movie");
      guiaTocarVod(&item, url);
    } }
  { char id[24], tit[200], cam[USBMEDIA_CAMINHO];   // O30: um video do pendrive, pelos Ajustes
    if (aguardandoFonte != 2 && usbvideos_pediu(id, sizeof id, tit, sizeof tit, cam, sizeof cam)) {
      memset(&item, 0, sizeof item);
      snprintf(item.imdb, sizeof item.imdb, "%s", id);
      snprintf(item.titulo, sizeof item.titulo, "%s", tit);
      snprintf(item.tipo, sizeof item.tipo, "movie");
      // LG: o mesmo endereco pelo qual o cache do pendrive ja toca (file://). Android
      // tambem: o Media3 le file:// codificado (%, #, ? e espaco no nome).
#if defined(NV_WEBOS) || defined(NV_ANDROID)
      usbvideos_url(cam, 1, url, sizeof url);
#else
      usbvideos_url(cam, 0, url, sizeof url);
#endif
      video_definir_cabecalhos("");
      // Nada da fonte anterior vale para o arquivo (DV, MP4, provedor do erro).
      // O player anterior se encerra antes: o registro dele ainda le a fonte.
      if (player_aberto() || player_retido()) player_encerrar();
      { const char *x = strrchr(cam, '.');
        video_definir_dv(0);
        video_definir_mp4(x && (!strcasecmp(x, ".mp4") || !strcasecmp(x, ".m4v") || !strcasecmp(x, ".mov"))); }
      stream_definir_atual(-1);
      guiaTocarVod(&item, url);
      usbComecar(id, cam);
    } }
}

// A correspondencia do Next so vale para a sonda. Na folha, a unica
// preferencia que pode subir uma linha e a escolha salva pela pessoa.
static void abrirFolhaManualNext(void) {
  char base[24];
  idBaseDoTitulo(base, sizeof base);
  stream_preferir(base[0] ? fontepref_escolher_manual(base) : -1);
  folhaParaTocar = 1;
  player_inicio_folha();
  nomeParaFolha(); if (!guiaFolhaVod()) stream_folha_abrir();
}
// No modo manual ("Escolher a fonte ao reproduzir"), so pula a folha se houver
// correspondencia exata do Next/pos-fim E a prioridade nao for "Do addon" (3),
// onde a preferida seria ignorada. Quando pula, verifica APENAS essa candidata
// (FJOB_NEXT_MANUAL); se falhar ou em "Do addon", abre a folha sem tocar outra.
// Devolve 1 quando iniciou FJOB_NEXT_MANUAL, 0 quando abriu a folha manual.
static int iniciarEscolhaManualNext(unsigned geracao, int nextCorrespondente) {
  if (nextCorrespondente >= 0 && ajustes_fonte_prioridade() != 3) {
    preparoEspera = 0;
    fonteNextManualIdx = nextCorrespondente;
    if (pedirFonteJob(FJOB_NEXT_MANUAL, geracao, NULL, 0) >= 0) return 1;
    if (!aguardandoFonte) return 0;
    fonteNextManualIdx = -1;
  }
  aguardandoFonte = 0;
  abrirFolhaManualNext();
  return 0;
}
static int abrirFolhaManualSeNextFalhou(int eraNextManual) {
  if (!eraNextManual || player_id_canal()[0] || stream_n() <= 0) return 0;
  limparFonteVOD();
  abrirFolhaManualNext();
  return 1;
}
// Lote 6 (Fluxo 07). O marco é o crédito real ou, sem ele, 95%.
// A captura da conta e a escolha do episódio pertencem à UI. A tarefa
// persiste o progresso, mas só o vídeo que a originou pode exibir o aviso.
// Se o player já saiu, o caminho de player_saiu_visto usa a tela de destino.
static atomic_int celTarefa;          // 0 livre, 1 rodando, 2 pronta para join
static pthread_t celTarefaTid;
static CqdLocal *celTarefaDados;
static struct {
  NvPerfilSessao perfil;
  unsigned reproducao;
  int disparado, temporada, episodio;
} celOrigem;

static void *celTarefaFio(void *u) {
  cqd_local_atualizar(u);
  atomic_store(&celTarefa, 2);
  return NULL;
}

static void celTarefaColher(int avisar) {
  pthread_join(celTarefaTid, NULL);
  int mesmoPerfil = avisar && nv_perfil_sessao_atual(celOrigem.perfil) &&
                    cqd_local_ativo(celTarefaDados);
  free(celTarefaDados);
  celTarefaDados = NULL;
  atomic_store(&celTarefa, 0);
  if (mesmoPerfil) conquistas_aviso_armar_pronto();
}

static void celebracaoSaiuDoPlayer(void) {
  celOrigem.disparado = 0;
  conquistas_aviso_player_saiu();
}

static void celebracaoNoPlayer(void) {
  int emCurso = player_aberto() && !player_eh_canal();
  int video = emCurso && player_visivel() && player_tem_video();
  unsigned reproducao = player_reproducao_seq();
  int t = 0, e = 0;
  if (emCurso) player_episodio_atual(&t, &e);
  if (celOrigem.disparado && (!emCurso || reproducao != celOrigem.reproducao ||
      t != celOrigem.temporada || e != celOrigem.episodio ||
      !nv_perfil_sessao_atual(celOrigem.perfil))) celebracaoSaiuDoPlayer();
  // Juntos pode cobrir a reprodução sem encerrá-la. Espere a volta da imagem
  // para apresentar um prêmio que ficou pronto enquanto a tela estava coberta.
  if (atomic_load(&celTarefa) == 2 && (video || !celOrigem.disparado))
    celTarefaColher(celOrigem.disparado && video);
  if (!video || celOrigem.disparado || atomic_load(&celTarefa) ||
      !player_concluiu_assistido()) return;
  // O índice de catálogo pode mudar com a publicação de uma nova lista. A
  // cópia do player sobrevive a isso e um seek não cria outra reprodução.
  CatItem ci;
  if (!player_ultimo_titulo(&ci, &t, &e)) return;
  celOrigem.perfil = nv_perfil_sessao_ler();
  celOrigem.reproducao = reproducao;
  celOrigem.temporada = t;
  celOrigem.episodio = e;
  celOrigem.disparado = 1;
  celTarefaDados = cqd_local_fotografar(strcmp(ci.tipo, "series") ? ci.imdb : NULL);
  if (!celTarefaDados) return;
  atomic_store(&celTarefa, 1);
  if (pthread_create(&celTarefaTid, NULL, celTarefaFio, celTarefaDados) != 0) {
    free(celTarefaDados);
    celTarefaDados = NULL;
    atomic_store(&celTarefa, 0);          // a saída do player ainda arma o aviso
  }
}


// A-13. Faça uma única leitura na primeira apresentação de Home ou Perfil.
// Pulsos do player, a volta de uma folha ou uma animação não reabrem a página.
static void celebracaoNoDestino(int coberta) {
  static int destino = -1, pendente;
  static NvPerfilSessao sessao;
  if (tela != TELA_HOME && tela != TELA_PERFIL) {
    destino = -1;
    return;
  }
  if (destino != (int)tela || !nv_perfil_sessao_atual(sessao)) {
    destino = (int)tela;
    sessao = nv_perfil_sessao_ler();
    pendente = 1;
  }
  if (!pendente || coberta || player_aberto() || detail_aberto() ||
      !login_concluido() || !perfilsel_concluido() || !sessao_logada() ||
      (tela == TELA_HOME && !homePronta) || atomic_load(&celTarefa) ||
      conquistas_aviso_aberto() || caca_aviso_recente(NULL, 1500u)) return;
  pendente = 0;
  conquistas_aviso_recuperar();
}
// Somente nomes literais de blocos, sem dados do titulo ou da conta. O
// relatorio de quadro mede o total de upd; aqui separamos as pausas da UI.
#if defined(NV_ANDROID) || defined(NV_WEBOS) || defined(NV_TPK)
static void appTempo(Uint32 *marca, const char *bloco) {
  Uint32 fim = SDL_GetTicks(), ms = fim - *marca;
  if (ms > 16) printf("[ui-upd] bloco=%s ms=%u\n", bloco, (unsigned)ms);
  *marca = fim;
}
#define APP_TEMPO(bloco) appTempo(&marcaUi, bloco)
#else
#define APP_TEMPO(bloco) ((void)0)
#endif

// O Sense abriu a pagina do titulo `k` e pediu para tocar T/E nela, pelo caminho
// do cartao de retomada. Retomar vale como o do card de Continuar assistindo:
// "Reusar o ultimo link" toca a fonte guardada sem pedir a escolha de novo.
static void sensePedirNaPagina(int k, int modo, int t, int e, int decidiuRetomar) {
  if (k < 0 || !detail_aberto() || detail_indice() != k || !perfilPermiteReproduzir(k)) return;
  cwCancelar();
  if (e > 0) { cwTocarT = t; cwTocarE = e; }
  cwRetomar = modo == PED_RETOMAR;
  if (cwRetomar) cwVincular(cwCapturar(cat_item(k), SDL_GetTicks(), decidiuRetomar));
  if (modo == PED_INICIO) detail_pedir_do_inicio();
  else detail_pedir_reproduzir();
}

static void senseTocarNaPagina(int k, int modo, int t, int e) {
  sensePedirNaPagina(k, modo, t, e, modo == PED_RETOMAR && ajustes_cw_retomar_auto());
}

// "Tentar de novo", do erro do player e do diagnostico do Sense: a fonte da
// sessao reabre no ponto salvo; sem fonte escolhida, a busca recomeca. Canal
// reabre pelo zap zero, como o Recarregar dele.
static void playerTentarDeNovo(void) {
  int atual = stream_atual();
  const char *canal = player_id_canal();
  if (canal[0]) {
    CatItem it;
    if (guia_zap(canal, 0, &it)) tocarCanal(&it);
    return;
  }
  if (farol_sessao_reiniciar) farol_sessao_reiniciar();
  if (atual >= 0 && stream_item(atual)) {
    tocarFonteEscolhida(atual, 2);
  } else {
    player_inicio_motivo(PM_REPETE);
    player_voltar_a_esperar();
    buscarParaPlayerModo(1);
    aguardandoFonte = 1;
  }
}
// O diagnostico tambem oferece "Tentar de novo" com o video tocando (pausas,
// buffer baixo). Ai a mesma fonte reabre no lugar, no ponto exato: a guardada e
// a parte de um pacote nao tem lugar na lista (stream_atual() < 0), e o caminho
// do erro largaria o arquivo delas para buscar outro. Recusou, ou ja falhou:
// vale o do erro.
static void senseTentarAberto(void) {
  if (!player_id_canal()[0] && !player_quer_sair() && aguardandoFonte == 0 && !player_fonte_falhou() &&
      !video_falhou() && player_recarregar_vod()) {
    // O prazo da abertura e o de recarregarFonteVOD.
    if (fonteVODAutomatica) fonteVODDesde = inicioPrazoFonte();
    else fonteManualDesde = inicioPrazoFonte();
    return;
  }
  playerTentarDeNovo();
}
// O diagnostico conta a falha por alguns minutos com o player ja fechado: a
// nova tentativa abre a pagina do titulo da sessao e retoma o episodio dela.
static void senseTentarFechado(void) {
  CatItem c;
  int t = 0, e = 0, k;
  if (!player_ultimo_titulo(&c, &t, &e)) return;
  k = cat_indice_por_imdb_tipo(c.imdb, c.tipo);
  if (k < 0) k = cat_indice_por_imdb(c.imdb);
  if (k < 0 || !abrirPorIndice(k)) { app_abrir_titulo(c.imdb); return; }
  senseTocarNaPagina(k, PED_RETOMAR, t, e);
}

// OS PASSOS QUE PODEM ESPERAR NA PRIMEIRA HOME (espalha.h), um grupo por
// quadro, na ordem da fila. Ficam de fora, em todo quadro: a conferencia de dono
// (diario_dono, caca_dono_passo, dormiu_passo), as travas (travarede_passo), a
// supressao do perfil infantil (farolcompor_passo), o sync e o player.
// O Farol vem primeiro porque ele so acorda o fio que carrega o diario.
enum { PASSO_FAROL, PASSO_DIARIO, PASSO_NOMES, PASSO_CACA, PASSO_GUIA,
       PASSO_TRAILER, PASSO_AVISOS, PASSO_NUVEM, PASSOS_N };
static Espalha passos;
static uint64_t passosSessao;   // sessao de perfil que ja abriu a janela; 0 = nenhuma

// So com a Home sozinha: player, pagina, painel ou pedido da pessoa pode usar o
// que um passo adiado atualiza.
static int passosPodemEsperar(void) {
  return tela == TELA_HOME && !aguardandoFonte &&
         !player_aberto() && !player_retido() && !player_mini_ativo() && !trailer_aberto() &&
         !detail_aberto() && !vertudo_aberta() && !trilhas_aberta() && !conquistas_aberto() &&
         !ctx_aberto() && !spainel_aberto() && !central_aberta() && !senseui_aberto() &&
         !ilha_modal_aberto() && !spot_aberto() && !resolver_aberto() &&
         !avisos_aberto() && !avisos_cartao_aberto() &&
         !guia_visivel() && !guia_overlay_saindo();
}
static void passosQuadro(void) {
  if (passosSessao != perfilSessaoAplicada) {
    passosSessao = perfilSessaoAplicada;
    espalha_abrir(&passos, PASSOS_N);
  } else espalha_quadro(&passos);
}
// Confere a cada chamada: o pedido pode nascer no meio deste mesmo quadro.
static int passoVez(int grupo) {
  if (espalha_aberta(&passos) && !passosPodemEsperar()) espalha_fechar(&passos);
  return espalha_vez(&passos, grupo);
}
#if defined(NV_PLAYER_DEBUG) && (defined(NV_LINUX_DESKTOP) || defined(NV_DESKTOP_RELEASE))
// PLAYER LOCAL: NUVIO_TESTE_VIDEO=<arquivo> abre direto no player, com uma serie de
// exemplo (artes em NUVIO_TESTE_ARTES), sem conta nem addon. So no build de teste.
// NUVIO_TESTE_TELA=ajustes|biblioteca|busca|explorar|agenda|perfil: abre a tela direto (capturas).
static void testeTela(void) {
  static int feito; const char *q = getenv("NUVIO_TESTE_TELA");
  static const struct { const char *n; int t; } T[] = { { "ajustes", TELA_AJUSTES }, { "biblioteca", TELA_BIBLIOTECA }, { "busca", TELA_BUSCA }, { "explorar", TELA_EXPLORAR }, { "agenda", TELA_AGENDA }, { "social", TELA_SOCIAL }, { "esportes", TELA_ESPORTES } };
  if (feito || !q || SDL_GetTicks() < 7000) return;
  feito = 1;
  for (size_t i = 0; i < sizeof T / sizeof *T; i++) if (!strcmp(q, T[i].n)) { trocarTela(T[i].t); if (T[i].t == TELA_AJUSTES) ajustes_iniciar(); }
  if (!strcmp(q, "titulo")) abrirPorIndice(0);
  if (!strcmp(q, "menu")) menu_abrir();
  { const CatItem *c = cat_item(0); const char *A = getenv("NUVIO_TESTE_ARTES"); char arte[400]; snprintf(arte, sizeof arte, "%s/s1e04-w300.jpg", A ? A : "");
    if (c && !strcmp(q, "sono")) { DiarioEntrada e = { 0 }; snprintf(e.id, sizeof e.id, "tt11280740"); e.temporada = 1; e.episodio = 4; e.dormiuSeg = 1834; e.durSeg = 3430; dormiu_perguntar("Severance", arte, arte, &e); ilha_modal_abrir_teste(); }
    if (!strcmp(q, "minimizado")) { IlhaCartao k = { 0 }; snprintf(k.chave, sizeof k.chave, "teste"); snprintf(k.imdb, sizeof k.imdb, "tt11280740"); k.serie = 1; k.t = 1; k.e = 4; snprintf(k.titulo, sizeof k.titulo, "Severance"); snprintf(k.epNome, sizeof k.epNome, "The You You Are"); snprintf(k.arte, sizeof k.arte, "%s", arte); k.progresso = .33f; k.restanteMin = 38; ilha_cartao_teste(&k); } }
}
static void testeLocalPlayer(void) {
  static int feito;
  const char *v = getenv("NUVIO_TESTE_VIDEO"), *A = getenv("NUVIO_TESTE_ARTES");
  static CatItem c; static CatEp e[9];
  static const char *N[9] = { "Good News About Hell", "Half Loop", "In Perpetuity", "The You You Are", "The Grim Barbarity of Optics and Design", "Hide and Seek", "Defiant Jazz", "What's for Dinner?", "The We We Are" };
  static const char *P[5][3] = { { "Adam Scott", "Mark", "adam-scott" }, { "Britt Lower", "Helly", "britt-lower" }, { "John Turturro", "Irving", "john-turturro" }, { "Zach Cherry", "Dylan", "zach-cherry" }, { "Patricia Arquette", "Cobel", "patricia-arquette" } };
  static Uint32 fora;
  if (!v || !A || SDL_GetTicks() < 3500) return;
  if (player_aberto()) {
    static int audio;   // captura: a folha de Audio nao tem botao proprio no OSD novo
    fora = 0;
    { static int sala; const char *q = getenv("NUVIO_TESTE_SALA"); if (q && q[0] && !sala && SDL_GetTicks() > 9000) { sala = 1; if (atoi(q) >= 0) juntos_teste_sala(atoi(q)); } }
    if (!audio && getenv("NUVIO_TESTE_AUDIO") && SDL_GetTicks() > 15000) { audio = 1; faixas_abrir_em(0); }
    { static int ed; const char *q = getenv("NUVIO_TESTE_AUDIO"); if (!ed && q && atoi(q) >= 2 && SDL_GetTicks() > 21000) { ed = 1; faixas_teste_lista(atoi(q)); } }
    if (!audio && getenv("NUVIO_TESTE_NOTA") && SDL_GetTicks() > 24000) { audio = 1; reacao_player_avaliar(cat_item(player_indice()), 1, 4, SDL_GetTicks()); }
    return;
  }
  if (!fora) fora = SDL_GetTicks();
  if (feito && SDL_GetTicks() - fora < 1500) return;   // saiu do player: volta sozinho
  feito = 1; fora = 0;
  snprintf(c.tipo, sizeof c.tipo, "series"); snprintf(c.titulo, sizeof c.titulo, "Severance"); snprintf(c.imdb, sizeof c.imdb, "tt11280740");
  snprintf(c.meta, sizeof c.meta, "2022 \xc2\xb7 57 min \xc2\xb7 Drama");
  snprintf(c.sinopse, sizeof c.sinopse, "Mark descobre mais sobre Petey. A rebeldia de Helly cresce, e uma sess\xc3\xa3o de bem-estar abala Irving.");
  snprintf(c.backdrop, sizeof c.backdrop, "%s/severance-hero.jpg", A); snprintf(c.logo, sizeof c.logo, "%s/severance-logo.png", A);
  snprintf(c.nomeEpisodio, sizeof c.nomeEpisodio, "%s", N[3]); c.temporada = 1; c.episodio = 4;
  for (int i = 0; i < 5; i++) { snprintf(c.elenco[i].nome, 64, "%s", P[i][0]); snprintf(c.elenco[i].papel, 64, "%s", P[i][1]); { static const long T[5] = { 36801, 1016168, 1241, 1470777, 4687 }; c.elenco[i].tmdb = T[i]; } snprintf(c.elenco[i].foto, 512, "%s/elenco-%s.jpg", A, P[i][2]); }
  c.nElenco = 5;
  cat_definir(&c, 1);
  for (int i = 0; i < 9; i++) { e[i].temporada = 1; e[i].episodio = i + 1; snprintf(e[i].nome, sizeof e[i].nome, "%s", N[i]); snprintf(e[i].thumb, sizeof e[i].thumb, "%s/s1e0%d-w300.jpg", A, i + 1); e[i].notaImdb = 80 + i; e[i].nota = 78 + i; }
  cat_definir_episodios(0, e, 9);
  player_abrir(0, v);
  player_definir_episodio(1, 4);
  { static Stream f[6];   // fontes de exemplo: todas apontam para o mesmo video
    static const struct { const char *r, *p; int alt, dv, at; long mb; } X[6] = {
      { "Severance.S01E04.2160p.ATVP.WEB-DL.DV.HDR10.DDP5.1.Atmos", "Torrentio", 2160, 1, 1, 18842 },
      { "Severance.S01E04.2160p.BluRay.REMUX.HDR10.TrueHD.7.1.Atmos", "Comet", 2160, 0, 1, 55400 },
      { "Severance.S01E04.2160p.WEB-DL.HDR10.DDP5.1.HEVC", "Torrentio", 2160, 0, 0, 15260 },
      { "Severance.S01E04.1080p.BluRay.REMUX.DTS-HD.MA.5.1", "Comet", 1080, 0, 0, 11470 },
      { "Severance.S01E04.1080p.ATVP.WEB-DL.DDP5.1.H.264", "Torrentio", 1080, 0, 0, 4710 },
      { "Severance.S01E04.720p.WEB.x265.AAC", "Comet", 720, 0, 0, 840 } };
    memset(f, 0, sizeof f);
    for (int i = 0; i < 6; i++) {
      snprintf(f[i].rotulo, sizeof f[i].rotulo, "%s", X[i].r); snprintf(f[i].provedor, sizeof f[i].provedor, "%s", X[i].p);
      snprintf(f[i].descricao, sizeof f[i].descricao, "\xf0\x9f\x8e\xac Severance S01E04 \xc2\xb7 The You You Are\n\xf0\x9f\x8e\xa5 %s \xc2\xb7 43 Mbps\n\xf0\x9f\x94\x8a DD+ 5.1 \xc2\xb7 English\n\xf0\x9f\x92\xbe %.1f GB \xc2\xb7 %s", X[i].r + 17, X[i].mb / 1024.0, X[i].p);
      snprintf(f[i].url, sizeof f[i].url, i && getenv("NUVIO_TESTE_AUDIO") ? "%s?%d" : "%s", v, i); snprintf(f[i].audioIdiomas, sizeof f[i].audioIdiomas, "en");
      f[i].altura = X[i].alt; f[i].dolbyVision = X[i].dv; f[i].dolbyAtmos = X[i].at; f[i].tamanhoMB = X[i].mb; f[i].badges = badges_detectar(X[i].r);
      f[i].emCache = i == 0 || i == 4; f[i].mp4 = i == 0 || i == 5;   // para ver os filtros escondendo parte da lista
    }
    stream_definir_alvo("tt11280740:1:4"); stream_definir_lista(f, getenv("NUVIO_TESTE_P2P") ? 0 : 6); stream_definir_atual(0); }
  trocarTela(TELA_PLAYER);
}
#endif

// RECARREGAR A LISTA NA FOLHA DE FONTES com o filme no ar. A busca nova zera a
// sessao de fontes, e o filme ficava sem vigia: travado, nao trocava mais. O que
// toca passa a ser a fonte aberta fora da lista, como a do Continuar, e
// vigiarFonteGuardada/vigiarTravadaGuardada cuidam dela com a lista nova.
// Escolha a mao sem troca automatica continua sem troca; so o prazo dela fica.
static void recarregarListaDoPlayer(void) {
  static Stream s;
  const Stream *at = stream_item(stream_atual());
  // Com a pergunta do outro corte por baixo nada toca: so a lista nova.
  int auto_ = !player_id_canal()[0] && !aguardandoFonte && parteFase == PF_NADA && !player_outro_corte_aberta() &&
              (fonteVODAutomatica || guardadaTocando || voltaAtiva);
  Uint32 manual = fonteManualDesde, desde = fonteVODAutomatica ? fonteVODDesde : voltaDesde;
  double pos = fonteFalhaPos;
  int quedaAntes = queda, tocou = vodTocou, pausada = quedaPausada;
  int automatica = fonteVODAutomatica || guardadaAutomatica;
  const char *url = queda == QUEDA_SEM_INTERNET ? quedaUrl : player_fonte_url();
  if (auto_ && !fonteVODAutomatica) at = &voltaFonte;
  auto_ = auto_ && at && (at->url[0] || (url && url[0]));
  if (auto_) {
    s = *at;
    // Vale a que toca: torrent resolvido pelo app nao tem URL na linha, e a
    // recuperacao do TorBox abre um link novo sem mudar a linha.
    if (url && url[0]) snprintf(s.url, sizeof s.url, "%s", url);
  }
  buscarParaPlayerModo(1);
  if (player_id_canal()[0] || aguardandoFonte) return;
  fonteFalhaPos = pos;
  fonteManualDesde = manual;
  queda = quedaAntes;   // sem internet, o filme continua esperando por ela
  vodTocou = tocou; quedaPausada = pausada;
  if (!auto_) return;
  voltaFonte = s;
#ifdef NV_ANDROID
  stream_contexto_guardado(&voltaFonte);
#endif
  guardadaTocando = 1;
  guardadaAutomatica = automatica;
  voltaDesde = desde ? desde : inicioPrazoFonte();
  voltaAtiva = tocou || !player_carregando() ? 2 : 1;
  if (voltaAtiva == 1) fontevolta_conferir_fonte(&voltaFonte);
}

void app_atualizar(float dt, Uint32 agora) {
#if defined(NV_PLAYER_DEBUG) && (defined(NV_LINUX_DESKTOP) || defined(NV_DESKTOP_RELEASE))
  testeLocalPlayer(); testeTela();
#endif
  if (okEspera.n && SDL_GetTicks() - okEspera.em >= NV_MV_TOQUE_MS) okEsperaSoltar();
  pn_passo(pnOkEm && agora - pnOkEm < NV_MV_TOQUE_MS, dt, ajustes_animacoes_reduzidas());
#if defined(NV_ANDROID) || defined(NV_WEBOS) || defined(NV_TPK)
  Uint32 marcaUi = SDL_GetTicks();
#endif
  static int tbPlayU, tbPlayItem, tbPlayArq;
  static const char *tbPlayTit;
#ifdef NV_ANDROID
  { static Uint32 ultimo;
    if (maoParada(&ultimo, agora)) android_tv_home(tela != TELA_LOGIN && tela != TELA_ESCOLHA_PERFIL); }
  APP_TEMPO("android-home");
#endif
  aioui_atualizar(dt, agora);
  { static unsigned glCtxGenVisto = 0u;
    unsigned glCtxGen = gfx_ctx_geracao();
    if (glCtxGenVisto != 0u && glCtxGen != glCtxGenVisto) {
      avatar_store_liberar();
      p8_veu_liberar();
      p8HomeGrupo = (GfxGrupo){0};
    }
    glCtxGenVisto = glCtxGen;
  }
  if (plex_tomar_aviso_metadata(glem_cartao_aberto()))
    glem_aviso_curto(i18n("Alguns detalhes dos episódios do Plex não puderam ser carregados."));
#ifdef NV_IOS
  // The host morphs its vertical bar from this (ios/ios.m): tabs on the root
  // screens, Back + Detail actions on the title, nothing on login/player.
  ios_quadro(app_tela_nome(), detail_aberto(), menu_destino());
#endif
  if(tela!=TELA_LOGIN && tela!=TELA_ESCOLHA_PERFIL && perfil_regra_tempo(dt)) {
    if(player_aberto() || player_mini_ativo()) { player_sair();player_encerrar();video_parar(); }
    player_descartar_retido();fontevolta_esquecer("parental time limit");
    invalidarPerfil();tela=TELA_ESCOLHA_PERFIL;perfilAntes=perfis_ativo();perfilsel_iniciar();
    glem_aviso_curto(i18n("Tempo de tela esgotado para este perfil."));
    return;
  }
  relogioFocoValidar();
  ajustes_fontes_atualizar();
  { static int morno = -1; int ligado = ajustes_retomada_morna();
    if (morno != ligado) { morno = ligado; cacheboost_backend_morno(ligado); }
  }
  if ((player_aberto() && !diagnostico_vazao_na_pausa()) || player_mini_ativo()) diagnostico_cancelar_vazao();
  // Login e escolha de perfil retornam cedo; a atividade da conta anterior
  // precisa sair antes deles, junto de qualquer modal/pedido ja enfileirado.
  ilhacart_validar_identidade();
  // Animacoes reduzidas valem para TODA mola e rampa do app (anim.h), nao so
  // para as telas que lembravam de perguntar. Uma leitura por quadro.
  anim_politica_reduzida = ajustes_animacoes_reduzidas();
  // Os quatro ajustes da memoria de fonte (Reproducao > Escolha da fonte),
  // tambem uma leitura por quadro: fontepref.h.
  // "Preferir o mesmo grupo de fonte" governa as duas memorias: a escolha a
  // mao (o titulo inteiro, 180 dias) e a do automatico.
  fontepref_configurar(ajustes_fonte_grupo(), 0, ajustes_fonte_grupo(), ajustes_fonte_grupo_sessoes());
  perfis_lembrar_ultimo_configurar(ajustes_lembrar_perfil());
  // Pagina de registro na rede local (logrede.h): Ajustes > Sobre e ajuda > Registro.
  logrede_configurar(ajustes_log_rede(), registro_arquivo());
  casa_app_quadro();
  fontevolta_configurar(ajustes_link_reusar(), ajustes_link_prazo_s());
  // Pausa entre quadros medida uma vez, antes de qualquer tela perguntar se o
  // OK segurado venceu (segurar.h, #387).
  segurar_quadro(agora);
  central_segurar_cor_sense(ajustes_segurar_ilha() == 0);
  central_atualizar(dt, agora);
  senseui_atualizar(dt, agora);
  // O1-01 -> O1-02: a escuta que nasceu na Dock devolve o pedido a ela assim que
  // a frase vai ao motor. O que nao cabe no cartao segue no overlay.
  if (senseDockPedido == SP_SENSE_PEDIR) {
    if (!senseui_aberto()) senseDockPedido = SP_SENSE_NADA;
    else if (senseui_pediu_resposta()) {
      char frase[SENSE_FRASE_MAX] = "";
      senseui_frase_atual(frase, sizeof frase);
      if (spainel_sense_assumir(frase)) {
        senseui_passar_dock();
        if (!spainel_ilha_estado(NULL, 0)) spainel_retomar_sense();   // pensando: fica na pilula
      }
      senseDockPedido = SP_SENSE_NADA;
    }
  }
  spainel_ilha_passo((tela != TELA_HOME || detail_aberto() || app_na_home()) && !player_aberto() && !player_retido() && !ctx_aberto() && !menu_aberto() && !central_aberta() &&
                     !senseui_aberto() && !ilha_modal_aberto() && !teclado_aberto() && !avisos_aberto() &&
                     !faixas_aberta() && !episodios_aberto() && !stream_folha_aberta() && !spot_visivel());
  if (senseui_pediu_central()) central_abrir();
  {
    char simdb[64] = "";
    int sCatIdx = -1, sEpT = 0, sEpE = 0;
    if (senseui_pediu_titulo_ep(simdb, sizeof simdb, &sCatIdx, &sEpT, &sEpE) &&
        (simdb[0] || sCatIdx >= 0)) {
      if (sCatIdx >= 0) abrirPorIndice(sCatIdx);
      else app_abrir_titulo(simdb);
      if (sEpE > 0) detail_selecionar_episodio(sEpT, sEpE);
      /* O3-01: Retomar e Do inicio, pelo mesmo caminho do cartao de retomada.
         O indice e conferido de novo: o catalogo pode ter mudado no meio. */
      { int sTocar = senseui_pediu_tocar(), k = sTocar ? cat_indice_por_imdb(simdb) : -1;
        const CatItem *c = k >= 0 ? cat_item(k) : NULL;
        // A pessoa escolheu o botão Retomar ou Do início do próprio Sense.
        if (c) sensePedirNaPagina(k, sTocar, c->temporada, c->episodio, sTocar == PED_RETOMAR); }
    }
  }
  {
    int sComp[3], sNc = senseui_pediu_comparar(sComp, 3);
    if (sNc >= 2) farolcompara_abrir_titulos(sComp, sNc, NULL, 0);
  }
  {
    char sTela[64] = "";
    if (senseui_pediu_tela(sTela, sizeof sTela)) {
      if (!strcmp(sTela, "diagnostico")) resolver_abrir_diagnostico();
      else if (!strcmp(sTela, "tentar")) { if (player_aberto()) senseTentar = 1; else senseTentarFechado(); }
      else if (!strcmp(sTela, "fontes")) senseFontes = 1;   /* O7-04/05: a lista do player */
      else if (!strncmp(sTela, "pausa-", 6)) {   /* S-27, linhas de "Mais": a tela e propria, o video sai */
        int canais = !strcmp(sTela, "pausa-canais");
        aguardandoFonte = 0; limparFonteVOD(); novaGeracaoFonte(); limparFontePendente();
        player_definir_motivo_inicio("");
        if (player_aberto()) player_encerrar();
        if (detail_aberto()) detail_fechar_seco();
        diagDaHome = !canais; ltdDoGuia = 0;
        trocarTela(canais ? TELA_LIVETV_DIAG : TELA_DIAGNOSTICO);
        menu_definir_destino(MENU_AJUSTES);
      }
      else if (!strcmp(sTela, "saude-tentar")) {   /* D8-19: qualquer resposta HTTP prova que a internet voltou */
        (void)farolsonda_iniciar("https://api.themoviedb.org/3/configuration", NULL);
        senseacao_saude_atualizar();
      }
      else if (!strcmp(sTela, "saude-desfazer")) { spainel_sense_desfazer_saude(); senseacao_saude_atualizar(); }   /* D8-09 */
      else if (!strncmp(sTela, "saude-dfa:", 10)) { (void)spainel_sense_desfazer_saude_alvo(sTela + 10, 0); senseacao_saude_atualizar(); }
      else if (!strcmp(sTela, "saude-dfhdr")) { (void)spainel_sense_desfazer_saude_alvo(NULL, 1); senseacao_saude_atualizar(); }
      else if (!strcmp(sTela, "gosto")) {   /* D8-09: Seu gosto */
        ajustes_abrir_no_gosto();
        if (tela == TELA_AJUSTES) ajustes_iniciar();
        else { trocarTela(TELA_AJUSTES); menu_definir_destino(MENU_AJUSTES); }
      }
      else if (!strcmp(sTela, "central")) central_abrir();
      else if (!strcmp(sTela, "ajustes")) {
        if (tela == TELA_AJUSTES) ajustes_iniciar();
        else { trocarTela(TELA_AJUSTES); menu_definir_destino(MENU_AJUSTES); }
      } else if (!strcmp(sTela, "explorar")) {
        trocarTela(TELA_EXPLORAR); menu_definir_destino(MENU_EXPLORAR);
      } else if (!strcmp(sTela, "agenda")) {
        trocarTela(TELA_AGENDA); menu_definir_destino(MENU_AGENDA);
      } else if (!strcmp(sTela, "biblioteca")) {
        trocarTela(TELA_BIBLIOTECA); menu_definir_destino(MENU_BIBLIOTECA);
      }
    }
  }
  estatvivo_atualizar(agora);
  companionPasso(dt, agora);
  // OK na vitrine da tela de descanso (descanso.h): abre o titulo, so com a
  // Home na frente. Em outra tela o OK so acordou.
  { int k = descanso_pedido_abrir();
    if (k >= 0 && app_na_home()) abrirPorIndice(k); }
  vigiarMotorP2p();
  diagnostico_intro_atualizar(dt, agora);
  // Spotlight: a mola de entrada/saida e o ditado correm em qualquer tela; o
  // OK segurado em "Buscar" (menu.c) abre por aqui, no quadro em que cruza.
  spot_atualizar(dt, agora);
  celb_atualizar(dt);
  pecatv_atualizar(dt, !player_aberto() && tela != TELA_LOGIN && !novidades20_aberto() && !comecar_aberto());
  if (menu_pediu_spotlight() && spotPode()) spotAbrir(0);
  if (spot_aberto() && !spotPode()) spot_fechar();
  cancelarFonteSeSaiu();
  observarOrigemCurta();
  preparoVigiar();   // tambem no login/perfis/ajustes, antes dos returns cedo
  processarFonteJob();
  proximoPreparoPasso();
  // A QUALIDADE DA IMAGEM CHEGA AOS DOIS MODULOS QUE A CONSOMEM, e so quando
  // muda. tex_cache e artehero nao incluem ajustes.h de proposito: o cache de
  // texturas e a politica de url nao tem por que saber que existe uma tela de
  // Ajustes — quem sabe as duas coisas e o roteador.
  { static int qualAplicada = -1;
    int q = ajustes_qualidade_imagem();
    if (q != qualAplicada) {
      qualAplicada = q;
      tex_qualidade(q);
      artehero_qualidade(q);
    } }
  // ARTE DO ADDON (Ajustes > Layout > Arte do addon): o mesmo roteamento, pelo
  // mesmo motivo — artehero, posterprov e colecoes nao incluem ajustes.h. O
  // logo e lido direto por descoberta.c, que ja depende dos Ajustes.
  artehero_fundo_addon(ajustes_fundo_addon());
  posterprov_preferir_addon(ajustes_poster_addon());
  col_arte_conta(ajustes_col_arte_conta());
  // O backend precisa progredir mesmo no login, perfis e transicoes que
  // retornam cedo: seek pendente no Tizen e prazo de recuo DV no webOS.
  APP_TEMPO("entrada");
  NV_PASSO("app: video_bombear");
  video_bombear();
  APP_TEMPO("video");
  NV_PASSO("app: depois do video");
  // Dolby Vision in MKV handed playback back to the TV player (HDR10).
  { int dvr = video_dv_recuo_consumir();
    if (dvr) {
      const char *t = dvr == 1
        ? i18n("A conexão não acompanhou o Dolby Vision. Continuando em HDR10.")
        : i18n("Dolby Vision não abriu nesta fonte. Continuando em HDR10.");
      // The island is hidden while a film plays: the player's own toast is
      // what the person sees there (the island alone showed it after exit).
      if (player_aberto()) player_toast_ex(t, 6000u, "aj_tv", PLR_TOM_LIMITE);   // F2Cwo: aviso em ambar
      else ilha_avisar("dv-mkv", ILHA_LIMITE, "aj_tv", t, 6000u, 0);
    } }
  player_validar_retido(agora);
#ifdef NV_TPK
  player_tpk_fundo_passo();
#endif
#ifdef NV_WEBOS
  player_webos_fundo_passo();
#endif
  if (tela == TELA_LOGIN) {
    login_atualizar(dt, agora);
    // A troca so acontece AQUI, quando a sessao existe de verdade — nao no
    // instante em que o servidor respondeu. Assim a home nunca abre com uma
    // sessao pela metade.
    if (login_concluido()) {
      loginRetornoTela = -1;
      login_permitir_voltar(0);
      // Logo apos entrar, o primeiro ciclo de sync: e ele que descobre quantos
      // perfis a conta tem, e sem isso a tela de escolha nao teria o que
      // mostrar.
      perfis_invalidar_sessao();
      perfilAntes = perfis_ativo();
      perfilAbrirSessao(perfilAntes);
      sync_reaplicar_ajustes();
      sync_iniciar();
      loginNovo = 1;
      trocaCongelar();
      tela = TELA_ESCOLHA_PERFIL;
      perfilAntes = perfis_ativo();
      perfilsel_iniciar();
      menu_definir_destino(MENU_INICIO);
    } else if (login_convidado_concluido() || login_upgrade_dispensado()) {
      loginRetornoTela = -1;
      login_permitir_voltar(0);
      if (!perfilSessaoAplicada || perfis_sessao_geracao() != perfilSessaoAplicada) {
        perfis_invalidar_sessao();
        perfilAntes = perfis_ativo();
        perfilAbrirSessao(perfilAntes);
        sync_iniciar();
      }
      perfis_manter_ativo();
      perfilsel_continuar_ativo();
      appAbrirTelaInicialPerfil();
    }
    return;
  }

  // Sessao perdida no meio do uso (renovacao recusada): voltar ao login e a
  // unica saida honesta. Continuar na home mostraria o catalogo de exemplo do
  // pacote como se fosse o da pessoa.
  if (!sessao_logada() && !sessao_convidado()
#if defined(NV_LINUX_DESKTOP) || defined(NV_DESKTOP_RELEASE)
      && !uiPreview
#endif
     ) {
    perfilEncerrarSessao();
    perfis_invalidar_sessao();
    perfilSessaoAplicada = 0;
    tela = TELA_LOGIN;
    login_iniciar();
    return;
  }

  // Recover every logged-in screen, including same-profile HTTP 401 renewal.
  // Only the drawing thread may install the profile's live state and sources.
  // Sem login (preview): a troca de perfil tambem reabre a sessao — geracao
  // mudou — mas a trilha de retry por `!desc_sessao_aberta()` fica na conta.
  if (perfis_sessao_geracao() != perfilSessaoAplicada ||
      (sessao_logada() && !desc_sessao_aberta())) {
    printf("[app] retry profile session opening: %s\n",
           perfis_sessao_geracao() != perfilSessaoAplicada
             ? "profile generation changed" : "discovery session unopened");
    fflush(stdout);
    perfilAbrirSessao(perfilAntes);
    perfilAntes = perfis_ativo();
    sync_iniciar();
    if (tela == TELA_ESCOLHA_PERFIL && perfilsel_concluido()) {
      trocaPerfilDesde = agora;
      perfilsel_preparar(1, agora);
    }
    return;
  }

  // Os vinculos de Trakt e Simkl avancam TODO quadro, em qualquer tela: os dois
  // fazem poll. MEDIDO na TV: estas duas linhas viviam dentro do `if` da tela
  // de perfil (a indentacao enganava), entao o poll so rodava ali — em Ajustes,
  // onde o vinculo e feito, "Aguardando a autorizacao" nunca saia do lugar
  // mesmo com a pessoa ja tendo autorizado no celular.
  traktauth_passo((unsigned)agora);
  discord_passo((unsigned)agora);
  // PERSONAL SERVERS (servidores.h: Jellyfin, Emby, Plex): the modules fetches on its own workers; the
  // Home is rebuilt when its row snapshot changes or the option flips. One
  // integer compare per frame, no network here.
  if (servidores_passo()) { desc_repetir_silencioso(); desc_refazer_continuar(); if (tela == TELA_BIBLIOTECA) srvsetup_ligar_biblioteca(); }
  menu_servidores(0); // Personal servers belong to Library Origins.
  simklauth_passo((unsigned)agora);
  if (simklauth_conta_trocada()) { simkl_esquecer(); desc_repetir(); }
  if (!player_aberto()) simkl_scrobble_retentar();

  if (tela == TELA_ESCOLHA_PERFIL) {
    passosSessao = 0;   // nenhum passo roda aqui: a Home que volta espalha de novo
    sync_passo((unsigned)agora);
    // A HOME CONTINUA SE MONTANDO POR TRAS DA PERGUNTA.
    //
    // home_atualizar() comeca com sincronizarFileiras(), que e quem transforma
    // o catalogo em fileiras. Sem esta linha, o catalogo que chega do cache e
    // da rede enquanto a tela de escolha esta em pe ficaria parado, e a home so
    // comecaria a montar DEPOIS da escolha — a pergunta cobraria do arranque os
    // segundos que o cache de 844 ms existe para economizar. Custa uma
    // atualizacao sem desenho: a tela de escolha e opaca e a home nao e pintada
    // aqui (ver desenharTelas).
    home_oculta(1);          // montada, nao pintada: o destaque nao gira
    home_atualizar(dt, agora);
    home_oculta(0);
    // O menu que pediu a troca termina de fechar atras da pergunta: parado aqui, ele
    // reaparecia inteiro por cima da Home na volta.
    menu_atualizar(dt, agora);
    perfilsel_atualizar(dt, agora);
    if (perfilsel_pediu_repetir()) { sync_iniciar(); return; }
    int saidaPerfil = perfilsel_quer_sair();
    if (saidaPerfil) {
      // Negativo = voltar ao Login por ação explícita no estado sem lista.
      // A lista pode ter mudado desde o evento de Back do seletor comum.
      if (saidaPerfil < 0) {
        perfilEncerrarSessao();
        perfis_invalidar_sessao();
        perfilSessaoAplicada = 0;
        if (sessao_logada()) {
          farol_remover_fileiras(NULL);
          sessao_sair();
          avatar_store_liberar();
          p8_veu_liberar();
          traktauth_esquecer();
          simklauth_esquecer();
          simkl_esquecer();
          fil_esquecer();
          lst_esquecer_conta();
          sync_esquecer_usuario();
          ajustes_encerrar();
        }
        loginRetornoTela = -1;
        trocaCongelar();
        tela = TELA_LOGIN;
        login_iniciar();
        return;
      }
      // Voltar = "segue com quem ja estava". So vale quando ha uma escolha
      // gravada e ela nao esta atras de um PIN — senao o Voltar entraria no
      // perfil 1 por acidente, ou seria a chave da fechadura.
      if (perfis_pode_dispensar()) {
        perfis_manter_ativo();
        perfilsel_continuar_ativo();
        // A tela de escolha pode ter parado o primeiro ciclo enquanto ainda
        // aguardava uma resposta. Idempotente quando ele ja esta rodando.
        sync_iniciar();
        appAbrirTelaInicialPerfil();
      }
      return;
    }
    if (perfilsel_concluido() && perfilsel_preparando()) {
      // A HOME DO PERFIL NOVO SE MONTA AQUI ATRAS, e so aparece pronta. Antes a
      // home abria no instante da escolha e se reconstruia duas ou tres vezes
      // na frente da pessoa: a do perfil anterior, depois a dos addons novos,
      // depois a do Continuar e das colecoes do perfil. Pronta = o ciclo de
      // sync DESTE perfil aplicado e nenhuma montagem no ar (catalogos ou
      // Continuar). O teto existe para uma rede lenta nunca prender a pessoa
      // na tela de escolha: passado ele, a home abre como estiver e termina de
      // se montar ali, como antes.
      if ((cat_do_cache() && home_tem_fileiras()) ||
          (sync_perfil_pronto() && !desc_montando()) ||
          agora - trocaPerfilDesde >= TROCA_PERFIL_TETO_MS) {
        printf("[perfis] home do perfil %d %s em %u ms\n", perfis_ativo(),
               (sync_perfil_pronto() && !desc_montando()) ? "pronta" : "aberta pelo teto",
               (unsigned)(agora - trocaPerfilDesde));
        fflush(stdout);
        perfilsel_preparar(0, agora);
        home_ir_topo();
        if (!perfilsel_em_transicao_home()) appAbrirTelaInicialPerfil();
      }
      return;
    }
    if (perfilsel_em_transicao_home()) return;
    // #551: a PIN confirmed inside perfilsel_atualizar changed the session
    // after the check above ran. Stay one frame so that check opens it;
    // otherwise discovery refuses every round of the unopened session.
    if (perfilsel_concluido() && perfis_sessao_geracao() == perfilSessaoAplicada) {
      sync_iniciar();
      appAbrirTelaInicialPerfil();
    }
    return;
  }

  // O fundo das listras (login e escolha de perfil) sai da memoria quando a
  // pessoa passa das duas telas. Sem textura carregada, e um teste e nada mais.
  // O Comecar usa os mesmos veus (login_fundo_spec_desenhar): soltam quando ele
  // termina de esmaecer, uma vez, e nao a cada quadro com ele na tela.
  NV_PASSO("app: sessao/sync");
  if (!comecar_visivel()) login_soltar();

  // Um ciclo por vez, e so quando a conta existe. O passo e barato: sem fio
  // terminado ele nao faz nada.
  APP_TEMPO("sessao");
  { static Uint32 ultimo;
    if (maoParada(&ultimo, agora)) sync_passo((unsigned)agora); }
  APP_TEMPO("sync");
  agenda_filmes_atualizar();
  // SERVIDOR DA CONTA FORA DO AR (#215): um aviso discreto na ilha, uma vez
  // por queda, e retirado quando ele volta. Sem isto a pessoa via a home sem
  // addons (ou com os de ontem) e concluia que o app quebrou — e saia da conta
  // para "consertar", que e a unica coisa que piora o caso.
  { static int avisado;
    int fora = sync_addons_fora();
    if (fora && !avisado) {
      ilha_avisar("conta-fora", ILHA_LIMITE, "aj_cloud-off",
                  fora == 1
                    ? i18n("Servidor da conta Nuvio fora do ar — usando seus addons salvos")
                    : i18n("Conta Nuvio fora do ar. Os addons voltam com ela."),
                  9000u, 0);
      avisado = 1;
    } else if (!fora && avisado) {
      // A CONTA VOLTOU (02/10, mockup): antes so retirava o aviso. Agora diz,
      // com a MESMA chave — se o "fora" ainda estiver na pilula, troca no lugar.
      ilha_avisar("conta-fora", ILHA_OK, "aj_cloud", i18n("A conta voltou. Addons atualizados."), 4000u, 0);
      avisado = 0;
    } }

  // A REDE DESCOBRIU PERFIS QUE O CACHE NAO TINHA: perguntar mesmo assim.
  //
  // app_iniciar ja faz esta pergunta com o cache em disco, e e por ali que ela
  // passa em toda abertura depois da primeira. Esta segunda porta cobre o caso
  // que o cache nao cobre: a PRIMEIRA vez que a conta e usada neste aparelho
  // (ou a primeira depois de um "sair"), quando quem descobre que existem dois
  // perfis e o sync, segundos depois. Sem ela o app assumiria o perfil 1 para
  // sempre nessa primeira sessao.
  if (tela == TELA_HOME && !player_aberto() && !detail_aberto() &&
      perfis_precisa_escolher()) {
    player_descartar_retido();
    tela = TELA_ESCOLHA_PERFIL;
    perfilAntes = perfis_ativo();
    perfilsel_iniciar_arranque();
    return;
  }
  // AVISO DE PRIMEIRA EXECUCAO, e AQUI e nao antes.
  //
  // Ele ensina a tecla vermelha, e o lugar errado para isso e a frente do
  // login: la a pessoa esta tentando enquadrar um QR com o celular, e um cartao
  // por cima atrapalha a unica coisa que ela precisa fazer. Depois da escolha
  // de perfil, na primeira vez que a home aparece de verdade (homePronta, sem
  // player nem detalhe por cima), o cartao nao disputa com nada.
  //
  // Chamar em todo quadro nao custa: a decisao acontece uma vez e o modulo a
  // guarda — a leitura do arquivo de bandeira nao se repete.
  // A 1.8.0 PRIMEIRO, e antes da fila antiga: novidades180_primeira_vez
  // prepara a fila (grava as marcas antigas, novidadesfila.h) e abre o cartao;
  // os *_primeira_vez() de baixo ja encontram tudo visto.
  // DA 2.0 EM DIANTE o guia novo e o unico "primeira vez" (novidades20.h):
  // ele prepara a fila antiga, grava a marca da 1.8.0 e abre uma vez, para
  // quem atualiza e para quem instala do zero. novidades180_primeira_vez nao
  // e mais chamada: o cartao da 1.8.0 so vive como cena do Guia de uso.
  // A 2.0.1 decide ANTES do guia da 2.0, no mesmo quadro: ela olha se o guia
  // ja foi visto antes de ele gravar a marca (novidades201.h).
  // O CARTAO DA VERSAO ATUAL (novidades_cartao.h) decide antes de todos: ele
  // grava as marcas da 2.0.1 e da 2.0.2, que entao nao abrem nunca mais. A
  // condicao (Home pronta, sem player nem pagina do titulo) mora nele, onde o
  // teste a exercita.
  // A CALIBRACAO (calibra.h) vem depois de todos eles: so com a Home limpa.
  calibra_decidir(homeTrailerBloqueio() == NULL);
  if (ajustes_pediu_calibrar()) calibra_abrir();
  novcartao_decidir(tela == TELA_HOME && homePronta, player_aberto(), detail_aberto());
  if (tela == TELA_HOME && homePronta && !player_aberto() && !detail_aberto()) {
    // O COMECAR da 2.1 primeiro: e ele o primeiro uso. Quando abre, o guia da
    // 2.0 fica so gravado (novidades20_suprimir) — o tour sai do proprio
    // Comecar — e a fila antiga nao abre nada embaixo dele.
    comecar_decidir(loginNovo);
    if (comecar_aberto()) novidades20_suprimir();
  }
  if (tela == TELA_HOME && homePronta && !player_aberto() && !detail_aberto() && !comecar_aberto()) {
    // A 2.0.2 antes da 2.0.1: ela substitui o cartao da 2.0.1.
    novidades202_primeira_vez();
    novidades201_primeira_vez();
    novidades20_primeira_vez();
  }
  if (tela == TELA_HOME && homePronta && !player_aberto() && !detail_aberto() && !novidades170_aberto() && !novidades180_aberto() && !novidades20_aberto() && !novidades201_aberto() && !novidades202_aberto() && !novcartao_aberto() && !resolver_aberto() && !comecar_aberto() && !companionui_aberta() && !dicascontrole_ocupado()) {
    // Esta e a primeira explicacao da versao: aparece antes dos demais
    // cartoes de onboarding. Depois de OK, o bloco abaixo continua a fila
    // antiga no quadro seguinte.
    // Com o cartao da 1.4.2 ainda por vir, a apresentacao espera: ele mesmo
    // convida para o diagnostico e, ao fechar, dispensa a apresentacao nesta
    // sessao (novidades142.c) — dois avisos seguidos sobre a mesma coisa.
    if (!novidades142_pendente()) diagnostico_intro_primeira_vez();
    if (!diagnostico_intro_aberto()) {
    registro_aviso_primeira_vez();
    // Mesmo lugar e mesma razao: o explicador de "Salvos" fala de uma tecla do
    // controle, e ensinar tecla enquanto a pessoa enquadra um QR no celular nao
    // ensina nada. Ele tambem espera o cartao do log sair — dois cartoes de
    // primeira vez ao mesmo tempo seria um em cima do outro.
    if (!registro_aberto()) sintro_primeira_vez();
    // O cartao do Guia de TV espera o de Salvos sair — dois cartoes de
    // primeira vez ao mesmo tempo seria um em cima do outro.
    if (!registro_aberto() && !sintro_aberto()) novidades_primeira_vez();
    // O CARTAO DA 1.1 VEM DEPOIS DO DO GUIA, e nao antes: quem instala esta
    // versao vindo de uma anterior a do Guia recebe os dois, e o do Guia fala
    // de um recurso que a 1.1 pressupoe (o botao AZUL abrindo o guia aparece na
    // pagina dos botoes coloridos). Ler na ordem em que as coisas chegaram e o
    // unico jeito de a segunda explicacao fazer sentido.
    //
    // Ele vem ANTES do aviso de versao nova, e isso importa: o de versao nova
    // fala da PROXIMA atualizacao, e a pagina 5 deste explica como ela se
    // instala. Invertido, a pessoa apertaria "Atualizar agora" antes de saber
    // o que acontece sem o Homebrew Channel.
    if (!registro_aberto() && !sintro_aberto() && !novidades_aberto() &&
        !pipintro_aberto())
      novidades11_primeira_vez();
    // O cartao da 1.2 so depois do da 1.1: quem nunca viu nenhum ve na ordem
    // em que as coisas chegaram, e quem ja viu o da 1.1 ve so o da 1.2.
    if (!registro_aberto() && !sintro_aberto() && !novidades_aberto() &&
        !novidades11_aberto() && !novidades12_aberto() && !pipintro_aberto())
      novidades12_primeira_vez();
    // O da 1.3 depois do da 1.2, pela mesma razao.
    if (!registro_aberto() && !sintro_aberto() && !novidades_aberto() &&
        !novidades11_aberto() && !novidades12_aberto() && !novidades13_aberto() &&
        !pipintro_aberto())
      novidades13_primeira_vez();
    if (!registro_aberto() && !sintro_aberto() && !novidades_aberto() &&
        !novidades11_aberto() && !novidades12_aberto() && !novidades13_aberto() &&
        !novidades131_aberto() && !pipintro_aberto())
      novidades131_primeira_vez();
    if (!registro_aberto() && !sintro_aberto() && !novidades_aberto() &&
        !novidades11_aberto() && !novidades12_aberto() && !novidades13_aberto() &&
        !novidades131_aberto() && !novidades132_aberto() && !pipintro_aberto())
      novidades132_primeira_vez();
    if (!registro_aberto() && !sintro_aberto() && !novidades_aberto() &&
        !novidades11_aberto() && !novidades12_aberto() && !novidades13_aberto() &&
        !novidades131_aberto() && !novidades132_aberto() && !novidades133_aberto() && !pipintro_aberto())
      novidades133_primeira_vez();
    if (!registro_aberto() && !sintro_aberto() && !novidades_aberto() &&
        !novidades11_aberto() && !novidades12_aberto() && !novidades13_aberto() &&
        !novidades131_aberto() && !novidades132_aberto() && !novidades133_aberto() &&
        !novidades134_aberto() && !pipintro_aberto())
      novidades134_primeira_vez();
    if (!registro_aberto() && !sintro_aberto() && !novidades_aberto() &&
        !novidades11_aberto() && !novidades12_aberto() && !novidades13_aberto() &&
        !novidades131_aberto() && !novidades132_aberto() && !novidades133_aberto() &&
        !novidades134_aberto() && !novidades139_aberto() && !pipintro_aberto())
      novidades139_primeira_vez();
    if (!registro_aberto() && !sintro_aberto() && !novidades_aberto() &&
        !novidades11_aberto() && !novidades12_aberto() && !novidades13_aberto() &&
        !novidades131_aberto() && !novidades132_aberto() && !novidades133_aberto() &&
        !novidades134_aberto() && !novidades139_aberto() && !novidades142_aberto() &&
        !pipintro_aberto())
      novidades142_primeira_vez();
    // O da 1.4.8 depois do da 1.4.2: na ordem em que as coisas chegaram.
    if (!registro_aberto() && !sintro_aberto() && !novidades_aberto() &&
        !novidades11_aberto() && !novidades12_aberto() && !novidades13_aberto() &&
        !novidades131_aberto() && !novidades132_aberto() && !novidades133_aberto() &&
        !novidades134_aberto() && !novidades139_aberto() && !novidades142_aberto() &&
        !novidades148_aberto() && !novidades170_aberto() && !novidades180_aberto() && !novidades20_aberto() && !pipintro_aberto())
      novidades148_primeira_vez();
    // A 1.7 no lugar da 1.6.0 (a 1.6.6 nunca saiu; como a 1.6.0 tomou o da
    // 1.5.2): uma apresentacao por aparelho, depois da cor viva. Quem nao viu
    // a da 1.6.0 nao a recebe mais; a desta versao cobre.
    if (!registro_aberto() && !sintro_aberto() && !novidades_aberto() &&
        !novidades11_aberto() && !novidades12_aberto() && !novidades13_aberto() &&
        !novidades131_aberto() && !novidades132_aberto() && !novidades133_aberto() &&
        !novidades134_aberto() && !novidades139_aberto() && !novidades142_aberto() &&
        !novidades148_aberto() && !novidades170_aberto() && !novidades180_aberto() && !novidades20_aberto() && !pipintro_aberto())
      novidades170_primeira_vez();
    if (!registro_aberto() && !sintro_aberto() && !novidades_aberto() &&
        !novidades11_aberto() && !novidades12_aberto() && !novidades13_aberto() &&
        !novidades131_aberto() && !novidades132_aberto() && !novidades133_aberto() &&
        !novidades134_aberto() && !novidades139_aberto() && !novidades142_aberto() && !novidades148_aberto() && !novidades170_aberto() && !novidades180_aberto() &&
        !novidades1312_aberto() && !pipintro_aberto())
      novidades1312_primeira_vez();
    if (!registro_aberto() && !sintro_aberto() && !novidades_aberto() &&
        !novidades11_aberto() && !novidades12_aberto() && !novidades13_aberto() &&
        !novidades131_aberto() && !novidades132_aberto() && !novidades133_aberto() &&
        !novidades134_aberto() && !novidades139_aberto() && !novidades1312_aberto() && !novidades142_aberto() && !novidades148_aberto() && !novidades170_aberto() && !novidades180_aberto() && !novidades20_aberto() && !telemetria_aberto() && !pipintro_aberto())
      telemetria_primeira_vez();
    // AVISO DE VERSAO NOVA: a consulta ao GitHub so parte quando a home esta
    // de pe (nao disputa a rede com o catalogo), e o cartao so abre quando
    // nenhum outro cartao de primeira vez esta aberto. Chamada a cada quadro:
    // a agenda (atualizacao_agenda_vence) decide se ja e hora de reconsultar
    // (~6 h), e nunca com o mini player tocando.
    if (!player_mini_ativo()) atualizacao_verificar();
    if (!registro_aberto() && !sintro_aberto() && !novidades_aberto() &&
        !novidades11_aberto() && !novidades12_aberto() && !novidades13_aberto() && !novidades131_aberto() && !novidades132_aberto() && !novidades133_aberto() && !novidades142_aberto() && !novidades148_aberto() && !novidades170_aberto() && !novidades180_aberto() && !novidades20_aberto() && !pipintro_aberto())
      atualizacao_mostrar_se_houver();
    // RECOMENDACAO DE UM AMIGO: a sondagem parte daqui pelo mesmo motivo que a
    // do GitHub — com a home de pe ela nao disputa a rede com o catalogo. Sem
    // NUVIO_REC_URL compilada as duas chamadas sao no-op e nenhuma conexao
    // abre. O cartao obedece as MESMAS guardas dos outros, mais a do proprio
    // aviso de versao: dois cartoes ao mesmo tempo seria um por cima do outro.
#ifndef NV_LEVE
    recomenda_verificar();
#endif
    if (!registro_aberto() && !sintro_aberto() && !novidades_aberto() &&
        !novidades11_aberto() && !novidades12_aberto() && !novidades13_aberto() && !novidades131_aberto() && !novidades132_aberto() && !novidades133_aberto() && !novidades134_aberto() && !novidades139_aberto() && !novidades1312_aberto() && !novidades142_aberto() && !novidades148_aberto() && !novidades170_aberto() && !novidades180_aberto() && !novidades20_aberto() && !telemetria_aberto() && !pipintro_aberto() && !atualizacao_aberta())
      recomenda_mostrar_se_houver();
    // EXPLICADOR DAS TELAS SOCIAIS: mesmas guardas de todos os outros, mais
    // a do cartao de recomendacao recebida — dois cartoes ao mesmo tempo
    // seria um por cima do outro. Ele proprio nao abre num pacote sem
    // NUVIO_REC_URL (recomenda_ativo), e por isso nao ha guarda aqui: um
    // anuncio de recurso que nao esta no pacote e pior que silencio.
    if (!registro_aberto() && !sintro_aberto() && !novidades_aberto() &&
        !novidades11_aberto() && !novidades12_aberto() && !novidades13_aberto() && !novidades131_aberto() && !novidades132_aberto() && !novidades133_aberto() && !novidades134_aberto() && !novidades139_aberto() && !novidades1312_aberto() && !novidades142_aberto() && !novidades148_aberto() && !novidades170_aberto() && !novidades180_aberto() && !novidades20_aberto() && !telemetria_aberto() && !pipintro_aberto() && !atualizacao_aberta() &&
        !recomenda_aberta())
      recintro_primeira_vez();
    // LEMBRETE VENCIDO: o unico aviso que esta TV consegue dar. Ultimo da fila
    // pela mesma razao de todos os outros — dois cartoes juntos seria um por
    // cima do outro —, e sem consulta de rede nenhuma: o que ele mostra ja
    // esta em disco desde que o dono apertou "Lembrar-me".
    if (!registro_aberto() && !sintro_aberto() && !novidades_aberto() &&
        !novidades11_aberto() && !novidades12_aberto() && !novidades13_aberto() && !novidades131_aberto() && !novidades132_aberto() && !novidades133_aberto() && !novidades134_aberto() && !novidades139_aberto() && !novidades1312_aberto() && !novidades142_aberto() && !novidades148_aberto() && !novidades170_aberto() && !novidades180_aberto() && !novidades20_aberto() && !telemetria_aberto() && !pipintro_aberto() && !atualizacao_aberta() &&
        !recomenda_aberta() && !recintro_aberto())
      agendaviso_mostrar_se_houver();
    // O CARTAO DO CRASH, depois do lembrete e pelas mesmas regras: um cartao
    // por vez, com a home de pe.
    if (!registro_aberto() && !sintro_aberto() && !novidades_aberto() &&
        !novidades11_aberto() && !novidades12_aberto() && !novidades13_aberto() && !novidades131_aberto() && !novidades132_aberto() && !novidades133_aberto() && !novidades134_aberto() && !novidades139_aberto() && !novidades1312_aberto() && !novidades142_aberto() && !novidades148_aberto() && !novidades170_aberto() && !novidades180_aberto() && !novidades20_aberto() && !telemetria_aberto() && !pipintro_aberto() && !atualizacao_aberta() &&
        !recomenda_aberta() && !recintro_aberto() && !agendaviso_aberto())
      avisos_mostrar_se_houver();
    }
  }

#ifndef NV_TOUCH_UI
  companionOferecerNaHome(agora);
#endif

  // E o ciclo automatico — nunca com o player aberto: rajada de HTTP no meio
  // do video disputa CPU e rede com o decodificador.
#ifndef NV_LEVE
  if (!player_aberto()) sync_periodico((unsigned)agora);
#endif
  // "CONTINUAR ASSISTINDO" ENVELHECE (issue #66, "it's not updating"). A
  // fileira so era refeita no arranque, ao sair do player e na troca de
  // perfil; quem assiste no celular via a TV parada no que tinha de manha. A
  // cada 10 min na home, sem player e sem detalhe, so ESSA fileira e refeita
  // (desc_refazer_continuar: playback + historico do Trakt e progresso da
  // conta, num fio; cat_trocar_continuar so mexe nela). Nao e o ciclo inteiro
  // de descoberta.
  { static Uint32 ultContinuar;
    if (!ultContinuar) ultContinuar = agora;
    if (tela == TELA_HOME && homePronta && !player_aberto() && !player_mini_ativo() &&
        !detail_aberto() && agora - ultContinuar >= 10u * 60u * 1000u) {
      ultContinuar = agora;
      printf("[home] 10 min na home: refazendo Continuar assistindo\n"); fflush(stdout);
      desc_refazer_continuar();
    } }

  // A LISTA LOCAL TEM DE SOBREVIVER A REPUBLICACAO DO CATALOGO.
  //
  // cat_definir_tudo apaga `naLista` de todo item, e a descoberta o chama
  // varias vezes por ciclo. Sem esta linha o titulo salvo aparecia por alguns
  // segundos e sumia sozinho — exatamente o defeito que contalib_reconciliar ja
  // tinha resolvido para a biblioteca da conta (a chamada dele vive em sync.c,
  // no fim do ciclo; esta precisa ser por quadro porque a lista local tambem
  // muda por acao do dono, e nao so quando o sync termina).
  salvos_reconciliar();
  APP_TEMPO("agenda-avisos-salvos");

  // Durante a verificacao nao substituir a lista que os workers consultam.
  // ACRESCENTAR pode (#221): os indices de quem ja estava nao mudam.
  addons_drenar();
  if (aguardandoFonte != 2) addons_estado();
  // A marca "Sua escolha anterior" na folha que abriu antes de o addon da
  // lembrada responder: confere de novo quando a lista cresce.
  if (stream_folha_aberta() && stream_preferida() < 0 && stream_n() != prefFolhaN) {
    char base[24];
    prefFolhaN = stream_n();
    idBaseDoTitulo(base, sizeof base);
    if (base[0] && fontepref_tem(base)) stream_preferir(fontepref_escolher_manual(base));
  } else if (!stream_folha_aberta()) prefFolhaN = -1;
  APP_TEMPO("addons");
  trocaDeTituloSeSolicitada();
  APP_TEMPO("troca-titulo");
  marcarAssistidoSeSolicitado();
  if (atomic_load_explicit(&perfilCarga, memory_order_acquire) == 2) {
    PerfilDados snapshot; int sucesso, semAtiv, pPerf, pServ, pAno, pMes; unsigned t9;
    pthread_mutex_lock(&perfilTrava);
    snapshot=perfilPendente; sucesso=perfilSucesso; semAtiv=perfilSemAtiv; t9=perfilPendenteT9;
    pPerf=perfilPendentePerfil; pServ=perfilPendenteServico; pAno=perfilPendenteAno; pMes=perfilPendenteMes;
    if (perfilSimklCredencial && perfilSimklCredencial != simklauth_credencial_copiar(NULL,0)) sucesso=0;
    pthread_mutex_unlock(&perfilTrava);
    if (sucesso) perfil_definir_dados_pedido(&snapshot, pPerf, pServ, pAno, pMes, t9);
    else if (semAtiv) perfil_definir_estado_pedido(PERFIL_ESTADO_SEM_ATIVIDADE, "", pPerf, pServ, pAno, pMes, t9);
    else if (!sessao_logada() && !trakt_ativo() && !simkl_ativo())
      perfil_definir_estado_pedido(PERFIL_ESTADO_DESCONECTADO,
                                   "Seu Diário ainda está vazio.", pPerf, pServ, pAno, pMes, t9);
    else perfil_definir_estado_pedido(PERFIL_ESTADO_INDISPONIVEL,
                                      "Perfil indisponível. O último resumo continua seguro, se houver.",
                                      pPerf, pServ, pAno, pMes, t9);
    atomic_store_explicit(&perfilCarga, 0, memory_order_release);
  }
  // T-01. Publique a troca de foco e consuma o pedido no mesmo quadro.
  // Um Back depois de M já deve chegar à página de destino.
  perfil_atualizar(dt, agora);
  if (tela == TELA_PERFIL && perfil_pediu_atualizar()) pedirPerfil();
  if (tela == TELA_PERFIL) {
    int jor = perfil_pediu_jornada(), conq = perfil_pediu_conquistas();
    char classico[24] = "";
    int jaToca = 0;
    if (jor >= 0) { ponteiro_ocultar(); conquistas_abrir_jornadas(jor); }
    else if (conq) { ponteiro_ocultar(); conquistas_abrir_grade(); }
    else if (perfil_pediu_caca()) { ponteiro_ocultar(); conquistas_abrir_do_perfil(); }
    else if (perfil_pediu_pessoa()) { ponteiro_ocultar(); conquistas_abrir_pessoas(); }
    else if (perfil_pediu_grupo()) abrirGrupoDe(GRUPO_PERFIL);
    else if (perfil_pediu_trakt()) { ajustes_abrir_no_trakt(); trocarTela(TELA_AJUSTES); menu_definir_destino(MENU_AJUSTES); }
    else if (perfil_pediu_titulo(classico, sizeof classico, &jaToca) && jaToca) tocarPorId(classico, 0, 0, 0);
    else if (classico[0]) {
      int ic = cat_indice_por_imdb(classico);
      if (ic >= 0) abrirPorIndice(ic); else desc_pedir_titulo(classico);
    }
  }
  if (tela == TELA_DIARIO && diarioui_pediu_busca()) { trocarTela(TELA_BUSCA); menu_definir_destino(MENU_BUSCAR); }
  { char chave[96];
    if (trilhas_pediu_conquistas(chave, sizeof chave)) {
      emblemaDaTrilha = 1;
      ponteiro_ocultar();
      cqd_sincronizar_servidor();
      conquistas_abrir_emblema(chave);
    } }
  if (!conquistas_aberto() || trilhas_aberta()) emblemaDaTrilha = 0;
  { char si[24]; CacaFilme cf;
    if (!player_visivel() && conquistas_pediu_titulo(si, sizeof si, &cf) && (si[0] || cf.tmdb > 0)) {
      int indice = si[0] ? cat_indice_por_imdb(si) : -1;
      const CatItem *c = indice >= 0 ? cat_item(indice) : NULL;
      emblemaDaTrilha = 0;
      if (indice >= 0 && podeAbrirPorIndice(c)) {
        if (detail_aberto()) detail_volta_notar(indice);
        abrirItemPorIndice(indice, c);
      } else {
        CatItem seed = {0}; char ano[12] = "";
        if (si[0]) snprintf(seed.imdb, sizeof seed.imdb, "%s", si);
        if (cf.poster[0]) snprintf(seed.poster, sizeof seed.poster, "%s", cf.poster);
        if (si[0]) arte_metahub_preencher(&seed);
        if (cf.data > 0) snprintf(ano, sizeof ano, "%ld", cf.data / 10000);
        desc_pedir_titulo_semente(si, cf.tmdb, "movie", cf.titulo, ano, seed.poster);
      }
    } }
  { CqPasso passo;
    if (trilhas_pediu_titulo(&passo)) {
      int indice = cat_indice_por_imdb_tipo(passo.imdb, "movie");
      if (indice >= 0) {
        const CatItem *c = cat_item(indice);
        if (podeAbrirPorIndice(c)) { detail_trilha_notar(); detail_volta_notar(indice); abrirItemPorIndice(indice, c); }
      } else {
        detail_trilha_notar();
        CatItem seed={0}; char ano[12];
        snprintf(seed.imdb,sizeof seed.imdb,"%s",passo.imdb);
        arte_metahub_preencher(&seed);
        snprintf(ano,sizeof ano,"%d",passo.ano);
        desc_pedir_titulo_semente(passo.imdb,0,"movie",passo.titulo,ano,seed.poster);
      }
    } }
  // Titulo escolhido no painel de Salvos. Ele entrega o IMDb e nao um indice:
  // a lista dele inclui titulos que NAO estao no catalogo (vieram do arquivo
  // local, ver salvospainel.c), e um indice para esses nao existe. Sem item no
  // catalogo, pede o titulo a descoberta — o mesmo caminho que perfil.c e
  // social.c ja usam para um id que so eles conhecem.
  // Acoes pedidas pela central de avisos: abrir Salvos (recomendacao) ou o
  // cartao de atualizacao. O titulo (agenda) segue pelo contrato de baixo.
  { int c = avisos_pediu();
    if (c == AVISOS_ABRIR_SALVOS && !spainel_aberto()) spainel_abrir();
    else if (c == AVISOS_ABRIR_AMIGOS) spainel_ir_aba(2);   // 2 = aba Amigos
    else if (c == AVISOS_ABRIR_ATUALIZACAO) atualizacao_abrir(); }
  // A ILHA: cartoes (ilhacart.c) e o que o modal pediu.
  { const CatItem *ab = detail_aberto() ? cat_item(detail_indice()) : NULL;
    IlhaCartao ic;
    int qual = 0, o;
    ilhacart_atualizar(agora, ab && ab->imdb[0] ? ab->imdb : NULL);
    ilhasinais_passo(agora);
    // DIARIO: ouvintes, gravacao com folga, vistos da conta, nomes do titulo
    // aberto e a pergunta do "Pegou no sono" na pagina do titulo.
    diario_dono(sessao_usuario());   // troca de conta solta o que estava carregado
    passosQuadro();
    if (passoVez(PASSO_DIARIO)) diario_passo();
    if (passoVez(PASSO_NOMES)) diariofontes_passo();
    if (passoVez(PASSO_NUVEM)) {
      diarionuvem_passo();
      diariotrakt_passo();
      diariosimkl_passo();
    }
    if (ab && detail_assentado()) diariofontes_nome(ab);
    dormiu_passo();
    if (tela == TELA_DIARIO && diarioui_pediu_sync()) {
      diariotrakt_forcar();
      diariosimkl_forcar();
    }
    // pendencias de ficha, varredura e gravacao do gosto — o aquecimento e a
    // fila lenta so andam em momentoBom (sem player), como o caca_passo.
    if (passoVez(PASSO_FAROL)) farolsinal_passo(!player_aberto());
    farolcompor_passo();
    travarede_passo(agora);
    // O "Reconectar" do Trakt (modal da ilha): Ajustes, na linha do Trakt.
    if (ilhasinais_pediu_trakt() && !player_aberto()) {
      if (detail_aberto()) detail_fechar_seco();
      ajustes_abrir_no_trakt();
      trocarTela(TELA_AJUSTES); menu_definir_destino(MENU_AJUSTES);
    }
    pendrivePasso(agora);
    if (ilhasinais_pediu_pendrive() && !player_aberto()) {
      if (detail_aberto()) detail_fechar_seco();
      ajustes_abrir_no_armazenamento();
      trocarTela(TELA_AJUSTES); menu_definir_destino(MENU_AJUSTES);
    }
    // O aviso do Farol (issue 20): AZUL/CH+ abre o Farol ja no veredito.
    { int s = ilhasinais_pediu_farol();
      if (s >= 0 && !player_aberto() && !resolver_aberto()) resolver_abrir_sintoma(s); }
    // Pedidos de amizade (varios) e amigos vendo agora: a aba do painel.
    if (ilhasinais_pediu_amigos()) spainel_ir_aba(2);   // 2 = aba Amigos
    { char im[32];
      if (ilhacart_pediu_atividade(im, sizeof im)) {
        if (im[0]) spainel_abrir_titulo(im);
        else spainel_ir_aba(1);                       // 1 = aba Atividade
      } }
    { IlhaCartao foco; Stream s; char alvo[64];
      if (ajustes_retomada_morna() && !player_retido() && !player_aberto() &&
          ilha_retomar_focado(&foco) && ilhacart_vivo_vale(&foco)) {
        uint64_t sessaoFoco = nv_perfil_sessao_ler();
        if (retomamorna_mudou(foco.chave, sessaoFoco)) {
          if (cat_id_stream_por_id(foco.imdb, foco.serie ? foco.t : 0,
                                  foco.serie ? foco.e : 0, alvo, sizeof alvo) &&
              fontevolta_pegar(alvo, sessao_usuario(), perfis_ativo(), agora, &s) &&
              nv_perfil_sessao_atual(sessaoFoco)) retomamorna_foco(s.url);
          else retomamorna_cancelar();
        }
      } else retomamorna_mudou(NULL, 0);
    }
    o = ilha_pediu(&ic, &qual);
    if (o) retomamorna_cancelar();
    if (o && qual == ILHA_VIVO && !ilhacart_vivo_vale(&ic)) o = ILHA_PEDIU_NADA;
    if (o && qual == ILHA_JUNTOS) {
      if (o == ILHA_PEDIU_TOCAR) juntos_reentrar();
      o = ILHA_PEDIU_NADA;
    }
    if (o == ILHA_PEDIU_SALVOS) {
      // O PAINEL NASCE DO MODAL: o retangulo de agora e o do modal, que some
      // seco no mesmo quadro — o painel toma a forma dele e cresce.
      float ix, iy, iw, ih;
      if (!spainel_aberto()) {
        if (ilha_rect(&ix, &iy, &iw, &ih)) spainel_abrir_de(ix, iy, iw, ih);
        else spainel_abrir();
      }
      ilha_modal_fechar(1);
    } else if ((o == ILHA_PEDIU_TOCAR || o == ILHA_PEDIU_DETALHES) && !player_aberto()) {
      int idx = cat_indice_por_imdb(ic.imdb);
      if (qual == ILHA_ESTREIA) avisos_marcar_visto(ic.avisoId);
      if (o == ILHA_PEDIU_TOCAR && qual == ILHA_VIVO &&
          player_retomar_retido(ic.imdb, ic.serie ? ic.t : 0, ic.serie ? ic.e : 0)) {
        farolPendCancelar();
        float cx, cy, cw, ch;
        if (detail_aberto()) detail_fechar_seco();
        if (menu_aberto()) menu_fechar();
        if (ilha_vivo_capa_rect(&cx, &cy, &cw, &ch)) {   // da camada da ilha para px reais
          const float e = gfx_escala_ui();
          player_crescer_de(cx * e, cy * e, cw * e, ch * e);
        }
        ilha_modal_fechar(1);
      } else if (idx >= 0) {
        if (abrirPorIndice(idx)) {
          if (o == ILHA_PEDIU_TOCAR && qual == ILHA_VIVO && ajustes_retomada_morna()) cacheboost_backend_quadro(2);
          // O mesmo caminho do OK no card de "Continuar assistindo" com "OK no
          // card" = Retomar: a pagina abre e a reproducao e pedida junto, no
          // episodio que o cartao mostrava (cwTocarT/E, issue #93).
          cwTocarT = cwTocarE = 0; cwEspera = 0; cwRewatch = -1;
          if (o == ILHA_PEDIU_TOCAR && ic.serie && ic.t >= 0 && ic.e > 0) { cwTocarT = ic.t; cwTocarE = ic.e; }
          cwRetomar = o == ILHA_PEDIU_TOCAR;
          cwPedido = (CwPedido){0};
          if (cwRetomar) cwVincular(cwCapturar(cat_item(idx), SDL_GetTicks(), qual == ILHA_VIVO));
          if (o == ILHA_PEDIU_TOCAR) detail_pedir_reproduzir();
        }
      } else {
        desc_pedir_titulo(ic.imdb);
      }
    } else if (o == ILHA_PEDIU_DISPENSAR) {
      if (qual == ILHA_VIVO) player_descartar_retido();
      ilhacart_dispensar(qual);
    } else if (o == ILHA_PEDIU_DEPOIS) ilhacart_adiar(qual);
  }
  { DeepLink dl;
    if (tela != TELA_LOGIN && tela != TELA_ESCOLHA_PERFIL &&
        !desc_titulo_buscando() && deeplink_pegar(&dl)) deeplinkAbrir(&dl); }
  // Da pagina do titulo, um titulo escolhido no painel de Salvos/avisos TROCA a
  // pagina (a de baixo fecha seca). So esse pedido: os demais seguem de fora.
  abrirTituloDoPainel();
  abrirDaFolha();
  if (!detail_aberto() && !player_aberto()) {
    const char *alvo = recomenda_pediu_abrir();   // mesmo contrato, outra origem
    int cenaNova = 0;
    { char cImdb[24]; int ct, ce, cs, cd;   // cartao de cena marcada: o Play abre naquele instante
      if (alvo && recomenda_pediu_cena(cImdb, sizeof cImdb, &ct, &ce, &cs, &cd)) {
        cenas_armar(cImdb, ct, ce, cs, cd);
        cenaPainelArmar(cImdb, ct, ce);
        cenaNova = 1;
      } }
    if (!alvo && (alvo = avisos_pediu_abrir()) != NULL)
      cenaNova = armarCenaRecebida(alvo, NULL, NULL);
    { static char afImdb[24];
      if (!alvo && amigosfil_pediu_titulo(afImdb, sizeof afImdb)) alvo = afImdb; }
    if (!alvo && tela == TELA_AGENDA) alvo = agendaui_pediu_abrir();
    // "ASSISTIR T<n>E<n>" DO MODAL DA AGENDA: abre o titulo e pede a
    // reproducao do episodio no mesmo passe — o caminho do cartao de Continuar
    // assistindo (issue #93): cwTocarT/E valem sobre o episodio que o detalhe
    // adivinharia. Titulo fora do catalogo so abre (a descoberta o busca num
    // fio e o episodio ja nao tem para onde ir); tocar la e um OK a mais.
    if (!alvo && tela == TELA_AGENDA) {
      int tt = 0, te = 0;
      const char *tc = agendaui_pediu_tocar(&tt, &te);
      if (tc && tc[0]) {
        int k = cat_indice_por_imdb(tc);
        if (k >= 0) {
          if (abrirPorIndice(k)) {
            cwTocarT = tt; cwTocarE = te; cwEspera = 0; cwRewatch = -1;
            detail_pedir_reproduzir();
          }
        } else desc_pedir_titulo(tc);
      }
    }
    // COPIA antes de esvaziar: `alvo = abrirTeste; abrirTeste[0] = 0` deixava
    // `alvo` apontando para a string que acabara de virar "" — a porta de
    // teste "abrir:<tt>" (main.c) nao abria nada.
    { static char abrirAgora[sizeof abrirTeste];
      if (!alvo && abrirTeste[0]) {
        snprintf(abrirAgora, sizeof abrirAgora, "%s", abrirTeste);
        abrirTeste[0] = 0;
        alvo = abrirAgora;
      } }
    if (alvo && alvo[0]) {
      if (!cenaNova) cenaPainelLimpar();
      int k = cat_indice_por_imdb(alvo);
      if (k >= 0) abrirPorIndice(k);
      else desc_pedir_titulo(alvo);
    }
  }

  // O PERFIL DO AMIGO (amigoperfil.c): OK num rosto da fileira de amigos ou
  // na linha do amigo no painel. Substitui a ficha do Trakt de social.c.
  { char pid[96];
    int abriuPessoa = abrirAmigoDePessoas();
    int daFileira = !abriuPessoa && tela == TELA_HOME && amigosfil_pediu_perfil(pid, sizeof pid);
    if (!abriuPessoa && (daFileira || spainel_pediu_perfil(pid, sizeof pid))) {
      if (spainel_aberto()) spainel_fechar();
      amigoperfil_abrir(pid);
      if (daFileira) trocarTela(TELA_SOCIAL);
      else {
        snprintf(amigoDoPainel, sizeof amigoDoPainel, "%s", pid);
        sessaoDoPainel = nv_perfil_sessao_ler();
        socialDoPerfil = 0;
        abrirTelaFilha(TELA_SOCIAL);
      }
    }
    if (tela == TELA_HOME && amigosfil_pediu_adicionar()) {
      if (!celb_aberto() && !recenviar_aberto()) {
        if (!recomenda_ativo() || (!recenviar_abrir_amigos() && !pessoas_abrir())) {
          trocarTela(TELA_AJUSTES);
          menu_definir_destino(MENU_AJUSTES);
        }
      }
    }
    if (tela == TELA_PERFIL && perfil_pediu_diario()) {
      int pAno = 0, pMes = 0;
      perfil_mes_selecionado(&pAno, &pMes);
      ponteiro_ocultar();
      if (pAno > 0 && pMes >= 1 && pMes <= 12) diarioui_abrir_mes(pAno, pMes);
      else diarioui_abrir();
      trocarTela(TELA_DIARIO);
      diarioui_do_perfil();                 // os cartazes viajam da fita do Perfil
    }
    if ((tela == TELA_PERFIL && perfil_pediu_login()) ||
        (tela == TELA_DIARIO && diarioui_pediu_login())) {
      if (tela == TELA_PERFIL)
        snprintf(perfilFocoRetorno, sizeof perfilFocoRetorno, "%s", perfil_foco_chave());
      loginRetornoTela = (int)tela;
      ponteiro_ocultar();
      tela = TELA_LOGIN;
      login_iniciar();
      login_permitir_voltar(1);
    }
    if (tela == TELA_CACA && cacaui_pediu_busca()) {
      trocarTela(TELA_BUSCA); menu_definir_destino(MENU_BUSCAR);
    }
    if (tela == TELA_PERFIL && perfil_pediu_amigo(pid, sizeof pid)) {
      snprintf(perfilFocoRetorno, sizeof perfilFocoRetorno, "%s", perfil_foco_chave());
      amigoperfil_abrir(pid);
      abrirTelaFilha(TELA_SOCIAL);
      socialDoPerfil = 1;
    }
    if ((tela == TELA_SOCIAL && amigoperfil_pediu_juntos(pid, sizeof pid)) || spainel_pediu_juntos(pid, sizeof pid)) {
      int jt = 0, je = 0;
      int idxCat = acharTituloAmigo(pid, 0, &jt, &je);
      ponteiro_ocultar();
      if (idxCat >= 0) {
        char amigos[1][96];
        snprintf(amigos[0], sizeof amigos[0], "%s", pid);
        juntosui_abrir_folha_amigos(idxCat, jt, je, (const char (*)[96])amigos, 1);
      } else if (juntos_ativo()) {
        if (juntos_no_player()) juntosui_sala_abriu();
        else juntos_reentrar();
      } else {
        juntosui_abrir_codigo();
      }
    }
    if (tela == TELA_SOCIAL && amigoperfil_pediu_trava(pid, sizeof pid)) {
      if (!travaui_disponivel()) {
        ilha_avisar("trava:indisp", ILHA_INFO, "aj_lock",
                    i18n(perfil_infantil_ativo()
                           ? "Perfil infantil não usa travas de série"
                           : "Adicione um amigo ou perfil para travar séries"),
                    4500u, 0);
      } else {
        int abriu = 0, i, n = trava_n(), ativo = trava_perfil_ativo();
        for (i = 0; i < n && !abriu; i++) {
          const Trava *tv = trava_i(i);
          int k, eu;
          if (!tv) continue;
          eu = trava_membro_do_perfil(tv, ativo);
          if (eu < 0 || tv->m[eu].estado == TRAVA_SAIU) continue;
          for (k = 0; k < tv->n; k++) {
            if (tv->m[k].estado != TRAVA_SAIU && !strcmp(tv->m[k].pessoa, pid)) {
              ponteiro_ocultar();
              abriu = travaui_abrir_gerenciar(tv->id);
              break;
            }
          }
        }
        if (!abriu) {
          int jt = 0, je = 0;
          int idxCat = acharTituloAmigo(pid, 1, &jt, &je);
          const CatItem *ci = idxCat >= 0 ? cat_item(idxCat) : NULL;
          if (ci) {
            ponteiro_ocultar();
            abriu = travaui_abrir(ci, idxCat);
          }
        }
        if (!abriu) {
          ponteiro_ocultar();
          trocarTela(TELA_BUSCA);
          menu_definir_destino(MENU_BUSCAR);
          ilha_avisar("trava:sel", ILHA_INFO, "aj_lock",
                      i18n("Busque a série que vocês querem travar"), 4500u, 0);
        }
      }
    } }
  // EXPLORAR: Salvar da ficha e do destaque.
  if (tela == TELA_EXPLORAR) {
    int paIdx;
    if (paraagora_pediu_salvar(&paIdx)) { salvarAlternarIndice(paIdx); paraagora_salvo_mudou(); }
  }
  // "ABRIR A AGENDA COMPLETA" da aba Agenda do painel Social.
  if (spainel_pediu_explorar()) {
    if (spainel_aberto()) spainel_fechar();
    trocarTela(TELA_EXPLORAR); menu_definir_destino(MENU_EXPLORAR);
  }
  { int sv; if (spainel_pediu_salvar(&sv)) salvarAlternarIndice(sv); }
  if (spainel_pediu_simkl()) {
    if (spainel_aberto()) spainel_fechar();
    ajustes_abrir_no_simkl();
    menu_ir(MENU_AJUSTES);
    if (tela != TELA_AJUSTES) trocarTela(TELA_AJUSTES);
  }
  if (spainel_pediu_agenda()) {
    if (spainel_aberto()) spainel_fechar();
    trocarTela(TELA_AGENDA); menu_definir_destino(MENU_AGENDA);
  }
  if (spainel_pediu_grupo()) abrirGrupoDe(GRUPO_SALVOS);
  {
    char jimdb[64], jamigos[TRAVA_MEMBROS][96];
    int jt = 0, je = 0, jn = 0;
    if (travaui_pediu_juntos(jimdb, sizeof jimdb, &jt, &je, jamigos, &jn) && jimdb[0]) {
      int ref = detail_aberto() ? detail_indice() : player_aberto() ? player_indice() : -1;
      int idxCat = cat_indice_titulo(jimdb, ref);
      if (idxCat < 0) {
        CatItem seed = {0};
        int ti = -1;
        const Trava *tv;
        snprintf(seed.imdb, sizeof seed.imdb, "%s", jimdb);
        snprintf(seed.tipo, sizeof seed.tipo, "series");
        if (trava_da_serie(jimdb, trava_perfil_ativo(), &ti, 1) > 0 && (tv = trava_i(ti)) != NULL) {
          if (tv->titulo[0]) snprintf(seed.titulo, sizeof seed.titulo, "%s", tv->titulo);
          if (tv->poster[0]) snprintf(seed.poster, sizeof seed.poster, "%s", tv->poster);
        }
        arte_metahub_preencher(&seed);
        idxCat = cat_acrescentar(&seed);
      }
      if (idxCat >= 0) {
        ponteiro_ocultar();
        juntosui_abrir_folha_amigos(idxCat, jt, je, (const char (*)[96])jamigos, jn);
      }
    }
  }
  if (travaui_pediu_pessoas()) {                      // "Adicionar pessoas" do vazio sem par (S-01)
    ponteiro_ocultar();
    if (!pessoas_abrir()) { trocarTela(TELA_AJUSTES); menu_definir_destino(MENU_AJUSTES); }
  }
  if (travaui_pediu_nova_trava()) {
    ponteiro_ocultar();
    if (spainel_aberto()) spainel_fechar();
    if (detail_aberto()) detail_fechar_seco();
    trocarTela(TELA_BUSCA);
    menu_definir_destino(MENU_BUSCAR);
  }
  if (!player_aberto()) pecaDoSense();
  // A filmografia pedida na Dock mora na pagina de um titulo que ninguem pediu: Voltar
  // dela pula essa pagina e devolve a Dock com a resposta.
  if (filmoDaDock) {
    int est = detail_pessoa_estado();
    if (!tituloDoPainel) filmoDaDock = 0;
    else if (filmoDaDock < 0) { if (est == 1) filmoDaDock = detail_indice() + 1; }
    else if (est == 2 && detail_indice() + 1 == filmoDaDock) {
      filmoDaDock = 0;
      trocaCongelar();
      detail_fechar_seco();
    }
  }
  { int sArg = 0, sAcao = spainel_pediu_sense(&sArg);
    if (sAcao) {
      senseDockPedido = sAcao;
      if (spainel_aberto()) spainel_fechar();
      if (sAcao == SP_SENSE_PEDIR) {
        spainel_recolher_sense();
        senseui_abrir_dock();
      } else if (sAcao == SP_SENSE_FRASE) {
        if (central_aberta()) central_fechar();
        senseui_frase_dock(spainel_sense_frase());
      } else if (sAcao == SP_SENSE_RESPOSTA) {
        if (central_aberta()) central_fechar();
        senseui_resposta_dock(spainel_sense_frase());
      } else if (sAcao == SP_SENSE_PERGUNTAS) {
        if (app_central_pode()) {
          if (central_aberta()) central_fechar();
          senseui_perguntas_dock();
        } else {
          spainel_voltar_titulo();
        }
      } else if (sAcao == SP_SENSE_VER_MAIS) {
        trocarTela(TELA_EXPLORAR); menu_definir_destino(MENU_EXPLORAR);
        explorar_abrir_sense(EX_SENSE_ACHAR, sArg);
      } else if (sAcao == SP_SENSE_COMPARAR) {
        int idxs[3], n = spainel_sense_comparar_indices(idxs, 3);
        if (n >= 2) farolcompara_abrir_titulos(idxs, n, NULL, 0);
      } else if (sAcao == SP_SENSE_DIAGNOSTICAR) {
        resolver_abrir_diagnostico();
      } else if (sAcao == SP_SENSE_AVALIAR_TV) {
        SensePedidoLocal ped = { .tipo = SENSE_PED_AVALIAR_TV };
        senseui_pedido_dock(ped);
      } else if (sAcao == SP_SENSE_ESCOLHA5) {
        SensePedidoLocal ped = { .tipo = SENSE_PED_ESCOLHA5 };
        senseui_pedido_dock(ped);
      } else if (sAcao == SP_SENSE_SOFA) {
        SensePedidoLocal ped = { .tipo = SENSE_PED_SOFA };
        senseui_pedido_dock(ped);
      } else if (sAcao == SP_SENSE_FAMILIA) {
        SensePedidoLocal ped = { .tipo = SENSE_PED_FAMILIA, .arg = sArg ? sArg : 1 };
        senseui_pedido_dock(ped);
      } else if (sAcao == SP_SENSE_GOSTO) {
        if (sArg == 2) ajustes_abrir_na_permissao_sense();   /* D8-02 */
        else ajustes_abrir_no_gosto();
        if (tela == TELA_AJUSTES) ajustes_iniciar();
        else { trocarTela(TELA_AJUSTES); menu_definir_destino(MENU_AJUSTES); }
      }
    }
  }
  if (tela==TELA_HOME && home_pediu_social()) {
    trocarTela(TELA_AJUSTES);menu_definir_destino(MENU_AJUSTES);
  }
  // "Ver tudo" de uma fileira de canais (ou OK num cartao de canal) abre o
  // GUIA — o canal nao tem grade de cartazes para mostrar; tem programacao.
  { char gid[80] = "";
    if (tela == TELA_HOME && home_pediu_guia(gid, sizeof gid)) {
      if (!appLiveTvPermitida()) {
        glem_aviso_curto(appLiveTvMotivo());
      } else {
        trocarTela(TELA_GUIA);
        if (tela == TELA_GUIA) {
          menu_definir_destino(MENU_GUIA);
          if (gid[0]) guia_focar_id(gid);
        }
      }
    } }
  // "Ver tudo" da fileira da Biblioteca (#672) abre a Biblioteca inteira.
  if (tela == TELA_HOME && home_pediu_biblioteca()) {
    trocarTela(TELA_BIBLIOTECA); menu_definir_destino(MENU_BIBLIOTECA);
    biblioteca_abrir_da_home(ajustes_fonte_biblioteca(), fil_ordem("library"), ov_ativa("library"));
  }
  // A lista de addons foi aberta DE Ajustes, entao o Back dela volta para
  // Ajustes. Cair na home aqui faria a pessoa refazer o caminho inteiro so
  // para ligar dois addons seguidos.
  // 2.0.3: Voltar ou Esquerda devolvem a categoria Fontes e addons com o foco
  // na linha "Addons" (antes a Esquerda abria a barra lateral e o Voltar caia
  // no indice dos Ajustes).
  if (tela == TELA_ADDONS && addonsui_quer_sair()) {
    saiuPorEsquerda = saiuPorCima = 0;
    ajustes_voltar_de_lista(0);
    trocarTela(TELA_AJUSTES); menu_definir_destino(MENU_AJUSTES);
    salaui_retornar(SALAUI_FONTES);
  }
  if (tela == TELA_AJUSTES) {
    int buscaAjustes = ajustes_pediu_busca();
    if (buscaAjustes == 2 && routeCount) voltarTela();
    else if (buscaAjustes == 2) spot_reabrir_ajustes();
    else if (buscaAjustes == 1) spot_abrir_ajustes(0);
  }
  // "Voltar às novidades" no Guia de uso aberto pelo cartao da 1.8.0: a home
  // e o cartao de novo, com o foco no guia.
  // Ajustes › Sobre e ajuda › Novidades 2.0: o guia por cima de Ajustes, do
  // comeco; ao fechar, Ajustes continua onde estava.
  if (tela == TELA_AJUSTES && ajustes_pediu_novidades20()) novidades20_abrir(0);
  if (tela == TELA_AJUSTES && ajustes_pediu_dicascontrole()) dicascontrole_abrir();
  if (tela == TELA_AJUSTES) { char frase[140]; if (ajustes_pediu_sense(frase, sizeof frase)) senseui_abrir_frase(frase); }
  if (tela == TELA_AJUSTES && ajustes_pediu_sessao_sala()) salaui_abrir();
  if (tela == TELA_AJUSTES && ajustes_pediu_celulares() && celularesPermitidos()) companionui_abrir_gerenciar();
  // Sessao (salaui.h): o titulo em que a sala fechou abre pelo mesmo caminho
  // de uma recomendacao.
  { char tt[64]; if (salaui_pediu_titulo(tt, sizeof tt)) app_abrir_titulo(tt); }
  if (tela == TELA_AJUSTES && ajustes_pediu_novidades()) {
    trocarTela(TELA_HOME);
    menu_definir_destino(MENU_INICIO);
    novidades180_reabrir();
  }
  // Os atalhos de tela do Guia de uso ("Abrir o Guia de TV" e cia.): a tela e
  // o item do menu, como se a pessoa tivesse ido pelo menu.
  guiaAtender();
  int destinoSala = salaui_pediu_ajustes();
  if (destinoSala == SALAUI_FONTES || (tela == TELA_AJUSTES && ajustes_pediu_addons())) {
    addonsui_abrir();
    trocarTela(TELA_ADDONS);
  }
  // Plugins (F09): o mesmo caminho da lista de addons (abre de Ajustes, volta a ela).
  if (tela == TELA_PLUGINS && pluginsui_quer_sair()) {
    saiuPorEsquerda = saiuPorCima = 0;
    ajustes_voltar_de_lista(1);
    trocarTela(TELA_AJUSTES); menu_definir_destino(MENU_AJUSTES);
  }
  if (tela == TELA_AJUSTES && ajustes_pediu_plugins()) {
    pluginsui_abrir();
    trocarTela(TELA_PLUGINS);
  }
  if (destinoSala == SALAUI_REDE || (tela == TELA_AJUSTES && ajustes_pediu_diagnostico())) {
    diagDaHome = 0;
    trocarTela(TELA_DIAGNOSTICO);
  }
  // O ATALHO DO TESTE DE VELOCIDADE (Ajustes › Diagnóstico, logo abaixo do
  // diagnostico): a mesma tela, ja no teste, sem apresentacao nem objetivo. O
  // pedido vai ANTES da troca porque e diagnostico_iniciar quem o le. O Voltar
  // do resultado sai da tela, e diagDaHome = 0 devolve a Ajustes.
  // DIAGNOSTICO DA LIVE TV: de Ajustes (Conteudo > Live TV) ou do VERDE no
  // guia. O Voltar devolve a quem abriu.
  { static int ultProxyAjuste = -1, ultResAjuste = -1;
    int px = ajusteRotaCanal(), rs = ajustes_livetv_resolucao();
    if (ultProxyAjuste >= 0 && px != ultProxyAjuste) rotahost_limpar();
    ultProxyAjuste = px;
    if (rs != ultResAjuste) { ultResAjuste = rs; guia_definir_res_preferida(rs); }
  }
  if (tela == TELA_AJUSTES && ajustes_pediu_livetv_diag()) {
    ltdDoGuia = 0;
    trocarTela(TELA_LIVETV_DIAG);
  }
  { char diagCanal[128] = "";
    if (tela == TELA_GUIA && (guia_pediu_livetv_diag() || g5ui_livetv_diag_requested(diagCanal, sizeof diagCanal))) {
      if (diagCanal[0]) guia_focar_id(diagCanal);
      ltdDoGuia = 1;
      trocarTela(TELA_LIVETV_DIAG);
    }
  }
  if (tela == TELA_LIVETV_DIAG && livetvdiag_quer_sair()) {
    trocarTela(ltdDoGuia ? TELA_GUIA : TELA_AJUSTES);
    menu_definir_destino(ltdDoGuia ? MENU_GUIA : MENU_AJUSTES);
  }
  if (tela == TELA_AJUSTES && ajustes_pediu_velocidade()) {
    diagDaHome = 0;
    diagnostico_abrir_velocidade();
    trocarTela(TELA_DIAGNOSTICO);
  }
  // O diagnóstico nasce em Ajustes; voltar deve devolver a pessoa ao mesmo
  // ponto do menu para que ela possa conferir ou alterar o restante do perfil.
  // Aberto pelo cartao da 1.4.2 (diagDaHome), o Voltar devolve a home, de
  // onde a pessoa veio.
  if (tela == TELA_DIAGNOSTICO && diagnostico_quer_sair()) {
    salaui_retornar(SALAUI_REDE);
    if (diagDaHome) {
      trocarTela(TELA_HOME);
      menu_definir_destino(MENU_INICIO);
    } else {
      trocarTela(TELA_AJUSTES);
      menu_definir_destino(MENU_AJUSTES);
    }
    diagDaHome = 0;
  }

  // Fora da home, o Back tem para onde voltar: a home. So nela ele fecha o app.
  if (tela != TELA_HOME) {
    int fechar = (tela == TELA_EXPLORAR   && explorar_quer_sair())
              || (tela == TELA_GUIA       && guia_quer_sair())
              || (tela == TELA_BUSCA      && busca_quer_sair())
              || (tela == TELA_BIBLIOTECA && biblioteca_quer_sair())
              || (tela == TELA_AGENDA     && agendaui_quer_sair())
              || (tela == TELA_ESPORTES   && esportesui_quer_sair())
              || (tela == TELA_PERFIL      && perfil_quer_sair())
              || (tela == TELA_DIARIO      && diarioui_quer_sair())
              || (tela == TELA_SOCIAL      && amigoperfil_quer_sair())
              || (tela == TELA_CACA        && cacaui_quer_sair())
              || (tela == TELA_AJUSTES    && ajustes_quer_sair())
              || (tela == TELA_DIAGNOSTICO && diagnostico_quer_sair());
    if (fechar) {
      // ESQUERDA na borda abre a barra SOBRE a tela atual. Voltar continua
      // sendo a saída normal para a Home; assim o foco da tela não é perdido
      // só para alcançar a navegação principal.
      if (!saiuPorEsquerda && !saiuPorCima && juntosui_voltar_filme()) {
        menu_fechar();
      } else if ((saiuPorEsquerda || saiuPorCima) && sidebar_permitida()) {
        if (tela == TELA_BIBLIOTECA) biblioteca_retomar();
        menu_abrir();
      } else if (tela == TELA_DIARIO) {
        trocarTela(TELA_PERFIL);
        menu_definir_destino(MENU_PERFIL);
        perfil_focar_chave("porta:diario");
      } else if (tela == TELA_CACA && cacaDoPerfil) {
        trocarTela(TELA_PERFIL);
        menu_definir_destino(MENU_PERFIL);
      } else if (tela == TELA_SOCIAL && amigoDePessoas) {
        voltarAmigoDePessoas();
      } else if (tela == TELA_SOCIAL && amigoDoPainel[0]) {
        int origemValida = routeCount && routeHistory[routeCount - 1].profile == perfis_ativo() &&
                           sessaoDoPainel == nv_perfil_sessao_ler();
        char alvo[sizeof amigoDoPainel];
        snprintf(alvo, sizeof alvo, "%s", amigoDoPainel);
        amigoDoPainel[0] = 0;
        voltarTela();
        if (origemValida && !compRestritoAtual() && sessao_logada()) spainel_voltar_amigo(alvo);
      } else if (tela == TELA_SOCIAL && socialDoPerfil) {
        if (routeCount && routeHistory[routeCount - 1].page == TELA_PERFIL &&
            routeHistory[routeCount - 1].profile == perfis_ativo()) {
          voltarTela();
        } else {
          trocarTela(TELA_PERFIL);
          menu_definir_destino(MENU_PERFIL);
        }
        if (perfilFocoRetorno[0]) {
          perfil_focar_chave(perfilFocoRetorno);
          perfilFocoRetorno[0] = 0;
        }
      } else {
        voltarTela();
      }
      saiuPorEsquerda = saiuPorCima = 0;
    }
  } else if (home_quer_sair()) {
    sair = 1;
  }

  // Trocar de usuario, pedido pelo rodape da barra lateral. Vem ANTES do
  // destino: as duas coisas saem do mesmo menu, e quem pediu troca nao quer
  // mudar de aba.
  // UM DESTINO ESCOLHIDO NA BARRA ABERTA POR CIMA DA PAGINA fecha a pagina,
  // como qualquer navegacao (mesmo o destino atual: "Inicio" com a pagina
  // aberta sobre a home e voltar para a home). Voltar/DIREITA nao passam aqui.
  // "Ver tudo" idem: a barra tambem abre por cima dela (coluna 0), e sem isto
  // a lista ficaria cobrindo a tela nova.
#ifdef NV_IOS
  { int d = ios_destino_pedido(); if (d >= 0) menu_ir(d); }
  { int a = ios_acao_pedida(); if (a >= 0) { if (a >= 10) biblioteca_acao_barra(a); else detail_acao_barra(a); } }
#endif
  // Botao do destaque em pe (+, fontes, trailer): a pagina abre primeiro e a
  // acao entra quando ela ja assentou, pelo mesmo caminho da barra do iOS.
  if (homeAcaoDet >= 0) {
    Uint32 t = SDL_GetTicks() - homeAcaoDetEm;
    const int trailer = homeAcaoDet == DETAIL_BARRA_TRAILER;
    // O trailer so toca com a fonte achada. Num titulo que acabou de resolver a
    // busca comeca na abertura: a acao espera por ela, e desiste se a pagina ja
    // e outra, se a pessoa seguiu com o controle ou se algo ja toca.
    if (!detail_aberto()) { if (t >= 1000) homeAcaoDet = -1; }
    else if (t >= 450 && trailer && (detail_ciclo() != homeAcaoDetCiclo || player_aberto() ||
                                     (Sint32)(teclaNovaEm - homeAcaoDetEm) > 0)) homeAcaoDet = -1;
    else if (t >= 450 && !(trailer && t < ACAO_DET_TRAILER_MS && detail_trailer_a_caminho())) {
      detail_acao_barra(homeAcaoDet); homeAcaoDet = -1;
    }
  }
  if (menu_escolheu()) {
    tituloDoPainel = 0;
    if (detail_aberto() || vertudo_aberta()) trocaCongelar();
    if (detail_aberto()) detail_fechar_seco();
    if (vertudo_aberta()) vertudo_fechar_seco();
    if(tela==TELA_ESPORTES && menu_destino()==MENU_ESPORTES) {
      esportesui_fechar();esportesui_iniciar();
    }
  }
  if (menu_pediu_trocar() || (tela == TELA_AJUSTES && ajustes_pediu_trocar_perfil()) ||
      (roteiro_pediu_trocar_perfil && roteiro_pediu_trocar_perfil())) {
    player_descartar_retido();
    fontevolta_esquecer("troca de usuario");
    trocaCongelarTudo();
    invalidarPerfil();
    tela = TELA_ESCOLHA_PERFIL;
    perfilAntes = perfis_ativo();
    perfilsel_iniciar_troca();
    return;
  }

  { int c = menu_pediu_colecao();
    const ColFolder *pf = c >= 0 ? col_folder(c) : NULL;
    if (pf) vertudo_colecao(pf); }
  if (menu_mudou_destino()) {
    switch (menu_destino()) {
      case MENU_GUIA:
        if (!appLiveTvPermitida()) {
          glem_aviso_curto(appLiveTvMotivo());
          menu_definir_destino(MENU_INICIO);
          break;
        }
        // PiP ativo: overlay sobre o mini (recomendacao backlog C) em vez da
        // tela cheia opaca — zap/Azul/Voltar do PiP continuam coerentes.
        // PiP no ar: o guia COMPLETO abre com o canal deslizando do canto
        // para o preview (sem recarregar) — o PiP nao tem mais lugar no guia.
        if (player_mini_ativo() && player_id_canal()[0]) guiaComCanalNoAr();
        else trocarTela(TELA_GUIA);
        break;
      case MENU_EXPLORAR:   trocarTela(TELA_EXPLORAR);   break;
      case MENU_BUSCAR:     trocarTela(TELA_BUSCA);      break;
      case MENU_BIBLIOTECA: trocarTela(TELA_BIBLIOTECA); break;
      case MENU_SERVIDORES: trocarTela(TELA_BIBLIOTECA); srvsetup_abrir(-2); break;
      case MENU_AGENDA:     trocarTela(TELA_AGENDA);     break;
      case MENU_ESPORTES:
        if (!appLiveTvPermitida()) {
          glem_aviso_curto(appLiveTvMotivo());
          menu_definir_destino(MENU_INICIO);
          break;
        }
#ifdef NV_DESKTOP_UI
        trocarTela(TELA_ESPORTES);
#else
        trocarTela(TELA_GUIA); if (tela == TELA_GUIA) g5ui_open("esportes-ligas");
#endif
        break;
      // DIRETO PARA A TELA, e nao mais para o painel lateral. O item do menu
      // se chama "Perfil e Stats" e abria um resumo de tres botoes por cima da
      // home — para ver as estatisticas de verdade era preciso descer ate "Ver
      // perfil completo" e apertar OK, dois passos para chegar onde o rotulo ja
      // prometia. trocarTela(TELA_PERFIL) ja chama perfil_abrir + pedirPerfil.
      case MENU_PERFIL:     trocarTela(TELA_PERFIL);     break;
#ifdef NV_DESKTOP_UI
      case MENU_LISTAS:     trocarTela(TELA_BIBLIOTECA); biblioteca_abrir_listas(); break;
      case MENU_CONQUISTAS: ponteiro_ocultar(); conquistas_abrir_grade(); break;
      case MENU_FONTES:     addonsui_abrir(); trocarTela(TELA_ADDONS); break;
      case MENU_JUNTOS:
        if (juntos_ativo()) {
          if (juntos_no_player()) juntosui_sala_abriu();
          else juntos_reentrar();
        } else {
          juntosui_abrir_codigo();
        }
        break;
#endif
      case MENU_AJUSTES:    trocarTela(TELA_AJUSTES);    break;
      default:              trocarTela(TELA_HOME);       break;
    }
  }
  // Pedidos de abrir um titulo, vindos de qualquer tela.
  if (!detail_aberto() && !player_visivel()) {
    int idx = -1, eT = 0, eE = 0;
    HomeItem it;
    SpotPedido pedPessoa;
    if (tela == TELA_HOME && home_pediu_abrir()) {
      int acaoDet = home_pediu_acao_detalhe();
      if (home_item_focado(&it)) {
        const CatItem *ci = cat_item(it.indice);
        abrirTitulo(&it, !(ci && ci->imdb[0]), 1);
        if (acaoDet >= 0) acaoDetArmar(acaoDet);
      }
    } else if (tela == TELA_EXPLORAR && (explorar_pediu_abrir_ep(&idx, &eT, &eE))) {
      abrirPorIndice(idx);
      if (eE > 0) detail_selecionar_episodio(eT, eE);
    } else if (tela == TELA_HOME && home_pediu_tocar()) {
      Uint32 pedidoCartaoEm = SDL_GetTicks();
      farolPendCancelar();
      // OK no card da retomada com "OK no card" = Retomar (issue #93): abre a
      // pagina do titulo E pede reproducao no mesmo passe. A pagina fica
      // aberta por baixo — Voltar do player cai nela, como o dono espera.
      if (home_item_focado(&it)) {
        // O episodio a tocar e o que o CARD mostrava, nao o que o detalhe
        // adivinharia: para serie o card pode anunciar o PROXIMO episodio
        // (continuar_desenhar troca T/E pelo prox_seguinte quando o semeado
        // ja terminou), e episodioAlvo chegaria a outro numero — ou a nenhum,
        // porque a lista de episodios ainda nao chegou da rede.
        HomeFarolAlvo fa;
        int farolPend = home_farol_alvo(&it, &fa);
        if (farolPend >= 0) {
          const CatItem *cw = cat_item(it.indice);
          int tocar = 1;
          cwRewatch = cw ? cw->rewatch : 0;
          cwTocarT = cwTocarE = 0;
          cwEspera = 0;
          if (farolPend > 0) {
            const char *tipoAlvo = fa.tipo[0] ? fa.tipo : (cw ? cw->tipo : "");
            if (!strcmp(tipoAlvo, "series")) {
              cwTocarT = fa.temporada; cwTocarE = fa.episodio;
              if (cwTocarE <= 0) tocar = 0;
              if (tocar && cw &&
                  !cat_episodio_existe_final(cat_indice_titulo(cw->imdb, it.indice),
                                             cw->imdb, cwTocarT, cwTocarE)) {
                cwEsperaItem = *cw;
                snprintf(cwEsperaItem.tipo, sizeof cwEsperaItem.tipo, "series");
                cwEsperaItem.temporada = cwTocarT;
                cwEsperaItem.episodio = cwTocarE;
                cwEsperaDesde = SDL_GetTicks();
                cwEspera = 2; // Resume the current episode once metadata publishes its video ID.
                tocar = 0;
              }
            }
          } else {
            if (cw && !strcmp(cw->tipo, "series")) {
              cwTocarT = cw->temporada; cwTocarE = cw->episodio;
              if (cw->episodio <= 0) tocar = 0;
              // EPISODIO TERMINADO NUNCA TOCA DE NOVO DO COMECO. O card ja anuncia
              // o proximo quando a lista existe; sem lista (a copia do card nao
              // tem), a pagina abre e o toque espera a lista (cwEsperarProximo).
              // Sem proximo — fim da serie, ou o seguinte ainda nao foi ao ar —,
              // so a pagina abre.
              if (cw->progresso >= ajustes_cw_concluido() && cw->temporada >= 0 &&
                  cw->episodio > 0) {
                int k = cat_indice_titulo(cw->imdb, it.indice);
                ProxSugestao prox;
                tocar = 0;
                cwTocarT = cwTocarE = 0;
                if (cat_episodios_finais(k, cw->imdb)) {
                  int nEps;
                  const CatEp *eps = cat_episodios(k, &nEps);
                  if (prox_seguinte(cw, eps, nEps,
                                    ajustes_cw_concluido(),
                                    (long long)time(NULL) * 1000LL, &prox)) {
                    cwTocarT = prox.temporada; cwTocarE = prox.episodio;
                    tocar = 1;
                  } else
                    printf("[cw] %s terminado e sem proximo: abrindo so a pagina\n", cw->imdb);
                } else {
                  cwEsperaItem = *cw;
                  cwEsperaDesde = SDL_GetTicks();
                  cwEspera = 1;
                  printf("[cw] %s terminado, lista a caminho: o toque espera o proximo\n", cw->imdb);
                }
              }
            }
            // ID IMDb: o player abre NA HORA, com a tela de carregamento dele
            // (busca de fontes ou a fonte guardada), e nao a pagina com o botao
            // Assistir esperando a lista (dono, 24/11). So id opaco de addon
            // (tmdb:, kitsu:...) espera a lista que traz o id de video dele.
            if (tocar && cw && !strcmp(cw->tipo, "series") && strncmp(cw->imdb, "tt", 2) &&
                !cat_episodio_existe_final(cat_indice_titulo(cw->imdb, it.indice),
                                          cw->imdb, cwTocarT, cwTocarE)) {
              cwEsperaItem = *cw;
              cwEsperaDesde = SDL_GetTicks();
              cwEspera = 2; // Resume the current episode once metadata publishes its video ID.
              tocar = 0;
            }
          }
          // O destaque com "Assistir" e uma ação genérica do Farol continuam
          // passando pela pergunta. O cartão usa a preferência local (#1307).
          // O botão "Continuar" no destaque com progresso já expressa a escolha.
          int explicito = !farolPend && cw &&
            (home_foco_retomada() ? ajustes_cw_retomar_auto() : cw->progresso > 0);
          CwPedido cartao = cwCapturar(cw, pedidoCartaoEm, explicito);
          abrirTitulo(&it, !(cw && cw->imdb[0]), 1);
          if (farolPend > 0) {
            const char *alvoImdb = fa.imdb[0] ? fa.imdb : (cw ? cw->imdb : "");
            unsigned ciclo = detail_ciclo();
            const CatItem *det = ciclo ? cat_item(detail_indice()) : NULL;
            if (!ciclo || !det || !alvoImdb[0] || !idbase_mesmo(det->imdb, alvoImdb)) {
              cwEspera = 0; cwTocarT = cwTocarE = 0; cwRewatch = -1;
              cwEsperaDesde = 0; memset(&cwEsperaItem, 0, sizeof cwEsperaItem);
              tocar = 0;
            } else if (cwEspera || tocar) {
              farolPendExec = 1;
              farolPendPediu = 0;
              farolPendCiclo = ciclo;
              farolPendSessao = perfis_sessao_geracao();
              farolPendPerfil = perfis_ativo();
              snprintf(farolPendImdb, sizeof farolPendImdb, "%s", alvoImdb);
              farolPendT = cwTocarT;
              farolPendE = cwTocarE;
            }
          }
          cwPedido = (CwPedido){0};
          cwRetomar = tocar || cwEspera;
          if (!farolPend && cwRetomar) {
            cwVincular(cartao);
            if (!cwPedidoValido()) { cwCancelar(); tocar = 0; }
          }
          if (cwEspera) desc_episodios(detail_indice(), 0);
          if (tocar) {
            detail_pedir_reproduzir();
            if (farolPendExec) farolPendPediu = 1;
          }
        }
      } else {
        (void)home_farol_alvo(NULL, NULL);
      }
    } else if (tela == TELA_BUSCA && busca_pediu_pessoa(&pedPessoa)) {
      abrirPessoa(&pedPessoa);
    } else if (tela == TELA_BUSCA && busca_pediu_abrir(&idx)) {
      if (busca_item_focado(&it) && it.indice == idx) abrirTitulo(&it, 1, 1); else abrirPorIndice(idx);
    } else if (tela == TELA_BIBLIOTECA && biblioteca_pediu_torbox_play(&tbPlayU, &tbPlayItem, &tbPlayArq, &tbPlayTit)) {
      int titulo = -1;
      { CatItem z = {0};
        // Titulo do ITEM escolhido na aba, nao um indice fixo do catalogo:
        // um item valido sempre vira um titulo proprio no fim do catalogo.
        snprintf(z.titulo, sizeof z.titulo, "%s", tbPlayTit && tbPlayTit[0] ? tbPlayTit : "TorBox");
        snprintf(z.tipo, sizeof z.tipo, "movie");
        snprintf(z.imdb, sizeof z.imdb, "torbox:bib:%d", tbPlayItem);
        titulo = cat_acrescentar(&z); }
      if (titulo >= 0) {
        stream_definir_atual(-1);
        limparFonteVOD();
        // Ordem importa: parteZerar cancela qualquer pedido de link em voo, entao
        // o pedido do item sai DEPOIS da limpeza — senao ele morre antes de nascer.
        parteZerar();
        parteDesde = SDL_GetTicks();
        parteFase = PF_LINK;
        partePos = -1;
        partes_link_pedir(tbPlayU, tbPlayItem, tbPlayArq, 1);
        player_inicio_pedido(SDL_GetTicks(), PLR_INICIO_BIBLIOTECA, 0, 0);
        reabrirTitulo(titulo);
        player_inicio_manter();   // as duas aberturas sao um pedido so
        player_abrir(titulo, NULL);
        trocarTela(TELA_PLAYER);
      }
    } else if (tela == TELA_BIBLIOTECA && biblioteca_pediu_trakt()) {
      // Colecoes sem Trakt (Fluxo 06, B1-05): "Connect Trakt" leva a conta do Trakt em Ajustes.
      menu_fechar();
      ajustes_abrir_no_trakt();
      abrirTelaFilha(TELA_AJUSTES);
      menu_definir_destino(MENU_AJUSTES);
    } else if (tela == TELA_BIBLIOTECA && biblioteca_pediu_mdblist()) {
      // Listas sem MDBList (Fluxo 06, B3-03): abre Ajustes na configuracao de MDBList
      // preservando retorno limpo para a Biblioteca com recalculo em biblioteca_retomar().
      AjusteBuscaResultado mdbRes[4];
      int mdbN = ajustes_buscar("Chave do MDBList", mdbRes, 4);
      if (mdbN <= 0) mdbN = ajustes_buscar("MDBList", mdbRes, 4);
      menu_fechar();
      if (mdbN > 0) ajustes_abrir_opcao(mdbRes[0].op);
      else ajustes_abrir_no_trakt();
      abrirTelaFilha(TELA_AJUSTES);
      menu_definir_destino(MENU_AJUSTES);
    } else if (tela == TELA_BIBLIOTECA && biblioteca_pediu_explorar()) {
      // Lista vazia / "Para ver" vazio (Fluxo 06, B1-05 / B4-02): navega para
      // Explorar preservando retorno limpo para a Biblioteca via pilha de rotas.
      menu_fechar();
      abrirTelaFilha(TELA_EXPLORAR);
      menu_definir_destino(MENU_EXPLORAR);
    } else if (tela == TELA_BIBLIOTECA && biblioteca_pediu_abrir(&idx)) {
      abrirPorIndice(idx);
    } else if (tela == TELA_PERFIL) {
      PerfilDestaque p;
      char sid[DIARIO_ID_MAX];
      int st = 0, se = 0, sseg = 0, sdur = 0;
      if (perfil_item_selecionado(&p) && p.id[0]) {
        idx = cat_indice_por_imdb(p.id);
        if (idx >= 0) abrirPorIndice(idx); else desc_pedir_titulo(p.id);
      } else if (perfil_pediu_retomar_sono(sid, sizeof sid, &st, &se, &sseg, &sdur) && sid[0]) {
        retomarSonoTitulo(sid, st, se, sseg, sdur);
      }
    } else if (tela == TELA_DIARIO) {
      char si[24], stipo = 0;
      char sid[DIARIO_ID_MAX];
      int st = 0, se = 0, sseg = 0, sdur = 0;
      if (diarioui_pediu_titulo(si, sizeof si, &stipo) && si[0]) {
        (void)stipo;
        idx = cat_indice_por_imdb(si);
        if (idx >= 0) abrirPorIndice(idx); else desc_pedir_titulo(si);
      } else if (diarioui_pediu_tocar(sid, sizeof sid, &st, &se)) {
        tocarPorId(sid, st, se, 1);
      } else if (diarioui_pediu_retomar(sid, sizeof sid, &st, &se, &sseg, &sdur) && sid[0]) {
        retomarSonoTitulo(sid, st, se, sseg, sdur);
      }
    } else if (tela == TELA_CACA) {
      char si[24];
      if (cacaui_pediu_titulo(si, sizeof si) && si[0]) {
        idx = cat_indice_por_imdb(si);
        if (idx >= 0) abrirPorIndice(idx);
        else {
          CacaFilme f;
          if (cacaui_filme_pedido(&f)) {
            CatItem seed={0}; char ano[12];
            snprintf(seed.imdb,sizeof seed.imdb,"%s",si);
            snprintf(seed.poster,sizeof seed.poster,"%s",f.poster);
            arte_metahub_preencher(&seed);
            snprintf(ano,sizeof ano,"%ld",f.data/10000);
            desc_pedir_titulo_semente(si,0,"movie",f.titulo,ano,seed.poster);
          } else desc_pedir_titulo(si);
        }
      }
    } else if (tela == TELA_SOCIAL) {
      char si[24];
      if (amigoperfil_pediu_titulo(si, sizeof si) && si[0]) {
        idx=cat_indice_por_imdb(si);
        if(idx>=0)abrirPorIndice(idx); else desc_pedir_titulo(si);
      }
    }
  }

  // A ESPERA DO PROXIMO (cwEspera, acima). Pagina fechada, player aberto ou
  // prazo vencido desistem: a pagina fica aberta e nada toca.
  if (cwEspera == 3) creditoEsperar();
  else if (cwPedido.ativo && (!detail_aberto() || (cwEspera && (!cwPedidoValido() || player_aberto()))))
    cwCancelar();
  else if (cwEspera) {
    int k = cat_indice_titulo(cwEsperaItem.imdb, detail_indice());
    unsigned esperou = SDL_GetTicks() - cwEsperaDesde;
    if (!detail_aberto() || player_aberto() || esperou > CW_ESPERA_MS) {
      if (player_aberto()) printf("[cw] %s: o player ja abriu por outro caminho; espera encerrada\n", cwEsperaItem.imdb);
      else printf("[cw] %s: lista nao chegou a tempo; fica so a pagina\n", cwEsperaItem.imdb);
      if (farolPendExec) farolPendCancelar();
      else cwCancelar();
    } else if (farolPendExec && !farolPendValido()) {
      farolPendCancelar();
    } else if (detail_pedido_usuario_pendente() || (cwPedido.ativo && travaui_aberta())) {
      // Uma folha aberta por um novo gesto ja e uma escolha da pessoa.
      // A lista do cartao nao pode iniciar outro episodio por tras dela.
      if (farolPendExec) farolPendCancelar();
      else cwCancelar();
    } else if (cwEspera == 2 && esperou > CW_ESPERA_TT_MS &&
               (cat_episodio_existe(k, cwEsperaItem.imdb, cwEsperaItem.temporada, cwEsperaItem.episodio) ||
                !strncmp(cwEsperaItem.imdb, "tt", 2))) {
      // A lista final (a que traz o id de video do addon) nao chegou em
      // CW_ESPERA_TT_MS: toca o episodio que o card nomeou com o que ha — a
      // lista publicada antes dos extras, ou, com id IMDb, o T/E do card —
      // exatamente o que o OK na pagina faria.
      int naLista = cat_episodio_existe(k, cwEsperaItem.imdb, cwEsperaItem.temporada, cwEsperaItem.episodio);
      printf("[cw] %s: retomando T%dE%d sem a lista final (%s)\n", cwEsperaItem.imdb, cwEsperaItem.temporada,
             cwEsperaItem.episodio, naLista ? "lista provisoria" : "id IMDb do card");
      cwEspera = 0;
      cwTocarT = cwEsperaItem.temporada; cwTocarE = cwEsperaItem.episodio;
      cwPedirEpisodio();
      if (farolPendExec) farolPendPediu = 1;
    } else {
      if (cat_episodios_finais(k, cwEsperaItem.imdb) &&
          (cwEspera != 2 || cat_episodio_existe_final(k, cwEsperaItem.imdb,
                             cwEsperaItem.temporada, cwEsperaItem.episodio))) {
        ProxSugestao prox;
        int retomar = cwEspera == 2, nEps;
        const CatEp *eps = cat_episodios(k, &nEps);
        cwEspera = 0; cwTocarT = cwTocarE = 0;
        if (retomar) {
          cwTocarT = cwEsperaItem.temporada; cwTocarE = cwEsperaItem.episodio;
          cwPedirEpisodio();
          if (farolPendExec) farolPendPediu = 1;
        } else if (prox_seguinte(&cwEsperaItem, eps, nEps,
                          ajustes_cw_concluido(),
                          (long long)time(NULL) * 1000LL, &prox)) {
          cwTocarT = prox.temporada; cwTocarE = prox.episodio;
          cwPedirEpisodio();
        } else {
          printf("[cw] %s terminado e sem proximo: abrindo so a pagina\n", cwEsperaItem.imdb);
          if (farolPendExec) farolPendCancelar();
          else cwCancelar();
        }
      }
    }
  }

  legendasDaFonte();
  { char rwId[64]; int rt=0,re=0;
    if (rewatchui_tocar(rwId,sizeof rwId,&rt,&re)) {
      int k=cat_indice_titulo(rwId,detail_aberto() ? detail_indice() : -1);
      if (k>=0 && abrirPorIndice(k)) { cwTocarT=rt; cwTocarE=re; cwRewatch=1; detail_pedir_reproduzir(); }
    }
  }
  // Comparar (P4): OK abre a pagina do titulo focado; Play toca direto.
  farolcompara_atualizar(dt, agora);
  farolgostoui_atualizar(dt, agora);
  { char cmpRef[FAROL_REF_TAM]; int cmpK=-1, cmpTocar=0;
    if (farolcompara_pediu_abrir(&cmpK,cmpRef,sizeof cmpRef) ||
        (cmpTocar=farolcompara_pediu_tocar(&cmpK,cmpRef,sizeof cmpRef))) {
      cmpK=cat_indice_vivo(cmpK,cmpRef);
      if (cmpK >= 0 && abrirPorIndice(cmpK) && cmpTocar) detail_pedir_reproduzir();
    }
  }

  { int fIdx = -1, fT = 0, fE = 0;
    if (aguardandoFonte != 2 && travaui_pediu_reproduzir_fora(&fIdx, &fT, &fE)) {
      if (guiaTrava.ativa && fIdx == guiaTrava.index && fT == guiaTrava.t && fE == guiaTrava.e &&
          nv_perfil_sessao_atual(guiaTrava.perfil)) {
        // O desbloqueio vale so para este pedido do Guia: sem consumir o
        // «ultimo liberado», o Play da ficha de OUTRO titulo o herdaria.
        (void)travaui_ultimo_liberado(NULL, NULL, NULL);
        guiaTrava.ativa = 0;
        guiaTocarVod(&guiaTrava.item, guiaTrava.url);
      } else if (fIdx >= 0 && abrirPorIndice(fIdx)) {
        if (fT > 0 && fE > 0) { cwTocarT = fT; cwTocarE = fE; cwEspera = 0; cwRewatch = -1; }
        detail_pedir_reproduzir();
      } else {
        (void)travaui_ultimo_liberado(NULL, NULL, NULL);
      }
    }
  }
  // Botoes do detalhe: o roteador (rotearDetalhe, acima).
  APP_TEMPO("perfil-e-rotas");
  rotearDetalhe();
  APP_TEMPO("rota-detalhe");
  if (!detail_aberto() && !cwEspera && farolPendExec) {
    cwTocarT = cwTocarE = 0;
    cwRewatch = -1;
    farolPendLimpar();
  }
  // Escolher uma fonte na folha inicia a reproducao DELA. Trocar de fonte com o
  // player ja aberto tambem vale: fecha a sessao atual e abre na nova, senao
  // duas ficariam presas no mesmo pipeline.
  // A busca disparada por Reproduzir terminou: agora VERIFICA as fontes, em
  // ordem, ate achar uma que leve ao arquivo — e so entao liga o video.
  if (guiaTorrentRepetir && player_aberto() && !player_quer_sair()) {
    (void)addons_estado();
    for (int i = 0; i < stream_n(); i++) {
      const Stream *s = stream_item(i);
      if (s && s->addonIdentidade == guiaTorrentRepetir && !s->url[0] && s->infoHash[0]) {
        guiaTorrentRepetir = 0; aguardandoFonte = 0;
        stream_definir_atual(i); pedirTorrentEscolhido(i); break;
      }
    }
    if (addons_estado() != ADD_BUSCANDO) guiaTorrentRepetir = 0;
  }
  sondarEsperaFonte();
  vigiarCartaoSemResposta();
  FonteFalhaSessao *previaFonte = NULL;
  if (aguardandoFonte == 1 && !guiaTorrentRepetir && fonteParcialValida() &&
      (addons_estado() != ADD_BUSCANDO || decisaoParcialPronta(&previaFonte))) {
    int continuacao = fonteParcial;
    unsigned geracao = novaGeracaoFonte();
    fonteParcial = continuacao;
    // QUANTO O PLAY ESPEROU PELA DECISAO, e por que ela saiu (#202). Medido no
    // D1 so havia a decisao parcial; a completa nao deixava rastro.
    player_inicio_decisao(addons_busca_parcial());
    printf("[fonte] decisao em %u ms (%s)\n", (unsigned)player_aberto_ha_ms(),
           addons_busca_parcial() ? autoMotivo : addons_busca_incompleta() ? "busca encerrada com respostas pendentes" : "todos os add-ons responderam");
    fflush(stdout);
    if (addons_busca_parcial()) {
      char faltam[160];
      int k = addons_faltam(faltam, sizeof faltam);
      printf("[fonte] escolha com %d fontes aos %u ms; faltam %d addon(s): %s\n",
             stream_n(), addons_busca_ms(), k, faltam);
      marco("fonte: escolha antes do ultimo addon");
    }
    autoEsperaN = 0;
    aguardandoFonte = 2;
    fontePedidoGeracao = geracao;
    limparFontePendente();
    fonteEscolhida = -2;
    fonteNextManualIdx = -1;
    if (!fonteParcialValida()) {
      // A sessao venceu durante o marco: o pedido ja foi encerrado.
    } else if (player_id_canal()[0]) {
      // Canal: a playlist de cada candidata e conferida em paralelo (custa
      // meio segundo por fonte morta) e entra a primeira VIVA, na ordem do
      // addon. Sem isto entrava a primeira da lista sem conferir, e cada morta
      // custava os 12 s do watchdog abaixo — medido: 12, 24, 36, 48, 60 s num
      // canal com seis mortas, quase dois minutos ate tocar.
      //
      // Nenhuma viva NAO e motivo para desistir: pode ter sido lentidao de
      // rede, e a primeira da lista com o watchdog de sempre e melhor que uma
      // tela de erro. Por isso o fallback.
      if(!strncmp(player_id_canal(),"g5live:",7) && !guia_e_m3u(player_id_canal())){
        char url[4096];fonteEscolhida=g5ui_live(player_id_canal(),url,sizeof url)?montarCanalStalker(player_id_canal(),url):-1;
        canalFontePrazo=CANAL_FONTE_PRAZO_MS;
      } else if (xtream_e_id(player_id_canal())) {
        fonteEscolhida = resolverCanalXtream();
        canalFontePrazo = CANAL_FONTE_PRAZO_MS;
      } else if (guia_e_m3u(player_id_canal())) {
        fonteEscolhida = resolverCanalM3u();
        canalFontePrazo = CANAL_FONTE_PRAZO_MS;
      } else if(guia_tem_variantes(player_id_canal()) && !m3u_e_id(player_id_canal())){
        if(pedirFonteJob(FJOB_VARIANTES,geracao,player_id_canal(),0)<0)fonteEscolhida=-1;
        canalFontePrazo=CANAL_FONTE_PRAZO_MS;
      } else if (stalker_e_id(player_id_canal()) || m3u_e_id(player_id_canal())) {
        // UMA fonte, e ela acabou de nascer: nao ha lista para conferir nem
        // ranking para aplicar. O create_link bloqueia centenas de ms, entao
        // captura o id e deixa a rede fora do fio de desenho. Sem `return` de
        // proposito — quem liga o video e o bloco abaixo, o mesmo dos outros
        // caminhos.
        if (pedirFonteJob(FJOB_STALKER, geracao, player_id_canal(), 0) < 0)
          fonteEscolhida = -1;
        canalFontePrazo = CANAL_FONTE_PRAZO_MS;
      } else {
        int r = pedirFonteJob(FJOB_CANAL, geracao, NULL, 0);
        if (r < 0) fonteEscolhida = stream_automatico_canal();
        canalFontePrazo = CANAL_FONTE_PRAZO_MS;
      }
      canalFonteDesde = SDL_GetTicks();
    } else {
      // A FONTE LEMBRADA DESTE TITULO ENTRA NA FRENTE DA FILA (issues #56/#57).
      //
      // AQUI e nao no botao: a lista so existe depois de os addons
      // responderem, e este e o unico ponto por onde passam TODOS os caminhos
      // que pedem fonte — Reproduzir/Retomar do detalhe, "assistir do comeco",
      // trocar de episodio na folha, e o proximo episodio automatico. Um so
      // lugar e o que impede a correcao de valer em tres telas e faltar na
      // quarta.
      //
      // Nada lembrado devolve -1, stream_preferir(-1) desliga, e a verificacao
      // roda exatamente como rodava antes. Quem nunca abriu a folha de fontes
      // nao ve diferenca nenhuma.
      char base[24];
      int nextCorrespondente;
      idBaseDoTitulo(base, sizeof base);
      // Com "escolher a fonte ao reproduzir" ligado so vale a escolha da PESSOA:
      // a memoria do automatico (bingeGroup) nao pode tocar sozinha aqui nem
      // aparecer como "Sua escolha anterior" na folha que vai abrir.
      // NEXT: o bingeGroup exato da fonte que tocava vem antes de tudo (o Nuvio
      // faz o mesmo, tambem com a escolha manual ligada).
      nextCorrespondente = escolhaDoNext(base, NULL, 0) ? fontepref_binge_tocando(base) : -1;
      // QUEM ESCOLHE E A PESSOA, quando ela pediu isso em Ajustes.
      //
      // A folha abre AQUI e nao no botao pelo mesmo motivo que a fonte
      // lembrada e aplicada aqui: antes desta linha a lista nao existe — os
      // addons acabaram de responder. Abrir no botao mostraria uma folha
      // vazia.
      //
      // O ramo do canal fica de fora de proposito (ele esta no `if` acima):
      // uma folha entre um zap e outro e o oposto do que se quer de TV ao
      // vivo, e la a escolha ja e feita pela playlist que responde.
      //
      // Initial Play remains manual. Explicit Next (and Play on the title page
      // right after an episode ends) may follow a positive match of the source
      // already playing ONLY when priority is not "From addon" (3), verifying
      // solely that matched candidate; otherwise the sheet opens.
      if (ajustes_fonte_manual() && (!juntos_no_player() || juntos_fase() != JF_PREPARADO) && stream_n() > 0) {
        (void)iniciarEscolhaManualNext(geracao, nextCorrespondente);
      } else {
        guiaVodIdx = -1;
        char alvoP[64];
        int idx;
        int lembrada = nextCorrespondente;
        if (lembrada < 0)
          lembrada = base[0] ? (ajustes_fonte_manual() ? fontepref_escolher_manual(base)
                                                       : fontepref_escolher(base)) : -1;
        stream_preferir(lembrada);
        alvoPlayer(alvoP, sizeof alvoP);
        if (preparoUsar(alvoP, lembrada, &idx)) {
          fonteEscolhida = idx;
          if (fonteParcial && idx != -2) {
            temRespostaVOD = 1; fonteRespostaOrigem = fonteParcialOrigem;
          }
          if (idx == -2 && fonteFalha && pedirFonteJob(FJOB_FALHA, geracao, NULL, 0) < 0)
            fonteEscolhida = -1;
          printf("[fonte] preparada ao abrir: usada, o Play abriu sem conferir de novo\n");
          fflush(stdout);
        } else if (preparoEmCurso(alvoP, lembrada)) {
          preparoEspera = 1; preparoLembradaPlay = lembrada;
          // O mesmo worker termina a escolha para este Play; nenhuma outra
          // politica ou conferencia e posta na fila enquanto ele resolve.
        } else if (fontefalha_ativa()) {
          iniciarPoliticaAutomatica(lembrada, geracao, previaFonte);
          previaFonte = NULL;
        } else {
          preparoEspera = 0;
          if (pedirFonteJob(FJOB_ADDON, geracao, NULL, 0) < 0 && aguardandoFonte == 2) {
            aguardandoFonte = 0; player_erro_fonte();
          }
        }
      }
    }
    // Daqui em diante a origem viaja no job, na fila ou na resposta. So o
    // preparo, que ainda pode devolver o pedido a esta espera, a mantem.
    if (!preparoEspera) fonteParcial = 0;
  }
  fontefalha_sessao_liberar(previaFonte);
  // A primeira rota já pode estar tocando quando chega o último lote.
  // Liberar as próximas rotas também nesse caso, antes de uma falha futura.
  if (!aguardandoFonte && fontefalha_lista_parcial(fonteFalha) && addons_estado() != ADD_BUSCANDO)
    fontefalha_lista_completa(fonteFalha);
  retomarPoliticaFonte();
  vigiarAntecipada();
  validarEntregaVOD();
  if (aguardandoFonte == 2 && fonteEscolhida != -2) {
    int eraNextManual = (fonteNextManualIdx >= 0);
    fonteNextManualIdx = -1;
    const Stream *s = fonteEscolhida >= 0 ? stream_item(fonteEscolhida) : NULL;
    // O player ja esta tocando a escolhida (aberta antes do veredito)?
    int jaTocando = fa_ja_tocando(antAberta, fonteEscolhida) && s != NULL;
    if (antAberta >= 0 && !jaTocando) desfazerAntecipada("outra fonte foi a escolhida");
    aguardandoFonte = 0;
    printf("automatico (verificado): %s\n", s ? s->rotulo : "(nenhuma fonte serve)");
    { int esperarMais = !s && !player_id_canal()[0] && !ajustes_fonte_primeira() &&
                        addons_busca_parcial();
      marco(s ? "fonte escolhida" : esperarMais ? "fonte: nenhuma das parciais serve"
                                                : "nenhuma fonte serve"); }
    // Nenhuma fonte e um debrid recusou a CONTA (403 de plano/limite, registro
    // 1541): diz qual no log, que e onde se separa "o addon nao tinha" de "o
    // TorBox nao deixou". Ver debrid_recusa em debrid.h.
    if (!s) { char rec[64];
      if (debrid_recusa(rec, sizeof rec)) printf("[fonte] o debrid recusou (%s)\n", rec); }
    // O marco pode esperar pelo disco. Revalidar antes de trocar o indice,
    // publicar os cabecalhos ou retomar a busca no perfil que ficou ativo.
    OrigemPedidoFonte origemLote = temRespostaVOD ? fonteRespostaOrigem : origemPedidoFonte();
    int pedidoValido = validarOrigemEntregaVOD();
    if (jaTocando && pedidoValido) player_inicio_conferencia(0);
    antAberta = -1;
    // NENHUMA DAS QUE JA CHEGARAM SERVE, MAS A BUSCA AINDA ESTA NO AR (#221):
    // nao e "nenhuma fonte serve" — e esperar os addons que faltam. As que
    // falharam ja sairam da fila (stream_automatico_excluir); a proxima
    // escolha so sai com lista maior. "Primeira da lista" segue o caminho dela
    // abaixo (uma conferida por vez, dentro do orcamento de tentativas).
    if (pedidoValido && !eraNextManual && !fonteFalha && !s && !player_id_canal()[0] &&
        !ajustes_fonte_primeira() &&
        addons_busca_parcial() && (player_aberto() || player_mini_ativo()) &&
        !player_quer_sair()) {
      printf("[fonte] nenhuma das %d que chegaram serve; esperando os addons que faltam\n",
             stream_n());
      autoEsperaN = stream_n();
      fonteParcialOrigem = origemLote;
      fonteParcial = 1;
      aguardandoFonte = 1;
    } else if (pedidoValido) {
    // PiP conta como sessao viva: o zap dentro da miniatura depende desta
    // fonte chegar — com a guarda antiga ela seria descartada.
    if ((player_aberto() || player_mini_ativo()) && !player_quer_sair()) {
      // A sonda de "Primeira da lista" pode falhar antes de abrir. Conferir
      // a próxima ainda com a referência do vídeo, antes de zerar o índice.
      int repetirPrimeira = !s && !eraNextManual && !fonteFalha && !player_id_canal()[0] &&
                            ajustes_fonte_primeira() && fonteVODTentativas + 1 < VOD_FONTE_MAX_TENTATIVAS &&
                            stream_proxima_vod(stream_atual()) >= 0;
      // So a repeticao gasta a cota: negada, ela ainda vale para a espera e a pergunta.
      if (repetirPrimeira) fonteVODTentativas++;
      // So resta outro corte? Tambem antes de zerar o indice, e so numa troca:
      // na primeira escolha do titulo nada falhou.
      // Com add-ons por responder, a "Primeira da lista" tambem espera por eles.
      int adiarCorte = !s && !eraNextManual && !repetirPrimeira && fonteVODAutomatica && esperarOutroCorte();
      int perguntarCorte = !s && !eraNextManual && !repetirPrimeira && !adiarCorte &&
                           (fonteVODAutomatica || fonteCurtaPedido == fontePedidoGeracao) && cabeOutroCorte();
      if (s && !eraNextManual && !jaTocando && !player_id_canal()[0] && ajustes_outro_corte() == OUTRO_CORTE_AUTOMATICO &&
          stream_troca_de_corte(stream_atual(), fonteEscolhida)) avisarOutroCorte();
      if (s && fonteVODAutomatica && !eraNextManual && !player_id_canal()[0])
        stream_definir_atual_automatico(fonteEscolhida);
      else if (!repetirPrimeira && !perguntarCorte && !adiarCorte)
        stream_definir_atual(fonteEscolhida);
      if (s) {
        fonteEsgotadaMotivo = 0;
        // A afirmacao de HDR/DV vai ANTES do tocar: e ela que o bind do ACB
        // descreve ao tv.display. Sem isto o C9 exibe tudo mapeado em SDR.
        video_definir_dv(s->dolbyVision);
        video_definir_cabecalhos(s->cabecalhos);
        // Anuncia o CONTENTOR pelo mesmo caminho: e o que dispensa a sonda de
        // Matroska num arquivo que nunca teria um cabecalho desses.
        video_definir_mp4(stream_e_mp4(s));
        if (player_id_canal()[0]) {
          static char viaProxy[NV_MEDIA_URL_MAX + 128];
          if (!stalkerRenovando) canalTentativas++;
          player_definir_fonte(urlCanal(s, viaProxy, sizeof viaProxy));
        } else if (jaTocando) {
          printf("[fonte] conferencia confirmou a fonte que ja tocava (%u ms)\n",
                 (unsigned)(SDL_GetTicks() - fonteVODDesde));
          fflush(stdout);
        } else {
#if defined(NV_ANDROID) && NV_QUALIDADE_ADAPTAVEL
          if (leveNoPedido()) video_rede_fraca(s->url);
#endif
          definirFonteVOD(s->url);
        }
        if (juntos_precarregando()) printf("[juntos] source: verified source delivered to player\n");
        // Tocou por outra fonte, mas um servico de debrid ficou de fora por
        // conta sem plano: diz uma vez por sessao, sem bloquear nada.
        { int novo = debrid_sem_plano_novo();
          if (novo) player_toast_ex(i18n(debrid_sem_plano_frase(novo)), 7000, "aj_triangle-alert", PLR_TOM_FALHA); }
        if (!player_id_canal()[0]) {
          fonteVODAutomatica = eraNextManual ? 0 : 1;
          // Aberta antes do veredito: a contagem e o relogio dos 15 s sem sinal
          // ja correm desde a abertura (abrirAntecipada), e nao recomecam.
          if (!jaTocando) {
            if (fonteFalha) {
              fontefalha_marcar_aberta(fonteFalha);
              fonteVODTentativas = fontefalha_tentativas(fonteFalha);
            } else fonteVODTentativas++;
            fonteVODDesde = inicioPrazoFonte();
            // Zero desarma o prazo. No wrap, use o tick anterior para que
            // a subtracao sem sinal no mesmo quadro nao simule um timeout.
            if (eraNextManual) fonteManualDesde = fonteVODDesde;
            // "Fonte 2 de 3" na ilha do player: a troca deixa de ser muda.
            player_definir_tentativa(fonteVODTentativas,
                  fonteFalha ? fontefalha_teto(fonteFalha) : VOD_FONTE_MAX_TENTATIVAS);
          }
        }
        // Armado so em sessao de canal: o indice passa a responder ao
        // watchdog de fonte morta ate a lista acabar ou o canal trocar.
        if (player_id_canal()[0]) { canalFonteIdx = fonteEscolhida; canalFonteDesde = SDL_GetTicks(); }
      }
      // "PRIMEIRA DA LISTA" CONFERE UMA SO (issue #130), entao a conferencia
      // que falha conta como uma tentativa do mesmo orcamento da reproducao
      // que trava: a proxima da lista so e conferida se ainda cabe em "Outra
      // fonte se falhar". No modo "Melhor fonte" a conferencia ja percorreu a
      // fila dela, e aqui e erro como sempre foi.
      else if (abrirFolhaManualSeNextFalhou(eraNextManual)) {}
      else if (repetirPrimeira) {
        printf("[fonte] primeira da lista nao serviu; conferindo a seguinte (%d/%d)\n",
               fonteVODTentativas + 1, VOD_FONTE_MAX_TENTATIVAS);
        player_definir_tentativa(fonteVODTentativas + 1, VOD_FONTE_MAX_TENTATIVAS);
        // Continuacao do mesmo failover: a causa nao se perde no pedido.
        int esgotada = fonteEsgotadaMotivo;
        if (pedirProximaFonteVOD(stream_atual(), 0)) fonteEsgotadaMotivo = esgotada;
      }
      else if (adiarCorte) {}
      else if (perguntarCorte && resolverOutroCorte(fonteEsgotadaMotivo)) {}
      // AS REGRAS DE AUTO-PLAY NAO DEIXARAM NENHUMA (#202: so add-ons
      // permitidos sem "usar os outros", ou regex exigida que nada casa): a
      // lista existe, so o automatico nao pode escolher. Como o oficial, abre
      // a folha de fontes para a pessoa escolher, em vez do erro.
      else if (!player_id_canal()[0] && stream_regra_bloqueou() && stream_n() > 0) {
        limparFonteVOD();
        folhaParaTocar = 1;
        player_inicio_folha();
        stream_folha_aviso(i18n("Suas regras de reprodução automática não aceitaram nenhuma fonte. Escolha uma."));
        nomeParaFolha(); stream_folha_abrir();
        playetapa_log(PE_REGRAS, stream_n(), 0);
      }
      else {
        int eraCanal = player_id_canal()[0] != 0;   // a previa que falha fecha a sessao do canal
        int esgotada = eraCanal ? 0 : fonteEsgotadaMotivo;
        limparFonteVOD();
        // Ja abre a folha, com o contexto proprio.
        if (esgotada > 0) senseEscalarErroVOD(esgotada);
        const char *dica = esgotada > 0 ? NULL : erroSemFonte();
        if (!eraCanal && esgotada <= 0) {
          folhaParaTocar = 1;
          // A dica pertence ao resultado atual. A folha já a mostra no corpo
          // vazio e preserva o contexto do episódio ao recarregar a lista.
          stream_folha_contexto(dica ? player_linha_episodio() :
                                i18n("Abra Fontes para escolher outra opção ou recarregar."));
          player_inicio_folha();
          nomeParaFolha(); stream_folha_abrir();
        }
      }
    }
    }
  }

  // Fonte de canal que nao abre (upstream morto no proxy) nao pode deixar o
  // dono olhando "carregando" para sempre: passa o prazo ou a fonte falhou,
  // entra a proxima na ORDEM DO ADDON — a ordem dele e o ranking dele.
  // Vale no PiP tambem: a miniatura com a fonte morta tenta a proxima.
  // O CARTAO DE ERRO SAI SE O VIDEO VOLTOU A ANDAR — e isto roda TODO quadro
  // com o player aberto, FORA do watchdog de canal abaixo.
  //
  // A primeira versao deste conserto (41962e1) morava dentro do watchdog, que
  // so roda enquanto canalFonteIdx >= 0. Com uma fonte so, o watchdog declara
  // morta, mostra o erro, poe canalFonteIdx = -1 e SAI DO LACO — e o conserto
  // saia junto. MEDIDO na C9 em 18/09 com o dono no controle: loadCompleted em
  // 596 s, primeiro buffer em 622 s (26 s depois), "voltou a entregar" = 0
  // vezes no log, cartao na tela com audio e currentTime andando por tras.
  //
  // Agora a condicao e so "o player esta aberto, marcou erro, e o pipeline
  // esta entregando". Quem entrega desmente o cartao, seja canal ou filme.
  //
  // E O VIDEO TEM DE SER DESTA SESSAO. MEDIDO no registro 1518 (webOS 1.4.0):
  // a busca terminou em "nenhuma fonte serve" — nenhum video aberto — e no
  // mesmo quadro o cartao saiu com "buffer 5596.0s". O buffer era do pipeline
  // compartilhado (o trailer HLS do detalhe acabara de tocar), nao de fonte
  // nenhuma do player. Sem player_tem_video() a pessoa ficava numa tela preta
  // sem erro e sem fonte.
  //
  // E O PIPELINE TEM DE TER CARREGADO (#158). No registro 6314 esta linha saiu
  // com "buffer 9.0s" numa fonte que nunca chegou ao loadCompleted: o buffer
  // enchia, o decoder nao comecava, e o cartao era tirado para uma tela
  // preta. O caso que motivou o conserto (18/09) tinha loadCompleted.
  recuperarErroFonte();
  if (canalFonteIdx >= 0 && (player_aberto() || player_mini_ativo()) &&
#ifdef NV_ANDROID
      !video_recuperando_live() &&
#endif
      !player_quer_sair() && player_id_canal()[0]) {
    // TRAVOU DEPOIS DE ABRIR conta como morta, e sem isto nao contava.
    //
    // O prazo acima so corre enquanto player_carregando(), que e
    // `esperandoFonte || (comVideo && !video_pronto())` — depois do
    // loadCompleted ele e 0 e o ramo do prazo morre junto. Uma fonte que abre
    // e para de entregar no meio (upstream caindo, link de canal que expira)
    // nao dispara `paused` nem erro: fica imagem congelada com video_falhou()
    // em 0 para sempre, e o watchdog olhava para o outro lado.
    //
    // video_bufferando_ms() e o par bufferingStart/bufferingEnd do uMS, que o
    // video.c ja recebia e so registrava em marco.
    // ABRIR DEVAGAR NAO E MORRER. MEDIDO na C9 em 18/09 (Meu Futebol, HLS ao
    // vivo a 5,8 Mbps): o pipeline encheu 39 s de buffer em ~10 s e SO ENTAO
    // ficou mais 10 s parado antes do primeiro quadro — 20 s da fonte
    // escolhida ate "hdr do pipeline". O prazo de 12 s declarava a fonte
    // morta, mostrava o cartao de erro, e o conserto "voltou a entregar"
    // tirava o cartao logo depois: erro na tela para uma fonte que estava
    // baixando o tempo inteiro. Buffer que ENCHE e prova de vida; o prazo
    // curto so vale enquanto nada chegou. Com dados e sem quadro, vale o teto
    // longo — o uMS que engole 39 s e nao toca em 45 s esta mesmo travado.
    Uint32 desde = SDL_GetTicks() - canalFonteDesde;
#ifdef NV_ANDROID
    desde = video_live_pedido_ms();
#endif
    int xt = xtream_e_id(player_id_canal());
    const char *limitedError = video_erro_texto();
    if (xt && xtream_conexoes_limitadas() && limitedError &&
        (strstr(limitedError, "403") || strstr(limitedError, "458") || strstr(limitedError, "509"))) {
      canalFonteIdx = -1;
      if (player_mini_ativo()) { falhaCanalMini(NULL); return; }
      erroCanalXtream();
      video_parar();
      return;
    }
    // ESPERA DE AJUSTES (Live TV > Espera para abrir o canal, ou o "Aplicar"
    // do diagnostico da Live TV): 25 ou 45 s no lugar dos 15 s do Xtream sem
    // decoder e dos 25 s da fonte viva sem dado. O prazo curto da fonte MUDA
    // (4 s) fica: ela ja provou que nao responde.
    Uint32 espera = ajustes_livetv_espera_ms();
    Uint32 semDecMs = espera ? espera : CANAL_SEM_DECODER_MS;
    Uint32 prazo = (espera && canalFontePrazo == CANAL_FONTE_PRAZO_MS) ? espera : canalFontePrazo;
#ifdef NV_ANDROID
    // Initial silence gets twelve seconds from HTTP open, independent of HLS stall recovery.
    if (!video_pronto() && video_buffer_fim() <= 0.5) prazo = CANAL_TRAVA_MS;
#endif
    Uint32 teto = espera > CANAL_ABRE_TETO_MS ? espera : CANAL_ABRE_TETO_MS;
    int semDecoder = (xt || canalViaProxy) && player_carregando() && desde > semDecMs &&
        video_buffer_fim() > 0.5 && !video_decoder_anunciou();
    unsigned bufferMs = video_bufferando_ms();
#ifdef NV_ANDROID
    if (!desde) bufferMs = 0; // Decoder release is not a stalled network request.
#endif
    unsigned travaMs = CANAL_TRAVA_MS, paradoMs = NV_LS_PARADO_MS;
#ifdef NV_ANDROID
    if (bufferMs) {
      paradoMs = nv_ls_buffer_prazo(video_live_segmento_ms());
      // Give the same-source watchdog its normal four-second lead over failover.
      if (paradoMs > NV_LS_PARADO_MS) travaMs = paradoMs + 4000u;
    }
#endif
    if (!video_falhou() && !video_terminou()) liveturbo_vivo();
    // QUEDA DEPOIS DA IMAGEM (turbo): o erro do player no meio do canal vale como
    // fim de fluxo, e o vigia reabre a mesma fonte antes de trocar ou mostrar erro.
    // Conta recusada nao: insistir so piora.
    // O turbo ja insiste sozinho no segmento: encher o buffer ganha mais prazo antes
    // de jogar fora o que baixou e reabrir.
    if (bufferMs && liveturbo_disponivel()) { paradoMs = 20000u; travaMs = 26000u; }
    int caiu = liveturbo_disponivel() && video_falhou() && !player_fonte_falhou() && (liveStall.andou || liveStall.tentativa) &&
        !liveturbo_pausa_pedida() && !(limitedError && (strstr(limitedError, "401") || strstr(limitedError, "458") || strstr(limitedError, "509")));
    int morta = player_fonte_falhou() || (video_falhou() && !caiu) ||
        (player_carregando() && desde > prazo && video_buffer_fim() <= 0.5) ||
        (player_carregando() && desde > teto) ||
        bufferMs > travaMs || semDecoder;
    // CANAL QUE PAROU DEPOIS DE TOCAR (#302): fim de fluxo, posicao parada ou
    // buffering por 8 s (HLS Android usa o prazo limitado do segmento).
    // EOF de live TPK com progresso reabre imediatamente
    // sem gastar tentativa; as demais quedas reabrem a MESMA fonte, ate
    // NV_LS_MAX vezes (livestall.h); esgotou, cai no caminho de sempre (proxima
    // fonte). Pausa da pessoa nunca entra. No webOS o fim do buffer parado
    // com reserva curta tambem conta (fonte seca, reabre antes de congelar).
    // So roda se o watchdog acima nao ja declarou a fonte morta (erro de
    // verdade tem o seu proprio caminho).
    { static int lsIdx = -1;
      static char lsId[64];
      int ls;
      if (lsIdx != canalFonteIdx || strncmp(lsId, player_id_canal(), sizeof lsId - 1)) {
        nv_ls_zerar(&liveStall);
        lsIdx = canalFonteIdx;
        snprintf(lsId, sizeof lsId, "%s", player_id_canal());
      }
      double livePos = video_pronto() ? video_pos() : 0.0, liveFim = video_buffer_fim();
#ifdef NV_ANDROID
      if (video_pronto()) video_live_progresso(&livePos, &liveFim);
#endif
      int estavaPendente = liveStall.pendente;
      ls = nv_ls_passo_buf_prazo(&liveStall, SDL_GetTicks(), livePos,
                           video_pronto() || caiu, player_pausa_pessoa(), video_terminou() || caiu,
                           bufferMs, liveFim, paradoMs);
      if (morta) {
        nv_ls_zerar(&liveStall);
      } else if (estavaPendente && !liveStall.pendente && ls == NV_LS_NADA) {
        printf("[canal] reproducao recuperou: reabertura pendente cancelada (fonte %d)\n", canalFonteIdx);
        fflush(stdout);
      } else if (ls == NV_LS_AGENDOU) {
        printf("[canal] parou de tocar (fim de fluxo=%d, posicao %.1fs, buffering %u ms): "
               "reabrindo a fonte %d, tentativa %d/%d em %u ms\n", video_terminou(),
               livePos, video_bufferando_ms(), canalFonteIdx, liveStall.tentativa,
               NV_LS_MAX, nv_ls_espera_ms(liveStall.tentativa));
        fflush(stdout);
        // A primeira volta costuma levar um ou dois segundos: so avisa se insistir.
        if (!liveturbo_disponivel() || liveStall.tentativa > 1)
          player_toast_ex(i18n("Conexão caiu, reconectando…"), 4000, "aj_wifi-off", PLR_TOM_LIMITE);
      } else if (ls == NV_LS_REABRIR) {
        const Stream *mesma = stream_item(canalFonteIdx);
        if (mesma) {
          static char viaProxy[NV_MEDIA_URL_MAX + 128];
#ifdef NV_TPK
          if (video_terminou() && !liveStall.pendente)
            printf("[canal] tpk EOF de live: reabrindo a fonte %d imediatamente (sem tentativa)\n", canalFonteIdx);
          else
#endif
          printf("[canal] reabrindo a fonte %d (tentativa %d/%d)\n", canalFonteIdx,
                 liveStall.tentativa, NV_LS_MAX);
          fflush(stdout);
          marco("canal: parou, reabrindo a mesma fonte");
          canalFonteDesde = SDL_GetTicks();
          const char *origem = mesma->url;
          if (!strncmp(origem, PROXYTS_PREFIXO, strlen(PROXYTS_PREFIXO))) origem += strlen(PROXYTS_PREFIXO);
          video_definir_cabecalhos(mesma->cabecalhos);
          proxyts_definir_cabecalhos(canalViaProxy ? mesma->cabecalhos : "");
          snprintf(viaProxy, sizeof viaProxy, "%s%s", canalViaProxy ? PROXYTS_PREFIXO : "", origem);
          player_definir_fonte(viaProxy);
          nv_ls_reaberto(&liveStall, SDL_GetTicks());
        } else {
          morta = 1;
        }
      } else if (ls == NV_LS_DESISTIR) {
        printf("[canal] fonte %d parou %d vezes seguidas: proxima fonte\n", canalFonteIdx, NV_LS_MAX);
        fflush(stdout);
        morta = 1;
      }
    }
    // O formato que tocou vai na frente nos proximos canais (xtream.h).
    { static char tocouUrl[64];
      if (xt && video_pronto() && strncmp(tocouUrl, player_id_canal(), sizeof tocouUrl - 1)) {
        snprintf(tocouUrl, sizeof tocouUrl, "%s", player_id_canal());
        xtream_formato_canal_funcionou(player_id_canal(), video_url_atual());
      }
      if (!video_pronto()) tocouUrl[0] = 0; }
    if (video_pronto() && !canalMemorizado) {
      const Stream *atual = stream_item(canalFonteIdx);
#ifdef NV_ANDROID
      // Sem o proxy para comparar (pausa desligada ou sem pendrive), "direto" nao
      // e escolha: lembrado, tiraria a pausa deste host quando o pendrive chegasse.
      if (!proxyts_disponivel()) atual = NULL;
#endif
      if (atual) rotahost_funcionou(atual->url, rotaAprendida(atual), player_modo_canal_usado());
      canalMemorizado = 1;
    }
    if (morta) {
      const Stream *atual = stream_item(canalFonteIdx);
      if (atual) rotahost_falhou(atual->url, canalViaProxy);
      // POR QUE MORREU, numa linha (#158): o registro so dizia "fonte 0 nao
      // abriu", e a diferenca entre "erro do servidor", "sem dado" e "dado
      // sem decoder" e o que decide o proximo conserto.
      printf("[guia] fonte %d morta: falhou=%d erro='%s' buffer=%.1fs decoder=%d "
             "carregando=%d %ums reason=%s\n", canalFonteIdx, video_falhou(), video_erro_texto(),
             video_buffer_fim(), video_decoder_anunciou(), player_carregando(), (unsigned)desde,
             video_falhou() ? "player-error" : semDecoder ? "no-decoder" :
             video_buffer_fim() <= 0.5 ? "request-timeout" : "stalled");
      fflush(stdout);
      int prox = stream_canal_proxima(canalFonteIdx);
      const Stream *s;
      // Try the other route once before advancing: proxy -> direct (#283),
      // or webOS direct -> proxy when bytes arrived without a decoder (#625).
      if (retentarCanal()) return;
      // PORTAL STALKER: nao existe "proxima fonte" — cada canal tem uma so, e
      // o que morre nao e o canal, e o LINK, que vale minutos. Avancar o indice
      // aqui cairia direto no ramo de desistir, entao o conserto e pedir um
      // link novo para o MESMO canal.
      //
      // Com teto: `stalkerTentativas` impede que um portal fora do ar vire um
      // laco de create_link a cada 12 s para sempre. O teto zera quando o canal
      // troca (canalFonteIdx = -1 em tocarCanal).
      if (canalTentativas < ROTAHOST_TETO_CANAL &&
          (stalker_e_id(player_id_canal()) || m3u_e_id(player_id_canal()))) {
        if (stalkerRenovando) return;
        if (stalkerTentativas < CANAL_STALKER_TENTATIVAS) {
          unsigned geracao = novaGeracaoFonte();
          fontePedidoGeracao = geracao;
          fonteEscolhida = -2;
          stalkerRenovando = 1;
          const Stream *atual=stream_item(canalFonteIdx);
          const char *id=atual && stalker_e_id(atual->canalVariante)?atual->canalVariante:player_id_canal();
          if (pedirFonteJob(FJOB_STALKER, geracao, id, 1) >= 0) {
          // A resposta e aplicada no bloco acima depois do join. Enquanto
          // isso, o watchdog nao dispara outro pedido em paralelo.
          canalFonteIdx = -2;
          canalFonteDesde = SDL_GetTicks();
          printf("[stalker] link do canal expirou; renovando (%d/%d)\n",
                 stalkerTentativas + 1, CANAL_STALKER_TENTATIVAS);
          return;
          }
          stalkerRenovando = 0;
        }
        if (!guia_tem_variantes(player_id_canal())) {
          canalFonteIdx = -1;
          if (player_mini_ativo()) falhaCanalMini(NULL);
          else player_erro_fonte();
          return;
        }
        // Exhausted renewal budget: continue through normal variant fallback.
      }
      // A MESMA URL DE NOVO NAO E "PROXIMA". MEDIDO na C9 em 19/09 (Fenix TV,
      // canal com 4 fontes, duas com a mesma url de proxy): a fonte travou
      // por 12 s a 600 kbps, o watchdog declarou morta e a "proxima" era a
      // mesma url — recarregou o mesmo fluxo lento e travou de novo. Pula as
      // repetidas; a lista continua na ordem do addon.
      while (prox >= 0 && prox < stream_n()) {
        const Stream *cand = stream_item(prox), *atual = stream_item(canalFonteIdx);
        if (!cand || !atual || strcmp(cand->url, atual->url) != 0) break;
        prox = stream_canal_proxima(prox);
      }
      s = (prox >= 0 && prox < stream_n()) ? stream_item(prox) : NULL;
      if (canalTentativas >= ROTAHOST_TETO_CANAL) {
        printf("[canal] teto de tentativas (%d) atingido\n", ROTAHOST_TETO_CANAL);
        s = NULL;
      }
      if (s) {
        canalTentativas++;
        if(stalker_e_id(s->canalVariante))stalkerTentativas=0;
        printf("[guia] fonte %d nao abriu; tentando %d\n", canalFonteIdx, prox);
        marco("canal: fonte morta, proxima");
        stream_definir_atual(prox);
        canalFonteIdx = prox; canalFonteDesde = SDL_GetTicks();
        // Prazo pela classe da PROXIMA, nao por "a lista ja falhou uma vez":
        // com todas mudas o curto matava a 4K que abre em 11,8 s (25/09).
        canalFontePrazo = stream_canal_prazo_longo(prox)
                            ? CANAL_FONTE_PRAZO_MS : CANAL_FONTE_PRAZO_MUDA_MS;
        { static char viaProxy[NV_MEDIA_URL_MAX + 128];
          player_definir_fonte(urlCanal(s, viaProxy, sizeof viaProxy)); }
      } else {
        canalFonteIdx = -1;
        // Sem mais fonte na lista: na tela cheia vira o erro de sempre; na
        // previa e no PiP a miniatura sai e a ilha diz o que houve.
        if (player_mini_ativo()) falhaCanalMini(NULL);
        else if (xt) erroCanalXtream();
        else player_erro_fonte();
        if (semDecoder) { video_parar(); sondarCanalXtream(player_id_canal()); }
      }
    }
  } else {
    nv_ls_zerar(&liveStall);   // fora de canal / fonte em troca: o vigia recomeca do zero
  }

  // Com a pergunta do outro corte no ar nao ha fonte a vigiar nem a reabrir.
  usbPasso(agora);
  int semInternetVOD = player_outro_corte_aberta() || usbS.ativa || segurarQuedaInternet();
  player_espera_internet(queda == QUEDA_SEM_INTERNET);
  if (!semInternetVOD) vigiarFonteGuardada();
  vigiarPartes();
  guardarPosicaoFonteFalha();
  registrarFonteVODTocando();
  fitDuracaoMidia();
  acertaFotosPasso(agora);
  fitPassivaPermitir();
  addonguia_atualizar(tela == TELA_HOME && homePronta && !player_aberto() &&
      !detail_aberto() && !resolver_aberto() && !novcartao_aberto() && !comecar_aberto());
  {
    int p = addonguia_pedido();
    if (p == AGP_FONTES && player_aberto()) {
      guiaTorrentRepetir = 0;
      torrentSessao++; torrentPendente = -1; p2pmotor_cancelar(); p2p_cancelar();
      player_voltar_a_esperar(); player_inicio_folha(); nomeParaFolha(); stream_folha_abrir();
    }
    else if (p == AGP_PROXIMA && player_aberto()) {
      int atual = stream_atual();
      if (atual >= 0) stream_automatico_excluir(atual);
      player_inicio_motivo(PM_PESSOA);
      player_voltar_a_esperar(); (void)pedirProximaFonteVOD(atual, 0);
    } else if (p == AGP_REPETIR && player_aberto()) {
      int atual = stream_atual();
      const Stream *s = stream_item(atual);
      player_inicio_motivo(PM_REPETE);
      player_voltar_a_esperar();
      if (s && (!s->url[0] || s->appResolvido) && s->infoHash[0] &&
          addonmodo_get(s->addonIdentidade) != AM_DIRETO) pedirTorrentEscolhido(atual);
      else {
        uint64_t id = addonguia_identidade();
        guiaTorrentRepetir = addonmodo_get(id) == AM_P2P ? id : 0;
        buscarParaPlayerModo(1); aguardandoFonte = 1;
      }
    } else if (p == AGP_REPETIR) {
      // FAROL (6C): reconexao de debrid pelo Resolver com o player fechado.
      // Reabre o ultimo titulo VOD no ponto salvo; sem titulo na sessao, avisa
      // que a conta reconectou. Sem laco: AGP_REPETIR e de uso unico.
      static CatItem ult;
      int ultT = 0, ultE = 0, reabriu = 0;
      if (player_ultimo_titulo(&ult, &ultT, &ultE)) {
        int idx = cat_indice_reabrir(-1, &ult);
        if (idx >= 0 && !travaui_abrir_espera(idx, ultT, ultE)) {
          menu_fechar();
          diagnostico_cancelar_vazao();
          limparFonteVOD();
          player_inicio_pedido(SDL_GetTicks(), PLR_INICIO_REPARO, 0, 0);
          player_abrir(idx, NULL);
          if (ultE > 0) player_definir_episodio(ultT, ultE);
          guiaTorrentRepetir = 0;
          buscarParaPlayerModo(1);
          aguardandoFonte = 1;
          reabriu = 1;
        }
      }
      if (!reabriu) {
        ilha_avisar("farol-debrid", ILHA_OK, "aj_cloud",
                    i18n("A conta voltou. Addons atualizados."), 4000u, 0);
      }
    } else if (p == AGP_FILEIRAS) {
      ajustes_abrir_fileiras(); trocarTela(TELA_AJUSTES);
    }
  }
  atenderPedidoProximaFonte();
  atenderOutroCorte();
  if (!semInternetVOD) renovarVodInterrompido();
  vigiarTbRecuperar();
  if (!semInternetVOD) {
    vigiarTravadaGuardada();
    tentarProximaFonteVOD();
  }
  senseAvancarConserto(agora);
  lembrarAutomatica();
  bingeDaFonteAtual();
  lembrarTocando();
  if(player_id_canal()[0] && video_pronto() && !video_falhou() && !player_fonte_falhou()) {
    static unsigned generation;static int index=-1;
    int current=stream_atual();const Stream *s=stream_item(current);
    if(s && (generation!=stream_lista_geracao() || index!=current)) {
      generation=stream_lista_geracao();index=current;
      guia_variante_tocou(s->canalVariante[0]?s->canalVariante:player_id_canal());
    }
  }
  atualizarMotivoInicio();
  // O OK na explicacao da ilha: sai do player e cai em Ajustes > Fontes e addons
  // > Escolha da fonte, na linha da espera. A pessoa pediu: e o unico caso em
  // que a explicacao leva a algum lugar.
  if (player_pediu_ajustes_fonte() && player_aberto()) {
    printf("[fonte] ilha: OK abriu Ajustes > Escolha da fonte\n"); fflush(stdout);
    aguardandoFonte = 0;
    limparFonteVOD();
    novaGeracaoFonte();
    limparFontePendente();
    diagnostico_cancelar_vazao();
    player_definir_motivo_inicio("");
    player_encerrar();
    if (detail_aberto()) detail_fechar_seco();
    ajustes_abrir_na_espera_fonte();
    trocarTela(TELA_AJUSTES); menu_definir_destino(MENU_AJUSTES);
  }
  if (!semInternetVOD) vigiarAberturaManual();
  orientarFalhaVOD();
  processarTorrentJob();

  // UM ARQUIVO escolhido em "Arquivos desta fonte" (segurar OK na folha).
  if (aguardandoFonte != 2) consumirEscolhaParte();
  int fonte;
  if (aguardandoFonte != 2 && stream_folha_escolheu(&fonte)) tocarFonteEscolhida(fonte, 1);
  // Troca pedida pelo Farol (acoes de fonte): abre como escolha manual, mas sem
  // guardar a fonte como preferencia do titulo (manual == 2).
  if (aguardandoFonte != 2 && stream_farol_troca_escolheu(&fonte)) {
    int outro = senseReabrindoAutomatico() && ajustes_outro_corte() == OUTRO_CORTE_AUTOMATICO &&
                stream_troca_de_corte(stream_atual(), fonte);
    farolReabrirFonte(fonte, 2, farolPosicaoRetomada());
    if (outro) avisarOutroCorte();
  }
  // Farol (#34): "Buffer maior" / "Desligar o HDR" pedem para reabrir a MESMA
  // fonte na posicao atual, sem gravar preferencia manual de fonte e mantendo os
  // overrides temporarios desta reproducao.
  // Tambem sem player_aberto(): a sessao retida (saiu para os Ajustes) ou a
  // ultima fonte VOD reabrem do mesmo jeito; a fonte vem da acao, nao do
  // stream_atual() do quadro. Se nada reabriu, reabrir_fim solta os overrides.
  { double posFarol; int fonteFarol;
    if (aguardandoFonte != 2 && farolacao_rede_reabertura_pedida(&posFarol, &fonteFarol)) {
      int reabriu = 0;
      if (fonteFarol < 0) fonteFarol = stream_atual();
      if (fonteFarol >= 0 && stream_item(fonteFarol)) {
        farolReabrirFonte(fonteFarol, 0, posFarol);
        reabriu = player_aberto();
      }
      farolacao_rede_reabrir_fim(reabriu);
    } }
  juntosAbrirEFonte(agora);
  if (player_pediu_marcar_cena()) {
    int estava = recenviar_aberto();
    cenas_tecla();
    if (!estava && recenviar_aberto() && player_aberto() && !player_eh_canal())
      player_pausar(1);
  }
  cenas_atualizar();
  atualizarBuscaFala();
  if (senseTentar) {
    senseTentar = 0;
    if (aguardandoFonte != 2 && player_aberto()) senseTentarAberto();
  }
  { int daSense = senseFontes && player_aberto();
  senseFontes = 0;
  if (aguardandoFonte != 2 && (player_pediu_fontes() || juntosui_pediu_fontes() || daSense)) {
    char base[24];
    stream_folha_contexto(player_linha_episodio());
    idBaseDoTitulo(base, sizeof base);
    stream_preferir(base[0] ? fontepref_escolher_manual(base) : -1);
    nomeParaFolha(); stream_folha_abrir();
  } }
  if (player_pediu_sense() && player_aberto()) {
    if (pausao_visivel()) senseui_abrir_pausa();   /* S-27: o resumo da reproducao */
    else senseui_abrir(0);                         /* cartao de erro da fonte */
  }
  if (senseui_aberto() && player_aberto()) {
    pausao_activity();
  }
  if (aguardandoFonte != 2 && player_aberto() && player_pediu_farol_acao) {
    int fa = player_pediu_farol_acao();
    if (fa == FAROL_A_ABRIR_DEBRID || fa == FAROL_A_RECONECTAR_DEBRID) {
      int ag = -1;
      uint64_t aid = player_ultimo_addon_farol();
      if (aid) {
        for (int a = 0; a < addons_n(); a++) {
          if (addonmodo_id(addons_base(a)) == aid && addons_fornece(a, ADD_STREAM)) {
            ag = a;
            break;
          }
        }
      }
      if (ag < 0 && stream_atual() >= 0) {
        int cand = stream_ordem_addon(stream_atual());
        if (cand >= 0 && cand < addons_n() && addons_fornece(cand, ADD_STREAM))
          ag = cand;
      }
      if (addons_n() > 0) {
        menu_fechar();
        addonguia_reconectar_debrid(ag);
      } else {
        if (farol_registrar_resultado) farol_registrar_resultado(fa, 0);
        aguardandoFonte = 0; limparFonteVOD(); novaGeracaoFonte(); limparFontePendente();
        player_encerrar();
        if (detail_aberto()) detail_fechar_seco();
        ajustes_abrir_na_espera_fonte();
        trocarTela(TELA_AJUSTES); menu_definir_destino(MENU_AJUSTES);
      }
    } else if (fa == FAROL_A_TENTAR_DE_NOVO && !player_id_canal()[0]) {
      playerTentarDeNovo();
      if (farol_registrar_resultado) farol_registrar_resultado(fa, 1);
    } else if (fa == FAROL_A_ENVIAR_REGISTRO) {
      avisos_enviar_registro_atual();
      player_toast_ex(i18n(FT_ENVIANDO), 3500u, "aj_send", PLR_TOM_INFO);
      if (farol_registrar_resultado) farol_registrar_resultado(fa, 1);
    } else if (fa > 0) {
      int ok = farolExecutarAcaoApp(fa, 0);
      if (ok) {
        if (farol_sessao_reiniciar) farol_sessao_reiniciar();
        if (fa == FAROL_A_LIMPAR_CACHE || fa == FAROL_A_RECONECTAR_REDE)
          farolReabrirMesmaFonte();
        else if (fa == FAROL_A_TROCAR_FAIXA)
          player_limpar_erro_fonte();
      }
    }
  }

  guiaVodEntrada();
  {CatItem it;if(aguardandoFonte!=2&&g5ui_multiview_channel(&it)){
    float x,y,w,h;
    if(player_mini_no_guia_ativo())player_fechar_mini();
    g5ui_multiview_rect(&x,&y,&w,&h);player_mini_no_guia(x,y,w,h);player_manter_mini();tocarCanal(&it);video_volume(100);
  }}
  { char idEsporte[128];
    if (aguardandoFonte != 2 && esportesui_pediu_canal(idEsporte, sizeof idEsporte)) {
      int aceito=guia_pedir_canal_id(idEsporte);
      printf("[esportes] pedido de reproducao: %s\n",aceito?"aceito":"canal indisponivel");fflush(stdout);
    }
  }
  // CANAL ESCOLHIDO NO GUIA — tela cheia ou faixa, mesma acao: toca direto.
  { CatItem it;
    if (aguardandoFonte != 2 && guia_pediu_canal(&it)) {
      // OK num canal que nao e o do preview abre em tela cheia: a sessao do
      // preview sai antes (miniGuia armado mandaria o canal novo para o preview).
      if (player_mini_no_guia_ativo()) player_fechar_mini();
      tocarCanal(&it);
    } }
  // O PREVIEW DO GUIA e uma sessao "mini no guia" do player: mesma busca de
  // fonte, mesmo watchdog, e o OK nele depois so faz a janela crescer.
  { CatItem it;
    if (aguardandoFonte != 2 && guia_pediu_preview(&it)) {
      // UMA conexao por vez (conta limitada ou nao): o preview novo so abre
      // depois de a sessao anterior estar fechada — nunca duas no ar.
      if (player_mini_no_guia_ativo() &&
          (strcmp(player_id_canal(), it.imdb) || strcmp(atualCanalBase, guia_canal_origem())))
        player_fechar_mini();
      float x, y, w, h;
      guia_preview_rect(&x, &y, &w, &h);
      player_mini_no_guia(x, y, w, h);
      player_manter_mini();
      tocarCanal(&it);
      video_volume(ajustes_guia_previa_sem_som()?0:100);
    } }
  /* A source may become active after the preview request. Reapply on readiness
   * or mode changes, and restore audio when leaving the guide preview. */
#include "guide_audio.inc"
  if (guia_pediu_parar_preview() && player_mini_no_guia_ativo()) player_fechar_mini();
  // OK no canal que ja toca no preview: tela cheia crescendo, SEM carregar.
  if (guia_pediu_restaurar() && player_mini_no_guia_ativo()) {
    player_restaurar();video_volume(100);
    printf("[guia] preview -> tela cheia no mesmo fluxo\n");
    fflush(stdout);
  }
  // Second OK on the playing channel, Guide/Menu or BLUE: full guide with preview.
  if (guia_pediu_guia_cheio() && player_aberto() && player_id_canal()[0]) guiaComCanalNoAr();
  // O botao "Guia" do OSD do canal: o mesmo guia completo, com o canal no
  // preview e tocando.
  if (player_pediu_guia_cheio() && player_aberto() && player_id_canal()[0]) guiaComCanalNoAr();
  // Sessao do preview sem guia na tela (saiu por um caminho que nao passou
  // pelo sair() do guia): nao fica tocando escondida.
  if (player_mini_no_guia_ativo() && !player_janela_animando(NULL, NULL, NULL, NULL) &&
      (tela != TELA_GUIA || !guia_aberta()))
    player_fechar_mini();

  canalEsperaPasso(agora);
  // CH+/- COM CANAL NO AR: zap na ordem do guia (`dir` e o deslocamento que o
  // debounce do player somou, nao so +1/-1). A lista pode ainda nao ter
  // sido carregada (guia nunca aberto nesta sessao): a primeira tecla dispara
  // a carga e nao troca nada, a seguinte ja zapeia. Enquanto o canal atual
  // escolhe a fonte (ate 4 s por variante) o pedido FICA no player, que soma os
  // toques seguintes: le-lo aqui o apagaria.
  { int dir = aguardandoFonte != 2 ? player_pediu_zap() : 0;
    if (dir && player_aberto()) {
      const char *id = player_id_canal();
      CatItem it;
      // Na ponta da lista entra a Minha noite (minhanoite.h), se tiver grade.
      if (id[0] && guia_zap_da_volta(id, dir)) {
        MnFonte mf;
        if (mn_zap(0, mnMontar(&mf) > 0, 1) == MN_ZAP_MINHA && tocarMinhaNoite(id)) dir = 0;
      }
      if (!dir) { /* foi para a Minha noite */ }
      else if (id[0] && guia_zap(id, dir, &it)) { zapMarcar(id, it.imdb); tocarCanal(&it); }
      else guia_carregar();
    } }
  mnAtualizar(agora);
  canalNoAr();

  // A LISTA SOBRE O VIDEO (canallista.h). Espiar e voltar nao contam como troca:
  // o "ultimo canal" so muda quando a pessoa escolhe.
  { char id[80];
    if (guia_pediu_lista(id, sizeof id) && player_aberto()) canallista_abrir_em(id); }
  { CanalListaPedido p;
    if (player_aberto() && aguardandoFonte != 2 && canallista_pediu(&p)) {
      char id[80], nome[140], base[NV_ADDON_URL_MAX];
      int igual = !strcmp(guia_canal_grupo_id(player_id_canal()), guia_canal_grupo_id(p.item.imdb)) &&
                  !strcmp(atualCanalBase, guia_canal_origem());
      snprintf(id, sizeof id, "%s", ultCanalId); snprintf(nome, sizeof nome, "%s", ultCanalNome);
      snprintf(base, sizeof base, "%s", ultCanalBase);
      if (!igual) tocarCanal(&p.item);
      if (p.tipo == CL_P_FICAR) canallista_faixa();
      if (p.tipo != CL_P_FICAR) ultimoCanalDefinir(id, nome, base);
      else {
        if (strcmp(guia_canal_grupo_id(p.origemId), guia_canal_grupo_id(p.item.imdb)) ||
            strcmp(p.origemBase, guia_canal_origem())) {
          ultimoCanalDefinir(p.origemId, p.origemNome, p.origemBase);
          zapMarcar(p.origemId, p.item.imdb);
        }
        if (p.comOk) guia_registrar_visto(p.item.imdb);
      }
    } }

  { static CanalListaJuntos j;
    if (player_aberto() && aguardandoFonte != 2 && canallista_pediu_juntos(&j)) {
      guiaComCanalNoAr();
      if (tela == TELA_GUIA) g5ui_multiview_jogos(&j);
    } }

  // ULTIMO CANAL: "0", OK segurado ou o botao do OSD na Live TV. Na primeira
  // vez da sessao, o canal anterior vem do que o perfil guardou. Espera como o zap.
  if (aguardandoFonte != 2 && player_pediu_ultimo() && player_aberto()) {
    CatItem it;
    if (ultCanalId[0] ? canalGuardado(ultCanalId, ultCanalNome, ultCanalBase, &it) > 0
                      : guia_canal_anterior(player_id_canal(), &it)) {
      printf("[livetv] ultimo canal\n"); fflush(stdout);
      tocarCanal(&it);
    }
  }
  // NUMERO DIGITADO (M7): o canal que a regra da decisao 7 acha.
  { int n = player_pediu_numero();
    if (n > 0 && player_aberto() && aguardandoFonte != 2) {
      CatItem it;
      if (guia_numero_canal(n, &it, NULL, 0, 1)) {
        printf("[livetv] numero %d\n", n); fflush(stdout);
        tocarCanal(&it);
      } else guia_carregar();
    } }
  // RECARREGAR (botao do OSD do canal): mesma acao do zap com deslocamento 0 —
  // o proprio canal, fonte buscada de novo.
  // Canal conserva o zap zero. Filme/serie reabre so o pipeline da fonte
  // corrente, sem consultar addons ou pedir outro link ao provedor.
  if (player_pediu_recarregar() && player_aberto() && aguardandoFonte != 2) {
    const char *id = player_id_canal();
    CatItem it;
    if (id[0]) { if (guia_zap(id, 0, &it)) tocarCanal(&it); }
    else recarregarFonteVOD();
  }

  // Live OK without controls, DOWN or BLUE: the mini guide focuses the channel
  // esta tocando. player_id_canal e o id congelado na abertura — o indice no
  // catalogo pode ja ter sido remapeado por uma republicacao da descoberta.
  if (player_pediu_guia() && player_aberto()) {
    if (!appLiveTvPermitida()) {
      glem_aviso_curto(appLiveTvMotivo());
    } else {
      const char *id = player_id_canal();
      guia_overlay_abrir();
      if (id[0]) guia_focar_id(id);
    }
  }
  if (aguardandoFonte != 2 && stream_folha_recarregar()) {
    if (player_aberto()) recarregarListaDoPlayer();
    else {
      const CatItem *ci=cat_item(detail_indice()); char id[64];
      idDoAlvo(ci,id,sizeof id);
      if (ci) { stream_definir_alvo(id); origemFontes(ci); addons_buscar_renovar(id,ci->tipo); }
    }
  }
  { int t,e, autorizado = -1;
    int retomar = travaui_pediu_reproduzir(&autorizado, &t, &e);
    if (aguardandoFonte != 2 && (retomar || episodios_escolheu(&t,&e)) && player_aberto()) {
      int titulo = retomar ? autorizado : player_indice(), reassistindo=player_reassistindo();
      if (retomar && guiaTrava.ativa && autorizado == guiaTrava.index && t == guiaTrava.t &&
          e == guiaTrava.e && nv_perfil_sessao_atual(guiaTrava.perfil)) {
        guiaTrava.ativa = 0;
        guiaTocarVod(&guiaTrava.item, guiaTrava.url);
        goto semEscolhaEpisodio;
      }
      if (travaui_abrir_espera(titulo, t, e)) goto semEscolhaEpisodio;
      if (episodioNaSala(titulo, t, e)) goto semEscolhaEpisodio;
      reabrirGuardar(titulo);
      Uint32 pedidoEm = SDL_GetTicks();
      diagnostico_cancelar_vazao();
      player_encerrar();
      celebracaoSaiuDoPlayer();
      player_inicio_pedido(pedidoEm, PLR_INICIO_EPISODIO, 0, 0);
      if (reabrirTitulo(titulo) < 0) { player_inicio_cancelar(); goto semEscolhaEpisodio; }
      player_rewatch(reassistindo);
      player_definir_episodio(t,e);
      buscaNextAlvo[0] = 0;   // episodio escolhido na lista: a memoria do titulo, nao o Next
      marco("buscando fontes"); buscarParaPlayer();
      // "Reusar o ultimo link": o episodio ja tocou com um link que vale? Abre
      // nele; a busca acima segue em segundo plano para o recuo e a folha.
      if (!tocarParteGuardada() && !(ajustes_link_reusar() && tocarFonteGuardada(0))) aguardandoFonte=1;
    }
    semEscolhaEpisodio:;
    // Trava fechada sem liberar (Voltar/cancelar): o contexto do Guia nao fica
    // pendente para vazar numa abertura posterior (Home).
    if (guiaTrava.ativa && aguardandoFonte != 2 && !travaui_aberta()) guiaTrava.ativa = 0;
  }
  { int t,e;
    if (aguardandoFonte != 2 && player_pediu_proximo(&t,&e) && player_aberto()) {
      int titulo = player_indice();
      if (!travaui_abrir_espera(titulo, t, e) && !episodioNaSala(titulo, t, e))
        abrirProximoEpisodio(t,e,0);
      else {
        // A folha ou a sala assumiu o pedido. Voltar precisa permitir novo OK.
        proximopreparo_cancelar();
        player_episodio_pedido_liberar();
      }
    }
  }
  episodios_atualizar(dt);
  // O player devolve 1 para a coluna de audio e 2 para a de legenda.
  { int q = player_pediu_faixas();
    if (q) faixas_abrir_em(q == 2 ? 1 : 0); }
  APP_TEMPO("fontes");
  NV_PASSO("app: faixas_atualizar");
  if (!player_retido()) faixas_atualizar(dt, agora);
  NV_PASSO("app: folha e avisos");
  atualizarFolha(dt, agora);
  // FOLHA FECHADA SEM ESCOLHER, com o player esperando por ela. Voltar na
  // folha e "desisti", nao "tente sozinho": abrir a fonte que a pessoa acabou
  // de recusar seria contradizer o gesto. O player fecha e a pagina do titulo
  // volta com o Assistir (antes: o cartao de erro, e um segundo Voltar).
  if (folhaParaTocar && !stream_folha_aberta()) {
    folhaParaTocar = 0;
    if (juntos_fase() == JF_PREPARADO) {
      juntos_cancelar_preparo();
      if (player_aberto()) player_encerrar();
    } else if (player_aberto()) player_desistir_fonte();
  }

  // SAIR DO PLAYER COLOCA O TITULO NA FRENTE DE "CONTINUAR ASSISTINDO".
  //
  // Relato antigo: "assisto um filme ou episodio, saio do player, e o titulo so
  // aparece em Continuar assistindo depois de fechar e reabrir o app". A
  // resposta foi desc_repetir() quando o titulo nao estava na fileira — o ciclo
  // inteiro (~20 s nesta TV), que republicava a home e punha "Carregando
  // fileiras…" na ilha bem no voo do player ate a pilula. E o card so entrava
  // depois do pouso (dono, 03/10). Hoje fecharSessao ja refaz so o Continuar
  // num fio (desc_refazer_continuar), e o card entra LOCAL no mesmo quadro
  // (desc_continuar_otimista, logo depois de player_encerrar/suspender, com o
  // progresso ja no item): na frente, onde a refacao tambem o poe.
  //
  // VOLTAR NUM CANAL ABERTO PELO GUIA: o video encolhe para o preview do guia,
  // na hora (sem esperar o fade da interface do player) e sem recarregar. O
  // PiP de canto ficou para os canais abertos fora do guia.
  // player_minimizavel exclui a conta Xtream limitada, mas AQUI o fluxo ja
  // esta no ar: encolher para o preview nao abre conexao nenhuma, e BACK tem
  // de se comportar como o botao GUIA (mesmo pipeline, sem recarregar).
  if (player_quer_sair() && player_eh_canal() && player_com_video() &&
      tela == TELA_GUIA && guia_aberta())
    guiaComCanalNoAr();
  // Um bloco de A noite fecha sozinho no fim: quem vem depois ja esta escolhido.
  if (player_aberto()) { const CatItem *cn = player_indice() >= 0 ? cat_item(player_indice()) : NULL;
    if (cn && sensepag_noite_tocando(cn->imdb)) player_fim_proprio(1); }
  if (player_quer_sair() && !player_minimizavel() && ajustes_saida_player_home())
    player_preparar_retencao();
  if (player_quer_sair() && !player_aberto()) {
    if (player_minimizavel()) {
      // CANAL AO VIVO sai para PiP: o fluxo fica num canto da tela em vez de
      // morrer. O caminho de baixo e o dos filmes/series — progresso a
      // gravar e nada para continuar no canto.
      //
      // A PRIMEIRA vez pergunta: a miniatura ja abre atras do cartao, e a
      // pessoa decide vendo a coisa funcionando — "continuar no canto" ou
      // "fechar o video". A escolha fica gravada (pipintro.c).
      int d = pipintro_decisao();
      if (d < 0) { player_minimizar(); pipintro_abrir(); }
      else if (d) player_minimizar();
      else player_encerrar();
    } else {
    int idx = player_indice();
    const CatItem *ci = idx >= 0 ? cat_item(idx) : NULL;
    // O fundo do voo, copiado ANTES da saida: desc_continuar_otimista troca o
    // bloco do catalogo e `ci` deixa de valer.
    char fundoVoo[sizeof ci->backdrop], imdbSaiu[sizeof ci->imdb];
    snprintf(fundoVoo, sizeof fundoVoo, "%s", ci ? ci->backdrop : "");
    snprintf(imdbSaiu, sizeof imdbSaiu, "%s", ci ? ci->imdb : "");
    { unsigned vivoAntes = ilhacart_vivo_seq();
      int eraPassivo = player_passivo();
      if (!ajustes_saida_player_home() || !player_suspender()) player_encerrar();
      // Titulo visto: arma o aviso das Conquistas (so se ligado em Ajustes).
      celebracaoSaiuDoPlayer();
      const int visto = player_saiu_visto();
      if (visto) conquistas_aviso_armar();
      if (!eraPassivo && !juntos_no_player() && sensepag_noite_saiu(imdbSaiu, visto, ajustes_proximo_auto() ? ajustes_proximo_contagem() : 0)) {
        if (detail_aberto()) detail_fechar_seco();
        if (vertudo_aberta()) vertudo_fechar_seco();
        if (menu_aberto()) menu_fechar();
        trocarTela(TELA_HOME);
        menu_definir_destino(MENU_INICIO);
      }
      // UM LUGAR SO (cwretido.h): o cartao da ilha / a faixa "Retomar agora"
      // acabaram de pegar o titulo (player_encerrar -> ilhacart_player_saiu,
      // home_registrar_retorno) e ele NAO entra em "Continuar assistindo"
      // agora; entra quando sair de la. Sem cartao nem faixa (sem conta, ou
      // titulo terminado), o de sempre: na frente, local.
      cwRetidoSincronizar();
      // O indice CORRENTE do titulo (o player grava por ele, idxAtual).
      if (!eraPassivo && imdbSaiu[0] && !cw_retido_exclui(imdbSaiu))
        desc_continuar_otimista(cat_indice_vivo(idx, imdbSaiu));
      // MINIMIZAR NA ILHA (pedido do dono, 02/10): saiu no MEIO (esta saida
      // virou a atividade ao vivo, o criterio de home_retorno_vale) com o
      // relogio ligado e "Ao sair do player" = home. A pagina do titulo e o
      // que mais estiver por cima fecham SECOS — quem anima e o quadro do
      // video encolhendo ate a pilula. Terminou o titulo: o fluxo de sempre.
      if (ajustes_saida_player_home() && ilhacart_vivo_seq() != vivoAntes) {
        if (detail_aberto()) detail_fechar_seco();
        if (vertudo_aberta()) vertudo_fechar_seco();
        if (menu_aberto()) menu_fechar();
        trocarTela(TELA_HOME);
        menu_definir_destino(MENU_INICIO);
        ilha_minimizar(fundoVoo[0] ? fundoVoo : NULL);
#ifdef NV_ANDROID
        // A sessao ficou pausada atras da home: o voo comeca DISSOLVENDO a
        // partir do proprio video parado (ilha_minimizar_dissolver).
        ilha_minimizar_dissolver(player_retido());
#endif
      } }
    }
  }

  cwRetidoSincronizar();
  ilha_vivo_retida_definir(player_retido() && !player_retido_so_voo());
#ifdef NV_TOUCH_UI
  { static float guiaW, guiaH;
    if (guiaW != NV_TELA_W || guiaH != NV_TELA_H) {
      guiaW = NV_TELA_W; guiaH = NV_TELA_H;
      if (player_mini_no_guia_ativo()) {
        float x, y, w, h;
        guia_preview_rect(&x, &y, &w, &h);
        player_mini_no_guia(x, y, w, h);
      }
    }
  }
#endif
  if (player_aberto() && (central_aberta() || recenviar_aberto() || travaui_aberta() ||
      pessoas_aberto() || recomenda_aberta() || guia_overlay_aberta() || avisos_aberto() ||
      ilha_modal_aberto() || registro_aberto() || registro_envio_aberto() ||
      estatvivo_aberto() || juntosui_aberta() || addonguia_aberto() ||
      glem_cartao_aberto() || celb_aberto() || resolver_aberto()))
    player_bloquear_pausa_quadro();
  APP_TEMPO("faixas-e-folha");
  NV_PASSO("app: player_atualizar");
  player_atualizar(dt, agora);
  canallista_passo(dt, agora);
  NV_PASSO("app: depois do player");
#ifdef NV_TPK
  tpkborda_quadro();   // premult do GLView com o player aberto (tpkborda.c)
#endif
  // A barra por cima da pagina: o trailer do fundo fica mudo enquanto ela
  // esta aberta (detail_sob_menu). O pedido de barra da pagina e lido em
  // app_evento, no mesmo evento da ESQUERDA, e abre por cima dela.
  detail_sob_menu(detail_aberto() && menu_aberto());
  APP_TEMPO("player");
  NV_PASSO("app: detail/menu");
  detail_atualizar(dt, agora);
  APP_TEMPO("detalhe");
  if (!detail_aberto() && !desc_titulo_buscando()) trilhas_voltar_do_titulo();
  voltarAoPainel();
  menu_atualizar(dt, agora);
  NV_PASSO("app: depois do detail/menu");
  // PÓS-REPRODUÇÃO. O proximo episodio reabre a busca de fonte com o id novo;
  // o titulo relacionado sai do player e abre o detalhe, que e onde o dono
  // escolhe se quer mesmo assistir.
  { int t = 0, e = 0;
    if (aguardandoFonte != 2 && posplay_pediu_episodio(&t, &e) && player_aberto()) {
      int titulo = player_indice();
      if (!travaui_abrir_espera(titulo, t, e) && !episodioNaSala(titulo, t, e))
        abrirProximoEpisodio(t,e,1);
    }
  }
  { long id; const char *no, *fo;   // "Abrir perfil completo", de Neste episodio
    if (player_pediu_pessoa(&id, &no, &fo)) {
      SpotPedido sp; memset(&sp, 0, sizeof sp);
      sp.indice = player_indice(); sp.tmdb = id; snprintf(sp.nome, sizeof sp.nome, "%s", no); snprintf(sp.arte, sizeof sp.arte, "%s", fo);
      player_encerrar(); abrirPessoa(&sp);
    } }
  { int i = posplay_pediu_titulo();
    if (i >= 0) {
      const CatItem *ci = cat_item(i);
      HomeItem it;
      player_encerrar();
      memset(&it, 0, sizeof it);
      it.indice = i;
      it.rect = (GfxRect){ NV_TELA_W * 0.5f - 124.0f, NV_TELA_H * 0.5f - 186.0f,
                           248.0f, 372.0f };
      it.arte   = ci ? (ci->poster[0] ? ci->poster : ci->backdrop) : NULL;
      it.titulo = ci ? ci->titulo : NULL;
      it.genero = ci ? ci->genero : NULL;
      it.meta   = ci ? ci->meta : NULL;
      // Mesma resolucao de "tmdb:<n>" do funil, sem o descarte da sessao
      // retida (o pos-reproducao nunca fez) nem a exigencia de arte.
      abrirTitulo(&it, 0, 0);
    } }

  vertudo_foco_fora(relogioFoco.ativo || menu_aberto() || ilha_modal_aberto() || senseui_aberto() || central_aberta() || spainel_aberto());
  vertudo_atualizar(dt, agora);
  // O guia publica o fio de carga e bombeia o EPG mesmo fechado — barato, e e
  // o que deixa o zap por CH+/- responder na segunda tecla em vez de na
  // vigesima. Com o player num canal, epg_passo alimenta o banner "agora".
  if (passoVez(PASSO_GUIA)) guia_atualizar(dt, agora);
  if (player_aberto()) epg_passo();
  ctx_atualizar(dt, agora);
  { int reprodIdx = -1;
    if (ctx_pediu_reproduzir(&reprodIdx) && reprodIdx >= 0 && abrirPorIndice(reprodIdx))
      detail_pedir_reproduzir();
  }
#ifdef NV_DESKTOP_UI
  { int action,index=ctx_desktop_pedido(&action);
    if(index>=0 && abrirPorIndice(index)) {
      if(action==1) detail_pedir_reproduzir();
      if(action==2) acaoDetArmar(DETAIL_BARRA_TRAILER);
    }
  }
#endif
  // Titulo escolhido na grade: abre o detalhe, como se tivesse vindo da home.
  { int idx = vertudo_pediu_abrir();
    if (idx >= 0) {
      const CatItem *ci = cat_item(idx);
      // A grade nao tem retangulo de origem para a transicao crescer a partir
      // dele: o card fica na tela que esta saindo. Entra centrado, do tamanho
      // de um cartaz — o detalhe cobre a tela em seguida de qualquer forma.
      HomeItem it;
      memset(&it, 0, sizeof it);
      it.indice = idx;
      it.rect = (GfxRect){ NV_TELA_W * 0.5f - 124.0f, NV_TELA_H * 0.5f - 186.0f,
                           248.0f, 372.0f };
      it.arte   = ci ? (ci->poster[0] ? ci->poster : ci->backdrop) : NULL;
      it.titulo = ci ? ci->titulo : NULL;
      it.genero = ci ? ci->genero : NULL;
      it.meta   = ci ? ci->meta : NULL;
      abrirTitulo(&it, 0, 1);
    } }
  // Botao "Reproduzir" do painel lateral de "Ver tudo" (Fluxo 06, B8): abre o
  // titulo e dispara o fluxo real de reproducao/fontes sem afetar Detalhe.
  { int idx = vertudo_pediu_reproduzir();
    if (idx >= 0 && abrirPorIndice(idx))
      detail_pedir_reproduzir();
  }
  // Pagina da colecao: o botao Trailer do card e as saidas dos avisos.
  { int idx = vertudo_pediu_trailer();
    if (idx >= 0 && abrirPorIndice(idx)) acaoDetArmar(DETAIL_BARRA_TRAILER); }
  if (vertudo_pediu_addons()) { colecaoSairPara(); addonsui_abrir(); trocarTela(TELA_ADDONS); }
  { int servico = vertudo_pediu_ajustes();
    if (servico) { colecaoSairPara(); ajustes_abrir_no_servico(servico); abrirTelaFilha(TELA_AJUSTES); menu_definir_destino(MENU_AJUSTES); } }
  srvsetup_atualizar(agora);
  if (tela == TELA_BIBLIOTECA) srvsetup_ligar_biblioteca();
  APP_TEMPO("menu-e-pos-play");
  switch (tela) {
    case TELA_EXPLORAR:   explorar_atualizar(dt, agora);   break;
    case TELA_BUSCA:      busca_atualizar(dt, agora);      break;
    case TELA_BIBLIOTECA: biblioteca_atualizar(dt, agora); break;
    case TELA_AGENDA:     agendaui_atualizar(dt, agora);   break;
    case TELA_ESPORTES:   if (!player_aberto()) esportesui_atualizar(dt, agora); break;
    case TELA_PERFIL:     break;
    case TELA_DIARIO:     diarioui_atualizar(dt, agora);   break;
    case TELA_AJUSTES:    ajustes_atualizar(dt, agora);    break;
    case TELA_DIAGNOSTICO: diagnostico_atualizar(dt, agora); break;
    case TELA_LIVETV_DIAG: livetvdiag_atualizar(dt, agora); break;
    default:              home_sob_menu(!detail_aberto() && tela == TELA_HOME && menu_aberto() && !ajustes_menu_topo());
                          home_painel_aberto(spainel_aberto() || senseui_aberto() || spot_aberto() ? 2 : menu_aberto());
                          NV_PASSO("app: home_atualizar");
                          home_atualizar(dt, agora);       break;
  }
  APP_TEMPO("tela");
  // TRAILER NO DESTAQUE: so com a home na frente de tudo. A lista e a mesma
  // ordem de app_evento — o que come tecla antes da home tambem esta na
  // frente dela na tela.
  if (passoVez(PASSO_TRAILER)) {
    const char *porque = homeTrailerBloqueio();
    home_trailer_topo_motivo(porque);
    home_trailer_passo(porque == NULL, dt, agora); }
  trailer_atualizar(agora);
  // A Caca anda em toda tela: o aviso de conquista sai sem player (depois
  // dos creditos, na volta a Home), nunca durante o filme.
  caca_dono_passo();
  if (passoVez(PASSO_CACA)) caca_passo(agora, !player_aberto());
  homekit_passo();
  { char hkMsg[200]; if (homekit_consumir_aviso(hkMsg, sizeof hkMsg)) glem_aviso_curto(hkMsg); }
  if (tela == TELA_CACA) cacaui_atualizar(dt, agora);
  spainel_atualizar(dt, agora);
  recomenda_atualizar(dt, agora);
  recenviar_atualizar(dt, agora);
  travaui_atualizar(dt, agora);
  grupoui_atualizar(dt, agora);
  pessoas_atualizar(dt, agora);
  sintro_atualizar(dt, agora);
  novidades_atualizar(dt, agora);
  novidades11_atualizar(dt, agora);
  novidades12_atualizar(dt, agora);
  novidades13_atualizar(dt, agora);
  novidades131_atualizar(dt, agora);
  novidades132_atualizar(dt, agora);
  novidades133_atualizar(dt, agora);
  novidades134_atualizar(dt, agora);
  novidades139_atualizar(dt, agora);
  novidades1312_atualizar(dt, agora);
  novidades142_atualizar(dt, agora);
  novidades148_atualizar(dt, agora);
  novidades170_atualizar(dt, agora);
  novidades180_atualizar(dt, agora);
  novidades20_atualizar(dt, agora);
  comecar_atualizar(dt, agora);
  celebracaoNoPlayer();
  int coberta = celebracaoCoberta();
  celebracaoNoDestino(coberta);
  conquistas_aviso_suspender(coberta);
  conquistas_atualizar(dt, agora);
  // O pedido de tour sai de ok() (tecla ou ponteiro): conferir aqui cobre os
  // dois caminhos sem duplicar — comecar_pedido consome.
  if (comecar_pedido() == COMECAR_PEDIU_TOUR) novidades20_abrir(loginNovo);
  novidades201_atualizar(dt, agora);
  novidades202_atualizar(dt, agora);
  if (passoVez(PASSO_AVISOS)) resolver_atualizar(dt, agora);
  novcartao_atualizar(dt, agora);
#ifndef NV_DESKTOP_UI
  dicascontrole_home_livre(app_home_recebe_teclas() && !spainel_ilha_estado(NULL, 0), dt);
#endif
  dicascontrole_atualizar(dt, agora);
  salaui_verificar_destino(tela == TELA_ADDONS ? SALAUI_FONTES :
                           tela == TELA_DIAGNOSTICO ? SALAUI_REDE : 0);
  salaui_atualizar(dt);
  telemetria_atualizar(dt, agora);
  recintro_atualizar(dt, agora);
  atualizacao_atualizar(dt, agora);
  agendaviso_atualizar(dt, agora);
  if (passoVez(PASSO_AVISOS)) avisos_atualizar(dt, agora);
  // Lembretes de programa: so com alguem dentro do app (nao no login nem na
  // escolha de perfil), uma conferencia por segundo no maximo.
  if (sessao_logada() && tela != TELA_LOGIN && tela != TELA_ESCOLHA_PERFIL) {
    char lid[80], lnome[120], lbase[NV_ADDON_URL_MAX];
    CatItem it;
    { static Uint32 sportsRemindersAt;
      if(!sportsRemindersAt || agora-sportsRemindersAt>=1000u){sportsRemindersAt=agora?agora:1;esportes_abrir_sessao();esportes_pedir_favoritos(0);esportes_passo();esportes_seguir_lembretes();}
    }
    glem_canal_do_jogo(espcasar_canal);
    espcasar_passo(time(NULL));
    { int adiar = appLembreteAdiado();
      glem_passo(adiar ? -1.0f : (dt < 0.0f ? 0.0f : dt), agora);
      dvr_definir_arquivo(guia_canal_arquivo_url); dvr_definir_ocupado(dvrContaEmUso);
      dvr_passo(); dvrregra_passo(agora);
      // "Assistir" no cartao: o canal em tela cheia, de onde a pessoa estiver.
      if (!adiar && aguardandoFonte != 2 &&
          glem_pediu_assistir(lid, sizeof lid, lnome, sizeof lnome, lbase, sizeof lbase)) {
        int r = canalGuardado(lid, lnome, lbase, &it);
        if (r < 0) { /* canalEsperaPasso abre quando a lista chegar */ }
        else if (r && appLiveTvPermitida() && g5ui_check_channel(&it)) {
          if (player_mini_ativo()) player_fechar_mini();
          tocarCanal(&it);
        } else {
          glem_aviso_curto(i18n("Indisponível agora"));
        }
      } }
  }
  pipintro_atualizar(dt, agora);
  if(tela==TELA_SOCIAL) amigoperfil_atualizar(dt, agora);
  if(tela==TELA_ADDONS) addonsui_atualizar(dt, agora);
  if(tela==TELA_PLUGINS) pluginsui_atualizar(dt, agora);
  APP_TEMPO("trailer-e-paineis");
}
#undef APP_TEMPO

// V-19 pela rota real (VM13): com o player na frente o Guia nao e desenhado,
// e a Folha Fontes do VOD precisa do contexto do titulo por tras dela — o
// mesmo fundo que o Guia compoe quando esta na tela. Sem o brilho do OSD.
static void desenharFundoFolhaVod(void) {
  float osd = gfx_osd_mult, hdr = gfx_hdr_ui;
  if (!stream_folha_vod_ativa() || !player_visivel() || guia_overlay_aberta() ||
      player_janela_animando(NULL, NULL, NULL, NULL)) return;
  gfx_osd_mult = gfx_hdr_ui = 1.0f;
  g5ui_fontes_vod_fundo();
  gfx_osd_mult = osd; gfx_hdr_ui = hdr;
}

// O corpo do desenho de TELA. Saiu de app_desenhar para uma funcao propria por
// um motivo unico: os `return` daqui (login, escolha de perfil, estado vazio da
// home) impediam qualquer coisa de ser desenhada DEPOIS deles, e o painel de
// log tem de aparecer tambem nessas telas — que sao exatamente onde o app ja
// travou uma vez.
// CAMADAS DO PONTEIRO (ponteiro.h): cada folha ou modal que tem o teclado
// descarta, antes de se desenhar, os alvos de quem ficou por baixo — o
// ponteiro so pode focar o que as setas focariam. A pergunta e a mesma que o
// roteador de app_evento faz ("esta aberta?"), so que na ordem do desenho.
#ifdef NV_TOUCH_UI
#define CAMADA_SE(aberta) do { if (aberta) { \
  ponteiro_camada(); \
  if (layout_modo_mobile()) ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, NULL, 0, 0); \
} } while (0)
#else
#define CAMADA_SE(aberta) do { if (aberta) ponteiro_camada(); } while (0)
#endif
static void desenharCtxDoPainel(Uint32 agora) {
  CAMADA_SE(ctx_aberto()
#ifdef NV_TOUCH_UI
            && !(telefoneui_ativo() && ctx_inline_painel_ativo())
#endif
  );
  ctx_desenhar(agora);
}

static void desenharCena(Uint32 agora) {
  pn_fora = ilha_relogio_focado() || senseui_aberto() || central_aberta();
  // "Ver tudo" cobre a tela de tras por completo (fundo opaco), entao a home
  // nao precisa ser desenhada por baixo — a mesma conta do detail_cobre_tela.
  if (!detail_cobre_tela() && !vertudo_cobre_tela()) {
#ifdef NV_TOUCH_UI
    sidebarToqueRegistrar(0);
#endif
    switch (tela) {
      case TELA_EXPLORAR:   explorar_desenhar(agora);   break;
      case TELA_GUIA:       guia_desenhar(agora);       break;
      case TELA_BUSCA:      busca_desenhar(agora);      break;
      case TELA_BIBLIOTECA: biblioteca_desenhar(agora); break;
      case TELA_AGENDA:     agendaui_desenhar(agora);   break;
      case TELA_ESPORTES:   esportesui_desenhar(agora); break;
      case TELA_PERFIL:     perfil_desenhar(agora);     break;
      case TELA_DIARIO:
        diarioui_desenhar(agora);
        break;
      case TELA_SOCIAL:     amigoperfil_desenhar(agora);     break;
      case TELA_CACA:       cacaui_desenhar(agora);     break;
      case TELA_ADDONS:     addonsui_desenhar(agora);   break;
      case TELA_PLUGINS:    pluginsui_desenhar(agora);  break;
      case TELA_AJUSTES:    ajustes_desenhar(agora);    break;
      case TELA_DIAGNOSTICO: diagnostico_desenhar(agora); break;
      case TELA_LIVETV_DIAG: livetvdiag_desenhar(agora); break;
      default:              home_desenhar(agora);       break;
    }
  }
}

// A TROCA DE TELA E UMA FUSAO SO, igual para todas (docs/ui-direto/MOVIMENTO.md):
// a cena que sai e pintada uma vez num alvo proprio e se apaga por cima da nova,
// que ja nasce inteira por baixo. Menu, ilha e avisos ficam de fora e seguem com o
// movimento deles. Trocar de novo no meio congela o que esta na tela NAQUELE
// quadro (as duas cenas misturadas), entao inverter nunca salta.
#define TROCA_MS          ((float)NV_MOTION_SETTINGS_SCENE_MS)
#define TROCA_REDUZIDA_MS ((float)NV_MOTION_FADE_REDUCED_MS)
static struct { GfxMini m; float t; unsigned quadro; int ativa, inteira, viva; } troca;

static void trocaSoltar(void) {
  gfx_mini_liberar(&troca.m);
  troca.ativa = troca.inteira = 0;
}
static int trocaAtiva(void) { return troca.ativa; }
static void trocaPintar(void) {
  float falta = 1.0f - troca.t;
  gfx_mini_desenhar(&troca.m, (GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f, falta * falta);
}
static void trocaCongelarCom(int tudo) {
  GfxMini novo = {0};
  float esc = gfx_px_por_unidade(), grupo = gfx_opacidade_grupo;
  Uint32 agora = SDL_GetTicks();
  const int sala = juntosui_cobre_tela();   // o lobby esconde ate o player que carrega por baixo
  if (!troca.viva || troca.inteira || (player_visivel() && !sala) || gfx_mini_ativo() || gfx_snap_ativo()) return;
  // Os Ajustes assam as proprias miniaturas ao desenhar, e uma miniatura dentro da
  // outra encerra a de fora: a primeira passada, na tela que sera refeita, as apronta.
  if (tela == TELA_AJUSTES && !sala) desenharCena(agora);
  if (!gfx_mini_alvo(&novo, (int)(NV_TELA_W * esc + 0.5f), (int)(NV_TELA_H * esc + 0.5f))) return;
  gfx_mini_comecar(&novo, 0.0f, 0.0f, esc);
  gfx_opacidade_grupo = 1.0f;
  gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B, 1.0f);
  if (tela == TELA_LOGIN) login_desenhar(agora);
  else if (tela == TELA_ESCOLHA_PERFIL) perfilsel_desenhar(agora);
  else if (sala) juntosui_desenhar(agora);
  else {
    desenharCena(agora);
    if (srvsetup_aberto()) srvsetup_desenhar(agora);
    if (!detail_cobre_tela()) vertudo_desenhar(agora);
    detail_desenhar(agora);
    if (tudo && menu_visivel() && sidebar_permitida()) menu_desenhar(agora);
    if (tudo) ilha_desenhar(agora);
  }
  if (!gfx_mini_ativo()) {   // a cena encerrou o alvo: sem copia boa, sem fusao
    gfx_opacidade_grupo = grupo;
    gfx_mini_liberar(&novo);
    trocaSoltar();
    return;
  }
  if (troca.ativa) trocaPintar();
  gfx_mini_terminar();
  gfx_opacidade_grupo = grupo;
  trocaSoltar();
  troca.m = novo;
  troca.t = 0.0f;
  troca.ativa = troca.inteira = 1;
}
static void trocaCongelar(void) { trocaCongelarCom(0); }
void app_cena_congelar(void) { trocaCongelar(); }
// Para o login e a escolha de perfil, que nao desenham menu nem ilha: os dois saem
// junto com a cena, em vez de sumirem num quadro.
static void trocaCongelarTudo(void) { trocaCongelarCom(1); }
// Por cima da cena nova. O primeiro quadro mostra so a copia (trocaSoCopia): pintar
// a cena velha, a nova e a copia no mesmo quadro daria um tranco na hora da tecla.
static void trocaDesenhar(void) {
  troca.viva = 1;
  if (!troca.ativa) return;
  if (player_visivel()) { trocaSoltar(); return; }
  if (!troca.inteira && troca.quadro != anim_quadro_id) {
    float dt = anim_dt_quadro > 0.034f ? 0.034f : anim_dt_quadro;
    troca.t += dt * 1000.0f / (anim_politica_reduzida ? TROCA_REDUZIDA_MS : TROCA_MS);
    if (dt <= 0.0f || troca.t >= 1.0f) { trocaSoltar(); return; }
  }
  troca.quadro = anim_quadro_id;
  trocaPintar();
}
static int trocaSoCopia(void) {
  if (!troca.inteira || player_visivel()) return 0;
  trocaDesenhar();
  troca.inteira = 0;
  return 1;
}

// TUDO QUE FICA ATRAS DO PAINEL DE SALVOS: a tela, "Ver tudo", o cartaz com
// menu, o detalhe e o menu lateral. Funcao propria para spainel_fundo poder
// pinta-la direto ou uma vez so, dentro do FBO do fundo parado.
static void desenharAtrasDoPainel(void *ctx) {
  Uint32 agora = *(const Uint32 *)ctx;
  if (!trocaSoCopia()) {
  desenharCena(agora);
  if (srvsetup_aberto()) { ponteiro_camada(); srvsetup_desenhar(agora); }
  CAMADA_SE(vertudo_aberta());
#ifdef NV_TOUCH_UI
  if (!detail_cobre_tela()) sidebarToqueRegistrar(2);
#endif
  if (!detail_cobre_tela()) vertudo_desenhar(agora);
  // Com o painel de Salvos na tela o menu do cartaz e desenhado DEPOIS dele
  // (desenharTelas): e o painel que o abre, e por baixo ele ficaria sob o veu.
  if (!spainel_visivel() && !detail_aberto() && !ctx_cobre_ilha()) {
    CAMADA_SE(ctx_aberto());
    ctx_desenhar(agora);
  }
  CAMADA_SE(detail_aberto());
#ifdef NV_TOUCH_UI
  sidebarToqueRegistrar(1);
#endif
  detail_desenhar(agora);
  // Aberto de dentro da pagina do titulo, o menu vai POR CIMA dela.
  if (!spainel_visivel() && detail_aberto() && ctx_aberto()) {
    CAMADA_SE(1);
    ctx_desenhar(agora);
  }
  trocaDesenhar();
  }
  // A rail NAO existe na tela de detalhe do app web: ela e full-bleed e a
  // coluna de conteudo comeca em x=72, ou seja, DENTRO do que a rail ocuparia.
  // Com a rail por cima, o logo, o botao "Reproduzir" e a linha de duracao
  // ficavam cortados pela faixa preta de 144px — foi o primeiro defeito que
  // apareceu na captura do aparelho depois do port.
  // A rail some com o detalhe aberto (o web nao a tem nessa tela) e some
  // tambem quando `collapseSidebar` esta ligado, que e o estado do perfil do
  // dono. Recolhida ela nao ocupa largura nenhuma: o conteudo passa a comecar
  // em 104, e quem devolve esse x e ajustes_conteudo_x().
  // A guarda de `collapseSidebar` NAO entra aqui. Ela ja existe DENTRO do
  // menu_desenhar, e la ela pula so a RAIL FIXA — que e o correto: recolhida,
  // a barra nao ocupa largura, mas continua abrindo como CAMADA ao ganhar
  // foco, exatamente como o web faz.
  //
  // Com a guarda tambem neste ponto, o menu_desenhar nunca era chamado no
  // perfil do dono (collapseSidebar ligado): o menu abria, engolia as teclas
  // e nao desenhava nada. Ficava sem menu e sem caminho para os Ajustes — foi
  // o defeito relatado como "nao ta mostrando o menu e nao tem os ajustes".
  // Guarda repetida em dois lugares para a mesma regra: no de dentro ela
  // significa "nao pinte a faixa", no de fora significava "nao exista".
  // Com a pagina do titulo aberta, so a barra aberta POR CIMA dela
  // (menu_sobre), ate recolher; a rail fixa nao aparece na pagina.
  if (menu_visivel() && sidebar_permitida() && (layout_desktop_ativo() || !detail_aberto() || menu_sobre())) {
    // Layout Dinamica: a pilula da barra fica no canto das telas do menu, no
    // lugar do titulo delas (que nao e desenhado: menu_pilula_titulo). Na
    // home some com a pagina rolada. Telas fora do menu (Addons, Social,
    // diagnosticos) tem titulo proprio nesse canto: la ela some na hora, e a
    // barra abre pelo ESQUERDA na borda e pela faixa do ponteiro.
    float pilula = vertudo_aberta() || detail_aberto() ? -1.0f   // "Ver tudo"/colecao/pagina tem cabecalho proprio
                 : tela == TELA_HOME ? home_topo_fracao()
                 : ajustes_menu_topo() ? -1.0f   // #461: a barra no topo fechada so mora na home
                 : (tela == TELA_EXPLORAR && explorar_resultados_ativos()) ? -1.0f   // F-04: a barra do Sense mora nesse canto
                 : (tela == TELA_EXPLORAR && paraagora_ativo()) ? -1.0f   // a marca Explorar mora nesse canto
                 : (tela == TELA_EXPLORAR || tela == TELA_BUSCA ||
                    (tela == TELA_BIBLIOTECA && !layout_tv_ativo()) || tela == TELA_AGENDA ||   // a Biblioteca da TV tem pilula propria
                    tela == TELA_AJUSTES) ? 1.0f : -1.0f;   // F07-01: o Perfil tem titulo proprio nesse canto
#ifdef NV_IOS
    // Telefone em pe: a barra vertical do sistema ja diz a tela e leva as abas
    // (mocks ios-02/08/11 sem pilula); a gaveta abre pelo gesto da borda.
    if (layout_modo_mobile() && NV_TELA_H > NV_TELA_W) pilula = -1.0f;
#endif
    menu_pilula_mostrar(pilula);
    CAMADA_SE(menu_aberto() && !layout_desktop_ativo());
    if (!ctx_aberto()) menu_desktop_busca_desenhar();
    menu_desenhar(agora);
  }
  // Palco: o holofote escurece a home e a barra, nunca um menu ou a pagina.
  if (tela == TELA_HOME && !detail_aberto() && !vertudo_aberta() && !ctx_aberto() && !menu_aberto())
    home_holofote_desenhar(agora);
  if (!spainel_visivel() && !detail_aberto() && ctx_cobre_ilha()) {
    CAMADA_SE(ctx_aberto());
    ctx_desenhar(agora);
  }
  if (tela == TELA_HOME && home_cobre_ilha()) {
    CAMADA_SE(home_sair_modal_aberto());
    home_sair_modal_desenhar(agora);
  }
}


static void desenharTelas(Uint32 agora) {
  if (tela == TELA_LOGIN) {
    if (!trocaSoCopia()) { login_desenhar(agora); trocaDesenhar(); }
    return;
  }
  if (tela == TELA_ESCOLHA_PERFIL) {
    if (trocaSoCopia()) return;
    p8HomeVista = 0.0f;
    perfilsel_desenhar(agora);
    if (!perfilsel_preparando() && perfilsel_em_transicao_home() &&
        perfis_sessao_geracao() == perfilSessaoAplicada) {
      float homeVis = p8HomeVista = perfilsel_opacidade_home();
      if (homeVis > 0.002f) {
        // Com a arte da previa subindo por tras, a Home surge parada: dois
        // movimentos juntos leriam como tremor.
        float solta = perfilsel_leva_arte() ? 0.0f : 1.0f - homeVis;
        gfx_transformar(NV_TELA_W * 0.5f, NV_TELA_H * 0.5f, 1.0f + 0.045f * solta, 0.0f, 22.0f * solta);
        if (gfx_grupo_comecar(&p8HomeGrupo, (GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, homeVis)) {
          home_desenhar(agora);
          gfx_grupo_terminar(&p8HomeGrupo, homeVis);
        } else {
          float opAnt = gfx_opacidade_grupo;
          gfx_opacidade_grupo = opAnt * homeVis;
          home_desenhar(agora);
          gfx_opacidade_grupo = opAnt;
        }
        gfx_sem_transformar();
      }
    } else if (p8HomeGrupo.m.fbo || p8HomeGrupo.m.tex) {
      gfx_mini_liberar(&p8HomeGrupo.m);
    }
    trocaDesenhar();
    return;
  }
  if (p8HomeGrupo.m.fbo || p8HomeGrupo.m.tex) gfx_mini_liberar(&p8HomeGrupo.m);

  // A HOME PODE FICAR PRONTA DEPOIS DO ARRANQUE, e ate agora ninguem reparava.
  //
  // homePronta saia de home_iniciar() e nunca mais era reavaliada. Num pacote
  // COM arte prebaked ela nasce 1 e o defeito nao existe — que e o caso de todo
  // pacote que este projeto ja montou. Num pacote SEM arte (o distribuivel, e o
  // do alvo Tizen, onde o .wgt e read-only) ela nasce 0, o catalogo chega pelo
  // sync segundos depois, home_atualizar monta as fileiras — e o app segue
  // desenhando "Preparando seu catalogo..." para sempre, com 32 fileiras
  // prontas atras. MEDIDO no navegador: "[home] 32 fileiras vindas do catalogo"
  // no log, estado vazio na tela.
  if (!homePronta && home_tem_fileiras()) {
    homePronta = 1;
    printf("[app] catalogo chegou depois do arranque: home liberada\n");
    fflush(stdout);
  }

  // Estado vazio de verdade, em vez de uma tela preta que parece travamento.
  if (!homePronta && tela == TELA_HOME && !player_aberto() && !detail_aberto()) {
#ifdef NV_TOUCH_UI
    sidebarToqueRegistrar(0);
#endif
    GfxRect fundo = { 0, 0, NV_TELA_W, NV_TELA_H };
    TxtLinha t, sb;
    gfx_cor(fundo, 0.0f, NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B, 1.0f);
    // A ABERTURA com a marca do icone escolhido (apoiadores); com o Original,
    // a tela de sempre, so com o texto.
    logoapp_marca((GfxRect){ (NV_TELA_W - 160.0f) * 0.5f, 260.0f, 160.0f, 160.0f }, 1.0f);
    t = txt_linha(TXT_TITULO2, "Preparando seu catálogo…", 255, 255, 255, 255);
    txt_desenhar(t, (NV_TELA_W - t.w) * 0.5f, 460.0f);
    sb = txt_linha(TXT_BODY,
                   sync_estado() == SYNC_RODANDO
                     ? "Buscando seus addons e o que você estava assistindo."
                     : "Se isto não sair daqui, confira seus addons na conta.",
                   160, 162, 170, 255);
    txt_desenhar(sb, (NV_TELA_W - sb.w) * 0.5f, 546.0f);
    trocaDesenhar();
    if (menu_visivel() && sidebar_permitida()) menu_desenhar(agora);
    return;
  }

  // O player cobre tudo; desenhar o que esta atras dele e trabalho jogado fora
  // — a mesma conta que ja valia para o cartao de detalhe esticado.
  // ...exceto enquanto o video do preview do guia CRESCE para a tela cheia: ai
  // o guia continua em volta do furo que anda (player_desenhar). E nos 120 ms da
  // abertura com movimento reduzido, que cruza direto da pagina (M10a).
  if (!juntosui_cobre_tela() && (!player_visivel() || player_janela_animando(NULL, NULL, NULL, NULL) ||
                                  player_abertura_cruzando())) {
    // O FUNDO PARADO DO PAINEL DE SALVOS: com o painel inteiro na tela, tudo
    // que fica atras dele e pintado UMA vez num FBO, e os quadros seguintes
    // desenham so a copia, o veu na mesma passada e o painel. Ver spainel_fundo em
    // salvospainel.c para a medida da C9 que motivou isto.
    //
    // SO NA HOME e so sem outra camada no meio: menu, cartaz com menu, "Ver
    // tudo" e detalhe mudam por baixo do painel ou pedem o proprio desenho. A
    // copia e refeita quando o catalogo troca (fileiras novas por baixo) e cai
    // assim que o painel comeca a fechar.
    { int podeParar = tela == TELA_HOME && !detail_aberto() && !vertudo_aberta() &&
                      (!ctx_aberto() || ctx_do_painel()) && !menu_aberto() &&
                      !player_mini_ativo() && !gfx_snap_ativo() &&
                      !spot_aberto() && !registro_aberto();
      spainel_fundo(podeParar, cat_revisao(), desenharAtrasDoPainel, &agora); }
    // Depois do menu: as duas camadas de "Salvos" escurecem a tela inteira e
    // tem de ficar por cima de tudo que a home desenhou, inclusive da rail.
    CAMADA_SE(spainel_aberto());
    if (spainel_visivel()) {
      spainel_desenhar(agora);
      desenharCtxDoPainel(agora);
    }
  }
  // BRILHO DA INTERFACE DO PLAYER (esmaecer.h): tudo daqui ate a ilha do player
  // multiplica a cor pelo fator (a legenda se isenta em player.c).
  if (player_visivel()) gfx_osd_mult = player_osd_brilho();
  // UI EM HDR (esmaecer.h): branco a 80% e veus mais densos com o video em
  // HDR/DV, legenda e tela do DV inclusive. Volta a 1 depois da tela do DV.
  if (player_visivel()) gfx_hdr_ui = player_ui_hdr();
  { int foraDoPlayer = ajustes_player_foco;
  ajustes_player_foco = layout_tv_ativo() ? 1 + ajustes_foco_estilo() : 0;
  CAMADA_SE(player_visivel());
  if (!juntosui_cobre_tela()) player_desenhar(agora);
  if ((player_visivel() && !guia_overlay_aberta()) || canallista_atalhos_aberto()) canallista_desenhar(agora);
  mnDesenhar(agora);
  // O overlay do guia vai POR CIMA do player — o video continua atras do fundo
  // a 94%, que e o que diz "a TV nao parou" enquanto se troca de canal.
  if (guia_overlay_aberta() || (guia_overlay_saindo() && player_visivel())) { ponteiro_camada(); guia_desenhar(agora); }
  CAMADA_SE(episodios_aberto());
  episodios_desenhar();
  // Watch Together lobby stays UNDER the shared Sources sheet while it opens
  // and closes (the island draws later); otherwise it draws near the end.
  if (!registro_aberto() && stream_folha_anim() > .005f) {
    float osd = gfx_osd_mult, hdr = gfx_hdr_ui;
    gfx_osd_mult = gfx_hdr_ui = 1.0f;
    juntosui_desenhar(agora);
    gfx_osd_mult = osd; gfx_hdr_ui = hdr;
  }
  CAMADA_SE(stream_folha_aberta());
  desenharFundoFolhaVod();
  stream_folha_desenhar(agora);
  CAMADA_SE(faixas_aberta());
  faixas_desenhar(agora);
  // A ILHA DO RELOGIO DENTRO DO PLAYER (plrilha.h), por cima de todas as
  // camadas dele: a pilula da hora, os avisos e o que nasce dela (Audio,
  // Legendas, estilo, carregando, erro) — e a folha de Fontes, que cresce
  // dela (streams.c) e por isso nao a esconde mais.
  if (player_aberto()) {
    estatvivo_desenhar(agora);
#ifdef NV_TOUCH_UI
    if (telefoneui_ativo()) { CAMADA_SE(central_aberta()); }
#endif
    central_desenhar(agora);
    if (!registro_aberto() && addonguia_aberto()) { ponteiro_camada(); addonguia_desenhar(); }
    playinfo_ilha(agora);
    if (!registro_aberto()) recenviar_ilha();
    if (conquistas_aviso_aberto() && !celebracaoCoberta())
      plrilha_ceder_relogio();
    juntosui_veu_falas();
    plrilha_desenhar(agora);
    playinfo_draw(agora);
    if (episodios_aberto() && sinopse_aberta()) sinopse_desenhar();
  }
  gfx_osd_mult = 1.0f;
  // A TELA DO DOLBY VISION EM MKV (dvtela.h) por cima de TUDO do player, ilha
  // inclusive: ela cobre a troca do HDR10 pelo caminho do DV e esvai sobre o
  // filme. Sem o brilho do OSD (e tela, nao controle).
  if (player_aberto()) dvtela_desenhar(agora);
  gfx_hdr_ui = 1.0f;
  ajustes_player_foco = foraDoPlayer; }
}

// ONDE O RELOGIO DA ILHA CABE (ilha.h). Em toda tela de menu (Home, Explorar,
// Guia, Busca, Biblioteca, Perfil, Social, Add-ons, Agenda), no carrossel
// ampliado ("Ver tudo") e na pagina do titulo — pedido do dono (03/10): antes
// so a Home mostrava. Ele fica sempre na DIREITA. Nunca com uma camada de tela cheia na frente
// (explicadores, cartoes de
// atualizacao/crash/lembrete, menu de contexto, folhas de fontes/episodios/
// faixas): a pilula ficaria boiando sobre o veu de outra coisa. Os AVISOS da
// ilha nao passam por aqui — eles aparecem em qualquer tela fora do player.
static int spotVeuPronto;   // o veu do Spotlight ja esta na copia congelada
static int relogioInterrompido(void) {
  if (companionui_busca_folha() ||
      farolvozui_ativo() || farolconsentui_visivel() || farolenvioui_ativo()) return 1;
  return sintro_aberto() || novidades_aberto() || novidades11_aberto() || novidades12_aberto() ||
      novidades13_aberto() || novidades131_aberto() || novidades132_aberto() ||
      novidades133_aberto() || novidades134_aberto() || novidades139_aberto() ||
      novidades1312_aberto() || novidades142_aberto() || novidades148_aberto() ||
      novidades170_aberto() || novidades180_aberto() || novidades20_aberto() || novidades201_aberto() || novidades202_aberto() || novcartao_aberto() || resolver_aberto() || telemetria_aberto() || recintro_aberto() ||
      atualizacao_aberta() || agendaviso_aberto() || avisos_cartao_aberto() ||
      glem_cartao_aberto() || recenviar_aberto() ||
      recomenda_aberta() || pipintro_aberto() || diagnostico_intro_aberto();
}

static int relogioCamadaAberta(void) {
  return salaui_aberta() || relogioInterrompido() || pessoas_aberto() ||
         travaui_aberta() || travaui_transicao_ativa() ||
         companionui_aberta() || grupoui_aberta();
}

// S-01 a S-38. A página da TV tem relógio com avatar, mas continua dona
// do controle. A Pergunta T-04 usa a própria Ilha durante o movimento.
static int relogioSocial(void) {
  if (!layout_tv_ativo() || travaui_cobre_ilha()) return 0;
  int pagina = salaui_aberta() ? salaui_mostra_relogio() :
               companionui_aberta() ? companionui_mostra_relogio() :
               grupoui_aberta() || pessoas_aberto() || juntosui_codigo_tela() ||
               spainel_mostra_relogio() || travaui_aberta() ||
               (!detail_aberto() && !spainel_visivel() &&
                (tela == TELA_SOCIAL || (tela == TELA_PERFIL && perfil_travas_abertas())));
  if (!pagina || relogioInterrompido() || ctx_aberto() || teclado_aberto() ||
      avisos_aberto() || central_aberta() || senseui_aberto() ||
      registro_envio_aberto() || farolgostoui_aberto() || juntosui_cobre_ilha() ||
      spot_aberto() || celb_aberto() || stream_folha_aberta() ||
      faixas_aberta() || episodios_aberto() || novidades20_visivel()) return 0;
  return 1;
}
// FPS scenes need the Home to own the D-pad, not merely be underneath a modal.
int app_home_recebe_teclas(void) {
  return app_na_home() && !relogioCamadaAberta() && !sensecard_aberta() && !sensepag_aberta() &&
      !ctx_aberto() && !menu_aberto() && !spainel_aberto() && !vertudo_aberta() &&
      !central_aberta() && !senseui_aberto() && !ilha_modal_aberto() && !celb_aberto() && !spot_aberto() &&
      !registro_aberto() && !registro_envio_aberto() && !estatvivo_aberto() &&
      !avisos_aberto() && !teclado_aberto() && !texto_sistema_aberto() &&
      !faixas_aberta() && !episodios_aberto() && !stream_folha_aberta() &&
      !guia_overlay_aberta();
}

// Biblioteca da TV: os menus dela apagam o relogio com o veu, nao o escondem.
static int relogioSobVeu(void) {
  return layout_tv_ativo() && tela == TELA_BIBLIOTECA && !detail_aberto() && !vertudo_aberta() && ctx_sob_relogio();
}
// O guia desenha a propria hora no lugar da pilula. A da ilha fica por baixo, ja na
// medida, em vez de murchar e nascer de novo ao lado dela; um aviso a descobre.
static int relogioSobGuia(void) {
  static int sob;
  float x, y, w, h;
  if (tela != TELA_GUIA || !layout_tv_ativo() || !ajustes_relogio_ligado() || ilha_ocupada()) return sob = 0;
  return sob = sob || trocaAtiva() || !ilha_rect(&x, &y, &w, &h);
}
static int relogioCabe(void) {
  if (layout_desktop_ativo()) return 0;
#ifdef NV_IOS
  // TELEFONE EM PE: o iOS ja mostra a hora (e o Wi-Fi) no alto da barra do
  // sistema; a pilula do relogio era a mesma hora uma segunda vez.
  if (layout_modo_mobile() && NV_TELA_H > NV_TELA_W) return 0;
#endif
  // AJUSTES NO GLASS UI (mockup de 03/10): o relogio fica no canto, em cima da
  // ilha de categorias — a tela nao tem mais titulo ali. Com folha, vinculo ou
  // teclado por cima ele some, como na home com um cartao na frente.
  if (tela == TELA_AJUSTES) return !menu_aberto() && ajustes_relogio_cabe();
  // BARRA DA APPLE TV ABERTA: o cabecalho do painel ja tem relogio; a ilha no
  // canto mostrava a mesma hora duas vezes (captura da TCL, 11:29 + 11:29).
  if (!menu_relogio_cabe()) return 0;
  // CARROSSEL DE TITULOS DA APPLE TV (cartao de vizinhos, sem expandir): sem
  // relogio (dono, 04/10), menos no Cinema B, em que a pilula mora no canto do
  // cartao (CB-23) e acompanha a janela ate a pagina (CB-24).
  if (detail_aberto() && detail_relogio_oculto()) return 0;
  if (tela == TELA_DIARIO && diarioui_cobre_ilha()) return 0;
  if (tela == TELA_HOME) { if (!homePronta) return 0; }
  else if (tela != TELA_EXPLORAR && tela != TELA_BUSCA &&
           tela != TELA_BIBLIOTECA && tela != TELA_PERFIL && tela != TELA_DIARIO && tela != TELA_SOCIAL &&
           tela != TELA_ADDONS && tela != TELA_PLUGINS && tela != TELA_AGENDA && tela != TELA_ESPORTES) return 0;
  // O MENU ABERTO NAO ESCONDE MAIS O RELOGIO (Glass UI, mockup "ilha" tela 1):
  // a ilha do menu nasce logo abaixo da do relogio, na mesma margem
  // (ilha_posicionar), e as duas formam a coluna da esquerda.
  if ((ctx_aberto() && !relogioSobVeu()) || spainel_visivel() || stream_folha_aberta() || faixas_aberta() || episodios_aberto()) return 0;
  if (relogioCamadaAberta() || (tela == TELA_PLUGINS && teclado_aberto())) return 0;   // a folha do teclado ja tem a hora
  if (sintro_aberto() || novidades_aberto() || novidades11_aberto() || novidades12_aberto() ||
      novidades13_aberto() || novidades131_aberto() || novidades132_aberto() ||
      novidades133_aberto() || novidades134_aberto() || novidades139_aberto() ||
      novidades1312_aberto() || novidades142_aberto() || novidades148_aberto() ||
      novidades170_aberto() || novidades180_aberto() || novidades20_aberto() || novidades201_aberto() || telemetria_aberto() || recintro_aberto() ||
      atualizacao_aberta() || agendaviso_aberto() || avisos_cartao_aberto() ||
      glem_cartao_aberto() || recenviar_aberto() || travaui_aberta() || pessoas_aberto() ||
      recomenda_aberta() || pipintro_aberto() || diagnostico_intro_aberto() ||
      grupoui_aberta())
    return 0;
  return 1;
}

#ifdef NV_TOUCH_UI
static int playerToquePermitido(void) {
  if (!app_central_pode() || menu_aberto() || spainel_aberto() ||
      central_aberta() || ilha_modal_aberto() || celb_aberto() || ctx_aberto() ||
      recenviar_aberto() || pessoas_aberto() || stream_folha_aberta() ||
      faixas_aberta() || episodios_aberto() || guia_overlay_aberta() || avisos_aberto() ||
      relogioCamadaAberta()) return 0;
  if (tela == TELA_DIAGNOSTICO && diagnostico_apresentacao_aberta()) return 0;
  if (tela == TELA_AJUSTES && !ajustes_relogio_cabe()) return 0;
  if (tela == TELA_AGENDA && agendaui_menu_aberto()) return 0;
  return 1;
}
static int miniToquePermitido(void) {
  if (player_aberto() || !playerToquePermitido()) return 0;
  if (telefoneui_ativo() && tela == TELA_AJUSTES && ajustes_edicao_ativa()) return 0;
  // In the Guide its own preview and modal controls own the video rectangle.
  return tela != TELA_GUIA;
}
#endif

// Com o veu na tela, do menu ou dos paineis da propria Biblioteca, o relogio nao
// recebe o ponteiro: o clique nele e do fundo da camada da frente.
static int relogioSemClique(void) {
  return relogioSobVeu() || (layout_tv_ativo() && tela == TELA_BIBLIOTECA && !detail_aberto() && !vertudo_aberta() &&
                             biblioteca_veu() > 0.0f);
}
void app_desenhar(Uint32 agora) {
  int ilhaSocial = 0, ilhaSobreSpot = 0;
  txt_brilho(ajustes_texto_brilho_k(ajustes_texto_brilho()));
  if (calibra_aberta() && !registro_aberto() && !player_aberto()) {
    gfx_sem_recorte(); ponteiro_camada(); calibra_desenhar();
    return;
  }
  // O estilo do foco vale no app inteiro, na TV (unificado em ajustes_foco_estilo).
  gfx_foco_area_limpar();
  ajustes_player_foco = layout_tv_ativo() ? 1 + ajustes_foco_estilo() : 0;
  if (aioui_opaco() && !registro_aberto() && !player_aberto()) {
    // Opaque dashboard: avoid rendering Settings, title and sources underneath.
    gfx_sem_recorte(); ponteiro_camada(); aioui_desenhar(agora); celb_desenhar(); pecatv_desenhar();
    return;
  }
  // O COMECAR da 2.1 e tela inteira e opaco, como o guia da 2.0.
  if (comecar_aberto() && !registro_aberto() && !player_aberto()) {
    gfx_sem_recorte();
    gfx_cor((GfxRect){0, 0, NV_TELA_W, NV_TELA_H}, 0,
            NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B, 1.0f);
    ponteiro_camada();
    comecar_desenhar(agora);
    celb_desenhar();        // "digitar pelo celular" dos destinos do passo 2
    registro_desenhar();    // o aviso legal da primeira conta de TV
    return;
  }
  relogioFocoValidar();
  // O CARTAO DA 2.0.1 cobre quase a tela inteira: o app por baixo nao e
  // pintado (uma camada de tela cheia a menos na Mali). O esmaecer de saida
  // vem pelo caminho de baixo, por cima do app que ja voltou.
  if (novidades201_aberto() && !registro_aberto() && !player_aberto()) {
    gfx_sem_recorte();
    gfx_cor((GfxRect){0, 0, NV_TELA_W, NV_TELA_H}, 0,
            NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B, 1.0f);
    ponteiro_camada();
    novidades201_desenhar(agora);
    return;
  }
  if (novidades202_aberto() && !registro_aberto() && !player_aberto()) {
    gfx_sem_recorte();
    gfx_cor((GfxRect){0, 0, NV_TELA_W, NV_TELA_H}, 0,
            NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B, 1.0f);
    ponteiro_camada();
    novidades202_desenhar(agora);
    return;
  }
  if (resolver_aberto() && novidades180_aberto() && !registro_aberto() && !player_aberto()) {
    gfx_sem_recorte();
    gfx_cor((GfxRect){0, 0, NV_TELA_W, NV_TELA_H}, 0,
            NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B, 1.0f);
    ponteiro_camada();
    resolver_desenhar(agora);
    return;
  }
  if (novcartao_cobre() && !registro_aberto() && !player_aberto()) {
    gfx_sem_recorte();
    gfx_cor((GfxRect){0, 0, NV_TELA_W, NV_TELA_H}, 0,
            NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B, 1.0f);
    ponteiro_camada();
    novcartao_desenhar(agora);
    return;
  }
  // The highlights modal owns input and covers almost the whole screen.
  // Do not rasterize Home text or punch trailer holes through its backdrop.
  if (novidades180_aberto() && !registro_aberto() && !player_aberto()) {
    gfx_sem_recorte();
    gfx_cor((GfxRect){0, 0, NV_TELA_W, NV_TELA_H}, 0,
            NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B, 1.0f);
    ponteiro_camada();
    novidades180_desenhar(agora);
    return;
  }
  // COM O PAINEL DE LOG ABERTO A INTERFACE NAO E PINTADA.
  //
  // O painel e um cartao de tela quase cheia e opaco (alpha 0.94): pintar a
  // home por baixo dele seria uma SEGUNDA camada de tela cheia, e gfx.c ja
  // mediu que duas dessas derrubam a Mali-G71 da TV para ~40fps. Nada se perde
  // visualmente — nao ha nada visivel por baixo — e o que aparece na moldura de
  // 56px e a cor de limpeza do quadro, que o main.c ja pintou.
  //
  // As animacoes nao param por isso: elas avancam em app_atualizar, que
  // continua rodando. O video tambem continua tocando; o que ele perde e o furo
  // de alpha que o revela, entao o plano de video fica coberto enquanto o
  // painel esta em pe — que e o comportamento desejado para quem parou o app
  // para LER o log.
  // COM O SPOTLIGHT ASSENTADO O FUNDO CONGELA, como o do painel de Salvos
  // (spainel_fundo): a tela de tras e o veu sao pintados UMA vez no FBO do
  // snapshot e os quadros seguintes so copiam — uma camada de tela cheia a
  // menos por quadro (o veu) e a tela de tras inteira a menos. A copia e
  // refeita quando o catalogo muda e em 0,4 / 1,5 / 4 s, para a arte que
  // ainda chegava aparecer. Nada de congelar com video no ar (o PiP pinta o
  // furo) nem com o painel de Salvos, que usa o mesmo FBO.
  // O SENSE por cima da tela segue a mesma regra, sem o veu na copia (o dele anima):
  // a Home inteira era redesenhada em todo quadro atras de um veu de 85%.
  { static int pronto, refeitas, regCongelado;
#ifdef NV_TOUCH_UI
    static float fundoW, fundoH;
    static unsigned fundoGeracao;
    if (fundoW != NV_TELA_W || fundoH != NV_TELA_H || fundoGeracao != gfx_snap_geracao()) {
      pronto = refeitas = regCongelado = 0;
      fundoW = NV_TELA_W; fundoH = NV_TELA_H;
    }
#endif
    static unsigned revPronta;
    static Uint32 desde;
    static const Uint32 REFAZ[] = { 400, 1500, 4000 };
    static int origem;
    // Fora do Guia e com o trailer calado: o furo do video nao vai para a textura.
    int sense = senseui_aberto() && !spot_aberto() && tela != TELA_LOGIN && tela != TELA_GUIA &&
                tela != TELA_ESCOLHA_PERFIL && !player_visivel() && !trailer_tocando();
    // O CARD DO SENSE virando: a Home atras dele fica parada na copia, desfocada.
    const int card = (sensecard_aberta() || sensepag_aberta()) && tela == TELA_HOME && !detail_aberto() && !spot_aberto() && !senseui_aberto() && !player_visivel() && !trailer_tocando();
    if (card) sense = 1;
    int de = card ? 999 : sense ? 1 + tela * 2 + detail_aberto() : 0;
    int parar = !registro_aberto() && (spot_cheio() || sense) && gfx_snap_ok() &&
                !player_mini_ativo() && !player_aberto() && !spainel_visivel();
    spotVeuPronto = 0;
    if (!parar || de != origem) { pronto = 0; refeitas = 0; }
    else if (revPronta != cat_revisao()) pronto = 0;
    else if (pronto && refeitas < 3 && SDL_GetTicks() - desde >= REFAZ[refeitas] + (card && !refeitas ? 600u : 0u)) {   // nunca no meio do giro
      pronto = 0; refeitas++;
    }
    origem = de;
    // A Home parada na copia continua a vista: sem isto a copia refeita aos 4 s e
    // o fechar liam a ausencia como volta de outra tela, e as fileiras sumiam
    // um quadro para entrar de novo em cascata.
    if ((parar ? pronto : regCongelado) && tela == TELA_HOME && !detail_aberto()) home_fileiras_vistas(agora);
    if (parar && pronto) { if (!card) gfx_snap_desenhar(); spotVeuPronto = !sense; }
    else if (parar) {
      gfx_snap_comecar();
      gfx_sem_recorte();
      glClearColor(NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B, 1.0f);
      glClear(GL_COLOR_BUFFER_BIT);
      desenharTelas(agora);
      if (!sense) spot_veu();
      gfx_sem_recorte();
      gfx_snap_terminar();
      if (!card) gfx_snap_desenhar();
      if (!refeitas) desde = SDL_GetTicks();
      pronto = 1; revPronta = cat_revisao();
      spotVeuPronto = !sense;
    } else if (registro_aberto()) {
      // O PAINEL DE REGISTRO E VIDRO (03/10): a tela de tras e pintada UMA vez
      // no FBO do snapshot ao abrir e os quadros seguintes so copiam. Com o
      // video no ar (o furo do plano de video nao vai para a textura) ou sem
      // FBO, fica a cor de limpeza, como antes.
      if (!regCongelado && gfx_snap_ok() && !player_aberto() && !player_mini_ativo()) {
        gfx_snap_comecar();
        gfx_sem_recorte();
        glClearColor(NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        desenharTelas(agora);
        gfx_sem_recorte();
        gfx_snap_terminar();
        regCongelado = 1;
      }
      if (regCongelado) gfx_snap_desenhar();
    } else desenharTelas(agora);
    if (!registro_aberto()) regCongelado = 0;
    if (sensecard_aberta()) {
      if (tela != TELA_HOME || detail_aberto()) sensecard_fechar();
      else if (!registro_aberto()) { gfx_sem_recorte(); sensecard_desenhar(parar && pronto); }
    }
    // As paginas do Sense cobrem tudo; entrando ou saindo, a Home parada aparece por tras.
    if (sensepag_aberta()) {
      if (tela != TELA_HOME || detail_aberto()) sensepag_fechar();
      else if (!registro_aberto()) { if (parar && pronto) gfx_snap_fundo(30.0f, 0.0f, 0.0f, 0, 0, 0); gfx_sem_recorte(); sensepag_desenhar(); }
    }
#ifdef NV_TOUCH_UI
    fundoGeracao = gfx_snap_geracao();
#endif
  }
  // O explicador fica ACIMA de qualquer tela (menos do painel de log, que e
  // ferramenta de diagnostico): ele e a primeira coisa que a pessoa ve depois
  // desta atualizacao, e nada pode aparecer por cima dele.
#ifdef NV_TOUCH_UI
  player_mini_toque_guarda(miniToquePermitido);
  player_toque_modal_guarda(playerToquePermitido);
#endif
  player_mini_desenhar(agora);
  rewatchui_desenhar();
  farolcompara_desenhar(agora);
  CAMADA_SE(farolgostoui_aberto());
  farolgostoui_desenhar(agora);
  CAMADA_SE(sintro_aberto());
  if (!registro_aberto()) sintro_desenhar(agora);
  CAMADA_SE(novidades_aberto());
  if (!registro_aberto()) novidades_desenhar(agora);
  CAMADA_SE(novidades11_aberto());
  if (!registro_aberto()) novidades11_desenhar(agora);
  CAMADA_SE(novidades12_aberto());
  if (!registro_aberto()) novidades12_desenhar(agora);
  CAMADA_SE(novidades13_aberto());
  if (!registro_aberto()) novidades13_desenhar(agora);
  CAMADA_SE(novidades131_aberto());
  if (!registro_aberto()) novidades131_desenhar(agora);
  CAMADA_SE(novidades132_aberto());
  if (!registro_aberto()) novidades132_desenhar(agora);
  CAMADA_SE(novidades133_aberto());
  if (!registro_aberto()) novidades133_desenhar(agora);
  CAMADA_SE(novidades134_aberto());
  if (!registro_aberto()) novidades134_desenhar(agora);
  CAMADA_SE(novidades139_aberto());
  if (!registro_aberto()) novidades139_desenhar(agora);
  CAMADA_SE(novidades1312_aberto());
  if (!registro_aberto()) novidades1312_desenhar(agora);
  CAMADA_SE(novidades142_aberto());
  if (!registro_aberto()) novidades142_desenhar(agora);
  CAMADA_SE(novidades148_aberto());
  if (!registro_aberto()) novidades148_desenhar(agora);
  CAMADA_SE(novidades170_aberto());
  if (!registro_aberto()) novidades170_desenhar(agora);
  CAMADA_SE(novidades180_aberto());
  if (!registro_aberto()) novidades180_desenhar(agora);
  // Guia da 2.0 (V01-C1 + morph P5 + saida): desenha sobre a Home viva.
  if (!registro_aberto() && !player_aberto() && novidades20_visivel()) {
    gfx_sem_recorte();
    novidades20_desenhar(agora);
  }
  if (!registro_aberto() && comecar_visivel()) comecar_desenhar(agora);   // so o esmaecer de saida
  if (!registro_aberto()) novidades201_desenhar(agora);   // so o esmaecer de saida
  if (!registro_aberto()) novidades202_desenhar(agora);
  // O diagnostico recebe os eventos antes do Guia. Componha na mesma ordem
  // visual, sobre a origem viva, inclusive enquanto o Guia termina a entrada.
  if (!registro_aberto()) {
    if (resolver_aberto()) {
      gfx_sem_recorte();
      ponteiro_camada();
    }
    resolver_desenhar(agora);
  }
  if (!registro_aberto() && !player_aberto()) { CAMADA_SE(addonguia_aberto()); addonguia_desenhar(); }
  if (!registro_aberto()) novcartao_desenhar(agora);      // so o esmaecer de saida
  CAMADA_SE(telemetria_aberto());
  if (!registro_aberto()) telemetria_desenhar(agora);
  CAMADA_SE(recintro_aberto());
  if (!registro_aberto()) recintro_desenhar(agora);
  CAMADA_SE(atualizacao_aberta());
  if (!registro_aberto()) atualizacao_desenhar(agora);
  CAMADA_SE(agendaviso_aberto());
  if (!registro_aberto()) agendaviso_desenhar(agora);
  // A central so aparece com a pessoa DENTRO do app: no login e na escolha de
  // perfil nao ha para quem avisar, e o relogio do toast so comeca a contar
  // no primeiro quadro em que ele pode ser visto (ver avisos.c).
  // (perfilsel_concluido NAO serve de guarda: "Voltar: continuar como X" sai
  // da escolha com `sair`, nunca com `concluido`, e a central ficaria muda.)
  if (!registro_aberto() && !player_aberto() && sessao_logada() &&
      tela != TELA_LOGIN && tela != TELA_ESCOLHA_PERFIL)
    avisos_desenhar(agora);
  // A ILHA DO RELOGIO (ilha.h): mesmas guardas da central — com a pessoa
  // dentro do app. Com o player aberto quem fala e a ilha DO PLAYER
  // (plrilha.h, desenhada em desenharTelas): a mesma pilula, no mesmo canto,
  // com a hora e o "termina as" do titulo. No Guia ela vai para o topo direito
  // (o titulo do guia ocupa o esquerdo).
#ifndef HOME_CARGA_AVISO_MAX_MS
#define HOME_CARGA_AVISO_MAX_MS 20000u
#endif
  static int homeCarregando;
  static Uint32 homeConcluida;
  // O VOO DO PLAYER ATE A PILULA NAO DIVIDE A ILHA COM A CARGA DA HOME
  // (ilha_voo_silencio, tests/ilha_voo_cw.sh): calada enquanto voa e logo
  // depois do pouso; a carga que continuar no ar aparece em seguida.
  static IlhaVooSilencio vooSilencio;
  int vooCalado = ilha_voo_silencio(&vooSilencio, ilha_minimizando(), agora);
  if (tela == TELA_HOME && !detail_aberto() && vooCalado) {
    // Sem "Home carregada" atrasado depois do pouso por uma carga que acabou
    // durante o voo: a que ainda estiver no ar volta a contar no quadro seguinte.
    homeCarregando = 0; homeConcluida = 0;
    ilha_atividade_detalhes(NULL, NULL);
  }
  else if (tela == TELA_HOME && !detail_aberto()) {
    DescHomeCarga load; desc_home_carga(&load);
    // TETO DO AVISO: um catalogo que nunca responde (ou voltas que recomecam)
    // mantem `buscando` ligado e a pilula ficava em "Carregando fileiras…" com
    // a Home ja pronta. Passado o teto o aviso se encerra e a ilha volta ao relogio.
    if (load.ativo && load.ms > HOME_CARGA_AVISO_MAX_MS) load.ativo = 0;
    if (load.ativo) { homeCarregando = 1; homeConcluida = 0; }
    else if (homeCarregando) { homeCarregando = 0; homeConcluida = agora; }
    int concluida = homeConcluida && agora - homeConcluida < 1000u;
    if (load.ativo || concluida || ilha_modal_aberto()) {
      const char *stage = !load.ativo ? i18n("Home carregada") :
        load.fase == 2 ? i18n("Carregando fileiras…") : i18n("Sincronizando a Home…");
      IlhaAtvCarga carga = { NULL, load.ms, load.addonsProntos, load.addonsTotal, load.fileiras, load.falhas, load.ativo };
      ilha_atividade_detalhes(i18n("Carregamento da Home"), stage);
      ilha_atividade_carga(&carga);
      // O " · Detalhes" quem poe e a ilha (a pilula se expande no OK).
      if (load.ativo) ilha_atividade(i18n("Carregando fileiras…"), -1.0f);
      else if (concluida) ilha_atividade(i18n("Home carregada"), -1.0f);
    } else ilha_atividade_detalhes(NULL, NULL);
  } else ilha_atividade_detalhes(NULL, NULL);
  if (guia_atualizando_lista()) ilha_atividade(i18n("Atualizando a lista de canais…"), -1.0f);
  if (!registro_aberto() && !player_aberto() && (sessao_logada()
#if defined(NV_DESKTOP_UI) || defined(NV_LINUX_DESKTOP) || defined(NV_DESKTOP_RELEASE)
      || uiPreview
#endif
      ) && tela != TELA_LOGIN && tela != TELA_ESCOLHA_PERFIL) {
    ilhaSocial = relogioSocial();
    const int sobGuia = relogioSobGuia();
    ilha_relogio_visivel((ilhaSocial || sobGuia || relogioCabe() || spainel_da_ilha() || spainel_ilha_estado(NULL, 0)) && ajustes_relogio_ligado());
    int perfilTv = layout_tv_ativo() && !detail_aberto() &&
                   (tela == TELA_PERFIL || tela == TELA_DIARIO ||
                    (tela == TELA_EXPLORAR && paraagora_ativo()));   // EI-15: hora com avatar
    // Biblioteca (e Ver tudo) e Agenda: a pilula na linha do cabecalho delas.
    int cabecalhoTv = ilhaSocial || !layout_tv_ativo() || detail_aberto() ? 0 :
                      (vertudo_aberta() ? vertudo_cabecalho_b8() : tela == TELA_BIBLIOTECA) ? ILHA_POS_BIBLIOTECA :
                      tela == TELA_AGENDA && !vertudo_aberta() ? ILHA_POS_AGENDA : 0;
    ilha_posicionar(ilhaSocial || perfilTv ? ILHA_POS_PERFIL : cabecalhoTv ? cabecalhoTv : tela == TELA_AJUSTES ? 3 :
                    (layout_tv_ativo() ? detail_aberto() : detail_tem_servidores()) ? 2 : 1);
    detail_relogio_ancorar();
    // O painel de Salvos que nasceu da pilula recolhe para ela (o retangulo
    // do quadro anterior) e, enquanto esta na tela, a cobre.
    { float ix = 0, iy = 0, iw = 0, ih = 0;
      int ok = (ajustes_relogio_ligado() || spainel_ilha_estado(NULL, 0)) && ilha_rect(&ix, &iy, &iw, &ih);
      spainel_recolher_para(ok, ix, iy, iw, ih); }
    // O CARTAO DA ATUALIZACAO e a pilula crescida (atualizacao.c): enquanto
    // ele esta na tela, ela fica por baixo, medindo, sem se desenhar.
    // Quem nasce da pilula a desenha: a da ilha sai seca e volta seca. Sob uma
    // camada que so passa por cima, ela apaga e acende no lugar.
    float revelaIlha = spainel_ilha_revelar();
    int some = sobGuia || (spainel_visivel() && revelaIlha <= 0.0f) || atualizacao_cobre_ilha() || novidades20_visivel() ||
               (detail_aberto() && detail_cobre_ilha()) || home_cobre_ilha() || g5ui_cobre_ilha() ||
               ctx_cobre_ilha() || juntosui_cobre_ilha() || travaui_cobre_ilha();
    int funde = salaui_aberta() || companionui_busca_folha() || farolvozui_ativo() || farolconsentui_visivel() ||
                farolenvioui_ativo() || farolgostoui_aberto() || (tela == TELA_DIARIO && diarioui_cobre_ilha()) ||
                (layout_tv_ativo() && ((ctx_aberto() && !relogioSobVeu()) || teclado_aberto() || avisos_aberto() ||
                                       (tela == TELA_AGENDA && agendaui_menu_aberto())));
    ilha_coberta(ilhaSocial ? 0 : some ? 1 : funde ? ILHA_FUNDE : 0);
#ifdef NV_TOUCH_UI
    if (layout_modo_mobile()) CAMADA_SE(central_aberta() || ilha_modal_aberto());
#endif
    // Sob o veu do Spotlight o aviso sairia apagado: enquanto ele fala, a ilha vem por cima.
    ilhaSobreSpot = !ilhaSocial && layout_tv_ativo() && spot_visivel() && (ilha_tem(DIGITARCEL_AVISO) || ilha_modal_visivel());
    if (!ilhaSocial && !ilhaSobreSpot) {
      float opIlha = gfx_opacidade_grupo;
      if (layout_tv_ativo() && tela == TELA_BIBLIOTECA && !detail_aberto() && !vertudo_aberta())
        gfx_opacidade_grupo *= (1.0f - biblioteca_veu()) * (1.0f - ctx_veu());
      if (revelaIlha > 0.0f) gfx_opacidade_grupo *= revelaIlha;
      ilha_relogio_clicavel(!relogioSemClique());
      ilha_desenhar(agora);
      gfx_opacidade_grupo = opIlha;
    }
  }
  // As Conquistas: tela inteira (ou o esmaecer de saida) e, por baixo de tudo
  // que e aviso, o aviso depois dos creditos, que nao e camada do ponteiro.
  if (!registro_aberto()) {
    CAMADA_SE(conquistas_aberto() && conquistasEmPrimeiroPlano());
    if (conquistasEmPrimeiroPlano()) conquistas_desenhar(agora);
    CAMADA_SE(trilhas_aberta());
    trilhas_desenhar(agora);
    if (!celebracaoCoberta()) conquistas_aviso_desenhar();
  }
  // O cartao do lembrete fica acima do player e da tela: e um aviso com hora.
  CAMADA_SE(!appLembreteAdiado() && glem_cartao_aberto());
  if (!registro_aberto() && sessao_logada() && tela != TELA_LOGIN &&
      tela != TELA_ESCOLHA_PERFIL && !appLembreteAdiado())
    glem_desenhar(agora);
  CAMADA_SE(recenviar_aberto());
  if (!registro_aberto()) recenviar_desenhar(agora);
  CAMADA_SE(travaui_aberta() || travaui_transicao_ativa());
  if (!registro_aberto()) travaui_desenhar(agora);
  CAMADA_SE(pessoas_aberto());
  if (!registro_aberto()) pessoas_desenhar(agora);
  CAMADA_SE(recomenda_aberta());
  if (!registro_aberto()) recomenda_desenhar(agora);
  CAMADA_SE(pipintro_aberto());
  if (!registro_aberto()) pipintro_desenhar(agora);
  if (!registro_aberto()) {
#ifdef NV_TOUCH_UI
    if (layout_modo_mobile()) CAMADA_SE(spot_aberto());
#endif
    spot_desenhar(agora, spotVeuPronto);
    if (ilhaSobreSpot) ilha_desenhar(agora);
  }
  if (!registro_aberto()) {
#ifdef NV_TOUCH_UI
    if (layout_modo_mobile()) CAMADA_SE(celb_aberto());
#endif
    if (aioui_aberto()) { ponteiro_camada(); aioui_desenhar(agora); }
    celb_desenhar();
    pecatv_desenhar();
  }
  CAMADA_SE(diagnostico_intro_aberto());
  if (!registro_aberto()) diagnostico_intro_desenhar(agora);
  // O MEDIDOR DE DESEMPENHO (Ajustes > Desempenho desta TV) nao e mais camada
  // propria: e conteudo da ilha do relogio (ilha.c, plrilha.c; desempenho.h).
  // Watch Together: rostos e reacoes no player, folha e cartao da sala.
  if (!registro_aberto() && stream_folha_anim() <= .005f) juntosui_desenhar(agora);
  if (!registro_aberto()) {
    CAMADA_SE(grupoui_aberta());
    grupoui_desenhar(agora);
  }
  if (!registro_aberto()) {
    if (tela != TELA_PERFIL || !perfil_celulares_abertos()) {
      CAMADA_SE(companionui_aberta());
      companionui_desenhar(agora);
    }
    if (companionui_folha_fechando()) companionui_desenhar_folha_saida();
  }
  // Uma única passagem da Ilha, acima da página social de tela inteira.
  if (ilhaSocial && !salaui_aberta()) ilha_desenhar(agora);
  CAMADA_SE(registro_aberto());
  registro_desenhar();
  // A ilha do relogio fica acima do painel de registro, no canto de sempre.
  if (registro_aberto() && (sessao_logada() || sessao_convidado())) {
    ilha_relogio_visivel(ajustes_relogio_ligado());
    ilha_posicionar(1);
#ifdef NV_TOUCH_UI
    if (layout_modo_mobile()) CAMADA_SE(central_aberta() || ilha_modal_aberto());
#endif
    ilha_desenhar(agora);
  }
  if (senseui_aberto()) {
    float osd = gfx_osd_mult, hdr = gfx_hdr_ui;
    gfx_osd_mult = gfx_hdr_ui = 1.0f;
    CAMADA_SE(senseui_aberto());
    senseui_revelar_dock(spainel_revelar_sense());
    senseui_desenhar(agora);
    gfx_osd_mult = osd; gfx_hdr_ui = hdr;
  }
  // AS DICAS DO CONTROLE por ultimo, por cima de tudo: a dica abre o
  // componente DE VERDADE pelo caminho normal (spainel, Spotlight, Central
  // e o menu do cartaz ja foram desenhados acima) e esta camada so soma o
  // controle animado, a legenda e os pontinhos. O app continua desenhado
  // por baixo — sem FBO nem desfoque proprio (TV fraca).
  if (dicascontrole_visivel()) {
    CAMADA_SE(dicascontrole_ocupado());
    dicascontrole_desenhar(agora);
  }
  salaui_desenhar();
  if (ilhaSocial && salaui_aberta()) ilha_desenhar(agora);
}

int app_quer_sair(void) { return sair; }
int app_zap_ativo(void) {
  if (tela == TELA_GUIA) return 1;
  // Minha noite (minhanoite.h) e canal na ordem de zapping, com video de VOD.
  if (player_aberto() && player_minha_noite()) return 1;
  if (player_aberto() && !player_eh_canal() && audioext_tocando()) return 1;
  return (tela == TELA_PLAYER || player_mini_ativo()) && player_id_canal()[0];
}
int app_central_pode(void) {
  if (central_aberta() || senseui_aberto()) return 1;   // o CH+ que fecha passa pelo mesmo caminho
  return tela != TELA_LOGIN && tela != TELA_ESCOLHA_PERFIL && mnAppPronto() &&
         !registro_aberto() && !spot_aberto() &&
         !teclado_aberto() && !diagnostico_intro_aberto() && !novidades20_aberto() &&
         !novidades201_aberto() && !novidades202_aberto() && !novcartao_aberto() &&
         !resolver_aberto() && !comecar_aberto() && !conquistas_aberto() && !trilhas_aberta() &&
         !dicascontrole_ocupado() && !companionui_aberta() && !grupoui_aberta() &&
         (!calibra_aberta() || player_aberto());   // sob o video ela nem aparece
}

void app_encerrar(void) {
  avatar_studio_liberar_previas();
  if (atomic_load(&celTarefa) != 0) celTarefaColher(0);
  conquistas_aviso_fechar();
  player_som_platina_encerrar();
  esportes_cancelar();
  avisos_encerrar();   // saida limpa: apaga a marca de sessao viva
  diario_gravar_agora();
  farolsinal_sair();     // modelo, estado e fichas do Farol vao para o disco
  farolcompor_encerrar();
  farolescolha_rede_encerrar();
  senseacao_encerrar();
  senseui_encerrar();
  preparoInvalidar();
  proximopreparo_encerrar();
  if (fioFonteVivo) {
    // O encerramento acontece depois do laco de desenho: aqui podemos
    // aguardar o transporte para fechar player/AVPlay e os demais modulos em
    // ordem segura. Se ainda estiver RUNNING, invalida a resposta antes do
    // join; o worker so escreve seu proprio slot. A espera pode durar
    // ST_PRAZO_S quando a rede nao responde, e e uma limitacao de teardown,
    // nao um join bloqueante no fio de desenho durante a UI.
    if (atomic_load_explicit(&fonteJob.estado, memory_order_acquire) == FJOB_RUNNING) {
      novaGeracaoFonte();
      limparFontePendente();
    }
    pthread_join(fioFonte, NULL);
    fioFonteVivo = 0;
    fontefalha_sessao_liberar(fonteJob.falha); fonteJob.falha = NULL;
    addons_consulta_liberar(fonteJob.consulta); fonteJob.consulta = NULL;
    atomic_store_explicit(&fonteJob.estado, FJOB_IDLE, memory_order_release);
  }
  aguardandoFonte = 0;
  senseCancelarConserto();
  limparFonteVOD();
  player_inicio_saida(PS_APP);
  player_encerrar();
  edremoto_encerrar();
  proxyts_timeshift_encerrar();
  perdifio_encerrar();   // "O que eu perdi?": cancela o POST ao Gemini e junta o fio
  simkl_scrobble_drenar(3000);   // stop sem resposta fica em disco para retry
  legsync_destruir();   // F05: join dos fios do AutoSync, depois do player
  grupo_encerrar();
  companion_encerrar();
  discord_encerrar();   // a atividade some na hora, sem esperar o Discord notar a queda
  video_encerrar();    // solta o nome LS2 antes do processo sumir (deploy mata sem aviso)
  ajustes_encerrar();
  diagnostico_encerrar();
  livetvdiag_encerrar();
  biblioteca_encerrar();
  explorar_encerrar();
  perfil_encerrar();
  diarioui_fechar();
  busca_encerrar();
  home_encerrar();
  avatar_store_liberar();
  p8_veu_liberar();
  gfx_mini_liberar(&p8HomeGrupo.m);
  trocaSoltar();
}
