#ifndef _DEFAULT_SOURCE
#define _DEFAULT_SOURCE
#endif

#include "player.h"
#include "abrecine.h"
#include "aovivo.h"
#include "audioescolha.h"
#include "audioext.h"
#include "audioinfo.h"
#include "badges.h"
#include "cacheboost.h"
#include "catalogo.h"
#include "credfonte.h"
#include "dados.h"
#include "duracaook.h"
#include "dvtela.h"
#include "farolanel.h"
#include "farolerro.h"
#include "fontesonda.h"
#include "gfx.h"
#include "guia.h"
#include "intro.h"
#include "juntos.h"
#include "legenda.h"
#include "legref.h"
#include "legsync.h"
#include "legtemp.h"
#include "ltv.h"
#include "mkv.h"
#include "mkvass.h"
#include "openseek.h"
#include "p2pmotor.h"
#include "partes.h"
#include "pausao.h"
#include "perdi.h"
#include "perdifio.h"
#include "playinfo.h"
#include "plrilha.h"
#include "plrui.h"
#include "ponteiro.h"
#include "posplay.h"
#include "progresso.h"
#include "reacao.h"
#include "recomenda.h"
#include "relogio.h"
#include "resolverregra.h"
#include "rewatch.h"
#include "seekr.h"
#include "servidores.h"
#include "streamfitdur.h"
#include "streams.h"
#include "sync.h"
#include "tex_cache.h"
#include "text.h"
#include "trailer.h"
#include "trakt.h"
#include "usbsonda.h"
#include "velocidade.h"
#include "video.h"
#include "visto.h"
#include "vistoep.h"
#include "watchstate_envio.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

// ============================================================================
// Mocked platform/backend state driven deterministically by test scenarios
// ============================================================================
static char gLastOpenedUrl[512];
static int gVideoOpenedCount;
static int gVideoPaused;
static int gVideoFalhou;
static int gVideoBufferMs;
static int gVideoPronto = 1;
static int gVideoTocando = 1;
static double gVideoDurSeg = 0.0;
static double gVideoPosSeg = 0.0;
static VideoFaixa gAudioFaixa;
static int gTemAudioFaixa;
static int gBsCodec[3] = { 1, 1, 1 };
static CatItem gCatItem;
static GuiaVariante gVars[8];
static int gNVars;

int ajustes_bitstream_codec(int codec) {
  if (codec < 0 || codec >= 3) return 1;
  return gBsCodec[codec];
}
int ajustes_dvr_smb_ativo(void) { return 0; }
int ajustes_plr_codec(void) { return 1; }
int ajustes_idioma(void) { return 0; }
int ajustes_retomada_morna(void) { return 0; }
int ajustes_cache_seek_mb(void) { return 0; }
int ajustes_buffer_preset(void) { return 0; }
int ajustes_livetv_modo(void) { return 0; }
int ajustes_timeshift_local(void) { return 0; }
int ajustes_dts_ac3(void) { return 0; }
int ajustes_miniatura_largura(void) { return 320; }
int ajustes_vidro(void) { return 0; }
int ajustes_plr_titulo(void) { return 1; }
int ajustes_plr_capa(void) { return 0; }
int ajustes_auto_proximo(void) { return 0; }
int ajustes_abertura_modo(void) { return 0; }
int ajustes_plr_codec_video(void) { return 1; }
int ajustes_acento(void) { return 0; }
int ajustes_velocidade_padrao(void) { return 100; }
int ajustes_legenda_tam(void) { return 2; }
int ajustes_legenda_cor(void) { return 0; }
int ajustes_legenda_fundo(void) { return 0; }
int ajustes_legenda_borda(void) { return 1; }
int ajustes_legenda_pos(void) { return 0; }
int ajustes_legenda_atraso_ms(void) { return 0; }
int ajustes_idioma_legenda(void) { return 0; }
int ajustes_idioma_legenda2(void) { return -1; }
int ajustes_idioma_audio(void) { return 0; }
int ajustes_idioma_audio2(void) { return -1; }
int ajustes_preferir_original(void) { return 0; }
int ajustes_plr_relogio_topo(void) { return 0; }
int ajustes_plr_prox_card(void) { return 0; }
int ajustes_dvd_leg_auto(void) { return 0; }
int ajustes_hdr_dv(void) { return 0; }
int ajustes_dv_mkv(void) { return 0; }
int ajustes_plr_skip_intro(void) { return 0; }
int ajustes_pip_continuar(void) { return 0; }

const char *idioma_traduz(const char *s) { return s; }
const char *idioma_iso(int i) { (void)i; return "pt"; }
const char *ling_nome(const char *c) { return c && c[0] ? c : ""; }
const char *ling_audio(void) { return "pt"; }
const char *ling_audio2(void) { return ""; }
const char *ling_audio_preferido(void) { return "pt"; }
const char *ling_original(void) { return "en"; }
int ling_prefere_original(void) { return 0; }
int ling_casa(const char *a, const char *b) { (void)a; (void)b; return 0; }

const char *sessao_usuario(void) { return "u1"; }
int perfis_ativo(void) { return 1; }
const CatItem *cat_item(int idx) { return idx == 0 ? &gCatItem : NULL; }
int cat_contar(void) { return 1; }
unsigned cat_versao_episodios(void) { return 1; }
unsigned cat_revisao(void) { return 1; }
int cat_serie_eps_n(int i) { (void)i; return 0; }
const CatEp *cat_serie_ep(int i, int e) { (void)i; (void)e; return NULL; }
double cat_serie_duracao_ep(const char *id, int t, int e) { (void)id; (void)t; (void)e; return 0.0; }

int guia_variantes(const char *id, GuiaVariante *out, int max) {
  (void)id;
  int n = gNVars < max ? gNVars : max;
  for (int i = 0; i < n; i++) out[i] = gVars[i];
  return n;
}
void guia_variante_tocou(const char *id) { (void)id; }
int guia_tem_variantes(const char *id) { (void)id; return gNVars > 1; }
int guia_m3u_canal(const char *id, char *u, size_t nu, char *ua, size_t nua, char *r, size_t nr) {
  (void)id; (void)u; (void)nu; (void)ua; (void)nua; (void)r; (void)nr; return 0;
}
int guia_modo_do_canal(const char *id, int pad) { (void)id; return pad; }
int guia_info_canal(const char *id, int *num, int *tot, char *cat, size_t n) {
  (void)id; if (num) *num = 1; if (tot) *tot = 1; if (cat && n) cat[0] = 0; return 1;
}
void guia_carregar(void) {}
int guia_e_favorito(const char *id) { (void)id; return 0; }
void guia_alternar_favorito(const char *id) { (void)id; }
int guia_programa_agora(const char *id, time_t t, EpgProg *p) { (void)id; (void)t; (void)p; return 0; }
int guia_programa_proximo(const char *id, time_t t, int k, EpgProg *p) { (void)id; (void)t; (void)k; (void)p; return 0; }
int guia_programa_faixa(const char *id, time_t a, time_t b, EpgProg *fx, int max) {
  (void)id; (void)a; (void)b; (void)fx; (void)max; return 0;
}
int guia_numero_canal(int n, CatItem *it, char *u, size_t nu, int z) {
  (void)n; (void)it; (void)u; (void)nu; (void)z; return 0;
}
int guia_numero_prefixo(const char *d) { (void)d; return 0; }
int guia_zap_ver(const char *id, int s, CatItem *it) { (void)id; (void)s; (void)it; return 0; }
const char *guia_desc_livre(const char *s, char *b, size_t n) {
  if (b && n) snprintf(b, n, "%s", s ? s : "");
  return b ? b : "";
}
int xtream_e_id(const char *id) { (void)id; return 0; }
int xtream_url(const char *id, char *u, unsigned n) { (void)id; (void)u; (void)n; return 0; }
int xtream_url_limitada(const char *u) { (void)u; return 0; }
int xtream_conexoes_limitadas(void) { return 0; }
int xtream_canal_limitado(const char *id) { (void)id; return 0; }

// Video backend mocks
int video_abrir(const char *url) {
  snprintf(gLastOpenedUrl, sizeof gLastOpenedUrl, "%s", url ? url : "");
  gVideoOpenedCount++;
  gVideoPaused = 0;
  gVideoFalhou = 0;
  gVideoPronto = 1;
  gVideoTocando = 1;
  return 1;
}
void video_parar(void) { gVideoTocando = 0; }
void video_pausar(int p) { gVideoPaused = p ? 1 : 0; gVideoTocando = !gVideoPaused; }
void video_buscar(double s) { gVideoPosSeg = s; }
void video_buscar_ex(double s, int m) { (void)m; gVideoPosSeg = s; }
int video_pronto(void) { return gVideoPronto; }
int video_ativo(void) { return 1; }
int video_tocando(void) { return gVideoTocando; }
int video_falhou(void) { return gVideoFalhou; }
int video_terminou(void) { return 0; }
int video_iniciando(void) { return 0; }
int video_conflito_recurso(void) { return 0; }
int video_reconectando(void) { return 0; }
unsigned video_bufferando_ms(void) { return (unsigned)gVideoBufferMs; }
int video_pausa_confirmada(void) { return gVideoPaused; }
double video_pos(void) { return gVideoPosSeg; }
double video_pos_amostra(Uint64 *ticks) { if (ticks) *ticks = 1; return gVideoPosSeg; }
double video_duracao(void) { return gVideoDurSeg; }
const char *video_url_atual(void) { return gLastOpenedUrl; }
const char *video_erro_texto(void) { return "timeout"; }
int video_erro_identificado(void) { return 0; }
int video_registro_negado(void) { return 0; }
int video_audio_nao_suportado(void) { return 0; }
int video_seek_desistiu(void) { return 0; }
int video_audio_atual(void) { return gTemAudioFaixa ? 0 : -1; }
const VideoFaixa *video_audio(int i) { return (gTemAudioFaixa && i == 0) ? &gAudioFaixa : NULL; }
int video_faixa_dts(const VideoFaixa *f) { (void)f; return 0; }
int video_dts_estado(void) { return VIDEO_DTS_NENHUM; }
int video_dts_legenda_desenhar(double sec, int delayMs, float x, float y, float w, float h, float alpha) {
  (void)sec; (void)delayMs; (void)x; (void)y; (void)w; (void)h; (void)alpha; return 0;
}
void video_definir_reconexao(int on) { (void)on; }
void video_definir_modo_live(int m) { (void)m; }
void video_definir_aspecto(int a) { (void)a; }
int video_dv_candidato(const char *u) { (void)u; return 0; }
void video_dv_segurar(int s) { (void)s; }
int video_velocidade_atual(void) { return 100; }
void video_velocidade_recusada(void) {}
void video_velocidade_definir(int v) { (void)v; }
int video_legenda_atual(void) { return -1; }
const VideoFaixa *video_legenda(int i) { (void)i; return NULL; }
void video_definir_legenda(int i) { (void)i; }
void video_definir_audio(int i) { (void)i; }
int video_audios_n(void) { return gTemAudioFaixa ? 1 : 0; }
int video_legendas_n(void) { return 0; }
int video_retomada_inicial_estado(void) { return 0; }
void video_retomada_inicial(double s) { (void)s; }
void video_info_quadro(int *w, int *h, char *hdr, size_t nh) {
  if (w) *w = 1920;
  if (h) *h = 1080;
  if (hdr && nh) hdr[0] = 0;
}
int video_hdr_efetivo(void) { return 0; }
int video_largura(void) { return 1920; }
int video_altura(void) { return 1080; }
void video_limpar_retomada_inicial(void) {}
int video_tocar(const char *url) { return video_abrir(url); }
void video_janela(int x, int y, int w, int h) { (void)x; (void)y; (void)w; (void)h; }
void video_velocidade(int c) { (void)c; }
double video_creditos(void) { return 0.0; }
double video_creditos_nomeado(void) { return 0.0; }
double video_creditos_ultimo(double d) { (void)d; return 0.0; }
const char *video_cabecalhos(void) { return ""; }
double video_buffer_fim(void) { return 0.0; }
int video_recorte_fonte(void) { return 0; }
void video_dv_fase(VideoDvFase *f) { if (f) memset(f, 0, sizeof *f); }
void video_dv_tela(int c) { (void)c; }

const char *i18n(const char *s) { return s; }
int cat_n(void) { return 1; }
unsigned cat_revisao_itens(void) { return 1; }
unsigned cat_geracao_episodios(void) { return 1; }
int cat_n_episodios(int idx) { (void)idx; return 0; }
const CatEp *cat_episodio(int idx, int i) { (void)idx; (void)i; return NULL; }
int cat_indice_por_imdb_tipo(const char *id, const char *t) { (void)id; (void)t; return 0; }
int cat_indice_titulo(const char *id, int pref) { (void)id; (void)pref; return 0; }
int cat_tipo_confirmado_por_id(const char *id, char *t, unsigned n) { (void)id; if (t && n) t[0] = 0; return 0; }
int cat_id_stream(int i, int t, int e, char *d, unsigned n) { (void)i; (void)t; (void)e; if (d && n) d[0] = 0; return 0; }
int cat_acrescentar(const CatItem *c) { (void)c; return 0; }
int cat_salvar_progresso_ep(int i, double p, double d, int t, int e, int ok) { (void)i; (void)p; (void)d; (void)t; (void)e; (void)ok; return 0; }
void cqd_concluir_local(const char *id) { (void)id; }
void dvtela_definir_arte(const char *u) { (void)u; }
void desc_episodios(int i, int t) { (void)i; (void)t; }
int desc_episodios_carregando(void) { return 0; }
void desc_episodios_garantir(const char *id) { (void)id; }
int desc_episodios_pendente(void) { return 0; }
void desc_refazer_continuar(void) {}
const char *detail_arte_titulo(void) { return ""; }
void diariofontes_player_passo(const CatItem *c, int t, int e, double p, double d, int toc, int ok, float dt) {
  (void)c; (void)t; (void)e; (void)p; (void)d; (void)toc; (void)ok; (void)dt;
}
void diariofontes_player_saiu(void) {}
void atividade_player_passo(const CatItem *c, int t, int e, double p, double d, int toc, int ok, float dt) {
  (void)c; (void)t; (void)e; (void)p; (void)d; (void)toc; (void)ok; (void)dt;
}
void atividade_player_saiu(void) {}
void artehero_logo_sessao_iniciar(const CatItem *c) { (void)c; }
const char *artehero_url(const CatItem *c) { (void)c; return ""; }
int artehero_eh_anime(const CatItem *c) { (void)c; return 0; }
void assrender_posicao_video(float x, float y, float w, float h) { (void)x; (void)y; (void)w; (void)h; }
void directcache_encerrar(void) {}
const char *directcache_preparar(const char *u, const char *c, char *b, size_t n) { (void)c; (void)b; (void)n; return u; }
void epg_iniciar(void) {}
int episodios_aberto(void) { return 0; }
void episodios_fechar(void) {}
int episodios_menu_aberto_qualquer(void) { return 0; }
const char *extras_idioma_original(void) { return ""; }
int extras_n_relacionados(void) { return 0; }
int faixas_aberta(void) { return 0; }
int faixas_legenda_temporaria(int l, const char *i) { (void)l; (void)i; return 0; }
void faixas_reiniciar(void) {}
void fontevolta_esquecer_alvo(const char *a, const char *c, int p, const char *r) { (void)a; (void)c; (void)p; (void)r; }
void fontevolta_guardar(const char *a, const char *c, int p, const char *u, const char *cab, int s) {
  (void)a; (void)c; (void)p; (void)u; (void)cab; (void)s;
}
void home_registrar_retorno(int i, double p, double d) { (void)i; (void)p; (void)d; }
void ilhacart_player_saiu(int i, double p, double d, int t, int e) { (void)i; (void)p; (void)d; (void)t; (void)e; }
void imgsub_gl_limpar(void) {}
void marco(const char *s) { (void)s; }
void modonoite_armar(int n) { (void)n; }
void parent_dummy(void);
void parental_pedir(const char *id) { (void)id; }
int prox_indice_seguinte(const CatEp *eps, int n, int t, int e) { (void)eps; (void)n; (void)t; (void)e; return -1; }
void sync_sujar_progresso(void) {}
void tex_estatisticas(int *i, int *p, long *b, int *q, long *bq) {
  if (i) *i = 0;
  if (p) *p = 0;
  if (b) *b = 0;
  if (q) *q = 0;
  if (bq) *bq = 0;
}
void tex_pressao_reproducao(int l) { (void)l; }
int trailer_aberto(void) { return 0; }
void trailer_fechar(void) {}
unsigned trailer_geracao(void) { return 0; }
void trakt_marcar(const char *id, double p, double d, double a, int as) { (void)id; (void)p; (void)d; (void)a; (void)as; }
int trakt_scrobble(int ev, const char *id, double p, double d, double a, int as) { (void)ev; (void)id; (void)p; (void)d; (void)a; (void)as; return 0; }
int simkl_scrobble(int ev, const char *id, double p, double d, int t, int e) { (void)ev; (void)id; (void)p; (void)d; (void)t; (void)e; return 0; }
int travaui_segura(const char *id, int idx, int t, int e, int *p, int *n) { (void)id; (void)idx; (void)t; (void)e; if (n) *n = 0; (void)p; return 0; }
void glem_aviso_curto(const char *t) { (void)t; }
void guia_logo_placa(const char *l, const char *n, GfxRect r, float r1, float g1, float b1, float a) {
  (void)l; (void)n; (void)r; (void)r1; (void)g1; (void)b1; (void)a;
}

// UI & rendering stubs
unsigned gfx_quadro_n = 1;
void gfx_cor(GfxRect r, float ra, float cr, float cg, float cb, float ca) { (void)r; (void)ra; (void)cr; (void)cg; (void)cb; (void)ca; }
float gfx_escala_entrar(void) { return 1.0f; }
void gfx_escala_sair(float f) { (void)f; }
float gfx_escala_ui(void) { return 1.0f; }
void gfx_icone(GfxRect r, const char *n, float cr, float cg, float cb, float ca) { (void)r; (void)n; (void)cr; (void)cg; (void)cb; (void)ca; }
void gfx_veu_css(GfxRect r, int b, float c, float f, float a) { (void)r; (void)b; (void)c; (void)f; (void)a; }
TxtLinha txt_linha(TxtEstilo e, const char *s, int r, int g, int b, int a) { (void)e; (void)s; (void)r; (void)g; (void)b; (void)a; TxtLinha l = {0}; return l; }
TxtLinha txt_linha_corta(TxtEstilo e, const char *s, int r, int g, int b, int a, float w) { (void)e; (void)s; (void)r; (void)g; (void)b; (void)a; (void)w; TxtLinha l = {0}; return l; }
float txt_bloco_corta(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float w, float ld, float a, int ml) {
  (void)e; (void)s; (void)r; (void)g; (void)b; (void)x; (void)y; (void)w; (void)ld; (void)a; (void)ml; return 0.0f;
}
void txt_desenhar_alpha(TxtLinha l, float x, float y, float a) { (void)l; (void)x; (void)y; (void)a; }
int txt_largura(TxtEstilo e, const char *s) { (void)e; (void)s; return 0; }
float txt_tracking(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float a, float tr) {
  (void)e; (void)s; (void)r; (void)g; (void)b; (void)x; (void)y; (void)a; (void)tr; return 0.0f;
}
int plrilha_rect(GfxRect *r) { if (r) memset(r, 0, sizeof *r); return 0; }
void plrui_material(GfxRect r, float px, int m, float a) { (void)r; (void)px; (void)m; (void)a; }
void plrui_barra(float x, float y, float w, float fr, float b, int f, const float *t, int nt, float a) {
  (void)x; (void)y; (void)w; (void)fr; (void)b; (void)f; (void)t; (void)nt; (void)a;
}
void plrui_disco_osd(GfxRect r, float a) { (void)r; (void)a; }
float plrui_kicker(const char *s, float x, float y, int r, int g, int b, float a) { (void)s; (void)x; (void)y; (void)r; (void)g; (void)b; (void)a; return 0.0f; }
void plrui_pilula_foco(GfxRect r, float a) { (void)r; (void)a; }
int plrui_tinta(void) { return 0; }
int ponteiro_ativo(void) { return 0; }
Uint32 ponteiro_last_motion(void) { return 0; }

// Subsystem stubs
void audioext_limpar(void) {}
unsigned audioext_pedido_geracao(void) { return 0; }
void audioext_preferencias(int s, int se) { (void)s; (void)se; }
int audioext_tocando(void) { return 0; }
int audioext_diferenca_consumir(int *c, int *v) { (void)c; (void)v; return 0; }
int audioext_dopasuj_aviso_consumir(AudioExtDopasuj *o) { (void)o; return 0; }
int audioext_falha_consumir(char *d, unsigned n) { (void)d; (void)n; return 0; }
void audioext_formatar_offset(int ms, char *d, unsigned n, const char *fs, const char *fm) { (void)ms; (void)fs; (void)fm; if (d && n) d[0] = 0; }
const char *audioext_nome(void) { return ""; }
int audioext_offset_lembrado(void) { return 0; }
int audioext_reconexao_consumir(void) { return 0; }
void audioext_salto_previsto(double s) { (void)s; }
int audioext_seguir_aviso_consumir(int *ms) { (void)ms; return 0; }
int audioext_tem_marca(void) { return 0; }
int audioext_voltou_padrao_consumir(void) { return 0; }

int intro_auto_ativo(double p, double *f, int *t) { (void)p; (void)f; (void)t; return 0; }
int intro_auto_ja(int t, double f) { (void)t; (void)f; return 0; }
void intro_auto_marcar(int t, double f) { (void)t; (void)f; }
int intro_auto_pular(int t, double f, double d, int a, int r, int c) { (void)t; (void)f; (void)d; (void)a; (void)r; (void)c; return 0; }
void intro_auto_recuar(double d, double p) { (void)d; (void)p; }
void intro_contrib_registrar(const char *id, int t, int i, int f) { (void)id; (void)t; (void)i; (void)f; }
int intro_creditos_aceito(double i) { (void)i; return 0; }
int intro_creditos_aniskip(void) { return 0; }
double intro_creditos_janela(double d) { (void)d; return 0.0; }
double intro_creditos_seg(void) { return 0.0; }
void intro_desligar(void) {}
double intro_fim_estimado(double d) { (void)d; return 0.0; }
void intro_pedir_ids(const char *id, long tmdb, int t, int e, double da, double dp) { (void)id; (void)tmdb; (void)t; (void)e; (void)da; (void)dp; }
void intro_pedir_ids_mapeados(const char *id, long tmdb, int t, int e, int it, int ie, double da, double dp) {
  (void)id; (void)tmdb; (void)t; (void)e; (void)it; (void)ie; (void)da; (void)dp;
}
int intro_trechos(IntroTrecho *tr, int max) { (void)tr; (void)max; return 0; }
void intro_trocar_fonte(void) {}

int juntos_ao_buscar(double s) { (void)s; return 0; }
int juntos_ao_voltar(void) { return 0; }
int juntos_no_player(void) { return 0; }
int juntos_precarregando(void) { return 0; }
int app_proximo_pendente(void) { return 0; }

void legenda_desligar(void) {}
void legenda_pre_descartar(const char *m) { (void)m; }
void legref_fonte_cabecalhos(const char *(*f)(void)) { (void)f; }
void legref_fonte_local(LegendaDocumento *(*f)(const char *, uint64_t, const int *, int)) { (void)f; }
void legsync_audio_habilitar(int l) { (void)l; }
void legsync_auto_habilitar(int l) { (void)l; }
void legsync_encerrar(void) {}
void legsync_iniciar(const char *id) { (void)id; }
void legsync_passo(const char *u, double p, double fg, int s, unsigned a) { (void)u; (void)p; (void)fg; (void)s; (void)a; }
void legsync_ui_ligar(void) {}
const char *ling_legenda(void) { return "pt"; }
const char *ling_legenda_auto(void) { return ""; }
void ling_definir_original(const char *c) { (void)c; }

void mkv_capitulos_idioma(const char *i) { (void)i; }
void mkvass_folga(double s) { (void)s; }
void mkvass_parar(void) {}
void mkvass_passo(double p) { (void)p; }
int mkvass_prebuscar(const char *u, MkvassEscolher c, double f) { (void)u; (void)c; (void)f; return 0; }
LegendaDocumento *mkvass_referencia(const char *u, uint64_t s, const int *o, int n) { (void)u; (void)s; (void)o; (void)n; return NULL; }
void mkvass_video_aberto(int ok) { (void)ok; }

void p2pmotor_usb_info(P2pmUsbInfo *o) { if (o) memset(o, 0, sizeof *o); }
int p2pmotor_usb_volume(char *out, size_t n) { if (out && n) out[0] = 0; return 0; }

int openseek_alt_ligado(void) { return 0; }
void openseek_alt_atualizar(const OpenSeekAltCand *p, const OpenSeekAltCand *c, int n, long l, int i, const char *id) { (void)p; (void)c; (void)n; (void)l; (void)i; (void)id; }
int openseek_alt_pedido(char *c, size_t n) { (void)c; (void)n; return 0; }
void openseek_alt_entregar(const char *c, const char *u, const char *cab) { (void)c; (void)u; (void)cab; }

void perdi_hist_zerar(PerdiHist *h) { if (h) memset(h, 0, sizeof *h); }
void perdifio_cancelar(void) {}
void playinfo_close(void) {}

int posplay_aguarda_escolha(double e) { (void)e; return 0; }
void posplay_aguardar_busca(int a) { (void)a; }
void posplay_atualizar(float dt, Uint32 ag, double p, double d, int toc, int t, int e) {
  (void)dt; (void)ag; (void)p; (void)d; (void)toc; (void)t; (void)e;
}
void posplay_suspender(Uint32 agora, int pausa) { (void)agora; (void)pausa; }
void posplay_fechar(void) {}
void posplay_recolher(void) {}
int posplay_na_tela(void) { return 0; }
void posplay_recuar(void) {}
int posplay_sobre_video(void) { return 0; }
int posplay_visivel(void) { return 0; }

int reacao_player_aberta(void) { return 0; }
void reacao_fechar(void) {}
void reacao_recolher(void) {}
void reacao_player_atualizar(float dt, Uint32 ag, const CatItem *ci, int t, double e, double p, double d, int cr, int toc) {
  (void)dt; (void)ag; (void)ci; (void)t; (void)e; (void)p; (void)d; (void)cr; (void)toc;
}
void reacao_player_episodio(int t, int e) { (void)t; (void)e; }
int reacao_visivel(void) { return 0; }
void recomenda_atividade_fim(const CatItem *c, int k) { (void)c; (void)k; }
void recomenda_atividade_passo(const CatItem *c, int t) { (void)c; (void)t; }

int scrobble_alvo_congelar(TraktScrobbleAlvo *o, int *pr, const char *id, int tp, int ti, int t) {
  if (o) memset(o, 0, sizeof *o);
  if (pr) *pr = 1;
  (void)id; (void)tp; (void)ti; (void)t;
  return 0;
}
int scrobble_concluiu(double p, double d, int f) { (void)p; (void)d; (void)f; return 0; }
void seekprobe_iniciar(const char *u, const char *c) { (void)u; (void)c; }
int seekprobe_resultado(const char *u) { (void)u; return 0; }
void seekr_desligar(void) {}
void seekr_ocioso(void) {}
void seekr_pedir(const char *id, int t, int e, long d) { (void)id; (void)t; (void)e; (void)d; }
void seekr_pedir_fonte(const SeekrFonte *f) { (void)f; }
int seekr_provedor_alternativo(void) { return 0; }
int seekr_provedor_e(const SeekrProvedor *p) { (void)p; return 0; }
void seekr_capitulos(const double *iniSeg, int n, double durSeg) { (void)iniSeg; (void)n; (void)durSeg; }
void servidores_reproducao_fim(const char *u, double p, double d) { (void)u; (void)p; (void)d; }
void servidores_reproducao_tick(const char *u, double p, double d, int t) { (void)u; (void)p; (void)d; (void)t; }

int stream_atual(void) { return -1; }
int stream_folha_aberta(void) { return 0; }
void stream_folha_canal(int s) { (void)s; }
Uint32 stream_idade_ms(void) { return 0; }
void stream_invalidar(const char *p) { (void)p; }
const Stream *stream_item(int i) { (void)i; return NULL; }
int stream_lista_do_alvo(const char *id) { (void)id; return 0; }
unsigned stream_lista_geracao(void) { return 0; }
int stream_n(void) { return 0; }

int ajustes_abertura_detalhada(void) { return 0; }
int ajustes_animacoes_reduzidas(void) { return 0; }
int ajustes_audio_externo(void) { return 0; }
int ajustes_audio_externo_aviso(void) { return 0; }
int ajustes_audio_externo_serie(void) { return 0; }
int ajustes_audio_externo_so_audio(void) { return 0; }
int ajustes_classif_player(void) { return 0; }
int ajustes_cw_concluido(void) { return 0; }
int ajustes_legenda_sync_audio(void) { return 0; }
int ajustes_legenda_sync_audio_movel(void) { return 0; }
int ajustes_legenda_sync_auto(void) { return 0; }
int ajustes_legenda_temporaria(void) { return 0; }
int ajustes_livetv_resolucao(void) { return 0; }
int ajustes_manter_video_ms(void) { return 0; }
int ajustes_modo_noite(void) { return 0; }
int ajustes_pausa_overlay(void) { return 0; }
int ajustes_perdi(void) { return 0; }
int ajustes_proporcao_padrao(void) { return 0; }
int ajustes_pular_abertura(void) { return 0; }
int ajustes_pular_creditos(void) { return 0; }
int ajustes_pular_resumo(void) { return 0; }
int ajustes_relogio_12h(void) { return 0; }
int ajustes_seekr_ligado(void) { return 0; }
int ajustes_capitulos(void) { return 0; }
double cred_aprendido_resto(const char *id) { (void)id; return 0.0; }
void miniatura_preaquecer(const char *u, const char *c) { (void)u; (void)c; }
const SeekrProvedor *miniatura_provedor(void) { return NULL; }
void openseek_contrib_telemetria(long b, int r) { (void)b; (void)r; }
void partescartao_atualizar(float dt, Uint32 a) { (void)dt; (void)a; }
int partescartao_visivel(void) { return 0; }
void partescartao_zerar(void) {}
int sessao_logada(void) { return 1; }
void video_janela_fonte(int sx, int sy, int sw, int sh, int dx, int dy, int dw, int dh) {
  (void)sx; (void)sy; (void)sw; (void)sh; (void)dx; (void)dy; (void)dw; (void)dh;
}
int marca_resolucao(const char *n) { (void)n; return -1; }
float marca_formato_largura(FormatoMarca f, float h) { (void)f; (void)h; return 0.0f; }
float marca_formato(FormatoMarca f, float x, float y, float h, float r, float g, float b, float a) {
  (void)f; (void)x; (void)y; (void)h; (void)r; (void)g; (void)b; (void)a; return 0.0f;
}
float badge_desenhar(float x, float y, const char *t, BadgeEstilo e, float a) {
  (void)x; (void)y; (void)t; (void)e; (void)a; return 0.0f;
}
float pausao_selo(float x, float y, int d, float a) { (void)x; (void)y; (void)d; (void)a; return 0.0f; }
void pausao_fechar(void) {}
void pausao_atualizar(float dt, Uint32 ag, int s, int i, const char *t, int t1, int e1, const char *p1, const char *p2) {
  (void)dt; (void)ag; (void)s; (void)i; (void)t; (void)t1; (void)e1; (void)p1; (void)p2;
}
int pausao_visivel(void) { return 0; }
float pausao_anim_alfa(void) { return 0.0f; }
void pausao_activity(void) {}

int visto_destinos(void) { return 0; }
int visto_episodios(const char *id, const char *tp, const VistoPar *p, int n, int v, int s) { (void)id; (void)tp; (void)p; (void)n; (void)v; (void)s; return 0; }
int visto_titulo(const char *id, const char *tp, const int *t, int n, int k, int v) { (void)id; (void)tp; (void)t; (void)n; (void)k; (void)v; return 0; }
void vistoep_definir(const char *id, int t, int e, int v) { (void)id; (void)t; (void)e; (void)v; }
int vistoep_estado(const char *id, int t, int e) { (void)id; (void)t; (void)e; return -1; }
void wsenvio_emitir(const WsEvento *e) { (void)e; }

static int resolverTesteVar(const char *id, char *url, size_t n) {
  if (!strcmp(id, "ch_espn_4k"))  { snprintf(url, n, "http://127.0.0.1/4k.m3u8");  return 1; }
  if (!strcmp(id, "ch_espn_fhd")) { snprintf(url, n, "http://127.0.0.1/fhd.m3u8"); return 1; }
  if (!strcmp(id, "ch_espn_hd"))  { snprintf(url, n, "http://127.0.0.1/hd.m3u8");  return 1; }
  return 0;
}

int main(void) {
  char tmpTemplate[] = "/tmp/nuvio-failover-XXXXXX";
  char *tmp = mkdtemp(tmpTemplate);
  assert(tmp != NULL);
  setenv("NUVIO_DADOS", tmp, 1);
  dados_iniciar(tmp);

  // =========================================================================
  // 1. Live variant auto-failover (4K -> FHD -> HD) + anti-loop guard
  // =========================================================================
  memset(&gCatItem, 0, sizeof gCatItem);
  snprintf(gCatItem.imdb, sizeof gCatItem.imdb, "ch_espn_4k");
  snprintf(gCatItem.titulo, sizeof gCatItem.titulo, "ESPN 4K");
  snprintf(gCatItem.tipo, sizeof gCatItem.tipo, "tv");

  gNVars = 3;
  snprintf(gVars[0].id, sizeof gVars[0].id, "ch_espn_4k");  snprintf(gVars[0].nome, sizeof gVars[0].nome, "ESPN [4K]");  gVars[0].altura = 2160;
  snprintf(gVars[1].id, sizeof gVars[1].id, "ch_espn_fhd"); snprintf(gVars[1].nome, sizeof gVars[1].nome, "ESPN [FHD]"); gVars[1].altura = 1080;
  snprintf(gVars[2].id, sizeof gVars[2].id, "ch_espn_hd");  snprintf(gVars[2].nome, sizeof gVars[2].nome, "ESPN [HD]");  gVars[2].altura = 720;

  player_definir_resolvedor_variante(resolverTesteVar);
  player_abrir(0, "http://127.0.0.1/4k.m3u8");
  assert(player_eh_canal() == 1);
  assert(!strcmp(player_id_canal(), "ch_espn_4k"));

  // Error on 4K -> steps automatically to FHD
  player_erro_fonte();
  assert(player_fonte_falhou() == 0);
  assert(!strcmp(player_id_canal(), "ch_espn_fhd"));
  assert(!strcmp(gLastOpenedUrl, "http://127.0.0.1/fhd.m3u8"));

  // Active stream stall on FHD (>10 s buffer) -> steps automatically to HD
  gVideoBufferMs = 12000;
  player_atualizar(0.016f, 1000u);
  gVideoBufferMs = 0;
  assert(player_fonte_falhou() == 0);
  assert(!strcmp(player_id_canal(), "ch_espn_hd"));
  assert(!strcmp(gLastOpenedUrl, "http://127.0.0.1/hd.m3u8"));
  assert(player_variante_tentadas() == 3);

  // Error on last remaining variant (HD) -> anti-loop stops and enters error state
  player_erro_fonte();
  assert(player_fonte_falhou() == 1);
  assert(player_variante_failover_tentar("retry") == 0);

  // Account limit error must NOT cycle variants
  player_abrir(0, "http://127.0.0.1/4k.m3u8");
  player_erro_fonte_motivo("Esta linha está em uso em outra tela", "Feche o Xtream em outro aparelho");
  assert(player_fonte_falhou() == 1);
  assert(!strcmp(gLastOpenedUrl, "http://127.0.0.1/4k.m3u8"));
  puts("ok   Live variant auto-failover 4K -> FHD -> HD and anti-loop guard");

  // =========================================================================
  // 2. Audio Pro negotiated surface (Bitstream / MAT / PCM) + per-codec gate
  // =========================================================================
  gTemAudioFaixa = 1;
  memset(&gAudioFaixa, 0, sizeof gAudioFaixa);
  cacheboost_sessao();

  // TrueHD 7.1 Atmos + passthrough + gate ON -> Bitstream
  snprintf(gAudioFaixa.codec, sizeof gAudioFaixa.codec, "A_TRUEHD");
  snprintf(gAudioFaixa.rotulo, sizeof gAudioFaixa.rotulo, "TrueHD 7.1 Atmos");
  gAudioFaixa.canais = 8;
  gBsCodec[0] = 1;
  cacheboost_ganho_relato(CB_GANHO_PASSTHROUGH);
  assert(player_audio_superficie() == AUDIO_SUP_BITSTREAM);
  assert(!strcmp(player_audio_superficie_nome(), "Bitstream"));

  // Toggle TrueHD gate OFF -> falls back to MAT (Atmos multichannel)
  gBsCodec[0] = 0;
  assert(player_audio_superficie() == AUDIO_SUP_MAT);
  assert(!strcmp(player_audio_superficie_nome(), "MAT"));

  // DTS-HD MA 5.1 + gate OFF -> falls back to PCM
  snprintf(gAudioFaixa.codec, sizeof gAudioFaixa.codec, "A_DTS/LOSSLESS");
  snprintf(gAudioFaixa.rotulo, sizeof gAudioFaixa.rotulo, "DTS-HD MA 5.1");
  gAudioFaixa.canais = 6;
  gBsCodec[1] = 0;
  assert(player_audio_superficie() == AUDIO_SUP_PCM);
  assert(!strcmp(player_audio_superficie_nome(), "PCM"));

  // E-AC-3 Atmos + gate ON -> Bitstream; gate OFF -> MAT
  snprintf(gAudioFaixa.codec, sizeof gAudioFaixa.codec, "audio/eac3-joc");
  snprintf(gAudioFaixa.rotulo, sizeof gAudioFaixa.rotulo, "Dolby Digital Plus Atmos");
  gAudioFaixa.canais = 6;
  gBsCodec[2] = 1;
  assert(player_audio_superficie() == AUDIO_SUP_BITSTREAM);
  gBsCodec[2] = 0;
  assert(player_audio_superficie() == AUDIO_SUP_MAT);
  puts("ok   Audio Pro Bitstream/MAT/PCM negotiation & TrueHD/DTS-HD/EAC3 gate");

  // =========================================================================
  // 3. Timeshift USB OSD labels, -mm:ss badge, missing/ro USB non-crashing
  // =========================================================================
  {
    AoVivoOsd osd;
    char badge[32];
    memset(&osd, 0, sizeof osd);
    aovivo_formatar_atraso(15, badge, sizeof badge);
    assert(!strcmp(badge, "\xe2\x88\x92" "00:15"));
    aovivo_formatar_atraso(95, badge, sizeof badge);
    assert(!strcmp(badge, "\xe2\x88\x92" "01:35"));
    aovivo_formatar_atraso(0, badge, sizeof badge);
    assert(badge[0] == 0);

    osd.pausado = 1;
    assert(!strcmp(aovivo_rotulo_osd(&osd, AV_B_PAUSA), "Retomar"));
    osd.pausado = 0;
    assert(!strcmp(aovivo_rotulo_osd(&osd, AV_B_PAUSA), "Pausar"));
    assert(!strcmp(aovivo_rotulo(AV_B_VOLTAR30), "Voltar 30 s"));
    assert(!strcmp(aovivo_rotulo(AV_B_AOVIVO), "Voltar ao vivo"));

    osd.tsUsbEstado = USB_TS_SEM_DISCO;
    assert(aovivo_usb_aviso(&osd)[0] != 0);
    osd.tsUsbEstado = USB_TS_SOMENTE_LEITURA;
    assert(aovivo_usb_aviso(&osd)[0] != 0);
    assert(aovivo_usb_aviso(NULL)[0] == 0);
    aovivo_osd_desenhar(NULL, 1.0f);
    puts("ok   Timeshift USB OSD -mm:ss badge, Retomar/Voltar, USB error states");
  }

  // =========================================================================
  // 4. >10% duration mismatch confirmation dialog tied to duracaook.c
  // =========================================================================
  {
    double realSeg = 0, espSeg = 0, pct = 0;
    assert(streamfitdur_divergente(6599.0, 6000.0, 10.0) == 0);
    assert(streamfitdur_divergente(6601.0, 6000.0, 10.0) == 1);

    memset(&gCatItem, 0, sizeof gCatItem);
    snprintf(gCatItem.imdb, sizeof gCatItem.imdb, "tt1234567");
    snprintf(gCatItem.titulo, sizeof gCatItem.titulo, "Filme Diretor");
    snprintf(gCatItem.tipo, sizeof gCatItem.tipo, "movie");
    snprintf(gCatItem.meta, sizeof gCatItem.meta, "2024 \xc2\xb7 100 min");
    gVideoDurSeg = 7200.0; // 120 min vs 100 min (+20% > 10%, within 2x)
    gVideoPosSeg = 5.0;

    duracaook_zerar();
    player_abrir(0, "http://127.0.0.1/movie.mkv");
    player_atualizar(0.016f, 1000u);
    assert(player_duracao_divergente_aberta() == 1);
    assert(gVideoPaused == 1);
    assert(player_duracao_divergente_info(&realSeg, &espSeg, &pct) == 1);
    assert(realSeg > 7199.0 && espSeg > 5999.0 && pct > 19.0);

    // Choose "Tentar outra fonte" (0)
    player_duracao_divergente_responder(0);
    assert(player_duracao_divergente_aberta() == 0);
    assert(player_pediu_proxima_fonte() == 1);

    // Reopen and choose "Continuar reproduzindo" (1) -> saves duracaook
    player_abrir(0, "http://127.0.0.1/movie2.mkv");
    player_atualizar(0.016f, 2000u);
    assert(player_duracao_divergente_aberta() == 1);
    player_duracao_divergente_responder(1);
    assert(player_duracao_divergente_aberta() == 0);
    assert(gVideoPaused == 0);
    assert(duracaook_tem("u1", 1, "tt1234567") == 1);

    // Third open: already confirmed -> no repeat confirmation dialog
    player_abrir(0, "http://127.0.0.1/movie3.mkv");
    player_atualizar(0.016f, 3000u);
    assert(player_duracao_divergente_aberta() == 0);
    puts("ok   >10% duration mismatch dialog tied to duracaook.c & streamfitdur");
  }

  printf("player_failover: PASS\n");
  return 0;
}
