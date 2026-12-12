#!/bin/bash
# #524: anime/series/movie collision isolation across catalog, syncprog, and diary stats.
set -euo pipefail
cd "$(dirname "$0")/.."
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
out=$(mktemp "${TMPDIR:-/tmp}/nuvio-anime524-tests.XXXXXX")
inc=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-anime524-inc.XXXXXX")
trap 'rm -f "$out"; rm -rf "$inc"' EXIT

sdl_flags=()
if [ -d /opt/homebrew/include/SDL2 ]; then
  sdl_flags=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
elif command -v pkg-config >/dev/null 2>&1 && pkg-config --exists sdl2; then
  read -r -a sdl_flags <<< "$(pkg-config --cflags sdl2)"
else
  mkdir -p "$inc/SDL2"
  cp tests/audioext_ui_sdk/SDL2/SDL_stdinc.h "$inc/SDL2/"
  cat > "$inc/SDL2/SDL.h" <<'SDL_EOF'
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
  struct { Uint32 type; Uint32 timestamp; Uint32 windowID; Uint8 state; Uint8 repeat;
    struct { SDL_Scancode scancode; SDL_Keycode sym; Uint16 mod; } keysym; } key;
  struct { Uint32 type; Sint32 x; Sint32 y; Uint8 button; Uint8 clicks; } button;
  struct { Uint32 type; Sint32 x; Sint32 y; } motion;
  struct { Uint32 type; Sint32 x; Sint32 y; } wheel;
  Uint8 pad[64];
} SDL_Event;
#endif
SDL_EOF
  sdl_flags=(-I"$inc" -I"$inc/SDL2")
fi

cc ${flags[@]+"${flags[@]}"}   src/catalogo.c src/syncprog.c src/progresso.c   src/diario.c src/diarionomes.c src/diariofontes.c src/diarioperfil.c   src/js.c src/jsw.c tests/anime_identity524.c   -Isrc "${sdl_flags[@]}" -pthread -o "$out" -O1 -g -Wall -Wextra   -Wno-unused-parameter -Wno-deprecated-declarations
TZ=America/Sao_Paulo "$out"
