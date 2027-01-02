// A decisao da qualidade adaptavel sobre redes simuladas, segundo a segundo.
// Deterministico: sem relogio, sem rede, sem aparelho.
#include "qualpolitica.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

#define KBPS 20000
#define KBPS_MENOR 5000
static int RESERVA_TETO = 50000;   // ms

typedef struct { int kbps, internet, menor; } Rede;   // menor: vazao do servidor da versao menor; 0 = a mesma
typedef Rede (*Cena)(int s);

static unsigned sorteio;
static int azar(int n) { sorteio = sorteio * 1103515245u + 12345u; return (int)((sorteio >> 16) % (unsigned)n); }

static Rede boa(int s)        { (void)s; return (Rede){ 60000, 1 }; }
static Rede fraca(int s)      { return (Rede){ s < 60 ? 60000 : 12000, 1 }; }
static Rede oscila(int s)     { return (Rede){ (s / 20) % 2 ? 8000 : 45000, 1 }; }
static Rede oscilaLonga(int s){ return (Rede){ (s / 240) % 2 ? 9000 : 70000, 1 }; }
static Rede quedas(int s)     { return (Rede){ s % 90 < 8 ? 3000 : 60000, 1 }; }
static Rede semNet(int s)     { return s >= 120 && s < 240 ? (Rede){ 0, 0 } : (Rede){ 60000, 1 }; }
// Os primeiros segundos da queda, antes de o detector dizer que caiu.
static Rede semNetSurda(int s){ return s >= 120 && s < 240 ? (Rede){ 0, s < 160 ? -1 : 0 } : (Rede){ 60000, 1 }; }
static Rede lentaVolta(int s) { return (Rede){ s >= 60 && s < 400 ? 11000 : 80000, 1 }; }
static Rede morta(int s)      { return (Rede){ s < 60 ? 60000 : 0, 1, 40000 }; }   // origem parada, internet boa
static Rede mortaVolta(int s) { return (Rede){ s < 60 || s > 600 ? 60000 : 0, 1, 40000 }; }
static Rede minuscula(int s)  { return (Rede){ s < 60 ? 60000 : 4000, 1 }; }   // nem a menor cabe
static Rede ruido(int s)      { (void)s; return (Rede){ 14000 + azar(16000), 1 }; }   // media 22 Mb/s

typedef struct {
  int trocas, desceu, desceuFalha, subiu, travadoS, travadas, menorS, pedidos, sondas, desistiu, primeiraDescida;
  int frias;            // descidas sem aquecer
  int minutoTrocas;     // menor distancia entre duas trocas, s
} Res;

// Um player minimo: a reserva enche com a rede e esvazia tocando.
static int conversaoS;   // segundos ate a menor comecar a chegar
static Res rodar(Cena rede, QpModo modo, int dur, int prov) {
  Qp q; Res r; double reserva = 0, aquecido = 0;
  int preparoEm = 0, menor = 0, candidato = 0, candEm = 0, aquecendo = 0, ponto = 0, sondaEm = -1, sondas = 0, sondaK = 0, pos = 0;
  int parado = 1, travaDesde = 0, ultima = -1000, falhouS = 0;
  memset(&r, 0, sizeof r); r.primeiraDescida = -1; r.minutoTrocas = 100000;
  sorteio = 7; qp_zerar(&q, modo);
  for (int s = 1; s <= dur; s++) {
    Rede n = rede(s); int atual = menor ? KBPS_MENOR : KBPS, cheia, vazao, trocou = 0;
    QpAcao a; QpCausa c = QP_C_NENHUMA;
    int kMenor = n.menor ? n.menor : n.kbps, kAgora = menor ? kMenor : n.kbps;
    double chega = 1000.0 * kAgora / atual;
    // aquecendo, a conexao e do preparo
    cheia = reserva >= (menor && conversaoS ? 13000 : RESERVA_TETO);
    vazao = aquecendo || cheia ? -1 : kAgora;
    if (aquecendo && !menor && s - preparoEm <= conversaoS) ;
    else if (aquecendo) aquecido += menor ? 1000.0 * n.kbps / KBPS : 1000.0 * kMenor / KBPS_MENOR;
    else if (!cheia) { reserva += chega; if (reserva > RESERVA_TETO) reserva = RESERVA_TETO; }
    if (parado && reserva >= 5000) { parado = 0; travaDesde = 0; }
    if (!parado) {
      if (reserva >= 1000) { reserva -= 1000; pos++; }
      else { parado = 1; travaDesde = s; r.travadas++; }
    }
    if (parado && s > 5) r.travadoS++;
    if (menor) r.menorS++;
    if (candidato == 1 && s - candEm >= 3) candidato = !n.internet ? -1 : prov;
    if (sondaEm > 0 && s > sondaEm) { sondaEm = -1; sondas++; sondaK = n.kbps; }
    QpAmostra m = { .agoraMs = (uint64_t)s * 1000, .tocando = 1, .esperando = parado && s > 5, .vazaoKbps = vazao, .reservaMs = (int)reserva,
      .kbps = KBPS, .kbpsMenor = candidato == 2 ? KBPS_MENOR : 0, .internet = n.internet, .restanteS = dur - s,
      .demoraMs = candidato == 2 && conversaoS ? 12000 : 0, .reservaTetoMs = conversaoS ? 10000 : 0,
      .candidato = candidato, .preparo = !aquecendo ? 0 : aquecido >= 2500 ? 2 : 1, .noPonto = aquecendo && pos >= ponto,
      .sondas = sondas, .sondaKbps = sondaK };
    a = qp_passo(&q, &m, &c);
    // A travada longa: a regra de hoje, com internet.
    if (a == QP_NADA && parado && travaDesde && n.internet == 1) {
      falhouS++;
      if (falhouS >= 30) {
        QpFalha f = { .agoraMs = m.agoraMs, .travadoMs = falhouS * 1000, .internet = 1, .candidato = candidato };
        a = qp_falha_real(&q, &f); c = QP_C_FALHA;
        if (a == QP_DESISTIR) a = QP_NADA;   // a regra de sempre segue
      }
    } else if (!parado) falhouS = 0;
    switch (a) {
      case QP_PEDIR: assert(!candidato); candidato = 1; candEm = s; r.pedidos++; break;
      case QP_PREPARAR: case QP_PREPARAR_VOLTA:
        assert(a == QP_PREPARAR ? modo == QP_PREVENTIVA && !menor : menor);
        aquecendo = 1; aquecido = 0; preparoEm = s; ponto = pos + (int)(reserva / 1000) - 4; break;
      case QP_DESCER:
        assert(!menor && candidato == 2); assert(c == QP_C_FALHA || modo == QP_PREVENTIVA);
        menor = 1; r.desceu++; r.desceuFalha += c == QP_C_FALHA; r.frias += !aquecendo; trocou = 1;
        if (r.primeiraDescida < 0) r.primeiraDescida = s;
        reserva = aquecendo ? aquecido > 5000 ? 5000 : aquecido : 0; if (!aquecendo) parado = 1;
        aquecendo = 0; falhouS = 0; travaDesde = 0; break;
      case QP_SUBIR:
        assert(menor); menor = 0; r.subiu++; trocou = 1;
        reserva = aquecido > 5000 ? 5000 : aquecido; aquecendo = 0; break;
      case QP_SONDAR: assert(menor); sondaEm = s; r.sondas++; break;
      case QP_DESISTIR: aquecendo = 0; r.desistiu++; break;
      default: break;
    }
    if (trocou) { r.trocas++; if (s - ultima < r.minutoTrocas) r.minutoTrocas = s - ultima; ultima = s; }
  }
  return r;
}

static Res caso(const char *nome, Cena c, QpModo m, int prov) {
  Res r = rodar(c, m, 1800, prov);
  printf("%-22s modo %d  desceu %d (falha %d) em %4d s  voltou %d  travadas %2d (%3d s)  na menor %4d s  pedidos %d  sondas %d\n",
         nome, m, r.desceu, r.desceuFalha, r.primeiraDescida, r.subiu, r.travadas, r.travadoS, r.menorS, r.pedidos, r.sondas);
  assert(r.trocas <= QP_TROCAS_MAX);
  if (r.trocas > 1) assert(r.minutoTrocas >= 60);
  if (m == QP_DESLIGADA) assert(!r.trocas && !r.pedidos && !r.sondas && !r.desistiu);
  if (m == QP_SO_FALHA) assert(r.desceu == r.desceuFalha);
  return r;
}

static void falhaReal(void) {
  Qp q; QpFalha f = { .agoraMs = 1000, .internet = 1 };
  qp_zerar(&q, QP_DESLIGADA); assert(qp_falha_real(&q, &f) == QP_DESISTIR);
  qp_zerar(&q, QP_SO_FALHA);
  f.travadoMs = 29000; assert(qp_falha_real(&q, &f) == QP_NADA);
  f.travadoMs = 30000; assert(qp_falha_real(&q, &f) == QP_PEDIR);
  f.candidato = 1; assert(qp_falha_real(&q, &f) == QP_NADA);
  f.mesmaQualidade = 1; f.candidato = 2; assert(qp_falha_real(&q, &f) == QP_DESISTIR);
  f.mesmaQualidade = 0; f.internet = 0; assert(qp_falha_real(&q, &f) == QP_DESISTIR);
  f.internet = 1; f.candidato = -1; assert(qp_falha_real(&q, &f) == QP_DESISTIR);
  f.travadoMs = 0; f.candidato = 2; assert(qp_falha_real(&q, &f) == QP_DESCER && q.causa == QP_C_FALHA);
  // A menor tambem falhou: volta e nao desce mais.
  assert(qp_menor_falhou(&q, 5000) == QP_SUBIR && q.fase == QP_ORIGINAL);
  assert(qp_falha_real(&q, &f) == QP_DESISTIR);
  assert(qp_menor_falhou(&q, 6000) == QP_NADA);
}

// Pronta, mas a rede caiu mais e ela nao cabe: pede outra, se ainda vale pedir.
static void naoCabe(void) {
  for (int pode = 0; pode < 2; pode++) {
    Qp q; int pediu = 0, outra = 0;
    QpAmostra a = { .tocando = 1, .kbps = KBPS, .kbpsMenor = 9000, .podeMenor = pode, .internet = 1, .restanteS = 3000,
                    .candidato = 2, .vazaoKbps = 10000, .reservaMs = 26000 };
    qp_zerar(&q, QP_PREVENTIVA);
    for (int s = 1; s < 50; s++) {
      a.agoraMs = (uint64_t)s * 1000; a.reservaMs -= 500;
      QpAcao r = qp_passo(&q, &a, NULL);
      // Sem nenhuma que caiba, a saida e outra fonte, e so com a reserva no fim.
      assert(r == QP_NADA || (pode && r == QP_PEDIR) || (!pode && r == QP_OUTRA_FONTE && a.reservaMs < QP_RESERVA_OUTRA_MS));
      pediu += r == QP_PEDIR; outra += r == QP_OUTRA_FONTE;
    }
    assert(pode ? pediu > 0 && !outra : !pediu && outra > 0);
    assert(qp_rede_lenta(&q, &a) == (pode ? QP_PEDIR : QP_DESISTIR));
    a.podeMenor = 0; a.buscaMenor = 1; assert(qp_rede_lenta(&q, &a) == QP_NADA);   // a pergunta ja foi
  }
}

// Quem nao converte (ou perderia o 5.1): outra fonte, so na preventiva, com a
// rede abaixo do filme, a internet de pe e 60 s depois da ultima troca.
static int quantasOutras(QpModo modo, int kbps, int internet, uint64_t troca, int trocas) {
  Qp q; int outra = 0;
  QpAmostra a = { .tocando = 1, .kbps = KBPS, .internet = internet, .restanteS = 3000, .candidato = -1, .vazaoKbps = kbps, .reservaMs = 26000 };
  qp_zerar(&q, modo); q.ultimaTroca = troca; q.trocas = trocas;
  for (int s = 1; s < 50; s++) {
    a.agoraMs = (uint64_t)s * 1000; a.reservaMs -= 500;
    QpAcao r = qp_passo(&q, &a, NULL);
    assert(r == QP_NADA || r == QP_OUTRA_FONTE); outra += r == QP_OUTRA_FONTE;
    assert(q.fase == QP_ORIGINAL && q.trocas == trocas);
  }
  return outra;
}
static void outraFonte(void) {
  assert(quantasOutras(QP_PREVENTIVA, 10000, 1, 0, 0) > 0);
  assert(quantasOutras(QP_PREVENTIVA, 10000, 1, 0, QP_TROCAS_MAX) > 0);   // as trocas da mesma fonte acabaram
  assert(!quantasOutras(QP_PREVENTIVA, 10000, 1, 1000, 1));
  assert(!quantasOutras(QP_PREVENTIVA, KBPS * 2, 1, 0, 0));
  assert(!quantasOutras(QP_PREVENTIVA, 0, 0, 0, 0));
  assert(!quantasOutras(QP_SO_FALHA, 10000, 1, 0, 0) && !quantasOutras(QP_DESLIGADA, 10000, 1, 0, 0));
}

// Rede lenta depois de uma troca: espera o intervalo se ele acaba no prazo; senao, outra fonte ja.
static void lentaCedo(void) {
  Qp q; QpAmostra a = { .agoraMs = 100000, .tocando = 1, .kbps = KBPS, .kbpsMenor = KBPS_MENOR, .internet = 1,
                       .restanteS = 3000, .candidato = 2, .reservaMs = 2000, .prazoMs = 50000 };
  qp_zerar(&q, QP_PREVENTIVA); q.trocas = 2; q.ultimaTroca = 90000;
  assert(qp_rede_lenta(&q, &a) == QP_NADA && q.trocas == 2);
  a.prazoMs = 49999;   // faltam 50 s
  for (a.candidato = 0; a.candidato <= 2; a.candidato++) assert(qp_rede_lenta(&q, &a) == QP_DESISTIR);
  a.prazoMs = 50000; a.candidato = 0; assert(qp_rede_lenta(&q, &a) == QP_PEDIR);       // a pergunta ja pode ir
  a.candidato = -1; assert(qp_rede_lenta(&q, &a) == QP_DESISTIR);   // sem versao menor nao ha o que esperar
  a.candidato = 2; a.agoraMs = 90000 + QP_ENTRE_TROCAS_MS; a.prazoMs = 0;
  assert(qp_rede_lenta(&q, &a) == QP_DESCER && q.causa == QP_C_PREVENTIVA);
}

// O ciclo visto na TCL: trava 8 s (a reserva enche), toca 4 s. Devolve quando desceu.
static int cicloTravado(int avisa) {
  Qp q; QpAmostra a = { .tocando = 1, .kbps = KBPS, .kbpsMenor = KBPS_MENOR, .internet = 1, .restanteS = 3000,
                       .candidato = 2, .vazaoKbps = KBPS * 9 / 10, .demoraMs = 12000 };
  qp_zerar(&q, QP_PREVENTIVA);
  for (int s = 1; s < 300; s++) {
    int f = s % 12;
    a.agoraMs = (uint64_t)s * 1000; a.esperando = avisa && f < 8; a.reservaMs = f < 8 ? 500 + f * 500 : 4500 - (f - 7) * 1000;
    if (qp_passo(&q, &a, NULL) == QP_DESCER) return s;
  }
  return 0;
}

// Aquecendo e a internet cai: larga e fica no original.
static void cairAquecendo(void) {
  Qp q; QpAmostra a = { .tocando = 1, .kbps = KBPS, .kbpsMenor = KBPS_MENOR, .internet = 1, .restanteS = 3000,
                       .candidato = 2, .vazaoKbps = 10000, .reservaMs = 26000 };
  int s; QpAcao r = QP_NADA;
  qp_zerar(&q, QP_PREVENTIVA);
  for (s = 1; s < 60 && r != QP_PREPARAR; s++) { a.agoraMs = (uint64_t)s * 1000; a.reservaMs -= 500; r = qp_passo(&q, &a, NULL); }
  assert(r == QP_PREPARAR);
  a.agoraMs += 1000; a.preparo = 1; a.internet = 0; assert(qp_passo(&q, &a, NULL) == QP_DESISTIR && q.fase == QP_ORIGINAL);
  a.agoraMs += 1000; assert(qp_passo(&q, &a, NULL) == QP_NADA && !q.trocas);
}

int main(void) {
  Res r, z;
  setvbuf(stdout, NULL, _IONBF, 0);
  falhaReal(); lentaCedo(); naoCabe(); outraFonte(); assert(!cicloTravado(0) && cicloTravado(1) > 0 && cicloTravado(1) <= 15); cairAquecendo();
  assert(!strcmp(qp_causa_nome(QP_C_FALHA), "adaptavel_apos_falha"));
  assert(!strcmp(qp_causa_nome(QP_C_PREVENTIVA), "adaptavel_preventiva"));
  assert(!strcmp(qp_causa_nome(QP_C_ESTAVEL), "adaptavel_volta") && !strcmp(qp_causa_nome(QP_C_MENOR_FALHOU), "adaptavel_volta"));
  for (int m = 0; m < 3; m++) {
    r = caso("boa", boa, m, 2); assert(!r.trocas && !r.pedidos && !r.travadas);
    r = caso("quedas curtas", quedas, m, 2); assert(!r.trocas && !r.travadas);
    r = caso("sem internet", semNet, m, 2); assert(!r.trocas && !r.pedidos);
    r = caso("sem internet, demora", semNetSurda, m, 2); assert(!r.trocas && !r.pedidos);
    r = caso("nem a menor cabe", minuscula, m, 2); assert(m == 2 ? !r.desceu || r.desceuFalha : r.desceu == r.desceuFalha);
  }
  z = caso("deficit constante", fraca, 0, 2); r = caso("deficit constante", fraca, 1, 2); assert(!r.desceu);
  r = caso("deficit constante", fraca, 2, 2); assert(r.desceu == 1 && !r.subiu && !r.travadas && z.travadoS > 0);
  // A conversao leva 8 s: comeca mais cedo e ainda entra antes da travada.
  conversaoS = 8;
  r = caso("deficit, conversao", fraca, 2, 2); assert(r.desceu == 1 && !r.desistiu && !r.travadas);
  r = caso("volta, conversao", lentaVolta, 2, 2); assert(r.desceu == 1 && r.subiu == 1 && !r.travadas);
  // A primeira queda chega com a reserva pela metade. Esperar para ver se passa
  // custaria a chance de aquecer: desce uma vez, sem corte, e nao fica trocando.
  r = caso("oscila 20 s, conversao", oscila, 2, 2); assert(r.trocas <= 1 && !r.frias && !r.travadas);
  r = caso("quedas, conversao", quedas, 2, 2); assert(!r.trocas && !r.travadas);
  r = caso("ruido, conversao", ruido, 2, 2); assert(!r.trocas);
  // Arquivo pesado: a TCL so guarda 22 s de um filme de 22 Mb/s.
  RESERVA_TETO = 22000;
  r = caso("deficit, reserva curta", fraca, 2, 2); assert(r.desceu == 1 && !r.frias && !r.desistiu && !r.travadas);
  r = caso("volta, reserva curta", lentaVolta, 2, 2); assert(r.desceu == 1 && r.subiu == 1 && !r.frias && !r.travadas);
  r = caso("quedas, reserva curta", quedas, 2, 2); assert(!r.trocas && !r.travadas);
  r = caso("ruido, reserva curta", ruido, 2, 2); assert(!r.trocas);
  r = caso("oscila, reserva curta", oscila, 2, 2); assert(r.trocas <= 1 && !r.frias && !r.travadas);
  // Nem isso: com 12 s aquecer nao cabe. Troca direta, sem gastar a reserva antes.
  RESERVA_TETO = 12000;
  r = caso("deficit, sem reserva", fraca, 2, 2); assert(r.desceu == 1 && r.frias == 1 && !r.desistiu);
  RESERVA_TETO = 50000;
  conversaoS = 0;
  z = caso("oscila 20 s", oscila, 0, 2); r = caso("oscila 20 s", oscila, 2, 2); assert(!r.trocas && !z.travadas);
  z = caso("oscila 240 s", oscilaLonga, 0, 2); r = caso("oscila 240 s", oscilaLonga, 2, 2); assert(r.travadoS < z.travadoS && r.trocas <= 3);
  z = caso("origem lenta e volta", lentaVolta, 0, 2); r = caso("origem lenta e volta", lentaVolta, 2, 2);
  assert(r.desceu == 1 && r.subiu == 1 && !r.travadas && z.travadas);
  caso("ruido", ruido, 0, 2); r = caso("ruido", ruido, 2, 2); assert(!r.trocas);
  r = caso("origem morta", morta, 0, 2); assert(!r.desceu);
  r = caso("origem morta", morta, 1, 2); assert(r.desceu >= 1 && r.desceuFalha == r.desceu);
  assert(r.travadoS < 60);
  r = caso("origem morta", morta, 2, 2); assert(r.desceu == 1);
  r = caso("origem morta e volta", mortaVolta, 1, 2); assert(r.desceuFalha == 1 && r.subiu == 1 && r.travadas == 1);
  // O provedor recusou: nada muda.
  r = caso("provedor recusa", fraca, 2, -1); assert(!r.trocas && r.pedidos == 1);
  puts("qualpolitica: ok");
  return 0;
}
