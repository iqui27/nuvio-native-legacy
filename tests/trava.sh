#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp "${TMPDIR:-/tmp}/nv-trava.XXXXXX")
out_ui=$(mktemp "${TMPDIR:-/tmp}/nv-travaui.XXXXXX")
out_rede=$(mktemp "${TMPDIR:-/tmp}/nv-travarede-amigos.XXXXXX")
inc=$(mktemp -d "${TMPDIR:-/tmp}/nv-trava-inc.XXXXXX")
trap 'rm -f "$out" "$out_ui" "$out_rede"; rm -rf "$inc"' EXIT
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then
  flags=(-fsanitize=address,undefined -fno-omit-frame-pointer)
fi

sdl_flags=()
if [ -d /opt/homebrew/include/SDL2 ]; then
  sdl_flags=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
elif command -v pkg-config >/dev/null 2>&1 && pkg-config --exists sdl2; then
  read -r -a sdl_flags <<< "$(pkg-config --cflags sdl2)"
else
  mkdir -p "$inc/SDL2"
  cp tests/audioext_ui_sdk/SDL2/SDL_stdinc.h "$inc/SDL2/"
  cat > "$inc/SDL2/SDL.h" <<'EOF'
#ifndef NV_TEST_SDL_WRAP_H
#define NV_TEST_SDL_WRAP_H
#include "SDL_stdinc.h"
typedef Sint32 SDL_Keycode;
typedef enum { SDL_FALSE, SDL_TRUE } SDL_bool;
enum { SDL_KEYDOWN = 0x300, SDL_KEYUP = 0x301, SDLK_RETURN = 13, SDLK_ESCAPE = 27,
  SDLK_BACKSPACE = 8, SDLK_SPACE = 32, SDLK_0 = 48, SDLK_9 = 57,
  SDLK_RIGHT = 1073741903, SDLK_LEFT, SDLK_DOWN, SDLK_UP,
  SDLK_KP_ENTER = 1073741912, SDLK_KP_1 = 1073741913, SDLK_KP_9 = 1073741921,
  SDLK_KP_0 = 1073741922, SDLK_AC_BACK = 1073742094,
  SDL_MOUSEMOTION = 0x400, SDL_MOUSEBUTTONDOWN = 0x401, SDL_MOUSEWHEEL = 0x403 };
typedef int SDL_Scancode;
typedef union {
  Uint32 type;
  struct { Uint32 type; Uint8 repeat; struct { SDL_Keycode sym; int scancode; } keysym; } key;
  struct { Uint32 type; int y; } wheel;
} SDL_Event;
typedef struct SDL_mutex SDL_mutex;
typedef struct SDL_Thread SDL_Thread;
typedef int (*SDL_ThreadFunction)(void *);
Uint32 SDL_GetTicks(void);
Uint64 SDL_GetTicks64(void);
SDL_mutex *SDL_CreateMutex(void);
int SDL_LockMutex(SDL_mutex *);
int SDL_UnlockMutex(SDL_mutex *);
SDL_Thread *SDL_CreateThread(SDL_ThreadFunction, const char *, void *);
void SDL_DetachThread(SDL_Thread *);
#endif
EOF
  sdl_flags=(-I"$inc")
fi

if [ ! -f /usr/include/GLES2/gl2.h ] && [ ! -d /System/Library/Frameworks/OpenGL.framework ]; then
  mkdir -p "$inc/GLES2"
  cat > "$inc/GLES2/gl2.h" <<'EOF'
#ifndef NV_TEST_GL2_H
#define NV_TEST_GL2_H
typedef unsigned GLuint, GLenum;
typedef int GLsizei, GLint;
static inline void glTexImage2D(GLenum a, GLint b, GLint c, GLsizei d, GLsizei e,
    GLint f, GLenum g, GLenum h, const void *p) {
  (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; (void)g; (void)h; (void)p;
}
static inline void glTexSubImage2D(GLenum a, GLint b, GLint c, GLint d, GLsizei e,
    GLsizei f, GLenum g, GLenum h, const void *p) {
  (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; (void)g; (void)h; (void)p;
}
#endif
EOF
  sdl_flags+=(-I"$inc")
fi

cc ${flags[@]+"${flags[@]}"} src/trava.c src/dados.c src/js.c tests/trava.c tests/pn_stubs.c \
  -Isrc -o "$out" -O1 -g -Wall -Wextra -Wno-unused-parameter \
  -Wno-deprecated-declarations -Wno-macro-redefined
"$out"

cc ${flags[@]+"${flags[@]}"} -DTESTE_TRAVAUI src/travaui.c src/trava.c src/dados.c src/js.c tests/trava.c tests/pn_stubs.c \
  -Isrc "${sdl_flags[@]}" -lm -o "$out_ui" -O1 -g -Wall -Wextra -Wno-unused-parameter \
  -Wno-deprecated-declarations -Wno-macro-redefined
"$out_ui"

cc ${flags[@]+"${flags[@]}"} -DTESTE_TRAVAREDE_AMIGOS -DNV_REC_URL=\"https://rec.test\" \
  src/travarede.c src/travajuntos.c src/trava.c src/diario.c src/diarionomes.c src/dados.c src/js.c src/jsw.c tests/trava.c tests/pn_stubs.c \
  -Isrc "${sdl_flags[@]}" -lm -o "$out_rede" -O1 -g -Wall -Wextra -Wno-unused-parameter \
  -Wno-deprecated-declarations -Wno-macro-redefined
"$out_rede"
