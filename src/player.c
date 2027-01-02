// Fluxo 11, estudo 08. Em filmes e séries na TV, osdRevela() seleciona a
// barra com tempos nas pontas e os atalhos em player_osd_revela.inc.
// As notas de layout a seguir descrevem o transporte clássico.
//
// Tela de reproducao, no formato do NOSSO APP WEB.
//
// A referencia mudou: esta variante legacy segue o player do app web (o bloco
// #playerUiRoot em css/components.css), nao o do app da Apple TV que o
// prototipo nuvio-native desenha. O que veio de la e a MECANICA — mola de
// foco, auto-esconder, furo do pipeline — porque essa parte nao e questao de
// estilo. O arranjo e as medidas sao do web, anotadas uma a uma abaixo.
//
// Diferencas concretas em relacao ao que estava aqui: os botoes ficam a
// ESQUERDA e nao centralizados; o tempo e UM rotulo "decorrido / total" na
// ponta direita e nao dois com restante negativo; o subtitulo fica ABAIXO do
// titulo; a barra tem 6px e nao 8, sem marcador na cabeca; as tres pilulas
// informativas ("Informacoes", "Em Foco", "Continue Assistindo") sairam, que
// sao mobiliario do app da Apple e nao existem no nosso.
//
// Sao tres comportamentos observados no aparelho, e cada um deles muda o
// desenho inteiro:
//
//   1. Enquanto toca, a tela e SO o quadro. Zero interface. Nenhuma barra
//      residual, nenhum relogio de canto — o que aparece por cima da imagem
//      quando ninguem pediu e ruido.
//   2. Qualquer direcao no D-pad SOBE os controles pela base. Eles nao piscam
//      para dentro: entram com mola, deslizando de baixo, junto com o veu.
//   3. Parado alguns segundos, eles somem sozinhos — mas nao enquanto o video
//      esta pausado. Pausado sem controles o usuario fica olhando um quadro
//      congelado sem saber o que houve.
#include "resolverregra.h"
#include "mediaurl.h"
#include "horafmt.h"
#include "player.h"
#include "guialembrete.h"
#include "app.h"
#include "addonevent.h"
#include "addonguia.h"
#include "juntos.h"
#include "juntos_regras.h"
#include "juntosui.h"
// Fixtures do player podem omitir o Watch Together; sem weak aqui o endereco forte
// vira aviso em -Werror.
extern __attribute__((weak)) void juntosui_desenhar_relogio(float rightEdge, float y, float a);
#include "nv_ticks.h"
#include "conquistasdados.h"
#include "legfontes.h"
#include "memlog.h"
#include "ramoverlay.h"
#include "dvtela.h"
#include "abrecine.h"
#include "travaui.h"
#include "trava.h"
#include "travarede.h"
#if (defined(__GNUC__) || defined(__clang__)) && !defined(_WIN32)
__attribute__((weak)) void juntosui_abrir_convidar_player(void) {}
#ifndef NV_JUNTOSUI_ILHA_RESUMO_WEAK
#define NV_JUNTOSUI_ILHA_RESUMO_WEAK
__attribute__((weak)) int juntosui_ilha_resumo(JuntosIlhaResumo *out) {
  if (out) memset(out, 0, sizeof *out);
  return 0;
}
#endif
#ifndef NV_F10_PLAYER_HOOKS_WEAK
#define NV_F10_PLAYER_HOOKS_WEAK
__attribute__((weak)) int juntosui_abrir_regua_player(void) { return 0; }
__attribute__((weak)) void juntosui_cancelar_pressao_foco(void) {}
__attribute__((weak)) double juntosui_anel_carga_player(uint64_t agoraMs, double *alphaOut) {
  (void)agoraMs;
  if (alphaOut) *alphaOut = 0.0;
  return 0.0;
}
__attribute__((weak)) int juntosui_suprime_plrilha_player(void) { return 0; }
__attribute__((weak)) int juntos_n05_estado(uint64_t agoraMs, uint64_t *restanteSeg,
                                            char *quemId, size_t idCap,
                                            char *nome, size_t nomeCap) {
  (void)agoraMs;
  if (restanteSeg) *restanteSeg = 0u;
  if (quemId && idCap > 0u) quemId[0] = 0;
  if (nome && nomeCap > 0u) nome[0] = 0;
  return 0;
}
__attribute__((weak)) int juntos_comecar_sem_esperar(void) { return 0; }
#endif
#elif !defined(NV_JUNTOSUI_H)
static inline int juntosui_abrir_regua_player(void) { return 0; }
static inline void juntosui_cancelar_pressao_foco(void) {}
static inline double juntosui_anel_carga_player(uint64_t agoraMs, double *alphaOut) {
  (void)agoraMs;
  if (alphaOut) *alphaOut = 0.0;
  return 0.0;
}
static inline int juntosui_suprime_plrilha_player(void) { return 0; }
#endif
#include "diario.h"
#include "teclado.h"
#include <pthread.h>
#include <stdatomic.h>
#include "diariofontes.h"
#include "ilhacart.h"
#include "idbase.h"
#include "dados.h"
#include "trailer.h"
#include "linguas.h"
#include "audioescolha.h"
#include "idioma.h"
#include "fontesonda.h"
#include "redesaude.h"
extern __attribute__((weak)) int rede_saude_resumo(int *falhas, int *hosts, char *ultHost, size_t tam, unsigned *haMs);
#include "farolanel.h"
#include "farolerro.h"
#include "farolcod.h"
#include "posplay.h"
#ifdef NV_ANDROID
#include "proximopreparo.h"
#endif
#include "partescartao.h"
#include "extras.h"
#include "cenas.h"
#include "video.h"
#include "playinicio.h"
#include "playhistorico.h"
#ifdef NV_APPLE_AVPLAYER
#include "video_apple_inicio.h"
#endif
#include "audioext.h"
#define NV_DUBLE_PASSO
#include "passo.h"
#include "seekprobe.h"
#include "faixas.h"
#include "ialegtrad.h"
#include "gfx.h"
extern __attribute__((weak)) void farolsinal_uso_tocada(const CatItem *ci);
extern __attribute__((weak)) void usofil_tocou(const char *imdb);
#include "text.h"
#include "tex_cache.h"
#include "anim.h"
#include "focovivo.h"
#include "layout.h"
#include "relogiocap.h"
#include "playerosd.h"
#include "plracao.h"
#include "plrbotao.h"
#include "telefoneui.h"
#include "catalogo.h"
#include "artehero.h"
#include "detail.h"
#include "logotitulo.h"
#include "extplayer.h"
#include "corviva.h"
#include "assperf.h"

// A CASCA DO TIZEN PRECISA SABER SE O PLAYER ESTA NA TELA. tools/tizen-shell.html
// traduz as teclas de midia do controle Samsung (play/pause, stop, avancar,
// voltar) para as teclas que este arquivo ja entende — e so pode fazer isso
// enquanto o player existe. Fora dele, play/pause viraria "OK" em cima do que
// estivesse em foco, inclusive um item de menu que marca coisa como vista. Um
// OK perdido ja fez exatamente isso uma vez na conta do dono (#36). O aviso e
// dado nas TRES transicoes de `aberto`, e so nelas: nada por quadro.
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
// #415: o piso de reproducao do cache de arte vale do abrir ao fechar. No
// Android a mesma chamada ja sai de video_android.c ao abrir a sessao; repetir
// aqui e idempotente (tex_pressao_reproducao sai cedo se o pct nao mudou).
// No webOS/.tpk o piso efetivo vem da faixa armada pelo MemAvailable
// (pressaoPlayMin em tex_memoria_livre): TV com memoria de sobra nao perde
// cache. A miniatura (PiP) tambem liga: ela significa video no ar.
static void avisarCascaAberto(int v) { EM_ASM({ window.nvPlayerAberto = $0; }, v); tex_pressao_reproducao(v); }
#elif defined(NV_ANDROID) && defined(NV_TOUCH_UI)
#include "android.h"
static void avisarCascaAberto(int v) { android_player_tela_cheia(v); tex_pressao_reproducao(v); }
#else
static void avisarCascaAberto(int v) { (void)v; tex_pressao_reproducao(v); }
#endif
#include "trakt.h"
#include "simkl.h"
#include "traktscrobble.h"
#include "mdbponte.h"
#include "perfisessao.h"
extern int cat_episodios_finais(int, const char *) NV_PERFIL_OPCIONAL;
extern int cat_episodio_tvdb(int, const char *, int, int) NV_PERFIL_OPCIONAL;
extern int cat_episodio_tvdb_qualquer(int, const char *, int, int) NV_PERFIL_OPCIONAL;
extern int cat_episodio_existe_final(int, const char *, int, int) NV_PERFIL_OPCIONAL;
extern int trakt_scrobble_alvo(int, const TraktScrobbleAlvo *, double, double,
                              double, int) NV_PERFIL_OPCIONAL;
#include "watchstate_envio.h"
#include "perfisessao.h"
#include "sync.h"
#include "parental.h"
#include "plrguia.h"
#include "episodios.h"
#include "streams.h"
#include "farol.h"
#include "faroltexto.h"
#include "farolacao_fonte.h"
// Fixtures de teste podem compilar player.c sem farol.c / farolacao_fonte.c: opcionais.
extern __attribute__((weak)) int farol_julgar(int sintoma);
extern __attribute__((weak)) const FarolVeredito *farol_veredito(void);
extern __attribute__((weak)) void farol_sessao_reiniciar(void);
extern __attribute__((weak)) void farol_registrar_acao(int acao);
extern __attribute__((weak)) void farol_registrar_resultado(int acao, int ok);
__attribute__((weak)) void wsenvio_suprimir_visto(int ativar) { (void)ativar; }
extern __attribute__((weak)) const char *farolregra_acao_texto(int acao);
extern __attribute__((weak)) void farolacao_fonte_encerrar(void);
#include "farolacao_rede.h"
extern __attribute__((weak)) void farolacao_rede_encerrar(void);
extern __attribute__((weak)) int farolacao_fonte_executar(int acao, int persistir);
extern __attribute__((weak)) int debrid_recusa(char *dst, unsigned n);
extern __attribute__((weak)) int debrid_sem_plano(void);
extern __attribute__((weak)) const char *debrid_sem_plano_frase(int mascara);
extern __attribute__((weak)) int rede_url_final_tipo(const char *url, int segundos,
    const char *const *cabecalhos, char *dst, unsigned tam, int *status,
    char *mime, unsigned mimeTam, long *corpo);
extern __attribute__((weak)) int stream_proxima_vod(int atual);
extern __attribute__((weak)) int stream_farol_tem_proxima(void);
extern __attribute__((weak)) int stream_farol_fontes(FarolFonteLinha *dst, int max, unsigned *geracao);
extern __attribute__((weak)) int farolacao_fonte_escolher(int acao, const FarolFonteLinha *l, int n, unsigned geracao);
#include "tbburn.h"
#include "tbrelogio.h"
#include "legmemoria.h"
#include "addons.h"
#include "duracaook.h"
#include "partes.h"
#include "badges.h"
#include "legenda.h"
#include "imgsub.h"
#include "assrender.h"
#include "mkvass.h"
#include "relogio.h"
#include "legimagem.h"
#include "legmemoria.h"
#include "tbburn.h"
#include "tbrelogio.h"
#include "intro.h"
#include "capmkv.h"
#include "capitulos_titulo.h"
int miniatura_tv_capitulo_jpg(int i, unsigned char **jpg, int *n);   // miniatura.c
#include "idiomacod.h"
#include "proximo.h"
#include "creditosauto.h"
#include "legtemp.h"
#include "credfonte.h"
#include "credaprende.h"
#include "seekr.h"
#include "openseek.h"
#include "rede.h"
#include "visto.h"     /* fim de episodio/filme para Simkl e conta */
#include "vistoep.h"   /* o check de "assistido" na lista de episodios (issue #100) */
#include "rewatch.h"   /* sessao de reassistir: cada conclusao e um play novo */
#include "pausao.h"
#include "senseui.h"
#include "relogiofim.h"
#include "aovivo.h"
#include "avgesto.h"
#include "ltv.h"
#include "botoes.h"
#include "velocidade.h"
#include "recomenda.h"
#include "home.h"
#include "descoberta.h"
#include "guia.h"
#include "livetv_regras.h"
#include "liveturbo.h"
#include "canallista.h"
#include "epg.h"
#include "xtream.h"
#include "xtepg.h"   /* grade curta do Xtream quando a XMLTV nao casa (#158) */
#include "ajustes.h"
#include "esmaecer.h"
#include "folhaplr.h"
#include "proxyts.h"
#include "timeshift_regras.h"
#include "p2pmotor.h"
#include "xtream.h"
#include "perfis.h"
#include "sessao.h"
#include "legref.h"    // cabecalhos da fonte na leitura da referencia
#include "pontofalas.h" // o ponto pela legenda na troca de fonte
#include "legsync.h"   // F05 AutoSync: lifecycle + offset (hunks marcados F05)
#include "progresso.h"
#include "fontevolta.h"
#include "rotahost.h"
#include "retomamorna.h"
#include "marco.h"
#include "ilha_voo.h"   /* NV_ILHA_VOO_MS: quanto dura o voo da saida */
#include "plrui.h"
#include "plrcurva.h"
#include "escala.h"
#include "plrilha.h"
#include "player_dts_notice.h"
#include "miniatura_android.h"
#include "neste.h"
#include "pessoa.h"
#include "perdi.h"
#include "perdifio.h"
#include "cacheboost.h"
#include "directcache.h"
#include "modonoite.h"
#include "audioinfo.h"
#include "selotoca.h"
#include "playinfo.h"
#include "central.h"
#include "modal21.h"
#include "okgesto.h"
#include "teclavoltar.h"
#include "menu.h"
#include "estatvivoui.h"
#include "legendasui.h"   /* F04: second subtitle band */
#include "legenda2.h"
#include <time.h>
#include "servidores.h"
#include <stdio.h>
#include <string.h>
#include <strings.h>   // strcasecmp, para comparar o hdrType do pipeline
#include <math.h>
#ifdef NV_ANDROID
#include <pthread.h>
#include <stdatomic.h>
#endif
#include "ponteiro.h"
#include "atividade.h"
#include "reacao.h"
#include "bidi.h"
#include "usbsonda.h"
#include <errno.h>
#if !defined(_WIN32)
#include <sys/stat.h>
#endif
#include "dvr.h"
#include "streamfitdur.h"

// Optional modules may be omitted in minimal standalone player unit tests.
#if (defined(__GNUC__) || defined(__clang__)) && !defined(__APPLE__) && !defined(_WIN32)
#pragma weak usbsonda_estado_timeshift
#pragma weak dvr_passo
#pragma weak streamfitdur_divergente
#pragma weak streamfitdur_diff_pct
#pragma weak streamfitdur_formatar_min
#pragma weak guia_variantes
#pragma weak guia_m3u_canal
#pragma weak guia_zap_ver
#pragma weak xtream_url
#pragma weak guia_variante_tocou
#pragma weak canallista_tem_jogo
#pragma weak canallista_jogo
#pragma weak canallista_jogo_osd
#pragma weak canallista_jogo_rever
#pragma weak canallista_jogo_revendo
#pragma weak canallista_jogo_ao_vivo
#endif

static int modoCanalTentativa = -1, modoCanalUsado;
void player_modo_canal_tentativa(int modo) { modoCanalTentativa = modo; }
int player_modo_canal_usado(void) { return modoCanalUsado; }
static int modoCanal(const char *url) {
  int modo = modoCanalTentativa;
  if (modo < 0) modo = guia_modo_do_canal(player_id_canal(), -1);
  if (modo < 0) modo = rotahost_modo(url);
  if (modo < 0) modo = ajustes_livetv_modo();
  return modoCanalUsado = modo;
}

// Quanto tempo os controles ficam de pe sem receber tecla. Medido a olho no
// aparelho: perto de 4s. Menos que isso e o usuario perde a barra no meio de
// uma leitura; muito mais e a interface some tarde demais e atrapalha a cena.
#define PLR_ESCONDE_MS   4000u
// Salto de 10s (SALTO_SEG, salto.h) do avanca/retrocede. E o passo do controle da Apple, e ele so
// vale com os controles em pe: cegamente, seta seria um pulo invisivel.
// AVANCO SEGURADO: o passo cresce com o TEMPO de tecla segurada (nao com a
// contagem de repeticoes, que depende do controle) e anda no maximo ~3 vezes
// por segundo. Atravessar meia hora de filme a 10 s por toque eram 180 toques
// — foi a queixa — mas a primeira versao disparava a ~20 min/s e "ja voava pro
// final". A regra e os degraus estao em salto.h.
#include "salto.h"
#include "seekgesto.h"    // seek gesture, every platform (owner-tuned values, SEEKG_PADRAO)
#include "seekrolo.h"     // the scrub strip: a reel of landings that slides
#include "seekencaixe.h"  // landings snap to the 10 s thumbnail grid, 1:27 intro skip kept
#include "video_seekretry.h"
#include "queda.h"
// Sem tecla por este tempo, o avanco termina: manda a posicao ao pipeline e
// retoma. 420 ms e maior que o intervalo de repeticao do controle (que na C9
// fica perto de 100 ms) e menor que o tempo de reacao de quem soltou de
// proposito.
#define PLR_SCRUB_FIM_MS  SALTO_FIM_MS   // sem Seekr; com ele salto_fim_ms()
// Duracao de reserva, em segundos, para quando o `meta` do catalogo nao traz
// tempo de filme (as series trazem "3 temporadas", que nao e duracao de nada).
// 1h54 e so um numero plausivel para o layout ter o que mostrar — assim que o
// video real entrar, a duracao vem do decodificador e esta constante morre.
#define PLR_DUR_PADRAO   (114.0f * 60.0f)
// GEOMETRIA DO OSD — GLASS UI (mockup aprovado em 03/10, player-mockup.html).
// A margem da ilha alinha titulo, barra, botoes, tempo e selos. A barra tem cantos
// redondos (plrui_barra, a mesma da pausa e do ao vivo), os botoes sao discos
// de 68 no material da ilha e o focado vira a pilula no acento com o nome.
#define PLR_PAD_X         PLR_MARGEM
#define PLR_PAD_Y         48.0f
#define PLR_MARGEM        96.0f
#define PLR_BTN_GAP       14.0f
#define PLR_GAP_ROW       (PLR_ACAO_TRILHO - PLR_ACAO_BASE)
#define PLR_TOQUE_CELULA  144.0f  // antes da escala UI; 48 dp numa tela de 360 dp
// Fluxo 11 (2.1): bar stays fixed at y=900 (NV_VTELA_H - 180) across full OSD,
// M2 solo-bar, P2a seek and P2b chapters (0 px jump on promotion).
#define PLR_BARRA_Y      (NV_VTELA_H - PLR_ACAO_TRILHO)
#define PLR_BARRA_Y_SO   PLR_BARRA_Y
#define PLR_BARRA_Y_SEEKR PLR_BARRA_Y
#define PLR_DESLIZE       46.0f
// The opening guide gets its established six seconds while it owns the island.
// Hidden frames pause this window; after expiry it does not return this playback.
//
// ERAM SETE SEGUNDOS, e a conta que os justificava media LEITURA, nao quadros.
// Sete segundos sao o bastante para ler quatro linhas curtas a 60 fps. No
// Samsung do relator do #31 o app estava a 1,3-2,6 fps nos trechos ruins (ver
// #33): a entrada escalonada sozinha leva ~1 s, e os sete segundos inteiros
// cabem em cerca de DEZ quadros desenhados. Para quem esta na frente da TV isso
// e exatamente o relato — "aparece por uma fracao de segundo e some".
//
// Doze segundos nao consertam o fps, e nao e para isso que estao aqui: eles
// fazem o aviso sobreviver a um aparelho lento, que e a unica coisa que este
// numero pode fazer sozinho.
// 12 s -> 6 s (dono, 05/10: metade do tempo em tela; a pilula da hora segura
// 1600 -> 800 ms em plrilha.c, a animacao em si nao mudou).
#define PG_SEG_TOTAL      6.0f
// Depois disto o aviso nao entra mais: e um aviso do comeco do filme, e a
// resposta pode chegar tarde. Ver a nota no desenho.
#define PG_LIMITE_SEG     45.0f

// Transporte compacto. Os saltos continuam acessiveis pelas setas na barra.
// IDs estaveis: a ordem visual e de navegacao vem de transporteAcoes.
// Na serie, Anterior/Proximo ficam ao lado do Play; o restante conserva a ordem.
enum { PLR_PLAY, PLR_CC, PLR_AUDIO, PLR_ASPECTO,
       PLR_FONTES, PLR_EPISODIOS, PLR_PROXIMO, PLR_REINICIAR, PLR_NESTE, PLR_JUNTOS, PLR_OPTIONS,
       PLR_PARTE_ANT, PLR_PARTE_PROX, PLR_PERDI, PLR_MARCAR, PLR_NBTNS };

// Avanco em curso: enquanto vale, posSeg e do DONO e nao do pipeline.
static int    scrubbing, scrubPassos, scrubTocava, scrubDir, scrubToque;
static int    scrubSoFrente;   // every press of this scrub went forward (the 1:27 intro skip)
static double scrubInicio;
static Uint32 scrubUltimo;
// SEEK GESTURE (seekgesto.h, owner 20/10): taps and holds share one
// remembered step; the memory lives until the seek commits (terminarSalto).
// Every platform since 28/11 (owner: feature parity); LG/Android count at most
// one press per Smart Remote repeat (SEEKG_OUTROS), whatever their remote.
static SeekGesto gesto;
#ifdef NV_TPK
static const SeekParams seekPar = SEEKG_PADRAO;
#else
static const SeekParams seekPar = SEEKG_OUTROS;
#endif
/* One "[seek] scrub:" line per committed scrub (owner 23/11/2026): how many
 * presses, whether the glide ran and how fast, and the largest jump. */
static float scrubPicoVel, scrubMaiorSalto;
#ifdef NV_TPK
// SEEK IN FLIGHT. The host only updates its position cache once
// SetPlayPositionAsync finishes, so for a while after a seek video_pos() is
// the OLD position. Copying it into posSeg made the bar slide back to where
// the video was, and a press in that window scrubbed from the old spot. While
// `vooAtivo` the bar, the clock and a new scrub use the target instead.
static int    vooAtivo, vooTentativas, vooDesistiu;
static double vooAlvo;
static Uint32 vooDesde, vooLivreEm, vooRetryEm;
static unsigned vooFalhas, vooGer;
#define VOO_PRAZO_MS   20000u   // the host gives up at 15 s and reconnects
#define VOO_PERTO_S    3.0      // landed: position within this of the target
#define VOO_LIVRE_MS   1500u    // or this long after the TV stopped seeking
// Elapsed ms, never negative. `agora` is the frame clock (taken once, before
// player_atualizar) while a commit from the inactivity timer stamps
// SDL_GetTicks() LATER in the same frame: unsigned `agora - vooDesde` wrapped
// to ~4e9 and the 20 s timeout fired on the very next line (the log showed
// "gave up waiting" 16 ms after "seek sent"), dropping the target and bringing
// the snap-back back.
static Uint32 vooDecorrido(Uint32 agora, Uint32 desde) {
  Sint32 d = (Sint32)(agora - desde);
  return d > 0 ? (Uint32)d : 0u;
}
#endif
// BUSCA SUAVE: o que a BARRA mostra durante o avanco. posSeg anda em degraus
// (10 s, 30 s, 60 s, 120 s por passo, ~3 passos por segundo) e desenhar direto dele fazia
// o preenchimento saltar aos trancos. posVis persegue posSeg por mola de
// segunda ordem; so a barra le posVis. O TEMPO escrito e o seek continuam em
// posSeg, o alvo exato. Fora do avanco (e depois de assentar) posVis = posSeg.
static float  posVis, posVisV;
static int    posVisSolto;   // 1 = ainda deslizando ate o alvo
#define PLR_BUSCA_MOLA NV_MOLA2_SCROLL // rad/s: token canonico de 2a ordem (anim_mola2)
// The scrub strip's reel (seekrolo.h): alive while the strip is up.
static SeekRolo rolo;

// Os fios de busca do Simkl consultam aberto e mini enquanto a UI muda de modo.
static _Atomic int aberto;
static int   saindo = 0, pediuSair = 0;
static unsigned dtsAvisoSessao; // New player session, not seek/retry/track change.
#ifdef NV_DV_TRUEHD_TEST
static NvDtsNotice truehdConvertedNotice;
static Uint32 truehdDesde;
static int truehdVisto, truehdTrack=-1;
#endif
static int   idx = 0;
// UI-thread ownership of this exact player source/session.
static unsigned fonteAcaoGeracao;
static void fonteAcaoInvalidar(void) {
  if (!++fonteAcaoGeracao) ++fonteAcaoGeracao;
#ifdef NV_TPK
  vooDesistiu = 0;
#endif
}
#define PLR_SCR_TOCOU_S 5.0f   // #179: reproducao continua antes do /scrobble/start
// Reproducao real minima para a SAIDA gravar o ponto (ver `prova`). Nao e o
// limiar do start: um seek logo depois de abrir nao pode custar o ponto.
#define PLR_PROVA_MIN_S 1.0
static int   tocando = 1;
static int   pausaPessoa;   // pausa pedida pela pessoa (player_pausa_pessoa, #302)
static int retomandoSalto; // seek requested playback; buffering is not user pause
#if defined(NV_ANDROID) || defined(NV_WEBOS) || defined(NV_TPK)
#include "seekpreview.h"
static SeekPreview seekPreviewAudit;
#endif
static CreditosAuto creditosAuto;
// Uma unica sessao VOD pausada, por no maximo dois minutos. Nao abre conexao
// especulativa: e o pipeline que ja estava exibindo este titulo.
//
// SO SE A PESSOA PEDIR (dono, 05/10): "segurar o filme esta estragando a
// experiencia". O padrao e NAO reter — sair libera o pipeline na hora e o
// Retomar abre pela fonte guardada, sem busca nos addons. Reter e o ajuste
// avancado "Manter o video pronto ao sair" (ajustes_manter_video, podeReter).
//
// O PRECO DE RETER MAIS: o pipeline e um so. Enquanto a sessao esta retida o
// trailer do destaque da home nao toca (home_trailer_passo exige
// !player_retido(), app.c) — pelo prazo escolhido, ou sem limite,
// a home fica sem trailer. Abrir uma pagina de titulo, outro video, trocar
// de perfil/conta ou dispensar a ilha soltam na hora, como antes. Passado o
// prazo, o Retomar ainda evita a busca nos addons pela fonte guardada
// (fontevolta.h).
// RETIDO SO PARA O VOO (Android, 05/10/2026). Sem "Manter o video pronto ao
// sair" a saida fechava a sessao ANTES do voo (fecharSessao(0) -> video_parar,
// "[player] saida: video parar 3 ms"): o SurfaceView ficava vazio, o
// ilha_minimizar_dissolver recebia player_retido()=0 e o voo nascia com a ARTE
// em tela cheia por cima de um video que ja nao existia — e ainda depois dos
// ~430 ms do fade do OSD, porque sem preparar a retencao nao ha a saida rapida
// (PLR_SAIDA_ILHA_TETO_MS). Dono: "pisca, mostra a arte e depois encolhe".
// Agora a mesma pausa da retencao vale tambem sem o ajuste, mas so ate o voo
// pousar: o quadro parado fica no plano de baixo enquanto a home + arte se
// dissolvem por cima (VOO_DISSOLVE_MS em ilha.c) e o pipeline e solto logo
// depois do pouso, atras da home ja opaca. Memoria e decoder voltam em < 1 s,
// nao em 2 min. LG/Samsung nao dissolvem (o plano nao aparece por baixo do GL
// do mesmo jeito), entao la nada muda.
#define PLR_RETIDO_VOO_MS (NV_ILHA_VOO_MS + 240u)
static int retidoVoo;
static int retido, prepararRetencao, retidoPerfil, retomarMkv;
static Uint32 retidoDesde;
static int quadroCapturado;
// SAIDA PARA A ILHA SEM O FADE DO PLAYER (Android): o voo comeca assim que a
// pausa foi confirmada (evento 3, ~3 ms na TCL), em vez de ~430 ms de OSD
// apagando sobre o video parado antes de a home aparecer. Sem confirmacao no
// teto, segue sem reter (fechamento normal).
#define PLR_SAIDA_ILHA_TETO_MS 220u
static Uint32 saidaIlhaDesde;
static char retidoConta[96], retidoUrl[NV_MEDIA_URL_MAX];
// Botao em foco na fileira de transporte. Comeca no PLAY porque e a resposta
// que nove de cada dez aberturas quer: o dedo para no centro e o OK decide.
static int   botao = PLR_PLAY;
static int osdRevela(void);
static void transporteInicio(void);
static void osdnReiniciar(void);
static Uint32 osdnPressao;
static int osdnPressionado;
// A barra de progresso e um alvo de foco, como no web: `.player-progress-shell`
// engorda de 6 para 10px e clareia o trilho quando focada. Fica FORA do enum
// dos botoes porque nao e um botao — o OK nela nao 'aperta' nada, e o
// ESQUERDA/DIREITA muda de significado (procura, em vez de trocar de foco).
static int   barraFoco = 0;
static int   visivel = 0;          // alvo dos controles (1 = em pe)
static int   recolhidosPorVoltar;  // um novo toque ja pode sair durante a animacao
static float anim = 0.0f;          // 0..1 seguindo `visivel`, por mola
// SO A BARRA (#128). A busca que comeca com os controles escondidos (#121)
// sobe so o trilho e o tempo: titulo, botoes, relogio e selos continuam fora,
// porque quem procura um ponto no filme esta olhando o video, e o resto da
// interface na frente dele "distrai". Qualquer outra tecla (BAIXO, OK, CIMA)
// ou o ponteiro devolve os controles inteiros, como antes. `cheio` e a mola
// desse resto: 0 com so a barra, 1 com tudo.
static int   soBarra = 0;
static PlrCurvaAnim soBarraCurva;   // M2: `anim` enquanto so a barra esta de pe
static float cheio = 1.0f;
static float focoB[PLR_NBTNS];     // mola de foco de cada botao
// A FILEIRA DE BOTOES FECHA COM O FOCO NA BARRA (pedido do dono, 03/10): quem
// subiu para a barra esta procurando no filme, e os botoes embaixo dela so
// disputam o olhar. Ela desce e apaga pela mola dos controles e volta quando o
// foco desce de novo. Com o ponteiro ela fica: passar a mao na barra a
// fecharia, e a mao nao teria onde achar os botoes de volta.
static float fileira = 1.0f;
static int ponteiroNoPlayer(void);
static int ponteiroNoTransporte(void);
static float entrada = 0.0f;       // 0..1 fade de abertura/fechamento da tela
static Uint32 ultimoInput = 0;
// Foco no botao "Pular abertura/resumo". Ele e um alvo de foco de verdade no
// web (.player-skip-intro-btn.focused); aqui ele vive ACIMA da barra: CIMA da
// barra vai para ele, BAIXO volta, OK pula. Quando os controles acordam com um
// trecho no ar o foco ja nasce nele — e o que a mao faz: "pra cima" e OK.
static int skipFoco = 0;
// CAPITULOS DO ARQUIVO (feat/mkv-chapter-segments, ajuste "Capitulos no player"):
// a fileira que o CIMA abre a partir da barra (depois do botao de pular, se
// houver). `capSel` e o capitulo em foco; `capAnim` a mola da fileira.
static int capFoco, capSel;
// The chapter row (desenharFileiraCap): capPos slides after capSel like the
// episode row; capHeldCap is the chapter whose card still holds the frame you
// were scrubbing (-1: let go for good), capHeldT the time of that frame.
#if defined(__GNUC__) || defined(__clang__)
#define PLR_MAYBE_UNUSED __attribute__((unused))
#else
#define PLR_MAYBE_UNUSED
#endif
static float capPos, capPosV, capHeld;
static int capHeldCap = -1;
static double capHeldT = -1.0;
// Rolagem da fileira de capitulos (px a partir do primeiro chip). Persistente:
// so anda o necessario para o chip em foco caber — com o ponteiro do Magic
// Remote/dedo, passar por um chip visivel nao pode fazer a fileira pular.
static float capRol;
static void capituloPular(const MkvCap *c, int i);
static void ponteiroCapFocar(int i, int b);
static void ponteiroCapitulo(int i, int inteiro);
static float capAnim;
// The chapter row's centre x (v6.1, owner 25/11): it leans a little toward the
// knob and is held so the row reaches both bar margins at the first and last
// chapters. While the row is closed it rests where the scrub strip is, so UP
// slides the row out of the strip instead of from the screen centre.
static float capCx = -1.0f, capCxV;
#define CAP_SEGUE 0.35f               // acompanha a cabeca nas pontas da lista
// Chapter starts last sent to the thumbnail maker (seekr_capitulos); reset when
// the player closes, since seekr_desligar forgets them.
static int capEnviadosN = -1;
static double capEnviadosSoma = -1.0;
static int trechoPulavel(double *fim);

static PlrCurvaAnim seekCurva, capFocoCurva, skipCurva, rebufCurva, erroCurva, retomarCurva;
static float seekAnim = 0.0f, skipAnim = 0.0f, rebufAnim = 0.0f, erroAnim = 0.0f, retomarAnim = 0.0f;
static int skipAnimAtivo = 0, erroAnimAtivo = 0, retomarAnimAtivo = 0;
static Uint32 rebufMostrouEm = 0;
static int retomarDialogo = 0, retomarBotao = 0, retomarPerguntado = 0;
static char retomarDecidido[sizeof(((CatItem *)0)->imdb)];
// DESFAZER A RETOMADA: quem retomou direto (sem a pergunta) tem 8 s para voltar,
// ao inicio ou ao ponto daqui que outro aparelho substituiu. Uma vez por abertura.
#define DESFAZER_MS 8000u
static struct {
  int estado;             // 0 nada, 1 espera a imagem, 2 no ar
  int nao;                // esta abertura nao oferece mais
  double ponto, daqui;    // onde retomou; o ponto daqui (0 = nenhum)
  Uint32 ate;
} desfazer;
static int guardaPedida;  // app.c leva a intencao nas trocas de fonte
int player_pediu_guarda(void) { int p = guardaPedida; guardaPedida = 0; return p; }
static void desfazerLargar(void) { desfazer.estado = 0; desfazer.nao = 1; }
void player_retomar_decidido(const char *imdb) { snprintf(retomarDecidido, sizeof retomarDecidido, "%s", imdb ? imdb : ""); }
#ifdef NV_SHOT_HOOKS
// Roteador/capturas: esta abertura ja chegou com "Retomar" decidido.
int player_shot_retomar_perguntado(void) { return retomarPerguntado; }
#endif
static double retomarPergPos = 0.0, retomarPergDur = 0.0;
static int contribDialogo = 0, contribBotao = 1;
enum { CONTRIB_MODO_ENVIO = 0, CONTRIB_MODO_VOTO = 1 };
static int contribModo = CONTRIB_MODO_ENVIO;
static int contribPerfilVoto;
static uint64_t contribIdentidadeVoto;
static IntroContribEnvio contribPend;
static IntroAlvoAni contribAlvo;
#define CONTRIB_PRAZO_MS 12000u
static Uint32 contribDesde = 0;
static Uint32 capFocoDesde = 0;
static int capUltSel = -1;
static unsigned char capTexConhecido[MKV_MAX_CAPS];
static int seekrSemChaveAvisado = 0;
// #845: manter o aviso durante todo o primeiro gesto que o exibir.
static enum { PREVIA_PENDENTE, PREVIA_EXIBINDO, PREVIA_AVISADA } avisoSemPrevia;

static void novoSaltoPrevia(void) {
  if (avisoSemPrevia == PREVIA_EXIBINDO) avisoSemPrevia = PREVIA_AVISADA;
}

static int mostrarAvisoPrevia(int est, const char *rotulo) {
  // OpenSeek usa o mesmo estado para diagnosticos especificos.
  if (est != SEEKR_SEM_PREVIA || strcmp(rotulo, "Este título não tem miniaturas")) return 1;
  if (avisoSemPrevia == PREVIA_AVISADA) return 0;
  avisoSemPrevia = PREVIA_EXIBINDO;
  return 1;
}

static int playerAnimReduzida(void) {
  return anim_politica_reduzida || ajustes_animacoes_reduzidas();
}

#ifdef NV_SHOT_HOOKS
static GLuint shotThumbCenter = 0, shotThumbPrev = 0, shotThumbNext = 0;
static GLuint shotCapTex[MKV_MAX_CAPS];
static int shotCapTexN = 0;
#endif

static void opcoesAbrir(int viaOk, int focoItem);
static void opcoesFecharAgora(void);
static void opcoesReabrirDeCentral(void);
static void opcoesAtualizar(float dt, Uint32 agora);
static int  opcoesEvento(const SDL_Event *e);
static void opcoesDesenhar(Uint32 agora);
static int  opcoesAberta(void);
static float opcoesVeuA(void);
static int  ativarAcaoInterna(int i, int repetiu);

// UMA COR DE ACENTO SO NO PLAYER (Glass UI): ajustes_acento(), a mesma das
// ilhas. Havia duas contas (botao_cor_foco aqui, a mistura de 74% no
// pos-reproducao e nas faixas) e o mesmo tema saia em dois tons na mesma tela.
static void corFocoPlayer(float *r, float *g, float *b) { ajustes_acento(r, g, b); }

// Instante em que a IMAGEM comecou (nao a abertura da tela: entre uma coisa e
// outra ha a busca de fonte, que pode levar segundos). Zero enquanto nao houve.
// A guia parental se apoia nisto para aparecer UMA vez, no comeco, e sumir.
static Uint32 inicioImagem = 0;
static int memQuadroPendente; // Um primeiro quadro por load, nao por volta da ilha.
// Os prazos de recuperação usam abertoEm e loadEm. Este relógio separado
// inclui a preparação síncrona e não recomeça ao trocar de fonte.
static PlayInicio inicioPlay;
typedef struct {
  Uint32 inicio;
  int armado;
  PlrEntrada entrada;
  int preparado, emCurso;
} PedidoPlay;
static PedidoPlay pedidoPlay;
static int manterPlay;
// So medicao: duracao do arquivo que saiu numa troca, para a linha de diferenca.
// Nova: outra fonte ja foi entregue; Mesma: a reabertura repete o arquivo.
static double durTrocaSeg;
// Fonte: indice que saiu; o reparo do som pode reabrir esse mesmo indice.
static int durTrocaNova, durTrocaMesma, durTrocaReparo, durTrocaFonte = -1;
static int pfMesma;      // a proxima abertura e a do mesmo arquivo (link renovado)
static void inicioEntrada(PlrEntrada entrada, Uint32 agora);
void player_inicio_pedido(Uint32 inicio, PlrEntrada entrada, int preparado, int emCurso) {
  pedidoPlay = (PedidoPlay){ inicio, 1, entrada, preparado, emCurso };
}
void player_inicio_cancelar(void) {
  // Pedido que nao chegou a abrir tambem tem uma conclusao.
  if (pedidoPlay.armado) {
    Uint32 agora = SDL_GetTicks();
    playinicio_abrir(&inicioPlay, pedidoPlay.inicio, 1, 1);
    inicioEntrada(pedidoPlay.entrada, agora);
    playinicio_evento(&inicioPlay, agora, "cancelado");
    playinicio_fechar(&inicioPlay, agora, 0);
  }
  pedidoPlay = (PedidoPlay){0};
}
// Depois de estavel a abertura ja foi medida: a proxima e um pedido novo.
void player_inicio_manter(void) { manterPlay = !(inicioPlay.ativo && inicioPlay.estavel); }
void player_inicio_soltar(void) {
  manterPlay = 0;
  if (inicioPlay.ativo && inicioPlay.troca)
    playinicio_fechar(&inicioPlay, SDL_GetTicks(), 0);
}
void player_inicio_saida(PlaySaida s) {
  if (inicioPlay.ativo && !inicioPlay.saida) inicioPlay.saida = s;
}
void player_inicio_folha(void) {
  // Sem inicioDialogo: ele descartaria a amostra do playhistorico.
  playinicio_marca(&inicioPlay, SDL_GetTicks(), "folha");
}
void player_inicio_motivo(PlayMotivo m) {
  durTrocaMesma = m == PM_REPETE || m == PM_INTERNET;
  durTrocaReparo = m == PM_REPARO;
  inicioPlay.lenta = m == PM_LENTA;
  pfMesma = durTrocaMesma;
  playinicio_marca(&inicioPlay, SDL_GetTicks(), playmotivo_evento(m));
}
#if NV_QUALIDADE_ADAPTAVEL
// A versao menor (ou a volta) abre outro decoder: uma carga nova da mesma sessao.
void player_inicio_qualidade(PlayMotivo m) {
  Uint32 agora = SDL_GetTicks();
  playinicio_marca(&inicioPlay, agora, playmotivo_evento(m));
  playinicio_carga(&inicioPlay, agora);
  if (m == PM_ADAPT_VOLTA) player_toast_ex(i18n("Qualidade original de volta"), 3000, "aj_check", PLR_TOM_FEITO);
  else player_toast_ex(m == PM_ADAPT_FALHA ? i18n("Fonte falhou. Qualidade reduzida") : i18n("Rede lenta. Qualidade reduzida"),
                       3500, "aj_refresh-cw", PLR_TOM_LIMITE);
}
#endif
void player_inicio_conferencia(int conferindo) {
  if (inicioPlay.ativo) inicioPlay.conferindo = conferindo;
}
#ifdef NV_PLAYHISTORICO_ATIVO
static int inicioComBuffer;
#endif
void player_inicio_decisao(int parcial) {
  if (inicioPlay.ativo && !inicioPlay.estavel)
    playinicio_evento(&inicioPlay, SDL_GetTicks(), parcial ? "parcial" : "coleta");
}
static void inicioDialogo(const char *evento) {
  // O relógio do pedido inclui a resposta da pessoa. O histórico de
  // velocidade da rota deve descartar esta carga até a próxima abertura.
  playhistorico_abrir(NULL, NULL);
  playinicio_dialogo(&inicioPlay, SDL_GetTicks(), evento);
}
// Fundo e sala antes do quadro: o tempo de espera nao e da rota.
static void inicioEsperaSemQuadro(void) {
  if (inicioPlay.ativo && !inicioPlay.quadro) playhistorico_abrir(NULL, NULL);
}
static int prontoAnel;        // FE_PRONTO: um por abertura; rearma no FE_ABRIR.
// MEDIDA DO RETOMAR (05/10): desde player_abrir ate o pronto e ate o primeiro
// "tocando" depois de aplicada a retomada. E o numero para comparar, na TV, o
// Retomar sem reter (fonte guardada + posicao) com o retido ("retomada pronta").
// So log; nao decide nada.
static Uint32 abertoEm;
static int    medirAbertura, tocouMedido;
static Uint32 loadEm;          // quando a URL foi entregue ao pipeline (0 = ainda nao)
// Quando os selos do guia parental entraram na tela. Ver a nota no desenho.
static Uint32 pgDesde, pgQuadro;
// AS DUAS VARIAVEIS DE MIDIA. Todo o resto do arquivo le so daqui — quando o
// video real entrar, sao elas que passam a ser preenchidas pelo decodificador.
static int   comVideo = 0;
// Legenda temporaria (legtemp.h; a logica esta junto de recuarAutomatico).
static LegTemp legTemp;
static int legTempPendente;      // LIGAR ainda nao aplicado (a automatica do comeco nao fechou)
static Uint32 legTempMudoEm;     // proxima consulta do mudo ao aparelho
static void legTempZerar(void);
#ifdef NV_SHOT_HOOKS
static int   shotSemFuro, shotBusca;
// Capturas da prancha: o "video" entra cru (GFX_ARTE), como o plano de video
// de verdade, e nao pelo GFX_CARD em repouso (que escurece a arte em 20%).
static int   shotQuadroCru;
static int   shotEpgOk, shotNumero, shotAtras, shotFav;   // shotFav: 1 = botao, 2 = nos favoritos
static AoVivoEpg shotEpg;
#endif
static int   pedFaixas = 0;
static int   esperandoFonte = 0;   // aberto sem URL, esperando o addon responder
// Pre-busca da legenda ASS segurando o video (ver player_definir_fonte): a url
// que vai ao pipeline quando ela acabar. "" = nenhuma.
PLR_MAYBE_UNUSED static char   prebuscaUrl[4096];
PLR_MAYBE_UNUSED static Uint32 prebuscaDesde;
static int sessaoRewatch;
#ifdef NV_ANDROID
static struct {
  unsigned token;
  int legenda, nativo, adotado, buffer, cacheMb, proximo, kbps;
  MkvassPreparo *mkv;
  Uint32 desde;
  double segundos, pct;
  char url[NV_MEDIA_URL_MAX], cab[2048], idioma[16], audio[16];
} preTitulo;
static _Atomic unsigned preTituloTokens;
#endif
static float posSeg = 0.0f;
// Relogio da LEGENDA (#92): posSeg e o ultimo currentTime do pipeline, que na
// C9 chega a cada ~200 ms. A legenda desenhada com ele andava aos degraus e em
// media 100 ms atras; relogio.c interpola entre as amostras.
static Relogio relLeg;
// #202: a velocidade que o PIPELINE esta tocando, medida (velocidade.h). E
// ela, e nao o pedido, que move a legenda, o "termina as" e o proximo episodio.
static VelMedidor velMed = { 100, 100, 0, 0, 0, 0, 0, 0 };
int player_velocidade_efetiva(void) { return velMed.efetiva; }
static double monoSeg(void) {
  struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
  return (double)ts.tv_sec + ts.tv_nsec / 1e9;
}
// Prova de reproducao da fonte principal, independente de posicao/seek.
static char fonteSessao[NV_MEDIA_URL_MAX];
static double assistidoSeg, assistidoMono, assistidoPos;
static double eofDesde = -1.0;
// P5c suspende tanto o proximo episodio quanto a saida por tempo no EOF.
// Retorna -1 enquanto a folha (inclusive Salvo/Desfazer) detem o foco.
static double tempoEscolhaEof(double agora, int avaliando) {
  static double pausaDesde = -1.0;
  if (eofDesde < 0.0) { eofDesde = agora; pausaDesde = -1.0; }
  if (avaliando) {
    if (pausaDesde < 0.0) pausaDesde = agora;
    return -1.0;
  }
  if (pausaDesde >= 0.0) {
    eofDesde += agora - pausaDesde;
    pausaDesde = -1.0;
  }
  return agora - eofDesde;
}
static int assistidoAmostra;
static unsigned trailerSessao;
// O titulo/episodio que ESTA sessao ja gravou: a copia congelada do item (a da
// abertura) deixa de dizer qual e o ponto salvo.
static int gravou_ok, gravouT, gravouE;
// Ultima posicao gravada DURANTE a sessao (gravarProgressoParcial); -1 = nenhuma.
static double parcialPos = -1.0;
static int parcialPausa;
static float parcialRelogio, parcialConta;
static void identidadeFonteAberta(void);
static void zerarAssistido(void) {
  eofDesde = -1.0;
  assistidoSeg = 0; assistidoAmostra = 0; trailerSessao = trailer_geracao();
  parcialPos = -1.0; parcialPausa = 0;
  parcialRelogio = parcialConta = 0;
  snprintf(fonteSessao, sizeof fonteSessao, "%s", comVideo ? video_url_atual() : "");
  identidadeFonteAberta();
}
static int fonteProxyEq(const char *a, const char *b) {
  const char *qa, *qb;
  /* sizeof...-1: com o comprimento literal a strncmp comparava o '\0' do
   * prefixo com o primeiro digito da porta e o proxy nunca era detectado. */
  int proxy = (a && (!strncmp(a, "http://127.0.0.1:", sizeof "http://127.0.0.1:" - 1) ||
                       !strncmp(a, "http://localhost:", sizeof "http://localhost:" - 1))) ||
              (b && (!strncmp(b, "http://127.0.0.1:", sizeof "http://127.0.0.1:" - 1) ||
                       !strncmp(b, "http://localhost:", sizeof "http://localhost:" - 1)));
  if (!proxy) return a && b && !strcmp(a, b);
  qa = strchr(a ? a : "", '?');
  qb = strchr(b ? b : "", '?');
  if (!a || !b) return 0;
  {
    size_t la = qa ? (size_t)(qa - a) : strlen(a);
    size_t lb = qb ? (size_t)(qb - b) : strlen(b);
    return la == lb && !strncmp(a, b, la);
  }
}
static int fontePrincipal(void) {
  return comVideo && fonteSessao[0] && !trailer_aberto() &&
         trailerSessao == trailer_geracao() && fonteProxyEq(fonteSessao, video_url_atual());
}
static void medirAssistido(void);
static double posLegenda(void) {
  double v;
  if (!relLeg.temAmostra || scrubbing) return posSeg;
  v = relogio_ler(&relLeg, monoSeg());
#ifdef NV_TPK
  /* CORRECAO DA LEGENDA (legimagem.h, dono 25/10): a imagem da TV anda um
   * pouco atras da nossa camada enquanto TOCA; pausada, nao. So tocando, com
   * leituras carimbadas, e nunca logo depois de um seek ainda sem leitura. */
  if (relLeg.carimbo && relLeg.tocando && !video_pos_incerta()) v -= legimagem_ms() / 1000.0;
  v += tbr_correcao();
#endif
#ifdef NV_TB_QUEIMA
  /* TORBOX BURN-IN (tbrelogio.h, owner 15/11): on TorBox's burned stream the
   * player's clock runs behind the picture by the segment it landed in. */
  v += tbr_correcao();
#endif
  return v;
}
// Creditos tambem sao pulaveis — e o "Skip Outro" do web.
static int skipDisponivel(void), skipLiberado;
static int skipBotaoPermitido(int tipo) {
  return tipo == INTRO_ABERTURA ? ajustes_show_skip_intro() :
         tipo == INTRO_RESUMO ? ajustes_show_skip_recap() :
         tipo == INTRO_CREDITOS ? ajustes_show_skip_credits() :
         tipo == INTRO_POS_CREDITOS ? ajustes_show_skip_cena() : 0;
}
static int trechoPulavel(double *fim) {
  int tipo;
  return skipDisponivel() && intro_botao_visivel(fim, &tipo) && skipBotaoPermitido(tipo);
}
static float duracaoSeg = PLR_DUR_PADRAO;
/* The position saved for resume (Continue watching, the account, Trakt):
 * where the PICTURE is. Differs from posSeg only on TorBox's burned stream. */
static double posGravar(void) {
  double p = posSeg;
#ifdef NV_TB_QUEIMA
  if (comVideo) {
    p += tbr_correcao();
    if (p > duracaoSeg) p = duracaoSeg;
    if (p < 0) p = 0;
  }
#endif
  return p;
}
// O fim ZERO do TheIntroDB quer dizer "ate o fim da midia" (intro.c): mirar
// fim+0.25 ai seria um salto para o COMECO do arquivo — o alvo resolve o nulo.
static double puloDestino(double fim) { return fim > 0.0 ? fim + .25 : duracaoSeg; }
static const CatItem *item(void);
// "O que eu perdi?": zera cartao, pedido e historico (fim/troca de sessao).
static void perdiResetarSessao(void);
// O PULO OFICIAL do app (botao e automatico) conta como tocado: pular a
// abertura de um episodio curto nao pode custar o visto (#205). Seek manual nao.
// So credita e move posSeg; quem chama faz a busca (usuario ou automatica).
static void pularTrecho(double alvo) {
  if (alvo > posSeg) assistidoSeg += alvo - posSeg;
  posSeg = (float)alvo;
}

static char linhaEp[220];          // "T1, E1 · <sinopse curta>", montada na abertura
#define PLR_ENGASGO_MAX 8
#define PLR_ENGASGO_JANELA_MS 120000u
static Uint32 engasgoT[PLR_ENGASGO_MAX];   // o mais recente primeiro
static int engasgoN, engasgoAntes;
static void barraPausa(float x, float y, float w, float a);
static int engasgosRecentes(Uint32 agora) {
  int n = 0;
  while (n < engasgoN && agora - engasgoT[n] <= PLR_ENGASGO_JANELA_MS) n++;
  return n;
}

// CANAL DE TV (tipo "channel"/"tv"): sem progresso a gravar, sem episodio a
// seguir, sem fim — e com o GUIA como menu de contexto (BAIXO/azul abrem o
// overlay, CH+/- trocam de canal).
//
// O item fica CONGELADO na abertura, nao relido do catalogo a cada chamada: a
// descoberta republica o vetor de itens inteiro por fileira (cat_definir_tudo)
// DURANTE a reproducao, e a troca faz `idx` apontar para outro titulo — o
// canal no ar virava "nao-canal", o Baixo voltava a so acordar a interface e
// o overlay nunca abria. CatItem e so arrays, a copia e segura.
static int     canalSessao;
static CatItem itemCanal;
// MINI-PLAYER (PiP): o canal saiu da tela cheia mas segue no ar num canto.
// `querMini` e o pedido do CH+/- feito dentro do PiP: so ele mantem a
// miniatura na troca de canal — OK num canal (guia, home) volta a tela cheia.
static _Atomic int mini;
static int     querMini;
// MINI NO GUIA (25/09/2026): a mesma sessao "mini", mas o destino e o
// PREVIEW 800x450 do guia e nao o canto da tela, e sem moldura, etiqueta nem
// dica — quem fura a superficie e desenha em volta e o guia. E o que faz o
// canal no ar ir da tela cheia para o preview (e voltar) SEM recarregar: o
// pipeline e o mesmo, so o retangulo muda. O PiP de canto continua existindo
// fora do guia (canal aberto pela home).
static int     miniGuia;
// O TITULO ABERTO E UMA COPIA, NAO UM INDICE.
//
// `idx` e uma posicao no catalogo, e o catalogo e REPUBLICADO durante a sessao
// — sync da conta, remontagem da descoberta, colecoes chegando. Depois de uma
// republicacao a mesma posicao aponta para OUTRO titulo, e tudo que lia
// cat_item(idx) passava a falar dele: a arte e o nome na tela de carregamento,
// o alvo da busca de fontes, e ate a GRAVACAO DE PROGRESSO (que ia para o
// titulo errado). O relato do @rawldon foi o sintoma visivel: ao trocar de
// fonte, a tela de carregamento piscava a arte de um titulo visto antes —
// porque player_abrir reabria pelo indice velho.
//
// O canal ja tinha exatamente esta protecao (itemCanal / player_marcar_canal),
// pelo mesmo motivo. Agora TODO titulo e copiado na abertura e e a copia que
// vale; o indice e re-resolvido pelo IMDb quando alguem precisa dele (ver
// idxAtual).
static CatItem itemFixo; static int temFixo;
// A mesma URL que a pagina mostrava ao pedir Play. So a URL e copiada:
// texturas continuam no cache assincrono e nunca seguram a entrada do video.
static char cinemaArte[NV_TEX_URL_MAX];
static int cinemaPoster;
static void cinemaArteIniciar(const CatItem *c) {
  cinemaArte[0] = 0; cinemaPoster = 0;
  if (c) detail_arte_titulo(c, cinemaArte, sizeof cinemaArte, &cinemaPoster);
}
static const char *cinemaArteObter(const CatItem *c) {
  const char *u;
  if (cinemaArte[0] && !tex_falhou(cinemaArte)) {
    // O cartaz da semente e temporario (#503). Se a ficha do MESMO titulo
    // ganhou um fundo enquanto a fonte abria, acompanha a pagina uma vez.
    // Fundo de verdade fica congelado; o getter so copia estado ja local.
    if (cinemaPoster) {
      char atual[sizeof cinemaArte]; int poster;
      if (detail_arte_titulo(c, atual, sizeof atual, &poster) && !poster) {
        snprintf(cinemaArte, sizeof cinemaArte, "%s", atual);
        cinemaPoster = 0;
      }
    }
    return cinemaArte;
  }
  cinemaArte[0] = 0; cinemaPoster = 0;
  // Next e Play direto da Home nao precisam passar pela pagina. Usam a mesma
  // politica dela, inclusive arte alternativa, escolha manual e fundo por id.
  u = artehero_url_destaque(c, ajustes_hero_fonte(), ajustes_hero_arte_diferente());
  if (u && *u && strlen(u) < sizeof cinemaArte) {
    snprintf(cinemaArte, sizeof cinemaArte, "%s", u);
    cinemaPoster = c && c->poster[0] && !strcmp(u, c->poster);
    return cinemaArte;
  }
  return NULL;
}
// CONTA E PERFIL DA ABERTURA. Um token recusado (401) avanca a sessao e nao a
// identidade: quem assiste e a mesma pessoa, e o progresso continua dela.
// Trocar de perfil, de conta ou sair avanca as duas. O padrao fraco serve so
// aos testes que ligam o player sem perfis.c.
extern uint64_t perfis_identidade_geracao(void);
#if defined(__GNUC__) || defined(__clang__)
__attribute__((weak)) uint64_t perfis_identidade_geracao(void) { return nv_perfil_sessao_ler(); }
#endif
static uint64_t itemIdentidade;
static int itemIdentidadeAtual(void) { return perfis_identidade_geracao() == itemIdentidade; }
// A folha manual fecha a sessão vazia e reabre a mesma obra antes de
// entregar a URL. A resposta a "Retomar" acompanha apenas essa troca.
static struct {
  int ativo, t, e;
  uint64_t identidade;
  char imdb[sizeof itemFixo.imdb], tipo[sizeof itemFixo.tipo];
} retomarTroca;
static int retomarMesmaObra(void) {
  return retomarTroca.ativo && temFixo && retomarTroca.identidade == itemIdentidade &&
         itemIdentidadeAtual() && !strcmp(retomarTroca.imdb, itemFixo.imdb) &&
         !strcmp(retomarTroca.tipo, itemFixo.tipo);
}
static unsigned itemTipoRevisao;
static int itemTipoConsultado, epPedidoT, epPedidoE, fonteSemEpisodio;
static char itemTipoConfirmado[8];
static const CatItem *item(void) {
  if (canalSessao) return &itemCanal;
  if (temFixo) return &itemFixo;
  return cat_item(idx);
}
// O indice CORRENTE do titulo aberto: re-resolvido pelo IMDb, porque o que foi
// guardado em `idx` pode ter sido deslocado por uma republicacao. Cai em `idx`
// so sem IMDb (ou com o player fechado). #151: fica na copia de sempre
// enquanto ela for o mesmo titulo — a primeira copia pelo IMDb costuma ser o
// card do CW, que nao tem a lista de episodios.
//
// #190 (Owlphibia29, "Attack on Titan trocado por Knights of Guinevere na tela
// de pausa e no menu de episodios"): o fio de "Continuar assistindo"
// (cat_trocar_continuar) refaz a fileira COM O PLAYER ABERTO — o log dela
// mostra "continuar assistindo refeita" logo depois do loadCompleted — e isso
// reordena os primeiros itens e desliza o resto. A tela de pausa, a folha de
// episodios e o cartao A seguir recebiam o `idx` cru e liam o vizinho.
//
// `idxVivo` guarda a ultima resolucao, para a busca partir dela e nao do
// indice da abertura. E quando o titulo SAIU do catalogo (a fileira de onde
// ele veio nao voltou), a copia da abertura entra de novo por cat_acrescentar,
// a mesma saida de detail.c (revalidarIdx). Devolver `idx` nesse caso era
// devolver outro titulo.
static int idxVivo = -1;
static int idxAtual(void) {
  if (temFixo && itemFixo.imdb[0]) {
    int i = cat_indice_titulo(itemFixo.imdb, idxVivo >= 0 ? idxVivo : idx);
    if (i < 0 && (aberto || mini) && !canalSessao && cat_n() > 0) {
      i = cat_acrescentar(&itemFixo);
      if (i >= 0) {
        printf("[player] %s saiu do catalogo com o player aberto: copia da abertura de volta em %d\n",
               itemFixo.imdb, i);
        fflush(stdout);
      }
    }
    if (i >= 0) {
      if (idxVivo >= 0 && i != idxVivo) {
        printf("[player] catalogo remontou: %s saiu de %d para %d\n", itemFixo.imdb, idxVivo, i);
        fflush(stdout);
      }
      idxVivo = i;
      return i;
    }
  }
  return idx;
}
static int ehCanal(void) { return canalSessao; }
// Canal HLS passa pelo turbo (liveturbo.h) onde ele existe; o resto segue como veio.
static const char *fonteDoCanal(const char *url) {
  static char local[96];
  // Conta de uma tela so: duas conexoes derrubam o canal.
  if (!ehCanal() || !liveturbo_disponivel() || xtream_url_limitada(url)) { liveturbo_parar(); return url; }
  liveturbo_definir_cabecalhos(video_cabecalhos());
  return liveturbo_resolver(url, local, sizeof local);
}
// A MARCA DO DTS da faixa que esta tocando (DTS, DTS-HD, DTS:X), ou -1. Aparece
// em todo estado do DTS — a TV tocando sozinha, o app convertendo, a conversao
// desligada ou falha (dono, 06/10: "a badge do DTS ... quando for ativado ou
// quando nao for"). O DTS e da FONTE; o estado so diz como ele chega, e isso
// vai na ilha e nas Informacoes.
static int marcaDtsAtual(void) {
  int e = video_dts_estado();
  if (e == VIDEO_DTS_NENHUM) return -1;
  switch (video_faixa_dts(video_audio(video_audio_atual()))) {
    case 3: return FMT_DTSX;
    case 2: return FMT_DTSHD;
    default: return FMT_DTS;   // convertendo, a faixa vem do FFmpeg como "dts"
  }
}
// CODEC E CANAIS DA FAIXA TOCANDO ("E-AC-3 5.1 Atmos", "DTS-HD MA 5.1", #293),
// ou "" quando o codec e desconhecido (some em vez de chutar). Calculado na
// TROCA de faixa (indice, codec, canais, estado do receptor), nunca por quadro.
// Com o audio indo em bitstream para o receptor (Android), acrescenta o
// "receptor", discreto.
int player_audio_superficie(void) {
  const VideoFaixa *f = video_audio(video_audio_atual());
  int g = cacheboost_ganho_estado();
  int pt = g == CB_GANHO_PASSTHROUGH ? 1 : (g == CB_GANHO_PCM ? 0 : -1);
  if (!f) return AUDIO_SUP_DESCONHECIDA;
  {
    int atmos = (f->rotulo[0] && strstr(f->rotulo, "Atmos") != NULL) ||
                audioinfo_codec_atmos(f->codec);
    int matCapaz = (f->canais >= 6 || atmos);
    return audioesc_negociar_superficie(pt, f->codec, f->rotulo, f->canais, atmos, matCapaz);
  }
}

const char *player_audio_superficie_nome(void) {
  return audioinfo_superficie_nome(player_audio_superficie());
}

static void audioOsdMontar(int comAtmos, const VideoFaixa *f, int sup, char *txt, size_t nTxt) {
  int atmos;
  txt[0] = 0;
  if (!f) return;
  atmos = comAtmos && ((f->rotulo[0] && strstr(f->rotulo, "Atmos") != NULL) ||
                       audioinfo_codec_atmos(f->codec));
  if (sup != AUDIO_SUP_DESCONHECIDA)
    audioinfo_superficie_texto(sup, f->codec, f->canais, atmos, txt, nTxt);
  else
    audioinfo_texto(f->codec, f->canais, atmos, txt, nTxt);
}
static const char *textoAudioAtual(void) {
  static char txt[56], chave[96];
  const VideoFaixa *f = video_audio(video_audio_atual());
  int sup = player_audio_superficie();
  char k[sizeof chave];
  snprintf(k, sizeof k, "%d|%s|%d|%d|%s", video_audio_atual(), f ? f->codec : "", f ? f->canais : 0, sup,
           f ? f->rotulo : "");
  if (strcmp(k, chave)) {
    memcpy(chave, k, sizeof chave);
    audioOsdMontar(1, f, sup, txt, sizeof txt);
  }
  return txt;
}
// IDIOMA E CANAIS DA FAIXA TOCANDO, o texto da fileira de formato ("Inglês
// 5.1"), com o CODEC no meio quando o dono quer (Ajustes > Mostrar o codec do
// audio, ligado de fabrica): "Inglês · E-AC-3 5.1 Atmos". O idioma vem da
// etiqueta do arquivo ("und" e vazio ficam de fora); "" sem nenhum dos dois.
static const char *rotuloAudioOsd(void) {
  static char txt[112], chave[176];
  const VideoFaixa *f = video_audio(video_audio_atual());
  int sup = player_audio_superficie();
  int atmos = video_tem_atmos();
  char cod[56];
  char k[sizeof chave];
  if (ajustes_plr_codec()) audioOsdMontar(!atmos, f, sup, cod, sizeof cod);
  else cod[0] = 0;
  snprintf(k, sizeof k, "%d|%s|%d|%d|%d|%d|%s", video_audio_atual(), f ? f->idioma : "", f ? f->canais : 0, sup,
           ajustes_idioma(), atmos, cod);
  if (strcmp(k, chave)) {
    const char *nome = (f && f->idioma[0] && strcasecmp(f->idioma, "und")) ? i18n(ling_nome(f->idioma)) : "";
    const char *ch = f ? audioinfo_canais(f->canais) : "";
    const char *supN = audioinfo_superficie_nome(sup);
    memcpy(chave, k, sizeof chave);
    if (cod[0]) snprintf(txt, sizeof txt, "%s%s%s", nome, nome[0] ? " \xc2\xb7 " : "", cod);
    else {
      snprintf(txt, sizeof txt, "%s%s%s", nome, nome[0] && ch[0] ? " " : "", ch);
      if (txt[0] && supN[0]) {
        size_t n = strlen(txt);
        snprintf(txt + n, sizeof txt - n, " \xc2\xb7 %s", supN);
      }
    }
  }
  return txt;
}
// A linha de formato do OSD (F11-02) diz so idioma e canais: "Inglês 5.1". O codec
// segue na fileira de marcas, na de pílulas e em Informações de reprodução.
static const char *rotuloAudioLinha(void) {
  static char txt[80], chave[64];
  const VideoFaixa *f = video_audio(video_audio_atual());
  char k[sizeof chave];
  snprintf(k, sizeof k, "%d|%s|%d|%d", video_audio_atual(), f ? f->idioma : "", f ? f->canais : 0, ajustes_idioma());
  if (strcmp(k, chave)) {
    const char *nome = (f && f->idioma[0] && strcasecmp(f->idioma, "und")) ? i18n(ling_nome(f->idioma)) : "";
    const char *ch = f ? audioinfo_canais(f->canais) : "";
    memcpy(chave, k, sizeof chave);
    snprintf(txt, sizeof txt, "%s%s%s", nome, nome[0] && ch[0] ? " " : "", ch);
  }
  return txt;
}
const char *player_id_canal(void) { return canalSessao ? itemCanal.imdb : ""; }
const char *player_tipo_canal(void) { return canalSessao ? itemCanal.tipo : ""; }

// Programa do canal no ar: a XMLTV (epgIdx) ou, num canal Xtream que nao
// casou nela, a grade curta do painel (#158). xtepg_passo aqui porque o guia,
// que o chama por quadro, pode nem estar aberto com o canal em tela cheia.
static int pAgora(int epgIdx, time_t t, EpgProg *p) {
  const char *id = player_id_canal();
  // O guia primeiro: cascata de casamento + fuso da fonte (M6).
  if (guia_programa_agora(id, t, p)) return 1;
  if (epgIdx >= 0) return epg_agora(epgIdx, t, p);
  if (!xtream_e_id(id)) return 0;
  xtepg_querer(id);
  xtepg_passo();
  return xtepg_agora(id, t, p);
}
static int pProximo(int epgIdx, time_t t, int k, EpgProg *p) {
  const char *id = player_id_canal();
  if (guia_programa_proximo(id, t, k, p)) return 1;
  if (epgIdx >= 0) return epg_proximo(epgIdx, t, k, p);
  return xtream_e_id(id) && xtepg_proximo(id, t, k, p);
}
// Marcacao deterministica para quem JA SABE que e canal (o guia): cobre a
// janela em que uma republicacao cai entre o cat_acrescentar e o player_abrir
// — o item no indice ja pode ser outro quando player_abrir le.
void player_marcar_canal(const CatItem *it) {
  if (!it) return;
  canalSessao = 1;
  itemCanal = *it;
}
// "38 min" / "1 h 5 min" do catalogo -> segundos (0 = nao deu para ler). So
// serve de ESCALA para o marcador de um episodio vizinho (credfonte.h).
static double duracaoTexto(const char *s) {
  int h = 0, m = 0; const char *p = s ? s : "";
  while (*p) {
    if (*p >= '0' && *p <= '9') {
      int v = 0; while (*p >= '0' && *p <= '9') v = v * 10 + (*p++ - '0');
      while (*p == ' ') p++;
      if (*p == 'h' || *p == 'H') h = v; else m = v;
    } else p++;
  }
  return (double)(h * 60 + m) * 60.0;
}
static int credFonteAtual;
static int retomadaAplicada, retomarPct;
static PlrRecuperacao recuperacao;
#ifdef NV_SHOT_HOOKS
// Capturas (Fluxo 02): o ponto de retomada que esta abertura vai aplicar (%%
// do episodio; 0 = do inicio). So le.
int player_shot_retomada_pct(void) { return retomarPct; }
#endif
static double retomarFonteSeg = -1.0;
// O ponto salvo passou do fim da fonte atual, que por isso tocou do inicio.
// Vale ate uma fonte aplicar a retomada ou a sessao acabar.
static int pontoRecusado;
static double pontoRecusadoSeg;   // o maior ponto recusado enquanto a guarda vale
// PONTO PELA LEGENDA (pontofalas.h): desligado de fabrica, liga so com o arquivo
// "ponto_legenda" na pasta de dados. Desligado, nada abaixo existe.
static int pfTroca;      // a fonte nova ainda nao teve o ponto resolvido
static int pfSegurando;  // o video espera pausado pela resposta
static int pfDevolver;   // a busca tirou o filme da espera: sem destino, o ponto ainda e devido
static int pfDevido;     // a espera acabou sem aplicar o ponto: aplicar ja, sem novo prazo
static void pfAbrir(void);
static void pfEntrar(const char *url);
static void pfSair(void);
static void pfFechar(void);
static int pfPontoPronto(double d);
static void pfCancelar(void);
static double pfIntervir(void);
static void pfPasso(double folga);
#ifdef NV_SHOT_HOOKS
// Capturas: o ponto (s) do arquivo que a fonte desta abertura vai buscar (-1 = nenhum).
double player_shot_retomada_fonte(void) { return retomarFonteSeg; }
#endif
// BASE DO VISTO (#205): o registro do ponto retomado, lido UMA vez por episodio
// (baseT/baseE) e nunca no fechamento — reler contaria de novo o que a
// suspensao (player_suspender) ja gravou. baseDur 0 = retomada so pelo
// percentual, sem registro local (Trakt): vale basePct, como antes da #205.
static double basePos, baseDur;
static int basePct, baseTocou, baseT = -1, baseE = -1;
static int epT, epE, pedFontes, pedSense, erroFonte, pedProxT, pedProxE;
// Sinopse do episodio em exibicao (do catalogo); vazia se ele nao a trouxe,
// e ai a pausa usa a da serie.
static const char *sinopseEpisodioAtual(void) {
  int ix = idxAtual();
  if (epE <= 0) return "";
  for (int i = 0; i < cat_n_episodios(ix); i++) {
    const CatEp *ep = cat_episodio(ix, i);
    if (ep && ep->temporada == epT && ep->episodio == epE) return ep->sinopse;
  }
  return "";
}

static int itemTipoCerto(void) {
  return temFixo && (!strcmp(itemFixo.tipo, "movie") || !strcmp(itemFixo.tipo, "series"));
}

static void identidadeFonteAberta(void) {
  char base[64];
#ifdef NV_TPK
  if (comVideo && !ehCanal()) {
    const Stream *fonte = stream_atual() >= 0 ? stream_item(stream_atual()) : NULL;
    const CatItem *titulo = item();
    char identificador[64] = "";
    tbburn_hdr_fonte(fonte && (badges_fonte_hdr_marca(fonte->badges) >= 0 || fonte->dolbyVision));
    tbburn_fonte(video_url_atual(), fonte ? (fonte->hashTorrent[0] ? fonte->hashTorrent : fonte->infoHash) : "",
                 fonte ? fonte->arquivo : "", fonte ? fonte->tamanhoBytes : 0);
    if (titulo) legmem_id_titulo(titulo->imdb[0] ? titulo->imdb : titulo->titulo, identificador, sizeof identificador);
    tbburn_titulo(identificador);
  }
#endif
  idbase_copiar(temFixo ? itemFixo.imdb : "", base, sizeof base);
  // Uma fonte ja aberta para o titulo sem episodio nao vira outro video
  // quando o /meta descobre que e serie. So uma nova fonte limpa esta prova.
  fonteSemEpisodio = comVideo && temFixo && !itemTipoCerto() &&
                     base[0] && stream_lista_do_alvo(base);
}

static int atualizarTipoItem(void) {
  unsigned revisao;
  int mudou = 0;
  if (!temFixo || canalSessao || !itemFixo.imdb[0] || itemTipoCerto() ||
      !nv_perfil_sessao_travar(nv_perfil_sessao_ler())) return 0;
  // A identidade so muda com esta trava presa.
  if (!itemIdentidadeAtual()) { nv_perfil_sessao_destravar(); return 0; }
  revisao = cat_revisao_itens();
  if (!itemTipoConsultado || revisao != itemTipoRevisao) {
    itemTipoConsultado = 1; itemTipoRevisao = revisao;
    itemTipoConfirmado[0] = 0;
    cat_tipo_confirmado_por_id(itemFixo.imdb, itemTipoConfirmado, sizeof itemTipoConfirmado);
  }
  if (itemTipoConfirmado[0] &&
      (strcmp(itemTipoConfirmado, "series") ||
       (epPedidoT >= 0 && epPedidoE > 0 && !fonteSemEpisodio))) {
    // Pedido de episodio nao vira filme. Uma copia movie do mesmo id e a
    // colisao do Cinemeta (#524), e adotá-la apagava T/E e gravava o filme.
    if (!strcmp(itemTipoConfirmado, "movie") &&
        epPedidoT >= 0 && epPedidoE > 0 && !fonteSemEpisodio) {
      nv_perfil_sessao_destravar();
      return 0;
    }
    // O retrato continua sendo o da abertura. Nunca copiar nome, arte,
    // progresso ou URL de uma republicacao da home para a sessao tocando.
    snprintf(itemFixo.tipo, sizeof itemFixo.tipo, "%s", itemTipoConfirmado);
    mudou = 1;
  }
  nv_perfil_sessao_destravar();
  return mudou;
}

static void atualizarIdentidade(void) {
  if (atualizarTipoItem()) player_definir_episodio(epPedidoT, epPedidoE);
}

// SESSAO PASSIVA (Minha noite, minhanoite.h): aberta sem a pessoa escolher o
// titulo. Enquanto durar, a sessao nao tem identidade para progresso, visto,
// scrobble nem atividade — identidadeValida() e o portao de todos eles.
static int sessaoPassiva, sessaoMinhaNoite;
static int proxPassiva;
static int passivaPct, passivaT, passivaE;
static int identidadeValida(void) {
  return temFixo && !sessaoPassiva && itemIdentidadeAtual() &&
         (!strcmp(itemFixo.tipo, "movie") ||
          (!strcmp(itemFixo.tipo, "series") && epPedidoT >= 0 && epPedidoE > 0 && epT >= 0 && epE > 0));
}
// A faixa de audio escolhida a mao vale para ESTE titulo (o filme, ou a serie
// inteira: os outros episodios tambem) (audioescolha.h): troca de fonte,
// reabertura e proximo episodio mantem, outro titulo esquece.
static void audioTitulo(void) {
  const CatItem *c = item();
  if (!c) { audioesc_titulo(""); return; }
  audioesc_titulo(c->imdb[0] ? c->imdb : c->titulo);
}
static int trocaEpisodio, episodioPedidoMarcado, confirmacaoTransporteRetida;
static Uint32 episodioPedidoEm, recarregarPedidoEm;
static int recarregarPedidoMarcado;
static void inicioAvancou(double segundos);
static void medirAssistido(void) {
  double m = monoSeg(), p = video_pos();
  int ok = fontePrincipal() && video_ativo() && video_pronto() && video_tocando() &&
           !video_bufferando_ms() && !video_falhou() && !scrubbing &&
           !esperandoFonte && !erroFonte && retomadaAplicada;
  double dm = m - assistidoMono, dp = p - assistidoPos;
  // Exige avanco do pipeline e limita pelo monotono: seek nao acrescenta
  // horas, relogio parado nao conta e uma pausa longa nao vira reproducao.
  if (ok && assistidoAmostra && dm > 0 && dm <= 2.0) {
    // currentTime da LG chega em degraus (~200 ms). Mantem a amostra ate
    // andar: somar so o ultimo quadro perderia quase todo o tempo real.
    if (dp == 0) return;
    // Segundos de MIDIA: a 1,5x o titulo inteiro passa em 2/3 do relogio, e
    // quem viu assim viu tudo. O teto e a maior velocidade que o app oferece.
    if (dp > 0 && dp <= dm * 4.0 + 0.5) {
      assistidoSeg += fmin(dm * VEL_LISTA[VEL_N - 1] / 100.0, dp);
      inicioAvancou(dm);
    }
  }
  assistidoMono = m; assistidoPos = p; assistidoAmostra = ok;
}
// Dentro de player_abrir: o episodio ainda e o do progresso, nao o que vai
// tocar. Ver a nota la — segura a invalidacao da lista de fontes (#101).
static int abrindoSessao;
// Identidade Trakt escolhida uma vez por abertura. O par exibido continua a
// servir ao addon/Simkl/estado local; TVDB serve apenas ao Trakt quando a lista
// final de episodios provou a correspondencia.
static TraktScrobbleAlvo scrobbleAlvo;
static int scrobbleAlvoPronto;
static int scrobbleTvdbCapturado;
static int pedGuia, pedZap, pedGuiaCheio;   // pedidos de canal: overlay do guia / CH+/-
// OSD PROPRIO DO CANAL AO VIVO (aovivo.h). O zapping acumula toques e so pede a
// troca depois do debounce; `pedZap` passa a ser um DESLOCAMENTO (pode ser 3 ou
// -2), 0 = nenhum. `pedRecarregar` refaz a busca de fonte do mesmo canal.
static AoVivoZap zapEst;
static AoVivoGesto avGesto;    // tocar ou segurar; atravessa a troca de canal
static float bannerAV;         // 0..1, a entrada do banner do zapping
static int botaoAV, infoAV, pedRecarregar, pedUltimo;
static LtvDigitos digitosCanal;   // numero digitado na Live TV (M7)
static int pedNumero;
static int avErroFoco;   // o botao em foco no modal do erro do canal
// ATRAS DO AO VIVO (29/09/2026). Canal com janela de tempo (DVR do provedor)
// pausa; quem pausa fica atras da transmissao, e o OSD diz quanto e oferece
// "Voltar ao vivo". A conta NAO e `duracao - posicao` crua: na borda do ao vivo
// o pipeline ja fica uns segundos atras (a latencia do HLS), e isso nao e
// atraso de quem assiste. `avLat0` e essa folga, medida na primeira leitura
// tocando; atraso = (duracao - posicao) - avLat0. Pausado, o pipeline para de
// andar (a duracao pode nao crescer), entao o atraso e o da hora da pausa mais
// o relogio desde ela (`avPausaDesde`).
static double avLat0 = -1.0, avAtraso;
static Uint32 avPausaDesde;
// TIMESHIFT LOCAL (timeshift_regras.h): o canal que passa pelo proxy de TS e
// gravado no pendrive, e o player REABRE a mesma sessao N segundos atras
// (proxyts_timeshift_url). `avTsAtrasoS` e o atraso da conexao aberta agora.
static int avTsAtrasoS;
// A pessoa pausou ou voltou nesta sessao: se a gravacao falhar, o player
// reabre o ao vivo em vez de ficar parado (avRelogioAoVivo).
static int avTsUsado;
// O canal no ar ja teve janela gravada: so entao a falta dela e uma falha, e
// nao o comeco da gravacao.
static int avTsGravou;
// A pasta da gravacao: NUVIO_TIMESHIFT_DIR (teste no PC) ou o pendrive que o
// cache USB ja achou (p2pmotor). 0 = sem disco gravavel.
static int avTsPasta(char *out, size_t n) {
#if defined(__EMSCRIPTEN__) || defined(_WIN32)
  (void)out; (void)n;
  return 0;
#else
  const char *e = getenv("NUVIO_TIMESHIFT_DIR");
  char vol[700];
  if (e && e[0]) return snprintf(out, n, "%s", e) < (int)n;
  // O pendrive vem da sonda do cache USB, mas sem exigir o P2P ligado (#820).
  if (!p2pmotor_usb_volume(vol, sizeof vol)) return 0;
  if (snprintf(out, n, "%s/nuvio-timeshift", vol) >= (int)n) return 0;
  // Criar aqui: a sonda de avTsArmar mede a pasta, e num pendrive novo ela so
  // nasceria na gravacao que a sonda acabava de recusar.
  return mkdir(out, 0755) == 0 || errno == EEXIST;
#endif
}
// Estado USB de timeshift para aviso no OSD ao vivo
static int avTsUsbEstado;
static char avTsUsbAviso[96];

// Antes de cada abertura: diz ao proxy onde gravar ("" = nao grava).
static void avTsArmar(int canal) {
  char d[700] = "";
  avTsAtrasoS = 0; avTsUsado = avTsGravou = 0;
  avTsUsbEstado = USB_TS_DESLIGADO;
  avTsUsbAviso[0] = 0;
  proxyts_timeshift_segurar(0);
  if (!canal || !ajustes_timeshift_local()) {
    proxyts_definir_timeshift("");
    return;
  }
  if (!avTsPasta(d, sizeof d) || !d[0]) {
    P2pmUsbInfo ui;
    memset(&ui, 0, sizeof ui);
    p2pmotor_usb_info(&ui);
    if (ui.motivo == P2PM_USB_READONLY || (ui.caminho[0] && !ui.gravavel)) {
      avTsUsbEstado = USB_TS_SOMENTE_LEITURA;
      snprintf(avTsUsbAviso, sizeof avTsUsbAviso, "%s",
               i18n("USB somente leitura: gravação do timeshift bloqueada"));
    } else if (ui.estado == 1 && ui.livre > 0 && ui.livre < 256ULL * 1024ULL * 1024ULL) {
      avTsUsbEstado = USB_TS_SEM_ESPACO;
      snprintf(avTsUsbAviso, sizeof avTsUsbAviso, "%s",
               i18n("USB sem espaço suficiente para timeshift local"));
    } else {
      avTsUsbEstado = USB_TS_SEM_DISCO;
      snprintf(avTsUsbAviso, sizeof avTsUsbAviso, "%s",
               i18n("USB ausente: conecte um pendrive para pausar a TV"));
    }
    d[0] = 0;
  } else {
    int (*fnUsb)(const char *, const char *, char *, size_t, int *) = usbsonda_estado_timeshift;
    if (fnUsb) {
      int livre = -1;
      int st = fnUsb(NULL, d, NULL, 0, &livre);
      avTsUsbEstado = st;
      if (st == USB_TS_SEM_DISCO) {
        snprintf(avTsUsbAviso, sizeof avTsUsbAviso, "%s",
                 i18n("USB ausente: conecte um pendrive para pausar a TV"));
        d[0] = 0;
      } else if (st == USB_TS_SOMENTE_LEITURA) {
        snprintf(avTsUsbAviso, sizeof avTsUsbAviso, "%s",
                 i18n("USB somente leitura: gravação do timeshift bloqueada"));
        d[0] = 0;
      } else if (st == USB_TS_SEM_ESPACO) {
        snprintf(avTsUsbAviso, sizeof avTsUsbAviso, "%s",
                 i18n("USB sem espaço suficiente para timeshift local"));
        d[0] = 0;
      }
    } else {
      avTsUsbEstado = USB_TS_PRONTO;
    }
  }
  proxyts_definir_timeshift(d);
}
// Indice EPG do canal no ar, resolvido uma vez por abertura (-2 = sem grade).
static int epgIdx = -1;
static unsigned epgIdxRev;
static void pEpgAtualizar(void) {
  if(epgIdxRev!=epg_revisao()){epgIdxRev=epg_revisao();epgIdx=-1;}
  if(epgIdx==-1) {
    epgIdx=epg_match_canal(player_id_canal(),NULL,itemCanal.titulo);
    if(epgIdx<0) {
      int estadoFonte=epg_canal_estado(player_id_canal());
      if(estadoFonte==EPG_PRONTO || estadoFonte==EPG_FALHOU)epgIdx=-2;
    }
  }
}
// Diagnostico da janela do cartao de proximo episodio. Zerados a cada episodio
// por player_definir_episodio: um `static int` dentro da funcao registraria a
// PRIMEIRA reproducao da sessao e ficaria mudo em todas as outras — que e
// justamente quando o relato acontece.
static int credAvisado, credFimAvisado, semProxAvisado, juntosDiarioFeito;
static double credAvisadoEm, credAvisadoDur;
// 2.0.1, "o Proximo apareceu no meio do episodio". Zerados a cada ABERTURA, e
// nao a cada episodio: a mesma copia reaberta por outra fonte e outra duracao.
//   duracaoReal    o pipeline ja disse a duracao DESTE video. Ate la duracaoSeg
//                  e a minutagem do catalogo ou os 114 min de reserva, e decidir
//                  com ela e decidir com numero inventado.
//   durCurtaAvisado/durPassouAvisado   uma linha de log cada, por reproducao.
static int duracaoReal, durCurtaAvisado, durPassouAvisado;
static void inicioAvancou(double segundos) {
  if (!playinicio_observando(&inicioPlay) || !duracaoReal || duracaoSeg < 120.0) return;
  if (playinicio_avanco(&inicioPlay, SDL_GetTicks(), segundos) && !inicioPlay.desmentido)
    playhistorico_resultado(1);
}
// Sem avanco somado (video curto ou sem duracao) a "destrava" nunca viria: so a
// linha "parada".
static void inicioParada(Uint32 agora) {
  if (duracaoReal && duracaoSeg >= 120.0) playinicio_parada(&inicioPlay, agora);
  else playinicio_parada_aviso(&inicioPlay, agora);
}
static int concluiuAgora(double cred);
static double duracaoCatalogo(void);
static int duracaoNaoEDoTitulo(void);
// O AVISO DE DOIS MINUTOS (C9, 30/12): fora de cache, o debrid entrega um video
// de 120 s. As guardas de "menos de 120 s" nao o pegam.
#define PLR_AVISO_MAX_S 125.0
static int introIdx=-1, introT=-1, introE=-1;
// Com que id o TheIntroDB foi perguntado (0 = imdb). Muda quando o TMDB do
// episodio chega depois da abertura (2.0.3): pede de novo por tmdb_id.
static long introTmdb;

// O EPISODIO TOCANDO NO TMDB, quando o fio de episodios o confirmou
// (CatEp.tmdbSerie/tmdbT/tmdbE). Filme: o id do item. 0 = nao se sabe.
static long tmdbDoTocando(int *tt, int *te) {
  const CatItem *c = item();
  *tt = *te = 0;
  if (!c) return 0;
  if (epE <= 0) return c->tmdb > 0 ? c->tmdb : 0;
  for (int ix = idxAtual(), i = 0; i < cat_n_episodios(ix); i++) {
    const CatEp *ep = cat_episodio(ix, i);
    if (ep && ep->temporada == epT && ep->episodio == epE) {
      if (ep->tmdbSerie > 0 && ep->tmdbT >= 0 && ep->tmdbE > 0) {
        *tt = ep->tmdbT; *te = ep->tmdbE; return ep->tmdbSerie;
      }
      return 0;
    }
  }
  return 0;
}

static void alvoStream(char *dst, unsigned tam);

// #494: diario local de marcadores pulados (AniSkip / TheIntroDB).
// `ini` e a posicao onde o trecho comecou a ser pulado (posSeg antes do seek);
// `intro_botao_visivel` devolve o FIM do marcador, nao o inicio — reutiliza-lo
// como saida aqui zerava a linha inteira (fimMs <= iniMs descarta).
static void contribAoPular(int tipo, double fim, int manual) {
  const CatItem *ci = item();
  double ini = posSeg;
  if (!ci || !ci->imdb[0]) return;
  // Para a contribuicao vale o marcador inteiro, nao o restante que faltava
  // quando a pessoa apertou o botao: a API valida a duracao minima do trecho.
  double iniMarcado = 0.0, fimMarcado = 0.0, fimBrutoMarcado = 0.0;
  int tipoMarcado = 0, marcadorArquivo = 0, fimMarcadorArquivo = 0, usarMarcador = 0;
  IntroAlvoAni alvoAni;
  if (intro_ativo_contrib(posSeg, &iniMarcado, &fimMarcado, &tipoMarcado,
                         &marcadorArquivo, &fimMarcadorArquivo, &fimBrutoMarcado, &alvoAni) &&
      tipoMarcado == tipo) {
    ini = iniMarcado;
    fim = fimMarcado;   // 0 e significativo: creditos/previa ate o fim da obra
    usarMarcador = 1;
  }
  double iniEnvio = ini, fimEnvio = fim, fimBrutoEnvio = usarMarcador ? fimBrutoMarcado : fim;
  double durEnvio = duracaoReal && duracaoSeg > 1.0 ? duracaoSeg : duracaoCatalogo();
  // Filmes/episodios em partes: posSeg e um marcador exato do arquivo usam o
  // relogio da parte; um marcador da rede ja esta no relogio da obra inteira e
  // nao pode ser deslocado de novo. A duracao enviada e sempre a da obra.
  { char alvo[64];
    double vi = 0.0, vf = 0.0, vd = 0.0, vd2 = 0.0, vb = 0.0, vd3 = 0.0;
    double fimRelogio = fim > 0.0 ? fim : duracaoSeg;
    double fimBrutoRelogio = fimBrutoMarcado > 0.0 ? fimBrutoMarcado : duracaoSeg;
    alvoStream(alvo, sizeof alvo);
    if (alvo[0] &&
        partes_virtual(alvo, ini, duracaoSeg, duracaoCatalogo(), &vi, &vd, NULL) &&
        partes_virtual(alvo, fimRelogio, duracaoSeg, duracaoCatalogo(), &vf, &vd2, NULL)) {
      durEnvio = vd;
      if (!usarMarcador || marcadorArquivo) {
        iniEnvio = vi;
      }
      if (!usarMarcador || fimMarcadorArquivo) {
        // fim 0 no relogio do arquivo e o fim DESTA parte (`vf`, calculado
        // com duracaoSeg), nao o fim das partes seguintes.
        fimEnvio = vf;
      } else if (fim <= 0.0) {
        // Ja no relogio da obra inteira, fim 0 e o fim da obra.
        fimEnvio = vd;
      }
      if (usarMarcador &&
          partes_virtual(alvo, fimBrutoRelogio, duracaoSeg, duracaoCatalogo(), &vb, &vd3, NULL)) {
        if (marcadorArquivo) fimBrutoEnvio = vb;
        else if (fimBrutoMarcado <= 0.0) fimBrutoEnvio = vd3;
      }
    }
  }
  // O limite emprestado da previa pode ter sido escolhido comparando relogios
  // diferentes. Projetado, ele nao pode terminar antes do inicio dos creditos.
  // Se o proprio marcador tem fim explicito, esse fim ainda e confiavel; se vai
  // ate o fim, nao ha como separar a previa e enviar seria dado errado.
  if (usarMarcador && (fimMarcado != fimBrutoMarcado || fimMarcadorArquivo != marcadorArquivo) &&
      !(fimEnvio > iniEnvio)) {
    if (fimBrutoMarcado <= 0.0) return;
    fimEnvio = fimBrutoEnvio;
  }
  if (fimEnvio <= 0.0 && durEnvio > iniEnvio) fimEnvio = durEnvio;
  if (!(fimEnvio > iniEnvio)) return;
  intro_contrib_registrar(ci->imdb, tipo, (int)(iniEnvio * 1000.0), (int)(fimEnvio * 1000.0));
  if (!manual || !ajustes_intro_envio() || contribDialogo ||
      tipo < INTRO_ABERTURA || tipo > INTRO_PREVIA) return;
  memset(&contribPend, 0, sizeof contribPend);
  // O id do catalogo pode embutir o episodio ("tt1:1:2", "kitsu:12:5").
  // Para anime o prefixo faz parte do id; o corte e no SEGUNDO ':'.
  int animeId = !strncmp(ci->imdb, "kitsu:", 6) || !strncmp(ci->imdb, "mal:", 4);
  const char *c0 = animeId ? strchr(ci->imdb, ':') + 1 : ci->imdb;
  int nId = (int)(c0 - ci->imdb) + (int)strcspn(c0, ":");
  if (nId >= (int)sizeof contribPend.imdb) nId = (int)sizeof contribPend.imdb - 1;
  memcpy(contribPend.imdb, ci->imdb, (size_t)nId);
  int tt = 0, te = 0;
  contribPend.tmdb = tmdbDoTocando(&tt, &te);
  contribPend.temporada = tt > 0 || te > 0 ? tt : epT;
  contribPend.episodio = tt > 0 || te > 0 ? te : epE;
  contribPend.imdbT = epT;
  contribPend.imdbE = epE;
  contribPend.tipo = tipo;
  contribPend.iniMs = (int)(iniEnvio * 1000.0);
  contribPend.fimMs = (int)(fimEnvio * 1000.0);
  // AniSkip exige episodeLength e o TheIntroDB a usa para reconhecer o
  // corte. A duracao real do pipeline vence; a minutagem do catalogo e a
  // aproximacao documentada quando o pipeline ainda nao respondeu.
  contribPend.durMs = durEnvio > 1.0 ? (int)(durEnvio * 1000.0) : 0;
  if (!intro_contrib_pode(&contribPend)) return;
  contribAlvo = usarMarcador ? alvoAni : (IntroAlvoAni){0};
  contribModo = CONTRIB_MODO_ENVIO;
  contribDialogo = 1;
  contribBotao = 1;   // a resposta segura e o foco inicial: nao enviar por acidente
  contribDesde = SDL_GetTicks();
}

// Controle e ponteiro consomem a mesma pergunta uma unica vez. Uma troca
// de marcador nunca deve transferir a autorizacao ao novo vencedor.
static void contribResponder(int enviar) {
  if (!contribDialogo) return;
  int modo = contribModo;
  contribDialogo = 0;
  if (!enviar) return;
  int ok = -1;
  if (ajustes_intro_envio() && SDL_GetTicks() - contribDesde <= CONTRIB_PRAZO_MS &&
      (modo != CONTRIB_MODO_VOTO || (contribPerfilVoto == perfis_ativo() &&
                                    contribIdentidadeVoto == perfis_identidade_geracao())) &&
      (!contribAlvo.skipId[0] || intro_confirmar_aniskip(&contribAlvo))) {
    if (modo == CONTRIB_MODO_VOTO)
      ok = intro_voto_aniskip_enviar(&contribAlvo, contribPerfilVoto, INTRO_VOTO_NEGATIVO);
    else
      ok = intro_contrib_enviar(&contribPend);
  }
  if (modo == CONTRIB_MODO_VOTO) {
    player_toast_ex(i18n(ok > 0 ? "Obrigado pelo voto" :
                      ok == 0 ? "Este marcador já está na fila" :
                      "Não foi possível agora. Tente novamente."), 2600,
                    ok > 0 ? "aj_check" : ok == 0 ? "aj_info" : "aj_triangle-alert",
                    ok > 0 ? PLR_TOM_FEITO : ok == 0 ? PLR_TOM_INFO : PLR_TOM_FALHA);
    return;
  }
  player_toast_ex(i18n(ok > 0 ? "Marcador na fila de envio" :
                    ok == 0 ? "Este marcador já está na fila" :
                    "Não foi possível agora. Tente novamente."), 2600,
                  ok > 0 ? "aj_send" : ok == 0 ? "aj_info" : "aj_triangle-alert",
                  ok > 0 ? PLR_TOM_FEITO : ok == 0 ? PLR_TOM_INFO : PLR_TOM_FALHA);
}

static double retomarSeg;
#if defined(NV_ANDROID) || defined(NV_WEBOS) || defined(NV_TPK) || defined(NV_NATIVE_SEEK_TEST) || defined(NV_APPLE_AVPLAYER) || defined(NV_DESKTOP_MPV)
static int retomadaNaPreparacao;
#endif
// "Assistir do comeco" (issue #46): trava da sessao, armada por
// player_do_inicio depois de player_abrir. Tem de sobreviver as CHAMADAS
// REPETIDAS de player_definir_episodio — uma delas dispara quando o nome do
// episodio chega tarde (player_atualizar) e reatribuiria retomarPct.
static int semRetomada;
int player_indice(void) { return idxAtual(); }
const char *player_linha_episodio(void) { return linhaEp; }
int  player_pediu_guia(void) { int v = pedGuia; pedGuia = 0; return v; }
int  player_pediu_guia_cheio(void) { int v = pedGuiaCheio; pedGuiaCheio = 0; return v; }
static int pedMarcarCena;
int  player_pediu_marcar_cena(void) { int v = pedMarcarCena; pedMarcarCena = 0; return v; }
// Total a andar: o que o app ainda nao leu mais a sequencia no debounce.
static int avZapSalto(void) { return pedZap + zapEst.pend; }
// Com a sequencia ainda aberta o pedido espera por ela: abrir o canal agora
// zeraria os toques que o banner ja somou.
int  player_pediu_zap(void)  { int v = pedZap; if (aberto && zapEst.pend) return 0; pedZap = 0; return v; }
int  player_pediu_recarregar(void) { int v = pedRecarregar; pedRecarregar = 0; return v; }
int  player_pediu_ultimo(void) { int v = pedUltimo; pedUltimo = 0; return v; }
int  player_pediu_numero(void) { int v = pedNumero; pedNumero = 0; return v; }
const char *player_titulo_canal(void) { return itemCanal.titulo; }
void player_episodio_atual(int *t, int *e) { *t = epT; *e = epE; }
int player_engasgos(int *minutos) {
  if (minutos) *minutos = (int)(PLR_ENGASGO_JANELA_MS / 60000u);
  return ehCanal() ? 0 : engasgosRecentes(SDL_GetTicks());
}
// O dono avancou na mao (Comecar agora): lembra quanto faltava (credaprende.h).
void player_aprender_creditos(void) {
  const CatItem *c = item();
  if (c && c->imdb[0] && epT >= 0 && epE > 0 && comVideo && video_pronto())
    cred_aprender(c->imdb, duracaoSeg, posSeg, credFonteAtual);
}
// A EXPLICACAO DA ESPERA NA ILHA (#202, inicio.h). app.c diz por quadro, ja
// traduzida, o que a abertura esta esperando; vazio = nada a dizer. Com texto,
// o cartao "Abrindo fonte" ganha uma linha e o OK abre Ajustes > Fontes e
// addons > Escolha da fonte (player_pediu_ajustes_fonte). Transitoria: some
// sozinha quando a abertura acaba, e nunca segura nada.
static char motivoInicio[112];
static int esperaInternet;   // o app segura a mesma fonte ate a internet voltar
void player_espera_internet(int sim) { esperaInternet = sim; }
static int pedAjFonte;
void player_definir_motivo_inicio(const char *texto) {
  snprintf(motivoInicio, sizeof motivoInicio, "%s", texto ? texto : "");
}
void player_pedir_ajustes_fonte(void) { pedAjFonte = 1; }
int player_pediu_ajustes_fonte(void) { int v = pedAjFonte; pedAjFonte = 0; return v; }
Uint32 player_aberto_ha_ms(void) { return aberto && abertoEm ? SDL_GetTicks() - abertoEm : 0; }
int player_pediu_fontes(void) { int p = pedFontes; pedFontes = 0; return p; }
int player_pediu_sense(void) { int p = pedSense; pedSense = 0; return p; }
static int pedFarolAcao;
int player_pediu_farol_acao(void) { int v = pedFarolAcao; pedFarolAcao = 0; return v; }
// FILME EM PARTES: o botao Parte anterior (-1) / Proxima parte (+1) pedido;
// app.c (vigiarPartes) consome e troca de arquivo.
static int pedParte;
int player_pediu_parte(void) { int v = pedParte; pedParte = 0; return v; }
// O FIM DESTE ARQUIVO E DO APP (especial/OVA aberto pela lista: a fileira dos
// arquivos da fonte, partescartao.h): sem o pos-reproducao, sem "o que achou"
// e sem sair sozinho enquanto a fileira esta no ar.
static int fimProprio, partesEofVisivel, partesEofFicar, bloquearPausaQuadro;
void player_fim_proprio(int sim) { fimProprio = sim ? 1 : 0; if (!sim) partesEofVisivel = partesEofFicar = 0; }
// A posicao que o pipeline devolve durante a busca da pessoa (arrasto na
// barra) ou do seek ainda sem confirmacao (.tpk, vooAtivo) e a de ANTES do
// pedido — quem vigia fim de arquivo nao pode decidir por ela (parteNoFim).
int player_buscando(void) {
  return scrubbing
#ifdef NV_TPK
         || vooAtivo
#endif
         ;
}
int player_pediu_proximo(int *t,int *e) {
  if(pedProxT<0||pedProxE<=0)return 0;
  if(t)*t=pedProxT;
  if(e)*e=pedProxE;
  pedProxT=pedProxE=0;return 1;
}
int player_transporte_pedido_pendente(void) {
  return (pedProxT >= 0 && pedProxE > 0) || (!ehCanal() && pedRecarregar);
}
void player_episodio_pedido_liberar(void) {
  if (!pedProxT && !pedProxE) trocaEpisodio = 0;
}
// A regra mora em prox_indice_seguinte (proximo.h), a mesma do cartao.
const CatEp *player_proximo_episodio(void) {
  int n,i;
  const CatEp *base=cat_episodios(idxAtual(),&n);
  if(!base)return NULL;
  i=prox_indice_seguinte(base,n,epT,epE);
  return i>=0?base+i:NULL;
}
// O MOTIVO DO CARTAO DE ERRO (issue #112). O cartao dizia sempre "Nao foi
// possivel abrir a fonte / Abra Fontes para escolher outra opcao" — e para um
// canal sem fonte nenhuma as duas frases sao falsas: nada foi aberto, e a
// folha de Fontes estaria vazia. No log do #112 (Samsung, id 1647) foram oito
// canais seguidos em "nenhuma fonte serve", e o relato e "tela preta". Com o
// motivo, o cartao diz QUEM respondeu o que ("FrostView TV nao tem fonte para
// este canal agora"). Vazio = as frases genericas. Ja traduzido por quem
// chama; txt_linha tenta traduzir de novo, nao acha chave e deixa como esta.
static char erroTitulo[160], erroDica[160];
// A dica e um conselho geral ("tente outra fonte")? Os botoes do cartao ja dizem
// isso, e a F11-24 mostra so a causa e a fonte; a dica fica para o registro.
static int erroDicaGeral;
// FAROL (6B): o erro normalizado do ultimo player_erro_fonte e se a fonte que
// falhou era debrid — o Resolver le os dois ao julgar. Vai junto da falha de
// resolverregra_falha_registrar: limpa junto em player_limpar_erro_fonte.
static FarolErro ultimoFarol;
static int temUltimoFarol, ultimoFarolDebrid;
static uint64_t ultimoFarolAddonId;
static uint64_t farolTentativaSeq, ultimaFonteTentativa, ultimoFarolTentativa;
static uint64_t ultimoFarolSeq;      // seq do anel a que o erro pertence
// A URL da ultima fonte mandada ao pipeline (sem o proxy local) e se ela exigia
// cabecalhos privados: e o que o "Player externo" do Resolver usa (inclusive
// com o player fechado, quando o Resolver abre por Ajustes).
static char ultimaFonteUrl[NV_MEDIA_URL_MAX];
#ifdef NV_ANDROID
static int ultimaFonteTemCabs;
static int ultimaFonteTemItem, ultimaFonteIdx, ultimaFonteEpT, ultimaFonteEpE;
static CatItem ultimaFonteItem;
static uint64_t ultimaFonteIdentidade;
#endif
static void farolTentativaIniciar(void) {
  if (!++farolTentativaSeq) farolTentativaSeq = 1;
  ultimaFonteUrl[0] = 0;
  ultimaFonteTentativa = 0;
#ifdef NV_ANDROID
  ultimaFonteTemCabs = 0;
  ultimaFonteTemItem = 0;
  memset(&ultimaFonteItem, 0, sizeof ultimaFonteItem);
  ultimaFonteIdx = -1;
  ultimaFonteEpT = 0;
  ultimaFonteEpE = 0;
  ultimaFonteIdentidade = 0;
#endif
}
static void farolFonteRegistrar(const char *url, int temCabs) {
  if (!farolTentativaSeq) farolTentativaSeq = 1;
  snprintf(ultimaFonteUrl, sizeof ultimaFonteUrl, "%s", url ? url : "");
#ifdef NV_ANDROID
  ultimaFonteTemCabs = temCabs ? 1 : 0;
  {
    const CatItem *c = item();
    if (c) {
      ultimaFonteItem = *c;
      ultimaFonteTemItem = 1;
    } else {
      memset(&ultimaFonteItem, 0, sizeof ultimaFonteItem);
      ultimaFonteTemItem = 0;
    }
    ultimaFonteIdx = idxAtual();
    ultimaFonteEpT = epT;
    ultimaFonteEpE = epE;
    if (c && !strcmp(c->tipo, "series")) {
      if (ultimaFonteEpT < 0 || (ultimaFonteEpT == 0 && ultimaFonteEpE < 1))
        ultimaFonteEpT = c->temporada > 0 || (c->temporada == 0 && c->episodio > 0) ? c->temporada : 1;
      if (ultimaFonteEpE < 1)
        ultimaFonteEpE = c->episodio > 0 ? c->episodio : 1;
    }
    ultimaFonteIdentidade = itemIdentidade;
  }
#else
  (void)temCabs;
#endif
  ultimaFonteTentativa = (url && url[0]) ? farolTentativaSeq : 0;
}
static void farolErroRegistrar(const FarolErro *fe, int foiDebrid, uint64_t addonId) {
  if (!fe) return;
  ultimoFarol = *fe;
  temUltimoFarol = 1;
  ultimoFarolDebrid = foiDebrid ? 1 : 0;
  ultimoFarolAddonId = addonId;
  ultimoFarolTentativa = farolTentativaSeq;
  // O FE_ERRO_FONTE acaba de ser gravado: a seq corrente marca a sessao a que
  // este erro pertence (farol_sessao_reiniciar descarta erros <= a fronteira).
  ultimoFarolSeq = farolanel_seq();
}

// FAROL (issue 7; PLANO 2.2): o alvo compilado vira (FarolPlat, token do
// backend) — os FE_* nao carregam texto livre, so estes tokens de enum.
#if defined(NV_ANDROID)
#  define NV_FAROL_PLAT FP_ANDROID
#  define NV_FAROL_BACKEND "media3"
#elif defined(NV_TPK)
#  define NV_FAROL_PLAT FP_TIZEN_TPK
#  define NV_FAROL_BACKEND "tpk"
#elif defined(__EMSCRIPTEN__)
#  define NV_FAROL_PLAT FP_TIZEN_WGT
#  define NV_FAROL_BACKEND "avplay"
#elif defined(NV_DESKTOP_MPV)
#  define NV_FAROL_PLAT FP_OUTRA
#  define NV_FAROL_BACKEND "mpv"
#else
#  define NV_FAROL_PLAT FP_WEBOS
#  define NV_FAROL_BACKEND "starfish"
#endif
static void inicioEntrada(PlrEntrada entrada, Uint32 agora) {
  static const char *const N[] = { "assistir", "retomar", "proximo", "episodio",
    "pela_sala", "biblioteca", "guia", "reparo" };
  playinicio_evento(&inicioPlay, agora, NV_FAROL_PLAT == FP_ANDROID ? "alvo_android"
                    : NV_FAROL_PLAT == FP_TIZEN_TPK ? "alvo_tpk"
                    : NV_FAROL_PLAT == FP_WEBOS ? "alvo_webos" : "alvo_outro");
  if ((unsigned)entrada < sizeof N / sizeof *N)
    playinicio_evento(&inicioPlay, agora, N[entrada]);
}
#ifdef NV_TOUCH_UI
static int (*modalToqueGuarda)(void);
static int avToqueQuadro, avToqueErro, avToqueElegivel;
static char avToqueCanal[sizeof itemCanal.imdb];
void player_toque_modal_guarda(int (*pode)(void)) { modalToqueGuarda = pode; }
static int modalToquePode(void) { return !modalToqueGuarda || modalToqueGuarda(); }
#endif
// "Fonte 2 de 3": a tentativa do automatico VOD (app.c, tentarProximaFonteVOD).
static int tentativaN, tentativaM;
static int durFonteAvisada, durFontePulou, pedProximaFonte, durFonteForaCache;
// O arquivo e bem MAIS CURTO que o titulo (metade ou menos): pode ser uma
// parte de um filme em partes (partes.h). app.c procura as outras.
static int durFonteCurta;
// Cache da duracao esperada da fonte corrente (achado 4 do review #205):
// duracaoFonteEsperada varre os episodios do titulo, e durFonteAtualizar roda
// por quadro. Recalcula so quando o conteudo dos episodios muda (a primeira
// lista — e o metadado que preenche a duracao — chega DEPOIS da fonte abrir,
// sem zerar nada: cat_versao_episodios sobe) ou o catalogo inteiro troca.
static int durFonteEsperadaOk;
static double durFonteEsperadaCache;
static unsigned durFonteEsperadaVer, durFonteEsperadaRev;
static Uint32 durFonteAcaoAte;
// O PULO DO AUTOMATICO ESPERA (duracaook.h): o aviso mostra "Manter esta fonte
// (OK)" e a contagem; vencida, pula. durFonteManter = o OK do aviso mantem
// (em vez de "Tentar proxima fonte").
#define DUR_CONTAGEM_MS 8000u
static Uint32 durFonteSkipEm;
static int durFonteManter;
static char durFonteAviso[320];

// Confirmacao >10% de divergencia de duracao (streamfitdur.h + duracaook.c)
static int durDivDialogo, durDivBotao, durDivAvaliada;
static double durDivReal, durDivEsp, durDivPct;

// "So resta outro corte": a fonte falhou, o video esta parado e a fila so tem
// outro corte. app.c pede e consome a resposta. Botao 0 Automatico, 1 Manual.
static int outroCorteDialogo, outroCorteBotao, outroCorteResp;
static float outroCorteAnim;
static PlrCurvaAnim outroCorteCurva;
static void outroCorteZerar(void) {
  outroCorteDialogo = outroCorteResp = 0; outroCorteAnim = 0.0f; outroCorteCurva = (PlrCurvaAnim){0};
}

// Auto-failover de variantes ao vivo (4K -> FHD -> HD) com trava anti-loop
#define AV_VAR_HIST 16
static char avVarTentadas[AV_VAR_HIST][80];
static int avVarTentadasN;
static char avUrlTentadas[AV_VAR_HIST][512];
static int avUrlTentadasN;
static char avVarAtualId[80];
static char avVarAtualRot[32];
static int avFailoverHops;
static Uint32 dvrPassoEm;
static int (*avVarResolverTeste)(const char *id, char *url, size_t n);
// ABRINDO A FONTE, COMPACTO POR PADRAO (dono, 05/10): o cartao nasce enxuto —
// o ponto, o estado e as marcas da fonte — e o BAIXO expande os detalhes.
// abrindoExp e o pedido (BAIXO liga, CIMA desliga); abrindoT (0..1) e a mola
// que faz o conteudo cruzar junto com o crescimento do cartao.
static int abrindoExp;
static float abrindoT;
static Uint32 abrindoDesde, abrindoAgora, abrindoUlt;
static int abrindoViva;   // o quadro anterior estava abrindo
static float abrindoFundo;   // o preto da abertura, que sai junto com o cartao
static Uint32 abrindoFundoUlt;
// A TELA CINEMA da abertura (#205, abrecine.h): no lugar do cartao, por padrao.
static AbreCine cine;
static int aberturaPagina;   // aberto por cima de uma pagina: M10 reduzido cruza dela
// O botao em foco no modal do erro:
// (P6a, trio canonico: Proxima fonte / Fontes / Nuvio Sense)
//   2 botoes (sem acao do Farol): 0 = Fontes, 1 = Nuvio Sense.
//   3 botoes (com acao do Farol): 0 = [acao do Farol], 1 = Fontes, 2 = Nuvio Sense.
static int erroBotao, erroFarolAcao;
static pthread_mutex_t erroSondaTrava = PTHREAD_MUTEX_INITIALIZER;
static _Atomic unsigned erroSondaGer;
static char erroSondaTexto[192];
// No webOS e no Android video_parar apaga o texto do erro: a causa da fonte
// descartada fica aqui (so em memoria) ate a proxima fonte ou outro pedido.
static char erroTextoGuardado[256];
static uint64_t erroTextoFonte;   // de qual fonte da lista e a copia (0 = nenhuma)
static int erroTextoNaoGuardar;   // "Tentar de novo": a falha na tela ja nao vale
static void erroTextoZerar(void) { erroTextoGuardado[0] = 0; erroTextoNaoGuardar = 0; }
// So em memoria: o indice muda quando a lista cresce, o torrent ou o link nao.
static uint64_t erroFonteAtual(void) {
  const Stream *s = stream_item(stream_atual());
  uint64_t h = 1469598103934665603ull;
  if (!s) return 0;
  for (const char *p = s->infoHash[0] ? s->infoHash : s->url; *p; p++)
    h = (h ^ (unsigned char)*p) * 1099511628211ull;
  return s->infoHash[0] ? (h ^ (unsigned)s->fileIdx) * 1099511628211ull : h;
}
static const char *erroTextoVigente(void) {
  const char *vivo = video_erro_texto();
  if (vivo && *vivo) return vivo;
  // Fila esgotada deixa a lista sem fonte atual: a causa ainda e a da ultima.
  // Outra fonte escolhida, ou busca nova que voltou vazia, nao a herda.
  uint64_t agora = erroFonteAtual();
  return (agora ? agora == erroTextoFonte : stream_n() > 0) ? erroTextoGuardado : "";
}
enum { ERRO_BTN_PROXIMA = 0, ERRO_BTN_FAROL, ERRO_BTN_FONTES, ERRO_BTN_SENSE };
static int erroTemProxima(void) {
  if (ehCanal() || erroFarolAcao == FAROL_A_PROXIMA_FONTE) return 0;
  // O botão chama a ação manual do Farol. O veto de qualidade da troca
  // automática não pode ocultar uma opção que a pessoa ainda pode pedir.
  if (farolacao_fonte_executar && stream_farol_tem_proxima) return stream_farol_tem_proxima();
  return stream_proxima_vod && stream_proxima_vod(stream_atual()) >= 0;
}
// "Menor", "sem DV" e "sem DTS" pedem uma candidata assim: haver outra fonte
// qualquer nao basta. E o mesmo crivo do executor.
static int erroTemFonteDaAcao(int acao) {
  if (!erroTemProxima()) return 0;
  if ((acao != FAROL_A_FONTE_MENOR && acao != FAROL_A_FONTE_SEM_DV && acao != FAROL_A_FONTE_SEM_DTS &&
       acao != FAROL_A_FONTE_OUTRO_FORMATO) ||
      !farolacao_fonte_escolher || !stream_farol_fontes) return 1;
  FarolFonteLinha l[FAROL_FONTE_MAX];
  unsigned ger = 0;
  int n = stream_farol_fontes(l, FAROL_FONTE_MAX, &ger);
  int alvo = farolacao_fonte_escolher(acao, l, n, ger);
  if (alvo < 0 || acao != FAROL_A_FONTE_OUTRO_FORMATO) return alvo >= 0;
  // A escolha cai no mesmo formato quando nao ha outro: o cartao nao promete isso.
  const FarolFonteLinha *a = NULL, *c = NULL;
  for (int i = 0; i < n; i++) {
    if (l[i].atual) a = &l[i];
    if (l[i].indice == alvo) c = &l[i];
  }
  return !a || !c || c->dv != a->dv || c->hdr != a->hdr || c->av1 != a->av1 ||
         c->hevc != a->hevc || c->mkv != a->mkv;
}
static int erroBotoesN(void) {
  return (erroTemProxima() ? 1 : 0) + (erroFarolAcao != FAROL_A_NENHUMA ? 1 : 0) + 2;
}
static int erroBotaoTipo(int i) {
  int slot = 0;
  if (erroTemProxima()) { if (i == slot) return ERRO_BTN_PROXIMA; slot++; }
  if (erroFarolAcao != FAROL_A_NENHUMA) { if (i == slot) return ERRO_BTN_FAROL; slot++; }
  if (i == slot) return ERRO_BTN_FONTES;
  return ERRO_BTN_SENSE;
}
static int erroAcaoExecutavel(int acao) {
  switch (acao) {
    case FAROL_A_PROXIMA_FONTE:
    case FAROL_A_FONTE_SEM_DV:
    case FAROL_A_FONTE_SEM_DTS:
    case FAROL_A_FONTE_MENOR:
    case FAROL_A_FONTE_OUTRO_FORMATO:
    case FAROL_A_CONVERTER_AUDIO:
    case FAROL_A_TROCAR_FAIXA:
    case FAROL_A_ALIVIAR_REABRIR:
    case FAROL_A_RECONECTAR_REDE:
    case FAROL_A_LIMPAR_CACHE:
    case FAROL_A_BUFFER_MAIOR:
    case FAROL_A_DESLIGAR_HDR:
    case FAROL_A_ISOLAR_ADDON:
    case FAROL_A_PLAYER_EXTERNO:
    case FAROL_A_ABRIR_DEBRID:
    case FAROL_A_RECONECTAR_DEBRID:
    case FAROL_A_TENTAR_DE_NOVO:
    case FAROL_A_ENVIAR_REGISTRO:
      return 1;
    default:
      return 0;
  }
}
static int erroAcaoDoVeredito(const FarolRegra *r) {
  int acao = FAROL_A_NENHUMA;
  if (!r || !farolregra_acao_texto) return FAROL_A_NENHUMA;
  if (erroAcaoExecutavel(r->acao)) acao = r->acao;
  else if (erroAcaoExecutavel(r->acaoAlt)) acao = r->acaoAlt;
  if (acao != FAROL_A_NENHUMA) {
    const char *rot = farolregra_acao_texto(acao);
    if (!rot || !rot[0]) acao = FAROL_A_NENHUMA;
  }
  return acao;
}
static const char *erroFarolChave(void) {
  if (erroFarolAcao == FAROL_A_NENHUMA || !farolregra_acao_texto) return "";
  return farolregra_acao_texto(erroFarolAcao);
}
static const char *erroFarolIcone(int acao) {
  switch (acao) {
    case FAROL_A_PROXIMA_FONTE:       return "pl_skip-forward";
    case FAROL_A_FONTE_SEM_DV:        return "pl_eye-off";
    case FAROL_A_FONTE_SEM_DTS:       return "pl_audio-lines";
    case FAROL_A_FONTE_MENOR:         return "pl_layers";
    case FAROL_A_FONTE_OUTRO_FORMATO: return "pl_layers";
    case FAROL_A_CONVERTER_AUDIO:
    case FAROL_A_TROCAR_FAIXA:        return "pl_audio-lines";
    case FAROL_A_ALIVIAR_REABRIR:     return "aj_wrench";
    case FAROL_A_RECONECTAR_REDE:     return "aj_wifi";
    case FAROL_A_LIMPAR_CACHE:        return "aj_rotate-cw";
    case FAROL_A_BUFFER_MAIOR:        return "aj_volume-2";
    case FAROL_A_DESLIGAR_HDR:        return "pl_eye-off";
    case FAROL_A_ISOLAR_ADDON:        return "aj_pause";
    case FAROL_A_PLAYER_EXTERNO:      return "aj_external-link";
    case FAROL_A_ABRIR_DEBRID:
    case FAROL_A_RECONECTAR_DEBRID:   return "aj_key";
    case FAROL_A_TENTAR_DE_NOVO:      return "aj_rotate-cw";
    case FAROL_A_ENVIAR_REGISTRO:     return "aj_send";
    default:                          return NULL;
  }
}
static const char *erroBotaoChave(int i) {
  switch (erroBotaoTipo(i)) {
    case ERRO_BTN_PROXIMA: return "Próxima fonte";
    case ERRO_BTN_FAROL:   return erroFarolChave();
    case ERRO_BTN_FONTES:  return "Fontes";
    default:               return "Nuvio Sense";
  }
}
static const char *erroBotaoIcone(int i) {
  switch (erroBotaoTipo(i)) {
    case ERRO_BTN_SENSE:   return "aj_droplet";
    case ERRO_BTN_PROXIMA: return "pl_skip-forward";
    case ERRO_BTN_FAROL:   return erroFarolIcone(erroFarolAcao);
    case ERRO_BTN_FONTES:  return "pl_layers";
    default:               return "aj_sparkles";
  }
}
static void erroExecutarFarol(void) {
  int acao = erroFarolAcao;
  if (acao == FAROL_A_NENHUMA) return;
  if (acao == FAROL_A_PROXIMA_FONTE || acao == FAROL_A_FONTE_SEM_DV ||
      acao == FAROL_A_FONTE_SEM_DTS || acao == FAROL_A_FONTE_MENOR ||
      acao == FAROL_A_FONTE_OUTRO_FORMATO) {
    if (farolacao_fonte_executar && farolacao_fonte_executar(acao, 0)) {
      if (farol_sessao_reiniciar) farol_sessao_reiniciar();
      player_voltar_a_esperar();
    }
    return;
  }
  if (acao == FAROL_A_PLAYER_EXTERNO) {
    int ok;
    if (farol_registrar_acao) farol_registrar_acao(acao);
    ok = player_abrir_externo();
    if (farol_registrar_resultado) farol_registrar_resultado(acao, ok);
    if (ok) {
      if (farol_sessao_reiniciar) farol_sessao_reiniciar();
      erroFonte = 0;
      erroFarolAcao = FAROL_A_NENHUMA;
      erroBotao = 0;
      erroTitulo[0] = erroDica[0] = 0; erroDicaGeral = 0;
    }
    return;
  }
  if (farol_registrar_acao) farol_registrar_acao(acao);
  if (acao == FAROL_A_TENTAR_DE_NOVO) { erroTextoZerar(); erroTextoNaoGuardar = 1; }
  pedFarolAcao = acao;
}
static void erroEscolher(int i) {
  switch (erroBotaoTipo(i)) {
    case ERRO_BTN_PROXIMA:
      if (farolacao_fonte_executar && farolacao_fonte_executar(FAROL_A_PROXIMA_FONTE, 0)) {
        if (farol_sessao_reiniciar) farol_sessao_reiniciar();
        player_voltar_a_esperar();
      } else {
        pedProximaFonte = 1;
        player_voltar_a_esperar();
      }
      break;
    case ERRO_BTN_FAROL:
      erroExecutarFarol();
      break;
    case ERRO_BTN_FONTES:
#ifdef NV_ANDROID
      player_voltar_a_esperar();
#endif
      pedFontes = 1;
      break;
    case ERRO_BTN_SENSE:
    default:
      pedSense = 1;
      break;
  }
}
void player_definir_tentativa(int n, int max) { tentativaN = n; tentativaM = max; }
#ifdef NV_TPK
int video_tpk_convertendo(void);   // video_tpk.c
int video_tpk_aviso_busca(void);   // video_tpk.c (mkvfix.h)
// Saida e volta do app (Home, sono): video_tpk.c suspende a sessao parada pelo
// host e a reabre na volta; 1 = reabrindo, 2 = desistiu (fechar a tela).
int video_tpk_fundo(double alvoPlayer);
int video_tpk_retomada_evento(void);
void video_tpk_tela_publicar(int tela);
void mkvfix_memoria_soltar(const char *porque);    // mkvfix.c
void glem_aviso_curto(const char *texto);   // guialembrete.c
#endif
#ifdef NV_WEBOS
// Saida e volta do app na LG (video.c): o pipeline e solto na saida e a mesma
// fonte reabre no ponto, pausada, na volta; 1 = reabrindo, 2 = desistiu.
int  video_webos_fundo(double alvoPlayer, const char *porque);
void video_webos_voltou(const char *porque);
int  video_webos_retomada_evento(void);
int  video_webos_retomando(void);
void glem_aviso_curto(const char *texto);   // guialembrete.c
#endif
static int retomandoFundo(void) {
#ifdef NV_WEBOS
  return video_webos_retomando();
#else
  return 0;
#endif
}
// DE QUEM E O PROBLEMA (#205). Sem motivo proprio, o cartao diz o que o erro do
// player ja deixa saber: servidor da fonte recusou (add-on/debrid), a conexao
// nao chegou, ou formato/decoder (esse sim pode ser app ou TV). Nunca a URL.
#if !defined(__EMSCRIPTEN__) && !defined(RESOLVER_TESTE)
typedef struct {
  unsigned ger;
  char url[NV_MEDIA_URL_MAX];
  char cab[512];
} ErroSondaPed;
static void erroSondaMsg(int status, const char *mime, long corpo, char *dst, size_t n) {
  (void)corpo;
  if (!dst || !n) return;
  if (status >= 400)
    snprintf(dst, n, i18n("Sonda: servidor respondeu HTTP %d."), status);
  else if (mime && mime[0] && (strstr(mime, "html") || strstr(mime, "json") || strstr(mime, "text")))
    snprintf(dst, n, i18n("Sonda: link retornou conteúdo web (%s) em vez de vídeo."), mime);
  else if (status == 0)
    snprintf(dst, n, "%s", i18n("Sonda: o servidor da fonte não respondeu."));
  else
    snprintf(dst, n, i18n("Sonda: link respondeu HTTP %d; falha local ao abrir o fluxo."), status);
}
static void *erroSondaFio(void *u) {
  ErroSondaPed *p = u;
  const char *vetor[8];
  char fim[NV_MEDIA_URL_MAX] = "", mime[96] = "", msg[192] = "";
  int nc = 0, http = 0;
  long corpo = -1;
  char *cur = p->cab;
  while (cur && *cur && nc < 7) {
    char *nl = strchr(cur, '\n');
    if (nl) *nl = 0;
    if (*cur) vetor[nc++] = cur;
    cur = nl ? nl + 1 : NULL;
  }
  vetor[nc] = NULL;
  if (rede_url_final_tipo)
    (void)rede_url_final_tipo(p->url, 4, nc ? vetor : NULL, fim, sizeof fim, &http, mime, sizeof mime, &corpo);
  erroSondaMsg(http, mime, corpo, msg, sizeof msg);
  if (atomic_load(&erroSondaGer) == p->ger && erroFonte && msg[0]) {
    pthread_mutex_lock(&erroSondaTrava);
    snprintf(erroSondaTexto, sizeof erroSondaTexto, "%s", msg);
    pthread_mutex_unlock(&erroSondaTrava);
  }
  free(p);
  return NULL;
}
static void erroSondarRecusaIniciar(const char *err) {
  if (!rede_url_final_tipo || ehCanal()) return;
  if (!err || !fontesonda_erro_conexao(err)) return;
  const char *url = ultimaFonteUrl[0] ? ultimaFonteUrl : video_url_atual();
  if (!url || strncmp(url, "http", 4) != 0 || xtream_url_limitada(url) || strstr(url, ".invalid")) return;
  const Stream *st = stream_item(stream_atual());
  ErroSondaPed *p = calloc(1, sizeof *p);
  if (!p) return;
  p->ger = atomic_load(&erroSondaGer);
  snprintf(p->url, sizeof p->url, "%s", url);
  if (st && st->cabecalhos[0]) snprintf(p->cab, sizeof p->cab, "%s", st->cabecalhos);
  pthread_t t;
  if (pthread_create(&t, NULL, erroSondaFio, p) == 0) pthread_detach(t);
  else free(p);
}
#endif
static void erroResumoSemUrl(const char *err, char *dst, size_t n) {
  if (!dst || !n) return;
  dst[0] = 0;
  if (!err || !*err) return;
  const char *p = strstr(err, "http");
  size_t k = p ? (size_t)(p - err) : strlen(err);
  while (k > 0 && (err[k - 1] == ' ' || err[k - 1] == ':' || err[k - 1] == '-')) k--;
  if (k == 0) return;
  if (k >= n) k = n - 1;
  memcpy(dst, err, k);
  dst[k] = 0;
}
// Sem falha de transporte desde um pedido que respondeu ha pouco: so assim o
// cartao pode dizer que a internet esta de pe (offline==0 nao prova).
#define ERRO_REDE_OK_MS 30000u
static int erroInternetProvada(void) {
  int falhas = 0, hosts = 0;
  unsigned ha = 0;
  return rede_saude_resumo && rede_saude_resumo(&falhas, &hosts, NULL, 0, &ha) &&
         !falhas && ha <= ERRO_REDE_OK_MS;
}
// Correcoes de frase que o cartao e a tela do Sense (resolver.c) dividem.
void player_farol_frases(const FarolRegra *r, const char **l1, const char **l2) {
  if (r->codigo == FAROL_C_REDE_NAO_CHEGA) {
    if (!erroInternetProvada()) {
      *l1 = "Sua conexão não chegou até a fonte.";
      *l2 = "Confira a internet da TV e tente de novo, ou escolha outra fonte.";
    } else if (!(stream_farol_tem_proxima ? stream_farol_tem_proxima()
                 : stream_proxima_vod && stream_proxima_vod(stream_atual()) >= 0))
      *l2 = "Abra Fontes para escolher outra opção ou recarregar.";
  }
  // Nao ha retomada sozinha quando a internet volta.
  if (r->codigo == FAROL_C_REDE_FORA)
    *l2 = "Confira a internet da TV e tente de novo, ou escolha outra fonte.";
  // uMS 100 (generico) e 202 (midia ausente) nao provam problema de formato.
  if ((r->codigo == FAROL_C_TV_FORMATO || r->codigo == FAROL_C_TV_FORMATO_REPETE) && temUltimoFarol &&
      (!strcmp(ultimoFarol.cod, "ums_100") || !strcmp(ultimoFarol.cod, "ums_202")))
    *l1 = "Não foi possível abrir a fonte";
}
static int erroAcaoPedeFonte(int acao) {
  return acao == FAROL_A_PROXIMA_FONTE || acao == FAROL_A_FONTE_MENOR ||
         acao == FAROL_A_FONTE_OUTRO_FORMATO || acao == FAROL_A_FONTE_SEM_DV ||
         acao == FAROL_A_FONTE_SEM_DTS;
}
static void erroCausaDoPlayer(void) {
  erroDicaGeral = 0;
  // Antes dos retornos: a maioria dos cartoes nao chegava a imprimir nada.
  if (temUltimoFarol) {
    char cs[24];
    printf("[fonte] causa cod=%s\n",
           farolcod_anel(&ultimoFarol, NV_FAROL_PLAT, cs, sizeof cs));
    fflush(stdout);
  }
  const char *err = erroTextoVigente();
  int http = 0, causa = fontesonda_causa(err, &http);
#ifdef NV_WEBOS_HLS_TEST
  if (err && !strncmp(err, "HLS: ", 5)) {
    snprintf(erroTitulo, sizeof erroTitulo, "%s", "HLS playback failed");
    snprintf(erroDica, sizeof erroDica, "%s", "Turn off HLS (experimental) and reopen the video to try the previous conversion method.");
    return;
  }
#endif
  if (xtream_url_limitada(video_url_atual()) && err &&
      (strstr(err, "403") || strstr(err, "458") || strstr(err, "509"))) {
    snprintf(erroTitulo, sizeof erroTitulo, "%s", i18n("Esta linha está em uso em outra tela"));
    snprintf(erroDica, sizeof erroDica, "%s", i18n("Feche o Xtream em outro aparelho e tente de novo."));
    return;
  }
#if !defined(__EMSCRIPTEN__) && !defined(RESOLVER_TESTE)
  erroSondarRecusaIniciar(err);
#endif
  if (!ehCanal() && farol_julgar && farol_veredito) {
    int cod = farol_julgar(RES_S_NAO_COMECA);
    const FarolVeredito *v = cod != FAROL_C_NADA_ACHADO ? farol_veredito() : NULL;
    if (v && v->regra && v->regra->codigo != FAROL_C_NADA_ACHADO &&
        v->regra->l1 && v->regra->l1[0] && v->regra->l2 && v->regra->l2[0]) {
      int acao = erroAcaoDoVeredito(v->regra);
      const char *l2 = (acao == FAROL_A_PLAYER_EXTERNO && v->regra->acao != FAROL_A_PLAYER_EXTERNO)
                         ? FT_L2_PLAYER_EXTERNO : v->regra->l2;
      const char *l1 = v->regra->l1;
      if (v->regra->codigo == FAROL_C_ADDON_NENHUM) {
        // O player abre Fontes, nunca a instalacao pelo celular. Uma lista
        // obtida por outro caminho tambem pode existir sem addons instalados.
        if (stream_n() > 0) l1 = "Não foi possível abrir a fonte";
        l2 = erroTemProxima() ? "Tente a próxima fonte ou abra Fontes para escolher outro formato."
                              : "Abra Fontes para escolher outra opção ou recarregar.";
      }
      // Sem a fonte que a acao pede, o cartao nao a promete nem oferece.
      if (erroAcaoPedeFonte(acao) && !erroTemFonteDaAcao(acao)) {
        // Antes de ficar sem botao, a alternativa da regra.
        int alt = v->regra->acaoAlt;
        const char *rot = erroAcaoExecutavel(alt) && farolregra_acao_texto ? farolregra_acao_texto(alt) : NULL;
        acao = alt != acao && rot && rot[0] && (!erroAcaoPedeFonte(alt) || erroTemFonteDaAcao(alt))
                 ? alt : FAROL_A_NENHUMA;
        l2 = acao == FAROL_A_PLAYER_EXTERNO ? FT_L2_PLAYER_EXTERNO
           : erroTemProxima() ? "Tente a próxima fonte ou abra Fontes para escolher outro formato."
                              : "Abra Fontes para escolher outra opção ou recarregar.";
      }
      player_farol_frases(v->regra, &l1, &l2);
      snprintf(erroTitulo, sizeof erroTitulo, "%s", i18n(l1));
      snprintf(erroDica, sizeof erroDica, "%s", i18n(l2));
#ifndef RESOLVER_TESTE
      if (debrid_recusa) {
        char rec[96] = "";
        if (debrid_recusa(rec, sizeof rec) && rec[0]) {
          size_t len = strlen(erroDica);
          snprintf(erroDica + len, sizeof erroDica - len, " (%s)", rec);
        }
      }
#endif
      erroFarolAcao = acao;
      return;
    }
  }
#ifndef RESOLVER_TESTE
  if (!ehCanal()) {
    int mask = debrid_sem_plano ? debrid_sem_plano() : 0;
    if (mask) {
      const char *frase = debrid_sem_plano_frase ? debrid_sem_plano_frase(mask) : NULL;
      snprintf(erroTitulo, sizeof erroTitulo, "%s", i18n("Conta debrid sem plano ativo."));
      snprintf(erroDica, sizeof erroDica, "%s", frase && frase[0] ? i18n(frase)
               : i18n("Verifique sua assinatura debrid em Ajustes ou escolha outra fonte."));
      return;
    }
    if (debrid_recusa) {
      char rec[96] = "";
      if (debrid_recusa(rec, sizeof rec) && rec[0]) {
        snprintf(erroTitulo, sizeof erroTitulo, i18n("O serviço debrid recusou a fonte (%s)."), rec);
        snprintf(erroDica, sizeof erroDica, "%s", i18n("Confira sua conta debrid ou tente a próxima fonte."));
        return;
      }
    }
  }
#endif
  if (causa == FS_CAUSA_NENHUMA) {
    if (err && err[0]) {
      char limpo[128] = "";
      erroResumoSemUrl(err, limpo, sizeof limpo);
      if (strstr(err, "codec") || strstr(err, "decoder") || strstr(err, "format") ||
          strstr(err, "HDR") || strstr(err, "Dolby") || strstr(err, "DTS")) {
        snprintf(erroTitulo, sizeof erroTitulo, "%s", i18n("A TV não conseguiu tocar o formato desta fonte."));
        snprintf(erroDica, sizeof erroDica, "%s", i18n("Tente a próxima fonte ou abra Fontes para escolher outro formato.")); erroDicaGeral = 1;
      } else if (strstr(err, "timeout") || strstr(err, "timed out") || strstr(err, "connect") ||
                 strstr(err, "network") || strstr(err, "SSL") || strstr(err, "TLS")) {
        snprintf(erroTitulo, sizeof erroTitulo, "%s", i18n("Sua conexão não chegou até a fonte."));
        snprintf(erroDica, sizeof erroDica, "%s", i18n("Confira a internet da TV e tente de novo, ou escolha outra fonte.")); erroDicaGeral = 1;
      } else if (limpo[0]) {
        snprintf(erroTitulo, sizeof erroTitulo, "%s", i18n("Não foi possível abrir a fonte."));
        snprintf(erroDica, sizeof erroDica, i18n("Detalhe técnico: %s"), limpo);
      }
    }
    return;
  }
  printf("[fonte] causa do erro: %d http=%d\n", causa, http);
  fflush(stdout);
  if (causa == FS_CAUSA_HTTP) {
    if (http) snprintf(erroTitulo, sizeof erroTitulo, i18n("O servidor da fonte recusou o link (HTTP %d)."), http);
    else snprintf(erroTitulo, sizeof erroTitulo, "%s", i18n("O servidor da fonte recusou o link."));
    snprintf(erroDica, sizeof erroDica, "%s", i18n("O problema é do add-on ou do debrid, não do app. Abra Fontes e tente outra fonte.")); erroDicaGeral = 1;
  } else if (causa == FS_CAUSA_REDE) {
    snprintf(erroTitulo, sizeof erroTitulo, "%s", i18n("Sua conexão não chegou até a fonte."));
    snprintf(erroDica, sizeof erroDica, "%s", i18n("Confira a internet da TV e tente de novo, ou escolha outra fonte.")); erroDicaGeral = 1;
  } else {
    snprintf(erroTitulo, sizeof erroTitulo, "%s", i18n("A TV não conseguiu tocar o formato desta fonte."));
    snprintf(erroDica, sizeof erroDica, "%s", i18n("Pode ser a fonte, o app ou a TV. Tente outra fonte; se repetir, envie o registro em Ajustes.")); erroDicaGeral = 1;
  }
}
static int avInfereAltura(int altura, const char *nome) {
  if (altura > 0) return altura;
  if (!nome || !nome[0]) return 0;
  if (strstr(nome, "4K") || strstr(nome, "2160") || strstr(nome, "UHD")) return 2160;
  if (strstr(nome, "FHD") || strstr(nome, "1080")) return 1080;
  if (strstr(nome, "HD") || strstr(nome, "720")) return 720;
  if (strstr(nome, "SD") || strstr(nome, "480")) return 480;
  return 0;
}

static const char *avTagAltura(int h, const char *nome) {
  int v = avInfereAltura(h, nome);
  if (v >= 2160) return "4K";
  if (v >= 1080) return "FHD";
  if (v >= 720) return "HD";
  if (v > 0) return "SD";
  return nome && nome[0] ? nome : "";
}

static int avVarJaTentada(const char *id) {
  if (!id || !id[0]) return 0;
  for (int i = 0; i < avVarTentadasN; i++)
    if (!strcmp(avVarTentadas[i], id)) return 1;
  return 0;
}

static int avUrlJaTentada(const char *u) {
  if (!u || !u[0]) return 0;
  for (int i = 0; i < avUrlTentadasN; i++)
    if (!strcmp(avUrlTentadas[i], u)) return 1;
  return 0;
}

static void avRegVarTentada(const char *id, const char *u) {
  if (id && id[0] && !avVarJaTentada(id) && avVarTentadasN < AV_VAR_HIST)
    snprintf(avVarTentadas[avVarTentadasN++], sizeof avVarTentadas[0], "%s", id);
  if (u && u[0] && !avUrlJaTentada(u) && avUrlTentadasN < AV_VAR_HIST)
    snprintf(avUrlTentadas[avUrlTentadasN++], sizeof avUrlTentadas[0], "%s", u);
}

static int avErroFatalConta(const char *titulo, const char *dica) {
  const char *campos[2] = { titulo ? titulo : "", dica ? dica : "" };
  for (int i = 0; i < 2; i++) {
    const char *s = campos[i];
    if (!s[0]) continue;
    if (strstr(s, "401") || strstr(s, "403") || strstr(s, "458") || strstr(s, "509")) return 1;
    if (strstr(s, "expir") || strstr(s, "Expir") || strstr(s, "outra tela") ||
        strstr(s, "conexões") || strstr(s, "assinat") || strstr(s, "conta") ||
        strstr(s, "Conta")) return 1;
  }
  return 0;
}

static int avFailoverTentar(const char *motivo) {
  GuiaVariante vars[AV_VAR_HIST];
  const char *idAtual;
  int (*fnVars)(const char *, GuiaVariante *, int) = guia_variantes;
  int (*fnM3u)(const char *, char *, size_t, char *, size_t, char *, size_t) = guia_m3u_canal;
  int (*fnXt)(const char *, char *, unsigned) = xtream_url;
  int nv, curAltura = 0, pick = -1;
  char uEscolhida[512] = "", prevRot[32] = "", nextRot[32] = "", msg[200];

  (void)motivo;
  if (!aberto || saindo || !ehCanal() || mini || miniGuia || avFailoverHops >= 8) return 0;
  idAtual = avVarAtualId[0] ? avVarAtualId : player_id_canal();
  if (!idAtual || !idAtual[0]) return 0;
  avRegVarTentada(idAtual, ultimaFonteUrl[0] ? ultimaFonteUrl : video_url_atual());
  if (!fnVars) return 0;
  nv = fnVars(idAtual, vars, AV_VAR_HIST);
  if (nv <= 1) return 0;

  for (int i = 0; i < nv; i++) {
    if (!strcmp(vars[i].id, idAtual)) {
      curAltura = avInfereAltura(vars[i].altura, vars[i].nome);
      break;
    }
  }
  if (!curAltura) curAltura = avInfereAltura(0, avVarAtualRot[0] ? avVarAtualRot : itemCanal.titulo);

  // Seleciona a melhor variante ainda nao tentada em degrau descendente (4K -> FHD -> HD -> SD)
  for (int pass = 0; pass < 2 && pick < 0; pass++) {
    int bestH = -1;
    for (int i = 0; i < nv; i++) {
      int h, okPasso;
      char u[512] = "", ua[256] = "", ref[256] = "";
      if (!vars[i].id[0] || avVarJaTentada(vars[i].id)) continue;
      h = avInfereAltura(vars[i].altura, vars[i].nome);
      okPasso = (pass == 0 && curAltura > 0) ? (h > 0 && h < curAltura) : 1;
      if (!okPasso) continue;
      if (avVarResolverTeste && avVarResolverTeste(vars[i].id, u, sizeof u)) {
      } else if (fnM3u && fnM3u(vars[i].id, u, sizeof u, ua, sizeof ua, ref, sizeof ref)) {
      } else if (fnXt && xtream_e_id(vars[i].id)) {
        fnXt(vars[i].id, u, (unsigned)sizeof u);
      }
      if (!u[0] || avUrlJaTentada(u)) continue;
      if (pick < 0 || h > bestH) {
        bestH = h;
        pick = i;
        snprintf(uEscolhida, sizeof uEscolhida, "%s", u);
      }
    }
  }
  if (pick < 0 || !uEscolhida[0]) return 0;

  snprintf(prevRot, sizeof prevRot, "%s", avTagAltura(curAltura, avVarAtualRot[0] ? avVarAtualRot : itemCanal.titulo));
  snprintf(nextRot, sizeof nextRot, "%s", avTagAltura(vars[pick].altura, vars[pick].nome));
  avRegVarTentada(vars[pick].id, uEscolhida);
  snprintf(avVarAtualId, sizeof avVarAtualId, "%s", vars[pick].id);
  snprintf(avVarAtualRot, sizeof avVarAtualRot, "%s", nextRot);
  snprintf(itemCanal.imdb, sizeof itemCanal.imdb, "%.63s", vars[pick].id);
  avFailoverHops++;
  erroFonte = 0;
  snprintf(msg, sizeof msg, i18n("Variante %s indisponível · mudando para %s"),
           prevRot[0] ? prevRot : i18n("atual"), nextRot[0] ? nextRot : vars[pick].nome);
  player_toast_ex(msg, 3500, "aj_refresh-cw", PLR_TOM_LIMITE);
  player_definir_fonte(uEscolhida);
  { void (*fnTocou)(const char *) = guia_variante_tocou;
    if (fnTocou) fnTocou(vars[pick].id); }
  return 1;
}

// REDE DO CANAL (liveturbo.h). Com a imagem no ar e folga, acorda a playlist do
// canal anterior e do proximo: o CH+/CH- seguinte pula os 3 a 9 s do servidor. E
// quando nem baixando em paralelo os segmentos chegam a tempo, desce para a
// variante mais leve do mesmo canal em vez de ficar travando.
#define AV_REDE_LENTA_MS 20000u
// MEDIDA POR CANAL: sem ela nao da para provar ganho nenhum. Uma linha quando a
// imagem entra e um resumo por minuto e na saida: travadas, tempo parado e o
// quanto o player esta atras do fim da playlist.
static struct { char canal[80]; Uint32 noAr, parou, resumo; unsigned travadas, paradoMs; double atras, pos; Uint32 andou; } avMed;
static void avMedidaResumo(Uint32 agora, const char *quando) {
  unsigned noArMs = avMed.noAr ? (unsigned)(agora - avMed.noAr) : 0;
  if (noArMs < 5000u) return;
  if (avMed.parou) { avMed.paradoMs += (unsigned)(agora - avMed.parou); avMed.parou = agora ? agora : 1; }   // travada em curso
  printf("[medida] canal %s: %us no ar, %u travada(s), %.1f%% parado, %.0fs atras\n", quando, noArMs / 1000u,
         avMed.travadas, 100.0 * avMed.paradoMs / noArMs, avMed.atras);
  fflush(stdout);
}
static void avMedidaPasso(Uint32 agora) {
  int parada;
  if (strncmp(avMed.canal, player_id_canal(), sizeof avMed.canal - 1)) {
    avMedidaResumo(agora, "encerrado");
    memset(&avMed, 0, sizeof avMed);
    snprintf(avMed.canal, sizeof avMed.canal, "%s", player_id_canal());
  }
  if (!avMed.noAr) {
    if (!video_pronto() || video_pos() <= 0.0) return;
    avMed.noAr = avMed.resumo = avMed.andou = agora ? agora : 1;
    printf("[medida] canal no ar em %u ms (servidor e video %u ms)\n", (unsigned)(agora - abertoEm), loadEm ? (unsigned)(agora - loadEm) : 0u);
    fflush(stdout);
  }
  // Travada = a posicao nao anda por 700 ms, com ou sem o player dizer que enche o buffer.
  if (player_pausa_pessoa()) { avMed.andou = agora; avMed.parou = 0; }
  else if (video_pronto() && fabs(video_pos() - avMed.pos) > 0.01) { avMed.pos = video_pos(); avMed.andou = agora; }
  parada = (Uint32)(agora - avMed.andou) > 700u;
  if (parada && !avMed.parou) { avMed.parou = avMed.andou ? avMed.andou : 1; avMed.travadas++; }
  else if (!parada && avMed.parou) {
    unsigned ms = (unsigned)(agora - avMed.parou);
    avMed.paradoMs += ms; avMed.parou = 0;
    printf("[medida] travou %.1f s\n", ms / 1000.0); fflush(stdout);
  }
  if (video_pronto() && video_duracao() > video_pos()) avMed.atras = video_duracao() - video_pos();
  if ((Uint32)(agora - avMed.resumo) > 60000u) { avMed.resumo = agora; avMedidaResumo(agora, "tocando"); }
}
static void avTurboPasso(Uint32 agora) {
  static char doCanal[80];
  static Uint32 noAr, lenta;
  static int aqueceu;
  int folga;
  if (!liveturbo_disponivel() || !ehCanal() || miniGuia) return;
  if (strncmp(doCanal, player_id_canal(), sizeof doCanal - 1)) {
    snprintf(doCanal, sizeof doCanal, "%s", player_id_canal());
    noAr = lenta = 0; aqueceu = 0;
  }
  if (!video_pronto()) return;
  if (!noAr) noAr = agora ? agora : 1;
  folga = liveturbo_folga();
  if (!aqueceu && folga >= 150 && (Uint32)(agora - noAr) > 4000u && guia_zap_ver && guia_m3u_canal) {
    aqueceu = 1;
    for (int d = -1; d <= 1; d += 2) {
      CatItem it; char u[NV_MEDIA_URL_MAX], ua[256], ref[512], cabs[800];
      if (!guia_zap_ver(player_id_canal(), d, &it) || !guia_m3u_canal(it.imdb, u, sizeof u, ua, sizeof ua, ref, sizeof ref)) continue;
      snprintf(cabs, sizeof cabs, "%s%s%s%s%s", ua[0] ? "User-Agent: " : "", ua, ua[0] ? "\n" : "", ref[0] ? "Referer: " : "", ref);
      liveturbo_aquecer(u, cabs);
    }
  }
  if (folga <= 0 || folga >= 100) lenta = 0;
  else if (!lenta) lenta = agora ? agora : 1;
  else if ((Uint32)(agora - lenta) > AV_REDE_LENTA_MS) {
    lenta = 0;
    printf("[turbo] rede nao acompanha (folga %d%%): procurando variante mais leve\n", folga); fflush(stdout);
    avFailoverTentar("rede lenta");
  }
}

int player_variante_failover_tentar(const char *motivo) {
  return avFailoverTentar(motivo);
}

int player_variante_tentadas(void) {
  return avVarTentadasN;
}

void player_definir_resolvedor_variante(int (*fn)(const char *id, char *url, size_t n)) {
  avVarResolverTeste = fn;
}

#ifdef NV_ANDROID
#pragma weak video_erro_decoder_codigo
#endif
// Categoria fechada da falha nova, lida antes de o pipeline parar. Nunca o texto.
static void inicioClasseErro(int nova) {
  const char *ev = "erro_sem_fonte";
  FarolErro fe;
  if (nova > 0) {
    ev = "erro_outro";
    int dec = video_registro_negado() ? -1027 : 0;
#ifdef NV_ANDROID
    int (*codigo)(void) = video_erro_decoder_codigo;   // weak: ensaios sem o video_android.c
    if (!dec && codigo) dec = codigo();
#endif
    if (farolerro_ler(NV_FAROL_PLAT, erroTextoVigente(), dec, &fe))
      switch (fe.classe) {
        case FC_REDE: ev = "erro_rede"; break;
        case FC_HTTP: ev = "erro_http"; break;
        case FC_FORMATO: ev = "erro_formato"; break;
        case FC_AUDIO: ev = "erro_audio"; break;
        case FC_SISTEMA: ev = "erro_sistema"; break;
        case FC_PARADO: ev = "erro_parado"; break;
        default: break;
      }
  }
  playinicio_marca(&inicioPlay, SDL_GetTicks(), ev);
}
void player_inicio_falha(void) {
  int nova = playinicio_falha(&inicioPlay, SDL_GetTicks());
  if (!nova) return;
  inicioClasseErro(nova);
  if (nova < 0 || inicioPlay.desmentido) return;
#if defined(NV_PLAYHISTORICO_ATIVO) && defined(NV_ANDROID)
  // Uma falha de codec, permissão, registro ou conta não avalia a rede.
  // O id do callback precisa corresponder à carga anterior ao teardown.
  if (!video_falhou() || !video_erro_identificado() || video_registro_negado()) return;
  FarolErro fe;
  if (farolerro_ler(NV_FAROL_PLAT, video_erro_texto(), video_erro_decoder_codigo(), &fe) &&
      (fe.classe == FC_REDE || fe.classe == FC_PARADO ||
       (fe.classe == FC_HTTP && fe.http >= 500 && fe.http < 600)))
    playhistorico_resultado(0);
#endif
}
void player_registrar_erro_farol_silencioso(void) {
#ifdef NV_ANDROID
  int erroFalhou = video_falhou();
  int erroIdentificado = erroFalhou ? video_erro_identificado() : 0;
#endif
  player_inicio_falha();
  const char *err = erroTextoVigente();
  int http = 0, causa = fontesonda_causa(err, &http);
  FarolErro fe;
  char cs[24];
  const Stream *st = stream_item(stream_atual());
  farolerro_ler(NV_FAROL_PLAT, err,
                video_registro_negado() ? -1027 : 0, &fe);
  ultimoFarol = fe;
  temUltimoFarol = 1;
  ultimoFarolDebrid = (st && st->debridServico > 0) || fontesonda_host_debrid(ultimaFonteUrl);
  farol_ev(FM_PLAYER, FE_ERRO_FONTE, 2, causa, http,
           farolcod_anel(&fe, NV_FAROL_PLAT, cs, sizeof cs));
  farolErroRegistrar(&ultimoFarol, ultimoFarolDebrid,
                     st ? st->addonIdentidade : 0);
#ifdef NV_ANDROID
  if (erroFalhou && !erroIdentificado)
    ultimoFarolTentativa = 0;
#endif
}

static void erroFonteSemFailover(void) {
#ifdef NV_TPK
  // O fluxo DTS/TrueHD convertido nao fica tocando atras do cartao de erro (e da
  // tela inicial depois dele). So convertendo: o resto segue como antes.
  if (comVideo && video_tpk_convertendo()) {
    printf("[dts-tpk] erro de fonte na tela: o fluxo convertido para\n");
    fflush(stdout);
    video_parar();
  }
#endif
  esperandoFonte = 0; erroFonte = 1; visivel = 0; tocando = 0; soBarra = 0;
  recuperacao = (PlrRecuperacao){0};
  erroBotao = 0;
  erroAnim = 0.0f; erroCurva = (PlrCurvaAnim){0}; erroAnimAtivo = 0;
  retomarDialogo = 0; retomarAnim = 0.0f; retomarCurva = (PlrCurvaAnim){0}; retomarAnimAtivo = 0; contribDialogo = 0;
  outroCorteZerar();
  erroFarolAcao = FAROL_A_NENHUMA;
  pedFarolAcao = 0;
  atomic_fetch_add(&erroSondaGer, 1);
  pthread_mutex_lock(&erroSondaTrava);
  erroSondaTexto[0] = 0;
  pthread_mutex_unlock(&erroSondaTrava);
  erroTitulo[0] = erroDica[0] = 0; erroDicaGeral = 0;   // erro sem motivo nao herda o do anterior
  resolverregra_falha_registrar(RES_T_FONTE, i18n("Não foi possível abrir a fonte"), "", linhaEp, (long)time(NULL));
  // FAROL: a causa classificada e o codigo normalizado; nunca a URL nem o titulo.
  // Ao anel so vai cod da lista fechada (farolcod_anel): um nome recortado de
  // texto livre, ex. dentro de uma URL, chegaria como token valido.
  player_registrar_erro_farol_silencioso();
  erroCausaDoPlayer();
}
void player_erro_fonte(void) {
  if (ehCanal() && avFailoverTentar("erro_fonte")) return;
  erroFonteSemFailover();
}
int player_ultimo_erro_farol(FarolErro *out, int *foiDebrid) {
  if (!temUltimoFarol) return 0;
  if (out) *out = ultimoFarol;
  if (foiDebrid) *foiDebrid = ultimoFarolDebrid;
  return 1;
}
uint64_t player_ultimo_erro_tentativa(void) {
  return temUltimoFarol ? ultimoFarolTentativa : 0;
}
uint64_t player_ultimo_erro_seq(void) {
  return temUltimoFarol ? ultimoFarolSeq : 0;
}
uint64_t player_ultimo_addon_farol(void) {
  return temUltimoFarol ? ultimoFarolAddonId : 0;
}
int player_ultimo_titulo(CatItem *out, int *temporada, int *episodio) {
  if (!temFixo || canalSessao || !itemFixo.imdb[0]) return 0;
  // Token renovado: mesma pessoa, mesmo titulo. O Next e a troca de fonte seguem.
  if (!itemIdentidadeAtual()) return 0;
  if (out) *out = itemFixo;
  if (temporada) *temporada = epT;
  if (episodio) *episodio = epE;
  return 1;
}
// THE SOURCE SHEET OPENED BY PLAY, CLOSED WITHOUT A PICK: the player closes
// like Back while loading, and the title page comes back with its Play
// button. It used to show the source error card, so a second Back was needed
// for nothing that had failed. Android keeps the card (#409).
// NO EXIT FADE: nothing played, and with esperandoFonte off the black of the
// opening gives way to the title's backdrop, which then faded out over the
// page (the blink the owner saw, 23/11). The page is already underneath.
void player_desistir_fonte(void) {
#ifdef NV_ANDROID
  player_erro_fonte();
#else
  esperandoFonte = 0;
  player_inicio_saida(PS_DESISTIU);
  saindo = 1; pediuSair = 1;
  entrada = 0.0f;
#endif
}
void player_erro_fonte_motivo(const char *titulo, const char *dica) {
  char baseDica[sizeof erroDica];
  if (ehCanal() && !avErroFatalConta(titulo, dica) && avFailoverTentar("erro_motivo")) return;
  erroFonteSemFailover();
  snprintf(baseDica, sizeof baseDica, "%s", erroDica);
  erroBotao = 0;
  pedFarolAcao = 0;
  if (titulo && titulo[0]) snprintf(erroTitulo, sizeof erroTitulo, "%s", titulo);
  if (dica && dica[0]) { snprintf(erroDica, sizeof erroDica, "%s", dica); erroDicaGeral = 0; }
  else if (!erroDica[0] && baseDica[0]) snprintf(erroDica, sizeof erroDica, "%s", baseDica);
  // Guarda o ultimo erro para o "Resolver um problema" (resolverregra.h): so
  // memoria, nada vai a lugar nenhum sem a pessoa pedir.
  resolverregra_falha_registrar(RES_T_FONTE, erroTitulo, erroDica, linhaEp, (long)time(NULL));
}
// So troca a causa de um cartao ja na tela: foco, entrada e contagem de erros ficam.
void player_erro_fonte_corrigir(const char *titulo, const char *dica) {
  if (!erroFonte) return;
  snprintf(erroTitulo, sizeof erroTitulo, "%s", titulo);
  snprintf(erroDica, sizeof erroDica, "%s", dica); erroDicaGeral = 0;
  resolverregra_falha_registrar(RES_T_FONTE, erroTitulo, erroDica, linhaEp, (long)time(NULL));
}
// O VIDEO NAO ABRIU. Quase sempre e a fonte; mas quando o hub LS2 negou o
// registro (registros 1720-1774: PERMISSION em toda sessao) nenhuma fonte
// abriria, e "nao foi possivel abrir a fonte" mandava a pessoa trocar de fonte
// a toa. A dica diz "pode": que reiniciar/reinstalar resolve nao foi provado.
static void erroSemVideo(void) {
  if (video_registro_negado())
    player_erro_fonte_motivo(i18n("A TV não deixou o app usar o player de vídeo"),
        i18n("Reiniciar a TV ou reinstalar o app pode resolver."));
  else player_erro_fonte();
}
// Desfaz o de cima quando a fonte que parecia morta volta a entregar. Ver a
// nota no watchdog de canal em app.c.
void player_limpar_erro_fonte(void) { if (erroFonte) { playinicio_desmentir(&inicioPlay, SDL_GetTicks()); erroFonte = 0; tocando = 1; erroBotao = 0; erroFarolAcao = FAROL_A_NENHUMA; pedFarolAcao = 0; erroTitulo[0] = erroDica[0] = 0; erroDicaGeral = 0; atomic_fetch_add(&erroSondaGer, 1); pthread_mutex_lock(&erroSondaTrava); erroSondaTexto[0] = 0; pthread_mutex_unlock(&erroSondaTrava); temUltimoFarol = 0; ultimoFarolAddonId = 0; ultimoFarolTentativa = 0; ultimoFarolSeq = 0; resolverregra_falha_limpar(); erroTextoZerar(); } }
// Leitura do estado para o watchdog de canal do app.c: uma fonte ao vivo que
// falhou (ou nao abre no prazo) deve trocar para a proxima da lista sozinha.
int  player_fonte_falhou(void) { return erroFonte; }
// O pipeline de video e COMPARTILHADO: o trailer do detalhe toca por ele
// tambem. "O video esta entregando" so desmente o cartao de erro se o video
// que entrega foi aberto POR ESTA SESSAO do player — ver app.c.
int  player_tem_video(void) { return comVideo && !retido; }
// Arma DEPOIS de player_abrir + player_definir_episodio: daqui em diante a
// sessao ignora o ponto salvo, inclusive nas re-chamadas tardias de
// player_definir_episodio. O progresso gravado NAO e apagado — comecar do
// zero nao desmarca nada (mesma regra do web: startOver so pula o seek).
double player_regra_retomada_inicial(double posSalva, double durSalva,
                                     int percentual, int concluido) {
  double pct;
  if (percentual <= 0 || percentual >= concluido ||
      !isfinite(posSalva) || !isfinite(durSalva) || durSalva <= 1.0 ||
      posSalva <= PLAYER_RETOMAR_MIN_SEG || posSalva >= durSalva || posSalva > 2147483.647)
    return 0.0;
  pct = posSalva * 100.0 / durSalva;
  // Catalogo guarda percentual inteiro. Uma discrepancia maior que o
  // arredondamento e dado velho/novo: espera a duracao do pipeline.
  return fabs(pct - percentual) < 1.0 ? posSalva : 0.0;
}
int player_regra_perguntar_retomar(double posSalva, double durSalva,
                                   int percentual, int concluido,
                                   int semRetomada, int passiva,
                                   int partes, int juntos) {
  double pos = posSalva;
  if (semRetomada || passiva || partes || juntos) return 0;
  if (concluido <= 0) concluido = 90;
  if (percentual >= concluido) return 0;
  if (pos <= 0.0 && percentual > 0 && isfinite(durSalva) && durSalva > 1.0)
    pos = durSalva * ((double)percentual / 100.0);
  if (!isfinite(pos) || pos <= PLAYER_RETOMAR_MIN_SEG) return 0;
  if (isfinite(durSalva) && durSalva > 1.0 && pos >= durSalva) return 0;
  if (isfinite(durSalva) && durSalva > 1.0 && (pos * 100.0 / durSalva) >= (double)concluido)
    return 0;
  return 1;
}
int player_retomar_pergunta_aberta(void) { return retomarDialogo; }
// P8: o video ja abriu NA POSICAO SALVA (Android/.tpk/webOS levam o ponto na
// preparacao) e a pergunta so pausou esse quadro. "Retomar" entao apenas
// despausa; so busca se a abertura recusou o ponto (estado < 0) ou se a
// plataforma nao leva o ponto na preparacao (desktop). Pendente (0) nunca
// vira um segundo seek.
static int retomarPergSeekFeito;   // a recusa da preparacao ja foi corrigida ao abrir a pergunta
static int retomadaPreparada(double alvo) {
#if defined(NV_ANDROID) || defined(NV_TPK) || defined(NV_APPLE_AVPLAYER)
  (void)alvo;
  return retomadaNaPreparacao && video_retomada_inicial_estado() >= 0;
#elif defined(NV_WEBOS) || defined(NV_DESKTOP_MPV)
  return retomadaNaPreparacao && fabs(video_pos() - alvo) <= 3.0;
#else
  (void)alvo;
  return 0;
#endif
}
// A previa do controle ainda pode ser cancelada. Invalidar o lote de
// traducao so no envio do salto ao video, sem remover as falas ja prontas.
static void buscarConfirmado(double alvo) {
  ialegtrad_invalidar();
  playinicio_salto(&inicioPlay);   // so medicao
  video_buscar(alvo);
}

// O seek tardio para o ponto salvo. Com o ponto no comeco e o pipeline ja la
// (troca de fonte antes do primeiro segundo) ele so recarregaria o mesmo trecho.
static void buscarPontoSalvo(double alvo, int recusado) {
  if (alvo <= 1.0 && video_pos() <= 1.0) return;
  if (recusado) {
    printf("[player] retomada: a abertura nao aplicou o ponto salvo; seek depois do pronto\n");
    fflush(stdout);
  }
  marco("abrir: seek para o ponto salvo");
  buscarConfirmado(alvo);
}
void player_retomar_pergunta_responder(int retomar) {
  if (!retomarDialogo) return;
  retomarDialogo = 0;
  retomadaAplicada = 1;
  if (retomar) {
    if (comVideo) {
      if (!retomarPergSeekFeito && !retomadaPreparada(retomarPergPos)) buscarConfirmado(retomarPergPos);
      video_pausar(0);
    }
    posSeg = (float)retomarPergPos;
    posVis = posSeg;
    tocando = 1;
  } else {
    player_recomecar();
    if (comVideo) { buscarConfirmado(0.0); video_pausar(0); }
    posSeg = 0.0f;
    posVis = 0.0f;
    tocando = 1;
  }
}
// O PARCIAL DA REASSISTIDA NA SAIDA. Numa sessao comecada do inicio (Start
// over), o parcial ANTERIOR do mesmo episodio fica ate ser ultrapassado: sair
// aos 15% depois de recomecar um parcial de 40% nao o reduz (a confirmacao
// promete isso). O parcial anterior e o que o player retomaria (o mesmo criterio
// de entrada: rewatch_parcial_de, mesmo T/E, qualquer % > 0). Sessao retomada
// normal grava a posicao real, como sempre.
void player_rewatch_parcial_saida(const char *imdb, int t, int e, int pct, int doInicio) {
  int rt = 0, re = 0, rp = 0;
  if (!imdb || !imdb[0]) return;
  if (doInicio && rewatch_parcial_de(imdb, &rt, &re, &rp) && rt == t && re == e && rp > 0 && pct < rp) {
    printf("[rewatch] do inicio: parcial %d%% de T%dE%d guardado (saiu em %d%%)\n", rp, t, e, pct);
    fflush(stdout);
    return;
  }
  rewatch_parcial(imdb, t, e, pct);
}
// O PONTO ANTIGO DO START OVER (sessao normal, nao reassistida): ao comecar do
// inicio, a posicao salva do titulo/episodio fica guardada aqui e NENHUM ponto
// de persistencia (ticks de 30 s, pausa, busca, saida, suspensao, conta e
// Trakt/Simkl) grava uma posicao menor que ela. Passou dela, vale a real. O
// alvo e o titulo/episodio da sessao: outro episodio (proximo) nao herda.
// Fora de uma sessao do inicio, nada muda.
// SO O START OVER CONFIRMADO (player_recomecar) arma o guarda: a API legada
// player_do_inicio (Minha Noite passiva, cenas, partes, sala do Juntos) so abre
// sem retomar — a sessao dela grava o ponto novo, mesmo abaixo do antigo.
static int recomecoPedido;
// `frac` = o ponto antigo como fracao (o que se compara); `pos`/`dur` = os
// segundos do registro local, quando o ponto vem dele (0 no ponto so do
// catalogo: o percentual dele nao vira segundos por duracao estimada).
static struct { int ativo, t, e; double pos, dur, frac, fracFolga; char imdb[64]; } recomeco;
// O PONTO QUE O RESUME OFERECERIA PELO CATALOGO (o mesmo criterio de
// player_definir_episodio): o progresso do item, so do episodio dele (ou o
// do TVDB igual), abaixo do concluido. 0 = nenhum.
static int retomadaCatalogoPct(const CatItem *c, int t, int e) {
  if (!c || canalSessao || c->progresso <= 0 || c->progresso >= ajustes_cw_concluido()) return 0;
  if (strcmp(c->tipo, "series") || (t == c->temporada && e == c->episodio) ||
      (c->tvdbEp > 0 && cat_episodio_tvdb && cat_episodio_tvdb(idxAtual(), c->imdb, t, e) == c->tvdbEp))
    return c->progresso;
  return 0;
}
// O registro local do MESMO episodio, quando a copia do catalogo aponta para
// outro episodio (addon: a serie carrega o percentual de E1 e o Guia pediu E2).
// O catalogo/Trakt mais novo continua primeiro; este e o ponto exato em disco.
static int retomadaRegistroPct(const CatItem *c, int t, int e) {
  ProgRegistro r;
  char chave[48];
  int serie, pct;
  if (!c || canalSessao) return 0;
  serie = !strcmp(c->tipo, "series");
  prog_chave(chave, sizeof chave, c->imdb, serie ? t : 0, serie ? e : 0);
  if (!prog_por_chave(chave, &r) || r.durSeg <= 1.0 || r.posSeg <= 0.0 || r.posSeg >= r.durSeg)
    return 0;
  // So a conclusao posterior do MESMO episodio apaga a pausa local: o card
  // "a seguir" diz o proximo alvo da obra, nao prova que especiais ou episodios
  // anteriores foram concluidos. Com TVDB confirmado na faixa, a identidade
  // exata atravessa renumeracao de addon; sem ele vale o par T/E publicado.
  if (serie) {
    char base[48], idEp[64];
    int tvdb;
    prog_content_id(base, sizeof base, c->imdb, NULL, NULL);
    snprintf(idEp, sizeof idEp, "%s:%d:%d", base, t, e);
    tvdb = cat_episodio_tvdb_qualquer(idxAtual(), idEp, t, e);
    if (trakt_cw_concluiu_tvdb(idEp, tvdb, r.lastWatchedMs)) return 0;
  }
  pct = (int)(r.posSeg * 100.0 / r.durSeg);
  return pct > 0 && pct < ajustes_cw_concluido() ? pct : 0;
}
// Capturado UMA vez por armado: a sessao regrava o ponto do arquivo conforme
// toca, e reler o ponto ao vivo faz o guarda comparar com a marca que a
// propria sessao escreveu — retroceder e sair nao gravava nada. -1 = ainda
// nao lido neste armado; 0 = sem ponto ou ja passado (nao protege mais).
static double recomecoPontoArquivoIni = -1.0;
static int recomecoPontoArquivoId = -1;   // a parte (arquivo) do ponto cacheado
static int recomecoPontoArquivoItem = -1; // o item dono da parte: file_id e unico so DENTRO dele
static int recomecoPontoArquivoUsenet = -1;
static void recomecoArmar(void) {
  const CatItem *c = item();
  ProgRegistro r;
  char chave[48];
  int serie, pct;
  char id[sizeof recomeco.imdb];
  memset(&recomeco, 0, sizeof recomeco);
  if (!c || !c->imdb[0]) return;
  serie = !strcmp(c->tipo, "series");
  // A copia do Continuar assistindo carrega o episodio no id ("<id>:T:E"): o
  // ponto antigo e o do TITULO, entao o sufixo do episodio que toca sai.
  snprintf(id, sizeof id, "%s", c->imdb);
  if (serie) {
    char suf[32];
    size_t l = strlen(id), k = (size_t)snprintf(suf, sizeof suf, ":%d:%d", epT, epE);
    if (l > k && !strcmp(id + l - k, suf)) id[l - k] = 0;
  }
  prog_chave(chave, sizeof chave, id, serie ? epT : 0, serie ? epE : 0);
  // O PONTO ANTIGO E O QUE O RETOMAR ESCOLHERIA (player_definir_episodio e a
  // preparacao): o percentual do catalogo (que ja preferiu o remoto mais novo
  // ao registro local velho) e os segundos locais SO quando batem com ele
  // (player_regra_retomada_inicial, o criterio de Android e da TV). Local 20%
  // com o remoto mais novo em 60%: o guarda e 60%, nunca os 20% locais.
  pct = retomadaCatalogoPct(c, epT, epE);
  if (prog_por_chave(chave, &r) && r.durSeg > 1.0 && r.posSeg > 0.0 && r.posSeg < r.durSeg &&
      (pct <= 0 || (gravou_ok && gravouT == epT && gravouE == epE) ||
       player_regra_retomada_inicial(r.posSeg, r.durSeg, pct, ajustes_cw_concluido()) > 0.0)) {
    // Catalogo sem ponto deste episodio: o registro local e o unico ponto (o
    // comportamento de antes, que so protege mais).
    printf("[player] Start over: ponto antigo de %s guardado (%.0f de %.0f s)\n", chave, r.posSeg, r.durSeg);
    recomeco.pos = r.posSeg; recomeco.dur = r.durSeg; recomeco.frac = r.posSeg / r.durSeg;
  } else if (pct > 0) {
    // PELO CATALOGO (conta/Trakt sem registro local, ou o registro local nao e
    // o ponto vigente): o percentual que o Resume ofereceria; a comparacao usa
    // so a duracao real do video.
    printf("[player] Start over: ponto antigo de %s pelo catalogo guardado (%d%%)\n", chave, pct);
    recomeco.frac = pct / 100.0;
    // O percentual do catalogo e inteiro truncado: o ponto real fica em
    // [pct, pct+1)%%. Passar dentro da janela NAO prova que o ponto passou —
    // o guarda so se desfaz depois dela inteira, senao soltava a protecao
    // ate ~1%% antes (e com ela a do ponto do arquivo, ultimo recurso).
    recomeco.fracFolga = 0.01;
  } else {
    printf("[player] Start over: %s sem ponto antigo (chave %s)\n", c->imdb, chave);
    fflush(stdout);
    return;
  }
  fflush(stdout);
  recomeco.ativo = 1; recomeco.t = serie ? epT : 0; recomeco.e = serie ? epE : 0;
  snprintf(recomeco.imdb, sizeof recomeco.imdb, "%s", id);
}
static int recomecoRewatchPct(void);
static double recomecoPontoArquivo(void);
// 1 = esta posicao (desta sessao) NAO pode ser persistida: ainda esta antes do
// ponto antigo do Start over. Passou dele, o guarda se desfaz. Na reassistida
// o ponto antigo e o parcial dela: sem isto a saida e o checkpoint gravavam
// o percentual baixo por cima do salvo (local, conta e Trakt).
// PASSOU do ponto do arquivo? A medida do ponto e por PARTE: primeiro a
// ordem das partes na sessao, depois os segundos dentro dela. Os segundos
// crus enganam nos dois sentidos num filme de varias partes: quem toca numa
// parte DEPOIS da do ponto ja passou dele qualquer que seja o relogio da
// parte, e numa parte ANTES ainda nao passou — mesmo com posSeg maior. Sem
// sessao de partes (arquivo unico) os segundos bastam.
static int recomecoArquivoPassou(double salvo, int arqId, int arqItem, int arqUsenet) {
  const PartesLista *sl = partes_sessao_lista();
  int k = partes_sessao_indice(), kp = -1;
  if (!sl || k < 0 || arqId < 0) return posSeg >= salvo;
  // O file_id e unico so DENTRO do item: casar so por ele mistura o ponto de
  // um item com a sessao de outro que repete o numero (item 99 file 101 x
  // sessao do item 1 files 101/102) e o ponto alheio se desfaz na parte errada.
  // Item ou usenet diferentes: o ponto nao e desta sessao, valem os segundos.
  if (sl->item != arqItem || sl->usenet != arqUsenet) return posSeg >= salvo;
  for (int i = 0; i < sl->n; i++)
    if (!sl->arq[i].extra && sl->arq[i].id == arqId) { kp = i; break; }
  if (kp < 0) return posSeg >= salvo;
  if (k != kp) return k > kp;
  return posSeg >= salvo;
}
static int recomecoSegura(double pos, double dur) {
  const CatItem *c = item();
  int serie;
  if (sessaoRewatch) {
    int rp = recomecoRewatchPct();
    if (rp <= 0) return 0;
    if (!(dur > 1.0) || !isfinite(pos) || !isfinite(dur)) return 1;
    return (int)(pos * 100.0 / dur) < rp;
  }
  // O ponto so do arquivo se desfaz na passagem AQUI, nos checkpoints da
  // reproducao — nao na saida. Sem isto, retroceder depois de passado e sair
  // segurava o ponto original para sempre: na saida a posicao ja e a baixa.
  if (pos > 1.0) {
    double salvoA = recomecoPontoArquivo();
    if (salvoA > 1.0 && recomecoArquivoPassou(salvoA, recomecoPontoArquivoId, recomecoPontoArquivoItem, recomecoPontoArquivoUsenet)) recomecoPontoArquivoIni = 0.0;
  }
  if (!recomeco.ativo || !c || !idbase_mesmo(c->imdb, recomeco.imdb)) return 0;
  serie = !strcmp(c->tipo, "series");
  if ((serie ? epT : 0) != recomeco.t || (serie ? epE : 0) != recomeco.e) return 0;
  // FONTE CURTA: o ponto passou do fim dela, e a mesma fracao chega muito
  // antes. Aqui valem os segundos, tambem na fonte que assumir a posicao.
  if (pontoRecusado) {
    double alvo = fmax(recomeco.pos, pontoRecusadoSeg);
    if (pos <= alvo) return 1;
    printf("[player] fonte curta: passou do ponto salvo (%.0f s), a posicao real vale\n", alvo);
    fflush(stdout);
    pontoRecusado = 0;
    if (!recomecoPedido) recomeco.ativo = 0;
    return 0;
  }
  // Fracao contra fracao: a duracao do arquivo novo pode diferir da gravada.
  // O ponto so do catalogo (sem segundos) so compara com a duracao REAL.
  if (dur > 1.0 && (recomeco.dur > 1.0 || duracaoReal) && recomeco.frac > 0.0 && pos / dur > recomeco.frac + recomeco.fracFolga) {
    printf("[player] do inicio: passou do ponto antigo (%.0f%%), a posicao real vale\n", 100.0 * recomeco.frac);
    fflush(stdout);
    recomeco.ativo = 0;
    return 0;
  }
  return 1;
}
#ifdef NV_SHOT_HOOKS
int player_shot_recomeco(double *pos, double *dur) {
  if (pos) *pos = recomeco.pos;
  if (dur) *dur = recomeco.dur;
  return recomeco.ativo;
}
int player_shot_recomeco_segura(double pos, double dur) { return recomecoSegura(pos, dur); }
// Capturas: o checkpoint local (o de 30 s tocando), com as guardas de sempre.
static void gravarProgressoParcial(int conta, const char *porque);
void player_shot_checkpoint(void) { gravarProgressoParcial(0, "shot"); }
double player_shot_recomeco_frac(void) { return recomeco.ativo ? recomeco.frac : -1.0; }
// Capturas: a sessao aberta passa a ter TOCADO a fonte `url` ate `pos` de
// `dur` (o que a reproducao real deixaria), para a SAIDA REAL
// (player_encerrar -> fecharSessao) decidir o que grava.
void player_shot_tocou(const char *url, double pos, double dur) {
  // A fonte da sessao e a que o video tem agora: abre-a no backend (o video
  // simulado aceita) para fontePrincipal() reconhecer a sessao como a dona.
  if (url && url[0]) video_tocar(url);
  comVideo = 1;
  snprintf(fonteSessao, sizeof fonteSessao, "%s", video_url_atual());
  trailerSessao = trailer_geracao();
  duracaoSeg = (float)dur; duracaoReal = 1;
  posSeg = (float)pos;
  assistidoSeg = pos;
  esperandoFonte = 0; erroFonte = 0;
}
#endif
// COMECAR NUM PONTO ESCOLHIDO (um capitulo, na pagina do titulo). Vale so para
// a proxima abertura de player: cancelar/falhar antes nao deixa o ponto vivo
// para uma reproducao posterior do mesmo titulo.
static struct { char imdb[24]; int t, e, usada; unsigned reproducao; double seg; } posPedida = { "", 0, 0, 0, 0, -1.0 };
static void posPedidaLimpar(void) {
  posPedida.imdb[0] = 0; posPedida.t = posPedida.e = posPedida.usada = 0;
  posPedida.reproducao = 0; posPedida.seg = -1.0;
}
void player_pedir_posicao(const char *imdb, int t, int e, double seg) {
  snprintf(posPedida.imdb, sizeof posPedida.imdb, "%s", imdb ? imdb : "");
  posPedida.t = t; posPedida.e = e; posPedida.usada = 0;
  posPedida.reproducao = dtsAvisoSessao + 1;
  posPedida.seg = imdb && imdb[0] && isfinite(seg) && seg >= 0.0 ? seg : -1.0;
}

// Abrir sem retomar: o comum da API legada e do Start over.
static void semRetomar(void) {
  if (posPedida.usada) posPedidaLimpar();
  retomarFonteSeg = -1.0; pontoRecusado = 0; durTrocaSeg = 0;
  semRetomada = 1; retomarPct = 0; baseTocou = 0;
  retomarSeg = 0.0;
}
// API LEGADA (Minha Noite, cenas, partes, Juntos): so abre sem retomar. Nao
// arma guarda nenhum — nem o do progresso normal, nem o do parcial da
// reassistida (a saida grava o ponto novo, mesmo abaixo do antigo).
void player_do_inicio(void) { semRetomar(); }
// START OVER CONFIRMADO: abre do inicio E guarda o ponto antigo. Sessao normal:
// o ponto do progresso (recomeco). Reassistida: o parcial anterior dela, que a
// saida (player_rewatch_parcial_saida) so troca depois de ultrapassado.
void player_recomecar(void) {
  semRetomar();
  recomecoPedido = 1;
  recomecoPontoArquivoIni = -1.0; recomecoPontoArquivoId = -1;
  recomecoPontoArquivoItem = -1; recomecoPontoArquivoUsenet = -1;
  if (!sessaoRewatch) recomecoArmar();
  else memset(&recomeco, 0, sizeof recomeco);
}
// O mesmo, no meio da sessao (Assistir do comeco, desfazer a retomada): a
// guarda de uma fonte curta segue, e app.c a repete nas trocas de fonte.
static void recomecarNaSessao(void) {
  int curta = pontoRecusado;
  player_recomecar();
  pontoRecusado = curta;
  guardaPedida = 1;
}
static int partesVirt(double *vp, double *vd, int *ultima);
// O PARCIAL ANTERIOR DA REASSISTIDA (o que o player retomaria: mesmo T/E,
// qualquer % > 0) e o guarda dele: o Start over confirmado e o salto recusado
// o armam (recomecoPedido), e a fonte curta que recusou o ponto tambem.
static int recomecoRewatchPct(void) {
  const CatItem *c = item();
  int rt = 0, re = 0, rp = 0;
  if ((!recomecoPedido && !pontoRecusado) || !sessaoRewatch || !c || !c->imdb[0]) return 0;
  return rewatch_parcial_de(c->imdb, &rt, &re, &rp) && rt == epT && re == epE && rp > 0 ? rp : 0;
}
// A posicao de AGORA conta: passou do ponto antigo, o guarda ja se desfaz aqui
// (o mesmo recomecoSegura de todos os pontos de persistencia). Na reassistida,
// o guarda e o do parcial anterior (em %, como a saida o compara).
// Segundos guardados SO no arquivo de partes deste alvo. 0 = nenhum ponto.
// Vale quando nao ha registro local nem percentual de catalogo: recomecoArmar
// sai sem ativar o guarda do titulo, e sem isto a saida regrava o arquivo baixo.
static double recomecoPontoArquivo(void) {
  PartesPonto pt;
  char alvo[64];
  if (!recomecoPedido) return 0.0;
  if (recomecoPontoArquivoIni >= 0.0) return recomecoPontoArquivoIni;
  alvoStream(alvo, sizeof alvo);
  if (!alvo[0]) return 0.0;
  recomecoPontoArquivoIni = 0.0;
  if (partes_ponto_pegar(alvo, sessao_usuario(), perfis_ativo(), &pt) &&
      pt.pos > 1.0 && isfinite(pt.pos)) {
    recomecoPontoArquivoIni = pt.pos;
    recomecoPontoArquivoId = pt.arquivo;
    recomecoPontoArquivoItem = pt.item;
    recomecoPontoArquivoUsenet = pt.usenet;
  }
  return recomecoPontoArquivoIni;
}
// O GUARDA DO PONTO DO ARQUIVO (partes.h): UM contrato so para o checkpoint de
// 60 s (app.c), a troca de parte (app.c) e a saida (fecharSessao). Sessao
// normal: recomecoSegura (a mesma obra e o mesmo T/E do ponto antigo; passou
// dele, cai). Sem ponto do titulo, o proprio ponto do arquivo segura enquanto
// a posicao do arquivo ainda esta abaixo dele. Reassistida: o parcial anterior
// dela, em %, como a saida da reassistida o compara. `temPos` 0 = ainda sem
// posicao real (o guarda vale se e desta sessao).
static int recomecoGuardaArquivo(double vp, double vd, int temPos) {
  const CatItem *c;
  int serie;
  double salvo;
  if (!recomecoPedido && !pontoRecusado) return 0;
  if (sessaoRewatch) {
    int rp = recomecoRewatchPct();
    return rp > 0 && (!temPos || !(vd > 1.0) || (int)(vp * 100.0 / vd) < rp);
  }
  if (recomeco.ativo) {
    if (temPos) return recomecoSegura(vp, vd);
    c = item();
    if (!c || !idbase_mesmo(c->imdb, recomeco.imdb)) return 0;
    serie = !strcmp(c->tipo, "series");
    return (serie ? epT : 0) == recomeco.t && (serie ? epE : 0) == recomeco.e;
  }
  // O ponto do arquivo e o ultimo recurso de quando NAO houve ponto do
  // titulo. Houve (recomeco.imdb ficou preenchido ao armar) e ele se desfez
  // na passagem, nada mais protege: assistir alem do titulo e sair abaixo do
  // ponto do arquivo grava a posicao real, como a base fazia.
  if (recomeco.imdb[0]) return 0;
  salvo = recomecoPontoArquivo();
  if (!(salvo > 1.0)) return 0;
  if (!temPos) return 1;
  // O ponto do arquivo e em segundos DA PARTE dele, nao a fracao do titulo
  // nem a posicao virtual: a passagem e lexicografica por parte.
  if (!recomecoArquivoPassou(salvo, recomecoPontoArquivoId, recomecoPontoArquivoItem, recomecoPontoArquivoUsenet)) return 1;
  recomecoPontoArquivoIni = 0.0;
  return 0;
}
static int guardaArquivoAgora(void) {
  int temPos;
  double vp = posSeg, vd = duracaoSeg;
  if (!aberto && !mini) return 0;
  temPos = comVideo && duracaoReal && isfinite(posSeg) && posSeg >= 1.0f && duracaoSeg > 1.0f;
  if (temPos) partesVirt(&vp, &vd, NULL);
  return recomecoGuardaArquivo(vp, vd, temPos);
}
// O checkpoint do ponto do arquivo (app.c) tambem espera na fonte curta: um
// ponto baixo ali faria o Retomar abrir este arquivo abaixo do ponto salvo.
// O video de aviso (avisoNoAr) nao diz onde a pessoa parou.
static int avisoNoAr(void);
int player_guarda_arquivo(void) {
  return guardaArquivoAgora() ||
         ((aberto || mini) && comVideo && duracaoReal && !ehCanal() && avisoNoAr());
}
int player_recomeco_ativo(void) { return recomecoPedido && guardaArquivoAgora(); }
// START OVER QUE MANTEVE O PONTO DO ARQUIVO (app.c, tocarParteGuardada: o
// guarda armado, a escolha normal abriu OUTRA fonte) : enquanto o guarda vale,
// o ponto do arquivo fica para o Retomar. Passou do ponto antigo (ou concluiu),
// o progresso geral anda alem dele e o ponto do arquivo, velho, sai — senao o
// Retomar reabriria o arquivo ABAIXO do progresso real. A sessao que toca o
// proprio arquivo (partes_arquivo_de) grava o ponto dele e nao passa aqui.
static void alvoStream(char *dst, unsigned tam);
static void arquivoAntigoSoltar(double vp, double vd, int concluiu) {
  PartesPonto pt;
  char a[64];
  if (!recomecoPedido) return;
  alvoStream(a, sizeof a);
  if (!a[0] || partes_arquivo_de(a, NULL) || !partes_ponto_pegar(a, sessao_usuario(), perfis_ativo(), &pt)) return;
  if (!concluiu && (!video_pronto() || !(posSeg > 1.0f) || recomecoGuardaArquivo(vp, vd, 1))) return;
  partes_ponto_esquecer(a, sessao_usuario(), perfis_ativo());
  printf("[partes] do inicio: passou do ponto antigo em outra fonte (%.0f s): o ponto do arquivo (%.0f s) sai\n",
         vp, pt.pos);
  fflush(stdout);
}
// A sessao aberta TOCOU de fato (video com duracao real, posicao andou e houve
// tempo assistido): `pos` e onde ela esta. Antes disso (abrindo, esperando a
// fonte, erro antes do primeiro quadro), 0.
int player_tocou_real(double *pos) {
  if (pos) *pos = 0.0;
  if ((!aberto && !mini) || ehCanal() || !comVideo || !duracaoReal || !isfinite(posSeg) || posSeg < 1.0f ||
      assistidoSeg <= 0.0)
    return 0;
  if (pos) *pos = (double)posSeg;
  return 1;
}
// Entra no programa onde a grade esta (fracao da duracao), sem retomada e sem
// registro. So vale em filme/episodio ja aberto; canal ao vivo nao passa aqui.
void player_passivo_armar(void) {
  proxPassiva = 1;
}
void player_passivo_abrir(double fracao) {
  if ((!aberto && !mini) || ehCanal()) return;
  player_do_inicio();
  sessaoPassiva = sessaoMinhaNoite = 1;
  retomarPct = fracao > 0.0 ? (int)(fracao * 100.0) : 0;
  if (retomarPct > 90) retomarPct = 90;
  passivaPct = retomarPct; passivaT = epT; passivaE = epE;
  printf("[minhanoite] sessao passiva: entra em %d%%, sem progresso ate um gesto\n", retomarPct);
  fflush(stdout);
}
// O GESTO: a sessao vira uma sessao comum e passa a contar dali em diante. O
// que tocou sozinho antes do gesto nao entra na prova do visto.
void player_passivo_assumir(int doInicio) {
  if (!sessaoPassiva) return;
  sessaoPassiva = 0;
  if (temFixo && !canalSessao && farolsinal_uso_tocada) farolsinal_uso_tocada(&itemFixo);
  assistidoSeg = 0.0; baseTocou = 0;
  if (doInicio && video_pronto()) buscarConfirmado(0.0);
  else if (doInicio) retomarPct = 0;
  printf("[minhanoite] gesto: doInicio=%d; a sessao passa a contar\n", doInicio);
  fflush(stdout);
}
// REABERTURA DA MESMA SESSAO (troca de fonte, proximo episodio): app.c fecha e
// reabre o player, e player_abrir zera a marca. Quem reabre le a marca com a
// sessao ainda aberta (player_minha_noite/player_passivo) e a repoe depois,
// senao o episodio seguinte passaria a contar sem gesto nenhum.
void player_passivo_repor(int minhaNoite, int passiva) {
  sessaoMinhaNoite = minhaNoite != 0;
  sessaoPassiva = minhaNoite && passiva;
}
int player_passivo(void) { return (aberto || mini) && sessaoPassiva; }
int player_minha_noite(void) { return (aberto || mini) && sessaoMinhaNoite; }
int player_reassistindo(void) { return sessaoRewatch; }
void player_rewatch(int sim) {
  sessaoRewatch = sim && item() && rewatch_ativa(item()->imdb);
  player_definir_episodio(epT, epE);
}
int player_sem_retomada(void) { return semRetomada; }
void player_definir_episodio(int t, int e) {
  if (t >= 0 && e > 0) { epPedidoT = t; epPedidoE = e; }
  atualizarTipoItem();
  const CatItem *c = item();
  if (t != epT || e != epE) {
    if (!abrindoSessao) farolTentativaIniciar();
    perdiResetarSessao();
    recuperacao = (PlrRecuperacao){0};
    retomarFonteSeg = -1.0; pontoRecusado = 0;
    // Reabertura para trocar de fonte volta ao mesmo episodio por aqui.
    if (!retomarTroca.ativo || t != retomarTroca.t || e != retomarTroca.e) durTrocaSeg = 0;
    memset(&scrobbleAlvo, 0, sizeof scrobbleAlvo); scrobbleAlvoPronto = 0;
    scrobbleTvdbCapturado = 0;
  }
  epT = t; epE = e; linhaEp[0] = 0;
  // Capture exact identity while the pair still belongs to the provisional
  // list. A later final list may renumber this same episode and remove the old
  // pair; TVDB is the bridge that remains valid across that replacement.
  if (!scrobbleTvdbCapturado && c && !strcmp(c->tipo, "series") && t >= 0 && e > 0 &&
      cat_episodio_tvdb_qualquer)
    scrobbleTvdbCapturado = cat_episodio_tvdb_qualquer(idxAtual(), c->imdb, t, e);
  audioTitulo();
  retomarPct = 0;
  // Start over confirmado: o ponto antigo e o do episodio que ela de fato toca.
  if (recomecoPedido && semRetomada && !sessaoRewatch) recomecoArmar();
  // !canalSessao: canal nao tem retomada, e se o indice ja foi remapeado o
  // "progresso" lido ali seria de outro titulo qualquer.
  if (!semRetomada) {
    int pct = retomadaCatalogoPct(c, t, e);
    retomarPct = pct > 0 ? pct : retomadaRegistroPct(c, t, e);
  }
  if (sessaoRewatch && c && !semRetomada) {
    int rt=0,re=0,rp=0;
    retomarPct = rewatch_parcial_de(c->imdb,&rt,&re,&rp) && rt==t && re==e ? rp : 0;
  }
  // Minha noite: a lista de episodios que chega depois repete este pedido; a
  // entrada no meio vale para o MESMO episodio, o seguinte comeca do zero.
  if (sessaoPassiva && passivaPct > 0 && t == passivaT && e == passivaE) retomarPct = passivaPct;
  retomarSeg = 0.0;
  if (!sessaoRewatch && !sessaoPassiva && c && retomarPct > 0) {
    char chave[48]; ProgRegistro r;
    int serie = !strcmp(c->tipo, "series");
    prog_chave(chave, sizeof chave, c->imdb, serie ? t : 0, serie ? e : 0);
    if (prog_por_chave(chave, &r))
      retomarSeg = player_regra_retomada_inicial(r.posSeg, r.durSeg,
                                                retomarPct, ajustes_cw_concluido());
  }
  if (t != baseT || e != baseE) {
    ProgRegistro r;
    char chave[48];
    baseT = t; baseE = e; basePct = retomarPct; baseTocou = 0;
    if (sessaoRewatch) { basePos=baseDur=0; baseTocou=retomarPct>0; }
    else if (c && retomarPct > 0) {
      int serie = !strcmp(c->tipo, "series");
      prog_chave(chave, sizeof chave, c->imdb, serie ? t : 0, serie ? e : 0);
      if (prog_por_chave(chave, &r)) { basePos = r.posSeg; baseDur = r.durSeg; baseTocou = r.tocou; }
      else { basePos = baseDur = 0.0; baseTocou = -1; }
    }
  }
  // A base do visto continua sendo o progresso anterior. Um capítulo é uma
  // posição absoluta, inclusive em 0 s. Nunca herda o percentual da conta.
  if (!semRetomada && posPedida.seg >= 0.0 && posPedida.reproducao == dtsAvisoSessao &&
      c && !strcmp(c->imdb, posPedida.imdb) &&
      (strcmp(c->tipo, "series") || (t == posPedida.t && e == posPedida.e))) {
    retomarSeg = posPedida.seg;
    retomarPct = 0;
    posPedida.usada = 1;
  } else if (posPedida.usada) posPedidaLimpar();
  // FILME TAMBEM PEDE MARCADOR, e ate agora nao pedia: esta linha desligava o
  // modulo e voltava. Fazia sentido enquanto a fonte era o api.introdb.app, que
  // e indexado por episodio; o TheIntroDB responde por imdb sozinho e devolve os
  // creditos do filme (ver intro.h). Sem isto, filme so tinha o capitulo do
  // Matroska — e num MP4, nada.
  if (!c) { epT = epE = 0; intro_desligar(); return; }
  if (strcmp(c->tipo, "series")) {
    // Tipo incerto ("anime") guarda o episodio pedido. Zerar aqui fazia o
    // scrobble e o Continuar assistindo sairem como filme (#524). Filme
    // confirmado, e fonte aberta sem episodio, continuam sem T/E.
    if (t >= 0 && e > 0 && strcmp(c->tipo, "movie") && !fonteSemEpisodio) {
      epPedidoT = t; epPedidoE = e;
      return;
    }
    epT = epE = 0;
    if (idx != introIdx || introT || introE) {
      int tt, te;
      introIdx = idx; introT = introE = 0;
      introTmdb = tmdbDoTocando(&tt, &te);
      intro_pedir_ids(c->imdb, introTmdb, 0, 0, 0.0, 0.0);
      credAvisado = credFimAvisado = semProxAvisado = juntosDiarioFeito = 0; credAvisadoEm = credAvisadoDur = 0;
    }
    return;
  }
  // An unnumbered file must not inherit the catalog episode.
  if (t < 0 && e < 0) {
    epPedidoT = epPedidoE = -1;
    intro_desligar();
    return;
  }
  // 0/0 e sem episodio; 0/E e um especial escolhido, nunca T1E.
  if (epT < 0 || (epT == 0 && epE < 1))
    epT = c->temporada > 0 || (c->temporada == 0 && c->episodio > 0) ? c->temporada : 1;
  if (epE < 1) epE = c->episodio > 0 ? c->episodio : 1;
  // O default antigo de uma serie JA conhecida continua valido. Tipo
  // incerto so chega aqui depois de um pedido positivo de T/E confirmado.
  epPedidoT = epT; epPedidoE = epE;
  // AS FONTES SAO DESTE EPISODIO, E SO DELE — issue #101.
  //
  // A lista de streams.c e uma so, global, e nada a invalidava ao trocar de
  // episodio: descer do E5 para o E6 no carrossel reproduzia a fonte do E5, e
  // a folha de "Fontes" dentro do player listava as do E5. O unico caminho que
  // acertava era o hold-OK no card, que refaz a busca antes de abrir a folha —
  // e por isso o relator (#101) descreveu esse como o jeito de "confirmar".
  //
  // ESTA FUNCAO E O FUNIL: todo caminho que troca de episodio passa por ela
  // (folha de episodios, proximo automatico, card do detalhe, CW). Descartar
  // aqui vale para os quatro de uma vez, em vez de uma guarda por chamador.
  //
  // SO QUANDO A LISTA E DE OUTRO ALVO. A busca que o detalhe ja fez para ESTE
  // episodio continua valendo; jogar fora sempre custaria uma busca a mais (e
  // segundos de tela de carregamento) em toda reproducao que ja estava certa.
  // E esta funcao e re-chamada por quadro enquanto o nome do episodio nao
  // chega (player_atualizar), entao "sempre" seria a cada quadro.
  if (c->imdb[0]) {
    char alvo[64];
    cat_id_stream(idxAtual(), epT, epE, alvo, sizeof alvo);
    if (!abrindoSessao && !aberto && stream_n() > 0 && !stream_lista_do_alvo(alvo))
      stream_invalidar("episode changed");
  }
  // T/E vira S/E em ingles, e a frase montada nao casa com chave nenhuma:
  // i18n vai no FORMATO. Ver idioma.h e o issue #12.
  { char epCod[32];
    snprintf(epCod, sizeof epCod, i18n("T%d:E%d"), epT, epE);
    snprintf(linhaEp, sizeof linhaEp, "%s", epCod);
    if (epT == c->temporada && epE == c->episodio && c->nomeEpisodio[0])
      snprintf(linhaEp, sizeof linhaEp, "%s \xc2\xb7 %s", epCod, c->nomeEpisodio);
    for (int ix = idxAtual(), i = 0; i < cat_n_episodios(ix); i++) {
      const CatEp *ep = cat_episodio(ix, i);
      if (ep && ep->temporada == epT && ep->episodio == epE) {
        if (ep->nome[0]) snprintf(linhaEp, sizeof linhaEp, "%s \xc2\xb7 %s", epCod, ep->nome);
        else snprintf(linhaEp, sizeof linhaEp, "%s", epCod);
        break;
      }
    } }
  if(idx!=introIdx||epT!=introT||epE!=introE){
    introIdx=idx;introT=epT;introE=epE;
    { double dA=0,dP=0;
      for(int ix=idxAtual(),i=0;i<cat_n_episodios(ix);i++){
        const CatEp *ep=cat_episodio(ix,i);
        if(!ep||ep->temporada!=epT)continue;
        if(ep->episodio==epE-1)dA=duracaoTexto(ep->duracao);
        else if(ep->episodio==epE+1)dP=duracaoTexto(ep->duracao);
      }
      { int tt, te; introTmdb = tmdbDoTocando(&tt, &te);
        if (introTmdb > 0) intro_pedir_ids_mapeados(c->imdb, introTmdb, tt, te, epT, epE, dA, dP);
        else intro_pedir_ids(c->imdb, 0, epT, epE, dA, dP); } }
    credAvisado=credFimAvisado=semProxAvisado=juntosDiarioFeito=0;credAvisadoEm=credAvisadoDur=0;
  }
}

// --- duracao a partir do texto livre do catalogo -----------------------------
// O campo `meta` e prosa, nao dado: "2023 · 3 h 28 min" num filme e
// "2022 · 3 temporadas" numa serie. Em vez de um parser posicional (que quebra
// no primeiro titulo com formato diferente), procuro apenas os dois pares
// numero+unidade em qualquer lugar da string. Nao achando NENHUM dos dois,
// devolvo 0 e quem chama cai no padrao — que e o caso correto para series.
static float duracaoDeMeta(const char *meta) {
  if (!meta) return 0.0f;
  float h = 0.0f, m = 0.0f;
  int achou = 0;
  for (const char *p = meta; *p; p++) {
    if (*p < '0' || *p > '9') continue;
    float v = 0.0f;
    while (*p >= '0' && *p <= '9') { v = v * 10.0f + (*p - '0'); p++; }
    while (*p == ' ') p++;
    // "min" tem que ser testado ANTES de "m": senao todo "min" vira minuto por
    // acidente do prefixo — o que ate daria certo aqui, mas escondia o bug do
    // dia em que aparecer uma unidade nova comecando com m.
    if (!strncmp(p, "min", 3))    { m = v; achou = 1; p += 2; }
    else if (*p == 'h')           { h = v; achou = 1; }
    if (!*p) break;
  }
  return achou ? (h * 3600.0f + m * 60.0f) : 0.0f;
}

// Corta a sinopse na primeira frase, sem passar de `maxBytes`. O corte respeita
// UTF-8: os titulos do catalogo sao em portugues e cortar no meio de um "ç" ou
// "ã" produz um retangulo vazio na fonte, nao um acento faltando.
PLR_MAYBE_UNUSED static void frasePrimeira(char *dst, size_t n, const char *src, size_t maxBytes) {
  if (!src || !*src) { dst[0] = 0; return; }
  if (maxBytes > n - 4) maxBytes = n - 4;
  size_t i = 0, corte = 0;
  for (; src[i] && i < maxBytes; i++)
    if (src[i] == '.') { corte = i; break; }
  if (!corte) {
    corte = i;
    // volta ate o inicio de um caractere (bytes de continuacao sao 10xxxxxx)
    while (corte > 0 && ((unsigned char)src[corte] & 0xC0) == 0x80) corte--;
    while (corte > 0 && src[corte - 1] == ' ') corte--;
  }
  memcpy(dst, src, corte);
  dst[corte] = 0;
  if (src[i] && src[i] != '.') strncat(dst, "\xe2\x80\xa6", n - strlen(dst) - 1);
}

// Fluxo 11 Pencil contract anchors. States F11-01 F11-02 F11-03 F11-04 F11-05
// F11-06 F11-06b use player/plrilha composition. F11-07 F11-08 F11-09 use
// pausao. F11-10 F11-11 F11-12 use faixas/legendas. F11-13 F11-14 F11-15
// F11-16 use streams. F11-17 F11-18 F11-19 use abrecine. F11-20 F11-21
// F11-22 use dvtela. F11-23 uses rebuffer. F11-24 F11-25 F11-26 use opening
// and resume cards. F11-27 F11-28 use postplay and rating. F11-29 F11-30
// F11-31 use ilha, dormiu and juntosui.
// --- MODOS DE PROPORCAO ------------------------------------------------------
// A porta do web para o nativo. No web o modo mexe em duas coisas do elemento
// <video>: o `object-fit` e um `transform: scale()`. Aqui nao ha elemento — ha
// um plano de hardware posicionado por video_janela() — entao os dois viram UMA
// coisa so: o retangulo do plano.
//
// A traducao e literal e nesta ordem, igual ao resolveAspectRender do web:
//   1. o retangulo que o object-fit do modo produziria (contain/cover/fill);
//   2. multiplicado pela escala do modo (resolveAspectScale), em torno do
//      CENTRO da tela — que e o `transform-origin: center center` de la.
// O retangulo aqui e VIRTUAL: ele pode sair da tela, e sair da tela e o que
// significa "recortar". Mas ele NAO e o que se manda ao plano — ver
// aplicarAspecto, que o converte em fonte + destino.
//
// ERRO MEDIDO, e vale ficar escrito porque a leitura do web induz a ele: eu
// mandava este retangulo direto ao ACB, com x/y negativos e tamanho maior que a
// tela. O ACB aceitou as quatro chamadas sem reclamar e o log ficou bonito —
//   [video] janela -144,-81  2208x1242 cheia=0   <- Zoom leve   (1.15)
//   [video] janela -326,-184 2573x1447 cheia=0   <- Zoom cinema (1.34)
//   [video] janela -528,-297 2976x1674 cheia=0   <- Zoom ultra  (1.55)
// — batendo ate o pixel com o resolveAspectRender do web. E a TELA FICOU PRETA
// em todos os tres. Aceitar a chamada nao e exibir: um plano de hardware nao
// descarta o excedente como o compositor do navegador faz com transform:
// scale(), entao retangulo fora do painel nao vira recorte, vira retangulo
// invalido e o plano apaga. So o ORIGINAL mostrava imagem, por ser o unico com
// escala 1. A licao: `resolveAspectScale` era justamente a parte do web que NAO
// se traduz, porque a metade que fazia o recorte no web nem esta no arquivo.
//
// NAO da para conferir isto por captura de tela: durante a reproducao o
// /tmp/nuvio-shot.bmp sai PRETO onde esta o video, porque o plano fica atras da
// superficie GL e o glReadPixels nao o enxerga. E foi essa cegueira que deixou
// o erro passar — o log dizia sucesso, a captura era preta de qualquer jeito, e
// so quem olhou a TV viu. Conferir zoom exige olhar o aparelho.
static int    aspecto = PLR_ASP_ORIGINAL;
// A prévia da Ilha só muda o quadro. Gravar outra preferência (por exemplo
// a da legenda) enquanto ela está aberta ainda grava a proporção confirmada.
static struct { int ativa, modo, voltar; Uint32 ate; unsigned fonte; } aspIlha;
static int aspectoVideo(void) {
  return aspIlha.ativa && aspIlha.fonte == fonteAcaoGeracao ? aspIlha.modo : aspecto;
}
static Uint32 toastAte = 0;      // ate quando o aviso de modo fica de pe
// Texto do aviso quando NAO e o modo de proporcao (vazio = rotulo do modo).
// Hoje so o audio nao suportado usa: um aviso por fonte, ver player_atualizar.
static char   toastTexto[320];
// O icone do aviso (art/icones) e a cor dele: 0 branco, 1 ambar (aviso).
static char   toastIcone[32];
static int    toastCor;
static int    avisouAudio;
static char   dirPrefs[512];
static int    prefsLidas;

// Rotulos em portugues. Os do web sao "Fit (Original)", "Crop", "Stretch",
// "Slight/Cinema/Ultra Zoom", "Fit Height", "Fit Width" — o resto do app fala
// portugues, entao traduzir aqui e o que mantem a tela coerente.
static const char *ASP_ROTULO[PLR_ASP_N] = {
  "Original", "Recortar", "Esticar", "Zoom leve",
  "Zoom cinema", "Zoom ultra", "Ajustar altura", "Ajustar largura"
};

const char *player_aspecto_rotulo(int modo) {
  if (modo < 0 || modo >= PLR_ASP_N) modo = PLR_ASP_ORIGINAL;
  return ASP_ROTULO[modo];
}
int player_aspecto(void) { return aspecto; }

// Onde o modo escolhido fica gravado. ERA SDL_GetBasePath()+"art" direto — a
// pasta de ARTE (cache de poster/backdrop), nao a de DADOS. No Mac as duas
// convivem no mesmo lugar e ninguem notava; no aparelho de verdade sao
// diretorios diferentes (ver dados_iniciar/dados_dir), e so o de DADOS e o que
// main.c trata como persistente — e o que ajustes_dir tambem recebe. Gravar
// legenda/aspecto na pasta errada e o tipo de bug que some ao reabrir o app: a
// TV mata o processo (nunca ha saida limpa), e o que sobrevive e so o que foi
// escrito no diretorio de dados de verdade. ISSUE #42: "Settings are not
// getting saved (player caption settings)".
//
// player_dir() e chamada por main.c com dados_dir() (o mesmo valor que
// ajustes_dir recebe); SDL_GetBasePath()+"art" continua como ultimo recurso
// para quem chama player_abrir sem ter passado por main.c (testes).
void player_dir(const char *dir) {
  if (!dir || !*dir) return;
  snprintf(dirPrefs, sizeof dirPrefs, "%s", dir);
  prefsLidas = 0;
  legfontes_dir(dir);
}
static const char *prefsArquivo(void) {
  static char caminho[600];
  if (!dirPrefs[0]) {
    char *base = SDL_GetBasePath();
    if (base) { snprintf(dirPrefs, sizeof dirPrefs, "%sart", base); SDL_free(base); }
    else      snprintf(dirPrefs, sizeof dirPrefs, "/tmp/art");
  }
  snprintf(caminho, sizeof caminho, "%s/player.txt", dirPrefs);
  return caminho;
}

// ESTILO DA LEGENDA: preferencia DO APARELHO, como o aspecto — nao vai em
// ajustes.txt, que espelha as chaves de layout do app web. Padrao: tamanho 2
// (o do aparelho), branco, sem fundo, posicao central, contorno.
// -1 preserves the legacy outline preference until a border colour is chosen.
static VideoLegendaEstilo legEstilo = { 120, 0, 0, 3, 1, 0, 0, TXT_FAMILIA_INTER, 0, -1, VIDEO_LEG_ESPACO_PADRAO, VIDEO_LEG_FUNDO_OPAC_PADRAO };
// Ver player_leg_estilo_tocou, em player.h: o que a pessoa mexeu vence o que o
// arquivo ASS pede. Persistido junto com o resto — a preferencia nao pode
// valer so ate desligar a TV.
static int legTocado = PLR_LEG_NADA;

static int prefsGravar(void);
static void prefsLer(void) {
  prefsLidas = 1;
  legEstilo.corBorda = -1;
  FILE *f = fopen(prefsArquivo(), "r");
  char chave[64]; int v, sinalNovo = 0, temAtraso = 0, bordaExplicita = 0, temFundoOpac = 0;
  if (!f) return;
  while (fscanf(f, "%63s %d", chave, &v) == 2) {
    // Valor de outra versao (ou arquivo editado a mao) cai no padrao em vez de
    // indexar fora do vetor de rotulos.
    if (!strcmp(chave, "aspecto") && v >= 0 && v < PLR_ASP_N) aspecto = v;
    else if (!strcmp(chave, "leg_tamanho")) {
      /* Migra o arquivo antigo 0..4 sem perder a preferencia do aparelho. */
      static const int antigo[5]={60,80,120,160,200};
      if(v>=0&&v<=4)legEstilo.tamanho=antigo[v];
      else if(v>=TXT_LEG_PCT_MIN&&v<=TXT_LEG_PCT_MAX)legEstilo.tamanho=(v/10)*10;
    }
    else if (!strcmp(chave, "leg_cor")     && video_leg_cor_ok(v)) legEstilo.cor = v;
    else if (!strcmp(chave, "leg_fundo")   && v >= 0 && v <= 4)  legEstilo.fundo = v;
    else if (!strcmp(chave, "leg_pos")     && v >= 0 && v <= 7)  legEstilo.posicao = v;
    else if (!strcmp(chave, "leg_borda")   && v >= 0 && v <= 2)  legEstilo.borda = v;
    else if (!strcmp(chave, "leg_atraso")  && v >= -LEG_ATRASO_MANUAL_MAX && v <= LEG_ATRASO_MANUAL_MAX) { legEstilo.atrasoMs = v; temAtraso = 1; }
    else if (!strcmp(chave, "leg_atraso_sinal") && v == 1) sinalNovo = 1;
    else if (!strcmp(chave, "leg_cor_borda") && (v == -1 || video_leg_cor_ok(v))) legEstilo.corBorda = v;
    else if (!strcmp(chave, "leg_cor_borda_explicita") && v == 1) bordaExplicita = 1;
    else if (!strcmp(chave, "leg_opacidade") && v >= 0 && v < LEG_OPAC_N) legEstilo.opacidade = v;
    else if (!strcmp(chave, "leg_espaco") && v >= VIDEO_LEG_ESPACO_MIN && v <= VIDEO_LEG_ESPACO_MAX) legEstilo.espacamento = v;
    else if (!strcmp(chave, "leg_fundo_opac") && v >= 0 && v <= 100) { legEstilo.fundoOpacidade = v; temFundoOpac = 1; }
    else if (!strcmp(chave, "leg_familia") && v >= 0 && v < TXT_FAMILIA_N) legEstilo.familia = v;
    else if (!strcmp(chave, "leg_negrito") && (v == 0 || v == 1)) legEstilo.negrito = v;
    else if (!strcmp(chave, "leg_tocado")  && v >= 0) legTocado = v;
  }
  fclose(f);
  // Arquivo de antes da opacidade do fundo: o nivel 1..4 era a escuridao
  // (16% por nivel). Mantem a mesma aparencia em vez de saltar para 75%.
  if (!temFundoOpac && legEstilo.fundo >= 1 && legEstilo.fundo <= 4)
    legEstilo.fundoOpacidade = legEstilo.fundo * 16;
  // Older players wrote default Black even when no border colour was chosen.
  if (!bordaExplicita && legEstilo.corBorda == 0 && !(legTocado & PLR_LEG_COR_BORDA))
    legEstilo.corBorda = -1;
  // One-time migration: leg_atraso saved before the sign fix (positive =
  // later) was tuned under the inverted sign. Negate once; the marker written
  // by prefsGravar keeps this from running again.
  if (!sinalNovo && temAtraso) { legEstilo.atrasoMs = -legEstilo.atrasoMs; prefsGravar(); }
}

static int prefsGravar(void) {
  char destino[600], temporario[608];
  snprintf(destino, sizeof destino, "%s", prefsArquivo());
  snprintf(temporario, sizeof temporario, "%s.tmp", destino);
  FILE *f = fopen(temporario, "w");
  if (!f) return 0;
  fprintf(f, "aspecto %d\n", aspecto);
  fprintf(f, "leg_tamanho %d\n", legEstilo.tamanho);
  fprintf(f, "leg_cor %d\n",     legEstilo.cor);
  fprintf(f, "leg_fundo %d\n",   legEstilo.fundo);
  fprintf(f, "leg_pos %d\n",     legEstilo.posicao);
  fprintf(f, "leg_borda %d\n",   legEstilo.borda);
  fprintf(f, "leg_atraso %d\n",  legEstilo.atrasoMs);
  fprintf(f, "leg_atraso_sinal 1\n");
  fprintf(f, "leg_opacidade %d\n", legEstilo.opacidade);
  fprintf(f, "leg_espaco %d\n", video_leg_espaco(&legEstilo));
  fprintf(f, "leg_fundo_opac %d\n", video_leg_fundo_opacidade(&legEstilo));
  fprintf(f, "leg_familia %d\n", legEstilo.familia);
  fprintf(f, "leg_negrito %d\n", legEstilo.negrito);
  fprintf(f, "leg_tocado %d\n", legTocado);
  fprintf(f, "leg_cor_borda %d\n", legEstilo.corBorda);
  fprintf(f, "leg_cor_borda_explicita 1\n");
  int erro = ferror(f);
  if (fclose(f)) erro = 1;
  if (erro || rename(temporario, destino)) { remove(temporario); return 0; }
  dados_marcar_sujo(0);   // IDBFS (Samsung): ver o gravador de ajustes.c
  return 1;
}

// Lidos pela folha de faixas, que e quem desenha os controles.
VideoLegendaEstilo *player_leg_estilo(void) { return &legEstilo; }
void player_leg_estilo_carregar(void) { if (!prefsLidas) prefsLer(); }
const VideoLegendaEstilo *player_leg_estilo_efetivo(void) {
  if(ajustes_legenda_estilo_ligado())return &legEstilo;
  static VideoLegendaEstilo plain;
  plain=*player_leg_estilo_padrao();plain.atrasoMs=legEstilo.atrasoMs;
  return &plain;
}
void player_leg_estilo_mudou(void) {
  video_legenda_estilo(player_leg_estilo_efetivo());
  if (prefsGravar()) sync_proteger_ajustes_locais();
}
const VideoLegendaEstilo *player_leg_estilo_padrao(void) {
  static const VideoLegendaEstilo padrao = {120, 0, 0, 3, 1, 0, 0, TXT_FAMILIA_INTER, 0, 0, VIDEO_LEG_ESPACO_PADRAO, VIDEO_LEG_FUNDO_OPAC_PADRAO };
  return &padrao;
}
static int estiloPreparar(const VideoLegendaEstilo *estilo, int tocou) {
  if (!estilo || estilo->tamanho < TXT_LEG_PCT_MIN || estilo->tamanho > TXT_LEG_PCT_MAX ||
      estilo->tamanho % 10 || !video_leg_cor_ok(estilo->cor) ||
      (estilo->corBorda != -1 && !video_leg_cor_ok(estilo->corBorda)) ||
      estilo->familia < 0 || estilo->familia >= TXT_FAMILIA_N ||
      estilo->fundo < 0 || estilo->fundo > 4 || estilo->posicao < 0 || estilo->posicao > 7 ||
      estilo->borda < 0 || estilo->borda > 2 || estilo->opacidade < 0 || estilo->opacidade >= LEG_OPAC_N ||
      estilo->espacamento < VIDEO_LEG_ESPACO_MIN || estilo->espacamento > VIDEO_LEG_ESPACO_MAX ||
      estilo->fundoOpacidade < 0 || estilo->fundoOpacidade > 100 ||
      estilo->negrito < 0 || estilo->negrito > 1 ||
      estilo->atrasoMs < -LEG_ATRASO_MANUAL_MAX || estilo->atrasoMs > LEG_ATRASO_MANUAL_MAX) return 0;
  player_leg_estilo_carregar();
  VideoLegendaEstilo antes = legEstilo;
  legEstilo = *estilo;
  if (tocou != PLR_LEG_NADA) {
    if (antes.cor != estilo->cor) legTocado |= PLR_LEG_COR;
    if (antes.familia != estilo->familia) legTocado |= PLR_LEG_FONTE;
    if (antes.corBorda != estilo->corBorda) legTocado |= PLR_LEG_COR_BORDA;
    if (antes.borda != estilo->borda) legTocado |= PLR_LEG_BORDA;
    if (antes.fundo != estilo->fundo) legTocado |= PLR_LEG_FUNDO;
    if (antes.posicao != estilo->posicao) legTocado |= PLR_LEG_POSICAO;
    if (antes.negrito != estilo->negrito) legTocado |= PLR_LEG_NEGRITO;
  }
  if (tocou >= 0) player_leg_estilo_tocou(tocou);
  return 1;
}
typedef struct { const VideoLegendaEstilo *novo; int tocou; } EstiloCommit;
static int estiloConfirmar(void *u) {
  EstiloCommit *c = u;
  VideoLegendaEstilo antes = legEstilo;
  int tocadoAntes = legTocado;
  if (!estiloPreparar(c->novo, c->tocou)) return 0;
  if (!prefsGravar()) { legEstilo = antes; legTocado = tocadoAntes; return 0; }
  return 1;
}
int player_leg_estilo_definir(const VideoLegendaEstilo *estilo, int tocou) {
  player_leg_estilo_carregar();
  EstiloCommit c = { estilo, tocou };
  if (!estiloConfirmar(&c)) return 0;
  video_legenda_estilo(player_leg_estilo_efetivo());
  return 1;
}
// A bundled-font selection and Restore also clear the device-local override.
// Keep both persisted sources unchanged if either write fails.
static int estiloSemFonteLocal(const VideoLegendaEstilo *novo, int tocou) {
  player_leg_estilo_carregar();
  EstiloCommit c = { novo, tocou };
  if (!legfontes_escolher_transacao(0, -1, estiloConfirmar, &c)) return 0;
  video_legenda_estilo(player_leg_estilo_efetivo());
  return 1;
}
int player_leg_fonte_definir(int familia) {
  player_leg_estilo_carregar();
  VideoLegendaEstilo novo = legEstilo;
  novo.familia = familia;
  return estiloSemFonteLocal(&novo, PLR_LEG_FONTE);
}
int player_leg_fonte_local_definir(int indice) {
  player_leg_estilo_carregar();
  VideoLegendaEstilo novo = legEstilo;
  EstiloCommit c = { &novo, PLR_LEG_FONTE };
  if (!legfontes_escolher_transacao(0, indice, estiloConfirmar, &c)) return 0;
  video_legenda_estilo(player_leg_estilo_efetivo());
  return 1;
}
int player_leg_estilo_restaurar(void) {
  return estiloSemFonteLocal(player_leg_estilo_padrao(), PLR_LEG_NADA);
}
void player_leg_estilo_tocou(int campos) {
  if (campos == PLR_LEG_NADA) legTocado = PLR_LEG_NADA;
  else legTocado |= campos;
}
int player_leg_estilo_tocado(int campo) { return (legTocado & campo) != 0; }

// Proporcao do QUADRO decodificado. Sem videoInfo ainda, 16:9 — que e a
// proporcao de quase todo arquivo entregue, e a suposicao que faz "Original"
// abrir em tela cheia em vez de piscar uma faixa errada por um segundo.
static int decoderDimensoesVideo(int *w, int *h) {
#ifdef NV_WEBOS
  return video_decoder_dimensoes(w, h);
#else
  if (w) *w = video_largura();
  if (h) *h = video_altura();
  return video_decoder_anunciou();
#endif
}
static float aspectoQuadroDim(int w, int h) {
  if (w > 0 && h > 0) return (float)w / (float)h;
  return NV_TELA_W / NV_TELA_H;
}
static float aspectoQuadro(void) {
  int w, h;
  decoderDimensoesVideo(&w, &h);
  return aspectoQuadroDim(w, h);
}

typedef struct { float x, y, w, h; } PlrRect;
static PlrRect miniDestino(void);
static PlrRect telaCheia(void);
static void janelaMandar(PlrRect r);
static void janelaAnimar(PlrRect de, PlrRect para);
// ANIMACAO DA JANELA DE VIDEO entre dois retangulos (tela cheia <-> preview
// do guia). Em degraus espacados, como o recuo do painel de creditos: cada
// degrau e uma mensagem ao pipeline, entao ha PLR_ENC_PASSOS delas em
// ~450 ms, e nao uma por quadro. Enquanto anima, aplicarAspecto nao mexe no
// plano — o fim da animacao e quem entrega o destino definitivo.
static int     janAtiva;
static float   janT;
static Uint32  janEm;
static Uint32  janMs;                // entre degraus; 0 = o do guia (PLR_ENC_MS)
static Uint32  cruzaRetidoEm;        // movimento reduzido: a volta da Ilha cruza da pagina
static PlrRect janDe, janPara, janAgora;

static PlrRect aspectoRectQ(int modo, float q) {
  const float tela = NV_TELA_W / NV_TELA_H;
  float bw, bh, sx = 1.0f, sy = 1.0f;
  PlrRect r;
  if (q <= 0.0f) q = tela;

  // 1) o object-fit do modo. Os tres casos sao os do ASPECT_MODE_DEFINITIONS.
  switch (modo) {
    case PLR_ASP_ESTICAR:                       // fill
      bw = NV_TELA_W; bh = NV_TELA_H;
      break;
    case PLR_ASP_CROP:                          // cover
    case PLR_ASP_ZOOM_LEVE:
    case PLR_ASP_ZOOM_CINEMA:
    case PLR_ASP_FIT_ALTURA:
      if (q > tela) { bh = NV_TELA_H; bw = bh * q; }
      else          { bw = NV_TELA_W; bh = bw / q; }
      break;
    default:                                    // contain
      if (q > tela) { bw = NV_TELA_W; bh = bw / q; }
      else          { bh = NV_TELA_H; bw = bh * q; }
      break;
  }

  // 2) a escala do modo, copiada linha a linha do resolveAspectScale.
  switch (modo) {
    case PLR_ASP_CROP:        sx = sy = (q > tela) ? q / tela : tela / q; break;
    case PLR_ASP_ESTICAR:     if (q > tela) sy = q / tela; else sx = tela / q; break;
    case PLR_ASP_ZOOM_LEVE:   sx = sy = PLR_ZOOM_LEVE;   break;
    case PLR_ASP_ZOOM_CINEMA: sx = sy = PLR_ZOOM_CINEMA; break;
    case PLR_ASP_ZOOM_ULTRA:  sx = sy = PLR_ZOOM_ULTRA;  break;
    case PLR_ASP_FIT_ALTURA:  if (q > tela) sx = sy = q / tela; break;
    case PLR_ASP_FIT_LARGURA: if (q < tela) sx = sy = tela / q; break;
    default: break;   // ORIGINAL: contain e nada mais
  }

  r.w = bw * sx;
  r.h = bh * sy;
  r.x = (NV_TELA_W - r.w) * 0.5f;
  r.y = (NV_TELA_H - r.h) * 0.5f;
  return r;
}
static PlrRect aspectoRect(int modo) {
  return aspectoRectQ(modo, aspectoQuadro());
}

// O retangulo VISIVEL do modo: o retangulo virtual cortado pela tela. E ele que
// o furo do GL segue e que vira o destino do plano.
static PlrRect aspectoVisivelQ(int modo, float q) {
  PlrRect r = aspectoRectQ(modo, q), d;
  d.x = r.x < 0.0f ? 0.0f : r.x;
  d.y = r.y < 0.0f ? 0.0f : r.y;
  d.w = (r.x + r.w > NV_TELA_W ? NV_TELA_W : r.x + r.w) - d.x;
  d.h = (r.y + r.h > NV_TELA_H ? NV_TELA_H : r.y + r.h) - d.y;
  if (d.w < 0.0f) d.w = 0.0f;
  if (d.h < 0.0f) d.h = 0.0f;
  return d;
}
static PlrRect aspectoVisivel(int modo) {
  return aspectoVisivelQ(modo, aspectoQuadro());
}

// ENCOLHER O VIDEO PARA O PAINEL DE CREDITOS.
//
// Pedido do dono, "que nem o Netflix": quando os creditos comecam, o filme
// recua para um canto e os cartoes ficam FORA da imagem, em vez de por cima
// dela. Aqui isso nao e um transform de CSS — o video e um plano de hardware
// atras da superficie GL, e recuar significa mandar ao ACB um retangulo de
// destino menor (ver a nota extensa em video_janela).
//
// NAO ANIMADO POR QUADRO, e essa e a decisao que importa: cada mudanca e uma
// chamada luna ao pipeline, e este arquivo ja registra que mandar quatro
// posicoes seguidas de seek precedeu a morte do pipeline. Sao poucos degraus,
// espacados, e o resultado le como movimento sem transformar um efeito visual
// numa enxurrada de comandos no aparelho.
// 0.52 e 48 nao sao gosto, sao a conta de caber. O painel de relacionados mede
// cabecalho (~40) + 18 + cartaz (318) + rotulo (44) = ~420. Com o video a 52%
// de 1080 e 48 de respiro no topo, ele termina em 609 e sobram 471 ate a
// margem inferior — o painel entra inteiro ABAIXO da imagem, que era o pedido.
// Subir para 0.62 devolve 346 de espaco e os cartoes voltam a cobrir o filme.
#define PLR_ENC_ALVO_100  0.52f   // fracao da tela que o video ocupa recuado
// "Tamanho da interface" (escala.h): a ilha de baixo do pos-play cresce por s e
// continua precisando dos ~470 px de 1080 em unidades dela; o video recua o que
// ela ganha. Em 100% e 0,52 exato.
#define PLR_ENC_ALVO (PLR_ENC_ALVO_100 - (gfx_escala_ui() - 1.0f) * 470.0f / 1080.0f)
#define PLR_ENC_TOPO      48.0f   // respiro acima do video quando recuado
// Mais degraus e mais curtos que a primeira versao (eram 6 x 70 ms), e com
// CURVA em vez de passo constante: o dono viu e pediu mais fluidez. O custo
// continua sendo uma chamada ao pipeline por degrau, entao a fluidez vem
// principalmente da curva — comecar e terminar devagar esconde a natureza
// discreta do movimento muito melhor que dobrar o numero de chamadas.
#define PLR_ENC_PASSOS      12
#define PLR_ENC_MS         38u    // entre um degrau e o seguinte

static float  encolhe = 1.0f;     // 1 = tela cheia
static float  encolheAlvo = 0.0f;
static float  encolheT;           // 0 = tela cheia, 1 = recuado
static Uint32 encolheEm;
// Prontidao/anuncio vistos pelo aplicador de aspecto. Uma recarga/reconexao
// com as mesmas dimensoes zera o retangulo do pipeline sem mudar
// video_largura(): so as transicoes de pronto/videoInfo revelam que o modo
// precisa ser reenviado, agora com o quadro da sessao nova.
static int    aspProntoVisto, aspDecoderVisto;

// O destino do plano, ja com o recuo aplicado. Ancorado no ALTO: o painel vive
// no rodape, entao o espaco que se abre tem de ser embaixo.
static PlrRect destinoComRecuo(PlrRect d) {
  float k = encolhe;
  PlrRect o;
  if (k > 0.999f) return d;
  o.w = d.w * k;
  o.h = d.h * k;
  o.x = d.x + (d.w - o.w) * 0.5f;
  o.y = PLR_ENC_TOPO;
  if (o.y + o.h > NV_TELA_H) o.y = NV_TELA_H - o.h;
  if (o.y < 0.0f) o.y = 0.0f;
  return o;
}

// Manda o modo ao plano de hardware. Chamado na abertura, na troca de modo e
// quando o videoInfo chega — antes dele a proporcao do quadro e chute, e o modo
// calculado com o chute estaria errado justamente nos filmes widescreen, que
// sao o motivo de tudo isto existir.
//
// AQUI ESTAVA O ERRO que deixava a tela preta em todo modo com zoom. Eu mandava
// o retangulo VIRTUAL direto ao plano — com x/y negativos e tamanho maior que a
// tela — na suposicao de que o excedente sairia pela borda, como sai no web. No
// web quem descarta o excedente e o compositor do navegador; um plano de
// hardware nao tem esse passo, e retangulo fora do painel nao e recorte, e
// retangulo invalido: o plano apaga. So o ORIGINAL sobrevivia, por ser o unico
// com escala 1.
//
// A conta certa e a INVERSA: o destino nunca sai da tela, e o zoom vira um
// pedaco MENOR da FONTE. O retangulo virtual continua sendo o mesmo do web —
// ele so deixa de ser o que se manda e passa a ser o que se USA PARA CALCULAR
// que fatia do quadro cai dentro da tela.
// Definida abaixo, junto do ciclo de modos: quem aplica precisa dela antes.
static int modoPrecisaRecorte(int modo);

#ifdef NV_ANDROID
// DOLBY VISION ESCURO (2.0.3). A fonte abre com o layout NEUTRO da SurfaceView
// (quadro inteiro encaixado, nada pedido) e o modo salvo so entra DEPOIS do
// primeiro quadro + ASP_ASSENTA_MS; aplicar o recorte/zoom antes disso fazia o
// decoder/painel escolher o caminho errado (escuro) no DV. Mudanca manual
// durante a reproducao continua imediata (player_aspecto_definir libera).
#define ASP_ASSENTA_MS 300u
static int    aspPendente = 0;
#define ASP_SEGURANCA_MS 3000u
static Uint32 aspLiberarEm = 0, aspProntoDesde = 0;
static void aspArmar(void) { aspPendente = comVideo ? 1 : 0; aspLiberarEm = aspProntoDesde = 0; }
#else
#define aspPendente 0
static void aspArmar(void) {}
#endif

static void aplicarAspecto(void) {
  PlrRect r, d;
  float qw, qh, q;
  int sx, sy, sw, sh, qwI, qhI, decoderAnunciou;
  if (!comVideo) return;
  if (janAtiva) return;

  // No PiP todo recalculo cai na miniatura — o videoInfo da fonte nova num
  // zap, por exemplo, chega DEPOIS do video_janela do canto e sem esta
  // guarda reexpandiria o plano para a tela cheia com a moldura la embaixo.
  if (mini) { janelaMandar(miniDestino()); return; }

#ifdef NV_TPK
  // Source lookup may still expose the previous live channel's dimensions.
  if (ehCanal() && esperandoFonte) {
    video_janela(0, 0, (int)NV_TELA_W, (int)NV_TELA_H);
    return;
  }
#endif

  // Layout neutro ate o modo salvo ser liberado (ver aspArmar).
  if (aspPendente) return;

  // VALOR HERDADO. `aspecto` e gravado por aparelho, mas um arquivo copiado —
  // ou um modo que existia numa versao anterior — pode trazer um modo que esta
  // TV nao honra. Cair no ORIGINAL e melhor que esticar a imagem: esticar muda
  // a proporcao das pessoas na tela e ninguem pediu isso.
  int modo = aspectoVideo();
  if (!video_recorte_fonte() && modoPrecisaRecorte(modo)) {
    modo = PLR_ASP_ORIGINAL;
    if (!aspIlha.ativa) aspecto = modo;
  }

  decoderAnunciou = decoderDimensoesVideo(&qwI, &qhI);
  q = aspectoQuadroDim(qwI, qhI);
  r = aspectoRectQ(modo, q);
  d = aspectoVisivelQ(modo, q);
  if (d.w < 1.0f || d.h < 1.0f || r.w < 1.0f || r.h < 1.0f) return;

  qw = (float)qwI;
  qh = (float)qhI;
  // Sem as dimensoes do quadro nao da para falar em coordenadas de fonte. O
  // trio vem de UM videoInfo: largura de um com altura de outro nunca vira
  // recorte. Assim que o videoInfo chegar, aplicarAspecto roda de novo.
  if (!decoderAnunciou || qw < 2.0f || qh < 2.0f) {
    // Antes do videoInfo da sessao ATUAL, o trio publicado vale zero. Um
    // recorte calculado nesse quadro errado amplia/corta a imagem; a janela
    // simples espera o anuncio e o modo entra completo ali.
    PlrRect o = destinoComRecuo(d);
    video_janela((int)(o.x + 0.5f), (int)(o.y + 0.5f),
                 (int)(o.w + 0.5f), (int)(o.h + 0.5f));
    return;
  }

  // Que fatia do quadro cai dentro do destino: o quadro inteiro mapeia no
  // retangulo virtual `r`, entao a fatia e a regra de tres de `d` dentro de `r`.
  sx = (int)((d.x - r.x) / r.w * qw + 0.5f);
  sy = (int)((d.y - r.y) / r.h * qh + 0.5f);
  sw = (int)(d.w / r.w * qw + 0.5f);
  sh = (int)(d.h / r.h * qh + 0.5f);
  // Par: o escalonador trabalha em 4:2:0 e origem ou tamanho impar em croma da
  // meio pixel de deslocamento de cor na borda do recorte.
  sx &= ~1; sy &= ~1; sw &= ~1; sh &= ~1;
  if (sx < 0) sx = 0;
  if (sy < 0) sy = 0;
  if (sx + sw > (int)qw) sw = (int)qw - sx;
  if (sy + sh > (int)qh) sh = (int)qh - sy;

  // A FONTE sai do `d` inteiro e o DESTINO e o recuado: e o mesmo conteudo,
  // menor. Calcular a fonte a partir do retangulo ja recuado espremeria a
  // imagem, porque o recuo mudaria a regra de tres sem mudar o quadro.
  // O LOG UMA LINHA por aplicacao e o que o aparelho devolve na duvida:
  // sem URL nem ficha, so modo + destino + recorte — a troca que nao chega
  // ao plano fica visivel no registro da TV.
  { PlrRect o = destinoComRecuo(d);
    printf("[aspecto] modo=%d rect=%d,%d %dx%d crop=%d,%d %dx%d\n",
           modo, (int)(o.x + 0.5f), (int)(o.y + 0.5f),
           (int)(o.w + 0.5f), (int)(o.h + 0.5f), sx, sy, sw, sh);
    fflush(stdout);
    video_janela_fonte(sx, sy, sw, sh,
                       (int)(o.x + 0.5f), (int)(o.y + 0.5f),
                       (int)(o.w + 0.5f), (int)(o.h + 0.5f)); }
}

#ifdef NV_TOUCH_UI
static void playerTelaAtualizar(void) {
  static float largura, altura;
  if (!comVideo || retido) return;
  if (largura != NV_LAYOUT_REAL_W || altura != NV_LAYOUT_REAL_H) {
    largura = NV_LAYOUT_REAL_W; altura = NV_LAYOUT_REAL_H;
    aplicarAspecto();
  }
}
#endif

void player_aspecto_definir(int modo) {
  if (modo < 0 || modo >= PLR_ASP_N) modo = PLR_ASP_ORIGINAL;
  aspIlha.ativa = aspIlha.voltar = 0;
  aspecto = modo;
  prefsGravar();
#ifdef NV_ANDROID
  aspPendente = 0;   // pedido manual: vale na hora
#endif
  aplicarAspecto();
}

// O MODO PRECISA RECORTAR? Depende do modo E do quadro.
//
// "Fit Width" num filme 2.39:1 cabe na tela inteira e nao recorta nada; no
// mesmo modo com um 4:3 a altura estoura e vira recorte. Por isso a pergunta e
// feita com o retangulo JA calculado, e nao por uma lista de modos.
static int modoPrecisaRecorte(int modo) {
  PlrRect r = aspectoRect(modo);
  return r.x < -0.5f || r.y < -0.5f ||
         r.x + r.w > NV_TELA_W + 0.5f || r.y + r.h > NV_TELA_H + 0.5f;
}

// ONDE O ALVO NAO RECORTA, O MODO NAO ENTRA NO CICLO.
//
// O Tizen so tem encaixar e esticar (ver a nota em video.h: as tres APIs foram
// testadas na TV). Sem esta guarda o botao oferecia os oito modos, escrevia o
// nome do modo na tela e a imagem ou nao mudava ou esticava — o dono viu isso
// como "escala funcionou mas nao parece estar recortando, parece que ta
// esticando". Oferecer dois modos que fazem o que dizem e melhor que oito em
// que seis mentem.
static int modoDisponivel(int modo) {
  if (video_recorte_fonte()) return 1;
  return !modoPrecisaRecorte(modo);
}

void player_toast_ex(const char *texto, unsigned ms, const char *icone, int tom) {
  if (!texto || !*texto) return;
  durFonteAcaoAte = 0;
  snprintf(toastTexto, sizeof toastTexto, "%s", texto);
  snprintf(toastIcone, sizeof toastIcone, "%s", icone && *icone ? icone : "aj_info");
  toastCor = tom;
  toastAte = SDL_GetTicks() + ms;
}
void player_toast(const char *texto, unsigned ms) { player_toast_ex(texto, ms, NULL, 0); }
// Takes the notice down if it is still this text (a newer one stays).
void player_toast_apagar_se(const char *texto) {
  if (texto && toastAte && !strcmp(toastTexto, texto)) toastAte = 0;
}

static void opnAspectoClique(int cancelar, int b);
void player_aspecto_ciclar(void) {
  durFonteAcaoAte = 0;
  int m = aspecto, i;
  // No maximo uma volta: se nada mais estiver disponivel, fica onde esta em vez
  // de girar para sempre.
  for (i = 0; i < PLR_ASP_N; i++) {
    m = (m + 1) % PLR_ASP_N;
    if (modoDisponivel(m)) break;
  }
  player_aspecto_definir(m);
  toastTexto[0] = 0;
  toastAte = SDL_GetTicks() + PLR_TOAST_MS;
}

static int saiuVisto;
int player_saiu_visto(void) { int v = saiuVisto; saiuVisto = 0; return v; }
static void alvoStream(char *dst, unsigned tam);

// Warm resume (#492): the id of this title/episode goes with the cache arming,
// so the Android shell keeps the downloaded part of the LAST title when the
// player closes and reuses it when the same title opens again. Channels and
// trailers (never armed) send nothing.
static void armarTituloGuardado(void) {
  char alvo[64];
  alvo[0] = 0;
  if (!ehCanal()) alvoStream(alvo, sizeof alvo);
  cacheboost_backend_morno(ajustes_retomada_morna());
  cacheboost_backend_titulo(alvo);
}

void player_abrir(int indiceCatalogo, const char *url) {
  Uint32 entradaPlay = SDL_GetTicks();
  PedidoPlay pedido = pedidoPlay;
  pedidoPlay = (PedidoPlay){0};
  recuperacao = (PlrRecuperacao){0};
  dtsAvisoSessao++;
  if (posPedida.seg >= 0.0 && posPedida.reproducao != dtsAvisoSessao) posPedidaLimpar();
  int abrindoPassivo = proxPassiva;
  proxPassiva = 0;
  farolTentativaIniciar();
  erroTextoZerar();
  perdiResetarSessao();
  engasgoN = 0; engasgoAntes = 0;
#ifdef NV_DV_TRUEHD_TEST
  truehdConvertedNotice=(NvDtsNotice){0};truehdDesde=0;truehdVisto=0;truehdTrack=-1;
#endif
  saiuVisto = 0;
#ifdef NV_TOUCH_UI
  avToqueCanal[0] = 0;
#endif
  retomamorna_cancelar();
  creditosauto_zerar(&creditosAuto);
  legTempZerar();
  memset(&scrobbleAlvo, 0, sizeof scrobbleAlvo); scrobbleAlvoPronto = 0;
  scrobbleTvdbCapturado = 0;
  quadroCapturado = 0;
  player_descartar_retido();
  // O trailer usa o mesmo plano de video (LG) — solta antes de o player
  // carregar a fonte, senao o load novo pisa no mediaId do trailer.
  trailer_fechar();
  // QUAL E O IDIOMA ORIGINAL DESTE TITULO. A escolha "Original" em Ajustes
  // resolve para isto; sem aviso ela se comporta como "nao trocar de faixa".
  //
  // A ficha e do titulo que a tela de detalhe abriu, que e por onde a
  // reproducao passa. Quem manda tocar direto da home sem abrir o detalhe
  // chega aqui com a ficha vazia — e ai o certo e mesmo nao trocar nada.
  ling_definir_original(extras_idioma_original());

  int ficaMini = querMini; querMini = 0;
  int n = cat_n(); if (n < 1) n = 1;
  idx = ((indiceCatalogo % n) + n) % n;
  idxVivo = idx;
  // Serie aberta pela ilha ou pelo player sem passar pelo detalhe: sem a lista
  // nao ha cards de episodios nem "Up next". Idempotente com o roteador de app.c.
  desc_episodios_garantir(idx);
  fonteAcaoInvalidar();
  if (!aberto) aberturaPagina = !mini;
  aberto = 1; saindo = 0; pediuSair = 0; barraFoco = 0;
  playinfo_close();
  // Fileira de capitulos do titulo anterior nao fica aberta no novo (o indice
  // e a rolagem eram de outra lista).
  capFoco = 0; capSel = 0; capRol = 0.0f;
  // Titulo novo: um avanco em curso do anterior mandaria a posicao velha ao
  // pipeline novo assim que o silencio vencesse.
  scrubbing = 0; scrubPassos = 0; scrubTocava = 0; scrubDir = 0; scrubToque = 0; scrubInicio = 0.0;
  posVis = 0.0f; posVisV = 0.0f; posVisSolto = 0;
  seekgesto_zerar(&gesto);
#ifdef NV_TPK
  vooAtivo = 0; vooRetryEm = 0;
#endif
  encolhe = 1.0f; encolheAlvo = 0.0f; encolheT = 0.0f; encolheEm = 0;
  posplay_fechar();   // titulo novo, painel do anterior nao vale mais
  reacao_fechar();
  pgDesde = pgQuadro = 0;
  epgIdx = -1;
  // Canal ao vivo nao tem classificacao por titulo: o id "cs:channel:..." nao
  // existe na base parental e o pedido so gastaria uma requisicao.
  { const CatItem *ci = cat_item(idx);
    // A COPIA e feita AQUI, no unico instante em que o indice e sabidamente o
    // do titulo pedido. Ver item().
    if (ci) { itemFixo = *ci; temFixo = 1; } else temFixo = 0;
    sessaoRewatch = ci && rewatch_ativa(ci->imdb);
    cinemaArteIniciar(temFixo ? &itemFixo : NULL);
    itemIdentidade = perfis_identidade_geracao();
    itemTipoConsultado = 0; itemTipoConfirmado[0] = 0;
    epPedidoT = epPedidoE = fonteSemEpisodio = 0;
    audioTitulo();
    artehero_logo_sessao_iniciar(temFixo ? &itemFixo : NULL);
    canalSessao = ci && nv_tipo_canal(ci->tipo);
    playhistorico_abrir(NULL, NULL);
    if (pedido.armado || !inicioPlay.ativo || !inicioPlay.troca || canalSessao ||
        abrindoPassivo || !retomarMesmaObra()) retomarTroca.ativo = 0;
    if (!retomarTroca.ativo) { durTrocaSeg = 0; durTrocaMesma = 0; }
    if (manterPlay) { inicioPlay.troca = 1; manterPlay = 0; }
    uint32_t idAntes = inicioPlay.id;
    playinicio_abrir(&inicioPlay, pedido.armado ? pedido.inicio : entradaPlay,
                     pedido.armado, ci && !canalSessao && !abrindoPassivo);
    // O alvo sai em todo pedido novo, tambem no que nao diz a entrada.
    if (inicioPlay.ativo && inicioPlay.id != idAntes) {
      inicioEntrada(pedido.armado ? pedido.entrada : (PlrEntrada)-1, entradaPlay);
      if (pedido.preparado || pedido.emCurso)
        playinicio_evento(&inicioPlay, entradaPlay, pedido.preparado ? "preparo" : "preparando");
    }
    stream_folha_canal(canalSessao);
    if (canalSessao) itemCanal = *ci;
    else if (ci && !ficaMini && !miniGuia && !abrindoPassivo && farolsinal_uso_tocada)
      { farolsinal_uso_tocada(ci); if (usofil_tocou) usofil_tocou(ci->imdb); }
    // So o CH+/- feito dentro do PiP (player_manter_mini) mantem a miniatura
    // na troca — o stream velho segue no ar ate a fonte nova chegar pelo
    // fluxo de sempre. Qualquer outra abertura (OK no guia, filme, serie)
    // volta a tela cheia e para o video do canto.
    // `miniGuia` armado pelo app (player_mini_no_guia) ANTES da busca tambem
    // manda a sessao nova direto para o preview — inclusive na conta
    // limitada, onde querMini e 0 (a conexao velha ja foi solta).
    if ((ficaMini || miniGuia) && canalSessao) { mini = 1; aberto = 0; }
    else if (mini || ficaMini) { mini = 0; miniGuia = 0; video_parar(); }
    else miniGuia = 0;
    janAtiva = 0;
    // O piso de arte conta o PiP: video no ar (mini/comVideo) com a UI toda
    // interativa e o pior caso do #415 — o comentario antigo prometia e o
    // `aberto=0` da miniatura desligava (rev #415).
    avisarCascaAberto(aberto || mini || comVideo);
    // Sempre: sem titulo proprio (canal, ajuste desligado) o pedido vazio apaga
    // a guia do titulo anterior.
    parental_pedir(ci && !canalSessao && ajustes_classif_player() ? ci->imdb : NULL);
    // A grade EPG comeca a baixar ja: o banner "agora/a seguir" do OSD e o
    // overlay do guia dependem dela. Idempotente.
    if (canalSessao) { guia_carregar(); epg_iniciar(); } }
  recolhidosPorVoltar = 0;
  tocando = 1; pausaPessoa = 0; retomandoSalto = 0; visivel = 1; anim = 0.0f; entrada = 0.0f; soBarra = 0; cheio = 1.0f; fileira = 1.0f; seekAnim = 0.0f;
  seekCurva = (PlrCurvaAnim){0}; capFocoCurva = (PlrCurvaAnim){0};
  skipCurva = (PlrCurvaAnim){0}; rebufCurva = (PlrCurvaAnim){0};
  erroCurva = (PlrCurvaAnim){0}; retomarCurva = (PlrCurvaAnim){0};
  skipAnim = 0.0f; rebufAnim = 0.0f; erroAnim = 0.0f; retomarAnim = 0.0f;
  skipAnimAtivo = 0; erroAnimAtivo = 0; retomarAnimAtivo = 0; rebufMostrouEm = 0;
  retomarDialogo = 0; retomarBotao = 0;
  // Quem tocou em "Retomar" na ilha ja respondeu a pergunta P8.
  retomarPerguntado = retomarDecidido[0] && temFixo && !strcmp(itemFixo.imdb, retomarDecidido);
  retomarDecidido[0] = 0;
  retomarPergPos = 0.0; retomarPergDur = 0.0; retomarPergSeekFeito = 0;
  memset(&desfazer, 0, sizeof desfazer); guardaPedida = 0; gravou_ok = 0;
  avisoSemPrevia = PREVIA_PENDENTE;
  seekrSemChaveAvisado = 0; capUltSel = -1; capFocoDesde = 0;
  memset(capTexConhecido, 0, sizeof capTexConhecido);
  opcoesFecharAgora(); (void)central_consumir_retorno_opcoes();
  pedFontes = pedSense = erroFonte = pedFaixas = pedProxT = pedProxE = trocaEpisodio = 0; inicioImagem = 0;
  erroBotao = 0; erroFarolAcao = FAROL_A_NENHUMA; pedFarolAcao = 0;
  pedParte = 0; fimProprio = 0; partesEofVisivel = 0; partesEofFicar = 0; bloquearPausaQuadro = 0; partescartao_zerar();
  durFonteAvisada = durFontePulou = pedProximaFonte = durFonteCurta = durFonteForaCache = 0;
  durFonteAcaoAte = 0; durFonteSkipEm = 0; durFonteManter = 0;
  durDivDialogo = 0; durDivBotao = 0; durDivAvaliada = 0;
  outroCorteZerar();
  avVarTentadasN = 0; avUrlTentadasN = 0; avFailoverHops = 0;
  avVarAtualId[0] = 0; avVarAtualRot[0] = 0;
  abrindoExp = 0; abrindoT = 0.0f; abrindoDesde = 0; prontoAnel = 0;
  memset(&cine, 0, sizeof cine);
  cine.calado = 1;
  erroTitulo[0] = erroDica[0] = 0; erroDicaGeral = 0;
  pedGuia = pedZap = pedGuiaCheio = 0;
  zapEst.pend = 0; bannerAV = 0.0f; botaoAV = 0; infoAV = 0; pedRecarregar = 0; pedUltimo = 0; pedNumero = 0; ltv_dig_limpar(&digitosCanal);
  avLat0 = -1.0; avAtraso = 0.0; avPausaDesde = 0;
  confirmacaoTransporteRetida = 0;
  retomadaAplicada=0; semRetomada=0; retomarFonteSeg = -1.0; pontoRecusado = 0; baseT = baseE = -1;
  pfAbrir();
  // O ponto antigo do Start over so vale para a sessao que o armou (a troca de
  // fonte o rearma por player_recomecar, que app.c repete com a intencao).
  memset(&recomeco, 0, sizeof recomeco); recomecoPedido = 0;
  recomecoPontoArquivoIni = -1.0; recomecoPontoArquivoId = -1;
  recomecoPontoArquivoItem = -1; recomecoPontoArquivoUsenet = -1;
  sessaoPassiva = sessaoMinhaNoite = 0;
  abertoEm = SDL_GetTicks(); medirAbertura = 1; tocouMedido = 0; loadEm = 0;
  retomarSeg = 0.0;
#if defined(NV_ANDROID) || defined(NV_WEBOS) || defined(NV_TPK) || defined(NV_APPLE_AVPLAYER) || defined(NV_DESKTOP_MPV)
  retomadaNaPreparacao = 0;
#endif
  osdnReiniciar();
  transporteInicio();
  memset(focoB, 0, sizeof focoB);
  posSeg = 0.0f; relogio_zerar(&relLeg); velmed_zerar(&velMed);
  ultimoInput = SDL_GetTicks();
  esperandoFonte = (url == NULL);
  // Legenda externa e da sessao que acabou, nao desta.
#ifdef NV_ANDROID
  if (preTitulo.adotado && preTitulo.legenda && !preTitulo.mkv) faixas_reiniciar_preparada();
  else
#endif
    faixas_reiniciar();
  // F07: volume back to 100% and the cache report of the last title forgotten.
  cacheboost_sessao();
  // O modo de proporcao e do APARELHO, nao da sessao: reler aqui e o que faz
  // "Zoom cinema" continuar valendo no filme seguinte, como no web.
  prefsLer();
  // #202: Proporcao padrao (Ajustes > Reproducao). So em memoria: o arquivo
  // guarda o ultimo modo escolhido na mao, que continua valendo para "Ultimo usado".
  { int pad = ajustes_proporcao_padrao(); if (pad >= 0 && pad < PLR_ASP_N) aspecto = pad; }
  toastAte = 0; toastTexto[0] = 0; avisouAudio = 0;
  // Reconexao so no filme/episodio: canal ao vivo tem o watchdog de app.c.
  video_definir_reconexao(!ehCanal());
  // Nome do capitulo no idioma do app quando o arquivo traz varios (mkv.c).
  mkv_capitulos_idioma(idioma_iso(ajustes_idioma()));
  video_definir_modo_live(ehCanal() ? modoCanal(url) : 0);
  // F07: seek cache for this open (live channels never; the backend also
  // refuses HLS/DASH). Arms only the next video_tocar: trailers stay uncached.
  cacheboost_backend_cache(ehCanal() ? 0 : ajustes_cache_seek_mb());
  modonoite_armar(ajustes_modo_noite());   // 2.1: night mode for this open (modonoite.h)
  epT = itemFixo.temporada; epE = itemFixo.episodio;
  armarTituloGuardado();
  cacheboost_backend_buffer(cacheboost_buffer_mb(ajustes_buffer_preset(), memlog_livre_mb()));
  loadEm = SDL_GetTicks();
  { char px[96], dc[NV_MEDIA_URL_MAX];
    if (url && *url) { memlog_evento("load"); memQuadroPendente = 1; }
    const CatItem *c = item();
    int bloqueado = c && !strcmp(c->tipo, "series") && travaui_segura(c->imdb, idxAtual(),
        c->temporada > 0 ? c->temporada : 1, c->episodio > 0 ? c->episodio : 1, NULL, NULL);
    if (url && *url && !bloqueado) {
      playinicio_carga(&inicioPlay, loadEm);
      farolFonteRegistrar(url, video_cabecalhos()[0] != 0);
      const char *u = directcache_preparar(url, video_cabecalhos(), dc, sizeof dc);
      avTsArmar(ehCanal() && !mini && !miniGuia);
      // #1087: a fonte VOD entra no proxy com os SEUS cabecalhos — sem isto o
      // proxy herdaria os do canal de Live TV anterior (e os vazaria a outro
      // provedor). Canais ficam fora: a rota do guia ja define os seus.
      if (!ehCanal()) proxyts_definir_cabecalhos(video_cabecalhos());
      comVideo = video_tocar(fonteDoCanal(proxyts_resolver(u, px, sizeof px)));
      pfEntrar(url);
    } else comVideo = 0; }
  zerarAssistido();
  mkvass_video_aberto(comVideo);
  legsync_auto_habilitar(ajustes_legenda_sync_auto());
  legref_fonte_local(mkvass_referencia);
  legref_fonte_cabecalhos(video_cabecalhos);   // a sincronia le o video com os cabecalhos do addon
  legsync_iniciar(comVideo && !xtream_url_limitada(video_url_atual()) ? video_url_atual() : "");   // F05: geracao nova, sem rede nem espera
  legsync_ui_ligar();   // F05: a linha de AutoSync do seletor de legendas (legendasui.c)
  aspArmar();
  aspProntoVisto = 0;
  aspDecoderVisto = 0;
  aplicarAspecto();

  const CatItem *c = item();
  ialegtrad_serie(c && !canalSessao ? c->tipo : NULL, c && !canalSessao ? c->imdb : NULL);
  float d = c ? duracaoDeMeta(c->meta) : 0.0f;
  duracaoSeg = d > 1.0f ? d : PLR_DUR_PADRAO;
  duracaoReal = durCurtaAvisado = durPassouAvisado = 0;

  // Identidade do episodio e independente do foco no painel de navegacao.
  //
  // AQUI O EPISODIO AINDA NAO E DEFINITIVO, e por isso esta chamada nao pode
  // descartar a lista de fontes (issue #101): o que entra e o progresso do
  // item ("Continuar assistindo"), e quem abriu diz o episodio de verdade na
  // linha seguinte (episodioDoDetalhe / cwTocar / player_definir_episodio em
  // app.c). Sem esta trava, tocar o E6 com o progresso no E5 jogaria fora a
  // busca que o detalhe ja tinha feito para o E6 — correto no resultado, e
  // alguns segundos de "abrindo fonte" cobrados por nada.
  //
  // Nada fica descoberto: app.c confere o dono da lista (stream_lista_do_alvo)
  // antes de reproduzir e refaz a busca se ela for de outro alvo.
  abrindoSessao = 1;
  player_definir_episodio(c ? c->temporada : 0, c ? c->episodio : 0);
  abrindoSessao = 0;
  if (url && *url && !comVideo) erroSemVideo();
}

// Contador da abertura, estável em seek, reenvio da fonte e atualização do catálogo.
unsigned player_reproducao_seq(void) { return dtsAvisoSessao; }
unsigned player_fonte_geracao(void) { return fonteAcaoGeracao; }
int player_aberto(void)    { return aberto; }
int player_visivel(void)   { return aberto && !juntosui_escolhendo_filme(); }
int player_quer_sair(void) { return pediuSair; }
#include "somplatina.inc"
static int conquistaDuckAtivo;

void player_duck_conquista(float db) {
  if (db < -0.05f) {
    if (!player_visivel() || player_eh_canal()) return;
    int pct = (int)lroundf(100.0f * powf(10.0f, db / 20.0f));
    if (pct < 0) pct = 0;
    if (pct > 100) pct = 100;
    video_volume(pct);
    conquistaDuckAtivo = 1;
  } else if (conquistaDuckAtivo) {
    video_volume(100);
    conquistaDuckAtivo = 0;
  }
}

static double credEfetivo(void);

// A-13: somente o aviso sobre o video tem o marco de 95% sem creditos.
// A folga do cartao do proximo episodio e da saida nao antecipa o aviso.
int player_regra_celebracao(double base, double tocado, double pos, double dur, double cred) {
  if (!isfinite(pos) || !isfinite(dur) || dur <= 1.0) return 0;
  if (cred > 1.0 && cred - dur > intro_creditos_janela(dur)) return 0;
  double marco = cred > 1.0 ? cred : dur * 0.95;
  int chegou = 0;
  return player_regra_visto(base, tocado, pos, pos >= marco, &chegou);
}

int player_concluiu_assistido(void) {
  if (!fontePrincipal() || !duracaoReal || esperandoFonte || erroFonte || video_falhou()) return 0;
  if (!isfinite(posSeg) || !isfinite(duracaoSeg) || duracaoSeg <= 1.0f) return 0;
  if (assistidoSeg < PLR_PROVA_MIN_S) return 0;
  // Numa fonte em partes o fim de um arquivo intermediario e so a fronteira
  // para a proxima parte; o filme inteiro so conclui na ultima (fecharSessao).
  { double vp, vd; int ultima = 1;
    if (partesVirt(&vp, &vd, &ultima) && !ultima) return 0; }
  double base = baseDur > 0.0 ? basePos : duracaoSeg * basePct / 100.0;
  if (!baseTocou || (baseDur > 0.0 && fabs(baseDur - duracaoSeg) > fmax(5.0, duracaoSeg * 0.02))) base = 0.0;
  return player_regra_celebracao(base, assistidoSeg, posSeg, duracaoSeg, credEfetivo());
}

void player_sair(void) {
  player_duck_conquista(0.0f);
  if (aberto) { saindo = 1; pediuSair = 1; }
}

// --- PRE-BUSCA LATERAL DA LEGENDA ------------------------------------------
// O pipeline abre imediatamente; mkvass colhe pelo playhead em fio proprio.
// Recusas do CDN seguem o recuo/fallback sem segurar o video.
#ifndef __EMSCRIPTEN__
static int temMkv(const char *t) {
  const char *p;
  for (p = t ? t : ""; (p = strchr(p, '.')) != NULL; p++)
    if (!strncasecmp(p, ".mkv", 4)) return 1;
  return 0;
}

// O ordinal da legenda que a legenda AUTOMATICA vai ligar, pela mesma regra
// (ling_legenda_auto, embutida primeiro). Os idiomas vem do cabecalho do
// arquivo, na ordem das TrackEntry — a mesma ordem da lista da TV.
static int escolherLegendaPrebusca(const char *const *idiomas, int n) {
  int r = ling_legenda_auto(ling_legenda(), idiomas, n, 1, NULL, 0, 1);
  return r >= 0 && r < n ? r : -1;
}

static int prebuscaCabe(const char *url) {
  const char *pref = ling_legenda();
  const Stream *s = stream_item(stream_atual());
  if (mini || ehCanal() || !url || !*url || xtream_url_limitada(url)) return 0;
  if (!pref || !*pref || !strcasecmp(pref, "none")) return 0;
  if (s && strcmp(s->url, url)) s = NULL;     // torrent resolvido: a url e outra
  if (s && s->mp4) return 0;
  return temMkv(url) || (s && (temMkv(s->arquivo) || temMkv(s->descricao) || temMkv(s->rotulo)));
}
#endif

#ifdef NV_ANDROID
static int escolherLegendaPreTitulo(const char *const *idiomas, int n, const void *contexto) {
  const char *pref = contexto;
  return ling_legenda_auto(pref ? pref : "", idiomas, n, 1, NULL, 0, 1);
}
void player_precarregar_cancelar(unsigned token) {
  if (token && preTitulo.token != token) return;
  if (preTitulo.mkv) mkvass_preparo_cancelar(&preTitulo.mkv);
  else if (preTitulo.legenda && (!preTitulo.adotado || !comVideo)) mkvass_parar();
  video_precarregar_cancelar(token);
  memset(&preTitulo, 0, sizeof preTitulo);
}
static int preTituloComecarVideo(void) {
  preTitulo.nativo = (preTitulo.proximo ? video_precarregar_proximo : video_precarregar)(
      preTitulo.url, preTitulo.cab, preTitulo.segundos, preTitulo.pct,
      preTitulo.buffer, preTitulo.cacheMb, preTitulo.token, preTitulo.audio, preTitulo.kbps);
  return preTitulo.nativo;
}
unsigned player_precarregar_novo_token(void) {
  unsigned token;
  do { token = (atomic_fetch_add_explicit(&preTituloTokens, 1, memory_order_relaxed) + 1) & 0x7fffffffu; }
  while (!token);
  return token;
}
static int preTituloCriar(int indiceCatalogo, int t, int e, const Stream *s, unsigned token, int proximo) {
  CatItem copia;
  const CatItem *c;
  if (proximo) {
    // Uma publicacao pode ocorrer ate entre a reancoragem e esta leitura.
    // Validar a mesma copia da qual sairao o percentual e a chave local.
    if (!temFixo || !itemIdentidadeAtual() ||
        !cat_copiar_item(indiceCatalogo, &copia) ||
        !proximopreparo_mesma_serie(&copia, itemFixo.imdb, itemFixo.tipo)) return 0;
    c = &copia;
  } else c = cat_item(indiceCatalogo);
  const char *pref;
  int serie;
  if (!ajustes_fonte_precarregar() || !token || !c || !s || !s->url[0] || mini || retido ||
      xtream_url_limitada(s->url)) return 0;
  if (proximo ? (!aberto || !comVideo) : (aberto || video_ativo())) return 0;
  // Na ficha sem video, Original pertence ao titulo que sera aberto. O Next
  // apenas copia a politica atual, sem alterar o idioma da sessao em curso.
  if (!proximo) ling_definir_original(extras_idioma_original());
  pref = ling_legenda();
  player_precarregar_cancelar(0);
  preTitulo.token = token; preTitulo.proximo = proximo; preTitulo.kbps = stream_kbps(s);
  snprintf(preTitulo.url, sizeof preTitulo.url, "%s", s->url);
  snprintf(preTitulo.cab, sizeof preTitulo.cab, "%s", s->cabecalhos);
  snprintf(preTitulo.idioma, sizeof preTitulo.idioma, "%s", pref ? pref : "");
  snprintf(preTitulo.audio, sizeof preTitulo.audio, "%s", ling_audio());
  preTitulo.buffer = cacheboost_buffer_mb(ajustes_buffer_preset(), memlog_livre_mb()); preTitulo.cacheMb = ajustes_cache_seek_mb();
  serie = proximo || !strcmp(c->tipo, "series");
  if (c->progresso > 0 && c->progresso < ajustes_cw_concluido() &&
      (!serie || (t == c->temporada && e == c->episodio))) {
    char chave[48]; ProgRegistro r;
    preTitulo.pct = c->progresso;
    prog_chave(chave, sizeof chave, c->imdb, serie ? t : 0, serie ? e : 0);
    if (prog_por_chave(chave, &r))
      preTitulo.segundos = player_regra_retomada_inicial(r.posSeg, r.durSeg,
          c->progresso, ajustes_cw_concluido());
  }
  // O contexto independente colhe a legenda enquanto o video aquece. O
  // proximo episodio nao troca o worker nem a legenda da reproducao atual.
  if (pref && *pref && strcasecmp(pref, "none") && !s->mp4 &&
      (temMkv(s->url) || temMkv(s->arquivo) || temMkv(s->descricao) || temMkv(s->rotulo))) {
    preTitulo.mkv = mkvass_preparo_criar(s->url, escolherLegendaPreTitulo,
        preTitulo.idioma, sizeof preTitulo.idioma, preTitulo.pct / 100.0);
    preTitulo.legenda = preTitulo.mkv != NULL;
    preTitulo.desde = SDL_GetTicks();
  }
  if (preTituloComecarVideo()) return 1;
  player_precarregar_cancelar(token);
  return 0;
}
int player_precarregar_fonte(int indiceCatalogo, int t, int e, int indiceFonte, unsigned token) {
  return preTituloCriar(indiceCatalogo, t, e, stream_item(indiceFonte), token, 0);
}
int player_precarregar_proxima_fonte(int indiceCatalogo, int t, int e, const Stream *s, unsigned token) {
  // A legenda atual e o preparo futuro possuem contextos independentes.
  return preTituloCriar(indiceCatalogo, t, e, s, token, 1);
}
int player_precarregar_estado(unsigned token) {
  int estado;
  if (!token || preTitulo.token != token) return 0;
  if (!preTitulo.nativo) {
    if (!preTituloComecarVideo()) return 0;
  }
  estado = video_precarregar_estado(token);
  if (estado == 2 && preTitulo.mkv && mkvass_preparo_fase(preTitulo.mkv) == 1 &&
      SDL_GetTicks() - preTitulo.desde < MKVASS_PREBUSCA_MS) return 1;
  return estado;
}
void player_precarregar_adotar(unsigned token) {
  if (!token || preTitulo.token != token) return;
  preTitulo.adotado = 1;
  video_precarregar_adotar(token);
}
// A folha reinicia seus controles sem cancelar a legenda que este Play adota.
// Troca de posicao/idioma usa a pre-busca normal; nunca aplica a janela antiga.
static int preTituloLegendaUsar(const char *url) {
  const char *pref = ling_legenda();
  double segundos = retomarFonteSeg >= 0.0 ? retomarFonteSeg : retomarSeg;
  double pct = !semRetomada && segundos <= 0.0 ? retomarPct : 0.0;
  int ok = preTitulo.adotado && preTitulo.legenda &&
      !strcmp(preTitulo.url, url) && !strcmp(preTitulo.idioma, pref ? pref : "") &&
      fabs(preTitulo.segundos - segundos) < 0.001 &&
      (segundos > 0.0 || fabs(preTitulo.pct - pct) < 0.001);
  if (!ok) {
    if (preTitulo.adotado && preTitulo.legenda) player_precarregar_cancelar(preTitulo.token);
    return 0;
  }
  // O player anterior ja fechou. Transfere o mesmo worker, cabecalho e
  // blocos; nao repete Ranges nem substitui a legenda enquanto ele toca.
  if (preTitulo.mkv && !mkvass_preparo_adotar(&preTitulo.mkv, url, preTitulo.pct / 100.0)) {
    player_precarregar_cancelar(preTitulo.token);
    return 0;
  }
  // O video nao espera a legenda: o worker adotado segue em paralelo.
  memset(&preTitulo, 0, sizeof preTitulo);
  return 1;
}
#endif

static int travaFonte(const char *url) {
  const CatItem *c = item();
  (void)url;
  if (!c || strcmp(c->tipo, "series") ||
      !travaui_segura(c->imdb, idxAtual(), epT, epE, NULL, NULL)) return 1;
  player_erro_fonte_motivo(i18n("Travar série"), i18n("Separados"));
  temUltimoFarol = 0;
  ultimoFarolTentativa = 0;
  ultimoFarolAddonId = 0;
  ultimoFarolSeq = 0;
  return 0;
}

// FAROL (PLANO 2.2): a abertura de fonte — tentativa/max e o backend. Toda
// abertura que grava FE_ABRIR rearma o primeiro quadro: a troca direta de
// fonte (player_definir_fonte, ex.: a renovacao do link Stalker em app.c)
// chega a este ponto sem passar pelo reset da tela, e o FE_PRONTO da fonte
// nova so sai se inicioImagem/prontoAnel zerarem aqui.
static void farolAbrir(void) {
  inicioImagem = 0; prontoAnel = 0;
  farol_ev(FM_PLAYER, FE_ABRIR, 0, tentativaN, tentativaM, NV_FAROL_BACKEND);
}
// FAROL (PLANO 2.2): o ponto unico de rearm do ciclo do anel para uma carga
// nova da fonte — FE_ABRIR, primeiro quadro pendente e o relogio (loadEm)
// que o campo `a` do FE_PRONTO mede. Usam-no a troca de fonte
// (tocarFonteInterno) e a recarga manual do VOD (player_recarregar_vod), nas
// quatro plataformas: o pedido do dono e o mesmo.
// A REABERTURA INTERNA por seek (convReabrir/abrirSessao/cdnRenovar no TPK,
// native-seek-reload do DTS no webOS) fica FORA do ciclo por decisao: e a
// mesma fonte reabrindo por dentro do backend, nao uma abertura do usuario.
// Ela nao toca no trio inicioImagem/prontoAnel/memQuadroPendente — se o
// FE_PRONTO ainda estiver armado, a primeira amostra da sessao reaberta o
// completa; se ja disparou, nada acontece. Nenhum dos dois estados bloqueia
// a proxima abertura real, que sempre rearma aqui.
static void farolRearmar(void) {
  farolAbrir();
  loadEm = SDL_GetTicks();   // #202: do pipeline ao primeiro quadro ("[player] load->1o quadro")
  playhistorico_abrir(NULL, NULL);
  playinicio_carga(&inicioPlay, loadEm);
  memlog_evento("load"); memQuadroPendente = 1;
}
static int partesAtiva(void);
static void tocarFonteInterno(const char *url);
static void tocarFonteInterno(const char *url) {
  directcache_encerrar();
  farolTentativaIniciar();
  if (!travaFonte(url)) return;
  legTempZerar();
  farolFonteRegistrar(url, video_cabecalhos()[0] != 0);
  marco("abrir: url ao pipeline");
  farolRearmar();
#ifdef NV_PLAYHISTORICO_ATIVO
  if (inicioPlay.ativo && !inicioPlay.estavel && !inicioComBuffer && !mini && !sessaoPassiva && !ehCanal() &&
      retomarFonteSeg < 0.0 && !retomarPct && retomarSeg <= 0.0 && stream_atual() >= 0)
    playhistorico_abrir(stream_item(stream_atual()), url);
  inicioComBuffer = 0;
#endif
  skipLiberado = 0;
  video_definir_reconexao(!ehCanal());
  // Nome do capitulo no idioma do app quando o arquivo traz varios (mkv.c).
  mkv_capitulos_idioma(idioma_iso(ajustes_idioma()));
  video_definir_modo_live(ehCanal() ? modoCanal(url) : 0);
  cacheboost_backend_cache(ehCanal() ? 0 : ajustes_cache_seek_mb());   // F07, ver player_abrir
  modonoite_armar(ajustes_modo_noite());
  armarTituloGuardado();
  cacheboost_backend_buffer(cacheboost_buffer_mb(ajustes_buffer_preset(), memlog_livre_mb()));
#ifdef NV_TPK
  // TorBox burn-in starts Off on HDR (tbburn.h, owner 13/11): the source's own
  // HDR badge, known before the open (the file's colour info is video_tpk.c's).
  { const Stream *hs = !ehCanal() && stream_atual() >= 0 ? stream_item(stream_atual()) : NULL;
    tbburn_hdr_fonte(hs && (badges_fonte_hdr_marca(hs->badges) >= 0 || hs->dolbyVision)); }
#endif
  { char px[96], dc[NV_MEDIA_URL_MAX];
    const char *playUrl = url && *url ? directcache_preparar(url, video_cabecalhos(), dc, sizeof dc) : url;
    avTsArmar(ehCanal() && !mini && !miniGuia);
    if (!ehCanal()) proxyts_definir_cabecalhos(video_cabecalhos());   // #1087: idem a abertura acima
#if defined(NV_ANDROID) || defined(NV_APPLE_AVPLAYER)
    double ponto = retomarFonteSeg >= 0.0 ? retomarFonteSeg : retomarSeg;
    // P8 (F11-25): o video ja abre NA POSICAO SALVA mesmo quando a pergunta
    // "Retomar" vai aparecer; ela so pausa o quadro aberto (zero seek tardio).
    // O progresso em segundos já passou pelo piso em player_regra_retomada_inicial.
    // O outro valor possível é um capítulo escolhido, que pode começar antes.
    retomadaNaPreparacao = !ehCanal() && (retomarFonteSeg >= 0.0 ||
                            (!semRetomada && (retomarSeg > 0.0 || retomarPct > 0)));
    if (retomadaNaPreparacao) {
      if (ponto > 0.0) marco("abrir: ponto salvo vai na abertura (segundos)");
      else marco("abrir: ponto salvo vai na abertura (percentual)");
    }
    comVideo = video_tocar_retomada(fonteDoCanal(proxyts_resolver(playUrl, px, sizeof px)),
                                    retomadaNaPreparacao ? ponto : 0.0,
                                    retomadaNaPreparacao && retomarFonteSeg < 0.0 && ponto <= 0.0 ? retomarPct : 0.0);
    if (!comVideo) retomadaNaPreparacao = 0;
#elif defined(NV_TPK)
    double ponto = retomarFonteSeg >= 0.0 ? retomarFonteSeg : retomarSeg;
    // P8 (F11-25): o host ja abre NA POSICAO SALVA; a pergunta so pausa o quadro.
    retomadaNaPreparacao = !ehCanal() && (retomarFonteSeg >= 0.0 ||
                            (!semRetomada && (retomarSeg > 0.0 || retomarPct > 0)));
    if (retomadaNaPreparacao) marco("abrir: ponto salvo vai na abertura (.tpk)");
    comVideo = video_tocar_retomada(fonteDoCanal(proxyts_resolver(url, px, sizeof px)),
                                    retomadaNaPreparacao ? ponto : 0.0,
                                    retomadaNaPreparacao && retomarFonteSeg < 0.0 && ponto <= 0.0 ? retomarPct : 0.0);
    if (!comVideo) retomadaNaPreparacao = 0;
#elif defined(NV_WEBOS) || defined(NV_DESKTOP_MPV)
    double ponto = retomarFonteSeg >= 0.0 ? retomarFonteSeg : retomarSeg;
    // P8 (F11-25): a abertura ja vai NA POSICAO SALVA; a pergunta so pausa o quadro.
    retomadaNaPreparacao = !ehCanal() && (retomarFonteSeg > 1.0 ||
                            (!semRetomada && retomarSeg > 1.0));
    if (retomadaNaPreparacao) {
#ifdef NV_DESKTOP_MPV
      marco("abrir: ponto salvo vai na abertura (mpv)");
#else
      marco("abrir: ponto salvo vai na abertura (webOS)");
#endif
    }
    comVideo = video_tocar_retomada(fonteDoCanal(proxyts_resolver(playUrl, px, sizeof px)),
                                    retomadaNaPreparacao ? ponto : 0.0, 0.0);
    if (comVideo && retomadaNaPreparacao) {
      // Fonte trocada depois da primeira retomada: sem ack da opcao nativa, o
      // fallback precisa poder conferir esta nova abertura tambem.
      retomadaAplicada = 0;
    }
    if (!comVideo) retomadaNaPreparacao = 0;
#else
    comVideo = video_tocar(fonteDoCanal(proxyts_resolver(playUrl, px, sizeof px)));
#endif
  }
  if (comVideo && juntos_precarregando()) player_juntos_pausar(1);
#ifdef NV_TPK
  // TorBox burn-in (tbburn.h): what the add-on said about this source, to find
  // the file in the TorBox account if an embedded ASS track is chosen.
  if (comVideo && !ehCanal()) {
    const Stream *fs = stream_atual() >= 0 ? stream_item(stream_atual()) : NULL;
    tbburn_fonte(video_url_atual(), fs ? (fs->hashTorrent[0] ? fs->hashTorrent : fs->infoHash) : "",
                 fs ? fs->arquivo : "", fs ? fs->tamanhoBytes : 0);
    // The show, for the burned choice remembered per show (same key as Main's).
    { const CatItem *ci = cat_item(player_indice());
      char tit[64] = "";
      if (ci) legmem_id_titulo(ci->imdb[0] ? ci->imdb : ci->titulo, tit, sizeof tit);
      tbburn_titulo(tit); }
  }
#endif
  zerarAssistido();
  mkvass_video_aberto(comVideo);
  aspArmar();
  if (!comVideo) {
    // FAROL: recusa sincrona na abertura — causa e codigo, nunca a URL.
    { int http = 0, causa = fontesonda_causa(video_erro_texto(), &http);
      FarolErro fe; char cs[24];
      farolerro_ler(NV_FAROL_PLAT, video_erro_texto(),
                    video_registro_negado() ? -1027 : 0, &fe);
      farol_ev(FM_FONTE, FE_RECUSA_SINC, 2, causa, http,
               farolcod_anel(&fe, NV_FAROL_PLAT, cs, sizeof cs)); }
    fontesonda_recusa(url, video_erro_texto(), 1);
    erroSemVideo();
  }
  // No PiP a fonte nova retoca o mesmo canto — o destino de tela cheia do
  // aplicarAspecto so vale com a tela aberta.
  if (mini) janelaMandar(miniDestino());
  else aplicarAspecto();
}
#ifdef NV_ANDROID
static void sairParaExterno(void) { if (aberto) { player_inicio_saida(PS_EXTERNO); saindo = 1; pediuSair = 1; } }
#endif
int player_externo_disponivel_tentativa(uint64_t tentativa) {
#ifdef NV_ANDROID
  if (!tentativa || !temUltimoFarol || !ultimoFarolTentativa ||
      ultimaFonteTentativa != tentativa || ultimoFarolTentativa != tentativa)
    return 0;
  if (!ultimaFonteUrl[0] || ultimaFonteTemCabs ||
      (player_aberto() && video_cabecalhos()[0])) return 0;
  {
    const CatItem *c = ultimaFonteTemItem ? &ultimaFonteItem : item();
    // Um token renovado avanca a sessao e nao muda quem assiste: o cartao
    // continua oferecido. Outro perfil ou outra conta fecham a oferta.
    uint64_t identidade = ultimaFonteTemItem ? ultimaFonteIdentidade : itemIdentidade;
    int t = ultimaFonteTemItem ? ultimaFonteEpT : epT;
    int e = ultimaFonteTemItem ? ultimaFonteEpE : epE;
    int ix = ultimaFonteTemItem ? ultimaFonteIdx : idxAtual();
    if ((ultimaFonteTemItem || temFixo) && perfis_identidade_geracao() != identidade)
      return 0;
    if (c && !strcmp(c->tipo, "series")) {
      if (c->imdb[0]) {
        int achado = cat_indice_titulo(c->imdb, ix);
        ix = achado >= 0 ? achado : -1;
      } else {
        ix = -1;
      }
      if (travaui_segura(c->imdb, ix, t, e, NULL, NULL))
        return 0;
    }
  }
  extplayer_atualizar_apps();
  return extplayer_n_apps() > 0;
#else
  (void)tentativa;
  return 0;
#endif
}

int player_externo_disponivel(void) {
  return player_externo_disponivel_tentativa(player_ultimo_erro_tentativa());
}

int player_abrir_externo_tentativa(uint64_t tentativa) {
#ifdef NV_ANDROID
  // O pedido veio do cartao do Resolver ("Player externo"), nao do ajuste:
  // externo na marra, sem a pergunta "Onde reproduzir?". Vale tambem com o
  // player fechado (Resolver aberto por Ajustes): usa a URL e o titulo
  // guardados da tentativa diagnosticada e, sem player aberto, nunca dispara o
  // pipeline interno em segundo plano se a Intent falhar.
  const CatItem *c = ultimaFonteTemItem ? &ultimaFonteItem : item();
  char url[NV_MEDIA_URL_MAX];
  const char *cabs = aberto ? video_cabecalhos() : (ultimaFonteTemCabs ? "x" : "");
  if (!player_externo_disponivel_tentativa(tentativa)) return 0;
  snprintf(url, sizeof url, "%s", ultimaFonteUrl);
  return extplayer_forcar(url, c ? c->titulo : "", cabs,
                          aberto ? tocarFonteInterno : NULL,
                          aberto ? sairParaExterno : NULL);
#else
  (void)tentativa;
  return 0;
#endif
}

int player_abrir_externo(void) {
  return player_abrir_externo_tentativa(player_ultimo_erro_tentativa());
}
static void tocarFonte(const char *url) {
#ifdef NV_ANDROID
  const CatItem *c = item();   // #501: Interno / Externo / Perguntar sempre
  if (!juntos_no_player() && extplayer_tentar(url, c ? c->titulo : "", c && artehero_eh_anime(c), tocarFonteInterno, sairParaExterno)) return;
#endif
  tocarFonteInterno(url);
}
// A TELA DO DOLBY VISION EM MKV (dvtela.h). O relogio dela e o do quadro do
// player (dvAgora), o mesmo que as teclas usam: a espera do OK que sobra do
// Play e medida na mesma regua da entrada.
static Uint32 dvAgora;
static Uint32 dvRelogio(void) { return dvAgora ? dvAgora : SDL_GetTicks(); }
// A fonte nova vai tentar Dolby Vision em MKV? Entra a tela desde ja, no lugar
// do "Abrindo fonte"; uma fonte que nao vai sai dela (a troca automatica de
// fonte pode cair numa sem DV).
static void dvTelaFonte(const char *url) {
  const CatItem *c = item();
  if (!mini && !ehCanal() && video_dv_candidato(url)) {
    dvtela_definir_arte(c && c->backdrop[0] ? artehero_url(c) : "");
    dvtela_entrar(dvRelogio());
    video_dv_tela(1);
  } else if (dvtela_ativa()) {
    dvtela_sair(DVT_SAIDA_FONTE, dvRelogio());
    video_dv_tela(0);
  }
}
// O arquivo fica em HDR10: a nota de uma linha na ilha, com o motivo. A
// conexao lenta e o caminho que nao abriu ja tem a nota do app.c
// (video_dv_recuo_consumir); as outras saem daqui.
static void dvTelaNota(int recusa, int perfil) {
  char t[160];
  t[0] = 0;
  if (recusa == VIDEO_DV_NAO_SEM_DV)
    snprintf(t, sizeof t, "%s", i18n("Este arquivo não tem Dolby Vision. Tocando em HDR10."));
  else if (recusa == VIDEO_DV_NAO_PERFIL)
    snprintf(t, sizeof t, i18n("Dolby Vision perfil %d não toca nesta TV. Tocando em HDR10."), perfil);
  else if (recusa == VIDEO_DV_NAO_AUDIO)
    snprintf(t, sizeof t, "%s", i18n("O áudio deste arquivo não passa pelo Dolby Vision. Tocando em HDR10."));
  else if (recusa == VIDEO_DV_NAO_SONDA)
    snprintf(t, sizeof t, "%s", i18n("Não deu para ler o arquivo. Tocando em HDR10."));
  // VIDEO_DV_NAO_CONTENTOR (o arquivo nao e Matroska): sem nota. O player da TV
  // segue tocando o MP4/TS como tocaria sem a tela — no MP4 o DV e o da TV.
  // VIDEO_DV_NAO_RPU (P8.1 cujos quadros DV a sonda nao alcancou): sem nota
  // tambem. A TV toca do jeito dela, muitas vezes em Dolby Vision (log do
  // testador 15/11: "profile 8 doesn't play" com a imagem em DV).
  if (!t[0]) return;
  // No relogio do quadro (como o aviso do audio que a TV nao toca): a nota
  // nasce no mesmo quadro em que a tela comeca a esvair.
  snprintf(toastTexto, sizeof toastTexto, "%s", t);
  snprintf(toastIcone, sizeof toastIcone, "aj_tv"); toastCor = PLR_TOM_LIMITE;   // F2Cwo: recuo do DV em ambar
  toastAte = dvRelogio() + 7000u;
}
// Por quadro: os sinais reais do backend para a maquina, e o que cada saida
// pede (o som do HDR10 de volta, a nota, a escolha da pessoa).
static void dvTelaAtualizar(float dt, Uint32 agora) {
  VideoDvFase f;
  DvtelaSinais s;
  int saiu;
#ifdef NV_PLAYER_DEBUG
  { static int posto; if (getenv("NUVIO_TESTE_DV") && !posto && player_carregando()) { posto = 1; dvtela_entrar(agora); } }   // captura
#endif
  if (!dvtela_visivel()) return;
  // The key that turned the normal opening into the card (abrecine_tecla) holds for the DV screen.
  if (dvtela_ativa())
    dvtela_apresentacao(ajustes_abertura_detalhada() || cine.detalhada);
  memset(&s, 0, sizeof s);
  if (dvtela_ativa()) {
    video_dv_fase(&f);
    s.sessao = f.sessao; s.sondado = f.sondado; s.perfil = f.perfil;
    s.audioTrocado = f.audioTrocado;
    snprintf(s.audioDe, sizeof s.audioDe, "%s", f.audioDe);
    snprintf(s.audioPara, sizeof s.audioPara, "%s", f.audioPara);
    s.caminho = f.caminho; s.fonteAberta = f.fonteAberta; s.carregado = f.carregado;
    s.dvConfirmado = f.dvConfirmado; s.tocando = f.tocando; s.recusa = f.recusa;
    // Erro de fonte do player (prazo, recusa da TV) tambem encerra: o cartao
    // de erro de sempre e quem oferece Abrir fontes / Voltar.
    s.falhou = f.falhou || erroFonte;
  }
#ifdef NV_PLAYER_DEBUG
  if (getenv("NUVIO_TESTE_DV")) { s.sessao = 1; s.sondado = 1; s.perfil = 8; s.audioTrocado = 1; snprintf(s.audioDe, sizeof s.audioDe, "A_TRUEHD"); snprintf(s.audioPara, sizeof s.audioPara, "A_EAC3"); s.caminho = 1; s.recusa = 0; s.falhou = 0; }   // captura
#endif
  saiu = dvtela_atualizar(&s, dt, agora);
  if (!saiu) return;
  video_dv_tela(0);
  if (saiu == DVT_SAIDA_RECUSA) dvTelaNota(dvtela_estado()->recusa, dvtela_estado()->perfil);
}

// So depois do loadCompleted. Antes disso o pipeline ainda nao pos nada no
// plano de hardware, e furar a superficie cedo trocava a arte por um retangulo
// PRETO enquanto o fluxo abria — que era o "clica em reproduzir e fica preto".
void player_definir_retomada_fonte(double segundos) {
  // Uma fonte curta que cai logo no comeco nao troca o ponto salvo pelo comeco.
  if (pontoRecusado && segundos < 30.0) return;
  if ((aberto || mini) && !ehCanal() && isfinite(segundos) && segundos >= 0.0) {
    retomarFonteSeg = segundos;
    desfazerLargar();   // ponto de uma sessao em curso, nao do Continuar
    // A fonte do meio que nunca abriu conserva a ultima duracao conhecida.
    if (duracaoReal) { durTrocaSeg = duracaoSeg; durTrocaNova = 0; durTrocaFonte = stream_atual(); }
  }
}
// Reabertura pelo Sense: a guarda da fonte curta atravessa o player_abrir.
double player_ponto_recusado(void) { return pontoRecusado ? pontoRecusadoSeg : 0.0; }
void player_repor_ponto_recusado(double seg) {
  if (!(seg > 0.0)) return;
  pontoRecusadoSeg = seg; pontoRecusado = 1;
  recomecoArmar();
}
double player_retomada_fonte_pendente(void) {
  return (aberto || mini) && !ehCanal() && (!retomadaAplicada || pfDevolver) ? retomarFonteSeg : -1.0;
}

static int recuperacaoTV(void) {
  return aberto && !saindo && !mini && !miniGuia && !ehCanal() && !trocaEpisodio &&
         layout_tv_ativo() && !telefoneui_ativo() && !retomandoFundo();
}

// Folha, Central, tela do Dolby Vision e guia de add-on passam na frente: ela
// espera e aparece quando a camada fecha.
static int outroCorteNaTela(void) {
  return player_outro_corte_aberta() && !erroFonte && !addonguia_aberto() && !dvtela_visivel() && !central_aberta() &&
         !stream_folha_aberta() && stream_folha_anim() < 0.05f && !faixas_aberta() && !episodios_aberto();
}

static int recuperacaoInterrompida(void) {
  return pausaPessoa || scrubbing || retomandoSalto || creditosAuto.buscaPendente ||
         retomarDialogo || durDivDialogo || pedRecarregar;
}

static int recuperandoNaIlha(void) {
  return recuperacao.ativa && !saindo && !erroFonte && !ehCanal() && !dvtela_visivel();
}

// Entre parar a fonte e aplicar o ponto na proxima, "tocando" e a intencao
// da retomada. Uma tecla nao pode pausar um decoder ausente ou trocar o alvo.
static int recuperacaoSemVideo(void) {
  return recuperandoNaIlha() && !pfSegurando && (!comVideo || esperandoFonte || !video_pronto() || !retomadaAplicada);
}

static int recuperacaoIgnoraTecla(SDL_Keycode k) {
  if (!recuperacaoSemVideo()) return 0;
  if (k == SDLK_PAUSE || k == SDLK_AUDIOPLAY) return 1;
  if (k == SDLK_LEFT || k == SDLK_RIGHT) return !visivel || barraFoco;
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE)
    return !visivel || barraFoco || skipFoco || capFoco || botao == PLR_PLAY;
  return 0; // Cima/Baixo revelam os atalhos. A fileira e suas folhas continuam navegaveis.
}

PlrRecuperacao player_recuperacao_automatica(void) {
  if (!recuperacaoTV() || recuperacaoInterrompida() || erroFonte) return (PlrRecuperacao){0};
  plr_recuperacao_esperar(&recuperacao, SDL_GetTicks(), comVideo ? video_bufferando_ms() : 0);
  return recuperacao;
}

void player_recuperacao_restaurar(PlrRecuperacao espera) {
  if (!espera.ativa || !recuperacaoTV() || erroFonte) return;
  recuperacao = espera;
  // A mesma sessao continua em tela cheia. Nao revelar a pagina de detalhe
  // durante a mola de entrada de uma abertura normal.
  entrada = 1.0f;
  aberturaPagina = 0;
  if (cine.calado) visivel = 0;
}

// --- O PONTO PELA LEGENDA ------------------------------------------------------
static PontoFalas *pfalas;
static int pfLigado;
static int pfSaiu;           // a fonte saiu e a proxima ainda nao entrou
static int pfAnterior;       // a que saiu nem usou o ponto: vale o da anterior
static int pfUsou;           // o arquivo de pfUrl ja tocou a partir do ponto, nesta ou em outra abertura
static int pfSemCasar;       // nao casou: se o ponto nao couber, avisar
static double pfDur, pfPontoExterna;
static double pfPosSaida;    // a posicao em que pfPontoExterna foi medido
static double pfPosInicio;   // a primeira posicao da fonte que toca (-1 = nenhuma)
static LegendaDocumento *pfExterna;
static char pfUrl[NV_MEDIA_URL_MAX], pfChave[160];

static void pfSoltarExterna(void) {
  legenda_documento_liberar(pfExterna); pfExterna = NULL;
}
static int buscaEmVoo(void);
static void pfContinuar(void) {
  if (!pfSegurando) return;
  pfSegurando = 0;
  if (comVideo && !pausaPessoa) { video_pausar(0); tocando = 1; }
}
// Outro titulo, episodio, perfil ou conta: nada do que havia vale.
static void pfContexto(void) {
  const CatItem *c = item();
  const char *titulo = !c ? "" : c->imdb[0] ? c->imdb : c->titulo;
  char ep[48], chave[sizeof pfChave];
  snprintf(ep, sizeof ep, "%d:%d:%llu", epT, epE, (unsigned long long)perfis_identidade_geracao());
  snprintf(chave, sizeof chave, "%d|%s|%s", perfis_ativo(), ep, titulo);
  if (!strcmp(chave, pfChave)) return;
  snprintf(pfChave, sizeof pfChave, "%s", chave);
  pontofalas_contexto(pfalas, titulo, ep, perfis_ativo());
  pfSoltarExterna();
  pfUrl[0] = 0; pfSaiu = pfTroca = pfSemCasar = 0; pfDur = 0.0;
  pfContinuar();
}
// Motor local (127.0.0.1) ou servidor na rede de casa (base/<hash>/<arquivo>).
static int pfP2p(const char *url) {
  if (strstr(url, "://127.0.0.1") || strstr(url, "://localhost")) return 1;
  const char *b = strrchr(url, '/');
  if (!b || b - url < 41 || b[-41] != '/' || !b[1] || b[1 + strspn(b + 1, "0123456789")]) return 0;
  return strspn(b - 40, "0123456789abcdefABCDEF") == 40;
}
static unsigned pfCondicoes(const char *url) {
  unsigned c = 0;
  if (ehCanal()) c |= PF_CANAL;
  if (partesAtiva()) c |= PF_PARTES;
  if (juntos_no_player()) c |= PF_JUNTOS;
  if (url && xtream_url_limitada(url)) c |= PF_CONEXAO_UNICA;
  if (url && pfP2p(url)) c |= PF_P2P;
  if (semRetomada && retomarFonteSeg < 0.0) c |= PF_DO_INICIO;
  return c;
}
static void pfDestruir(void) { pontofalas_destruir(pfalas); pfalas = NULL; }
// A cada titulo aberto: le a chave.
static void pfAbrir(void) {
  char *m = dados_ler("ponto_legenda");
  pfLigado = m != NULL && legref_disponivel();
  free(m);
  pfTroca = pfSegurando = pfSemCasar = pfMesma = pfDevolver = pfDevido = 0;
  if (!pfLigado) { if (pfalas) pfFechar(); return; }
  if (!pfalas) { pfalas = pontofalas_criar(NULL); if (pfalas) atexit(pfDestruir); else pfLigado = 0; }
}
static void pfFechar(void) {
  if (!pfalas) return;
  pontofalas_limpar(pfalas);
  pfSoltarExterna();
  pfUrl[0] = pfChave[0] = 0; pfSaiu = pfTroca = pfSemCasar = pfUsou = pfDevolver = pfDevido = 0;
}
// Antes de parar ou fechar a fonte que sai: a duracao e a legenda dela.
static void pfSair(void) {
  if (!pfLigado || pfSaiu || !pfUrl[0]) return;
  pfContexto();
  if (!pfUrl[0]) return;
  if (pfSegurando) pontofalas_cancelar(pfalas);
  pontofalas_fechar_fonte(pfalas);
  int usou = retomadaAplicada && !pfDevolver && duracaoReal && duracaoSeg > PLR_AVISO_MAX_S &&
             !(pontoRecusado && posSeg < 30.0f);
  // Reaberta e caida antes do ponto: ele ja e desta fonte, nao da anterior.
  if (usou) pfUsou = 1;
  pfAnterior = !pfUsou; pfDevolver = pfDevido = 0;
  // Reabrir o mesmo arquivo e cair de novo nao apaga a duracao ja conhecida.
  if (duracaoReal && duracaoSeg > PLR_AVISO_MAX_S) pfDur = duracaoSeg;
  if (usou && posSeg >= 1.0f) {
    pfSoltarExterna();
    pfExterna = legsync_externa_aceita();
    if (pfExterna) {
      pfPosSaida = posSeg;
      int atraso = legsync_offset_ms(player_leg_estilo_efetivo()->atrasoMs);
      pfPontoExterna = legsync_posicao(posSeg) + atraso / 1000.0;
      if (!(pfPontoExterna >= 0.0)) pfSoltarExterna();
    }
  }
  pfSaiu = 1; pfTroca = 0;
}
// A fonte nova acabou de ir ao pipeline, ja com os cabecalhos dela.
static void pfEntrar(const char *url) {
  if (!pfLigado || !url || !*url) return;
  pfSegurando = pfDevolver = pfDevido = 0;   // a espera era da fonte que saiu
  // Foi para o player externo ou nao abriu: nada a ler nem a comparar.
  if (!comVideo) { pfFechar(); return; }
  pfContexto();
  pfPosInicio = -1.0;
  // Renovar o link e o mesmo arquivo: a linha continua e nada e lido de novo.
  int novo = !pfMesma && strcmp(url, pfUrl);
  pfMesma = 0;
  if (pfSaiu && novo) {
    double ponto = retomarFonteSeg >= 0.0 ? retomarFonteSeg : semRetomada ? 0.0 : retomarSeg;
    unsigned cond = pfCondicoes(url) | pfCondicoes(pfUrl);
    const char *idioma = ling_legenda();
    // A fonte que cai pode ter parado de contar antes do ponto que vai voltar.
    if (pfExterna) {
      pfPontoExterna += ponto - pfPosSaida;
      if (fabs(ponto - pfPosSaida) > 60.0 || !(pfPontoExterna >= 0.0)) pfSoltarExterna();
    }
    pontofalas_trocar(pfalas, cond | (pfAnterior ? PF_PONTO_DA_ANTERIOR : 0u), ponto, pfDur,
                      pfExterna, pfPontoExterna);
    pfExterna = NULL;
    pontofalas_ler_nova(pfalas, url, idioma && *idioma && strcasecmp(idioma, "none") ? idioma : NULL, cond);
    pfTroca = 1; pfSemCasar = 0;
  }
  if (novo) { pfSoltarExterna(); pfDur = 0.0; pfUsou = 0; }
  pfSaiu = 0;
  snprintf(pfUrl, sizeof pfUrl, "%s", url);
}
static void pfPasso(double folga) {
  if (!pfLigado || pfSaiu || !pfUrl[0] || !comVideo) return;
  pfContexto();
  if (!pfUrl[0]) return;
  const char *idioma = ling_legenda();
  PontoFalasPasso p = {
    .url = pfUrl, .idioma = idioma && *idioma && strcasecmp(idioma, "none") ? idioma : NULL,
    .folga = folga,
    .estavel = retomadaAplicada && video_pronto() && video_tocando() && !video_bufferando_ms(),
    .buscando = scrubbing || retomandoSalto || buscaEmVoo(),
    .condicoes = pfCondicoes(pfUrl) };
  pontofalas_passo(pfalas, &p);
  // 5 s tocando sem dizer a duracao: nao ha o que comparar.
  if (pfTroca && pfPosInicio < 0.0 && video_tocando()) pfPosInicio = video_pos();
  if (pfTroca && video_tocando() && video_duracao() <= 1.0 && video_pos() > pfPosInicio + 5.0) {
    pontofalas_resolver(pfalas, 0.0);
    (void)pontofalas_consultar(pfalas);
    pfTroca = 0;
  }
}
// 1 = o ponto esta decidido e o codigo de sempre pode aplica-lo.
static int pfPontoPronto(double d) {
  if (!pfTroca) return 1;
  if (saindo) return 0;
  pfContexto();
  if (!pfTroca) return 1;
  // A sala abriu no meio da espera: quem manda no ponto agora e ela.
  if (pfSegurando && pfCondicoes(pfUrl)) { pfCancelar(); pfContinuar(); return 1; }
#if defined(NV_ANDROID) || defined(NV_TPK) || defined(NV_APPLE_AVPLAYER)
  // A abertura ainda confirma o ponto: buscar agora disputaria com ela.
  if (!pfSegurando && retomadaNaPreparacao && video_retomada_inicial_estado() == 0) return 0;
#endif
  pontofalas_resolver(pfalas, d);
  PontoFalasSaida s = pontofalas_consultar(pfalas);
  if (s.estado == PF_ESPERANDO) {
    if (!pfSegurando) { pfSegurando = 1; if (comVideo) video_pausar(1); tocando = 0; }
    return 0;
  }
  pfTroca = 0;
  pfContinuar();
  pfSemCasar = s.estado == PF_NAO_CASOU;
  if (s.estado != PF_CASOU) return 1;
  // E a mesma cena: a guarda de uma fonte curta anterior nao segue valendo.
  if (pontoRecusado) { pontoRecusado = 0; if (!recomecoPedido) recomeco.ativo = 0; }
  if (!s.mudou) return 1;
  // Ponto salvo ainda sem pergunta continua ponto salvo: a pergunta vale.
  if (retomarFonteSeg >= 0.0 || retomarPerguntado || s.destino <= PLAYER_RETOMAR_MIN_SEG)
    retomarFonteSeg = s.destino;
  else retomarSeg = s.destino;
  retomarPct = 0;
#if defined(NV_ANDROID) || defined(NV_WEBOS) || defined(NV_TPK) || defined(NV_APPLE_AVPLAYER) || defined(NV_DESKTOP_MPV)
  retomadaNaPreparacao = 0;   // o codigo de sempre faz UMA busca
#endif
  player_toast_ex(i18n("Continuando da mesma fala"), 4000, "aj_film", PLR_TOM_INFO);
  return 1;
}
static void pfCancelar(void) {
  if (!pfTroca) return;
  pontofalas_cancelar(pfalas);
  pfTroca = 0;
  if (pfSegurando) pfSemCasar = 1;   // se o ponto nao couber, a pessoa sabe por que
}
// O app pausa (painel, falha de rede): na espera `tocando` ja e 0, mas o filme
// voltaria sozinho. Aqui ele fica parado, e o ponto entra no mesmo segundo.
static void alternarTocando(void);
static void pausarPeloApp(void) {
  if (pfSegurando) { pfCancelar(); pfSegurando = 0; pfDevido = 1; pausaPessoa = 1; tocando = 0; }
  else if (tocando) alternarTocando();
}
// A pessoa buscou durante a espera: a busca dela vence. Devolve de onde ela
// parte (o ponto que ia ser aplicado), ou -1 se nao havia espera. Se ela
// desistir da busca, pfDevolver faz o codigo de sempre aplicar o ponto.
static double pfIntervir(void) {
  pfCancelar();
  if (!pfSegurando && !(pfDevido && !retomadaAplicada)) return -1.0;
  double ponto = retomarFonteSeg >= 0.0 ? retomarFonteSeg : retomarSeg;
  retomadaAplicada = pfDevolver = 1; pfDevido = 0;
  if (video_duracao() > 1.0 && ponto > video_duracao() + 5.0) {
    // Nao cabe nesta fonte: o progresso salvo fica protegido, como sempre.
    pontoRecusadoSeg = pontoRecusado ? fmax(pontoRecusadoSeg, ponto) : ponto;
    pontoRecusado = 1;
    recomecoArmar();
    ponto = 0.0;
  }
  pfContinuar();
  return ponto;
}
// A busca que saiu da espera acabou sem destino.
static void pfDesfeita(void) {
  if (!pfDevolver) return;
  pfDevolver = 0; retomadaAplicada = 0; pfDevido = 1;
}

void player_definir_fonte(const char *url) {
  if ((!aberto && !mini) || !url || !*url) return;
  if (pfUrl[0] && strcmp(url, pfUrl)) pfSair();
  farolTentativaIniciar();
  erroTextoZerar();
  if (!travaFonte(url)) return;
  if (retomarTroca.ativo) {
    if (retomarMesmaObra() && epT == retomarTroca.t && epE == retomarTroca.e)
      { retomarPerguntado = 1; desfazerLargar(); }
    retomarTroca.ativo = 0;
  }
  perdiResetarSessao();   // outra fonte: outra faixa embutida, outro relogio
  intro_trocar_fonte();
  fonteAcaoInvalidar();
  // A primeira fonte ainda pode aproveitar a legenda antecipada na espera.
  if (comVideo) legenda_pre_descartar(i18n("troca de fonte"));
  durFonteAvisada = pedProximaFonte = durFonteCurta = durFonteForaCache = 0;
  durFonteSkipEm = 0; durFonteManter = 0;
  durDivDialogo = 0; durDivBotao = 0; durDivAvaliada = 0;
  outroCorteZerar();
  // Fonte nova: a duracao esperada conhecida nao vale mais (mesmo titulo,
  // episodio outro, catalogo pode ter andado).
  durFonteEsperadaOk = 0;
  // So apaga o toast que era o aviso de duracao (os dois prazos caminham
  // juntos); qualquer OUTRO toast na tela (sem sinal, velocidade, DV) e do
  // video anterior e continua valendo ate o prazo dele.
  if (durFonteAcaoAte == toastAte) toastAte = 0;
  durFonteAcaoAte = 0;
  duracaoReal = durCurtaAvisado = durPassouAvisado = 0;
  durTrocaNova = 1;
  esperandoFonte = 0;
  erroFonte = 0;
  // A pagina watch do YouTube nao e midia direta. Fontes de addon so com
  // ytId chegam aqui canonizadas pelo parser; nas plataformas com ponte elas
  // vao ao app/navegador de YouTube e o player interno sai em vez de fingir
  // um load que nunca toca. Sem ponte, cai no fluxo interno/erro de sempre.
  // Em Assistir Juntos no player nao ha handoff: sair para um app externo
  // quebraria a sessao sincronizada sem avisar a sala. Se a pessoa so voltou
  // da sala (juntos_ativo, mas fora do player), a reproducao individual segue
  // o handoff normal.
  { char ytcanon[128];
    if (!juntos_no_player() && stream_youtube_canon(url, ytcanon, sizeof ytcanon) &&
        extras_youtube_abrir_url(ytcanon)) {
      player_inicio_saida(PS_EXTERNO);
      saindo = 1;
      pediuSair = 1;
      return;
    } }
  dvTelaFonte(url);
#ifdef NV_ANDROID
#ifdef NV_PLAYHISTORICO_ATIVO
  // preTituloLegendaUsar pode consumir o token antes de abrir o vídeo.
  inicioComBuffer = preTitulo.adotado;
#endif
  if (preTituloLegendaUsar(url)) { tocarFonte(url); pfEntrar(url); return; }
#endif
  mkvass_parar();
  tocarFonte(url);
  pfEntrar(url);
#ifndef __EMSCRIPTEN__
  if (comVideo && prebuscaCabe(url))
    mkvass_prebuscar(url, escolherLegendaPrebusca, retomarPct / 100.0);
#endif
}

// FAROL: a recarga manual do VOD (o botao; app.c recarregarFonteVOD chama
// aqui, nao mais o backend direto) e uma abertura da fonte corrente para o
// ciclo do anel — o mesmo rearm da troca de fonte, em todas as plataformas.
// O backend decide se a recarga cabe (video_recarregar devolve 0 e nada
// muda); so uma carga aceita grava FE_ABRIR e espera um FE_PRONTO novo.
int player_recarregar_vod(void) {
  if (!video_recarregar()) return 0;
  recuperacao = (PlrRecuperacao){0};
  player_inicio_motivo(PM_RECARGA);
  farolRearmar();
  return 1;
}

#ifdef NV_ANDROID
void player_fonte_largada(void) {
  stream_prova_esquecer();
  video_android_destino_esquecer();
}
#endif
void player_voltar_a_esperar(void) {
  if (!aberto) return;
  if (desfazer.estado == 2) desfazerLargar(); else desfazer.estado = 0;
  pfSair();
  pfTroca = pfSegurando = 0;
  legTempZerar();
  perdiResetarSessao();
  fonteAcaoInvalidar();
  legenda_pre_descartar(i18n("fonte descartada"));
  // A proxima fonte, se for DV, traz a tela dela. So uma interrupcao
  // automatica conserva a espera entre duas tentativas.
  if (!recuperacao.ativa) recuperacao = (PlrRecuperacao){0};
  if (dvtela_ativa()) { dvtela_sair(DVT_SAIDA_FONTE, dvRelogio()); video_dv_tela(0); }
  if (!erroTextoNaoGuardar && video_falhou()) {
    const char *t = video_erro_texto();
    if (t && *t) {
      snprintf(erroTextoGuardado, sizeof erroTextoGuardado, "%s", t);
      erroTextoFonte = erroFonteAtual();
    }
  }
  erroTextoNaoGuardar = 0;
#ifdef NV_ANDROID
  if (comVideo) player_fonte_largada();
#endif
  if (comVideo) { video_parar(); comVideo = 0; }
  mkvass_parar();
  mkvass_video_aberto(0);
  esperandoFonte = 1; erroFonte = 0; tocando = 1; pausaPessoa = 0;
  erroBotao = 0; erroFarolAcao = FAROL_A_NENHUMA; pedFarolAcao = 0;
  erroTitulo[0] = erroDica[0] = 0; erroDicaGeral = 0;
  retomadaAplicada = 0; inicioImagem = 0; prontoAnel = 0;
  // Fonte descartada com a pergunta P8 no ar: ela morre junto (a proxima fonte abre
  // direto no ponto, sem repetir a pergunta que ja foi feita).
  retomarDialogo = 0; retomarAnim = 0.0f; retomarCurva = (PlrCurvaAnim){0}; retomarAnimAtivo = 0; contribDialogo = 0;
  outroCorteZerar();
}

// Consome o pedido de abrir a folha de faixas: quem le, zera.
int  player_pediu_faixas(void) { int v = pedFaixas; pedFaixas = 0; return v; }

int  player_com_video(void) { return comVideo && !retido && video_pronto(); }
// Para o Discord (discord.c), que so le: pausado, duracao e se e canal ao vivo.
int   player_pausado(void) { return !tocando; }
int   player_vai_tocar(void) { return tocando || pfSegurando; }
// Pausa DA PESSOA (tecla/botao), nunca o `tocando` espelhado do backend: no
// quadro, `tocando = video_tocando()` vira 0 quando o provedor fecha o fluxo
// (PlaybackCompleted) e o vigia do canal (livestall.h) lia isso como pausa (#302).
int   player_pausa_pessoa(void) { return pausaPessoa; }
float player_duracao_seg(void) { return duracaoSeg; }
int   player_eh_canal(void) { return ehCanal(); }
// StreamFit (F03): the backend's REAL duration of this session's own source,
// never duracaoSeg (which starts as PLR_DUR_PADRAO or a meta guess). Not a
// channel, not while waiting for a source, not before the backend is ready;
// the shared pipeline counts only while comVideo says it is the player's.
int player_duracao_midia(double *seg) {
  double d;
  if (!aberto || !comVideo || esperandoFonte || ehCanal() || !video_ativo() || !video_pronto()) return 0;
  d = video_duracao();
  if (!(d >= 120.0 && d <= 86400.0)) return 0;   // provider error clips are short
  if (seg) *seg = d;
  return 1;
}

// Esta abrindo o fluxo: ha video pedido, mas ainda nao ha imagem.
int  player_carregando(void) { return esperandoFonte || (comVideo && !video_pronto()); }
int  player_controles_visiveis(void) { return visivel; }
int  player_opcoes_aberta(void) { return opcoesAberta() || aspIlha.ativa || aspIlha.voltar; }
int   player_foco_na_barra(void) { return barraFoco; }
// UP belongs to the player while controls are up (button row -> seek bar, bar ->
// Skip Intro), the loading card expands, or the pause panel is shown.
int   player_cima_dele(void) { return retomarDialogo || visivel || skipFoco || player_carregando() || pausao_visivel() || player_opcoes_aberta(); }
int   player_overlay_ativo(void) {
  return visivel || erroFonte || retomarDialogo || outroCorteDialogo || dvtela_ativa() || pausao_visivel() ||
         posplay_visivel() || reacao_visivel() || skipFoco || player_opcoes_aberta();
}
float player_fileira(void) { return fileira; }
int   player_so_barra(void) { return soBarra && visivel; }
float player_posicao_seg(void) { return posSeg; }

// Id do titulo em cena no formato do Trakt ("tt1", "tt1:T:E", "tmdb:m1").
// Serie com episodio conhecido leva ":T:E"; o "tmdb:t123" guarda o ':' do
// prefixo, entao o corte e no SEGUNDO ':' nesse caso.
static void idTrakt(const CatItem *ci, char *dst, size_t n) {
  const char *base = ci->imdb;
  size_t l = idbase_len(base);   // "tmdb:t123", "kitsu:41370" guardam o ':' do prefixo
  if (epT >= 0 && epE > 0) snprintf(dst, n, "%.*s:%d:%d", (int)l, base, epT, epE);
  else snprintf(dst, n, "%s", base);
}

static const TraktScrobbleAlvo *alvoTrakt(const CatItem *ci) {
  char id[64];
  int tvdb = scrobbleTvdbCapturado, final, parFinal = 0;
  if (!ci || !ci->imdb[0] || (strcmp(ci->tipo, "movie") && strcmp(ci->tipo, "series")) ||
      (!strcmp(ci->tipo, "series") && (epT < 0 || epE <= 0))) return NULL;
  idTrakt(ci, id, sizeof id);
  // `ci` is the immutable snapshot captured when the player opened. Consult
  // the live catalog so a playback opened from a provisional episode list can
  // begin scrobbling once the canonical list replaces it.
  final = strcmp(ci->tipo, "series") ||
          (cat_episodios_finais ? cat_episodios_finais(idxAtual(), ci->imdb)
                                : !ci->epsParciais);
  if (!strcmp(ci->tipo, "series")) {
    if (!tvdb && final && cat_episodio_tvdb)
      tvdb = cat_episodio_tvdb(idxAtual(), ci->imdb, epT, epE);
    if (final && cat_episodio_existe_final)
      parFinal = cat_episodio_existe_final(idxAtual(), ci->imdb, epT, epE);
    // Without the helper, retain the old behavior for optional-link builds.
    else if (final && !cat_episodio_existe_final) parFinal = 1;
  } else parFinal = final;
  // An exact id captured before topology replacement is safe immediately. A
  // numeric pair is safe only while that pair still exists in the final list.
  if (!scrobble_alvo_congelar(&scrobbleAlvo, &scrobbleAlvoPronto, id,
                              final, parFinal, tvdb))
    return NULL;
  return &scrobbleAlvo;
}

static int scrobbleTrakt(int evento, const CatItem *ci, double pos, double dur,
                         double assistido, int fim) {
  const TraktScrobbleAlvo *alvo = alvoTrakt(ci);
  if (!alvo) return SCR_NADA;
  if (trakt_scrobble_alvo)
    return trakt_scrobble_alvo(evento, alvo, pos, dur, assistido, fim);
  if (evento == SCR_EV_SAIU) {
    trakt_marcar(alvo->id, pos, dur, assistido, fim);
    return SCR_NADA;
  }
  return trakt_scrobble(evento, alvo->id, pos, dur, assistido, fim);
}

// WATCH_STATE v2 (#466): o player avisa os addons que declaram o resource
// (AIOStreams) de start, pause e stop. So enfileira: quem entrega e o fio de
// watchstate_envio.c, entao nada aqui espera por rede. Mesmas guardas do
// Trakt (sem canal, sem servidor pessoal, sem clipe/trailer de duracao
// errada) e identidade sem ambiguidade: filme com IMDb puro, ou episodio com
// temporada e episodio conhecidos. estado: -1 recusado nesta sessao, 0 fora,
// 1 tocando (start enviado), 2 pausado.
static struct { int estado; WsEvento ev; } ws;

static int wsIdentidade(WsEvento *e) {
  const CatItem *c = item();
  size_t n;
  memset(e, 0, sizeof *e);
  if (!c || !c->imdb[0] || jfid_e(c->imdb) || ehCanal() || !idbase_e_imdb(c->imdb) ||
      !isdigit((unsigned char)c->imdb[2])) return 0;
  n = strlen(c->imdb);
  if (n >= sizeof e->imdb || strcspn(c->imdb, ":") != n) return 0;
  if (!strcmp(c->tipo, "series") && epT >= 0 && epE > 0) {
    snprintf(e->tipo, sizeof e->tipo, "series");
    snprintf(e->videoId, sizeof e->videoId, "%s:%d:%d", c->imdb, epT, epE);
    e->season = epT; e->episode = epE;
  } else if (!strcmp(c->tipo, "movie") && epE <= 0) {
    snprintf(e->tipo, sizeof e->tipo, "movie");
    snprintf(e->videoId, sizeof e->videoId, "%s", c->imdb);
    e->season = e->episode = -1;
  } else return 0;
  snprintf(e->metaId, sizeof e->metaId, "%s", c->imdb);
  snprintf(e->imdb, sizeof e->imdb, "%s", c->imdb);
  if (c->tmdb > 0) snprintf(e->tmdb, sizeof e->tmdb, "%ld", c->tmdb);
  return 1;
}

// Posicao REAL (nao a pos=dur que o disco guarda ao concluir) e duracao so
// quando o pipeline descreve este titulo; durMs 0 faz a chave sair do corpo.
static void wsEmitir(int ev, int played, int duracaoBoa) {
  WsEvento e = ws.ev;
  e.ev = ev; e.played = played;
  e.atMs = (long long)time(NULL) * 1000LL;
  e.posMs = isfinite(posSeg) && posSeg > 0.0f ? (long long)((double)posSeg * 1000.0) : 0;
  e.durMs = duracaoBoa && isfinite(duracaoSeg) && duracaoSeg >= 120.0f ?
            (long long)((double)duracaoSeg * 1000.0) : 0;
  wsenvio_emitir(&e);
}

// A sessao ainda e a do snapshot? (troca de episodio sem passar por fecharSessao)
static int wsMesma(void) {
  WsEvento a;
  return wsIdentidade(&a) && !strcmp(a.videoId, ws.ev.videoId);
}

static void wsTocando(void) {
  if (ws.estado < 0 || ws.estado == 1) return;
  if (ws.estado == 0) {
    if (!wsIdentidade(&ws.ev) ||
        duracaoNaoEDoTitulo()) { ws.estado = -1; return; }
    ws.ev.iniMs = (long long)time(NULL) * 1000LL;
  } else if (!wsMesma()) { ws.estado = 0; return; }
  ws.estado = 1;
  wsEmitir(WS_START, 0, 1);
}

static void wsPausou(void) {
  if (ws.estado != 1) return;
  if (!wsMesma()) { ws.estado = 0; return; }
  ws.estado = 2;
  wsEmitir(WS_PAUSE, 0, 1);
}

// Encerramento: so com start enviado. `played` vem da regra do player (e da
// prova de reproducao), nao da supressao 80-90% do Trakt.
static void wsParou(int played, int duracaoBoa) {
  if (ws.estado > 0 && wsMesma()) wsEmitir(WS_STOP, played, duracaoBoa);
  ws.estado = 0;
}

// EVENTOS STREMIO "player" (#1081). Paralelo ao watch_state, mas sem a
// restricao de IMDb: o endereco e o videoId publicado do episodio (Kitsu,
// TMDB, ids opacos de addon), que e o que o resource player espera. Estado:
// 0 fora, 1 tocando (start enviado), 2 pausado.
static struct { int estado; char tipo[16]; char videoId[AEV_ID_MAX]; } aevp;

static int aevIdentidade(char tipo[16], char videoId[AEV_ID_MAX]) {
  const CatItem *c = item();
  if (!c || !c->imdb[0] || jfid_e(c->imdb) || ehCanal()) return 0;
  if (epT >= 0 && epE > 0) {
    if (!cat_id_stream(idxAtual(), epT, epE, videoId, AEV_ID_MAX) || !videoId[0] || jfid_e(videoId)) return 0;
    snprintf(tipo, 16, "%s", c->tipo[0] ? c->tipo : "series");
    return 1;
  }
  if (epE <= 0 && strlen(c->imdb) < AEV_ID_MAX) {
    snprintf(videoId, AEV_ID_MAX, "%s", c->imdb);
    snprintf(tipo, 16, "%s", c->tipo[0] ? c->tipo : "movie");
    return 1;
  }
  return 0;
}

static void aevEmitir(int acao) {
  // Filme em partes: o evento fala do titulo inteiro, como Trakt/Simkl; a
  // posicao/duracao cruas sao so do arquivo que toca agora.
  double ap = posSeg, ad = duracaoSeg;
  long long posMs, durMs;
  partesVirt(&ap, &ad, NULL);
  posMs = isfinite(ap) && ap > 0.0 ? (long long)(ap * 1000.0) : 0;
  durMs = isfinite(ad) && ad >= 120.0 ? (long long)(ad * 1000.0) : 0;
  aev_player_evento(acao, aevp.tipo, aevp.videoId, posMs, durMs);
}

static int aevMesma(void) {
  char tipo[16], videoId[AEV_ID_MAX];
  return aevIdentidade(tipo, videoId) && !strcmp(tipo, aevp.tipo) && !strcmp(videoId, aevp.videoId);
}

static void aevTocando(void) {
  char tipo[16], videoId[AEV_ID_MAX];
  int valido = aevIdentidade(tipo, videoId) &&
               !duracaoNaoEDoTitulo();
  if (aevp.estado == 0) {
    if (!valido) return;
    snprintf(aevp.tipo, sizeof aevp.tipo, "%s", tipo);
    snprintf(aevp.videoId, sizeof aevp.videoId, "%s", videoId);
    aevp.estado = 1;
    aevEmitir(AEV_PLAYER_START);
    return;
  }
  if (!aevMesma()) {
    aevEmitir(AEV_PLAYER_STOP);
    aevp.estado = 0;
    if (!valido) return;
    snprintf(aevp.tipo, sizeof aevp.tipo, "%s", tipo);
    snprintf(aevp.videoId, sizeof aevp.videoId, "%s", videoId);
  }
  if (aevp.estado == 2) {
    aevp.estado = 1;
    aevEmitir(AEV_PLAYER_START);
  } else if (aevp.estado == 0) {
    aevp.estado = 1;
    aevEmitir(AEV_PLAYER_START);
  }
}

static void aevPausou(void) {
  if (aevp.estado != 1 || !aevMesma()) return;
  aevp.estado = 2;
  aevEmitir(AEV_PLAYER_PAUSE);
}

static void aevParou(void) {
  if (aevp.estado > 0) aevEmitir(AEV_PLAYER_STOP);
  aevp.estado = 0;
  aevp.tipo[0] = aevp.videoId[0] = 0;
}

// Depois de um seek assentar, o protocolo reenvia a acao vigente com o tempo
// novo — start tocando, pause pausado — em vez de inventar um evento "seek".
static void aevReemitir(void) {
  if (aevp.estado == 1) aevEmitir(AEV_PLAYER_START);
  else if (aevp.estado == 2) aevEmitir(AEV_PLAYER_PAUSE);
}

// O ALVO DO STREAM desta sessao, no formato que app.c usa para pedir fontes
// (alvoPlayer): "tt1" no filme, o id do episodio na serie.
static void alvoStream(char *dst, unsigned tam) {
  const CatItem *c = item();
  dst[0] = 0;
  if (!c || !c->imdb[0]) return;
  if (epT >= 0 && epE > 0) cat_id_stream(idxAtual(), epT, epE, dst, tam);
  else snprintf(dst, tam, "%s", c->imdb);
}

// O FILME EM PARTES (partes.h): com a sessao de partes deste alvo, o que vai
// ao Continuar assistindo, ao Trakt e a conta e a posicao do FILME INTEIRO,
// estimada pelo tamanho das partes — o arquivo tocando e so um pedaco dele.
static int partesVirt(double *vp, double *vd, int *ultima) {
  char alvo[64];
  if (ehCanal() || !comVideo) return 0;
  alvoStream(alvo, sizeof alvo);
  return partes_virtual(alvo, posSeg, duracaoSeg, duracaoCatalogo(), vp, vd, ultima);
}
static int partesAtiva(void) {
  char alvo[64];
  if (ehCanal()) return 0;
  alvoStream(alvo, sizeof alvo);
  return partes_sessao_de(alvo);
}
// Uma parte que NAO e a ultima: o fim dela nao e o fim do filme.
static int partesMeio(void) { double a, b; int u = 1; return partesVirt(&a, &b, &u) && !u; }
// A sessao de partes deste titulo tem parte antes / depois da que toca?
static int partesVizinhas(int *ant, int *prox) {
  const PartesLista *sl;
  int k;
  *ant = *prox = 0;
  if (ehCanal() || !comVideo || !partesAtiva()) return 0;
  sl = partes_sessao_lista(); k = partes_sessao_indice();
  if (!sl || k < 0) return 0;
  *prox = partes_seguinte(sl, k) >= 0;
  *ant = partes_numero(sl, k) > 1;
  return 1;
}
// "Parte 2 de 4" para a linha sob o titulo; "" fora de uma sessao de partes.
static const char *partesRotulo(void) {
  static char r[48];
  const PartesLista *sl;
  int k;
  r[0] = 0;
  if (ehCanal() || !comVideo || !partesAtiva()) return r;
  sl = partes_sessao_lista(); k = partes_sessao_indice();
  if (sl && k >= 0 && partes_numero(sl, k) > 0)
    snprintf(r, sizeof r, i18n("Parte %d de %d"), partes_numero(sl, k), partes_principais(sl));
  return r;
}
// A BARRA DO FILME INTEIRO (partes_barra): o OSD mostra o filme todo e o
// avanco anda por ele; posSeg continua sendo da PARTE que toca (pode passar
// de 0 / da duracao so durante o avanco). off = onde a parte comeca no filme.
static int barraFilme(double *off, double *tot) {
  char alvo[64];
  // Abrindo uma parte, a duracao ainda nao e dela: a barra da parte ate o pronto.
  if (ehCanal() || !comVideo || duracaoSeg <= 1.0f || !video_pronto() || !partesAtiva()) return 0;
  alvoStream(alvo, sizeof alvo);
  return partes_barra(alvo, duracaoSeg, duracaoCatalogo(), off, tot);
}
static float barraMin(void) { double o, t; return barraFilme(&o, &t) ? (float)-o : 0.0f; }
static float barraMax(void) { double o, t; return barraFilme(&o, &t) ? (float)(t - o) : duracaoSeg; }
// Posicao no FILME INTEIRO: numa sessao de partes posSeg e do arquivo que
// toca; fora dela e a propria posSeg. As marcas de cena de filme vivem nesse
// eixo — gravar o tempo da parte faz marcas de partes diferentes colidirem.
double player_posicao_filme_seg(void) {
  double off, tot;
  return barraFilme(&off, &tot) ? off + posSeg : posSeg;
}
// O alvo do avanco caiu em OUTRA parte: o app troca de arquivo (vigiarPartes,
// player_pediu_salto_parte) e a parte que toca nao busca. 1 = pedido feito.
static int pedSaltoK = -1;
static double pedSaltoPos;
int player_pediu_salto_parte(int *k, double *pos) {
  if (pedSaltoK < 0) return 0;
  *k = pedSaltoK; *pos = pedSaltoPos; pedSaltoK = -1;
  return 1;
}
static void buscarUsuario(double alvo);
// Busca pedida pelo app (salto para um ponto de outra parte, ja aberta).
void player_buscar_para(double s) {
  if (!aberto || !comVideo || ehCanal() || !(s > 0.0)) return;
  if (duracaoSeg > 1.0f && s > duracaoSeg - 1.0f) s = duracaoSeg - 1.0f;
  posSeg = posVis = (float)s; posVisV = 0.0f; posVisSolto = 0;
  buscarUsuario(s);
}
static int saltoOutraParte(double alvo) {
  double off, tot, p;
  int k;
  if (alvo >= 0.0 && alvo <= duracaoSeg - 1.0) return 0;
  if (!barraFilme(&off, &tot) || !partes_barra_achar(off + alvo, duracaoSeg, &k, &p) ||
      k == partes_sessao_indice()) return 0;
  if (pedSaltoK < 0) ialegtrad_invalidar();  // o proximo arquivo assume no quadro seguinte
  pedSaltoK = k; pedSaltoPos = p;
  posSeg = posVis = anim_clamp((float)alvo, 0.0f, duracaoSeg); posVisV = 0.0f; posVisSolto = 0;
  printf("[partes] bar seek to %.0f s of the movie: part file %d at %.0f s\n", off + alvo, k + 1, p);
  fflush(stdout);
  return 1;
}

// ONDE OS CREDITOS COMECAM, pelas fontes de credfonte.h (capitulo, TheIntroDB,
// episodio vizinho, o que o dono ensinou). 0 = nenhuma: vale a estimativa.
// `credFonteAtual` e a que mandou da ultima vez, para o log (uma linha por
// mudanca) e para o cred_aprender.
static double credEfetivo(void) {
  const CatItem *c = item();
  static int ultimaFonte = -1; static long ultimoInicio = -1;
  CredEntrada e; int f; double s;
  memset(&e, 0, sizeof e);
  e.dur = duracaoSeg;
  // Lidos do BACKEND (video.h, 2.1): um titulo nunca herda o marcador do anterior.
  e.capitulo = video_creditos_nomeado();
  // Episodio (2.0.9): o ultimo capitulo sem nome so conta se couber em creditos
  // de serie (capmkv.h); o ultimo ato de um arquivo com capitulos a cada 10 min
  // nao e creditos. O log diz uma vez quando um foi recusado por isso.
  if (epE > 0) {
    static long recusadoEm = -1;
    double u = video_creditos_ultimo(duracaoSeg);
    e.capituloUltimo = u > 1.0 && (double)duracaoSeg - u <= CAPMKV_ULTIMO_EPISODIO_MAX_S ? u : 0.0;
    if (u > 1.0 && e.capituloUltimo <= 1.0 && video_pronto() && (long)u != recusadoEm) {
      recusadoEm = (long)u;
      printf("[credits] mkv-last-chapter at %.0fs of %.0fs leaves %.0fs: an act, not the credits (episode limit %.0fs)\n",
             u, (double)duracaoSeg, (double)duracaoSeg - u, CAPMKV_ULTIMO_EPISODIO_MAX_S);
      fflush(stdout);
    }
  } else e.capituloUltimo = video_creditos_ultimo(duracaoSeg);
  { double ic = intro_creditos_seg_previa(&e.soPrevia);
    if (epE > 0 && duracaoReal && ic > 1.0 && e.capitulo > 1.0 && e.capitulo < e.dur &&
        ic != e.capitulo && intro_creditos_substitui_capitulo(e.capitulo, ic)) e.capitulo = 0.0;
    if (intro_creditos_aniskip()) e.aniskip = ic; else e.introdb = ic; }
  if (c && c->imdb[0] && epT >= 0 && epE > 0) {
    cred_viz_ler(c->imdb, epT, &e.vizInicio, &e.vizDur);
    e.aprendidoResto = cred_aprendido_resto(c->imdb);
  }
  // Only a chapter past the end needs the catalogue (credfonte.h); the lookup
  // walks the episode list, so not on every frame of every title.
  if (e.capitulo > 1.0 && e.capitulo >= e.dur) e.catDur = duracaoCatalogo();
  s = cred_escolher(&e, &f);
  credFonteAtual = f;
  { static long ignoradoEm = -1;
    if (cred_capitulo_alem_do_fim(&e) && video_pronto() && duracaoReal && (long)e.capitulo != ignoradoEm) {
      ignoradoEm = (long)e.capitulo;
      printf("[credits] mkv-chapter at %.0fs starts after the end (%.0fs): ignored, duration confirmed by %s\n",
             e.capitulo, (double)duracaoSeg,
             e.soPrevia ? "catalogue runtime"
             : e.introdb > 1.0 && e.introdb < e.dur ? "introdb" : e.aniskip > 1.0 && e.aniskip < e.dur ? "aniskip"
                                                                                                  : "catalogue runtime");
      fflush(stdout);
    } }
  if (f != CRED_FONTE_NENHUMA && video_pronto() && duracaoSeg >= 120.0f &&
      (f != ultimaFonte || (long)s != ultimoInicio)) {
    ultimaFonte = f; ultimoInicio = (long)s;
    printf("[credits] source=%s start=%.0fs of %.0fs\n", cred_fonte_nome(f), s, (double)duracaoSeg);
    fflush(stdout);
  }
  return s;
}

// A FONTE PARA O PROXIMO RETOMAR (fontevolta.h). Roda uma vez por sessao, no
// fechamento de verdade ou na suspensao — nunca no descarte da retida, que ja
// passou por aqui. So a sessao que TOCOU guarda: pronto, sem erro, duracao de
// titulo (o clipe de aviso de 30 s do debrid nao conta) e sem ter terminado.
// Falhou ou terminou: apaga, para o Retomar nao reabrir o que nao serve.
// O EPISODIO SEGUINTE AO QUE ACABOU DE TERMINAR (dono, 25/11): o Reproduzir
// da pagina do serial, logo depois do fim, vale como o Next (app.c). So na
// RAM e do perfil que assistiu; consumido pelo primeiro Reproduzir.
static char proximoConcluido[64];
static int proximoConcluidoPerfil = -1;
int player_proximo_do_concluido(const char *alvo) {
  int ok = alvo && alvo[0] && proximoConcluido[0] && proximoConcluidoPerfil == perfis_ativo() &&
           !strcmp(alvo, proximoConcluido);
  proximoConcluido[0] = 0;
  return ok;
}
static void lembrarProximoDoConcluido(void) {
  const CatEp *px = epE > 0 ? player_proximo_episodio() : NULL;
  proximoConcluido[0] = 0;
  if (px && cat_id_stream(idxAtual(), px->temporada, px->episodio, proximoConcluido, sizeof proximoConcluido))
    proximoConcluidoPerfil = perfis_ativo();
}
// Test hook for tests/app_next_manual.c: the episode playing now just finished.
void player_teste_concluiu(void) { lembrarProximoDoConcluido(); }
// A FONTE QUE ESTA TOCANDO, copiada quando a imagem fica pronta (ver
// fonteTocandoCopiar). Ao sair do player a pagina do titulo pode pedir fontes
// de novo ANTES de fecharSessao: a lista trocada por baixo deixava
// stream_item(stream_atual()) sem a fonte, e nada era guardado para o Retomar
// do Continuar assistindo (log do dono 23/11, S.W.A.T. T7E8: "addons: consulta
// inicio" logo antes do encerramento, nenhum "[voltafonte] guardada").
static Stream fonteTocando;
static Uint32 fonteTocandoObtida;   // SDL_GetTicks() de quando o link saiu do addon
static void fonteTocandoCopiar(void) {
  const Stream *s = stream_item(stream_atual());
  const char *url = video_url_atual();
  if (!s || !url[0] || strcmp(s->url, url) || !strcmp(fonteTocando.url, url)) return;
  fonteTocando = *s;
  fonteTocandoObtida = SDL_GetTicks() - stream_idade_ms();
}
// O audio de outra fonte que toca agora vai junto com a fonte guardada (ou sai
// dela, quando voltou ao audio do proprio arquivo). 1 = a entrada mudou.
static int lembrarAudio(const char *alvo, const char *url) {
  static FontevoltaAudio a;
  memset(&a, 0, sizeof a);
  if (audioext_tocando() && audioext_pedido(url)) {
    a.tem = 1;
    snprintf(a.url, sizeof a.url, "%s", audioext_url());
    snprintf(a.cabecalhos, sizeof a.cabecalhos, "%s", audioext_cabecalhos());
    snprintf(a.nome, sizeof a.nome, "%s", audioext_nome());
    snprintf(a.idioma, sizeof a.idioma, "%s", audioext_idioma());
    a.faixa = audioext_faixa(); a.offsetMs = audioext_offset_ms(); a.velocidadePpm = audioext_velocidade();
  }
  return fontevolta_guardar_audio(alvo, sessao_usuario(), perfis_ativo(), url, &a);
}
// The choice also goes in at the checkpoints: an app killed in the background or
// a TV switched off never reaches fecharSessao, and the next start brought back
// the choice from before. A donor still opening says nothing yet.
static void lembrarAudioAgora(void) {
  char alvo[64];
  if (ehCanal() || !comVideo || !video_pronto() || erroFonte || video_falhou()) return;
  if (audioext_carregando() || (audioext_tem_marca() && !audioext_tocando())) return;
  alvoStream(alvo, sizeof alvo);
  lembrarAudio(alvo, video_url_atual());
}
static void lembrarFonte(void) {
  const Stream *s = stream_item(stream_atual());
  const char *url = video_url_atual();
  Uint32 idade = stream_idade_ms();
  double cred;
  char alvo[64];
  // Toda sessao encerrada limpa o marcador anterior; so concluiuAgora rearma.
  proximoConcluido[0] = 0;
  if (ehCanal() || !comVideo) return;
  alvoStream(alvo, sizeof alvo);
  if (erroFonte || video_falhou()) {
    fontevolta_esquecer_alvo(alvo, sessao_usuario(), perfis_ativo(), "sessao falhou"); return;
  }
  if (!video_pronto() || duracaoSeg < 120.0f) {
    printf("[voltafonte] nao guardada: %s\n", video_pronto() ? "duracao curta" : "video nao ficou pronto");
    fflush(stdout); return;
  }
  cred = credEfetivo();
  if (concluiuAgora(cred)) {
    fontevolta_esquecer_alvo(alvo, sessao_usuario(), perfis_ativo(), "titulo concluido");
    lembrarProximoDoConcluido();
    return;
  }
  // A fonte curta que recusou o ponto nao vira a do Retomar; a anterior fica.
  if (pontoRecusado) return;
  // O link do aviso nao e o do filme: guardado, o Continuar reabriria o aviso.
  if (!partesAtiva() && duracaoNaoEDoTitulo()) {
    printf("[voltafonte] nao guardada: a duracao nao e a do titulo\n");
    fflush(stdout); return;
  }
#ifdef NV_TPK
  /* The saved link keeps the hash (owner 24/11/2026, log 24): a source whose
   * record has no hash keeps the one TorBox burn-in used or found, so a
   * later start can add the file to TorBox by it. */
  char hTb[41] = "";
  if (!tbburn_hash_achado(url, hTb)) hTb[0] = 0;
#endif
  // A lista pode ter sido trocada por baixo (a busca da pagina do titulo ao
  // sair, a busca de fundo do Retomar): vale a copia da fonte que tocou.
  if ((!s || strcmp(s->url, url)) && url[0] && !strcmp(fonteTocando.url, url)) {
    s = &fonteTocando; idade = SDL_GetTicks() - fonteTocandoObtida;
  }
  // Aberta pela fonte guardada (sem indice na lista): a entrada ja existe, e
  // so o audio de outra fonte (a sincronia pode ter mudado) e atualizado.
  if (!s || strcmp(s->url, url)) {
#ifdef NV_TPK
    if (hTb[0]) fontevolta_completar_hash(url, hTb);
#endif
    if (!lembrarAudio(alvo, url)) {
      printf("[voltafonte] nao guardada: a fonte que toca nao esta na lista nem na copia\n");
      fflush(stdout);
    }
    return;
  }
#ifdef NV_TPK
  if (hTb[0] && !s->hashTorrent[0] && !s->infoHash[0]) {
    static Stream c;
    c = *s;
    snprintf(c.hashTorrent, sizeof c.hashTorrent, "%s", hTb);
    printf("[voltafonte] the source had no hash: saved with TorBox's %.8s...\n", hTb);
    fflush(stdout);
    fontevolta_guardar(alvo, sessao_usuario(), perfis_ativo(), &c, idade, SDL_GetTicks());
    lembrarAudio(alvo, url);
    return;
  }
#endif
  fontevolta_guardar(alvo, sessao_usuario(), perfis_ativo(), s, idade, SDL_GetTicks());
  lembrarAudio(alvo, url);
}

static void registrarDiarioJuntos(const CatItem *ci, int t, int e) {
  const JsMotor *jm = juntos_motor();
  char base[DIARIO_ID_MAX], ep[64];
  if (!jm || !jm->temSala || !ci || !ci->imdb[0]) return;
  diario_separar_id(ci->imdb, base, sizeof base, NULL, NULL);
  if (!base[0]) return;
  if (e > 0) snprintf(ep, sizeof ep, "%s:%d:%d", base, t, e);
  else snprintf(ep, sizeof ep, "%s", base);
  if (!strcmp(jm->sala.ep, ep) || (!t && e > 0 && !strcmp(jm->sala.ep, base))) {
    juntos_registrar_diario();
    if (t > 0 && e > 0 && !strcmp(ci->tipo, "series")) {
      VistoPar par = { (short)t, (short)e };
      travarede_visto(base, &par, 1, 1);
      trava_passo(base, trava_perfil_ativo(), t, e, 0);
    }
  }
}

static void fecharSessao(int manter, int trocaFonte) {
  if (trocaFonte) pfSair(); else pfFechar();
  // Quem ja estava assistindo respondeu: trocar de fonte segue do ponto, mesmo
  // que a primeira escolhida falhe e venha outra. So o ponto que nao coube
  // nesta fonte (um aviso curto) ainda merece a pergunta na seguinte.
  // Ate o tamanho do aviso nao ha pergunta: o piso dela e de 2 min.
  int assistia = inicioPlay.visto && retomadaAplicada && !pontoRecusado &&
                 duracaoReal && duracaoSeg > PLR_AVISO_MAX_S && !duracaoNaoEDoTitulo();
  retomarTroca.ativo = trocaFonte && inicioPlay.ativo &&
    temFixo && itemFixo.imdb[0] && !semRetomada && !retomarDialogo &&
    (retomarPerguntado || assistia || (retomarMesmaObra() && epT == retomarTroca.t && epE == retomarTroca.e));
  if (retomarTroca.ativo) {
    retomarTroca.identidade = itemIdentidade;
    retomarTroca.t = epT;
    retomarTroca.e = epE;
    snprintf(retomarTroca.imdb, sizeof retomarTroca.imdb, "%s", itemFixo.imdb);
    snprintf(retomarTroca.tipo, sizeof retomarTroca.tipo, "%s", itemFixo.tipo);
  }
  playinicio_fechar(&inicioPlay, SDL_GetTicks(), trocaFonte || manterPlay);
  if (manterPlay) inicioPlay.visto = 0;   // para as decisoes, outra sessao
  manterPlay = 0;
  if (trocaFonte && duracaoReal) { durTrocaSeg = duracaoSeg; durTrocaNova = 0; durTrocaFonte = stream_atual(); }
  playhistorico_abrir(NULL, NULL);
#ifdef NV_TPK
  if (!trocaFonte) tbburn_sessao_nova();   // the playback "Burn in" row ends with the session
#endif
#ifdef NV_TPK
  // The crash after Back (27-28/10) came with no report: before the teardown,
  // make sure our SIGSEGV handler is the one on top (the main loop also checks
  // every frame; queda.h).
  queda_conferir("Back");
#endif
  if (!manter || trocaFonte) legTempZerar();
  directcache_encerrar();
  perdiResetarSessao();   // fecha o cartao, cancela o POST ao Gemini e solta o historico
  juntosui_cancelar_pressao_foco();
  opcoesFecharAgora();
  (void)central_consumir_retorno_opcoes();
  juntos_ao_voltar();
  juntosDiarioFeito = 0;
  saiuVisto = 0;
  imgsub_gl_limpar();
  atualizarIdentidade();
  int jaRetido = retido;
#ifdef NV_ANDROID
  // Sair com o erro na tela ou com o video parado: o app ainda pode nao ter
  // registrado a falha. Reabrir tem de conferir a fonte de novo.
  if (!jaRetido && comVideo && (erroFonte || video_falhou() || video_bufferando_ms() > 3000u)) player_fonte_largada();
#endif
  if (!jaRetido && !quadroCapturado && ajustes_retomada_morna() && comVideo && !ehCanal()) {
    quadroCapturado = 1; cacheboost_backend_quadro(1);
  }
  // A tela do DV nao sobrevive a sessao (Voltar ja a tirou; aqui e o resto:
  // troca de titulo, encerramento pelo app).
  if (dvtela_ativa()) { dvtela_sair(DVT_SAIDA_VOLTAR, dvRelogio()); video_dv_tela(0); }
  // #202: a velocidade e desta reproducao; o trailer da home e o proximo
  // titulo comecam em 1x.
  video_velocidade(VEL_NORMAL);
  legsync_encerrar();   // F05: cancela leitura/analise da sessao; join so no fim do app
  if (!jaRetido && identidadeValida()) lembrarFonte();
  // PERSONAL-SERVER END OF SESSION (Jellyfin/Emby/Plex): stop check-in (and
  // transcode release) for the URL this session played; addon URLs never match.
  // Before video_parar so the last position is still the pipeline's.
  if (!jaRetido && comVideo && !sessaoPassiva) servidores_reproducao_fim(video_url_atual(), posSeg, duracaoSeg);
  // Salvar ANTES de parar: video_parar descarrega o pipeline e a posicao some
  // junto. Titulo quase no fim conta como visto por inteiro — voltar a um card
  // marcando "2 min restantes" que na verdade acabou e pior que arredondar.
  // CLIPE DE ERRO NAO E PROGRESSO. Em 17/09 o scraper do Debridio caiu e passou
  // a responder 302 para https://static.debridio.com/scraperV2/500.mp4 — um mp4
  // de 26 KB, 1280x720, 30 s e ZERO faixas de audio. Eles tem um clipe por
  // codigo de erro (400/401/403/404/429/500), entao isto nao e um acidente de
  // um provedor so: e como a familia toda avisa que falhou.
  //
  // O webOS carrega esse arquivo sem reclamar — loadCompleted, playing, tudo
  // "No Error" — e o clipe termina em 30 s. O app leu isso como "acabou o
  // episodio" e mandou /scrobble/stop com 100%: TRES episodios do dono foram
  // marcados como assistidos no Trakt de verdade sem ninguem ter visto nada.
  //
  // O limiar e de duracao porque e o unico sinal que chega aqui sem depender do
  // provedor. Dois minutos nao descartam nada que este catalogo toque: filme e
  // episodio de serie. Canal ao vivo ja sai pelo ehCanal() logo abaixo, e a
  // duracao dele nem e comparavel.
  if (!jaRetido && comVideo && video_pronto() && duracaoSeg > 1.0f && duracaoSeg < 120.0f &&
      !ehCanal()) {
    printf("[player] fluxo de %.0f s: curto demais para ser o titulo, "
           "progresso NAO gravado (clipe de erro do provedor?)\n", duracaoSeg);
    fflush(stdout);
  }
  // TRAILER NAO E PROGRESSO, nem visto (#205). O detalhe toca o trailer do
  // IMDb pela MESMA pipeline de video do player (trailer.c: video_tocar), e o
  // prepare do trailer demora: o evento PRONTO dele (129 s, "tpk evento 1
  // (129036)") chega DEPOIS de o dono pedir Reproduzir, sem selo de sessao —
  // cai na sessao nova e vira a duracao do TITULO. O filme real toca, mas com
  // duracaoSeg = 129 a regra da conclusao (pos >= dur-60 e pos >= dur/2) da o
  // filme por VISTO a 69 s de reproducao real: pos := duracaoSeg grava 100%
  // no catalogo, o trakt.c manda /scrobble/stop 100%, visto_titulo marca o
  // filme no Simkl e na conta — "quase todos os filmes da fileira Trending"
  // marcados sem ninguem ter visto nada. O limiar e o mesmo do episodio
  // (player_duracao_suspeita): pipeline que diz MENOS DE UM TERCO da minutagem
  // do titulo nao descreve este titulo — nem o fim dele, nem onde a pessoa
  // parou. Nao se grava nada, em destino nenhum. (O aviso "Esta fonte parece
  // ser outra obra" ja disparava para este caso — a partir daqui ele tambem
  // segura a gravacao.)
  double catDur = identidadeValida() ? duracaoCatalogo() : 0.0;
  int aviso = identidadeValida() && avisoNoAr();
  int duracaoErrada = !jaRetido && comVideo && video_pronto() && duracaoSeg >= 120.0f &&
                      !ehCanal() && !partesAtiva() && identidadeValida() && duracaoNaoEDoTitulo();
  if (duracaoErrada) {
    printf("[player] duracao %.0fs contra %.0fs no catalogo: trailer ou fonte "
           "que nao e este titulo — progresso e visto NAO gravados\n",
           (double)duracaoSeg, catDur);
    fflush(stdout);
  }
  // PARIDADE COM O NUVIOTV OFICIAL (saveWatchProgress / saveWatchProgressInternal):
  // grava ao sair se o video da fonte principal chegou a aparecer, a duracao e
  // a real e a posicao passa de 1 s — quem pula para 94% e sai encontra 94% no
  // Continuar assistindo, como no oficial. Ate aqui eram 5 s TOCADOS: com um
  // seek logo depois de abrir (4,5 s tocados), a saida nao gravava nada.
  // O que fica de Legacy e PLR_PROVA_MIN_S de reproducao real: aqui o trailer
  // usa a MESMA pipeline (#205) e, sem nada tocado, a duracao pode ser a dele.
  int prova = !retomarDialogo && !pfSegurando && fontePrincipal() && duracaoReal && !esperandoFonte && !erroFonte && !video_falhou() &&
              isfinite(posSeg) && isfinite(duracaoSeg) && posSeg >= 1.0f &&
              assistidoSeg >= PLR_PROVA_MIN_S;
  // Prova do VISTO (#205): o que esta sessao tocou desde a base — o ponto
  // retomado, e so quando o registro diz que ele foi alcancado tocando e a
  // duracao e a mesma (a de um trailer de 129 s nao empresta a base do filme).
  double base = baseDur > 0.0 ? basePos : duracaoSeg * basePct / 100.0;
  if (!baseTocou || (baseDur > 0.0 && fabs(baseDur - duracaoSeg) > fmax(5.0, duracaoSeg * 0.02))) base = 0.0;
  int chegou;
  // `chegou` (alcancado tocando) continua sendo a regra #205: ele so diz COMO a
  // posicao foi alcancada, para a base da proxima sessao. O VISTO segue o
  // oficial: posicao >= 90% (ou o fim de Legacy: creditos / cartao A seguir).
  // VISTO = a regra de Legacy OU a do oficial. A de Legacy (#205/#100) conclui
  // antes dos 90% — no marcador de creditos ou no cartao A seguir — mas so com
  // o trecho realmente tocado. A do oficial (WatchProgress.isCompleted) e so a
  // POSICAO >= 90%, inclusive depois de um seek.
  double cred = credEfetivo();
  int duracaoContradita = cred > 1.0 && cred - duracaoSeg > intro_creditos_janela(duracaoSeg);
  int fimLegacy = player_regra_visto(base, assistidoSeg, posSeg, concluiuAgora(cred), &chegou);
  // A known later ending disproves completion by the reported percentage.
  int assistiu = !duracaoContradita && scrobble_concluiu(posSeg, duracaoSeg, fimLegacy);
  // FILME EM PARTES: so a ULTIMA parte conclui, pela regra do proprio
  // arquivo (a minutagem do catalogo e a do filme inteiro). O ponto da parte
  // fica guardado para o Retomar; concluido, sai.
  double durG = duracaoSeg, posG = posGravar();
  { double vp, vd; int ult = 0;
    if (!jaRetido && partesVirt(&vp, &vd, &ult)) {
      const PartesLista *sl = partes_sessao_lista();
      int k = partes_sessao_indice();
      // IntroDB describes the whole movie; embedded chapters describe this file.
      if (video_creditos() <= 1.0)
        duracaoContradita = cred > 1.0 && cred - vd > intro_creditos_janela(vd);
      assistiu = ult && !duracaoContradita &&
                 (player_regra_concluiu(posSeg, duracaoSeg, cred) || scrobble_concluiu(posSeg, duracaoSeg, 0));
      durG = vd; posG = vp;
      chegou = chegou && assistiu;
      printf("[partes] closing on part %d of %d at %.0f s: movie position %.0f of %.0f s%s\n",
             partes_numero(sl, k), partes_principais(sl), (double)posSeg, vp, vd, assistiu ? " (finished)" : "");
      fflush(stdout);
    } }
  // Replacing a source preserves resume position, never completes the title.
  if (trocaFonte) assistiu = chegou = 0;
  // O ARQUIVO DO TORBOX ABERTO PELA LISTA (partes.h), filme ou episodio: o
  // ponto dele para o Retomar voltar no mesmo arquivo; concluido, sai.
  { PartesPonto pt; char alvoA[64];
    alvoStream(alvoA, sizeof alvoA);
    if (!jaRetido && !aviso && !pfSegurando && comVideo && !sessaoPassiva && !ehCanal() && partes_arquivo_de(alvoA, &pt)) {
      const PartesLista *sl = partes_sessao_de(alvoA) ? partes_sessao_lista() : NULL;
      int k = partes_sessao_indice(), nx = sl ? partes_seguinte(sl, k) : -1;
      if (assistiu) partes_ponto_esquecer(alvoA, sessao_usuario(), perfis_ativo());
      // START OVER, O MESMO CONTRATO DO CHECKPOINT E DA TROCA DE PARTE
      // (recomecoGuardaArquivo, com a posicao do titulo: a virtual no filme em
      // partes; na reassistida, o parcial anterior dela): antes do ponto
      // antigo, o ponto do ARQUIVO tambem fica — senao o Retomar priorizaria o
      // arquivo no ponto baixo. Passou do ponto, o guarda cai e a saida grava.
      else if (recomecoGuardaArquivo(posG, durG, video_pronto() && posSeg > 1.0f && durG > 1.0)) {
        printf("[partes] do inicio: saiu em %.0f s, o ponto do arquivo fica\n", (double)posG);
        fflush(stdout);
      } else if (nx >= 0 && sl && pt.arquivo == sl->arq[k].id && duracaoSeg > 1.0f &&
               posSeg >= duracaoSeg - 3.0f) {
        // Saiu no fim de uma parte do meio: o Retomar abre a SEGUINTE do inicio.
        pt.arquivo = sl->arq[nx].id; pt.pos = 0;
        partes_ponto_guardar(alvoA, sessao_usuario(), perfis_ativo(), &pt);
        printf("[partes] closing at the end of part %d: Resume opens part %d\n",
               partes_numero(sl, k), partes_numero(sl, nx));
        fflush(stdout);
      } else if (video_pronto() && posSeg > 1.0f) {
        pt.pos = posSeg;
        partes_ponto_guardar(alvoA, sessao_usuario(), perfis_ativo(), &pt);
      }
    } else if (!jaRetido && !aviso && !pfSegurando && comVideo && !sessaoPassiva && !ehCanal()) arquivoAntigoSoltar(posG, durG, assistiu); }
  // Concluido e concluido: o registro leva o "alcancado tocando" que o selo
  // de visto do catalogo (cat_visto) le, como o markAsCompleted do oficial.
  if (assistiu) chegou = 1;
  if (duracaoContradita) chegou = 0;
  // Sem ela a posicao REAL continua gravada (barra, Continuar assistindo,
  // conta): so o arredondamento para 100% e o visto ficam de fora.
  if (identidadeValida() && !duracaoErrada && !jaRetido && prova && video_pronto() && duracaoSeg >= 120.0f &&
      !ehCanal()) {
    // CANAL nao grava progresso: uma transmissao ao vivo nao tem "onde parou" —
    // guardar posSeg contra a duracao reserva colocaria "Globo 68%" em
    // Continuar assistindo, que e justamente o que nao pode acontecer.
    // O FIM E O MESMO PARA OS DOIS LADOS DA CASA — issue #100.
    //
    // Era `posSeg >= duracaoSeg - 60`: so os ultimos 60 s arredondavam para o
    // fim, e so com o arredondamento o trakt.c manda /scrobble/stop (ele exige
    // >= 90%; abaixo disso vira /scrobble/pause, que nao marca nada). Mas o
    // cartao de "proximo episodio" declara o episodio terminado 120 s antes do
    // fim, ou no marcador de creditos — e num episodio de 18 min isso da 88,9%.
    // Quem aceitava o proximo episodio que o PROPRIO APP ofereceu saia abaixo
    // dos 90% e nada marcava: o relato #100, "tenho de marcar a mao".
    //
    // Agora ha um numero so, e e o do cartao (player_regra_concluiu). As duas
    // fontes de marcador sao lidas na mesma ordem de ofertaProximo: o capitulo
    // do Matroska descreve ESTA copia, o TheIntroDB descreve o lancamento.
    float pos = assistiu ? durG : posG;
    // START OVER: antes do ponto antigo, nada sobrescreve o ponto (recomecoSegura).
    int segura = !assistiu && recomecoSegura(pos, durG);
    if (segura) {
      printf("[player] do inicio: saiu em %.0f s, o ponto antigo (%.0f s, %.0f%%) fica\n", (double)pos, recomeco.pos,
             100.0 * recomeco.frac);
      fflush(stdout);
    }
    // Pelo indice CORRENTE do titulo, nao pelo guardado: depois de uma
    // republicacao o guardado grava o progresso no titulo errado.
    const CatItem *ci = item();
    int ia = ci ? cat_indice_por_imdb_tipo(ci->imdb, ci->tipo) : -1;
    if (ia >= 0 && !segura) {
      home_registrar_retorno(ia, pos, durG);
      ilhacart_player_saiu(ia, pos, durG, epT, epE);
    } else if (ia < 0) {
      printf("[player] progresso local ignorado: sem copia do tipo %s para %s\n",
             ci ? ci->tipo : "", ci ? ci->imdb : "");
      fflush(stdout);
    }
    saiuVisto = assistiu;
    if (assistiu) {
      printf("[visto] marcado por player pos=%.3f dur=%.3f assistido=%.3fs id=%s T%dE%d\n",
             (double)pos, durG, assistidoSeg, ci ? ci->imdb : "", epT, epE);
      fflush(stdout);
    }
    // A posicao gravada e sempre a REAL (ponto de retomada), com o como ela
    // foi alcancada: cat_visto e a proxima base leem `tocou`.
    if (assistiu && ci && epE == 0 && strcmp(ci->tipo, "series"))
      cqd_concluir_local(ci->imdb);
    // A reprise tem seu proprio parcial: nao pisa na retomada normal.
    // ARQUIVO E ESPELHO PELA IDENTIDADE DA SESSAO (o itemFixo: id + tipo),
    // nunca pelo indice `ia`: entre esta resolucao e a trava do catalogo uma
    // republicacao poe outra obra no slot, e o indice levava o espelho para
    // ela enquanto o arquivo ia para o titulo certo. `ia` so diz que ha copia.
    if (ia >= 0 && !sessaoRewatch && !segura) cat_salvar_progresso_id(ci->imdb, ci->tipo, pos, durG, epT, epE, chegou);
    // E tambem para o Trakt, que e de onde o "continue assistindo" vem: gravar
    // so aqui deixaria este app discordando dos outros aparelhos do dono.
    // Personal-server items stay private: no Trakt, friends feed or social
    // activity (jfid.h). The server got its own stop check-in above.
    if (ci && ci->imdb[0] && !jfid_e(ci->imdb)) {
      char id[64];
      int simklScr;
      idTrakt(ci, id, sizeof id);
      // Trakt also completes by percentage, so an invalid duration cannot be sent.
      if (!trocaFonte && !duracaoContradita && !segura) {
        scrobbleTrakt(SCR_EV_SAIU, ci, pos, durG, assistidoSeg, assistiu);
      }
      // Simkl (#459): mesmo scrobble, independente de o Trakt estar ligado.
      // Sem vinculo, id fora do IMDb ou guarda recusando: SCR_NADA.
      simklScr = trocaFonte || segura ? SCR_NADA : simkl_scrobble(SCR_EV_SAIU, id, pos, durG, assistidoSeg, assistiu);
      if (!trocaFonte && !duracaoContradita && !segura) mdbponte_scrobble(SCR_EV_SAIU, id, ci, pos, durG);
      // "ASSISTIU" para os amigos, so quando CONCLUIU e so se ela ligou a
      // atividade (ou os "vistos recentemente" do perfil). Largar aos 8% nao
      // assistiu nada — e nao chega a lugar nenhum.
      recomenda_atividade_fim(ci, assistiu);
      // A PARADA para o Social: fim, abandono (< 20%) ou progresso.
      atividade_player_saiu(pos, durG, assistiu);
      diariofontes_player_saiu(pos, durG, assistiu);
      if (assistiu && !trocaFonte && !duracaoContradita)
        registrarDiarioJuntos(ci, epT, epE);
      // O CHECK NA LISTA, LOCALMENTE E AGORA — a outra metade do #100.
      //
      // O relato e preciso: "mostra a barra de progresso mas nao fica com o
      // check". Sao dois dados diferentes e o player so escrevia UM. A barra
      // sai de cat_salvar_progresso_ep, logo acima; o check sai de vistoep, e
      // ate aqui NADA no player tocava nesse mapa — ele so era preenchido pela
      // leitura de /shows/<id>/progress/watched, que acontece ao abrir a pagina
      // de detalhe. Ou seja: mesmo com o Trakt aceitando o scrobble, o check so
      // aparecia na visita seguinte.
      //
      // Otimista de proposito, como o gesto manual da folha ja e ("o efeito
      // LOCAL ja aconteceu antes de o fio nascer", episodios.c): a proxima
      // leitura do Trakt corrige se o servidor tiver recusado.
      // CONCLUIU TAMBEM E "VISTO" NO SIMKL E NA CONTA, e so quando assistiu:
      // um episodio largado aos 0,8% gera `[trakt] pause ... 0.8%` (scrobble,
      // "parei aqui") e nao pode virar historico em lugar nenhum. O Trakt fica
      // de fora da mascara porque o scrobble acima ja fecha o visto la. Um
      // pedido por conclusao, e so quando o check local ainda nao existia —
      // rever um episodio ja visto nao reescreve historico.
      // EXCETO NA SESSAO DE REASSISTIR (rewatch.h): la cada conclusao e um play
      // novo e o historico vai de novo, mesmo com o check ja marcado.
      int reassistindo = sessaoRewatch && rewatch_ativa(ci->imdb);
      if (assistiu) {
        int dest = visto_destinos() & ~VISTO_TRAKT;
        // O stop do scrobble ja fecha o visto no Simkl (e cai no historico
        // sozinho se falhar): mandar o historico de novo seria pedido em dobro.
        if (simklScr == SCR_STOP) dest &= ~VISTO_SIMKL;
        wsenvio_suprimir_visto(1);
        if (epT >= 0 && epE > 0) {
          if (reassistindo || vistoep_estado(ci->imdb, epT, epE) != 1) {
            VistoPar par = { (short)epT, (short)epE };
            visto_episodios(ci->imdb, "series", &par, 1, 1, dest);
          }
        } else if (strcmp(ci->tipo, "series")) {
          visto_titulo(ci->imdb, ci->tipo, NULL, 0, 1, dest);
        }
        wsenvio_suprimir_visto(0);
      }
      if (assistiu && epT >= 0 && epE > 0) vistoep_definir(ci->imdb, epT, epE, 1);
      // A sessao anota o que foi revisto (selo "Nx") ou onde parou a meio.
      if (reassistindo && epT >= 0 && epE > 0) {
        if (assistiu) rewatch_registrar(ci->imdb, epT, epE);
        else if (durG > 0.0f)
          // So o Start over confirmado guarda o parcial anterior; a API
          // legada (player_do_inicio: Minha Noite, cenas, partes, Juntos)
          // abre sem retomar e grava o ponto novo.
          player_rewatch_parcial_saida(ci->imdb, epT, epE, (int)(posSeg * 100.0f / durG), recomecoPedido || pontoRecusado);
        sync_sujar_progresso();
      }
      // E para a CONTA. Trakt e conta sao dois destinos diferentes: nem todo
      // usuario liga o Trakt, e o progresso do app oficial vem da conta.
      sync_sujar_progresso();
    }
    // A fileira "Continuar assistindo" so era refeita no ciclo completo da
    // descoberta (issue #38): sem isto o titulo terminado ficava nela e o que
    // comecou agora nao entrava ate a proxima volta.
    desc_refazer_continuar();
  }
  if (!jaRetido) {
    wsParou(!duracaoErrada && prova && assistiu, !duracaoErrada);
    aevParou();
  }
  if (!jaRetido && comVideo && !ehCanal() && (!prova || !assistiu)) {
    printf("[visto] encerramento player pos=%.3f dur=%.3f assistido=%.3fs fonte=%d prova=%d id=%s T%dE%d\n",
           (double)posSeg, (double)duracaoSeg, assistidoSeg, fontePrincipal(), prova,
           temFixo ? itemFixo.imdb : "", epT, epE);
    fflush(stdout);
  }
  // QUANTO CUSTA CADA PASSO DA SAIDA, e por que isto e uma medida e nao um
  // conserto.
  //
  // O relato e "saio do filme e trava", no Tizen. Duas hipoteses cairam antes
  // de virarem codigo: trakt_marcar ja roda em fio proprio e detached (nao
  // bloqueia nada), e o progresso local so mexe em memoria e num arquivo curto.
  // O que sobra no fio do desenho e o desmonte do AVPlay — p.stop() seguido de
  // p.close(), sincronos, e `webapis.avplay` so existe no fio principal, entao
  // nao ha para onde mover.
  //
  // Se esses milissegundos forem milhares, a resposta nao e "tirar do fio
  // principal" (impossivel): e a tela DIZER que esta saindo em vez de parecer
  // travada. Medir antes de escolher.
  { Uint32 t0 = SDL_GetTicks(), tv;
#ifdef NV_ANDROID
    // Depois da adocao, o buffer pertence a este player, mesmo se a fonte
    // ainda aguarda legendas. Voltar/Stop nao deixa o token armado para
    // outra abertura. O Next ja armado sobrevive ao fechamento do video
    // anterior, que ainda tem comVideo e usa pararMantendoPreparo.
    if (!manter && !comVideo && preTitulo.adotado)
      player_precarregar_cancelar(0);
#endif
    if (comVideo && !manter) video_parar();
    if (!manter) proxyts_timeshift_encerrar();
    tv = SDL_GetTicks();
    pausao_fechar();
    reacao_fechar();
    episodios_fechar();
    if (!manter) { intro_desligar(); introIdx=introT=introE=-1; }
    seekr_desligar();
    capEnviadosN = -1; capEnviadosSoma = -1.0;   // seekr_desligar dropped the list: send it again on reopen
    memset(capTexConhecido, 0, sizeof capTexConhecido);
    // Antes do legenda_desligar: o fio do mkvass ainda entregaria um lote ao
    // overlay depois do desligamento, e o proximo titulo abriria com a legenda
    // do anterior. mkvass_parar grava o sidecar parcial com o que ja veio.
    mkvass_parar();
    mkvass_video_aberto(0);
    if (!manter) { legenda_desligar(); memlog_devolver(); }
    printf("[player] saida: video %s %u ms, resto %u ms\n", manter ? "retido" : "parar",
           (unsigned)(tv - t0), (unsigned)(SDL_GetTicks() - tv));
    fflush(stdout); }
  if (!manter) comVideo = 0;
  retido = manter; if (!manter) retidoVoo = 0;
  prepararRetencao = 0; saidaIlhaDesde = 0;
  esperandoFonte = 0; aberto = 0; saindo = 0; pediuSair = 0;
  pfTroca = pfSegurando = 0;
  outroCorteZerar();
  recuperacao = (PlrRecuperacao){0};
  erroBotao = 0; erroFarolAcao = FAROL_A_NENHUMA; pedFarolAcao = 0;
  cinemaArteIniciar(NULL);
  pedProxT = pedProxE = trocaEpisodio = pedRecarregar = 0;
  scrubbing = scrubToque = 0; scrubInicio = 0.0;
  mini = 0; querMini = 0; miniGuia = 0; janAtiva = 0;
  avisarCascaAberto(0);
  // Os DOIS relogios, e nao so o do primeiro quadro. `pgDesde` sobrevivendo ao
  // fechamento faria a proxima reproducao achar que a janela do aviso ja tinha
  // corrido — o aviso simplesmente nao entraria, sem nada no log dizendo por
  // que. Ver a nota no desenho da guia parental.
  inicioImagem = 0; prontoAnel = 0; pgDesde = pgQuadro = 0;
}

void player_encerrar(void) {
  erroTextoZerar();
  player_duck_conquista(0.0f);
  // O filtro temporario das acoes de fonte do Farol vale para ESTA reproducao.
  // player_encerrar_fonte (troca de fonte da mesma reproducao) o conserva.
  if (farolacao_fonte_encerrar) farolacao_fonte_encerrar();
  // Farol (#34): buffer maior e HDR desligado valem so para ESTA reproducao.
  // player_encerrar_fonte (troca de fonte da mesma reproducao) os conserva.
  if (farolacao_rede_encerrar) farolacao_rede_encerrar();
  if (retido) player_descartar_retido(); else fecharSessao(0, 0);
}

void player_encerrar_fonte(void) {
#ifdef NV_ANDROID
  // Sem video, nenhuma fonte foi largada: a escolhida agora pode ser a mesma,
  // com o destino que a conferencia acabou de guardar. O retido tem comVideo.
  if (comVideo) player_fonte_largada();
#endif
  if (retido) player_descartar_retido(); else fecharSessao(0, 1);
}

// So o voo (RETIDO SO PARA O VOO, acima): Android, saida para a ilha, com
// animacao. Sem o ajuste de reter, a sessao vive so ate o pouso.
static int reterSoVoo(void) {
#ifdef NV_ANDROID
  return !ajustes_manter_video() && ajustes_saida_player_home() &&
         !ajustes_animacoes_reduzidas();
#else
  return 0;
#endif
}

static int podeReter(void) {
  const CatItem *c = item();
  // OPT-IN (05/10): so com "Manter o video pronto ao sair" (Avancado, padrao
  // Desligado; nunca no perfil seguro). Sem ele a saida fecha a sessao na hora
  // e o Retomar reabre pela fonte guardada (fontevolta.h) — exceto o voo da
  // saida no Android, que segura o quadro parado ate pousar (reterSoVoo).
  return !sessaoPassiva && !xtream_url_limitada(video_url_atual()) && (ajustes_manter_video() || reterSoVoo()) &&
         comVideo && !ehCanal() && c && c->imdb[0] && !erroFonte &&
         video_pronto() && video_ativo() && !video_falhou() && !video_terminou() &&
         !video_conflito_recurso() && !video_reconectando() && video_url_atual()[0] &&
         duracaoSeg >= 120.0f && home_retorno_vale(idxAtual(), posSeg, duracaoSeg) &&
         !concluiuAgora(credEfetivo());
}

void player_preparar_retencao(void) {
  // Antes do fade terminar, para o ack chegar enquanto a tela ainda e do
  // player. Sem confirmacao na saida, o app usa o fechamento normal.
  if (!quadroCapturado && ajustes_retomada_morna() && comVideo && !ehCanal()) {
    quadroCapturado = 1; cacheboost_backend_quadro(1);
  }
  if (prepararRetencao || retido || !podeReter()) return;
  prepararRetencao = 1;
#ifdef NV_ANDROID
  saidaIlhaDesde = SDL_GetTicks() | 1u;
#endif
  video_pausar(1);
}

// Durable local checkpoint every 30 s; account updates every five minutes.
// Keep source ownership, real-duration and watched-proof guards.
#define PLR_PARCIAL_INTERVALO_S 30.0f
#define PLR_PARCIAL_SEEK_S 0.7f
// O mesmo atraso vale para saltos de cena, que nao passam pelo scrubbing.
static float parcialSeek;
#define PLR_PARCIAL_LIMIAR_S 5.0
static void gravarProgressoParcial(int conta, const char *porque) {
  if (retomarDialogo || pfSegurando) return;
  atualizarIdentidade();
  if (identidadeValida() && !esperandoFonte) lembrarAudioAgora();
  const CatItem *ci = item();
  double base;
  int chegou, ia;
  if (!identidadeValida() || !ci || !ci->imdb[0] || jfid_e(ci->imdb) || !comVideo || !fontePrincipal() || !duracaoReal ||
      !video_pronto() || esperandoFonte || erroFonte || video_falhou() || ehCanal() || scrubbing ||
      !isfinite(posSeg) || !isfinite(duracaoSeg) || duracaoSeg < 120.0f || posSeg < 1.0f ||
      assistidoSeg < PLR_PROVA_MIN_S ||
      (!partesAtiva() && duracaoNaoEDoTitulo()))
    return;
  if (parcialPos >= 0.0 && fabs(posSeg - parcialPos) < (conta ? 0.5 : PLR_PARCIAL_LIMIAR_S)) return;
  // START OVER: os checkpoints (30 s, pausa, busca, fundo) nao gravam antes do
  // ponto antigo — nem local, nem conta, nem Trakt/Simkl.
  { double vp = posSeg, vd = duracaoSeg;
    partesVirt(&vp, &vd, NULL);
    if (recomecoSegura(vp, vd)) return;
    arquivoAntigoSoltar(vp, vd, 0); }
  ia = cat_indice_por_imdb_tipo(ci->imdb, ci->tipo);
  if (ia < 0) {
    printf("[player] progresso parcial ignorado: sem copia do tipo %s para %s\n", ci->tipo, ci->imdb);
    fflush(stdout); return;
  }
  base = baseDur > 0.0 ? basePos : duracaoSeg * basePct / 100.0;
  if (!baseTocou || (baseDur > 0.0 && fabs(baseDur - duracaoSeg) > fmax(5.0, duracaoSeg * 0.02))) base = 0.0;
  (void)player_regra_visto(base, assistidoSeg, posSeg, 0, &chegou);
  // Contradictory credits also invalidate the catalogue's watched proof.
  double cred = credEfetivo();
  if (cred > 1.0 && cred - duracaoSeg > intro_creditos_janela(duracaoSeg)) chegou = 0;
  { double vp = posGravar(), vd = duracaoSeg;
    if (partesVirt(&vp, &vd, NULL)) chegou = 0;   // o visto e so da saida da ultima parte
    // Pela identidade da sessao, como a saida (cat_salvar_progresso_id): o
    // indice resolvido acima nao e relido depois da resolucao.
    // O fsync do ponto do meio corre fora do fio de desenho (17 a 44 ms na TCL,
    // 356 ms no registro de 28/11). Indo para o fundo o processo pode morrer: grava ja.
    prog_disco_adiado(strcmp(porque, "background") != 0);
    int gravou = cat_salvar_progresso_id(ci->imdb, ci->tipo, vp, vd, epT, epE, chegou);
    prog_disco_adiado(0);
    if (!gravou) return; }
  gravou_ok = 1; gravouT = epT; gravouE = epE;
  dados_sincronizar_logo();
  if (conta) {
    sync_sujar_progresso();
    char id[64];
    if (epT >= 0 && epE > 0) snprintf(id, sizeof id, "%.*s:%d:%d", (int)strcspn(ci->imdb, ":"), ci->imdb, epT, epE);
    else snprintf(id, sizeof id, "%s", ci->imdb);
    double sp = posGravar(), sd = duracaoSeg;
    partesVirt(&sp, &sd, NULL);
    scrobbleTrakt(SCR_EV_PONTO, ci, sp, sd, assistidoSeg, 0);
    simkl_scrobble(SCR_EV_PONTO, id, sp, sd, assistidoSeg, 0);
    mdbponte_scrobble(SCR_EV_PONTO, id, ci, sp, sd);
    parcialConta = 0;
  }
  parcialPos = posSeg;
  printf("[visto] ponto gravado (%s) pos=%.1f dur=%.1f (%.0f%%)%s\n", porque, posGravar(),
         (double)duracaoSeg, 100.0 * posGravar() / duracaoSeg, posGravar() != posSeg ? " (burned picture's time)" : "");
  fflush(stdout);
}

int player_suspender(void) {
  if (!prepararRetencao || !podeReter() || !video_pausa_confirmada()) return 0;
  retidoPerfil = perfis_ativo();
  snprintf(retidoConta, sizeof retidoConta, "%s", sessao_usuario());
  snprintf(retidoUrl, sizeof retidoUrl, "%s", video_url_atual());
  retidoDesde = SDL_GetTicks();
  retomarMkv = mkvass_ocupado();
  retidoVoo = reterSoVoo();
  player_inicio_saida(PS_SUSPENSA);
  fecharSessao(1, 0);
  if (retidoVoo)
    printf("[player] sessao pausada so ate o voo pousar (teto %u ms), depois solta\n", PLR_RETIDO_VOO_MS);
  else
    printf("[player] sessao pausada pronta para retomar (teto %u ms; 0 = sem limite)\n", ajustes_manter_video_ms());
  return 1;
}

int player_retido(void) { return retido; }
int player_retido_so_voo(void) { return retido && retidoVoo; }

void player_descartar_retido(void) {
  if (!retido) return;
  // Farol (#34): a reproducao que estava suspensa morreu — os overrides
  // "so desta reproducao" (buffer maior, HDR desligado) morrem com ela, o
  // mesmo fim que player_encerrar ja garante sem retido.
  if (farolacao_rede_encerrar) farolacao_rede_encerrar();
  // Um backend ja substituido nao pertence mais a esta sessao.
  if (strcmp(retidoUrl, video_url_atual())) comVideo = 0;
  fecharSessao(0, 0); // progresso ja gravado na suspensao, nao faz outro scrobble
  retidoUrl[0] = retidoConta[0] = 0;
  retomarMkv = 0; retidoVoo = 0;
}

#ifdef NV_TPK
// O alvo que so esta tela conhece (seek em voo, comeco de um scrub), guardado
// no primeiro aviso de fundo: o host pode avisar a janela escondida antes do
// OnPause que anota a parada. Vale 3 s.
static double fundoAlvoTela = -1.0;
static Uint32 fundoAlvoEm;
#endif

void player_ciclo_evento(Uint32 tipo) {
  if (tipo == SDL_APP_WILLENTERBACKGROUND || tipo == SDL_APP_DIDENTERBACKGROUND ||
      tipo == SDL_APP_LOWMEMORY || tipo == SDL_APP_TERMINATING) {
    if (tipo != SDL_APP_LOWMEMORY) {
      inicioEsperaSemQuadro();
      playinicio_fundo(&inicioPlay, SDL_GetTicks());
    }
#ifdef NV_TPK
    // SAIDA DO APP: o host para o player (#412). A sessao do video fica
    // suspensa no ponto exato e reabre quando o app volta (video_tpk.c).
    if (tipo != SDL_APP_LOWMEMORY && aberto && comVideo && !ehCanal()) {
      Uint32 agora = SDL_GetTicks();
      if (fundoAlvoTela < 0.0 || agora - fundoAlvoEm > 3000u) {
        fundoAlvoTela = vooAtivo ? vooAlvo : scrubbing ? scrubInicio : -1.0;
        fundoAlvoEm = agora;
      }
      if (video_tpk_fundo(fundoAlvoTela)) {
        // A sessao do video e dona do alvo agora: sem seek em voo nem scrub.
        if (scrubbing) { scrubbing = scrubToque = scrubTocava = 0; scrubPassos = 0; scrubInicio = 0.0; }
        vooAtivo = 0; vooRetryEm = 0;
        fundoAlvoTela = -1.0;
        tocando = 0;
        pfDesfeita();
        pfCancelar(); pfSegurando = pfDevido = 0;   // volta pausado, como sem a espera
      }
    }
#endif
    if (aberto && fontePrincipal() && !scrubbing) {
      double p = video_pos();
      if (isfinite(p) && p >= 0) posSeg = (float)p;
      gravarProgressoParcial(1, "background");
    }
    // Pouca memoria chega com o app na frente: a sessao da sala fica aberta.
    if (tipo != SDL_APP_LOWMEMORY && aberto && juntos_no_player()) player_encerrar();
#ifdef NV_TPK
    if (tipo == SDL_APP_LOWMEMORY) mkvfix_memoria_soltar("low memory");
#endif
    player_descartar_retido(); retomamorna_cancelar();
  }
}

#if defined(NV_TPK) || defined(NV_WEBOS)
static void acordar(void);
// Aviso da reabertura depois da volta (video_tpk.c / video.c da LG):
// 1 = reabrindo: controles pausados no ponto. 2 = a reabertura desistiu:
// fecha como no Voltar (progresso gravado na saida).
static void fundoRetomadaEvento(int ev) {
  if (ev == 1 && aberto) {
#ifdef NV_TPK
    fundoAlvoTela = -1.0;
#endif
    tocando = 0; acordar();
  } else if (ev == 2 && aberto && !saindo) {
    printf("[player] resume after background gave up: closing the player at %.1f s\n", video_pos());
    fflush(stdout);
    saindo = 1; pediuSair = 1;
    glem_aviso_curto(i18n("Não deu para retomar o vídeo. Play continua de onde você parou"));
  }
}
#endif

#ifdef NV_WEBOS
// main.c: o app saiu da tela (janela escondida/minimizada, app no fundo) ou
// voltou (janela visivel, foco, restaurada, uma tecla). Perder so o foco (a
// barra da Home ou o menu da TV por cima do video) NAO chega aqui.
void player_webos_janela(int saiu, const char *porque) {
  if (!saiu) { video_webos_voltou(porque); return; }
  juntosui_cancelar_pressao_foco();
  if (!aberto || retido || !comVideo || ehCanal()) return;
  // O seek em voo da LG mora no video.c (seekAlvo); daqui so o comeco de um
  // scrub, que ainda nao virou seek.
  if (video_webos_fundo(scrubbing ? scrubInicio : -1.0, porque)) {
    // A sessao do video e dona do alvo agora: sem scrub.
    if (scrubbing) { scrubbing = scrubToque = scrubTocava = 0; scrubPassos = 0; scrubInicio = 0.0; }
    tocando = 0;
    pfDesfeita();
    pfCancelar(); pfSegurando = pfDevido = 0;   // volta pausado, como sem a espera
  }
}
// A cada quadro (app.c): os avisos da reabertura.
void player_webos_fundo_passo(void) { fundoRetomadaEvento(video_webos_retomada_evento()); }
#endif

#ifdef NV_TPK
// A cada quadro (app.c), aberto ou nao: diz ao video_tpk.c se a tela do
// player esta aberta e atende os avisos da saida/volta do app.
void player_tpk_fundo_passo(void) {
  Uint32 agora = SDL_GetTicks();
  int ev;
  video_tpk_tela_publicar(aberto && !retido);
  // 1/2: fundoRetomadaEvento. 3 = o host parou a sessao retida no fundo:
  // solta como no prazo.
  ev = video_tpk_retomada_evento();
  if (ev == 1 || ev == 2) fundoRetomadaEvento(ev);
  else if (ev == 3 && retido) {
    printf("[player] retained session dropped: stopped in the background (%u ms)\n", (unsigned)(agora - retidoDesde));
    fflush(stdout);
    player_descartar_retido();
  }
}
#endif

void player_validar_retido(Uint32 agora) {
  const char *por = NULL;
  if (!retido) return;
  // (Sint32): `agora` e o do inicio do quadro e retidoDesde pode ser mais novo.
  unsigned prazo = ajustes_manter_video_ms();
  if (!retidoVoo && prazo && (Sint32)(agora - retidoDesde) >= (Sint32)prazo) por = "prazo";
  else if (retidoVoo && (Sint32)(agora - retidoDesde) >= (Sint32)PLR_RETIDO_VOO_MS) por = "voo pousou";
  else if (perfis_ativo() != retidoPerfil || strcmp(retidoConta, sessao_usuario())) por = "perfil";
  else if (strcmp(retidoUrl, video_url_atual())) por = "outro video";
  else if (!video_pausa_confirmada()) por = "pausa perdida";
  else if (video_falhou() || video_terminou() || video_conflito_recurso() || video_reconectando()) por = "backend";
  if (!por) return;
  printf("[player] sessao retida solta: %s (%u ms)\n", por, (unsigned)(SDL_GetTicks() - retidoDesde));
  fflush(stdout);
  player_descartar_retido();
}

int player_retomar_retido(const char *imdb, int t, int e) {
  Uint32 agora = SDL_GetTicks();
  player_validar_retido(agora);
  if (!retido) return 0;
  if (!imdb || strcmp(imdb, itemFixo.imdb) || t != epT || e != epE) {
    player_descartar_retido(); return 0;
  }
  retido = 0; retidoVoo = 0; quadroCapturado = 0; aberto = 1; saindo = pediuSair = 0;
  desc_episodios_garantir(idxAtual());
  entrada = 1.0f; visivel = 0; anim = 0.0f; soBarra = 0;
  scrubbing = barraFoco = scrubToque = 0; scrubInicio = 0.0; encolhe = 1.0f; encolheT = encolheAlvo = 0.0f;
  ultimoInput = agora; retomadaAplicada = 1; tocando = 1;
  playinicio_abrir(&inicioPlay, agora, 1, !sessaoPassiva);
  inicioEntrada((PlrEntrada)-1, agora);
  playinicio_evento(&inicioPlay, agora, "retido");
  // A carga lógica começa no pedido de despausar, sem recriar o pipeline.
  playinicio_carga(&inicioPlay, SDL_GetTicks());
  medirAbertura = 0;   // a medida desta volta e a "retomada pronta" abaixo
  relogio_zerar(&relLeg);
  assistidoAmostra = 0;
  avisarCascaAberto(1); aplicarAspecto();
  mkvass_video_aberto(1);
  if (retomarMkv) mkvass_retomar();
  retomarMkv = 0;
  video_pausar(0);
  printf("[player] retomada pronta: %u ms, sem load nem seek\n", (unsigned)(SDL_GetTicks() - agora));
  return 1;
}

// MINI-PLAYER (PiP) DE CANAL AO VIVO.
//
// Sair de um canal para a home nao precisa matar a transmissao: o plano de
// video aceita qualquer retangulo de destino (video_janela), entao "sair"
// encolhe o destino para um canto e o desenho fura a superficie ali — o
// decode, que era o custo de verdade, continua exatamente o mesmo, e voltar a
// tela cheia e instantaneo porque o fluxo nunca parou. So canal entra: um
// filme no canto tem progresso, episodio e fim para cuidar; um canal ao vivo
// nao perde nada.
// O CANAL NO CANTO (Glass UI): um cartaz-ilha de 500 a 40 das bordas — o
// video 480x270 com raio 22 dentro do miolo, e embaixo a faixa com AO VIVO,
// o canal e o programa, e as dicas. PLR_PIP_* e o retangulo do VIDEO.
// Tudo em px da tela REAL, que e o que vai ao plano de video; abaixo de 100% o
// cartaz encolhe no canto (margens no lugar) e o video fica em pixel inteiro.
static float telaMenorK(void) { float t = gfx_escala_txt(); return t < 1.0f ? t : 1.0f; }
static float telaMenorLigar(void) {   // devolve o fator anterior, para gfx_escala_sair
  float ant = gfx_escala_txt_entrar();
  if (gfx_escala_txt() >= 1.0f) gfx_escala_sair(ant);
  return ant;
}
static float pipPx(float v) { return telaMenorK() < 1.0f ? floorf(v + 0.5f) : v; }
#define PLR_PIP_ILHA_H 368.0f
#define PLR_PIP_W  pipPx(480.0f * telaMenorK())
#define PLR_PIP_H  pipPx(270.0f * telaMenorK())
#define PLR_PIP_X  pipPx(NV_TELA_W - 40.0f - 500.0f * telaMenorK() + 10.0f * telaMenorK())
#define PLR_PIP_Y  pipPx(NV_TELA_H - 40.0f - PLR_PIP_ILHA_H * telaMenorK() + 10.0f * telaMenorK())

// O destino em miniatura: a caixa e 16:9 e a proporcao do quadro e respeitada
// DENTRO dela — um canal 4:3 letterboxa na caixa em vez de esticar.
static PlrRect miniGuiaCaixa = { 1040.0f, 108.0f, 800.0f, 450.0f };
static int miniGuiaPreencher;
void player_mini_guia_preencher(int on) { miniGuiaPreencher = on; }
static PlrRect miniDestino(void) {
  PlrRect o = { PLR_PIP_X, PLR_PIP_Y, PLR_PIP_W, PLR_PIP_H };
  if (miniGuia) {
    o = miniGuiaCaixa;
    if (miniGuiaPreencher && video_recorte_fonte()) return o;
  }
  int vwI, vhI;
  decoderDimensoesVideo(&vwI, &vhI);
  float vw = (float)vwI, vh = (float)vhI;
  if (vw > 1.0f && vh > 1.0f) {
    float ca = vw / vh, ba = o.w / o.h;
    if (ca > ba) { float h = o.w / ca; o.y += (o.h - h) * 0.5f; o.h = h; }
    else         { float w = o.h * ca; o.x += (o.w - w) * 0.5f; o.w = w; }
  }
  return o;
}

int  player_minimizavel(void) {
  return canalSessao && comVideo && !(xtream_e_id(player_id_canal()) && xtream_conexoes_limitadas());
}
int  player_mini_ativo(void)  { return mini; }
void player_manter_mini(void) {
  querMini = !(xtream_e_id(player_id_canal()) && xtream_conexoes_limitadas());
}

void player_minimizar(void) {
  PlrRect r;
  if (!player_minimizavel()) { player_encerrar(); return; }
  mini = 1; pediuSair = 0; visivel = 0;
#if defined(NV_ANDROID) && defined(NV_TOUCH_UI)
  android_player_tela_cheia(0);
#endif
  pausao_fechar(); episodios_fechar(); posplay_fechar();
  // O video encolhe ate o canto, nos degraus do guia; reduzido vai direto.
  if (!playerAnimReduzida()) { janelaAnimar(telaCheia(), miniDestino()); if (janAtiva) return; }
  r = miniDestino();
  video_janela((int)(r.x + 0.5f), (int)(r.y + 0.5f),
               (int)(r.w + 0.5f), (int)(r.h + 0.5f));
}

// Tela cheia "contain" pela proporcao do quadro: o fim da animacao de
// crescer. O modo de proporcao de verdade (zoom, recorte) entra no ultimo
// degrau, por aplicarAspecto.
static PlrRect telaCheia(void) {
  PlrRect o = { 0.0f, 0.0f, NV_TELA_W, NV_TELA_H };
  float q = aspectoQuadro(), t = NV_TELA_W / NV_TELA_H;
  if (q > t + 0.01f) { o.h = NV_TELA_W / q; o.y = (NV_TELA_H - o.h) * 0.5f; }
  else if (q < t - 0.01f) { o.w = NV_TELA_H * q; o.x = (NV_TELA_W - o.w) * 0.5f; }
  return o;
}
static void janelaMandar(PlrRect r) {
  if (mini && miniGuia && miniGuiaPreencher && video_recorte_fonte()) {
    int vw,vh,sw,sh;
    int decoderAnunciou=decoderDimensoesVideo(&vw,&vh);
    sw=vw;sh=vh;
    if(decoderAnunciou&&vw>1&&vh>1&&r.w>1&&r.h>1){
      if((float)vw/vh>r.w/r.h)sw=(int)(vh*r.w/r.h);
      else sh=(int)(vw*r.h/r.w);
      video_janela_fonte((vw-sw)/2,(vh-sh)/2,sw,sh,
        (int)(r.x+.5f),(int)(r.y+.5f),(int)(r.w+.5f),(int)(r.h+.5f));
      return;
    }
  }
  video_janela((int)(r.x + 0.5f), (int)(r.y + 0.5f), (int)(r.w + 0.5f), (int)(r.h + 0.5f));
}
static void janelaAnimar(PlrRect de, PlrRect para) {
#ifdef NV_TPK
  // Native display writes block on Samsung; send only the final rectangle.
  (void)de; (void)para;
  janAtiva = 0;
  aplicarAspecto();
#else
  janDe = de; janPara = para; janAgora = de; janT = 0.0f; janEm = 0; janMs = 0; janAtiva = 1;
#endif
}
// Um degrau por PLR_ENC_MS. Curva ease-out (1-(1-t)^3): parte rapido e
// assenta devagar, que e o que se le como "o video veio para a frente".
static void janelaPasso(Uint32 agora) {
  float k, u;
  if (!janAtiva || agora < janEm) return;
  janT += 1.0f / (float)PLR_ENC_PASSOS;
  if (janT > 1.0f) janT = 1.0f;
  u = 1.0f - janT; k = janMs ? 1.0f - (u > 0.0f ? powf(2.0f, -10.0f * janT) : 0.0f) : 1.0f - u * u * u;
  janAgora.x = janDe.x + (janPara.x - janDe.x) * k;
  janAgora.y = janDe.y + (janPara.y - janDe.y) * k;
  janAgora.w = janDe.w + (janPara.w - janDe.w) * k;
  janAgora.h = janDe.h + (janPara.h - janDe.h) * k;
  janEm = agora + (janMs ? janMs : PLR_ENC_MS);
  if (janT >= 1.0f) {
    janAtiva = 0;
    if (mini) janelaMandar(miniDestino());
    else aplicarAspecto();
  } else janelaMandar(janAgora);
}

// A VOLTA DA ILHA (F11-29, M12b): Retomar no cartao do player minimizado. O
// video cresce da mini capa ate a tela cheia em 320 ms expo-out, com a Home em
// volta, sem recarregar. Os mesmos degraus do guia, mais juntos. Reduzido:
// nada anda, a pagina cruza para o video em 120 ms (player_desenhar).
#define PLR_VOLTA_MS (320u / PLR_ENC_PASSOS)
void player_crescer_de(float x, float y, float w, float h) {
  Uint32 agora = SDL_GetTicks();
  if (!aberto || !comVideo || mini || w < 2.0f || h < 2.0f) return;
  if (playerAnimReduzida()) { cruzaRetidoEm = agora ? agora : 1; return; }
  janelaAnimar((PlrRect){ x, y, w, h }, telaCheia());
  if (!janAtiva) return;
  janMs = PLR_VOLTA_MS; janEm = agora + janMs;
  janelaMandar(janAgora);
}
// 0..1 da volta com movimento reduzido; 1 = nao ha cruzamento.
static float cruzaRetido(void) {
  Uint32 d;
  if (!cruzaRetidoEm) return 1.0f;
  d = SDL_GetTicks() - cruzaRetidoEm;
  if (aberto && !mini && d < NV_MOTION_FADE_REDUCED_MS) return (float)d / (float)NV_MOTION_FADE_REDUCED_MS;
  cruzaRetidoEm = 0;
  return 1.0f;
}

int player_janela_animando(float *x, float *y, float *w, float *h) {
  if (!janAtiva) return 0;
  if (x) *x = janAgora.x;
  if (y) *y = janAgora.y;
  if (w) *w = janAgora.w;
  if (h) *h = janAgora.h;
  return 1;
}

void player_mini_no_guia(float x, float y, float w, float h) {
  PlrRect de = miniDestino();
  int eraCanto = mini && !miniGuia;
  miniGuiaCaixa = (PlrRect){ x, y, w, h };
  miniGuia = 1;
  // Um PiP de canto que vira preview do guia desliza do canto ate o preview.
  if (eraCanto && comVideo) janelaAnimar(de, miniDestino());
}
int  player_mini_no_guia_ativo(void) { return mini && miniGuia; }

void player_minimizar_para_guia(float x, float y, float w, float h) {
  PlrRect de;
  // The guide reuses this pipeline; connection limits only guard new streams.
  if (!canalSessao || !comVideo) { player_encerrar(); return; }
  de = telaCheia();
  miniGuiaCaixa = (PlrRect){ x, y, w, h };
  miniGuia = 1;
  mini = 1; pediuSair = 0; visivel = 0; aberto = 0; saindo = 0;
  avisarCascaAberto(0);
  pausao_fechar(); episodios_fechar(); posplay_fechar();
  janelaAnimar(de, miniDestino());
}

void player_restaurar(void) {
  if (!mini) return;
  if (miniGuia && comVideo) {
    // Do preview do guia para a tela cheia, crescendo, com o MESMO fluxo: nada
    // de video_tocar, nada de busca de fonte.
    PlrRect de = miniDestino();
    miniGuia = 0;
    mini = 0; aberto = 1; saindo = 0; entrada = 0.0f;
    visivel = 1; soBarra = 0; ultimoInput = SDL_GetTicks();
    avisarCascaAberto(1);
    janelaAnimar(de, telaCheia());
    return;
  }
  PlrRect de = miniDestino();
  miniGuia = 0;
  mini = 0; aberto = 1; saindo = 0; entrada = 0.0f;
  visivel = 1; soBarra = 0; ultimoInput = SDL_GetTicks();
  avisarCascaAberto(1);
  if (comVideo && !playerAnimReduzida()) janelaAnimar(de, telaCheia());
  else aplicarAspecto();   // devolve o destino de tela cheia ao plano
}

void player_fechar_mini(void) {
  if (!mini) return;
  mini = 0; miniGuia = 0; janAtiva = 0;
  // comVideo pode ja ser 0 (zap em transito: a fonte nova nao chegou) e o
  // stream velho continuaria no ar — parar e seguro mesmo sem pipeline ativo.
  video_parar();
  proxyts_timeshift_encerrar();
  player_encerrar();
}

// O PiP por cima de qualquer tela: o furo abre a superficie para o plano de
// video, o anel vira moldura e a etiqueta do canal desenha DENTRO do furo —
// o alpha do blend se soma ali, entao a faixa escurece sobre a imagem sem a
// tampar (mesma propriedade que o veu dos controles usa). O destino e
// reenviado so quando muda: cada chamada ao plano e uma mensagem ao ACB, e a
// proporcao real do quadro pode chegar segundos depois da miniatura abrir.
#ifdef NV_TOUCH_UI
static int (*miniToqueGuarda)(void);
void player_mini_toque_guarda(int (*pode)(void)) { miniToqueGuarda = pode; }
static int miniToquePode(void) {
  return mini && !miniGuia && telefoneui_ativo() && miniToqueGuarda && miniToqueGuarda();
}
static void miniToqueRestaurar(int a, int b) {
  (void)a; (void)b;
  if (miniToquePode()) player_restaurar();
}
static void miniToqueFechar(int a, int b) {
  (void)a; (void)b;
  if (miniToquePode()) player_fechar_mini();
}
#endif
void player_mini_desenhar(Uint32 agora) {
  static float lx = -1.0f, ly, lw, lh;
  PlrRect r; GfxRect f;
  float fr, fg, fb;
  (void)agora;
  if (!mini) { lx = -1.0f; return; }
  r = miniDestino();
  if (janAtiva) { lx = r.x; ly = r.y; lw = r.w; lh = r.h; }
  if (r.x != lx || r.y != ly || r.w != lw || r.h != lh) {
    janelaMandar(r);
    lx = r.x; ly = r.y; lw = r.w; lh = r.h;
  }
  // No guia quem desenha e o guia (furo no preview, selo, bordas).
  if (miniGuia) return;
#ifdef NV_TOUCH_UI
  // A foreground sheet owns its pixels as well as its touch targets. Keep
  // the native window current across rotation, without painting over it.
  if (telefoneui_ativo() && !miniToquePode()) return;
#endif
  f = (GfxRect){ r.x, r.y, r.w, r.h };
  (void)fr; (void)fg; (void)fb;
  // Encolhendo: so o furo anda; a ilha acende em volta no fim do caminho.
  float ia = janAtiva ? anim_clamp((janT - 0.6f) / 0.4f, 0.0f, 1.0f) : 1.0f;
  GfxRect fv = janAtiva ? (GfxRect){ janAgora.x, janAgora.y, janAgora.w, janAgora.h } : f;
  // A ILHA em volta (sem o anel de acento de 4 px), o furo com raio 22.
  // O furo sai em px reais, os do plano; o resto, no Tamanho da interface.
  { float k = telaMenorK(), escAnt = telaMenorLigar();
    f = (GfxRect){ f.x / k, f.y / k, f.w / k, f.h / k };
    GfxRect il = { telefoneui_ativo() ? PLR_PIP_X / k - 10 : f.x - 10.0f,
                   telefoneui_ativo() ? PLR_PIP_Y / k - 10 : f.y - 10.0f, 500.0f, PLR_PIP_ILHA_H };
    char rot[160];
    EpgProg ag;
    float x = il.x + 20.0f, yc = f.y + f.h + 14.0f + 14.0f;
    plrui_material(il, 30.0f, 0, ia);
    { float esc = gfx_escala();
      if (k < 1.0f) gfx_escala_sair(1.0f);
      gfx_furo_raio(fv, 22.0f * k / fv.h);
      gfx_escala_sair(esc); }
    if (ia <= 0.0f) { gfx_escala_sair(escAnt); return; }
    // AO VIVO em vermelho (estado da transmissao) e "Canal · programa".
    { const char *av = i18n("AO VIVO");
      TxtLinha l = txt_linha(TXT_MINI, av, 255, 255, 255, 255);
      float tw = txt_tracking(TXT_MINI, av, 255, 255, 255, -1.0f, 0.0f, 1.0f, 1.3f);   // medido COM o tracking
      float w = 12.0f + 8.0f + 8.0f + tw + 12.0f;
      gfx_cor((GfxRect){ x, yc - 14.0f, w, 28.0f }, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_E5484D), ia);
      gfx_cor((GfxRect){ x + 12.0f, yc - 4.0f, 8.0f, 8.0f }, 0.5f, 1, 1, 1, ia);
      txt_tracking(TXT_MINI, av, 255, 255, 255, x + 28.0f, yc - (float)l.h * 0.5f, ia, 1.3f);
      x += w + 12.0f; }
    snprintf(rot, sizeof rot, "%s", itemCanal.titulo[0] ? itemCanal.titulo : i18n("Canal"));
    if (pAgora(epgIdx, time(NULL), &ag)) {
      size_t u = strlen(rot);
      snprintf(rot + u, sizeof rot - u, " \xc2\xb7 %s", ag.titulo);
    }
    plrui_limpar_sep(rot);
    { TxtLinha nm = txt_linha_corta(TXT_G18M, rot, 243, 242, 239, 255, il.x + il.w - 20.0f - x);
      txt_desenhar_alpha(nm, x, yc - (float)nm.h * 0.5f, ia); }
#ifdef NV_TOUCH_UI
    if (telefoneui_ativo()) {
      if (miniToquePode()) {
        GfxRect fechar = { il.x + il.w - 72, il.y + 16, 56, 56 };
        ponteiro_alvo(il.x, il.y, il.w, il.h, NULL, miniToqueRestaurar, 0, 0);
        plrui_botao_repouso_video(fechar, 1);
        gfx_icone((GfxRect){fechar.x + 16, fechar.y + 16, 24, 24}, "aj_x", 1, 1, 1, 1);
        ponteiro_alvo(fechar.x, fechar.y, fechar.w, fechar.h, NULL, miniToqueFechar, 0, 0);
        TxtLinha l = txt_linha_corta(TXT_G18M, i18n("Tela cheia"), 243, 242, 239, 255, il.w - 40);
        txt_desenhar_alpha(l, il.x + 20, il.y + il.h - 24 - l.h, .65f);
      }
    } else
#endif
    { const char *k[2] = {
#ifdef NV_ANDROID
        "CH+",
#else
        "Azul",
#endif
        "Voltar" }, *rt[2] = { "Tela cheia", "Fechar" };
      plrui_dicas_video(k, rt, 2, il.x + 20.0f, yc + 14.0f + 8.0f + 15.0f, 0, ia); }
    gfx_escala_sair(escAnt); }
}

// O ultimo botao da fileira: "Episodios" numa serie, "Relacionados" num filme
// que tenha o que mostrar. Num filme sem relacionado nenhum ele some, em vez de
// ficar la sem fazer nada.
static int temUltimoBotao(void) {
  return epE > 0 || extras_n_relacionados() > 0;
}

// Sources captures this token, never a mutable catalogue/list index.
unsigned player_recarregar_contexto(void) {
  return aberto && !saindo && !mini && !retido && !ehCanal() &&
      !trocaEpisodio && !pedRecarregar && !player_carregando() && !erroFonte &&
      fontePrincipal() && !video_falhou() && !video_reconectando()
      ? fonteAcaoGeracao : 0;
}
int player_recarregar_fonte(unsigned contexto) {
  Uint32 agora = SDL_GetTicks();
  if (!contexto || contexto != player_recarregar_contexto() ||
      (recarregarPedidoMarcado && agora - recarregarPedidoEm < 400u)) return 0;
  pedRecarregar = recarregarPedidoMarcado = 1;
  recarregarPedidoEm = agora;
  posplay_troca_manual();
  return 1;
}

// NESTE EPISODIO: painel da ilha com o elenco convidado (TMDB), sem sincronia.
static int nesteAberto, nesteT, nesteE;
static char nesteImdb[24];
static void corpoNeste(GfxRect r, float a, void *u) {
  NesteElenco el;
  float x = r.x + 36.0f, w = r.w - 72.0f, y = r.y + 18.0f;
  NesteEstado st = neste_estado(nesteImdb, nesteT, nesteE, &el);
  (void)u;
  if (st != NESTE_PRONTO || el.n <= 0) {
    const char *msg = st == NESTE_ERRO ? "Não foi possível carregar. Tente de novo mais tarde."
                    : (st == NESTE_CARREGANDO || st == NESTE_NADA) ? "Carregando…"
                    : "Sem elenco convidado listado.";
    txt_bloco_corta(TXT_ILHA_TEXTO, i18n(msg), 158, 157, 155, x, y + 8.0f, w, 30.0f, a, 2);
    return;
  }
  for (int i = 0; i < el.n; i++) {
    float y0 = y;
    float lh = txt_bloco_corta(TXT_ILHA_PERGUNTA, el.p[i].nome, 243, 242, 239, x, y0, w * 0.5f - 12.0f, 30.0f, a, 1);
    txt_bloco_corta(TXT_ILHA_TEXTO, el.p[i].personagem, 158, 157, 155, x + w * 0.5f, y0 + 3.0f, w * 0.5f, 30.0f, a, 1);
    y += (lh > 0.0f ? lh : 30.0f) + 4.0f;
  }
}

// O QUE EU PERDI? (pesquisa 4.3): cartao da ilha com o resumo ate o minuto
// atual, feito pelo Gemini a partir da legenda ativa (perdi.h). So o texto que
// JA passou sai do aparelho; a chave e a do usuario (Ajustes).
static int osdNovo(void);
static void mtvAbriu(void);
static int perdiAberto, perdiModo, perdiT, perdiE;
static int cenasAberto, pedCenasExec;
static void alternarTocando(void);
static unsigned perdiId;
// IDENTIDADE POR VALOR, nao por ponteiro: item() devolve &itemFixo, o mesmo
// endereco para todo titulo. A geracao `perdiSessao` muda a cada
// perdiResetarSessao (abrir, trocar fonte/episodio, voltar a esperar, fechar).
static unsigned perdiSessao = 1, perdiCartaoSessao, perdiHistSessao;
static char perdiImdb[sizeof(((CatItem *)0)->imdb)], perdiHistImdb[sizeof(((CatItem *)0)->imdb)];
static char perdiAte[32], perdiTexto[PERDI_RESUMO_MAX];
// LEGENDA EMBUTIDA (Android/Media3 SRT/VTT, AVPlay, .tpk): o player nativo so
// entrega a fala em vigor e legenda_documento_ativo() fica vazio. Cada quadro
// anota a fala nativa no historico (perdi.h) com o MESMO relogio do perdiAbrir;
// o historico vale para a sessao, o titulo, o episodio e a faixa em que foi
// colhido.
static PerdiHist perdiHist;
static int perdiHistT, perdiHistE, perdiHistFaixa = -2;
// SEM SPOILER NO SEEK: logo depois de um salto (ou enquanto o video nao esta
// pronto, a fonte nao chegou ou a pessoa arrasta a barra) a fala nativa ainda
// pode ser a de ANTES do salto; anotada com o instante novo, uma fala do
// minuto 50 entraria como se fosse do minuto 10. A colheita para ate o relogio
// assentar PERDI_ASSENTA_MS.
#define PERDI_ASSENTA_MS 1500u
static Uint32 perdiAssentaAte;
static double perdiUltPos = -1.0;
static const char *perdiImdbAtual(void) {
  const CatItem *c = item();
  return c ? c->imdb : "";
}
static void perdiColher(void) {
  char fala[sizeof perdiHist.ultimo];
  const char *imdb;
  int faixa;
  double pos;
  Uint32 agora;
  if (!aberto || saindo || ehCanal() || !ajustes_perdi()) {
    if (perdiHist.cap) perdi_hist_zerar(&perdiHist);
    perdiHistFaixa = -2;
    return;
  }
  imdb = perdiImdbAtual();
  faixa = video_legenda_atual();
  if (perdiHistSessao != perdiSessao || strcmp(imdb, perdiHistImdb) ||
      epT != perdiHistT || epE != perdiHistE || faixa != perdiHistFaixa) {
    perdi_hist_zerar(&perdiHist);
    perdiHistSessao = perdiSessao;
    snprintf(perdiHistImdb, sizeof perdiHistImdb, "%s", imdb);
    perdiHistT = epT; perdiHistE = epE; perdiHistFaixa = faixa;
    perdiUltPos = -1.0;
  }
  agora = SDL_GetTicks();
  if (!comVideo || esperandoFonte || !video_pronto() || scrubbing) {
    perdiAssentaAte = agora + PERDI_ASSENTA_MS;
    perdiHist.ultimo[0] = 0;
    perdiUltPos = -1.0;
    return;
  }
  pos = legsync_posicao(posLegenda());
  // Salto: para tras mais de 1 s, ou para frente mais do que um quadro lento.
  if (perdiUltPos >= 0.0 && (pos < perdiUltPos - 1.0 || pos > perdiUltPos + 5.0)) {
    perdiAssentaAte = agora + PERDI_ASSENTA_MS;
    perdiHist.ultimo[0] = 0;
  }
  perdiUltPos = pos;
  if ((Sint32)(perdiAssentaAte - agora) > 0) return;
  if (!player_texto_legenda_nativa(fala, sizeof fala)) fala[0] = 0;
  perdi_hist_anotar(&perdiHist, pos, fala);
}
static const char *perdiMensagem(int *pronto) {
  PerdiResultado res = PERDI_ERRO;
  *pronto = 0;
  if (perdiModo == PERDI_MODO_SEM_LEGENDA) return i18n("Ative uma legenda de texto para usar O que eu perdi?");
  if (perdiModo == PERDI_MODO_POUCO) return i18n("Ainda há pouca fala para resumir.");
  // Embutida ligada, sem documento: dizer o que de fato acontece, nunca o
  // "ative uma legenda" (a pessoa ja ativou).
  if (perdiModo == PERDI_MODO_EMBUTIDA_SEM_TEXTO)
    return i18n("Esta legenda embutida ainda não entregou falas ao app. Se for de imagem (PGS), escolha uma legenda de texto.");
  if (perdiModo == PERDI_MODO_EMBUTIDA_POUCO)
    return i18n("Com legenda embutida, o resumo usa só as falas exibidas desde que você começou a assistir. Ainda há pouca fala.");
  switch (perdifio_estado(perdiId, &res, perdiTexto, sizeof perdiTexto)) {
    case PERDIFIO_CARREGANDO: return i18n("Resumindo até aqui…");
    case PERDIFIO_NADA: return i18n("Não foi possível resumir agora.");
    default: break;
  }
  switch (res) {
    case PERDI_OK: *pronto = 1; return perdiTexto;
    case PERDI_CHAVE: return i18n("O Gemini recusou a chave. Confira a Chave do Gemini em Ajustes.");
    case PERDI_TEMPORARIO: return i18n("Tente novamente mais tarde");
    case PERDI_NAO_ENCONTRADO:
      snprintf(perdiTexto, sizeof perdiTexto, "%s · %s", PERDI_MODELO, i18n("Indisponível"));
      return perdiTexto;
    case PERDI_PROJETO: case PERDI_FATURAMENTO:
    case PERDI_ACESSO: case PERDI_API_RESTRITA: case PERDI_REFERRER: case PERDI_IP:
    case PERDI_ANDROID: case PERDI_IOS: case PERDI_API_DESATIVADA: {
      const char *aviso = i18n("O Google negou acesso ao Gemini. Confira as restrições da chave, se a API está ativa e as permissões/cobrança do projeto.");
      if (res == PERDI_ACESSO) return aviso;
      snprintf(perdiTexto, sizeof perdiTexto, "%s\n%s", aviso, perdi_motivo(res));
      return perdiTexto;
    }
    case PERDI_COTA: return i18n("A cota da sua chave do Gemini acabou por agora. Tente mais tarde.");
    case PERDI_BLOQUEADO: return i18n("O Gemini não quis resumir este trecho.");
    case PERDI_REDE: return i18n("Sem resposta do Gemini. Confira a internet.");
    default: return i18n("Não foi possível resumir agora.");
  }
}
#define PERDI_UI_W 820.0f
#define PERDI_UI_LINHA 32.0f
static float perdiAltura(void) {
  int pronto;
  const char *m = perdiMensagem(&pronto);
  float h = txt_bloco_bruto(TXT_ILHA_TEXTO, m, 0, 0, 0, 0, 0, PERDI_UI_W - 72.0f, PERDI_UI_LINHA, 0.0f, 9);
  return 18.0f + h + (pronto ? 14.0f + 26.0f : 0.0f) + 12.0f + 28.0f + 28.0f;
}
static void corpoPerdi(GfxRect r, float a, void *u) {
  int pronto;
  const char *m = perdiMensagem(&pronto);
  float x = r.x + 36.0f, w = r.w - 72.0f, y = r.y + 18.0f;
  (void)u;
  if (pronto) y += txt_bloco_bruto(TXT_ILHA_TEXTO, m, 243, 242, 239, x, y, w, PERDI_UI_LINHA, a, 9);
  else y += txt_bloco_bruto(TXT_ILHA_TEXTO, m, 158, 157, 155, x, y, w, PERDI_UI_LINHA, a, 9);
  if (pronto) {
    txt_bloco_corta(TXT_G18M, i18n("Feito pelo Gemini com a legenda até este ponto. Pode conter erros."),
                    170, 172, 180, x, y + 14.0f, w, 26.0f, a * 0.85f, 1);
    y += 14.0f + 26.0f;
  }
  { float yr = y + 12.0f;
    if (!tocando) {
      TxtLinha ls = txt_linha_corta(TXT_G18M, i18n("Vídeo mantido pausado"), 212, 216, 224, 255, w - 160.0f);
      gfx_icone((GfxRect){ x, yr + (28.0f - 14.0f) * 0.5f, 14.0f, 14.0f }, "pl_pause-f", 0.82f, 0.84f, 0.88f, a * 0.90f);
      txt_desenhar_alpha(ls, x + 22.0f, yr + (28.0f - (float)ls.h) * 0.5f, a * 0.90f);
    }
    { const char *dk[1] = { "Voltar" }, *dr[1] = { "Fechar" };
      plrui_dicas_video(dk, dr, 1, x + w, yr + 14.0f, 1, a * 0.95f); } }
}
static void perdiFechar(void) {
  if (!perdiAberto) return;
  perdiAberto = 0;
  perdifio_cancelar();
}
static void perdiResetarSessao(void) {
  perdiFechar();
  cenasAberto = 0;
  pedCenasExec = 0;
  perdifio_cancelar();
  perdi_hist_zerar(&perdiHist);
  perdiHistFaixa = -2; perdiHistImdb[0] = 0;
  perdiUltPos = -1.0; perdiAssentaAte = 0;
  if (!++perdiSessao) perdiSessao = 1;
}
static void perdiAbrir(void) {
  static const LegendaDocumentoInfo info = {0};
  const CatItem *c = item();
  LegendaDocumento *doc = legenda_documento_ativo(legenda_geracao(), &info);
  // O MESMO relogio do desenho da legenda: o que esta na tela e o limite.
  double pos = legsync_posicao(posLegenda());
  int atraso = legsync_offset_ms(legEstilo.atrasoMs), n = 0, falasDoc = -1, falasHist = 0;
  const LegendaCue *v = doc ? legenda_documento_dados(doc, &n) : NULL;
  char *trecho = NULL, *corpo = NULL, ep[32] = "";
  long s = posSeg > 0 ? (long)posSeg : 0;
  nesteAberto = 0;
  cenasAberto = 0;
  pausarPeloApp();
  if (v && n > 0) {
    falasDoc = 0;
    trecho = perdi_trecho(v, n, pos, atraso, PERDI_TRECHO_MAX, &falasDoc);
  } else {
    // Sem documento: a embutida que o player nativo desenha (Android/Media3).
    // O historico ja esta no relogio da tela (o atraso foi aplicado antes de
    // a fala chegar), entao atraso 0.
    perdiColher();
    if (perdiHist.n > 0) trecho = perdi_trecho(perdiHist.v, perdiHist.n, pos, 0, PERDI_TRECHO_MAX, &falasHist);
  }
  perdifio_cancelar();
  perdiAberto = 1; perdiId = 0; perdiTexto[0] = 0;
  mtvAbriu();
  perdiCartaoSessao = perdiSessao; perdiT = epT; perdiE = epE;
  snprintf(perdiImdb, sizeof perdiImdb, "%s", c ? c->imdb : "");
  snprintf(perdiAte, sizeof perdiAte, "%ld:%02ld:%02ld", s / 3600, (s / 60) % 60, s % 60);
  if (!ehCanal() && epT >= 0 && epE > 0) snprintf(ep, sizeof ep, "S%02dE%02d", epT, epE);
  perdiModo = perdi_modo(falasDoc, video_legenda_atual() >= 0, falasHist);
  printf("[perdi] modo %d: documento %d fala(s), embutida %d, historico %d/%d fala(s)\n",
         perdiModo, falasDoc, video_legenda_atual() >= 0, falasHist, perdiHist.n);
  fflush(stdout);
  if (trecho && (perdiModo == PERDI_MODO_PEDIR_DOC || perdiModo == PERDI_MODO_PEDIR_HIST)) {
    corpo = (osdNovo() ? perdi_pedido_momentos : perdi_pedido)(c ? c->titulo : "", ep, posSeg, idioma_bcp47(ajustes_idioma()), trecho);
#ifdef NV_PLAYER_DEBUG
    if (!getenv("NUVIO_TESTE_PERDI"))   // resumo de exemplo: nada sai do aparelho
#endif
    perdiId = perdifio_pedir(ajustes_perdi_chave(), corpo);
  }
  free(trecho);
  legenda_documento_liberar(doc);
}

static void osdnVeus(float a);
static void osdnTrilhoPausa(Uint32 agora, float a);
typedef struct { int id, habilitada; } PlrAcao;
// Na TV, OK na barra assume o papel do Play. Baixo sempre encontra Legendas,
// mesmo depois de mudar de lado ou fechar uma folha sobre outra ação.
static void transporteInicio(void) {
  osdnPressao = 0;
  barraFoco = osdRevela();
  botao = barraFoco ? PLR_CC : PLR_PLAY;
  skipFoco = 0;
}
static void transporteRevelar(void) {
  if (osdRevela()) botao = PLR_CC;
  barraFoco = skipFoco = 0;
}
static int transporteSerie(void) { return !ehCanal() && epT >= 0 && epE > 0; }
static int transportePodeTrocar(void) {
  return transporteSerie() && !trocaEpisodio && !pedRecarregar && !player_carregando() && !erroFonte && !saindo;
}
static int transporteAcoes(PlrAcao a[PLR_NBTNS]) {
  int n = 0, serie = transporteSerie(), revela = osdRevela();
  int pronto = transportePodeTrocar();
  if (revela) {
    a[n++] = (PlrAcao){PLR_OPTIONS, 1};
    a[n++] = (PlrAcao){PLR_FONTES, 1};
  } else {
    a[n++] = (PlrAcao){PLR_PLAY, 1};
    if (serie) a[n++] = (PlrAcao){PLR_PROXIMO, pronto && player_proximo_episodio() != NULL};
  }
  { int ant = 0, prox = 0;
    if (partesVizinhas(&ant, &prox)) {
      int livre = !saindo && !erroFonte && !player_carregando();
      if (ant) a[n++] = (PlrAcao){PLR_PARTE_ANT, livre};
      if (prox) a[n++] = (PlrAcao){PLR_PARTE_PROX, livre};
    } }
  if (revela) {
    if (temUltimoBotao()) a[n++] = (PlrAcao){PLR_EPISODIOS, 1};
    a[n++] = (PlrAcao){PLR_CC, 1};
    a[n++] = (PlrAcao){PLR_AUDIO, 1};
    if (serie) a[n++] = (PlrAcao){PLR_PROXIMO, pronto && player_proximo_episodio() != NULL};
    // A ordem é a da tela. Espelhar também a navegação mantém o trio na borda.
    if (ajustes_player_botoes_esquerda()) {
      for (int i = 0; i < n / 2; i++) {
        PlrAcao tmp = a[i]; a[i] = a[n - 1 - i]; a[n - 1 - i] = tmp;
      }
    }
  } else {
    a[n++] = (PlrAcao){PLR_CC, 1};
    a[n++] = (PlrAcao){PLR_FONTES, 1};
    if (temUltimoBotao()) a[n++] = (PlrAcao){PLR_EPISODIOS, 1};
    a[n++] = (PlrAcao){PLR_OPTIONS, 1};
  }
  return n;
}
// No fim da temporada, o botão continua indicando o motivo sem aceitar OK.
static int transporteFocavel(PlrAcao a) {
  return a.habilitada || (a.id == PLR_PROXIMO && osdRevela() && transportePodeTrocar());
}
static int transporteDisponivel(int id, int foco) {
  PlrAcao a[PLR_NBTNS]; int n = transporteAcoes(a);
  for (int i = 0; i < n; i++) if (a[i].id == id) return foco ? transporteFocavel(a[i]) : a[i].habilitada;
  return 0;
}
static int transporteHabilitado(int id) { return transporteDisponivel(id, 0); }
static void transporteMover(int direcao) {
  if (direcao != -1 && direcao != 1) return;
  PlrAcao a[PLR_NBTNS]; int n = transporteAcoes(a), atual = -1;
  for (int i = 0; i < n; i++) if (a[i].id == botao) atual = i;
  if (atual < 0) { botao = osdRevela() ? PLR_CC : PLR_PLAY; return; }
  for (int i = atual + direcao; i >= 0 && i < n; i += direcao)
    if (transporteFocavel(a[i])) { botao = a[i].id; return; }
}
static int transporteToque(void) { return telefoneui_ativo() && !ehCanal(); }
static int transporteDuasLinhas(void) {
  if (!transporteToque()) return 0;
  PlrAcao a[PLR_NBTNS]; int n = transporteAcoes(a);
  return NV_LAYOUT_REAL_H > NV_LAYOUT_REAL_W ||
      (NV_VTELA_W - PLR_MARGEM * 2.0f) * gfx_escala_ui() < n * PLR_TOQUE_CELULA;
}
static int transportePrimeiraLinha(void) { return transporteSerie() ? 4 : 2; }
static float transporteCelulaH(void) { return PLR_TOQUE_CELULA / gfx_escala_ui(); }
static float transporteBarraY(void) {
  if (!transporteToque()) return PLR_BARRA_Y;
  int linhas = transporteDuasLinhas() ? 2 : 1;
  return NV_VTELA_H - (64.0f + PLR_TOQUE_CELULA * linhas + 12.0f * (linhas - 1)) / gfx_escala_ui() - PLR_GAP_ROW;
}
static int transporteCompacto(void) {
  return transporteToque() || (!ehCanal() && NV_VTELA_W - PLR_MARGEM * 2.0f < 1280.0f);
}
static int transporteMoverLinha(int direcao) {
  if (!transporteDuasLinhas()) return 0;
  PlrAcao a[PLR_NBTNS]; int n = transporteAcoes(a), p = transportePrimeiraLinha(), atual = -1;
  for (int i = 0; i < n; i++) if (a[i].id == botao) atual = i;
  if (atual < 0 || (direcao < 0 && atual < p) || (direcao > 0 && atual >= p)) return 0;
  int inicio = direcao > 0 ? p : 0, quantidade = direcao > 0 ? n - p : p;
  float coluna = atual < p ? (atual + 0.5f) / p : (atual - p + 0.5f) / (n - p);
  int melhor = -1; float distancia = 2.0f;
  for (int i = 0; i < quantidade; i++) if (a[inicio + i].habilitada) {
    float d = fabsf((i + 0.5f) / quantidade - coluna);
    if (d < distancia) { distancia = d; melhor = inicio + i; }
  }
  if (melhor < 0) return 0;
  botao = a[melhor].id; return 1;
}

// A JANELA DO CARTAO DE PROXIMO EPISODIO.
//
// O marcador de creditos vem de fora (intro.c, dados de terceiro) e as vezes
// esta simplesmente errado: o relato foi "teve alguns que apareceram bem
// antes". Um marcador que dispara com meia hora de episodio pela frente nao e
// credito, e obedece-lo cegamente tira o dono do episodio que ele esta vendo.
//
// SANIDADE PROPORCIONAL COM TETO, e nao so uma fracao.
//
// A primeira versao desta guarda aceitava o marcador com ate 20% do episodio
// pela frente, e 20% de 50 min sao DEZ MINUTOS — o relato depois dela continuou
// sendo "ainda aparece antes do final", e com razao: dez minutos antes do fim
// nao e credito por nenhuma medida. A fracao sozinha erra no episodio longo.
//
// R8: a regra anterior (10%, teto 300 s, piso 120 s) recusou num log de webOS
// um marcador valido: "comecam em 1346s de 1500s, sobram 154s, janela 150s" —
// 10% de um episodio de 25 min sao 150 s, e creditos de 2m34 sao normais. O
// erro que a guarda quer barrar (#34) e marcador MINUTOS fora do lugar, entao
// agora aceita-se o que sobra ate 8% da duracao ou 5 min, o que for MAIOR,
// com teto de 10 min:
//     25 min -> 300 s     50 min -> 300 s     3 h -> 600 s
//
// 2.0.3 (dono: "o cartao apareceu no meio do episodio"): a janela passou a
// ser a mesma do botao de pular creditos, intro_creditos_janela — 15% com piso
// de 2 min e teto de 5 min. 25 min -> 225 s (o caso do R8, 154 s, continua
// aceito), 22 min -> 198 s (antes 300 s = 23% do episodio), 45 min+ -> 300 s.
// O teto de 10 min para episodio longo saiu: dez minutos antes do fim e o #34.
static double credJanelaDe(double durSeg) { return intro_creditos_janela(durSeg); }
static double credJanela(void) { return credJanelaDe(duracaoSeg); }

// A REGRA SOZINHA, sem o estado do player e sem log: e o que o teste consegue
// chamar. player_janela_proximo(0) abaixo e ela mais a leitura das duas fontes de
// marcador e as duas linhas de diagnostico.
int player_regra_proximo(double posSeg, double durSeg, double cred) {
  if (durSeg <= 1.0) return 0;
  if (cred > 1.0 && durSeg - cred <= credJanelaDe(durSeg))
    return posSeg >= cred;   // marcador aceito: ele manda, e so ele
  // SEM MARCADOR: TEMPO FIXO antes do fim, nunca porcentagem (2.0.3, dono).
  // Era "os 2 min finais"; agora sao os creditos tipicos (intro_fim_estimado:
  // 50 s, 15 s em episodio < 10 min). Log da TCL na 2.0.0: "2 min finais: pos
  // 0s de 30s" — abaixo de 2 min de duracao nao ha "fim" para estimar.
  { double fimEst = intro_fim_estimado(durSeg);
    if (fimEst <= 0.0) return 0;
    return durSeg - posSeg <= fimEst; }
}

// A DURACAO INFORMADA NAO E A DO EPISODIO. Log de webOS na 2.0.0: uma fonte MP4
// informou "duration":536033 num episodio cujo marcador de creditos fica em
// 1335 s. Com 536 s a estimativa sobe o cartao aos 416 s — o meio do episodio.
// O catalogo traz a minutagem do episodio ("38 min"); quando o pipeline diz
// MENOS DE UM TERCO dela, o numero dele nao descreve este episodio. Um terco e
// largo de proposito: minutagem de catalogo e arredondada, as vezes a media da
// serie, e episodio duplo existe.
#define PLR_CAT_MIN_S 900.0
// A regra de um terco so vale com 15 min de titulo, e durFonteAtualizar so para o
// aviso do debrid acima de 12 min e no automatico: num curta, ou escolhido a mao,
// ele tocado ate o fim dava o titulo por visto. Ate o tamanho do aviso basta nao
// chegar a METADE do titulo.
int player_duracao_suspeita(double durSeg, double catSeg) {
  if (durSeg > 1.0 && durSeg <= PLR_AVISO_MAX_S && isfinite(catSeg) && durSeg * 2.0 < catSeg) return 1;
  return catSeg >= PLR_CAT_MIN_S && durSeg > 1.0 && durSeg * 3.0 < catSeg;
}

// 10% de folga (+3 s de amostragem) para buffer e o pulo manual de um recap.
int player_regra_visto(double base, double tocado, double pos, int fim, int *chegou) {
  *chegou = tocado + 3.0 >= 0.9 * (pos - base);
  return fim && *chegou && base + tocado >= 120.0;
}

// Ver a nota longa em player.h. Aqui so a conta: a mesma regra do cartao, mais
// a folga de 60 s que player_encerrar ja aplicava — ela cobre quem sai por
// cima do fim num titulo sem marcador e com duracao curta demais para os 120 s
// valerem alguma coisa.
int player_regra_concluiu(double posSeg, double durSeg, double cred) {
  if (durSeg <= 1.0) return 0;
  // MARCADOR MUITO DEPOIS DO "FIM": a duracao e que esta errada (536 s contra
  // creditos em 1335 s). Sem isto os 60 s de folga abaixo davam o episodio por
  // visto aos 476 s.
  if (cred > 1.0 && cred - durSeg > credJanelaDe(durSeg)) return posSeg >= cred;
  // A folga nunca vale antes da metade: com 30 s informados ela concluia o
  // titulo no segundo zero.
  if (posSeg >= durSeg - 60.0 && posSeg >= durSeg * 0.5) return 1;
  return player_regra_proximo(posSeg, durSeg, cred);
}

// Minutagem do TITULO corrente no catalogo, em segundos (0 = nao ha). Lida na
// hora: a lista de episodios pode chegar depois da abertura (#151).
//
// FILME NAO TEM LISTA: a minutagem vem do meta do proprio titulo ("2023 ·
// 1 h 46 min"), o mesmo texto que duracaoFonteEsperada le. Ate a 2.0.4 este
// zero fazia a duracao suspeita — a guarda que impede uma duracao falsa de
// dar o titulo por assistido — valer SO para episodio com minutagem na lista;
// filme NENHUM tinha guarda. Foi por ai que o PRONTO atrasado do trailer do
// IMDb virou a duracao do filme no #205.
static double duracaoCatalogo(void) {
  if (epE <= 0) {
    const CatItem *c = cat_item(idxAtual());
    return c && !strcmp(c->tipo, "movie") ? (double)duracaoDeMeta(c->meta) : 0.0;
  }
  for (int ix = idxAtual(), i = 0; i < cat_n_episodios(ix); i++) {
    const CatEp *ep = cat_episodio(ix, i);
    if (ep && ep->temporada == epT && ep->episodio == epE) return duracaoTexto(ep->duracao);
  }
  return 0.0;
}

// Esta duracao pode ser gravada como a do titulo? Sem minutagem no catalogo, um
// video do tamanho do aviso se compara com a do progresso ja salvo DESTE titulo,
// que e o que o aviso apagaria. So nesse tamanho: o salvo tambem pode estar errado.
static int duracaoNaoEDoTitulo(void) {
  double cat = duracaoCatalogo();
  const CatItem *c;
  if (cat > 0.0) return player_duracao_suspeita((double)duracaoSeg, cat);
  if (duracaoSeg <= 1.0f || duracaoSeg > PLR_AVISO_MAX_S || ehCanal() || !(c = item()) || !c->imdb[0]) return 0;
  { char chave[48]; ProgRegistro r;
    int serie = !strcmp(c->tipo, "series");
    prog_chave(chave, sizeof chave, c->imdb, serie ? epT : 0, serie ? epE : 0);
    return prog_por_chave(chave, &r) && player_duracao_suspeita((double)duracaoSeg, r.durSeg); }
}

// O proprio aviso, sem os trechos de parte: nem o ponto do arquivo vale nele.
static int avisoNoAr(void) {
  return duracaoSeg <= PLR_AVISO_MAX_S && !partesAtiva() && duracaoNaoEDoTitulo();
}

// TMDB ja enriquece CatEp.duracao. Sem o episodio, so dois vizinhos da mesma
// temporada que concordem (20%) dao escala confiavel; nunca a reserva do player.
static double duracaoFonteEsperada(void) {
  const CatItem *c = cat_item(idxAtual());
  double antes = 0, depois = 0;
  if (!c || ehCanal()) return 0;
  if (!strcmp(c->tipo, "movie")) return duracaoDeMeta(c->meta);
  if (epT < 0 || epE <= 0) return 0;
  for (int ix = idxAtual(), i = 0; i < cat_n_episodios(ix); i++) {
    const CatEp *ep = cat_episodio(ix, i);
    double d;
    if (!ep || ep->temporada != epT) continue;
    d = duracaoDeMeta(ep->duracao);
    if (ep->episodio == epE && d > 0) return d;
    if (ep->episodio == epE - 1) antes = d;
    if (ep->episodio == epE + 1) depois = d;
  }
  return antes > 0 && depois > 0 && fmax(antes, depois) <= fmin(antes, depois) * 1.2
           ? (antes + depois) / 2 : 0;
}

void player_confirmar_partes(void) {
  // Confirmed parts are intentionally short; discard pending or queued rejection.
  durFonteSkipEm = 0; durFonteManter = 0; pedProximaFonte = 0;
  if (durFonteAcaoAte && durFonteAcaoAte == toastAte) toastAte = 0;
  durFonteAcaoAte = 0;
}
const char *player_fonte_url(void) { return ultimaFonteUrl; }
int player_parece_parte(void) { return durFonteCurta && !ehCanal(); }
int player_fonte_fora_cache(void) { return durFonteForaCache; }
int player_aviso_duracao_ativo(void) {
  return durFonteAcaoAte && (int)(SDL_GetTicks() - durFonteAcaoAte) < 0;
}
int player_pediu_proxima_fonte(void) {
  int p = pedProximaFonte; pedProximaFonte = 0; return p;
}
// O titulo do aviso de duracao: o filme, ou a serie inteira (todas as partes
// de um filme cortado em episodios, e os episodios seguintes).
static const char *durFonteTitulo(void) {
  const CatItem *c = item();
  return c ? (c->imdb[0] ? c->imdb : c->titulo) : "";
}
static void durFonteTentar(int a, int b) {
  (void)a; (void)b;
  if (!aberto || saindo || !durFonteAcaoAte || durFonteAcaoAte != toastAte ||
      SDL_GetTicks() >= durFonteAcaoAte) return;
  if (durFonteManter) {
    // MANTER: o pulo do automatico nao acontece, e este titulo nao pula mais.
    durFonteSkipEm = 0; durFonteManter = 0; durFonteAcaoAte = 0;
    duracaook_guardar(sessao_usuario(), perfis_ativo(), durFonteTitulo());
    printf("[fonte] duration: kept this source (OK); this title no longer skips sources of another length\n");
    fflush(stdout);
    player_toast_ex(i18n("Fonte mantida neste título"), 3000, "aj_check", PLR_TOM_FEITO);
    return;
  }
  pedProximaFonte = 1; durFonteAcaoAte = toastAte = 0;
}
// Por quadro: a contagem do pulo do automatico venceu.
static void durFonteContagem(Uint32 agora) {
  if (!durFonteSkipEm || (int)(agora - durFonteSkipEm) < 0) return;
  durFonteSkipEm = 0; durFonteManter = 0;
  if (durFonteAcaoAte == toastAte) toastAte = 0;
  durFonteAcaoAte = 0;
  if (!aberto || saindo) return;
  pedProximaFonte = 2;
  printf("[fonte] duracao: pulando para a proxima uma vez no inicio\n");
  fflush(stdout);
}
static void durFonteMostrar(void) {
  player_toast_ex(durFonteAviso, 12000, "aj_triangle-alert", PLR_TOM_LIMITE);
  durFonteAcaoAte = toastAte = SDL_GetTicks() + 12000;
}
void player_duracao_sem_alternativa(void) {
  if (!aberto || saindo || !durFonteAvisada || !durFonteAviso[0]) return;
  printf("[fonte] duration: no other source to try; the notice stays\n");
  fflush(stdout);
  durFonteMostrar();
}
static void durFonteAtualizar(double real, Uint32 agora) {
  double esperada;
  char r[32], e[32];
  int rm, em;
  if (durFonteAvisada || ehCanal() || !isfinite(real) || real <= 1) return;
  // Uma parte de um filme em partes e curta de proposito, e um arquivo aberto
  // pela lista "Arquivos desta fonte" (um especial, um OVA) foi escolha da
  // pessoa: nem aviso nem pulo (partes.h).
  if (partesAtiva()) return;
  { char alvoA[64]; alvoStream(alvoA, sizeof alvoA);
    if (partes_arquivo_de(alvoA, NULL)) return; }
  { unsigned ver = cat_versao_episodios(), rev = cat_revisao();
    if (!durFonteEsperadaOk || durFonteEsperadaVer != ver || durFonteEsperadaRev != rev) {
      durFonteEsperadaOk = 1; durFonteEsperadaVer = ver; durFonteEsperadaRev = rev;
      durFonteEsperadaCache = duracaoFonteEsperada(); } }
  esperada = durFonteEsperadaCache;
  if (esperada <= 0 || fabs(real - esperada) <= 600 ||
      !(real > esperada * 2 || real < esperada * .5)) return;
  durFonteAvisada = 1;
  durFonteCurta = real < esperada * .5;
  if (duracaook_tem(sessao_usuario(), perfis_ativo(), durFonteTitulo())) {
    printf("[fonte] duracao incompatível: real=%.0fs esperada=%.0fs; kept: this title keeps sources of another length (OK earlier)\n",
           real, esperada);
    fflush(stdout);
    return;
  }
  // Only auto-play rejects short clips; manual choices retain the duration warning.
  if (tentativaN > 0 && real <= 120 && real < esperada * .5) {
    durFonteForaCache = 1;
    durFonteCurta = 0;
    durFonteSkipEm = durFonteAcaoAte = toastAte = 0;
    durFonteManter = 0;
    video_parar(); comVideo = 0;
    player_erro_fonte_motivo(i18n("Fora do cache"),
        i18n("O link levou a um vídeo de aviso: expirado ou fora de cache."));
    printf("[fonte] warning clip: real=%.0fs expected=%.0fs; stopped, not cached\n", real, esperada);
    fflush(stdout);
    return;
  }
  rm = (int)(real / 60); em = (int)(esperada / 60);
  if (rm < 60) snprintf(r, sizeof r, i18n("%d min"), rm);
  else snprintf(r, sizeof r, i18n("%dh %dmin"), rm / 60, rm % 60);
  if (em < 60) snprintf(e, sizeof e, i18n("%d min"), em);
  else snprintf(e, sizeof e, i18n("%dh %dmin"), em / 60, em % 60);
  snprintf(durFonteAviso, sizeof durFonteAviso, i18n("Esta fonte parece ser outra obra (%s vs %s)"), r, e);
  durFonteMostrar();
  printf("[fonte] duracao incompatível: real=%.0fs esperada=%.0fs automatico=%d\n",
         real, esperada, tentativaN > 0);
  if (tentativaN > 0 && !durFontePulou && agora - loadEm <= 10000u) {
    // O automatico ainda pula, mas so depois da contagem: o aviso mostra
    // "Manter esta fonte (OK)" ate la.
    durFontePulou = 1; durFonteManter = 1;
    durFonteSkipEm = agora + DUR_CONTAGEM_MS;
    durFonteAcaoAte = toastAte = agora + DUR_CONTAGEM_MS;
    printf("[fonte] duration: auto-play tries another source in %u s unless OK keeps this one\n", DUR_CONTAGEM_MS / 1000u);
  }
}

static void durDivAtualizar(double real) {
  double esperada = durFonteEsperadaCache > 0 ? durFonteEsperadaCache : duracaoCatalogo();
  int (*fnDiv)(double, double, double) = streamfitdur_divergente;
  double (*fnPct)(double, double) = streamfitdur_diff_pct;
  if (durDivAvaliada || durDivDialogo || ehCanal() || partesAtiva()) return;
  if (durFonteAcaoAte || durFonteForaCache || durFonteAvisada) return;
  if (!isfinite(real) || real <= 1.0 || esperada < 60.0) return;
  {
    char alvoA[64];
    alvoStream(alvoA, sizeof alvoA);
    if (partes_arquivo_de(alvoA, NULL)) return;
  }
  durDivAvaliada = 1;
  if (!fnDiv || !fnDiv(real, esperada, 10.0)) return;
  if (duracaook_tem(sessao_usuario(), perfis_ativo(), durFonteTitulo())) return;
  durDivReal = real;
  durDivEsp = esperada;
  durDivPct = fnPct ? fnPct(real, esperada) : ((real - esperada) / esperada) * 100.0;
  durDivDialogo = 1;
  inicioDialogo("dialogo_duracao");
  durDivBotao = 0;
  if (tocando) { video_pausar(1); tocando = 0; }
}

int player_duracao_divergente_aberta(void) {
  return durDivDialogo && aberto && !saindo && !ehCanal();
}

int player_duracao_divergente_info(double *realSeg, double *esperadaSeg, double *diffPct) {
  if (!player_duracao_divergente_aberta()) return 0;
  if (realSeg) *realSeg = durDivReal;
  if (esperadaSeg) *esperadaSeg = durDivEsp;
  if (diffPct) *diffPct = durDivPct;
  return 1;
}

void player_duracao_divergente_responder(int manter) {
  if (!durDivDialogo) return;
  durDivDialogo = 0;
  if (manter) {
    duracaook_guardar(sessao_usuario(), perfis_ativo(), durFonteTitulo());
    player_toast_ex(i18n("Fonte mantida neste título"), 3000, "aj_check", PLR_TOM_FEITO);
    if (aberto && !saindo && !tocando) { video_pausar(0); tocando = 1; }
  } else {
    pedProximaFonte = 1;
  }
}

// app.c ja parou o video (player_voltar_a_esperar) e guardou o ponto.
int player_outro_corte_perguntar(void) {
  if (!aberto || saindo || mini || ehCanal()) return 0;
  if (outroCorteDialogo) return 1;
  outroCorteZerar();
  opcoesFecharAgora(); perdiFechar(); nesteAberto = cenasAberto = 0;
  // O fim do episodio, o "O que achou?" e a pergunta de duracao pegariam o OK desta.
  posplay_recolher(); reacao_recolher(); durDivDialogo = 0;
  recuperacao = (PlrRecuperacao){0};   // sem "Retomando…": nada esta sendo aberto
  durFonteSkipEm = 0; pedProximaFonte = 0;
  visivel = 0; outroCorteBotao = 1; outroCorteDialogo = 1;
  inicioDialogo("dialogo_outro_corte");
  return 1;
}
int player_outro_corte_aberta(void) {
  return outroCorteDialogo && aberto && !saindo && !ehCanal();
}
int player_outro_corte_resposta(void) { int v = outroCorteResp; outroCorteResp = 0; return v; }
// O OK que ja vinha apertado quando ela apareceu nao responde.
static void outroCorteResponder(int resposta) {
  if (!player_outro_corte_aberta() || outroCorteAnim <= 0.5f) return;
  outroCorteDialogo = 0; outroCorteResp = resposta;
}

// player_regra_concluiu com o estado do player: e o que as saidas chamam.
// Duracao suspeita e sem marcador, quem mede o fim e a minutagem do catalogo.
static int concluiuAgora(double cred) {
  double cat = duracaoCatalogo();
  if (!(cred > 1.0) && player_duracao_suspeita(duracaoSeg, cat))
    return posSeg >= cat * 0.9;
  if (!(cred > 1.0) && !(cat > 0.0) && !partesAtiva() && duracaoNaoEDoTitulo()) return 0;
  return player_regra_concluiu(posSeg, duracaoSeg, cred);
}

int player_janela_proximo(double antecedencia) {
  double posAntecipada = posSeg + antecedencia * player_velocidade_efetiva() / 100.0;
  // SEM A DURACAO DO VIDEO NAO SE DECIDE NADA. Log da 2.0.0: "creditos
  // RECUSADO: comecam em 1335s de 6840s" impresso ANTES de "abrir: url ao
  // pipeline" — a conta rodou com os 114 min de reserva e ainda gastou a linha
  // unica de diagnostico daquele marcador.
  if (comVideo && !duracaoReal) return 0;
  if (!durPassouAvisado && duracaoReal && posSeg > duracaoSeg + 5.0f) {
    durPassouAvisado = 1;
    printf("[posplay] duracao informada errada: posicao %.0fs ja passou dos %.0fs\n",
           (double)posSeg, (double)duracaoSeg);
    fflush(stdout);
  }
  const CatEp *p=player_proximo_episodio();
  // #151: "o Proximo as vezes nao aparece". Sem proximo episodio na lista o
  // cartao nao existe, e isso nao deixava rastro: uma linha por episodio, nos
  // 2 minutos finais, com o tamanho da lista e se ela ainda estava chegando.
  // Lista vazia = o player abriu sem os episodios do titulo; lista cheia sem
  // proximo = fim da serie, ou a temporada seguinte ainda nao esta no addon.
  if(!p&&epT>0&&duracaoSeg>1&&duracaoSeg-posSeg<=INTRO_CRED_MIN_S&&!semProxAvisado){
    semProxAvisado=1;
    printf("[posplay] sem proximo episodio depois de T%dE%d: lista com %d episodios%s\n",
           epT,epE,cat_n_episodios(idxAtual()),desc_episodios_carregando(idxAtual())?" (ainda carregando)":"");
    fflush(stdout);
  }
  if(!p||duracaoSeg<=1)return 0;
  // DUAS FONTES, NESTA ORDEM, e e a mesma ordem do posplay.c: o capitulo do
  // Matroska descreve ESTA copia, o TheIntroDB descreve o lancamento. Esta
  // funcao so olhava o TheIntroDB (por intro_ativo), entao um episodio em MKV
  // com capitulo de creditos tinha o capitulo ignorado aqui e obedecido no
  // painel de filme — duas leituras diferentes do mesmo arquivo.
  double cred = credEfetivo();
  if (cred > 1.0) {
    // SANIDADE: ver a nota de credJanela acima. Marcador que sobra mais que a
    // janela nao e credito, e dado errado — cai na regra de baixo.
    double resta = duracaoSeg - cred, janela = credJanela();
    // O mesmo veredito do botao (intro.c): capitulo do arquivo confirmado, ou
    // fonte cujo FIM cai na janela ("ED - Part C - Next time").
    int pelaJanela = resta <= janela, aceito = pelaJanela || intro_creditos_aceito(cred);
    // UMA LINHA POR MARCADOR, e nao por quadro. Os dois lados sao registrados
    // de proposito: so o recusado aparecia no log, e por isso "ainda aparece
    // antes do final" nao tinha como ser medido — nao dava para saber se quem
    // abriu o cartao foi o marcador aceito ou a regra dos 2 minutos com uma
    // duracao errada.
    if (!credAvisado || credAvisadoEm != cred || credAvisadoDur != (double)duracaoSeg) {
      credAvisado = 1; credAvisadoEm = cred; credAvisadoDur = (double)duracaoSeg;
      printf("[posplay] creditos %s: comecam em %.0fs de %.0fs (sobram %.0fs, janela %.0fs)\n",
             aceito ? (pelaJanela ? "aceito" : "aceito pelo marcador (arquivo/fim)") : "RECUSADO",
             cred, (double)duracaoSeg, resta, janela);
      fflush(stdout);
    }
    // HA MARCADOR ACEITO: ELE MANDA, E SO ELE.
    //
    // Este `return` e o conserto do #34. Antes, um marcador aceito nao impedia
    // a regra dos 2 minutos logo abaixo de rodar primeiro: em todo episodio
    // cujos creditos comecam a MENOS de 120 s do fim — que e a maioria — o
    // cartao subia antes do marcador que existia justamente para segura-lo.
    // O marcador era lido, era aprovado, e nao servia para nada.
    //
    // E a mesma guarda que o filme ganhou na 1.0.35 (posplay.c: "ha marcador e
    // ele ainda nao chegou: NAO cair no plano B"). A serie tinha ficado de
    // fora.
    if (aceito) return pelaJanela ? player_regra_proximo(posAntecipada, duracaoSeg, cred)
                                  : posAntecipada >= cred;
  }
  // FALLBACK sem dado de ninguem. Se a duracao estiver errada, e ELE quem abre
  // o cartao cedo — por isso a linha abaixo diz de onde veio.
  { double cat = duracaoCatalogo();
    if (player_duracao_suspeita(duracaoSeg, cat)) {
      if (!durCurtaAvisado) {
        durCurtaAvisado = 1;
        printf("[posplay] duracao suspeita: pipeline diz %.0fs, catalogo diz %.0fs; sem marcador o cartao nao sobe\n",
               (double)duracaoSeg, cat);
        fflush(stdout);
      }
      return 0;
    } }
  if (player_regra_proximo(posAntecipada, duracaoSeg, 0.0)) {
    if (!credFimAvisado && antecedencia <= 0.0) {
      credFimAvisado = 1;
      printf("[posplay] estimativa sem marcador (%.0f s antes do fim): pos %.0fs de %.0fs\n",
             intro_fim_estimado(duracaoSeg), (double)posSeg, (double)duracaoSeg);
      fflush(stdout);
    }
    return 1;
  }
  return 0;
}

// Toda tecla acorda os controles, inclusive a que ja executou alguma acao: no
// aparelho nao existe comando que aconteca com a barra escondida sem trazer a
// barra junto — o usuario precisa ver o efeito do que apertou.
static void acordar(void) {
  recolhidosPorVoltar = 0;
  if (!visivel && osdRevela()) osdnReiniciar();
  abrecine_acordou(&cine, player_carregando() && !recuperandoNaIlha());
  visivel = 1; ultimoInput = SDL_GetTicks();
}
// Tira os controles da frente (BAIXO na fileira, CIMA no topo, #305). Nao
// chama acordar(): isso os recolocaria no mesmo evento e o comando pareceria
// quebrado. O proximo toque direcional os revela de novo.
static int avJogoFoco = -1;   // lance em foco na linha do jogo; -1 = nos botoes
static void esconderControles(void) {
  avJogoFoco = -1;
  // Ao fechar a barra, mantenha o trio compacto até o fim da saída.
  if (!osdRevela()) barraFoco = 0;
  capFoco = 0; visivel = 0; ultimoInput = SDL_GetTicks();
}

// Os capitulos do arquivo como o Nuvio TV os mostra (PlayerChapters.normalize):
// em ordem, um por inicio, e so com dois ou mais — "Chapter 1" sozinho no 0 nao
// tem para onde pular. Com o ajuste desligado, nenhum.
// The setting is a set of kinds (owner 25/11): movies 1, shows 2, anime 4.
// Anime is anime whether it is a show or a film (artehero_eh_anime).
static int capitulosLigadosAqui(void) {
  const CatItem *it = item();
  int tipos = ajustes_capitulos(), bit;
  if (!tipos) return 0;
  if (it && artehero_eh_anime(it)) bit = 4;
  else if ((it && !strcmp(it->tipo, "series")) || epE > 0) bit = 2;
  else bit = 1;
  return (tipos & bit) != 0;
}
static int capitulosDoArquivo(MkvCap *c, int max) {
  int n, i, j, k = 0;
#ifdef NV_PLAYER_DEBUG
  if (getenv("NUVIO_TESTE_CAPS")) {   // captura
    static const struct { double t; const char *n; } T[6] = { { 0, "Cold Open" }, { 480, "The Elevator" }, { 1000, "Macrodata Refinement" }, { 1700, "Wellness" }, { 2200, "The Break Room" }, { 2800, "Credits" } };
    for (i = 0; i < 6 && i < max; i++) { memset(&c[i], 0, sizeof c[i]); c[i].inicio = T[i].t; snprintf(c[i].nome, sizeof c[i].nome, "%s", T[i].n); }
    return i;
  }
#endif
  if (!capitulosLigadosAqui() || ehCanal() || max <= 0) return 0;
  n = capmkv_lista(c, max);
  for (i = 1; i < n; i++)
    for (j = i; j > 0 && c[j].inicio < c[j - 1].inicio; j--) { MkvCap t = c[j]; c[j] = c[j - 1]; c[j - 1] = t; }
  for (i = 0; i < n; i++) {
    if (!(c[i].inicio >= 0.0)) continue;
    if (duracaoReal && duracaoSeg > 1.0f && c[i].inicio >= duracaoSeg) continue;
    if (k > 0 && c[i].inicio - c[k - 1].inicio < 0.001) continue;
    c[k++] = c[i];
  }
  return k >= 2 ? k : 0;
}
// Guarda os capitulos do titulo tocando (capitulos_titulo.h). Vale mesmo com a
// fileira de capitulos do player desligada: e a pagina do titulo que os mostra.
static void capitulosGuardar(double durSeg, Uint32 agora) {
  static char feito[64];
  static Uint32 proxima;
  static unsigned char temFoto[MKV_MAX_CAPS];
  static MkvCap c[MKV_MAX_CAPS];
  const CatItem *it = item();
  char ch[64];
  int n, i, j, k = 0, t = epE > 0 ? epT : 0, e = epE > 0 ? epE : 0;
  if (agora < proxima) return;
  proxima = agora + 5000;
  n = capmkv_lista(c, MKV_MAX_CAPS);
  for (i = 1; i < n; i++)
    for (j = i; j > 0 && c[j].inicio < c[j - 1].inicio; j--) { MkvCap x = c[j]; c[j] = c[j - 1]; c[j - 1] = x; }
  for (i = 0; i < n; i++) {
    if (!(c[i].inicio >= 0.0) || c[i].inicio >= durSeg) continue;
    if (k > 0 && c[i].inicio - c[k - 1].inicio < 0.001) continue;
    c[k++] = c[i];
  }
  if (k < 2) return;
  snprintf(ch, sizeof ch, "%.30s-%d-%d-%d", it->imdb, t, e, k);
  if (strcmp(ch, feito)) {
    snprintf(feito, sizeof feito, "%s", ch);
    memset(temFoto, 0, sizeof temFoto);
    captit_salvar(it->imdb, t, e, durSeg, c, k);
  }
  for (i = 0; i < k; i++) {
    unsigned char *jpg = NULL;
    int nj = 0;
    if (temFoto[i] || !miniatura_tv_capitulo_jpg(i, &jpg, &nj)) continue;
    captit_imagem_salvar(it->imdb, t, e, i, jpg, nj);
    temFoto[i] = 1;
    free(jpg);
  }
}

// O capitulo tocando em `pos` (-1 antes do primeiro).
static int capituloEm(const MkvCap *c, int n, double pos) {
  int i, r = -1;
  for (i = 0; i < n; i++) if (c[i].inicio <= pos + 0.25) r = i;
  return r;
}
static const char *capituloNome(const MkvCap *c, int i, char *buf, size_t n) {
  if (c[i].nome[0]) return c[i].nome;
  snprintf(buf, n, i18n("Capítulo %d"), i + 1);
  return buf;
}
// CIMA na barra (ou no botao de pular): abre a fileira no capitulo que toca.
static int abrirCapitulos(void) {
  MkvCap c[MKV_MAX_CAPS];
  int n = capitulosDoArquivo(c, MKV_MAX_CAPS);
  if (n < 2) return 0;
  capSel = capituloEm(c, n, posSeg);
  if (capSel < 0) capSel = 0;
  capRol = 0.0f;
  // The row opens on the chapter you are at (or scrubbing in), without a
  // slide; its centre card holds the frame you were looking at.
  capPos = (float)capSel; capPosV = 0.0f;
  capHeldCap = capSel; capHeldT = posSeg; capHeld = 1.0f;
  capFoco = 1; skipFoco = 0; barraFoco = 1;
  capUltSel = capSel; capFocoDesde = SDL_GetTicks();
  return 1;
}

// AS DUAS LINHAS DO CANAL no OSD: "AGORA hh:mm–hh:mm · titulo" e "A SEGUIR
// hh:mm · titulo", da grade EPG. Sem grade real o canal se mostra como
// "AO VIVO" — a verdade, em vez de um programa inventado.
PLR_MAYBE_UNUSED static void linhasCanal(char *l1, size_t n1, char *l2, size_t n2) {
  time_t agoraT = time(NULL);
  EpgProg ag, px;
  struct tm lt;
  if (n1) l1[0] = 0;
  if (n2) l2[0] = 0;
  // item() ja devolve o canal congelado da sessao — o indice no catalogo pode
  // ter sido remapeado por uma republicacao da descoberta.
  if (!itemCanal.titulo[0]) { if (n1) snprintf(l1, n1, "%s", i18n("AO VIVO")); return; }
  pEpgAtualizar();
  if (pAgora(epgIdx, agoraT, &ag)) {
    char h1[12], h2[12];
    localtime_r(&ag.ini, &lt); hora_tela(h1, sizeof h1, &lt);
    localtime_r(&ag.fim, &lt); hora_tela(h2, sizeof h2, &lt);
    snprintf(l1, n1, "%s  %s\xe2\x80\x93%s  \xc2\xb7  %s",
             i18n("AGORA"), h1, h2, ag.titulo);
    if (pProximo(epgIdx, agoraT, 0, &px)) {
      char h3[12];
      localtime_r(&px.ini, &lt); hora_tela(h3, sizeof h3, &lt);
      snprintf(l2, n2, "%s %s  \xc2\xb7  %s", i18n("A seguir"), h3, px.titulo);
    }
  } else {
    snprintf(l1, n1, "%s", i18n("AO VIVO"));
  }
}

// A barra do CANAL mostra o progresso do PROGRAMA no ar, nao do fluxo — um
// ao vivo nao tem fim, e a posSeg contra a duracao reserva diria "1h12 de
// 1h54" sobre uma transmissao que nao termina.
static float fracCanal(void) {
  time_t agoraT = time(NULL);
  EpgProg ag;
  if (pAgora(epgIdx, agoraT, &ag) && ag.fim > ag.ini)
    return anim_clamp((float)(agoraT - ag.ini) / (float)(ag.fim - ag.ini),
                      0.0f, 1.0f);
  return 0.0f;
}

#include "f05_mov.h"
static int avPodePausar(void);
static int avTsLocal(void);
static int avAtrasoS(Uint32 agora);
static int avTsAbrir(int atrasS);
static int avFocoId = -1, avFocoPosAnt = -1;
static char avFocoCanal[80];
static void avCanalSincronizar(void) {
  const char *id = player_id_canal();
  if (!id) id = "";
  if (strcmp(avFocoCanal, id) != 0) {
    snprintf(avFocoCanal, sizeof avFocoCanal, "%s", id);
    avFocoId = AV_B_PAUSA;
    avFocoPosAnt = 0;
    botaoAV = 0;
    avTsAtrasoS = 0;
    avTsUsado = 0;
    avAtraso = 0.0;
    avPausaDesde = 0;
    avLat0 = -1.0;
  }
}
static int avResolverFoco(const int *ids, int n) {
  int i;
  avCanalSincronizar();
  if (n <= 0) { botaoAV = 0; avFocoPosAnt = -1; avFocoId = -1; return -1; }
  if (botaoAV != avFocoPosAnt) {
    if (botaoAV < 0) botaoAV = 0;
    if (botaoAV >= n) botaoAV = n - 1;
    avFocoId = ids[botaoAV];
    avFocoPosAnt = botaoAV;
    return botaoAV;
  }
  if (avFocoId >= 0) {
    for (i = 0; i < n; i++) {
      if (ids[i] == avFocoId) { botaoAV = i; avFocoPosAnt = i; return i; }
    }
    /* Acao focada desapareceu (ex.: Voltar ao vivo / Voltar 30 s): resolve por ID seguro. */
    if (avFocoId == AV_B_AOVIVO || avFocoId == AV_B_VOLTAR30) {
      for (i = 0; i < n; i++) {
        if (ids[i] == AV_B_PAUSA) { botaoAV = i; avFocoId = ids[i]; avFocoPosAnt = i; return i; }
      }
    }
  }
  if (botaoAV < 0) botaoAV = 0;
  if (botaoAV >= n) botaoAV = n - 1;
  avFocoId = ids[botaoAV];
  avFocoPosAnt = botaoAV;
  return botaoAV;
}
static void avSinalizarSemUsb(void) {
  /* D-06: preserva video rodando sem falso estado pausado, mantem Pausar focado
   * e informa a necessidade de pendrive para timeshift local. */
  if (!tocando) {
    tocando = 1;
    pausaPessoa = 0;
    if (comVideo) video_pausar(0);
  }
  if (avTsUsbEstado != USB_TS_SOMENTE_LEITURA && avTsUsbEstado != USB_TS_SEM_ESPACO) {
    avTsUsbEstado = USB_TS_SEM_DISCO;
    snprintf(avTsUsbAviso, sizeof avTsUsbAviso, "%s", i18n("Conecte um pendrive para pausar."));
  }
  avFocoId = AV_B_PAUSA;
  botaoAV = 0;
  avFocoPosAnt = 0;
}
static void avRecuperarSemUsb(int estavaInterrompido) {
  int reabriu = 0;
  avTsUsado = 0;
  avTsAtrasoS = 0;
  avAtraso = 0.0;
  avPausaDesde = 0;
  avLat0 = -1.0;
  if (avTsUsbEstado != USB_TS_SOMENTE_LEITURA && avTsUsbEstado != USB_TS_SEM_ESPACO) {
    avTsUsbEstado = USB_TS_SEM_DISCO;
    snprintf(avTsUsbAviso, sizeof avTsUsbAviso, "%s", i18n("Conecte um pendrive para pausar."));
  }
  if (estavaInterrompido) {
    if (proxyts_e_url(video_url_atual())) reabriu = avTsAbrir(0);
    if (!reabriu) {
      int eraPausado = !tocando;
      tocando = 1;
      pausaPessoa = 0;
      if (comVideo) video_pausar(0);
      if (eraPausado && proxyts_e_url(video_url_atual())) pedRecarregar = 1;
    }
    glem_aviso_curto(i18n("Conecte um pendrive para pausar."));
    acordar();
  }
  avFocoId = AV_B_PAUSA;
  botaoAV = 0;
  avFocoPosAnt = 0;
}
static void alternarTocando(void) {
  if (recuperacaoSemVideo()) return; // inclui player_pausar e a tecla de midia
  // Canal sem janela de tempo nao pausa (ver avPodePausar): a tecla fisica de
  // Pause tambem cai aqui, e congelar um ao vivo so desincroniza o som.
  if (ehCanal() && !avPodePausar()) {
    avSinalizarSemUsb();
    return;
  }
  // Na espera o botao mostra "Continuar": desiste de comparar e toca ja, no
  // mesmo segundo.
  if (pfSegurando) { pfCancelar(); pfDevido = 1; pausaPessoa = 0; pfContinuar(); return; }
  pfCancelar();
  // WATCH TOGETHER: com a sala aberta, play/pausa e da SALA. Quem pausa o
  // video e o motor (juntos.c), pelo relogio comum; aqui so sai o pedido.
  if (!ehCanal() && juntos_ao_alternar(tocando)) { retomandoSalto = 0; return; }
  retomandoSalto = 0;
  // Timeshift local: retomar e reabrir a gravacao no ponto em que a pausa caiu.
  if (ehCanal() && avTsLocal()) {
    if (!tocando) {
      if (!avTsAbrir(avAtrasoS(SDL_GetTicks()))) avRecuperarSemUsb(1);
      return;
    }
    proxyts_timeshift_segurar(TSR_PAUSA_MAX_S);   // a gravacao segue com o player parado
    avTsUsado = 1;
  }
  tocando = !tocando;
  pausaPessoa = !tocando;
  if (comVideo) video_pausar(!tocando);
}

// --- CANAL AO VIVO: fileira de botoes e dados do OSD proprio ----------------------
// PAUSAR: so quando o fluxo tem janela de tempo (duracao > 0, o DVR do provedor).
// Um ao vivo puro nao pausa de verdade: o botao apertado deixaria a imagem
// congelada e a transmissao seguindo sem ele. Sem janela, o OK so acorda o OSD.
// ...ou a janela LOCAL: o canal esta sendo gravado no pendrive (timeshift).
static int avTsLocal(void) {
  return canalSessao && comVideo && video_duracao() <= 0.5 && ajustes_timeshift_local() &&
         proxyts_e_url(video_url_atual()) && proxyts_timeshift_janela_s() > 0;
}
static int avPodePausar(void) { return comVideo && (video_duracao() > 0.5 || avTsLocal()); }
// Reabre a mesma sessao do proxy `atrasS` segundos atras (0 = ao vivo). O
// ponto real e o comeco do segmento gravado que cobre o pedido.
// T9: so move o marcador ao confirmar a nova sessao; se falhar atras do ao vivo,
// volta ao vivo com aviso, mantendo sessao unica sem duplicar audio.
static int avTsAbrir(int atrasS) {
  char u[96];
  int jan = proxyts_timeshift_janela_s();
  if (atrasS > jan) atrasS = jan;
  if (atrasS < 0) atrasS = 0;
  if (!proxyts_timeshift_url(atrasS, u, sizeof u)) {
    if (atrasS > 0 && proxyts_timeshift_url(0, u, sizeof u)) {
      proxyts_timeshift_segurar(20);
      video_definir_modo_live(guia_modo_do_canal(player_id_canal(), ajustes_livetv_modo()));
      if (video_tocar(u)) {
        comVideo = 1; tocando = 1; pausaPessoa = 0;
        avTsAtrasoS = 0; avAtraso = 0.0; avPausaDesde = 0; avTsUsado = 0;
        avFocoId = AV_B_PAUSA; botaoAV = 0; avFocoPosAnt = 0;
        glem_aviso_curto(i18n("Voltar ao vivo"));
        return 1;
      }
    }
    return 0;
  }
  proxyts_timeshift_segurar(20);   // ate a conexao nova chegar
  // O modo do load e de uma abertura so (video_modo_live_consumir): repete o do canal.
  video_definir_modo_live(guia_modo_do_canal(player_id_canal(), ajustes_livetv_modo()));
  if (!video_tocar(u)) {
    if (atrasS > 0 && proxyts_timeshift_url(0, u, sizeof u)) {
      video_definir_modo_live(guia_modo_do_canal(player_id_canal(), ajustes_livetv_modo()));
      if (video_tocar(u)) {
        comVideo = 1; tocando = 1; pausaPessoa = 0;
        avTsAtrasoS = 0; avAtraso = 0.0; avPausaDesde = 0; avTsUsado = 0;
        avFocoId = AV_B_PAUSA; botaoAV = 0; avFocoPosAnt = 0;
        glem_aviso_curto(i18n("Voltar ao vivo"));
        return 1;
      }
    }
    return 0;
  }
  comVideo = 1;
  tocando = 1; pausaPessoa = 0;
  avTsAtrasoS = atrasS; avAtraso = (double)atrasS; avPausaDesde = 0;
  avTsUsado = atrasS > 0;
  if (atrasS == 0 && avFocoId == AV_B_AOVIVO) {
    avFocoId = AV_B_PAUSA; botaoAV = 0; avFocoPosAnt = 0;
  }
  return 1;
}

// Segundos atras do ao vivo agora (0 no ao vivo ou sem janela).
static int avAtrasoS(Uint32 agora) {
  double t = avAtraso;
#ifdef NV_TESTE_ATRASO
  if (NV_TESTE_ATRASO) return NV_TESTE_ATRASO;
#endif
  if (!avPodePausar()) return 0;
  if (!tocando && avPausaDesde) t += (double)(agora - avPausaDesde) / 1000.0;
  { double jan = avTsLocal() ? (double)proxyts_timeshift_janela_s() : video_duracao();
    if (t > jan) t = jan; }   // nao volta alem da janela
  return t > 0.0 ? (int)(t + 0.5) : 0;
}
// Por quadro (player_atualizar), com ou sem OSD na tela: a pausa conta mesmo
// com os controles recolhidos.
static void avRelogioAoVivo(Uint32 agora) {
  double d;
  if (ehCanal()) avCanalSincronizar();
  // A gravacao falhou (pendrive cheio, arrancado em quente) com o canal pausado,
  // atrasado ou armado em timeshift local: recupera para D-06 sem trava falsa.
  if (ehCanal() && avTsLocal()) avTsGravou = 1;
  if (ehCanal() && video_duracao() <= 0.5 &&
      (avTsUsado || (avTsGravou && avTsUsbEstado == USB_TS_PRONTO)) &&
      !avTsLocal()) {
    int estavaInterrompido = avTsUsado || !tocando;
    avRecuperarSemUsb(estavaInterrompido);
    return;
  }
  if (!ehCanal() || !avPodePausar()) { avLat0 = -1.0; avAtraso = 0.0; avPausaDesde = 0; return; }
  if (avTsLocal()) {   // o atraso e o da conexao aberta; pausado, soma o relogio
    avLat0 = -1.0; avAtraso = avTsAtrasoS;
    if (tocando) avPausaDesde = 0; else if (!avPausaDesde) avPausaDesde = agora ? agora : 1;
    return;
  }
  d = video_duracao() - video_pos();
  if (d < 0.0) d = 0.0;
  if (tocando) {
    avPausaDesde = 0;
    if (avLat0 < 0.0 || d < avLat0) avLat0 = d;   // mais perto da borda: recalibra
    avAtraso = d - avLat0;
  } else if (!avPausaDesde) {
    avPausaDesde = agora ? agora : 1;
  }
}
// "Voltar ao vivo": a borda da janela menos a folga medida, e tocando.
static void avVoltarAoVivo(void) {
  { void (*f)(void) = canallista_jogo_ao_vivo; if (f) f(); }
  double alvo = video_duracao() - (avLat0 > 0.0 ? avLat0 : 0.0);
  if (avTsLocal()) {
    if (!avTsAbrir(0)) avRecuperarSemUsb(1);
    return;
  }
  if (!avPodePausar()) return;
  video_buscar(alvo > 0.0 ? alvo : 0.0);
  if (!tocando) { tocando = 1; video_pausar(0); }
  pausaPessoa = 0;
  avAtraso = 0.0; avPausaDesde = 0;
  avFocoId = AV_B_PAUSA;
  botaoAV = 0;   // o botao some da fileira; o foco volta ao Pausar por ID
  avFocoPosAnt = 0;
}

// Mostrar "Voltar ao vivo" a partir de 10 s atras: abaixo disso o atraso e
// ruido de rede, e o botao piscaria.
#define AV_ATRASO_BOTAO_S 10
#define AV_VOLTOU_MS 4000u
static Uint32 avVoltouEm;   // quando o Voltar pediu o ao vivo
static int avBotoes(int *ids) {
  int n = 0;
  int atraso = avAtrasoS(SDL_GetTicks());
  int jan = avTsLocal() ? proxyts_timeshift_janela_s() : 0;
  // D-06: manter Pausar sempre presente (inclusive sem USB) como primeira acao.
  ids[n++] = AV_B_PAUSA;
  // T9 / D-05: Voltar 30 s so quando o salto de 30 s aumenta o atraso real.
  if (avTsLocal() && f05_t9_salto_30s(atraso, jan) > atraso)
    ids[n++] = AV_B_VOLTAR30;
  if (atraso >= AV_ATRASO_BOTAO_S) ids[n++] = AV_B_AOVIVO;
  ids[n++] = AV_B_CANAIS;
  ids[n++] = AV_B_GUIA;
  ids[n++] = AV_B_RECENTES;
  { int (*jogo)(void) = canallista_tem_jogo; if (jogo && jogo()) ids[n++] = AV_B_JOGO; }
  if (guia_info_canal(player_id_canal(), NULL, NULL, NULL, 0)) ids[n++] = AV_B_FAV;
#ifdef NV_SHOT_HOOKS
  else if (shotFav) ids[n++] = AV_B_FAV;
#endif
  ids[n++] = AV_B_AUDIO;
  ids[n++] = AV_B_LEGENDA;
  ids[n++] = AV_B_INFO;
  ids[n++] = AV_B_RECARREGAR;
  ids[n++] = AV_B_FONTE;
  ids[n++] = AV_B_ASPECTO;   // no fim, como no mockup do Glass UI
  return n;
}

// CONTA DE UMA CONEXAO (issue 205): abrir o canal seguinte na hora e o escolhido
// logo depois pede duas conexoes, e o provedor recusa a que ficaria. Vale o canal
// no ar OU o alvo, cada um pela conta dele: a ordem do guia mistura contas Xtream
// e as outras fontes.
static int avZapUmaConexao(void) {
  CatItem alvo;
  return xtream_canal_limitado(player_id_canal()) ||
         (guia_zap_ver(player_id_canal(), avZapSalto(), &alvo) && xtream_canal_limitado(alvo.imdb));
}
// CH+/CH-, PgUp/PgDn e os botoes "Canal -/+": o toque sozinho troca na hora, os
// seguidos somam ao debounce (aovivo.h). Com uma conexao so, todos esperam.
static void avZap(int dir) {
  if (!erroFonte && canallista_zap(dir)) { pedUltimo = 0; esconderControles(); return; }
  pedUltimo = 0;   // o ultimo pedido vence, como em avPedirUltimo
  aovivo_zap_apertar(&zapEst, dir, SDL_GetTicks());
  if (zapEst.sozinho && avZapUmaConexao()) zapEst.sozinho = 0;
}

// O ultimo pedido vence: um zap ainda na fila levaria para outro canal.
static void avPedirUltimo(void) { pedUltimo = 1; pedZap = 0; zapEst.pend = 0; }

static void avAbrirLista(int recentes) {
  if (recentes ? canallista_recentes() : canallista_abrir()) esconderControles();
  else { guia_carregar(); acordar(); }   // lista ainda chegando: ao menos os controles
}
int player_canal_janela_s(void) { return ehCanal() && avTsLocal() ? proxyts_timeshift_janela_s() : 0; }
int player_canal_rever(int atrasS) {
  if (!ehCanal() || !avTsLocal() || atrasS > proxyts_timeshift_janela_s()) return 0;
  if (avTsAbrir(atrasS < 0 ? 0 : atrasS)) return 1;
  avRecuperarSemUsb(1);
  return 0;
}
int player_canal_atraso_s(void) { return ehCanal() ? avAtrasoS(SDL_GetTicks()) : 0; }
int player_canal_recusa(void) {
  const char *err = video_erro_texto();
  if (!ehCanal()) return 0;
  if (liveturbo_pausa_pedida() || (err && (strstr(err, "429") || strstr(err, "458")))) return 2;
  return erroFonte ? 1 : 0;
}

static void avAtivar(int b) {
  switch (b) {
    case AV_B_PAUSA: alternarTocando(); break;
    case AV_B_AOVIVO: avVoltarAoVivo(); break;
    case AV_B_VOLTAR30: {
      int atraso = avAtrasoS(SDL_GetTicks());
      int alvo = f05_t9_salto_30s(atraso, proxyts_timeshift_janela_s());
      if (alvo > atraso && !avTsAbrir(alvo)) avRecuperarSemUsb(1);
      break;
    }
    // O GUIA COMPLETO com o canal no preview (dono, 01/10: "nao ta subindo o
    // guia da TV"): o botao abria a FAIXA de zapping, a mesma do BAIXO; quem
    // aperta "Guia" espera a grade inteira por cima, com o canal tocando no
    // canto — o caminho do Voltar, que o registro mostra funcionando.
    case AV_B_GUIA: pedGuiaCheio = 1; break;
    case AV_B_ASPECTO: player_aspecto_ciclar(); break;
    case AV_B_ANT: avZap(-1); break;
    case AV_B_PROX: avZap(1); break;
    case AV_B_FAV: guia_alternar_favorito(player_id_canal()); break;
    case AV_B_AUDIO: pedFaixas = 1; break;
    case AV_B_LEGENDA: pedFaixas = 2; break;
    case AV_B_INFO: infoAV = !infoAV; break;
    case AV_B_RECARREGAR: pedRecarregar = 1; break;
    case AV_B_ULTIMO: avPedirUltimo(); break;
    case AV_B_CANAIS: avAbrirLista(0); break;
    case AV_B_RECENTES: avAbrirLista(1); break;
    case AV_B_JOGO: { int (*abre)(void) = canallista_jogo; if (abre && abre()) esconderControles(); } break;
    case AV_B_FONTE: pedFontes = 1; break;
  }
}

// Reune o que o OSD do canal precisa: identidade (marca, numero, categoria),
// programacao, botoes e o estado do fluxo.
// O FOCO NA LINHA DO JOGO (E-23): CIMA sobe dos botoes para os lances, no mais novo.
static AoVivoJogo avJogo;
static int avJogoTecla(SDL_Keycode k, int ok) {
  if (!avJogo.casa[0] || (!avJogo.n && !avJogo.oculto)) { avJogoFoco = -1; return 0; }
  if (avJogoFoco < 0) {
    if (k != SDLK_UP) return 0;
    avJogoFoco = avJogo.n ? avJogo.n - 1 : 0; return 1;
  }
  if (k == SDLK_DOWN) avJogoFoco = -1;
  else if (k == SDLK_UP) { avJogoFoco = -1; return 0; }   // de novo CIMA: recolhe, como nos botoes
  else if (k == SDLK_LEFT) { if (avJogoFoco > 0 && !avJogo.oculto) avJogoFoco--; }
  else if (k == SDLK_RIGHT) { if (avJogoFoco + 1 < avJogo.n && !avJogo.oculto) avJogoFoco++; }
  else if (ok) canallista_jogo_rever(avJogo.oculto ? -1 : avJogo.l[avJogoFoco].idx);
  return 1;
}
static void avMontarOsd(AoVivoOsd *o) {
  static char cat[64];
  int ids[AV_B_N], i, n = avBotoes(ids), w = video_largura(), h = video_altura();
  const char *id = player_id_canal();
  memset(o, 0, sizeof *o);
  o->nome = itemCanal.titulo;
  o->logo = itemCanal.poster;
  o->desc = itemCanal.sinopse;
  cat[0] = 0;
  guia_info_canal(id, &o->numero, &o->total, cat, sizeof cat);
  if (!cat[0]) {
    // Sem lista de guia: a categoria vem no genero do item ("Canal · Esportes").
    const char *sep = strstr(itemCanal.genero, " \xc2\xb7 ");
    if (sep) snprintf(cat, sizeof cat, "%s", sep + 3);
  }
  o->categoria = cat;
  pEpgAtualizar();
  if (id[0] && xtream_e_id(id)) { xtepg_querer(id); xtepg_passo(); }
  { EpgProg fx[40]; time_t agT = time(NULL);
    int nf = guia_programa_faixa(id, agT - 4 * 3600, agT + 12 * 3600, fx, 40);
    if (nf < 1 || !aovivo_epg_de_faixa(fx, nf, agT, &o->epg))
      aovivo_epg_montar(epgIdx, id, agT, &o->epg); }
#ifdef NV_SHOT_HOOKS
  if (shotEpgOk) { o->epg = shotEpg; o->numero = shotNumero; }
#endif
  if (o->epg.temAgora && o->epg.agoraFim <= o->epg.agoraIni)
    o->epg.progresso = -1.0f;
  for (i = 0; i < n; i++) o->botoes[i] = ids[i];
  o->nBotoes = n;
  o->foco = avResolverFoco(ids, n);
  o->favorito = guia_e_favorito(id);
#ifdef NV_SHOT_HOOKS
  if (shotFav) o->favorito = shotFav == 2;
#endif
  o->pausado = !tocando && avPodePausar();
  o->atrasoS = avAtrasoS(SDL_GetTicks());
  if (o->atrasoS < 0) o->atrasoS = 0;
  o->tsUsbEstado = avTsUsbEstado;
  if (avTsUsbEstado == USB_TS_SEM_DISCO)
    snprintf(o->tsUsbAviso, sizeof o->tsUsbAviso, "%s", i18n("Conecte um pendrive para pausar."));
  else if (avTsUsbAviso[0])
    snprintf(o->tsUsbAviso, sizeof o->tsUsbAviso, "%s", avTsUsbAviso);
  else o->tsUsbAviso[0] = 0;
#ifdef NV_SHOT_HOOKS
  if (shotEpgOk && shotAtras) { o->atrasoS = shotAtras; o->pausado = 0; }
#endif
  o->pausaS = (o->pausado && avPausaDesde) ? (int)((SDL_GetTicks() - avPausaDesde) / 1000u) : 0;
  { int (*f)(const AoVivoEpg *, AoVivoJogo *) = canallista_jogo_osd;
    o->jogo = NULL;
    if (f && f(&o->epg, &avJogo)) {
      if (avJogoFoco >= avJogo.n) avJogoFoco = avJogo.oculto ? 0 : avJogo.n - 1;
      avJogo.foco = avJogoFoco; o->jogo = &avJogo;
    } else { avJogo.casa[0] = 0; avJogoFoco = -1; } }
  o->janelaS = avTsLocal() ? proxyts_timeshift_janela_s() : avPodePausar() ? (int)video_duracao() : 0;
  o->bufferando = comVideo && video_bufferando_ms() > 1500u;
  // RESOLUCAO pela ALTURA medida, e so onde a marca nao afirma mais do que se
  // mediu (a mesma regra dos selos do filme): 1440p nao e 1080p nem 4K, e fica
  // sem marca.
  o->aspecto = player_aspecto_rotulo(aspecto);
  switch (selotoca_resolucao(w, h)) {
    case FMT_4K:   snprintf(o->res, sizeof o->res, "4K"); break;
    case FMT_1080: snprintf(o->res, sizeof o->res, "1080p"); break;
    case FMT_720:  snprintf(o->res, sizeof o->res, "720p"); break;
    case FMT_SD:   snprintf(o->res, sizeof o->res, "SD"); break;
    default:       o->res[0] = 0; break;
  }
  o->infoAberta = infoAV;
  if (infoAV) {
    int k = 0;
    if (w > 0 && h > 0) snprintf(o->info[k++], sizeof o->info[0], i18n("Resolução: %dx%d"), w, h);
    else snprintf(o->info[k++], sizeof o->info[0], "%s", i18n("Resolução: ainda não informada"));
    if (strcasecmp(video_hdr(), "none") && video_hdr()[0])
      snprintf(o->info[k++], sizeof o->info[0], i18n("Imagem: %s"), video_tem_dolby_vision() ? "Dolby Vision" : video_hdr());
    { const char *d = NULL;
      switch (video_dts_estado()) {
        case VIDEO_DTS_NATIVO:     d = "Áudio: DTS, decodificado pela TV"; break;
        case VIDEO_DTS_PREPARANDO: d = "Áudio: DTS, preparando a conversão"; break;
#ifdef NV_TPK
        case VIDEO_DTS_CONVERTIDO: d = ajustes_dts_ac3() ? "Áudio: DTS convertido para Dolby Digital nesta TV"
                                                          : "Áudio: DTS convertido para AAC estéreo nesta TV"; break;
#else
        case VIDEO_DTS_CONVERTIDO: d = "Áudio: DTS convertido para AAC estéreo nesta TV"; break;
#endif
        case VIDEO_DTS_FALHOU:     d = "Áudio: DTS, a conversão falhou (sem som)"; break;
        case VIDEO_DTS_SEM_SOM:    d = "Áudio: DTS, esta TV não toca (sem som)"; break;
      }
      if (d) snprintf(o->info[k++], sizeof o->info[0], "%s", i18n(d)); }
    if (textoAudioAtual()[0]) snprintf(o->info[k++], sizeof o->info[0], i18n("Áudio: %s"), textoAudioAtual());
    if (k < AV_INFO_LINHAS && player_audio_superficie_nome()[0])
      snprintf(o->info[k++], sizeof o->info[0], i18n("Saída de áudio: %s"), player_audio_superficie_nome());
    else if (video_tem_atmos()) snprintf(o->info[k++], sizeof o->info[0], "%s", i18n("Áudio: Dolby Atmos"));
    if (comVideo && video_bufferando_ms() > 0)
      snprintf(o->info[k++], sizeof o->info[0], i18n("Buffer: carregando há %u s"), video_bufferando_ms() / 1000u);
    else snprintf(o->info[k++], sizeof o->info[0], "%s", i18n("Buffer: estável"));
    snprintf(o->info[k++], sizeof o->info[0], "%s", i18n("Codec, quadros e taxa: a TV não informa"));
    o->nInfo = k;
    // As marcas do OSD de filme no topo do painel (pela mesma regra de
    // medida: o que o pipeline confirma).
    { int fm = marca_resolucao(o->res);
      if (fm >= 0) o->marcas[o->nMarcas++] = fm;
      { int hd = selotoca_hdr(video_hdr(), video_tem_dolby_vision(), -1);
        if (hd >= 0) o->marcas[o->nMarcas++] = hd; }
      if (video_tem_atmos()) o->marcas[o->nMarcas++] = FMT_ATMOS;
      if (marcaDtsAtual() >= 0 && o->nMarcas < (int)(sizeof o->marcas / sizeof o->marcas[0]))
        o->marcas[o->nMarcas++] = marcaDtsAtual(); }
  }
}

// OK, CIMA e BAIXO com o video limpo (aovivo.h): a acao do toque e a de segurar.
static int avGestoTecla(SDL_Keycode k) {
  return k == SDLK_RETURN || k == SDLK_KP_ENTER ? AV_T_OK
       : k == SDLK_UP ? AV_T_CIMA : k == SDLK_DOWN ? AV_T_BAIXO : AV_T_NADA;
}
static int avVideoLimpo(void) {
  return aberto && !saindo && !mini && ehCanal() && !visivel && !erroFonte &&
         !faixas_aberta() && !episodios_aberto() && !stream_folha_aberta();
}
void player_canal_abriu(void) { if (ehCanal()) esconderControles(); }
int player_canal_limpo(void) { return avVideoLimpo() && !player_carregando(); }
static void avGestoAgir(int tecla, int gesto) {
  if (gesto == AV_G_NADA || !avVideoLimpo()) return;
  if (gesto == AV_G_SEGURO) {
    printf("[livetv] segurou %s\n", tecla == AV_T_OK ? "OK: ultimo canal"
           : tecla == AV_T_CIMA ? "CIMA: canal anterior" : "BAIXO: proximo canal");
    fflush(stdout);
    if (tecla == AV_T_OK) avPedirUltimo();
    else if (!canallista_zap(tecla == AV_T_CIMA ? -1 : 1)) { pedUltimo = 0; pedZap += tecla == AV_T_CIMA ? -1 : 1; }
    return;
  }
  // "Setas no canal" em Ajustes do Guia (O-24): CIMA e BAIXO trocam de canal.
  if (tecla != AV_T_OK && canallista_setas_canal()) { avZap(tecla == AV_T_CIMA ? -1 : 1); return; }
  if (tecla == AV_T_BAIXO) { pedGuia = 1; return; }
  // Os controles sobem sempre com o foco no Pausar, e nao onde ficou.
  if (tecla == AV_T_OK) { botaoAV = avFocoPosAnt = 0; avFocoId = AV_B_PAUSA; }
  soBarra = 0;
  acordar();
}
// `agora` vem do laco logo depois da leitura das teclas (segurar.h): um quadro
// lento nao transforma um toque em segurar.
static void avGestoPasso(Uint32 agora) {
  int t = avGesto.tecla;
  if (!t || avGesto.feito) return;
  if (!avVideoLimpo()) { memset(&avGesto, 0, sizeof avGesto); return; }
  avGestoAgir(t, aovivo_gesto_passo(&avGesto, agora));
}

// Teclas do OSD do canal (CH+/-, azul e BAIXO ja foram tratados antes).
static void avTecla(SDL_Keycode k) {
  int ids[AV_B_N], n = avBotoes(ids);
  int ok = (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE);
  // CANAL QUE NAO ABRIU: a tecla e do modal (Recarregar, Fonte, Guia).
  if (erroFonte) {
    if (k == SDLK_LEFT && avErroFoco > 0) avErroFoco--;
    else if (k == SDLK_RIGHT && avErroFoco < 2) avErroFoco++;
    else if (ok) avAtivar(avErroFoco == 0 ? AV_B_RECARREGAR : avErroFoco == 1 ? AV_B_FONTE : AV_B_GUIA);
    aovivo_erro_foco(avErroFoco);
    return;
  }
  avResolverFoco(ids, n);
  if (!visivel) {
    soBarra = 0;
    acordar();
    return;
  }
  if (avJogoTecla(k, ok)) { acordar(); return; }
  if (ok) {
    int idAlvo = ids[botaoAV];
    avAtivar(idAlvo);
    n = avBotoes(ids);
    avResolverFoco(ids, n);
    acordar();
    return;
  }
  if (k == SDLK_UP) {
    // As repeticoes deste aperto caem no video ja limpo: sem isto, segurar
    // reabriria os controles ou trocaria de canal.
    aovivo_gesto_gastar(&avGesto, AV_T_CIMA, SDL_GetTicks());
    esconderControles();
    return;
  }
  if (k == SDLK_LEFT && botaoAV > 0) {
    botaoAV--;
    avFocoId = ids[botaoAV];
    avFocoPosAnt = botaoAV;
  } else if (k == SDLK_RIGHT && botaoAV < n - 1) {
    botaoAV++;
    avFocoId = ids[botaoAV];
    avFocoPosAnt = botaoAV;
  }
  acordar();
}


// AVANCO. So vale com os controles em pe: cegamente, seta seria um pulo
// invisivel — com os botoes, quem aperta esta olhando para a barra.
//
// TRES COISAS QUE ESTAVAM ERRADAS AQUI, todas relatadas depois de usar:
//
// 1. Passo fixo de 10 s. Segurando a tecla, chegar ao fim de um filme levava
//    centenas de repeticoes. Agora o passo cresce com o tempo segurado.
//
// 2. A barra VOLTAVA sozinha para onde estava. A causa nao era o salto: e que
//    player_atualizar reescreve posSeg com video_pos() a cada quadro, e o
//    comando ao pipeline e adiado 350 ms de proposito (SEEK_REPOUSO_MS, para
//    nao mandar quatro posicoes quando o dono quis uma). No vao entre uma coisa
//    e outra, a posicao real ainda era a antiga e apagava a que o dono acabou
//    de escolher. Enquanto se avanca, quem manda em posSeg e o avanco.
//
// 3. Avancar TOCANDO fazia o icone de carga e o painel piscarem: cada salto
//    mexia no pipeline com o video correndo. Agora o video PAUSA ao comecar o
//    avanco e volta a tocar sozinho ao terminar, se estava tocando — e o
//    pipeline recebe UMA posicao, no fim, em vez de uma por toque.
// LEGENDA TEMPORARIA (legtemp.h): sem legenda ligada, ela aparece sozinha ao
// mutar e ao voltar alguns segundos, e some quando o motivo acaba. A regra e
// de legtemp.c; quem liga, escolhe a faixa e desliga e faixas.c.
static void legTempAplicar(int acao) {
  if (acao == LEGTEMP_LIGAR) legTempPendente = 1;
  else if (acao == LEGTEMP_DESLIGAR) { legTempPendente = 0; faixas_legenda_temporaria(0, ""); }
}
static void legTempZerar(void) {
  legTempAplicar(LEGTEMP_DESLIGAR);
  legtemp_zerar(&legTemp);
  legTempPendente = 0;
  legTempMudoEm = 0;
}
static void legTempBusca(double de, double para) {
  if (de != para && ajustes_legenda_temporaria() && comVideo && !ehCanal())
    legTempAplicar(legtemp_busca(&legTemp, de, para));
}
static void legTempQuadro(Uint32 agora) {
  if (!ajustes_legenda_temporaria() || !comVideo || ehCanal()) {
    if (legTemp.motivos || legTemp.longa || legTempPendente) legTempZerar();
    return;
  }
#ifdef NV_ANDROID
  if ((Sint32)(agora - legTempMudoEm) >= 0) {
    legTempMudoEm = agora + 500u;
    legTempAplicar(legtemp_mudo(&legTemp, video_mudo()));
  }
#else
  (void)agora; (void)legTempMudoEm;
#endif
  if (!scrubbing && video_pronto()) legTempAplicar(legtemp_quadro(&legTemp, video_pos()));
  if (!scrubbing && legTempPendente && !legendasui_slot_identidade(1)[0] &&
      faixas_legenda_temporaria(1, idioma_iso(ajustes_idioma())) != 0)
    legTempPendente = 0;
}

static void recuarAutomatico(double de, double para) {
  if (!isfinite(de) || !isfinite(para) || para >= de) return;
  intro_auto_recuar(de, para);
  creditosauto_recuar(&creditosAuto, de, para);
  posplay_recuar();
}

// Busca do dono: se substitui uma busca de creditosAuto ainda armada, desarma.
static void buscarUsuario(double alvo) {
  (void)pfIntervir();
  pfDevolver = 0;   // ha destino
  if (comVideo && !ehCanal() && !strstr(video_url_atual(), "://127.0.0.1") && !strstr(video_url_atual(), "://localhost"))
    if (!xtream_url_limitada(video_url_atual())) seekprobe_iniciar(video_url_atual(), video_cabecalhos());   // #557: own proxies handle Range
  creditosauto_destino(&creditosAuto, alvo);
  if (juntos_ao_buscar(alvo)) return;
  buscarConfirmado(alvo);
#ifdef NV_TPK
  vooAtivo = 1; vooAlvo = alvo; vooDesde = SDL_GetTicks(); vooLivreEm = vooRetryEm = 0;
  vooTentativas = 0; vooFalhas = video_busca_falhas(); vooGer = fonteAcaoGeracao;
#endif
}

#ifdef NV_TPK
// Once per frame, before the position is read: follow the seek in flight
// until the TV confirms it, retry a refused one (0.5 / 1.5 / 3 s, like the
// webOS seekretry) and only then tell the person it failed.
static void vooPasso(Uint32 agora) {
  unsigned f;
  double p;
  if (!vooAtivo) return;
  if (vooGer != fonteAcaoGeracao || !comVideo) {
    printf("[seek] in-flight seek dropped (source changed)\n"); fflush(stdout);
    vooAtivo = 0; vooRetryEm = 0;
    return;
  }
  f = video_busca_falhas();
  if (f != vooFalhas) {
    vooFalhas = f;
    if (vooTentativas < NV_SEEK_MAX) {
      vooTentativas++;
      vooRetryEm = (agora + nv_seek_espera_ms(vooTentativas)) | 1u;
      printf("[seek] retry %d/%d in %u ms (TV refused the seek to %.1f)\n", vooTentativas, NV_SEEK_MAX,
             nv_seek_espera_ms(vooTentativas), vooAlvo);
      fflush(stdout);
    } else {
      printf("[seek] failed: TV refused the seek to %.1f %d times, staying at %.1f\n", vooAlvo,
             NV_SEEK_MAX + 1, video_pos());
      fflush(stdout);
      player_toast_ex(i18n("Não foi possível pular para esse ponto. Seguindo daqui."), 5000u, "aj_triangle-alert", PLR_TOM_FALHA);
      vooDesistiu = 1;
      vooAtivo = 0; vooRetryEm = 0;
      return;
    }
  }
  if (vooRetryEm) {
    if ((Sint32)(agora - vooRetryEm) < 0) return;   // signed: see vooDecorrido
    vooRetryEm = 0; vooLivreEm = 0;
    printf("[seek] retry sent target=%.1f\n", vooAlvo); fflush(stdout);
    video_buscar(vooAlvo);
    return;
  }
  if (video_busca_em_voo()) {
    vooLivreEm = 0;
    if (vooDecorrido(agora, vooDesde) > VOO_PRAZO_MS) {
      printf("[seek] gave up waiting: no confirmation in %u ms, staying at %.1f\n", VOO_PRAZO_MS, video_pos());
      fflush(stdout);
      player_toast_ex(i18n("Não foi possível pular para esse ponto. Seguindo daqui."), 5000u, "aj_triangle-alert", PLR_TOM_FALHA);
      vooDesistiu = 1;
      vooAtivo = 0;
    }
    return;
  }
  if (!vooLivreEm) vooLivreEm = agora | 1u;
  p = video_pos();
  if (fabs(p - vooAlvo) < VOO_PERTO_S || vooDecorrido(agora, vooLivreEm) >= VOO_LIVRE_MS) {
    vooAtivo = 0;
  }
}
#endif

static void iniciarSalto(int toque) {
  novoSaltoPrevia();
#if defined(NV_ANDROID) || defined(NV_WEBOS) || defined(NV_TPK)
  memset(&seekPreviewAudit, 0, sizeof seekPreviewAudit);
#endif
  double base = pfIntervir();
  scrubInicio = base >= 0.0 ? base : comVideo ? video_pos() : posSeg;
  if (base >= 0.0) posSeg = (float)base;
#ifdef NV_TPK
  // A seek still in flight: start from where the person sent it, not from the
  // stale position the TV is still reporting (the second half of the bug).
  if (vooAtivo) { scrubInicio = vooAlvo; posSeg = (float)scrubInicio; }
#endif
  seekgesto_zerar(&gesto);
  scrubToque = toque;
  scrubbing = 1;
  scrubPassos = 0;
  scrubSoFrente = 1;
  scrubPicoVel = scrubMaiorSalto = 0.0f;
  scrubTocava = tocando || retomandoSalto;
  pausao_fechar();
  if (tocando && comVideo) { video_pausar(1); tocando = 0; }
  posplay_busca_usuario();
}

/* `quando`: the key event's own SDL timestamp (0 = unknown). A press handled
 * after a main-thread stall keeps the time it was pressed, so the queued
 * repeats don't read as a fast remote (seekgesto.h, owner 23/11/2026). */
static void saltar(int dir, int repeticao, Uint32 quando) {
  // Steps for the [parado] watchdog (owner 28/11, log 6: 1.2 s frozen at a scrub's first press).
  NV_PASSO("player: seek press");
  if (!scrubbing) { iniciarSalto(0); NV_PASSO("player: seek press, scrub started"); }
  (void)repeticao;   // seekgesto tells a repeat from a tap by the key times
  scrubToque = 0;
  scrubDir = dir;
  if (dir < 0) scrubSoFrente = 0;
  Uint32 agora = SDL_GetTicks();
  { const SeekParams *sp = &seekPar;
    /* Older than 2 s or ahead of the clock: not a usable stamp. */
    Uint32 t = quando && (Sint32)(agora - quando) >= 0 && agora - quando < 2000u ? quando : agora;
    float s = seekgesto_tecla(&gesto, sp, dir, t, duracaoSeg, NULL);
    scrubUltimo = agora;
    if (s != 0.0f) {
      double de = posSeg;
      if (fabsf(s) > scrubMaiorSalto) scrubMaiorSalto = fabsf(s);
      scrubPassos++;
      posSeg = anim_clamp(posSeg + s, barraMin(), barraMax());
      recuarAutomatico(de, posSeg);
    } }
  NV_PASSO("player: after the seek press");
}

// The card a scrub from `inicio` starts on (seekencaixe_base).
static double cartaoDe(double inicio) {
  double meia = SEEKENCAIXE_GRADE_S * 0.5;
  return seekencaixe_base(inicio, seekr_encaixe(inicio, inicio - meia, inicio + meia));
}

// Where a seek to t from `inicio` lands (seekencaixe.h, owner 28/11): the
// nearest made thumbnail on the side t moved to (a forward seek never lands
// back on its start), or the 10 s mark while none is made near. Only in this
// file's own range (another part of a whole-film bar keeps its point).
// The keyframe time of the picture last drawn in the centre card (-1 none): logged with the landing.
static double centroCue = -1.0;
// `piso`: the least distance from the start, SEEKENCAIXE_MIN_S for remote
// presses (owner 28/11: a press never moves under 10 s), 0.5 for the pointer.
// Remote presses measure that distance from the card the scrub starts on
// (seekencaixe_base, owner 28/11 log 5), not from the playhead: one press =
// one card, never a skipped thumbnail.
static double encaixarBusca(double t, double inicio, double piso) {
  double de, ate, ref = inicio;
  if (!comVideo || ehCanal() || duracaoSeg <= 0.0f || t < 0.0 || t > duracaoSeg) return t;
  if (piso >= SEEKENCAIXE_MIN_S) ref = cartaoDe(inicio);
  seekencaixe_faixa_ref(t, inicio, ref, piso, 0.0, duracaoSeg, &de, &ate);
  return seekencaixe_ponto_em(t, seekr_encaixe(t, de, ate), de, ate, 0.0, duracaoSeg);
}

// HOLD THE LANDING PICTURE (owner 28/11, logs 5-6): from a grid landing's
// seek until the video plays past its target, the landing tile fills the
// video hole instead of the old frame (capaPouso). seguraTile -1 = none.
static int buscaEmVoo(void) {
#ifdef NV_TPK
  return video_busca_em_voo();
#else
  return 0;   // LG / Android: no in-flight signal; buffering and the position decide
#endif
}
static double seguraTile = -1.0, seguraAlvo = -1.0;
static Uint32 seguraEm;
static void segurarPouso(double pouso, double alvo) {
  seguraTile = pouso; seguraAlvo = alvo; seguraEm = SDL_GetTicks();
}
static double pisoScrub(void) { return scrubToque ? 0.5 : SEEKENCAIXE_MIN_S; }
// 1 = remote presses that came back to the start (back then forward): no seek (owner 28/11, log 4).
// Near the card it started on counts too (seekencaixe_parado_card, owner 28/11, log 6).
static int scrubParado(double t) {
  return !scrubToque && seekencaixe_parado_card(t, scrubInicio, cartaoDe(scrubInicio));
}

// 1 = this scrub is the 1:27 intro skip so far (.tpk presses): its point stays exact.
static int scrubIntro(double t) {
  return !scrubToque && seekencaixe_abertura(scrubSoFrente, scrubPassos, scrubPicoVel > 0.0f, scrubInicio, t);
}

// What the cards show and the seek commits: where raw point t lands now.
static double pousoScrub(double t) {
  if (!scrubbing) return t;                    // committed: posSeg already is the landing
  if (scrubParado(t)) return scrubInicio;      // back at the start: nothing moves
  return scrubIntro(t) ? t : encaixarBusca(t, scrubInicio, pisoScrub());
}

// Where the NEXT press in the scrub's direction lands (the faded card past the
// side card, owner 28/11), *dir its side; -1 when no press has set a step yet.
static PLR_MAYBE_UNUSED double proximoPouso(int *dir) {
  double cru;
  if (!scrubbing || scrubToque || !gesto.ativo || gesto.passo <= 0.0f || !gesto.dir) return -1.0;
  *dir = gesto.dir;
  cru = anim_clamp((float)(posSeg + gesto.dir * gesto.passo), barraMin(), barraMax());
  if (seekencaixe_abertura(scrubSoFrente && gesto.dir > 0, scrubPassos + 1, scrubPicoVel > 0.0f, scrubInicio, cru))
    return cru;                                 // the 5th press of the intro skip: exact
  return encaixarBusca(cru, scrubInicio, SEEKENCAIXE_MIN_S);
}

// Fim do avanco: manda a posicao escolhida e devolve o estado de antes.
static void cancelarSalto(void) {
  if (!scrubbing) return;
  posSeg = posVis = (float)scrubInicio;
  posVisV = 0.0f;
  posVisSolto = 0;
  scrubUltimo = 0;
  scrubbing = scrubToque = scrubPassos = scrubDir = 0;
  seekr_ocioso();
  if (scrubTocava && !juntos_no_player()) {
    video_pausar(0);
    tocando = 1;
  }
  scrubTocava = 0;
  scrubInicio = 0.0;
  pfDesfeita();
}

// `capitulo`: OK on a chapter. Its start is the point asked for: no thumbnail
// alignment, no "back at the start", no 10 s grid, no lead, no landing hold.
static void terminarSaltoEm(int capitulo) {
  if (!scrubbing) return;
  // The landing follows the shown thumbnail (#1044): once the preview moved the
  // target to its frame, the 10 s grid and its lead do not move it again.
  int noQuadro = 0;
#ifdef NV_ANDROID
  double cursorTarget = posSeg;
  if (!seekr_provedor_e(miniatura_provedor()) || !miniatura_direto()) seekPreviewAudit.direct = 0;
  double pictureTarget = capitulo ? cursorTarget :
                         seekpreview_confirmar(&seekPreviewAudit, cursorTarget, duracaoSeg,
                                               fonteAcaoGeracao, SDL_GetTicks());
  if (pictureTarget != cursorTarget) {
    posSeg = (float)pictureTarget;
    posVis = posSeg; posVisV = 0.0f; posVisSolto = 0; noQuadro = 1;
    printf("[seek-audit] align cursorMs=%.0f pictureMs=%.0f deltaMs=%.0f\n",
           cursorTarget * 1000.0, pictureTarget * 1000.0, (pictureTarget - cursorTarget) * 1000.0);
  }
  printf("[seek-audit] commit targetMs=%.0f visualMs=%.0f previewShown=%d previewCursorMs=%.0f previewPtsMs=%.0f previewAgeMs=%u stale=%d sameSource=%d\n",
         posSeg * 1000.0, posVis * 1000.0, seekPreviewAudit.shown,
         seekPreviewAudit.cursor * 1000.0, seekPreviewAudit.pts * 1000.0,
         seekPreviewAudit.shown ? SDL_GetTicks() - seekPreviewAudit.when : 0,
         seekPreviewAudit.stale, seekPreviewAudit.generation == fonteAcaoGeracao);
  fflush(stdout);
#elif defined(NV_WEBOS) || defined(NV_TPK)
  if (comVideo && !scrubToque && !capFoco && !juntos_ativo() && video_pronto() &&
      ajustes_seekr_habilitado() && seekr_provedor_e(miniatura_provedor()) && miniatura_direto()) {
    double alvo = seekpreview_confirmar_tv(&seekPreviewAudit, posSeg, scrubInicio, duracaoSeg,
                                          fonteAcaoGeracao, SDL_GetTicks());
    if (isfinite(alvo) && alvo != posSeg) {
      posSeg = posVis = (float)alvo; posVisV = 0.0f; posVisSolto = 0; noQuadro = 1;
      recuarAutomatico(scrubInicio, posSeg);
    }
  }
#endif
  scrubbing = 0;
  // No toque, o gesto inteiro decide a direcao. Ajustar um destino adiantado
  // alguns segundos para tras nao e pedir para rever o episodio.
  if (scrubToque) recuarAutomatico(scrubInicio, posSeg);
  retomandoSalto = scrubTocava;
  pausao_fechar();
  seekr_ocioso();   // solta a folha decodificada (~22 MB), fica o JPEG
  // Com a sala aberta o seek e da sala: o motor busca aqui e o play volta pelo
  // relogio comum (play agendado), nao pelo estado de antes do avanco.
  if (comVideo && juntos_ao_buscar(posSeg)) {
    pfDevolver = 0;
    legTempBusca(scrubInicio, posSeg);
    retomandoSalto = 0;
    return;
  }
  printf("[seek] scrub: %d presses (%d jumps), glide %s (peak %.0f s/s), largest jump %.1f s, from %.1f to %.1f s\n",
         gesto.contadas, scrubPassos, scrubPicoVel > 0.0f ? "yes" : "no", scrubPicoVel, scrubMaiorSalto,
         scrubInicio, (double)posSeg);
  fflush(stdout);
  seekgesto_zerar(&gesto);   // the memory lives until the commit
  if (comVideo && !capitulo && !saltoOutraParte(posSeg) && scrubParado(posSeg)) {
    // Back where it started (back then forward): no seek, no reload (owner 28/11, log 4).
    printf("[seek] landing: none (back at the start %.2f s, raw %.1f)\n", scrubInicio, (double)posSeg);
    fflush(stdout);
    posSeg = (float)scrubInicio;
    if (scrubTocava) { video_pausar(0); tocando = 1; }
    scrubToque = 0; scrubInicio = 0.0;
    pfDesfeita();
    return;
  }
  int pousoGrade = 0;
  if (comVideo && noQuadro && !saltoOutraParte(posSeg)) {
    printf("[seek] landing: %.2f s (thumbnail frame, exact, start %.2f)\n", (double)posSeg, scrubInicio);
    fflush(stdout);
  } else if (comVideo && !capitulo && !saltoOutraParte(posSeg)) {
    double cru = posSeg;
    int intro;
    intro = scrubIntro(posSeg);
    if (!intro) { posSeg = (float)encaixarBusca(posSeg, scrubInicio, pisoScrub()); pousoGrade = 1; }
    { double base = cartaoDe(scrubInicio);
      printf("[seek] landing: %.2f s (%s, raw %.1f, start %.2f, start card %.2f, moved %+.2f s, centre card %.2f)\n",
             (double)posSeg, intro ? "intro skip, exact" : "10 s grid", cru, scrubInicio, base,
             (double)posSeg - scrubInicio, centroCue); }
    fflush(stdout);
  }
  if (comVideo && saltoOutraParte(posSeg)) {
    if (scrubTocava) { video_pausar(0); tocando = 1; }
  } else if (comVideo) {
    posSeg = anim_clamp(posSeg, 0.0f, duracaoSeg);
    legTempBusca(scrubInicio, posSeg);
    if (posSeg >= scrubInicio) creditosauto_buscar(&creditosAuto, posSeg);
    // A grid landing is sought SEEKENCAIXE_LEAD_S before its tile and the tile
    // is held on screen until the video plays (owner 28/11, log 6).
    // Lead per player (owner 28/11, log 10): Samsung's converter 0.5 s; Samsung's
    // own player and LG's none (they start a seek at a keyframe and the tile is
    // one: tile - lead started at the keyframe before); Android (Media3 seeks
    // exactly) 0.2 s.
    if (pousoGrade) {
      double pouso = posSeg, lead = SEEKENCAIXE_LEAD_S;
#if defined(NV_TPK)
      if (!video_tpk_convertendo()) lead = 0.0;
#elif defined(NV_ANDROID)
      lead = SEEKENCAIXE_LEAD_ANDROID_S;
#else
      lead = 0.0;
#endif
      posSeg = (float)fmax(0.0, pouso - lead);
      if (scrubTocava) segurarPouso(pouso, posSeg);   // paused: the TV shows the new frame itself
    }
    buscarUsuario(posSeg);
    if (scrubTocava) { video_pausar(0); tocando = 1; }
  }
  scrubToque = 0; scrubInicio = 0.0;
}
static void terminarSalto(void) { terminarSaltoEm(0); }

static int ativarBotao(int i, int repetiu) {
  if (!aberto || saindo || !transporteHabilitado(i)) return 0;
  if (osdRevela()) {
    if (repetiu) return 0;
    osdnPressao = SDL_GetTicks();
    osdnPressionado = i;
  }
  return ativarAcaoInterna(i, repetiu);
}
// O salto de "Assistir do comeco", tambem o do desfazer a retomada.
static void saltarParaPonto(double de, double alvo, int retomar) {
  posplay_busca_usuario();
  recuarAutomatico(de, alvo);
  scrubbing = scrubToque = scrubTocava = 0; scrubInicio = 0.0;
  legTempZerar();
  if (retomar && !juntos_no_player()) retomandoSalto = 1;
  pausao_fechar(); seekr_ocioso();
  posSeg = posVis = (float)alvo; posVisV = 0.0f; posVisSolto = 0;
  retomarPct = 0; retomarFonteSeg = -1.0; retomadaAplicada = 1;
  pfCancelar(); pfContinuar();
  relogio_zerar(&relLeg); velmed_zerar(&velMed);
  assistidoAmostra = 0; eofDesde = -1.0;
  buscarUsuario(alvo);
  if (retomar && !juntos_no_player()) { video_pausar(0); tocando = 1; }
}

// --- DESFAZER A RETOMADA ------------------------------------------------------
static char desfazerChave[48], desfazerTexto[160];

// Chamado no ramo que retoma sem perguntar, com o ponto que vai ser aplicado.
static void desfazerArmar(double ponto, double dur) {
  const CatItem *c = item();
  ProgRegistro r;
  double daqui = 0.0;
  int serie, concluido = ajustes_cw_concluido();
  desfazer.estado = 1; desfazer.ponto = ponto; desfazer.daqui = 0.0;
  desfazerChave[0] = 0;
  if (!c || sessaoRewatch) return;
  if (concluido <= 0) concluido = 90;
  serie = !strcmp(c->tipo, "series");
  prog_chave(desfazerChave, sizeof desfazerChave, c->imdb, serie ? epT : 0, serie ? epE : 0);
  // So quando o ponto retomado E o que veio de fora e o daqui ainda vale.
  if (prog_anterior(desfazerChave, &daqui, NULL) && prog_por_chave(desfazerChave, &r) &&
      fabs(r.posSeg - ponto) <= 5.0 && fabs(daqui - ponto) >= 60.0 &&
      daqui > PLAYER_RETOMAR_MIN_SEG && daqui < dur && daqui * 100.0 / dur < concluido)
    desfazer.daqui = daqui;
}

// O que passa por cima da oferta: com isto na tela o OK nao e dela.
static int desfazerCoberto(void) {
  return retomarDialogo || contribDialogo || nesteAberto || perdiAberto || cenasAberto || aspIlha.ativa ||
         opcoesAberta() || central_aberta() || stream_folha_aberta() || faixas_aberta() || episodios_aberto() ||
         posplay_visivel() || partescartao_visivel() || reacao_p5c_ativa() || pausao_visivel() ||
         dvtela_ativa() || addonguia_aberto() || trechoPulavel(NULL);
}

static int desfazerNoAr(Uint32 agora) {
  return desfazer.estado == 2 && (int)(desfazer.ate - agora) > 0 && toastAte <= agora && !visivel &&
         !scrubbing && aberto && !saindo && !erroFonte && !desfazerCoberto();
}

// Por quadro: so entra com a imagem tocando no ponto; sai no prazo ou quando
// outra coisa toma a tela. Falha e duracao tem prioridade e ela nao volta.
static void desfazerPasso(Uint32 agora) {
  if (!desfazer.estado) return;
  if (!aberto || saindo || mini || erroFonte || durDivDialogo || outroCorteDialogo || juntos_no_player() ||
      (durFonteAcaoAte && durFonteAcaoAte == toastAte && toastAte > agora) ||
      (toastAte > agora && (toastCor == PLR_TOM_LIMITE || toastCor == PLR_TOM_FALHA))) {
    desfazerLargar();
    return;
  }
  if (desfazer.estado == 2) {
    if (!desfazerNoAr(agora)) desfazerLargar();
    return;
  }
  if (!retomadaAplicada || !tocando || player_carregando() || !video_pronto() || video_bufferando_ms() ||
      scrubbing || toastAte > agora || desfazerCoberto() || fabs(video_pos() - desfazer.ponto) > 30.0)
    return;
  // Os controles que a primeira imagem acorda saem: a oferta fica sozinha.
  if (visivel) esconderControles();
  desfazer.estado = 2; desfazer.nao = 1;
  // Cursor que ja andava no video: sem isto ele nunca mais o refocaria.
  ponteiro_esquecer_foco();
  desfazer.ate = agora + DESFAZER_MS;
}

static void desfazerAceitar(void) {
  double alvo = desfazer.daqui, guardado = desfazer.ponto, de;
  char a[32], g[32], msg[200];
  if (recuperacaoSemVideo()) return;
  desfazerLargar();
  de = video_pos();
  if (!isfinite(de)) de = posSeg;
  if (alvo > 0.0) prog_anterior_esquecer(desfazerChave);
  recomecarNaSessao();   // o ponto retomado fica guardado
  saltarParaPonto(de, alvo, 0);
  plrui_tempo(g, sizeof g, guardado);
  if (alvo > 0.0) {
    plrui_tempo(a, sizeof a, alvo);
    snprintf(msg, sizeof msg, i18n("Em %s. O ponto em %s continua guardado."), a, g);
  } else snprintf(msg, sizeof msg, i18n("Do início. O ponto em %s continua guardado."), g);
  player_toast_ex(msg, 4000, "aj_undo-2", PLR_TOM_FEITO);
}
static void desfazerPonteiro(int a, int b) {
  (void)a; (void)b;
  if (desfazerNoAr(SDL_GetTicks())) desfazerAceitar();
}

// O aviso de um botao (o mesmo bloco de corpoDurFonte).
static void corpoDesfazer(GfxRect r, float a, void *u) {
  float x = r.x + 28, y = r.y + 12, w;
  char rot[96], t[32], apoio[160];
  (void)u;
  plrui_tempo(t, sizeof t, desfazer.daqui > 0.0 ? desfazer.daqui : desfazer.ponto);
  if (desfazer.daqui > 0.0) {
    snprintf(rot, sizeof rot, i18n("Voltar a %s (OK)"), t);
    snprintf(apoio, sizeof apoio, "%s", i18n("Foi onde você parou nesta TV."));
  } else {
    snprintf(rot, sizeof rot, "%s", i18n("Voltar ao início (OK)"));
    snprintf(apoio, sizeof apoio, i18n("O ponto em %s continua guardado."), t);
  }
  w = plrui_botao_video(x, y, rot, "aj_undo-2", 1, a);
  {
    static const int cores[][3] = { { 158, 157, 155 }, { GFX_TOK_BYTES(NV_C_GLASS_FG) } };
    const int *cor = cores[layout_tv_ativo() && ajustes_vidro()];
    txt_bloco_corta(TXT_ILHA_TEXTO, apoio, cor[0], cor[1], cor[2], x + w + 20, y + 16, r.w - (x - r.x) - w - 48, 30.0f, a, 1);
  }
  if (a > .9f && desfazer.estado == 2)
    ponteiro_alvo(x, y, w, 60, NULL, desfazerPonteiro, 0, 0);
}

#ifdef NV_SHOT_HOOKS
// Testes: 1 = a oferta esta no ar e o OK e dela.
int player_shot_desfazer(double *ponto, double *daqui) {
  if (ponto) *ponto = desfazer.ponto;
  if (daqui) *daqui = desfazer.daqui;
  return desfazerNoAr(SDL_GetTicks());
}
// Testes: o cursor passando pelo video (0) ou o clique no botao da oferta (1).
static void ponteiroAcordar(int a, int b);
void player_shot_ponteiro(int clique) { if (clique) desfazerPonteiro(0, 0); else ponteiroAcordar(0, 0); }
#endif

static int ativarAcaoInterna(int i, int repetiu) {
  if (!aberto || saindo) return 0;
  // Uma abertura rapida pode devolver o foco ao Play antes do OK ser solto.
  // So uma confirmacao nova pode aciona-lo depois de trocar de episodio.
  if (repetiu && confirmacaoTransporteRetida) return 0;
  switch (i) {
    case PLR_PARTE_ANT:
    case PLR_PARTE_PROX:
      if (repetiu || confirmacaoTransporteRetida || pedParte) return 0;
      pedParte = i == PLR_PARTE_ANT ? -1 : 1;
      confirmacaoTransporteRetida = 1;
      posplay_troca_manual();
      return 1;
    case PLR_PROXIMO: {
      Uint32 agora = SDL_GetTicks();
      const CatEp *ep;
      char alvo[64];
      if (repetiu || trocaEpisodio ||
          (episodioPedidoMarcado && agora - episodioPedidoEm < 400u)) return 0;
      ep = player_proximo_episodio();
      if (!ep || ep->temporada < 0 || ep->episodio <= 0 ||
          !cat_id_stream(idxAtual(), ep->temporada, ep->episodio, alvo, sizeof alvo) || !alvo[0]) return 0;
      // Copiar os numeros agora: a lista do catalogo pode ser republicada.
      // Nao aprender creditos nem marcar o episodio atual como terminado.
      pedProxT = ep->temporada; pedProxE = ep->episodio;
      trocaEpisodio = episodioPedidoMarcado = 1; episodioPedidoEm = agora;
      confirmacaoTransporteRetida = 1;
      posplay_troca_manual();
      return 1;
    }
    case PLR_REINICIAR: {
      if (recuperacaoSemVideo()) return 0;
      // A held OK (including firmware repeat=0) restarts only once. This is
      // a user seek: preserve pause, tracks, opening policy and current URL.
      double de = video_pos();
      int retomar = scrubbing && scrubTocava;
      if (repetiu || confirmacaoTransporteRetida) return 0;
      if (!isfinite(de)) de = posSeg;
      recomecarNaSessao();   // antes da busca: o ponto salvo fica protegido
      saltarParaPonto(de, 0.0, retomar);
      confirmacaoTransporteRetida = 1;
      return 1;
    }
    case PLR_PLAY: alternarTocando(); break;
    case PLR_ASPECTO: player_aspecto_ciclar(); break;
    case PLR_CC: pedFaixas = 2; printf("[player] OK on Subtitles: the subtitle sheet\n"); fflush(stdout); break;
    case PLR_AUDIO: pedFaixas = 1; printf("[player] OK on Audio: the audio sheet\n"); fflush(stdout); break;
    case PLR_OPTIONS: if (repetiu) return 0; opcoesAbrir(1, 0); break;
    case PLR_JUNTOS: juntosui_abrir_convidar_player(); break;
    case PLR_FONTES: pedFontes = 1; break;
    case PLR_NESTE: if (!ehCanal() && epT >= 0 && epE > 0) { nesteAberto = 1; nesteT = epT; nesteE = epE; mtvAbriu(); } break;
    case PLR_MARCAR: if (!repetiu) pedMarcarCena = 1; break;
    case PLR_PERDI: perdiAbrir(); break;
    case PLR_EPISODIOS:
      if (ehCanal()) pedGuia = 1;
      else if (epE > 0) episodios_abrir(idxAtual(), epT, epE);
      else posplay_abrir_relacionados(idxAtual());
      break;
    default: return 0;
  }
  if (!repetiu) confirmacaoTransporteRetida = 0;
  return 1;
}

// Watch Together: o motor da sala manda no player por aqui, para o estado que
// o OSD mostra (tocando, posSeg) andar junto com o video.
int player_juntos_preparado(void) {
  return aberto && comVideo && video_pronto() && retomadaAplicada && !erroFonte;
}
void player_pausar(int pausado) {
  if (!aberto || saindo) return;
  if (pausado) { pausarPeloApp(); return; }
  if (tocando || pfSegurando) return;   // a espera ja termina tocando
  alternarTocando();
}
void player_bloquear_pausa_quadro(void) { bloquearPausaQuadro = 1; }

// --- CENAS MARCADAS NA ILHA DO RELOGIO --------------------------------------
#define CENAS_UI_W     640.0f
#define CENAS_VISIVEIS   6
static int  cenasSel, cenasAcao, cenasT, cenasE;
static char cenasImdb[sizeof(((CatItem *)0)->imdb)], cenasSubDir[24];

static int cenasDoTituloAtual(MarcaCena *out, int max) {
  const CatItem *c = item();
  if (ehCanal() || !c || !c->imdb[0]) return 0;
  return cenas_listar_titulo(c->imdb, epE > 0 ? epT : 0, epE > 0 ? epE : 0, out, max);
}

static int cenasMarcasBarra(float *out, int max, double off, double tot, int *total, int *perto) {
  MarcaCena m[MARCACENA_MAX];
  int n = cenasDoTituloAtual(m, MARCACENA_MAX), nm = 0;
  if (total) *total = n;
  if (perto) {
    const CatItem *c = item();
    *perto = (!ehCanal() && c && c->imdb[0])
           ? cenas_tem_perto(c->imdb, epE > 0 ? epT : 0, epE > 0 ? epE : 0, (int)(off + posSeg))
           : 0;
  }
  if (!out || max <= 0 || tot <= 0.5) return 0;
  // `off` e a origem da barra no eixo da marca: marcas guardam o segundo do
  // filme inteiro; a barra da parte comeca em bOff e a do filme em 0.
  for (int i = 0; i < n && nm < max; i++) {
    float f = (float)(((double)m[i].seg - off) / tot);
    if (f > 0.0f && f < 1.0f) out[nm++] = f;
  }
  return nm;
}

static void cenasAbrirLista(void) {
  const CatItem *c = item();
  int n = cenasDoTituloAtual(NULL, 0);
  if (n <= 0 || !c || !c->imdb[0]) return;
  perdiFechar();
  nesteAberto = 0;
  cenasAberto = 1;
  mtvAbriu();
  pedCenasExec = 0;
  cenasSel = 0;
  cenasAcao = 0;
  cenasT = epT;
  cenasE = epE;
  snprintf(cenasImdb, sizeof cenasImdb, "%s", c->imdb);
}

static void cenasPular(const MarcaCena *m) {
  double de = posSeg, alvo;
  char t[16];
  if (!m || recuperacaoSemVideo()) return;
  alvo = (double)m->seg;
  cenasAberto = 0;
  pausao_dispensar();
  if (scrubbing) terminarSalto();
  // Filme em partes: o segundo gravado e do FILME inteiro. Uma marca de outra
  // parte pede a troca de arquivo do mesmo jeito que o avanco na barra
  // (vigiarPartes no app consome player_pediu_salto_parte); na parte que toca,
  // o alvo volta a ser relativo ao arquivo.
  if (comVideo) {
    double off, tot;
    if (barraFilme(&off, &tot)) {
      int k = -1;
      double p = 0.0;
      if (partes_barra_achar(alvo, duracaoSeg, &k, &p)) {
        if (k != partes_sessao_indice()) {
          if (pedSaltoK < 0) ialegtrad_invalidar();
          pedSaltoK = k; pedSaltoPos = p;
          parcialSeek = PLR_PARCIAL_SEEK_S;
          posSeg = posVis = anim_clamp((float)(alvo - off), 0.0f, duracaoSeg);
          posVisV = 0.0f; posVisSolto = 0;
          marcacena_tempo(m->seg, t, sizeof t);
          snprintf(toastTexto, sizeof toastTexto, "%s · %s", i18n("Ir para"), t);
          snprintf(toastIcone, sizeof toastIcone, "pl_star-f");
          toastCor = 0;
          toastAte = SDL_GetTicks() + 2200u;
          return;
        }
        alvo = p;
      }
    }
  }
  if (duracaoSeg > 1.0f && alvo >= (double)duracaoSeg) alvo = (double)duracaoSeg - 1.0;
  if (alvo < 0.0) alvo = 0.0;
  recuarAutomatico(de, alvo);
  posSeg = posVis = posVisV = (float)alvo;
  posVisSolto = 0;
  if (comVideo) {
    legTempBusca(de, alvo);
    parcialSeek = PLR_PARCIAL_SEEK_S;
    buscarUsuario(alvo);
  }
  marcacena_tempo(m->seg, t, sizeof t);
  snprintf(toastTexto, sizeof toastTexto, "%s · %s", i18n("Ir para"), t);
  snprintf(toastIcone, sizeof toastIcone, "pl_star-f");
  toastCor = 0;
  toastAte = SDL_GetTicks() + 2200u;
}

static void cenasAcaoExecutar(int idx, int acao) {
  MarcaCena m[MARCACENA_MAX];
  int n = cenasDoTituloAtual(m, MARCACENA_MAX);
  if (idx < 0 || idx >= n) { cenasAberto = 0; return; }
  if (acao == 0) {
    cenasPular(&m[idx]);
  } else if (acao == 1) {
    if (cenas_enviar_marca(&m[idx])) {
      cenasAberto = 0;
      pausao_dispensar();
      pausarPeloApp();
    }
  } else if (acao == 2) {
    cenas_remover(m[idx].id, m[idx].temporada, m[idx].episodio, m[idx].seg);
    n = cenasDoTituloAtual(m, MARCACENA_MAX);
    if (n <= 0) { cenasAberto = 0; return; }
    if (cenasSel >= n) cenasSel = n - 1;
    cenasAcao = 0;
  }
}

static void ponteiroCenasFocar(int idx, int acao) {
  cenasSel = idx;
  if (acao >= 0 && acao <= 2) cenasAcao = acao;
}
static void ponteiroCenasAtivar(int idx, int acao) {
  cenasSel = idx;
  cenasAcao = (acao >= 0 && acao <= 2) ? acao : 0;
  pedCenasExec = 1;
}

static float cenasAltura(void) {
  int n = cenasDoTituloAtual(NULL, 0);
  int vis = n < CENAS_VISIVEIS ? n : CENAS_VISIVEIS;
  if (vis < 1) vis = 1;
  return 16.0f + (float)vis * 54.0f + (float)(vis - 1) * 6.0f + 12.0f + 28.0f + 26.0f;
}

static void corpoCenas(GfxRect r, float a, void *u) {
  MarcaCena m[MARCACENA_MAX];
  int n = cenasDoTituloAtual(m, MARCACENA_MAX), vis, ini = 0, i;
  float x = r.x + 28.0f, w = r.w - 56.0f, y = r.y + 16.0f;
  (void)u;
  if (n <= 0) return;
  if (cenasSel < 0) cenasSel = 0;
  if (cenasSel >= n) cenasSel = n - 1;
  vis = n < CENAS_VISIVEIS ? n : CENAS_VISIVEIS;
  if (n > vis) {
    ini = cenasSel - vis / 2;
    if (ini < 0) ini = 0;
    if (ini + vis > n) ini = n - vis;
  }
  static PlrRola rola;
  const float rowH = 54.0f, passo = rowH + 6.0f, yLista = y;
  float pos = plrRola(&rola, (float)ini * passo);
  int rolando = fabsf(pos - (float)ini * passo) > 0.5f;
  GfxRecorteAnt recRol = {0};
  if (rolando) recRol = plrRecorte((GfxRect){ x - 4.0f, yLista - 4.0f, w + 8.0f, (float)vis * passo + 2.0f });
  for (i = rolando ? 0 : ini; i < (rolando ? n : ini + vis); i++) {
    int idx = i;
    float f = foco_vivo(&cenasSel, idx, idx == cenasSel);
    y = yLista + (float)i * passo - pos;
    if (y + rowH < yLista - 4.0f || y > yLista + (float)vis * passo) continue;
    GfxRect lr = { x, y, w, rowH };
    char tbuf[16];
    marcacena_tempo(m[idx].seg, tbuf, sizeof tbuf);
    if (ajustes_vidro()) gfx_cor(lr, 14.0f / rowH, 1, 1, 1, 0.04f * a * (1.0f - f));
    else gfx_cor(lr, 14.0f / rowH, GFX_TOK_RGB(NV_C_HOME21_C_24262B), 0.65f * a * (1.0f - f));
    plrui_linha_foco_aro(lr, 14.0f, a * f);
    gfx_icone((GfxRect){ x + 16.0f, y + (rowH - 18.0f) * 0.5f, 18.0f, 18.0f },
              "pl_star-f", 0.91f, 0.776f, 0.502f, a * 0.95f);
    { TxtLinha lt = txt_linha(TXT_G21B, tbuf, 243, 242, 239, 255);
      txt_desenhar_alpha(lt, x + 44.0f, y + (rowH - (float)lt.h) * 0.5f, a); }
    if (f > 0.02f) {
      const char *lbls[3] = { i18n("Ir para"), i18n("Enviar"), i18n("Remover") };
      const char *ics[3]  = { "pl_play-f", "aj_send", "aj_trash-2" };
      float bw[3], bx = x + w - 12.0f;
      int k;
      for (k = 2; k >= 0; k--) {
        // Trocar de linha mantem a acao: so a linha acende, e o botao vai com ela.
        static int acaoFoco;
        float bf = foco_vivo(&acaoFoco, k, cenasAcao == k);
        float tin = anim_mistura(230.0f, (float)plrui_tinta(), plrui_tinta_f(bf)) / 255.0f;
        TxtLinha tb = txt_linha(TXT_G18M, lbls[k], 255, 255, 255, 255);
        bw[k] = 12.0f + 16.0f + 6.0f + (float)tb.w + 12.0f;
        bx -= bw[k];
        GfxRect br = { bx, y + (rowH - 36.0f) * 0.5f, bw[k], 36.0f };
        plrui_botao_repouso_video(br, a * f * (1.0f - bf));
        plrui_pilula_foco_video(br, a * f * bf);
        gfx_icone((GfxRect){ bx + 12.0f, br.y + (36.0f - 16.0f) * 0.5f, 16.0f, 16.0f },
                  ics[k], tin, tin, tin, a * f * 0.95f);
        txt_desenhar_tom(tb, bx + 12.0f + 16.0f + 6.0f, br.y + (36.0f - (float)tb.h) * 0.5f, tin, tin, tin, a * f);
        if (idx == cenasSel) ponteiro_alvo(br.x, br.y, br.w, br.h, ponteiroCenasFocar, ponteiroCenasAtivar, idx, k);
        bx -= 8.0f;
      }
    }
    if (idx != cenasSel) ponteiro_alvo(lr.x, lr.y, lr.w, lr.h, ponteiroCenasFocar, ponteiroCenasAtivar, idx, 0);
  }
  if (rolando) gfx_recorte_voltar(recRol);
  y = yLista + (float)vis * passo;
  { float yd = y + 6.0f;
    const char *dk[2] = { "OK", "Voltar" }, *dr[2] = { "Ir para", "Fechar" };
    plrui_dicas_video(dk, dr, 2, x + w, yd + 14.0f, 1, a * 0.95f); }
}
#include "player_momentos_tv.inc"
void player_juntos_pausar(int pausado) {
  if (!aberto || !comVideo) return;
  if (pausado && juntos_precarregando()) {
    inicioEsperaSemQuadro();
    playinicio_sala(&inicioPlay, SDL_GetTicks());   // so medicao
  }
  tocando = !pausado;
  video_pausar(pausado);
}
void player_juntos_buscar(double seg) {
  if (!aberto || !comVideo) return;
  if (scrubbing) return;   // a pessoa esta avancando: o fim do avanco manda
  posSeg = (float)seg;
  buscarConfirmado(seg);
}

#if defined(NV_WEBOS) || defined(NV_HTTP_BUFFER_DIAG)
// webOS SDL delivers GREEN as scancode 487 (SDK SDL_webOS.h); main.c passes
// both key edges to app_evento, which routes playback events here. F2 is the
// host fixture equivalent. Firmware delivery still needs an on-TV check.
static int bufferRamTecla(const SDL_Event *e) {
  if (ajustes_ram_verde() && e->type == SDL_KEYDOWN && !e->key.repeat &&
      (e->key.keysym.sym == SDLK_F2 || e->key.keysym.scancode == NV_SCANCODE_GREEN)) {
    (void)ajustes_ram_overlay_alternar(); return 1;
  }
  return 0;
}
#endif
void player_evento(const SDL_Event *e) {
  if (e && e->type == SDL_WINDOWEVENT &&
      (e->window.event == SDL_WINDOWEVENT_FOCUS_LOST ||
       e->window.event == SDL_WINDOWEVENT_HIDDEN ||
       e->window.event == SDL_WINDOWEVENT_MINIMIZED)) {
    juntosui_cancelar_pressao_foco();
  }
  // QUALQUER ENTRADA E ATIVIDADE, antes de qualquer return: tecla, clique ou roda
  // do Magic Remote/mouse, toque e botoes do controle. O painel de pausa so sobe
  // depois de 4 s SEM nenhum comando; mexer em legenda, audio ou na barra
  // recomeca a conta (o movimento do ponteiro entra em player_atualizar).
  switch (e->type) {
    case SDL_KEYDOWN: case SDL_MOUSEBUTTONDOWN: case SDL_MOUSEBUTTONUP: case SDL_MOUSEWHEEL:
    case SDL_FINGERDOWN: case SDL_FINGERMOTION: case SDL_FINGERUP:
    case SDL_CONTROLLERBUTTONDOWN: case SDL_JOYBUTTONDOWN: case SDL_JOYHATMOTION:
      pausao_activity(); break;
    default: break;
  }
#if defined(NV_WEBOS) || defined(NV_HTTP_BUFFER_DIAG)
  if (!ehCanal() && bufferRamTecla(e)) return;
#endif
  if (e->type == SDL_KEYUP && (e->key.keysym.sym == SDLK_RETURN ||
      e->key.keysym.sym == SDLK_KP_ENTER || e->key.keysym.sym == SDLK_SPACE))
    confirmacaoTransporteRetida = 0;
  // O painel de pos-reproducao come a tecla quando esta no ar; ele e a coisa
  // mais recente na tela e o dono esta olhando para ele. O 2 e o BAIXO: ele
  // dispensa o painel E pede a barra de tempo de volta, que e o gesto que o
  // dono descreveu ("se clicar para baixo ele sobe e mostra o player").
  // O CARTAO "O QUE ACHOU?" vem antes do pos-reproducao: e o mais recente na
  // tela e some em 8 s. So toma ESQUERDA/DIREITA/OK/VOLTAR, e so com a barra
  // escondida (reacao.h).
  // A TELA DO DOLBY VISION tem todas as teclas enquanto esta de pe: Voltar
  // sai do player como sempre, OK no botao fica em HDR10; o resto e engolido
  // (o OSD esta coberto e nao ha o que pausar).
  if (aberto && !saindo && dvtela_ativa()) {
    int r = dvtela_evento(e, dvRelogio());
    if (r == DVT_EV_VOLTAR) { video_dv_tela(0); player_inicio_saida(PS_VOLTAR); saindo = 1; pediuSair = 1; }
    else if (r == DVT_EV_HDR10) { video_dv_recusar(); video_dv_tela(0); }
    if (r != DVT_EV_NADA) return;
  }
  if (reacao_evento(e, visivel)) return;
  if (aberto && !saindo && !ehCanal() && posplay_visivel() && !reacao_p5c_ativa() &&
      e->type == SDL_KEYDOWN && !e->key.repeat && e->key.keysym.sym == SDLK_UP) {
    const CatItem *ci = item();
    if (ci && reacao_p5c_abrir(ci, !strcmp(ci->tipo, "series"), epT, epE)) return;
  }
  { int r = partescartao_evento(e);
    if (r) { if (r == 2) acordar(); return; } }
  { int r = posplay_evento(e);
    if (r) { if (r == 2) acordar(); return; } }
  if (aberto && !saindo && !ehCanal() && posplay_visivel() && posplay_quer_play_pause() &&
      e->type == SDL_KEYDOWN && !e->key.repeat) {
    SDL_Keycode kp = e->key.keysym.sym;
    if (kp == SDLK_SPACE || kp == SDLK_PAUSE || kp == SDLK_AUDIOPLAY || kp == SDLK_p) {
      alternarTocando();
      return;
    }
  }
  if (aberto && !saindo && opcoesEvento(e)) return;
  // Soltar decide o toque; vale mesmo com a sessao trocando, para desarmar.
  if (e->type == SDL_KEYUP && avGestoTecla(e->key.keysym.sym)) {
    int t = avGestoTecla(e->key.keysym.sym);
    avGestoAgir(t, aovivo_gesto_soltar(&avGesto, t));
  }
  if (!aberto || saindo || e->type != SDL_KEYDOWN) return;
  SDL_Keycode k = e->key.keysym.sym;
  // LEFT/RIGHT PRESSED WHILE THE APP WAS FROZEN, on the button row (owner
  // 25/11: "tapping Audio sometimes opens Subtitles, and the other way round").
  // During a main-thread stall (the [parado] lines, up to 1.4 s when another
  // source's audio comes up) the row does not move, so a second press looks
  // needed; both arrive at once afterwards and OK lands one button past the
  // one on screen. A move older than 450 ms is dropped: OK then acts on the
  // button the person saw focused. The host stamps the key when it is pressed
  // (SDL_PushEvent from the .NET thread).
  if (visivel && !barraFoco && !skipFoco && (k == SDLK_LEFT || k == SDLK_RIGHT) && e->key.timestamp &&
      (Sint32)(SDL_GetTicks() - e->key.timestamp) > 450) {
    printf("[player] %s pressed %u ms ago (the app was busy): dropped, focus stays on button %d\n",
           k == SDLK_LEFT ? "LEFT" : "RIGHT", (unsigned)(SDL_GetTicks() - e->key.timestamp), botao);
    fflush(stdout);
    return;
  }
  if (e->key.repeat && (confirmacaoTransporteRetida || (osdRevela() && pausao_visivel())) &&
      (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE)) return;

  if (contribDialogo && !ehCanal()) {
    if (k == SDLK_LEFT || k == SDLK_UP) { contribBotao = 0; return; }
    if (k == SDLK_RIGHT || k == SDLK_DOWN) { contribBotao = 1; return; }
    if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
      contribResponder(!e->key.repeat && contribBotao == 0);
      return;
    }
    if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE || k == SDLK_DELETE) {
      contribDialogo = 0;
      return;
    }
    return;
  }
  if (retomarDialogo && !erroFonte && !ehCanal()) {
    if (k == SDLK_LEFT || k == SDLK_UP) { retomarBotao = 0; return; }
    if (k == SDLK_RIGHT || k == SDLK_DOWN) { retomarBotao = 1; return; }
    if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
      if (e->key.repeat || (retomarAnimAtivo && retomarAnim <= 0.5f)) return;
      player_retomar_pergunta_responder(retomarBotao == 0);
      return;
    }
    if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE || k == SDLK_DELETE) {
      retomarDialogo = 0; player_inicio_saida(PS_VOLTAR); saindo = 1; pediuSair = 1;
      return;
    }
    return;
  }
  if (outroCorteDialogo && !erroFonte && !ehCanal()) {
    if (k == SDLK_LEFT || k == SDLK_UP) { outroCorteBotao = 0; return; }
    if (k == SDLK_RIGHT || k == SDLK_DOWN) { outroCorteBotao = 1; return; }
    if (e->key.repeat) return;
    if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE)
      outroCorteResponder(outroCorteBotao ? PLR_OUTRO_CORTE_MANUAL : PLR_OUTRO_CORTE_AUTOMATICO);
    else if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE || k == SDLK_DELETE)
      outroCorteResponder(PLR_OUTRO_CORTE_VOLTAR);
    return;
  }
  if (durDivDialogo && !erroFonte && !ehCanal()) {
    if (k == SDLK_LEFT || k == SDLK_UP) { durDivBotao = 0; return; }
    if (k == SDLK_RIGHT || k == SDLK_DOWN) { durDivBotao = 1; return; }
    if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
      player_duracao_divergente_responder(durDivBotao == 0);
      return;
    }
    if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE) {
      player_duracao_divergente_responder(1);
      return;
    }
    return;
  }
  if (durFonteAcaoAte && durFonteAcaoAte == toastAte && SDL_GetTicks() < durFonteAcaoAte &&
      (k == SDLK_RETURN || k == SDLK_KP_ENTER)) { durFonteTentar(0, 0); return; }
  if ((k == SDLK_RETURN || k == SDLK_KP_ENTER) && desfazerNoAr(SDL_GetTicks())) {
    if (!e->key.repeat) { desfazerAceitar(); confirmacaoTransporteRetida = 1; }
    return;
  }
  // Mexeu no controle antes de ela aparecer: nao oferece mais.
  if (desfazer.estado == 1 && !e->key.repeat && !player_carregando()) desfazerLargar();

  // EVERY KEY IS ACTIVITY, including the ones a panel consumes below. The pause
  // panel re-arms its 5 s clock from here, so a person pressing keys - or holding
  // Left/Right - never has it reappear under their hands and take the controls
  // away. Called before any handler returns.
  pausao_activity();
  if (mtvTecla(e)) return;
  if (nesteAberto) { nesteAberto = 0; return; }
  if (perdiAberto) { perdiFechar(); return; }
  if (cenasAberto) {
    int n = cenasDoTituloAtual(NULL, 0);
    if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE || k == SDLK_DELETE) {
      cenasAberto = 0;
      return;
    }
    if (n <= 0) { cenasAberto = 0; return; }
    if (k == SDLK_UP) { if (cenasSel > 0) cenasSel--; cenasAcao = 0; return; }
    if (k == SDLK_DOWN) { if (cenasSel + 1 < n) cenasSel++; cenasAcao = 0; return; }
    if (k == SDLK_LEFT) { if (cenasAcao > 0) cenasAcao--; return; }
    if (k == SDLK_RIGHT) { if (cenasAcao < 2) cenasAcao++; return; }
    if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
      if (!e->key.repeat) cenasAcaoExecutar(cenasSel, cenasAcao);
      return;
    }
    cenasAberto = 0;
    return;
  }

  // DIGITAR O NUMERO DO CANAL (M7): 1-9 (e o 0 com digitacao em curso) montam o
  // numero; 1,5 s sem tecla ou OK confirma; Voltar cancela so o numero.
  if (ehCanal() && !erroFonte) {
    int d = (k >= SDLK_0 && k <= SDLK_9) ? (int)(k - SDLK_0)
          : (k >= SDLK_KP_1 && k <= SDLK_KP_9) ? (int)(k - SDLK_KP_1) + 1
          : (k == SDLK_KP_0) ? 0 : -1;
    Uint32 ag = SDL_GetTicks();
    if (d >= 0 && (d > 0 || ltv_dig_ativo(&digitosCanal))) {
      ltv_dig_apertar(&digitosCanal, d, ag);
      return;
    }
    if (ltv_dig_ativo(&digitosCanal)) {
      int n;
      if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
        if (ltv_dig_confirmar(&digitosCanal, &n)) pedNumero = n;
        return;
      }
      if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE || k == SDLK_DELETE) {
        ltv_dig_limpar(&digitosCanal);
        return;
      }
    }
  }
  if (nv_tecla_voltar(e)) {
    // Back dismisses exactly one layer. Loading/buffering keeps its exit path.
    if (e->key.repeat) return;
    if (pausao_voltar()) return;
    if (pausao_visivel()) { pausao_dispensar(); acordar(); return; }
    if (!erroFonte && !player_carregando() && !video_bufferando_ms()) {
      if (capFoco) { capFoco = 0; if (scrubbing) scrubUltimo = SDL_GetTicks(); return; }
      if (skipFoco) { skipFoco = 0; return; }
      if (scrubbing) {
        cancelarSalto();
        if (soBarra) esconderControles();
        return;
      }
      // app_evento ja filtra a tecla mantida. A saida automatica da barra
      // ainda consome o primeiro Voltar, a pedida por Voltar nao consome dois.
      if (visivel || (anim > 0.004f && !recolhidosPorVoltar)) {
        esconderControles();
        recolhidosPorVoltar = 1;
        intro_botao_esconder(monoSeg());
        return;
      }
      recolhidosPorVoltar = 0;
      // CANAL ATRASADO: Voltar leva ao vivo e o seguinte sai. O prazo garante a
      // saida mesmo que a TV recuse o salto e o atraso continue la.
      if (ehCanal() && avAtrasoS(SDL_GetTicks()) >= AV_ATRASO_BOTAO_S &&
          (!avVoltouEm || (Sint32)(SDL_GetTicks() - avVoltouEm) > (Sint32)AV_VOLTOU_MS)) {
        avVoltouEm = SDL_GetTicks() | 1u;
        avVoltarAoVivo();
        return;
      }
      if (trechoPulavel(NULL)) { intro_botao_esconder(monoSeg()); return; }
    }
#ifdef NV_ANDROID
    if (erroFonte && !ehCanal()) {
      player_voltar_a_esperar(); pedFontes = 1;
      return;
    }
#endif
    player_inicio_saida(PS_VOLTAR);
    saindo = 1; pediuSair = 1;
    return;
  }

  // A FONTE NAO ABRIU (filme/serie): a tecla e do MODAL da ilha. ESQUERDA e
  // DIREITA escolhem entre Proxima fonte / Fontes / Nuvio Sense; OK aciona. O
  // BACK fecha o player (tratado acima); no Android ele volta as fontes (#409).
  if (erroFonte && !ehCanal()) {
    int n = erroBotoesN();
    if (k == SDLK_LEFT) { if (erroBotao > 0) erroBotao--; }
    else if (k == SDLK_RIGHT) { if (erroBotao + 1 < n) erroBotao++; }
    else if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
      if (e->key.repeat || (erroAnimAtivo && erroAnim <= 0.5f)) return;
      erroEscolher(erroBotao);
    }
    return;
  }

  if (retomandoFundo() && !ehCanal() && !erroFonte) {
    if (!e->key.repeat && (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE ||
                           k == SDLK_PAUSE || k == SDLK_AUDIOPLAY)) {
      video_pausar(0);
      tocando = 1;
    }
    return;
  }

  if (recuperacaoIgnoraTecla(k)) return;

  // ABRINDO A FONTE: BAIXO expande o cartao e CIMA o recolhe. Antes o BAIXO aqui
  // so movia o foco dos botoes do OSD, que fica apagado enquanto a fonte abre
  // (anim = 0): a tecla nao fazia nada visivel. Voltar continua cancelando (acima)
  // e o OK/Fontes nao mudam. Com a folha de Fontes aberta a tecla e dela
  // (app.c nem chega aqui). Canal sintonizando fica de fora.
  if (player_carregando() && !recuperandoNaIlha() && !ehCanal() && !stream_folha_aberta()) {
    // Na CINEMA, Para cima/Para baixo primeiro mostra a detalhada (#205).
    if (abrecine_tecla(&cine, k)) { abrindoExp = 1; abrindoT = 1.0f; return; }
    if (k == SDLK_DOWN) { abrindoExp = 1; return; }
    if (k == SDLK_UP && abrindoExp) { abrindoExp = 0; return; }
    if ((k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) && !abrecine_cinema(&cine)) {
      if (e->key.repeat) return;
      if (motivoInicio[0] && !(stream_n() > 0)) { pedAjFonte = 1; return; }
      pedFontes = 1;
      return;
    }
  }

#if defined(NV_TPK) || defined(NV_WEBOS)
  // AUDIO FROM ANOTHER SOURCE: no CH+/CH- sync any more (owner 17/11). The
  // sync is automatic (subtitles, then audio) and the audio menu's Audio sync
  // row sets it by hand.
#else
  // TEST BUILD, AUDIO FROM ANOTHER SOURCE (audioext.h): while it plays, CH+/CH-
  // (PgUp/PgDn) move that audio later/earlier (faster while held). The
  // converter applies the latest offset shortly after the last press (video.c), live.
  if (!ehCanal() && audioext_tocando()) {
    int sc = (int)e->key.keysym.scancode;
    int d = 0;
    if (sc == NV_SCANCODE_CH_UP || k == SDLK_PAGEUP) d = audioext_passo(ajustes_audio_externo_passo(), e->key.repeat);
    else if (sc == NV_SCANCODE_CH_DOWN || k == SDLK_PAGEDOWN) d = -audioext_passo(ajustes_audio_externo_passo(), e->key.repeat);
    if (d) {
      char rot[96];
      audioext_formatar_offset(audioext_offset_somar(d), rot, sizeof rot, "%c%u.%03u s", "%c%u min %u.%03u s");
      player_toast_ex(rot, 2200, "aj_audio-lines", PLR_TOM_INFO);
      return;
    }
  }
#endif

  // PAINEL DE PAUSA: com ele de pe, a tecla e DELE. Vem antes de tudo o que
  // sobra (inclusive da tecla de proporcao) porque e o que o web faz — la o
  // ramo `if (this.pauseOverlayVisible)` engole o evento inteiro
  // (playerScreen.js:22191). Um painel que cobre a informacao da tela e nao
  // responde ao primeiro toque le como travamento.
  // TECLA FISICA DE PLAY/PAUSE (#109): alterna e poe o foco no Play, em
  // qualquer estado dos controles. Antes a Samsung traduzia Play/Pause em
  // Enter (tools/tizen-shell.html) — com os controles em pe e o foco em
  // Legendas, Audio ou Proporcao, "Pause" abria a folha daquele botao em vez
  // de pausar. Agora a casca manda a tecla Pause do teclado (keyCode 19 ->
  // SDLK_PAUSE) e o C trata como o que e. SDLK_AUDIOPLAY/STOP cobrem o SDL que
  // mapeia teclas de midia (Mac; LG, se o firmware entregar — nao verificado).
  if (k == SDLK_PAUSE || k == SDLK_AUDIOPLAY) {
    if (e->key.repeat && osdRevela()) return;
    alternarTocando(); transporteInicio();
    acordar(); return;
  }
#ifdef NV_DESKTOP_UI
  // Desktop: Space is play/pause and F is fullscreen wherever the focus is.
  if (!(e->key.keysym.mod & (KMOD_GUI | KMOD_CTRL | KMOD_ALT)) && !pausao_visivel()) {
    if (k == SDLK_SPACE && !scrubbing && !skipFoco && !capFoco && !erroFonte) {
      if (!e->key.repeat) { alternarTocando(); transporteInicio(); acordar(); }
      return;
    }
    if (k == SDLK_f) {
      SDL_Window *w = SDL_GL_GetCurrentWindow();
      if (w && !e->key.repeat)
        SDL_SetWindowFullscreen(w, SDL_GetWindowFlags(w) & SDL_WINDOW_FULLSCREEN_DESKTOP ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
      return;
    }
  }
#endif
  if (pausao_visivel()) {
    int r = pausao_evento(e);
    if (r == PAUSAO_RETOMAR) { alternarTocando(); acordar(); return; }
    if (r == PAUSAO_CONSUMIU) {
      if (pausao_focar_barra_consumir()) { barraFoco = 1; skipFoco = 0; soBarra = 0; }
      acordar(); return;
    }
    if (r == PAUSAO_INTERNO) return;
    if (r == PAUSAO_SENSE) { (void)pausao_sense_consumir(); pedSense = 1; return; }
    if (r == PAUSAO_PERDI) { perdiAbrir(); return; }
    if (r == PAUSAO_MARCAR_CENA) { if (!e->key.repeat) pedMarcarCena = 1; return; }
    if (r == PAUSAO_CENAS) { cenasAbrirLista(); return; }
    if (r == PAUSAO_NESTE) { ativarAcaoInterna(PLR_NESTE, 0); return; }
  }
  if (!ehCanal() && audioext_tocando()) {
    int sc = (int)e->key.keysym.scancode;
    int d = 0;
    if (sc == NV_SCANCODE_CH_UP || k == SDLK_PAGEUP) d = audioext_passo(ajustes_audio_externo_passo(), e->key.repeat);
    else if (sc == NV_SCANCODE_CH_DOWN || k == SDLK_PAGEDOWN) d = -audioext_passo(ajustes_audio_externo_passo(), e->key.repeat);
    if (d) {
      char rot[96];
      audioext_formatar_offset(audioext_offset_somar(d), rot, sizeof rot, "%c%u.%03u s", "%c%u min %u.%03u s");
      player_toast_ex(rot, 2200, "aj_audio-lines", PLR_TOM_INFO);
      return;
    }
  }
  if (!ehCanal() && !erroFonte && !player_carregando() && !audioext_tocando() &&
      juntos_no_player() && !e->key.repeat) {
    SDL_Scancode sc = e->key.keysym.scancode;
    if (sc == NV_SCANCODE_CH_UP || k == SDLK_PAGEUP || sc == NV_SCANCODE_BLUE) {
      juntosui_abrir_convidar_player();
      return;
    }
  }

  // CONTROLES ESCONDIDOS: qualquer direcao so acorda a interface. O OK direto
  // pausa/retoma sem navegar nada — e o gesto do aparelho: um toque no centro
  // e o video obedece, sem passos no meio.
  // A TECLA DE PROPORCAO vale sempre, com controles em pe ou escondidos. No web
  // o modo so se troca por um botao dentro de "More Actions" — dois passos com
  // um cursor que aqui nao existe. Numa TV o gesto tem que ser um toque, e o
  // aviso que sobe na troca ja diz em que modo se entrou, entao a tecla nem
  // precisa da interface aberta. O 0 e a tecla livre no controle da LG.
  // NA LIVE TV o "0" e o ULTIMO CANAL (decisao 5 do dono, plano do guia M7): e
  // o atalho mais usado de TV paga. A proporcao do canal fica no botao do OSD.
  // No filme continua a proporcao.
  if ((k == SDLK_0 || k == SDLK_KP_0) && ehCanal()) { avPedirUltimo(); return; }
  if (k == SDLK_0 || k == SDLK_KP_0) { player_aspecto_ciclar(); return; }
  // MARCAR CENA (cenas.h): amarela no controle (F5 no Android e na Samsung), M no teclado. So em filme/episodio.
  if (!ehCanal() && (k == SDLK_m || k == SDLK_F5 || e->key.keysym.scancode == NV_SCANCODE_YELLOW) &&
      !(e->key.keysym.mod & (KMOD_GUI | KMOD_CTRL | KMOD_ALT)) && ajustes_marcar_cena()) {
    if (!e->key.repeat && !erroFonte && !player_carregando()) pedMarcarCena = 1;
    return;
  }

  // CANAL AO VIVO: OSD proprio (aovivo.h) e teclas proprias. BAIXO e o botao
  // AZUL abrem o overlay do guia em qualquer estado — e la que mora "o que esta
  // passando / trocar de canal". CH+/- (scancodes 480/481 do SDL_webOS.h da LG)
  // e PgUp/PgDn zapeiam na ordem do guia: o toque sozinho troca na hora; em
  // sequencia, cada um soma ao debounce e o canal so troca 600 ms depois do
  // ultimo, com um banner dizendo quem vai tocar. No Tizen o CH+ ja chega aqui
  // como "s" pela casca (tizen-shell.html).
  // Com o video limpo (dono, 28/12): OK mostra os controles e, segurado, volta
  // ao ultimo canal; CIMA mostra os controles e BAIXO o guia, e segurados trocam
  // de canal. Com os controles em pe, CIMA os fecha.
  if (ehCanal()) {
    int sc = e->key.keysym.scancode, gesto = avGestoTecla(k);
    if (gesto && aovivo_gesto_morta(&avGesto, gesto, SDL_GetTicks())) return;
    if (gesto && avVideoLimpo()) {
      // Repeticao de uma tecla apertada em outra tela nao comeca gesto aqui.
      if (!e->key.repeat || (avGesto.tecla == gesto && !avGesto.feito)) aovivo_gesto_baixar(&avGesto, gesto, SDL_GetTicks());
      return;
    }
    if (sc == NV_SCANCODE_CH_UP   || k == SDLK_PAGEUP)   { avZap(1);  return; }
    if (sc == NV_SCANCODE_CH_DOWN || k == SDLK_PAGEDOWN) { avZap(-1); return; }
    if (k == SDLK_F10 || k == SDLK_MENU) { pedGuiaCheio = 1; return; }
    if (k == SDLK_DOWN || k == SDLK_s || sc == NV_SCANCODE_BLUE) {
      pedGuia = 1; return;
    }
    if ((k == SDLK_LEFT || k == SDLK_RIGHT) && avVideoLimpo()) {
      if (!e->key.repeat) avAbrirLista(k == SDLK_RIGHT);
      return;
    }
    avTecla(k);
    return;
  }

  if (!visivel) {
    // Tudo que acorda daqui acorda INTEIRO; so a busca abaixo volta a pedir
    // so a barra. Sem isto um soBarra de uma busca antiga, ja apagada, ficava
    // valendo para o BAIXO seguinte.
    soBarra = 0;
    if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
      // O proximo episodio NAO e mais tratado aqui: posplay_evento roda antes
      // de tudo em player_evento e ja consome o OK enquanto o cartao esta no
      // ar. Manter esta linha faria o OK disparar a troca duas vezes.
      { double fim; int tp = 0;
        if (trechoPulavel(&fim) && (!skipAnimAtivo || skipAnim > 0.5f)) {
          { intro_botao_visivel(NULL,&tp);if(tp==INTRO_CREDITOS)player_aprender_creditos(); }
          contribAoPular(tp,fim,1);
          pularTrecho(puloDestino(fim));if(comVideo)buscarUsuario(posSeg);return; } }
#ifdef NV_TB_QUEIMA
      // "Burn-in ready: press OK to switch" (owner 19/11/2026, a re-added
      // TorBox file): while that notice is up, OK switches instead of pausing.
      if (!e->key.repeat && video_tpk_queimar_tardio_ok()) { toastAte = 0; return; }   // the notice goes
#endif
      // O OK com os controles escondidos e o Play/Pause: os controles sobem
      // com o foco NO PLAY, nao onde ficou da ultima vez (Legendas, Audio,
      // Proporcao). Sem isto o OK seguinte abria aquela folha (#109).
      if (e->key.repeat && osdRevela()) return;
      transporteInicio();
      alternarTocando(); acordar(); return;
    }
    // ESQUERDA/DIREITA ESCONDIDOS SAO BUSCA (#121), o gesto do YouTube e da
    // Netflix: os controles sobem com o foco NA BARRA e o primeiro toque ja
    // anda. Antes so acordavam, com o foco nos botoes, e o toque seguinte
    // trocava de botao — "pressiono para avancar e o foco vai para os botoes".
    // A fileira continua a um BAIXO (ou um OK, #109). Canal ao vivo nao tem
    // para onde buscar: la continua so acordando.
    if ((k == SDLK_LEFT || k == SDLK_RIGHT) && !ehCanal()) {
      acordar();
      barraFoco = 1; skipFoco = 0; soBarra = 1;
      if (anim < 0.05f) cheio = 0.0f;   // de tudo apagado: o resto nem comeca a subir
      saltar(k == SDLK_RIGHT ? 1 : -1, e->key.repeat, e->key.timestamp);
      return;
    }
    if (k == SDLK_UP || k == SDLK_DOWN || k == SDLK_LEFT || k == SDLK_RIGHT) {
      acordar();
      // M7: com o Pular na tela o OSD sobe com o foco no Pausar; CIMA a partir
      // da barra leva ao Pular. OK com o Pular sozinho ja foi tratado acima.
      if (osdRevela()) {
        transporteInicio();
        if (k == SDLK_DOWN) transporteRevelar();
      }
      else if (trechoPulavel(NULL)) { botao = PLR_PLAY; barraFoco = skipFoco = 0; }
      else if (k == SDLK_DOWN) barraFoco = 0;   // BAIXO revela a fileira
    }
    return;
  }

  // Na busca so com a barra (#128), ESQUERDA/DIREITA seguem buscando sem
  // trazer o resto; qualquer outra tecla traz os controles inteiros e segue
  // valendo pelo caminho de sempre (BAIXO leva a fileira, OK confirma/pausa).
  if (soBarra && !(barraFoco && (k == SDLK_LEFT || k == SDLK_RIGHT))) soBarra = 0;

  // OK no meio de um avanco CONFIRMA o avanco, em vez de alternar play/pausa.
  // Quem aperta o centro com a barra correndo quer parar ali, e alternar o
  // estado deixaria o filme pausado no ponto novo — meio comando executado.
  if (scrubbing && !capFoco && (barraFoco || skipFoco || botao != PLR_REINICIAR) &&
      (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE)) {
    terminarSalto();
    acordar();
    return;
  }

  // FILEIRA DE CAPITULOS (feat/mkv-chapter-segments): ESQUERDA/DIREITA andam,
  // OK busca o comeco do capitulo (busca exata, como o Nuvio TV), BAIXO volta a
  // barra. CH+/CH- nao mexem em capitulo (pedido do dono).
  if (capFoco) {
    MkvCap c[MKV_MAX_CAPS];
    int n = capitulosDoArquivo(c, MKV_MAX_CAPS);
    if (n < 2) { capFoco = 0; acordar(); return; }
    if (capSel >= n) capSel = n - 1;
    if (k == SDLK_LEFT) { if (capSel > 0) capSel--; }
    else if (k == SDLK_RIGHT) { if (capSel < n - 1) capSel++; }
    else if (k == SDLK_DOWN) { capFoco = 0; if (scrubbing) scrubUltimo = SDL_GetTicks(); }
    // OK confirms: the seek to the chapter's start happens only here.
    else if (!e->key.repeat && (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE)) capituloPular(c, capSel);
    acordar();
    return;
  }

  // CONTROLES EM PE: o foco anda pelos botoes e o OK aperta o botao em foco.
  if (skipFoco) {
    double fim;
    if (!trechoPulavel(&fim)) skipFoco = 0;          // o trecho acabou por baixo do foco
    else if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
      { int tp=0;intro_botao_visivel(NULL,&tp);contribAoPular(tp,fim,1); }
      pularTrecho(puloDestino(fim)); if (comVideo) buscarUsuario(posSeg);
      skipFoco = 0; acordar(); return;
    } else if (k == SDLK_DOWN) { skipFoco = 0; acordar(); return; }
    else if (k == SDLK_UP) {   // #305; com capitulos, acima do botao fica a fileira (D10)
      skipFoco = 0;
      if (abrirCapitulos()) acordar(); else esconderControles();
      return;
    }
    // CIMA nao abre mais a folha de Audio daqui (pedido do dono, 03/10): acima
    // do botao de pular nao ha nada. Esquerda/direita: nada ao lado.
    else { acordar(); return; }
  }
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
    // Na barra o OK pausa/retoma: e o que sobra de util, ja que a barra nao
    // tem acao propria no web.
    if (barraFoco) { if (!e->key.repeat || !osdRevela()) alternarTocando(); acordar(); return; }
    ativarBotao(botao, e->key.repeat);
    acordar();
    return;
  }
  // CIMA sobe para a BARRA, que no web e um alvo de foco de verdade
  // (`.player-progress-shell.focused` engorda o trilho de 6 para 10px). Sem
  // isso nao havia como adiantar o filme pela barra — so os saltos de 10s dos
  // botoes, que e o defeito que o dono relatou.
  //
  // DA BARRA PARA CIMA NAO HA NADA (pedido do dono, 03/10): o CIMA na barra
  // abria a folha no Audio, um salto que ninguem pediu no meio de uma busca.
  // Audio e Legendas ficam nos botoes deles. O unico alvo acima da barra e o
  // "Pular abertura", quando existe — e esse esta mesmo em cima dela.
  if (k == SDLK_UP) {
    if (!barraFoco && transporteMoverLinha(-1)) { acordar(); return; }
    if (!barraFoco) barraFoco = 1;
    else if (scrubbing && abrirCapitulos()) {}   // scrubbing: UP is the chapter row (owner, 25/11)
    else if (trechoPulavel(NULL)) skipFoco = 1;
    else if (abrirCapitulos()) {}              // D10: sem botao de pular, a fileira de capitulos
    else { esconderControles(); return; }   // #305: CIMA no topo tira a interface da frente
    acordar();
    return;
  }
  if (barraFoco) {
    // Na barra, ESQUERDA e DIREITA procuram no filme em vez de trocar de botao.
    if (k == SDLK_LEFT)       saltar(-1, e->key.repeat, e->key.timestamp);
    else if (k == SDLK_RIGHT) saltar(1, e->key.repeat, e->key.timestamp);
    else if (k == SDLK_DOWN) {
      // A seta que abre a fileira encerra a busca. O próximo OK já é da ação visível.
      if (osdRevela() && scrubbing) terminarSalto();
      transporteRevelar();
    }
    acordar();
    return;
  }
  if (k == SDLK_DOWN) {
    if (transporteMoverLinha(1)) { acordar(); return; }
    // BAIXO a partir da fileira significa "tirar os controles da frente".
    // Nao chama acordar(): isso recolocaria a barra no mesmo evento e faria o
    // comando parecer quebrado. O proximo toque direcional a revela de novo.
    esconderControles();
    return;
  }
  // Sem rotacao nas pontas: a fileira e curta e cabe inteira no olhar; dar a
  // volta no fim le como erro, nao como atalho.
  if (k == SDLK_LEFT) transporteMover(-1);
  else if (k == SDLK_RIGHT) transporteMover(1);
  acordar();
}

  // O TMDB DO EPISODIO CHEGOU DEPOIS DO PEDIDO (o fio de episodios enriquece a
  // lista depois de publica-la): pergunta de novo por tmdb_id, uma vez. 2.0.3.
static void introTmdbTardio(Uint32 agora) {
  if (!ehCanal() && introIdx >= 0 && introIdx == idx && introTmdb <= 0) {
    static Uint32 visto;
    if ((Uint32)(agora - visto) > 1000u) {
      int tt, te; long tm;
      const CatItem *cx = item();
      visto = agora;
      tm = tmdbDoTocando(&tt, &te);
      if (tm > 0 && cx) {
        double dA = 0, dP = 0;
        introTmdb = tm;
        if (epE > 0)
          for (int ix = idxAtual(), i = 0; i < cat_n_episodios(ix); i++) {
            const CatEp *ep = cat_episodio(ix, i);
            if (!ep || ep->temporada != epT) continue;
            if (ep->episodio == epE - 1) dA = duracaoTexto(ep->duracao);
            else if (ep->episodio == epE + 1) dP = duracaoTexto(ep->duracao);
          }
        printf("[intro] tmdb %ld chegou depois: pedindo de novo por tmdb_id\n", tm); fflush(stdout);
        intro_pedir_ids_mapeados(cx->imdb, tm, epE > 0 ? tt : 0, epE > 0 ? te : 0, epT, epE, dA, dP);
      }
    }
  }
}

// OPENSEEK, fonte alternativa para miniaturas (desligada por padrao; ver openseek.h).
// Metadados dos candidatos saem da lista de fontes que o app JA tem; nenhuma URL
// vai junto, nenhuma chamada a API de debrid, nenhuma resolucao por miniatura. So
// candidatos com link utilizavel, em cache no debrid e de ate 1080p entram. A URL
// de UM candidato so segue se o servidor pedir aquele (openseek_alt_pedido).
static void openseekAltCand(OpenSeekAltCand *o, const char *cid, const Stream *s, const char *chave, long long durMs) {
  memset(o, 0, sizeof *o);
  snprintf(o->cid, sizeof o->cid, "%s", cid);
  snprintf(o->titleKey, sizeof o->titleKey, "%s", chave);
  o->altura = s->altura; o->durMs = durMs; o->tamanho = s->tamanhoBytes;
  o->nome = s->arquivo[0] ? s->arquivo : s->rotulo;
  o->emCache = s->emCache || s->cacheNativo;
  o->resolvida = s->url[0] != 0;
}
static void openseekAltPasso(const char *imdb, int temporada, int episodio, long durMs, float posSeg) {
  static unsigned listaGeracao; static int atualAntes = -1; static char chaveAntes[64];
  OpenSeekAltCand play, cands[OS_ALT_MAX];
  const Stream *st = stream_item(stream_atual());
  char chave[64], host[128] = "", cid[24];
  double bf = video_buffer_fim();
  long bufMs = bf > 0.5 ? (long)((bf - (double)posSeg) * 1000.0) : -1;
  const char *u = video_url_atual();
  int n = 0, nova;
  if (!st || !openseek_alt_ligado()) return;
  if (bufMs < 0 && bf > 0.5) bufMs = 0;
  if (u && !strncmp(u, "http", 4)) {                 // so o host do CDN, nunca o caminho nem a consulta
    const char *h = strstr(u, "://") + 3;
    size_t k = strcspn(h, "/:?#");
    if (k > 0 && k < sizeof host) { memcpy(host, h, k); host[k] = 0; }
  }
  snprintf(chave, sizeof chave, "%s:%d:%d", imdb ? imdb : "", temporada, episodio);
  nova = stream_lista_geracao() != listaGeracao || stream_atual() != atualAntes || strcmp(chave, chaveAntes);
  if (nova) {
    openseekAltCand(&play, "play", st, chave, durMs);
    int pulouUrl = 0, pulouRes = 0, pulouCache = 0, h720 = 0, h1080 = 0;
    int t2160 = 0, t1440 = 0, t1080 = 0, t720 = 0, tOutro = 0, c1080 = 0, c720 = 0, cConf = 0, cNat = 0, total = 0;
    for (int i = 0; i < stream_n(); i++) {            // contagem sobre a lista INTEIRA (so numeros)
      const Stream *c = stream_item(i);
      if (!c || i == stream_atual() || c->naoVideo || !c->url[0]) continue;
      int emc = c->emCache || c->cacheNativo;
      total++;
      if (c->emCache) cConf++;
      if (c->cacheNativo) cNat++;
      if (c->altura == 2160) t2160++;
      else if (c->altura == 1440) t1440++;
      else if (c->altura == 1080) { t1080++; c1080 += emc; }
      else if (c->altura == 720) { t720++; c720 += emc; }
      else tOutro++;
    }
    // Primeiro os de ate 1080p (os unicos que podem servir), depois os demais so para diagnostico; o teto de
    // OS_ALT_MAX nunca deixa um candidato util de fora por causa de fontes 4K antes dele na lista.
    for (int passo = 0; passo < 2; passo++) {
      for (int i = 0; i < stream_n() && n < OS_ALT_MAX; i++) {
        const Stream *c = stream_item(i);
        if (!c || i == stream_atual() || c->naoVideo) continue;
        if (!c->url[0]) { if (passo == 0) pulouUrl++; continue; }
        int baixa = c->altura > 0 && c->altura <= 1080;
        if (passo == 0 ? !baixa : baixa) continue;
        // Manda os candidatos com link (so metadados): quem decide a elegibilidade e o servidor, que sabe dizer
        // o motivo de cada recusa (resolucao, cache, edicao...). Aqui so se contam, para o log.
        if (!baixa) pulouRes++;
        if (!(c->emCache || c->cacheNativo)) pulouCache++;
        if (c->altura == 720) h720++; else if (c->altura == 1080) h1080++;
        snprintf(cid, sizeof cid, "s%d", i);
        openseekAltCand(&cands[n++], cid, c, chave, 0);
      }
    }
    // So contagens (nada de URL, nome ou cabecalho): a lista inteira por resolucao e por cache, e o que foi enviado.
    printf("[openseek] alt list: total_com_link=%d 2160p=%d 1440p=%d 1080p=%d(em_cache=%d) 720p=%d(em_cache=%d) outras=%d | "
           "cache_confirmado=%d cache_nativo=%d\n", total, t2160, t1440, t1080, c1080, t720, c720, tOutro, cConf, cNat);
    printf("[openseek] alt candidates: lista=%d enviados=%d (720p=%d 1080p=%d) pulados: sem_url=%d fora_de_1080p=%d sem_cache=%d\n",
           stream_n(), n, h720, h1080, pulouUrl, pulouRes, pulouCache);
    fflush(stdout);
    listaGeracao = stream_lista_geracao(); atualAntes = stream_atual();
    snprintf(chaveAntes, sizeof chaveAntes, "%s", chave);
    openseek_alt_atualizar(&play, cands, n, bufMs, video_bufferando_ms() > 0, host);
  } else {
    openseek_alt_atualizar(NULL, NULL, 0, bufMs, video_bufferando_ms() > 0, host);
  }
  if (openseek_alt_pedido(cid, sizeof cid)) {         // o servidor pediu UM candidato: entrega a URL dele, uma vez
    int i = cid[0] == 's' ? atoi(cid + 1) : -1;
    const Stream *c = i >= 0 && i < stream_n() ? stream_item(i) : NULL;
    if (c && c->url[0]) openseek_alt_entregar(cid, c->url, c->cabecalhos);
    else openseek_alt_entregar(cid, "", "");         // sumiu da lista: o fio nao envia nada
  }
}

// Buffer, reconexao nativa e troca de URL compartilham uma espera.
// Um simples "pronto" do decoder nao garante que voltou a tocar no ponto.
static void recuperacaoAtualizar(Uint32 agora, int reconectando, int preparandoBusca) {
  if (!recuperacaoTV() || erroFonte || recuperacaoInterrompida() || preparandoBusca ||
      (comVideo && video_terminou())) {
    recuperacao = (PlrRecuperacao){0};
    return;
  }
  if (!comVideo || esperandoFonte || dvtela_visivel()) return;
  Uint32 bufferMs = video_bufferando_ms();
  if (reconectando || bufferMs) plr_recuperacao_esperar(&recuperacao, agora, bufferMs);
  else if (retomadaAplicada && video_pronto() && video_tocando() && !video_falhou() &&
           !video_iniciando() && !buscaEmVoo() && fontePrincipal())
    recuperacao = (PlrRecuperacao){ .tocou = 1 };
}

// 2 é sinal do renderer ou da camada. 1 é um substituto pelo relógio
// nativo. Nenhum dos dois verifica o que chegou ao painel físico.
static int sinalImagemPlay(void) {
#if defined(NV_ANDROID)
  return video_quadro_visto() ? 2 : 0;
#elif defined(NV_APPLE_AVPLAYER)
  return video_apple_quadro_pronto() ? 2 : 0;
#elif defined(NV_DESKTOP_MPV)
  return video_mpv_quadro_pronto() ? 2 : 0;
#elif defined(NV_VIDAA) && defined(__EMSCRIPTEN__)
  return video_html5_sinal_quadro();
#elif defined(NV_TPK)
  return video_tpk_avancou() ? 1 : 0;
#elif defined(NV_WEBOS) && defined(__linux__)
  if (video_webos_avancou() && !video_seek_desistiu()) return 1;
  // O movimento em outro ponto recupera a fonte, mas nao cumpre a
  // retomada. A aprovacao tardia tambem nao pode soltar um sinal antigo.
  inicioPlay.sinal = 0;
  inicioPlay.sinalEm = 0;
  return 0;
#else
  return video_pos_amostra(NULL) > 0.0 ? 1 : 0;
#endif
}

void player_atualizar(float dt, Uint32 agora) {
  if (!scrubbing) pfDesfeita();   // o avanco tambem acaba fora de cancelarSalto
  if (!ajustes_audio_externo() && audioext_tem_marca()) audioext_limpar();
  audioext_preferencias(ajustes_audio_externo_so_audio(), ajustes_audio_externo_serie());
  { // What the other version's audio did, once each (after Matis94's player notices).
    static int extVisto;
    char falha[160], t[384];
    // Settings > Audio from another version turned off: no mark survives.
    if (!ajustes_audio_externo() && audioext_tem_marca()) audioext_limpar();
    audioext_memoria_dono(sessao_usuario(), perfis_ativo());
    audioext_preferencias(ajustes_audio_externo_so_audio(), ajustes_audio_externo_serie());
    if (audioext_falha_consumir(falha, sizeof falha)) {
      // The debrid's placeholder clip: not a failure of the app, the version
      // is just not ready (not cached) on the debrid service.
      if (audioext_motivo_placeholder(falha))
        player_toast_ex(i18n("This version is not ready on the debrid service yet (not cached)."), 6000, "aj_triangle-alert", PLR_TOM_FALHA);
      else {
        snprintf(t, sizeof t, i18n("Audio from the other version failed: %s"), falha);
        player_toast_ex(t, 5000, "aj_triangle-alert", PLR_TOM_FALHA);
      }
    }
    { int tt, tot;
      if (audioext_preparando_consumir(&tt, &tot)) {
        snprintf(t, sizeof t, i18n("The debrid service is preparing this version… (try %d of %d)"), tt, tot);
        player_toast_ex(t, 4500, "aj_loader", PLR_TOM_INFO);
      } }
    { char u[NV_MEDIA_URL_MAX];
      while (audioext_negada_consumir(u, sizeof u)) stream_marcar_fora_cache_url(u); }
    { AudioExtDopasuj d;
      int a = audioext_dopasuj_aviso_consumir(&d);
      char v[48];
      audioext_formatar_offset(a > 0 ? d.ms : d.dica_ms, v, sizeof v, i18n("%c%u.%03u s"), i18n("%c%u min %u.%03u s"));
      if (a > 0 && d.ppm) {
        unsigned p = d.ppm < 0 ? (unsigned)-d.ppm : (unsigned)d.ppm;
        char pc[24];
        snprintf(pc, sizeof pc, i18n("%c%u.%03u%%"), d.ppm < 0 ? '-' : '+', p / 10000, p / 10 % 1000);
        snprintf(t, sizeof t, i18n("Velocidade corrigida (%s). Sincronia: %s"), pc, v);
        player_toast_ex(t, 6000, "aj_audio-lines", PLR_TOM_FEITO);
      } else if (a > 0 && !d.automatico) { snprintf(t, sizeof t, i18n("Matched automatically: %s"), v); player_toast_ex(t, 4000, "aj_audio-lines", PLR_TOM_FEITO); }
      /* a > 0 && automatico: the match at start (Settings) set it quietly; only a failure is said (owner, 08/11). */
      /* ...unless the offset is the series memory's (owner, 11/11): kept, nothing to say. */
      /* The audio refine (como 7) after the subtitles placed it: not sure = the subtitles' offset stays, quietly. */
      else if (a < 0 && d.como == 7) { printf("[ext-audio] audio refine not sure: the subtitles' offset stays\n"); fflush(stdout); }
      else if (a < 0 && d.automatico && audioext_offset_lembrado()) {
        printf("[ext-audio] automatic match not sure: the series memory's offset stays\n"); fflush(stdout); }
      /* A series episode whose lengths differ and nothing matched (owner's log
       * 21/11, Farscape): most likely another episode, numbered differently
       * by the two releases. The episode row of From another source lists
       * another episode's versions. */
      else if (a < 0 && d.dica_ms && audioext_alvo_episodio(NULL, 0, NULL, NULL)) {
        int s = d.dica_ms < 0 ? -d.dica_ms / 1000 : d.dica_ms / 1000;
        snprintf(t, sizeof t, i18n(d.dica_ms < 0
          ? "Não sincronizou: %d s mais longa. Pode ser outro episódio."
          : "Não sincronizou: %d s mais curta. Pode ser outro episódio."), s);
        player_toast_ex(t, 9000, "aj_triangle-alert", PLR_TOM_FALHA);
      }
      else if (a < 0 && (d.nkand || d.dica_ms))
        player_toast_ex(i18n("Sincronia incerta. Veja as sugestões em Sincronia do áudio."), 7000, "aj_triangle-alert", PLR_TOM_LIMITE);
      else if (a < 0 && d.pesado)
        player_toast_ex(i18n("Não sincronizou sem baixar demais. Ajuste no menu de áudio."), 7000, "aj_triangle-alert", PLR_TOM_FALHA);
#if defined(NV_TPK) || defined(NV_WEBOS)
      else if (a < 0) player_toast_ex(i18n("Não sincronizou sozinha. Ajuste no menu de áudio."), 5000, "aj_triangle-alert", PLR_TOM_FALHA); }
#else
      else if (a < 0) player_toast_ex(i18n("Could not match automatically: use the manual sync (CH+/CH-)."), 5000, "aj_triangle-alert", PLR_TOM_FALHA); }
#endif
    { int ms, a = audioext_seguir_aviso_consumir(&ms);
      char v[48];
      audioext_formatar_offset(ms, v, sizeof v, i18n("%c%u.%03u s"), i18n("%c%u min %u.%03u s"));
      if (a == 1) player_toast_ex(i18n("A scene the other version does not have: this file's own audio plays."), 4000, "aj_audio-lines", PLR_TOM_LIMITE);
      else if (a == 2) { snprintf(t, sizeof t, i18n("The other version's audio is back (%s)."), v); player_toast_ex(t, 3500, "aj_audio-lines", PLR_TOM_FEITO); }
      else if (a == 3) player_toast_ex(i18n("A sincronia se perdeu. Ajuste no menu de áudio."), 6000, "aj_triangle-alert", PLR_TOM_FALHA);
      // Past the other version's end at this offset (owner's log 28/11): no searches by themselves from here.
      else if (a == 6) player_toast_ex(i18n("A outra versão termina aqui: o áudio deste arquivo continua"), 5000, "aj_audio-lines", PLR_TOM_LIMITE);
      else if (a == 4 && ajustes_audio_externo_aviso()) {   // Settings: the message can be hidden (the fix still happens)
        snprintf(t, sizeof t, i18n("Audio sync adjusted by itself (%s)."), v); player_toast_ex(t, 3000, "aj_audio-lines", PLR_TOM_FEITO); } }
    if (audioext_reconexao_consumir())
      player_toast_ex(i18n("The source slowed down: reconnecting…"), 3500, "aj_wifi-off", PLR_TOM_LIMITE);
    { int l = audioext_lento_consumir();
      if (l == 1) player_toast_ex(i18n("The other version downloads slowly: opening it again…"), 3500, "aj_loader", PLR_TOM_LIMITE);
      else if (l == 2) player_toast_ex(i18n("This version downloads too slowly. Pick another one in the audio menu."), 7000, "aj_triangle-alert", PLR_TOM_FALHA);
      else if (l == 3) player_toast_ex(i18n("This version doesn't respond. Pick another one in the audio menu."), 7000, "aj_triangle-alert", PLR_TOM_FALHA); }
    if (audioext_voltou_padrao_consumir())
      player_toast_ex(i18n("O áudio da outra versão falhou antes. Tocando o original."), 5000, "aj_audio-lines", PLR_TOM_LIMITE);
    if (audioext_tocando() && !extVisto) {
#if defined(NV_TPK) || defined(NV_WEBOS)
      snprintf(t, sizeof t, i18n("Audio from: %s"), audioext_nome());
#else
      snprintf(t, sizeof t, i18n("Audio from: %s · CH+/CH- to sync"), audioext_nome());
#endif
      player_toast_ex(t, 4000, "aj_audio-lines", PLR_TOM_INFO);
    }
    { int corte, vel;
      if (audioext_diferenca_consumir(&corte, &vel)) {
#if defined(NV_TPK) || defined(NV_WEBOS)
        if (vel) snprintf(t, sizeof t, "%s", i18n("This version plays at another speed: the sync corrects it."));
#else
        if (vel) snprintf(t, sizeof t, "%s", i18n("Esta versão tem outra velocidade. Sincronize no menu de áudio."));
#endif
        else snprintf(t, sizeof t, i18n(corte > 0 ? "This version is %d s longer (another cut): the sync may drift."
                                                  : "This version is %d s shorter (another cut): the sync may drift."),
                      corte > 0 ? corte : -corte);
        player_toast_ex(t, 6000, "aj_triangle-alert", PLR_TOM_LIMITE);
      } }
    extVisto = audioext_tocando(); }
  // Picked or turned off in the menu: the saved source learns it now.
  { static unsigned gerGuardada;
    if (gerGuardada != audioext_pedido_geracao()) { gerGuardada = audioext_pedido_geracao(); lembrarAudioAgora(); } }
  if (comVideo && audioext_tocando()) {
    static unsigned prefGer;
    static double prefFim = -1;
    unsigned ger = audioext_pedido_geracao();
    if (ger != prefGer) { prefGer = ger; prefFim = -1; }
    IntroTrecho tr[8];
    int nt = intro_trechos(tr, 8);
    for (int i = 0; i < nt; i++)
      if (tr[i].inicio > posSeg && tr[i].inicio - posSeg < 25 && tr[i].fim > tr[i].inicio && tr[i].fim != prefFim) {
        prefFim = tr[i].fim;
        audioext_salto_previsto(puloDestino(tr[i].fim));
        break;
      }
  }
#ifdef NV_TOUCH_UI
  playerTelaAtualizar();
#endif
  NV_PASSO("player: inicio");
  if (retido) { player_validar_retido(agora); return; }
  if (comVideo && juntos_precarregando() && video_tocando()) player_juntos_pausar(1);
  if (aberto || mini) atualizarIdentidade();
#ifdef NV_TPK
  // A TV recusou um seek e o arquivo nao tem indice nenhum (mkvfix.h): diz,
  // em vez de o video seguir como se a tecla nao tivesse feito nada.
  if (video_tpk_aviso_busca() && comVideo) player_toast_ex(i18n("Este arquivo não deixa avançar ou voltar nesta TV"), 5000u, "aj_skip-forward", PLR_TOM_LIMITE);
#endif
  // DV EM MKV NASCE NO PONTO SALVO: enquanto a retomada nao foi pedida ao
  // player da TV, a troca para o caminho do DV espera (video.c, iniciarDts le o
  // seek pendente). Sem ponto salvo nao ha o que esperar.
  video_dv_segurar(comVideo && !retomadaAplicada && (retomarPct > 0 || retomarSeg > 0.0) && !ehCanal());
  dvAgora = agora;
  dvTelaAtualizar(dt, agora);
  // AUDIO QUE A TV NAO TOCA (uMS errorCode 200, registro 1545): o video segue
  // mudo, e sem isto a pessoa nao tinha como saber que era a fonte e nao o
  // volume. Um aviso por sessao, 6 s, no lugar do de proporcao.
  if (comVideo && !avisouAudio && video_audio_nao_suportado()) {
    avisouAudio = 1;
    snprintf(toastTexto, sizeof toastTexto, "%s",
             i18n("Esta TV não toca o áudio desta fonte. Troque a fonte ou o áudio."));
    snprintf(toastIcone, sizeof toastIcone, "aj_volume-x"); toastCor = PLR_TOM_FALHA;
    toastAte = agora + 6000;
  }
  // SEEK RECUSADO 3x pelo pipeline (webOS "seek Failure"): a fonte segue de
  // onde esta; um aviso por sessao em vez de pular o link.
  { static int seekAvisado, seekProtegido;
    static unsigned seekGeracao;
    if (!comVideo) seekAvisado = seekProtegido = 0;
    else {
      if (seekGeracao != fonteAcaoGeracao) {
        seekGeracao = fonteAcaoGeracao;
        seekAvisado = seekProtegido = 0;
      }
      int recusou = video_seek_desistiu();
#ifdef NV_TPK
      recusou = recusou || vooDesistiu;
#endif
      int aviso = recusou || seekprobe_resultado(video_url_atual()) == 1;
      // Um salto recusado nao e "Do inicio" escolhido pelo dono, mas vale a
      // mesma guarda: a sessao ficou antes do ponto antigo sem poder saltar,
      // e sair cedo nao pode apagar uma retomada valida. A sonda so avisa: um
      // salto para dentro do buffer pode dar certo mesmo quando o host ignora
      // Range. Armar fora do toast, porque ele pode ter saido antes da recusa.
      // recomecoPedido liga o ponto do ARQUIVO e o parcial da reassistida;
      // recomecoArmar sozinho so protegia o registro local.
      if (recusou && !seekProtegido) {
        seekProtegido = 1;
        recomecoPedido = 1;
        recomecoPontoArquivoIni = -1.0; recomecoPontoArquivoId = -1;
  recomecoPontoArquivoItem = -1; recomecoPontoArquivoUsenet = -1;
        if (!sessaoRewatch) recomecoArmar();
        else memset(&recomeco, 0, sizeof recomeco);
      }
      if (aviso && !seekAvisado) {
        seekAvisado = 1;
        player_toast_ex(i18n("Não foi possível pular para esse ponto. Seguindo daqui."), 5000, "aj_triangle-alert", PLR_TOM_FALHA);
      }
    }
  }
  // F07: the seek cache turned itself off (no free space at open, or the disk
  // filled up mid-session). Playback goes on; one short notice per session.
  if (comVideo) { const char *av = cacheboost_cache_aviso();
    if (av) player_toast_ex(i18n(av), 5000, "aj_database", PLR_TOM_LIMITE); }
  { static int reconVisto;
    int t = comVideo ? video_reconectando() : 0;
    int preparo = 0;
#ifdef NV_TPK
    if (t) preparo = video_tpk_reconexao_preparo();
#endif
    if (t && !preparo && inicioPlay.quadro && !pausaPessoa && !scrubbing &&
        !retomarDialogo && !durDivDialogo && !buscaEmVoo() && !video_pausa_confirmada())
      playinicio_parada_aviso(&inicioPlay, SDL_GetTicks());
    recuperacaoAtualizar(agora, t, preparo);
    if (t && t != reconVisto && !recuperacao.ativa) {
      // Arquivo sendo preparado para o seek (mkvfix): nao e a rede.
      if (preparo) {
        snprintf(toastTexto, sizeof toastTexto, "%s", i18n("Preparando o arquivo para avançar…"));
        snprintf(toastIcone, sizeof toastIcone, "aj_loader"); toastCor = 0;
      } else {
        snprintf(toastTexto, sizeof toastTexto, "%s", i18n("Conexão caiu, reconectando…"));
        snprintf(toastIcone, sizeof toastIcone, "aj_wifi-off"); toastCor = PLR_TOM_LIMITE;
      }
      toastAte = agora + 5000;
    }
    reconVisto = t; }
#ifdef NV_TPK
  // SEEK SEGURADO pela sonda do mkvfix (normalmente 0,2-0,4 s): passou de
  // meio segundo, diz o que esta acontecendo em vez de parecer travado.
  { static int segVisto;
    unsigned seg = comVideo ? video_tpk_seek_segurado_ms() : 0;
    if (seg >= 500u && !segVisto) {
      snprintf(toastTexto, sizeof toastTexto, "%s", i18n("Preparando o arquivo para avançar…"));
      snprintf(toastIcone, sizeof toastIcone, "aj_loader"); toastCor = 0;
      toastAte = agora + 2500;
    }
    segVisto = seg >= 500u; }
#endif
  janelaPasso(agora);
  if (!aberto) return;

  entrada = playerAnimReduzida()
          ? passoFadeReduzido(entrada, saindo ? 0.0f : 1.0f, dt)
          : anim_mola(entrada, saindo ? 0.0f : 1.0f, dt, NV_MOLA_TELA);
  // ZAPPING: o prazo do debounce vence aqui. O banner segura o OSD longe enquanto
  // ha troca pendente; o deslocamento vira o pedido que o app executa.
  if (ehCanal()) {
    int off = 0;
    bannerAV = anim_mola(bannerAV, avZapSalto() ? 1.0f : 0.0f, dt, NV_MOLA_FOCO);
    if (aovivo_zap_pronto(&zapEst, agora, &off)) pedZap += off;   // app.c pode ainda nao ter lido o anterior
    avGestoPasso(agora);
    { int n; if (ltv_dig_pronto(&digitosCanal, agora, &n)) pedNumero = n; }
    avRelogioAoVivo(agora);
    avMedidaPasso(agora);
    avTurboPasso(agora);
  } else {
    bannerAV = 0.0f;
  }
  // Marca o primeiro quadro COM IMAGEM. E daqui que a guia parental conta o
  // tempo dela — contar da abertura da tela faria a guia gastar o prazo
  // enquanto o app ainda procurava fonte, e ela sumiria antes de o filme
  // aparecer.
  // webOS: pronto ja sobe no loadCompleted. A posicao em reproducao e o
  // sinal de quadro usado pelo log do backend, nao apenas a preparacao.
  if (memQuadroPendente && comVideo && video_pronto() && video_tocando() &&
#ifdef NV_APPLE_AVPLAYER
      video_apple_quadro_pronto()
#elif defined(NV_ANDROID)
      video_quadro_visto()
#else
      video_pos_amostra(NULL) > 0.0
#endif
      ) {
    memQuadroPendente = 0;
    memlog_evento("primeiro-quadro");
    // FE_PRONTO e o primeiro quadro (PLANO 2.2), nao o loadCompleted: no webOS
    // o pronto sobe cedo e a imagem so chega quando o pipeline anda (tocando
    // com a posicao avancando, o mesmo sinal do "primeiro-quadro" do memlog).
    // A posicao e a AMOSTRA nativa (currentTime/quadro do backend): o alvo
    // que video_buscar escreve na posicao mostrada antes do seek acontecer —
    // a retomada busca antes do primeiro currentTime — nao e prova de quadro.
    // Um por abertura: prontoAnel rearma junto do FE_ABRIR em farolAbrir.
    if (!prontoAnel) {
      prontoAnel = 1;
      // `a` mede da abertura da fonte CORRENTE (loadEm, rearmado em toda
      // carga nova), nao da sessao do player — a segunda fonte entregue
      // minutos depois da primeira gravaria o tempo inteiro da sessao.
      farol_ev(FM_PLAYER, FE_PRONTO, 0,
               (int32_t)(SDL_GetTicks() - (loadEm ? loadEm : abertoEm)),
               retomarPct, NULL);
    }
    if (medirAbertura && !ehCanal()) {
      printf("[player] play->first-frame %u ms (load->first-frame %u ms)\n",
             (unsigned)(SDL_GetTicks() - abertoEm), loadEm ? (unsigned)(SDL_GetTicks() - loadEm) : 0u);
      fflush(stdout);
    }
  }
  // A fonte que toca, para lembrarFonte (barato: so copia quando a URL muda).
  if (comVideo && video_pronto() && !ehCanal()) fonteTocandoCopiar();
  if (!inicioImagem && comVideo && video_pronto()) {
    inicioImagem = agora;
    if (!recuperandoNaIlha()) acordar();
    if (medirAbertura && !ehCanal()) {
      printf("[player] pronto em %u ms desde a abertura (retomada %d%%)\n",
             (unsigned)(SDL_GetTicks() - abertoEm), retomarPct);
      // O TRECHO QUE O LOG NAO SEPARAVA (#202): da URL entregue ao pipeline ate
      // a imagem. O resto do "pronto em" e busca, verificacao e debrid.
      if (loadEm) printf("[player] load->pronto %u ms\n", (unsigned)(SDL_GetTicks() - loadEm));
      fflush(stdout);
    }
  }
  if (saindo && saidaIlhaDesde && prepararRetencao &&
      (video_pausa_confirmada() ||
       (Sint32)(SDL_GetTicks() - saidaIlhaDesde) >= (Sint32)PLR_SAIDA_ILHA_TETO_MS)) {
    printf("[player] saida para a ilha em %d ms (pausa %d)\n",
           (int)(Sint32)(SDL_GetTicks() - saidaIlhaDesde), video_pausa_confirmada());
    fflush(stdout);
    entrada = 0.0f;
  }
  if (saindo && entrada < 0.02f) { aberto = 0; saindo = 0; entrada = 0.0f; saidaIlhaDesde = 0; avisarCascaAberto(0); return; }
  { void (*dp)(void) = dvr_passo;
    if (dp && (int)(agora - dvrPassoEm) >= 500) {
      dvrPassoEm = agora;
      dp();
    }
  }
  if (aberto && !saindo && ehCanal() && !erroFonte && !mini && !miniGuia) {
    // Com o turbo, a queda depois da imagem e do vigia do app: a mesma fonte
    // primeiro, outra variante so quando ela nao voltar.
    if (comVideo && video_falhou() && !(liveturbo_disponivel() && avMed.noAr && !strncmp(avMed.canal, player_id_canal(), sizeof avMed.canal - 1))) {
      if (avFailoverTentar("video_falhou")) return;
    } else if (comVideo && !esperandoFonte && tocando && video_bufferando_ms() >= 10000) {
      if (avFailoverTentar("stall")) return;
    }
  }

  // Havendo pipeline, posicao e duracao vem DELE; o dt so serve para as
  // animacoes. O relogio somado continua existindo para quando nao ha video
  // (no Mac, ou se a fonte falhar): sem ele a barra ficaria parada em zero e a
  // tela mentiria dizendo que nada acontece.
  // O retangulo depende da proporcao do QUADRO, e ela so existe quando o
  // videoInfo chega — segundos depois da abertura. Sem esta releitura o modo
  // ficaria calculado com o chute de 16:9 para sempre, e num arquivo 3840x1606
  // (que e o caso real medido nesta TV) o "Original" cortaria a imagem.
#ifdef NV_ANDROID
  if (!comVideo) aspPendente = 0;   // fonte fechada: cancela
  else if (aspPendente && video_pronto()) {
    // video_pronto() = primeiro quadro renderizado (EV_PRIMEIRO_QUADRO).
    // Espera a superficie ESTAVEL (ultima recriacao do HDR/DV, NvPlayer.kt);
    // o prazo de seguranca evita ficar neutro para sempre.
    if (!aspProntoDesde) aspProntoDesde = agora | 1;
    if (!aspLiberarEm) {
      if (video_superficie_estavel()) aspLiberarEm = agora + ASP_ASSENTA_MS;
      else if ((int)(agora - aspProntoDesde) >= (int)ASP_SEGURANCA_MS) aspLiberarEm = agora;
    }
    else if ((int)(agora - aspLiberarEm) >= 0) {
      aspPendente = 0;
      printf("[aspect] aplicado apos primeiro quadro: %d\n", aspecto);
      fflush(stdout);
      aplicarAspecto();
    }
  }
#endif
  if (comVideo) {
    static int ultLarg, ultAlt;
    int prontoAgora = video_pronto();
    int lw, lh;
    int decoderAgora = decoderDimensoesVideo(&lw, &lh);
    if ((prontoAgora && !aspProntoVisto) || (decoderAgora && !aspDecoderVisto) ||
        lw != ultLarg || lh != ultAlt) {
      ultLarg = lw; ultAlt = lh;
      aplicarAspecto();
    }
    aspProntoVisto = prontoAgora;
    aspDecoderVisto = decoderAgora;
  } else aspProntoVisto = aspDecoderVisto = 0;

  // DECISAO 10/12 (F11-27 / M9): "Mais como este" e "A seguir" sao 100% overlay
  // sobre o video 1920x1080 intacto — zero recuo/redimensionamento do plano HW.
  encolheAlvo = 0.0f;
  encolheT = 0.0f;
  encolhe = 1.0f;

  // Fim do avanco por inatividade: o controle nao manda KEYUP confiavel, entao
  // quem decide que a pessoa soltou e o silencio.
#ifdef NV_SHOT_HOOKS
  if (shotBusca) {
    if (!scrubbing) scrubInicio = posSeg;
    scrubbing = 1; posVisSolto = 1; scrubUltimo = agora;
  }
#endif
  if (scrubbing && !capFoco && agora - scrubUltimo > salto_fim_ms(ajustes_seekr_ligado())) terminarSalto();

  medirAssistido();
    { static Uint32 vodPosEm; static double vodPos; static int vodLogado;
      unsigned agora = SDL_GetTicks(), buf = video_bufferando_ms();
      double pos = video_pos();
      static Uint32 vodCarga;
      int suspenso = pausaPessoa || scrubbing || retomarDialogo || durDivDialogo ||
                     !retomadaAplicada || buscaEmVoo() || (comVideo && !tocando && video_pausa_confirmada());
      int medirParada = playinicio_observando(&inicioPlay) && comVideo && !suspenso;
      if (medirParada && buf >= 250u) inicioParada(agora);
      if (suspenso) playinicio_trava_corte(&inicioPlay);
      // Uma pausa longa ou uma troca de fonte não envelhece o relógio de parada.
      if (suspenso || !comVideo || !video_pronto() || ehCanal() || vodCarga != loadEm) {
        vodPos = pos; vodPosEm = agora; vodLogado = 0; vodCarga = loadEm;
      }
      else if (pos > vodPos + 0.05) { vodPos = pos; vodPosEm = agora; vodLogado = 0; }
      // A seek BACK also moves: the position drops under vodPos and must not
      // read as a stop (log of 23/10). This is platform-independent: without
      // it, a long backward seek on webOS/Android looks frozen until playback
      // reaches the pre-seek position again and can trigger the auto-heal.
      else if (pos < vodPos - 0.5) { vodPos = pos; vodPosEm = agora; vodLogado = 0; }
      // UMA linha por PARADA, nao por quadro: a condicao antiga tinha
      // `|| buf == 0`, e `buf` e o buffering AGORA — que continua 0 enquanto o
      // pipeline nao entrega nada. A propria linha reincidia no frame seguinte
      // (1362 linhas num registro, 1300 em 30 s no harness) e a evidencia do
      // #681 era cortada do log. Agora `vodLogado` e a unica garantia, e ele so
      // volta a zero quando a posicao anda de novo. Pausa DA PESSOA nao e
      // parada: nao conta.
      else if (vodPosEm && (unsigned)(agora - vodPosEm) >= 8000u && !vodLogado && !pausaPessoa) {
        vodLogado = 1;
        if (medirParada) inicioParada(agora);
        farol_ev(FM_PLAYER, FE_PARADO, 1, (int32_t)(agora - vodPosEm), (int32_t)buf, NULL);
        { int itens = 0; long bytes = 0; char mem[96] = "";
          tex_estatisticas(&itens, NULL, &bytes, NULL, NULL);
          memlog_amostra(mem, sizeof mem);
          printf("[player] VOD parado pos=%.3f idade=%ums buffering=%u pronto=%d tocando=%d gpu-cache=%d %.1fMB%s quem=pipeline\n",
                 pos, (unsigned)(agora - vodPosEm), buf, video_pronto(), video_tocando(),
                 itens, bytes / 1048576.0, mem); }
        fflush(stdout);
      } }
#ifdef NV_TPK
  vooPasso(agora);
#endif
  if (fontePrincipal() && video_ativo()) {
    double d = video_duracao();
    // AVANCANDO, a posicao e a que o dono escolheu. Ler video_pos() aqui era o
    // que fazia a barra pular de volta a cada repeticao de tecla.
#ifdef NV_TPK
    // Seek in flight: the target, never the stale position (vooAtivo).
    if (!scrubbing && vooAtivo) posSeg = (float)vooAlvo;
    else
#endif
    if (!scrubbing) posSeg = (float)video_pos();
    // Move a janela de colheita da legenda ASS embutida (#92). Barato: so
    // acorda o fio quando a posicao andou meio segundo.
    NV_PASSO("player: mkvass/legsync");
    mkvass_passo(posSeg);
    // #772: o salto de posicao (seek, reconexao, descontinuidade de PTS) e
    // medido no numero do VIDEO — posSeg aqui e o currentTime cru do pipeline
    // (no TPK, o alvo do seek em voo). O relogio da legenda limita a leitura
    // (relogio_ler) e para durante a reconexao: por ele o quadro ASS velho
    // sobreviveria a troca de cena inteira.
    assrender_posicao_video(posSeg);
    // Folga do buffer de video para a VARREDURA pausar (webOS informa o fim
    // do buffer; no Tizen video_buffer_fim e 0 = desconhecido, sem pausa).
    { double bf = video_buffer_fim();
      mkvass_folga(bf > 0.5 ? bf - (double)posSeg : -1.0);
      // F05: troca de fonte, seek e buffer curto cancelam/pausam o AutoSync.
      // Reserva por audio (Android): os ajustes locais ligam a reserva e a
      // leitura dos trechos do filme em rede movel.
      legsync_auto_habilitar(ajustes_legenda_sync_auto());
      legsync_audio_habilitar(ajustes_legenda_sync_audio());
      legsync_audio_dados_moveis(ajustes_legenda_sync_audio_movel());
      legsync_passo(xtream_url_limitada(video_url_atual()) ? "" : video_url_atual(), posSeg, bf > 0.5 ? bf - (double)posSeg : -1.0,
                    scrubbing || video_bufferando_ms() > 0, agora);
      pfPasso(bf > 0.5 ? bf - (double)posSeg : -1.0); }
    NV_PASSO("player: duracao/miniaturas/resto");
    if (d > 1.0) {
      duracaoSeg = (float)d; duracaoReal = 1;
      durFonteAtualizar(d, agora);
      if (durFonteForaCache) return;
      if (!retomarDialogo && !pfTroca) durDivAtualizar(d);
    }
    durFonteContagem(agora);
#ifdef NV_ANDROID
    // MINIATURAS NO APARELHO: enquanto o titulo ABRE (antes do audio), o decoder das miniaturas ja nasce.
    // O PLAYER PRIMEIRO (2.0.9, regra do .tpk): a leitura lateral espera o player ter os primeiros bytes (ou o
    // primeiro quadro, numa fonte que nao conta bytes) e nunca comeca num host na pausa de recusa (rede.c #385).
    if (!video_pronto() && !ehCanal() && ajustes_seekr_ligado() && seekr_provedor_e(miniatura_provedor())) {
      VideoStats vs;
      video_estatisticas(&vs);
      if ((vs.bytes > 0 || video_quadro_visto()) && !rede_calma_falta(video_url_atual()))
        miniatura_preaquecer(video_url_atual(), video_cabecalhos());
    }
#endif
    // MINIATURAS DO SEEKR: so com a duracao REAL (o servico escolhe a versao
    // da folha por ela) e uma vez por titulo — seekr_pedir ignora o repetido.
    if (d > 60.0 && video_pronto() && !ehCanal() && ajustes_seekr_ligado()) {
      const CatItem *cs = item();
      if (!seekr_provedor_alternativo()) {
        if (cs && !strncmp(cs->imdb, "tt", 2))
          seekr_pedir(cs->imdb, strcmp(cs->tipo, "series") ? 0 : epT,
                      strcmp(cs->tipo, "series") ? 0 : epE, (long)(d * 1000.0));
      } else {
        // OPENSEEK (servidor proprio): a URL e os cabecalhos do que esta
        // tocando vao no corpo de um POST com TLS fixado (openseek.c). Barato a
        // cada passo: so copia o que mudou; o trabalho e de outro fio.
        const Stream *st = stream_item(stream_atual());
        int serie = cs && !strcmp(cs->tipo, "series");
        SeekrFonte f = { cs ? cs->imdb : "", serie ? epT : 0, serie ? epE : 0,
                         (long)(d * 1000.0), video_url_atual(), video_cabecalhos(),
                         st ? st->tamanhoBytes : 0, st ? st->videoHash : "",
                         st ? st->arquivo : "", (long)(posSeg * 1000.0f),
                         (long)(video_pos() * 1000.0), scrubbing,
                         video_pronto(), video_tocando(), video_bufferando_ms(),
                         video_dts_estado(), ajustes_miniatura_largura(), video_buffer_fim() };
        if (cs) openseekAltPasso(cs->imdb, serie ? epT : 0, serie ? epE : 0, (long)(d * 1000.0), posSeg);
        { double bf2 = video_buffer_fim(); long bm = bf2 > 0.5 ? (long)((bf2 - (double)posSeg) * 1000.0) : -1;
          if (bm < 0 && bf2 > 0.5) bm = 0;
          openseek_contrib_telemetria(bm, video_bufferando_ms() > 0); }      // saude da reproducao (so conta com uma contribuicao ativa)
        seekr_pedir_fonte(&f);
      }
    }
#if defined(NV_TPK) || defined(NV_WEBOS)
    // RECARGA webOS (PR 680 etapa B, r2): a revisao de carga zera pronto/
    // tocando (video.c) e o gate acima para de publicar — o worker ficava com
    // pronto=1/tocando=1 velhos e seguia decodificando com o decoder aberto
    // ate o heartbeat de 6 s vencer. Republica o estado no job ATIVO: nunca
    // cria outro, e na retomada o gate de cima reassume o fluxo de sempre.
    if (d > 60.0 && !video_pronto() && !ehCanal() && ajustes_seekr_ligado() &&
        seekr_provedor_e(miniatura_provedor())) {
      SeekrFonte f = { "", 0, 0, (long)(d * 1000.0), video_url_atual(), video_cabecalhos(),
                       0, "", "", (long)(posSeg * 1000.0f),
                       (long)(video_pos() * 1000.0), scrubbing,
                       video_pronto(), video_tocando(), video_bufferando_ms(),
                       video_dts_estado(), ajustes_miniatura_largura(), video_buffer_fim() };
      miniatura_tv_fonte_estado(&f);
    }
#endif
    // A PAGINA DO TITULO (Pagina corrida) mostra os capitulos depois: guarda a
    // lista e, a cada 5 s, as fotos que a fabrica de miniaturas ja fez.
    if (d > 60.0 && !ehCanal() && item() && item()->imdb[0]) capitulosGuardar(d, agora);
    // CHAPTER STARTS to the thumbnail maker (seekr_capitulos): it makes them
    // right after the scrub point, so the chapter row has its pictures within
    // the first ~50 s. Sent again only when the list changes (capmkv fills it
    // from another thread as the file's head is read).
    if (d > 60.0 && !ehCanal() && ajustes_seekr_ligado()) {
      MkvCap cc[MKV_MAX_CAPS]; double ini[MKV_MAX_CAPS], soma = d;
      int nc = capitulosDoArquivo(cc, MKV_MAX_CAPS), i;
      for (i = 0; i < nc; i++) { ini[i] = cc[i].inicio; soma += cc[i].inicio * (i + 1); }
      if (nc != capEnviadosN || soma != capEnviadosSoma) { capEnviadosN = nc; capEnviadosSoma = soma; seekr_capitulos(ini, nc, d); }
    }
    // Retomada so com o pipeline ASSENTADO: pronto + tocando (ou 2,5 s depois
    // de pronto, para quem abre pausado). Seek logo no loadCompleted e o que o
    // uMS recusa com "seek Failure" (#246).
    // O PRELOAD DO CAMINHO PROPRIO (DV/DTS, video_iniciando) nao e "abrir
    // pausado": la o seek recarrega o fluxo inteiro (native-seek-reload) e o
    // primeiro quadro ainda vem sozinho. Espera o `playing`.
    static Uint32 prontoDesde;
    if (retomadaAplicada || !video_pronto()) prontoDesde = 0;
    else if (!prontoDesde) prontoDesde = agora | 1;
    // A pergunta espera a tela Dolby Vision sair: as duas moram no centro.
    if (!retomadaAplicada && !retomarDialogo && !dvtela_ativa() && video_pronto() && d>1.0 &&
#ifdef NV_ANDROID
        1
#elif defined(NV_APPLE_AVPLAYER)
        (!retomadaNaPreparacao || video_retomada_inicial_estado() != 0)
#else
        (pfSegurando || pfDevido || video_tocando() || (!video_iniciando() && (int)(agora - prontoDesde) >= 2500))
#endif
        && pfPontoPronto(d)) {
      // O ponto salvo podia caber no filme anterior e cair depois do fim
      // desta fonte. A pergunta P8 ja o recusa. O caminho automatico tambem
      // precisa recusar, inclusive quando Continuar assistindo pulou a pergunta.
      // O ponto vindo da fonte anterior tem 5 s de folga: o mesmo arquivo
      // caido no fim continua sendo buscado.
      double pontoFim = retomarFonteSeg >= 0.0 ? retomarFonteSeg : retomarSeg;
      int foraDaFonte = (retomarFonteSeg >= 0.0 ? pontoFim > d + 5.0 && !juntos_no_player()
                                                : pontoFim >= d && !posPedida.usada) &&
                        !ehCanal() && !partesAtiva();
      // Tocar um trecho da fonte curta e trocar de novo nao solta a guarda.
      if (!foraDaFonte && pontoRecusado &&
          (retomarFonteSeg < 0.0 || retomarFonteSeg >= pontoRecusadoSeg)) {
        // Esta fonte comporta o ponto: a guarda da fonte curta acabou.
        pontoRecusado = 0;
        if (!recomecoPedido) recomeco.ativo = 0;
      }
      if (foraDaFonte) {
        int estado = -1;
#if defined(NV_ANDROID) || defined(NV_TPK) || defined(NV_APPLE_AVPLAYER)
        if (retomadaNaPreparacao) estado = video_retomada_inicial_estado();
#elif defined(NV_WEBOS) || defined(NV_DESKTOP_MPV)
        if (retomadaNaPreparacao && video_pos() > 1.0) estado = 1;
#endif
        // Se o host ja abriu no fim, volta uma vez. Enquanto a abertura
        // estiver pendente, o proximo quadro consulta a confirmacao.
        if (estado != 0) {
          if (estado > 0 && comVideo) {
            buscarConfirmado(0.0);
            // A barra e os observadores deste quadro ja leem a origem.
            if (!scrubbing) { posSeg = 0.0f; posVisSolto = 0; }
          }
          // A recusa vale so para esta fonte. Outra candidata do mesmo
          // filme pode comportar o ponto original sem redefinir o episodio.
          retomadaAplicada = 1;
          // Sair cedo desta fonte nao pode apagar o ponto salvo.
          pontoRecusadoSeg = pontoRecusado ? fmax(pontoRecusadoSeg, pontoFim) : pontoFim;
          pontoRecusado = 1;
          recomecoArmar();
          desfazerLargar();
          if (pfSemCasar)
            player_toast_ex(i18n("Esta fonte é mais curta. Começando do início, com seu progresso guardado."),
                            6000, "aj_triangle-alert", PLR_TOM_LIMITE);
          pfSemCasar = 0;
        }
      } else if (retomarFonteSeg < 0.0 && !posPedida.usada && !ehCanal()) {
        // Continuar dispensa a pergunta, mas respeita o piso do progresso.
        // A posição escolhida na lista de capítulos dispensa as duas regras.
        double alvoP8 = retomarSeg > 0.0 ? retomarSeg : (retomarPct > 0 ? d * retomarPct / 100.0 : 0.0);
        if (!retomarPerguntado && player_regra_perguntar_retomar(alvoP8, d, retomarPct, ajustes_cw_concluido(),
                                           semRetomada, sessaoPassiva, partesAtiva(), juntos_no_player())) {
          inicioDialogo("pergunta");
          retomarDialogo = 1;
          retomarBotao = 0;
          retomarPerguntado = 1;
          retomarPergPos = alvoP8;
          retomarPergDur = d;
          retomarPergSeekFeito = 0;
          // O quadro por tras da pergunta tem de estar NO PONTO SALVO. Preparacao
          // aplicada (ou pendente): ja esta, zero seek. Recusada (estado < 0, ou o
          // webOS fora do ponto / so com percentual): o seek unico acontece agora,
          // nunca depois do OK.
#if defined(NV_ANDROID) || defined(NV_TPK) || defined(NV_WEBOS) || defined(NV_APPLE_AVPLAYER) || defined(NV_DESKTOP_MPV)
          if (comVideo && !retomadaPreparada(alvoP8)) {
            marco("abrir: seek para o ponto salvo (pergunta P8)");
            buscarConfirmado(alvoP8);
            retomarPergSeekFeito = 1;
          }
#endif
          retomarAnim = 0.0f;
          retomarCurva = (PlrCurvaAnim){0};
          retomarAnimAtivo = 0;
          visivel = 0;
          if (comVideo) video_pausar(1);
          tocando = 0;
        } else if (retomarPerguntado && !desfazer.nao && !desfazer.estado &&
                   player_regra_perguntar_retomar(alvoP8, d, retomarPct, ajustes_cw_concluido(),
                                           semRetomada, sessaoPassiva, partesAtiva(), juntos_no_player())) {
          desfazerArmar(alvoP8, d);
        } else if (alvoP8 > 0.0 && alvoP8 <= PLAYER_RETOMAR_MIN_SEG) {
          // <= 2:00: comeca do inicio. O host aplica o mesmo piso ao percentual e
          // responde "sem ponto" (-1): ja esta em 0:00. So volta se ele abriu
          // adiante (a duracao dele e outra e o ponto passou de 2:00 la).
#if defined(NV_ANDROID) || defined(NV_WEBOS) || defined(NV_TPK) || defined(NV_NATIVE_SEEK_TEST) || defined(NV_APPLE_AVPLAYER) || defined(NV_DESKTOP_MPV)
          if (retomadaNaPreparacao && comVideo && retomadaPreparada(alvoP8)) {
            buscarConfirmado(0.0);
            if (!scrubbing) { posSeg = 0.0f; posVisSolto = 0; }
          }
#endif
          // O percentual pode ultrapassar o piso na proxima candidata.
          retomadaAplicada = 1;
        }
      }
      if (!foraDaFonte && !retomadaAplicada && !retomarDialogo) {
#if defined(NV_ANDROID) || defined(NV_APPLE_AVPLAYER)
      // O ack chega antes do prepare. Se a ponte/Media3 recusou a posicao,
      // recua ao seek de sempre; pendente nunca vira um segundo seek.
      int estado = retomadaNaPreparacao ? video_retomada_inicial_estado() : -1;
      if (estado != 0) {
        retomadaAplicada = 1;
        if (estado > 0) marco("abrir: ponto salvo na preparacao");
        if (estado < 0 && (retomarFonteSeg >= 0.0 || retomarSeg > 0.0 || retomarPct > 0)) {
          buscarPontoSalvo(retomarFonteSeg >= 0.0 ? retomarFonteSeg :
                           retomarSeg > 0.0 ? retomarSeg : d * retomarPct / 100.0, retomadaNaPreparacao);
        }
      }
#elif defined(NV_TPK)
      // The host started at the point (1), or the app seeks now (-1). Waiting
      // (0, the host still seeking in Ready) never becomes a second seek.
      int estado = retomadaNaPreparacao ? video_retomada_inicial_estado() : -1;
      if (estado != 0) {
        retomadaAplicada = 1;
        if (estado > 0) marco("abrir: ponto salvo aplicado pelo host antes do Start");
        else if (retomarFonteSeg >= 0.0 || retomarSeg > 0.0 || retomarPct > 0) {
          buscarPontoSalvo(retomarFonteSeg >= 0.0 ? retomarFonteSeg :
                           retomarSeg > 0.0 ? retomarSeg : d * retomarPct / 100.0, retomadaNaPreparacao);
        }
      }
#elif defined(NV_WEBOS) || defined(NV_DESKTOP_MPV)
      // playTime.start has no explicit ack. If the pipeline's clock is already
      // at the exact target when playback settles, another seek would only make
      // the proxy discard useful bytes. Otherwise keep the old fallback.
      double ponto = retomarFonteSeg >= 0.0 ? retomarFonteSeg : retomarSeg;
      double alvo = retomarFonteSeg >= 0.0 ? retomarFonteSeg :
                    ponto > 0.0 ? ponto : d * retomarPct / 100.0;
#ifdef NV_DESKTOP_MPV
      int direta = retomadaNaPreparacao && ponto > 1.0;
#else
      // Nos capitulos curtos a barra otimista ou os primeiros segundos
      // do arquivo nao confirmam que o uMS ja aplicou o ponto na carga.
      int direta = retomadaNaPreparacao && (ponto > 10.0 ||
          (ponto > 1.0 && fabs(video_pos_amostra(NULL) - ponto) <= 0.5));
#endif
      retomadaAplicada = 1;
      if (direta && fabs(video_pos() - ponto) <= 3.0) {
#ifdef NV_DESKTOP_MPV
        marco("abrir: ponto salvo veio na abertura (mpv)");
#else
        marco("abrir: ponto salvo veio na abertura (webOS)");
#endif
      } else if (retomarFonteSeg >= 0.0 || ponto > 0.0 || retomarPct > 0) {
        buscarPontoSalvo(alvo, direta);
      }
#else
      retomadaAplicada=1;
      if(retomarFonteSeg>=0.0 || retomarSeg>0.0 || retomarPct>0) {
        buscarPontoSalvo(retomarFonteSeg >= 0.0 ? retomarFonteSeg :
                         retomarSeg > 0.0 ? retomarSeg : d*retomarPct/100.0, 0);
      }
#endif
      }
      if (retomadaAplicada && posPedida.usada) posPedidaLimpar();
    }
    NV_PASSO("player: playing state");
    tocando = video_tocando();
    desfazerPasso(agora);
    if ((durDivDialogo || retomarDialogo || pfSegurando) && tocando) { video_pausar(1); tocando = 0; }
    // Keep asynchronous platform opens paused until the room's scheduled start.
    if (juntos_precarregando() && tocando) player_juntos_pausar(1);
    if (tocando && retomadaAplicada && medirAbertura && !tocouMedido && !ehCanal()) {
      tocouMedido = 1;
      printf("[player] tocando em %u ms desde a abertura (retomada %d%%)\n",
             (unsigned)(SDL_GetTicks() - abertoEm), retomarPct);
      fflush(stdout);
    }
    // Uma linha por troca, para escolher um limiar com dado. Nada muda.
    if (durTrocaSeg > 1.0 && durTrocaNova && retomadaAplicada && duracaoReal && retomarFonteSeg >= 0.0 &&
        !esperandoFonte) {
      double (*pct)(double, double) = streamfitdur_diff_pct;
      if (pct && !durTrocaMesma && !(durTrocaReparo && durTrocaFonte == stream_atual())) {
        printf("[fonte] retomada ponto=%.0f dur_antes=%.0f dur_nova=%.0f dif=%.1f%%\n",
               retomarFonteSeg, durTrocaSeg, (double)duracaoSeg, pct(duracaoSeg, durTrocaSeg));
        fflush(stdout);
      }
      durTrocaSeg = 0;
    }
    // O primeiro quadro do backend pode ser um aviso de cache, o trecho
    // anterior à retomada ou uma prévia que o verificador ainda vai rejeitar.
    if (inicioPlay.ativo && !inicioPlay.quadro && !inicioPlay.falha &&
        tocando && retomadaAplicada && duracaoReal && !durFonteForaCache &&
        !durFonteManter && !pedProximaFonte && !durDivDialogo && !retomarDialogo &&
        !scrubbing && !esperandoFonte && !erroFonte && video_pronto() &&
        !buscaEmVoo() && !video_falhou() && fontePrincipal()) {
      if (playinicio_imagem(&inicioPlay, SDL_GetTicks(), sinalImagemPlay()) && !inicioPlay.desmentido)
        playhistorico_quadro((unsigned)(inicioPlay.sinalEm - inicioPlay.carga));
    }
    if (tocando && !scrubbing) retomandoSalto = 0;
    { const CatItem *ci = ehCanal() ? NULL : item();
      // Personal-server check-ins: start once playback really runs, progress
      // every 10 s, pause/resume immediately. Asked for EVERY title because a
      // regular "tt..." title can be playing from a Plex source; each module
      // ignores URLs it did not hand out, so addon playback is untouched.
      NV_PASSO("player: servers/activity");
      if (ci && !sessaoPassiva && !pfSegurando) servidores_reproducao_tick(video_url_atual(), posSeg, duracaoSeg,
                                         video_pronto() && tocando && !scrubbing);
      // A server-native item is not a social/Trakt title: never fed onward.
      if (ci && (jfid_e(ci->imdb) || !identidadeValida())) ci = NULL;
      // "ASSISTINDO AGORA" para os amigos, SO se a pessoa ligou o nivel 2 em
      // Ajustes (recomenda.c decide; com tudo desligado isto nao faz nada).
      // Filme/episodio de verdade, nunca o clipe curto de erro do provedor.
      if (ci && ci->imdb[0] && video_pronto() && duracaoSeg >= 120.0f)
        recomenda_atividade_passo(ci, tocando);
      // ATIVIDADE PARA O SOCIAL (atividade.h): inicio, progresso a cada 5 min
      // tocando e fim (90% ou creditos, pela MESMA regra da saida). Sem envio
      // permitido, atividade.c so acompanha o trecho e nada sai.
      if (ci && ci->imdb[0] && !pfSegurando && video_pronto() && duracaoSeg >= 120.0f) {
        double cr = credEfetivo();
        int concluiu = concluiuAgora(cr);
        atividade_player_passo(ci, epT, epE, posSeg, duracaoSeg, tocando && !scrubbing,
                               concluiu, dt);
        diariofontes_player_passo(ci, epT, epE, posSeg, duracaoSeg, tocando && !scrubbing,
                                  concluiu, dt);
        if (concluiu && !juntosDiarioFeito && juntos_no_player()) {
          const JsMotor *jm = juntos_motor();
          if (jm && jm->temSala) {
            registrarDiarioJuntos(ci, epT, epE);
            juntosDiarioFeito = 1;
          }
        }
      }
    }
    // #202: confere que o pipeline anda na velocidade pedida antes de usa-la.
    // So com o video tocando de verdade: pausa, busca e buffering fecham a
    // janela de medida. "ok" da plataforma com o video a 1x (passthrough na
    // TCL) desfaz o pedido e a folha avisa (faixas_atualizar).
    { int r;
      velmed_pedir(&velMed, video_velocidade_atual());
      r = velmed_passo(&velMed, monoSeg(), video_pos(),
                       comVideo && video_pronto() && tocando && !scrubbing &&
                       !video_bufferando_ms() && !ehCanal());
      if (r == VELMED_CONFIRMOU) vel_log(velMed.efetiva, "confirmada pelo relogio do pipeline");
      else if (r == VELMED_NAO_ANDOU) {
        vel_log(velMed.pedida, "pipeline seguiu a 1x: volta a 1x");
        video_velocidade_recusada();
        velmed_pedir(&velMed, VEL_NORMAL);
      } }
    // A legenda interpola na velocidade MEDIDA (relogio.h).
    // #710: enquanto a reconexao espera/recarrega (ou um seek ainda nao
    // pousou), a posicao que o pipeline devolve e a de ANTES da queda, nao a
    // do quadro no ar. Amostrar isso como "tocando" congela a legenda na
    // posicao da queda (ou recua ao zero do reopen) e ela volta fora de
    // sincronia; tratado como parado, o relogio segura a ultima posicao boa e
    // o primeiro valor real depois do seek dispara o salto.
    { int legParada = !tocando || scrubbing || video_reconectando()
#ifdef NV_TPK
                      || video_busca_em_voo()
#endif
                      ;
      relogio_taxa(&relLeg, velMed.efetiva / 100.0);
#if defined(NV_TPK) || defined(NV_ANDROID)
      /* Leitura carimbada pelo host (video.h, video_relogio_amostra): a hora em
       * que a TV leu a posicao, nao a hora em que a resposta chegou aqui. A
       * mesma parada do #710 vale para ela (o host ja descarta leitura pre-seek). */
      { double ap, ac, ai; unsigned sq; static unsigned sqAnt;
        if (video_relogio_amostra(&ap, &ac, &ai, &sq) && sq != sqAnt) {
          sqAnt = sq;
          relogio_amostra_carimbo(&relLeg, ap, ac, ai, !legParada);
        } }
#elif defined(NV_WEBOS) && ASS_NOVO
      /* webOS (new engine, 25/11/2026): uMS pushes currentTime, so every reading
       * is late by its delivery, never early. The webOS clock (#92) keeps the
       * least-delayed sample (relogio_amostra, max offset); it now gets the
       * moment each event ARRIVED instead of the next frame that read it (up to
       * a frame later). Seeks, pauses and reopens still go through the
       * relogio_amostra below, as before. */
      { double ap, ac, ai; unsigned sq; static unsigned sqAnt;
        if (video_relogio_amostra(&ap, &ac, &ai, &sq) && sq != sqAnt) {
          sqAnt = sq;
          relogio_amostra(&relLeg, ap, ac, !legParada);
        } }
#endif
      relogio_amostra(&relLeg, video_pos(), monoSeg(), !legParada); }
    // A cada 10 s: o numero cru do pipeline e o do relogio da legenda, no
    // mesmo instante. A diferenca e o que a interpolacao acrescenta (0..~250).
    { static double ultRel;
      double m = monoSeg();
      if (tocando && m - ultRel >= 10.0) {
        ultRel = m;
        printf("[relogio] pipeline=%.3f legenda=%.3f (%+.0f ms; amostra de %.0f ms atras)\n",
               video_pos(), relogio_ler(&relLeg, m), (relogio_ler(&relLeg, m) - video_pos()) * 1000.0,
               (m - relLeg.ultAgora) * 1000.0);
      } }
  } else if (!comVideo && tocando && !esperandoFonte && !erroFonte) {
    posSeg += dt;
    // Canal ao vivo nao "termina": o relogio reserva estourar em ~1h54 nao pode
    // derrubar o estado para pausado com a transmissao ainda no ar.
    if (posSeg >= duracaoSeg) { posSeg = duracaoSeg; if (!ehCanal()) tocando = 0; }
  }
  // BUSCA SUAVE (ver posVis). Desliza enquanto o dono avanca e ate assentar
  // depois de soltar; no resto do tempo e a posicao de verdade, sem atraso.
  if (scrubbing) {
    posVisSolto = 1;
    double de = posSeg;
    posSeg = anim_clamp(posSeg + seekgesto_quadro(&gesto, &seekPar, agora, dt), barraMin(), barraMax());
    { float v = seekgesto_vel(&gesto, &seekPar); if (v > scrubPicoVel) scrubPicoVel = v; }
    if (!scrubToque) recuarAutomatico(de, posSeg);
  }
  if (posVisSolto) {
    posVis = anim_mola2(&posVisV, posVis, posSeg, dt, PLR_BUSCA_MOLA);
    // Assentou, ou o pipeline demorou a confirmar a posicao nova: o teto de
    // 800 ms depois da ultima tecla impede a barra de ficar perseguindo um
    // video_pos() velho.
    if (!scrubbing && (fabsf(posVis - posSeg) < 0.25f || agora - scrubUltimo > 800))
      posVisSolto = 0;
  }
  if (!posVisSolto) { posVis = posSeg; posVisV = 0.0f; }
  if (scrubbing || posVisSolto)    // the reel follows the landing (snapped), every 10 s card passing by
    seekrolo_passo(&rolo, (float)pousoScrub(posSeg), dt, barraMin(), barraMax());
  else seekrolo_zerar(&rolo);

  // TRAKT "NOW WATCHING" (#179). Ate a 1.5.3 o Trakt so ouvia pause/stop, ao
  // SAIR: nunca havia /scrobble/start, e sem ele o episodio nao aparece em
  // "Now Watching" nem o progresso anda durante a exibicao. Start depois de
  // PLR_SCR_TOCOU_S de reproducao continua (o web espera 15 s: evita mandar a
  // cada troca de fonte); pause ao pausar. Mesma guarda do encerramento: fluxo
  // curto (<120 s, clipe de erro do provedor) e canal ao vivo nao falam.
  { int ok = fontePrincipal() && video_pronto() && video_ativo() && tocando && !scrubbing &&
             !saindo && !erroFonte && !esperandoFonte && !ehCanal() && !pfSegurando &&
             duracaoSeg >= 120.0f &&
             (partesAtiva() || !duracaoNaoEDoTitulo());   // PRONTO do trailer (129 s) nao e deste titulo
    static float tocouS;
    static int scrubAnterior;
    const CatItem *cs = item();
    if (cs && (jfid_e(cs->imdb) || !identidadeValida())) cs = NULL;
    if (ok && cs && cs->imdb[0]) {
      char id[64];
      if (epT >= 0 && epE > 0) snprintf(id, sizeof id, "%.*s:%d:%d", (int)strcspn(cs->imdb,":"), cs->imdb, epT, epE);
      else snprintf(id, sizeof id, "%s", cs->imdb);
      tocouS += dt;
      if (tocouS >= PLR_SCR_TOCOU_S) {
        { double sp = posSeg, sd = duracaoSeg;
          partesVirt(&sp, &sd, NULL);
          // START OVER: Trakt/Simkl retomam pelo ultimo scrobble; antes do
          // ponto antigo, nenhum sai (recomecoSegura).
          if (!recomecoSegura(sp, sd)) {
            scrobbleTrakt(SCR_EV_TOCANDO, cs, sp, sd, assistidoSeg, 0);
            simkl_scrobble(SCR_EV_TOCANDO, id, sp, sd, assistidoSeg, 0);
            mdbponte_scrobble(SCR_EV_TOCANDO, id, cs, sp, sd);
          } }
        wsTocando();
        aevTocando();
      }
      parcialRelogio += dt;
      parcialConta += dt;
      if (parcialRelogio >= PLR_PARCIAL_INTERVALO_S) {
        parcialRelogio = 0.0f;
        int sincronizar = parcialConta >= 300.0f;
        gravarProgressoParcial(sincronizar, "30 s playing");

      }
    } else {
      // Pausou (ou o video parou de andar): so fala se ha um start em pe.
      if (tocouS > 0.0f && !pfSegurando && cs && cs->imdb[0] && fontePrincipal() && video_pronto() && !ehCanal() &&
          duracaoSeg >= 120.0f && !scrubbing &&
          (partesAtiva() || !duracaoNaoEDoTitulo())) {
        char id[64];
        if (epT >= 0 && epE > 0) snprintf(id, sizeof id, "%.*s:%d:%d", (int)strcspn(cs->imdb,":"), cs->imdb, epT, epE);
        else snprintf(id, sizeof id, "%s", cs->imdb);
        { double sp = posSeg, sd = duracaoSeg;
          partesVirt(&sp, &sd, NULL);
          if (!recomecoSegura(sp, sd)) {
            scrobbleTrakt(SCR_EV_PAUSOU, cs, sp, sd, assistidoSeg, 0);
            simkl_scrobble(SCR_EV_PAUSOU, id, sp, sd, assistidoSeg, 0);
            mdbponte_scrobble(SCR_EV_PAUSOU, id, cs, sp, sd);
          } }
        if (!saindo) { wsPausou(); aevPausou(); }
        parcialPausa = 1;
      }
      tocouS = 0.0f;
      parcialRelogio = 0.0f;
    }
    if (parcialPausa && !video_bufferando_ms() && !scrubbing) {
      gravarProgressoParcial(1, "pausa");
      parcialPausa = 0;
    }
    // ~0,7 s depois de soltar um seek, grava o ponto novo (oficial:
    // scheduleProgressSyncAfterSeek). Vale pausado ou tocando.
    if (scrubAnterior && !scrubbing) parcialSeek = PLR_PARCIAL_SEEK_S;
    scrubAnterior = scrubbing;
    if (scrubbing) seguraTile = -1.0;   // a new scrub ends the old landing's hold
    if (parcialSeek > 0.0f && (parcialSeek -= dt) <= 0.0f) {
      static float esperou;
      // Never while the new picture is coming (owner 28/11, log 5: a 1522 ms
      // freeze before the first picture) nor next to a press (log 6: a 356 ms
      // write, then 1.2 s frozen, as a new scrub began): playback, then 3 s
      // without a press; at most 8 s for the playback. A scrub drops it (its
      // own commit saves again).
      if (scrubbing) { parcialSeek = 0.0f; esperou = 0.0f; }
      else if ((((buscaEmVoo() || video_bufferando_ms()) && esperou < 8.0f)) ||
               (Sint32)(SDL_GetTicks() - scrubUltimo) < 3000) {
        esperou += 0.1f; parcialSeek = 0.1f;
      } else {
      // Timed (owner 28/11, log 4: a 783 ms + 614 ms freeze right after this save).
      Uint64 g0 = SDL_GetPerformanceCounter();
      parcialSeek = 0.0f;
      esperou = 0.0f;
      NV_PASSO("player: progress save after a seek");
      gravarProgressoParcial(1, "seek");
      NV_PASSO("player: after the progress save");
      aevReemitir();
      { double ms = (double)(SDL_GetPerformanceCounter() - g0) * 1000.0 / (double)SDL_GetPerformanceFrequency();
        if (ms >= 50.0) { printf("[seek] progress save took %.0f ms (main thread)\n", ms); fflush(stdout); } }
      } } }

  // "A SEGUIR" QUE SOME (#151). Aberto pelo Continuar assistindo, o episodio
  // pode chegar ao player sem a lista de episodios da serie (o card do CW nao
  // a tem, e o pedido do detalhe pode nem ter saido). Sem lista nao ha
  // proximo: nem cartao A seguir, nem botao Proximo, nem autoplay. O player
  // pede a lista ele mesmo, UMA vez por titulo, e so depois que qualquer
  // carregamento em curso terminou vazio. desc_episodios dispara um fio e volta
  // na hora; o quadro nao espera nada.
  //
  // #190: "uma vez por titulo" e por CATALOGO. Toda troca de bloco (a refacao
  // de "Continuar assistindo" roda com o player aberto) zera as faixas de
  // episodio de todos os titulos, e com a marca so por IMDb a lista que o
  // player ja tinha pedido nao voltava mais: folha de episodios vazia e sem
  // A seguir ate sair do player.
  // E por GERACAO DAS FAIXAS (cat_geracao_episodios): a volta do vetor comum de
  // episodios apaga a lista sem subir a revisao, e a marca por IMDb impedia o
  // novo pedido — "[posplay] sem lista" e nenhum cartao A seguir (2.0.3).
  { static char epsPedidoDe[64];
    static unsigned epsPedidoRev, epsPedidoGer;
    const CatItem *ci = item();
    if (epsPedidoRev != cat_revisao() || epsPedidoGer != cat_geracao_episodios()) {
      epsPedidoRev = cat_revisao(); epsPedidoGer = cat_geracao_episodios(); epsPedidoDe[0] = 0; }
    // Tipo incerto guarda T/E e ainda nao e serie. A lista espera o tipo
    // confirmado; other-title pedia a ficha ao tirar o titulo do catalogo.
    if (!ehCanal() && epE > 0 && ci && !strcmp(ci->tipo, "series") &&
        ci->imdb[0] && strcmp(epsPedidoDe, ci->imdb)) {
      int ix = idxAtual();
      if (cat_n_episodios(ix) > 0) {
        snprintf(epsPedidoDe, sizeof epsPedidoDe, "%s", ci->imdb);
      } else if (!desc_episodios_carregando(ix)) {
        snprintf(epsPedidoDe, sizeof epsPedidoDe, "%s", ci->imdb);
        printf("[posplay] sem lista de episodios de %s no player: pedindo de novo\n", ci->imdb);
        fflush(stdout);
        desc_episodios(ix, epT);
      }
    }
    // Um pedido que chegou com outro fio de episodios em voo fica guardado;
    // com o detalhe fechado ninguem mais o soltaria.
    desc_episodios_pendente(); }

  if (comVideo) creditosauto_fonte(&creditosAuto, video_url_atual());
  legTempQuadro(SDL_GetTicks());
  // PULAR SOZINHO (#329/#331): abertura/resumo/creditos com marcador e ajuste ligado. Uma vez por
  // trecho (voltar de proposito para dentro dele nao pula de novo), so tocando de verdade.
  if (!ehCanal() && comVideo && tocando && video_ativo() && video_pronto() && !partesAtiva() &&
      retomadaAplicada && !scrubbing && !retomandoSalto && duracaoReal &&
      !saindo && !erroFonte && !esperandoFonte && !pedFontes && !pedFaixas &&
      !stream_folha_aberta() && !faixas_aberta() && !episodios_aberto() &&
      !episodios_menu_aberto_qualquer() && !pausao_visivel() &&
      !video_bufferando_ms() && !creditosAuto.buscaPendente && !juntos_no_player()) {
    double fimT = 0.0; int tipoT = 0;
    if (intro_auto_ativo(posSeg, &fimT, &tipoT) &&
        intro_auto_pular(tipoT, fimT, duracaoSeg, ajustes_pular_abertura(), ajustes_pular_resumo(),
                         ajustes_pular_creditos() && !creditosAuto.fonteMudou) &&
        !intro_auto_ja(tipoT, fimT)) {
      intro_auto_marcar(tipoT, fimT);
      contribAoPular(tipoT,fimT,0);
      pularTrecho(tipoT == INTRO_CREDITOS ? fimT : puloDestino(fimT));
      creditosauto_buscar(&creditosAuto, posSeg);
      buscarConfirmado(posSeg);
      player_toast_ex(tipoT == INTRO_RESUMO ? i18n("Resumo pulado") :
                   tipoT == INTRO_CREDITOS ? i18n("Créditos pulados") : i18n("Abertura pulada"), 2200, "aj_skip-forward", PLR_TOM_FEITO);
      printf("[intro] pulo automatico: tipo=%d ate %.0fs\n", tipoT, fimT); fflush(stdout);
    }
  }

  // PÓS-REPRODUÇÃO: o proximo episodio ou os relacionados, no fim do titulo.
  { const CatItem *ci = item();
    int eSerie = ci && !strcmp(ci->tipo, "series");
    int aguardaBusca = creditosauto_aguardar(&creditosAuto, video_pos(),
      comVideo && video_pronto() && tocando && !scrubbing && !video_bufferando_ms(),
      comVideo && video_terminou(), SDL_GetTicks());
    posplay_aguardar_busca(scrubbing || aguardaBusca);
    // Canal ao vivo nao tem "fim": sem a guarda, o relogio reserva cruzaria os
    // 90% em ~1h42 de exibicao e abriria o painel de relacionados no meio da
    // programacao.
    // O fim de uma parte do meio nao e o fim do filme: sem relacionados nem
    // "o que achou"; a parte seguinte entra sozinha (app.c, vigiarPartes).
    int meio = partesMeio() || fimProprio || retomarDialogo || outroCorteDialogo;
    // Sem video e com a folha de Fontes na frente, o cartao contaria escondido
    // e trocaria de episodio enquanto a pessoa escolhe a fonte.
    int recolhido = outroCorteDialogo || pfSegurando || ((esperandoFonte || erroFonte) && stream_folha_aberta());
    if (recolhido) { if (posplay_na_tela()) posplay_recolher(); }
    else if (meio && posplay_visivel()) posplay_fechar();
    if (!ehCanal() && !sessaoPassiva && !meio && !recolhido) {
      posplay_atualizar(dt, agora, posSeg, duracaoSeg, eSerie, idxAtual(),
                        eSerie && player_janela_proximo(0));
    }
    // "O QUE ACHOU?" (reacao.h): no mesmo instante do pos-reproducao do filme,
    // e na serie so no fim da temporada ou no ultimo episodio disponivel.
    //
    // SERIE SO COM A LISTA DE EPISODIOS NA MAO: sem ela, player_proximo_episodio
    // e NULL e todo episodio pareceria "o ultimo disponivel" (o #151 mostra que
    // a lista pode chegar tarde ou nao chegar).
    int listaConhecida = !eSerie ||
      (cat_n_episodios(idxAtual()) > 0 && !desc_episodios_carregando(idxAtual()));
    if (!ehCanal() && !sessaoPassiva && !meio && ci && comVideo && video_pronto() && duracaoSeg >= 120.0f &&
        listaConhecida) {
      const CatEp *px = eSerie ? player_proximo_episodio() : NULL;
      double cr = credEfetivo();
      reacao_player_episodio(eSerie ? epT : 0, eSerie ? epE : 0);
      // O cartao recebe o foco inicial. Cima abre a folha sem perder a contagem.
      reacao_player_atualizar(dt, agora, eSerie && posplay_visivel() ? NULL : ci, eSerie, posSeg, duracaoSeg, cr,
                              px != NULL, px && px->temporada != epT);
    } else reacao_player_atualizar(dt, agora, NULL, 0, 0, 0, 0, 0, 0);
    // webOS conserva terminou depois de buscar: confira o fim e o recuo.
    // Espera a lista so enquanto carrega, por no maximo 8 s no EOF.
    int noFim = !partesMeio() && !pfSegurando && !saindo && fontePrincipal() && video_ativo() && video_terminou() &&
      !ehCanal() && !scrubbing && !retomandoSalto && !aguardaBusca &&
      duracaoSeg > 1.0f && posSeg >= duracaoSeg - 1.0f && video_pos() >= duracaoSeg - 1.0;
    if (!noFim) { eofDesde = -1.0; partesEofVisivel = 0; partesEofFicar = 0; }
    else {
      double espera = tempoEscolhaEof(monoSeg(), reacao_p5c_ativa());
      if (fimProprio) {
        if (partescartao_visivel()) partesEofVisivel = 1;
        else if (partesEofVisivel) partesEofFicar = 1;
      }
      if (espera >= 0.0 && (!eSerie || !desc_episodios_carregando(idxAtual()) || espera >= 8.0) &&
          !app_proximo_pendente() &&
          (!player_proximo_episodio() || !posplay_aguarda_escolha(espera)) &&
          !(fimProprio && (partescartao_visivel() || partesEofFicar))) { player_inicio_saida(PS_FIM); saindo = 1; pediuSair = 1; }
    }
  }
  // Com o painel no ar os controles nao somem: eles sao a saida do dono.
  if (posplay_visivel()) ultimoInput = agora;
  // Uma folha por cima (audio, legendas, fontes, episodios) e a pessoa no
  // controle: as teclas dela nao passam por aqui. Sem isto, fechar a folha
  // depois de mais de PLR_ESCONDE_MS (entrar em "De outra fonte" ou "Todas as
  // legendas") fazia a barra comecar a entrar e sumir no mesmo instante — o
  // player "piscava" (video do dono, 24/11). Agora ela fica o prazo inteiro,
  // como ao fechar logo.
  if (faixas_aberta() || stream_folha_aberta() || episodios_aberto() || canallista_aberta() || guia_overlay_aberta()) ultimoInput = agora;

  // Pausado, os controles ficam. Sumir com eles deixaria o usuario diante de um
  // quadro parado sem nenhuma pista de que foi ele quem pausou.
  // A HAND ON THE REMOTE COUNTS AS ACTIVITY, not only a key. Pointer motion never
  // reaches here as an event (main.c consumes it in the pointer, and inside a
  // single target the hover only fires when the target CHANGES), so the 4 s hide
  // clock kept running under a moving pointer: it only ever read `ultimoInput`,
  // which only a key updates.
  { Uint32 mov = ponteiro_last_motion();
    if (mov && (Sint32)(mov - ultimoInput) > 0) { ultimoInput = mov; pausao_activity(); } }
  if (visivel && tocando && !player_carregando() && !episodios_aberto() &&
      !stream_folha_aberta() && !faixas_aberta() && agora - ultimoInput > PLR_ESCONDE_MS
#ifdef NV_TPK
      && !vooAtivo   // the bar stays while the TV is still seeking
#endif
      ) { visivel = 0; capFoco = 0; }
  if (epE > 0 && !strstr(linhaEp, " · ")) player_definir_episodio(epT, epE);
  introTmdbTardio(agora);

  // PAINEL DE PAUSA. A condicao e a traducao de canShowPauseOverlay
  // (playerScreen.js:7299): pausado, com imagem na tela, sem nenhuma folha
  // aberta por cima. `!player_carregando()` cobre o `loadingVisible` do web e
  // `!player_janela_proximo(0)` cobre o cartao de proximo episodio (:8241) — os dois sao
  // convites a uma acao, e um painel informativo nao pode competir com eles.
  //
  // `!posplay_visivel()` nao vem do web: la o pos-reproducao e outra tela. Aqui
  // os dois sao faixa inferior, o pos-reproducao desenha DEPOIS (mais abaixo
  // nesta funcao) e cobriria a ficha. Pausar no fim de um episodio e comum
  // justamente porque a contagem esta correndo — sem esta linha o painel
  // subiria invisivel, atras dela.
  if (pedCenasExec) {
    pedCenasExec = 0;
    if (cenasAberto && mtvLigado() && cenasSel >= cenasDoTituloAtual(NULL, 0)) cenasTvMarcar();
    else if (cenasAberto) cenasAcaoExecutar(cenasSel, cenasAcao);
  }
  if (pedPerdiOk) { pedPerdiOk = 0; if (perdiAberto && mtvLigado()) perdiTvOk(); }
  mtvSoltarQuadros();
  {
    int podeSubir =
                   // `!scrubbing`: durante o avanco o video fica pausado por
                   // conta do player, e nao porque o dono parou para olhar. Sem
                   // esta condicao o painel subia sozinho no meio de um avanco
                   // longo — o "componente que aparece quando ta pausado
                   // piscando" do relato.
                   !ehCanal() && !abrecine_osd_calado(&cine) && !tocando && !scrubbing && !retomandoSalto && !saindo && !erroFonte &&
                   !player_carregando() && !recuperacao.ativa &&
                   // O preroll do caminho proprio (DV/DTS) nao e pausa: o
                   // fluxo carregou e o primeiro quadro ainda nao veio. Era o
                   // "comeca pausado" do Dolby Vision em MKV (video_iniciando).
                   !video_iniciando() && !dvtela_visivel() &&
                   !episodios_aberto() && !stream_folha_aberta() &&
                   !faixas_aberta() && !player_janela_proximo(0) && !posplay_visivel() &&
                   !retomarDialogo && !pfSegurando && !bloquearPausaQuadro && !(nesteAberto && !pausao_visivel()) &&
                   !(perdiAberto && !pausao_visivel()) && !(cenasAberto && !pausao_visivel()) &&
                   !reacao_visivel() && !partescartao_visivel() &&
                   // Options stays on top: the pause panel must not rise behind
                   // it, or closing the sheet lands on another screen.
                   !(player_opcoes_aberta() && !pausao_visivel());
    // ENGASGOS para o Nuvio Sense do painel: o video parou esperando buffer
    // com o filme andando (busca e troca de fonte nao contam).
    { int b = comVideo && tocando && !scrubbing && !player_carregando() && video_bufferando_ms() > 0;
      if (b && !engasgoAntes) {
        memmove(engasgoT + 1, engasgoT, sizeof engasgoT - sizeof *engasgoT);
        engasgoT[0] = agora;
        if (engasgoN < PLR_ENGASGO_MAX) engasgoN++;
      }
      engasgoAntes = b; }
    pausao_atualizar(dt, agora, podeSubir && !retomarDialogo,
                   idxAtual(), item() ? item()->imdb : "", epT, epE, linhaEp,
                   podeSubir && !retomarDialogo && ajustes_pausa_overlay() ? sinopseEpisodioAtual() : "");
    bloquearPausaQuadro = 0;
  }
  { int pa = pausao_consumir_acao();
    if (pa == PAUSAO_RETOMAR) { pausao_dispensar(); alternarTocando(); acordar(); }
    else if (pa == PAUSAO_SENSE) pedSense = 1;
    else if (pa == PAUSAO_PERDI) perdiAbrir();
    else if (pa == PAUSAO_MARCAR_CENA) pedMarcarCena = 1;
    else if (pa == PAUSAO_NESTE) ativarAcaoInterna(PLR_NESTE, 0);
    else if (pa == PAUSAO_CENAS) cenasAbrirLista(); }
  if (pausao_sense_consumir()) pedSense = 1;
  if (pausao_focar_barra_consumir()) { barraFoco = 1; skipFoco = 0; soBarra = 0; acordar(); }
  // A ficha preserva a seleção atrás da Ilha sem repetir elenco e rodapé.
  mtv.cobrePausa = pausao_visivel() ? passoFadeReduzido(mtv.cobrePausa, mtvAberta(), dt) : 0;
  if (reacao_p5c_ativa()) { visivel = 0; ultimoInput = agora; }
  if (retomarDialogo) { visivel = 0; retomarAnimAtivo = 1; }
  if (outroCorteDialogo) visivel = 0;
  // F11-24: o cartao de erro fica sozinho sobre a imagem, sem a barra por tras.
  if (erroFonte && !ehCanal()) visivel = 0;
  if (erroFonte && !ehCanal()) erroAnimAtivo = 1;
  // M7 (P5a), M11b (rebuffer), M11a (P6a erro e P8 retomar)
  { int red = playerAnimReduzida();
    int querSkip = skipDisponivel() && !capFoco && trechoPulavel(NULL);
    int querRebuf = comVideo && !recuperacao.ativa && !erroFonte && !saindo && !ehCanal() && !retomarDialogo &&
                    video_bufferando_ms() >= 600 && cine.veu <= 0.01f;
    if (querSkip) skipAnimAtivo = 1;
    skipAnim = passoCurvaAnim(&skipCurva, skipAnim, querSkip, 320.0f, 180.0f, dt, red);
    if (querRebuf && !rebufMostrouEm) rebufMostrouEm = agora ? agora : 1u;
    if (!erroFonte && !saindo && rebufMostrouEm && (Uint32)(agora - rebufMostrouEm) < 400u) querRebuf = 1;
    rebufAnim = passoCurvaAnim(&rebufCurva, rebufAnim, querRebuf, 120.0f, 180.0f, dt, red);
    if (!querRebuf && rebufAnim <= 0.005f) rebufMostrouEm = 0;
    erroAnim = passoCurvaAnim(&erroCurva, erroAnim, erroFonte && !ehCanal(), 320.0f, 180.0f, dt, red);
    retomarAnim = passoCurvaAnim(&retomarCurva, retomarAnim, retomarDialogo && !erroFonte && !ehCanal(), 320.0f, 180.0f, dt, red);
    outroCorteAnim = passoCurvaAnim(&outroCorteCurva, outroCorteAnim, outroCorteNaTela(), 320.0f, 180.0f, dt, red); }
  if (contribDialogo && SDL_GetTicks() - contribDesde > CONTRIB_PRAZO_MS) contribDialogo = 0;
  // Com o painel de pe os controles SAEM de cena. Este ponto ja foi das duas
  // formas: com os controles visiveis o dono achou pior e pediu de volta o
  // comportamento original, com o painel ocupando o rodape sozinho, so que
  // ancorado mais abaixo — onde a barra ficaria. Um lugar, um conteudo.
  if (pausao_visivel()) visivel = 0;
#ifdef NV_DESKTOP_MPV
  { extern void video_desktop_legenda(int), video_desktop_legenda_sobe(int);
    if (comVideo) { video_desktop_legenda(!pausao_visivel()); video_desktop_legenda_sobe(visivel); } }
#endif
  // ABERTURA SEM OSD (dono, 14/10): o filme entra suave, sem controles, ate a
  // primeira tecla — tambem no Dolby Vision que comeca pausado.
  if (abrecine_osd_calado(&cine) && !ehCanal() && !erroFonte) visivel = 0;
  // A tela do DV cobre tudo: os controles nao sobem por baixo dela.
  if (dvtela_visivel()) visivel = 0;
  // O painel de pos-reproducao tambem toma o rodape para si. BAIXO devolve os
  // controles (posplay_evento responde 2), que e a saida documentada.
  if (posplay_visivel()) visivel = 0;
  // O cartao das partes (contagem / arquivos da fonte) tambem.
  partescartao_atualizar(dt, agora);
  if (partescartao_visivel()) { visivel = 0; ultimoInput = agora; }
  if (central_consumir_retorno_opcoes()) opcoesReabrirDeCentral();
  if (opcoesAberta() || central_aberta()) { ultimoInput = agora; }
  opcoesAtualizar(dt, agora);

  { int red = playerAnimReduzida();
    int osdAlvo = visivel && !opcoesAberta() && !central_aberta();
    if (visivel || anim <= 0.004f) recolhidosPorVoltar = 0;
    // M2: a barra sozinha entra em 320 ms expo-out e sai em 180 ms ease-in; os
    // controles inteiros, e a promocao da barra a eles, seguem na mola (M1).
    anim = soBarra || red ? passoCurvaAnim(&soBarraCurva, anim, osdAlvo, PLR_CURVA_ABRE_MS, PLR_CURVA_FECHA_MS, dt, red)
               : anim_mola(anim, osdAlvo ? 1.0f : 0.0f, dt,
                           osdAlvo ? NV_MOLA_FOCO : NV_MOLA_DESFOCO); }
  // ABRINDO A FONTE, SO A ILHA (dono, 03/10: "quando clicar para ver o filme
  // so mostrar o componente de carregando sem mostrar o player; agora o player
  // fica sempre visivel"). player_abrir pede os controles (visivel = 1) e o
  // prazo de esconder nao corre com o fluxo abrindo, entao titulo, barra e
  // botoes ficavam de pe em volta da ilha de "Abrindo fonte" ate a imagem
  // chegar. Agora o OSD fica em zero enquanto abre e o prazo e empurrado: na
  // primeira imagem os controles entram pela mola e somem no prazo normal.
  // O erro nao passa aqui (o modal da ilha e a saida), nem o canal, cujo
  // banner de zapping e o OSD proprio contam a troca.
  if (player_carregando() && !recuperandoNaIlha() && !erroFonte && !ehCanal()) { anim = 0.0f; ultimoInput = agora; }
  // Com os controles apagando, `cheio` NAO volta a 1: o resto nao pode
  // reaparecer no meio do fade-out da barra. Ele so sobe quando alguem pediu
  // os controles inteiros com eles em pe.
  { int red = playerAnimReduzida();
    if (visivel || soBarra)
      cheio = red ? passoFadeReduzido(cheio, !soBarra ? 1.0f : 0.0f, dt)
                  : anim_mola(cheio, !soBarra ? 1.0f : 0.0f, dt,
                              !soBarra ? NV_MOLA_FOCO : NV_MOLA_DESFOCO);
    seekAnim = passoCurvaAnim(&seekCurva, seekAnim,
                              scrubbing && !capFoco && visivel && !opcoesAberta() && !central_aberta(),
                              220.0f, 180.0f, dt, red);
  }
  // M7: com o foco no Pular, as acoes seguem na tela, em repouso.
  { float alvoF = ((barraFoco && !skipFoco && !ponteiroNoPlayer()) || scrubbing || capFoco) ? 0.0f : 1.0f;
    fileira = playerAnimReduzida()
            ? passoFadeReduzido(fileira, alvoF, dt)
            : anim_mola(fileira, alvoF, dt, alvoF > fileira ? NV_MOLA_FOCO : NV_MOLA_DESFOCO); }
  PlrAcao acoes[PLR_NBTNS]; int nAcoes = transporteAcoes(acoes), habilitadas[PLR_NBTNS] = {0};
  for (int i = 0; i < nAcoes; i++) habilitadas[acoes[i].id] = transporteFocavel(acoes[i]);
  if (botao < 0 || botao >= PLR_NBTNS || !habilitadas[botao]) {
    if (osdRevela()) { if (botao == PLR_PLAY) barraFoco = 1; botao = PLR_CC; }
    else botao = PLR_PLAY;
  }
  for (int i = 0; i < PLR_NBTNS; i++) {
    // Foco na barra: o botao fecha (antes ficava aberto sem texto).
    float alvo = (visivel && habilitadas[i] && botao == i && !barraFoco) ? 1.0f : 0.0f;
    focoB[i] = playerAnimReduzida()
             ? alvo
             : anim_mola(focoB[i], alvo, dt,
                         alvo > focoB[i] ? NV_MOLA_FOCO : NV_MOLA_DESFOCO);
  }
}

// MINIATURA DO SEEKR: UMA ILHA acima da barra (Glass UI), so enquanto a
// pessoa procura. 384x216 com raio 17 dentro do miolo (raio 26) e o tempo do
// QUADRO na base da propria ilha, com o que falta ao lado — saiu a chapa
// preta, o anel branco de 2 px e a pilula preta sobre a imagem. Na fita, a
// anterior e a seguinte (256x144, apagadas) ficam centradas na altura da
// atual, cada uma com o seu tempo. Sem quadro pronto a ilha ja nasce no lugar
// com o tempo certo e o anel de 12 pontos: o Seekr nao parece desligado.
// O tempo e o do QUADRO (cue), nao a posicao crua (seekrvtt.h).
// Status is shown only while scrubbing, in the same material as the preview.
// These lines use fixed translated labels and numeric usage/times only;
// neither credentials nor provider responses enter the OSD.
static int seekrStatusLinhas(int est, const SeekrUso *uso, int temChave,
                             char linhas[3][192]) {
  int n = 1;
  char hora[48];
  memset(linhas, 0, 3 * 192);
  if (est == SEEKR_PRONTO || est == SEEKR_BUSCANDO ||
      (est == SEEKR_DESLIGADO && temChave) ||
      est < SEEKR_DESLIGADO || est > SEEKR_RELOGIO_INDISPONIVEL) return 0;
  if (est == SEEKR_DESLIGADO && seekr_provedor_alternativo())   // OpenSeek nao pareado
    snprintf(linhas[0], 192, "%s", i18n(seekr_estado_rotulo(est)));
  else if (est == SEEKR_DESLIGADO)
    snprintf(linhas[0], 192, "Seekr · %s", i18n("sem chave"));
  else snprintf(linhas[0], 192, "%s", i18n(seekr_estado_rotulo(est)));
  if (est == SEEKR_LIMITE_LOCAL && uso) {
    if (!uso->persistente) {
      snprintf(linhas[0], 192, "%s", i18n(seekr_estado_rotulo(SEEKR_ARMAZENAMENTO_INDISPONIVEL)));
    } else {
      snprintf(linhas[n++], 192, i18n("%d de %d consultas hoje (UTC)"), uso->usadas, uso->limite);
      if (uso->relogioAtrasado)
        snprintf(linhas[n++], 192, "%s", i18n(seekr_estado_rotulo(SEEKR_RELOGIO_INDISPONIVEL)));
      else if (seekr_horario_local(uso->reinicioUtc, hora, sizeof hora))
        snprintf(linhas[n++], 192, i18n("Renova em %s (hora local)"), hora);
    }
  } else if (est == SEEKR_LIMITE_PROVEDOR && uso) {
    if (uso->relogioAtrasado)
      snprintf(linhas[n++], 192, "%s", i18n(seekr_estado_rotulo(SEEKR_RELOGIO_INDISPONIVEL)));
    else if (seekr_horario_local(uso->retryUtc, hora, sizeof hora))
      snprintf(linhas[n++], 192, i18n("Tente após %s (hora local)"), hora);
  }
  return n;
}

static void seekrStatus(float bx, float bw, float frac, float yBarra, float a, int est) {
  char linhas[3][192];
  SeekrUso uso;
  int n, k;
  float w = 360.0f, h, x, y;
  if (!scrubbing) return;
  if (est == SEEKR_SEM_PREVIA && !mostrarAvisoPrevia(est, seekr_estado_rotulo(est))) return;
  seekr_uso(&uso);
  n = seekrStatusLinhas(est, &uso, seekr_tem_chave(), linhas);
  if (!n) return;
  for (k = 0; k < n; k++) {
    float medida = (float)txt_largura(k ? TXT_G18M : TXT_G20B, linhas[k]) + 48.0f;
    if (medida > w) w = medida;
  }
  if (w > 760.0f) w = 760.0f;
  h = 32.0f + (float)n * 30.0f;
  x = bx + bw * frac - w * 0.5f;
  if (x < PLR_MARGEM) x = PLR_MARGEM;
  if (x + w > bx + bw) x = bx + bw - w;
  y = yBarra - 24.0f - h;
  plrui_material((GfxRect){x, y, w, h}, 26.0f, 0, a);
  for (k = 0; k < n; k++) {
    int tinta = k ? 180 : 243;
    TxtLinha l = txt_linha_corta(k ? TXT_G18M : TXT_G20B, linhas[k],
                                tinta, tinta, tinta, 255, w - 48.0f);
    txt_desenhar_alpha(l, x + (w - (float)l.w) * 0.5f,
                       y + 16.0f + (float)k * 30.0f + (30.0f - (float)l.h) * 0.5f, a);
  }
}

// SEEK STRIP AND CHAPTER ROW (owner's sketch, 25/11; mockups v3-v5).
// Nothing behind the cards (no panel) and no spinner: a picture not made yet
// is a plain dark tile. The geometry is shared by the strip and the row so the
// two read as one object:
//   - the centre card 384x216 where the main thumbnail always was;
//   - scrubbing: the two cards beside it are 304x171 and show the moments
//     around the seek point (the strip of every build);
//   - chapter mode (UP): those two cards fade into the previous and next
//     chapter, two more slide in from the sides (280x158), the row lifts
//     16 px and bends ever so slightly (2 / 9 / 20 px lower outwards);
//     LEFT/RIGHT slide the whole row one place, like the episode row
//     (anim_mola2, NV_MOLA2_SCROLL); the centre card keeps the frame you were
//     scrubbing until you leave its chapter, then shows the chapter's own.
#define CAP_MW 384.0f
#define CAP_MH 216.0f
#define CAP_W1 304.0f              // beside the centre: the strip's cards and chapters +-1
#define CAP_W2 280.0f              // chapters +-2 and beyond
#define CAP_VAO 24.0f
#define FITA_VAO 16.0f
#define CAP_SUBIDA 20.0f

static float capLarg(float ad) {
  return ad <= 1.0f ? anim_mistura(CAP_MW, CAP_W1, ad) : ad <= 2.0f ? anim_mistura(CAP_W1, CAP_W2, ad - 1.0f) : CAP_W2;
}
static float capX(float cx, float d) {
  float ad = fabsf(d), sg = d < 0.0f ? -1.0f : 1.0f;
  float p1 = CAP_MW * 0.5f + CAP_VAO + CAP_W1 * 0.5f, p2 = p1 + CAP_W1 * 0.5f + CAP_VAO + CAP_W2 * 0.5f;
  if (ad <= 1.0f) return cx + sg * ad * p1;
  if (ad <= 2.0f) return cx + sg * anim_mistura(p1, p2, ad - 1.0f);
  return cx + sg * (p2 + (ad - 2.0f) * (CAP_W2 + CAP_VAO));
}
static float capCurva(float d) {
  float ad = fabsf(d);
  return 38.5f * fminf(ad, 1) + 6.5f * anim_clamp(ad - 1, 0, 1);
}

// One card: the picture, or a plain tile while it is not made.
static void capCartao(GfxRect q, GLuint tex, float a) {
  if (a <= 0.003f) return;
  gfx_sombra_sob((GfxRect){ q.x - 12.0f, q.y - 2.0f, q.w + 24.0f, q.h + 28.0f },
                 1.0f, 0.0f, 0.5f, GFX_TOK_RGB(NV_C_FLOW00_SHADOW),
                 0.62f * a, q, 17.0f, a);
  if (tex) {
    gfx_tex_aspect_atual = 16.0f / 9.0f;
    gfx_rect(q, tex, GFX_CARD, 0, 0, 0, 17.0f / q.h, 0, 0, 0, a);
    gfx_tex_aspect_atual = 0.0f;
  } else gfx_cor(q, 17.0f / q.h, GFX_TOK_RGB(NV_C_SOLID_CHIP), a);
}

// The scrub frame the strip shows at `t` (centre card), for the strip and for
// the held frame of the chapter row.
static GLuint capQuadroEm(double t, double *cue) {
  GLuint tx = 0;
  if (!ajustes_seekr_habilitado() || !seekr_tem_chave()) return 0;
  { int est = seekr_estado(); if (est != SEEKR_PRONTO && est != SEEKR_BUSCANDO) return 0; }
  seekr_quadros(t, 1, &tx, cue);
  return tx;
}

static void seekrMiniatura(float bx, float bw, float frac, float yBarra, float a) {
  GLuint t[3] = { 0, 0, 0 };
  double cue[3] = { -1, -1, -1 };
  int fita, n, k, est, temShotThumbs = 0;
  float cx, top, sa = (1.0f - capAnim) * seekAnim, tot;
  double bOff = 0.0, bTot = 0.0;
  int filme;
  (void)bw;
#if defined(NV_ANDROID) || defined(NV_WEBOS) || defined(NV_TPK)
  Uint32 agora = SDL_GetTicks();
  if (scrubbing) seekPreviewAudit.shown = 0;
#endif
  if (ehCanal() || (!(scrubbing || posVisSolto) && seekAnim <= 0.01f) || a < 0.01f || sa <= 0.01f || !ajustes_seekr_habilitado()) return;
  { float pv0 = posVisSolto ? posVis : posSeg;
    if (pv0 < 0.0f || pv0 > duracaoSeg) return; }
#ifdef NV_SHOT_HOOKS
  temShotThumbs = (shotThumbCenter != 0 || shotThumbPrev != 0 || shotThumbNext != 0);
#endif
  est = temShotThumbs ? SEEKR_PRONTO : (seekr_tem_chave() ? seekr_estado() : SEEKR_DESLIGADO);
  if (est != SEEKR_PRONTO && est != SEEKR_BUSCANDO) {
    if (!seekrSemChaveAvisado && !seekr_tem_chave()) {
      seekrSemChaveAvisado = 1;
      player_toast_ex(i18n(seekr_estado_rotulo(SEEKR_DESLIGADO)), 2600, "aj_info", PLR_TOM_INFO);
    }
    seekrStatus(bx, bw, frac, yBarra, a * sa, est);
    return;
  }
  filme = barraFilme(&bOff, &bTot);
  if (!temShotThumbs) seekr_definir_ajuste_ms((long)ajustes_seekr_ajuste_s() * 1000L);
  fita = ajustes_seekr_fita();
  n = fita ? 3 : 1;
  { float pv = posVisSolto ? posVis : posSeg;
#ifdef NV_ANDROID
  if (scrubbing && seekr_provedor_e(miniatura_provedor()) && miniatura_direto()) pv = posSeg;
#endif
#ifdef NV_SHOT_HOOKS
  if (temShotThumbs) {
    if (n == 1) {
      t[0] = shotThumbCenter; cue[0] = pv;
    } else {
      t[0] = shotThumbPrev ? shotThumbPrev : shotThumbCenter;
      t[1] = shotThumbCenter;
      t[2] = shotThumbNext ? shotThumbNext : shotThumbCenter;
      cue[0] = pv > 10.0 ? pv - 10.0 : 0.0;
      cue[1] = pv;
      cue[2] = pv + 10.0;
    }
  } else
#endif
  if (est == SEEKR_PRONTO) seekr_quadros(pv, n, t, cue);
#if defined(NV_ANDROID) || defined(NV_WEBOS) || defined(NV_TPK)
  { int centre = n == 1 ? 0 : 1;
    int mostrou = scrubbing && t[centre] && cue[centre] >= 0.0;
#ifndef NV_ANDROID
    mostrou = mostrou && !capFoco && capAnim <= 0.01f;
#endif
    if (mostrou) {
      seekPreviewAudit.cursor = pv; seekPreviewAudit.pts = cue[centre];
      seekPreviewAudit.when = agora; seekPreviewAudit.generation = fonteAcaoGeracao;
      seekPreviewAudit.stale = seekr_quadro_velho(); seekPreviewAudit.shown = 1;
      seekPreviewAudit.direct = seekr_provedor_e(miniatura_provedor()) && miniatura_direto();
    }
  }
#endif
  // A sincronia ja entra no tempo do quadro; sem cue ainda (a folha chegando),
  // a posicao com o mesmo ajuste.
  if (cue[n == 1 ? 0 : 1] < 0.0) cue[n == 1 ? 0 : 1] = pv + ajustes_seekr_ajuste_s(); }
  // The strip follows the knob like before, kept inside the screen; in chapter
  // mode it glides to where the row is (capCx, desenharFileiraCap).
  tot = fita ? CAP_W1 * 2.0f + CAP_MW + FITA_VAO * 2.0f : CAP_MW;
  { float xk = bx + bw * frac, lo = PLR_MARGEM + tot * 0.5f, hi = bx + bw - tot * 0.5f;
    float x0 = lo <= hi ? anim_clamp(xk, lo, hi) : bx + bw * 0.5f;
    cx = anim_mistura(x0, capCx >= 0.0f ? capCx : NV_VTELA_W * 0.5f, capAnim); }
  { float seekDy = playerAnimReduzida() ? 0.0f : (1.0f - seekAnim) * 16.0f;
    top = yBarra - 66.0f - CAP_MH - CAP_SUBIDA * capAnim + seekDy;
    { OpenSeekCompartInfo ci;
      if (seekr_provedor_e(openseek_provedor()) && openseek_compart_info(&ci) && sa > 0.01f) {
        TxtLinha lb = txt_linha_corta(TXT_G18M, ci.rotulo, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, tot - 24.0f);
        txt_desenhar_alpha(lb, cx - (float)lb.w * 0.5f, top - 92.0f, a * sa * 0.78f);
      } }
    for (k = 0; k < n; k++) {
      int atual = (n == 1 || k == 1);
      float qw = atual ? CAP_MW : CAP_W1, qh = qw * 9.0f / 16.0f;
      float qx = cx - qw * 0.5f;
      if (!atual) qx += (k == 0 ? -1 : 1) * (CAP_MW * 0.5f + FITA_VAO + qw * 0.5f);
      float qy = top + (CAP_MH - qh) * 0.5f, ca = atual ? 1.0f : 0.60f;
      double tShow;
      char rot[32];
      if (cue[k] < 0.0) continue;
      if (atual && capAnim > 0.01f) continue;
      capCartao((GfxRect){ qx, qy, qw, qh }, t[k], a * ca * sa * (atual && t[k] && seekr_quadro_velho() ? 0.7f : 1.0f));
      if (atual) {
        MkvCap chCaps[MKV_MAX_CAPS];
        int nCh = duracaoSeg > 1.0f ? capitulosDoArquivo(chCaps, MKV_MAX_CAPS) : 0;
        int chIdx = nCh >= 2 ? capituloEm(chCaps, nCh, cue[k]) : -1;
        tShow = (filme ? bOff : 0.0) + cue[k];
        plrui_tempo(rot, sizeof rot, (float)tShow);
#ifdef NV_ANDROID
        if (seekPreviewAudit.shown && seekPreviewAudit.direct &&
            (seekPreviewAudit.stale || fabs(cue[k] - seekPreviewAudit.cursor) > SEEKPREVIEW_MAX_S)) {
          char approximate[sizeof rot];
          snprintf(approximate, sizeof approximate, "~ %.*s", (int)sizeof rot - 3, rot);
          snprintf(rot, sizeof rot, "%s", approximate);
        }
#endif
        { TxtLinha lt = txt_linha(TXT_PAPEL_TITLE, rot, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
          float ty = top - (chIdx >= 0 ? 67.0f : 44.0f);
          txt_desenhar_alpha(lt, cx - (float)lt.w * 0.5f, ty, a * sa * 0.96f);
          if (chIdx >= 0) {
            char cbuf[32], cfull[128];
            snprintf(cfull, sizeof cfull, i18n("Cap. %d · %s"), chIdx + 1, capituloNome(chCaps, chIdx, cbuf, sizeof cbuf));
            TxtLinha lc = txt_linha_corta(TXT_PAPEL_CAPTION, cfull, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, CAP_MW);
            txt_desenhar_alpha(lc, cx - (float)lc.w * 0.5f, ty + (float)lt.h + 2.0f, a * sa * 0.72f);
          }
        }
      }
    }
  }
}

// THE CHAPTER ROW. Drawn while capAnim > 0 (UP on the bar, scrubbing or not).
static void desenharFileiraCap(Uint32 agora, float bx, float bw, float frac, float yBarra, float a) {
  static Uint32 capT;
  MkvCap c[MKV_MAX_CAPS];
  float dt = capT ? (float)(agora - capT) / 1000.0f : 0.0f;
  int n = duracaoSeg > 1.0f ? capitulosDoArquivo(c, MKV_MAX_CAPS) : 0, i, idx[13], ni = 0, base;
  GLuint tex[13] = { 0 };
  char buf[32];
  float cx, top, up, pont;
  capT = agora;
  if (dt > 0.1f) dt = 0.1f;
  // Another file with fewer chapters while the row is open: the focus comes
  // back inside the new list and the row jumps there instead of sliding.
  if (n >= 2 && capSel >= n) capSel = n - 1;
  if (n >= 2 && (capPos < -0.5f || capPos > (float)n - 0.5f)) { capPos = (float)capSel; capPosV = 0.0f; }
  capPos = anim_mola2(&capPosV, capPos, (float)capSel, dt, NV_MOLA2_SCROLL);
  // The held frame: kept while the focus is still on its chapter; once you
  // leave it, it is let go for good and that chapter shows its own picture.
  if (capHeldCap >= 0 && capSel != capHeldCap) capHeldCap = -1;
  capHeld = anim_mola(capHeld, capFoco && capHeldCap >= 0 ? 1.0f : 0.0f, dt, NV_MOLA_TELA);
  if (capFoco && capSel != capUltSel) {
    capUltSel = capSel;
    capFocoDesde = agora;
  }
  if (capAnim <= 0.005f || n < 2) {
    float tot = CAP_W1 * 2.0f + CAP_MW + FITA_VAO * 2.0f;
    capCx = anim_clamp(bx + bw * frac, PLR_MARGEM + tot * 0.5f, bx + bw - tot * 0.5f); capCxV = 0.0f;
  } else {
    float s = (float)capSel, r = (float)(n - 1 - capSel);
    float xk = bx + bw * anim_clamp((float)(c[capSel].inicio / duracaoSeg), 0.0f, 1.0f);
    float alvo = NV_VTELA_W * 0.5f;
    if (s < 2 || r < 2) alvo += CAP_SEGUE * (xk - alvo);
    float cMax = bx - capX(0.0f, -s) + capLarg(s) * 0.5f;
    float cMin = bx + bw - capX(0.0f, r) - capLarg(r) * 0.5f;
    alvo = anim_clamp(alvo, fminf(cMin, cMax), fmaxf(cMin, cMax));
    if (capCx < 0.0f) capCx = alvo;
    capCx = anim_mola2(&capCxV, capCx, alvo, dt, NV_MOLA2_SCROLL);
  }
  if (n < 2 || capAnim <= 0.005f || a <= 0.01f) return;
  cx = capCx;
  up = capAnim;
  { float capDy = playerAnimReduzida() ? 0.0f : (1.0f - up) * (float)NV_MOTION_ENTER_DY;
    top = yBarra - 66.0f - CAP_MH - CAP_SUBIDA * up + capDy; }
  base = (int)floorf(capPos);
  { int holdPronto = !capFoco || (agora - capFocoDesde >= 150u);
    int ord[13] = { 0, 1, -1, 2, -2, 3, -3, 4, -4, 5, -5, 6, -6 };
    for (i = 0; i < 13; i++) {
      int j = base + ord[i];
      if (j < 0 || j >= n) continue;
      if (!holdPronto && j == capSel && j < MKV_MAX_CAPS && !capTexConhecido[j]) continue;
      idx[ni++] = j;
    } }
  if (seekr_capitulo_quadros(idx, ni, tex)) {
    for (int k = 0; k < ni; k++)
      if (idx[k] >= 0 && idx[k] < MKV_MAX_CAPS) capTexConhecido[idx[k]] = tex[k] != 0 ? 1 : 0;
  } else {
    memset(tex, 0, sizeof tex);
    memset(capTexConhecido, 0, sizeof capTexConhecido);
  }
#ifdef NV_SHOT_HOOKS
  if (shotCapTexN > 0) {
    for (int k = 0; k < ni; k++) if (idx[k] >= 0 && idx[k] < shotCapTexN && shotCapTex[idx[k]]) tex[k] = shotCapTex[idx[k]];
  }
#endif
  pont = ponteiroNoTransporte() && a > 0.3f && capFoco && up > 0.9f;
  for (i = 0; i < n; i++) {
    float d = (float)i - capPos, ad = fabsf(d), w, h, x, y, ca, na;
    GLuint t = 0;
    int k;
    w = capLarg(ad); h = w * 9.0f / 16.0f;
    x = capX(cx, d) + (playerAnimReduzida() ? 0.0f : (ad > 1.5f ? (d < 0 ? -1.0f : 1.0f) * (1.0f - up) * 30.0f : 0.0f));
    if (x + w * 0.5f <= 0.0f || x - w * 0.5f >= NV_VTELA_W) continue;
    for (k = 0; k < ni; k++) if (idx[k] == i) { t = tex[k]; break; }
    y = top + CAP_MH * 0.5f + capCurva(d) * up;
    ca = ad <= 1.0f ? anim_mistura(1.0f, 0.85f, ad) : anim_clamp(0.85f - (ad - 1.0f) * 0.23f, 0.62f, 0.85f);
    na = ad <= 1.0f ? anim_mistura(1.0f, 0.86f, ad) : anim_clamp(0.86f - (ad - 1.0f) * 0.12f, 0.72f, 0.86f);
    { float dentro = (fminf(x + w * 0.5f, NV_VTELA_W) - fmaxf(x - w * 0.5f, 0.0f)) / w;
      ca *= anim_clamp(dentro, 0.0f, 1.0f); na *= anim_clamp(dentro * 1.5f - 0.5f, 0.0f, 1.0f); }
    { GfxRect q = { x - w * 0.5f, y - h * 0.5f, w, h };
      if (osdNovo()) {   // opaco: a legenda do filme nao aparece atraves; quem esta longe so escurece
        capCartao(q, t, a * up);
        if (!t) { char nb[8]; snprintf(nb, sizeof nb, "%d", i + 1); ftv_texto(TXT_PAPEL_DISPLAY, nb, x, y, w, 2, 0, .30f, a * up); }
        if (ca < .99f) gfx_cor(q, 17.0f / q.h, 0, 0, 0, (1 - ca) * a * up);
      } else capCartao(q, t, a * ca * up);
      if (i == capHeldCap && capHeld > 0.01f) {
        GLuint ht = capQuadroEm(capHeldT, NULL);
        if (ht) capCartao(q, ht, a * ca * up * capHeld);
      }
      if (pont && ad < 2.5f) ponteiro_alvo(q.x, q.y, q.w, q.h, ponteiroCapFocar, ponteiroCapitulo, i, 1); }
    { // O titulo cresce com o cartao: do papel de legenda ao do centro, no lugar.
      float f = anim_clamp(1.0f - ad, 0.0f, 1.0f);
      char nm[160];
      float lx = x - w * 0.5f, ly = y + h * 0.5f + 10.0f, lh, cor[3] = { GFX_TOK_RGB(NV_C_GLASS_FG) };
      snprintf(nm, sizeof nm, "%d \xc2\xb7 %s", i + 1, capituloNome(c, i, buf, sizeof buf));
      // O corte segue o lugar de chegada, nao a largura do quadro (textura por quadro).
      TxtLinha l0 = txt_linha_corta(TXT_PAPEL_CAPTION, nm, 255, 255, 255, 255, ad < 1.5f ? CAP_W1 : CAP_W2);
      TxtLinha l1 = f > 0.002f ? txt_linha_corta(TXT_PAPEL_BODY_L, nm, 255, 255, 255, 255, CAP_MW) : l0;
      lh = anim_mistura((float)l0.h, (float)l1.h, f);
      plrTextoMorfa(l0, l1, f, lx, ly + lh * 0.5f, cor[0], cor[1], cor[2], a * na * up);
      if (ad < 0.5f) {
        char hr[24];
        plrui_tempo(hr, sizeof hr, (float)c[i].inicio);
        TxtLinha th = txt_linha(TXT_PAPEL_CAPTION, hr, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
        txt_desenhar_alpha(th, lx, ly + lh + 10.0f, a * up * (1.0f - ad * 2.0f) * 0.65f);
      } }
  }
}

// --- icones -----------------------------------------------------------------
// ARQUIVOS DE VERDADE, de art/icones (os .svg do app web rasterizados a 128px).
// Antes cada glifo era montado com as primitivas — o play de um triangulo, a
// pausa de dois retangulos, a legenda de barras, o aspecto de quatro linhas de
// 3px — e cada um era uma aproximacao do original.
//
// A cor continua vindo daqui: gfx_icone desenha com GFX_MARCA, que tira a forma
// do ALPHA do arquivo, entao o mesmo PNG serve escuro sobre o circulo branco do
// foco e claro sobre o circulo translucido.
//
// O icone e o rotulo de cada botao do OSD (os icones do mockup, pl_*). O
// rotulo fica visivel na TV; o do Play diz o que o OK vai fazer.
static const char *iconeBotao(int i) {
  switch (i) {
    case PLR_PLAY:      return tocando ? "aj_pause" : "pl_play-f";
    case PLR_CC:        return "pl_captions";
    case PLR_AUDIO:     return "pl_audio-lines";
    case PLR_ASPECTO:   return "pl_ratio";
    case PLR_FONTES:    return "pl_layers";
    case PLR_PROXIMO:   return "pl_skip-forward";
    case PLR_PARTE_ANT: return "pl_chevron-left";
    case PLR_PARTE_PROX: return "pl_skip-forward";
    case PLR_REINICIAR: return "pl_rotate-ccw";
    case PLR_NESTE:     return "pl_users";
    case PLR_JUNTOS:    return "aj_user-plus";
    case PLR_MARCAR: {
      const CatItem *ci = item();
      return (!ehCanal() && ci && ci->imdb[0] &&
              cenas_tem_perto(ci->imdb, epE > 0 ? epT : 0, epE > 0 ? epE : 0, (int)posSeg))
           ? "pl_star-f" : "pl_star";
    }
    case PLR_PERDI:     return "aj_sparkles";
    case PLR_OPTIONS:   return "aj_ellipsis";
    default:            return epE > 0 ? "pl_list-video" : "pl_film";
  }
}
static const char *rotuloBotao(int i) {
  switch (i) {
    case PLR_PLAY:      return tocando ? "Pausar" : "Continuar";
    case PLR_CC:        return ehCanal() || osdRevela() ? "Legendas" : "Legendas e áudio";
    case PLR_AUDIO:     return "\xc3\x81udio";
    case PLR_ASPECTO:   return "Propor\xc3\xa7\xc3\xa3o";
    case PLR_FONTES:    return "Fontes";
    case PLR_PROXIMO:   return transporteCompacto() ? "Próximo" : "Próximo episódio";
    case PLR_PARTE_ANT: return "Parte anterior";
    case PLR_PARTE_PROX: return "Próxima parte";
    case PLR_REINICIAR: return "Assistir do começo";
    case PLR_NESTE:     return "Neste episódio";
    case PLR_JUNTOS:    return "Chamar alguém";
    case PLR_MARCAR:    return "Marcar cena";
    case PLR_PERDI:     return "O que eu perdi?";
    case PLR_OPTIONS:   return "Opções";
    default:            return ehCanal() ? "Guia" : epE > 0 ? "Epis\xc3\xb3""dios" : "Relacionados";
  }
}

static void corLegenda(int i,int *r,int *g,int *b){
  unsigned c=video_leg_cor_rgb(i);
  *r=(c>>16)&255;*g=(c>>8)&255;*b=c&255;
}

// Um bloco ASS na tela: quem manda em cada coisa.
//   tamanho, fonte, borda, opacidade, fundo -> SEMPRE a pessoa (acessibilidade)
//   cor  -> o arquivo, a nao ser que a pessoa tenha mexido na cor (PLR_LEG_COR)
//   lugar -> \pos / \an do arquivo; sem eles, a posicao da folha
// O \pos vem em PlayResX/PlayResY do cabecalho e vira pixel de tela por regra
// de tres. A ancora ASS e a do libass: 1-3 base, 4-6 meio, 7-9 topo; 1/4/7
// esquerda, 2/5/8 centro, 3/6/9 direita.
#define PLR_LEG_LINHAS 6
#define PLR_LEG_LARG   1660.0f
typedef struct { TxtLinha cor[PLR_LEG_LINHAS], borda[PLR_LEG_LINHAS]; int n; float w, h; TxtEstilo est; } LegBloco;

static void blocoLinha(LegBloco *bl, TxtEstilo est, const char *linha, int r, int g, int b,
                       TxtFamilia fam, int enf, float largura) {
  const VideoLegendaEstilo legEstilo=*player_leg_estilo_efetivo();
  char visual[768];
  int vao = video_leg_espaco(&legEstilo);
  if (bl->n >= PLR_LEG_LINHAS) return;
  // Arabic/Hebrew: shape + visual order of the ALREADY WRAPPED line (bidi.c).
  // Latin text comes back byte-identical.
  if (txt_bidi_legenda(fam, est, linha, visual, sizeof visual) > 0) linha = visual;
  bl->cor[bl->n]   = txt_linha_corta_enfase(est, linha, r, g, b, 255, largura, fam, enf);
  { unsigned cor = ajustes_leg_borda_rgb(legEstilo.corBorda);
    bl->borda[bl->n] = legEstilo.borda ? txt_linha_corta_enfase(est, linha, (cor >> 16) & 255, (cor >> 8) & 255, cor & 255, 255, largura, fam,
                                                                 enf) : (TxtLinha){0}; }
  if (bl->cor[bl->n].w > bl->w) bl->w = bl->cor[bl->n].w;
  bl->h += bl->cor[bl->n].h + (bl->n ? (float)vao : 0);
  bl->n++;
}

// QUEBRA POR PALAVRA (#156). Cada linha do arquivo ia inteira para o corte com
// reticencias: uma fala longa numa linha so (comum em SRT externo, que nao
// quebra) virava "... ele disse que…" e o resto da fala sumia. Agora a linha
// quebra onde passa da largura, como o player do sistema faz com a legenda
// embutida. O \n do arquivo continua sendo quebra dura. Medir cada tentativa
// rasteriza, como em txt_bloco; o cache de linhas do text.c devolve as mesmas
// no quadro seguinte.
static void montarBloco(const LegendaCue *c, TxtEstilo est, int r, int g, int b, LegBloco *bl, float largura) {
  const VideoLegendaEstilo legEstilo=*player_leg_estilo_efetivo();
  char texto[768], *linha, *salva;
  TxtFamilia fam = ajustes_legenda_estilo_ligado() && legfontes_caminho(0) ? TXT_FAMILIA_IMPORTADA1 : (TxtFamilia)legEstilo.familia;
  int enf = (c->negrito || legEstilo.negrito ? TXT_ENF_NEGRITO : 0) | (c->italico ? TXT_ENF_ITALICO : 0);
  bl->n = 0; bl->w = 0; bl->h = 0; bl->est = est;
  snprintf(texto, sizeof texto, "%s", c->texto);
  linha = strtok_r(texto, "\n", &salva);
  while (linha && bl->n < PLR_LEG_LINHAS) {
    char atual[768] = "", tent[768];
    char *palavra, *sp;
    for (palavra = strtok_r(linha, " ", &sp); palavra; palavra = strtok_r(NULL, " ", &sp)) {
      snprintf(tent, sizeof tent, "%s%s%s", atual, atual[0] ? " " : "", palavra);
      if (atual[0] &&
          txt_linha_corta_enfase(est, tent, r, g, b, 255, 1e9f, fam, enf).w > largura) {
        blocoLinha(bl, est, atual, r, g, b, fam, enf, largura);
        snprintf(atual, sizeof atual, "%s", palavra);
      } else {
        snprintf(atual, sizeof atual, "%s", tent);
      }
    }
    if (atual[0]) blocoLinha(bl, est, atual, r, g, b, fam, enf, largura);
    linha = strtok_r(NULL, "\n", &salva);
  }
}

// APP-DRAWN SUBTITLES WANT THE PREMULTIPLIED LAYER (owner 14/11/2026, "colours
// too faint at low opacity"). On the Tizen 8/9 GLView DALi composes our layer
// as straight alpha and multiplies the colour by alpha a second time
// (tpkborda.c): white at 30 % came out ~9 % bright, faint and grey. The
// premultiplied switch was only on while libass drew; now also while the app
// draws a text subtitle (main or second), from 250 ms before a cue to 1 s
// after the last one, like libass (tpkborda_quadro).
static Uint32 legAppTick;
void player_legenda_app_marcar(void) { Uint32 t = SDL_GetTicks(); legAppTick = t ? t : 1u; }
int player_legenda_app_quer(void) {
  Uint32 t = legAppTick;
  return t && (Uint32)(SDL_GetTicks() - t) < 1000u;
}

// alinha: 0 esquerda (x0 e a borda esquerda), 1 centro (x0 e o centro),
// 2 direita (x0 e a borda direita).
static float blocoX(const LegBloco *bl, int i, float x0, int alinha) {
  float w = (float)bl->cor[i].w;
  return alinha == 0 ? x0 : alinha == 1 ? x0 - w * .5f : x0 - w;
}
static GfxRect caixaFundoBloco(const LegBloco *bl, float x0, float y, int alinha) {
  int i;
  float bx0 = x0, bx1 = x0, xs[PLR_LEG_LINHAS];
  for (i = 0; i < bl->n; i++) {
    const TxtLinha *l = &bl->cor[i];
    xs[i] = alinha == 0 ? x0 : alinha == 1 ? x0 - l->w * .5f : x0 - l->w;
    if (i == 0 || xs[i] < bx0) bx0 = xs[i];
    if (i == 0 || xs[i] + l->w > bx1) bx1 = xs[i] + l->w;
  }
  return (GfxRect){ bx0 - 18.0f, y - 6.0f, bx1 - bx0 + 36.0f, bl->h + 12.0f };
}

// Owner 14/11/2026: the subtitle fades as ONE picture (Stremio, CSS opacity
// on the subtitle element): border and text composed at 1 in a group, the
// group drawn once with the opacity. The background box (its own opacity,
// video_leg_fundo_opacidade) stays outside the group.
static void desenharBloco(const LegBloco *bl, float x0, float y, float alpha, float bgAlpha, int alinha) {
  const VideoLegendaEstilo legEstilo=*player_leg_estilo_efetivo();
  static GfxGrupo grupo;
  int i, vao = video_leg_espaco(&legEstilo);
  float xs[PLR_LEG_LINHAS], topo = y, a;
  float m = 0.0f;
  GfxRect caixa = { 0, y - m, 0, bl->h + 2.0f * m + 6.0f };
  if (bl->n <= 0) return;
  player_legenda_app_marcar();
  // Caixa de fundo UNICA para o bloco inteiro. Antes cada linha desenhava a
  // sua (altura + 12, passo + 5): as duas se sobrepunham 7 px e a faixa de
  // encontro ficava mais escura que o resto — o defeito que o dono fotografou
  // nas legendas de duas linhas. Uma caixa so nao tem emenda.
  for (i = 0; i < bl->n; i++) xs[i] = blocoX(bl, i, x0, alinha);
  if (legEstilo.fundo && bgAlpha > 0.0f)
    gfx_cor(caixaFundoBloco(bl, x0, topo, alinha), .16f, 0, 0, 0, bgAlpha);
  for (i = 0; i < bl->n; i++) {
    float x = xs[i];
    if (!i || x - m < caixa.x) { if (i) caixa.w += caixa.x - (x - m); caixa.x = x - m; }
    if (x + bl->cor[i].w + m + 6.0f > caixa.x + caixa.w) caixa.w = x + bl->cor[i].w + m + 6.0f - caixa.x;
  }
  a = gfx_grupo_comecar(&grupo, caixa, alpha) ? 1.0f : alpha;
  for (i = 0; i < bl->n; i++) {
    TxtLinha l = bl->cor[i];
    float x = xs[i];
    txt_desenhar_borda(bl->borda[i], x, y, legEstilo.borda, a);
    txt_desenhar_alpha(l, x, y, a); y += l.h + (float)vao;
  }
  gfx_grupo_terminar(&grupo, alpha);
}

// LIMPA o texto que o AVPlay entrega no onsubtitlechange (#122): SRT vem com
// <i>, <b>, <font ...> e <br>; ASS com {\\tags} e \\N. O overlay desenha texto
// puro, linha por linha. Exposto para a regressao.
void player_limpar_legenda_nativa(char *s) {
  char *r = s, *w = s;
  while (*r) {
    if (*r == '<') {
      if (!strncasecmp(r, "<br", 3)) *w++ = '\n';
      while (*r && *r != '>') r++;
      if (*r) r++;
    } else if (*r == '{' && r[1] == '\\') {
      while (*r && *r != '}') r++;
      if (*r) r++;
    } else if (*r == '\\' && (r[1] == 'N' || r[1] == 'n')) { *w++ = '\n'; r += 2; }
    else if (*r == '\\' && r[1] == 'h') { *w++ = ' '; r += 2; }
    else if (*r == '\r') r++;
    else if (!strncmp(r, "&amp;", 5)) { *w++ = '&'; r += 5; }
    else if (!strncmp(r, "&lt;", 4))  { *w++ = '<'; r += 4; }
    else if (!strncmp(r, "&gt;", 4))  { *w++ = '>'; r += 4; }
    else if (!strncmp(r, "&quot;", 6)) { *w++ = '"'; r += 6; }
    else *w++ = *r++;
  }
  *w = 0;
  // Sem linhas vazias nas pontas: um "\n" final viraria um bloco mais alto.
  while (w > s && (w[-1] == '\n' || w[-1] == ' ')) *--w = 0;
  r = s; while (*r == '\n' || *r == ' ') r++;
  if (r != s) memmove(s, r, strlen(r) + 1);
}

int player_texto_legenda_nativa(char *dst, int tam) {
  if (!video_legenda_nativa(dst, tam)) return 0;
  player_limpar_legenda_nativa(dst);
  return dst[0] != 0;
}

/* O uMS da C9 limita fonte e escala. OpenSubtitles passa por este overlay
 * SDL/GLES, exatamente como o overlay HTML do app web. Desde o #92 tambem
 * desenha ASS: varios blocos ao mesmo tempo, cada um no seu lugar. */
/* Onde o video esta NESTE quadro — e ali que o ASS e composto: as placas do
 * arquivo sao posicionadas em cima da imagem, nao da tela. Segue o mesmo
 * caminho do plano de hardware: miniatura, animacao da janela, modo de
 * proporcao (inclusive o retangulo virtual que passa da tela no zoom) e o
 * recuo do painel de creditos. Sem as dimensoes do quadro, a tela inteira. */
static PlrRect areaVideoLegenda(void) {
  PlrRect r = { 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, d, o;
  if (video_largura() < 2 || video_altura() < 2) return r;
  if (mini) return miniDestino();
  if (janAtiva) return janAgora;
  r = aspectoRect(aspectoVideo());
  if (encolhe > 0.999f) return r;
  d = aspectoVisivel(aspectoVideo());
  o = destinoComRecuo(d);
  r.x = o.x + (r.x - d.x) * encolhe;
  r.y = o.y + (r.y - d.y) * encolhe;
  r.w *= encolhe; r.h *= encolhe;
  return r;
}

/* Tamanho da folha aplicado ao ASS: 120 % e o padrao do app, e no ASS o
 * padrao e o tamanho que o autor escolheu. O resto e proporcional — tudo
 * cresce junto, como o sub-scale do mpv, sem mexer em cor, borda ou lugar. */
static double escalaFonteAss(void) {
  int pct = player_leg_estilo_efetivo()->tamanho;
#ifdef NV_TPK
  /* Styled ASS on the .tpk: its own dialogue size (Subtitles > Style), 100 %
   * = as authored; libass scales only the dialogue (selective font scale). */
  if (ass_novo_ligado()) return assperf_get(AP_ASSTAM) / 100.0;   /* signs & songs never (libass nv_sign, asssinais.h) */
#endif
  if (pct < TXT_LEG_PCT_MIN) pct = TXT_LEG_PCT_MIN;
  if (pct > TXT_LEG_PCT_MAX) pct = TXT_LEG_PCT_MAX;
  return pct / 120.0;
}

// Base (y) da pilha de baixo da legenda principal: posicao da folha, barra de
// controles e botao de proximo episodio. Compartilhada com a segunda legenda
// em modo "Junto da principal" (R4).
// Lugar que a segunda legenda ocupa EMBAIXO da principal ("Junto da
// principal"): a principal sobe isso. Zero fora desse modo.
static float leg2Reserva;
float player_base_legenda(float baseNormal, int cartaoProximoNoAr) {
  return cartaoProximoNoAr ? 690.f : baseNormal;
}
static float baseLegendaPrincipal(void) {
  const VideoLegendaEstilo legEstilo=*player_leg_estilo_efetivo();
  float base = (visivel && !faixas_estilo_topo() ? 760.f : 1000.f) - leg2Reserva;
  if (visivel && transporteToque() && !faixas_estilo_topo())
    base = fminf(base, (transporteBarraY() - 48.0f) * gfx_escala_ui() - leg2Reserva);
  // A LEGENDA SOBE SO ENQUANTO O CARTAO ESTA NA TELA (2.0.3). Subia pela
  // JANELA do cartao (a oferta do proximo), nao pelo cartao: ela continua
  // verdadeira depois de Voltar/Baixo dispensar o cartao (e ate o fim do
  // episodio), e tambem quando o cartao nao chega a subir (sem proximo na
  // lista do posplay). O relato da Samsung: o cartao apareceu no meio do
  // episodio, foi dispensado, e a legenda ficou no meio da tela ate o episodio
  // seguinte. Vale para todo alvo: o overlay de legenda e o mesmo.
  base = player_base_legenda(base, posplay_sobre_video() || partescartao_visivel());
  // Abaixo do padrao (3) o passo e de 20 e nao de 48: com 48 as posicoes 1 e 2
  // punham a base em 1144 e 1096, fora da tela de 1080 — a legenda sumia, e a
  // previa da barra de estilo mostrou isso na primeira captura.
  if (legEstilo.posicao >= 3) base -= (legEstilo.posicao - 3) * 48.f;
  else base += (3 - legEstilo.posicao) * 20.f;
  return base;
}

// As duas linhas precisam da MESMA amostra inclusive na borda entre
// falas. Uma segunda manual recebe o relogio bruto para aplicar o mapa e
// o atraso proprios. A traducao usa o tempo final da legenda que a gerou.
typedef struct { double bruta, mapeada; int offsetMs; } InstanteLegenda;
static InstanteLegenda instanteLegenda(void) {
  double pos = posLegenda();
  int offset = legsync_offset_ms(player_leg_estilo_efetivo()->atrasoMs);
  return (InstanteLegenda){ pos, legsync_posicao(pos), offset };
}
static double instanteEfetivo(InstanteLegenda t) { return t.mapeada + t.offsetMs / 1000.0; }
static double instanteSegunda(InstanteLegenda t) {
  return legenda2_traduzida() ? instanteEfetivo(t) : t.bruta;
}
double player_posicao_legenda_efetiva(void) { return instanteEfetivo(instanteLegenda()); }

static void desenharLegendaPrincipal(float *topoPilha, InstanteLegenda instante);
static void desenharLegendaExternaCorpo(void);
/* A legenda e conteudo do filme, nao interface: o brilho do player nao a toca. */
static int legSobreVeu;
static void desenharLegendaExterna(void) {
  const float osd = gfx_osd_mult;
  if (pausao_visivel()) return;
  if (!legSobreVeu && faixas_estilo_topo() && !telefoneui_ativo()) return;
  gfx_osd_mult = 1.0f;
  desenharLegendaExternaCorpo();
  gfx_osd_mult = osd;
}
// F11-11: com a barra de estilo aberta a legenda (ou o exemplo) sai DEPOIS do veu
// da folha, chamada por faixas.c, para cor e opacidade aparecerem como no filme.
void player_legenda_sobre_veu(void) {
  if (!aberto) return;
  legSobreVeu = 1;
  desenharLegendaExterna();
  legSobreVeu = 0;
}
static void desenharLegendaExternaCorpo(void) {
  /* F04: SECOND SUBTITLE (legendasui.h). Before every primary early return
   * (libass, no cues) so both show in every branch; its own document and
   * offset. R4: "No topo" draws it first, in the top band; "Junto da
   * principal" draws it AFTER the primary, stacked right above it, so it needs
   * where the primary's bottom stack starts (topo). Geometry is explicit. */
  // HIDDEN WHILE SCRUBBING (owner 28/11, log 4): the picture stays where the
  // scrub began, so lines of the scrub point were the wrong scene, and each new
  // one cost a rasterization (frames of 30-65 ms). They return the frame the
  // seek is sent (on the .tpk, as soon as the TV says where it landed).
  if (scrubbing && comVideo) return;
#ifdef NV_TPK
  if (video_pos_incerta()) return;   // the same wait as the primary (seek not landed yet)
#endif
  PlrRect av = areaVideoLegenda();
  int junto = ajustes_leg2_junto() && !faixas_legenda_eh_pgs();
  InstanteLegenda instante = instanteLegenda();
  LegendasGeo g2 = { av.x, av.y, av.w, av.h, anim * entrada, entrada, instanteSegunda(instante), junto, 0.0f, 0 };
  float topo = -1.0f;
  // "Junto da principal": A SECUNDARIA FICA EMBAIXO (dono, 05/10/2026; antes
  // ia em cima). A principal sobe a altura dela e ela termina onde a principal
  // terminava. Com ASS (libass) a principal nao se move — ali a secundaria
  // continua em cima, estimada como sempre.
  leg2Reserva = 0.0f;
  g2.baseY = baseLegendaPrincipal();   // safe anchor for an explicit secondary position
  if (legendasui_principal_letreiros()) {
    // 06/11 (dono): a Signs & Songs main (libass places the signs) leaves the
    // dialogue spot to the second, which ends where the main's text would.
    legendasui_banda_zerar();
    desenharLegendaPrincipal(&topo, instante);
    g2.lugarPrincipal = 1;
    legendasui_desenhar_secundaria(&g2);
    return;
  }
  if (junto) legendasui_banda_zerar(); else legendasui_desenhar_secundaria(&g2);
  if (junto && (!assrender_ativo() || assrender_texto_simples())) {
    float h2 = legendasui_altura_secundaria(&g2);
    float baseOrig = baseLegendaPrincipal();
    if (h2 > 0.0f) leg2Reserva = h2 + 10.0f;
    desenharLegendaPrincipal(&topo, instante);
    leg2Reserva = 0.0f;
    g2.baseY = baseOrig + 10.0f;   // o bloco termina na base original
    legendasui_desenhar_secundaria(&g2);
    return;
  }
  desenharLegendaPrincipal(&topo, instante);
  if (junto) { g2.baseY = topo >= 0.0f ? topo : baseLegendaPrincipal(); legendasui_desenhar_secundaria(&g2); }
}

#ifdef NV_TPK
/* Como a externa acima: o brilho do player (gfx_osd_mult, 0,80 no padrao e
 * menos com o degrau automatico) multiplicava a COR do libass — a mascara
 * branca do typeset virava cinza e as bordas claras escureciam (Kaguya,
 * INBOX). A legenda e conteudo do filme: desenha a 1,0. */
static void desenharLegendaPrincipalCorpo(float *topoPilha, InstanteLegenda instante);
static void desenharLegendaPrincipal(float *topoPilha, InstanteLegenda instante) {
  const float osd = gfx_osd_mult;
  gfx_osd_mult = 1.0f;
  desenharLegendaPrincipalCorpo(topoPilha, instante);
  gfx_osd_mult = osd;
}
static void desenharLegendaPrincipalCorpo(float *topoPilha, InstanteLegenda instante){
#else
static void desenharLegendaPrincipal(float *topoPilha, InstanteLegenda instante){
#endif
#ifdef NV_TPK
  /* Seek feito e a TV ainda nao disse onde caiu (quadro-chave, ate segundos
   * antes do alvo): desenhar agora mostraria o letreiro de outra cena. */
  if (video_pos_incerta()) return;
  if (tbr_ativo() && video_tpk_queimada() >= 0 && video_tpk_queimada() == faixas_legenda_ativa()) return;
#endif
  const VideoLegendaEstilo legEstilo=*player_leg_estilo_efetivo();
  // Gate collector output, preserving native callback rendering below.
  int overlay = faixas_legenda_overlay();
  PlrRect bitmapArea = areaVideoLegenda();
  float bitmapAlpha = leg_opacidade_alpha(legEstilo.opacidade) * entrada;
  if (overlay && video_dts_legenda_desenhar(instante.bruta, legEstilo.atrasoMs,
        bitmapArea.x, bitmapArea.y, bitmapArea.w, bitmapArea.h, bitmapAlpha)) {
    imgsub_gl_limpar();
    return;
  }
  // PGS decodificado pelo app (mkvass): so ha quadros quando a faixa e de imagem.
  if (overlay && imgsub_desenhar(instanteEfetivo(instante),
        bitmapArea.x, bitmapArea.y, bitmapArea.w, bitmapArea.h, bitmapAlpha)) return;
  /* Authored ASS keeps its styles until the corresponding user setting
   * changes. Size remains proportional; opacity and delay apply globally. */
  int r, g, b;
  // F05: manual + automatico aceito, UMA vez, so para o documento dono do
  // overlay (sem ele, o manual intacto). O estilo guarda o ATRASO da pessoa
  // (positivo = a legenda aparece mais tarde); legsync_offset_ms ja devolve o
  // deslocamento de busca (positivo adianta, como sempre).
  int atraso = instante.offsetMs;
  // Escala/trechos aceitos: o instante na legenda, nao no video (o mesmo
  // para libass e para o desenho do app).
  double posBruta = instante.bruta;
  double posLeg = instante.mapeada;
  assrender_aplicar_invalidacao();
  assrender_definir_cor(0, 0, 0, 0);
  assrender_definir_peso(ajustes_legenda_ass_peso());   // fora do .tpk (asspeso.h); no .tpk nao faz nada
  if (overlay && assrender_ativo()) {
    PlrRect area = areaVideoLegenda();
    {
      static const char *const families[] = {
        "Inter Display", "LG Display", "Droid Sans",
        "Montserrat", "Roboto", "Atkinson Hyperlegible Next",
        "JetBrains Sans"
      };
      /* unitsPerEm / (usWinAscent + usWinDescent) x 1000 of the bundled
       * files (libass sizes a face by its win metrics); 0 = unknown. Only
       * the soft shadow of Outline uses it (assrender.c). */
      static const short emMil[] = { 826, 0, 0, 640, 833, 711, 855 };
      _Static_assert(sizeof families / sizeof *families == TXT_FAMILIA_N, "one ASS name per subtitle family");
      _Static_assert(sizeof emMil / sizeof *emMil == TXT_FAMILIA_N, "one em ratio per subtitle family");
      PlainAssStyle style = {0};
      int pct = legEstilo.tamanho, fam = legEstilo.familia;
      float base = baseLegendaPrincipal();
      if (pct < TXT_LEG_PCT_MIN) pct = TXT_LEG_PCT_MIN;
      if (pct > TXT_LEG_PCT_MAX) pct = TXT_LEG_PCT_MAX;
      style.size = (pct / 10) * 4;
      if (fam < 0 || fam >= (int)(sizeof families / sizeof families[0])) fam = 0;
      snprintf(style.font, sizeof style.font, "%s", families[fam]);
      style.emMil = emMil[fam];
      corLegenda(legEstilo.cor, &r, &g, &b);
      style.rgb = (r << 16) | (g << 8) | b;
      style.background = legEstilo.fundo >= 0 && legEstilo.fundo <= 4 ? (legEstilo.fundo ? 1 : 0) : 0;
      style.bgOpacity = video_leg_fundo_opacidade(&legEstilo);
      style.border = legEstilo.borda; style.bold = legEstilo.negrito;
      style.outlineRgb = (int)ajustes_leg_borda_rgb(legEstilo.corBorda);
      style.overrides = ajustes_legenda_estilo_ligado()?legTocado:0;
      if (ajustes_legenda_estilo_ligado() && assrender_fonte_local_ativa(legfontes_caminho(0))) {
        snprintf(style.font, sizeof style.font, "%s", legfontes_nome_ass(0));
        style.overrides |= PLAIN_ASS_FONT;
      }
      style.marginV = (int)(1080.f - base);
      assrender_definir_texto_estilo(&style);
      /* Plain captions follow the old screen-space layout; authored ASS
       * still follows the video rectangle and the author's styling. */
      if (assrender_texto_simples()) area = (PlrRect){0, 0, NV_TELA_W, NV_TELA_H};
    }
    float alpha = leg_opacidade_alpha(legEstilo.opacidade) * entrada;
#ifdef NV_TPK
    /* Styled ASS: the signs and typesetting (white masks) are part of the
     * picture; the opacity from Subtitles > Style goes to the dialogue only,
     * inside libass (assperf AP_ASSOPAC). Plain text follows the sheet. */
    if (ass_novo_ligado() && !assrender_texto_simples()) alpha = entrada;
#endif
    assrender_pixels_por_unidade(gfx_px_por_unidade());
    assrender_definir_layout(area.x, area.y, area.w, area.h,
                             assrender_texto_simples() ? 1920 : video_largura(),
                             assrender_texto_simples() ? 1080 : video_altura(),
                             assrender_texto_simples() ? 1.0 : escalaFonteAss());
#ifdef NV_TPK
    assrender_definir_fps(legimagem_fps());   // frame grid (assrender.c)
    { int mz, fx, hdr;   // YCbCr matrix of styled ASS (assrender.c)
      if (!video_tpk_cor(&mz, &fx, &hdr)) mz = fx = hdr = 0;
      assrender_definir_cor_video(mz, fx, hdr, video_altura()); }
#endif
    // #772/F83: a guarda de divergencia do renderer compara a leitura BRUTA
    // do relogio (antes do mapa legsync) com o numero do video — posLeg ja
    // sai escalada pelo AutoSync e diverge dele sem salto nenhum.
    assrender_posicao_legenda(posBruta);
    assrender_desenhar(posLeg, atraso, alpha,
                        0, 0, NV_TELA_W, NV_TELA_H);
    // R4: libass nao informa onde pintou. Estima duas linhas no tamanho da
    // folha acima da base, para a segunda legenda empilhada nao cobri-las.
    *topoPilha = baseLegendaPrincipal() - (2.0f * 58.0f + 5.0f) * (float)escalaFonteAss();
    return;
  }
  LegendaCue cues[LEGENDA_SIMULTANEAS];
  int n = overlay ? legenda_cues(posLeg, atraso, cues, LEGENDA_SIMULTANEAS) : 0, i;
  // Sem legenda externa, a EMBUTIDA que o player nativo nao desenha (#122):
  // o mesmo overlay, com a mesma folha de estilo da pessoa.
  if (n <= 0 && comVideo && player_texto_legenda_nativa(cues[0].texto, sizeof cues[0].texto)) {
    cues[0].inicio = cues[0].fim = 0; cues[0].an = 0; cues[0].negrito = cues[0].italico = 0;
    cues[0].cor = -1; cues[0].posX = cues[0].posY = -1.f; cues[0].resX = cues[0].resY = 0.f;
    cues[0].ordem = 0;
    n = 1;
  }
  // PREVIA DA BARRA DE ESTILO (faixas.c): sem fala neste instante, DUAS
  // linhas de exemplo com o estilo da pessoa, para tamanho, cor, posicao,
  // espacamento e fundo terem o que mostrar ao vivo.
  if (n <= 0 && faixas_previa_estilo() && !faixas_legenda_eh_pgs()) {
    char preview[sizeof cues[0].texto];
    memset(&cues[0], 0, sizeof cues[0]);
    snprintf(preview, sizeof preview, "%s", i18n("Assim a legenda vai aparecer"));
    { size_t len = strlen(preview), melhor = 0, distancia = (size_t)-1;
      for (size_t k = 1; k < len; k++) if (preview[k] == ' ') {
        size_t d = k > len / 2 ? k - len / 2 : len / 2 - k;
        if (d < distancia) { melhor = k; distancia = d; }
      }
      if (melhor) preview[melhor] = '\n';
    }
    snprintf(cues[0].texto, sizeof cues[0].texto, "%s", preview);
    cues[0].cor = -1; cues[0].posX = cues[0].posY = -1.f;
    n = 1;
  }
  /* The next cue within 250 ms: the premultiplied layer is on before it shows. */
  if (n <= 0 && overlay) { LegendaCue prox; if (legenda_cues(posLeg + 0.25, atraso, &prox, 1) > 0) player_legenda_app_marcar(); }
  if (n <= 0) return;
  /* SYNC DIAGNOSTIC (owner 14/11/2026, "subtitles don't seem to sync"): when a
   * new cue shows, how late it is on the subtitle clock and every term of that
   * clock. The first 12 cues after each new subtitle document, then one every
   * 30 s. lateness = (position on the subtitle's timeline) - cue start: about
   * one frame means the app drew it on time for the player's clock. */
  { static unsigned gerVista; static double inicioVisto = -1.0; static int nLog; static Uint32 ultLog;
    unsigned ger = legenda_geracao();
    double t = posLeg + atraso / 1000.0;
    if (ger != gerVista) { gerVista = ger; nLog = 0; inicioVisto = -1.0; }
    if (overlay && cues[0].fim > cues[0].inicio && cues[0].inicio != inicioVisto) {
      Uint32 agora = SDL_GetTicks();
      inicioVisto = cues[0].inicio;
      if (nLog < 12 || agora - ultLog >= 30000u) {
        char trecho[40]; size_t k;
        snprintf(trecho, sizeof trecho, "%s", cues[0].texto);
        for (k = 0; trecho[k]; k++) if (trecho[k] == '\n' || trecho[k] == '\r') trecho[k] = ' ';
        nLog++; ultLog = agora;
        printf("[legshow] cue %.3f-%.3f shown at %.3f (late %+d ms) | video %.3f, subtitle clock %.3f, "
               "picture-sync -%d ms, burn-in clock %+d ms, offset %+d ms (manual %+d) | \"%s\"\n",
               cues[0].inicio, cues[0].fim, t, (int)lround((t - cues[0].inicio) * 1000.0),
               comVideo ? video_pos() : posSeg, posBruta,
#ifdef NV_TPK
               legimagem_ms(), (int)lround(tbr_correcao() * 1000.0),
#else
               0, 0,
#endif
               atraso, legEstilo.atrasoMs, trecho);
        fflush(stdout);
      }
    } }
  int pct=legEstilo.tamanho;if(pct<TXT_LEG_PCT_MIN)pct=TXT_LEG_PCT_MIN;if(pct>TXT_LEG_PCT_MAX)pct=TXT_LEG_PCT_MAX;pct=(pct/10)*10;
  TxtEstilo est=(TxtEstilo)(TXT_LEG_50+(pct-50)/10);corLegenda(legEstilo.cor,&r,&g,&b);
  float alpha=leg_opacidade_alpha(legEstilo.opacidade)*entrada;
  // A opacidade do FUNDO e independente da do texto: o pedido do dono e fundo
  // preto a 75% com a letra a 100%. O fade do player (entrada) vale para os
  // dois, mas a escolha de opacidade de um nao mexe no outro.
  float bgAlpha = (float)video_leg_fundo_opacidade(&legEstilo) / 100.0f * entrada;
  // A pilha "normal" (sem \pos e sem \an, ou \an 2): empilha de baixo para
  // cima a partir da base da folha, como o SRT sempre fez.
  // Com a barra de estilo no topo a base e a da reproducao sem controles: a
  // previa mostra onde a legenda vai tocar, nao onde ela fica com a barra.
  float base = baseLegendaPrincipal();
  *topoPilha = base;
  float baseTopo = legendasui_topo_livre(80.f);  // pilha do \an8 (letreiros), abaixo da 2a legenda (F04)
  float baseMeio = NV_TELA_H * .5f;
  // A folha de faixas pode cobrir o final da fala. Quando alcanca a
  // banda inferior, manter o dialogo na parte livre, assim como a
  // segunda legenda faz no topo. Coordenadas ASS explicitas nao mudam.
  float centro = NV_TELA_W * .5f, largura = PLR_LEG_LARG;
  GfxRect painel;
  if (faixas_aberta() && !faixas_estilo_topo() && plrilha_rect(&painel)) {
    float s = gfx_escala_ui();
    if (painel.y * s < base && (painel.y + painel.h) * s > base - 180.0f) {
      float x0 = 60.0f, x1 = NV_TELA_W - 60.0f;
      if ((painel.x + painel.w * .5f) * s > centro) x1 = painel.x * s - 32.0f;
      else x0 = (painel.x + painel.w) * s + 32.0f;
      if (x1 - x0 >= 560.0f) {
        centro = (x0 + x1) * .5f;
        largura = fminf(largura, x1 - x0);
      }
    }
  }
  for (i = 0; i < n; i++) {
    const LegendaCue *c = &cues[i];
    LegBloco bl;
    int cr = r, cg = g, cb = b;
    int an = c->an > 0 && c->an <= 9 ? c->an : 2;
    int alinha = (an - 1) % 3;        // 0 esq, 1 centro, 2 dir
    int fila   = (an - 1) / 3;        // 0 base, 1 meio, 2 topo
    if (c->cor >= 0 && !player_leg_estilo_tocado(PLR_LEG_COR)) { cr = (c->cor >> 16) & 255; cg = (c->cor >> 8) & 255; cb = c->cor & 255; }
    int pos = c->posX >= 0.f && c->posY >= 0.f && c->resX > 0.f && c->resY > 0.f;
    montarBloco(c, est, cr, cg, cb, &bl, !pos && an == 2 ? largura : PLR_LEG_LARG);
    if (!bl.n) continue;
    if (pos) {
      // \pos: o ponto e a ANCORA do bloco (libass): x conforme alinha, y a
      // base/meio/topo do bloco conforme a fila.
      float x = c->posX * NV_TELA_W / c->resX, y = c->posY * NV_TELA_H / c->resY;
      float yTopo = fila == 0 ? y - bl.h : fila == 1 ? y - bl.h * .5f : y;
      if (yTopo < 0) yTopo = 0;
      if (yTopo + bl.h > NV_TELA_H) yTopo = NV_TELA_H - bl.h;
      desenharBloco(&bl, x, yTopo, alpha, bgAlpha, alinha);
      continue;
    }
    { float margem = 60.f;
      float x = an == 2 ? centro : alinha == 0 ? margem : alinha == 1 ? NV_TELA_W * .5f : NV_TELA_W - margem;
      if (fila == 2)      { desenharBloco(&bl, x, baseTopo, alpha, bgAlpha, alinha); baseTopo += bl.h + 10.f; }
      else if (fila == 1) { desenharBloco(&bl, x, baseMeio - bl.h * .5f, alpha, bgAlpha, alinha); baseMeio += bl.h + 10.f; }
      else                { base -= bl.h; desenharBloco(&bl, x, base, alpha, bgAlpha, alinha); *topoPilha = base; base -= 10.f; } }
  }
}

// PONTEIRO (#99). Os alvos mexem nas MESMAS variaveis das setas (botao,
// barraFoco, skipFoco) e todos acordam os controles: mexer a mao sobre o
// video e o "toque" que faz a barra subir. Clicar no video (fora dos
// controles) e o OK dos controles escondidos: Play/Pause.
static float barraPtrX, barraPtrW = NV_TELA_BASE_W;
static int ponteiroNoPlayer(void) {
  // "O que achou?" com os controles escondidos e dono das teclas
  // (reacao_evento): o alvo de tela inteira do player cobriria as pilulas dele.
  return ponteiro_ativo() && aberto && !saindo &&
         !posplay_visivel() && !pausao_visivel() && !(reacao_visivel() && !visivel) &&
         !outroCorteDialogo;   // so os botoes da pergunta respondem
}
// Uma folha já é dona do controle enquanto nasce da Ilha. O fundo não deve
// pausar, buscar nem deslocar o foco até que ela devolva o controle.
static int ponteiroNoTransporte(void) {
  if (!ponteiroNoPlayer()) return 0;
  if (!osdRevela()) return 1;
  return !recuperacaoSemVideo() && !player_opcoes_aberta() && !central_aberta() && !playinfo_aberto() &&
         !episodios_aberto() && !faixas_aberta() && !stream_folha_aberta() &&
         !cenasAberto && !perdiAberto && !nesteAberto && !juntosui_aberta() &&
         !retomarDialogo && !durDivDialogo && !erroFonte && !addonguia_aberto();
}
// DEDO (#216): tocar no video com os controles escondidos so os mostra (o
// gesto de todo player de celular); com eles na tela, tocar no video os
// esconde. Play/Pause por dedo e o botao. O Magic Remote segue como antes.
static int visivelAntesDoToque;
static void ponteiroAcordar(int a, int b) {
  (void)a; (void)b;
  // Levar o cursor ate o botao da oferta nao pode derruba-la; o clique no video
  // ainda age (ponteiroPlayPause). Toque segue mostrando os controles.
  if (!ponteiro_toque() && desfazerNoAr(SDL_GetTicks())) {
    // Sem isto o video ja contaria como focado e o cursor parado nele nunca
    // acordaria os controles depois da oferta.
    ponteiro_esquecer_foco();
    return;
  }
  if (ponteiro_toque()) visivelAntesDoToque = visivel;
  if (!visivel && osdRevela()) transporteInicio();
  soBarra = 0; acordar();
}
static void ponteiroPlayPause(int a, int b) {
  (void)a; (void)b;
  if (ponteiro_toque()) { if (visivelAntesDoToque) visivel = 0; return; }
  transporteInicio();
  alternarTocando(); acordar();
}
static void ponteiroBotao(int i, int b) {
  (void)b;
  if (i < 0 || i >= PLR_NBTNS || !transporteDisponivel(i, 1)) return;
  botao = i; barraFoco = 0; skipFoco = 0; acordar();
}
static void ponteiroAtivarBotao(int i, int b) {
  (void)b;
  if (!transporteHabilitado(i)) return;
  ponteiroBotao(i, 0);
  // Conservar a prioridade dos paineis, como o Enter sintetizado do ponteiro.
  SDL_Event e; SDL_zero(e); e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_RETURN;
  player_evento(&e);
  e.type = SDL_KEYUP; player_evento(&e);
}
static void ponteiroBotaoInativo(int i, int b) { (void)i; (void)b; }
static void ponteiroRevelar(int a, int b) {
  (void)a; (void)b;
  if (!osdRevela() || !barraFoco || capFoco || skipFoco || scrubbing) return;
  soBarra = 0; transporteRevelar(); acordar();
}
static void ponteiroBarra(int a, int b) { (void)a; (void)b; barraFoco = 1; skipFoco = 0; acordar(); }
// Clique na barra PROCURA ali — o que o mouse faz em qualquer player. Canal ao
// vivo nao tem para onde ir.
static void ponteiroBuscar(int a, int b) {
  float f;
  (void)a; (void)b;
  acordar();
  if (ehCanal() || duracaoSeg <= 0.0f || barraPtrW <= 0.0f) return;
  // A barra mora na tela virtual do OSD; o ponteiro, na real.
  f = anim_clamp((ponteiro_x() / gfx_escala_ui() - barraPtrX) / barraPtrW, 0.0f, 1.0f);
  if (ponteiro_toque()) {
    // ARRASTAR NA BARRA (#216): o mesmo avanco das setas (saltar) — video
    // pausado, posSeg na mao do dedo, UMA busca no fim (terminarSalto, depois
    // de PLR_SCRUB_FIM_MS sem movimento).
    if (!scrubbing) iniciarSalto(1);
    barraFoco = 1; skipFoco = 0;
    posSeg = barraMin() + f * (barraMax() - barraMin());
    scrubUltimo = SDL_GetTicks();
    return;
  }
  double de = comVideo ? video_pos() : posSeg;
  posplay_busca_usuario();
  posSeg = barraMin() + f * (barraMax() - barraMin());
  if (comVideo && saltoOutraParte(posSeg)) return;
  posSeg = anim_clamp(posSeg, 0.0f, duracaoSeg);
  posSeg = (float)encaixarBusca(posSeg, de, 0.5);
  recuarAutomatico(de, posSeg);
  if (comVideo) {
    legTempBusca(de, posSeg);
    if (posSeg >= de) creditosauto_buscar(&creditosAuto, posSeg);
    buscarUsuario(posSeg);
  }
}
// Marker timing alone cannot prove that the current source is playing. Once it
// played, pause/scrub keep the button; a new source (tocarFonteInterno) clears it.
static int skipDisponivel(void) {
  if (player_carregando() || erroFonte || saindo || cine.veu > 0.01f || dvtela_ativa()) return 0;
  if (ehCanal()) return 0;   // canal ao vivo nao tem trecho de titulo
  if ((scrubbing || seekAnim > 0.01f) && osdNovo()) return 0; // a prévia ocupa a área de Pular
  if (posplay_visivel()) return 0;   // F11-27: o cartao "A seguir" ocupa o canto do pular
  if (!comVideo) return 1;   // host/screenshot: no pipeline to wait for
  if (!skipLiberado)
    skipLiberado = fontePrincipal() && retomadaAplicada && video_tocando() && !video_iniciando() &&
#ifdef NV_ANDROID
                   video_quadro_visto() &&
#endif
                   !video_bufferando_ms();
  return skipLiberado && fontePrincipal();
}
static void ponteiroSkip(int a, int b) { (void)a; (void)b; if (!trechoPulavel(NULL)) return; skipFoco = 1; barraFoco = 1; acordar(); }

static void desenharAcoesEpisodioCorpo(void);
static GfxRect pularTV(PlrAcaoTV b, float x, float y, float a) {
  GfxRect r = {x, y, b.largura, PLR_ACAO_H};
  unsigned tinta = plr_botao_acetinado(r, b.foco, a);
  TxtLinha l = txt_linha_corta(TXT_CB_22B, b.rotulo, 255, 255, 255, 255, r.w - 80);
  float ix = x + (r.w - l.w - 32) * 0.5f, cy = y + r.h * 0.5f;
  gfx_icone((GfxRect){ix, cy - 11, 22, 22}, b.icone, GFX_TOK_RGB(tinta), a);
  txt_desenhar_tom(l, ix + 32, cy - l.h * 0.5f, GFX_TOK_RGB(tinta), a);
  return r;
}
// O botao de pular e OSD: camada ampliada (escala.h), na tela virtual.
static void desenharAcoesEpisodio(void){
  ESCALA_INI();
  desenharAcoesEpisodioCorpo();
  ESCALA_FIM();
}
static void desenharAcoesEpisodioCorpo(void){
  const CatEp *prox=player_proximo_episodio();double fim;int tipo=0;
  if (capFoco) skipFoco = 0;   // a fileira de capitulos toma o lugar: o botao cruza com ela
  if (!skipDisponivel() || capAnim > 0.99f) { skipFoco = 0; return; }
  intro_definir_duracao(duracaoReal ? (double)duracaoSeg : 0.0, epE <= 0);
  int trecho=intro_botao_config(posSeg,monoSeg(),visivel,skipFoco&&visivel,&fim,&tipo,
    ajustes_show_skip_intro(),ajustes_show_skip_recap(),ajustes_show_skip_credits(),ajustes_show_skip_cena());
  // A CAIXA DE "Próximo episódio" QUE FICAVA AQUI FOI APAGADA. Era um retangulo
  // de posicao fixa em {420,720} que caia por cima da barra de tempo, sem foco
  // e sem parecer clicavel — o dono fotografou. O proximo episodio agora e um
  // cartao no molde do de episodios.c, desenhado por posplay.c, ancorado acima
  // dos controles e com a mesma janela de aparicao que esta caixa usava
  // (ofertaProximo). Duas interfaces para a mesma coisa na mesma tela era o
  // defeito de fundo; sobrou uma.
  (void)prox;
  // M7: ao acabar o trecho, com Back ou passados os 10 s o botao SAI em 180 ms
  // na pose em que estava; ate aqui ele sumia num quadro so.
  static int saiTipo, saiSel;
  int sai = !trecho;
  if (sai) {
    skipFoco = 0;
    if (!skipAnimAtivo || skipAnim <= 0.005f) return;
    tipo = saiTipo;
  }
  {
    // P5a: alinhado a direita da fileira. Sobe acima da barra quando o OSD abre.
    // Creditos com cena depois (feat/mkv-chapter-segments, Nuvio TV "Skip to
    // Post-Credits"): o pulo para no comeco da cena, e o rotulo diz isso.
    int paraCena=tipo==INTRO_CREDITOS&&intro_cena_pos(duracaoSeg,NULL,NULL,NULL);
    // Rotulos do NuvioTV: "Skip Ending" no fim de episodio, "Skip Credits" so
    // em filme (epE <= 0), e "Post credits" so com cena de verdade depois.
    const char *rot=tipo==INTRO_POS_CREDITOS?"Pular cena":
                    tipo==INTRO_RESUMO?"Pular resumo":
                    paraCena?"P\xc3\xb3s-cr\xc3\xa9" "ditos":
                    tipo==INTRO_CREDITOS&&epE<=0?"Pular cr\xc3\xa9" "ditos":
                    tipo==INTRO_CREDITOS?"Pular encerramento":"Pular abertura";
    int sel=sai?saiSel:(skipFoco&&visivel)||!visivel;
    saiTipo=tipo; saiSel=sel;
    // O trecho nasce neste desenho e a curva so parte no proximo passo: ate la
    // vale 0, senao o botao pisca inteiro por um quadro antes de entrar.
    float sa = skipAnimAtivo || comVideo ? skipAnim : 1.0f;
    float dy = playerAnimReduzida() ? 0.0f : (1.0f - sa) * 16.0f;
    int tv = osdRevela();
    float margem = tv ? NV_ILHA_MARGEM_D : PLR_MARGEM;
    float f = tv && playerAnimReduzida() ? (float)sel : foco_vivo(&skipFoco, 0, sel);
    // Reserve a largura do foco, inclusive em repouso, para manter o alvo fixo.
    PlrAcaoTV acao = plrAcaoMedir("pl_skip-forward", i18n(rot), tv ? 1 : f, NULL, 0);
    acao.foco = f;
    acao.largura = fminf(acao.largura, NV_VTELA_W - 2 * margem);
    float x = NV_VTELA_W - margem - acao.largura;
    float y = anim_mistura(NV_VTELA_H - PLR_ACAO_BASE, (osdNovo() ? NV_VTELA_H - 346.0f : transporteBarraY() - 48) - PLR_ACAO_H, anim) + dy;
    float alfa = entrada * sa * (1.0f - capAnim);
    if (alfa <= 0.005f) return;
    // Cruza com o veu dos controles: tira-lo no quadro em que eles sao pedidos
    // piscava o rodape claro.
    float veu = alfa * (1 - anim);
    if (veu > 0.004f) {
      plrVeuBase(NV_VTELA_W, NV_VTELA_H, 300, 0, 0.45f, 0.55f * veu, 0.60f * veu);
    }
    GfxRect p = tv ? pularTV(acao, x, y, alfa) : plrAcaoDesenhar(acao, x, y, alfa);
    if (!sai && !capFoco && ponteiroNoTransporte()) ponteiro_alvo(p.x, p.y, p.w, p.h, ponteiroSkip, NULL, 0, 0);
  }
}

// --- O CORPO DA ILHA AO ABRIR A FONTE E NO ERRO ------------------------------
// A ARTE DO TITULO NO TOPO DO CARTAO (dono, 04/10: "o opening source podia
// mostrar a arte da logo"): a mesma logo do hero/detalhe (logotitulo.h), numa
// caixa reservada e centrada; sem logo, o nome em texto na MESMA caixa.
#define CAR_LOGO_H 44.0f
#define CAR_LOGO_W 260.0f
static void arteCarregando(float x, float y, float w, float a, int dv) {
  float maxW = dv ? 560.0f : CAR_LOGO_W, maxH = dv ? 93.0f : CAR_LOGO_H;
  const CatItem *ci = (!ehCanal()) ? item() : NULL;
  const char *u = ci ? logotitulo_url(ci, maxW) : NULL;
  GLuint t = u ? tex_obter_larg_qualquer(u, maxW) : 0;
  float asp = t ? tex_aspecto(u) : 0.0f;
  if (t && asp > 0.01f) {
    float lw = fminf(maxW, maxH * asp);
    logotitulo_desenhar(ci, "", TXT_G30B, dv ? x + (w - lw) * 0.5f : x, y, maxW, maxH, 0.0f, a);
  } else if (ci && ci->titulo[0]) {
    TxtLinha l = txt_linha_corta(TXT_G30B, ci->titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, w - 24.0f);
    txt_desenhar_alpha(l, dv ? x + (w - (float)l.w) * 0.5f : x, y + (maxH - (float)l.h) * 0.5f, a);
  }
}
// AS LINHAS DE DETALHE do cartao expandido: so o que o app SABE neste instante.
// Nome da fonte, addon e tamanho vem da propria fonte; "Rede" e a medida real do
// host dela (streamfit), que so existe onde a rede e conhecida (Android) e ja
// houve diagnostico ou reproducao recente. Velocidade de download, latencia e
// bitrate AO VIVO nao existem enquanto a fonte abre (o pipeline so informa
// ativo/pronto, ver o trilho abaixo): nao entram, em vez de um numero inventado.
// NUNCA a URL: ela pode carregar a chave do debrid.
// F11-19 (P6c-D): a GRADE 2x2 do expandido: Provedor / Tamanho / Rede /
// Decorrido. Vazio vira "—", nunca um numero inventado.
typedef struct { char rot[40]; char val[220]; } AbrCelula;
#define ABR_CELULAS 4
#define ABR_CEL_PASSO 68.0f
static int abrFitIdx = -2;
static char abrFit1[160], abrFit2[160];
static void gradeAbrindo(const Stream *st, AbrCelula *C) {
  unsigned sec = abrindoDesde ? (unsigned)((abrindoAgora - abrindoDesde) / 1000u) : 0u;
  memset(C, 0, ABR_CELULAS * sizeof *C);
  snprintf(C[0].rot, sizeof C[0].rot, "Provedor");
  snprintf(C[1].rot, sizeof C[1].rot, "Tamanho");
  snprintf(C[2].rot, sizeof C[2].rot, "Rede");
  snprintf(C[3].rot, sizeof C[3].rot, "Decorrido");
  if (st) {
    snprintf(C[0].val, sizeof C[0].val, "%s", st->provedor[0] ? st->provedor : st->rotulo);
    if (st->tamanhoMB > 0) {
      if (st->tamanhoMB >= 1024) snprintf(C[1].val, sizeof C[1].val, "%.1f GB", st->tamanhoMB / 1024.0);
      else snprintf(C[1].val, sizeof C[1].val, "%ld MB", st->tamanhoMB);
      plrui_decimal(C[1].val);
    }
    if (abrFitIdx != stream_atual()) {   // a medida e relida so quando a fonte muda
      abrFitIdx = stream_atual();
      stream_fit_abrindo(st, abrFit1, sizeof abrFit1, abrFit2, sizeof abrFit2);
    }
    snprintf(C[2].val, sizeof C[2].val, "%s", abrFit1);
    if (st->temSemeadores) {
      size_t k = strlen(C[2].val);
      snprintf(C[2].val + k, sizeof C[2].val - k, "%s%d seeds", k ? " \xc2\xb7 " : "", st->semeadores);
    }
  }
  snprintf(C[3].val, sizeof C[3].val, i18n("Abrindo há %u s"), sec);
  for (int i = 0; i < ABR_CELULAS; i++)
    if (!C[i].val[0]) snprintf(C[i].val, sizeof C[i].val, "\xe2\x80\x94");
}
// A PILHA DO CARTAO (F11-19), do topo: 36 de recuo, a logo de 44, o episodio
// (50), o estado (centro a 32), as etiquetas de 31, o filete, a grade, o trilho e
// o botao. As etiquetas reservam lugar no compacto: trocar de fonte nao muda a altura.
#define ABR_CTA_H 60.0f
#define ABR_EP_H 50.0f
#define ABR_CHIP_H 31.0f
#define ABR_COMPACTO_H 282.0f
// Do topo do cartao ao filete de cima da grade.
static float abrindoFilete(const Stream *st) {
  char et[5][STREAM_ETIQUETA];
  return 36.0f + CAR_LOGO_H + (linhaEp[0] ? ABR_EP_H : 0.0f) + 69.0f +
         (st && stream_etiquetas(st, et, 5) > 0 ? 51.0f : 0.0f);
}
static float alturaExpandido(void) {
  return abrindoFilete(stream_item(stream_atual())) + 181.0f + ABR_CTA_H + 36.0f;
}
// A linha da explicacao (inicio.h), embaixo do cartao: texto a esquerda e a
// dica "OK Ajustes" na ponta. So existe com motivo, e a altura acompanha.
#define ABR_MOTIVO_H 40.0f
static float alturaCarregando(void) {
  return (abrindoExp ? alturaExpandido() : ABR_COMPACTO_H) + (motivoInicio[0] ? ABR_MOTIVO_H : 0.0f);
}
// A mola que cruza o compacto e o expandido (chamada por quadro, fora do corpo).
static void abrindoAtualizar(Uint32 agora) {
  float dt = abrindoUlt ? (float)(agora - abrindoUlt) / 1000.0f : 1.0f / 60.0f;
  abrindoUlt = agora; abrindoAgora = agora;
  if (dt > 0.1f) dt = 0.1f;
  if (playerAnimReduzida()) abrindoT = passoFadeReduzido(abrindoT, abrindoExp ? 1.0f : 0.0f, dt);
  else abrindoT = anim_mola(abrindoT, abrindoExp ? 1.0f : 0.0f, dt, NV_MOLA_TELA);
}
static void abrindoPonteiroFontes(int a, int b) {
  (void)a; (void)b;
  if (aberto && !saindo && player_carregando() && !ehCanal() && !stream_folha_aberta())
    pedFontes = 1;
}
static void motivoDesenhar(GfxRect r, float a) {
  float x = r.x + 18.0f, w = r.w - 36.0f, yc = r.y + r.h - 22.0f - ABR_MOTIVO_H * 0.5f + 6.0f;
  const char *k[2], *rt[2];
  int nk = 0;
  float dw = 0.0f;
  TxtLinha l;
  if (!motivoInicio[0] && !(stream_n() > 0 && addons_busca_parcial())) return;
  if (motivoInicio[0]) {
    k[nk] = "OK"; rt[nk] = "Ajustes"; nk++;
    dw = 150.0f;
  }
  if (stream_n() > 0 && addons_busca_parcial()) {
    k[nk] = "OK"; rt[nk] = "Fontes"; nk++;
    dw = fmaxf(dw, 150.0f);
  }
  gfx_cor((GfxRect){ x, yc - ABR_MOTIVO_H * 0.5f, w, 1.0f }, 0.0f, 1, 1, 1, 0.07f * a);
  if (motivoInicio[0]) {
    l = txt_linha_corta(TXT_G19M, motivoInicio, 255, 196, 90, 235, w - dw - 24.0f);
    txt_desenhar_alpha(l, x + 6.0f, yc + 4.0f - (float)l.h * 0.5f, a);
  }
  plrui_dicas_video(k, rt, nk, x + w - 6.0f, yc + 4.0f, 1, a * 0.85f);
}
static void corpoCarregando(GfxRect r, float a, void *u) {
  float x = r.x + 36.0f, w = r.w - 72.0f, y = r.y + 36.0f;
  Uint32 agora = SDL_GetTicks();
  const Stream *st = stream_item(stream_atual());
  float t = abrindoT, ac = a * (1.0f - t), ae = a * t, yc;
  AbrCelula C[ABR_CELULAS];
  char fd[48];
  (void)u;
  fd[0] = 0;
  // "Fonte 1 de 5": aparece desde a primeira tentativa (P6c-D).
  if (tentativaN >= 1 && tentativaM >= tentativaN)
    snprintf(fd, sizeof fd, i18n("Fonte %d de %d"), tentativaN, tentativaM);
  arteCarregando(x, y, w, a, 0);
  y += CAR_LOGO_H;
  if (linhaEp[0] && ae > 0.01f) {
    TxtLinha l = txt_linha_corta(TXT_PAPEL_BODY, linhaEp, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, w);
    txt_desenhar_alpha(l, x, y + 32.0f - (float)l.h * 0.5f, ae * plrui_apoio(GFX_TOK_A(NV_C_GLASS_FG_88)));
  }
  if (linhaEp[0]) y += ABR_EP_H * t;
  // O ESSENCIAL, nos dois estados: o ponto que respira e o estado.
  // P6c-D: o ponto que respira e VERDE ($ok), nunca o acento magenta.
  yc = y + 32.0f;
  plrui_respira_cor(x + 6.0f, yc, 12.0f, agora, a, NV_C_PRESSURE_OK);
  { TxtLinha l = txt_linha(TXT_PAPEL_TITLE, "Abrindo fonte", GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    txt_desenhar_alpha(l, x + 24.0f, yc - (float)l.h * 0.5f, a); }
  if (dvtela_visivel() && dvtela_variante() == DVT_VAR_DETALHADA) {
    dvtela_abertura_marca(1, x + w - 260.0f, r.y + 62.0f, a);
  }
  // A dica de tecla na ponta direita da linha do estado: no compacto leva aos
  // detalhes. No expandido "Fonte N de M" ocupa a ponta da linha.
  if (ac > 0.01f) { const char *k[1] = { "Baixo" }, *rt[1] = { "Detalhes" };
    plrui_dicas_video(k, rt, 1, x + w - 6.0f, yc, 1, ac * 0.85f); }
  { char et[5][STREAM_ETIQUETA];
    int net = st ? stream_etiquetas(st, et, 5) : 0;
    float cx = x, cy = y + anim_mistura(59.0f, 69.0f, t);
    TxtLinha lf = { 0 };
    if (fd[0]) {
      lf = txt_linha(TXT_PAPEL_BODY, fd, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
      txt_desenhar_alpha(lf, x + w - (float)lf.w, yc - (float)lf.h * 0.5f, ae * plrui_apoio(GFX_TOK_A(NV_C_GLASS_FG_66)));
      txt_desenhar_alpha(lf, x + w - (float)lf.w, cy + (ABR_CHIP_H - (float)lf.h) * 0.5f, ac * plrui_apoio(GFX_TOK_A(NV_C_GLASS_FG_66)));
    }
    for (int i = 0; i < net; i++) {
      TxtLinha l = txt_linha(TXT_PAPEL_CAPTION_STRONG, et[i], GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
      GfxRect c = { cx, cy, (float)l.w + 24.0f, ABR_CHIP_H };
      if (c.x + c.w > x + w - (float)lf.w * (1.0f - t) - 12.0f * (1.0f - t)) break;
      gfx_cor(c, 0.5f, GFX_TOK_RGB(NV_C_GLASS_CHIP), GFX_TOK_A(NV_C_GLASS_CHIP) * a);
      gfx_anel(c, 0.5f, 1.0f, GFX_TOK_RGB(NV_C_GLASS_DIVIDER), GFX_TOK_A(NV_C_GLASS_DIVIDER) * a);
      txt_desenhar_alpha(l, c.x + 12.0f, c.y + (c.h - (float)l.h) * 0.5f, a * plrui_apoio(GFX_TOK_A(NV_C_GLASS_FG_88)));
      cx += c.w + 10.0f;
    } }

  // EXPANDIDO: a grade com valor real e o trilho.
  if (ae > 0.01f) {
    float yy = r.y + abrindoFilete(st), cw = (w + 24.0f) * 0.5f;
    gfx_cor((GfxRect){ x, yy, w, 1.0f }, 0.0f, GFX_TOK_RGB(NV_C_GLASS_DIVIDER), GFX_TOK_A(NV_C_GLASS_DIVIDER) * ae);
    gradeAbrindo(st, C);
    for (int i = 0; i < ABR_CELULAS; i++) {
      float cx = x + (float)(i % 2) * cw, cy = yy + (float)(i / 2) * ABR_CEL_PASSO;
      TxtLinha rl = txt_linha(TXT_PAPEL_CAPTION, i18n(C[i].rot), GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
      TxtLinha vl = txt_linha_corta(TXT_PAPEL_BODY_L_STRONG, C[i].val, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, cw - 24.0f);
      txt_desenhar_alpha(rl, cx, cy + 31.0f - (float)rl.h * 0.5f, ae * plrui_apoio(GFX_TOK_A(NV_C_GLASS_FG_66)));
      txt_desenhar_alpha(vl, cx, cy + 56.0f - (float)vl.h * 0.5f, ae);
    }
    yy += 157.0f;
    // O TRILHO E INDETERMINADO, DE PROPOSITO. O pipeline nao da porcentagem
    // de abertura: video.h so diz ativo/pronto (loadCompleted), e o buffer_fim
    // antes do pronto e contra uma duracao que ainda nao existe. Uma barra que
    // "enche" com o tempo ou com as duas etapas mentiria sobre quanto falta.
    // Entao um segmento atravessa o trilho da esquerda para a direita e recomeca;
    // com Animacoes reduzidas o trilho fica inteiro num branco apagado, parado.
    { GfxRect tr = { x, yy, w, 4.0f };
      gfx_cor(tr, 0.5f, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), 0.24f * ae);
      if (ajustes_animacoes_reduzidas()) gfx_cor(tr, 0.5f, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), 0.45f * ae);
      else {
        float tt = (float)(agora % 1600u) / 1600.0f, seg = 190.0f / 608.0f;
        float x0 = x + (w * (1.0f + seg)) * tt - w * seg, x1 = x0 + w * seg;
        if (x0 < x) x0 = x;
        if (x1 > x + w) x1 = x + w;
        if (x1 - x0 > 1.0f) gfx_cor((GfxRect){ x0, yy, x1 - x0, 4.0f }, 0.5f, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), ae);
      } }
  }
  // F11-19 (P6c-D): CTA TpX3G 60 px "Abrir Fontes" focado inicialmente.
  { float btnY = r.y + r.h - 36.0f - (motivoInicio[0] ? ABR_MOTIVO_H : 0.0f) - 60.0f;
    GfxRect btn = { x, btnY, w, 60.0f };
    TxtLinha lb = txt_linha(TXT_PAPEL_BODY_L_STRONG, i18n("Abrir Fontes"), GFX_TOK_BYTES(NV_C_OSK_FOCUS_INK), 255);
    float grpW = 22.0f + 12.0f + (float)lb.w;
    float bx0 = btn.x + (btn.w - grpW) * 0.5f;
    gfx_sombra_sob((GfxRect){ btn.x - 12.0f, btn.y - 2.0f, btn.w + 24.0f, btn.h + 24.0f },
                   1.0f, 0.0f, 0.5f, GFX_TOK_RGB(NV_C_FLOW00_SHADOW), 0.40f * a, btn, 30.0f, a);
    gfx_cor(btn, 0.5f, GFX_TOK_RGB(NV_C_OSK_FOCUS_PAPER), a);
    gfx_icone((GfxRect){ bx0, btn.y + (btn.h - 22.0f) * 0.5f, 22.0f, 22.0f },
              "pl_layers", GFX_TOK_RGB(NV_C_OSK_FOCUS_INK), a);
    txt_desenhar_alpha(lb, bx0 + 22.0f + 12.0f, btn.y + (btn.h - (float)lb.h) * 0.5f, a);
    if (a > 0.9f && player_carregando() && !ehCanal() && !stream_folha_aberta())
      ponteiro_alvo(btn.x, btn.y, btn.w, btn.h, NULL, abrindoPonteiroFontes, 0, 0); }
  motivoDesenhar(r, a);
}

// Mestre Pergunta W1WJJ (F11-24 P6a e F11-25 P8): 840 px, cabecalho + relogio/avatar,
// corpo <= 3 linhas e 2-3 botoes TpX3G 60 px de largura uniforme (com icones em Vidro e Solido).
#define PERGUNTA_W1WJJ_PAD       48.0f
#define PERGUNTA_W1WJJ_GAP       24.0f
#define PERGUNTA_W1WJJ_HEADER_H  40.0f
#define PERGUNTA_W1WJJ_BODY_LEAD 29.0f
#define PERGUNTA_W1WJJ_BUTTON_GAP 12.0f
#define PERGUNTA_W1WJJ_ACTION_H  72.0f
#define PERGUNTA_W1WJJ_ACTION_PAD 12.0f
#define PERGUNTA_W1WJJ_BUTTON_H  60.0f

static void perguntaCabecalhoW1WJJ(GfxRect r, const char *titulo, float a, float *outY) {
  char hStr[16] = "";
  float x = r.x + PERGUNTA_W1WJJ_PAD, y = r.y + PERGUNTA_W1WJJ_PAD;
  float yc = y + PERGUNTA_W1WJJ_HEADER_H * 0.5f, rowH = PERGUNTA_W1WJJ_HEADER_H;
  plrilha_hora_atual(hStr, sizeof hStr);
  float maxTitW = fmaxf(200.0f, rel_desenhar(r.x + r.w - PERGUNTA_W1WJJ_PAD, yc, hStr, a) - 20.0f - x);
  TxtLinha lTit = txt_linha_corta(TXT_PAPEL_TITLE, i18n(titulo), GFX_TOK_BYTES(NV_C_GLASS_FG), 255, maxTitW);
  txt_desenhar_alpha(lTit, x, yc - (float)lTit.h * 0.5f, a);
  if (outY) *outY = y + rowH + PERGUNTA_W1WJJ_GAP;
}

static void perguntaBotaoW1WJJ(GfxRect b, const char *chave, const char *icone, float f, float a) {
  const char *rot = i18n(chave);
  float icW = icone ? 22.0f : 0.0f;
  float icGap = icone ? 10.0f : 0.0f;
  float cr = plrTokMistura(NV_C_GLASS_FG, NV_C_OSK_FOCUS_INK, f, 0), cg = plrTokMistura(NV_C_GLASS_FG, NV_C_OSK_FOCUS_INK, f, 1),
        cb = plrTokMistura(NV_C_GLASS_FG, NV_C_OSK_FOCUS_INK, f, 2);
  TxtLinha l0 = txt_linha_corta(TXT_PAPEL_BODY_L, rot, 255, 255, 255, 255, b.w - 32.0f - icW - icGap);
  TxtLinha l1 = f > 0.002f ? txt_linha_corta(TXT_PAPEL_BODY_L_STRONG, rot, 255, 255, 255, 255, b.w - 32.0f - icW - icGap) : l0;
  float bx0 = b.x + (b.w - icW - icGap - anim_mistura((float)l0.w, (float)l1.w, f)) * 0.5f;
  if (f < 0.998f)
    gfx_anel(b, 0.5f, (float)NV_BORDER_FLOW00_HAIRLINE, GFX_TOK_RGB(NV_C_GLASS_DIVIDER),
             GFX_TOK_A(NV_C_GLASS_DIVIDER) * a * (1.0f - f));
  if (f > 0.002f) {
    gfx_sombra_sob((GfxRect){ b.x - 10.0f, b.y - 2.0f, b.w + 20.0f, b.h + 20.0f },
                   1.0f, 0.0f, 0.5f, GFX_TOK_RGB(NV_C_FLOW00_SHADOW), 0.42f * a * f, b, b.h * 0.5f, a * f);
    gfx_cor(b, 0.5f, GFX_TOK_RGB(NV_C_OSK_FOCUS_PAPER), a * f);
  }
  if (icone)
    gfx_icone((GfxRect){ bx0, b.y + (b.h - icW) * 0.5f, icW, icW }, icone, cr, cg, cb, a);
  plrTextoMorfa(l0, l1, f, bx0 + icW + icGap, b.y + b.h * 0.5f, cr, cg, cb, a);
}

// O MODAL DO ERRO (P6a · W1WJJ 840 px, y383): trio canonico Proxima fonte / Fontes / Nuvio Sense.
static float erroLargura(void) {
  if (osdNovo() && !telefoneui_ativo()) return 760.0f;
  return telefoneui_largura(840, NV_VTELA_W, 96);
}

#ifdef NV_TOUCH_UI
static int avToquePode(int erro) {
  return telefoneui_ativo() && aberto && !mini && !saindo && ehCanal() &&
         erroFonte == erro && modalToquePode() && !stream_folha_aberta() &&
         !faixas_aberta() && !episodios_aberto() && !avZapSalto() &&
         (erro || anim * entrada > .99f);
}
static void avToqueAcao(int acao, int erro, int quadro) {
  int ids[AV_B_N], n, i;
  if (quadro != avToqueQuadro || erro != avToqueErro ||
      strcmp(avToqueCanal, player_id_canal()) || !avToquePode(erro)) return;
  if (erro) {
    if (acao != AV_B_RECARREGAR && acao != AV_B_FONTE && acao != AV_B_GUIA) return;
  } else {
    n = avBotoes(ids);
    for (i = 0; i < n && ids[i] != acao; i++) {}
    if (i == n) return;
    botaoAV = i;
  }
  avAtivar(acao);
  acordar();
}
static void avToquePreparar(int erro) {
  int elegivel = avToquePode(erro), mudou = avToqueErro != erro || strcmp(avToqueCanal, player_id_canal());
  if (mudou) aovivo_toque_reiniciar();
  if (!avToqueQuadro || mudou || avToqueElegivel != elegivel)
    avToqueQuadro = avToqueQuadro == 0x7fffffff ? 1 : avToqueQuadro + 1;
  avToqueErro = erro;
  avToqueElegivel = elegivel;
  snprintf(avToqueCanal, sizeof avToqueCanal, "%s", player_id_canal());
  aovivo_toque_definir(elegivel ? avToqueAcao : NULL, avToqueQuadro);
}
#endif
#ifdef NV_TOUCH_UI
static int erroToquePode(void) {
  return telefoneui_ativo() && aberto && !mini && !saindo && erroFonte && !ehCanal() &&
         modalToquePode() && !stream_folha_aberta() && !faixas_aberta() && !episodios_aberto();
}
static void erroToqueAcao(int i, int b) {
  (void)b;
  if (!erroToquePode() || i < 0 || i >= erroBotoesN()) return;
  erroBotao = i; erroEscolher(i);
}
#endif
static void erroPonteiroFocar(int i, int b) {
  (void)b;
  if (i >= 0 && i < erroBotoesN()) erroBotao = i;
}
static void erroPonteiroAcao(int i, int b) {
  (void)b;
  if (!aberto || mini || saindo || !erroFonte || ehCanal() ||
      stream_folha_aberta() || faixas_aberta() || episodios_aberto() ||
      addonguia_aberto() || i < 0 || i >= erroBotoesN())
    return;
  erroBotao = i;
  erroEscolher(i);
}
// F11-24: o corpo diz a CAUSA e a FONTE ("O servidor recusou o link (HTTP 404).
// Torrentio · 1080p WEB-DL · Fonte 2 de 5."). O titulo do cartao e sempre o mesmo.
static void erroCorpoSoma(char *dst, size_t cap, const char *t) {
  size_t n = strlen(dst), k;
  if (!t || !t[0] || n + 4 >= cap) return;
  snprintf(dst + n, cap - n, "%s%s", n ? " " : "", t);
  k = strlen(dst);
  if (k && k + 1 < cap && !strchr(".!?", dst[k - 1]) && k >= 3 && strcmp(dst + k - 3, "\xe2\x80\xa6") != 0) {
    dst[k] = '.'; dst[k + 1] = 0;
  }
}
static void erroFonteTexto(char *dst, size_t cap) {
  const Stream *st = stream_item(stream_atual());
  char q[64] = "", n[48] = "";
  dst[0] = 0;
  if (st) {
    snprintf(dst, cap, "%s", st->provedor);
    for (char *p = dst; *p; p++) if ((unsigned char)*p < 32) *p = ' ';
    stream_audioext_versao(st, q, sizeof q);
  }
  if (tentativaN >= 1 && tentativaM >= tentativaN) snprintf(n, sizeof n, i18n("Fonte %d de %d"), tentativaN, tentativaM);
  if (q[0]) { size_t k = strlen(dst); snprintf(dst + k, cap - k, "%s%s", k ? " \xc2\xb7 " : "", q); }
  if (n[0]) { size_t k = strlen(dst); snprintf(dst + k, cap - k, "%s%s", k ? " \xc2\xb7 " : "", n); }
}
static void erroCorpoExibido(char *dst, size_t cap) {
  char sonda[sizeof erroSondaTexto] = "", fonte[260];
  dst[0] = 0;
  pthread_mutex_lock(&erroSondaTrava);
  if (erroSondaTexto[0]) snprintf(sonda, sizeof sonda, "%s", erroSondaTexto);
  pthread_mutex_unlock(&erroSondaTrava);
  if (erroTitulo[0] && strcmp(erroTitulo, i18n("Não foi possível abrir a fonte.")) != 0)
    erroCorpoSoma(dst, cap, erroTitulo);
  if (erroDica[0] && !erroDicaGeral) erroCorpoSoma(dst, cap, erroDica);
  if (sonda[0]) erroCorpoSoma(dst, cap, sonda);
  erroFonteTexto(fonte, sizeof fonte);
  if (fonte[0]) erroCorpoSoma(dst, cap, fonte);
  if (!dst[0]) snprintf(dst, cap, "%s", i18n("Abra Fontes para escolher outra opção ou recarregar."));
}
// --- PERGUNTAS NO MEIO DA TELA, NA TV (Fluxo 11, P8 e P6a): titulo, relogio e perfil no alto, o
// que se sabe no meio e os botoes embaixo, separados por um fio.
#define PGT_W 760.0f
#define PGT_X 36.0f
static int pgtLigada(void) { return osdNovo() && !telefoneui_ativo(); }
static float pgtTopo(GfxRect r, const char *titulo, float a) {
  ftv_texto(TXT_ILHA_NOME, titulo, r.x + PGT_X, r.y + 54, r.w - 2 * PGT_X - 170, 0, 0, 1, a);
  if (juntosui_desenhar_relogio) juntosui_desenhar_relogio(r.x + r.w - PGT_X, r.y + 34, a);
  return r.y + 98;
}
// Erro de fonte: o que houve, o que da para fazer e qual fonte falhou.
static void erroQual(char *b, size_t n) {
  const Stream *s = stream_item(stream_atual()); char q[40] = "";
  b[0] = 0;
  if (!s) return;
  stream_qualidade_texto(s, q, sizeof q);
  snprintf(b, n, "%s%s%s", s->provedor, q[0] && s->provedor[0] ? "  \xc2\xb7  " : "", q);
  if (tentativaM > 1) { char f[40]; snprintf(f, sizeof f, i18n("Fonte %d de %d"), tentativaN, tentativaM); snprintf(b + strlen(b), n - strlen(b), "%s%s", b[0] ? "  \xc2\xb7  " : "", f); }
}
static void erroDicaTv(char *dst, size_t cap) {   // o que fazer, com o que a sonda achou
  char sonda[sizeof erroSondaTexto] = "";
  pthread_mutex_lock(&erroSondaTrava);
  if (erroSondaTexto[0]) snprintf(sonda, sizeof sonda, "%s", erroSondaTexto);
  pthread_mutex_unlock(&erroSondaTrava);
  snprintf(dst, cap, "%s%s%s", erroDica[0] ? erroDica : i18n("Abra Fontes para escolher outra opção ou recarregar."), sonda[0] ? " " : "", sonda);
}
static float erroTv(GfxRect r, float a) {   // a = 0 so mede
  const char *tit = erroTitulo[0] ? erroTitulo : "Não foi possível abrir a fonte"; char dica[640], q[200]; float x = r.x + PGT_X, w = PGT_W - 2 * PGT_X, y = r.y + 36; int n = erroBotoesN();
  erroDicaTv(dica, sizeof dica); erroQual(q, sizeof q);
  if (erroFarolAcao != FAROL_A_NENHUMA) { if (a > 0) ftv_texto(TXT_G20M, i18n(FT_SENSE_MARCA), x, y + 10, w - 170, 0, 0, .74f, a); y += 32; }
  y += fmaxf(40, txt_bloco_corta(TXT_ILHA_NOME, tit, 243, 242, 239, x, y, w - 180, 38, a, 3)) + 18;
  y += txt_bloco_corta(TXT_G22M, dica, 214, 213, 210, x, y, w, 31, a, 4);
  if (q[0]) { if (a > 0) ftv_texto(TXT_G20M, q, x, y + 24, w, 0, 0, .62f, a); y += 40; }
  y += 26;
  if (a > 0) {
    float nat[4], lar[4], bx = x;
    if (juntosui_desenhar_relogio) juntosui_desenhar_relogio(r.x + r.w - PGT_X, r.y + 34, a);
    for (int i = 0; i < n; i++) nat[i] = modal21_botao_largura(i18n(erroBotaoChave(i)), erroBotaoIcone(i));
    modal21_botoes_dividir(w, n, nat, lar);
    for (int i = 0; i < n; i++) { float bw = modal21_botao((GfxRect){ bx, y, lar[i], 60 }, i18n(erroBotaoChave(i)), erroBotaoIcone(i), erroBotao == i, MODAL21_BTN_NORMAL, a); if (a > .99f && erroFonte && !ehCanal() && !addonguia_aberto()) ponteiro_alvo(bx, y, bw, 60, erroPonteiroFocar, erroPonteiroAcao, i, 0); bx += bw + 12; }
  }
  return y + 60 + 36 - r.y;
}
static float alturaErro(void) {
  if (pgtLigada()) return erroTv((GfxRect){ 0 }, 0);
  TxtLinha t = txt_linha(TXT_PAPEL_TITLE, "Ag", 0, 0, 0, 255);
  float h = 2.0f * PERGUNTA_W1WJJ_PAD + fmaxf(PERGUNTA_W1WJJ_HEADER_H, (float)t.h);
  h += PERGUNTA_W1WJJ_GAP + (erroFarolAcao != FAROL_A_NENHUMA ? 26.0f : 0.0f);
  char dica[640];
  erroCorpoExibido(dica, sizeof dica);
  h += txt_bloco_corta(TXT_PAPEL_BODY, dica, 0, 0, 0, 0, 0,
                       erroLargura() - 2.0f * PERGUNTA_W1WJJ_PAD,
                       PERGUNTA_W1WJJ_BODY_LEAD, 0.0f, 3);
  return h + PERGUNTA_W1WJJ_GAP +
         (telefoneui_ativo() ? PERGUNTA_W1WJJ_ACTION_PAD + 76.0f
                             : PERGUNTA_W1WJJ_ACTION_H);
}
static void corpoErro(GfxRect r, float a, void *u) {
  if (pgtLigada()) { if (a > .005f) erroTv(r, a); return; }
  float x = r.x + PERGUNTA_W1WJJ_PAD,
        w = r.w - 2.0f * PERGUNTA_W1WJJ_PAD,
        y = r.y + PERGUNTA_W1WJJ_PAD;
  char dica[640];
  int n = erroBotoesN();
  (void)u;
  erroCorpoExibido(dica, sizeof dica);
  perguntaCabecalhoW1WJJ(r, "Não foi possível abrir a fonte", a, &y);
  if (erroFarolAcao != FAROL_A_NENHUMA) {
    gfx_cor((GfxRect){ x - 2.0f, y + 3.0f, 12.0f, 12.0f }, 0.5f, GFX_TOK_RGB(NV_C_SENSE_MAGENTA), 0.38f * a);
    gfx_cor((GfxRect){ x, y + 5.0f, 8.0f, 8.0f }, 0.5f, GFX_TOK_RGB(NV_C_SENSE_CYAN), 0.95f * a);
    txt_desenhar_alpha(txt_linha_corta(TXT_MINI, i18n(FT_SENSE_MARCA), GFX_TOK_BYTES(NV_C_SENSE_CYAN), 255, w - 20.0f),
                       x + 16.0f, y, a);
    y += 26.0f;
  }
  y += txt_bloco_corta(TXT_PAPEL_BODY, dica, GFX_TOK_BYTES(NV_C_GLASS_FG), x, y, w,
                       PERGUNTA_W1WJJ_BODY_LEAD,
                       a * plrui_apoio(GFX_TOK_A(NV_C_GLASS_FG_66)), 3);
  y += PERGUNTA_W1WJJ_GAP + PERGUNTA_W1WJJ_ACTION_PAD;
#ifdef NV_TOUCH_UI
  if (telefoneui_ativo()) {
    int pont = a > .99f && erroToquePode();
    float bw = (w - 12.0f * (float)(n - 1)) / (float)n;
    if (pont) {
      ponteiro_camada();
      ponteiro_alvo(0, 0, NV_VTELA_W, NV_VTELA_H, NULL, NULL, 0, 0);
    }
    for (int i = 0; i < n; i++) {
      GfxRect b = {x + (float)i * (bw + 12.0f), y, bw, 76};
      perguntaBotaoW1WJJ(b, erroBotaoChave(i), erroBotaoIcone(i), foco_vivo(&erroBotao, i, erroBotao == i), a);
      if (pont) ponteiro_alvo(b.x, b.y, b.w, b.h, NULL, erroToqueAcao, i, 0);
    }
    return;
  }
#endif
  { float gap = PERGUNTA_W1WJJ_BUTTON_GAP;
    float bw = (w - gap * (float)(n - 1)) / (float)n;
    for (int i = 0; i < n; i++) {
      GfxRect b = { x + (float)i * (bw + gap), y, bw, PERGUNTA_W1WJJ_BUTTON_H };
      perguntaBotaoW1WJJ(b, erroBotaoChave(i), erroBotaoIcone(i), foco_vivo(&erroBotao, i, erroBotao == i), a);
      if (a > 0.99f && erroFonte && !ehCanal() && !addonguia_aberto())
        ponteiro_alvo(b.x, b.y, b.w, b.h, erroPonteiroFocar, erroPonteiroAcao, i, 0);
    } }
}

static void retomarPonteiroFocar(int i, int b) { (void)b; if (i == 0 || i == 1) retomarBotao = i; }
static void retomarPonteiroAcao(int i, int b) {
  (void)b;
  if (!aberto || mini || saindo || !retomarDialogo || ehCanal()) return;
  retomarBotao = i ? 1 : 0;
  player_retomar_pergunta_responder(retomarBotao == 0);
}
static void retomarTextoCorpo(char *dst, size_t cap) {
  char pStr[24], dStr[24];
  plrui_tempo(pStr, sizeof pStr, (float)retomarPergPos);
  plrui_tempo(dStr, sizeof dStr, (float)retomarPergDur);
  if (linhaEp[0] && retomarPergDur > 1.0)
    snprintf(dst, cap, i18n("%s. Você parou em %s de %s."), linhaEp, pStr, dStr);
  else if (retomarPergDur > 1.0)
    snprintf(dst, cap, i18n("Você parou em %s de %s."), pStr, dStr);
  else
    snprintf(dst, cap, i18n("Você parou em %s."), pStr);
}
static float alturaRetomar(void) {
  if (pgtLigada()) return 98 + 132 + 20 + 60 + 36;
  TxtLinha t = txt_linha(TXT_PAPEL_TITLE, "Ag", 0, 0, 0, 255);
  char msg[260];
  float w = telefoneui_largura(840, NV_VTELA_W, 96);
  retomarTextoCorpo(msg, sizeof msg);
  float h = 2.0f * PERGUNTA_W1WJJ_PAD +
            fmaxf(PERGUNTA_W1WJJ_HEADER_H, (float)t.h);
  h += PERGUNTA_W1WJJ_GAP;
  h += txt_bloco_corta(TXT_PAPEL_BODY, msg, 0, 0, 0, 0, 0,
                       w - 2.0f * PERGUNTA_W1WJJ_PAD,
                       PERGUNTA_W1WJJ_BODY_LEAD, 0.0f, 3);
  return h + PERGUNTA_W1WJJ_GAP + PERGUNTA_W1WJJ_ACTION_H;
}
static void corpoRetomarTv(GfxRect r, float a) {
  const CatItem *ci = item(); char t[32], b[200], f[64]; float y = pgtTopo(r, i18n("Retomar de onde parou"), a), x = r.x + PGT_X, dur = 0, w; double dm = 0; GfxRect p = { x, y, 192, 108 };
  const char *still = "", *nome = ci ? ci->titulo : "";
  if (player_duracao_midia(&dm)) dur = (float)dm;
  if (ci && epE > 0) for (int i = 0, n = cat_n_episodios(player_indice()); i < n; i++) { const CatEp *e = cat_episodio(player_indice(), i); if (e && e->temporada == epT && e->episodio == epE) { still = e->thumb; if (e->nome[0]) nome = e->nome; break; } }
  ftv_foto(p, 16, still[0] ? still : ci ? ci->backdrop : "", a);
  if (dur > 60) { float k = anim_clamp((float)retomarPergPos / dur, 0, 1); gfx_cor((GfxRect){ p.x + 10, p.y + 94, 172, 4 }, .5f, 1, 1, 1, .30f * a); gfx_cor((GfxRect){ p.x + 10, p.y + 94, fmaxf(4, 172 * k), 4 }, .5f, 1, 1, 1, a); }
  ftv_texto(TXT_V2_LN_B, nome, x + 212, y + 22, r.w - 2 * PGT_X - 212, 0, 0, 1, a);
  if (epE > 0) snprintf(b, sizeof b, i18n("T%d E%d"), epT, epE); else b[0] = 0;
  if (ci && nome != ci->titulo) snprintf(b + strlen(b), sizeof b - strlen(b), "%s%s", b[0] ? "  \xc2\xb7  " : "", ci->titulo);
  else if (!b[0] && ci) snprintf(b, sizeof b, "%s", ci->meta);
  ftv_texto(TXT_G22M, b, x + 212, y + 56, r.w - 2 * PGT_X - 212, 0, 0, .74f, a);
  plrui_tempo(t, sizeof t, (float)retomarPergPos); f[0] = 0;
  if (dur > retomarPergPos + 30) snprintf(f, sizeof f, i18n("Faltam %d min"), (int)((dur - retomarPergPos + 30) / 60));
  snprintf(b, sizeof b, "%s%s%s", t, f[0] ? "  \xc2\xb7  " : "", f); ftv_texto(TXT_G20M, b, x + 212, y + 88, r.w - 2 * PGT_X - 212, 0, 0, .66f, a);
  y += 132; gfx_cor((GfxRect){ x, y, r.w - 2 * PGT_X, 1 }, 0, 1, 1, 1, .08f * a); y += 20;
  w = (r.w - 2 * PGT_X - 12) * .5f;
  for (int i = 0; i < 2; i++) { GfxRect bt = { x + i * (w + 12), y, w, 60 }; modal21_botao(bt, i18n(i ? "Assistir do começo" : "Retomar"), i ? "pl_rotate-ccw" : "pl_play-f", retomarBotao == i, MODAL21_BTN_NORMAL, a); if (retomarDialogo && a > .98f) ponteiro_alvo(bt.x, bt.y, bt.w, bt.h, retomarPonteiroFocar, retomarPonteiroAcao, i, 0); }
}
static void corpoRetomar(GfxRect r, float a, void *u) {
  if (pgtLigada()) { corpoRetomarTv(r, a); return; }
  float x = r.x + PERGUNTA_W1WJJ_PAD,
        w = r.w - 2.0f * PERGUNTA_W1WJJ_PAD,
        y = r.y + PERGUNTA_W1WJJ_PAD;
  char msg[260];
  static const char *const ROT[2] = { "Retomar", "Do início" };
  float gap = PERGUNTA_W1WJJ_BUTTON_GAP, bw = (w - gap) * 0.5f;
  (void)u;
  retomarTextoCorpo(msg, sizeof msg);
  perguntaCabecalhoW1WJJ(r, "Retomar de onde parou?", a, &y);
  y += txt_bloco_corta(TXT_PAPEL_BODY, msg, GFX_TOK_BYTES(NV_C_GLASS_FG), x, y, w,
                       PERGUNTA_W1WJJ_BODY_LEAD,
                       a * plrui_apoio(GFX_TOK_A(NV_C_GLASS_FG_66)), 3);
  y += PERGUNTA_W1WJJ_GAP + PERGUNTA_W1WJJ_ACTION_PAD;
  for (int i = 0; i < 2; i++) {
    GfxRect b = { x + (float)i * (bw + gap), y, bw, PERGUNTA_W1WJJ_BUTTON_H };
    perguntaBotaoW1WJJ(b, ROT[i], NULL, foco_vivo(&retomarBotao, i, retomarBotao == i), a);
    if (a > 0.99f && retomarDialogo && !ehCanal())
      ponteiro_alvo(b.x, b.y, b.w, b.h, retomarPonteiroFocar, retomarPonteiroAcao, i, 0);
  }
}

static void contribTextoCorpo(char *dst, size_t cap) {
  char aStr[24], bStr[24];
  plrui_tempo(aStr, sizeof aStr, contribPend.iniMs / 1000.0f);
  plrui_tempo(bStr, sizeof bStr, contribPend.fimMs / 1000.0f);
  if (contribModo == CONTRIB_MODO_VOTO) {
    snprintf(dst, cap, i18n("Se este marcador estiver errado, o Nuvio registra um voto negativo no AniSkip para o trecho de %s a %s deste episódio. Nenhum tempo novo é enviado."), aStr, bStr);
    return;
  }
  snprintf(dst, cap, i18n("Enviar o trecho de %s a %s para melhorar os marcadores de outros espectadores? Os tempos e o episódio podem ir ao TheIntroDB e, em anime, ao AniSkip."), aStr, bStr);
}
static float alturaContrib(void) {
  TxtLinha t = txt_linha(TXT_PAPEL_TITLE, "Ag", 0, 0, 0, 255);
  char msg[360];
  float w = telefoneui_largura(840, NV_VTELA_W, 96);
  contribTextoCorpo(msg, sizeof msg);
  float h = 2.0f * PERGUNTA_W1WJJ_PAD +
            fmaxf(PERGUNTA_W1WJJ_HEADER_H, (float)t.h);
  h += PERGUNTA_W1WJJ_GAP;
  h += txt_bloco_corta(TXT_PAPEL_BODY, msg, 0, 0, 0, 0, 0,
                       w - 2.0f * PERGUNTA_W1WJJ_PAD,
                       PERGUNTA_W1WJJ_BODY_LEAD, 0.0f, 3);
  return h + PERGUNTA_W1WJJ_GAP + PERGUNTA_W1WJJ_ACTION_H;
}
static void contribPonteiroFocar(int i, int b) { (void)b; if (i == 0 || i == 1) contribBotao = i; }
static void contribPonteiroAcao(int i, int b) {
  (void)b;
  if (!contribDialogo) return;
  contribBotao = i ? 1 : 0;
  contribResponder(contribBotao == 0);
}
static void corpoContrib(GfxRect r, float a, void *u) {
  float x = r.x + PERGUNTA_W1WJJ_PAD,
        w = r.w - 2.0f * PERGUNTA_W1WJJ_PAD,
        y = r.y + PERGUNTA_W1WJJ_PAD;
  char msg[360];
  const char *rot0 = contribModo == CONTRIB_MODO_VOTO ? "Confirmar" : "Enviar";
  float gap = PERGUNTA_W1WJJ_BUTTON_GAP, bw = (w - gap) * 0.5f;
  (void)u;
  contribTextoCorpo(msg, sizeof msg);
  perguntaCabecalhoW1WJJ(r, contribModo == CONTRIB_MODO_VOTO ? "Marcador errado" : "Enviar este marcador?", a, &y);
  y += txt_bloco_corta(TXT_PAPEL_BODY, msg, GFX_TOK_BYTES(NV_C_GLASS_FG), x, y, w,
                       PERGUNTA_W1WJJ_BODY_LEAD,
                       a * plrui_apoio(GFX_TOK_A(NV_C_GLASS_FG_66)), 3);
  y += PERGUNTA_W1WJJ_GAP + PERGUNTA_W1WJJ_ACTION_PAD;
  for (int i = 0; i < 2; i++) {
    GfxRect b = { x + (float)i * (bw + gap), y, bw, PERGUNTA_W1WJJ_BUTTON_H };
    perguntaBotaoW1WJJ(b, i ? "Agora não" : rot0, NULL, foco_vivo(&contribBotao, i, contribBotao == i), a);
    if (a > 0.99f && contribDialogo && !ehCanal())
      ponteiro_alvo(b.x, b.y, b.w, b.h, contribPonteiroFocar, contribPonteiroAcao, i, 0);
  }
}

static void corpoDurFonte(GfxRect r, float a, void *u) {
  float x = r.x + 28, y = r.y + 12;
  float w = plrui_botao_video(x, y, durFonteManter ? "Manter esta fonte (OK)" : "Tentar próxima fonte (OK)",
                        durFonteManter ? "aj_check" : "pl_layers", 1, a);
  (void)u;
  if (durFonteManter && durFonteSkipEm) {
    // A contagem do pulo, ao lado do botao.
    char t[64];
    int falta = (int)(durFonteSkipEm - SDL_GetTicks());
    snprintf(t, sizeof t, i18n("Outra fonte em %d s"), falta > 0 ? (falta + 999) / 1000 : 0);
    // O prazo da troca automatica fica sobre a ilha de video. No vidro da TV
    // ele usa a tinta de leitura, com o mesmo alfa de entrada e saida.
    static const int cores[][3] = { { 158, 157, 155 }, { GFX_TOK_BYTES(NV_C_GLASS_FG) } };
    const int *cor = cores[layout_tv_ativo() && ajustes_vidro()];
    txt_bloco_corta(TXT_ILHA_TEXTO, t, cor[0], cor[1], cor[2], x + w + 20, y + 16, r.w - (x - r.x) - w - 48, 30.0f, a, 1);
  }
  if (a > .9f && durFonteAcaoAte && durFonteAcaoAte == toastAte)
    ponteiro_alvo(x, y, w, 60, NULL, durFonteTentar, 0, 0);
}
static void durDivResponderCb(int manter, int b) {
  (void)b;
  player_duracao_divergente_responder(manter);
}
static void corpoDurDiv(GfxRect r, float a, void *u) {
  char rs[32] = "", es[32] = "", msg[256];
  double pctAbs = durDivPct < 0 ? -durDivPct : durDivPct;
  float x = r.x + 28.0f, y = r.y + 16.0f, bw = (r.w - 72.0f) * 0.5f;
  int (*fnFmt)(double, char *, size_t) = streamfitdur_formatar_min;
  (void)u;
  if (fnFmt) {
    fnFmt(durDivReal, rs, sizeof rs);
    fnFmt(durDivEsp, es, sizeof es);
  } else {
    snprintf(rs, sizeof rs, "%d min", (int)(durDivReal / 60.0));
    snprintf(es, sizeof es, "%d min", (int)(durDivEsp / 60.0));
  }
  snprintf(msg, sizeof msg,
           i18n("Este vídeo tem %s (%.0f%% diferente dos %s do catálogo). Deseja continuar ou tentar outra fonte?"),
           rs, pctAbs, es);
  {
    txt_bloco(TXT_ILHA_SUB, msg, 243, 242, 239, x, y, r.w - 56.0f, 26.0f, a, 3);
  }
  y = r.y + r.h - 76.0f;
  {
    float w0 = plrui_botao_video(x, y, i18n("Continuar reproduzindo"), "aj_check", foco_vivo(&durDivBotao, 0, durDivBotao == 0), a);
    float x1 = x + (w0 > bw ? w0 + 16.0f : bw + 16.0f);
    float w1 = plrui_botao_video(x1, y, i18n("Tentar outra fonte"), "pl_layers", foco_vivo(&durDivBotao, 1, durDivBotao == 1), a);
    if (a > .9f) {
      ponteiro_alvo(x, y, w0, 60, NULL, durDivResponderCb, 1, 0);
      ponteiro_alvo(x1, y, w1, 60, NULL, durDivResponderCb, 0, 0);
    }
  }
}

static void outroCortePonteiroFocar(int i, int b) { (void)b; outroCorteBotao = i ? 1 : 0; }
static void outroCortePonteiroAcao(int i, int b) {
  (void)b;
  outroCorteBotao = i ? 1 : 0;
  outroCorteResponder(i ? PLR_OUTRO_CORTE_MANUAL : PLR_OUTRO_CORTE_AUTOMATICO);
}
static const char *outroCorteTexto(void) {
  return i18n("A fonte falhou e só restam fontes de outro corte: cenas e duração podem mudar. Quando isso acontecer, trocar no automático ou deixar você escolher?");
}
// Texto (3 linhas, 4 com a interface maior) e a fileira de botoes.
static float alturaOutroCorte(float w) {
  float h = txt_bloco(TXT_ILHA_SUB, outroCorteTexto(), 0, 0, 0, 0, 0, w - 56.0f, 26.0f, 0.0f, 5);
  return fmaxf(216.0f, 16.0f + h + 20.0f + 76.0f);
}
static void corpoOutroCorte(GfxRect r, float a, void *u) {
  float x = r.x + 28.0f, y = r.y + r.h - 76.0f, w;
  (void)u;
  txt_bloco(TXT_ILHA_SUB, outroCorteTexto(), 243, 242, 239, x, r.y + 16.0f, r.w - 56.0f, 26.0f, a, 5);
  for (int i = 0; i < 2; i++) {
    w = plrui_botao_video(x, y, i18n(i ? "Manual" : "Automático"), i ? "pl_layers" : "aj_refresh-cw",
                          foco_vivo(&outroCorteBotao, i, outroCorteBotao == i), a);
    if (a > .9f && outroCorteDialogo)
      ponteiro_alvo(x, y, w, 60, outroCortePonteiroFocar, outroCortePonteiroAcao, i, 0);
    x += fmaxf(w, (r.w - 72.0f) * 0.5f) + 16.0f;
  }
}

static void desenharOsd(Uint32 agora, float a, float ac, const CatItem *c);
// O QUE FICA FORA DO FURO. Video em tela cheia com barras (Original, 2.39:1,
// 4:3...): PRETO de verdade, (0,0,0,1). O Glass UI (5a058b6c) trocou o chapado
// por #0B0C0E para todo caso, e na TCL (Android TV) as barras viraram cinza.
// So o video RECUADO (A seguir / Mais como este) tem em volta a arte do titulo
// desfocada, escurecida, com sombra sob o cartaz.
void player_fundo_fora_do_furo(GfxRect furo, int recuado, const CatItem *c) {
  GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
  if (!(furo.w < NV_TELA_W - 0.5f || furo.h < NV_TELA_H - 0.5f)) return;
  if (!recuado) { gfx_cor(tela, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f); return; }
  { const char *arte = (c && c->backdrop[0]) ? artehero_url(c) : NULL;
    GLuint tb = arte ? tex_obter_larg(arte, 480) : 0;
    if (tb) tb = gfx_desfocado(tb, arte);   // a copia 96x54 desfocada (#133)
    gfx_cor(tela, 0.0f, 0.043f, 0.047f, 0.055f, 1.0f);
    if (tb) {
      gfx_tex_aspect_atual = tex_aspecto(arte);
      gfx_rect(tela, tb, GFX_CARD, 0, 0, 0, 0.0f, 0, 0, 0, 1.0f);
      gfx_tex_aspect_atual = 0.0f;
      gfx_cor(tela, 0.0f, 0, 0, 0, 0.58f);
    }
    gfx_rect((GfxRect){ furo.x - 40.0f, furo.y - 10.0f, furo.w + 80.0f, furo.h + 90.0f }, 0, GFX_SOMBRA,
             1.0f, 0, 0, 0.5f, 0, 0, 0, 0.5f); }
}

// A3: o logo e o Play do detalhe no ultimo quadro dele (player_morph_de).
static GfxRect morphLogo, morphPlay, morphTrilho;
static float morphPct, morphCor[3];
static Uint32 morphEm;
// O detalhe entrega nas unidades da camada dele; aqui fica em px da tela real.
static GfxRect morphReal(GfxRect r) {
  float e = gfx_escala();
  return (GfxRect){ r.x * e, r.y * e, r.w * e, r.h * e };
}
void player_morph_de(GfxRect logo, GfxRect play) {
  morphLogo = morphReal(logo); morphPlay = morphReal(play); morphEm = SDL_GetTicks();
  morphTrilho.w = 0.0f;
}
void player_morph_linha(GfxRect trilho, float pct, const float cor[3]) {
  morphTrilho = morphReal(trilho);
  morphPct = anim_clamp(pct, 0.0f, 1.0f);
  memcpy(morphCor, cor, sizeof morphCor);
}

// A LINHA QUE VIRA ANEL. Um arco cujo meio vai do centro do trilho a base do
// anel; curva = 0 e a reta, curva = 1 a volta fechada, com as pontas se encontrando no
// topo. `ate` = fracao desenhada a partir da ponta esquerda. 0 = sem shader.
static int linhaAnel(GfxRect t, GfxRect anel, float k, float curva, float ate, const float cor[3], float a) {
  enum { SEG = 72 };
  static GfxVeuVert v[2 * (SEG + 1)];
  const float giro = 2.0f * (float)M_PI * curva, volta = (float)M_PI * (anel.w - 3.0f);
  const float comp = t.w + (volta - t.w) * k, meia = (t.h + (3.0f - t.h) * k) * 0.5f, borda = meia + 1.0f;
  const float mx = t.x + t.w * 0.5f + (anel.x + anel.w * 0.5f - t.x - t.w * 0.5f) * k;
  const float my = t.y + t.h * 0.5f + (anel.y + anel.h - 1.5f - t.y - t.h * 0.5f) * k;
  const float rgb[3] = { cor[0] * 255.0f, cor[1] * 255.0f, cor[2] * 255.0f };
  int i, l;
  if (ate <= 0.0f || a <= 0.0f) return 1;
  for (i = 0; i <= SEG; i++) {
    float s = ate * (float)i / (float)SEG - 0.5f, ang = giro * s;
    float x = mx + comp * s, y = my;
    if (giro > 0.01f) {
      float raio = comp / giro;
      x = mx + raio * sinf(ang); y = my - raio * (1.0f - cosf(ang));
    }
    for (l = 0; l < 2; l++) {
      float d = l ? borda : -borda;
      v[2 * i + l] = (GfxVeuVert){ (x + sinf(ang) * d) / NV_TELA_W, (y + cosf(ang) * d) / NV_TELA_H,
                                   d, meia, 1.0f, 0.0f, 0.0f };
    }
  }
  return gfx_veu_malha((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, v, 2 * (SEG + 1), 2, rgb, 0.0f, a);
}

// A TELA CINEMA DA ABERTURA (#205, abrecine.h). Tudo multiplicado pelo veu,
// que so cai com o quadro real (o crossfade e o veu saindo por cima dele).
// CUSTO: na Arte (padrao), a textura do detalhe e uma rampa de meia tela, sem
// copia nem blur. A Arte borrada e a copia 96x54 de sempre (gfx_desfocado),
// uma passada; a nitida so enquanto recua (~1 s). O preto so com o furo aberto
// (sem furo o preto opaco de baixo ja esta la). Logo, anel e linha sao
// retangulos pequenos.
// Véu de base das pranchas da abertura: 540 px em três paradas (0 · 0,55 em 45% ·
// 0,85 na base); com o cartão Dolby Vision detalhado (F11-22) ele é mais leve
// (0 · 0,35 no meio · 0,60 na base), porque o cartão já traz o próprio véu.
static void veuBaseAbertura(int cartaoDv, float a) {
  if (cartaoDv) plrVeuBase(NV_TELA_W, NV_TELA_H, 540.0f, 0.0f, 0.5f, 0.35f * a, 0.60f * a);
  else plrVeuBase(NV_TELA_W, NV_TELA_H, 540.0f, 0.0f, 0.45f, 0.55f * a, 0.85f * a);
}

// F11-24/25: a pergunta da abertura escurece a tela toda e a base na mesma
// passada. Com a tela Cinema ainda por baixo, a base ja e dela.
static void veuPergunta(unsigned veuTok, float a) {
  float base = cine.veu > 0.5f && abrecine_cinema(&cine) ? 0.0f : a;
  plrVeuBase(NV_TELA_W, NV_TELA_H, 540.0f, GFX_TOK_A(veuTok) * a, 0.45f, 0.55f * base, 0.85f * base);
}

static void fundoAbertura(const CatItem *c, float v, float f, float entradaArte, int escurecer) {
  GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
  int nf = ajustes_abertura_fundo();
  const char *arte = nf ? cinemaArteObter(c) : NULL;
  GLuint ts = arte ? tex_obter_hero(arte) : 0;
  GLuint tb = nf == 2 && arte ? tex_obter_larg(arte, 480) : 0;
  if (tb) tb = gfx_desfocado(tb, arte);
  gfx_tex_aspect_atual = arte ? tex_aspecto(arte) : 0.0f;
  // ARTE (o padrao): o backdrop NITIDO e no brilho inteiro (GFX_ARTE; o
  // GFX_CARD sem foco escurece a 80%), e o véu da base das pranchas F11-17..22
  // para o logo e o anel lerem. Duas passadas, nenhuma copia, nenhum blur.
  if (nf == 1) {
    GfxRect alvo = tela;
    // A poster fallback stays in proportion, including on a portrait phone.
    if (gfx_tex_aspect_atual > 0.0f) {
      float ar = gfx_tex_aspect_atual, ra = (tela.w / tela.h) / ar;
      // Cobre a tela; a arte de outra proporcao (mais de 25% fora) entra inteira.
      int inteira = cinemaPoster || ra < 0.80f || ra > 1.25f;
      if ((ar < tela.w / tela.h) == inteira) { alvo.w = tela.h * ar; alvo.x = (tela.w - alvo.w) * 0.5f; }
      else { alvo.h = tela.w / ar; alvo.y = (tela.h - alvo.h) * 0.5f; }
    }
    gfx_tex_aspect_atual = 0.0f;
    if (ts) gfx_rect(alvo, ts, GFX_ARTE, 0, 0, 0, 0.0f, 0, 0, 0, v);
    if (ts && escurecer)
      gfx_cor(tela, 0.0f, GFX_TOK_RGB(NV_C_VEU_PERGUNTA_VIDRO), GFX_TOK_A(NV_C_VEU_PERGUNTA_VIDRO) * v * entradaArte);
    veuBaseAbertura(escurecer && dvtela_visivel(), v * entradaArte);
  } else {
  // ARTE BORRADA: recua para 45%, a arte vira luz de fundo (a copia 96x54 de
  // sempre, gfx_desfocado). Pelo GFX_SNAP com o nv_dither e o B-spline ligados
  // (uPar.x = 2) e o escurecimento na mesma passada (uFoco): sem o ruido, a
  // arte desfocada e escura saia em faixas de 8 bits no OLED (dono, 11/10).
  if (tb) gfx_rect(tela, tb, GFX_SNAP, 0.55f * f, 2.0f, 0.0f, 0.0f, 0, 0, 0, v);
  { float as = v * (tb ? 1.0f - f : 1.0f - 0.55f * f);
    if (ts && as > 0.01f) gfx_rect(tela, ts, GFX_CARD, 0, 0, 0, 0.0f, 0, 0, 0, as); }
  }
  gfx_tex_aspect_atual = 0.0f;

}

// M10/M10a reduzido: "crossfade direto de 120 ms, sem corte preto". So nesses
// quadros o app desenha a pagina por baixo do player (app.c).
int player_abertura_cruzando(void) {
  if (cruzaRetidoEm && player_visivel() && cruzaRetido() < 1.0f) return 1;
  return aberturaPagina && player_visivel() && playerAnimReduzida() && player_carregando() &&
         !retomandoFundo() && !ehCanal() && !erroFonte && !saindo;
}
// O preto por baixo da arte so entra no crossfade quando ela nao cobre a tela.
static float pretoDoCruzamento(const CatItem *c) {
  if (abrecine_cinema(&cine) && ajustes_abertura_fundo() == 1) {
    const char *arte = cinemaArteObter(c);
    float ar = arte && tex_obter_hero(arte) ? tex_aspecto(arte) : 0.0f;
    float ra = ar > 0.0f ? ((float)NV_TELA_W / (float)NV_TELA_H) / ar : 0.0f;
    if (!cinemaPoster && ra >= 0.80f && ra <= 1.25f) return 0.0f;
  }
  return cine.veu;
}

static void desenharCinema(Uint32 agora, const CatItem *c, int furou) {
  GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
  float v = cine.veu, f = cine.foco, t = (float)(agora - cine.desde) / 1000.0f;
  // Logo, anel e textos no Tamanho da interface; arte e veus seguem na tela real.
  const float esc = telaMenorK(), telaW = NV_TELA_W / esc;
  float escAnt, dx, dy;
  float entra, cx = telaW * 0.5f, tm, k, base, y, tx, topo;
  int reduz = ajustes_animacoes_reduzidas();
  const char *marca = c ? artehero_logo_sessao(c) : NULL;
  GLuint lg;
  // A3 (dono, 16/10): o logo do detalhe vai ao centro e o Play vira um anel
  // pequeno EMBAIXO dele, 900 ms em ease-out-expo, sem quique. Parte do quadro
  // do detalhe so se ele estava na tela quando a abertura comecou.
  static Uint32 morphDe;
  static int morph;
  static GfxRect l0, p0, t0;
  static float pct0, cor0[3];
  int linha;
  // B3 (Canto): same morph, same art and veil; only the targets move. Logo at the
  // bottom left (x 96, 0.744 of the A3 size), the 44 px ring under it, lines beside the ring.
  int canto = ajustes_abertura_estilo();
  AbreCineGeom geom;
  int dv = dvtela_visivel() && dvtela_variante() == DVT_VAR_CINEMA;
  abrecine_geometria(canto, dv, telaW, &geom);
  // No Canto a margem e a base do anel ficam no mesmo pixel; no Centro, o meio da tela.
  dx = canto ? geom.logoX / esc - geom.logoX : 0.0f;
  dy = canto ? (geom.anelY + geom.anelD) / esc - (geom.anelY + geom.anelD) : 540.0f / esc - 540.0f;
  geom.logoX += dx; geom.anelX += dx; geom.epX += dx;
  geom.logoBase += dy; geom.anelY += dy; geom.epY += dy;
  float lx = geom.logoX;
  GfxRect anel = canto
    ? (GfxRect){ geom.anelX, geom.anelY, geom.anelD, geom.anelD }
    : (GfxRect){ geom.anelX - geom.anelD * 0.5f, geom.anelY, geom.anelD, geom.anelD }, ra = anel;
  if (v <= 0.0f) return;
  if (morphDe != cine.desde) {
    morphDe = cine.desde; l0 = morphLogo; p0 = morphPlay;
    t0 = morphTrilho;
    l0 = (GfxRect){ l0.x / esc, l0.y / esc, l0.w / esc, l0.h / esc };
    p0 = (GfxRect){ p0.x / esc, p0.y / esc, p0.w / esc, p0.h / esc };
    t0 = (GfxRect){ t0.x / esc, t0.y / esc, t0.w / esc, t0.h / esc };
    pct0 = morphPct; memcpy(cor0, morphCor, sizeof cor0);
    morph = !reduz && morphEm && p0.w > 0.0f && (Sint32)(cine.desde - morphEm) < 1000;
  }
  tm = !morph || t >= 0.9f ? 1.0f : t > 0.0f ? t / 0.9f : 0.0f;
  k = tm >= 1.0f ? 1.0f : 1.0f - powf(2.0f, -10.0f * tm);
  linha = morph && t0.w > 0.0f && gfx_veu_pronto();
  entra = morph || reduz ? 1.0f : (t < 0.4f ? t / 0.4f : 1.0f);
  if (furou || !player_carregando()) gfx_cor(tela, 0.0f, 0, 0, 0, v);
  fundoAbertura(c, v, f, morph ? k : entra, !canto && !dv);
  escAnt = telaMenorLigar();

  // O LOGO: a mesma textura do detalhe, so o quad anda e escala ate o centro.
  lg = marca ? tex_obter_larg_qualquer(marca, 640) : 0;
  // Sem origem para o logo, mantenha o titulo acima da linha que ainda desce.
  if (canto && linha && (!lg || l0.w <= 0.0f))
    geom.logoBase -= fmaxf(0.0f, geom.logoBase + 16.0f - t0.y) * (1.0f - k);
  if (lg) {
    float ar = tex_aspecto(marca), lw = geom.logoMaxW, lh = ar > 0.0f ? lw / ar : geom.logoMaxH;
    GfxRect r;
    if (lh > geom.logoMaxH) { lh = geom.logoMaxH; lw = lh * ar; }
    r = (GfxRect){ canto ? lx : cx - lw * 0.5f, geom.logoBase - lh, lw, lh };
    if (morph && l0.w > 0.0f) {
      r.x = l0.x + (r.x - l0.x) * k; r.y = l0.y + (r.y - l0.y) * k;
      r.w = l0.w + (r.w - l0.w) * k; r.h = l0.h + (r.h - l0.h) * k;
    }
    topo = r.y;
    gfx_rect(r, lg, tex_marca_escura(marca) ? GFX_MARCA : GFX_TEXTO, 0, 0, 0, 0, .96f, .96f, .97f,
             v * entra);
  } else {
    TxtLinha l = txt_linha_corta(TXT_TITULO2, c ? c->titulo : "", 255, 255, 255, 255, 1400.0f);
    topo = geom.logoBase - l.h;
    txt_desenhar_alpha(l, canto ? lx : cx - l.w * 0.5f, topo, v * entra);
  }
  // Dolby Vision slot 1: the mark above the logo (dvtelaui.c); the rest is this same drawing.
  dvtela_abertura_marca(canto, canto ? lx : cx, topo, v * entra);

  // O PLAY VIRA O ANEL: a pilula encolhe ate o circulo (raio = h/2), o branco
  // some nos primeiros 45% e a borda vira o trilho; o arco acende nos ultimos 40%.
  // COM LINHA DE PROGRESSO quem vira o anel e ela, no mesmo tempo e sem quique:
  // o avanco segue nela ate fechar e da lugar ao arco da espera.
  if (linha) {
    float kl = tm * tm * (3.0f - 2.0f * tm);
    // No Canto a linha desce e encolhe no ritmo do logo. So a curvatura
    // espera os 900 ms, para as pontas nao subirem por dentro da marca.
    float pos = canto ? k : kl;
    if (tm < 1.0f) linhaAnel(t0, anel, pos, kl, 1.0f, (const float[3]){ 1, 1, 1 }, 0.16f * v);
    linhaAnel(t0, anel, pos, kl, pct0, cor0, 0.9f * v * anim_clamp(1.0f - (t - 0.9f) / 0.2f, 0.0f, 1.0f));
  } else if (morph) {
    float aw = 1.0f - tm / 0.45f;
    ra.x = p0.x + (anel.x - p0.x) * k; ra.y = p0.y + (anel.y - p0.y) * k;
    ra.w = p0.w + (anel.w - p0.w) * k; ra.h = p0.h + (anel.h - p0.h) * k;
    if (aw > 0.0f) gfx_cor(ra, 0.5f, 1, 1, 1, aw * v);
  }
  if (!linha || tm >= 1.0f) gfx_anel(ra, 0.5f, 3.0f, 1, 1, 1, 0.16f * v * entra);
  // Como na carga da Home: o arco so enche com progresso medido.
  // Samsung informa porcentagem; segundos de buffer dos demais nao sao %.
  { VideoStats stats;
    int pct;
    float r, g, b, aa = v * entra * (linha ? anim_clamp((t - 0.9f) / 0.2f, 0.0f, 1.0f) : morph ? (tm - 0.6f) / 0.4f : 1.0f);
    video_estatisticas(&stats);
    pct = !esperandoFonte && stats.bufferPct >= 0 && stats.bufferPct <= 100 ? stats.bufferPct : -1;
    r = GFX_TOK_R(NV_C_GLASS_FG); g = GFX_TOK_G(NV_C_GLASS_FG); b = GFX_TOK_B(NV_C_GLASS_FG);
    if (aa > 0.0f) {
      if (pct > 0) gfx_arco(ra, 3.0f, 0.0f, pct / 100.0f, r, g, b, 0.9f * aa);
      else if (pct < 0) gfx_arco(ra, 3.0f, abrecine_anel_inicio(t, reduz), 0.25f, r, g, b, 0.9f * aa);
    } }

  // P6c: o episodio antecede o anel no centro. P9a reserva a linha
  // seguinte ao episodio para o passo DV, mesmo com o provedor ligado.
  // No Canto, revele o texto lateral quando a curva ja liberou a coluna.
  if (canto && linha) entra = anim_clamp((tm - 0.7f) / 0.3f, 0.0f, 1.0f);
  base = canto ? geom.epY : 808.0f + dy;
  y = base;
  tx = canto ? geom.epX : cx;
  if (linhaEp[0]) {
    TxtEstilo est = canto && dv ? TXT_PAPEL_BODY : TXT_PAPEL_BODY_L;
    TxtLinha l = txt_linha_corta(est, linhaEp, GFX_TOK_BYTES(NV_C_GLASS_FG),
                                 canto || dv ? 224 : 255, dv && !canto ? 600.0f : 1100.0f);
    if (!canto) plrui_sombra_texto(cx - l.w * 0.5f, geom.epY, l.w, l.h, v * entra);
    txt_desenhar_alpha(l, canto ? tx : cx - l.w * 0.5f, geom.epY, v * entra);
    if (canto || dv) y = geom.epY + (canto ? 32.0f : 40.0f);
  }
  if (dv) {
    if (!linhaEp[0]) y = geom.epY;
#ifdef NV_SHOT_HOOKS
    dvtela_abertura_zona_linha(y, telaW);
#endif
    dvtela_abertura_linha(canto, tx, y, v * entra);
    y += 34.0f;
  }
  if (ajustes_abertura_addon()) {
    const Stream *st = stream_item(stream_atual());
    char det[260];
    snprintf(det, sizeof det, "%s", st ? st->provedor : "");
    // O nome e uma linha, como os rotulos da ilha.
    for (char *p = det; *p; p++) if ((unsigned char)*p < 32) *p = ' ';
    if (tentativaN >= 2 && tentativaM >= tentativaN) {
      size_t n = strlen(det);
      snprintf(det + n, sizeof det - n, "%s", n ? " \xc2\xb7 " : "");
      n = strlen(det);
      snprintf(det + n, sizeof det - n, i18n("Fonte %d de %d"), tentativaN, tentativaM);
    }
    if (det[0]) {
      TxtLinha d = txt_linha_corta(TXT_G19M, det, 243, 242, 239, 140, 1100.0f);
      txt_desenhar_alpha(d, canto ? tx : cx - d.w * 0.5f, y, v * entra);
      y += 34.0f;
    } }
  // DEMOROU: uma linha so, curta e calma, fade 120 ms aos 8000 ms (abrecine_demora_alfa).
  { float da = abrecine_demora_alfa(&cine, agora);
    if (da > 0.004f) {
      TxtLinha l = txt_linha(TXT_PAPEL_BODY, esperaInternet ? i18n("Conexão caiu, reconectando…") : i18n("Só mais um instante…"), GFX_TOK_BYTES(NV_C_GLASS_FG_88), 255);
      txt_desenhar_alpha(l, canto ? tx : cx - l.w * 0.5f, y - 1.0f, plrui_apoio(GFX_TOK_A(NV_C_GLASS_FG_88)) * v * da);
      y += 34.0f;
    } }
  gfx_escala_sair(escAnt);
}

// HOLD THE LANDING PICTURE (seguraTile): until the video plays 0.3 s past
// its target, the landing thumbnail fills the video hole. At most 8 s.
static void capaPouso(GfxRect furo, Uint32 agora) {
  static float a; static Uint32 ult; static int usou;
  float dt = ult && agora - ult < 100u ? (float)(agora - ult) / 1000.0f : 1.0f / 60.0f;
  int on = seguraTile >= 0.0;
  ult = agora;
  if (on) {
    double p = video_pos();
    int pronto = 0;
    Sint32 ms = (Sint32)(agora - seguraEm);
#ifdef NV_TPK
    // .tpk (owner 28/11, log 8): as soon as the TV confirmed the seek and
    // stopped buffering, it has the new frame; no wait for 0.3 s of playback.
    { static Uint32 visto;   // the hold whose TV seek was seen pending
      if (video_tpk_busca_tv() || video_bufferando_ms()) visto = seguraEm;
      else if (visto == seguraEm && ms >= 100) pronto = 1; }
#endif
    // Signed: `agora` is this frame's tick, older than a hold set during it (log 6:
    // unsigned, every hold ended on its first frame). Past the target but not
    // far past it: where the TV still reports the old point after a back seek
    // (no in-flight signal off the .tpk), the hold waits for the new one.
    if (pronto || (!buscaEmVoo() && !video_bufferando_ms() && p > seguraAlvo + 0.3 && p < seguraAlvo + 3.0) ||
        ms > 8000) {
      seguraTile = -1.0; on = 0;
    }
  }
  a += (on ? 1.0f : -dt / 0.10f);   // in at once, out in 100 ms (owner 28/11, log 8)
  if (a > 1.0f) a = 1.0f;
  if (a <= 0.0f) {
    a = 0.0f;
    if (usou && !scrubbing) { seekr_ocioso(); usou = 0; }   // never under a new scrub's reel
    return;
  }
  { static double tile = -1.0;
    GLuint tex;
    double cue = -1.0;
    if (on) tile = seguraTile;
    if (tile < 0.0 || seekr_estado() != SEEKR_PRONTO) return;
    tex = seekr_quadro(tile, &cue);
    if (!tex || fabs(cue + SEEKENCAIXE_FOLGA_S - tile) > 0.06) return;   // only the landing's own picture
    usou = 1;
    gfx_tex_aspect_atual = 16.0f / 9.0f;
    gfx_rect(furo, tex, GFX_CARD, 0, 0, 0, 0.0f, 0, 0, 0, a);
    gfx_tex_aspect_atual = 0.0f; }
}

#ifdef NV_TPK
int video_tpk_capa(void);   // video_tpk.c
// CAPA DA REABERTURA (DTS/TrueHD convertido). No TS continuo cada seek, a
// reconexao e a troca para o convertido abrem OUTRO player, e o plano de video
// fica preto ate o primeiro quadro novo. No lugar do preto: a miniatura do
// ponto de destino (a mesma do scrub, seekr) ou, sem ela, a arte do titulo,
// escurecida, com o anel de buffer por cima (video_bufferando_ms). Some em
// 250 ms quando o quadro chega. So o convertido chama isto (o resto: 0).
static void capaReabertura(GfxRect furo, const CatItem *c, Uint32 agora) {
  static float a; static Uint32 ult; static int usouSeekr;
  float dt = ult && agora - ult < 100u ? (float)(agora - ult) / 1000.0f : 1.0f / 60.0f;
  GLuint tex = 0;
  const char *arte = NULL;
  int on = video_tpk_capa() && !ehCanal();
  ult = agora;
  a += (on ? dt : -dt) / 0.25f;
  if (a > 1.0f) a = 1.0f;
  if (a <= 0.0f) { a = 0.0f; if (usouSeekr) { seekr_ocioso(); usouSeekr = 0; } return; }
  if (ajustes_seekr_habilitado() && seekr_tem_chave() && seekr_estado() == SEEKR_PRONTO) {
    double cue = -1;
    seekr_definir_ajuste_ms((long)ajustes_seekr_ajuste_s() * 1000L);
    tex = seekr_quadro(video_pos(), &cue);
    if (tex && seekr_quadro_velho()) tex = 0;   // a de outro ponto confundiria
    if (tex) usouSeekr = 1;
  }
  if (!tex && c && c->backdrop[0]) { arte = artehero_url(c); tex = tex_obter_hero(arte); }
  if (!tex) return;   // fica o preto, com o anel
  gfx_tex_aspect_atual = arte ? tex_aspecto(arte) : 16.0f / 9.0f;
  gfx_rect(furo, tex, GFX_CARD, 0, 0, 0, 0.0f, 0, 0, 0, a);
  gfx_tex_aspect_atual = 0.0f;
  gfx_cor(furo, 0.0f, 0.0f, 0.0f, 0.0f, 0.45f * a);
}
#endif

#ifdef NV_DV_TRUEHD_TEST
static void avisarTruehd(Uint32 agora) {
  const VideoFaixa *track=video_audio(video_audio_atual());
  // Unknown metadata during a seek/reload does not represent a new selection.
  // Demux indices identify the selected source track, not the output codec.
  if(track && track->stream_index>=0 && track->stream_index!=truehdTrack) {
    truehdTrack=track->stream_index;
    truehdConvertedNotice=(NvDtsNotice){0};truehdVisto=0;truehdDesde=0;
  }
  int eligible=!player_carregando() && !ehCanal() && video_truehd_convertido() &&
               video_tocando() && !video_iniciando();
  if(!eligible) {
    truehdVisto=0;nv_dts_notice_show(&truehdConvertedNotice,0,agora);return;
  }
  if(!truehdVisto) { truehdVisto=1;truehdDesde=agora; }
  if(pgDesde && (float)(agora-pgDesde)/1000.0f<PG_SEG_TOTAL) truehdDesde=agora;
  if(!nv_dts_notice_show(&truehdConvertedNotice,agora-truehdDesde>=1500u,agora))return;
  // Reuse the existing localized conversion sentence, changing only its
  // internationally named codec token. All current translations contain DTS.
  static char text[256];
  const char *localized=i18n("Áudio DTS convertido nesta TV"),*codec=strstr(localized,"DTS");
  if(codec)snprintf(text,sizeof text,"%.*sTrueHD%s",(int)(codec-localized),localized,codec+3);
  else snprintf(text,sizeof text,"TrueHD audio converted on this TV");
  PlrIlhaPedido pd={0};pd.icone="aj_audio-lines";pd.texto=text;
  pd.semFim=1;pd.aberta=1;plrilha_pedir(&pd);
}
#endif

#ifdef NV_DESKTOP_MPV
static int canalQuadroParado(void) {
  return ehCanal() && !mini && !miniGuia && !janAtiva && !saindo && (player_carregando() || erroFonte) && video_quadro_guardado();
}
#endif

// A troca automatica nao abre uma nova tela nem cria alvo de foco. A
// mesma pilula da volta do Home cede lugar a folhas e avisos do player.
static int pedirIlhaRetomada(Uint32 agora, int recuperando) {
  if (!retomandoFundo() && !(recuperando && plr_recuperacao_mostrar(recuperacao, agora))) return 0;
  if (ehCanal() || erroFonte || addonguia_aberto() || stream_folha_aberta()) return 0;
  if (recuperando && (opcoesAberta() || central_aberta() || pausao_visivel() || posplay_visivel() ||
      faixas_aberta() || episodios_aberto() || reacao_visivel() || partescartao_visivel() ||
      retomarDialogo || durDivDialogo || cenasAberto || perdiAberto || nesteAberto ||
      stream_folha_anim() >= 0.05f || faixas_anim() >= 0.05f || episodios_anim() >= 0.05f)) return 0;
  PlrIlhaPedido pd = {0};
  pd.baixa = recuperando;
  pd.respira = 1;
  pd.texto = esperaInternet ? i18n("Conexão caiu, reconectando…") : i18n("Retomando…");
  pd.semFim = 1; pd.aberta = 1;
  plrilha_pedir(&pd);
  return 1;
}

void player_desenhar(Uint32 agora) {
  if (!player_visivel()) return;
  // Keep the established reading windows while their island content is hidden.
  // The player has one replaceable toast slot; no second queue is needed.
  if (pgQuadro) {
    Uint32 dt = agora - pgQuadro;
    if (pgDesde && (float)(pgQuadro - pgDesde) / 1000.0f < PG_SEG_TOTAL &&
        !plrilha_baixa_visivel()) pgDesde += dt;
    if (plrilha_baixa_visivel() && toastAte > pgQuadro &&
        (!toastTexto[0] || (toastCor != PLR_TOM_LIMITE && toastCor != PLR_TOM_FALHA)) && toastAte != durFonteAcaoAte) toastAte += dt;
  }
  pgQuadro = agora;
  const CatItem *c = item();
  // COR VIVA: o titulo que TOCA manda na cor (abrindo, OSD, pausa, pos-play),
  // acima de tudo. A chave e a arte da tela de abertura logo abaixo; se ela
  // ainda nao tem paleta, fica a do detalhe, que e o mesmo titulo. Canal ao
  // vivo nao pede: o logo do canal nao e cor de titulo, e o zap trocaria a
  // cor da tela a cada canal.
  if (c && c->backdrop[0] && !player_id_canal()[0]) {
    corviva_definir(artehero_url(c), CORVIVA_PLAYER);
    if (c->logo[0]) corviva_definir_logo(artehero_logo_sessao(c), CORVIVA_PLAYER);
  }

  // --- o quadro de video ---
  // Com pipeline nao ha o que desenhar: o video esta num plano de hardware ATRAS
  // desta superficie, e o que se faz aqui e abrir o buraco por onde ele aparece.
  // O furo tem de sair DAQUI e nao no fim do quadro: feito por ultimo ele
  // apagaria os proprios controles. Tudo o que vem depois (veu, barra, textos)
  // desenha por cima do buraco e continua visivel, porque o alpha do blend e
  // somado — um veu a 60% sobre o furo devolve 0.6 de opacidade, que e
  // exatamente o escurecimento que se quer sobre o video.
  //
  // Sem pipeline, o lugar do quadro fica com a arte-chave parada. GFX_CARD com
  // raio 0 e o quad de tela inteira: o recorte (cover) do shader e o que impede
  // a arte 16:9 de esticar quando a tela nao for exatamente 16:9.
  GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
  int recuperando = recuperandoNaIlha();
  int quadroMorno = player_carregando() && !retomandoFundo() && !erroFonte && cacheboost_backend_quadro(3);
  int furar = (player_com_video() && !esperandoFonte) || quadroMorno;   // abrindo a fonte: sem furo, so preto
  if (retomandoFundo() && !video_pronto() && !ehCanal()) furar = 0;
#ifdef NV_SHOT_HOOKS
  if (shotSemFuro && encolhe > 0.999f && !janAtiva && !cruzaRetidoEm) furar = 0;   // capturas: a arte faz de video
#endif
#ifdef NV_TPK
  // O FURO SO COM IMAGEM (#188). O host manda `pronto` ANTES do Start (Video.cs,
  // Abrir), e o primeiro quadro so vem depois do buffer: furo aberto nesse vao
  // mostra o que esta atras do app, que no Tizen 9 e a tela inicial da
  // Samsung (#185 viu o mesmo numa linha de 1 px). Espera a posicao andar; se
  // ela nao andar (ao vivo sem posicao, host que nao le), abre em
  // NV_PLR_TPK_FURO_PRAZO_MS de `tocando`, como antes. A janela que cresce do
  // guia ja vem com video tocando e fica de fora.
#define NV_PLR_TPK_FURO_PRAZO_MS 3000u
  { static int vista, iniciou; static Uint32 tocandoEm;
    // A barra já mostra o ponto salvo em Ready, inclusive após o ack do
    // seek. Descartar também a imagem/prazo vistos no título anterior.
    if (furar && !janAtiva && video_tpk_retomada_aguarda_start()) furar = 0;
    if (!furar) { vista = 0; iniciou = 0; }
    else if (!vista && !janAtiva) {
      // Zero também é um instante válido. Forçar o bit baixo em um tick par
      // põe o começo no futuro e a subtração sem sinal vence o prazo na hora.
      Uint32 instante = SDL_GetTicks();
      if (!iniciou && video_tocando()) { tocandoEm = instante; iniciou = 1; }
      Uint32 decorrido = iniciou ? instante - tocandoEm : 0u;
      double posicao = video_pos();
      if (posicao >= 0.25 || decorrido >= NV_PLR_TPK_FURO_PRAZO_MS) {
        vista = 1;
        printf("[player] tpk: furo aberto (posicao %.2fs) motivo=%s tocando_visto=%d decorrido_ms=%u\n",
               posicao, posicao >= 0.25 ? "posicao" : "prazo", iniciou, (unsigned)decorrido);
        fflush(stdout);
      } else furar = 0;
    } }
#endif
  // O QUADRO REAL da tela cinema (#205): furo aberto E video andando. No LG o
  // `pronto` sobe no loadCompleted e o quadro pode vir segundos depois; no
  // .tpk o furo acima ja espera a posicao. abrecine.h tem o teto.
  { static Uint32 cineUlt;
    int imagem = furar && (video_tocando() || video_pos() >= 0.25);
    float dtc = cineUlt && agora - cineUlt < 100u ? (float)(agora - cineUlt) / 1000.0f : 1.0f / 60.0f;
#ifdef NV_SHOT_HOOKS
    if (shotSemFuro) imagem = player_com_video() && !esperandoFonte && (video_tocando() || video_pos() >= 0.25);
#endif
    if (!player_com_video()) imagem = 1;
    cineUlt = agora;
    // The DV screen keeps the opening alive: it only falls with the real frame, DV or not.
    abrecine_passo(&cine, ((player_carregando() && !retomandoFundo() && !recuperando) || dvtela_ativa()) && !ehCanal() && !outroCorteDialogo, imagem, ajustes_abertura_detalhada(),
                   agora, dtc, ajustes_animacoes_reduzidas());
    if (erroFonte || saindo || ehCanal() || recuperando) cine.veu = 0.0f;
    if (aberturaPagina && (cine.veu >= 1.0f || !player_abertura_cruzando())) aberturaPagina = 0; }
  // Live video below (hardware plane): the glass of the frame is translucent
  // flat glass, no capture, no blur; the video shows through the hole.
  if (furar) gfx_vidro_fosco_bloquear();
  if (furar) {
    // O furo acompanha o MESMO retangulo que foi ao plano de hardware, cortado
    // na tela. Furar sempre a tela inteira, como antes, deixava faixa preta nos
    // modos que nao ocupam tudo ("Original" num 2.39:1 entregue como 2.39:1):
    // o furo mostrava o nada atras do plano em vez de mostrar o plano.
    PlrRect r = destinoComRecuo(aspectoVisivel(aspectoVideo()));
    GfxRect furo;
    // OS MESMOS PIXELS INTEIROS QUE FORAM AO PLANO (video_janela arredonda com
    // +0,5). Furo fracionario e plano inteiro discordam em ate 1 px, e esse px
    // fica transparente SEM video por baixo: aparece o que esta atras do app —
    // a tela da Samsung numa linha fina colorida na faixa preta (#185, S90D,
    // modo Original em todo conteudo com barra). Fora da tela cheia o furo
    // ainda encolhe 1 px por lado: o preto cobre a borda do video em vez de
    // deixar vao.
    { float x0 = (float)(int)(r.x + 0.5f), y0 = (float)(int)(r.y + 0.5f);
      float w0 = (float)(int)(r.w + 0.5f), h0 = (float)(int)(r.h + 0.5f);
      furo.x = x0; furo.y = y0; furo.w = w0; furo.h = h0;
      if (w0 < NV_TELA_W - 0.5f || h0 < NV_TELA_H - 0.5f) {
        furo.x += 1.0f; furo.y += 1.0f; furo.w -= 2.0f; furo.h -= 2.0f;
      } }
    // Fora do furo fica PRETO, e nao a arte-chave: e o que a TV mostra ao lado
    // do plano de video, e pintar outra coisa ali criaria uma borda que nao
    // existe no aparelho.
    // CRESCENDO DO PREVIEW DO GUIA: o furo segue o retangulo do degrau, com
    // canto arredondado, e fora dele NAO ha preto — o guia continua a vista
    // em volta ate o video tomar a tela.
    float cruza = cruzaRetido();
    if (cruza < 1.0f) {
      // Reduzido: a pagina inteira perde alfa sobre o video, e as tarjas (se a
      // proporcao deixar) entram em preto na mesma fracao.
#ifdef NV_SHOT_HOOKS
      if (shotSemFuro) {
        const char *arte = c && c->backdrop[0] ? artehero_url(c) : NULL;
        GLuint tv = arte ? tex_obter_hero(arte) : 0;
        if (tv) { gfx_tex_aspect_atual = tex_aspecto(arte);
                  gfx_rect(tela, tv, GFX_CARD, 0, 0, 0, 0.0f, 0, 0, 0, cruza);
                  gfx_tex_aspect_atual = 0.0f; }
      } else
#endif
      gfx_dissolver_tela(1.0f - cruza);
      if (furo.y > 0.0f) {
        gfx_cor((GfxRect){ 0, 0, NV_TELA_W, furo.y }, 0.0f, 0, 0, 0, cruza);
        gfx_cor((GfxRect){ 0, furo.y + furo.h, NV_TELA_W, NV_TELA_H - furo.y - furo.h }, 0.0f, 0, 0, 0, cruza);
      }
      if (furo.x > 0.0f) {
        gfx_cor((GfxRect){ 0, 0, furo.x, NV_TELA_H }, 0.0f, 0, 0, 0, cruza);
        gfx_cor((GfxRect){ furo.x + furo.w, 0, NV_TELA_W - furo.x - furo.w, NV_TELA_H }, 0.0f, 0, 0, 0, cruza);
      }
    } else if (janAtiva) {
      GfxRect fa = { janAgora.x, janAgora.y, janAgora.w, janAgora.h };
#ifdef NV_SHOT_HOOKS
      if (shotSemFuro) {
        const char *arte = c && c->backdrop[0] ? artehero_url(c) : NULL;
        GLuint tv = arte ? tex_obter_hero(arte) : 0;
        if (tv) { gfx_tex_aspect_atual = tex_aspecto(arte);
                  gfx_rect(fa, tv, GFX_CARD, 0, 0, 0, (16.0f * (1.0f - janT)) / (fa.h > 1.0f ? fa.h : 1.0f), 0, 0, 0, 1.0f);
                  gfx_tex_aspect_atual = 0.0f; }
      } else
#endif
      gfx_furo_raio(fa, (16.0f * (1.0f - janT)) / (fa.h > 1.0f ? fa.h : 1.0f));
    } else {
      // VIDEO RECUADO PARA O "A SEGUIR" / "MAIS COMO ESTE" (Glass UI): em
      // volta dele, a arte do titulo tao desfocada que so a cor fica (a
      // textura pequena esticada) e escurecida, em vez do preto; o video ganha
      // raio de cartaz e sombra.
      int recuado = encolhe < 0.999f;
      player_fundo_fora_do_furo(furo, recuado, c);
#ifdef NV_SHOT_HOOKS
      if (shotSemFuro) {
        const char *arte = c && c->backdrop[0] ? artehero_url(c) : NULL;
        GLuint tv = arte ? tex_obter_hero(arte) : 0;
        if (tv) { gfx_tex_aspect_atual = tex_aspecto(arte);
                  gfx_rect(furo, tv, GFX_CARD, 0, 0, 0, recuado ? 22.0f / furo.h : 0.0f, 0, 0, 0, 1.0f);
                  gfx_tex_aspect_atual = 0.0f; }
      } else
#endif
      if (furo.w > 0.0f && furo.h > 0.0f) {
        if (recuado) gfx_furo_raio(furo, 22.0f / furo.h);
        else gfx_furo(furo);
#ifdef NV_TPK
        if (!recuado) capaReabertura(furo, c, agora);
#endif
        if (!recuado) capaPouso(furo, agora);   // every platform (owner 28/11)
      }
    }
  } else {
    // CANAL NAO TEM BACKDROP, TEM LOGO. O addon de canais manda a MESMA imagem
    // em poster/background, e ela e a marca do canal — um PNG pequeno, com
    // fundo proprio. Esticada para 1920x1080 ela vira um borrao gigante atras da
    // interface, que foi o que o dono viu e pediu para tirar: "deixe o fundo
    // preto ao inves do logo no background". A marca passa a ser desenhada no
    // tamanho dela, no centro, onde antes ficava o nome em texto.
    // A MESMA POLITICA DE TELA CHEIA do destaque e do detalhe: o fundo guardado
    // no catalogo e o do card, e aqui ele ocupa 1920.
    const char *arte = (c && c->backdrop[0] && !player_id_canal()[0])
                     ? artehero_url(c) : NULL;
#ifdef NV_SHOT_HOOKS
    if (shotSemFuro && c && c->backdrop[0]) arte = c->backdrop;   // capturas: o "video" do canal
#endif
    GLuint tex = arte ? tex_obter_hero(arte) : 0;   // ocupa a tela inteira
    // ABRINDO A FONTE A TELA E PRETA (pedido do dono, 03/10): sem a arte e sem
    // o logo. Na retomada, sem plano de video, mantem a arte suave com veu.
    if (player_carregando() && !retomandoFundo() && !recuperando) tex = 0;
    if (tex) {
      GfxModo modoQuadro = GFX_CARD;
#ifdef NV_SHOT_HOOKS
      if (shotQuadroCru) modoQuadro = GFX_ARTE;
#endif
      gfx_tex_aspect_atual = tex_aspecto(arte);
      gfx_rect(tela, tex, modoQuadro, 0, 0, 0, 0.0f, 0, 0, 0, entrada);
      gfx_tex_aspect_atual = 0.0f;
      if (retomandoFundo() || (recuperando && player_carregando()))
        gfx_cor(tela, 0.0f, 0.0f, 0.0f, 0.0f, 0.58f * entrada);
    } else if (player_id_canal()[0] || player_carregando()) {
      // PRETO de verdade no canal, e nao o quase-preto da interface: com o
      // video entrando por tras da pagina, qualquer tinta aqui e uma camada a
      // mais sobre o plano de hardware.
      // ABRINDO: opaco DESDE O PRIMEIRO QUADRO. Com `entrada` (mola de 0 a 1) o
      // preto nascia transparente e a arte do detalhe/cartao, que continua
      // desenhada por baixo do player, aparecia atras da ilha enquanto ele
      // abria — e a cada troca de fonte/tentativa.
#ifdef NV_DESKTOP_MPV
      if (!canalQuadroParado())
#endif
      gfx_cor(tela, 0.0f, 0.0f, 0.0f, 0.0f,
              aberturaPagina ? pretoDoCruzamento(c)
              : (player_carregando() && !player_id_canal()[0] && !saindo) ? 1.0f : entrada);
    } else {
      gfx_cor(tela, 0.0f, 0.04f, 0.04f, 0.05f, entrada);
    }
  }

#ifdef NV_DESKTOP_MPV
  // CANAL ABRINDO: o ultimo quadro escurecido no lugar do preto (O-19).
  if (canalQuadroParado()) {
    video_quadro_congelar();
    gfx_furo(tela);
    gfx_cor(tela, 0.0f, 0.0f, 0.0f, 0.0f, 0.6f);
  }
#endif

  // P6c-D e P9b compartilham a arte configurada para Cinema. Cima recolhe
  // o cartao de fonte e Baixo volta a mostrar sua grade.
  // O PRETO DA ABERTURA SAI COM O CARTAO. Ao chegar a imagem o preto opaco sumia
  // no mesmo quadro e o cartao encolhia sobre um corte seco; agora o preto
  // esvai com a mesma taxa (12) com que a ilha do relogio apaga a atividade, por
  // cima da imagem ja entrando. Animacoes reduzidas: corta, como as outras.
  { float dtf = abrindoFundoUlt ? (float)(agora - abrindoFundoUlt) / 1000.0f : 1.0f / 60.0f;
    abrindoFundoUlt = agora;
    if (dtf > 0.1f) dtf = 0.1f;
    // A CINEMA tem o proprio crossfade (o veu dela), que espera o quadro real.
    // F11-23 (M11b): no REBUFFER (a imagem ja apareceu) nao ha preto da abertura —
    // zero veus sobre o video, so o anel de 56 px.
    // Na pergunta do outro corte so o logo e o anel da Cinema saem: a arte fica
    // inteira por baixo, sem passar pelo preto.
    if (quadroMorno || (abrecine_cinema(&cine) && !outroCorteDialogo) || retomandoFundo() || recuperando ||
        (!ehCanal() && inicioImagem && (rebufAnim > 0.005f || video_bufferando_ms() >= 600))) abrindoFundo = 0.0f;
    else if (player_carregando() && !ehCanal()) abrindoFundo = 1.0f;
    else if (abrindoFundo > 0.0f) {
      abrindoFundo = playerAnimReduzida() ? passoFadeReduzido(abrindoFundo, 0.0f, dtf)
                                          : anim_mola(abrindoFundo, 0.0f, dtf, NV_MOLA_TELA);
      if (abrindoFundo < 0.01f) abrindoFundo = 0.0f;
      else if (player_com_video() && !erroFonte && !saindo && !ehCanal())
        gfx_cor(tela, 0.0f, 0.0f, 0.0f, 0.0f, abrindoFundo);
    }
    if (!quadroMorno && !ehCanal() && !erroFonte && !saindo &&
        (abrindoFundo > 0.0f || (dvtela_visivel() && dvtela_variante() == DVT_VAR_DETALHADA)))
      fundoAbertura(c, dvtela_visivel() ? dvtela_alfa() : abrindoFundo, 1.0f, 1.0f, 1);
    if (!quadroMorno && abrecine_cinema(&cine) && !(dvtela_visivel() && dvtela_variante() == DVT_VAR_DETALHADA)) desenharCinema(agora, c, furar);
    else if (!ehCanal() && dvtela_visivel() && dvtela_variante() == DVT_VAR_DETALHADA) {
      // F11-22 (P9b): titulo/logo acima do cartao de 720 px (que comeca em y344).
      float da = entrada * dvtela_alfa();
      if (da > 0.004f) {
        float yLogo = 170.0f, telaW = NV_TELA_W / telaMenorK(), escAnt = telaMenorLigar();   // o cartao (dvtelaui.c) ja encolhe
        arteCarregando((telaW - (float)DVT_CARTAO_W) * 0.5f, yLogo, (float)DVT_CARTAO_W, da, 1);
        if (linhaEp[0]) {
          TxtLinha l = txt_linha_corta(TXT_PAPEL_BODY_L, linhaEp, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, (float)DVT_CARTAO_W);
          txt_desenhar_alpha(l, (telaW - (float)l.w) * 0.5f, 292.5f - (float)l.h * 0.5f, da * plrui_apoio(GFX_TOK_A(NV_C_GLASS_FG_88)));
        }
        gfx_escala_sair(escAnt);
      }
    } }
  // Uma abertura NOVA (a anterior acabou, ou o player reabriu): volta ao compacto
  // e zera o relogio. Ao acabar, o estado fica como esta para o cartao sair com o
  // mesmo conteudo (a saida e a da ilha, plrilha.c).
  if (player_carregando() && !ehCanal() && !recuperando && !outroCorteDialogo) {
    if (!abrindoViva) { abrindoDesde = agora; abrindoExp = 1; abrindoT = 1.0f; abrFitIdx = -2; }
    abrindoViva = 1;
  } else abrindoViva = 0;
  // O DTS NA ILHA: como o audio DTS desta faixa chega — direto da TV,
  // convertido pelo app (PR #259), ou sem som. Uma vez por estado, depois de
  // ele ficar 1,5 s parado (o erro 200 da TV chega logo depois do load e
  // trocaria "nativo" por "sem som" num piscar). "Preparando" nao entra: o
  // cartao de abertura ja esta na tela.
  { static int dtsVisto;
    static Uint32 dtsDesde;
    // UMA VEZ POR ESTADO POR FONTE (Matis94 C3): seek, retry e troca de faixa
    // nao repetem um aviso ja mostrado nesta fonte; um estado novo (ex.: falhou
    // depois de convertido) ainda aparece, e uma fonte nova zera tudo. O pedido
    // a ilha vale um quadro (plrilha.h), entao o aviso escolhido (dtsAvisoVivo)
    // e pedido em TODO quadro da sua janela.
    static char dtsAvisoFonte[NV_MEDIA_URL_MAX];
    static unsigned dtsAvisados, dtsSessaoVista;
    static int dtsAvisoVivo = -1;
    // O AVISO DE CONVERSAO PERTENCE A FAIXA (dono 09/11): outra faixa de audio
    // escolhida a mao anuncia de novo — de DTS para AC-3 e de volta, ou de uma
    // faixa DTS para outra — depois do repouso dela. Seek e recarga mantem a
    // faixa e anunciam uma vez. A identidade e a de memoria: uma faixa
    // recuperada do MKV tem indice nativo -1 e ainda assim identidade propria.
    static int dtsAvisoFaixa = -1;
    static NvDtsNotice dtsConvertidoAviso;
    int e = player_carregando() || ehCanal() ? VIDEO_DTS_NENHUM : video_dts_estado();
    { const VideoFaixa *ft = video_audio(video_audio_atual());
      if (nv_dts_notice_track(&dtsConvertidoAviso, &dtsAvisoFaixa,
                              ft ? video_audio_numero_memoria(ft) : -1)) dtsDesde = agora; }
    if (dtsSessaoVista != dtsAvisoSessao || strcmp(dtsAvisoFonte, video_url_atual())) {
      dtsSessaoVista = dtsAvisoSessao;
      snprintf(dtsAvisoFonte, sizeof dtsAvisoFonte, "%s", video_url_atual());
      dtsAvisados = 0; dtsAvisoVivo = -1; dtsVisto = -1; dtsAvisoFaixa = -1;
      dtsConvertidoAviso = (NvDtsNotice){0};
    }
    if (e != dtsVisto) { dtsVisto = e; dtsDesde = agora; dtsAvisoVivo = -1; }
    // The opening guide comes first: DTS notices wait for its reading window.
    if (pgDesde && (float)(agora - pgDesde) / 1000.0f < PG_SEG_TOTAL) dtsDesde = agora;
    int convertidoVivo = nv_dts_notice_show(&dtsConvertidoAviso,
        e == VIDEO_DTS_CONVERTIDO && agora - dtsDesde >= 1500u, agora);
    if (e != VIDEO_DTS_NENHUM && e != VIDEO_DTS_PREPARANDO && agora - dtsDesde >= 1500u) {
      Uint32 dur = e == VIDEO_DTS_FALHOU || e == VIDEO_DTS_SEM_SOM ? 10000u : 5000u;
      if (e != VIDEO_DTS_CONVERTIDO && dtsAvisoVivo != e &&
          !(dtsAvisados & (1u << e)) && agora - dtsDesde < 1500u + dur) {
        dtsAvisados |= 1u << e; dtsAvisoVivo = e;
      }
      if (e == VIDEO_DTS_CONVERTIDO ? convertidoVivo
          : dtsAvisoVivo == e && agora - dtsDesde < 1500u + dur) {
        PlrIlhaPedido pd;
        memset(&pd, 0, sizeof pd);
        pd.icone = "dts";
        pd.corIcone = e == VIDEO_DTS_FALHOU || e == VIDEO_DTS_SEM_SOM ? PLR_TOM_FALHA : PLR_TOM_INFO;
        pd.texto = e == VIDEO_DTS_NATIVO ? i18n("Áudio DTS nativo")
                 : e == VIDEO_DTS_CONVERTIDO ? i18n("Áudio DTS convertido nesta TV")
                 : e == VIDEO_DTS_FALHOU ? i18n("Não deu para converter o áudio DTS")
                 : i18n("Esta TV não toca áudio DTS");
        pd.semFim = 1; pd.aberta = 1;
        plrilha_pedir(&pd);
      }
    } }
#ifdef NV_DV_TRUEHD_TEST
  avisarTruehd(agora);
#endif
  // MINIATURAS FEITAS NO APARELHO (miniatura_android.h): o conjunto do titulo ficou completo.
  int thumbnailMilestone = miniatura_status_agora();
  if (thumbnailMilestone) {
    PlrIlhaPedido pd;
    memset(&pd, 0, sizeof pd);
    pd.icone = "aj_film";
    pd.texto = thumbnailMilestone == 4 ? i18n("Miniaturas em cache")
             : thumbnailMilestone == 1 ? i18n("Miniaturas iniciadas")
             : thumbnailMilestone == 2 ? i18n("Miniaturas 50%") : i18n("Miniaturas geradas");
    pd.semFim = 1; pd.aberta = 1;
    plrilha_pedir(&pd);
  }
  if (!faixas_aberta() && !ehCanal() && !player_carregando() && !erroFonte && audioext_carregando()) {
    PlrIlhaPedido pd;
    memset(&pd, 0, sizeof pd);
    pd.respira = 1;
    pd.texto = i18n("Carregando…");
    pd.direita = i18n("Áudio de outra versão");
    pd.semFim = 1; pd.aberta = 1;
    plrilha_pedir(&pd);
  }
  int retomadaNaIlha = pedirIlhaRetomada(agora, recuperando);
  if (player_carregando() && ehCanal() && (erroFonte || canallista_faixa_no_ar())) {
    // A faixa do nome (O-19) ou o cartao de erro ja dizem o que acontece.
  } else if (player_carregando() && ehCanal()) {
    // CANAL SINTONIZANDO: a versao COMPACTA, uma linha na propria ilha do
    // relogio (dono, 03/10: "no player do live tv vamos usar a versao compacta
    // do opening source, sendo na mesma linha do relogio, uma linha"). O ponto
    // que respira, o canal e "Sintonizando…", e a hora — sem cartao no meio,
    // sem corpo: o zap e frequente e a troca nao pode tapar a tela.
    static char lin[200];
    PlrIlhaPedido pd;
    memset(&pd, 0, sizeof pd);
    if (itemCanal.titulo[0]) snprintf(lin, sizeof lin, "%s \xc2\xb7 %s", itemCanal.titulo, i18n("Sintonizando…"));
    else snprintf(lin, sizeof lin, "%s", i18n("Sintonizando…"));
    pd.texto = lin; pd.respira = 1; pd.semFim = 1; pd.aberta = 1;
    plrilha_pedir(&pd);
  } else if (player_carregando() && !recuperando && !retomadaNaIlha && !outroCorteDialogo &&
             !addonguia_aberto() && !stream_folha_aberta() && stream_folha_anim() < 0.05f &&
             // F11-22 (P9b): quando dvtela_visivel() esta ativo, dvtelaui.c ja desenha o cartao 720 px.
             !dvtela_visivel() &&
             // A CINEMA (#205) esta no lugar do cartao.
             !abrecine_cinema(&cine)) {
    { PlrIlhaPedido pd;
      abrindoAtualizar(agora);
      memset(&pd, 0, sizeof pd);
      pd.semFim = 1;
      pd.centro = 1;   // cartao no meio da tela, sem relogio no corpo (P6c-D 680 px)
      pd.modal = 2;    // $glass-modal nos dois materiais (opaco no Solido)
      pd.ancoraTopo = 1;
      pd.w = 680.0f; pd.h = alturaCarregando();
      pd.topoPersonalizado = (NV_VTELA_H - pd.h) * 0.5f - 32.0f * abrindoT;   // F11-19: 32 px acima do centro
      pd.corpo = corpoCarregando;
      plrilha_pedir(&pd);
      if (ajustes_relogio_ligado()) plrilha_relogio_p0(entrada); }
  }
  // M11b: rebuffer (anti-pisca 600 ms, min 400 ms, handoff limpo 180 ms -> M11a).
  if (rebufAnim > 0.01f && !recuperando && !ehCanal() && !saindo) {
    ESCALA_INI();
    plrui_anel_rebuffer(NV_VTELA_W * 0.5f, NV_VTELA_H * 0.5f, agora, entrada * rebufAnim);
    ESCALA_FIM();
  }
#ifdef NV_PLAYER_DEBUG
  if (getenv("NUVIO_TESTE_ERRO") && SDL_GetTicks() > 18000) { erroFonte = 1; pausao_activity(); tentativaN = 2; tentativaM = 5; if (!erroTitulo[0]) { snprintf(erroTitulo, sizeof erroTitulo, "%s", i18n("O servidor da fonte recusou o link.")); snprintf(erroDica, sizeof erroDica, "%s", i18n("Abra Fontes para escolher outra opção ou recarregar.")); } }   // captura
#endif
  if (erroFonte && ehCanal() && !canallista_aberta()) {
#ifdef NV_TOUCH_UI
    avToquePreparar(1);
#endif
    aovivo_erro_desenhar(itemCanal.titulo, itemCanal.poster, erroTitulo, erroDica, entrada);
  } else if (durDivDialogo && !erroFonte && !ehCanal() && !addonguia_aberto()) {
    PlrIlhaPedido pd;
    unsigned veuTok = ajustes_vidro() ? NV_C_VEU_PERGUNTA_VIDRO : NV_C_VEU_TELA_SOLIDO;
    gfx_cor(tela, 0, 0, 0, 0, GFX_TOK_A(veuTok) * entrada);
    memset(&pd, 0, sizeof pd);
    pd.icone = "aj_triangle-alert"; pd.corIcone = 1;
    pd.texto = i18n("Duração diferente do catálogo");
    pd.w = 660.0f; pd.h = 216.0f;
    pd.corpo = corpoDurDiv; pd.modal = 1; pd.video = 1;
    plrilha_pedir(&pd);
  } else if ((outroCorteNaTela() || outroCorteAnim > 0.01f) && !erroFonte && !ehCanal()) {
    PlrIlhaPedido pd;
    veuPergunta(ajustes_vidro() ? NV_C_VEU_PERGUNTA_VIDRO : NV_C_VEU_TELA_SOLIDO, entrada * outroCorteAnim);
    if (outroCorteNaTela()) {
      memset(&pd, 0, sizeof pd);
      pd.icone = "aj_triangle-alert"; pd.corIcone = 1;
      pd.texto = i18n("Só resta outro corte");
      pd.w = 660.0f; pd.h = alturaOutroCorte(660.0f);
      pd.corpo = corpoOutroCorte; pd.modal = 1; pd.video = 1;
      plrilha_pedir(&pd);
    }
  } else if ((erroFonte || erroAnim > 0.01f) && !ehCanal() && !addonguia_aberto()) {
    // F11-24 (P6a): Pergunta central W1WJJ (840 px, y383, #181A1F Solido / $glass-modal Vidro).
    PlrIlhaPedido pd;
    unsigned veuTok = ajustes_vidro() ? NV_C_VEU_PERGUNTA_VIDRO : NV_C_VEU_TELA_SOLIDO;
    float w = erroLargura(), h = alturaErro();
    float ea = erroAnimAtivo ? erroAnim : 1.0f;
    veuPergunta(veuTok, entrada * ea);
    if (erroFonte) {
      memset(&pd, 0, sizeof pd);
      pd.centro = 1;
      pd.modal = 1;
      pd.w = w; pd.h = h;
      pd.destino = (GfxRect){ (NV_VTELA_W - w) * 0.5f, (NV_VTELA_H - h) * 0.5f, w, h };
      pd.corpo = corpoErro;
      plrilha_pedir(&pd);
    }
  } else if ((retomarDialogo || retomarAnim > 0.01f) && !ehCanal() && !addonguia_aberto()) {
    // F11-25 (P8): Pergunta "Retomar" W1WJJ (840 px, y398, #181A1F Solido / $glass-modal Vidro).
    PlrIlhaPedido pd;
    unsigned veuTok = ajustes_vidro() ? NV_C_VEU_PERGUNTA_VIDRO : NV_C_VEU_TELA_SOLIDO;
    float w = pgtLigada() ? PGT_W : telefoneui_largura(840, NV_VTELA_W, 96), h = alturaRetomar();
    float ra = retomarAnimAtivo ? retomarAnim : 1.0f;
    veuPergunta(veuTok, entrada * ra);
    if (retomarDialogo) {
      memset(&pd, 0, sizeof pd);
      pd.centro = 1;
      pd.modal = 1;
      pd.w = w; pd.h = h;
      pd.destino = (GfxRect){ (NV_VTELA_W - w) * 0.5f, (NV_VTELA_H - h) * 0.5f, w, h };
      pd.corpo = corpoRetomar;
      plrilha_pedir(&pd);
    }
  }

  if (contribDialogo && !ehCanal() && !addonguia_aberto()) {
    PlrIlhaPedido pd;
    unsigned veuTok = ajustes_vidro() ? NV_C_VEU_PERGUNTA_VIDRO : NV_C_VEU_TELA_SOLIDO;
    float w = telefoneui_largura(840, NV_VTELA_W, 96), h = alturaContrib();
    gfx_cor(tela, 0, 0, 0, 0, GFX_TOK_A(veuTok) * entrada);
    memset(&pd, 0, sizeof pd);
    pd.centro = 1;
    pd.modal = 1;
    pd.w = w;
    pd.h = h;
    pd.destino = (GfxRect){ (NV_VTELA_W - w) * 0.5f, 398.0f + (NV_VTELA_H - NV_LAYOUT_REAL_H) * 0.5f, w, h };
    pd.corpo = corpoContrib;
    plrilha_pedir(&pd);
  }

  if (nesteAberto && (epT != nesteT || epE != nesteE || !aberto || saindo)) nesteAberto = 0;
  if (nesteAberto) {
    PlrIlhaPedido pd;
    NesteElenco nel;
    NesteEstado nst;
    const CatItem *c = item();
    snprintf(nesteImdb, sizeof nesteImdb, "%s", c ? c->imdb : "");
    neste_pedir(nesteImdb, nesteT, nesteE);
    nst = neste_estado(nesteImdb, nesteT, nesteE, &nel);
    memset(&pd, 0, sizeof pd);
    pd.icone = "pl_users"; pd.texto = i18n("Neste episódio");
    pd.semFim = 1; pd.aberta = 1; pd.video = 1;
    pd.w = 640.0f;
    pd.h = (nst == NESTE_PRONTO && nel.n > 0) ? (36.0f + 34.0f * (float)nel.n) : 76.0f;
    pd.corpo = corpoNeste;
    if (mtvLigado()) { if (pes1.on) mtvPedido(&pd, pes1.p.personagem[0] ? pes1.p.personagem : pes1.p.nome, pes1Altura(), corpoPessoaTv); else mtvPedido(&pd, mtvTitulo("Neste episódio", linhaEp), nesteTvAltura(), corpoNesteTv); }
    plrilha_pedir(&pd);
  }
  perdiColher();
  if (perdiAberto && (perdiCartaoSessao != perdiSessao || strcmp(perdiImdbAtual(), perdiImdb) ||
                      epT != perdiT || epE != perdiE || !aberto || saindo)) perdiFechar();
  if (perdiAberto) {
    PlrIlhaPedido pd;
    memset(&pd, 0, sizeof pd);
    pd.icone = "aj_sparkles"; pd.texto = i18n("O que eu perdi?");
    pd.direita = perdiAte;
    pd.semFim = 1; pd.aberta = 1; pd.video = 1;
    pd.w = PERDI_UI_W; pd.h = perdiAltura(); pd.corpo = corpoPerdi;
    if (mtvLigado()) mtvPedido(&pd, mtvTitulo("O que eu perdi?", linhaEp), perdiTvAltura(), corpoPerdiTv);
    plrilha_pedir(&pd);
  }
  { const CatItem *cc = item();
    const char *imdbAtual = cc ? cc->imdb : "";
    if (cenasAberto && (ehCanal() || strcmp(imdbAtual, cenasImdb) || epT != cenasT || epE != cenasE || !aberto || saindo))
      cenasAberto = 0; }
  if (cenasAberto) {
    PlrIlhaPedido pd;
    int nc = cenasDoTituloAtual(NULL, 0);
    if (nc <= 0) cenasAberto = 0;
    else {
      memset(&pd, 0, sizeof pd);
      pd.icone = "pl_bookmark"; pd.texto = i18n("Cenas marcadas");
      if (nc > CENAS_VISIVEIS) {
        snprintf(cenasSubDir, sizeof cenasSubDir, "%d / %d", cenasSel + 1, nc);
        pd.direita = cenasSubDir;
      }
      pd.semFim = 1; pd.aberta = 1; pd.video = 1;
      pd.w = CENAS_UI_W; pd.h = cenasAltura(); pd.corpo = corpoCenas;
      if (mtvLigado()) { char q[12]; snprintf(q, sizeof q, "%d", nc); mtvPedido(&pd, mtvTitulo("Cenas marcadas", q), cenasTvAltura(), corpoCenasTv); }
      plrilha_pedir(&pd);
    }
  }

  // --- avisos do player: a PILULA DA ILHA que abre (plrilha.h) --------------
  // Era uma pilula de 128 px cheia de acento no meio da tela (o acento como
  // decoracao). Agora o aviso abre a pilula do canto para 64, com o icone do
  // tipo e a frase curta antes da hora — o mesmo lugar e material da ilha do
  // relogio fora do player. A proporcao leva tambem os pontos do ciclo: a
  // posicao do modo entre os disponiveis, para saber quantas vezes apertar.
  // Desenhado ANTES do corte por `a`: a tecla de proporcao funciona com os
  // controles escondidos, e o aviso e a unica confirmacao da troca.
  if (aspIlha.ativa || toastAte > agora) {
    PlrIlhaPedido pd;
    char previa[192];
    memset(&pd, 0, sizeof pd);
    pd.aberta = 1; pd.semFim = 1;
    if (toastTexto[0]) {
      pd.texto = toastTexto;
      pd.icone = toastIcone[0] ? toastIcone : "aj_info";
      pd.corIcone = toastCor;
      if (durFonteAcaoAte == toastAte) {
        pd.w = 1000; pd.h = 88; pd.corpo = corpoDurFonte; pd.video = 1;
      }
    } else {
      int m, n = 0, k = 0, modo = aspectoVideo();
      for (m = 0; m < PLR_ASP_N; m++) if (modoDisponivel(m)) { if (m == modo) k = n; n++; }
      pd.texto = i18n(player_aspecto_rotulo(modo));
      if (aspIlha.ativa) {
        snprintf(previa, sizeof previa, "‹ %s ›   ·   %s", pd.texto, i18n("OK escolhe  ·  Voltar cancela"));
        pd.texto = previa;
        pd.ponteiroOk = opnAspectoClique;
      }
      pd.icone = "pl_ratio";
      pd.pontos = n > 1 ? n : 0; pd.ponto = k;
    }
    plrilha_pedir(&pd);
  } else if (desfazerNoAr(agora)) {
    PlrIlhaPedido pd;
    char t[32];
    memset(&pd, 0, sizeof pd);
    plrui_tempo(t, sizeof t, desfazer.ponto);
    snprintf(desfazerTexto, sizeof desfazerTexto, desfazer.daqui > 0.0 ?
             i18n("Continuando de %s, de outro aparelho") : i18n("Continuando de %s"), t);
    pd.aberta = 1; pd.semFim = 1; pd.video = 1;
    pd.texto = desfazerTexto;
    pd.w = 1000; pd.h = 88; pd.corpo = corpoDesfazer;
    pd.fixaDireita = 1;
    plrilha_pedir(&pd);
  }

  // ANTES do corte por `a`: desenha-lo depois do `return` de "tocando limpo"
  // faria dele um painel que so aparece quando ja ha barra na tela.
  //
  // CAMADA DE TELA CHEIA: o painel de pausa cobre o quadro inteiro (veu de ponta
  // a ponta, selo no alto, ficha na margem inferior, barra na borda) e por isso
  // nao depende mais de onde o player desenha os controles — que saem de cena
  // enquanto ele esta de pe. Ver pausao.h.
  // P-12: em Assistir Juntos compoe video + P3 Filme (semIlha=1) + Ilha N05.
  // P-13: com Opcoes aberta na sessao F10, oculta controles do P3 preservando
  // posicao/titulo e entregando o relogio unico a Folha.
  if (!(juntos_no_player() && opcoesAberta())) {
    PausaoCena cena;
    float marcas[16];
    int totalCenas = 0, perto = 0, nMarcas = 0;
    memset(&cena, 0, sizeof cena);
    cena.pos = posSeg; cena.dur = ehCanal() ? 0.0f : duracaoSeg;
    corFocoPlayer(&cena.fr, &cena.fg, &cena.fb);
    if (!ehCanal() && ajustes_marcar_cena()) {
      double pOff = 0.0, pTot = 0.0;
      int pFilme = barraFilme(&pOff, &pTot);
      nMarcas = cenasMarcasBarra(marcas, 16, pFilme ? pOff : 0.0, (double)duracaoSeg, &totalCenas, &perto);
    }
    cena.temAviso = (toastAte > agora) || desfazerNoAr(agora) || perdiAberto || nesteAberto || cenasAberto;
    cena.temPerdi = !ehCanal() && ajustes_perdi();
    cena.temMarcar = !ehCanal() && ajustes_marcar_cena();
    cena.cenaMarcada = perto;
    cena.nCenas = totalCenas;
    cena.marcas = marcas;
    cena.nMarcas = nMarcas;
    cena.engasgos = ehCanal() ? 0 : engasgosRecentes(agora);
    cena.engasgosMin = (int)(PLR_ENGASGO_JANELA_MS / 60000u);
    cena.barra = ehCanal() || osdNovo() ? NULL : barraPausa;
    cena.semIlha = juntos_no_player();
    pausao_definir_sem_ilha(cena.semIlha);
    float opacidade = gfx_opacidade_grupo;
    gfx_opacidade_grupo *= 1 - mtv.cobrePausa;
    pausao_desenhar(agora, &cena);
    if (osdNovo()) osdnTrilhoPausa(agora, pausao_alfa_barra());
    gfx_opacidade_grupo = opacidade;
    if (mtvAberta()) ponteiro_camada();
  }

  // O PAINEL DE POS-REPRODUCAO DESENHA AQUI, e o lugar importa.
  //
  // Ele estava no FIM desta funcao, depois do `return` de "tocando limpo" logo
  // abaixo. Enquanto ele nao mexia nos controles, tudo bem — havia barra na
  // tela, `a` era alto e o return nao disparava. Quando ele passou a recolher
  // os controles para ocupar o rodape sozinho, passou a se apagar: `a` caia a
  // zero, a funcao voltava antes da ultima linha e o painel nunca era
  // desenhado. O video encolhia (isso mora em player_atualizar) e o que sobrava
  // era tela preta — os dois sintomas relatados, o "pisca e nao aparece" ao
  // abrir pelo botao e o "diminuiu mas ficou tudo preto" nos creditos, eram
  // este mesmo return.
  //
  // Os dois paineis de creditos sao overlays sobre o video inteiro.
  posplay_desenhar(agora, NV_VTELA_H - PLR_PAD_Y);   // camada ampliada: tela virtual
  partescartao_desenhar(agora);
  // F11-28 (P5c): reacao.c desenha o veu unico (45% Vidro / 42% Solido) e a folha 640 px da Ilha;
  // sem veus duplicados aqui para manter <= 1 passagem de veu e P5b escurecido a 55%.
  { float base = posplay_visivel() ? posplay_topo(NV_VTELA_H) : NV_VTELA_H - 96.0f;
    reacao_desenhar(agora, base); }

  // GUIA PARENTAL, canto superior esquerdo (.player-parental-guide).
  //
  // MOVIDO PARA ANTES DO RETORNO DE "TOCANDO LIMPO" (issue #31, "it needs me
  // to toggle the player menu to see it"). Este bloco inteiro morava depois
  // do `if (a <= 0.005f) return;` abaixo — o MESMO retorno que ja tinha
  // prendido o painel de pos-reproducao (ver o comentario dele, logo acima).
  // `a` e o alpha da OSD (anim * entrada) e cai a zero assim que os controles
  // terminam de sumir, poucos segundos depois de abrir o titulo; a guia usa
  // seu PROPRIO relogio (pgDesde/entrada/saida, nada de `anim`) mas dependia
  // do mesmo `return` antecipado so por estar depois dele no arquivo. Sem
  // mexer no menu a OSD nunca fica de pe por tempo nenhum e a funcao nunca
  // chegava a esta linha; abrir e fechar o menu uma vez bastava para o `a`
  // ficar alto o suficiente numa passada e o painel finalmente desenhar. Os
  // diagnosticos `[pg] abriu`/`[pg] derrubado` (abaixo) continuavam mudos
  // porque pgDesde so e escrito aqui dentro — a funcao nunca alcancava esta
  // linha para escrever nada.
  //
  // Aqui havia um selo de classificacao com o GENERO do titulo ao lado, que
  // nao existe no app web — genero nao e advertencia de conteudo, e "Drama"
  // dentro de um selo laranja se le como aviso. O web mostra ate cinco linhas
  // "Categoria · Gravidade" vindas do guia parental do IMDb, com uma barra
  // vertical de 6px na cor de destaque encostada a esquerda.
  //
  //   .player-parental-guide  left 64, top 48
  //   .player-parental-line   6 de largura, raio 3, altura = a da lista
  //   .player-parental-list   padding-left 20, gap 4
  //   .player-parental-item   36 de altura
  //   rotulo 22/600 branco 85% · separador 22/400 branco 40% ·
  //   gravidade 22/400 branco 50%
  //
  // TEMPO PROPRIO, e nao o alpha do OSD. Esta guia e um AVISO DE ABERTURA: diz
  // o que o filme contem antes de a cena comecar a valer. Presa ao OSD ela
  // reaparecia toda vez que o dono mexia no controle, no meio do filme, quando
  // a informacao ja nao serve para nada — "ele deveria so aparecer animado no
  // inicio do filme e depois nao deveria aparecer mais".
  //
  // Na abertura Cinema a guia pode entrar assim que chegam os dados.
  // A janela de admissao tardia continua contando da primeira imagem. Depois
  // disso nao volta nesta reproducao.
  {
    // Ajustes > Reproducao > Classificacao no player: desligada, nada da guia sobe.
    int np = ajustes_classif_player() && !ehCanal() ? parental_n() : 0;
    // A JANELA COMECA QUANDO A RESPOSTA CHEGA, e nao no primeiro quadro.
    //
    // Era `tg < PG_SEG_TOTAL`, com tg contado do primeiro quadro: sete
    // segundos. A consulta a api.tiffara.com tem timeout de OITO. Numa rede
    // comum ela chega depois de a janela ter fechado, e os selos nunca
    // aparecem — sem erro, sem nada na tela. E a metade lenta do relato do
    // rawldon (#31): "sometimes the badges appear correctly, but most of the
    // time they are missing". A outra metade era o pedido descartado quando
    // outro estava em voo (ver parental.c).
    //
    // O teto de PG_LIMITE_SEG segura a intencao original: isto e um aviso do
    // COMECO do filme. Se a resposta demorar mais do que isso, quem esta
    // assistindo ja passou do ponto em que um aviso faz sentido, e ele nao
    // entra mais.
    Uint32 decorridoMs = inicioImagem ? (Uint32)(agora - inicioImagem) : 0u;
    int guiaCinema = !ehCanal() && cine.viva && abrecine_cinema(&cine) && !dvtela_visivel();
    if (!saindo && !erroFonte && !retomarDialogo && (inicioImagem || guiaCinema) &&
        !pgDesde && plrguia_admitir(decorridoMs, np)) {
      pgDesde = agora;
      printf("[pg] abriu: %d selos, %.1fs depois da imagem\n", np, (float)decorridoMs / 1000.0f);
      fflush(stdout);
    }
    if (np < 1 && pgDesde) {
      printf("[pg] derrubado: a guia zerou com o painel no ar (%.1fs de %.1f)\n",
             (float)(agora - pgDesde) / 1000.0f, (float)PLRGUIA_JANELA_MS / 1000.0f);
      fflush(stdout);
    }
    if (np < 1) pgDesde = 0;
    if (!saindo && !erroFonte && !retomarDialogo && np > 0 && pgDesde && plrguia_ativa((Uint32)(agora - pgDesde))) {
      float tg = (float)(agora - pgDesde) / 1000.0f;
      // NASCE DA ILHA DO RELOGIO (plrguia.c): a pilula cresce ate o corpo com
      // as linhas e volta a hora quando a janela fecha. Ordinary notices wait.
      { const CatItem *ci = item();
        plrguia_pedir(tg, anim, ci ? ci->classificacao : ""); }
    }
  }

  // O "termina as" da pilula vale tambem sem o OSD (a ilha crescida das
  // faixas, os avisos): o tempo que falta e dado a ilha a cada quadro.
  // #202: "termina as" em tempo de RELOGIO: a 1,5x o resto do arquivo passa
  // em 2/3 do tempo. A ilha tambem mostra a velocidade quando nao e 1x.
  plrilha_relogio(0.0f, ehCanal() ? -1.0 : vel_tempo_real((double)(duracaoSeg - posSeg), velMed.efetiva));
  // P6c-D e P9a/b mantem o relogio no canto durante a abertura.
  // Com o filme tocando e os controles escondidos fica so o video, sem relogio
  // (dono, 22/12/2026; substitui o repouso da F11-01). A hora volta com o OSD.
  if (!ehCanal() && (dvtela_visivel() || (player_carregando() && !recuperando && cine.detalhada && cine.viva)) &&
      !erroFonte && !retomarDialogo && !saindo &&
      !pausao_visivel() && !posplay_visivel() && !reacao_visivel() &&
      !(skipAnim > 0.01f && !visivel) &&
      !(rebufAnim > 0.01f && !visivel) &&
      !opcoesAberta() && !central_aberta() && ajustes_relogio_ligado())
    plrilha_relogio_p0(entrada);
  if (!ehCanal() && (opcoesAberta() || juntosui_suprime_plrilha_player() ||
      (pausao_visivel() && !mtvAberta() && (pausao_sem_ilha() || !ajustes_relogio_ligado()) && !juntos_no_player())))
    plrilha_suprimir_quadro();
  plrilha_velocidade(ehCanal() ? VEL_NORMAL : velMed.efetiva);
  { const CatItem *ct = item(); plrilha_titulo(ct ? ct->titulo : NULL); }
  float a = anim * entrada;
  { float fa = stream_folha_anim(), fx = faixas_anim(), fe = episodios_anim();
    float cob = fa > fx ? fa : fx;
    if (fe > cob) cob = fe;
    if (opcoesAberta()) {
      float opCob = anim_clamp(opcoesVeuA(), 0.0f, 1.0f);
      if (opCob > cob) cob = opCob;
    }
    if (central_aberta()) cob = 1.0f;
    cob = anim_clamp(cob, 0.0f, 1.0f);
    // Atras de P4a/P4c/Fontes/P1b o OSD zera POR INTEIRO: nada do rodape (barra,
    // tempo, botoes) vaza como fantasma por baixo da folha.
    if (cob >= 0.98f) a = 0.0f;
    else a *= 1.0f - cob; }
  // O que NAO e barra nem tempo (titulo, meta, botoes, relogio, selos, veu de
  // cima) segue `ac`: some na busca so com a barra (#128).
  float ac = a * cheio;
  if (ponteiroNoTransporte())
    ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, ponteiroAcordar, ponteiroPlayPause, 0, 0);
  // O botao de pular fica POR CIMA dos degrades e dos controles: desenhado
  // antes deles, o veu de 400px do rodape o afogava assim que a barra subia —
  // era o "aparece e some" do relato. Sem controles ele e a unica coisa na tela.
  // CANAL AO VIVO: banner do zapping (sobrepoe tudo enquanto a troca espera o
  // debounce) e o OSD proprio no lugar dos controles de filme.
  if (ehCanal()) {
    if (ltv_dig_ativo(&digitosCanal)) {
      CatItem alvo;
      char fonte[64], sp[2 * LTV_DIG_MAX + 2];
      const char *d = digitosCanal.d;
      size_t i, u = 0;
      for (i = 0; d[i] && u + 2 < sizeof sp; i++) { sp[u++] = d[i]; if (d[i + 1]) sp[u++] = ' '; }
      sp[u] = 0;
      int achou = guia_numero_canal(atoi(d), &alvo, fonte, sizeof fonte, 0) != 0;
      aovivo_numero_contexto(achou ? alvo.poster : NULL,
                             1.0f - (float)(Sint32)(agora - digitosCanal.desde) / (float)LTV_DIG_MS);
      aovivo_numero_desenhar(sp, achou ? alvo.titulo : NULL, achou ? fonte : "", entrada);
    }
    if (avZapSalto() && bannerAV > 0.004f) {
      CatItem alvo;
      AoVivoBanner bn;
      EpgProg ep;
      char ag[160] = "";
      int num = 0;
      if (guia_zap_ver(player_id_canal(), avZapSalto(), &alvo)) {
        if (guia_programa_agora(alvo.imdb, time(NULL), &ep) && ep.titulo)
          snprintf(ag, sizeof ag, "%s", ep.titulo);
        guia_info_canal(alvo.imdb, &num, NULL, NULL, 0);
        bn.nome = alvo.titulo; bn.logo = alvo.poster; bn.agoraTit = ag;
        bn.numero = num; bn.salto = avZapSalto();
        aovivo_banner_desenhar(&bn, entrada);
      }
    }
    aovivo_troca_fechar(entrada);
    if (canallista_aberta()) {   // a lista no lugar do OSD; a hora fica
      desenharLegendaExterna();
      plrilha_relogio(1.0f, -1.0);
      return;
    }
    if (a > 0.005f && !erroFonte) {
      // static: a ilha chama o corpo das Informacoes em plrilha_desenhar,
      // depois desta funcao, e enquanto encolhe (aovivo.h).
      static AoVivoOsd o;
      desenharLegendaExterna();
      if (!avZapSalto()) {
        avMontarOsd(&o);
#ifdef NV_TOUCH_UI
        avToquePreparar(0);
#endif
        aovivo_osd_desenhar(&o, a);
        // A HORA E A ILHA DO PLAYER, como no filme: Fontes, Audio, Legendas
        // e Informacoes crescem dela (o OSD do canal tinha pilula propria).
        plrilha_relogio(a, -1.0);
        if (o.infoAberta && o.nInfo > 0) {
          PlrIlhaPedido pd;
          memset(&pd, 0, sizeof pd);
          pd.icone = "pl_info"; pd.texto = i18n("Informações"); pd.semFim = 1;
          pd.w = 600.0f; pd.h = aovivo_info_altura(&o);
          pd.corpo = aovivo_info_corpo; pd.u = &o;
          plrilha_pedir(&pd);
        }
      }
    } else {
      desenharLegendaExterna();
    }
    return;
  }
  if (a <= 0.005f) {
    desenharLegendaExterna();
    desenharAcoesEpisodio();
#if defined(NV_WEBOS) || defined(NV_HTTP_BUFFER_DIAG)
    ramoverlay_desenhar(agora, ajustes_ram_overlay());
#endif
    /* P-17: anel de carga 500 ms em volta do avatar na Ilha do player. */
    if (juntos_no_player() && !opcoesAberta()) {
      double ringA = 0.0;
      double ringFill = juntosui_anel_carga_player(0u, &ringA);
      if (ringFill > 0.001 && ringA > 0.001) {
        ESCALA_INI();
        GfxRect anel = { 1810.0f + NV_VTELA_W - NV_LAYOUT_REAL_W + REL_MARGEM_D - REL_MARGEM_D / gfx_escala_txt(),
                         REL_TOPO / gfx_escala_txt() + 6.0f, 44.0f, 44.0f };
        gfx_anel(anel, 0.5f, 3.0f, GFX_TOK_RGB(NV_C_GLASS_DIVIDER),
                 GFX_TOK_A(NV_C_GLASS_DIVIDER) * (float)ringA * entrada);
        gfx_arco(anel, 3.0f, 0.0f, (float)ringFill,
                 GFX_TOK_RGB(NV_C_TEXT_PRIMARY), (float)ringA * entrada);
        ESCALA_FIM();
      }
    }
    opcoesDesenhar(agora);
    return;
  }

  // Single bottom edge veil (300 px solo-bar -> 520 px OSD), zero top veil.
  if (osdNovo()) { ESCALA_INI(); osdnVeus(a); ESCALA_FIM(); }
  else
  // The pause panel has its own edge veil: during M5 they cross, never stack.
  { ESCALA_INI();
    float av = a * (1.0f - pausao_anim_alfa());
    float expandido = fmaxf(cheio, fmaxf(seekAnim, capAnim));
    float vh = 300.0f + 220.0f * expandido + 100.0f * capAnim;
    float baseA = ajustes_vidro() ? (0.60f + 0.25f * expandido) : (0.66f + 0.22f * expandido);
    plrVeuBase(NV_VTELA_W, NV_VTELA_H, vh, 0, 0.45f, 0.55f * av, baseA * av);
    ESCALA_FIM(); }

  desenharLegendaExterna();
  desenharOsd(agora, a, ac, c);
#if defined(NV_WEBOS) || defined(NV_HTTP_BUFFER_DIAG)
  ramoverlay_desenhar(agora, ajustes_ram_overlay());
#endif
  if (juntos_no_player() && !opcoesAberta()) {
    double ringA = 0.0;
    double ringFill = juntosui_anel_carga_player(0u, &ringA);
    if (ringFill > 0.001 && ringA > 0.001) {
      ESCALA_INI();
      GfxRect anel = { 1810.0f + NV_VTELA_W - NV_LAYOUT_REAL_W + REL_MARGEM_D - REL_MARGEM_D / gfx_escala_txt(),
                         REL_TOPO / gfx_escala_txt() + 6.0f, 44.0f, 44.0f };
      gfx_anel(anel, 0.5f, 3.0f, GFX_TOK_RGB(NV_C_GLASS_DIVIDER),
               GFX_TOK_A(NV_C_GLASS_DIVIDER) * (float)ringA * entrada);
      gfx_arco(anel, 3.0f, 0.0f, (float)ringFill,
               GFX_TOK_RGB(NV_C_TEXT_PRIMARY), (float)ringA * entrada);
      ESCALA_FIM();
    }
  }
  opcoesDesenhar(agora);
}

// O CORPO DO OSD (barra, titulo, Seekr, botoes, tempo, selos e o botao de
// pular), na camada ampliada: tudo aqui mede pela tela virtual.
#if defined(NV_WEBOS) || defined(NV_HTTP_BUFFER_DIAG)
// Buffer data on the seek bar (Matis94): measured fill/capacity, range, time
// ahead and the session HTTP limit, right-aligned next to the bar like the upstream
// board. Text only, no fabricated counters; the number comes from the engine.
static void bufferDadosDesenhar(float direita, float y, float alpha) {
  if (!ajustes_buffer_dados()) return;
  char b[192];
  video_buffer_test_text(b, sizeof b);
  if (!b[0]) return;
  TxtLinha l = txt_linha(TXT_G19M, b, 210, 216, 225, 235);
  float width = fmaxf(1.0f, (direita - PLR_MARGEM) * 0.38f);
  if (l.w <= width) txt_desenhar_alpha(l, direita - l.w, y - l.h - 14.0f, alpha);
  else txt_bloco_dir(TXT_G19M, b, 210, 216, 225,
                     direita, y - (float)l.h * 2.0f - 14.0f, width,
                     1.0f, alpha, 2);
}
#endif
static void desenharOsdCorpo(Uint32 agora, float a, float ac, const CatItem *c);
static void desenharOsd(Uint32 agora, float a, float ac, const CatItem *c) {
  ESCALA_INI();
  desenharOsdCorpo(agora, a, ac, c);
  ESCALA_FIM();
}
// FILEIRA DE FORMATO ("4K · Dolby Vision · Atmos · Inglês 5.1", como no pedido
// #4141 do NuvioTV). Vem do FLUXO, nao de constante: selo que mente e pior que
// selo ausente, porque e nele que o dono confia para saber se pegou a versao
// boa. Dois ajustes do dono (Reproducao > Durante e depois): o ESTILO (Formato
// no player) e a POSICAO (embaixo do titulo, ao lado dele ou no canto de cima,
// do lado oposto ao da ilha da hora).
//   TEXTO  em negrito, solto; PILULA  pilulas da ilha do relogio (a mesma
//   medida, material e letra da hora e do "termina as"); MARCAS  todas as marcas
//   na arte branca de badges.h, o que o OSD sempre mostrou (o padrao, no canto); SELOS  os do pacote
//   configurado, como na folha de Fontes; DESLIGADO  sem a fileira.
// Depois das marcas, o idioma e os canais da faixa tocando. Devolve a altura (0
// = nada a mostrar) e, em `larg`, a largura; `medir` so faz a conta.
#define FORMATO_FIL_H 42.0f
#define FORMATO_PIL_H 56.0f   // PIL_H da ilha do relogio (plrilha.c)
typedef struct { int tipo; int g; const char *ic; FormatoMarca f; TxtLinha l; float w; } FmtPeca;   // tipo: 0 texto, 1 arte, 2 selos do pacote; g: grupo da pilula (0 resolucao, 1 video/som, 2 idioma); ic: simbolo pequeno antes do texto (pilula)
#define FMT_IC 24.0f       // o icone da ilha: 24 com 12 de folga
#define FMT_IC_GAP 12.0f
#define FMT_PIL_PAD 24.0f  // a margem de dentro da ilha
#define FMT_PIL_SEP 25.0f  // 12 + filete de 1 + 12, como entre a hora e o "termina as"
static void fmtPecaDesenhar(const FmtPeca *p, float x, float yy, float H, float mh, float a,
                            const char *txtPac, float wPac, float hPac) {
  if (p->ic) {
    gfx_icone((GfxRect){ x, yy + (H - FMT_IC) * 0.5f, FMT_IC, FMT_IC }, p->ic, 0.953f, 0.949f, 0.937f, a);
    x += FMT_IC + FMT_IC_GAP;
  }
  if (p->tipo == 0) txt_desenhar_alpha(p->l, x, yy + (H - (float)p->l.h) * 0.5f, a);
  else if (p->tipo == 2) stream_selos_medidos(txtPac, x, yy + (H - hPac) * 0.5f, wPac + 1.0f, hPac, 0.953f, a, 0);
  else {
    // "1080p": a perna do p entra na altura da arte e deixa os numeros acima da linha do texto.
    const char *nome = marca_formato_nome(p->f);
    size_t n = strlen(nome);
    float perna = n > 1 && nome[n - 1] == 'p' && nome[n - 2] == '0' ? 3.0f : 0.0f;
    marca_formato(p->f, x, yy + (H - mh) * 0.5f + perna, mh, 0.953f, 0.949f, 0.937f, a);
  }
}
// Resolucao e HDR do que toca, na ordem de leitura. Devolve quantas marcas pos em `selos`.
static int formatoImagem(FormatoMarca *selos) {
  int nSelos = 0;
  // Resolucao e HDR pela regra de selotoca.h (o que o pipeline MEDIU; onde a
  // plataforma nao mede HDR, o selo e o da FONTE e nunca Dolby Vision).
  { int r = selotoca_resolucao(video_largura(), video_altura()), mf = -1, hd;
#if defined(__EMSCRIPTEN__) || defined(NV_TPK)
    // AVPlay nao confirma HDR ativo: a regra recebe o selo da FONTE.
    const Stream *fonte = stream_item(stream_atual());
    if (fonte) mf = badges_fonte_hdr_marca(fonte->badges);
#endif
    // O strip so vale quando o DTS passa pelo conversor local: DTS nativo
    // nao perde HDR10+. video_dv_ativo idem (DV nao e HDR10+).
    { int de = video_dts_estado();
      if (mf == FMT_HDR10P && ajustes_hdr10p_strip() &&
          (de == VIDEO_DTS_PREPARANDO || de == VIDEO_DTS_CONVERTIDO || video_dv_ativo()))
        mf = FMT_HDR10; }
    hd = selotoca_hdr(video_hdr(), video_tem_dolby_vision(), mf);
    if (r >= 0) selos[nSelos++] = (FormatoMarca)r;
    if (hd >= 0) selos[nSelos++] = (FormatoMarca)hd; }
  return nSelos;
}
static int formatoMedido(FormatoMarca selos[5]) {
  int nSelos = formatoImagem(selos);
  if (video_tem_atmos())        selos[nSelos++] = FMT_ATMOS;
  int dts = marcaDtsAtual();
  if (dts >= 0) selos[nSelos++] = (FormatoMarca)dts;
  return nSelos;
}

static void metaAdicionar(char *linha, size_t cap, const char *campo) {
  size_t n = strlen(linha);
  if (campo && campo[0] && n < cap) snprintf(linha + n, cap - n, "%s%s", n ? " · " : "", campo);
}

// A barra e a folha de Opções identificam o mesmo episódio, mesmo sem nome.
static void rotuloEpisodioTV(char *ep, size_t n) {
  if (epE > 0) {
    const char *nome = strstr(linhaEp, " · ");
    snprintf(ep, n, i18n("T%d E%d"), epT, epE);
    if (nome) metaAdicionar(ep, n, nome + strlen(" · "));
  } else snprintf(ep, n, "%s", partesRotulo());
}

static float fileiraFormato(Uint32 agora, float x, float y, float ac, int medir, float *larg) {
  const float mh = 34.0f;
  const int estilo = ajustes_plr_formato(), pil = estilo == PLR_FMT_PILULA;
  const float gap = estilo == PLR_FMT_MARCAS ? 22.0f : 18.0f, H = pil ? FORMATO_PIL_H : FORMATO_FIL_H;
  FormatoMarca selos[5];
  FmtPeca p[8];
  int n = 0, i;
  float wPac = 0.0f, total = 0.0f;
  const float hPac = 30.0f;
  char txtPac[160] = "";
  if (larg) *larg = 0.0f;
  if (estilo == PLR_FMT_OFF) return 0.0f;
  int nSelos = formatoMedido(selos);
  const char *rotAudio = ehCanal() ? "" : rotuloAudioOsd();
  if (!nSelos && !rotAudio[0]) return 0.0f;
  // SELOS: os do pacote que o dono configurou (Ajustes > Selos), a mesma arte
  // da folha de Fontes, casados com o que foi MEDIDO (o codec da faixa entra
  // no casamento). Sem pacote, ou sem casar nada, cai no texto.
  if (estilo == PLR_FMT_SELOS && nSelos) {
    const VideoFaixa *fa = ehCanal() ? NULL : video_audio(video_audio_atual());
    const char *cod = fa ? audioinfo_codec(fa->codec) : "";
    for (i = 0; i < nSelos; i++) {
      size_t k = strlen(txtPac);
      snprintf(txtPac + k, sizeof txtPac - k, "%s%s", i ? " " : "", marca_formato_nome(selos[i]));
    }
    if (cod[0]) {
      size_t k = strlen(txtPac);
      snprintf(txtPac + k, sizeof txtPac - k, " %s%s", cod, fa && strstr(fa->rotulo, "Atmos") ? " Atmos" : "");
    }
    wPac = stream_selos_medidos(txtPac, 0.0f, 0.0f, 1200.0f, hPac, 0.953f, 1.0f, 1);
  }
  if (wPac > 0.0f) { p[n].tipo = 2; p[n].g = 1; p[n].ic = NULL; p[n].w = wPac; n++; }
  else for (i = 0; i < nSelos; i++, n++) {
    // MARCAS: todas as marcas na arte branca de badges.h, como o OSD sempre
    // mostrou (4K, HDR, Dolby Vision, Atmos, DTS).
    int arte = estilo == PLR_FMT_MARCAS;
    p[n].f = selos[i];
    p[n].tipo = arte;
    p[n].ic = NULL;
    p[n].g = (n == 0 && marca_resolucao(marca_formato_nome(selos[i])) >= 0) ? 0 : 1;
    if (arte) p[n].w = marca_formato_largura(selos[i], mh);
    else {
      const char *nome = marca_formato_nome(selos[i]);
      // Na pilula o simbolo da Dolby abre "Dolby Vision" e "Atmos" (o "Dolby" do
      // Atmos vira o proprio simbolo), como no pedido #4141.
      if (pil && (selos[i] == FMT_DV || selos[i] == FMT_ATMOS)) {
        p[n].ic = "marca_dolby";
        if (selos[i] == FMT_ATMOS) nome = "Atmos";
      }
      p[n].l = txt_linha(pil ? TXT_ILHA_NOME : TXT_G23B, nome, 243, 242, 239, 255);
      p[n].w = (float)p[n].l.w;
    }
    if (p[n].ic) p[n].w += FMT_IC + FMT_IC_GAP;
  }
  if (rotAudio[0]) {
    // Na pilula, o idioma tem o peso do "termina as": o segundo dado da ilha.
    p[n].tipo = 0; p[n].g = 2; p[n].ic = pil ? "aj_audio-lines" : NULL;
    p[n].l = pil ? txt_linha(TXT_G19M, rotAudio, 243, 242, 239, 153) : txt_linha(TXT_G22M, rotAudio, 243, 242, 239, 255);
    p[n].w = (float)p[n].l.w + (p[n].ic ? FMT_IC + FMT_IC_GAP : 0.0f); n++;
  }
  // LARGURA TOTAL (a conta que decide se cabe ao lado do titulo).
  if (pil) {
    int k = 0;
    while (k < n) {
      int g = p[k].g, m = k;
      float W = FMT_PIL_PAD * 2.0f;
      while (m < n && p[m].g == g) { W += p[m].w + (m > k ? FMT_PIL_SEP : 0.0f); m++; }
      total += (k > 0 ? (g == 2 ? 28.0f : 10.0f) : 0.0f) + W;
      k = m;
    }
  } else for (i = 0; i < n; i++) total += p[i].w + (i ? gap : 0.0f);
  if (larg) *larg = total;
  if (medir) return H;
  // ENTRADA ESCALONADA: o rasterizador faz poucas linhas por quadro e os
  // selos ja chegariam um a um; a curva assume a cadencia (90 ms, 10 px).
  // Conta de quando o OSD APARECEU, nao da ultima tecla: navegar nos
  // botoes ou no seek fazia os selos sumirem e voltarem a cada toque
  // (dono, 11/10). Quadro sem selos ha mais de 300 ms = OSD fechou.
  static Uint32 selosDesde, selosVisto;
  if (!selosVisto || agora - selosVisto > 300 || ac < 0.01f) selosDesde = agora;
  selosVisto = agora;
  int red = playerAnimReduzida();
  float t0 = (float)(agora - selosDesde) / 1000.0f;
#define ENTRADA(k) (red ? 1.0f : (1.0f - (1.0f - anim_clamp((t0 - (k) * 0.09f) / 0.26f, 0.0f, 1.0f)) * \
                                         (1.0f - anim_clamp((t0 - (k) * 0.09f) / 0.26f, 0.0f, 1.0f))))
  if (pil) {
    // PILULAS SEPARADAS, como no pedido #4141: [4K]  [Dolby Vision | Atmos]  |  [Inglês 5.1].
    // Cada grupo e uma pilula da ilha do relogio (mesmo material, 56 de altura,
    // margem de 24); dentro do grupo, o filete da ilha entre um dado e o outro.
    int k = 0;
    while (k < n) {
      int g = p[k].g, m = k;
      float W = FMT_PIL_PAD * 2.0f, eg = ENTRADA(k);
      while (m < n && p[m].g == g) { W += p[m].w + (m > k ? FMT_PIL_SEP : 0.0f); m++; }
      if (k > 0) {
        if (g == 2) {
          if (eg > 0.004f) plrui_sep(x + 13.0f, y + H * 0.5f + (1.0f - eg) * 10.0f, ac * eg);
          x += 28.0f;
        } else x += 10.0f;
      }
      if (eg > 0.004f)
        plrui_material_video((GfxRect){ x, y + (1.0f - eg) * 10.0f, W, H }, H * 0.5f, ac * eg);
      { float xi = x + FMT_PIL_PAD;
        for (i = k; i < m; i++) {
          float e = ENTRADA(i), yy = y + (1.0f - e) * 10.0f;
          if (i > k && e > 0.004f) plrui_sep(xi - 13.0f, yy + H * 0.5f, ac * e);
          if (e > 0.004f) fmtPecaDesenhar(&p[i], xi, yy, H, mh, ac * e, txtPac, wPac, hPac);
          xi += p[i].w + FMT_PIL_SEP;
        } }
      x += W; k = m;
    }
  } else {
    for (i = 0; i < n; i++) {
      float e = ENTRADA(i), yy = y + (1.0f - e) * 10.0f;
      if (e > 0.004f) fmtPecaDesenhar(&p[i], x, yy, H, mh, ac * e * 0.9f, txtPac, wPac, hPac);
      x += p[i].w + gap;
    }
  }
#undef ENTRADA
  return H;
}
// CAPITULOS NA BARRA (feat/mkv-chapter-segments). Com o ajuste ligado e dois ou
// mais capitulos: um risco fino em cada comeco de capitulo (as marcas de
// abertura/resumo/encerramento/pos-creditos sao as de plrui_barra, sempre), o
// nome do capitulo atual acima da barra, a direita, e — aberta pelo CIMA — a
// fileira de capitulos no lugar do titulo, ESQUERDA/DIREITA e OK.
// OK num capitulo (tecla, clique ou dedo): busca o comeco dele e fecha a fileira.
static void capituloPular(const MkvCap *c, int i) {
  double de = posSeg, alvo = c[i].inicio;
  posSeg = (float)alvo;
  if (scrubbing) {
    // The scrub ends AT the chapter: terminarSaltoEm makes the only seek (two in
    // a row are what webOS refuses with "seek Failure", #246).
    if (!scrubToque) recuarAutomatico(scrubInicio, alvo);
    terminarSaltoEm(1);
  } else {
    recuarAutomatico(de, alvo);
    if (comVideo) {
      legTempBusca(de, alvo);
      buscarUsuario(alvo);
    }
  }
  printf("[seg] capitulo %d \"%s\" em %.1fs\n", i, c[i].nome, alvo); fflush(stdout);
  capFoco = 0;
}

// PONTEIRO NA FILEIRA (Magic Remote da LG, dedo no Android Mobile). Os chips
// sao os mesmos da tecla: passar por cima foca (como ESQUERDA/DIREITA),
// clicar/tocar e o OK. Chip cortado na borda: o clique so o traz para dentro
// (como a seta faria), sem buscar — buscar um capitulo que nem se le inteiro
// seria um toque as cegas. `b` = 1 quando o chip estava inteiro no quadro.
static void ponteiroCapFocar(int i, int b) {
  (void)b;
  if (!capFoco) return;
  capSel = i; acordar();
}
static void ponteiroCapitulo(int i, int inteiro) {
  MkvCap c[MKV_MAX_CAPS];
  int n = capitulosDoArquivo(c, MKV_MAX_CAPS);
  acordar();
  if (!capFoco || i < 0 || i >= n) return;
  capSel = i;
  if (inteiro) capituloPular(c, i);
}
// O nome do capitulo acima da barra: clicar/tocar abre a fileira (o CIMA do
// controle). No Android Mobile e o unico jeito de abri-la — nao ha seta.
static void ponteiroAbrirCapitulos(int a, int b) {
  (void)a; (void)b;
  if (abrirCapitulos()) acordar();
}

// --- FOLHA OPCOES (Fluxo 11 P1b + Fluxo 10 P-13/P-18 Sua sala, Modal21P5 + #1032) ---
enum {
  OP_PROPORCAO = 0, OP_COMECAR, OP_NESTE, OP_PERDI, OP_CORRIGIR_MARCADOR,
  OP_MARCAR, OP_CENAS, OP_ESTAT, OP_PLAYINFO, OP_MAIS,
#ifdef NV_PLAYER_DEBUG
  OP_T_BOTOES, OP_T_VEU, OP_T_FOCO,
#endif
  OP_JUNTOS_CONVIDAR, OP_JUNTOS_COMECAR_SEM, OP_JUNTOS_REAGIR,
  OP_N
};

enum { OP_SEC_SALA = -1, OP_SEC_VIDEO = 0, OP_SEC_CENAS = 1, OP_SEC_TEC = 2 };

typedef struct { int id; int sec; const char *icone; const char *rotulo; } OpItemDef;
static const OpItemDef OP_DEFS[OP_N] = {
  { OP_PROPORCAO,          OP_SEC_VIDEO, "pl_ratio",              "Proporção" },
  { OP_COMECAR,            OP_SEC_VIDEO, "pl_rotate-ccw",         "Assistir do começo" },
  { OP_NESTE,              OP_SEC_VIDEO, "pl_users",              "Neste episódio" },
  { OP_PERDI,              OP_SEC_VIDEO, "aj_sparkles",           "O que eu perdi?" },
  { OP_CORRIGIR_MARCADOR,  OP_SEC_VIDEO, "aj_flag",               "Marcador errado" },
  { OP_MARCAR,             OP_SEC_CENAS, "pl_star",               "Marcar cena" },
  { OP_CENAS,              OP_SEC_CENAS, "pl_bookmark",           "Cenas marcadas" },
  { OP_ESTAT,              OP_SEC_TEC,   "aj_activity",           "Estatísticas na tela" },
  { OP_PLAYINFO,           OP_SEC_TEC,   "pl_info",               "Informações de reprodução" },
  { OP_MAIS,               OP_SEC_TEC,   "aj_sliders-horizontal", "Mais controles" },
#ifdef NV_PLAYER_DEBUG
  { OP_T_BOTOES, OP_SEC_TEC, "pl_layers",   "Desenho dos botões" },
  { OP_T_VEU,    OP_SEC_TEC, "aj_moon",     "Véu do player" },
  { OP_T_FOCO,   OP_SEC_TEC, "aj_contrast", "Estilo do foco" },
#endif
  { OP_JUNTOS_CONVIDAR,    OP_SEC_SALA,  "aj_user-plus",          "Chamar alguém" },
  { OP_JUNTOS_COMECAR_SEM, OP_SEC_SALA,  "aj_play",               "" },
  { OP_JUNTOS_REAGIR,      OP_SEC_SALA,  "aj_smile-plus",         "Reagir" },
};
#ifdef NV_PLAYER_DEBUG
static const char *osdnTesteValor(int veu);
static void osdnTesteCiclar(int veu);
#endif

static struct {
  Modal21P5 p5;
  OkGesto gesto;
  int foco;
  int focoId;
  int mostrarCorrecao;
  int n05Ativo;
  char n05Nome[64];
  float voltarT;
  int voltarAtivo;
  int voltarReduzida;
  float scroll;
  float scrollV;
  float scrollAlvo;
  GfxRect ultimoRect;
  int ultimoN;
  int ultimoItens[OP_N];
} opcoes;

static int opcoesAberta(void) { return opcoes.p5.estado != M21_FECHADO; }
// Fechando, a caixa acelera ate a origem; o veu da tela inteira sai por igual,
// senao a imagem clareava quase toda no ultimo quadro.
static float opcoesVeuA(void) {
  const Modal21P5 *m = &opcoes.p5;
  if (m->estado != M21_FECHANDO || m->reduzida || m->snapFechando || m->durMs <= 0.0f) return m->veuA;
  return m->revVeu * (1.0f - anim_clamp(m->tMs / m->durMs, 0.0f, 1.0f));
}

static void opcoesFecharAgora(void) {
  aspIlha.voltar = 0;
  if (aspIlha.ativa) {
    aspIlha.ativa = 0;
    if (aberto && !saindo && aspIlha.fonte == fonteAcaoGeracao) aplicarAspecto();
  }
  memset(&opcoes, 0, sizeof opcoes);
  opcoes.p5.estado = M21_FECHADO;
  opcoes.focoId = -1;
}

static int corrMarcadorAtivo(IntroAlvoAni *alvo, double *fimExibido) {
  double ini = 0.0, fim = 0.0, fimBruto = 0.0, fimMostrar = 0.0;
  int tipo = 0, arquivo = 0, fimArquivo = 0;
  IntroAlvoAni a;
  if (ehCanal() || !ajustes_intro_envio()) return 0;
  if (!intro_ativo_contrib(posSeg, &ini, &fim, &tipo, &arquivo, &fimArquivo, &fimBruto, &a) ||
      !a.skipId[0]) return 0;
  fimMostrar = a.fim > a.inicio ? a.fim : a.fimPulo > a.inicio ? a.fimPulo : duracaoSeg;
  if (!(fimMostrar > a.inicio)) return 0;
  if (alvo) *alvo = a;
  if (fimExibido) *fimExibido = fimMostrar;
  return 1;
}
static void corrMarcadorAbrir(void) {
  IntroAlvoAni a;
  double fimMostrar = 0.0;
  if (!corrMarcadorAtivo(&a, &fimMostrar) || contribDialogo) return;
  memset(&contribPend, 0, sizeof contribPend);
  contribPend.tipo = a.tipo;
  contribPend.iniMs = (int)(a.inicio * 1000.0);
  contribPend.fimMs = (int)(fimMostrar * 1000.0);
  contribAlvo = a;
  contribModo = CONTRIB_MODO_VOTO;
  contribPerfilVoto = perfis_ativo();
  contribIdentidadeVoto = perfis_identidade_geracao();
  contribDialogo = 1;
  contribBotao = 1;   // cancelar continua sendo o foco seguro
  contribDesde = SDL_GetTicks();
}

static int opcoesItensVisiveis(int out[OP_N]) {
  int n = 0;
  int serie = transporteSerie();
  int emSala = !ehCanal() && juntos_no_player();
  opcoes.n05Ativo = 0;
  opcoes.n05Nome[0] = '\0';
  if (emSala) {
    uint64_t n05Seg = 0u;
    char qid[96] = "", qnome[64] = "";
    int n05 = juntos_n05_estado(nv_ticks64(), &n05Seg, qid, sizeof qid, qnome, sizeof qnome);
    out[n++] = OP_JUNTOS_CONVIDAR;
    if (n05 && n05Seg > 0u) {
      opcoes.n05Ativo = 1;
      snprintf(opcoes.n05Nome, sizeof opcoes.n05Nome, "%s", qnome);
      out[n++] = OP_JUNTOS_COMECAR_SEM;
    }
    out[n++] = OP_JUNTOS_REAGIR;
  }
  for (int i = 0; i <= OP_MAIS; i++) {
    int id = OP_DEFS[i].id;
    if (id == OP_NESTE && !serie) continue;
    if (id == OP_PERDI && (ehCanal() || !ajustes_perdi())) continue;
    if ((id == OP_MARCAR || id == OP_CENAS) && (ehCanal() || !ajustes_marcar_cena())) continue;
    if (id == OP_CORRIGIR_MARCADOR &&
        !(osdNovo() && opcoesAberta() ? opcoes.mostrarCorrecao : corrMarcadorAtivo(NULL, NULL))) continue;
    out[n++] = id;
  }
  return n;
}

static const char *opcoesSecTitulo(int sec, char *buf, size_t cap) {
  if (sec == OP_SEC_SALA) {
    if (opcoes.n05Ativo && opcoes.n05Nome[0]) {
      snprintf(buf, cap, i18n("Sua sala · %s caiu"), opcoes.n05Nome);
      return buf;
    }
    {
      const JsMotor *jm = juntos_motor();
      int nTvs = (jm && jm->temSala && jm->sala.n > 0) ? jm->sala.n : 2;
      snprintf(buf, cap, nTvs == 1 ? i18n("Sua sala · %d TV") : i18n("Sua sala · %d TVs"), nTvs);
      return buf;
    }
  }
  if (sec == OP_SEC_VIDEO) return i18n("Este vídeo");
  if (sec == OP_SEC_CENAS) return i18n("Cenas");
  return i18n("Técnico");
}

// P1b (DxJ6l/C9LEC): desenho, rolagem e alvos partem da mesma lista.
#define OP_TOPO 76.0f
#define OP_RECUO 32.0f
static void opcoesLayoutMedidas(const int *itens, int n, float *outSecY,
                                float *outRowY, float *outRowH, float *outTotalH) {
  float y = 0.0f;
  int lastSec = -99;
  for (int i = 0; i < n; i++) {
    int id = itens[i];
    float rh = (id == OP_MAIS) ? 78.0f : 55.0f;
    if (i) y += 4.0f;
    if (OP_DEFS[id].sec != lastSec) {
      if (outSecY) outSecY[i] = y;
      y += 14.0f + 19.0f + 4.0f + 4.0f;
      lastSec = OP_DEFS[id].sec;
    } else if (outSecY) outSecY[i] = -1.0f;
    if (outRowY) outRowY[i] = y;
    if (outRowH) outRowH[i] = rh;
    y += rh;
  }
  if (outTotalH) *outTotalH = y;
}

static float opcoesAltura(const int *itens, int n) {
  float tot = 0.0f;
  opcoesLayoutMedidas(itens, n, NULL, NULL, NULL, &tot);
  return OP_TOPO + tot + OP_RECUO;
}

static int opcoesComecarHabilitado(void);
static void opcoesExecutarItem(int id);
#include "player_opcoes_tv.inc"
static GfxRect opcoesDestinoRect(const int *itens, int n) {
  if (opnCabe()) return opnDestino();
  float maxW = fmaxf(240.0f, NV_VTELA_W - (float)NV_SP_TV_SAFE * 2.0f);
  float maxH = fmaxf(200.0f, NV_VTELA_H - (float)MODAL21_FOLHA_TOPO * 2.0f);
  float alt = opcoesAltura(itens, n);
  if (!ehCanal() && juntos_no_player()) {
    float f10H = (float)f10_rect_opcoes().h;
    if (maxH > f10H) maxH = f10H;
    if (n >= 12 && alt < f10H) alt = f10H;
  }
  float w = fminf(MODAL21_FOLHA_W, maxW);
  float h = fminf(alt, maxH);
  float x = NV_VTELA_W - (float)NV_SP_TV_SAFE - w;
  float y = (float)MODAL21_FOLHA_TOPO;
  return (GfxRect){ x, y, w, h };
}

static void opcoesGarantirFocoVisivel(const int *itens, int n, GfxRect dest) {
  float secY[OP_N], rowY[OP_N], rowH[OP_N], tot = 0.0f;
  if (n <= 0) { opcoes.scroll = opcoes.scrollAlvo = 0.0f; return; }
  if (opcoes.foco < 0) opcoes.foco = 0;
  if (opcoes.foco >= n) opcoes.foco = n - 1;
  opcoesLayoutMedidas(itens, n, secY, rowY, rowH, &tot);
  float listTop = dest.y + OP_TOPO;
  float listBot = dest.y + dest.h - OP_RECUO;
  float viewH = fmaxf(40.0f, listBot - listTop);
  float maxScroll = fmaxf(0.0f, tot - viewH);
  float top = (secY[opcoes.foco] >= 0.0f) ? secY[opcoes.foco] : rowY[opcoes.foco];
  float bot = rowY[opcoes.foco] + rowH[opcoes.foco];
  // A vizinha tambem fica a vista antes de receber o foco.
  if (opcoes.foco > 0) top = fminf(top, rowY[opcoes.foco - 1]);
  if (opcoes.foco + 1 < n) bot = rowY[opcoes.foco + 1] + rowH[opcoes.foco + 1];
  if (top < opcoes.scrollAlvo) opcoes.scrollAlvo = top;
  if (bot > opcoes.scrollAlvo + viewH) opcoes.scrollAlvo = bot - viewH;
  opcoes.scrollAlvo = anim_clamp(opcoes.scrollAlvo, 0.0f, maxScroll);
}

/* Sincroniza lista dinamica de Opcoes por ID estavel (P-13: se membro voltar
 * durante Opcoes, remove "Comecar sem <Nome>" imediatamente e restaura foco valido). */
static int opcoesSincronizarItens(int itens[OP_N]) {
  int n = opcoesItensVisiveis(itens);
  int tv = osdNovo();
  int mudou = (n != opcoes.ultimoN);
  if (!mudou) {
    for (int i = 0; i < n; i++) {
      if (itens[i] != opcoes.ultimoItens[i]) { mudou = 1; break; }
    }
  }
  if (n > 0) {
    F10FocusItem fi[OP_N];
    F10FocusAnchor want;
    int resolvido;
    memset(&want, 0, sizeof want);
    if (opcoes.focoId >= 0) {
      want.valid = 1;
      want.kind = F10_FK_ACTION;
      want.action_id = opcoes.focoId;
      want.last_index = opcoes.foco;
    }
    for (int i = 0; i < n; i++) {
      memset(&fi[i], 0, sizeof fi[i]);
      fi[i].kind = F10_FK_ACTION;
      fi[i].action_id = itens[i];
      fi[i].enabled = !tv || (itens[i] == OP_CORRIGIR_MARCADOR && opcoes.focoId == itens[i]) ||
                      opnHabilitado(itens[i]);
      fi[i].destructive = 0;
    }
    resolvido = f10_focus_resolve(fi, n, &want, OP_JUNTOS_REAGIR);
    if (resolvido >= 0 && resolvido < n) {
      opcoes.foco = resolvido;
      opcoes.focoId = itens[resolvido];
    }
  } else {
    opcoes.foco = 0;
    opcoes.focoId = -1;
  }
  if (mudou) {
    GfxRect dest = opcoesDestinoRect(itens, n);
    opcoes.p5.destino = dest;
    if (opcoes.p5.estado == M21_ABERTO) opcoes.p5.curRect = dest;
    opcoes.ultimoN = n;
    memset(opcoes.ultimoItens, 0, sizeof opcoes.ultimoItens);
    if (n > 0) memcpy(opcoes.ultimoItens, itens, sizeof(int) * (size_t)n);
  }
  return n;
}

static int opcoesComecarHabilitado(void) {
  return aberto && !saindo && player_recarregar_contexto() != 0 && video_duracao() > 0.5;
}

static void opcoesAbrir(int viaOk, int focoItem) {
  // A linha pertence à folha aberta. Só a habilitação acompanha a reprodução.
  opcoes.mostrarCorrecao = corrMarcadorAtivo(NULL, NULL);
  int itens[OP_N], n = opcoesItensVisiveis(itens);
  GfxRect dest = opcoesDestinoRect(itens, n);
  GfxRect orig;
  juntosui_cancelar_pressao_foco();
  if (!plrilha_rect(&orig) || orig.w <= 0.0f)
    orig = (GfxRect){ NV_VTELA_W - REL_MARGEM_D / gfx_escala_txt() - REL_W, REL_TOPO / gfx_escala_txt(), REL_W, REL_H };
  opcoes.voltarAtivo = 0;
  opcoes.voltarT = 0.0f;
  opcoes.scroll = opcoes.scrollV = 0.0f;
  opcoes.scrollAlvo = 0.0f;
  modal21_p5_abrir(&opcoes.p5, MODAL21_FORMA_FOLHA, orig, orig.h * 0.5f,
                   dest, (float)NV_R_ISLAND, 0, viaOk, playerAnimReduzida());
  if (!aspIlha.voltar && !ehCanal() && juntos_no_player() && focoItem == 0) {
    focoItem = opcoes.n05Ativo ? OP_JUNTOS_COMECAR_SEM : OP_JUNTOS_REAGIR;
  }
  aspIlha.voltar = 0;
  opn.id = focoItem; memset(opn.fid, 0, sizeof opn.fid);
  opcoes.foco = 0;
  for (int i = 0; i < n; i++) if (itens[i] == focoItem) { opcoes.foco = i; break; }
  opcoes.focoId = n > 0 ? itens[opcoes.foco] : -1;
  opcoesGarantirFocoVisivel(itens, n, dest);
  opcoes.scroll = opcoes.scrollAlvo;
  opcoes.scrollV = 0.0f;
  opcoes.ultimoN = n;
  memset(opcoes.ultimoItens, 0, sizeof opcoes.ultimoItens);
  if (n > 0) memcpy(opcoes.ultimoItens, itens, sizeof(int) * (size_t)n);
}

static void voltarDaInfo(void) { if (aberto && !saindo) { visivel = 1; opcoesAbrir(0, OP_PLAYINFO); } }
static void opcoesReabrirDeCentral(void) {
  int itens[OP_N], n = opcoesItensVisiveis(itens);
  GfxRect dest = opcoesDestinoRect(itens, n);
  // A folha cobre o transporte até o próximo Voltar, quando ele precisa
  // reaparecer no botão que abriu Opções.
  if (osdNovo()) acordar();
  opcoesAbrir(0, OP_MAIS);
  opcoes.p5.estado = M21_ABERTO;
  opcoes.p5.curRect = dest;
  opcoes.p5.curRaio = opcoes.p5.rDestino;
  opcoes.p5.p = 1.0f;
  opcoes.p5.veuA = 1.0f;
  opcoes.p5.formaA = 1.0f;
  opcoes.p5.alfaConteudo = 1.0f;
  opcoes.voltarAtivo = 1;
  opcoes.voltarT = 0.0f;
  opcoes.voltarReduzida = playerAnimReduzida();
  opcoesGarantirFocoVisivel(itens, n, dest);
  opcoes.scroll = opcoes.scrollAlvo;
  opcoes.scrollV = 0.0f;
}

static void opcoesExecutarItem(int id) {
  switch (id) {
    case OP_JUNTOS_CONVIDAR:
      modal21_p5_fechar(&opcoes.p5);
      juntosui_abrir_convidar_player();
      break;
    case OP_JUNTOS_COMECAR_SEM:
      modal21_p5_fechar(&opcoes.p5);
      (void)juntos_comecar_sem_esperar();
      break;
    case OP_JUNTOS_REAGIR:
      /* P-18: caminho alternativo Opcoes -> Reagir abre a regua P-02/P-21. */
      opcoesFecharAgora();
      (void)juntosui_abrir_regua_player();
      break;
    case OP_PROPORCAO:
      if (osdNovo()) opnAspecto(0);
      else player_aspecto_ciclar();
      break;
    case OP_COMECAR:
      if (opcoesComecarHabilitado()) {
        modal21_p5_fechar(&opcoes.p5);
        ativarAcaoInterna(PLR_REINICIAR, 0);
      }
      break;
    case OP_NESTE:
      modal21_p5_fechar(&opcoes.p5);
      if (aberto && !saindo) ativarAcaoInterna(PLR_NESTE, 0);
      mtv.origem = id + 1;
      break;
    case OP_PERDI:
      modal21_p5_fechar(&opcoes.p5);
      if (aberto && !saindo) ativarAcaoInterna(PLR_PERDI, 0);
      if (perdiAberto) mtv.origem = id + 1;
      break;
    case OP_CORRIGIR_MARCADOR:
      opcoesFecharAgora();
      corrMarcadorAbrir();
      break;
    case OP_MARCAR:
      modal21_p5_fechar(&opcoes.p5);
      pedMarcarCena = 1;
      break;
    case OP_CENAS:
      modal21_p5_fechar(&opcoes.p5);
      cenasAbrirLista();
      mtv.origem = id + 1;
      break;
    case OP_ESTAT:
      if (estatvivo_aberto() || estatvivo_fixado()) {
        estatvivo_fechar();
      } else {
        opcoesFecharAgora();
        estatvivo_abrir();
      }
      break;
    case OP_PLAYINFO:
      if (osdNovo()) { modal21_p5_fechar(&opcoes.p5); visivel = 0; playinfo_abrir_de(voltarDaInfo); break; }
      opcoesFecharAgora();
      playinfo_open();
      break;
    case OP_MAIS:
      visivel = 0;
      anim = 0.0f;
      opcoesFecharAgora();
      central_abrir();
      central_definir_origem_opcoes(1);
      break;
#ifdef NV_PLAYER_DEBUG
    case OP_T_BOTOES: osdnTesteCiclar(0); break;
    case OP_T_VEU:    osdnTesteCiclar(1); break;
    case OP_T_FOCO:   ajustes_foco_estilo_trocar(); break;
#endif
    default: break;
  }
}

static void opcoesPonteiroFocar(int idx, int b) {
  int itens[OP_N], n = opcoesSincronizarItens(itens);
  (void)b;
  if (!opcoesAberta() || idx < 0 || idx >= n || (osdNovo() && !opnHabilitado(itens[idx]))) return;
  opcoes.foco = idx;
  opcoes.focoId = itens[idx];
  opcoesGarantirFocoVisivel(itens, n, opcoes.p5.destino);
}

static void opcoesPonteiroAtivar(int idx, int b) {
  int itens[OP_N], n = opcoesSincronizarItens(itens);
  (void)b;
  if (!modal21_p5_pode_ativar(&opcoes.p5) || idx < 0 || idx >= n || (osdNovo() && !opnHabilitado(itens[idx]))) return;
  opcoes.foco = idx;
  opcoes.focoId = itens[idx];
  opcoesExecutarItem(itens[idx]);
}

static void opcoesPonteiroFechar(int a, int b) {
  (void)a; (void)b;
  if (opcoesAberta()) modal21_p5_fechar(&opcoes.p5);
}

static void opcoesAtualizar(float dt, Uint32 agora) {
  int itens[OP_N], n;
  if (aspIlha.ativa) opnAspectoAtualizar(agora);
  if (opcoesAberta()) {
    opcoes.p5.reduzida = playerAnimReduzida();
    modal21_p5_atualizar(&opcoes.p5, dt);
  }
  if (aspIlha.voltar && !opcoesAberta()) {
    if (opnAspectoPode() && aspIlha.fonte == fonteAcaoGeracao) { acordar(); opcoesAbrir(0, OP_PROPORCAO); }
    else aspIlha.voltar = 0;
  }
  if (!opcoesAberta()) return;
  n = opcoesSincronizarItens(itens);
  opcoesGarantirFocoVisivel(itens, n, opcoes.p5.destino);
  opcoes.scroll = anim_mola2_reduzida(&opcoes.scrollV, opcoes.scroll, opcoes.scrollAlvo, dt, NV_MOLA2_SCROLL,
                                      opcoes.p5.reduzida);
  if (opcoes.voltarAtivo) {
    float dur = opcoes.voltarReduzida ? (float)NV_MOTION_FADE_REDUCED_MS : 200.0f;
    opcoes.voltarT += dt * 1000.0f;
    if (opcoes.voltarT >= dur) { opcoes.voltarAtivo = 0; opcoes.voltarT = dur; }
  }
}

static int opcoesEvento(const SDL_Event *e) {
  int acAtivar = 0, acVoltar = 0;
  int itens[OP_N], n;
  SDL_Keycode k;
  if (opnEvento(e)) return 1;
  if (!opcoesAberta()) return 0;
  if (modal21_p5_evento(&opcoes.p5, e, &acAtivar, &acVoltar)) {
    if (acVoltar) { modal21_p5_fechar(&opcoes.p5); return 1; }
    if (acAtivar) {
      if (opnCabe()) { opnExecutar(opn.id); return 1; }
      if (osdNovo() && !opnHabilitado(opcoes.focoId)) return 1;
      n = opcoesSincronizarItens(itens);
      if (opcoes.foco >= 0 && opcoes.foco < n) opcoesExecutarItem(itens[opcoes.foco]);
      return 1;
    }
    return 1;
  }
  if (e->type != SDL_KEYDOWN) return 0;
  if (opnCabe()) return opnTecla(e);
  k = e->key.keysym.sym;
  n = opcoesSincronizarItens(itens);
  if (n <= 0) return 1;
  if (opcoes.foco >= n) opcoes.foco = n - 1;
  if (osdNovo() && itens[opcoes.foco] == OP_PROPORCAO && (k == SDLK_LEFT || k == SDLK_RIGHT)) {
    if (!e->key.repeat) opnAspecto(k == SDLK_RIGHT ? 1 : -1);
  } else if (k == SDLK_UP || k == SDLK_DOWN) {
    int d = k == SDLK_DOWN ? 1 : -1;
    for (int i = opcoes.foco + d; i >= 0 && i < n; i += d) {
      if (osdNovo() && !opnHabilitado(itens[i])) continue;
      opcoes.foco = i;
      opcoes.focoId = itens[i];
      opcoesGarantirFocoVisivel(itens, n, opcoes.p5.destino);
      break;
    }
  } else if (!e->key.repeat && modal21_p5_pode_ativar(&opcoes.p5) &&
             (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE)) {
    opcoesExecutarItem(itens[opcoes.foco]);
  }
  return 1;
}

static void opcoesDesenhar(Uint32 agora) {
  // Na prévia, mover o ponteiro não abre o OSD. Clicar fora da Ilha
  // equivale a Voltar, inclusive durante a animação de saída da folha.
  if (aspIlha.ativa && ponteiroNoPlayer()) {
    GfxRect ilha;
    ponteiro_camada();
    ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, opnAspectoClique, 1, 0);
    // Até a cápsula assentar e registrar o OK por cima, um clique nela
    // não deve alcançar o alvo de cancelamento do fundo.
    if (!opcoesAberta() && plrilha_rect(&ilha)) {
      const float e = gfx_escala_ui();   // o rect vem na camada da ilha
      ponteiro_alvo(ilha.x * e, ilha.y * e, ilha.w * e, ilha.h * e, NULL, NULL, 0, 0);
    }
  }
  if (!opcoesAberta() || ehCanal()) return;
  ESCALA_INI();
  int itens[OP_N], n = opcoesSincronizarItens(itens);
  int solido = !ajustes_vidro();
  int emSala = juntos_no_player();
  float slideDx = 0.0f, voltarAlfa = 1.0f;
  float a = entrada;
  (void)agora;

  if (opcoes.voltarAtivo) {
    float dur = opcoes.voltarReduzida ? (float)NV_MOTION_FADE_REDUCED_MS : 200.0f;
    float u = dur > 0.0f ? anim_clamp(opcoes.voltarT / dur, 0.0f, 1.0f) : 1.0f;
    if (opcoes.voltarReduzida) {
      voltarAlfa = u;
    } else {
      float inv = 1.0f - u;
      float ease = 1.0f - inv * inv * inv;
      slideDx = -28.0f * (1.0f - ease);
    }
  }

  Modal21P5 mDraw = opcoes.p5;
  mDraw.veuA = opcoesVeuA();
  modal21_p5_desenhar_fundo(&mDraw, a);
  opcoes.ultimoRect = mDraw.curRect;
  if (mDraw.estado == M21_FECHANDO && !mDraw.reduzida) plrilha_nascer_de(mDraw.curRect);

  if (!aspIlha.ativa && ponteiroNoPlayer()) {
    ponteiro_camada();
    if (mDraw.alfaConteudo > 0.5f) {
      ponteiro_alvo(0.0f, 0.0f, NV_VTELA_W, NV_VTELA_H, NULL, opcoesPonteiroFechar, 0, 0);
      ponteiro_alvo(mDraw.curRect.x, mDraw.curRect.y, mDraw.curRect.w, mDraw.curRect.h, NULL, NULL, 0, 0);
    }
  }

  GfxRecorteAnt rec = modal21_p5_recorte_iniciar(&mDraw);
  GfxRect R = mDraw.curRect;
  float ac = mDraw.alfaConteudo * a * voltarAlfa;
  float headAlpha = mDraw.formaA * a;
  // Na transição para a prévia de proporção, o recorte acompanha a folha
  // até sobrar só o relógio. Não deixe um painel vazio no meio da cena.
  if (aspIlha.ativa && mDraw.estado == M21_FECHANDO && !mDraw.reduzida && opnCabe()) {
    float resto = anim_clamp((R.h - REL_H) / 240.0f, 0, 1);
    ac = fmaxf(ac, resto * headAlpha);
  }
  if (solido && layout_tv_ativo())             // a folha solida e $solid-sheet-bg, como as outras
    gfx_cor(R, fminf(0.5f, mDraw.curRaio / fmaxf(1.0f, R.h)), GFX_TOK_RGB(NV_C_SOLID_SHEET_BG), headAlpha);
  plrui_folha_leitura(R, mDraw.curRaio, ac);   // acompanha a abertura da folha

  { char hStr[16];
    plrilha_hora_atual(hStr, sizeof hStr);
    rel_desenhar(R.x + R.w - REL_PAD, rel_linha(R.y), hStr, headAlpha);
  }

  if (ac > 0.005f) {
    if (opnCabe()) {
      ftv_texto(TXT_G28B, i18n("Opções"), R.x + R.w - OPN_W + 36.0f + slideDx, R.y + 32.0f, 300, 0, 0, 1, ac);
      opnDesenhar(agora, &mDraw, slideDx, ac);
      modal21_p5_recorte_encerrar(rec);
      ESCALA_FIM();
      return;
    }
    TxtLinha tit = txt_linha(TXT_PAPEL_TITLE, i18n("Opções"), GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    txt_desenhar_alpha(tit, R.x + OP_RECUO + slideDx, R.y + 29.0f - (float)tit.h * 0.5f, ac);

    float listTop = R.y + OP_TOPO;
    float listBot = R.y + R.h - OP_RECUO;
    GfxRecorteAnt recList = gfx_recorte_dentro(R.x, listTop - 4.0f, R.w, fmaxf(0.0f, (listBot - listTop) + 8.0f));
    float rx = R.x + OP_RECUO + slideDx;
    float rw = R.w - 2 * OP_RECUO;
    float y = listTop - opcoes.scroll;
    float secY[OP_N], rowY[OP_N], rowH[OP_N];
    opcoesLayoutMedidas(itens, n, secY, rowY, rowH, NULL);
    int estatLigado = estatvivo_aberto() || estatvivo_fixado();
    int tv = osdNovo();
    for (int i = 0; i < n; i++) {
      int id = itens[i];
      float f = foco_vivo(&opcoes, id, i == opcoes.foco);   // por id: a lista muda com a sala
      int desab = (tv || id == OP_COMECAR) && !opnHabilitado(id);
      float itemA = desab ? (ac * 0.45f) : ac;
      float rh = rowH[i];
      char rotFmt[128];
      const char *rot = OP_DEFS[id].rotulo[0] ? i18n(OP_DEFS[id].rotulo) : "";
      const char *ic = OP_DEFS[id].icone;
      if (id == OP_JUNTOS_COMECAR_SEM) {
        snprintf(rotFmt, sizeof rotFmt, i18n("Começar sem %s"),
                 opcoes.n05Nome[0] ? opcoes.n05Nome : "?");
        rot = rotFmt;
      } else if (id == OP_COMECAR && emSala) {
        rot = i18n("Do começo");
      }
      if (id == OP_MARCAR) {
        const CatItem *ci = item();
        if (!ehCanal() && ci && ci->imdb[0] &&
            cenas_tem_perto(ci->imdb, epE > 0 ? epT : 0, epE > 0 ? epE : 0, (int)posSeg))
          ic = "pl_star-f";
      }
      if (secY[i] >= 0) {
        char secBuf[128];
        TxtLinha ls = txt_linha(TXT_PAPEL_CAPTION, opcoesSecTitulo(OP_DEFS[id].sec, secBuf, sizeof secBuf),
                                GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
        txt_desenhar_alpha(ls, rx + 16, y + secY[i] + 14, ac * plrui_apoio(GFX_TOK_A(NV_C_GLASS_FG_66)));
      }

      GfxRect rowR = { rx, y + rowY[i], rw, rh };
      if (rowR.y + rowR.h > listTop - 16.0f && rowR.y < listBot + 16.0f) {
        // Na sala o foco e papel claro com tinta escura; fora dela, vidro.
        unsigned tokInk = emSala ? NV_C_FOCUS_ROW_INK : NV_C_GLASS_FG;
        unsigned tokDet = emSala ? NV_C_FOCUS_ROW_DETAIL : NV_C_GLASS_FG;
        float kr = plrTokMistura(NV_C_GLASS_FG, tokInk, f, 0), kg = plrTokMistura(NV_C_GLASS_FG, tokInk, f, 1),
              kb = plrTokMistura(NV_C_GLASS_FG, tokInk, f, 2);
        float dr = plrTokMistura(NV_C_GLASS_FG, tokDet, f, 0), dg = plrTokMistura(NV_C_GLASS_FG, tokDet, f, 1),
              db = plrTokMistura(NV_C_GLASS_FG, tokDet, f, 2);
        if (f > 0.002f) {
          if (emSala)
            gfx_cor(rowR, (float)NV_R_CARD / rh, GFX_TOK_RGB(NV_C_FOCUS_ROW_BG), ac * f);
          else if (solido)
            gfx_cor(rowR, (float)NV_R_CARD / rh, GFX_TOK_RGB(NV_C_GLASS_FG), 0.36f * ac * f);
          else
            gfx_cor(rowR, (float)NV_R_CARD / rh, GFX_TOK_RGB(NV_C_GLASS_FG_38), GFX_TOK_A(NV_C_GLASS_FG_38) * ac * f);
          gfx_anel(rowR, (float)NV_R_CARD / rh, 2.0f, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), ac * f);
        }

        if (!aspIlha.ativa && (!tv || !desab) && ponteiroNoPlayer() && mDraw.alfaConteudo > 0.5f &&
            rowR.y + rowR.h > listTop && rowR.y < listBot)
          ponteiro_alvo_faixa(rowR.x, rowR.y, rowR.w, rowR.h, listTop, listBot,
                              opcoesPonteiroFocar, opcoesPonteiroAtivar, i, 0);

        float icY = rowR.y + (rh - 24.0f) * 0.5f;
        gfx_icone((GfxRect){ rowR.x + 16, icY, 24, 24 }, ic,
                  kr, kg, kb, itemA * anim_mistura(GFX_TOK_A(NV_C_GLASS_FG_66), 1, f));

        float rightX = rowR.x + rowR.w - 16;
        int temSeta = (id == OP_NESTE || id == OP_PERDI || id == OP_CENAS ||
                       id == OP_PLAYINFO || id == OP_MAIS || id == OP_JUNTOS_CONVIDAR || id == OP_JUNTOS_REAGIR);
        if (temSeta) {
          float cyIc = rowR.y + rh * 0.5f;
          gfx_icone((GfxRect){ rightX - 22, cyIc - 11, 22, 22 }, "aj_chevron-right",
                    dr, dg, db, itemA * anim_mistura(GFX_TOK_A(NV_C_GLASS_FG_45), 1, f));
          rightX -= 38;
        }

        char valBuf[64] = "";
        if (id == OP_PROPORCAO) snprintf(valBuf, sizeof valBuf, "%s", i18n(player_aspecto_rotulo(aspecto)));
        else if (id == OP_CENAS) {
          int nc = cenasDoTituloAtual(NULL, 0);
          if (nc > 0) snprintf(valBuf, sizeof valBuf, "%d", nc);
        } else if (id == OP_ESTAT) {
          snprintf(valBuf, sizeof valBuf, "%s", i18n(estatLigado ? "Ligado" : "Desligado"));
        }
#ifdef NV_PLAYER_DEBUG
        else if (id == OP_T_FOCO) snprintf(valBuf, sizeof valBuf, "%s", i18n(ajustes_foco_estilo() ? "Discreto" : "Claro"));
        else if (id == OP_T_BOTOES || id == OP_T_VEU) snprintf(valBuf, sizeof valBuf, "%s", osdnTesteValor(id == OP_T_VEU));
#endif
        float valW = 0.0f;
        if (valBuf[0]) {
          TxtLinha lv = txt_linha_corta(TXT_PAPEL_BODY, valBuf, 255, 255, 255, 255, fminf(180, rw * 0.35f));
          valW = (float)lv.w + 16.0f;
          txt_desenhar_tom(lv, rightX - (float)lv.w, rowR.y + (rh - (float)lv.h) * 0.5f, dr, dg, db,
                           itemA * anim_mistura(0.62f, 0.92f, f));
        }

        float tx = rowR.x + 56.0f;
        float labelMax = fmaxf(1, rightX - tx - valW);
        TxtLinha l0 = txt_linha_corta(TXT_PAPEL_BODY_L, rot, 255, 255, 255, 255, labelMax);
        TxtLinha l1 = f > 0.002f ? txt_linha_corta(TXT_PAPEL_BODY_L_STRONG, rot, 255, 255, 255, 255, labelMax) : l0;
        if (id == OP_MAIS) {
          TxtLinha lsub = txt_linha_corta(TXT_PAPEL_CAPTION, i18n("Dolby Vision, Atmos, temporizador"),
                                          255, 255, 255, 255, labelMax);
          float totH = (float)l0.h + 4.0f + (float)lsub.h;
          float ty = rowR.y + (rh - totH) * 0.5f;
          plrTextoMorfa(l0, l1, f, tx, ty + (float)l0.h * 0.5f, kr, kg, kb, itemA);
          txt_desenhar_tom(lsub, tx, ty + (float)l0.h + 4.0f, dr, dg, db, itemA * anim_mistura(plrui_apoio(GFX_TOK_A(NV_C_GLASS_FG_66)), 1, f));
        } else {
          plrTextoMorfa(l0, l1, f, tx, rowR.y + rh * 0.5f, kr, kg, kb, itemA);
        }
      }
    }
    gfx_recorte_voltar(recList);
  }
  modal21_p5_recorte_encerrar(rec);
  ESCALA_FIM();
}

// Trechos de abertura, resumo e creditos sobre o trilho (W3AGq): a mesma barra,
// um tom abaixo no que ja tocou e um tom acima no que falta.
#define BARRA_TRECHO_TOCADO 0.27f
#define BARRA_TRECHO_FALTA  0.185f
#define BARRA_INICIO_A      0.86f   // a ponta esquerda do tocado; chega a 1 na agulha
static void barraTrechoF11(float x, float y, float w, float h, float ini, float fim,
                           float frac, float a) {
  float meio = anim_clamp(frac, ini, fim);
  if ((meio - ini) * w >= 1.0f)
    gfx_cor((GfxRect){x + w * ini, y, w * (meio - ini), h}, 0, GFX_TOK_RGB(NV_C_GLASS_BG), BARRA_TRECHO_TOCADO * a);
  if ((fim - meio) * w >= 1.0f)
    gfx_cor((GfxRect){x + w * meio, y, w * (fim - meio), h}, fim >= 0.999f ? 0.5f : 0,
            GFX_TOK_RGB(NV_C_TEXT_PRIMARY), BARRA_TRECHO_FALTA * a);
}

// P3 · Cena marcada: parada na cena, a agulha vira o losango de 8 px dela.
static int agulhaCena;
// P3 · M5 (u5l3PM): relogio do halo da agulha (3 s) e da onda do trecho tocado
// (8,8 s). Comeca quando a barra acende; parado com movimento reduzido.
static float barraLuzT(float a) {
  static Uint32 t0;
  Uint32 agora = SDL_GetTicks();
  if (a < 0.5f || !t0) t0 = agora;
  return ajustes_animacoes_reduzidas() ? 0.0f : (float)(agora - t0) * 0.001f;
}
// A altura nao muda com o foco: nas pranchas o foco e a agulha (F11-04, F11-05, M2).
static void barraProgressoF11(float x, float y, float w, float frac, float bufFrac,
                              const float *chapTicks, int nChap,
                              const float *trechos, int nTrechos,
                              const float *marcas, int nMarcas, float a) {
  float h = 5.0f;
  float yy = y;
  float segIni[MKV_MAX_CAPS + 2];
  int ns = 0;
  if (a <= 0.002f || w <= 1.0f) return;
  frac = anim_clamp(frac, 0.0f, 1.0f);
  bufFrac = anim_clamp(bufFrac, 0.0f, 1.0f);

  segIni[ns++] = 0.0f;
  for (int i = 0; i < nChap && ns < MKV_MAX_CAPS + 1; i++) {
    if (chapTicks[i] > 0.005f && chapTicks[i] < 0.995f &&
        chapTicks[i] - segIni[ns - 1] > 0.005f)
      segIni[ns++] = chapTicks[i];
  }
  segIni[ns] = 1.0f;

  // Trilho contínuo. Os separadores de capítulo têm bordas retas em O6ZZHA.
  gfx_cor((GfxRect){x, yy, w, h}, 0.5f, GFX_TOK_RGB(NV_C_STROKE_SOFT), GFX_TOK_A(NV_C_STROKE_SOFT) * a);
  if (bufFrac > frac && w * bufFrac >= 1)
    gfx_cor((GfxRect){x, yy, w * bufFrac, h}, w * bufFrac >= h ? 0.5f : 0,
            GFX_TOK_RGB(NV_C_TEXT_PRIMARY), 0.24f * a);
  if (w * frac >= 1) {
    const float pos[2] = { 0.0f, 1.0f };
    const unsigned base = NV_C_TEXT_PRIMARY & ~255u;
    const unsigned cor[2] = { base | (unsigned)lroundf(255.0f * BARRA_INICIO_A * a),
                              base | (unsigned)lroundf(255.0f * a) };
    gfx_degrade((GfxRect){x, yy, w * frac, h}, w * frac >= h ? h * 0.5f : 0, 1, 2, pos, cor);
    plrLuzPassa((GfxRect){x, yy, w * frac, h}, w * frac >= h ? h * 0.5f : 0, barraLuzT(a), 8.8f, 140.0f,
                NV_C_TEXT_PRIMARY, a);
  }
  for (int i = 0; i < nTrechos; i++)
    barraTrechoF11(x, yy, w, h, trechos[i * 2], trechos[i * 2 + 1], frac, a);
  for (int i = 1; i < ns; ++i)
    gfx_cor((GfxRect){x + w * segIni[i] - 2, yy, 4, h}, 0, GFX_TOK_RGB(NV_C_GLASS_BG), a);

  for (int i = 0; i < nMarcas; i++) {
    if (marcas[i] <= 0.002f || marcas[i] >= 0.998f) continue;
    float mx = x + w * marcas[i];
    if (agulhaCena && fabsf(marcas[i] - frac) * w < 8.0f) continue;
    // O6ZZHA: diamante acima do trilho, separado dos cortes e capitulos.
    for (int k = 0; k < 3; ++k) {
      float d = 1.0f + k * 2.0f;
      gfx_cor((GfxRect){mx-d*0.5f, y-9+k, d, 1}, 0, GFX_TOK_RGB(NV_C_GLASS_FG), 0.92f*a);
      gfx_cor((GfxRect){mx-d*0.5f, y-4-k, d, 1}, 0, GFX_TOK_RGB(NV_C_GLASS_FG), 0.92f*a);
    }
  }

  { float cx = x + w * frac, cy = yy + h * 0.5f;
    // GFX_COR normaliza o raio pela altura, inclusive em retangulos verticais.
    gfx_rect((GfxRect){cx - 12, cy - 11, 24, 22}, 0, GFX_SOMBRA, 1, 0, 0, 0.5f,
             GFX_TOK_RGB(NV_C_TEXT_PRIMARY), 0.34f * (1.0f + 0.35f * plrOnda(barraLuzT(a), 3.0f)) * a);
    if (agulhaCena) for (int k = 0; k < 4; ++k) {
      float d = 2.0f + k * 2.0f;
      gfx_cor((GfxRect){ cx - d * 0.5f, cy - 4.0f + k, d, 1 }, 0, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), a);
      gfx_cor((GfxRect){ cx - d * 0.5f, cy + 3.0f - k, d, 1 }, 0, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), a);
    }
    else gfx_cor((GfxRect){ cx - 2.5f, cy - 9.0f, 5.0f, 18.0f },
            2.5f / 18.0f, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), a); }
}

// As divisoes da barra: capitulos do arquivo e os cortes do TheIntroDB
// (abertura, resumo, creditos) que o player ja tem, em ordem. Filme inteiro:
// os cortes desta parte no lugar dela e um em cada fronteira entre as partes.
static int ticksBarra(float *chapTicks, int filme, double bOff, double bTot) {
  float caps[16];
  int nCaps = 0, nChap = 0;
  if (!ehCanal() && duracaoSeg > 0.0f) {
    IntroTrecho tr[8];
    int nt = intro_trechos(tr, 8), i;
    double ko = filme ? bOff : 0.0, kt = filme ? bTot : duracaoSeg;
    if (filme) nCaps = partes_barra_limites(duracaoSeg, caps, 7);
    for (i = 0; i < nt && nCaps < 15; i++) {
      caps[nCaps++] = (float)((ko + tr[i].inicio) / kt);
      if (tr[i].fim > 0.0 && nCaps < 16) caps[nCaps++] = (float)((ko + tr[i].fim) / kt);
    }
    for (i = 0; i < nCaps; i++) if (caps[i] <= 0.0f || caps[i] >= 1.0f) caps[i--] = caps[--nCaps];
  }
  if (!ehCanal() && duracaoSeg > 1.0f) {
    MkvCap ch[MKV_MAX_CAPS];
    int nc = capitulosDoArquivo(ch, MKV_MAX_CAPS);
    for (int ci = 0; ci < nc; ci++)
      if (ch[ci].inicio > 0.5) chapTicks[nChap++] = (float)(ch[ci].inicio / duracaoSeg);
  }
  for (int ci = 0; ci < nCaps && nChap < MKV_MAX_CAPS; ci++)
    chapTicks[nChap++] = caps[ci];
  for (int a0 = 0; a0 < nChap; a0++)
    for (int a1 = a0 + 1; a1 < nChap; a1++)
      if (chapTicks[a1] < chapTicks[a0]) { float tmp = chapTicks[a0]; chapTicks[a0] = chapTicks[a1]; chapTicks[a1] = tmp; }
  return nChap;
}

// Pares inicio/fim (0..1) da abertura, do resumo e dos creditos, para o tom do trilho.
#define BARRA_TRECHOS_MAX 8
static int trechosBarra(float *pares, int filme, double bOff, double bTot) {
  IntroTrecho tr[BARRA_TRECHOS_MAX];
  int n = 0, nt;
  double ko = filme ? bOff : 0.0, kt = filme ? bTot : duracaoSeg;
  if (ehCanal() || duracaoSeg <= 0.0f || kt <= 0.0) return 0;
  nt = intro_trechos(tr, BARRA_TRECHOS_MAX);
  for (int i = 0; i < nt; i++) {
    double fim = tr[i].fim > 0.0 ? tr[i].fim : duracaoSeg;
    float a = anim_clamp((float)((ko + tr[i].inicio) / kt), 0.0f, 1.0f);
    float b = anim_clamp((float)((ko + fim) / kt), 0.0f, 1.0f);
    if ((tr[i].tipo != INTRO_ABERTURA && tr[i].tipo != INTRO_RESUMO && tr[i].tipo != INTRO_CREDITOS) || b <= a) continue;
    pares[n * 2] = a;
    pares[n * 2 + 1] = b;
    n++;
  }
  return n;
}

// A barra do painel de pausa (P3 psXxO): a MESMA do OSD, parada onde o filme
// parou, com capitulos, cortes e cenas marcadas. pausao.c chama por PausaoCena.
static void barraPausa(float x, float y, float w, float a) {
  double bOff = 0, bTot = 0;
  int filme = barraFilme(&bOff, &bTot);
  float frac = filme ? anim_clamp((float)((bOff + posVis) / bTot), 0.0f, 1.0f)
             : (duracaoSeg > 0.0f ? anim_clamp(posVis / duracaoSeg, 0.0f, 1.0f) : 0.0f);
  float bufFrac = filme ? anim_clamp((float)((bOff + video_buffer_fim()) / bTot), 0.0f, 1.0f)
                : duracaoSeg > 0.0f ? anim_clamp(video_buffer_fim() / duracaoSeg, 0.0f, 1.0f) : 0.0f;
  float marcas[16], chapTicks[MKV_MAX_CAPS], trechos[BARRA_TRECHOS_MAX * 2];
  int nChap = ticksBarra(chapTicks, filme, bOff, bTot);
  int nTrechos = trechosBarra(trechos, filme, bOff, bTot);
  int nMarcas = (ajustes_marcar_cena() && duracaoSeg > 0.0f)
              ? cenasMarcasBarra(marcas, 16, 0.0, filme ? bTot : duracaoSeg, NULL, NULL) : 0;
  if (nMarcas) cenasMarcasBarra(NULL, 0, filme ? bOff : 0.0, 0.0, NULL, &agulhaCena);
  barraProgressoF11(x, y, w, frac, bufFrac, chapTicks, nChap, trechos, nTrechos, marcas, nMarcas, a);
  agulhaCena = 0;
}

static void desenharCapitulos(Uint32 agora, float bx, float bw, float yBarra, float a, float ac) {
  static Uint32 capT;
  MkvCap c[MKV_MAX_CAPS];
  float dt = capT ? (float)(agora - capT) / 1000.0f : 0.0f, ticks[MKV_MAX_CAPS];
  int n = duracaoSeg > 1.0f ? capitulosDoArquivo(c, MKV_MAX_CAPS) : 0, nt = 0, atual, pont;
  char buf[32];
  capT = agora;
  if (dt > 0.1f) dt = 0.1f;
  if (n < 2) capFoco = 0;
  // A lista pode ter encolhido com a fileira aberta (capmkv publica de outro
  // fio): o indice nunca passa do fim — w[capSel] abaixo seria lixo.
  if (capSel >= n) capSel = n > 0 ? n - 1 : 0;
  if (capSel < 0) capSel = 0;
  (void)ticks; (void)nt;
  capAnim = passoCurvaAnim(&capFocoCurva, capAnim, capFoco, 320.0f, 180.0f, dt, playerAnimReduzida());
  if (n < 2 || a <= 0.002f || ac < 0.0f) return;
  pont = ponteiroNoPlayer() && a > 0.3f;
  atual = capituloEm(c, n, posSeg);
  if (atual >= 0 && capAnim < 0.99f && seekAnim < 0.99f) {
    char cbuf[128];
    snprintf(cbuf, sizeof cbuf, i18n("Cap. %d · %s"), atual + 1, capituloNome(c, atual, buf, sizeof buf));
    TxtLinha l = txt_linha_corta(TXT_PAPEL_CAPTION, cbuf, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, bw * 0.42f);
    float lx = bx + bw - (float)l.w, ly = yBarra - 19.0f - (float)l.h;
    txt_desenhar_alpha(l, lx, ly, ac * (1.0f - capAnim) * (1.0f - seekAnim) * 0.68f);
    // Fechada a fileira, o nome e o alvo que a abre (folga para o dedo). Ele e
    // registrado DEPOIS da barra e ganha onde se sobrepoem: a base fica 4 px
    // acima do trilho, o mesmo do Magic Remote, para tocar/arrastar no trilho
    // debaixo do nome continuar buscando no Android Mobile.
    if (pont && !capFoco) {
      float f = ponteiro_tem_toque() ? 16.0f : 6.0f;
      float y0 = ly - f, y1 = ly + (float)l.h + f;
      if (y1 > yBarra - 4.0f) y1 = yBarra - 4.0f;
      if (y1 > y0)
        ponteiro_alvo(lx - f, y0, (float)l.w + f * 2.0f, y1 - y0, NULL, ponteiroAbrirCapitulos, 0, 0);
    }
  }
}

static void plrTempoAlfas(float cheioVal, int emScrub, float seekVal,
                          float *outReg, float *outScrub, float *outSolo) {
  float fullA = anim_clamp((cheioVal - 0.5f) / 0.5f, 0.0f, 1.0f);
  float soloA = anim_clamp((0.5f - cheioVal) / 0.5f, 0.0f, 1.0f);
  float scrubEnter = emScrub ? anim_clamp((seekVal - 0.5f) / 0.5f, 0.0f, 1.0f) : 0.0f;
  float scrubExit  = emScrub ? anim_clamp((0.5f - seekVal) / 0.5f, 0.0f, 1.0f) : 1.0f;
  if (outReg)   *outReg   = fullA * scrubExit;
  if (outScrub) *outScrub = scrubEnter;
  if (outSolo)  *outSolo  = emScrub ? 0.0f : soloA;
}

#include "player_osd_novo.inc"
int player_osd_novo(void) { return osdNovo(); }
static void desenharOsdCorpo(Uint32 agora, float a, float ac, const CatItem *c) {
  if (osdNovo()) {
    osdNovoDesenhar(agora, a, ac, c);
    // O botão de pular continua visível ao receber foco acima da barra.
    desenharAcoesEpisodioCorpo();
    return;
  }
  // O bloco inteiro desliza junto: titulo, barra e botoes sao UM objeto que
  // sobe, acompanhando o OSD (`anim`) e a abertura da tela (`entrada`, numa
  // desaceleracao: a mola crua repica e num bloco alto isso le como tremida).
  float eEnt  = 1.0f - (1.0f - entrada) * (1.0f - entrada) * (1.0f - entrada);
  // M5: na troca com o painel da pausa a barra e as acoes ficam no lugar; o
  // titulo e os rotulos daqui cruzam com os do painel, sem um por cima do outro.
  float pausaA = pausao_anim_alfa();
  ac *= 1.0f - pausaA;
  float desce = playerAnimReduzida() || pausaA > 0.01f ? 0.0f
              : ((1.0f - anim) * ((float)NV_MOTION_ENTER_DY + (PLR_DESLIZE - (float)NV_MOTION_ENTER_DY) * cheio) + (1.0f - eEnt) * PLR_DESLIZE * 1.4f);

  float ySo = ajustes_seekr_ligado() ? PLR_BARRA_Y_SEEKR : PLR_BARRA_Y_SO;
  float yCheio = transporteBarraY();
  float yBarra   = (yCheio + (ySo - yCheio) * (1.0f - cheio)) + desce;
  float yRowTopo = yBarra + PLR_GAP_ROW;
  float cyBotoes = yRowTopo + PLR_ACAO_H * 0.5f;
  float bx = PLR_MARGEM, bw = NV_VTELA_W - PLR_MARGEM * 2.0f;
  float cx = PLR_MARGEM;
  float cw = bw;
  int transporteCurto = transporteCompacto();
  float cyTempo = transporteCurto ? yRowTopo - 16.0f : cyBotoes;
  double bOff = 0, bTot = 0;
  int filme = barraFilme(&bOff, &bTot);
  float frac = ehCanal()
             ? fracCanal()
             : filme ? anim_clamp((float)((bOff + posVis) / bTot), 0.0f, 1.0f)
             : (duracaoSeg > 0.0f ? anim_clamp(posVis / duracaoSeg, 0.0f, 1.0f) : 0.0f);

  // Chapter row open: the knob previews the focused chapter's start, gliding
  // with the row; the seek itself waits for OK (capituloPular).
  if (capAnim > 0.005f && !filme && !ehCanal() && duracaoSeg > 1.0f) {
    MkvCap cc[MKV_MAX_CAPS];
    int nc = capitulosDoArquivo(cc, MKV_MAX_CAPS);
    if (nc >= 2) {
      float p = anim_clamp(capPos, 0.0f, (float)(nc - 1));
      int i0 = (int)floorf(p), i1 = i0 + 1 < nc ? i0 + 1 : i0;
      double t = cc[i0].inicio + (cc[i1].inicio - cc[i0].inicio) * (p - (float)i0);
      frac = anim_mistura(frac, anim_clamp((float)(t / duracaoSeg), 0.0f, 1.0f), capAnim);
    }
  }

  // --- barra de progresso: a MESMA de todo o player (plrui_barra) -----------
  barraPtrX = bx; barraPtrW = bw;
  if (ponteiroNoPlayer() && a > 0.3f) {
    float folga = ponteiro_tem_toque() ? 44.0f : 14.0f;
    ponteiro_alvo(bx, yBarra - folga, bw, 6.0f + folga * 2.0f, ponteiroBarra, ponteiroBuscar, 0, 0);
    ponteiro_alvo_arrastavel();
  }
  { float bufFrac = filme ? anim_clamp((float)((bOff + video_buffer_fim()) / bTot), 0.0f, 1.0f)
                  : (!ehCanal() && duracaoSeg > 0.0f) ? anim_clamp(video_buffer_fim() / duracaoSeg, 0.0f, 1.0f) : 0.0f;
    // OS CORTES DO TheIntroDB (abertura, resumo, creditos) que o player ja
    // tem: onde cada trecho comeca e acaba, discretos sobre o trilho.
    { float marcas[16];
      float chapTicks[MKV_MAX_CAPS], trechos[BARRA_TRECHOS_MAX * 2];
      int nChap = ticksBarra(chapTicks, filme, bOff, bTot);
      int nTrechos = trechosBarra(trechos, filme, bOff, bTot);
      int nMarcas = (!ehCanal() && ajustes_marcar_cena() && duracaoSeg > 0.0f)
                  ? cenasMarcasBarra(marcas, 16, 0.0, filme ? bTot : duracaoSeg, NULL, NULL)
                  : 0;
      barraProgressoF11(bx, yBarra, bw, frac, bufFrac, chapTicks, nChap,
                        trechos, nTrechos, marcas, nMarcas, a);
#if defined(NV_WEBOS) || defined(NV_HTTP_BUFFER_DIAG)
      { MkvCap capsTmp[2];
        int hasCaps = !ehCanal() && duracaoSeg > 1.0f && capitulosDoArquivo(capsTmp, 2) >= 2;
        float yBuf = hasCaps ? (yBarra - (capAnim > 0.01f ? 96.0f : 38.0f))
                   : (nMarcas > 0 ? yBarra - 18.0f : yBarra);
        bufferDadosDesenhar(bx + bw, yBuf, a); }
#endif
    } }
  desenharCapitulos(agora, bx, bw, yBarra, a, ac);

  // --- O TITULO: o LOGO, e o texto so na falta dele -------------------------
  // (O dono tinha pedido texto em 2026-09; o mockup aprovado em 03/10 volta ao
  // logo, que e o que o resto do app mostra. Logo escuro sai tingido de
  // claro, GFX_MARCA, como no detalhe.) Embaixo do logo, a linha do episodio
  // ("T1E3 · The Head", o codigo em negrito e o nome apagado) ou, num filme,
  // a meta do catalogo com pontos entre os campos.
  // A fileira de capitulos ocupa o lugar do titulo: ele apaga enquanto ela esta aberta.
  float acSemTitulo = ac;
  float escondeTitulo = fmaxf(capAnim, seekAnim);
  ac *= (1.0f - escondeTitulo);
  // Na busca a linha do episodio fica: a MESMA desce do bloco do titulo para a barra.
  int epDesce = !canalSessao && linhaEp[0] && seekAnim > 0.01f && capAnim < 0.99f;
  float yEp = yBarra - 94.0f;
  if (ac > 0.005f) {
    int linhaTexto = ajustes_plr_formato_pos() == PLR_POS_ABAIXO && ajustes_plr_formato() == PLR_FMT_TEXTO;
    float yBase = yBarra - 55.0f;
    const char *marca = (!canalSessao && c) ? artehero_logo_sessao(c) : NULL;
    GLuint logo = marca ? tex_obter_larg_qualquer(marca, 480) : 0;
    { JuntosIlhaResumo jr;
      int emSala = !canalSessao && juntosui_ilha_resumo(&jr) && jr.ativo;
      if (!canalSessao) {
        char m[512] = "";
        metaAdicionar(m, sizeof m, partesRotulo());
        if (c) {
          if (linhaTexto && strspn(c->meta, "0123456789") == 4) {
            char ano[5];
            snprintf(ano, sizeof ano, "%.4s", c->meta);
            metaAdicionar(m, sizeof m, ano);
          } else metaAdicionar(m, sizeof m, c->meta);
          if (linhaTexto) metaAdicionar(m, sizeof m, c->classificacao);
        }
        if (linhaTexto) {
          FormatoMarca selos[5];
          int n = formatoMedido(selos);
          for (int i = 0; i < n; ++i)
            metaAdicionar(m, sizeof m, selos[i] == FMT_ATMOS ? "Atmos" : marca_formato_nome(selos[i]));
          metaAdicionar(m, sizeof m, rotuloAudioLinha());
        }
        if (emSala) {
          char salaMeta[128];
          const char *anf = jr.anfitriao[0] ? jr.anfitriao : i18n("Você");
          snprintf(salaMeta, sizeof salaMeta, i18n("Sala sincronizada · anfitrião: %s"), anf);
          metaAdicionar(m, sizeof m, salaMeta);
        }
        if (m[0]) {
          TxtLinha lm = txt_linha_corta(TXT_PAPEL_CAPTION, m, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, cw * 0.68f);
          yBase -= lm.h;
          txt_desenhar_alpha(lm, cx, yBase, ac * plrui_apoio(GFX_TOK_A(NV_C_GLASS_FG_66)));
          yBase -= 9.0f;
        }
      }
    }
    if (!canalSessao && linhaEp[0]) {
      TxtLinha ep = txt_linha_corta(TXT_PAPEL_BODY_L, linhaEp, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, cw * 0.58f);
      yBase -= ep.h;
      if (epDesce) yEp = anim_mistura(yBase, yEp, seekAnim);
      else txt_desenhar_alpha(ep, cx, yBase, ac);
      yBase -= 20.0f;
    }
    { float hfF = !linhaTexto && ajustes_plr_formato_pos() == PLR_POS_ABAIXO ? fileiraFormato(agora, cx, 0.0f, ac, 1, NULL) : 0.0f;
      if (hfF > 0.0f) { yBase -= hfF; fileiraFormato(agora, cx, yBase, ac, 0, NULL); yBase -= 12.0f; } }
    if (logo) {
      float ar = tex_aspecto(marca), w = 384.0f, h = ar > 0.0f ? w / ar : 64.0f;
      if (h > 64.0f) { h = 64.0f; w = h * ar; }
      gfx_rect((GfxRect){ cx, yBase - h, w, h }, logo,
               tex_marca_escura(marca) ? GFX_MARCA : GFX_TEXTO, 0, 0, 0, 0, .95f, .95f, .97f, ac);
    } else {
      const char *nome = canalSessao ? itemCanal.titulo : (c ? c->titulo : "");
      if (nome && nome[0]) {
        TxtLinha lt = txt_linha_corta(TXT_G52B, nome, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, cw * 0.62f);
        txt_desenhar_alpha(lt, cx, yBase - (float)lt.h, ac);
      }
    }
  }
  ac = acSemTitulo;
  if (epDesce) {
    TxtLinha le = txt_linha_corta(TXT_PAPEL_BODY_L, linhaEp, GFX_TOK_BYTES(NV_C_GLASS_FG), 255,
                                  cw * (seekAnim > 0.5f ? 0.42f : 0.58f));
    txt_desenhar_alpha(le, cx, yEp, anim_mistura(ac, a, seekAnim) * (1.0f - capAnim));
  }
  // Depois do titulo: a miniatura fica POR CIMA dele enquanto a pessoa procura.
  seekrMiniatura(bx, bw, frac, yBarra, a);
  desenharFileiraCap(agora, bx, bw, frac, yBarra, a);

  // --- fileira de BOTOES ---------------------------------------------------
  // P1: rotulos persistentes em TV. Toque e janelas estreitas mantem a grade compacta.
  // Com o foco na barra a fileira desce PLR_DESLIZE/2 e apaga (`fileira`).
  if (fileira > 0.01f && (1.0f - fmaxf(seekAnim, capAnim)) > 0.01f) {
    float x = cx;
    float af = acSemTitulo * fileira * (1.0f - fmaxf(seekAnim, capAnim));
    float dy = playerAnimReduzida() ? 0.0f : (1.0f - fileira) * (float)NV_MOTION_ENTER_DY;
    PlrAcao acoes[PLR_NBTNS]; int nAcoes = transporteAcoes(acoes);
    int toque = transporteToque(), duas = transporteDuasLinhas(), primeira = transportePrimeiraLinha();
    float celulaH = transporteCelulaH(), espaco = 12.0f / gfx_escala_ui();
    float diametro = toque ? (PLR_TOQUE_CELULA - 16.0f) / gfx_escala_ui() :
        fminf(48.0f, (cw - (nAcoes - 1) * PLR_BTN_GAP) / nAcoes);
    float yRow = yRowTopo + dy;
    PlrAcaoTV tv[PLR_NBTNS];
    if (!transporteCurto) {
      char tempo[24];
      plrui_tempo(tempo, sizeof tempo, filme ? bTot : duracaoSeg);
      float reserva = txt_largura(TXT_PAPEL_BODY_L, tempo) + txt_largura(TXT_PAPEL_BODY, tempo) + 84.0f;
      for (int j = 0; j < nAcoes; ++j) {
        int id = acoes[j].id;
        tv[j] = plrAcaoMedir(iconeBotao(id), i18n(rotuloBotao(id)), acoes[j].habilitada ? focoB[id] : 0, NULL, 0);
      }
      plrAcaoEncaixar(tv, nAcoes, cw - reserva, PLR_BTN_GAP);
    }
    for (int j = 0; j < nAcoes; j++) {
      int i = acoes[j].id, habilitada = acoes[j].habilitada;
      float f = habilitada ? focoB[i] : 0.0f;
      float alpha = habilitada ? af : af * 0.35f;
      GfxRect r = { x, yRow, diametro, diametro }, alvo = r;
      if (!transporteCurto) {
        alvo = plrAcaoDesenhar(tv[j], x, yRow, alpha);
      } else {
      if (toque) {
        int linha = duas && j >= primeira, inicio = linha ? primeira : 0;
        int colunas = duas ? (linha ? nAcoes - primeira : primeira) : nAcoes;
        float celulaW = cw / colunas;
        alvo = (GfxRect){cx + (j - inicio) * celulaW, yRow + linha * (celulaH + espaco), celulaW, celulaH};
        r = (GfxRect){alvo.x + (celulaW - diametro) * 0.5f,
                      alvo.y + (celulaH - diametro) * 0.5f, diametro, diametro};
      }
      float cyB = r.y + r.h * 0.5f;
      float fgR = (float)((NV_C_GLASS_FG >> 24) & 255) / 255.0f;
      float fgG = (float)((NV_C_GLASS_FG >> 16) & 255) / 255.0f;
      float fgB = (float)((NV_C_GLASS_FG >> 8) & 255) / 255.0f;
      float inR = (float)((NV_C_OSK_FOCUS_INK >> 24) & 255) / 255.0f;
      float inG = (float)((NV_C_OSK_FOCUS_INK >> 16) & 255) / 255.0f;
      float inB = (float)((NV_C_OSK_FOCUS_INK >> 8) & 255) / 255.0f;
      float kr = anim_mistura(fgR, inR, f);
      float kg = anim_mistura(fgG, inG, f);
      float kb = anim_mistura(fgB, inB, f);
      if (f > 0.02f) {
        if (toque) plrui_pilula_foco(r, alpha * f);
        else gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_OSK_FOCUS_PAPER), alpha * f);
      }
      if (toque && f < 0.98f) plrui_disco_osd(r, alpha * (1.0f - f));
      float tamanho = toque ? 64.0f / gfx_escala_ui() : anim_mistura(22.0f, 20.0f, f);
      gfx_icone((GfxRect){r.x + (diametro - tamanho) * 0.5f, cyB - tamanho * 0.5f, tamanho, tamanho},
                iconeBotao(i), kr, kg, kb, alpha * anim_mistura(0.78f, 0.96f, f));
      }
      if (ponteiroNoPlayer() && af > 0.3f)
        ponteiro_alvo(alvo.x, alvo.y, alvo.w, alvo.h, habilitada ? ponteiroBotao : NULL,
                      habilitada ? ponteiroAtivarBotao : ponteiroBotaoInativo, i, 0);
      if (!toque) x += alvo.w + PLR_BTN_GAP;
    }
    if (transporteCurto && !barraFoco && transporteHabilitado(botao)) {
      char atual[24], dur[24], total[32];
      plrui_tempo(atual, sizeof atual, (float)(bOff + (posVisSolto ? posVis : posSeg)));
      plrui_tempo(dur, sizeof dur, filme ? (float)bTot : duracaoSeg); snprintf(total, sizeof total, "/ %s", dur);
      float reserva = txt_largura(TXT_G22M, atual) + txt_largura(TXT_G22M, total) + 32.0f;
      if (cw > reserva) {
        TxtLinha l = txt_linha_corta(TXT_G21B, i18n(rotuloBotao(botao)), GFX_TOK_BYTES(NV_C_GLASS_FG), 255, cw - reserva);
        txt_desenhar_alpha(l, cx, cyTempo - (float)l.h * 0.5f, af * 0.92f);
      }
    }
  }

  // --- tempo -----------------------------------------------------------------
  // Com o OSD inteiro: "1:12:40 / 2:37:00" na linha dos botoes, o decorrido
  // claro (24/600 a 92%) e "/ total" apagado. Na busca so com a barra: o
  // decorrido a esquerda e, a direita, o que falta ("-1:16:40") — ou o total,
  // com o Seekr, cuja ilha ja diz o que falta.
  {
    char t1[24], t2[32], d[24];
    if (ehCanal()) {
      TxtLinha l = txt_linha(TXT_ILHA_NOME, i18n("AO VIVO"), GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
      txt_desenhar_alpha(l, cx + cw - l.w, cyTempo - (float)l.h * 0.5f, a * 0.92f);
    } else {
      double curPlay = (capAnim > 0.01f && !scrubbing) ? (double)posSeg : (posVisSolto ? (double)posVis : (double)posSeg);
      if (scrubbing && capAnim > 0.01f) curPlay = scrubInicio;
      plrui_tempo(t1, sizeof t1, (float)(bOff + curPlay));
      plrui_tempo(d, sizeof d, filme ? (float)bTot : duracaoSeg);
      snprintf(t2, sizeof t2, "/ %s", d);

      float showRegularTime = 0.0f, showScrubTime = 0.0f, showSoloTime = 0.0f;
      plrTempoAlfas(cheio, scrubbing, seekAnim, &showRegularTime, &showScrubTime, &showSoloTime);
      if (showRegularTime > 0.01f) {
        TxtLinha l2 = txt_linha(transporteCurto ? TXT_G22M : TXT_PAPEL_BODY, t2, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
        TxtLinha l1 = txt_linha(TXT_PAPEL_BODY_L, t1, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
        float xr = cx + cw - (float)l2.w, y = cyTempo - (float)l1.h * 0.5f;
        txt_desenhar_alpha(l2, xr, y + l1.h - l2.h, a * showRegularTime * plrui_apoio(GFX_TOK_A(NV_C_GLASS_FG_66)));
        txt_desenhar_alpha(l1, xr - 6.0f - (float)l1.w, y, a * showRegularTime);
#ifdef NV_TPK
        if (vooAtivo && !scrubbing) plrui_anel(xr - 6.0f - l1.w - 24.0f, cyTempo, 24.0f, 0, agora, a * showRegularTime);
#endif
      }
      if (showScrubTime > 0.01f) {
        char fStr[24], remTxt[48];
        double remSeg = (filme ? bTot - bOff : (double)duracaoSeg) - (posVisSolto ? (double)posVis : (double)posSeg);
        if (remSeg < 0.0) remSeg = 0.0;
        plrui_tempo(fStr, sizeof fStr, (float)remSeg);
        snprintf(remTxt, sizeof remTxt, i18n("faltam %s"), fStr);
        TxtLinha lr = txt_linha(TXT_PAPEL_BODY_L, remTxt, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
        txt_desenhar_alpha(lr, cx + cw - (float)lr.w, yBarra + 62.0f, a * showScrubTime);
      }
      if (showSoloTime > 0.01f) {
        char r[32];
        TxtLinha l1 = txt_linha(TXT_G18M, t1, GFX_TOK_BYTES(NV_C_GLASS_FG), 255), l2;
        if (ajustes_seekr_ligado()) snprintf(r, sizeof r, "%s", d);
        else { char f[24]; plrui_tempo(f, sizeof f, (filme ? bTot - bOff : duracaoSeg) - posSeg); snprintf(r, sizeof r, "\xe2\x88\x92%s", f); }
        l2 = txt_linha(TXT_G18M, r, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
        txt_desenhar_alpha(l1, cx, yBarra + 54.0f, a * showSoloTime * 0.92f);
#ifdef NV_TPK
        if (vooAtivo && !scrubbing)
          plrui_anel(cx + l1.w + 26.0f, yBarra + 54.0f + l1.h * 0.5f, 24.0f, 0, agora, a * showSoloTime);
#endif
        txt_desenhar_alpha(l2, cx + cw - l2.w, yBarra + 54.0f, a * showSoloTime * 0.55f);
      }
    }
  }

  // Island clock + Termina as keeps playing posSeg (not preview cursor) across P1, P2a, and P2b.
  { double remPlay = vel_tempo_real((filme ? bTot - bOff : (double)duracaoSeg) - (scrubbing ? scrubInicio : (double)posSeg), velMed.efetiva);
    float relIlha = (cheio > 0.01f || capAnim > 0.01f || seekAnim > 0.01f)
                  ? (a * fmaxf(cheio, fmaxf(capAnim, seekAnim))) : 0.0f;
    plrilha_relogio(relIlha, ehCanal() ? -1.0 : remPlay);
    // M2: com so a barra de pe a capsula fica em repouso (hora e avatar) e
    // cresce com a busca ou com os controles inteiros.
    if (!ehCanal() && cheio < 0.99f && ajustes_relogio_ligado()) plrilha_relogio_p0(a); }

  // POSICAO "canto" da fileira de formato (Ajustes > Posicao do formato no
  // player): no alto, no canto OPOSTO ao da ilha, centrada na altura dela, no
  // estilo escolhido. As outras posicoes saem do bloco do titulo, acima.
  if (ajustes_plr_formato_pos() == PLR_POS_CANTO) {
    float acCanto = ac * (1.0f - capAnim) * (1.0f - seekAnim);
    float lw = 0.0f, hf = acCanto > 0.01f ? fileiraFormato(agora, 0.0f, 0.0f, acCanto, 1, &lw) : 0.0f;
    if (hf > 0.0f) {
      GfxRect ir;
      int temIlha = plrilha_rect(&ir);
      float margem = NV_ILHA_MARGEM_D;
      float xx = plrilha_direita() ? margem : NV_VTELA_W - margem - lw;
      float fy = NV_ILHA_Y + (56.0f - hf) * 0.5f + desce;
      float maxW = NV_VTELA_W - margem * 2.0f;
      if (temIlha) {
        maxW = plrilha_direita()
             ? ir.x - 16.0f - margem
             : NV_VTELA_W - margem - (ir.x + ir.w + 16.0f);
        if (!plrilha_direita() && xx < ir.x + ir.w + 16.0f)
          xx = ir.x + ir.w + 16.0f;
      }
      if (maxW > 40.0f) {
        int rec = lw > maxW;
        float af = acCanto;
        if (temIlha && rec && maxW < 180.0f) af *= anim_clamp((maxW - 40.0f) / 140.0f, 0.0f, 1.0f);
        if (af > 0.01f) {
          if (rec) gfx_recorte(xx, fy - 4.0f, maxW, hf + 8.0f);
          fileiraFormato(agora, xx, fy, af, 0, NULL);
          if (rec) gfx_sem_recorte();
        }
      }
    }
  }

  // POR CIMA DE TUDO: o painel de pos-reproducao e o mais recente na tela.
  // Ancorado pela MESMA base do painel de pausa, para nao cair sobre a barra.

  // O BOTAO DE PULAR TAMBEM COM OS CONTROLES EM PE. Ate aqui ele so era
  // desenhado no ramo "tocando limpo" (a <= 0.005, acima) — com os controles na
  // tela ele sumia, mas CONTINUAVA COM O FOCO: qualquer seta dentro da abertura
  // sobe os controles com skipFoco = 1, e o OK seguinte pulava a abertura sem
  // botao nenhum a vista. Visto na C9 em 22/09 (S1E2 de Imperfect Women: o OK
  // que devia pausar deu "seek para 149s", o fim da abertura). A posicao ja
  // acompanha `anim` (sobe acima dos controles), era so a chamada que faltava.
  desenharAcoesEpisodio();
}

#ifdef NV_SHOT_HOOKS
// CAPTURAS (tests/player_glass_shot.c): poe o player num estado de tela sem
// pipeline. `agora` e o relogio do harness (o mesmo passado a desenhar).
void player_shot_video(int sim) { comVideo = sim; shotSemFuro = sim; }
void player_shot_quadro_cru(int sim) { shotQuadroCru = sim; }
void player_shot_engasgos(Uint32 agora, int n) {
  engasgoN = n < PLR_ENGASGO_MAX ? n : PLR_ENGASGO_MAX;
  for (int i = 0; i < engasgoN; i++) engasgoT[i] = agora - 20000u * (Uint32)(i + 1);
  abertoEm = (agora - PLR_ENGASGO_JANELA_MS) | 1u;   // os 2 min da janela sao desta reproducao
}
// O furo de verdade (alfa 0, como na TV) em vez da arte fazendo de video.
void player_shot_furo_real(void) { shotSemFuro = 0; }
void player_shot_canal(const AoVivoEpg *e, int numero, int atrasS, int botaoFoco, int info) {
  shotEpgOk = e != NULL; if (e) shotEpg = *e; shotNumero = numero; shotAtras = atrasS;
  botaoAV = botaoFoco; infoAV = info;
}
void player_shot_favorito(int f) { shotFav = f; }
void player_shot_estado(Uint32 agora, float pos, float dur, int toca, int bt,
                        int barra, int so) {
  recuperacao = (PlrRecuperacao){0};
  posSeg = posVis = pos; posVisSolto = 0;
  if (dur > 0.0f) { duracaoSeg = dur; duracaoReal = 1; }
  tocando = toca; botao = bt; barraFoco = barra; soBarra = so;
  cheio = so ? 0.0f : 1.0f;
  fileira = barra ? 0.0f : 1.0f;
  visivel = 1; ultimoInput = agora; anim = 1.0f; entrada = 1.0f; cine.calado = 0;
  esperandoFonte = 0; erroFonte = 0;

  for (int i = 0; i < PLR_NBTNS; i++) focoB[i] = (!barra && bt == i) ? 1.0f : 0.0f;
}
// Move so o foco (sem zerar molas): o que o controle remoto faz de verdade.
void player_shot_foco(int bt, int barra) { botao = bt; barraFoco = barra; }
void player_shot_toast(Uint32 agora, const char *texto, const char *icone, int ambar, int modo) {
  if (texto) {
    snprintf(toastTexto, sizeof toastTexto, "%s", texto);
    snprintf(toastIcone, sizeof toastIcone, "%s", icone ? icone : "aj_info");
    toastCor = ambar;
  } else { toastTexto[0] = 0; aspecto = modo; }
  toastAte = agora + 60000u;
  visivel = 0; anim = 0.0f; ultimoInput = agora;
}
void player_shot_esconder(void) { visivel = 0; anim = 0.0f; seekAnim = 0.0f; capFoco = 0; capAnim = 0.0f; seekCurva = (PlrCurvaAnim){0}; capFocoCurva = (PlrCurvaAnim){0}; }
void player_shot_retomar(Uint32 agora, double pos, double dur, int foco) {
  posSeg = posVis = (float)pos;
  duracaoSeg = duracaoReal = (float)dur;
  retomarDialogo = 1;
  retomarBotao = foco ? 1 : 0;
  retomarPerguntado = 1;
  retomarPergPos = pos;
  retomarPergDur = dur;
  retomarPergSeekFeito = 0;
  retomarAnim = 1.0f;
  retomarAnimAtivo = 0;
  visivel = 0;
  entrada = 1.0f;
  tocando = 0;
  ultimoInput = agora;
}
// O aviso da ilha que esta no ar ("" sem aviso): a nota do HDR10 (dvtela.h).
const char *player_shot_toast_texto(Uint32 agora) { return toastAte > agora ? toastTexto : ""; }
void player_shot_carregando(int sim) { esperandoFonte = sim; erroFonte = 0; }
void player_shot_recuperacao(int ativo, Uint32 agora, Uint32 esperaMs) {
  recuperacao = (PlrRecuperacao){ .tocou = ativo };
  plr_recuperacao_esperar(&recuperacao, agora, esperaMs);
}
void player_shot_buscando(int sim) {
  if (sim && !scrubbing) scrubInicio = posSeg;
  if (sim) scrubUltimo = SDL_GetTicks();
  if (!sim) scrubInicio = 0.0;
  scrubToque = 0;
  shotBusca = sim; scrubbing = sim; posVisSolto = sim;
  seekAnim = sim ? 1.0f : 0.0f;
  seekCurva = (PlrCurvaAnim){ seekAnim, seekAnim, sim ? 1 : 0, 0.0f };
}
void player_shot_ep(int t, int e, const char *nomeEp, const char *meta) {
  char epCod[32];
  epT = epPedidoT = t;
  epE = epPedidoE = e;
  if (t >= 0 && e > 0) {
    snprintf(epCod, sizeof epCod, i18n("T%d:E%d"), t, e);
    if (nomeEp && nomeEp[0]) snprintf(linhaEp, sizeof linhaEp, "%s \xc2\xb7 %s", epCod, nomeEp);
    else snprintf(linhaEp, sizeof linhaEp, "%s", epCod);
  } else linhaEp[0] = 0;
  if (temFixo) {
    if (nomeEp) snprintf(itemFixo.nomeEpisodio, sizeof itemFixo.nomeEpisodio, "%s", nomeEp);
    if (meta) snprintf(itemFixo.meta, sizeof itemFixo.meta, "%s", meta);
    if (t >= 0 && e > 0) snprintf(itemFixo.tipo, sizeof itemFixo.tipo, "series");
  }
}
void player_shot_opcoes(Uint32 agora, int abrir, int foco, int deCentral) {
  (void)agora;
  if (!abrir) { opcoesFecharAgora(); return; }
  if (deCentral) opcoesReabrirDeCentral();
  else {
    int itens[OP_N], n = opcoesItensVisiveis(itens);
    GfxRect dest = opcoesDestinoRect(itens, n);
    opcoesAbrir(1, foco >= 0 && foco < n ? itens[foco] : OP_PROPORCAO);
    opcoes.foco = foco >= 0 && foco < n ? foco : 0;
    opcoes.focoId = (n > 0 && opcoes.foco < n) ? itens[opcoes.foco] : -1;
    opcoes.p5.estado = M21_ABERTO;
    opcoes.p5.curRect = dest;
    opcoes.p5.curRaio = opcoes.p5.rDestino;
    opcoes.p5.p = 1.0f;
    opcoes.p5.veuA = 1.0f;
    opcoes.p5.formaA = 1.0f;
    opcoes.p5.alfaConteudo = 1.0f;
  }
}
void player_shot_capitulos(Uint32 agora, const MkvCap *caps, int n, int foco, int sel) {
  int cn = (caps && n > 0) ? (n < MKV_MAX_CAPS ? n : MKV_MAX_CAPS) : 0;
  capmkv_aplicar(caps, cn);
  capFoco = foco ? 1 : 0;
  capSel = (sel >= 0 && sel < cn) ? sel : 0;
  capUltSel = capSel;
  capFocoDesde = agora > 300u ? agora - 300u : 0u;
  memset(capTexConhecido, 0, sizeof capTexConhecido);
  capPos = (float)capSel; capPosV = 0.0f;
  capAnim = capFoco ? 1.0f : 0.0f;
  capFocoCurva = (PlrCurvaAnim){ capAnim, capAnim, capFoco, 0.0f };
  if (capFoco) { barraFoco = 1; visivel = 1; ultimoInput = agora; anim = 1.0f; entrada = 1.0f; }
}
void player_shot_thumbs(GLuint centerTex, GLuint prevTex, GLuint nextTex,
                        const GLuint *capTex, int nCapTex) {
  shotThumbCenter = centerTex;
  shotThumbPrev = prevTex;
  shotThumbNext = nextTex;
  shotCapTexN = (capTex && nCapTex > 0) ? (nCapTex < MKV_MAX_CAPS ? nCapTex : MKV_MAX_CAPS) : 0;
  for (int i = 0; i < shotCapTexN; i++) shotCapTex[i] = capTex[i];
}
void player_shot_motion_ler(float *outAnim, float *outCheio, float *outSeek,
                            float *outCap, int *outOpEstado, float *outOpP,
                            float *outOpVeu) {
  if (outAnim) *outAnim = anim;
  if (outCheio) *outCheio = cheio;
  if (outSeek) *outSeek = seekAnim;
  if (outCap) *outCap = capAnim;
  if (outOpEstado) *outOpEstado = opcoes.p5.estado;
  if (outOpP) *outOpP = opcoes.p5.p;
  if (outOpVeu) *outOpVeu = opcoes.p5.veuA;
}
#endif

// BRILHO DA INTERFACE DO PLAYER (esmaecer.h): o fator de cor que app.c aplica
// (gfx_osd_mult) a tudo o que o player desenha por cima do video. O degrau
// automatico so vale com o filme tocando e a barra parada.
// UI EM HDR (esmaecer.h): o fator de app.c (gfx_hdr_ui) enquanto o video esta
// em HDR/DV. Android e webOS dizem o hdrType real; o .tpk responde "none" e o
// .wgt "desconhecido", e la fica desligado.
float player_ui_hdr(void) {
  // Sem video no ar (parou, trocando, falhou) a atenuacao sai: o backend guarda
  // o hdrType antigo ate o proximo abrir.
  // Com o quadro congelado atras do cartao de erro (video_pronto) a atenuacao fica.
  if (!video_ativo() || video_falhou() || (erroFonte && !video_pronto())) return 1.0f;
  return ajustes_hdr_ui() ? esmaecer_brilho_hdr(video_hdr(), video_tem_dolby_vision()) : 1.0f;
}
float player_osd_brilho(void) {
  Uint32 agora = SDL_GetTicks();
  return esmaecer_brilho_osd(ajustes_brilho_player(),
                             agora > ultimoInput ? agora - ultimoInput : 0u,
                             tocando);
}
