#include "qualadapt.h"
#if NV_QUALIDADE_ADAPTAVEL
#include "badges.h"
#include "debrid.h"
#include "player.h"
#include "qualmenor.h"
#include "qualpolitica.h"
#include "tbabrir.h"
#include <math.h>
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

#define QA_ESPERA_FALHA_MS 20000u   // (a): o provedor nao respondeu
#define QA_FOLGA_S 4.0              // a troca cai antes de a reserva acabar

typedef enum { PREP_NAO, PREP_RELOGIO, PREP_AQUECENDO, PREP_FRIA } Prep;

static QaHost host;
static int modo, temHost;
static Qp qp;
static QmPedido ped;
static QmVersao ver;
static char urlOrig[8192], cabOrig[2048];
static int elegivel, recusou, sondaBase, segurando, avisouSurround;
static _Atomic int ativa, corrMs;   // lidos tambem pelo fio do player
static unsigned trocas;
static Prep prep;
static int prepVolta, prepMs, prepPronto;
static double prepAlvo, prepCorr;
static uint64_t prepPediu, amostrou, falhaDesde;
static int relogioPediu;             // busca na menor: falta aplicar a correcao
static QaVista vis, bom;             // bom: a ultima com o arquivo aberto (reabrir zera as faixas)

#define qualRegistrar(...) (printf("[qualidade] " __VA_ARGS__), printf("\n"), fflush(stdout))

void qa_ligar(const QaHost *h, int m) { host = *h; modo = m; temHost = 1; }
int qa_ativa(void) { return ativa; }
const char *qa_url_player(void) { return ativa ? ver.url : NULL; }
unsigned qa_trocas(void) { return trocas; }
int qa_kbps(void) { return ativa ? ver.kbps : 0; }
int qa_correcao_ms(void) { return ativa ? corrMs : 0; }

static void largar(void) {
  if (prep == PREP_AQUECENDO) host.cancelar();
  if (segurando) { segurando = 0; host.segurar(0); }
  prep = PREP_NAO; prepPronto = 0;
}

void qa_abrir(const Stream *s, const char *url, const char *cab) {
  int servico;
  if (!temHost) return;
  largar(); qm_cancelar();
  qp_zerar(&qp, (QpModo)modo);
  memset(&ped, 0, sizeof ped); memset(&vis, 0, sizeof vis); memset(&bom, 0, sizeof bom);
  bom.legenda = -1;
  elegivel = recusou = ativa = relogioPediu = avisouSurround = 0; corrMs = 0;
  amostrou = falhaDesde = 0; urlOrig[0] = 0;
  { int k; sondaBase = qm_sondas(&k); }
  if (!s || !url || !url[0] || s->url[0] == 0) return;
  servico = tbabrir_servico(s);
  if ((servico != DEBRID_TB && servico != DEBRID_RD) || (ped.kbps = stream_kbps(s)) <= 0) return;
  ped.servico = servico;
  ped.bytes = s->tamanhoBytes;
  snprintf(ped.url, sizeof ped.url, "%s", url);
  snprintf(ped.hash, sizeof ped.hash, "%s", s->hashTorrent[0] ? s->hashTorrent : s->infoHash);
  snprintf(ped.arquivo, sizeof ped.arquivo, "%s", s->arquivo);
  snprintf(urlOrig, sizeof urlOrig, "%s", url);
  snprintf(cabOrig, sizeof cabOrig, "%s", cab ? cab : "");
  // O que a fonte anuncia ja recusa; o que o player viu, recusar() confere.
  if (s->dolbyVision || s->dolbyAtmos ||
      (s->badges & (badges_bit("v-dv") | badges_bit("v-hdr") | badges_bit("v-hdr10") | badges_bit("v-hdr10plus") |
                    badges_bit("v-hlg") | badges_bit("a-atmos") | badges_bit("a-atmos-dv")))) recusou = 1;
  elegivel = 1;
}

// O que a versao menor perderia sem dar para provar. NULL = pode.
static const char *recusar(void) {
  if (recusou) return QUAL_LOG("a fonte anuncia HDR, Dolby Vision ou Atmos");
  if (!vis.permitido) return QUAL_LOG("esta reproducao nao troca");
  if (bom.hdr) return QUAL_LOG("o video e HDR ou o player nao confirmou SDR");
  if (bom.atmos) return "o audio e Atmos";
  if (bom.legenda >= 0) return QUAL_LOG("ha uma legenda embutida ligada");
  if (bom.nAudio < 1 || bom.audio < 0 || bom.audio >= bom.nAudio) return QUAL_LOG("as faixas do arquivo nao sao conhecidas");
  if (bom.altura <= 0 || bom.dur <= 0) return QUAL_LOG("a altura ou a duracao nao e conhecida");
  return NULL;
}

static int candidato(void) { return !elegivel || recusou ? -1 : qm_estado(&ver); }
// Antes de falhar, a troca nao custa o som surround. Depois de uma falha real,
// sim: qa_falha_real nao passa por aqui.
static int perdeSurround(void) { return bom.canais != 1 && bom.canais != 2 && ver.canais < (bom.canais ? bom.canais : 6); }

static void pedir(void) {
  const char *r = recusar();
  if (r) { recusou = 1; qualRegistrar("sem versao menor: %s", r); return; }
  ped.altura = bom.altura; ped.dur = bom.dur; ped.audio = bom.audio; ped.nAudio = bom.nAudio; ped.canais = bom.canais;
  ped.vazaoKbps = qp.vazao > 0 ? (int)qp.vazao : 0;
  snprintf(ped.idioma, sizeof ped.idioma, "%s", bom.idioma);
  qualRegistrar("procurando uma versao menor no %s", ped.servico == DEBRID_TB ? "TorBox" : "Real-Debrid");
  if (!qm_pedir(&ped)) recusou = 1;
}

static void trocar(QpCausa c, int paraMenor, int ms, double alvo, double corr, int preparado, int audio, int legenda) {
  qualRegistrar("troca motivo=%s de=%d para=%d kbps em=%.1f s aquecida=%d reserva=%d ms", qp_causa_nome(c),
            paraMenor ? ped.kbps : ver.kbps, paraMenor ? ver.kbps : ped.kbps, alvo, preparado, vis.reservaMs);
  // Nunca calado: o audio chega recodificado, e as vezes com menos canais.
  if (paraMenor) qualRegistrar("audio da versao menor: AAC de %d canais; o original tem %d", ver.canais, bom.canais);
  ativa = paraMenor; corrMs = paraMenor ? (int)lround(corr * 1000) : 0;
  prep = PREP_NAO; prepPronto = 0; relogioPediu = 0; falhaDesde = 0;
  segurando = 0;   // a carga segurada morre com o player antigo
  trocas++;
  player_inicio_qualidade(qp_causa_motivo(c));
  host.abrir(ms, alvo, preparado, audio, legenda);
}

// Aquecer `volta` (o original) ou a menor, no ponto em que a reserva acaba.
static void comecarPreparo(int volta) {
  double folga = vis.reservaMs / 1000.0 - QA_FOLGA_S;
  prepVolta = volta; prepPronto = 0; prepPediu = 0;
  prepAlvo = vis.pos + (folga > 1 ? folga : 1);
  if (vis.dur > 0 && prepAlvo > vis.dur - 5) prepAlvo = vis.dur - 5;
  segurando = 1; host.segurar(1);
  if (volta) { prep = PREP_AQUECENDO; prepMs = (int)(prepAlvo * 1000); prepCorr = 0; }
  else { prep = PREP_RELOGIO; if (!qm_relogio(prepAlvo)) prep = PREP_NAO; }
  qualRegistrar("aquecendo %s para %.1f s", volta ? "o original" : "a versao menor", prepAlvo);
}

static int preparoEstado(void) {
  double p; int e;
  if (prep == PREP_NAO) return -1;
  if (prep == PREP_RELOGIO) {
    e = qm_relogio_pronto(&p, &prepCorr);
    if (e != 1) return e < 0 ? -1 : 1;
    prepMs = (int)(p * 1000); prep = PREP_AQUECENDO;
  }
  if (prepPronto) return 2;
  e = host.estado();
  if (e == 2) { prepPronto = 1; return 2; }
  // Sem vaga de conexao o preparo morre na hora: a carga do original ainda
  // esta fechando a dela. Tenta de novo ate o ponto da troca.
  if (e <= 0 && vis.agoraMs - prepPediu >= 1000) {
    if (vis.pos >= prepAlvo) return -1;
    prepPediu = vis.agoraMs;
    if (!host.preparar(prepVolta ? "" : ver.url, prepMs, prepVolta ? ped.kbps : ver.kbps)) return -1;
  }
  return 1;
}

// Troca sem aquecer: so falta o relogio do trecho.
static int abrirFria(QpCausa c) {
  double p, corr; int e = qm_relogio_pronto(&p, &corr);
  if (e != 1) return e;
  trocar(c, 1, (int)(p * 1000), prepAlvo, corr, 0, -1, -1);
  return 1;
}

void qa_bombear(const QaVista *v) {
  QpAmostra a; QpCausa c = QP_C_NENHUMA;
  double p, corr;
  vis = *v;
  if (!temHost || !elegivel) return;
  if (!ativa && v->pronto && v->nAudio > 0 && v->dur > 0) bom = *v;
  if (ativa && relogioPediu) {
    int e = qm_relogio_pronto(&p, &corr);
    if (e) { relogioPediu = 0; if (e == 1) corrMs = (int)lround(corr * 1000); }
  }
  if (prep == PREP_FRIA) {
    int e = abrirFria(QP_C_PREVENTIVA);
    if (e < 0) { prep = PREP_NAO; recusou = 1; (void)qp_menor_falhou(&qp, v->agoraMs); qualRegistrar("troca largada: sem relogio"); }
    return;
  }
  // Pronta e no ponto: troca neste quadro, sem esperar o segundo.
  if (v->agoraMs - amostrou < 1000 && !(prepPronto && v->pos >= prepAlvo)) return;
  amostrou = v->agoraMs;
  memset(&a, 0, sizeof a);
  a.agoraMs = v->agoraMs; a.tocando = v->tocando && v->permitido;
  a.vazaoKbps = prep ? -1 : v->vazaoKbps; a.reservaMs = v->reservaMs; a.internet = v->internet;
  a.kbps = ped.kbps; a.candidato = candidato();
  if (!ativa && a.candidato == QM_PRONTA && perdeSurround()) {
    a.candidato = QM_RECUSADA;
    if (!avisouSurround) { avisouSurround = 1; qualRegistrar("sem troca preventiva: %d canais viram %d", bom.canais, ver.canais); }
  }
  a.kbpsMenor = a.candidato == QM_PRONTA ? ver.kbps : 0;
  a.restanteS = v->dur > 0 ? (int)(v->dur - v->pos) : -1;
  if (qp.fase == QP_DESCENDO || qp.fase == QP_SUBINDO) {
    a.preparo = preparoEstado();
    a.noPonto = v->pos >= prepAlvo;
    // Ligou uma legenda embutida enquanto a menor aquecia.
    if (qp.fase == QP_DESCENDO && recusar()) a.preparo = -1;
  }
  a.sondas = qm_sondas(&a.sondaKbps) - sondaBase;
  switch (qp_passo(&qp, &a, &c)) {
    case QP_PEDIR: pedir(); break;
    case QP_PREPARAR: comecarPreparo(0); break;
    case QP_PREPARAR_VOLTA: comecarPreparo(1); break;
    case QP_SONDAR: qm_sondar(urlOrig, cabOrig, ped.bytes, v->dur > 0 ? v->pos / v->dur : 0); break;
    case QP_DESISTIR: qualRegistrar("aquecimento largado; segue como esta"); largar(); break;
    case QP_SUBIR: trocar(c, 0, prepMs, prepAlvo, 0, 1, -1, -1); break;
    case QP_DESCER:
      if (prep) trocar(c, 1, prepMs, prepAlvo, prepCorr, 1, -1, -1);
      else { prepAlvo = v->pos; prep = PREP_FRIA; if (!qm_relogio(prepAlvo)) recusou = 1; }
      break;
    default: break;
  }
}

int qa_falha_real(int travadoMs, int mesmaQualidade) {
  QpFalha f; int cand;
  if (!temHost || !elegivel || ativa) return 0;
  if (prep == PREP_FRIA) return 1;   // a preventiva ja esta trocando
  largar();
  if (qp.fase == QP_DESCENDO) qp.fase = QP_ORIGINAL;
  memset(&f, 0, sizeof f);
  if (!falhaDesde) { falhaDesde = vis.agoraMs ? vis.agoraMs : 1; prepAlvo = vis.pos; relogioPediu = 0; }
  cand = candidato();
  if (cand == QM_PRONTA) {
    double p, corr; int e;
    if (!relogioPediu) { relogioPediu = 1; if (!qm_relogio(prepAlvo)) cand = QM_RECUSADA; }
    if (cand == QM_PRONTA && (e = qm_relogio_pronto(&p, &corr)) != 1) cand = e < 0 ? QM_RECUSADA : QM_PROCURANDO;
  }
  if (vis.agoraMs - falhaDesde > QA_ESPERA_FALHA_MS) cand = QM_RECUSADA;
  f.agoraMs = vis.agoraMs; f.travadoMs = travadoMs; f.internet = vis.internet;
  f.mesmaQualidade = mesmaQualidade; f.candidato = cand;
  switch (qp_falha_real(&qp, &f)) {
    case QP_PEDIR: pedir(); return !recusou;
    case QP_NADA: return cand == QM_PROCURANDO;
    case QP_DESCER: return abrirFria(QP_C_FALHA) == 1;
    default:
      if (cand == QM_RECUSADA && !recusou) { recusou = 1; qualRegistrar("depois da falha: sem versao menor; segue a troca de sempre"); }
      return 0;
  }
}

int qa_erro_menor(int semInternet) {
  QpCausa veio = qp.causa;
  if (!ativa || semInternet) return 0;
  largar();
  (void)qp_menor_falhou(&qp, vis.agoraMs);
  recusou = 1;
  if (veio == QP_C_FALHA) {
    // O original ja tinha falhado: volta o endereco e a reconexao de sempre decide.
    qualRegistrar("a versao menor falhou; o original ja tinha falhado antes");
    ativa = 0; corrMs = 0;
    return 0;
  }
  trocar(QP_C_MENOR_FALHOU, 0, (int)(vis.pos * 1000), vis.pos, 0, 0, -1, -1);
  return 1;
}

void qa_voltar(int audio, int legenda) {
  if (!ativa) return;
  largar();
  (void)qp_menor_falhou(&qp, vis.agoraMs);
  recusou = 1;
  trocar(QP_C_ESTAVEL, 0, (int)(vis.pos * 1000), vis.pos, 0, 0, audio, legenda);
}

void qa_buscou(double alvo) {
  if (prep) { largar(); if (qp.fase == QP_DESCENDO) qp.fase = QP_ORIGINAL; else if (qp.fase == QP_SUBINDO) qp.fase = QP_MENOR; }
  if (ativa) relogioPediu = qm_relogio(alvo);
}
#endif
