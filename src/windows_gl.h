/* OpenGL 2 entry points on Windows are resolved through SDL. */
#ifndef NV_WINDOWS_GL_H
#define NV_WINDOWS_GL_H
#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>
#include <SDL2/SDL_opengl_glext.h>
static inline PFNGLACTIVETEXTUREPROC nv_glActiveTexture(void) { static PFNGLACTIVETEXTUREPROC p; if (!p) p = (PFNGLACTIVETEXTUREPROC)SDL_GL_GetProcAddress("glActiveTexture"); return p; }
#define glActiveTexture (nv_glActiveTexture())
static inline PFNGLATTACHSHADERPROC nv_glAttachShader(void) { static PFNGLATTACHSHADERPROC p; if (!p) p = (PFNGLATTACHSHADERPROC)SDL_GL_GetProcAddress("glAttachShader"); return p; }
#define glAttachShader (nv_glAttachShader())
static inline PFNGLBINDATTRIBLOCATIONPROC nv_glBindAttribLocation(void) { static PFNGLBINDATTRIBLOCATIONPROC p; if (!p) p = (PFNGLBINDATTRIBLOCATIONPROC)SDL_GL_GetProcAddress("glBindAttribLocation"); return p; }
#define glBindAttribLocation (nv_glBindAttribLocation())
static inline PFNGLBINDBUFFERPROC nv_glBindBuffer(void) { static PFNGLBINDBUFFERPROC p; if (!p) p = (PFNGLBINDBUFFERPROC)SDL_GL_GetProcAddress("glBindBuffer"); return p; }
#define glBindBuffer (nv_glBindBuffer())
static inline PFNGLBINDFRAMEBUFFERPROC nv_glBindFramebuffer(void) { static PFNGLBINDFRAMEBUFFERPROC p; if (!p) p = (PFNGLBINDFRAMEBUFFERPROC)SDL_GL_GetProcAddress("glBindFramebuffer"); return p; }
#define glBindFramebuffer (nv_glBindFramebuffer())
static inline PFNGLBLENDFUNCSEPARATEPROC nv_glBlendFuncSeparate(void) { static PFNGLBLENDFUNCSEPARATEPROC p; if (!p) p = (PFNGLBLENDFUNCSEPARATEPROC)SDL_GL_GetProcAddress("glBlendFuncSeparate"); return p; }
#define glBlendFuncSeparate (nv_glBlendFuncSeparate())
static inline PFNGLBUFFERDATAPROC nv_glBufferData(void) { static PFNGLBUFFERDATAPROC p; if (!p) p = (PFNGLBUFFERDATAPROC)SDL_GL_GetProcAddress("glBufferData"); return p; }
#define glBufferData (nv_glBufferData())
static inline PFNGLCHECKFRAMEBUFFERSTATUSPROC nv_glCheckFramebufferStatus(void) { static PFNGLCHECKFRAMEBUFFERSTATUSPROC p; if (!p) p = (PFNGLCHECKFRAMEBUFFERSTATUSPROC)SDL_GL_GetProcAddress("glCheckFramebufferStatus"); return p; }
#define glCheckFramebufferStatus (nv_glCheckFramebufferStatus())
static inline PFNGLCOMPILESHADERPROC nv_glCompileShader(void) { static PFNGLCOMPILESHADERPROC p; if (!p) p = (PFNGLCOMPILESHADERPROC)SDL_GL_GetProcAddress("glCompileShader"); return p; }
#define glCompileShader (nv_glCompileShader())
static inline PFNGLCREATEPROGRAMPROC nv_glCreateProgram(void) { static PFNGLCREATEPROGRAMPROC p; if (!p) p = (PFNGLCREATEPROGRAMPROC)SDL_GL_GetProcAddress("glCreateProgram"); return p; }
#define glCreateProgram (nv_glCreateProgram())
static inline PFNGLCREATESHADERPROC nv_glCreateShader(void) { static PFNGLCREATESHADERPROC p; if (!p) p = (PFNGLCREATESHADERPROC)SDL_GL_GetProcAddress("glCreateShader"); return p; }
#define glCreateShader (nv_glCreateShader())
static inline PFNGLDELETEFRAMEBUFFERSPROC nv_glDeleteFramebuffers(void) { static PFNGLDELETEFRAMEBUFFERSPROC p; if (!p) p = (PFNGLDELETEFRAMEBUFFERSPROC)SDL_GL_GetProcAddress("glDeleteFramebuffers"); return p; }
#define glDeleteFramebuffers (nv_glDeleteFramebuffers())
static inline PFNGLDELETEPROGRAMPROC nv_glDeleteProgram(void) { static PFNGLDELETEPROGRAMPROC p; if (!p) p = (PFNGLDELETEPROGRAMPROC)SDL_GL_GetProcAddress("glDeleteProgram"); return p; }
#define glDeleteProgram (nv_glDeleteProgram())
static inline PFNGLDELETESHADERPROC nv_glDeleteShader(void) { static PFNGLDELETESHADERPROC p; if (!p) p = (PFNGLDELETESHADERPROC)SDL_GL_GetProcAddress("glDeleteShader"); return p; }
#define glDeleteShader (nv_glDeleteShader())
static inline PFNGLENABLEVERTEXATTRIBARRAYPROC nv_glEnableVertexAttribArray(void) { static PFNGLENABLEVERTEXATTRIBARRAYPROC p; if (!p) p = (PFNGLENABLEVERTEXATTRIBARRAYPROC)SDL_GL_GetProcAddress("glEnableVertexAttribArray"); return p; }
#define glEnableVertexAttribArray (nv_glEnableVertexAttribArray())
static inline PFNGLFRAMEBUFFERTEXTURE2DPROC nv_glFramebufferTexture2D(void) { static PFNGLFRAMEBUFFERTEXTURE2DPROC p; if (!p) p = (PFNGLFRAMEBUFFERTEXTURE2DPROC)SDL_GL_GetProcAddress("glFramebufferTexture2D"); return p; }
#define glFramebufferTexture2D (nv_glFramebufferTexture2D())
static inline PFNGLGENBUFFERSPROC nv_glGenBuffers(void) { static PFNGLGENBUFFERSPROC p; if (!p) p = (PFNGLGENBUFFERSPROC)SDL_GL_GetProcAddress("glGenBuffers"); return p; }
#define glGenBuffers (nv_glGenBuffers())
static inline PFNGLGENFRAMEBUFFERSPROC nv_glGenFramebuffers(void) { static PFNGLGENFRAMEBUFFERSPROC p; if (!p) p = (PFNGLGENFRAMEBUFFERSPROC)SDL_GL_GetProcAddress("glGenFramebuffers"); return p; }
#define glGenFramebuffers (nv_glGenFramebuffers())
static inline PFNGLGENERATEMIPMAPPROC nv_glGenerateMipmap(void) { static PFNGLGENERATEMIPMAPPROC p; if (!p) p = (PFNGLGENERATEMIPMAPPROC)SDL_GL_GetProcAddress("glGenerateMipmap"); return p; }
#define glGenerateMipmap (nv_glGenerateMipmap())
static inline PFNGLGETPROGRAMINFOLOGPROC nv_glGetProgramInfoLog(void) { static PFNGLGETPROGRAMINFOLOGPROC p; if (!p) p = (PFNGLGETPROGRAMINFOLOGPROC)SDL_GL_GetProcAddress("glGetProgramInfoLog"); return p; }
#define glGetProgramInfoLog (nv_glGetProgramInfoLog())
static inline PFNGLGETPROGRAMIVPROC nv_glGetProgramiv(void) { static PFNGLGETPROGRAMIVPROC p; if (!p) p = (PFNGLGETPROGRAMIVPROC)SDL_GL_GetProcAddress("glGetProgramiv"); return p; }
#define glGetProgramiv (nv_glGetProgramiv())
static inline PFNGLGETSHADERINFOLOGPROC nv_glGetShaderInfoLog(void) { static PFNGLGETSHADERINFOLOGPROC p; if (!p) p = (PFNGLGETSHADERINFOLOGPROC)SDL_GL_GetProcAddress("glGetShaderInfoLog"); return p; }
#define glGetShaderInfoLog (nv_glGetShaderInfoLog())
static inline PFNGLGETSHADERIVPROC nv_glGetShaderiv(void) { static PFNGLGETSHADERIVPROC p; if (!p) p = (PFNGLGETSHADERIVPROC)SDL_GL_GetProcAddress("glGetShaderiv"); return p; }
#define glGetShaderiv (nv_glGetShaderiv())
static inline PFNGLGETUNIFORMLOCATIONPROC nv_glGetUniformLocation(void) { static PFNGLGETUNIFORMLOCATIONPROC p; if (!p) p = (PFNGLGETUNIFORMLOCATIONPROC)SDL_GL_GetProcAddress("glGetUniformLocation"); return p; }
#define glGetUniformLocation (nv_glGetUniformLocation())
static inline PFNGLLINKPROGRAMPROC nv_glLinkProgram(void) { static PFNGLLINKPROGRAMPROC p; if (!p) p = (PFNGLLINKPROGRAMPROC)SDL_GL_GetProcAddress("glLinkProgram"); return p; }
#define glLinkProgram (nv_glLinkProgram())
static inline PFNGLSHADERSOURCEPROC nv_glShaderSource(void) { static PFNGLSHADERSOURCEPROC p; if (!p) p = (PFNGLSHADERSOURCEPROC)SDL_GL_GetProcAddress("glShaderSource"); return p; }
#define glShaderSource (nv_glShaderSource())
static inline PFNGLUNIFORM1FPROC nv_glUniform1f(void) { static PFNGLUNIFORM1FPROC p; if (!p) p = (PFNGLUNIFORM1FPROC)SDL_GL_GetProcAddress("glUniform1f"); return p; }
#define glUniform1f (nv_glUniform1f())
static inline PFNGLUNIFORM1IPROC nv_glUniform1i(void) { static PFNGLUNIFORM1IPROC p; if (!p) p = (PFNGLUNIFORM1IPROC)SDL_GL_GetProcAddress("glUniform1i"); return p; }
#define glUniform1i (nv_glUniform1i())
static inline PFNGLUNIFORM2FPROC nv_glUniform2f(void) { static PFNGLUNIFORM2FPROC p; if (!p) p = (PFNGLUNIFORM2FPROC)SDL_GL_GetProcAddress("glUniform2f"); return p; }
#define glUniform2f (nv_glUniform2f())
static inline PFNGLUNIFORM3FPROC nv_glUniform3f(void) { static PFNGLUNIFORM3FPROC p; if (!p) p = (PFNGLUNIFORM3FPROC)SDL_GL_GetProcAddress("glUniform3f"); return p; }
#define glUniform3f (nv_glUniform3f())
static inline PFNGLUNIFORM3FVPROC nv_glUniform3fv(void) { static PFNGLUNIFORM3FVPROC p; if (!p) p = (PFNGLUNIFORM3FVPROC)SDL_GL_GetProcAddress("glUniform3fv"); return p; }
#define glUniform3fv (nv_glUniform3fv())
static inline PFNGLUNIFORM4FPROC nv_glUniform4f(void) { static PFNGLUNIFORM4FPROC p; if (!p) p = (PFNGLUNIFORM4FPROC)SDL_GL_GetProcAddress("glUniform4f"); return p; }
#define glUniform4f (nv_glUniform4f())
static inline PFNGLUNIFORM4FVPROC nv_glUniform4fv(void) { static PFNGLUNIFORM4FVPROC p; if (!p) p = (PFNGLUNIFORM4FVPROC)SDL_GL_GetProcAddress("glUniform4fv"); return p; }
#define glUniform4fv (nv_glUniform4fv())
static inline PFNGLUSEPROGRAMPROC nv_glUseProgram(void) { static PFNGLUSEPROGRAMPROC p; if (!p) p = (PFNGLUSEPROGRAMPROC)SDL_GL_GetProcAddress("glUseProgram"); return p; }
#define glUseProgram (nv_glUseProgram())
static inline PFNGLVERTEXATTRIBPOINTERPROC nv_glVertexAttribPointer(void) { static PFNGLVERTEXATTRIBPOINTERPROC p; if (!p) p = (PFNGLVERTEXATTRIBPOINTERPROC)SDL_GL_GetProcAddress("glVertexAttribPointer"); return p; }
#define glVertexAttribPointer (nv_glVertexAttribPointer())
static inline PFNGLDELETEBUFFERSPROC nv_glDeleteBuffers(void) { static PFNGLDELETEBUFFERSPROC p; if (!p) p = (PFNGLDELETEBUFFERSPROC)SDL_GL_GetProcAddress("glDeleteBuffers"); return p; }
#define glDeleteBuffers (nv_glDeleteBuffers())
static inline PFNGLDISABLEVERTEXATTRIBARRAYPROC nv_glDisableVertexAttribArray(void) { static PFNGLDISABLEVERTEXATTRIBARRAYPROC p; if (!p) p = (PFNGLDISABLEVERTEXATTRIBARRAYPROC)SDL_GL_GetProcAddress("glDisableVertexAttribArray"); return p; }
#define glDisableVertexAttribArray (nv_glDisableVertexAttribArray())
#endif
