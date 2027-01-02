#include "qualpolitica.h"
#include <string.h>

void qp_zerar(Qp *q, QpModo modo) {
  memset(q, 0, sizeof *q);
  q->modo = modo;
  q->vazao = -1;
}

PlayMotivo qp_causa_motivo(QpCausa c) {
  switch (c) {
    case QP_C_FALHA:        return PM_ADAPT_FALHA;
    case QP_C_PREVENTIVA:   return PM_ADAPT_PREVENTIVA;
    case QP_C_ESTAVEL:
    case QP_C_MENOR_FALHOU: return PM_ADAPT_VOLTA;
    default:                return PM_NENHUM;
  }
}
const char *qp_causa_nome(QpCausa c) {
  return c == QP_C_NENHUMA ? "nenhuma" : playmotivo_evento(qp_causa_motivo(c));
}

static void medirDeNovo(Qp *q) { q->vazao = -1; q->deficitMs = 0; q->nHist = 0; q->travouEm = 0; }

static void entrarMenor(Qp *q, QpCausa causa, uint64_t agora) {
  q->fase = QP_MENOR; q->causa = causa;
  q->trocas++; q->descidas++;
  q->ultimaTroca = q->faseEm = agora;
  q->esperaVolta = q->descidas > 1 ? QP_VOLTA_MS * 2 : QP_VOLTA_MS;
  q->sondaIntervalo = QP_SONDA_MS;
  q->sondouEm = 0; q->sondasPedidas = q->sondasBoas = 0;
  medirDeNovo(q);
}
static void entrarOriginal(Qp *q, uint64_t agora) {
  q->fase = QP_ORIGINAL; q->causa = QP_C_NENHUMA;
  q->ultimaTroca = q->faseEm = agora;
  medirDeNovo(q);
}

static int podeDescer(const Qp *q) { return !q->bloqueada && q->trocas < QP_TROCAS_MAX; }

QpAcao qp_falha_real(Qp *q, const QpFalha *f) {
  if (q->modo < QP_SO_FALHA || q->fase == QP_MENOR || q->fase == QP_SUBINDO) return QP_DESISTIR;
  if (!podeDescer(q) || f->mesmaQualidade || f->internet == 0 || f->candidato < 0) return QP_DESISTIR;
  if (f->travadoMs > 0 && f->travadoMs < QP_TRAVADA_MS) return QP_NADA;
  if (f->candidato == 0) return QP_PEDIR;
  if (f->candidato == 1) return QP_NADA;
  // O provedor respondeu agora: a internet esta provada.
  entrarMenor(q, QP_C_FALHA, f->agoraMs);
  return QP_DESCER;
}

// A menor tambem precisa caber, com folga.
static int cabe(const Qp *q, const QpAmostra *a) {
  return a->kbpsMenor > 0 && (q->vazao <= 0 || q->vazao >= a->kbpsMenor * 1.3);
}

QpAcao qp_rede_lenta(Qp *q, const QpAmostra *a) {
  uint64_t passou = a->agoraMs - q->ultimaTroca;
  int falta = q->ultimaTroca && passou < QP_ENTRE_TROCAS_MS ? (int)(QP_ENTRE_TROCAS_MS - passou) : 0;
  if (q->modo < QP_PREVENTIVA || q->fase == QP_MENOR || q->fase == QP_SUBINDO) return QP_DESISTIR;
  if (q->fase == QP_DESCENDO) return QP_NADA;
  if (!podeDescer(q) || a->internet == 0 || a->candidato < 0) return QP_DESISTIR;
  if (a->restanteS >= 0 && a->restanteS < QP_FIM_S) return QP_DESISTIR;
  // Cedo demais para outra troca: espera, mas so se o intervalo acaba a tempo.
  if (falta > a->prazoMs) return QP_DESISTIR;
  if (a->candidato == 0) return QP_PEDIR;
  if (a->candidato == 1) return QP_NADA;
  if (!cabe(q, a)) return a->podeMenor ? QP_PEDIR : a->buscaMenor ? QP_NADA : QP_DESISTIR;
  if (falta || a->reservaMs < 0 || a->reservaMs >= QP_RESERVA_FRIA_MS) return QP_NADA;
  entrarMenor(q, QP_C_PREVENTIVA, a->agoraMs);
  return QP_DESCER;
}

// Reserva de agora menos a de alguns segundos atras.
static int tendencia(Qp *q, int reserva) {
  int n = (int)(sizeof q->hist / sizeof *q->hist), d;
  if (q->nHist == n) { memmove(q->hist, q->hist + 1, sizeof q->hist - sizeof *q->hist); q->nHist--; }
  q->hist[q->nHist++] = reserva;
  d = reserva - q->hist[0];
  return q->nHist < 3 ? 0 : d;
}

static QpAcao largarPreparo(Qp *q, uint64_t agora, QpFase volta) {
  q->fase = volta;
  q->ultimaTroca = agora;
  q->sondasBoas = 0;
  if (++q->falhasPreparo >= 2) q->bloqueada = 1;
  medirDeNovo(q);
  return QP_DESISTIR;
}

// Caso (b): so entra aqui com o modo preventivo.
static QpAcao passoOriginal(Qp *q, const QpAmostra *a, int dt, QpCausa *causa) {
  int queda, em_deficit, travou;
  double vazio;
  if (q->modo < QP_PREVENTIVA || a->kbps <= 0 || a->reservaMs < 0) return QP_NADA;
  queda = tendencia(q, a->reservaMs) < 0;
  // Quase nada chegando parece internet fora: so conta com ela confirmada.
  if (a->vazaoKbps >= 0 && a->vazaoKbps * 20 < a->kbps && a->internet != 1) return QP_NADA;
  if (a->vazaoKbps >= 0) q->vazao = q->vazao < 0 ? a->vazaoKbps : q->vazao * 0.7 + a->vazaoKbps * 0.3;
  if (q->vazao < 0) return QP_NADA;
  // "Trava 8 s, toca 3 s": parada, a reserva enche, e isso nao e melhora (TCL,
  // 02/01/2027: o deficit zerava a cada parada e o filme nunca descia).
  if (a->esperando) q->travouEm = a->agoraMs;
  travou = q->travouEm && a->agoraMs - q->travouEm < QP_TRAVOU_MS;
  em_deficit = (queda || travou) && q->vazao < a->kbps * 0.95;
  if (em_deficit) q->deficitMs += dt;
  else { q->deficitMs -= 2 * dt; if (q->deficitMs < 0) q->deficitMs = 0; }
  if (!em_deficit || q->deficitMs < QP_DEFICIT_PEDIR_MS) return QP_NADA;
  vazio = a->reservaMs * (double)a->kbps / (a->kbps - q->vazao);
  if (vazio >= QP_VAZIO_MS || (a->restanteS >= 0 && a->restanteS < QP_FIM_S)) return QP_NADA;
  // O provedor nao converte, a menor perderia o 5.1 ou nem ela cabe. Trocar de
  // fonte interrompe a atual: so quando a reserva ja nao segura.
  if (!podeDescer(q) || a->candidato < 0 || (a->candidato == 2 && !cabe(q, a) && !a->podeMenor && !a->buscaMenor))
    return q->deficitMs >= QP_DEFICIT_URGENTE_MS && a->reservaMs < QP_RESERVA_OUTRA_MS &&
           (!q->ultimaTroca || a->agoraMs - q->ultimaTroca >= QP_ENTRE_TROCAS_MS) ? QP_OUTRA_FONTE : QP_NADA;
  if (a->candidato == 0) return QP_PEDIR;
  // A rede caiu mais depois da pergunta (TCL, 02/01/2027: a de 12 Mb/s ficou
  // pronta, a rede foi a 14 e o filme de 29 seguiu travando).
  if (a->candidato == 2 && !cabe(q, a)) return a->podeMenor ? QP_PEDIR : QP_NADA;
  if (a->candidato != 2 || a->reservaMs > QP_RESERVA_ALTA_MS + a->demoraMs) return QP_NADA;
  // Urgente tambem quando a reserva esta para ficar curta demais para aquecer:
  // num filme de 22 Mb/s a TCL so guarda 22 s.
  if (q->deficitMs < (vazio < QP_URGENTE_MS + a->demoraMs / 2 ||
                      (a->demoraMs && a->reservaMs < QP_RESERVA_MINIMA_MS + a->demoraMs + QP_URGENTE_FOLGA_MS)
                        ? QP_DEFICIT_URGENTE_MS : QP_DEFICIT_PREPARAR_MS)) return QP_NADA;
  if (q->ultimaTroca && a->agoraMs - q->ultimaTroca < QP_ENTRE_TROCAS_MS) return QP_NADA;
  if (a->reservaMs < QP_RESERVA_FRIA_MS) {
    entrarMenor(q, QP_C_PREVENTIVA, a->agoraMs);
    *causa = QP_C_PREVENTIVA;
    return QP_DESCER;
  }
  // Sem reserva para esperar a conversao, aquecer so gastaria o que resta (TCL,
  // 02/01/2027: com 8 s, largou). Toca ate QP_RESERVA_FRIA_MS e troca direto.
  if (a->reservaMs < QP_RESERVA_MINIMA_MS + a->demoraMs * 3 / 4) return QP_NADA;
  q->fase = QP_DESCENDO; q->faseEm = a->agoraMs;
  return QP_PREPARAR;
}

static QpAcao passoMenor(Qp *q, const QpAmostra *a) {
  if (q->bloqueada || q->trocas >= QP_TROCAS_MAX || a->kbps <= 0) return QP_NADA;
  if (a->agoraMs - q->ultimaTroca < (uint64_t)q->esperaVolta) return QP_NADA;
  if (a->restanteS >= 0 && a->restanteS < QP_FIM_S) return QP_NADA;
  if (a->sondas != q->sondasVistas) {
    q->sondasVistas = a->sondas;
    if (a->sondaKbps >= a->kbps * 1.5) q->sondasBoas++;
    else {
      q->sondasBoas = 0;
      q->sondaIntervalo = q->sondaIntervalo * 2 > QP_SONDA_TETO_MS ? QP_SONDA_TETO_MS : q->sondaIntervalo * 2;
    }
  }
  if (a->reservaMs < (a->reservaTetoMs > 0 && a->reservaTetoMs < QP_VOLTA_RESERVA_MS ? a->reservaTetoMs : QP_VOLTA_RESERVA_MS))
    return QP_NADA;
  if (q->sondasBoas >= QP_SONDAS_BOAS) {
    q->fase = QP_SUBINDO; q->faseEm = a->agoraMs;
    return QP_PREPARAR_VOLTA;
  }
  if (q->sondasPedidas >= QP_SONDAS_MAX || (q->sondouEm && a->agoraMs - q->sondouEm < (uint64_t)q->sondaIntervalo))
    return QP_NADA;
  q->sondouEm = a->agoraMs; q->sondasPedidas++;
  return QP_SONDAR;
}

QpAcao qp_passo(Qp *q, const QpAmostra *a, QpCausa *causa) {
  QpCausa sem;
  int dt = q->ultimo && a->agoraMs > q->ultimo ? (int)(a->agoraMs - q->ultimo) : 0;
  if (!causa) causa = &sem;
  *causa = QP_C_NENHUMA;
  q->ultimo = a->agoraMs;
  if (dt > 2000) dt = 2000;   // app parado nao vira deficit
  if (q->modo == QP_DESLIGADA) return QP_NADA;
  if (a->internet == 0) {
    int emCurso = q->fase == QP_DESCENDO || q->fase == QP_SUBINDO;
    if (emCurso) q->fase = q->fase == QP_DESCENDO ? QP_ORIGINAL : QP_MENOR;
    q->sondasBoas = 0;
    medirDeNovo(q);
    return emCurso ? QP_DESISTIR : QP_NADA;
  }
  if (!a->tocando) return QP_NADA;
  switch (q->fase) {
    case QP_ORIGINAL: return passoOriginal(q, a, dt, causa);
    case QP_MENOR:    return passoMenor(q, a);
    case QP_DESCENDO:
      if (a->preparo == 2 && a->noPonto) {
        entrarMenor(q, QP_C_PREVENTIVA, a->agoraMs);
        *causa = QP_C_PREVENTIVA;
        return QP_DESCER;
      }
      if (a->preparo < 0 || (a->reservaMs >= 0 && a->reservaMs < QP_RESERVA_MINIMA_MS))
        return largarPreparo(q, a->agoraMs, QP_ORIGINAL);
      return QP_NADA;
    case QP_SUBINDO:
      if (a->preparo == 2 && a->noPonto) {
        q->trocas++;
        entrarOriginal(q, a->agoraMs);
        *causa = QP_C_ESTAVEL;
        return QP_SUBIR;
      }
      if (a->preparo < 0 || (a->reservaMs >= 0 && a->reservaMs < QP_RESERVA_MINIMA_MS))
        return largarPreparo(q, a->agoraMs, QP_MENOR);
      return QP_NADA;
  }
  return QP_NADA;
}

QpAcao qp_menor_falhou(Qp *q, uint64_t agoraMs) {
  if (q->fase != QP_MENOR && q->fase != QP_SUBINDO) return QP_NADA;
  q->bloqueada = 1;
  entrarOriginal(q, agoraMs);
  return QP_SUBIR;
}
