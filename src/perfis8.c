/* Motor puro C99 da tela Perfis 8/8 (referencia Fluxo00.pen#k1K8r). */
#include "perfis8.h"
#include "nv_tokens.h"
#include <math.h>
#include <string.h>

static float tok_ch(unsigned tok, int ch) {
    return (float)((tok >> (24 - 8 * ch)) & 255u);
}

static float unit(float t) {
    if (!(t > 0.0f)) return 0.0f;
    if (t >= 1.0f) return 1.0f;
    return t;
}

static float smooth(float t) {
    t = unit(t);
    return t * t * (3.0f - 2.0f * t);
}

static float spring(float t, float rate) {
    float k;
    if (!(t > 0.0f) || !(rate > 0.0f)) return 0.0f;
    k = rate * t;
    if (k >= 80.0f) return 1.0f;
    return 1.0f - (1.0f + k) * expf(-k);
}

/* Cubic-bezier com 16 iteracoes de bissecao (y2 = 1). */
static float ease(float t, float x1, float y1, float x2) {
    float lo = 0.0f;
    float hi = 1.0f;
    float u;
    float m;
    int i;
    t = unit(t);
    if (t <= 0.0f || t >= 1.0f) return t;
    for (i = 0; i < 16; i++) {
        float bx;
        u = 0.5f * (lo + hi);
        m = 1.0f - u;
        bx = 3.0f * m * m * u * x1 + 3.0f * m * u * u * x2 + u * u * u;
        if (bx < t) lo = u;
        else hi = u;
    }
    u = 0.5f * (lo + hi);
    m = 1.0f - u;
    return 3.0f * m * m * u * y1 + 3.0f * m * u * u + u * u * u;
}

static void hide(P8 *s) {
    s->preview = -1;
    s->cinema = 0.0f;
    s->age = 0.0f;
}

void p8_init(P8 *s, int active) {
    int i;
    if (!s) return;
    memset(s, 0, sizeof *s);
    s->slot = (active >= 0 && active < P8_COUNT) ? active : 0;
    s->preview = -1;
    s->x = 0.5f;
    for (i = 0; i < 3; i++) s->rgb[i] = tok_ch(NV_C_P8_VEIL_INIT, i);
    s->target = s->slot;
    s->weight[s->slot] = 1.0f;
    s->from[s->slot] = 1.0f;
}

P8Action p8_key(P8 *s, P8Input in, P8Key key, bool repeat) {
    int old;
    bool was;
    if (!s) return P8_NONE;
    if (s->entering || in.automatic ||
        (in.blocked && key != P8_OK) ||
        (repeat && (key == P8_OK || key == P8_BACK)))
        return P8_NONE;
    old = s->slot;
    was = s->manage;
    s->time = fmaxf(3.3f, s->time);
    switch (key) {
        case P8_LEFT:
            if (!s->manage && s->slot > 0) --s->slot;
            break;
        case P8_RIGHT:
            if (!s->manage && s->slot < P8_COUNT - 1) ++s->slot;
            break;
        case P8_UP:
            s->manage = false;
            break;
        case P8_DOWN:
            s->manage = true;
            break;
        case P8_OK:
            hide(s);
            return s->manage ? P8_EDIT : P8_SELECT;
        case P8_BACK:
            hide(s);
            return P8_EXIT;
        default:
            break;
    }
    if (old != s->slot || was != s->manage) hide(s);
    return P8_NONE;
}

static void tick(P8 *s, P8Input in, float seconds, bool fila, float centro, bool adicionar) {
    static const unsigned pal_tok[5] = {
        NV_C_P8_VEIL_PAL_0,
        NV_C_P8_VEIL_PAL_1,
        NV_C_P8_VEIL_PAL_2,
        NV_C_P8_VEIL_PAL_3,
        NV_C_P8_VEIL_PAL_4
    };
    static const int tone[9] = { 0, 1, 2, 3, 0, 2, 1, 0, 3 };
    float dt;
    float k;
    float km;
    float mix;
    float tint;
    float x_alvo;
    int index;
    int p;
    int i;
    if (!s) return;
    if (s->slot < 0 || s->slot >= P8_COUNT) s->slot = 0;
    dt = isfinite(seconds) ? fminf(0.08f, fmaxf(seconds, 0.0f)) : 0.0f;
    s->clock += (double)dt;
    if (!s->initialized || s->generation != in.generation || s->automatic != in.automatic) {
        hide(s);
        s->generation = in.generation;
        s->initialized = true;
        s->automatic = in.automatic;
    }
    // A fila com o + ja passou por T1. A marca fica no canto durante T7.
    if (fila) s->time = fmaxf(s->time, 3.3f);
    s->time = in.reduced ? 5.0f : fminf(s->time + dt, 3600.0f);
    index = s->manage ? P8_MANAGE : s->slot;
    if (s->entering && !s->waitingHome)
        s->landing = in.reduced ? 1.0f : fminf(1.0f, s->landing + dt);
    if (index != s->target) {
        s->target = index;
        s->elapsed = 0.0f;
        for (i = 0; i < 9; i++) s->from[i] = s->weight[i];
    }
    s->elapsed = in.reduced ? 1.0f : fminf(1.0f, s->elapsed + dt);
    k = ease(s->elapsed / 0.42f, 0.18f, 0.93f, 0.25f);
    km = ease(s->elapsed / 0.32f, 0.18f, 0.93f, 0.25f);
    for (i = 0; i < 9; i++) {
        float f = (i == P8_MANAGE) ? km : k;
        s->weight[i] = s->from[i] + ((float)(i == index) - s->from[i]) * f;
    }
    // A luz de chegada é a mesma ao confirmar o perfil ou lembrar o último.
    // Enquanto o perfil prepara, a luz continua a dele.
    p = (in.automatic || (s->entering && !s->waitingHome)) ? 4 : (adicionar && !s->manage ? 2 : tone[index]);
    mix = in.reduced ? 1.0f : (s->time < 1.24f ? 0.0f : 1.0f - expf(-dt * 2.65f));
    tint = in.reduced ? 0.0f : 0.12f * (1.0f - cosf(fmaxf(0.0f, s->time - 1.0f) * 0.48f));
    for (i = 0; i < 3; i++) {
        float base_c = tok_ch(pal_tok[p], i);
        float alt_c = tok_ch(pal_tok[(p + 2) % 5], i);
        float target_c = base_c + tint * (alt_c - base_c);
        s->rgb[i] += (target_c - s->rgb[i]) * mix;
    }
    x_alvo = in.automatic
        ? 0.55f
        : (s->manage ? 0.85625f : (202.0f + 216.0f * (float)s->slot) / 1920.0f);
    if (fila && !s->manage && !in.automatic) x_alvo = centro;
    s->x += (x_alvo - s->x) * mix;
    if (!in.reduced)
        s->phase += dt * (0.22f + 0.77f * expf(-2.0f * fmaxf(0.0f, s->time - 1.3f)));
    if (adicionar || s->entering || in.automatic || in.blocked || s->manage ||
        !(in.allowed & in.ready & (1u << s->slot))) {
        hide(s);
        return;
    }
    if (s->preview != s->slot) {
        hide(s);
        s->preview = s->slot;
    }
    s->age = fminf(1.0f, s->age + dt);
    if (fila) s->cinema = smooth(s->age / (in.reduced ? 0.12f : 0.22f));
    else s->cinema = p8_intro(s, 10) * (in.reduced ? 1.0f : smooth(s->age / 0.4f));
}

void p8_tick(P8 *s, P8Input in, float seconds) {
    tick(s, in, seconds, false, 0.0f, false);
}

void p8_tick_fila(P8 *s, P8Input in, float seconds, float centro, bool adicionar) {
    tick(s, in, seconds, true, unit(centro), adicionar);
}

P8Rect p8_avatar(const P8 *s, int i) {
    float side;
    if (!s || i < 0 || i >= P8_COUNT) {
        P8Rect zero = { 0.0f, 0.0f, 0.0f, 0.0f };
        return zero;
    }
    side = 168.0f + 24.0f * s->weight[i];
    {
        P8Rect r;
        r.x = 202.0f + 216.0f * (float)i - side * 0.5f;
        r.y = 553.0f - side;
        r.w = side;
        r.h = side;
        return r;
    }
}

P8Rect p8_manage(const P8 *s) {
    float f;
    P8Rect r = { 0.0f, 0.0f, 0.0f, 0.0f };
    if (!s) return r;
    f = s->weight[P8_MANAGE];
    r.x = 1496.0f - 8.14f * f;
    r.y = 930.0f - 3.815f * f;
    r.w = 296.0f + 16.28f * f;
    r.h = 66.0f + 3.63f * f;
    return r;
}

void p8_enter(P8 *s) {
    if (!s) return;
    hide(s);
    s->entering = true;
}

float p8_home(const P8 *s) {
    if (!s) return 0.0f;
    if (s->automatic) return smooth((s->time - P8_HOME_AUTO_S) / 0.94f);
    if (s->entering) return smooth(s->landing / 0.94f);
    return 0.0f;
}

P8Rect p8_logo(const P8 *s, float *opacity) {
    float a;
    float r;
    float ry;
    float d;
    P8Rect rect = { 0.0f, 0.0f, 0.0f, 0.0f };
    if (!s) {
        if (opacity) *opacity = 0.0f;
        return rect;
    }
    a = spring(s->time - 0.19f, 5.8f);
    r = 1.0f - smooth((s->time - 1.31f) / 0.91f);
    ry = r > 0.0f ? powf(r, 1.3f) : 0.0f;
    d = 64.0f * (1.0f + r * (1.46f + 0.55f * (1.0f - a)));
    if (opacity) {
        float fade = s->automatic
            ? 1.0f - unit((s->time - 1.83f) / 0.48f)
            : (s->entering ? 1.0f - unit((s->landing - 0.18f) / 0.48f) : 1.0f);
        *opacity = a * fade;
    }
    rect.x = 96.0f + 864.0f * r - d * 0.5f;
    rect.y = 84.0f + 456.0f * ry - d * 0.5f;
    rect.w = d;
    rect.h = d;
    return rect;
}

float p8_intro(const P8 *s, int order) {
    float t;
    if (!s || s->automatic || order < 0 || order > 10) return 0.0f;
    t = unit((s->time - 1.76f - 0.04f * (float)order) / (order == 10 ? 1.1f : 0.76f));
    return ease(t, 0.2f, 0.75f, 0.2f);
}
