// QUALIDADE ADAPTAVEL, A DECISAO (prototipo, desligado por padrao).
//
// So a decisao: sem rede, sem player e sem relogio proprio, para o teste
// (tests/qualpolitica.sh). Quem busca a versao menor e qualmenor.c; quem liga
// as duas ao player e qualadapt.c.
//
// DOIS CASOS SEPARADOS, porque a regra do produto trata cada um de um jeito:
//   (a) qp_falha_real: a fonte JA falhou, ou ficou travada mais de 30 s com
//       internet, e nao ha outra de mesma qualidade. A regra de hoje permite
//       descer. Vale nos modos QP_SO_FALHA e QP_PREVENTIVA.
//   (b) qp_passo na versao original: a rede nao sustenta a fonte e a versao
//       menor entra ANTES da travada. A regra de hoje nao permite. Vale so em
//       QP_PREVENTIVA.
// A volta ao original e comum aos dois: nunca baixa a qualidade.
//
// Falta de internet nunca e motivo para descer: a versao menor tambem nao
// abriria.
#ifndef NV_QUALPOLITICA_H
#define NV_QUALPOLITICA_H
#include <stdint.h>
#include "playmotivo.h"

typedef enum { QP_DESLIGADA = 0, QP_SO_FALHA = 1, QP_PREVENTIVA = 2 } QpModo;
typedef enum {
  QP_NADA = 0,
  QP_PEDIR,            // procurar a versao menor no provedor
  QP_PREPARAR,         // aquecer a versao menor enquanto ha reserva
  QP_DESCER,           // trocar agora
  QP_SONDAR,           // medir o original, tocando a menor
  QP_PREPARAR_VOLTA,   // aquecer o original
  QP_SUBIR,            // voltar ao original agora
  QP_DESISTIR,         // largar o que estava em curso; o player segue como esta
  QP_OUTRA_FONTE       // nao ha versao menor que sirva: vale outra fonte que caiba na rede
} QpAcao;
typedef enum { QP_C_NENHUMA = 0, QP_C_FALHA, QP_C_PREVENTIVA, QP_C_ESTAVEL, QP_C_MENOR_FALHOU } QpCausa;
typedef enum { QP_ORIGINAL = 0, QP_DESCENDO, QP_MENOR, QP_SUBINDO } QpFase;

#define QP_DEFICIT_PEDIR_MS     5000   // deficit seguido antes de perguntar ao provedor
#define QP_DEFICIT_PREPARAR_MS 20000   // e antes de aquecer a menor
#define QP_DEFICIT_URGENTE_MS  10000   // o mesmo, se a reserva acaba em QP_URGENTE_MS
#define QP_URGENTE_MS          12000
#define QP_URGENTE_FOLGA_MS     4000   // idem, a esta distancia de nao dar mais para aquecer
#define QP_VAZIO_MS            90000   // so se a reserva acabaria antes disto
#define QP_RESERVA_ALTA_MS     14000   // acima disto ainda da para esperar
#define QP_RESERVA_FRIA_MS      6000   // abaixo disto nao cabe aquecer: troca direta
#define QP_RESERVA_OUTRA_MS   12000   // outra fonte: o filme segue enquanto ela e conferida
#define QP_RESERVA_MINIMA_MS    3000   // aquecendo, larga aqui se nao ficou pronta
#define QP_ENTRE_TROCAS_MS     60000
#define QP_TROCAS_MAX              3   // desce, volta, desce; depois fica
#define QP_VOLTA_MS           120000   // minimo na menor; dobra a cada descida
#define QP_VOLTA_RESERVA_MS    20000
#define QP_SONDA_MS            30000
#define QP_SONDA_TETO_MS      240000
#define QP_SONDAS_BOAS             3
#define QP_SONDAS_MAX             12
#define QP_FIM_S                 180   // perto do fim nao troca mais
#define QP_TRAVOU_MS           15000   // depois de uma parada por falta de rede, a reserva subir nao e melhora
#define QP_TRAVADA_MS          30000   // a mesma travada longa de app.c

// Uma amostra por segundo.
typedef struct {
  uint64_t agoraMs;
  int tocando;      // 0 = parado pela pessoa: nada conta
  int esperando;    // a imagem parou esperando a rede
  int vazaoKbps;    // -1 = nao mediu (reserva cheia nao baixa)
  int reservaMs;    // -1 = nao sabe
  int kbps;         // da fonte original; 0 = nao sabe
  int kbpsMenor;    // 0 = nao sabe
  int podeMenor;    // vale perguntar por uma ainda menor que a pronta
  int buscaMenor;   // essa pergunta esta em curso; a pronta continua valendo
  int prazoMs;      // qp_rede_lenta: quanto quem chama ainda espera antes de ir para outra fonte
  int demoraMs;     // quanto a menor leva para sair a mais que o comum (a conversao comeca do zero)
  int internet;     // 1 confirmada, 0 caiu, -1 nao sabe
  int reservaTetoMs; // a menor nao passa disto de proposito; 0 = sem teto
  int restanteS;    // -1 = nao sabe
  int candidato;    // 0 nao pedido, 1 procurando, 2 pronto, -1 recusado
  int preparo;      // 0 nada, 1 aquecendo, 2 pronto, -1 falhou
  int noPonto;      // a imagem chegou ao ponto aquecido
  int sondas;       // quantas sondas terminaram
  int sondaKbps;    // resultado da ultima; <= 0 = falhou
} QpAmostra;

typedef struct {
  uint64_t agoraMs;
  int travadoMs;       // 0 = erro do player; senao, a travada com internet
  int internet;        // como em QpAmostra
  int mesmaQualidade;  // 1 = ha outra saida sem perder qualidade: ela vence
  int candidato;
} QpFalha;

typedef struct {
  QpModo modo;
  QpFase fase;
  QpCausa causa;             // da versao menor em cena
  int trocas, descidas, bloqueada, falhasPreparo;
  double vazao;              // media movel; < 0 = nenhuma
  int deficitMs;
  int hist[6], nHist;        // reserva dos ultimos segundos
  uint64_t ultimo, travouEm, ultimaTroca, sondouEm, faseEm;
  int esperaVolta, sondaIntervalo, sondasPedidas, sondasVistas, sondasBoas;
} Qp;

void   qp_zerar(Qp *q, QpModo modo);
// O player avisou rede lenta com o filme ainda andando: nao e falha. QP_DESCER
// troca direto; QP_NADA deixa a preventiva aquecer; QP_DESISTIR = nao e aqui.
QpAcao qp_rede_lenta(Qp *q, const QpAmostra *a);
// Caso (a). Chamar enquanto a falha durar: PEDIR, NADA (esperando a resposta),
// DESCER, ou DESISTIR (a regra de sempre segue).
QpAcao qp_falha_real(Qp *q, const QpFalha *f);
// Caso (b) e a volta. *causa so vale com DESCER e SUBIR.
QpAcao qp_passo(Qp *q, const QpAmostra *a, QpCausa *causa);
// A versao menor deu erro com internet: volta ao original, fora do limite de
// trocas, e nao desce mais nesta sessao.
QpAcao qp_menor_falhou(Qp *q, uint64_t agoraMs);
// O motivo no registro: adaptavel_apos_falha (a), adaptavel_preventiva (b) ou
// adaptavel_volta (de volta ao original).
PlayMotivo qp_causa_motivo(QpCausa c);   // o mesmo nome vai ao registro do Play
const char *qp_causa_nome(QpCausa c);
#endif
