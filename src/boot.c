#include "boot.h"
#include "ajustes.h"
#include "anim.h"
#include "layout.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BOOT_LOGO_MS = 350, BOOT_REPOUSO_MS = 950, BOOT_PAINEL_ASSENTAR_MS = 517 };
// Sob pressao o veu nao para: a imagem so muda 10 vezes por segundo.
enum { BOOT_VEU_PASSO_MS = 100 };
enum { VEU_CHEIO, VEU_COMPACTO, VEU_ESPACADO };

static struct {
  int habilitado, reduzido, qualidade, tentou;
  float tempo, painelDesde, repousoDesde, fase, velocidade, pressao, espera;
  float frente, frenteV, alfa, alfaV, logo, logoV, canto, cantoV;
  float fasePintada, frentePintada, rgbPintada[3];
  int imagem;
  GfxMini mini;
} cena;

static struct {
  GLuint programa;
  GLint fase, frente, alfa, acento, base, tinta, centro;
} shader[2];

/* O quad usa o atributo 0 de gfx. Os dois programas têm custos distintos
 * mesmo em drivers GLES que não eliminam ramos de uniforms. */
static const char vertice[] = NV_GLSL_PREFIXO
  "attribute vec2 aPos; varying vec2 v;\n"
  "void main(){ v=vec2(aPos.x,1.0-aPos.y); gl_Position=vec4(2.0*aPos-1.0,0.0,1.0); }\n";
static const char fragmento[] =
  "varying vec2 v; uniform float fase, frente, alfa, centro; uniform vec3 acento, base, tinta;\n"
  "float luz(vec2 d){ float r=length(d); return max(0.0,1.0-r)*mix(0.90,1.0,max(0.0,1.0-2.0*r)); }\n"
  // Mesmas curvas do véu do seletor. A largura muda de sinal nas dobras.
  "float veu(float x,float y,float k){\n"
  " float eixo=0.435+0.105*sin(5.4*x+0.64*fase+0.6*k)+0.041*sin(8.0*x-0.57*fase+k)+0.058*k;\n"
  " float w=0.036+0.12*sin(4.8*x+0.78*fase+1.4*k)+0.032*cos(7.0*x-fase+0.55);\n"
  " float d=y-eixo, q=d*sign(w)/max(abs(w),0.001);\n"
  " float borda=1.0-smoothstep(0.0,0.0025,abs(d));\n"
  " float faixa=(1.0-clamp(q,0.0,1.0))*smoothstep(0.0,0.006,abs(w));\n"
  " float brilho=0.682+0.288*cos(8.0*x-1.2*fase+k);\n"
  " return brilho*(faixa*faixa*smoothstep(-0.001,0.001,d*sign(w)) + 0.50*borda); }\n"
  "void main(){\n"
  " float x=v.x,y=v.y;\n"
  " vec3 rgb=base+0.28*acento*luz((v-vec2(centro,0.47))/vec2(0.76,0.71))\n"
  "              +0.12*tinta*luz((v-vec2(0.85,0.32))/vec2(0.48,0.44));\n"
  " float contraste=1.0-0.68*exp(-16.39*(x-0.5)*(x-0.5));\n"
  " vec3 perola=vec3(0.612)+0.38*acento;\n"
  " rgb+=contraste*(0.33*perola*veu(x,y,0.0)+0.42*acento*veu(x,y,-1.0));\n"
  "#ifndef COMPACTO\n"
  " rgb+=contraste*0.42*acento*veu(x,y,1.0);\n"
  "#endif\n"
  // Mascara #veil da prancha, a mesma do seletor (p8_veu.c): 60% no centro,
  // 100% no anel de 49% e 40% nas bordas.
  " float raio=sqrt(2.0*(x-0.5)*(x-0.5)+1.486*(y-0.42)*(y-0.42));\n"
  " float m=raio<0.49 ? 0.60+0.40*clamp((raio-0.05)/0.44,0.0,1.0)\n"
  "                   : 1.00-0.60*clamp((raio-0.49)/0.38,0.0,1.0);\n"
  " rgb=mix(base,rgb,m);\n"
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
  shader[compacto].centro = glGetUniformLocation(p, "centro");
  return 1;
}

void boot_iniciar(int reduzido) {
  cena.habilitado = 1;
  cena.reduzido = reduzido;
  const char *cheio = getenv("NUVIO_BOOT_CHEIO");
  cena.qualidade = cheio && !strcmp(cheio, "1") ? VEU_CHEIO : VEU_COMPACTO;
  cena.tempo = cena.fase = cena.pressao = cena.espera = 0;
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
  // Os quadros do arranque sobem texturas e compilam shaders: nao contam.
  if (!reduzido && !boot_ativo() && dt > 1.0f / 30 && dt < 0.25f) {
    cena.pressao += dt;
    if (cena.pressao >= 1 && cena.qualidade != VEU_ESPACADO) {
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
  cena.espera += dt;
  if (cena.qualidade != VEU_ESPACADO || cena.espera >= BOOT_VEU_PASSO_MS / 1000.0f) {
    cena.fase = fmodf(cena.fase + cena.velocidade * cena.espera, 6.2831853f);
    cena.espera = 0;
  }
}

GfxRect boot_logo(GfxRect canto, float *alfa) {
  if (!cena.habilitado) return canto;
  *alfa *= cena.logo;
  float lado = canto.w * (2 - cena.canto);
  return (GfxRect){anim_mistura((NV_TELA_W - lado) * 0.5f, canto.x, cena.canto),
                   anim_mistura((NV_TELA_H - lado) * 0.5f, canto.y, cena.canto), lado, lado};
}

int boot_desenhar(float alfa, float tom) {
  if (!layout_tv_ativo()) return 0;
  int compacto = !cena.habilitado || cena.qualidade != VEU_CHEIO;
  if (!shader[compacto].programa) {
    if (cena.tentou & (1 << compacto)) return 0;
    cena.tentou |= 1 << compacto;
    if (!preparar(compacto)) return 0;
  }
  float front = boot_ativo() ? cena.frente : 1.16f;
  // Abrir o login pelos Ajustes não reinicia a animação de arranque.
  float op = cena.habilitado ? cena.alfa : 1.0f;
  static const float paleta[3][3] = {
    {GFX_TOK_RGB(NV_C_P8_VEIL_PAL_1)}, {GFX_TOK_RGB(NV_C_P8_VEIL_PAL_2)}, {GFX_TOK_RGB(NV_C_P8_VEIL_PAL_3)}
  };
  tom = anim_clamp(tom, BOOT_VEU_TURQUESA, BOOT_VEU_AZUL);
  int i = tom < BOOT_VEU_VIOLETA ? 0 : 1;
  float rgb[3], fase = 2.31f + 0.47f * tom;
  if (cena.habilitado && !cena.reduzido) fase += 1.15f * sinf(cena.fase - 1.6f);
  for (int c = 0; c < 3; c++)
    rgb[c] = anim_mistura(paleta[i][c], paleta[i + 1][c], tom - 1 - i);
  if (compacto && !gfx_mini_alvo(&cena.mini, 960, 540)) return 0;
  if (!compacto || !cena.imagem || fase != cena.fasePintada || front != cena.frentePintada ||
      memcmp(rgb, cena.rgbPintada, sizeof rgb)) {
    GLint anterior;
    glGetIntegerv(GL_CURRENT_PROGRAM, &anterior);
    if (compacto) gfx_mini_comecar(&cena.mini, 0, 0, 0.5f);
    glUseProgram(shader[compacto].programa);
    glUniform1f(shader[compacto].fase, fase);
    glUniform1f(shader[compacto].centro, 0.32f + 0.18f * tom);
    glUniform1f(shader[compacto].frente, front);
    glUniform1f(shader[compacto].alfa, compacto ? 1 : alfa * op);
    glUniform3fv(shader[compacto].acento, 1, rgb);
    glUniform3f(shader[compacto].base, GFX_TOK_RGB(NV_C_P8_VEIL_BASE));
    glUniform3f(shader[compacto].tinta, GFX_TOK_RGB(NV_C_P8_VEIL_SKY));
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    glUseProgram((GLuint)anterior);
    if (compacto) gfx_mini_terminar();
    cena.imagem = compacto;
    cena.fasePintada = fase;
    cena.frentePintada = front;
    memcpy(cena.rgbPintada, rgb, sizeof rgb);
  }
  if (compacto)
    gfx_mini_desenhar(&cena.mini, (GfxRect){0, 0, NV_TELA_W, NV_TELA_H}, 0, alfa * op);
  return 1;
}

void boot_soltar(void) {
  if (cena.mini.tex) gfx_mini_liberar(&cena.mini);
  cena.imagem = 0;
}

void boot_fundo_info(BootFundoInfo *out) {
  if (!out) return;
  out->ativo = layout_tv_ativo();
  out->opaco = out->ativo && (!cena.habilitado || cena.alfa >= 0.999f);
  out->estatico = out->opaco && !boot_ativo() &&
                  (!cena.habilitado || cena.reduzido || cena.qualidade == VEU_ESPACADO);
  out->compacto = !cena.habilitado || cena.qualidade != VEU_CHEIO;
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
