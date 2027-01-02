/* Fluxo 06 (Biblioteca): curvas, faixas, morph, painel B8, gesto e reordenacao
 * transacional. C99 puro, 0 SDL, header-only. */
#ifndef NV_F06_MOV_H
#define NV_F06_MOV_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* Passo vertical padrao da grade de 7 colunas em B4-06 (Editar ordem). */
#define F06_ORDEM_COLS 7

typedef enum { LINEAR06, ENTRA06, SAI06, LISTA06 } Curva06;

static inline float cub06(float u, float a, float b) {
    float v = 1.f - u;
    return 3.f * v * v * u * a + 3.f * v * u * u * b + u * u * u;
}

/* Inverter x(u) antes de avaliar y(u). */
static inline float ease06(float p, Curva06 c) {
    if (p <= 0.f) return 0.f;
    if (p >= 1.f) return 1.f;
    if (c == LINEAR06) return p;
    float a = c == SAI06 ? .4f : .2f;
    float b = c == SAI06 ? 1.f : (c == LISTA06 ? .2f : 0.f);
    float lo = 0.f, hi = 1.f;
    for (int i = 0; i < 18; i++) {
        float u = (lo + hi) * .5f;
        if (cub06(u, a, b) < p) lo = u;
        else hi = u;
    }
    return cub06((lo + hi) * .5f, c == LISTA06 ? .8f : 0.f, 1.f);
}

typedef struct {
    float de, ate;
    uint32_t inicio, ms;
    Curva06 curva;
} Faixa06;

static inline float valor06(Faixa06 f, uint32_t t) {
    uint32_t dt = t - f.inicio;
    if (dt >= f.ms) return f.ate;
    return f.de + (f.ate - f.de) * ease06((float)dt / (float)f.ms, f.curva);
}

static inline void alvo06(Faixa06 *f, uint32_t t, float alvo, uint32_t ms, Curva06 curva) {
    if (!f || f->ate == alvo) return;
    *f = (Faixa06){ valor06(*f, t), alvo, t, ms, curva };
}

/* Usar o mesmo parametro no retangulo e no conteudo do mosaico. Back
 * inverte a direcao do relogio, preservando posicao e modulo da velocidade. */
static inline float lista06(uint32_t *fase, uint32_t dt, int abrindo, int reduzido) {
    uint32_t fim = reduzido ? 120u : 500u;
    if (!fase) return abrindo ? 1.f : 0.f;
    if (*fase > fim) *fase = fim;
    if (abrindo) *fase = dt >= fim - *fase ? fim : *fase + dt;
    else *fase = dt >= *fase ? 0u : *fase - dt;
    return ease06((float)*fase / (float)fim, reduzido ? LINEAR06 : LISTA06);
}

typedef struct {
    float arte, alphaTexto, escalaNova;
    int textoNovo;
} Painel06;

static inline Painel06 painel06(uint32_t dt, int reduzido) {
    float p = ease06((float)dt / (float)(reduzido ? 120u : 160u), LINEAR06);
    return (Painel06){
        p,
        p < .5f ? 1.f - 2.f * p : 2.f * p - 1.f,
        reduzido ? 1.f : 1.f + .08f * ease06(p, ENTRA06),
        p >= .5f
    };
}

/* Entradas normalizadas pelo SDL. O chamador fornece segurar_venceu(...).
 * Cancelar tambem na perda de foco. Nao reenviar o KEYUP ao novo modal. */
typedef enum { DOWN06, UP06, HOLD06, MENU06, CANCEL06 } Evento06;
typedef enum { NADA06, ABRIR06, CONTEXTO06 } Efeito06;

static inline Efeito06 gesto06(int *armado, Evento06 ev, int repetido, int bloqueado) {
    if (!armado) return NADA06;
    if (bloqueado || ev == CANCEL06) {
        *armado = 0;
        return NADA06;
    }
    if (repetido) return NADA06;
    if (ev == DOWN06) {
        *armado = 1;
        return NADA06;
    }
    if (ev != MENU06 && !*armado) return NADA06;
    *armado = 0;
    return ev == UP06 ? ABRIR06 : CONTEXTO06;
}

/* Trakt: ids de item, em ordem completa. Vetores separados pertencem a tela.
 * A copia confirmada nao muda ate a resposta do servidor. */
typedef struct {
    long *base, *previa;
    size_t n, pos, origem;
    int alto, pendente;
} Ordem06;

static inline int pegar06(Ordem06 *o, size_t pos) {
    if (!o || !o->base || !o->previa || o->alto || o->pendente || pos >= o->n) return 0;
    memcpy(o->previa, o->base, o->n * sizeof(long));
    o->origem = o->pos = pos;
    o->alto = 1;
    return 1;
}

/* Move o item levantado por um deslocamento arbitrario (ex.: +-1 horizontal ou
 * +-7 vertical na grade de 7 colunas), com clamp seguro em [0, n - 1] e
 * deslocamento continuo dos vizinhos (mesma semantica de lst_ordem_mover).
 * Devolve 1 quando a posicao mudou, 0 caso contrario. */
static inline int mover_passo06(Ordem06 *o, int passo) {
    if (!o || !o->alto || !o->previa || o->n < 2u || o->pos >= o->n || passo == 0) return 0;
    size_t destino;
    if (passo < 0) {
        size_t delta = (size_t)(-(int64_t)passo);
        destino = delta >= o->pos ? 0u : o->pos - delta;
    } else {
        size_t delta = (size_t)passo;
        destino = delta >= (o->n - 1u - o->pos) ? (o->n - 1u) : o->pos + delta;
    }
    if (destino == o->pos) return 0;
    long id = o->previa[o->pos];
    if (destino > o->pos) {
        memmove(&o->previa[o->pos], &o->previa[o->pos + 1u],
                (destino - o->pos) * sizeof(long));
    } else {
        memmove(&o->previa[destino + 1u], &o->previa[destino],
                (o->pos - destino) * sizeof(long));
    }
    o->previa[destino] = id;
    o->pos = destino;
    return 1;
}

static inline void mover06(Ordem06 *o, int passo) {
    (void)mover_passo06(o, passo);
}

/* Retorno 1 autoriza exatamente um envio. Recusa sincrona = resposta06(o, 0). */
static inline int soltar06(Ordem06 *o, int confirmar) {
    if (!o || !o->alto || !o->base || !o->previa) return 0;
    o->alto = 0;
    if (!confirmar || !memcmp(o->base, o->previa, o->n * sizeof(long))) {
        o->pos = o->origem;
        memcpy(o->previa, o->base, o->n * sizeof(long));
        return 0;
    }
    o->pendente = 1;
    return 1;
}

static inline void resposta06(Ordem06 *o, int sucesso) {
    if (!o || !o->pendente || !o->base || !o->previa) return;
    if (sucesso) memcpy(o->base, o->previa, o->n * sizeof(long));
    else {
        o->pos = o->origem;
        memcpy(o->previa, o->base, o->n * sizeof(long));
    }
    o->pendente = 0;
}

#endif
