#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# TASK-243: distancia/corte de temporadas sem signed overflow (UBSan).
#   bash tests/epdist_overflow.sh           # ASan + UBSan (padrao)
#   SANITIZE=0 bash tests/epdist_overflow.sh
set -eu
cd "$(dirname "$0")/.."
DIR=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-epdist.XXXXXX")
trap 'rm -rf "$DIR"' EXIT
# SDL/GLES entram apenas por descoberta.c -> ajustes.h, que este harness nao
# usa em runtime. O runner portatil nao instala esses dev packages (e o
# -I/opt/homebrew/include abaixo so existe no Mac); os cabecalhos minimos
# preservam o teste de distribuicao sem fingir validacao de UI — mesmo
# padrao do hist_semlogin.sh.
mkdir -p "$DIR/include/SDL2" "$DIR/include/GLES2"
cat > "$DIR/include/SDL2/SDL_stdinc.h" <<'SDL'
#include <stdint.h>
typedef uint32_t Uint32;
typedef uint64_t Uint64;
typedef int32_t Sint32;
typedef int64_t Sint64;
typedef uint8_t Uint8;
SDL
cat > "$DIR/include/SDL2/SDL.h" <<'SDL'
#include <SDL2/SDL_stdinc.h>
typedef union SDL_Event SDL_Event;
typedef struct SDL_Surface SDL_Surface;
typedef struct SDL_mutex SDL_mutex;
typedef struct SDL_Thread SDL_Thread;
void SDL_Delay(Uint32);
Uint64 SDL_GetTicks(void);
SDL_mutex *SDL_CreateMutex(void);
void SDL_LockMutex(SDL_mutex *);
void SDL_UnlockMutex(SDL_mutex *);
SDL_Thread *SDL_CreateThread(int (*)(void *), const char *, void *);
void SDL_DetachThread(SDL_Thread *);
SDL
cat > "$DIR/include/GLES2/gl2.h" <<'GLES'
typedef unsigned int GLenum;
typedef unsigned int GLuint;
typedef int GLint;
typedef int GLsizei;
typedef unsigned char GLboolean;
typedef float GLfloat;
typedef void GLvoid;
typedef char GLchar;
typedef ptrdiff_t GLsizeiptr;
void glTexImage2D(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void *);
void glTexSubImage2D(GLenum, GLint, GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, const void *);
GLES
flags=(-ffunction-sections -fdata-sections)
if [ "$(uname -s)" = Darwin ]; then flags+=(-Wl,-dead_strip); else flags+=(-Wl,--gc-sections); fi
if [ "${SANITIZE:-1}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all); fi
cc -O1 -g -std=gnu11 -w -DNV_GLES_NO_MAC -Isrc -I"$DIR/include" -I/opt/homebrew/include \
  tests/epdist_overflow.c -lz -lm -lpthread \
  "${flags[@]}" -o "$DIR/teste"
ASAN_OPTIONS=detect_leaks=0 "$DIR/teste"
