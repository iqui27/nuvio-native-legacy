#!/usr/bin/env bash
set -euo pipefail

RAIZ=$(cd "$(dirname "$0")/.." && pwd)
cd "$RAIZ"

CC="${CC:-cc}"
CFLAGS=(-std=gnu11 -Wall -Wextra -Werror)
if [[ "${SANITIZE:-0}" == "1" ]]; then
  CFLAGS+=(-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer)
else
  CFLAGS+=(-O2 -g)
fi

TMP=$(mktemp -d "${TMPDIR:-/tmp}/nv-comp-test.XXXXXX")
trap 'rm -rf "$TMP"' EXIT

mkdir -p "$TMP/SDL2" "$TMP/GLES2" "$TMP/emscripten"

cat > "$TMP/SDL2/SDL_stdinc.h" << 'EOF'
#ifndef NV_SHIM_SDL_STDINC_H
#define NV_SHIM_SDL_STDINC_H
#include <stddef.h>
#include <stdint.h>
typedef uint8_t  Uint8;
typedef uint16_t Uint16;
typedef int32_t  Sint32;
typedef uint32_t Uint32;
typedef int64_t  Sint64;
typedef uint64_t Uint64;
typedef int      SDL_bool;
#endif
EOF

cat > "$TMP/SDL2/SDL.h" << 'EOF'
#ifndef NV_SHIM_SDL_H
#define NV_SHIM_SDL_H
#include "SDL_stdinc.h"
typedef int32_t SDL_Keycode;
typedef int     SDL_Scancode;
typedef struct { SDL_Scancode scancode; SDL_Keycode sym; Uint16 mod; Uint32 unused; } SDL_Keysym;
typedef struct { Uint32 type; Uint32 timestamp; Uint32 windowID; Uint8 state; Uint8 repeat; SDL_Keysym keysym; } SDL_KeyboardEvent;
typedef struct { Uint32 type; Uint32 timestamp; int which; int button; Uint8 state; } SDL_ControllerButtonEvent;
typedef union SDL_Event {
  Uint32 type;
  SDL_KeyboardEvent key;
  SDL_ControllerButtonEvent cbutton;
  struct { Uint32 type; Uint8 event; } window;
  Uint8 pad[64];
} SDL_Event;
typedef struct { int x, y, w, h; } SDL_Rect;
typedef struct { Uint8 r, g, b, a; } SDL_Color;
typedef struct SDL_Texture SDL_Texture;
typedef struct SDL_Renderer SDL_Renderer;
typedef struct SDL_Window SDL_Window;
typedef void *SDL_GLContext;
enum {
  SDL_SCANCODE_UNKNOWN = 0,
  SDL_APP_WILLENTERBACKGROUND = 0x103,
  SDL_APP_DIDENTERBACKGROUND,
  SDL_WINDOWEVENT = 0x200,
  SDL_WINDOWEVENT_HIDDEN = 2,
  SDL_WINDOWEVENT_MINIMIZED = 7,
  SDL_WINDOWEVENT_FOCUS_LOST = 13,
  SDL_KEYDOWN = 0x300,
  SDL_KEYUP = 0x301,
  SDL_CONTROLLERBUTTONDOWN = 0x651,
  SDLK_RETURN = '\r',
  SDLK_ESCAPE = 27,
  SDLK_BACKSPACE = 8,
  SDLK_SPACE = ' ',
  SDLK_DELETE = 127,
  SDLK_LEFT = 0x40000050,
  SDLK_RIGHT = 0x4000004f,
  SDLK_DOWN = 0x40000051,
  SDLK_UP = 0x40000052,
  SDLK_KP_ENTER = 0x40000058,
  SDLK_AC_BACK = 0x4000010e
};
static inline Uint32 SDL_GetTicks(void) { return 1000u; }
#endif
EOF

cat > "$TMP/GLES2/gl2.h" << 'EOF'
#ifndef NV_SHIM_GL2_H
#define NV_SHIM_GL2_H
#include <stdint.h>
typedef unsigned int   GLenum;
typedef unsigned int   GLuint;
typedef int            GLint;
typedef int            GLsizei;
typedef unsigned char  GLboolean;
typedef float          GLfloat;
typedef unsigned int   GLbitfield;
typedef char           GLchar;
#define GL_FRAMEBUFFER 0x8D40
#define GL_COLOR_ATTACHMENT0 0x8CE0
#define GL_FRAMEBUFFER_COMPLETE 0x8CD5
#define GL_RGBA 0x1908
#define GL_UNSIGNED_BYTE 0x1401
static inline void glBindFramebuffer(GLenum target, GLuint fb) { (void)target; (void)fb; }
static inline void glTexImage2D(GLenum t, GLint l, GLint inf, GLsizei w, GLsizei h,
                                GLint b, GLenum fmt, GLenum typ, const void *p) {
  (void)t; (void)l; (void)inf; (void)w; (void)h; (void)b; (void)fmt; (void)typ; (void)p;
}
static inline void glTexSubImage2D(GLenum t, GLint l, GLint x, GLint y, GLsizei w, GLsizei h,
                                   GLenum fmt, GLenum typ, const void *p) {
  (void)t; (void)l; (void)x; (void)y; (void)w; (void)h; (void)fmt; (void)typ; (void)p;
}
#endif
EOF

cat > "$TMP/emscripten/websocket.h" << 'EOF'
#ifndef NV_SHIM_EMSCRIPTEN_WS_H
#define NV_SHIM_EMSCRIPTEN_WS_H
#include <stdint.h>
typedef int EMSCRIPTEN_WEBSOCKET_T;
typedef int EM_BOOL;
typedef int EMSCRIPTEN_RESULT;
#define EM_TRUE 1
#define EM_FALSE 0
#define EMSCRIPTEN_RESULT_SUCCESS 0
typedef struct { EMSCRIPTEN_WEBSOCKET_T socket; } EmscriptenWebSocketOpenEvent;
typedef struct { EMSCRIPTEN_WEBSOCKET_T socket; const uint8_t *data; uint32_t numBytes; EM_BOOL isText; } EmscriptenWebSocketMessageEvent;
typedef struct { EMSCRIPTEN_WEBSOCKET_T socket; EM_BOOL wasClean; uint16_t code; char reason[512]; } EmscriptenWebSocketCloseEvent;
typedef struct { EMSCRIPTEN_WEBSOCKET_T socket; } EmscriptenWebSocketErrorEvent;
typedef struct { const char *url; const char *protocols; EM_BOOL createOnMainThread; } EmscriptenWebSocketCreateAttributes;
static inline void emscripten_websocket_init_create_attributes(EmscriptenWebSocketCreateAttributes *a) {
  a->url = 0; a->protocols = 0; a->createOnMainThread = EM_FALSE;
}
static inline EMSCRIPTEN_WEBSOCKET_T emscripten_websocket_new(EmscriptenWebSocketCreateAttributes *a) {
  return (a && a->url && a->url[0]) ? 1 : 0;
}
static inline EMSCRIPTEN_RESULT emscripten_websocket_set_onopen_callback(EMSCRIPTEN_WEBSOCKET_T s, void *u, EM_BOOL (*cb)(int, const EmscriptenWebSocketOpenEvent *, void *)) { (void)s; (void)u; (void)cb; return 0; }
static inline EMSCRIPTEN_RESULT emscripten_websocket_set_onmessage_callback(EMSCRIPTEN_WEBSOCKET_T s, void *u, EM_BOOL (*cb)(int, const EmscriptenWebSocketMessageEvent *, void *)) { (void)s; (void)u; (void)cb; return 0; }
static inline EMSCRIPTEN_RESULT emscripten_websocket_set_onclose_callback(EMSCRIPTEN_WEBSOCKET_T s, void *u, EM_BOOL (*cb)(int, const EmscriptenWebSocketCloseEvent *, void *)) { (void)s; (void)u; (void)cb; return 0; }
static inline EMSCRIPTEN_RESULT emscripten_websocket_set_onerror_callback(EMSCRIPTEN_WEBSOCKET_T s, void *u, EM_BOOL (*cb)(int, const EmscriptenWebSocketErrorEvent *, void *)) { (void)s; (void)u; (void)cb; return 0; }
static inline EMSCRIPTEN_RESULT emscripten_websocket_send_utf8_text(EMSCRIPTEN_WEBSOCKET_T s, const char *t) { (void)s; (void)t; return 0; }
static inline EMSCRIPTEN_RESULT emscripten_websocket_close(EMSCRIPTEN_WEBSOCKET_T s, uint16_t c, const char *r) { (void)s; (void)c; (void)r; return 0; }
static inline EMSCRIPTEN_RESULT emscripten_websocket_delete(EMSCRIPTEN_WEBSOCKET_T s) { (void)s; return 0; }
#endif
EOF

echo "[1/6] Pure CompMotor unit tests (no SDL, no network)"
"$CC" "${CFLAGS[@]}" -DCOMP_MOTOR_PURO -DTESTE_MOTOR -Isrc \
  src/companion.c src/js.c src/jsw.c tests/companion.c \
  -o "$TMP/test_motor"
"$TMP/test_motor"

"$CC" "${CFLAGS[@]}" -DCOMP_MOTOR_PURO -Isrc -I"$TMP" \
  src/companion.c src/js.c src/jsw.c src/corviva.c tests/companion_acento.c \
  -lm -o "$TMP/test_acento"
"$TMP/test_acento"

echo "[2/6] Compile check src/companion.c WITHOUT NV_REC_URL"
"$CC" "${CFLAGS[@]}" -Isrc -I"$TMP" -c src/companion.c -o "$TMP/comp_no_url.o"

"$CC" -std=gnu11 -O2 -Isrc -c src/tweetnacl.c -o "$TMP/nacl.o"   # deslocamentos de proposito: sem -Werror nem UBSan

echo "[3/6] Async client integration tests WITH NV_REC_URL"
"$CC" "${CFLAGS[@]}" -DNV_TESTE -DTESTE_CLIENTE -DNV_REC_URL='"https://rec.nuvio.example"' \
  -Isrc -I"$TMP" \
  src/companion.c src/compcofre.c "$TMP/nacl.o" src/js.c src/jsw.c tests/companion.c \
  -pthread -o "$TMP/test_cliente"
"$TMP/test_cliente"

echo "[4/6] WASM discordws queue cap tests (__EMSCRIPTEN__)"
"$CC" "${CFLAGS[@]}" -DTESTE_WASM -Isrc -I"$TMP" \
  tests/companion.c -o "$TMP/test_wasm"
"$TMP/test_wasm"

echo "[5/6] Native discordws regression test"
"$CC" "${CFLAGS[@]}" -Isrc tests/discordws_local.c -pthread -o "$TMP/test_dws"
"$TMP/test_dws"

echo "[6/6] Nuvio 2.1 Companion UI compile & D-pad smoke tests"
"$CC" "${CFLAGS[@]}" -DTESTE_UI -Isrc -I"$TMP" \
  src/companionui.c tests/companion.c -lm -o "$TMP/test_ui"
"$TMP/test_ui"

# Compile the real search sheet without linking the renderer.
link_gc=-Wl,--gc-sections
if [[ $(uname -s) == Darwin ]]; then link_gc=-Wl,-dead_strip; fi
"$CC" "${CFLAGS[@]}" -DTESTE_BUSCA -Isrc -I"$TMP" -ffunction-sections -fdata-sections \
  tests/companion.c "$link_gc" -lm -o "$TMP/test_busca"
"$TMP/test_busca"

echo "ALL_COMPANION_TESTS_PASSED"
