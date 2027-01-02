#include "streams.h"
#include "playcontinuidade.h"
// Fixtures de teste que incluem/compilam streams.c sem linkar farolacao_fonte.c
// precisam destes simbolos opcionais (mesmo padrao de descoberta.c).
extern __attribute__((weak)) int farolacao_fonte_filtro_temporario(FonteFiltroConfig *out);
extern __attribute__((weak)) int farolacao_fonte_filtro_temporario_definir(const FonteFiltroConfig *cfg);
extern __attribute__((weak)) void farolacao_fonte_encerrar(void);
extern __attribute__((weak)) void farolacao_fonte_tentada_marcar(unsigned geracao, int indice);
extern __attribute__((weak)) int farolacao_fonte_tentada(unsigned geracao, int indice);
extern __attribute__((weak)) int farolacao_fonte_abandonada(unsigned geracao, int indice);
extern __attribute__((weak)) void farolacao_fonte_elegibilidade(
    const FarolFonteLinha *l, int n, unsigned geracao, FarolFonteElegib *out);
extern __attribute__((weak)) int farolacao_addon_desfazer(const char *chave);
extern __attribute__((weak)) int aioui_instancias(int *indices, int max);
extern __attribute__((weak)) int aioui_instancia_ativa(void);
extern __attribute__((weak)) int aioui_selecionar_instancia(int addonIdx);
extern __attribute__((weak)) void aioui_inspecionar_em(int addonIdx, const char *id, const char *tipo);
#include "farolanel.h"
#include "aiostreamsui.h"
#include "addonmodo.h"
#include "vaitocarui.h"
#include "mediaurl.h"
#include "fontescanais.h"
#include "horafmt.h"
#include "plrui.h"
#include "folhaplr.h"
#include "plrcurva.h"
#include "modal21.h"
#include "ondever.h"
#include "naovideo.h"
#include "fonteantecipa.h"
#include "fonteia.h"
#include "farolconsent.h"
#include "xtream.h"
#include "fonteparalela.h"
#include "aquecer.h"
#include "tex_cache.h"
#include "livetv_regras.h"
#include "idioma.h"
#include "linguas.h"
#include "badges.h"
#include "selospacote.h"
#include "logotitulo.h"
#include "tex_cache.h"
#include "catalogo.h"
#include "limpa.h"
#include "vazao.h"
#include <ctype.h>
#include <stdarg.h>
#include <arpa/inet.h>
#include <strings.h>
#include <pthread.h>
#include <stdatomic.h>
#include "rede.h"
#include "cdnlink.h"
extern __attribute__((weak)) int rede_url_final_curl(void);
#include "gfx.h"
#include "text.h"
#include "anim.h"
#include "detail_troca.inc"
#include "layout.h"
#include "ilha.h"
#include "ajustes.h"   /* ajustes_qualidade: o teto de "Qualidade maxima" */
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>
#include <math.h>
#include <limits.h>
#include "addons.h"
// Os testes isolados da fila podem não incluir o coletor de add-ons.
extern __attribute__((weak)) int addons_busca_parcial(void);
// Nem o ajuste do outro corte nem a sala.
extern __attribute__((weak)) int ajustes_outro_corte(void);
extern __attribute__((weak)) int juntos_no_player(void);
#include "marco.h"
#include "debrid.h"
#include "perfisessao.h"
#include "fonteregra.h"
#include "fontepref.h"
#include "p2p.h"
#include "p2pmotor.h"
#include "fonteauto.h"
#include "playhistorico.h"
#include "fontenota.h"
#include "linguas.h"
#include "fontesmortas.h"
#include "vtregenvio.h"
#include "video.h"
#include "botoes.h"
#include "ponteiro.h"
#include "focus.h"
static void navigationTarget(float,float,float,float,PonteiroFn,PonteiroFn,int,int);
static int navigationMove(SDL_Keycode);
#define ponteiro_alvo navigationTarget
#include "rolagemtoque.h"
#include "player.h"
#include "audioext.h"
#include "audioextlista.h"
#include "audioinfo.h"
#include "faixas.h"
#include "plrilha.h"
#include "partes.h"
#include "idbase.h"
#include "ctxlista.h"
#include "ctxmenu.h"
#define NV_ESCALA_TELA   // o arquivo inteiro mede pela tela virtual (escala.h)
#include "escala.h"
#include "nv_tokens.h"
#include "juntos_mov.h"
#include "relogiocap.h"
extern __attribute__((weak)) void juntosui_desenhar_relogio(float rightEdge, float y, float a);
extern __attribute__((weak)) float f10_streams_sala_bloco_h(void);
extern __attribute__((weak)) int juntosui_cobre_tela(void);
// Na sala do Assistir Juntos o player carrega escondido: a folha e a do TITULO.
static int folhaNaSala(void) { return juntosui_cobre_tela && juntosui_cobre_tela(); }
extern __attribute__((weak)) void f10_streams_sala_bloco_desenhar(float x, float y, float w, float a);
extern __attribute__((weak)) void f10_streams_sala_retornar_foco(void);
static void streamsTok(uint32_t tok, float *r, float *g, float *b, float *a) {
  *r = ((tok >> 24) & 255) / 255.0f;
  *g = ((tok >> 16) & 255) / 255.0f;
  *b = ((tok >> 8) & 255) / 255.0f;
  *a = (tok & 255) / 255.0f;
}
static void streamsCorTok(GfxRect r, float rx, uint32_t tok, float a) {
  float cr, cg, cb, ca;
  streamsTok(tok, &cr, &cg, &cb, &ca);
  gfx_cor(r, rx, cr, cg, cb, ca * a);
}
static unsigned streamsPackRGBA(int r, int g, int b, int a) {
  return (unsigned)(((r & 255) << 24) | ((g & 255) << 16) | ((b & 255) << 8) | (a & 255));
}

// A FOLHA DE FONTES (dono, 02/10: "muito infantil, nao ta polida como o
// resto"; aprovou o mockup "E" num canvas de tres rodadas). A folha encosta na
// borda direita e se funde com a arte por um degrade; a lista e AGRUPADA POR
// RESOLUCAO, e cada linha diz primeiro a QUALIDADE ("Dolby Vision", "BluRay
// Remux") — o nome do addon ("[AD] Debridio 4K") nao diz nada sobre a fonte
// e era a primeira coisa que a linha mostrava. O resto da linha de antes
// (provedor, descricao, meta, seis selos) lia como planilha.
// A ILHA DO MOCKUP APROVADO (Glass UI, design/glass-ilha "Fontes", e o
// player-mockup de 03/10): 820 de largura, a 40 das bordas, raio 36 — a
// mesma folha dos Episodios no player.
#include "telefoneui.h"
#ifdef NV_DESKTOP_UI
#include "menu.h"
#ifdef __APPLE__
#include "desktop_native.h"
#endif
#endif
static inline int folhaDesktop(void) {
#ifdef NV_DESKTOP_UI
  return layout_desktop_ativo();
#else
  return 0;
#endif
}
// Phone Sources extends beneath the system bar; content keeps its inset.
#define FOLHA_MARGEM    (folhaDesktop() || folhaFone() ? 40.0f : 40.0f / gfx_escala_txt())
static int folhaRelogio;
static int temAio(void);
static inline int folhaFone(void) {
#ifdef NV_TOUCH_UI
  return telefoneui_ativo() && nv_layout_h > nv_layout_w && !player_aberto() && !folhaRelogio;
#else
  return 0;
#endif
}
static float folhaEscala(void) {
  return folhaDesktop() ? 1.0f : folhaFone() ? NV_LAYOUT_REAL_W / 466.0f * .65f : gfx_escala_ui();
}
#undef NV_TELA_W
#undef NV_TELA_H
#define NV_TELA_W (NV_LAYOUT_REAL_W / folhaEscala())
#define NV_TELA_H (NV_LAYOUT_REAL_H / folhaEscala())
static float folhaF10Y(void);
static int modoSalaF10(void);
static int modoVodGuia(void);
static int modoVodCompacto(void);
static int modoFolhaVod(void);
static int modoFolhaPolida(void);
static int fonTv(void);   // a folha nova do player da TV
static int fontesTV(void) { return modoFolhaPolida(); }
static int folhaNaSala(void);
static inline float folhaLarg(void) {
  if (folhaDesktop()) return fminf(1056.0f, NV_TELA_W - 80.0f);
  if (folhaFone()) return NV_TELA_W;
  if (modoFolhaPolida()) return 760.0f;
  if (folhaNaSala()) return 760.0f;      // Assistir Juntos: so a coluna da lista (dono, 29/12)
  return telefoneui_largura(temAio() ? 1336.0f : 820.0f, NV_TELA_W, FOLHA_MARGEM);
}
#define FOLHA_W        folhaLarg()
#ifdef NV_DESKTOP_UI
static GfxRect folhaDesktopRect(void) {
  float h=fminf(972,NV_TELA_H-96);
  float y=fminf(NV_TELA_H-h-48,(NV_TELA_H-h)*.5f+12);
  float x=fminf(NV_TELA_W-FOLHA_W-40,(NV_TELA_W+NV_DESKTOP_RAIL_W-FOLHA_W)*.5f+8);
  return (GfxRect){x,y,FOLHA_W,h};
}
#endif
#define FOLHA_RAIO_IL   36.0f
#define FOLHA_PAD_E     (folhaFone() ? 8.0f : 48.0f)  // da borda da folha ao cartao da linha
#define FOLHA_PAD_D     (folhaFone() ? 112.0f : 56.0f)
#define FOLHA_TXT       26.0f  // do cartao ao texto
// Player Sources uses plrilha. Browsing Sources slides from the right edge
// so a clock anchored on the left never covers the detail hero.
// folhaOY places content below the clock header; folhaBase ends the list.
static float folhaOY, folhaBase, folhaDica, folhaSala;
float (*stream_folha_sala_h)(void);
void (*stream_folha_sala_desenhar)(float x, float y, float w, float a);
// Tab change (add-on / filter tabs): the focus pill slides to the new tab and
// the list slides in with a fade, 200 ms ease-out. Time based, no extra pass.
#define FOLHA_TROCA_MS 200.0f
static int filtroVisto = -2, trocaDir;
static int abaAlvo;               // a aba que a pilula mostra; `filtro` so vira ela com a lista antiga fora
static float abaToque, abaSai;    // segundos desde o toque; 0..1 quanto a lista antiga ja saiu
#define FOLHA_ABA_SAI_MS 80.0f
static Uint32 trocaDesde;
static float abaAcesa = 1.0f;   // quanto a pilula da aba escolhida ja acendeu (testes)
// folhaRelogio is declared with folhaFone(); latched at opening, retained through closing.
static float folhaEntrada; // Visible-row stagger starts once the island fits.
#define FOLHA_ILHA_Y     ((modoPlayerF11() ? 31.0f : 48.0f) + folhaF10Y())   // plrilha.c: Y_TOPO
#define FOLHA_ILHA_CAB   64.0f   // plrilha.c: CAB_H (a linha da hora)
#define FOLHA_ILHA_BASE  (48.0f / gfx_escala_txt())   // margem de baixo = a de cima
#define FOLHA_ILHA_PAD   22.0f   // do cabecalho ao kicker, como os Episodios
// CABECALHO COMPACTO (dono, 06/10: "subir os botoes para o lado do titulo e
// as abas em cima, para o cabecalho nao ficar tao grande"). Tres faixas, de
// cima: a linha do kicker (contexto, ou a ajuda do botao em foco), a linha do
// titulo com TODOS os botoes a direita (nunca mais desce uma linha, ver
// medirCabecalho) e as abas de addon. A lista comeca logo abaixo das abas.
#define FOLHA_CAB_Y    100.0f  // topo dos botoes, centrados no titulo
#define FOLHA_ABAS_Y   (168.0f + (folhaFone() ? 64.0f : 0.0f))  // topo da faixa das abas; fone: chips ganham linha propria
#define FOLHA_ABAS_H    56.0f
#define FOLHA_ABA_H     44.0f  // a pilula de cada aba, dentro da faixa
#define FOLHA_TOPO     (FOLHA_ABAS_Y + FOLHA_ABAS_H + 24.0f + folhaOY + folhaDica + folhaSala)
static void medirCabecalho(void);
#define FOLHA_SRV_PE    84.0f
#define FOLHA_LINHA_H  112.0f  // linha sem marca e sem arquivo
#define FOLHA_MARCA_H   30.0f  // "SUA ESCOLHA ANTERIOR" / "REPRODUZINDO AGORA"
#define FOLHA_ARQ_H     34.0f  // nome do arquivo, so na linha em foco
#define FOLHA_FIT_H     32.0f  // StreamFit: evidencia da conexao, so na linha em foco
#define FOLHA_FAIXA_H   28.0f  // idiomas declarados pelo addon, antes de reproduzir
// Folha do VOD da guia (BUAiF, WrP0D): tudo no gap 2 da lista; o cabecalho de
// grupo pJx7I tem 14/20/6/20 em volta do corpo 22 (50 px) e a linha QuAs5 e
// fixa: 14 + titulo 27 + 4 + selos 19 + 4 + arquivo 19 + 14, e a marca 19 + 4.
#define FOLHA_LINHA_GAP  (modoVodCompacto() ? 2.0f : folhaDesktop() ? 18.0f : 4.0f)
#define FOLHA_SEC_H     (modoVodCompacto() ? 52.0f : folhaDesktop() || fonTv() ? 48.0f : 64.0f)  // cabecalho "4K  ULTRA HD ... 3 fontes"
#define FOLHA_SEC_GAP   (modoVodCompacto() ? 0.0f : fonTv() ? 4.0f : 26.0f)
#define VOD_LINHA_H     101.0f
#define VOD_MARCA_H     23.0f
#define FOLHA_RAIO      22.0f
#define FOLHA_ADDON_SELOS 36.0f
#define FOLHA_SELO_H    24.0f  // logos menores (dono, 02/10: "ficaram muito grande")
#define FOLHA_AUDIO_W  60.0f
#define FOLHA_AUDIO_N   8
#define FOLHA_AUDIO_BAR 4.0f
#define FOLHA_AUDIO_GAP 4.0f
// Canal 0..255 saturado: as tintas secundarias somam um degrau ao canal, e
// sobre realce escuro a principal ja e 255.
#define C8(v) ((v)>255?255:(v))

static Stream *lista;
static int n = 0;
// Workers publish source mutations; UI caches consume this revision.
static _Atomic unsigned folhaRevisao;
static _Atomic unsigned long long scanSelo;   // #705: epoca<<32|validade — declaracao adiantada
static void scanInvalidar(void);
static unsigned folhaDadosVersao;
static void folhaDados(void);
static int conferenciaPublicar(int i, unsigned geracao, int estado);
static float linhaTopo(int row);
static int cacheConfirmado(const Stream *s) {
  return fontefiltro_cache_estado(s->emCache,s->cacheNegado,s->foraCache,
                                  s->cacheNativo,s->urlP2P,s->naoVideo) ==
         FONTEFILTRO_CACHE_SIM;
}
static unsigned cacheEstado(const Stream *s) {
  return fontefiltro_cache_estado(s->emCache,s->cacheNegado,s->foraCache,
                                  s->cacheNativo,s->urlP2P,s->naoVideo);
}
// A preparação do Próximo resolve e renova sua própria cópia. O cache
// confirmado ali ainda não mudou os dados da lista que está na tela.
static void cacheConfirmarCopia(Stream *s) {
  s->emCache = 1;
  s->cacheNegado = 0;
  s->cacheNativo = 1;
}
static void cacheConfirmar(Stream *s) {
  cacheConfirmarCopia(s);
  atomic_fetch_add(&folhaRevisao, 1);
  scanInvalidar();   // #705: mutacao/configuracao invalida a varredura incremental
}
// ORDEM DE EXIBICAO (#221). `lista` so cresce no fim (stream_lista_acrescentar)
// e e por isso que os indices dela nao mudam com a busca em andamento: a
// verificacao, a fonte tocando, a preferida e as excluidas sao todas indices.
// O que a pessoa ve, e a ordem que o automatico usa para desempatar, e por
// `chave` = (addon << 16) | posicao dentro da resposta dele: a mesma ordem da
// lista inteira de antes, montada na ordem dos addons. `exib[k]` e o indice
// da k-esima na tela. Lista inteira (stream_definir_lista): chave = indice.
static unsigned *chave;
static int *exib;
// 1 when `chave` is (ordem + 1) << 16 | posicao (lista montada aos poucos);
// 0 when it is just the index (lista inteira).
static int chaveParcial;
// FONTE DO SERVIDOR PESSOAL (Jellyfin/Emby/Plex, servidores.h): decisao do
// dono D2 (06/10/2026) — a copia de casa vem SEMPRE primeiro, na folha e no
// automatico, sem teto de qualidade. Mesmo criterio de servidores_eh_fonte,
// aqui para streams.c nao depender do modulo dos servidores.
static int ehServidor(const Stream *s) {
  return !strncmp(s->bingeGroup, "jellyfin|", 9) || !strncmp(s->bingeGroup, "emby|", 5) ||
         !strncmp(s->bingeGroup, "plex|", 5);
}
static int metodoServidorIgual(const char *m, const char *nome) {
  size_t tam;
  if (!m) return 0;
  tam = strlen(nome);
  return !strncmp(m, nome, tam) && (m[tam] == 0 || m[tam] == '|');
}
#define ORD(k) (exib ? exib[k] : (k))
#define AUTO_EXCL_MAX 32
static int automaticasExcluidas[AUTO_EXCL_MAX];
static int nAutomaticasExcluidas;
static int trocaFarol = -1;           // troca pedida pelo Farol (so o fio principal)
// #409: so Android publica estas capacidades. -1 preserva LG/Tizen/host.
static int decoder4k[4] = { -1, -1, -1, -1 }; // HEVC, AVC, VP9, AV1
static int decoderFalhaAltura[4];             // apenas a lista atual
static int excedeDecoder(const Stream *s);
static int incompatRegra(const Stream *s);
static int incompatOculta(const Stream *s);
static _Atomic int incompatRevelada;
static _Atomic int incompatLiberadas;   // bit por regra (1 DV, 2 audio, 3 video): solta so nesta sessao
// "Mostrar todas" da folha vazia: os filtros gravados e o do Farol deixam de
// esconder fontes DESTE titulo, sem mudar o ajuste. Volta ao trocar de titulo
// ou ao mexer num filtro pela folha ou pelo Farol. O automatico continua respeitando os filtros.
static _Atomic int filtroRevelado;
static _Atomic int audioCap[5] = {-1,-1,-1,-1,-1}; // TrueHD, DTS core, DTS-HD, EAC3, AC3
#if defined(__EMSCRIPTEN__) && !defined(NV_VIDAA)
#include <emscripten.h>
#elif defined(NV_TPK)
#include "dts/dts_hls_tpk.h"
#elif defined(NV_WEBOS)
#include "webosver.h"
#include "dts/dts_playback.h"
#endif
static pthread_mutex_t autoExclTrava = PTHREAD_MUTEX_INITIALIZER;
// Trava entre a lista e os fios de verificacao (ver Lote, abaixo): a troca de
// lista e as leituras/escritas dos fios em `lista[]` passam por ela.
static pthread_mutex_t verTrava = PTHREAD_MUTEX_INITIALIZER;
// Sobe a cada lista nova, sob verTrava. A verificacao compara antes de gravar a
// url resolvida: indice de uma lista nao vale na seguinte (ver verificarUma).
static unsigned listaGeracao;
static void cancelarConferenciasSemTrava(void);
static void audioFiltroDescartar(void);
static int atual = -1, recarregar;
// A seleção e seu piso de qualidade mudam juntas sob verTrava. Nunca guardar
// ponteiros para lista, que pode crescer enquanto o worker procura outra rota.
static PlayContinuidade continuidade;
// O idioma veio da fonte anterior e a atual, aceita após um erro, declara outro.
static int audioHerdado;
static PlayContinuidade continuidadeDe(const Stream *s, const char *idioma);
static int avaliarTroca(int origem, int destino);
static int perdaNaRecuperacao(int origem, int destino);
// Outro corte nas filas do automatico: como manda o ajuste, sem veto (previas)
// ou sempre fora (o que sobra do mesmo corte).
enum { CORTE_AJUSTE, CORTE_SOLTO, CORTE_MESMO };
static int corteBarrado(int origem, int destino, int corte);
static int qualidadeDaRecuperacao(int i);
static int mantemAtual(int destino);
// Sob verTrava. A perda e contra a original; na rede lenta vale a que toca.
static int perdaRedeLenta(int perda, int i) {
  if (perda < 0) return perda;
  if (mantemAtual(i)) return FONTEFALHA_SEM_PERDA;
  return perda == FONTEFALHA_SEM_PERDA ? FONTEFALHA_MENOR : perda;
}
// Sob verTrava. Cabe na rede fraca sem trocar de versão nem perder o 5.1?
static int leveTeto, leveSurround;
static int ehLeve(int perda, int i);
static int trocaCurtaCompativel(int origem, int destino);
// Não classificar listas grandes nem cortar a fila da política na UI.
#define PREVIA_CURTA_MAX 64
static _Atomic int canalFolha;
static _Atomic int pedidoVod = 1;
static int filtrosVod(void) { return pedidoVod && !canalFolha; }
void stream_filtro_tipo(const char *tipo) {
  pedidoVod = nv_tipo_vod(tipo && tipo[0] ? tipo : "movie");
}
static unsigned recarregarFonteContexto;
static NvPerfilSessao recarregarFontePerfil;
static SDL_Keycode recarregarFonteConfirmacao;
static int recarregarFontePode(void) {
  return !canalFolha && recarregarFonteContexto &&
      nv_perfil_fonte_atual(recarregarFontePerfil) &&
      recarregarFonteContexto == player_recarregar_contexto();
}
static char contexto[320];
// AVISO na linha do contexto: frase inteira, sem nome na frente nem sufixos.
// 0 nao e; 1 posto; 2 ja aberto (a abertura seguinte o limpa).
static int folhaAviso;
// O ALVO DA LISTA — issue #101. Ver a nota longa em streams.h: `alvoPedido` e
// o carimbo do proximo pedido e `alvoLista` o da lista que esta em memoria.
// 64 e o mesmo tamanho que app.c usa para montar "tt1234567:99:99" e para os
// ids de canal do stalker/xtream, que sao os maiores que passam por aqui.
static char alvoPedido[64], alvoLista[64];
typedef struct { int t, e; } EpisodioFonte;
static EpisodioFonte episodioLista = {-1, 0}; // -1 = sem temporada, 0 = especiais

// Só um sufixo completo identifica temporada E episódio. Nunca inventar uma
// temporada para um absoluto de anime, nem tomar o ID do catálogo por ela.
static EpisodioFonte episodioDoAlvo(const char *id) {
  EpisodioFonte ep = {-1, 0};
  if (!id || !*id) return ep;
  const char *s = id + idbase_len(id);
  // Com dois campos não vazios e os dois separadores, até 9 dígitos por campo.
  if (idbase_sufixo_ep(s, 0) && isdigit((unsigned char)s[1]) && strlen(s) <= 12)
    idbase_episodio(id, &ep.t, &ep.e);
  return ep;
}

// Para vetar uma troca, a evidência precisa ser mais estrita que a heurística
// de partes_temporada_episodio. Só S01E02 ou 1x02 no arquivo real, nunca no
// nome do pacote, no diretório ou em números soltos. Episódio duplo é incerto.
static EpisodioFonte episodioDoArquivo(const Stream *s) {
  const EpisodioFonte incerto = {-1, 0};
  EpisodioFonte ep = incerto;
  if (!s->arquivoReal || !s->arquivo[0] || s->filtro.naoVod) return incerto;
  const char *nome = s->arquivo;
  for (const char *p = nome; *p; p++) if (*p == '/' || *p == '\\') nome = p + 1;
  for (const char *p = nome; *p; p++) {
    if (p > nome && isalnum((unsigned char)p[-1])) continue;
    int sx = *p == 's' || *p == 'S';
    const char *inicio = p + sx;
    if (!isdigit((unsigned char)*inicio)) continue;
    char *q;
    long t = strtol(inicio, &q, 10);
    if (q - inicio > 2 || tolower((unsigned char)*q) != (sx ? 'e' : 'x') ||
        !isdigit((unsigned char)q[1])) continue;
    inicio = q + 1;
    long e = strtol(inicio, &q, 10);
    if (!e || q - inicio > 4 || (!sx && (!t || q - inicio < 2))) continue;
    if (ep.t >= 0 || isalnum((unsigned char)*q)) return incerto;
    const char *prox = q + strspn(q, " ._-+&,");
    if ((*prox == 'E' || *prox == 'e') && isdigit((unsigned char)prox[1])) return incerto;
    if (isdigit((unsigned char)*prox) && strcspn(q, "-+&,") < (size_t)(prox - q) &&
        !isalnum((unsigned char)prox[strspn(prox, "0123456789")])) return incerto;
    ep = (EpisodioFonte){(int)t, (int)e};
    p = q - 1;
  }
  return ep;
}

static int episodiosDistintos(EpisodioFonte a, EpisodioFonte b) {
  return a.t >= 0 && b.t >= 0 && (a.t != b.t || a.e != b.e);
}
static int contradizAlvo(const Stream *s, EpisodioFonte alvo) {
  return alvo.t >= 0 && episodiosDistintos(alvo, episodioDoArquivo(s));
}
static int indicesDoPacoteDistintos(const Stream *a, const Stream *b) {
  return a->fileIdx >= 0 && b->fileIdx >= 0 && a->fileIdx != b->fileIdx &&
         a->infoHash[0] && !strcasecmp(a->infoHash, b->infoHash);
}
static pthread_mutex_t fitMetaTrava = PTHREAD_MUTEX_INITIALIZER;
// RUNTIME PER EXACT TARGET (F03). A few recent targets, each with its two
// provenances kept apart: metadata (TMDB/Cinemeta/addon runtime) and the
// player's real media duration. Media beats metadata of the same target; a
// target never inherits another's runtime. Different producers (the detail's
// TMDB sheet, the player) may report for different targets at once, which is
// why a single slot would lose data.
#define FIT_DUR_SLOTS 8
typedef struct { char alvo[64]; double metaSeg, midiaSeg; unsigned uso; } FitDur;
static FitDur fitDur[FIT_DUR_SLOTS];
static unsigned fitDurUso;
static double (*fitMetaFonte)(const char *alvo);
static char fitFotoAlvo[64];
static double fitFotoSeg;
static StreamfitDuracao fitFotoOrigem;
static StreamfitFoto fitFoto;
static StreamfitResultado *fitResultados;
static unsigned char *fitClasses;
static int fitCap, fitN;
static int aberta;

void stream_fit_duracao(const char *alvo, double seg, StreamfitDuracao origem) {
  FitDur *d = NULL, *velho = &fitDur[0];
  if (!alvo || !*alvo || strlen(alvo) >= sizeof fitDur[0].alvo) return;
  if (!isfinite(seg) || seg < 1 || seg > 86400) seg = 0;
  pthread_mutex_lock(&fitMetaTrava);
  for (int i = 0; i < FIT_DUR_SLOTS; i++) {
    if (!strcmp(fitDur[i].alvo, alvo)) { d = &fitDur[i]; break; }
    if (!fitDur[i].alvo[0]) { if (velho->alvo[0]) velho = &fitDur[i]; }
    else if (velho->alvo[0] && fitDur[i].uso < velho->uso) velho = &fitDur[i];
  }
  if (!d && seg > 0 && origem != SF_DUR_DESCONHECIDA) {
    d = velho; memset(d, 0, sizeof *d);
    snprintf(d->alvo, sizeof d->alvo, "%s", alvo);
  }
  if (d) {
    // Zero clears only the provenance it names; unknown clears both.
    if (origem == SF_DUR_MEDIA) d->midiaSeg = seg;
    else if (origem == SF_DUR_METADATA) d->metaSeg = seg;
    else d->midiaSeg = d->metaSeg = 0;
    d->uso = ++fitDurUso;
    if (!d->midiaSeg && !d->metaSeg) d->alvo[0] = 0;
  }
  pthread_mutex_unlock(&fitMetaTrava);
}
void stream_fit_fonte_metadados(double (*fonte)(const char *alvo)) { fitMetaFonte = fonte; }

static void fitAbrir(void) {
  double meta = 0, midia = 0;
  streamfit_foto(&fitFoto, streamfit_agora_ms());
  snprintf(fitFotoAlvo, sizeof fitFotoAlvo, "%s", alvoPedido);
  pthread_mutex_lock(&fitMetaTrava);
  if (fitFotoAlvo[0])
    for (int i = 0; i < FIT_DUR_SLOTS; i++)
      if (!strcmp(fitDur[i].alvo, fitFotoAlvo)) { meta = fitDur[i].metaSeg; midia = fitDur[i].midiaSeg; break; }
  pthread_mutex_unlock(&fitMetaTrava);
  // The catalog lookup runs on the UI thread (the sheet opens there) and only
  // answers for this exact target; a mismatch answers 0.
  if (!midia && !meta && fitFotoAlvo[0] && fitMetaFonte) {
    double v = fitMetaFonte(fitFotoAlvo);
    meta = isfinite(v) && v >= 1 && v <= 86400 ? v : 0;
  }
  fitFotoSeg = midia ? midia : meta;
  fitFotoOrigem = midia ? SF_DUR_MEDIA : meta ? SF_DUR_METADATA : SF_DUR_DESCONHECIDA;
  fitN = 0;
  atomic_fetch_add(&folhaRevisao, 1);
  scanInvalidar();   // #705: mutacao/configuracao invalida a varredura incremental
}

// Cache by stable raw index, not display position. URL resolution and new
// measurements while open do not reclassify an existing card. New arrivals
// use the same frozen host/network/runtime evidence as the initial cards.
static void fitAtualizar(void) {
  if (n > fitCap) {
    int cap = n + 32;
    StreamfitResultado *r = realloc(fitResultados, (size_t)cap * sizeof *r);
    unsigned char *c = realloc(fitClasses, (size_t)cap);
    if (r) fitResultados = r;
    if (c) fitClasses = c;
    if (!r || !c) return;
    fitCap = cap;
  }
  while (fitN < n && fitN < fitCap) {
    Stream *s = &lista[fitN];
    // A new title must never inherit the previous title's frozen runtime.
    double seg = !strcmp(alvoLista, fitFotoAlvo) ? fitFotoSeg : 0;
    fitClasses[fitN] = (unsigned char)streamfit_classificar(&fitFoto, s->url,
                                      s->tamanhoBytes, seg, &fitResultados[fitN]);
    fitN++;
  }
}

StreamfitClasse stream_fit_folha_estado(int indice, StreamfitResultado *saida) {
  StreamfitResultado r = {0};
  if (aberta && indice >= 0 && indice < fitN && indice < n) r = fitResultados[indice];
  if (saida) *saida = r;
  return r.classe;
}
// Platforms whose network epoch can become known (redemarca fed by the
// Android ConnectivityManager monitor). Tests may force it.
#ifndef STREAMFIT_REDE_EXISTE
#ifdef NV_ANDROID
#define STREAMFIT_REDE_EXISTE 1
#else
#define STREAMFIT_REDE_EXISTE 0
#endif
#endif
static int fitPesada(int i) { return i >= 0 && i < fitN && fitClasses && fitClasses[i] == SF_PESADA; }
static void fitMbps(char *dst, size_t n, double kbps) {
  vazao_fmt_mbps(dst, n, kbps > 2e9 ? 2000000000 : (int)(kbps + .5), '.');
  plrui_decimal(dst);
}
// As duas linhas de uma medida REAL (razao SF_BITRATE_ESTIMADO): de onde veio o
// numero, a idade, a velocidade sustentada do host e a demanda estimada.
static void fitLinhasDe(const StreamfitResultado *rp, char *l1, size_t n1, char *l2, size_t n2) {
  const StreamfitResultado r = *rp;
  char idade[48], sust[64], nec[24], orc[24], mb[24];
  unsigned long min = (unsigned long)(r.idadeMs / 60000u);
  if (min < 1) snprintf(idade, sizeof idade, "%s", i18n("agora"));
  else if (min < 60) snprintf(idade, sizeof idade, i18n("há %d min"), (int)min);
  else snprintf(idade, sizeof idade, i18n("há %d h"), (int)(min / 60));
  fitMbps(mb, sizeof mb, r.sustentadoKbps);
  snprintf(sust, sizeof sust, i18n("%s Mbps sustentados"), mb);
  snprintf(l1, n1, "%s · %s · %s",
           i18n(r.origem == SF_ORIGEM_PASSIVA ? "Reprodução recente" : "Diagnóstico"), idade, sust);
  fitMbps(nec, sizeof nec, r.necessarioKbps);
  fitMbps(orc, sizeof orc, r.otimoKbps);
  if (l2 && n2) snprintf(l2, n2, i18n("precisa ~%s de %s Mbps disponíveis"), nec, orc);
}
// THE FOCUSED ROW'S CONNECTION LINES (F03). Only real evidence is spelled
// out: where the number came from and how old it is, the sustained speed of
// THIS source's host, then the estimated average demand against the budget.
// Every unknown case says so on one line, with the reason. `l2` may be NULL.
// Returns the frozen class of raw index `i`.
static StreamfitClasse fitTexto2(int i, char *l1, size_t n1, char *l2, size_t n2) {
  StreamfitResultado r;
  StreamfitClasse c = stream_fit_folha_estado(i, &r);
  if (l2 && n2) l2[0] = 0;
  if (r.razao == SF_BITRATE_ESTIMADO) {
    fitLinhasDe(&r, l1, n1, l2, n2);
    return c;
  }
  switch (r.razao) {
    case SF_SEM_REDE:
      // Only a platform with a network epoch source (Android) can ever have
      // data here. LG, Samsung TPK/WGT and desktop never do: no line at all,
      // instead of a permanent "no data" on every focused row.
      if (STREAMFIT_REDE_EXISTE) snprintf(l1, n1, "%s", i18n("Conexão: sem dados desta rede"));
      else if (n1) l1[0] = 0;
      break;
    case SF_SEM_TAMANHO:
      if (ehServidor(&lista[i]) && lista[i].tamanhoMB > 0) { if (n1) l1[0] = 0; }
      else snprintf(l1, n1, "%s", i18n("Conexão: tamanho do arquivo não informado"));
      break;
    case SF_SEM_DURACAO: snprintf(l1, n1, "%s", i18n("Conexão: duração do título desconhecida")); break;
    case SF_SEM_HOST:    snprintf(l1, n1, "%s", i18n("Conexão: servidor só conhecido ao tocar")); break;
    default:             snprintf(l1, n1, "%s", i18n("Conexão: servidor ainda não medido")); break;
  }
  return c;
}
// One-line form (tests and logs); the sheet draws the two lines itself.
__attribute__((unused)) static StreamfitClasse fitTexto(int i, char *dst, size_t n) {
  char l2[128];
  StreamfitClasse c = fitTexto2(i, dst, n, l2, sizeof l2);
  if (l2[0]) { size_t k = strlen(dst); snprintf(dst + k, n - k, " · %s", l2); }
  return c;
}
// Lines the focused row opens for it: two with evidence, one when unknown.
// Frozen with the snapshot, so a row never changes height while open.
static int fitLinhas(int i) {
  StreamfitResultado r;
  stream_fit_folha_estado(i, &r);
  if (r.razao == SF_SEM_REDE && !STREAMFIT_REDE_EXISTE) return 0;
  return r.razao == SF_BITRATE_ESTIMADO ? 2 : 1;
}
void stream_definir_alvo(const char *id) {
  if (strcmp(alvoPedido, id ? id : "")) { incompatRevelada = incompatLiberadas = filtroRevelado = 0; atomic_fetch_add(&folhaRevisao, 1); }
  scanInvalidar();   // #705: mutacao/configuracao invalida a varredura incremental
  snprintf(alvoPedido, sizeof alvoPedido, "%s", id ? id : "");
  audioext_alvo(alvoPedido);
}
int stream_lista_do_alvo(const char *id) {
  if (!id || !*id || !alvoLista[0] || n < 1) return 0;
  return !strcmp(alvoLista, id);
}
static Stream contextoGuardado;
void stream_contexto_guardado(const Stream *s) {
  if (s) contextoGuardado = *s;
  else memset(&contextoGuardado, 0, sizeof contextoGuardado);
}
static void definirAtual(int i, int automatica) {
  pthread_mutex_lock(&verTrava);
  int mesma = i == atual;
  atual = i >= 0 && i < n ? i : -1;
  const char *idioma = automatica && continuidade.corte ? continuidade.idioma : ling_audio_preferido();
  PlayContinuidade nova = continuidadeDe(atual >= 0 ? &lista[atual] : NULL, idioma);
  continuidade = automatica && nova.corte ? playcontinuidade_reter(continuidade, nova) : nova;
  if (!automatica || !mesma)
    audioHerdado = nova.audio == PLAY_AUDIO_OUTRO && continuidade.audio == PLAY_AUDIO_PRESENTE;
  pthread_mutex_unlock(&verTrava);
  // An explicit normal selection must not inherit an older saved source.
  if (atual >= 0) stream_contexto_guardado(NULL);
}
void stream_definir_atual(int i) { definirAtual(i, 0); }
void stream_definir_atual_automatico(int i) { definirAtual(i, 1); }
void stream_continuidade_audio(const char *idioma, int escolhidaAgora) {
  if (!ling_tem_nome(idioma)) return;
  pthread_mutex_lock(&verTrava);
  if (atual >= 0 && atual < n && continuidade.corte) {
    // Uma escolha feita sobre as faixas do player comprova o idioma mesmo
    // sem metadados do add-on. Uma lembrança de outro episódio precisa
    // estar declarada nesta fonte antes de substituir a preferência.
    if (escolhidaAgora || stream_audio_tem(&lista[atual], idioma)) {
      snprintf(continuidade.idioma, sizeof continuidade.idioma, "%s", idioma);
      continuidade.audio = PLAY_AUDIO_PRESENTE;
      audioHerdado = 0;
    }
  }
  pthread_mutex_unlock(&verTrava);
}
int stream_lista_do_alvo_atual(void) { return alvoPedido[0] && stream_lista_do_alvo(alvoPedido); }
int stream_atual(void) { return atual; }
const Stream *stream_fonte_reproducao(const char *url, const char *cabecalhos) {
  const Stream *selected = stream_item(atual);
  const char *enabled = getenv("NUVIO_SAVED_SOURCE_CONTEXT");
  if (selected) return selected; // normal selection is unchanged
  if (enabled && !strcmp(enabled, "0")) return NULL;
  if (!url || !url[0] || !contextoGuardado.url[0] || strcmp(url, contextoGuardado.url)) return NULL;
  if (strcmp(cabecalhos ? cabecalhos : "", contextoGuardado.cabecalhos)) return NULL;
  return &contextoGuardado;
}

// A FONTE QUE A PESSOA JA TINHA ESCOLHIDO neste titulo, quando ela existe
// nesta lista. Quem a encontra e fontepref.c (a regra de igualdade mora la);
// aqui ela e so um indice que entra NA FRENTE da fila de verificacao.
//
// Por que um indice guardado e nao um parametro de stream_primeira_boa: a
// verificacao roda em fio proprio, disparada por app.c com a lista ja pronta,
// e acrescentar parametro obrigaria o fio a carregar o id do titulo — que ele
// nao tem e nao deveria precisar ter.
static int preferida = -1;
void stream_preferir(int i) { preferida = (i >= 0 && i < n) ? i : -1; }
int stream_preferida(void) { return preferida; }
static int automaticaExcluidaSemTrava(int indice) {
  int i;
  for (i = 0; i < nAutomaticasExcluidas; i++)
    if (automaticasExcluidas[i] == indice) return 1;
  return 0;
}
static int automaticaExcluida(int indice) {
  int resultado;
  pthread_mutex_lock(&autoExclTrava);
  resultado = automaticaExcluidaSemTrava(indice);
  pthread_mutex_unlock(&autoExclTrava);
  return resultado;
}
int stream_automatico_excluida(int indice) { return automaticaExcluida(indice); }
static int ehInformativa(const Stream *s) {
  // `naoVideo`: a sonda ja viu a URL responder pagina; o nome (naovideo_nome)
  // pega a linha de aviso antes de qualquer pedido.
  return s->naoVideo || naovideo_nome(s->rotulo, s->descricao, s->altura, s->tamanhoMB);
}
void stream_filtro_dados(const Stream *s, FonteFiltroDados *dados) {
  if (!dados) return;
  if (!s) { memset(dados, 0, sizeof *dados); return; }
  if (s->filtroLido) *dados = s->filtro;
  else {
    char texto[sizeof s->rotulo + sizeof s->descricao + 2], resolucao[24] = "";
    snprintf(texto, sizeof texto, "%s\n%s", s->rotulo, s->descricao);
    if (s->altura > 0) snprintf(resolucao, sizeof resolucao, "%dp", s->altura);
    FonteFiltroEntrada entrada = {0};
    entrada.resolucao = resolucao; entrada.filename = s->arquivo; entrada.texto = texto;
    entrada.tamanhoBytes = s->tamanhoBytes;
    if (!entrada.tamanhoBytes && s->tamanhoMB > 0)
      entrada.tamanhoBytes = (uint64_t)s->tamanhoMB > UINT64_MAX / UINT64_C(1048576)
                          ? UINT64_MAX : (uint64_t)s->tamanhoMB * UINT64_C(1048576);
    int naoVod = s->filtro.naoVod;
    fontefiltro_classificar(&entrada, dados);
    dados->naoVod = naoVod;
  }
  // Pode mudar depois do parse quando o resolvedor nativo confirma ou nega.
  // Nunca conservar no cache de metadados uma disponibilidade antiga.
  dados->cache = cacheEstado(s);
}
static void filtroCompletar(Stream *s) {
  if (!s->filtroLido) { stream_filtro_dados(s, &s->filtro); s->filtroLido = 1; }
}
static void filtroEscopo(Stream *s) {
  s->filtro.naoVod = !filtrosVod() || fontefalha_addon_ao_vivo(s->addonChave);
}
void stream_filtro_atualizar(void) {
  pthread_mutex_lock(&verTrava);
  filtroRevelado = 0;
  for (int i = 0; i < n; i++) filtroEscopo(&lista[i]);
  atomic_fetch_add(&folhaRevisao, 1);
  scanInvalidar();   // #705: mutacao/configuracao invalida a varredura incremental
  pthread_mutex_unlock(&verTrava);
}
// Filtro TEMPORARIO desta reproducao (acoes de fonte do Farol, farolacao_fonte.c):
// soma-se ao persistente, nunca o substitui nem o grava, e some com a lista.
static int filtroTempPermite(const Stream *s) {
  FonteFiltroConfig temp; FonteFiltroDados dados;
  if (!farolacao_fonte_filtro_temporario || !farolacao_fonte_filtro_temporario(&temp)) return 1;
  stream_filtro_dados(s, &dados);
  return fontefiltro_permite(&temp, &dados);
}
int stream_filtro_permite(const Stream *s) {
  if (!s) return 0;
  if (!filtroTempPermite(s)) return 0;
  if (!fontefalha_filtro_ativo()) return 1;
  FonteFiltroConfig cfg; FonteFiltroDados dados;
  fontefalha_filtro(&cfg); stream_filtro_dados(s, &dados);
  return fontefiltro_permite(&cfg, &dados);
}
// A mesma pergunta para a LISTA e para a escolha a dedo nela.
static int filtroDaListaPermite(const Stream *s) { return s && (filtroRevelado || stream_filtro_permite(s)); }
static int filtroPermiteStream(const FonteFiltroConfig *cfg, const Stream *s) {
  FonteFiltroDados dados;
  stream_filtro_dados(s, &dados);
  return fontefiltro_permite(cfg, &dados) && filtroTempPermite(s);
}
// A sessao de falha herda o filtro temporario (ou o perde, se ele acabou).
static void sessaoFiltroTemporario(FonteFalhaSessao *sessao) {
  FonteFiltroConfig temp;
  fontefalha_sessao_filtro_temporario(
      sessao, (farolacao_fonte_filtro_temporario && farolacao_fonte_filtro_temporario(&temp)) ? &temp : NULL);
}
int stream_filtro_bloqueou(void) {
  FonteFiltroConfig temp;
  int ativoPersist = fontefalha_filtro_ativo();
  int ativoTemp = farolacao_fonte_filtro_temporario && farolacao_fonte_filtro_temporario(&temp);
  if (!ativoPersist && !ativoTemp) return 0;
  FonteFiltroConfig cfg;
  if (ativoPersist) fontefalha_filtro(&cfg);
  pthread_mutex_lock(&verTrava);
  int bloqueou = n > 0;
  for (int i = 0; i < n && bloqueou; i++)
    if (ativoPersist ? filtroPermiteStream(&cfg, &lista[i]) : filtroTempPermite(&lista[i]))
      bloqueou = 0;
  pthread_mutex_unlock(&verTrava);
  return bloqueou;
}
// Fora do automatico: ja descartada nesta sessao OU linha de aviso/placeholder do
// addon ("Meteor - Not configured", "Embed69 - {}", "... error"). Esses so ficam
// na folha manual (#284: 75% Android / 60% Samsung / 41% LG falham quando o
// automatico os escolhe, contra 6/14/9% das fontes com resolucao).
// Por que a fonte sai do automatico (0 = fica), na ordem em que o teste corre.
enum { MOT_FICA, MOT_EXCLUIDA, MOT_FILTRO, MOT_FORA_CACHE, MOT_INFORMATIVA, MOT_DECODER, MOT_MORTA, MOT_N };
// OUT OF CACHE FOR AUTO-PLAY. A link-less torrent the ADDON alone called not
// cached stays in: with a debrid key it goes to the cache-only resolve, which
// asks the service and never starts a download (LG log 27/11/2026: AIO marked
// all 198 not cached and auto-play said "no source works"; NuvioTVSmart asks
// TorBox instead). Only the debrid's own "no" (foraDebrid) keeps it out. A
// direct link the addon calls not cached stays out: opening it starts the
// download.
static int foraCacheNoAuto(const Stream *s) {
  if (!s->foraCache) return 0;
  if (s->url[0] || !s->infoHash[0] || s->foraDebrid) return 1;
  // Real-Debrid has no read-only cache question: its resolve adds the magnet
  // and leaves a not-ready torrent downloading in the account. With it active
  // (it is asked first) the add-on's "not cached" keeps the source out.
  return !debrid_ativo() || debrid_servico_disponivel(DEBRID_RD);
}
static int motivoForaDoAuto(int i, const FonteFiltroConfig *filtro) {
  if (automaticaExcluida(i) ||
      (farolacao_fonte_abandonada && farolacao_fonte_abandonada(listaGeracao, i)))
    return MOT_EXCLUIDA;
  if (i < 0 || i >= n) return MOT_FICA;
  if (!canalFolha && (filtro ? !filtroPermiteStream(filtro, &lista[i]) : !stream_filtro_permite(&lista[i]))) return MOT_FILTRO;
  if (stream_nzb_pendente(&lista[i]) ||
      (!lista[i].filtro.naoVod && foraCacheNoAuto(&lista[i]))) return MOT_FORA_CACHE;
  if (ehInformativa(&lista[i])) return MOT_INFORMATIVA;
  if (incompatOculta(&lista[i]) || excedeDecoder(&lista[i])) return MOT_DECODER;
  if (fontesmortas_idade(&lista[i]) >= 0) return MOT_MORTA;
  if (contradizAlvo(&lista[i], episodioLista)) return MOT_EXCLUIDA;
  return MOT_FICA;
}
static int foraDoAutoComFiltro(int i, const FonteFiltroConfig *filtro) { return motivoForaDoAuto(i, filtro) != MOT_FICA; }
static int foraDoAuto(int i) { return foraDoAutoComFiltro(i, NULL); }
int stream_automatico_disponivel(int indice) { return indice >= 0 && indice < n && !foraDoAuto(indice); }
long stream_vod_falhou_ha(int indice) { return indice >= 0 && indice < n ? fontesmortas_idade(&lista[indice]) : -1; }
void stream_vod_falhou(int indice) {
  if (indice >= 0 && indice < n) { fontesmortas_marcar(&lista[indice]); stream_automatico_excluir(indice); }
}
#if NV_PROVA_RECENTE
// PROVA RECENTE: a fonte acabou de tocar o titulo (stream_vod_tocou: >= 2 s
// reais, fora de clipe de aviso). Voltar a pagina refazia a mesma sonda antes de
// preparar o video. So a sonda e dispensada: ordem, filtros, escolha manual e
// exclusoes decidem como sempre, e um link que morreu nesse meio falha na
// propria abertura. Os 60 s contam da ultima vez em que ela foi vista tocando.
// Lista nova, outro perfil ou qualquer falha encerram a prova.
#define TOCOU_AGORA_VALE_MS 60000u
static struct { char url[NV_MEDIA_URL_MAX]; unsigned geracao; uint64_t sessao; Uint32 em; } tocouAgora;
static _Atomic int tocouAgoraIndice = -1;   // atomico: a exclusao apaga a prova sem pedir verTrava
// Sob verTrava.
static int tocouAgoraVale(const char *url, unsigned geracao, uint64_t sessao) {
  return url && *url && atomic_load(&tocouAgoraIndice) >= 0 && tocouAgora.geracao == geracao && tocouAgora.sessao == sessao &&
         SDL_GetTicks() - tocouAgora.em <= TOCOU_AGORA_VALE_MS && !strcmp(tocouAgora.url, url);
}
static int tocouAgoraConfere(const char *url, unsigned geracao, uint64_t sessao) {
  pthread_mutex_lock(&verTrava);
  int vale = tocouAgoraVale(url, geracao, sessao);
  pthread_mutex_unlock(&verTrava);
  return vale;
}
void stream_prova_esquecer(void) { atomic_store(&tocouAgoraIndice, -1); }
// So prolonga a prova que ainda vale: falha, lista nova e outro perfil nao voltam.
void stream_prova_renovar(int indice) {
  pthread_mutex_lock(&verTrava);
  if (indice >= 0 && indice < n && atomic_load(&tocouAgoraIndice) == indice &&
      tocouAgora.geracao == listaGeracao && tocouAgora.sessao == nv_perfil_sessao_ler() &&
      !strcmp(tocouAgora.url, lista[indice].url)) tocouAgora.em = SDL_GetTicks();
  pthread_mutex_unlock(&verTrava);
}
#endif
void stream_vod_tocou(int indice) {
  atomic_fetch_add(&folhaRevisao, 1);
  scanInvalidar();   // #705: mutacao/configuracao invalida a varredura incremental
  if (indice >= 0 && indice < n) {
    fontesmortas_limpar(&lista[indice]);
    conferenciaPublicar(indice, stream_lista_geracao(), FA_OK);
#if NV_PROVA_RECENTE
    pthread_mutex_lock(&verTrava);
    snprintf(tocouAgora.url, sizeof tocouAgora.url, "%s", lista[indice].url);
    tocouAgora.geracao = listaGeracao; tocouAgora.sessao = nv_perfil_sessao_ler();
    tocouAgora.em = SDL_GetTicks();
    atomic_store(&tocouAgoraIndice, indice);
    pthread_mutex_unlock(&verTrava);
#endif
  }
}
void stream_automatico_readmitir(int indice) {
  pthread_mutex_lock(&autoExclTrava);
  for (int pos = 0; pos < nAutomaticasExcluidas; pos++) {
    if (automaticasExcluidas[pos] != indice) continue;
    automaticasExcluidas[pos] = automaticasExcluidas[--nAutomaticasExcluidas];
    atomic_fetch_add(&folhaRevisao, 1);
    scanInvalidar();
    break;
  }
  pthread_mutex_unlock(&autoExclTrava);
}
int stream_automatico_excluir(int indice) {
  int resultado = 0;
#if NV_PROVA_RECENTE
  int provada = indice;
  if (indice >= 0) atomic_compare_exchange_strong(&tocouAgoraIndice, &provada, -1);
#endif
  pthread_mutex_lock(&autoExclTrava);
  if (indice >= 0 && indice < n && !automaticaExcluidaSemTrava(indice) &&
      nAutomaticasExcluidas < AUTO_EXCL_MAX) {
    automaticasExcluidas[nAutomaticasExcluidas++] = indice;
    resultado = 1;
    atomic_fetch_add(&folhaRevisao, 1);
    scanInvalidar();   // #705: mutacao/configuracao invalida a varredura incremental
  }
  pthread_mutex_unlock(&autoExclTrava);
  return resultado;
}
static int automaticoReincluir(int indice) {
  int resultado = 0;
  pthread_mutex_lock(&autoExclTrava);
  for (int i = 0; i < nAutomaticasExcluidas; i++) if (automaticasExcluidas[i] == indice) {
    automaticasExcluidas[i] = automaticasExcluidas[--nAutomaticasExcluidas];
    atomic_fetch_add(&folhaRevisao, 1);
    scanInvalidar();
    resultado = 1;
    break;
  }
  pthread_mutex_unlock(&autoExclTrava);
  return resultado;
}
// IRMAS DE UMA FONTE QUE O PLAYER NAO CONSEGUIU ABRIR. Nos logs do .tpk 1.6.0
// (10384, 10406, 10414, 10417) o automatico escolhia "4KHDHub 4K", o player
// dava ConnectionFailed, e as duas tentativas seguintes eram OUTROS links
// "4KHDHub 4K" do mesmo addon — que falhavam igual, e as tres vagas acabavam
// sem nunca chegar a outro provedor. Irma = mesmo addon e mesmo rotulo.
//
// SO EXCLUI SE SOBRAR OUTRA CANDIDATA. Com um addon so (Torrentio + debrid,
// onde todo link tem o mesmo nome) tirar as irmas zeraria a fila na primeira
// falha; ai fica o comportamento antigo, uma de cada vez.
// Devolve quantas sairam alem da propria.
static int mesmoAddon(const Stream *a, const Stream *b) {
  if (a->addonChave[0] || b->addonChave[0])
    return !strcmp(a->addonChave, b->addonChave);
  return !strcmp(a->provedor, b->provedor);
}
// Native routes identify the service explicitly; add-on labels identify
// their own debrid routes. Unknown labels stay scoped to that add-on.
static int debridDaFonte(const Stream *s) {
  if (s->debridServico > 0) return s->debridServico - 1;
  const char *tags[] = {"[RD", "[TB", "[PM", "[AD"};
  const char *names[] = {"Real-Debrid", "TorBox", "Premiumize", "AllDebrid"};
  for (int i = 0; i < DEBRID_N; i++)
    if (nv_res_tem(s->rotulo, tags[i]) || nv_res_tem(s->rotulo, names[i])) return i;
  return -1;
}
int stream_automatico_excluir_aviso(int indice) {
  int k = 0;
  pthread_mutex_lock(&verTrava);
  if (indice >= 0 && indice < n) {
    const Stream *s = &lista[indice];
    int servico = debridDaFonte(s);
    for (int i = 0; i < n; i++) {
      const Stream *outra = &lista[i];
      int mesma = s->debridServico > 0
          ? outra->debridServico == s->debridServico
          : !outra->debridServico && mesmoAddon(s, outra) && debridDaFonte(outra) == servico;
      if (mesma) k += stream_automatico_excluir(i);
    }
  }
  pthread_mutex_unlock(&verTrava);
  return k;
}
static int irma(int i, int indice) {
  return i != indice && mesmoAddon(&lista[i], &lista[indice]) &&
         !strcmp(lista[i].rotulo, lista[indice].rotulo);
}
int stream_automatico_excluir_irmas(int indice) {
  int i, k = 0, sobra = 0;
  pthread_mutex_lock(&verTrava);
  if (indice < 0 || indice >= n) { pthread_mutex_unlock(&verTrava); return 0; }
  for (i = 0; i < n && !sobra; i++)
    if (i != indice && !irma(i, indice) && !automaticaExcluida(i)) sobra = 1;
  if (sobra)
    for (i = 0; i < n; i++)
      if (irma(i, indice) && stream_automatico_excluir(i)) k++;
  pthread_mutex_unlock(&verTrava);
  return k;
}
void stream_folha_contexto(const char *s) { folhaAviso = 0; snprintf(contexto, sizeof contexto, "%s", s ? s : ""); }
static int aberta;
// Com a folha ja aberta, esta e a abertura do aviso.
void stream_folha_aviso(const char *s) { stream_folha_contexto(s); folhaAviso = contexto[0] ? 1 + !!aberta : 0; }
int stream_folha_recarregar(void) { int r = recarregar; recarregar = 0; return r; }

static int aberta = 0, foco = 0, escolha = -1;
static int canaisFolha;
static float alturaSalaAtual(void) {
  if (stream_folha_sala_h) return stream_folha_sala_h();
  if (f10_streams_sala_bloco_h) return f10_streams_sala_bloco_h();
  return 0.0f;
}
static F10Surface f10SurfM1d;
static int f10SurfM1dArmed = 0;
static int f10SurfM1dEraAberta = 0;
static Uint32 f10SurfM1dAgora = 0;
static void f10SalaFecharM1d(Uint32 agora) {
  if (!f10SurfM1dEraAberta) return;
  f10SurfM1dEraAberta = 0;
  f10SurfM1dArmed = 0;
  if (f10SurfM1d.active) {
    f10_surf_close(&f10SurfM1d, (uint64_t)agora, ajustes_animacoes_reduzidas());
  }
  if (f10_streams_sala_retornar_foco) f10_streams_sala_retornar_foco();
}
// F05 V-19 (VM13 q8nrlH): a folha aberta pelo VOD da guia usa a geometria da
// lib BUAiF (760 px, lista de 680, x1112 y31) sem o bloco da sala, e curvas
// proprias no lugar da mola: entra em 240 ms cubic-bezier(.22,1,.36,1), sai em
// 180 ms cubic-bezier(.4,0,1,1), e no Reduzido so cruza a opacidade em 120 ms
// em x1112. Interromper parte do ponto atual (sem salto). O veu do palco e o
// contexto sao da guia (guiav5ui.c), que nao recebe o veu uniforme daqui.
static int folhaVod;
static char vodComplemento[64];
static float vodPos = 1.0f, vodDe, vodPara = -1.0f;
static int vodReduzido;
static Uint32 vodDesde;
static float vodRolAlvo;
// Presenca de cada linha da folha VOD: a que nao cabe inteira na area apaga.
#define VOD_BORDA_MAX 512
static float vodBorda[VOD_BORDA_MAX];
static int vodBordaPronta;
static int modoVodGuia(void) { return folhaVod; }
void stream_folha_vod(int sim, const char *complemento) {
  // As alturas e a ordem da lista mudam com o modo (linha QuAs5 fixa,
  // promovida no proprio grupo): o cache da montagem nao vale mais.
  if (folhaVod != (sim ? 1 : 0)) atomic_fetch_add(&folhaRevisao, 1);
  folhaVod = sim ? 1 : 0;
  if (folhaVod) { vodPara = -1.0f; vodRolAlvo = 0.0f; vodBordaPronta = 0; }
  snprintf(vodComplemento, sizeof vodComplemento, "%s", sim && complemento ? complemento : "");
}
int stream_folha_vod_ativa(void) { return folhaVod; }
static float vodBezier(float t, float x1, float y1, float x2, float y2) {
  if (t <= 0.0f) return 0.0f;
  if (t >= 1.0f) return 1.0f;
  float lo = 0.0f, hi = 1.0f, s = t;
  for (int i = 0; i < 24; i++) {
    s = (lo + hi) * 0.5f;
    float u = 1.0f - s, x = 3.0f * u * u * s * x1 + 3.0f * u * s * s * x2 + s * s * s;
    if (x < t) lo = s; else hi = s;
  }
  float u = 1.0f - s;
  return 3.0f * u * u * s * y1 + 3.0f * u * s * s * y2 + s * s * s;
}
static float anim;
static void vodPasso(Uint32 agora) {
  float alvo = aberta ? 1.0f : 0.0f;
  int red = ajustes_animacoes_reduzidas() ? 1 : 0;
  if (alvo != vodPara || red != vodReduzido) { vodDe = anim; vodPara = alvo; vodDesde = agora; vodReduzido = red; }
  float ms = red ? 120.0f : (alvo > 0.5f ? 240.0f : 180.0f);
  float t = anim_clamp((float)(Uint32)(agora - vodDesde) / ms, 0.0f, 1.0f);
  float e = red ? t : (alvo > 0.5f ? vodBezier(t, 0.22f, 1.0f, 0.36f, 1.0f) : vodBezier(t, 0.4f, 0.0f, 1.0f, 1.0f));
  anim = vodDe + (alvo - vodDe) * e;
  vodPos = red ? 1.0f : anim;
}
static int modoSalaF10(void) {
  return ((alturaSalaAtual() > 0.0f && !(player_aberto() && player_osd_novo())) || modoVodGuia()) && !folhaDesktop() && !folhaFone() && !canaisFolha && !folhaRelogio;
}
static int modoFolhaVod(void) {
  return !folhaNaSala() && !folhaDesktop() && !folhaFone() && !canaisFolha && !folhaRelogio &&
         player_aberto() && !ajustes_folha_classica();
}
static int modoFolhaPolida(void) {
  return modoSalaF10() || modoFolhaVod();
}
static int modoFontesF11(void) {
  return modoFolhaVod() && !modoSalaF10() && !fonTv();
}
// Guia e player compartilham as linhas VOD. O texto original do add-on
// continua usando o cartao expansivel quando solicitado nos ajustes.
static int modoVodCompacto(void) {
  return modoVodGuia() || (modoFontesF11() && !ajustes_fonte_texto_addon());
}
static int modoPlayerF11(void) {
  return !canaisFolha && !folhaRelogio && !folhaDesktop() && !folhaFone() &&
         player_aberto() && !ajustes_folha_classica() && !modoSalaF10();
}
static int fonTv(void) { return modoPlayerF11() && player_osd_novo(); }
// A folha da sala, a do VOD da guia e as do player tem literais de 1920x1080. Com o Tamanho da
// interface, encostam na margem direita (X), seguem a linha da hora (Y) e a lista
// ganha a altura que sobra (H). Tudo 0 em 100%.
static float folhaF10Margem(void) { return 1.0f / gfx_escala_txt() - 1.0f; }
static float folhaF10X(void) { return NV_TELA_W * (1.0f - gfx_escala_txt()) - 48.0f * folhaF10Margem(); }
static float folhaF10Y(void) { return REL_TOPO * folhaF10Margem(); }
static float folhaF10H(void) { return NV_TELA_H * (1.0f - gfx_escala_txt()) - (REL_TOPO + 48.0f) * folhaF10Margem(); }
static char canaisAviso[160];
static void canaisEvento(const SDL_Event *e);
static void canaisAtualizar(float dt);
static unsigned escolhaGeracao;
static float anim = 0.0f, rolagem = 0.0f;
// Velocidade da mola de 2a ordem da rolagem (anim_mola2): partida macia e
// cauda exponencial, a MESMA curva que a home mede. A de 1a ordem que estava
// aqui partia na velocidade maxima e o primeiro quadro ja saltava 12%.
static float velRol = 0.0f;
#ifdef NV_TOUCH_UI
static ToqueRolagem toqueFontes, toqueFontesAbas;
static float toqueFontesAbasOffset;
static int toqueFontesRolar(const PonteiroRolagem *e) {
  int r;
  if (!aberta) return 0;
  r = toquerol_evento(e->eixoY ? &toqueFontes : &toqueFontesAbas, e);
  if (r && e->eixoY) velRol = 0.0f;
  return r;
}
#endif
// Linha do realce, em unidades de ITEM (2.4 = entre o terceiro e o quarto). O
// realce escorrega entre as linhas em vez de saltar: com o salto seco a folha
// parecia trocar de conteudo a cada tecla, e num D-pad e a continuidade do
// realce que diz "ainda e a mesma lista, voce so andou".


static int soP2P(const Stream *s);
// "E MP4?" tem UMA resposta (streams.h). O cartao da fonte e o anuncio ao video
// (app.c, video_definir_mp4) perguntavam cada um do seu jeito: o cartao olhava
// o rotulo, o video nao — e na C9 (2.0.3) um MP4 com ".mp4" so no rotulo
// (AIOStreams, URL sem extensao) mostrava MP4 e abria a tela/sonda do Dolby
// Vision em MKV.
int stream_e_mp4(const Stream *s) {
  if (!s) return 0;
  return s->mp4 || strstr(s->url, ".mp4") || strstr(s->rotulo, ".mp4");
}
static const char *containerDa(const Stream *s) {
  // "P2P": torrent que so o servidor de streaming toca. Sigla igual nas duas
  // linguas, como MP4/MKV.
  if (soP2P(s)) return "P2P";
  if (stream_e_mp4(s)) return "MP4";
  if (strstr(s->url, ".mkv") || strstr(s->arquivo, ".mkv") || strstr(s->descricao, ".mkv")) return "MKV";
  if (strstr(s->url, ".m3u8") || strstr(s->rotulo, "HLS")) return "HLS";
  // A CHAVE PASSA POR i18n AQUI, e nao no chamador. As outras tres devolucoes
  // sao siglas iguais nas duas linguas (MP4, MKV, HLS) e nao tem o que
  // traduzir; so esta e palavra. Ficava crua porque o chamador monta a linha
  // com snprintf e a varredura de i18n nao cobre valor de retorno de funcao —
  // apareceu na foto do album em ingles, com "ARQUIVO" no meio de "Sources",
  // "Reload" e "Automatic pick".
  return i18n("ARQUIVO");
}
static int soP2P(const Stream *s) {
  return !s->url[0] && s->infoHash[0] && !debrid_ativo() && p2p_ativo();
}

// #552: notWebReady so diz que o navegador nao toca (MKV, headers); os players
// nativos tocam a url http(s). So pede P2P o que nao tem url http ou aponta
// para um servidor de streaming local.
static int pedeP2P(const Stream *s) {
  if (!s->notWebReady) return 0;
  // infoHash sem url (Lumio): a conta de debrid o resolve, nao precisa de P2P.
  if (!s->url[0] && s->infoHash[0] && debrid_ativo()) return 0;
  const char *h = s->url, *end, *hostEnd;
  if (!strncasecmp(h, "http://", 7)) h += 7;
  else if (!strncasecmp(h, "https://", 8)) h += 8;
  else return 1;
  end = h + strcspn(h, "/?#");
  for (const char *p = h; p < end; p++)
    if (*p == '@') h = p + 1;
  int ipv6 = h < end && *h == '[';
  if (ipv6) {
    h++;
    hostEnd = memchr(h, ']', (size_t)(end - h));
    if (!hostEnd) return 1;
  } else {
    hostEnd = h + strcspn(h, ":/?#");
  }
  const char *port = hostEnd + ipv6;
  if (port < end) {
    if (*port++ != ':' || port == end) return 1;
    unsigned value = 0;
    for (; port < end; port++) {
      if (*port < '0' || *port > '9') return 1;
      value = value * 10 + (unsigned)(*port - '0');
      if (value > 65535) return 1;
    }
  }
  char host[256];
  size_t len = (size_t)(hostEnd - h);
  if (!len || len >= sizeof host) return 1;
  memcpy(host, h, len); host[len] = 0;
  if (ipv6) {
    struct in6_addr addr;
    static const unsigned char loopback[16] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1};
    return inet_pton(AF_INET6, host, &addr) != 1 ||
           !memcmp(&addr, loopback, sizeof loopback);
  }
  struct in_addr addr;
  return !strcasecmp(host, "localhost") ||
         (inet_pton(AF_INET, host, &addr) == 1 &&
          ((ntohl(addr.s_addr) >> 24) == 127 || addr.s_addr == 0));
}

static int fonteOferecida(const Stream *s) {
  return !stream_nzb_pendente(s) && (!pedeP2P(s) || p2p_ativo()) &&
         (s->url[0] || debrid_ativo() || p2p_ativo());
}

static Uint32 recebidaEm;
static int temRecebidaEm;
// Torrents que a ultima lista jogou fora por falta de debrid: com 0 na lista e
// isto > 0, a causa da folha vazia e "falta conta de debrid", nao "os addons
// nao tem" (1.3.12: "145 torrents sem debrid descartados" e folha vazia).
static int descartadosSemDebrid;
// #505: subconjunto descartado por pedir P2P (notWebReady). Separado porque a
// causa muda: debrid nao o oferece — ligar uma conta nao o traz de volta.
static int descartadosP2P;
static struct { char nome[96]; int total, p2p; } descartadosAddon[ADDONS_MAX];
static int nDescartadosAddon;
static void contarDescartada(const Stream *s) {
  int p2p = pedeP2P(s), i;
  descartadosSemDebrid++; descartadosP2P += p2p;
  if (!s->provedor[0]) return;
  for (i = 0; i < nDescartadosAddon; i++)
    if (!strcmp(descartadosAddon[i].nome, s->provedor)) break;
  if (i == nDescartadosAddon) {
    if (i == ADDONS_MAX) return;
    memset(&descartadosAddon[i], 0, sizeof descartadosAddon[i]);
    snprintf(descartadosAddon[i].nome, sizeof descartadosAddon[i].nome, "%s", s->provedor);
    nDescartadosAddon++;
  }
  descartadosAddon[i].total++; descartadosAddon[i].p2p += p2p;
}
// #486: a dica "ligue o P2P" so e dita quando este pacote tem P2P. Perguntar o
// motor AQUI, no fio da tela, abriria a libnuvio_engine.so no .tpk (dlopen em
// p2pmotor.c, carregamento adiado de proposito); o trabalhador confere antes
// de enfileirar a resposta. A publicacao e a tela so leem o atomico.
static _Atomic int motorP2pParaDica;
void stream_preparar_dica_p2p(const Stream *l, int qtd) {
  if (!l || p2p_ativo() || ajustes_p2p_url()[0]) return;
  for (int i = 0; i < qtd; i++) {
    if (l[i].url[0] || !l[i].infoHash[0]) continue;
    atomic_store(&motorP2pParaDica, p2pmotor_disponivel());
    return;
  }
}

Uint32 stream_idade_ms(void) {
  return temRecebidaEm ? SDL_GetTicks() - recebidaEm : 0xFFFFFFFFu;
}

void stream_definir_lista(const Stream *l, int qtd) {
  stream_definir_lista_idade(l, qtd, 0);
}

// SERIES MEMORY OF THE AUDIO FROM ANOTHER VERSION (audioext.h): the list of a
// later episode arrives (whole or add-on by add-on); the remembered version
// is looked for in it. Same binge group and language first; without a group,
// the same add-on, language, resolution and audio codec.
static int (*filtroAddonAudioext)(const char *chave);
void stream_audioext_filtro_addon(int (*fn)(const char *chave)) { filtroAddonAudioext = fn; }
int stream_lista_tem_addon(const char *chave) {
  if (!chave || !*chave) return 0;
  for (int indice = 0; indice < n; indice++) if (!strcmp(lista[indice].addonChave, chave)) return 1;
  return 0;
}
#if !defined(NV_TPK) && !defined(__EMSCRIPTEN__)
// DTS of another version with the DTS conversion off. The Android player needs
// no conversion: passthrough or its own decoder.
static int audioextSemDts(const AudioExtEntrada *e) {
#ifdef NV_ANDROID
  (void)e;
  return 0;
#else
  return e->codec == AEXT_DTS && ajustes_dts_desligado();
#endif
}
#endif
static void audioextSerie(void) {
  AudioExtIdent id;
#if !defined(NV_TPK) && !defined(__EMSCRIPTEN__)
  if (!ajustes_audio_externo() || !alvoLista[0] || strcmp(alvoLista, alvoPedido)) return;
  if (!audioext_serie_procura(alvoPedido, &id)) return;
  int achou = -1, nivel = 0;
  for (int i = 0; i < n; i++) {
    AudioExtEntrada e;
    int lingua = 0, k;
    if (filtroAddonAudioext && !filtroAddonAudioext(lista[i].addonChave)) continue;
    stream_audioext_entrada(&lista[i], &e);
    if (!e.temUrl || e.hls || e.naoVideo || audioextSemDts(&e)) continue;
    for (int j = 0; j < e.nIdiomas; j++) if (ling_casa(e.idiomas[j], id.idioma)) lingua = 1;
    if (!id.idioma[0]) lingua = e.nIdiomas == 0;
    if (!lingua) continue;
    if (id.grupo[0] && !strcmp(lista[i].bingeGroup, id.grupo)) k = 3;
    else if (!strcmp(lista[i].provedor, id.addon) && lista[i].altura == id.altura && e.codec == id.codec) k = 2;
    else continue;
    if (e.cache > 0) k += 4;   // the cached copy of the same release wins
    if (k > nivel) { nivel = k; achou = i; }
  }
  if (achou >= 0) audioext_serie_achou(lista[achou].url, lista[achou].cabecalhos, lista[achou].rotulo);
#else
  (void)id;
#endif
}

static int selosPacoteDa(Stream *s);
static void selosAgendar(int ini, int qtd);
// O que o addon disse do torrent (nome do arquivo, trackers) vai para o
// resolvedor do debrid, que monta o magnet e escolhe o arquivo como o NuvioTV (2.0.9).
static void dicasDebrid(const Stream *v, int qtd) {
  for (int i = 0; i < qtd; i++)
    if (v[i].infoHash[0])
      debrid_dica_fonte(v[i].infoHash, v[i].fileIdx, v[i].arquivoReal ? v[i].arquivo : "", v[i].fontes);
}
void stream_definir_lista_idade(const Stream *l, int qtd, Uint32 idade) {
  int i, k = 0;
  Stream *nova = l && qtd > 0 ? malloc(sizeof(Stream) * (size_t)qtd) : NULL;
  if (l && qtd > 0 && !nova) return;
  // Torrent sem url so fica se ha debrid para resolve-lo; senao seria uma linha
  // que nunca toca (shouldListStream do web). O servidor P2P experimental
  // (p2p.h) tambem o resolve, e so quando ligado.
  for (i = 0; i < qtd && nova; i++)
    if (fonteOferecida(&l[i]) &&
        addonmodo_permite(l[i].addonIdentidade, l[i].url[0] && !l[i].appResolvido, debrid_ativo(), p2p_ativo())) {
      nova[k] = l[i];
      if (nova[k].appResolvido && addonmodo_get(l[i].addonIdentidade) == AM_P2P) {
        nova[k].url[0] = 0; nova[k].appResolvido = 0;
      }
      k++;
    }
  if (nova && qtd - k) printf("[fonte] %d fontes indisponiveis descartadas\n", qtd - k);
  descartadosSemDebrid = 0;
  descartadosP2P = 0;
  nDescartadosAddon = 0;
  for (i = 0; i < qtd && nova; i++)
    // #505: tambem o notWebReady, que pede P2P — a folha vazia tem de dizer
    // "ligue o P2P", nunca fingir que o addon nao mandou nada.
    if (!stream_nzb_pendente(&l[i]) && !fonteOferecida(&l[i])) contarDescartada(&l[i]);
  for (i = 0; i < k && nova; i++) { nova[i].selosPacoteVer = 0; filtroCompletar(&nova[i]); filtroEscopo(&nova[i]); }   // os selos saem do fio de fundo (selosAgendar)
  if (nova) dicasDebrid(nova, k);
  pthread_mutex_lock(&verTrava);
  free(lista); lista = nova; n = nova ? k : 0; atual = -1;
  continuidade = continuidadeDe(NULL, ling_audio_preferido());
  audioHerdado = 0;
  fitN = 0; // raw identities have been replaced; preserve an open snapshot
  free(chave); free(exib); chave = NULL; exib = NULL;
  if (n > 0) {
    chave = malloc(sizeof *chave * (size_t)n);
    exib = malloc(sizeof *exib * (size_t)n);
    if (!chave || !exib) { free(chave); free(exib); chave = NULL; exib = NULL; }
    else {
      // Lista inteira: as do servidor na frente, o resto na ordem de chegada.
      int k = 0;
      for (i = 0; i < n; i++) { chave[i] = (unsigned)i; if (ehServidor(&lista[i])) exib[k++] = i; }
      for (i = 0; i < n; i++) if (!ehServidor(&lista[i])) exib[k++] = i;
    }
    chaveParcial = 0;
  }
  recebidaEm = SDL_GetTicks() - idade;
  temRecebidaEm = 1;
  // O carimbo do pedido (#101) e o episódio mudam junto com a geração.
  snprintf(alvoLista, sizeof alvoLista, "%s", alvoPedido);
  episodioLista = episodioDoAlvo(alvoLista);
  listaGeracao++;
  atomic_fetch_add(&folhaRevisao, 1);
  scanInvalidar();   // #705: mutacao/configuracao invalida a varredura incremental
  cancelarConferenciasSemTrava();
  pthread_mutex_unlock(&verTrava);
  selosAgendar(0, n);
  pthread_mutex_lock(&autoExclTrava);
  nAutomaticasExcluidas = 0;
  memset(decoderFalhaAltura, 0, sizeof decoderFalhaAltura);
  pthread_mutex_unlock(&autoExclTrava);
  // O filtro temporario e as tentadas do Farol valem para UMA reproducao.
  if (farolacao_fonte_encerrar) farolacao_fonte_encerrar();
  pthread_mutex_lock(&verTrava); trocaFarol = -1; pthread_mutex_unlock(&verTrava);
  // LISTA NOVA, INDICE VELHO NAO VALE. A preferida e uma posicao na lista
  // ANTERIOR; mantida, ela apontaria para outra fonte do episodio seguinte —
  // o tipo de defeito que toca a coisa errada sem nenhum erro no log.
  preferida = -1;
  foco = 0;
  audioextSerie();
  if (!n) audioFiltroDescartar();
}

void stream_invalidar(const char *porque) {
  if (n > 0) {
    printf("[fonte] %d fontes de %s descartadas: %s\n", n,
           alvoLista[0] ? alvoLista : "(sem alvo)", porque ? porque : "");
    fflush(stdout);
  }
  stream_definir_lista(NULL, 0);
  pthread_mutex_lock(&verTrava);
  alvoLista[0] = 0;
  episodioLista = (EpisodioFonte){-1, 0};
  pthread_mutex_unlock(&verTrava);
}

static int filtrado(int linha);
static int nOrdem, focoFixo = -1;
static float *linhaY, focoFixoY;
// #205: indice que um fio de conferencia acabou de achar fora do cache; o fio
// da UI consome e prende o foco se for a carta em foco. Atomico porque a
// conferencia paralela roda fora do fio da UI.
static _Atomic int foraCacheFoco = -1;
static void atualizarProvedores(void);
static void loteDisparar(void);
static int aberta, foco, grupo;
static float rolagem, velRol;

void stream_lista_acrescentar(const Stream *l, int qtd, int ordemAddon) {
  int i, k = 0, focoIdx = -1, linhaAntes = -1, total;
  Stream *nova, *tmp;
  unsigned *c2;
  int *e2;
  if (!l || qtd <= 0) return;
  nova = malloc(sizeof(Stream) * (size_t)qtd);
  if (!nova) return;
  for (i = 0; i < qtd; i++)
    if (fonteOferecida(&l[i]) &&
        addonmodo_permite(l[i].addonIdentidade, l[i].url[0] && !l[i].appResolvido, debrid_ativo(), p2p_ativo())) {
      nova[k] = l[i];
      if (nova[k].appResolvido && addonmodo_get(l[i].addonIdentidade) == AM_P2P) {
        nova[k].url[0] = 0; nova[k].appResolvido = 0;
      }
      k++;
    }
  if (qtd - k) printf("[fonte] %d fontes indisponiveis descartadas\n", qtd - k);
  for (i = 0; i < qtd; i++)
    if (!stream_nzb_pendente(&l[i]) && !fonteOferecida(&l[i])) contarDescartada(&l[i]);   // #505: idem
  if (!k) { free(nova); return; }
  for (i = 0; i < k; i++) { nova[i].selosPacoteVer = 0; filtroCompletar(&nova[i]); filtroEscopo(&nova[i]); }
  // O CARTAO EM FOCO E O QUE FICA PARADO. Guardado pelo indice da lista (que
  // nao muda), e nao pela linha (que muda quando entra coisa acima).
  if (aberta && grupo == 1 && n > 0) {
    linhaAntes = foco;
    focoIdx = filtrado(foco);
    if (focoIdx < 0) linhaAntes = -1;
  }
  pthread_mutex_lock(&verTrava);
  total = n + k;
  tmp = realloc(lista, sizeof(Stream) * (size_t)total);
  c2 = realloc(chave, sizeof *c2 * (size_t)total);
  e2 = realloc(exib, sizeof *e2 * (size_t)total);
  if (tmp) lista = tmp;
  if (c2) chave = c2;
  if (e2) exib = e2;
  if (!tmp || !c2 || !e2) {
    pthread_mutex_unlock(&verTrava);
    free(nova);
    printf("[fonte] memoria insuficiente para %d fontes\n", k);
    return;
  }
  memcpy(lista + n, nova, sizeof(Stream) * (size_t)k);
  dicasDebrid(nova, k);
  // Ordem -1 (ORIGEM_SERVIDOR) e a chave 0: antes do addon 0, que vira 1.
  if (!chaveParcial && n > 0) {
    // A lista inteira que ja estava vira "addon 0" na nova contagem.
    for (i = 0; i < n; i++) chave[exib[i]] = (1u << 16) | (unsigned)(i & 0xFFFF);
  }
  chaveParcial = 1;
  for (i = 0; i < k; i++)
    chave[n + i] = ((unsigned)(ordemAddon < 0 ? 0 : ordemAddon + 1) << 16) | (unsigned)(i & 0xFFFF);
  // Insercao ordenada das novas em `exib`: as de antes ja estao em ordem, e
  // uma nova entra depois de toda chave menor OU IGUAL (estavel).
  for (i = 0; i < k; i++) {
    int idx = n + i, pos = n + i;
    while (pos > 0 && chave[exib[pos - 1]] > chave[idx]) { exib[pos] = exib[pos - 1]; pos--; }
    exib[pos] = idx;
  }
  n = total;
  atomic_fetch_add(&folhaRevisao, 1);
  if (!temRecebidaEm) { recebidaEm = SDL_GetTicks(); temRecebidaEm = 1; }
  pthread_mutex_unlock(&verTrava);
  selosAgendar(total - k, k);
  free(nova);
  printf("[fonte] +%d de %s (lista com %d)\n", k, l[0].provedor, n);
  // The source sheet is open: the new torrents get their cache answer too.
  if (aberta && !canalFolha) loteDisparar();
  fflush(stdout);
  audioextSerie();
  if (aberta) atualizarProvedores();
  // A linha em foco muda de lugar quando entra fonte acima dela (os grupos tem
  // altura variavel): guardada aqui e reposta no proximo montar().
  if (focoIdx >= 0) { focoFixo = focoIdx; focoFixoY = linhaAntes < nOrdem ? linhaTopo(linhaAntes) : 0; }
}

static int ordemDe(int i) {
  return chave && chaveParcial ? (int)(chave[i] >> 16) - 1 : 0;
}
int stream_ordem_addon(int i) {
  return i >= 0 && i < n ? ordemDe(i) : 0;
}

int stream_n(void) {
  return n;
}

const Stream *stream_item(int i) {
  return i >= 0 && i < n ? &lista[i] : NULL;
}

// Pontuacao da regra do dono, do mais forte para o mais fraco:
//   MP4 4K Dolby Vision  >  4K Dolby Vision (qualquer container)
//   >  4K  >  Dolby Vision  >  resolucao  >  ordem de chegada
//
// Somar pesos em vez de comparar campo a campo deixa a regra num lugar so e
// legivel: mudar a preferencia e mexer num numero, nao reescrever um encadeado
// de ifs onde a ordem das comparacoes vira a regra escondida.
// TETO DE QUALIDADE ESCOLHIDO EM AJUSTES, que ate agora nao valia nada.
//
// "Qualidade maxima" (Automatica / 4K / 1080p / 720p) era gravada, sincronizada
// com a conta e lida por NINGUEM: `ajustes_qualidade()` nao tinha consumidor na
// escolha de fonte. Quem punha 1080p continuava abrindo a fonte 4K — inclusive
// em canal ao vivo, onde a 4K e a primeira da lista do addon e, numa conexao
// que nao a sustenta, ela e justamente a que demora ou nem abre.
//
// Devolve 0 para "sem teto".
static int alturaMax(void) {
  const char *q = ajustes_qualidade();
  if (!q || !q[0]) return 0;
  if (!strcmp(q, "4K"))    return 2160;
  if (!strcmp(q, "1080p")) return 1080;
  if (!strcmp(q, "720p"))  return 720;
  return 0;                                  // "Automatica"
}

// 1 quando a fonte cabe no teto. Fonte SEM altura declarada cabe: a maioria dos
// canais nao diz resolucao nenhuma, e recusar o que nao se sabe deixaria a
// pessoa sem fonte por causa de um campo que o addon nao preencheu.
static int cabeNaAltura(const Stream *s) {
  int teto = alturaMax();
  return !teto || !s->altura || s->altura <= teto;
}

#ifdef NV_VIDAA
// TABELA DE REGRAS DA VIDAA (Hisense) -----------------------------------------
//
// Fonte: medicoes de TERCEIROS contra o navegador dela (NoobyGains /
// stremio-vidaa-tv), NAO VERIFICADAS neste aparelho — trocar os pesos aqui
// se a VIDAA de verdade discordar. Aplicada DEPOIS da tabela da LG (logo
// acima, no corpo de pontos()) e forte o bastante para reverter qualquer
// bonus que aquela tabela ja tenha somado — a VIDAA discorda da LG em pelo
// menos um ponto (DV em MP4), entao nao da para so ACRESCENTAR regras.
//
//   - DV EM MP4 TRAVA O NAVEGADOR da VIDAA — o oposto exato da LG (onde MP4 e
//     o container que toca DV de verdade, ver o comentario grande acima).
//     Penalidade forte o bastante para anular os +100000/+10000 que a tabela
//     de cima ja somou para esta mesma combinacao.
//   - DV EM MKV continua com bonus: e a LG que rebaixa DV em MKV para HDR10,
//     nao a VIDAA — nao ha motivo medido para penalizar aqui.
//   - AV1 nao decodifica (nem hardware nem software no navegador dela).
//   - ACIMA DE 4K da tela preta.
//   - http:// NA URL DO STREAM e conteudo misto — a pagina da VIDAA e https
//     (rede.c ja reescreve para o proxy quando da, mas a pontuacao nao deve
//     favorecer uma fonte que so toca as custas de um desvio).
//   - MP4 SEM DV e o container que o <video> HTML5 toca com mais
//     confiabilidade: bonus leve, so para desempatar MP4 x MKV equivalentes.
typedef struct { const char *nome; int (*bate)(const Stream *s); long pontos; } RegraVidaa;
static int rvDvMp4(const Stream *s)     { return s->mp4 && s->dolbyVision; }
static int rvDvMkv(const Stream *s)     { return !s->mp4 && s->dolbyVision; }
static int rvAv1(const Stream *s)       { return s->av1; }
static int rvAcimaDe4k(const Stream *s) { return s->altura > 2160; }
static int rvHttp(const Stream *s)      { return !strncmp(s->url, "http://", 7); }
static int rvMp4SemDv(const Stream *s)  { return s->mp4 && !s->dolbyVision; }
static const RegraVidaa REGRAS_VIDAA[] = {
  { "dv-em-mp4 trava o navegador",  rvDvMp4,     -200000 },
  { "dv-em-mkv ok nesta tv",        rvDvMkv,        10000 },
  { "av1 nao decodifica",           rvAv1,        -150000 },
  { "acima de 4k da tela preta",    rvAcimaDe4k,  -150000 },
  { "http:// e conteudo misto",     rvHttp,       -150000 },
  { "mp4 sem dv e mais confiavel",  rvMp4SemDv,      3000 },
};
#define N_REGRAS_VIDAA (sizeof REGRAS_VIDAA / sizeof REGRAS_VIDAA[0])
#endif
// FAIXA DE TAMANHO DA ESCOLHA AUTOMATICA (Ajustes > Reproducao > Imagem e som:
// "Tamanho maximo" / "Tamanho minimo", em GB). Pedido de quem tem franquia de
// dados curta: o automatico so pega arquivo dentro da faixa. Mesma regra do
// teto de qualidade — preferencia, nao filtro: fora da faixa vai para o fim da
// fila (cabeNoTeto), e se so ha fonte fora dela a melhor ainda toca.
// Tamanho DESCONHECIDO cabe (como altura desconhecida). Bytes exatos do addon
// mandam; sem eles vale o tamanho em MB lido do texto. 1 GB = 1024 MB.
// MINIMO MAIOR QUE O MAXIMO: o minimo e ignorado (vale so o maximo), porque
// uma faixa vazia deixaria TODA fonte "fora" e o maximo e o pedido que protege
// a franquia. Devolve 0 (cabe) / 1 (acima do maximo) / 2 (abaixo do minimo).
static unsigned long long tamanhoMBFonte(const Stream *s) {
  if (s->tamanhoBytes) return s->tamanhoBytes >> 20;
  return s->tamanhoMB > 0 ? (unsigned long long)s->tamanhoMB : 0;
}
static unsigned long long bytesFonte(const Stream *s) {
  if (!s) return 0;
  if (s->tamanhoBytes) return s->tamanhoBytes;
  return s->tamanhoMB > 0 ? (unsigned long long)s->tamanhoMB * UINT64_C(1048576) : 0;
}
static int formatarGB(uint64_t bytes, char *dst, size_t n) {
  if (!dst || !n) return 0;
  dst[0] = 0;
  if (!bytes) return 0;
  snprintf(dst, n, bytes >= ((uint64_t)100 << 30) ? "%.0f" : "%.1f", (double)bytes / 1073741824.0);
  plrui_decimal(dst);
  return 1;
}
static int formatarGBFonte(const Stream *s, char *dst, size_t n) {
  return formatarGB(bytesFonte(s), dst, n);
}
static int foraDaFaixaTamanho(const Stream *s) {
  int max = ajustes_tamanho_max_gb(), min = ajustes_tamanho_min_gb();
  unsigned long long mb = tamanhoMBFonte(s);
  if (!mb) return 0;
  if (max && min > max) min = 0;
  if (max && mb > (unsigned long long)max * 1024) return 1;
  if (min && mb < (unsigned long long)min * 1024) return 2;
  return 0;
}
static int cabeNoTeto(const Stream *s) {
  if (s->filtro.naoVod) return 1;
  return cabeNaAltura(s) && !foraDaFaixaTamanho(s);
}
/* #618: explicit add-on order bypasses soft quality priorities, not filters. */
static int ordemDoAddon(void) { return ajustes_fonte_prioridade() == 3; }
static int acimaDoTetoAuto(const Stream *s) { return !ordemDoAddon() && !cabeNoTeto(s); }

// PLUGIN / EMBED (R9, 04/10). Fonte de scraper QuickJS (MegaEmbed etc.): o
// bingeGroup que o adaptador de plugins poe e "nuvio-plugin|<id>|<q>". A
// resolucao que ela anuncia e o rotulo do embed, nunca medida, e o link e de
// hospedagem de terceiros. Nos logs da C9 (build 178dc061) o rotulo
// "MegaEmbed - 1080" liderava a lista de addon/debrid: pontos() nao conhecia a
// ORIGEM da fonte e ainda dava +5000 ao MP4 (os embeds sao MP4).
static int ehPlugin(const Stream *s) {
  return !strncmp(s->bingeGroup, "nuvio-plugin|", 13);
}

// StreamFit no automatico (R9): so uma fonte MEDIDA como pesada demais para a
// conexao desce. Exige o mesmo que a folha exige — bytes exatos, duracao real
// do alvo, janela de medida fresca no host final — e portanto sem medida, sem
// tamanho ou sem duracao a resposta e "nao sei" e a qualidade manda.
// Nunca chama a fonte de metadados (so a UI a chama): usa a duracao ja
// guardada em fitDur.
static pthread_mutex_t autoFotoTrava = PTHREAD_MUTEX_INITIALIZER;
static StreamfitFoto autoFoto;
static uint64_t autoFotoMs;
static StreamfitResultado fitAutoResultadoAlvo(const Stream *s, const char *alvo) {
  StreamfitResultado r = {0};
  uint64_t agora = streamfit_agora_ms();
  double seg = 0;
  if (!s->tamanhoBytes) { r.razao = SF_SEM_TAMANHO; return r; }
  pthread_mutex_lock(&fitMetaTrava);
  if (!alvo) alvo = alvoLista;
  if (alvo[0])
    for (int i = 0; i < FIT_DUR_SLOTS; i++)
      if (!strcmp(fitDur[i].alvo, alvo)) {
        seg = fitDur[i].midiaSeg ? fitDur[i].midiaSeg : fitDur[i].metaSeg;
        break;
      }
  pthread_mutex_unlock(&fitMetaTrava);
  pthread_mutex_lock(&autoFotoTrava);
  if (!autoFotoMs || agora < autoFotoMs || agora - autoFotoMs > 200) {
    streamfit_foto(&autoFoto, agora);
    autoFotoMs = agora;
  }
  streamfit_classificar(&autoFoto, s->url, s->tamanhoBytes, seg, &r);
  pthread_mutex_unlock(&autoFotoTrava);
  return r;
}
static StreamfitResultado fitAutoResultado(const Stream *s) {
  return fitAutoResultadoAlvo(s, NULL);
}
static int fitPesadaAutoAlvo(const Stream *s, const char *alvo) {
  // Com a folha aberta vale a classe congelada dela (o selo "Melhor" nao muda
  // de linha por uma medida que chegou com a folha na tela).
  if (!alvo && aberta && fitClasses && s >= lista && s < lista + n && (int)(s - lista) < fitN)
    return fitClasses[s - lista] == SF_PESADA;
  return fitAutoResultadoAlvo(s, alvo).classe == SF_PESADA;
}

// CAPACIDADE DA TELA (R9b). Nenhuma plataforma sabe responder ANTES de tocar se
// a TV mostra HDR/Dolby Vision (video_tem_dolby_vision so existe com o
// pipeline aberto), entao o padrao e -1 = desconhecido, e desconhecido NAO
// penaliza: so um 0 explicito tira o formato da conta.
static _Atomic int telaHdr = -1, telaDv = -1;
static void incompatPlataforma(void) {
#if defined(__EMSCRIPTEN__) && !defined(NV_VIDAA)
  static int consultada;
  if (!consultada) {
    consultada = 1;
    int ano = MAIN_THREAD_EM_ASM_INT({
      try {
        if (!window.webapis || !webapis.avplay) return 0;
        var model = webapis.productinfo.getModel();
        var match = /^(\d{2})_/.exec(model);
        return match ? 2000 + Number(match[1]) : 1;
      } catch(e) { return 0; }
    });
    if (ano) { telaDv = 0; audioCap[0] = 0; if (ano >= 2018) audioCap[1] = audioCap[2] = 0; }
  }
#elif defined(NV_TPK)
  telaDv = 0;
  // Native Samsung has a working conversion path on supported builds.
  int convert = ajustes_dts_tpk_modo() != DTSTPK_DESLIGADO && dts_tpk_disponivel();
  audioCap[0] = audioCap[1] = audioCap[2] = convert ? -1 : 0;
#elif defined(NV_WEBOS)
  int major = nv_webos_major();
  static int convert = -1;
  pthread_mutex_lock(&autoExclTrava);
  if (convert < 0) convert = dts_playback_enabled();
  pthread_mutex_unlock(&autoExclTrava);
  audioCap[0] = convert ? -1 : 0;
  // 2023/2024 DTS depends on model; keep it unknown. No guessed model support.
  audioCap[1] = audioCap[2] = !convert && ((major >= 5 && major <= 7) || major >= 10) ? 0 : -1;
#endif
}
void stream_definir_audio_capacidades(int truehd, int dts, int dtshd, int eac3, int ac3) {
  pthread_mutex_lock(&autoExclTrava);
  int a[] = {truehd,dts,dtshd,eac3,ac3}; for(int i=0;i<5;i++) audioCap[i]=a[i];
  pthread_mutex_unlock(&autoExclTrava);
  atomic_fetch_add(&folhaRevisao, 1);
  scanInvalidar();   // #705: mutacao/configuracao invalida a varredura incremental
}
void stream_audio_capacidades(int *truehd, int *dts, int *dtshd, int *eac3, int *ac3) {
  pthread_mutex_lock(&autoExclTrava);
  if (truehd) *truehd = audioCap[0];
  if (dts) *dts = audioCap[1];
  if (dtshd) *dtshd = audioCap[2];
  if (eac3) *eac3 = audioCap[3];
  if (ac3) *ac3 = audioCap[4];
  pthread_mutex_unlock(&autoExclTrava);
}
int stream_incompat_padrao(int regra) {
  incompatPlataforma();
  pthread_mutex_lock(&autoExclTrava);
  int r = regra == 0 ? telaDv == 0 : 0;
  if (regra == 1) for (int i=0;i<5;i++) r |= audioCap[i] == 0;
  if (regra == 2) for (int i=0;i<4;i++) r |= decoder4k[i] == 0;
  pthread_mutex_unlock(&autoExclTrava);
  return r;
}
void stream_definir_tela(int hdr, int dv) { telaHdr = hdr; telaDv = dv; atomic_fetch_add(&folhaRevisao, 1); scanInvalidar(); }
void stream_capacidades(int *hdr,int *dv,int *hevc,int *av1) {
  if(hdr)*hdr=telaHdr;if(dv)*dv=telaDv;
  pthread_mutex_lock(&autoExclTrava);
  if(hevc)*hevc=decoder4k[0];if(av1)*av1=decoder4k[3];
  pthread_mutex_unlock(&autoExclTrava);
}
void stream_decoder4k(int out[4]) {
  pthread_mutex_lock(&autoExclTrava);
  memcpy(out, decoder4k, sizeof decoder4k);
  pthread_mutex_unlock(&autoExclTrava);
}

static int acha(const char *t, const char *termo) {
  size_t n = strlen(termo);
  for (; *t; t++) if (!strncasecmp(t, termo, n)) return 1;
  return 0;
}

void stream_definir_decoder4k(int hevc, int avc, int vp9, int av1) {
  pthread_mutex_lock(&autoExclTrava);
  decoder4k[0] = hevc; decoder4k[1] = avc; decoder4k[2] = vp9; decoder4k[3] = av1;
  pthread_mutex_unlock(&autoExclTrava);
  atomic_fetch_add(&folhaRevisao, 1);
  scanInvalidar();   // #705: mutacao/configuracao invalida a varredura incremental
}
static int codecDaFonte(const Stream *s) {
  uint64_t b = s->badges | badges_detectar(s->rotulo) |
               badges_detectar(s->descricao) | badges_detectar(s->arquivo);
  if (b & badges_bit("co-av1")) return 3;
  if (b & badges_bit("co-x265")) return 0;
  if (b & badges_bit("co-x264")) return 1;
  const char *c[] = { s->rotulo, s->descricao, s->arquivo };
  for (int i = 0; i < 3; i++) {
    if (acha(c[i], "vp9") || acha(c[i], "vp09")) return 2;
    if (acha(c[i], "avc1")) return 1;
    if (acha(c[i], "av01")) return 3;
  }
  return -1; // Sem codec anunciado, nao ha evidencia para bloquear uma familia.
}
static int excedeDecoder(const Stream *s) {
  int c, r;
  if (s->altura <= 0) return 0;
  pthread_mutex_lock(&autoExclTrava);
  r = 0;
  for (int i = 0; i < 4; i++) r |= decoder4k[i] == 0 || decoderFalhaAltura[i] != 0;
  pthread_mutex_unlock(&autoExclTrava);
  if (!r) return 0;
  c = codecDaFonte(s);
  if (c < 0) return 0;
  pthread_mutex_lock(&autoExclTrava);
  r = (s->altura >= 2160 && decoder4k[c] == 0) || (decoderFalhaAltura[c] && s->altura >= decoderFalhaAltura[c]);
  pthread_mutex_unlock(&autoExclTrava);
  return r;
}
void stream_automatico_erro_decoder(int indice, int codigo, int renderer) {
  if (codigo != 4001 && codigo != 4003 && codigo != 4004 && codigo != 4005) return;
  // Renderer 0 = video, 1 = audio, 2/qualquer outro = desconhecido. Erros de
  // audio (EAC3/AC4 sem suporte) nao sao de codec de video: o caminho de
  // bloqueio por codec nao pode morder uma fonte HEVC 4K porque o EAC3 dela
  // falhou. O video_android.c so repassa o codigo se for renderer de video;
  // aqui o parametro explicito e a defesa em profundidade para futuros
  // chamadores (e o teste C, que nao liga o video_android.c).
  if (renderer != 0) {
    printf("[fonte] decoder: erro %d no renderer %d ignorado para codec de video (fonte %d)\n",
           codigo, renderer, indice);
    return;
  }
  pthread_mutex_lock(&verTrava);
  if (indice >= 0 && indice < n && lista[indice].altura > 0) {
    int c = codecDaFonte(&lista[indice]), h = lista[indice].altura;
    if (c < 0) { pthread_mutex_unlock(&verTrava); return; }
    pthread_mutex_lock(&autoExclTrava);
    if (!decoderFalhaAltura[c] || h < decoderFalhaAltura[c]) decoderFalhaAltura[c] = h;
    pthread_mutex_unlock(&autoExclTrava);
    atomic_fetch_add(&folhaRevisao, 1);
    scanInvalidar();   // #705: mutacao/configuracao invalida a varredura incremental
    printf("[fonte] decoder: erro %d, automatico evita codec=%d a partir de %dp nesta lista\n", codigo, c, h);
  }
  pthread_mutex_unlock(&verTrava);
}

// Perfil 8 declarado (ou camada base HDR10 marcada): a base HDR10 toca em tela
// sem Dolby Vision. Sem nenhuma das duas o perfil e desconhecido.
static int perfil8(const Stream *s) {
  const char *c[3] = { s->rotulo, s->descricao, s->arquivo };
  if (badges_fonte_hdr_marca(s->badges) >= 0) return 1;
  for (int i = 0; i < 3; i++)
    if (acha(c[i], "profile 8") || acha(c[i], "profile8") || acha(c[i], "dvhe.08") ||
        acha(c[i], "dvh1.08") || acha(c[i], "hdr10")) return 1;
  return 0;
}
static int perfil5(const Stream *s) {
  const char *c[3] = { s->rotulo, s->descricao, s->arquivo };
  for (int i = 0; i < 3; i++)
    if (acha(c[i], "profile 5") || acha(c[i], "profile5") || acha(c[i], "perfil 5") ||
        acha(c[i], "dvhe.05") || acha(c[i], "dvh1.05") || acha(c[i], "dvp5") || acha(c[i], "dv p5")) return 1;
  return 0;
}

static int dvSemFallback(const Stream *s) {
  if (!s->dolbyVision || !perfil5(s)) return 0;
  if (s->badges & (badges_bit("v-hdr10") | badges_bit("v-hdr10plus"))) return 0;
  return !acha(s->rotulo,"hdr10") && !acha(s->descricao,"hdr10") && !acha(s->arquivo,"hdr10");
}

// A release name is not a track inventory. Keep unknown audio, and keep a
// source whenever any advertised format may decode, convert or pass through.
static int incompatRegra(const Stream *s) {
  incompatPlataforma();
  if (ajustes_fonte_ocultar(0) && telaDv == 0 && dvSemFallback(s)) return 1;
  if (ajustes_fonte_ocultar(2) && excedeDecoder(s)) return 3;
  if (!ajustes_fonte_ocultar(1)) return 0;
  FonteFiltroDados d; stream_filtro_dados(s, &d);
  uint64_t a = d.valores[FONTEFILTRO_AUDIO];
  int seen = 0, possible = 0;
  pthread_mutex_lock(&autoExclTrava);
  if (a & (UINT64_C(1)<<8)) { seen=1; possible |= audioCap[0] != 0; }
  if (a & (UINT64_C(1)<<7)) { seen=1; possible |= audioCap[1] != 0 || ((a & ((UINT64_C(1)<<3)|(UINT64_C(1)<<5))) && audioCap[2] != 0); }
  if (a & (UINT64_C(1)<<1)) { seen=1; possible |= audioCap[3] != 0; }
  if ((a & (UINT64_C(1)<<2)) && (!(a & (UINT64_C(1)<<1)) || d.ac3Explicito)) { seen=1; possible |= audioCap[4] != 0; }
  pthread_mutex_unlock(&autoExclTrava);
  if (a & ((UINT64_C(1)<<9)|(UINT64_C(1)<<10)|(UINT64_C(1)<<11))) possible=1;
  return seen && !possible ? 2 : 0;
}
static int incompatContar(void) {
  static pthread_mutex_t cacheTrava = PTHREAD_MUTEX_INITIALIZER;
  static unsigned revision; static int valid, previous[8], count;
  pthread_mutex_lock(&cacheTrava);
  int settings[]={ajustes_fonte_ocultar(0),ajustes_fonte_ocultar(1),ajustes_fonte_ocultar(2),
    audioCap[0],audioCap[1],audioCap[2],audioCap[3],audioCap[4]};
  unsigned current=atomic_load(&folhaRevisao);
  if (!valid || revision != current || memcmp(previous,settings,sizeof settings)) {
    count=0; for(int i=0;i<n;i++) count += incompatRegra(&lista[i]) != 0;
    revision=current; memcpy(previous,settings,sizeof settings); valid=1;
  }
  int result=count;
  pthread_mutex_unlock(&cacheTrava);
  return result;
}
static int incompatOculta(const Stream *s) {
  int regra;
  if (incompatRevelada || !(regra = incompatRegra(s)) || (incompatLiberadas >> regra & 1)) return 0;
  if (n > 0 && incompatContar() < n) {
    return 1;
  }
  return 0;
}

#ifndef NV_STREAMS_LG
#if !defined(NV_ANDROID) && !defined(NV_TPK) && !defined(__EMSCRIPTEN__) && !defined(NV_LINUX_DESKTOP)
#define NV_STREAMS_LG 1
#else
#define NV_STREAMS_LG 0
#endif
#endif
// Nivel de HDR que a fonte ENTREGA nesta TV: 4 Dolby Vision, 3 HDR10+, 2 HDR10,
// 1 HDR generico/HLG, 0 SDR. Antes disto o HDR nem existia na pontuacao (so o
// DV em MP4), e as duas opcoes de Ajustes "Dolby Vision"/"Dolby Atmos" nao
// eram lidas por ninguem. DV so conta ligado em Ajustes, em tela que o aceita e
// onde o container toca (MP4; no Android qualquer um — na LG o MKV cai em
// HDR10, medido). Perfil 5 nao tem camada base HDR10: fora de TV Dolby Vision
// sai com cor errada, entao fica ABAIXO do HDR10.
static int nivelHdr(const Stream *s) {
  int flag = badges_fonte_hdr_marca(s->badges), nivel = 0;
  if (telaHdr == 0) return 0;
  if (flag == FMT_HDR10P) nivel = 3;
  else if (flag == FMT_HDR10) nivel = 2;
  else if (flag >= 0) nivel = 1;
  if (s->dolbyVision) {
    int toca = ajustes_dolby_vision() && telaDv != 0;
#ifndef NV_ANDROID
#ifdef NV_TPK
    toca = toca && stream_e_mp4(s);
#else
    // LG: DV em MKV so com o ajuste "Dolby Vision em MKV" ligado.
    toca = toca && (stream_e_mp4(s) || ajustes_dv_mkv());
#endif
#endif
    // Profile 5 has no HDR10 base; prefer HDR10 in the same band. Keeping it
    // below HDR10 also prevents the MP4-first rule from promoting it.
    if (perfil5(s)) { if (nivel < 1) nivel = 1; }
    else if (toca) nivel = 4;
    // Tela SEM Dolby Vision (telaDv == 0 explicito, ex. Samsung): so o perfil 8
    // com base HDR10 toca como HDR10. DV sem perfil nem base declarada pode ser
    // perfil 5 e nao ha como saber: fica no nivel 1, abaixo do HDR10.
    else if (telaDv == 0 && !perfil8(s)) { if (nivel < 1) nivel = 1; }
    else if (nivel < 2) nivel = 2;        // perfil 8: a base HDR10 toca
  }
  return nivel;
}
static int degrauRes(const Stream *s) {
  return s->altura >= 2160 ? 3 : s->altura >= 1080 ? 2 : s->altura >= 720 ? 1 : 0;
}

// EVIDENCIA DE QUALIDADE ALEM DA RESOLUCAO (fontenota.h): tipo de lancamento,
// bitrate confiavel, audio, codec, idioma preferido e compatibilidade. Antes
// disto dois 1080p SDR empatavam e o +300 do MP4 decidia (Code Geass S1E3: um
// WEB-DL de 2 Mbps em MP4 na frente de um REMUX de 36 Mbps).
//
// CACHE POR INDICE DA LISTA: pontos() roda por fonte a cada quadro com a folha
// aberta, e a nota varre o texto inteiro da fonte. O texto nao muda depois de
// a fonte entrar; mudam a lista (geracao), a duracao conhecida e a preferencia
// de idioma — qualquer uma delas zera o cache.
static pthread_mutex_t notaTrava = PTHREAD_MUTEX_INITIALIZER;
static FonteNota *notaCache;
static int notaCacheN, notaCacheCap;
static unsigned notaCacheGer;
static double notaCacheDur;
static char notaCacheIdioma[16];
static double duracaoDaLista(void) {
  double seg = 0;
  pthread_mutex_lock(&fitMetaTrava);
  if (alvoLista[0])
    for (int i = 0; i < FIT_DUR_SLOTS; i++)
      if (!strcmp(fitDur[i].alvo, alvoLista)) {
        seg = fitDur[i].midiaSeg ? fitDur[i].midiaSeg : fitDur[i].metaSeg;
        break;
      }
  pthread_mutex_unlock(&fitMetaTrava);
  return seg;
}
static const char *idiomaPreferidoFonte(void) {
  const char *c = ajustes_fonte_idioma_audio() ? ling_audio() : "";
  return c ? c : "";
}
static int faixaIdiomaInformado(const char *raw, size_t n);
static const char *faixaIdiomaDoNome(const char *raw);
static size_t faixaIdiomaEtiqueta(const char *raw, char *codigo, size_t tam);
// O audio que o addon DECLAROU (audioIdiomas) contra a preferencia: 1 se ha
// lista, com *nivel = FN_IDIOMA_EXPLICITO quando a preferencia esta nela.
static int idiomaDeclaradoNota(const Stream *s, const char *pref, int *nivel) {
  const char *p = s->audioIdiomas;
  const char *fim = p + strnlen(p, sizeof s->audioIdiomas);
  int lista = 0;
  *nivel = FN_IDIOMA_NADA;
  while (p < fim) {
    const char *f = memchr(p, ',', (size_t)(fim - p)), *ate = f ? f : fim;
    char raw[sizeof s->audioIdiomas + 1], codigo[32];
    const char *cod;
    size_t len;
    while (p < ate && isspace((unsigned char)*p)) p++;
    while (ate > p && isspace((unsigned char)ate[-1])) ate--;
    len = (size_t)(ate - p);
    memcpy(raw, p, len); raw[len] = 0;
    if (faixaIdiomaInformado(raw, len)) {
      lista = 1;
      cod = faixaIdiomaDoNome(raw);
      if (!cod && faixaIdiomaEtiqueta(raw, codigo, sizeof codigo)) cod = codigo;
      if (cod && ling_casa(cod, pref)) *nivel = FN_IDIOMA_EXPLICITO;
    }
    p = f ? f + 1 : fim;
  }
  return lista;
}
static void notaAvaliar(const Stream *s, double dur, const char *idioma, FonteNota *nt) {
  FonteNotaEntrada e;
  memset(&e, 0, sizeof e);
  e.rotulo = s->rotulo; e.descricao = s->descricao; e.arquivo = s->arquivo;
  e.altura = s->altura; e.bytes = s->tamanhoBytes; e.tamanhoMB = s->tamanhoMB;
  e.duracaoSeg = dur; e.idiomaPref = idioma;
  if (idioma[0]) e.temIdiomaDeclarado = idiomaDeclaradoNota(s, idioma, &e.idiomaDeclarado);
  // Dicas dos selos: cobrem o `title` do addon, que o parser so guarda quando
  // falta a descricao (fontenota.h).
  { uint64_t b = s->badges;
    e.tierDica = b & badges_bit("q-remux") ? FN_TIER_REMUX : b & badges_bit("q-bluray") ? FN_TIER_BLURAY
               : b & badges_bit("q-webdl") ? FN_TIER_WEBDL : b & badges_bit("q-webrip") ? FN_TIER_WEBRIP : 0;
    e.audioDica = b & (badges_bit("a-truehd") | badges_bit("a-truehd-dv") | badges_bit("a-dtshdma") |
                       badges_bit("a-dtsx")) ? FN_AUD_SEM_PERDA
                : b & (badges_bit("a-atmos") | badges_bit("a-atmos-dv") | badges_bit("a-ddp") | badges_bit("a-dd") |
                       badges_bit("a-dd-dv") | badges_bit("a-dts") | badges_bit("a-dtshd")) ? FN_AUD_SURROUND : 0;
    e.codecDica = b & badges_bit("co-x265") ? FN_CODEC_HEVC : b & badges_bit("co-av1") ? FN_CODEC_AV1
                : b & badges_bit("co-x264") ? FN_CODEC_AVC : 0; }
#ifdef NV_LINUX_DESKTOP
  e.semHi10p = 0;   // o desktop decodifica em software
#else
  e.semHi10p = 1;   // TV/Android: Hi10P nao tem decodificador de hardware
#endif
  fontenota_avaliar(&e, nt);
}
static void notaDe(const Stream *s, FonteNota *nt) {
  double dur = duracaoDaLista();
  const char *idioma = idiomaPreferidoFonte();
  int i = lista && s >= lista && s < lista + n ? (int)(s - lista) : -1;
  if (i < 0) { notaAvaliar(s, dur, idioma, nt); return; }
  pthread_mutex_lock(&notaTrava);
  if (notaCacheGer != listaGeracao || notaCacheDur != dur || strcmp(notaCacheIdioma, idioma)) {
    notaCacheN = 0; notaCacheGer = listaGeracao; notaCacheDur = dur;
    snprintf(notaCacheIdioma, sizeof notaCacheIdioma, "%s", idioma);
  }
  if (i >= notaCacheN) {
    if (n > notaCacheCap) {
      FonteNota *nv = realloc(notaCache, sizeof *nv * (size_t)n);
      if (!nv) { pthread_mutex_unlock(&notaTrava); notaAvaliar(s, dur, idioma, nt); return; }
      notaCache = nv; notaCacheCap = n;
    }
    while (notaCacheN <= i) { notaAvaliar(&lista[notaCacheN], dur, idioma, &notaCache[notaCacheN]); notaCacheN++; }
  }
  *nt = notaCache[i];
  pthread_mutex_unlock(&notaTrava);
}
int stream_kbps(const Stream *s) {
  FonteNota nt;
  if (!s) return 0;
  notaDe(s, &nt);
  return nt.kbps;
}
int stream_kbps_atual(void) { return stream_kbps(stream_item(stream_atual())); }
// Evidencia + idioma de uma fonte, para comparar duas da mesma resolucao
// (memoria do automatico, stream_grupo_sem_perda).
// Evidence gap allowed before automatic memory yields to the current winner.
#define STREAM_MEMORIA_MARGEM 300
static long notaComparavel(const Stream *s) {
  FonteNota nt;
  notaDe(s, &nt);
  return fontenota_evidencia(&nt) + nt.ptsIdioma;
}

// QUALIDADE do modo Equilibrio e Qualidade maxima, sempre < 50000 (as multas de
// origem/cache/teto abaixo sao >= 140000, entao nenhum HDR compensa um plugin
// ou uma fonte fora de cache).
static long qualidade(const Stream *s, int modo) {
  int h = nivelHdr(s), pref = ajustes_fonte_hdr(), d = degrauRes(s);
  long q;
  if (pref == 1) h = 0;                                   // Indiferente
  if (pref == 2) { q = d * 10000L - (h ? 3000 : 0); h = 0; }   // Evitar: SDR no mesmo degrau
  else if (modo == 0) q = (d + (h > 0)) * 10000L + h * 1200L;  // Equilibrio: HDR vale um degrau
  else q = d * 10000L + h * 1500L;                             // Maxima: resolucao, depois formato
  q += s->altura / 10;
  if (s->mp4) q += 300;
  if (s->dolbyAtmos && ajustes_dolby_atmos()) q += 200;
  // Tipo de lancamento, bitrate, audio, codec e idioma, DENTRO do degrau: um
  // REMUX 1080p passa do WEB-DL 1080p, nunca de um 4K (fontenota_somar).
  { FonteNota nt; notaDe(s, &nt); q = fontenota_somar(q, &nt, 1); }
  return q;
}

#ifdef NV_TPK
// SAMSUNG NAO TOCA DTS NEM TRUEHD (#313; specs oficiais 2018+). Fonte cujo
// unico audio anunciado e DTS/DTS-HD/TrueHD abre mudo no .tpk. O selo vem do
// nome do arquivo: Atmos fica de fora (pode ser DD+ ou TrueHD) e qualquer selo
// Dolby Digital junto do DTS (nome com os dois) tira a multa. Pesa mais que um
// degrau de resolucao (10000) para o 1080p com AC3 passar na frente do 4K mudo,
// e continua longe das multas de cache/origem (>= 140000): so desempata a fila.
static long penalAudioTv(const Stream *s) {
  uint64_t recusa = badges_bit("a-dts") | badges_bit("a-dtshd") | badges_bit("a-dtshdma") |
                              badges_bit("a-dtsx") | badges_bit("a-truehd") | badges_bit("a-truehd-dv");
  uint64_t toca = badges_bit("a-dd") | badges_bit("a-ddp") | badges_bit("a-dd-dv") |
                            badges_bit("a-atmos") | badges_bit("a-atmos-dv");
  return (s->badges & recusa) && !(s->badges & toca) ? 20000 : 0;
}
#endif

// AS MULTAS de pontos() (teto, cache, origem, P2P, StreamFit, sem resolucao),
// em separado: o "MP4 primeiro" da LG (mp4PrimeiroNaFaixa) so reordena fontes
// com as MESMAS multas — e desempate, nunca passa por cima delas.
static long multasDeAlvo(const Stream *s, const char *alvo) {
  long m = 0;
#ifdef NV_TPK
  m += penalAudioTv(s);
#endif
  // ACIMA DO TETO vai para o fim da fila, e nao para fora dela: o teto e
  // preferencia, nao filtro. Uma lista em que so ha 4K e com teto de 1080p tem
  // de continuar tocando — em 4K, com uma linha no log dizendo por que.
  // SEM RESOLUCAO (0p) vem depois de toda fonte com resolucao no mesmo estado de
  // cache: a altura desconhecida nao e prova de nada (#284). Maior que a
  // qualidade (< 50000), menor que cache/origem/teto.
  if (s->altura <= 0) m += 60000;
  if (!cabeNoTeto(s)) m += 1000000;
  // Fora de cache conhecido tambem sai do automatico (foraDoAuto, #402).
  // O peso continua util para quem inspeciona a pontuacao de uma fonte.
  if (s->foraCache) m += 500000;
  // P2P do servidor de streaming: o fim da fila. O automatico nem chega a
  // toca-lo (nao ha debrid que o resolva), mas a ORDEM da folha tambem conta:
  // link direto primeiro, torrent sem garantia de peers por ultimo.
  if (soP2P(s)) m += 600000;
  // ORIGEM, depois de qualidade/HDR/cache (R9): o plugin so ganha de uma fonte
  // de addon que esta FORA do cache (-500000, que so abre um aviso de 8 s) ou
  // que estoura o teto; de qualquer fonte de addon em cache, de qualquer
  // altura, ele perde. Sem outra opcao ele toca como sempre.
  if (ehPlugin(s)) m += 200000;
  // MEDIDA PESADA PARA A CONEXAO: abaixo de toda fonte normal (4K DV MP4
  // inteiro soma 137 mil), acima do plugin. So com medida confiavel.
  else if (ajustes_fonte_prioridade() != 1 && fitPesadaAutoAlvo(s, alvo)) m += 140000;
  return m;
}

static long pontosDoAlvo(const Stream *s, const char *alvo) {
  long p = 0;
  // DOLBY VISION SO VALE PONTO EM MP4 — e isto e medida, nao teoria.
  //
  // Marcado no aparelho do dono (LG C9, webOS 4.10) tocando um MKV que o addon
  // anunciava como DV:
  //   hdr do pipeline: HDR10 (fonte DV=1)
  // A TV REBAIXOU para HDR10. E o comportamento ja relatado para Matroska —
  // webOS aciona DV nativo em MP4 e cai para HDR10 em MKV — agora confirmado
  // aqui em vez de citado.
  //
  // O que isso significa na pratica: num perfil 5 a camada base NAO e
  // compativel com HDR10 (e IPT-PQ), entao decodifica-la como HDR10 produz
  // exatamente as cores lavadas que o dono relatou. Preferir a versao DV em
  // MKV era escolher, de proposito, o arquivo que fica PIOR nesta TV.
  //
  // Nao ha como consertar a decodificacao pelo caminho da URI: o Kodi so
  // resolve descartando a camada de realce e reescrevendo o RPU, o que exige
  // demuxar e alimentar o pipeline por buffer — outro projeto, ja registrado em
  // video.c. O que ESTA ao alcance e parar de premiar a fonte que nao serve.
  { int modo = ajustes_fonte_prioridade();
    if (modo == 2) {
      // COMECAR RAPIDO: o que abre depressa na conexao desta TV. Resolucao
      // conta por degrau (nao pula 4K na frente de tudo), e cada GB do arquivo
      // custa 4000, ate 40000: um 1080p de 4 GB passa na frente de um 4K de
      // 60 GB. Cache e origem seguem decidindo antes (multas abaixo) e o
      // StreamFit rebaixa a fonte que a medida confiavel diz que nao cabe. O
      // formato so desempata (Preferir +, Evitar -).
      long gb = (long)(s->tamanhoBytes >> 30);
      p += degrauRes(s) * 10000L + s->altura / 10;
      if (s->mp4) p += 300;
      p -= gb > 10 ? 40000 : gb * 4000;
      { int pref = ajustes_fonte_hdr(), h = nivelHdr(s);
        if (pref == 0) p += h * 50; else if (pref == 2 && h) p -= 50; }
      // Sem a evidencia de qualidade (o modo e abrir rapido), mas com o idioma
      // preferido e a compatibilidade (Hi10P, 4K upscale).
      { FonteNota nt; notaDe(s, &nt); p = fontenota_somar(p, &nt, 0); }
    } else p += qualidade(s, modo);
  }
#ifdef NV_VIDAA
  { unsigned k;
    for (k = 0; k < N_REGRAS_VIDAA; k++)
      if (REGRAS_VIDAA[k].bate(s)) p += REGRAS_VIDAA[k].pontos;
  }
#endif
  p -= multasDeAlvo(s, alvo);
  // SERVIDOR PESSOAL (D2): acima de qualquer soma de addon, inclusive das
  // multas (teto, cache, P2P), e entre as copias do servidor Direct play >
  // Direct stream > Transcode, depois a qualidade.
  if (ehServidor(s)) {
    const char *m = strchr(s->bingeGroup, '|');
    p += 10000000L + (m && metodoServidorIgual(m + 1, "DirectPlay") ? 3000000L :
                      m && metodoServidorIgual(m + 1, "DirectStream") ? 2000000L : 0);
    if (!cabeNoTeto(s)) p += 1000000;   // sem teto de qualidade para a copia de casa
  }
  return p;
}
static long pontos(const Stream *s) { return pontosDoAlvo(s, NULL); }

long stream_pontos(const Stream *s) { return s ? pontos(s) : 0; }

// LG, AUTO-PLAY: MP4 PRIMEIRO NA MESMA FAIXA DE RESOLUCAO (pedido do dono,
// 2.0.3, C9). Com auto-play ligado, HDR em "Preferir" e Dolby Vision ligado, o
// MP4 vem antes de MKV e outros DA MESMA faixa (degrauRes) — ate de DV em MKV:
// MP4 DV > MP4 HDR > MP4 SDR > o resto pela regra de sempre. Na LG o MP4 abre
// direto no player da TV, com o DV dela; o MKV DV depende do nosso demux.
//   * nunca desce de resolucao: so reordena dentro da faixa, e o MP4 sobe so
//     ate logo acima da melhor nao-MP4 da faixa (um 4K MKV que ganhava de toda
//     a faixa 1080p continua ganhando de um 1080p MP4);
//   * as regras de auto-play (grupo do fonteregra) e as multas (cache, origem,
//     teto, StreamFit) ficam acima: so fontes do mesmo grupo e com as mesmas
//     multas entram na comparacao;
//   * Samsung (.tpk/.wgt), Android e o desktop Linux: nada muda.
static int lgMp4Primeiro(void) {
#if NV_STREAMS_LG
  return !ajustes_fonte_manual() && ajustes_fonte_hdr() == 0 && ajustes_dolby_vision();
#else
  return 0;
#endif
}
// 0 = nao e MP4; 1 MP4 SDR, 2 MP4 HDR, 3 MP4 com DV que esta TV toca.
static int classeMp4(const Stream *s) {
  int h;
  if (!stream_e_mp4(s)) return 0;
  h = nivelHdr(s);
  return h == 4 ? 3 : h > 0 ? 2 : 1;
}
// `pts` (na ordem de `idx`, ou de ORD(q) com idx NULL) e ajustado no lugar:
// em cada (grupo, faixa, multas) com alguma nao-MP4 elegivel, os MP4 sobem
// para logo acima da melhor delas, em ordem de classe e depois de pontos. So
// sobe, nunca desce. `grp` e `excl` podem ser NULL. Devolve quantos subiram.
static int mp4PrimeiroNasFontes(const Stream *fontes, const char *alvo, const int *idx, long *pts, const signed char *grp,
                              const unsigned char *excl, int total) {
  int q, r, subiram = 0;
  long *orig;
  if (total < 2) return 0;
  // A comparacao e sobre os pontos de ANTES: o MP4 que ja subiu nao muda o
  // degrau dos outros.
  orig = malloc(sizeof *orig * (size_t)total);
  if (!orig) return 0;
  memcpy(orig, pts, sizeof *orig * (size_t)total);
  for (q = 0; q < total; q++) {
    const Stream *s = &fontes[idx ? idx[q] : ORD(q)];
    int g = grp ? grp[q] : 0, d = degrauRes(s), c = classeMp4(s), acima = 0;
    long mq = multasDeAlvo(s, alvo), teto = 0, novo;
    int temNao = 0, hdrNaoMp4 = 0;
    if (!c || (excl && excl[q]) || g < 0) continue;
    for (r = 0; r < total; r++) {
      const Stream *o = &fontes[idx ? idx[r] : ORD(r)];
      int co;
      if (r == q || (excl && excl[r]) || (grp ? grp[r] : 0) != g || degrauRes(o) != d ||
          multasDeAlvo(o, alvo) != mq) continue;
      co = classeMp4(o);
      if (!co) {
        if (!temNao || orig[r] > teto) teto = orig[r];
        temNao = 1;
        if (nivelHdr(o) >= 2) hdrNaoMp4 = 1;
        continue;
      }
      // Outro MP4 da mesma faixa: quantos ficam ABAIXO deste (classe, pontos,
      // e a ordem da lista no empate) decide o degrau dele acima da nao-MP4.
      if (co < c || (co == c && (orig[r] < orig[q] || (orig[r] == orig[q] && r > q)))) acima++;
    }
    if (!temNao) continue;
    // Profile 5 has no HDR10 base; automatic promotion cannot put it ahead of
    // an HDR10 non-MP4 in the same band (IPT-PQ washes out).
    if (perfil5(s) && hdrNaoMp4) {
      if (teto < orig[q]) { pts[q] = teto; subiram++; }
      continue;
    }
    novo = teto + 1 + acima;
    if (novo > orig[q]) { pts[q] = novo; subiram++; }
  }
  free(orig);
  return subiram;
}
static int mp4PrimeiroNaFaixa(const int *idx, long *pts, const signed char *grp,
                              const unsigned char *excl, int total) {
  return mp4PrimeiroNasFontes(lista, NULL, idx, pts, grp, excl, total);
}
#ifdef NV_PLAYHISTORICO_ATIVO
// O histórico só resolve empates que restaram após as regras da plataforma.
// Respeita as duas formas de ordem explícita e a escolha manual da pessoa.
static void historicoDesempatar(const Stream *fontes, int *ordem, int total, int pref,
                                const long *pts, const signed char *grp,
                                const unsigned char *acima, const unsigned char *excl,
                                int modo, int ordemUso) {
  if (modo == FONTEAUTO_MELHOR && !ordemUso && !ordemDoAddon() && !ajustes_fonte_manual())
    playhistorico_ordenar(fontes, ordem, total, pref, pts, grp, acima, excl);
}
#endif
static const char *nomeFaixa(const Stream *s) {
  static const char *const N[] = { "SD", "720p", "1080p", "2160p" };
  return N[degrauRes(s)];
}

// QUAIS FONTES O AUTOMATICO PODE TOCAR, E EM QUE ORDEM DE GRUPO (#202). A
// regra e de fonteregra.h; aqui so o texto que a regex le (o mesmo do
// oficial: addon, nome, titulo/descricao e url) e um cache por indice, porque
// autoParcialPronto pergunta a cada quadro e a regex custa. O cache cai com a
// lista nova (geracao), com a regra mudada (versao) ou com Ajustes mudados.
static FonteRegraCfg regraCfg(void) {
  FonteRegraCfg c;
  c.escopo = ajustes_fonte_escopo();
  c.regexModo = ajustes_fonte_regex_modo();
  c.usarOutros = ajustes_fonte_usar_outros();
  return c;
}
static pthread_mutex_t grupoTrava = PTHREAD_MUTEX_INITIALIZER;
static signed char *grupoCache;
static int grupoCacheN, grupoCacheCap;
static unsigned grupoCacheGer, grupoCacheVer;
static FonteRegraCfg grupoCacheCfg;
static int grupoDaFonte(const FonteRegraCfg *c, const Stream *s) {
  char t[sizeof s->provedor + sizeof s->rotulo + sizeof s->descricao + sizeof s->arquivo + 1200];
  // O hash so entra quando existe, como no oficial (streamSearchableText): com
  // " %s" vazio o texto terminava em espaco e "\.mkv$" nunca casava.
  snprintf(t, sizeof t, "%s %s %s %s %.1024s%s%s", s->provedor, s->rotulo, s->descricao,
           s->arquivo, s->url, s->infoHash[0] ? " " : "", s->infoHash);
  return fonteregra_grupo(c, s->provedor, ehPlugin(s), t);
}
// Chamar com a lista estavel (verTrava, ou o fio da tela que e quem a troca).
static int grupoDe(int i) {
  if (i >= 0 && i < n && lista[i].filtro.naoVod) return 0;
  FonteRegraCfg c = regraCfg();
  unsigned v = fonteregra_versao();
  int g;
  if (i < 0 || i >= n) return -1;
  pthread_mutex_lock(&grupoTrava);
  if (grupoCacheGer != listaGeracao || grupoCacheVer != v ||
      memcmp(&grupoCacheCfg, &c, sizeof c)) {
    grupoCacheN = 0; grupoCacheGer = listaGeracao; grupoCacheVer = v; grupoCacheCfg = c;
  }
  if (i >= grupoCacheN) {
    if (n > grupoCacheCap) {
      signed char *nv = realloc(grupoCache, (size_t)n);
      if (!nv) { pthread_mutex_unlock(&grupoTrava); return grupoDaFonte(&c, &lista[i]); }
      grupoCache = nv; grupoCacheCap = n;
    }
    while (grupoCacheN < n) { grupoCache[grupoCacheN] = (signed char)grupoDaFonte(&c, &lista[grupoCacheN]); grupoCacheN++; }
  }
  g = grupoCache[i];
  pthread_mutex_unlock(&grupoTrava);
  return g;
}
int stream_grupo_regra(int i) { return grupoDe(i); }
// A ultima escolha nao achou candidata SO por causa das regras (#202): ha
// fonte nao excluida, mas nenhuma e permitida. app.c abre a folha de fontes,
// como o oficial faz quando o auto-play nao acha nada.
static volatile int regraBloqueou;
int stream_regra_bloqueou(void) { return regraBloqueou; }
// Only ALLOWED add-ons/plugins hold the pick (owner 26/11): one that only
// enters as "use others if none" (FR_GRUPO_OUTROS) never makes it wait.
static int pendenteGrupoCb(const char *nome, int plugin, void *u) {
  int g = fonteregra_grupo_pendente((const FonteRegraCfg *)u, nome, plugin);
  return g >= FR_GRUPO_OUTROS ? -1 : g;
}
// A posicao, na ordem dos add-ons, do melhor add-on que ainda nao respondeu
// (FR_ORDEM_SEM = fora da ordem; quem nunca toca por regra nao conta).
static int pendenteRankCb(const char *nome, int plugin, void *u) {
  if (pendenteGrupoCb(nome, plugin, u) < 0) return -1;
  return fonteregra_ordem_rank(nome);
}
int  stream_cabe_no_teto(const Stream *s) { return s ? cabeNoTeto(s) : 1; }
// O add-on `nome` pode dar fonte ao automatico ("Fontes do auto-play")? Para
// app.c so esperar pela fonte lembrada quando ela poderia ser escolhida.
// Only ALLOWED add-ons count: a "use others" one never holds the pick.
int  stream_addon_no_escopo(const char *nome) {
  FonteRegraCfg rc = regraCfg();
  if (!nome || !nome[0]) return 0;
  return pendenteGrupoCb(nome, 0, &rc) >= 0 || pendenteGrupoCb(nome, 1, &rc) >= 0;
}

// Endereco de aviso e nao de conteudo. Estes dois foram MEDIDOS no aparelho:
// o AIOStreams manda para slate.m3u8/slate.mp4 ("This playback link couldn't be
// verified") quando o link expirou, e o Debridio para downloading.mp4 quando o
// arquivo ainda nao esta em cache no Real-Debrid. Os dois sao MP4 validos de
// ~120s que TOCAM NORMALMENTE — nao ha erro para detectar, so o endereco.
static int enderecoDeAviso(const char *u) {
  u = nv_media_url(u);
  return strstr(u, "downloading.mp4") || strstr(u, "/slate") ||
         strstr(u, "slate.mp4") || strstr(u, "slate.m3u8") ? 1 : 0;
}

int stream_fonte_disponivel(const Stream *s) {
  return s && (s->url[0] || s->infoHash[0]) && fonteOferecida(s) && !ehInformativa(s) && !foraCacheNoAuto(s) &&
    !enderecoDeAviso(s->url);
}
int stream_filme_consultar(const AddonsConsulta *consulta, const char *id,
                           int (*cancelado)(void *), void *ctx) {
  return addons_consulta_filme(consulta, id, cancelado, ctx);
}
int stream_filme_fontes(const char *id) {
  if (!id || !*id || strcmp(id, alvoLista) || addons_ocupado()) return -1;
  // Chamada a cada quadro pela pagina do titulo: so reconta quando a lista, a
  // folha (foraCache etc.) ou os servicos mudam (PR 760, ORC-MaxDewald). `n`
  // entra na chave porque addons que chegam aumentam a lista na mesma geracao.
  static unsigned ger, rev; static int deb = -1, p2p = -1, nAnt = -1, qtd;
  int res;
  pthread_mutex_lock(&verTrava);
  {
    unsigned r = atomic_load(&folhaRevisao);
    int d = debrid_ativo(), p = p2p_ativo();
    if (ger != listaGeracao || rev != r || deb != d || p2p != p || nAnt != n) {
      ger = listaGeracao; rev = r; deb = d; p2p = p; nAnt = n; qtd = 0;
      for (int i = 0; i < n; i++) if (stream_fonte_disponivel(&lista[i])) qtd++;
    }
    res = qtd;
  }
  pthread_mutex_unlock(&verTrava);
  return res;
}

// PLAYLIST HLS SEM UM SEGMENTO SEQUER e fonte MORTA, e ela passava na
// verificacao.
//
// MEDIDO na LG, canal da FrostView que o dono relatou como "nao toca mais": o
// proxy devolve HTTP 200, `application/vnd.apple.mpegurl`, 98 bytes:
//     #EXTM3U
//     #EXT-X-VERSION:3
//     #EXT-X-TARGETDURATION:2
//     #EXT-X-MEDIA-SEQUENCE:0
//     #EXT-X-PLAYLIST-TYPE:LIVE
// Cabecalho e mais nada — nenhum #EXTINF, nenhum .ts, nenhuma variante. A
// origem (praia13.com) responde 522, ou seja o canal caiu e o proxy passou a
// servir um esqueleto. rede_url_final so pergunta "a URL resolve?", e resolve:
// a fonte era marcada OK, ia para o pipeline, e o webOS respondia
// `errorCode 100 "Playing error"` — que e o sintoma sem nenhuma pista.
// Outro canal do mesmo addon devolve 1585 bytes e toca, entao isto separa
// fonte morta de fonte viva no mesmo servidor.
//
// So para .m3u8: o custo e um GET de poucos KB na fonte que ja ia ser usada, e
// so acontece na candidata que chegou ate aqui. MP4 continua julgado pelo
// endereco, como antes.
static int playlistVazia(const char *url, const char *cabecalhos) {
  char *corpo;
  const char *vetor[8];
  char copia[512];
  long n = 0;
  int vazia, status = 0, nc = 0;
  url = nv_media_url(url);
  if (!strstr(url, ".m3u8") && !strstr(url, "m3u8")) return 0;
  // Os cabecalhos que o addon exigiu (behaviorHints.proxyHeaders). Sem eles um
  // CDN que confere Referer devolve 403 — medido: 403 sem, 200 com.
  if (cabecalhos && *cabecalhos) {
    char *l, *ctx = NULL;
    snprintf(copia, sizeof copia, "%s", cabecalhos);
    for (l = strtok_r(copia, "\n", &ctx); l && nc < 7; l = strtok_r(NULL, "\n", &ctx))
      vetor[nc++] = l;
  }
  vetor[nc] = NULL;
  corpo = rede_baixar_st(url, 8, nc ? vetor : NULL, &status);
  if (corpo) n = (long)strlen(corpo);
  if (!corpo) return 0;    // nao baixou: nao e prova de vazia, deixa passar
  // STATUS FORA DE 2xx NAO E PLAYLIST VAZIA — E RECUSA, E O CORPO E A PAGINA DE
  // ERRO.
  //
  // Este ramo e o defeito do relato de 17/09 no alvo Samsung. La a requisicao
  // sai por XHR, e o navegador PROIBE definir Referer, Origin e User-Agent:
  // os cabecalhos acima sao ignorados em silencio e o CDN responde 403. O corpo
  // do 403 (4,5 KB de HTML) voltava como se fosse a playlist, nao tinha
  // #EXTINF, e o canal era marcado "fora do ar" ANTES de o AVPlay tentar —
  // que e quem realmente sabe mandar cabecalho na TV. A tela dizia "nao foi
  // possivel abrir a fonte" sem nunca ter tentado abrir.
  //
  // Deixar passar e o certo: esta funcao existe para descartar canal
  // comprovadamente morto, e 403 nao prova isso.
  if (status && (status < 200 || status >= 300)) {
    printf("[fonte] playlist respondeu HTTP %d, nao julgo (pode ser cabecalho que o player manda)\n",
           status);
    free(corpo);
    return 0;
  }
  // Um segmento (#EXTINF) ou uma variante (#EXT-X-STREAM-INF) bastam. A lista
  // mestre so tem variantes; a de midia so tem segmentos.
  vazia = !strstr(corpo, "#EXTINF") && !strstr(corpo, "#EXT-X-STREAM-INF");
  if (vazia)
    printf("[fonte] playlist sem segmento (%ld B)\n", n);
  free(corpo);
  return vazia;
}

// VERIFICACAO DAS CANDIDATAS: EM SERIE, E SO ATE A PRIMEIRA QUE SERVE — #130.
//
// HISTORICO, para ninguem desfazer por velocidade. Ate a 1.4.3 isto era um
// lote de 4 fios sobre ate 8 candidatas (+ a preferida). A regra de escolha era
// a mesma ("a de maior pontuacao que resolve"), so que os 4 fios saiam JUNTOS
// e cada um, ao terminar, pegava a proxima da fila enquanto a primeira ainda
// nao tinha resposta. Com a primeira sendo um torrent lento no TorBox (cache,
// createtorrent, ate 3 olhadas no mylist, requestdl), os outros tres fios
// passavam por 4, 5, 6... Resultado no painel do relator do #130: SEIS
// arquivos da Lioness carregados para UMA reproducao — e cada um conta na cota
// do mes do servico.
//
// Conferir uma candidata de debrid nao e so perguntar. O GET com Range que
// rede_url_final faz no link de reproducao do AIOStreams e o que manda o
// AIOStreams adicionar o torrent na conta; o infoHash sem url passa por
// debrid_resolver, que faz createtorrent/addMagnet. Nos dois casos a conta da
// pessoa ganha um arquivo.
//
// O QUE A SERIE CUSTA EM TEMPO: nada, quando a primeira serve — o lote tambem
// esperava o veredito da PRIMEIRA DA ORDEM antes de decidir (issue #61). So
// quando ha falhas na frente elas passam a somar em vez de se sobrepor, e a
// falha tipica (fora de cache, aviso, 4xx) responde em segundos.
//
// A fila e montada por fonteauto.c: no modo "Primeira da lista" ela tem UMA
// candidata, e nenhuma outra URL e tocada.
#define VER_MAX  16

// Cada fio escreve somente sua posição. O leitor só examina as respostas
// se as três já tiverem sido publicadas sob a trava de fonteparalela.
enum { SONDA_INCERTA, SONDA_AUSENTE, SONDA_VIDEO };
typedef struct { int indice[3], prova[3]; } SondasCorte;

// A lista pode ser trocada por stream_definir_lista enquanto uma candidata e
// conferida fora da trava. A geracao diz se o indice ainda e da mesma lista;
// sem ela, a url resolvida de um episodio ia parar na linha de mesmo numero
// do episodio seguinte.
typedef struct {
  unsigned geracao; _Atomic int abortou; unsigned rodada; int antecipada; uint64_t sessao;
  FonteFiltroConfig filtro;
  SondasCorte *sondas;
  int (*cancelado)(void *);
  void *ctx;
} Conferencia;
// Voltar invalida o pedido de VOD sem necessariamente trocar perfil ou lista.
// Consultar fora de verTrava, inclusive ao voltar de cada operação de rede.
static int pedidoVODCancelado(Conferencia *c) {
  if (!c->cancelado || !c->cancelado(c->ctx)) return 0;
  c->abortou = 1;
  return 1;
}
// A CONFERENCIA DA CORRIDA PARALELA mora no heap, com contagem: os fios de
// fonteparalela que ainda conferem quando ela volta continuam lendo e
// escrevendo nela (c->abortou, c->rodada). Na pilha de stream_primeira_boa, o
// quadro ja estava desfeito — o ASAN pegou SEGV em verificarOuParar no Mac.
// Duas referencias: a de quem pediu e a da corrida (solta pelo ultimo fio).
typedef struct { Conferencia c; _Atomic int refs; SondasCorte sondas; } ConfDona;
static void soltarConf(void *u) {
  ConfDona *d = u;   // `c` e o primeiro campo: o ponteiro e o mesmo
  if (atomic_fetch_sub(&d->refs, 1) == 1) free(d);
}

#ifdef NV_VIDAA
__attribute__((unused))
#endif
static int resolverUrlStatus(const char *url, const char *cabecalhos, int segundos,
                             char *fim, unsigned tam, char *mime, unsigned mimeTam, long *corpo, int *status) {
  const char *vetor[8];
  char copia[512];
  int nc = 0, http = 0;
  if (status) *status = -1;
  if (stream_url_eh_nzb(url)) return 0;
#ifdef __EMSCRIPTEN__
  int restrito = 0;
#endif
  if (cabecalhos && *cabecalhos) {
    char *l, *ctx = NULL;
    snprintf(copia, sizeof copia, "%s", cabecalhos);
    for (l = strtok_r(copia, "\n", &ctx); l && nc < 7; l = strtok_r(NULL, "\n", &ctx)) {
      vetor[nc++] = l;
#ifdef __EMSCRIPTEN__
      if (!strncasecmp(l, "Referer:", 8) || !strncasecmp(l, "Origin:", 7) ||
          !strncasecmp(l, "User-Agent:", 11)) restrito = 1;
#endif
    }
  }
  vetor[nc] = NULL;
  // O tipo e o tamanho do corpo vem da MESMA sonda: nenhum pedido a mais.
  int resolveu = rede_url_final_tipo(url, segundos, nc ? vetor : NULL, fim, tam, &http, mime, mimeTam, corpo);
  if (status) *status = http;
  if (resolveu) return !stream_url_eh_nzb(fim);
#if defined(__EMSCRIPTEN__) && !defined(NV_VIDAA)
  // Fetch status 0 is inconclusive: CORS/TLS in the browser does not prove
  // that the native AVPlay transport cannot open the original URL.
  if (!http && strlen(url) < tam) {
    memcpy(fim, url, strlen(url) + 1);
    if (mime && mimeTam) mime[0] = 0;
    if (corpo) *corpo = -1;
    return 1;
  }
#endif
#ifdef __EMSCRIPTEN__
  // XHR nao manda estes cabecalhos; AVPlay manda. A recusa nao prova que a
  // fonte morreu (mesmo contrato de playlistVazia). 5xx nao entram aqui.
  if ((http == 401 || http == 403) && restrito && strlen(url) < tam) {
    memcpy(fim, url, strlen(url) + 1);
    printf("[fonte] sonda HTTP %d com cabecalho controlado pelo navegador: quem decide e o player\n", http);
    return 1;
  }
#endif
  return 0;
}

static int resolverUrl(const char *url, const char *cabecalhos, int segundos,
                        char *fim, unsigned tam, char *mime, unsigned mimeTam, long *corpo) {
  return resolverUrlStatus(url, cabecalhos, segundos, fim, tam, mime, mimeTam, corpo, NULL);
}

void (*stream_cdn_lembrar)(const char *orig, const char *final, const char *cabecalhos, uint64_t sessao);
#ifdef NV_TPK
int (*stream_cdn_resolvido)(const char *, char *, unsigned) = cdnlink_resolvido;
#else
int (*stream_cdn_resolvido)(const char *, char *, unsigned);
#endif
void (*stream_foco_demorado)(const Stream *s);

// Negativa confirmada pelo debrid. A linha pode mudar de lugar no proximo
// montar(): a UI preserva o foco pelo indice da lista (#205).
static void marcarForaCacheDebrid(int i, const Conferencia *c) {
  pthread_mutex_lock(&verTrava);
  if (nv_perfil_fonte_atual(c->sessao) && listaGeracao == c->geracao && i >= 0 && i < n) {
    lista[i].foraCache = 1;
    lista[i].foraDebrid = 1;
    lista[i].cacheNativo = 0;
    atomic_fetch_add(&folhaRevisao, 1);
    scanInvalidar();
    atomic_store(&foraCacheFoco, i);
  }
  pthread_mutex_unlock(&verTrava);
}

static int verificarUma(int i, Conferencia *c) {
  char fim[NV_MEDIA_URL_MAX], url[NV_MEDIA_URL_MAX], cab[512], mime[96];
  int fileIdx, segundos, ok = 0;
  AddonModo modo;
  long corpo = -1;
  char infoHash[48];
  mime[0] = 0;
  pthread_mutex_lock(&verTrava);
  // Copia do que precisa, sob a trava: fora dela `lista[]` pode ser trocada.
  // Lista trocada por baixo: a candidata nao existe mais, e nada adiante dela
  // vale ser conferido — parar aqui e o que nao toca uma URL a toa.
  if (!nv_perfil_fonte_atual(c->sessao) || listaGeracao != c->geracao || i >= n) {
    c->abortou = 1;
    pthread_mutex_unlock(&verTrava);
    return 0;
  }
  if (stream_nzb_pendente(&lista[i]) ||
      (!canalFolha && !filtroPermiteStream(&c->filtro, &lista[i])) ||
      (!lista[i].filtro.naoVod && foraCacheNoAuto(&lista[i])) ||
      incompatOculta(&lista[i]) || excedeDecoder(&lista[i]) || fontesmortas_idade(&lista[i]) >= 0) {
    pthread_mutex_unlock(&verTrava); return 0;
  }
  snprintf(url, sizeof url, "%s", lista[i].url);
  snprintf(cab, sizeof cab, "%s", lista[i].cabecalhos);
  snprintf(infoHash, sizeof infoHash, "%s", lista[i].infoHash);
  segundos = stream_usenet_sonda_s(&lista[i]);
  modo = addonmodo_get(lista[i].addonIdentidade);
  fileIdx = lista[i].fileIdx;
#if NV_PROVA_RECENTE
  int provada = !canalFolha && tocouAgoraVale(url, c->geracao, c->sessao);
#endif
  pthread_mutex_unlock(&verTrava);

  if (pedidoVODCancelado(c)) return 0;
#if NV_PROVA_RECENTE
  if (provada) { printf("[fonte] %d tocou agora ha pouco, sem nova sonda\n", i); return 1; }
#endif
  // A limited account must never be probed beside its visible stream.
  // Playback performs the account check after closing the previous HTTP request.
  if (xtream_url_limitada(url)) return 1;
  if (!url[0] && infoHash[0]) {
    // Link recem-saido do unrestrict: nao precisa da segunda viagem abaixo.
    int fora = 0;
    if (modo == AM_P2P || modo == AM_DIRETO) return 0;
    int resolveu = debrid_resolver_cache(infoHash, fileIdx, url, sizeof url, &fora);
    if (pedidoVODCancelado(c)) return 0;
    if (resolveu) {
      pthread_mutex_lock(&verTrava);
      if (nv_perfil_fonte_atual(c->sessao) && listaGeracao == c->geracao && i < n) {
        snprintf(lista[i].url, sizeof lista[i].url, "%s", url);
        lista[i].appResolvido = 1;
        cacheConfirmar(&lista[i]); // o resolvedor cache-only ja confirmou, sem nova consulta
        ok = 1;
      } else c->abortou = 1;
      pthread_mutex_unlock(&verTrava);
    } else {
      if (fora) marcarForaCacheDebrid(i, c);
      printf("[fonte] %d torrent nao resolveu no debrid\n", i);
    }
  } else if (!url[0]) {
    ok = 0;
  } else {
    // -1 so sai na VIDAA: url de video nunca passa pelo /v1/proxy, entao um
    // bloqueio de conteudo misto ou de CORS e rotineiro ali, nao prova de fonte
    // morta. Mesma politica de playlistVazia: sem como conferir, presume viva.
    // Sem tipo/tamanho do corpo ali (mime vazio, corpo -1): naovideo_mime nao pega.
#ifdef NV_VIDAA
    int r = rede_url_final_vidaa(url, segundos, fim, sizeof fim);
#else
    int httpFim;
    int r = resolverUrlStatus(url, cab, segundos, fim, sizeof fim, mime, sizeof mime, &corpo, &httpFim);
    // P_SERVE também aceita certos timeouts. Só uma resposta positiva da
    // própria sonda pode desempatar. A VIDAA não informa estes dados.
    if (c->sondas) for (int q = 0; q < 3; q++) if (c->sondas->indice[q] == i) {
      if (!r && (httpFim == 404 || httpFim == 410)) c->sondas->prova[q] = SONDA_AUSENTE;
      if (r > 0 && (httpFim == 200 || httpFim == 206) && corpo != 0 &&
          !strncasecmp(mime, "video/", 6) && mime[6]) c->sondas->prova[q] = SONDA_VIDEO;
      break;
    }
#endif
    if (pedidoVODCancelado(c)) return 0;
    if (r < 0) {
      printf("[fonte] %d sem confirmacao (bloqueio de rede na vidaa); presumindo viva\n", i);
      ok = 1;
    } else if (!r) {
#ifndef NV_VIDAA
      int curlFim = rede_url_final_curl ? rede_url_final_curl() : 0;
      int resolvido = curlFim == 28 && !httpFim && stream_cdn_resolvido && stream_cdn_resolvido(url, NULL, 0);
      ok = fa_manter_sem_resposta(curlFim, httpFim, i == c->antecipada, resolvido);
#endif
      if (!ok) printf("[fonte] %d nao resolveu\n", i);
    } else if (stream_url_eh_nzb(fim) || naovideo_mime(mime, fim, corpo)) {
      // Linha de aviso do addon (doacao, Discord, "indisponivel"): a URL leva a
      // uma pagina, nao a um video. Fica marcada na folha e o automatico passa
      // para a proxima da ordem da pessoa sem abrir o player.
      printf("[fonte] %d nao e video\n", i);
      fflush(stdout);
      pthread_mutex_lock(&verTrava);
      if (nv_perfil_fonte_atual(c->sessao) && listaGeracao == c->geracao && i < n) {
        lista[i].naoVideo = 1; atomic_fetch_add(&folhaRevisao, 1);
        scanInvalidar();   // #705: mutacao/configuracao invalida a varredura incremental
      }
      pthread_mutex_unlock(&verTrava);
    } else if (enderecoDeAviso(fim)) {
      printf("[fonte] %d e aviso\n", i);
    } else if (!nv_perfil_fonte_atual(c->sessao)) { c->abortou = 1;
    } else if (playlistVazia(fim, cab)) {
      printf("[fonte] %d tem playlist vazia (canal fora do ar)\n", i);
    } else {
      if (pedidoVODCancelado(c)) return 0;
      ok = 1;
      if (stream_cdn_lembrar) stream_cdn_lembrar(url, fim, cab, c->sessao);
    }
  }
  return ok;
}

// A MESMA CONFERENCIA de verificarUma, para uma URL avulsa (fontevolta.c):
// segue os redirecionamentos com um GET de 64 bytes e recusa o endereco de
// aviso do debrid e a playlist sem segmento. 5 s e nao 10: quem chama ja esta
// tocando a URL em paralelo e so quer saber cedo se ela morreu.
int stream_url_serve_prazo(const char *url, const char *cabecalhos, int prazoS) {
  uint64_t sessao = nv_perfil_sessao_ler();
  char fim[NV_MEDIA_URL_MAX], mime[96];
  long corpo = -1;
  int segundos = prazoS > 0 ? prazoS : 5;
  if (!url || !*url) return 0;
  if (!resolverUrl(url, cabecalhos, segundos, fim, sizeof fim, mime, sizeof mime, &corpo)) return 0;
  if (naovideo_mime(mime, fim, corpo)) return 0;
  if (enderecoDeAviso(fim)) return 0;
  if (playlistVazia(fim, cabecalhos)) return 0;
  if (stream_cdn_lembrar) stream_cdn_lembrar(url, fim, cabecalhos, sessao);
  return 1;
}

int stream_url_serve(const char *url, const char *cabecalhos) {
  return stream_url_serve_prazo(url, cabecalhos, 5);
}

// fonteauto_primeira nao sabe de lista trocada: depois de uma conferencia
// abortada, as candidatas seguintes "falham" sem tocar a rede.
static int conferenciaMudar(int i, unsigned geracao, int estado, int restaurar) {
  int anterior = FA_NADA;
  pthread_mutex_lock(&verTrava);
  if (geracao == listaGeracao && i >= 0 && i < n &&
      (!restaurar || lista[i].conferencia == FA_CONFERINDO)) {
    anterior = lista[i].conferencia;
    lista[i].conferencia = estado;
    atomic_fetch_add(&folhaRevisao, 1);
    scanInvalidar();   // #705: mutacao/configuracao invalida a varredura incremental
  }
  pthread_mutex_unlock(&verTrava);
  return anterior;
}
static int conferenciaPublicar(int i, unsigned geracao, int estado) {
  return conferenciaMudar(i, geracao, estado, 0);
}
// Não apagar um resultado mais novo ao retirar o sinal de conferência.
static void conferenciaDesfazer(int i, unsigned geracao, int anterior) {
  conferenciaMudar(i, geracao, anterior, 1);
}
// `falhou`: o que fontesmortas_idade ja disse desta fonte (>= 0 = falhou), ou
// -2 para perguntar agora.
static int fonteEstado(int i, long falhou) {
  int estado = FA_NADA;
  pthread_mutex_lock(&verTrava);
  if (i >= 0 && i < n) {
    const Stream *s = &lista[i];
    estado = s->conferencia;
    if (s->naoVideo || automaticaExcluida(i) || (falhou == -2 ? fontesmortas_idade(s) : falhou) >= 0) estado = FA_RUIM;
    else if (estado == FA_NADA && cacheConfirmado(s)) estado = FA_OK;
  }
  pthread_mutex_unlock(&verTrava);
  return estado;
}
int stream_fonte_estado(int i) { return fonteEstado(i, -2); }
static int verificarOuParar(int i, void *u) {
  Conferencia *c = u;
  int ok;
  if (c->abortou || pedidoVODCancelado(c) || !nv_perfil_fonte_atual(c->sessao)) { c->abortou = 1; return 0; }
  int anterior = conferenciaPublicar(i, c->geracao, FA_CONFERINDO);
  ok = verificarUma(i, c);
  // A antecipada pode ter falhado no decoder enquanto esta URL era conferida.
  pthread_mutex_lock(&verTrava);
  if (!nv_perfil_fonte_atual(c->sessao) || listaGeracao != c->geracao) c->abortou = 1;
  if (c->abortou || i >= n || incompatOculta(&lista[i]) || excedeDecoder(&lista[i])) ok = 0;
  pthread_mutex_unlock(&verTrava);
  // A candidata que o player ja abriu (fonteantecipa.h): o veredito vai para o
  // fio principal, e um erro do player ANTES dele vale como "nao serviu".
  if (i == c->antecipada) {
    if (ok && fa_player_falhou_foi(c->rodada, i)) {
      ok = 0;
      printf("[fonte] %d ja tinha falhado no player; descartada\n", i);
    }
    if (nv_perfil_fonte_travar(c->sessao)) {
      fa_concluir(c->rodada, i, ok); nv_perfil_sessao_destravar();
    }
  }
  if (c->cancelado && (c->abortou || pedidoVODCancelado(c))) {
    conferenciaDesfazer(i, c->geracao, anterior);
    return 0;
  }
  conferenciaPublicar(i, c->geracao, c->abortou ? FA_NADA : ok ? FA_OK : FA_RUIM);
  return ok;
}
// Candidata que nao serviu sai da fila DESTA lista: a proxima escolha (o
// reenvio de tentarProximaFonteVOD em app.c) nao a confere de novo — seria
// mais um arquivo no painel do debrid por uma fonte que ja se sabe ruim.
static void falhouUma(int i, void *u) {
  Conferencia *c = u;
  if (c->abortou || !nv_perfil_fonte_travar(c->sessao)) return;
  pthread_mutex_lock(&verTrava);
  if (listaGeracao == c->geracao) stream_automatico_excluir(i);
  pthread_mutex_unlock(&verTrava);
  nv_perfil_sessao_destravar();
}

// URLs (so o host importa) para aquecer.c abrir a conexao antes: as primeiras
// fontes da lista que o automatico tentaria. Torrent sem link entra pela API do
// debrid, que e o host que a resolucao vai pedir. Nunca resolve nada.
int stream_urls_para_aquecer(char dst[][256], int max) {
  const char *api[4];
  int k, q = 0, a, na = 0, vistas = 0;
  pthread_mutex_lock(&verTrava);
  for (k = 0; k < n && q < max && vistas < 3; k++) {
    int i = ORD(k);
    if (foraDoAuto(i)) continue;
    if (lista[i].url[0]) {
      snprintf(dst[q++], 256, "%s", lista[i].url);
      vistas++;
    } else if (lista[i].infoHash[0] && debrid_ativo()) {
      if (!na) na = debrid_origens(api, 4);
      for (a = 0; a < na && q < max; a++) snprintf(dst[q++], 256, "%s", api[a]);
      vistas++;
    }
  }
  pthread_mutex_unlock(&verTrava);
  return q;
}

// A candidata que o player pode abrir ja (fonteantecipa.h), so se ainda for da
// lista em memoria. -1 = nenhuma.
int stream_antecipada(int *estado) {
  unsigned ger;
  int e = FA_NADA, i = fa_ver(&e, &ger);
  pthread_mutex_lock(&verTrava);
  if (i < 0 || i >= n || ger != listaGeracao) { i = -1; e = FA_NADA; }
  pthread_mutex_unlock(&verTrava);
  if (estado) *estado = e;
  return i;
}

int stream_qtd_torrents(void) {
  int i, q = 0;
  pthread_mutex_lock(&verTrava);
  for (i = 0; i < n; i++) if (!lista[i].url[0] && lista[i].infoHash[0]) q++;
  pthread_mutex_unlock(&verTrava);
  return q;
}

// #486: Torrentio sem debrid e P2P desligado = torrents descartados calados; a
// folha so falava do debrid e o cartao do player era o generico. Com P2P neste
// pacote (motor ou servidor), quantos ele tocaria; 0 = nada a sugerir.
// O CONTADOR vem ANTES de qualquer pergunta: folha e cartao chamam a cada
// quadro e uma consulta sem torrent descartado nao pode tocar o resto — a
// disponibilidade do motor NAO e perguntada aqui (dlopen do .tpk no fio da
// tela): vem guardada do fio da consulta (stream_preparar_dica_p2p).
// .wgt: o P2P fica oculto nos Ajustes e ajustes_p2p_ligado() e sempre 0
// (a8e7685d) — "ligue o P2P" seria uma dica impossivel de seguir.
int stream_torrents_para_p2p(void) {
#ifdef NV_PLAYER_DEBUG
  if (getenv("NUVIO_TESTE_P2P")) return 7;   // captura
#endif
  int p2p = descartadosP2P;
  if (!debrid_ativo()) p2p += descartadosSemDebrid - descartadosP2P;
  if (p2p <= 0 || p2p_ativo()) return 0;
#ifdef __EMSCRIPTEN__
  return 0;
#else
  return (ajustes_p2p_url()[0] || atomic_load(&motorP2pParaDica)) ? p2p : 0;
#endif
}

// #599: explain partial results without changing the empty-sheet diagnosis.
static int dicaTorrents(char *texto, size_t tam) {
  int p2p = stream_torrents_para_p2p();
  int debrid = !debrid_ativo() ? descartadosSemDebrid - descartadosP2P : 0;
  int qtd = p2p > 0 ? p2p : debrid;
  // Keep the summary within the footer area reachable from the last source.
  char nomes[192] = "";
  if (!n || qtd <= 0) return 0;
  for (int i = 0; i < nDescartadosAddon; i++) {
    int total = debrid_ativo() ? descartadosAddon[i].p2p :
      descartadosAddon[i].total - (p2p > 0 ? 0 : descartadosAddon[i].p2p);
    size_t len = strlen(nomes);
    if (total > 0 && len + sizeof descartadosAddon[i].nome + 24 < sizeof nomes)
      snprintf(nomes + len, sizeof nomes - len, "%s%s: %d", len ? ", " : " (", descartadosAddon[i].nome, total);
    else if (total > 0) {
      strncat(nomes, ", …", sizeof nomes - len - 1);
      break;
    }
  }
  if (nomes[0]) strncat(nomes, ")", sizeof nomes - strlen(nomes) - 1);
  int len = snprintf(texto, tam, i18n("%d fontes torrent ocultas%s."), qtd, nomes);
  if (len >= 0 && (size_t)len < tam)
    snprintf(texto + len, tam - (size_t)len, " %s", p2p > 0
      ? (!debrid ? i18n("Ligue o P2P em Ajustes.")
                        : i18n("Ligue o P2P em Ajustes ou conecte uma conta de debrid."))
      : i18n("Conecte uma conta de debrid."));
  return 1;
}

unsigned stream_lista_geracao(void) {
  unsigned g;
  pthread_mutex_lock(&verTrava);
  g = listaGeracao;
  pthread_mutex_unlock(&verTrava);
  return g;
}

unsigned stream_lista_revisao(void) { return atomic_load(&folhaRevisao); }
unsigned stream_revisao(void) { return stream_lista_revisao(); }
int stream_marcar_fora_cache_url(const char *url) {
  int achou = 0;
  if (!url || !*url) return 0;
  pthread_mutex_lock(&verTrava);
  for (int indice = 0; indice < n; indice++) {
    Stream *fonte = &lista[indice];
    if (strcmp(fonte->url, url)) continue;
    fonte->emCache = fonte->cacheNativo = 0;
    fonte->cacheNegado = fonte->foraCache = fonte->foraDebrid = 1;
    achou = 1;
  }
  if (achou) {
    atomic_fetch_add(&folhaRevisao, 1);
    scanInvalidar();
  }
  pthread_mutex_unlock(&verTrava);
  return achou;
}

int stream_resolver_escolhida(int i, unsigned geracao, char *url, unsigned nu,
                              char *servico, unsigned ns, int *pct) {
  char infoHash[48], fontes[sizeof lista->fontes];
  int fileIdx, r, viaP2P = 0;
  AddonModo modo;
  if (servico && ns) servico[0] = 0;
  if (url && nu) url[0] = 0;
  if (!url || !nu) return 0;
  pthread_mutex_lock(&verTrava);
  if (listaGeracao != geracao || i < 0 || i >= n) {
    pthread_mutex_unlock(&verTrava);
    return -1;
  }
  modo = addonmodo_get(lista[i].addonIdentidade);
  if (lista[i].appResolvido && (modo == AM_P2P || modo == AM_DIRETO)) lista[i].url[0] = 0;
  if (stream_nzb_pendente(&lista[i]) || !filtroDaListaPermite(&lista[i])) {
    pthread_mutex_unlock(&verTrava);
    return 0;
  }
  // Ja resolvida (pelo automatico, ou por uma escolha anterior desta lista):
  // e a url pronta, sem ir a rede.
  if (lista[i].url[0] && (!lista[i].infoHash[0] || !fontefalha_ativa() ||
                          !debrid_ativo() || lista[i].urlP2P || lista[i].debridServico > 0)) {
    snprintf(url, nu, "%s", lista[i].url);
    if (servico && ns && lista[i].debridServico > 0)
      snprintf(servico, ns, "%s", debrid_servico_nome(lista[i].debridServico - 1));
    pthread_mutex_unlock(&verTrava);
    return 1;
  }
  snprintf(infoHash, sizeof infoHash, "%s", lista[i].infoHash);
  snprintf(fontes, sizeof fontes, "%s", lista[i].fontes);
  fileIdx = lista[i].fileIdx;
  modo = addonmodo_get(lista[i].addonIdentidade);
  pthread_mutex_unlock(&verTrava);
  if (!infoHash[0] || modo == AM_DIRETO) return 0;

  r = modo == AM_P2P ? 0 : debrid_resolver_escolhido(infoHash, fileIdx, url, nu, servico, ns, pct);
  // SEM DEBRID QUE RESOLVA (sem chave, ou a conta recusou): o servidor P2P
  // experimental, se a pessoa ligou. "Baixando" (2) NAO cai aqui: o debrid ja
  // tem o torrent na conta e o certo e esperar por ele, nao abrir um segundo
  // caminho para o mesmo arquivo.
  if (r == 0 && modo != AM_DEBRID && p2p_ativo()) {
    if (p2p_resolver(infoHash, fileIdx, fontes, url, nu) == P2P_OK) {
      r = 1; viaP2P = 1;
      if (servico && ns) servico[0] = 0;
    }
    else { url[0] = 0; r = STREAM_P2P_FALHOU; }
  }
  if (r == 1) {
    pthread_mutex_lock(&verTrava);
    // A url do motor embutido NAO fica na lista: ela morre quando outro
    // torrent e pedido (um por vez) ou o player fecha, e escolher esta fonte
    // de novo tem de passar pelo motor outra vez.
    if (listaGeracao != geracao || i >= n) r = -1;
    else {
      lista[i].urlP2P = viaP2P;
      lista[i].debridServico = viaP2P ? 0 : debrid_servico_por_nome(servico) + 1;
      if (!viaP2P) cacheConfirmar(&lista[i]);
      if (!p2pmotor_e_url(url)) {
        snprintf(lista[i].url, sizeof lista[i].url, "%s", url);
        lista[i].appResolvido = 1;
      } else lista[i].url[0] = 0;
    }
    pthread_mutex_unlock(&verTrava);
    if (r < 0) url[0] = 0;
  } else if (r == STREAM_P2P_FALHOU) {
    printf("[fonte] %d torrent escolhido nao abriu no servidor P2P (erro %d)\n", i,
           p2p_ultimo_erro());
  } else if (r == DEBRID_BAIXANDO) {
    pthread_mutex_lock(&verTrava);
    if (listaGeracao == geracao && i < n) {
      lista[i].emCache = 0;
      lista[i].cacheNativo = 0;
      lista[i].cacheNegado = 1;
      lista[i].foraCache = 1;
      lista[i].foraDebrid = 1;
      atomic_fetch_add(&folhaRevisao, 1);
      scanInvalidar();   // #705: mutacao/configuracao invalida a varredura incremental
      atomic_store(&foraCacheFoco, i);
    }
    pthread_mutex_unlock(&verTrava);
    printf("[fonte] %d torrent escolhido esta baixando no %s (%d%%)\n", i,
           servico && servico[0] ? servico : "debrid", pct ? *pct : -1);
  } else {
    printf("[fonte] %d torrent escolhido nao resolveu no debrid\n", i);
  }
  return r;
}

// UMA LINHA QUE EXPLICA A ESCOLHA (R9): vencedora, por que ela ficou na frente,
// o orcamento do StreamFit com a confianca dele, e a vice. Em ingles, como o
// resto do log de diagnostico novo. So le a lista; nunca muda a escolha.
static void faixaPontos(const Stream *s, char *dst, size_t tam) {
  static const char *const hdrNome[] = { "SDR", "HDR", "HDR10", "HDR10+", "DV" };
  snprintf(dst, tam, "%dp %s%s%s%s%s", s->altura, hdrNome[nivelHdr(s)], s->mp4 ? " mp4" : "",
           cacheConfirmado(s) ? " cached" : s->foraCache ? " uncached" : " cache-unconfirmed",
           ehPlugin(s) ? " plugin" : " addon",
           !cabeNaAltura(s) ? " over-cap" : foraDaFaixaTamanho(s) == 1 ? " over-size"
           : foraDaFaixaTamanho(s) == 2 ? " under-size" : "");
}
static void farolFonteEscolhida(const Stream *w, long pontosFonte) {
  char token[FAROL_TOKEN_N];
  snprintf(token, sizeof token, "%s_%s_%s_%s",
           w->altura >= 2160 ? "2160p" : w->altura >= 1080 ? "1080p" : w->altura >= 720 ? "720p" : "sd",
           (w->badges & (badges_bit("v-hdr") | badges_bit("v-hdr10") | badges_bit("v-hdr10plus") | badges_bit("v-hlg"))) ? "hdr" : "sdr",
           w->dolbyVision ? "dv" : "nodv",
           (w->badges & badges_bit("a-ddp")) ? "eac3" : (w->badges & badges_bit("a-dts")) ? "dts" : "outro");
  // O campo e int32: acima de ~200 EB o double nao cabe e a conversao seria
  // indefinida (o parser aceita tamanhoMB nessa ordem em stream_parse.c).
  { double gb10 = w->tamanhoMB / 102.4;
    int32_t gb = gb10 <= 0 ? 0 : gb10 >= (double)INT32_MAX ? INT32_MAX : (int32_t)gb10;
    farol_ev(FM_FONTE, FE_FONTE_ESCOLHIDA, 0, pontosFonte, gb, token); }
}

static void logarEscolha(int escolhida, int pref, int modoPrimeira) {
  char a[96], b[96] = "none", fit[96];
  int vice = -1, i, k;
  long pv = 0, pe;
  StreamfitResultado r;
  const Stream *w;
  int foraTam = 0, tamMax = ajustes_tamanho_max_gb(), tamMin = ajustes_tamanho_min_gb();
  char tam[64] = "off";
  pthread_mutex_lock(&verTrava);
  if (escolhida < 0 || escolhida >= n) { pthread_mutex_unlock(&verTrava); return; }
  w = &lista[escolhida];
  for (k = 0; k < n; k++) if (foraDaFaixaTamanho(&lista[k])) foraTam++;
  if (tamMax || tamMin) {
    if (tamMax && tamMin > tamMax) tamMin = 0;   // minimo maior que o maximo e ignorado
    snprintf(tam, sizeof tam, "min=%dGB max=%dGB out-of-range=%d/%d%s", tamMin, tamMax, foraTam, n,
             foraDaFaixaTamanho(w) ? " (winner outside: nothing inside)" : "");
  }
  pe = pontos(w);
  farolFonteEscolhida(w, pe);
  for (k = 0; k < n; k++) {
    long p;
    i = ORD(k);
    if (i == escolhida || foraDoAuto(i)) continue;
    p = pontos(&lista[i]);
    if (vice < 0 || p > pv) { vice = i; pv = p; }
  }
  faixaPontos(w, a, sizeof a);
  if (vice >= 0) faixaPontos(&lista[vice], b, sizeof b);
  r = fitAutoResultado(w);
  if (r.razao == SF_BITRATE_ESTIMADO)
    snprintf(fit, sizeof fit, "%s need=%.0fkbps budget=%dkbps (%d samples)",
             r.classe == SF_PESADA ? "heavy" : "fits", r.necessarioKbps, r.otimoKbps, r.amostras);
  else
    snprintf(fit, sizeof fit, "unknown (%s, quality not downgraded)",
             r.razao == SF_SEM_REDE ? "no network epoch" : r.razao == SF_SEM_TAMANHO ? "no exact size" :
             r.razao == SF_SEM_DURACAO ? "no runtime" : r.razao == SF_SEM_HOST ? "no host" : "no measurement");
  printf("[fonte] auto pick: \"%s\" [%s] points=%ld reason=%s | prefs: priority=%s hdr=%s dv=%s | size=%s | fit=%s | runner-up=",
         w->rotulo, a, pe, escolhida == pref ? "remembered for this title" : modoPrimeira ? "first in addon order"
         : "best score (resolution > HDR > release/bitrate/audio > cached > addon over plugin)",
         ordemDoAddon() ? "addon-order" : ajustes_fonte_prioridade() == 1 ? "max-quality" : ajustes_fonte_prioridade() == 2 ? "smoothness" : "balanced",
         ajustes_fonte_hdr() == 1 ? "indifferent" : ajustes_fonte_hdr() == 2 ? "avoid" : "prefer",
         ajustes_dolby_vision() ? "on" : "off", tam, fit);
  if (vice >= 0) printf("\"%s\" [%s] points=%ld\n", lista[vice].rotulo, b, pv);
  else printf("none\n");
  // POR QUE ELA VENCEU, parcela por parcela (fontenota_explicar): so campos
  // derivados — nenhuma URL, chave de debrid ou texto cru da fonte.
  { FonteNota nw, nr;
    char ew[256], er[256] = "none";
    const char *lp = idiomaPreferidoFonte();
    notaDe(w, &nw); fontenota_explicar(&nw, ew, sizeof ew);
    if (vice >= 0) { notaDe(&lista[vice], &nr); fontenota_explicar(&nr, er, sizeof er); }
    printf("[fonte] auto pick evidence: winner {%s} | runner-up {%s} | lang-pref=%s runtime=%.0fs\n",
           ew, er, lp[0] ? lp : "off", duracaoDaLista()); }
  pthread_mutex_unlock(&verTrava);
}

// Com a copia de casa na lista, a lembrada de addon nao passa na frente (D2):
// so uma lembrada que E do servidor continua valendo.
static int temServidor(void) {
  int i;
  for (i = 0; i < n; i++) if (ehServidor(&lista[i])) return 1;
  return 0;
}
static int preferidaValida(void) {
  if (preferida >= 0 && preferida < n && !ehServidor(&lista[preferida]) && temServidor()) return -1;
  return preferida;
}

// Fonte pronta no debrid para conferir junto com outras: tem link tocavel, o
// addon nao a marcou como fora do cache e nao e torrent. A ponte Usenet
// precisa do prazo inteiro da sua sonda, maior que o teto da corrida.
// Chamada com verTrava.
static int prontaNoDebrid(int i, void *u) {
  (void)u;
  return i >= 0 && i < n && lista[i].url[0] && !lista[i].usenet &&
         !lista[i].foraCache && !soP2P(&lista[i]);
}

// A ordem/qualidade continua sendo a das regras de fontes. A politica nova
// agrupa esta fila por servico e instancia do addon, sem o teto antigo de
// sondas e sem excluir um hash inteiro quando so um servico recusou o link.
void stream_falha_identidade(const Stream *s, char *dst, unsigned tam) {
  if (!dst || !tam) return;
  dst[0] = 0;
  if (!s) return;
  if (s->infoHash[0]) {
    char hash[sizeof s->infoHash];
    unsigned j;
    for (j = 0; j + 1 < sizeof hash && s->infoHash[j]; j++)
      hash[j] = (char)tolower((unsigned char)s->infoHash[j]);
    hash[j] = 0;
    snprintf(dst, tam, "%s:%d", hash, s->fileIdx);
  } else snprintf(dst, tam, "%s\n%s", s->url, s->cabecalhos);
}
int stream_automatico_recusar_arquivo(int indice, int sim) {
  int k = 0;
  pthread_mutex_lock(&verTrava);
  if (indice >= 0 && indice < n) {
    const Stream *a = &lista[indice];
    for (int i = 0; i < n; i++)
      if (i == indice || (a->infoHash[0] ? a->fileIdx == lista[i].fileIdx && !strcasecmp(a->infoHash, lista[i].infoHash)
                                         : a->url[0] && !strcmp(a->url, lista[i].url)))
        k += sim ? stream_automatico_excluir(i) : automaticoReincluir(i);
  }
  pthread_mutex_unlock(&verTrava);
  return k;
}
#define LEVE_QUALIDADE 1000000   // acima de qualquer qualidadeDaRecuperacao
static int falhaCandidatasPedido(unsigned geracao, int escolhida, int primeira, int origemCurta, int corte,
                                FonteFalhaCandidata **saida, Stream **fontes, int *quantidade, int *totalFontes) {
  int total, nf = 0, pref = -1, livres = 0;
  int *ordem = NULL, *fila = NULL, *rk = NULL;
  long *pts = NULL;
  unsigned char *acima = NULL, *excl = NULL;
  signed char *grp = NULL, *nivel = NULL, *leve = NULL;
  Stream *copia = NULL;
  FonteFalhaCandidata *c = NULL;
  FonteRegraCfg escopo = regraCfg();
  *saida = NULL; *quantidade = 0;
  if (fontes) *fontes = NULL;
  if (totalFontes) *totalFontes = 0;
  pthread_mutex_lock(&verTrava);
  if (geracao != listaGeracao || (origemCurta >= 0 &&
      (origemCurta != atual || origemCurta >= n || (!fontes && n > PREVIA_CURTA_MAX)))) {
    pthread_mutex_unlock(&verTrava);
    return 0;
  }
  total = n;
  if (!total) { pthread_mutex_unlock(&verTrava); return 1; }
  ordem = malloc(sizeof *ordem * (size_t)total);
  fila = malloc(sizeof *fila * (size_t)total);
  rk = malloc(sizeof *rk * (size_t)total);
  pts = malloc(sizeof *pts * (size_t)total);
  acima = calloc((size_t)total, 1); excl = calloc((size_t)total, 1);
  grp = malloc(sizeof *grp * (size_t)total);
  nivel = calloc((size_t)total, 1); leve = calloc((size_t)total, 1);
  // A prévia só precisa da fila e das identidades. O worker de rede precisa
  // ainda da cópia independente, pois a lista pode crescer durante a sonda.
  if (fontes) copia = malloc(sizeof *copia * (size_t)total);
  c = calloc((size_t)total, sizeof *c);
  if (!ordem || !fila || !rk || !pts || !acima || !excl || !grp || !nivel || !leve || (fontes && !copia) || !c) goto fim;
  if (copia) memcpy(copia, lista, sizeof *copia * (size_t)total);
  for (int q = 0; q < total; q++) {
    int i = ORD(q);
    const Stream *s = &lista[i];
    ordem[q] = i;
    if (!ordemDoAddon() && i == preferida && fonteregra_no_escopo(&escopo, ehPlugin(s))) pref = q;
    pts[q] = pontos(s); acima[q] = (unsigned char)acimaDoTetoAuto(s);
    // A marca historica nao sabe qual debrid falhou. Aplicar a mesma marca a
    // outro servico esconderia justamente a alternativa que a pessoa pediu.
    // O addon pode estar dizendo "fora de cache no TB"; isso nao responde
    // pelo RD/PM/AD. Hash nativo passa apenas pelo resolvedor cache-only da
    // rota escolhida. URL direta fora de cache continua fora do automatico.
    excl[q] = (unsigned char)(s->urlP2P || (s->foraCache && !s->infoHash[0]) || ehInformativa(s) || incompatOculta(s) || excedeDecoder(s) ||
                 (farolacao_fonte_abandonada && farolacao_fonte_abandonada(geracao, i)) ||
                 (!s->infoHash[0] && (automaticaExcluida(i) || fontesmortas_idade(s) >= 0)));
    grp[q] = (signed char)grupoDe(i);
    // Escolha explicita continua podendo tocar fora das regras do automatico.
    // As alternativas conservam os filtros; somente esta linha e preferida.
    if (!excl[q] && contradizAlvo(s, episodioLista)) excl[q] = 1;
    if (i == escolhida) {
      pref = q; grp[q] = 0;
      excl[q] = incompatOculta(s) || (!primeira && (s->urlP2P || excedeDecoder(s)));
    }
    if (stream_nzb_pendente(s)) excl[q] = 1;
    // A fila curta inteira obedece à mesma prova da prévia. Se a
    // primeira sonda falhar, uma linha incerta não gasta a próxima cota.
    if (!excl[q]) {
      if (origemCurta >= 0) excl[q] = !trocaCurtaCompativel(origemCurta, i);
      else if (!primeira || origemCurta == FONTE_LEVE_SO) {
        // Após erro real a qualidade menor continua na fila, depois das
        // que não perdem nada. Só outro episódio ou outro arquivo sai.
        int perda = perdaNaRecuperacao(atual, i);
        // -2 = rede lenta: quem nao mantem a que toca vai depois das que mantem.
        // -3 = rede fraca: a leve que cabe vem antes, e o resto como em -2.
        // FONTE_LEVE_SO = so as leves: sondar outra gastaria a vaga dela a toa.
        leve[q] = origemCurta <= -3 && ehLeve(perda, i);
        if (origemCurta <= -2) perda = perdaRedeLenta(perda, i);
        if (origemCurta <= -3 && perda == FONTEFALHA_SEM_PERDA) perda = FONTEFALHA_MENOR;
        if (perda < 0 || (origemCurta == FONTE_LEVE_SO && !leve[q]) || corteBarrado(atual, i, corte)) excl[q] = 1; else nivel[q] = (signed char)(leve[q] ? FONTEFALHA_MENOR : perda);
      }
    }
    rk[q] = fonteregra_ordem_rank(s->provedor);
    if (!excl[q]) livres++;
  }
  if (lgMp4Primeiro()) mp4PrimeiroNaFaixa(ordem, pts, grp, excl, total);
  int modo = ajustes_fonte_primeira() ? FONTEAUTO_PRIMEIRA : FONTEAUTO_MELHOR;
  int ordemUso = ajustes_fonte_ordem_uso();
#ifdef NV_PLAYHISTORICO_ATIVO
  if (escolhida < 0)
    historicoDesempatar(lista, ordem, total, pref, pts, grp, acima, excl, modo, ordemUso);
#endif
  nf = fonteauto_fila_o(modo, total, pref, pts, acima, excl, grp, rk, ordemUso, total, fila);
  if (fontes) regraBloqueou = !nf && livres > 0;
  for (int q = 0; q < nf; q++) {
    int i = ordem[fila[q]];
    const Stream *s = &lista[i]; // sob verTrava, inclusive na prévia
    size_t tam = s->infoHash[0] ? sizeof s->infoHash + 32 : strlen(s->url) + strlen(s->cabecalhos) + 2;
    char *id = malloc(tam);
    if (!id) {
      for (int j = 0; j < q; j++) free((void *)c[j].identidade);
      nf = 0; goto fim;
    }
    stream_falha_identidade(s, id, (unsigned)tam);
    c[q].indice = i; c[q].nativa = s->infoHash[0] != 0;
    c[q].pontos = pts[fila[q]];
    c[q].grupo = grp[fila[q]];
    c[q].nivel = nivel[fila[q]];
    if (c[q].nivel) c[q].qualidade = leve[fila[q]] ? LEVE_QUALIDADE + stream_kbps(s) : qualidadeDaRecuperacao(i);
    c[q].ordemUsuario = ordemUso;
    c[q].lembrada = pref == fila[q];
    stream_filtro_dados(s, &c[q].filtro);
    // A escolhida veio de "Mostrar todas"; as alternativas seguem filtradas.
    if (i == escolhida && filtroRevelado) c[q].filtro.naoVod = 1;
    c[q].ordemAddon = s->addonOrdem;
    snprintf(c[q].addon, sizeof c[q].addon, "%s", s->addonChave);
    c[q].identidade = id;
  }
  *saida = c; c = NULL; *quantidade = nf;
  if (fontes) { *fontes = copia; copia = NULL; }
  if (totalFontes) *totalFontes = total;
fim:
  pthread_mutex_unlock(&verTrava);
  free(ordem); free(fila); free(rk); free(pts); free(acima); free(excl); free(grp); free(nivel); free(leve);
  free(copia); free(c);
  return *saida != NULL;
}
static int falhaCandidatas(unsigned geracao, int escolhida, int primeira, FonteFalhaCandidata **saida,
                           Stream **fontes, int *quantidade, int *totalFontes) {
  return falhaCandidatasPedido(geracao, escolhida, primeira, -1, CORTE_AJUSTE, saida, fontes, quantidade, totalFontes);
}
static int falhaCancelada(unsigned geracao, int (*cancelado)(void *), void *ctx) {
  int mudou;
  if (cancelado && cancelado(ctx)) return 1;
  pthread_mutex_lock(&verTrava);
  mudou = geracao != listaGeracao;
  pthread_mutex_unlock(&verTrava);
  return mudou;
}
// Preview the same policy without consuming a route or interrupting playback.
enum { PREVIA_QUALQUER, PREVIA_CURTA, PREVIA_MESMA, PREVIA_SAIDA, PREVIA_MESMO_CORTE, PREVIA_LEVE };
// O sinal de rede lenta fica ligado até o fim da abertura e a tela pergunta a
// cada quadro. A mesma negativa vale por um segundo. Só o fio de desenho usa.
static struct { int ha, origem; unsigned geracao; Uint32 quando; } negouMesma;
static int mesmaNegadaAgora(int origem, unsigned geracao) {
  return negouMesma.ha && negouMesma.origem == origem && negouMesma.geracao == geracao &&
         SDL_GetTicks() - negouMesma.quando < 1000u;
}
static int mesmaResposta(int tem, int origem, unsigned geracao) {
  negouMesma.ha = !tem; negouMesma.origem = origem; negouMesma.geracao = geracao;
  negouMesma.quando = SDL_GetTicks();
  return tem;
}
static int previaDaFalha(const FonteFalhaSessao *sessao, unsigned geracao, int modo) {
  int prazoCurto = modo == PREVIA_CURTA;
  // A TV pode manter o sinal de rede lenta por muitos quadros. Depois da
  // única tentativa parcial não há como avançar até fechar a lista.
  if (!sessao || (fontefalha_lista_parcial(sessao) && (prazoCurto || fontefalha_tentativas(sessao)))) return 0;
  int origem = -1;
  if (prazoCurto) {
    pthread_mutex_lock(&verTrava);
    if (geracao == listaGeracao && atual >= 0 && atual < n && n <= PREVIA_CURTA_MAX) origem = atual;
    pthread_mutex_unlock(&verTrava);
    if (origem < 0) return 0;
  }
  FonteFalhaSessao *copia = fontefalha_sessao_clonar(sessao);
  if (!copia) return 0;
  FonteFalhaCandidata *c = NULL;
  FonteFalhaRota rota;
  int nc = 0, tem = 0;
  sessaoFiltroTemporario(copia);
  // Um filme que ainda toca nao da lugar a um arquivo que parece outra obra.
  if (modo != PREVIA_SAIDA && modo != PREVIA_MESMO_CORTE) fontefalha_sem_ultimo_recurso(copia, 1);
  int corte = modo == PREVIA_SAIDA ? CORTE_SOLTO : modo == PREVIA_MESMO_CORTE ? CORTE_MESMO : CORTE_AJUSTE;
  if (falhaCandidatasPedido(geracao, -1, 0, modo == PREVIA_MESMA ? -2 : modo == PREVIA_LEVE ? -3 : origem, corte, &c, NULL, &nc, NULL)) {
    // addons_estado() pode publicar uma lista. Na UI, só observar a coleta.
    int completa = !prazoCurto || !addons_busca_parcial || !addons_busca_parcial();
    tem = fontefalha_proxima(copia, c, nc, completa, &rota) == FONTEFALHA_PROXIMA;
    if (tem && prazoCurto) tem = stream_troca_sem_perda(geracao, origem, rota.indice);
    if (tem && modo == PREVIA_MESMA) {
      pthread_mutex_lock(&verTrava);
      tem = geracao == listaGeracao && mantemAtual(rota.indice);
      pthread_mutex_unlock(&verTrava);
    }
    if (tem && modo == PREVIA_LEVE) tem = c[rota.candidata].qualidade >= LEVE_QUALIDADE;
  }
  for (int i = 0; i < nc; i++) free((void *)c[i].identidade);
  free(c); fontefalha_sessao_liberar(copia);
  return tem;
}
int stream_falha_tem_proxima(const FonteFalhaSessao *sessao, unsigned geracao) {
  return previaDaFalha(sessao, geracao, PREVIA_QUALQUER);
}
// A fonte atual já não serve: o arquivo adiado também conta como saída, e outro
// corte também, porque dali sai a pergunta (stream_resta_outro_corte).
int stream_falha_tem_saida(const FonteFalhaSessao *sessao, unsigned geracao) {
  return previaDaFalha(sessao, geracao, PREVIA_SAIDA);
}
// Só com o filme ainda andando (rede lenta): sem alternativa que mantenha a
// qualidade conhecida ele continua na mesma fonte.
int stream_falha_proxima_mesma(const FonteFalhaSessao *sessao, unsigned geracao) {
  int origem = atual;
  if (mesmaNegadaAgora(origem, geracao)) return 0;
  return mesmaResposta(previaDaFalha(sessao, geracao, PREVIA_MESMA), origem, geracao);
}
int stream_falha_proxima_sem_perda(const FonteFalhaSessao *sessao, unsigned geracao) {
  return previaDaFalha(sessao, geracao, PREVIA_CURTA);
}
int stream_falha_verificar(FonteFalhaSessao *sessao, unsigned geracao, int escolhida,
                           int (*cancelado)(void *), void *ctx,
                           int *indice, int *servico, char *url, unsigned tam) {
  return stream_falha_verificar_pedido(sessao, geracao, escolhida, cancelado, ctx,
                                       indice, servico, url, tam, -1);
}
int stream_falha_verificar_pedido(FonteFalhaSessao *sessao, unsigned geracao, int escolhida,
                                  int (*cancelado)(void *), void *ctx,
                                  int *indice, int *servico, char *url, unsigned tam, int origemCurta) {
  FonteFalhaCandidata *c = NULL;
  Stream *fontes = NULL;
  int nc = 0, resultado = FONTEFALHA_FIM;
  if (indice) *indice = -1;
  if (servico) *servico = FONTEFALHA_DIRETA;
  if (url && tam) url[0] = 0;
  int nfFontes = 0;
  if (!sessao || !url || !tam || origemCurta < FONTE_LEVE_SO || falhaCancelada(geracao, cancelado, ctx)) return FONTEFALHA_FIM;
  if (fontefalha_lista_parcial(sessao) && fontefalha_tentativas(sessao)) return FONTEFALHA_ESPERAR;
  sessaoFiltroTemporario(sessao);
  if (!falhaCandidatasPedido(geracao, escolhida, fontefalha_tentativas(sessao) == 0,
                             origemCurta, CORTE_AJUSTE, &c, &fontes, &nc, &nfFontes)) return FONTEFALHA_FIM;
  // O atalho "1 candidata" vale so para a PRIMEIRA verificacao da escolha a
  // dedo: depois que ela falha, o failover tem de ver a fila inteira —
  // cortar de novo aqui sempre devolvia FIM sem consultar as alternativas.
  if (ajustes_fonte_manual() && escolhida >= 0 && fontefalha_tentativas(sessao) == 0) {
    int q, m = 0;
    for (q = 0; q < nc; q++) if (c[q].indice == escolhida) { m = 1; break; }
    if (m) {
      FonteFalhaCandidata *u = calloc(1, sizeof *u);
      if (u) {
        *u = c[q];
        u->identidade = strdup(c[q].identidade);
        // Solta as identidades das outras candidatas e o vetor delas — mas
        // o vetor de fontes FICA INTEIRO: c[].indice e nfFontes continuam se
        // referindo a lista completa. Trocar por um vetor de 1 fonte deixava
        // nfFontes=N e indice=escolhida apontando fora da alocacao (OOB na
        // primeira verificacao manual do ultimo indice, #784).
        for (int k = 0; k < nc; k++) free((void *)c[k].identidade);
        free(c);
        if (!u->identidade) { free(u); c = NULL; nc = 0; }
        else {
          // O indice continua sendo o DA LISTA (escolhida), nao a posicao 0
          // de um vetor cortado: conferenciaPublicar e *indice levam esse
          // numero ao app.c, que marca o estado na linha certa (#784).
          u->indice = escolhida;
          c = u; nc = 1;
        }
      }
    }
  }

  // Na troca antecipada a origem ainda pode abrir: um arquivo que parece outra
  // obra nao toma o lugar dela. A sessao segue para o app, entao a marca sai.
  fontefalha_sem_ultimo_recurso(sessao, origemCurta >= 0 || origemCurta == FONTE_LEVE_SO);
  for (;;) {
    FonteFalhaRota r;
    char resolvida[NV_MEDIA_URL_MAX] = "", fim[NV_MEDIA_URL_MAX], mime[96] = "";
    long corpo = -1;
    int ok = 0, fora = 0;
    if (falhaCancelada(geracao, cancelado, ctx)) { resultado = FONTEFALHA_FIM; break; }
    // Em uma decisão parcial só a UI drena as respostas dos add-ons. A
    // consulta de estado pode publicar outra lista e invalidar esta cópia.
    resultado = fontefalha_proxima(sessao, c, nc,
        !fontefalha_lista_parcial(sessao) && addons_estado() != ADD_BUSCANDO, &r);
    if (resultado != FONTEFALHA_PROXIMA) break;
    // A fila c[] pode estar reordenada e r.candidata e a POSICAO nela — a
    // fonte certa e a do indice que falhaCandidatas gravou, nao a da posicao
    // no vetor completo (com a fila comecando em 1, abria a fonte 0).
    const Stream *s = (r.candidata >= 0 && r.candidata < nc &&
                       c[r.candidata].indice >= 0 && c[r.candidata].indice < nfFontes)
                      ? &fontes[c[r.candidata].indice] : NULL;
    if (!s || (origemCurta >= 0 && !stream_troca_sem_perda(geracao, origemCurta, r.indice))) {
      resultado = FONTEFALHA_FIM; break;
    }
    // A capacidade da tela ou o filtro pode mudar depois da prévia.
    // Esperar a coleta sem consumir o limite da rota automática.
    if (escolhida < 0 && fontefalha_lista_parcial(sessao) && incompatRegra(s)) {
      resultado = FONTEFALHA_ESPERAR; break;
    }
    if (!fontefalha_tentar(sessao, &c[r.candidata], r.servico)) { resultado = FONTEFALHA_FIM; break; }
    if (farolacao_fonte_tentada_marcar) farolacao_fonte_tentada_marcar(geracao, r.indice);
    if (falhaCancelada(geracao, cancelado, ctx)) { resultado = FONTEFALHA_FIM; break; }
    farol_ev(FM_FONTE, FE_FONTE_PROXIMA, 0, fontefalha_tentativas(sessao), fontefalha_teto(sessao), "proxima");
    int anterior = conferenciaPublicar(r.indice, geracao, FA_CONFERINDO);
    if (r.servico >= 0) {
      ok = debrid_resolver_servico_cache(r.servico, s->infoHash, s->fileIdx,
                                         resolvida, sizeof resolvida, &fora);
      if (!debrid_servico_disponivel(r.servico)) fontefalha_provedor_recusado(sessao, r.servico);
    } else if (s->infoHash[0]) {
      ok = debrid_resolver_cache(s->infoHash, s->fileIdx, resolvida, sizeof resolvida, &fora);
#if NV_PROVA_RECENTE
    } else if (tocouAgoraConfere(s->url, geracao, nv_perfil_sessao_ler())) {
      printf("[fonte] %d tocou agora ha pouco, sem nova sonda\n", r.indice);
      snprintf(resolvida, sizeof resolvida, "%s", s->url); ok = 1;
#endif
    } else if (s->url[0] && resolverUrl(s->url, s->cabecalhos, stream_usenet_sonda_s(s), fim, sizeof fim,
                                      mime, sizeof mime, &corpo) &&
               !naovideo_mime(mime, fim, corpo) && !enderecoDeAviso(fim) &&
               !falhaCancelada(geracao, cancelado, ctx) &&
               !playlistVazia(fim, s->cabecalhos)) {
      snprintf(resolvida, sizeof resolvida, "%s", fim); ok = 1;
    }
    if (falhaCancelada(geracao, cancelado, ctx)) {
      conferenciaDesfazer(r.indice, geracao, anterior);
      resultado = FONTEFALHA_FIM; break;
    }
    conferenciaPublicar(r.indice, geracao, ok && resolvida[0] ? FA_OK : FA_RUIM);
    if (!ok || !resolvida[0]) continue;
    if (origemCurta >= 0 && !stream_troca_sem_perda(geracao, origemCurta, r.indice)) {
      resultado = FONTEFALHA_FIM; break;
    }
    // Dedup da URL final acontece antes de qualquer abertura do pipeline.
    if (strlen(resolvida) >= tam || !fontefalha_url_registrar(sessao, resolvida)) continue;
    snprintf(url, tam, "%s", resolvida);
    if (indice) *indice = r.indice;
    if (servico) *servico = r.servico;
    // A pontuacao vem da candidata (calculada sob verTrava em falhaCandidatas):
    // reler a lista aqui, sem a trava, corria com stream_lista_acrescentar.
    // Escolha manual nao e escolha automatica: o evento so vale para a fila.
    if (!(escolhida >= 0 && r.indice == escolhida && ajustes_fonte_manual()))
      farolFonteEscolhida(s, c[r.candidata].pontos);
    resultado = FONTEFALHA_PROXIMA;
    break;
  }
  fontefalha_sem_ultimo_recurso(sessao, 0);
  for (int q = 0; q < nc; q++) free((void *)c[q].identidade);
  free(c); free(fontes);
  return resultado;
}
// O idioma que a pessoa ouviu no player está no arquivo mesmo se o add-on
// nunca o declarou. Para o MESMO arquivo, só uma declaração que existia e
// passou a negar o idioma é contradição. Sem identidade forte vale a
// continuidade inteira, pois o nome igual pode esconder outra dublagem.
static int mesmoArquivoRenovado(const Stream *a, const Stream *b) {
  if (a->infoHash[0] && a->fileIdx >= 0) return a->fileIdx == b->fileIdx && !strcasecmp(a->infoHash, b->infoHash);
  if (a->videoHash[0] && b->videoHash[0] && strcasecmp(a->videoHash, b->videoHash)) return 0;
  return a->arquivoReal && b->arquivoReal && a->arquivo[0] && !strcmp(a->arquivo, b->arquivo) &&
         a->tamanhoBytes && a->tamanhoBytes == b->tamanhoBytes;
}
static int audioAntesDaRenovacao(const Stream *antiga, const Stream *nova, PlayContinuidade antes, int herdado) {
  // Depois de um erro o automático pode ter aceitado outro idioma. Pedir o
  // anterior recusaria o link novo da fonte que está tocando.
  return herdado || mesmoArquivoRenovado(antiga, nova) ? continuidadeDe(antiga, antes.idioma).audio : antes.audio;
}
int stream_vod_renovar(const AddonsConsulta *consulta, const char *id, const char *tipo,
                       int indice, unsigned geracao, int (*cancelado)(void *), void *ctx,
                       Stream *saida) {
  Stream antiga, *fontes = NULL;
  if (!saida || falhaCancelada(geracao, cancelado, ctx)) return 0;
  pthread_mutex_lock(&verTrava);
  int ok = geracao == listaGeracao && indice >= 0 && indice < n && !lista[indice].urlP2P;
  if (ok) antiga = lista[indice];
  pthread_mutex_unlock(&verTrava);
  if (!ok) return 0;
  int total = addons_consulta_consultar(consulta, id, tipo, 4, cancelado, ctx, &fontes);
  int achou = -1;
  for (int i = 0; i < total; i++) {
    const Stream *s = &fontes[i];
    if (stream_nzb_pendente(s) || !antiga.addonChave[0] || strcmp(antiga.addonChave, s->addonChave)) continue;
    // A URL is not an identity once its token expires. Require an exact file
    // identity, or an unchanged release label with size/group corroboration.
    int mesmo = antiga.infoHash[0]
      ? !strcasecmp(antiga.infoHash, s->infoHash) && antiga.fileIdx == s->fileIdx
      : antiga.arquivo[0] ? !strcmp(antiga.arquivo, s->arquivo)
      : antiga.rotulo[0] && !strcmp(antiga.rotulo, s->rotulo) &&
        ((antiga.tamanhoBytes && antiga.tamanhoBytes == s->tamanhoBytes) ||
         (antiga.bingeGroup[0] && !strcmp(antiga.bingeGroup, s->bingeGroup)));
    if (!mesmo || (antiga.tamanhoBytes && s->tamanhoBytes && antiga.tamanhoBytes != s->tamanhoBytes)) continue;
    if (achou >= 0) { achou = -1; break; } // Ambiguous releases must not resume another file.
    achou = i;
  }
  ok = achou >= 0 && !falhaCancelada(geracao, cancelado, ctx);
  // Um nome ou grupo repetido não comprova identidade. Se o catálogo
  // contradiz a versão anterior, nunca aplicar o ponto a esse novo arquivo.
  // Hash e índice exatos já designam o mesmo arquivo em outro serviço.
  if (ok) {
    // A preferência pode ter mudado durante a consulta. O worker só lê a
    // cópia da sessão, nunca a memória de faixas da interface.
    pthread_mutex_lock(&verTrava);
    // Altura, faixa e corte são os da própria fonte. A continuidade guarda os
    // da original, e o automático pode ter descido de qualidade depois dela.
    PlayContinuidade antes = continuidadeDe(&antiga, continuidade.idioma);
    int herdado = indice == atual && audioHerdado;
    if (indice == atual) antes.audio = continuidade.audio;
    pthread_mutex_unlock(&verTrava);
    Stream *nova = &fontes[achou];
    int mesmoArquivo = antiga.infoHash[0] && antiga.fileIdx >= 0;
    if (!mesmoArquivo) filtroCompletar(nova);
    PlayContinuidade depois = continuidadeDe(nova, antes.idioma);
    // O mesmo filename completo e tamanho exato podem voltar sem os selos
    // do add-on. Não interpretar essa omissão como uma nova edição de cinema.
    if (antiga.arquivoReal && nova->arquivoReal && antiga.tamanhoBytes &&
        antiga.tamanhoBytes == nova->tamanhoBytes && !stream_edicao(nova))
      depois.corte = antes.corte;
    antes.audio = audioAntesDaRenovacao(&antiga, nova, antes, herdado);
    if (mesmoArquivo) ok = playcontinuidade_audio(antes, depois) != PLAY_TROCA_PERDA;
    else if ((antiga.arquivoReal && nova->arquivoReal && strcmp(antiga.arquivo, nova->arquivo)) ||
        (antiga.videoHash[0] && nova->videoHash[0] && strcasecmp(antiga.videoHash, nova->videoHash)) ||
        playcontinuidade_comparar(antes, depois) == PLAY_TROCA_PERDA)
      ok = 0;
  }
  if (ok) {
    *saida = fontes[achou];
    if (saida->infoHash[0]) {
      int fora = 0, servico = antiga.debridServico - 1;
      ok = servico >= 0 ? debrid_resolver_servico_cache(servico, saida->infoHash, saida->fileIdx,
                                                     saida->url, sizeof saida->url, &fora)
                        : debrid_resolver_cache(saida->infoHash, saida->fileIdx,
                                               saida->url, sizeof saida->url, &fora);
      saida->debridServico = antiga.debridServico;
    }
    ok = ok && saida->url[0] && !falhaCancelada(geracao, cancelado, ctx);
  }
  free(fontes);
  return ok;
}
int stream_vod_renovada_aplicar(int indice, unsigned geracao, const Stream *fonte, uint64_t sessao) {
  if (!fonte || !fonte->url[0] || !nv_perfil_fonte_travar(sessao)) return 0;
  pthread_mutex_lock(&verTrava);
  int ok = geracao == listaGeracao && indice >= 0 && indice < n;
  // Uma escolha manual durante a resolução da URL tem precedência sobre
  // a resposta já validada pelo worker. Canais não têm piso de áudio VOD.
  if (ok && indice == atual && continuidade.audio == PLAY_AUDIO_PRESENTE) {
    PlayContinuidade antes = continuidade;
    antes.audio = audioAntesDaRenovacao(&lista[indice], fonte, antes, audioHerdado);
    ok = playcontinuidade_audio(antes, continuidadeDe(fonte, antes.idioma)) != PLAY_TROCA_PERDA;
  }
  if (ok) { lista[indice] = *fonte; atomic_fetch_add(&folhaRevisao, 1); }
  scanInvalidar();   // #705: mutacao/configuracao invalida a varredura incremental
  pthread_mutex_unlock(&verTrava);
  nv_perfil_sessao_destravar();
  return ok;
}
int stream_falha_renovar(int indice, unsigned geracao, int servico,
                         int (*cancelado)(void *), void *ctx, char *url, unsigned tam) {
  Stream s;
  char resolvida[NV_MEDIA_URL_MAX] = "";
  int fora = 0, ok;
  if (!url || !tam || falhaCancelada(geracao, cancelado, ctx)) return 0;
  url[0] = 0;
  pthread_mutex_lock(&verTrava);
  ok = geracao == listaGeracao && indice >= 0 && indice < n &&
       lista[indice].infoHash[0] && !lista[indice].urlP2P;
  if (ok) s = lista[indice];
  pthread_mutex_unlock(&verTrava);
  if (!ok || falhaCancelada(geracao, cancelado, ctx)) return 0;
  ok = servico >= 0
       ? debrid_resolver_servico_cache(servico, s.infoHash, s.fileIdx,
                                       resolvida, sizeof resolvida, &fora)
       : debrid_resolver_cache(s.infoHash, s.fileIdx, resolvida, sizeof resolvida, &fora);
  if (!ok || !resolvida[0] || strlen(resolvida) >= tam ||
      falhaCancelada(geracao, cancelado, ctx)) return 0;
  snprintf(url, tam, "%s", resolvida);
  return 1;
}

// Snapshot de uma lista que pertence ao proximo episodio. A UI avalia as
// regras antes de despachar; o worker le somente essa copia e a sua politica.
struct StreamPreparo {
  Stream *fontes;
  FonteFalhaCandidata *candidatas;
  int n, nc, teto, falhaAtiva;
  FonteFalhaSessao *politica;
  FonteFiltroConfig filtro;
  FonteFiltroDados filtroVencedor;
  int indiceVencedor;
  DebridContexto debrid;
  uint64_t configuracao;
  uint64_t sessaoPerfil;
};
static uint64_t preparoMarca(uint64_t h, const void *dados, size_t n) {
  const unsigned char *p = dados;
  while (n--) { h ^= *p++; h *= UINT64_C(1099511628211); }
  return h;
}
uint64_t stream_preparo_config_atual(void) {
  FonteFalhaConfig cfg = {0}; DebridContexto contexto = {0};
  fontefalha_config(&cfg); debrid_contexto_capturar(&contexto);
  int a[] = { ajustes_fonte_preparar(), ajustes_fonte_precarregar(), ajustes_fonte_manual(),
    ajustes_fonte_primeira(), ajustes_fonte_escopo(), ajustes_fonte_regex_modo(),
    ajustes_fonte_usar_outros(), ajustes_fonte_ordem_uso(), ajustes_fonte_prioridade(),
    ajustes_fonte_hdr(), ajustes_dolby_vision(), ajustes_dv_mkv(), ajustes_dolby_atmos(),
    ajustes_tamanho_min_gb(), ajustes_tamanho_max_gb(), ajustes_buffer_preset(),
    ajustes_cache_seek_mb(), ajustes_fonte_conferir_varias(), ajustes_fonte_tocar_conferindo(),
    ajustes_fonte_idioma_audio(), ajustes_fonte_ocultar(0), ajustes_fonte_ocultar(1), ajustes_fonte_ocultar(2) };
  unsigned versao = fonteregra_versao();
  uint64_t sessaoPerfil = nv_perfil_fonte_base();   // renovar o token nao muda a escolha
  uint64_t h = preparoMarca(UINT64_C(14695981039346656037), &cfg, sizeof cfg);
  h = preparoMarca(h, a, sizeof a);
  h = preparoMarca(h, &versao, sizeof versao);
  h = preparoMarca(h, &contexto.sessao, sizeof contexto.sessao);
  // O TLS capturado nao pode resolver depois de uma nova busca foreground.
  h = preparoMarca(h, &contexto.busca, sizeof contexto.busca);
  h = preparoMarca(h, &sessaoPerfil, sizeof sessaoPerfil);
  uint64_t rede = stream_preparo_rede();
  if (rede) h = preparoMarca(h, &rede, sizeof rede);
  for (int i = 0; i < DEBRID_N; i++)
    h = preparoMarca(h, contexto.chave[i], strlen(contexto.chave[i]) + 1);
  const char *qualidade = ajustes_qualidade();
  h = preparoMarca(h, qualidade, strlen(qualidade));
  const char *idioma = idiomaPreferidoFonte();
  h = preparoMarca(h, idioma, strlen(idioma));
  // Capacidade de hardware participa dos filtros. Erros aprendidos da lista
  // atual nao invalidam o proximo episodio nem sao instalados por ele.
  h = preparoMarca(h, decoder4k, sizeof decoder4k);
  return h;
}
int stream_preparo_contexto_atual(const StreamPreparo *p) {
  return p && nv_perfil_fonte_atual(p->sessaoPerfil) && p->configuracao == stream_preparo_config_atual();
}
void stream_preparo_liberar(StreamPreparo *p) {
  if (!p) return;
  for (int i = 0; i < p->nc; i++) free((void *)p->candidatas[i].identidade);
  free(p->candidatas); free(p->fontes);
  fontefalha_sessao_liberar(p->politica);
  memset(&p->debrid, 0, sizeof p->debrid);
  free(p);
}
const Stream *stream_preparo_lista(const StreamPreparo *p, int *total) {
  if (total) *total = p ? p->n : 0;
  return p ? p->fontes : NULL;
}
Stream *stream_preparo_tomar_lista(StreamPreparo *p, int *total) {
  if (total) *total = p ? p->n : 0;
  if (!p) return NULL;
  Stream *fontes = p->fontes; p->fontes = NULL; p->n = 0;
  return fontes;
}
typedef struct {
  const Stream *fontes;
  const int *ordem;
  const signed char *grupo;
  const unsigned char *excl;
  int n, melhor, lg;
} PreparoQualidade;
static int preparoGrupoSemPerda(int i, int forte, void *u) {
  const PreparoQualidade *p = u;
  int q;
  for (q = 0; q < p->n && p->ordem[q] != i; q++) {}
  if (q == p->n || p->excl[q] || p->grupo[q] < 0) return 0;
  if (p->melhor < 0 || p->melhor == i) return 1;
  // Como stream_grupo_sem_perda: resolucao nao conta; na mesma resolucao vale
  // a regra de evidencia (Code Geass), menos para o mesmo bingeGroup (forte).
  const Stream *s = &p->fontes[i], *melhor = &p->fontes[p->melhor];
  if (!forte && !ajustes_fonte_primeira() && ajustes_fonte_prioridade() != 2 && s->altura == melhor->altura &&
      notaComparavel(s) + STREAM_MEMORIA_MARGEM < notaComparavel(melhor)) return 0;
  return !(p->lg && s->altura == melhor->altura && stream_e_mp4(melhor) && !stream_e_mp4(s));
}

static int referenciaGrupo(StreamGrupoReferencia *ref);
static int mesmaRota4k(const Stream *g, const Stream *s, EpisodioFonte ep) {
  if (s->altura != 2160 || !s->arquivoReal || !s->audioIdiomas[0] ||
      s->addonIdentidade != g->addonIdentidade || strcmp(s->addonChave, g->addonChave) ||
      strcmp(s->provedor, g->provedor) || s->urlP2P || ehPlugin(s) || ehServidor(s) ||
      s->usenet || s->nzbUrl[0] || s->tsContinuo || s->dolbyVision || s->foraCache || s->cacheNegado ||
      !!s->url[0] != !!g->url[0] || !!s->infoHash[0] != !!g->infoHash[0] ||
      s->appResolvido != g->appResolvido || s->debridServico != g->debridServico ||
      (s->infoHash[0] && s->fileIdx < 0) || indicesDoPacoteDistintos(g, s) ||
      ((g->emCache || g->cacheNativo) && !s->emCache && !s->cacheNativo)) return 0;
  EpisodioFonte arquivo = episodioDoArquivo(s);
  return arquivo.t == ep.t && arquivo.e == ep.e;
}

// O grupo de uma temporada pode trocar de 2160p para 1080p. Somente no
// Próximo automático, considerar a líder que já passou pelos filtros desta
// lista. Nunca promover um 4K pelo rótulo nem buscar uma opção a mais.
static int proximoNaFaixa(const char *alvo, EpisodioFonte ep, const Stream *fontes,
                          int total, int grupo, int lider, StreamGrupoReferencia *ref) {
  if (grupo < 0 || grupo >= total || ep.t < 0 || ajustes_fonte_manual() ||
      ajustes_fonte_primeira() || ajustes_fonte_prioridade() >= 2 || ajustes_fonte_ordem_uso())
    return grupo;
  const Stream *g = &fontes[grupo];
  if (g->altura <= 0 || g->altura >= 2160 || !g->bingeGroup[0] || ehPlugin(g) ||
      g->urlP2P || g->filtro.naoVod || g->usenet || g->nzbUrl[0] || g->tsContinuo || ehServidor(g) ||
      !g->addonIdentidade || !g->addonChave[0] || g->dolbyVision ||
      (!g->url[0] && !g->infoHash[0]) || (g->infoHash[0] && g->fileIdx < 0)) return grupo;
  // A lista privada já traz a líder filtrada. Na instalada, reusar a
  // referência da regra de MP4 desta chamada e nunca a de outra geração.
  if (ref) {
    int i = 0;
    while (i < total && !mesmaRota4k(g, &fontes[i], ep)) i++;
    if (i == total) return grupo;
    lider = referenciaGrupo(ref);
  }
  if (lider < 0 || lider >= total || lider == grupo) return grupo;
  const Stream *s = &fontes[lider];
  if (!mesmaRota4k(g, s, ep) || !cabeNoTeto(s) ||
      strcmp(g->audioIdiomas, s->audioIdiomas) || strcmp(g->legendaIdiomas, s->legendaIdiomas) ||
      g->dolbyAtmos != s->dolbyAtmos || stream_outro_corte(g, s) ||
      !fontepref_preserva_4k(alvo, g, s)) return grupo;
  printf("[fonte] next: preservado 4K da mesma instalação, posição %d\n", lider);
  return lider;
}

int stream_proximo_automatico(int grupo, StreamGrupoReferencia *ref) {
  return proximoNaFaixa(alvoLista, episodioLista, lista, n, grupo, -1, ref);
}

void stream_preparo_definir_episodio(StreamPreparo *p, int t, int e) {
  if (p) { p->debrid.temporada = t; p->debrid.episodio = e; }
}
StreamPreparo *stream_preparo_criar_alvo(const Stream *fontes, int total, int preferidaNext, const char *alvo) {
  if (!fontes || total <= 0) return NULL;
  EpisodioFonte episodioNext = episodioDoAlvo(alvo);
  if (ordemDoAddon()) preferidaNext = -1;
  StreamPreparo *p = calloc(1, sizeof *p);
  int *ordem = NULL, *fila = NULL, *rank = NULL;
  long *pts = NULL;
  unsigned char *acima = NULL, *excl = NULL;
  signed char *grupo = NULL;
  FonteFalhaConfig cfg = {0}; FonteRegraCfg escopo = regraCfg();
  int pref = -1;
  unsigned disponiveis = 0;
  if (!p) return NULL;
  p->indiceVencedor = -1;
  p->sessaoPerfil = nv_perfil_sessao_ler();
  if (!nv_perfil_fonte_atual(p->sessaoPerfil)) goto erro;
  p->fontes = malloc((size_t)total * sizeof *p->fontes);
  if (!p->fontes) goto erro;
  int resolverNativo = debrid_ativo() || p2p_ativo(), preferidaNormal = -1;
  for (int i = 0; i < total; i++) if (!stream_nzb_pendente(&fontes[i]) && (fontes[i].url[0] || resolverNativo)) {
    if (i == preferidaNext) preferidaNormal = p->n;
    p->fontes[p->n] = fontes[i]; p->fontes[p->n].selosPacoteVer = 0;
    filtroCompletar(&p->fontes[p->n++]);
    p->fontes[p->n - 1].filtro.naoVod = fontefalha_addon_ao_vivo(p->fontes[p->n - 1].addonChave);
  }
  // Mesma normalizacao do setter da lista em foreground. O indice da
  // vencedora e da politica ja nasce no vetor que sera instalado no Next.
  total = p->n; preferidaNext = preferidaNormal; fontes = p->fontes;
  if (!total) goto erro;
  p->n = total; p->configuracao = stream_preparo_config_atual();
  debrid_contexto_capturar(&p->debrid); fontefalha_config(&cfg);
  p->filtro = cfg.filtro;
  p->falhaAtiva = cfg.provedores || cfg.addons;
  p->teto = p->falhaAtiva ? 0 : fonteauto_tentativas(ajustes_fonte_primeira() ? FONTEAUTO_PRIMEIRA : FONTEAUTO_MELHOR, 8);
  for (int i = 0; i < DEBRID_N; i++) if (debrid_servico_disponivel(i)) disponiveis |= 1u << i;
  p->politica = fontefalha_sessao_nova(&cfg, disponiveis, preferidaNext);
  p->candidatas = calloc((size_t)total, sizeof *p->candidatas);
  ordem = malloc((size_t)total * sizeof *ordem); fila = malloc((size_t)total * sizeof *fila);
  rank = malloc((size_t)total * sizeof *rank); pts = malloc((size_t)total * sizeof *pts);
  acima = calloc((size_t)total, 1); excl = calloc((size_t)total, 1); grupo = malloc((size_t)total);
  if (!p->politica || !p->fontes || !p->candidatas || !ordem || !fila || !rank || !pts || !acima || !excl || !grupo) goto erro;
  // Mesma ordem final dos addons, independente da ordem de chegada.
  for (int i = 0; i < total; i++) {
    int q = i;
    while (q > 0 && fontes[ordem[q-1]].addonOrdem > fontes[i].addonOrdem) { ordem[q] = ordem[q-1]; q--; }
    ordem[q] = i;
  }
  for (int q = 0; q < total; q++) {
    int i = ordem[q]; const Stream *s = &fontes[i];
    pts[q] = pontosDoAlvo(s, alvo ? alvo : ""); acima[q] = acimaDoTetoAuto(s);
    excl[q] = !filtroPermiteStream(&p->filtro, s) || contradizAlvo(s, episodioNext) ||
              s->urlP2P || (s->foraCache && !s->infoHash[0]) || ehInformativa(s) || incompatRegra(s) || excedeDecoder(s) ||
              (!s->infoHash[0] && fontesmortas_idade(s) >= 0);
    grupo[q] = grupoDaFonte(&escopo, s); rank[q] = fonteregra_ordem_rank(s->provedor);
    if (i == preferidaNext && fonteregra_no_escopo(&escopo, ehPlugin(s))) pref = q;
  }
  if (lgMp4Primeiro()) mp4PrimeiroNasFontes(fontes, alvo ? alvo : "", ordem, pts, grupo, excl, total);
  int modo = ajustes_fonte_primeira() ? FONTEAUTO_PRIMEIRA : FONTEAUTO_MELHOR;
  int ordemUso = ajustes_fonte_ordem_uso();
#ifdef NV_PLAYHISTORICO_ATIVO
  historicoDesempatar(fontes, ordem, total, pref, pts, grupo, acima, excl, modo, ordemUso);
#endif
  int nc = fonteauto_fila_o(modo, total, pref, pts, acima, excl, grupo, rank, ordemUso, total, fila);
  if (!ordemDoAddon() && preferidaNext < 0 && alvo && alvo[0]) {
    PreparoQualidade qualidade = {fontes, ordem, grupo, excl, total,
                                 nc > 0 ? ordem[fila[0]] : -1, lgMp4Primeiro()};
    // O preparo e sempre do PROXIMO episodio: primeiro o bingeGroup da fonte
    // que esta tocando (fontepref.h, Next), depois a memoria do titulo.
    int lembrada = fontepref_escolher_lista_next(alvo, fontes, total, preparoGrupoSemPerda, &qualidade);
    if (lembrada >= 0 && lembrada < total && fontes[lembrada].altura < 2160 &&
        qualidade.melhor >= 0 && fontes[qualidade.melhor].altura == 2160 &&
        preparoGrupoSemPerda(lembrada, 1, &qualidade))
      lembrada = proximoNaFaixa(alvo, episodioNext, fontes, total, lembrada, qualidade.melhor, NULL);
    if (lembrada >= 0 && fonteregra_no_escopo(&escopo, ehPlugin(&fontes[lembrada]))) {
      for (int q = 0; q < total; q++) if (ordem[q] == lembrada) { pref = q; break; }
      // A politica de providers tambem recebe a preferida da lista propria.
      fontefalha_sessao_liberar(p->politica);
      p->politica = fontefalha_sessao_nova(&cfg, disponiveis, lembrada);
      if (!p->politica) goto erro;
      nc = fonteauto_fila_o(modo, total, pref, pts, acima, excl, grupo, rank, ordemUso, total, fila);
    }
  }
  for (int q = 0; q < nc; q++) {
    int i = ordem[fila[q]]; const Stream *s = &fontes[i];
    char identidade[sizeof s->url + sizeof s->cabecalhos + 2];
    stream_falha_identidade(s, identidade, sizeof identidade);
    FonteFalhaCandidata *c = &p->candidatas[p->nc];
    c->identidade = strdup(identidade);
    if (!c->identidade) goto erro;
    c->indice = i; c->nativa = s->infoHash[0] != 0; c->ordemAddon = s->addonOrdem;
    c->grupo = grupo[fila[q]];
    c->ordemUsuario = ordemUso;
    c->lembrada = pref == fila[q];
    stream_filtro_dados(s, &c->filtro);
    snprintf(c->addon, sizeof c->addon, "%s", s->addonChave); p->nc++;
  }
  free(ordem); free(fila); free(rank); free(pts); free(acima); free(excl); free(grupo);
  return p;
erro:
  free(ordem); free(fila); free(rank); free(pts); free(acima); free(excl); free(grupo);
  stream_preparo_liberar(p); return NULL;
}
StreamPreparo *stream_preparo_criar(const Stream *fontes, int total, int preferidaNext) {
  return stream_preparo_criar_alvo(fontes, total, preferidaNext, "");
}
int stream_preparo_resolver(StreamPreparo *p, int (*cancelado)(void *), void *ctx,
                            Stream *fonte, int *indice, FonteFalhaSessao **politica) {
  int resultado = 0;
  if (indice) *indice = -1;
  if (politica) *politica = NULL;
  if (!p || !fonte || !p->politica) return 0;
  debrid_contexto_entrar(&p->debrid);
  for (;;) {
    if (!nv_perfil_fonte_atual(p->sessaoPerfil) || (cancelado && cancelado(ctx))) { resultado = -1; break; }
    if (p->teto && fontefalha_tentativas(p->politica) >= p->teto) break;
    FonteFalhaRota r;
    if (fontefalha_proxima(p->politica, p->candidatas, p->nc, 1, &r) != FONTEFALHA_PROXIMA) break;
    const Stream *s = &p->fontes[r.indice];
    char url[NV_MEDIA_URL_MAX] = "", fim[NV_MEDIA_URL_MAX], mime[96] = "";
    long corpo = -1; int fora = 0, ok = 0;
    if (!fontefalha_tentar(p->politica, &p->candidatas[r.candidata], r.servico)) break;
    if (!nv_perfil_fonte_atual(p->sessaoPerfil) || (cancelado && cancelado(ctx))) { resultado = -1; break; }
    if (r.servico >= 0) {
      ok = debrid_resolver_servico_cache(r.servico, s->infoHash, s->fileIdx, url, sizeof url, &fora);
      if (!debrid_servico_disponivel(r.servico)) fontefalha_provedor_recusado(p->politica, r.servico);
    } else if (s->infoHash[0]) ok = debrid_resolver_cache(s->infoHash, s->fileIdx, url, sizeof url, &fora);
    else if (s->url[0] && resolverUrl(s->url, s->cabecalhos, stream_usenet_sonda_s(s), fim, sizeof fim, mime, sizeof mime, &corpo) &&
             !naovideo_mime(mime, fim, corpo) && !enderecoDeAviso(fim) && !playlistVazia(fim, s->cabecalhos)) {
      snprintf(url, sizeof url, "%s", fim); ok = 1;
    }
    if (!nv_perfil_fonte_atual(p->sessaoPerfil) || (cancelado && cancelado(ctx))) { resultado = -1; break; }
    if (!ok || !url[0] || !fontefalha_url_registrar(p->politica, url)) continue;
    *fonte = *s; snprintf(fonte->url, sizeof fonte->url, "%s", url);
    fonte->conferencia = FA_OK;
    fonte->debridServico = r.servico + 1; fonte->urlP2P = 0;
    if (s->infoHash[0]) cacheConfirmarCopia(fonte);
    p->fontes[r.indice] = *fonte;
    p->indiceVencedor = r.indice;
    p->filtroVencedor = p->candidatas[r.candidata].filtro;
    if (indice) *indice = r.indice;
    if (politica && p->falhaAtiva) { *politica = p->politica; p->politica = NULL; }
    resultado = 1; break;
  }
  debrid_contexto_sair();
  if (resultado == 0 && politica && p->falhaAtiva) { *politica = p->politica; p->politica = NULL; }
  return resultado;
}

int stream_preparo_renovar(StreamPreparo *p, int indice, int (*cancelado)(void *),
                           void *ctx, Stream *fonte) {
  if (!p || !p->fontes || !fonte || indice < 0 || indice >= p->n ||
      !nv_perfil_fonte_atual(p->sessaoPerfil) || (cancelado && cancelado(ctx))) return 0;
  const Stream *s = &p->fontes[indice];
  FonteFiltroDados filtroAtual;
  stream_filtro_dados(s, &filtroAtual);
  if (incompatRegra(s) || indice != p->indiceVencedor ||
      !fontefiltro_renovacao_permite(&p->filtro, &p->filtroVencedor, &filtroAtual)) return 0;
  char url[NV_MEDIA_URL_MAX] = "", fim[NV_MEDIA_URL_MAX], mime[96] = "";
  int ok = 0, fora = 0;
  long corpo = -1;
  debrid_contexto_entrar(&p->debrid);
  if (s->infoHash[0]) {
    int servico = s->debridServico - 1;
    ok = servico >= 0
       ? debrid_resolver_servico_cache(servico, s->infoHash, s->fileIdx, url, sizeof url, &fora)
       : debrid_resolver_cache(s->infoHash, s->fileIdx, url, sizeof url, &fora);
  } else if (s->url[0] && resolverUrl(s->url, s->cabecalhos, stream_usenet_sonda_s(s), fim, sizeof fim, mime, sizeof mime, &corpo) &&
             !naovideo_mime(mime, fim, corpo) && !enderecoDeAviso(fim) && !playlistVazia(fim, s->cabecalhos)) {
    snprintf(url, sizeof url, "%s", fim); ok = 1;
  }
  debrid_contexto_sair();
  if (!ok || !url[0] || !nv_perfil_fonte_atual(p->sessaoPerfil) || (cancelado && cancelado(ctx))) return 0;
  *fonte = *s; snprintf(fonte->url, sizeof fonte->url, "%s", url);
  if (s->infoHash[0]) cacheConfirmarCopia(fonte);
  p->fontes[indice] = *fonte;
  return 1;
}
int stream_preparo_continuar(StreamPreparo *p, FonteFalhaSessao **politica) {
  if (!p || !p->fontes) return 0;
  if (politica && *politica) {
    fontefalha_sessao_liberar(p->politica);
    p->politica = *politica; *politica = NULL;
  }
  return p->politica != NULL;
}
FonteFalhaSessao *stream_preparo_tomar_politica(StreamPreparo *p) {
  if (!p) return NULL;
  FonteFalhaSessao *politica = p->politica; p->politica = NULL;
  return politica;
}

int stream_falha_aplicar_sessao(int indice, unsigned geracao, int servico,
                              const char *url, uint64_t sessao) {
  int ok = 0;
  if (!nv_perfil_fonte_travar(sessao)) return 0;
  pthread_mutex_lock(&verTrava);
  if (nv_perfil_fonte_atual(sessao) && geracao == listaGeracao &&
      indice >= 0 && indice < n && url && *url &&
      strlen(url) < sizeof lista[indice].url) {
    memmove(lista[indice].url, url, strlen(url) + 1);
    lista[indice].debridServico = servico + 1;
    lista[indice].urlP2P = 0;
    lista[indice].conferencia = FA_OK;
    atomic_fetch_add(&folhaRevisao, 1);
    scanInvalidar();   // #705: mutacao/configuracao invalida a varredura incremental
    if (lista[indice].infoHash[0]) cacheConfirmar(&lista[indice]);
    ok = 1;
  }
  pthread_mutex_unlock(&verTrava);
  nv_perfil_sessao_destravar();
  return ok;
}
int stream_falha_aplicar(int indice, unsigned geracao, int servico, const char *url) {
  return stream_falha_aplicar_sessao(indice, geracao, servico, url,
                                   nv_perfil_sessao_ler());
}

// Escolha MANUAL ja resolvida pela folha (#784): semeia a sessao com a
// identidade/URL reais da fonte para o failover seguinte nao repeti-la e
// contar o primeiro link como tentativa consumida. 0 se a fonte nao existe.
int stream_falha_semear_manual(FonteFalhaSessao *sessao, int indice,
                              unsigned geracao, const char *url) {
  FonteFalhaCandidata c;
  char id[sizeof ((Stream *)0)->url + sizeof ((Stream *)0)->cabecalhos + 48];
  int ok = 0;
  if (!sessao || !url || !*url) return 0;
  pthread_mutex_lock(&verTrava);
  if (geracao == listaGeracao && indice >= 0 && indice < n) {
    const Stream *s = &lista[indice];
    memset(&c, 0, sizeof c);
    stream_falha_identidade(s, id, sizeof id);
    c.identidade = id;
    c.indice = indice;
    c.nativa = s->infoHash[0] != 0;
    // O snapshot do parse nao tem o estado de cache vivo; a folha exibe com
    // stream_filtro_dados, entao a semeadura usa o mesmo dado (F67).
    stream_filtro_dados(s, &c.filtro);
    if (filtroRevelado) c.filtro.naoVod = 1;   // ja tocando, por escolha
    c.ordemAddon = s->addonOrdem;
    snprintf(c.addon, sizeof c.addon, "%s", s->addonChave);
    int servico = s->infoHash[0] && s->debridServico > 0 ? s->debridServico - 1
                                                       : FONTEFALHA_DIRETA;
    // Semear so se nao tentada ainda: a mesma URL resolvida pela folha
    // nao pode consumir uma segunda vaga do orcamento.
    sessaoFiltroTemporario(sessao);
    ok = fontefalha_semear(sessao, &c, servico, url);
    if (ok && farolacao_fonte_tentada_marcar) farolacao_fonte_tentada_marcar(geracao, indice);
  }
  pthread_mutex_unlock(&verTrava);
  return ok;
}

// FONTEIA — ordenacao de fontes pelo worker de IA (src/fonteia.h). Disparo
// uma vez por geracao da lista, na primeira montagem da fila que tiver ao
// menos duas candidatas: a consulta sai em fio proprio e cada montagem usa a
// ordem valida JA RECEBIDA — o play nunca espera a API. Modo PRIMEIRA e a
// ordem que a pessoa curou no addon: nem se consulta. A preferida lembrada
// entra na frente por fonteauto e a permutacao nunca a derruba.
static unsigned iaGer;
typedef struct { int indice, codec; uint64_t marcas; } IaMapa;
static IaMapa  iaMapaLista[FONTEIA_MAX];
static int     iaMapaN, iaDisparada;
static char    iaConj[24];
static uint64_t iaSessao;

// A escolha manual e as ordens explícitas do add-on prevalecem inclusive
// se o ajuste mudar entre o disparo e a resposta.
static int iaOrdemExplicita(void) {
  return ajustes_fonte_manual() || ordemDoAddon() || ajustes_fonte_ordem_uso();
}

static uint64_t iaFnv(const char *s, uint64_t h) {
  while (s && *s) { h ^= (unsigned char)*s++; h *= 1099511628211ULL; }
  return h;
}

// A vazao medida de verdade, conservadora: a MENOR janela sustentada (p20)
// entre os hosts de midia com medida suficiente. Sem medida nenhuma, 0 — e
// a consulta nem sai (o julgamento sem rede real seria chute).
static double iaVazaoMbps(int *estavel) {
  StreamfitFoto f;
  double menor = 0;
  int i, hosts = 0;
  streamfit_foto(&f, streamfit_agora_ms());
  for (i = 0; i < f.n; i++) {
    if (f.hosts[i].amostras < 3 || f.hosts[i].sustentadoKbps <= 0) continue;
    hosts++;
    if (!menor || f.hosts[i].sustentadoKbps < menor) menor = f.hosts[i].sustentadoKbps;
  }
  *estavel = hosts >= 2;
  return menor / 1000.0;
}

// O worker exige a dupla completa. Um absoluto sem temporada, sufixo
// incompleto ou valor fora do contrato mantém só a fila local.
static int iaTipoAlvo(int *tipo, int *temporada, int *episodio) {
  *tipo = FONTEIA_FILME; *temporada = 0; *episodio = 0;
  if (!alvoLista[0]) return 0;
  if (!idbase_tem_episodio(alvoLista)) return 1;
  if (episodioLista.t < 0 || episodioLista.t > 100 || episodioLista.e > 2000) return 0;
  *tipo = FONTEIA_EPISODIO;
  *temporada = episodioLista.t; *episodio = episodioLista.e;
  return 1;
}

// Os metadados publicos da candidata, chamado com verTrava. Nada de url,
// cabecalho ou identidade de conta: so o que o julgamento precisa.
static void iaExtrair(FonteiaCand *o, const Stream *s, double durSeg, IaMapa *local) {
  memset(o, 0, sizeof *o);
  if (s->rotulo[0] && s->descricao[0])
    snprintf(o->nome, sizeof o->nome, "%.100s %.138s", s->rotulo, s->descricao);
  else if (s->rotulo[0])
    snprintf(o->nome, sizeof o->nome, "%.239s", s->rotulo);
  else
    snprintf(o->nome, sizeof o->nome, "%.239s", s->descricao);
  o->resolucao = s->altura;
  { int cf = codecDaFonte(s);
    local->codec = cf;
    if (cf == 0) snprintf(o->codec, sizeof o->codec, "hevc");
    else if (cf == 1) snprintf(o->codec, sizeof o->codec, "h264");
    else if (cf == 2) snprintf(o->codec, sizeof o->codec, "vp9");
    else if (cf == 3) snprintf(o->codec, sizeof o->codec, "av1"); }
  { uint64_t b = s->badges | badges_detectar(s->rotulo) |
                 badges_detectar(s->descricao) | badges_detectar(s->arquivo);
    local->marcas = b;
    o->hdr = (b & (badges_bit("v-hdr") | badges_bit("v-hdr10") | badges_bit("v-hdr10plus"))) || s->dolbyVision ? 1 : 0; }
  o->dolbyVision = s->dolbyVision ? 1 : 0;
  { uint64_t bytes = s->tamanhoBytes ? s->tamanhoBytes
                    : s->tamanhoMB > 0 ? (uint64_t)s->tamanhoMB * UINT64_C(1048576) : 0;
    if (bytes) {
      o->tamanhoMb = (double)bytes / 1048576.0;
      if (durSeg >= 60.0) o->bitrateMbps = (double)bytes * 8.0 / durSeg / 1e6;
    } }
  o->tipoFonte = s->debridServico > 0 ? FONTEIA_TF_DEBRID
               : s->infoHash[0] ? FONTEIA_TF_P2P
               : s->url[0] ? FONTEIA_TF_DIRETO : FONTEIA_TF_DESCONH;
  o->seeders = s->temSemeadores ? s->semeadores : -1;
  snprintf(o->audioIdiomas, sizeof o->audioIdiomas, "%.120s", s->audioIdiomas);
  o->multipartes = 0;
  snprintf(o->provedor, sizeof o->provedor, "%.39s", s->provedor);
}

// O passo da fila: dispara a consulta do conjunto se ainda nao saiu e aplica
// a ordem pronta. Trava propria porque o caminho real do automatico monta a
// fila FORA da verTrava; sem rede e sem espera — a copia dos dados sai no
// fio proprio em fonteia_consultar e a aplicacao so usa o que ja chegou.
// O DISPARO acontece no topo do fluxo real do play, antes da conferencia de
// cache em lote: aquela chamada de rede — centenas de ms a segundos — e a
// janela natural em que a resposta do worker chega SEM custar nada, porque o
// play ja estava parado nela por causa propria. As candidatas sao as primeiras
// da ordem de exibicao com algo tocavel: o mapa cobre a mais de proposito
// (excluidas depois nao atrapalham — a costura traduz por indice da lista) e
// nunca a menos do que a fila real usa. Sem consentimento nenhum byte sai;
// sem medida de vazao o julgamento seria chute e a consulta nem sai.
static void iaDisparo(int modo) {
  int k;
  pthread_mutex_lock(&verTrava);
  // A invalidacao vem antes de qualquer saida: geracao nova aposenta o mapa
  // anterior mesmo em PRIMEIRA — nada de contexto velho esperando para valer.
  if (listaGeracao != iaGer) {
    uint64_t h = iaFnv(alvoLista, UINT64_C(1469598103934665603));
    h ^= (uint64_t)listaGeracao * UINT64_C(1099511628211);
    iaGer = listaGeracao;
    iaDisparada = 0;
    iaMapaN = 0;
    snprintf(iaConj, sizeof iaConj, "c%014llx", (unsigned long long)(h & ((UINT64_C(1) << 56) - 1)));
  }
  if (modo != FONTEAUTO_MELHOR || iaOrdemExplicita()) { pthread_mutex_unlock(&verTrava); return; }
  if (!iaDisparada) {
    FonteiaPedido p;
    FonteiaCand c[FONTEIA_MAX];
    int nc = 0;
    double durSeg = !strcmp(alvoLista, fitFotoAlvo) ? fitFotoSeg : 0;
    memset(&p, 0, sizeof p);
    iaDisparada = 1;
    p.vazaoMbps = iaVazaoMbps(&p.redeEstavel);
    p.consentiu = farolconsent_llm_ativo();
    if (!p.consentiu || !(p.vazaoMbps > 0) || !iaTipoAlvo(&p.tipo, &p.temporada, &p.episodio)) {
      pthread_mutex_unlock(&verTrava); return;
    }
    snprintf(p.conjunto, sizeof p.conjunto, "%s", iaConj);
    p.titulo = "";
    const char *idioma = idiomaPreferidoFonte();
    p.idiomasPreferidos = *idioma ? idioma : NULL;
    { static char codecsHw[64];
      int hdr, dv, hevc, av1, dec[4], algum1 = 0, todosZero = 1, i;
      incompatPlataforma();   // ajustes por plataforma (tpk/webos) antes de ler
      stream_capacidades(&hdr, &dv, &hevc, &av1);
      stream_decoder4k(dec);
      // As mesmas capacidades que as regras de compatibilidade ja usam: 1 e
      // evidencia positiva, 0 ausencia comprovada, -1 desconhecido — e
      // desconhecido nao vira afirmacao nenhuma no pedido.
      p.hdrCap = hdr == 1;
      p.dvCap = dv == 1;
      p.hlgCap = 0;   // nenhuma plataforma detecta HLG hoje: ausencia, nao negacao
      codecsHw[0] = 0;
      if (dec[0] == 1) strncat(codecsHw, "hevc,", sizeof codecsHw - strlen(codecsHw) - 1);
      if (dec[1] == 1) strncat(codecsHw, "h264,", sizeof codecsHw - strlen(codecsHw) - 1);
      if (dec[2] == 1) strncat(codecsHw, "vp9,", sizeof codecsHw - strlen(codecsHw) - 1);
      if (dec[3] == 1) strncat(codecsHw, "av1,", sizeof codecsHw - strlen(codecsHw) - 1);
      if (codecsHw[0]) codecsHw[strlen(codecsHw) - 1] = 0;
      p.codecsHw = codecsHw;
      for (i = 0; i < 4; i++) { if (dec[i] == 1) algum1 = 1; if (dec[i] != 0) todosZero = 0; }
      // O teto de resolucao sai da evidencia do decodificador: algum codec 4K
      // comprovado e 2160; nenhum codec 4K passa em nada e 1080; o resto e
      // desconhecido e fica de fora — nunca chute.
      p.resolucaoMax = algum1 ? 2160 : todosZero ? 1080 : 0;
    }
    for (k = 0; k < n && nc < FONTEIA_MAX; k++) {
      int li = ORD(k);
      if (!fonteOferecida(&lista[li]) || ehInformativa(&lista[li])) continue;
      iaExtrair(&c[nc], &lista[li], durSeg, &iaMapaLista[nc]);
      iaMapaLista[nc].indice = li;
      nc++;
    }
    if (nc >= 2) {
      iaSessao = nv_perfil_sessao_ler();
      fonteia_consultar(&p, c, nc);
      iaMapaN = nc;
    } else iaDisparada = 0; // uma lista parcial ainda pode ganhar uma segunda fonte
  }
  pthread_mutex_unlock(&verTrava);
}

// Limites locais da recomendação, congelados apenas para as tentativas deste
// Play. A corrida não pode ler a lista mutável com sua própria trava na mão.
// Nenhum desses dados é enviado. O bit j de pares[i] permite trocar i com j.
_Static_assert(VER_MAX <= 32, "matriz de pares de IA");
typedef struct {
  int n, mapaN, indice[VER_MAX], consulta[VER_MAX];
  uint32_t pares[VER_MAX];
  unsigned geracao;
  uint64_t sessao;
  char conjunto[sizeof iaConj];
} IaFila;

typedef struct {
  FonteNota nota;
  EpisodioFonte episodio;
  uint64_t marcas;
  int codec, perfil;
  const char *edicao;
} IaQualidade;

static int mesmaQualidadeTecnica(const Stream *a, const Stream *b, const IaQualidade *x, const IaQualidade *y) {
  // Pontos iguais por compensação entre atributos não provam equivalência.
  // Inclusive em "Começar rápido", manter evidência de bitrate e áudio.
  // O chamador confere o corte e o veredito conforme a etapa da escolha.
  return !episodiosDistintos(x->episodio, y->episodio) && !indicesDoPacoteDistintos(a, b) &&
         a->altura == b->altura && a->dolbyVision == b->dolbyVision &&
         a->dolbyAtmos == b->dolbyAtmos && a->mp4 == b->mp4 && a->av1 == b->av1 &&
         a->badges == b->badges &&
         a->emCache == b->emCache && a->cacheNegado == b->cacheNegado &&
         a->cacheNativo == b->cacheNativo && a->debridServico == b->debridServico &&
         !!a->infoHash[0] == !!b->infoHash[0] && !!a->url[0] == !!b->url[0] &&
         a->filtro.ac3Explicito == b->filtro.ac3Explicito &&
         !memcmp(a->filtro.valores, b->filtro.valores, sizeof a->filtro.valores) &&
         !strcmp(a->container, b->container) && !strcmp(a->audioIdiomas, b->audioIdiomas) &&
         !strcmp(a->audioTexto, b->audioTexto) && !strcmp(a->audioRotulos, b->audioRotulos) &&
         !strcmp(a->legendaIdiomas, b->legendaIdiomas) &&
         x->marcas == y->marcas && x->codec == y->codec && x->perfil == y->perfil &&
         x->nota.tier == y->nota.tier && x->nota.kbps == y->nota.kbps &&
         x->nota.bits10 == y->nota.bits10 && x->nota.codec == y->nota.codec &&
         x->nota.audio == y->nota.audio && x->nota.idioma == y->nota.idioma &&
         x->nota.alertas == y->nota.alertas;
}
static int iaMesmoFormato(const Stream *a, const Stream *b, const IaQualidade *x, const IaQualidade *y) {
  return a->conferencia == b->conferencia && mesmaQualidadeTecnica(a, b, x, y) &&
         !strcmp(x->edicao ? x->edicao : "", y->edicao ? y->edicao : "");
}

// fila[] ainda contém posições em ordem[]. Reaproveitar pontos, teto e grupo
// já calculados, inclusive o ajuste de MP4 da LG. Cada fonte é lida uma vez.
static void iaCongelar(IaFila *ia, const int *fila, int nf, const int *ordem,
                       const long *pts, const signed char *grp, const unsigned char *acima,
                       unsigned geracao, uint64_t sessao) {
  if (nf < 2 || nf > VER_MAX) return;
  IaQualidade sinal[VER_MAX];
  pthread_mutex_lock(&verTrava);
  if (iaMapaN < 2 || iaGer != geracao || listaGeracao != geracao ||
      !nv_perfil_fonte_mesma(iaSessao, sessao) || !nv_perfil_fonte_atual(sessao)) goto fim;
  ia->geracao = geracao;
  ia->sessao = sessao;
  ia->mapaN = iaMapaN;
  memcpy(ia->conjunto, iaConj, sizeof ia->conjunto);
  for (int i = 0; i < nf; i++) {
    int q = fila[i], li = ordem[q];
    if (li < 0 || li >= n) goto fim;
    ia->indice[i] = li;
    ia->consulta[i] = -1;
    const Stream *s = &lista[li];
    if (s->altura <= 0 || grp[q] < 0 || ehServidor(s) || ehPlugin(s) || s->filtro.naoVod ||
        s->tsContinuo || s->usenet || s->urlP2P || s->foraCache || s->naoVideo) continue;
    int par = 0;
    for (int j = 0; j < nf; j++) {
      int p = fila[j];
      if (i != j && pts[q] == pts[p] && grp[q] == grp[p] && acima[q] == acima[p]) { par = 1; break; }
    }
    if (!par) continue;
    int k = 0;
    while (k < iaMapaN && iaMapaLista[k].indice != li) k++;
    if (k == iaMapaN) continue; // chegou depois do pedido
    sinal[i].episodio = episodioDoArquivo(s);
    if (episodiosDistintos(episodioLista, sinal[i].episodio)) continue;
    ia->consulta[i] = k;
    notaDe(s, &sinal[i].nota);
    sinal[i].codec = iaMapaLista[k].codec;
    sinal[i].marcas = iaMapaLista[k].marcas;
    sinal[i].perfil = s->dolbyVision ? (perfil5(s) ? 5 : perfil8(s) ? 8 : 0) : 0;
    sinal[i].edicao = stream_edicao(s);
    for (int j = 0; j < i; j++) {
      int p = fila[j];
      if (ia->consulta[j] < 0 || pts[q] != pts[p] || grp[q] != grp[p] || acima[q] != acima[p] ||
          !iaMesmoFormato(s, &lista[ia->indice[j]], &sinal[i], &sinal[j])) continue;
      ia->pares[i] |= UINT32_C(1) << j;
      ia->pares[j] |= UINT32_C(1) << i;
    }
  }
#ifdef NV_PLAYHISTORICO_ATIVO
  playhistorico_restringir(lista, ia->indice, nf, ia->pares);
#endif
  ia->n = nf;
fim:
  pthread_mutex_unlock(&verTrava);
}

// Inserção estável por prioridade recebida. Verificar CADA par atravessado,
// inclusive quando há uma terceira fonte entre duas rotas com histórico.
static int iaPermutar(const IaFila *ia, const int *fila, int nf, int pin,
                      const int *rank, int corrida, int *ord) {
  int pos[VER_MAX], prioridade[VER_MAX], mudou = 0;
  for (int i = 0; i < nf; i++) {
    int p = 0;
    while (p < ia->n && ia->indice[p] != fila[i]) p++;
    if (p == ia->n) return 0;
    pos[i] = p;
    int r = ia->consulta[p] >= 0 ? rank[ia->consulta[p]] : -1;
    prioridade[i] = r < 0 ? FONTEIA_MAX : r;
    ord[i] = i;
    // A prioridade viva escolhe entre TODAS as prontas. Só pode ser usada
    // se nenhuma delas puder ultrapassar uma pendente de qualidade superior.
    if (corrida) for (int j = pin; j < i; j++)
      if (!(ia->pares[p] & (UINT32_C(1) << pos[j]))) return 0;
    int j = i;
    while (j > pin && prioridade[ord[j-1]] > prioridade[i] &&
           (ia->pares[p] & (UINT32_C(1) << pos[ord[j-1]]))) {
      ord[j] = ord[j-1];
      j--; mudou = 1;
    }
    ord[j] = i;
  }
  return mudou;
}

// A resposta pronta só desempata. Sem resposta ou após troca de contexto,
// a primeira verificação e cada cauda serial conservam a fila local.
static void iaAplicar(int *fila, int nf, int pin, const IaFila *ia) {
  int rank[FONTEIA_MAX], ord[VER_MAX], copia[VER_MAX];
  if (!ia || nf < 2 || nf > ia->n || ajustes_fonte_primeira() || iaOrdemExplicita() ||
      !nv_perfil_fonte_atual(ia->sessao) ||
      !fonteia_ordem_pronta(ia->conjunto, ia->mapaN, rank, FONTEIA_MAX)) return;
  pthread_mutex_lock(&verTrava);
  int mesmaLista = listaGeracao == iaGer && iaGer == ia->geracao;
  pthread_mutex_unlock(&verTrava);
  if (!mesmaLista || !iaPermutar(ia, fila, nf, pin, rank, 0, ord)) return;
  memcpy(copia, fila, (size_t)nf * sizeof *fila);
  for (int i = 0; i < nf; i++) fila[i] = copia[ord[i]];
}

// Chamar com verTrava: Play e descricao consultam a mesma fila, sem rede.
static int filaDoPlay(int tentativas, int pref, int *fila, int *livres) {
  int nf, q, total = n;
  FonteFiltroConfig filtroPlay; fontefalha_filtro(&filtroPlay);
  int modo = ajustes_fonte_primeira() ? FONTEAUTO_PRIMEIRA : FONTEAUTO_MELHOR;
  long *pts;
  unsigned char *acima, *excl;
  signed char *grp;
  int *rk, ordemUso = ajustes_fonte_ordem_uso();
  *livres = 0;
  tentativas = fonteauto_tentativas(modo, tentativas);
  if (total < 1) return 0;
  if (pref >= 0 && pref < n && !ehServidor(&lista[pref]) && temServidor()) pref = -1;
  if (tentativas > total) tentativas = total;
  if (tentativas > VER_MAX) tentativas = VER_MAX;
  pts = malloc(sizeof *pts * (size_t)total);
  acima = calloc((size_t)total, 1);
  excl = calloc((size_t)total, 1);
  grp = calloc((size_t)total, 1);
  rk = calloc((size_t)total, sizeof *rk);
  if (!pts || !acima || !excl || !grp || !rk) {
    free(pts); free(acima); free(excl); free(grp); free(rk);
    return -1;
  }
  // A FILA E MONTADA NA ORDEM DE EXIBICAO (#221) e traduzida de volta para
  // indice: o desempate de fonteauto_fila ("o de menor indice, que e a ordem
  // do addon") so vale se a posicao for a da lista inteira, e nao a de chegada.
  { int *ordem = malloc(sizeof *ordem * (size_t)total), posPref = -1;
    FonteRegraCfg cfgEscopo = regraCfg();
    if (!ordem) {
      free(pts); free(acima); free(excl); free(grp); free(rk);
      return -1;
    }
    for (q = 0; q < total; q++) {
      int i = ORD(q);
      ordem[q] = i;
      // A lembrada entra na frente da fila, mas nunca fora do escopo: plugin
      // escolhido a mao num dia nao toca sozinho com "so add-ons" (bloqueador
      // 2.0.3).
      if (i == pref && fonteregra_no_escopo(&cfgEscopo, ehPlugin(&lista[i]))) posPref = q;
      pts[q] = pontos(&lista[i]);
      acima[q] = (unsigned char)!cabeNoTeto(&lista[i]);
      excl[q] = (unsigned char)foraDoAuto(i);
      grp[q] = (signed char)grupoDe(i);
      rk[q] = fonteregra_ordem_rank(lista[i].provedor);
      if (!excl[q]) (*livres)++;
    }
    // LG: o MP4 da mesma faixa na frente, a mesma regra do automatico.
    if (lgMp4Primeiro()) mp4PrimeiroNaFaixa(ordem, pts, grp, excl, total);
#ifdef NV_PLAYHISTORICO_ATIVO
    historicoDesempatar(lista, ordem, total, posPref, pts, grp, acima, excl, modo, ordemUso);
#endif
    nf = fonteauto_fila_o(modo, total, posPref, pts, acima, excl, grp, rk, ordemUso, tentativas, fila);
    for (q = 0; q < nf; q++) fila[q] = ordem[fila[q]];
    free(ordem); }
  free(pts); free(acima); free(excl); free(grp); free(rk);
  return nf;
}

int stream_play_candidata(void) {
  static unsigned versao, memoria, historico;
  static int valida, candidata;
  // The sheet snapshot covers source/addon revisions, preferida and settings.
  folhaDados();
  unsigned rev = fontepref_revisao(), revHistorico = playhistorico_revisao();
  if (valida && versao == folhaDadosVersao && memoria == rev && historico == revHistorico)
    return candidata;
  int fila[1], livres, nf, pref = preferida;
  // Resolver como Play mesmo sem preparo, sem alterar preferida no desenho.
  // Fora de verTrava: fontepref consulta a lista para casar a escolha salva.
  if (alvoLista[0]) {
    int lembrada = ajustes_fonte_manual() ? fontepref_escolher_manual(alvoLista)
                                        : fontepref_escolher(alvoLista);
    if (lembrada >= 0) pref = lembrada;
  }
  pthread_mutex_lock(&verTrava);
  nf = filaDoPlay(1, pref, fila, &livres);
  pthread_mutex_unlock(&verTrava);
  candidata = nf > 0 ? fila[0] : -1;
  versao = folhaDadosVersao; memoria = fontepref_revisao(); historico = revHistorico;
  valida = nf >= 0;
  return candidata;
}

// DEBRID CACHE OF THE LIST (owner 27/11/2026, LG log: AIO marked all 198
// link-less torrents not cached). The link-less torrents of the list are asked
// to TorBox and Premiumize in a batch, like NuvioTVSmart: cached ones turn
// "In cache" and move up (auto-play starts from them), and a hash every active
// service said no to is out (foraDebrid). Real-Debrid/AllDebrid cannot be asked
// in a batch: with one of them active a "no" stays unknown, and the cache-only
// resolve of auto-play answers for them. Runs before the auto-play pick (job
// thread) and on a thread of its own while the source sheet is open. Each row
// is checked once per list, at most `max` per run. BLOCKS; needs a debrid
// context on the thread.
#define LOTE_MAX 200
static _Atomic int loteRodando, loteDeNovo, loteFoco;
// cacheConsultado também vale durante a requisição. Enquanto não houver
// uma resposta, a posição desta fonte na fila ainda pode mudar.
static int cacheMutavel(const Stream *s) {
  return !s->url[0] && strlen(s->infoHash) >= 32 && !s->emCache &&
         !s->cacheNativo && !s->foraDebrid;
}
typedef struct {
  char hash[48];
  int indice, pos;
  unsigned char ok, naoDe, pendente;
} CacheLinha;

// A consulta é por hash, a escolha e a resolução continuam por fonte e
// arquivo. TorBox tem aliases por bloco e deduplica dentro dele em debrid.c.
// Premiumize responde por posição, então basta enviar os hashes distintos
// ainda sem confirmação, mantendo a ordem da primeira ocorrência.
static int cacheLotePreparar(CacheLinha *l, int m, int servico, char (*hs)[48]) {
  int qtd = 0;
  for (int j = 0; j < m; j++) {
    int i = qtd;
    if (l[j].ok) { l[j].pos = -1; continue; }
    if (servico == DEBRID_PM) {
      for (i = 0; i < qtd; i++) if (!strcasecmp(hs[i], l[j].hash)) break;
    }
    if (i == qtd) memcpy(hs[qtd++], l[j].hash, sizeof *hs);
    l[j].pos = i;
  }
  return qtd;
}
static void cacheLoteAnotar(CacheLinha *l, int m, int servico, const signed char *res, int feitos) {
  if (feitos <= 0) return;
  for (int j = 0; j < m; j++) {
    int i = l[j].pos;
    if (i < 0) continue;
    if (i >= feitos) l[j].pendente = 1;
    else if (res[i] == 1) l[j].ok = 1;
    else if (res[i] == 0) l[j].naoDe |= (unsigned char)(1 << servico);
  }
}
static void cacheLoteConferir(uint64_t sessao, int max, int soAuto, unsigned ger) {
  int ativos = 0, servs[2], ns = 0, m = 0, sim = 0, nao = 0;
  unsigned t0 = SDL_GetTicks();
  char (*hs)[48];
  CacheLinha *l;
  signed char *res;
  for (int q = 0; q < DEBRID_N; q++) if (debrid_servico_disponivel(q)) ativos |= 1 << q;
  if (ativos & (1 << DEBRID_TB)) servs[ns++] = DEBRID_TB;
  if (ativos & (1 << DEBRID_PM)) servs[ns++] = DEBRID_PM;
  if (!ns || max < 1) return;
  if (max > LOTE_MAX) max = LOTE_MAX;
  hs = malloc(sizeof *hs * (size_t)max);
  l = calloc((size_t)max, sizeof *l);
  res = malloc((size_t)max);
  if (!hs || !l || !res) goto fim;
  pthread_mutex_lock(&verTrava);
  if (ger != listaGeracao || !nv_perfil_fonte_atual(sessao)) { pthread_mutex_unlock(&verTrava); goto fim; }
  for (int k = 0; k < n && m < max; k++) {
    int i = ORD(k);
    Stream *s = &lista[i];
    // Links (AIO proxying the debrid) and hashes the addon already calls
    // cached are never asked: no call, no wait, for a setup that works.
    if (s->cacheConsultado || !cacheMutavel(s)) continue;
    // For the pick, only what auto-play may play: allowed add-ons (owner
    // 27/11; "use others" ones still get the cache-only resolve), the
    // filters, nothing excluded or dead.
    if (soAuto) {
      int g = grupoDe(i);
      if (g < 0 || g >= FR_GRUPO_OUTROS || motivoForaDoAuto(i, NULL) != MOT_FICA) continue;
    }
    s->cacheConsultado = 1;
    snprintf(l[m].hash, sizeof l[m].hash, "%s", s->infoHash);
    l[m++].indice = i;
  }
  pthread_mutex_unlock(&verTrava);
  if (!m) goto fim;
  for (int a = 0; a < ns; a++) {
    int qtd = cacheLotePreparar(l, m, servs[a], hs);
    if (!qtd) break;
    if (ger != stream_lista_geracao() || !nv_perfil_fonte_atual(sessao)) goto fim;
    int f = debrid_cache_lote(servs[a], (const char (*)[48])hs, qtd, res, 2500);
    cacheLoteAnotar(l, m, servs[a], res, f);
  }
  pthread_mutex_lock(&verTrava);
  if (nv_perfil_fonte_atual(sessao) && listaGeracao == ger) {
    for (int j = 0; j < m; j++) {
      int i = l[j].indice;
      Stream *s;
      if (i >= n || strcmp(lista[i].infoHash, l[j].hash)) continue;
      s = &lista[i];
      // Uma resolução individual concluída durante a consulta é mais nova.
      if (!cacheMutavel(s)) continue;
      // Cut by the time budget before its request went out: the next pass asks.
      if (l[j].pendente && !l[j].ok) { s->cacheConsultado = 0; continue; }
      if (l[j].ok) {
        cacheConfirmar(s);
        s->foraCache = 0;
        sim++;
      } else if (l[j].naoDe && (int)l[j].naoDe == ativos) {
        s->emCache = 0; s->cacheNativo = 0; s->cacheNegado = 1;
        s->foraCache = 1; s->foraDebrid = 1;
        nao++;
      }
    }
    atomic_fetch_add(&folhaRevisao, 1);
    scanInvalidar();   // #705: mutacao/configuracao invalida a varredura incremental
    atomic_store(&loteFoco, 1);
  }
  pthread_mutex_unlock(&verTrava);
  printf("[debrid] list cache check (%s%s%s): %d hash(es), %d cached, %d not cached, %d unknown (%u ms)\n",
         ativos & (1 << DEBRID_TB) ? "TorBox" : "", ns > 1 ? "+" : "",
         ativos & (1 << DEBRID_PM) ? "Premiumize" : "", m, sim, nao, m - sim - nao,
         (unsigned)(SDL_GetTicks() - t0));
  fflush(stdout);
fim:
  free(hs); free(l); free(res);
}
typedef struct { DebridContexto d; uint64_t sessao; } LoteFio;
static void *loteFio(void *u) {
  LoteFio *f = u;
  debrid_contexto_entrar(&f->d);
  do {
    atomic_store(&loteDeNovo, 0);
    cacheLoteConferir(f->sessao, LOTE_MAX, 0, stream_lista_geracao());
  } while (atomic_load(&loteDeNovo));
  debrid_contexto_sair();
  free(f);
  atomic_store(&loteRodando, 0);
  // A kick that arrived after the last pass looked at loteDeNovo only raised
  // the flag (loteRodando was still set): run it now instead of losing it.
  if (atomic_exchange(&loteDeNovo, 0)) loteDisparar();
  return NULL;
}
static void loteDisparar(void) {
  pthread_t t;
  LoteFio *f;
  if (atomic_exchange(&loteRodando, 1)) { atomic_store(&loteDeNovo, 1); return; }
  f = malloc(sizeof *f);
  if (!f) { atomic_store(&loteRodando, 0); return; }
  debrid_contexto_capturar(&f->d);
  f->sessao = nv_perfil_sessao_ler();
  if (pthread_create(&t, NULL, loteFio, f) == 0) pthread_detach(t);
  else { free(f); atomic_store(&loteRodando, 0); }
}

// O laço serial da verificacao com a reaplicacao da ordem do worker na cauda:
// cada candidata leva segundos para conferir — tempo de sobra para a resposta
// chegar durante as primeiras. Antes de cada NOVA candidata, o que falta na
// fila entra na melhor ordem ja recebida; o que esta sendo verificado nunca
// desiste no meio e uma reproducao iniciada jamais troca. Sem ordem pronta
// (API lenta, fora do ar, sem consentimento) e exatamente o fonteauto_primeira
// de sempre — nenhum microsegundo a mais de espera.
// PRIORIDADE VIVA NA CORRIDA (links diretos e cacheadas): a decisao definitiva
// da corrida paralela e a varredura, e ela acontece dezenas a centenas de ms
// DEPOIS da resposta do worker chegar nos casos reais medidos (resposta em
// poucos ms; o primeiro pedido grande de dados so sai 72-116 ms depois). Ate
// aqui a ordem pronta so valia ANTES da corrida comecar; agora a varredura
// pergunta a cada rodada e a recomendacao que chega no meio da verificacao ja
// vale na decisao — sem acrescentar espera (a regra da corrida sempre foi
// preferir ordem a velocidade; so muda QUEM informa a ordem), sem ignorar
// compatibilidade (as candidatas da corrida ja passaram pelas regras ao entrar
// na fila) e sem tocar em escolha manual (a corrida nem existe fora do MELHOR).
// A varredura já detém a trava da corrida. A cópia local da fila evita
// inversão com verTrava e a leitura de um mapa de outra geração.
typedef struct {
  const IaFila *ia;
  const int *fila;
  int ord[FONTEPARALELA_MAX], pin, antecipada;
} IaPrioCtx;
static const int *iaPrioridadeCorrida(void *u, int k, int *pinPos) {
  IaPrioCtx *cx = u;
  int rank[FONTEIA_MAX];
  if (pinPos) *pinPos = -1;
  if (!cx || !cx->ia || k < 2 || k > FONTEPARALELA_MAX || k > cx->ia->n ||
      ajustes_fonte_primeira() || iaOrdemExplicita() || !nv_perfil_fonte_atual(cx->ia->sessao) ||
      !fonteia_ordem_pronta(cx->ia->conjunto, cx->ia->mapaN, rank, FONTEIA_MAX)) return NULL;
  // A preferida e a já entregue ao player permanecem na frente até servirem
  // ou falharem. Só a cauda de alternativas equivalentes pode mudar.
  int pin = cx->pin || cx->antecipada >= 0;
  if (pin && !pinPos) return NULL;
  if (pin && pinPos) *pinPos = 0;
  if (iaPermutar(cx->ia, cx->fila, k, pin, rank, 1, cx->ord)) return cx->ord;
  // Exemplo: 4K, 1080p, 1080p. A primeira conserva a preferência local.
  // Somente se ela falhar o resultado pode desempatar as duas alternativas.
  if (!pin && pinPos && k > 2 && iaPermutar(cx->ia, cx->fila, k, 1, rank, 1, cx->ord)) {
    *pinPos = 0;
    return cx->ord;
  }
  return NULL;
}

static int iaSerie(int *fila, int nf, FonteVerificar verificar, FonteFalhou falhou,
                   void *u, int *tocadas, const IaFila *ia) {
  int q, conta = 0;
  for (q = 0; q < nf; q++) {
    if (q > 0) iaAplicar(fila + q, nf - q, 0, ia);
    conta++;
    if (verificar(fila[q], u)) { if (tocadas) *tocadas = conta; return fila[q]; }
    if (falhou) falhou(fila[q], u);
  }
  if (tocadas) *tocadas = conta;
  return -1;
}

// Sob verTrava. PRIMEIRA só tenta uma fonte e ignora pontuação. A
// preferida elegível, ou o primeiro item do melhor grupo dentro do teto
// sem reordenação, não pode perder para um hash confirmado depois.
static int primeiraComLink(const FonteFiltroConfig *filtro, int ordemUso) {
  // Na recuperação a proteção de continuidade pode excluir uma fonte que
  // passaria no filtro normal. Nesse caso a fila completa decide.
  if (!n || (atual >= 0 && automaticaExcluida(atual))) return 0;
  int i = preferidaValida();
  if (!ordemDoAddon() && i >= 0 && i < n) {
    FonteRegraCfg cfg = regraCfg();
    if (fonteregra_no_escopo(&cfg, ehPlugin(&lista[i])))
      return prontaNoDebrid(i, NULL) && !incompatRegra(&lista[i]) && motivoForaDoAuto(i, filtro) == MOT_FICA;
  }
  i = ORD(0);
  return !ordemUso && prontaNoDebrid(i, NULL) && !incompatRegra(&lista[i]) && !acimaDoTetoAuto(&lista[i]) &&
         grupoDe(i) == 0 && motivoForaDoAuto(i, filtro) == MOT_FICA;
}

// Sob verTrava, já fora da trava da corrida. A antecipada já perdeu e
// a fila já escolheu a primeira reserva. Só desempatar com a outra pronta,
// sem mexer na ordem de sondagem nem reabrir o que foi entregue ao player.
static int reservarMesmoCorte(const Conferencia *c, const SondasCorte *s, int normal) {
  int estado, tipo, temporada, episodio;
  unsigned ger;
  if (s->prova[0] != SONDA_AUSENTE || s->prova[1] != SONDA_VIDEO || s->prova[2] != SONDA_VIDEO ||
      normal != s->indice[1] || c->antecipada != s->indice[0] || canalFolha ||
      ajustes_fonte_primeira() || iaOrdemExplicita() || preferidaValida() >= 0 ||
      !iaTipoAlvo(&tipo, &temporada, &episodio) || (atual >= 0 && atual != c->antecipada) ||
      fa_ver(&estado, &ger) != c->antecipada || estado != FA_RUIM || ger != c->geracao ||
      fa_rodada_atual() != c->rodada) return normal;
  int origem = s->indice[0], outra = s->indice[2];
  if (origem < 0 || origem >= n || outra < 0 || outra >= n ||
      motivoForaDoAuto(outra, &c->filtro) != MOT_FICA) return normal;
  const Stream *a = &lista[origem], *b = &lista[outra];
  if (!a->arquivoReal || !a->arquivo[0] || strcmp(a->arquivo, b->arquivo) ||
      !a->tamanhoBytes || a->tamanhoBytes != b->tamanhoBytes || b->tamanhoBytes < lista[normal].tamanhoBytes ||
      strcmp(a->videoHash, b->videoHash) || stream_outro_corte(a, b) ||
      !stream_outro_corte(a, &lista[normal]) || avaliarTroca(origem, outra) != PLAY_TROCA_COMPATIVEL)
    return normal;
  IaQualidade ref = {0};
  int grupo = grupoDe(origem);
  char host[128];
  if (grupo < 0 || !aquecer_origem(a->url, host, sizeof host)) return normal;
  for (int q = 0; q < 3; q++) {
    int i = s->indice[q];
    const Stream *f = &lista[i];
    char o[128];
    IaQualidade x = {0};
    x.episodio = episodioDoArquivo(f);
    x.edicao = stream_edicao(f);
    PlayContinuidade faixa = continuidadeDe(f, continuidade.idioma);
    // corteDe usa Theatrical por padrão. Não presumir uma edição quando
    // faltou o selo, nem confundir IMAX ou remasterização com outro corte.
    if (!x.edicao || !faixa.corte || strcmp(x.edicao, faixa.corte) ||
        !faixa.altura || !faixa.faixa || !f->audioIdiomas[0] ||
        (faixa.idioma[0] && faixa.audio != PLAY_AUDIO_PRESENTE)) return normal;
    if (!f->arquivoReal || !f->arquivo[0] || !f->container[0] || !f->tamanhoBytes ||
        (f->infoHash[0] && f->fileIdx < 0) || strcmp(a->filtro.grupo, f->filtro.grupo) ||
        x.episodio.t != episodioLista.t || episodiosDistintos(x.episodio, episodioLista) ||
        f->conferencia != (q ? FA_OK : FA_RUIM) || acimaDoTetoAuto(f) || grupoDe(i) != grupo)
      return normal;
    if (ehServidor(f) || ehPlugin(f) || f->tsContinuo || f->urlP2P || f->naoVideo ||
        !f->addonIdentidade || f->addonIdentidade != a->addonIdentidade ||
        !f->addonChave[0] || strcmp(f->addonChave, a->addonChave) || strcmp(f->provedor, a->provedor) ||
        f->appResolvido != a->appResolvido || !aquecer_origem(f->url, o, sizeof o) || strcmp(o, host))
      return normal;
    x.codec = codecDaFonte(f);
    if (x.codec < 0) return normal;
    x.marcas = f->badges | badges_detectar(f->rotulo) | badges_detectar(f->descricao) | badges_detectar(f->arquivo);
    x.perfil = f->dolbyVision ? (perfil5(f) ? 5 : perfil8(f) ? 8 : 0) : 0;
    notaDe(f, &x.nota);
    if (!q) ref = x;
    else if (!mesmaQualidadeTecnica(a, f, &ref, &x)) return normal;
  }
  return outra;
}

int stream_primeira_boa_sessao(int tentativas, uint64_t sessao) {
  IaFila ia = {0};
  SondasCorte sondas = {0};
  int empateCorte = 0;
  int fila[VER_MAX], nf, q, tocadas = 0, escolhida, total, pref, livres = 0, kk;
  int motivos[MOT_N] = {0};
  int modo = ajustes_fonte_primeira() ? FONTEAUTO_PRIMEIRA : FONTEAUTO_MELHOR;
  long *pts;
  unsigned char *acima, *excl;
  signed char *grp, *nivel;
  int *rk, ordemUso = ajustes_fonte_ordem_uso();
  Conferencia c = { .antecipada = -1, .sessao = sessao };
  fontefalha_filtro(&c.filtro);
  Uint32 tVerif = 0;
  tentativas = fonteauto_tentativas(modo, tentativas);
  if (!nv_perfil_fonte_atual(sessao)) return -1;
  c.geracao = stream_lista_geracao();
  // A consulta ao worker de IA sai ANTES da conferencia de cache em lote: o
  // tempo dela e a janela natural em que a resposta chega sem custo — o play
  // ja esperava essa rede por causa propria. Uma vez por geracao, em fio
  // proprio, so com consentimento e vazao medida; nada aqui espera a API.
  iaDisparo(modo);
  // Cached torrents first: ask TorBox/Premiumize about the link-less ones.
  // The first 80 auto-play may play, in list order (two calls): that is what
  // the pick reaches; the open sheet asks about the rest.
  pthread_mutex_lock(&verTrava);
  if (modo != FONTEAUTO_PRIMEIRA || !primeiraComLink(&c.filtro, ordemUso)) {
    pthread_mutex_unlock(&verTrava);
    cacheLoteConferir(sessao, 80, 1, c.geracao);
    pthread_mutex_lock(&verTrava);
  }
  if (c.geracao != listaGeracao || !nv_perfil_fonte_atual(sessao)) {
    pthread_mutex_unlock(&verTrava); return -1;
  }
  total = n;
  pref = preferidaValida();
  if (total < 1) { pthread_mutex_unlock(&verTrava); return -1; }
  if (tentativas > total) tentativas = total;
  if (tentativas > VER_MAX) tentativas = VER_MAX;
  pts = malloc(sizeof *pts * (size_t)total);
  acima = calloc((size_t)total, 1);
  excl = calloc((size_t)total, 1);
  grp = calloc((size_t)total, 1);
  rk = calloc((size_t)total, sizeof *rk);
  nivel = calloc((size_t)total, 1);
  regraBloqueou = 0;
  if (!pts || !acima || !excl || !grp || !nivel || !rk) {
    pthread_mutex_unlock(&verTrava);
    free(pts); free(acima); free(excl); free(grp); free(nivel); free(rk);
    return -1;
  }
  // A FILA E MONTADA NA ORDEM DE EXIBICAO (#221) e traduzida de volta para
  // indice: o desempate de fonteauto_fila ("o de menor indice, que e a ordem
  // do addon") so vale se a posicao for a da lista inteira, e nao a de chegada.
  { int *ordem = malloc(sizeof *ordem * (size_t)total), posPref = -1;
    FonteRegraCfg cfgEscopo = regraCfg();
    int retomando = atual >= 0 && automaticaExcluida(atual);
    if (!ordem) {
      pthread_mutex_unlock(&verTrava);
      free(pts); free(acima); free(excl); free(grp); free(nivel); free(rk);
      return -1;
    }
    for (q = 0; q < total; q++) {
      int i = ORD(q);
      ordem[q] = i;
      // A lembrada entra na frente da fila, mas nunca fora do escopo: plugin
      // escolhido a mao num dia nao toca sozinho com "so add-ons" (bloqueador
      // 2.0.3).
      if (!ordemDoAddon() && i == pref && fonteregra_no_escopo(&cfgEscopo, ehPlugin(&lista[i]))) posPref = q;
      pts[q] = pontos(&lista[i]);
      acima[q] = (unsigned char)acimaDoTetoAuto(&lista[i]);
      int mot = motivoForaDoAuto(i, &c.filtro);
      // Uma lista parcial pode voltar à fila inicial após esgotar o lote
      // anterior. A fonte que falhou continua sendo a referência da troca.
      if (mot == MOT_FICA && retomando) {
        int perda = perdaNaRecuperacao(atual, i);
        if (perda < 0 || corteBarrado(atual, i, CORTE_AJUSTE)) mot = MOT_EXCLUIDA; else nivel[q] = (signed char)perda;
      }
      excl[q] = (unsigned char)(mot != MOT_FICA);
      motivos[mot]++;
      grp[q] = (signed char)grupoDe(i);
      rk[q] = fonteregra_ordem_rank(lista[i].provedor);
      if (!excl[q]) livres++;
    }
    // LG: o MP4 da mesma faixa na frente, a mesma regra do automatico.
    if (lgMp4Primeiro()) mp4PrimeiroNaFaixa(ordem, pts, grp, excl, total);
#ifdef NV_PLAYHISTORICO_ATIVO
    historicoDesempatar(lista, ordem, total, posPref, pts, grp, acima, excl, modo, ordemUso);
#endif
    pthread_mutex_unlock(&verTrava);
    if (!retomando) nf = fonteauto_fila_o(modo, total, posPref, pts, acima, excl, grp, rk, ordemUso, tentativas, fila);
    else {
      // Uma fila por nível de perda: a menor só entra depois das iguais.
      unsigned char *fora = malloc((size_t)total);
      nf = 0;
      for (int nv = 0; fora && nv < FONTEFALHA_NIVEIS && nf < tentativas; nv++) {
        for (q = 0; q < total; q++) fora[q] = excl[q] || nivel[q] != nv;
        nf += fonteauto_fila_o(modo, total, posPref, pts, acima, fora, grp, rk, ordemUso, tentativas - nf, fila + nf);
      }
      free(fora);
      // A IA só permuta dentro do grupo. Níveis diferentes não se misturam.
      for (q = 0; q < total; q++) if (grp[q] >= 0) grp[q] = (signed char)(grp[q] + FONTEAUTO_GRUPOS * nivel[q]);
    }
    if (modo == FONTEAUTO_MELHOR && !ordemUso && !iaOrdemExplicita()) {
      // Pontos já incluem a regra de MP4 da LG. A IA só pode permutar
      // posições dentro do mesmo empate de pontos, grupo e teto.
      if (nf >= 3 && pref < 0 && !retomando) {
        int a = fila[0], b = fila[1], d = fila[2];
        empateCorte = !acima[a] && !acima[b] && !acima[d] && grp[a] >= 0 &&
                      grp[a] == grp[b] && grp[a] == grp[d] && pts[a] == pts[b] && pts[a] == pts[d];
      }
      iaCongelar(&ia, fila, nf, ordem, pts, grp, acima, c.geracao, sessao);
    }
    for (q = 0; q < nf; q++) fila[q] = ordem[fila[q]];
    free(ordem); }
  // Uma resposta que chegou durante a consulta de cache já pode desempatar.
  iaAplicar(fila, nf, nf > 0 && pref >= 0 && fila[0] == pref, &ia);
  free(pts); free(acima); free(excl); free(grp); free(nivel); free(rk);
  if (nf < 1) {
    // Nenhuma candidata: dizer por que (so contagens, sem URL) para o log da TV.
    if (livres == 0 && total > 0)
      printf("[fonte] auto-play: 0 de %d candidata(s); fora do automatico: excluida=%d filtro=%d fora-de-cache=%d informativa=%d decoder=%d morta=%d\n",
             total, motivos[MOT_EXCLUIDA], motivos[MOT_FILTRO], motivos[MOT_FORA_CACHE], motivos[MOT_INFORMATIVA],
             motivos[MOT_DECODER], motivos[MOT_MORTA]);
    // Havia fonte, mas as regras de Ajustes nao deixam nenhuma (#202).
    if (livres > 0) {
      pthread_mutex_lock(&verTrava);
      if (nv_perfil_fonte_atual(c.sessao) && listaGeracao == c.geracao) regraBloqueou = 1;
      pthread_mutex_unlock(&verTrava);
      printf("[fonte] auto-play: %d fonte(s), nenhuma passa nas regras (permitidos/regex); abrindo a lista\n", livres);
    }
    return -1;
  }

  // TOCAR ENQUANTO CONFERE: a primeira da fila so e aberta no player desde ja
  // quando ja tem link tocavel e o ajuste esta ligado. A ponte Usenet espera
  // a confirmacao do tipo da resposta antes de entregar o link ao player.
  c.rodada = fa_rodada_atual();
  if (ajustes_fonte_tocar_conferindo()) {
    pthread_mutex_lock(&verTrava);
    if (nv_perfil_fonte_atual(c.sessao) && listaGeracao == c.geracao && fila[0] < n && lista[fila[0]].url[0] &&
        !lista[fila[0]].usenet && !soP2P(&lista[fila[0]]))
      c.antecipada = fila[0];
    pthread_mutex_unlock(&verTrava);
    if (c.antecipada >= 0 && nv_perfil_fonte_travar(c.sessao)) {
      fa_publicar(c.rodada, c.antecipada, c.geracao); nv_perfil_sessao_destravar();
    }
  }
  marco("fonte: verificacao inicio");
  tVerif = SDL_GetTicks();
  // CONFERIR VARIAS AO MESMO TEMPO (ligado de fabrica): so as primeiras da fila
  // (ate 3) que ja estao PRONTAS no debrid (nao `foraCache`, nao torrent) sao
  // conferidas juntas, escolhida a primeira que serve NA ORDEM DA FILA
  // (fonteparalela.h). Conferir uma fonte em cache nao baixa nada, entao nao ha
  // arquivo extra no painel; a primeira fora do cache corta a corrida e dai em
  // diante tudo segue em serie, uma por vez (#130).
  kk = 0;
  if (ajustes_fonte_conferir_varias() && nf >= 2 && modo == FONTEAUTO_MELHOR) {
    pthread_mutex_lock(&verTrava);
    if (nv_perfil_fonte_atual(c.sessao) && listaGeracao == c.geracao)
      kk = fonteparalela_prefixo(fila, nf, 3, prontaNoDebrid, NULL);
    pthread_mutex_unlock(&verTrava);
  }
  if (kk >= 2) {
    int t1 = 0, t2 = 0;
    printf("[fonte] conferencia paralela %d\n", kk);
    fflush(stdout);
    ConfDona *d = malloc(sizeof *d);
    if (d) {
      d->c.sessao = c.sessao; d->c.geracao = c.geracao; d->c.rodada = c.rodada; d->c.antecipada = c.antecipada;
      d->c.filtro = c.filtro;
      d->c.cancelado = NULL; d->c.ctx = NULL;
      atomic_init(&d->c.abortou, (int)c.abortou);
      atomic_init(&d->refs, 2);
      IaPrioCtx pc;
      pc.ia = &ia;
      pc.fila = fila;
      pc.pin = pref >= 0 && fila[0] == pref;
      pc.antecipada = c.antecipada;
      FonteParalelaFoto foto;
      d->c.sondas = NULL;
      if (empateCorte && kk == 3 && c.antecipada == fila[0]) {
        d->sondas = (SondasCorte){.indice = {fila[0], fila[1], fila[2]}};
        d->c.sondas = &d->sondas;
      }
      escolhida = fonteparalela_soltando_prio_foto(fila, nf, kk, verificarOuParar, falhouUma, &d->c, &t1,
                                                   20000, soltarConf, iaPrioridadeCorrida, &pc, &foto);
      // Somente a primeira reprovada e as duas reservas já prontas.
      if (d->c.sondas && foto.falharam == 1u && foto.servem == 6u) sondas = d->sondas;
      tocadas = t1;
      if (escolhida < 0 && !d->c.abortou && nf > kk) {
        iaAplicar(fila + kk, nf - kk, 0, &ia);
        escolhida = iaSerie(fila + kk, nf - kk, verificarOuParar, falhouUma, &d->c, &t2, &ia);
        tocadas += t2;
      }
      if (d->c.abortou) c.abortou = 1;
      soltarConf(d);
    } else
      escolhida = iaSerie(fila, nf, verificarOuParar, falhouUma, &c, &tocadas, &ia);
  } else
  escolhida = iaSerie(fila, nf, verificarOuParar, falhouUma, &c, &tocadas, &ia);
  pthread_mutex_lock(&verTrava);
  if (c.abortou || !nv_perfil_fonte_atual(c.sessao) || listaGeracao != c.geracao ||
      (escolhida >= 0 && (escolhida >= n || excedeDecoder(&lista[escolhida])))) escolhida = -1;
  else if (escolhida >= 0) escolhida = reservarMesmoCorte(&c, &sondas, escolhida);
  pthread_mutex_unlock(&verTrava);
  marco(escolhida >= 0 ? "fonte: verificacao ok" : "fonte: verificacao sem resultado");
  // QUANTO CUSTOU A VERIFICACAO, DEBRID INCLUIDO (#202): o log so tinha a conta
  // das candidatas. Entre a decisao e o primeiro quadro e a maior fatia do
  // inicio (3,8 a 7,4 s de mediana no D1) e nao se separava.
  printf("[fonte] verificacao/debrid em %u ms (%d candidata(s))\n",
         (unsigned)(SDL_GetTicks() - tVerif), tocadas);
  printf("[fonte] verificacao (%s): %d de %d candidata(s) conferida(s)%s\n",
         modo == FONTEAUTO_PRIMEIRA ? "primeira da lista" : "melhor fonte",
         tocadas, nf, c.abortou ? ", lista trocada no meio" : "");
  if (escolhida >= 0) { printf("[fonte] %d ok\n", escolhida); logarEscolha(escolhida, pref, modo == FONTEAUTO_PRIMEIRA); }
#ifdef NV_VIDAA
  // QUAIS REGRAS DA TABELA DA VIDAA PESARAM na fonte escolhida — sem isto a
  // pontuacao e uma caixa preta quando alguem perguntar "por que tocou este
  // MKV e nao aquele MP4 4K". So imprime as que BATERAM (a maioria das
  // fontes nao bate regra nenhuma, e "nenhuma" tambem e informacao).
  if (escolhida >= 0 && escolhida < n) {
    const Stream *s = &lista[escolhida];
    char motivos[256] = "";
    size_t u = 0;
    unsigned k;
    for (k = 0; k < N_REGRAS_VIDAA; k++) {
      if (!REGRAS_VIDAA[k].bate(s)) continue;
      int esc = snprintf(motivos + u, sizeof motivos - u, "%s%s(%+ld)",
                          u ? "; " : "", REGRAS_VIDAA[k].nome, REGRAS_VIDAA[k].pontos);
      if (esc < 0 || (size_t)esc >= sizeof motivos - u) break;
      u += (size_t)esc;
    }
    printf("[fonte] vidaa: regras em %d: %s\n", escolhida, motivos[0] ? motivos : "nenhuma");
  }
#endif
  { FonteRegraCfg c = regraCfg();
    if (escolhida >= 0 && (fonteregra_ativa(&c) || ordemUso)) {
      static const char *const ESC_[3] = { "all", "addons-only", "plugins-only" };
      static const char *const RX[3] = { "off", "require", "prefer" };
      // Grupo = (permitida 0 | os outros FR_GRUPO_OUTROS) + condicoes falhas.
      static const char *const GR[4] = { "allowed+match", "allowed", "other+match", "other" };
      int g = grupoDe(escolhida), gi = g < 0 ? -1 : (g >= FR_GRUPO_OUTROS ? 2 : 0) + (g % FR_GRUPO_OUTROS ? 1 : 0);
      static const char *const OU[3] = { "off", "tie-break", "strict" };
      printf("[fonte] auto-play rules: order=%s(%d) scope=%s addons=%d plugins=%d regex=%s(%s) others=%s -> winner %s\n",
             OU[ordemUso], fonteregra_ordem_n(), ESC_[c.escopo], fonteregra_n(0), fonteregra_n(1), RX[c.regexModo],
             fonteregra_regex_estado() > 0 ? "ok" : fonteregra_regex_estado() < 0 ? "invalid, ignored" : "empty",
             c.usarOutros ? "on" : "off", gi >= 0 ? GR[gi] : "remembered");
    } }
  return escolhida;
}

// BOA O SUFICIENTE PARA NAO ESPERAR O RESTO (#221): dentro do teto, em cache
// no debrid, com link (nao P2P) e na resolucao do teto — 4K quando o teto e
// "Automatica". E a faixa de cima da pontuacao: um addon que ainda nao
// respondeu so passaria na frente dela com MP4/Dolby Vision/Atmos, que sao
// desempates dentro da mesma resolucao.
static int boaParaJa(const Stream *s) {
  int teto = alturaMax();
  if (ehServidor(s)) return 1;   // a copia de casa e a escolha: nao espera ninguem
  if (!cabeNoTeto(s) || s->foraCache || soP2P(s)) return 0;
  return s->altura >= (teto ? teto : 2160);
}

int stream_falha_previa_parcial(FonteFalhaSessao *sessao, unsigned geracao,
                                int *indice, int *servico, int *qualidade) {
  FonteFalhaCandidata *c = NULL;
  FonteFalhaRota rota;
  int nc = 0, total = 0, tem = 0;
  if (indice) *indice = -1;
  if (servico) *servico = FONTEFALHA_DIRETA;
  if (qualidade) *qualidade = 0;
  if (!sessao || fontefalha_tentativas(sessao)) return 0;
  sessaoFiltroTemporario(sessao);
  unsigned revisao = atomic_load(&folhaRevisao);
  if (!falhaCandidatas(geracao, -1, 1, &c, NULL, &nc, &total)) return 0;
  if (fontefalha_proxima(sessao, c, nc, 0, &rota) == FONTEFALHA_PROXIMA) {
    pthread_mutex_lock(&verTrava);
    // Acrescentar fontes não muda a geração. Uma revisão posterior pode
    // alterar a vencedora sem mudar o índice físico da candidata original.
    if (geracao == listaGeracao && total == n && revisao == atomic_load(&folhaRevisao) &&
        rota.indice >= 0 && rota.indice < n) {
      const Stream *s = &lista[rota.indice];
      if (indice) *indice = rota.indice;
      if (servico) *servico = rota.servico;
      if (qualidade) {
        int rank = fontefalha_prioridade_addon(sessao, s->addonChave, s->addonOrdem);
        int opcoes = 0, mutavel = 0;
        for (int i = 0; i < nc; i++) {
          int outro = fontefalha_prioridade_addon(sessao, c[i].addon, c[i].ordemAddon);
          if (outro == rank || c[i].ordemUsuario) opcoes++;
          if ((outro <= rank || c[i].ordemUsuario) && cacheMutavel(&lista[c[i].indice])) mutavel = 1;
        }
        // A faixa MP4 da LG depende até de fontes de outros add-ons.
        // Uma consulta em curso pode reabilitar o add-on anterior no filtro.
        // Se todas são incompatíveis, incompatOculta as mantém visíveis.
        // Uma única resposta compatível posterior desfaz essa exceção.
        *qualidade = !c[rota.candidata].grupo && !mutavel && !incompatRegra(s) &&
            boaParaJa(s) && !acimaDoTetoAuto(s) &&
            (opcoes == 1 || !lgMp4Primeiro() || ajustes_fonte_primeira());
      }
      tem = 1;
    }
    pthread_mutex_unlock(&verTrava);
  }
  for (int i = 0; i < nc; i++) free((void *)c[i].identidade);
  free(c);
  return tem;
}

static int pendenteAntesCb(int addon, void *u) { return addons_pendente_antes_f(addon, pendenteGrupoCb, u); }

int stream_primeira_boa(int tentativas) {
  return stream_primeira_boa_sessao(tentativas, nv_perfil_sessao_ler());
}

// O Next manual pode trocar de provedor, nunca de arquivo. A politica
// recebe uma unica candidata, mesmo se outra release chegar durante a sonda.
static int verificarTorrentNext(int indice, const Conferencia *c, const Stream *s,
                                const FonteFalhaConfig *cfg) {
  FonteFalhaCandidata unica = { .indice = indice, .nativa = 1, .ordemAddon = s->addonOrdem };
  FonteFalhaRota rota;
  char id[sizeof s->infoHash + 32], url[NV_MEDIA_URL_MAX];
  unsigned disponiveis = 0, misses = 0;
  int ok = 0;
  AddonModo modo = addonmodo_get(s->addonIdentidade);
  if (modo == AM_P2P || modo == AM_DIRETO || s->urlP2P) return 0;
  stream_falha_identidade(s, id, sizeof id);
  unica.identidade = id;
  stream_filtro_dados(s, &unica.filtro);
  snprintf(unica.addon, sizeof unica.addon, "%s", s->addonChave);
  for (int servico = 0; servico < DEBRID_N; servico++)
    if (debrid_servico_disponivel(servico)) disponiveis |= 1u << servico;
  FonteFalhaSessao *politica = fontefalha_sessao_nova(cfg, disponiveis, indice);
  if (!politica) return 0;
  sessaoFiltroTemporario(politica);
  conferenciaPublicar(indice, c->geracao, FA_CONFERINDO);
  while (fontefalha_proxima(politica, &unica, 1, 1, &rota) == FONTEFALHA_PROXIMA) {
    int fora = 0;
    if (!nv_perfil_fonte_atual(c->sessao) || falhaCancelada(c->geracao, NULL, NULL) ||
        rota.servico < 0 || !fontefalha_tentar(politica, &unica, rota.servico)) break;
    if (!debrid_resolver_servico_cache(rota.servico, s->infoHash, s->fileIdx, url, sizeof url, &fora)) {
      if (!debrid_servico_disponivel(rota.servico)) fontefalha_provedor_recusado(politica, rota.servico);
      else if (fora) misses |= 1u << rota.servico;
      continue;
    }
    ok = stream_falha_aplicar_sessao(indice, c->geracao, rota.servico, url, c->sessao);
    break;
  }
  fontefalha_sessao_liberar(politica);
  // Cada bit exige uma tentativa com negativa explicita. Erro, recusa ou
  // provedor pulado deixam incompleta a mascara dos disponiveis no inicio.
  if (!ok && disponiveis && misses == disponiveis) marcarForaCacheDebrid(indice, c);
  if (!ok) conferenciaPublicar(indice, c->geracao, nv_perfil_fonte_atual(c->sessao) ? FA_RUIM : FA_NADA);
  return ok;
}

int stream_verificar_indice_sessao(int indice, uint64_t sessao) {
  Conferencia c = { .antecipada = -1, .sessao = sessao };
  FonteRegraCfg cfgEscopo;
  int elegivel, ok;
  Stream torrent;
  FonteFalhaConfig cfg;
  fontefalha_config(&cfg);
  c.filtro = cfg.filtro;
  pthread_mutex_lock(&verTrava);
  cfgEscopo = regraCfg();
  c.geracao = listaGeracao;
  elegivel = nv_perfil_fonte_atual(sessao) && !ordemDoAddon() &&
             indice >= 0 && indice < n &&
             (!temServidor() || ehServidor(&lista[indice])) &&
             fonteregra_no_escopo(&cfgEscopo, ehPlugin(&lista[indice])) &&
             motivoForaDoAuto(indice, &c.filtro) == MOT_FICA &&
             !incompatOculta(&lista[indice]) && !excedeDecoder(&lista[indice]);
  int nativa = elegivel && cfg.provedores && lista[indice].infoHash[0] && !lista[indice].url[0];
  if (nativa) torrent = lista[indice];
  pthread_mutex_unlock(&verTrava);
  if (!elegivel) return -1;
  ok = nativa ? verificarTorrentNext(indice, &c, &torrent, &cfg) : verificarOuParar(indice, &c);
  if (!ok) falhouUma(indice, &c);
  pthread_mutex_lock(&verTrava);
  if (c.abortou || !nv_perfil_fonte_atual(c.sessao) || listaGeracao != c.geracao ||
      indice >= n || incompatOculta(&lista[indice]) || excedeDecoder(&lista[indice]))
    ok = 0;
  if (ok && nativa) lista[indice].appResolvido = 1;
  pthread_mutex_unlock(&verTrava);
  return ok ? indice : -1;
}

int stream_auto_pode_decidir(int preferida, int prefPendente, int prazoPassou, int instantaneo) {
  FonteautoParcial p;
  long *pts; unsigned char *acima, *excl, *boa; int *ad;
  signed char *grp;
  int *rk;
  int q, total, r, posPref = -1;
  FonteRegraCfg rc = regraCfg();
  memset(&p, 0, sizeof p);
  pthread_mutex_lock(&verTrava);
  total = n;
  if (total < 1) { pthread_mutex_unlock(&verTrava); return 0; }
  if (preferida >= 0 && preferida < total && !ehServidor(&lista[preferida]) && temServidor()) preferida = -1;
  int todasIncompativeis = !incompatRevelada && !incompatLiberadas &&
      incompatRegra(&lista[0]) && incompatContar() == total;
  pts = malloc(sizeof *pts * (size_t)total);
  acima = calloc((size_t)total, 1); excl = calloc((size_t)total, 1);
  boa = calloc((size_t)total, 1); ad = malloc(sizeof *ad * (size_t)total);
  grp = calloc((size_t)total, 1);
  rk = calloc((size_t)total, sizeof *rk);
  if (!pts || !acima || !excl || !boa || !ad || !grp || !rk) {
    pthread_mutex_unlock(&verTrava);
    free(pts); free(acima); free(excl); free(boa); free(ad); free(grp); free(rk);
    return 0;
  }
  for (q = 0; q < total; q++) {
    int i = ORD(q);
    // Same scope check as the real pick: an out-of-scope remembered source is
    // never put first there, so it must not end the wait here either.
    if (i == preferida && fonteregra_no_escopo(&rc, ehPlugin(&lista[i]))) posPref = q;
    pts[q] = pontos(&lista[i]);
    acima[q] = (unsigned char)acimaDoTetoAuto(&lista[i]);
    excl[q] = (unsigned char)foraDoAuto(i);
    boa[q] = (unsigned char)boaParaJa(&lista[i]);
    ad[q] = chave ? (int)(chave[i] >> 16) : 0;
    grp[q] = (signed char)grupoDe(i);
    rk[q] = fonteregra_ordem_rank(lista[i].provedor);
  }
  if (lgMp4Primeiro()) mp4PrimeiroNaFaixa(NULL, pts, grp, excl, total);
  pthread_mutex_unlock(&verTrava);
  p.modo = ajustes_fonte_primeira() ? FONTEAUTO_PRIMEIRA : FONTEAUTO_MELHOR;
  p.total = total; p.preferida = ordemDoAddon() ? -1 : posPref;
  p.prefPendente = !ordemDoAddon() && prefPendente;
  p.prazoPassou = prazoPassou;
  p.pontos = pts; p.acimaTeto = acima; p.excluida = excl; p.boa = boa;
  p.addon = ad; p.pendenteAntes = pendenteAntesCb; p.u = &rc;
  p.grupo = grp; p.instantaneo = instantaneo;
  p.pendenteGrupoMin = addons_pendente_grupo_min(pendenteGrupoCb, &rc);
  // SO OS ADD-ONS QUE O AUTOMATICO PODE USAR seguram a decisao (dono, 16/10):
  // um add-on fora de "Fontes do auto-play" ainda respondendo nao faz "Todos os
  // add-ons" esperar — as fontes dele nunca seriam escolhidas. Sem regras de
  // escopo, todo add-on conta, como antes. pendenteGrupoMin ja e o menor grupo
  // entre os pendentes PERMITIDOS (99 = nenhum).
  p.algumPendente = p.pendenteGrupoMin < 99;
  p.rank = rk; p.ordemUso = ajustes_fonte_ordem_uso();
  p.pendenteRankMin = p.ordemUso == FR_ORDEM_ESTRITA ? addons_pendente_grupo_min(pendenteRankCb, &rc) : 99;
  p.esperaTodos = ajustes_fonte_prazo_ms() < 0;
  // A primeira compatível pode vir até de um grupo de menor prioridade.
  // O prazo e as preferências explícitas conservam a política original.
  int lembrada = p.preferida >= 0 && !excl[p.preferida];
  r = todasIncompativeis && p.algumPendente && !p.prazoPassou && !p.instantaneo && !lembrada
      ? 0 : fonteauto_pode_decidir(&p);
  free(pts); free(acima); free(excl); free(boa); free(ad); free(grp); free(rk);
  return r;
}

int stream_n_candidatas(void) {
  int i, k = 0;
  pthread_mutex_lock(&verTrava);
  for (i = 0; i < n; i++) if (!foraDoAuto(i)) k++;
  pthread_mutex_unlock(&verTrava);
  return k;
}

// A PRIMEIRA FONTE DE CANAL QUE ESTA VIVA, conferida em paralelo e por
// PLAYLIST, nao por pipeline.
//
// MEDIDO na LG, canal da FrostView com seis candidatas mortas: o canal ia
// DIRETO para a primeira da lista e o watchdog de app.c dava 12 s a cada uma
// antes de passar para a proxima — 12, 24, 36, 48, 60 s no log, quase dois
// minutos ate tocar. E o prazo nao pode ser curto: 12 s e o que um canal VIVO
// leva para abrir num 4K pesado.
//
// O barato aqui e que uma fonte morta se denuncia em MEIO SEGUNDO: o proxy
// responde 200 com uma playlist de 98 bytes, cabecalho e nenhum segmento (ver
// playlistVazia). Entao, em vez de esperar o pipeline falhar, pergunta-se a
// playlist — as candidatas em paralelo, e a primeira viva vai para o player.
//
// ORDEM DA LISTA, e nao pontuacao: para canal ao vivo o addon ja manda
// FHD/HD/SD ordenado, e essa ordem e o ranking dele. (O caminho de filme, em
// stream_primeira_boa, continua por pontuacao.)
//
// NAO chama rede_url_final: o link de canal nao passa por debrid nem por
// redirecionamento de expiracao, e aquela chamada custa outro pedido com
// timeout de 10 s. Aqui o unico pedido e o da propria playlist, com 5 s.
// 8 fios e nao 4: a conferencia inteira precisa caber numa rodada so, senao a
// segunda leva outro CANAL_PRAZO_S. Sao pedidos de poucos KB.
#define CANAL_FIOS   8
// 3 s. MEDIDO na LG: canal vivo devolve a playlist em 0,5 s; o proxy que
// pendurou nao devolve em 5, 12 nem 30 (curl do proprio aparelho: `http=000`,
// zero byte). Esperar mais so adia o inevitavel — e este prazo entra INTEIRO no
// tempo que a pessoa fica olhando para a tela preta quando o canal esta fora.
#define CANAL_PRAZO_S 3
typedef struct {
  char url[NV_MEDIA_URL_MAX], cabecalhos[512];
  int altura, cabe, preferida, tsContinuo;
} CanalCandidata;
typedef struct CanalConferencia {
  unsigned geracao;
  uint64_t sessao;
  int prox, n, total;
  volatile int cancelar;
  CanalCandidata *candidatas;
  unsigned char *classes;
  pthread_mutex_t trava;
  struct CanalConferencia *proxima;
} CanalConferencia;
static CanalConferencia *canalConferencias;
static int classeEscolhida;
// A FILA INTEIRA, e nao so a primeira. MEDIDO na C9 em 25/09 (HBO Mundi,
// FrostView, 7 fontes): a sonda deu 2 "mortas" (a 4K entre elas) e 5 mudas,
// escolheu a 1 e o watchdog seguia `canalFonteIdx + 1` — 1, 2, 3... e a 0,
// que era a UNICA que abria (11,8 s ate loadCompleted, escolhida a mao na
// folha), nunca entrava. Agora a sonda deixa a ordem de tentativa pronta e o
// watchdog anda por ela; a morta vai para o fim, mas vai.
#define CANAL_ORDEM_MAX 64
static int canalOrdem[CANAL_ORDEM_MAX], canalOrdemN;
static unsigned char canalOrdemClasse[CANAL_ORDEM_MAX];
static unsigned canalOrdemGeracao;
static uint64_t canalOrdemSessao;
static int canalInformativa;
static void cancelarConferenciasSemTrava(void) {
  for (CanalConferencia *c = canalConferencias; c; c = c->proxima)
    __atomic_store_n(&c->cancelar, 1, __ATOMIC_RELEASE);
  canalOrdemN = canalInformativa = classeEscolhida = 0;
  regraBloqueou = 0;
}
static int canalCancelado(const CanalConferencia *c) {
  return __atomic_load_n(&c->cancelar, __ATOMIC_ACQUIRE) || !nv_perfil_fonte_atual(c->sessao);
}

// Acima disto, resposta sem segmento e INCERTA, nao morta (ver fioCanal).
#define CANAL_MORTA_MAX_B 4096

// So o TIPO do corpo, para o log — nunca o conteudo: playlist de canal traz
// usuario e senha do provedor nas urls dos segmentos.
static const char *tipoCorpo(const char *c) {
  if (strstr(c, "#EXTM3U")) return "m3u";
  if (strstr(c, "<MPD") || strstr(c, "<mpd")) return "mpd";
  if (strstr(c, "<html") || strstr(c, "<HTML") || strstr(c, "<!DOCTYPE") ||
      strstr(c, "<!doctype")) return "html";
  if (c[0] == '{' || c[0] == '[') return "json";
  return "outro";
}

static void *fioCanal(void *u) {
  CanalConferencia *c = u;
  for (;;) {
    int meu;
    pthread_mutex_lock(&c->trava);
    if (canalCancelado(c) || c->prox >= c->n) { pthread_mutex_unlock(&c->trava); return NULL; }
    meu = c->prox++;
    pthread_mutex_unlock(&c->trava);
    const CanalCandidata *a = &c->candidatas[meu];
    if (!a->url[0]) { c->classes[meu] = 2; continue; }
    const char *vetor[8];
    char copia[512];
    int nc = 0;
    if (a->cabecalhos[0]) {
      char *l, *ctx = NULL;
      snprintf(copia, sizeof copia, "%s", a->cabecalhos);
      for (l = strtok_r(copia, "\n", &ctx); l && nc < 7; l = strtok_r(NULL, "\n", &ctx)) vetor[nc++] = l;
    }
    vetor[nc] = NULL;
    RedeMedida medida = {0};
    // Continuous TS never ends: abort at the prefix, closing curl's socket.
    RedeControle controle = { .max_bytes = 65536, .cancelado = &c->cancelar };
    if (canalCancelado(c)) return NULL;
    char *corpo = rede_baixar_medido_controle(a->url, CANAL_PRAZO_S, nc ? vetor : NULL, &controle, &medida);
    if (canalCancelado(c) || medida.cancelado) { free(corpo); return NULL; }
    long tamanho = corpo ? medida.bytes : 0;
    c->candidatas[meu].tsContinuo = corpo && medida.status >= 200 && medida.status < 300 &&
      tamanho > 376 && (unsigned char)corpo[0] == 0x47 &&
      (unsigned char)corpo[188] == 0x47 && (unsigned char)corpo[376] == 0x47;
    // Header refusals are uncertain on WGT: AVPlay can send headers XHR cannot.
    if (corpo && medida.status >= 400 && a->cabecalhos[0]) {
      c->classes[meu] = 1;
      printf("[fonte] %d respondeu HTTP %d, mas o addon exige cabecalho: quem decide e o player\n", meu, medida.status);
    } else if (!corpo) {
      c->classes[meu] = 3;
      printf("[fonte] %d muda: playlist nao respondeu em %ds\n", meu, CANAL_PRAZO_S);
    } else if (a->tsContinuo || strstr(corpo, "#EXTINF") || strstr(corpo, "#EXT-X-STREAM-INF")) c->classes[meu] = 1;
    else if (tamanho > CANAL_MORTA_MAX_B) {
      c->classes[meu] = 4;
      printf("[fonte] %d incerta: %ld B sem segmento (%s); quem decide e o player\n", meu, tamanho, tipoCorpo(corpo));
    } else {
      c->classes[meu] = 2;
      printf("[fonte] %d morta: playlist com %ld B e nenhum segmento (%s)\n", meu, tamanho, tipoCorpo(corpo));
    }
    free(corpo);
  }
}

// Altura de uma fonte de canal: a que o parser leu (2160/1080/720) ou a MARCA
// do rotulo/descricao (FHD, HD, SD), que e como as listas de canal dizem.
static int alturaCanal(const Stream *s) {
  int a = s->altura;
  if (!a) a = nv_res_do_texto(s->rotulo);
  if (!a) a = nv_res_do_texto(s->descricao);
  return a;
}

int stream_canal_primeira_viva_sessao(int tentativas, uint64_t sessao) {
  CanalConferencia c = { .sessao = sessao };
  pthread_t fios[CANAL_FIOS];
  int criados = 0, escolhida = -1, q;
  pthread_mutex_init(&c.trava, NULL);
  pthread_mutex_lock(&verTrava);
  c.total = n; c.geracao = listaGeracao;
  if (c.total < 1 || !nv_perfil_fonte_atual(sessao)) {
    pthread_mutex_unlock(&verTrava); pthread_mutex_destroy(&c.trava); return -1;
  }
  if (tentativas < 1 || tentativas > c.total) tentativas = c.total;
  c.n = tentativas;
  c.candidatas = calloc((size_t)c.n, sizeof *c.candidatas);
  c.classes = calloc((size_t)c.n, 1);
  if (!c.candidatas || !c.classes) {
    pthread_mutex_unlock(&verTrava); free(c.candidatas); free(c.classes); pthread_mutex_destroy(&c.trava); return -1;
  }
  int alvo = nv_res_opcao_altura(ajustes_livetv_resolucao());
  for (q = 0; q < c.n; q++) {
    CanalCandidata *a = &c.candidatas[q];
    snprintf(a->url, sizeof a->url, "%s", lista[q].url);
    snprintf(a->cabecalhos, sizeof a->cabecalhos, "%s", lista[q].cabecalhos);
    a->altura = alturaCanal(&lista[q]); a->cabe = cabeNoTeto(&lista[q]);
    a->preferida = nv_res_preferida(a->altura, alvo);
  }
  c.proxima = canalConferencias; canalConferencias = &c;
  pthread_mutex_unlock(&verTrava);
  marco("canal: conferindo playlists");
  for (q = 0; q < CANAL_FIOS && q < c.n; q++)
    if (pthread_create(&fios[criados], NULL, fioCanal, &c) == 0) criados++;
  if (!criados) fioCanal(&c);
  for (q = 0; q < criados; q++) pthread_join(fios[q], NULL);
  int atual = nv_perfil_fonte_travar(sessao);
  pthread_mutex_lock(&verTrava);
  CanalConferencia **link = &canalConferencias;
  while (*link && *link != &c) link = &(*link)->proxima;
  if (*link) *link = c.proxima;
  if (atual && !canalCancelado(&c) && listaGeracao == c.geracao) {
    // Publish only after all probe workers (and their connections) have exited.
    for (q = 0; q < c.n; q++) lista[q].tsContinuo = c.candidatas[q].tsContinuo;
    scanInvalidar();   // #705
    static const unsigned char ordemClasse[] = {1, 4, 3, 2};
    canalOrdemN = 0;
    for (int cl = 0; cl < 4; cl++)
      for (int t = 1; t >= 0; t--)
        for (int pr = 1; pr >= 0; pr--)
          for (q = 0; q < c.n && canalOrdemN < CANAL_ORDEM_MAX; q++)
            if (c.classes[q] == ordemClasse[cl] && c.candidatas[q].cabe == t && c.candidatas[q].preferida == pr) {
              canalOrdemClasse[canalOrdemN] = c.classes[q]; canalOrdem[canalOrdemN++] = q;
            }
    for (q = c.n; q < c.total && canalOrdemN < CANAL_ORDEM_MAX; q++) {
      canalOrdemClasse[canalOrdemN] = 0; canalOrdem[canalOrdemN++] = q;
    }
    canalOrdemGeracao = c.geracao; canalOrdemSessao = c.sessao; canalInformativa = 0;
    for (q = 0; q < c.n; q++) if (c.classes[q] == 1) canalInformativa = 1;
    if (canalOrdemN && canalOrdemClasse[0] != 2) escolhida = canalOrdem[0];
    classeEscolhida = escolhida >= 0 ? c.classes[escolhida] : 0;
  }
  pthread_mutex_unlock(&verTrava);
  if (atual) nv_perfil_sessao_destravar();
  free(c.candidatas); free(c.classes); pthread_mutex_destroy(&c.trava);
  marco(escolhida >= 0 ? "canal: fonte escolhida por playlist" : "canal: nenhuma playlist utilizavel");
  return escolhida;
}
int stream_canal_primeira_viva(int tentativas) {
  return stream_canal_primeira_viva_sessao(tentativas, nv_perfil_sessao_ler());
}
int stream_canal_classe_escolhida(void) {
  int classe;
  pthread_mutex_lock(&verTrava); classe = classeEscolhida; pthread_mutex_unlock(&verTrava);
  return classe;
}
static int ordemValidaSemTrava(void) {
  return canalOrdemN > 0 && canalOrdemGeracao == listaGeracao && nv_perfil_fonte_atual(canalOrdemSessao);
}
int stream_canal_proxima(int atualIdx) {
  int resultado;
  pthread_mutex_lock(&verTrava);
  resultado = atualIdx + 1 < n ? atualIdx + 1 : -1;
  if (ordemValidaSemTrava())
    for (int q = 0; q < canalOrdemN; q++)
      if (canalOrdem[q] == atualIdx) { resultado = q + 1 < canalOrdemN ? canalOrdem[q+1] : -1; break; }
  pthread_mutex_unlock(&verTrava);
  return resultado;
}
int stream_canal_prazo_longo(int idx) {
  int longo = 1;
  pthread_mutex_lock(&verTrava);
  if (ordemValidaSemTrava() && canalInformativa)
    for (int q = 0; q < canalOrdemN; q++)
      if (canalOrdem[q] == idx) { longo = canalOrdemClasse[q] == 1 || canalOrdemClasse[q] == 4; break; }
  pthread_mutex_unlock(&verTrava);
  return longo;
}

// LINHA INFORMATIVA DO ADDON, nao filme. Log da 2.0.0 (Samsung): a lista
// trouxe so "✨ | support the project!" e "Note: Start...", o automatico
// escolheu a primeira (points=0) quatro vezes e o player tentou abrir um link
// de doacao. Fica na folha (a pessoa pode querer abrir), sai do automatico.
// So sem altura e sem tamanho: um filme de verdade com "support" no nome tem
// pelo menos um dos dois.

static unsigned lgMp4LogGer; static int lgMp4LogIdx = -1;
static int automaticoCom(int regras) {
  if (!stream_n()) return -1;
  int melhor = -1, gMelhor = 0, m = 0;
  long maior = 0;
  int lg = regras && lgMp4Primeiro();
  int *idx = lg ? malloc(sizeof *idx * (size_t)n) : NULL;
  long *pts = lg ? malloc(sizeof *pts * (size_t)n) : NULL;
  signed char *grp = lg ? malloc((size_t)n) : NULL;
  if (lg && (!idx || !pts || !grp)) lg = 0;
  // NA ORDEM DE EXIBICAO (#221), que e a da lista inteira: com a lista
  // enchendo por addon o indice e a ordem de CHEGADA, nao a dos addons.
  for (int k = 0; k < n; k++) {
    int i = ORD(k), g = regras ? grupoDe(i) : 0;
    if ((regras ? foraDoAuto(i) : automaticaExcluida(i) || ehInformativa(&lista[i])) || g < 0) continue;
    long p = pontos(&lista[i]);
    if (lg) { idx[m] = i; pts[m] = p; grp[m] = (signed char)g; m++; }
    // O GRUPO das regras (#202) vem antes da pontuacao: permitida primeiro.
    // `>` e nao `>=`: em empate fica o PRIMEIRO da lista, que e a ordem em que
    // o addon devolveu — e ele costuma saber algo que a pontuacao nao ve.
    if (melhor < 0 || g < gMelhor || (g == gMelhor && p > maior)) { maior = p; melhor = i; gMelhor = g; }
  }
  // LG: o MP4 da mesma faixa na frente (mp4PrimeiroNaFaixa). Mesma escolha,
  // agora sobre os pontos ajustados.
  if (lg && m > 1 && mp4PrimeiroNaFaixa(idx, pts, grp, NULL, m)) {
    int antes = melhor;
    melhor = -1;
    for (int q = 0; q < m; q++)
      if (melhor < 0 || grp[q] < gMelhor || (grp[q] == gMelhor && pts[q] > maior)) {
        maior = pts[q]; melhor = idx[q]; gMelhor = grp[q];
      }
    if (melhor != antes && (lgMp4LogGer != listaGeracao || lgMp4LogIdx != melhor)) {
      lgMp4LogGer = listaGeracao; lgMp4LogIdx = melhor;
      printf("[fonte] LG: mp4 primeiro na faixa %s (autoplay+hdr+dv): \"%s\" no lugar de \"%s\"\n",
             nomeFaixa(&lista[melhor]), lista[melhor].rotulo, lista[antes].rotulo);
      fflush(stdout);
    }
  }
  free(idx); free(pts); free(grp);
  return melhor;
}
// As regras de auto-play (#202) sao de filme e serie, como no oficial: canal
// ao vivo escolhe sem elas (stream_automatico_canal).
// A PROXIMA CANDIDATA DO AUTOMATICO, SE A ATUAL FALHAR, NAO E PIOR? (#202)
// Chamar sob verTrava: tanto lista quanto exib podem ser substituidas pela UI.
// Ao descer: dentro da qualidade máxima antes das que passam dela, depois a
// altura e o HDR. Uma linha sem selo de SDR não vale menos que uma com ele.
static int qualidadeDaRecuperacao(int i) {
  PlayContinuidade c = continuidadeDe(&lista[i], NULL);
  int q = c.altura * 4 + (c.faixa >= PLAY_FAIXA_HDR ? c.faixa : 0);
  return acimaDoTetoAuto(&lista[i]) ? q - 1000000 : q;
}
static int recuperaMelhor(int i, int j) {
  int a = grupoDe(i), b = grupoDe(j);
  return a != b ? a < b : qualidadeDaRecuperacao(i) > qualidadeDaRecuperacao(j);
}
#define LEVE_SO 4   // previa: so as leves, sem o resto da fila
static int proximaVODComFiltro(int atualIdx, const FonteFiltroConfig *filtro, int curta, int corte) {
  if (curta == 1 && (atualIdx < 0 || atualIdx >= n || atualIdx != atual)) return -1;
  // A vencedora inicial pode estar no fim: percorrer TODAS as nao tentadas,
  // na ordem do addon. Falhas anteriores ja estao excluidas nesta lista.
  // Depois de um erro real, a que mantém a qualidade vem primeiro. Sem ela
  // a próxima qualidade abaixo, em vez do cartão de erro e da folha.
  int melhor = -1, menorPerda = FONTEFALHA_NIVEIS;
  // curta 3 = rede fraca: a maior das leves que cabem. Sem nenhuma, como na 2.
  if (curta >= 3) {
    int taxa = 0, grupo = 0;
    for (int k = 0; k < n && atualIdx == atual; k++) {
      int i = ORD(k), t, g;
      if (i == atualIdx || foraDoAutoComFiltro(i, filtro) || (g = grupoDe(i)) < 0 || corteBarrado(atual, i, corte) ||
          !ehLeve(perdaNaRecuperacao(atualIdx, i), i)) continue;
      t = stream_kbps(&lista[i]);
      if (melhor < 0 || g < grupo || (g == grupo && t > taxa)) { melhor = i; taxa = t; grupo = g; }
    }
    if (melhor >= 0 || curta == LEVE_SO) return melhor;
    curta = 2;
  }
  for (int k = 0; k < n; k++) {
    int i = ORD(k);
    if (i == atualIdx || foraDoAutoComFiltro(i, filtro) || grupoDe(i) < 0) continue;
    if (curta == 1) {
      if (trocaCurtaCompativel(atualIdx, i)) return i;
      continue;
    }
    if (atualIdx == atual && corteBarrado(atual, i, corte)) continue;
    int perda = atualIdx == atual ? perdaNaRecuperacao(atualIdx, i) : FONTEFALHA_SEM_PERDA;
    // curta 2 = rede lenta: a que mantem a que toca vem antes das outras.
    if (curta == 2) perda = perdaRedeLenta(perda, i);
    if (perda == FONTEFALHA_SEM_PERDA) return i;
    if (perda < 0 || perda > menorPerda) continue;
    if (perda < menorPerda || recuperaMelhor(i, melhor)) { melhor = i; menorPerda = perda; }
  }
  return melhor;
}
// O prazo curto precisa de uma alternativa compatível já na ordem em que
// seria tentada. Uma alternativa sem dados ainda serve quando há erro real.
int stream_proxima_sem_perda(int origem) {
  FonteFiltroConfig filtro;
  fontefalha_filtro(&filtro);
  pthread_mutex_lock(&verTrava);
  int ok = n <= PREVIA_CURTA_MAX && proximaVODComFiltro(origem, &filtro, 1, CORTE_AJUSTE) >= 0;
  pthread_mutex_unlock(&verTrava);
  return ok;
}
// Rede lenta com o filme andando, ver stream_falha_proxima_mesma.
int stream_proxima_mesma(int origem) {
  pthread_mutex_lock(&verTrava);
  unsigned geracao = listaGeracao;
  if (mesmaNegadaAgora(origem, geracao)) { pthread_mutex_unlock(&verTrava); return 0; }
  int i = origem == atual ? proximaVODComFiltro(origem, NULL, 2, CORTE_AJUSTE) : -1;
  int ok = i >= 0 && mantemAtual(i);
  pthread_mutex_unlock(&verTrava);
  return mesmaResposta(ok, origem, geracao);
}
int stream_tem_leve(const FonteFalhaSessao *sessao, unsigned geracao, int origem, int tetoKbps, int surround) {
  pthread_mutex_lock(&verTrava);
  leveTeto = tetoKbps; leveSurround = surround;
  int vale = geracao == listaGeracao && origem >= 0 && origem == atual;
  int ok = vale && !sessao && proximaVODComFiltro(origem, NULL, LEVE_SO, CORTE_AJUSTE) >= 0;
  pthread_mutex_unlock(&verTrava);
  return vale && sessao ? previaDaFalha(sessao, geracao, PREVIA_LEVE) : ok;
}
int stream_incompativel(int i) {
  pthread_mutex_lock(&verTrava);
  int r = i >= 0 && i < n && (excedeDecoder(&lista[i]) ||
          (lista[i].dolbyVision && telaDv == 0 && perfil5(&lista[i])));
  pthread_mutex_unlock(&verTrava);
  return r;
}
static int proximaVODSemTrava(int atualIdx) { return proximaVODComFiltro(atualIdx, NULL, 0, CORTE_AJUSTE); }
// Um link com token muda de URL a cada consulta: vale a identidade do arquivo,
// a mesma regra de stream_vod_renovar.
static int mesmoArquivoGuardado(const Stream *g, const Stream *s) {
  if (g->url[0] && !strcmp(g->url, s->url)) return 1;
  if (!g->addonChave[0] || strcmp(g->addonChave, s->addonChave)) return 0;
  if (g->tamanhoBytes && s->tamanhoBytes && g->tamanhoBytes != s->tamanhoBytes) return 0;
  if (g->infoHash[0]) return !strcasecmp(g->infoHash, s->infoHash) && g->fileIdx == s->fileIdx;
  if (g->arquivo[0]) return !strcmp(g->arquivo, s->arquivo);
  return g->rotulo[0] && !strcmp(g->rotulo, s->rotulo) &&
         ((g->tamanhoBytes && g->tamanhoBytes == s->tamanhoBytes) ||
          (g->bingeGroup[0] && !strcmp(g->bingeGroup, s->bingeGroup)));
}
// So o rotulo e a descricao, sem mais nada que separe ou confirme.
static int igualSemProva(const Stream *g, const Stream *s) {
  return !g->infoHash[0] && !s->infoHash[0] && !g->arquivo[0] && !s->arquivo[0] &&
         g->addonChave[0] && !strcmp(g->addonChave, s->addonChave) &&
         !(g->tamanhoBytes && s->tamanhoBytes && g->tamanhoBytes != s->tamanhoBytes) &&
         g->rotulo[0] && !strcmp(g->rotulo, s->rotulo) &&
         !strcmp(g->bingeGroup, s->bingeGroup) && !strcmp(g->descricao, s->descricao);
}
int stream_outra_vod(const Stream *tocando, int *gemea) {
  int outra = 0, forca = 0, g = -1, iguais = 0, igual = -1;
  pthread_mutex_lock(&verTrava);
  // A URL exata vence. Sem ela, o rotulo separa o mesmo arquivo em dois servicos.
  for (int k = 0; k < n && forca < 3; k++) {
    int i = ORD(k);
    if (!mesmoArquivoGuardado(tocando, &lista[i])) {
      if (igualSemProva(tocando, &lista[i])) { iguais++; igual = i; }
      continue;
    }
    // Outro rotulo em outro servico e outra rota para o arquivo, nao a que travou.
    int f = tocando->url[0] && !strcmp(tocando->url, lista[i].url) ? 3
          : !strcmp(tocando->rotulo, lista[i].rotulo) ? 2
          : debridDaFonte(tocando) == debridDaFonte(&lista[i]) ? 1 : 0;
    if (f > forca) { forca = f; g = i; }
  }
  // Unica com esse rotulo: e ela. Duas sao espelhos, e uma ainda nao foi tentada.
  if (g < 0 && iguais == 1) g = igual;
  // Copia que nao se distingue da que travou pode ser ela mesma: so sai do
  // automatico, na segunda volta, se houver para onde ir.
  for (int volta = 0; volta < 1 + outra; volta++)
    for (int i = 0; i < n; i++) {
      if (i == g) continue;
      int copia = g >= 0 && forca < 3 && mesmoArquivoGuardado(tocando, &lista[i]) &&
                  !strcmp(lista[g].rotulo, lista[i].rotulo);
      if (volta) { if (copia) stream_automatico_excluir(i); }
      // Os mesmos vetos da troca, para nao tirar o filme do ar sem destino.
      else if (!copia && !foraDoAuto(i) && grupoDe(i) >= 0 && perdaNaRecuperacao(g, i) >= 0) outra = 1;
    }
  pthread_mutex_unlock(&verTrava);
  *gemea = g;
  return outra;
}
int stream_proxima_vod(int atualIdx) {
  int i;
  pthread_mutex_lock(&verTrava);
  i = proximaVODSemTrava(atualIdx);
  pthread_mutex_unlock(&verTrava);
  return i;
}
// So resta outro corte para a fonte que falhou? Repete a fila real, primeiro so
// com o mesmo corte e depois sem o veto. Nada e reservado nem conferido.
static int restaNaFilaComum(unsigned geracao, int atualIdx) {
  pthread_mutex_lock(&verTrava);
  int resta = geracao == listaGeracao && proximaVODComFiltro(atualIdx, NULL, 0, CORTE_MESMO) < 0 &&
              proximaVODComFiltro(atualIdx, NULL, 0, CORTE_SOLTO) >= 0;
  pthread_mutex_unlock(&verTrava);
  return resta;
}
int stream_resta_outro_corte(const FonteFalhaSessao *sessao, unsigned geracao, int atualIdx) {
  if (atualIdx < 0 || atualIdx != atual || (addons_busca_parcial && addons_busca_parcial())) return 0;
  if (sessao) return !previaDaFalha(sessao, geracao, PREVIA_MESMO_CORTE) && previaDaFalha(sessao, geracao, PREVIA_SAIDA);
  return restaNaFilaComum(geracao, atualIdx);
}
int stream_outro_corte_por_ora(unsigned geracao, int atualIdx) {
  return atualIdx >= 0 && atualIdx == atual && addons_busca_parcial && addons_busca_parcial() &&
         restaNaFilaComum(geracao, atualIdx);
}
int stream_troca_de_corte(int origem, int destino) {
  pthread_mutex_lock(&verTrava);
  int r = destino >= 0 && destino < n && corteBarrado(origem, destino, CORTE_MESMO);
  pthread_mutex_unlock(&verTrava);
  return r;
}
int stream_verificar_proxima_vod_sessao(int atualIdx, int tentativas, int *conferidas,
                                       uint64_t sessao, unsigned geracao) {
  return stream_verificar_proxima_vod_pedido(atualIdx, tentativas, conferidas, sessao,
                                             geracao, 0, NULL, NULL);
}
int stream_verificar_proxima_vod_pedido(int atualIdx, int tentativas, int *conferidas,
                                        uint64_t sessao, unsigned geracao, int curta,
                                        int (*cancelado)(void *), void *ctx) {
  Conferencia c = { .antecipada = -1, .sessao = sessao, .geracao = geracao,
                    .cancelado = cancelado, .ctx = ctx };
  fontefalha_filtro(&c.filtro);
  if (conferidas) *conferidas = 0;
  int i = atualIdx;
  // Sem reordenar pela pontuacao nem resolver a mesma URL falhada outra vez.
  // Limita tambem a conferencia: todas mortas nao podem custar dezenas de GETs.
  while (tentativas-- > 0) {
    if (pedidoVODCancelado(&c)) break;
    pthread_mutex_lock(&verTrava);
    if (!nv_perfil_fonte_atual(c.sessao) || listaGeracao != c.geracao) c.abortou = 1;
    i = c.abortou ? -1 : proximaVODComFiltro(atualIdx, &c.filtro, curta, CORTE_AJUSTE);
    pthread_mutex_unlock(&verTrava);
    if (i < 0 || pedidoVODCancelado(&c)) break;
    if (conferidas) (*conferidas)++;
    if (verificarOuParar(i, &c)) {
      if (c.abortou || (curta == 1 && !stream_troca_sem_perda(geracao, atualIdx, i)) ||
          pedidoVODCancelado(&c)) return -1;
      return i;
    }
    if (c.abortou || pedidoVODCancelado(&c)) break;
    pthread_mutex_lock(&verTrava);
    if (!nv_perfil_fonte_atual(c.sessao) || listaGeracao != c.geracao) c.abortou = 1;
    // Sonda ruim nao prova erro de abertura, nem pode excluir na lista nova.
    if (!c.abortou) stream_automatico_excluir(i);
    pthread_mutex_unlock(&verTrava);
    if (c.abortou) break;
  }
  return -1;
}

int stream_verificar_proxima_vod(int atualIdx, int tentativas, int *conferidas) {
  return stream_verificar_proxima_vod_sessao(atualIdx, tentativas, conferidas,
                                            nv_perfil_sessao_ler(), stream_lista_geracao());
}

static int referenciaGrupo(StreamGrupoReferencia *ref) {
  // Exclusões e respostas da consulta de cache também mudam a vencedora
  // sem instalar outra lista. Guardar a revisão anterior à varredura.
  unsigned revisao = stream_lista_revisao();
  if (ref && ref->calculada && ref->geracao == listaGeracao && ref->revisao == revisao)
    return ref->indice;
  int a = automaticoCom(1);
  if (ref) *ref = (StreamGrupoReferencia){1, a, listaGeracao, revisao};
  return a;
}

// A FONTE QUE O AUTOMATICO JA TOCOU pode ser seguida aqui? (fontepref.c, a
// memoria do automatico). A resolucao ja nao conta (dono, 16/10: o que provou
// que toca manda, e uma "4K" de IA nao a tira). Recusa o que o automatico nao
// pode tocar (excluida, aviso do addon, barrada pelas regras do dono), a regra
// do MP4 da LG na mesma resolucao e, na MESMA resolucao, uma release com
// evidencia claramente menor (a regra do Code Geass, abaixo).
int stream_grupo_sem_perda(int i, int forte, StreamGrupoReferencia *ref) {
  int a, gi;
  if (i < 0 || i >= n || automaticaExcluida(i) || ehInformativa(&lista[i])) return 0;
  // O grupo pode reunir a temporada toda. Descarte outro episódio antes
  // do desempate, como na lista de Próximo já preparada.
  if (contradizAlvo(&lista[i], episodioLista)) return 0;
  gi = grupoDe(i);
  if (gi < 0) return 0;
  // Uma URL que falhou na lista anterior não pode esconder outra do
  // mesmo grupo. Como em falhaCandidatas, a marca de um hash não diz
  // qual serviço falhou e não impede tentar outro debrid.
  if (!lista[i].infoHash[0] && fontesmortas_idade(&lista[i]) >= 0) return 0;
  // No grupo exato, só a preferência da LG por MP4 pode vetar o par
  // daqui em diante. Evite repontuar a lista inteira para cada candidato.
  if (forte && (!lgMp4Primeiro() || stream_e_mp4(&lista[i]))) return 1;
  a = referenciaGrupo(ref);
  if (a < 0 || a == i) return 1;
  if (lgMp4Primeiro() && lista[i].altura == lista[a].altura &&
      stream_e_mp4(&lista[a]) && !stream_e_mp4(&lista[i])) return 0;
  // O mesmo bingeGroup vem primeiro (dono, 16/10): a regra de evidencia nao o
  // tira; a do MP4 da LG (compatibilidade) sim.
  if (forte) return 1;
  // A MEMORIA DO AUTOMATICO NAO PRENDE UMA RELEASE PIOR (Code Geass, 14/10): o
  // WEB-DL de 2 Mbps escolhido num episodio voltava pelo bingeGroup no
  // seguinte, mesmo com um REMUX na lista, porque so resolucao e DV contavam
  // aqui. Na "Melhor fonte" com evidencia (Equilibrio/Qualidade maxima), a
  // lembrada perde quando a do automatico tem evidencia claramente maior na
  // mesma resolucao. A escolha MANUAL (fontepref manual) nao passa por aqui.
  if (!ajustes_fonte_primeira() && ajustes_fonte_prioridade() != 2 && lista[i].altura == lista[a].altura &&
      notaComparavel(&lista[i]) + STREAM_MEMORIA_MARGEM < notaComparavel(&lista[a])) {
    printf("[fonte] auto memory: \"%s\" skipped, \"%s\" has stronger release evidence\n",
           lista[i].rotulo, lista[a].rotulo);
    return 0;
  }
  return 1;
}
static int automaticoPrimeira(void);
int stream_automatico(void) { return ajustes_fonte_primeira() ? automaticoPrimeira() : automaticoCom(1); }
int stream_automatico_canal(void) { return automaticoCom(0); }

// "PRIMEIRA DA LISTA" NA FOLHA: o selo "Melhor para esta TV" e a primeira linha
// diziam a vencedora da PONTUACAO mesmo com a fonte automatica em "Primeira da
// lista", enquanto stream_primeira_boa tocava a primeira na ordem do addon. A
// mesma fila de stream_primeira_boa (fonteauto_fila_o, modo PRIMEIRA, grupos,
// teto e ordem dos add-ons), sem a lembrada — automaticaDaFolha ja a poe na
// frente. Chamar com a lista estavel (fio da tela).
static int automaticoPrimeira(void) {
  int fila[1], nf, q, r = -1, total = n;
  long *pts; unsigned char *acima, *excl; signed char *grp; int *rk, *ordem;
  if (total < 1) return -1;
  pts = calloc((size_t)total, sizeof *pts); acima = calloc((size_t)total, 1);
  excl = calloc((size_t)total, 1); grp = calloc((size_t)total, 1);
  rk = calloc((size_t)total, sizeof *rk); ordem = calloc((size_t)total, sizeof *ordem);
  if (pts && acima && excl && grp && rk && ordem) {
    for (q = 0; q < total; q++) {
      int i = ORD(q);
      ordem[q] = i;
      acima[q] = (unsigned char)acimaDoTetoAuto(&lista[i]);
      excl[q] = (unsigned char)foraDoAuto(i);
      grp[q] = (signed char)grupoDe(i);
      rk[q] = fonteregra_ordem_rank(lista[i].provedor);
    }
    nf = fonteauto_fila_o(FONTEAUTO_PRIMEIRA, total, -1, pts, acima, excl, grp, rk,
                          ajustes_fonte_ordem_uso(), 1, fila);
    if (nf > 0) r = ordem[fila[0]];
  }
  free(pts); free(acima); free(excl); free(grp); free(rk); free(ordem);
  return r;
}
// A que a folha marca como automatica: a do modo em vigor.
static int automaticoDaFolhaModoCalcular(void) {
  return !canalFolha && ajustes_fonte_primeira() ? automaticoPrimeira() : automaticoCom(!canalFolha);
}



static int grupo, filtro, soMp4, soCache, soDub;
static int filtroServidor = -1;
static int serverSectionN;
static int serversTab = -2;
static int serverGroupIndex[32], serverGroupN[32], nServerGroups;
static float serverGroupY[32];

// BOTOES DO CABECALHO. "Sem HDR" so existe onde ha o que renegociar (webOS);
// ver o bloco "TELA PRETA COM AUDIO TOCANDO" em video.h. Oferecer um botao que
// nao faz nada seria pior que nao oferecer: a pessoa aperta, nada muda, e passa
// a duvidar dos outros. "Só MP4" (#91) filtra a lista — permanece na folha.
// Ordem visivel, da esquerda: [Sem HDR] e MP4 como pilulas com rotulo,
// Recarregar e Fechar como discos de icone (Lucide rotate-cw e x).
//
// "EM CACHE" E "DUBLADO" (dono, 02/10, escolheu entre tres): filtros como o
// MP4, e nao grupos — resolucao x HDR/SDR ja da ate 8 grupos, e mais um eixo
// picotaria a lista em grupos de 1 ou 2 fontes. Em cache = o debrid ja tem o
static int temAio(void) {
  for (int i=0; i<addons_n(); i++) if(aioui_detectar(i)) return 1;
  return 0;
}
// arquivo (Stream.foraCache e 0), toca agora; Audio = idioma escolhido, ou o
// idioma da interface (que em Automatico acompanha conta/aparelho).
enum { BT_RECARREGAR, BT_SEM_HDR, BT_SO_MP4, BT_CACHE, BT_DUB, BT_FECHAR,
       BT_RECARREGAR_FONTE, BT_AIO, BT_AIO_GERENCIAR, BT_N };
// Mixed source lists keep VOD chips; live rows always pass through them.
static int filtrosVisiveisCalcular(void) {
  if (!filtrosVod()) return 0;
  if (!n) return 1;
  for (int i = 0; i < n; i++) if (!lista[i].filtro.naoVod) return 1;
  return 0;
}
static int folhaAuto, folhaVisiveis, folhaContagens[13], folhaOcultos, folhaBloqueada;
static int filtrosVisiveis(void) { folhaDados(); return folhaVisiveis; }
static int automaticoDaFolhaModo(void) { folhaDados(); return folhaAuto; }
static int temHdrBotao(void) {
  return video_pode_forcar_sdr() || (filtrosVisiveis() && modoFolhaPolida() && !modoVodGuia());
}
static int botaoDe(int i) {
  if (canaisFolha) return i==0?BT_RECARREGAR:BT_FECHAR;
  if (!temHdrBotao()) i++;
  if (i == 0) return BT_SEM_HDR;
  // Live TV sources do not carry the same stable container, debrid-cache and
  // audio metadata as movie/episode sources. Keep only actions that work for
  // channels instead of offering filters that can hide valid streams.
  if (!filtrosVisiveis()) return i == 1 ? BT_RECARREGAR : BT_FECHAR;
  if (i == 1) return BT_SO_MP4;
  if (i == 2) return BT_CACHE;
  if (i == 3) return BT_DUB;
  // No F11, as acoes de atualizacao ficam juntas na ponta direita.
  if (modoFontesF11() && temAio()) {
    if (i == 4) return BT_AIO;
    if (i == 5) return BT_AIO_GERENCIAR;
    i -= 2;
  }
  if (i == 4) return BT_RECARREGAR;
  i -= 5;
  if (recarregarFonteContexto) { if (i == 0) return BT_RECARREGAR_FONTE; i--; }
  if (!modoFontesF11() && temAio()) {
    if (i == 0) return BT_AIO;
    if (i == 1) return BT_AIO_GERENCIAR;
  }
  return BT_FECHAR;
}
static int nBotoes(void) {
  if (canaisFolha) return 2;
  int hdr = temHdrBotao();
  int nbt = !filtrosVisiveis() ? (hdr ? 3 : 2)
                               : (hdr ? 6 : 5) + (recarregarFonteContexto != 0) + temAio() * 2;
  if (modoFolhaPolida() && nbt > 1) nbt--;
  return nbt;
}
static const char *idiomaFiltroAudio(void) {
  return ling_audio_fonte(idioma_iso(ajustes_idioma()));
}
static const char *rotuloBotao(int b) {
  if (b == BT_SEM_HDR) return "Sem HDR";
  if (b == BT_SO_MP4)  return "Só MP4";
  if (b == BT_CACHE)   return "Em cache";
  if (b == BT_AIO)     return "Inspecionar título";
  if (b == BT_AIO_GERENCIAR) return "Abrir painel";
  if (b == BT_RECARREGAR) return "Atualizar fontes";
  if (b == BT_RECARREGAR_FONTE) return "Recarregar vídeo";
  if (b == BT_FECHAR)  return "Fechar";
  if (b == BT_DUB) {
    static char rotulo[96];
    const char *pref = idiomaFiltroAudio();
    snprintf(rotulo, sizeof rotulo, i18n("Áudio: %s"), pref[0] ? ling_selo(pref) : i18n("Todos"));
    return rotulo;
  }
  return NULL;
}
static const char *rotuloBotaoCurto(int b) {
  if (b == BT_SEM_HDR) return i18n("Sem HDR");
  if (b == BT_SO_MP4)  return i18n("Só MP4");
  if (b == BT_CACHE)   return i18n("Em cache");
  if (b == BT_AIO)     return i18n("Inspecionar");
  if (b == BT_AIO_GERENCIAR) return i18n("Painel");
  if (b == BT_RECARREGAR) return i18n("Atualizar");
  if (b == BT_RECARREGAR_FONTE) return i18n("Recarregar");
  if (b == BT_FECHAR)  return i18n("Fechar");
  if (b == BT_DUB)     return rotuloBotao(BT_DUB);
  return NULL;
}
static int botaoLigado(int b) {
  return (b == BT_SO_MP4 && soMp4) || (b == BT_CACHE && soCache) || (b == BT_DUB && soDub);
}
static const char *iconeBotao(int b) {
  return b == BT_AIO_GERENCIAR ? "aj_settings-2" : b == BT_AIO ? "aj_layers" : b == BT_RECARREGAR ? "aj_rotate-cw" : b == BT_RECARREGAR_FONTE
      ? "pl_rotate-ccw" : b == BT_FECHAR ? "aj_x" : NULL;
}
static char provedores[13][96];
static char provChaves[13][FONTEFALHA_CHAVE];
static unsigned char provEstado[13];
static int doProvedor(const Stream *s, int p) {
  if (p == serversTab) return ehServidor(s);
  if (s->addonChave[0] || provChaves[p][0])
    return !strcmp(s->addonChave, provChaves[p]);
  return !strcmp(s->provedor, provedores[p]);
}
static int nProvedores;
static int filtrado(int linha);
static int aioAddonDoIndice(int i) {
  if (i < 0 || i >= n) return -1;
  for (int a = 0; a < addons_n(); a++) {
    char ch[FONTEFALHA_CHAVE];
    if (!aioui_detectar(a)) continue;
    fontefalha_addon_chave(addons_base(a), ch, sizeof ch);
    if ((lista[i].addonChave[0] && !strcmp(lista[i].addonChave, ch)) ||
        (!lista[i].addonChave[0] && !strcmp(lista[i].provedor, addons_nome(a))))
      return a;
  }
  return -1;
}
static int aioInstanciaAlvo(void) {
  if (filtro > 0 && filtro < nProvedores) {
    for (int a = 0; a < addons_n(); a++) {
      char ch[FONTEFALHA_CHAVE];
      if (!aioui_detectar(a)) continue;
      fontefalha_addon_chave(addons_base(a), ch, sizeof ch);
      if ((provChaves[filtro][0] && !strcmp(provChaves[filtro], ch)) ||
          !strcmp(provedores[filtro], addons_nome(a)))
        return a;
    }
  }
  if (grupo == 1) {
    int a = aioAddonDoIndice(filtrado(foco));
    if (a >= 0) return a;
  }
  if (aioui_instancia_ativa) {
    int a = aioui_instancia_ativa();
    if (a >= 0 && a < addons_n() && aioui_detectar(a)) return a;
  }
  for (int a = 0; a < addons_n(); a++) if (aioui_detectar(a)) return a;
  return -1;
}
// Display personal servers before Where to watch / All, without changing
// the stable provider indices used by counts, snapshots and pointer targets.
static int tabAt(int position) {
  if (serversTab < 0 || position > 1) return position;
  return position == -1 ? serversTab : position == 0 ? -1 : 0;
}
static int tabPosition(int provider) {
  if (serversTab < 0 || provider > 1) return provider;
  return provider == serversTab ? -1 : provider == -1 ? 0 : 1;
}

static int folhaFiltrosCfgOcultos, folhaFarolOcultos, folhaQuarentenaAddons;
static void detalheAbrirTransparencia(void);
static int farolFiltroOcultaStream(const Stream *s) {
  FonteFiltroConfig temp;
  if (canalFolha || filtroRevelado || !s || s->filtro.naoVod) return 0;
  if (!farolacao_fonte_filtro_temporario || !farolacao_fonte_filtro_temporario(&temp)) return 0;
  FonteFiltroDados dados;
  stream_filtro_dados(s, &dados);
  return !fontefiltro_permite(&temp, &dados);
}
static int filtroCfgOcultaStream(const Stream *s) {
  FonteFiltroConfig cfg;
  if (canalFolha || filtroRevelado || !s || s->filtro.naoVod || !fontefalha_filtro_ativo()) return 0;
  fontefalha_filtro(&cfg);
  FonteFiltroDados dados;
  stream_filtro_dados(s, &dados);
  return !fontefiltro_permite(&cfg, &dados);
}
static int quarentenaContar(void) {
  int c = 0;
  if (canalFolha) return 0;
  for (int a = 0; a < addons_n(); a++)
    if (addons_ativo(a) && addons_fornece(a, ADD_STREAM) && addons_isolado_s(a) > 0) c++;
  return c;
}
static int temAudioPreferido(const Stream *s);
// Os chips (MP4, cache, dublado) valem para a lista E para a contagem de cada
// aba; servidores pessoais locais nao dependem de cache de debrid.
static int chipsOk(int i) {
  if (lista[i].filtro.naoVod) return 1;
  if (soMp4 && !lista[i].mp4) return 0;
  if (soCache && !ehServidor(&lista[i]) && !cacheConfirmado(&lista[i])) return 0;
  if (soDub && !temAudioPreferido(&lista[i])) return 0;
  return 1;
}
static int passaChips(int i) {
  if (incompatOculta(&lista[i])) return 0;
  if (!canalFolha && !filtroDaListaPermite(&lista[i])) return 0;
  return chipsOk(i);
}
// QUANTAS FONTES OS FILTROS RAPIDOS ESCONDEM na aba em vista, e quais. Sem isso
// a pessoa liga "Só MP4", esquece, e conclui que so um addon respondeu (#205).
// `nomes` recebe os filtros ligados, ex. "Só MP4, Em cache".
static int chipsOcultos(char *nomes, size_t nn) {
  int k = 0;
  if (nomes && nn) nomes[0] = 0;
  if (filtro < 0 || !(soMp4 || soCache || soDub)) return 0;
  folhaDados();
  k = folhaOcultos;
  if (k && nomes)
    for (int b = 0; b < BT_N; b++)
      if (botaoLigado(b)) {
        size_t l = strlen(nomes);
        snprintf(nomes + l, nn - l, "%s%s", l ? ", " : "", b == BT_DUB ? rotuloBotao(b) : i18n(rotuloBotao(b)));
      }
  return k;
}
// A linha de aviso dos filtros (grupo 2) e o OK nela: limpa chips/incompat ou abre transparencia.
static void fonTvOcultasAbrir(void);
static int fonTvOcultasN(void);
static int fonTvP2pSai(void);
static void fonTvP2pAbrir(void);
static void limparChips(void) {
  if (fonTv() && nOrdem > 0) { fonTvOcultasAbrir(); return; }
  int tinhaChip = soMp4 || soCache || soDub;
  int tinhaIncompat = incompatContar() > 0 && !incompatRevelada;
  if (tinhaIncompat || tinhaChip) {
    if (incompatContar()) { incompatRevelada = 1; atomic_fetch_add(&folhaRevisao, 1); }
    scanInvalidar();   // #705: mutacao/configuracao invalida a varredura incremental
    soMp4 = soCache = soDub = 0;
    rolagem = 0; velRol = 0; grupo = 1; foco = 0;
    return;
  }
  detalheAbrirTransparencia();
}
static void anexarParteDica(char *dst, size_t cap, const char *parte) {
  if (!parte || !*parte) return;
  size_t l = strlen(dst);
  snprintf(dst + l, cap - l, "%s%s", l ? " · " : "", parte);
}
static const char *fraseDicaChips(void) {
  static char frase[512];
  char nomes[128], part[192];
  int hidden = incompatContar();
  int k = chipsOcultos(nomes, sizeof nomes);
  folhaDados();
  int fCfg = !canalFolha ? folhaFiltrosCfgOcultos : 0;
  int fFarol = !canalFolha ? folhaFarolOcultos : 0;
  int qAdd = !canalFolha ? folhaQuarentenaAddons : 0;
  int bloqueada = !canalFolha && !fCfg && !fFarol && folhaBloqueada && fontefalha_filtro_ativo();
  frase[0] = 0;
  if (k) {
    snprintf(part, sizeof part, i18n("Fontes ocultas por %s: %d. Pressione para mostrar todas"), nomes, k);
    anexarParteDica(frase, sizeof frase, part);
  }
  if (hidden) {
    if (hidden == n && !incompatRevelada)
      snprintf(part, sizeof part, "%s", i18n("Todas as fontes podem ser incompatíveis com esta TV. Exibindo todas."));
    else
      snprintf(part, sizeof part, i18n(incompatRevelada ? "%d fontes incompatíveis exibidas nesta sessão" : "%d ocultas para esta TV"), hidden);
    anexarParteDica(frase, sizeof frase, part);
  }
  if (fFarol > 0) {
    snprintf(part, sizeof part, i18n(fFarol == 1 ? "Farol ocultou %d fonte" : "Farol ocultou %d fontes"), fFarol);
    anexarParteDica(frase, sizeof frase, part);
  }
  if (fCfg > 0) {
    snprintf(part, sizeof part, i18n(fCfg == 1 ? "Filtros ocultaram %d fonte" : "Filtros ocultaram %d fontes"), fCfg);
    anexarParteDica(frase, sizeof frase, part);
  } else if (bloqueada) {
    anexarParteDica(frase, sizeof frase, i18n("Filtros ativos ocultaram fontes"));
  }
  if (qAdd > 0) {
    snprintf(part, sizeof part, i18n(qAdd == 1 ? "%d add-on em quarentena 24h" : "%d add-ons em quarentena 24h"), qAdd);
    anexarParteDica(frase, sizeof frase, part);
  }
  if (!frase[0]) return NULL;
  if (!k && !(hidden > 0 && !incompatRevelada) && (fFarol > 0 || fCfg > 0 || bloqueada || qAdd > 0))
    anexarParteDica(frase, sizeof frase, i18n("OK para ajustar"));
  return frase;
}
// Lista vazia por culpa dos filtros rapidos: diz isso, em vez de "sem fontes".
static int nFiltrados(void);
static const char *fraseVazioChips(void) {
  static char frase[256];
  char nomes[128];
  if (!chipsOcultos(nomes, sizeof nomes) || nFiltrados()) return NULL;
  snprintf(frase, sizeof frase, i18n("Os filtros ligados (%s) esconderam todas as fontes."), nomes);
  return frase;
}
static int passaFiltroEm(int tab, int i) {
  if (i >= 0 && i < n && vt_copia_rep(i) != i) {
    // A deduplicacao esconde a copia na aba do OUTRO addon, mas nao em
    // "Todas" — la ela some so quando a copia inteira (rep + irmaos) ficou
    // fora dos filtros ativos: senao "Só MP4" escondia a unica copia elegivel
    // (a do addon B, cujo representante A nao passa). Chips primeiro, dedup
    // depois ENTRE OS QUE PASSAM: com chips desligados o grupo vira 1 linha.
    if (tab == 0) {
      int k;
      for (k = 0; k < n; k++) {
        if (k == i) continue;
        if (vt_copia_rep(k) != vt_copia_rep(i)) continue;
        // Alguem do mesmo grupo passa nos filtros SEM ser copia escondida:
        // a dedup decide pela ORDEM de exibicao (ORD), nao pelo indice.
        int antesDe = 0, q;
        for (q = 0; q < n; q++) { int o = ORD(q); if (o == k) { antesDe = 1; break; } if (o == i) break; }
        if (!antesDe) continue;
        if (filtroServidor >= 0) {
          const char *pre[] = {"plex|", "jellyfin|", "emby|"};
          if (strncmp(lista[k].bingeGroup, pre[filtroServidor], strlen(pre[filtroServidor]))) continue;
        }
        if (!passaChips(k)) continue;
        return 0;                               // o irmao visivel cobre o grupo
      }
    } else if (!(tab > 0 && tab < nProvedores && doProvedor(&lista[i], tab))) return 0;
  }
  if (tab < 0) return 0;
  if (filtroServidor >= 0) {
    const char *pre[] = {"plex|", "jellyfin|", "emby|"};
    if (strncmp(lista[i].bingeGroup, pre[filtroServidor], strlen(pre[filtroServidor]))) return 0;
  }
  if (!passaChips(i)) return 0;
  if (tab && !doProvedor(&lista[i], tab)) return 0;
  return 1;
}
static int passaFiltro(int i) { return passaFiltroEm(filtro, i); }

static const char *contagemProvedorAba(int i) {
  if (i <= 0) return NULL;
  if (provEstado[i] == ADDON_ABA_BUSCANDO) return "…";
  if (provEstado[i] == ADDON_ABA_FALHOU || provEstado[i] == ADDON_ABA_INCONCLUSIVA) return "0";
  return NULL;
}

static const char *fraseVazioAba(int i) {
  static char frase[192];
  if (i <= 0) return NULL;
  if (provEstado[i] == ADDON_ABA_BUSCANDO) {
    snprintf(frase, sizeof frase, i18n("Buscando fontes em %s…"), provedores[i]);
    return frase;
  }
  if (provEstado[i] == ADDON_ABA_INCONCLUSIVA) {
    snprintf(frase, sizeof frase, "%s · %s", provedores[i], i18n("Não foi possível verificar"));
    return frase;
  }
  if (provEstado[i] == ADDON_ABA_FALHOU) {
    snprintf(frase, sizeof frase, i18n("%s não respondeu."), provedores[i]);
    return frase;
  }
  return NULL;
}

// Abas na ORDEM DE EXIBICAO (a dos addons), e a aba escolhida segue pelo
// NOME: com a lista enchendo (#221) um addon novo pode entrar antes dela.
typedef struct { char nome[96]; char chave[FONTEFALHA_CHAVE]; int ordem, estado; } ProvAba;

static void abaAssentar(void);
static void atualizarProvedores(void) {
  abaAssentar();   // os indices das abas mudam aqui
  char escolhido[96], chave[FONTEFALHA_CHAVE];
  ProvAba abas[13];
  AddonAba parcial[ADDONS_MAX + 160];
  int nParcial = addons_parcial_abas(parcial, (int)(sizeof parcial / sizeof *parcial));
  int nAbas = 0;
  snprintf(escolhido, sizeof escolhido, "%s", filtro > 0 && filtro < nProvedores ? provedores[filtro] : "");
  snprintf(chave, sizeof chave, "%s", filtro > 0 && filtro < nProvedores ? provChaves[filtro] : "");
  for (int k = 0; k < n; k++) {
    int i = ORD(k), j;
    if (ehServidor(&lista[i]) || stream_ordem_addon(i) == -1) continue;
    for (j = 0; j < nAbas; j++)
      if (lista[i].addonChave[0] ? !strcmp(abas[j].chave, lista[i].addonChave) :
          (!abas[j].chave[0] && !strcmp(abas[j].nome, lista[i].provedor))) break;
    if (j == nAbas && nAbas < 12) {
      snprintf(abas[nAbas].nome, sizeof abas[nAbas].nome, "%s", lista[i].provedor);
      snprintf(abas[nAbas].chave, sizeof abas[nAbas].chave, "%s", lista[i].addonChave);
      abas[nAbas].ordem = stream_ordem_addon(i);
      abas[nAbas].estado = ADDON_ABA_PRONTO;
      nAbas++;
    }
  }
  for (int p = 0; p < nParcial; p++) {
    int j;
    for (j = 0; j < nAbas; j++)
      if (parcial[p].chave[0] ? !strcmp(abas[j].chave, parcial[p].chave) :
          (!abas[j].chave[0] && !strcmp(abas[j].nome, parcial[p].nome))) break;
    if (j < nAbas) {
      if (abas[j].estado == ADDON_ABA_PRONTO) continue;
      abas[j].estado = parcial[p].estado;
      continue;
    }
    if (nAbas >= 12) continue;
    snprintf(abas[nAbas].nome, sizeof abas[nAbas].nome, "%s", parcial[p].nome);
    snprintf(abas[nAbas].chave, sizeof abas[nAbas].chave, "%s", parcial[p].chave);
    abas[nAbas].ordem = parcial[p].ordem;
    abas[nAbas].estado = parcial[p].estado;
    nAbas++;
  }
  for (int i = 0; i < nAbas; i++)
    for (int j = i + 1; j < nAbas; j++)
      if (abas[j].ordem < abas[i].ordem) { ProvAba t = abas[i]; abas[i] = abas[j]; abas[j] = t; }
  nProvedores = 1;
  serversTab = -2;
  snprintf(provedores[0], sizeof provedores[0], "Todos");
  provEstado[0] = ADDON_ABA_PRONTO;
  if (temServidor()) {
    serversTab = nProvedores++;
    snprintf(provedores[serversTab], sizeof provedores[serversTab], "%s", i18n("Seus servidores"));
    snprintf(provChaves[serversTab], sizeof provChaves[serversTab], "nuvio-servers");
    provEstado[serversTab] = ADDON_ABA_PRONTO;
  }
  for (int i = 0; i < nAbas && nProvedores < 13; i++) {
    snprintf(provedores[nProvedores], sizeof provedores[nProvedores], "%s", abas[i].nome);
    snprintf(provChaves[nProvedores], sizeof provChaves[nProvedores], "%s", abas[i].chave);
    provEstado[nProvedores] = (unsigned char)abas[i].estado;
    nProvedores++;
  }
  if (escolhido[0]) {
    int j;
    for (j = 1; j < nProvedores; j++)
      if (chave[0] ? !strcmp(provChaves[j], chave) :
          (!provChaves[j][0] && !strcmp(provedores[j], escolhido))) break;
    filtro = j < nProvedores ? j : 0;
  }
  if (filtro >= nProvedores) filtro = 0;
  abaAlvo = filtro;
}
// A aba pedida vira a aba da lista (stream_folha_evento, stream_folha_atualizar).
static void abaAssentar(void) {
  if (abaAlvo == filtro) return;
  filtro = abaAlvo;
  foco = 0; rolagem = 0; velRol = 0; vodRolAlvo = 0; vodBordaPronta = 0;
}
static int nFiltrados(void) {
  folhaDados();
  return filtro == -1 ? ondever_n(alvoPedido) : folhaContagens[filtro];
}

// A FONTE QUE O AUTOMATICO ESCOLHERIA. E a resposta a "se eu nao escolher
// nada, o que toca?". A ordem e a mesma de stream_primeira_boa: a lembrada vai
// na frente quando existe; senao, a de maior pontuacao. Pedido do dono, 16/09.
// Uma vez por quadro, nunca por linha: stream_automatico percorre a lista.
static int automaticaDaFolha(void) {
  return canalFolha ? stream_automatico_canal() : ordemDoAddon() ? automaticoDaFolhaModo() : stream_play_candidata();
}

// A LISTA AGRUPADA POR RESOLUCAO. A ordem da lista (a pontuacao) vale DENTRO
// de cada grupo; os grupos vao do maior para o menor. `ordem[linha]` e o indice
// em lista[] e e o que o OK escolhe — a navegacao anda nesta ordem, nao na da
// lista, senao a seta desceria por uma linha e o realce apareceria em outra.
//
// Base heights include marks. Source/filter changes rebuild the layout;
// the focused and closing rows add animated offsets to cached positions.
//
// CADA RESOLUCAO SE PARTE EM HDR E SDR (dono, 02/10: "alem de 4K como
// categoria, colocar HDR e SDR"). Grupo = resolucao*2 + (SDR ? 1 : 0), entao a
// ordem fica 4K HDR, 4K SDR, 1080p HDR, 1080p SDR... — numa TV HDR, a fonte
// que liga o modo vem antes da que nao liga, dentro da mesma resolucao. HDR e
// qualquer sinal de imagem estendida: Dolby Vision (inclusive o que so chega
// pelo bit do audio combinado), HDR10+, HDR10, HDR e HLG.
#define FOLHA_RES    4
#define FOLHA_GRUPOS (FOLHA_RES * 2)
static const char *const GRUPO_NOME[FOLHA_RES] = { "4K", "1080p", "720p", "Outras" };
static const char *const GRUPO_SUB[FOLHA_RES]  = { "ULTRA HD", "FULL HD", "HD", "" };
static int ehHdr(const Stream *s) {
  return s->dolbyVision ||
         (s->badges & (badges_bit("v-dv") | badges_bit("v-hdr10plus") | badges_bit("v-hdr10") |
                       badges_bit("v-hdr") | badges_bit("v-hlg") | badges_bit("a-atmos-dv") |
                       badges_bit("a-truehd-dv") | badges_bit("a-dd-dv"))) != 0;
}
// CANAL AO VIVO (dono, 03/10): a folha de Fontes de um canal nao trazia
// resolucao nenhuma — o parser de filme le "1080p" de nome de arquivo, e as
// listas M3U/Xtream dizem "UHD", "FHD", "HD", "SD", "H.265", "50fps" no nome do
// canal. So para canal (stream_folha_canal): a altura vem do texto (rotulo,
// descricao) e os selos de resolucao/codec entram no mesmo caminho do filme,
// entao o grupo e os selos saem iguais. Idempotente. Filme nao passa aqui.
void stream_folha_canal(int sim) { canalFolha = sim != 0; }
void stream_canal_enriquecer(Stream *s) {
  static const char *const HEVC[] = { "hevc", "h265", "h.265", "x265", NULL };
  int a, k;
  if (!s) return;
  a = alturaCanal(s);
  if (!s->altura) s->altura = a;
  if (a >= 1800)      s->badges |= badges_bit("r-4k");
  else if (a >= 1000) s->badges |= badges_bit("r-1080");
  else if (a >= 700)  s->badges |= badges_bit("r-720");
  else if (a > 0)     s->badges |= badges_bit("r-sd");
  for (k = 0; HEVC[k]; k++)
    if (nv_res_tem(s->rotulo, HEVC[k]) || nv_res_tem(s->descricao, HEVC[k])) {
      s->badges |= badges_bit("co-x265"); break;
    }
}
static int grupoRes(const Stream *s) {
  int r;
  if (canalFolha) stream_canal_enriquecer((Stream *)s);
  if (s->altura >= 1800 || (s->badges & badges_bit("r-4k"))) r = 0;
  else if (s->altura >= 1000 || (s->badges & badges_bit("r-1080"))) r = 1;
  else if (s->altura >= 700  || (s->badges & badges_bit("r-720"))) r = 2;
  else r = 3;
  return r * 2 + (ehHdr(s) ? 0 : 1);
}
// A resolucao e a faixa de brilho da PROPRIA fileira (#202): a fonte "Melhor
// para esta TV" fica acima de todos os cabecalhos de grupo e nao dizia a
// resolucao, e o dono pediu o rotulo dentro da linha em foco. Sai como texto
// universal ("4K", "1080p", "DV", "HDR10", "SDR"), sem palavra para traduzir.
static int selosPacoteVisiveis(Stream *s);
static uint64_t logosDa(const Stream *s, uint64_t tira);
static int seloAlnum(unsigned char c) {
  return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9');
}
static int seloFiltroTemDvTexto(const char *txt) {
  if (!txt || !*txt) return 0;
  for (const char *p = txt; *p; p++) {
    if ((p[0] == 'd' || p[0] == 'D') && (p[1] == 'v' || p[1] == 'V')) {
      int antes = p == txt || !seloAlnum((unsigned char)p[-1]);
      int depois = !p[2] || !seloAlnum((unsigned char)p[2]);
      if (antes && depois) return 1;
    }
    if ((p[0] == 'd' || p[0] == 'D') &&
        !strncasecmp(p, "dolby", 5) && (p[5] == ' ' || p[5] == '-' || p[5] == '_') &&
        !strncasecmp(p + 6, "vision", 6))
      return 1;
  }
  return 0;
}
static int seloFiltroTemHdr10Texto(const char *txt, int plus) {
  if (!txt || !*txt) return 0;
  for (const char *p = txt; *p; p++) {
    if (strncasecmp(p, "hdr10", 5)) continue;
    if (p != txt && seloAlnum((unsigned char)p[-1])) continue;
    int ehPlus = p[5] == '+' ||
                 (!strncasecmp(p + 5, "plus", 4) && !seloAlnum((unsigned char)p[9])) ||
                 (!strncasecmp(p + 5, "-plus", 5) && !seloAlnum((unsigned char)p[10])) ||
                 (!strncasecmp(p + 5, "_plus", 5) && !seloAlnum((unsigned char)p[10])) ||
                 ((p[5] == 'p' || p[5] == 'P') && !seloAlnum((unsigned char)p[6]));
    if (plus ? ehPlus : (!ehPlus && !seloAlnum((unsigned char)p[5]))) return 1;
  }
  return 0;
}
static int seloGraficoDv(const Stream *s) {
  uint64_t dvBits;
  if (!s) return 0;
  if (folhaDesktop() && selospacote_ativo() < 0 && !ajustes_selos_coloridos()) return 0;
  if (selosPacoteVisiveis((Stream *)s)) {
    for (int k = 0; k < (int)s->nSelosPacote; k++) {
      const SeloFiltro *f = selospacote_filtro(s->selosPacote[k]);
      if (f && (seloFiltroTemDvTexto(f->nome) || seloFiltroTemDvTexto(f->imagem))) return 1;
    }
    return 0;
  }
  dvBits = badges_bit("v-dv") | badges_bit("a-atmos-dv") | badges_bit("a-truehd-dv") | badges_bit("a-dd-dv");
  return (logosDa(s, 0) & dvBits) != 0;
}
static int seloGraficoHdr10(const Stream *s, int plus) {
  uint64_t bits;
  if (!s) return 0;
  if (folhaDesktop() && selospacote_ativo() < 0 && !ajustes_selos_coloridos()) return 0;
  if (selosPacoteVisiveis((Stream *)s)) {
    for (int k = 0; k < (int)s->nSelosPacote; k++) {
      const SeloFiltro *f = selospacote_filtro(s->selosPacote[k]);
      if (f && (seloFiltroTemHdr10Texto(f->nome, plus) || seloFiltroTemHdr10Texto(f->imagem, plus)))
        return 1;
    }
    return 0;
  }
  bits = plus ? badges_bit("v-hdr10plus") : badges_bit("v-hdr10");
  return (logosDa(s, 0) & bits) != 0;
}
static void rotuloQualidade(const Stream *s, char *res, size_t nr, char *faixa, size_t nf, int *hdr) {
  static const char *const RES[FOLHA_RES] = { "4K", "1080p", "720p", "SD" };
  uint64_t b = s->badges;
  if (s->altura <= 0 && !(b & (badges_bit("r-4k") | badges_bit("r-1080") | badges_bit("r-720")))) snprintf(res, nr, "?");
  else snprintf(res, nr, "%s", RES[grupoRes(s) / 2]);
  *hdr = ehHdr(s);
  if (s->dolbyVision || (b & (badges_bit("v-dv") | badges_bit("a-atmos-dv") | badges_bit("a-truehd-dv") | badges_bit("a-dd-dv")))) {
    if (seloGraficoDv(s)) faixa[0] = 0;
    else snprintf(faixa, nf, "DV");
  }
  else if (b & badges_bit("v-hdr10plus")) {
    if (seloGraficoHdr10(s, 1)) faixa[0] = 0;
    else snprintf(faixa, nf, "HDR10+");
  }
  else if (b & badges_bit("v-hdr10")) {
    if (seloGraficoHdr10(s, 0)) faixa[0] = 0;
    else snprintf(faixa, nf, "HDR10");
  }
  else if (b & badges_bit("v-hlg")) snprintf(faixa, nf, "HLG");
  else if (*hdr) snprintf(faixa, nf, "HDR");
  else snprintf(faixa, nf, "SDR");
}
static int *ordem;
static float *linhaY, *linhaH;
static int ordemCap, nOrdem;
static float secY[FOLHA_GRUPOS], alturaTotal;
static int secN[FOLHA_GRUPOS];
// A linha em foco abre (abreFoco 0->1) e a que perdeu o foco fecha (abreAnt
// 1->0) ao mesmo tempo: abrir uma e fechar a outra no mesmo quadro empurraria
// a lista inteira de uma vez.
static float abreFoco = 1.0f, abreAnt;
static int linhaAnt = -1, focoVisto = -1;
static float addonRol;
static int addonRolFim;

// Nome do arquivo na linha em foco: quebra em UTF-8, nunca some num
// reticencias unico (marquee apagado em 12/11 — o nome inteiro le).
static int arquivoMedir(const char *s, size_t n) {
  char buf[2048]; if (n >= sizeof buf) n = sizeof buf - 1;
  memcpy(buf, s, n); buf[n] = 0; return txt_largura(TXT_PG_FIM, buf);
}
// Quantos bytes cabem em w: busca binaria entre limites de code point e
// prefere cortar depois de " ._-/|".
static size_t arquivoCabe(const char *s, float w) {
  size_t total = strlen(s);
  if (arquivoMedir(s, total) <= w) return total;
  size_t fim[2048], n = 0;
  for (size_t i = 0; s[i] && n < sizeof fim / sizeof *fim;) {
    i++; while (s[i] && ((unsigned char)s[i] & 0xC0) == 0x80) i++;
    fim[n++] = i;
  }
  size_t a = 0, b = n;
  while (a < b) { size_t m = a + (b - a) / 2; if (arquivoMedir(s, fim[m]) <= w) a = m + 1; else b = m; }
  if (!a) return 0;
  size_t k = fim[a - 1];
  if (s[k]) for (size_t j = k; j > k / 2; j--)
    if (strchr(" ._-/|", s[j - 1])) return j;
  return k;
}
typedef struct {
  char texto[2048];
  unsigned short off[2048], tam[2048];
  int n, corpo, peso, familia;
  float largura;
} ArquivoLayout;
static ArquivoLayout arqLayout[2];
static const ArquivoLayout *arquivoLayout(const char *src, float w) {
  int corpo, peso, familia = (int)txt_fonte_interface();
  w = fmaxf(1, w);
  txt_estilo_medidas(TXT_PG_FIM, &corpo, &peso);
  for (int k = 0; k < 2; k++) if (arqLayout[k].largura == w && arqLayout[k].corpo == corpo &&
      arqLayout[k].peso == peso && arqLayout[k].familia == familia && !strcmp(arqLayout[k].texto, src)) return &arqLayout[k];
  static unsigned turno; ArquivoLayout *a = &arqLayout[turno++ % 2];
  memset(a, 0, sizeof *a); snprintf(a->texto, sizeof a->texto, "%s", src);
  // A truncated copy must not end inside a code point (tofu on the last line).
  size_t len = strlen(a->texto), cut = len;
  while (cut && ((unsigned char)a->texto[cut - 1] & 0xC0) == 0x80) cut--;
  if (cut && (unsigned char)a->texto[cut - 1] >= 0xC0) {
    unsigned char lead = (unsigned char)a->texto[cut - 1];
    size_t need = lead >= 0xF0 ? 4 : lead >= 0xE0 ? 3 : 2;
    if (len - (cut - 1) < need) a->texto[cut - 1] = 0;
  }
  a->largura = w; a->corpo = corpo; a->peso = peso; a->familia = familia;
  size_t off = 0;
  while (a->texto[off] && a->n < 2048) {
    size_t m = arquivoCabe(a->texto + off, w);
    if (!m) { m = 1; while (a->texto[off + m] && ((unsigned char)a->texto[off + m] & 0xC0) == 0x80) m++; }
    a->off[a->n] = (unsigned short)off; a->tam[a->n++] = (unsigned short)m; off += m;
  }
  return a;
}
static float arquivoAltura(const char *s, float w) { return s[0] ? arquivoLayout(s, w)->n * FOLHA_ARQ_H : 0; }
// Sem txt_linha_corta: os pedacos ja vêm quebrados na largura, e uma segunda
// passada de reticencias podia encolher a linha quando a conta animada da
// folha arredondava w para baixo (e0ada5ecf).
static void arquivoDesenharRGB(const char *s, float x, float y, float w, int r, int g, int b, float alpha) {
  const ArquivoLayout *a = arquivoLayout(s, w);
  for (int k = 0; k < a->n; k++) {
    char parte[2048]; memcpy(parte, a->texto + a->off[k], a->tam[k]); parte[a->tam[k]] = 0;
    txt_desenhar_alpha(txt_linha(TXT_PG_FIM, parte, r, g, b, 255), x, y + k * FOLHA_ARQ_H, alpha);
  }
}
static void arquivoDesenhar(const char *s, float x, float y, float w, int c, float alpha) {
  int cb = c == 255 ? 255 : c - 2;
  arquivoDesenharRGB(s, x, y, w, c, c, cb, alpha);
}


static void linhaLimpa(char *d, size_t tam, const char *ini, size_t n) {
  size_t k = 0;
  while (n && (*ini == ' ' || *ini == '\t')) { ini++; n--; }
  while (n && (ini[n-1] == ' ' || ini[n-1] == '\t' || ini[n-1] == '\r')) n--;
  for (size_t j = 0; j < n && k + 1 < tam; j++) {
    unsigned char c = (unsigned char)ini[j];
    d[k++] = c < 32 ? ' ' : (char)c;
  }
  d[k] = 0;
}
// Reserve the existing metadata column above the full-width description.
// The full measured text is revealed by the existing focused-row spring.
static float blocoAddon(const Stream *s, float x, float y, float w, int c, float alpha) {
  float title = txt_addon_bloco(TXT_CALLOUT, s->rotulo, x,y,w-340,c,alpha,NULL,
                                FOLHA_TOPO-1.0f,folhaBase);
  float top = fmaxf(title + 8, 72);
  return top + txt_addon_bloco(TXT_PG_FIM,s->descricao,x,y+top,w,c,alpha,NULL,
                               FOLHA_TOPO-1.0f,folhaBase);
}

// O mesmo indicador nas duas apresentacoes, sem depender de emoji na fonte
// da TV. Negativa posterior, P2P e resposta que nao e video nunca sao prontas.
static void legendaProvedor(const Stream *s, char *buf, size_t tam) {
  char origem[160];
  const char *estado = cacheConfirmado(s) ? "Em cache" : s->cacheNegado && !s->foraCache ? "Fora do cache" : NULL;
  if (!s->url[0] && s->infoHash[0] && s->temSemeadores)
    snprintf(origem, sizeof origem, "%d seeds · %s", s->semeadores, s->provedor);
  else snprintf(origem, sizeof origem, "%s", s->provedor);
  if (estado) snprintf(buf, tam, "%s · %s", i18n(estado), origem);
  else snprintf(buf, tam, "%s", origem);
}
static float desenharCache(const Stream *s, float x, float y, float anim) {
  if (!cacheConfirmado(s)) return 0;
  gfx_icone((GfxRect){x,y+4,22,22},"aj_zap",.88f,.78f,.46f,anim);
  return 30;
}

static int temPalavra(const char *s, const char *p) {
  size_t n = strlen(p);
  for (const char *q = s; *q; q++) {
    if (q > s && isalnum((unsigned char)q[-1])) continue;
    if (strncasecmp(q, p, n)) continue;
    if (isalnum((unsigned char)q[n])) continue;
    return 1;
  }
  return 0;
}
static int temNoTexto(const Stream *s, const char *p) {
  return temPalavra(s->rotulo, p) || temPalavra(s->descricao, p) || temPalavra(s->arquivo, p);
}
// Somente os idiomas DECLARADOS na resposta do addon. Nao usa o nome do
// arquivo, as mascaras dos filtros nem as faixas descobertas pelo player.
// ling_nome nomeia a familia; a variante declarada continua visivel aqui.
static int faixaIdiomaInformado(const char *raw, size_t n) {
  static const char *const ausentes[] = {
    "unknown", "und", "undefined", "null", "none", "n/a", "na", "?", NULL
  };
  if (!n) return 0;
  for (int i = 0; ausentes[i]; i++)
    if (strlen(ausentes[i]) == n && !strncasecmp(raw, ausentes[i], n)) return 0;
  return 1;
}
// Os nomes DECLARADOS sao valores completos, nao nomes de faixas do player.
// ling_do_nome procura radicais ("Malayalam" casa com "Malay"), portanto
// aqui so traduzimos nomes inteiros conhecidos; o resto fica como veio.
static const char *faixaIdiomaDoNome(const char *raw) {
  static const char tab[65] =
    "AAAAAA\0CEEEEIIIIDNOOOOO\0OUUUUY\0\0"
    "aaaaaa\0ceeeeiiiidnooooo\0ouuuuy\0y";
  char norm[128];
  size_t len = raw ? strlen(raw) : 0, o = 0;
  if (!raw || len >= sizeof norm) return NULL;
  for (size_t i = 0; i < len && o + 1 < sizeof norm; i++) {
    unsigned char c0 = (unsigned char)raw[i];
    if (c0 == 0xC3 && i + 1 < len) {
      unsigned char c1 = (unsigned char)raw[i + 1];
      char f = (c1 >= 0x80 && c1 <= 0xBF) ? tab[c1 - 0x80] : 0;
      if (f) { norm[o++] = f; i++; continue; }
    }
    norm[o++] = raw[i];
  }
  norm[o] = 0;
  static const struct { const char *nome, *codigo; } nomes[] = {
    { "English", "en" }, { "French", "fr" }, { "German", "de" },
    { "Italian", "it" }, { "Spanish", "es" }, { "Portuguese", "pt" },
    { "Português", "pt" }, { "Portugues", "pt" },
    { "Brazilian Portuguese", "pob" }, { "Portuguese (Brazil)", "pob" },
    { "Portuguese (Brasil)", "pob" }, { "Portuguese (BR)", "pob" },
    { "Português (Brasil)", "pob" }, { "Portugues (Brasil)", "pob" },
    { "Português (BR)", "pob" }, { "Portugues (BR)", "pob" },
    { "Portuguese (Portugal)", "pt-PT" }, { "Portuguese (PT)", "pt-PT" },
    { "Português (Portugal)", "pt-PT" }, { "Portugues (Portugal)", "pt-PT" },
    { "ptbr", "pob" },
    { "Arabic", "ar" }, { "Bulgarian", "bg" }, { "Catalan", "ca" },
    { "Chinese", "zh" }, { "Croatian", "hr" }, { "Czech", "cs" },
    { "Danish", "da" }, { "Dutch", "nl" }, { "Estonian", "et" },
    { "Finnish", "fi" }, { "Greek", "el" }, { "Hebrew", "he" },
    { "Hindi", "hi" }, { "Hungarian", "hu" }, { "Icelandic", "is" },
    { "Indonesian", "id" }, { "Japanese", "ja" }, { "Korean", "ko" },
    { "Latvian", "lv" }, { "Lithuanian", "lt" }, { "Malay", "ms" },
    { "Norwegian", "no" }, { "Persian", "fa" }, { "Polish", "pl" },
    { "Romanian", "ro" }, { "Russian", "ru" }, { "Serbian", "sr" },
    { "Slovak", "sk" }, { "Slovenian", "sl" }, { "Swedish", "sv" },
    { "Thai", "th" }, { "Turkish", "tr" }, { "Ukrainian", "uk" },
    { "Vietnamese", "vi" }, { "Filipino", "tl" }, { "Tagalog", "tl" },
    { "Castilian", "es" }, { "Castellano", "es" },
    { "Castilian Spanish", "es" }, { "European Spanish", "es" },
    { "Spanish (Spain)", "es" }, { "Spanish (Castilian)", "es" }, { "Spanish (ES)", "es" },
    { "Espanol", "es" },
    { "Espanol (Espana)", "es" }, { "Espanol (Castellano)", "es" },
    { "Espanhol (Espanha)", "es" },
    { "Latino", "es-419" }, { "LATAM", "es-419" }, { "Mexican Spanish", "es-419" },
    { "Spanish (Latino)", "es-419" }, { "Spanish (Latin America)", "es-419" },
    { "Latin American Spanish", "es-419" }, { "Spanish (MX)", "es-419" },
    { "Spanish (Mexico)", "es-419" }, { "Spanish (Latam)", "es-419" },
    { "Spanish (LA)", "es-419" }, { "Spanish (419)", "es-419" },
    { "Espanol (Latino)", "es-419" }, { "Espanol (Latinoamerica)", "es-419" },
    { "Espanol (Latam)", "es-419" }, { "Espanol (Mexico)", "es-419" },
    { "Espanhol (Latino)", "es-419" }, { "Espanhol (Latinoamerica)", "es-419" },
    { "Ingles", "en" }, { "Frances", "fr" }, { "Alemao", "de" }
  };
  // Alias de entrada do addon; comparar sem traduzir os dados recebidos.
  if (!strcasecmp(raw, "Português (PT)") || !strcasecmp(norm, "Portugues (PT)")) return "pt-PT";
  for (size_t i = 0; i < sizeof nomes / sizeof *nomes; i++) {
    if (!strcasecmp(norm, nomes[i].nome) || !strcasecmp(raw, ling_nome(nomes[i].codigo)))
      return nomes[i].codigo;
  }
  return NULL;
}
// ISO curto e variantes BCP-47. A familia termina no '-'/'_', nunca no
// meio de um nome ("ptbravo"), e cada subetiqueta precisa estar completa.
static size_t faixaIdiomaEtiqueta(const char *raw, char *codigo, size_t tam) {
  size_t n = strlen(raw), k = 0, parte = 0;
  if (n < 2 || n >= tam) return 0;
  while (k < n && isalpha((unsigned char)raw[k])) k++;
  if (k < 2 || k > 3 || (k < n && raw[k] != '-' && raw[k] != '_')) return 0;
  for (size_t j = k; j < n; j++) {
    if (raw[j] == '-' || raw[j] == '_') {
      if (j > k && !parte) return 0;
      parte = 0;
    } else if (!isalnum((unsigned char)raw[j]) || ++parte > 8) return 0;
  }
  if (k < n && !parte) return 0;
  for (size_t j = 0; j <= n; j++)
    codigo[j] = raw[j] == '_' ? '-' : (char)tolower((unsigned char)raw[j]);
  return k;
}
static int faixaIdiomaNome(const char *raw, char *nome, unsigned tam) {
  char codigo[32], base[32], regiao[32];
  const char *rotulo, *codigoDoNome;
  size_t n = strlen(raw), k;
  if (!tam || !faixaIdiomaInformado(raw, n)) return 0;
  // BCP-47 / ISO curtos. Aceitar '_' como '-' sem perder PT-PT / ES-419.
  k = faixaIdiomaEtiqueta(raw, codigo, sizeof codigo);
  if (k) {
    snprintf(base, sizeof base, "%.*s", (int)k, codigo);
    rotulo = i18n(ling_nome(base));
    if (k < n && codigo[k + 1]) {
      size_t j;
      for (j = 0; codigo[k + 1 + j] && j + 1 < sizeof regiao; j++)
        regiao[j] = (char)toupper((unsigned char)codigo[k + 1 + j]);
      regiao[j] = 0;
      snprintf(nome, tam, "%s (%s)", rotulo, regiao);
    } else {
      // Sinonimos brasileiros reconhecidos pela folha de faixas.
      if (!strcmp(codigo, "pb") || !strcmp(codigo, "br") || !strcmp(codigo, "ptb"))
        rotulo = i18n(ling_nome("pob"));
      snprintf(nome, tam, "%s", rotulo);
    }
    return nome[0] != 0;
  }
  codigoDoNome = faixaIdiomaDoNome(raw);
  if (codigoDoNome) {
    rotulo = i18n(ling_nome(codigoDoNome));
    if (!strcmp(codigoDoNome, "pt-PT")) snprintf(nome, tam, "%s (PT)", rotulo);
    else snprintf(nome, tam, "%s", rotulo);
  } else snprintf(nome, tam, "%s", i18n(raw));  // sem traducao: preserva o informado
  return nome[0] != 0;
}
static int faixaNomeRepetido(const char *listaNomes, const char *nome) {
  size_t n = strlen(nome);
  for (const char *p = listaNomes; *p;) {
    const char *f = strchr(p, ',');
    size_t tam = f ? (size_t)(f - p) : strlen(p);
    if (tam == n && !strncasecmp(p, nome, n)) return 1;
    if (!f) break;
    p = f + 1;
    while (*p == ' ') p++;
  }
  return 0;
}
static int faixasTexto(const char *p, size_t limite, char *saida, unsigned tam, int acrescentar) {
  const char *fim;
  size_t usado;
  if (!saida || !tam) return 0;
  if (acrescentar) usado = strnlen(saida, tam);
  else { saida[0] = 0; usado = 0; }
  fim = p + strnlen(p, limite);
  while (p < fim) {
    const char *f = memchr(p, ',', (size_t)(fim - p)), *ate = f ? f : fim;
    char raw[512], nome[576];
    while (p < ate && isspace((unsigned char)*p)) p++;
    while (ate > p && isspace((unsigned char)ate[-1])) ate--;
    snprintf(raw, sizeof raw, "%.*s", (int)(ate - p), p);
    if (faixaIdiomaNome(raw, nome, sizeof nome) && !faixaNomeRepetido(saida, nome)) {
      size_t q = strlen(nome), separador = usado ? 2 : 0;
      // Somente nomes completos: uma saida curta nunca corta um glifo UTF-8.
      if (usado + separador + q >= tam) break;
      if (separador) { memcpy(saida + usado, ", ", 2); usado += 2; }
      memcpy(saida + usado, nome, q + 1); usado += q;
    }
    p = f ? f + 1 : fim;
  }
  return (int)usado;
}
int stream_faixas_texto(const Stream *s, int legendas, char *saida, unsigned tam) {
  if (!s) { if (saida && tam) saida[0] = 0; return 0; }
  return faixasTexto(legendas ? s->legendaIdiomas : s->audioIdiomas,
                     sizeof s->audioIdiomas, saida, tam, 0);
}
static int audioInferido(const Stream *s, char *saida, unsigned tam) {
  if (!s || s->audioIdiomas[0] || !s->filtroLido || !saida || !tam) return 0;
  // The same evidence the filter already counts (evidenciaAudio): recognized
  // release labels, then the classifier text and its language bits.
  faixasTexto(s->audioRotulos, sizeof s->audioRotulos, saida, tam, 0);
  faixasTexto(s->audioTexto, sizeof s->audioTexto, saida, tam, 1);
  for (int i = 0; i < fontefiltro_opcoes_n(FONTEFILTRO_LINGUAS) - 1; i++) {
    if (!(s->filtro.valores[FONTEFILTRO_LINGUAS] & fontefiltro_bit(FONTEFILTRO_LINGUAS, i))) continue;
    const char *nome = i18n(fontefiltro_opcao(FONTEFILTRO_LINGUAS, i));
    if (faixaNomeRepetido(saida, nome)) continue;
    size_t u = strlen(saida), n = strlen(nome), sep = u ? 2 : 0;
    if (u + sep + n >= tam) break;
    if (sep) { memcpy(saida + u, ", ", 2); u += 2; }
    memcpy(saida + u, nome, n + 1);
  }
  return (int)strlen(saida);
}
static int linhasFaixas(const Stream *s) {
  int n = 0;
  if (!s) return 0;
  for (int legendas = 0; legendas < 2; legendas++) {
    const char *p = legendas ? s->legendaIdiomas : s->audioIdiomas;
    const char *fim = p + strnlen(p, sizeof s->audioIdiomas);
    // O parser entrega CSV limpo. Esta verificacao barata tambem tolera
    // fontes sinteticas vazias/desconhecidas, sem traduzir a lista por quadro.
    while (p < fim) {
      const char *f = memchr(p, ',', (size_t)(fim - p)), *ate = f ? f : fim;
      while (p < ate && isspace((unsigned char)*p)) p++;
      while (ate > p && isspace((unsigned char)ate[-1])) ate--;
      if (faixaIdiomaInformado(p, (size_t)(ate - p))) { n++; break; }
      p = f ? f + 1 : fim;
    }
  }
  if (!s->audioIdiomas[0] && s->filtroLido &&
      (s->audioRotulos[0] || s->audioTexto[0] || (s->filtro.valores[FONTEFILTRO_LINGUAS] & (fontefiltro_desconhecido(FONTEFILTRO_LINGUAS) - 1)))) n++;
  return n;
}
static float desenharFaixas(const Stream *s, float x, float y, float w, int sel, float a) {
  float altura = 0;
  for (int legendas = 0; legendas < 2; legendas++) {
    char idiomas[4096], linha[4224];
    int f10Hi = sel && modoSalaF10();
    int c = (sel && modoFolhaPolida()) ? 255 : (sel ? 180 : 140);
    int cb = c == 255 ? 255 : c - 2;
    int inferido = 0;
    if (!stream_faixas_texto(s, legendas, idiomas, sizeof idiomas)) {
      if (legendas || !(inferido = audioInferido(s, idiomas, sizeof idiomas))) continue;
    }
    snprintf(linha, sizeof linha, "%s: %s", i18n(legendas ? "Legendas" : inferido ? "Possível áudio" : "Áudio"), idiomas);
    if (f10Hi) txt_desenhar_alpha(txt_linha_corta(TXT_PG_FIM, linha, GFX_TOK_BYTES(NV_C_FOCUS_ROW_DETAIL), 255, w), x, y + altura, a);
    else txt_desenhar_alpha(txt_linha_corta(TXT_PG_FIM, linha, c, c, cb, 255, w), x, y + altura, a);
    altura += FOLHA_FAIXA_H;
  }
  return altura;
}
static int nivelAudioLista(const char *p, size_t limite, const char *pref, int distinguirOutro) {
  const char *fim = p + strnlen(p, limite);
  int nivel = PLAY_AUDIO_INCERTO;
  // Both lists contain audio language tokens; subtitle hints stay separate.
  while (p < fim) {
    const char *f = memchr(p, ',', (size_t)(fim - p)), *ate = f ? f : fim;
    char raw[513], codigo[32];
    while (p < ate && isspace((unsigned char)*p)) p++;
    while (ate > p && isspace((unsigned char)ate[-1])) ate--;
    size_t len = (size_t)(ate - p);
    memcpy(raw, p, len); raw[len] = 0;
    // Parser hints normally already contain short ISO codes. Do not search
    // every translated language name before accepting those same tags.
    const char *cod = len <= 3 && faixaIdiomaEtiqueta(raw, codigo, sizeof codigo) ? codigo : NULL;
    if (!cod) cod = faixaIdiomaDoNome(raw);
    if (!cod && faixaIdiomaEtiqueta(raw, codigo, sizeof codigo)) cod = codigo;
    if (cod && ling_casa(cod, pref)) return PLAY_AUDIO_PRESENTE;
    if (distinguirOutro && nivel == PLAY_AUDIO_INCERTO && cod && ling_tem_nome(cod))
      nivel = PLAY_AUDIO_OUTRO;
    p = f ? f + 1 : fim;
  }
  return nivel;
}
static int audioListaEm(const char *p, size_t limite, const char *pref) {
  return nivelAudioLista(p, limite, pref, 0) == PLAY_AUDIO_PRESENTE;
}
static int audioDeclaradoEm(const Stream *s, const char *pref) {
  return audioListaEm(s->audioIdiomas, sizeof s->audioIdiomas, pref);
}
// AUDIO FROM ANOTHER VERSION (audioextlista.h): what the add-on declared for
// this source, as the candidate list reads it. Languages come from the
// declared audio list, or from the label hints when none was declared.
static int filtroTem(const Stream *s, int cat, const char *nome) {
  for (int i = 0; i < fontefiltro_opcoes_n(cat); i++)
    if (!strcmp(fontefiltro_opcao(cat, i), nome)) return (s->filtro.valores[cat] & fontefiltro_bit(cat, i)) != 0;
  return 0;
}
void stream_audioext_entrada(const Stream *s, AudioExtEntrada *e) {
  const char *lista, *p, *fim;
  size_t limite;
  memset(e, 0, sizeof *e);
  if (!s) return;
  e->temUrl = s->url[0] != 0 && !s->notWebReady;
  e->hls = s->tsContinuo || strstr(s->url, ".m3u8") != NULL;
  // The converter opens MKV, WebM, MP4, AVI and TS: a file name that says WMV,
  // FLV, MPG or VOB is left out instead of failing after the choice.
  { static const char *const fora[] = { ".wmv", ".flv", ".mpg", ".vob" };
    const char *nome = s->arquivo[0] ? s->arquivo : s->url;
    size_t ln = strlen(nome);
    for (size_t k = 0; k < sizeof fora / sizeof *fora; k++) {
      size_t le = strlen(fora[k]);
      if (ln > le && !strcasecmp(nome + ln - le, fora[k])) e->hls = 1;
    } }
  e->naoVideo = s->naoVideo;
  lista = s->audioIdiomas[0] ? s->audioIdiomas : s->audioRotulos[0] ? s->audioRotulos : s->audioTexto;
  limite = s->audioIdiomas[0] ? sizeof s->audioIdiomas : s->audioRotulos[0] ? sizeof s->audioRotulos : sizeof s->audioTexto;
  p = lista; fim = p + strnlen(p, limite);
  while (p < fim && e->nIdiomas < AUDIOEXT_IDIOMAS) {
    const char *f = memchr(p, ',', (size_t)(fim - p)), *ate = f ? f : fim;
    char raw[513], codigo[32];
    const char *cod;
    while (p < ate && isspace((unsigned char)*p)) p++;
    while (ate > p && isspace((unsigned char)ate[-1])) ate--;
    size_t len = (size_t)(ate - p);
    if (len >= sizeof raw) len = sizeof raw - 1;
    memcpy(raw, p, len); raw[len] = 0;
    cod = len <= 3 && faixaIdiomaEtiqueta(raw, codigo, sizeof codigo) ? codigo : NULL;
    if (!cod) cod = faixaIdiomaDoNome(raw);
    if (!cod && faixaIdiomaEtiqueta(raw, codigo, sizeof codigo)) cod = codigo;
    if (cod && faixaIdiomaInformado(raw, len) && strcasecmp(cod, "mul")) {
      int dup = 0;
      for (int j = 0; j < e->nIdiomas; j++) if (!strcasecmp(e->idiomas[j], cod)) dup = 1;
      if (!dup) snprintf(e->idiomas[e->nIdiomas++], sizeof e->idiomas[0], "%s", cod);
    }
    p = f ? f + 1 : fim;
  }
  // Several audio tags (a Polish DD and an English DTS-HD): the one the TV
  // takes as it is decides; DTS/TrueHD only when nothing else was declared.
  if (filtroTem(s, FONTEFILTRO_AUDIO, "DD+")) e->codec = AEXT_DDP;
  else if (filtroTem(s, FONTEFILTRO_AUDIO, "DD")) e->codec = AEXT_DD;
  else if (filtroTem(s, FONTEFILTRO_AUDIO, "AAC")) e->codec = AEXT_AAC;
  else if (filtroTem(s, FONTEFILTRO_AUDIO, "TrueHD")) e->codec = AEXT_TRUEHD;
  else if (filtroTem(s, FONTEFILTRO_AUDIO, "DTS:X") || filtroTem(s, FONTEFILTRO_AUDIO, "DTS-HD MA") ||
           filtroTem(s, FONTEFILTRO_AUDIO, "DTS-HD") || filtroTem(s, FONTEFILTRO_AUDIO, "DTS-ES") ||
           filtroTem(s, FONTEFILTRO_AUDIO, "DTS")) e->codec = AEXT_DTS;
  else if (filtroTem(s, FONTEFILTRO_AUDIO, "OPUS") || filtroTem(s, FONTEFILTRO_AUDIO, "FLAC")) e->codec = AEXT_OUTRO;
  else e->codec = AEXT_DESCONHECIDO;
  e->canais = filtroTem(s, FONTEFILTRO_CANAIS, "7.1") ? 8 : filtroTem(s, FONTEFILTRO_CANAIS, "6.1") ? 7 :
              filtroTem(s, FONTEFILTRO_CANAIS, "5.1") ? 6 : filtroTem(s, FONTEFILTRO_CANAIS, "2.0") ? 2 : 0;
  e->cache = s->emCache || s->cacheNativo ? 1 : (s->foraCache || s->cacheNegado) ? -1 : 0;
  e->bytes = bytesFonte(s);
}
// The release label of this source for the audio menu ("WEB-DL 1080p").
// THE CUT OF A VERSION, from its name (owner, 07/11: an Extended picture
// with Theatrical audio cannot be matched). Words joined by space, dot,
// underscore or dash ("Directors.Cut").
static int temFrase(const Stream *s, const char *a, const char *b) {
  static const char sep[] = " ._-";
  char f[48];
  if (!b) return temNoTexto(s, a);
  if (!temNoTexto(s, a)) return 0;
  for (int i = 0; sep[i]; i++) {
    snprintf(f, sizeof f, "%s%c%s", a, sep[i], b);
    // `b` pode trazer duas palavras ("do diretor"): mesmo separador.
    for (char *p = f; *p; p++) if (*p == ' ') *p = sep[i];
    if (temNoTexto(s, f)) return 1;
  }
  return 0;
}
static const struct { const char *a, *b, *nome; int corte; } EDICOES[] = {
  { "extended", NULL, "Extended", 1 }, { "theatrical", NULL, "Theatrical", 1 },
  { "estendida", NULL, "Extended", 1 }, { "estendido", NULL, "Extended", 1 },
  { "director's", "cut", "Director's Cut", 1 }, { "directors", "cut", "Director's Cut", 1 },
  { "director’s", "cut", "Director's Cut", 1 }, { "sem", "cortes", "Uncut", 1 },
  { "director", "cut", "Director's Cut", 1 }, { "final", "cut", "Final Cut", 1 },
  { "ultimate", "cut", "Ultimate Cut", 1 }, { "unrated", NULL, "Unrated", 1 }, { "uncut", NULL, "Uncut", 1 },
  // Português e espanhol. strncasecmp não dobra UTF-8: a maiúscula com
  // acento ("VERSÃO", "VERSIÓN") precisa da própria linha.
  { "versão", "do diretor", "Director's Cut", 1 }, { "versÃo", "do diretor", "Director's Cut", 1 },
  { "versao", "do diretor", "Director's Cut", 1 }, { "corte", "do diretor", "Director's Cut", 1 },
  { "montagem", "do diretor", "Director's Cut", 1 },
  { "versão", "do realizador", "Director's Cut", 1 }, { "versÃo", "do realizador", "Director's Cut", 1 },
  { "versao", "do realizador", "Director's Cut", 1 }, { "montagem", "do realizador", "Director's Cut", 1 },
  { "versión", "del director", "Director's Cut", 1 }, { "versiÓn", "del director", "Director's Cut", 1 },
  { "version", "del director", "Director's Cut", 1 }, { "corte", "del director", "Director's Cut", 1 },
  { "montaje", "del director", "Director's Cut", 1 },
  { "extendida", NULL, "Extended", 1 }, { "extendido", NULL, "Extended", 1 },
  // Só com "versión": "Reproducción sin cortes" fala da rede, não do filme.
  { "versión", "sin cortes", "Uncut", 1 }, { "versiÓn", "sin cortes", "Uncut", 1 },
  { "version", "sin cortes", "Uncut", 1 },
  { "sin", "censura", "Uncut", 1 }, { "sem", "censura", "Uncut", 1 },
  { "versão", "de cinema", "Theatrical", 1 }, { "versÃo", "de cinema", "Theatrical", 1 },
  { "versao", "de cinema", "Theatrical", 1 },
  // Selos por último: "IMAX Versão do Diretor" é o corte, não o selo.
  { "imax", NULL, "IMAX", 0 }, { "remastered", NULL, "Remastered", 0 },
};
static int edicaoDe(const Stream *s) {
  if (!s) return -1;
  for (int i = 0; i < (int)(sizeof EDICOES / sizeof *EDICOES); i++)
    if (temFrase(s, EDICOES[i].a, EDICOES[i].b)) return i;
  return -1;
}
const char *stream_edicao(const Stream *s) { int i = edicaoDe(s); return i >= 0 ? EDICOES[i].nome : NULL; }
// 1 when the two are likely different cuts: a cut name on one side that the
// other does not share (no name at all reads as the theatrical cut).
static const char *corteDe(const Stream *s) {
  int e = edicaoDe(s);
  return e >= 0 && EDICOES[e].corte ? EDICOES[e].nome : "Theatrical";
}
int stream_outro_corte(const Stream *a, const Stream *b) {
  return a && b && strcmp(corteDe(a), corteDe(b)) != 0;
}
void stream_audioext_versao(const Stream *s, char *out, unsigned tam) {
  const char *q = "";
  if (!out || !tam) return;
  out[0] = 0;
  if (!s) return;
  for (int i = 0; i + 1 < fontefiltro_opcoes_n(FONTEFILTRO_QUALIDADE); i++)
    if (s->filtro.valores[FONTEFILTRO_QUALIDADE] & fontefiltro_bit(FONTEFILTRO_QUALIDADE, i)) {
      q = fontefiltro_opcao(FONTEFILTRO_QUALIDADE, i); break;
    }
  if (q[0] && s->altura > 0) snprintf(out, tam, "%dp %s", s->altura, q);
  else if (q[0]) snprintf(out, tam, "%s", q);
  else if (s->altura > 0) snprintf(out, tam, "%dp", s->altura);
  { const char *ed = stream_edicao(s);
    size_t n = strlen(out);
    if (ed && n + 4 < tam) snprintf(out + n, tam - n, "%s%s", n ? " \xc2\xb7 " : "", ed); }
}
int stream_etiquetas(const Stream *s, char out[][STREAM_ETIQUETA], int max) {
  static const struct { const char *bit, *nome; } HDR[] = {
    { "v-dv", "Dolby Vision" }, { "v-hdr10plus", "HDR10+" }, { "v-hdr10", "HDR10" }, { "v-hdr", "HDR" }, { "v-hlg", "HLG" } };
  static const struct { const char *bit, *nome; } SOM[] = {
    { "a-atmos", "Atmos" }, { "a-dtsx", "DTS:X" }, { "a-truehd", "TrueHD" }, { "a-dtshdma", "DTS-HD" },
    { "a-dtshd", "DTS-HD" }, { "a-dts", "DTS" }, { "a-ddp", "DD+" }, { "a-dd", "DD" } };
  int k = 0;
  size_t i;
  if (!s || max <= 0) return 0;
  if (s->altura >= 2160) snprintf(out[k++], STREAM_ETIQUETA, "4K");
  else if (s->altura > 0) snprintf(out[k++], STREAM_ETIQUETA, "%dp", s->altura);
  for (i = 0; k < max && i < sizeof HDR / sizeof *HDR; i++)
    if ((s->badges & badges_bit(HDR[i].bit)) || (i == 0 && s->dolbyVision)) { snprintf(out[k++], STREAM_ETIQUETA, "%s", HDR[i].nome); break; }
  { const char *som = NULL;
    const char *can = (s->badges & badges_bit("c-71")) || filtroTem(s, FONTEFILTRO_CANAIS, "7.1") ? "7.1"
                    : (s->badges & badges_bit("c-51")) || filtroTem(s, FONTEFILTRO_CANAIS, "5.1") ? "5.1" : "";
    for (i = 0; !som && i < sizeof SOM / sizeof *SOM; i++)
      if ((s->badges & badges_bit(SOM[i].bit)) || (i == 0 && s->dolbyAtmos)) som = SOM[i].nome;
    if (k < max && (som || can[0])) snprintf(out[k++], STREAM_ETIQUETA, "%s%s%s", som ? som : "", som && can[0] ? " " : "", can); }
  { static const struct { const char *bit, *nome; } Q[] = {
      { "q-remux", "Remux" }, { "q-bluray", "BluRay" }, { "q-webdl", "WEB-DL" }, { "q-webrip", "WEBRip" } };
    for (i = 0; k < max && i < sizeof Q / sizeof *Q; i++)
      if (s->badges & badges_bit(Q[i].bit)) { snprintf(out[k++], STREAM_ETIQUETA, "%s", Q[i].nome); break; } }
  if (k < max) {
    const char *ext = s->container[0] ? s->container : strrchr(s->arquivo, '.');
    if (ext && *ext == '.') ext++;
    if (ext && (!strcasecmp(ext, "mkv") || !strcasecmp(ext, "matroska"))) snprintf(out[k++], STREAM_ETIQUETA, "MKV");
    else if (s->mp4 || (ext && !strcasecmp(ext, "mp4"))) snprintf(out[k++], STREAM_ETIQUETA, "MP4");
  }
  return k;
}
int stream_audio_tem(const Stream *s, const char *idioma) {
  return s && idioma && idioma[0] && audioDeclaradoEm(s, idioma);
}
// O IDIOMA nao tem logo no pacote de selos, entao vai como texto no fim da
// fileira. Os rotulos antigos continuam onde o addon nao informa audio;
// quando informa, nenhum deles contradiz a lista declarada.
static const char *idiomaDa(const Stream *s) {
  int podePt = !s->audioIdiomas[0] || audioDeclaradoEm(s, "pt");
  if (podePt && (temNoTexto(s, "dublado") || temNoTexto(s, "dub"))) return "Dublado";
  if (podePt && temNoTexto(s, "dual")) return "Dual áudio";
  // Uma secao de legendas em portugues nao anuncia audio em portugues.
  if (podePt && (s->audioIdiomas[0] || !s->legendaIdiomas[0]) &&
      (temNoTexto(s, "portuguese") || temNoTexto(s, "português") ||
       temNoTexto(s, "pt-br") || temNoTexto(s, "ptbr"))) return "Dual áudio";
  if (temNoTexto(s, "legendado") || temNoTexto(s, "leg")) return "Legendado";
  return NULL;
}
// Rotulo compacto mostrado no MESMO lugar dos antigos "Dublado"/"Legendado".
// O addon ja declara os idiomas em audioIdiomas (campo estruturado ou secao
// rotulada lida pelo parser); sem eles, preserva os rotulos antigos. So os
// tres primeiros cabem na fileira sem mudar layout; o resto vira "+N".
static const char *idiomaSelosDa(const Stream *s) {
  static char b[4][64];
  static int giro;
  char *out = b[__atomic_fetch_add(&giro, 1, __ATOMIC_RELAXED) & 3];
  size_t usado = 0;
  int mostrados = 0, extras = 0;
  out[0] = 0;
  if (!s || !s->audioIdiomas[0]) return idiomaDa(s);
  const char *p = s->audioIdiomas;
  const char *fim = p + strnlen(p, sizeof s->audioIdiomas);
  while (p < fim) {
    const char *f = memchr(p, ',', (size_t)(fim - p)), *ate = f ? f : fim;
    char raw[160], codigo[32];
    const char *cod = NULL, *selo;
    while (p < ate && isspace((unsigned char)*p)) p++;
    while (ate > p && isspace((unsigned char)ate[-1])) ate--;
    size_t len = (size_t)(ate - p);
    if (len && len < sizeof raw) {
      memcpy(raw, p, len); raw[len] = 0;
      if (len <= 3 && faixaIdiomaEtiqueta(raw, codigo, sizeof codigo)) cod = codigo;
      if (!cod) cod = faixaIdiomaDoNome(raw);
      if (!cod && faixaIdiomaEtiqueta(raw, codigo, sizeof codigo)) cod = codigo;
    }
    if (cod && (!faixaIdiomaInformado(raw, len) || !strcasecmp(cod, "mul"))) cod = NULL;
    if (cod) {
      selo = ling_selo(cod);
      int repetido = 0;
      for (const char *q = out; *q && !repetido;) {
        const char *e = strchr(q, '/');
        size_t n = e ? (size_t)(e - q) : strlen(q);
        repetido = strlen(selo) == n && !strncasecmp(q, selo, n);
        q = e ? e + 1 : q + n;
      }
      if (!repetido) {
        size_t n = strlen(selo);
        if (mostrados < 3 && usado + (mostrados ? 1 : 0) + n + 4 < sizeof b[0]) {
          if (mostrados) out[usado++] = '/';
          memcpy(out + usado, selo, n + 1);
          usado += n;
          mostrados++;
        } else extras++;
      }
    }
    p = f ? f + 1 : fim;
  }
  if (extras && usado + 3 < sizeof b[0])
    snprintf(out + usado, sizeof b[0] - usado, "+%d", extras);
  return out[0] ? out : idiomaDa(s);
}
// -1 = no audio-language evidence, 0 = evidence of other languages, 1 = match.
// Declared tracks take precedence; otherwise the release classifier, which
// excludes subtitle-only and URL text, and the codes it read in that text.
static int evidenciaAudio(const Stream *s, const char *pref) {
  if (s->audioIdiomas[0]) return audioDeclaradoEm(s, pref);
  // Add-on release labels and the guarded classifier can each surface
  // valid languages on mixed tags (e.g. a non-matching flag + Spanish).
  if (s->audioRotulos[0] && audioListaEm(s->audioRotulos, sizeof s->audioRotulos, pref)) return 1;
  uint64_t v = 0;
  if (s->filtroLido) {
    v = s->filtro.valores[FONTEFILTRO_LINGUAS] & ~fontefiltro_desconhecido(FONTEFILTRO_LINGUAS);
    uint64_t m = fontefiltro_valores(FONTEFILTRO_LINGUAS, pref);
    if (ling_casa("es", pref))
      m |= fontefiltro_bit(FONTEFILTRO_LINGUAS, 3) | fontefiltro_bit(FONTEFILTRO_LINGUAS, 9);
    if (m && (v & m)) return 1;
    // Languages outside the fixed filter options (Turkish).
    for (const char *p = s->audioTexto; !m && *p;) {
      char cod[16]; size_t k = strcspn(p, ",");
      snprintf(cod, sizeof cod, "%.*s", (int)k, p);
      if (ling_casa(cod, pref)) return 1;
      p += k + (p[k] == ',');
    }
  }
  return s->audioRotulos[0] || v || s->audioTexto[0] ? 0 : -1;
}
static int temAudioPreferidoSemCache(const Stream *s, const char *pref) {
  return !pref[0] || evidenciaAudio(s, pref) == 1;
}
// Raw indices survive addon appends. These two immutable audio fields come
// from the parser; badge/URL workers never change them. One byte per source:
// 0=unknown, 1=no match, 2=match. Never cache external/temporary Stream values.
static struct {
  unsigned char *match;
  int cap, total;
  unsigned generation;
  char language[96];
} audioFiltroCache;
static void audioFiltroDescartar(void) {
  free(audioFiltroCache.match);
  memset(&audioFiltroCache, 0, sizeof audioFiltroCache);
}
static int temAudioPreferido(const Stream *s) {
  const char *pref = idiomaFiltroAudio();
  if (!aberta || !lista || !n || strlen(pref) >= sizeof audioFiltroCache.language)
    return temAudioPreferidoSemCache(s, pref);
  // Integer range checks also support a temporary Stream from outside lista.
  uintptr_t offset = (uintptr_t)s - (uintptr_t)lista;
  if ((uintptr_t)s < (uintptr_t)lista || offset / sizeof *s >= (size_t)n || offset % sizeof *s)
    return temAudioPreferidoSemCache(s, pref);
  if (audioFiltroCache.cap < n) {
    unsigned char *next = realloc(audioFiltroCache.match, (size_t)n);
    if (!next) return temAudioPreferidoSemCache(s, pref);
    audioFiltroCache.match = next; audioFiltroCache.cap = n;
  }
  if (audioFiltroCache.generation != listaGeracao || strcmp(audioFiltroCache.language, pref) ||
      audioFiltroCache.total > n) {
    audioFiltroCache.total = 0; audioFiltroCache.generation = listaGeracao;
    snprintf(audioFiltroCache.language, sizeof audioFiltroCache.language, "%s", pref);
  }
  if (audioFiltroCache.total < n) {
    memset(audioFiltroCache.match + audioFiltroCache.total, 0, (size_t)(n - audioFiltroCache.total));
    audioFiltroCache.total = n;
  }
  unsigned char *match = &audioFiltroCache.match[offset / sizeof *s];
  if (!*match) *match = (unsigned char)(1 + temAudioPreferidoSemCache(s, pref));
  return *match == 2;
}
static const char *ajudaFiltroAudio(void) {
  static char ajuda[512];
  const char *pref = idiomaFiltroAudio();
  snprintf(ajuda, sizeof ajuda, i18n(soDub
    ? "Idioma do filtro de áudio: %s. OK tira o filtro."
    : "Idioma do filtro de áudio: %s. OK liga o filtro."),
    pref[0] ? i18n(ling_nome(pref)) : i18n("Todos"));
  return ajuda;
}

// O TITULO DA LINHA, modo "Do Nuvio": o NOME DO CONTEUDO (dono, 02/10: "deixar
// as badges embaixo e o nome mesmo em cima — Silo Season 2 Episode 5; se fosse
// filme so o nome do filme"). Toda a qualidade fica nos logos embaixo. O nome
// vem de app.c (stream_folha_nome, junto de cada abertura da folha); temporada
// e episodio vem do ALVO DA LISTA ("tt...:2:5"), que e de que episodio estas
// fontes sao — e nao do episodio em foco no detalhe, que pode ser outro.
static char nomeFolha[160];
static int itemFolha = -1;
static char tituloItemFolha[160];
void stream_folha_item(int indice) {
  itemFolha = indice;
  const CatItem *c = indice >= 0 ? cat_item(indice) : NULL;
  snprintf(tituloItemFolha, sizeof tituloItemFolha, "%s", (c && c->titulo[0]) ? c->titulo : "");
  if (c && (pedidoVod != nv_tipo_vod(c->tipo) || canalFolha != nv_tipo_canal(c->tipo))) {
    // A retained list can outlive the last search's Live TV scope.
    stream_filtro_tipo(c->tipo);
    stream_folha_canal(nv_tipo_canal(c->tipo));
    stream_filtro_atualizar();
  }
}
static unsigned marcaFolha;
void stream_folha_marca(unsigned marca) { marcaFolha = marca; }
void stream_folha_nome(const char *nome) {
  snprintf(nomeFolha, sizeof nomeFolha, "%s", nome ? nome : "");
}
static int extrairEpDeTexto(const char *txt, int *outT, int *outE) {
  if (!txt || !txt[0]) return 0;
  for (const char *p = txt; *p; p++) {
    if (p > txt && ((*p >= '0' && *p <= '9') || (*p >= 'A' && *p <= 'Z') || (*p >= 'a' && *p <= 'z'))) {
      unsigned char prev = (unsigned char)p[-1];
      if ((prev >= '0' && prev <= '9') || (prev >= 'A' && prev <= 'Z') || (prev >= 'a' && prev <= 'z')) continue;
    }
    if ((*p == 'S' || *p == 's' || *p == 'T' || *p == 't') && p[1] >= '0' && p[1] <= '9') {
      const char *q = p + 1;
      int t = 0, e = 0, ok = 1;
      while (*q >= '0' && *q <= '9') {
        int d = *q - '0';
        if (t > 99999 || t > (INT_MAX - d) / 10) { ok = 0; break; }
        t = t * 10 + d; q++;
      }
      if (!ok) continue;
      if (*q == ':') q++;
      if ((*q == 'E' || *q == 'e') && q[1] >= '0' && q[1] <= '9') {
        q++;
        while (*q >= '0' && *q <= '9') {
          int d = *q - '0';
          if (e > 99999 || e > (INT_MAX - d) / 10) { ok = 0; break; }
          e = e * 10 + d; q++;
        }
        if (ok && t > 0 && e > 0) { *outT = t; *outE = e; return 1; }
      }
    }
  }
  return 0;
}

static int extrairEpAlvo(int *outT, int *outE) {
  const char *alvo = alvoLista[0] ? alvoLista : alvoPedido;
  const char *c1 = strchr(alvo, ':'), *c2 = c1 ? strchr(c1 + 1, ':') : NULL;
  if (c1 && c2 && atoi(c1 + 1) > 0 && atoi(c2 + 1) > 0) {
    *outT = atoi(c1 + 1); *outE = atoi(c2 + 1);
    return 1;
  }
  return 0;
}

// Duas partes: o NOME (grande) e o EPISODIO ("T1:E4"),
// desenhado ao lado do nome nos cartoes VOD. Filme e canal ficam so com o nome.
static void tituloConteudo(const Stream *s, char *nome, size_t tn, char *ep, size_t te) {
  const char *tit = nomeFolha[0] ? nomeFolha : tituloItemFolha;
  int t = 0, e = 0;
  ep[0] = 0;
  // Sem nome (canal, ou quem abriu a folha nao disse), o addon: e o que
  // sobra que diz de onde a linha vem.
  snprintf(nome, tn, "%s", tit[0] ? tit : s->provedor);
  if (!canalFolha) {
    if (extrairEpAlvo(&t, &e) ||
        extrairEpDeTexto(contexto, &t, &e) ||
        extrairEpDeTexto(s->arquivo, &t, &e) ||
        extrairEpDeTexto(s->rotulo, &t, &e)) {
      snprintf(ep, te, i18n("T%d:E%d"), t, e);
    }
  }
}

// PACOTE DE SELOS ATIVO: os filtros do pacote que casam com a fonte, ordem do
// pacote. Calculado uma vez por fonte (ver Stream.selosPacote); com o pacote
// "Do Nuvio" devolve 0 e a fileira usa a deteccao embutida. Se nenhum filtro
// casa tambem devolve 0: a fileira cai na deteccao embutida em vez de ficar
// vazia.
_Static_assert(SELOS_MAX_CASADOS == sizeof(((Stream *)0)->selosPacote) / sizeof(unsigned short),
               "Stream.selosPacote e SELOS_MAX_CASADOS tem de ter o mesmo tamanho");
// O CALCULO (fio de fundo): os filtros do pacote ativo contra os textos da fonte.
static void selosCalcular(Stream *s) {
  const char *campos[5];
  unsigned ver = selospacote_versao();
  campos[0] = s->arquivo; campos[1] = s->rotulo; campos[2] = s->descricao; campos[3] = s->provedor;
  s->nSelosPacote = (unsigned char)selospacote_casar(campos, 4, s->selosPacote, SELOS_MAX_CASADOS);
  // Fonte de servidor de midia (Plex/Jellyfin) sabe do Dolby Vision pela faixa
  // e nao pelo nome: se o texto nao o disse, entra a palavra e casa de novo.
  if (s->dolbyVision && selospacote_ativo() < 0) {
    int k, tem = 0;
    for (k = 0; k < (int)s->nSelosPacote; k++) {
      const SeloFiltro *f = selospacote_filtro(s->selosPacote[k]);
      if (f && (strstr(f->nome, "DV") || strstr(f->nome, "Dolby Vision"))) tem = 1;
    }
    if (!tem) {
      campos[4] = "Dolby Vision";
      s->nSelosPacote = (unsigned char)selospacote_casar(campos, 5, s->selosPacote, SELOS_MAX_CASADOS);
    }
  }
  s->selosPacoteVer = ver;
}
// FORA DA THREAD PRINCIPAL. Sao centenas de regex por fonte: feito aqui dentro,
// na chegada de cada addon, a pagina do titulo parava ~2 s por resposta (TCL,
// 05/10/2026: "[quadro] upd=1667.5" com 20 fontes, 2052 com 46).
// Copy one row at a time on the worker, under verTrava: copying every Stream
// on the UI thread paused arrivals and duplicated large URL/header payloads.
// Appends keep raw indices; replacement/pack changes cancel the old job.
// One heap scratch row keeps memory and worker stack use independent of k.
// Pending rows reserve space and only display the selected pack when ready.
typedef struct { unsigned ger, ver; int ini, k; Stream v[1]; } SelosLote;
static unsigned selosPedVer, selosPedGer;
static void *selosFio(void *u) {
  SelosLote *L = u;
  int i;
  for (i = 0; i < L->k; i++) {
    pthread_mutex_lock(&verTrava);
    int atual = L->ger == listaGeracao && L->ver == selospacote_versao() && L->ini + i < n;
    if (atual) L->v[0] = lista[L->ini + i];
    pthread_mutex_unlock(&verTrava);
    if (!atual) break;
    selosCalcular(&L->v[0]);
    // Publish each completed row: visible cards must not wait for a whole
    // large addon response. An older pack worker cannot overwrite new results.
    pthread_mutex_lock(&verTrava);
    atual = L->ger == listaGeracao && L->ver == selospacote_versao() && L->ini + i < n;
    if (atual && L->v[0].selosPacoteVer == L->ver) {
      Stream *d = &lista[L->ini + i];
      memcpy(d->selosPacote, L->v[0].selosPacote, sizeof d->selosPacote);
      d->nSelosPacote = L->v[0].nSelosPacote;
      d->selosPacoteVer = L->v[0].selosPacoteVer;
    }
    pthread_mutex_unlock(&verTrava);
    if (!atual) break;
  }
  free(L);
  return NULL;
}
// If no background job can start, complete an empty result rather than leave
// every card pending forever. Never substitute a different per-card style.
static void selosSemTrabalho(int ini, int qtd, unsigned ger, unsigned ver) {
  pthread_mutex_lock(&verTrava);
  if (ger == listaGeracao && ver == selospacote_versao())
    for (int i = ini; i < ini + qtd && i < n; i++)
      if (lista[i].selosPacoteVer != ver) {
        lista[i].nSelosPacote = 0;
        lista[i].selosPacoteVer = ver;
        scanInvalidar();   // #705
      }
  pthread_mutex_unlock(&verTrava);
}
static void selosAgendar(int ini, int qtd) {
  SelosLote *L;
  pthread_t fio;
  pthread_attr_t at;
  selosPedVer = selospacote_versao(); selosPedGer = listaGeracao;
  if (qtd <= 0 || ini < 0 || ini > n || qtd > n - ini) return;
  selospacote_colorido(ajustes_selos_coloridos());
  if (selospacote_ativo() < 0 && !selospacote_embutidos_ok()) return;
  selosPedVer = selospacote_versao();
  L = malloc(sizeof *L);
  if (!L) { selosSemTrabalho(ini, qtd, listaGeracao, selosPedVer); return; }
  L->ger = listaGeracao; L->ver = selosPedVer; L->ini = ini; L->k = qtd;
  pthread_attr_init(&at);
  pthread_attr_setdetachstate(&at, PTHREAD_CREATE_DETACHED);
  if (pthread_create(&fio, &at, selosFio, L)) {
    selosSemTrabalho(ini, qtd, L->ger, selosPedVer);
    free(L);
  }
  pthread_attr_destroy(&at);
}
// ready distinguishes a pending calculation from a completed empty match.
// Neither state substitutes unrelated badge artwork for the selected pack.
static int selosPacoteEstado(Stream *s, int *ready) {
  unsigned ver;
  int nSelos = 0, daLista;
  // O modo colorido vale para a lista inteira: ligar/desligar nos Ajustes
  // sobe a versao do pacote e a lista e recalculada (no fio) na proxima olhada.
  selospacote_colorido(ajustes_selos_coloridos());
  if (ready) *ready = 1;
  if (selospacote_ativo() < 0 && !selospacote_embutidos_ok()) return 0;
  if (ready) *ready = 0;
  ver = selospacote_versao();
  // verTrava: episode changed frees lista on the UI thread while this sheet
  // still draws. The pointer check and the walk have to see the same block.
  pthread_mutex_lock(&verTrava);
  daLista = s >= lista && s < lista + n;
  if (daLista && s->selosPacoteVer == ver) {
    nSelos = s->nSelosPacote;
    if (ready) *ready = 1;
  }
  else if (daLista && (selosPedVer != ver || selosPedGer != listaGeracao)) {
    pthread_mutex_unlock(&verTrava);
    selosAgendar(0, n);
    return 0;
  } else if (!daLista) {
    int j, found = 0;
    for (j = 0; j < n; j++)
      if (!strcmp(lista[j].url, s->url) && !strcmp(lista[j].rotulo, s->rotulo)) {
        found = 1;
        if (lista[j].selosPacoteVer != ver) continue;
        memcpy(s->selosPacote, lista[j].selosPacote, sizeof s->selosPacote);
        s->nSelosPacote = lista[j].nSelosPacote; s->selosPacoteVer = ver;
        nSelos = s->nSelosPacote;
        if (ready) *ready = 1;
        break;
      }
    if (!found && ready) *ready = 1;
  }
  pthread_mutex_unlock(&verTrava);
  return nSelos;
}
static int selosPacoteDa(Stream *s) { return selosPacoteEstado(s, NULL); }

// Quantos selos do pacote a FILEIRA desenha: com os pacotes embutidos a
// resolucao e o grupo da folha e nao entra nela (como em logosDa), e uma fonte
// so com a resolucao cai na linha de descricao como sempre caiu.
static int selosPacoteVisiveis(Stream *s) {
  int k, n = 0;
  if (!selosPacoteDa(s)) return 0;
  for (k = 0; k < (int)s->nSelosPacote; k++) {
    const SeloFiltro *f = selospacote_filtro(s->selosPacote[k]);
    if (f && !(f->arte != SELO_ARTE_PACOTE && f->resolucao)) n++;
  }
  return n;
}

// A fileira mostra TODOS os logos, inclusive o que tambem esta no titulo
// (dono, 02/10: "tem que colocar as badges do dolby vision tb" — o titulo e
// para ler, o logo e a marca que o olho reconhece de longe). Sai so a
// resolucao, que ja e o grupo.
//
// Os logos de audio COMBINADOS ("Dolby Atmos · Vision", "TrueHD · Vision",
// "Digital · Vision") trazem o Vision dentro, e badges_detectar NAO poe v-dv
// quando ha um deles. Numa fonte Dolby Vision a fileira mostra entao o logo
// do Vision sozinho e o audio sem o Vision, em vez de dizer Vision duas vezes.
static uint64_t logosDa(const Stream *s, uint64_t tira) {
  static const char *const COMB[][2] = {
    { "a-atmos-dv", "a-atmos" }, { "a-truehd-dv", "a-truehd" }, { "a-dd-dv", "a-ddp" },
  };
  uint64_t m = s->badges & ~(badges_bit("r-4k") | badges_bit("r-1080") | badges_bit("r-720") | badges_bit("r-sd"));
  (void)tira;
  if (s->dolbyVision || (m & (badges_bit("v-dv") | badges_bit("a-atmos-dv") |
                              badges_bit("a-truehd-dv") | badges_bit("a-dd-dv")))) {
    m |= badges_bit("v-dv");
    for (size_t k = 0; k < sizeof COMB / sizeof COMB[0]; k++)
      if (m & badges_bit(COMB[k][0])) m = (m & ~badges_bit(COMB[k][0])) | badges_bit(COMB[k][1]);
  }
  return m;
}
// A linha de arquivo existe quando ha arquivo, ou quando a descricao NAO foi
// usada no lugar da fileira de logos (linha sem selo e sem MP4). A altura da
// linha e o desenho perguntam aqui, senao a linha abre um vao vazio.
//
// Da descricao vale so a ULTIMA linha: formatadores como o AIOStreams poem
// tamanho e taxa em cima e o nome do arquivo no fim, e a linha inteira
// repetia os numeros que a coluna da direita ja mostra. Buffer estatico: so
// o fio principal chama, e cada chamador usa o texto antes da seguinte.
// AIOStreams templates podem tirar este prefixo de exibicao da descricao.
// Comparar o mesmo nome de arquivo sem mexer nos metadados de reproducao.
static const char *addonArquivoComparar(const char *nome) {
  if (!strncmp(nome, "[Cloud]", 7)) {
    nome += 7;
    while (*nome == ' ' || *nome == '\t') nome++;
  }
  return nome;
}
static const char *arquivoDescricaoDa(const Stream *s) {
  static char ult[2048];
  const char *p, *f;
  ult[0] = 0;
  for (p = s->descricao; *p; p = f + 1) {
    f = strchr(p, '\n');
    char l[2048];
    linhaLimpa(l, sizeof l, p, f ? (size_t)(f - p) : strlen(p));
    if (l[0]) snprintf(ult, sizeof ult, "%s", l);
    if (!f) break;
  }
  return ult;
}
// A linha final da descricao nem sempre e arquivo: formatadores tambem a
// usam para idiomas, tamanho ou grupo. Para deduplicar copias vale uma
// extensao de video explicita; sem ela e mais seguro manter as fontes
// separadas do que apagar fontes distintas pelo mesmo texto generico.
static int arquivoParecido(const char *linha) {
  static const char *const ext[] = {".mkv", ".mp4", ".m4v", ".avi", ".webm", ".m2ts", ".mov", ".wmv", ".ts", NULL};
  char b[2048]; size_t n = 0;
  for (; linha[n] && n + 1 < sizeof b; n++) b[n] = (char)tolower((unsigned char)linha[n]);
  b[n] = 0;
  for (int i = 0; ext[i]; i++) if (strstr(b, ext[i])) return 1;
  return 0;
}
static const char *arquivoDa(const Stream *s) {
  const char *ult;
  if (s->arquivo[0]) return s->arquivo;
  ult = arquivoDescricaoDa(s);
  return arquivoParecido(ult) ? ult : "";
}
static const char *arquivoExibicaoDa(const Stream *s) {
  if (s->arquivo[0]) return s->arquivo;
  if (!logosDa(s, 0) && !selosPacoteVisiveis((Stream *)s) && strcmp(containerDa(s), "MP4") && !idiomaSelosDa(s)) return "";
  return arquivoDescricaoDa(s);
}
// A fileira enxuta do Guia VOD nao desenha a descricao da fonte; nela a
// ultima linha continua sendo a unica pista do arquivo quando o addon nao
// manda behaviorHints.filename.
static const char *arquivoGuiaDa(const Stream *s) {
  return s->arquivo[0] ? s->arquivo : arquivoDescricaoDa(s);
}
// O nome que a linha em foco desenha. So some quando a fileira de logos ja
// mostra a descricao INTEIRA com ele (sem logo, selo, MP4, idioma nem aviso
// por cima; cabe sem reticencias). A largura e o txtW0 do desenho: coluna
// da direita (legenda ate 318 + 22, ou o GB) e o rotulo de qualidade. Altura
// e desenho perguntam aqui com a mesma largura aw.
static const char *arquivoVisivel(const Stream *s, float aw) {
  const char *arq = arquivoExibicaoDa(s), *cmp = addonArquivoComparar(s->arquivo);
  const char *id = idiomaSelosDa(s);
  if (!s->arquivo[0] || !cmp[0] || !strstr(s->descricao, cmp) || logosDa(s, 0) ||
      selosPacoteVisiveis((Stream *)s) || !strcmp(containerDa(s), "MP4") || s->naoVideo) return arq;
  char d[sizeof s->descricao], rs[16], fx[16], gb[24], pv[160]; int hd;
  legendaProvedor(s, pv, sizeof pv);
  float col = fminf(txt_largura(TXT_PG_FIM, pv), 318) + 22;
  if (formatarGBFonte(s, gb, sizeof gb)) {
    col = fmaxf(col, txt_largura(TXT_CW_TITULO, gb) + 6 + txt_largura(TXT_PG_FIM, "GB")); }
  rotuloQualidade(s, rs, sizeof rs, fx, sizeof fx, &hd);
  float idiomaW = id ? txt_largura(TXT_HERO_META, id) + 18 : 0;
  float w = aw - col - 28 - txt_largura(TXT_HERO_META, rs) -
            (fx[0] ? txt_largura(TXT_HERO_META, "·") + txt_largura(TXT_HERO_META, fx) : 0) - 44 - idiomaW;
  snprintf(d, sizeof d, "%s", s->descricao);
  for (char *p = d; *p; p++) if ((unsigned char)*p < 32) *p = ' ';
  int dw = txt_largura(TXT_PG_FIM, d);
  return dw > 0 && dw <= w ? "" : arq;
}
// Na folha desktop a descricao nunca aparece na linha, entao a deduplicacao
// da TV nao vale: o arquivo inteiro e sempre desenhado. Controles <32 viram
// espaco, como a TV faz na copia que desenha. Fora do desktop o nome e o
// arquivoVisivel de sempre — #if, nao folhaDesktop(), para o objeto da TV
// sair byte a byte igual.
#ifdef NV_DESKTOP_UI
static const char *arquivoFolha(const Stream *s, float aw) {
  (void)aw;
  static char d[2048];
  snprintf(d, sizeof d, "%s", arquivoExibicaoDa(s));
  for (char *p = d; *p; p++) if ((unsigned char)*p < 32) *p = ' ';
  return d;
}
#else
#define arquivoFolha(s, aw) arquivoVisivel((s), (aw))
#endif

// A linha de marca e so para o que esta tocando e para a escolha anterior.
// A fonte que o automatico tocaria ganha o selo "Melhor para esta TV" ao
// lado do titulo (melhorDaFolha), e nao mais uma linha "Escolha automatica".
static int melhorFolha = -1;   // stream_automatico() do quadro, posto antes de montar()
static int temMarca(int i, int automatica) {
  (void)automatica;
  // StreamFit (F03): a measured-heavy source carries its reason on the mark line.
  return i >= 0 && (i == atual || i == preferida || (i == melhorFolha && nFiltrados() > 1) ||
                    audioext_marcada(lista[i].url) ||
                    fitPesada(i) || lista[i].foraCache || (!canalFolha && stream_vod_falhou_ha(i) >= 0));
}
// Altura de uma linha: base, marca, e o nome do arquivo que abre por mola na
// linha em foco. Usa nOrdem como o indice que a linha vai receber.
static float linhaTextoLarg(void) {
#ifdef NV_DESKTOP_UI
  if (folhaDesktop() && !canaisFolha) return folhaDesktopRect().w - 132.0f;
#endif
  return FOLHA_W - FOLHA_PAD_E - FOLHA_PAD_D - 2 * FOLHA_TXT;
}

typedef struct { float titulo, completa, fechada; } AlturasCartaoAddon;

static AlturasCartaoAddon medirCartaoAddon(const char *titulo, const char *descricao, float w) {
  AlturasCartaoAddon a;
  a.titulo = txt_addon_altura(fonTv() ? TXT_V2_LN_B : TXT_CALLOUT, titulo, w - (fonTv() ? 190 : 340), 0);
  a.completa = txt_addon_altura(TXT_PG_FIM, descricao, w, 0);
  a.fechada = txt_addon_altura(TXT_PG_FIM, descricao, w, 2);
  return a;
}

// Memoria da folha: so alturas intrinsecas e uma chave textual exata.
// O indice limita a tabela, e o buffer compartilhado limita os textos retidos.
// Sem espaco, mede pela rotina normal. Fontes importadas tambem seguem por ela.
#define FOLHA_ALTURAS_MAX 512
#define FOLHA_ALTURAS_BYTES (96 * 1024)
typedef struct {
  AlturasCartaoAddon a;
  unsigned inicio, tituloBytes, espaco;
} AlturasCartaoEntrada;
static struct {
  AlturasCartaoEntrada fontes[FOLHA_ALTURAS_MAX];
  char textos[FOLHA_ALTURAS_BYTES];
  unsigned usados, geracao;
  float largura, escala;
  int familia, idioma, piso, desktop;
} folhaAlturasAddon;

static AlturasCartaoAddon alturasCartaoAddon(int i, float w) {
  TxtFamilia familia = txt_fonte_interface();
  if (i >= FOLHA_ALTURAS_MAX || familia < TXT_FAMILIA_INTER || familia >= TXT_FAMILIA_N)
    return medirCartaoAddon(lista[i].rotulo, lista[i].descricao, w);

  const float escala = gfx_escala();
  const int piso = escala < 1 && gfx_escala_ui() < 1;
  const int idioma = ajustes_idioma(), desktop = folhaDesktop() | fonTv() << 1;
  pthread_mutex_lock(&verTrava);
  const unsigned geracao = listaGeracao;
  if (folhaAlturasAddon.geracao != geracao || folhaAlturasAddon.largura != w ||
      folhaAlturasAddon.escala != escala || folhaAlturasAddon.piso != piso ||
      folhaAlturasAddon.familia != (int)familia || folhaAlturasAddon.idioma != idioma ||
      folhaAlturasAddon.desktop != desktop) {
    memset(folhaAlturasAddon.fontes, 0, sizeof folhaAlturasAddon.fontes);
    folhaAlturasAddon.usados = 0;
    folhaAlturasAddon.geracao = geracao;
    folhaAlturasAddon.largura = w;
    folhaAlturasAddon.escala = escala;
    folhaAlturasAddon.piso = piso;
    folhaAlturasAddon.familia = familia;
    folhaAlturasAddon.idioma = idioma;
    folhaAlturasAddon.desktop = desktop;
  }

  const Stream *s = &lista[i];
  AlturasCartaoEntrada *entrada = &folhaAlturasAddon.fontes[i];
  char *chave = folhaAlturasAddon.textos + entrada->inicio;
  AlturasCartaoAddon a;
  if (entrada->espaco && !strcmp(chave, s->rotulo) &&
      !strcmp(chave + entrada->tituloBytes, s->descricao)) {
    a = entrada->a;
    pthread_mutex_unlock(&verTrava);
    return a;
  }

  char titulo[sizeof s->rotulo], descricao[sizeof s->descricao];
  size_t tituloBytes = strlen(s->rotulo) + 1;
  size_t descricaoBytes = strlen(s->descricao) + 1;
  memcpy(titulo, s->rotulo, tituloBytes);
  memcpy(descricao, s->descricao, descricaoBytes);
  pthread_mutex_unlock(&verTrava);
  a = medirCartaoAddon(titulo, descricao, w);
  // Zero em texto nao vazio pode ser falha de composicao. Deixe tentar de novo.
  if ((*titulo && !a.titulo) || (*descricao && (!a.completa || !a.fechada)))
    return a;

  const size_t total = tituloBytes + descricaoBytes;
  if (total > entrada->espaco) {
    if (total > sizeof folhaAlturasAddon.textos - folhaAlturasAddon.usados)
      return a;
    entrada->inicio = folhaAlturasAddon.usados;
    entrada->espaco = total;
    folhaAlturasAddon.usados += total;
    chave = folhaAlturasAddon.textos + entrada->inicio;
  }
  memcpy(chave, titulo, tituloBytes);
  memcpy(chave + tituloBytes, descricao, descricaoBytes);
  entrada->tituloBytes = tituloBytes;
  entrada->a = a;
  return a;
}

static float fonTvAlturaAddon(int i, float abertura);
static float alturaLinha(int i, int automatica, float abertura) {
  if (fonTv()) return ajustes_fonte_texto_addon() ? fonTvAlturaAddon(i, abertura) : 72.0f + 116.0f * abertura;
  int mark=temMarca(i,automatica);
  if (modoVodCompacto()) return VOD_LINHA_H + (mark ? VOD_MARCA_H : 0.0f);
  if(folhaDesktop() && i!=atual && i!=preferida && !fitPesada(i) && !lista[i].foraCache && stream_vod_falhou_ha(i)<0) mark=0;
  float h = (folhaDesktop() ? 154.0f : FOLHA_LINHA_H) + (mark ? FOLHA_MARCA_H : 0);
  if (ajustes_fonte_texto_addon()) {
    float w = linhaTextoLarg();
    const Stream *s=&lista[i];
    // Fallback glyph heights must use the same font scale as the drawing pass.
    ESCALA_INI();
    AlturasCartaoAddon a = alturasCartaoAddon(i, w);
    ESCALA_FIM();
    float top = fmaxf(a.titulo + 8, 72);
    float full = a.completa;
    float closed = a.fechada;
    if (folhaDesktop()) {
      float desktopMark = (mark && (i==atual || i==preferida || fitPesada(i) || s->foraCache || stream_vod_falhou_ha(i)>=0))
                        ? FOLHA_MARCA_H : 0;
      h = 54 + desktopMark + top + full + FOLHA_ADDON_SELOS + 24 +
          (abertura > 0 ? FOLHA_FIT_H * fitLinhas(i) * abertura : 0);
    } else {
      h = 20 + FOLHA_ADDON_SELOS + top + closed + (full-closed)*abertura + 18 +
          (temMarca(i, automatica) ? FOLHA_MARCA_H : 0);
      if (h < 96) h = 96;
    }
  } else {
    // A linha da conexao abre com o foco mesmo sem nome de arquivo. O nome
    // agora quebra em varias linhas (UTF-8), entao a altura pergunta ao
    // layout — que reusa o cache do desenho, mesma largura tr-tx.
    float aw = linhaTextoLarg();
    float extra = (abertura>0 ? arquivoAltura(arquivoFolha(&lista[i],aw),aw) : 0) + FOLHA_FIT_H * fitLinhas(i);
    h += extra * abertura;
  }
  return h + linhasFaixas(&lista[i]) * FOLHA_FAIXA_H;
}
static void porLinha(int i, float *y, int automatica) {
  float abertura = grupo == 1 && nOrdem == foco ? abreFoco : nOrdem == linhaAnt ? abreAnt : 0;
  float h = alturaLinha(i, automatica, abertura);
  ordem[nOrdem] = i;
  linhaY[nOrdem] = *y;
  linhaH[nOrdem] = h;
  *y += h + FOLHA_LINHA_GAP;
  nOrdem++;
}
// Tamanho para ordenar: desconhecido (0) vai para o fim do grupo.
static long tamanhoOrdem(int i) { return lista[i].tamanhoMB > 0 ? lista[i].tamanhoMB : -1; }

// POR QUALIDADE (dono, 02/10): a fonte "Melhor para esta TV" e a PRIMEIRA linha,
// sozinha e sem cabecalho — o selo dela ja diz o que ela e —, e cada grupo
// vem do MAIOR arquivo para o menor. Tamanho e o que mais separa duas fontes
// do mesmo grupo de qualidade (Remux de 60 GB contra encode de 4 GB).
// "Do addon" (#400) preserva ORD sem aplicar esta organizacao.
static int *grupoTmp;
static int *grupoFitTmp;
static int grupoTmpCap;
static float dicaTorrentsAltura;
static float medirDicaTorrents(void) {
  char texto[1536];
  dicaTorrentsAltura = 0;
  if (filtro != -1 && nFiltrados() && dicaTorrents(texto, sizeof texto))
    dicaTorrentsAltura = 12 + txt_bloco(TXT_PG_FIM, texto, 110,110,108,0,0,
      FOLHA_W-FOLHA_PAD_E-FOLHA_PAD_D-2*FOLHA_TXT,28,0,0);
  return dicaTorrentsAltura;
}
static void montarBase(int automatica) {
  float y;
  int g, i, k, m = -1, nt;
  int needed = filtro == -1 ? ondever_n(alvoPedido) : n;
  serverSectionN = nServerGroups = 0;
  memset(secN, 0, sizeof secN);
  y = 0;
  int saved = !canalFolha && ajustes_fonte_manual() && preferida >= 0 && preferida < n &&
              passaFiltro(preferida) ? preferida : -1;
  if (ordemCap < needed) {
    int cap = needed + 32;
    int *o = realloc(ordem, cap * sizeof *o);
    if (o) ordem = o;
    float *a = realloc(linhaY, cap * sizeof *a);
    if (a) linhaY = a;
    float *b = realloc(linhaH, cap * sizeof *b);
    if (b) linhaH = b;
    if (!o || !a || !b) { nOrdem = 0; return; }
    ordemCap = cap;
  }
  if (filtro == -1) {
    memset(secN, 0, sizeof secN);
    nOrdem = needed;
    for (k = 0; k < needed; k++) {
      ordem[k] = -2-k; linhaY[k] = y; linhaH[k] = fonTv() ? 76.0f : FOLHA_LINHA_H;
      y += linhaH[k] + FOLHA_LINHA_GAP;
    }
    alturaTotal = y;
    return;
  }
  // #400/#402: ordem do addon, com negativas de cache conhecidas no fim.
  // Rebuilt only when the source data or settings change.
  if ((ordemDoAddon() || ajustes_fonte_ordem_addon()) && filtro != serversTab) {
    // A classificacao do StreamFit (avisos "Acima da conexao") e o
    // enriquecimento de canal (grupoRes -> stream_canal_enriquecer) continuam;
    // so a ordem e a do addon.
    fitAtualizar();
    memset(secN, 0, sizeof secN);
    nOrdem = 0;
    if (saved >= 0) porLinha(saved, &y, automatica);
    for (int fora = 0; fora < (ordemDoAddon() ? 1 : 2); fora++) for (k = 0; k < n; k++) {
      i = ORD(k);
      if (i == saved || !passaFiltro(i) || (!ordemDoAddon() && !!lista[i].foraCache != fora)) continue;
      (void)grupoRes(&lista[i]);
      porLinha(i, &y, automatica);
    }
    alturaTotal = y + medirDicaTorrents();
    return;
  }
  if (grupoTmpCap < n) {
    int *t = realloc(grupoTmp, (n + 32) * sizeof *t);
    int *f = realloc(grupoFitTmp, (n + 32) * sizeof *f);
    if (t) grupoTmp = t;
    if (f) grupoFitTmp = f;
    if (!t || !f) { nOrdem = 0; return; }
    grupoTmpCap = n + 32;
  }
  fitAtualizar();
  nOrdem = 0;
  // FONTES DO SERVIDOR PRIMEIRO, na sua secao: a copia de casa ganha da
  // melhor fonte de addon, que so e promovida entre as demais.
  for (k = 0; k < n; k++) { i = ORD(k); if (ehServidor(&lista[i]) && passaFiltro(i)) serverSectionN++; }
  if (serverSectionN) {
    for (k = 0; k < n; k++) {
      i = ORD(k);
      if (!ehServidor(&lista[i]) || !passaFiltro(i)) continue;
      int seen = 0;
      for (int q = 0; q < k; q++) {
        int previous = ORD(q);
        if (ehServidor(&lista[previous]) && passaFiltro(previous) &&
            !strcmp(lista[previous].provedor, lista[i].provedor)) { seen = 1; break; }
      }
      if (seen) continue;
      int group = nServerGroups < 32 ? nServerGroups++ : -1;
      if (group >= 0) {
        serverGroupIndex[group] = i; serverGroupY[group] = y; serverGroupN[group] = 0;
        y += FOLHA_SEC_H;
      }
      for (int q = k; q < n; q++) {
        int copy = ORD(q);
        if (ehServidor(&lista[copy]) && passaFiltro(copy) &&
            !strcmp(lista[copy].provedor, lista[i].provedor)) {
          porLinha(copy, &y, automatica);
          if (group >= 0) serverGroupN[group]++;
        }
      }
      y += FOLHA_SEC_GAP;
    }
  }
  // Folha do VOD (BUAiF): a escolha anterior e a melhor para a TV abrem o
  // PROPRIO grupo de qualidade, sob o cabecalho dele, e nao numa linha solta
  // acima de todos (a prancha mostra "Sua escolha anterior" no 4K e
  // "Melhor para esta TV" no 1080p).
  int mGrupo = -1;
  if (modoVodCompacto()) {
    if (saved >= 0 && !ehServidor(&lista[saved])) m = saved;
    else if (melhorFolha >= 0 && melhorFolha < n && !ehServidor(&lista[melhorFolha]) && !lista[melhorFolha].foraCache &&
             passaFiltro(melhorFolha) && nFiltrados() > 1 &&
             (melhorFolha >= fitN || fitClasses[melhorFolha] != SF_PESADA)) m = melhorFolha;
    if (m >= 0) mGrupo = grupoRes(&lista[m]);
  } else if (saved >= 0 && !ehServidor(&lista[saved])) {
    m = saved;
    porLinha(m, &y, automatica);
    y += FOLHA_SEC_GAP - FOLHA_LINHA_GAP;
  } else if (!folhaDesktop() && melhorFolha >= 0 && melhorFolha < n && !ehServidor(&lista[melhorFolha]) && !lista[melhorFolha].foraCache && passaFiltro(melhorFolha) && nFiltrados() > 1 &&
      (melhorFolha >= fitN || fitClasses[melhorFolha] != SF_PESADA)) {
    m = melhorFolha;
    porLinha(m, &y, automatica);
    y += FOLHA_SEC_GAP - FOLHA_LINHA_GAP;
  }
  for (g = 0; g < FOLHA_GRUPOS; g++) {
    secN[g] = 0;
    nt = 0;
    if (g == mGrupo) grupoTmp[nt++] = m;
    // Na ordem dos addons (ORD), nao na de chegada: a lista enche addon a
    // addon (#221) e o empate de tamanho fica com a ordem do addon.
    for (k = 0; k < n; k++) {
      i = ORD(k);
      if (i != m && !ehServidor(&lista[i]) && !lista[i].foraCache && passaFiltro(i) && grupoRes(&lista[i]) == g) grupoTmp[nt++] = i;
    }
    // Insercao estavel: em tamanho igual vale a ordem do addon.
    for (k = g == mGrupo ? 2 : 1; k < nt; k++) {
      int v = grupoTmp[k], j = k - 1;
      while (j >= (g == mGrupo ? 1 : 0) && tamanhoOrdem(grupoTmp[j]) < tamanhoOrdem(v)) { grupoTmp[j + 1] = grupoTmp[j]; j--; }
      grupoTmp[j + 1] = v;
    }
    // Preserve the approved quality groups and descending-size base order.
    // Only measured-heavy sources move back within their own group.
    if (g == mGrupo) { if (nt > 1) streamfit_particionar(grupoTmp + 1, nt - 1, fitClasses, fitN, grupoFitTmp); }
    else streamfit_particionar(grupoTmp, nt, fitClasses, fitN, grupoFitTmp);
    // #205 (sobre o #402): "fora do cache" no fim DO PROPRIO grupo, em vez de
    // despejadas depois de todos os grupos sem cabecalho nenhum em cima — a
    // secao do grupo as abriga, na ordem do addon.
    for (k = 0; k < n; k++) {
      i = ORD(k);
      if (i != m && !ehServidor(&lista[i]) && lista[i].foraCache && passaFiltro(i) && grupoRes(&lista[i]) == g) grupoTmp[nt++] = i;
    }
    if (!nt) continue;
    if (nOrdem) y += FOLHA_SEC_GAP;
    secY[g] = y;
    y += FOLHA_SEC_H;
    secN[g] = nt;
    for (k = 0; k < nt; k++) porLinha(grupoTmp[k], &y, automatica);
  }
  alturaTotal = y + medirDicaTorrents();
}
// AUDIO-LANGUAGE DIAGNOSTICS (#611): bounded counters, no source names,
// URLs or preference text. Each source has missing evidence, a mismatch or a
// match (see evidenciaAudio). A match may also be hidden by saved source
// rules, Only MP4, In cache or the selected addon tab; these reasons overlap
// and each is counted on its own; a TV-incompatible match is only missing
// from match_visible. Counted per snapshot, never per draw.
enum { AUD_TOTAL, AUD_SEM, AUD_DIFERE, AUD_CASA, AUD_VISIVEL,
       AUD_REGRAS, AUD_MP4, AUD_CACHE, AUD_ADDON, AUD_N };
static int audioDiag[AUD_N], audioDiagLog[AUD_N], audioDiagEmitido;
static void audioDiagEmitir(void) {
  static const char *const nomes[AUD_N] = {"sources", "missing", "mismatch", "match",
    "match_visible", "hidden_rules", "hidden_mp4", "hidden_cache", "hidden_addon"};
  if (!audioDiag[AUD_TOTAL]) return;
  printf("[fonte] audio-lang chip=%d", soDub ? 1 : 0);
  for (int k = 0; k < AUD_N; k++) printf(" %s=%d", nomes[k], audioDiag[k]);
  putchar('\n');
  memcpy(audioDiagLog, audioDiag, sizeof audioDiag);
  audioDiagEmitido = 1;
}
static void audioDiagContar(int i, const char *pref, int permitida, int visivel) {
  const Stream *s = &lista[i];
  int e = evidenciaAudio(s, pref);
  audioDiag[AUD_TOTAL]++;
  audioDiag[e < 0 ? AUD_SEM : e ? AUD_CASA : AUD_DIFERE]++;
  if (e <= 0) return;
  int addon = filtro > 0 && filtro < nProvedores && !doProvedor(s, filtro);
  audioDiag[AUD_REGRAS] += !permitida;
  audioDiag[AUD_MP4] += !s->filtro.naoVod && soMp4 && !s->mp4;
  audioDiag[AUD_CACHE] += !s->filtro.naoVod && soCache && !ehServidor(s) && !cacheConfirmado(s);
  audioDiag[AUD_ADDON] += addon;
  audioDiag[AUD_VISIVEL] += visivel && !addon;
}
// Fixed-size settings snapshot: checking it never walks the source list.
// #705: varredura incremental de filtros. A lista so cresce no fim e cada
// chegada bumpa folhaRevisao — a varredura reavaliava TODAS as linhas por
// lote, e encher N fontes custava O(n^2). As linhas [0, scanValidoAte) ja
// avaliadas sao reutilizadas; so as novas passam pelos predicados. Qualquer
// outro bump de folhaRevisao (mutacao in-place, configuracao, tela, decodificador)
// zera scanValidoAte — rescan completo, igual a antes — porque toda mutacao
// visivel ja bumpa a revisao para ser desenhada. Os dois pontos de escrita
// sem bump imediato (tsContinuo, selosPacote) tambem resetam por seguranca.
// Linhas com irmaos de copia dependem das outras no teste de dedup e nunca
// sao cacheadas.
// #705: epoca e validade numa unica palavra atomica — qualquer invalidacao bate a epoca,
// tornando a validade velha irreconhecivel sem precisar zera-la. A publicacao so vinga
// por compare-exchange se nenhuma invalidacao chegou no meio da varredura: nao ha janela
// entre conferir a epoca e publicar, nem com o fio de debrid/selos escrevendo concorrente.
static _Atomic unsigned long long scanSelo;
static unsigned long long scanSeloPublicado;
static void scanInvalidar(void) { atomic_fetch_add(&scanSelo, 1ULL << 32); }
static int scanValidadeLida(void) {
  unsigned long long s = atomic_load(&scanSelo);
  return s == scanSeloPublicado ? (int)(s & 0xffffffffu) : 0;
}
static unsigned char *scanBloco;  // dono unico dos quatro arrays abaixo
static unsigned char *scanPassa, *scanByFarol, *scanByCfg;
static unsigned *scanEm;          // bitmask: bit 0 = passaFiltroEm(0), bit p = passaFiltroEm(p)
static int scanCap;

static int scanReservar(int total) {
  if (total <= scanCap) return 1;
  // Bloco unico, troca transacional: ou o cache inteiro cresce junto, ou nada
  // muda — realloc parcial nunca deixa os quatro ponteiros em estados mistos.
  int cap = total + 64;
  size_t alinhar = (size_t)cap * sizeof(unsigned);
  size_t tam = alinhar + (size_t)cap * 3;
  unsigned char *bloco = malloc(tam);
  if (!bloco) return 0;
  unsigned *em = (unsigned *)bloco;
  unsigned char *pa = bloco + alinhar, *bf = pa + cap, *bc = bf + cap;
  if (scanBloco) {
    memcpy(em, scanEm, (size_t)scanCap * sizeof *em);
    memcpy(pa, scanPassa, scanCap); memcpy(bf, scanByFarol, scanCap); memcpy(bc, scanByCfg, scanCap);
    free(scanBloco);
  }
  scanBloco = bloco;
  scanPassa = pa; scanByFarol = bf; scanByCfg = bc; scanEm = em;
  scanCap = cap;
  return 1;
}

// UM QUADRO CONFERE A CHAVE UMA VEZ. Desenhar a folha pergunta por folhaDados
// ~90 vezes (cada botao do cabecalho, cada marca de linha), e a chave completa
// custa ~7 kB de copia mais as travas de addons, regras e memoria: MEDIDO na TCL
// (23/12/2026) com 20 fontes, a folha parada ficava em 50-55 fps com o fio
// principal cheio. Dentro de um passo ou de um desenho so se confere o que o
// proprio quadro pode mudar; ajuste, regra e escolha salva entram no seguinte.
static int folhaTrecho, folhaConferida;
static int folhaRapida[17];
static void folhaTrechoAbrir(void) { if (!folhaTrecho++) folhaConferida = 0; }
static void folhaTrechoFechar(void) { folhaTrecho--; }
static void folhaRapidaLer(int *v) {
  const int a[] = {(int)atomic_load(&folhaRevisao), (int)listaGeracao, (int)addons_parcial_rev(),
    n, filtro, soMp4, soCache, soDub, atual, preferida, canalFolha, pedidoVod, fitN,
    filtroServidor, incompatRevelada, filtroRevelado, (int)fontepref_revisao()};
  _Static_assert(sizeof a == sizeof folhaRapida, "chave curta da folha");
  memcpy(v, a, sizeof a);
}
static void folhaConferir(void);
static void folhaDados(void) {
  if (folhaTrecho && folhaConferida) {
    int v[17];
    folhaRapidaLer(v);
    if (!memcmp(v, folhaRapida, sizeof v)) return;
  }
  folhaConferir();
  if (folhaTrecho) { folhaRapidaLer(folhaRapida); folhaConferida = 1; }
}
static void folhaConferir(void) {
  static int busy, valid;
  static struct FolhaChave {
    unsigned revisao, regras, mortas, memoria, abas;
    int valores[37];
    char audio[96], qualidade[32];
    FonteFalhaConfig falhas;
    int decoder[8];
  } anterior;
  if (busy) return;
  FonteFiltroConfig tfTmp;
  int farolAtivo = farolacao_fonte_filtro_temporario ? farolacao_fonte_filtro_temporario(&tfTmp) : 0;
  int qAddons = quarentenaContar();
  struct FolhaChave key = {0};
  key.revisao = atomic_load(&folhaRevisao);
  key.regras = fonteregra_versao();
  key.mortas = fontesmortas_versao();
  key.memoria = fontepref_revisao();
  // Addon/plugin que terminou sem fontes ou falhou nao publica Chegada:
  // sem esta chave a aba dele ficava "…"/"Buscando…" para sempre.
  key.abas = addons_parcial_rev();
  memcpy(key.decoder, decoder4k, sizeof decoder4k);
  memcpy(key.decoder + 4, decoderFalhaAltura, sizeof decoderFalhaAltura);
  int v[] = {n, (int)listaGeracao, filtro, soMp4, soCache, soDub, atual, preferida,
    canalFolha, pedidoVod, ajustes_fonte_texto_addon(), ajustes_fonte_ordem_addon(),
    ajustes_fonte_prioridade(), ajustes_fonte_primeira(), ajustes_fonte_hdr(),
    ajustes_fonte_idioma_audio(), ajustes_fonte_manual(), ajustes_fonte_escopo(),
    ajustes_fonte_regex_modo(), ajustes_fonte_usar_outros(), ajustes_fonte_ordem_uso(),
    ajustes_dolby_vision(), ajustes_dv_mkv(), ajustes_dolby_atmos(),
    ajustes_tamanho_min_gb(), ajustes_tamanho_max_gb(), ajustes_idioma(),
    ondever_n(alvoPedido), fitN, filtroServidor, incompatRevelada | incompatLiberadas << 1,
    ajustes_fonte_ocultar(0), ajustes_fonte_ocultar(1), ajustes_fonte_ocultar(2),
    farolAtivo, qAddons, filtroRevelado};
  memcpy(key.valores, v, sizeof v);
  snprintf(key.audio, sizeof key.audio, "%s", idiomaFiltroAudio());
  snprintf(key.qualidade, sizeof key.qualidade, "%s", ajustes_qualidade());
  fontefalha_config(&key.falhas);
  if (valid && !memcmp(&key, &anterior, sizeof key)) return;
  busy = 1;
  {
    // #705: filtros/chips/tela nao bumpam folhaRevisao — entram so pela chave.
    // Qualquer mudanca que nao seja a chegada (revisao e n crescendo) invalida
    // a varredura incremental inteira, como antes.
    struct FolhaChave kA = key, kB = anterior;
    kA.revisao = kB.revisao = 0;
    kA.valores[0] = kB.valores[0] = 0;   // n cresce a cada chegada; nao invalida
    if (!valid || memcmp(&kA, &kB, sizeof kA)) scanInvalidar();
  }
  atualizarProvedores();
  memset(folhaContagens, 0, sizeof folhaContagens);
  memset(audioDiag, 0, sizeof audioDiag);
  folhaOcultos = 0;
  folhaFiltrosCfgOcultos = 0;
  folhaFarolOcultos = 0;
  folhaQuarentenaAddons = qAddons;
  const char *pref = idiomaFiltroAudio();
  int scanOk = scanReservar(n) && nProvedores <= 31;
  if (scanValidadeLida() > n) scanInvalidar();
  const unsigned long long selo0 = atomic_load(&scanSelo);
  const unsigned ep0 = (unsigned)(selo0 >> 32);
  const int scanValidoAte = scanValidadeLida();
  for (int i = 0; i < n; i++) {
    int byFarol, byCfg, passa;
    unsigned em = 0;
    if (scanOk && i < scanValidoAte && vt_copia_rep(i) == i) {
      byFarol = scanByFarol[i]; byCfg = scanByCfg[i]; passa = scanPassa[i]; em = scanEm[i];
    } else {
      byFarol = farolFiltroOcultaStream(&lista[i]);
      byCfg = !byFarol && filtroCfgOcultaStream(&lista[i]);
      passa = passaChips(i);
      if (passa) {
        if (passaFiltroEm(0, i)) em |= 1u;
        for (int p = 1; p < nProvedores && p < 31; p++)
          if (doProvedor(&lista[i], p) && passaFiltroEm(p, i)) { em |= 1u << p; break; }
      }
      if (scanOk) {
        scanByFarol[i] = byFarol; scanByCfg[i] = byCfg; scanPassa[i] = passa; scanEm[i] = em;
      }
    }
    if (byFarol) folhaFarolOcultos++;
    else if (byCfg) folhaFiltrosCfgOcultos++;
    if (pref[0]) audioDiagContar(i, pref, canalFolha || filtroDaListaPermite(&lista[i]), passa);
    if (passa) {
      if (em & 1u) folhaContagens[0]++;
      for (int p = 1; p < nProvedores; p++)
        if (doProvedor(&lista[i], p)) {
          if (filtroServidor < 0 || (em & (1u << p))) folhaContagens[p]++;
          break;
        }
    } else if ((canalFolha || filtroDaListaPermite(&lista[i])) && !chipsOk(i) &&
        (filtro <= 0 || filtro >= nProvedores || doProvedor(&lista[i], filtro))) folhaOcultos++;
  }
  if (scanOk) {
    unsigned long long s = atomic_load(&scanSelo);
    while ((unsigned)(s >> 32) == ep0) {
      unsigned long long quer = ((unsigned long long)ep0 << 32) | (unsigned)n;
      if (atomic_compare_exchange_weak(&scanSelo, &s, quer)) { scanSeloPublicado = quer; break; }
    }
  }
  folhaBloqueada = !filtroRevelado && stream_filtro_bloqueou();
  folhaVisiveis = filtrosVisiveisCalcular();
  folhaAuto = automaticoDaFolhaModoCalcular();
  if (memcmp(audioDiag, audioDiagLog, sizeof audioDiag)) audioDiagEmitir();
  key.valores[2] = filtro; // Provider arrivals can move the selected tab.
  anterior = key; valid = 1; folhaDadosVersao++;
  busy = 0;
}

// Closed-row prefix positions stay fixed. Only the focused and closing rows
// contribute animated offsets; no prefix array is rewritten during motion.
static float expansaoFoco, expansaoAnt;
static float linhaAltura(int row) {
  return linhaH[row] + (grupo == 1 && row == foco ? expansaoFoco : row == linhaAnt ? expansaoAnt : 0);
}
static float linhaTopo(int row) {
  return linhaY[row] + (grupo == 1 && foco < row ? expansaoFoco : 0) +
         (linhaAnt >= 0 && linhaAnt < row && !(grupo == 1 && linhaAnt == foco) ? expansaoAnt : 0);
}
static float secTopo(int g) {
  return secY[g] + (grupo == 1 && foco < nOrdem && linhaY[foco] < secY[g] ? expansaoFoco : 0) +
    (linhaAnt >= 0 && linhaAnt < nOrdem && linhaY[linhaAnt] < secY[g] &&
      !(grupo == 1 && linhaAnt == foco) ? expansaoAnt : 0);
}
static int primeiraVisivel(float y) {
  int lo = 0, hi = nOrdem;
  while (lo < hi) {
    int mid = lo + (hi-lo)/2;
    if (linhaTopo(mid) + linhaAltura(mid) < y) lo = mid+1;
    else hi = mid;
  }
  return lo;
}
static float expansaoLinha(int row, float abertura, int automatica) {
  if (row < 0 || row >= nOrdem || ordem[row] < 0) return 0;
  return alturaLinha(ordem[row], automatica, abertura) - linhaH[row];
}
static void montarCache(int automatica) {
  static unsigned versao;
  static float base;
  folhaDados();
  if (versao != folhaDadosVersao) {
    int oldGrupo = grupo, oldAnt = linhaAnt;
    grupo = 0; linhaAnt = -1;
    melhorFolha = folhaAuto;
    montarBase(automatica);
    grupo = oldGrupo; linhaAnt = oldAnt;
    base = alturaTotal;
    versao = folhaDadosVersao;
  }
  expansaoFoco = grupo == 1 ? expansaoLinha(foco, abreFoco, automatica) : 0;
  expansaoAnt = linhaAnt != (grupo == 1 ? foco : -1) ? expansaoLinha(linhaAnt, abreAnt, automatica) : 0;
  alturaTotal = base + expansaoFoco + expansaoAnt;
}

static int filtrado(int linha) {
  return linha >= 0 && linha < nOrdem ? ordem[linha] : -1;
}
static int linhaDe(int indice) {
  for (int r = 0; r < nOrdem; r++) if (ordem[r] == indice) return r;
  return -1;
}
// A fonte em foco segue seu indice; se dobrar, o OK vai para a mesma copia.
static void montar(int automatica) {
  int alvo = grupo == 1 ? (focoFixo >= 0 ? focoFixo : filtrado(foco)) : -1;
  montarCache(automatica);
  if (alvo >= 0) {
    int r = linhaDe(alvo);
    if (r >= 0) foco = r;
  }
}
static int folhaIlha(void) {
  if (modoSalaF10() || folhaNaSala()) return 0;
  return !folhaDesktop() && player_aberto() && !ajustes_folha_classica();
}
// F11-13..16: uma unica folha na ancora do relogio, inclusive nas subpaginas.
#define FONTES_F11_Y (31.0f + folhaF10Y())
#define FONTES_F11_PE 75.0f
static float alturaFontesF11(void);
// SEM LISTA (buscando, filtros que escondem tudo, erro): a folha encolhe para o
// cabecalho e um bloco central com icone, frase e a acao principal.
#define FONTES_F11_VAZIO_H 470.0f
enum { FV_NAO = 0, FV_BUSCANDO, FV_FILTRO, FV_SEM };
static int vazioF11(void) {
  if (!modoFontesF11() || filtro == -1 || nFiltrados()) return FV_NAO;
  if (addons_estado() == ADD_BUSCANDO || (filtro > 0 && provEstado[filtro] == ADDON_ABA_BUSCANDO)) return FV_BUSCANDO;
  if (n > 0 && (folhaBloqueada || chipsOcultos(NULL, 0) || (incompatContar() > 0 && !incompatRevelada))) return FV_FILTRO;
  return FV_SEM;
}
static const char *fraseFolhaVazia(char *frase, size_t cap, int *voltar);
static const char *vazioF11Botao(int v, int voltar) {
  if (v == FV_SEM) return voltar ? "Voltar" : "Recarregar";
  return v == FV_FILTRO ? "Mostrar todas" : NULL;
}
static void mostrarTodas(void) {
  filtroRevelado = 1;
  if (incompatContar()) incompatRevelada = 1;
  atomic_fetch_add(&folhaRevisao, 1);
  scanInvalidar();   // #705: mutacao/configuracao invalida a varredura incremental
  soMp4 = soCache = soDub = 0;
  rolagem = 0; velRol = 0; grupo = 1; foco = 0;
}
static int vazioF11Acao(void) {
  int v = vazioF11();
  if (v == FV_FILTRO) mostrarTodas();
  else if (v == FV_SEM) {
    // A busca pode terminar entre o desenho e o OK. Consulte a mesma
    // orientação atual sem guardar o rótulo nem disparar nova busca.
    int voltar;
    fraseFolhaVazia(NULL, 0, &voltar);
    if (voltar) aberta = 0;
    else recarregar = 1;
  }
  return v != FV_NAO;
}
static float folhaIlhaH(void) {
  if (modoFontesF11()) return alturaFontesF11() - FOLHA_ILHA_CAB;
  return NV_TELA_H - FOLHA_ILHA_Y - FOLHA_ILHA_CAB - FOLHA_ILHA_BASE;
}
static void folhaGeometria(void) {
  folhaSala = alturaSalaAtual();
  if (modoSalaF10()) {
    const float dy = folhaF10Y(), dh = folhaF10H();
    float footerY = 31.0f + dy + 1001.0f + dh - 78.0f;
    float roomH = fmaxf(0.0f, folhaSala - 16.0f);
    folhaDica = 0.0f;
    // VOD (BUAiF k85vF): a lista de 698 px comeca 14 abaixo dos controles (y 245).
    folhaOY = (modoVodGuia() ? 245.0f : 238.0f) + dy - (FOLHA_ABAS_Y + FOLHA_ABAS_H + 24.0f + folhaSala);
    folhaBase = modoVodGuia() ? 245.0f + dy + 698.0f + dh : footerY - 14.0f - roomH - 14.0f;
    return;
  }
  if (fonTv()) {
    folhaDica = 0;
    folhaOY = 235.0f + folhaF10Y() - (FOLHA_ABAS_Y + FOLHA_ABAS_H + 24.0f + folhaSala);
    folhaBase = NV_TELA_H - FOLHA_ILHA_BASE - 60.0f - folhaSala;
    return;
  }
  if (modoFolhaVod()) {
    int vazio = vazioF11() != FV_NAO;
    float footerY = vazio ? FONTES_F11_Y + FONTES_F11_VAZIO_H - 18.0f
                  : (filtro == -1 ? FONTES_F11_Y + 565.0f : NV_TELA_H - FOLHA_ILHA_BASE) - FONTES_F11_PE;
    float notaH = vazio ? 0.0f : filtro == -1 ? 36.0f : temServidor() ? 42.0f : 0.0f;
    folhaDica = 0.0f;
    folhaOY = 245.0f + folhaF10Y() - (FOLHA_ABAS_Y + FOLHA_ABAS_H + 24.0f + folhaSala);
    folhaBase = footerY - 14.0f - notaH;
    return;
  }
  if (modoPlayerF11()) {
    folhaDica = 0;
    folhaOY = 245.0f + folhaF10Y() - (FOLHA_ABAS_Y + FOLHA_ABAS_H + 24.0f + folhaSala);
    folhaBase = NV_TELA_H - FOLHA_ILHA_BASE - 89.0f;
    return;
  }
  if (folhaDesktop() && !canaisFolha) {
#ifdef NV_DESKTOP_UI
    GfxRect panel=folhaDesktopRect();
    folhaOY = panel.y + 282.0f - (FOLHA_ABAS_Y + FOLHA_ABAS_H + 24.0f);
    folhaBase = panel.y + panel.h - 136.0f;
#endif
  } else if (folhaRelogio) {
    // Island body (ilha_corpo): its top strip is the clock, the list starts below.
    folhaOY = NV_ILHA_Y + NV_ILHA_H + FOLHA_ILHA_PAD - 74.0f;
    folhaBase = NV_TELA_H - FOLHA_ILHA_BASE - 16.0f;
  } else if (folhaIlha()) {
    folhaOY = FOLHA_ILHA_Y + FOLHA_ILHA_CAB + FOLHA_ILHA_PAD - 74.0f;
    folhaBase = NV_TELA_H - FOLHA_ILHA_BASE - 16.0f;
  } else {
    folhaOY = folhaFone() ? NV_TELA_H * .14f - FOLHA_MARGEM : FOLHA_MARGEM - 40.0f;
    folhaBase = NV_TELA_H - (folhaFone() ? 16.0f : FOLHA_MARGEM + 16.0f);
  }
  if (temServidor()) folhaBase -= FOLHA_SRV_PE;
  const char *dica = canaisFolha?NULL:fraseDicaChips();
#ifdef NV_DESKTOP_UI
  float dicaW = folhaDesktop() ? (folhaDesktopRect().w - 84.0f) : (FOLHA_W - FOLHA_PAD_E - FOLHA_PAD_D + 4.0f - 48.0f);
#else
  float dicaW = FOLHA_W - FOLHA_PAD_E - FOLHA_PAD_D + 4.0f - 48.0f;
#endif
  folhaDica = dica ? 18.0f + txt_bloco(TXT_HERO_META, dica, 255,255,255, 0,0,
      dicaW, 28.0f, 0, 0) : 0.0f;
}
static float areaLista(void) { return folhaBase - FOLHA_TOPO; }
// Onde a linha comeca; a primeira de um grupo comeca no cabecalho dele.
static float vodLinhaInicio(int row) {
  float top = linhaTopo(row);
  for (int g = 0; g < FOLHA_GRUPOS; g++)
    if (secN[g] && secTopo(g) + FOLHA_SEC_H == top) return secTopo(g);
  return top;
}
static float vodLinhaPresenca(int row) {
  return row < 0 || row >= VOD_BORDA_MAX || !vodBordaPronta ? 1.0f : anim_suave(vodBorda[row]);
}
static float alvoRolagem(void);
// `solta`: a rolagem segue o dedo e nao tem linha de parada; nada apaga.
static void vodBordasAtualizar(float dt, int solta) {
  float area = areaLista(), alvo = solta ? 0.0f : alvoRolagem();
  for (int row = 0; row < nOrdem && row < VOD_BORDA_MAX; row++) {
    float top = linhaTopo(row);
    int cabe = solta || (grupo == 1 && row == foco) ||
               (top >= alvo - .5f && top + linhaAltura(row) <= alvo + area + .5f);
    vodBorda[row] = !vodBordaPronta || ajustes_animacoes_reduzidas() ? cabe
                  : anim_rampa(vodBorda[row], cabe, dt, 160.0f);
  }
  vodBordaPronta = 1;
}
// A linha em foco no meio da area; a primeira de um grupo leva o cabecalho
// junto, senao subir ate ela deixaria "4K" escondido acima da borda.
static float alvoRolagem(void) {
  float area = areaLista(), alvo, max;
  if (grupo != 1 || foco >= nOrdem) return rolagem;
  float height=linhaAltura(foco);
  if (modoVodCompacto()) {
    // A prancha (V-19) abre no topo com o foco a vista: a lista so anda o que
    // falta para a linha em foco (com o cabecalho do grupo, se for a primeira).
    float top = linhaTopo(foco), bot = top + height;
    for (int g = 0; g < FOLHA_GRUPOS; g++)
      if (secN[g] && secTopo(g) + FOLHA_SEC_H == top) top = secTopo(g);
    alvo = vodRolAlvo;
    if (bot > alvo + area) alvo = bot - area;
    if (top < alvo) alvo = top;
    max = alturaTotal - area;
    if (alvo > max) alvo = max;
    if (alvo < 0) alvo = 0;
    // A lista para sempre numa linha inteira (ou no cabecalho do grupo dela).
    for (int row = primeiraVisivel(alvo); alvo > 0 && row <= foco; row++) {
      float inicio = vodLinhaInicio(row);
      if (inicio >= alvo - .5f) { alvo = inicio; break; }
    }
    return vodRolAlvo = alvo;
  }
  if (ajustes_fonte_texto_addon() && height>area)
    alvo=linhaTopo(foco)+fminf(addonRol,height-area);
  else alvo = linhaTopo(foco) - (area - height) * .5f;
  for (int g = 0; g < FOLHA_GRUPOS; g++)
    if ((!ajustes_fonte_texto_addon() || height<=area) && secN[g] &&
        secTopo(g) + FOLHA_SEC_H == linhaTopo(foco) && alvo > secTopo(g)) alvo = secTopo(g);
  max = alturaTotal - area + 40.0f;
  if (alvo > max) alvo = max;
  if (alvo < 0) alvo = 0;
  return alvo;
}

// O foco do cabecalho e do seletor de addon segue o botao primario do app:
// fill accent limpo e halo macio atras do alvo. A LINHA nao usa este foco —
// la a superficie clara com contorno fino e o que o mockup aprovado mostra,
// e um bloco cheio de acento de 112 px de altura era justamente o "infantil".
static void focoFonte(GfxRect r, float raio, float alfa) {
  float sr, sg, sb;
  if (alfa <= 0.01f) return;
  ajustes_acento(&sr, &sg, &sb);
  botao_luz(r, 0.55f, alfa);
  gfx_cor(r, raio, sr, sg, sb, alfa);
}

// EQUALIZADOR DO "REPRODUZINDO AGORA". O player nativo nao expoe amplitude
// de audio por quadro, entao isto NAO finge ser medidor: e uma assinatura visual
// discreta de que a fonte esta ativa. `alt` e a altura da caixa: na linha da
// marca as barras tem a altura das letras.
static float tocandoAlt(int j, Uint32 agora) { return ajustes_animacoes_reduzidas() ? 8.0f + 3.0f * (j % 3) : 10.0f + 6.0f * sinf(agora / (190.0f + 37.0f * j) + j * 1.7f); }
static void desenharAudioBars(float x, float y, float alt, float alfa, Uint32 agora) {
  static const float parado[FOLHA_AUDIO_N] = { .35f, .58f, .82f, .52f, .72f, .44f, .64f, .48f };
  float cr, cg, cb;
  ajustes_acento(&cr, &cg, &cb);
  for (int i = 0; i < FOLHA_AUDIO_N; i++) {
    float nivel = parado[i], h;
    if (!ajustes_animacoes_reduzidas())
      nivel = .22f + .78f * (.5f + .5f * sinf((float)agora * .0042f + i * .82f));
    h = alt * (.25f + .75f * nivel);
    gfx_cor((GfxRect){ x + i * (FOLHA_AUDIO_BAR * .5f + FOLHA_AUDIO_GAP * .6f), y + alt - h,
                       FOLHA_AUDIO_BAR * .5f, h }, .5f, cr, cg, cb, alfa * .92f);
  }
}

void stream_folha_servidor(int provider) {
  filtroServidor = provider >= 0 && provider < 3 ? provider : -1;
  if (filtroServidor < 0) return;
  int aut = automaticaDaFolha();
  grupo = 1;
  montar(aut);
  foco = linhaDe(aut);
  if (foco < 0) foco = 0;
  focoVisto = foco; linhaAnt = -1; abreFoco = 1; abreAnt = 0;
  montar(aut);
  rolagem = alvoRolagem(); velRol = 0;
}
void stream_folha_canais_abrir(const char *titulo) {
  fontescanais_iniciar(titulo);canaisFolha=1;canaisAviso[0]=0;
  aberta=1;escolha=-1;grupo=1;foco=0;rolagem=velRol=0;recarregar=0;
  folhaRelogio=0;
  folhaEntrada=0;
#ifdef NV_TOUCH_UI
  memset(&toqueFontes,0,sizeof toqueFontes);memset(&toqueFontesAbas,0,sizeof toqueFontesAbas);
#endif
}
int stream_folha_canais_aberta(void) { return canaisFolha && aberta; }
void stream_folha_canais_fechar(void) { if(canaisFolha){aberta=0;fontescanais_limpar();} }
void stream_folha_abrir(void) {
  audioDiagEmitido = 0;
  filtroServidor=-1;
  canaisFolha=0;fontescanais_limpar();
  // O aviso vale uma abertura: reaberta, volta a linha de sempre.
  if (folhaAviso == 2) stream_folha_contexto("");
  else if (folhaAviso) folhaAviso = 2;
  // A busca nova pode estar na fila enquanto a lista ainda e do episodio
  // anterior. A folha fica vazia ate chegarem fontes do alvo pedido (#513).
  if (alvoPedido[0] && n > 0 && !stream_lista_do_alvo(alvoPedido))
    stream_invalidar("source sheet target changed");
#ifdef NV_TOUCH_UI
  toquerol_limpar(&toqueFontes); toquerol_limpar(&toqueFontesAbas); toqueFontesAbasOffset = 0;
#endif
  int excl, aut, alvo;
  fitAbrir();
  aberta=1; escolha=-1; grupo=1; filtro=0; filtroVisto=-2; abaAlvo=0; abaSai=0; trocaDesde=0; soMp4=0; soCache=0; soDub=0; recarregar=0;
  folhaRelogio = 0; // Browsing Sources always slides from the right, independent of the clock.
  folhaEntrada = 0;
  recarregarFonteConfirmacao = 0;
  recarregarFontePerfil = nv_perfil_sessao_ler();
  recarregarFonteContexto = canalFolha ? 0 : player_recarregar_contexto();
  // Segurar OK numa fonte le a lista da conta TorBox: ela ja sai agora.
  if (!canalFolha) partes_aquecer();
  // In cache / Not cached from the debrid itself for the link-less torrents.
  if (!canalFolha) loteDisparar();
  folhaGeometria();
  atualizarProvedores();
  if (serversTab > 0) filtro = abaAlvo = serversTab;
  ondever_apps_atualizar();
  // A FOLHA ABRE NA FONTE QUE IMPORTA: a que esta tocando, senao a que o
  // automatico tocaria. Com a lista agrupada por resolucao a primeira linha ja
  // nao e a de maior pontuacao, entao abrir na linha 0 poria o realce numa
  // fonte qualquer de 4K enquanto a marca "automatica" fica la embaixo.
  aut = automaticaDaFolha();
  melhorFolha = automaticoDaFolhaModo();
  vodRolAlvo = 0; vodBordaPronta = 0;
  alvo = atual >= 0 ? atual : aut;
  // V-19 (Guia): a folha do VOD abre na recomendada para esta TV, com o
  // cabecalho do grupo a vista; «Reproduzindo agora» segue na linha que toca.
  if (modoVodGuia() && melhorFolha >= 0) alvo = melhorFolha;
  abreFoco = 1; abreAnt = 0; linhaAnt = -1; foco = 0;
  addonRol=0; addonRolFim=0;
  montar(aut);
  foco = linhaDe(alvo);
  if (foco < 0) foco = 0;
  if (modoSalaF10()) {
    if (foco >= nOrdem || ordem[foco] < 0 || lista[ordem[foco]].naoVideo) {
      for (int r = 0; r < nOrdem; r++) {
        if (ordem[r] >= 0 && !lista[ordem[r]].naoVideo) { foco = r; break; }
      }
    }
    if (!modoVodGuia()) {
      f10_surf_reset(&f10SurfM1d);
      f10SurfM1dArmed = 1;
      f10SurfM1dEraAberta = 1;
    }
  }
  focoVisto = foco;
  montar(aut);
  rolagem = alvoRolagem(); velRol = 0;
  // A CONTAGEM DA FOLHA NO LOG (#132). O log tinha "[addons] X: N fontes" e
  // "[addons] total N" de um lado e nada do que a folha mostrou do outro: um
  // relato de "so 1 fonte listada" nao tinha como dizer se a queda foi no
  // addon, no descarte de torrent sem debrid ou na folha.
  pthread_mutex_lock(&autoExclTrava);
  excl = nAutomaticasExcluidas;
  pthread_mutex_unlock(&autoExclTrava);
  printf("[fonte] folha: %d de %d na lista (%d addon(s); %d torrent(s) sem debrid "
         "descartado(s); %d ja recusada(s) pelo automatico, continuam na folha)\n",
         nFiltrados(), n, nProvedores - 1, descartadosSemDebrid, excl);
  // Once per open: the snapshot above may already have logged it.
  if (!audioDiagEmitido) audioDiagEmitir();
  int conhecidos = 0, pesados = 0, diag = 0, pass = 0;
  for (int i = 0; i < fitN; i++) {
    conhecidos += fitClasses[i] != SF_DESCONHECIDA;
    pesados += fitClasses[i] == SF_PESADA;
  }
  for (int i = 0; i < fitFoto.n; i++) {
    diag += fitFoto.hosts[i].origem == SF_ORIGEM_DIAGNOSTICO;
    pass += fitFoto.hosts[i].origem == SF_ORIGEM_PASSIVA;
  }
  printf("[stream_fit] snapshot hosts=%d diagnostic=%d passive=%d classified=%d heavy=%d runtime=%s\n",
         fitFoto.n, diag, pass, conhecidos, pesados,
         fitFotoOrigem == SF_DUR_MEDIA ? "media" : fitFotoOrigem == SF_DUR_METADATA ? "metadata" : "unknown");
  fflush(stdout);
}
int stream_folha_aberta(void) { return aberta; }
float stream_folha_anim(void) { return anim; }

// A MESMA FONTE entre duas montagens da lista (ver stream_atualizar_lista).
// Url sozinha nao basta: torrent sem debrid resolvido tem url vazia e se
// distingue pelo hash e pelo arquivo.
static int mesmaFonte(const Stream *a, const Stream *b) {
  return a->fileIdx == b->fileIdx && mesmoAddon(a, b) &&
         !strcmp(a->url, b->url) && !strcmp(a->infoHash, b->infoHash) &&
         !strcmp(a->rotulo, b->rotulo);
}
static int acharFonte(const Stream *alvo) {
  for (int i = 0; i < n; i++) if (mesmaFonte(&lista[i], alvo)) return i;
  return -1;
}

// LISTA CRESCENDO COM A FOLHA ABERTA (issue #221). A pessoa pode estar
// descendo a lista quando o addon seguinte responde: o realce fica na MESMA
// fonte, mesmo que ela mude de linha (grupo de resolucao novo acima, ou addon
// anterior na ordem). Com a folha aberta ainda vazia, a primeira leva poe o
// realce na que o automatico tocaria — o mesmo criterio de stream_folha_abrir.
void stream_atualizar_lista(const Stream *l, int qtd) {
  static Stream marca[3];   // ~8 KB cada: fora da pilha
  int tem[3] = {0}, idx[3], g = grupo, f = foco, k;
  idx[0] = atual; idx[1] = preferida;
  idx[2] = aberta && grupo == 1 ? filtrado(foco) : -1;
  for (k = 0; k < 3; k++)
    if (idx[k] >= 0 && idx[k] < n) { marca[k] = lista[idx[k]]; tem[k] = 1; }
  stream_definir_lista(l, qtd);
  if (tem[0]) atual = acharFonte(&marca[0]);
  if (tem[1]) preferida = acharFonte(&marca[1]);
  foco = f;   // fora da lista, `foco` e o botao do cabecalho
  if (aberta && g == 1) {
    int alvo = tem[2] ? acharFonte(&marca[2]) : -1, r;
    atualizarProvedores();
    montar(automaticaDaFolha());
    if (alvo < 0 && !tem[2]) alvo = atual >= 0 ? atual : automaticaDaFolha();
    r = alvo >= 0 ? linhaDe(alvo) : -1;
    if (r >= 0) foco = r;
    // Mudar de linha por causa da lista nao e a pessoa andando: sem isto a
    // linha em foco fecharia e reabriria o nome do arquivo a cada addon.
    focoVisto = foco; linhaAnt = -1;
  }
}
int stream_folha_n(void) { return nFiltrados(); }
void stream_inspecao_ordem(int *ranks,int capacidade) {
  montar(automaticaDaFolha());
  for(int i=0;i<capacidade;i++) { int r=linhaDe(i); ranks[i]=r<0?0:r+1; }
}
#ifdef NV_SHOT_HOOKS
// Preserve the capture API: the restored sheet has no extra card or folded rows.
void stream_shot_folha(float *cartao, int *linhas, int *dobradas) {
  if (cartao) *cartao = 0;
  if (linhas) *linhas = nFiltrados();
  if (dobradas) *dobradas = 0;
}
// Focused source index (-1 outside the list); every copy remains visible.
void stream_shot_foco(int *indice, int *dobrada) {
  int i = filtrado(foco);
  if (indice) *indice = i;
  if (dobrada) *dobrada = 0;
}
#endif
// DETALHES DA FONTE (#355): o titulo e a descricao do addon sao cortados na
// linha (uma fileira de selos, duas linhas de texto). O texto inteiro existe
// em Stream.rotulo / descricao / arquivo; esta modal o mostra por completo,
// por cima da folha. Copia no abrir (a lista pode recarregar por baixo) e
// NUNCA toca em Stream.url: la mora a chave do debrid.
enum {
  DET_ACT_FECHAR = 0,
  DET_ACT_FAROL_LIMPAR,
  DET_ACT_CHIP,
  DET_ACT_INCOMPAT,
  DET_ACT_FILTRO_CAT,
  DET_ACT_FILTRO_MAXGB,
  DET_ACT_FILTRO_CACHE,
  DET_ACT_FILTRO_GRUPOS,
  DET_ACT_QUARENTENA
};
#define DET_MAX_ACOES 12
typedef struct {
  int tipo, arg;
  char rot[96];
  char chave[32];
} DetAcao;
static int   detAberto, detTemFonte, detFonteIdx = -1, detFoco, detNAcoes, detVisiveis;
static float detRolV;
static float detAnim, detRol, detRolAlvo, detAlt;   // detAlt: altura do corpo, medida no desenho
static char  detProv[96], detTit[512], detArq[512], detDesc[4096];
static char  detAudio[4096], detLegendas[4096];
static char  detPorque[512], detFit[320], detOcultos[512];
static DetAcao detAcoes[DET_MAX_ACOES];
static GfxRect detAcaoRects[DET_MAX_ACOES];
static int detVisiveisContar(void) {
  return detVisiveis > 0 && detVisiveis <= detNAcoes ? detVisiveis : detNAcoes;
}
#define DET_PASSO 84.0f
static void detAdicionarAcao(int tipo, int arg, const char *rot, const char *chave) {
  if (detNAcoes >= DET_MAX_ACOES) return;
  DetAcao *ac = &detAcoes[detNAcoes++];
  memset(ac, 0, sizeof *ac);
  ac->tipo = tipo;
  ac->arg = arg;
  snprintf(ac->rot, sizeof ac->rot, "%s", rot ? rot : "");
  if (chave) snprintf(ac->chave, sizeof ac->chave, "%s", chave);
}
static int detRegraBloqueou(const FonteFiltroConfig *parcial) {
  if (!parcial) return 0;
  if (n <= 0) return 1;
  for (int i = 0; i < n; i++) {
    if (lista[i].filtro.naoVod) continue;
    FonteFiltroDados dados;
    stream_filtro_dados(&lista[i], &dados);
    if (!fontefiltro_permite(parcial, &dados)) return 1;
  }
  return 0;
}
static void detAnexarTexto(char *dst, size_t cap, const char *parte) {
  if (!parte || !*parte) return;
  size_t l = strlen(dst);
  snprintf(dst + l, cap - l, "%s%s", l ? " " : "", parte);
}
static void detMontarTransparencia(int idx, const Stream *s) {
  char buf[160];
  detPorque[0] = detFit[0] = detOcultos[0] = 0;
  detNAcoes = 0;
  detAdicionarAcao(DET_ACT_FECHAR, 0, i18n("Voltar para Fontes"), NULL);
  if (s) {
    if (idx >= 0 && idx == atual)
      detAnexarTexto(detPorque, sizeof detPorque, i18n("Em reprodução agora."));
    else if (idx >= 0 && idx == preferida)
      detAnexarTexto(detPorque, sizeof detPorque, i18n("Sua escolha anterior para este título."));
    else if (ehServidor(s))
      detAnexarTexto(detPorque, sizeof detPorque, i18n("Servidor pessoal local (priorizado antes dos add-ons)."));
    else if (ordemDoAddon())
      detAnexarTexto(detPorque, sizeof detPorque, i18n("Posição preservada pela ordem original do add-on."));
    else if (idx >= 0 && idx == melhorFolha)
      detAnexarTexto(detPorque, sizeof detPorque, i18n("Melhor pontuação compatível para esta TV."));
    else
      detAnexarTexto(detPorque, sizeof detPorque, i18n("Ordenada no grupo por resolução, HDR e tamanho."));

    if (!canalFolha && idx >= 0 && stream_vod_falhou_ha(idx) >= 0) {
      snprintf(buf, sizeof buf, i18n("Rebaixada: falhou há %d min."), (int)(stream_vod_falhou_ha(idx) / 60));
      detAnexarTexto(detPorque, sizeof detPorque, buf);
    }
    if (s->foraCache && !cacheConfirmado(s) && !ehServidor(s))
      detAnexarTexto(detPorque, sizeof detPorque, i18n("Rebaixada por estar fora do cache."));
    if (!cabeNaAltura(s))
      detAnexarTexto(detPorque, sizeof detPorque, i18n("Acima do teto de resolução configurado."));
    {
      int faixaTam = foraDaFaixaTamanho(s);
      if (faixaTam == 1)
        detAnexarTexto(detPorque, sizeof detPorque, i18n("Acima do tamanho máximo configurado."));
      else if (faixaTam == 2)
        detAnexarTexto(detPorque, sizeof detPorque, i18n("Abaixo do tamanho mínimo configurado."));
    }
    if (idx >= 0 && fitPesada(idx))
      detAnexarTexto(detPorque, sizeof detPorque, i18n("Rebaixada pelo StreamFit: bitrate acima da sua conexão."));
    {
      int inc = incompatRegra(s);
      if (inc == 1) detAnexarTexto(detPorque, sizeof detPorque, i18n("Dolby Vision sem compatibilidade nesta TV."));
      else if (inc == 2) detAnexarTexto(detPorque, sizeof detPorque, i18n("Áudio pode exigir conversão nesta TV."));
      else if (inc == 3) detAnexarTexto(detPorque, sizeof detPorque, i18n("Excede o limite de vídeo do decoder desta TV."));
    }

    if (idx >= 0) {
      char f1[160] = "", f2[128] = "";
      StreamfitResultado sr;
      fitTexto2(idx, f1, sizeof f1, f2, sizeof f2);
      stream_fit_folha_estado(idx, &sr);
      if (f1[0] && f2[0]) snprintf(detFit, sizeof detFit, "%s · %s", f1, f2);
      else if (f1[0]) snprintf(detFit, sizeof detFit, "%s", f1);
      else if (sr.razao == SF_SEM_TAMANHO)
        snprintf(detFit, sizeof detFit, "%s", i18n("Tamanho não informado para calcular o StreamFit."));
      else if (sr.razao == SF_SEM_DURACAO)
        snprintf(detFit, sizeof detFit, "%s", i18n("Duração indisponível para calcular o StreamFit."));
      else if (sr.razao == SF_SEM_REDE)
        snprintf(detFit, sizeof detFit, "%s", i18n("Aguardando medição da sua velocidade de rede."));
      else
        snprintf(detFit, sizeof detFit, "%s", i18n("Compatível com a medição atual ou sem restrição."));
    }
  } else {
    snprintf(detPorque, sizeof detPorque, "%s", i18n("Resumo dos filtros e add-ons ativos nesta lista."));
  }

  folhaDados();
  if (!canalFolha && farolacao_fonte_filtro_temporario) {
    FonteFiltroConfig temp;
    if (farolacao_fonte_filtro_temporario(&temp)) {
      snprintf(buf, sizeof buf, i18n(folhaFarolOcultos == 1 ? "Filtro temporário do Farol ocultou %d fonte."
                                                            : "Filtro temporário do Farol ocultou %d fontes."),
               folhaFarolOcultos);
      detAnexarTexto(detOcultos, sizeof detOcultos, buf);
      detAdicionarAcao(DET_ACT_FAROL_LIMPAR, 0, i18n("Tirar filtro do Farol"), NULL);
    }
  }
  if (soMp4) {
    detAnexarTexto(detOcultos, sizeof detOcultos, i18n("Filtro rápido Só MP4 ativo."));
    detAdicionarAcao(DET_ACT_CHIP, 0, i18n("Desfazer: Só MP4"), NULL);
  }
  if (soCache) {
    detAnexarTexto(detOcultos, sizeof detOcultos, i18n("Filtro rápido Em cache ativo."));
    detAdicionarAcao(DET_ACT_CHIP, 1, i18n("Desfazer: Em cache"), NULL);
  }
  if (soDub) {
    detAnexarTexto(detOcultos, sizeof detOcultos, i18n("Filtro rápido de idioma ativo."));
    detAdicionarAcao(DET_ACT_CHIP, 2, i18n("Desfazer: Áudio"), NULL);
  }
  {
    int inc = incompatContar();
    if (inc > 0 && !incompatRevelada) {
      snprintf(buf, sizeof buf, i18n(inc == 1 ? "%d fonte oculta por incompatibilidade com esta TV."
                                              : "%d fontes ocultas por incompatibilidade com esta TV."), inc);
      detAnexarTexto(detOcultos, sizeof detOcultos, buf);
      detAdicionarAcao(DET_ACT_INCOMPAT, 0, i18n("Mostrar incompatíveis"), NULL);
    }
  }
  if (!canalFolha && fontefalha_filtro_ativo()) {
    FonteFiltroConfig cfg;
    fontefalha_filtro(&cfg);
    if (folhaFiltrosCfgOcultos > 0) {
      snprintf(buf, sizeof buf, i18n(folhaFiltrosCfgOcultos == 1 ? "Ajustes > Fontes ocultou %d fonte."
                                                                : "Ajustes > Fontes ocultou %d fontes."),
               folhaFiltrosCfgOcultos);
      detAnexarTexto(detOcultos, sizeof detOcultos, buf);
    } else if (folhaBloqueada) {
      detAnexarTexto(detOcultos, sizeof detOcultos, i18n("Filtros de Ajustes ocultaram fontes desta busca."));
    }
    for (int cat = 0; cat < FONTEFILTRO_N; cat++) {
      if (!cfg.excluir[cat]) continue;
      FonteFiltroConfig p = {0};
      p.cache = FONTEFILTRO_CACHE_TODAS;
      p.excluir[cat] = cfg.excluir[cat];
      if (!detRegraBloqueou(&p)) continue;
      snprintf(buf, sizeof buf, i18n("Desfazer: %s"), i18n(fontefiltro_rotulo(cat)));
      detAdicionarAcao(DET_ACT_FILTRO_CAT, cat, buf, NULL);
    }
    if (cfg.maxGB > 0) {
      FonteFiltroConfig p = {0};
      p.cache = FONTEFILTRO_CACHE_TODAS;
      p.maxGB = cfg.maxGB;
      if (detRegraBloqueou(&p)) {
        snprintf(buf, sizeof buf, i18n("Tirar limite (%u GB)"), cfg.maxGB);
        detAdicionarAcao(DET_ACT_FILTRO_MAXGB, 0, buf, NULL);
      }
    }
    if (cfg.cache != FONTEFILTRO_CACHE_TODAS) {
      FonteFiltroConfig p = {0};
      p.cache = cfg.cache;
      if (detRegraBloqueou(&p))
        detAdicionarAcao(DET_ACT_FILTRO_CACHE, 0, i18n("Tirar filtro de cache"), NULL);
    }
    if (cfg.grupos[0]) {
      FonteFiltroConfig p = {0};
      p.cache = FONTEFILTRO_CACHE_TODAS;
      snprintf(p.grupos, sizeof p.grupos, "%s", cfg.grupos);
      if (detRegraBloqueou(&p))
        detAdicionarAcao(DET_ACT_FILTRO_GRUPOS, 0, i18n("Liberar grupos"), NULL);
    }
  }
  if (!canalFolha) {
    for (int a = 0; a < addons_n(); a++) {
      int seg = addons_isolado_s(a);
      char ch[32] = "";
      if (!addons_ativo(a) || !addons_fornece(a, ADD_STREAM) || seg <= 0) continue;
      addons_chave_estatistica(a, ch);
      int hrs = (seg + 3599) / 3600;
      snprintf(buf, sizeof buf, i18n("Add-on %s em quarentena 24h (~%d h restantes)."), addons_nome(a), hrs);
      detAnexarTexto(detOcultos, sizeof detOcultos, buf);
      snprintf(buf, sizeof buf, i18n("Tentar %s agora"), addons_nome(a));
      detAdicionarAcao(DET_ACT_QUARENTENA, a, buf, ch);
    }
  }
  if (!detOcultos[0])
    snprintf(detOcultos, sizeof detOcultos, "%s", i18n("Nenhum filtro, regra do Farol ou quarentena está ocultando fontes."));
  detVisiveis = detNAcoes;
  if (detFoco >= detVisiveisContar()) detFoco = 0;
}
static void detalheAbrir(const Stream *s) {
  char tmp[sizeof s->descricao];
  detProv[0]=detTit[0]=detArq[0]=detDesc[0]=0;
  // Sem NV_LIMPA_UMA_LINHA: o \n da descricao fica, txt_bloco quebra nele.
  nv_limpar_texto(s->provedor,detProv,sizeof detProv,NV_LIMPA_UMA_LINHA);
  nv_limpar_texto(s->rotulo,detTit,sizeof detTit,0);
  nv_limpar_texto(s->arquivo,detArq,sizeof detArq,NV_LIMPA_UMA_LINHA);
  snprintf(tmp,sizeof tmp,"%s",s->descricao);
  for(char *p=tmp,*q=tmp;;p++){ if(*p!='\r') *q++=*p; if(!*p) break; }
  nv_limpar_texto(tmp,detDesc,sizeof detDesc,0);
  stream_faixas_texto(s,0,detAudio,sizeof detAudio);
  stream_faixas_texto(s,1,detLegendas,sizeof detLegendas);
  detFonteIdx = (s >= lista && s < lista + n) ? (int)(s - lista) : -1;
  detTemFonte = 1;
  detFoco = 0;
  detMontarTransparencia(detFonteIdx, s);
  detAberto=1; detRol=detRolV=detRolAlvo=0; detAlt=0;
}
static void detalheAbrirTransparencia(void) {
  int i = (grupo == 1) ? filtrado(foco) : -1;
  if (i >= 0 && i < n) { detalheAbrir(&lista[i]); return; }
  detProv[0]=detTit[0]=detArq[0]=detDesc[0]=detAudio[0]=detLegendas[0]=0;
  snprintf(detProv, sizeof detProv, "%s", i18n("Transparência de Fontes"));
  detFonteIdx = -1;
  detTemFonte = 0;
  detFoco = 0;
  detMontarTransparencia(-1, NULL);
  detAberto = 1; detRol = detRolV = detRolAlvo = 0; detAlt = 0;
}
static void detAcaoExecutar(int idx) {
  if (idx < 0 || idx >= detNAcoes) { detAberto = 0; return; }
  const DetAcao *ac = &detAcoes[idx];
  switch (ac->tipo) {
    case DET_ACT_FECHAR:
      detAberto = 0;
      return;
    case DET_ACT_FAROL_LIMPAR:
      if (farolacao_fonte_filtro_temporario_definir)
        farolacao_fonte_filtro_temporario_definir(NULL);
      break;
    case DET_ACT_CHIP:
      if (ac->arg == 0) soMp4 = 0;
      else if (ac->arg == 1) soCache = 0;
      else if (ac->arg == 2) soDub = 0;
      rolagem = 0; velRol = 0;
      break;
    case DET_ACT_INCOMPAT:
      incompatRevelada = 1;
      break;
    case DET_ACT_FILTRO_CAT:
    case DET_ACT_FILTRO_MAXGB:
    case DET_ACT_FILTRO_CACHE:
    case DET_ACT_FILTRO_GRUPOS: {
      FonteFiltroConfig cfg;
      fontefalha_filtro(&cfg);
      if (ac->tipo == DET_ACT_FILTRO_CAT && ac->arg >= 0 && ac->arg < FONTEFILTRO_N) cfg.excluir[ac->arg] = 0;
      else if (ac->tipo == DET_ACT_FILTRO_MAXGB) cfg.maxGB = 0;
      else if (ac->tipo == DET_ACT_FILTRO_CACHE) cfg.cache = FONTEFILTRO_CACHE_TODAS;
      else if (ac->tipo == DET_ACT_FILTRO_GRUPOS) cfg.grupos[0] = 0;
      fontefalha_filtro_definir(&cfg);
      stream_filtro_atualizar();
      break;
    }
    case DET_ACT_QUARENTENA:
      if (farolacao_addon_desfazer && ac->chave[0])
        farolacao_addon_desfazer(ac->chave);
      atomic_fetch_add(&folhaRevisao, 1);
      scanInvalidar();   // #705: mutacao/configuracao invalida a varredura incremental
      recarregar = 1;
      detAberto = 0;
      return;
    default:
      detAberto = 0;
      return;
  }
  atomic_fetch_add(&folhaRevisao, 1);
  scanInvalidar();   // #705: mutacao/configuracao invalida a varredura incremental
  detFoco = 0;
  detMontarTransparencia(detFonteIdx, detTemFonte && detFonteIdx >= 0 && detFonteIdx < n ? &lista[detFonteIdx] : NULL);
}
static void detAcaoClick(int idx, int b) { (void)b; detFoco = idx; detAcaoExecutar(idx); }
int  stream_detalhe_aberto(void) { return detAberto; }
const char *stream_detalhe_texto(void) { return detDesc; }
int  stream_detalhe_tecla_abre(const SDL_Event *e) {
  SDL_Keycode k=e->key.keysym.sym;
  return k==SDLK_i || k==SDLK_F5 || (int)e->key.keysym.scancode==NV_SCANCODE_YELLOW
      || (int)e->key.keysym.scancode==NV_SCANCODE_CH_DOWN
#ifdef NV_ANDROID
      || k==SDLK_F9   // o Info do controle Android chega como F9 (NuvioActivity)
#endif
      ;
}
// Devolve 1 se a modal consumiu o evento (sempre, enquanto aberta).
static int detalheEvento(const SDL_Event *e) {
  SDL_Keycode k;
  if(!detAberto) return 0;
  if(e->type!=SDL_KEYDOWN) return 1;
  k=e->key.keysym.sym;
  if(e->key.repeat && stream_detalhe_tecla_abre(e)) return 1;   // o dedo que abriu nao fecha
  if(k==SDLK_ESCAPE||k==SDLK_AC_BACK||k==SDLK_BACKSPACE||k==SDLK_DELETE||
     stream_detalhe_tecla_abre(e)) { detAberto=0; return 1; }
  { int na = detVisiveisContar();
    if(k==SDLK_RETURN||k==SDLK_KP_ENTER) { detAcaoExecutar(detFoco < na ? detFoco : 0); return 1; }
    if(k==SDLK_LEFT && na>1) { detFoco=(detFoco-1+na)%na; return 1; }
    if(k==SDLK_RIGHT && na>1) { detFoco=(detFoco+1)%na; return 1; }
  }
  if(k==SDLK_UP) detRolAlvo-=DET_PASSO;
  else if(k==SDLK_DOWN) detRolAlvo+=DET_PASSO;
  else if(k==SDLK_PAGEUP) detRolAlvo-=DET_PASSO*3;
  else if(k==SDLK_PAGEDOWN) detRolAlvo+=DET_PASSO*3;
  if(detRolAlvo<0) detRolAlvo=0;
  return 1;
}
static void ponteiroDetalhe(int a, int b) { (void)a; (void)b; detAberto = 0; }

// ARQUIVOS DESTA FONTE (partes.h, dono 16/10/2026): SEGURAR OK numa fonte abre
// a lista dos videos do item dela no TorBox; o toque curto continua tocando a
// fonte (no KEYUP, como em toda lista com menu de segurar — ctxlista.h). A
// modal fica por cima da folha, como a de detalhes. Escolher um arquivo fecha
// as duas e deixa o pedido para app.c (stream_partes_escolheu).
static CtxHold folhaHold;
static int subCopias, subDireto;   // na TV: abrir direto nas copias, e Voltar sair por elas
static int   ptAberto, ptFonte = -1, ptFoco, ptFocoPosto;
static Uint32 ptDesde;
static float ptAnim, ptRol, ptRolV, ptRolAlvo;
static PartesLista ptL;
#ifdef NV_SHOT_HOOKS
static int ptShot;   // captura: a lista posta a mao vale no lugar da consulta
#endif
static char  ptProv[96];
static int   ptEscolhaFonte = -1, ptEscolhaK = -1;
static unsigned ptEscolhaGeracao, ptEscolhaMarca;
static PartesLista ptEscolhaL;
#define PT_LINHA_H 84.0f
#define PT_JAN_H   440.0f
static float alturaFontesF11(void) {
  if (ptAberto) return 624.0f;
  if (detAberto) return 646.0f;
  if (filtro == -1) return 565.0f;
  if (vazioF11()) return FONTES_F11_VAZIO_H;
  return NV_TELA_H - FONTES_F11_Y - FOLHA_ILHA_BASE;
}
static float ptJanela(void);
// AS LINHAS DA MODAL (dono, 16/10): "Escolher outra copia" no topo (menos num
// casamento por hash), os arquivos da aba (Episodios com separador por
// temporada / Especiais / Extras), ou a lista de copias do titulo.
enum { PR_ESCOLHER = 0, PR_TEMPORADA, PR_ARQ, PR_COPIA, PR_AIRLOCK };
typedef struct { int tipo, idx; float y, h; } PtLinha;
static PtLinha *ptLinhas;
static int ptCapLinhas;
static int ptNLinhas, ptAba, ptCopias, ptSemCopias;
static float ptJanela(void) {   // quanto das linhas cabe na folha
  if (fonTv()) return fminf(ptNLinhas ? ptLinhas[ptNLinhas - 1].y + ptLinhas[ptNLinhas - 1].h : 0, 806.0f);
  return modoFontesF11() ? 6 * 62.0f : PT_JAN_H - 60.0f;
}
static int ptAbaTipos[3], ptNAbas;
// AIRLOCK (TorBox): a linha do topo liga/desliga o item da lista. Visivel so
// com a lista pronta e uma conta TorBox que pode usar a API.
static int ptAirOcupado, ptAirItem, ptAirUsenet;
static char ptAirMsg[160];
static int ptAirlockVisivel(void) {
  return ptL.estado == PARTES_PRONTO && ptL.item > 0 && !ptCopias && debrid_tb_disponivel() > 0;
}

static int linhaAceitaPartes(int i) {
  return partes_disponivel() && !canalFolha && i >= 0 && i < n &&
         (!strncmp(lista[i].url, "http", 4) || lista[i].infoHash[0]);
}
static void partesAbrirPainel(int i) {
  subCopias = subDireto = 0;
  ptAberto = 1; ptFonte = i; ptFoco = 0; ptFocoPosto = 0; ptRol = ptRolV = ptRolAlvo = 0; ptDesde = SDL_GetTicks();
  ptAba = 0; ptCopias = 0; ptSemCopias = 0; ptNLinhas = 0;
  ptAirMsg[0] = 0;
  partes_lista_limpar(&ptL);
  ptL.estado = PARTES_BUSCANDO; ptL.atual = -1;
  nv_limpar_texto(lista[i].provedor, ptProv, sizeof ptProv, NV_LIMPA_UMA_LINHA);
  // O que a busca tem para casar, sem URL: o arquivo da fonte, se o link traz
  // um hash, e o titulo para o achado pelo nome.
  { char hs[2][41];
    const char *b = strrchr(lista[i].arquivo, '/');
    int nh = partes_hashes_texto(lista[i].url, hs, 2);
    printf("[partes] hold OK on source #%d (%s): asking TorBox for its files | file=%s | hash: %s | title=%s\n", i,
           lista[i].provedor[0] ? lista[i].provedor : "-", b ? b + 1 : lista[i].arquivo[0] ? lista[i].arquivo : "-",
           lista[i].hashTorrent[0] || lista[i].infoHash[0] ? "from the add-on" : nh ? "in the link" : "none",
           nomeFolha[0] ? nomeFolha : "-");
    fflush(stdout); }
  partes_pedir(&lista[i], nomeFolha);
}
// Current file: multipart session, recorded standalone file, or source file.
// Match TorBox item and transport before file ID; -1 if none.
static int ptTocando(void) {
  const PartesLista *sl = partes_sessao_lista();
  if (ptL.estado != PARTES_PRONTO) return -1;
  if (sl && sl->item == ptL.item && sl->usenet == ptL.usenet && player_aberto()) {
    int k = partes_sessao_indice();
    if (k >= 0 && k < sl->n)
      for (int i = 0; i < ptL.n; i++) if (ptL.arq[i].id == sl->arq[k].id) return i;
  }
  if (player_aberto()) {
    const CatItem *c = cat_item(player_indice());
    char alvo[64];
    int t, e;
    PartesPonto p;
    player_episodio_atual(&t, &e);
    if (player_id_canal()[0]) snprintf(alvo, sizeof alvo, "%s", player_id_canal());
    else if (!c) alvo[0] = 0;
    else if (t >= 0 && e > 0) cat_id_stream(player_indice(), t, e, alvo, sizeof alvo);
    else snprintf(alvo, sizeof alvo, "%s", c->imdb);
    if (partes_arquivo_de(alvo, &p)) {
      if (p.item == ptL.item && p.usenet == ptL.usenet)
        for (int i = 0; i < ptL.n; i++) if (ptL.arq[i].id == p.arquivo) return i;
      return -1;
    }
  }
  return ptFonte == atual && player_aberto() ? ptL.atual : -1;
}
static int ptSelecionavel(int r) { return r >= 0 && r < ptNLinhas && ptLinhas[r].tipo != PR_TEMPORADA; }
static int ptCopiasVisiveis(void) { return ptCopias || ptL.estado == PARTES_ESCOLHER; }
// As abas que existem nesta lista (so as que tem arquivo).
static void ptAbas(void) {
  int tem[3] = {0, 0, 0};
  ptNAbas = 0;
  for (int i = 0; i < ptL.n; i++) if (ptL.arq[i].tipo >= 0 && ptL.arq[i].tipo < 3) tem[ptL.arq[i].tipo] = 1;
  for (int t = 0; t < 3; t++) if (tem[t]) ptAbaTipos[ptNAbas++] = t;
  if (ptAba >= ptNAbas) ptAba = ptNAbas > 0 ? ptNAbas - 1 : 0;
}
static float ptAlt(int tipo) { return fonTv() ? tipo == PR_COPIA ? 80.0f : 60.0f : PT_LINHA_H; }
static float ptJanela(void);
// Monta as linhas do que a modal mostra agora.
static void ptMontar(void) {
  float y = 0;
  ptNLinhas = 0;
  int needed = 2 * ptL.n + PARTES_COPIAS + 2;
  if (needed > ptCapLinhas) {
    PtLinha *rows = realloc(ptLinhas, (size_t)needed * sizeof *rows);
    if (!rows) { ptL.estado = PARTES_ERRO; return; }
    ptLinhas = rows; ptCapLinhas = needed;
  }
  if (ptCopiasVisiveis()) {
    for (int c = 0; c < ptL.nCopias; c++) {
      ptLinhas[ptNLinhas] = (PtLinha){PR_COPIA, c, y, ptAlt(PR_COPIA)}; y += ptAlt(PR_COPIA); ptNLinhas++;
    }
    return;
  }
  if (ptL.estado != PARTES_PRONTO || ptL.n <= 0) return;
  ptAbas();
  if (fonTv()) goto arquivos;
  if (ptAirlockVisivel()) { ptLinhas[ptNLinhas++] = (PtLinha){PR_AIRLOCK, 0, y, 88.0f}; y += 88.0f; }
  if (!ptL.exato) { ptLinhas[ptNLinhas++] = (PtLinha){PR_ESCOLHER, 0, y, 64.0f}; y += 64.0f; }
arquivos:
  { int tipo = ptNAbas ? ptAbaTipos[ptAba] : PARTE_EP, temps = 0, ult = -1, ultT = -999;
    // Separador de temporada so com duas ou mais temporadas nos episodios.
    if (tipo == PARTE_EP)
      for (int i = 0; i < ptL.n; i++)
        if (ptL.arq[i].tipo == PARTE_EP && ptL.arq[i].temporada != ult) { if (ptL.arq[i].temporada > 0) temps++; ult = ptL.arq[i].temporada; }
    for (int i = 0; i < ptL.n; i++) {
      if (ptL.arq[i].tipo != tipo) continue;
      if (temps >= 2 && ptL.arq[i].temporada != ultT) {
        ultT = ptL.arq[i].temporada;
        ptLinhas[ptNLinhas++] = (PtLinha){PR_TEMPORADA, ultT, y, 46.0f}; y += 46.0f;
      }
      float h = modoFontesF11() ? 62.0f : ptAlt(PR_ARQ);
      ptLinhas[ptNLinhas++] = (PtLinha){PR_ARQ, i, y, h}; y += h;
    }
  }
  if (fonTv()) {
    if (!ptL.exato) { ptLinhas[ptNLinhas++] = (PtLinha){PR_ESCOLHER, 0, y + 12, 64.0f}; y += 76.0f; }
    if (ptAirlockVisivel()) { ptLinhas[ptNLinhas++] = (PtLinha){PR_AIRLOCK, 0, y + (ptL.exato ? 12 : 0), 64.0f}; }
  }
}
static int ptLinhaDoArquivo(int k) {
  for (int r = 0; r < ptNLinhas; r++) if (ptLinhas[r].tipo == PR_ARQ && ptLinhas[r].idx == k) return r;
  return -1;
}
static int ptPrimeira(void) { for (int r = 0; r < ptNLinhas; r++) if (ptSelecionavel(r)) return r; return 0; }
static void ptIrAba(int d) {
  if (ptNAbas < 2) return;
  ptAba = (ptAba + d + ptNAbas) % ptNAbas;
  ptMontar();
  ptFoco = 0;
  // Abre no primeiro arquivo da aba (a linha "Escolher outra copia" fica em cima).
  for (int r = 0; r < ptNLinhas; r++) if (ptLinhas[r].tipo == PR_ARQ) { ptFoco = r; break; }
  ptRolAlvo = 0;
}
static int partesEvento(const SDL_Event *e) {
  SDL_Keycode k;
  if (!ptAberto) return 0;
  if (e->type != SDL_KEYDOWN) return 1;
  k = e->key.keysym.sym;
  if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE || k == SDLK_DELETE) {
    // Nas copias abertas pela linha "Escolher outra copia": volta aos arquivos.
    if (ptCopias && ptL.estado == PARTES_PRONTO) {
      ptCopias = 0; ptMontar(); ptFoco = ptPrimeira();
      for (int r = 0; r < ptNLinhas; r++) if (ptLinhas[r].tipo == PR_ESCOLHER) { ptFoco = r; break; }
      ptRolAlvo = 0; return 1;
    }
    if (ptSemCopias) { ptSemCopias = 0; return 1; }
    ptAberto = 0; ptAirOcupado = 0; ptAirItem = 0; ptAirUsenet = 0; ptAirMsg[0] = 0;
    partes_cancelar(); return 1;
  }
  // O OK segurado que abriu a modal continua repetindo: nao e escolha.
  if (e->key.repeat && (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE)) return 1;
  if (ptNLinhas <= 0) {
    if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
      if (ptSemCopias) ptSemCopias = 0;
      else { ptAberto = 0; ptAirOcupado = 0; ptAirItem = 0; ptAirUsenet = 0; ptAirMsg[0] = 0; partes_cancelar(); }
    }
    return 1;
  }
  if (k == SDLK_UP) { int r = ptFoco - 1; while (r >= 0 && !ptSelecionavel(r)) r--; if (r >= 0) ptFoco = r; }
  else if (k == SDLK_DOWN) { int r = ptFoco + 1; while (r < ptNLinhas && !ptSelecionavel(r)) r++; if (r < ptNLinhas) ptFoco = r; }
  else if (k == SDLK_LEFT && !ptCopiasVisiveis()) ptIrAba(-1);
  else if (k == SDLK_RIGHT && !ptCopiasVisiveis()) ptIrAba(1);
  else if ((k == SDLK_RETURN || k == SDLK_KP_ENTER) && ptSelecionavel(ptFoco)) {
    const PtLinha *ln = &ptLinhas[ptFoco];
    if (ln->tipo == PR_AIRLOCK) {
      if (!ptAirOcupado) {
        ptAirOcupado = 1; ptAirMsg[0] = 0; ptAirItem = ptL.item; ptAirUsenet = ptL.usenet;
        partes_airlock_pedir(ptL.usenet, ptL.item, !ptL.airlock);
      }
    } else if (ln->tipo == PR_ESCOLHER) {
      if (ptL.nCopias <= 0) { ptSemCopias = 1; return 1; }
      ptCopias = 1; ptMontar(); ptFoco = 0; ptRolAlvo = 0;
      for (int c = 0; c < ptL.nCopias; c++) if (ptL.copias[c].item == ptL.item) { ptFoco = c; break; }
      printf("[partes] Choose another copy: %d cop%s listed\n", ptL.nCopias, ptL.nCopias == 1 ? "y" : "ies");
      fflush(stdout);
    } else if (ln->tipo == PR_COPIA) {
      const ParteCopia *c = &ptL.copias[ln->idx];
      if (ptFonte >= 0 && ptFonte < n) {
        printf("[partes] copy %d picked (%d pts): TorBox torrent %d\n", ln->idx + 1, c->pontos, c->item);
        fflush(stdout);
        partes_pedir_item(&lista[ptFonte], c->item);
        ptAirOcupado = 0; ptAirItem = 0; ptAirUsenet = 0; ptAirMsg[0] = 0;
        ptCopias = 0; ptFocoPosto = 0; ptDesde = SDL_GetTicks(); ptAba = 0; ptRolAlvo = 0;
        partes_lista_limpar(&ptL); ptL.estado = PARTES_BUSCANDO; ptL.atual = -1; ptNLinhas = 0;
      }
    } else if (ln->tipo == PR_ARQ) {
      int f = ln->idx;
      if (!partes_lista_copiar(&ptEscolhaL, &ptL)) return 1;
      ptEscolhaFonte = ptFonte; ptEscolhaK = f;
      ptEscolhaGeracao = listaGeracao; ptEscolhaMarca = marcaFolha;
      printf("[partes] file %d of %d picked in the files list (%s)\n", f + 1, ptL.n,
             ptL.arq[f].tipo == PARTE_EP ? "part" : ptL.arq[f].tipo == PARTE_ESPECIAL ? "special" : "extra");
      fflush(stdout);
      ptAberto = 0; ptAirOcupado = 0; ptAirItem = 0; ptAirUsenet = 0; ptAirMsg[0] = 0;
      partes_cancelar();
      aberta = 0;
    }
  }
  return 1;
}
static void ponteiroPartesLinha(int row, int b) { (void)b; ptFoco = row; }
static void ponteiroPartesFora(int a, int b) {
  (void)a; (void)b;
  if (ptAberto) partes_cancelar();
  ptAberto = 0; ptAirOcupado = 0; ptAirItem = 0; ptAirUsenet = 0; ptAirMsg[0] = 0;
}
int stream_partes_escolheu(int *fonte, PartesLista *l, int *k) {
  return stream_partes_escolheu_marca(fonte, l, k, NULL);
}
#ifdef NV_SHOT_HOOKS
int stream_shot_partes_escolher(int fonte, const PartesLista *l, int k) {
  if (!l || fonte < 0 || fonte >= n || k < 0 || k >= l->n || !partes_lista_copiar(&ptEscolhaL, l)) return 0;
  ptEscolhaFonte = fonte; ptEscolhaK = k;
  ptEscolhaGeracao = listaGeracao; ptEscolhaMarca = marcaFolha;
  ptAberto = 0; aberta = 0;   // a escolha fecha a modal e a folha (PR_ARQ)
  return 1;
}
// Captura: "Arquivos desta fonte" com a lista pronta, sem rede nem conta.
int stream_shot_partes_abrir(int fonte, const PartesLista *l, int linha) {
  if (!l || fonte < 0 || fonte >= n || !partes_lista_copiar(&ptL, l)) return 0;
  ptShot = 1;
  ptAberto = 1; ptFonte = fonte; ptAba = 0; ptCopias = ptSemCopias = 0; ptRol = ptRolV = ptRolAlvo = 0;
  nv_limpar_texto(lista[fonte].provedor, ptProv, sizeof ptProv, NV_LIMPA_UMA_LINHA);
  ptMontar();
  ptFoco = linha < ptNLinhas ? linha : 0; ptFocoPosto = 1;
  return 1;
}
#endif
int stream_partes_escolheu_marca(int *fonte, PartesLista *l, int *k, unsigned *marca) {
  if (marca) *marca = 0;
  if (ptEscolhaFonte < 0) return 0;
  if (ptEscolhaGeracao != listaGeracao || ptEscolhaFonte >= n) {
    ptEscolhaFonte = -1;
    printf("[partes] the list changed under the pick; nothing to play\n");
    fflush(stdout);
    return 0;
  }
  if (fonte) *fonte = ptEscolhaFonte;
  if (l && !partes_lista_copiar(l, &ptEscolhaL)) { ptEscolhaFonte = -1; return 0; }
  if (k) *k = ptEscolhaK;
  if (marca) *marca = ptEscolhaMarca;
  ptEscolhaFonte = -1;
  return 1;
}
int stream_escolher_indice(int indice) {
  if(indice<0 || indice>=n)return 0;
  escolha=indice;escolhaGeracao=listaGeracao;aberta=0;return 1;
}
// HOLD OK ON A SOURCE = a small source menu (test build, webOS only, and only
// with "Audio from another version" on): "Use as audio" (what the BLUE key
// does) and, where TorBox lists the files, "Files of this version". With the
// setting off, or on a source the converter cannot read, the hold opens the
// files list exactly as before.
enum { FM_AUDIOEXT = 0, FM_FAIXAS, FM_ARQUIVOS, FM_SYNC, FM_TOCAR, FM_COPIAS, FM_PORQUE };
static int fmAberto, fmN, fmFoco, fmAcoes[8], fmMarcada, fmPrimeiro;   // labels frozen at open (they fade out unchanged)
static int fmIndice = -1;   // the source the menu is for
// "Choose audio track…": the version's header is read on a thread
// (audioext_sondar); its tracks become the menu's rows.
static int fmModoFaixas, fmSondaN = -2;
static unsigned fmSondaGer;
static AudioExtFaixa fmFaixas[AUDIOEXT_FAIXAS_MAX];
static char fmRotFaixa[AUDIOEXT_FAIXAS_MAX][120];
static float fmAnim;
static char fmUrl[NV_MEDIA_URL_MAX];   // the source by its link: the list can grow while the menu is open

static int fonteAceitaAudio(int i) {
#if !defined(NV_TPK) && !defined(__EMSCRIPTEN__)
  AudioExtEntrada e;
  if (!ajustes_audio_externo() || canalFolha || i < 0 || i >= n) return 0;
  stream_audioext_entrada(&lista[i], &e);
  if (e.cache < 0 && ajustes_audio_externo_ocultar_fora_cache()) return 0;   // Settings: versions out of cache hidden
  return e.temUrl && !e.hls && !e.naoVideo && !audioextSemDts(&e);
#else
  (void)i;
  return 0;
#endif
}
static int fonteTocando(int indice) {
  if (!player_aberto() || indice < 0 || indice >= n) return 0;
  const char *video = video_url_atual();
  return atual == indice || (video && *video && !strcmp(video, lista[indice].url));
}
static int fonteMenuAudio(int indice) {
  return fonteAceitaAudio(indice) && (!fonteTocando(indice) || audioext_marcada(lista[indice].url));
}
static int fonteSegurarAceita(int i) { return (fonTv() && i >= 0 && i < n) || linhaAceitaPartes(i) || fonteMenuAudio(i); }

// Mark (or unmark) source `i` as the audio source. While a video of this title
// plays, the choice applies at once (same as picking it in the audio menu) and
// the sheet closes back to the picture; otherwise it waits for the next source
// played for this title.
static void fonteMarcarAudio(int i) {
  const Stream *s;
  if (i < 0 || i >= n) return;
  s = &lista[i];
  if (!fonteAceitaAudio(i)) {
    if (player_aberto()) player_toast_ex(i18n("Nenhuma faixa disponível nesta fonte."), 2600, "aj_audio-lines", PLR_TOM_FALHA);
    return;
  }
  if (fonteTocando(i) && !audioext_marcada(s->url)) {
    player_toast_ex(i18n("This source is already playing."), 2600, "aj_audio-lines", PLR_TOM_INFO);
    return;
  }
  if (audioext_marcada(s->url)) {
    if (player_aberto() && audioext_tocando()) {
      audioext_original();
      player_toast_ex(i18n("Back to this file's own audio…"), 2500, "aj_audio-lines", PLR_TOM_INFO);
      aberta = 0;
    } else {
      audioext_alternar(s->url, s->cabecalhos, s->rotulo);
      if (player_aberto()) player_toast_ex(i18n("Áudio desmarcado"), 2600, "aj_audio-lines", PLR_TOM_FEITO);
    }
    return;
  }
  audioext_alternar(s->url, s->cabecalhos, s->rotulo);
  { AudioExtEntrada e;
    AudioExtIdent id;
    stream_audioext_entrada(s, &e);
    memset(&id, 0, sizeof id);
    snprintf(id.grupo, sizeof id.grupo, "%s", s->bingeGroup);
    snprintf(id.addon, sizeof id.addon, "%s", s->provedor);
    if (e.nIdiomas > 0) snprintf(id.idioma, sizeof id.idioma, "%s", e.idiomas[0]);
    id.altura = s->altura; id.codec = e.codec;
    audioext_lembrar_serie(&id); }
  if (player_aberto() && audioext_pedido(video_url_atual())) {
    audioext_escolher(s->url, s->cabecalhos, s->rotulo, "");
    player_toast_ex(i18n("Carregando…"), 2500, "aj_loader", PLR_TOM_INFO);
    aberta = 0;
  } else if (player_aberto())
    player_toast_ex(i18n("Áudio marcado. Toca com a próxima fonte."), 2600, "aj_audio-lines", PLR_TOM_FEITO);
}

// Na TV as folhas abertas a partir do menu da fonte voltam para ele.
static int subVolta, subVoltaFonte, subVoltaFoco;
static void fonteMenuAbrir(int i) {
  fmAberto = 1; fmFoco = 0; fmN = 0; fmAnim = 0;
  snprintf(fmUrl, sizeof fmUrl, "%s", lista[i].url);
  fmMarcada = audioext_marcada(lista[i].url);
  fmIndice = i;
  audioext_idioma_principal_definir(ling_audio());
  fmModoFaixas = 0; fmSondaN = -2;
  if (fonTv()) fmAcoes[fmN++] = FM_TOCAR;
  else if (linhaAceitaPartes(i)) fmAcoes[fmN++] = FM_ARQUIVOS;
  if (fonteMenuAudio(i)) fmAcoes[fmN++] = FM_AUDIOEXT;
  if (fonteMenuAudio(i) && !fonteTocando(i) && audioext_sonda_disponivel()) fmAcoes[fmN++] = FM_FAIXAS;
  if (audioext_tocando()) fmAcoes[fmN++] = FM_SYNC;
  if (fonTv()) {
    if (linhaAceitaPartes(i)) { fmAcoes[fmN++] = FM_ARQUIVOS; fmAcoes[fmN++] = FM_COPIAS; }
    fmAcoes[fmN++] = FM_PORQUE;
  }
  printf("[ext-audio] hold OK on source #%d (%s): source menu, %d option%s\n", i,
         lista[i].provedor[0] ? lista[i].provedor : "-", fmN, fmN == 1 ? "" : "s");
  fflush(stdout);
}
// The hold crossed its threshold on source `i`.
static void fonteSegurou(int i) {
  if ((fonTv() && i >= 0 && i < n) || fonteMenuAudio(i)) { subVolta = 0; fonteMenuAbrir(i); }
  else if (linhaAceitaPartes(i)) partesAbrirPainel(i);
}
static int fonteMenuIndice(void) {
  for (int i = 0; i < n; i++) if (!strcmp(lista[i].url, fmUrl)) return i;
  return -1;
}
static const char *fmCodecTexto(const char *c) {
  static const char *const m[][2] = { {"eac3","E-AC-3"}, {"ac3","AC-3"}, {"aac","AAC"}, {"dts","DTS"},
    {"truehd","TrueHD"}, {"opus","Opus"}, {"flac","FLAC"}, {"vorbis","Vorbis"}, {"mp3","MP3"} };
  for (size_t k = 0; k < sizeof m / sizeof *m; k++) if (!strcmp(c, m[k][0])) return m[k][1];
  return c;
}
// "Polski · E-AC-3 5.1 · Dubbing": the language, the codec and channels, and
// the file's track name when it says more than the release.
static void fmMontarFaixas(void) {
  for (int k = 0; k < fmSondaN && k < AUDIOEXT_FAIXAS_MAX; k++) {
    const AudioExtFaixa *f = &fmFaixas[k];
    const char *lg = f->idioma[0] ? i18n(ling_nome(f->idioma)) : i18n("Faixa");
    char info[48];
    if (!audioinfo_texto(f->codec, f->canais, 0, info, sizeof info)) {
      const char *ch = audioinfo_canais(f->canais);
      snprintf(info, sizeof info, "%s%s%s", fmCodecTexto(f->codec), ch[0] ? " " : "", ch);
    }
    if (f->titulo[0] && strlen(f->titulo) < 40)
      snprintf(fmRotFaixa[k], sizeof fmRotFaixa[k], "%s \xc2\xb7 %s \xc2\xb7 %s", lg, info, f->titulo);
    else snprintf(fmRotFaixa[k], sizeof fmRotFaixa[k], "%s \xc2\xb7 %s", lg, info);
    // This file's language: "Match automatically" compares this track.
    { const char *ip = audioext_idioma_principal();
      size_t u = strlen(fmRotFaixa[k]);
      if (ip[0] && f->idioma[0] && ling_casa(f->idioma, ip) && u + 4 < sizeof fmRotFaixa[k])
        snprintf(fmRotFaixa[k] + u, sizeof fmRotFaixa[k] - u, " \xc2\xb7 %s", i18n("Sincronização")); }
  }
}
static int fmLinhas(void) {
  if (!fmModoFaixas) return fmN;
  return fmSondaN > 0 ? fmSondaN : 1;   /* "Reading…" or "Could not read" */
}
// The version with one of its tracks: marked like "Use as audio", the track
// set on the mark; while this title plays it switches now.
static void fonteMarcarFaixa(int i, const AudioExtFaixa *f) {
  const Stream *s = &lista[i];
  if (!fonteAceitaAudio(i)) return;
  if (fonteTocando(i)) {
    player_toast_ex(i18n("This source is already playing."), 2600, "aj_audio-lines", PLR_TOM_INFO);
    return;
  }
  if (!audioext_marcada(s->url)) audioext_alternar(s->url, s->cabecalhos, s->rotulo);
  { AudioExtEntrada e;
    AudioExtIdent id;
    stream_audioext_entrada(s, &e);
    memset(&id, 0, sizeof id);
    snprintf(id.grupo, sizeof id.grupo, "%s", s->bingeGroup);
    snprintf(id.addon, sizeof id.addon, "%s", s->provedor);
    snprintf(id.idioma, sizeof id.idioma, "%.7s", f->idioma);
    id.altura = s->altura; id.codec = e.codec;
    audioext_lembrar_serie(&id);
    audioext_lembrar_faixa_serie(f); }   // and this very track, for the next episodes
  if (player_aberto() && audioext_pedido(video_url_atual())) {
    audioext_escolher(s->url, s->cabecalhos, s->rotulo, "");
    audioext_definir_faixa(f->stream);
    player_toast_ex(i18n("Carregando…"), 2500, "aj_loader", PLR_TOM_INFO);
    aberta = 0;
  } else {
    audioext_definir_faixa(f->stream);
    if (player_aberto()) player_toast_ex(i18n("Áudio marcado. Toca com a próxima fonte."), 2600, "aj_audio-lines", PLR_TOM_FEITO);
  }
}
static void fonteMenuEscolher(void) {
  int i = fonteMenuIndice();
  if (fmModoFaixas) {
    if (fmSondaN > 0 && fmFoco >= 0 && fmFoco < fmSondaN && i >= 0) { fmAberto = 0; fonteMarcarFaixa(i, &fmFaixas[fmFoco]); }
    else if (fmSondaN == -1) fmAberto = 0;
    return;
  }
  int acao = fmFoco >= 0 && fmFoco < fmN ? fmAcoes[fmFoco] : -1;
  if (acao == FM_FAIXAS && i >= 0) {
    fmModoFaixas = 1; fmFoco = 0; fmSondaN = -2;
    fmSondaGer = audioext_sondar(lista[i].url, lista[i].cabecalhos);
    return;
  }
  fmAberto = 0;
  if (acao == FM_SYNC) { audioext_dopasuj_pedir(); return; }
  if (i < 0) return;
  if (fonTv() && (acao == FM_ARQUIVOS || acao == FM_COPIAS || acao == FM_PORQUE)) { subVolta = 1; subVoltaFonte = i; subVoltaFoco = fmFoco; }
  if (acao == FM_TOCAR) { stream_escolher_indice(i); return; }
  if (acao == FM_PORQUE) { detalheAbrir(&lista[i]); return; }
  if (acao == FM_COPIAS && linhaAceitaPartes(i)) { partesAbrirPainel(i); subCopias = subDireto = 1; return; }
  if (acao == FM_AUDIOEXT) fonteMarcarAudio(i);
  else if (acao == FM_ARQUIVOS && linhaAceitaPartes(i)) partesAbrirPainel(i);
}
static const char *fonteMenuRotulo(int r, const char **icone) {
  if (fmModoFaixas) {
    *icone = "pl_audio-lines";
    if (fmSondaN == -2) return i18n("Carregando…");
    if (fmSondaN <= 0) { *icone = "aj_triangle-alert"; return i18n("Nenhuma faixa disponível nesta fonte."); }
    return fmRotFaixa[r];
  }
  if (fmAcoes[r] == FM_TOCAR) { *icone = "pl_play-f"; return i18n("Reproduzir"); }
  if (fmAcoes[r] == FM_COPIAS) { *icone = "aj_copy"; return i18n("Escolher outra cópia"); }
  if (fmAcoes[r] == FM_PORQUE) { *icone = "aj_info"; return i18n("Por que esta fonte?"); }
  if (fmAcoes[r] == FM_SYNC) { *icone = "pl_audio-lines"; return i18n("Sincronizar áudio automaticamente"); }
  if (fmAcoes[r] == FM_FAIXAS) { *icone = "aj_list-video"; return i18n("Áudio"); }
  if (fmAcoes[r] == FM_ARQUIVOS) { *icone = "aj_folders"; return i18n("Arquivos desta fonte"); }
  if (fmMarcada) { *icone = "pl_eye-off"; return i18n("Parar de usar como áudio"); }
  *icone = "pl_audio-lines";
  // Another cut than the source playing: said before it is picked.
  { const Stream *v = fmIndice >= 0 && fmIndice < n ? &lista[fmIndice] : NULL;
    const Stream *at = atual >= 0 && atual < n ? &lista[atual] : NULL;
    static char rot[160];
    if (v && at && v != at && stream_outro_corte(v, at)) {
      const char *ed = stream_edicao(v);
      char c[96];
      snprintf(c, sizeof c, "%s", ed ? ed : i18n("Outro corte"));
      snprintf(rot, sizeof rot, "%s \xc2\xb7 %s", i18n("Usar como áudio"), c);
      *icone = "aj_triangle-alert";
      return rot;
    }
    // Whole-file download of a version over 20 GB (Settings: warn about large files).
    if (v && ajustes_audio_externo_avisar_grande() && !ajustes_audio_externo_so_audio()) {
      AudioExtEntrada e;
      stream_audioext_entrada(v, &e);
      if (e.bytes > UINT64_C(20000000000)) {
        snprintf(rot, sizeof rot, "%s \xc2\xb7 %s", i18n("Usar como áudio"), i18n("Arquivo grande"));
        *icone = "aj_triangle-alert";
        return rot;
      }
    } }
  return i18n("Usar como áudio");
}
static int fonteMenuEvento(const SDL_Event *e) {
  SDL_Keycode k;
  if (!fmAberto) return 0;
  if (e->type != SDL_KEYDOWN) return 1;   // the KEYUP of the hold that opened it, too
  k = e->key.keysym.sym;
  if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE || k == SDLK_DELETE) {
    if (fmModoFaixas) { audioext_sonda_cancelar(); fmModoFaixas = 0; fmFoco = 0; return 1; }   /* back to the actions */
    fmAberto = 0; return 1;
  }
  // The held OK that opened the menu keeps repeating: not a choice.
  if (e->key.repeat && (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE)) return 1;
  if (k == SDLK_UP && fmFoco > 0) fmFoco--;
  else if (k == SDLK_DOWN && fmFoco < fmLinhas() - 1) fmFoco++;
  else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) fonteMenuEscolher();
#if !defined(NV_TPK) && !defined(__EMSCRIPTEN__)
  else if (!fmModoFaixas && ((int)e->key.keysym.scancode == NV_SCANCODE_BLUE || k == SDLK_F4)) {
    for (int row = 0; row < fmN; row++) if (fmAcoes[row] == FM_AUDIOEXT) { fmFoco = row; fonteMenuEscolher(); break; }
  }
#endif
  return 1;
}
static void ponteiroFonteMenu(int r, int b) { (void)b; if (fmAberto) fmFoco = r; }
static void ponteiroFonteMenuEscolher(int r, int b) { (void)b; if (fmAberto) { fmFoco = r + fmPrimeiro; fonteMenuEscolher(); } }
static void ponteiroFonteMenuFoco(int r, int b) { (void)b; if (fmAberto) fmFoco = r + fmPrimeiro; }
static void ponteiroFonteMenuFora(int a, int b) { (void)a; (void)b; fmAberto = 0; }

// O toque curto (ou o OK de sempre) numa linha da lista: a mesma acao de antes.
static int fonTvSubEvento(const SDL_Event *e);
static void fonTvVertical(int baixo);
static void okNaLinha(void) {
  int i = filtrado(foco);
  if (i >= 0)stream_escolher_indice(i);
  else if (i <= -2) {
    OndeVer o;
    if (ondever_item(alvoPedido,-i-2,&o) && ondever_abrir(o.nome)!=ONDE_INFO) aberta=0;
  }
}

void stream_folha_evento(const SDL_Event *e) {
  if (e->type == SDL_KEYDOWN && e->key.keysym.sym != SDLK_LEFT && e->key.keysym.sym != SDLK_RIGHT) abaAssentar();
  if (canaisFolha) { if(aberta)canaisEvento(e);return; }
  if (e->type == SDL_WINDOWEVENT && (e->window.event == SDL_WINDOWEVENT_FOCUS_LOST ||
      e->window.event == SDL_WINDOWEVENT_HIDDEN)) recarregarFonteConfirmacao = 0;
  if (aberta && recarregarFonteConfirmacao && e->type == SDL_KEYUP) {
    if (e->key.keysym.sym != recarregarFonteConfirmacao) return;
    recarregarFonteConfirmacao = 0;
    if (grupo == -1 && botaoDe(foco) == BT_RECARREGAR_FONTE && recarregarFontePode() &&
        player_recarregar_fonte(recarregarFonteContexto)) {
      escolha = -1; recarregar = 0; aberta = 0;
    }
    return;
  }
  if(aberta && fonTvSubEvento(e)) return;
  if(aberta && detalheEvento(e)) return;
  if(aberta && partesEvento(e)) return;
  if(aberta && fonteMenuEvento(e)) return;
  // SEGURAR OK NUMA FONTE (so onde partes_disponivel): o OK arma no KEYDOWN e
  // so age no KEYUP. Linha que nao aceita (canal, "Onde ver", cabecalho) segue
  // o caminho de antes, com o OK no KEYDOWN.
  if (aberta && grupo == 1 && (e->type == SDL_KEYDOWN || e->type == SDL_KEYUP)) {
    switch (ctxhold_evento(&folhaHold, e, fonteSegurarAceita(filtrado(foco)))) {
      case CTXH_CONSUMIDO:
        // OK afundou numa fonte: a busca comeca ja, na lista da memoria, para a
        // modal abrir pronta se o dedo segurar.
        if (e->type == SDL_KEYDOWN && !e->key.repeat && folhaHold.armado) {
          int i = filtrado(foco);
          if (linhaAceitaPartes(i)) partes_pedir_cedo(&lista[i], nomeFolha);
        }
        return;
      case CTXH_TOQUE: okNaLinha(); return;
      case CTXH_LONGO: fonteSegurou(filtrado(foco)); return;
      default: break;
    }
  }
#ifdef NV_TOUCH_UI
  if (toquerol_navegacao(e)) { toquerol_limpar(&toqueFontes); toquerol_limpar(&toqueFontesAbas); }
#endif
  if(!aberta || e->type!=SDL_KEYDOWN) return;
  SDL_Keycode k=e->key.keysym.sym;
  if (recarregarFonteConfirmacao && k != recarregarFonteConfirmacao)
    recarregarFonteConfirmacao = 0;
  if(k==SDLK_ESCAPE || k==SDLK_AC_BACK || k==SDLK_BACKSPACE || k==SDLK_DELETE ||
     (int)e->key.keysym.scancode == NV_SCANCODE_BACK) {
    aberta=0;
    if (modoSalaF10() && !modoVodGuia()) f10SalaFecharM1d(f10SurfM1dAgora);
    return;
  }
  if(k==SDLK_r) {recarregar=1;return;}
  // Test build: BLUE (or F4) = "Use as audio" of the hold-OK menu on the
  // source in focus (fonteMarcarAudio). The webOS converter and the Android player play it.
#if !defined(NV_TPK) && !defined(__EMSCRIPTEN__)
  if(grupo==1 && !canalFolha && !e->key.repeat && ajustes_audio_externo() &&
     ((int)e->key.keysym.scancode==NV_SCANCODE_BLUE || k==SDLK_F4)) {
    int i=filtrado(foco);
    if(i>=0) fonteMarcarAudio(i);
    return;
  }
#endif
  montar(automaticaDaFolha());
  int nf=nOrdem;
  if(grupo==1 && stream_detalhe_tecla_abre(e)) {
    int i=filtrado(foco);
    if(i>=0) detalheAbrir(&lista[i]);
    return;
  }
  // A tall card consumes vertical keys until its top/bottom has been read.
  if (grupo==1 && ajustes_fonte_texto_addon() && filtrado(foco)>=0 &&
      (k==SDLK_UP || k==SDLK_DOWN)) {
    float max=fmaxf(0,alturaLinha(filtrado(foco),automaticaDaFolha(),1)-areaLista());
    float step=fmaxf(28,areaLista()*.75f);
    if (k==SDLK_DOWN && max>0 && (addonRol<max || rolagem<linhaTopo(foco)+max-1)) {
      addonRol=fminf(max,addonRol+step); return;
    }
    if (k==SDLK_UP && max>0 && (addonRol>0 || rolagem>linhaTopo(foco)+1)) {
      addonRol=fmaxf(0,addonRol-step); return;
    }
  }
  addonRolFim=k==SDLK_UP;
  // Left/Right switches providers even when a header target lies to the side.
  int dicaVertical = !modoFolhaPolida() && fraseDicaChips() && (grupo==2 ||
      (grupo==1 && foco==0 && k==SDLK_UP) || (grupo==0 && k==SDLK_DOWN));
  if ((k==SDLK_UP || k==SDLK_DOWN) && fonTv()) { fonTvVertical(k==SDLK_DOWN); return; }
  // Dentro da lista cima e baixo andam pelo indice. A busca por retangulo so
  // conhece as linhas desenhadas: com a de cima fora do recorte, ela saltava
  // para os botoes em vez de rolar.
  int naLista = grupo==1 && ((k==SDLK_UP && foco>0) || (k==SDLK_DOWN && foco<nf-1));
  if(k!=SDLK_LEFT && k!=SDLK_RIGHT && !dicaVertical && !naLista && navigationMove(k))return;
  // Nas folhas polidas as abas vem antes dos botoes.
  // ORDEM DO FOCO na folha classica, de cima: fileira de botoes (grupo -1) -> abas de addon
  // (grupo 0) -> lista (grupo 1). CIMA na primeira linha vai as abas; CIMA
  // nas abas vai ao ultimo botao (Fechar, o mais perto do canto); BAIXO desce
  // na mesma ordem. ESQUERDA/DIREITA andam dentro da fileira de botoes, e nas
  // abas e na lista trocam de aba. Voltar fecha a folha de qualquer grupo.
  // `foco` e indice de BOTAO no cabecalho e de LINHA na lista: ao trocar de
  // grupo ele recomeca, senao descer do quarto botao caia na quarta linha.
  if(k==SDLK_UP) {
    if(grupo==1 && foco>0) foco--;
    else if (modoFolhaPolida()) {
      if (grupo==1) { grupo=-1; foco=0; }
      else if (grupo==-1) { grupo=0; foco=0; }
    } else {
      if(grupo==1) grupo=fraseDicaChips()?2:0;
      else if(grupo==2) grupo=0;
      else if(grupo==0) {
        grupo=-1;
        foco=0;
      }
    }
  }
  if(k==SDLK_DOWN) {
    if (modoFolhaPolida()) {
      if (grupo==0) { grupo=-1; foco=0; }
      else if (grupo==-1) { grupo=1; foco=0; }
      else if (foco<nf-1) foco++;
    } else {
      if(grupo==-1) grupo=0;
      else if(grupo==0) {grupo=fraseDicaChips()?2:1;foco=0;}
      else if(grupo==2) {grupo=1;foco=0;}
      else if(foco<nf-1) foco++;
    }
  }
  // ESQUERDA/DIREITA NUMA FONTE TROCAM A ABA DE ADDON (dono, 02/10), como no
  // seletor: a lista nao tem nada na horizontal, e subir ate as abas para
  // trocar de addon eram duas teclas a mais a cada troca.
  if(grupo>=0 && (k==SDLK_LEFT || k==SDLK_RIGHT)) {
    filtroServidor = -1;
    int position = tabPosition(abaAlvo) + (k == SDLK_RIGHT ? 1 : -1);
    if (position < -1) position = -1;
    if (position >= nProvedores) position = nProvedores - 1;
    // A pilula responde ja; a lista antiga some antes e a nova entra pelo lado
    // da aba. Com a tecla presa so a aba em que ela para monta a lista.
    abaAlvo = tabAt(position); abaToque = 0.0f;
    if (anim_dt_quadro <= 0.0f || anim_politica_reduzida) abaAssentar();
  }
  if(grupo==-1 && (k==SDLK_LEFT || k==SDLK_RIGHT)) {
    foco+=k==SDLK_RIGHT?1:-1;
    if(foco<0) foco=0;
    if(foco>=nBotoes()) foco=nBotoes()-1;
  }
  if ((k==SDLK_RETURN || k==SDLK_KP_ENTER) && grupo > 0 && fonTvP2pSai()) { fonTvP2pAbrir(); return; }
  if(k==SDLK_RETURN || k==SDLK_KP_ENTER) {
    if(grupo==-1) {
      switch(botaoDe(foco)) {
        case BT_RECARREGAR: recarregar=1; break;
        case BT_AIO: {
          const char *tipoAio = strchr(alvoPedido, ':') ? "series" : "movie";
          int alvoAio = aioInstanciaAlvo();
          if (aioui_inspecionar_em && alvoAio >= 0) aioui_inspecionar_em(alvoAio, alvoPedido, tipoAio);
          else aioui_inspecionar(alvoPedido, tipoAio);
          break;
        }
        case BT_AIO_GERENCIAR: {
          int alvoAio = aioInstanciaAlvo();
          if (alvoAio >= 0) {
            if (aioui_selecionar_instancia) aioui_selecionar_instancia(alvoAio);
            aioui_abrir(alvoAio);
          }
          break;
        }
        case BT_RECARREGAR_FONTE:
          if (!e->key.repeat && !recarregarFonteConfirmacao && recarregarFontePode())
            recarregarFonteConfirmacao = k;
          break;
        // Fecha a folha junto: a imagem volta (ou nao) na propria tela do
        // player, e deixar a folha aberta em cima esconderia o resultado.
        case BT_SEM_HDR:    if (video_pode_forcar_sdr()) { vtregenvio_resultado(VTR_TELA_PRETA, 0); video_forcar_sdr(); aberta=0; } break;
        case BT_SO_MP4:     soMp4 = !soMp4; rolagem=0;velRol=0; break;
        case BT_CACHE:      soCache = !soCache; rolagem=0;velRol=0; break;
        case BT_DUB:        soDub = !soDub; rolagem=0;velRol=0; break;
        default:            aberta=0; break;
      }
    }
    else if(grupo==0) {grupo=1;foco=0;}
    else if(grupo==2) limparChips();
    else if (!vazioF11Acao()) okNaLinha();
  }
}
// A SOURCE FOCUSED 1 s (2.0.9, owner 18/11): the app's hook runs once for that
// row (the early TorBox lookup, tbabrir.h). The row is followed by its source
// (URL + file name), not by its index: the list grows and reorders while
// add-ons answer.
#define FOCO_DEMORADO_MS 1000u
static void focoDemorado(Uint32 agora) {
  static char chave[640];
  static int feito;
  static Uint32 desde;
  char k[640] = "";
  int i = aberta && grupo == 1 && !detAberto && !ptAberto ? filtrado(foco) : -1;
  const Stream *s = i >= 0 ? stream_item(i) : NULL;
  if (s) snprintf(k, sizeof k, "%.511s|%.120s", s->url[0] ? s->url : s->infoHash, s->arquivo);
  if (strcmp(k, chave)) { snprintf(chave, sizeof chave, "%s", k); desde = agora; feito = 0; return; }
  if (!s || feito || agora - desde < FOCO_DEMORADO_MS || !stream_foco_demorado) return;
  feito = 1;
  stream_foco_demorado(s);
}
static void folhaPasso(float dt, Uint32 agora);
void stream_folha_atualizar(float dt, Uint32 agora) {
  folhaTrechoAbrir();
  folhaPasso(dt, agora);
  folhaTrechoFechar();
}
static void folhaPasso(float dt, Uint32 agora) {
  focoDemorado(agora);
  if (canaisFolha) { canaisAtualizar(dt);return; }
  if (abaAlvo != filtro || abaSai > 0.0f) {
    abaToque += dt;
    if (abaAlvo != filtro) abaSai = anim_rampa(abaSai, 1.0f, dt, FOLHA_ABA_SAI_MS);
    if (abaSai >= 1.0f && abaToque * 1000.0f >= FOLHA_ABA_SAI_MS) abaAssentar();
    if (abaAlvo == filtro) abaSai = 0.0f;
  }
  int nf;
  f10SurfM1dAgora = agora;
  if (aberta || anim > 0.001f || f10SurfM1d.active) {
    if (!modoFolhaPolida()) medirCabecalho();   // a polida tem cabecalho proprio
    folhaGeometria();
  }
  if (modoVodGuia()) {
    if (f10SurfM1dEraAberta && !aberta) f10SalaFecharM1d(agora);
    f10_surf_reset(&f10SurfM1d);
    f10SurfM1dArmed = 0;
    vodPasso(agora);
  } else if (modoSalaF10()) {
    const int red = ajustes_animacoes_reduzidas();
    if (aberta && f10SurfM1dArmed) {
      f10_surf_open(&f10SurfM1d, (uint64_t)agora);
      f10SurfM1dArmed = 0;
      f10SurfM1dEraAberta = 1;
    } else if (!aberta && f10SurfM1dEraAberta) {
      f10SalaFecharM1d(agora);
    }
    if (f10SurfM1d.active) {
      F10Frame frM1d = f10_surf_eval(&f10SurfM1d, (uint64_t)agora, red);
      anim = (float)frM1d.g;
    } else if (!aberta) {
      anim = 0.0f;
    }
  } else {
    if (f10SurfM1dEraAberta && !aberta) f10SalaFecharM1d(agora);
    f10_surf_reset(&f10SurfM1d);
    f10SurfM1dArmed = 0;
    if (modoFolhaVod()) {   // F11-13, M6: a folha do player nasce da Ilha
      static PlrCurvaAnim curva;
      anim = passoCurvaAnim(&curva, anim, aberta, PLR_CURVA_ABRE_MS, PLR_CURVA_FECHA_MS, dt,
                            anim_politica_reduzida || ajustes_animacoes_reduzidas());
    } else anim=anim_mola(anim,aberta?1:0,dt,NV_MOLA_TELA);
  }
  if(!aberta) {
    detAberto=0;
    if (ptAberto) partes_cancelar();
    ptAberto=0; ptAirOcupado=0; ptAirItem=0; ptAirUsenet=0; ptAirMsg[0]=0;
    fmAberto=0; ctxhold_cancelar(&folhaHold);
    if (anim <= 0.005f) {
      if (folhaVod) atomic_fetch_add(&folhaRevisao, 1);
      folhaSala = 0.0f; folhaVod = 0; vodPara = -1.0f; vodPos = 1.0f;
    }
  }
  ptAnim=anim_mola(ptAnim,ptAberto?1:0,dt,NV_MOLA_TELA);
  fmAnim=anim_mola(fmAnim,fmAberto?1:0,dt,NV_MOLA_TELA);
  if (fmAberto && fmModoFaixas && fmSondaN == -2) {
    int nf = audioext_sonda_resultado(fmSondaGer, fmFaixas, AUDIOEXT_FAIXAS_MAX);
    if (nf != -2) { fmSondaN = nf; fmFoco = 0; fmMontarFaixas(); }
  }
  if (ptAberto) {
    int e = partes_resultado(NULL);
#ifdef NV_SHOT_HOOKS
    if (ptShot) e = ptL.estado;
#endif
    if (e != ptL.estado) {
      if (e == PARTES_VAZIO) partes_lista_limpar(&ptL);
      else e = partes_resultado(&ptL);
      ptFocoPosto = 0;
      ptMontar();
    }
    // O resultado do Airlock: so vale para o item que esta na modal (o pedido
    // pode ter saido de outra copia, ou de uma abertura anterior da modal).
    if (ptAirOcupado) {
      int lig = 0, r = partes_airlock_estado(&lig, ptAirMsg, sizeof ptAirMsg);
      if (r != 0) {
        ptAirOcupado = 0;
        if (ptAirItem != ptL.item || ptAirUsenet != ptL.usenet) ptAirMsg[0] = 0;
        else if (r == 1) ptL.airlock = lig;
        else if (!ptAirMsg[0]) snprintf(ptAirMsg, sizeof ptAirMsg, "%s", "Não foi possível agora. Tente novamente.");
      }
    }
    if (e == PARTES_PRONTO && !ptFocoPosto) {
      // Abre na aba e na linha do arquivo que toca (ou o da fonte).
      int t = ptTocando(), f = t >= 0 ? t : ptL.atual;
      ptAba = 0; ptCopias = 0;
      ptAbas();
      if (f >= 0 && f < ptL.n) for (int a2 = 0; a2 < ptNAbas; a2++) if (ptAbaTipos[a2] == ptL.arq[f].tipo) ptAba = a2;
      ptMontar();
      ptFoco = f >= 0 ? ptLinhaDoArquivo(f) : -1;
      if (ptFoco < 0) { ptFoco = ptPrimeira(); for (int r = 0; r < ptNLinhas; r++) if (ptLinhas[r].tipo == PR_ARQ) { ptFoco = r; break; } }
      ptFocoPosto = 1;
      if (subCopias) { subCopias = 0; if (ptL.nCopias > 0) { ptCopias = 1; ptMontar(); ptFoco = 0; ptRolAlvo = 0; for (int c = 0; c < ptL.nCopias; c++) if (ptL.copias[c].item == ptL.item) ptFoco = c; } else ptSemCopias = 1; }
    } else if (e == PARTES_ESCOLHER && !ptFocoPosto) { ptFoco = 0; ptFocoPosto = 1; }
    if (ptFoco >= ptNLinhas) ptFoco = ptNLinhas > 0 ? ptNLinhas - 1 : 0;
    { float alvo = ptRolAlvo, jan = ptJanela();
      float topo = ptNLinhas ? ptLinhas[ptFoco].y : 0, lh = ptNLinhas ? ptLinhas[ptFoco].h : PT_LINHA_H;
      // O separador logo acima da linha focada aparece junto.
      if (ptFoco > 0 && ptLinhas[ptFoco - 1].tipo == PR_TEMPORADA) topo = ptLinhas[ptFoco - 1].y;
      float fundo = ptNLinhas ? ptLinhas[ptFoco].y + lh : lh;
      if (topo < alvo) alvo = topo;
      if (fundo > alvo + jan) alvo = fundo - jan;
      if (alvo < 0) alvo = 0;
      ptRolAlvo = alvo;
      ptRol = anim_mola2(&ptRolV, ptRol, ptRolAlvo, dt, NV_MOLA2_SCROLL); }
  }
  // O dedo ainda segura OK numa fonte: no limiar abre a lista de arquivos.
  if (aberta && !ptAberto && !fmAberto && grupo == 1 && ctxhold_passo(&folhaHold, agora, 1)) {
    fonteSegurou(filtrado(foco));
    ctxhold_cancelar(&folhaHold);
  }
  detAnim=anim_mola(detAnim,detAberto?1:0,dt,NV_MOLA_TELA);
  { float max=detAlt>0?detAlt:0; if(detRolAlvo>max) detRolAlvo=max;
    detRol = anim_mola2(&detRolV, detRol, detRolAlvo, dt, NV_MOLA2_SCROLL); }
  // FOLHA FECHADA E JA FORA DA TELA: nada a montar. Esta funcao roda todo
  // quadro em qualquer tela (app.c), e montar + stream_automatico percorrem
  // a lista inteira de fontes duas vezes: MEDIDO no Mac (06/10/2026), 1 ms
  // por quadro na pagina do titulo com 201 fontes e a folha fechada (~97% do
  // `upd`). Abrir (stream_folha_abrir), as teclas e o desenho montam de novo
  // por conta propria; o foco pedido com a folha fechada era sobrescrito ao
  // abrir, entao sai daqui tambem.
  if (!aberta && anim < .005f) { focoFixo = -1; return; }
  folhaGeometria();
  // #205: a carta em foco que um fio de conferencia acabou de achar fora do
  // cache deixa o grupo por um lugar atras dos cached do seu grupo. Prender o
  // foco pelo indice ANTES do montar, com o Y da linha como ela esta agora —
  // depois do montar o focoFixo e reposto na linha nova (o mesmo padrao de
  // stream_lista_acrescentar).
  // The list cache check moved rows: the focused card stays where it is.
  if (atomic_exchange(&loteFoco, 0) && aberta && grupo == 1 && foco >= 0 && foco < nOrdem &&
      filtrado(foco) >= 0) {
    focoFixo = filtrado(foco);
    focoFixoY = linhaTopo(foco);
  }
  { int fl = atomic_exchange(&foraCacheFoco, -1);
    if (fl >= 0 && aberta && grupo == 1 && filtrado(foco) == fl) {
      focoFixo = fl;
      focoFixoY = foco >= 0 && foco < nOrdem ? linhaTopo(foco) : 0;
    } }
  montar(automaticaDaFolha());
  nf=nOrdem;
  if(grupo==2 && !fonTv() && !fraseDicaChips()) grupo=0;
  if(grupo==1 && foco>=nf) foco=nf>0?nf-1:0;
  {
    int linha = grupo==1 ? foco : -1;
    if (linha != focoVisto) {
      addonRol=0;
      if (addonRolFim && linha>=0 && filtrado(linha)>=0 && ajustes_fonte_texto_addon())
        addonRol=fmaxf(0,alturaLinha(filtrado(linha),automaticaDaFolha(),1)-areaLista());
      addonRolFim=0;
      linhaAnt = focoVisto; abreAnt = abreFoco; abreFoco = 0; focoVisto = linha;
    }
  }
  abreFoco = anim_mola(abreFoco, 1, dt, NV_MOLA_TELA);
  abreAnt  = anim_mola(abreAnt, 0, dt, NV_MOLA_TELA);
  melhorFolha = automaticoDaFolhaModo();
  montar(automaticaDaFolha());
  if (focoFixo >= 0) {
    int r = grupo == 1 ? linhaDe(focoFixo) : -1;
    if (r >= 0) {
#ifdef NV_TOUCH_UI
      if (!toquerol_livre(&toqueFontes))
#endif
      rolagem += linhaTopo(r) - focoFixoY;
      foco = r; focoVisto = r;
    }
    focoFixo = -1;
  }
#ifdef NV_TOUCH_UI
  if (toquerol_livre(&toqueFontes)) {
    rolagem = toquerol_clamp(rolagem, 0, fmaxf(0, alturaTotal - areaLista() + 40)); velRol = 0;
    if (modoVodCompacto()) vodBordasAtualizar(dt, 1);
    return;
  }
#endif
  rolagem=anim_mola2(&velRol,rolagem,alvoRolagem(),dt,NV_MOLA2_SCROLL);
  if (modoVodCompacto()) vodBordasAtualizar(dt, 0);
}
int stream_folha_escolheu(int *out) {
  if (canaisFolha) return 0;
  if(escolha<0) return 0;
  // A resposta da busca pode substituir a lista entre o OK e este quadro.
  // O indice escolhido so vale na mesma lista e para o alvo pedido.
  if (escolha >= n || escolhaGeracao != listaGeracao ||
      (alvoPedido[0] && !stream_lista_do_alvo(alvoPedido))) {
    stream_folha_abrir();
    return 0;
  }
  if(out) *out=escolha;
  escolha=-1;return 1;
}
static struct {GfxRect rect; int group,id;} navigation[512];
static int navigationCount;
static int navigationMove(SDL_Keycode key){
  if(key!=SDLK_UP&&key!=SDLK_DOWN&&key!=SDLK_LEFT&&key!=SDLK_RIGHT)return 0;
  GfxRect rects[512];int current=-1;
  int skipClose=(grupo==0 && key==SDLK_UP && nBotoes()>1);
  for(int i=0;i<navigationCount;i++){
    rects[i]=(skipClose && navigation[i].group==-1 && botaoDe(navigation[i].id)==BT_FECHAR)
             ? (GfxRect){0} : navigation[i].rect;
    if(navigation[i].group==grupo&&navigation[i].id==(grupo==0?filtro:foco))current=i;
  }
  int next=focus_rect_nearest(rects,navigationCount,current,(key==SDLK_RIGHT)-(key==SDLK_LEFT),(key==SDLK_DOWN)-(key==SDLK_UP));
  if(next<0||next==current)return 0;
  if(skipClose && navigation[next].group==-1 && botaoDe(navigation[next].id)==BT_FECHAR)return 0;
  grupo=navigation[next].group;
  if(grupo==0){
    if(filtro!=navigation[next].id){filtroServidor=-1;foco=0;rolagem=0;velRol=0;vodRolAlvo=0;vodBordaPronta=0;}
    filtro=abaAlvo=navigation[next].id;
  }else foco=navigation[next].id;
  return 1;
}
// PONTEIRO (#99): as mesmas variaveis das setas (grupo, foco, filtro). O
// provedor so troca no CLIQUE — trocar ao passar por cima mudaria a lista
// debaixo da mao. Clicar fora do painel fecha, como o Voltar.
static void ponteiroFolhaBotao(int i, int b) { (void)b; grupo = -1; foco = i; }
static void ponteiroFolhaDica(int i, int b) { (void)i; (void)b; grupo = 2; }
static void ponteiroFolhaDicaClick(int i, int b) { (void)i; (void)b; grupo = 2; limparChips(); }
static void ponteiroFolhaLinha(int row, int b) { (void)b; grupo = 1; foco = row; }
static void ponteiroFolhaFiltro(int i, int b) {
#ifdef NV_TOUCH_UI
  toquerol_limpar(&toqueFontes);
#endif
  (void)b;
  if (i < -1 || i >= nProvedores) return;
  filtroServidor = -1; filtro = abaAlvo = i; foco = 0; rolagem = 0; velRol = 0; vodRolAlvo = 0; vodBordaPronta = 0; grupo = 1;
}
#undef ponteiro_alvo
static void navigationTarget(float x,float y,float w,float h,PonteiroFn fn,PonteiroFn activate,int a,int b){
  int group=fn==ponteiroFolhaBotao?-1:fn==ponteiroFolhaLinha?1:fn==ponteiroFolhaDica?2:activate==ponteiroFolhaFiltro?0:-99;
  if(group!=-99&&navigationCount<512){navigation[navigationCount].rect=(GfxRect){x,y,w,h};navigation[navigationCount].group=group;navigation[navigationCount++].id=a;}
  ponteiro_alvo(x,y,w,h,fn,activate,a,b);
}
#define ponteiro_alvo navigationTarget
static void ponteiroFolhaFora(int a, int b) { (void)a; (void)b; aberta = 0; }

// Availability lives in its own tab so asynchronous responses cannot shift
// source indexes, focus or an in-progress debrid resolution.
//
// A LINHA DO SERVICO E A LINHA DA FONTE (dono, 03/10: "no source, a aba de
// streaming ta fora do padrao"). Era um cartao proprio: fundo em toda linha,
// foco num bloco CHEIO de acento com halo, logo a esquerda empurrando o
// texto para fora da coluna das outras abas e a acao numa terceira linha.
// Agora e a mesma anatomia da fonte: nome no TXT_CALLOUT na coluna `tx`,
// linha de apoio cinza onde a fonte tem os selos, e a coluna da direita com
// a marca do servico (as cores da marca ficam, como as logos dos selos) e a
// acao em cinza embaixo, no lugar do tamanho e do addon. Foco so pela
// superficie clara, sem acento e sem contorno.
static void desenharOnde(GfxRect r, float tx, float tr, const OndeVer *o, int selected, float a) {
  const int c = selected ? 255 : 205;
  const int cd = selected ? 180 : 130;
  const int cp = selected ? 150 : 110;
  const float side = 56.0f;   // era 40 (dono, 05/10: "muito pequeno"); cabe nos 112 da linha
  float colW, cy = r.y + 16.0f;
  const char *action;
  TxtLinha la;
  int state = ondever_estado(o->nome);
  // Logo de servico pedido pela largura com que desenha (side=56, cap 128
  // pelo piso) — o 640 unico decodificava ~1,6 MB para um selo de 40. Ver
  // tests/artemenor.c.
  GLuint logo = o->logo[0] ? tex_obter_larg(o->logo, side) : 0;
  action = state==ONDE_ABRIR ? "Abrir app" : state==ONDE_LOJA ? "Ver na loja"
         : state==ONDE_PROCURAR ? "Procurar na loja" : "Disponível neste serviço";
  int f11 = modoFontesF11();
  if (f11) la = txt_linha_corta(TXT_PAPEL_CAPTION, action, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 260);
  else la = txt_linha_corta(TXT_PG_FIM, action, cp, cp, cp - 2, 255, 260);
  colW = (float)la.w > side ? (float)la.w : side;
  if (logo) gfx_rect((GfxRect){tr - side, cy, side, side}, logo, GFX_CARD, 0, 0, 0, .2f, 1, 1, 1,
                     a * (selected ? 1.0f : .85f));
  if (f11) {
    txt_desenhar_alpha(la, tr - la.w, cy + side + 6, selected ? a : a * GFX_TOK_A(NV_C_GLASS_FG_66));
    txt_desenhar_alpha(txt_linha_corta(selected ? TXT_PAPEL_T22B : TXT_PAPEL_BODY_L, o->nome, GFX_TOK_BYTES(NV_C_GLASS_FG),
                                        255, tr - tx - colW - 28), tx, cy, a);
    txt_desenhar_alpha(txt_linha_corta(TXT_PAPEL_BODY, o->gratis ? "Grátis / com anúncios" : "Na assinatura",
                                       GFX_TOK_BYTES(NV_C_GLASS_FG), 255, tr - tx - colW - 28), tx, cy + 38, a);
    return;
  }
  txt_desenhar_alpha(la, tr - la.w, cy + side + 6.0f, a);
  txt_desenhar_alpha(txt_linha_corta(TXT_CALLOUT, o->nome, c, c, c - 2, 255, tr - tx - colW - 28.0f), tx, cy + 4.0f, a);
  txt_desenhar_alpha(txt_linha_corta(TXT_HERO_META, o->gratis ? "Grátis / com anúncios" : "Na assinatura",
                                     cd, cd, cd, 255, tr - tx - colW - 28.0f),
                     tx, cy + 44.0f + (FOLHA_SELO_H - 26.0f) * .5f, a);
}

// Texto em maiusculas espacadas da linha de marca e dos cabecalhos de grupo.
// i18n antes da caixa alta: a tabela de idioma guarda a frase normal.
// Imported chips follow Android/Smart TV: only filled has a background,
// border is independent, and image pixels are never tinted. Builtins keep
// their established presentation. The tiny metadata cache owns no textures.
static float selosAspectos[SELOS_MAX_FILTROS];
static unsigned selosAspectosVer;
static void selosFundoImportado(const SeloFiltro *f, GfxRect p, float a) {
  float raio = 6.0f / p.h;
  if (f->preenchido && f->temTag && f->tag[3] > .001f)
    gfx_cor(p, raio, f->tag[0], f->tag[1], f->tag[2], f->tag[3] * a);
  if (f->temBorda && f->borda[3] > .001f)
    gfx_anel(p, raio, 1.5f, f->borda[0], f->borda[1], f->borda[2], f->borda[3] * a);
}
// A FILEIRA DO PACOTE DE SELOS (selospacote.h): cada filtro que casou, na ordem
// do pacote. A imagem sai COMO O PACOTE A FEZ (textura normal, sem tinta e sem
// a marca clara — o pacote e colorido), na altura `h` e com a proporcao dela;
// sem imagem (ou imagem que nao baixou) vira uma pilula com o NOME e as cores
// do filtro. Para no `maxW`. Devolve a largura usada.
// `medir` = so a conta da largura, sem desenhar (quem ancora pela direita).
static float selosDesenhar(const unsigned short *ids, int n, float x, float y, float maxW, float h,
                           float a, float tom, int semResolucao, int medir) {
  const float gap = 8.0f, padX = 9.0f, imgMaxW = 220.0f;
  float x0 = x;
  int k, colorido = ajustes_selos_coloridos();
  unsigned ver = selospacote_versao();
  if (selosAspectosVer != ver) {
    memset(selosAspectos, 0, sizeof selosAspectos); selosAspectosVer = ver;
  }
  for (k = 0; k < n; k++) {
    const SeloFiltro *f = selospacote_filtro(ids[k]);
    float w, r, g, b, al;
    float reserva = 0;
    if (!f) continue;
    // A resolucao e o grupo da folha (e o titulo da fonte): fora da fileira.
    if (semResolucao && f->resolucao) continue;
    if (f->imagem[0]) {
      GLuint t = tex_obter_larg_qualquer(f->imagem, 128);
      float asp = t ? tex_aspecto(f->imagem) : 0.0f;
      if (f->arte == SELO_ARTE_PACOTE && ids[k] < SELOS_MAX_FILTROS) {
        if (asp > .01f) selosAspectos[ids[k]] = asp;
        else asp = selosAspectos[ids[k]];
      }
      if (t && asp > 0.01f && f->arte != SELO_ARTE_PACOTE) {
        // PACOTES EMBUTIDOS (selospacote.h). Padrao: a arte e branca e a forma
        // mora no alfa, entao tinge no cinza da linha como os logos de sempre.
        // Colorido: cada selo numa PECA de base escura (a arte colorida e feita
        // para fundo escuro, e a linha em foco e clara), e o selo padrao que
        // cobre o que o colorido nao tem entra na mesma peca, em branco.
        if (colorido) {
          const float pad = 6.0f, sobra = 3.0f, ch = h + sobra * 2.0f, raio = 6.0f / ch;
          float ih = h;
          w = ih * asp;
          if (w > 144.0f) { w = 144.0f; ih = w / asp; }
          if (x + w + pad * 2.0f > x0 + maxW) break;
          if (!medir) {
            GfxRect p = (GfxRect){x, y - sobra, w + pad * 2.0f, ch};
            if (ajustes_vidro()) gfx_vidro_chip(p, raio, 0.88f, a);
            else { gfx_cor(p, raio, 0.10f, 0.11f, 0.13f, 0.88f * a);
                   gfx_anel(p, raio, 1.5f, 1.0f, 1.0f, 1.0f, 0.20f * a); }
            if (f->arte == SELO_ARTE_COR) {
              gfx_tex_aspect_atual = 0.0f;
              gfx_rect((GfxRect){x + pad, y + (h - ih) * .5f, w, ih}, t, GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, a);
            } else
              gfx_rect((GfxRect){x + pad, y + (h - ih) * .5f, w, ih}, t, GFX_MARCA, 0, 0, 0, 0.0f, 1, 1, 1, a);
          }
          x += w + pad * 2.0f + gap;
        } else {
          float ih = h;
          w = ih * asp;
          if (w > 160.0f) { w = 160.0f; ih = w / asp; }
          if (x + w > x0 + maxW) break;
          if (!medir)
            gfx_rect((GfxRect){x, y + (h - ih) * .5f, w, ih}, t, GFX_MARCA, 0, 0, 0, 0.0f, tom, tom, tom, a);
          x += w + 16.0f;
        }
        continue;
      }
      if (asp > 0.01f) {
        const float pad = 3.0f;
        float ih = h;
        w = ih * asp;
        if (w > imgMaxW - pad * 2) { w = imgMaxW - pad * 2; ih = w / asp; }
        reserva = w + pad * 2;
        if (x + reserva > x0 + maxW) break;
        if (t) {
          if (!medir) {
            selosFundoImportado(f, (GfxRect){x, y - 3, reserva, h + 6}, a);
            gfx_tex_aspect_atual = 0.0f;
            gfx_rect((GfxRect){x + pad, y + (h - ih) * .5f, w, ih}, t, GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, a);
          }
          x += reserva + gap;
          continue;
        }
        // Evicted image: keep its measured slot and a readable label while
        // the existing asynchronous cache restores it; never blank the row.
      } else if (!tex_falhou(f->imagem)) {
        w = h * 2.0f;
        if (x + w > x0 + maxW) break;
        x += w + gap;
        continue;
      }
    }
    // pilula de texto
    { int tr = f->temTexto ? (int)(f->texto[0] * 255.0f + .5f) : 235,
          tg = f->temTexto ? (int)(f->texto[1] * 255.0f + .5f) : 235,
          tb = f->temTexto ? (int)(f->texto[2] * 255.0f + .5f) : 238;
      float pad = reserva > 0 ? 3.0f : padX;
      TxtLinha l = txt_linha_corta(TXT_MINI, f->nome, tr, tg, tb, 255,
                                    reserva > 0 ? fmaxf(1, reserva - pad * 2) : 200.0f);
      float ph = h + 6.0f, raio = 6.0f / ph;
      GfxRect p;
      w = reserva > 0 ? reserva : (float)l.w + pad * 2.0f;
      if (x + w > x0 + maxW) break;
      if (!medir) {
        p = (GfxRect){x, y - 3.0f, w, ph};
        if (f->arte == SELO_ARTE_PACOTE) selosFundoImportado(f, p, a);
        else {
          if (f->temTag) { r = f->tag[0]; g = f->tag[1]; b = f->tag[2]; al = f->tag[3]; }
          else { r = .10f; g = .11f; b = .13f; al = .88f; }
          if (al > 0.01f) gfx_cor(p, raio, r, g, b, al * a);
          if (f->temBorda && f->borda[3] > 0.01f)
            gfx_anel(p, raio, 1.5f, f->borda[0], f->borda[1], f->borda[2], f->borda[3] * a);
          else if (!f->temTag) gfx_anel(p, raio, 1.5f, .35f, .36f, .40f, .60f * a);
        }
        txt_desenhar_alpha(l, x + (w - l.w) * .5f, y + (h - (float)l.h) * .5f,
                           a * (f->temTexto ? f->texto[3] : 1));
      }
      x += w + gap; }
  }
  return x > x0 ? x - x0 - gap : 0.0f;
}
// Warm only the bounded badge set of a visible card. Show the final row when
// its images are ready, so late texture widths cannot shuffle existing icons.
// A failed image is terminal and keeps the existing text-label fallback.
static int selosImagensProntas(const Stream *s, int semResolucao) {
  int ready = 1;
  for (int k = 0; k < (int)s->nSelosPacote; k++) {
    const SeloFiltro *f = selospacote_filtro(s->selosPacote[k]);
    if (!f || (semResolucao && f->resolucao && f->arte != SELO_ARTE_PACOTE)) continue;
    if (f->imagem[0] && !tex_obter_larg_qualquer(f->imagem, 128) && !tex_falhou(f->imagem)) ready = 0;
  }
  return ready;
}
// Only the two immediate offscreen neighbours; no full-list matching,
// preload or extra texture ownership. This also rewarms evicted custom art
// before a card scrolls into view.
static void selosAquecerVizinhos(void) {
  if (!aberta || nOrdem <= 0) return;
  int rows[2] = { primeiraVisivel(rolagem) - 1,
                 primeiraVisivel(rolagem + areaLista()) + 1 };
  for (int k = 0; k < 2; k++) {
    int row = rows[k], ready = 0;
    if (row < 0 || row >= nOrdem || ordem[row] < 0 || ordem[row] >= n) continue;
    Stream *s = &lista[ordem[row]];
    int count = selosPacoteEstado(s, &ready);
    if (ready && count > 0) (void)selosImagensProntas(s, 0);
  }
}
static float desenharSelosPacote(const Stream *s, float x, float y, float maxW, float h, float a,
                                 float tom, int semResolucao) {
  return selosDesenhar(s->selosPacote, (int)s->nSelosPacote, x, y, maxW, h, a, tom, semResolucao, 0);
}

// Fileira de selos do cartao "Do add-on" (F10, port do upstream 684461355):
// a mesma arte da lista padrao — o pacote escolhido quando ha, senao a arte
// embutida do app com as resolucoes de volta — em faixa propria de largura
// cheia, sem competir com rotulo e coluna de metadados.
static float addonSelos(const Stream *s, float x, float y, float w, int sel, float anim) {
  if (selospacote_ativo() < 0 && !selospacote_embutidos_ok()) {
    uint64_t mask = logosDa(s,0) | (s->badges & (badges_bit("r-4k")|badges_bit("r-1080")|
        badges_bit("r-720")|badges_bit("r-sd")));
    if (!mask) return 0;
    return ajustes_selos_coloridos()
      ? badges_desenhar_selos(mask,x,y,w,FOLHA_SELO_H,anim*(sel?1.0f:.85f))
      : badges_desenhar_tom(mask,x,y,w,FOLHA_SELO_H,.85f,.85f,.85f,anim);
  }
  if (!selosPacoteDa((Stream *)s)) return 0;
  return desenharSelosPacote(s,x,y,w,FOLHA_SELO_H,anim*(sel?1.0f:.85f),sel?1:.85f,0);
}

int stream_selos_ha(const Stream *s) { return s && selosPacoteDa((Stream *)s) > 0; }
float stream_selos_fileira(const Stream *s, float x, float y, float maxW, float h, float tom, float a) {
  if (!s || !selosPacoteDa((Stream *)s)) return 0.0f;
  return desenharSelosPacote(s, x, y, maxW, h,
                             ajustes_selos_coloridos() && selospacote_ativo() < 0 ? a * 0.9f : a, tom, 0);
}

// SELOS DO QUE ESTA TOCANDO (OSD do player): o pacote ativo casado com um
// texto montado do que o pipeline MEDIU ("4K Dolby Vision Dolby Atmos"). O
// casamento roda so quando o texto ou o pacote mudam (regex, nunca por quadro).
float stream_selos_medidos(const char *texto, float x, float y, float maxW, float h, float tom,
                           float a, int medir) {
  static char ult[160];
  static unsigned ultVer;
  static unsigned short ids[SELOS_MAX_CASADOS];
  static int n;
  selospacote_colorido(ajustes_selos_coloridos());
  if (selospacote_ativo() < 0 && !selospacote_embutidos_ok()) return 0.0f;
  if (!texto) texto = "";
  if (ultVer != selospacote_versao() || strcmp(ult, texto)) {
    const char *campos[1] = { ult };
    snprintf(ult, sizeof ult, "%s", texto);
    ultVer = selospacote_versao();
    n = ult[0] ? selospacote_casar(campos, 1, ids, SELOS_MAX_CASADOS) : 0;
  }
  if (!n) return 0.0f;
  return selosDesenhar(ids, n, x, y, maxW, h, ajustes_selos_coloridos() && selospacote_ativo() < 0 ? a * 0.9f : a, tom, 0, medir);
}

static float caixaAlta(const char *s, int r, int g, int b, float x, float y, float a) {
  char up[160];
  size_t k;
  snprintf(up, sizeof up, "%s", i18n(s));
  for (k = 0; up[k]; k++)
    if (up[k] >= 'a' && up[k] <= 'z') up[k] = (char)(up[k] - 32);
    else if ((unsigned char)up[k] == 0xC3 && up[k+1] && (unsigned char)up[k+1] >= 0xA0 && (unsigned char)up[k+1] <= 0xBE)
      { up[k+1] = (char)((unsigned char)up[k+1] - 0x20); k++; }   /* à..þ -> À..Þ */
  return txt_tracking(TXT_MINI, up, r, g, b, x, y, a, 1.8f);
}


// CHIP DO CABECALHO: mais baixo e mais leve que a pilula primaria do app —
// e acao secundaria de uma folha, nao o Play. Repouso em branco a 8%, foco no
// acento com a tinta calculada, e `ligado` (o filtro MP4 ativo) num acento a
// 22% com texto no acento: estado, nao foco. Com icone E rotulo (o filtro em
// foco na fileira compacta), o icone vai a esquerda do rotulo.
#define FOLHA_CHIP_H 56.0f
#define FOLHA_CHIP_GAP 10.0f
#define FOLHA_LOGO_H 36.0f   // logo do titulo na linha: caixa da altura do nome
#define FOLHA_LOGO_VAO 12.0f // folga da logo ate a fileira de selos (dono, 05/10: "grudada")
#define FOLHA_LOGO_W 220.0f
// `xIcone` < 0: icone e rotulo no meio; senao, onde o icone esta (o chip que abre o rotulo).
static void chipFolhaEstado(GfxRect r, const char *rot, float rotW, const char *icone, int foco, int ligado, float a, float xIcone, float rotA) {
  float ar, ag, ab;
  int c = 225, cr, cg, cb;
  ajustes_acento(&ar, &ag, &ab);
  if (foco) {
    if (ajustes_vidro()) gfx_vidro_pilula_cheia(r, .5f, 1.0f, a);
    else { botao_luz(r, .55f, a); gfx_cor(r, .5f, ar, ag, ab, a); }
    c = ajustes_tinta_foco();
  }
  else if (ligado) gfx_cor(r, .5f, ar, ag, ab, .22f * a);
  else if (ajustes_vidro() || !folhaFone()) gfx_cor(r, .5f, 1, 1, 1, .08f * a);
  else gfx_cor(r, .5f, .14f, .148f, .17f, a);
  cr = cg = cb = c;
  if (!foco && ligado) { cr = (int)(ar * 255); cg = (int)(ag * 255); cb = (int)(ab * 255); }
  float g = r.h * .42f;
  if (icone && !rot) {
    gfx_icone((GfxRect){ xIcone >= 0.0f ? xIcone : r.x + (r.w - g) * .5f, r.y + (r.h - g) * .5f, g, g }, icone,
              cr / 255.0f, cg / 255.0f, cb / 255.0f, a);
  } else if (icone) {
    TxtLinha l = txt_linha_corta(modoFontesF11() ? TXT_PAPEL_CAPTION_STRONG : TXT_HERO_META, rot, cr, cg, cb, 255, rotW);
    float x0 = xIcone >= 0.0f ? xIcone : r.x + (r.w - g - 10.0f - l.w) * .5f;
    gfx_icone((GfxRect){ x0, r.y + (r.h - g) * .5f, g, g }, icone, cr / 255.0f, cg / 255.0f, cb / 255.0f, a);
    txt_desenhar_alpha(l, x0 + g + 10.0f, r.y + (r.h - l.h) * .5f, a * rotA);
  } else {
    TxtLinha l = txt_linha_corta(TXT_HERO_META, rot, cr, cg, cb, 255, rotW);
    txt_desenhar_alpha(l, r.x + (r.w - l.w) * .5f, r.y + (r.h - l.h) * .5f, a);
  }
}

static void chipFolha(GfxRect r, const char *rot, float rotW, const char *icone, float f, int ligado, float a) {
  FOCO_PASSOS(p, f) chipFolhaEstado(r, rot, rotW, icone, p, ligado, a * focoPassoA(p, f), -1.0f, 1.0f);
}

// TODOS OS BOTOES NA LINHA DO TITULO (#202). Antes, com seis botoes (a LG tem
// "Sem HDR") ou em ingles/alemao, os filtros desciam para uma linha propria e
// a lista comecava 68 px mais baixo. Agora a fileira encolhe ate caber, em
// degraus, MEDIDO e nao suposto por lingua:
//   0. rotulos inteiros, folga de 20 de cada lado;
//   1. rotulos inteiros, folga de 14;
//   2. filtros viram discos de icone (Lucide), como Recarregar e Fechar; o
//      filtro EM FOCO abre o rotulo ao lado do icone quando o rotulo cabe
//      INTEIRO (reticencias em "Em cache" viravam "Em..."), e a linha do
//      kicker explica o que ele faz em qualquer caso.
// No degrau 2 o filtro ligado continua no acento, entao "qual esta ativo" se
// le sem foco. Se nem os discos couberem (titulo enorme), o titulo e cortado.
static float bwCab[BT_N], rotWCab[BT_N], titMaxCab, gapCab;
static const char *rotCab[BT_N], *icoCab[BT_N];
static int nivelCab;
static const char *iconeFiltro(int b) {
  return b == BT_SEM_HDR ? "aj_sun-dim" : b == BT_SO_MP4 ? "aj_film"
       : b == BT_CACHE ? "aj_zap" : b == BT_DUB ? "aj_languages" : NULL;
}
static void medirCabecalho(void) {
  float rw = FOLHA_W - FOLHA_PAD_E - FOLHA_PAD_D;
  float tit = (float)txt_linha(TXT_ILHA_TITULO, "Fontes", 255, 255, 255, 255).w;
  float livre = rw - FOLHA_TXT - tit - 24.0f, soma = 0;
  int nbt = nBotoes();
  // Fone fechado: os chips ficam em linha propria abaixo do titulo.
  if (folhaFone()) livre = rw - FOLHA_TXT;
  for (nivelCab = 0; nivelCab < 3; nivelCab++) {
    float pad = nivelCab == 0 ? 20.0f : 14.0f;
    gapCab = nivelCab < 2 ? FOLHA_CHIP_GAP : 8.0f;
    soma = (nbt - 1) * gapCab;
    for (int i = 0; i < nbt; i++) {
      int b = botaoDe(i);
      const char *ic = iconeBotao(b);
      rotWCab[i] = 0;
      if (ic) { icoCab[i] = ic; rotCab[i] = NULL; bwCab[i] = FOLHA_CHIP_H; }
      else if (nivelCab < 2) {
        icoCab[i] = NULL; rotCab[i] = rotuloBotao(b);
        rotWCab[i] = (float)txt_linha(TXT_HERO_META, rotCab[i], 255, 255, 255, 255).w;
        bwCab[i] = rotWCab[i] + 2 * pad;
      } else {
        icoCab[i] = iconeFiltro(b); rotCab[i] = NULL; bwCab[i] = FOLHA_CHIP_H;
      }
      soma += bwCab[i];
    }
    if (soma <= livre) break;
  }
  if (nivelCab == 3) nivelCab = 2, gapCab = 8.0f;
  // The playback-only seventh action must also fit beside the minimum
  // title on narrow phones. Preserve chip height/touch area; trim only
  // horizontal padding and gaps after all labels have become icons.
  if (nivelCab == 2 && soma > rw - FOLHA_TXT - 24.0f - 80.0f) {
    float disco;
    gapCab = 4.0f;
    disco = fminf(FOLHA_CHIP_H,
        (rw - FOLHA_TXT - 24.0f - 80.0f - (nbt - 1) * gapCab) / nbt);
    if (disco < 1.0f) disco = 1.0f;
    soma = (nbt - 1) * gapCab;
    for (int i = 0; i < nbt; i++) { bwCab[i] = disco; soma += disco; }
  }
  // Expand focused header button's short label whenever space allows (icons and compact chips).
  if (grupo == -1 && foco >= 0 && foco < nbt && !rotCab[foco] && !folhaFone()) {
    int b = botaoDe(foco);
    const char *rot = nivelCab == 2 && !iconeBotao(b) ? rotuloBotao(b) : rotuloBotaoCurto(b);
    if (!rot) rot = rotuloBotaoCurto(b);
    if (rot) {
      float g = FOLHA_CHIP_H * .42f, antes = bwCab[foco];
      float w = (float)txt_linha(TXT_HERO_META, rot, 255, 255, 255, 255).w + 1.0f;
      if (!icoCab[foco]) icoCab[foco] = iconeFiltro(b);
      float novaW = 16.0f + (icoCab[foco] ? g + 10.0f : 0.0f) + w + 18.0f;
      if (nivelCab == 2 && !iconeBotao(b) && soma - antes + novaW > livre && rotuloBotaoCurto(b)) {
        rot = rotuloBotaoCurto(b);
        w = (float)txt_linha(TXT_HERO_META, rot, 255, 255, 255, 255).w + 1.0f;
        novaW = 16.0f + (icoCab[foco] ? g + 10.0f : 0.0f) + w + 18.0f;
      }
      if (soma - antes + novaW <= rw - FOLHA_TXT - 24.0f - 80.0f &&
          (nivelCab < 2 ? soma - antes + novaW <= livre : soma - antes + novaW <= rw - FOLHA_TXT - 24.0f - 80.0f)) {
        rotCab[foco] = rot; rotWCab[foco] = w; bwCab[foco] = novaW; soma += bwCab[foco] - antes;
      }
    }
  }
  titMaxCab = rw - FOLHA_TXT - 24.0f - soma;
  if (folhaFone()) titMaxCab = rw - FOLHA_TXT - 2 * (FOLHA_CHIP_H + gapCab);
  else if (titMaxCab < tit) titMaxCab = titMaxCab < 80.0f ? 80.0f : titMaxCab;
  else titMaxCab = tit + 1.0f;
}

static void stream_folha_desenharCorpo_(Uint32 agora);
static void corpoFolha(float x, float w, float anim, Uint32 agora, int ilha);
// MODAL DE DETALHES: cartao de vidro no meio da folha, veu sobre a lista.
// O corpo rola (CIMA/BAIXO) com esmaecido nas bordas; altura medida no proprio
// desenho (detAlt = o que passa da janela) e o alvo da rolagem preso nela.
#define DET_JAN_H   440.0f
#define DET_LD       30.0f
#include "streams_tv.inc"
static void fonTvMostrarTodas(float lx, float rw, int ptr, float a);
float stream_marcas_fileira(const Stream *s, float x, float yc, float cap, float max, int res, float f, float a) { return fonTvMarcas(s, x, yc, cap, max, res, f, a); }
void stream_qualidade_texto(const Stream *s, char *b, size_t n) {
  char rs[16], fx[16]; int hd; rotuloQualidade(s, rs, sizeof rs, fx, sizeof fx, &hd);
  if (!strcmp(rs, "?")) b[0] = 0; else snprintf(b, n, "%s %s", rs, s->dolbyVision ? "Dolby Vision" : fx);
}
static float fonTvPilula(float lx, float rw, float yc, int ptr, float a);
static void fonTvFiltroNome(float x, float dir, float yc, float a);
static int detLayoutAcoes(float ix, float iw, float minAreaTop, float bottomY, float *labelW, float *labelH, float *areaTop) {
  const float ah = 38.0f, hGap = 10.0f, vGap = 8.0f;
  int rows[DET_MAX_ACOES], count = 0, nRows = 0, row = 0;
  float xs[DET_MAX_ACOES], ws[DET_MAX_ACOES], ax = ix;
  memset(detAcaoRects, 0, sizeof detAcaoRects);
  if (detNAcoes <= 1 || iw <= 20.0f) {
    *areaTop = bottomY;
    return detNAcoes;
  }
  for (int k = 0; k < detNAcoes; k++) {
    TxtLinha tl = txt_linha(TXT_HERO_META, detAcoes[k].rot, 240, 240, 238, 255);
    float bw = fminf(fmaxf(92.0f, (float)tl.w + 28.0f), iw);
    if (k > 0 && ax > ix && ax + bw > ix + iw + 0.5f) {
      int nextRows = row + 2;
      float nextH = nextRows * ah + (nextRows - 1) * vGap;
      if (bottomY - nextH < minAreaTop) break;
      row++;
      ax = ix;
    }
    if (ax + bw > ix + iw + 0.5f) break;
    xs[count] = ax;
    ws[count] = bw;
    rows[count] = row;
    labelW[count] = (float)tl.w;
    labelH[count] = (float)tl.h;
    nRows = row + 1;
    count++;
    ax += bw + hGap;
  }
  if (count <= 0) {
    *areaTop = bottomY;
    return 0;
  }
  float totalH = nRows * ah + (nRows - 1) * vGap;
  float top = bottomY - totalH;
  for (int k = 0; k < count; k++) {
    detAcaoRects[k] = (GfxRect){xs[k], top + rows[k] * (ah + vGap), ws[k], ah};
  }
  *areaTop = top;
  return count;
}
static void cabSubFolhaF11(const char *titulo, const char *onde, const char *prov, float x, float w, float a,
                           int ptr, PonteiroFn voltar) {
  const float dy = folhaF10Y();
  txt_desenhar_alpha(txt_linha_corta(TXT_PAPEL_TITLE, i18n(titulo), GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 520), x, 42 + dy, a);
  char trilha[96];
  if (onde) snprintf(trilha, sizeof trilha, "%s · %s", i18n("Fontes"), i18n(onde));
  TxtLinha v = txt_linha(TXT_PAPEL_CAPTION_STRONG, onde ? trilha : i18n("Fontes"), GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
  gfx_icone((GfxRect){ x - 1, 108 + dy + v.h * .5f - 10, 20, 20 }, "pl_chevron-left", GFX_TOK_RGB(NV_C_GLASS_FG), a * GFX_TOK_A(NV_C_GLASS_FG_88));
  txt_desenhar_alpha(v, x + 26, 108 + dy, a * GFX_TOK_A(NV_C_GLASS_FG_88));
  if (ptr) ponteiro_alvo(x - 8, 96 + dy, v.w + 50, 44, NULL, voltar, 0, 0);
  if (prov[0]) txt_desenhar_alpha(txt_linha_corta(TXT_PAPEL_BODY, prov, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, w),
                                 x, 146 + dy, a * GFX_TOK_A(NV_C_GLASS_FG_88));
}
static void desenhaDetalhe(float x, float w, int ptr, float folhaA) {
  int f11 = modoFontesF11();
  float a=detAnim * folhaA;
  if(a<.01f) return;
  float ar,ag,ab; ajustes_acento(&ar,&ag,&ab);
  float cw=w-96.0f, ch=DET_JAN_H+150.0f;
  float cx=x+(w-cw)*.5f, cy=(NV_TELA_H-ch)*.5f+(1.0f-a)*16.0f;
  float pad=40.0f, ix=cx+pad, iw=cw-2*pad;
  if (f11) {
    cx=x; cy=FONTES_F11_Y; cw=w; ch=alturaFontesF11();
    pad=32; ix=cx+pad; iw=cw-2*pad;
  } else {
  // Veu so sobre a folha (a modal e dela): escurece a lista sem esconde-la.
  if(!fonTv()) gfx_cor((GfxRect){x,0,w,NV_TELA_H},0,0,0,0,.76f*a);
  // Dark backing under the modal glass so bright list rows do not bleed through.
  if (ajustes_vidro()) {
    gfx_cor((GfxRect){cx,cy,cw,ch},(FOLHA_RAIO_IL*.8f)/ch,.055f,.059f,.071f,.92f*a);
    ajustes_ui_ilha_a((GfxRect){cx,cy,cw,ch},FOLHA_RAIO_IL*.8f,1,a);
  } else {
    streamsCorTok((GfxRect){cx,cy,cw,ch},(FOLHA_RAIO_IL*.8f)/ch,NV_C_ISLAND_SOLID_FILL,a);
    float dr,dg,db,da; streamsTok(NV_C_STROKE_SOFT,&dr,&dg,&db,&da);
    gfx_anel((GfxRect){cx,cy,cw,ch},(FOLHA_RAIO_IL*.8f)/ch,1.0f,dr,dg,db,da*a);
  }
  }
  if(ptr) {
    ponteiro_alvo(0,0,NV_TELA_W,NV_TELA_H,NULL,ponteiroDetalhe,0,0);
    ponteiro_alvo(cx,cy,cw,ch,NULL,NULL,0,0);
  }
  float y=cy+34.0f;
  if (f11) {
    char gb[24], prov[144];
    int temGb = detTemFonte && detFonteIdx >= 0 && detFonteIdx < n && formatarGBFonte(&lista[detFonteIdx], gb, sizeof gb);
    snprintf(prov, sizeof prov, "%s%s%s%s", detProv, temGb ? " · " : "", temGb ? gb : "", temGb ? " GB" : "");
    cabSubFolhaF11(detTemFonte ? "Detalhes da fonte" : "Transparência de Fontes", NULL, prov, ix, iw, a, ptr, ponteiroDetalhe);
    y = 186.0f + folhaF10Y();
  } else {
  plrui_kicker(detTemFonte ? "Detalhes da fonte" : "Transparência de Fontes",ix,y,243,242,239,a*.45f);
  gfx_icone((GfxRect){ix+iw-24,y-3,24,24},"aj_info",.7f,.7f,.7f,a*.8f);
  y+=30.0f;
  { float sr,sg,sb,sa; streamsTok(NV_C_GLASS_FG_55,&sr,&sg,&sb,&sa);
    char volta[64]; snprintf(volta,sizeof volta,"\xe2\x80\xb9  %s",i18n("Fontes"));
    txt_desenhar_alpha(txt_linha_corta(TXT_PAPEL_CAPTION,volta,(int)(sr*255),(int)(sg*255),(int)(sb*255),255,iw),ix,y,sa*a); }
  y+=26.0f;
  if(detProv[0]) txt_desenhar_alpha(txt_linha_corta(TXT_PAINEL_ITEM,detProv,(int)(ar*255),(int)(ag*255),(int)(ab*255),255,iw),ix,y,a);
  y+=44.0f;
  }
  // CORPO ROLAVEL
  float labelW[DET_MAX_ACOES], labelH[DET_MAX_ACOES];
  float acaoAreaTop = cy + ch - pad - 22.0f;
  float jy=y;
  detVisiveis = detLayoutAcoes(ix, iw, jy + 136.0f, cy + ch - pad - 22.0f, labelW, labelH, &acaoAreaTop);
  if (detVisiveis > 0 && detFoco >= detVisiveis) detFoco = 0;
  float jh = detVisiveis > 1 ? fmaxf(120.0f, acaoAreaTop - 16.0f - jy) : f11 ? cy + ch - 64.0f - jy : (DET_JAN_H - 60.0f);
  GfxRecorteAnt clip = gfx_recorte_dentro(ix-4,jy,iw+8,jh);
  float by=jy-detRol;
  if (f11) {
    if (detTit[0])
      by += txt_bloco(TXT_PAPEL_BODY_L, detTit, GFX_TOK_BYTES(NV_C_GLASS_FG), ix, by, iw, 28, a, 0) + 12;
    const char *labels[] = {detTemFonte ? "Por que esta fonte?" : "Motivo", "StreamFit", "Filtros, Farol e quarentena",
                            "Áudio", "Legendas", "Arquivo", "Descrição"};
    const char *values[] = {detPorque, detFit, detOcultos, detAudio, detLegendas, detArq, detDesc};
    for (size_t k = 0; k < sizeof values / sizeof values[0]; k++) {
      if (!values[k][0]) continue;
      TxtLinha label = txt_linha(TXT_PAPEL_CAPTION_STRONG, i18n(labels[k]), GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
      txt_desenhar_alpha(label, ix, by, a * GFX_TOK_A(NV_C_GLASS_FG_66));
      by += 28;
      if (values[k] == detArq) {   // nome de arquivo nao tem espaco para quebrar: reticencias
        txt_desenhar_alpha(txt_linha_corta(TXT_PAPEL_BODY, detArq, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, iw), ix, by,
                           a * GFX_TOK_A(NV_C_GLASS_FG_66));
        by += 28 + 12;
        continue;
      }
      by += txt_bloco(TXT_PAPEL_BODY, values[k], GFX_TOK_BYTES(NV_C_GLASS_FG), ix, by, iw, 28,
                      a * GFX_TOK_A(NV_C_GLASS_FG_88), 0) + 12;
    }
    by -= 12;
  } else {
  if(detTit[0]) {
    by+=txt_bloco(TXT_PAINEL_ITEM,detTit,250,250,248,ix,by,iw,34.0f,a,0)+22.0f;
  }
  if(detPorque[0]) {
    plrui_kicker(detTemFonte ? "Por que esta fonte?" : "Motivo",ix,by,243,242,239,a*.45f); by+=30.0f;
    by+=txt_bloco(TXT_PG_FIM,detPorque,215,215,212,ix,by,iw,DET_LD,a,0)+18.0f;
  }
  if(detFit[0]) {
    plrui_kicker("StreamFit",ix,by,243,242,239,a*.45f); by+=30.0f;
    by+=txt_bloco(TXT_PG_FIM,detFit,195,195,192,ix,by,iw,DET_LD,a,0)+18.0f;
  }
  if(detOcultos[0]) {
    plrui_kicker("Filtros, Farol e quarentena",ix,by,243,242,239,a*.45f); by+=30.0f;
    by+=txt_bloco(TXT_PG_FIM,detOcultos,195,195,192,ix,by,iw,DET_LD,a,0)+22.0f;
  }
  for(int legendas=0;legendas<2;legendas++) {
    const char *idiomas=legendas?detLegendas:detAudio;
    if(!idiomas[0]) continue;
    plrui_kicker(legendas?"Legendas":"Áudio",ix,by,243,242,239,a*.45f); by+=30.0f;
    by+=txt_bloco(TXT_PG_FIM,idiomas,200,200,198,ix,by,iw,DET_LD,a,0)+22.0f;
  }
  if(detArq[0]) {
    plrui_kicker("Arquivo",ix,by,243,242,239,a*.45f); by+=30.0f;
    by+=txt_bloco(TXT_PG_FIM,detArq,150,150,148,ix,by,iw,DET_LD,a,0)+22.0f;
  }
  if(detDesc[0]) {
    plrui_kicker("Descrição",ix,by,243,242,239,a*.45f); by+=30.0f;
    by+=txt_bloco(TXT_PG_FIM,detDesc,200,200,198,ix,by,iw,DET_LD,a,0);
  }
  }
  { float total=by-(jy-detRol); detAlt=total>jh?total-jh:0; }
  // Esmaecido nas bordas, so quando ha para onde rolar.
  { float fr=jh<120?.5f:36.0f/jh;
    if(detRol>1.0f) { float e=detRol>30?1:detRol/30;
      gfx_rect((GfxRect){ix-4,jy,iw+8,40},0,GFX_BRILHO_TOPO,0,1.0f,0,0,.09f,.095f,.108f,.92f*e*a); }
    if(detRol<detAlt-1.0f) { float e=detAlt-detRol>30?1:(detAlt-detRol)/30; (void)fr;
      gfx_rect((GfxRect){ix-4,jy+jh-40,iw+8,40},0,GFX_BRILHO_TOPO,0,1.0f,.02f,0,.09f,.095f,.108f,.92f*e*a); } }
  gfx_recorte_voltar(clip);
  if (detVisiveis > 1) {
    for (int k = 0; k < detVisiveis; k++) {
      GfxRect br = detAcaoRects[k];
      float fv = foco_vivo(detAcaoRects, k, detFoco == k), aTela = a;
      FOCO_PASSOS(focA, fv) {
      float a = aTela * focoPassoA(focA, fv);
      int tc = focA ? ajustes_tinta_foco() : 230;
      if (focA) {
        if (ajustes_vidro()) gfx_vidro_pilula_cheia(br, .5f, 1.0f, a);
        else gfx_cor(br, .5f, ar, ag, ab, a);
      } else {
        gfx_cor(br, .5f, 1, 1, 1, .10f * a);
      }
      txt_desenhar_alpha(txt_linha_corta(TXT_HERO_META, detAcoes[k].rot, tc, tc, tc, 255, br.w - 16.0f),
                         br.x + (br.w - fminf(labelW[k], br.w - 16.0f)) * .5f, br.y + (br.h - labelH[k]) * .5f, a);
      }
      if (ptr) ponteiro_alvo(br.x, br.y, br.w, br.h, NULL, detAcaoClick, k, 0);
    }
  }
  // Rodape: o que as teclas fazem.
  { const char *dica=detVisiveis>1?"← → ação · OK confirma · ↑ ↓ rola · Voltar fecha":detAlt>0?"↑ ↓ rola · OK ou Voltar fecha":"OK ou Voltar fecha";
    if (f11) txt_desenhar_alpha(txt_linha_corta(TXT_PAPEL_CAPTION, dica, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, iw),
                                ix, cy + ch - 52, a * GFX_TOK_A(NV_C_GLASS_FG_66));
    else txt_desenhar_alpha(txt_linha_corta(TXT_PG_FIM,dica,120,120,118,255,iw),ix,cy+ch-pad-8,a); }
}
// A MODAL "ARQUIVOS DESTA FONTE": o mesmo cartao da de detalhes. Cada linha:
// "PARTE 2" (ou "EXTRA") e a marca no acento em cima, o nome do arquivo
// embaixo, o tamanho na coluna da direita.
static const char *ptMensagem(void) {
  if (ptSemCopias) return "Nenhuma outra cópia deste título no seu TorBox";
  switch (ptL.estado) {
    case PARTES_BUSCANDO:  // a busca segue no fundo; a modal nao espera para sempre
      return SDL_GetTicks() - ptDesde > 45000u ? "O TorBox não respondeu. Tente de novo." : "Procurando os arquivos no TorBox…";
    case PARTES_ADICIONANDO:
      return SDL_GetTicks() - ptDesde > 60000u ? "O TorBox não respondeu. Tente de novo." : "Adicionando ao seu TorBox…";
    case PARTES_SEM_CHAVE: return "Para ver os arquivos, adicione sua chave do TorBox em Ajustes > Integrações > Debrid";
    case PARTES_SEM_PLANO: return "Sua conta TorBox não permite uso pela API";
    case PARTES_NAO_ACHOU: return "Esta fonte não foi achada na sua conta TorBox";
    case PARTES_ESCOLHER:  return ptL.nCopias > 0 ? NULL : "Esta fonte não foi achada na sua conta TorBox";
    case PARTES_PRONTO:    return ptL.n > 0 || ptCopias ? NULL : "Esta fonte não foi achada na sua conta TorBox";
    default:               return "O TorBox não respondeu. Tente de novo.";
  }
}
// O tamanho em GB a direita da linha, como na folha.
static void ptTamanho(uint64_t bytes, int sel, float ix, float iw, float ry, float a) {
  TxtLinha lg, lu;
  char gb[24];
  int cg = sel ? 250 : 218;
  if (!formatarGB(bytes, gb, sizeof gb)) return;
  lg = txt_linha(TXT_CW_TITULO, gb, cg, cg, cg - 2, 255);
  lu = txt_linha(TXT_PG_FIM, "GB", 120, 120, 118, 255);
  txt_desenhar_alpha(lu, ix + iw - lu.w, ry + 14 + (lg.h - lu.h) - 3, a);
  txt_desenhar_alpha(lg, ix + iw - lu.w - 6 - lg.w, ry + 14, a);
}
// The hold-OK source menu: a dropdown under the source row (above it when
// there is no room), right-aligned in the list, over a light veil.
static void desenhaFonteMenu(float x, float w, float direita, int ptr) {
  CtxLinha rows[AUDIOEXT_FAIXAS_MAX];
  float focus[AUDIOEXT_FAIXAS_MAX];
  int count = fmLinhas(), first = 0;
  if (fmAnim < .01f || fmN <= 0) return;
  /* Keep long track lists inside the existing menu's viewport. */
  if (count > 8) { first = fmFoco > 6 ? fmFoco - 6 : 0; count -= first; if (count > 8) count = 8; }
  for (int r = 0; r < count; r++) {
    rows[r].rot = fonteMenuRotulo(first + r, &rows[r].icone);
    focus[r] = foco_vivo(fmRotFaixa, first + r, first + r == fmFoco);
  }
  float mw = ctx_menu_largura(rows, count), mh = ctx_menu_altura(count);
  GfxRect m = {direita - mw - 24, (NV_TELA_H - mh) * .5f, mw, mh};
  (void)x; (void)w;
  if (ptr) ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, ponteiroFonteMenuFora, 0, 0);
  ctx_menu_veu(fmAnim);
  fmPrimeiro = first;
  ctx_menu_desenhar(m, i18n("Áudio"), "", 0, rows, count, focus, 1, fmAnim,
                    ptr ? ponteiroFonteMenuFoco : NULL, ptr ? ponteiroFonteMenuEscolher : NULL);
}
static void ptAbaClick(int aba, int b) {
  (void)b;
  if (ptAberto && aba >= 0 && aba < ptNAbas && aba != ptAba) ptIrAba(aba - ptAba);
}
static void ptAbasF11(float ix, float iw, float a, int ptr) {
  TxtLinha labels[3], fortes[3];
  float largura = 8, x = ix + 4, f[3], w[3];
  int serie = 0;
  for (const char *c = alvoPedido; *c; c++) serie += *c == ':';
  if (ptNAbas < 1) return;
  for (int t = 0; t < ptNAbas; t++) {
    int tipo = ptAbaTipos[t];
    const char *nm = tipo == PARTE_EP ? (serie >= 2 ? "Episódios" : "Partes") : tipo == PARTE_ESPECIAL ? "Especiais" : "Extras";
    f[t] = foco_vivo(ptAbaTipos, t, t == ptAba);
    labels[t] = txt_linha_corta(TXT_PAPEL_BODY, i18n(nm), GFX_TOK_BYTES(NV_C_GLASS_FG), 255, (iw - 8) / ptNAbas - 28);
    fortes[t] = txt_linha_corta(TXT_PAPEL_T22B, i18n(nm), GFX_TOK_BYTES(NV_C_GLASS_FG), 255, (iw - 8) / ptNAbas - 28);
    w[t] = anim_mistura((float)labels[t].w, (float)fortes[t].w, f[t]) + 28;
    largura += w[t];
  }
  streamsCorTok((GfxRect){ix, 185 + folhaF10Y(), largura, 56}, .5f, NV_C_GLASS_SEG, a);
  for (int t = 0; t < ptNAbas; t++) {
    GfxRect r = {x, 189 + folhaF10Y(), w[t], 48};
    if (f[t] > 0.0f) streamsCorTok(r, .5f, NV_C_GLASS_SEG_ON, a * f[t]);
    if (f[t] < 1.0f) txt_desenhar_alpha(labels[t], x + 14, r.y + (r.h - labels[t].h) * .5f, a * (1.0f - f[t]) * GFX_TOK_A(NV_C_GLASS_FG_66));
    if (f[t] > 0.0f) txt_desenhar_alpha(fortes[t], x + 14, r.y + (r.h - fortes[t].h) * .5f, a * f[t]);
    if (ptr) ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, ptAbaClick, t, 0);
    x += r.w;
  }
}
// O nome da linha de um episodio (F11-15): "T1:E4 · The You You Are", tirado do
// nome do arquivo — o que vem depois do SxxEyy, com os pontos virando espaco, ate
// a primeira marca tecnica (2160p, WEB, HDR…). Sem temporada e episodio no nome,
// 0 e a linha fica com o nome do arquivo.
static int ptRotuloEpisodio(const ParteArq *f, char *out, size_t cap) {
  static const char *const TEC[] = { "2160", "1080", "720", "480", "576", "4k", "uhd", "web", "bluray", "blu-ray", "bdrip",
    "brrip", "hdtv", "dvd", "remux", "hdr", "sdr", "dv", "x264", "x265", "h264", "h265", "h 264", "h 265", "hevc", "avc",
    "av1", "10bit", "proper", "repack", "multi", "dual", "dublado", "legendado", "ddp", "aac", "atmos", "amzn", "nf ", "dsnp",
    "hmax", "max ", "atvp", NULL };
  char nome[PARTES_NOME], cod[32];
  size_t k = 0;
  const char *p, *ini = NULL;
  if (f->episodio <= 0 || (f->temporada <= 0 && !f->temporadaZero)) return 0;
  snprintf(cod, sizeof cod, i18n("T%d:E%d"), f->temporada, f->episodio);
  for (p = f->nome; *p; p++)
    if ((*p == 'e' || *p == 'E' || *p == 'x' || *p == 'X') && p > f->nome && isdigit((unsigned char)p[-1]) &&
        isdigit((unsigned char)p[1]) && atoi(p + 1) == f->episodio) { ini = p + 1; break; }
  if (!ini) { snprintf(out, cap, "%s", cod); return 1; }
  while (isdigit((unsigned char)*ini)) ini++;
  while (*ini && !isalnum((unsigned char)*ini) && !((unsigned char)*ini & 0x80)) { if (*ini == '[' || *ini == '(') break; ini++; }
  for (p = ini; *p && *p != '[' && *p != '(' && k + 1 < sizeof nome; p++) {
    if (p == ini || !isalnum((unsigned char)p[-1])) {
      int tec = 0;
      for (int i = 0; TEC[i] && !tec; i++) tec = !strncasecmp(p, TEC[i], strlen(TEC[i])) && (strlen(TEC[i]) > 2 || !isalnum((unsigned char)p[strlen(TEC[i])]));
      if (tec) break;
    }
    nome[k++] = *p == '.' || *p == '_' ? ' ' : *p;
  }
  // Parou no fim do nome: a extensao nao e titulo.
  if (!*p) { const char *ext = strrchr(f->nome, '.'); if (ext && ext >= ini) k = (size_t)(ext - ini) < k ? (size_t)(ext - ini) : k; }
  while (k && (nome[k - 1] == ' ' || nome[k - 1] == '-')) k--;
  nome[k] = 0;
  snprintf(out, cap, "%s%s%s", cod, k ? " · " : "", nome);
  return 1;
}
static void desenhaPartes(float x, float w, int ptr, Uint32 agora, float folhaA) {
  int f11 = modoFontesF11();
  float a = ptAnim * folhaA;
  const char *msg;
  int copias;
  if (a < .01f) return;
  float ar, ag, ab; ajustes_acento(&ar, &ag, &ab);
  int ai = (int)(ar * 255.0f + .5f), agi = (int)(ag * 255), abi = (int)(ab * 255);
  float cw = w - 96.0f, ch = PT_JAN_H + 150.0f;
  float cx = x + (w - cw) * .5f, cy = (NV_TELA_H - ch) * .5f + (1.0f - a) * 16.0f;
  float pad = 40.0f, ix = cx + pad, iw = cw - 2 * pad;
  if (f11) {
    cx=x; cy=FONTES_F11_Y; cw=w; ch=alturaFontesF11();
    pad=32; ix=cx+pad; iw=cw-2*pad;
  } else {
    gfx_cor((GfxRect){x, 0, w, NV_TELA_H}, 0, 0, 0, 0, .55f * a);
    ajustes_ui_ilha_a((GfxRect){cx, cy, cw, ch}, FOLHA_RAIO_IL * .8f, 1, a);
  }
  if (ptr) {
    ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, ponteiroPartesFora, 0, 0);
    ponteiro_alvo(cx, cy, cw, ch, NULL, NULL, 0, 0);
  }
  copias = ptCopiasVisiveis();
  msg = ptMensagem();
  float y = cy + 34.0f;
  if (f11) {
    char prov[384];
    snprintf(prov, sizeof prov, "%s", ptProv);
    if (!msg && !copias && ptFonte >= 0 && ptFonte < n) {
      char rot[192];
      nv_limpar_texto(lista[ptFonte].rotulo, rot, sizeof rot, NV_LIMPA_UMA_LINHA);
      if (rot[0]) snprintf(prov, sizeof prov, "%s · %s", ptProv, rot);
      { size_t k = strlen(prov); snprintf(prov + k, sizeof prov - k, " · "); k = strlen(prov);
        snprintf(prov + k, sizeof prov - k, i18n("%d arquivos"), ptL.n); }
    }
    cabSubFolhaF11(copias ? "Escolha uma cópia" : "Arquivos desta fonte", "Esta fonte", prov, ix, iw, a, ptr, ponteiroPartesFora);
    if (!msg && !copias) ptAbasF11(ix, iw, a, ptr);
    y = ((!msg && !copias) ? 252.0f : 190.0f) + folhaF10Y();
  } else {
  plrui_kicker(copias ? "Escolha uma cópia" : "Arquivos desta fonte", ix, y, 243, 242, 239, a * .45f);
  y += 34.0f;
  // A linha de baixo do titulo: o addon; com abas, as abas (← → troca).
  if (!msg && !copias && ptNAbas >= 2) {
    float tx = ix;
    int dois = 0;
    for (const char *c = alvoPedido; *c; c++) dois += *c == ':';
    for (int t = 0; t < ptNAbas; t++) {
      int tipo = ptAbaTipos[t], sel = t == ptAba;
      const char *nm = tipo == PARTE_EP ? (dois >= 2 ? "Episódios" : "Partes") : tipo == PARTE_ESPECIAL ? "Especiais" : "Extras";
      TxtLinha tl = txt_linha(TXT_PAINEL_ITEM, nm, sel ? ai : 150, sel ? agi : 150, sel ? abi : 148, 255);
      txt_desenhar_alpha(tl, tx, y, a);
      if (sel) gfx_cor((GfxRect){tx, y + tl.h + 4, tl.w, 3}, .5f, ar, ag, ab, a);
      tx += tl.w + 36;
    }
  } else if (copias && ptL.estado == PARTES_ESCOLHER) {
    txt_desenhar_alpha(txt_linha_corta(TXT_PG_FIM, "Esta fonte não está no seu TorBox. Escolha uma das suas cópias:", 200, 200, 198, 255, iw), ix, y + 6, a);
  } else if (ptProv[0])
    txt_desenhar_alpha(txt_linha_corta(TXT_PAINEL_ITEM, ptProv, ai, agi, abi, 255, iw), ix, y, a);
  y += 48.0f;
  }
  float jy = y, jh = ptJanela();
  if (msg) {
    txt_bloco(TXT_PG_FIM, msg, 200, 200, 198, ix, jy, iw, DET_LD, a, 0);
  } else {
    int tocando = ptTocando(), dois = 0;
    // EPISODIO (id com temporada e episodio): o pacote tem episodios, nao
    // partes de um filme — sem "PARTE N" nas linhas.
    for (const char *c = alvoPedido; *c; c++) dois += *c == ':';
    GfxRecorteAnt clip = gfx_recorte_dentro(ix - 16, jy, iw + 32, jh);
    for (int r = 0; r < ptNLinhas; r++) {
      const PtLinha *ln = &ptLinhas[r];
      float ry = jy + ln->y - ptRol;
      if (ry + ln->h < jy || ry > jy + jh) continue;
      if (ln->tipo == PR_TEMPORADA) {
        char tt[48];
        if (ln->idx > 0) snprintf(tt, sizeof tt, i18n("Temporada %d"), ln->idx);
        else snprintf(tt, sizeof tt, "%s", i18n("Episódios"));
        caixaAlta(tt, 150, 150, 148, ix, ry + 18, a);
        gfx_cor((GfxRect){ix, ry + ln->h - 6, iw, 1}, 0, 1, 1, 1, .10f * a);
        continue;
      }
      GfxRect rr = {ix - 14, ry, iw + 28, ln->h - 6};
      if (f11) rr = (GfxRect){ix, ry, iw, ln->h - 2};
      if (ptr) {
        float t = ry < jy ? jy : ry, b = ry + rr.h > jy + jh ? jy + jh : ry + rr.h;
        if (b > t) ponteiro_alvo(rr.x, t, rr.w, b - t, ponteiroPartesLinha, NULL, r, 0);
      }
      const float fv = foco_vivo(ptLinhas, r, r == ptFoco), aTela = a;
      FOCO_PASSOS(sel, fv) {
      const float a = aTela * focoPassoA(sel, fv);
      if (sel) {
        if (modoFolhaPolida()) {
          streamsCorTok(rr, 18.0f / rr.h, NV_C_GLASS_FG_38, a);
          float trc, tgc, tbc, tac; streamsTok(NV_C_TEXT_PRIMARY, &trc, &tgc, &tbc, &tac);
          gfx_anel(rr, 18.0f / rr.h, 2.0f, trc, tgc, tbc, tac * a);
        } else if (!gfx_foco_placa(rr, FOLHA_RAIO / rr.h, 1, a)) {
          if (ajustes_vidro()) gfx_cor(rr, FOLHA_RAIO / rr.h, 1, 1, 1, .12f * a);
          else gfx_cor(rr, FOLHA_RAIO / rr.h, .17f, .176f, .204f, a);
        }
      }
      if (ln->tipo == PR_AIRLOCK) {
        const char *tit = ptAirOcupado ? i18n("Mudando o Airlock…")
                        : ptL.airlock  ? i18n("Airlock ativado")
                                       : i18n("Guardar no Airlock");
        const char *sub = ptAirMsg[0] ? i18n(ptAirMsg)
                        : ptL.airlock ? i18n("Protegido contra expiração após 30 dias sem uso no TorBox. OK desativa.")
                                      : i18n("Protege este item contra expiração após 30 dias sem uso no TorBox. OK ativa.");
        const char *ico = ptL.airlock ? "aj_lock" : "aj_lock-open";
        const char *pil = ptAirOcupado ? i18n("Atualizando…") : ptL.airlock ? i18n("Ligado") : i18n("Desligado");
        TxtLinha pl = txt_linha(TXT_MINI, pil, ptL.airlock ? (int)(ar * 255) : 180,
                                ptL.airlock ? (int)(ag * 255) : 180, ptL.airlock ? (int)(ab * 255) : 178, 255);
        float pilW = fmaxf(88.0f, pl.w + 26.0f), pilH = 30.0f;
        GfxRect pr = {ix + iw - pilW, ry + 12, pilW, pilH};
        if (ptAirOcupado) gfx_cor(pr, .5f, 1, 1, 1, .10f * a);
        else if (ptL.airlock) gfx_cor(pr, .5f, ar, ag, ab, .24f * a);
        else gfx_cor(pr, .5f, 1, 1, 1, .08f * a);
        txt_desenhar_alpha(pl, pr.x + (pr.w - pl.w) * .5f, pr.y + (pr.h - pl.h) * .5f, a);
        gfx_icone((GfxRect){ix, ry + 14, 22, 22}, ico,
                  ptL.airlock ? ar : .72f, ptL.airlock ? ag : .72f, ptL.airlock ? ab : .70f, a);
        TxtLinha tl = txt_linha_corta(TXT_PAINEL_ITEM, tit, sel ? 250 : 220, sel ? 250 : 220, sel ? 248 : 218, 255, iw - pilW - 44);
        txt_desenhar_alpha(tl, ix + 32, ry + 10, a);
        if (ptAirMsg[0]) {
          int okMsg = !strncmp(ptAirMsg, "Item guardado", 13) || !strncmp(ptAirMsg, "Item retirado", 13);
          TxtLinha el = txt_linha_corta(TXT_PG_FIM, sub, okMsg ? (int)(ar * 255) : 235,
                                        okMsg ? (int)(ag * 255) : 138, okMsg ? (int)(ab * 255) : 124, 255, iw - 32);
          txt_desenhar_alpha(el, ix + 32, ry + 48, a);
        } else {
          TxtLinha sl = txt_linha_corta(TXT_PG_FIM, sub, 152, 152, 150, 255, iw - 32);
          txt_desenhar_alpha(sl, ix + 32, ry + 48, a);
        }
        continue;
      }
      if (ln->tipo == PR_ESCOLHER) {
        char cc[64];
        txt_desenhar_alpha(txt_linha_corta(TXT_PAINEL_ITEM, "Escolher outra cópia", sel ? 250 : 220, sel ? 250 : 220, sel ? 248 : 218, 255, iw - 200),
                           ix, ry + 16, a);
        if (ptL.nCopias > 0) {
          TxtLinha cl;
          snprintf(cc, sizeof cc, i18n("%d cópias"), ptL.nCopias);
          cl = txt_linha(TXT_PG_FIM, cc, 140, 140, 138, 255);
          txt_desenhar_alpha(cl, ix + iw - cl.w, ry + 20, a);
        }
        continue;
      }
      if (ln->tipo == PR_COPIA) {
        const ParteCopia *c = &ptL.copias[ln->idx];
        char tg[200] = "";
        float mx = ix;
        ptTamanho(c->epBytes, sel, ix, iw, ry, a);
        if (c->item == ptL.item && ptL.estado == PARTES_PRONTO)
          mx += caixaAlta("Cópia atual", ai, agi, abi, mx, ry + 12, a) + 18;
        if (c->tamanho == 2) mx += caixaAlta("Mesmo tamanho", ai, agi, abi, mx, ry + 12, a) + 18;
        if (c->grupo) mx += caixaAlta("Mesmo grupo", ai, agi, abi, mx, ry + 12, a) + 18;
        if (c->temporada > 0) { snprintf(tg, sizeof tg, i18n("Temporada %d"), c->temporada); mx += caixaAlta(tg, 150, 150, 148, mx, ry + 12, a) + 18; }
        snprintf(tg, sizeof tg, "%s%s", c->porque, c->porque[0] ? " · " : "");
        { size_t k = strlen(tg); snprintf(tg + k, sizeof tg - k, i18n("%d arquivos"), c->nArq); }
        txt_desenhar_alpha(txt_linha_corta(TXT_MINI, tg, 150, 150, 148, 255, ix + iw - 140 - mx), mx, ry + 13, a);
        txt_desenhar_alpha(txt_linha_corta(TXT_PG_FIM, c->nome, sel ? 250 : 205, sel ? 250 : 205, sel ? 248 : 203, 255,
                                           iw - 140), ix, ry + 44, a);
        continue;
      }
      { const ParteArq *f = &ptL.arq[ln->idx];
        if (f11) {
          char gb[24], tam[32], parte[48] = "";
          float xnome = ix + 54, direita = ix + iw - 16;
          if (formatarGB(f->bytes, gb, sizeof gb)) {
            snprintf(tam, sizeof tam, "%s GB", gb);
            TxtLinha l = txt_linha(TXT_PAPEL_BODY, tam, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
            txt_desenhar_alpha(l, direita - l.w, ry + (rr.h - l.h) * .5f, sel ? a : a * GFX_TOK_A(NV_C_GLASS_FG_66));
            direita -= l.w + 20;
          }
          if (ln->idx == tocando) desenharAudioBars(ix + 18, ry + 20, 20, a, agora);
          else gfx_icone((GfxRect){ix + 16, ry + 18, 24, 24}, "aj_film", GFX_TOK_RGB(NV_C_GLASS_FG), a);
          int num = partes_numero(&ptL, ln->idx);
          if (num > 0 && dois < 2) snprintf(parte, sizeof parte, i18n("Parte %d"), num);
          char nome[PARTES_NOME + 64];
          if (dois < 2 || !ptRotuloEpisodio(f, nome, sizeof nome))
            snprintf(nome, sizeof nome, "%s%s%s", parte, parte[0] ? " · " : "", f->nome);
          TxtLinha l = txt_linha_corta(sel ? TXT_PAPEL_T22B : TXT_PAPEL_BODY_L, nome,
                                       GFX_TOK_BYTES(NV_C_GLASS_FG), 255, direita - xnome);
          txt_desenhar_alpha(l, xnome, ry + (rr.h - l.h) * .5f, a);
          continue;
        }
        int num = partes_numero(&ptL, ln->idx);
        char tag[48] = "";
        float mx = ix;
        ptTamanho(f->bytes, sel, ix, iw, ry, a);
        if (num > 0 && dois < 2) snprintf(tag, sizeof tag, i18n("Parte %d"), num);
        if (tag[0]) mx += caixaAlta(tag, ai, agi, abi, ix, ry + 12, a) + 18;
        if (ln->idx == tocando) {
          float w2 = caixaAlta("Reproduzindo agora", ai, agi, abi, mx, ry + 12, a);
          desenharAudioBars(mx + w2 + 12, ry + 13, 14, a, agora);
        } else if (ln->idx == ptL.atual) {
          gfx_cor((GfxRect){mx, ry + 17, 7, 7}, .5f, ar, ag, ab, a);
          caixaAlta("Arquivo do addon", 150, 150, 148, mx + 16, ry + 12, a);
        }
        txt_desenhar_alpha(txt_linha_corta(TXT_PG_FIM, f->nome, sel ? 250 : 205, sel ? 250 : 205, sel ? 248 : 203, 255,
                                           iw - 140), ix, ry + (tag[0] || ln->idx == tocando || ln->idx == ptL.atual ? 44 : 30), a); }
      }
    }
    gfx_recorte_voltar(clip);
  }
  if (!f11 || msg || copias) { const char *dica = msg ? "OK ou Voltar fecha" : copias ? "OK abre · Voltar volta"
                       : ptNAbas >= 2 ? "OK toca · ← → abas · Voltar fecha" : "OK toca · Voltar fecha";
    txt_desenhar_alpha(txt_linha_corta(TXT_PG_FIM, dica, 120, 120, 118, 255, iw), ix, cy + ch - pad - 8, a); }
}
// Camada ampliada (escala.h): o corpo desenha na tela virtual.
void stream_folha_desenhar(Uint32 agora) {
  navigationCount=0;
  float anterior = gfx_escala();
  gfx_escala_sair(folhaEscala());
  folhaTrechoAbrir();
  stream_folha_desenharCorpo_(agora);
  folhaTrechoFechar();
  gfx_escala_sair(anterior);
}
static Uint32 folhaAgora;
#include "streams_sub_tv.inc"
// O corpo dentro da ilha (plrilha.h): `a` ja traz a entrada e a saida da
// forma, e a ilha segue chamando o ultimo corpo enquanto encolhe.
static void corpoIlhaFolha(GfxRect c, float a, void *u) {
  (void)u;
  if (folhaRelogio && aberta && a > .5f && ponteiro_ativo()) ponteiro_camada();
  GfxRect panel = folhaRelogio ? ilha_corpo_rect() : c;
  float height = folhaRelogio ? folhaBase + (temServidor() ? FOLHA_SRV_PE : 0) + 16 - NV_ILHA_Y : folhaIlhaH();
  float coverage = fminf(panel.w / FOLHA_W, panel.h / height);
  // A folha ja revelada pode mudar de altura (sem lista <-> lista): o recorte da
  // ilha mostra o que cabe, e o cabecalho nao pisca.
  if (aberta && folhaEntrada > 0 && modoFontesF11()) coverage = fminf(1.0f, panel.w / FOLHA_W);
  float reveal = anim_suave((coverage - .6f) / .36f);   // o conteudo entra nos ultimos 40%
  static Uint32 previous;
  if (aberta && reveal > 0 && previous)
    folhaEntrada += fminf(.05f, (folhaAgora - previous) / 1000.0f);
  previous = folhaAgora;
  // Keep text at its final width, pinned to the clock edge; never squeeze it.
  folhaTrechoAbrir();
  corpoFolha(c.x + c.w - FOLHA_W, FOLHA_W, a * reveal, folhaAgora, 1);
  folhaTrechoFechar();
}
#ifdef NV_DESKTOP_UI
#include "streams_desktop.inc"
#endif
static void stream_folha_desenharCorpo_(Uint32 agora) {
#ifdef NV_DESKTOP_UI
  if (folhaDesktop() && !canaisFolha) { folhaDesktopDesenhar(agora); if (fmAnim > .01f) desenhaFonteMenu(0, NV_TELA_W, NV_TELA_W - 24, ponteiro_ativo() && fmAberto); return; }
  desktop_native_sources(NULL, 0, NULL, 0, 0, 0, 0, 0, 0);
#endif
  if(anim<.005f && !(modoSalaF10() && f10SurfM1d.active)) return;
  folhaGeometria();
  folhaAgora = agora;
  if (folhaIlha()) {
    // O video sem veu cheio: so o degrade do lado da ilha, como Episodios e
    // Audio/Legendas.
    if (modoFontesF11()) {   // F11-13..16: o veu das perguntas, como Legendas e Audio
      unsigned veu = ajustes_vidro() ? NV_C_VEU_PERGUNTA_VIDRO : NV_C_VEU_TELA_SOLIDO;
      gfx_cor((GfxRect){0,0,NV_TELA_W,NV_TELA_H},0,GFX_TOK_RGB(veu),GFX_TOK_A(veu)*anim);
    } else gfx_veu_css((GfxRect){0,0,NV_TELA_W,NV_TELA_H},plrilha_direita()?3:2,1.38f,1.0f,.42f*anim);
    if (!aberta) return;   // fechando: a ilha encolhe com o ultimo corpo
    { PlrIlhaPedido p;
      memset(&p,0,sizeof p);
      p.w = FOLHA_W;
      p.h = folhaIlhaH();
      if (modoPlayerF11()) {
        p.cabFontes = 1;
        p.insetEsq = 32;
      }
      if (fonTv()) {
        static char tit[420];
        snprintf(tit, sizeof tit, "%s%s%s", i18n("Fontes"), contexto[0] && !folhaAviso ? "  \xc2\xb7  " : "",
                 folhaAviso ? "" : contexto);
        p.direita = tit; p.insetEsq = 0; p.semFim = 1;
      }
      p.semSombra = 1;
      if (modoFontesF11()) {
        p.insetEsq = 32.0f; // o corpo desenha o titulo, sem repetir o nome do video
        p.semFim = 1;
        p.semDivisor = 1;
        p.folha = 1;
      }
      p.corpo = corpoIlhaFolha;
      if (fonTv()) fonTvSubPedido(&p);
      plrilha_pedir(&p); }
    return;
  }
  if (folhaRelogio) {
    if (aberta) { ilha_corpo(FOLHA_W, folhaBase + (temServidor() ? FOLHA_SRV_PE : 0) + 16.0f - NV_ILHA_Y, corpoIlhaFolha, NULL); ilha_corpo_sem_sombra(); }
    return; // ilha_desenhar owns the surface, dim and closing.
  }
  if (modoSalaF10()) {
    const int vid = ajustes_vidro();
    if (modoVodGuia()) {
      float x = 1112.0f + folhaF10X() + (1.0f - vodPos) * (808.0f + 48.0f * folhaF10Margem());
      float y = 31.0f + folhaF10Y(), w = 760.0f, h = 1001.0f + folhaF10H();
      GfxRect corpo = { x, y, w, h };
      gfx_sombra_caixa(corpo, 36.0f, 0.0f, 6.0f, 18.0f, streamsPackRGBA(0, 0, 0, (int)((vid ? 150 : 190) * anim)));
      int rim = gfx_vidro_sem_aro;
      gfx_vidro_sem_aro = 1;
      if (vid) {
        gfx_vidro_folha(corpo, 36.0f / h, anim);
        streamsCorTok(corpo, 36.0f / h, NV_C_GLASS_ISLAND, anim);
        gfx_luz_canto(corpo, 36.0f / h, 0.0f, 0.0f, 0.65f, 1.0f, 1.0f, 1.0f, 0.07f * anim);
      } else {
        streamsCorTok(corpo, 36.0f / h, NV_C_GLASS_SOLID, anim);
        gfx_luz_canto(corpo, 36.0f / h, 0.0f, 0.0f, 0.65f, 1.0f, 1.0f, 1.0f, 0.04f * anim);
        // A folha do VOD (BUAiF solido, Hwvvz) nao tem contorno.
      }
      gfx_vidro_sem_aro = rim;
      GfxRecorteAnt clip = gfx_recorte_dentro(corpo.x, corpo.y, corpo.w, corpo.h);
      corpoFolha(corpo.x, corpo.w, anim, agora, 0);
      gfx_recorte_voltar(clip);
      return;
    }
    const int red = ajustes_animacoes_reduzidas();
    F10Rect destF10 = f10_rect_fontes();
    F10Frame frM1d;
    F10M1dPose pose;
    GfxRect corpo;
    float gAlpha, bodyA;
    (void)destF10;
    f10SurfM1dAgora = agora;
    if (f10SurfM1d.active) {
      frM1d = f10_surf_eval(&f10SurfM1d, (uint64_t)agora, red);
      if (aberta && anim >= 0.999f && frM1d.g < 0.01) {
        frM1d = (F10Frame){ 1.0, 1.0, 1, 1 };
      }
    } else {
      double g = f10_unit((double)anim);
      double b = red ? g : f10_unit((g - 0.6) / 0.4);
      frM1d = (F10Frame){ g, b, b >= (red ? 0.5 : 0.8), b >= (red ? 0.5 : 0.8) };
    }
    /* M1d: L-13 expande de 497 px para 1001 px (h = 497 + 504 * g) em 1112,31 . 760x1001. */
    pose = f10_m1d_pose(frM1d, vid, red);
    pose.rect.x += folhaF10X();
    pose.rect.y += folhaF10Y();
    pose.rect.h += folhaF10H() * (pose.rect.h - 497.0) / 504.0;
    corpo = (GfxRect){ (float)pose.rect.x, (float)pose.rect.y, (float)pose.rect.w, (float)pose.rect.h };
    gAlpha = (float)f10_unit(frM1d.g);
    bodyA = (float)pose.body;
    streamsCorTok((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f,
                  vid ? NV_C_VEU_PERGUNTA_VIDRO : NV_C_VEU_TELA_SOLIDO, gAlpha);
    gfx_sombra_caixa(corpo, 36.0f, 0.0f, 6.0f, 18.0f, streamsPackRGBA(0, 0, 0, (int)((vid ? 150 : 190) * gAlpha)));
    int rim = gfx_vidro_sem_aro;
    gfx_vidro_sem_aro = 1;
    if (vid) {
      gfx_vidro_folha(corpo, 36.0f / corpo.h, gAlpha);
      gfx_luz_canto(corpo, 36.0f / corpo.h, 0.0f, 0.0f, 0.65f, 1.0f, 1.0f, 1.0f, 0.07f * gAlpha);
    } else {
      streamsCorTok(corpo, 36.0f / corpo.h, NV_C_SOLID_SHEET_BG, gAlpha);
      gfx_luz_canto(corpo, 36.0f / corpo.h, 0.0f, 0.0f, 0.65f, 1.0f, 1.0f, 1.0f, 0.04f * gAlpha);
      gfx_anel(corpo, 36.0f / corpo.h, 1.0f, 1.0f, 1.0f, 1.0f, 0.08f * gAlpha);
    }
    gfx_vidro_sem_aro = rim;
    GfxRecorteAnt clip = gfx_recorte_dentro(corpo.x, corpo.y, corpo.w, corpo.h);
    if (bodyA > 0.005f) corpoFolha(corpo.x, corpo.w, bodyA, agora, 0);
    else if (juntosui_desenhar_relogio) juntosui_desenhar_relogio(corpo.x + corpo.w - REL_PAD, REL_YC - 20.0f + folhaF10Y(), gAlpha);
    gfx_recorte_voltar(clip);
    return;
  }
  float x=NV_TELA_W-FOLHA_W-FOLHA_MARGEM+(1-anim)*(FOLHA_W+FOLHA_MARGEM);
  if (folhaFone()) x = (1-anim)*(FOLHA_W+FOLHA_MARGEM);
  // A FOLHA E UMA ILHA (dono, 02/10, mockups "Glass UI — ilha"): flutua a
  // NV_FOLHA_MARGEM das tres bordas, raio NV_FOLHA_RAIO, sombra curta e uma
  // luz larga no canto de cima — o mesmo material da ilha do relogio. O ajuste
  // de vidro escolhe o miolo: translucido (gfx_vidro_folha) ou solido.
  { const int vid = folhaFone() ? 0 : ajustes_vidro();
    float topo = folhaFone() ? NV_TELA_H * .14f : FOLHA_MARGEM;
    GfxRect corpo={x,topo,FOLHA_W,NV_TELA_H-topo-(folhaFone()?0:FOLHA_MARGEM)};
    gfx_cor((GfxRect){0,0,NV_TELA_W,NV_TELA_H},0,0,0,0,(vid?.30f:.42f)*anim);
    int rim = gfx_vidro_sem_aro;
    gfx_vidro_sem_aro = 1;
    if (vid) {
      gfx_vidro_folha(corpo,FOLHA_RAIO_IL/corpo.h,anim);
      // Frost samples the frame captured before this surface. Apply density
      // after the glass so that captured hero text cannot bypass the backing.
      gfx_cor(corpo,FOLHA_RAIO_IL/corpo.h,.055f,.059f,.071f,.88f*anim);
    } else {
      plrui_material_s(corpo,FOLHA_RAIO_IL,0,anim,1);
      // Phone: the sheet is opaque (mock); the detail page must not ghost through.
      if (folhaFone()) gfx_cor(corpo,FOLHA_RAIO_IL/corpo.h,.055f,.059f,.071f,.98f*anim);
    }
    gfx_vidro_sem_aro = rim; }
  float topo = folhaFone() ? NV_TELA_H * .14f : FOLHA_MARGEM;
  GfxRecorteAnt clip = gfx_recorte_dentro(x,topo,FOLHA_W,NV_TELA_H-topo-(folhaFone()?0:FOLHA_MARGEM));
  corpoFolha(x, FOLHA_W, anim, agora, 0);
  gfx_recorte_voltar(clip);
}
// `anim` aqui e o alfa do corpo (sombra a variavel da mola de proposito: na
// ilha quem manda na opacidade e a forma, nao a mola da folha).
#ifdef NV_SHOT_HOOKS
float stream_folha_aba_acesa(void) { return abaAcesa; }
float stream_folha_topo(void) { return FOLHA_TOPO; }
static float folhaRecorteY;
float stream_folha_recorte_y(void) { return folhaRecorteY; }
#endif
static float trocaEase(Uint32 agora) {
  float t=(float)(agora-trocaDesde)/FOLHA_TROCA_MS;
  if(ajustes_animacoes_reduzidas()||t>=1.0f) return 1.0f;
  t=1.0f-t; return 1.0f-t*t*t;
}
static void canaisFoco(int i,int b) { (void)b;grupo=1;foco=i; }
static void canaisEscolher(int i,int b) {
  canaisFoco(i,b);
  int r=fontescanais_escolher(i,time(NULL));
  if (r>0) {
    printf("[esportes] canal escolhido: linha=%d\n",i);fflush(stdout);
    aberta=0;
  }
}
static void canaisBotao(int i,int b) { (void)b;grupo=-1;foco=i; }
static void canaisBotaoAgir(int i,int b) {
  canaisBotao(i,b);
  if (i==0) { fontescanais_atualizar();canaisAviso[0]=0; }
  else aberta=0;
}
static void canaisEvento(const SDL_Event *e) {
  if (e->type!=SDL_KEYDOWN) return;
  SDL_Keycode k=e->key.keysym.sym;
#ifdef NV_TOUCH_UI
  toquerol_limpar(&toqueFontes);
#endif
  const FontesCanais *s=fontescanais_estado();
  if (k==SDLK_ESCAPE || k==SDLK_AC_BACK || k==SDLK_BACKSPACE || k==SDLK_DELETE) { aberta=0;return; }
  if (k==SDLK_r) { fontescanais_atualizar();return; }
  if (k==SDLK_UP) { if (grupo==1 && foco>0) foco--;else {grupo=-1;foco=0;} }
  else if (k==SDLK_DOWN) { if(grupo==-1){grupo=1;foco=0;}else if(foco+1<s->n)foco++; }
  else if (k==SDLK_LEFT || k==SDLK_RIGHT) { if(grupo==-1)foco=k==SDLK_LEFT?0:1; }
  else if (k==SDLK_PAGEUP) foco=foco>5?foco-5:0;
  else if (k==SDLK_PAGEDOWN) foco=foco+5<s->n?foco+5:s->n>0?s->n-1:0;
  else if ((k==SDLK_RETURN || k==SDLK_KP_ENTER || k==SDLK_SPACE) && !e->key.repeat) {
    if (grupo==-1) canaisBotaoAgir(foco,0);else canaisEscolher(foco,0);
  }
}
static void canaisAtualizar(float dt) {
  medirCabecalho();
  const FontesCanais *s=fontescanais_estado();
  if (!s->ativo || !nv_perfil_fonte_atual(s->perfil)) { aberta=0;fontescanais_limpar(); }
  anim=anim_mola(anim,aberta?1:0,dt,NV_MOLA_TELA);
  folhaGeometria();alturaTotal=s->n*(FOLHA_LINHA_H+FOLHA_LINHA_GAP);
  if (foco>=s->n && grupo==1) foco=s->n?s->n-1:0;
#ifdef NV_TOUCH_UI
  if (toquerol_livre(&toqueFontes)) return;
#endif
  float alvo=rolagem;
  if(grupo==1){float y=foco*(FOLHA_LINHA_H+FOLHA_LINHA_GAP);if(y<alvo)alvo=y;if(y+FOLHA_LINHA_H>alvo+areaLista())alvo=y+FOLHA_LINHA_H-areaLista();}
  alvo=fmaxf(0,fminf(alvo,fmaxf(0,alturaTotal-areaLista())));
  rolagem=anim_mola2(&velRol,rolagem,alvo,dt,NV_MOLA2_SCROLL);
}
/* EPG times describe the matched programme, not just a live channel. */
static int canaisHorario(const FonteCanal *c,time_t agora,char *out,size_t n) {
  if (!n) return 0;
  out[0]=0;
  if (c->inicio<=0) return 0;
  if (c->inicio<=agora && c->fim>agora) {
    snprintf(out,n,"%s",i18n("Ao vivo"));return 1;
  }
  struct tm inicio,hoje;char hora[24],data[24];
  if (!localtime_r(&c->inicio,&inicio) || !localtime_r(&agora,&hoje)) return 0;
  hora_tela(hora,sizeof hora,&inicio);
  if (inicio.tm_year==hoje.tm_year && inicio.tm_yday==hoje.tm_yday) snprintf(out,n,"%s",hora);
  else { strftime(data,sizeof data,ajustes_idioma()==IDIOMA_EN?"%m/%d":"%d/%m",&inicio);snprintf(out,n,"%s %s",data,hora); }
  return 0;
}
static void corpoCanais(float lx,float rw,float tx,float tr,float a,Uint32 agora,int ptr) {
  const FontesCanais *s=fontescanais_estado();float oy=folhaOY;
  time_t agoraT=time(NULL);
  medirCabecalho();
  txt_desenhar_alpha(txt_linha_corta(TXT_HERO_META,s->titulo,158,158,156,255,tr-tx),tx,oy+72,a);
  txt_desenhar_alpha(txt_linha_corta(TXT_ILHA_TITULO,"Fontes",243,242,239,255,titMaxCab),tx,oy+94,a);
  float bx=lx+rw-bwCab[0]-bwCab[1]-gapCab;
  for(int i=0;i<2;i++) {
    GfxRect r={bx,oy+FOLHA_CAB_Y,bwCab[i],FOLHA_CHIP_H};
    chipFolha(r,rotCab[i],rotWCab[i],icoCab[i],foco_vivo(bwCab,i,grupo==-1&&foco==i),0,a);
    if(ptr)ponteiro_alvo(r.x,r.y,r.w,r.h,canaisBotao,canaisBotaoAgir,i,0);
    bx+=bwCab[i]+gapCab;
  }
  const char *nomes[]={i18n("Todos")};int contagem[]={s->n};
  plrui_seg(nomes,contagem,1,0,-1,tx,oy+FOLHA_ABAS_Y,a);
  GfxRecorteAnt clip = gfx_recorte_dentro(lx,FOLHA_TOPO,rw,areaLista());
  for(int i=0;i<s->n;i++) {
    GfxRect r={lx,FOLHA_TOPO+i*(FOLHA_LINHA_H+FOLHA_LINHA_GAP)-rolagem,rw,FOLHA_LINHA_H};
    if(r.y+r.h<FOLHA_TOPO || r.y>folhaBase)continue;
    { float f=foco_vivo(&canaisFolha,i,grupo==1&&foco==i); if(f>0)plrui_linha_foco_aro(r,18,a*f); }
    const FonteCanal *c=&s->canais[i];
    char quando[64];int vivo=canaisHorario(c,agoraT,quando,sizeof quando);
    float nomeW=tr-tx;
    if (quando[0]) {
      TxtLinha q=txt_linha_corta(TXT_HERO_META,quando,vivo?114:158,vivo?201:158,vivo?158:156,255,(tr-tx)*.55f);
      txt_desenhar_alpha(q,tr-q.w,r.y+21,a);nomeW=fmaxf(1,nomeW-q.w-20);
    }
    txt_desenhar_alpha(txt_linha_corta(TXT_CALLOUT,c->nome,243,242,239,255,nomeW),tx,r.y+15,a);
    char meta[400];snprintf(meta,sizeof meta,"%s · %s",c->conta,c->programa);
    txt_desenhar_alpha(txt_linha_corta(TXT_HERO_META,meta,158,158,156,255,tr-tx),tx,r.y+57,a);
    if(ptr)ponteiro_alvo_faixa(r.x,r.y,r.w,r.h,FOLHA_TOPO,folhaBase,canaisFoco,canaisEscolher,i,0);
  }
  if(!s->n) {
    const char *msg=s->buscando?"Buscando no guia…":"Nenhum canal encontrado para este evento";
    txt_desenhar_alpha(txt_linha_corta(TXT_BODY,i18n(msg),158,158,156,255,tr-tx),tx,FOLHA_TOPO+42,a);
  }
  gfx_recorte_voltar(clip);
  if(s->buscando)plrui_anel(tx+12,folhaBase-20,20,1,agora,a);
  if(canaisAviso[0])txt_desenhar_alpha(txt_linha_corta(TXT_HERO_META,canaisAviso,158,158,156,255,tr-tx),tx,folhaBase+6,a);
}

// FOLHA DO VOD DA GUIA (BUAiF). Cabecalho de grupo pJx7I: "4K" no corpo 22
// ($glass-fg), o selo HDR/SDR em caption forte e a contagem a direita, sem fio.
static void vodCabecalhoGrupo(int g, float lx, float rw, float y, float a) {
  float fr, fg, fb, fa, mr, mg, mb, ma;
  streamsTok(NV_C_GLASS_FG, &fr, &fg, &fb, &fa);
  streamsTok(NV_C_GLASS_FG_66, &mr, &mg, &mb, &ma);
  float base = y + 14.0f + 27.0f;
  TxtLinha l = txt_linha(txt_papel_vod(NV_TXT_BODY_L_SIZE, NV_TXT_BODY_L_WEIGHT), GRUPO_NOME[g / 2],
                         (int)(fr * 255), (int)(fg * 255), (int)(fb * 255), 255);
  TxtLinha s = txt_linha(txt_papel_vod(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_STRONG_WEIGHT), g % 2 == 0 ? "HDR" : "SDR",
                         (int)(mr * 255), (int)(mg * 255), (int)(mb * 255), 255);
  char q[48];
  snprintf(q, sizeof q, i18n(secN[g] == 1 ? "%d fonte" : "%d fontes"), secN[g]);
  TxtLinha c = txt_linha(txt_papel_vod(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT), q,
                         (int)(mr * 255), (int)(mg * 255), (int)(mb * 255), 255);
  txt_desenhar_alpha(l, lx + 20.0f, base - l.h, fa * a);
  txt_desenhar_alpha(s, lx + 20.0f + l.w + 10.0f, base - s.h, ma * a);
  txt_desenhar_alpha(c, lx + rw - 20.0f - c.w, base - c.h, ma * a);
}
// "Áudio EN · PT": os codigos declarados pelo addon, na ordem dele.
static void vodAudio(const Stream *s, char *out, size_t tam) {
  size_t u;
  int n = 0;
  const char *p = s->audioIdiomas, *fim = p + strnlen(p, sizeof s->audioIdiomas);
  out[0] = 0;
  if (!*p) return;
  u = (size_t)snprintf(out, tam, "%s", i18n("Áudio"));
  while (p < fim && u + 8 < tam) {
    const char *f = memchr(p, ',', (size_t)(fim - p)), *ate = f ? f : fim;
    while (p < ate && isspace((unsigned char)*p)) p++;
    if (ate > p && faixaIdiomaInformado(p, (size_t)(ate - p))) {
      if (n++) u += (size_t)snprintf(out + u, tam - u, " ·");
      out[u++] = ' ';
      for (const char *c = p; c < ate && c - p < 3 && u + 1 < tam; c++) out[u++] = (char)toupper((unsigned char)*c);
      out[u] = 0;
    }
    p = f ? f + 1 : fim;
  }
  if (!n) out[0] = 0;
}
// OS TEXTOS DE UMA LINHA, montados uma vez. Nada aqui muda com o quadro: marca,
// tamanho, addon, titulo, qualidade, selos em ordem, audio e arquivo saem da
// fonte, dos ajustes (folhaDadosVersao) e do titulo aberto (vodTituloVer). So o
// "falhou ha N min" anda sozinho, e refaz a cada segundo.
#define VOD_TEXTOS 16
enum { VOD_COR_ACENTO, VOD_COR_AMBAR, VOD_COR_CINZA };
typedef struct {
  int i, melhor, varias, atual, preferida, audioFora, pesada, coloridos, nSelos;
  int cache, altura;
  unsigned versao, titulo, pacote, selosVer;
  uint64_t bytes, badges;
} VodChave;
typedef struct {
  VodChave k;
  int ok, temM, ponto, cor, nBits;
  long falhou;
  time_t seg;
  char m[192], gb[24], pv[160], t[192], q[40], au[64], arq[512];
  uint64_t bits[64];
} VodTexto;
static unsigned vodTituloVer = 1;
// Nome, episodio e contexto sao da folha inteira: conferidos uma vez por desenho.
static void vodTituloConferir(void) {
  static struct { char nome[160], titulo[160], contexto[320], lista[64], pedido[64]; int canal; } visto;
  if (visto.canal == canalFolha && !strcmp(visto.nome, nomeFolha) && !strcmp(visto.titulo, tituloItemFolha) &&
      !strcmp(visto.contexto, contexto) && !strcmp(visto.lista, alvoLista) && !strcmp(visto.pedido, alvoPedido)) return;
  visto.canal = canalFolha;
  snprintf(visto.nome, sizeof visto.nome, "%s", nomeFolha);
  snprintf(visto.titulo, sizeof visto.titulo, "%s", tituloItemFolha);
  snprintf(visto.contexto, sizeof visto.contexto, "%s", contexto);
  snprintf(visto.lista, sizeof visto.lista, "%s", alvoLista);
  snprintf(visto.pedido, sizeof visto.pedido, "%s", alvoPedido);
  vodTituloVer++;
}
static const VodTexto *vodTexto(int i) {
  static VodTexto tab[VOD_TEXTOS];
  const Stream *s = &lista[i];
  VodTexto *v = &tab[(unsigned)i % VOD_TEXTOS];
  VodChave k;
  memset(&k, 0, sizeof k);
  folhaDados();
  k.i = i; k.melhor = melhorFolha; k.varias = nOrdem > 1; k.atual = atual; k.preferida = preferida;
  k.audioFora = audioext_marcada(s->url); k.pesada = fitPesada(i);
  k.coloridos = ajustes_selos_coloridos(); k.nSelos = s->nSelosPacote; k.selosVer = s->selosPacoteVer;
  k.pacote = selospacote_versao(); k.versao = folhaDadosVersao; k.titulo = vodTituloVer;
  // O debrid, a sonda e o cabecalho do arquivo completam a fonte ja listada.
  k.cache = (!!s->emCache) | ((!!s->cacheNegado) << 1) | ((!!s->foraCache) << 2) |
            ((!!s->cacheNativo) << 3) | ((!!s->naoVideo) << 4) | ((!!s->dolbyVision) << 5) |
            ((!!s->foraDebrid) << 6) | ((!!s->urlP2P) << 7) | (s->debridServico << 8);
  k.altura = s->altura; k.bytes = s->tamanhoBytes; k.badges = s->badges;
  if (v->ok && !memcmp(&v->k, &k, sizeof k) && (v->falhou < 0 || v->seg == time(NULL))) return v;
  v->k = k; v->ok = 1; v->seg = time(NULL);
  v->falhou = stream_vod_falhou_ha(i);
  v->temM = temMarca(i, 0);
  v->m[0] = 0; v->ponto = 1; v->cor = VOD_COR_ACENTO;
  if (v->temM) {
    char *m = v->m;
    const int livre = i != atual && i != preferida;
#define VOD_MARCA(txt) do { size_t u_ = strlen(m); snprintf(m + u_, sizeof v->m - u_, "%s%s", u_ ? " · " : "", i18n(txt)); } while (0)
    if (i == atual) { VOD_MARCA("Reproduzindo agora"); v->ponto = 0; }
    else if (i == preferida) VOD_MARCA("Sua escolha anterior");
    if (i == melhorFolha && nOrdem > 1) VOD_MARCA(k.pesada ? "Escolha automática" : "Melhor para esta TV");
    if (k.pesada) {
      VOD_MARCA("Acima da conexão");
      if (livre) v->cor = VOD_COR_AMBAR;
    }
    if (!canalFolha && v->falhou >= 0) {
      char d[80]; size_t u = strlen(m);
      snprintf(d, sizeof d, i18n("falhou há %d min"), (int)(v->falhou / 60));
      snprintf(m + u, sizeof v->m - u, "%s%s", u ? " · " : "", d);
      if (livre && !k.pesada) v->cor = VOD_COR_CINZA;
    }
    if (s->foraCache && !cacheConfirmado(s)) {
      VOD_MARCA("Fora do cache");
      if (livre && !k.pesada) v->cor = VOD_COR_CINZA;
    }
    if (k.audioFora) VOD_MARCA("Audio source");
#undef VOD_MARCA
  }
  v->gb[0] = 0;
  if (formatarGBFonte(s, v->gb, sizeof v->gb) && v->gb[0]) { size_t u = strlen(v->gb); snprintf(v->gb + u, sizeof v->gb - u, " GB"); }
  legendaProvedor(s, v->pv, sizeof v->pv);
  { char nome[96], ep[64];
    const char *c1 = strchr(alvoLista, ':'), *c2 = c1 ? strchr(c1 + 1, ':') : NULL;
    tituloConteudo(s, nome, sizeof nome, ep, sizeof ep);
    if (ep[0] && c1 && c2) {
      char se[24]; snprintf(se, sizeof se, i18n("T%d:E%d"), atoi(c1 + 1), atoi(c2 + 1));
      snprintf(v->t, sizeof v->t, "%s · %s", nome, se);
    } else snprintf(v->t, sizeof v->t, "%s", nome); }
  { char rs[16], fx[16]; int hd;
    // "2160p · DV": a altura e a faixa por extenso, como na prancha; os selos
    // de faixa (v-*) saem da fileira de logos para nao dizer duas vezes.
    rotuloQualidade(s, rs, sizeof rs, fx, sizeof fx, &hd);
    if (s->altura > 0) snprintf(rs, sizeof rs, "%dp", s->altura);
    { uint64_t b = s->badges;
      if (s->dolbyVision || (b & badges_bit("v-dv"))) snprintf(fx, sizeof fx, "DV");
      else if (b & badges_bit("v-hdr10plus")) snprintf(fx, sizeof fx, "HDR10+");
      else if (b & badges_bit("v-hdr10")) snprintf(fx, sizeof fx, "HDR10");
      else if (b & badges_bit("v-hlg")) snprintf(fx, sizeof fx, "HLG"); }
    if (fx[0]) snprintf(v->q, sizeof v->q, "%s · %s", rs, fx); else snprintf(v->q, sizeof v->q, "%s", rs); }
  { uint64_t logos = logosDa(s, 0) & ~(badges_bit("v-dv") | badges_bit("v-hdr") | badges_bit("v-hdr10") |
                                       badges_bit("v-hdr10plus") | badges_bit("v-hlg") | badges_bit("v-sdr"));
    // Ordem da prancha: qualidade/codec, audio, canais; o resto depois.
    static const char *const ORDEM[] = { "q-remux", "q-bluray", "q-webdl", "q-webrip", "q-seadex", "co-x265", "co-x264",
                                         "co-av1", "a-atmos", "a-truehd", "a-dtsx", "a-dtshdma", "a-dtshd", "a-dts",
                                         "a-ddp", "a-dd", "c-71", "c-51" };
    const int nOrd = (int)(sizeof ORDEM / sizeof ORDEM[0]);
    v->nBits = 0;
    for (int b = 0; b < nOrd + 64 && logos; b++) {
      uint64_t bit = b < nOrd ? badges_bit(ORDEM[b]) : UINT64_C(1) << (b - nOrd);
      if (!(logos & bit)) continue;
      logos &= ~bit;
      v->bits[v->nBits++] = bit;
    } }
  vodAudio(s, v->au, sizeof v->au);
  { const char *arq = arquivoGuiaDa(s);
    snprintf(v->arq, sizeof v->arq, "%s", arq ? arq : "");
    for (char *p = v->arq; *p; p++) if ((unsigned char)*p < 32) *p = ' '; }
  return v;
}
// Linha de fonte QuAs5 (Ur8x9 repouso / bAcVj foco), 680 de largura,
// padding 14/20, r-card. Marca (ponto ou equalizador + texto), titulo 22,
// selos (qualidade, logos a 18 px com gap 10, audio), arquivo; a direita o
// tamanho e o addon com o ponto de estado.
// Cores chapadas, depois os selos, depois os textos: nada na linha se cobre, e
// intercalar trocava de programa e de textura ate oito vezes por linha.
static void vodLinha(int i, GfxRect r, int sel, float a, Uint32 agora) {
  const Stream *s = &lista[i];
  const VodTexto *v = vodTexto(i);
  float ar, ag, ab, tr_, tg, tb, ta;
  float fr, fg, fb, fa, mr, mg, mb, ma, sr, sg, sb, sa;
  float tx = r.x + 20.0f, tr = r.x + r.w - 20.0f, cy = r.y + 14.0f;
  ajustes_acento(&ar, &ag, &ab);
  streamsTok(NV_C_TEXT_PRIMARY, &tr_, &tg, &tb, &ta);
  if (sel) {
    streamsCorTok(r, (float)NV_R_CARD / r.h, NV_C_GLASS_FG_38, a);
    gfx_anel(r, (float)NV_R_CARD / r.h, 2.0f, tr_, tg, tb, ta * a);
  }
  streamsTok(sel ? NV_C_TEXT_PRIMARY : NV_C_GLASS_FG, &fr, &fg, &fb, &fa);
  streamsTok(sel ? NV_C_TEXT_PRIMARY : NV_C_GLASS_FG_88, &mr, &mg, &mb, &ma);
  streamsTok(sel ? NV_C_TEXT_PRIMARY : NV_C_GLASS_FG_66, &sr, &sg, &sb, &sa);
#define VOD_TXT(papel, texto, R, G, B, larg) txt_linha_corta(papel, texto, (int)((R) * 255), (int)((G) * 255), (int)((B) * 255), 255, larg)
  const TxtEstilo t16s = txt_papel_vod(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_STRONG_WEIGHT);
  const TxtEstilo t16m = txt_papel_vod(NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT);
  TxtLinha lm = { 0 }, lt, lq, la = { 0 };
  float mx = tx, my = cy;
  if (v->temM) {
    if (v->ponto) {
      float dr = ar, dg = ag, db = ab, da = 1.0f, x_;
      if (v->cor == VOD_COR_AMBAR) streamsTok(NV_C_PRESSURE_WARN, &dr, &dg, &db, &x_);
      else if (v->cor == VOD_COR_CINZA) streamsTok(NV_C_GLASS_FG_45, &dr, &dg, &db, &da);
      gfx_cor((GfxRect){ mx, cy + 6.0f, 7.0f, 7.0f }, .5f, dr, dg, db, da * a);
      mx += 15.0f;
    } else {
      // audio-lines 16 px ($accent; no foco $text-primary), com o mesmo
      // movimento do equalizador da folha (parado no Movimento Reduzido).
      static const float parado[6] = { .35f, .72f, .52f, .9f, .44f, .64f };
      float er = sel ? tr_ : ar, eg = sel ? tg : ag, eb = sel ? tb : ab;
      for (int k = 0; k < 6; k++) {
        float nivel = parado[k];
        if (!ajustes_animacoes_reduzidas()) nivel = .22f + .78f * (.5f + .5f * sinf((float)agora * .0042f + k * .82f));
        float hb = 16.0f * (.25f + .75f * nivel);
        gfx_cor((GfxRect){ mx + k * 2.8f, cy + 2.0f + 16.0f - hb, 1.6f, hb }, .5f, er, eg, eb, a);
      }
      mx += 24.0f;
    }
    lm = VOD_TXT(t16s, v->m, mr, mg, mb, tr - mx);
    cy += VOD_MARCA_H;
  }
  // Lado: tamanho (corpo 22/500) e o addon com o ponto de estado de 8 px.
  const TxtLinha lg = VOD_TXT(txt_papel_vod(NV_TXT_BODY_L_SIZE, NV_TXT_BODY_L_WEIGHT), v->gb, fr, fg, fb, 200.0f);
  const TxtLinha lp = VOD_TXT(t16m, v->pv, sr, sg, sb, 260.0f);
  const float py = cy + 27.0f + 6.0f;
  { int estado = fonteEstado(i, v->falhou);
    if (ehServidor(s)) estado = s->naoVideo || s->conferencia == FA_RUIM ? FA_RUIM : s->conferencia == FA_OK ? FA_OK : FA_NADA;
    if (estado == FA_NADA || estado == FA_OK) streamsCorTok((GfxRect){ tr - 8.0f, py + (lp.h - 8.0f) * .5f, 8.0f, 8.0f }, .5f, NV_C_PRESSURE_OK, a);
    else vtui_estado_ponto(estado, tr - 9.0f, py + (lp.h - 10.0f) * .5f, a); }
  const float txtW = tr - tx - fmaxf((float)lg.w, lp.w + 16.0f) - 16.0f, lim = tx + txtW;
  const float ty = cy, qy = ty + 27.0f + 4.0f, ay = qy + 19.0f + 4.0f;
  lt = VOD_TXT(txt_papel_vod(NV_TXT_BODY_L_SIZE, sel ? 700 : NV_TXT_BODY_L_WEIGHT), v->t, fr, fg, fb, txtW);
  lq = VOD_TXT(t16s, v->q, mr, mg, mb, txtW);
  float sx = tx + lq.w + 10.0f;
  for (int b = 0; b < v->nBits; b++) {
    float w = badges_desenhar_tom(v->bits[b], sx, qy + .5f, lim - sx, 18.0f, 1, 1, 1, (sel ? .78f : .52f) * a);
    if (w <= 0) break;
    sx += w + 10.0f;
  }
  if (v->au[0] && sx < lim - 40.0f) la = VOD_TXT(t16m, v->au, sr, sg, sb, lim - sx);
  if (v->temM) txt_desenhar_alpha(lm, mx, my, ma * a);
  if (v->gb[0]) txt_desenhar_alpha(lg, tr - lg.w, ty, fa * a);
  txt_desenhar_alpha(lp, tr - 16.0f - lp.w, py, sa * a);
  txt_desenhar_alpha(lt, tx, ty, fa * a);
  txt_desenhar_alpha(lq, tx, qy, ma * a);
  txt_desenhar_alpha(la, sx, qy, sa * a);
  if (v->arq[0]) txt_desenhar_alpha(VOD_TXT(t16m, v->arq, sr, sg, sb, tr - tx), tx, ay, sa * a);
#undef VOD_TXT
}

static const char *fraseFolhaVazia(char *frase, size_t cap, int *voltar) {
  // A FOLHA VAZIA DIZ A CAUSA (B6/#107, D5). So quando a lista esta vazia
  // de verdade (n == 0): lista cheia com filtro de provedor que nao casa
  // nada fica na frase generica, porque ali a causa e o filtro na tela.
  // Ordem: torrent descartado por falta de debrid primeiro (se havia fonte,
  // "os addons nao tem" seria falso), depois o resumo da consulta.
  char causa[160];
  int buscando = addons_estado() == ADD_BUSCANDO;
  // Uma aba parcial pode continuar selecionada depois do fim da busca,
  // mesmo com fontes de outros provedores. OK não deve repetir o pedido.
  *voltar = !buscando && n > 0 && filtro > 0 && provEstado[filtro] == ADDON_ABA_INCONCLUSIVA;
  const char *s = NULL;
  if (frase) {
    s = fraseVazioAba(filtro);
    if (!s) s = buscando ? "Buscando fontes nos addons…" : "Nenhuma fonte direta disponível. Use Recarregar para tentar novamente.";
    if (!canalFolha && !buscando && folhaBloqueada)
      s = "Nenhuma fonte passa pelos filtros";
    const char *chips = buscando ? NULL : fraseVazioChips();
    if (chips) s = chips;
  }
  if (!buscando && n == 0) {
    int tem = 0, p2p = stream_torrents_para_p2p();
    const char *dica = NULL;
    // #505: o descarte que pede P2P (o notWebReady do .tpk) nao e falta de
    // debrid — debrid ativo nao o oferece (fonteOferecida), e ligar uma
    // conta nao o traz de volta. A causa certa e o P2P desligado.
    if (p2p > 0) {
      snprintf(causa,sizeof causa,"%s",i18n("As fontes desta lista são P2P (torrent)"));
      tem = 1;
    } else if (descartadosSemDebrid - descartadosP2P > 0 && !debrid_ativo()) {
      snprintf(causa,sizeof causa,i18n("%d fontes precisam de uma conta de debrid, e nenhuma está ligada"),descartadosSemDebrid - descartadosP2P);
      tem = 1;
    } else tem = addons_motivo_vazio_dica(causa, sizeof causa, &dica);
    if (tem) {
      *voltar = dica != NULL && tem != 2;
      if (!frase) return NULL;
      if (!dica) dica = p2p > 0
          ? i18n("Ligue o P2P em Ajustes ou conecte uma conta de debrid.")
          : i18n("Use Recarregar para tentar novamente.");
      size_t fim = strlen(causa);
      snprintf(frase, cap, fim && causa[fim - 1] == '.' ? "%s %s" : "%s. %s", causa, dica);
      s = frase;
    }
  }
  return s;
}
static void desenhaVazioF11(float lx, Uint32 agora, int ptr, const char *frase, int voltar, float a) {
  int v = vazioF11();
  const char *bot = vazioF11Botao(v, voltar);
  const float w = 696.0f, tw = 560.0f, topo = 245.0f + folhaF10Y(), base = FONTES_F11_Y + FONTES_F11_VAZIO_H - 32.0f;
  float cx = lx + w * 0.5f, th, y, h, g = gfx_opacidade_grupo;
  TxtLinha l = txt_linha_corta(TXT_PAPEL_BODY_L, frase, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, tw + 60.0f);
  int uma = (float)l.w <= tw;
  gfx_opacidade_grupo = 0.0f;
  th = uma ? (float)l.h : txt_bloco_corta(TXT_PAPEL_BODY_L, frase, GFX_TOK_BYTES(NV_C_GLASS_FG), 0, 0, tw, 30.0f, 1.0f, 2);
  gfx_opacidade_grupo = g;
  h = 40.0f + 16.0f + th + (bot ? 22.0f + 60.0f : 0.0f);
  y = topo + fmaxf(0.0f, (base - topo - h) * 0.5f);
  if (v == FV_BUSCANDO) plrui_anel(cx, y + 20.0f, 40.0f, 1, agora, a);
  else gfx_icone((GfxRect){ cx - 20.0f, y, 40.0f, 40.0f }, v == FV_FILTRO ? "aj_funnel" : "aj_circle-alert",
                 GFX_TOK_RGB(NV_C_GLASS_FG), GFX_TOK_A(NV_C_GLASS_FG_66) * a);
  y += 56.0f;
  if (uma) txt_desenhar_alpha(l, cx - (float)l.w * 0.5f, y, GFX_TOK_A(NV_C_GLASS_FG_88) * a);
  else txt_bloco_centro_bruto(TXT_PAPEL_BODY_L, i18n(frase), GFX_TOK_BYTES(NV_C_GLASS_FG), cx - tw * 0.5f, y, tw, 30.0f, GFX_TOK_A(NV_C_GLASS_FG_88) * a, 2);
  y += th + 22.0f;
  if (bot) {
    float bw = fmaxf(240.0f, modal21_botao_largura(i18n(bot), NULL));
    GfxRect b = { cx - bw * 0.5f, y, bw, 60.0f };
    modal21_botao(b, i18n(bot), NULL, grupo == 1, MODAL21_BTN_FOCO_BRANCO, a);
    if (ptr) ponteiro_alvo(b.x, b.y, b.w, b.h, ponteiroFolhaLinha, NULL, 0, 0);
  }
}

static void corpoFolha(float x, float w, float anim, Uint32 agora, int ilha) {
  const int nv = fonTv();
  float ar, ag, ab;
  int ai, nf, automatica, melhor;
  int f10 = modoSalaF10();
  int vodGuia = f10 && modoVodGuia();
  int vodF11 = !f10 && modoFolhaVod();
  int polida = f10 || vodF11;
  int abasVod = vodGuia || vodF11;
  int linhasVod = modoVodCompacto();
  float lx = polida ? (x + 32.0f) : (x + FOLHA_PAD_E);
  float rw = vodF11 && filtro == -1 && ondever_n(alvoPedido) <= 2 ? 696.0f : polida ? 680.0f : (w - FOLHA_PAD_E - FOLHA_PAD_D);
  float tx = polida ? (lx + 20.0f) : (lx + FOLHA_TXT);
  float tr = polida ? (lx + rw - 20.0f) : (lx + rw - FOLHA_TXT);
  if (nv) { lx = x + 28.0f; rw = 704.0f; tx = lx + 20.0f; tr = lx + rw - 20.0f; }
  const float oy=folhaOY, dyF10=f10 || modoPlayerF11() ? folhaF10Y() : 0.0f;
  GfxRect ilhaR={x,0,w,NV_TELA_H};
  ajustes_acento(&ar,&ag,&ab);
  ai=(int)(ar*255.0f+.5f);
  if (folhaRelogio) ilhaR = ilha_corpo_rect();
  else if (ilha) plrilha_rect(&ilhaR);
  int ptr = aberta && anim > .5f;
#ifdef NV_TOUCH_UI
  toquerol_vincular(&toqueFontes, (GfxRect){x, FOLHA_TOPO, w, areaLista()},
                   gfx_escala(), 0, alturaTotal - areaLista() + 40, 1, &rolagem);
  if (ptr) ponteiro_rolagem(toqueFontesRolar);
#endif
  if (ptr && ilha) {
    ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, ponteiroFolhaFora, 0, 0);
    ponteiro_alvo(ilhaR.x, ilhaR.y, ilhaR.w, ilhaR.h, NULL, NULL, 0, 0);
  } else if (ptr) {
    ponteiro_alvo(0, 0, x, NV_TELA_H, NULL, ponteiroFolhaFora, 0, 0);
    // O painel em si absorve o clique no vazio (nao fecha, nao da OK).
    ponteiro_alvo(x, 0, FOLHA_W, NV_TELA_H, NULL, NULL, 0, 0);
  }
  if (vodF11 && (detAberto || ptAberto)) {
    if (ptAberto) desenhaPartes(x, w, ptr, agora, anim);
    else desenhaDetalhe(x, w, ptr, anim);
    return;
  }
  if (canaisFolha) { corpoCanais(lx,rw,tx,tr,anim,agora,ptr);return; }
  // CABECALHO, tres faixas (ver FOLHA_CAB_Y): kicker, titulo com os botoes a
  // direita, abas de addon.
  //
  // A LINHA DE AJUDA so aparece com a fileira de botoes em foco, NO LUGAR do
  // kicker: "Sem HDR" nao se explica pelo rotulo (e no degrau compacto o
  // filtro e so um icone), e uma linha propria empurrava as abas para baixo
  // a cada vez que o foco subia.
  const char *ajuda=NULL, *ajudaNv=NULL;
  if (grupo==-1) {
    if(botaoDe(foco)==BT_SEM_HDR)
      ajuda="Imagem preta com o áudio tocando? Recarrega esta fonte sem HDR nem Dolby Vision.";
    else if(botaoDe(foco)==BT_RECARREGAR)
      ajuda="Atualizar fontes · Busca novamente nos add-ons e servidores.";
    else if(botaoDe(foco)==BT_RECARREGAR_FONTE)
      ajuda="Recarregar vídeo · Reinicia a reprodução da fonte atual.";
    else if(botaoDe(foco)==BT_FECHAR)
      ajuda="Fechar a folha de fontes (Voltar).";
    else if(botaoDe(foco)==BT_AIO)
      ajuda="Inspecionar título";
    else if(botaoDe(foco)==BT_AIO_GERENCIAR)
      ajuda="Abrir painel";
    else if(botaoDe(foco)==BT_CACHE)
      ajuda=soCache
        ? "Mostrando só fontes que o debrid já tem: tocam na hora. OK tira o filtro."
        : "Filtra para fontes que o debrid já tem (tocam na hora, sem baixar antes). OK liga o filtro.";
    else if(botaoDe(foco)==BT_DUB)
      ajuda=ajudaFiltroAudio();
    else if(botaoDe(foco)==BT_SO_MP4)
      ajuda=soMp4
        ? "Mostrando só containers MP4 (útil para achar Dolby Vision em MP4). OK tira o filtro."
        : "Filtra a lista para fontes em MP4. OK liga o filtro.";
  }
  // A ajuda e o contexto dividem o lugar: um sai antes de o outro entrar, e a
  // ajuda de um botao cruza com a do vizinho.
  static CbTxt ajudaTxt;
  static const char *ajudaUlt;
  if (!polida && folhaFone()) ajuda = NULL;
  if (ajuda) ajudaUlt = ajuda;
  float ajF = foco_vivo(&ajudaUlt, 0, ajuda != NULL);
  float ajA = anim * anim_clamp(ajF * 2.0f - 1.0f, 0.0f, 1.0f), ctA = anim * anim_clamp(1.0f - ajF * 2.0f, 0.0f, 1.0f);
  if (nv) ajudaNv = ajuda ? ajuda : folhaAviso ? contexto : NULL;
  else if (polida) {
    // VOD Guia (BUAiF): titulo em y 42, subtitulo em y 92, abas em 129 e controles em 191.
    // F10 sala: titulo em y 45, subtitulo em y 86, abas em 122 e controles em 184.
    float titY = (abasVod ? 42.0f : 45.0f) + dyF10;
    float subY = (abasVod ? 92.0f : 86.0f) + dyF10;
    char fimF11[48] = "";
    txt_desenhar_alpha(txt_linha_corta(TXT_PAPEL_TITLE, i18n("Fontes"), 243, 242, 239, 255, 420.0f), lx, titY, anim);
    if (f10 && juntosui_desenhar_relogio) juntosui_desenhar_relogio(x + w - REL_PAD, REL_YC - 20.0f + dyF10, anim);
    if (ajuda && !vodF11) {
      cbTextoVivo(&ajudaTxt, TXT_PAPEL_CAPTION, i18n(ajuda), NV_C_GLASS_FG_55, lx, subY, 696.0f, 0, anim);
    } else if (vodGuia || (vodF11 && !(n > 0 && addons_ocupado()) && plrilha_fim_atual(fimF11, sizeof fimF11))) {
      const char *complemento = vodGuia ? vodComplemento : fimF11;
      // pz49n / F11-13: contexto ($glass-fg-66) · ponto 4 px ($glass-fg-38) · complemento ($glass-fg-55).
      float cr, cg, cb, ca; streamsTok(NV_C_GLASS_FG_66, &cr, &cg, &cb, &ca);
      char linha[420];
      // F11-13: "Severance · T1:E4 · The You You Are"; o contexto do player traz so o episodio.
      if (vodF11 && !folhaAviso && nomeFolha[0] && contexto[0] && !strstr(contexto, nomeFolha))
        snprintf(linha, sizeof linha, "%s \xc2\xb7 %s", nomeFolha, contexto);
      else snprintf(linha, sizeof linha, "%s", contexto[0] ? contexto : vodF11 && nomeFolha[0] ? nomeFolha : i18n("Fontes"));
      TxtLinha lc = txt_linha_corta(TXT_PAPEL_CAPTION, linha,
                                    (int)(cr*255), (int)(cg*255), (int)(cb*255), 255, 696.0f);
      txt_desenhar_alpha(lc, lx, subY, ca * anim);
      if (complemento[0] && !folhaAviso && lc.w + 20.0f < 696.0f) {
        float px = lx + lc.w + 8.0f, cy = subY + lc.h * 0.5f;
        streamsCorTok((GfxRect){ px, cy - 2.0f, 4.0f, 4.0f }, 0.5f, NV_C_GLASS_FG_38, anim);
        streamsTok(NV_C_GLASS_FG_55, &cr, &cg, &cb, &ca);
        txt_desenhar_alpha(txt_linha_corta(TXT_PAPEL_CAPTION, complemento, (int)(cr*255), (int)(cg*255), (int)(cb*255), 255,
                                           696.0f - lc.w - 20.0f), px + 12.0f, subY, ca * anim);
      }
    } else {
      char sub[384] = "";
      if (contexto[0]) {
        snprintf(sub, sizeof sub, "%s", contexto);
      } else {
        const char *tit = nomeFolha[0] ? nomeFolha : tituloItemFolha;
        int t = 0, e = 0;
        if (tit[0] && extrairEpAlvo(&t, &e)) snprintf(sub, sizeof sub, "%s \xc2\xb7 T%d:E%d", tit, t, e);
        else if (tit[0]) snprintf(sub, sizeof sub, "%s", tit);
      }
      if (f10 && !folhaAviso) {
        size_t sl = strlen(sub);
        snprintf(sub + sl, sizeof sub - sl, "%s%s", sl ? " \xc2\xb7 " : "", i18n("antes de tocar"));
      }
      if (n > 0 && addons_ocupado() && !folhaAviso) {
        size_t sl = strlen(sub);
        snprintf(sub + sl, sizeof sub - sl, "%s%s", sl ? " \xc2\xb7 " : "", i18n("Buscando mais fontes…"));
      }
      if (sub[0]) {
        float sr, sg, sb, sa; streamsTok(NV_C_GLASS_FG_55, &sr, &sg, &sb, &sa);
        txt_desenhar_alpha(txt_linha_corta(TXT_PAPEL_CAPTION, sub, (int)(sr*255), (int)(sg*255), (int)(sb*255), 255, 696.0f), lx, subY, sa * anim);
      }
    }
  } else {
    if (ajA > .002f && ajudaUlt) cbTextoVivo(&ajudaTxt, TXT_HERO_META, i18n(ajudaUlt), 0xA0A09EFFu, tx, oy+70, rw-FOLHA_TXT, 0, ajA);
    if (ctA > .002f) { float cw = 0, ch = 0;
      if (folhaAviso) {
        // Folha classica: em caixa alta o kicker passaria da folha. Duas
        // linhas no mesmo lugar, parando antes da capsula do relogio.
        txt_bloco(TXT_PAPEL_CAPTION, contexto, 170,170,168, tx, oy+54, 560.0f, 20.0f, ctA, 2);
        cw = 560.0f; ch = 18.0f;
      } else if (contexto[0] || folhaFone()) {
        // Kicker do Glass UI: 15/700 em caixa alta espacada, cinza 45%.
        cw = plrui_kicker(contexto[0] ? contexto : i18n("Fontes"),tx,oy+74,243,242,239,ctA*.45f) + 22.0f; ch = 18.0f;
      }
      if (n > 0 && addons_ocupado() && rw-360-cw > 80) {
        if (cw > 0) gfx_cor((GfxRect){tx+cw-13.5f,oy+74+ch*.5f-2.5f,5,5},.5f,GFX_TOK_RGB(NV_C_HOME21_C_80807D),ctA);
        txt_desenhar_alpha(txt_linha_corta(TXT_HERO_META,"Buscando mais fontes…",ai,(int)(ag*255),(int)(ab*255),255,rw-360-cw),tx+cw,oy+72,ctA);
      } else if (grupo == 1 && fonteSegurarAceita(filtrado(foco)) && rw-360-cw > 80) {
        const char *dica = fonteAceitaAudio(filtrado(foco)) ? "Segure OK: opções da fonte" : "Segure OK: todos os arquivos";
        if (cw > 0) gfx_cor((GfxRect){tx+cw-13.5f,oy+74+ch*.5f-2.5f,5,5},.5f,GFX_TOK_RGB(NV_C_HOME21_C_80807D),ctA);
        txt_desenhar_alpha(txt_linha_corta(TXT_HERO_META,dica,130,130,128,255,rw-360-cw),tx+cw,oy+72,ctA);
      } }
    medirCabecalho();
    txt_desenhar_alpha(txt_linha_corta(TXT_ILHA_TITULO,"Fontes",243,242,239,255,titMaxCab),tx,oy+94,anim);
    { int nbt=nBotoes(); float bx=lx+rw;
      for(int i=0;i<nbt;i++) bx-=bwCab[i]+(i?gapCab:0.0f);
      if (folhaFone()) bx = tx;
      for(int i=0;i<nbt;i++){
        int b=botaoDe(i);
        int cab = folhaFone() && (b == BT_FECHAR || b == BT_RECARREGAR);
        float hx = tr - FOLHA_CHIP_H * (b == BT_FECHAR ? 1 : 2) - (b == BT_FECHAR ? 0 : gapCab);
        GfxRect r={cab ? hx : bx,oy+FOLHA_CAB_Y+(folhaFone()&&!cab?56.0f:0.0f),cab?FOLHA_CHIP_H:bwCab[i],FOLHA_CHIP_H};
        int habilitado = (b != BT_RECARREGAR_FONTE || recarregarFontePode()) &&
                       (b != BT_SEM_HDR || video_pode_forcar_sdr());
        if (ptr) ponteiro_alvo(r.x, r.y, r.w, r.h, habilitado ? ponteiroFolhaBotao : NULL, NULL, i, 0);
        chipFolha(r,rotCab[i],rotWCab[i],icoCab[i],foco_vivo(rotCab,b,grupo==-1&&foco==i),botaoLigado(b),
                  habilitado ? anim : anim * .35f);
        if (!cab) bx+=bwCab[i]+gapCab;
      } }
  }
  // SELETOR DE ADDON, segmentado: o selecionado em superficie clara, o foco
  // no acento. Quantas fontes cada addon tem, ao lado do nome.
  { int cnt[13]={0}; float iw[14], sx;
    float tabX = polida ? lx : (lx - 2.0f);
    float segY = abasVod ? 129.0f + dyF10 : f10 ? 122.0f + dyF10 : (FOLHA_ABAS_Y+oy), segH = polida ? 48.0f : FOLHA_ABAS_H;
    float abaH = polida ? 40.0f : FOLHA_ABA_H, maxW = polida ? 696.0f : (rw+4.0f);
    if (nv) { segY = 107.0f + dyF10; segH = 60.0f; abaH = 56.0f; maxW = 704.0f; }
    const float pin = (segH - abaH) * .5f;
    TxtLinha nome[14], forte[14], num[14];
    float fs[14];   // cada aba acende e apaga no lugar; nada corre entre elas
    const float fz = foco_vivo(&abaAlvo, 1000, grupo == 0), tintaFoco = (nv ? ftv_tinta(ajustes_player_foco == 2 ? 0 : 1) : vodF11 ? 250 : ajustes_tinta_foco()) / 255.0f;
#ifdef NV_TOUCH_UI
    GfxRecorteAnt abasClip; int abasClipOn = 0;
#endif
    folhaDados();
    memcpy(cnt, folhaContagens, sizeof cnt);
    for(int position=-1;position<nProvedores;position++){
      int i=tabAt(position), qidx=position+1;
      char q[16];
      fs[qidx]=foco_vivo(&abaAlvo,position+1,i==abaAlvo);
      const char *cont = contagemProvedorAba(i);
      if (cont) snprintf(q, sizeof q, "%s", cont);
      else snprintf(q, sizeof q, "%d", i < 0 ? ondever_n(alvoPedido) : cnt[i]);
      if (abasVod) {
        // ryEy3: label-s 18; o nome no peso do corpo ($glass-fg-66) e o da aba
        // escolhida no forte ($glass-fg); a contagem no peso da legenda, 66.
        // Linhas brancas: a tinta entra no desenho, e a largura vai de um peso ao outro.
        const char *nm = i<0?"Onde ver":i?provedores[i]:"Todos";
        if (nv) {
          nome[qidx]=txt_linha_corta(TXT_G22M,nm,255,255,255,255,260);
          forte[qidx]=txt_linha_corta(TXT_G23B,nm,255,255,255,255,260);
          num[qidx]=txt_linha(TXT_G20M,q,255,255,255,255);
        } else {
        nome[qidx]=txt_linha_corta(txt_papel_vod(NV_TXT_LABEL_S_SIZE, NV_TXT_BODY_WEIGHT),nm,255,255,255,255,260);
        forte[qidx]=txt_linha_corta(txt_papel_vod(NV_TXT_LABEL_S_SIZE, 700),nm,255,255,255,255,260);
        num[qidx]=txt_linha(txt_papel_vod(NV_TXT_LABEL_S_SIZE, NV_TXT_CAPTION_WEIGHT),q,255,255,255,255);
        }
        iw[qidx]=anim_mistura((float)nome[qidx].w,(float)forte[qidx].w,fs[qidx])+6.0f+num[qidx].w+36.0f+(i==serversTab?28:0);
        continue;
      }
      nome[qidx]=txt_linha_corta(polida?TXT_PAPEL_CAPTION:TXT_HERO_META,i<0?"Onde ver":i?provedores[i]:"Todos",255,255,255,255,260);
      num[qidx]=txt_linha(polida?TXT_PAPEL_CAPTION:TXT_PG_FIM,q,255,255,255,255);
      iw[qidx]=nome[qidx].w+(polida?8.0f:10.0f)+num[qidx].w+(polida?34.0f:44.0f)+(i==serversTab?28:0); }
    int ini=-1; float soma;
    for(;;){ soma=2*pin; for(int i=ini;i<=tabPosition(abaAlvo)&&i<nProvedores;i++) soma+=iw[i+1]+6.0f;
      if(soma<=maxW||ini>=tabPosition(abaAlvo)) break; ini++; }
    soma=2*pin; int fim=ini;
    while(fim<nProvedores && soma+iw[fim+1]+6.0f<=maxW){ soma+=iw[fim+1]+6.0f; fim++; }
    if(fim==ini) fim=ini+1;
#ifdef NV_TOUCH_UI
    if (layout_modo_mobile())
    { float total = 2 * pin, antes = 0;
      for (int i = -1; i < nProvedores; i++) { total += iw[i + 1] + 6; if (i < ini) antes += iw[i + 1] + 6; }
      if (!toquerol_livre(&toqueFontesAbas)) toqueFontesAbasOffset = antes;
      toquerol_vincular(&toqueFontesAbas, (GfxRect){lx - 2, segY, maxW, FOLHA_ABAS_H}, gfx_escala(),
                       0, total - 6 - maxW, 0, &toqueFontesAbasOffset);
      ini = -1; fim = nProvedores; soma = fminf(total, maxW + 6);
      abasClip = gfx_recorte_dentro(lx - 2, segY, maxW, FOLHA_ABAS_H); abasClipOn = 1;
    }
#endif
    sx = tabX;
    float barW = polida ? maxW : (soma - 6.0f);
    // VOD Guia: space_between nos 696 px (ryEy3), quando todas as abas cabem.
    float abaGap = 6.0f;
    if (abasVod && ini == -1 && fim >= nProvedores && fim - ini > 1) {
      float tot = 0; for (int i = ini; i < fim; i++) tot += iw[i + 1];
      abaGap = fmaxf(4.0f, (maxW - 2 * pin - tot) / (float)(fim - ini - 1));
    }
    if (polida) {
      streamsCorTok((GfxRect){ sx, segY, barW, segH }, 0.5f, NV_C_GLASS_SEG, anim);
    } else if (ajustes_vidro()) gfx_vidro_folha((GfxRect){sx,segY,barW,segH},.5f,anim);
    else gfx_cor((GfxRect){sx,segY,barW,segH},.5f,.113f,.118f,.137f,anim);
    sx+=pin;
#ifdef NV_TOUCH_UI
    if (layout_modo_mobile()) sx -= toqueFontesAbasOffset;
#endif
    if(filtro!=filtroVisto){
      if(filtroVisto!=-2){ trocaDesde=agora; trocaDir=tabPosition(filtro)>tabPosition(filtroVisto)?1:-1; }
      filtroVisto=filtro; }
    abaAcesa = fs[tabPosition(abaAlvo)+1];
    for(int position=ini;position<fim;position++){
      int i=tabAt(position), qidx=position+1;
      GfxRect r={sx,segY+pin,iw[qidx],abaH};
      const float f=fs[qidx], ff=f*fz;
      if (ptr) {
#ifdef NV_TOUCH_UI
        if (layout_modo_mobile()) {
        float l = fmaxf(r.x, lx - 2), d = fminf(r.x + r.w, lx - 2 + maxW);
        if (d > l) ponteiro_alvo(l, r.y, d - l, r.h, NULL, ponteiroFolhaFiltro, i, 0);
        } else
#endif
        ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, ponteiroFolhaFiltro, i, 0);
      }
      float padL = abasVod ? 18.0f : polida ? 17.0f : 22.0f;
      float iconW = i == serversTab ? 28 : 0;
      if (f > 0.0f) {
        float repouso = anim * f * (1.0f - fz * fz), aceso = anim * ff;
        if (polida) {
          streamsCorTok(r, .5f, NV_C_GLASS_SEG_ON, repouso);
          if (!abasVod) { float dr, dg, db, da; streamsTok(NV_C_GLASS_DIVIDER, &dr, &dg, &db, &da);
            gfx_anel(r, .5f, 1.0f, dr, dg, db, da * repouso); }
        } else if (ajustes_vidro()) gfx_cor(r,.5f,1,1,1,.12f*repouso); else gfx_cor(r,.5f,GFX_TOK_RGB(NV_C_SOLID_SEG_ON),repouso);
        if (nv) { GfxRect rf = r; if (ajustes_player_foco == 2) { float g = 3 * ff; rf = (GfxRect){ r.x - g, r.y - g, r.w + 2 * g, r.h + 2 * g }; gfx_cor(rf, .5f, 1, 1, 1, .25f * aceso); } else ftv_linha(rf, rf.h * .5f, ff, anim * f); }
        else if (vodF11) streamsCorTok(r, .5f, NV_C_GLASS_FG_38, aceso);   // no player o foco e neutro
        else focoFonte(r,.5f,aceso);
      }
      const float c = anim_mistura(anim_mistura(150, 250, f) / 255.0f, tintaFoco, ff);
      if (iconW) {
        gfx_icone((GfxRect){r.x+padL-2.0f,r.y+(abaH-20)*.5f,20,20},"aj_server",c,c,c,anim);
      }
      float xn = r.x+padL+iconW, xq = r.x+iw[qidx]-padL-num[qidx].w, yn = r.y+(abaH-nome[qidx].h)*.5f, yq = r.y+(abaH-num[qidx].h)*.5f;
      if (abasVod) {
        float nr, ng, nb, na, qa; streamsTok(NV_C_GLASS_FG, &nr, &ng, &nb, &na); streamsTok(NV_C_GLASS_FG_66, &nr, &ng, &nb, &qa);
        qa *= qa;   // a pose de repouso de sempre: o alfa da cor e o da camada
        nr = anim_mistura(nr, tintaFoco, ff); ng = anim_mistura(ng, tintaFoco, ff); nb = anim_mistura(nb, tintaFoco, ff);
        if (f < 1.0f) txt_desenhar_tom(nome[qidx],xn,yn,nr,ng,nb,anim*qa*(1.0f-f*f));
        if (f > 0.0f) txt_desenhar_tom(forte[qidx],xn,r.y+(abaH-forte[qidx].h)*.5f,nr,ng,nb,anim*f);
        txt_desenhar_tom(num[qidx],xq,yq,nr,ng,nb,anim*anim_mistura(qa,1.0f,ff));
      } else {
        float cq = anim_mistura(anim_mistura(100, 170, f) / 255.0f, tintaFoco, ff);
        txt_desenhar_tom(nome[qidx],xn,yn,c,c,c,anim);
        txt_desenhar_tom(num[qidx],xq,yq+1.0f,cq,cq,cq,anim);
      }
      sx+=iw[qidx]+abaGap; }
#ifdef NV_TOUCH_UI
    if (abasClipOn) gfx_recorte_voltar(abasClip);
#endif
  }
  // AVISO DOS FILTROS RAPIDOS, sob as abas: quantas fontes eles escondem. OK
  // (ou toque) tira todos. Reserva todas as linhas, inclusive a acao de recuperar.
  if (polida) {
    int nbt = nBotoes();
    float bx = lx, rx = lx + 696.0f - 40.0f;
    float barY = (abasVod ? 191.0f : 184.0f) + dyF10;
    float fb[BT_N], rotW[BT_N];
    // O botao em foco abre o rotulo; largura, cor e rotulo saem do mesmo f.
    for (int i = 0; i < nbt; i++) {
      int b = botaoDe(i);
      fb[i] = foco_vivo(rotCab, b, grupo == -1 && foco == i);
      rotW[i] = vodF11 && fb[i] > 0.0f ? fminf(200.0f, txt_linha(TXT_PAPEL_CAPTION_STRONG, rotuloBotaoCurto(b), 255, 255, 255, 255).w) : 0.0f;
    }
    if (vodF11) {
      rx = lx + 696.0f + 8.0f;
      for (int i = 0; i < nbt; i++) {
        int b = botaoDe(i);
        if (b == BT_RECARREGAR || b == BT_RECARREGAR_FONTE)
          rx -= 48.0f + (vodF11 ? (16.0f + rotW[i]) * fb[i] : 0.0f);
      }
    }
    for (int i = 0; i < nbt; i++) {
      int b = botaoDe(i);
      int dirBotao = (b == BT_RECARREGAR || b == BT_RECARREGAR_FONTE);
      const char *ic = b == BT_RECARREGAR ? "aj_refresh-cw" : (iconeBotao(b) ? iconeBotao(b) : iconeFiltro(b));
      GfxRect r = { dirBotao ? rx : bx, barY, 40.0f, 40.0f };
      if (nv) r = (GfxRect){ dirBotao ? lx + 656.0f - (recarregarFonteContexto && b == BT_RECARREGAR ? 56 : 0) : bx, 175.0f + dyF10, 48, 48 };
      int habilitado = (b != BT_RECARREGAR_FONTE || recarregarFontePode()) &&
                       (b != BT_SEM_HDR || video_pode_forcar_sdr());
      float af = habilitado ? anim : anim * 0.35f, f = fb[i];
      if (vodF11 && !nv) r.w += (16.0f + rotW[i]) * f;
      if (ptr) ponteiro_alvo(r.x, r.y, r.w, r.h, habilitado ? ponteiroFolhaBotao : NULL, NULL, i, 0);
      if (nv) { fonTvBotao(r, i, ic, grupo == -1 && foco == i, botaoLigado(b), af); if (!dirBotao) bx += 56.0f; continue; }
      if (vodF11 && f > 0.0f) {
        // O icone vai do meio do disco para a ponta enquanto o rotulo abre.
        float g = r.h * .42f, xi = r.x + anim_mistura((40.0f - g) * .5f, (46.0f - g) * .5f, f);
        GfxRecorteAnt corte = gfx_recorte_dentro(r.x - 24.0f, r.y - 24.0f, r.w + 24.0f, r.h + 48.0f);
        FOCO_PASSOS(p, f)
          chipFolhaEstado(r, p ? rotuloBotaoCurto(b) : NULL, rotW[i], ic, p, botaoLigado(b), af * focoPassoA(p, f), xi, f);
        gfx_recorte_voltar(corte);
      } else chipFolha(r, NULL, 0.0f, ic, f, botaoLigado(b), af);
      if (dirBotao) rx += vodF11 ? r.w + 8.0f : -48.0f;
      else bx += r.w + 8.0f;
    }
    if (nv) fonTvFiltroNome(bx + 8.0f, lx + rw - 130.0f, 199.0f + dyF10, anim);
  } else {
    const char *dica = canaisFolha?NULL:fraseDicaChips();
    if (dica) {
      float tw = (float)txt_linha(TXT_HERO_META, dica, 255, 255, 255, 255).w;
      GfxRect r = {lx-2.0f, FOLHA_ABAS_Y+oy+FOLHA_ABAS_H+6.0f, fminf(tw+48.0f, rw+4.0f), folhaDica-6.0f};
      if (ptr) ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroFolhaDica, ponteiroFolhaDicaClick, 0, 0);
      float fd = foco_vivo(&folhaDica, 0, grupo == 2);
      chipFolha(r, "", r.w-48.0f, NULL, fd, 1, anim);
      int c = ajustes_tinta_foco();
      if (incompatContar()) gfx_icone((GfxRect){r.x+12,r.y+10,18,18},"aj_eye-off",ai/255.f,ag,ab,anim);
      FOCO_PASSOS(p, fd)
        txt_bloco(TXT_HERO_META, dica, p?c:ai, p?c:(int)(ag*255), p?c:(int)(ab*255),
                  r.x+(incompatContar()?38.0f:24.0f), r.y+6.0f, r.w-48.0f, 28.0f, anim*focoPassoA(p, fd), 0);
    }
    if (folhaSala > 0.0f) {
      if (stream_folha_sala_desenhar) stream_folha_sala_desenhar(lx-2.0f, FOLHA_ABAS_Y+oy+FOLHA_ABAS_H+6.0f+folhaDica, rw+4.0f, anim);
      else if (f10_streams_sala_bloco_desenhar) f10_streams_sala_bloco_desenhar(lx-2.0f, FOLHA_ABAS_Y+oy+FOLHA_ABAS_H+6.0f+folhaDica, rw+4.0f, anim);
    }
  }
  // The list comes in from the side the new tab is on, fading up.
  const float animLista=anim, dxLista=trocaDir*28.0f*(1-trocaEase(agora));
  { float e=trocaEase(agora); anim*=fminf(e,1.0f-abaSai); lx+=dxLista; tx+=dxLista; tr+=dxLista; }
  automatica = automaticaDaFolha();
  melhor = melhorFolha = automaticoDaFolhaModo();
  montar(automatica);
  if (linhasVod) vodTituloConferir();
  selosAquecerVizinhos();
  nf=nOrdem;
  float clipY = FOLHA_TOPO - (rolagem > 1.0f ? 0.0f : 8.0f);
#ifdef NV_SHOT_HOOKS
  folhaRecorteY = clipY;
#endif
  GfxRecorteAnt listClip = gfx_recorte_dentro(x,clipY,w,folhaBase-clipY);
  for (int group = 0; group < nServerGroups; group++) {
    float offset = grupo == 1 && foco < nOrdem && linhaY[foco] < serverGroupY[group] ? expansaoFoco : 0;
    if (linhaAnt >= 0 && linhaAnt < nOrdem && linhaY[linhaAnt] < serverGroupY[group] &&
        !(grupo == 1 && linhaAnt == foco)) offset += expansaoAnt;
    float y = FOLHA_TOPO + serverGroupY[group] + offset - rolagem;
    if (f10 && !vodGuia && y + FOLHA_SEC_H + 100.0f > folhaBase + 4.0f) continue;
    if (nv) { if (y + FOLHA_SEC_H >= FOLHA_TOPO - 8 && y <= NV_TELA_H) fonTvGrupo((GfxRect){ lx, y, rw, FOLHA_SEC_H }, lista[serverGroupIndex[group]].provedor, NULL, serverGroupN[group], anim); }
    else if (y + FOLHA_SEC_H >= FOLHA_TOPO - 8 && y <= NV_TELA_H) {
      txt_desenhar_alpha(txt_linha_corta(TXT_PAINEL_ITEM,lista[serverGroupIndex[group]].provedor,242,242,240,255,tr-tx-120),tx,y+8,anim);
      char count[48]; snprintf(count,sizeof count,i18n(serverGroupN[group]==1?"%d fonte":"%d fontes"),serverGroupN[group]);
      TxtLinha c=txt_linha(TXT_PG_FIM,count,110,110,108,255); txt_desenhar_alpha(c,tr-c.w,y+12,anim);
    }
  }
  // CABECALHOS DE GRUPO: "4K  ULTRA HD ........ 3 fontes", com um fio embaixo.
  for(int g=0;g<FOLHA_GRUPOS;g++){
    float y; char q[48];
    if(!secN[g]) continue;
    y=FOLHA_TOPO+secTopo(g)-rolagem;
    if (f10 && !vodGuia && y + FOLHA_SEC_H + 100.0f > folhaBase + 4.0f) continue;
    if(y+FOLHA_SEC_H<FOLHA_TOPO-8||y>NV_TELA_H) continue;
    if (nv) { fonTvGrupo((GfxRect){ lx, y, rw, FOLHA_SEC_H }, GRUPO_NOME[g/2], g % 2 ? "SDR" : "HDR", secN[g], anim); continue; }
    if (linhasVod) { vodCabecalhoGrupo(g, lx, rw, y, anim * vodLinhaPresenca(primeiraVisivel(secTopo(g) + FOLHA_SEC_H + 1.0f))); continue; }
    { TxtLinha l=txt_linha(TXT_PAINEL_ITEM,GRUPO_NOME[g/2],242,242,240,255);
      txt_desenhar_alpha(l,tx,y+8,anim);
      // "4K  ULTRA HD  HDR": o nome da resolucao fica (dono gostou), e o
      // HDR vem no acento (e o que liga o modo da TV), o SDR no cinza.
      // Mesmo peso pequeno e espacado do "ULTRA HD" (dono, 02/10: "com o
      // mesmo peso menor e outra cor, que tava elegante"): o HDR num tom
      // champanhe — o acento puxado 60% para o cinza da legenda, para nao
      // gritar como selo — e o SDR num cinza um degrau mais claro.
      float hx=tx+l.w+16;
      if(GRUPO_SUB[g/2][0]) {
        hx+=caixaAlta(GRUPO_SUB[g/2],120,120,118,hx,y+15,anim)+10;
        hx+=caixaAlta("·",90,90,88,hx,y+15,anim)+10;
      }
      if(g%2==0) caixaAlta("HDR",(int)(120+(ai-120)*.45f),(int)(120+(ag*255-120)*.45f),(int)(118+(ab*255-118)*.45f)+18,hx,y+15,anim);
      else       caixaAlta("SDR",150,150,148,hx,y+15,anim); }
    snprintf(q,sizeof q,i18n(secN[g]==1?"%d fonte":"%d fontes"),secN[g]);
    { TxtLinha l=txt_linha(TXT_PG_FIM,q,110,110,108,255);
      txt_desenhar_alpha(l,tr-l.w,y+12,anim); }
    gfx_cor((GfxRect){lx,y+FOLHA_SEC_H-14,rw,1},0,1,1,1,.08f*anim);
  }
  const float rowAlpha = anim;
  int visibleRow = 0;
  for(int row=primeiraVisivel(rolagem-8);row<nf;row++) {
    float entry = !ilha || ajustes_animacoes_reduzidas() || gfx_efeitos_minimos() ? 1 :
        anim_saida(anim_atraso(folhaEntrada, visibleRow++, 22, 160));
    anim = rowAlpha * entry;
    float y=FOLHA_TOPO+linhaTopo(row)-rolagem+12*(1-entry), h=linhaAltura(row), cy, colW, txtW;
    if (y>NV_TELA_H) break;
    if (linhasVod) anim *= vodLinhaPresenca(row);
    int i=ordem[row], sel=grupo==1&&foco==row;
    if (nv && i != -1) {
      float f = sel ? abreFoco : row == linhaAnt ? abreAnt : 0.0f;
      if (y + h < FOLHA_TOPO - 8) continue;
      if (ptr) { float t = y < FOLHA_TOPO ? FOLHA_TOPO : y, b = fminf(y + h, folhaBase); if (b > t) ponteiro_alvo(lx, t, rw, b - t, ponteiroFolhaLinha, NULL, row, 0); }
      if (i <= -2) { OndeVer o; if (ondever_item(alvoPedido, -i - 2, &o)) fonTvOnde((GfxRect){ lx, y, rw, h }, &o, sel ? 1.0f : 0.0f, anim); continue; }
      if (ajustes_fonte_texto_addon()) { fonTvAddon(i, (GfxRect){ lx, y, rw, h }, f, grupo == 1 && ajustes_player_foco == 2 ? .62f + .38f * anim_clamp(f, 0, 1) : 1.0f, anim, agora); continue; }
      fonTvLinha(i, (GfxRect){ lx, y, rw, h }, f, f, grupo == 1 && ajustes_player_foco == 2 ? .62f + .38f * anim_clamp(f, 0, 1) : 1.0f, anim, agora);
      continue;
    }
    PLRUI_SOBRE_FOCO(sel);
    const Stream *s=i>=0?&lista[i]:NULL;
    if (s && s->conferencia == FA_CONFERINDO && stream_fonte_estado(i) == FA_CONFERINDO)
      anim *= ajustes_fonte_carga_brilho_alto() ? 1.15f : 0.88f;
    uint64_t tira, logos;
    if(y+h<FOLHA_TOPO-8 || y>NV_TELA_H) continue;
    if(f10 && !vodGuia && !sel && y + h > folhaBase + 4.0f) continue;
    GfxRect r={lx,y,rw,h};
    const float fLinha = foco_vivo(ordem, i, sel), aLinha = anim;
    FOCO_PASSOS(passo, fLinha) {
    // A linha VOD que nao cabe inteira some da borda: sem desenho nao ha o que clicar.
    const int sel = passo, ptr = aberta && rowAlpha > .5f && passo == passoFim &&
                                 (!linhasVod || vodLinhaPresenca(row) > .5f);
    anim = aLinha * focoPassoA(passo, fLinha);
    if (i <= -2) {
      OndeVer o;
      if (ptr) {
        float t = vodF11 ? fmaxf(r.y, FOLHA_TOPO) : r.y;
        float b = vodF11 ? fminf(r.y + r.h, folhaBase) : r.y + r.h;
        if (b > t) ponteiro_alvo(r.x,t,r.w,b-t,ponteiroFolhaLinha,NULL,row,0);
      }
      if (sel) {
        if (ajustes_player_foco) plrui_foco_lista(r, FOLHA_RAIO, anim);
        else if (f10) {
          streamsCorTok(r, 18.0f / h, NV_C_FOCUS_ROW_BG, anim);
          float trc, tgc, tbc, tac; streamsTok(NV_C_TEXT_PRIMARY, &trc, &tgc, &tbc, &tac);
          gfx_anel(r, 18.0f / h, 2.0f, trc, tgc, tbc, tac * anim);
        } else if (polida) {   // F11-16: Onde ver em foco e so a placa, sem anel
          streamsCorTok(r, 18.0f / h, NV_C_GLASS_FG_38, anim);
        } else if (!gfx_foco_placa(r,FOLHA_RAIO/h,1,anim)) {
          if (ajustes_vidro()) gfx_cor(r,FOLHA_RAIO/h,1,1,1,.12f*anim);
          else gfx_cor(r,FOLHA_RAIO/h,.17f,.176f,.204f,anim);
        }
      }
      if (ondever_item(alvoPedido,-i-2,&o)) desenharOnde(r,tx,tr,&o,sel,anim);
      continue;
    }
    if (i < 0) continue;
    if (ptr) {
      // So o que o recorte da lista deixa ver.
      float t = y < FOLHA_TOPO ? FOLHA_TOPO : y;
      float b = fminf(y + r.h, vodF11 ? folhaBase : NV_TELA_H);
      if (b > t) ponteiro_alvo(r.x, t, r.w, b - t, ponteiroFolhaLinha, NULL, row, 0);
    }
    if (linhasVod) { vodLinha(i, r, sel, anim, agora); continue; }
    if(sel){
      if (f10) {
        if (ajustes_player_foco) plrui_foco_lista(r, 18.0f, anim); else {
        streamsCorTok(r, 18.0f / h, NV_C_FOCUS_ROW_BG, anim);
        float trc, tgc, tbc, tac; streamsTok(NV_C_TEXT_PRIMARY, &trc, &tgc, &tbc, &tac);
        gfx_anel(r, 18.0f / h, 2.0f, trc, tgc, tbc, tac * anim);
        }
      } else if (ajustes_player_foco) plrui_foco_lista(r, FOLHA_RAIO, anim);
      else if (polida) {
        streamsCorTok(r, 18.0f / h, NV_C_GLASS_FG_38, anim);
        float trc, tgc, tbc, tac; streamsTok(NV_C_TEXT_PRIMARY, &trc, &tgc, &tbc, &tac);
        gfx_anel(r, 18.0f / h, 2.0f, trc, tgc, tbc, tac * anim);
      } else if (!gfx_foco_placa(r,FOLHA_RAIO/h,1,anim)) {
        if (ajustes_vidro()) gfx_cor(r,FOLHA_RAIO/h,1,1,1,.12f*anim);
        else gfx_cor(r,FOLHA_RAIO/h,.17f,.176f,.204f,anim);
      }
    }
    // COLUNA DA DIREITA: tamanho grande, addon embaixo. Medida primeiro: o
    // titulo e a fileira de logos param antes dela.
    const int hi = polida && sel;
    const int f10Hi = f10 && sel;
    { char gb[24]="";
      TxtLinha lg, lu, lp;
      int cg=hi?255:(sel?250:218);
      int cLu=hi?255:120;
      int cLp=hi?255:150;
      formatarGBFonte(s, gb, sizeof gb);
      lg = f10Hi ? txt_linha(TXT_CW_TITULO, gb, GFX_TOK_BYTES(NV_C_FOCUS_ROW_INK), 255)
                 : txt_linha(TXT_CW_TITULO, gb, hi?255:250, hi?255:250, hi?255:248, 255);
      lu = f10Hi ? txt_linha(TXT_PG_FIM, "GB", GFX_TOK_BYTES(NV_C_FOCUS_ROW_DETAIL), 255)
                 : txt_linha(TXT_PG_FIM, "GB", cLu, cLu, cLu==255?255:118, 255);
      int estado = stream_fonte_estado(i);
      { char pv[160];
        legendaProvedor(s,pv,sizeof pv);
        lp = f10Hi ? txt_linha_corta(TXT_PG_FIM, pv, GFX_TOK_BYTES(NV_C_FOCUS_ROW_DETAIL), 255, 318)
                   : txt_linha_corta(TXT_PG_FIM, pv, cLp, cLp, cLp==255?255:148, 255, 318); }

      colW=lp.w+22;
      if(gb[0] && lg.w+6+lu.w>colW) colW=lg.w+6+lu.w;
      cy=y+20+(temMarca(i,automatica)?FOLHA_MARCA_H:0);
      if (ajustes_fonte_texto_addon() && !ajustes_selos_embaixo()) cy+=FOLHA_ADDON_SELOS;
      if(gb[0]){
        txt_desenhar_alpha(lu,tr-lu.w,cy+(lg.h-lu.h)-3,anim);
        if (hi || f10Hi) txt_desenhar_alpha(lg,tr-lu.w-6-lg.w,cy,anim);
        else txt_desenhar_tom(lg,tr-lu.w-6-lg.w,cy,cg/250.0f,cg/250.0f,(cg-2)/248.0f,anim); }
      float providerX=tr-lp.w-22, providerY=gb[0]?cy+40:cy+6;
      if (hi || f10Hi) txt_desenhar_alpha(lp,providerX,providerY,anim);
      else txt_desenhar_tom(lp,providerX,providerY,sel?1:110.0f/150,sel?1:110.0f/150,sel?1:108.0f/148,anim);
      // Automatic decoder exclusions do not mean a personal server is offline.
      if (ehServidor(s)) estado = s->naoVideo || s->conferencia == FA_RUIM ? FA_RUIM :
                                 s->conferencia == FA_OK ? FA_OK : FA_NADA;
      vtui_estado_ponto(estado,tr-10,providerY+(lp.h-10)*.5f,anim);
      // Dica da tecla Info/Amarela: so na linha em foco, no canto do addon.
      if(sel) {
        if (f10Hi) gfx_icone((GfxRect){providerX-30,providerY+3,20,20},"aj_info",GFX_TOK_RGB(NV_C_FOCUS_ROW_DETAIL),anim);
        else gfx_icone((GfxRect){providerX-30,providerY+3,20,20},"aj_info",hi?1.0f:.62f,hi?1.0f:.62f,hi?1.0f:.62f,hi?anim:anim*.85f);
      } }
    txtW=tr-tx-colW-28;
    cy=y+20;
    if(temMarca(i,automatica)){
      float mx=tx;
      int tf=ajustes_tinta_foco();
      int mr = f10Hi ? (int)((NV_C_FOCUS_ROW_DETAIL >> 24) & 255u) : (hi ? 255 : ai);
      int mg = f10Hi ? (int)((NV_C_FOCUS_ROW_DETAIL >> 16) & 255u) : (hi ? 255 : (int)(ag * 255));
      int mb = f10Hi ? (int)((NV_C_FOCUS_ROW_DETAIL >> 8) & 255u) : (hi ? 255 : (int)(ab * 255));
      float dr = f10Hi ? GFX_TOK_R(NV_C_FOCUS_ROW_DETAIL) : (hi ? 1.0f : ar);
      float dg = f10Hi ? GFX_TOK_G(NV_C_FOCUS_ROW_DETAIL) : (hi ? 1.0f : ag);
      float db = f10Hi ? GFX_TOK_B(NV_C_FOCUS_ROW_DETAIL) : (hi ? 1.0f : ab);
      if(i==atual){
        float w=caixaAlta("Reproduzindo agora",mr,mg,mb,tx,cy,anim);
        desenharAudioBars(tx+w+12,cy+1,14,anim,agora);
        mx=tx+w+12+FOLHA_AUDIO_N*(FOLHA_AUDIO_BAR*.5f+FOLHA_AUDIO_GAP*.6f)+18;
      } else if(i==preferida){
        const char *rot = i == automatica ? "Sua escolha anterior · automática" : "Sua escolha anterior";
        gfx_cor((GfxRect){tx,cy+5,7,7},.5f,dr,dg,db,anim);
        mx=tx+16+caixaAlta(rot,mr,mg,mb,tx+16,cy,anim)+18;
      }
      if(i==melhor && nOrdem>1){
        (void)tf;
        gfx_cor((GfxRect){mx,cy+5,7,7},.5f,dr,dg,db,anim);
        mx+=16+caixaAlta(fitPesada(i) ? "Escolha automática" : (folhaFone() ?
#ifdef NV_IOS
                         "Melhor para este iPhone"
#else
                         "Escolha automática"
#endif
                         : "Melhor para esta TV"),
                         mr,mg,mb,mx+16,cy,anim)+18;
        if(ajustes_fonte_texto_addon()){
          char rs[16], fx[16], rq[40]; int hd;
          rotuloQualidade(s,rs,sizeof rs,fx,sizeof fx,&hd);
          if (fx[0]) snprintf(rq,sizeof rq,"%s · %s",rs,fx);
          else snprintf(rq,sizeof rq,"%s",rs);
          mx+=caixaAlta(rq,mr,mg,mb,mx,cy,anim)+18;
        }
      }
      if(!canalFolha && stream_vod_falhou_ha(i) >= 0) {
        char dica[80];
        snprintf(dica, sizeof dica, i18n("falhou há %d min"), (int)(stream_vod_falhou_ha(i) / 60));
        mx += caixaAlta(dica,f10Hi?mr:(hi?255:135),f10Hi?mg:(hi?255:130),f10Hi?mb:(hi?255:125),mx,cy,anim)+18;
      }
      if(s->foraCache && !cacheConfirmado(s)) mx += caixaAlta("Fora do cache",f10Hi?mr:(hi?255:185),f10Hi?mg:(hi?255:179),f10Hi?mb:(hi?255:171),mx,cy,anim)+18;
      if(audioext_marcada(s->url)){
        gfx_cor((GfxRect){mx,cy+5,7,7},.5f,f10Hi?dr:(hi?1.0f:.45f),f10Hi?dg:(hi?1.0f:.62f),f10Hi?db:(hi?1.0f:.95f),anim);
        mx+=16+caixaAlta("Audio source",f10Hi?mr:(hi?255:150),f10Hi?mg:(hi?255:180),f10Hi?mb:(hi?255:240),mx+16,cy,anim)+18;
      }
      if(fitPesada(i)){
        gfx_cor((GfxRect){mx,cy+5,7,7},.5f,f10Hi?dr:(hi?1.0f:.80f),f10Hi?dg:(hi?0.95f:.70f),f10Hi?db:(hi?0.82f:.52f),anim);
        caixaAlta("Acima da conexão",f10Hi?mr:(hi?255:204),f10Hi?mg:(hi?242:178),f10Hi?mb:(hi?200:132),mx+16,cy,anim);
      }
      cy+=FOLHA_MARCA_H;
    }
    if (ajustes_fonte_texto_addon()) {
      float used=h-(cy-y)-18-linhasFaixas(s)*FOLHA_FAIXA_H-FOLHA_ADDON_SELOS;
      int bottom=ajustes_selos_embaixo();
      float textY=cy+(bottom?0:FOLHA_ADDON_SELOS);
      float faixaY=textY+used;
      float badgeY=bottom ? faixaY+linhasFaixas(s)*FOLHA_FAIXA_H+6 : cy;
      GfxRecorteAnt textClip=gfx_recorte_dentro(tx,textY,tr-tx,used);
      blocoAddon(s,tx,textY,tr-tx,sel?215:180,anim);
      gfx_recorte_voltar(textClip);
      desenharFaixas(s,tx,faixaY,tr-tx,sel,anim);
      addonSelos(s,tx,badgeY,tr-tx,sel,anim);
      continue;
    }
    if (ehServidor(s)) {
      const char *mark = !strncmp(s->bingeGroup,"plex|",5) ? "deploy/app/art/marcas/plex.png" :
                         !strncmp(s->bingeGroup,"emby|",5) ? "deploy/app/art/marcas/emby.png" : "deploy/app/art/marcas/jellyfin.png";
      GLuint logo = tex_obter_larg(mark,30);
      if (logo) gfx_rect((GfxRect){tx-40,cy+4,28,28},logo,GFX_MARCA,0,0,0,0,1,1,1,(sel?.78f:.52f)*anim);
    }
    { char nome[96];
      int c=(s->naoVideo || (!canalFolha && stream_vod_falhou_ha(i) >= 0))?(sel?150:105):(sel?255:205);
      char ep[64]="";
      float cacheW=desenharCache(s,tx,cy,anim*(sel?1.0f:.8f));
      float nx=tx+cacheW, nw=txtW-cacheW;
      tira=0;
      tituloConteudo(s,nome,sizeof nome,ep,sizeof ep);
      { TxtLinha l = f10Hi ? txt_linha_corta(TXT_CALLOUT, nome, GFX_TOK_BYTES(NV_C_FOCUS_ROW_INK), 255, nw)
                           : txt_linha_corta(TXT_CALLOUT, nome, 255, 255, 253, 255, nw);
        const CatItem *ci = ajustes_fonte_texto_logo() && itemFolha >= 0 ? cat_item(itemFolha) : NULL;
        const char *lu = ci ? logotitulo_url(ci, FOLHA_LOGO_W) : NULL;
        GLuint lt = lu ? tex_obter_larg_qualquer(lu, FOLHA_LOGO_W) : 0;
        float la = lt ? tex_aspecto(lu) : 0.0f;
        if (lt && la > .01f && !f10Hi) {
          float lh = FOLHA_LOGO_H, lw = lh * la;
          if (lw > FOLHA_LOGO_W) { lw = FOLHA_LOGO_W; lh = lw / la; }
          gfx_tex_aspect_atual = 0.0f;
          gfx_rect((GfxRect){nx, floorf(cy + 40.0f - FOLHA_LOGO_VAO - lh), lw, lh}, lt,
                   tex_marca_escura(lu) ? GFX_MARCA : GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1,
                   anim * (sel ? 1.0f : .80f));
          l.w = (int)(lw + .5f);
        } else if (f10Hi) {
          txt_desenhar_alpha(l, nx, cy, anim);
        } else {
          txt_desenhar_tom(l,nx,cy,c/255.0f,c/255.0f,c==255?1.0f:(c-2)/253.0f,anim);
        }
        if(ep[0]){
          char epRot[72];
          int ce=hi?255:(sel?210:160);
          snprintf(epRot, sizeof epRot, "%s%s", polida ? "\xc2\xb7 " : "", ep);
          TxtLinha le = f10Hi ? txt_linha(TXT_CALLOUT, epRot, GFX_TOK_BYTES(NV_C_FOCUS_ROW_DETAIL), 255)
                              : txt_linha(polida ? TXT_CALLOUT : TXT_PG_FIM, epRot, 210, 210, 208, 255);
          if(l.w+10+le.w<=nw) {
            if (f10Hi) txt_desenhar_alpha(le, nx+l.w+10, cy, anim);
            else txt_desenhar_tom(le,nx+l.w+10,polida ? cy : (cy+l.h-le.h-3),ce/210.0f,ce/210.0f,ce/210.0f,anim);
          } } } }
    cy+=40;
    logos=logosDa(s,tira);
    { float t = f10Hi ? GFX_TOK_R(NV_C_FOCUS_ROW_DETAIL) : (hi ? 1.0f : (sel ? .78f : .52f)), lw=0, mpW=0;
      float tx0=tx, txtW0=txtW;
      { char rs[16], fx[16]; int hd;
        rotuloQualidade(s,rs,sizeof rs,fx,sizeof fx,&hd);
        int cr=hi?255:(sel?240:200);
        TxtLinha lr = f10Hi ? txt_linha(TXT_HERO_META, rs, GFX_TOK_BYTES(NV_C_FOCUS_ROW_INK), 255)
                            : txt_linha(TXT_HERO_META, rs, cr, cr, cr==255?255:cr-2, 255);
        float lx2=tx;
        txt_desenhar_alpha(lr,lx2,cy+(FOLHA_SELO_H-lr.h)*.5f,anim); lx2+=lr.w;
        if (fx[0]) {
          TxtLinha ls = f10Hi ? txt_linha(TXT_HERO_META, "·", GFX_TOK_BYTES(NV_C_FOCUS_ROW_DETAIL), 255)
                              : txt_linha(TXT_HERO_META, "·", hi?240:100, hi?240:100, hi?238:98, 255);
          TxtLinha lf = f10Hi ? txt_linha(TXT_HERO_META, fx, GFX_TOK_BYTES(NV_C_FOCUS_ROW_DETAIL), 255)
                              : (hd ? txt_linha(TXT_HERO_META,fx,
                                                hi?255:(int)(120+(ai-120)*.45f),
                                                hi?248:(int)(120+(ag*255-120)*.45f),
                                                hi?224:(int)(118+(ab*255-118)*.45f)+18,255)
                                    : txt_linha(TXT_HERO_META,fx,hi?255:(sel?170:140),hi?255:(sel?170:140),hi?255:(sel?168:138),255));
          lx2+=9;
          txt_desenhar_alpha(ls,lx2,cy+(FOLHA_SELO_H-ls.h)*.5f,anim); lx2+=ls.w+9;
          txt_desenhar_alpha(lf,lx2,cy+(FOLHA_SELO_H-lf.h)*.5f,anim); lx2+=lf.w;
        }
        lx2+=26;
        tx0=lx2; txtW0=txtW-(lx2-tx); if(txtW0<80) txtW0=80; }
      int ehMp4=!strcmp(containerDa(s),"MP4");
      TxtLinha mp;
      if(ehMp4){
        mp = f10Hi ? txt_linha(TXT_HERO_META, "MP4", GFX_TOK_BYTES(NV_C_FOCUS_ROW_DETAIL), 255)
                   : txt_linha(TXT_HERO_META, "MP4", hi?255:ai, hi?255:(int)(ag*255), hi?255:(int)(ab*255), 255);
        mpW=mp.w+18;
      }
      const char *id=idiomaSelosDa(s);
      TxtLinha li = {0};
      if(id){
        li = f10Hi ? txt_linha(TXT_HERO_META, id, GFX_TOK_BYTES(NV_C_FOCUS_ROW_DETAIL), 255)
                   : txt_linha(TXT_HERO_META, id, hi?255:(sel?230:190), hi?255:(sel?230:190), hi?255:(sel?230:190), 255);
      }
      if(selosPacoteVisiveis((Stream *)s)) {
        lw=desenharSelosPacote(s,tx0,cy,txtW0-mpW,FOLHA_SELO_H,
                               ajustes_selos_coloridos() && selospacote_ativo()<0?anim*(sel?1.0f:.85f):anim,t,1);
        if(selospacote_ativo()<0 && (logos&badges_bit("p-crave"))) {
          float cw = f10Hi ? badges_desenhar_tom(badges_bit("p-crave"),tx0+(lw>0?lw+16:0),cy,txtW0-mpW-lw-16,FOLHA_SELO_H,GFX_TOK_RGB(NV_C_FOCUS_ROW_DETAIL),anim)
                           : badges_desenhar_tom(badges_bit("p-crave"),tx0+(lw>0?lw+16:0),cy,txtW0-mpW-lw-16,FOLHA_SELO_H,t,t,t,anim);
          if(cw>0) lw+=(lw>0?16:0)+cw; }
      } else if(logos) lw = f10Hi
        ? badges_desenhar_tom(logos,tx0,cy,txtW0-mpW,FOLHA_SELO_H,GFX_TOK_RGB(NV_C_FOCUS_ROW_DETAIL),anim)
        : (ajustes_selos_coloridos()
           ? badges_desenhar_selos(logos,tx0,cy,txtW0-mpW,FOLHA_SELO_H,anim*(sel?1.0f:.85f))
           : badges_desenhar_tom(logos,tx0,cy,txtW0-mpW,FOLHA_SELO_H,t,t,t,anim));
      else if(!ehMp4){ char d[sizeof s->descricao];
        snprintf(d,sizeof d,"%s",s->descricao);
        for(char *p=d;*p;p++)if((unsigned char)*p<32)*p=' ';
        float descW=txtW0;
        if(id && li.w+18<txtW0) descW-=li.w+18;
        int c=hi?255:(sel?180:130);
        TxtLinha ld = f10Hi ? txt_linha_corta(TXT_PG_FIM,d,GFX_TOK_BYTES(NV_C_FOCUS_ROW_DETAIL),255,descW)
                            : txt_linha_corta(TXT_PG_FIM,d,c,c,c,255,descW);
        txt_desenhar_alpha(ld,tx0,cy+(FOLHA_SELO_H-26)*.5f,anim);
        lw=ld.w; }
      if(ehMp4){ txt_desenhar_alpha(mp,tx0+(lw>0?lw+18:0),cy+(FOLHA_SELO_H-mp.h)*.5f,anim); lw+=(lw>0?18:0)+mp.w; }
      if(id){
        if(lw+18+li.w<=txtW0){ txt_desenhar_alpha(li,tx0+(lw>0?lw+18:0),cy+(FOLHA_SELO_H-li.h)*.5f,anim); lw+=(lw>0?18:0)+li.w; } }
      if(s->naoVideo){
        TxtLinha ln = f10Hi ? txt_linha(TXT_HERO_META, "Não é vídeo", GFX_TOK_BYTES(NV_C_FOCUS_ROW_DETAIL), 255)
                            : (hi ? txt_linha(TXT_HERO_META,"Não é vídeo",255,245,235,255)
                                  : txt_linha(TXT_HERO_META,"Não é vídeo",sel?185:140,(sel?185:140)-6,(sel?185:140)-14,255));
        if(lw+18+ln.w<=txtW0) { txt_desenhar_alpha(ln,tx0+(lw>0?lw+18:0),cy+(FOLHA_SELO_H-ln.h)*.5f,anim); lw+=(lw>0?18:0)+ln.w; } }
      }
    cy+=FOLHA_SELO_H+12;
    cy+=desenharFaixas(s,tx,cy,tr-tx,sel,anim);
    { float a=(sel?abreFoco:row==linhaAnt?abreAnt:0);
      float aw=tr-tx;
      const char *arq=arquivoVisivel(s,aw);
      if(a>.02f && arq[0]){ char d[2048];
        snprintf(d,sizeof d,"%s",arq);
        for(char *p=d;*p;p++)if((unsigned char)*p<32)*p=' ';
        if (f10Hi) arquivoDesenharRGB(d, tx, cy, aw, GFX_TOK_BYTES(NV_C_FOCUS_ROW_DETAIL), anim*a);
        else arquivoDesenhar(d,tx,cy,aw,hi?255:125,anim*a); }
      if(a>.02f){ char f1[160], f2[128]; StreamfitClasse fc=fitTexto2(i,f1,sizeof f1,f2,sizeof f2);
        if(f1[0]){
        float fy=cy+arquivoAltura(arq,aw);
        int c=hi?255:(fc==SF_DESCONHECIDA?118:150);
        int cb=c==255?255:c-2;
        if (f10Hi) txt_desenhar_alpha(txt_linha_corta(TXT_PG_FIM,f1,GFX_TOK_BYTES(NV_C_FOCUS_ROW_DETAIL),255,tr-tx),tx,fy,anim*a);
        else txt_desenhar_alpha(txt_linha_corta(TXT_PG_FIM,f1,c,c,cb,255,tr-tx),tx,fy,anim*a);
        if(f2[0]){
          TxtLinha l2 = f10Hi ? txt_linha_corta(TXT_PG_FIM,f2,GFX_TOK_BYTES(NV_C_FOCUS_ROW_DETAIL),255,tr-tx)
                              : (fc==SF_PESADA ? txt_linha_corta(TXT_PG_FIM,f2,hi?255:204,hi?242:178,hi?200:132,255,tr-tx)
                                               : txt_linha_corta(TXT_PG_FIM,f2,c,c,cb,255,tr-tx));
          txt_desenhar_alpha(l2,tx,fy+FOLHA_FIT_H,anim*a); } } } }
    }
  }
  anim = rowAlpha;
  // Top of the list: hard clip at the list top (gfx_recorte above). No dark
  // fade band under the tabs (owner: header shadow).
  // A FONTE DOS DADOS, como rodape da lista (era uma linha solta entre o
  // cabecalho e as abas, na borda do cartao e nao na coluna do texto).
  if (nf && filtro == -1 && !vodF11)
    txt_desenhar_alpha(txt_linha_corta(TXT_PG_FIM,"Disponibilidade: TMDB / JustWatch. Abre o app, não o título.",110,110,108,255,tr-tx),
                       tx,FOLHA_TOPO+alturaTotal-rolagem+12.0f,anim);
  if(!nf && filtro == -1) {
    const int state=ondever_status(alvoPedido);
    const char *message=state==ONDE_BUSCANDO ? "Buscando onde assistir…" : state==ONDE_FALHOU ? "Não foi possível consultar a disponibilidade." : "Nenhum serviço informado para esta região.";
    if (nv) fonTvVazia(lx, FOLHA_TOPO, rw, message, state == ONDE_BUSCANDO, 0, anim);
    else txt_desenhar_alpha(txt_linha_corta(TXT_PG_FIM,message,160,164,172,255,rw),lx,FOLHA_TOPO+36,anim);
  }
  if (nf && filtro != -1 && dicaTorrentsAltura > 0) {
    char texto[1536];
    if (dicaTorrents(texto, sizeof texto))
      txt_bloco(TXT_PG_FIM,texto,110,110,108,tx,
        FOLHA_TOPO+alturaTotal-dicaTorrentsAltura-rolagem+12,tr-tx,28,anim,0);
  }
  if(!nFiltrados() && filtro != -1) {
    char frase[320];
    int voltar;
    const char *s = fraseFolhaVazia(frase, sizeof frase, &voltar);
    if (nv) fonTvVazia(lx, FOLHA_TOPO, rw, s, addons_estado() == ADD_BUSCANDO, addons_estado() != ADD_BUSCANDO && (fraseVazioChips() || folhaBloqueada), anim), fonTvMostrarTodas(lx, rw, ptr, anim);
    else if (vodF11) desenhaVazioF11(lx, agora, ptr, s, voltar, anim);
    else
    // Com servicos de streaming na lista, a frase vem DEPOIS deles.
    txt_bloco(TXT_PG_FIM,s,196,199,204,tx,FOLHA_TOPO+20,rw-52,28,anim,3);
  }
  anim=animLista; lx-=dxLista; tx-=dxLista; tr-=dxLista;
  gfx_recorte_voltar(listClip);
  if (polida) {
    float listH = areaLista();
    if (alturaTotal > listH + 1.0f && listH > 32.0f) {
      float thumbH = fmaxf(32.0f, listH * (listH / alturaTotal));
      float maxScroll = fmaxf(1.0f, alturaTotal - listH);
      float frac = fminf(1.0f, fmaxf(0.0f, rolagem / maxScroll));
      float thumbY = FOLHA_TOPO + (listH - thumbH) * frac;
      float bx = nv ? lx + 714.0f : lx + 692.0f;
      streamsCorTok((GfxRect){ bx, FOLHA_TOPO, 4.0f, listH }, 2.0f / listH, NV_C_GLASS_DIVIDER, anim);   // raio em fracao da altura
      streamsCorTok((GfxRect){ bx, thumbY, 4.0f, thumbH }, 2.0f / thumbH, NV_C_GLASS_FG_38, anim);
    }
    if (nv) {
      float yc = folhaBase + folhaSala + 31.0f, wh = fonTvPilula(lx, rw, yc, ptr, anim);
      if (folhaSala > 0.0f) {
        if (stream_folha_sala_desenhar) stream_folha_sala_desenhar(lx, folhaBase + 10.0f, 704.0f, anim);
        else if (f10_streams_sala_bloco_desenhar) f10_streams_sala_bloco_desenhar(lx, folhaBase + 10.0f, 704.0f, anim);
      }
      if (ajudaNv && txt_largura(TXT_G20M, i18n(ajudaNv)) > rw - 16 - wh) txt_bloco(TXT_G18M, ajudaNv, 224, 223, 220, lx + 8, yc - 23, rw - 16 - wh, 24, anim, 2);
      else if (ajudaNv || nFiltrados()) ftv_texto(TXT_G20M, i18n(ajudaNv ? ajudaNv : "Segure OK: opções da fonte"), lx + 8, yc, rw - 16 - wh, 0, 0, ajudaNv ? .92f : .62f, anim);
    } else {
    if (f10 && !vodGuia && folhaSala > 0.0f) {
      if (stream_folha_sala_desenhar) stream_folha_sala_desenhar(lx, folhaBase + 14.0f, 696.0f, anim);
      else if (f10_streams_sala_bloco_desenhar) f10_streams_sala_bloco_desenhar(lx, folhaBase + 14.0f, 696.0f, anim);
    }
    float footerY = vodF11 ? FONTES_F11_Y + alturaFontesF11() - FONTES_F11_PE : 31.0f + dyF10 + 1001.0f + folhaF10H() - 78.0f;
    if (vodF11 && filtro == -1) {
      if (nf) txt_desenhar_alpha(txt_linha_corta(TXT_PAPEL_CAPTION, "Disponibilidade: TMDB / JustWatch. Abre o app, não o título.",
                                 GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 696), lx, footerY - 36, GFX_TOK_A(NV_C_GLASS_FG_66) * anim);
    } else if (vodF11 && temServidor() && vazioF11() == FV_NAO) {
      streamsCorTok((GfxRect){ lx, footerY - 38.0f, 696.0f, 1.0f }, 0.0f, NV_C_GLASS_DIVIDER, anim);
      txt_desenhar_alpha(txt_linha_corta(TXT_PAPEL_CAPTION, i18n("A cópia do seu servidor aparece primeiro quando disponível."),
                         150, 153, 162, 255, 696.0f), lx, footerY - 28.0f, anim);
    }
    if (!vodF11 || vazioF11() == FV_NAO) {
      streamsCorTok((GfxRect){ lx, footerY, 696.0f, 1.0f }, 0.0f, NV_C_GLASS_DIVIDER, anim);
      float fr, fg, fb, fa; streamsTok(vodF11 ? NV_C_GLASS_FG_66 : NV_C_GLASS_FG_55, &fr, &fg, &fb, &fa);
      TxtLinha ls = txt_linha_corta(TXT_PAPEL_CAPTION, i18n("Segure OK: todos os arquivos"),
                                    (int)(fr * 255), (int)(fg * 255), (int)(fb * 255), 255, 420.0f);
      if (!vodF11 || (grupo == 1 && filtro != -1)) txt_desenhar_alpha(ls, lx, footerY + (vodF11 ? 18.0f : 20.0f), fa * anim);
      int hid = incompatContar();
      if (hid > 0) {
        char hbuf[64];
        snprintf(hbuf, sizeof hbuf, i18n(hid == 1 ? "%d oculta para esta TV" : "%d ocultas para esta TV"), hid);
        float hr, hg, hb, ha; streamsTok(NV_C_GLASS_FG_66, &hr, &hg, &hb, &ha);
        TxtLinha hl = txt_linha(TXT_PAPEL_CAPTION, hbuf, (int)(hr * 255), (int)(hg * 255), (int)(hb * 255), 255);
        float pw = 12.0f + 16.0f + 8.0f + hl.w + 14.0f;
        GfxRect pr = { lx + 696.0f - pw, footerY + 14.0f, pw, 30.0f };
        streamsCorTok(pr, 0.5f, NV_C_GLASS_CHIP, anim);
        float dr, dg, db, da; streamsTok(NV_C_GLASS_DIVIDER, &dr, &dg, &db, &da);
        gfx_anel(pr, 0.5f, 1.0f, dr, dg, db, da * anim);
        gfx_icone((GfxRect){ pr.x + 12.0f, pr.y + 7.0f, 16.0f, 16.0f }, "aj_eye-off", hr, hg, hb, ha * anim);
        txt_desenhar_alpha(hl, pr.x + 36.0f, pr.y + (pr.h - hl.h) * 0.5f, ha * anim);
      }
    } }
  }
  if (!polida && temServidor()) {
    gfx_cor((GfxRect){tx,folhaBase+8,tr-tx,1},0,1,1,1,.08f*anim);
    txt_desenhar_alpha(txt_linha_corta(TXT_PG_FIM,i18n("A cópia do seu servidor aparece primeiro quando disponível."),
                       150,153,162,255,tr-tx),tx,folhaBase+20,anim);
  }
  if (nv) return;   // as folhas que saem dela tem corpo proprio (streams_sub_tv.inc)
  if (!vodF11 && detAnim > .01f) {
    desenhaDetalhe(x,w,ptr,1.0f);
    if (ilha) gfx_recorte(ilhaR.x,ilhaR.y,ilhaR.w,ilhaR.h);
  }
  if (!vodF11 && ptAnim > .01f) {
    desenhaPartes(x,w,ptr && ptAberto,agora,1.0f);
    if (ilha) gfx_recorte(ilhaR.x,ilhaR.y,ilhaR.w,ilhaR.h);
  }
  if (fmAnim > .01f) desenhaFonteMenu(x,w,lx+rw,ptr && fmAberto);
}

// A MEDIDA DE REDE DA FONTE QUE ESTA ABRINDO (o player expande o cartao de
// "Abrindo fonte"): a mesma evidencia da folha, agora, sem congelar nada. So
// devolve 1 quando ha medida real do host desta fonte (SF_BITRATE_ESTIMADO);
// qualquer outro caso (sem rede conhecida, sem tamanho, sem duracao, sem
// medida) e 0 e as linhas ficam vazias — nada de numero inventado.
int stream_fit_abrindo(const Stream *s, char *l1, size_t n1, char *l2, size_t n2) {
  StreamfitResultado r;
  if (n1) l1[0] = 0;
  if (n2) l2[0] = 0;
  if (!s) return 0;
  r = fitAutoResultado(s);
  if (r.razao != SF_BITRATE_ESTIMADO) return 0;
  fitLinhasDe(&r, l1, n1, l2, n2);
  return 1;
}

// --- 2.1 "Titulo e Fontes": leituras para a faixa Vai tocar e o cartao da folha ---
const char *stream_idioma(const Stream *s) { return s ? idiomaDa(s) : NULL; }
int stream_texto_tem(const Stream *s, const char *palavra) {
  return s && palavra && temNoTexto(s, palavra);
}

// COPIAS DO MESMO ARQUIVO (#457/#458). Ver a regra em vaitocar.h: infoHash, ou
// nome de arquivo normalizado + tamanho conhecido igual. bingeGroup nao entra.
#define COPIA_CHAVE 160
static void copiaChave(const Stream *s, char *d, size_t tam) {
  const char *a = arquivoDa(s);   // buffer estatico: consumido na hora
  size_t k = 0;
  for (; *a && k + 1 < tam; a++)
    if (isalnum((unsigned char)*a)) d[k++] = (char)tolower((unsigned char)*a);
  d[k] = 0;
}
static int copiaIgual(const Stream *x, const char *kx, const Stream *y, const char *ky) {
  if (x->infoHash[0] && !strcmp(x->infoHash, y->infoHash)) return x->fileIdx == y->fileIdx;
  if (strlen(kx) < 16 || strcmp(kx, ky)) return 0;
  if (x->tamanhoBytes && y->tamanhoBytes) return x->tamanhoBytes == y->tamanhoBytes;
  { unsigned long long a = tamanhoMBFonte(x), b = tamanhoMBFonte(y); if (a && b) return a == b; }
  return 0;
}
int vt_copias_mesmas(int a, int b) {
  char ka[COPIA_CHAVE], kb[COPIA_CHAVE];
  if (a < 0 || b < 0 || a >= n || b >= n) return 0;
  if (a == b) return 1;
  copiaChave(&lista[a], ka, sizeof ka);
  copiaChave(&lista[b], kb, sizeof kb);
  return copiaIgual(&lista[a], ka, &lista[b], kb);
}
// Feito uma vez por lista (geracao + tamanho), nunca por quadro: n^2 nomes.
// copiaRep[i] = primeira copia de i na ORDEM DA FOLHA (ORD); copiaQtd[i] = quantas
// fontes de OUTRO add-on dobram em i (so conta na primeira).
static int *copiaRep, *copiaQtd, copiaCap, copiaN = -1;
static unsigned copiaGer;
static unsigned copiaHashStr(const char *s) {
  unsigned h = 5381;
  while (*s) h = h * 33 + (unsigned char)*s++;
  return h;
}
static void copiasCalcular(void) {
  char (*ch)[COPIA_CHAVE];
  if (copiaGer == listaGeracao && copiaN == n && copiaRep) return;
  if (n > copiaCap) {
    int *r = realloc(copiaRep, sizeof *r * (size_t)n), *q = realloc(copiaQtd, sizeof *q * (size_t)n);
    if (r) copiaRep = r;
    if (q) copiaQtd = q;
    if (!r || !q) { copiaN = -1; return; }
    copiaCap = n;
  }
  ch = malloc(sizeof *ch * (size_t)(n ? n : 1));
  if (!ch) { copiaN = -1; return; }
  for (int i = 0; i < n; i++) { copiaRep[i] = i; copiaQtd[i] = 0; copiaChave(&lista[i], ch[i], COPIA_CHAVE); }
  // #705: a busca par a par era O(n^2) por mudanca de n — e n cresce a cada
  // lote que chega, entao encher a folha era cubico. A igualdade so e possivel
  // com infoHash igual OU chave de arquivo (>= 16 chars) igual: baldes por
  // essas duas chaves reduzem os candidatos de cada representante ao proprio
  // grupo. A VERIFICACAO segue sendo copiaIgual, na mesma ordem ORD dos
  // representantes, com a mesma regra de provedor — resultado identico ao
  // par a par, inclusive nos casos de borda (tamanhoBytes x MB, fileIdx).
  int capB = 16;
  while (capB < n * 2) capB *= 2;
  int *baldesH = malloc(sizeof(int) * (size_t)capB * 2);   // [hash->head] encadeado por linha
  int *proxH = malloc(sizeof(int) * (size_t)n * 2);
  if (baldesH && proxH) {
    int *cabH = baldesH, *cabC = baldesH + capB;
    int *pxH = proxH, *pxC = proxH + n;
    for (int b = 0; b < capB; b++) cabH[b] = cabC[b] = -1;
    for (int k = 0; k < n; k++) {
      int i = ORD(k);
      unsigned h1 = lista[i].infoHash[0] ? copiaHashStr(lista[i].infoHash) : 0;
      unsigned h2 = copiaHashStr(ch[i]);
      unsigned b1 = h1 & (capB - 1), b2 = h2 & (capB - 1);
      pxH[i] = lista[i].infoHash[0] ? cabH[b1] : -2;
      if (lista[i].infoHash[0]) cabH[b1] = i;
      pxC[i] = cabC[b2]; cabC[b2] = i;
    }
    for (int k = 0; k < n; k++) {
      int i = ORD(k);
      if (copiaRep[i] != i) continue;
      for (int trilha = 0; trilha < 2; trilha++) {
        int j = trilha ? cabC[copiaHashStr(ch[i]) & (capB - 1)]
                       : lista[i].infoHash[0] ? cabH[copiaHashStr(lista[i].infoHash) & (capB - 1)] : -1;
        int passo = 0;
        for (; j >= 0 && passo++ < n; ) {
          int prox = trilha ? pxC[j] : pxH[j];
          if (j != i && copiaRep[j] == j && strcmp(lista[i].provedor, lista[j].provedor) &&
              copiaIgual(&lista[i], ch[i], &lista[j], ch[j])) { copiaRep[j] = i; copiaQtd[i]++; }
          j = prox;
        }
      }
    }
  } else {
    for (int k = 0; k < n; k++) {
      int i = ORD(k);
      if (copiaRep[i] != i) continue;
      for (int k2 = k + 1; k2 < n; k2++) {
        int j = ORD(k2);
        if (copiaRep[j] != j || !strcmp(lista[i].provedor, lista[j].provedor)) continue;
        if (copiaIgual(&lista[i], ch[i], &lista[j], ch[j])) { copiaRep[j] = i; copiaQtd[i]++; }
      }
    }
  }
  free(baldesH); free(proxH);
  free(ch);
  copiaGer = listaGeracao; copiaN = n;
}
int vt_copia_rep(int i) {
  if (i < 0 || i >= n) return i;
  copiasCalcular();
  return copiaN == n ? copiaRep[i] : i;
}
int vt_copias_n(int i) {
  if (i < 0 || i >= n) return 0;
  copiasCalcular();
  return copiaN == n && copiaRep[i] == i ? copiaQtd[i] : 0;
}

// O CARTAO DA ESCOLHA AUTOMATICA. Cada linha diz um fato que a lista ja prova;
// nenhuma e inventada (ver as ambar no cabecalho de vaitocar.h).
static void linhaEsc(VtEscolha *e, int fora, const char *fmt, ...) {
  va_list ap;
  if (e->nLinha >= VT_CRITERIA_MAX) return;
  va_start(ap, fmt);
  vsnprintf(e->linha[e->nLinha], sizeof e->linha[0], fmt, ap);
  va_end(ap);
  e->fora[e->nLinha++] = fora;
}
int vt_escolha(VtEscolha *e) {
  VaiTocar vt;
  const Stream *s;
  int i, max, dec = 0, sem = 0, aviso = 0, dobradas = 0;
  memset(e, 0, sizeof *e);
  i = automaticaDaFolha();
  if (i < 0 || i >= n) return 0;
  s = &lista[i];
  memset(&vt, 0, sizeof vt);
  vt_descrever(s, &vt);
  e->tem = 1; e->indice = i;
  vt_nome_amigavel(&vt, e->nome, sizeof e->nome);
  snprintf(e->nomeCru, sizeof e->nomeCru, "%s", s->arquivo[0] ? s->arquivo : s->rotulo);
  snprintf(e->prov, sizeof e->prov, "%s", s->provedor);
  snprintf(e->tamanho, sizeof e->tamanho, "%s", vt.tamanho);
  if (vt.res[0] && cabeNaAltura(s) && !excedeDecoder(s))
    linhaEsc(e, 0, i18n("%s, dentro do que esta TV toca"), vt.res);
  if (vt.hdr[0]) linhaEsc(e, 0, i18n("%s: mais cor e brilho, a TV liga o modo HDR"), vt.hdr);
  else if (ajustes_fonte_hdr() == 2) linhaEsc(e, 0, "%s", i18n("Sem HDR, como pedido em Ajustes"));
  if (soP2P(s)) linhaEsc(e, 0, "%s", i18n("Torrent direto: abre quando houver pares"));
  else if (!s->foraCache) linhaEsc(e, 0, "%s", i18n("Em cache no debrid: abre rápido"));
  if (vt.idiomas[0]) linhaEsc(e, 0, i18n("Áudio e legenda: %s"), vt.idiomas);
  max = ajustes_tamanho_max_gb();
  if (vt.tamanho[0] && max > 0 && !foraDaFaixaTamanho(s))
    linhaEsc(e, 0, i18n("%s, abaixo do limite de %d GB"), vt.tamanho, max);
  for (int k = 0; k < n; k++) {
    if (excedeDecoder(&lista[k])) dec++;
    if (lista[k].foraCache) sem++;
    if (ehInformativa(&lista[k])) aviso++;
    if (vt_copia_rep(k) != k) dobradas++;
  }
  if (dec) linhaEsc(e, 1, i18n("Fora do automático, a TV não toca: %d"), dec);
  if (sem) linhaEsc(e, 1, i18n("Fora do automático, sem cache: %d"), sem);
  if (aviso) linhaEsc(e, 1, i18n("Fora do automático, avisos do add-on: %d"), aviso);
  if (dobradas) linhaEsc(e, 1, i18n("Cópias do mesmo arquivo agrupadas: %d"), dobradas);
  return 1;
}

static int ehDv(const Stream *s) {
  uint64_t b = s->badges;
  return s->dolbyVision > 0 ||
         (b & (badges_bit("v-dv") | badges_bit("a-atmos-dv") |
               badges_bit("a-truehd-dv") | badges_bit("a-dd-dv"))) != 0;
}

static PlayContinuidade continuidadeDe(const Stream *s, const char *idioma) {
  PlayContinuidade c = {0};
  if (idioma && idioma[0]) snprintf(c.idioma, sizeof c.idioma, "%s", idioma);
  if (!s || s->filtro.naoVod) return c;
  c.altura = s->altura > 0 ? s->altura : 0;
  c.corte = corteDe(s);
  c.faixa = ehDv(s) || filtroTem(s, FONTEFILTRO_VISUAL, "DV") ? PLAY_FAIXA_DV :
              ehHdr(s) || filtroTem(s, FONTEFILTRO_VISUAL, "HDR") ? PLAY_FAIXA_HDR :
              filtroTem(s, FONTEFILTRO_VISUAL, "SDR") ? PLAY_FAIXA_SDR : PLAY_FAIXA_INCERTA;
  // Só faixas de áudio declaradas. Selos, texto livre e legendas nunca
  // confirmam o idioma para reduzir o prazo de abertura.
  if (c.idioma[0]) c.audio = nivelAudioLista(s->audioIdiomas, sizeof s->audioIdiomas, c.idioma, 1);
  return c;
}
static int episodioTrocado(const Stream *a, const Stream *b) {
  EpisodioFonte ep = episodioDoArquivo(b);
  return indicesDoPacoteDistintos(a, b) || episodiosDistintos(episodioLista, ep) ||
         (ep.t >= 0 && episodiosDistintos(episodioDoArquivo(a), ep));
}
// Sob verTrava. Mudar apenas o serviço que entrega o MESMO arquivo não
// muda a edição. O hash de uma temporada inteira sem fileIdx não basta.
static int avaliarTrocaComFaixa(int origem, int destino, int *faltaFaixa) {
  if (faltaFaixa) *faltaFaixa = 0;
  if (origem < 0 || origem >= n || destino == origem) return PLAY_TROCA_COMPATIVEL;
  const Stream *a = &lista[origem], *b = &lista[destino];
  if (a->filtro.naoVod) return PLAY_TROCA_COMPATIVEL;
  if (b->filtro.naoVod) return PLAY_TROCA_PERDA;
  if (episodioTrocado(a, b)) return PLAY_TROCA_PERDA;
  PlayContinuidade ref = origem == atual ? continuidade : continuidadeDe(a, continuidade.idioma);
  PlayContinuidade nova = continuidadeDe(b, ref.idioma);
  if (a->infoHash[0] && a->fileIdx >= 0 && a->fileIdx == b->fileIdx &&
      !strcasecmp(a->infoHash, b->infoHash)) return playcontinuidade_audio(ref, nova);
  if (faltaFaixa) *faltaFaixa = ref.faixa >= PLAY_FAIXA_HDR && nova.faixa == PLAY_FAIXA_INCERTA;
  return playcontinuidade_comparar(ref, nova);
}
static int avaliarTroca(int origem, int destino) {
  return avaliarTrocaComFaixa(origem, destino, NULL);
}

// Sob verTrava. Quanto se perde ao recuperar de um erro real. -1 quando o
// destino é outro episódio ou outro arquivo do pacote: esse nunca toca
// sozinho. "Sem perda" só é exigência da troca preventiva, com a origem
// ainda viva; aqui ela decide apenas a ordem. A falta de selo não comprova
// SDR, por isso trocar HDR ou DV conhecido por faixa incerta conta como menor.
// A qualidade e o tamanho máximos dos Ajustes valem mais que manter a imagem:
// uma fonte que passa deles não é "sem perda" para outra que os respeita.
static int passaDoTeto(const Stream *a, const Stream *b) {
  return acimaDoTetoAuto(b) && !acimaDoTetoAuto(a);
}
static int perdaNaRecuperacao(int origem, int destino) {
  if (origem < 0 || origem >= n || destino == origem) return FONTEFALHA_SEM_PERDA;
  const Stream *a = &lista[origem], *b = &lista[destino];
  if (a->filtro.naoVod) return FONTEFALHA_SEM_PERDA;
  if (b->filtro.naoVod || episodioTrocado(a, b)) return -1;
  int faltaFaixa;
  if (avaliarTrocaComFaixa(origem, destino, &faltaFaixa) != PLAY_TROCA_PERDA)
    return faltaFaixa || passaDoTeto(a, b) ? FONTEFALHA_MENOR : FONTEFALHA_SEM_PERDA;
  PlayContinuidade ref = origem == atual ? continuidade : continuidadeDe(a, continuidade.idioma);
  PlayContinuidade nova = continuidadeDe(b, ref.idioma);
  return playcontinuidade_mesma_versao(ref, nova) ? FONTEFALHA_MENOR : FONTEFALHA_OUTRA_VERSAO;
}

// Outro corte pode entrar sozinho? Na sala, "Perguntar" segue como sempre foi: a
// pergunta de uma pessoa nao segura as outras.
static int outroCorteLivre(void) {
  int v = ajustes_outro_corte ? ajustes_outro_corte() : OUTRO_CORTE_AUTOMATICO;
  return v == OUTRO_CORTE_AUTOMATICO || (v == OUTRO_CORTE_PERGUNTAR && juntos_no_player && juntos_no_player());
}
// Sob verTrava. Vale o corte guardado na continuidade. O mesmo arquivo em outro
// servico e o mesmo corte, e outro idioma nao entra na conta.
static int corteVetado(int origem, int destino) {
  if (origem < 0 || origem >= n || destino == origem) return 0;
  const Stream *a = &lista[origem], *b = &lista[destino];
  if (a->filtro.naoVod || b->filtro.naoVod) return 0;
  if (a->infoHash[0] && a->fileIdx >= 0 && a->fileIdx == b->fileIdx && !strcasecmp(a->infoHash, b->infoHash)) return 0;
  const char *ref = origem == atual ? continuidade.corte : corteDe(a), *novo = corteDe(b);
  return ref && novo && strcmp(ref, novo);
}
static int corteBarrado(int origem, int destino, int corte) {
  return corte != CORTE_SOLTO && corteVetado(origem, destino) && (corte == CORTE_MESMO || !outroCorteLivre());
}

// Montagem declarada dos dois lados. IMAX e Remastered são selos, e um corte
// declarado só de um lado não equivale ao Theatrical implícito de corteDe.
static int mesmaMontagem(const Stream *a, const Stream *b) {
  int ea = edicaoDe(a), eb = edicaoDe(b);
  int ca = ea >= 0 && EDICOES[ea].corte, cb = eb >= 0 && EDICOES[eb].corte;
  return ca == cb && (!ca || !strcmp(EDICOES[ea].nome, EDICOES[eb].nome));
}

// Sob verTrava, com o filme andando: a outra não perde nada da que TOCA. A
// continuidade guarda a original, e o automático pode já ter descido dela.
static int mantemAtual(int destino) {
  if (atual < 0 || atual >= n || destino < 0 || destino >= n) return 0;
  const Stream *a = &lista[atual], *b = &lista[destino];
  if (a->filtro.naoVod) return 1;
  if (b->filtro.naoVod || episodioTrocado(a, b) || passaDoTeto(a, b)) return 0;
  PlayContinuidade ref = continuidadeDe(a, continuidade.idioma), nova = continuidadeDe(b, ref.idioma);
  if (!audioHerdado) ref.audio = continuidade.audio;
  if (a->infoHash[0] && a->fileIdx >= 0 && a->fileIdx == b->fileIdx && !strcasecmp(a->infoHash, b->infoHash))
    return playcontinuidade_audio(ref, nova) != PLAY_TROCA_PERDA;
  if (ref.faixa >= PLAY_FAIXA_HDR && nova.faixa == PLAY_FAIXA_INCERTA) return 0;
  if ((ref.altura > 0 && !nova.altura) || !mesmaMontagem(a, b)) return 0;
  return playcontinuidade_comparar(ref, nova) != PLAY_TROCA_PERDA;
}

// Sob verTrava. Só o que a fonte declara: sem a taxa não dá para dizer que cabe,
// e DD ou DTS sem canais pode ser estéreo.
static int surroundDeclarado(const Stream *s) {
  return (s->badges & (badges_bit("c-71") | badges_bit("c-51") | badges_bit("a-atmos") | badges_bit("a-atmos-dv"))) != 0 ||
         s->dolbyAtmos || filtroTem(s, FONTEFILTRO_CANAIS, "7.1") || filtroTem(s, FONTEFILTRO_CANAIS, "5.1");
}
static int ehLeve(int perda, int i) {
  if ((perda != FONTEFALHA_SEM_PERDA && perda != FONTEFALHA_MENOR) || atual < 0 || atual >= n || i == atual ||
      lista[i].filtro.naoVod) return 0;
  int k = stream_kbps(&lista[i]), agora = stream_kbps(&lista[atual]);
  return k > 0 && k <= leveTeto && agora > 0 && k < agora && (!leveSurround || surroundDeclarado(&lista[i]));
}

// Sob verTrava. Uma troca antecipada precisa de evidência positiva.
// A mesma linha pode ser servida por outro debrid.
static int trocaCurtaCompativel(int origem, int destino) {
  if (origem < 0 || origem >= n || origem != atual || destino < 0 || destino >= n) return 0;
  const Stream *a = &lista[origem], *b = &lista[destino];
  if (a->filtro.naoVod || b->filtro.naoVod || !stream_filtro_permite(b) || passaDoTeto(a, b)) return 0;
  if (avaliarTroca(origem, destino) != PLAY_TROCA_COMPATIVEL) return 0;
  return origem == destino || mesmaMontagem(a, b);
}
int stream_troca_sem_perda(unsigned geracao, int origem, int destino) {
  pthread_mutex_lock(&verTrava);
  int ok = geracao == listaGeracao && trocaCurtaCompativel(origem, destino);
  pthread_mutex_unlock(&verTrava);
  return ok;
}

int stream_troca_leve(unsigned geracao, int origem, int destino) {
  pthread_mutex_lock(&verTrava);
  int ok = geracao == listaGeracao && origem >= 0 && origem == atual && destino >= 0 && destino < n &&
           ehLeve(perdaNaRecuperacao(origem, destino), destino);
  pthread_mutex_unlock(&verTrava);
  return ok;
}

static int ehDts(const Stream *s) {
  uint64_t b = s->badges;
  return (b & (badges_bit("a-dts") | badges_bit("a-dtshd") |
               badges_bit("a-dtshdma") | badges_bit("a-dtsx"))) != 0;
}

static int ehHevc(const Stream *s) {
  return (s->badges & badges_bit("co-x265")) != 0;
}

static int ehAv1(const Stream *s) {
  return s->av1 > 0 || (s->badges & badges_bit("co-av1")) != 0;
}

static int ehMkv(const Stream *s) {
  if (s->mp4 > 0) return 0;
  return strstr(s->container, "mkv") || strstr(s->container, "MKV") ||
         strstr(s->container, "matroska") || strstr(s->container, "Matroska") ||
         strstr(s->arquivo, ".mkv") || strstr(s->arquivo, ".MKV") ||
         strstr(s->url, ".mkv") || strstr(s->url, ".MKV") ? 1 : 0;
}

// Sob verTrava. Disponibilidade da ação explícita no cartão de erro e
// da mesma linha entregue ao executor. Não altera a fila automática.
static int farolAlternativa(int i) {
  const Stream *s = &lista[i];
  return i != atual && !s->urlP2P && (s->url[0] || s->infoHash[0]) &&
         !foraDoAuto(i) && grupoDe(i) >= 0;
}

int stream_farol_tem_proxima(void) {
  int tem = 0;
  pthread_mutex_lock(&verTrava);
  // O snapshot manual reserva a última vaga para a atual. Não copiar
  // nem classificar todas as linhas a cada desenho do cartão.
  for (int k = 0; lista && k < n && k < FAROL_FONTE_MAX - 1; k++) {
    int i = ORD(k);
    if (farolAlternativa(i) && (!farolacao_fonte_tentada || !farolacao_fonte_tentada(listaGeracao, i))) {
      tem = 1;
      break;
    }
  }
  pthread_mutex_unlock(&verTrava);
  return tem;
}

// Snapshot para as acoes de fonte do Farol: ORD() e a ordem de preferencia da
// folha; a atual entra sempre (as demais cabem em max-1). `ok` = o automatico
// poderia tocar a fonte (nada de excluida, fora de cache, aviso, decoder,
// regra do dono ou P2P sem link) — e o mesmo crivo de proximaVOD.
// `nivel` >= 0 traz só as linhas com essa perda (conserto automático). -1 é o
// menu manual, com todas.
typedef struct { int indice, grupo, qualidade, posicao; } LinhaDescida;
static int cmpDescida(const void *a, const void *b) {
  const LinhaDescida *x = a, *y = b;
  if (x->grupo != y->grupo) return x->grupo < y->grupo ? -1 : 1;
  if (x->qualidade != y->qualidade) return x->qualidade > y->qualidade ? -1 : 1;
  return x->posicao - y->posicao;
}
static int farolFontes(FarolFonteLinha *dst, int max, unsigned *geracao, int nivel) {
  int q = 0;
  if (geracao) *geracao = 0;
  if (!dst || max < 2) return 0;
  pthread_mutex_lock(&verTrava);
  if (geracao) *geracao = listaGeracao;
  // Ao descer, a mesma ordem de recuperaMelhor. A ação fica com a primeira.
  LinhaDescida *desce = nivel > FONTEFALHA_SEM_PERDA && n > 0 && lista ? malloc(sizeof *desce * (size_t)n) : NULL;
  if (desce) {
    for (int k = 0; k < n; k++) {
      int i = ORD(k);
      desce[k] = (LinhaDescida){i, grupoDe(i), qualidadeDaRecuperacao(i), k};
    }
    qsort(desce, (size_t)n, sizeof *desce, cmpDescida);
  }
  for (int k = 0; k < n && lista; k++) {
    int i = desce ? desce[k].indice : ORD(k);
    const Stream *s = &lista[i];
    int ehAtual = i == atual;
    if (q >= max - 1 && !ehAtual) continue;
    FarolFonteLinha *l = &dst[q++];
    int kbps = stream_kbps(s);
    memset(l, 0, sizeof *l);
    l->indice = i;
    l->altura = s->altura > 0 ? s->altura : 0;
    l->kbps = kbps > 0 ? kbps : 0;
    l->bytes = s->tamanhoBytes;
    l->atual = (unsigned char)ehAtual;
    l->ok = (unsigned char)farolAlternativa(i);
    // Uma linha inelegível não ocupa o lugar de uma compatível depois do
    // limite do snapshot. O menu manual conserva todas as alternativas.
    if (nivel >= 0 && !ehAtual && (!l->ok || perdaNaRecuperacao(atual, i) != nivel ||
                                    corteBarrado(atual, i, CORTE_AJUSTE))) {
      q--;
      continue;
    }
    l->dv = (unsigned char)ehDv(s);
    l->dts = (unsigned char)ehDts(s);
    l->hdr = (unsigned char)ehHdr(s);
    l->hevc = (unsigned char)ehHevc(s);
    l->av1 = (unsigned char)ehAv1(s);
    l->mkv = (unsigned char)ehMkv(s);
  }
  pthread_mutex_unlock(&verTrava);
  free(desce);
  return q;
}
int stream_farol_fontes(FarolFonteLinha *dst, int max, unsigned *geracao) {
  return farolFontes(dst, max, geracao, -1);
}
int stream_farol_fontes_auto(FarolFonteLinha *dst, int max, unsigned *geracao, int nivel) {
  return farolFontes(dst, max, geracao, nivel);
}
// Troca pedida pelo Farol: nao passa por fontepref_guardar (so a escolha
// manual da pessoa vira preferencia) e so vale na lista em que foi decidida.
int stream_farol_trocar(int indice, unsigned geracao) {
  int ok;
  pthread_mutex_lock(&verTrava);
  ok = geracao == listaGeracao && indice >= 0 && indice < n;
  if (ok) trocaFarol = indice;
  pthread_mutex_unlock(&verTrava);
  return ok;
}
int stream_farol_troca_pendente(void) {
  pthread_mutex_lock(&verTrava);
  int tem = trocaFarol >= 0;
  pthread_mutex_unlock(&verTrava);
  return tem;
}
int stream_farol_troca_escolheu(int *indice) {
  int i, ok;
  pthread_mutex_lock(&verTrava);
  i = trocaFarol; trocaFarol = -1;
  ok = i >= 0 && i < n;
  pthread_mutex_unlock(&verTrava);
  if (ok && indice) *indice = i;
  return ok;
}

void stream_farol_fatos(int *fonteDv, int *fonteHdr, int *fonteGBx10,
                        int *fonteMbps, int *fonteDebrid, int *temOutraFonte,
                        int *temFonteMenor, int *temFonteSemDv,
                        int *temFonteSemDts, int *tvHdr, int *tvDv,
                        int *vazaoMbps) {
  int fDv = -1, fHdr = -1, fGB = -1, fMbps = -1, fDeb = -1;
  int outra = -1, menor = -1, semDv = -1, semDts = -1;
  int th = -1, td = -1, vz = -1;
  char atualUrl[NV_MEDIA_URL_MAX];
  int kbpsAt = 0;

  atualUrl[0] = 0;
  stream_capacidades(&th, &td, NULL, NULL);

  pthread_mutex_lock(&verTrava);
  if (atual >= 0 && atual < n && lista) {
    const Stream *s = &lista[atual];
    uint64_t gbx10 = s->tamanhoBytes / 100000000ULL;
    kbpsAt = stream_kbps(s);
    fDv = ehDv(s) ? 1 : 0;
    fHdr = ehHdr(s) ? 1 : 0;
    fGB = s->tamanhoBytes
            ? (gbx10 > 2147483647ULL ? 2147483647 : (int)(gbx10 > 0 ? gbx10 : 1))
            : 0;
    fMbps = kbpsAt >= 1000 ? kbpsAt / 1000 : (kbpsAt > 0 ? 1 : 0);
    if (fGB == 0 && fMbps == 0) {
      fGB = -1;
      fMbps = -1;
    }
    fDeb = s->debridServico > 0 ? 1 : 0;
    snprintf(atualUrl, sizeof atualUrl, "%s", s->url);
  }
  pthread_mutex_unlock(&verTrava);

  // As quatro elegibilidades vem da MESMA regra que o executor aplica
  // (farolacao_fonte.c): oferecer so o que a acao consegue cumprir.
  {
    FarolFonteLinha linhas[FAROL_FONTE_MAX];
    unsigned ger = 0;
    int nl = stream_farol_fontes(linhas, FAROL_FONTE_MAX, &ger);
    if (nl > 0 && farolacao_fonte_elegibilidade) {
      FarolFonteElegib e;
      farolacao_fonte_elegibilidade(linhas, nl, ger, &e);
      outra = e.outra; menor = e.menor; semDv = e.semDv; semDts = e.semDts;
    }
  }

  if (vazaoMbps) {
    StreamfitFoto foto;
    uint64_t ag = streamfit_agora_ms();
    int sustKbps = 0;
    streamfit_foto(&foto, ag);
    if (atualUrl[0]) {
      StreamfitResultado r;
      streamfit_classificar(&foto, atualUrl, 1000000ULL, 1000.0, &r);
      if (r.sustentadoKbps > 0) sustKbps = r.sustentadoKbps;
    }
    if (sustKbps <= 0) {
      uint64_t melhorMs = 0;
      for (int i = 0; i < foto.n && i < STREAMFIT_HOSTS_MAX; i++) {
        const StreamfitHost *h = &foto.hosts[i];
        if (h->amostras < 5 || h->medidaMs > foto.agoraMs ||
            foto.agoraMs - h->medidaMs > STREAMFIT_IDADE_MS ||
            h->sustentadoKbps <= 0)
          continue;
        if (!melhorMs || h->medidaMs >= melhorMs) {
          melhorMs = h->medidaMs;
          sustKbps = h->sustentadoKbps;
        }
      }
    }
    if (sustKbps > 0) vz = sustKbps >= 1000 ? sustKbps / 1000 : 1;
  }

  if (fonteDv) *fonteDv = fDv;
  if (fonteHdr) *fonteHdr = fHdr;
  if (fonteGBx10) *fonteGBx10 = fGB;
  if (fonteMbps) *fonteMbps = fMbps;
  if (fonteDebrid) *fonteDebrid = fDeb;
  if (temOutraFonte) *temOutraFonte = outra;
  if (temFonteMenor) *temFonteMenor = menor;
  if (temFonteSemDv) *temFonteSemDv = semDv;
  if (temFonteSemDts) *temFonteSemDts = semDts;
  if (tvHdr) *tvHdr = th;
  if (tvDv) *tvDv = td;
  if (vazaoMbps) *vazaoMbps = vz;
}
