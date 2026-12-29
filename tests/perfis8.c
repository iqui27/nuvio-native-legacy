/* Testes do motor Perfis 8/8 (C99 puro sem SDL), veu GPU e perfilcont Cinema. */

#if !defined(P8_TEST_PERFILCONT) && !defined(P8_TEST_VEU)

#include "perfis8.h"
#include "nv_tokens.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static int nearf(float a, float b, float eps) {
    return isfinite(a) && isfinite(b) && fabsf(a - b) <= eps;
}

static float tok_ch(unsigned tok, int ch) {
    return (float)((tok >> (24 - 8 * ch)) & 255u);
}

static void assert_avatar_invariants(const P8 *s) {
    int i;
    for (i = 0; i < P8_COUNT; i++) {
        P8Rect r = p8_avatar(s, i);
        assert(nearf(r.y + r.h, 553.0f, 1e-3f));
        assert(nearf(r.x + r.w * 0.5f, 202.0f + 216.0f * (float)i, 1e-3f));
        assert(r.w >= 167.99f && r.w <= 192.01f);
        assert(nearf(r.w, r.h, 1e-4f));
    }
    {
        P8Rect m = p8_manage(s);
        assert(nearf(m.x + m.w * 0.5f, 1644.0f, 1e-3f));
        assert(m.w >= 295.99f && m.w <= 312.29f);
        assert(m.h >= 65.99f && m.h <= 69.64f);
    }
}

static void step_seconds(P8 *s, P8Input in, float total, float hz) {
    float dt = 1.0f / hz;
    int n = (int)floorf(total * hz + 0.5f);
    int i;
    for (i = 0; i < n; i++) {
        p8_tick(s, in, dt);
        assert_avatar_invariants(s);
    }
}

static void test_init_and_bounds(void) {
    P8 s;
    P8Rect z;
    int i;

    p8_init(&s, 3);
    assert(s.slot == 3);
    assert(s.preview == -1);
    assert(!s.manage && !s.initialized && !s.automatic && !s.entering);
    assert(nearf(s.x, 0.5f, 1e-6f));
    assert(nearf(s.rgb[0], tok_ch(NV_C_P8_VEIL_INIT, 0), 1e-5f));
    assert(nearf(s.rgb[1], tok_ch(NV_C_P8_VEIL_INIT, 1), 1e-5f));
    assert(nearf(s.rgb[2], tok_ch(NV_C_P8_VEIL_INIT, 2), 1e-5f));
    assert(s.target == 3);
    for (i = 0; i < 9; i++) {
        assert(nearf(s.weight[i], i == 3 ? 1.0f : 0.0f, 1e-6f));
        assert(nearf(s.from[i], i == 3 ? 1.0f : 0.0f, 1e-6f));
    }

    p8_init(&s, -1);
    assert(s.slot == 0);
    p8_init(&s, 8);
    assert(s.slot == 0);
    p8_init(&s, 99);
    assert(s.slot == 0);

    z = p8_avatar(&s, -1);
    assert(z.x == 0.0f && z.y == 0.0f && z.w == 0.0f && z.h == 0.0f);
    z = p8_avatar(&s, 8);
    assert(z.x == 0.0f && z.y == 0.0f && z.w == 0.0f && z.h == 0.0f);
    z = p8_avatar(&s, -99);
    assert(z.w == 0.0f && z.h == 0.0f);
    z = p8_avatar(&s, 99);
    assert(z.w == 0.0f && z.h == 0.0f);
    puts("ok  init, paleta inicial de token e p8_avatar fora de faixa");
}

static void test_framerates_reference(void) {
    static const float rates[4] = { 24.0f, 30.0f, 60.0f, 120.0f };
    float ref_x = 0.0f, ref_rgb0 = 0.0f, ref_home = 0.0f;
    int r;

    for (r = 0; r < 4; r++) {
        float hz = rates[r];
        P8 s;
        P8Input in = { 1u, 255u, 255u, false, false, false };
        P8Rect logo, man;
        float op = -1.0f;

        p8_init(&s, 0);
        logo = p8_logo(&s, &op);
        assert(nearf(op, 0.0f, 1e-6f));
        assert(nearf(logo.x + logo.w * 0.5f, 960.0f, 1e-2f));
        assert(nearf(logo.y + logo.h * 0.5f, 540.0f, 1e-2f));
        assert(nearf(p8_intro(&s, 0), 0.0f, 1e-6f));
        assert(nearf(p8_intro(&s, 10), 0.0f, 1e-6f));
        assert(nearf(p8_home(&s), 0.0f, 1e-6f));

        /* Mid-boot (t ~ 1.0s): logo centered and visible, intro not started yet. */
        step_seconds(&s, in, 1.0f, hz);
        logo = p8_logo(&s, &op);
        assert(op > 0.90f && op <= 1.0f);
        assert(nearf(logo.x + logo.w * 0.5f, 960.0f, 1e-2f));
        assert(nearf(logo.y + logo.h * 0.5f, 540.0f, 1e-2f));
        assert(nearf(p8_intro(&s, 0), 0.0f, 1e-6f));
        assert(nearf(s.x, 0.5f, 1e-5f)); /* time < 1.24 -> mix == 0 */

        /* Stagger window (t ~ 2.0s): order 0 > order 4 > order 9 > order 10. */
        step_seconds(&s, in, 1.0f, hz);
        assert(p8_intro(&s, 0) > p8_intro(&s, 4));
        assert(p8_intro(&s, 4) > p8_intro(&s, 9));
        assert(p8_intro(&s, 9) >= p8_intro(&s, 10));
        assert(nearf(p8_intro(&s, -1), 0.0f, 1e-6f));
        assert(nearf(p8_intro(&s, 11), 0.0f, 1e-6f));

        /* Settled (t ~ 4.0s): logo top-left 64x64, all intros 1, cinema 1. */
        step_seconds(&s, in, 2.0f, hz);
        logo = p8_logo(&s, &op);
        assert(nearf(op, 1.0f, 1e-3f));
        assert(nearf(logo.x, 64.0f, 1e-2f));
        assert(nearf(logo.y, 52.0f, 1e-2f));
        assert(nearf(logo.w, 64.0f, 1e-2f));
        assert(nearf(logo.h, 64.0f, 1e-2f));
        assert(nearf(p8_intro(&s, 0), 1.0f, 1e-4f));
        assert(nearf(p8_intro(&s, 10), 1.0f, 1e-4f));
        assert(s.preview == 0 && nearf(s.cinema, 1.0f, 1e-3f));

        /* Navigate right 3 times to slot 3, then settle 1.5s. */
        assert(p8_key(&s, in, P8_RIGHT, false) == P8_NONE);
        assert(p8_key(&s, in, P8_RIGHT, true) == P8_NONE);
        assert(p8_key(&s, in, P8_RIGHT, false) == P8_NONE);
        assert(s.slot == 3 && s.preview == -1 && s.cinema == 0.0f);
        step_seconds(&s, in, 1.5f, hz);
        assert(s.preview == 3 && nearf(s.cinema, 1.0f, 1e-3f));
        assert(nearf(s.weight[3], 1.0f, 1e-4f));
        assert(nearf(s.weight[0], 0.0f, 1e-4f));

        /* Down to manage, settle 0.5s, check manage rect & no preview. */
        assert(p8_key(&s, in, P8_DOWN, false) == P8_NONE);
        assert(s.manage && s.preview == -1);
        step_seconds(&s, in, 0.5f, hz);
        man = p8_manage(&s);
        assert(nearf(man.x, 1496.0f - 8.14f, 1e-2f));
        assert(nearf(man.y, 930.0f - 3.815f, 1e-2f));
        assert(nearf(man.w, 296.0f + 16.28f, 1e-2f));
        assert(nearf(man.h, 66.0f + 3.63f, 1e-2f));
        assert(s.preview == -1 && s.cinema == 0.0f);

        /* Left/right ignored while on manage. */
        assert(p8_key(&s, in, P8_RIGHT, false) == P8_NONE);
        assert(s.slot == 3 && s.manage);
        assert(p8_key(&s, in, P8_UP, false) == P8_NONE);
        assert(!s.manage && s.slot == 3);
        step_seconds(&s, in, 0.5f, hz);

        /* Enter profile and verify p8_home + logo fadeout. */
        p8_enter(&s);
        assert(s.entering && s.preview == -1 && s.cinema == 0.0f);
        assert(p8_key(&s, in, P8_RIGHT, false) == P8_NONE);
        assert(p8_key(&s, in, P8_OK, false) == P8_NONE);
        assert(p8_key(&s, in, P8_BACK, false) == P8_NONE);
        step_seconds(&s, in, 0.5f, hz);
        assert(p8_home(&s) > 0.45f && p8_home(&s) < 0.65f);
        step_seconds(&s, in, 0.6f, hz);
        assert(nearf(p8_home(&s), 1.0f, 1e-4f));
        (void)p8_logo(&s, &op);
        assert(nearf(op, 0.0f, 1e-4f));

        if (r == 0) {
            ref_x = s.x;
            ref_rgb0 = s.rgb[0];
            ref_home = p8_home(&s);
        } else {
            assert(nearf(s.x, ref_x, 0.02f));
            assert(nearf(s.rgb[0], ref_rgb0, 4.0f));
            assert(nearf(p8_home(&s), ref_home, 1e-3f));
        }
    }
    puts("ok  referencia 24/30/60/120 Hz: avatares, manage, logo, intro, enter, home");
}

static void test_keys_extremes_repeat_actions(void) {
    P8 s;
    P8Input in = { 1u, 255u, 255u, false, false, false };
    int i;

    p8_init(&s, 0);
    step_seconds(&s, in, 4.0f, 60.0f);
    assert(s.preview == 0 && s.cinema > 0.99f);

    /* Left at 0: no wrap, does not hide preview. */
    assert(p8_key(&s, in, P8_LEFT, false) == P8_NONE);
    assert(s.slot == 0 && s.preview == 0);

    /* Move to 7, Right at 7: no wrap. */
    for (i = 0; i < 10; i++) assert(p8_key(&s, in, P8_RIGHT, false) == P8_NONE);
    assert(s.slot == 7);
    step_seconds(&s, in, 0.6f, 60.0f);
    assert(s.preview == 7 && s.cinema > 0.99f);
    assert(p8_key(&s, in, P8_RIGHT, false) == P8_NONE);
    assert(s.slot == 7 && s.preview == 7);

    /* Repeat ignored on OK and BACK (preview stays intact). */
    assert(p8_key(&s, in, P8_OK, true) == P8_NONE);
    assert(p8_key(&s, in, P8_BACK, true) == P8_NONE);
    assert(s.preview == 7);

    /* Non-repeat OK on avatar -> P8_SELECT + hides preview. */
    assert(p8_key(&s, in, P8_OK, false) == P8_SELECT);
    assert(s.preview == -1 && s.cinema == 0.0f);

    /* Non-repeat OK on manage -> P8_EDIT; BACK -> P8_EXIT. */
    assert(p8_key(&s, in, P8_DOWN, false) == P8_NONE);
    assert(p8_key(&s, in, P8_OK, false) == P8_EDIT);
    assert(p8_key(&s, in, P8_BACK, false) == P8_EXIT);

    /* Early key press advances s.time to >= 3.3f. */
    p8_init(&s, 0);
    assert(s.time == 0.0f);
    assert(p8_key(&s, in, P8_RIGHT, false) == P8_NONE);
    assert(s.time >= 3.3f && s.slot == 1);
    puts("ok  teclas: extremos 0/7 sem wrap, repeat em OK/BACK, acoes SELECT/EDIT/EXIT");
}

static void test_privacy_generation_blocked_bitmask(void) {
    P8 s;
    P8Input in = { 10u, 0u, 0u, false, false, false };
    int i;

    /* Per-profile allowed & ready bitmask. */
    for (i = 0; i < P8_COUNT; i++) {
        p8_init(&s, i);
        in.generation = (uint64_t)(10 + i);
        in.allowed = 1u << i;
        in.ready = 0u;
        step_seconds(&s, in, 4.0f, 60.0f);
        assert(s.preview == -1 && s.cinema == 0.0f);

        in.allowed = 0u;
        in.ready = 1u << i;
        p8_tick(&s, in, 1.0f / 60.0f);
        assert(s.preview == -1 && s.cinema == 0.0f);

        in.allowed = 1u << i;
        in.ready = 1u << i;
        step_seconds(&s, in, 0.5f, 60.0f);
        assert(s.preview == i && nearf(s.cinema, 1.0f, 1e-3f));
    }

    /* Generation change invalidates preview immediately. */
    p8_init(&s, 2);
    in.generation = 100u;
    in.allowed = 255u;
    in.ready = 255u;
    step_seconds(&s, in, 4.0f, 60.0f);
    assert(s.preview == 2 && nearf(s.cinema, 1.0f, 1e-3f));

    in.generation = 101u;
    in.ready = 0u;
    p8_tick(&s, in, 1.0f / 60.0f);
    assert(s.preview == -1 && s.cinema == 0.0f && s.age == 0.0f);

    /* Ready again in new generation: fades back in from age = dt. */
    in.ready = 255u;
    p8_tick(&s, in, 1.0f / 60.0f);
    assert(s.preview == 2 && s.cinema > 0.0f && s.cinema < 0.05f);
    step_seconds(&s, in, 0.5f, 60.0f);
    assert(nearf(s.cinema, 1.0f, 1e-3f));

    /* Blocked hides preview and blocks navigation, but OK still reaches the
       host: when only the PIN snapshot is missing, escolher() is the path that
       asks for a fresh sync instead of trapping the remote forever. */
    in.blocked = true;
    assert(p8_key(&s, in, P8_RIGHT, false) == P8_NONE);
    assert(s.slot == 2);
    assert(p8_key(&s, in, P8_OK, false) == P8_SELECT);
    p8_tick(&s, in, 1.0f / 60.0f);
    assert(s.preview == -1 && s.cinema == 0.0f && s.age == 0.0f);

    in.blocked = false;
    step_seconds(&s, in, 0.5f, 60.0f);
    assert(s.preview == 2 && nearf(s.cinema, 1.0f, 1e-3f));
    puts("ok  privacidade: bitmask allowed&ready, generation invalida, blocked esconde");
}

static void test_automatic_and_reduced(void) {
    P8 s;
    P8Input in = { 1u, 255u, 255u, false, false, true };
    float op = 1.0f;

    /* Automatic mode: no intro, no keys, no preview, p8_home rises 1.65..2.59. */
    p8_init(&s, 2);
    step_seconds(&s, in, 1.5f, 60.0f);
    assert(s.automatic);
    assert(nearf(p8_home(&s), 0.0f, 1e-6f));
    assert(nearf(p8_intro(&s, 0), 0.0f, 1e-6f));
    assert(s.preview == -1 && s.cinema == 0.0f);
    assert(p8_key(&s, in, P8_RIGHT, false) == P8_NONE);
    assert(p8_key(&s, in, P8_OK, false) == P8_NONE);
    step_seconds(&s, in, 1.2f, 60.0f); /* t = 2.7s */
    assert(nearf(p8_home(&s), 1.0f, 1e-4f));
    (void)p8_logo(&s, &op);
    assert(nearf(op, 0.0f, 1e-4f));
    assert(s.x > 0.53f && s.x < 0.57f);

    /* Switching automatic true -> false restores manual mode and hides preview. */
    in.automatic = false;
    p8_tick(&s, in, 1.0f / 60.0f);
    assert(!s.automatic);
    assert(nearf(p8_home(&s), 0.0f, 1e-6f));
    assert(p8_intro(&s, 0) > 0.9f);
    step_seconds(&s, in, 0.6f, 60.0f);
    assert(s.preview == 2 && s.cinema > 0.9f);

    /* Switching automatic false -> true hides preview immediately. */
    in.automatic = true;
    p8_tick(&s, in, 1.0f / 60.0f);
    assert(s.automatic && s.preview == -1 && s.cinema == 0.0f);

    /* Reduced motion: instant settle, zero phase advance, exact target colors/x. */
    p8_init(&s, 1);
    in.automatic = false;
    in.reduced = true;
    p8_tick(&s, in, 1.0f / 60.0f);
    assert(nearf(s.time, 5.0f, 1e-6f));
    assert(nearf(s.phase, 0.0f, 1e-6f));
    assert(nearf(s.x, (202.0f + 216.0f) / 1920.0f, 1e-5f));
    assert(nearf(s.rgb[0], tok_ch(NV_C_P8_VEIL_PAL_1, 0), 1e-4f));
    assert(nearf(s.rgb[1], tok_ch(NV_C_P8_VEIL_PAL_1, 1), 1e-4f));
    assert(nearf(s.rgb[2], tok_ch(NV_C_P8_VEIL_PAL_1, 2), 1e-4f));
    assert(s.preview == 1 && nearf(s.cinema, 1.0f, 1e-5f));
    assert(nearf(p8_intro(&s, 10), 1.0f, 1e-5f));

    p8_enter(&s);
    p8_tick(&s, in, 1.0f / 60.0f);
    assert(nearf(s.landing, 1.0f, 1e-6f));
    for (int c = 0; c < 3; ++c)
        assert(nearf(s.rgb[c], tok_ch(NV_C_P8_VEIL_PAL_4, c), 1e-4f));
    assert(nearf(p8_home(&s), 1.0f, 1e-6f));
    (void)p8_logo(&s, &op);
    assert(nearf(op, 0.0f, 1e-5f));
    puts("ok  automatic, troca de automatic e reduced motion");
}

static void test_edge_dt_and_rapid_bounce(void) {
    P8 s;
    P8Input in = { 1u, 255u, 255u, false, false, false };
    float zero = 0.0f;
    float nanv = zero / zero;
    float posinf = 1.0f / zero;
    float neginf = -1.0f / zero;
    float w0_mid, w1_mid;
    int i;

    p8_init(&s, 0);
    p8_tick(&s, in, nanv);
    p8_tick(&s, in, posinf);
    p8_tick(&s, in, neginf);
    p8_tick(&s, in, -2.5f);
    assert(nearf(s.time, 0.0f, 1e-6f));
    assert(nearf(s.phase, 0.0f, 1e-6f));
    assert(isfinite(s.x) && isfinite(s.rgb[0]) && isfinite(s.rgb[1]) && isfinite(s.rgb[2]));
    assert_avatar_invariants(&s);

    /* dt > 0.08f is strictly clamped to 0.08f. */
    p8_tick(&s, in, 5.0f);
    assert(nearf(s.time, 0.08f, 1e-6f));
    assert(nearf(s.elapsed, 0.08f, 1e-6f));

    /* Rapid back-and-forth preserves intermediate weight into from[] with no snap. */
    p8_init(&s, 0);
    step_seconds(&s, in, 4.0f, 60.0f);
    assert(p8_key(&s, in, P8_RIGHT, false) == P8_NONE);
    step_seconds(&s, in, 0.10f, 60.0f);
    w0_mid = s.weight[0];
    w1_mid = s.weight[1];
    assert(w0_mid > 0.1f && w0_mid < 0.9f);
    assert(w1_mid > 0.1f && w1_mid < 0.9f);

    /* Immediately bounce back to slot 0: dt=0 tick must start from w0_mid/w1_mid. */
    assert(p8_key(&s, in, P8_LEFT, false) == P8_NONE);
    p8_tick(&s, in, 0.0f);
    assert(nearf(s.from[0], w0_mid, 1e-6f));
    assert(nearf(s.from[1], w1_mid, 1e-6f));
    assert(nearf(s.weight[0], w0_mid, 1e-6f));
    assert(nearf(s.weight[1], w1_mid, 1e-6f));
    step_seconds(&s, in, 0.5f, 60.0f);
    assert(nearf(s.weight[0], 1.0f, 1e-4f));
    assert(nearf(s.weight[1], 0.0f, 1e-4f));

    /* Time cap at 3600s while phase keeps advancing cleanly. */
    s.time = 3599.98f;
    {
        float p_before = s.phase;
        for (i = 0; i < 10; i++) p8_tick(&s, in, 0.05f);
        assert(nearf(s.time, 3600.0f, 1e-6f));
        assert(s.phase > p_before + 0.05f);
    }

    /* NULL opacity pointer on p8_logo is safe. */
    {
        P8Rect r = p8_logo(&s, NULL);
        assert(nearf(r.w, 64.0f, 1e-2f));
    }
    puts("ok  bordas: NaN/Inf/dt<0, clamp dt<=0.08, ida-e-volta continuo, cap 3600s");
}

int main(void) {
    test_init_and_bounds();
    test_framerates_reference();
    test_keys_extremes_repeat_actions();
    test_privacy_generation_blocked_bitmask();
    test_automatic_and_reduced();
    test_edge_dt_and_rapid_bounce();
    puts("perfis8 (C99 puro): tudo ok");
    return 0;
}

#elif defined(P8_TEST_PERFILCONT)

#include "perfilcont.h"
#include "progresso.h"
#include "catalogo.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *arquivo, *snapshot;
static int perfil = 1;
static int pinSnapshotConhecido = 1;
static long long agora = 1757000000000LL;
static ContaPerfil lista[4];
static int nLista;

char *dados_ler(const char *nome) {
    char **f = !strcmp(nome, "perfilcont.txt") ? &snapshot : &arquivo;
    return *f ? strdup(*f) : NULL;
}
int dados_gravar(const char *nome, const char *c) {
    char **f = !strcmp(nome, "perfilcont.txt") ? &snapshot : &arquivo;
    free(*f); *f = strdup(c); return 1;
}
int dados_apagar(const char *nome) {
    char **f = !strcmp(nome, "perfilcont.txt") ? &snapshot : &arquivo;
    free(*f); *f = NULL; return 1;
}
int perfis_ativo(void) { return perfil; }
int perfis_n(void) { return nLista; }
const ContaPerfil *perfis_item(int i) { return i >= 0 && i < nLista ? &lista[i] : NULL; }
int perfis_acesso_protegido(const ContaPerfil *p) {
    return !p || !pinSnapshotConhecido || p->temPin;
}
int ajustes_cw_concluido(void) { return 90; }
int ajustes_cw_minimo(void) { return 1; }
const char *i18n(const char *s) { return s; }
static long long relogio(void) { return agora; }

static int catConhece;
static int catModo; /* 0 = backdrop+logo, 1 = fallback backdropTmdb, 2 = sujo com tabs/newlines */
int cat_copiar_por_id(const char *id, const char *tipo, CatItem *s) {
    (void)tipo;
    if (!catConhece || strcmp(id, "tt-cine")) return 0;
    memset(s, 0, sizeof *s);
    snprintf(s->imdb, sizeof s->imdb, "%s", id);
    if (catModo == 2) {
        snprintf(s->titulo, sizeof s->titulo, "Serie\tCom\nQuebra\rX");
        snprintf(s->poster, sizeof s->poster, "https://img.invalid/p\t1.jpg");
        snprintf(s->backdrop, sizeof s->backdrop, "https://img.invalid/bg\t1\n.jpg");
        snprintf(s->logo, sizeof s->logo, "https://img.invalid/lg\r1.png");
        s->temporada = 1; s->episodio = 3;
        snprintf(s->nomeEpisodio, sizeof s->nomeEpisodio, "Ep\t3");
        return 1;
    }
    snprintf(s->titulo, sizeof s->titulo, "Severance");
    snprintf(s->poster, sizeof s->poster, "https://img.invalid/sev-poster.jpg");
    if (catModo == 1) {
        snprintf(s->backdropTmdb, sizeof s->backdropTmdb, "https://img.invalid/sev-tmdb-bg.jpg");
    } else {
        snprintf(s->backdrop, sizeof s->backdrop, "https://img.invalid/sev-bg.jpg");
    }
    snprintf(s->logo, sizeof s->logo, "https://img.invalid/sev-logo.png");
    s->temporada = 2; s->episodio = 7;
    snprintf(s->nomeEpisodio, sizeof s->nomeEpisodio, "Chikhai Bardo");
    return 1;
}

static void gravar(int p, const char *id, int t, int e, double pos, double dur, long long quando) {
    perfil = p; agora = quando;
    assert(prog_gravar_local(id, t, e, pos, dur, 1));
}

static void zerar(void) {
    perfilcont_esquecer();
    free(arquivo); arquivo = NULL;
    prog_invalidar();
    perfil = 1; catConhece = 0; catModo = 0; pinSnapshotConhecido = 1;
    memset(lista, 0, sizeof lista);
    lista[0].indice = 1; snprintf(lista[0].nome, sizeof lista[0].nome, "Henrique");
    lista[1].indice = 2; snprintf(lista[1].nome, sizeof lista[1].nome, "Alvaro");
    lista[2].indice = 3; snprintf(lista[2].nome, sizeof lista[2].nome, "Kids"); lista[2].temPin = 1;
    nLista = 3;
}

int main(void) {
    PerfilCont c;
    prog_definir_relogio(relogio);

    /* 1. Campos Cinema via catalogo + persistencia + leitura fora do catalogo. */
    zerar(); catConhece = 1; catModo = 0;
    gravar(1, "tt-cine", 2, 7, 1350.0, 2700.0, agora + 10);
    assert(perfilcont_de(&lista[0], &c));
    assert(!strcmp(c.contentId, "tt-cine"));
    assert(!strcmp(c.backdrop, "https://img.invalid/sev-bg.jpg"));
    assert(!strcmp(c.logo, "https://img.invalid/sev-logo.png"));
    assert(fabs(c.durSeg - 2700.0) < 1e-6);
    assert(fabs(c.posSeg - 1350.0) < 1e-6);
    assert(c.progresso > 0.499f && c.progresso < 0.501f);
    assert(c.restanteMin == 23);

    perfilcont_registrar();
    assert(snapshot && strstr(snapshot, "sev-bg.jpg") && strstr(snapshot, "sev-logo.png"));

    /* Simula reinicio lendo do perfilcont.txt de 11 colunas com catalogo sem o titulo. */
    {
        char *salvo = strdup(snapshot);
        assert(salvo != NULL);
        perfilcont_esquecer();
        dados_gravar("perfilcont.txt", salvo);
        free(salvo);
    }
    catConhece = 0;
    assert(perfilcont_de(&lista[0], &c));
    assert(!strcmp(c.contentId, "tt-cine"));
    assert(!strcmp(c.titulo, "Severance"));
    assert(!strcmp(c.backdrop, "https://img.invalid/sev-bg.jpg"));
    assert(!strcmp(c.logo, "https://img.invalid/sev-logo.png"));
    assert(!strcmp(c.epNome, "Chikhai Bardo"));
    assert(fabs(c.durSeg - 2700.0) < 1e-6);
    assert(fabs(c.posSeg - 1350.0) < 1e-6);
    puts("ok  perfilcont cinema: contentId/backdrop/logo/durSeg/posSeg + roundtrip 11 colunas");

    /* 2. Fallback para backdropTmdb quando backdrop principal esta vazio. */
    zerar(); catConhece = 1; catModo = 1;
    gravar(1, "tt-cine", 2, 7, 600.0, 3000.0, agora + 20);
    assert(perfilcont_de(&lista[0], &c));
    assert(!strcmp(c.backdrop, "https://img.invalid/sev-tmdb-bg.jpg"));
    puts("ok  perfilcont cinema: fallback backdropTmdb");

    /* 3. Retrocompatibilidade estrita com perfilcont.txt antigo de 7 colunas (LF e CRLF). */
    zerar(); catConhece = 0;
    gravar(1, "tt-old1", 1, 2, 900.0, 3600.0, agora + 30);
    gravar(2, "tt-old2", 0, 0, 1800.0, 7200.0, agora + 40);
    dados_gravar("perfilcont.txt",
        "1\ttt-old1\t1\t2\tVelha Serie\thttps://img.invalid/o1.jpg\tPiloto\n"
        "2\ttt-old2\t0\t0\tVelho Filme\thttps://img.invalid/o2.jpg\t\r\n");
    assert(perfilcont_de(&lista[0], &c));
    assert(!strcmp(c.contentId, "tt-old1"));
    assert(!strcmp(c.titulo, "Velha Serie"));
    assert(!strcmp(c.poster, "https://img.invalid/o1.jpg"));
    assert(!strcmp(c.epNome, "Piloto"));
    assert(c.backdrop[0] == 0 && c.logo[0] == 0);
    assert(fabs(c.durSeg - 3600.0) < 1e-6 && fabs(c.posSeg - 900.0) < 1e-6);
    assert(c.progresso > 0.249f && c.progresso < 0.251f);

    assert(perfilcont_de(&lista[1], &c));
    assert(!strcmp(c.contentId, "tt-old2"));
    assert(!strcmp(c.titulo, "Velho Filme"));
    assert(c.epNome[0] == 0 && c.backdrop[0] == 0 && c.logo[0] == 0);
    assert(fabs(c.durSeg - 7200.0) < 1e-6 && fabs(c.posSeg - 1800.0) < 1e-6);
    puts("ok  perfilcont cinema: retrocompatibilidade estrita com 7 colunas (LF e CRLF)");

    /* 4. Sanitizacao de \t/\n/\r em novos campos no serializador. */
    zerar(); catConhece = 1; catModo = 2;
    gravar(1, "tt-cine", 1, 3, 500.0, 2000.0, agora + 50);
    perfilcont_registrar();
    assert(snapshot != NULL);
    {
        char *salvo = strdup(snapshot);
        assert(salvo != NULL);
        perfilcont_esquecer();
        dados_gravar("perfilcont.txt", salvo);
        free(salvo);
    }
    catConhece = 0;
    assert(perfilcont_de(&lista[0], &c));
    assert(!strchr(c.titulo, '\t') && !strchr(c.titulo, '\n') && !strchr(c.titulo, '\r'));
    assert(!strchr(c.backdrop, '\t') && !strchr(c.backdrop, '\n') && !strchr(c.backdrop, '\r'));
    assert(!strchr(c.logo, '\t') && !strchr(c.logo, '\n') && !strchr(c.logo, '\r'));
    assert(strstr(c.backdrop, "https://img.invalid/bg") != NULL);
    assert(strstr(c.logo, "https://img.invalid/lg") != NULL);
    puts("ok  perfilcont cinema: sanitizacao de tab/CR/LF preservando TSV");

    /* 5. Privacidade PIN: bloqueia todos os novos campos tambem. */
    zerar(); catConhece = 1; catModo = 0;
    gravar(3, "tt-cine", 2, 7, 1350.0, 2700.0, agora + 60);
    perfilcont_registrar();
    assert(!snapshot);
    memset(&c, 0x5A, sizeof c);
    assert(!perfilcont_de(&lista[2], &c));
    assert(!c.contentId[0] && !c.backdrop[0] && !c.logo[0] && c.durSeg == 0.0 && c.posSeg == 0.0);
    puts("ok  perfilcont cinema: PIN bloqueia 100% dos campos novos");

    puts("perfilcont cinema: tudo ok");
    return 0;
}

#elif defined(P8_TEST_VEU)
#include <unistd.h>

#include "p8_veu.h"
#include "gfx.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

int perftv_enabled;
int perftv_uploads, perftv_blur, perftv_glass;
float gfx_tex_aspect_atual = 1.77f;
int gfx_arte_opaca_atual = 0;
float gfx_opacidade_grupo = 1.0f;

static int mockTelaW = 1920, mockTelaH = 1080;
static unsigned mockCtxGen = 1u;
static int mockLeves = 0, mockMinimos = 0;
static int mockFailCreate = 0;
static GLuint mockNextTex = 10u;
static int createCount = 0, subImageCount = 0, destroyCount = 0, drawCount = 0, esquecerCount = 0;
static int lastDrawOpaque = 0;
static float lastDrawAsp = -1.0f;
static float lastDrawAlpha = -1.0f;
static GfxRect lastDrawRect;
static unsigned char lastPixels[320 * 180 * 4];

void gfx_tamanho_tela(int *w, int *h) { *w = mockTelaW; *h = mockTelaH; }
unsigned gfx_ctx_geracao(void) { return mockCtxGen; }
int gfx_efeitos_leves(void) { return mockLeves; }
int gfx_efeitos_minimos(void) { return mockMinimos; }
void gfx_tex_esquecer(GLuint tex) { (void)tex; esquecerCount++; }

GLuint gfx_tex_rgba_criar(int w, int h, const unsigned char *rgba) {
    assert(w == 320 && h == 180 && rgba != NULL);
    if (mockFailCreate) return 0;
    createCount++;
    memcpy(lastPixels, rgba, sizeof lastPixels);
    return mockNextTex++;
}

static int malhas = 1, malhaCount = 0;
int gfx_veu_pronto(void) { return malhas; }
int gfx_veu_malha(GfxRect r, const GfxVeuVert *v, int n, int modo,
                  const float cor[3], float linha, float a) {
    (void)cor; (void)linha;
    assert(malhas && r.w == 1920.0f && r.h == 1080.0f && n >= 3 && a > 0.0f);
    for (int i = 0; i < n; i++) {
        assert(isfinite(v[i].x) && isfinite(v[i].y) && isfinite(v[i].d) && isfinite(v[i].s));
        assert(v[i].op >= 0.0f && v[i].inc > 0.0f && v[i].inc <= 1.0f);
        if (!modo && (i & 1)) assert(v[i].y > v[i - 1].y && v[i].x == v[i - 1].x);
    }
    malhaCount++;
    return 1;
}

void gfx_tex_rgba_destruir(GLuint tex) {
    assert(tex != 0);
    destroyCount++;
}

void gfx_rect(GfxRect r, GLuint tex, GfxModo modo, float foco,
              float parx, float pary, float raio,
              float cr, float cg, float cb, float ca) {
    (void)foco; (void)parx; (void)pary; (void)cr; (void)cg; (void)cb;
    assert(tex != 0 && modo == GFX_ARTE && raio == 0.0f);
    drawCount++;
    lastDrawRect = r;
    lastDrawOpaque = gfx_arte_opaca_atual;
    lastDrawAsp = gfx_tex_aspect_atual;
    lastDrawAlpha = ca;
}

#undef glTexSubImage2D
void glBindTexture(GLenum target, GLuint texture) {
    assert(target == GL_TEXTURE_2D && texture != 0);
}
void glPixelStorei(GLenum pname, GLint param) {
    assert(pname == GL_UNPACK_ALIGNMENT && param == 1);
}
void glTexSubImage2D(GLenum target, GLint level, GLint xoffset, GLint yoffset,
                     GLsizei width, GLsizei height, GLenum format, GLenum type,
                     const void *pixels) {
    assert(target == GL_TEXTURE_2D && level == 0 && xoffset == 0 && yoffset == 0);
    assert(width == 320 && height == 180 && format == GL_RGBA && type == GL_UNSIGNED_BYTE);
    assert(pixels != NULL);
    subImageCount++;
    memcpy(lastPixels, pixels, sizeof lastPixels);
}

int main(void) {
    P8 s;
    P8Input in = { 1u, 255u, 255u, false, false, false };
    int i;

    p8_init(&s, 0);
#ifdef P8_TEST_VEU_FIO
    /* Com fio: o desenho nunca espera o raster, a textura muda, e o raster de
     * uma visita encerrada nao sobe na seguinte. */
    { static unsigned char primeiro[sizeof lastPixels];
      for (int volta = 0; volta < 4; volta++) {
        int sub0 = subImageCount, criadas = createCount;
        p8_veu_desenhar(&s, 0, 1.0f);
        assert(createCount == criadas + 1 && subImageCount == sub0);
        memcpy(primeiro, lastPixels, sizeof primeiro);
        for (i = 0; i < 40; i++) { p8_tick(&s, in, 1.0f / 60.0f); p8_veu_desenhar(&s, 0, 1.0f); usleep(16000); }
        assert(subImageCount - sub0 >= 10 && subImageCount - sub0 <= 22);
        assert(memcmp(primeiro, lastPixels, sizeof primeiro));
        p8_veu_liberar();
      }
      printf("p8_veu com fio: tudo ok (%d subidas)\n", subImageCount);
      return 0; }
#endif

    /* 1. Safe no-ops: NULL scene, alfa <= 0, gfx uninitialized. */
    p8_veu_desenhar(NULL, 0, 1.0f);
    p8_veu_desenhar(&s, 0, 0.0f);
    p8_veu_desenhar(&s, 0, -0.5f);
    mockFailCreate = 1;
    p8_veu_desenhar(&s, 0, 1.0f);
    assert(createCount == 0 && drawCount == 0);
    mockFailCreate = 0;

    mockTelaW = 0;
    p8_veu_desenhar(&s, 0, 1.0f);
    assert(createCount == 0 && drawCount == 0);
    mockTelaW = 1920;

    /* 2. Normal draw creates 1 texture, draws 1 fullscreen quad, restores gfx state. */
    gfx_tex_aspect_atual = 1.77f;
    gfx_arte_opaca_atual = 0;
    p8_veu_desenhar(&s, 0, 0.85f);
    assert(createCount == 1 && subImageCount == 0 && drawCount == 1);
    assert(lastDrawOpaque == 1 && lastDrawAsp == 0.0f);
    assert(fabsf(lastDrawAlpha - 0.85f) < 1e-5f);
    assert(lastDrawRect.x == 0.0f && lastDrawRect.y == 0.0f &&
           lastDrawRect.w == 1920.0f && lastDrawRect.h == 1080.0f);
    assert(fabsf(gfx_tex_aspect_atual - 1.77f) < 1e-5f);
    assert(gfx_arte_opaca_atual == 0);
    /* Every texel has alpha == 255. */
    for (i = 0; i < 320 * 180; i++) assert(lastPixels[i * 4 + 3] == 255u);

    /* 3. Cadence <= 20 Hz over 1.0s at 60 Hz without reallocating texture. */
    for (i = 0; i < 60; i++) {
        p8_tick(&s, in, 1.0f / 60.0f);
        p8_veu_desenhar(&s, 0, 1.0f);
    }
    assert(createCount == 1);
    assert(subImageCount >= 18 && subImageCount <= 21);
    assert(drawCount == 61);
    assert(esquecerCount == subImageCount);

    /* Center pixel at t ~ 1.0s (peak boot burst) is visibly brighter than base #070911. */
    {
        unsigned char *mid = lastPixels + (90 * 320 + 160) * 4;
        assert(mid[2] > 60u);
        // A máscara radial mantém a luz azul atrás da marca sem estourar o centro.
        assert(mid[2] < 150u && mid[2] > mid[1] && mid[1] > mid[0]);
    }

    /* 4. Reduced mode stays static after initial render, updates on profile change. */
    in.reduced = true;
    p8_tick(&s, in, 0.050f);
    p8_veu_desenhar(&s, 1, 1.0f);
    {
        int before = subImageCount;
        for (i = 0; i < 30; i++) {
            p8_tick(&s, in, 1.0f / 60.0f);
            p8_veu_desenhar(&s, 1, 1.0f);
        }
        assert(subImageCount == before);
        assert(p8_key(&s, in, P8_RIGHT, false) == P8_NONE);
        p8_tick(&s, in, 1.0f / 60.0f);
        p8_veu_desenhar(&s, 1, 1.0f);
        assert(subImageCount == before + 1);
    }

    /* 5. gfx_efeitos_minimos also keeps veil static when idle. */
    mockMinimos = 1;
    p8_tick(&s, in, 0.050f);
    p8_veu_desenhar(&s, 0, 1.0f);
    {
        int before = subImageCount;
        for (i = 0; i < 20; i++) {
            p8_tick(&s, in, 1.0f / 60.0f);
            p8_veu_desenhar(&s, 0, 1.0f);
        }
        assert(subImageCount == before);
    }
    mockMinimos = 0;

    /* 6. Clean release and context generation safety (zero leak). */
    p8_veu_liberar();
    assert(destroyCount == 1);
    p8_veu_liberar();
    assert(destroyCount == 1);

    /* Recreate on gen 1, bump to gen 2: liberar must NOT destroy stale gen-1 texture. */
    p8_veu_desenhar(&s, 0, 1.0f);
    assert(createCount == 2);
    mockCtxGen = 2u;
    p8_veu_liberar();
    assert(destroyCount == 1);

    /* 7. Strict 49.960 ms vs 50.000 ms boundary in ALL modes (normal, reduzido, minimos). */
    {
        int modo;
        for (modo = 0; modo < 3; modo++) {
            int red = (modo == 1);
            int before;
            mockMinimos = (modo == 2);
            in.reduced = red ? true : false;
            p8_init(&s, 0);
            if (!red) {
                for (i = 0; i < 240; i++) p8_tick(&s, in, 1.0f / 60.0f);
            } else {
                p8_tick(&s, in, 1.0f / 60.0f);
            }
            mockCtxGen = (unsigned)(10 + modo);
            p8_veu_desenhar(&s, red, 1.0f); /* criacao inicial (tex == 0) */

            /* 49.960 ms depois (mesmo com salto brusco de foco/cor): 0 uploads! */
            before = createCount + subImageCount;
            p8_tick(&s, in, 0.04996f);
            s.x = 0.90f;
            s.rgb[0] = 245.0f; s.rgb[1] = 40.0f; s.rgb[2] = 20.0f;
            p8_veu_desenhar(&s, red, 1.0f);
            assert(createCount + subImageCount == before);

            /* Novo intervalo limpo de exatamente 50.000 ms: DEVE fazer 1 upload! */
            mockCtxGen = (unsigned)(20 + modo);
            s.x = 0.10f;
            s.rgb[0] = 15.0f; s.rgb[1] = 220.0f; s.rgb[2] = 240.0f;
            p8_veu_desenhar(&s, red, 1.0f);
            before = createCount + subImageCount;
            p8_tick(&s, in, 0.050f);
            s.x = 0.90f;
            s.rgb[0] = 245.0f; s.rgb[1] = 40.0f; s.rgb[2] = 20.0f;
            p8_veu_desenhar(&s, red, 1.0f);
            assert(createCount + subImageCount == before + 1);
            p8_veu_liberar();
        }
        mockMinimos = 0;
        in.reduced = false;
    }

    /* 8. Strict >= 50 ms (<= 20 Hz) cadence under 12 consecutive focus/color jumps
     *    at 60 Hz in ALL modes: normal, reduzido = 1, and gfx_efeitos_minimos() = 1. */
    {
        int modo;
        for (modo = 0; modo < 3; modo++) {
            int red = (modo == 1);
            double uploadMs[32];
            int nUp = 0;
            int prevTot;
            double lastColdMs = -1000.0;

            mockMinimos = (modo == 2);
            in.reduced = red ? true : false;
            p8_init(&s, 0);
            if (!red) {
                /* Settle past boot intro (t = 4.0s) so p8_key does not jump s.time. */
                for (i = 0; i < 240; i++) p8_tick(&s, in, 1.0f / 60.0f);
            } else {
                p8_tick(&s, in, 1.0f / 60.0f);
            }

            /* Cold texture (criacao inicial no quadro 0): 12 quadros com saltos a 60 Hz. */
            mockCtxGen = (unsigned)(30 + modo);
            prevTot = createCount + subImageCount;
            for (i = 0; i < 12; i++) {
                int curTot;
                p8_key(&s, in, (i & 1) ? P8_LEFT : P8_RIGHT, false);
                p8_tick(&s, in, 1.0f / 60.0f);
                /* Force large focus position and color jumps every single frame. */
                s.x = (i & 1) ? 0.90f : 0.10f;
                s.rgb[0] = (i & 1) ? 245.0f : 15.0f;
                s.rgb[1] = (i & 1) ? 40.0f : 220.0f;
                s.rgb[2] = (i & 1) ? 20.0f : 240.0f;
                p8_veu_desenhar(&s, red, 1.0f);
                curTot = createCount + subImageCount;
                if (curTot > prevTot) {
                    assert(nUp < 32);
                    uploadMs[nUp++] = (double)i * (1000.0 / 60.0);
                    prevTot = curTot;
                }
            }
            assert(nUp >= 2 && nUp <= 5);
            for (i = 1; i < nUp; i++) {
                double gapMs = uploadMs[i] - uploadMs[i - 1];
                assert(gapMs >= 50.0 - 1e-4);
            }
            lastColdMs = uploadMs[nUp - 1];

            /* Warm texture (already created): 12 more frames with jumps every frame. */
            nUp = 0;
            prevTot = createCount + subImageCount;
            for (i = 0; i < 12; i++) {
                int curTot;
                p8_key(&s, in, (i & 1) ? P8_RIGHT : P8_LEFT, false);
                p8_tick(&s, in, 1.0f / 60.0f);
                s.x = (i & 1) ? 0.12f : 0.88f;
                s.rgb[0] = (i & 1) ? 25.0f : 235.0f;
                s.rgb[1] = (i & 1) ? 210.0f : 30.0f;
                s.rgb[2] = (i & 1) ? 235.0f : 45.0f;
                p8_veu_desenhar(&s, red, 1.0f);
                curTot = createCount + subImageCount;
                if (curTot > prevTot) {
                    assert(nUp < 32);
                    uploadMs[nUp++] = (double)(12 + i) * (1000.0 / 60.0);
                    prevTot = curTot;
                }
            }
            assert(nUp >= 2 && nUp <= 5);
            assert(uploadMs[0] - lastColdMs >= 50.0 - 1e-4);
            for (i = 1; i < nUp; i++) {
                double gapMs = uploadMs[i] - uploadMs[i - 1];
                assert(gapMs >= 50.0 - 1e-4);
            }
            p8_veu_liberar();
        }
        mockMinimos = 0;
        in.reduced = false;
    }

    puts("p8_veu (GPU cadence/leak/safety): tudo ok");
    return 0;
}

#endif
