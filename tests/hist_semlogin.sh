#!/bin/bash
# Sem login, a troca de perfil tem de trocar o contexto do historico em
# memoria — sync.c, catalogo.c, contapend.c e vistoep.c de producao, com
# sessao/perfis/rede/disco dublados. Ver o cabecalho de tests/hist_semlogin.c.
#
#   bash tests/hist_semlogin.sh        (SANITIZE=1 para ASan/UBSan, SANITIZE=thread para TSan)
set -euo pipefail
cd "$(dirname "$0")/.."
dir="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-hist-semlogin-XXXXXX")"
trap 'rm -rf "$dir"' EXIT
# SDL/GLES entram apenas por plugins.h -> streams.h, que este harness nao usa.
# O runner portatil nao instala esses dev packages; os cabecalhos minimos
# preservam o teste de sync/catalogo sem fingir validacao de UI.
mkdir -p "$dir/include/SDL2" "$dir/include/GLES2"
cat > "$dir/include/SDL2/SDL_stdinc.h" <<'SDL'
#include <stdint.h>
typedef uint32_t Uint32;
typedef uint64_t Uint64;
typedef int32_t Sint32;
typedef int64_t Sint64;
typedef uint8_t Uint8;
SDL
cat > "$dir/include/SDL2/SDL.h" <<'SDL'
#include <SDL2/SDL_stdinc.h>
typedef union SDL_Event SDL_Event;
typedef struct SDL_Surface SDL_Surface;
SDL
for h in SDL_image.h SDL_opengl.h SDL_opengl_glext.h SDL_syswm.h SDL_timer.h SDL_ttf.h; do
  printf '#include <SDL2/SDL.h>\n' > "$dir/include/SDL2/$h"
done
cat > "$dir/include/GLES2/gl2.h" <<'GLES'
typedef unsigned int GLenum;
typedef unsigned int GLuint;
typedef int GLint;
typedef int GLsizei;
void glTexImage2D(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void *);
void glTexSubImage2D(GLenum, GLint, GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, const void *);
GLES
flags=(-O1 -g -Isrc -I"$dir/include" -pthread -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
       -Wall -Wno-deprecated-declarations -Wno-macro-redefined)
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
if [ "${SANITIZE:-0}" = thread ]; then flags+=(-fsanitize=thread); fi
cc "${flags[@]}" src/sync.c src/catalogo.c src/contapend.c src/vistoep.c \
  src/catordem.c src/catordemcache.c src/contacache.c src/js.c src/jsw.c \
  tests/catalogo_boundary_stub.c tests/hist_semlogin.c -o "$dir/teste"
NV_T_DIR="$dir" "$dir/teste"
