#include "boot.h"
#include "ajustes.h"
#include "anim.h"
#include "layout.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BOOT_LOGO_MS = 350, BOOT_REPOUSO_MS = 950, BOOT_PAINEL_ASSENTAR_MS = 517 };
enum { VEU_CHEIO, VEU_COMPACTO, VEU_PARADO };

static struct {
  int habilitado, reduzido, qualidade, tentou;
  float tempo, painelDesde, repousoDesde, fase, velocidade, pressao;
  float frente, frenteV, alfa, alfaV, logo, logoV, canto, cantoV;
  float fasePintada, frentePintada, rgbPintada[3];
  int imagem;
  GfxMini mini;
} cena;

static struct {
  GLuint programa;
  GLint fase, frente, alfa, acento, base, tinta;
} shader[2];

/* O quad usa o atributo 0 de gfx. Os dois programas têm custos distintos
 * mesmo em drivers GLES que não eliminam ramos de uniforms. */
static const char vertice[] = NV_GLSL_PREFIXO
  "attribute vec2 aPos; varying vec2 v;\n"
  "void main(){ v=vec2(aPos.x,1.0-aPos.y); gl_Position=vec4(2.0*aPos-1.0,0.0,1.0); }\n";
static const char fragmento[] =
  "varying vec2 v; uniform float fase, frente, alfa; uniform vec3 acento, base, tinta;\n"
  "float veu(float x,float y,float c,float p,float w){\n"
  " float d=(y-c-0.16*sin(5.2*x+p)-0.07*sin(9.1*x-0.8*p))/w; return exp(-d*d); }\n"
  "void main(){\n"
  " float x=v.x, y=v.y-0.43*x;\n"
  " float a=veu(x,y,0.22,fase+0.8,0.045);\n"
  " float b=veu(x,y,0.31,-0.71*fase+2.8,0.076);\n"
  " vec3 quente=mix(acento,tinta,0.25);\n"
  " vec3 rgb=base+0.16*a*quente+0.14*b*acento;\n"
  "#ifndef COMPACTO\n"
  " float c=veu(x,y,0.12,0.54*fase+4.3,0.087);\n"
  " rgb+=0.095*c*acento+0.09*pow(a,5.0)*tinta;\n"
  "#endif\n"
  " float vis=smoothstep(x-0.16,x+0.12,frente);\n"
  " gl_FragColor=vec4(mix(base,rgb,vis),alfa); }\n";

static GLuint compilar(GLenum tipo, const char **fontes, int n) {
  GLuint s = glCreateShader(tipo);
  GLint ok;
  glShaderSource(s, n, fontes, NULL);
  glCompileShader(s);
  glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
  if (ok) return s;
  char erro[256];
  glGetShaderInfoLog(s, sizeof erro, NULL, erro);
  printf("[boot] shader: %s\n", erro);
  glDeleteShader(s);
  return 0;
}

static int preparar(int compacto) {
  const char *vs[] = { vertice };
  const char *fs[] = { NV_GLSL_PREFIXO, compacto ? "#define COMPACTO\n" : "", fragmento };
  GLuint v = compilar(GL_VERTEX_SHADER, vs, 1), f = compilar(GL_FRAGMENT_SHADER, fs, 3);
  GLuint p = 0;
  GLint ok = 0;
  if (v && f) {
    p = glCreateProgram();
    glAttachShader(p, v);
    glAttachShader(p, f);
    glBindAttribLocation(p, 0, "aPos");
    glLinkProgram(p);
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
  }
  if (v) glDeleteShader(v);
  if (f) glDeleteShader(f);
  if (!ok) { if (p) glDeleteProgram(p); return 0; }
  shader[compacto].programa = p;
  shader[compacto].fase = glGetUniformLocation(p, "fase");
  shader[compacto].frente = glGetUniformLocation(p, "frente");
  shader[compacto].alfa = glGetUniformLocation(p, "alfa");
  shader[compacto].acento = glGetUniformLocation(p, "acento");
  shader[compacto].base = glGetUniformLocation(p, "base");
  shader[compacto].tinta = glGetUniformLocation(p, "tinta");
  return 1;
}

void boot_iniciar(int reduzido) {
  cena.habilitado = 1;
  cena.reduzido = reduzido;
  const char *cheio = getenv("NUVIO_BOOT_CHEIO");
  cena.qualidade = cheio && !strcmp(cheio, "1") ? VEU_CHEIO : VEU_COMPACTO;
  cena.tempo = cena.fase = cena.pressao = 0;
  cena.painelDesde = reduzido ? 0 : NV_MOTION_BOOT_PANEL_MS / 1000.0f;
  cena.repousoDesde = reduzido ? 0 : BOOT_REPOUSO_MS / 1000.0f;
  cena.velocidade = reduzido ? NV_MOTION_VEIL_SPEED_REST : NV_MOTION_VEIL_SPEED_BOOT;
  cena.alfa = cena.alfaV = cena.frenteV = cena.logoV = cena.cantoV = 0;
  cena.frente = reduzido ? 1.16f : -0.16f;
  cena.logo = cena.canto = reduzido ? 1 : 0;
  cena.imagem = 0;
}

int boot_ativo(void) {
  return cena.habilitado && !cena.reduzido &&
         cena.tempo < cena.painelDesde + BOOT_PAINEL_ASSENTAR_MS / 1000.0f;
}
int boot_painel_liberado(void) { return !cena.habilitado || cena.tempo >= cena.painelDesde; }

void boot_pular(void) {
  if (!boot_ativo()) return;
  cena.painelDesde = fminf(cena.painelDesde, cena.tempo);
  cena.repousoDesde = fminf(cena.repousoDesde, cena.tempo);
}

void boot_atualizar(float dt, int reduzido) {
  if (!cena.habilitado) return;
  if (!reduzido && dt > 1.0f / 30 && dt < 0.25f) {
    cena.pressao += dt;
    if (cena.pressao >= 1 && cena.qualidade != VEU_PARADO) {
      cena.qualidade++;
      cena.pressao = 0;
      printf("[boot] veus qualidade=%d\n", cena.qualidade);
    }
  } else cena.pressao = fmaxf(0, cena.pressao - 2 * dt);
  dt = anim_clamp(dt, 0, 0.05f);
  cena.tempo += dt;
  cena.reduzido = reduzido;
  if (reduzido) {
    cena.painelDesde = cena.repousoDesde = 0;
    cena.frente = 1.16f;
    cena.logo = cena.canto = 1;
    cena.alfa = fminf(1, cena.alfa + dt * 1000 / NV_MOTION_FADE_REDUCED_MS);
    return;
  }
  cena.alfa = anim_mola2(&cena.alfaV, cena.alfa, 1, dt, NV_MOTION_GLIDE_W);
  cena.frente = anim_mola2(&cena.frenteV, cena.frente, 1.16f, dt, NV_MOTION_VEIL_SWEEP_W);
  if (cena.tempo >= BOOT_LOGO_MS / 1000.0f || cena.tempo >= cena.repousoDesde)
    cena.logo = anim_mola2(&cena.logoV, cena.logo, 1, dt, NV_MOTION_GLIDE_W);
  if (cena.tempo >= cena.repousoDesde) {
    cena.canto = anim_mola2(&cena.cantoV, cena.canto, 1, dt, NV_MOTION_GLIDE_W);
    cena.velocidade = anim_mola(cena.velocidade, NV_MOTION_VEIL_SPEED_REST, dt, NV_MOLA_PAGINA);
  }
  if (cena.qualidade != VEU_PARADO)
    cena.fase = fmodf(cena.fase + cena.velocidade * dt, 88.49557f);
}

GfxRect boot_logo(GfxRect canto, float *alfa) {
  if (!cena.habilitado) return canto;
  *alfa *= cena.logo;
  float lado = canto.w * (2 - cena.canto);
  return (GfxRect){anim_mistura((NV_TELA_W - lado) * 0.5f, canto.x, cena.canto),
                   anim_mistura((NV_TELA_H - lado) * 0.5f, canto.y, cena.canto), lado, lado};
}

int boot_desenhar(float alfa) {
  if (!cena.habilitado || !layout_tv_ativo()) return 0;
  int compacto = cena.qualidade != VEU_CHEIO;
  if (!shader[compacto].programa) {
    if (cena.tentou & (1 << compacto)) return 0;
    cena.tentou |= 1 << compacto;
    if (!preparar(compacto)) return 0;
  }
  float front = boot_ativo() ? cena.frente : 1.16f;
  float rgb[3];
  ajustes_acento(rgb, rgb + 1, rgb + 2);
  if (compacto && !gfx_mini_alvo(&cena.mini, 960, 540)) return 0;
  if (!compacto || !cena.imagem || cena.fase != cena.fasePintada || front != cena.frentePintada ||
      memcmp(rgb, cena.rgbPintada, sizeof rgb)) {
    GLint anterior;
    glGetIntegerv(GL_CURRENT_PROGRAM, &anterior);
    if (compacto) gfx_mini_comecar(&cena.mini, 0, 0, 0.5f);
    glUseProgram(shader[compacto].programa);
    glUniform1f(shader[compacto].fase, cena.fase);
    glUniform1f(shader[compacto].frente, front);
    glUniform1f(shader[compacto].alfa, compacto ? 1 : alfa * cena.alfa);
    glUniform3fv(shader[compacto].acento, 1, rgb);
    glUniform3f(shader[compacto].base, GFX_TOK_RGB(NV_C_BG_NEUTRAL));
    glUniform3f(shader[compacto].tinta, GFX_TOK_RGB(NV_C_GLASS_FG));
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    glUseProgram((GLuint)anterior);
    if (compacto) gfx_mini_terminar();
    cena.imagem = compacto;
    cena.fasePintada = cena.fase;
    cena.frentePintada = front;
    memcpy(cena.rgbPintada, rgb, sizeof rgb);
  }
  if (compacto)
    gfx_mini_desenhar(&cena.mini, (GfxRect){0, 0, NV_TELA_W, NV_TELA_H}, 0, alfa * cena.alfa);
  return 1;
}

GLuint boot_mini_estatica(void) {
  BootFundoInfo info;
  boot_fundo_info(&info);
  if (!info.estatico || !info.compacto || !cena.imagem || cena.alfa < 0.99999f ||
      info.fase != cena.fasePintada || info.frente != cena.frentePintada) return 0;
  float rgb[3];
  ajustes_acento(rgb, rgb + 1, rgb + 2);
  return memcmp(rgb, cena.rgbPintada, sizeof rgb) ? 0 : cena.mini.tex;
}

void boot_soltar(void) {
  if (cena.mini.tex) gfx_mini_liberar(&cena.mini);
  cena.imagem = 0;
}

void boot_fundo_info(BootFundoInfo *out) {
  if (!out) return;
  out->ativo = cena.habilitado && layout_tv_ativo();
  out->opaco = out->ativo && cena.alfa >= 0.999f;
  out->estatico = out->opaco && !boot_ativo() &&
                  (cena.reduzido || cena.qualidade == VEU_PARADO);
  out->compacto = cena.qualidade != VEU_CHEIO;
  out->qualidade = cena.qualidade;
  out->fase = cena.fase;
  out->frente = boot_ativo() ? cena.frente : 1.16f;
}

#ifdef AJUSTES_TESTE
void boot_teste_modo(int cheio) { cena.qualidade = cheio ? VEU_CHEIO : VEU_COMPACTO; }
void boot_teste_estado(float *tempo, float *frente, float *fase, int *qualidade) {
  *tempo = cena.tempo; *frente = cena.frente; *fase = cena.fase; *qualidade = cena.qualidade;
}
#endif
