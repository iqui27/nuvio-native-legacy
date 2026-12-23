// Ver sensepausa.sh.
#include "ajustes.h"
#include "farol.h"
#include "farolacao_fonte.h"
#include "idioma.h"
#include "idiomacod.h"
#include "iptvfontes.h"
#include "perfis.h"
#include "player.h"
#include "sensepausa.h"
#include "senserede.h"
#include "streams.h"
#include "video.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static SenseRede anel;
static Uint32 abertoHa;
static long long perdidos = -1;
static int engasgos;

int ajustes_idioma(void) { return IDIOMA_PT; }
int ajustes_perfil_livetv(int p) { (void)p; return 0; }
int perfis_ativo(void) { return 1; }
int perfil_infantil_ativo(void) { return 0; }
int iptv_contas(IptvConta *o, int n) { (void)o; (void)n; return 0; }
int estatvivo_kbps(int *est) { if (est) *est = 1; return 0; }
int farolacao_fonte_escolher(int a, const FarolFonteLinha *l, int n, unsigned g) { (void)a; (void)l; (void)n; (void)g; return -1; }
int farolacao_fonte_executar(int a, int p) { (void)a; (void)p; return 0; }
int stream_farol_fontes(FarolFonteLinha *d, int m, unsigned *g) { (void)d; (void)m; (void)g; return 0; }
void stream_farol_fatos(int *a, int *b, int *c, int *pede, int *e, int *f, int *g, int *h, int *i, int *j, int *k, int *vazao) {
  (void)a; (void)b; (void)c; (void)e; (void)f; (void)g; (void)h; (void)i; (void)j; (void)k; (void)vazao;
  *pede = 25;
}
int stream_atual(void) { return 0; }
const Stream *stream_item(int i) {
  static Stream s;
  (void)i;
  s.altura = 2160;
  return &s;
}
void sense_rede_ler(SenseRede *o) { *o = anel; }
int player_engasgos(int *m) { if (m) *m = 2; return engasgos; }
Uint32 player_aberto_ha_ms(void) { return abertoHa; }
int player_ultimo_titulo(CatItem *c, int *t, int *e) { (void)c; (void)t; (void)e; return 0; }
int player_aberto(void) { return 1; }
int player_pausado(void) { return 1; }
int video_falhou(void) { return 0; }
void video_estatisticas(VideoStats *v) { v->quadrosPerdidos = perdidos; }

// O pedaco de senseui.c que psTextos usa.
static struct {
  SensePausaFatos f;
  char manchete[160], corpo[420], redeTxt[160], fonteTxt[180], playerTxt[64];
  int redeCor, playerCor;
} P;
static void copiarTxtUi(char *d, size_t n, const char *s) { snprintf(d, n, "%s", s); }
#include "pstextos.inc"

static void ler(void) { sensepausa_ler(&P.f); psTextos(); }

static void testarRede(void) {
  memset(&anel, 0, sizeof anel);
  anel.mbps[10] = 4; anel.pausas[10] = 1;    // 65 a 70 s atras: 4 Mb/s com parada
  anel.mbps[22] = 40;                        // 5 a 10 s atras
  engasgos = 1; abertoHa = 300000;
  ler();
  assert(P.f.redeMbps == 4 && P.f.redeCaiu == 1 && P.redeCor == 2 && strstr(P.corpo, "4 Mb/s"));
  // Outro video, aberto ha 30 s: a queda foi do anterior
  engasgos = 0; abertoHa = 30000;
  ler();
  assert(P.f.redeMbps == 40 && !P.f.redeCaiu && P.redeCor == 1 && !strstr(P.corpo, "4 Mb/s e"));
  // Uma parada do anterior tambem nao contamina a barra vizinha
  memset(&anel, 0, sizeof anel);
  anel.pausas[17] = 1; anel.mbps[18] = 6;
  ler();
  assert(P.f.redeMbps == 6 && !P.f.redeCaiu);
  // Recem-aberto: sem barra inteira, nada a dizer da rede
  abertoHa = 3000;
  ler();
  assert(P.f.redeMbps == -1 && !strcmp(P.redeTxt, "Sem medida"));
  puts("PASS a rede da pausa e so a desta reproducao");
}

// O Tizen nativo e o webOS nao contam quadros perdidos: sem dado nao e "sem erro"
static void testarPlayer(void) {
  perdidos = -1; ler();
  assert(P.f.player == SP_PLAYER_SEM_DADO && !strcmp(P.playerTxt, "Sem dado") && P.playerCor == 0);
  perdidos = 0; ler();
  assert(P.f.player == SP_PLAYER_OK && !strcmp(P.playerTxt, "Decodificação sem erro") && P.playerCor == 1);
  perdidos = 1; ler();
  assert(P.f.player == SP_PLAYER_PERDEU && !strcmp(P.playerTxt, "Um quadro descartado") && P.playerCor == 0);
  puts("PASS a decodificacao so e aprovada quando a TV conta os quadros");
}

int main(void) {
  testarRede();
  testarPlayer();
  return 0;
}
