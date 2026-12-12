// Stubs da conversao DTS/TrueHD do .tpk (src/dts/dts_hls_tpk.c, ajustes.c,
// proxyts.c) para os testes que linkam src/video_tpk.c contra um host falso.
// O ajuste de teste fica em "Desligado" e o conversor indisponivel: o
// video_tpk.c se comporta como o master, que e o que esses testes fixam.
#include "../src/dts/dts_hls_tpk.h"
#include "../src/video.h"
#include <stdio.h>
static int stubLigado, stubAberturas, stubEstado;
static double stubInicio = -1.0;
void dts_tpk_stub_ligar(int on) { stubLigado = on ? 1 : 0; }
void dts_tpk_stub_estado(int estado) { stubEstado = estado; }
int dts_tpk_stub_aberturas(void) { return stubAberturas; }
double dts_tpk_stub_inicio(void) { return stubInicio; }
void dts_tpk_stub_reset(void) { stubAberturas = 0; stubInicio = -1.0; stubEstado = DTSTPK_NADA; }
int proxyts_e_url(const char *u) { (void)u; return 0; }
int ajustes_dts_tpk_modo(void) { return stubLigado ? DTSTPK_HLS : DTSTPK_DESLIGADO; }
int ajustes_dts_ac3(void) { return 1; }
int dts_tpk_disponivel(void) { return stubLigado; }
const char *dts_tpk_modo_nome(int m) { (void)m; return stubLigado ? "hls" : "-"; }
int dts_tpk_abrir(const char *url, const char *headers, int audio_ordinal, int stereo_aac,
                  int modo, double inicio, char *out, size_t n) {
  (void)url; (void)headers; (void)audio_ordinal; (void)stereo_aac; (void)modo;
  stubAberturas++;
  stubInicio = inicio;
  if (out && n) snprintf(out, n, "http://127.0.0.1/convertido.m3u8");
  return stubLigado;
}
int dts_tpk_url_em(double s, char *out, size_t n) { (void)s; if (out && n) out[0] = 0; return 0; }
void dts_tpk_fechar(void) {}
int dts_tpk_estado(void) { return stubLigado ? stubEstado : DTSTPK_NADA; }
const char *dts_tpk_erro(void) { return ""; }
double dts_tpk_duracao(void) { return 0; }
int dts_tpk_modo(void) { return -1; }
double dts_tpk_inicio_stream(void) { return -1; }
const char *dts_tpk_caminho(void) { return "DTS"; }
int dts_tpk_prebuffer_ms(void) { return 0; }
int dts_tpk_sem_indice(void) { return 0; }
int dts_tpk_e_url(const char *u) { (void)u; return 0; }
// video.c (o selo do DTS no player) nao entra nesses testes.
int video_faixa_dts(const VideoFaixa *f) { (void)f; return 0; }

// video_tpk.c passes audio offset and HDR10+ settings to the remuxer.
__attribute__((weak)) int ajustes_audio_offset_ms(void) { return 0; }
__attribute__((weak)) void dts_remux_set_audio_offset_ms(int ms) { (void)ms; }
int ajustes_hdr10p_strip(void) { return 0; }
void dts_remux_set_hdr10p_strip(int on) { (void)on; }

__attribute__((weak)) int debrid_tb_link(int u,int i,int a,char *url,unsigned n) { (void)u;(void)i;(void)a;if(n)*url=0;return 0; }
// Audio normalization in the .tpk open path, off in tests.
int ajustes_audio_normalizar(void) { return 0; }
void dts_engine_set_normalize(int on) { (void)on; }
// audioescolha.c weak-imports this preference in standalone tests; allow every codec here.
int ajustes_bitstream_codec(int codec) { (void)codec; return 1; }
// audioescolha.c reads the language preferences (linguas.c is not linked).
int ling_prefere_original(void) { return 0; }
const char *ling_audio_preferido(void) { return ""; }
int ling_prefere_regional(const char *p) { (void)p; return 0; }
int ling_afinidade(const char *c, const char *p) { (void)c; (void)p; return 1; }
