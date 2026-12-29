#!/bin/sh
set -eu

RAIZ=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$RAIZ"

CC=${CC:-cc}
TMP=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-diarioui.XXXXXX")
trap 'rm -rf "$TMP"' EXIT

NUVEM_FLAG=""
if ! grep -q "diarionuvem_status" src/diarionuvem.h; then
  NUVEM_FLAG="-DNV_DIARIOUI_SEM_NUVEM_H"
fi

SDL_FLAGS=""
if command -v pkg-config >/dev/null 2>&1 && pkg-config --exists sdl2 2>/dev/null; then
  SDL_FLAGS=$(pkg-config --cflags sdl2)
fi

# Shims portateis quando headers de SDL2 ou GLES2 nao estao instalados no host
printf '#include <SDL2/SDL.h>\n' | $CC $SDL_FLAGS -x c -E - >/dev/null 2>&1 || {
  mkdir -p "$TMP/shim/SDL2"
  cat > "$TMP/shim/SDL2/SDL_stdinc.h" <<'EOF'
#ifndef SDL_STDINC_H_SHIM
#define SDL_STDINC_H_SHIM
#include <stddef.h>
#include <stdint.h>
typedef enum { SDL_FALSE = 0, SDL_TRUE = 1 } SDL_bool;
typedef uint8_t  Uint8;
typedef uint16_t Uint16;
typedef uint32_t Uint32;
typedef uint64_t Uint64;
typedef int32_t  Sint32;
typedef int64_t  Sint64;
#endif
EOF
  cat > "$TMP/shim/SDL2/SDL.h" <<'EOF'
#ifndef SDL_H_SHIM
#define SDL_H_SHIM
#include "SDL_stdinc.h"
typedef struct SDL_Window SDL_Window;
typedef struct SDL_Renderer SDL_Renderer;
typedef struct SDL_Surface { int w, h; void *pixels; } SDL_Surface;
typedef int SDL_Keycode;
typedef int SDL_Scancode;

#define SDLK_RETURN    13
#define SDLK_ESCAPE    27
#define SDLK_SPACE     32
#define SDLK_BACKSPACE 8
#define SDLK_DELETE    127
#define SDLK_KP_ENTER  0x40000058
#define SDLK_RIGHT     0x4000004f
#define SDLK_LEFT      0x40000050
#define SDLK_DOWN      0x40000051
#define SDLK_UP        0x40000052
#define SDLK_PAGEUP    0x4000004b
#define SDLK_PAGEDOWN  0x4000004e
#define SDLK_AC_BACK   0x4000010e
#define SDL_SCANCODE_UNKNOWN     0
#define SDL_SCANCODE_WEBOS_BACK  0x4000010e
#define SDL_WEBOS_SCANCODE_BACK  0x4000010e
#define SDL_WEBOS_SCANCODE_CH_UP   0x40000101
#define SDL_WEBOS_SCANCODE_CH_DOWN 0x40000102
#define SDL_WEBOS_SCANCODE_YELLOW  0x40000103
#define SDL_WEBOS_SCANCODE_GREEN   0x40000104
#define SDL_WEBOS_SCANCODE_BLUE    0x40000105
#define SDL_WEBOS_SCANCODE_CURSOR_SHOW 0x40000106

#define SDL_KEYDOWN         0x300
#define SDL_MOUSEMOTION     0x400
#define SDL_MOUSEBUTTONDOWN 0x401
#define SDL_MOUSEBUTTONUP   0x402
#define SDL_MOUSEWHEEL      0x403

typedef struct { SDL_Scancode scancode; SDL_Keycode sym; Uint16 mod; } SDL_Keysym;
typedef struct { Uint32 type; Uint8 state; Uint8 repeat; SDL_Keysym keysym; } SDL_KeyboardEvent;
typedef struct { Uint32 type; Sint32 x, y; } SDL_MouseMotionEvent;
typedef struct { Uint32 type; Uint8 button; Sint32 x, y; } SDL_MouseButtonEvent;
typedef struct { Uint32 type; Sint32 x, y; } SDL_MouseWheelEvent;
typedef union SDL_Event {
  Uint32 type;
  SDL_KeyboardEvent key;
  SDL_MouseMotionEvent motion;
  SDL_MouseButtonEvent button;
  SDL_MouseWheelEvent wheel;
} SDL_Event;

static inline Uint32 SDL_GetTicks(void) { return 0; }
static inline int SDL_ShowCursor(int toggle) { (void)toggle; return 1; }
static inline void SDL_GL_GetDrawableSize(SDL_Window *w, int *pw, int *ph) {
  (void)w; if (pw) *pw = 1920; if (ph) *ph = 1080;
}
static inline void SDL_GetWindowSize(SDL_Window *w, int *pw, int *ph) {
  (void)w; if (pw) *pw = 1920; if (ph) *ph = 1080;
}
static inline SDL_bool SDL_webOSCursorVisibility(SDL_bool vis) { return vis; }
#endif
EOF
}

printf '#include "gl_compat.h"\n' | $CC -Isrc -x c -E - >/dev/null 2>&1 || {
  mkdir -p "$TMP/shim/GLES2"
  cat > "$TMP/shim/GLES2/gl2.h" <<'EOF'
#ifndef GLES2_GL2_H_SHIM
#define GLES2_GL2_H_SHIM
typedef unsigned int GLuint;
typedef int          GLint;
typedef int          GLsizei;
typedef unsigned int GLenum;
typedef float        GLfloat;
typedef float        GLclampf;
typedef unsigned char GLboolean;
typedef unsigned char GLubyte;
static inline void glTexImage2D(GLenum t, GLint l, GLint ic, GLsizei w, GLsizei h,
                                GLint b, GLenum f, GLenum ty, const void *p) {
  (void)t; (void)l; (void)ic; (void)w; (void)h; (void)b; (void)f; (void)ty; (void)p;
}
static inline void glTexSubImage2D(GLenum t, GLint l, GLint x, GLint y, GLsizei w,
                                   GLsizei h, GLenum f, GLenum ty, const void *p) {
  (void)t; (void)l; (void)x; (void)y; (void)w; (void)h; (void)f; (void)ty; (void)p;
}
#endif
EOF
}

if [ -d "$TMP/shim" ]; then
  export C_INCLUDE_PATH="$TMP/shim${C_INCLUDE_PATH:+:$C_INCLUDE_PATH}"
fi

SAN=""
if [ "${SANITIZE:-0}" = "1" ]; then
  SAN="-fsanitize=address,undefined -g -O1"
fi

# 1. Verifica compilacao de producao (sem NV_DIARIOUI_TEST) estritamente sem avisos.
$CC -Isrc $SDL_FLAGS $NUVEM_FLAG -Wall -Wextra -Werror -O2 -c src/diarioui.c -o "$TMP/diarioui_prod.o"

# 2. Compila nossa unidade de UI + teste com -Werror e liga modulos base do repositorio.
$CC -Isrc $SDL_FLAGS $NUVEM_FLAG -DNV_DIARIOUI_TEST -Wall -Wextra -Werror $SAN -c src/diarioui.c -o "$TMP/diarioui_test_u.o"
$CC -Isrc $SDL_FLAGS $NUVEM_FLAG -DNV_DIARIOUI_TEST -Wall -Wextra -Werror $SAN -c tests/diarioui.c -o "$TMP/tests_diarioui.o"
$CC -Isrc -Wall -Wextra -Wno-format-truncation $SAN -c src/diario.c -o "$TMP/diario.o"
$CC -Isrc -Wall -Wextra $SAN -c src/jsw.c -o "$TMP/jsw.o"
$CC -Isrc -Wall -Wextra $SAN -c src/diarionomes.c -o "$TMP/diarionomes.o"
$CC -Isrc -Wall -Wextra $SAN -c src/corviva.c -o "$TMP/corviva.o"
$CC -Isrc -Wall -Wextra $SAN -c src/dormiu.c -o "$TMP/dormiu.o"
$CC -Isrc $SDL_FLAGS -Wall -Wextra -Werror $SAN -c src/diarioperfil.c -o "$TMP/diarioperfil.o"
$CC -Isrc -Wall -Wextra $SAN -c tests/dados_ler_estado_stub.c -o "$TMP/dados_ler_estado_stub.o"
$CC -Isrc $SDL_FLAGS -Wall -Wextra -Werror $SAN -c tests/pn_stubs.c -o "$TMP/pn_stubs.o"

$CC $SAN "$TMP/tests_diarioui.o" "$TMP/diarioui_test_u.o" \
  "$TMP/diario.o" "$TMP/jsw.o" "$TMP/diarionomes.o" "$TMP/corviva.o" "$TMP/dormiu.o" "$TMP/diarioperfil.o" "$TMP/dados_ler_estado_stub.o" "$TMP/pn_stubs.o" \
  -o "$TMP/diarioui_test" -pthread -lm

"$TMP/diarioui_test"
