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
#define QA_ESPERA_OUTRA_MS 5000u    // (a) com uma ainda menor no ar: depois disto vale a pronta
#define QA_ESPERA_LENTA_MS 45000u   // rede lenta: depois disto vale outra fonte
#define QA_MENORES 2                // quantas vezes pede uma ainda menor no mesmo filme
#define QA_FOLGA_S 4.0              // a troca cai antes de a reserva acabar
#define QA_DEMORA_CONVERSAO_MS 12000   // Real-Debrid na TCL: 8 a 10 s ate o primeiro quadro pronto
// O Real-Debrid converte a uns 2x so nos primeiros 55 s; depois, a 1x. Quem pede
// perto demais da borda recebe o trecho pela metade (de 120 quadros, 62 a 96).
// Com 15 s a frente, 160 s de trechos vieram inteiros (02/01/2027).
#define QA_RESERVA_FREIA_MS 13000   // um trecho ja pedido ainda soma 5 s
#define QA_RESERVA_SOLTA_MS 10000
#define QA_DESTINO_VEZES 3          // de quem e o link do add-on: tentativas
#define QA_DESTINO_MS 10000u        // e o intervalo entre elas
#define QA_ADIANTE_MS 5000          // busca sem recomecar: ate aqui alem do tempo de conversao

typedef enum { PREP_NAO, PREP_RELOGIO, PREP_AQUECENDO, PREP_FRIA } Prep;

static QaHost host;
static int modo, temHost;
static Qp qp;
static QmPedido ped;
static QmVersao ver;
static char urlOrig[8192], cabOrig[2048], urlMenor[sizeof ver.url + 16], destFinal[sizeof ped.url];
static int elegivel, recusou, sondaBase, segurando, avisouSurround;
static _Atomic int ativa, corrMs;   // lidos tambem pelo fio do player
static unsigned trocas;
static Prep prep;
static int prepVolta, prepMs, prepPronto;
static double prepAlvo, prepCorr;
static uint64_t prepPediu, amostrou, falhaDesde, lentaDesde, lentaVista;
static uint64_t friaEm;
static double falhaPos;
static int menores;
static int freada;                   // a menor deslocavel com a carga parada na reserva certa
static uint64_t convMs, convVisto;   // ha quanto tempo toca desde o ponto da conversao
static int relogioPediu;             // busca na menor: falta aplicar a correcao
static uint64_t leveEm;              // quando a preventiva pediu outra fonte; 0 = nao pediu
static int destVezes;                // link de add-on: perguntas pelo destino final
static uint64_t destEm;
static QaVista vis, bom;             // bom: a ultima com o arquivo aberto (reabrir zera as faixas)

#define qualRegistrar(...) (printf("[qualidade] " __VA_ARGS__), printf("\n"), fflush(stdout))

void qa_ligar(const QaHost *h, int m) { host = *h; modo = m; temHost = 1; }
int qa_ativa(void) { return ativa; }
const char *qa_url_player(void) { return ativa ? urlMenor : NULL; }
unsigned qa_trocas(void) { return trocas; }
int qa_kbps(void) { return ativa ? ver.kbps : 0; }
int qa_correcao_ms(void) { return ativa ? corrMs : 0; }

static void largar(void) {
  if (prep == PREP_AQUECENDO) host.cancelar();
  if (segurando) { segurando = freada = 0; host.segurar(0); }
  prep = PREP_NAO; prepPronto = 0;
}
// Player novo: nada segurado e a conversao no comeco.
static void zerarConversao(void) { freada = 0; convMs = convVisto = 0; }
static void frear(const QaVista *v) {
  int quer;
  if (!ativa || !ver.deslocavel) return;
  if (v->tocando && convVisto) convMs += v->agoraMs - convVisto < 1000 ? v->agoraMs - convVisto : 1000;
  convVisto = v->agoraMs;
  if (segurando || v->reservaMs < 0) return;
  quer = v->reservaMs >= (freada ? QA_RESERVA_SOLTA_MS : QA_RESERVA_FREIA_MS);
  if (quer != freada) { freada = quer; host.segurar(quer); }
}

void qa_abrir(const Stream *s, const char *url, const char *cab) {
  int servico;
  if (!temHost) return;
  largar(); qm_cancelar(); zerarConversao();
  qp_zerar(&qp, (QpModo)modo);
  memset(&ped, 0, sizeof ped); memset(&vis, 0, sizeof vis); memset(&bom, 0, sizeof bom);
  bom.legenda = -1;
  elegivel = recusou = ativa = relogioPediu = avisouSurround = 0; corrMs = 0;
  menores = 0; amostrou = falhaDesde = lentaDesde = lentaVista = destEm = leveEm = 0; destVezes = 0; urlOrig[0] = 0;
  { int k; sondaBase = qm_sondas(&k); }
  if (!s || !url || !url[0] || s->url[0] == 0) return;
  servico = tbabrir_servico(s);
  // Add-on que nao diz o servico (AIOStreams): o destino final do link decide
  // (descobrirServico).
  if (servico < 0 && (debrid_tb_disponivel() > 0 || debrid_conta_disponivel(DEBRID_RD) > 0)) servico = -1;
  // Ninguem converte este arquivo: fica a outra metade, uma fonte mais leve.
  else if (servico != DEBRID_TB && servico != DEBRID_RD) recusou = 1;
  if ((ped.kbps = stream_kbps(s)) <= 0) return;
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
static int temSurround(void) { return bom.canais != 1 && bom.canais != 2; }   // 0 = nao sabe: conta como tem
static int perdeSurround(void) { return temSurround() && ver.canais < (bom.canais ? bom.canais : 6); }

static void pedir(void) {
  const char *r = recusar();
  if (r) { recusou = 1; qualRegistrar("sem versao menor: %s", r); return; }
  ped.manter = qm_estado(NULL) == QM_PRONTA;
  ped.altura = bom.altura; ped.dur = bom.dur; ped.audio = bom.audio; ped.nAudio = bom.nAudio; ped.canais = bom.canais;
  ped.vazaoKbps = qp.vazao > 0 ? (int)qp.vazao : 0;
  snprintf(ped.idioma, sizeof ped.idioma, "%s", bom.idioma);
  qualRegistrar("procurando uma versao %smenor no %s", ped.manter ? "ainda " : "", ped.servico == DEBRID_TB ? "TorBox" : ped.servico == DEBRID_RD ? "Real-Debrid" : "provedor do link");
  if (!qm_pedir(&ped)) { if (!ped.manter) recusou = 1; }
  else if (ped.manter) menores++;
}

// Add-on sem servico: descobre o provedor assim que toca, nao no aperto.
static void descobrirServico(void) {
  int e, serv = -1;
  if (ped.servico >= 0 || recusou || ativa || !vis.pronto) return;
  e = destVezes ? qm_destino_pronto(destFinal, sizeof destFinal, &serv) : -1;
  if (e == 1 && serv < 0) { recusou = 1; qualRegistrar("sem versao menor: o provedor deste link nao converte"); }
  else if (e == 1) { ped.servico = serv; snprintf(ped.url, sizeof ped.url, "%s", destFinal); }
  else if (e < 0 && destVezes < QA_DESTINO_VEZES && (!destEm || vis.agoraMs - destEm >= (destVezes ? QA_DESTINO_MS : 1000))) {
    destEm = vis.agoraMs;
    destVezes += qm_destino(ped.url);   // 0: a da fonte anterior ainda nao terminou
  }
}

static void trocar(QpCausa c, int paraMenor, int ms, double alvo, double corr, int preparado, int audio, int legenda) {
  qualRegistrar("troca motivo=%s de=%d para=%d kbps em=%.1f s aquecida=%d reserva=%d ms", qp_causa_nome(c),
            paraMenor ? ped.kbps : ver.kbps, paraMenor ? ver.kbps : ped.kbps, alvo, preparado, vis.reservaMs);
  // Nunca calado: o audio chega recodificado, e as vezes com menos canais.
  if (paraMenor) qualRegistrar("audio da versao menor: AAC de %d canais; o original tem %d", ver.canais, bom.canais);
  if (paraMenor) (void)qm_endereco(&ver, corr, urlMenor, sizeof urlMenor);   // urlMenor sempre cabe
  ativa = paraMenor; corrMs = paraMenor ? (int)lround(corr * 1000) : 0;
  prep = PREP_NAO; prepPronto = 0; relogioPediu = 0; falhaDesde = 0;
  segurando = 0;   // a carga segurada morre com o player antigo
  zerarConversao();
  if (paraMenor) qm_outra_usar(0);   // a que esta em cena nao muda por baixo
  trocas++;
  player_inicio_qualidade(qp_causa_motivo(c));
  host.abrir(ms, alvo, preparado, audio, legenda);
}

// O estado de agora, para a decisao. O candidato ja vem com a regra do 5.1 e com
// o que impede a troca so por enquanto (legenda embutida ligada): passa, e a
// versao pronta volta a valer.
static QpAmostra amostra(void) {
  QpAmostra a;
  memset(&a, 0, sizeof a);
  a.agoraMs = vis.agoraMs; a.tocando = vis.tocando && vis.permitido; a.esperando = vis.esperando;
  a.vazaoKbps = prep ? -1 : vis.vazaoKbps; a.reservaMs = vis.reservaMs; a.internet = vis.internet;
  a.buscaMenor = !ativa && qm_outra_procurando();   // antes de usar: a resposta pode chegar entre as duas
  if (!ativa && !prep && !falhaDesde) qm_outra_usar(1);
  a.kbps = ped.kbps; a.candidato = candidato();
  if (!ativa && (bom.legenda >= 0 || (a.candidato == QM_PRONTA && recusar()))) a.candidato = QM_RECUSADA;
  if (!ativa && a.candidato == QM_PRONTA && perdeSurround()) {
    a.candidato = QM_RECUSADA;
    if (!avisouSurround) { avisouSurround = 1; qualRegistrar("sem troca preventiva: %d canais viram %d", bom.canais, ver.canais); }
  }
  a.kbpsMenor = a.candidato == QM_PRONTA ? ver.kbps : 0;
  a.podeMenor = a.candidato == QM_PRONTA && !a.buscaMenor && menores < QA_MENORES && qp.vazao > 0 &&
                (!ped.vazaoKbps || qp.vazao < ped.vazaoKbps * 0.9);
  a.demoraMs = a.candidato == QM_PRONTA && ver.deslocavel ? QA_DEMORA_CONVERSAO_MS : 0;
  a.reservaTetoMs = ver.deslocavel ? QA_RESERVA_SOLTA_MS : 0;
  a.restanteS = vis.dur > 0 ? (int)(vis.dur - vis.pos) : -1;
  return a;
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
    if (!prepVolta) (void)qm_endereco(&ver, prepCorr, urlMenor, sizeof urlMenor);
    if (!host.preparar(prepVolta ? "" : urlMenor, prepMs, prepVolta ? ped.kbps : ver.kbps)) return -1;
  }
  return 1;
}

// Troca sem aquecer: so falta o relogio do trecho.
static int abrirFria(QpCausa c) {
  double p, corr; int e = qm_relogio_pronto(&p, &corr);
  if (e != 1) return e;
  // O filme andou enquanto o relogio respondia: abre onde ele esta.
  // Nunca mais que o tempo passado: depois de uma busca a posicao ainda e a velha.
  if (c == QP_C_PREVENTIVA && vis.pos > prepAlvo) {
    double andou = vis.pos - prepAlvo, passou = (vis.agoraMs - friaEm) / 1000.0;
    if (andou > passou) andou = passou;
    p += andou; prepAlvo += andou;
  }
  trocar(c, 1, (int)(p * 1000), prepAlvo, corr, 0, -1, -1);
  return 1;
}
static void comecarFria(double alvo) {
  prepAlvo = alvo; prep = PREP_FRIA; friaEm = vis.agoraMs;
  if (qm_relogio(alvo)) return;
  prep = PREP_NAO; recusou = 1;
  (void)qp_menor_falhou(&qp, vis.agoraMs);
  qualRegistrar("troca largada: sem relogio");
}

void qa_bombear(const QaVista *v) {
  QpAmostra a; QpCausa c = QP_C_NENHUMA;
  double p, corr;
  vis = *v;
  if (!temHost || !elegivel) return;
  frear(v);
  if (!ativa && v->pronto && v->nAudio > 0 && v->dur > 0) bom = *v;
  // Voltou a andar: a falha passou, e a proxima comeca do zero no ponto dela.
  if (falhaDesde && v->pos > falhaPos + 0.5) falhaDesde = 0;
  descobrirServico();
  if (ativa && relogioPediu) {
    int e = qm_relogio_pronto(&p, &corr);
    if (e) { relogioPediu = 0; if (e == 1) corrMs = (int)lround(corr * 1000); }
  }
  if (prep == PREP_FRIA) {
    int e = abrirFria(QP_C_PREVENTIVA);
    if (e < 0) { prep = PREP_NAO; recusou = 1; (void)qp_menor_falhou(&qp, v->agoraMs); qualRegistrar("troca largada: sem relogio"); }
    return;
  }
  if (falhaDesde) return;   // quem decide agora e qa_falha_real
  // Pronta e no ponto: troca neste quadro, sem esperar o segundo.
  if (v->agoraMs - amostrou < 1000 && !(prepPronto && v->pos >= prepAlvo)) return;
  amostrou = v->agoraMs;
  a = amostra();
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
      else comecarFria(v->pos);
      break;
    case QP_OUTRA_FONTE: leveEm = v->agoraMs; break;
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
  if (!falhaDesde) {
    falhaDesde = vis.agoraMs ? vis.agoraMs : 1; prepAlvo = falhaPos = vis.pos; relogioPediu = 0;
  }
  // So se pergunta de novo quando a pronta nao cabe: vale esperar um pouco.
  if (!relogioPediu) {
    if (!mesmaQualidade && vis.internet != 0 && qm_outra_procurando() && vis.agoraMs - falhaDesde < QA_ESPERA_OUTRA_MS) return 1;
    qm_outra_usar(1);
  }
  cand = candidato();
  if (cand == QM_PRONTA && recusar()) cand = QM_RECUSADA;   // a mesma regra de quando se pergunta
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

int qa_rede_lenta(void) {
  QpAmostra a;
  if (!temHost || !elegivel || recusou || ativa) return 0;
  if (!lentaVista || vis.agoraMs - lentaVista > 5000) lentaDesde = vis.agoraMs;
  lentaVista = vis.agoraMs;
  if (prep) return 1;   // a preventiva ja esta trocando
  if (vis.agoraMs - lentaDesde > QA_ESPERA_LENTA_MS || recusar()) return 0;
  a = amostra(); a.prazoMs = (int)(QA_ESPERA_LENTA_MS - (vis.agoraMs - lentaDesde));
  switch (qp_rede_lenta(&qp, &a)) {
    case QP_PEDIR: pedir(); return !recusou;
    case QP_NADA: return 1;
    case QP_DESCER: comecarFria(vis.pos); return prep == PREP_FRIA;
    default: return 0;
  }
}

int qa_quer_fonte_leve(void) {
  int quer = leveEm && vis.agoraMs - leveEm < 2000;
  leveEm = 0;
  return quer;
}
int qa_fonte_leve(int falha, int *tetoKbps, int *surround) {
  if (!temHost || !elegivel || !vis.permitido || vis.internet == 0 || qp.vazao <= 0) return 0;
  if (qp.modo < (falha ? QP_SO_FALHA : QP_PREVENTIVA) || (ativa && !falha)) return 0;
  // A troca da mesma fonte ja comecou, ou a pronta nao custa o 5.1: ela vem antes.
  if (prep || (falha && candidato() == QM_PRONTA && !recusar() && !perdeSurround())) return 0;
  // A rede sustenta o que toca: o defeito e da fonte, e a ordem de sempre resolve.
  if (qp.vazao >= (ativa ? ver.kbps : ped.kbps)) return 0;
  // A media demora a ver a queda (TCL, 02/01/2027: 8,4 com a rede ja em 6, e a
  // fonte de 6,5 travou). Vale a ultima medida, sem deixar um soluco mandar.
  double rede = qp.vazao;
  if (vis.vazaoKbps > 0 && vis.vazaoKbps < rede) rede = vis.vazaoKbps > rede / 2 ? vis.vazaoKbps : rede / 2;
  *tetoKbps = (int)(rede / 1.3);   // a mesma folga da versao menor
  *surround = temSurround();
  return *tetoKbps > 0;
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

static void largarPreparo(void) {
  if (!prep) return;
  largar();
  if (qp.fase == QP_DESCENDO) qp.fase = QP_ORIGINAL; else if (qp.fase == QP_SUBINDO) qp.fase = QP_MENOR;
}
// A conversao recomeca em `alvo`. Devolve o tempo no player.
static int reancorar(double alvo) {
  int t = qm_ponto(alvo, ver.dur);
  (void)qm_endereco(&ver, t, urlMenor, sizeof urlMenor);
  corrMs = t * 1000;
  zerarConversao();
  return alvo > t ? (int)lround((alvo - t) * 1000) : 0;
}

// O original mudou de ponto com uma troca em curso: a direta segue de la (a
// decisao ja foi tomada); a aquecida e a espera da falha recomecam.
static void mudarPonto(double alvo) {
  vis.pos = alvo; falhaDesde = lentaVista = 0;   // e o prazo da rede lenta
  if (prep == PREP_FRIA) comecarFria(alvo); else largarPreparo();
}

int qa_buscou(double alvo) {
  int ms;
  if (!ativa) { mudarPonto(alvo); return 0; }
  largarPreparo();
  if (!ver.deslocavel) { relogioPediu = qm_relogio(alvo); return 0; }
  // Dentro do que ja foi convertido a busca e a de sempre. Antes do ponto a
  // playlist nao tem nada, e alem da borda os trechos viriam pela metade.
  if (qm_ponto(alvo, ver.dur) * 1000 == corrMs) return 0;
  if (alvo * 1000 >= corrMs && alvo * 1000 - corrMs <= (double)convMs + QA_ADIANTE_MS) return 0;
  ms = reancorar(alvo);
  qualRegistrar("busca na versao menor: a conversao recomeca em %d s", corrMs / 1000);
  trocas++;   // a fonte ja tocava: prazo novo de abertura
  host.abrir(ms, alvo, 0, -1, -1);
  return 1;
}

void qa_reconectar(double alvo) {
  if (!ativa) return;
  largarPreparo();
  if (ver.deslocavel) (void)reancorar(alvo);
  else if (alvo > 0) relogioPediu = qm_relogio(alvo);
}
#endif
