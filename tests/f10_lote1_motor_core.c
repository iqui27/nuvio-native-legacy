// Real engine tests (src/juntos.c) for F10 Lote 1: T28b lobby freeze, reconnect, urlCelularEm & canceled prep T39.
#define _GNU_SOURCE
#define NV_REC_URL "http://fixture.invalid"
#include "../src/juntos.c"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static int discardedCalls = 0, closedCalls = 0, erroCalls = 0;
static char lastErro[64];
static Stream testStreams[2];

int perfis_ativo(void) { return 1; }
char *dados_ler(const char *nome) { (void)nome; return NULL; }
int dados_gravar(const char *nome, const char *conteudo) { (void)nome; (void)conteudo; return 1; }
const char *i18n(const char *s) { return s; }
void juntosui_acao(const char *c, int b) { (void)c; (void)b; }
int video_falhou(void) { return 0; }
int player_tem_video(void) { return 0; }
int video_velocidade_atual(void) { return 100; }
void video_velocidade(int v) { (void)v; }
void video_estatisticas(VideoStats *s) { memset(s, 0, sizeof *s); }
int dws_estado(DiscordWs *w) { (void)w; return DWS_CONECTANDO; }
int dws_codigo_fechamento(DiscordWs *w) { (void)w; return 0; }
char *dws_receber(DiscordWs *w) { (void)w; return NULL; }
int dws_enviar(DiscordWs *w, const char *j) { (void)w; (void)j; return 0; }
DiscordWs *dws_abrir(const char *u) { (void)u; return NULL; }
void dws_fechar(DiscordWs *w) { (void)w; }
void juntosui_evento(const JsEvento *e) { (void)e; }
void juntosui_fonte_diferente(int v, int pal) { (void)v; (void)pal; }
void juntosui_sala_abriu(void) {}
void juntosui_sala_fechou(void) { closedCalls++; }
void juntosui_sala_descartada(void) { discardedCalls++; }
void juntosui_erro(const char *k) { erroCalls++; snprintf(lastErro, sizeof lastErro, "%s", k ? k : ""); }
void juntosui_convite(const JuntosConvite *c) { (void)c; }
void player_toast_ex(const char *s, unsigned ms, const char *ic, int a) { (void)s; (void)ms; (void)ic; (void)a; }
int stream_n(void) { return 1; }
const Stream *stream_item(int i) { return i == 0 ? &testStreams[0] : NULL; }
int stream_atual(void) { return -1; }
int stream_automatico_excluida(int i) { (void)i; return 0; }
void stream_preferir(int i) { (void)i; }
int stream_escolher_indice(int i) { (void)i; return 0; }
double video_pos(void) { return 0.0; }
int video_velocidade_suportada(void) { return 1; }
int video_velocidade_bloqueada(void) { return 0; }
void trakt_http_recusada(void) {}
int recomenda_ativo(void) { return 1; }
const char *recomenda_meu_id(void) { return "u-eu"; }
const char *recomenda_vinculo_nome(void) { return "Andre"; }
int recomenda_cabecalhos(const char **c, char *a, size_t na, char *v, size_t nv, char *p, size_t np) {
  (void)c; (void)a; (void)na; (void)v; (void)nv; (void)p; (void)np; return 0;
}
int player_aberto(void) { return 1; }
int player_pausado(void) { return 1; }
int video_pronto(void) { return 0; }
int player_juntos_preparado(void) { return 0; }
int video_tocando(void) { return 0; }
double video_duracao(void) { return 3000.0; }
unsigned video_bufferando_ms(void) { return 0; }
double video_pos_amostra(Uint64 *t) { *t = 1000; return 0.0; }
void player_juntos_pausar(int p) { (void)p; }
void player_juntos_buscar(double p) { (void)p; }
void video_taxa_sync(int v) { (void)v; }
void atividade_junto(const char *a, const char *b, const char *c, const char *d, int t, int e, int s) {
  (void)a; (void)b; (void)c; (void)d; (void)t; (void)e; (void)s;
}
int perfil_infantil_ativo(void) { return 0; }
const char *rede_ultimo_erro(void) { return "fixture"; }
char *rede_postar_st(const char *u, int s, const char *const *c, const char *b, int *st) {
  (void)u; (void)s; (void)c; (void)b; *st = -1; return NULL;
}
char *rede_baixar_st(const char *u, int s, const char *const *c, int *st) {
  (void)u; (void)s; (void)c; *st = -1; return NULL;
}
int avisodisp_tem(const char *c) { (void)c; return 0; }
void avisodisp_por(const char *c) { (void)c; }
int diario_definir_flags(int perfil, const char *id, int t, int e, long long quando, unsigned ligar, unsigned desligar) {
  (void)perfil; (void)id; (void)t; (void)e; (void)quando; (void)ligar; (void)desligar; return 1;
}

int main(void) {
  // 1. Canceled prep triggers juntosui_sala_descartada (D-01 T39)
  juntos_preparar("tt11280740", 2, 4, "Severance", "", NULL, 0, 0);
  assert(juntos_fase() == JF_PREPARADO && juntos_ativo() == 1);
  juntos_cancelar_preparo();
  assert(!juntos_ativo() && discardedCalls == 1 && closedCalls == 1);

  // 2. T28b freeze in JSE_LOBBY after RECONECTA_TETO without kicking user out
  zerar();
  fase = JF_RECONECTANDO;
  iniciarMotor();
  motor.temSala = 1;
  motor.sala.rel.estado = JSE_LOBBY;
  snprintf(salaId, sizeof salaId, "room1");
  caiuEm = 1000u;
  proxConexao = 0u;
  pedindoBilhete = 0;
  websocket(1000u + RECONECTA_TETO + 500u);
  assert(juntos_ativo() == 1);
  assert(juntos_conexao_caiu() == 1);
  assert(juntos_reconectando() == 0);
  assert(erroCalls == 0);

  // 3. juntos_tentar_reconectar() unfreezes T28b back to JF_RECONECTANDO
  juntos_tentar_reconectar();
  assert(juntos_conexao_caiu() == 0);
  assert(juntos_reconectando() == 1);

  // 4. Non-lobby PLAYING reconnect timeout still exits gracefully with "caiu"
  motor.sala.rel.estado = JSE_TOCANDO;
  caiuEm = 2000u;
  proxConexao = 0u;
  websocket(2000u + RECONECTA_TETO + 500u);
  assert(!juntos_ativo() && erroCalls == 1 && !strcmp(lastErro, "caiu"));

  // 5. urlCelularEm stamp & reset on pedir_celular
  zerar();
  snprintf(webBase, sizeof webBase, "https://nuvio.app/j/");
  snprintf(salaId, sizeof salaId, "R1");
  snprintf(motor.eu, sizeof motor.eu, "u-eu");
  temMotor = 1;
  assert(juntos_url_celular_em() == 0u);
  urlCelularEm = 12345u;
  snprintf(urlCelular, sizeof urlCelular, "https://nuvio.app/j/R1/tok");
  assert(juntos_url_celular_em() == 12345u);
  juntos_pedir_celular();
  assert(juntos_url_celular_em() == 0u && !urlCelular[0]);

  puts("ALL PASS: f10_lote1_motor_core (engine T28b/T39/QR timestamp)");
  return 0;
}
