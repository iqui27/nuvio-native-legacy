// Regression for Samsung/Tizen Arabic ASS lines rendered as NO GLYPH boxes.
// A fansub font can expose only U+0627 and still pass the old Arabic-capability
// probe. libass then discovers the missing letters only while drawing; the
// repair path must notice that report, choose the Arabic lines again and stop
// the fallback boxes instead of keeping the first rendered frame forever.

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL2/SDL_ttf.h>
#include "../src/assrender.c"

#ifndef NV_ASS_LIBASS
#error This test requires the real libass backend
#endif

int perftv_enabled, perftv_uploads;
float gfx_tex_aspect_atual;
void gfx_tex_esquecer(GLuint t) { (void)t; abort(); }
int gfx_grupo_comecar(GfxGrupo *g, GfxRect caixa, float alpha) { (void)g; (void)caixa; (void)alpha; return 0; }
void gfx_grupo_terminar(GfxGrupo *g, float alpha) { (void)g; (void)alpha; }
void gfx_rect(GfxRect r, GLuint t, GfxModo m, float f, float px, float py,
              float radius, float cr, float cg, float cb, float ca) {
  (void)r; (void)t; (void)m; (void)f; (void)px; (void)py; (void)radius;
  (void)cr; (void)cg; (void)cb; (void)ca; abort();
}
int fonteurl_iniciar(const char *url, const char *pasta) { (void)url; (void)pasta; return 0; }
int fonteurl_resultado(char *evento, size_t n) { (void)evento; (void)n; return 0; }
void fonteurl_cancelar(void) {}

static unsigned char *ler_arquivo(const char *path, size_t *n) {
  FILE *f = fopen(path, "rb");
  unsigned char *b;
  long z;
  assert(f);
  assert(fseek(f, 0, SEEK_END) == 0);
  z = ftell(f);
  assert(z > 0);
  assert(fseek(f, 0, SEEK_SET) == 0);
  b = malloc((size_t)z);
  assert(b);
  assert(fread(b, 1, (size_t)z, f) == (size_t)z);
  fclose(f);
  *n = (size_t)z;
  return b;
}


static int trocar_nome_fonte(unsigned char *b, size_t n, const char *de, const char *para) {
  size_t z = strlen(de), i, j;
  int achou = 0;
  assert(strlen(para) == z);
  for (i = 0; i + z <= n; i++) {
    if (!memcmp(b + i, de, z)) { memcpy(b + i, para, z); achou++; }
    if (i + z * 2 <= n) {
      for (j = 0; j < z; j++)
        if (b[i + j * 2] != 0 || b[i + j * 2 + 1] != (unsigned char)de[j]) break;
      if (j == z) {
        for (j = 0; j < z; j++) b[i + j * 2 + 1] = (unsigned char)para[j];
        achou++;
      }
    }
  }
  return achou;
}

static int tinta_do_quadro(double pos) {
  ASS_Image *im;
  int mudou = 0, total = 0;
  pthread_mutex_lock(&assTrava);
  assert(assTrack && assRenderer);
  im = ass_render_frame(assRenderer, assTrack, (long long)llround(pos * 1000.0), &mudou);
  for (; im; im = im->next) {
    int x, y;
    for (y = 0; y < im->h; y++)
      for (x = 0; x < im->w; x++) total += im->bitmap[y * im->stride + x];
  }
  pthread_mutex_unlock(&assTrava);
  return total;
}

int main(int argc, char **argv) {
  const char *caminho;
  unsigned char *fonte, *fonte2;
  size_t fonteN;
  char doc[2048];
  int n, reparou, tinta;

  assert(argc == 2);
  caminho = argv[1];
  fonte = ler_arquivo(caminho, &fonteN);
  fonte2 = malloc(fonteN);
  assert(fonte2);
  memcpy(fonte2, fonte, fonteN);
  assert(trocar_nome_fonte(fonte2, fonteN, "Nuvio Arabic Partial Test", "Nuvio Arabic Partia2 Test") > 0);

  assert(ass_glifo_faltando_cp("Glyph 0x644 not found, selecting one more font") == 0x644u);
  assert(assrender_eh_arabe(ass_glifo_faltando_cp("Glyph 0xFE94 not found, selecting one more font")));
  assert(ass_glifo_faltando_cp("Glyph 0x69 not found, selecting one more font") == 0x69u);
  assert(!assrender_eh_arabe(ass_glifo_faltando_cp("Glyph 0x69 not found, selecting one more font")));
  assert(ass_glifo_faltando_cp("fontselect: Using default font") == 0);
  ass_glifo_faltando_fonte("Glyph 0x644 not found, selecting one more font for (Família Árabe Quebrada, 400, 0)");
  assert(ass_fonte_ruim_arabe("Família Árabe Quebrada"));

  assrender_geracao(1);
  assrender_limpar_fontes();
  assrender_adicionar_fonte("NuvioArabicPartialTest-Regular.ttf", fonte, fonteN);
  assrender_adicionar_fonte("NuvioArabicPartia2Test-Regular.ttf", fonte2, fonteN);
  assert(fontefam_tem(&assFamAnexadas, "Nuvio Arabic Partial Test"));
  assert(fontefam_tem(&assFamAnexadas, "Nuvio Arabic Partia2 Test"));
  assert(assVistoNaskh);

  snprintf(doc, sizeof doc,
           "[Script Info]\nScriptType: v4.00+\nPlayResX: 640\nPlayResY: 360\n\n"
           "[V4+ Styles]\n"
           "Format: Name,Fontname,Fontsize,PrimaryColour,SecondaryColour,OutlineColour,BackColour,"
           "Bold,Italic,Underline,StrikeOut,ScaleX,ScaleY,Spacing,Angle,BorderStyle,Outline,Shadow,"
           "Alignment,MarginL,MarginR,MarginV,Encoding\n"
           "Style: Default,Nuvio Arabic Partial Test,28,&H00FFFFFF,&H000000FF,&H00000000,&H80000000,"
           "0,0,0,0,100,100,0,0,1,1,0,2,10,10,10,1\n"
           "Style: Second,Nuvio Arabic Partia2 Test,28,&H00FFFFFF,&H000000FF,&H00000000,&H80000000,"
           "0,0,0,0,100,100,0,0,1,1,0,2,10,10,10,1\n\n"
           "[Events]\nFormat: Layer,Start,End,Style,Name,MarginL,MarginR,MarginV,Effect,Text\n"
           "Dialogue: 0,0:00:00.00,0:00:02.00,Default,,0,0,0,,"
           "\xD8\xA7\xD8\xA8\xD8\xAA\xD8\xAB\xD8\xAC\xD8\xAD\xD8\xAE\xD8\xAF\xD8\xB0\xD8\xB1\xD8\xB2\xD8\xB3\xD8\xB4\xD8\xB5\xD8\xB6\n"
           "Dialogue: 0,0:00:02.00,0:00:05.00,Second,,0,0,0,,"
           "\xD8\xA7\xD8\xA8\xD8\xAA\xD8\xAB\xD8\xAC\xD8\xAD\xD8\xAE\xD8\xAF\xD8\xB0\xD8\xB1\xD8\xB2\xD8\xB3\xD8\xB4\xD8\xB5\xD8\xB6\n");
  assert(assrender_carregar(doc, strlen(doc), 1));

  pthread_mutex_lock(&assTrava);
  assert(assTrack && assTrack->n_events == 2);
  assert(!strstr(assTrack->events[0].Text, ASS_ARABE_INI));
  assert(!strstr(assTrack->events[1].Text, ASS_ARABE_INI));
  pthread_mutex_unlock(&assTrava);

  tinta = tinta_do_quadro(1.0);
  assert(tinta > 0);
  assert(__atomic_load_n(&assGlifoArabeFaltou, __ATOMIC_RELAXED));
  assert(ass_fonte_ruim_arabe("Nuvio Arabic Partial Test"));

  pthread_mutex_lock(&assTrava);
  reparou = ass_glifo_arabe_reparar_locked();
  assert(reparou);
  assert(strstr(assTrack->events[0].Text, ASS_ARABE_INI));
  assert(!strstr(assTrack->events[1].Text, ASS_ARABE_INI));
  assert(!__atomic_load_n(&assGlifoArabeFaltou, __ATOMIC_RELAXED));
  pthread_mutex_unlock(&assTrava);

  tinta = tinta_do_quadro(1.0);
  assert(tinta > 0);
  assert(!__atomic_load_n(&assGlifoArabeFaltou, __ATOMIC_RELAXED));

  tinta = tinta_do_quadro(3.0);
  assert(tinta > 0);
  assert(__atomic_load_n(&assGlifoArabeFaltou, __ATOMIC_RELAXED));
  assert(ass_fonte_ruim_arabe("Nuvio Arabic Partia2 Test"));
  pthread_mutex_lock(&assTrava);
  assert(ass_glifo_arabe_reparar_locked());
  assert(strstr(assTrack->events[1].Text, ASS_ARABE_INI));
  pthread_mutex_unlock(&assTrava);

  tinta = tinta_do_quadro(3.0);
  assert(tinta > 0);
  assert(!__atomic_load_n(&assGlifoArabeFaltou, __ATOMIC_RELAXED));
  pthread_mutex_lock(&assTrava);
  assert(!ass_glifo_arabe_reparar_locked());
  pthread_mutex_unlock(&assTrava);

  ass_fam_juntar(&assFamAnexadas, fonte, fonteN);
  assert(!ass_fonte_ruim_arabe("Nuvio Arabic Partial Test"));
  assert(ass_fonte_ruim_arabe("Nuvio Arabic Partia2 Test"));

  assrender_geracao(2);
  free(fonte2);
  free(fonte);
  n = 0;
  printf("ass_arabe_sem_glifo: ok\n");
  return n;
}
