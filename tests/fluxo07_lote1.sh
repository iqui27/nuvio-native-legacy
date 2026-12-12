#!/bin/bash
# Testes do Fluxo 07 Lote 1 (Hub H-01..H-19, Item 61, Item 65, T9 200ms/cache e D-12).
set -euo pipefail
cd "$(dirname "$0")/.."

TMP=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-f07-lote1-test.XXXXXX")
trap 'rm -rf "$TMP"' EXIT

CC="${CC:-cc}"
if pkg-config --exists sdl2 2>/dev/null; then
  SDL_FLAGS="$(pkg-config --cflags sdl2)"
elif [ -d /opt/homebrew/include/SDL2 ]; then
  SDL_FLAGS="-I/opt/homebrew/include -I/opt/homebrew/include/SDL2"
else
  mkdir -p "$TMP/inc/SDL2"
  cp tests/audioext_ui_sdk/SDL2/SDL_stdinc.h "$TMP/inc/SDL2/"
  cat > "$TMP/inc/SDL2/SDL.h" <<'EOF'
#ifndef NV_TEST_SDL_WRAP_H
#define NV_TEST_SDL_WRAP_H
#include "SDL_stdinc.h"
typedef Sint32 SDL_Keycode;
typedef enum { SDL_FALSE, SDL_TRUE } SDL_bool;
enum { SDL_KEYDOWN = 0x300, SDL_KEYUP = 0x301, SDLK_RETURN = 13, SDLK_ESCAPE = 27,
  SDLK_BACKSPACE = 8, SDLK_SPACE = 32, SDLK_0 = 48, SDLK_9 = 57,
  SDLK_RIGHT = 1073741903, SDLK_LEFT, SDLK_DOWN, SDLK_UP,
  SDLK_PAGEUP = 1073741899, SDLK_PAGEDOWN = 1073741902,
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
EOF
  SDL_FLAGS="-I$TMP/inc -I$TMP/inc/SDL2"
fi

SAN=""
if [ "${SANITIZE:-0}" = "1" ]; then
  SAN="-fsanitize=address,undefined -g -O1 -fno-omit-frame-pointer"
fi

# 1. Producao estrita sem warnings
$CC -Isrc $SDL_FLAGS -Wall -Wextra -Werror -O2 -c src/perfil.c -o "$TMP/perfil_prod.o"
$CC -Isrc $SDL_FLAGS -Wall -Wextra -Werror -O2 -c src/diarioperfil.c -o "$TMP/diarioperfil_prod.o"

# 2. Unidade de teste com NV_PERFIL_TEST e sanitizers opcionais
$CC -Isrc $SDL_FLAGS -DNV_PERFIL_TEST -Wall -Wextra -Werror $SAN -c src/perfil.c -o "$TMP/perfil_test.o"
$CC -Isrc $SDL_FLAGS -Wall -Wextra -Werror $SAN -c src/diarioperfil.c -o "$TMP/diarioperfil.o"
$CC -Isrc -Wall -Wextra -Wno-format-truncation $SAN -c src/diario.c -o "$TMP/diario.o"
$CC -Isrc -Wall -Wextra $SAN -c src/diarionomes.c -o "$TMP/diarionomes.o"
$CC -Isrc -Wall -Wextra $SAN -c src/corviva.c -o "$TMP/corviva.o"
$CC -Isrc -Wall -Wextra $SAN -c src/dormiu.c -o "$TMP/dormiu.o"
$CC -Isrc -Wall -Wextra $SAN -c src/diarionuvem.c -o "$TMP/diarionuvem.o"
$CC -Isrc -Wall -Wextra $SAN -c src/js.c -o "$TMP/js.o"
$CC -Isrc -Wall -Wextra $SAN -c src/jsw.c -o "$TMP/jsw.o"
$CC -Isrc -Wall -Wextra $SAN -c tests/dados_ler_estado_stub.c -o "$TMP/dados_stub.o"
$CC -Isrc $SDL_FLAGS -DNV_PERFIL_TEST -Wall -Wextra -Werror $SAN -c tests/fluxo07_lote1.c -o "$TMP/f07.o"

$CC $SAN "$TMP/f07.o" "$TMP/perfil_test.o" "$TMP/diarioperfil.o"   "$TMP/diario.o" "$TMP/diarionomes.o" "$TMP/corviva.o" "$TMP/dormiu.o"   "$TMP/diarionuvem.o" "$TMP/js.o" "$TMP/jsw.o" "$TMP/dados_stub.o"   -o "$TMP/fluxo07_lote1" -pthread -lm

TZ=America/Sao_Paulo "$TMP/fluxo07_lote1"
