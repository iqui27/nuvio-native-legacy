// Celebracao de conquista (Fluxo 07 · Lote 6, Adendo A). Incluido por
// conquistas.c (compila nas 7 plataformas junto dele; sem arquivo novo no
// Makefile). Duas metades:
//   1. LOGICA PURA (sem SDL/GL): niveis, faixas, prazos, camadas por relogio,
//      fila de 6 vagas, retarget, interrupcao, particulas, duck. Testada em
//      tests/f07_polido_anim.c com -DNV_CELEB_SOMENTE_LOGICA.
//   2. COLA E DESENHO (precisa dos helpers estaticos de conquistas.c) e a API
//      conquistas_aviso_* (inclusive liberacao ao trocar de player).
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
#include "relogiocap.h"

#define CEL_FN static __attribute__((unused))
#ifndef CEL_ROTULAR
#define CEL_ROTULAR(it) ((void)(it))   // a cola formata "N conquistas novas"
#endif

#define CEL_FILA      6
#define CEL_PART_MAX  128
#define CEL_CX        960.0f           // centro do selo
#define CEL_CY        420.0f           // A-02..A-09, A-12: centro do cristal nas poses
#define CEL_LIM_Y     1000.0f          // barra do player: nada acima dela morre abaixo

enum { CEL_COMUM = 0, CEL_ALTO = 1, CEL_PLATINA = 2 };
enum { CEL_FX_COMUM = 0, CEL_FX_RARA = 1, CEL_FX_LENDARIA = 2 };

typedef struct {
  char chave[CQ_CHAVE_MAX + 1];
  int nivel, faixa, n, familia, semVideo;
  CqEntrada e[3];
  int nE;
  // O resumo so mostra tres cristais. Guarde as chaves restantes para
  // confirmar apenas o grupo exibido, sem consumir outros itens da fila.
  struct { char chave[CQ_CHAVE_MAX + 1]; unsigned char nivel; } demais[CQ_MAX - 3];
  int nDemais;
  char titulo[192], sub[192], rotulo[192];
} CelItem;

// Camadas (valores visuais de um quadro). Tudo 0..1 exceto escala/raio.
typedef struct {
  float dim, seloA, seloEsc, brilho, textoA, pecas, pecasR0, pecasA, ilha, fio, clarao, pres;
} CelCam;

typedef struct { float x, y, vx, vy, vida, idade, lado; } CelPart;

typedef struct {
  int ativa;
  CelItem it;
  int nivel, faixa, reduzido, minimos, semVideo;
  int apiceAtingido, somTocado, somCortado, somPreparado, somFalhou;
  float ms, prazo;                 // relogio da celebracao e prazo total (ms)
  int retarget; float rtMs; CelCam rtDe;
  int skip; float skipMs; CelCam skipDe;      // Platina: 1o Back/OK
  int saindo; float saiMs, saiDur, saiDe;            // saida por interrupcao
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
  int n = nivel == CEL_PLATINA ? (faixa == CEL_FX_LENDARIA ? CEL_PART_MAX : faixa == CEL_FX_RARA ? 96 : 64)
        : nivel == CEL_ALTO ? (faixa == CEL_FX_LENDARIA ? 48 : faixa == CEL_FX_RARA ? 24 : 0) : 0;
  return minimos ? n / 2 : n;
}
// Janela de nascimento das particulas (ms do relogio da camada).
CEL_FN void cel_part_janela(int nivel, float *ini, float *fim) {
  // A-05: todas vivas aos 1700 ms; terminam de cair ate o assentamento.
  if (nivel == CEL_PLATINA) { *ini = 1100.0f; *fim = 1400.0f; }
  else { *ini = *fim = 600.0f; }  // A-08 e A-09: rajada no apice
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
    c.pecasA = 1.0f - f07_jan(pms, 600.0f, 1100.0f);
    c.pecas = f07_curva_B(f07_jan(ms, 0.0f, retarget ? 300.0f : 600.0f));
    c.seloA = f07_jan(pms, 500.0f, 700.0f);
    c.seloEsc = retarget ? 1.0f : 0.85f + 0.15f * f07_curva_B(f07_jan(pms, 500.0f, 1000.0f));
    float u = pms - 920.0f;                    // clarao unico, 280 ms (80 + 200)
    c.clarao = (u < 0.0f || u >= 280.0f) ? 0.0f
             : (u < 80.0f ? 0.35f * cel_easeout(u / 80.0f) : 0.35f * (1.0f - cel_easeout((u - 80.0f) / 200.0f)));
    c.brilho = f07_jan(pms, 0.0f, 440.0f) * (1.0f - 0.4f * f07_jan(pms, 1700.0f, 3200.0f));
    c.textoA = f07_jan(pms, 920.0f, 1120.0f);
    c.fio = 1.0f - f07_jan(ms, retarget ? 600.0f : 3200.0f, tFimFio);
  }
  return c;
}
CEL_FN CelCam cel_cam_lerp(const CelCam *a, const CelCam *b, float t) {
  CelCam o = *b;
  o.pres = a->pres + (b->pres - a->pres) * t;
  o.dim = a->dim + (b->dim - a->dim) * t;
  o.seloA = a->seloA + (b->seloA - a->seloA) * t;
  o.seloEsc = a->seloEsc + (b->seloEsc - a->seloEsc) * t;
  o.brilho = a->brilho + (b->brilho - a->brilho) * t;
  o.textoA = a->textoA + (b->textoA - a->textoA) * t;
  o.fio = a->fio + (b->fio - a->fio) * t;
  o.clarao = a->clarao + (b->clarao - a->clarao) * t;
  if (a->pecas >= 0.0f && b->pecas >= 0.0f) {
    o.pecas = a->pecas + (b->pecas - a->pecas) * t;
    o.pecasA = a->pecasA + (b->pecasA - a->pecasA) * t;
    o.pecasR0 = a->pecasR0 + (b->pecasR0 - a->pecasR0) * t;
  }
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
  c->x = c->saiDe = 1.0f;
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
  if (c->nivel != CEL_PLATINA || c->semVideo) { c->duck = 0.0f; return; }
  if ((c->saindo || c->skip) && !c->duckSolta) {
    c->duckSolta = 1;
    c->duckSoltaDe = c->duck;
    c->duckSoltaMs = 0.0f;
  }
  if (c->duckSolta) {
    c->duckSoltaMs += dt * 1000.0f;
    c->duck = c->duckSoltaDe * (1.0f - f07_jan(c->duckSoltaMs, 0.0f, 300.0f));
  } else {
    c->duck = cel_duck_natural(c->ms);
  }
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
// Ate tres cristais usam o registro completo. Os outros membros tambem
// participam da fila e do apice, identificados por chave e nivel real.
CEL_FN void cel_membro_incluir(CelItem *it, const char *chave, int nivel, const CqEntrada *e) {
  for (int i = 0; i < it->nE; i++) {
    CqEntrada *atual = &it->e[i];
    if (strcmp(atual->chave, chave)) continue;
    if (nivel > atual->nivel) {
      if (e) *atual = *e;
      else atual->nivel = nivel;
    }
    return;
  }
  for (int i = 0; i < it->nDemais; i++) {
    if (strcmp(it->demais[i].chave, chave)) continue;
    if (nivel > it->demais[i].nivel) it->demais[i].nivel = (unsigned char)nivel;
    return;
  }
  if (e && it->nE < 3) it->e[it->nE++] = *e;
  else if (it->nDemais < CQ_MAX - 3) {
    memcpy(it->demais[it->nDemais].chave, chave, sizeof it->demais[0].chave);
    it->demais[it->nDemais++].nivel = (unsigned char)nivel;
  }
}
CEL_FN void cel_membro(CelItem *it, const CqEntrada *e) {
  cel_membro_incluir(it, e->chave, e->nivel, e);
}
CEL_FN void cel_juntar_membros(CelItem *a, const CelItem *b) {
  for (int i = 0; i < b->nE; i++) cel_membro(a, &b->e[i]);
  for (int i = 0; i < b->nDemais; i++)
    cel_membro_incluir(a, b->demais[i].chave, b->demais[i].nivel, NULL);
  a->n = a->nE + a->nDemais;
}
CEL_FN int cel_nivel_agendado(const CelItem *it, const char *chave) {
  for (int k = 0; k < it->nE; k++)
    if (!strcmp(it->e[k].chave, chave)) return it->e[k].nivel;
  for (int k = 0; k < it->nDemais; k++)
    if (!strcmp(it->demais[k].chave, chave)) return it->demais[k].nivel;
  return 0;
}
CEL_FN int cel_tem_membro_comum(const CelItem *a, const CelItem *b) {
  if (a->chave[0] && !strcmp(a->chave, b->chave)) return 1;
  for (int i = 0; i < b->nE; i++)
    if (cel_nivel_agendado(a, b->e[i].chave)) return 1;
  for (int i = 0; i < b->nDemais; i++)
    if (cel_nivel_agendado(a, b->demais[i].chave)) return 1;
  return 0;
}
// Retarget Alto -> Platina no mesmo credito: nao reinicia, o selo vira o centro.
CEL_FN int cel_retarget(CelAtiva *c, const CelItem *it) {
  if (!c->ativa || c->nivel != CEL_ALTO || it->nivel != CEL_PLATINA || c->saindo) return 0;
  int outro = !cel_tem_membro_comum(&c->it, it);
  if (outro && (c->semVideo || it->semVideo || c->ms >= 600 || !c->it.e[0].ganho ||
                c->it.e[0].ganho != it->e[0].ganho)) return 0;
  c->rtDe = c->cam;
  c->nivel = CEL_PLATINA;
  // A Platina e a nova pose. Leve tambem todos os membros do Alto
  // ao apice, inclusive se a chave promovida nao era a representante.
  CelItem destino = *it;
  cel_juntar_membros(&destino, &c->it);
  if (c->it.n > 1 || it->n > 1) CEL_ROTULAR(&destino);
  c->it = destino;
  c->faixa = it->faixa > c->faixa ? it->faixa : c->faixa;
  c->it.faixa = c->faixa;
  c->apiceAtingido = 0;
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
  if (c->skip && !c->saindo) {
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
  if (c->saindo && (!c->skip || c->skipMs < 400.0f)) {
    // O segundo Back e a saida de Comum/Alto congelam a pose que estava na tela.
    base = c->cam;
  } else if (c->skip) {
    CelCam fim = cel_cam_base(c->nivel, 3200.0f, c->prazo, c->reduzido, 0);
    fim.clarao = 0.0f; fim.pecasR0 = 0.0f; fim.fio = 1.0f; fim.pres = 1.0f;
    float t = c->reduzido ? f07_jan(c->skipMs, 0.0f, F07_REDUZIDO_MS)
                          : f07_curva_B(f07_jan(c->skipMs, 0.0f, 400.0f));
    base = cel_cam_lerp(&c->skipDe, &fim, t);
  } else if (c->retarget && c->rtMs < 400.0f) {
    float t = c->reduzido ? f07_jan(c->rtMs, 0.0f, F07_REDUZIDO_MS) : f07_curva_B(f07_jan(c->rtMs, 0.0f, 400.0f));
    base.dim = cel_dim_max(CEL_PLATINA);
    base.seloA = base.seloEsc = 1.0f;
    base = cel_cam_lerp(&c->rtDe, &base, t);
  }
  if (c->minimos && !c->reduzido) base.brilho = 1.0f;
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
  c->x = fminf(xNat, c->saiDe) * xInt;
  // particulas
  float pms = c->retarget ? c->ms + 300.0f : c->ms;
  if (!c->reduzido && !c->saindo && !c->skip && c->spawnTotal > 0) {
    float ini, fim;
    cel_part_janela(c->nivel, &ini, &fim);
    int alvo = (int)(c->spawnTotal * f07_jan(pms, ini, fim) + 0.5f);
    while (c->spawnados < alvo && c->nPart < CEL_PART_MAX) {
      CelPart *p = &c->p[c->nPart++];
      float ang = cel_rand(c) * 6.2831853f, sp = 280.0f + 140.0f * cel_rand(c);
      // As faiscas nascem em torno do selo, nunca em cima da gravura.
      float raio = c->nivel == CEL_ALTO ? 170.0f + 370.0f * cel_rand(c)
                                       : 150.0f + 110.0f * cel_rand(c);
      // Limite de nascimento conforme a trajetoria ate o apice.
      // Com a gravidade de 600 px/s², nem a primeira faisca para baixo
      // cruza o trilho antes da ultima nascer.
      float nascimento = ini + (fim - ini) * (c->spawnados + .5f) / c->spawnTotal;
      float t = c->nivel == CEL_PLATINA ? (1700.0f - nascimento) * .001f : 0;
      float dy = sinf(ang), queda = 300.0f * t * t;
      float livre = dy < 0 ? CEL_CY + queda : CEL_LIM_Y - CEL_CY - queda;
      float limite = fminf(560.0f, (livre - 5) / fmaxf(.01f, fabsf(dy)));
      raio = fminf(raio, limite - sp * t);
      p->x = CEL_CX + cosf(ang) * raio;
      p->y = CEL_CY + dy * raio;
      p->vx = cosf(ang) * sp;
      p->vy = dy * sp;
      p->lado = 3.0f + 5.0f * cel_rand(c);
      // Nascimentos em 1100..1400 deixam 1,2..1,5 s ate o
      // assentamento. O ultimo quadro vivo e anterior a 2600 ms.
      p->vida = c->nivel == CEL_ALTO ? 1.2f : 1.2f + (fim - nascimento) * .001f * cel_rand(c);
      p->idade = fmaxf(0, pms - nascimento) * .001f - dt;
      c->spawnados++;
    }
  }
  for (int i = 0; i < c->nPart;) {                              // atualiza e compacta
    CelPart *p = &c->p[i];
    p->idade += dt;
    if (p->idade > 0.0f) {
      float passo = fminf(dt, p->idade);
      p->x += p->vx * passo;
      p->y += (p->vy + 300.0f * passo) * passo;
      p->vy += 600.0f * passo;
    }
    if (p->idade >= p->vida || p->y + p->lado * .5f > CEL_LIM_Y ||
        pms >= (c->nivel == CEL_PLATINA ? 2600.0f : 1800.0f)) {
      *p = c->p[--c->nPart];
      continue;
    }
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
  if (a->n == 1 && b->n == 1 && cel_tem_membro_comum(a, b)) {
    // O nivel do emblema pode subir sem mudar a classe da animacao.
    if (b->e[0].nivel < a->e[0].nivel || b->nivel < a->nivel) return;
    int faixa = a->faixa;
    *a = *b;
    if (faixa > a->faixa) a->faixa = faixa;
    return;
  }
  int preferir = b->faixa >= a->faixa;
  cel_juntar_membros(a, b);
  if (b->nivel > a->nivel) a->nivel = b->nivel;
  if (b->faixa > a->faixa) a->faixa = b->faixa;
  if (preferir) {
    memcpy(a->chave, b->chave, sizeof a->chave);
    memcpy(a->rotulo, b->rotulo, sizeof a->rotulo);
    memcpy(a->sub, b->sub, sizeof a->sub);
    a->familia = b->familia;
  }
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
  // Uma evolucao pode atualizar varios membros, ate em vagas distintas.
  // A fila conserva a posicao mais antiga e uma so copia de cada chave.
  int vaga = -1;
  for (int i = 0; i < s->n; i++) {
    if (!cel_tem_membro_comum(&s->q[i], it)) continue;
    if (vaga < 0) vaga = i;
    else {
      cel_item_fundir(&s->q[vaga], &s->q[i]);
      cel_fila_remover(s, i--);
    }
  }
  if (vaga >= 0) {
    cel_item_fundir(&s->q[vaga], it);
    it = &s->q[vaga];
  }
  if (cel_retarget(&s->at, it)) {
    if (vaga >= 0) cel_fila_remover(s, vaga);
    return 1;
  }
  if (s->at.ativa && s->at.nivel < CEL_PLATINA && it->nivel == CEL_PLATINA && !s->at.saindo) {
    s->at.saindo = 1; s->at.saiMs = 0.0f; s->at.saiDur = 180.0f;  // atual sai em 180 ms
    if (s->at.reduzido) s->at.saiDur = F07_REDUZIDO_MS;
  }
  if (vaga >= 0) return 2;
  if (s->n >= CEL_FILA) {
    for (int i = 0; i < s->n; i++) {
      if (s->q[i].nivel == it->nivel && s->q[i].n > 1) {
        cel_item_fundir(&s->q[i], it);
        return 2;
      }
    }
    cel_fila_fundir_cheia(s);
  }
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
#include "okgesto.h"
#include "teclavoltar.h"
#include "perfisessao.h"

static CelEstado cel;
static int celApiceGravado;
static int celOculta, celPerfil;
static uint64_t celSessao;
static OkGesto celOk;

static int celDonoAtual(void) {
  return nv_perfil_sessao_atual(celSessao) && perfis_ativo() == celPerfil;
}
// As provas isoladas também compilam sem o player. Na aplicação, os
// símbolos fortes de player.c controlam o ganho e a saída de áudio SDL.
__attribute__((weak)) int player_som_platina_preparar(void) { return 1; }
__attribute__((weak)) int player_som_platina_pronto(void) { return 1; }
__attribute__((weak)) void player_som_platina_liberar(void) {}
__attribute__((weak)) void player_duck_conquista(float db) { (void)db; }
__attribute__((weak)) void player_som_platina(void) {}
__attribute__((weak)) void player_som_platina_parar(int fadeMs) { (void)fadeMs; }
static float celDuckEnviado;

static void celAudio(float db) {                 // so quando muda; 0 dB no encerramento
  if (db == celDuckEnviado) return;
  celDuckEnviado = db;
  player_duck_conquista(db);
}

int conquistas_aviso_aberto(void) { return (cel.at.ativa || cel.n > 0) && celDonoAtual(); }

int conquistas_aviso_recente(const char *chave, unsigned janelaMs) {
  unsigned dt;
  if (!avArmadoMs || !celDonoAtual()) return 0;
  dt = agoraMonoMs() - avArmadoMs;
  if (dt > janelaMs) return 0;
  if (chave && chave[0] && strcmp(avChave, chave)) return 0;
  return 1;
}

static void celCortarSom(int fadeMs) {
  if (!cel.at.ativa || !cel.at.somTocado || cel.at.ms >= 1900.0f) return;
  if (!cel.at.somCortado || !fadeMs) player_som_platina_parar(fadeMs);
  cel.at.somCortado = 1;
}

void conquistas_aviso_fechar(void) {
  celCortarSom(0);
  player_som_platina_liberar();
  memset(&cel, 0, sizeof cel);
  celApiceGravado = 0;
  celAudio(0.0f);                                  // saida do player = 0 dB no mesmo quadro
}

// Quem cobre a composicao tambem suspende o relogio. Antes do apice
// ela podera continuar normalmente. Um som ja iniciado nunca toca duas vezes.
void conquistas_aviso_suspender(int oculto) {
  celOculta = oculto != 0;
  if (!celOculta) return;
  if (cel.at.somPreparado) {
    celCortarSom(0);
    player_som_platina_liberar();
    cel.at.somPreparado = 0;
  }
  if (cel.at.somTocado) {
    cel.at.duckSolta = 1;
    cel.at.duckSoltaDe = cel.at.duck = 0;
  }
  celAudio(0);
}

void conquistas_aviso_player_saiu(void) {
  // Um proximo episodio pode abrir antes de a imagem terminar de sumir.
  // Solte o audio agora, sem aplicar outra rampa ao novo player.
  celAudio(0.0f);
  for (int i = 0; i < cel.n; i++) cel.q[i].semVideo = 1;
  CelAtiva *c = &cel.at;
  if (!c->ativa || c->semVideo) return;
  celCortarSom(0);
  player_som_platina_liberar();
  if (celOculta) {
    // Nao ha pose visivel para esmaecer. A fila continua no destino.
    memset(c, 0, sizeof *c);
    celApiceGravado = 0;
    return;
  }
  c->duckSolta = 1;
  c->duckSoltaDe = c->duck = 0.0f;
  c->saindo = 1;
  c->saiDe = c->x;
  c->saiMs = 0.0f;
  c->saiDur = c->reduzido ? F07_REDUZIDO_MS : NV_MOTION_EXIT_MS;
}

// No fio da interface, a troca de perfil tem preferencia. Se a trava
// estiver ocupada, o proximo quadro volta a tentar no mesmo perfil.
static int celGravar(const CqEstado *s) {
  if (nv_perfil_sessao_tentar(celSessao) != 1) return 0;
  int ok = perfis_ativo() == celPerfil && cqd_gravar(s);
  nv_perfil_sessao_destravar();
  return ok;
}
static int celPersistirAvisados(const CelItem *it) {
  CqEstado s;
  cqd_carregar(&s);
  int marcou = 0;
  for (int i = 0; i < s.n; i++) {
    CqEntrada *e = &s.e[i];
    int nv = cel_nivel_agendado(it, e->chave);
    if (nv > e->avisado && nv <= e->nivel) {
      e->avisado = nv;
      marcou = 1;
    }
  }
  return !marcou || celGravar(&s);
}

// Familia completa: >=3 emblemas na familia e todos no nivel maximo.
static int celFamiliaCompleta(const CqEstado *s, int familia) {
  int n = 0;
  for (int i = 0; i < s->n; i++) {
    if (s->e[i].familia != familia) continue;
    if (s->e[i].nivel < CQ_NIVEIS) return 0;
    n++;
  }
  return n >= 3 ? n : 0;
}

// Uma coleta pode conter os tres niveis. A fila agrupa somente os da
// mesma classe e a raridade (desempate pelo instante) escolhe o nome.
typedef struct { int indice, nivel, faixa, permil; long ganho; } CelCandidato;

static int celAntes(CelCandidato a, CelCandidato b) {
  if (a.nivel != b.nivel) return a.nivel > b.nivel;
  if (a.faixa != b.faixa) return a.faixa > b.faixa;
  if (a.permil >= 0 && b.permil >= 0 && a.permil != b.permil) return a.permil < b.permil;
  if (a.ganho != b.ganho) return a.ganho > b.ganho;
  return a.indice > b.indice;
}

static void celArmarGrupo(const CqEstado *s, const CelCandidato *ordem, int n, int semVideo) {
  CelItem it = {0};
  const CqEntrada *principal = &s->e[ordem[0].indice];
  snprintf(avChave, sizeof avChave, "%s", principal->chave);
  snprintf(it.chave, sizeof it.chave, "%s", principal->chave);
  avArmadoMs = agoraMonoMs();
  it.n = n;
  it.familia = principal->familia;
  it.semVideo = semVideo;
  int completa = celFamiliaCompleta(s, it.familia);
  it.nivel = ordem[0].nivel;
  int permil = ordem[0].permil;
  it.faixa = ordem[0].faixa;
  for (int j = 0; j < n; j++) cel_membro(&it, &s->e[ordem[j].indice]);
  if (n == 1 && !(it.semVideo && it.nivel == CEL_COMUM)) {
    const CqEntrada *e = &it.e[0];
    int nv = e->nivel;
    const char *fam = i18n(FAM[it.familia].nome);
    if (completa) {
      snprintf(it.titulo, sizeof it.titulo, i18n("%s · família completa"), fam);
      snprintf(it.sub, sizeof it.sub, i18n("Todas as %d conquistas da família, todas no nível %d"),
               completa, CQ_NIVEIS);
    } else {
      CacaInfo ci;
      int idx = caca_por_chave(e->chave);
      int temCaca = idx >= 0 && caca_info(idx, &ci);
      const char *nome = e->nome;
      const char *alvo = temCaca ? ci.nome : fam;
      if (it.familia == CQ_FAM_DIRETOR && !strncmp(e->chave, "dir:", 4) &&
          (!temCaca || !strcmp(nome, ci.nome))) {
        alvo = nome;
        nome = FAM[CQ_FAM_DIRETOR].l[0].nome;
      }
      char progresso[96];
      snprintf(progresso, sizeof progresso, i18n("%s · Nível %d"), i18n(nome), nv);
      if (nv >= 4) {
        snprintf(it.titulo, sizeof it.titulo, i18n("%s · %s"), progresso, i18n(PASSOS_REGUA[nv - 1]));
        snprintf(progresso, sizeof progresso, i18n("%d de %d vistos"), e->vistos, e->total);
        if (e->total > 0) snprintf(it.sub, sizeof it.sub, i18n("%s · %s"), alvo, progresso);
        else snprintf(it.sub, sizeof it.sub, "%s", alvo);
      } else {
        snprintf(it.titulo, sizeof it.titulo, "%s", progresso);
        snprintf(it.sub, sizeof it.sub, "%s", fam);
      }
    }
  } else if (n == 1) {
    const CqEntrada *e = &it.e[0];
    int nv = e->nivel < 1 ? 1 : e->nivel > CQ_NIVEIS ? CQ_NIVEIS : e->nivel;
    snprintf(it.titulo, sizeof it.titulo, i18n("Nível %d · %s"), nv, i18n(PASSOS_REGUA[nv - 1]));
    CacaInfo ci;
    int idx = caca_por_chave(e->chave);
    if (idx >= 0 && caca_info(idx, &ci) && strcmp(e->nome, ci.nome))
      snprintf(it.sub, sizeof it.sub, "%s · %s", i18n(e->nome), ci.nome);
    else
      snprintf(it.sub, sizeof it.sub, "%s", i18n(e->nome));
  } else {
    CEL_ROTULAR(&it);
    for (int j = 0; j < it.nE; j++) {
      const CqEntrada *e = &it.e[j];
      const char *nome = i18n(e->avisado ? PASSOS_REGUA[e->nivel - 1] : e->nome);
      size_t usado = strlen(it.sub);
      if (usado + strlen(nome) + 5 > sizeof it.sub) break;
      snprintf(it.sub + usado, sizeof it.sub - usado, "%s%s", j ? " · " : "", nome);
    }
  }
  // A faixa pode ser inferida pela familia. So ha percentual com amostra real.
  const char *rotulo = it.nivel == CEL_PLATINA ? i18n("Platina") : i18n("Conquista nova");
  if (permil >= 0 && it.faixa != CEL_FX_COMUM) {
    char raridade[128];
    const char *formato = it.faixa == CEL_FX_RARA ? i18n("Conquista rara · %d%% dos perfis")
                                                  : i18n("Conquista lendária · %d%% dos perfis");
    snprintf(raridade, sizeof raridade, formato, (permil + 5) / 10);
    if (it.nivel == CEL_PLATINA)
      snprintf(it.rotulo, sizeof it.rotulo, i18n("%s · %s"), rotulo, raridade);
    else snprintf(it.rotulo, sizeof it.rotulo, "%s", raridade);
  } else snprintf(it.rotulo, sizeof it.rotulo, "%s", rotulo);
  if (cel_armar(&cel, &it, ajustes_animacoes_reduzidas(), gfx_efeitos_minimos(), avArmadoMs | 1u) == 1)
    celApiceGravado = 0;
}
// O gatilho no player ja fez a leitura pesada. Em Perfil/Home a
// recuperacao tambem so consulta pendencias, sem importar historico.
static void celArmar(int refrescar, int semVideo) {
  CqEstado s;
  if (!celDonoAtual()) {
    conquistas_aviso_fechar();
    avArmadoMs = 0;
    avChave[0] = 0;
  }
  if (!ajustes_conquistas_aviso()) return;
  celSessao = nv_perfil_sessao_ler();
  celPerfil = perfis_ativo();
  if (refrescar) cqd_atualizar_local();
  cqd_carregar(&s);
  if (!celDonoAtual()) return;
  // Nao persista o filtro da fila. Uma Caca recente de outra chave
  // apenas adia o aviso. So a chave identificada como ja apresentada
  // pela Caca pode ser confirmada, e nunca antes do apice de um agendado.
  unsigned char agendado[CQ_MAX] = {0};
  int houveCaca = caca_aviso_recente(NULL, 5000u), confirmou = 0;
  for (int j = 0; j < s.n; j++) {
    CqEntrada *e = &s.e[j];
    if (e->nivel <= e->avisado) continue;
    int nv = cel.at.ativa ? cel_nivel_agendado(&cel.at.it, e->chave) : 0;
    for (int k = 0; k < cel.n; k++) {
      int fila = cel_nivel_agendado(&cel.q[k], e->chave);
      if (fila > nv) nv = fila;
    }
    agendado[j] = nv >= e->nivel;
    if (!nv && houveCaca && caca_aviso_recente(e->chave, 5000u)) {
      e->avisado = e->nivel;
      confirmou = 1;
    }
  }
  if (confirmou) celGravar(&s);
  if (houveCaca && caca_aviso_recente(NULL, 1500u)) return;
  CelCandidato pendentes[CQ_MAX];
  int n = 0;
  for (int j = 0; j < s.n; j++) {
    const CqEntrada *e = &s.e[j];
    if (agendado[j] || e->nivel <= e->avisado) continue;
    int permil = cqd_raridade(e->chave);
    CelCandidato a = {j, cel_nivel_ui(e->nivel, 0), cel_faixa(permil, e->familia), permil, e->ganho};
    int k = n++;
    while (k > 0 && celAntes(a, pendentes[k - 1])) {
      pendentes[k] = pendentes[k - 1];
      k--;
    }
    pendentes[k] = a;
  }
  for (int i = 0; i < n;) {
    int prox = i + 1;
    while (prox < n && pendentes[prox].nivel == pendentes[i].nivel) prox++;
    celArmarGrupo(&s, &pendentes[i], prox - i, semVideo);
    i = prox;
  }
}
void conquistas_aviso_armar(void) { celArmar(1, 1); }
void conquistas_aviso_armar_pronto(void) { celArmar(0, 0); }
void conquistas_aviso_recuperar(void) { celArmar(0, 1); }

// Back/OK: Platina captura so o 1o; Comum/Alto saem pelo valor visual e a
// tecla segue ao player. D-pad e tudo o mais: sempre ao player.
int conquistas_aviso_ok_retido(const SDL_Event *e) {
  // app_evento chama antes dos paineis que podem tomar o proximo KEYUP.
  return okgesto_filtrar(&celOk, e, -1, -1);
}
int conquistas_aviso_evento(const SDL_Event *e) {
  if (okgesto_filtrar(&celOk, e, -1, 1)) return 1;
  if (celOculta || !cel.at.ativa || !celDonoAtual() || e->type != SDL_KEYDOWN || e->key.repeat) return 0;
  SDL_Keycode k = e->key.keysym.sym;
  int voltar = nv_tecla_voltar(e);
  int ok = okgesto_tecla_ok(k);
  if (!voltar && !ok) {
    if (cel.at.nivel != CEL_PLATINA && (k == SDLK_LEFT || k == SDLK_RIGHT || k == SDLK_UP || k == SDLK_DOWN))
      cel_sair(&cel.at);
    return 0;
  }
  int capturou = cel_tecla(&cel.at);
  if (capturou && ok) okgesto_filtrar(&celOk, e, 1, 1);
  celCortarSom(150);
  return capturou;
}

// A saída abre durante a montagem, bem antes da rampa aos 880 ms.
// Se não estiver pronta a tempo, esta celebração segue silenciosa. Nunca
// reduza o áudio do filme nem dispare um som atrasado nesse caso.
static void celPassoSom(CelAtiva *c) {
  if (!c->ativa || c->nivel != CEL_PLATINA || c->ms >= 2100.f) {
    player_som_platina_liberar();
    return;
  }
  if (c->skip || c->saindo || c->somFalhou || c->somCortado) return;
  if (c->ms >= 1900.f) return;
  if (!c->somPreparado) {
    int pedido = player_som_platina_preparar();
    if (pedido < 0) goto semSom;
    c->somPreparado = pedido > 0;
  }
  // Se a saída anterior ainda está fechando, tente no próximo quadro.
  // A espera nunca prolonga a janela do ataque.
  if (c->ms < 880.f) return;
  if (c->somPreparado && player_som_platina_pronto()) {
    if (c->somTocado || c->ms < 1000.f) return;
    player_som_platina();
    if (player_som_platina_pronto()) {
      c->somTocado = 1;
      return;
    }
  }
semSom:
  celCortarSom(0);
  player_som_platina_liberar();
  c->somFalhou = c->duckSolta = 1;
  c->duckSoltaDe = c->duck = 0;
}

static void celPasso(float dt) {
  if (!cel.at.ativa && !cel.n) return;
  if (!celDonoAtual()) {
    conquistas_aviso_fechar();
    return;
  }
  if (celOculta) return;
  int red = ajustes_animacoes_reduzidas();
  int ativaAntes = cel.at.ativa;
  cel_estado_passo(&cel, dt, red, gfx_efeitos_minimos(), avArmadoMs | 1u);
  if (!ativaAntes && cel.at.ativa) celApiceGravado = 0;
  if (cel.at.ativa && cel.at.apiceAtingido && !celApiceGravado) {
    celApiceGravado = celPersistirAvisados(&cel.at.it);
  }
  celPassoSom(&cel.at);
  if (!cel.at.ativa) celApiceGravado = 0;
  if (cel.at.ativa || ativaAntes) celAudio(cel.at.ativa ? cel.at.duck : 0.0f);
}

// Geometria do atlas Rtf01. A Ilha do player (A-01, A-10, A-11) e compacta.
// Fora do player J-12/J-17 usam a versao larga, com ate tres cristais.
enum {
  NV_CEL_ILHA_Y = 31, NV_CEL_CAB_H = 64, NV_CEL_CAPSULA_W = (int)REL_W, NV_CEL_CAPSULA_H = (int)REL_H,
  NV_CEL_ILHA_W = 640, NV_CEL_ILHA_H = 176, NV_CEL_J_W = 700, NV_CEL_J_H = 200,
  NV_CEL_SELO_ILHA = 80, NV_CEL_SELO_J = 96, NV_CEL_SELO_ALTO = 260, NV_CEL_SELO_PLATINA = 300,
  NV_CEL_BRILHO = 820, NV_CEL_BRILHO_PECAS = 620, NV_CEL_FLASH = 720, NV_CEL_PECA = 120,
  NV_CEL_ANEL_ALTO = 350, NV_CEL_ANEL_EXTERNO = 398, NV_CEL_ANEL_PLATINA = 376,
  NV_CEL_ROTULO_ALTO = 616, NV_CEL_ROTULO_PLATINA = 668, NV_CEL_ROTULO_H = 34,
  NV_CEL_FIO_W = 400, NV_CEL_FIO_ALTO = 800, NV_CEL_FIO_PLATINA = 900
};

static GfxRect celQuadrado(float cx, float cy, float lado) {
  return (GfxRect){cx - lado * .5f, cy - lado * .5f, lado, lado};
}

static void celAnel(float cx, float cy, float lado, float esp, float a) {
  gfx_anel(celQuadrado(cx, cy, lado), .5f, esp, GFX_TOK_RGB(NV_C_AC_GRAFITE), a);
}

static int celCristalMetal(const CelAtiva *c) {
  if (c->nivel == CEL_PLATINA || c->faixa == CEL_FX_LENDARIA) return CR_METAL_PLATINA;
  return c->faixa == CEL_FX_RARA ? CR_METAL_OURO : CR_METAL_COMUM;
}

static void celCristal(const CelAtiva *c, int i, float cx, float cy, float lado, float a) {
  const CqEntrada *e = &c->it.e[i];
  int nv = c->nivel == CEL_PLATINA ? CQ_NIVEIS : e->nivel;
  int metal = celCristalMetal(c);
  cristal_desenhar(cx - lado * .5f, cy - lado * .5f, lado, e->familia, nv, metal, a);
}

static void celFio(float x, float y, float w, float fracao, float a) {
  GfxRect trilho = {x, y, w, NV_SP_FLOW00_HAIRLINE};
  cor(trilho, 0, NV_C_AC_BRANCO, .15f * a);
  trilho.w *= fracao;
  if (trilho.w > 0) cor(trilho, 0, NV_C_AC_BRANCO, .62f * a);
}

#define NV_CEL_CORPO_K 1.11f
#define NV_CEL_LETRA_K 1.06f

// A fonte do atlas tem avancos maiores que os da fonte de TV nos mesmos
// papeis. Aplique a metrica a linha inteira para preservar ligaduras e RTL.
// Um retangulo sem altura usa a origem do texto, os demais centralizam.
static void celLinha(TxtEstilo estilo, const char *s, GfxRect r, Tinta t, float a) {
  int central = r.h > 0;
  float k = estilo == PAPEL(BODY) ? NV_CEL_CORPO_K : NV_CEL_LETRA_K;
  TxtLinha l = t21_texto_linha(estilo, s, t >> 24, (t >> 16) & 255, (t >> 8) & 255, 255, r.w / k);
  float w = fminf(r.w, l.w * k);
  if (central) {
    r.x += (r.w - w) * .5f;
    r.y += (r.h - l.h) * .5f;
  }
  r.w = w;
  r.h = l.h;
  txt_desenhar_rect(l, r, 1, 1, 1, a * canal(t, 0));
}

static void celDesenharComum(const CelAtiva *c) {
  int larga = c->it.n > 1 || c->semVideo;
  float largura = larga ? NV_CEL_J_W : NV_CEL_ILHA_W;
  float altura = larga ? NV_CEL_J_H : NV_CEL_ILHA_H;
  float ilha = c->reduzido ? 1.0f : c->cam.ilha * c->x;
  float w = NV_CEL_CAPSULA_W + (largura - NV_CEL_CAPSULA_W) * ilha;
  float h = NV_CEL_CAPSULA_H + (altura - NV_CEL_CAPSULA_H) * ilha;
  float direita = NV_TELA_W - CQ_ANC(NV_SP_TV_SAFE), topo = CQ_ANC((float)NV_CEL_ILHA_Y);
  float ca = c->cam.pres * (c->reduzido ? c->x : f07_c01(c->x * 4.0f));
  if (ca < .002f) return;
  GfxRect r = {direita - w, CQ_ANC(REL_TOPO) + (topo - CQ_ANC(REL_TOPO)) * ilha, w, h};
  float raio = fminf(NV_R_ISLAND, h * .5f);
  if (larga) t21_ilha(r, raio, ca);
  else if (ajustes_vidro()) t21_ilha_folha(r, raio, ca);
  else cor(r, raio, NV_C_GLASS_SOLID, ca);
  relogio(direita, CQ_ANC(REL_TOPO), 1, ca);   /* parado no lugar da capsula */
  float sa = c->cam.seloA * ca;
  if (sa < .002f) return;
  GfxRecorteAnt rec = gfx_recorte_dentro(r.x, r.y, r.w, r.h);
  float inicio = direita - largura + (larga ? NV_SP_BLOCKS : NV_SP_FLOW00_COMPACT);
  float lado = larga ? NV_CEL_SELO_J : NV_CEL_SELO_ILHA;
  float cy = topo + NV_CEL_CAB_H + lado * .5f + (larga ? NV_SP_FLOW00_HAIRLINE : 0);
  int anel = c->faixa == CEL_FX_LENDARIA && !larga;
  int n = c->it.nE;
  for (int i = 0; i < n; i++) {
    float cx = inicio + lado * .5f + i * (lado - NV_SP_BLOCKS);
    if (anel) celAnel(cx, cy, lado * c->cam.seloEsc, 1.5f, .8f * sa);
    celCristal(c, i, cx, cy, (lado - (anel ? NV_SP_ITEMS : 0)) * c->cam.seloEsc, sa);
  }
  float tx = inicio + lado + (n - 1) * (lado - NV_SP_BLOCKS) + (larga ? NV_SP_FLOW00_COMPACT : NV_TXT_LABEL_S_SIZE);
  float tw = direita - NV_SP_BLOCKS - tx;
  if (larga) {
    texto(PAPEL(CAPTION), c->it.rotulo, tx, cy - NV_R_ISLAND, tw, SEC, sa);
    texto(PAPEL(TITLE), c->it.titulo, tx, cy - NV_SP_ITEMS, tw, PRI, sa);
    texto(PAPEL(CAPTION), c->it.sub, tx, cy + NV_SP_FLOW00_COMPACT, tw, SEC, sa);
  } else {
    cy -= NV_SP_FLOW00_HAIRLINE;
    celLinha(PAPEL(CAPTION), c->it.rotulo, (GfxRect){tx, cy - NV_R_ISLAND, tw, 0}, SEC, sa);
    celLinha(PAPEL(TITLE), c->it.titulo, (GfxRect){tx, cy - NV_SP_ITEMS, tw, 0}, PRI, sa);
    celLinha(PAPEL(CAPTION), c->it.sub, (GfxRect){tx, cy + NV_SP_FLOW00_COMPACT, tw, 0}, SEC, sa);
  }
  if (c->cam.fio > 0.0f)
    celFio(inicio, topo + altura - (larga ? NV_SP_BLOCKS : NV_SP_FLOW00_COMPACT) - NV_SP_FLOW00_HAIRLINE,
           direita - inicio - NV_SP_ITEMS, c->cam.fio, sa);
  gfx_recorte_voltar(rec);
}

// Atlas de pontos em 16 opacidades: uma chamada do VBO de quads do app
// para toda a nuvem. Mesmo ciclo de vida das texturas do cristal.
static GLuint celPontos(unsigned passos, unsigned lado) {
  static unsigned geracao;
  static GLuint tex;
  unsigned atual = gfx_ctx_geracao();
  if (geracao == atual && tex) return tex;
  geracao = atual;
  for (unsigned y = 0; y < lado; y++) {
    for (unsigned i = 0; i < passos; i++) {
      for (unsigned x = 0; x < lado; x++) {
        float d = hypotf(x + .5f - lado * .5f, y + .5f - lado * .5f);
        unsigned char *p = crBuf + ((y * passos + i) * lado + x) * 4;
        p[0] = p[1] = p[2] = 255;
        p[3] = (unsigned char)lroundf(255 * f07_c01(lado * .5f - d) * (i + 1) / passos);
      }
    }
  }
  tex = gfx_tex_rgba_criar(lado * passos, lado, crBuf);
  return tex;
}

// A simulacao conta em 1080p. Com a interface menor o conjunto encolhe em torno
// do centro do selo, que fica no mesmo pixel real, como a barra do player.
#define CEL_TX CQ_ANC(CEL_CX)
#define CEL_TY CQ_ANC(CEL_CY)
#define CEL_DX CQ_SOBRA(CEL_CX)
#define CEL_DY CQ_SOBRA(CEL_CY)

static void celDesenharParticulas(const CelAtiva *c) {
  if (!c->nPart || c->x < .002f) return;
  enum { PASSOS = 16, LADO = 16 };
  GLuint tex = celPontos(PASSOS, LADO);
  if (!tex) return;
  GfxGlifoQuad pontos[CEL_PART_MAX];
  int n = 0;
  for (int i = 0; i < c->nPart; i++) {
    const CelPart *p = &c->p[i];
    float d = hypotf(p->x - CEL_CX, p->y - CEL_CY);
    float a = cel_part_alfa(p) * (1.0f - f07_jan(d, 160, 670) * .72f);
    int indice = (int)lroundf(a * PASSOS) - 1;
    if (indice < 0 || p->y + CEL_DY + p->lado * .5f <= 0) continue;
    GfxRect q = celQuadrado(p->x + CEL_DX, p->y + CEL_DY, p->lado);
    pontos[n++] = (GfxGlifoQuad){q.x, q.y, q.w, q.h, (float)indice / PASSOS, 0,
                                 (float)(indice + 1) / PASSOS, 1};
  }
  Tinta t = c->nivel == CEL_PLATINA || c->faixa == CEL_FX_LENDARIA ? NV_C_AC_GRAFITE : NV_C_GOLD;
  gfx_texto_lote(tex, pontos, n, (GfxRect){0, 0, NV_TELA_W, CQ_ANC(CEL_LIM_Y)}, GFX_TOK_RGB(t), .9f * c->x);
}

// Centros relativos e orientacoes das oito facetas de A-03 (XBGnW).
// As pecas se aproximam primeiro pelo arco externo e depois se assentam
// por dentro do cristal. A interrupcao parte da pose corrente.
static void celDesenharPecas(const CelAtiva *c) {
  static const struct { int dx, dy, giro; } pecas[] = {
      {-53, -325, 0}, {247, -127, 3}, {249, 111, 6}, {154, 162, 1},
      {-67, 205, 4}, {-367, 6, 7}, {-369, -231, 2}, {-274, -283, 5}};
  if (c->cam.pecas < 0 || c->cam.pecasA <= .002f) return;
  float t = c->cam.pecas;
  float meio = f07_curva_B(.5f);
  float entra = f07_c01(t / meio), fim = f07_jan(t, meio, 1.0f);
  for (int i = 0; i < 8; i++) {
    float dx = pecas[i].dx, dy = pecas[i].dy;
    float raio = hypotf(dx, dy);
    float k = (1.0f - entra) * 300.0f / raio + entra - .65f * fim;
    if (c->retarget) k = (1.0f - t) * 300.0f / raio;
    // O eixo das facetas acompanha a luz que desce da quina superior
    // esquerda ate o miolo do selo.
    float luz = c->retarget ? 0 : NV_CEL_PECA * fim * .4f;
    float x = CEL_TX + (dx * k - luz) * c->cam.pecasR0 / 300.0f;
    float y = CEL_TY + (dy * k - luz) * c->cam.pecasR0 / 300.0f;
    float lado = NV_CEL_PECA * fminf(1, c->cam.pecasR0 / 120.0f);
    cristal_peca_desenhar(x, y, lado, pecas[i].giro, c->x * c->cam.pecasA);
  }
}

static void celLegenda(const CelAtiva *c, float a) {
  int platina = c->nivel == CEL_PLATINA, anel = c->faixa == CEL_FX_LENDARIA;
  float y = CEL_DY + (platina ? NV_CEL_ROTULO_PLATINA : NV_CEL_ROTULO_ALTO + (anel ? NV_SP_ITEMS : 0));
  float max = NV_TELA_W - CQ_ANC(NV_SP_TV_SAFE) * 2;
  float w = fminf(max, largura(PAPEL(CAPTION_STRONG), c->it.rotulo) * NV_CEL_LETRA_K + NV_SP_ITEMS * 2);
  GfxRect r = {CEL_TX - w * .5f, y, w, NV_CEL_ROTULO_H};
  Tinta t = platina || anel ? NV_C_AC_GRAFITE : c->faixa == CEL_FX_RARA ? NV_C_GOLD : NV_C_GLASS_FG_88;
  int comum = !platina && c->faixa == CEL_FX_COMUM;
  TxtEstilo destaque = platina ? PAPEL(HERO) : PAPEL(DISPLAY);
  float yFio = CEL_DY + (platina ? NV_CEL_FIO_PLATINA : NV_CEL_FIO_ALTO + (anel ? NV_SP_ITEMS : 0));
  if (c->semVideo) {
    // A pagina por baixo segue visivel. Restrinja o contraste da legenda
    // ao texto e ao fio, inclusive sobre botoes ou cartazes claros.
    float tw = largura(destaque, c->it.titulo) * NV_CEL_LETRA_K;
    float sw = largura(PAPEL(BODY), c->it.sub) * NV_CEL_CORPO_K;
    float pw = fminf(max, fmaxf(fmaxf(w, NV_CEL_FIO_W), fmaxf(tw, sw)) + 2 * NV_SP_BLOCKS);
    GfxRect placa = {CEL_TX - pw * .5f, y - NV_SP_ITEMS, pw, yFio - y + 2 * NV_SP_ITEMS};
    cor(placa, NV_R_ISLAND, ajustes_vidro() ? NV_C_GLASS_ISLAND : NV_C_GLASS_SOLID, a);
  }
  cor(r, r.h * .5f, t, a * (comum ? .06f : .10f));
  gfx_anel(r, .5f, NV_BORDER_FLOW00_HAIRLINE, GFX_TOK_RGB(t), a * (comum ? .14f : .40f));
  celLinha(PAPEL(CAPTION_STRONG), c->it.rotulo, r, t, a);
  float h = platina ? NV_SP_FLOW00_IME : NV_SP_TV_SAFE;
  GfxRect titulo = {CQ_ANC(NV_SP_TV_SAFE), y + r.h + NV_SP_FLOW00_CAPTION, max, h};
  celLinha(destaque, c->it.titulo, titulo, PRI, a);
  GfxRect sub = {titulo.x, titulo.y + h + NV_SP_IN_BADGE, max, NV_SP_FLOW00_ROW};
  if (c->it.sub[0]) celLinha(PAPEL(BODY), c->it.sub, sub, NV_C_GLASS_FG_88, a);
  if (c->cam.fio > 0 && (!platina || c->ms >= (c->retarget ? 600.0f : 3200.0f)))
    celFio(CEL_TX - NV_CEL_FIO_W * .5f, yFio, NV_CEL_FIO_W, c->cam.fio, a);
}

// Alto e Platina sao identicos em Vidro e Solido. O player conserva a barra.
static void celLuz(float lado, Tinta cor, float alfa, float parada, Tinta borda, float penumbra) {
  // Um unico quad radial. Permanece estatico nos efeitos minimos, nos
  // quais a sombra decorativa generica do compositor e desabilitada.
  const float pos[] = {0, parada, 1};
  unsigned cores[] = {(cor & ~255u) | (unsigned)lroundf(255 * alfa),
                      (borda & ~255u) | (unsigned)lroundf(255 * penumbra), borda & ~255u};
  gfx_degrade_radial(celQuadrado(CEL_TX, CEL_TY, lado), .5f, .5f, .5f, .5f, 3, pos, cores);
}

static void celDesenharSelo(const CelAtiva *c) {
  int platina = c->nivel == CEL_PLATINA;
  float x = c->x, dim = c->semVideo ? 0.0f : c->cam.dim * x;
  if (dim > .002f)
    gfx_cor((GfxRect){0, 0, NV_TELA_W, CQ_ANC(CEL_LIM_Y)}, 0, 0, 0, 0, dim);
  int anel = c->faixa == CEL_FX_LENDARIA;
  float sa = c->cam.seloA * c->cam.pres * x;
  float brilho = c->reduzido || c->minimos ? c->cam.seloA * c->cam.pres : c->cam.brilho;
  if (brilho * x > .002f) {
    int fam = c->it.e[0].familia;
    if (fam < 0 || fam >= CQ_FAM_N) fam = 0;
    Tinta t = platina || anel ? NV_C_AC_GRAFITE : c->faixa == CEL_FX_RARA ? NV_C_GOLD :
              (CR_FAM_HEX[fam] << 8) | 255u;
    float intensidade = platina ? .34f : anel ? .75f : c->faixa == CEL_FX_RARA ? .65f : .54f;
    if (c->reduzido || c->minimos) intensidade *= .45f;
    float alfa = brilho * intensidade * x;
    if (!platina && !c->semVideo) {
      // Em Alto o contorno do halo volta a uma sombra neutra. A faixa
      // controla a largura da luz interna, inclusive sem animacao.
      float parada = anel ? .56f : c->faixa == CEL_FX_RARA ? .49f : .41f;
      celLuz(NV_LAYOUT_REAL_H, t, alfa, parada, 0, .24f * f07_c01(brilho / .45f) * x);
    } else {
      float lado = NV_CEL_BRILHO;
      if (platina && !c->reduzido && !c->minimos)
        lado -= (NV_CEL_BRILHO - NV_CEL_BRILHO_PECAS) * c->cam.pecasA;
      celLuz(lado, t, alfa, .45f, t, .60f * alfa);
    }
  }
  if (platina && !c->reduzido) celDesenharPecas(c);
  if (sa > .002f) {
    float lado = platina ? NV_CEL_SELO_PLATINA : NV_CEL_SELO_ALTO;
    if (c->retarget && !c->reduzido)
      lado = NV_CEL_SELO_ALTO + (NV_CEL_SELO_PLATINA - NV_CEL_SELO_ALTO) * f07_curva_B(f07_jan(c->rtMs, 0, 400));
    celCristal(c, 0, CEL_TX, CEL_TY, lado * c->cam.seloEsc, sa);
    if (platina) {
      celAnel(CEL_TX, CEL_TY, NV_CEL_ANEL_PLATINA, NV_BORDER_FLOW00_HAIRLINE, (.2f + .45f * c->cam.clarao) * sa);
    } else if (anel) {
      celAnel(CEL_TX, CEL_TY, NV_CEL_ANEL_ALTO, NV_BORDER_FLOW00_FIELD, .6f * sa);
      celAnel(CEL_TX, CEL_TY, NV_CEL_ANEL_EXTERNO, NV_BORDER_FLOW00_HAIRLINE, .2f * sa);
    }
  }
  if (c->cam.clarao > .002f)
    celLuz(NV_CEL_FLASH, NV_C_AC_BRANCO, c->cam.clarao * x, .45f, NV_C_AC_BRANCO,
           .375f * c->cam.clarao * x);
  celDesenharParticulas(c);
  float ta = c->cam.textoA * c->cam.pres * x;
  if (ta > .002f) celLegenda(c, ta);
}

void conquistas_aviso_desenhar(void) {
  if (!cel.at.ativa || celOculta || !celDonoAtual()) return;
  CQ_INI();                          // o relogio da Comum nasce do tamanho do da ilha
  if (cel.at.nivel == CEL_COMUM) celDesenharComum(&cel.at);
  else celDesenharSelo(&cel.at);
  CQ_FIM();
}
#endif  // NV_CELEB_SOMENTE_LOGICA
#endif
