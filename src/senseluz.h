/* Luz e símbolo do Sense (prancha MTIq8). O desenho mora em gfx_sense_luz e gfx_sense_marca (gfx.c).
   Cada estado é um conjunto de medidas. A luz caminha de um para o outro por uma mola sem ultrapassagem. */
#ifndef NV_SENSELUZ_H
#define NV_SENSELUZ_H
#include "gfx.h"
#include <math.h>
#include <string.h>

typedef enum { SL_REPOUSO, SL_OUVINDO, SL_SILENCIO, SL_PENSANDO, SL_CRIANDO,
               SL_PRONTO, SL_FEITO, SL_DESFEITO, SL_ERRO, SL_TOTAL } SenseLuzEstado;
/* a: base, altura, abertura, brilho. b: centro 0-1, alcance px, quebra, halo. c: r, g, b, mistura. Depois aro e rad/s.
   Pixels lógicos na ilha de 64 px. */
enum { SL_BASE, SL_ALTURA, SL_ABERTURA, SL_BRILHO, SL_CENTRO, SL_ALCANCE, SL_QUEBRA, SL_HALO,
       SL_R, SL_G, SL_B, SL_MISTURA, SL_ARO, SL_VEL, SL_N };

static const float SL_MEDIDAS[SL_TOTAL][SL_N] = {
    {2, 0, 0, 0, .12f, 120, 0, 0, 0, 0, 0, 0, 0, 0},
    {4, 5, 4, 1, .5f, 205, 0, .3f, 0, 0, 0, 0, .6f, 2.6f},
    {2.5f, 1.5f, 0, .55f, .5f, 95, 0, .2f, 0, 0, 0, 0, .3f, .6f},
    {4, 14, 6, 1, .2f, 175, 0, .6f, 0, 0, 0, 0, .6f, 1.5f},
    {3, 7, 3, 1, 0, 70, 0, .5f, 0, 0, 0, 0, .6f, 1.1f},
    {1.5f, 0, 0, .9f, .12f, 175, 0, .6f, 0, 0, 0, 0, .8f, 0},
    {1.5f, 0, 0, .9f, .12f, 185, 0, .6f, .18f, .92f, .62f, .94f, .8f, 0},
    {1.5f, 0, 0, .8f, .12f, 150, 0, .4f, 1, .74f, .4f, .94f, .7f, 0},
    {1.5f, 0, 0, .8f, .12f, 135, 1, .12f, .62f, .7f, .84f, .95f, .4f, 0}};

typedef struct { float x[SL_N], v[SL_N], alvo[SL_N], fase, nivel; SenseLuzEstado estado, veio; int anda; float t; } SenseLuz;   /* t: segundos no estado */

static inline void sense_luz_zera(SenseLuz *l) {
    memset(l, 0, sizeof *l);
    memcpy(l->x, SL_MEDIDAS[SL_REPOUSO], sizeof l->x);
    memcpy(l->alvo, l->x, sizeof l->alvo);
}

/* progresso só vale em SL_CRIANDO: itens gravados / total. */
static inline void sense_luz_estado(SenseLuz *l, SenseLuzEstado e, float progresso) {
    static const int salta[] = {SL_CENTRO, SL_ALCANCE, SL_R, SL_G, SL_B, SL_MISTURA};
    int apagada = l->estado == SL_REPOUSO && l->x[SL_BRILHO] < .02f;
    memcpy(l->alvo, SL_MEDIDAS[e], sizeof l->alvo);
    if (e == SL_CRIANDO) l->alvo[SL_ALCANCE] = 70.f + 230.f * fminf(1.f, fmaxf(0.f, progresso));
    /* Ao apagar, só o brilho recua: cor e lugar ficam. Ao acender, a luz já nasce no lugar do estado. */
    for (unsigned i = 0; i < sizeof salta / sizeof *salta; i++) {
        int k = salta[i];
        if (e == SL_REPOUSO) l->alvo[k] = l->x[k];
        else if (apagada) { l->x[k] = l->alvo[k]; l->v[k] = 0; }
    }
    if (e != l->estado) { l->veio = l->estado; l->t = 0; }
    l->estado = e;
    l->anda = 1;
}

/* dt em segundos. voz de 0 a 1. Devolve 0 quando não há mais nada a desenhar. */
static inline int sense_luz_passo(SenseLuz *l, float dt, float voz, int reduzido) {
    const float w = l->estado == SL_REPOUSO ? 7.f : 10.5f;
    int i, anda = 0;
    if (dt < 0) dt = 0;
    if (dt > .05f) dt = .05f;
    l->t += dt;
    for (i = 0; i < SL_N; i++) {
        float d = l->x[i] - l->alvo[i], lim = .002f * fmaxf(1.f, fabsf(l->alvo[i]));
        if (reduzido) { d *= expf(-dt / .035f); l->v[i] = 0; }
        else { /* solução exata da mola crítica: igual a 24, 30 ou 60 quadros por segundo */
            float k = expf(-w * dt), c = l->v[i] + w * d;
            d = (d + c * dt) * k;
            l->v[i] = c * k - w * d;
        }
        if (fabsf(d) < lim && fabsf(l->v[i]) < .02f) { l->x[i] = l->alvo[i]; l->v[i] = 0; }
        else { l->x[i] = l->alvo[i] + d; anda = 1; }
    }
    if (reduzido || l->estado != SL_OUVINDO) voz = 0;
    l->nivel += (voz - l->nivel) * (1.f - expf(-dt / (voz > l->nivel ? .05f : .2f)));
    if (!reduzido) l->fase += dt * l->x[SL_VEL];
    if (l->fase > 6283.1853f) l->fase -= 6283.1853f;
    l->anda = anda || l->nivel > .01f || (!reduzido && l->alvo[SL_VEL] > 0);
    return l->anda;
}

/* Altura e abertura enviadas ao shader, já com a voz. */
static inline float sense_luz_altura(const SenseLuz *l) { return l->x[SL_ALTURA] + 13.f * l->nivel; }
static inline float sense_luz_abertura(const SenseLuz *l) { return l->x[SL_ABERTURA] + 3.f * l->nivel; }

/* Quartos de volta desde o início de Pensando. Uma batida a cada 1,6 s, com 0,72 s de giro. */
static inline float sense_marca_giro(float t) {
    float n = floorf(t / 1.6f), u = (t - n * 1.6f) / .72f;
    return n + (u >= 1.f ? 1.f : 1.f - expf(-6.2f * u) * cosf(5.4f * u));
}

/* O brilho que percorre o fio, uma vez por evento: da voz para o símbolo ao enviar, do símbolo para o relógio em
   Pronto e Feito, ao contrário em Desfeito. */
static inline float sense_luz_brilho(const SenseLuz *l, float *lugar) {
    float espera = 0, dura = 0, u;
    int volta = 0;
    if (l->estado == SL_PENSANDO && l->veio == SL_OUVINDO) { dura = .42f; volta = 1; }
    else if (l->estado == SL_PRONTO || l->estado == SL_FEITO) { espera = .2f; dura = .9f; }
    else if (l->estado == SL_DESFEITO) { espera = .08f; dura = .7f; volta = 1; }
    if (dura <= 0) { *lugar = 0; return 0; }
    u = fminf(1.f, fmaxf(0.f, (l->t - espera) / dura));
    u = u * u * (3.f - 2.f * u);
    *lugar = volta ? 1.f - u : u;
    return sinf(3.14159265f * u);
}
static inline int sense_luz_desenhar(const SenseLuz *l, GfxRect r, float raioPx, int reduzido, float op) {
    float lugar, forca = reduzido ? (lugar = 0) : sense_luz_brilho(l, &lugar);
    const float a[4] = { l->x[SL_BASE], sense_luz_altura(l), sense_luz_abertura(l), l->x[SL_BRILHO] };
    const float d[4] = { lugar, forca, 0, l->x[SL_ARO] };
    return gfx_sense_luz(r, raioPx, 1.2f + l->fase, a, &l->x[SL_CENTRO], &l->x[SL_R], d, op);
}
/* O símbolo do estado: gira ao pensar, abre com a voz e pulsa uma vez em Pronto. */
static inline int sense_marca_desenhar(const SenseLuz *l, GfxRect r, int reduzido, float op) {
    float giro = 0, abre = 0, pulso = 0;
    if (!reduzido) {
        if (l->estado == SL_PENSANDO || l->estado == SL_CRIANDO) {
            float u = fminf(1.f, fmodf(l->t, 1.6f) / .72f);
            giro = sense_marca_giro(l->t);
            abre = .11f * sinf(3.14159265f * fminf(1.f, u * 1.25f));
        } else if (l->estado == SL_OUVINDO) abre = .1f * l->nivel;
        else if (l->estado == SL_PRONTO && l->t < .4f) { pulso = sinf(3.14159265f * l->t / .4f); abre = .12f * pulso; }
    }
    { float k = 20.f / 17.f;   /* o shader guarda margem para as pétalas abertas */
      r.x -= r.w * (k - 1.f) * .5f; r.y -= r.h * (k - 1.f) * .5f; r.w *= k; r.h *= k; }
    return gfx_sense_marca(r, giro, abre, pulso, op);
}
#endif
