// O MESMO MOVIMENTO EM QUALQUER TAXA DE ATUALIZACAO.
//
// A curva de referencia e a de 60 Hz, a que o dono aprovou. O teste prende duas
// coisas: a 60 Hz a mola de producao repete a conta antiga (copiada aqui), e a
// 24, 30, 50, 120 Hz e com quadros irregulares a posicao cai sobre essa mesma
// curva no mesmo instante, tambem quando o controle inverte depressa.
//
// A referencia entre os instantes de 60 Hz nao usa a formula de producao: e a
// exponencial da matriz do passo de 1/240 s, por series, em double.
//
// Sem SDL e sem janela. -DCADENCIA_BASE compila contra os cabecalhos antigos.
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "movimento.h"
#include "motion_nuvio.h"

int ajustes_animacoes_reduzidas(void) { return 0; }

static int falhas;
#define CHECK(c, ...) do { if (!(c)) { printf("FALHA: " __VA_ARGS__); printf("\n"); falhas++; } } while (0)
#define PX 600.0           // o percurso
#define TOL_PX 0.10        // desvio aceito da curva, em 600 px
#define TOL60_PX 0.02      // idem contra a conta antiga, a 60 Hz

// ------------------------------------------------------------- relogios ----
enum { HZ24, HZ30, HZ50, HZ60, HZ120, IRREGULAR, RELOGIOS };
static const char *const NOME[RELOGIOS] = { "24", "30", "50", "60", "120", "irregular" };
static double quadroDt(int r, int n) {
  static const double hz[] = { 24, 30, 50, 60, 120 };
  static const double ir[] = { 16.7, 33.4, 12.1, 21.3, 8.3, 45.0, 16.6, 7.0, 41.7, 19.9 };
  return r < IRREGULAR ? 1.0 / hz[r] : ir[n % 10] / 1000.0;
}
// Os roteiros: em que instante (s) o alvo muda. A tecla vale no primeiro quadro
// depois dela, como no app.
typedef struct { const char *nome; double cada; int trocas; } Roteiro;
static const Roteiro ROT[] = {
  { "ida", 9.0, 0 }, { "volta aos 125 ms", 0.125, 1 }, { "inversoes a cada 70 ms", 0.070, 9 },
};
#define N_ROT ((int)(sizeof ROT / sizeof ROT[0]))
static double alvoEm(const Roteiro *o, double t) {
  int k = (int)floor(t / o->cada + 1e-6);
  if (k > o->trocas) k = o->trocas;
  return k & 1 ? 0.0 : PX;
}

// ------------------------------------------------------------ referencia ---
static void refMola(double *x, double *v, double alvo, double t, double w, double z) {
  const double h = 1.0 / 240.0, q = w * h;
  double E[4] = { -q * q, h * (1 - 2 * z * q), -h * w * w, -2 * z * q }, P[4], L[4] = { 0 }, s, d = *x - alvo;
  memcpy(P, E, sizeof P);
  for (int n = 1; n < 300; n++) {            // log(I + E)
    double Q[4] = { P[0]*E[0] + P[1]*E[2], P[0]*E[1] + P[1]*E[3], P[2]*E[0] + P[3]*E[2], P[2]*E[1] + P[3]*E[3] };
    for (int i = 0; i < 4; i++) L[i] += (n & 1 ? P[i] : -P[i]) / n;
    memcpy(P, Q, sizeof P);
  }
  s = t / h / 64;
  for (int i = 0; i < 64; i++) {             // exp(L * t / h)
    double ta = d, tb = *v, a = ta, b = tb;
    for (int k = 1; k < 14; k++) {
      double na = (L[0] * ta + L[1] * tb) * s / k, nb = (L[2] * ta + L[3] * tb) * s / k;
      ta = na; tb = nb; a += ta; b += tb;
    }
    d = a; *v = b;
  }
  *x = d + alvo;
}
// A conta de antes: quatro subpassos por quadro, qualquer que fosse o quadro.
static float molaAntiga(float *v, float x, float alvo, float dt, float w, float z) {
  if (dt > 0.05f) dt = 0.05f;
  for (int k = 0; k < 4; k++) {
    float h = dt * 0.25f, ac = w * w * (alvo - x) - 2.0f * z * w * (*v);
    *v += ac * h; x += *v * h;
  }
  return x;
}

static void testeMola(void) {
  static const struct { const char *nome; float w, z; } M[] = {
    { "pilula", MOV_PILULA_W, MOV_PILULA_Z }, { "modal", MOV_MODAL_W, MOV_MODAL_Z }, { "corpo", MOV_CORPO_W, MOV_CORPO_Z },
    { "folha", MOV_FOLHA }, { "sair", MOV_SAIR }, { "menu fecha", 16, 1 }, { "foco", 22, 0.72f }, { "foco calmo", 24, 1 },
    { "toque", 26, 0.5f }, { "icone", 20, 0.42f }, { "afundar", 38, 1 }, { "quase critica", 12, 0.975f }, { "rigida", 130, 1 },
  };
  double pior[RELOGIOS] = { 0 };
  for (size_t m = 0; m < sizeof M / sizeof M[0]; m++) for (int o = 0; o < N_ROT; o++) for (int r = 0; r < RELOGIOS; r++) {
    float x = 0, v = 0, xa = 0, va = 0;
    double X = 0, V = 0, t = 0, maior = 0, maior60 = 0;
    if (M[m].w > 100) continue;               // fora da faixa de 1/240 s: so o teste de baixo
    for (int n = 0; t < 1.6; n++) {
      double dt = quadroDt(r, n), alvo = alvoEm(&ROT[o], t), e;
      x = mov_mola(&v, x, (float)alvo, (float)dt, M[m].w, M[m].z);
      refMola(&X, &V, alvo, dt, M[m].w, M[m].z);
      if (r == HZ60) { xa = molaAntiga(&va, xa, (float)alvo, (float)dt, M[m].w, M[m].z); maior60 = fmax(maior60, fabs(x - xa)); }
      t += dt; e = fabs(x - X);
      if (e > maior) maior = e;
    }
    if (maior > pior[r]) pior[r] = maior;
    CHECK(maior <= TOL_PX, "mola %s, %s, %s Hz: %.2f px fora da curva em 600", M[m].nome, ROT[o].nome, NOME[r], maior);
    CHECK(maior60 <= TOL60_PX, "mola %s, %s: a 60 Hz saiu %.3f px da conta antiga", M[m].nome, ROT[o].nome, maior60);
  }
  printf("mola da ilha, pior desvio em 600 px:");
  for (int r = 0; r < RELOGIOS; r++) printf("  %s %.3f", NOME[r], pior[r]);
  printf("\n");
}

static void testePausa(void) {
  float v = 900, va = 900, x, xa;
  // Voltar de 5 s em segundo plano anda no maximo um quadro de 50 ms.
  x = mov_mola(&v, 100, 600, 5.0f, 22, 0.72f); xa = mov_mola(&va, 100, 600, 0.05f, 22, 0.72f);
  CHECK(x == xa && v == va, "a pausa virou salto: %.2f em vez de %.2f", x, xa);
  float resto = 0.004f;
  CHECK(anim_passo_tela(5.0f, 60, 0.05f, &resto) == 0.05f && resto == 0.0f, "passo de tela depois da pausa");
  CHECK(anim_hz_nominal(23) == 24 && anim_hz_nominal(29) == 30 && anim_hz_nominal(59) == 60 && anim_hz_nominal(119) == 120 &&
        anim_hz_nominal(50) == 50 && anim_hz_nominal(60) == 60 && anim_hz_nominal(0) == 0, "taxa nominal");
  { float dt = anim_dt_quadro; unsigned id = anim_quadro_id;
    anim_dt_quadro = 0; anim_quadro_id = 0; CHECK(anim_fracao_quadro(.35f) == 1.0f, "sem relogio vai ao alvo");
    anim_quadro_id = 9; CHECK(anim_fracao_quadro(.35f) == 0.0f, "quadro de dt zero nao salta");
    anim_dt_quadro = dt; anim_quadro_id = id; }
  // dt zero (o primeiro quadro da volta) nao mexe em nada, nem na velocidade.
  v = 900; x = mov_mola(&v, 100, 600, 0.0f, 22, 0.72f);
  CHECK(x == 100 && v == 900, "dt zero mexeu na mola");
  // Inverter conserva a velocidade: um instante depois ela mal mudou.
  v = 3000; x = mov_mola(&v, 300, 0, 0.0001f, 22, 0.72f);
  CHECK(x > 300 && fabsf(v - 3000) < 40, "a inversao cortou a velocidade: %.0f", v);
  // Parada fica parada; mola mais rigida que o passo nao explode.
  v = 0; CHECK(mov_mola(&v, 600, 600, 0.0167f, 22, 0.72f) == 600 && v == 0, "mola parada andou");
  x = 0; v = 0; for (int i = 0; i < 40; i++) x = mov_mola(&v, x, 600, 1 / 24.0f, 130, 1);
  CHECK(fabsf(x - 600) < 0.5f, "mola rigida nao assentou: %.2f", x);
}

// As solucoes que ja eram exatas: um quadro tem de dar o mesmo que dez decimos dele.
static float andaMola2(float *v, float x, float a, float dt) { return anim_mola2(v, x, a, dt, 11.5f); }
static float andaNv(float *v, float x, float a, float dt) {
  NvMola m = { x, *v, a, 22.0f, 0.72f }; nv_mola_anda(&m, dt, 0); *v = m.v; return m.x;
}
static float andaExata(float *v, float x, float a, float dt) { anim_mola_exata(&x, v, a, dt, 16, 0.85f); return x; }
static float andaFoco(float *v, float x, float a, float dt) { (void)v; return anim_mola(x, a, dt, 25.0f); }
#ifndef CADENCIA_BASE
static float andaFracao(float *v, float x, float a, float dt) { (void)v; return x + (a - x) * anim_fracao60(dt, 14.0f); }
#else
static float andaFracao(float *v, float x, float a, float dt) { (void)v; return x + (a - x) * fminf(dt * 14.0f, 1.0f); }
#endif
static void testeExatas(void) {
  static const struct { const char *nome; float (*anda)(float *, float, float, float); } F[] = {
    { "anim_mola2", andaMola2 }, { "nv_mola", andaNv }, { "anim_mola_exata", andaExata }, { "anim_mola", andaFoco }, { "fracao60", andaFracao },
  };
  for (size_t f = 0; f < sizeof F / sizeof F[0]; f++) for (int o = 0; o < N_ROT; o++) for (int r = 0; r < RELOGIOS; r++) {
    float x = 0, v = 0, y = 0, u = 0; double t = 0, maior = 0;
    for (int n = 0; t < 1.6; n++) {
      double dt = quadroDt(r, n); float a = (float)alvoEm(&ROT[o], t);
      x = F[f].anda(&v, x, a, (float)dt);
      for (int k = 0; k < 10; k++) y = F[f].anda(&u, y, a, (float)(dt / 10));
      t += dt; maior = fmax(maior, fabs(x - y));
    }
    CHECK(maior <= TOL_PX, "%s, %s, %s Hz: %.2f px", F[f].nome, ROT[o].nome, NOME[r], maior);
  }
  float x = 0, y = 0;                                  // a 60 Hz a fracao e a conta de antes
  for (int i = 0; i < 90; i++) { float v = 0; x = andaFracao(&v, x, 600, 1 / 60.0f); y += (600 - y) * (14.0f / 60.0f);
    CHECK(fabsf(x - y) < 0.01f, "fracao60 saiu da conta antiga a 60 Hz: %.3f", fabsf(x - y)); }
}

#ifndef CADENCIA_BASE
// Listas que andavam uma fracao fixa por QUADRO: iguais a 60 Hz, e no mesmo
// tempo nas outras taxas. Sem relogio de quadro vao direto ao alvo.
static void testeFracaoQuadro(void) {
  static const float C[] = { 0.18f, 0.25f, 0.35f };
  for (int c = 0; c < 3; c++) for (int r = 0; r < RELOGIOS; r++) {
    double t = 0; float x = 0;
    for (int n = 0; t < 0.4; n++) {
      double dt = quadroDt(r, n);
      anim_dt_quadro = (float)dt; x += (600 - x) * anim_fracao_quadro(C[c]); t += dt;
      double certo = 600 * (1 - pow(1 - C[c], t * 60));
      CHECK(fabs(x - certo) < TOL_PX, "fracao %.2f a %s Hz: %.2f px", C[c], NOME[r], fabs(x - certo));
    }
  }
  anim_dt_quadro = 0; CHECK(anim_fracao_quadro(0.25f) == 1.0f, "sem relogio a lista ficou no meio");
}
#endif

// O retorno de borda: pico e volta no mesmo instante. `antes` = a regra antiga.
static void bordaAntiga(AnimBorda *b, float dt) {
  if (b->x == 0.0f && b->alvo == 0.0f) return;
  if (b->alvo != 0.0f) {
    b->x = b->x + (b->alvo - b->x) * (1.0f - expf(-ANIM_BORDA_IDA * dt));
    if (fabsf(b->x) >= fabsf(b->alvo) * 0.9f) { b->alvo = 0.0f; b->v = 0.0f; }
    return;
  }
  b->x = anim_mola2(&b->v, b->x, 0.0f, dt, ANIM_BORDA_VOLTA);
  if (fabsf(b->x) < 0.25f) b->x = b->v = 0.0f;
}
static void testeBorda(void) {
  for (int r = 0; r < RELOGIOS; r++) {
    AnimBorda a = { 0 }, c = { 0 }; double t = 0, maior = 0; int seg = 0;
    anim_borda_bater(&a, 600); anim_borda_bater(&c, 600);
    for (int n = 0; t < 1.2; n++) {
      double dt = quadroDt(r, n);
      if (!seg && t >= 0.25) { seg = 1; anim_borda_bater(&a, -600); anim_borda_bater(&c, -600); }   // bate de novo na volta
      anim_borda_passo(&a, (float)dt, 0);
      for (int k = 0; k < 20; k++) anim_borda_passo(&c, (float)(dt / 20), 0);
      t += dt; maior = fmax(maior, fabs(a.x - c.x));
    }
    printf("retorno de borda %s Hz: %.2f px em 600\n", NOME[r], maior);
    CHECK(maior <= 0.30, "retorno de borda a %s Hz: %.2f px", NOME[r], maior);
  }
  AnimBorda a = { 0 }, b = { 0 };
  for (int n = 0; n < 90; n++) {
    if (n == 0 || n == 14 || n == 17) { float amp = n == 14 ? -20.0f : 20.0f; anim_borda_bater(&a, amp); b.alvo = amp; b.v = 0; }
    anim_borda_passo(&a, 1 / 60.0f, 0); bordaAntiga(&b, 1 / 60.0f);
    CHECK(fabsf(a.x - b.x) < 0.001f, "retorno de borda a 60 Hz, quadro %d: %.4f em vez de %.4f", n, a.x, b.x);
  }
}

// O passo entregue as molas nao pode atrasar nem adiantar o relogio da tela.
static void testePasso(void) {
  static const int hz[] = { 24, 30, 50, 60, 120 };
  static const double treme[] = { 0.12, -0.25, 0.30, -0.17, 0.0, 0.22, -0.22 };
  for (int r = 0; r < 5; r++) {
    float resto = 0; double real = 0, dado = 0, ant = 0, maior = 0;
    for (int n = 1; n < 2000; n++) {
      double fim = (n + 0.5 * treme[n % 7]) / hz[r];
      dado += anim_passo_tela((float)(fim - ant), hz[r], 0.05f, &resto);
      ant = real = fim; maior = fmax(maior, fabs(dado - real) * hz[r]);
    }
    CHECK(maior < 0.5, "passo de tela a %d Hz: %.2f quadro fora do relogio", hz[r], maior);
  }
}

#ifndef CADENCIA_BASE
// A inversao sem parada da anim_mola2: pronta e DESLIGADA (decisao do dono).
static void testeInversao(void) {
  CHECK(!anim_inversao_continua, "a inversao continua nasceu ligada");
  for (int liga = 0; liga < 2; liga++) for (int r = 0; r < RELOGIOS; r++) for (int o = 0; o < N_ROT; o++) {
    float x = 0, v = 0; double t = 0;
    anim_inversao_continua = liga;
    for (int n = 0; t < 2.6; n++) {
      double dt = quadroDt(r, n);
      x = anim_mola2(&v, x, (float)alvoEm(&ROT[o], t), (float)dt, 11.5f); t += dt;
      CHECK(x >= 0 && x <= PX, "inversao %d passou das pontas: %.2f", liga, x);
    }
    CHECK(fabs(x - alvoEm(&ROT[o], t)) < 0.5, "inversao %d nao assentou: %.2f", liga, x);
  }
  float v = 2000, x = anim_mola2(&v, 300, 0, 0.0001f, 11.5f);
  CHECK(x > 300 && v > 1900, "ligada, a inversao cortou a velocidade: %.0f", v);
  anim_inversao_continua = 0; v = 2000; x = anim_mola2(&v, 300, 0, 0.0001f, 11.5f);
  CHECK(x <= 300 && v <= 0, "desligada, a inversao mudou: %.0f", v);
}
#endif

int main(void) {
  testeMola(); testePausa(); testeExatas(); testeBorda(); testePasso();
#ifndef CADENCIA_BASE
  testeInversao(); testeFracaoQuadro();
#endif
  if (falhas) { printf("mov_cadencia: %d FALHAS\n", falhas); return 1; }
  printf("mov_cadencia: ok\n");
  return 0;
}
