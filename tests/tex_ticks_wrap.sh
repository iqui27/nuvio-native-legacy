#!/bin/bash
# Regressao portatil do recuo de tex_cache no wrap de SDL_GetTicks.
# SDL/GLES entram so como tipos porque tex_cache.c e o codigo de producao sob
# teste; os cabecalhos minimos sao gerados aqui porque o CI portatil nao instala
# os dev packages. Nao e validacao de UI nem de TV.
set -euo pipefail
cd "$(dirname "$0")/.."
dir="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-tex-ticks-XXXXXX")"
trap 'rm -rf "$dir"' EXIT
mkdir -p "$dir/include/SDL2" "$dir/include/GLES2"
cat > "$dir/include/SDL2/SDL.h" <<'SDL'
#ifndef NV_FAKE_SDL_H
#define NV_FAKE_SDL_H
#include <stdint.h>
#include <stddef.h>
typedef uint32_t Uint32;
typedef uint64_t Uint64;
typedef int32_t Sint32;
typedef int64_t Sint64;
typedef uint8_t Uint8;
typedef struct SDL_mutex SDL_mutex;
typedef struct SDL_cond SDL_cond;
typedef struct SDL_Thread SDL_Thread;
typedef void *SDL_GLContext;
typedef struct SDL_RWops SDL_RWops;
typedef unsigned long SDL_threadID;
#define SDLCALL
typedef int (SDLCALL *SDL_ThreadFunction)(void *data);
#define SDL_INLINE static inline
typedef struct SDL_PixelFormat {
  Uint32 format;
  int BitsPerPixel;
  uint8_t BytesPerPixel;
  int refcount;
} SDL_PixelFormat;
typedef struct SDL_Surface {
  Uint32 flags;
  SDL_PixelFormat *format;
  int w, h;
  int pitch;
  void *pixels;
  void *userdata;
} SDL_Surface;
typedef enum { SDL_THREAD_PRIORITY_NORMAL = 1 } SDL_ThreadPriority;
#define SDL_MAX_SINT32 ((Sint32)0x7fffffff)
#define SDL_PIXELFORMAT_ABGR8888 0x16762004u
#define SDL_ISPIXELFORMAT_INDEXED(fmt) (0)
#define SDL_MUSTLOCK(s) (0)
Uint32 SDL_GetTicks(void);
Uint64 SDL_GetPerformanceCounter(void);
Uint64 SDL_GetPerformanceFrequency(void);
SDL_mutex *SDL_CreateMutex(void);
void SDL_DestroyMutex(SDL_mutex *);
int SDL_LockMutex(SDL_mutex *);
int SDL_TryLockMutex(SDL_mutex *);
int SDL_UnlockMutex(SDL_mutex *);
SDL_cond *SDL_CreateCond(void);
void SDL_DestroyCond(SDL_cond *);
int SDL_CondSignal(SDL_cond *);
int SDL_CondBroadcast(SDL_cond *);
int SDL_CondWait(SDL_cond *, SDL_mutex *);
int SDL_CondWaitTimeout(SDL_cond *, SDL_mutex *, Uint32);
SDL_Thread *SDL_CreateThread(SDL_ThreadFunction, const char *, void *);
void SDL_DetachThread(SDL_Thread *);
void SDL_WaitThread(SDL_Thread *, int *);
int SDL_SetThreadPriority(SDL_ThreadPriority);
SDL_threadID SDL_ThreadID(void);
void SDL_Delay(Uint32);
SDL_RWops *SDL_RWFromConstMem(const void *, int);
SDL_Surface *SDL_ConvertSurfaceFormat(SDL_Surface *, Uint32, Uint32);
int SDL_ConvertPixels(int, int, Uint32, const void *, int, Uint32, void *, int);
int SDL_LockSurface(SDL_Surface *);
void SDL_UnlockSurface(SDL_Surface *);
void SDL_FreeSurface(SDL_Surface *);
SDL_GLContext SDL_GL_GetCurrentContext(void);
int SDL_UpperBlitScaled(SDL_Surface *, const void *, SDL_Surface *, void *);
#define SDL_BlitScaled SDL_UpperBlitScaled
#define SDL_ScaleModeNearest 0
#endif
SDL
cat > "$dir/include/SDL2/SDL_image.h" <<'SDL'
#include <SDL2/SDL.h>
SDL_Surface *IMG_Load(const char *);
SDL_Surface *IMG_Load_RW(SDL_RWops *, int);
const char *IMG_GetError(void);
SDL
for h in SDL_stdinc.h SDL_opengl.h SDL_opengl_glext.h SDL_syswm.h SDL_timer.h SDL_ttf.h; do
  printf '#include <SDL2/SDL.h>\n' > "$dir/include/SDL2/$h"
done
cat > "$dir/include/GLES2/gl2.h" <<'GLES'
#ifndef NV_FAKE_GLES2_H
#define NV_FAKE_GLES2_H
#include <stddef.h>
typedef unsigned int GLenum;
typedef unsigned int GLuint;
typedef int GLint;
typedef int GLsizei;
typedef unsigned char GLboolean;
typedef unsigned int GLbitfield;
typedef float GLfloat;
typedef char GLchar;
typedef ptrdiff_t GLsizeiptr;
#define GL_TEXTURE_2D 0x0DE1
#define GL_TEXTURE_WRAP_S 0x2802
#define GL_TEXTURE_WRAP_T 0x2803
#define GL_TEXTURE_MAG_FILTER 0x2800
#define GL_TEXTURE_MIN_FILTER 0x2801
#define GL_LINEAR 0x2601
#define GL_LINEAR_MIPMAP_NEAREST 0x2701
#define GL_CLAMP_TO_EDGE 0x812F
#define GL_RGBA 0x1908
#define GL_UNSIGNED_BYTE 0x1401
#define GL_NO_ERROR 0
#define GL_INVALID_OPERATION 0x0502
#define GL_RENDERER 0x1F01
#define GL_VERSION 0x1F02
void glBindTexture(GLenum, GLuint);
void glGenTextures(GLsizei, GLuint *);
void glDeleteTextures(GLsizei, const GLuint *);
void glTexParameteri(GLenum, GLenum, GLint);
void glTexImage2D(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void *);
void glTexSubImage2D(GLenum, GLint, GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, const void *);
void glGenerateMipmap(GLenum);
GLenum glGetError(void);
const GLubyte *glGetString(GLenum);
#endif
GLES
# glGetString usa GLubyte; acrescenta sem repetir em quem incluir de novo.
python3 - "$dir/include/GLES2/gl2.h" <<'PY'
import sys
p=sys.argv[1]
s=open(p).read()
s=s.replace('typedef unsigned char GLboolean;', 'typedef unsigned char GLboolean;\ntypedef unsigned char GLubyte;')
open(p,'w').write(s)
PY
cat > "$dir/stubs.c" <<'STUBS'
#include <SDL2/SDL.h>
#include <GLES2/gl2.h>
#include <stdlib.h>
struct SDL_mutex { int trava; };
struct SDL_cond { int n; };
static Uint64 perfilTick;
Uint32 SDL_GetTicks(void) { return 0; }
Uint64 SDL_GetPerformanceCounter(void) { return ++perfilTick; }
Uint64 SDL_GetPerformanceFrequency(void) { return 1000; }
SDL_mutex *SDL_CreateMutex(void) { return calloc(1, sizeof(struct SDL_mutex)); }
void SDL_DestroyMutex(SDL_mutex *m) { free(m); }
int SDL_LockMutex(SDL_mutex *m) { (void)m; return 0; }
int SDL_TryLockMutex(SDL_mutex *m) { (void)m; return 0; }
int SDL_UnlockMutex(SDL_mutex *m) { (void)m; return 0; }
SDL_cond *SDL_CreateCond(void) { return calloc(1, sizeof(struct SDL_cond)); }
void SDL_DestroyCond(SDL_cond *c) { free(c); }
int SDL_CondSignal(SDL_cond *c) { (void)c; return 0; }
int SDL_CondBroadcast(SDL_cond *c) { (void)c; return 0; }
int SDL_CondWait(SDL_cond *c, SDL_mutex *m) { (void)c; (void)m; return 0; }
int SDL_CondWaitTimeout(SDL_cond *c, SDL_mutex *m, Uint32 ms) { (void)c; (void)m; (void)ms; return 0; }
SDL_Thread *SDL_CreateThread(SDL_ThreadFunction fn, const char *nome, void *dados) { (void)fn; (void)nome; (void)dados; return NULL; }
void SDL_DetachThread(SDL_Thread *t) { (void)t; }
void SDL_WaitThread(SDL_Thread *t, int *st) { (void)t; if (st) *st = 0; }
int SDL_SetThreadPriority(SDL_ThreadPriority p) { (void)p; return 0; }
SDL_threadID SDL_ThreadID(void) { return 1; }
void SDL_Delay(Uint32 ms) { (void)ms; }
SDL_RWops *SDL_RWFromConstMem(const void *p, int n) { (void)p; (void)n; return NULL; }
SDL_Surface *SDL_ConvertSurfaceFormat(SDL_Surface *s, Uint32 f, Uint32 flags) { (void)s; (void)f; (void)flags; return NULL; }
int SDL_ConvertPixels(int w, int h, Uint32 sf, const void *sp, int spitch, Uint32 df, void *dp, int dpitch) {
  (void)w; (void)h; (void)sf; (void)sp; (void)spitch; (void)df; (void)dp; (void)dpitch; return -1;
}
int SDL_LockSurface(SDL_Surface *s) { (void)s; return 0; }
void SDL_UnlockSurface(SDL_Surface *s) { (void)s; }
void SDL_FreeSurface(SDL_Surface *s) { free(s); }
SDL_GLContext SDL_GL_GetCurrentContext(void) { return NULL; }
int SDL_UpperBlitScaled(SDL_Surface *a, const void *b, SDL_Surface *c, void *d) { (void)a; (void)b; (void)c; (void)d; return -1; }
SDL_Surface *IMG_Load(const char *p) { (void)p; return NULL; }
SDL_Surface *IMG_Load_RW(SDL_RWops *r, int libera) { (void)r; (void)libera; return NULL; }
const char *IMG_GetError(void) { return "stub"; }
void glBindTexture(GLenum a, GLuint b) { (void)a; (void)b; }
void glGenTextures(GLsizei n, GLuint *t) { GLsizei i; for (i = 0; i < n; i++) t[i] = (GLuint)(i + 1); }
void glDeleteTextures(GLsizei n, const GLuint *t) { (void)n; (void)t; }
void glTexParameteri(GLenum a, GLenum b, GLint c) { (void)a; (void)b; (void)c; }
void glTexImage2D(GLenum a, GLint b, GLint c, GLsizei d, GLsizei e, GLint f, GLenum g, GLenum h, const void *i) {
  (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; (void)g; (void)h; (void)i;
}
void glTexSubImage2D(GLenum a, GLint b, GLint c, GLint d, GLsizei e, GLsizei f, GLenum g, GLenum h, const void *i) {
  (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; (void)g; (void)h; (void)i;
}
void glGenerateMipmap(GLenum a) { (void)a; }
GLenum glGetError(void) { return GL_NO_ERROR; }
const GLubyte *glGetString(GLenum a) { (void)a; return (const GLubyte *)"stub"; }
STUBS
flags=(-std=c11 -O1 -g -Isrc -I"$dir/include" -DNV_SDLCOMPAT_H \
  -ffunction-sections -fdata-sections -D_GNU_SOURCE -Wall -Wextra -Wno-unused-parameter -Wno-unused-function -Wno-unused-variable -Wno-format-truncation)
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
if [ "$(uname -s)" = Darwin ]; then flags+=(-Wl,-dead_strip); else flags+=(-Wl,--gc-sections); fi
cc "${flags[@]}" tests/tex_ticks_wrap.c src/posterprov.c src/redeurl.c "$dir/stubs.c" -lm -lpthread -o "$dir/teste"
"$dir/teste"
