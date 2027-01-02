#include "faixas.h"
#if defined(NV_TPK) || defined(NV_WEBOS)
#include "mkvfix.h"
#else
#endif
#include "legfontes.h"
#include "ponteiro.h"
#include "rolagemtoque.h"
#include "telefoneui.h"
#include "idioma.h"
#include "player.h"
#if defined(NV_TPK) || defined(NV_WEBOS)
#include "pausao.h"
#else
#endif
#include "video.h"
#include "rede.h"
#include "atrasoaudio.h"
#define NV_PASSO_DEFINIR
#include "passo.h"
#include "xtream.h"
#include "addons.h"
#include "gfx.h"
#include "text.h"
#include "anim.h"
#include "focovivo.h"
#include "plracao.h"
#include "layout.h"
#include "teclavoltar.h"
#include "legenda.h"
#include "mkvass.h"
#include "tbburn.h"
#include "assrender.h"
#include "ajustes.h"
#include "audsync.h"
#include "legenda2.h"
#include "catalogo.h"
#include "linguas.h"
#include "video_faixa_rotulo.h"
#include "audioescolha.h"
#include "plrui.h"
#include "plrcurva.h"
#include "plrilha.h"
#include "modal21.h"
#include "nv_tokens.h"
#include "legendasui.h"
#include "legsync.h"
#include "legauto.h"
#include "farolconsent.h"
#include "perfis.h"
#include "ialegenda.h"
#include "ialegtrad.h"
#include "ialegtrad_base.h"
#include "legtemp.h"
#include "legmemoria.h"
#include "cacheboost.h"
#include "modonoite.h"
#include "velocidade.h"
#include "faixasmkv.h"
#include "audioext.h"
#if defined(NV_TPK) || defined(NV_WEBOS)
#include "dts/doador_tpk.h"
#include "dts/dts_hls_tpk.h"
#else
#endif
#include "audioextlista.h"
#include "audioextaddons.h"
#if defined(NV_TPK) || defined(NV_WEBOS)
#else
#include "audioextep.h"
#endif
#include "tex_cache.h"
#include "ctxlista.h"
#include "streams.h"
#include "farolacao_audio.h"
#include <limits.h>
#include <stdlib.h>
#define NV_ESCALA_TELA   // o arquivo inteiro mede pela tela virtual (escala.h)
#include "escala.h"
#include "folhaplr.h"
#include "badges.h"
#include "audioinfo.h"
#include "assperf.h"   // ASS_NOVO: the new engine's Subtitles > Style rows
#include "legimagem.h"
#include <stdio.h>
#include <string.h>
#include <strings.h>

// 1400 e nao 1180: com a terceira coluna, "Muito pequena" e "Escuro 100%" nao
// cabiam no espaco do valor e saiam cortados. A folha de AUDIO, que tem uma
// coluna so, usa uma fracao disto — ver faixas_desenhar.


// 3 e nao 2: a folha de legenda tem a LISTA e o ESTILO, e FX_COL_ESTILO e o
// indice 2. Com dois slots a coluna de estilo escrevia fora do vetor.
static int aberta, coluna, foco[3];
// #202: foco na linha da velocidade e o ultimo valor pedido pela folha.
static int velFoco, velPedidaUi = VEL_NORMAL, volFoco, noiteFoco, atrasoFoco, legAtalhoFoco;
#ifdef NV_ATRASO_MEM
#include "atrasoaudio.inc"
#endif
static char atrasoTitulo[64];   // titulo dono do atraso do audio pedido
#ifndef NV_VIDEO_AUDIO_ATRASO_STUB_EXTERN
__attribute__((weak)) int  video_audio_atraso_suportado(void) { return 0; }
__attribute__((weak)) int  video_audio_atraso_obter(void) { return 0; }
__attribute__((weak)) void video_audio_atraso_definir(int ms) { (void)ms; }
#endif
// ROLAGEM POR COLUNA, em LINHAS (nao em pixels): a folha desenhava todas as
// faixas a partir do topo e o painel tem altura limitada — com muitas legendas
// as ultimas caiam fora do painel e da tela. O foco chegava nelas, os olhos
// nao. Guardar quantas linhas foram roladas e o suficiente porque a altura da
// linha e fixa.
static int rolagem[3];
#ifdef NV_TOUCH_UI
static ToqueRolagem toqueAudio;
static float toqueAudioOffset;
static int toqueAudioRolar(const PonteiroRolagem *e) {
  if (!aberta || faixas_estilo_topo()) return 0;
  return toquerol_evento(&toqueAudio, e);
}
#endif
// Quantas linhas cabem no painel. Calculada no desenho (depende da altura
// escolhida ali) e lida pelo tratamento de tecla, que roda antes.
static int visiveis = 8;
static void ajustarRolagem(void);
// "From another source" pages (faixas_fonte.inc).
static void exReconstruir(void);
static void exFechar(void);
#if defined(NV_TPK) || defined(NV_WEBOS)
static void exAbrir(int g);
#else
static void exAbrir(void);
#endif
static void hubAbrir(int col);
static int  hubAberto(void);
static int  hubVoltar(void);
static int  hubFoiOutra(void);
static int  hubReguaFechou(void);
static void hubTecla(const SDL_Event *e);
static int trPagina;
static const char *trResumo(void);
static void trAbrir(void);
static void trAgendarBase(void);
static void trBasePendenteQuadro(void);
static void trBasePendenteCancelar(void);
static void trTecla(const SDL_Event *e);
static int hubRetida;

static int exPagAtiva(void);
static void exEvento(const SDL_Event *e);
static void exPasso(Uint32 agora);
#if defined(NV_TPK) || defined(NV_WEBOS)
#else
static void exEpPreparar(void);
#endif
static float anim;
static float veuA;
// 0..1: a folha de legenda virando a BARRA DE ESTILO no topo (barra_desenhar).
static float animTopo;
#define FX_BARRA_COLS 4
// As cores das legendas, na ordem de VIDEO_LEG_CORES (a mesma de player.c).
static void corLegenda(int i, int *r, int *g, int *b) {
  unsigned c = video_leg_cor_rgb(i);
  *r = (c >> 16) & 255; *g = (c >> 8) & 255; *b = c & 255;
}

// Qual legenda EXTERNA (OpenSubtitles) esta valendo, em indice da lista
// combinada — ou -1 quando a ativa e embutida ou nao ha nenhuma.
//
// Isto vive aqui e nao no video.c porque o pipeline nao devolve essa
// informacao: video_legenda_externa manda o setSubtitleSource com a URL e o
// legAtual do video.c fica intocado, apontando para a legenda EMBUTIDA de
// antes. Sem esta variavel, escolher uma legenda do OpenSubtitles fazia a
// marca de "ativa" ficar em outra linha (ou em "Desativada") e a folha
// reabria com o foco no lugar errado — a legenda certa tocava, so a folha
// mentia sobre qual era.
static int legExterna = -1;
// F04: opaque identity of the active external subtitle (legendasui_id_addon),
// so the selector marks it by identity even if the addon list was replaced.
static char legExternaId[24];

// LEGENDA EMBUTIDA ASS PELO OVERLAY (#92, fase 3). `legOverlay` e o indice da
// faixa embutida cujo texto o mkvass.c esta colhendo do MKV por Range para o
// overlay do app desenhar — o pipeline da TV fica com a legenda DESLIGADA
// (video_escolher_legenda(-1)), entao video_legenda_atual() diz -1 e, sem
// esta variavel, a folha marcaria "Nenhuma" como ativa. Mesmo motivo do
// legExterna acima.
//
// `legOverlayNoGo` e a faixa em que o mkvass DESISTIU (arquivo sem indice da
// legenda, servidor sem Range): a folha voltou a entregar a faixa ao pipeline
// e mostra o motivo; escolher a mesma faixa de novo vai direto ao pipeline,
// sem tentar outra vez.
//
// Na LG o player nativo e silenciado enquanto o app coleta e compoe a faixa;
// em no-go, a selecao volta ao uMS. NA SAMSUNG ESTE RAMO NAO RODA: o
// video_tizen.c nao preenche `codec`, entao ehAss e sempre falso la e a faixa
// vai ao AVPlay, cujo texto o player desenha pelo onsubtitlechange (#122).
static int legOverlay = -1, legOverlayNoGo = -1;

// Faixa embutida escolhida ANTES de a sonda do cabecalho voltar (#92, webOS
// 25). Sem a sonda nao se sabe o codec nem o ordinal, e a 1.4.2 mandava a
// faixa para a TV EM SILENCIO — sem log, sem aviso — e la ficava: era o "liga
// e desliga, metade da frase" do relato, numa TV em que o buffer demorava a
// dar os 20 s que disparavam a sonda. Agora a faixa vai a TV so ENQUANTO a
// sonda corre (disparada na hora); quando ela volta, faixas_atualizar decide
// e diz no log por que ficou onde ficou.
static int legOverlayEsperando = -1;
// The probe came back while the player was being reopened on the same source
// (owner 23/11/2026, log 11): the TV's track list was empty or reset, so the
// decision waits for it - from that moment, at most LEG_ESPERA_REAB_MS.
#define LEG_ESPERA_REAB_MS 6000u
static Uint32 legOverlayEsperaReab;   // 0 = not waiting

// LEGENDA AUTOMATICA DA SESSAO (#129): 1 do inicio de uma reproducao ate a
// decisao (ligou, nao havia o que ligar, ou a pessoa escolheu na folha).
// `legAutoDesde` e o instante em que o video ficou pronto, base dos prazos.
static int legAuto;
// Busca parcial so com SDH (Evitar SDH ligado): a automatica avaliou e nao
// tem NADA utilizavel agora — so espera reserva que talvez nem chegue. Nesse
// estado a temporaria do replay pode agir: se a automatica fechar depois,
// escolherLegenda limpa legTempDona e a posse passa para ela, sem disputa.
static int legAutoSemComum;
// Desempate das candidatas pelo worker (IA via API): pedido UMA vez por
// reproducao, quando ha mais de uma do idioma. Nunca se espera a resposta —
// a decisao sai com as regras locais e, se o veredito ja chegou valido, a
// ordem dele so desempata (o scoring local continua mandando: o primeiro
// de pontuacao maxima vence, e a reordenacao so escolhe QUEM empata).
static unsigned legIaGeracao;
static int legIaPedido;
// Impressao do lote pedido: soma ordenada dos hashes das urls das candidatas
// copiadas. Lista muda no meio da busca (entra resultado, perfil troca)? A
// impressao nao bate e o veredito velho e descartado — indice de uma lista
// que ja nao e a mesma nunca se aplica.
static uint64_t legIaImpressao;
static int legIaImpressaoN;
enum { LEG_IA_MAX = 24 };   // limite do pedido /v1/ia/legenda
static Uint32 legAutoDesde;

// NO-GO PASSAGEIRO x DEFINITIVO. Um Range que falhou (rede, timeout, 5xx,
// freio do CDN, o servidor que devolveu o arquivo inteiro uma vez) nao e
// motivo para entregar a faixa a TV DE VEZ: o mkvass tenta de novo com recuo
// (mkvass_recuo_ms: 2, 5, 15, 30, 60 s...), SEM LIMITE enquanto a faixa estiver
// escolhida. Nas primeiras MKVASS_TENTATIVAS_OVERLAY o overlay fica com o que
// ja colheu; dali em diante (ou logo, se nao colheu nada) a TV desenha POR
// ENQUANTO (`legOverlayTV`) e, quando uma tentativa volta a entregar fala
// nova, a faixa volta ao app. So o definitivo (nao e MKV, codec, sem indice,
// Range recusado de novo, recusa HTTP definitiva) devolve a faixa de vez, com o
// motivo no log e no aviso. Contado por ESCOLHA de faixa; `legOverlayFalhas`
// zera quando chega fala nova (`legOverlayColhidos` e a marca).
//
// #92, 1.4.5: tres falhas seguidas davam "a TV vai desenhar (falha de rede)"
// e a faixa ficava na TV — que corta metade das falas — ate o fim do episodio.
static int legOverlayFalhas, legOverlayRecusas, legOverlayNoGoEstado;
static int legOverlayTV, legOverlayColhidos;

int faixas_legenda_overlay(void) {
#ifdef NV_TPK
  // The .tpk host supplies text callbacks, not a firmware caption plane.
  // Keep collected cues visible while waiting for callbacks or retrying;
  // the primary renderer uses callbacks only when no collected cue is active.
  return 1;
#else
  return !legOverlayTV;
#endif
}

static Uint32 legOverlayRetomar;       // 0 = nada agendado

static int ehAss(const VideoFaixa *f) {
  return f && (!strncmp(f->codec, "S_TEXT/ASS", 10) || !strncmp(f->codec, "S_TEXT/SSA", 10));
}

// #421: texto embutido usa o mesmo overlay das externas. Android ja recebe
// os cues do Media3; la so ASS continua pelo colhedor.
#ifdef NV_ANDROID
// TorBox burn-in (tbqueima.h): TorBox's stream has no subtitle tracks, so the
// file's text tracks come to the app while burned.
#include "tbqueima.h"
#define FX_TEXTO_OVERLAY (tbq_ativo())
#else
#define FX_TEXTO_OVERLAY 1
#endif
// PGS: o app decodifica e desenha (imgsub) no .tpk, na LG e no Android (o
// Media3 so entrega o bitmap como cue, que o nativeLegenda nao le).
static int codecImagem(const char *c) {
  return c && (!strcmp(c, "S_HDMV/PGS") || !strcmp(c, "S_VOBSUB") || !strcmp(c, "S_DVBSUB") ||
               !strcmp(c, "hdmv_pgs_subtitle") || !strcmp(c, "dvd_subtitle"));
}
static int ehPgs(const VideoFaixa *f) {
#if defined(NV_TPK) || defined(NV_WEBOS) || defined(NV_ANDROID)
  return f && faixasmkv_imagem_overlay(f->codec);
#else
  (void)f; return 0;
#endif
}
static int vaiOverlay(const VideoFaixa *f) {
#ifdef NV_ANDROID
  /* No Android o ordinal da lista nao identifica a TrackEntry: sem o
   * TrackNumber vindo do Format.id, o mkvass colheria a faixa errada. */
  if (!f || f->stream_id <= 0) return 0;
  /* Arquivo do aparelho (pendrive): o mkvass colhe pela rede e recusa esse
   * endereco. Quem desenha e o Media3, sem o estilo do ASS; assumir aqui
   * deixaria a pessoa sem legenda nenhuma. */
  if (rede_url_local(video_url_atual())) return 0;
#endif
  return f && (faixasmkv_overlay(f->codec, FX_TEXTO_OVERLAY) || ehPgs(f));
}

// O overlay do app assume a faixa embutida `i` (ordinal `ord` no arquivo): a
// legenda nativa da TV e DESLIGADA quando o texto chegar (-1 manda
// setSubtitleEnable false ao uMS / desliga no AVPlay) e o mkvass comeca a
// colher. A linha de log e a prova de que o app assumiu — se a TV continuar
// desenhando por cima, o firmware ignorou o setSubtitleEnable, e isso e
// outro bug (a resposta do uMS sai logo abaixo como "[video] {...}").
static void overlayAssumir(int i, int ord) {
  // Bancadas do seletor tambem ligam faixas sem o controlador de traducao.
  extern void ialegtrad_overlay(const VideoFaixa *) __attribute__((weak));
  if (xtream_url_limitada(video_url_atual())) { video_escolher_legenda(i); return; }
  const VideoFaixa *f = video_legenda(i);
  int texto = f && f->numero >= 0 && !ehAss(f) && !ehPgs(f);
  // Texto: a TV segura a legenda enquanto a rede ainda nao entregou cues.
  video_escolher_legenda(texto ? i : -1);
  if (ialegtrad_overlay) ialegtrad_overlay(f);
#ifdef NV_ANDROID
  (void)ord;
  mkvass_iniciar(video_url_atual(), f->stream_id);
#else
  mkvass_iniciar_ordinal(video_url_atual(), ord);
#endif
  legOverlay = i;
  legOverlayFalhas = legOverlayRecusas = 0; legOverlayRetomar = 0;
  legOverlayTV = texto; legOverlayColhidos = 0;
  printf("[legenda] faixa %d (%s, %s) -> app: %s %d; %s\n",
         i, f ? f->rotulo : "?", f ? f->codec : "?",
#ifdef NV_ANDROID
         "trilha", f ? f->stream_id : -1,
#else
         "ordinal", ord,
#endif
         texto ? "TV enquanto aguarda texto" : "legenda nativa desligada");
  fflush(stdout);
}

// Por que a faixa embutida `i` NAO vai ao overlay do app. Uma string, para o
// log e para a folha nao divergirem.
static const char *motivoTV(int i) {
  const VideoFaixa *f = video_legenda(i);
  int sond = video_mkv_sondado();
  if (!f) return "faixa inexistente";
  if (!video_url_atual()[0]) return "sem URL da fonte";
  if (i == legOverlayNoGo) return "mkvass ja desistiu desta faixa nesta sessao";
  if (sond == 2) return "fonte nao e MKV (nao ha sonda)";
  if (sond == 0) return "sonda do cabecalho ainda nao voltou";
  if (!f->codec[0]) return "sonda voltou sem par para esta faixa (ver [mkv] legendas da TV x arquivo)";
  if (!vaiOverlay(f)) return FX_TEXTO_OVERLAY ? "codec nao e de texto (ASS/SRT/WebVTT): a TV desenha"
                                               : "codec nao e ASS/SSA: a TV desenha bem";
  if (video_legenda_ordinal_mkv(i) < 0) return "sem ordinal no arquivo";
  return "?";
}


// --- A PILULA DA LEGENDA AUTOMATICA (dono, 04/10) -----------------------------
// "Quando clicar na linguagem o componente tem que diminuir para avisar o que
// ta fazendo": escolhida a legenda (ou decidida sozinha), a ilha da folha ENCOLHE
// numa pilula (a mesma mola de plrilha.c: o ultimo corpo sai com o alfa caindo
// enquanto a forma vira a pilula) e narra: "Procurando legendas em Portugues…"
// -> "Sincronizando…" -> "Legenda aplicada · OpenSubtitles" (e some), ou "Nenhuma
// legenda em Portugues" com o OK de volta para a lista. Cada estado fica no
// minimo PIL_MIN_MS na tela, senao uma legenda que baixa em 200 ms piscaria.
enum { PIL_OFF = LEGSYNC_PIL_OFF, PIL_PROCURANDO, PIL_SINCRONIZANDO, PIL_APLICADA, PIL_FALHOU };
#define PIL_FALHOU_MS   8000u
#define PIL_APLICADA_MS LEGSYNC_PIL_APLICADA_MS
#define PIL_SEMSYNC_MS  LEGSYNC_PIL_SEMSYNC_MS
// A referencia de um longa leva minutos (um Range por fala, legsync.c): a
// ilha diz "Sincronizando…" uns segundos, volta para o relogio e fica fechada
// enquanto o plano trabalha; so o aviso final reabre (legsync_pil_passo).
static int emTroca;
// Legenda temporaria (legtemp.h): legTempDona = a legenda ligada agora foi
// ligada por faixas_legenda_temporaria e ainda e dela para desligar. Qualquer
// outra escolha (a mao, a automatica) toma a posse: a legenda fica.
static int legTempDona, legTempMexendo;
static Uint32 legTempDesde;
// pil.final: 0 externa nao sincronizada, 1 externa sincronizada (offset aceito
// em vigor), 2 embutida (acompanha o video por natureza).
static LegSyncPil pil;
static int pilBusca, pilFalhaBaixar;
static char pilTexto[200];
static char pilIdioma[16], pilProvedor[64];
static uint64_t pilHash;
static uint64_t pilEsperaHash;   // a legenda que o plano esta tentando (para legauto_lembrar)

static Uint32 pilAgora(void) { return SDL_GetTicks(); }
static void pilIr(int e, Uint32 agora) { if (pil.estado != e) { pil.estado = e; pil.desde = agora ? agora : 1u; } }
static void pilZerar(void) { pil.estado = pil.rastreia = pilBusca = pil.final = pilFalhaBaixar = 0; pil.troca = 0; pilHash = 0; pilTexto[0] = 0; }

// Nome do provedor sem o sufixo de hospedagem ("AIOStreams | ElfHosted" -> "AIOStreams").
static void pilProvedorCurto(const char *src, char *dst, size_t n) {
  size_t k = 0;
  while (src && src[k] && k + 1 < n) { if (src[k] == '|') break; dst[k] = src[k]; k++; }
  while (k && dst[k - 1] == ' ') k--;
  dst[k] = 0;
}

static void pilBuscando(const char *idioma, Uint32 agora) {
  if (pilBusca || pil.rastreia) return;
  pilBusca = 1; snprintf(pilIdioma, sizeof pilIdioma, "%s", idioma);
  pilIr(PIL_PROCURANDO, agora);
}
static void pilFalhou(const char *idioma, Uint32 agora) {
  pilBusca = pil.rastreia = 0;
  snprintf(pilIdioma, sizeof pilIdioma, "%s", idioma);
  pilIr(PIL_FALHOU, agora);
}
static void pilExterna(const Legenda *l) {
  Uint32 agora = pilAgora();
  pilBusca = 0; pil.rastreia = 1; pil.final = 0; pilFalhaBaixar = 0; pil.espera = 0;
  snprintf(pilIdioma, sizeof pilIdioma, "%s", l->idioma);
  pilProvedorCurto(l->provedor[0] ? l->provedor : l->rotulo, pilProvedor, sizeof pilProvedor);
  pilHash = legsync_hash_url(l->url);
  pil.iniciou = agora;
  pil.estado = PIL_OFF;           // recomeca do inicio mesmo se a anterior ainda estava de pe
  pilIr(PIL_PROCURANDO, agora);
}
static void pilEmbutida(const char *rotulo, Uint32 agora) {
  pilBusca = pil.rastreia = 0; pil.final = 2; pil.espera = 0;
  snprintf(pilProvedor, sizeof pilProvedor, "%s", rotulo && *rotulo ? rotulo : i18n("Embutida"));
  pilIr(PIL_APLICADA, agora);
}

static void pilLembrar(void) {
  const CatItem *ci = cat_item(player_indice());
  if (ci && pilHash) legauto_lembrar(ci->imdb[0] ? ci->imdb : ci->titulo, pilIdioma, pilHash);
}

// Sync pedido a mao (seletor/menu): "Sincronizando…" na hora, mesmo ciclo do
// automatico; recusado vira o aviso final direto, sem fingir que trabalhou.
static unsigned pilManualSeq;
static void pilManual(Uint32 agora) {
  LegSyncVisao v = legsync_visao(0);
  pilBusca = 0; pil.rastreia = 1; pil.espera = 0; pil.troca = 0; pil.final = 0; pilFalhaBaixar = 0;
  pil.iniciou = agora; pil.estado = PIL_OFF;
  if (v.manualFase == 3) {
    pil.rastreia = 0;
    pil.final = legsync_pilula_final(&v, pilProvedor, pilTexto, sizeof pilTexto);
    pilIr(PIL_APLICADA, agora);
  } else pilIr(PIL_SINCRONIZANDO, agora);
}

static void pilAtualizar(Uint32 agora) {
  int r;
  LegSyncVisao v;
  unsigned seq = legsync_manual_seq();
  if (seq != pilManualSeq) { pilManualSeq = seq; if (player_aberto()) pilManual(agora); }
  if (!player_aberto()) pil.espera = 0;
  if (pil.estado == PIL_OFF && !pil.espera) return;
  if (pil.estado != PIL_OFF && (!player_aberto() || (pilBusca && !legAuto))) { pilZerar(); return; }
  if (pil.estado != PIL_FALHOU && (pil.rastreia || pil.espera)) {
    v = legsync_visao(0);
    r = legsync_pil_passo(&pil, &v, agora, pilProvedor, pilTexto, sizeof pilTexto);
    if (r & LEGSYNC_PIL_ESCONDEU) pilEsperaHash = pilHash;
    if (r & LEGSYNC_PIL_FINAL_TARDE) { pilHash = pilEsperaHash; pil.rastreia = 0; }
    if (r & LEGSYNC_PIL_LEMBRAR && pilHash) pilLembrar();
    if (r & LEGSYNC_PIL_BAIXAR) { pilFalhaBaixar = 1; pilFalhou(pilIdioma, agora); return; }
    if (r & LEGSYNC_PIL_ZERAR) pilZerar();
    return;
  }
  if (pil.estado == PIL_FALHOU && agora - pil.desde >= PIL_FALHOU_MS) pilZerar();
  else if (pil.estado == PIL_APLICADA && agora - pil.desde >= (pil.final == 0 ? PIL_SEMSYNC_MS : PIL_APLICADA_MS)) pilZerar();
}

// OK na pilula de falha: o caminho de volta para a lista de legendas.
#if defined(NV_TPK) || defined(NV_WEBOS)
// Only with the player's controls and pause panel down: with them up, OK is
// theirs (owner 25/11: OK on the Audio button opened Subtitles for the 8 s
// the "no subtitle" pill stays up — any focused button did).
#else
#endif
int faixas_pilula_tecla(const SDL_Event *e) {
  if (pil.estado != PIL_FALHOU || faixas_aberta() || !player_aberto()) return 0;
#if defined(NV_TPK) || defined(NV_WEBOS)
  if (player_controles_visiveis() || pausao_visivel()) return 0;
#else
#endif
  if (e->type != SDL_KEYDOWN) return 0;
  if (e->key.keysym.sym != SDLK_RETURN && e->key.keysym.sym != SDLK_KP_ENTER) return 0;
#if defined(NV_TPK) || defined(NV_WEBOS)
  printf("[faixas] OK on the no-subtitle pill: the subtitle list\n"); fflush(stdout);
#else
#endif
  pilZerar();
  faixas_abrir_em(1);
  return 1;
}

#ifdef NV_SHOT_HOOKS
// Capturas: poe a pilula num estado fixo (1 procurando, 2 sincronizando,
// 3 aplicada e sincronizada +2,5 s, 4 falhou, 5 aplicada sem sincronia, 0 apaga).
void faixas_shot_pilula(int estado, const char *idioma, const char *provedor, Uint32 agora) {
  pilZerar();
  snprintf(pilIdioma, sizeof pilIdioma, "%s", idioma ? idioma : "");
  snprintf(pilProvedor, sizeof pilProvedor, "%s", provedor ? provedor : "");
  if (estado == 3 || estado == 5) {
    LegSyncVisao v;
    memset(&v, 0, sizeof v);
    v.fase = estado == 3 ? LEGSYNC_ACEITA : LEGSYNC_RECUSADA; v.offsetAutoMs = 2500;
    pil.final = legsync_pilula_final(&v, pilProvedor, pilTexto, sizeof pilTexto);
    estado = PIL_APLICADA;
  }
  pil.estado = estado; pil.desde = agora | 1u;
}
#endif

// PONTEIRO (#99) NA PILULA DE FALHA: nada a focar (ela e o unico botao); o
// alvo existe para o clique virar o OK que faixas_pilula_tecla ja trata — sem
// ele o clique caia no fundo do player (pausar/tocar).
#if defined(NV_TPK) || defined(NV_WEBOS)
// With the controls up the OK key is theirs, so the click opens the list here.
static void ponteiroPilula(int a, int b) {
  (void)a; (void)b;
  if (pil.estado != PIL_FALHOU || faixas_aberta() || !player_aberto()) return;
  pilZerar();
  faixas_abrir_em(1);
}
#else
static void ponteiroPilula(int a, int b) { (void)a; (void)b; }
#endif

static void pilPedir(void) {
  static char texto[200], dir[48];
  char nome[64];
  PlrIlhaPedido p;
  if (aberta) return;
  if (pil.estado == PIL_OFF) {
    Uint32 agora = pilAgora();
    if (legTempDona && legTempDesde && (agora - legTempDesde) < 5500u) {
      memset(&p, 0, sizeof p);
      p.icone = "pl_captions"; p.corIcone = 2;
      p.texto = i18n("Legenda temporária");
      p.direita = i18n("Legendas");
      p.semFim = 1; p.aberta = 1; p.baixa = 1;
      plrilha_pedir(&p);
    }
    return;
  }
  memset(&p, 0, sizeof p);
  snprintf(nome, sizeof nome, "%s", i18n(ling_nome(pilIdioma)));
  switch (pil.estado) {
    case PIL_PROCURANDO:
      snprintf(texto, sizeof texto, i18n("Procurando legendas em %s…"), nome);
      p.respira = 1; break;
    case PIL_SINCRONIZANDO:
      snprintf(texto, sizeof texto, "%s", i18n("Sincronizando…"));
      p.respira = 1; break;
    case PIL_APLICADA:
      // Embutida: acompanha o video. Externa: so o texto que legsyncui montou
      // do estado real; sem sincronia o icone e o aviso ambar, nunca o check.
      if (pil.final == 2 || !pilTexto[0]) snprintf(texto, sizeof texto, i18n("Legenda aplicada · %s"), pilProvedor);
      else snprintf(texto, sizeof texto, "%s", pilTexto);
      if (pil.final == 0 && pilTexto[0]) { p.icone = "pl_triangle-alert"; p.corIcone = 1; }
      else { p.icone = "pl_check"; p.corIcone = 2; }
      break;
    default:
      snprintf(texto, sizeof texto, pilFalhaBaixar ? "%s" : i18n("Nenhuma legenda em %s"),
               pilFalhaBaixar ? i18n("Não deu para baixar a legenda") : nome);
      snprintf(dir, sizeof dir, "%s", i18n("OK abre a lista"));
      p.icone = "pl_triangle-alert"; p.corIcone = 1; p.direita = dir;
      p.ponteiroOk = ponteiroPilula; break;
  }
  p.texto = texto; p.semFim = 1; p.aberta = 1;
  plrilha_pedir(&p);
}

// Chamada quando uma sessao de reproducao nova comeca: a legenda externa e da
// sessao, nao do aparelho. Sem isto o titulo seguinte abriria a folha marcando
// como ativa uma legenda que nao foi escolhida para ele.
// R4: a sincronia automatica (legsync.c) pede OUTRA legenda do mesmo idioma
// quando a escolhida nao fecha com a referencia. Liga pelo mesmo caminho da
// escolha da pessoa. `voltar` devolve a primeira tentada (a escolha original).
static int autoTroca(const char *idioma, const uint64_t *tent, int n, int voltar,
                     char *nome, unsigned tamNome) {
  Legenda *v = malloc(sizeof *v * LEG_MAX);
  int nv, j, k;
  if (!v) return 0;
  nv = addons_legendas_copiar(v, LEG_MAX, NULL, NULL);
  for (j = 0; j < nv; j++) {
    int jaFoi = 0;
    uint64_t h = legsync_hash_url(v[j].url);
    if (!v[j].url[0]) continue;
    if (voltar) { if (n < 1 || h != tent[0]) continue; }
    else {
      if (!idioma || !idioma[0] || !ling_casa(v[j].idioma, idioma)) continue;
      if (ajustes_legenda_evitar_sdh() && (ling_nome_sdh(v[j].arquivo) || ling_nome_sdh(v[j].rotulo))) continue;
      for (k = 0; k < n; k++) if (tent[k] == h) jaFoi = 1;
      if (jaFoi) continue;
    }
    snprintf(nome, tamNome, "%s", v[j].provedor[0] ? v[j].provedor : v[j].rotulo);
    pil.troca = 1;   // a pilula segue em "Sincronizando…" com a nova
    emTroca = 1; faixas_escolher_externa(&v[j]); emTroca = 0;
    pilProvedorCurto(nome, pilProvedor, sizeof pilProvedor); pilHash = h;
    if (pil.espera) pilEsperaHash = h;
    if (pil.estado == PIL_APLICADA && !pil.espera) pilIr(PIL_SINCRONIZANDO, pilAgora());
    free(v);
    return 1;
  }
  free(v);
  return 0;
}

// A troca pedida pela RESERVA POR AUDIO (Android, 06/11): o audio encaixa a
// legenda de add-on com esta URL. Liga pelo mesmo caminho; a pilula segue.
static int autoTrocaUrl(const char *url, char *nome, unsigned tamNome) {
  Legenda *v = malloc(sizeof *v * LEG_MAX);
  int nv, j, ok = 0;
  if (!v || !url || !url[0]) { free(v); return 0; }
  nv = addons_legendas_copiar(v, LEG_MAX, NULL, NULL);
  for (j = 0; j < nv && !ok; j++) {
    if (strcmp(v[j].url, url)) continue;
    snprintf(nome, tamNome, "%s", v[j].provedor[0] ? v[j].provedor : v[j].rotulo);
    pil.troca = 1;
    emTroca = 1; faixas_escolher_externa(&v[j]); emTroca = 0;
    pilProvedorCurto(nome, pilProvedor, sizeof pilProvedor); pilHash = legsync_hash_url(v[j].url);
    if (pil.espera) pilEsperaHash = pilHash;
    if (pil.estado == PIL_APLICADA && !pil.espera) pilIr(PIL_SINCRONIZANDO, pilAgora());
    ok = 1;
  }
  free(v);
  return ok;
}

// O player pode abrir antes da resposta dos add-ons. Guardar só o idioma
// até a primeira fonte válida, sem consultar o worker a cada quadro.
static char idiomaPendenteDoTitulo[16];
static void protegerIdiomaDoTitulo(void) {
  if (!idiomaPendenteDoTitulo[0] || stream_atual() < 0) return;
  stream_continuidade_audio(idiomaPendenteDoTitulo, 0);
  idiomaPendenteDoTitulo[0] = 0;
}
#ifdef NV_ATRASO_MEM
static void hubReguaLargar(void);
#endif
static void reiniciarFaixas(int preservarPrebusca) {
#ifdef NV_ATRASO_MEM
  hubReguaLargar();   // antes de zerar a sessão: o não confirmado não fica
#endif
  trPagina = 0;
  const AudioLembrada *lembrada = audioesc_lembrada();
  snprintf(idiomaPendenteDoTitulo, sizeof idiomaPendenteDoTitulo, "%s",
           lembrada && !player_id_canal()[0] ? lembrada->idioma : "");
  protegerIdiomaDoTitulo();
  legsync_definir_trocador(autoTroca);
  legsync_definir_trocador_url(autoTrocaUrl);
  legExterna = -1; legExternaId[0] = 0; legOverlay = legOverlayNoGo = legOverlayEsperando = -1; legOverlayEsperaReab = 0; aberta = 0;
  legOverlayFalhas = legOverlayRecusas = legOverlayNoGoEstado = 0; legOverlayRetomar = 0;
  legOverlayTV = legOverlayColhidos = 0;
  if (!preservarPrebusca) mkvass_parar();
  legenda_desligar(); legenda_pre_reiniciar();
  legAuto = 1; legAutoDesde = 0; legAutoSemComum = 0; legIaPedido = 0; legIaImpressao = 0; legIaImpressaoN = 0; legIaGeracao++; pilZerar(); pil.espera = 0; ialegtrad_encerrar(); trBasePendenteCancelar();
  legTempDona = 0; legTempDesde = 0;
  legendasui_reiniciar();   // F04: the second subtitle belongs to the session too
  // #202: speed is per playback: a new title starts at 1x.
  volFoco = 0; velFoco = 0; noiteFoco = 0; atrasoFoco = 0; velPedidaUi = VEL_NORMAL; video_velocidade(VEL_NORMAL);
  { const CatItem *ci = player_id_canal()[0] ? NULL : cat_item(player_indice());
    const char *id = ci ? ci->imdb : "";
#ifdef NV_ATRASO_MEM
    somCanal = player_id_canal()[0] != 0;
    // A saida PCM e a faixa da nova sessao ainda podem ser desconhecidas.
    atrasoReiniciar(id[0] && !strcmp(id, atrasoTitulo));
#else
    if (!id[0] || strcmp(id, atrasoTitulo)) video_audio_atraso_definir(0);
#endif
    snprintf(atrasoTitulo, sizeof atrasoTitulo, "%s", id); }
}
void faixas_reiniciar(void) { reiniciarFaixas(0); }
#ifdef NV_ANDROID
void faixas_reiniciar_preparada(void) { reiniciarFaixas(1); }
#endif

// Indice da legenda que a folha deve marcar como ATIVA.
static int legendaAtiva(void) {
  if (legExternaId[0]) {
    char id[24];
    for (int j = 0; j < addons_n_legendas(); j++) {
      legendasui_id_addon(addons_legenda(j), id);
      if (!strcmp(id, legExternaId)) return legExterna = video_n_legenda() + j;
    }
    return legExterna = -1;
  }
  if (legOverlay >= 0) return legOverlay;
  return video_legenda_atual();
}

// FOLHAS SEPARADAS: 0 = so AUDIO, 1 = LEGENDA (lista + estilo).
//
// Elas eram UMA folha com as duas colunas lado a lado, por decisao minha: "duas
// telas obrigariam a sair e voltar para conferir o par". O dono pediu separado,
// e a referencia lhe da razao — a TCL tem um overlay proprio de legenda
// (SubtitleSelectionOverlay), com o seletor de estilo dentro dele. Comparar o
// par audio+legenda ao mesmo tempo era um caso que eu supus e ninguem pediu.

static int modo;
static float chaveAudio, chaveNegrito;
#if ASS_NOVO
static float chaveLibass;
#endif
static int audioOutraVersao(void) { return audioext_url()[0] && (audioext_tocando() || audioext_carregando()); }
static void moverChaves(float dt) {
  if (!aberta) return;
  if (!modo) chaveAudio = anim_mola(chaveAudio, audioOutraVersao(), dt, NV_MOLA_FOCO);
  else if (faixas_estilo_topo()) {
    chaveNegrito = anim_mola(chaveNegrito, !!player_leg_estilo()->negrito, dt, NV_MOLA_FOCO);
#if ASS_NOVO
    chaveLibass = anim_mola(chaveLibass, !!assperf_get(AP_LIBASS), dt, NV_MOLA_FOCO);
#endif
  }
}

// Coluna dentro da folha de LEGENDA: 0 = lista, 1 = estilo.
#define FX_COL_ESTILO 2
static int ctl = -1;       // ESTILO: item cujo controle esta aberto (-1 = a grade)

static int nLinhas(int col);
static void extMontar(int forcar);
static int linhaDaLeg(int i);

// F07: VOLUME ROW at the top of the AUDIO sheet (0-200%, per session). Focus on
// it is `volFoco`; LEFT/RIGHT change it in 10% steps, live. Only focusable
// where the backend has the gain (cacheboost_suportado: Android); elsewhere
// it is drawn dimmed with "Não disponível nesta TV".
// THE SYNC EDITOR (owner, 07/11: set it exactly, easy with the remote): OK on
// the Audio sync row of another version replaces the list with rows. UP/DOWN
// pick a row, LEFT/RIGHT change it, OK confirms and closes, Back cancels and
// puts the offset back. Every change is heard at once (live).
#if defined(NV_TPK) || defined(NV_WEBOS)
enum { SED_OFFSET, SED_PASSO, SED_KAND, SED_DICA, SED_AQUI, SED_ZERAR, SED_SCAN };
#else
enum { SED_OFFSET, SED_PASSO, SED_KAND, SED_DICA, SED_AQUI, SED_ZERAR };
#endif
#define SED_MAXL 8
static int sincEd, sincFoco, sincRep, sincPasso = 1, sincOrig;
#if defined(NV_TPK) || defined(NV_WEBOS)
static unsigned sincAutoVisto;
// SCAN AGAIN'S PICKER (owner 18/11): OK on "Scan again" opens a small overlay
// over the editor (not a page) with Auto and the file's own audio tracks; OK
// on one keeps it for this show (audioext) and scans with it. Back closes it.
#define SCAN_MAX 12
static int scanPag, scanFoco, scanN, scanRol;
#if defined(NV_TPK) || defined(NV_WEBOS)
static DoaRendicao scanF[SCAN_MAX];
#endif
#else
#endif
static const int SED_PASSOS[] = { 10, 100, 1000, 10000, 60000, 600000 };
static int volFocavel(void) { return cacheboost_suportado(); }

// #202: SPEED ROW right below the volume, same anatomy and gesture (LEFT/RIGHT
// step through VEL_LISTA, live). Unlike the volume it is HIDDEN where the
// platform has no speed (no dead row): video_velocidade_suportada.
// `velPedidaUi` is what the person last asked; if the platform refuses
// (LG/.tpk answer later), the row goes away and one notice says why.
// Live channel: no speed (the live edge cannot be outrun).
static int velVisivel(void) { return video_velocidade_suportada() && !player_id_canal()[0]; }
// Visible but dimmed and not focusable while the audio goes out as passthrough
// (Android: ExoPlayer cannot change the tempo of a bitstream it does not decode).
static int velFocavel(void) { return velVisivel() && !video_velocidade_bloqueada(); }

static int noiteVisivel(void) {
  return modonoite_suportado() && (modonoite_capacidade() == MN_CAP_PROCESSA || !player_id_canal()[0]);
}
static int atrasoVisivel(void) {
  return video_audio_atraso_suportado() && !player_id_canal()[0];
}
static int atrasoMs(void) { return video_audio_atraso_obter(); }

static void extMontar(int forcar);
#if defined(NV_TPK) || defined(NV_WEBOS)
static int extMenu(void);
static void auMontar(void);
static int auGrupoDe(const char *l);
static int auLinhaDoGrupo(int g);
static int auTodos;
static uint64_t auAssin;
static Uint32 arqLidoEm, arqAtualEm;
#else
#endif
void faixas_abrir(void) { faixas_abrir_em(0); }

// Abre JA NA COLUNA que o botao pediu. O player tem um icone de audio e um de
// legenda, e os dois abriam esta folha do mesmo jeito, com o foco no audio:
// apertar "legendas" e cair no audio faz os dois botoes parecerem o mesmo
// botao — foi exatamente o que o dono relatou. O painel continua sendo UM so,
// com as duas colunas lado a lado (comparar o par escolhido e o motivo dele
// existir); o que muda e onde o foco comeca.
void faixas_idioma_principal_atualizar(void) {
  int n = video_n_audio(), i = video_audio_atual();
  if (audioext_tocando() || audioext_carregando() || n <= 0) return;
  if (i < 0 || i >= n) i = 0;
  const VideoFaixa *f = video_audio(i);
  audioext_idioma_principal_definir(f ? f->idioma : "");
}
static void partirRotulo(const char *r, char *nome, size_t tn, char *sub, size_t ts);
const char *faixas_audio_resumo(void) {
  static char buf[64];
  char dummy[16];
  int i = video_audio_atual();
  const VideoFaixa *f = i >= 0 ? video_audio(i) : NULL;
  buf[0] = 0;
  if (!f) return "";
  if (f->idioma[0] && ling_tem_nome(f->idioma))
    snprintf(buf, sizeof buf, "%s", i18n(ling_nome(f->idioma)));
  else if (f->rotulo[0])
    partirRotulo(f->rotulo, buf, sizeof buf, dummy, sizeof dummy);
  return buf;
}
void faixas_abrir_em(int col) {
  trPagina = 0;
#ifdef NV_TB_QUEIMA
  video_tpk_tba_soltar();   // a value changed without OK last time is not kept
#endif
  int n;
#if defined(NV_TPK) || defined(NV_WEBOS)
  printf("[faixas] sheet opened: %s\n", col == 1 ? "subtitles" : "audio"); fflush(stdout);
#else
#endif
  faixas_idioma_principal_atualizar();
  if (!aberta) hubRetida = 0;
  aberta = 1;
  modo = (col == 1) ? 1 : 0;
  if (!modo) chaveAudio = audioOutraVersao();
  else {
    chaveNegrito = !!player_leg_estilo()->negrito;
#if ASS_NOVO
    chaveLibass = !!assperf_get(AP_LIBASS);
#endif
  }
  coluna = modo;                 // audio -> col 0; legenda -> col 1
  ctl = -1;
#if defined(NV_TPK) || defined(NV_WEBOS)
  volFoco = 0; velFoco = 0; noiteFoco = 0; atrasoFoco = 0; legAtalhoFoco = 0; sincEd = 0; scanPag = 0;
#else
  volFoco = 0; velFoco = 0; noiteFoco = 0; atrasoFoco = 0; legAtalhoFoco = 0; sincEd = 0;
#endif
  exFechar();
  foco[0] = video_audio_atual();
#if defined(NV_TPK) || defined(NV_WEBOS)
#else
  exEpPreparar();
#endif
  if (!modo) extMontar(1);
#if defined(NV_TPK) || defined(NV_WEBOS)
  // The language rows: open on the playing track's language.
  if (extMenu()) {
    const VideoFaixa *fa = video_audio(video_audio_atual());
    int g, l;
    auTodos = 0; auAssin = 1; arqLidoEm = arqAtualEm = 0; auMontar();
    g = auGrupoDe(fa ? fa->idioma : "");
    l = g >= 0 ? auLinhaDoGrupo(g) : -1;
    foco[0] = l >= 0 ? l : 0;
  }
#else
#endif
  // A legenda pode estar desligada (-1); a primeira linha da coluna e sempre
  // "Desativada", entao o indice da lista e deslocado em um.
  foco[1] = linhaDaLeg(legendaAtiva()) + 1;
  // Abriu a folha de LEGENDAS: e agora que idioma, codec e ordinal importam.
  // A sonda esperava 20 s de buffer (video.c) — numa fonte lenta a folha
  // abria com "Legenda 1..N" e sem selo ASS, e a escolha ia a TV.
  if (modo) {
    video_sondar_mkv_agora();
    legendasui_definir_traducao(trResumo, trAbrir, trAgendarBase, trBasePendenteCancelar);
    legendasui_abrir();
  }
  // Clamp nas duas colunas. A lista de legendas CRESCE durante a sessao (as do
  // OpenSubtitles chegam depois) e a de audio so existe apos o sourceInfo:
  // guardar um indice de antes e reabrir sem conferir poe o foco fora do vetor.
  { int c; for (c = 0; c < 3; c++) {
      n = nLinhas(c);
      if (foco[c] >= n) foco[c] = n > 0 ? n - 1 : 0;
      if (foco[c] < 0)  foco[c] = 0;
    rolagem[c] = 0;
#ifdef NV_TOUCH_UI
    toquerol_limpar(&toqueAudio); toqueAudioOffset = 0;
#endif
    } }
  // No track list yet (the audio list arrives after the first frames): the
  // volume row is the only thing to focus.
  if (!modo && !nLinhas(0) && volFocavel()) volFoco = 1;
  else if (!modo && !nLinhas(0) && velFocavel()) velFoco = 1;
  else if (!modo && !nLinhas(0) && noiteVisivel()) noiteFoco = 1;
  else if (!modo && !nLinhas(0) && atrasoVisivel()) atrasoFoco = 1;
  hubAbrir(col);
}

int faixas_aberta(void) { return aberta; }
int faixas_estilo_controle(void) { return ctl; }
int faixas_estilo_topo(void) { return aberta && modo && coluna == FX_COL_ESTILO; }
float faixas_anim(void) { return anim; }
void faixas_aba_estilo(int estilo) {
  if (!aberta || !modo || trPagina) return;
  coluna = estilo ? FX_COL_ESTILO : 1;
  ctl = -1;
}
int faixas_teste_foco(int *col, int *vol, int *vel) {
  if (col) *col = coluna;
  if (vol) *vol = volFoco;
  if (vel) *vel = velFoco;
  return aberta ? foco[coluna] : -1;
}

// CANAL AO VIVO NAO TEM LEGENDA DE ADDON (dono, 03/10: "a legenda ta errada,
// ta pegando e uma de filmes"). A lista de addons.c e GLOBAL: guarda o que o
// ultimo filme/episodio pediu, e abrir um canal nao pede de novo (tocarCanal),
// entao a folha do canal listava o OpenSubtitles do filme anterior. No canal
// so valem as faixas do proprio fluxo (closed caption, DVB). tests/faixas_canal.
static int nLegAddon(void) { return player_id_canal()[0] ? 0 : addons_n_legendas(); }
static int nLegendas(void) {
  int n = video_n_legenda() + nLegAddon();
  return n;
}

// ORDEM DA LISTA: as embutidas de dialogo, depois as de LETREIROS ("Signs &
// Songs", forced), depois as dos addons. A faixa de letreiros so traduz placas
// e musicas; no topo da lista ela era a primeira "Português" que a pessoa
// escolhia, e a legenda parecia sumir no meio da conversa. `k` e a posicao na
// lista mostrada (sem a linha "Nenhuma"); devolve o indice combinado.
static int legDaLinha(int k) {
  int emb = video_n_legenda(), passo, i, n = 0;
  if (k < 0 || k >= emb) return k;
  for (passo = 0; passo < 2; passo++)
    for (i = 0; i < emb; i++) {
      const VideoFaixa *f = video_legenda(i);
      if ((f && f->letreiro) != passo) continue;
      if (n++ == k) return i;
    }
  return k;
}
static int linhaDaLeg(int i) {
  int emb = video_n_legenda(), k;
  if (i < 0 || i >= emb) return i;
  for (k = 0; k < emb; k++) if (legDaLinha(k) == i) return k;
  return i;
}

#if defined(NV_TPK) || defined(NV_WEBOS)
// THE AUDIO SHEET, LIKE THE SUBTITLES' (owner 17/11/2026). Where audio from
// another source is possible (the .tpk donor server), the sheet lists
// LANGUAGES, not tracks: one row per language of this file's own tracks
// (the playing one's first: "original at the top") and of the preferred
// audio languages, the Audio sync row while another source's audio plays,
// and "All languages" (every language the file or another source has). A
// language row opens its page (faixas_fonte.inc): this file's own tracks in
// that language first, like embedded subtitles, then the other sources'
// versions, audio-only containers first, DTS/TrueHD last (audioextlista.h),
// 24 for the preference's languages, 6 for the others. No "From another
// source", no "This file's own audio", no "Match automatically": the sync is
// automatic (subtitles, then audio). Elsewhere the sheet is the track list.
enum { FXA_FAIXA = 0, FXA_SINC, FXA_IDIOMA, FXA_TODOS, FXA_TBA, FXA_ORIGINAL, FXA_ENTRADA };   // FXA_TBA: Original audio with burn-in (tbburn.h)
// THE FILE'S OWN AUDIO TRACKS on the language rows and pages (owner 18/11):
// read from the file whatever plays. Only the chosen track goes to the TV
// while another source's audio plays (video_tpk.c DOA_REND_LIMITE), so the
// player's list then holds that one track and none of the file's.
#define ARQ_MAX 64
#if defined(NV_TPK) || defined(NV_WEBOS)   /* video_tpk.c; video.c on LG */
int  video_audio_arquivo(VideoFaixa *out, int max);
int  video_audio_arquivo_atual(void);
void video_escolher_audio_arquivo(int i);
#else
static int video_audio_arquivo(VideoFaixa *out, int max) {
  int n = video_n_audio(), i;
  for (i = 0; i < n && i < max; i++) out[i] = *video_audio(i);
  return i;
}
static int  video_audio_arquivo_atual(void) { return video_audio_atual(); }
static void video_escolher_audio_arquivo(int i) { video_escolher_audio(i); }
#endif
static VideoFaixa arqF[ARQ_MAX];
static int arqN;
static Uint32 arqLidoEm;
// Read again at most every 250 ms (the rows ask many times per frame).
static void arqLer(void) {
  Uint32 t = SDL_GetTicks();
  if (arqLidoEm && t - arqLidoEm < 250u) return;
  arqLidoEm = t ? t : 1;
  arqN = video_audio_arquivo(arqF, ARQ_MAX);
}
static const VideoFaixa *arqFaixa(int i) { arqLer(); return i >= 0 && i < arqN ? &arqF[i] : NULL; }
static int arqTotal(void) { arqLer(); return arqN; }
// The playing one of them, read at the same pace (owner 25/11, the slow menu
// on Fight Club: auMontar asks several times per drawn row, and every ask
// rebuilt the file's whole track list in video_tpk.c just to hash it).
static int arqAtualN = -1;
static Uint32 arqAtualEm;
static int arqAtual(void) {
  Uint32 t = SDL_GetTicks();
  if (!arqAtualEm || t - arqAtualEm >= 250u) {
    arqAtualEm = t ? t : 1;
    arqAtualN = video_audio_arquivo_atual();
  }
  return arqAtualN;
}
#define AU_GRUPOS_MAX 96
typedef struct { char cod[8]; int nF, nV, ordem, rank; } AuGrupo;
typedef struct { int tipo, g; } AuLinha;
static AuGrupo auG[AU_GRUPOS_MAX];
static int auGN;
static AuLinha auL[AU_GRUPOS_MAX + 6];
static int auLN;
static uint64_t auAssin = 1;
#else
// FROM ANOTHER SOURCE (audioext.h): the audio sheet ends with one row that
// opens the other sources of the same title able to lend their audio
// (audioextlista.h), on a page inside the same island while the picture plays
// on: a language bar (the preferred language first) and every version of the
// language on it, the most likely to play well first. While such audio
// plays, three rows come after the file's tracks: Audio sync (LEFT/RIGHT),
// Match automatically and this file's own audio. Only the webOS converter
// plays it; the list is the source list on hand.
enum { FXA_FAIXA = 0, FXA_SINC, FXA_DOPASUJ, FXA_ORIGINAL, FXA_ENTRADA };
#endif
static AudioExtCand extAll[AUDIOEXT_LISTA_MAX];
static int extAllN;
// Per source of the list (by its index): what the add-on declared, and the
// release label ("WEB-DL 1080p").
static AudioExtEntrada *extEnt;
static char (*extVersao)[40];
static int extEntN;
// Reading a source (stream_audioext_entrada + its version name) scans its
// name, description and file name; with 1000+ sources every cache answer or
// add-on batch read all of them again on the main thread and the audio tab
// stuttered. Each entry keeps a fingerprint of the fields a revision can
// change in place (link, cache state, size); within one source list only new
// or changed sources are read again. Same idea as the source cards' lazy
// parsing (Matis94 ccae01dff), here for the audio tab.
static uint32_t *extImpressao;
static unsigned char *extLido;
static unsigned extCacheChave;
static uint32_t extImpressaoDe(const Stream *s) {
  uint32_t h = 2166136261u;
  if (!s) return 0;
  for (const unsigned char *p = (const unsigned char *)s->url; *p; p++) h = (h ^ *p) * 16777619u;
  for (const unsigned char *p = (const unsigned char *)s->infoHash; *p; p++) h = (h ^ *p) * 16777619u;
  // The label and the declared languages can change in place too (a source
  // replaced by its resolved copy); the description by its length only.
  for (const unsigned char *p = (const unsigned char *)s->rotulo; *p; p++) h = (h ^ *p) * 16777619u;
  for (const unsigned char *p = (const unsigned char *)s->audioIdiomas; *p; p++) h = (h ^ *p) * 16777619u;
  h = (h ^ (uint32_t)strnlen(s->descricao, sizeof s->descricao)) * 16777619u;
  { const int v[] = { s->foraCache, s->emCache, s->cacheNegado, s->cacheNativo, s->naoVideo, s->tsContinuo,
                      s->notWebReady, s->addonOrdem, s->fileIdx, (int)(s->tamanhoBytes >> 20) };
    for (size_t k = 0; k < sizeof v / sizeof *v; k++) h = (h ^ (uint32_t)v[k]) * 16777619u; }
  return h ? h : 1;
}
#if defined(NV_TPK) || defined(NV_WEBOS)
static unsigned extGeracao, extRevisao, extAddonsVer, extVersaoLista, extVersoesVer;
#else
static unsigned extGeracao, extRevisao, extAddonsVer, extVersoesVer;
#endif
static int extListaN = -1;
// Original audio with TorBox burn-in (tbburn.h): rows under the audio tracks
// (.tpk only; tbqueima.c answers 0 elsewhere). With the donor pages on, the
// row is the last row of the language list (FXA_TBA); with them off, under
// the tracks (tbaVis). It goes away while another source's audio is in use.
// On LG/Android the burned stream plays TorBox's own audio: the donor's pages
// hide while it plays or starts (the .tpk keeps them, owner 26/11/2026).
#ifdef NV_TB_QUEIMA
static int nTba(void) { return video_tpk_tba_linhas(); }
static int queimando(void) { return video_tpk_queimada() >= 0 && !video_tpk_doador_na_queima(); }
#else
static int nTba(void) { return 0; }
static int queimando(void) { return 0; }
#endif
static int extMenu(void);
static int tbaVis(void) { return nTba() && !extMenu(); }
#if defined(NV_TPK) || defined(NV_WEBOS)
static int extMenu(void) {
  if (queimando()) return 0;
#if defined(NV_TPK) || defined(NV_WEBOS)   /* the donor server (dts/doador_tpk.h; doador_webos.c on LG) */
  // The donor server opens MKV and MP4 only: a playing file of another kind
  // (owner's log 6, a TS/M2TS REMUX) gets no "other source" versions.
#ifdef NV_TPK   /* LG: the converter also opens AVI and MPEG-TS pictures */
  static int ditoCont = -1;
  int k = mkvfix_conteiner();
  if (!mkvfix_conteiner_doador_ok(k)) {
    if (ditoCont != k) { ditoCont = k; printf("[ext-audio] other sources hidden: the playing file is %s (the audio server opens MKV and MP4)\n", mkvfix_conteiner_nome(k)); fflush(stdout); }
    return 0;
  }
  ditoCont = -1;
#endif
  return doa_disponivel() && ajustes_audio_externo() && !player_id_canal()[0];
#else
  return 0;
#endif
#else
// The episode whose versions the pages list (faixas_fonte.inc): 0 = the one
// on screen, from the player's own source list; another one, from its own
// list asked of the add-ons (audioextep.h).
static int exEpN;
static int extEpVisto = -1;
static unsigned extEpGerVisto;
static int extFontesN(void) { return exEpN > 0 ? audioextep_n() : stream_n(); }
static const Stream *extFonte(int i) { return exEpN > 0 ? audioextep_item(i) : stream_item(i); }
static int extMenu(void) {
#if !defined(NV_TPK) && !defined(__EMSCRIPTEN__)
  return !queimando() && ajustes_audio_externo() && !player_id_canal()[0];
#else
  return 0;
#endif
#endif
}
#ifdef NV_ANDROID
// The setting is off out of the box: with other sources in hand the Audio
// sheet still shows its switch, off, and OK there turns the setting on.
static int extOferta(void) { return !queimando() && !ajustes_audio_externo() && !player_id_canal()[0] && stream_n() > 1; }
#endif
// The version's cut against the picture playing: -1 the same length
// (measured this session), 1 another cut (measured, or a cut name the
// picture does not share), 0 unknown. *seg: the measured difference.
static int extCorte(const Stream *st, int *seg) {
  int c = 0;
  if (seg) *seg = 0;
  if (!st) return 0;
#if defined(NV_TPK) || defined(NV_WEBOS)
  if (audioext_versao_corte(video_url_atual(), st->url, &c)) {
#else
  if (exEpN <= 0 && audioext_versao_corte(video_url_atual(), st->url, &c)) {
#endif
    if (seg) *seg = c;
    return c > 10 || c < -10 ? 1 : -1;
  }
  return stream_outro_corte(st, stream_item(stream_atual())) ? 1 : 0;
}
static void extMontar(int forcar) {
#if defined(NV_TPK) || defined(NV_WEBOS)
  int n = stream_n(), atual = stream_atual();
  const char *urlVideo = video_url_atual();
#else
  int n, atual = exEpN > 0 ? -1 : stream_atual();
  const char *urlVideo = exEpN > 0 ? "" : video_url_atual();
#endif
  AudioExtOpcoes o;
  if (!extMenu() || !stream_lista_do_alvo_atual()) { extAllN = 0; extListaN = -1; return; }
#if defined(NV_TPK) || defined(NV_WEBOS)
#else
  if (exEpN > 0) audioextep_estado();   // takes in the list that came back
  n = extFontesN();
#endif
  // A source's state changed too (marked not cached after a debrid
  // placeholder), or Settings > Addons.
  if (!forcar && extGeracao == stream_lista_geracao() && extListaN == n && extRevisao == stream_revisao() &&
#if defined(NV_TPK) || defined(NV_WEBOS)
      extAddonsVer == audioext_addons_versao() && extVersoesVer == audioext_versoes_geracao()) return;
  // At most every 400 ms while the sheet is open (owner 25/11, Fight Club's
  // 181 versions: every cache answer bumps the revision, and each rebuild
  // reads every source again on the main thread).
  { static Uint32 ultimo;
    Uint32 t = SDL_GetTicks();
    if (!forcar && ultimo && t - ultimo < 400u) return;
    ultimo = t ? t : 1; }
#else
      extAddonsVer == audioext_addons_versao() && extEpVisto == exEpN && extEpGerVisto == audioextep_geracao() &&
      extVersoesVer == audioext_versoes_geracao()) return;
#endif
  extGeracao = stream_lista_geracao(); extRevisao = stream_revisao(); extAddonsVer = audioext_addons_versao();
  extVersoesVer = audioext_versoes_geracao();
#if defined(NV_TPK) || defined(NV_WEBOS)
#else
  extEpVisto = exEpN; extEpGerVisto = audioextep_geracao();
#endif
  extListaN = n; extAllN = 0;
#if defined(NV_TPK) || defined(NV_WEBOS)
  if (n <= 0) return;
#else
  if (n <= 0) { exReconstruir(); return; }
#endif
  if (n > extEntN) {
    AudioExtEntrada *e2 = realloc(extEnt, (size_t)n * sizeof *e2);
    if (!e2) return;
    extEnt = e2;
    { char (*v2)[40] = realloc(extVersao, (size_t)n * sizeof *v2);
      if (!v2) return;
      extVersao = v2; }
    { uint32_t *h2 = realloc(extImpressao, (size_t)n * sizeof *h2);
      if (!h2) return;
      extImpressao = h2; }
    { unsigned char *l2 = realloc(extLido, (size_t)n);
      if (!l2) return;
      memset(l2 + extEntN, 0, (size_t)(n - extEntN));
      extLido = l2; }
    extEntN = n;
  }
  // Another source list (title, episode list, add-ons): everything is read again.
  { unsigned chave = (unsigned)stream_lista_geracao() * 2654435761u ^ (unsigned)audioext_addons_versao() * 40503u;
#if !defined(NV_TPK) && !defined(NV_WEBOS)
    chave ^= (unsigned)exEpN * 97u ^ (unsigned)audioextep_geracao() * 7919u;
#endif
    if (chave != extCacheChave) { if (extLido) memset(extLido, 0, (size_t)extEntN); extCacheChave = chave; } }
  for (int i = 0; i < n; i++) {
#if defined(NV_TPK) || defined(NV_WEBOS)
    const Stream *st = stream_item(i);
#else
    const Stream *st = extFonte(i);
#endif
    { uint32_t h = extImpressaoDe(st);
      if (!extLido[i] || extImpressao[i] != h) {
        stream_audioext_entrada(st, &extEnt[i]);
        stream_audioext_versao(st, extVersao[i], sizeof extVersao[i]);
        extImpressao[i] = h; extLido[i] = 1;
      } }
    extEnt[i].atual = i == atual || (st && urlVideo && urlVideo[0] && !strcmp(st->url, urlVideo));
    extEnt[i].foraFiltro = st && !audioext_addon_ligado(st->addonChave);
    extEnt[i].corte = extCorte(st, NULL);
  }
  memset(&o, 0, sizeof o);
  // The audio language of the account/TV; without one ("All", free), the
  // interface language puts its own versions on top.
  o.pref1 = ling_audio();
  if (!o.pref1[0]) o.pref1 = idioma_iso(ajustes_idioma());
  o.pref2 = ling_audio2();
#if defined(NV_TPK) || defined(NV_WEBOS)
  o.pref3 = "en";                // like the subtitles: main, second and English get 24
  o.capPref = 24; o.capOutro = 6;
#else
#endif
  o.ocultarForaCache = ajustes_audio_externo_ocultar_fora_cache();
#if defined(NV_TPK) || defined(NV_WEBOS)
#if defined(NV_TPK)
  o.semDts = ajustes_dts_tpk_modo() == DTSTPK_DESLIGADO;   // DTS conversion off (Settings)
#elif defined(NV_WEBOS)
  // DTS conversion off: another version's DTS only on a TV that decodes it.
  o.semDts = ajustes_dts_desligado() && !video_tv_dts();
#else
  o.semDts = 0;
#endif
#else
  // DTS conversion off: another version's DTS only on a TV that decodes it
  // (the Android player always does: passthrough or its own decoder).
#ifdef NV_ANDROID
  o.semDts = 0;
#else
  o.semDts = ajustes_dts_desligado() && !video_tv_dts();
#endif
#endif
  o.ocultarCopias = ajustes_audio_externo_ocultar_copias();
  o.ordemAddon = ajustes_audio_externo_ordem_addon();
  o.casa = ling_casa;
  extAllN = audioext_lista(extEnt, n, &o, extAll, AUDIOEXT_LISTA_MAX);
#if defined(NV_TPK) || defined(NV_WEBOS)
  extVersaoLista++;
#else
#endif
  exReconstruir();
}
#if defined(NV_TPK) || defined(NV_WEBOS)
// --- THE LANGUAGE ROWS ------------------------------------------------------
// A track's language as a group code: "" for none ("und", "mis", "zxx").
static const char *auCod(const char *l) {
  if (!l || !l[0] || !strcasecmp(l, "und") || !strcasecmp(l, "mis") || !strcasecmp(l, "zxx") || !strcasecmp(l, "un")) return "";
  return l;
}
static int auMesmo(const char *a, const char *b) {
  a = auCod(a); b = auCod(b);
  if (!a[0] || !b[0]) return !a[0] && !b[0];
  return !strcasecmp(a, b) || ling_casa(a, b) || ling_casa(b, a) || !strcmp(ling_nome(a), ling_nome(b));
#else
static int extEntradaVisivel(void) {
  return extMenu() && (extAllN > 0 || exEpN > 0 || audioext_tocando() || audioext_carregando());
#endif
}
#if defined(NV_TPK) || defined(NV_WEBOS)
static int auGrupoDe(const char *l) {
  for (int g = 0; g < auGN; g++) if (auMesmo(auG[g].cod, l)) return g;
  return -1;
#else
static int nExtras(void) {
#ifdef NV_ANDROID
  if (!extMenu()) return extOferta();
#else
  if (!extMenu()) return 0;
#endif
  return (audioext_tocando() ? 2 : 0) + audioOutraVersao() + (extEntradaVisivel() ? 1 : 0);
#endif
}
#if defined(NV_TPK) || defined(NV_WEBOS)
static int auAdd(const char *l) {
  int g = auGrupoDe(l);
  if (g >= 0 || auGN >= AU_GRUPOS_MAX) return g;
  memset(&auG[auGN], 0, sizeof auG[0]);
  snprintf(auG[auGN].cod, sizeof auG[0].cod, "%s", auCod(l));
  auG[auGN].ordem = auGN; auG[auGN].rank = 9;
  return auGN++;
}
// A version's language as listed (audioextlista: "" = Unknown).
static const char *auCandCod(const AudioExtCand *c) { return c->grupo == AEXT_G_SEM ? "" : c->idioma; }
// All languages: this file's own (the playing one's first, then the file's
// order), the preferred ones, the others by how many versions, Unknown last.
static int auCmp(const void *pa, const void *pb) {
  const AuGrupo *a = pa, *b = pb;
  if (a->rank != b->rank) return a->rank - b->rank;
  if (a->rank == 3 && a->nV != b->nV) return b->nV - a->nV;
  return a->ordem - b->ordem;
}
static void auMontar(void) {
  int nA = arqTotal(), atual = arqAtual(), todas = 0;
  const char *p1 = ling_audio(), *p2 = ling_audio2();
  uint64_t h = (uint64_t)nA * 1000003u ^ (uint64_t)(atual + 7) * 7919u ^ (uint64_t)extAllN * 104729u ^ (uint64_t)extVersaoLista * 15485863u ^
               (uint64_t)(auTodos + 2) * 31u ^ (uint64_t)(audioext_tocando() + 3) * 131u ^ (uint64_t)(nTba() + 5) * 524287u;
  for (const char *c = p1; *c; c++) h = h * 33u + (unsigned char)*c;
  for (const char *c = p2; *c; c++) h = h * 37u + (unsigned char)*c;
  for (int i = 0; i < nA; i++) { const VideoFaixa *f = arqFaixa(i); for (const char *c = f ? f->idioma : ""; *c; c++) h = h * 31u + (unsigned char)*c; }
  h = h * 31u + audioext_carregando();
  if (h == auAssin) return;
  auAssin = h;
  auGN = 0; auLN = 0;
  // The playing language first: the file's track, or another source's.
  { const VideoFaixa *f = atual >= 0 ? arqFaixa(atual) : audioext_tocando() ? video_audio(video_audio_atual()) : NULL;
    if (f) { int g = auAdd(f->idioma); if (g >= 0) auG[g].rank = 0; } }
  for (int i = 0; i < nA; i++) {
    const VideoFaixa *f = arqFaixa(i);
    int g = auAdd(f ? f->idioma : "");
    if (g >= 0) { auG[g].nF++; if (auG[g].rank > 1) auG[g].rank = 1; }
  }
  // The preferred audio languages, when someone has them.
  for (int i = 0; i < extAllN; i++) {
    const char *l = auCandCod(&extAll[i]);
    int g = auGrupoDe(l), novo = g < 0;
    if (novo) { g = auAdd(l); if (g < 0) continue; auG[g].rank = !auG[g].cod[0] ? 4 : (auMesmo(l, p1) || auMesmo(l, p2)) ? 2 : 3; }
    auG[g].nV++;
  }
  qsort(auG, (size_t)auGN, sizeof *auG, auCmp);
  if (auTodos) {
    if (audioext_tocando()) { auL[auLN].tipo = FXA_SINC; auL[auLN++].g = -1; }
    for (int g = 0; g < auGN; g++) { auL[auLN].tipo = FXA_IDIOMA; auL[auLN++].g = g; }
    return;
#else
// Row `i` of the audio list: the file's track `*k`, then the external switch,
// source row, sync and automatic matching (matching TV order).
static int tipoLinha(int i, int *k) {
  int nA = video_n_audio();
  if (k) *k = i;
  if (i < nA) return FXA_FAIXA;
  i -= nA;
  if (extMenu()) {
    if (audioOutraVersao()) {
      if (i == 0) return FXA_ORIGINAL;
      i--;
      if (extEntradaVisivel()) {
        if (i == 0) return FXA_ENTRADA;
        i--;
      }
      if (audioext_tocando()) {
        if (i == 0) return FXA_SINC;
        if (i == 1) return FXA_DOPASUJ;
      }
    }
#endif
  }
#if defined(NV_TPK) || defined(NV_WEBOS)
  // Recommended: this file's languages and the preferred ones; the rest
  // behind "All languages" (subtitles: "All subtitles").
  for (int g = 0; g < auGN; g++) {
    if (auG[g].rank <= 2) { auL[auLN].tipo = FXA_IDIOMA; auL[auLN++].g = g; }
    else todas = 1;
  }
  if (audioOutraVersao()) auL[auLN++] = (AuLinha){ FXA_ORIGINAL, -1 };
  if (extAllN || audioOutraVersao()) auL[auLN++] = (AuLinha){ FXA_ENTRADA, -1 };
  if (audioext_tocando()) auL[auLN++] = (AuLinha){ FXA_SINC, -1 };
  if (todas) { auL[auLN].tipo = FXA_TODOS; auL[auLN++].g = -1; }
  if (nTba()) { auL[auLN].tipo = FXA_TBA; auL[auLN++].g = -1; }   // Original audio: Passthrough | TorBox audio
}
// The row of language group `g` (-1 none).
static int auLinhaDoGrupo(int g) {
  for (int i = 0; i < auLN; i++) if (auL[i].tipo == FXA_IDIOMA && auL[i].g == g) return i;
  return -1;
}
// Row `i` of the audio list: the file's track `*k` (no donor server), or a
// language row (`*k` its group), the Audio sync row, "All languages".
static int tipoLinha(int i, int *k) {
#else
#endif
  if (k) *k = i;
#if defined(NV_TPK) || defined(NV_WEBOS)
  if (!extMenu()) return FXA_FAIXA;
  auMontar();
  if (i < 0 || i >= auLN) return FXA_FAIXA;
  if (k) *k = auL[i].g;
  return auL[i].tipo;
#else
  if (extMenu() && audioOutraVersao() && i == 0) return FXA_ORIGINAL;
  return FXA_ENTRADA;
#endif
}
// Row `i` of the audio list is the Original audio row on the language list.
static int linhaTba(int i) {
#if defined(NV_TPK) || defined(NV_WEBOS)
  return extMenu() && tipoLinha(i, NULL) == FXA_TBA;
#else
  (void)i; return 0;
#endif
}
static const Stream *extFonteIdx(int indice) {
#if defined(NV_TPK) || defined(NV_WEBOS)
  return indice >= 0 && indice < extEntN && indice < stream_n() ? stream_item(indice) : NULL;
#else
  return indice >= 0 && indice < extEntN && indice < extFontesN() ? extFonte(indice) : NULL;
#endif
}
static const AudioExtEntrada *extEntIdx(int indice) {
  return indice >= 0 && indice < extEntN ? &extEnt[indice] : NULL;
}
static int extTentativasIdx(int indice) {
  const AudioExtEntrada *e = extEntIdx(indice);
  return !e ? 0 : e->cache > 0 ? AUDIOEXT_TENTATIVAS : e->cache == 0 ? 1 : 0;
}
static int extGrandeIdx(int indice) {
  const AudioExtEntrada *e = extEntIdx(indice);
  return e && e->bytes > UINT64_C(20000000000);
}

static int nEst(void);
static int nLinhas(int col) {
  if (col == FX_COL_ESTILO) return nEst();
#if defined(NV_TPK) || defined(NV_WEBOS)
  // Original audio with TorBox burn-in: its row under the tracks (extMenu() is 0 then).
  if (col == 0) { if (extMenu()) { auMontar(); return auLN; } return video_n_audio() + tbaVis(); }
#else
  if (col == 0) { int n = video_n_audio(); return n + nExtras(); }
#endif
  return nLegendas() + 1;   // +1 pela linha "Desativada"
}

// --- COLUNA DE ESTILO --------------------------------------------------------
//
// Oito linhas "rotulo: valor". OK cicla o valor e aplica NA HORA — as
// personalizacoes abaixo usam somente metodos presentes no firmware. A ultima
// linha restaura o conjunto inteiro sem exigir dezenas de toques no controle.
enum { EST_FONTE = 1, EST_COR = 2, EST_RESTAURAR = 9, EST_COR_BORDA = 10,
       EST_ESPACO, EST_FUNDO_OPAC,
#if ASS_NOVO
       /* ASS/SSA tracks on the .tpk (owner 26-27/10): with libass on, the
        * column is size and opacity of the dialogue, delay, contrast, gamma,
        * render resolution, picture sync, libass itself and Restore
        * defaults (always the last cell). With libass off it is the ordinary
        * column plus the libass row, Restore defaults last. */
       EST_LIBASS, EST_ASS_TAM, EST_ASS_OPAC, EST_CONTRASTE, EST_GAMA, EST_ESCALA, EST_SINC,
       /* The renderer test rows (Custom auto's text / blur, Every frame,
        * Renderer preset and the KeijoMika rows) are gone: fixed values
        * since 23/11/2026 (assperf.h). */
#endif
       /* MAIN / SECOND (owner 12/11): "Edit" switches the column between the
        * main subtitle and the second one (shown only while a second subtitle
        * is on). The second's cells are the same saved values as Settings >
        * Second subtitle. EST_QUEIMADA: the main is burned in by TorBox
        * (tbburn.h), nothing of it to style here. */
       EST_ALVO,
       EST2_TAM, EST2_FONTE, EST2_COR, EST2_OPAC, EST2_FUNDO, EST2_POSICAO, EST2_LUGAR,
       EST2_BORDA, EST2_COR_BORDA, EST2_NEGRITO, EST2_ATRASO, EST2_RESTAURAR,
       EST_TOTAL };
static const char *const EST_ROT[EST_TOTAL] = {
  "Tamanho", "Fonte da legenda", "Cor", "Opacidade", "Fundo", "Posição", "Borda", "Atraso",
  "Negrito", "Restaurar padrão", "Cor da borda", "Espaçamento", "Opacidade do fundo"
#if ASS_NOVO
  , "Legenda ASS com estilo", "Tamanho", "Opacidade", "Contraste", "Gama", "Resolução das legendas", "Sincronia com a imagem"
#endif
  , "Editar",
  "Tamanho", "Fonte da legenda", "Cor", "Opacidade", "Fundo", "Posição", "Posição da segunda legenda",
  "Borda", "Cor da borda", "Negrito", "Atraso", "Restaurar padrão"
};
/* The second subtitle's setting behind each EST2_ cell (ajustes.h AJ2_*); -1 for
 * Delay (legenda2's manual offset, like the selector's Delay row) and Restore. */
static int est2Op(int i) {
  switch (i) {
    case EST2_TAM: return ajustes_leg2_op(AJ2_TAMANHO);
    case EST2_FONTE: return ajustes_leg2_op(AJ2_FONTE);
    case EST2_COR: return ajustes_leg2_op(AJ2_COR);
    case EST2_OPAC: return ajustes_leg2_op(AJ2_OPACIDADE);
    case EST2_FUNDO: return ajustes_leg2_op(AJ2_FUNDO);
    case EST2_POSICAO: return ajustes_leg2_op(AJ2_POSICAO);
    case EST2_LUGAR: return ajustes_leg2_op(AJ2_LUGAR);
    case EST2_BORDA: return ajustes_leg2_op(AJ2_BORDA);
    case EST2_COR_BORDA: return ajustes_leg2_op(AJ2_COR_BORDA);
    case EST2_NEGRITO: return ajustes_leg2_op(AJ2_NEGRITO);
    default: return -1;
  }
}
static int estAlvo;          // 0 = the main subtitle, 1 = the second
static int estAlvoMexeu;     // the person picked; burn-in no longer opens on Second
static int estSegunda(void) { return legenda2_estado() == LEG2_ATIVA; }


/* The rows on screen (positions in the grid) -> row ids above. */
static int estLinhas[EST_TOTAL], estNLinhas;
static int legendaAtiva(void);
static int estFaixaPgs(void) {
  if (legExternaId[0]) return 0;
  int i = legOverlay >= 0 ? legOverlay : legendaAtiva();
  if (i < 0 || i >= video_n_legenda()) return 0;
  return codecImagem(video_legenda(i)->codec);
}
int faixas_legenda_eh_pgs(void) { return estFaixaPgs(); }
#if ASS_NOVO
static int sincPesada;   // Picture sync: 0 = Left/Right edit normal scenes, 1 = busy scenes
static void escolherLegenda(int i);
static int estFaixaAss(void) {
  const VideoFaixa *f = legOverlay >= 0 ? video_legenda(legOverlay) : NULL;
  return ehAss(f) || legenda_ass_ativa() || (assrender_ativo() && !assrender_texto_simples());
}
#endif
static void estMapa(void) {
  static const int grade[] = { 0, EST_FONTE, 8, EST_ESPACO, EST_COR, 3, 6, EST_COR_BORDA,
                               4, EST_FUNDO_OPAC, 5, 7 };
  int i;
  estNLinhas = 0;
  if (!estSegunda()) { estAlvo = 0; estAlvoMexeu = 0; }
  else {
    estLinhas[estNLinhas++] = EST_ALVO;
  }
  if (estAlvo == 1) {
    for (i = EST2_TAM; i <= EST2_RESTAURAR; i++) {
      // A traducao compartilha o instante da original. O atraso da
      // segunda continua reservado para a proxima selecao manual.
      if (i == EST2_ATRASO && legenda2_traduzida()) continue;
      estLinhas[estNLinhas++] = i;
    }
    return;
  }
  if (estFaixaPgs()) {
    estLinhas[estNLinhas++] = 3;
    estLinhas[estNLinhas++] = 7;
    return;
  }

#if ASS_NOVO
  /* As linhas de ASS (contraste, gama, resolucao, sync...) so existem com o
   * motor novo ligado (chave dos Ajustes): no motor antigo e o painel de
   * sempre, como antes de 23/10. */
  if (ass_novo_ligado() && estFaixaAss()) {
    if (assperf_get(AP_LIBASS)) {
      /* libass's dialogue Size/Opacity, then the engine rows. */
      /* Picture sync (legimagem.c) is the Samsung TV's picture delay: .tpk only. */
      static const int L[] = { EST_ASS_TAM, EST_ASS_OPAC, 7, EST_CONTRASTE, EST_GAMA, EST_ESCALA,
#ifdef NV_TPK
                               EST_SINC,
#endif
                               EST_LIBASS, EST_RESTAURAR };
      int nL = (int)(sizeof L / sizeof L[0]);
      for (i = 0; i < nL; i++) estLinhas[estNLinhas++] = L[i];
      return;
    }
    /* Restore defaults stays the last cell (owner 27/10), after libass. */
    for (i = 0; i < (int)(sizeof grade / sizeof *grade); i++) estLinhas[estNLinhas++] = grade[i];
    estLinhas[estNLinhas++] = EST_LIBASS;
    estLinhas[estNLinhas++] = EST_RESTAURAR;
    return;
  }
#endif
  for (i = 0; i < (int)(sizeof grade / sizeof *grade); i++) estLinhas[estNLinhas++] = grade[i];
  estLinhas[estNLinhas++] = EST_RESTAURAR;
}
static int nEst(void) { estMapa(); return estNLinhas; }
static int estId(int pos) { estMapa(); return pos >= 0 && pos < estNLinhas ? estLinhas[pos] : -1; }
static int estPos(int id) {
  int i;
  estMapa();
  for (i = 0; i < estNLinhas; i++) if (estLinhas[i] == id) return i;
  return 0;
}
static const char *const EST_BORDA[3] = { "Nenhuma", "Contorno", "Sombra" };

/* Com o ASS desenhado pelo libass, fonte, cor, fundo, posicao, borda, negrito
 * e cor da borda sao do arquivo ate a pessoa mexer no campo (aqui ou nos
 * Ajustes): so entao ela vence (ver player_leg_estilo_tocou em player.h). A
 * linha intocada diz "Preservado pelo ASS", esmaecida, mas continua editavel.
 * Tamanho vira escala proporcional; opacidade e atraso valem igual. */
static int estCampoAss(int linha) {
  switch (linha) {
    case EST_FONTE: return PLR_LEG_FONTE;
    case EST_COR: return PLR_LEG_COR;
    case 4: return PLR_LEG_FUNDO;
    case EST_FUNDO_OPAC: return PLR_LEG_FUNDO;
    case 5: return PLR_LEG_POSICAO;
    case 6: return PLR_LEG_BORDA;
    case 8: return PLR_LEG_NEGRITO;
    case EST_COR_BORDA: return PLR_LEG_COR_BORDA;
    default: return 0;
  }
}
static int estiloPreservadoAss(int linha) {
  if (linha == EST_ESPACO && assrender_ativo() && !assrender_texto_simples()) return 1;
  int campo = estCampoAss(linha);
  if (!campo || !assrender_ativo() || assrender_texto_simples()) return 0;
#if ASS_NOVO
  /* Styled ASS is drawn as the author made it (new engine, assperf.h). */
  if (ass_novo_ligado()) return 1;
#endif
  return !player_leg_estilo_tocado(campo);
}

static void valorEstilo(int linha, char *dst, size_t tam) {
  const VideoLegendaEstilo *e = player_leg_estilo();
  if (estiloPreservadoAss(linha)) {
    snprintf(dst, tam, "%s", i18n("Preservado pelo ASS"));
    return;
  }
  switch (linha) {
    case 0:
      if (assrender_ativo() && !assrender_texto_simples())
        snprintf(dst, tam, "%d%% \xc2\xb7 ASS \xc3\x97%.2f", e->tamanho, e->tamanho / 120.0), idioma_decimal_texto(dst, ajustes_idioma());
      else
        snprintf(dst, tam, "%d%%", e->tamanho);
      break;
    case 1: snprintf(dst, tam, "%s", legfontes_selecionada(0) >= 0 ? legfontes_nome(legfontes_selecionada(0)) : TXT_FAMILIAS_PT[e->familia >= 0 && e->familia < TXT_FAMILIA_N ? e->familia : 0]); break;
    case 2: if (e->cor >= VIDEO_LEG_COR_LIVRE) snprintf(dst, tam, "#%06X", video_leg_cor_rgb(e->cor));
      else snprintf(dst, tam, "%s", VIDEO_LEG_CORES_PT[e->cor % VIDEO_LEG_NCORES]);
      break;
    case 3: snprintf(dst, tam, "%d%%", leg_opacidade_pct(e->opacidade)); break;
    case 4: snprintf(dst, tam, "%s", i18n(e->fundo ? "Preto" : "Nenhum")); break;
    // O uMS aceita -3..4; a folha mostra 1..8 porque "posicao -3" nao diz nada
    // a quem esta olhando a tela.
    case 5: snprintf(dst, tam, i18n("%d de 8"), e->posicao + 1); break;
    case 6: snprintf(dst, tam, "%s", EST_BORDA[e->borda > 2 ? 2 : e->borda]); break;
    case 7: {
      int a = e->atrasoMs;
      if (!a) snprintf(dst, tam, "0 s");
      else    { snprintf(dst, tam, "%+.2f s", a / 1000.0f); plrui_decimal(dst); }
      break; }
    // Negrito vale para o que o app desenha (OpenSubtitles e legenda externa);
    // a faixa que o player da TV desenha segue o peso do aparelho.
    case 8: snprintf(dst, tam, "%s", i18n(e->negrito ? "Ligado" : "Desligado")); break;
    case EST_COR_BORDA: {
      if (e->corBorda >= VIDEO_LEG_COR_LIVRE) { snprintf(dst, tam, "#%06X", video_leg_cor_rgb(e->corBorda)); break; }
      int c = e->corBorda >= 0 && e->corBorda < VIDEO_LEG_NCORES ? e->corBorda : 0;
      snprintf(dst, tam, "%s", VIDEO_LEG_CORES_PT[c ? c - 1 : VIDEO_LEG_NCORES - 1]);
      break; }
#if ASS_NOVO
    case EST_LIBASS: snprintf(dst, tam, "%s", i18n(assperf_get(AP_LIBASS) ? "Ligado" : "Desligado")); break;
    case EST_ASS_TAM: snprintf(dst, tam, "%d%%", assperf_get(AP_ASSTAM)); break;
    case EST_ASS_OPAC: snprintf(dst, tam, "%d%%", assperf_get(AP_ASSOPAC)); break;
    case EST_CONTRASTE: snprintf(dst, tam, "%d", 30 + assperf_get(AP_CONTRASTE)); break;
    case EST_GAMA: { int g = assperf_get(AP_GAMA);
      if (g) snprintf(dst, tam, "%+d", g); else snprintf(dst, tam, "%s", i18n("Desligado"));
      break; }
    case EST_ESCALA: { int v = assperf_get(AP_ESCALA);
      snprintf(dst, tam, "%s", i18n(v == AP_RES_MEDIO ? "Auto médio" : v == AP_RES_ALTO ? "Auto alto" : "Auto baixo"));
      break; }
    case EST_SINC: { int lv, ps, ag;
      legimagem_valores(&lv, &ps, &ag);
      if (ctl == EST_SINC) snprintf(dst, tam, sincPesada ? "%d / [%d] ms" : "[%d] / %d ms", lv, ps);
      else snprintf(dst, tam, "%d / %d ms", lv, ps);
      break; }
#endif
    case EST_ALVO: snprintf(dst, tam, "%s", i18n(estAlvo ? "Segunda legenda" : "Legenda principal")); break;
    case EST2_ATRASO: {
      int a = legenda2_offset_manual();
      if (!a) snprintf(dst, tam, "0 s");
      else    { snprintf(dst, tam, "%+.2f s", a / 1000.0f); plrui_decimal(dst); }
      break; }
    case EST2_TAM: case EST2_FONTE: case EST2_COR: case EST2_OPAC: case EST2_FUNDO: case EST2_POSICAO:
    case EST2_LUGAR: case EST2_BORDA: case EST2_COR_BORDA: case EST2_NEGRITO:
      snprintf(dst, tam, "%s", i18n(ajustes_op_texto(est2Op(linha)))); break;
    case EST_ESPACO: snprintf(dst, tam, "%d px", video_leg_espaco(e)); break;
    case EST_FUNDO_OPAC: snprintf(dst, tam, "%d%%", video_leg_fundo_opacidade(e)); break;
    default: dst[0] = 0; break;   // "Restaurar padrao" e acao, nao valor
  }
}

// OK nas linhas SEM controle proprio (Fundo, Borda, Negrito, Restaurar): cicla
// o valor e aplica na hora. As demais (Tamanho, Fonte, Cor, Opacidade, Posicao,
// Atraso) abrem um controle dentro do painel (ver estiloTecla).
static void ciclarEstilo(int linha) {
  VideoLegendaEstilo *e = player_leg_estilo();
  if (linha == EST_ALVO) { estAlvo = !estAlvo; estAlvoMexeu = 1; foco[FX_COL_ESTILO] = 0; return; }
  if (linha == EST2_RESTAURAR) {
    ajustes_leg2_restaurar();
    if (!legenda2_traduzida()) legenda2_definir_offset_manual(0);
    return;
  }
  switch (linha) {
    case 4: e->fundo   = e->fundo ? 0 : 1; player_leg_estilo_tocou(PLR_LEG_FUNDO); break;
    case 6: e->borda   = (e->borda + 1) % 3; player_leg_estilo_tocou(PLR_LEG_BORDA); break;
    case 8: e->negrito = !e->negrito; player_leg_estilo_tocou(PLR_LEG_NEGRITO); break;
    case EST_RESTAURAR:
#if ASS_NOVO
      if (estFaixaAss() && assperf_get(AP_LIBASS)) {
        assperf_restaurar();
        legimagem_restaurar();
        e->atrasoMs = 0;
        sincPesada = 0;
        break;
      }
#endif
      player_leg_estilo_restaurar();
      return;
#if ASS_NOVO
    case EST_ESCALA: {   // Low -> Medium -> High auto (owner 23/11/2026: Custom auto gone)
      int v = assperf_get(AP_ESCALA);
      assperf_definir(AP_ESCALA, v == AP_RES_BAIXO ? AP_RES_MEDIO : v == AP_RES_MEDIO ? AP_RES_ALTO : AP_RES_BAIXO);
      foco[FX_COL_ESTILO] = estPos(EST_ESCALA);
      return; }
    case EST_LIBASS:
      /* The same track again, so libass takes it (or lets it go). */
      assperf_definir(AP_LIBASS, !assperf_get(AP_LIBASS));
      escolherLegenda(legendaAtiva());
      foco[FX_COL_ESTILO] = estPos(EST_LIBASS);
      return;
#endif
    default: return;
  }
  player_leg_estilo_mudou();
}

// --- CONTROLES DA ABA ESTILO (dono, 11/10) ------------------------------------
// OK em Tamanho, Opacidade, Posicao e Atraso abre um SLIDER logo abaixo do item;
// Cor abre a paleta de amostras; Fonte, a lista com cada nome na propria fonte.
// O controle ocupa o lugar da grade, com a mola da tela. No Mobile a lista de
// fontes reserva as quatro fileiras inteiras. Tudo aplica ao vivo; OK/Voltar fecham o controle e so o
// Voltar seguinte fecha o painel.
typedef struct { int min, max, toque, segura, teto; } EstSlider;   // max == min: sem slider
// toque = passo de um toque; segura = passo de cada repeticao da tecla segurada;
// teto = quantas vezes o passo pode crescer segurando (aceleracao).
static const EstSlider EST_SL[EST_TOTAL] = {
  [0] = { 50, 300, 10, 20, 1 },                                   // Tamanho %
  [3] = { 5, 100, 5, 5, 1 },                                      // Opacidade: 5..100%, step 5%
  [5] = { 0, 7, 1, 1, 1 },                                        // Posicao: 8 niveis
  [7] = { -LEGUI_ATRASO_MAX, LEGUI_ATRASO_MAX, 100, 500, 4 },     // Atraso: 0,1 s / 0,5 s
#if ASS_NOVO
  [EST_ASS_TAM] = { 50, 200, 5, 10, 2 },                          // dialogue size %
  [EST_ASS_OPAC] = { 20, 100, 5, 10, 1 },                         // dialogue opacity %
  [EST_CONTRASTE] = { 0, 50, 1, 5, 2 },                           // the TV's numbers, its whole range
  [EST_GAMA] = { -20, 20, 1, 5, 2 },                              // past the TV's -5..+5 (owner 16/11/2026)
#endif
  // The second subtitle: steps through the choices of its setting (the value
  // shown is the setting's own text); Delay in ms like the main.
  [EST2_TAM] = { 0, 26, 1, 1, 1 }, [EST2_FONTE] = { 0, TXT_FAMILIA_N, 1, 1, 1 },
  [EST2_COR] = { 0, 6, 1, 1, 1 }, [EST2_OPAC] = { 0, LEG_OPAC_N, 1, 1, 1 }, [EST2_FUNDO] = { 0, 5, 1, 1, 1 },
  [EST2_POSICAO] = { 0, 8, 1, 1, 1 }, [EST2_LUGAR] = { 0, 1, 1, 1, 1 }, [EST2_BORDA] = { 0, 3, 1, 1, 1 },
  [EST2_COR_BORDA] = { 0, VIDEO_LEG_NCORES, 1, 1, 1 }, [EST2_NEGRITO] = { 0, 2, 1, 1, 1 },
  [EST2_ATRASO] = { -LEGUI_ATRASO_MAX, LEGUI_ATRASO_MAX, 100, 500, 4 },
  [EST_ESPACO] = { VIDEO_LEG_ESPACO_MIN, VIDEO_LEG_ESPACO_MAX, 1, 5, 4 },  // Espacamento: 1 px / 5 px
  [EST_FUNDO_OPAC] = { 0, 100, 5, 10, 4 },                        // Opacidade do fundo: 5% / 10%
};
static int estSlider(int i) { return i >= 0 && i < EST_TOTAL && EST_SL[i].max > EST_SL[i].min; }
// 0 = sem controle, 1 = slider, 2 = paleta, 3 = lista de fontes, 4 = picture sync.
static int estTipo(int i) {
#if ASS_NOVO
  if (i == EST_SINC) return 4;
#endif
  return estSlider(i) ? 1 : i == EST_COR || i == EST_COR_BORDA ? 2 : i == EST_FONTE ? 3 : 0;
}

static int ctlVis = -1;    // o ultimo aberto: o controle continua desenhado enquanto fecha
static int ctlSub;         // amostra / fonte com o foco
static int ctlRep;         // repeticoes seguidas da tecla (aceleracao do slider)
static float ctlAnim;      // 0..1: grade -> controle (mola)
static float ctlFrac;      // posicao mostrada do marcador (mola: segurar desliza)
static float ctlAmostra[VIDEO_LEG_NCORES];   // 0..1: a amostra em foco cresce

static int estLer(int i) {
  const VideoLegendaEstilo *e = player_leg_estilo();
  if (i == EST2_ATRASO) return legenda2_offset_manual();
  if (est2Op(i) >= 0) return ajustes_op_indice(est2Op(i));
  switch (i) {
#if ASS_NOVO
    case EST_ASS_TAM: return assperf_get(AP_ASSTAM);
    case EST_ASS_OPAC: return assperf_get(AP_ASSOPAC);
    case EST_CONTRASTE: return 30 + assperf_get(AP_CONTRASTE);
    case EST_GAMA: return assperf_get(AP_GAMA);
#endif
    case 0: return e->tamanho;
    case 3: return leg_opacidade_pct(e->opacidade);
    case 5: return e->posicao;
    case EST_ESPACO: return video_leg_espaco(e);
    case EST_FUNDO_OPAC: return video_leg_fundo_opacidade(e);
    default: return e->atrasoMs;
  }
}
static void estGravar(int i, int v) {
  VideoLegendaEstilo *e = player_leg_estilo();
  const EstSlider *s = &EST_SL[i];
  v = v < s->min ? s->min : v > s->max ? s->max : v;
  if (i == EST2_ATRASO) {
    if (!legenda2_traduzida()) legenda2_definir_offset_manual(v);
    return;
  }
  if (est2Op(i) >= 0) {
    int n = ajustes_op_n(est2Op(i));
    if (n > 0 && v >= n) v = n - 1;
    ajustes_op_definir(est2Op(i), v);
    return;
  }
  switch (i) {
#if ASS_NOVO
    case EST_ASS_TAM: assperf_definir(AP_ASSTAM, v); return;
    case EST_ASS_OPAC: assperf_definir(AP_ASSOPAC, v); return;
    case EST_CONTRASTE: assperf_definir(AP_CONTRASTE, v - 30); return;
    case EST_GAMA: assperf_definir(AP_GAMA, v); return;
#endif
    case 0: e->tamanho = v; break;
    case 3: e->opacidade = leg_opacidade_modo(v); break;
    case 5: if (e->posicao != v) player_leg_estilo_tocou(PLR_LEG_POSICAO); e->posicao = v; break;
    case EST_ESPACO: e->espacamento = v; break;
    case EST_FUNDO_OPAC:
      if (e->fundoOpacidade != v) player_leg_estilo_tocou(PLR_LEG_FUNDO);
      e->fundoOpacidade = v;
      break;
    default: e->atrasoMs = v; break;
  }
  player_leg_estilo_mudou();
}
static float estFrac(int i) { return (float)(estLer(i) - EST_SL[i].min) / (float)(EST_SL[i].max - EST_SL[i].min); }
// d = -1/+1; rep = a tecla esta repetindo (segurar): passo maior que cresce.
static void estPasso(int i, int d, int rep) {
  const EstSlider *s = &EST_SL[i];
  int mult = 1 + ctlRep / 12;
  if (mult > s->teto) mult = s->teto;
  estGravar(i, estLer(i) + d * (rep ? s->segura * mult : s->toque));
}
static void estDeFrac(int i, float f) {
  const EstSlider *s = &EST_SL[i];
  int v = s->min + (int)lroundf((f < 0 ? 0 : f > 1 ? 1 : f) * (float)(s->max - s->min) / (float)s->toque) * s->toque;
  estGravar(i, v);
}
static int  etvLigado(void);
static int  hubDeOnde(void);   // a folha nova da TV (faixas_folha_tv.inc): 0 = nenhuma
static void etvAbriu(int i);
static void etvTecla(int ok, int voltar, int dx, int dy, int rep);
static void estAbrir(int i) {
  if (i == EST2_ATRASO && legenda2_traduzida()) return;
  if (i == EST_FUNDO_OPAC && !player_leg_estilo()->fundo) return;
  if (i == EST_ESPACO && estiloPreservadoAss(i)) return;
  ctl = ctlVis = i; ctlRep = 0;
  int fonteLocal = legfontes_selecionada(0);
  ctlSub = i == EST_COR ? player_leg_estilo()->cor
         : i == EST_FONTE && fonteLocal >= 0 ? TXT_FAMILIA_N + fonteLocal
         : i == EST_FONTE ? player_leg_estilo()->familia : 0;
  if (i == EST_COR_BORDA) {
    unsigned rgb = ajustes_leg_borda_rgb(player_leg_estilo()->corBorda);
    for (int c = 0; c < VIDEO_LEG_NCORES; c++)
      if (video_legenda_borda_rgb(c) == rgb) { ctlSub = c; break; }
  }
  if (estSlider(i)) ctlFrac = estFrac(i);
  if (etvLigado()) etvAbriu(i);
}
static void estEscolher(int i) {   // amostra / fonte `i`: aplica ao vivo
  VideoLegendaEstilo *e = player_leg_estilo();
  int pres = estiloPreservadoAss(ctl);   // OK no valor atual tambem vence o ASS
  ctlSub = i;
  if (ctl == EST_COR) {
    if (e->cor == i && !pres) return;
    e->cor = i;
    // COR: marca que a pessoa mexeu — dai em diante ela vence a cor que o
    // arquivo ASS pede (ver player_leg_estilo_tocou em player.h).
    player_leg_estilo_tocou(PLR_LEG_COR);
  } else if (ctl == EST_COR_BORDA) {
    if (e->corBorda == i && !pres) return;
    e->corBorda = i;
    player_leg_estilo_tocou(PLR_LEG_COR_BORDA);
  } else {
    if (i >= TXT_FAMILIA_N) {
      int local = i - TXT_FAMILIA_N;
      if (legfontes_selecionada(0) == local && !pres) return;
      player_leg_fonte_local_definir(local);
      return;
    }
    if (e->familia == i && !pres && legfontes_selecionada(0) < 0) return;
    player_leg_fonte_definir(i);
    return;
  }
  player_leg_estilo_mudou();
}

// Rotulo da linha `i` da coluna de legenda. Ate video_n_legenda() sao as
// embutidas; depois vem as dos addons.
static const char *rotuloLegenda(int i, const char **marca) {
  int emb = video_n_legenda();
  *marca = NULL;
  if (i < emb) {
    const VideoFaixa *f = video_legenda(i);
    // SELO "ASS" (#92): a faixa S_TEXT/ASS e a que o pipeline da TV desenha
    // sem posicao e comendo eventos simultaneos. Dizer isso na folha e o que
    // permite a pessoa preferir uma legenda externa enquanto a faixa
    // embutida nao passa pelo overlay proprio.
    if (i == legOverlayEsperando)
      *marca = i18n("Incorporada (lendo o \xc3\xadndice do arquivo\xe2\x80\xa6)");
    else if (codecImagem(f ? f->codec : NULL)) {
      if (i == legOverlay && mkvass_estado() == MKVASS_PREPARANDO)
        *marca = i18n("Incorporada (lendo o \xc3\xadndice do arquivo\xe2\x80\xa6)");
      else
        *marca = i18n("Imagem (PGS)");
    } else if (ehAss(f)) {
      if (i == legOverlay) {
        int e = mkvass_estado();
        *marca = legOverlayTV
               ? i18n("ASS: a TV desenha por enquanto (o app tenta de novo\xe2\x80\xa6)")
               : legOverlayRetomar
               ? i18n("Incorporada \xc2\xb7 ASS (desenhada pelo app, tentando de novo\xe2\x80\xa6)")
               : e == MKVASS_PREPARANDO
               ? i18n("Incorporada \xc2\xb7 ASS (lendo o \xc3\xadndice do arquivo\xe2\x80\xa6)")
               : mkvass_varredura()
               ? i18n("Incorporada \xc2\xb7 ASS (desenhada pelo app, varrendo o arquivo)")
               : i18n("Incorporada \xc2\xb7 ASS (desenhada pelo app)");
      } else if (i == legOverlayNoGo) {
        int e = legOverlayNoGoEstado;
        *marca = e == MKVASS_NOGO_SEM_RANGE ? i18n("ASS: a TV desenha (servidor sem Range)")
               : e == MKVASS_NOGO_HTTP     ? i18n("ASS: a TV desenha (o servidor recusou)")
               : e == MKVASS_NOGO_NAO_MKV  ? i18n("ASS: a TV desenha (a fonte n\xc3\xa3o \xc3\xa9 MKV)")
               : e == MKVASS_NOGO_FAIXA    ? i18n("ASS: a TV desenha (faixa n\xc3\xa3o \xc3\xa9 ASS)")
               : i18n("ASS: a TV desenha (arquivo sem \xc3\xadndice)");
      } else
        *marca = i18n("Incorporada \xc2\xb7 ASS (a TV pode cortar falas)");
    }
    return f ? f->rotulo : "";
  }
  { const Legenda *l = addons_legenda(i - emb);
    if (!l) return "";
    *marca = l->provedor[0] ? l->provedor : i18n("Legenda externa");
    return l->rotulo; }
}

// Liga a legenda `i` da lista combinada (-1 desliga; embutidas primeiro, depois
// as de addon). E o OK da folha, e tambem o que a legenda automatica usa: os
// dois tem de passar pelo mesmo caminho, senao uma faixa ASS escolhida sozinha
// iria a TV sem o overlay e sem a linha de log que a folha deixa.
static void escolherLegenda(int i) {
  if (!legTempMexendo) { legTempDona = 0; legTempDesde = 0; }
  {
    int emb = video_n_legenda();
    const VideoFaixa *fe = (i >= 0 && i < emb) ? video_legenda(i) : NULL;
    int vaiAoApp = fe && vaiOverlay(fe) && i != legOverlayNoGo && video_url_atual()[0] &&
#ifdef NV_ANDROID
                   fe->stream_id > 0;
#else
                   video_legenda_ordinal_mkv(i) >= 0;
#endif
    // Qualquer escolha encerra a colheita anterior: o fio do mkvass nao pode
    // continuar entregando ao overlay uma faixa que a pessoa acabou de trocar.
    // MENOS quando a escolha vai ao overlay: mkvass_iniciar_ordinal ja troca a
    // geracao (o fio velho sai sozinho) e, se for a faixa da PRE-BUSCA (#92,
    // v1.4.7), adota o fio vivo com o que ele ja leu antes do video — parar
    // aqui jogaria isso fora.
    if (!vaiAoApp) mkvass_parar();
    legOverlay = -1; legOverlayEsperando = -1; legOverlayEsperaReab = 0; legOverlayRetomar = 0; legOverlayTV = 0;
    if (i < 0)        { pilZerar(); pil.espera = 0; video_escolher_legenda(-1); legenda_desligar(); legExterna = -1; legExternaId[0] = 0;
                        legsync_primaria_outra(0); }   // F05: sem externa, sem AutoSync
    else if (i < emb) {
      const VideoFaixa *f = video_legenda(i);
      int ord = video_legenda_ordinal_mkv(i);
      legsync_primaria_outra(1);   // F05: a embutida ja acompanha o video
      if (!legTempMexendo) pilEmbutida(i18n("Embutida"), pilAgora());
      legenda_desligar(); legExterna = -1; legExternaId[0] = 0;
      // FAIXA ASS: o overlay do app assume (#92). O pipeline fica com a legenda
      // desligada e o mkvass colhe o texto do MKV a frente do playhead; se ele
      // declarar no-go, faixas_atualizar devolve a faixa ao pipeline. Uma
      // faixa em que ja desistimos vai direto ao pipeline.
      //
      // PELO ORDINAL NOS DOIS ALVOS (#92). Na LG isto passava f->numero — o
      // trackNum da TV — como se fosse TrackNumber do Matroska, e o overlay
      // colhia a faixa de outra lingua. O ordinal e resolvido contra as
      // TrackEntry na sonda do cabecalho.
      //
      // SEM ORDINAL AINDA (sonda nao voltou): a faixa vai a TV por enquanto,
      // a sonda e disparada ja e faixas_atualizar troca para o overlay quando
      // ela voltar com o par. NUNCA em silencio: cada caminho deixa uma linha
      // "[legenda] faixa N -> TV: motivo" — e a linha que faltou no #92 para
      // separar "o app desistiu" de "a TV desenha mal".
      if (vaiAoApp)
        overlayAssumir(i, ord);
      else {
        const char *motivo = motivoTV(i);
        if (f && i != legOverlayNoGo && video_url_atual()[0] && video_mkv_sondado() == 0) {
          // FORMATO AINDA DESCONHECIDO (a sonda do cabecalho nao voltou): a TV
          // NAO recebe a faixa por enquanto. Se for ASS/PGS o app desenha; o
          // desenhista da TV com ASS trava (pedido do dono, 23/10). Quando a
          // sonda voltar, faixas_atualizar decide: app ou TV.
          legOverlayEsperando = i; legOverlayEsperaReab = 0;
          video_sondar_mkv_agora();
          printf("[legenda] faixa %d (%s): waiting for the file check before choosing app or TV (TV subtitles off meanwhile)\n",
                 i, f->rotulo);
          fflush(stdout);
          video_escolher_legenda(-1);
        } else {
          printf("[legenda] faixa %d (%s, codec=%s) -> TV: %s\n", i, f ? f->rotulo : "?",
                 f && f->codec[0] ? f->codec : "?", motivo);
          fflush(stdout);
          video_escolher_legenda(i);
        }
      }
    }
    else {
      const Legenda *l = addons_legenda(i - emb);
      // So marca como ativa se houve o que aplicar: sem a URL o uMS nao recebe
      // nada, e a folha diria "ativa" sobre uma legenda que nunca subiu.
      if (l) {
        /* A fonte e os 16 tamanhos agora sao nossos, nao do firmware webOS. */
        // F05: legsync carrega pelo mesmo legenda.c e guarda o documento.
        video_escolher_legenda(-1);
        if (legTempMexendo) {
          legsync_primaria_outra(0);
          legenda_carregar_idioma(l->url, legenda_idioma(l->idioma, l->arquivo), NULL, NULL);
        } else {
          legsync_primaria_externa(l->url, legenda_idioma(l->idioma, l->arquivo), l->provedor);
          if (!emTroca) pilExterna(l);
        }
        legExterna = i;
        legendasui_id_addon(l, legExternaId);
      }
    }
  }
}

// --- A ESCOLHA MANUAL LEMBRADA (2.0.3, legmemoria.c) --------------------------
// Toda legenda escolhida a mao (folha, seletor, "Desativada") vai para a
// memoria do perfil: o idioma vira a "ultima escolha" e a faixa exata fica
// presa ao titulo. A automatica e as trocas do AutoSync NAO passam por aqui.
static void tituloAtual(char *dst, unsigned tam) {
  const CatItem *ci = cat_item(player_indice());
  dst[0] = 0;
  if (ci) legmem_id_titulo(ci->imdb[0] ? ci->imdb : ci->titulo, dst, tam);
}
// Etiqueta que nao e idioma ("(null)" da LG antes da sonda, "und") vira vazio:
// ela nao diz o que a pessoa quer no proximo titulo.
static void idiomaLembravel(const char *raw, char *dst, unsigned tam) {
  const char *c;
  ling_normalizar(raw, dst, tam);
  if (!strcasecmp(dst, "und") || !strcasecmp(dst, "none")) { dst[0] = 0; return; }
  for (c = dst; *c; c++)
    if (!((*c >= 'a' && *c <= 'z') || (*c >= 'A' && *c <= 'Z') || *c == '-')) { dst[0] = 0; return; }
}
static void lembrarEscolha(const LegMem *e) {
  legmem_guardar(e);
  printf("[legenda] escolha manual lembrada: '%s' (%s%s%s)\n", e->idioma[0] ? e->idioma : "?",
         e->tipo == 'e' ? "embutida" : e->tipo == 'a' ? "addon" : "nenhuma", e->tipo ? " " : "",
         e->tipo ? e->nome : "");
  fflush(stdout);
}
static void lembrarAddon(const Legenda *l) {
  LegMem e;
  if (!l || player_id_canal()[0]) return;
  addons_legendas_manual(l);
  memset(&e, 0, sizeof e);
  tituloAtual(e.titulo, sizeof e.titulo);
  e.tipo = 'a';
  legendasui_id_addon(l, e.id);
  idiomaLembravel(l->idioma, e.idioma, sizeof e.idioma);
  snprintf(e.nome, sizeof e.nome, "%s", l->provedor[0] ? l->provedor : l->rotulo);
  lembrarEscolha(&e);
}
// `i` na lista combinada (embutidas, depois addons); -1 = desligou a mao.
static void lembrarManual(int i) {
  LegMem e;
  int emb = video_n_legenda();
  if (player_id_canal()[0]) return;   // canal ao vivo: nada a lembrar
  memset(&e, 0, sizeof e);
  tituloAtual(e.titulo, sizeof e.titulo);
  if (i < 0) snprintf(e.idioma, sizeof e.idioma, "none");
  else if (i < emb) {
    const VideoFaixa *f = video_legenda(i);
    if (!f) return;
    e.tipo = 'e'; e.numero = f->numero;
    // #383: inteira explicita; id vazio de builds antigos e tipo desconhecido.
    e.id[0] = (f->tipoLeg == LING_LEG_FORCADA || f->tipoLeg == LING_LEG_LETREIROS || f->letreiro) ? 'f' :
              (f->tipoLeg == LING_LEG_COMPLETA || f->tipoLeg == LING_LEG_SDH) ? 'c' : 0;
    idiomaLembravel(f->idioma, e.idioma, sizeof e.idioma);
    snprintf(e.nome, sizeof e.nome, "%s", f->rotulo);
  } else { lembrarAddon(addons_legenda(i - emb)); return; }
  addons_legendas_manual(NULL);
  lembrarEscolha(&e);
}

static void lembrarAudioDoTitulo(const VideoFaixa *f) {
  if (!f || player_id_canal()[0]) return;
  // A ordem automatica (audioescolha.h) volta a esta faixa neste titulo, e
  // nos outros episodios: gravada no perfil (audiomemoria.h), com o numero
  // dela para a mesma release (bingeGroup).
  audioesc_lembrar_faixa(f->idioma, f->codec, f->rotulo, f->canais, video_audio_numero_memoria(f));
  idiomaPendenteDoTitulo[0] = 0;
  stream_continuidade_audio(f->idioma, 1);
}
// A escolha de audio da pessoa (folha de faixas) e a do Farol (#16) passam por aqui.
static void escolherAudioLembrando(int i) {
  lembrarAudioDoTitulo(video_audio(i));
  video_escolher_audio(i);
}

int faixas_audio_compativel(void) {
  signed char dts[FAROLACAO_FAIXAS_MAX];
  int n = video_n_audio(), at = video_audio_atual(), atDts = 0, i;
  const VideoFaixa *cur;
  // Canal ao vivo: alinhado a faixas_audio_trocar_compativel — o Farol nao mexe.
  if (player_id_canal()[0]) return -1;
  if (n <= 0) return -1;
  if (n > FAROLACAO_FAIXAS_MAX) n = FAROLACAO_FAIXAS_MAX;
  cur = (at >= 0 && at < n) ? video_audio(at) : NULL;
  if (cur) atDts = video_faixa_dts(cur) > 0;
  for (i = 0; i < n; i++) {
    const VideoFaixa *f = video_audio(i);
    dts[i] = (f && video_faixa_dts(f) > 0) ? 1 : 0;
  }
  return farolacao_audio_faixa_compativel(n, at, atDts, dts);
}

int faixas_audio_trocar_compativel(void) {
  int i;
  if (player_id_canal()[0]) return 0;   // canal ao vivo: o Farol nao mexe
  i = faixas_audio_compativel();
  if (i < 0) return 0;
  escolherAudioLembrando(i);
  return 1;
}

#if defined(NV_TPK) || defined(NV_WEBOS)
#else
static void aplicarExterno(int tipo, int k) {
  (void)k;
  if (tipo == FXA_DOPASUJ) {
    if (!audioext_dopasuj_ativo()) audioext_dopasuj_pedir();
  } else if (tipo == FXA_ORIGINAL) {
    audioext_original();
    player_toast_ex(i18n("Back to this file's own audio…"), 2500, "aj_audio-lines", PLR_TOM_INFO);
  }
}
#endif
// A version of the "From another source" pages: its audio now (and, from the
// hold-OK track list, this very track of it). The other copies of the file go
// with it as fallbacks; the version is remembered for the next episodes.
static void extUsar(const AudioExtCand *c, const AudioExtFaixa *faixa) {
  const Stream *st = c ? extFonteIdx(c->indice) : NULL;
  const AudioExtEntrada *en = c ? extEntIdx(c->indice) : NULL;
  char t[224];
  if (!st || !en) return;
  // The pick first: the series memory takes the series from the mark it sets
  // (the first pick of an episode had none, and nothing was remembered).
#if defined(NV_TPK) || defined(NV_WEBOS)
  audioext_escolher(st->url, st->cabecalhos, st->rotulo, c->idioma);
#else
  const char *idioma = faixa && ling_tem_nome(faixa->idioma) ? faixa->idioma : c->idioma;
  audioext_escolher(st->url, st->cabecalhos, st->rotulo, idioma);
  // Another episode's version: kept out of the series memory (audioext.h).
  if (exEpN > 0) audioext_episodio_outro(exEpN);
#endif
  { AudioExtIdent id;
    memset(&id, 0, sizeof id);
    snprintf(id.grupo, sizeof id.grupo, "%s", st->bingeGroup);
    snprintf(id.addon, sizeof id.addon, "%s", st->provedor);
#if defined(NV_TPK) || defined(NV_WEBOS)
    snprintf(id.idioma, sizeof id.idioma, "%.7s", faixa && faixa->idioma[0] ? faixa->idioma : c->idioma);
#else
    audioext_nome_versao(st->rotulo, id.nome, sizeof id.nome);
    snprintf(id.idioma, sizeof id.idioma, "%.7s", idioma);
#endif
    id.altura = st->altura; id.codec = en->codec;
    audioext_lembrar_serie(&id);
    if (faixa) audioext_lembrar_faixa_serie(faixa); }
  for (int r = 0; r < c->nReservas; r++) {
    const Stream *rs = extFonteIdx(c->reservas[r]);
    if (rs) audioext_reserva(rs->url, rs->cabecalhos);
  }
  if (faixa) audioext_definir_faixa(faixa->stream);
  // The debrid may still answer with its placeholder clip on the first open
  // (TorBox adds the file to the account): tried again. Said to be cached:
  // 3 times; nothing said (a formatter without marks): once; not cached: no.
  audioext_tentativas(extTentativasIdx(c->indice));
  printf("[ext-audio] from another source: #%d group %d lang=%s copies=%d%s\n", c->indice, c->grupo,
         c->idioma[0] ? c->idioma : "-", c->nReservas, faixa ? " (track picked)" : "");
  fflush(stdout);
  if (extGrandeIdx(c->indice) && ajustes_audio_externo_avisar_grande()) {
    char tam[24];
    audioext_tamanho_texto(en->bytes, tam, sizeof tam);
    plrui_decimal(tam);
    snprintf(t, sizeof t, i18n("Large file (%s): it is downloaded in full next to this video."), tam);
    player_toast_ex(t, 6000, "aj_triangle-alert", PLR_TOM_LIMITE);
  } else player_toast_ex(i18n("Loading the audio of the other version…"), 2500, "aj_loader", PLR_TOM_INFO);
}

#if defined(NV_TPK) || defined(NV_WEBOS)
// One of the player's audio tracks (`i` in video_audio): this file's own, or,
// while another source's audio plays, a rendition of the donor server.
static void aplicarFaixa(int i) {
  // While another version's audio plays the tracks are the donor server's
  // renditions: one of them switches (video_escolher_audio), nothing is
  // remembered for this title's own tracks.
  if (extMenu() && audioext_tocando()) {
    if (i != video_audio_atual()) {
#else
static void aplicar(void) {
  if (coluna == 0 && tipoLinha(foco[0], NULL) != FXA_FAIXA) {
    int k, tipo = tipoLinha(foco[0], &k);
    aplicarExterno(tipo, k);
    return;
  }
  // While another version's audio plays the rows are that file's tracks: one
  // of them reopens with it (video_escolher_audio), nothing is remembered for
  // this title's own tracks.
  if (coluna == 0 && extMenu() && audioext_tocando()) {
    if (foco[0] != video_audio_atual()) {
#endif
#if defined(NV_TPK) || defined(NV_WEBOS)
      video_escolher_audio(i);
#else
      video_escolher_audio(foco[0]);
#endif
      player_toast_ex(i18n("Loading the audio of the other version…"), 2500, "aj_loader", PLR_TOM_INFO);
    }
    return;
  }
#if defined(NV_TPK) || defined(NV_WEBOS)
  escolherAudioLembrando(i);
}
// One of this file's own tracks from a language page (owner 18/11): what the
// title remembers, then the pick (while another source's audio plays, that
// session closes and the file's audio comes back where the picture is).
static void aplicarFaixaArquivo(int i) {
  const VideoFaixa *f = arqFaixa(i);
  if (!f) return;
  if (i == video_audio_arquivo_atual()) return;
  lembrarAudioDoTitulo(f);
  if (audioext_tocando() || audioext_carregando()) player_toast_ex(i18n("Back to this file's own audio…"), 2500, "aj_audio-lines", PLR_TOM_INFO);
  video_escolher_audio_arquivo(i);
  arqLidoEm = 0; arqAtualEm = 0;
}
static void aplicar(void) {
#ifdef NV_TB_QUEIMA
  if (coluna == 0 && tbaVis() && foco[0] >= video_n_audio()) { video_tpk_tba_ok(foco[0] - video_n_audio()); return; }
  if (coluna == 0 && linhaTba(foco[0])) { video_tpk_tba_ok(0); return; }
#endif
  if (coluna == 0 && tipoLinha(foco[0], NULL) != FXA_FAIXA) return;   // the language rows open their page (faixas_evento)
#else
#endif
  if (coluna == 0) {
#if defined(NV_TPK) || defined(NV_WEBOS)
    aplicarFaixa(foco[0]);
#else
    escolherAudioLembrando(foco[0]);
#endif
  } else {
    // A pessoa escolheu: a automatica nao mexe mais nesta sessao, nem se a
    // escolha foi "Desativada".
    legAuto = 0;
    { int i = legDaLinha(foco[1] - 1); escolherLegenda(i); lembrarManual(i); }
  }
}

// LEGENDA AUTOMATICA (#129). Roda a cada quadro enquanto `legAuto` esta de pe,
// e so decide quando da para decidir bem (ling_legenda_auto). Os prazos existem
// porque as duas listas podem nunca "fechar": a sonda do MKV so dispara com
// buffer saudavel, e numa fonte lenta isso demora; o fio de legendas consulta
// cada addon com 25 s de teto. Vencido o prazo, decide-se com o que ha.
#define FX_AUTO_EMB_MS  10000u   // espera pelos idiomas das embutidas (era 30 s: a legenda do addon ja estava na mao)
#define FX_AUTO_FIM_MS  30000u   // desiste de vez: legenda ligada no minuto 5 assusta
// A mesma decisao de faixa exata antes e depois do sourceInfo.
static int legendaExata(const LegMem *mt, int nEmb, int nAdd) {
  int nums[NV_FAIXA_MAX];
  const char *emb[NV_FAIXA_MAX], *nomes[NV_FAIXA_MAX], *ids[LEG_MAX];
  char idsBuf[LEG_MAX][24];
  int i;
  for (i = 0; i < nEmb; i++) {
    const VideoFaixa *f = video_legenda(i);
    nums[i] = f ? f->numero : -1;
    emb[i] = f ? f->idioma : "";
    nomes[i] = f ? f->rotulo : "";
  }
  for (i = 0; i < nAdd; i++) { legendasui_id_addon(addons_legenda(i), idsBuf[i]); ids[i] = idsBuf[i]; }
  return legmem_exata(mt, nums, emb, nomes, nEmb, ids, nAdd);
}
// Outro episódio pode reutilizar o número para uma legenda do mesmo idioma
// mas de outro tipo. Só o marcador gravado a mão permite recusar esse número.
static int conferirTipoLembrado(const LegMem *m, int r, const char *const *emb,
                                const int *tipos, const char *const *rot, int nEmb) {
  if (m->tipo != 'e' || r < 0) return r;
  if (r >= nEmb) return -1;
  int t = tipos[r];
  if (t == LING_LEG_COMUM) return r;  // sem informação do arquivo
  int parcial = t == LING_LEG_FORCADA || t == LING_LEG_LETREIROS;
  if (!strcmp(m->id, "f")) return parcial ? r : -1;
  if (strcmp(m->id, "c")) return r;  // gravações anteriores ao #383
  // Completa e SDH compartilham 'c'. Só distingui-las com nome inequívoco
  // na memória e uma única faixa do tipo lembrado no mesmo idioma.
  int anterior = ling_tipo_legenda(m->nome, 0, 0);
  if (anterior != t && (anterior == LING_LEG_COMPLETA || anterior == LING_LEG_SDH) &&
      m->idioma[0] && strlen(m->nome) < sizeof m->nome - 1) {
    // Preservar a região (#777). Duas opções com a mesma melhor nota
    // deixam o número original como desempate entre completa e SDH.
    int alvo = -1, empate = 0;
    int nota = rot ? ling_nota_regional(emb[r], rot[r], m->idioma) : 0;
    for (int i = 0; i < nEmb; i++) {
      if (tipos[i] != anterior || !ling_casa(emb[i], m->idioma)) continue;
      int n = rot ? ling_nota_regional(emb[i], rot[i], m->idioma) : 1;
      if (n < nota) continue;
      if (n == nota && alvo >= 0) { empate = 1; continue; }
      alvo = i; nota = n; empate = 0;
    }
    if (alvo >= 0 && !empate) return alvo;
  }
  return parcial ? -1 : r;
}
static void legendaPreDownload(void) {
  char tit[64]; int origem, r, n;
  const LegMem *mt;
  const CatItem *ci;
  if (!legAuto || !player_aberto() || player_com_video() || player_id_canal()[0]) return;
  ci = cat_item(player_indice());
  if (!ci || !ci->imdb[0]) return;
  tituloAtual(tit, sizeof tit);
  mt = tit[0] ? legmem_do_titulo(tit) : NULL;
  legmem_preferencia(ling_legenda(), mt, legmem_ultima(), &origem);
  if (origem != LEGMEM_DE_TITULO || mt->tipo != 'a') return;
  n = addons_n_legendas(); if (n > LEG_MAX) n = LEG_MAX;
  r = legendaExata(mt, 0, n);
  if (r >= 0) {
    const Legenda *l = addons_legenda(r);
    if (l) legenda_pre_baixar(l->url);
  }
}
// #777: copia dos rotulos de addon para a decisao regional. Estatico e um so
// para a automatica e a temporaria: as duas rodam no fio principal, nunca uma
// dentro da outra, e 16 KB por funcao na PILHA da TV (128 KB no fio da LG/
// Tizen) pesava. Preenchido so com preferencia regional — sem ela o nome nao
// entra na conta e o custo e zero.
static char legAddRotulos[LEG_MAX][sizeof ((Legenda *)0)->rotulo];

static void legendaAutomatica(Uint32 agora) {
  const char *emb[NV_FAIXA_MAX], *add[LEG_MAX], *audio, *pref;
  const char *embRot[NV_FAIXA_MAX], *addRot[LEG_MAX];   // #777: regiao so no nome
  const VideoFaixa *fa;
  const CatItem *ci;
  const LegMem *mt;
  char tit[64], addIdiomas[LEG_MAX][sizeof ((Legenda *)0)->idioma];
  int tipos[NV_FAIXA_MAX], formatos[NV_FAIXA_MAX];
  int nEmb, nAdd = 0, embFechado, addFechado = 1, i, r, soForcada, origem, forcadaAuto, regionalPref;
  Uint32 passou;
  if (!legAuto || aberta || !player_aberto() || !player_com_video()) return;
  // Canal ao vivo nao tem legenda de addon nem idioma no arquivo que valha.
  if (player_id_canal()[0]) { legAuto = 0; return; }
  // A lista de faixas so existe depois do sourceInfo (LG) / lerFaixas (Tizen).
  // Antes dele a sonda "ja voltou" por falta de pendencia (ver
  // video_mkv_sondado) e as embutidas pareceriam fechadas e vazias.
  if (!legAutoDesde) legAutoDesde = agora | 1u;
  // `| 1` poe o marco 1 ms A FRENTE de um `agora` par: sem a guarda, o
  // primeiro quadro dava agora - marco = -1, e o log dizia "aos 4294967295 ms".
  passou = (Sint32)(agora - legAutoDesde) > 0 ? agora - legAutoDesde : 0;
  if (!video_n_audio() && !video_n_legenda() && passou < 8000u) return;
  // 2.0.3: A PREFERENCIA EM VIGOR nao e mais so a de Ajustes/da conta. Antes,
  // sem idioma em Ajustes (o caso da TCL do dono) isto decidia NADA no
  // primeiro quadro e a legenda escolhida a mao nunca voltava. Agora: a
  // escolha deste titulo > Ajustes > a ultima escolha a mao (legmemoria.h).
  ci = cat_item(player_indice());
  tituloAtual(tit, sizeof tit);
  mt = tit[0] ? legmem_do_titulo(tit) : NULL;
  pref = legmem_preferencia(ling_legenda(), mt, legmem_ultima(), &origem);
  nEmb = video_n_legenda();
  if (nEmb > NV_FAIXA_MAX) nEmb = NV_FAIXA_MAX;
  // Faixa de LETREIROS/FORCADA nunca liga como a legenda inteira: nao traduz
  // o dialogo, e ligada pela preferencia parece legenda quebrada. #287: ela so
  // liga quando o AUDIO ja esta no idioma da legenda (ling_legenda_auto_tipo).
  regionalPref = ling_prefere_regional(pref);
  for (i = 0; i < nEmb; i++) {
    const VideoFaixa *f = video_legenda(i);
    emb[i] = f ? f->idioma : "";
    embRot[i] = f ? (f->nome[0] ? f->nome : f->rotulo) : "";  // webOS: a sonda guarda o nome em nome, o rotulo da TV e so o idioma
#ifdef NV_TB_QUEIMA
    // Burned in (tbburn.h): every burnable ASS track is out of Main's pick.
    if (video_tpk_leg_oculta(i)) emb[i] = "zxx";
#endif
    tipos[i] = !f ? LING_LEG_COMUM : f->tipoLeg ? f->tipoLeg : f->letreiro ? LING_LEG_LETREIROS : LING_LEG_COMUM;
    formatos[i] = ling_formato_legenda(f ? f->codec : "");
  }
  fa = video_audio(video_audio_atual());
  audio = fa ? fa->idioma : "";
  // #383: A LEGENDA INTEIRA ESCOLHIDA A MAO NESTE TITULO vence o #287. A faixa
  // exata quase nunca existe no episodio seguinte (addon: o id leva a URL, que
  // e de UM episodio; embutida: outro numero em outra fonte) e o que sobra e o
  // idioma — com o audio no mesmo idioma o #287 respondia "so a forcada" e a
  // escolha sumia: serie em ingles com legenda em ingles abria sem legenda.
  forcadaAuto = ajustes_legenda_forcada_auto() &&
                !(origem == LEGMEM_DE_TITULO &&
                  (mt->tipo == 'a' || (mt->tipo == 'e' && !strcmp(mt->id, "c"))));
  soForcada = forcadaAuto && audio[0] && pref[0] &&
              strcasecmp(pref, "none") && ling_casa(audio, pref);
  embFechado = video_mkv_sondado() != 0 || passou >= FX_AUTO_EMB_MS;
  // So confia na lista dos addons quando ela e DESTE titulo: sem imdb o app
  // nao pede legenda nenhuma (app.c), e o que estiver em memoria e do anterior.
  if (ci && ci->imdb[0]) {
    nAdd = addons_legendas_para_auto(passou >= FX_AUTO_FIM_MS, &addFechado);
    if (nAdd > LEG_MAX) nAdd = LEG_MAX;
    for (i = 0; i < nAdd; i++) {
      const Legenda *l = addons_legenda(i);
      snprintf(addIdiomas[i], sizeof addIdiomas[i], "%s", l ? l->idioma : "");
      add[i] = addIdiomas[i];
      // Copia como o idioma: a lista do addon pode mudar no fio de busca no
      // meio da decisao, e um ponteiro solto leria o titulo anterior.
      if (regionalPref) {
        snprintf(legAddRotulos[i], sizeof legAddRotulos[i], "%s", l ? l->rotulo : "");
        addRot[i] = legAddRotulos[i];
      }
    }
  }
  if (passou >= FX_AUTO_FIM_MS) embFechado = addFechado = 1;
  // Desempate IA do worker: o pedido sai CEDO, na primeira passada com 2+
  // candidatas — a busca de addons leva segundos e e nessa janela que a
  // resposta chega, sem custar um milissequndo a mais de espera. Uma vez
  // por reproducao; metadados sanitizados, nunca url nem conteudo. Sem o
  // consentimento de IA do perfil (farolconsent, nasce desligado) NADA sai:
  // nem pedido se monta — e na aplicacao o consentimento e relido, entao
  // revogar no meio ou trocar de perfil aposentam o veredito pendente.
  if (!legIaPedido && nAdd >= 2 && ialegenda_ativo() && legIaGeracao &&
      farolconsent_llm_ativo()) {
    int q, nc = nAdd < LEG_IA_MAX ? nAdd : LEG_IA_MAX;
    IaLegCandidata cand[LEG_IA_MAX];
    uint64_t imp = 0;
    for (q = 0; q < nc; q++) {
      const Legenda *l = addons_legenda(q);
      if (!l) break;
      snprintf(cand[q].id, sizeof cand[q].id, "l%d", q);
      snprintf(cand[q].idioma, sizeof cand[q].idioma, "%s", l->idioma);
      snprintf(cand[q].rotulo, sizeof cand[q].rotulo, "%.90s", l->arquivo);
      cand[q].sdh = ling_nome_sdh(l->arquivo) || ling_nome_sdh(l->rotulo);
      cand[q].comExtras = l->comExtras;
      imp = imp * 131 + legsync_hash_url(l->url);
    }
    if (q == nc) {
      char conj[48];
      snprintf(conj, sizeof conj, "leg-%u", legIaGeracao);
      int temp = -1, ep = -1, contexto = ci && !strcmp(ci->tipo, "movie");
      if (ci && !strcmp(ci->tipo, "series")) {
        player_episodio_atual(&temp, &ep);
        contexto = temp >= 0 && ep > 0;
      }
      if (contexto && ialegenda_desempate_pedir_midia(conj, pref, cand, nc, temp, ep)) {
        legIaPedido = 1;
        legIaImpressao = imp;
        legIaImpressaoN = nAdd;
      }
    }
  }
  // O MESMO TITULO: a faixa exata que a pessoa escolheu, se ainda existe. Ela
  // vale mais que "a primeira do idioma" (o arquivo pode ter pt e pt-BR, ou a
  // completa e a SDH). Ainda nao apareceu e a lista dela nao fechou: espera.
  if (origem == LEGMEM_DE_TITULO && mt->tipo) {
    r = legendaExata(mt, nEmb, nAdd);
    r = conferirTipoLembrado(mt, r, emb, tipos, regionalPref ? embRot : NULL, nEmb);
    if (r < 0 && !(mt->tipo == 'e' ? embFechado : addFechado)) return;
    if (!embFechado && mt->tipo == 'e' && r >= 0 && r < nEmb && tipos[r] == LING_LEG_COMUM &&
        (!strcmp(mt->id, "c") || !strcmp(mt->id, "f"))) {
      // webOS/TPK: pedir a mesma sonda de escolherLegenda, mas decidir o
      // número só quando chegarem os tipos ou vencer o prazo já existente.
      if (r != legendaAtiva() && r != legOverlayNoGo && video_url_atual()[0])
        video_sondar_mkv_agora();
      return;
    }
#ifdef NV_TB_QUEIMA
    /* Burned in (owner 23/11/2026, LOG 2: Kaguya and Married Couple): the
     * exact track of this title skipped the burned-in mask below, so Nuvio
     * drew an embedded ASS track over TorBox's burned picture. While burned
     * the remembered track counts only if it is not an ASS track; else the
     * usual pick runs over the other tracks. */
    if (r >= 0 && r < nEmb && video_tpk_leg_oculta(r)) {
      printf("[legenda] automatica: faixa exata deste titulo (embutida %d) e ASS com a queima ligada: fora; escolha normal sobre as outras\n", r);
      fflush(stdout);
      r = -1;
    }
#endif
    if (mt->tipo == 'e' && !strcmp(mt->id, "f") &&
        (r < 0 || (r < nEmb && tipos[r] == LING_LEG_COMUM))) {
      // Escolha explícita: pedir ao seletor do #287 só as forçadas/letreiros
      // do idioma lembrado, mesmo que o áudio ou o ajuste tenham mudado.
      int f = ling_legenda_auto_fmt3(pref, pref, 1, 0, emb, tipos, formatos,
                                    regionalPref ? embRot : NULL, nEmb, embFechado,
                                    NULL, NULL, 0, 1, NULL);
      if (f >= 0) r = f;
    }
    if (r >= 0) {
      legAuto = 0;
      printf("[legenda] automatica: ultima escolha '%s' -> %s %d (faixa exata deste titulo) aos %u ms\n",
             mt->idioma[0] ? mt->idioma : "?", r < nEmb ? "embutida" : "addon",
             r < nEmb ? r : r - nEmb, (unsigned)passou);
      fflush(stdout);
      if (r == legendaAtiva() &&
          !(r < nEmb && legOverlay != r && vaiOverlay(video_legenda(r)) && video_legenda_ordinal_mkv(r) >= 0))
        return;
      escolherLegenda(r);
      return;
    }
  }
  r = ling_legenda_auto_fmt3(pref, audio, forcadaAuto, ajustes_legenda_evitar_sdh(),
                             emb, tipos, formatos, regionalPref ? embRot : NULL, nEmb, embFechado,
                             add, regionalPref ? addRot : NULL, nAdd, addFechado,
                             legauto_midia(video_url_atual()));
  if (ajustes_legenda_evitar_sdh() && r >= 0 && r < nEmb &&
      tipos[r] == LING_LEG_SDH)
    r = LING_AUTO_NADA;
  if (r == LING_AUTO_ESPERA) {
    // Passou do primeiro instante e ainda procura: a ilha diz o que esta fazendo.
    if (!soForcada && passou >= 1200u && pref[0] && strcasecmp(pref, "none")) pilBuscando(pref, agora);
    return;
  }
  legAuto = 0;
  if (r == LING_AUTO_NADA && soForcada) {
    // #287: o audio ja esta no idioma da legenda e o arquivo nao tem forcada.
    // Sem legenda e o pedido, nao uma falha: a ilha fica quieta.
    pilBusca = 0;
    printf("[legenda] automatica: audio em '%s' = legenda '%s', sem forcada: nenhuma\n",
           audio, pref);
    fflush(stdout);
    return;
  }
  if (r == LING_AUTO_NADA) {
    pilBusca = 0;
    // A PESSOA DESLIGOU A MAO (neste titulo, ou por ultimo): nenhuma, mesmo
    // que o arquivo marque uma faixa como padrao.
    if (!strcasecmp(pref, "none") && (origem == LEGMEM_DE_TITULO || origem == LEGMEM_DE_ULTIMA)) {
#ifdef NV_TB_QUEIMA
      /* Log 13 (23/11/2026): "none" was saved because burn-in carries the
       * signs. Burn-in is wanted but not on (the file is not in TorBox, it
       * failed): Nuvio draws the track it would burn (Signs & Songs / forced).
       * The saved "none" stays; if burn-in comes on later, the burned-picture
       * rule takes Main off this embedded ASS track. */
      { int q = video_tpk_queimar_desejada();
        if (q >= 0 && q < nEmb) {
          printf("[legenda] automatica: burn-in wanted but not on: drawing the track it would burn (faixa %d)\n", q);
          fflush(stdout);
          if (q == legendaAtiva() &&
              !(legOverlay != q && vaiOverlay(video_legenda(q)) && video_legenda_ordinal_mkv(q) >= 0))
            return;
          escolherLegenda(q);
          return;
        } }
#endif
      printf("[legenda] automatica: ultima escolha 'none' -> nenhuma\n");
      fflush(stdout);
      if (legendaAtiva() >= 0) escolherLegenda(-1);
      return;
    }
    if (pref[0] && strcasecmp(pref, "none")) {
      // Antes era silencio: a pessoa nao sabia se o app tentou. Agora a ilha diz.
      pilFalhou(pref, agora);
      printf("[legenda] automatica: nada em '%s' (%d embutida(s), %d de addon)\n",
             pref, nEmb, nAdd);
    }
    fflush(stdout);
    return;
  }
  // Ja esta nela (o arquivo marcou a faixa como padrao): nao religa — a nao
  // ser que seja ASS com a TV desenhando: ai o overlay do app assume, que e o
  // motivo do #92 (e o que adota a pre-busca feita antes do video).
  if (r == legendaAtiva() &&
      !(r < nEmb && legOverlay != r && vaiOverlay(video_legenda(r)) && video_legenda_ordinal_mkv(r) >= 0)) {
    // A faixa certa JA esta no ar. Se foi a temporaria do replay que ligou,
    // a posse passa para a automatica — sem isto o fim do replay desligava
    // a legenda que a propria automatica acabou de confirmar.
    legTempDona = 0; legTempDesde = 0;
    return;
  }
  // Varias legendas do idioma: a melhor, nao a primeira que respondeu (idioma
  // exato, nome parecido com o arquivo, a que ja deu certo neste titulo).
  if (r >= nEmb) {
    Legenda *v = malloc(sizeof *v * LEG_MAX);
    if (v) {
      int nv = addons_legendas_copiar(v, nAdd, NULL, NULL);
      uint64_t lem = ci ? legauto_lembrada(ci->imdb[0] ? ci->imdb : ci->titulo, pref) : 0;
      // #743: "Evitar SDH" tambem vale para a escolha entre as do addon — o
      // addon nao manda a flag, entao vale o nome do arquivo E o rotulo: um
      // "movie.srt" anonimo pode vir marcado "SDH" no rotulo. Se TODAS sao
      // SDH, a decisao e NADA (a preferida e a comum, nao a de surdos).
      // Veredito do worker, SE ja chegou e SE a lista ainda e a mesma da
      // impressao: reordena a copia ANTES do filtro sdh (os ids sao posicoes
      // da lista pre-filtro). Empate de pontuacao cai para a sugestao;
      // diferenca de pontuacao das regras continua mandando. Impressao nao
      // bateu (lista mudou no meio da busca)? Descarta — indice velho nunca.
      if (legIaPedido && nv > 1 && nv == legIaImpressaoN &&
          farolconsent_llm_ativo()) {
        unsigned gen;
        if (ialegenda_desempate_estado(&gen) == IALEG_PRONTO) {
          uint64_t imp = 0;
          int q, nc = nv < LEG_IA_MAX ? nv : LEG_IA_MAX;
          for (q = 0; q < nc; q++) imp = imp * 131 + legsync_hash_url(v[q].url);
          if (imp == legIaImpressao) {
            char ordem[LEG_IA_MAX][24];
            int no = ialegenda_desempate_resultado(gen, ordem, LEG_IA_MAX);
            if (no > 0) {
              // So o prefixo enviado pode mudar de lugar. Insercao estavel:
              // os demais mantem a ordem local e a pilha da TV recebe UMA
              // Legenda, nunca as 256 entradas da lista de addons.
              int id[LEG_IA_MAX], w = 0;
              for (q = 0; q < nc; q++) id[q] = q;
              for (q = 0; q < no && w < nc; q++) {
                if (ordem[q][0] != 'l') continue;
                int idx = atoi(ordem[q] + 1), z = w;
                while (z < nc && id[z] != idx) z++;
                if (z == nc) continue;
                if (z > w) {
                  Legenda tmp = v[z];
                  memmove(v + w + 1, v + w, (size_t)(z - w) * sizeof *v);
                  memmove(id + w + 1, id + w, (size_t)(z - w) * sizeof *id);
                  v[w] = tmp;
                  id[w] = idx;
                }
                w++;
              }
            }
          }
        }
      }
      if (ajustes_legenda_evitar_sdh()) {
        int w = 0;
        for (i = 0; i < nv; i++)
          if (!ling_nome_sdh(v[i].arquivo) && !ling_nome_sdh(v[i].rotulo)) {
            if (w != i) v[w] = v[i];
            w++;
          }
        if (w) nv = w;
        else { free(v); v = NULL; r = LING_AUTO_NADA; legAutoSemComum = 1; }
      }
      if (v) {
      int b = legauto_escolher(v, nv, pref, legauto_midia(video_url_atual()), NULL, 0, lem);
      if (b < 0 && ajustes_legenda_evitar_sdh()) r = LING_AUTO_NADA;
      if (r != LING_AUTO_NADA && b >= 0 && b < nv) {
        // O indice voltou da lista FILTRADA: achar a mesma URL na combinada.
        const char *esc = v[b].url;
        int k;
        for (k = 0; k < nAdd; k++) {
          const Legenda *l = addons_legenda(k);
          if (l && !strcmp(l->url, esc)) { r = nEmb + k; break; }
        }
      }
      free(v);
    }
    }
  }
  // "Evitar SDH" sem nenhuma comum: decisao NADA nunca indexa emb/tipos/add.
  if (r == LING_AUTO_NADA) {
    // Um lote parcial so com SDH ainda pode ganhar uma comum ou a reserva.
    if (!addFechado) { legAuto = 1; return; }
    legAutoSemComum = 0;
    pilBusca = 0;
    if (pref[0] && strcasecmp(pref, "none")) {
      pilFalhou(pref, agora);
      printf("[legenda] automatica: nada em '%s' (%d embutida(s), %d de addon)\n",
             pref, nEmb, nAdd);
    }
    fflush(stdout);
    return;
  }
  if (origem == LEGMEM_DE_TITULO || origem == LEGMEM_DE_ULTIMA)
    printf("[legenda] automatica: ultima escolha '%s' -> %s %d (%s%s) aos %u ms\n", pref,
           r < nEmb ? "embutida" : "addon", r < nEmb ? r : r - nEmb,
           r < nEmb ? emb[r] : add[r - nEmb],
           r < nEmb && tipos[r] == LING_LEG_FORCADA ? ", forcada: audio no mesmo idioma" :
           r < nEmb && tipos[r] == LING_LEG_LETREIROS ? ", letreiros: audio no mesmo idioma" : "",
           (unsigned)passou);
  else
    printf("[legenda] automatica: '%s' -> %s %d (%s%s) aos %u ms\n", pref,
           r < nEmb ? "embutida" : "addon", r < nEmb ? r : r - nEmb,
           r < nEmb ? emb[r] : add[r - nEmb],
           r < nEmb && tipos[r] == LING_LEG_FORCADA ? ", forcada: audio no mesmo idioma" :
           r < nEmb && tipos[r] == LING_LEG_LETREIROS ? ", letreiros: audio no mesmo idioma" : "",
           (unsigned)passou);
  if (r >= 0 && r < nEmb)
    printf("[legenda] automatica: formato=%s tipo=%d (%d embutida(s) no idioma)\n",
           formatos[r] == LING_FMT_ASS ? "ass" : formatos[r] == LING_FMT_IMAGEM ? "imagem" : "texto",
           tipos[r], ({ int c = 0; for (int x = 0; x < nEmb; x++) if (emb[x][0] && ling_casa(emb[x], emb[r])) c++; c; }));
  fflush(stdout);
  escolherLegenda(r);
}

// Os passos de ESQUERDA/DIREITA do volume, da velocidade e do atraso da barra
// de estilo: um caminho so para a seta e para os discos < > do ponteiro.
static void passoVolume(int d) {
  int antes = cacheboost_volume(), v = cacheboost_volume_passo(d);
  if (v != antes) cacheboost_backend_ganho(v);
}
static void passoVelocidade(int d) {
  int antes = video_velocidade_atual(), v = vel_passo(antes, d);
  if (v != antes) { video_velocidade(v); velPedidaUi = v; }
}
static void aplicarNoiteEstereoVivo(int ligado) {
  AudioCand c[NV_FAIXA_MAX];
  int n = video_n_audio(), at = video_audio_atual(), i;
  if (modonoite_capacidade() != MN_CAP_ESTEREO || player_id_canal()[0] || n < 2 || (extMenu() && audioext_tocando())) return;
  if (n > NV_FAIXA_MAX) n = NV_FAIXA_MAX;
  for (i = 0; i < n; i++) {
    const VideoFaixa *f = video_audio(i);
    memset(&c[i], 0, sizeof c[i]);
    c[i].idioma = f ? f->idioma : "";
    c[i].codec  = f ? f->codec  : "";
    c[i].rotulo = f ? f->rotulo : "";
    c[i].canais = f ? f->canais : 0;
    c[i].dts    = f ? audioesc_dts_truehd(f->codec, f->rotulo) : 0;
#ifdef __EMSCRIPTEN__
    c[i].pode   = !c[i].dts;
#else
    c[i].pode   = 1;
#endif
    c[i].numero = -1;
  }
  if (ligado) {
    int e = audioesc_estereo(c, n, at, AUDIOESC_PREF1);
    if (e >= 0 && e != at) { legsync_audio_trocou(); video_escolher_audio(e); }
  } else {
    const VideoFaixa *fa = at >= 0 && at < n ? video_audio(at) : NULL;
    int k = audioesc_escolher(c, n, NULL);
    if (k >= 0 && k != at && (!fa || !fa->idioma[0] || !c[k].idioma[0] || ling_casa(c[k].idioma, fa->idioma))) {
      legsync_audio_trocou(); video_escolher_audio(k);
    }
  }
}
static void passoNoite(int d) {
  int proc = modonoite_capacidade() == MN_CAP_PROCESSA;
  int maxN = proc ? 2 : 1;
  int atual = ajustes_modo_noite();
  int novo;
  if (!proc && atual > 1) atual = 1;
  novo = atual + d;
  if (novo < 0) novo = 0;
  if (novo > maxN) novo = maxN;
  if (novo == atual) return;
  ajustes_modo_noite_definir(novo);
  if (!proc) aplicarNoiteEstereoVivo(novo > 0);
}
static void aplicarAtrasoAudio(int v) {
#ifdef NV_ATRASO_MEM
  atrasoTituloAplicar(v);
  atrasoGuardar(atrasoTitulo, v);
#else
  video_audio_atraso_definir(v);
#endif
}
#ifdef NV_ATRASO_MEM
static int somEscopo;   // régua aberta: 1 = grava na saída, 0 = só neste vídeo
static int hubSomNaSaida(void);
static void hubSomQuadro(void); static int hubAtrasoValor(void);
static void hubSomReconhecer(void);
#endif
static void passoAtrasoAudio(int d) {
  if (!atrasoVisivel()) return;
#ifdef NV_ATRASO_MEM
  hubSomReconhecer();   // antes do passo: o Voltar parte do que estava guardado
#endif
#ifdef NV_ATRASO_MEM
  int naSaida = hubSomNaSaida();
  int v = naSaida ? som_atraso(somGrupo) : atrasoTitMs;
#else
  int v = video_audio_atraso_obter();
#endif
  v += d * VIDEO_AUDIO_ATRASO_PASSO_MS;
  if (v < -VIDEO_AUDIO_ATRASO_MAX_MS) v = -VIDEO_AUDIO_ATRASO_MAX_MS;
  if (v > VIDEO_AUDIO_ATRASO_MAX_MS) v = VIDEO_AUDIO_ATRASO_MAX_MS;
#ifdef NV_ATRASO_MEM
  if (naSaida) { som_atraso_definir(somGrupo, v); atrasoAplicar(); return; }
#endif
  aplicarAtrasoAudio(v);
}
#if defined(NV_TPK) || defined(NV_WEBOS)
// A chave e a primeira linha externa. Com o audio ligado, a segunda e Fonte.
static void auFocarChave(void) {
  auMontar();
  for (int i = 0; i < auLN; i++) {
    if (auL[i].tipo == FXA_ORIGINAL || auL[i].tipo == FXA_ENTRADA) {
      foco[0] = i;
      break;
    }
  }
  if (foco[0] >= auLN) foco[0] = auLN > 0 ? auLN - 1 : 0;
  ajustarRolagem();
}
#endif
static void ativarExterna(int row) {
  if (row == FXA_ORIGINAL) {
    audioext_original();
    player_toast_ex(i18n("Back to this file's own audio…"), 2500, "aj_audio-lines", PLR_TOM_INFO);
#if defined(NV_TPK) || defined(NV_WEBOS)
    // TV keeps the sheet open on the off switch so chaveAudio springs 1 -> 0.
    auAssin = 1;
    auFocarChave();
#else
    aberta = 0;
#endif
  } else {
#if defined(NV_TPK) || defined(NV_WEBOS)
    exAbrir(-1);  // all external versions, independent of the language pages
#else
#ifdef NV_ANDROID
    if (!ajustes_audio_externo()) {
      int op = ajustes_rapido_op("externalAudioLocal");
      if (op < 0 || !ajustes_op_definir(op, 0)) return;
    }
#endif
    exAbrir();
#endif
  }
}
// As teclas da aba Estilo. Devolve 0 so para "Voltar" sem controle aberto (o
// chamador fecha o painel); o resto e sempre tratado aqui.
static int estiloTecla(SDL_Keycode k, int rep) {
  int *f = &foco[FX_COL_ESTILO];
  int voltar = k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE;
  int ok = k == SDLK_RETURN || k == SDLK_KP_ENTER;
  int dx = k == SDLK_RIGHT ? 1 : k == SDLK_LEFT ? -1 : 0, dy = k == SDLK_DOWN ? 1 : k == SDLK_UP ? -1 : 0;
  ctlRep = rep ? ctlRep + 1 : 0;
  if (*f >= nEst()) *f = nEst() - 1;
  if (*f < 0) *f = 0;
  if (ctl >= 0) {
    int j, t;
    for (j = 0; j < nEst(); j++) if (estLinhas[j] == ctl) break;
    if (j >= nEst()) { ctl = -1; return 1; }
    t = estTipo(ctl);
    if (t != 4 && etvLigado()) { etvTecla(ok, voltar, dx, dy, rep); return 1; }
    if (voltar) { ctl = -1; return 1; }
#if ASS_NOVO
    if (t == 4) {   // picture sync: Left/Right 1 ms (held: faster), OK switches normal / busy
      if (ok) sincPesada = !sincPesada;
      else if (dx) legimagem_ajustar(dx * (!rep ? 1 : ctlRep > 24 ? 10 : ctlRep > 8 ? 5 : 1), sincPesada);
      return 1;
    }
#endif
    if (ok) { if (t > 1) estEscolher(ctlSub); ctl = -1; return 1; }
    if (t == 1) { if (dx) estPasso(ctl, dx, rep); }
    else if (t == 2) { if (dx) estEscolher((ctlSub + dx + VIDEO_LEG_NCORES) % VIDEO_LEG_NCORES); }
    else {   // fontes: 2 colunas, bundled followed by imported faces
      int n = ctlSub + dx + dy * 2;
      if (n >= 0 && n < TXT_FAMILIA_N + legfontes_n()) estEscolher(n);
    }
    return 1;
  }
  if (voltar) return 0;
  // A grade de FX_BARRA_COLS colunas: as quatro setas andam nela; a esquerda da
  // primeira coluna volta para a lista de legendas.
  if (dx < 0) { if (*f % FX_BARRA_COLS) (*f)--; else if (!hubDeOnde()) coluna = 1; }
  else if (dx > 0) { if (*f % FX_BARRA_COLS < FX_BARRA_COLS - 1 && *f + 1 < nEst()) (*f)++; }
  else if (dy < 0) { if (*f >= FX_BARRA_COLS) *f -= FX_BARRA_COLS; }
  else if (dy > 0) {
    int n = nEst();
    if (*f + FX_BARRA_COLS < n) *f += FX_BARRA_COLS;
    else if (*f / FX_BARRA_COLS < (n - 1) / FX_BARRA_COLS) *f = n - 1;
  }
  else if (ok) {
    int id = estId(*f);
    if (estTipo(id) || (id == 6 && etvLigado())) estAbrir(id); else ciclarEstilo(id);
  }
  return 1;
}

// The editor's rows: offset, step, the last match's candidates, the lengths'
// hint, Match here, Reset. tipo[i] = SED_*, arg[i] = candidate index.
static int sincLinhas(int *tipo, int *arg) {
  int n = 0, km[3], kp[3], nk = audioext_kandydatos(km, kp, 3);
  tipo[n] = SED_OFFSET; arg[n++] = 0;
  tipo[n] = SED_PASSO; arg[n++] = 0;
  for (int i = 0; i < nk; i++) { tipo[n] = SED_KAND; arg[n++] = i; }
  if (audioext_dica_ms()) { tipo[n] = SED_DICA; arg[n++] = 0; }
#if defined(NV_TPK) || defined(NV_WEBOS)
  // No "Match here" (owner 17/11): the sync runs by itself (subtitles, then
  // audio); this editor is for setting the time by hand. "Scan again" (owner
  // 18/11) runs that whole sync once more from where the picture is.
  tipo[n] = SED_SCAN; arg[n++] = 0;
#else
  tipo[n] = SED_AQUI; arg[n++] = 0;
#endif
  tipo[n] = SED_ZERAR; arg[n++] = 0;
  return n;
}
// Reset: 0 ms; with another cut, where the last match put it (owner's log
// 28/11, The Fellowship of the Ring: 0 ms is never right 50 min apart, and
// it lost the sync until a search by hand).
static int sincZerarAlvo(void) {
  int ms = 0;
  return audioext_outro_corte() && audioext_ultimo_automatico(&ms) ? ms : 0;
}
static void sincFmt(int ms, char *v, unsigned tam) {
  audioext_formatar_offset(ms, v, tam, i18n("%c%u.%03u s"), i18n("%c%u min %u.%03u s"));
}
#if defined(NV_TPK) || defined(NV_WEBOS)
// An automatic result while the editor is open (the refine landing after the
// subtitles): it becomes what Cancel goes back to.
static void sincSeguirAuto(void) {
  unsigned g = audioext_auto_geracao();
  if (g == sincAutoVisto) return;
  sincAutoVisto = g;
  if (sincEd && audioext_offset_ms() != sincOrig) {
    printf("[ext-audio] sync editor: an automatic result landed, Cancel now goes back to %d ms (was %d)\n", audioext_offset_ms(), sincOrig);
    fflush(stdout);
    sincOrig = audioext_offset_ms();
  }
}
#else
#endif
static void sincAbrir(void) {
#if defined(NV_TPK) || defined(NV_WEBOS)
  sincEd = 1; sincFoco = 0; sincRep = 0; sincOrig = audioext_offset_ms(); sincAutoVisto = audioext_auto_geracao();
#else
  sincEd = 1; sincFoco = 0; sincRep = 0; sincOrig = audioext_offset_ms();
#endif
  printf("[ext-audio] sync editor: open at %d ms\n", sincOrig); fflush(stdout);
}
#if defined(NV_TPK) || defined(NV_WEBOS)
static void scanRotulo(int i, char *nome, size_t nn, char *val, size_t nv) {
  nome[0] = val[0] = 0;
  if (i <= 0) {
    snprintf(nome, nn, "%s", i18n("Automático"));
    snprintf(val, nv, "%s", i18n("Original language first"));
    return;
  }
#if defined(NV_TPK) || defined(NV_WEBOS)
  { const DoaRendicao *r = &scanF[i - 1];
    const char *c = r->codec;
    snprintf(nome, nn, "%s", r->lingua[0] ? i18n(ling_nome(r->lingua)) : r->nome[0] ? r->nome : i18n("Áudio"));
    snprintf(val, nv, "%s %s", !strcmp(c, "eac3") ? "E-AC3" : !strcmp(c, "ac3") ? "AC3" : !strcmp(c, "aac") ? "AAC" : !strcmp(c, "flac") ? "FLAC" :
             !strcmp(c, "opus") ? "Opus" : !strcmp(c, "dts") ? "DTS" : !strcmp(c, "truehd") ? "TrueHD" : c,
             r->canais == 6 ? "5.1" : r->canais == 8 ? "7.1" : r->canais == 2 ? "2.0" : r->canais == 1 ? "1.0" : ""); }
#endif
}
// The row the show's pick names (0 Auto).
static int scanAtual(void) {
  char l[16], c[24];
  int ch = 0, i;
  if (!audioext_match_faixa(l, sizeof l, c, sizeof c, &ch)) return 0;
#if defined(NV_TPK) || defined(NV_WEBOS)
  for (i = 0; i < scanN; i++) if (!strcmp(scanF[i].lingua, l) && (!c[0] || !strcmp(scanF[i].codec, c)) && (!ch || scanF[i].canais == ch)) return i + 1;
  for (i = 0; i < scanN; i++) if (!strcmp(scanF[i].lingua, l)) return i + 1;
#else
  (void)i;
#endif
  return 0;
}
static void scanAbrir(void) {
#if defined(NV_TPK) || defined(NV_WEBOS)
  scanN = doa_faixas_arquivo(scanF, SCAN_MAX);
#else
  scanN = 0;
#endif
  scanPag = 1; scanFoco = scanAtual(); scanRol = 0;
  printf("[ext-audio] scan again: the picker opens (%d of the file's tracks, now row %d)\n", scanN, scanFoco); fflush(stdout);
}
#ifdef NV_SHOT_HOOKS
// Captures: the Scan again picker over the open sync editor, with these tracks
// as the file's (DoaRendicao[n]).
void faixas_shot_scan(const void *faixas, int n) {
  if (n > SCAN_MAX) n = SCAN_MAX;
  memcpy(scanF, faixas, sizeof *scanF * (size_t)(n > 0 ? n : 0));
  scanN = n > 0 ? n : 0;
  scanPag = 1; scanFoco = scanAtual(); scanRol = 0;
}
#endif
static void scanTecla(SDL_Keycode k) {
  if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE) { scanPag = 0; return; }
  if (k == SDLK_UP) { if (scanFoco > 0) scanFoco--; return; }
  if (k == SDLK_DOWN) { if (scanFoco < scanN) scanFoco++; return; }
  if (k != SDLK_RETURN && k != SDLK_KP_ENTER) return;
  if (scanFoco <= 0) audioext_match_definir("", "", 0);
#if defined(NV_TPK) || defined(NV_WEBOS)
  else audioext_match_definir(scanF[scanFoco - 1].lingua, scanF[scanFoco - 1].codec, scanF[scanFoco - 1].canais);
#endif
  printf("[ext-audio] sync editor: scan again from %d ms, matching against row %d\n", audioext_offset_ms(), scanFoco); fflush(stdout);
  scanPag = 0;
  // A scan in progress gives way to this one (owner 28/11: it could not be stopped).
  if (audioext_dopasuj_ativo()) audioext_dopasuj_parar();
  audioext_dopasuj_pedir();
  player_toast_ex(i18n("Scanning the sync again: subtitles, then about 2 min of audio"), 4000, "aj_audio-lines", PLR_TOM_INFO);
  sincEd = 0; aberta = 0;
}
#else
#endif
static void sincTecla(SDL_Keycode k, int repeat) {
  int tipo[SED_MAXL], arg[SED_MAXL], n = sincLinhas(tipo, arg);
  char v[48];
#if defined(NV_TPK) || defined(NV_WEBOS)
  if (scanPag) { scanTecla(k); return; }
#else
#endif
  if (sincFoco >= n) sincFoco = n - 1;
#if defined(NV_TPK) || defined(NV_WEBOS)
  sincSeguirAuto();
#else
#endif
  if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE) {
    // Cancel: the offset of before comes back.
    if (audioext_offset_ms() != sincOrig) {
      audioext_offset_definir(sincOrig);
      sincFmt(sincOrig, v, sizeof v);
      char t[96]; snprintf(t, sizeof t, i18n("Sync change cancelled: %s"), v); player_toast_ex(t, 2500, "aj_audio-lines", PLR_TOM_INFO);
    }
    printf("[ext-audio] sync editor: cancelled, back to %d ms\n", sincOrig); fflush(stdout);
    sincEd = 0; return;
  }
  if (k == SDLK_UP) { if (sincFoco > 0) sincFoco--; sincRep = 0; return; }
  if (k == SDLK_DOWN) { if (sincFoco < n - 1) sincFoco++; sincRep = 0; return; }
  if (k == SDLK_LEFT || k == SDLK_RIGHT) {
    int d = k == SDLK_RIGHT ? 1 : -1;
    sincRep = repeat ? sincRep + 1 : 0;
    if (tipo[sincFoco] == SED_OFFSET) {
      int passo = SED_PASSOS[sincPasso] * (sincRep >= 10 ? 10 : 1);   // held: ten steps at a time
      audioext_offset_somar(d * passo);
      printf("[ext-audio] sync editor: %+d ms -> %d ms\n", d * passo, audioext_offset_ms()); fflush(stdout);
    } else if (tipo[sincFoco] == SED_PASSO) {
      int p = sincPasso + d, np = (int)(sizeof SED_PASSOS / sizeof *SED_PASSOS);
      if (p >= 0 && p < np) sincPasso = p;
    }
    return;
  }
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
    int t = tipo[sincFoco];
    if (t == SED_KAND || t == SED_DICA) {
      int km[3], kp[3], ms;
      audioext_kandydatos(km, kp, 3);
      ms = t == SED_KAND ? km[arg[sincFoco]] : audioext_dica_ms();
      audioext_offset_definir(ms);
      printf("[ext-audio] sync editor: %s %d -> %d ms\n", t == SED_KAND ? "candidate" : "length hint",
             t == SED_KAND ? arg[sincFoco] + 1 : 0, ms);
      fflush(stdout);
      sincFoco = 0;   // back on the offset: listen, adjust, OK
      return;
    }
    if (t == SED_ZERAR) {
      int ms = sincZerarAlvo();
      audioext_offset_definir(ms);
      if (ms) printf("[ext-audio] sync editor: reset to the last match, %d ms (another cut)\n", ms);
      else printf("[ext-audio] sync editor: reset\n");
      fflush(stdout);
      sincFoco = 0; return;
    }
#if defined(NV_TPK) || defined(NV_WEBOS)
    if (t == SED_SCAN) {
      // Its picker overlay: which audio to match against (Auto or one of the file's tracks).
      // Scanning: OK stops it; the offset playing stays (owner 28/11).
      if (audioext_dopasuj_ativo()) {
        audioext_dopasuj_parar();
        player_toast_ex(i18n("Escaneamento parado: o deslocamento atual fica"), 2500, "aj_audio-lines", PLR_TOM_INFO);
        return;
      }
      scanAbrir();
      return;
    }
#else
#endif
    if (t == SED_AQUI) {
      printf("[ext-audio] sync editor: match here from %d ms\n", audioext_offset_ms()); fflush(stdout);
      if (!audioext_dopasuj_ativo()) {
        audioext_dopasuj_pedir();
        player_toast_ex(i18n("Matching the audio automatically… (about 2 min)"), 4000, "aj_audio-lines", PLR_TOM_INFO);
      }
      sincEd = 0; aberta = 0; return;
    }
    // OK on the offset or the step: confirmed, closed.
    sincFmt(audioext_offset_ms(), v, sizeof v);
    { char tt[96]; snprintf(tt, sizeof tt, i18n("Audio sync saved: %s"), v); player_toast_ex(tt, 2500, "aj_audio-lines", PLR_TOM_FEITO); }
    printf("[ext-audio] sync editor: confirmed %d ms\n", audioext_offset_ms()); fflush(stdout);
    sincEd = 0; return;
  }
}

static int extInicioSecao(void);
static int somFocarPrimeiro(void) {
  if (volFocavel())   { volFoco = 1; return 1; }
  if (velFocavel())   { velFoco = 1; return 1; }
  if (noiteVisivel()) { noiteFoco = 1; return 1; }
  if (atrasoVisivel()) { atrasoFoco = 1; return 1; }
  return 0;
}
static int somFocarUltimo(void) {
  if (atrasoVisivel()) { atrasoFoco = 1; return 1; }
  if (noiteVisivel()) { noiteFoco = 1; return 1; }
  if (velFocavel())   { velFoco = 1; return 1; }
  if (volFocavel())   { volFoco = 1; return 1; }
  return 0;
}

void faixas_evento(const SDL_Event *e) {
  SDL_Event normal;
#ifdef NV_TOUCH_UI
  if (telefoneui_ativo() && toquerol_navegacao(e)) {
    rolagem[0] = (int)(toqueAudioOffset / 92.0f);
    toquerol_limpar(&toqueAudio);
  }
#endif
  SDL_Keycode k;
  if (!aberta) return;
  if ((hubAberto() || hubDeOnde()) && (e->type == SDL_KEYDOWN || e->type == SDL_KEYUP)) {
    // A LG envia Voltar sem simbolo. O mesmo gesto vale na folha e nas listas.
    if (nv_tecla_voltar(e)) { normal = *e; normal.key.keysym.sym = SDLK_ESCAPE; e = &normal; }
    k = e->key.keysym.sym;
    int gesto = k == SDLK_ESCAPE ? 2 : k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE;
    // Algumas TVs repetem KEYDOWN sem marcar repeat. Soltar antes de atuar
    // na camada nova evita que abrir confirme ou que Voltar feche duas folhas.
    if (gesto && e->type == SDL_KEYDOWN) {
      if (e->key.repeat || hubRetida == gesto) return;
      hubRetida = gesto;
    } else if (gesto == hubRetida) hubRetida = 0;
  }
  if (trPagina) { trTecla(e); return; }
  if (hubAberto()) { hubTecla(e); return; }
  // F04: the subtitle LIST is the selector of legendasui.c (simple view and
  // "Mais opções"); the Estilo bar below stays here.
  if (modo && coluna == 1) {
    int r = legendasui_evento(e);
    if (r == LEGUI_FECHAR) { if (!hubVoltar()) aberta = 0; }
    else if (r == LEGUI_ESTILO) coluna = FX_COL_ESTILO;
    else if (r == LEGUI_AUDIO) faixas_abrir_em(0);
    return;
  }
  // Opening a language or its tracks cancels the hold. A repeat from that
  // same press must never act as a fresh OK, even after Back. Keep KEYUP.
  if (!modo && e->type == SDL_KEYDOWN && e->key.repeat &&
      (e->key.keysym.sym == SDLK_RETURN || e->key.keysym.sym == SDLK_KP_ENTER || e->key.keysym.sym == SDLK_SPACE)) return;
  // "From another source": its pages take every key (and the hold of OK).
  if (!modo && exPagAtiva()) { exEvento(e); if (aberta && !exPagAtiva() && hubFoiOutra()) hubVoltar(); return; }
  if (e->type != SDL_KEYDOWN) return;
  k = e->key.keysym.sym;
  // ESTILO: Voltar fecha antes o controle aberto (slider, paleta, fontes).
  if (coluna == FX_COL_ESTILO) { int tratou = estiloTecla(k, e->key.repeat); if (hubReguaFechou() || tratou) return; }
  if (sincEd) { sincTecla(k, e->key.repeat); return; }
#if defined(NV_TPK) || defined(NV_WEBOS)
  if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE) {
    // All languages: back to the recommended rows, on "All languages".
    if (!modo && coluna == 0 && auTodos && !volFoco && !velFoco && !noiteFoco && !atrasoFoco) {
      auTodos = 0; auMontar();
      for (int i = 0; i < auLN; i++) if (auL[i].tipo == FXA_TODOS) foco[0] = i;
      ajustarRolagem();
      return;
    }
    if (!hubVoltar()) aberta = 0;
    return;
  }
#else
  if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE) { if (!hubVoltar()) aberta = 0; return; }
#endif
  // Nas listas da TV que saem da folha Audio, os ajustes de som ficam na folha de cima: aqui so ha linhas.
  if (!modo && coluna == 0 && hubDeOnde() && (k == SDLK_UP || k == SDLK_DOWN)) {
    volFoco = velFoco = noiteFoco = atrasoFoco = legAtalhoFoco = 0;
    if (k == SDLK_UP) { if (foco[0] > 0) foco[0]--; } else if (foco[0] < nLinhas(0) - 1) foco[0]++;
    return;
  }
  // F11-12: ordem P4c Audio = Faixas de audio -> Som -> Mais -> Legendas >.
  { int n = !modo ? nLinhas(0) : 0;
    int extIni = !modo ? extInicioSecao() : -1;
    int nFaixas = (extIni >= 0 && extIni <= n) ? extIni : n;
    int temExt = (extIni >= 0 && extIni < n);
    if (!modo && legAtalhoFoco) {
      if (k == SDLK_UP) {
        legAtalhoFoco = 0;
        if (temExt) { foco[0] = n - 1; ajustarRolagem(); }
        else if (somFocarUltimo()) {}
        else if (nFaixas > 0) { foco[0] = nFaixas - 1; ajustarRolagem(); }
        else legAtalhoFoco = 1;
        return;
      }
      if (k == SDLK_RETURN || k == SDLK_KP_ENTER) { legAtalhoFoco = 0; faixas_abrir_em(1); return; }
      return;
    }
    // F07: the volume row of the audio sheet. The change is live (no OK needed);
    // OK just closes, like Back.
    if (!modo && volFoco) {
      if (!volFocavel()) { volFoco = 0; return; }
      if (k == SDLK_LEFT || k == SDLK_RIGHT) { passoVolume(k == SDLK_RIGHT ? 1 : -1); return; }
      if (k == SDLK_UP) {
        if (nFaixas > 0) { volFoco = 0; foco[0] = nFaixas - 1; ajustarRolagem(); }
        return;
      }
      if (k == SDLK_DOWN) {
        volFoco = 0;
        if (velFocavel()) velFoco = 1;
        else if (noiteVisivel()) noiteFoco = 1;
        else if (atrasoVisivel()) atrasoFoco = 1;
        else if (temExt) { foco[0] = extIni; ajustarRolagem(); }
        else legAtalhoFoco = 1;
        return;
      }
      if (k == SDLK_RETURN || k == SDLK_KP_ENTER) { aberta = 0; return; }
      return;
    }
    // #202: the speed row. The change is live, like the volume; OK closes.
    if (!modo && velFoco) {
      if (!velFocavel()) { velFoco = 0; return; }
      if (k == SDLK_LEFT || k == SDLK_RIGHT) { passoVelocidade(k == SDLK_RIGHT ? 1 : -1); return; }
      if (k == SDLK_UP) {
        velFoco = 0;
        if (volFocavel()) volFoco = 1;
        else if (nFaixas > 0) { foco[0] = nFaixas - 1; ajustarRolagem(); }
        else velFoco = 1;
        return;
      }
      if (k == SDLK_DOWN) {
        velFoco = 0;
        if (noiteVisivel()) noiteFoco = 1;
        else if (atrasoVisivel()) atrasoFoco = 1;
        else if (temExt) { foco[0] = extIni; ajustarRolagem(); }
        else legAtalhoFoco = 1;
        return;
      }
      if (k == SDLK_RETURN || k == SDLK_KP_ENTER) { aberta = 0; return; }
      return;
    }
    if (!modo && noiteFoco) {
      if (!noiteVisivel()) { noiteFoco = 0; return; }
      if (k == SDLK_LEFT || k == SDLK_RIGHT) { passoNoite(k == SDLK_RIGHT ? 1 : -1); return; }
      if (k == SDLK_UP) {
        noiteFoco = 0;
        if (velFocavel()) velFoco = 1;
        else if (volFocavel()) volFoco = 1;
        else if (nFaixas > 0) { foco[0] = nFaixas - 1; ajustarRolagem(); }
        else noiteFoco = 1;
        return;
      }
      if (k == SDLK_DOWN) {
        noiteFoco = 0;
        if (atrasoVisivel()) atrasoFoco = 1;
        else if (temExt) { foco[0] = extIni; ajustarRolagem(); }
        else legAtalhoFoco = 1;
        return;
      }
      if (k == SDLK_RETURN || k == SDLK_KP_ENTER) { aberta = 0; return; }
      return;
    }
    if (!modo && atrasoFoco) {
      if (!atrasoVisivel()) { atrasoFoco = 0; return; }
      if (k == SDLK_LEFT || k == SDLK_RIGHT) { passoAtrasoAudio(k == SDLK_RIGHT ? 1 : -1); return; }
      if (k == SDLK_UP) {
        atrasoFoco = 0;
        if (noiteVisivel()) noiteFoco = 1;
        else if (velFocavel()) velFoco = 1;
        else if (volFocavel()) volFoco = 1;
        else if (nFaixas > 0) { foco[0] = nFaixas - 1; ajustarRolagem(); }
        else atrasoFoco = 1;
        return;
      }
      if (k == SDLK_DOWN) {
        atrasoFoco = 0;
        if (temExt) { foco[0] = extIni; ajustarRolagem(); }
        else legAtalhoFoco = 1;
        return;
      }
      if (k == SDLK_RETURN || k == SDLK_KP_ENTER) { aberta = 0; return; }
      return;
    }
    if (faixas_ch_sincronia()) {
      int sc = (int)e->key.keysym.scancode, d = 0;
      if (sc == NV_SCANCODE_CH_UP || k == SDLK_PAGEUP)
        d = audioext_passo(ajustes_audio_externo_passo(), e->key.repeat);
      else if (sc == NV_SCANCODE_CH_DOWN || k == SDLK_PAGEDOWN)
        d = -audioext_passo(ajustes_audio_externo_passo(), e->key.repeat);
      if (d) { audioext_offset_somar(d); return; }
    }
    // Esquerda/direita andam entre a LISTA e o ESTILO, e so na folha de legenda.
    // Na de audio nao ha para onde ir — antes elas pulavam para a coluna de
    // legenda, que e justamente o que fazia os dois botoes do player parecerem o
    // mesmo botao.
#ifdef NV_TB_QUEIMA
    // Original audio row (tbburn.h): Left/Right change the value shown,
    // OK applies it (aplicar).
    if (!modo && coluna == 0 && tbaVis() && foco[0] >= video_n_audio() && (k == SDLK_LEFT || k == SDLK_RIGHT)) {
      video_tpk_tba_passo(foco[0] - video_n_audio(), k == SDLK_RIGHT ? 1 : -1);
      return;
    }
    if (!modo && coluna == 0 && linhaTba(foco[0]) && (k == SDLK_LEFT || k == SDLK_RIGHT)) {
      video_tpk_tba_passo(0, k == SDLK_RIGHT ? 1 : -1);
      return;
    }
#endif
    if ((k == SDLK_LEFT || k == SDLK_RIGHT) && !modo && coluna == 0 && tipoLinha(foco[0], NULL) == FXA_SINC) {
      static int rep;
      rep = e->key.repeat ? rep + 1 : 0;   // held: 100 ms, 1 s, then 10 s
      int passo = audioext_passo(ajustes_audio_externo_passo(), rep);
      audioext_offset_somar(k == SDLK_RIGHT ? passo : -passo);
      return;
    }
    if (k == SDLK_LEFT || k == SDLK_RIGHT) return;
    if (k == SDLK_UP) {
      if (!modo && coluna == 0) {
        if (temExt && foco[0] == extIni) {
          if (somFocarUltimo()) return;
          if (nFaixas > 0) { foco[0] = nFaixas - 1; ajustarRolagem(); }
          return;
        }
        if (foco[0] > 0) foco[0]--;
        ajustarRolagem();
        return;
      }
      if (foco[coluna] > 0) foco[coluna]--;
      ajustarRolagem();
      return;
    }
    if (k == SDLK_DOWN) {
      if (!modo && coluna == 0) {
        if (nFaixas > 0 && foco[0] == nFaixas - 1) {
          if (somFocarPrimeiro()) return;
          if (temExt) { foco[0] = extIni; ajustarRolagem(); return; }
          legAtalhoFoco = 1;
          return;
        }
        if (foco[0] + 1 < n) { foco[0]++; ajustarRolagem(); return; }
        legAtalhoFoco = 1;
        return;
      }
      if (foco[coluna] < nLinhas(coluna) - 1) foco[coluna]++;
      ajustarRolagem();
      return;
    }
  }
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
    if (!modo && coluna == 0) {
      int row = tipoLinha(foco[0], NULL);
      if (row == FXA_ORIGINAL || row == FXA_ENTRADA) {
        if (e->key.repeat) return;
        ativarExterna(row);
        return;
      }
    }
    // The sync row is live (LEFT/RIGHT); its OK opens the precise editor.
    if (!modo && coluna == 0 && tipoLinha(foco[0], NULL) == FXA_SINC) {
      sincAbrir(); return;
    }
#if defined(NV_TPK) || defined(NV_WEBOS)
    // A language: its page (this file's tracks, then other sources') opens
    // in the same island. "All languages": every language.
    if (!modo && coluna == 0) {
      int g, t = tipoLinha(foco[0], &g);
      if (t == FXA_IDIOMA) { exAbrir(g); return; }
      if (t == FXA_TODOS) { auTodos = 1; auMontar(); foco[0] = 0; rolagem[0] = 0; ajustarRolagem(); return; }
#else
    // "Match automatically": starts it and closes; the result comes as a toast.
    if (!modo && coluna == 0 && tipoLinha(foco[0], NULL) == FXA_DOPASUJ) {
      if (!audioext_dopasuj_ativo()) {
        audioext_dopasuj_pedir();
        player_toast_ex(i18n("Matching the audio automatically… (about 2 min)"), 4000, "aj_audio-lines", PLR_TOM_INFO);
      }
      aberta = 0; return;
#endif
    }
    aplicar(); aberta = 0; return;
  }
}

static const char *motivoNoGo(int e) {
  return e == MKVASS_NOGO_NAO_MKV    ? "nao e MKV"
       : e == MKVASS_NOGO_SEM_RANGE  ? "servidor sem Range"
       : e == MKVASS_NOGO_FAIXA      ? "faixa nao e ASS"
       : e == MKVASS_NOGO_SEM_INDICE ? "sem indice da faixa"
       : e == MKVASS_NOGO_SEM_REL    ? "sem CueRelativePosition"
       : e == MKVASS_NOGO_REDE       ? "rede"
       : e == MKVASS_NOGO_HTTP       ? "servidor recusou"
       : e == MKVASS_NOGO_RESTO      ? "servidor recusou o resto" : "?";
}

// O aviso da queda DEFINITIVA, com o motivo que o mkvass viu. Antes todo
// no-go que nao fosse "sem Range" ou "rede" dizia "arquivo sem indice".
static void avisarQueda(int e, int pgs) {
  char b[160]; int http = 0;
  if (pgs) {
    player_toast_ex(i18n("Legenda em imagem (PGS): não foi possível carregar"), 6000, "aj_triangle-alert", PLR_TOM_FALHA);
    return;
  }
  mkvass_ultima_falha(&http, NULL);
  if (e == MKVASS_NOGO_HTTP && http > 0)
    snprintf(b, sizeof b, i18n("Legenda ASS: a TV vai desenhar (o servidor recusou: HTTP %d)"), http);
  else
    snprintf(b, sizeof b, "%s",
             e == MKVASS_NOGO_SEM_RANGE ? i18n("Legenda ASS: a TV vai desenhar (servidor sem Range)")
             : e == MKVASS_NOGO_HTTP    ? i18n("Legenda ASS: a TV vai desenhar (o servidor recusou)")
             : e == MKVASS_NOGO_NAO_MKV ? i18n("Legenda ASS: a TV vai desenhar (a fonte n\xc3\xa3o \xc3\xa9 MKV)")
             : e == MKVASS_NOGO_FAIXA   ? i18n("Legenda ASS: a TV vai desenhar (faixa n\xc3\xa3o \xc3\xa9 ASS)")
             : i18n("Legenda ASS: a TV vai desenhar (arquivo sem \xc3\xadndice)"));
  player_toast_ex(b, 6000, "aj_captions", PLR_TOM_LIMITE);
}

void faixas_legenda_reaplicar(void) {
  int a = legendaAtiva();
  if (a >= 0) escolherLegenda(a);
}


void faixas_atualizar(float dt, Uint32 agora) {
  protegerIdiomaDoTitulo();
#if defined(NV_TPK) || defined(NV_WEBOS)
  NV_PASSO("faixas_atualizar");
#else
#endif
  // Traducao experimental pela 2a faixa: janelas a frente da posicao, em fio
  // proprio. Sem consentimento nem ingles: custo zero — o driver nem arma.
  // A previa do controle e o seek pendente da TV ainda nao sao um
  // destino. Revalidar o perfil sem antecipar nem colher nessa posicao.
  ialegtrad_quadro(player_buscando() ? NAN : video_pos());
  trBasePendenteQuadro();
#ifdef NV_ATRASO_MEM
  hubSomQuadro();   // antes: a troca de saída desfaz o não confirmado
  atrasoSincronizar(atrasoTitulo);
#endif
  // The series memory's pick of a later episode skips the add-ons switched off
  // in Settings > Addons too (streams.c has no link to the settings).
  { static int filtroPosto;
    if (!filtroPosto) { stream_audioext_filtro_addon(audioext_addon_ligado); filtroPosto = 1; } }
#if defined(NV_TPK) || defined(NV_WEBOS)
  // Steps named for the stall watchdog (owner 18/11, log 13: 1384 ms "in
  // faixas_atualizar" when a donor came up, with no hint which part).
  NV_PASSO("faixas_atualizar: legendasui");
#else
#endif
  if (aberta && modo && coluna == 1) legendasui_atualizar(dt);
#if defined(NV_TPK) || defined(NV_WEBOS)
  NV_PASSO("faixas_atualizar: exPasso");
#else
#endif
  exPasso(agora);
  // Other versions arrive with the add-ons (AIOStreams after 15-20 s): the
  // list follows them while the sheet is open; the focus stays on its row.
  if (aberta && !modo) {
#if defined(NV_TPK) || defined(NV_WEBOS)
    NV_PASSO("faixas_atualizar: extMontar");
#else
#endif
    extMontar(0);
    int n = nLinhas(0);
    if (foco[0] >= n) foco[0] = n > 0 ? n - 1 : 0;
    ajustarRolagem();
  }
  if (aberta && modo && coluna == 1) legendasui_atualizar(dt);
  NV_PASSO("faixas: queimada/velocidade");
#ifdef NV_TB_QUEIMA
  // Burned in stopped (TorBox failed: toast; or Burn in Off): the ASS tracks
  // are back in Main's list, so with Main off the automatic pick runs again
  // (e.g. Signs & Songs drawn by Nuvio).
  { int v = video_tpk_queimar_voltou();
    if (v == 1) player_toast_ex(i18n("Legenda queimada do TorBox indisponível: o Nuvio desenha a legenda"), 6000, "aj_captions", PLR_TOM_LIMITE);
    if (v && legendaAtiva() < 0) { legAuto = 1; legAutoDesde = 0; } }
  /* Re-added file ready mid-episode (owner 19/11/2026): a notice; OK switches
   * (player.c). After the switch, Main leaves the ASS track TorBox now burns. */
  { int v = video_tpk_queimar_aviso();
    if (v == 1) player_toast_ex(i18n("Legenda queimada pronta: aperte OK para trocar"), 20000, "aj_captions", PLR_TOM_FEITO);
    /* The file is being registered in TorBox after a re-add (log 12): Nuvio
     * draws meanwhile and switches (with the notice) when it's ready. */
    if (v == 2) player_toast_ex(i18n("Preparando no TorBox…"), 6000, "aj_captions", PLR_TOM_INFO);
    /* The switched-to burned stream has no picture after 10 s (owner
     * 24/11/2026): OK goes back to the original (player.c -> tardio_ok). The
     * notice goes when the stream starts or playback goes back (4). */
    if (v == 3) player_toast_ex(i18n("Queima lenta: aperte OK para voltar ao original"), 25000, "aj_captions", PLR_TOM_LIMITE);
    if (v == 4) player_toast_apagar_se(i18n("Queima lenta: aperte OK para voltar ao original")); }
  /* The burned picture is on (owner 22/11/2026): Nuvio stops drawing Main
   * whenever it is an embedded ASS track (burned or not); the automatic
   * pick then runs over the non-ASS tracks. */
  if (video_tpk_queimar_tirar_main()) {
    int a = legendaAtiva(), q = video_tpk_queimada();
    if (a >= 0 && a < video_n_legenda() && video_tpk_leg_queimavel(a)) {
      escolherLegenda(-1); legAuto = 1; legAutoDesde = 0;
      printf("[tbburn] burned picture on: Main was embedded ASS track %d (burned: %d) -> off, automatic pick over the other tracks\n", a, q);
    } else printf("[tbburn] burned picture on: Main %d is not an embedded ASS track -> kept\n", a);
    fflush(stdout);
  }
#endif
  // #202: the platform refused the speed (LG/.tpk answer after the request):
  // the row is gone and playback is back at 1x; say it once.
#if defined(NV_TPK) || defined(NV_WEBOS)
  NV_PASSO("faixas_atualizar: speed");
#else
#endif
  if (velPedidaUi != VEL_NORMAL && !video_velocidade_suportada()) {
    velPedidaUi = VEL_NORMAL; velFoco = 0;
    player_toast_ex(i18n("Esta TV não aceitou mudar a velocidade."), 6000, "aj_triangle-alert", PLR_TOM_FALHA);
  }
  // Audio turned passthrough while sped up (another track, a receiver): the
  // pipeline cannot keep the speed, so it goes back to 1x and the row says why.
  if (video_velocidade_bloqueada() && video_velocidade_atual() != VEL_NORMAL) {
    vel_log(video_velocidade_atual(), "indisponivel: audio em passthrough, volta a 1x");
    video_velocidade(VEL_NORMAL); velPedidaUi = VEL_NORMAL; velFoco = 0;
  }
  { static PlrCurvaAnim curva;   // M6: a folha nasce da Ilha
    anim = passoCurvaAnim(&curva, anim, aberta, PLR_CURVA_ABRE_MS, PLR_CURVA_FECHA_MS, dt,
                          anim_politica_reduzida || ajustes_animacoes_reduzidas()); }
  // O veu tem a mola dele: na curva da caixa ele clareava a tela toda no ultimo quadro.
  veuA = anim_politica_reduzida || ajustes_animacoes_reduzidas() ? anim
       : anim_mola(veuA, aberta ? 1.0f : 0.0f, dt, aberta ? NV_MOLA_TELA : NV_MOLA_DESFOCO);
  // ESTILO: a grade vira o controle aberto (mola da tela); o marcador do
  // slider e a amostra em foco perseguem o alvo (segurar a seta desliza).
  if (!aberta) ctl = -1;
  moverChaves(dt);
  ctlAnim = anim_mola(ctlAnim, ctl >= 0 ? 1.0f : 0.0f, dt, NV_MOLA_TELA);
  if (estSlider(ctl)) ctlFrac = anim_mola(ctlFrac, estFrac(ctl), dt, NV_MOLA_FOCO);
  { int i; for (i = 0; i < VIDEO_LEG_NCORES; i++)
      ctlAmostra[i] = anim_mola(ctlAmostra[i], (ctl == EST_COR || ctl == EST_COR_BORDA) && i == ctlSub ? 1.0f : 0.0f, dt, NV_MOLA_FOCO); }
  // Fechando a partir da barra, ela sai como barra: sem isto a folha inteira
  // piscaria no caminho de volta.
  if (aberta || anim < .01f) animTopo = anim_mola(animTopo, faixas_estilo_topo() ? 1.0f : 0.0f, dt, NV_MOLA_TELA);
#if defined(NV_TPK) || defined(NV_WEBOS)
  NV_PASSO("faixas_atualizar: legendaPreDownload");
#else
#endif
  legendaPreDownload();
#if defined(NV_TPK) || defined(NV_WEBOS)
  NV_PASSO("faixas_atualizar: legendaAutomatica");
#else
#endif
  legendaAutomatica(agora);
  if (!legAuto) legenda_pre_descartar("automatica encerrada");
#if defined(NV_TPK) || defined(NV_WEBOS)
  NV_PASSO("faixas_atualizar: pilAtualizar");
#else
#endif
  pilAtualizar(agora);
#if defined(NV_TPK) || defined(NV_WEBOS)
  NV_PASSO("faixas_atualizar: mkvass");
#else
#endif
  // Recuo vencido: a MESMA faixa de novo. O overlay nao foi desligado — o que
  // ja estava colhido continua na tela, e o fio novo retoma do sidecar parcial.
  if (legOverlay >= 0 && legOverlayRetomar && (Sint32)(agora - legOverlayRetomar) >= 0) {
    legOverlayRetomar = 0;
    printf("[legenda] faixa %d: nova tentativa %d do mkvass (%s)\n", legOverlay, legOverlayFalhas,
           legOverlayTV ? "a TV desenha enquanto isso" : "overlay do app mantido");
    fflush(stdout);
    // Com a TV desenhando, o fio novo so religa o overlay com fala NOVA: o
    // sidecar parcial nao volta por cima da legenda da TV.
    if (legOverlayTV) mkvass_retomar_segurando(); else mkvass_retomar();
  }
  // PROGRESSO: chegou fala nova desde a ultima falha (ou a faixa fechou).
  // Zera a contagem, e se a TV estava desenhando por enquanto, a faixa VOLTA
  // ao overlay: nativa desligada, o app desenha o que acabou de entregar.
  if (legOverlay >= 0 && !legOverlayRetomar && !mkvass_nogo() &&
      (legOverlayFalhas || legOverlayTV)) {
    int col = 0, e = mkvass_estado();
    mkvass_estatisticas(NULL, NULL, &col, NULL);
    if ((e == MKVASS_COMPLETO || (e == MKVASS_COLHENDO && col > legOverlayColhidos)) &&
        legenda_ligada_em(legenda_geracao())) {
      // "VOLTA ao app" e toast so quando o app tinha DEIXADO de desenhar
      // (falha(s) antes). Faixa de TEXTO no primeiro cue e o handoff normal —
      // "a TV segura ate os cues chegarem" — e nao tem "voltou" nenhum.
      int voltou = legOverlayFalhas > 0;
      if (voltou)
        printf("[legenda] faixa %d: o mkvass voltou a entregar (%d blocos, depois de %d falha(s))%s\n",
               legOverlay, col, legOverlayFalhas,
               legOverlayTV ? ": a faixa VOLTA ao app (nativa desligada)" : "");
      else
        printf("[legenda] faixa %d: %d blocos de texto chegaram: o app assume (nativa desligada)\n",
               legOverlay, col);
      fflush(stdout);
      const VideoFaixa *of = video_legenda(legOverlay);
      int pgsOv = codecImagem(of ? of->codec : NULL);
      if (legOverlayTV) {
        video_escolher_legenda(-1);
        if (voltou && !pgsOv)
          player_toast_ex(i18n("Legenda ASS: o app voltou a desenhar"), 4000, "aj_captions", PLR_TOM_FEITO);
      }
      legOverlayTV = 0; legOverlayFalhas = 0; legOverlayColhidos = col;
    }
  }
  // O mkvass declarou no-go. Passageiro: agenda outra tentativa — sempre — e
  // a faixa fica com o app nas primeiras; depois a TV desenha por enquanto.
  // Definitivo: devolve a faixa ao pipeline da TV de vez, e a folha diz por
  // que. Polling por quadro e o que ha: o no-go nasce num fio de rede e este
  // modulo nao tem callback — e uma comparacao de inteiro.
  if (legOverlay >= 0 && !legOverlayRetomar && mkvass_nogo()) {
    int i = legOverlay, e = mkvass_estado(), http = 0, curl = 0, col = 0;
    const VideoFaixa *of = video_legenda(i);
    int pgsOv = codecImagem(of ? of->codec : NULL);
    long recuo = mkvass_recuo_ms(e, legOverlayFalhas, legOverlayRecusas);
    mkvass_ultima_falha(&http, &curl);
    mkvass_estatisticas(NULL, NULL, &col, NULL);
    if (recuo > 0) {
      legOverlayFalhas++;
      if (e == MKVASS_NOGO_SEM_RANGE) legOverlayRecusas++;
      legOverlayRetomar = (agora + (Uint32)recuo) | 1u;
      if (col > legOverlayColhidos) legOverlayColhidos = col;
      printf("[legenda] mkvass falha PASSAGEIRA %d (%s, HTTP %d, curl %d) na faixa %d: tentativa %d em %ld ms, %s\n",
             e, motivoNoGo(e), http, curl, i, legOverlayFalhas, recuo,
             pgsOv ? "PGS em nova tentativa" : legOverlayTV ? "a TV segue desenhando por enquanto" : "overlay do app mantido");
      // Recuo LONGO, e dito com todas as letras: o registro do relato mostrava
      // tentativas a 2 s e 5 s batendo na mesma recusa.
      if (e == MKVASS_NOGO_RESTO)
        printf("[mkvass] servidor recusou o resto: esperando %ld s\n", recuo / 1000);
      fflush(stdout);
      // Sem nada colhido nao ha o que manter no overlay; depois de
      // MKVASS_TENTATIVAS_OVERLAY tentativas sem fala nova, a pessoa ja
      // ficou tempo demais sem legenda. Nos dois casos a TV desenha POR
      // ENQUANTO, e a tentativa seguinte que entregar traz a faixa de volta.
      if (pgsOv) {
        if (legOverlayFalhas == MKVASS_TENTATIVAS_OVERLAY + 1)
          player_toast_ex(i18n("Legenda PGS: falha de rede; o app tenta de novo"), 5000, "aj_wifi-off", PLR_TOM_LIMITE);
      } else if (!legOverlayTV && (col == 0 || legOverlayFalhas > MKVASS_TENTATIVAS_OVERLAY)) {
        legOverlayTV = 1;
        printf("[legenda] faixa %d: a TV desenha POR ENQUANTO (%d colhidos), o app segue tentando\n", i, col);
        fflush(stdout);
        player_toast_ex(i18n("Falha de rede: a TV desenha a legenda por enquanto"), 6000, "aj_wifi-off", PLR_TOM_LIMITE);
        legenda_desligar();
        video_escolher_legenda(i);
      }
    } else {
      int estavaNaTV = legOverlayTV;
      legOverlay = -1; legOverlayNoGo = i; legOverlayNoGoEstado = e; legOverlayTV = 0;
      printf("[legenda] mkvass no-go %d (%s, HTTP %d, curl %d) na faixa %d: a legenda VOLTA para a TV "
             "(nativa religada)\n", e, motivoNoGo(e), http, curl, i);
      fflush(stdout);
      // Aviso na tela: antes a queda era muda e a pessoa so via a legenda
      // piscar e cortar, sem saber que o app tinha desistido.
      avisarQueda(e, pgsOv);
      // O overlay tinha o que colheu antes de desistir: sai, senao a TV e o
      // app desenhariam a mesma fala.
      legenda_desligar();
      if (!estavaNaTV && !pgsOv && of && of->numero >= 0) video_escolher_legenda(i);
    }
  }
  // A sonda voltou para uma faixa escolhida antes dela: agora da para decidir.
#if defined(NV_TPK) || defined(NV_WEBOS)
  NV_PASSO("faixas_atualizar: sonda");
#else
#endif
  if (legOverlayEsperando >= 0) {
    int i = legOverlayEsperando;
    const VideoFaixa *f = video_legenda(i);
    video_sondar_mkv_agora();          // se o sourceInfo chegou depois da escolha
    // Reabrindo (mkvfix pelo servidor local): espera a URL nova em vez de
    // desistir da escolha.
    if (video_mkv_sondado() != 0 && video_url_atual()[0]) {
      int ord = video_legenda_ordinal_mkv(i);
      int reab = 0;
#ifdef NV_TPK
      reab = video_tpk_reabrindo();
#endif
      /* A reopen in progress (the local fix hides the ASS tracks from the TV,
       * a CDN renewal): the list is empty or about to change. Wait for the
       * track, once said in the log. The wait ends the frame the track is
       * there; it gives up LEG_ESPERA_REAB_MS after the reopen finished
       * (log 11: the reopen alone took 4.2-4.8 s). */
      if (!f || (reab && !(vaiOverlay(f) && ord >= 0))) {
        if (!legOverlayEsperaReab) {
          printf("[legenda] sonda voltou during a reopen: waiting for the track list (faixa %d)\n", i);
          fflush(stdout);
        }
        if (!legOverlayEsperaReab || reab) legOverlayEsperaReab = agora | 1u;
        if (agora - legOverlayEsperaReab < LEG_ESPERA_REAB_MS) return;
      }
      legOverlayEsperando = -1; legOverlayEsperaReab = 0;
      /* Decided by the app's own pick: any newer pick has already cleared
       * legOverlayEsperando. The TV's selection is not asked: after a reopen
       * with the ASS tracks hidden it is -1 by design (log 11, session 2). */
      if (f && vaiOverlay(f) && ord >= 0 && video_url_atual()[0]) {
        printf("[legenda] sonda voltou: faixa %d (%s), o app assume\n", i, f->codec);
        overlayAssumir(i, ord);
      } else {
        printf("[legenda] sonda voltou: faixa %d (%s, codec=%s) fica na TV: %s\n", i,
               f ? f->rotulo : "?", f && f->codec[0] ? f->codec : "?", motivoTV(i));
        fflush(stdout);
        // Nao e ASS/PGS (nem vai ao overlay): agora sim a TV recebe a faixa,
        // que ficou desligada enquanto a sonda nao voltava.
        if (f && !(vaiOverlay(f) && video_legenda_ordinal_mkv(i) >= 0) && !ehAss(f)) video_escolher_legenda(i);
        // Sem par no arquivo e uma falha do casamento, nao da TV: avisa, para
        // a pessoa poder mandar o log em vez de achar que a legenda e assim.
        if (f && !f->codec[0] && !ehAss(f) && video_mkv_sondado() == 1)
          player_toast_ex(i18n("Legenda: n\xc3\xa3o deu para casar as faixas com o arquivo; a TV desenha"), 6000, "aj_captions", PLR_TOM_LIMITE);
      }
    }
  }
}

// Traz a linha focada para dentro da janela visivel, mexendo o MINIMO: so
// quando o foco chega a uma das bordas. Rolar sempre para centralizar faria a
// lista inteira andar a cada tecla, que num D-pad e desorientador.
static void ajustarRolagem(void) {
  if (visiveis < 1) return;
  rolagem[coluna] = plrRolaTopo(rolagem[coluna], foco[coluna], nLinhas(coluna), visiveis);
}

// O FOCO DAS FOLHAS: um valor por linha, que acende e apaga no lugar. A chave
// separa as listas; a linha e o indice do dado.
enum { FV_LISTA = 0, FV_SOM = 1000, FV_ESTILO = 1100, FV_AMOSTRA = 1200, FV_FONTE = 1300,
       FV_SCAN = 1600, FV_SINC = 1700, FV_EXT = 1800, FV_EXT_FAIXA = 4000, FV_CHAVE = 5000 };
static const char fvFolha;
static float fv(int chave, int sel) { return foco_vivo(&fvFolha, chave, sel); }
// Linha branca + tinta no desenho: `c` de 0 a 255, com o azul um ponto abaixo.
static void txtTom(TxtLinha l, float x, float y, float c, float a) {
  txt_desenhar_tom(l, x, y, c / 255.0f, c / 255.0f, (c < 254.0f ? c - 2.0f : 253.0f) / 255.0f, a);
}
static TxtLinha branca(TxtEstilo e, const char *t) { return txt_linha(e, t, 255, 255, 255, 255); }
static TxtLinha brancaCorta(TxtEstilo e, const char *t, float w) { return txt_linha_corta(e, t, 255, 255, 255, 255, w); }

// --- O DESENHO: A ILHA DO RELOGIO CRESCIDA (Glass UI, mockup de 03/10) ---------
//
// A folha cobria a tela com um veu de .80-.88 e duas colunas lado a lado, com
// contorno em cada linha e anel de acento no foco. Agora a pilula do canto
// CRESCE ate a lista (plrilha.h): a linha da pilula (hora · termina as) fica
// como cabecalho, embaixo o kicker com o titulo, "Audio"/"Legendas", as linhas
// (o rosto do idioma, nome, a linha de baixo do rotulo) e o rodape com a
// posicao e as dicas. A faixa em uso leva o check no acento (estado); o foco e
// a superficie um degrau mais clara. Com o foco no Estilo a MESMA ilha se
// alarga no topo (quatro colunas) e a previa fica no video, onde a legenda toca.
#define IL_W        720.0f
#define IL_PAD_X     18.0f
#define IL_PAD_Y     22.0f
#define IL_TIT_H     42.0f
#define IL_LN_H      88.0f
#define IL_LN_VAO     4.0f
#define IL_PE_H      47.0f
#define IL_SEC_H     30.0f
#define AU_FAIXA_H   78.0f
#define AU_SOM_H     55.0f
// Linhas da lista a vista: 6, ou menos se a ilha nao couber na altura da tela
// virtual (escala.h; em 150% sao 4). A conta: o miolo fixo da ilha (183), a
// pilula da hora por cima (~60) e as margens de cima e de baixo.
static int ilVisN(int extra) {
  int n = (int)((NV_TELA_H - 48.0f - 40.0f - 60.0f - 183.0f + 4.0f) / (88.0f + 4.0f)) - extra;
  return n > 6 ? 6 : n < 2 ? 2 : n;
}
#define IL_VIS        ilVisN(0)
// The audio sheet spends one row each on volume (F07), speed (#202) and
// night mode when shown, plus section headers.
#define VOL_VAO 12.0f
static int somCompacto(void) { return NV_TELA_H < 800.0f; }
static float alturaControleSom(void) { return somCompacto() ? 68.0f : IL_LN_H; }
static float alturaSom(void) {
  int controles = 1 + !!velVisivel() + !!noiteVisivel();
  return controles * (alturaControleSom() + IL_LN_VAO) + atrasoVisivel() * (IL_LN_H + IL_LN_VAO)
         + VOL_VAO - IL_LN_VAO;
}
static int linhasAudioVisiveis(void) {
  // Reserve the clock, footer and section headers even when focus crosses
  // from local tracks to external sources. At 150% keep one whole track.
  float fixo = 2 * MODAL21_FOLHA_TOPO + 64 + 2 * IL_PAD_Y + IL_TIT_H + 28 + IL_PE_H;
  float secoes = somCompacto() ? 0 : (extMenu() ? 3 : 2) * IL_SEC_H;
  int n = (int)((NV_TELA_H - fixo - alturaSom() - secoes + IL_LN_VAO) / (IL_LN_H + IL_LN_VAO));
  return n < 1 ? 1 : n > 6 ? 6 : n;
}
#define IL_VIS_COL(c) ((c) == 0 ? linhasAudioVisiveis() : IL_VIS)
// O canvas Mobile normaliza a borda curta em 1080: 144 unidades sao
// 48 dp num telefone de 360 dp, antes da escala escolhida para a interface.
static float estiloToqueMin(void) {
#ifdef NV_TOUCH_UI
  if (telefoneui_ativo()) {
    float s = gfx_escala_ui();
    return s > 0 ? 144.0f / s : 0;
  }
#endif
  return 0;
}
static float estiloCelulaH(void) {
  float min = estiloToqueMin();
  return min > 70.0f ? min : 70.0f;
}
static float estiloPadX(void) { return telefoneui_ativo() ? 12.0f : 32.0f; }
#define IL_EST_CEL_H estiloCelulaH()
#define IL_EST_TOPO  56.0f

// "Ingles  ·  Atmos 7.1" -> "Ingles" e "Atmos 7.1": o nome na linha forte, o
// resto do rotulo (canal, Atmos) embaixo, como no mockup.
static void partirRotulo(const char *r, char *nome, size_t tn, char *sub, size_t ts) {
  const char *p = strstr(r, "\xc2\xb7");
  size_t n = p ? (size_t)(p - r) : strlen(r);
  while (n && r[n - 1] == ' ') n--;
  if (n >= tn) n = tn - 1;
  memcpy(nome, r, n); nome[n] = 0;
  sub[0] = 0;
  if (p) { p += 2; while (*p == ' ') p++; snprintf(sub, ts, "%s", p); }
  plrui_limpar_sep(nome); plrui_limpar_sep(sub);
}

// O "rosto" do idioma: o codigo em caixa alta num quadrado de 52.
static void rostoIdioma(GfxRect r, const char *idioma, const char *icone, float f, float a) {
  if (ajustes_vidro()) gfx_cor(r, 16.0f / r.h, 1, 1, 1, anim_mistura(0.07f, 0.12f, f) * a);
  else gfx_cor(r, 16.0f / r.h, anim_mistura(0.125f, 0.22f, f), anim_mistura(0.129f, 0.227f, f),
               anim_mistura(0.153f, 0.259f, f), a);
  if (icone) {
    gfx_icone((GfxRect){ r.x + 15.0f, r.y + 15.0f, 22.0f, 22.0f }, icone, 1, 1, 1, anim_mistura(0.7f, 1.0f, f) * a);
  } else if (idioma && idioma[0]) {
    const char *c = ling_selo(idioma);
    float k = anim_mistura(178.0f, 255.0f, f) / 255.0f;
    TxtLinha l = branca(strlen(c) > 3 ? TXT_ILHA_APOIO : TXT_G16B, c);
    txt_desenhar_tom(l, r.x + (r.w - (float)l.w) * 0.5f, r.y + (r.h - (float)l.h) * 0.5f, k, k, k, a);
  }
}

static void ponteiroFaixa(int i, int b);
static void ponteiroExtAcao(int i, int b) {
  if (!aberta || modo || i < 0 || i >= nLinhas(0)) return;
  ponteiroFaixa(i, b);
  { int row = tipoLinha(i, NULL);
    if (row == FXA_ORIGINAL || row == FXA_ENTRADA) ativarExterna(row); }
}
static int linhaSincIdx(void) {
  int n = nLinhas(0);
  for (int i = 0; i < n; i++) if (tipoLinha(i, NULL) == FXA_SINC) return i;
  return -1;
}
static void ponteiroExtSyncFocar(int a, int b) { (void)a; if (linhaSincIdx() >= 0) ponteiroFaixa(linhaSincIdx(), b); }
static void ponteiroExtSyncPasso(int d, int b) {
  (void)b;
  if (!aberta || modo || linhaSincIdx() < 0) return;
  coluna = 0; volFoco = velFoco = noiteFoco = atrasoFoco = 0; foco[0] = linhaSincIdx();
  audioext_offset_somar(d * audioext_passo(ajustes_audio_externo_passo(), 0));
}
static void alvoDisco(GfxRect d, PonteiroFn focar, PonteiroFn ativar, int passo);
static void extJuntar(char *dst, size_t tam, const char *parte) {
  if (!parte || !parte[0]) return;
  if (dst[0]) strncat(dst, " \xc2\xb7 ", tam - strlen(dst) - 1);
  strncat(dst, parte, tam - strlen(dst) - 1);
}
// The name an add-on gives a source, on one line: line breaks, invisible spaces
// and private-use icons become one space, never a gap at the start of a line.
static void extNomeLinha(const char *s, char *dst, size_t tam) {
  size_t k = 0;
  if (!dst || !tam) return;
  while (s && *s) {
    const unsigned char *p = (const unsigned char *)s;
    size_t n = p[0] < 0x80 ? 1 : p[0] < 0xe0 ? 2 : p[0] < 0xf0 ? 3 : 4, i;
    for (i = 1; i < n; i++) if ((p[i] & 0xc0) != 0x80) { n = i; break; }
    int vazio = p[0] <= 0x20 || (n == 2 && p[0] == 0xc2 && p[1] <= 0xa0) ||        // controls, U+00A0
                (n == 3 && p[0] == 0xe2 && p[1] == 0x80 && (p[2] <= 0x8f || p[2] == 0xaf)) ||  // U+2000-200F, U+202F
                (n == 3 && p[0] == 0xef && p[1] == 0xb8 && p[2] >= 0x80 && p[2] <= 0x8f) ||    // variation selectors
                (n == 3 && (p[0] == 0xee || (p[0] == 0xef && p[1] <= 0xa3)));      // private use
    if (vazio) { if (k && dst[k - 1] != ' ' && k + 1 < tam) dst[k++] = ' '; }
    else { if (k + n >= tam) break; memcpy(dst + k, s, n); k += n; }
    s += n;
  }
  while (k && dst[k - 1] == ' ') k--;
  dst[k] = 0;
}
// What a version brings, for its row and for "Now: …": "DD+ 5.1 → AC-3 ·
// WEB-DL 1080p · 4.2 GB · Cached". Another cut comes first (it is what may
// be cut off otherwise). *dim = not cached (the row is dimmed).
static void extDetalhes(int indice, const char *idioma, char *sub, size_t tam, int *dim) {
  const Stream *st = extFonteIdx(indice);
  const AudioExtEntrada *en = extEntIdx(indice);
  char codec[48], t[24];
  sub[0] = 0;
  if (dim) *dim = 0;
  if (!en) return;
  // Another cut, with its difference once measured ("Another cut (−50 min)").
  { int seg = 0;
    if (extCorte(st, &seg) > 0) {
      char c[64];
      if (seg) snprintf(c, sizeof c, "%s (%s%d min)", i18n("Another cut"), seg < 0 ? "\xe2\x88\x92" : "+",
                        (abs(seg) + 30) / 60);
      else snprintf(c, sizeof c, "%s", i18n("Another cut"));
      extJuntar(sub, tam, c);
    } }
  audioext_codec_texto(en->codec, en->canais, codec, sizeof codec);
#ifdef NV_TPK
  // DTS, TrueHD and the others reach the TV as AC-3 5.1 or AAC stereo.
  if (audioext_converte(en->codec)) {
#elif defined(NV_ANDROID)
  if (0) {   // the Android player opens every codec as it is
#else
  // DTS, TrueHD and the others reach the TV as AC-3 5.1 or AAC stereo; DTS
  // as it is when conversion is off and the TV decodes DTS.
  if (audioext_converte(en->codec) &&
      !(en->codec == AEXT_DTS && ajustes_dts_desligado() && video_tv_dts())) {
#endif
    size_t u = strlen(codec);
    snprintf(codec + u, sizeof codec - u, "%s%s", u ? " " : "", ajustes_dts_ac3() ? "\xe2\x86\x92 AC-3" : "\xe2\x86\x92 AAC");
  }
  extJuntar(sub, tam, codec);
  if (indice < extEntN) extJuntar(sub, tam, extVersao[indice]);
  audioext_tamanho_texto(en->bytes, t, sizeof t);
  plrui_decimal(t);
  extJuntar(sub, tam, t);
  if (extGrandeIdx(indice) && ajustes_audio_externo_avisar_grande()) extJuntar(sub, tam, i18n("Large file"));
  if (en->cache > 0) extJuntar(sub, tam, i18n("Cached"));
  if (en->cache < 0) { extJuntar(sub, tam, i18n("Not cached")); if (dim) *dim = 1; }
  // It also has this file's language: that one is compared, a sure match.
  { const char *ip = audioext_idioma_principal();
    if (st && ip[0] && !(idioma && idioma[0] && ling_casa(idioma, ip)) && stream_audio_tem(st, ip)) {
      char m[48];
      snprintf(m, sizeof m, i18n("+ %s for sync"), ling_selo(ip));
      extJuntar(sub, tam, m);
    } }
}
// The version now playing, by its link (the list may have grown since).
static int extIndiceTocando(void) {
  const char *u = audioext_url();
  int n = stream_n();
  if (!u || !u[0]) return -1;
  for (int i = 0; i < n && i < extEntN; i++) { const Stream *st = stream_item(i); if (st && !strcmp(st->url, u)) return i; }
  return -1;
}
static const char *extNomeIdioma(const char *idioma) {
  return idioma && idioma[0] ? i18n(ling_nome(idioma)) : i18n("Desconhecido");
}

// F11-11 / F11-12: placa de foco com anel branco 2 px ($text-primary) nas folhas P4b/P4c.
static void focoLinhaFolha(GfxRect lr, float raioPx, float a) {
  if (a <= 0.002f) return;
  if (ajustes_player_foco) { gfx_foco_pintar(lr, raioPx / (lr.h > 1.0f ? lr.h : 1.0f), 1.0f, a); return; }   // sem contorno na TV
  if (telefoneui_ativo()) plrui_linha_foco_aro(lr, raioPx, a);
  else gfx_cor(lr, raioPx / lr.h, GFX_TOK_RGB(NV_C_GLASS_FG_38), GFX_TOK_A(NV_C_GLASS_FG_38) * a);
  gfx_anel(lr, raioPx / (lr.h > 1.0f ? lr.h : 1.0f), (float)NV_BORDER_FLOW00_FIELD,
           GFX_TOK_RGB(NV_C_TEXT_PRIMARY), a);
}

// Shared by sound and subtitle controls. State is owned by the player.
static void chaveFaixas(float x, float cy, float f, float a) {
  float tinta = 1.0f - .90f * f;
  gfx_cor((GfxRect){x, cy - 15.5f, 56, 31}, .5f, 1, 1, 1, (.30f + .70f * f) * a);
  gfx_cor((GfxRect){x + 4 + 25 * f, cy - 11.5f, 23, 23}, .5f, tinta, tinta, tinta, a);
}

static void iconeLinha(GfxRect lr, const char *icone, const char *grande, float f, float a);
static float valorLinha(const char *val, const char *larga, int acento, GfxRect lr, int sel, float f, float a, float aRep,
                        int pont, PonteiroFn focar, PonteiroFn passo);

// A row of the audio of another source: Audio sync, Match automatically,
// this file's own audio, or "From another source" (the count and a chevron;
// while one plays, "Now: Español · DD+ 5.1 · WEB-DL 1080p · 4.2 GB").
static void linhaExterna(int i, float x, float y, float w, int sel, float f, float a) {
  int k, tipo = tipoLinha(i, &k), ativo = 0, c = sel ? 255 : telefoneui_ativo() ? 219 : 243, cs = 122, entrada = 0;
  char nome[112] = "", sub[224] = "", val[24] = "";
  const char *icone = NULL, *idioma = NULL;
  int compact = !telefoneui_ativo();
  float lh = compact ? AU_FAIXA_H : IL_LN_H;
  float da = a, dir = x + w - (compact ? 16.0f : 22.0f);
  GfxRect lr = { x, y, w, lh };
  int pont = a > 0.99f && ponteiro_ativo() && !modo;
  if (tipo == FXA_ORIGINAL || tipo == FXA_ENTRADA) {
    int fonte = tipo == FXA_ENTRADA && audioOutraVersao();
    float cy = y + lh * .5f, tx = x + (compact ? 56.0f : 70.0f), ctrlW = fonte ? 36.0f : 68.0f;
    float tw = dir - ctrlW - tx;
    const char *detalhe = i18n("Usa a faixa de áudio de outra fonte junto com o vídeo atual.");
    if (tw < 80.0f) tw = 80.0f;
    if (fonte) {
      int t = extIndiceTocando();
      char d[192] = "";
      snprintf(sub, sizeof sub, "%s", extNomeIdioma(audioext_idioma()));
      if (t >= 0) extDetalhes(t, audioext_idioma(), d, sizeof d, NULL);
      if (!d[0]) extNomeLinha(audioext_nome(), d, sizeof d);
      extJuntar(sub, sizeof sub, d);
      detalhe = sub;
    } else if (audioext_carregando()) detalhe = i18n("Carregando…");
    TxtLinha titulo = txt_linha_corta(compact ? (sel ? TXT_VOD_22B : TXT_VOD_22M) : TXT_ILHA_FORTE, i18n(fonte ? "Fonte" : "Áudio de outra versão"), c, c, c, 255, tw);
    float hSub = txt_bloco(compact ? TXT_VOD_16M : TXT_ILHA_GENERO, detalhe, c, c, c, tx, 0, tw, 21, 0, 2);
    float ty = fmaxf(y + 6.0f, y + (lh - ((float)titulo.h + 3.0f + hSub)) * 0.5f);
    focoLinhaFolha(lr, 16.0f, a * f);
    gfx_icone((GfxRect){x + (compact ? 16 : 22), cy - 12, 24, 24}, fonte ? "pl_layers" : "pl_replace", 1, 1, 1, (compact ? anim_mistura(0.66f, 1.0f, f) : 1.0f) * a);
    txt_desenhar_alpha(titulo, tx, ty, a);
    txt_bloco(compact ? TXT_VOD_16M : TXT_ILHA_GENERO, detalhe, c, c, c, tx, ty + (float)titulo.h + 3.0f, tw, 21,
              compact ? anim_mistura(0.66f, 1.0f, f) * a : a, 2);
    if (fonte) gfx_icone((GfxRect){dir - 24, cy - 12, 24, 24}, "pl_chevron-right", 1, 1, 1, (compact ? anim_mistura(0.66f, 1.0f, f) : 1.0f) * a);
    else chaveFaixas(dir - 56, cy, chaveAudio, a);
    if (pont) ponteiro_alvo(dir - (fonte ? 40.0f : 64.0f), y, fonte ? 52.0f : 76.0f, lh,
                            ponteiroFaixa, ponteiroExtAcao, i, 0);
    return;
  }
  if (tipo == FXA_SINC) {
    int o = audioext_offset_ms();
    snprintf(nome, sizeof nome, "%s", i18n("Audio sync"));
    snprintf(sub, sizeof sub, "%s", i18n(o > 0 ? "Audio later" : o < 0 ? "Audio earlier" : "In sync with the file"));
    audioext_formatar_offset(o, val, sizeof val, i18n("%c%u.%03u s"), i18n("%c%u min %u.%03u s"));
    icone = "pl_audio-lines";
#if defined(NV_TPK) || defined(NV_WEBOS)
  } else if (tipo == FXA_IDIOMA && k >= 0 && k < auGN) {
    // A language: its name, what is playing in it or how much it has.
    const AuGrupo *g = &auG[k];
    const VideoFaixa *fa = video_audio(video_audio_atual());
    entrada = 1;
    idioma = g->cod[0] ? g->cod : "?";
    snprintf(nome, sizeof nome, "%s", extNomeIdioma(g->cod));
    if (fa && auMesmo(fa->idioma, g->cod)) {
      char n2[64], s2[96];
      partirRotulo(fa->rotulo, n2, sizeof n2, s2, sizeof s2);
      snprintf(sub, sizeof sub, i18n("Now: %s"), n2[0] ? n2 : fa->rotulo);
      ativo = 1;
    } else {
      char q[64];
      if (g->nF) { snprintf(q, sizeof q, i18n("%d in this file"), g->nF); extJuntar(sub, sizeof sub, q); }
      if (g->nV) { snprintf(q, sizeof q, i18n("%d versions"), g->nV); extJuntar(sub, sizeof sub, q); }
    }
    snprintf(val, sizeof val, "%d", g->nF + g->nV);
  } else {
    // "All languages" (the subtitles' "All subtitles").
    entrada = 1;
    icone = "aj_layers";
    snprintf(nome, sizeof nome, "%s", i18n("All languages"));
    snprintf(sub, sizeof sub, i18n("%d languages, with the other sources' versions"), auGN);
#else
  } else if (tipo == FXA_DOPASUJ) {
    int ativa = audioext_dopasuj_ativo();
    snprintf(nome, sizeof nome, "%s", i18n(ativa ? "Matching automatically…" : "Match automatically"));
    snprintf(sub, sizeof sub, "%s", i18n("Compares both audios, in the same language when it can (about 2 min)"));
    icone = "aj_zap";
    if (ativa) da = a * 0.6f;
#endif
  }
  if (entrada) {
    float yc = y + lh * 0.5f;
    focoLinhaFolha(lr, 16.0f, a * f);
#if defined(NV_TPK) || defined(NV_WEBOS)
    if (compact) gfx_icone((GfxRect){ x + 16, yc - 12, 24, 24 }, icone ? icone : "pl_audio-lines",
                           GFX_TOK_RGB(NV_C_TEXT_PRIMARY), anim_mistura(0.72f, 1.0f, f) * a);
    else rostoIdioma((GfxRect){ x + 22.0f, y + (lh - 52.0f) * 0.5f, 52.0f, 52.0f }, idioma, icone, f, a);
#else
    rostoIdioma((GfxRect){ x + 22.0f, y + (lh - 52.0f) * 0.5f, 52.0f, 52.0f }, NULL, icone, f, a);
#endif
    gfx_icone((GfxRect){ dir - 24.0f, yc - 12.0f, 24.0f, 24.0f }, "pl_chevron-right", 1, 1, 1, anim_mistura(0.55f, 1.0f, f) * a);
    dir -= 24.0f + 10.0f;
#if defined(NV_TPK) || defined(NV_WEBOS)
    if (ativo) {
      float ar, ag, ab;
      ajustes_acento(&ar, &ag, &ab);
      gfx_icone((GfxRect){ dir - 26.0f, yc - 13.0f, 26.0f, 26.0f }, "pl_check", ar, ag, ab, a);
      dir -= 26.0f + 10.0f;
    }
#else
#endif
    if (val[0]) {
      TxtLinha lv = txt_linha(TXT_G18R, val, 243, 242, 239, 115);
      txt_desenhar_alpha(lv, dir - (float)lv.w, yc - (float)lv.h * 0.5f, a);
      dir -= (float)lv.w + 14.0f;
    }
    { float tx = compact ? x + 56.0f : x + 22.0f + 52.0f + 18.0f, tw = dir - tx;
      TxtLinha ln = txt_linha_corta(TXT_ILHA_FORTE, nome, c, c, c - 2, 255, tw);
      TxtLinha ls = txt_linha_corta(TXT_ILHA_GENERO, sub, cs, cs, cs - 2, 255, tw);
      float th = (float)ln.h + 5.0f + (float)ls.h, ty = y + (lh - th) * 0.5f;
      txt_desenhar_alpha(ln, tx, ty, a);
      txt_desenhar_alpha(ls, tx, ty + (float)ln.h + 5.0f, a); }
    return;
  }
  focoLinhaFolha(lr, 16.0f, a * f);
  if (compact) {
    // The same anatomy as the rows around it: 24 px icon, name and detail at
    // x + 56, and the value with the sound rows' < > discs.
    GfxRect lv = lr;
    float tx = x + 56.0f, tw, k = anim_mistura(243.0f, 255.0f, f) / 255.0f, hSub, ty;
    int cd = (int)anim_mistura(243.0f, 255.0f, f);
    iconeLinha(lr, icone, icone, f, da);
#if defined(NV_TPK) || defined(NV_WEBOS)
    if (tipo == FXA_SINC) {   // OK opens the sync editor
      gfx_icone((GfxRect){ dir - 24.0f, y + lh * 0.5f - 12.0f, 24.0f, 24.0f }, "pl_chevron-right", 1, 1, 1, anim_mistura(0.66f, 1.0f, f) * a);
      dir -= 24.0f + 10.0f; lv.w -= 24.0f + 10.0f;
    }
#endif
    if (val[0]) dir = valorLinha(val, "+0000 ms", audioext_offset_ms() != 0, lv, sel, f, a, a, pont && tipo == FXA_SINC,
                                 ponteiroExtSyncFocar, ponteiroExtSyncPasso);
    tw = dir - tx;
    { TxtLinha l0 = brancaCorta(TXT_VOD_22M, nome, tw), l1 = f > 0.002f ? brancaCorta(TXT_VOD_22B, nome, tw) : l0;
      hSub = txt_bloco(TXT_VOD_16M, sub, cd, cd, cd, tx, 0, tw, 21, 0, 2);
      ty = y + (lh - ((float)l0.h + 3.0f + hSub)) * 0.5f;
      plrTextoMorfa(l0, l1, f, tx, ty + (float)l0.h * 0.5f, k, k, k - 2.0f / 255.0f, da);
      txt_bloco(TXT_VOD_16M, sub, cd, cd, cd, tx, ty + (float)l0.h + 3.0f, tw, 21, anim_mistura(0.66f, 1.0f, f) * da, 2); }
    return;
  }
  rostoIdioma((GfxRect){ x + 22.0f, y + (lh - 52.0f) * 0.5f, 52.0f, 52.0f }, idioma, icone, f, da);
#if defined(NV_TPK) || defined(NV_WEBOS)
  if (tipo == FXA_SINC) {
    // OK opens the sync editor (owner 18/11: rows that open a page say so,
    // like the language rows).
    gfx_icone((GfxRect){ dir - 24.0f, y + lh * 0.5f - 12.0f, 24.0f, 24.0f }, "pl_chevron-right", 1, 1, 1, anim_mistura(0.55f, 1.0f, f) * a);
    dir -= 24.0f + 10.0f;
  }
#else
#endif
  if (val[0]) {
    float yc = y + lh * 0.5f, ar, ag, ab;
    TxtLinha lv;
#if defined(NV_TPK) || defined(NV_WEBOS)
    if (tipo == FXA_SINC && audioext_offset_ms()) {
#else
    if (audioext_offset_ms()) {
#endif
      ajustes_acento(&ar, &ag, &ab);
      lv = txt_linha(TXT_ILHA_FORTE, val, (int)(ar * 255.0f), (int)(ag * 255.0f), (int)(ab * 255.0f), 255);
    } else lv = txt_linha(TXT_ILHA_FORTE, val, c, c, c - 2, 255);
    if (sel) {
      GfxRect d = { dir - 34.0f, yc - 17.0f, 34.0f, 34.0f };
      gfx_cor(d, 0.5f, 1, 1, 1, 0.10f * a);
      gfx_icone((GfxRect){ d.x + 7.0f, d.y + 7.0f, 20.0f, 20.0f }, "pl_chevron-right", 1, 1, 1, a);
      if (pont && tipo == FXA_SINC) alvoDisco(d, ponteiroExtSyncFocar, ponteiroExtSyncPasso, 1);
      dir -= 34.0f + 10.0f;
    }
    { float slot = (float)txt_largura(TXT_ILHA_FORTE, "+0000 ms");
      if (slot < (float)lv.w) slot = (float)lv.w;
      txt_desenhar_alpha(lv, dir - slot + (slot - (float)lv.w) * 0.5f, yc - (float)lv.h * 0.5f, a);
      dir -= slot + 10.0f; }
    if (sel) {
      GfxRect d = { dir - 34.0f, yc - 17.0f, 34.0f, 34.0f };
      gfx_cor(d, 0.5f, 1, 1, 1, 0.10f * a);
      gfx_icone((GfxRect){ d.x + 7.0f, d.y + 7.0f, 20.0f, 20.0f }, "pl_chevron-left", 1, 1, 1, a);
      if (pont && tipo == FXA_SINC) alvoDisco(d, ponteiroExtSyncFocar, ponteiroExtSyncPasso, -1);
      dir -= 34.0f;
    }
    dir -= 18.0f;
  } else if (ativo) dir -= 46.0f;
  { float tx = x + 22.0f + 52.0f + 18.0f, tw = dir - tx;
    TxtLinha ln = txt_linha_corta(TXT_ILHA_FORTE, nome, c, c, c - 2, 255, tw);
    TxtLinha ls = txt_linha_corta(TXT_ILHA_GENERO, sub, cs, cs, cs - 2, 255, tw);
    float th = (float)ln.h + 5.0f + (float)ls.h, ty = y + (lh - th) * 0.5f;
    txt_desenhar_alpha(ln, tx, ty, da);
    txt_desenhar_alpha(ls, tx, ty + (float)ln.h + 5.0f, da); }
  if (ativo) {
    float ar, ag, ab;
    ajustes_acento(&ar, &ag, &ab);
    gfx_icone((GfxRect){ x + w - 22.0f - 28.0f, y + (lh - 28.0f) * 0.5f, 28.0f, 28.0f },
              "pl_check", ar, ag, ab, a);
  }
}

// F11-12 + P3-6: quando 2+ faixas de audio tem o mesmo rotulo base ("Ingles"),
// desambigua visualmente como "Ingles · Faixa 1", "Ingles · Faixa 2", truncando
// com seguranca em fronteira de codepoint UTF-8.
static void desambiguarAudioNome(int idx, char *nome, size_t tam) {
  int n = video_n_audio(), total = 0, ord = 0;
  char base[112], outro[112], dummy[96];
  if (!nome || !nome[0] || tam == 0 || idx < 0 || idx >= n) return;
  snprintf(base, sizeof base, "%s", nome);
  for (int j = 0; j < n; j++) {
    const VideoFaixa *fj = video_audio(j);
    partirRotulo(fj ? fj->rotulo : "", outro, sizeof outro, dummy, sizeof dummy);
    if (!strcasecmp(outro, base)) {
      total++;
      if (j == idx) ord = total;
    }
  }
  if (total > 1 && ord > 0) {
    char tmp[160];
    size_t len;
    snprintf(tmp, sizeof tmp, "%s \xc2\xb7 %s %d", base, i18n("Faixa"), ord);
    len = strlen(tmp);
    if (len >= tam) {
      len = tam - 1;
      while (len > 0 && ((unsigned char)tmp[len] & 0xC0) == 0x80) len--;
    }
    memcpy(nome, tmp, len);
    nome[len] = 0;
  }
}


// Uma linha da lista de audio em (x, y), largura w.
static void linhaLista(int i, float x, float y, float w, float a) {
  int sel = coluna == 0 && i == foco[0] && !(volFoco || velFoco || noiteFoco || atrasoFoco || legAtalhoFoco);
  const char *icone = NULL, *idioma = NULL;
#if defined(NV_TPK) || defined(NV_WEBOS)
  char nome[64], sub[96];
#else
  char nome[112], sub[96];
#endif
  int ativo;
  int compact = !telefoneui_ativo();
  float lh = compact ? AU_FAIXA_H : IL_LN_H, f = fv(FV_LISTA + i, sel);
  GfxRect lr = { x, y, w, lh };
  nome[0] = sub[0] = 0;
  if ((tbaVis() && i >= video_n_audio()) || linhaTba(i)) {
#ifdef NV_TB_QUEIMA
    video_tpk_tba_rotulo(i - video_n_audio(), nome, sizeof nome, sub, sizeof sub);
#endif
    icone = "pl_audio-lines";
  } else if (tipoLinha(i, NULL) != FXA_FAIXA) { linhaExterna(i, x, y, w, sel, f, a); return; }
  else {
    const VideoFaixa *f = video_audio(i);
    partirRotulo(f ? f->rotulo : "", nome, sizeof nome, sub, sizeof sub);
    desambiguarAudioNome(i, nome, sizeof nome);
    idioma = f ? f->idioma : NULL;
    if (!idioma || !idioma[0]) icone = "pl_audio-lines";
  }
  focoLinhaFolha(lr, 16.0f, a * f);
  if (compact) {
    gfx_icone((GfxRect){ x + 16.0f, y + (lh - 24.0f) * 0.5f, 24.0f, 24.0f },
              "pl_audio-lines", GFX_TOK_RGB(NV_C_TEXT_PRIMARY), anim_mistura(0.72f, 1.0f, f) * a);
  } else {
    rostoIdioma((GfxRect){ x + 22.0f, y + (lh - 52.0f) * 0.5f, 52.0f, 52.0f }, idioma, icone, f, a);
  }
  ativo = i < video_n_audio() && i == video_audio_atual();
  { float tx = compact ? (x + 56.0f) : (x + 22.0f + 52.0f + 18.0f);
    float tw = w - (tx - x) - 22.0f - (ativo ? 40.0f : 0.0f);
    float c = anim_mistura(compact ? 243.0f : 225.0f, 255.0f, f), cs = compact ? anim_mistura(168.0f, 255.0f, f) : 135.0f;
    TxtLinha l0 = brancaCorta(compact ? TXT_VOD_22M : TXT_ILHA_FORTE, nome, tw);
    TxtLinha l1 = compact && f > 0.002f ? brancaCorta(TXT_VOD_22B, nome, tw) : l0;
    TxtLinha ls = brancaCorta(compact ? TXT_VOD_16M : TXT_ILHA_GENERO, sub, tw);
    float th = (float)l0.h + (sub[0] ? 4.0f + (float)ls.h : 0.0f), ty = y + (lh - th) * 0.5f;
    plrTextoMorfa(l0, l1, f, tx, ty + (float)l0.h * 0.5f, c / 255.0f, c / 255.0f, (c - 2.0f) / 255.0f, a);
    if (sub[0]) txtTom(ls, tx, ty + (float)l0.h + 4.0f, cs, a); }
  if (ativo) {
    float ar, ag, ab;
    ajustes_acento(&ar, &ag, &ab);
    // Icone e nao o caractere (#186): so a Inter tem o glifo.
    float tam = compact ? 22.0f : 24.0f;
    gfx_icone((GfxRect){ x + w - (compact ? 16.0f : 22.0f) - tam, y + (lh - tam) * 0.5f, tam, tam },
              "pl_check", ar, ag, ab, a);
  }
}

static int visiveisLista(int col) { int n = nLinhas(col); return n < IL_VIS_COL(col) ? n : IL_VIS_COL(col); }

// PONTEIRO (#99) NAS LINHAS DE VOLUME, VELOCIDADE E MODO NOITE. Passar por cima poe o foco
// como as setas (volFoco/velFoco/noiteFoco, zerando os outros). O OK delas FECHA a folha,
// e clicar no controle para fechar seria surpresa: o clique na LINHA so foca
// (ativar proprio = o mesmo focar) e os discos < >, que aparecem com a linha
// em foco, sao os botoes — ESQUERDA/DIREITA, o mesmo passo da seta.
static void ponteiroVol(int a, int b) {
  (void)a; (void)b;
  if (!aberta || modo || !volFocavel() || (volFoco && coluna == 0)) return;
  coluna = 0; volFoco = 1; velFoco = 0; noiteFoco = 0; atrasoFoco = 0; legAtalhoFoco = 0;
}
static void ponteiroVel(int a, int b) {
  (void)a; (void)b;
  if (!aberta || modo || !velFocavel() || (velFoco && coluna == 0)) return;
  coluna = 0; velFoco = 1; volFoco = 0; noiteFoco = 0; atrasoFoco = 0; legAtalhoFoco = 0;
}
static void ponteiroNoite(int a, int b) {
  (void)a; (void)b;
  if (!aberta || modo || !noiteVisivel() || (noiteFoco && coluna == 0)) return;
  coluna = 0; noiteFoco = 1; volFoco = 0; velFoco = 0; atrasoFoco = 0; legAtalhoFoco = 0;
}
static void ponteiroAtrasoAudio(int a, int b) {
  (void)a; (void)b;
  if (!aberta || modo || !atrasoVisivel() || (atrasoFoco && coluna == 0)) return;
  coluna = 0; atrasoFoco = 1; volFoco = 0; velFoco = 0; noiteFoco = 0; legAtalhoFoco = 0;
}
static void ponteiroLegAtalho(int a, int b) {
  (void)a; (void)b;
  if (!aberta || modo) return;
  coluna = 0; volFoco = velFoco = noiteFoco = atrasoFoco = 0; legAtalhoFoco = 1;
}
static void ponteiroLegAtalhoAbrir(int a, int b) {
  (void)a; (void)b;
  if (!aberta || modo) return;
  legAtalhoFoco = 0;
  faixas_abrir_em(1);
}
static void ponteiroVolPasso(int d, int b) {
  if (!aberta || modo || !volFocavel()) return;
  ponteiroVol(d, b); passoVolume(d);
}
static void ponteiroVelPasso(int d, int b) {
  if (!aberta || modo || !velFocavel()) return;
  ponteiroVel(d, b); passoVelocidade(d);
}
static void ponteiroNoitePasso(int d, int b) {
  if (!aberta || modo || !noiteVisivel()) return;
  ponteiroNoite(d, b); passoNoite(d);
}
static void ponteiroAtrasoAudioPasso(int d, int b) {
  if (!aberta || modo || !atrasoVisivel()) return;
  ponteiroAtrasoAudio(d, b); passoAtrasoAudio(d);
}
// Disco < > clicavel, com folga em volta (ele tem 34 px).
static void alvoDisco(GfxRect d, PonteiroFn focar, PonteiroFn ativar, int passo) {
  ponteiro_alvo(d.x - 6.0f, d.y - 6.0f, d.w + 12.0f, d.h + 12.0f, focar, ativar, passo, 0);
}

// F07: the island's red (the live dot of ilha.c), the app's alert color.
#define VOL_VERMELHO 1.0f, 0.353f, 0.322f
#define VOL_BARRA_W 112.0f

// As pecas das linhas de som. `f` e o foco da linha (0..1).
static void iconeLinha(GfxRect lr, const char *icone, const char *grande, float f, float a) {
  float yc = lr.y + lr.h * 0.5f;
  if (!telefoneui_ativo())
    gfx_icone((GfxRect){ lr.x + 16.0f, yc - 12.0f, 24.0f, 24.0f }, icone,
              GFX_TOK_RGB(NV_C_TEXT_PRIMARY), anim_mistura(0.72f, 1.0f, f) * a);
  else rostoIdioma((GfxRect){ lr.x + 22.0f, lr.y + (lr.h - 52.0f) * 0.5f, 52.0f, 52.0f }, NULL, grande, f, a);
}
static void discoLinha(GfxRect d, int dir, float a) {
  if (a <= 0.002f) return;
  gfx_cor(d, 0.5f, 1, 1, 1, 0.10f * a);
  gfx_icone((GfxRect){ d.x + 7.0f, d.y + 7.0f, 20.0f, 20.0f }, dir ? "pl_chevron-right" : "pl_chevron-left", 1, 1, 1, a);
}
// O nome engrossa no lugar; o corte usa a largura da pose de chegada.
static void nomeLinha(const char *nome, const char *sub, GfxRect lr, float tw, float f, float a, float subR, float subG,
                      float subB, float subA) {
  int compact = !telefoneui_ativo();
  float tx = lr.x + (compact ? 56.0f : 22.0f + 52.0f + 18.0f), yc = lr.y + lr.h * 0.5f;
  if (compact) {
    float c = anim_mistura(243.0f, 255.0f, f) / 255.0f;
    TxtLinha l0 = brancaCorta(TXT_VOD_22M, nome, tw), l1 = f > 0.002f ? brancaCorta(TXT_VOD_22B, nome, tw) : l0;
    plrTextoMorfa(l0, l1, f, tx, yc, c, c, c - 2.0f / 255.0f, a);
  } else {
    TxtLinha ln = brancaCorta(TXT_ILHA_FORTE, nome, tw), ls = brancaCorta(TXT_ILHA_GENERO, sub, tw);
    float th = (float)ln.h + 5.0f + (float)ls.h, ty = lr.y + (lr.h - th) * 0.5f;
    txtTom(ln, tx, ty, anim_mistura(225.0f, 255.0f, f), a);
    txt_desenhar_tom(ls, tx, ty + (float)ln.h + 5.0f, subR / 255.0f, subG / 255.0f, subB / 255.0f, subA);
  }
}
// O valor da linha: em repouso encostado na borda; com o foco, no meio do vao
// entre os discos < >, que acendem com ele. Devolve onde o nome tem de parar.
static float valorLinha(const char *val, const char *larga, int acento, GfxRect lr, int sel, float f, float a, float aRep,
                        int pont, PonteiroFn focar, PonteiroFn passo) {
  int compact = !telefoneui_ativo();
  float dir = lr.x + lr.w - (compact ? 16.0f : 22.0f), yc = lr.y + lr.h * 0.5f, slot, x0, x1;
  float base = compact ? 168.0f : 219.0f, c[3];
  TxtLinha l1 = branca(TXT_ILHA_FORTE, val), l0 = compact && !acento ? branca(TXT_VOD_21R, val) : l1;
  if (acento) ajustes_acento(&c[0], &c[1], &c[2]);
  else { c[0] = c[1] = anim_mistura(base, 255.0f, f) / 255.0f; c[2] = c[0] - 2.0f / 255.0f; }
  slot = (float)txt_largura(TXT_ILHA_FORTE, larga);
  if ((float)l1.w > slot) slot = (float)l1.w;
  x0 = dir - (float)l0.w; x1 = dir - 44.0f - slot + (slot - (float)l1.w) * 0.5f;
  { GfxRect dd = { dir - 34.0f, yc - 17.0f, 34.0f, 34.0f }, de = { dir - 44.0f - slot - 10.0f - 34.0f, yc - 17.0f, 34.0f, 34.0f };
    discoLinha(dd, 1, a * f); discoLinha(de, 0, a * f);
    if (sel && pont) { alvoDisco(dd, focar, passo, 1); alvoDisco(de, focar, passo, -1); }
    plrTextoMorfa(l0, l1, f, anim_mistura(x0, x1, f), yc, c[0], c[1], c[2],
                  anim_mistura(aRep, a, f));
    return sel ? de.x - 18.0f : x0 - 10.0f - 18.0f; }
}

// The volume row: the same anatomy as a track row (face, name, line below)
// and, on the right, the 0-200% bar with the 100% tick and the value. Above
// 100 the value and the part of the bar past the tick turn red.
static void linhaVolume(float x, float y, float w, float a) {
  int disp = volFocavel(), pt = cacheboost_ganho_estado() == CB_GANHO_PASSTHROUGH;
  int sel = disp && volFoco && !modo, v = cacheboost_volume(), acima = v > CB_VOL_NORMAL;
  int compact = !telefoneui_ativo();
  float lh = compact ? AU_SOM_H : IL_LN_H, f = fv(FV_SOM + 1, sel);
  float da = disp ? a : a * 0.48f, dir = x + w - (compact ? 16.0f : 22.0f), yc = y + lh * 0.5f, dirAlvo;
  GfxRect lr = { x, y, w, lh };
  int pont = a > 0.99f && ponteiro_ativo();   // so com a ilha assentada
  const char *sub = !disp ? i18n("Indisponível nesta TV")
                  : pt    ? i18n("Passthrough: o receptor controla o volume")
                  : acima ? i18n("Reforço ativo, só neste vídeo") : i18n("Só neste vídeo");
  focoLinhaFolha(lr, 16.0f, a * f);
  if (pont && disp && !modo) ponteiro_alvo(x, y, w, lh, ponteiroVol, ponteiroVol, 0, 0);
  iconeLinha(lr, "aj_volume-2", "pl_audio-lines", f, da);
  dirAlvo = dir;
  if (!disp && compact) {
    TxtLinha ls = txt_linha(TXT_VOD_21R, sub, GFX_TOK_BYTES(NV_C_GLASS_FG), 243);
    txt_desenhar_alpha(ls, dir - (float)ls.w, yc - (float)ls.h * 0.5f, da);
    dirAlvo = dir - (float)ls.w - 16.0f;
  } else if (disp) {
    char val[16];
    float bx, fr = (float)v / (float)CB_VOL_MAX, meio;
    // The value has a fixed slot ("200%") so the bar does not walk while it changes.
    float slot = (float)txt_largura(TXT_ILHA_FORTE, "200%");
    TxtLinha lv;
    snprintf(val, sizeof val, "%d%%", v);
    lv = branca(TXT_ILHA_FORTE, val);
    // Os discos < > abrem lugar para si: valor e barra recuam com o mesmo foco.
    { GfxRect dd = { dir - 34.0f, yc - 17.0f, 34.0f, 34.0f }, de = { dir - 44.0f - slot - 16.0f - 34.0f, yc - 17.0f, 34.0f, 34.0f };
      float vx = dir - 44.0f * f;
      discoLinha(dd, 1, a * f); discoLinha(de, 0, a * f);
      if (sel && pont) { alvoDisco(dd, ponteiroVol, ponteiroVolPasso, 1); alvoDisco(de, ponteiroVol, ponteiroVolPasso, -1); }
      if (acima) txt_desenhar_tom(lv, vx - (float)lv.w, yc - (float)lv.h * 0.5f, 1.0f, 90.0f / 255.0f, 82.0f / 255.0f, a);
      else txtTom(lv, vx - (float)lv.w, yc - (float)lv.h * 0.5f, anim_mistura(219.0f, 255.0f, f), a); }
    dirAlvo = dir - slot - 16.0f - (sel ? 44.0f + 48.0f : 0.0f);
    dir -= slot + 16.0f + (44.0f + 48.0f) * f;
    // Passthrough: no bar (there is no boost to show); the reason gets the room.
    if (!pt) {
      bx = dir - VOL_BARRA_W;
      meio = bx + VOL_BARRA_W * 0.5f;
      gfx_cor((GfxRect){ bx, yc - 3.0f, VOL_BARRA_W, 6.0f }, 0.5f, 1, 1, 1, 0.16f * a);
      if (fr > 0.0f) {
        float fim = bx + VOL_BARRA_W * (fr > 1.0f ? 1.0f : fr);
        gfx_cor((GfxRect){ bx, yc - 3.0f, (fim < meio ? fim : meio) - bx, 6.0f }, 0.5f, 1, 1, 1, 0.85f * a);
        if (fim > meio) gfx_cor((GfxRect){ meio, yc - 3.0f, fim - meio, 6.0f }, 0.5f, VOL_VERMELHO, a);
      }
      // Tick at 100%: the boundary between the normal volume and the boost.
      gfx_cor((GfxRect){ meio - 1.0f, yc - 9.0f, 2.0f, 18.0f }, 0.0f, 1, 1, 1, 0.45f * a);
      dirAlvo -= VOL_BARRA_W + 18.0f;
    }
  }
  nomeLinha(i18n("Volume"), sub, lr, dirAlvo - (x + (compact ? 56.0f : 92.0f)), f, da, 122, 122, 120, da);
}

// #202: the speed row, the volume row's anatomy (face, name, line below) with
// the value between the < > discs when focused. Away from 1x the value takes
// the accent, as the island's pill does.
static void linhaVelocidade(float x, float y, float w, float a) {
  int bloq = video_velocidade_bloqueada();
  int sel = velFoco && !modo && !bloq, v = video_velocidade_atual();
  float lh = !telefoneui_ativo() ? AU_SOM_H : IL_LN_H, f = fv(FV_SOM + 2, sel);
  float da = bloq ? a * 0.5f : a, fim, tx = x + (!telefoneui_ativo() ? 56.0f : 92.0f);
  GfxRect lr = { x, y, w, lh };
  int pont = a > 0.99f && ponteiro_ativo() && !bloq && !modo;   // so com a ilha assentada
  char val[16], larga[16];
  focoLinhaFolha(lr, 16.0f, a * f);
  if (pont) ponteiro_alvo(x, y, w, lh, ponteiroVel, ponteiroVel, 0, 0);
  iconeLinha(lr, "aj_gauge", "aj_gauge", f, da);
  vel_rotulo(val, sizeof val, v);
  plrui_decimal(val);
  // Fixed slot ("1,75x") so the discs do not walk while the value changes.
  vel_rotulo(larga, sizeof larga, 175); plrui_decimal(larga);
  fim = valorLinha(val, larga, v != VEL_NORMAL, lr, sel, f, da, da, pont, ponteiroVel, ponteiroVelPasso);
  nomeLinha(i18n("Velocidade"), bloq ? "Indisponível com áudio pelo receptor" : v == VEL_NORMAL ? "Normal" : "Só neste vídeo",
            lr, fim - tx, f, da, 122, 122, 120, da);
}

static void linhaNoite(float x, float y, float w, float a) {
  int proc = modonoite_capacidade() == MN_CAP_PROCESSA;
  int pt = proc && cacheboost_ganho_estado() == CB_GANHO_PASSTHROUGH;
  int nivel = ajustes_modo_noite();
  int sel = noiteFoco && !modo;
  float lh = !telefoneui_ativo() ? AU_SOM_H : IL_LN_H, f = fv(FV_SOM + 3, sel);
  float fim, tx = x + (!telefoneui_ativo() ? 56.0f : 92.0f);
  GfxRect lr = { x, y, w, lh };
  int pont = a > 0.99f && ponteiro_ativo() && !modo;
  const char *vrot, *sub;
  if (!proc && nivel > 1) nivel = 1;
  vrot = proc ? (nivel == 0 ? "Desligado" : nivel == 1 ? "Leve" : "Forte")
              : (nivel > 0 ? "Ligado" : "Desligado");
  sub = pt ? i18n("Indisponível com áudio pelo receptor")
           : proc ? i18n("Diálogo mais claro e explosões mais baixas.")
                  : i18n("Prefere faixa estéreo (diálogo mais nítido)");
  focoLinhaFolha(lr, 16.0f, a * f);
  if (pont) ponteiro_alvo(x, y, w, lh, ponteiroNoite, ponteiroNoite, 0, 0);
  iconeLinha(lr, "aj_moon", "aj_moon", f, a);
  fim = valorLinha(i18n(vrot), i18n("Desligado"), nivel > 0, lr, sel, f, a, a, pont, ponteiroNoite, ponteiroNoitePasso);
  nomeLinha(i18n("Modo noite"), sub, lr, fim - tx, f, a, pt && nivel > 0 ? 245 : 122, pt && nivel > 0 ? 185 : 122,
            pt && nivel > 0 ? 75 : 120, pt && nivel == 0 ? a * 0.65f : a);
}

static void linhaAtrasoAudio(float x, float y, float w, float a) {
  int ms = atrasoMs();
  int sel = atrasoFoco && !modo;
  float lh = !telefoneui_ativo() ? AU_SOM_H : IL_LN_H, f = fv(FV_SOM + 4, sel);
  float fim, tx = x + (!telefoneui_ativo() ? 56.0f : 92.0f);
  GfxRect lr = { x, y, w, lh };
  int pont = a > 0.99f && ponteiro_ativo() && !modo;
  char val[24];
  const char *sub = ms > 0 ? i18n("Áudio depois")
                  : ms < 0 ? i18n("Áudio antes")
                           : i18n("Em sincronia");
  if (ms > 0) snprintf(val, sizeof val, "+%d ms", ms);
  else snprintf(val, sizeof val, "%d ms", ms);
  focoLinhaFolha(lr, 16.0f, a * f);
  if (pont) ponteiro_alvo(x, y, w, lh, ponteiroAtrasoAudio, ponteiroAtrasoAudio, 0, 0);
  iconeLinha(lr, "aj_timer", "aj_timer", f, a);
  fim = valorLinha(val, "+5000 ms", ms != 0, lr, sel, f, a, a, pont, ponteiroAtrasoAudio, ponteiroAtrasoAudioPasso);
  nomeLinha(i18n("Atraso do áudio"), sub, lr, fim - tx, f, a, 122, 122, 120, a);
}

// F11-12 (C4l4Jb.png): atalho "Legendas >" na base da secao Mais na folha de Audio.
static void linhaLegendasAtalho(float x, float y, float w, float a) {
  int sel = legAtalhoFoco && !modo;
  int compact = !telefoneui_ativo();
  float lh = compact ? AU_SOM_H : IL_LN_H;
  float dir = x + w - (compact ? 16.0f : 22.0f), yc = y + lh * 0.5f, f = fv(FV_SOM + 5, sel);
  GfxRect lr = { x, y, w, lh };
  int pont = a > 0.99f && ponteiro_ativo() && !modo;
  const char *val = NULL;
  int la = legendaAtiva();
  if (la >= 0) {
    int emb = video_n_legenda();
    const char *cod = NULL;
    if (la < emb) { const VideoFaixa *f = video_legenda(la); cod = f ? f->idioma : NULL; }
    else { const Legenda *l = addons_legenda(la - emb); cod = l ? l->idioma : NULL; }
    if (cod && cod[0] && ling_tem_nome(cod)) val = i18n(ling_nome(cod));
  }
  focoLinhaFolha(lr, 16.0f, a * f);
  if (pont) ponteiro_alvo(x, y, w, lh, ponteiroLegAtalho, ponteiroLegAtalhoAbrir, 0, 0);
  iconeLinha(lr, "pl_captions", "pl_captions", f, a);
  gfx_icone((GfxRect){ dir - 22.0f, yc - 11.0f, 22.0f, 22.0f }, "pl_chevron-right",
            GFX_TOK_RGB(NV_C_TEXT_PRIMARY), anim_mistura(0.55f, 1.0f, f) * a);
  dir -= 22.0f + 10.0f;
  if (val && val[0]) {
    TxtLinha lv = txt_linha_corta(compact ? TXT_VOD_21R : TXT_ILHA_GENERO, val, GFX_TOK_BYTES(NV_C_GLASS_FG), 243, 180.0f);
    txt_desenhar_alpha(lv, dir - (float)lv.w, yc - (float)lv.h * 0.5f, anim_mistura(0.68f, 0.92f, f) * a);
    dir -= (float)lv.w + 14.0f;
  }
  if (compact) nomeLinha(i18n("Legendas"), "", lr, dir - (x + 56.0f), f, a, 0, 0, 0, 0);
  else {
    TxtLinha ln = brancaCorta(TXT_ILHA_FORTE, i18n("Legendas"), dir - (x + 92.0f));
    txtTom(ln, x + 92.0f, yc - (float)ln.h * 0.5f, anim_mistura(225.0f, 255.0f, f), a);
  }
}

static void secaoLista(float x, float y, float w, float h, const char *titulo, float a) {
  int tv = !telefoneui_ativo();
  TxtLinha t = txt_linha_corta(tv ? TXT_VOD_16M : TXT_ILHA_APOIO, titulo, 243, 242, 239, tv ? 255 : 130, w - 32.0f);
  txt_desenhar_alpha(t, x + (tv ? 16.0f : 10.0f), y + (h - (float)t.h) * 0.5f + (tv ? 3.0f : -2.0f),
                     a * (tv ? GFX_TOK_A(NV_C_GLASS_FG_66) : 1.0f));
}

static int extInicioSecao(void) {
#if defined(NV_TPK) || defined(NV_WEBOS)
  if (!extMenu()) return -1;
  auMontar();
  for (int i = 0; i < auLN; i++)
    if (auL[i].tipo != FXA_IDIOMA && auL[i].tipo != FXA_FAIXA) return i;
  return -1;
#else
  return nExtras() ? video_n_audio() : -1;
#endif
}

// P4c: a medicao, a janela de faixas e os alvos do ponteiro usam a mesma grade.
typedef struct {
  int nFaixas, visF, iniExt, fimExt;
  float pad, topo, secao, intervalo, faixa, som, altura;
} GradeAudio;

static GradeAudio gradeAudio(void) {
  GradeAudio g;
  int n = nLinhas(0), extIni = extInicioSecao(), tv = !telefoneui_ativo();
  int nSom = 1 + !!velVisivel() + !!noiteVisivel() + !!atrasoVisivel();
  int visExt;
  float base, passo;
  g.nFaixas = extIni >= 0 && extIni <= n ? extIni : n;
  visExt = n - g.nFaixas;
  g.visF = g.nFaixas < 4 ? g.nFaixas : 4;
  g.pad = tv ? 32.0f : IL_PAD_X;
  g.topo = 12.0f;
  g.secao = tv ? 37.0f + IL_LN_VAO : IL_SEC_H;
  g.intervalo = tv ? IL_LN_VAO : 10.0f;
  g.faixa = tv ? AU_FAIXA_H : IL_LN_H;
  g.som = tv ? AU_SOM_H : IL_LN_H;
  passo = g.faixa + IL_LN_VAO;
  base = g.topo + g.secao * 3 + (tv ? 32.0f : 18.0f) +
         (nSom + 1) * g.som + (nSom - 1) * IL_LN_VAO + g.intervalo * 2 +
         (g.visF ? -IL_LN_VAO : 44.0f);
  if (tv) {
    float limite = NV_TELA_H - 2.0f * 31.0f - 64.0f;
    // Reserve pelo menos uma linha em cada lista mesmo com a interface ampliada.
    if (base + (!!g.visF + !!visExt) * passo > limite) {
      g.secao -= 10.0f;
      base -= 3 * 10.0f;
    }
    while (g.visF > 1 && base + (g.visF + visExt) * passo > limite) g.visF--;
    while (visExt > 1 && base + (g.visF + visExt) * passo > limite) visExt--;
  }
  g.iniExt = g.nFaixas;
  if (foco[0] >= g.iniExt + visExt && foco[0] < n) g.iniExt = foco[0] - visExt + 1;
  g.fimExt = g.iniExt + visExt;
  g.altura = base + (g.visF + visExt) * passo;
  return g;
}

static void syncAudioRolagem(int nFaixas, int visF) {
  visiveis = visF > 0 ? visF : 1;
  if (foco[0] < nFaixas && visF > 0) rolagem[0] = plrRolaTopo(rolagem[0], foco[0], nFaixas, visF);
  // Com o foco nas linhas de baixo a rolagem geral pode ter passado do fim das faixas.
  if (rolagem[0] > nFaixas - visF) rolagem[0] = nFaixas - visF;
  if (rolagem[0] < 0) rolagem[0] = 0;
}

static float alturaLista(int col) {
  if (col == 0) return gradeAudio().altura;
  { int n = nLinhas(col), vis = visiveisLista(col);
    float h = IL_PAD_Y + IL_TIT_H + 14.0f;
    if (n > 0) h += vis * IL_LN_H + (vis - 1) * IL_LN_VAO;
    else h += 60.0f;
    return h + 14.0f + IL_PE_H + IL_PAD_Y; }
}

// PONTEIRO (#99) NA FOLHA DE AUDIO. A faixa sob o cursor ganha o foco pelas
// mesmas variaveis das setas; o OK do clique aplica e fecha, como o do controle.
static void ponteiroFaixa(int i, int b) {
  (void)b;
  if (!aberta || modo || i < 0 || i >= nLinhas(0)) return;
  coluna = 0; volFoco = velFoco = noiteFoco = atrasoFoco = legAtalhoFoco = 0; foco[0] = i;
}

static void corpoLista(GfxRect c, float a) {
  int i;
  if (!modo) {
    GradeAudio g = gradeAudio();
    int nFaixas = g.nFaixas, visF = g.visF;
    float x0 = c.x + g.pad, w = c.w - g.pad * 2.0f;
    float fh = g.faixa, sh = g.som, y = c.y + g.topo;
    int temVel = velVisivel(), temNoite = noiteVisivel(), temAtraso = atrasoVisivel();

    // 1. Faixas de audio (no topo!)
    secaoLista(x0, y, w, g.secao, i18n("Faixas de áudio"), a);
    y += g.secao;
    syncAudioRolagem(nFaixas, visF);
    if (nFaixas > 0) {
#ifdef NV_TOUCH_UI
      if (telefoneui_ativo()) {
        float passo = fh + IL_LN_VAO;
        float area = (float)visF * passo - IL_LN_VAO;
        float maxRol = (float)nFaixas * passo - IL_LN_VAO - area;
        GfxRect ilha;
        if (maxRol < 0.0f) maxRol = 0.0f;
        if (!toquerol_livre(&toqueAudio))
          toqueAudioOffset = (float)rolagem[0] * passo;
        toquerol_vincular(&toqueAudio, (GfxRect){ x0, y, w, area }, gfx_escala(),
                          0.0f, maxRol, 1, &toqueAudioOffset);
        if (aberta && a > 0.99f) ponteiro_rolagem(toqueAudioRolar);
        gfx_recorte(x0, y, w, area);
        for (i = 0; i < nFaixas; i++) {
          float ry = y + (float)i * passo - toqueAudioOffset;
          if (ry + fh < y || ry > y + area) continue;
          if (a > 0.99f) ponteiro_alvo_faixa(x0, ry, w, fh, y, y + area, ponteiroFaixa, NULL, i, 0);
          linhaLista(i, x0, ry, w, a);
        }
        if (plrilha_rect(&ilha)) gfx_recorte(ilha.x, ilha.y, ilha.w, ilha.h);
        else gfx_recorte(c.x, c.y, c.w, c.h);
        y += area + g.intervalo;
      } else
#endif
      {
        static PlrRola rola;
        float rol = plrRola(&rola, (float)rolagem[0]), passo = fh + IL_LN_VAO, area = (float)visF * passo - IL_LN_VAO;
        int rolando = rol != (float)rolagem[0];
        GfxRecorteAnt recRol = {0};
        if (rolando) recRol = plrRecorte((GfxRect){ x0, y, w, area });
        for (i = (int)rol; i < nFaixas && (float)i < rol + (float)visF; i++) {
          float ry = y + ((float)i - rol) * passo;
          if (!rolando && a > 0.99f) ponteiro_alvo(x0, ry, w, fh, ponteiroFaixa, NULL, i, 0);
          linhaLista(i, x0, ry, w, a);
        }
        if (rolando) gfx_recorte_voltar(recRol);
        y += area + g.intervalo;
      }
    } else {
      txt_bloco(TXT_ILHA_TEXTO, i18n("Nenhuma faixa disponível nesta fonte."), 160, 160, 158,
                x0 + 10.0f, y + 8.0f, w - 20.0f, 26.0f, a, 2);
      y += 44.0f + g.intervalo;
    }

    // 2. Som (Volume, Velocidade, Modo noite, Atraso do audio)
    secaoLista(x0, y, w, g.secao, i18n("Som e clareza"), a);
    y += g.secao;
    linhaVolume(x0, y, w, a);
    y += sh + ((temVel || temNoite || temAtraso) ? IL_LN_VAO : g.intervalo);
    if (temVel) {
      linhaVelocidade(x0, y, w, a);
      y += sh + ((temNoite || temAtraso) ? IL_LN_VAO : g.intervalo);
    }
    if (temNoite) {
      linhaNoite(x0, y, w, a);
      y += sh + (temAtraso ? IL_LN_VAO : g.intervalo);
    }
    if (temAtraso) {
      linhaAtrasoAudio(x0, y, w, a);
      y += sh + g.intervalo;
    }

    // 3. Mais (Audio de outra versao / Fonte / Sync + Legendas >)
    secaoLista(x0, y, w, g.secao, i18n("Mais"), a);
    y += g.secao;
    if (g.iniExt < g.fimExt) {
      static PlrRola rola;
      float rol = plrRola(&rola, (float)g.iniExt), passo = fh + IL_LN_VAO, area = (float)(g.fimExt - g.iniExt) * passo;
      int rolando = rol != (float)g.iniExt;
      GfxRecorteAnt recRol = {0};
      if (rolando) recRol = plrRecorte((GfxRect){ x0, y, w, area - IL_LN_VAO });
      for (i = (int)rol; i < nLinhas(0) && (float)i < rol + (float)(g.fimExt - g.iniExt); i++) {
        int ti = tipoLinha(i, NULL);
        float ry = y + ((float)i - rol) * passo;
        PonteiroFn act = (ti == FXA_ORIGINAL || ti == FXA_ENTRADA) ? ponteiroExtAcao : NULL;
        if (i < g.nFaixas) continue;
        if (!rolando && a > 0.99f) ponteiro_alvo(x0, ry, w, fh, ponteiroFaixa, act, i, 0);
        linhaLista(i, x0, ry, w, a);
      }
      if (rolando) gfx_recorte_voltar(recRol);
      y += area;
    }
    linhaLegendasAtalho(x0, y, w, a);
    return;
  }
}

// PONTEIRO (#99) NA BARRA DE ESTILO. Passar por cima FOCA (a celula, a amostra,
// a fonte: so o anel, nada muda); o CLIQUE e o OK. No slider, clicar ou
// arrastar poe o marcador sob o cursor. A aba "Faixas" do segmentado volta para
// a lista (o ESQUERDA da primeira coluna).
static void ponteiroEstilo(int i, int b) {
  (void)b;
  if (!faixas_estilo_topo() || ctl >= 0 || i < 0 || i >= nEst() || foco[FX_COL_ESTILO] == i) return;
  foco[FX_COL_ESTILO] = i;
}
static void ponteiroSub(int i, int b) { (void)b; if (ctl >= 0 && i >= 0) ctlSub = i; }
static void ponteiroEscolher(int i, int b) { (void)b; if (ctl >= 0 && i >= 0) { estEscolher(i); ctl = -1; } }
static void ponteiroFecharCtl(int a, int b) { (void)a; (void)b; ctl = -1; }
static float sliderTx, sliderTw;   // o trilho do slider desenhado, em coordenadas virtuais
static void ponteiroSlider(int a, int b) {
  (void)a; (void)b;
  if (ctl >= 0 && estSlider(ctl) && sliderTw > 1.0f)
    estDeFrac(ctl, (ponteiro_x() / gfx_escala() - sliderTx) / sliderTw);
}

#ifdef NV_TOUCH_UI
static void celulaEstiloTelefone(int i, int pos, GfxRect r, float a, int ativa) {
  int sel = coluna == FX_COL_ESTILO && i == estId(foco[FX_COL_ESTILO]);
  int pres = estiloPreservadoAss(i);
  float x = r.x + 20, w = r.w - 40, f = fv(FV_ESTILO + i + (pos < 0 ? 50 : 0), sel);
  plrui_linha_foco_aro(r, 22, a * f);
  if (ativa && pos >= 0) ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroEstilo, NULL, pos, 0);
  if (i == EST_RESTAURAR || i == EST2_RESTAURAR) {
    int compacto = r.w < 154;
    float tx = compacto ? r.x + 10 : r.x + 54, tw = compacto ? r.w - 20 : r.w - 74;
    float h = txt_bloco_corta(TXT_G20B, EST_ROT[i], 243, 242, 239, 0, 0, tw, 24, 0, compacto ? 2 : 3);
    gfx_icone((GfxRect){compacto ? r.x + (r.w - 22) * .5f : r.x + 20,
                       compacto ? r.y + 8 : r.y + (r.h - 22) * .5f, 22, 22},
              "pl_rotate-ccw", 1, 1, 1, anim_mistura(.75f, 1, f) * a);
    txt_bloco_corta(TXT_G20B, EST_ROT[i], 243, 242, 239, tx,
                    compacto ? r.y + 36 : r.y + (r.h - h) * .5f, tw, 24, a, compacto ? 2 : 3);
    return;
  }
  char v[48];
  int cor = (i == EST_COR || i == EST_COR_BORDA) && !pres;
  valorEstilo(i, v, sizeof v);
  float lh = txt_bloco_corta(TXT_G16B, EST_ROT[i], 243, 242, 239, 0, 0, w, 20, 0, 2);
  TxtLinha lv = brancaCorta(TXT_ILHA_SECAO, v, w - (cor ? 30 : 0));
  float vh = lv.h, total = lh + 6 + vh, y = r.y + (r.h - total) * .5f;
  txt_bloco_corta(TXT_G16B, EST_ROT[i], 243, 242, 239, x, y, w, 20, a * .5f, 2);
  float yv = y + lh + 6;
  if (cor) {
    int cr,cg,cb;
    if (i == EST_COR_BORDA) { unsigned rgb = video_legenda_borda_rgb(player_leg_estilo()->corBorda); cr = (rgb >> 16) & 255; cg = (rgb >> 8) & 255; cb = rgb & 255; }
    else corLegenda(player_leg_estilo()->cor, &cr,&cg,&cb);
    gfx_cor((GfxRect){x,yv+(vh-20)*.5f,20,20},.5f,cr/255.0f,cg/255.0f,cb/255.0f,a);
    x += 30;
  }
  txtTom(lv, x, yv, pres ? 120.0f : anim_mistura(217.0f, 255.0f, f), a);
}
#endif

static int estEhRodape(int id) {
#if ASS_NOVO
  if (id == EST_LIBASS) return 1;
#endif
  return id == EST_RESTAURAR || id == EST2_RESTAURAR;
}

static int estContarGrade(void) {
  int i, n = nEst(), g = 0;
  for (i = 0; i < n; i++) if (!estEhRodape(estId(i))) g++;
  return g;
}

static int estTemRodape(void) {
  int i, n = nEst();
  for (i = 0; i < n; i++) if (estEhRodape(estId(i))) return 1;
  return 0;
}

// Uma celula do ESTILO (`i` = a linha, `pos` = o lugar na grade, -1 = no
// controle): rotulo e valor lado a lado quando couberem; "Restaurar padrao" e acao.
static void celulaEstilo(int i, int pos, GfxRect r, float a, int ativa) {
#ifdef NV_TOUCH_UI
  if (telefoneui_ativo()) { celulaEstiloTelefone(i, pos, r, a, ativa); return; }
#endif
  int sel = coluna == FX_COL_ESTILO && i == estId(foco[FX_COL_ESTILO]);
  int pres = estiloPreservadoAss(i);
  int bloqueada = i == EST_FUNDO_OPAC && !player_leg_estilo()->fundo;
  float f = fv(FV_ESTILO + i + (pos < 0 ? 50 : 0), sel);   // a celula do controle aberto e outra
  if (bloqueada) a *= .48f;
  focoLinhaFolha(r, 16.0f, a * f);
  if (ativa && pos >= 0) ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroEstilo, NULL, pos, 0);
  if (i == EST_RESTAURAR || i == EST2_RESTAURAR) {
    TxtLinha l = txt_linha(TXT_G20B, i18n(EST_ROT[i]), 243, 242, 239, 255);
    gfx_icone((GfxRect){ r.x + 20.0f, r.y + (r.h - 22.0f) * 0.5f, 22.0f, 22.0f }, "pl_rotate-ccw", 1, 1, 1, anim_mistura(0.75f, 1.0f, f) * a);
    txt_desenhar_alpha(l, r.x + 20.0f + 22.0f + 12.0f, r.y + (r.h - (float)l.h) * 0.5f, anim_mistura(0.75f, 1.0f, f) * a);
    return;
  }
  { char v[48];
    static const char *const icones[] = {
      "pl_a-large-small", "aj_type", "aj_palette", "aj_blend", "aj_square-dashed", "pl_align-vertical-justify-end",
      "pl_baseline", "aj_timer", NULL, NULL, "aj_pipette", "aj_move-horizontal", "aj_blend"
    };
    const char *icone = i >= 0 && i <= EST_FUNDO_OPAC && r.w >= 372 ? icones[i] : NULL;
    int iconeB = (i == 8 && r.w >= 372);
    // Rotulo e valor engrossam no lugar: r0/v0 em repouso, r1/v1 com o foco.
    float maxRot = r.w - ((icone || iconeB) ? 76.0f : 40.0f), rotH, valW, valH;
    TxtLinha r0 = brancaCorta(TXT_VOD_21M, i18n(EST_ROT[i]), maxRot), v0, v1;
    TxtLinha r1 = f > 0.002f ? brancaCorta(TXT_VOD_21S, i18n(EST_ROT[i]), maxRot) : r0;
    float inset = telefoneui_ativo() ? 20.0f : 16.0f;
    float x = r.x + inset, yc = r.y + r.h * 0.5f, yv;
    float c = pres ? 120.0f : anim_mistura(217.0f, 255.0f, f);
    rotH = anim_mistura((float)r0.h, (float)r1.h, f);
    valorEstilo(i, v, sizeof v);
    int cor = (i == EST_COR || i == EST_COR_BORDA) && !pres;
    int escala = r.w >= 360 && !pres && !bloqueada && (i == 3 || i == 5 || i == EST_FUNDO_OPAC);
    int chave = i == 8 && !pres;
    int setas = pos >= 0 && estSlider(i) && !escala && !bloqueada && !pres;
#if ASS_NOVO
    if (i == EST_LIBASS) chave = 1;
#endif
    int abreLista = (i == EST_FONTE || i == 6) && pos >= 0 && r.w >= 360.0f && !pres && !bloqueada;
    int nenhum = i == 4 && !player_leg_estilo()->fundo && r.w >= 360.0f && !pres;
    if (bloqueada) snprintf(v, sizeof v, "—");
    if (chave) v[0] = 0;   // F11-11 (yZEJz.png): Negrito mostra so a chave, sem "Desligado" redundante.
    if (icone) {
      gfx_icone((GfxRect){ x, yc - 12.0f, 24.0f, 24.0f }, icone, 1, 1, 1, anim_mistura(0.82f, 1.0f, f) * a);
      x += 34.0f;
    } else if (iconeB) {
      TxtLinha lb = txt_linha(TXT_ILHA_NOME, "B", GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255);
      txt_desenhar_alpha(lb, x + (24.0f - (float)lb.w) * 0.5f, yc - (float)lb.h * 0.5f, anim_mistura(0.90f, 1.0f, f) * a);
      x += 34.0f;
    }
    if (chave) {
      float ligada = chaveNegrito;
#if ASS_NOVO
      if (i == EST_LIBASS) ligada = chaveLibass;
#endif
      plrTextoMorfa(r0, r1, f, x, yc, 243 / 255.0f, 242 / 255.0f, 239 / 255.0f, a);
      chaveFaixas(r.x + r.w - inset - 56.0f, yc, ligada, a);
      return;
    }
    { float dir = r.x + r.w - inset;
      int nSeg = i == 5 ? 8 : 10;
      float escalaW = escala ? ((float)nSeg * 11.0f + 12.0f) : 0.0f;
      float setasW = setas ? 68.0f * f : 0.0f, setasAlvo = setas && sel ? 68.0f : 0.0f;
      float corW = cor || nenhum ? 36.0f : 0.0f;
      if (abreLista) {
        gfx_icone((GfxRect){ dir - 20.0f, yc - 10.0f, 20.0f, 20.0f }, "pl_chevron-down", 1, 1, 1, anim_mistura(0.78f, 1.0f, f) * a);
        dir -= 30.0f;
      }
      float maxValW = dir - x - corW - setasAlvo - escalaW;
      if (maxValW < 60.0f) maxValW = 60.0f;
      v0 = brancaCorta(TXT_VOD_21M, v, maxValW);
      v1 = f > 0.002f ? brancaCorta(TXT_VOD_22B, v, maxValW) : v0;
      valW = anim_mistura((float)v0.w, (float)v1.w, f); valH = anim_mistura((float)v0.h, (float)v1.h, f);
      if (x + (float)(sel ? r1.w : r0.w) + 14.0f + (float)(sel ? v1.w : v0.w) + corW + setasAlvo + escalaW <= dir && pos >= 0) {
        plrTextoMorfa(r0, r1, f, x, yc, 243 / 255.0f, 242 / 255.0f, 239 / 255.0f, a);
        if (setas) {
          gfx_icone((GfxRect){ dir - 22.0f, yc - 11.0f, 22.0f, 22.0f }, "pl_chevron-right", 1, 1, 1, 0.90f * a * f);
          dir -= setasW * 0.5f;
        }
        plrTextoMorfa(v0, v1, f, dir - valW, yc, c / 255.0f, c / 255.0f, (c - 2.0f) / 255.0f, a);
        dir -= valW;
        if (setas) {
          dir -= setasW * 0.5f;
          gfx_icone((GfxRect){ dir, yc - 11.0f, 22.0f, 22.0f }, "pl_chevron-left", 1, 1, 1, 0.90f * a * f);
        }
        if (cor) {
          int cr, cg, cb;
          GfxRect sw;
          if (i == EST_COR_BORDA) { unsigned rgb = video_legenda_borda_rgb(player_leg_estilo()->corBorda); cr = (rgb >> 16) & 255; cg = (rgb >> 8) & 255; cb = rgb & 255; }
          else corLegenda(player_leg_estilo()->cor, &cr, &cg, &cb);
          sw = (GfxRect){ dir - 36.0f, yc - 13.0f, 26.0f, 26.0f };
          gfx_cor(sw, 0.5f, cr / 255.0f, cg / 255.0f, cb / 255.0f, a);
          gfx_anel(sw, 0.5f, (float)NV_BORDER_FLOW00_HAIRLINE,
                   GFX_TOK_RGB(NV_C_STROKE_SOFT), fminf(1.0f, GFX_TOK_A(NV_C_STROKE_SOFT) * 2.4f) * a);
        } else if (nenhum) {
          gfx_icone((GfxRect){ dir - 36.0f, yc - 12.0f, 24.0f, 24.0f }, "pl_ban", 1, 1, 1, anim_mistura(0.85f, 1.0f, f) * a);
        } else if (escala) {
          int nivel = i == 5 ? estLer(i) + 1 : (estLer(i) + 9) / 10;
          float bx = dir - 12.0f - (float)nSeg * 11.0f;
          for (int j = 0; j < nSeg; j++)
            gfx_cor((GfxRect){ bx + (float)j * 11.0f, yc - 9.0f, 8.0f, 18.0f },
                    0.25f, 1, 1, 1, (j < nivel ? 1.0f : 0.23f) * a);
        }
      } else {
        yv = r.y + (r.h - rotH - 4.0f - valH) * 0.5f;
        plrTextoMorfa(r0, r1, f, x, yv + rotH * 0.5f, 243 / 255.0f, 242 / 255.0f, 239 / 255.0f, a);
        yv += rotH + 4.0f;
        if (cor) {
          int cr, cg, cb;
          GfxRect sw = { x, yv + (valH - 20.0f) * 0.5f, 20.0f, 20.0f };
          if (i == EST_COR_BORDA) { unsigned rgb = video_legenda_borda_rgb(player_leg_estilo()->corBorda); cr = (rgb >> 16) & 255; cg = (rgb >> 8) & 255; cb = rgb & 255; }
          else corLegenda(player_leg_estilo()->cor, &cr, &cg, &cb);
          gfx_cor(sw, 0.5f, cr / 255.0f, cg / 255.0f, cb / 255.0f, a);
          gfx_anel(sw, 0.5f, (float)NV_BORDER_FLOW00_HAIRLINE,
                   GFX_TOK_RGB(NV_C_STROKE_SOFT), fminf(1.0f, GFX_TOK_A(NV_C_STROKE_SOFT) * 2.4f) * a);
          x += 30.0f;
        }
        plrTextoMorfa(v0, v1, f, x, yv + valH * 0.5f, c / 255.0f, c / 255.0f, (c - 2.0f) / 255.0f, a);
      } } }
}

// P4b: o primeiro divisor fica 18 px abaixo do cabecalho da ilha.
#define IL_EST_TOPO_GRADE (telefoneui_ativo() ? 16.0f : 18.0f + 1.0f + 8.0f)
#define IL_EST_RODAPE_H   (telefoneui_ativo() ? 54.0f : 48.0f)
#define IL_EST_DIV_GAP    (telefoneui_ativo() ? 14.0f : 8.0f)
#define IL_EST_PAD_RODAPE (telefoneui_ativo() ? 14.0f : 12.0f)
#define IL_EST_GAP_Y      (telefoneui_ativo() ? 6.0f : 8.0f)
static float estiloGradeH(void) {
  // O controle aberto ocupa duas linhas: o item em cima e o slider/paleta
  // embaixo (controleEstilo). Uma grade de linha unica (PGS: 2 itens) corta
  // a metade de baixo, entao a altura minima sao duas fileiras.
  int g = estContarGrade();
  int fil = (g + FX_BARRA_COLS - 1) / FX_BARRA_COLS;
  if (fil < 2) fil = 2;
  float h = IL_EST_CEL_H * fil + IL_EST_GAP_Y * (fil - 1);
  if (h < 190.0f) h = 190.0f;  // keep room for the position miniature and palette
  if (ctl == EST_FONTE || (ctlVis == EST_FONTE && ctlAnim > .005f)) {
    int rows = (TXT_FAMILIA_N + legfontes_n() + 1) / 2;
    float fontes = estiloCelulaH() * rows + 8.0f * (rows - 1);
    if (fontes > h) h = fontes;
  }
  return h;
}
#define IL_EST_GRADE_H estiloGradeH()

static void fundoCtl(GfxRect r, float a) {
  float raio = 22.0f / r.h;
  if (ajustes_vidro()) gfx_cor(r, raio, 1, 1, 1, 0.07f * a);
  else gfx_cor(r, raio, 0.118f, 0.122f, 0.145f, a);
}

// A MINIATURA da tela (16:9) com a legenda no nivel da Posicao. A conta e a do
// player (base 1000, 48 px por nivel acima do padrao 3, 20 px abaixo).
static void miniaturaPosicao(GfxRect m, float pf, float a) {
  float base = pf >= 3.0f ? 1000.0f - (pf - 3.0f) * 48.0f : 1000.0f + (3.0f - pf) * 20.0f;
  float yb = m.y + m.h * (base / 1080.0f), ar, ag, ab;
  float larg[2] = { 0.56f, 0.38f };   // a de cima e a de baixo
  int i;
  ajustes_acento_marca(&ar, &ag, &ab);
  gfx_cor(m, 0.12f, 0.04f, 0.045f, 0.055f, a);
  gfx_anel(m, 0.12f, 2.0f, 1, 1, 1, 0.22f * a);
  for (i = 0; i < 2; i++) {   // duas linhas de legenda, a de baixo ancora no nivel
    float lw = m.w * larg[i], lh = 6.0f, y = yb - 4.0f - lh - (1 - i) * 9.0f;
    if (y + lh > m.y + m.h - 3.0f) y = m.y + m.h - 3.0f - lh;   // nunca fora do quadro
    gfx_cor((GfxRect){ m.x + (m.w - lw) * 0.5f, y, lw, lh }, 0.5f, ar, ag, ab, a);
  }
}

static void sliderCtl(int i, GfxRect r, float a, int ativo) {
  float cy = r.y + r.h * 0.5f, x1 = r.x + 30.0f, x2 = r.x + r.w - 30.0f, f = anim_clamp(ctlFrac, 0.0f, 1.0f);
  float px, ar, ag, ab;
  ajustes_acento_marca(&ar, &ag, &ab);
  fundoCtl(r, a);
  if (i == 5) {
    GfxRect m = { x1, cy - 34.0f, 121.0f, 68.0f };
    miniaturaPosicao(m, f * 7.0f, a);
    x1 += m.w + 34.0f;
  } else {
    char lo[24], hi[24];
    if (i == 7) { snprintf(lo, sizeof lo, "-%d s", LEGUI_ATRASO_MAX / 1000); snprintf(hi, sizeof hi, "+%d s", LEGUI_ATRASO_MAX / 1000); }
#if ASS_NOVO
    else if (i == EST_CONTRASTE) { snprintf(lo, sizeof lo, "0"); snprintf(hi, sizeof hi, "50"); }
    else if (i == EST_GAMA) { snprintf(lo, sizeof lo, "-20"); snprintf(hi, sizeof hi, "+20"); }
#endif
    else if (i == EST_ESPACO) { snprintf(lo, sizeof lo, "%d px", EST_SL[i].min); snprintf(hi, sizeof hi, "%d px", EST_SL[i].max); }
    else { snprintf(lo, sizeof lo, "%d%%", EST_SL[i].min); snprintf(hi, sizeof hi, "%d%%", EST_SL[i].max); }
    { TxtLinha tl = txt_linha(TXT_G16B, lo, 243, 242, 239, 150), th = txt_linha(TXT_G16B, hi, 243, 242, 239, 150);
      txt_desenhar_alpha(tl, x1, cy - (float)tl.h * 0.5f, a);
      txt_desenhar_alpha(th, x2 - (float)th.w, cy - (float)th.h * 0.5f, a);
      x1 += (float)tl.w + 22.0f; x2 -= (float)th.w + 22.0f; }
  }
  sliderTx = x1; sliderTw = x2 - x1;
  px = x1 + (x2 - x1) * f;
  gfx_cor((GfxRect){ x1, cy - 4.0f, x2 - x1, 8.0f }, 0.5f, 1, 1, 1, 0.16f * a);
  { int centro = i == 7;
#if ASS_NOVO
    centro |= i == EST_GAMA;
#endif
  { float z = centro ? 0.5f : 0.0f, fa = (z < f ? z : f), fb = (z < f ? f : z);
    if (fb - fa > 0.001f) gfx_cor((GfxRect){ x1 + (x2 - x1) * fa, cy - 4.0f, (x2 - x1) * (fb - fa), 8.0f }, 0.5f, ar, ag, ab, a); }
  if (centro) gfx_cor((GfxRect){ (x1 + x2) * 0.5f - 1.0f, cy - 11.0f, 2.0f, 22.0f }, 0, 1, 1, 1, 0.38f * a); }
  if (i == 5
#if ASS_NOVO
      || i == EST_GAMA
#endif
      ) {   // niveis discretos: um ponto por parada
    int n = i == 5 ? 8 : 9, k;   // gamma: a dot every 5
    for (k = 0; k < n; k++) {
      float tx = x1 + (x2 - x1) * (float)k / (float)(n - 1);
      if (fabsf(tx - px) > 18.0f) gfx_cor((GfxRect){ tx - 3.0f, cy - 3.0f, 6.0f, 6.0f }, 0.5f, 1, 1, 1, 0.45f * a);
    }
  }
  gfx_cor((GfxRect){ px - 17.0f, cy - 17.0f, 34.0f, 34.0f }, 0.5f, 0.055f, 0.059f, 0.071f, a);
  gfx_cor((GfxRect){ px - 12.0f, cy - 12.0f, 24.0f, 24.0f }, 0.5f, 0.953f, 0.949f, 0.937f, a);
  if (ativo) {
    ponteiro_alvo(x1 - 24.0f, r.y, x2 - x1 + 48.0f, r.h, NULL, ponteiroSlider, 0, 0);
    ponteiro_alvo_arrastavel();
  }
}

static int paletaColunas(float largura) {
  float min = estiloToqueMin();
  return min > 0 && largura + .01f < VIDEO_LEG_NCORES * min ? 3 : VIDEO_LEG_NCORES;
}
static void paletaCtl(GfxRect r, float a, int ativo) {
  float d = 56.0f, vao = 34.0f, tot = d * VIDEO_LEG_NCORES + vao * (VIDEO_LEG_NCORES - 1);
  float x = r.x + (r.w - tot) * 0.5f, cy = r.y + r.h * 0.5f, ar, ag, ab;
  int i, telefone = telefoneui_ativo(), cols = paletaColunas(r.w);
  float cw = 0, ch = 0;
  if (telefone) {
    int rows = (VIDEO_LEG_NCORES + cols - 1) / cols;
    cw = estiloToqueMin(); if (cw < d + vao) cw = d + vao;
    ch = (r.h - 6.0f * (rows - 1)) / rows;
    x = r.x + (r.w - cw * cols) * .5f;
  }
  ajustes_acento_marca(&ar, &ag, &ab);
  fundoCtl(r, a);
  for (i = 0; i < VIDEO_LEG_NCORES; i++) {
    int cr, cg, cb;
    float s = ctlAmostra[i], dd = d * (1.0f + 0.16f * s);
    float ai = a * anim_clamp(ctlAnim * 1.7f - (float)i * 0.12f, 0.0f, 1.0f);
    float cx = telefone ? x + cw * (i % cols + .5f) : x + d * .5f;
    float yc = telefone ? r.y + (ch + 6.0f) * (i / cols) + ch * .5f : cy;
    GfxRect c = { cx - dd * .5f, yc - dd * .5f, dd, dd };
    if (ctlVis == EST_COR_BORDA) { unsigned rgb = video_legenda_borda_rgb(i); cr = (rgb >> 16) & 255; cg = (rgb >> 8) & 255; cb = rgb & 255; }
    else corLegenda(i, &cr, &cg, &cb);
    gfx_cor(c, 0.5f, cr / 255.0f, cg / 255.0f, cb / 255.0f, ai);
    gfx_anel(c, 0.5f, 1.0f, 1, 1, 1, 0.22f * ai);                 // a amostra escura nao some no fundo
    if (i == (ctlVis == EST_COR_BORDA ? player_leg_estilo()->corBorda : player_leg_estilo()->cor)) gfx_anel_fora(c, 0.5f, 5.0f, 3.0f, ar, ag, ab, ai);   // a em uso
    else if (s > 0.004f) gfx_anel_fora(c, 0.5f, 5.0f, 2.0f, 1, 1, 1, 0.7f * ai * s);         // so o foco
    if (ativo) {
      if (telefone) ponteiro_alvo(x + cw * (i % cols), r.y + (ch + 6.0f) * (i / cols), cw, ch, ponteiroSub, ponteiroEscolher, i, 0);
      else ponteiro_alvo(x - 12.0f, r.y, d + 24.0f, r.h, ponteiroSub, ponteiroEscolher, i, 0);
    }
    if (!telefone) x += d + vao;
  }
}

// A LISTA de fontes: cada nome escrito NA PROPRIA fonte, 2 colunas, no lugar da
// grade (mesma altura). A em uso leva o check no acento; o foco, a superficie.
static void fontesCtl(GfxRect r, float a, int ativo) {
  int total = TXT_FAMILIA_N + legfontes_n(), rows = (total + 1) / 2;
  float vao = 8.0f, cw = (r.w - vao) * 0.5f, ch = (r.h - vao * (rows - 1)) / rows, ar, ag, ab;
  int i;
  ajustes_acento_marca(&ar, &ag, &ab);
  int fonteLocal = legfontes_selecionada(0);
  for (i = 0; i < total; i++) {
    GfxRect c = { r.x + (i % 2) * (cw + vao), r.y + (i / 2) * (ch + vao), cw, ch };
    float ai = a * anim_clamp(ctlAnim * 1.7f - (float)i * 0.06f, 0.0f, 1.0f);
    int importada = i >= TXT_FAMILIA_N;
    int em = importada ? fonteLocal == i - TXT_FAMILIA_N
                       : fonteLocal < 0 && i == player_leg_estilo()->familia;
    float tw = cw - 40.0f - 34.0f, f = fv(FV_FONTE + i, i == ctlSub);
    const char *nome = importada ? legfontes_nome(i - TXT_FAMILIA_N) : TXT_FAMILIAS_PT[i];
    TxtLinha n = importada
               ? txt_linha_corta(TXT_G30B, nome, 243, 242, 239, 255, tw)
               : txt_linha_corta_familia(TXT_G30B, nome, 243, 242, 239, 255, tw, (TxtFamilia)i);
    if (f < 0.998f) fundoCtl(c, ai * (1.0f - f));
    plrui_linha_foco_aro(c, 22.0f, ai * f);
    txt_desenhar_alpha(n, c.x + 22.0f, c.y + (c.h - (float)n.h) * 0.5f, ai * anim_mistura(220.0f / 255.0f, 1.0f, f));
    if (em) gfx_icone((GfxRect){ c.x + c.w - 22.0f - 26.0f, c.y + (c.h - 26.0f) * 0.5f, 26.0f, 26.0f }, "pl_check", ar, ag, ab, ai);
    if (ativo) ponteiro_alvo(c.x, c.y, c.w, c.h, ponteiroSub, ponteiroEscolher, i, 0);
  }
}

#if ASS_NOVO
/* Picture sync: the two values of this kind of video side by side; the one
 * Left/Right edit is lit, OK switches. */
static void ponteiroSinc(int i, int b) { (void)b; if (ctl == EST_SINC) sincPesada = i; }
static void sincCtl(GfxRect r, float a, int ativo) {
  int lv, ps, ag, k;
  legimagem_valores(&lv, &ps, &ag);
  fundoCtl(r, a);
  for (k = 0; k < 2; k++) {
    GfxRect c = { r.x + 12.0f + k * (r.w - 18.0f) * 0.5f, r.y + 8.0f, (r.w - 30.0f) * 0.5f, r.h - 16.0f };
    char v[24];
    TxtLinha lr = txt_linha(TXT_G16B, k ? "Cenas agitadas" : "Cenas normais", 243, 242, 239, 255), lv2;
    float yv, f = fv(FV_AMOSTRA + k, k == sincPesada);
    snprintf(v, sizeof v, "%d ms", k ? ps : lv);
    lv2 = txt_linha(TXT_ILHA_SECAO, v, 243, 242, 239, 255);
    plrui_linha_foco_aro(c, 22.0f, a * f);
    yv = c.y + (c.h - ((float)lr.h + 6.0f + (float)lv2.h)) * 0.5f;
    txt_desenhar_alpha(lr, c.x + 20.0f, yv, a * anim_mistura(128.0f, 200.0f, f) / 255.0f);
    txt_desenhar_alpha(lv2, c.x + 20.0f, yv + (float)lr.h + 6.0f, a * anim_mistura(150.0f, 255.0f, f) / 255.0f);
    if (ativo) ponteiro_alvo(c.x, c.y, c.w, c.h, NULL, ponteiroSinc, k, 0);
  }
}
#endif

static void controleEstilo(int i, GfxRect g, float a, int ativo) {
  if (estTipo(i) == 3) { fontesCtl(g, a, ativo); return; }
  { float h = IL_EST_CEL_H < 92 ? 92 : IL_EST_CEL_H;
    GfxRect ra = { g.x, g.y, g.w, h }, rb = { g.x, g.y + h + 6.0f, g.w, h };
    if (telefoneui_ativo() && estTipo(i) == 2 && paletaColunas(g.w) < VIDEO_LEG_NCORES)
      rb.h = g.h - (rb.y - g.y);
    celulaEstilo(i, -1, ra, a, 0);                      // o item, com o valor ao vivo
    if (ativo) ponteiro_alvo(ra.x, ra.y, ra.w, ra.h, NULL, ponteiroFecharCtl, 0, 0);
#if ASS_NOVO
    if (estTipo(i) == 4) { sincCtl(rb, a, ativo); return; }
#endif
    if (estTipo(i) == 1) sliderCtl(i, rb, a, ativo); else paletaCtl(rb, a, ativo); }
}

static void ponteiroEscolherLista(int i, int b);
#include "faixas_estilo_tv.inc"
#include "faixas_folha_tv.inc"
#include "faixas_traducao.inc"
static void ponteiroEscolherLista(int i, int b) { (void)b; if (ctl >= 0) { etvListaIr(i); ctl = -1; } }
static float alturaEstilo(void) {
  float rod = estTemRodape() ? (IL_EST_DIV_GAP + 1.0f + IL_EST_PAD_RODAPE + IL_EST_RODAPE_H) : 0.0f;
  return IL_EST_TOPO_GRADE + IL_EST_GRADE_H + rod + (telefoneui_ativo() ? 18.0f : 24.0f);
}

static void corpoEstilo(GfxRect c, float a) {
  if (etvLigado() && (ctlVis < 0 || etvCtl())) { etvCorpo(c, a); return; }
  float pad = estiloPadX(), x0 = c.x + pad, w = c.w - pad * 2.0f, y = c.y + IL_EST_TOPO_GRADE;
  float gapX = !telefoneui_ativo() && w >= 1560.0f ? 24.0f : 6.0f;
  float cw = (w - (FX_BARRA_COLS - 1) * gapX) / FX_BARRA_COLS;
  int i, nM = nEst(), assentada = a > 0.99f && ponteiro_ativo();
  int posRest = -1, posLibass = -1, gIdx = 0;
  if (foco[FX_COL_ESTILO] >= nM) foco[FX_COL_ESTILO] = nM > 0 ? nM - 1 : 0;
  for (i = 0; i < nM; i++) {
    int id = estId(i);
    if (id == EST_RESTAURAR || id == EST2_RESTAURAR) posRest = i;
#if ASS_NOVO
    else if (id == EST_LIBASS) posLibass = i;
#endif
  }
  // F11-11 (yZEJz.png / SYdSM.png): cabecalho limpo na propria Ilha ("Estilo das legendas | 21:20 | A"),
  // grade 4x3 limpa + hairline 1 px + barra de rodape (ASS a esq., Restaurar padrao a dir.).
  if (!telefoneui_ativo())
    gfx_cor((GfxRect){ x0, c.y + 18.0f, w, 1.0f }, 0.0f, 1, 1, 1, 0.15f * a);
  if (ctlAnim < 0.995f) {
    float ag = a * (1.0f - anim_clamp(ctlAnim * 1.6f, 0.0f, 1.0f)), dy = -10.0f * ctlAnim;
    float gradeH = IL_EST_GRADE_H;
    for (i = 0; i < nM; i++) {
      int id = estId(i);
      if (estEhRodape(id)) continue;
      GfxRect r = { x0 + (gIdx % FX_BARRA_COLS) * (cw + gapX), y + dy + (gIdx / FX_BARRA_COLS) * (IL_EST_CEL_H + IL_EST_GAP_Y),
                    cw, IL_EST_CEL_H };
      celulaEstilo(id, i, r, ag, assentada && ctlAnim < 0.01f);
      gIdx++;
    }
    if (posRest >= 0 || posLibass >= 0) {
      float yDiv = y + dy + gradeH + IL_EST_DIV_GAP;
      float yRod = yDiv + 1.0f + IL_EST_PAD_RODAPE;
      float yc = yRod + IL_EST_RODAPE_H * 0.5f;
      float restW = 0.0f, restX = x0 + w;
      gfx_cor((GfxRect){ x0, yDiv, w, 1.0f }, 0.0f,
              GFX_TOK_RGB(NV_C_STROKE_SOFT), GFX_TOK_A(NV_C_STROKE_SOFT) * ag);
      if (posRest >= 0) {
        int idR = estId(posRest);
        float fR = fv(FV_ESTILO + 90, coluna == FX_COL_ESTILO && foco[FX_COL_ESTILO] == posRest);
        TxtLinha lr = txt_linha(TXT_PAPEL_BODY_L, i18n(EST_ROT[idR]), GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255);
        restW = 20.0f + 20.0f + 10.0f + (float)lr.w + 22.0f;
        restX = x0 + w - restW - (telefoneui_ativo() ? 0.0f : 16.0f);
        { GfxRect rRest = { restX, yc - 24.0f, restW, 48.0f };
          if (fR < 0.998f) gfx_cor(rRest, 0.5f, GFX_TOK_RGB(NV_C_GLASS_CHIP), GFX_TOK_A(NV_C_GLASS_CHIP) * ag * (1.0f - fR));
          focoLinhaFolha(rRest, 24.0f, ag * fR);
          gfx_icone((GfxRect){ rRest.x + 20.0f, yc - 10.0f, 20.0f, 20.0f }, "pl_rotate-ccw",
                    GFX_TOK_RGB(NV_C_TEXT_PRIMARY), ag);
          txt_desenhar_alpha(lr, rRest.x + 20.0f + 20.0f + 10.0f, yc - (float)lr.h * 0.5f, ag);
          if (assentada && ctlAnim < 0.01f)
            ponteiro_alvo(rRest.x, rRest.y, rRest.w, rRest.h, ponteiroEstilo, NULL, posRest, 0); }
      }
      // Esquerda do rodape: ASS com estilo + chave + resumo (Tamanho · Opacidade · Contraste · Gama · Sincronia) + >.
      { float assW = restX - x0 - 20.0f;
        if (assW > 260.0f) {
          int selA = posLibass >= 0 && coluna == FX_COL_ESTILO && foco[FX_COL_ESTILO] == posLibass;
          float aa = (posLibass >= 0 ? 1.0f : 0.60f) * ag;
          float swF = 0.0f;
          GfxRect rAss = { x0, yRod, assW, IL_EST_RODAPE_H };
          char resumo[160];
#if ASS_NOVO
          if (posLibass >= 0) swF = chaveLibass;
#endif
          focoLinhaFolha(rAss, 16.0f, ag * fv(FV_ESTILO + 91, selA));
          if (posLibass >= 0 && assentada && ctlAnim < 0.01f)
            ponteiro_alvo(rAss.x, rAss.y, rAss.w, rAss.h, ponteiroEstilo, NULL, posLibass, 0);
          gfx_icone((GfxRect){ rAss.x + 16.0f, yc - 11.0f, 22.0f, 22.0f }, "aj_captions",
                    GFX_TOK_RGB(NV_C_TEXT_PRIMARY), aa);
          { TxtLinha la = txt_linha(TXT_PAPEL_BODY_L, i18n("ASS com estilo"), GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255);
            float sx = rAss.x + 16.0f + 25.0f + 20.0f;
            float chX = sx + (float)la.w + 18.0f;
            float resX = chX + 56.0f + 20.0f;
            float resMaxW = rAss.x + rAss.w - 36.0f - resX;
            txt_desenhar_alpha(la, sx, yc - (float)la.h * 0.5f, aa);
            chaveFaixas(chX, yc, swF, aa);
            if (resMaxW > 80.0f) {
              snprintf(resumo, sizeof resumo, "%s  \xc2\xb7  %s  \xc2\xb7  %s  \xc2\xb7  %s  \xc2\xb7  %s",
                       i18n("Tamanho"), i18n("Opacidade"), i18n("Contraste"), i18n("Gama"), i18n("Sincronia"));
              TxtLinha lres = txt_linha_corta(TXT_PAPEL_BODY, resumo, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, resMaxW);
              txt_desenhar_alpha(lres, resX, yc - (float)lres.h * 0.5f, aa * 0.80f);
            }
            gfx_icone((GfxRect){ rAss.x + rAss.w - 28.0f, yc - 10.0f, 20.0f, 20.0f },
                      "pl_chevron-right", GFX_TOK_RGB(NV_C_TEXT_PRIMARY), aa * 0.72f); }
        } }
    }
  }
  if (ctlAnim > 0.005f && ctlVis >= 0) {
    float ac = a * anim_clamp((ctlAnim - 0.1f) * 1.4f, 0.0f, 1.0f);
    controleEstilo(ctlVis, (GfxRect){ x0, y + 12.0f * (1.0f - ctlAnim), w, IL_EST_GRADE_H }, ac,
                   assentada && ctl >= 0 && ctlAnim > 0.99f);
  }
}

#define SED_LN_H 74.0f
#define SED_LN_VAO 4.0f
#define SED_FIXO_H (2.0f * IL_PAD_Y + IL_TIT_H + 14.0f + 14.0f + IL_PE_H)
static int sincVisiveis(int n) {
  // Leave the island's top margin at both ends and 64 for its clock header.
  float corpo = NV_TELA_H - 2.0f * MODAL21_FOLHA_TOPO - 64.0f;
  int vis = (int)((corpo - SED_FIXO_H + SED_LN_VAO) / (SED_LN_H + SED_LN_VAO));
  return vis < 1 ? 1 : vis < n ? vis : n;
}
static float alturaSinc(void) {
  int tipo[SED_MAXL], arg[SED_MAXL], vis = sincVisiveis(sincLinhas(tipo, arg));
  return SED_FIXO_H + vis * SED_LN_H + (vis - 1) * SED_LN_VAO;
}
#if defined(NV_TPK) || defined(NV_WEBOS)
#define SCAN_LN_H 58.0f
#define SCAN_W 470.0f
// SCAN AGAIN PICKER: a card on the Scan again row's right side, between the
// editor's title and its footer. With more tracks than fit, the rows are a
// window that follows the focus (Up/Down) and a scrollbar on the card's right
// edge shows where it is (a remux has a dozen tracks).
static void overlayScan(GfxRect c, GfxRect linha, float a) {
  float ar, ag, ab, x, y, h, topo = c.y + IL_PAD_Y + IL_TIT_H + 6.0f, base = c.y + c.h - IL_PAD_Y - IL_PE_H - 8.0f;
  int atual = scanAtual(), n = scanN + 1, vis = (int)((base - topo - 14.0f - 40.0f - 12.0f) / SCAN_LN_H), rolar;
  ajustes_acento(&ar, &ag, &ab);
  if (vis < 1) vis = 1;
  if (vis > n) vis = n;
  rolar = n > vis;
  static PlrRola rola;
  float rol;
  scanRol = plrRolaTopo(scanRol, scanFoco, n, vis);
  rol = plrRola(&rola, (float)scanRol);
  h = 14.0f + 40.0f + vis * SCAN_LN_H + 12.0f;
  x = linha.x + linha.w - SCAN_W - 8.0f;
  y = linha.y + linha.h * 0.5f - h * 0.5f;
  if (y + h > base) y = base - h;
  if (y < topo) y = topo;
  plrui_material((GfxRect){ x, y, SCAN_W, h }, 18.0f, 1, a);
  { TxtLinha t = txt_linha(TXT_G18R, i18n("Match against"), 243, 242, 239, 160);
    txt_desenhar_alpha(t, x + 22.0f, y + 14.0f + (40.0f - (float)t.h) * 0.5f, a); }
  y += 14.0f + 40.0f;
  if (rolar) {   // the scrollbar: the track, and the thumb for the rows shown
    float th = vis * SCAN_LN_H, tx = x + SCAN_W - 12.0f;
    gfx_cor((GfxRect){ tx, y, 4.0f, th }, 0.0f, 1, 1, 1, 0.10f * a);
    gfx_cor((GfxRect){ tx, y + th * rol / (float)n, 4.0f, th * (float)vis / (float)n }, 0.0f, 1, 1, 1, 0.55f * a);
  }
  GfxRecorteAnt recRol = {0};
  if (rol != (float)scanRol) recRol = plrRecorte((GfxRect){ x, y, SCAN_W, vis * SCAN_LN_H });
  for (int i = (int)rol; i < n && (float)i < rol + (float)vis; i++) {
    GfxRect r = { x + 8.0f, y + ((float)i - rol) * SCAN_LN_H, SCAN_W - 16.0f - (rolar ? 12.0f : 0.0f), SCAN_LN_H };
    char nome[96], val[64];
    float dir = r.x + r.w - 14.0f, f = fv(FV_SCAN + i, i == scanFoco), cc = anim_mistura(219.0f, 255.0f, f);
    scanRotulo(i, nome, sizeof nome, val, sizeof val);
    plrui_linha_foco_aro(r, 14.0f, a * f);
    if (i == atual) {
      gfx_icone((GfxRect){ dir - 22.0f, r.y + (SCAN_LN_H - 22.0f) * 0.5f, 22.0f, 22.0f }, "pl_check", ar, ag, ab, a);
      dir -= 22.0f + 10.0f;
    }
    if (val[0]) {
      TxtLinha l = branca(TXT_G18R, val);
      txtTom(l, dir - (float)l.w, r.y + (SCAN_LN_H - (float)l.h) * 0.5f, cc, a * anim_mistura(190.0f / 255.0f, 1.0f, f));
      dir -= (float)l.w + 12.0f;
    }
    { TxtLinha l = brancaCorta(TXT_ILHA_FORTE, nome, dir - (r.x + 16.0f));
      txtTom(l, r.x + 16.0f, r.y + (SCAN_LN_H - (float)l.h) * 0.5f, cc, a); }
  }
  if (rol != (float)scanRol) gfx_recorte_voltar(recRol);
}
#else
#endif
static void corpoSinc(GfxRect c, float a) {
  float x0 = c.x + IL_PAD_X, w = c.w - IL_PAD_X * 2.0f, y = c.y + IL_PAD_Y;
#if defined(NV_TPK) || defined(NV_WEBOS)
  GfxRect linhaScan = { 0, 0, 0, 0 };
#else
#endif
  int tipo[SED_MAXL], arg[SED_MAXL], n = sincLinhas(tipo, arg), o = audioext_offset_ms();
  int km[3], kp[3];
  float ar, ag, ab;
  ajustes_acento(&ar, &ag, &ab);
  audioext_kandydatos(km, kp, 3);
#if defined(NV_TPK) || defined(NV_WEBOS)
  sincSeguirAuto();
  // Candidate updates can move the picker anchor while it is open.
  if (scanPag) sincFoco = n - 2;
#else
#endif
  if (sincFoco >= n) sincFoco = n - 1;
  { TxtLinha t = txt_linha(TXT_ILHA_PERGUNTA, i18n("Audio sync"), 243, 242, 239, 255);
    txt_desenhar_alpha(t, x0 + 10.0f, y, a);
    TxtLinha l = txt_linha(TXT_G18R, i18n(o > 0 ? "Audio later" : o < 0 ? "Audio earlier" : "In sync with the file"),
                           243, 242, 239, 115);
    txt_desenhar_alpha(l, x0 + w - 10.0f - l.w, y + (float)t.h - (float)l.h - 8.0f, a); }
  y += IL_TIT_H + 14.0f;
  int vis = sincVisiveis(n);
  static PlrRola rola;
  static int topo;
  topo = plrRolaTopo(topo, sincFoco, n, vis);
  float rol = plrRola(&rola, (float)topo);
  GfxRecorteAnt recRol = {0};
  if (rol != (float)topo) recRol = plrRecorte((GfxRect){ x0, y, w, vis * (SED_LN_H + SED_LN_VAO) - SED_LN_VAO });
  for (int i = (int)rol; i < n && (float)i < rol + (float)vis; i++) {
    GfxRect r = { x0, y + ((float)i - rol) * (SED_LN_H + SED_LN_VAO), w, SED_LN_H };
#if defined(NV_TPK) || defined(NV_WEBOS)
    int setas = 0, marca = 0, pagina = 0;
    if (tipo[i] == SED_SCAN) linhaScan = r;
#else
    int setas = 0, marca = 0;
#endif
    char nome[96] = "", val[64] = "";
    const char *icone = NULL;
    switch (tipo[i]) {
      case SED_OFFSET: snprintf(nome, sizeof nome, "%s", i18n("Offset")); sincFmt(o, val, sizeof val);
                       icone = "pl_audio-lines"; setas = 1; break;
      case SED_PASSO: {
        int p = SED_PASSOS[sincPasso];
        snprintf(nome, sizeof nome, "%s", i18n("Step"));
        if (p < 1000) snprintf(val, sizeof val, "%d ms", p);
        else if (p < 60000) snprintf(val, sizeof val, "%d s", p / 1000);
        else snprintf(val, sizeof val, "%d min", p / 60000);
        icone = "aj_move-horizontal"; setas = 1; break; }
      case SED_KAND: {
        char v[48];
        sincFmt(km[arg[i]], v, sizeof v);
        snprintf(nome, sizeof nome, i18n("Candidate %d"), arg[i] + 1);
        snprintf(val, sizeof val, i18n("%s · %d%% sure"), v, kp[arg[i]]);
        icone = "aj_sparkles"; marca = km[arg[i]] == o; break; }
      case SED_DICA: {
        char v[48];
        sincFmt(audioext_dica_ms(), v, sizeof v);
        snprintf(nome, sizeof nome, "%s", i18n("From the lengths"));
        snprintf(val, sizeof val, "%s", v);
        icone = "aj_wand"; marca = audioext_dica_ms() == o; break; }
      case SED_AQUI: snprintf(nome, sizeof nome, "%s", i18n("Match here")); icone = "aj_zap"; break;
#if defined(NV_TPK) || defined(NV_WEBOS)
      case SED_SCAN: {
        char l[16], cd[24];
        int ch = 0;
        snprintf(nome, sizeof nome, "%s", i18n("Scan again"));
        if (audioext_dopasuj_ativo()) snprintf(val, sizeof val, "%s", i18n("Escaneando… OK para parar"));
        else if (audioext_match_faixa(l, sizeof l, cd, sizeof cd, &ch)) snprintf(val, sizeof val, i18n("Against: %s"), i18n(ling_nome(l)));
        else snprintf(val, sizeof val, "%s", i18n("Subtitles + audio"));
        icone = "aj_rotate-cw"; pagina = !audioext_dopasuj_ativo(); break; }
#else
#endif
      default: {
        int z = sincZerarAlvo();
        snprintf(nome, sizeof nome, "%s", i18n("Reset"));
        if (z) sincFmt(z, val, sizeof val);   // another cut: back to the last match, shown
        icone = "pl_rotate-ccw"; marca = o == z; break; }
    }
    // A linha do foco acende no lugar; `f` tambem abre os discos do valor.
    float f = fv(FV_SINC + i, i == sincFoco), cc = anim_mistura(219.0f, 255.0f, f);
    plrui_linha_foco_aro(r, 18.0f, a * f);
    if (icone) gfx_icone((GfxRect){ r.x + 18.0f, r.y + (SED_LN_H - 24.0f) * 0.5f, 24.0f, 24.0f }, icone, 1, 1, 1, anim_mistura(0.7f, 1.0f, f) * a);
    { TxtLinha l = branca(TXT_ILHA_FORTE, nome);
      txtTom(l, r.x + 58.0f, r.y + (SED_LN_H - (float)l.h) * 0.5f, cc, a); }
    float dir = r.x + r.w - 18.0f;
#if defined(NV_TPK) || defined(NV_WEBOS)
    if (pagina) {   // opens a page (owner 18/11: the ">" marker)
      gfx_icone((GfxRect){ dir - 22.0f, r.y + (SED_LN_H - 22.0f) * 0.5f, 22.0f, 22.0f }, "pl_chevron-right", 1, 1, 1, anim_mistura(0.55f, 1.0f, f) * a);
      dir -= 22.0f + 10.0f;
    }
#else
#endif
    if (marca) {   // the offset now playing
      gfx_icone((GfxRect){ dir - 22.0f, r.y + (SED_LN_H - 22.0f) * 0.5f, 22.0f, 22.0f }, "pl_check", ar, ag, ab, a);
      dir -= 22.0f + 12.0f;
    }
    if (setas) {
      gfx_icone((GfxRect){ dir - 22.0f, r.y + (SED_LN_H - 22.0f) * 0.5f, 22.0f, 22.0f }, "pl_chevron-right", 1, 1, 1, a * f);
      dir -= (22.0f + 8.0f) * f;
    }
    if (val[0]) {
      int destaque = tipo[i] == SED_OFFSET && o;
      TxtLinha l = destaque ? txt_linha(TXT_ILHA_FORTE, val, (int)(ar * 255.0f), (int)(ag * 255.0f), (int)(ab * 255.0f), 255)
                            : branca(tipo[i] == SED_OFFSET ? TXT_ILHA_FORTE : TXT_G18R, val);
      if (destaque) txt_desenhar_alpha(l, dir - (float)l.w, r.y + (SED_LN_H - (float)l.h) * 0.5f, a);
      else txtTom(l, dir - (float)l.w, r.y + (SED_LN_H - (float)l.h) * 0.5f, cc, a * anim_mistura(200.0f / 255.0f, 1.0f, f));
      dir -= (float)l.w + 8.0f;
    }
    if (setas)
      gfx_icone((GfxRect){ dir - 22.0f, r.y + (SED_LN_H - 22.0f) * 0.5f, 22.0f, 22.0f }, "pl_chevron-left", 1, 1, 1, a * f);
#if defined(NV_TPK) || defined(NV_WEBOS)
  }
  if (rol != (float)topo) gfx_recorte_voltar(recRol);
  if (scanPag && linhaScan.w > 0) {
    float yc = c.y + c.h - IL_PAD_Y - IL_PE_H * 0.5f;
    const char *k[2] = { "OK", "Voltar" };
    const char *rt[2] = { "Scan again", "Cancel" };
    overlayScan(c, linhaScan, a);
    plrui_dicas(k, rt, 2, x0 + w - 10.0f, yc, 1, a);
    return;
#else
  }
  if (rol != (float)topo) gfx_recorte_voltar(recRol);
  {
#endif
  }
  { float yc = c.y + c.h - IL_PAD_Y - IL_PE_H * 0.5f;
    const char *k[3] = { "\xe2\x86\x90 \xe2\x86\x92", "OK", "Voltar" };
    const char *rt[3] = { "Ajustar", "Confirm", "Cancel" };
    plrui_dicas(k, rt, 3, x0 + w - 10.0f, yc, 1, a); }
}
#include "faixas_fonte.inc"
#include "faixas_lista_tv.inc"

// TROCA DE PAGINA DENTRO DA MESMA ILHA: o corpo antigo sai em 80 ms e o novo
// entra em 160, cada um no tamanho FINAL dele e preso a borda direita. A caixa
// muda em volta; o texto nao estica nem anda com ela.
enum { PG_NADA, PG_ESTILO, PG_LEGENDAS, PG_SINC, PG_FONTE, PG_AUDIO, PG_N };
static struct { int pag, sub, antes, subAntes; float ms, w[PG_N], h[PG_N]; unsigned quadro; } ilPag;

static int pagDeAgora(void) {
  if (faixas_estilo_topo() || (!aberta && animTopo > 0.5f)) return PG_ESTILO;
  return modo ? PG_LEGENDAS : sincEd ? PG_SINC : exPagAtiva() ? PG_FONTE : PG_AUDIO;
}
static void corpoPagina(int pag, int sub, GfxRect c, float a) {
  float w = ilPag.w[pag], h = ilPag.h[pag];
  if (a <= 0.002f) return;
  if (w > 0.0f && !telefoneui_ativo()) c = (GfxRect){ c.x + (c.w - w) * (plrilha_direita() ? 1.0f : 0.0f), c.y, w, h };
  if (pag == PG_ESTILO) corpoEstilo(c, a);
  else if (pag == PG_LEGENDAS) {
    if (modo && sub == legendasui_pagina()) legendasui_corpo(c, a);
    else legendasui_corpo_de(sub, c, a);
  } else if (pag == PG_SINC) corpoSinc(c, a);
  else if (pag == PG_FONTE) corpoExt(c, a);
  else { int m = modo; modo = 0; corpoLista(c, a); modo = m; }
}
static void corpoIlha(GfxRect c, float a, void *u) {
  int pag = pagDeAgora(), sub = pag == PG_LEGENDAS ? legendasui_pagina() : 0;
  (void)u;
  if (trPagina) { trCorpo(c, a); return; }
  if (hub.pag) { hubCorpo(c, a); return; }
  if (etvLigado()) {   // folhas novas da TV
    if (faixas_estilo_topo() || (!aberta && animTopo > 0.5f)) { corpoEstilo(c, a); return; }
    if (!modo && auvCorpo(c, a)) return;
    if (modo) { legendasui_corpo(c, a); return; }
  }
  if (!anim_quadro_id || ilPag.quadro != anim_quadro_id) {
    ilPag.ms = fminf(1000.0f, ilPag.ms + anim_dt_quadro * 1000.0f);
    if (anim_dt_quadro <= 0.0f || anim_quadro_id - ilPag.quadro > 12u) {   // a ilha acabou de abrir
      ilPag.pag = pag; ilPag.sub = sub; ilPag.ms = 1000.0f;
    } else if (pag != ilPag.pag || sub != ilPag.sub) {
      ilPag.antes = ilPag.pag; ilPag.subAntes = ilPag.sub; ilPag.pag = pag; ilPag.sub = sub; ilPag.ms = 0.0f;
      // A pagina de fonte e a de sincronia ja perderam o estado: so entra a nova.
      if (ilPag.antes == PG_FONTE || ilPag.antes == PG_SINC) ilPag.antes = PG_NADA;
    }
    ilPag.quadro = anim_quadro_id;
  }
  if (ilPag.antes && ilPag.ms < 80.0f)
    corpoPagina(ilPag.antes, ilPag.subAntes, c, a * (1.0f - (ilPag.ms + 16.0f) / 96.0f));
  corpoPagina(pag, sub, c, a * anim_clamp((ilPag.ms - (ilPag.antes ? 56.0f : -16.0f)) / (ilPag.antes ? 144.0f : 160.0f), 0.0f, 1.0f));
}

static void faixas_desenharCorpo_(Uint32 agora);
// Camada ampliada (escala.h): o corpo desenha na tela virtual.
void faixas_desenhar(Uint32 agora) {
  ESCALA_INI();
  faixas_desenharCorpo_(agora);
  ESCALA_FIM();
}
void player_legenda_sobre_veu(void) __attribute__((weak));   // player.c
static void faixas_desenharCorpo_(Uint32 agora) {
  (void)agora;
  pilPedir();   // a pilula da legenda automatica (so com a folha fechada)
  if (anim < .01f) return;
  { int dir = plrilha_direita(), est = faixas_estilo_topo();
    int folha = !telefoneui_ativo() && !sincEd && !exPagAtiva();
    if (folha) {
      unsigned veu = ajustes_vidro() ? NV_C_VEU_PERGUNTA_VIDRO : NV_C_VEU_TELA_SOLIDO;
      gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, GFX_TOK_RGB(veu), GFX_TOK_A(veu) * veuA);
    } else if (est) gfx_veu_css((GfxRect){ 0, 0, NV_TELA_W, 260.0f }, 1, 1.38f, 1.0f, 0.52f * veuA);
    else gfx_veu_css((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, dir ? 3 : 2, 1.38f, 1.0f, 0.42f * veuA);
    if (est && !telefoneui_ativo() && player_legenda_sobre_veu) player_legenda_sobre_veu();
    if (!aberta) return;   // fechando: a ilha encolhe com o ultimo corpo
    { PlrIlhaPedido p;
      memset(&p, 0, sizeof p);
      p.semDivisor = folha;
      p.folha = folha;
      if (est) {
        if (folha) p.topoPersonalizado = 44.0f;
        p.texto = i18n("Estilo das legendas");
        p.semFim = 1;
        p.insetEsq = 32.0f;
      } else if (modo) {
        p.texto = i18n("Legendas");
        p.semFim = 1;
        p.insetEsq = 32.0f;
      } else if (!sincEd && !exPagAtiva()) {
        p.texto = i18n("Áudio");
        p.semFim = 1;
        p.insetEsq = 32.0f;
      }
      p.w = est ? NV_TELA_W - 144.0f : (!sincEd && !exPagAtiva() && !telefoneui_ativo() ? 640.0f : IL_W);
      p.h = est ? alturaEstilo() : modo ? legendasui_altura() : sincEd ? alturaSinc() : exPagAtiva() ? alturaExt() : alturaLista(0);
      { int pg = pagDeAgora(); ilPag.w[pg] = p.w; ilPag.h[pg] = p.h; }
      p.corpo = corpoIlha;
      if (!hub.pag && !est && !modo && auvLigada()) { p.w = HB_W; p.h = auvAltura(); p.direita = auvTitulo(); p.cabFontes = 1; p.semFim = 1; }
      if (!hub.pag && !est && modo && legendasui_tv_titulo()) { p.w = HB_W; p.direita = legendasui_tv_titulo(); p.cabFontes = 1; p.semFim = 1; }
      if (hub.pag) { p.w = HB_W; p.h = hubAltura(); p.direita = hubTitulo(); p.cabFontes = 1; p.semFim = 1; }
      if (trPagina && trValidar()) {
        p.w = trLargura();
        p.h = trAltura(p.w);
        p.direita = p.w < 620.0f ? i18n("Legendas") : i18n("Traduzir para português");
        p.cabFontes = 1;
        p.semFim = 1;
      }
      if (est && etvLigado() && (ctlVis < 0 || etvCtl())) {
        static char tit[96];
        if (ctl >= 0) snprintf(tit, sizeof tit, "%s", i18n(EST_ROT[ctl]));
        else snprintf(tit, sizeof tit, "%s  \xc2\xb7  %s", i18n("Legendas"), i18n("Estilo"));
        p.w = etvLargura(); p.h = etvAltura(); p.direita = tit; p.cabFontes = 1; p.semFim = 1;
        if (ctlVis == 5 && ctlAnim > .01f) etvPosicao(anim * ctlAnim);
      }
      if (p.cabFontes) { p.texto = NULL; p.insetEsq = 0; p.topoPersonalizado = 0; }   // o titulo da folha nova ja vai em `direita`
      plrilha_pedir(&p); } }
}

// --- Legenda temporaria (mudo / voltar alguns segundos; legtemp.h) ----------
// ligar: 1 ligou; 0 ainda nao da (a escolha automatica do comeco nao fechou:
// chame de novo); -1 nada a fazer (ja ha legenda, canal ao vivo, ou o titulo
// nao tem legenda completa em nenhum dos idiomas). Nao grava na memoria de
// legendas: a escolha da pessoa continua sendo "sem legenda".
// desligar (ligar = 0): so desliga a que ESTA funcao ligou e ninguem trocou.
int faixas_legenda_temporaria(int ligar, const char *idiomaApp) {
  const char *emb[NV_FAIXA_MAX], *add[LEG_MAX], *lista[3], *audio, *pref;
  const char *embRot[NV_FAIXA_MAX], *addRot[LEG_MAX];   // #777: regiao so no nome
  const VideoFaixa *fa;
  const CatItem *ci;
  char tit[64], addIdiomas[LEG_MAX][sizeof ((Legenda *)0)->idioma];
  int tipos[NV_FAIXA_MAX], nEmb, nAdd = 0, nl, i, k, r = LING_AUTO_NADA, origem, evitaSdh, regionalPref;
  if (!ligar) {
    if (!legTempDona) return -1;
    legTempDona = 0; legTempDesde = 0;
    printf("[legenda] temporaria: desliga\n"); fflush(stdout);
    escolherLegenda(-1);
    return 1;
  }
  if (!player_aberto() || player_id_canal()[0]) return -1;
  // Video ainda abrindo (ex.: comecou ja mudo) ou a automatica do comeco nao fechou: espera.
  if (!player_com_video()) return 0;
  if (legTempDona || legendaAtiva() >= 0 || video_legenda_atual() >= 0 || legOverlayEsperando >= 0) return -1;
  if (legAuto && !legAutoSemComum) return 0;
  ci = cat_item(player_indice());
  evitaSdh = ajustes_legenda_evitar_sdh();
  tituloAtual(tit, sizeof tit);
  fa = video_audio(video_audio_atual());
  audio = fa ? fa->idioma : "";
  pref = legmem_preferencia(ling_legenda(), tit[0] ? legmem_do_titulo(tit) : NULL,
                            legmem_ultima(), &origem);
  if (!pref || !pref[0] || !strcasecmp(pref, "none")) pref = ling_legenda();
  nl = legtemp_idiomas(pref, idiomaApp, audio, lista);
  regionalPref = 0;
  for (k = 0; k < nl; k++) regionalPref |= ling_prefere_regional(lista[k]);
  nEmb = video_n_legenda();
  if (nEmb > NV_FAIXA_MAX) nEmb = NV_FAIXA_MAX;
  for (i = 0; i < nEmb; i++) {
    const VideoFaixa *f = video_legenda(i);
    emb[i] = (!f || codecImagem(f->codec)) ? "" : f->idioma;
    embRot[i] = f ? (f->nome[0] ? f->nome : f->rotulo) : "";  // webOS: a sonda guarda o nome em nome, o rotulo da TV e so o idioma
    tipos[i] = !f ? LING_LEG_COMUM : f->tipoLeg ? f->tipoLeg : f->letreiro ? LING_LEG_LETREIROS : LING_LEG_COMUM;
  }
  if (ci && ci->imdb[0]) {
    nAdd = addons_n_legendas();
    if (nAdd > LEG_MAX) nAdd = LEG_MAX;
    for (i = 0; i < nAdd; i++) {
      const Legenda *l = addons_legenda(i);
      // #743 "Evitar SDH" vale aqui tambem: a de addon marcada SDH no nome fica fora.
      int fora = !l || (evitaSdh && (ling_nome_sdh(l->arquivo) || ling_nome_sdh(l->rotulo)));
      snprintf(addIdiomas[i], sizeof addIdiomas[i], "%s", fora ? "" : l->idioma);
      add[i] = addIdiomas[i];
      if (regionalPref) {
        snprintf(legAddRotulos[i], sizeof legAddRotulos[i], "%s", l && !fora ? l->rotulo : "");
        addRot[i] = legAddRotulos[i];
      }
    }
  }
  // A legenda INTEIRA do idioma (forcadaAuto 0: com o som mudo a pessoa nao
  // ouve o dialogo, a forcada nao serve), com as listas como estao agora.
  for (k = 0; k < nl && r < 0; k++)
    r = ling_legenda_auto_fmt3(lista[k], "", 0, evitaSdh, emb, tipos, NULL,
                               regionalPref ? embRot : NULL, nEmb, 1,
                               add, regionalPref ? addRot : NULL, nAdd, 1,
                               legauto_midia(video_url_atual()));
  if (r < 0) {
    printf("[legenda] temporaria: nada a ligar (%d embutida(s), %d de addon)\n", nEmb, nAdd); fflush(stdout);
    // Busca de addons ainda aberta (a automatica espera reserva alem do SDH):
    // volta 0 — o replay tenta de novo no proximo quadro. -1 so com a busca
    // fechada, senao o player aposenta o pedido e a faixa que chega durante
    // o replay nunca entra.
    return (legAuto && legAutoSemComum) ? 0 : -1;
  }
  // #777 + #1096: com a preferencia REGIONAL o nome entra na pontuacao do
  // fmt3, e a reserva sem extras poderia vencer a especifica do video pelo
  // nome — o fmt3 nao sabe o que e reserva. A temporaria aplica o fmt3
  // direto, entao refaz o desempate de addon com a regra inteira do
  // legauto_escolher, a mesma da automatica. Sem preferencia regional a
  // ordem da lista ja protegia a especifica, e nada aqui muda.
  if (regionalPref && r >= nEmb && nAdd > 1 && ling_prefere_regional(lista[k - 1])) {
    Legenda *v = malloc(sizeof *v * LEG_MAX);
    if (v) {
      int nv = addons_legendas_copiar(v, nAdd, NULL, NULL);
      int b = nv > 0 ? legauto_escolher(v, nv, lista[k - 1], legauto_midia(video_url_atual()), NULL, 0, 0) : -1;
      if (b >= 0 && b < nv) {
        const char *esc = v[b].url;
        int z;
        for (z = 0; z < nAdd; z++) {
          const Legenda *l = addons_legenda(z);
          if (l && !strcmp(l->url, esc)) { r = nEmb + z; break; }
        }
      }
      free(v);
    }
  }
  printf("[legenda] temporaria: liga %s %d ('%s')\n", r < nEmb ? "embutida" : "addon",
         r < nEmb ? r : r - nEmb, lista[k - 1]);
  fflush(stdout);
  legTempMexendo = 1; escolherLegenda(r); legTempMexendo = 0;
  legTempDona = 1; legTempDesde = pilAgora() | 1u;
  return 1;
}

int faixas_legenda_temporaria_ativa(void) { return legTempDona != 0; }
void faixas_legenda_temporaria_manter(void) {
  if (!legTempDona) return;
  legTempDona = 0; legTempDesde = 0;
  // Com a sonda do mkv pendente a faixa esta em legOverlayEsperando e a TV
  // esta com a legenda desligada: legendaAtiva() devolve -1 e a memoria
  // gravaria "none", restaurando sem legenda na proxima reproducao.
  { int i = legOverlayEsperando >= 0 ? legOverlayEsperando : legendaAtiva();
    lembrarManual(i);
    // A externa ligada como temporaria nao virou documento do AutoSync
    // (escolherLegenda com legTempMexendo pula primaria_externa); mantida,
    // ela passa a ser o primario como numa escolha comum da folha.
    if (i >= video_n_legenda() && legExternaId[0]) {
      const Legenda *l = addons_legenda(i - video_n_legenda());
      if (l) legsync_primaria_externa(l->url, legenda_idioma(l->idioma, l->arquivo), l->provedor);
    }
  }
}

// --- F04: the selector (legendasui.c) acts on the primary through these -------
int faixas_legenda_ativa(void) { return legendaAtiva(); }
const char *faixas_legenda_externa_id(void) { return legExternaId; }
void faixas_escolher_embutida(int i) {
  legAuto = 0;
  i = i < 0 ? -1 : i < video_n_legenda() ? i : -1;
  escolherLegenda(i);
  lembrarManual(i);   // so o seletor chama isto: e sempre a mao
}
// From the selector's COPY of the addon entry (addons_legendas_copiar): the
// live list may have been replaced since the snapshot, so the index is
// resolved again by identity and the URL comes from the copy.
void faixas_escolher_externa(const Legenda *l) {
  Legenda *v;
  char id[24], idv[24];
  int n, j;
  if (!l || !l->url[0]) return;
  if (!emTroca) legTempDona = 0;
  legAuto = 0;
  mkvass_parar();
  legOverlay = -1; legOverlayEsperando = -1; legOverlayEsperaReab = 0; legOverlayRetomar = 0; legOverlayTV = 0;
  video_escolher_legenda(-1);
  legsync_primaria_externa(l->url, legenda_idioma(l->idioma, l->arquivo), l->provedor);   // F05: carrega e vira documento do AutoSync
  // emTroca = o AutoSync trocando sozinho: nao e escolha da pessoa.
  if (!emTroca) { pilExterna(l); lembrarAddon(l); }
  legendasui_id_addon(l, id);
  legExterna = -1;
  v = malloc(sizeof *v * LEG_MAX);
  n = v ? addons_legendas_copiar(v, LEG_MAX, NULL, NULL) : 0;
  for (j = 0; j < n; j++) {
    legendasui_id_addon(&v[j], idv);
    if (!strcmp(id, idv)) { legExterna = video_n_legenda() + j; break; }
  }
  free(v);
  snprintf(legExternaId, sizeof legExternaId, "%s", id);
}
const char *faixas_legenda_marca(int i) {
  const char *marca = NULL;
  if (i < 0 || i >= video_n_legenda()) return NULL;
  rotuloLegenda(i, &marca);
  return marca;
}

// 1 when the Audio sync row is focused: CH+/- step it there (main.c keeps
// CH+ held as Central everywhere else).
int faixas_ch_sincronia(void) {
  return aberta && !modo && coluna == 0 && audioext_tocando() && extMenu() && tipoLinha(foco[0], NULL) == FXA_SINC;
}
