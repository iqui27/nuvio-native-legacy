// O atlas de texto depois do envio junto (atlasEnviar) e da medida numa passada
// (atlasPrefixos): a textura final e byte a byte a de um envio por glifo, nada sobe sem
// que um desenho precise, e cada prefixo mede o que TTF_SizeUTF8 mede.
#include "gfx.h"
#include <SDL2/SDL_ttf.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>

#define PG 1024
static unsigned char espelho[8][PG * PG * 2];
static GLuint espelhoTex[8];
static int nEspelho, envios;

static int paginaLigada(void) {
  GLint t = 0;
  glGetIntegerv(GL_TEXTURE_BINDING_2D, &t);
  for (int i = 0; i < nEspelho; i++) if (espelhoTex[i] == (GLuint)t) return i;
  return -1;
}
static void espiaoImagem(GLenum a, GLint n, GLint fi, GLsizei w, GLsizei h, GLint b, GLenum f, GLenum t, const void *px) {
  glTexImage2D(a, n, fi, w, h, b, f, t, px);
  if (f != GL_LUMINANCE_ALPHA || w != PG || h != PG) return;
  GLint nome = 0;
  int i = 0;
  glGetIntegerv(GL_TEXTURE_BINDING_2D, &nome);
  while (i < nEspelho && espelhoTex[i] != (GLuint)nome) i++;
  if (i == nEspelho) nEspelho = i < 8 ? i + 1 : 1;
  if (i == 8) i = 0;
  espelhoTex[i] = (GLuint)nome;
  memcpy(espelho[i], px, sizeof espelho[i]);
}
static void espiaoSub(GLenum a, GLint n, GLint x, GLint y, GLsizei w, GLsizei h, GLenum f, GLenum t, const void *px) {
  glTexSubImage2D(a, n, x, y, w, h, f, t, px);
  int p = paginaLigada(), passo = (w * 2 + 3) & ~3;
  assert(p >= 0 && f == GL_LUMINANCE_ALPHA && x + w <= PG && y + h <= PG);
  for (int l = 0; l < h; l++)
    memcpy(espelho[p] + ((size_t)(y + l) * PG + (size_t)x) * 2, (const unsigned char *)px + (size_t)l * (size_t)passo, (size_t)w * 2);
  envios++;
}
#undef glTexImage2D
#undef glTexSubImage2D
#define glTexImage2D espiaoImagem
#define glTexSubImage2D espiaoSub
#include "../src/text.c"

static const char *const LINHAS[] = {
  "A Extraordinária Jornada da Estação Espacial Brasileira no Século XXI",
  "AVATAR To Yo Ta Te Wa We Av Ay LT LV f.f, r, r. 'j' \"T\" 1.1.7.4", "Continuar assistindo", "S1 E4 · 42 min restantes",
  "Ação, coração, pão, avó, você, à, É, Ú, ü, ñ, ß, œ, Æ, Ø, ł, ž, š", "j", "jj", " j ", "…", "100% — grátis?!",
  "Привет, мир! Ёлка, шрифт", "Καλημέρα κόσμε", "Zażółć gęślą jaźń", "x  y   z", "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW",
  "The quick brown fox jumps over the lazy dog, 0123456789, THE QUICK BROWN FOX JUMPS OVER THE LAZY DOG",
};

// O fundo da pagina e cada glifo, rasterizado de novo e sozinho.
static void conferirPaginas(void) {
  static unsigned char ref[ATLAS_MAX_PAGINAS][PG * PG * 2];
  int n = 0;
  for (int p = 0; p < ATLAS_MAX_PAGINAS; p++)
    for (size_t i = 0; i < PG * PG; i++) { ref[p][i * 2] = 255; ref[p][i * 2 + 1] = 0; }
  for (int i = 0; i < ATLAS_GLIFOS_MAX; i++) {
    const AtlasGlifo *g = &atlasGlifos[i];
    if (!g->ocupado || g->w <= 0) continue;
    SDL_Surface *sf = TTF_RenderGlyph_Blended(g->fonte, g->cp, (SDL_Color){255, 255, 255, 255});
    SDL_Surface *cv = SDL_ConvertSurfaceFormat(sf, SDL_PIXELFORMAT_ABGR8888, 0);
    int x0 = cv->w, y0 = cv->h, x1 = -1, y1 = -1;
    for (int y = 0; y < cv->h; y++)
      for (int x = 0; x < cv->w; x++)
        if (((const Uint8 *)cv->pixels)[y * cv->pitch + x * 4 + 3]) {
          x0 = SDL_min(x0, x); x1 = SDL_max(x1, x); y0 = SDL_min(y0, y); y1 = SDL_max(y1, y);
        }
    assert(x1 - x0 + 1 == g->w && y1 - y0 + 1 == g->h);
    for (int y = 0; y < g->h; y++)
      for (int x = 0; x < g->w; x++)
        ref[g->pagina][((size_t)(g->y + y) * PG + (size_t)(g->x + x)) * 2 + 1] =
            ((const Uint8 *)cv->pixels)[(y0 + y) * cv->pitch + (x0 + x) * 4 + 3];
    SDL_FreeSurface(cv); SDL_FreeSurface(sf);
    n++;
  }
  for (int p = 0; p < ATLAS_MAX_PAGINAS; p++) {
    if (!atlasPaginas[p].tex) continue;
    int e = 0;
    while (e < nEspelho && espelhoTex[e] != atlasPaginas[p].tex) e++;
    assert(e < nEspelho && !memcmp(espelho[e], ref[p], sizeof ref[p]));
  }
  printf("ok  textura do atlas: %d glifos em %d envios, identica\n", n, envios);
}

static void testarEnvios(void) {
  static const TxtEstilo est[] = {TXT_G22M, TXT_G28B, TXT_G52B};
  int linhas = 0;
  txt_aliviar();
  nEspelho = envios = 0;
  for (size_t e = 0; e < SDL_arraysize(est); e++) {
    // Uma linha montada e nao desenhada nao sobe, e a que ja subiu nao a leva junto.
    txt_novo_quadro();
    TxtLinha a = txt_linha_bruta(est[e], LINHAS[0], 255, 255, 255, 255);
    int antes = envios;
    assert((a.tex & ATLAS_TEX_TAG) && atlasNEnvios > 0);
    txt_desenhar(a, 10, 10);
    assert(envios > antes && envios <= antes + 2 && !atlasNEnvios);
    antes = envios;
    TxtLinha b = txt_linha_bruta(est[e], LINHAS[1], 255, 255, 255, 255);
    assert(atlasNEnvios > 0);
    txt_desenhar(a, 10, 10);
    assert(envios == antes && atlasNEnvios > 0);
    txt_desenhar(b, 10, 60);
    assert(envios > antes && !atlasNEnvios);
    antes = envios;
    for (size_t i = 0; i < SDL_arraysize(LINHAS); i++, linhas++) {
      txt_novo_quadro();
      txt_desenhar(txt_linha_bruta(est[e], LINHAS[i], 255, 255, 255, 255), 10, 100);
    }
    assert(envios - antes <= (int)SDL_arraysize(LINHAS) + 6);
  }
  assert(envios < txt_c3_glifo_uploads / 4 && envios == txt_c3_atlas_envios);
  assert(glGetError() == GL_NO_ERROR);
  conferirPaginas();

  // Mais glifos num quadro do que a fila guarda, e o atlas jogado fora com fila cheia.
  txt_aliviar();
  nEspelho = envios = 0;
  txt_novo_quadro();
  TxtLinha l[SDL_arraysize(LINHAS)];
  for (size_t i = 0; i < SDL_arraysize(LINHAS); i++) l[i] = txt_linha_bruta(TXT_G28B, LINHAS[i], 255, 255, 255, 255);
  for (size_t i = 0; i < SDL_arraysize(LINHAS); i++) txt_desenhar(l[i], 10, 40.0f * i);
  assert(!atlasNEnvios);
  conferirPaginas();
  txt_novo_quadro();
  txt_linha_bruta(TXT_G22M, LINHAS[0], 255, 255, 255, 255);
  assert(atlasNEnvios > 0);
  txt_aliviar();
  assert(!atlasNEnvios);
}

#if TXT_SEM_GSUB
static long prefixos, linhasRapidas, linhasLentas;
static void conferirLinha(TTF_Font *f, const char *s) {
  AtlasGlifo *gs[ATLAS_MAX_LINHA_CPS];
  int fim[ATLAS_MAX_LINHA_CPS], larg[ATLAS_MAX_LINHA_CPS], n = 0, w = 0, cheio;
  for (const unsigned char *p = (const unsigned char *)s; *p; n++) {
    int nb = 1;
    Uint32 cp = decodifica(p, &nb);
    if (!TTF_GlyphIsProvided(f, (Uint16)cp)) return;
    p += nb;
    fim[n] = (int)(p - (const unsigned char *)s);
    gs[n] = atlasObterGlifo(f, (uintptr_t)f, (Uint16)cp, &cheio);
    if (!gs[n]) { assert(cheio); txt_aliviar(); return; }
  }
  assert(TTF_SizeUTF8(f, s, &w, NULL) == 0);
  if (!atlasPrefixos(f, gs, n, w, larg)) { linhasLentas++; return; }
  linhasRapidas++;
  for (int i = 0; i < n; i++, prefixos++) {
    char pref[1024];
    int wp = -1;
    memcpy(pref, s, (size_t)fim[i]); pref[fim[i]] = 0;
    TTF_SizeUTF8(f, pref, &wp, NULL);
    if (wp != larg[i]) fprintf(stderr, "prefixo '%s': %d em vez de %d\n", pref, larg[i], wp);
    assert(wp == larg[i]);
  }
}

// Seis fontes por familia; com NUVIO_TUDO=1, todo corpo e peso (dezenas de minutos).
static void testarPrefixos(void) {
  const int porFamilia = getenv("NUVIO_TUDO") ? TXT_NFONTES : 6;
  for (int fam = TXT_FAMILIA_INTER; fam < TXT_FAMILIA_N; fam++) {
    int corpoVisto[256] = {0}, nFontes = 0;
    txt_definir_fonte_interface((TxtFamilia)fam);
    for (int e = 0; e < TXT_NFONTES && nFontes < porFamilia; e++) {
      int corpo = (int)(corpoAtual((TxtEstilo)e) * ESC_T + 0.5f), peso = ESTILOS[e].peso & 7;
      if (corpo < 8 || corpo > ATLAS_MAX_CORPO_PX || corpoVisto[corpo] & (1 << peso)) continue;
      corpoVisto[corpo] |= 1 << peso;
      TTF_Font *f = fonteDe((TxtFamilia)fam, (TxtEstilo)e, "a");
      if (!f) continue;
      nFontes++;
      txt_aliviar();
      for (size_t i = 0; i < SDL_arraysize(LINHAS); i++) conferirLinha(f, LINHAS[i]);
      // Todo par das letras comuns, no meio de uma linha.
      for (int a = 0; a < N_COMUNS; a++) {
        char s[1024] = "";
        int n = 0;
        for (int b = 0; b < N_COMUNS; b++) {
          for (int k = 0; k < 2; k++) {
            Uint16 cp = COMUNS[k ? b : a];
            if (cp < 0x80) s[n++] = (char)cp;
            else if (cp < 0x800) { s[n++] = (char)(0xC0 | cp >> 6); s[n++] = (char)(0x80 | (cp & 63)); }
            else { s[n++] = (char)(0xE0 | cp >> 12); s[n++] = (char)(0x80 | (cp >> 6 & 63)); s[n++] = (char)(0x80 | (cp & 63)); }
          }
          s[n] = 0;
          if (n > 220) { conferirLinha(f, s); n = 0; s[0] = 0; }
        }
        if (n) conferirLinha(f, s);
      }
    }
  }
  txt_definir_fonte_interface(TXT_FAMILIA_INTER);
  printf("ok  prefixos: %ld iguais a TTF_SizeUTF8 em %ld linhas; %ld linhas medidas do jeito antigo\n",
         prefixos, linhasRapidas, linhasLentas);
  assert(linhasRapidas > 1000 && linhasLentas * 50 < linhasRapidas);
}
#endif

int main(void) {
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
#ifndef __APPLE__
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#endif
  SDL_Window *win = SDL_CreateWindow("texto-envios", 0, 0, 1280, 720, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(win && SDL_GL_CreateContext(win));
  gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1));
  testarEnvios();
#if TXT_SEM_GSUB
  testarPrefixos();
#else
  puts("--  prefixos: so sem HarfBuzz (NUVIO_TTF_SEM_HB)");
#endif
  txt_encerrar();
  return 0;
}
