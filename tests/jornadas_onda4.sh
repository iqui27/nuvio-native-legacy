#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-onda4.XXXXXX")
trap 'rm -rf "$dir"' EXIT

flags=(-O1 -g -Wall -Wextra -ffunction-sections -fdata-sections)
if [ "${SANITIZE:-0}" = 1 ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
fi

sdl_inc=()
if pkg-config --exists sdl2 2>/dev/null; then
  read -r -a sdl_inc <<< "$(pkg-config --cflags sdl2)"
elif [ -d /usr/include/SDL2 ]; then
  sdl_inc=(-I/usr/include/SDL2)
elif [ -d /opt/homebrew/include/SDL2 ]; then
  sdl_inc=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
else
  # Fallback minimo apenas quando o host nao tem headers SDL2/GLES2 instalados.
  mkdir -p "$dir/stub_sdl/SDL2" "$dir/stub_sdl/GLES2"
  cat > "$dir/stub_sdl/GLES2/gl2.h" <<'EOF'
#ifndef STUB_GL2_H
#define STUB_GL2_H
typedef unsigned int GLuint;
typedef int GLint;
typedef int GLsizei;
typedef unsigned int GLenum;
typedef float GLfloat;
typedef void GLvoid;
static inline void glTexImage2D(GLenum t, GLint l, GLint i, GLsizei w, GLsizei h,
                                GLint b, GLenum f, GLenum ty, const void *p) {
  (void)t; (void)l; (void)i; (void)w; (void)h; (void)b; (void)f; (void)ty; (void)p;
}
static inline void glTexSubImage2D(GLenum t, GLint l, GLint x, GLint y, GLsizei w,
                                   GLsizei h, GLenum f, GLenum ty, const void *p) {
  (void)t; (void)l; (void)x; (void)y; (void)w; (void)h; (void)f; (void)ty; (void)p;
}
#endif
EOF
  cat > "$dir/stub_sdl/SDL2/SDL.h" <<'EOF'
#ifndef STUB_SDL_H
#define STUB_SDL_H
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t Uint32;
typedef uint64_t Uint64;
typedef int32_t  Sint32;
typedef uint8_t  Uint8;
typedef int SDL_bool;
typedef int SDL_Keycode;
typedef int SDL_Scancode;
#define SDL_snprintf snprintf
#define SDL_strcmp strcmp
enum {
  SDL_KEYDOWN = 0x300,
  SDL_KEYUP = 0x301,
  SDL_TEXTINPUT = 0x303,
  SDL_SCANCODE_BACKSPACE = 42,
  SDL_SCANCODE_ESCAPE = 41,
  SDLK_ESCAPE = 27,
  SDLK_RETURN = 13,
  SDLK_KP_ENTER = 271,
  SDLK_TAB = 9,
  SDLK_BACKSPACE = 8,
  SDLK_DELETE = 127,
  SDLK_RIGHT = 0x4000004f,
  SDLK_LEFT = 0x40000050,
  SDLK_DOWN = 0x40000051,
  SDLK_UP = 0x40000052,
  SDLK_AC_BACK = 0x4000010e,
  SDLK_SELECT = 0x40000077
};
typedef struct { SDL_Keycode sym; SDL_Scancode scancode; } SDL_Keysym;
typedef struct { Uint32 type; Uint8 repeat; SDL_Keysym keysym; } SDL_KeyboardEvent;
typedef union { Uint32 type; SDL_KeyboardEvent key; struct { Uint32 type; char text[32]; } text; } SDL_Event;
Uint32 SDL_GetTicks(void);
#endif
EOF
  cat > "$dir/stub_sdl/SDL2/SDL_stdinc.h" <<'EOF'
#include <SDL2/SDL.h>
EOF
  sdl_inc=(-I"$dir/stub_sdl")
fi

ld_gc=(-Wl,--gc-sections)
if [ "$(uname -s)" = Darwin ]; then
  ld_gc=(-Wl,-dead_strip)
fi

"${CC:-cc}" "${flags[@]}" -DONDA4_STUBS -Isrc "${sdl_inc[@]}" -c tests/jornadas_onda4.c -o "$dir/stubs.o"
fontes=(tests/jornadas_onda4.c "$dir/stubs.o" src/caca.c src/cacadados.c src/cacavisto.c
        src/conquista.c src/conquistasdados.c src/conquistasregra.c src/conquistasarte.c
        src/js.c src/buscanorm.c src/spotpessoa.c src/layout.c)
"${CC:-cc}" "${flags[@]}" -Isrc "${sdl_inc[@]}" "${fontes[@]}" "${ld_gc[@]}" -pthread -lm -o "$dir/test"
"$dir/test" "$dir"

"${CC:-cc}" "${flags[@]}" -Isrc "${sdl_inc[@]}" -DNV_TOUCH_UI -DNV_DESKTOP_UI -DNV_LINUX_DESKTOP \
  "${fontes[@]}" "${ld_gc[@]}" -pthread -lm -o "$dir/desktop"
for caso in backspace mouse fechar portas transporte; do
  "$dir/desktop" "$dir" "$caso"
done
