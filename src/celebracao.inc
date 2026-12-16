// Celebracao de conquista (Fluxo 07 · Lote 6, Adendo A). Incluido por
// conquistas.c (compila nas 7 plataformas junto dele; sem arquivo novo no
// Makefile). Duas metades:
//   1. LOGICA PURA (sem SDL/GL): niveis, faixas, prazos, camadas por relogio,
//      fila de 6 vagas, retarget, interrupcao, particulas, duck. Testada em
//      tests/f07_polido_anim.c com -DNV_CELEB_SOMENTE_LOGICA.
//   2. COLA E DESENHO (precisa dos helpers estaticos de conquistas.c) e a API
//      conquistas_aviso_* (a mesma de antes: app.c nao muda de contrato).
//
// Regras duras: 0 alocacao por quadro (tudo em estruturas estaticas, pool de
// 128 particulas), alfa pre-multiplicado, so uma celebracao por vez, nenhum
// foco desenhado, Comum/Alto nao capturam input, Platina so o 1o Back/OK.
#ifndef NV_CELEBRACAO_INC
#define NV_CELEBRACAO_INC
#include <math.h>
#include <stdint.h>
#include <string.h>
#include "f07_motion.h"

#define CEL_FN static __attribute__((unused))
#ifndef CEL_ROTULAR
#define CEL_ROTULAR(it) ((void)(it))   // a cola formata "N conquistas novas"
#endif

#define CEL_FILA      6
#define CEL_PART_MAX  128
#define CEL_CX        960.0f           // centro do selo
#define CEL_CY        440.0f
#define CEL_LIM_Y     1000.0f          // barra do player: nada acima dela morre abaixo

enum { CEL_COMUM = 0, CEL_ALTO = 1, CEL_PLATINA = 2 };
enum { CEL_FX_COMUM = 0, CEL_FX_RARA = 1, CEL_FX_LENDARIA = 2 };

typedef struct {
  char chave[CQ_CHAVE_MAX + 1];
  int nivel, faixa, n, familia, semVideo;
  CqEntrada e[3];
  int nE;
  char titulo[96], sub[128];
} CelItem;

// Camadas (valores visuais de um quadro). Tudo 0..1 exceto escala/raio.
typedef struct {
  float dim, seloA, seloEsc, brilho, textoA, pecas, pecasR0, ilha, fio, clarao, pres;
} CelCam;

typedef struct { float x, y, vx, vy, vida, idade; } CelPart;

typedef struct {
  int ativa;
  CelItem it;
  int nivel, faixa, reduzido, minimos, semVideo;
  int apiceAtingido, somTocado;
  float ms, prazo;                 // relogio da celebracao e prazo total (ms)
  int retarget; float rtMs; CelCam rtDe;
  int skip; float skipMs; CelCam skipDe;      // Platina: 1o Back/OK
  int saindo; float saiMs, saiDur;            // saida por interrupcao
  CelCam cam; float x;                        // camadas e presenca do quadro
  int spawnados, spawnTotal, nPart;
  uint32_t rng;
  float duck, duckAlvo;                       // dB atual / ultimo pedido
  int duckSolta; float duckSoltaDe, duckSoltaMs;
  CelPart p[CEL_PART_MAX];
} CelAtiva;

typedef struct {
  CelItem q[CEL_FILA];
  int n;
  CelAtiva at;
} CelEstado;

// ------------------------------------------------------------ regras puras
CEL_FN int cel_nivel_ui(int nivelEmblema, int familiaCompleta) {
  if (familiaCompleta || nivelEmblema >= 5) return CEL_PLATINA;
  return nivelEmblema == 4 ? CEL_ALTO : CEL_COMUM;
}
// Comum >25% · Rara 5-25% · Lendaria <5% (minimo de 500 perfis: o servidor
// manda -1 abaixo disso). Sem dado: pela familia (premio/direcao = Rara).
CEL_FN int cel_faixa(int permil, int familia) {
  if (permil >= 0) return permil > 250 ? CEL_FX_COMUM : (permil >= 50 ? CEL_FX_RARA : CEL_FX_LENDARIA);
  return (familia == CQ_FAM_PREMIO || familia == CQ_FAM_DIRETOR) ? CEL_FX_RARA : CEL_FX_COMUM;
}
// Duracao total (ms): cresce so o prazo; entrada e saida sao fixas.
CEL_FN float cel_prazo_ms(int nivel, int faixa) {
  static const float T[3][3] = { {4000, 5000, 6000}, {5000, 6000, 7000}, {7000, 8000, 9000} };
  return T[nivel < 0 ? 0 : nivel > 2 ? 2 : nivel][faixa < 0 ? 0 : faixa > 2 ? 2 : faixa];
}
CEL_FN float cel_saida_ms(int nivel, int reduzido) {
  return reduzido ? F07_REDUZIDO_MS : (nivel == CEL_COMUM ? 180.0f : nivel == CEL_ALTO ? 300.0f : 400.0f);
}
CEL_FN float cel_apice_ms(int nivel, int reduzido) {
  return reduzido ? F07_REDUZIDO_MS : (nivel == CEL_COMUM ? 320.0f : nivel == CEL_ALTO ? 600.0f : 1000.0f);
}
CEL_FN float cel_dim_max(int nivel) { return nivel == CEL_PLATINA ? 0.70f : nivel == CEL_ALTO ? 0.55f : 0.0f; }
CEL_FN int cel_part_total(int nivel, int faixa, int minimos) {
  int n = nivel == CEL_PLATINA ? CEL_PART_MAX
        : nivel == CEL_ALTO ? (faixa == CEL_FX_LENDARIA ? 48 : faixa == CEL_FX_RARA ? 24 : 0) : 0;
  return minimos ? n / 2 : n;
}
// Janela de nascimento das particulas (ms do relogio da camada).
CEL_FN void cel_part_janela(int nivel, float *ini, float *fim) {
  if (nivel == CEL_PLATINA) { *ini = 1100.0f; *fim = 2600.0f; }
  else { *ini = 600.0f; *fim = 1800.0f; }
}
CEL_FN float cel_easeout(float t) { t = f07_c01(t); return 1.0f - (1.0f - t) * (1.0f - t); }

// Camadas no instante `ms` (sem saida, sem salto/retarget). `pms` = relogio
// da camada: igual a ms, adiantado 300 num retarget (pecas ja a meio).
CEL_FN CelCam cel_cam_base(int nivel, float ms, float prazo, int red, int retarget) {
  CelCam c;
  memset(&c, 0, sizeof c);
  c.pres = 1.0f; c.ilha = 1.0f; c.pecas = -1.0f; c.pecasR0 = 300.0f; c.seloEsc = 1.0f;
  float tFimFio = prazo - cel_saida_ms(nivel, red);
  if (red) {                                  // A-12: tudo fade 120 ms estatico
    float f = f07_jan(ms, 0.0f, F07_REDUZIDO_MS);
    c.dim = cel_dim_max(nivel) * f;
    c.seloA = c.textoA = 1.0f;
    c.pres = f;
    c.fio = 1.0f - f07_jan(ms, F07_REDUZIDO_MS, tFimFio);
    return c;
  }
  if (nivel == CEL_COMUM) {
    c.ilha = f07_curva_expo(f07_jan(ms, 0.0f, 320.0f));
    c.seloA = c.textoA = f07_jan(ms, 120.0f, 320.0f);
    c.seloEsc = 0.8f + 0.2f * c.seloA;
    c.fio = 1.0f - f07_jan(ms, 320.0f, tFimFio);
  } else if (nivel == CEL_ALTO) {
    c.dim = 0.55f * f07_jan(ms, 0.0f, 240.0f);
    float s = f07_curva_B(f07_jan(ms, 100.0f, 600.0f));
    c.seloEsc = 0.6f + 0.4f * s;
    c.seloA = f07_jan(ms, 100.0f, 300.0f);
    c.brilho = 0.9f * f07_jan(ms, 300.0f, 900.0f);
    c.textoA = f07_jan(ms, 400.0f, 600.0f);
    c.fio = 1.0f - f07_jan(ms, 900.0f, tFimFio);
  } else {
    float pms = retarget ? ms + 300.0f : ms;
    c.dim = 0.70f * f07_jan(ms, 0.0f, 400.0f);
    c.pecasR0 = retarget ? 120.0f : 300.0f;
    c.pecas = f07_curva_B(f07_jan(ms, 0.0f, retarget ? 300.0f : 600.0f));
    c.seloA = f07_jan(pms, 500.0f, 700.0f);
    c.seloEsc = 0.85f + 0.15f * f07_curva_B(f07_jan(pms, 500.0f, 1100.0f));
    float u = pms - 600.0f;                    // clarao unico, 280 ms (80 + 200)
    c.clarao = (u < 0.0f || u >= 280.0f) ? 0.0f
             : (u < 80.0f ? 0.35f * cel_easeout(u / 80.0f) : 0.35f * (1.0f - cel_easeout((u - 80.0f) / 200.0f)));
    c.brilho = 0.9f * f07_jan(pms, 600.0f, 900.0f);
    c.textoA = f07_jan(pms, 700.0f, 900.0f);
    c.fio = 1.0f - f07_jan(ms, retarget ? 600.0f : 3200.0f, tFimFio);
  }
  return c;
}
CEL_FN CelCam cel_cam_lerp(const CelCam *a, const CelCam *b, float t) {
  CelCam o = *b;
  o.dim = a->dim + (b->dim - a->dim) * t;
  o.seloA = a->seloA + (b->seloA - a->seloA) * t;
  o.seloEsc = a->seloEsc + (b->seloEsc - a->seloEsc) * t;
  o.brilho = a->brilho + (b->brilho - a->brilho) * t;
  o.textoA = a->textoA + (b->textoA - a->textoA) * t;
  o.fio = a->fio + (b->fio - a->fio) * t;
  o.clarao = a->clarao + (b->clarao - a->clarao) * t;
  if (a->pecas >= 0.0f && b->pecas >= 0.0f) o.pecas = a->pecas + (b->pecas - a->pecas) * t;
  return o;
}

// -------------------------------------------------------------- ciclo de vida
CEL_FN void cel_iniciar(CelAtiva *c, const CelItem *it, int reduzido, int minimos, uint32_t semente) {
  memset(c, 0, sizeof *c);
  c->ativa = 1;
  c->it = *it;
  c->nivel = it->nivel;
  c->faixa = it->faixa;
  c->reduzido = reduzido ? 1 : 0;
  c->minimos = minimos ? 1 : 0;
  c->semVideo = it->semVideo ? 1 : 0;
  c->prazo = cel_prazo_ms(c->nivel, c->faixa);
  c->spawnTotal = c->reduzido ? 0 : cel_part_total(c->nivel, c->faixa, c->minimos);
  c->rng = semente ? semente : 2654435769u;
  c->cam = cel_cam_base(c->nivel, 0.0f, c->prazo, c->reduzido, 0);
  c->x = 1.0f;
}
CEL_FN float cel_rand(CelAtiva *c) {            // xorshift32 -> [0,1)
  uint32_t x = c->rng;
  x ^= x << 13; x ^= x >> 17; x ^= x << 5;
  c->rng = x;
  return (float)(x >> 8) * (1.0f / 16777216.0f);
}
CEL_FN void cel_sair(CelAtiva *c) {              // Comum/Alto/2a tecla: do valor visual
  if (!c->ativa || c->saindo) return;
  c->saindo = 1;
  c->saiMs = 0.0f;
  c->saiDur = cel_saida_ms(c->nivel, c->reduzido);
}
// Duck -12 dB so Platina (relogio da camada; interrupcao libera em 300 ms).
CEL_FN float cel_duck_natural(float ms) {
  if (ms < 880.0f) return 0.0f;
  if (ms < 1000.0f) return -12.0f * (ms - 880.0f) / 120.0f;
  if (ms < 1900.0f) return -12.0f;
  if (ms < 2500.0f) return -12.0f * (1.0f - (ms - 1900.0f) / 600.0f);
  return 0.0f;
}
CEL_FN void cel_duck_passo(CelAtiva *c, float dt) {
  if (c->nivel != CEL_PLATINA) { c->duck = 0.0f; return; }
  if (c->duckSolta) {                           // interrompido: volta a 0 dB em 300 ms
    c->duckSoltaMs += dt * 1000.0f;
    c->duck = c->duckSoltaDe * (1.0f - f07_jan(c->duckSoltaMs, 0.0f, 300.0f));
    return;
  }
  if (c->saindo || c->skip) {
    if (c->ms < 880.0f) { c->duck = 0.0f; c->duckSolta = 1; c->duckSoltaDe = 0.0f; return; }  // sem duck
    c->duckSolta = 1; c->duckSoltaDe = c->duck; c->duckSoltaMs = 0.0f;
    return;
  }
  c->duck = cel_duck_natural(c->ms);
}
// Tecla Back/OK. Devolve 1 se a celebracao CAPTUROU (o player nao ve).
CEL_FN int cel_tecla(CelAtiva *c) {
  if (!c->ativa) return 0;
  if (c->nivel != CEL_PLATINA) { cel_sair(c); return 0; }       // Comum/Alto: passa
  if (!c->skip && !c->saindo && c->ms < c->prazo - cel_saida_ms(c->nivel, c->reduzido)) {
    c->skip = 1; c->skipMs = 0.0f; c->skipDe = c->cam;           // 1a: salta ao assentamento
    return 1;
  }
  cel_sair(c);                                                   // 2a: vai ao player
  return 0;
}
// Retarget Alto -> Platina no mesmo credito: nao reinicia, o selo vira o centro.
CEL_FN int cel_retarget(CelAtiva *c, const CelItem *it) {
  if (!c->ativa || c->nivel != CEL_ALTO || it->nivel != CEL_PLATINA || c->saindo) return 0;
  if (strcmp(c->it.chave, it->chave)) return 0;
  c->rtDe = c->cam;
  c->nivel = CEL_PLATINA;
  c->it.nivel = CEL_PLATINA;
  c->faixa = it->faixa > c->faixa ? it->faixa : c->faixa;
  c->prazo = cel_prazo_ms(CEL_PLATINA, c->faixa);
  c->ms = 0.0f;
  c->retarget = 1; c->rtMs = 0.0f;
  c->spawnados = 0; c->nPart = 0;
  c->spawnTotal = c->reduzido ? 0 : cel_part_total(CEL_PLATINA, c->faixa, c->minimos);
  return 1;
}
// 1 enquanto ativa; 0 no quadro em que termina.
CEL_FN int cel_passo(CelAtiva *c, float dt) {
  if (!c->ativa) return 0;
  dt = f07_dt(dt);
  float dms = dt * 1000.0f;
  c->ms += dms;
  if (c->retarget) c->rtMs += dms;
  if (c->saindo) c->saiMs += dms;
  if (c->skip) {
    c->skipMs += dms;
    if (c->skipMs >= 400.0f && !c->saindo) {                    // assentou: saida 400 ms
      c->saindo = 1; c->saiMs = c->skipMs - 400.0f; c->saiDur = cel_saida_ms(c->nivel, c->reduzido);
    }
  }
  if (!c->apiceAtingido && !c->saindo) {
    float ap = cel_apice_ms(c->nivel, c->reduzido);
    if (c->ms >= ap || (c->skip && c->skipMs >= (c->reduzido ? F07_REDUZIDO_MS : 200.0f)))
      c->apiceAtingido = 1;
  }
  // camadas
  CelCam base = cel_cam_base(c->nivel, c->ms, c->prazo, c->reduzido, c->retarget);
  if (c->skip) {
    CelCam fim = cel_cam_base(c->nivel, 3200.0f, c->prazo, c->reduzido, 0);
    fim.clarao = 0.0f; fim.fio = 1.0f; fim.pres = 1.0f;
    float t = c->reduzido ? f07_jan(c->skipMs, 0.0f, F07_REDUZIDO_MS)
                          : f07_curva_B(f07_jan(c->skipMs, 0.0f, 400.0f));
    base = cel_cam_lerp(&c->skipDe, &fim, t);
  } else if (c->retarget && c->rtMs < 400.0f) {
    float t = c->reduzido ? f07_jan(c->rtMs, 0.0f, F07_REDUZIDO_MS) : f07_curva_B(f07_jan(c->rtMs, 0.0f, 400.0f));
    base = cel_cam_lerp(&c->rtDe, &base, t);
  }
  c->cam = base;
  // presenca (saida natural x saida por interrupcao), sempre ease-in (.4,0,1,1)
  float dN = cel_saida_ms(c->nivel, c->reduzido);
  float xNat = 1.0f - (c->reduzido ? f07_jan(c->ms, c->prazo - dN, c->prazo)
                                   : f07_curva_saida(f07_jan(c->ms, c->prazo - dN, c->prazo)));
  float xInt = 1.0f;
  if (c->saindo) {
    float u = f07_jan(c->saiMs, 0.0f, c->saiDur);
    xInt = 1.0f - (c->reduzido ? u : f07_curva_saida(u));
  }
  c->x = xNat * xInt;
  // particulas
  float pms = c->retarget ? c->ms + 300.0f : c->ms;
  if (!c->reduzido && !c->saindo && !c->skip && c->spawnTotal > 0) {
    float ini, fim;
    cel_part_janela(c->nivel, &ini, &fim);
    int alvo = (int)(c->spawnTotal * f07_jan(pms, ini, fim) + 0.5f);
    while (c->spawnados < alvo && c->nPart < CEL_PART_MAX) {
      CelPart *p = &c->p[c->nPart++];
      float ang = cel_rand(c) * 6.2831853f, sp = 280.0f + 140.0f * cel_rand(c);
      p->x = CEL_CX; p->y = CEL_CY;
      p->vx = cosf(ang) * sp; p->vy = sinf(ang) * sp;
      p->vida = 1.2f + 0.3f * cel_rand(c); p->idade = 0.0f;
      c->spawnados++;
    }
  }
  for (int i = 0; i < c->nPart;) {                              // atualiza e compacta
    CelPart *p = &c->p[i];
    p->vy += 600.0f * dt;
    p->x += p->vx * dt; p->y += p->vy * dt;
    p->idade += dt;
    if (p->idade >= p->vida || p->y > CEL_LIM_Y) { *p = c->p[--c->nPart]; continue; }
    i++;
  }
  cel_duck_passo(c, dt);
  if (c->ms >= c->prazo || (c->saindo && c->saiMs >= c->saiDur)) {
    c->ativa = 0;
    c->nPart = 0;
    c->duck = 0.0f;
    return 0;
  }
  return 1;
}
CEL_FN float cel_part_alfa(const CelPart *p) {
  float f = p->idade / p->vida;
  return f < 0.6f ? 1.0f : f07_c01(1.0f - (f - 0.6f) / 0.4f);
}

// ------------------------------------------------------------------- fila (6)
CEL_FN int cel_item_prio(const CelItem *it) { return it->nivel; }
CEL_FN void cel_item_fundir(CelItem *a, const CelItem *b) {      // b mais novo
  a->n += b->n;
  if (b->nivel > a->nivel) a->nivel = b->nivel;
  if (b->faixa > a->faixa) a->faixa = b->faixa;
  for (int i = 0; i < b->nE && a->nE < 3; i++) a->e[a->nE++] = b->e[i];
  memcpy(a->chave, b->chave, sizeof a->chave);
  a->familia = b->familia;
  CEL_ROTULAR(a);
}
CEL_FN void cel_fila_remover(CelEstado *s, int i) {
  for (int j = i + 1; j < s->n; j++) s->q[j - 1] = s->q[j];
  s->n--;
}
// Fila cheia: funde as 2 entradas mais antigas do nivel mais baixo com >=2.
CEL_FN void cel_fila_fundir_cheia(CelEstado *s) {
  for (int nv = CEL_COMUM; nv <= CEL_PLATINA; nv++) {
    int i1 = -1, i2 = -1;
    for (int i = 0; i < s->n; i++) {
      if (s->q[i].nivel != nv) continue;
      if (i1 < 0) i1 = i; else if (i2 < 0) { i2 = i; break; }
    }
    if (i2 >= 0) {
      cel_item_fundir(&s->q[i1], &s->q[i2]);
      cel_fila_remover(s, i2);
      return;
    }
  }
  cel_fila_remover(s, 0);                                       // inalcancavel com 6 vagas e 3 niveis
}
// 0 = enfileirada/iniciada, 1 = retarget (Alto -> Platina), 2 = elevou item da fila.
CEL_FN int cel_armar(CelEstado *s, const CelItem *it, int reduzido, int minimos, uint32_t semente) {
  if (cel_retarget(&s->at, it)) return 1;
  for (int i = 0; i < s->n; i++)                                // mesmo credito: vale o maior nivel
    if (!strcmp(s->q[i].chave, it->chave) && it->chave[0]) {
      if (it->nivel > s->q[i].nivel) s->q[i].nivel = it->nivel;
      if (it->faixa > s->q[i].faixa) s->q[i].faixa = it->faixa;
      return 2;
    }
  if (s->at.ativa && s->at.nivel < CEL_PLATINA && it->nivel == CEL_PLATINA && !s->at.saindo) {
    s->at.saindo = 1; s->at.saiMs = 0.0f; s->at.saiDur = 180.0f;  // atual sai em 180 ms
    if (s->at.reduzido) s->at.saiDur = F07_REDUZIDO_MS;
  }
  if (s->n >= CEL_FILA) cel_fila_fundir_cheia(s);
  s->q[s->n++] = *it;
  (void)reduzido; (void)minimos; (void)semente;
  return 0;
}
// Proximo da fila: Platina > Alto > Comum, FIFO por nivel. -1 se vazia.
CEL_FN int cel_fila_proximo(const CelEstado *s) {
  int best = -1;
  for (int i = 0; i < s->n; i++)
    if (best < 0 || cel_item_prio(&s->q[i]) > cel_item_prio(&s->q[best])) best = i;
  return best;
}
// Um quadro: promove (no quadro SEGUINTE ao fim da anterior) e anda a ativa.
CEL_FN int cel_estado_passo(CelEstado *s, float dt, int reduzido, int minimos, uint32_t semente) {
  if (!s->at.ativa) {
    int i = cel_fila_proximo(s);
    if (i < 0) return 0;
    CelItem it = s->q[i];
    cel_fila_remover(s, i);
    cel_iniciar(&s->at, &it, reduzido, minimos, semente);
    return 1;
  }
  return cel_passo(&s->at, dt);
}

#ifndef NV_CELEB_SOMENTE_LOGICA
// ====================================================================== COLA
// Daqui para baixo so compila dentro de conquistas.c (usa cor/texto/emblema/
// relogio/ESCALA_REAL_*, estaticos dele).
static CelEstado cel;
static int celApiceGravado;
// Gancho do duck -12 dB e do som Platina (player.c define o simbolo forte de duck).
__attribute__((weak)) void player_duck_conquista(float db) { (void)db; }
__attribute__((weak)) void player_som_platina(void) {}
static float celDuckEnviado;

static void celAudio(float db) {                 // so quando muda; 0 dB no encerramento
  if (db == celDuckEnviado) return;
  celDuckEnviado = db;
  player_duck_conquista(db);
}

int conquistas_aviso_aberto(void) { return cel.at.ativa || cel.n > 0; }

int conquistas_aviso_recente(const char *chave, unsigned janelaMs) {
  unsigned dt;
  if (!avArmadoMs) return 0;
  dt = agoraMonoMs() - avArmadoMs;
  if (dt > janelaMs) return 0;
  if (chave && chave[0] && strcmp(avChave, chave)) return 0;
  return 1;
}

void conquistas_aviso_fechar(void) {
  memset(&cel, 0, sizeof cel);
  celApiceGravado = 0;
  celAudio(0.0f);                                  // saida do player = 0 dB no mesmo quadro
}

static void celPersistirAvisados(const CelItem *it) {
  CqEstado s;
  cqd_carregar(&s);
  if (it->n > 1) {
    cqregra_marcar_avisados(&s);
  } else {
    int marcou = 0;
    for (int k = 0; k < it->nE; k++) {
      for (int i = 0; i < s.n; i++) {
        if (!strcmp(s.e[i].chave, it->e[k].chave) && s.e[i].avisado < s.e[i].nivel) {
          s.e[i].avisado = s.e[i].nivel;
          marcou = 1;
        }
      }
    }
    if (!marcou) cqregra_marcar_avisados(&s);
  }
  cqd_gravar(&s);
}

// Familia completa: >=3 emblemas na familia e todos no nivel maximo.
static int celFamiliaCompleta(const CqEstado *s, int familia) {
  int n = 0;
  for (int i = 0; i < s->n; i++) {
    if (s->e[i].familia != familia) continue;
    if (s->e[i].nivel < CQ_NIVEIS) return 0;
    n++;
  }
  return n >= 3;
}

// `refrescar` = 0 quando a atualizacao pesada (leitura dos arquivos de historico/progresso)
// JA rodou na thread do gatilho de 95%: aqui so sobra ler/gravar o estado pequeno.
// Decisao #6: NAO marca avisado no t=0 (so ao atingir o apice 320/600/1000 ms).
static void celArmar(int refrescar, int semVideo) {
  CqEstado s;
  int i, n;
  CelItem it;
  if (!ajustes_conquistas_aviso()) return;
  if (refrescar) cqd_atualizar_local();
  cqd_carregar(&s);
  n = cqregra_pendentes(&s);
  if (n <= 0) return;
  i = cqregra_proximo_aviso(&s);
  if (i < 0) return;
  // Evita dois avisos pos-creditos no mesmo evento caso caca.c ja tenha disparado.
  if (caca_aviso_recente(s.e[i].chave, 5000u) || caca_aviso_recente(NULL, 1500u)) {
    cqregra_marcar_avisados(&s);
    cqd_gravar(&s);
    return;
  }
  memset(&it, 0, sizeof it);
  snprintf(avChave, sizeof avChave, "%s", s.e[i].chave);
  snprintf(it.chave, sizeof it.chave, "%s", s.e[i].chave);
  avArmadoMs = agoraMonoMs();
  it.n = n;
  it.familia = s.e[i].familia;
  it.semVideo = semVideo ? 1 : 0;
  it.nivel = cel_nivel_ui(s.e[i].nivel, celFamiliaCompleta(&s, s.e[i].familia));
  it.faixa = cel_faixa(cqd_raridade(s.e[i].chave), s.e[i].familia);
  it.e[0] = s.e[i];
  it.nE = 1;
  // Evita reenfileirar o mesmo emblema ja ativo no mesmo nivel antes do apice.
  if (cel.at.ativa && !strcmp(cel.at.it.chave, it.chave) && cel.at.nivel >= it.nivel)
    return;
  if (n == 1) {
    const CqEntrada *e = &s.e[i];
    int nv = e->nivel < 1 ? 1 : e->nivel > CQ_NIVEIS ? CQ_NIVEIS : e->nivel;
    snprintf(it.titulo, sizeof it.titulo, i18n("Nível %d · %s"), nv, i18n(PASSOS_REGUA[nv - 1]));
    CacaInfo ci;
    int idx = caca_por_chave(e->chave);
    if (idx >= 0 && caca_info(idx, &ci) && strcmp(e->nome, ci.nome))
      snprintf(it.sub, sizeof it.sub, "%s · %s", i18n(e->nome), ci.nome);
    else
      snprintf(it.sub, sizeof it.sub, "%s", i18n(e->nome));
  } else {
    // Agregacao «N conquistas novas»: maior nivel e faixa mais rara do grupo.
    snprintf(it.titulo, sizeof it.titulo, i18n("%d conquistas novas"), n);
    it.sub[0] = 0;
    while (it.nE < 3) {
      s.e[i].avisado = s.e[i].nivel;
      i = cqregra_proximo_aviso(&s);
      if (i < 0) break;
      it.e[it.nE++] = s.e[i];
      int nv = cel_nivel_ui(s.e[i].nivel, 0), fx = cel_faixa(cqd_raridade(s.e[i].chave), s.e[i].familia);
      if (nv > it.nivel) it.nivel = nv;
      if (fx > it.faixa) it.faixa = fx;
    }
    for (int j = 0; j < it.nE; j++) {
      const CqEntrada *e = &it.e[j];
      const char *nome = i18n(e->avisado ? PASSOS_REGUA[e->nivel - 1] : e->nome);
      size_t usado = strlen(it.sub);
      if (usado + strlen(nome) + 5 > sizeof it.sub) break;
      snprintf(it.sub + usado, sizeof it.sub - usado, "%s%s", j ? " · " : "", nome);
    }
  }
  cel_armar(&cel, &it, ajustes_animacoes_reduzidas(), gfx_efeitos_minimos(), avArmadoMs | 1u);
}
void conquistas_aviso_armar(void) { celArmar(1, 1); }
void conquistas_aviso_armar_pronto(void) { celArmar(0, 0); }

// Back/OK: Platina captura so o 1o; Comum/Alto saem pelo valor visual e a
// tecla segue ao player. D-pad e tudo o mais: sempre ao player.
int conquistas_aviso_evento(const SDL_Event *e) {
  if (!cel.at.ativa || e->type != SDL_KEYDOWN || e->key.repeat) return 0;
  SDL_Keycode k = e->key.keysym.sym;
  int voltar = k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE ||
               e->key.keysym.scancode == NV_SCANCODE_BACK;
  int ok = k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE;
  if (!voltar && !ok) return 0;
  return cel_tecla(&cel.at);
}

static void celPasso(float dt) {
  int red = ajustes_animacoes_reduzidas();
  int ativaAntes = cel.at.ativa;
  cel_estado_passo(&cel, dt, red, gfx_efeitos_minimos(), avArmadoMs | 1u);
  if (!ativaAntes && cel.at.ativa) celApiceGravado = 0;
  if (cel.at.ativa && cel.at.apiceAtingido && !celApiceGravado) {
    celPersistirAvisados(&cel.at.it);
    celApiceGravado = 1;
  }
  if (cel.at.ativa && cel.at.nivel == CEL_PLATINA && !cel.at.saindo && !cel.at.skip &&
      !cel.at.somTocado && cel.at.ms >= 1000.0f) {
    cel.at.somTocado = 1;
    player_som_platina();
  }
  if (!cel.at.ativa) celApiceGravado = 0;
  if (cel.at.ativa || ativaAntes) celAudio(cel.at.ativa ? cel.at.duck : 0.0f);
}

static int celCristalMetal(int faixa) {
  if (faixa == CEL_FX_RARA) return CR_METAL_OURO;
  if (faixa == CEL_FX_LENDARIA) return CR_METAL_PLATINA;
  return CR_METAL_COMUM;
}

static int celMetal(int faixa, float *r, float *g, float *b) {   // ouro (Rara) / platina (Lendaria)
  if (faixa == CEL_FX_RARA) { *r = 0.961f; *g = 0.725f; *b = 0.243f; return 1; }
  if (faixa == CEL_FX_LENDARIA) { *r = 0.953f; *g = 0.961f; *b = 0.969f; return 1; }
  *r = *g = *b = 1.0f;
  return 0;
}

static void celDesenharEmblemas(const CelAtiva *c, float cx, float cy, float lado, float a) {
  int nv = c->it.e[0].nivel > 0 ? c->it.e[0].nivel : (c->nivel == CEL_PLATINA ? 5 : (c->nivel == CEL_ALTO ? 4 : 1));
  cristal_desenhar(cx - lado * 0.5f, cy - lado * 0.5f, lado,
                   c->it.e[0].familia, nv, celCristalMetal(c->faixa), a);
}

// Cartao Ilha (Comum, niveis 1-3): 640 px em (1232,31), borda direita 1872.
static void celDesenharComum(const CelAtiva *c) {
  float ilha = c->cam.ilha * (c->reduzido ? 1.0f : c->x);
  float a = c->cam.pres * (c->reduzido ? c->x : 1.0f);
  float w = c->reduzido ? 640.0f : 173.0f + (640.0f - 173.0f) * ilha;
  float h = c->reduzido ? 200.0f : 64.0f + 136.0f * ilha;
  float x = 1872.0f - w, y = 31.0f;
  float ca = a * (c->reduzido ? 1.0f : f07_c01(c->x * 4.0f));
  if (ca < 0.002f) return;
  GfxRect r = {x, y, w, h};
  t21_ilha(r, 36.0f, ca);
  relogio(1860, 41, 1, ca);
  float sa = c->cam.seloA * ca;
  if (sa < 0.002f) return;
  GfxRect clip = r;
  GfxRecorteAnt rec = gfx_recorte_dentro(clip.x, clip.y, clip.w, clip.h);
  float lado = 96.0f * c->cam.seloEsc;
  float ex = 1232.0f + 24.0f, ey = 97.0f + (96.0f - lado) * 0.5f;
  celDesenharEmblemas(c, ex + 48.0f, ey + lado * 0.5f, lado, sa);
  float tx = 1232.0f + 140.0f, tw = 1848.0f - tx;
  texto(PAPEL(CAPTION), i18n("Conquista nova"), tx, 104, tw, SEC, sa);
  texto(PAPEL(TITLE), c->it.titulo, tx, 128, tw, PRI, sa);
  texto(PAPEL(CAPTION), c->it.sub, tx, 168, tw, SEC, sa);
  gfx_recorte_voltar(rec);
  if (!c->reduzido && c->cam.fio > 0.0f)
    plrui_trilho((GfxRect){1256, 206, 592, 2}, c->cam.fio, 1, 1, 1, sa);
}

static void celDesenharParticulas(const CelAtiva *c, float tr, float tg, float tb, float x) {
  for (int i = 0; i < c->nPart; i++) {
    const CelPart *p = &c->p[i];
    float al = cel_part_alfa(p) * x;
    if (al < 0.01f) continue;
    float s = 4.0f + 2.0f * (1.0f - p->idade / p->vida);
    gfx_cor((GfxRect){p->x - s * 0.5f, p->y - s * 0.5f, s, s}, 0.5f, tr, tg, tb, 0.9f * al);
  }
}

// Alto (nivel 4) e Platina (nivel 5): selo grande no centro sobre o video.
static void celDesenharSelo(const CelAtiva *c) {
  float x = c->x, red = c->reduzido;
  float cy = c->nivel == CEL_PLATINA ? 420.0f : CEL_CY;
  float dim = c->semVideo ? 0.0f : (c->cam.dim * x);
  if (dim > 0.002f) gfx_cor((GfxRect){0, 0, NV_TELA_W, CEL_LIM_Y}, 0.0f, 0, 0, 0, dim);   // nunca cobre a barra
  float tr, tg, tb;
  celMetal(c->faixa, &tr, &tg, &tb);
  float cr, cg, cb;
  cristal_cor_ativa(c->it.e[0].familia, c->it.e[0].nivel > 0 ? c->it.e[0].nivel : 5,
                    celCristalMetal(c->faixa), &cr, &cg, &cb);
  float ba = c->cam.brilho * x * (c->nivel == CEL_PLATINA ? 0.85f : 0.7f);
  if (!red && ba > 0.002f) {                          // brilho 580 + vinheta 1200x760
    gfx_rect((GfxRect){360.0f, cy - 280.0f, 1200.0f, 760.0f}, 0, GFX_SOMBRA, 0.5f, 0.0f, 0.0f, 0.5f, 0, 0, 0, 0.35f * ba);
    gfx_rect((GfxRect){670.0f, cy - 290.0f, 580.0f, 580.0f}, 0, GFX_SOMBRA, 0.5f, 0.0f, 0.0f, 0.5f, cr, cg, cb, 0.55f * ba);
  }
  if (!red && c->nivel == CEL_PLATINA && c->cam.pecas >= 0.0f && c->cam.pecas < 1.0f) {
    float r = c->cam.pecasR0 * (1.0f - c->cam.pecas);
    for (int k = 0; k < 8; k++) {                      // 8 facetas triangulares de cristal convergindo
      float ang = (float)k * 0.78539816f;
      float px = CEL_CX + cosf(ang) * r, py = cy + sinf(ang) * r;
      cristal_peca_desenhar(px, py, 120.0f, k, 0.92f * x);
    }
  }
  float lado = (c->nivel == CEL_PLATINA ? 300.0f : 260.0f) * (red ? 1.0f : c->cam.seloEsc);
  float sa = c->cam.seloA * x * (red ? c->cam.pres : 1.0f);
  if (sa > 0.002f)
    celDesenharEmblemas(c, CEL_CX, cy, lado, sa);
  if (!red && c->cam.clarao > 0.002f)                  // clarao unico no selo formado
    gfx_rect((GfxRect){CEL_CX - 360.0f, cy - 360.0f, 720.0f, 720.0f}, 0, GFX_SOMBRA,
             0.5f, 0.0f, 0.0f, 0.5f, 1, 1, 1, c->cam.clarao * x * 2.0f);
  if (!red) celDesenharParticulas(c, tr, tg, tb, x);
  float ta = c->cam.textoA * x * (red ? c->cam.pres : 1.0f);
  if (ta > 0.002f) {
    TxtEstilo cap = PAPEL(CAPTION), tit = PAPEL(TITLE);
    float yTit = c->nivel == CEL_PLATINA ? 668.0f : 644.0f;
    centro(cap, i18n("Conquista nova"), (GfxRect){610, yTit - 32.0f, 700, 24}, SEC, ta);
    centro(tit, c->it.titulo, (GfxRect){610, yTit, 700, 40}, PRI, ta);
    if (c->it.sub[0]) centro(cap, c->it.sub, (GfxRect){610, yTit + 48.0f, 700, 24}, SEC, ta);
  }
  if (!red && c->cam.fio > 0.0f && ta > 0.002f)
    plrui_trilho((GfxRect){760, 800, 400, 2}, c->cam.fio, 1, 1, 1, ta);
}

void conquistas_aviso_desenhar(void) {
  if (!cel.at.ativa || aberto) return;
  ESCALA_REAL_INI();
  if (cel.at.nivel == CEL_COMUM) celDesenharComum(&cel.at);
  else celDesenharSelo(&cel.at);
  ESCALA_REAL_FIM();
}
#endif  // NV_CELEB_SOMENTE_LOGICA
#endif
