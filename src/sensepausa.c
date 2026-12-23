#include "sensepausa.h"
#include "ajustes.h"
#include "farol.h"
#include "farolacao_fonte.h"
#include "catalogo.h"
#include "estatvivo.h"
#include "farolregra.h"
#include "idioma.h"
#include "iptvfontes.h"
#include "perfis.h"
#include "player.h"
#include "senserede.h"
#include "streams.h"
#include "video.h"
#include <stdio.h>
#include <string.h>

int estatvivo_kbps(int *estimada);
int perfil_infantil_ativo(void);

static int alturaMenor(void) {
  static FarolFonteLinha l[FAROL_FONTE_MAX];
  unsigned ger = 0;
  int n = stream_farol_fontes(l, FAROL_FONTE_MAX, &ger), k;
  if (n <= 0) return 0;
  k = farolacao_fonte_escolher(FAROL_A_FONTE_MENOR, l, n, ger);
  for (int i = 0; k >= 0 && i < n; i++) if (l[i].indice == k) return l[i].altura > 0 ? l[i].altura : 1;
  return 0;
}

// A rede das ultimas 24 barras de 5 s: a menor velocidade numa barra com parada
// (ou na vizinha dela); sem parada medida, a barra mais nova com numero. O anel
// atravessa reproducoes: so valem as barras inteiras desde que esta abriu.
static void rede(SensePausaFatos *o) {
  SenseRede r;
  unsigned barras = player_aberto_ha_ms() / 5000u;
  int pior = 0, nova = 0, ini = barras < 24u ? 24 - (int)barras : 0;
  sense_rede_ler(&r);
  for (int i = ini; i < 24; i++) {
    int perto = r.pausas[i] || (i > ini && r.pausas[i - 1]) || (i < 23 && r.pausas[i + 1]);
    if (r.mbps[i] <= 0) continue;
    nova = r.mbps[i];
    if (perto && (!pior || r.mbps[i] < pior)) pior = r.mbps[i];
  }
  if (pior) { o->redeMbps = pior; o->redeCaiu = 1; }
  else if (nova) o->redeMbps = nova;
}

static int contaTv(void) {
  IptvConta c[IPTV_MAX_CONTAS];
  int n;
  if (perfil_infantil_ativo() || !ajustes_perfil_livetv(perfis_ativo())) return 0;
  n = iptv_contas(c, IPTV_MAX_CONTAS);
  for (int i = 0; i < n && i < IPTV_MAX_CONTAS; i++) if (c[i].ativa) return 1;
  return 0;
}

void sensepausa_ler(SensePausaFatos *o) {
  CatItem c;
  int t = 0, e = 0, dv = -1, hdr = -1, gb = -1, pede = -1, deb, outra = -1, menor = -1, semDv, semDts, th, td, vazao = -1;
  const Stream *s = stream_item(stream_atual());
  memset(o, 0, sizeof *o);
  o->redeMbps = o->pedeMbps = -1;
  o->travadas = player_engasgos(&o->minutos);
  if (player_ultimo_titulo(&c, &t, &e)) {
    snprintf(o->titulo, sizeof o->titulo, "%s", c.titulo);
    if (e > 0) {
      size_t k = strlen(o->titulo);
      char ep[24];
      snprintf(ep, sizeof ep, i18n("T%d:E%d"), t, e);
      snprintf(o->titulo + k, sizeof o->titulo - k, " · %s", ep);
    }
  }
  stream_farol_fatos(&dv, &hdr, &gb, &pede, &deb, &outra, &menor, &semDv, &semDts, &th, &td, &vazao);
  if (s) {
    snprintf(o->provedor, sizeof o->provedor, "%s", s->provedor);
    o->altura = s->altura > 0 ? s->altura : 0;
    o->hdr = dv > 0 ? 2 : hdr > 0;
    o->gb = s->tamanhoBytes ? (double)s->tamanhoBytes / 1e9 : s->tamanhoMB > 0 ? (double)s->tamanhoMB / 1024.0 : 0.0;
  }
  if (pede > 0) o->pedeMbps = pede;
  rede(o);
  if (o->redeMbps < 0 && vazao > 0) o->redeMbps = vazao;
  if (o->redeMbps < 0) {
    int est = 1, k = estatvivo_kbps(&est);
    if (k > 0 && !est) o->redeMbps = k >= 1000 ? (k + 500) / 1000 : 1;
  }
  o->temOutra = outra > 0;
  o->alturaMenor = menor > 0 ? alturaMenor() : 0;
  if (video_falhou()) o->player = SP_PLAYER_FALHOU;
  else {
    VideoStats v;
    video_stats_vazio(&v);
    video_estatisticas(&v);
    if (v.quadrosPerdidos > 0) { o->player = SP_PLAYER_PERDEU; o->quadros = (long)v.quadrosPerdidos; }
    else if (v.quadrosPerdidos == 0) o->player = SP_PLAYER_OK;
  }
  o->contaTv = contaTv();
}

int sensepausa_trocar(int menor) {
  return farolacao_fonte_executar(menor ? FAROL_A_FONTE_MENOR : FAROL_A_PROXIMA_FONTE, 0);
}
int sensepausa_tocando(void) { return player_aberto() && !player_pausado(); }
