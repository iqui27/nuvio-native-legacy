// #705: a otimizacao de addonRun (sem addonEmoji/fonteDe por caractere ASCII)
// tem de devolver EXATAMENTE a mesma decomposicao em corridas que a versao
// original, para qualquer texto — e o que garante que largura, altura e o
// desenho na tela nao mudam. Este teste traz a versao original como
// referencia e compara as duas, corrida a corrida, numa bateria de strings
// dificeis: ASCII puro, digitos/unidades, keycaps, emoji comuns, ZWJ, VS16,
// misto com arabe e bordas.
#include "gfx.h"
#include <SDL2/SDL_ttf.h>
#include <assert.h>
#include <string.h>
#include <stdio.h>
static void noop0(void) {}
#define gfx_tex_esquecer(...) noop0()
#include "../src/text.c"

// ---------- referencia: a versao ORIGINAL de addonRun, antes do #705 -------
static int addonRunRef(TxtEstilo style, TxtFamilia family, const char *p,
                       char *run, int *emoji, TTF_Font **font) {
  int nb;
  *emoji = addonEmoji(p, &nb);
  if (*emoji >= 0) { run[0] = 0; return nb; }
  int n = 0, used = 0;
  *font = NULL;
  while (p[n] && n < 2040) {
    int k;
    if (n && addonEmoji(p + n, &k) >= 0) break;
    Uint32 cp = decodifica((const unsigned char *)p + n, &k);
    if (n + k >= 2048) break;
    if (cp == 0xFE0E || cp == 0xFE0F) { n += k; continue; }
    char point[5]; memcpy(point, p + n, (size_t)k); point[k] = 0;
    TTF_Font *f = *font && p[n] == ' ' ? *font : fonteDe(family, style, point);
    if (*font && f != *font) break;
    *font = f;
    memcpy(run + used, p + n, (size_t)k); used += k; n += k;
  }
  run[used] = 0;
  return n;
}

typedef int (*runFn)(TxtEstilo, TxtFamilia, const char *, char *, int *, TTF_Font **);

// Decompoe a string inteira em corridas sucessivas, como addonSurface faz.
static int decompoe(runFn fn, TxtEstilo st, TxtFamilia fam, const char *s,
                    char *out, size_t cap) {
  size_t usado = 0;
  int total = 0;
  for (const char *p = s; *p && usado + 3000 < cap;) {
    char run[2048]; int emoji = -1; TTF_Font *font = NULL;
    int n = fn(st, fam, p, run, &emoji, &font);
    if (!n) break;
    int gravado = snprintf(out + usado, cap - usado, "[n=%d e=%d f=%p r=%s]",
                           n, emoji, (void *)font, run);
    usado += (size_t)gravado;
    p += n;
    total++;
  }
  return total;
}

static int falhas;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); falhas++; } } while (0)

// #1337: a corrida pode encolher, mas o avanço é sempre no UTF-8 original.
static void testarAioStreams(void) {
  const char *p = "⚡𝟒𝐊 | 𝐔𝐇𝐃  👩🏽‍💻𝟏𝟎𝟖𝟎𝐩 | 𝐅𝐔𝐋𝐋 𝐇𝐃";
  const char *esperado[] = { "4K | UHD  ", "1080p | FULL HD" };
  const char *emojis[] = { "⚡", "👩🏽‍💻" };
  addonVerbatim++;
  int w, h;
  SDL_Color cor = {255, 255, 255, 255};
  addonSurface(TXT_PG_FIM, p, cor, TXT_FAMILIA_INTER, 0, &w, &h);
  SDL_Surface *sf = addonSurface(TXT_PG_FIM, p, cor, TXT_FAMILIA_INTER, 1, NULL, NULL);
  CHECK(sf && sf->w == w && sf->h == h && addonAtlas);
  SDL_FreeSurface(sf);
  for (int i = 0; i < 2; i++) {
    char run[2048], texto[2048] = "";
    int id;
    TTF_Font *f = NULL;
    int n = addonRun(TXT_PG_FIM, TXT_FAMILIA_INTER, p, run, &id, &f);
    assert(id >= 0 && n == (int)strlen(emojis[i]) && !run[0]);
    p += n;
    while (*p) {
      n = addonRun(TXT_PG_FIM, TXT_FAMILIA_INTER, p, run, &id, &f);
      if (id >= 0) break;
      assert(n > 0 && f && strlen(texto) + strlen(run) < sizeof texto);
      if (!texto[0]) CHECK(f == fonteDe(TXT_FAMILIA_INTER, TXT_VOD_22B, "4"));
      strcat(texto, run);
      p += n;
    }
    CHECK(!strcmp(texto, esperado[i]));
  }
  CHECK(!*p);
  addonVerbatim--;
}

int main(void) {
  SDL_setenv("NUVIO_SEM_RESERVA_DE_SISTEMA", "1", 1);
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
  gfx_tamanho_alvo(1920, 1080);
  assert(txt_iniciar("deploy/app", 1));
  testarAioStreams();

  const char *bateria[] = {
    "",
    "a",
    " ",
    "Movie.Name.2024.1080p.BluRay.REMUX.AVC.DTS-HD.MA.7.1.Atmos-GRUPO seeders=542 size=18.3GB",
    "2160p 1080p 720p 480p",
    "#",
    "*",
    "* 1080p remux",
    "#1 seeders",
    "42",
    "3.14 GB",
    "1\xef\xb8\x8f\xe2\x83\xa3 keycap",                     // 1 + VS16 + keycap
    "2\xe2\x83\xa3 keycap sem VS16",                        // 2 + keycap
    "#\xef\xb8\x8f\xe2\x83\xa3 hash keycap",
    "\xe2\x9a\xa1 lightning",                               // ⚡
    "\xf0\x9f\x94\xa5 fire",                                // 🔥
    "Movie 2024 \xe2\x9a\xa1 1080p \xf0\x9f\x94\xa5 remux",
    "\xf0\x9f\x91\xa8\xf0\x9f\x91\xa9\xf0\x9f\x91\xa7 zwj family",   // familia ZWJ
    "\xf0\x9f\x87\xa7\xf0\x9f\x87\xb7 bandeira",            // flag BR
    "texto antes \xf0\x9f\x94\xa5",
    "\xf0\x9f\x94\xa5 depois do emoji continua aqui",
    "digitos no meio 1234567890 fim",
    "0",
    "0 zeros 000",
    "A\xc3\xa7\xc3\xa3o S\xc3\xa3o Paulo a\xc3\xa9reo",     // acentos latin1 estendido
    "\xd8\xa7\xd9\x84\xd8\xb9\xd8\xb1\xd8\xa8\xd9\x8a\xd8\xa9 arabico",
    "mix \xd8\xb9\xd8\xb1\xd8\xa8\xd9\x8a 1080p texto",
    "espa\xc3\xa7os   multiplos   aqui",
    "linha muito longa com varias palavras comuns de descricao de fonte de torrent "
      "que continua e continua ate passar de cem caracteres sem nenhum emoji nenhum",
    "\xef\xb8\x8f VS16 sozinho",
    "cora\xc3\xa7\xc3\xa3o \xe2\x9d\xa4\xef\xb8\x8f texto",  // coração + VS16
    "\xe2\x84\xb9\xef\xb8\x8f info emoji",
  };

  for (unsigned i = 0; i < sizeof bateria / sizeof *bateria; i++) {
    for (int fam = 0; fam < TXT_FAMILIA_N; fam++) {
      char refOut[8192] = {0}, novoOut[8192] = {0};
      int nRef = decompoe(addonRunRef, TXT_DET_META, (TxtFamilia)fam, bateria[i], refOut, sizeof refOut);
      int nNovo = decompoe(addonRun, TXT_DET_META, (TxtFamilia)fam, bateria[i], novoOut, sizeof novoOut);
      if (nRef != nNovo || strcmp(refOut, novoOut)) {
        fprintf(stderr, "FAIL caso %u fam %d:\n  ref : %s\n  novo: %s\n",
                i, fam, refOut, novoOut);
        falhas++;
      }
    }
  }
  CHECK(!falhas);
  txt_encerrar();
  SDL_Quit();
  if (!falhas) puts("PASS texto_addon_run705");
  return falhas != 0;
}
