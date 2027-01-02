#ifndef NUVIO_PERFIS8_H
#define NUVIO_PERFIS8_H
#include <stdbool.h>
#include <stdint.h>
/* Coordinates are logical pixels (1920x1080), time in seconds, RGB in 0..255. */
#define P8_HOME_AUTO_S 1.65f
enum { P8_COUNT = 8, P8_MANAGE = 8 };
typedef enum { P8_LEFT, P8_RIGHT, P8_UP, P8_DOWN, P8_OK, P8_BACK } P8Key;
typedef enum { P8_NONE, P8_SELECT, P8_EDIT, P8_EXIT } P8Action;
typedef struct { float x, y, w, h; } P8Rect;
typedef struct {
    uint64_t generation; /* change on account, order or history replacement */
    unsigned allowed;    /* bit i: unprotected AND may enter AND history available */
    unsigned ready;      /* bit i: artwork or fallback ready for this generation */
    bool blocked, reduced, automatic; /* automatic only after authorization */
} P8Input;
typedef struct {
    int slot, preview;
    bool manage, initialized, automatic;
    uint64_t generation;
    float time, phase, x, rgb[3], weight[9], from[9], elapsed, cinema, age;
    int target;
    float landing;
    bool entering, waitingHome; /* keep the veil moving while the catalog loads */
    double clock; /* monotonic elapsed seconds (advances even in reduced/time-capped modes) */
} P8;
void p8_init(P8 *s, int active);
P8Action p8_key(P8 *s, P8Input in, P8Key key, bool repeat);
void p8_tick(P8 *s, P8Input in, float seconds);
/* Fila variavel depois do boot. Centro normalizado de 0 a 1, incluindo o +. */
void p8_tick_fila(P8 *s, P8Input in, float seconds, float centro, bool adicionar);
P8Rect p8_avatar(const P8 *s, int i);
P8Rect p8_manage(const P8 *s);
P8Rect p8_logo(const P8 *s, float *opacity);
void p8_enter(P8 *s); /* only after the host confirms profile access */
float p8_home(const P8 *s);
float p8_intro(const P8 *s, int order); /* header 0, profiles 1..8, manage 9, cinema 10 */
#endif
