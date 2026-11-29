// Onda 2 focused verification: #573 imported fonts, Arabic BiDi/libass, and Emoji atlas.
#include "gfx.h"
#include "ajustes.h"
#include "player.h"
#include "assrender.h"
#include "bidi.h"
#include "legfontes.h"
#include "guialembrete.h"
#include "dados.h"
#include "../src/text.c"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static int closeHookCalls;
static void testCloseHook(void) {
  closeHookCalls++;
  importadasFecharTodas();
}

static void copyFileToStage(const char *src, const char *dir, const char *stageName) {
  char dst[1024];
  snprintf(dst, sizeof dst, "%s/fontes-importadas/%s", dir, stageName);
  FILE *in = fopen(src, "rb"), *out = fopen(dst, "wb");
  assert(in && out);
  char buf[8192];
  size_t n;
  while ((n = fread(buf, 1, sizeof buf, in)) > 0) assert(fwrite(buf, 1, n, out) == n);
  assert(!ferror(in));
  fclose(in);
  assert(!fclose(out));
}

static int decUtf8(const char *s, unsigned *out, int maxCp) {
  const unsigned char *u = (const unsigned char *)s;
  int n = 0;
  while (*u && n < maxCp) {
    int len = 1;
    out[n++] = decodifica(u, &len);
    u += len;
  }
  return n;
}

int main(void) {
  char dir[512];
  snprintf(dir, sizeof dir, "/tmp/nuvio-onda2-test-%d", (int)getpid());
  assert(mkdir(dir, 0700) == 0);
  setenv("NUVIO_DADOS", dir, 1);
  // Write envio-151.txt & contorno-21.txt markers so first boot stays clean.
  { char marker[640]; FILE *mf;
    snprintf(marker, sizeof marker, "%s/envio-151.txt", dir);
    mf = fopen(marker, "w"); assert(mf); fputs("1\n", mf); fclose(mf);
    snprintf(marker, sizeof marker, "%s/contorno-21.txt", dir);
    mf = fopen(marker, "w"); assert(mf); fputs("1\n", mf); fclose(mf); }

  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  assert((IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG) & IMG_INIT_PNG) != 0);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
  SDL_Window *win = SDL_CreateWindow("onda2", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(win);
  SDL_GLContext gl = SDL_GL_CreateContext(win);
  assert(gl);
  glViewport(0, 0, 1920, 1080);
  gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1.0f));
  dados_iniciar(dir);
  player_dir(dir);
  ajustes_dir(dir);
  player_leg_estilo_carregar();

  // --- O2.1: Close hook before unlink, preview API, sync preservation, 8-font limit ---
  legfontes_registrar_fechar(testCloseHook);
  copyFileToStage("deploy/app/fonts/InterDisplay-Regular.ttf", dir, "entrada-1.tmp");
  assert(legfontes_importar(LEGFONTE_INTERFACE, "entrada-1.tmp"));
  assert(legfontes_n() == 1);
  assert(legfontes_caminho_indice(0) != NULL);
  assert(legfontes_caminho_indice(1) == NULL);

  txt_definir_fonte_interface(TXT_FAMILIA_IMPORTADA_UI);
  txt_novo_quadro();
  TxtLinha prev = txt_linha_corta_importada(TXT_V3_LN, legfontes_nome(0), 255, 255, 255, 255, 300.0f, 0);
  assert(prev.tex != 0 && prev.w > 0);
  assert(txt_fonte_interface() == TXT_FAMILIA_IMPORTADA_UI);
  assert(ajustes_aplicar_blob("{\"c_settings_v1\":{\"values\":{\"c_fonteInterface\":1}}}") >= 0);
  assert(txt_fonte_interface() == TXT_FAMILIA_IMPORTADA_UI);

  int hooksBefore = closeHookCalls;
  assert(legfontes_remover(0));
  assert(closeHookCalls == hooksBefore + 1);
  assert(legfontes_n() == 0);
  assert(legfontes_caminho_indice(0) == NULL);

  // Fill 8 imported fonts, test subtitle local selection + sync/bundled clearing, plus 8-font cap.
  legfontes_registrar_fechar(importadasFecharTodas);
  const char *eightFonts[LEGFONTES_MAX] = {
    "deploy/app/fonts/InterDisplay-Regular.ttf",
    "deploy/app/fonts/InterDisplay-Medium.ttf",
    "deploy/app/fonts/InterDisplay-Bold.ttf",
    "deploy/app/fonts/Roboto-Regular.ttf",
    "deploy/app/fonts/Roboto-Medium.ttf",
    "deploy/app/fonts/Roboto-Bold.ttf",
    "deploy/app/fonts/Montserrat-Regular.ttf",
    "deploy/app/fonts/Montserrat-Medium.ttf",
  };
  for (int i = 0; i < LEGFONTES_MAX; i++) {
    char stg[32];
    snprintf(stg, sizeof stg, "entrada-%x.tmp", i + 10);
    copyFileToStage(eightFonts[i], dir, stg);
    assert(legfontes_importar(LEGFONTE_PRINCIPAL, stg));
  }
  assert(legfontes_n() == LEGFONTES_MAX);
  assert(player_leg_fonte_local_definir(0));
  assert(legfontes_selecionada(LEGFONTE_PRINCIPAL) == 0);
  assert(player_leg_estilo()->familia < TXT_FAMILIA_N);
  // Syncing the bundled font matching current bundled family keeps the local imported subtitle font.
  unsigned long long h1 = ajustes_sync_hash();
  char blob[256];
  snprintf(blob, sizeof blob, "{\"c_settings_v1\":{\"values\":{\"c_-legenda1Fonte\":%d}}}",
           player_leg_estilo()->familia);
  ajustes_aplicar_blob(blob);
  assert(legfontes_selecionada(LEGFONTE_PRINCIPAL) == 0);
  // Switching to a different bundled font clears the local subtitle override.
  int otherFam = (player_leg_estilo()->familia + 1) % TXT_FAMILIA_N;
  assert(player_leg_fonte_definir(otherFam));
  assert(legfontes_selecionada(LEGFONTE_PRINCIPAL) == -1);
  assert(ajustes_sync_hash() != h1);
  // Attempting a 9th import fails cleanly before enqueueing a transfer.
  copyFileToStage("deploy/app/fonts/AtkinsonHyperlegibleNext-Regular.ttf", dir, "entrada-99.tmp");
  assert(!legfontes_importar(LEGFONTE_PRINCIPAL, "entrada-99.tmp"));
  assert(legfontes_n() == LEGFONTES_MAX);

  // Clean up one slot and import NotoNaskhArabic-Regular to verify altDe + Arabic override protection.
  assert(legfontes_remover(7));
  copyFileToStage("deploy/app/fonts/NotoNaskhArabic-Regular.ttf", dir, "entrada-aa.tmp");
  assert(legfontes_importar(LEGFONTE_INTERFACE, "entrada-aa.tmp"));
  int naskhIdx = legfontes_selecionada(LEGFONTE_INTERFACE);
  assert(naskhIdx >= 0);
  TTF_Font *impFace = importadaDe(TXT_FAMILIA_IMPORTADA_UI, TXT_BODY);
  assert(impFace != NULL);
  assert(ehFaceImportada(impFace) == 1);
  arabeCorpo = (int)(corpoAtual(TXT_BODY) * ESC_T + 0.5f);
  assert(arabeBoldFace(impFace) == NULL);

  // altDe for imported font returns imported face first and Inter second when reserve is passed.
  TTF_Font *resAr = fonteDe(TXT_FAMILIA_INTER, TXT_BODY, "\xd8\xb3\xd9\x84\xd8\xa7\xd9\x85");
  TTF_Font *a1 = NULL, *a2 = NULL;
  assert(resAr != NULL && resAr != impFace);
  altDe(TXT_FAMILIA_IMPORTADA_UI, TXT_BODY, resAr, &a1, &a2);
  assert(a1 == impFace);
  assert(a2 != NULL && a2 != impFace);

  // fdMem caches imported UI lines with accented UTF-8 cleanly.
  TTF_Font *fd1 = fonteDe(TXT_FAMILIA_IMPORTADA_UI, TXT_BODY, "Caf\xc3\xa9");
  TTF_Font *fd2 = fonteDe(TXT_FAMILIA_IMPORTADA_UI, TXT_BODY, "Caf\xc3\xa9");
  assert(fd1 != NULL && fd1 == fd2);
  printf("O2.1 PASS: fonts #573 hooks, sync, cap, previews, fdMem/altDe\n");

  // --- O2.2: libass subset skip, BiDi (0x0671, ZWJ, Arabic-Indic digits, unary +/-), RTL helpers ---
  assert(!assrender_pasta_aceita_nome("NotoSansArabic-Regular-Subset.ttf"));
  assert(!assrender_pasta_aceita_nome("NotoSansArabic-Bold-Subset.ttf"));
  assert(!assrender_pasta_aceita_nome("NotoNaskhArabic-Subset.ttf"));
  assert(assrender_pasta_aceita_nome("NotoNaskhArabic-Regular.ttf"));
  assert(assrender_pasta_aceita_nome("InterDisplay-Regular.ttf"));

  char out[512];
  unsigned cps[64];
  int nc;
  // 0x0671 Alef Wasla after beh (dual-joining) -> final Alef Wasla 0xFB51 + initial Beh 0xFE91.
  assert(bidi_visual_utf8("\xd8\xa8\xd9\xb1", out, sizeof out) == 1);
  nc = decUtf8(out, cps, 64);
  assert(nc == 2 && cps[0] == 0xFB51 && cps[1] == 0xFE91);
  // ZWJ 0x200D forces initial form on beh: beh + ZWJ -> 0x200D + 0xFE91 (reversed RTL) or 0xFE91 + 0x200D.
  assert(bidi_visual_utf8("\xd8\xa8\xe2\x80\x8d", out, sizeof out) == 1);
  nc = decUtf8(out, cps, 64);
  assert(nc == 2 && (cps[0] == 0xFE91 || cps[1] == 0xFE91));
  // Arabic-Indic time 12:30 keeps visual left-to-right digit order.
  assert(bidi_visual_utf8("\xd8\xb3 \xd9\xa1\xd9\xa2:\xd9\xa3\xd9\xa0", out, sizeof out) == 1);
  nc = decUtf8(out, cps, 64);
  assert(nc == 7 && cps[0] == 0x0661 && cps[1] == 0x0662 && cps[2] == ':' &&
         cps[3] == 0x0663 && cps[4] == 0x0660);
  // Unary "-10" inside Arabic keeps '-' to the left of '10'.
  assert(bidi_visual_utf8("\xd8\xb3 -10 \xd8\xab", out, sizeof out) == 1);
  nc = decUtf8(out, cps, 64);
  assert(strstr(out, "-10") != NULL && !strstr(out, "10-"));

  // Subdivision tags stripped in UI mode while LRM/RLM survive into visualDe.
  char cleanBuf[256];
  const char *cleaned = semDecorativoSemGlifo(fontes[TXT_FAMILIA_INTER][TXT_BODY], NULL, NULL,
                                              "GB\xf3\xa0\x81\xa7\xf3\xa0\x81\xa2\xf3\xa0\x81\xbf!",
                                              cleanBuf, sizeof cleanBuf);
  assert(!strcmp(cleaned, "GB!"));
  const char *withRlm = semDecorativoSemGlifo(fontes[TXT_FAMILIA_INTER][TXT_BODY], NULL, NULL,
                                              "\xd8\xb3\xe2\x80\x8e!", cleanBuf, sizeof cleanBuf);
  assert(strstr(withRlm, "\xe2\x80\x8e") != NULL);

  // Measure-only txt_tracking RTL & txt_bloco_dir alpha=0 must not upload/rasterize.
  txt_novo_quadro();
  int rBefore = txt_rasterizadas;
  float tw = txt_tracking(TXT_BODY, "\xd8\xb3\xd9\x84\xd8\xa7\xd9\x85", 255, 255, 255, -1.0f, 0.0f, 1.0f, 2.0f);
  assert(tw > 0.0f && txt_rasterizadas == rBefore);
  float bh = txt_bloco_dir(TXT_BODY, "Right aligned measure check", 255, 255, 255, 500.0f, 0.0f, 220.0f, 28.0f, 0.0f, 2);
  assert(bh > 0.0f && txt_rasterizadas == rBefore);
  printf("O2.2 PASS: libass subsets, BiDi (Wasla/ZWJ/T_AN/unary-), tag strip, 0-raster measure\n");

  // --- O2.3: UTS #51 text-default, straight-alpha bilinear scaling, rasterTracking, txt_aliviar ---
  int b = 0;
  assert(txt_addon_emoji("\xc2\xa9", &b) == 0);
  assert(txt_addon_emoji("\xc2\xa9\xef\xb8\x8f", &b) == 1 && b == 5);
  assert(txt_addon_emoji("\xe2\x9a\xa1", &b) == 1);

  addonVerbatim++;
  int sw = 0, sh = 0;
  // Render party popper emoji at TXT_V2_36B (scaled != 32px so bilinear resampler executes).
  SDL_Surface *sf = addonSurface(TXT_V2_36B, "\xf0\x9f\x8e\x89 \xe2\x80\x8d \r \xf3\xa0\x81\xa7 ABC",
                                 (SDL_Color){255, 255, 255, 255}, TXT_FAMILIA_INTER, 1, &sw, &sh);
  addonVerbatim--;
  assert(sf != NULL && addonAtlas != NULL && sw > 0 && sh > 0);
  int semiTrans = 0, darkFringe = 0;
  for (int y = 0; y < sf->h; y++) {
    const Uint32 *px = (const Uint32 *)((const Uint8 *)sf->pixels + y * sf->pitch);
    for (int x = 0; x < sf->w && x < sh; x++) {
      unsigned pa = (px[x] >> 24) & 255u;
      if (pa > 16 && pa < 240) {
        semiTrans++;
        unsigned pr = (px[x] >> 16) & 255u, pg = (px[x] >> 8) & 255u, pb = px[x] & 255u;
        // Straight-alpha edge of warm emoji must retain luminance instead of collapsing toward black.
        if (pr < 15 && pg < 15 && pb < 15) darkFringe++;
      }
    }
  }
  assert(semiTrans > 0 && darkFringe < semiTrans);
  SDL_FreeSurface(sf);

  // rasterTracking must not insert extra gap for stripped emoji.
  float wEmojiTrack = 0.0f, wPlainTrack = 0.0f;
  SDL_Surface *st1 = rasterTracking(TXT_BODY, "A\xf0\x9f\x8e\x89""B",
                                    (SDL_Color){255, 255, 255, 255}, TXT_FAMILIA_INTER, 4.0f, &wEmojiTrack);
  SDL_Surface *st2 = rasterTracking(TXT_BODY, "AB",
                                    (SDL_Color){255, 255, 255, 255}, TXT_FAMILIA_INTER, 4.0f, &wPlainTrack);
  SDL_FreeSurface(st1);
  SDL_FreeSurface(st2);
  assert(wEmojiTrack == wPlainTrack);

  // txt_aliviar frees the 14.5 MiB addonAtlas and clears addonLayouts.
  assert(addonAtlas != NULL);
  txt_aliviar();
  assert(addonAtlas == NULL);
  printf("O2.3 PASS: UTS #51, straight-alpha bilinear emoji, no tracking gap, txt_aliviar frees atlas\n");

  txt_encerrar();
  SDL_GL_DeleteContext(gl);
  SDL_DestroyWindow(win);
  SDL_Quit();
  { char cmd[640]; snprintf(cmd, sizeof cmd, "rm -rf '%s'", dir); (void)system(cmd); }
  puts("onda2_fontes_arabe_emoji: ALL PASS");
  return 0;
}
