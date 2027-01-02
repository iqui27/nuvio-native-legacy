#ifndef NV_F05_MOV_H
#define NV_F05_MOV_H

#include <math.h>

/* Contratos temporais e geometricos do Fluxo 05 (C99 puro, 0 SDL).
 * Unifica os oraculos ref/contrato.c (Live TV T0-T10) e ref/vod/contrato.c
 * (VOD VM1-VM16). Sem dependencia de anim.h, animdt.h ou SDL. */

#define F05_DUR_MORF_MS        500.0
#define F05_DUR_ILHA_ABRIR_MS  320.0
#define F05_DUR_ILHA_FECHAR_MS 180.0
#define F05_DUR_T6_CONT_F_MS    90.0
#define F05_DUR_MULTIVIEW_MS   320.0
#define F05_DUR_LATERAL_MS     280.0
#define F05_DUR_REDUZIDO_MS    120.0
#define F05_DUR_VEU_MS         160.0
#define F05_DUR_LEMBRETE_MS   6000.0
#define F05_K_FOCO              25.0
#define F05_W_SCROLL            11.5

/* --- Primitivas de curva --- */

static inline double f05_sat(double x) {
  return x < 0.0 ? 0.0 : (x > 1.0 ? 1.0 : x);
}

static inline double f05_mix(double a, double b, double p) {
  return a + (b - a) * p;
}

/* Grade e guia rapido: os dois cortes do titulo ficam fixos enquanto a celula
 * muda de largura. O corte longo sai na margem de 20 px, antes de perder letras.
 * A largura da propria mola dita a mistura, inclusive ao inverter a direcao. */
static inline double f05_titulo_anterior(double antes, double atual, double alvo, double texto) {
  double menor = fmin(antes, alvo), maior = fmax(antes, alvo);
  double inicio, fim, t;
  if (texto <= menor || maior - menor < 1.0) return 0.0;
  inicio = fmax(menor, texto - 12.0);
  fim = fmin(maior, texto + 36.0);
  if (fim <= inicio) return 0.0;
  t = f05_sat((atual - inicio) / (fim - inicio));
  t = t * t * (3.0 - 2.0 * t);
  return antes > alvo ? t : 1.0 - t;
}

static inline double f05_bez_axis(double u, double a, double b) {
  double v = 1.0 - u;
  return 3.0 * u * v * v * a + 3.0 * u * u * v * b + u * u * u;
}

/* Cubic-bezier resolvendo x(u) = x por bissecao (50 iteracoes) antes de y(u). */
static inline double f05_bez_y(double x, double x1, double y1,
                               double x2, double y2) {
  double lo = 0.0, hi = 1.0;
  int i;
  if (x <= 0.0) return 0.0;
  if (x >= 1.0) return 1.0;
  for (i = 0; i < 50; i++) {
    double u = 0.5 * (lo + hi);
    if (f05_bez_axis(u, x1, x2) < x) lo = u;
    else hi = u;
  }
  return f05_bez_axis(0.5 * (lo + hi), y1, y2);
}

/* B(p) = cubic-bezier(.2, .8, .2, 1) -- T0, T0b, T0b-R, T1, T2, T4, T8. */
static inline double f05_B(double p) {
  return f05_bez_y(p, 0.2, 0.8, 0.2, 1.0);
}

/* expo = cubic-bezier(.16, 1, .3, 1) -- T5/T6/T10 abertura (320 ms) e VM4 lateral (280 ms). */
static inline double f05_expo(double u) {
  return f05_bez_y(u, 0.16, 1.0, 0.3, 1.0);
}

/* ease-in = cubic-bezier(.42, 0, 1, 1) -- T5/T6/T10 fechamento (180 ms). */
static inline double f05_ease_in(double u) {
  return f05_bez_y(u, 0.42, 0.0, 1.0, 1.0);
}

/* Exponencial binaria 1 - 2^(-10u) -- VM7. */
static inline double f05_expo_pow2(double u) {
  if (u <= 0.0) return 0.0;
  if (u >= 1.0) return 1.0;
  return 1.0 - exp2(-10.0 * u);
}

/* Mola de 1a ordem k = 25/s em ms -- VM1 foco e cabecalho. */
static inline double f05_mola1(double ms) {
  if (ms <= 0.0) return 0.0;
  return 1.0 - exp(-0.025 * ms);
}

/* Passo independente de framerate da mola de 1a ordem (dt em segundos). */
static inline double f05_mola1_passo(double atual, double alvo,
                                     double dt_s, double k) {
  if (dt_s <= 0.0 || k <= 0.0) return atual;
  return atual + (alvo - atual) * (1.0 - exp(-k * dt_s));
}

/* Mola de 2a ordem criticamente amortecida w = 11.5 rad/s em ms -- VM2 scroll. */
static inline double f05_mola2_crit(double ms) {
  double u;
  if (ms <= 0.0) return 0.0;
  u = 0.0115 * ms;
  return 1.0 - (1.0 + u) * exp(-u);
}

/* --- Janelas e contratos Live TV (T0-T10) --- */

/* T0/T0b/T0b-R: crossfade de 160 ms mapeado no progresso linear p (500 ms). */
static inline double f05_t0_fade(double p) {
  return f05_sat(p / 0.32);
}

/* T1/T2: alfa dos detalhes a partir de b = B(p). Satura em 137.5 ms. */
static inline double f05_t1_detalhe_alfa(double b) {
  return f05_sat((b - 0.25) / 0.55);
}

/* T1/T0b: abas so viram alvo quando abrindo e B(p) > 0.5 (~65 ms). */
static inline int f05_t1_abas_ativas(int abrindo, double b) {
  return abrindo && b > 0.5;
}

/* T4: topo da dock do Guia (451 baixa -> 147 alta) e alfa do heroi. */
static inline double f05_t4_dock_y(double b) {
  return f05_mix(451.0, 147.0, b);
}

static inline double f05_t4_heroi_alfa(double b) {
  return f05_sat((0.55 - b) / 0.30);
}

/* T5/T6/T10: capsula do relogio (320 ms abrir, 180 ms*frac fechar, 120-280 ms conteudo). */
static inline double f05_ilha_abrir(double t_ms) {
  return f05_expo(t_ms / F05_DUR_ILHA_ABRIR_MS);
}

static inline double f05_ilha_fechar_ms(double frac) {
  return F05_DUR_ILHA_FECHAR_MS * f05_sat(frac);
}

static inline double f05_ilha_fechar_restante(double t_ms, double dur_ms) {
  if (dur_ms <= 0.0) return 0.0;
  return 1.0 - f05_ease_in(t_ms / dur_ms);
}

/* O conteudo acompanha a forma (40..200 ms): em 120..280 a caixa ja estava
 * parada e vazia, e a abertura se lia em duas etapas. */
static inline double f05_ilha_conteudo_alfa(double t_ms) {
  return f05_sat((t_ms - 40.0) / 160.0);
}

static inline double f05_ilha_t6_fechar_conteudo_alfa(double origem_alfa,
                                                      double t_ms) {
  return origem_alfa * (1.0 - f05_sat(t_ms / F05_DUR_T6_CONT_F_MS));
}

static inline double f05_ilha_veu_alfa(double t_ms) {
  return f05_sat(t_ms / F05_DUR_VEU_MS);
}

/* Modo movimento reduzido: fade linear de 120 ms. */
static inline double f05_reduzido_alfa(double t_ms) {
  return f05_sat(t_ms / F05_DUR_REDUZIDO_MS);
}

/* T9: Timeshift -- salto -30 s limitado ao buffer em multiplos de 30 e cursor. */
static inline int f05_t9_salto_30s(int atraso_s, int buffer_s) {
  int cap = buffer_s - (buffer_s % 30);
  if (cap <= atraso_s) return atraso_s;
  return (atraso_s + 30 < cap) ? (atraso_s + 30) : cap;
}

static inline double f05_t9_cursor(double vivo, double atraso, double duracao) {
  return duracao > 0.0 ? f05_sat(vivo - atraso / duracao) : -1.0;
}

/* T10: Lembrete E-04 -- barra linear de 6 s e segundos arredondados para cima. */
static inline double f05_t10_barra(double t_ms) {
  return 1.0 - f05_sat(t_ms / F05_DUR_LEMBRETE_MS);
}

static inline int f05_t10_segundos(int t_ms) {
  if (t_ms >= 6000) return 0;
  if (t_ms <= 0) return 6;
  return (6000 - t_ms + 999) / 1000;
}

/* --- Janelas e contratos VOD (VM1-VM16) --- */

static inline double f05_vm1_foco(double ms) {
  return f05_mola1(ms);
}

static inline double f05_vm2_scroll(double ms) {
  return f05_mola2_crit(ms);
}

static inline double f05_vm3_arte_cache(double ms) {
  return f05_sat((ms - 300.0) / 200.0);
}

static inline double f05_vm4_lateral(double ms) {
  return f05_expo(ms / F05_DUR_LATERAL_MS);
}

static inline double f05_vm5_alfa(double ms) {
  return f05_sat((ms - 120.0) / 160.0);
}

/* VM5 estrito: DOWN so e aceito quando alfa > 0.5 (ms > 200). */
static inline int f05_vm5_aceita_baixo(double ms) {
  return f05_vm5_alfa(ms) > 0.5;
}

static inline double f05_vm7_alfa(double ms) {
  if (ms >= 320.0) return 1.0;
  return f05_expo_pow2(f05_sat((ms - 80.0) / 240.0));
}

/* VM7 inclusivo: pronto quando alfa >= 0.5 (ms >= 104). */
static inline int f05_vm7_pronto(double ms) {
  return f05_vm7_alfa(ms) >= 0.5;
}

/* --- Rampa linear continua com inversao nos mesmos extremos (T0, T1, T2, T4) --- */

typedef struct {
  double p;
  double dur_ms;
  int alvo;
} F05Rampa;

static inline void f05_rampa_iniciar(F05Rampa *r, double p, int alvo,
                                     double dur_ms) {
  r->p = f05_sat(p);
  r->alvo = alvo ? 1 : 0;
  r->dur_ms = dur_ms > 0.0 ? dur_ms : F05_DUR_MORF_MS;
}

static inline void f05_rampa_alvo(F05Rampa *r, int novo_alvo) {
  r->alvo = novo_alvo ? 1 : 0;
}

static inline void f05_rampa_avancar(F05Rampa *r, double dt_ms, int reduzido) {
  double dp;
  if (reduzido) {
    r->p = r->alvo ? 1.0 : 0.0;
    return;
  }
  if (dt_ms <= 0.0 || r->dur_ms <= 0.0) return;
  dp = dt_ms / r->dur_ms;
  if (r->alvo) r->p = f05_sat(r->p + dp);
  else r->p = f05_sat(r->p - dp);
}

static inline double f05_rampa_B(const F05Rampa *r) {
  return f05_B(r->p);
}

static inline int f05_rampa_em_curso(const F05Rampa *r) {
  return r->alvo ? (r->p < 1.0) : (r->p > 0.0);
}

/* --- Trecho com origem congelada em retarget (T0b-R, 2o Back, T8, altura folha) --- */

typedef struct {
  double origem;
  double alvo;
  double t_ms;
  double dur_ms;
} F05Trecho;

static inline void f05_trecho_iniciar(F05Trecho *tr, double origem,
                                      double alvo, double dur_ms) {
  tr->origem = origem;
  tr->alvo = alvo;
  tr->t_ms = 0.0;
  tr->dur_ms = dur_ms > 0.0 ? dur_ms : 0.0;
}

static inline double f05_trecho_progresso(const F05Trecho *tr) {
  if (tr->dur_ms <= 0.0) return 1.0;
  return f05_sat(tr->t_ms / tr->dur_ms);
}

static inline double f05_trecho_valor_B(const F05Trecho *tr) {
  return f05_mix(tr->origem, tr->alvo, f05_B(f05_trecho_progresso(tr)));
}

static inline double f05_trecho_valor_expo(const F05Trecho *tr) {
  return f05_mix(tr->origem, tr->alvo, f05_expo(f05_trecho_progresso(tr)));
}

static inline double f05_trecho_valor_ease_in(const F05Trecho *tr) {
  return f05_mix(tr->origem, tr->alvo, f05_ease_in(f05_trecho_progresso(tr)));
}

static inline double f05_trecho_valor_linear(const F05Trecho *tr) {
  return f05_mix(tr->origem, tr->alvo, f05_trecho_progresso(tr));
}

static inline void f05_trecho_avancar(F05Trecho *tr, double dt_ms,
                                      int reduzido) {
  if (reduzido || tr->dur_ms <= 0.0) {
    tr->t_ms = tr->dur_ms;
    return;
  }
  if (dt_ms <= 0.0) return;
  tr->t_ms += dt_ms;
  if (tr->t_ms > tr->dur_ms) tr->t_ms = tr->dur_ms;
}

static inline void f05_trecho_retarget_B(F05Trecho *tr, double novo_alvo,
                                         double dur_ms) {
  tr->origem = f05_trecho_valor_B(tr);
  tr->alvo = novo_alvo;
  tr->t_ms = 0.0;
  tr->dur_ms = dur_ms > 0.0 ? dur_ms : 0.0;
}

static inline void f05_trecho_retarget_expo(F05Trecho *tr, double novo_alvo,
                                            double dur_ms) {
  tr->origem = f05_trecho_valor_expo(tr);
  tr->alvo = novo_alvo;
  tr->t_ms = 0.0;
  tr->dur_ms = dur_ms > 0.0 ? dur_ms : 0.0;
}

static inline int f05_trecho_ativo(const F05Trecho *tr) {
  return tr->dur_ms > 0.0 && tr->t_ms < tr->dur_ms;
}

/* --- Estado da Ilha do relogio T5/T6/T10 (320 ms abrir, 180 ms*frac fechar, 120 ms reduzido) --- */

typedef struct {
  int ativa;
  int abrindo;
  int reduzido;
  double t_ms;
  double dur_ms;
  double origem_frac;
  double origem_forma;
  double origem_conteudo;
  double origem_veu;
  double origem_tempo;   /* quanto ja estava aberta ao reabrir no meio da saida */
} F05Ilha;

static inline double f05_ilha_caixa_frac(const F05Ilha *il) {
  if (!il->ativa) return 0.0;
  if (il->reduzido) return 1.0;
  if (il->abrindo) return f05_mix(il->origem_frac, 1.0, f05_ilha_abrir(il->t_ms));
  return il->origem_frac * f05_ilha_fechar_restante(il->t_ms, il->dur_ms);
}

static inline double f05_ilha_forma_alfa(const F05Ilha *il) {
  if (!il->ativa) return 0.0;
  if (!il->reduzido) return 1.0;
  if (il->abrindo) return f05_mix(il->origem_forma, 1.0, f05_reduzido_alfa(il->t_ms));
  return il->dur_ms > 0.0
      ? il->origem_forma * (1.0 - f05_sat(il->t_ms / il->dur_ms))
      : 0.0;
}

static inline double f05_ilha_conteudo_alfa_atual(const F05Ilha *il) {
  if (!il->ativa) return 0.0;
  if (il->reduzido) {
    if (il->abrindo) return f05_mix(il->origem_conteudo, 1.0, f05_reduzido_alfa(il->t_ms));
    return il->dur_ms > 0.0
        ? il->origem_conteudo * (1.0 - f05_sat(il->t_ms / il->dur_ms))
        : 0.0;
  }
  if (il->abrindo) return f05_mix(il->origem_conteudo, 1.0, f05_ilha_conteudo_alfa(il->t_ms));
  return il->origem_conteudo * f05_ilha_fechar_restante(il->t_ms, il->dur_ms);
}

static inline double f05_ilha_veu_alfa_atual(const F05Ilha *il) {
  if (!il->ativa) return 0.0;
  if (il->reduzido) {
    if (il->abrindo) return f05_mix(il->origem_veu, 1.0, f05_reduzido_alfa(il->t_ms));
    return il->dur_ms > 0.0
        ? il->origem_veu * (1.0 - f05_sat(il->t_ms / il->dur_ms))
        : 0.0;
  }
  if (il->abrindo) return f05_mix(il->origem_veu, 1.0, f05_ilha_veu_alfa(il->t_ms));
  return il->dur_ms > 0.0
      ? il->origem_veu * (1.0 - f05_sat(il->t_ms / il->dur_ms))
      : 0.0;
}

static inline void f05_ilha_iniciar_abrir(F05Ilha *il, int reduzido) {
  il->ativa = 1;
  il->abrindo = 1;
  il->reduzido = reduzido ? 1 : 0;
  il->t_ms = 0.0;
  il->dur_ms = il->reduzido ? F05_DUR_REDUZIDO_MS : F05_DUR_ILHA_ABRIR_MS;
  il->origem_frac = 0.0;
  il->origem_forma = 0.0;
  il->origem_conteudo = 0.0;
  il->origem_veu = 0.0;
  il->origem_tempo = 0.0;
}

/* Reaberta no meio da saida: a abertura parte da pose em que estava, sem voltar
 * a capsula (MOVIMENTO 6). `conteudo` e o alfa do corpo que esta na tela. */
static inline void f05_ilha_reabrir(F05Ilha *il, double conteudo, int reduzido) {
  double frac = f05_ilha_caixa_frac(il), forma = f05_ilha_forma_alfa(il);
  double veu = f05_ilha_veu_alfa_atual(il), cheio, tempo;
  if (!il->ativa || il->abrindo) { f05_ilha_iniciar_abrir(il, reduzido); return; }
  cheio = il->reduzido ? F05_DUR_REDUZIDO_MS : F05_DUR_ILHA_FECHAR_MS;
  tempo = f05_sat((il->dur_ms - il->t_ms) / cheio);
  f05_ilha_iniciar_abrir(il, reduzido);
  il->origem_frac = frac;
  il->origem_forma = forma;
  il->origem_conteudo = f05_sat(conteudo);
  il->origem_veu = veu;
  il->origem_tempo = tempo;
}

static inline void f05_ilha_iniciar_fechar(F05Ilha *il, int reduzido) {
  double frac, forma, cont, veu, t_frac;
  if (!il->ativa) return;
  frac = f05_ilha_caixa_frac(il);
  forma = f05_ilha_forma_alfa(il);
  cont = f05_ilha_conteudo_alfa_atual(il);
  veu = f05_ilha_veu_alfa_atual(il);
  if (il->abrindo) {
    t_frac = il->dur_ms > 0.0
        ? f05_mix(il->origem_tempo, 1.0, f05_sat(il->t_ms / il->dur_ms))
        : 1.0;
  } else {
    t_frac = il->dur_ms > 0.0 ? 1.0 - f05_sat(il->t_ms / il->dur_ms) : 0.0;
  }
  il->abrindo = 0;
  il->reduzido = reduzido ? 1 : 0;
  il->origem_frac = frac;
  il->origem_forma = forma;
  il->origem_conteudo = cont;
  il->origem_veu = veu;
  il->t_ms = 0.0;
  il->dur_ms = il->reduzido
      ? F05_DUR_REDUZIDO_MS * t_frac
      : f05_ilha_fechar_ms(t_frac);
  if (il->dur_ms <= 0.0) il->ativa = 0;
}

static inline void f05_ilha_avancar(F05Ilha *il, double dt_ms) {
  if (!il->ativa || dt_ms <= 0.0) return;
  il->t_ms += dt_ms;
  if (il->t_ms >= il->dur_ms) {
    il->t_ms = il->dur_ms;
    if (!il->abrindo) il->ativa = 0;
  }
}

#endif /* NV_F05_MOV_H */
