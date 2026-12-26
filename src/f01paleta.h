/* Referência C99 da Home Dinâmica, sem dependência do renderer.
   Entrada igual à de tex_cores em máquinas little-endian, RGBA8 sRGB reto.
   As quatro cores de saída são RGB, sem alfa, em 0xRRGGBB. */
#ifndef F01_PALETA_H
#define F01_PALETA_H
#include <stdint.h>
#include <math.h>
#include "nv_tokens.h"

typedef struct {
    uint32_t base, sombra, luz, botao;
} F01Paleta;

static inline uint32_t f01_mix(uint32_t a, uint32_t b, float t) {
    uint32_t out = 0;
    for (int i = 0; i <= 16; i += 8) {
        float x = (a >> i) & 255, y = (b >> i) & 255;
        out |= (uint32_t)(x + (y - x) * t + 0.5f) << i;
    }
    return out;
}

/* Histograma circular. -1 representa arte sem cor confiável. */
static inline float f01_matiz(const uint8_t *rgba) {
    if (!rgba) return -1;
    float peso[24] = {0}, desvio[24] = {0};
    int n = 0;
    for (int i = 0; i < 256; i++, rgba += 4) {
        if (rgba[3] < 192) continue;
        float r = rgba[0], g = rgba[1], b = rgba[2];
        float v = fmaxf(r, fmaxf(g,b)), c = v - fminf(r,fminf(g,b));
        if (v < 25 || c < 15 || c < 0.16f * v) continue;
        float h = 60 * (r == v ? (g-b)/c :
                         g == v ? 2+(b-r)/c : 4+(r-g)/c);
        if (h < 0) h += 360;
        int k = (int)((h + 7.5f)/15);
        float w = fminf(c,120);
        peso[k%24] += w;
        desvio[k%24] += w*(h-15*k);
        n++;
    }
    if (n < 16) return -1;
    int best = 0;
    float maximo = 0;
    for (int k = 0; k < 24; k++) {
        float s = 2*peso[k]+peso[(k+23)%24]+peso[(k+1)%24];
        if (s > maximo) { best = k; maximo = s; }
    }
    float delta = 0;
    for (int d = -1; d <= 1; d++) {
        int k = (best+d+24)%24;
        delta += (d ? 1 : 2)*(desvio[k]+15*d*peso[k]);
    }
    float h = 15*best + delta/maximo;
    return h < 0 ? h+360 : h;
}

/* Os três intervalos constantes absorvem pequenas diferenças do decodificador.
   Os demais nós são uma proposta para obras fora do estudo original. */
static inline F01Paleta f01_paleta(float h) {
    static const struct { int grau; F01Paleta p; } curva[] = {
        {  0,{0x13090D,0x401119,0xFF7778,0xFFC5C2}},
        { 26,{0x100B09,0x35180C,0xFF974C,0xFFD6A0}},
        { 32,{0x100B09,0x35180C,0xFF974C,0xFFD6A0}},
        { 54,{0x100F09,0x38300D,0xF7D457,0xFFEBAD}},
        {115,{0x091009,0x173518,0x8CD682,0xC8F0BD}},
        {173,{0x031211,0x083532,0x61D8C6,0xAEF2E7}},
        {215,{0x030C1D,0x0B294B,0x74BEFF,0xB7E1FF}},
        {221,{0x030C1D,0x0B294B,0x74BEFF,0xB7E1FF}},
        {245,{0x090B20,0x201E50,0xA59AFF,0xD5D1FF}},
        {264,{0x100A21,0x321345,0xF18BDA,0xF6C8FB}},
        {270,{0x100A21,0x321345,0xF18BDA,0xF6C8FB}},
        {318,{0x170A15,0x421733,0xEC83BC,0xFFD1EB}},
        {360,{0x13090D,0x401119,0xFF7778,0xFFC5C2}}
    };
    if (!(h>=0 && h<=360))
        return (F01Paleta){(NV_C_GLASS_BG >> 8),(NV_C_SOLID_KEY >> 8),(NV_C_HOME21_C_AAB1BC >> 8),(NV_C_GLASS_FG >> 8)};
    int i=1;
    while (h>curva[i].grau) ++i;
    F01Paleta a=curva[i-1].p, b=curva[i].p;
    float t=(h-curva[i-1].grau)/(curva[i].grau-curva[i-1].grau);
    return (F01Paleta){f01_mix(a.base,b.base,t), f01_mix(a.sombra,b.sombra,t),
                       f01_mix(a.luz,b.luz,t), f01_mix(a.botao,b.botao,t)};
}

/* Coordenadas normalizadas da tela. A largura e a altura são diâmetros. */
static inline float f01_raio(float u, float v, int fileira, float centro_x) {
    float x=(u-(fileira ? centro_x : .08f))/(fileira ? .525f : .625f);
    float y=(v-(fileira ? .71f : .93f))/(fileira ? .60f : .61f);
    return fminf(1, sqrtf(x*x+y*y));
}
#endif
