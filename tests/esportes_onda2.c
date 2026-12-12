/* Comprehensive Onda 2 Sports suite:
 *  - H1xe5G / hgSiG Sports Hub (V6j4Pf, bz596 Hero + Agenda glass island, yMREu 4-card, u5p8tO)
 *  - TlI4x / Uppl2 / Z4OBG Glass Morph Match Center (500ms cubic-bezier(.2,.8,.2,1),
 *    (672,24,1152,648)->(864,78,960,540), Lens/Saddle/Canopy, 160ms tab crossfade,
 *    interruptible Back restoring opener focus, reduced motion)
 *  - FM6Xg (642,28,1230x920), L4Vvm (1256,28,635x1000), G3dV1s (520,220,880x640) overlays
 *  - Resilient normalized channel binding ("ESPN 4K HD" -> "ESPN 4K [BR]")
 *  - Standings parser + boxscore parser + team accent chips
 *  - Cancelable kickoff auto-tune banner in guialembrete.c */
#define SPORTS_V5_MAIN legacy_v5_main_unused
#include "esportes_v5_shot.c"
#undef SPORTS_V5_MAIN
#include "../src/esportes_casar.h"
#include "../src/esportes_canal.h"
#include "../src/guialembrete.h"

static void test_resilient_channel_binding(void) {
  assert(esportes_canal_mesmo("ESPN 4K HD", "ESPN 4K [BR]"));
  assert(esportes_canal_mesmo("BR: ESPN FHD [H265]", "ESPN 4K (BR)"));
  assert(esportes_canal_mesmo("SporTV 2 [BR] FHD", "SporTV 2 HD"));
  assert(!esportes_canal_mesmo("ESPN 4K [BR]", "ESPN Brasil"));

  EspEvento ev = {0};
  snprintf(ev.id, sizeof ev.id, "401");
  snprintf(ev.modalidade, sizeof ev.modalidade, "soccer");
  snprintf(ev.ligaId, sizeof ev.ligaId, "bra.1");
  snprintf(ev.liga, sizeof ev.liga, "Brasileirão");
  snprintf(ev.participantes[0].id, sizeof ev.participantes[0].id, "fla");
  snprintf(ev.participantes[0].nome, sizeof ev.participantes[0].nome, "Flamengo");
  snprintf(ev.participantes[1].id, sizeof ev.participantes[1].id, "pal");
  snprintf(ev.participantes[1].nome, sizeof ev.participantes[1].nome, "Palmeiras");
  ev.nParticipantes = 2;
  snprintf(ev.emissoras[0], sizeof ev.emissoras[0], "ESPN");
  ev.nEmissoras = 1;

  assert(esportes_canal_nota(&ev, "ESPN 4K [BR]", 0) >= ESP_CANAL_CERTO);
  assert(espcasar_preferir_canal(&ev, -1, "ch-espn-old", "ESPN 4K HD"));

  char norm[128] = "", pid[128] = "", pnome[160] = "";
  assert(espcasar_canal_preferido(&ev, norm, sizeof norm, pid, sizeof pid, pnome, sizeof pnome));
  assert(!strcmp(norm, "espn"));

  /* Simulate IPTV provider renaming "ESPN 4K HD" -> "ESPN 4K [BR]" with a new ID */
  free(canais);
  nCanais = 3;
  canais = calloc((size_t)nCanais, sizeof *canais);
  canais[0] = (GCanal){ .id = "c-globo", .nome = "Globo HD", .cat = 0, .base = "", .tipo = "channel", .epg = -1 };
  canais[1] = (GCanal){ .id = "ch-espn-new", .nome = "ESPN 4K [BR]", .cat = 0, .base = "", .tipo = "channel", .epg = -1 };
  canais[2] = (GCanal){ .id = "ch-espn2", .nome = "ESPN 2 HD", .cat = 0, .base = "", .tipo = "channel", .epg = -1 };
  if (nCats < 1) { nCats = 1; cats = calloc(1, sizeof *cats); cats[0].nome = "Esportes"; }
  gv_snap_force = 1; gv_snapshot();

  char rid[128] = "", rnome[160] = "", rbase[600] = "";
  assert(espcasar_resolver_canal_preferido(&ev, rid, sizeof rid, rnome, sizeof rnome, rbase, sizeof rbase));
  assert(!strcmp(rid, "ch-espn-new") && !strcmp(rnome, "ESPN 4K [BR]"));

  /* Even a reconstructed future matchup (different match ID, same team Flamengo) keeps binding */
  EspEvento future = ev;
  snprintf(future.id, sizeof future.id, "999");
  future.participantes[0].id[0] = 0; /* simulate reminder reconstructed from title */
  snprintf(future.participantes[1].nome, sizeof future.participantes[1].nome, "Botafogo");
  rid[0] = rnome[0] = 0;
  assert(espcasar_resolver_canal_preferido(&future, rid, sizeof rid, rnome, sizeof rnome, rbase, sizeof rbase));
  assert(!strcmp(rid, "ch-espn-new"));
  puts("PASS Onda 2 channel normalization & resilient binding");
}

static void test_standings_and_stats_parsers(void) {
  const char *standingsJson =
    "{\"children\":[{\"name\":\"Série A\",\"standings\":{\"entries\":["
    "{\"team\":{\"id\":\"fla\",\"displayName\":\"Flamengo\",\"shortDisplayName\":\"FLA\",\"color\":\"C32832\"},"
    " \"stats\":[{\"name\":\"rank\",\"value\":1},{\"name\":\"gamesPlayed\",\"value\":10},{\"name\":\"wins\",\"value\":7},{\"name\":\"ties\",\"value\":2},{\"name\":\"losses\",\"value\":1},{\"name\":\"pointDifferential\",\"value\":11},{\"name\":\"points\",\"value\":23}]},"
    "{\"team\":{\"id\":\"pal\",\"displayName\":\"Palmeiras\",\"shortDisplayName\":\"PAL\",\"color\":\"16805A\"},"
    " \"stats\":[{\"name\":\"rank\",\"value\":2},{\"name\":\"gamesPlayed\",\"value\":10},{\"name\":\"wins\",\"value\":6},{\"name\":\"ties\",\"value\":2},{\"name\":\"losses\",\"value\":2},{\"name\":\"pointDifferential\",\"value\":7},{\"name\":\"points\",\"value\":20}]}"
    "]}}]}";
  EspClassif cls[8];
  int nc = esportes_classificacao_ler(standingsJson, cls, 8);
  assert(nc == 2);
  assert(cls[0].pos == 1 && !strcmp(cls[0].nome, "Flamengo") && !strcmp(cls[0].cor, "C32832") && cls[0].pontos == 23 && cls[0].saldo == 11);
  assert(cls[1].pos == 2 && !strcmp(cls[1].nome, "Palmeiras") && !strcmp(cls[1].cor, "16805A") && cls[1].pontos == 20);

  /* Populate cached standings & boxscore stats directly for visual Classificacao/Estatisticas verification */
  memcpy(classif, cls, (size_t)nc * sizeof *cls);
  nClassif = nc; classifEstado = 1; classifModalidade = 0; snprintf(classifLiga, sizeof classifLiga, "league0");
  classifIdioma = ajustes_idioma(); classifDesde = time(NULL);

  const char *summaryJson =
    "{\"boxscore\":{\"teams\":["
    "{\"statistics\":[{\"name\":\"possessionPct\",\"label\":\"Posse\",\"displayValue\":\"58%\"},{\"name\":\"totalShots\",\"label\":\"Chutes\",\"displayValue\":\"12\"}]},"
    "{\"statistics\":[{\"name\":\"possessionPct\",\"label\":\"Posse\",\"displayValue\":\"42%\"},{\"name\":\"totalShots\",\"label\":\"Chutes\",\"displayValue\":\"7\"}]}"
    "]}}";
  EspEstatistica st[8];
  int ns = esportes_estatisticas_ler(summaryJson, st, 8);
  assert(ns == 2);
  assert(!strcmp(st[0].rotulo, "Posse") && !strcmp(st[0].casa, "58%") && !strcmp(st[0].fora, "42%"));
  memcpy(stats, st, (size_t)ns * sizeof *st);
  nStats = ns; statsModalidade = 0; snprintf(statsLiga, sizeof statsLiga, "league0");
  snprintf(statsEventoId, sizeof statsEventoId, "event0"); statsIdioma = ajustes_idioma(); statsDesde = time(NULL);
  puts("PASS Onda 2 standings & boxscore parsers");
}

static void test_cancelable_autotune(void) {
  glem_abrir_sessao();
  glem_definir_autosintonia(1);
  assert(glem_autosintonia_ativa() == 1);

  /* Cancelable countdown banner */
  glem_teste_autosintonia("Flamengo × Palmeiras", "ESPN 4K [BR]", "ch-espn-new", 1000);
  assert(glem_cartao_aberto() && glem_autosintonia_contagem());
  glem_passo(0.016f, 4000);
  assert(glem_autosintonia_contagem());
  char id[80] = "", nome[120] = "", base[600] = "";
  assert(!glem_pediu_assistir(id, sizeof id, nome, sizeof nome, base, sizeof base));

  SDL_Event esc = { .type = SDL_KEYDOWN };
  esc.key.keysym.sym = SDLK_ESCAPE;
  assert(glem_evento(&esc) == 1);
  assert(!glem_autosintonia_contagem() && !glem_cartao_aberto());
  assert(!glem_pediu_assistir(id, sizeof id, nome, sizeof nome, base, sizeof base));

  /* Complete countdown triggers automatic tune */
  glem_teste_autosintonia("Flamengo × Palmeiras", "ESPN 4K [BR]", "ch-espn-new", 10000);
  glem_passo(0.016f, 10000 + GLEM_AUTOTUNE_MS + 10);
  assert(!glem_autosintonia_contagem());
  assert(glem_pediu_assistir(id, sizeof id, nome, sizeof nome, base, sizeof base));
  assert(!strcmp(id, "ch-espn-new") && !strcmp(nome, "ESPN 4K [BR]"));

  glem_definir_autosintonia(0);
  puts("PASS Onda 2 cancelable kickoff auto-tune banner");
}

static void test_hub_morph_and_overlays(SDL_Window *w, const char *out) {
  /* 1. H1xe5G Sports Hub geometry, V6j4Pf, 4-card yMREu, empty-filter recovery */
  g5ui_open("esportes-ligas"); quadro();
  assert(!strcmp(screen, "esportes-ligas"));
  assert(gs_agenda_n >= 2);
  /* Verify yMREu 4-card shelf exact height 201 and Hero CTA presence */
  int foundHero = 0, foundAgenda = 0, cardCount = 0;
  for (int i = 0; i < num_focus; i++) {
    if (next_focus[i] == 2060) {
      foundHero = 1;
      assert(focus_rect[i].x >= 48 && focus_rect[i].x + focus_rect[i].w <= 48 + 1216);
    }
    if (next_focus[i] >= 3000 && next_focus[i] < 3004) foundAgenda++;
    if (next_focus[i] >= 2070 && next_focus[i] < 2074) {
      cardCount++;
      assert(fabsf(focus_rect[i].w - 441.0f) < 1.5f);
      assert(fabsf(focus_rect[i].h - 201.0f) < 1.5f);
    }
  }
  assert(foundHero && foundAgenda >= 2 && cardCount == 4);
  capture(w, out, "onda2-hub");

  /* Empty-filter recovery CTA ("Limpar filtros") */
  snprintf(query, sizeof query, "filtro-inexistente-xyz");
  gs_collect(); quadro();
  assert(gs_agenda_n == 0);
  int foundClear = 0;
  for (int i = 0; i < num_focus; i++) if (next_focus[i] == 2062) foundClear = 1;
  assert(foundClear);
  focus = 2062; gs_activate(); quadro();
  assert(query[0] == 0 && gs_agenda_n >= 2 && focus == 2010);

  /* 2. FM6Xg clock-anchored Sport & League Picker (642, 28, 1230, 920) */
  focus = 2010; gv_event(SDLK_RETURN, 0); quadro();
  assert(gs_picker_open == 1);
  for (int i = 0; i < num_focus; i++) {
    assert(next_focus[i] >= 3200 && next_focus[i] <= 3291);
    assert(focus_rect[i].x >= 642.0f && focus_rect[i].x + focus_rect[i].w <= 642.0f + 1230.0f);
    assert(focus_rect[i].y >= 28.0f && focus_rect[i].y + focus_rect[i].h <= 28.0f + 920.0f);
  }
  capture(w, out, "onda2-fm6xg-picker");
  gv_event(SDLK_ESCAPE, 0); quadro();
  assert(!gs_picker_open && focus == 2010);

  /* 3. L4Vvm clock-anchored Options (1256, 28, 635, 1000) with Sem spoilers + Troca automatica */
  focus = 2002; gv_event(SDLK_RETURN, 0); quadro();
  assert(!strcmp(screen, "esportes-ajustes"));
  int hasSpoilerRow = 0, hasAutoTuneRow = 0;
  for (int i = 0; i < num_focus; i++) {
    assert(focus_rect[i].x >= 1256.0f && focus_rect[i].x + focus_rect[i].w <= 1256.0f + 635.0f);
    assert(focus_rect[i].y >= 28.0f && focus_rect[i].y + focus_rect[i].h <= 28.0f + 1000.0f);
    if (next_focus[i] == 2036) hasSpoilerRow = 1;
    if (next_focus[i] == 2037) hasAutoTuneRow = 1;
  }
  assert(hasSpoilerRow && hasAutoTuneRow);
  focus = 2036; gv_event(SDLK_RETURN, 0); assert(gs_sem_spoiler() == 1);
  focus = 2037; gv_event(SDLK_RETURN, 0); assert(glem_autosintonia_ativa() == 1);
  capture(w, out, "onda2-l4vvm-options");
  gv_event(SDLK_RETURN, 0); assert(glem_autosintonia_ativa() == 0);
  focus = 2036; gv_event(SDLK_RETURN, 0); assert(gs_sem_spoiler() == 0);
  gv_event(SDLK_ESCAPE, 0); quadro();
  assert(!strcmp(screen, "esportes-ligas") && focus == 2002);

  /* 4. TlI4x / Uppl2 / Z4OBG Glass Morph Match Center */
  assert(gs_contour_mode == 1); /* Saddle default */
  GfxRect vr0 = gs_match_video_rect_local(0.0f);
  GfxRect vr1 = gs_match_video_rect_local(1.0f);
  assert(vr0.x == 672 && vr0.y == 24 && vr0.w == 1152 && vr0.h == 648);
  assert(vr1.x == 864 && vr1.y == 78 && vr1.w == 960 && vr1.h == 540);
  for (int k = 0; k <= 10; k++) {
    float t = (float)k / 10.0f;
    GfxRect vk = gs_match_video_rect_local(t);
    assert(fabsf((vk.x + vk.w) - 1824.0f) < 0.01f);
    assert(fabsf((vk.y + vk.h * 0.5f) - 348.0f) < 0.01f);
    assert(fabsf((vk.w / vk.h) - (16.0f / 9.0f)) < 0.001f);
  }

  /* Open from Hero CTA (focus = 2060) */
  focus = 2060; gv_event(SDLK_RETURN, 0); quadro();
  assert(!strcmp(screen, "esportes-evento"));
  assert(gs_morph_target == 0 && fabsf(gs_morph_val()) < 0.001f);
  capture(w, out, "onda2-match-collapsed");

  /* Trigger 500 ms morph (2094) and test mid-flight interruptible Back */
  focus = 2094; gv_event(SDLK_RETURN, 0);
  assert(gs_morph_target == 1);
  gs_morph_avancar(0.250f); /* half of 500 ms -> cubic-bezier(0.2,0.8,0.2,1) at 0.5 is ~0.944 */
  assert(fabsf(gs_morph_linear - 0.5f) < 0.01f);
  assert(gs_morph_val() > 0.90f && gs_morph_val() < 0.98f);

  /* Interrupt mid-flight with Back: reverses smoothly without exiting */
  gv_event(SDLK_ESCAPE, 0);
  assert(!strcmp(screen, "esportes-evento") && gs_morph_target == 0);
  assert(fabsf(gs_morph_linear - 0.5f) < 0.05f && focus == 2094);
  gs_morph_avancar(0.250f);
  assert(fabsf(gs_morph_linear) < 0.01f);

  /* Back again from collapsed restores exact opener focus (2060) */
  gv_event(SDLK_ESCAPE, 0); quadro();
  assert(!strcmp(screen, "esportes-ligas") && focus == 2060);

  /* Expand fully (500 ms) with real glass enabled + verify no flat fallback */
  gfx_vidro_governar_zerar();
  setenv("NUVIO_SHOT_VIDRO_FOSCO", "1", 1);
  setenv("NUVIO_SHOT_VIDRO_QUAL", "2", 1);
  ajustes_teste_vidro_env();
  assert(ajustes_vidro() && ajustes_vidro_fosco() && ajustes_vidro_qualidade() == 2);
  focus = 2060; gv_event(SDLK_RETURN, 0);
  for (int i = 0; i < 30; i++) { quadro(); SDL_GL_SwapWindow(w); }
  focus = 2094; gv_event(SDLK_RETURN, 0);
  gs_morph_avancar(0.500f);
  assert(gs_morph_val() > 0.99f);
  quadro(); SDL_GL_SwapWindow(w);
  gfx_novo_quadro(); glClear(GL_COLOR_BUFFER_BIT); g5ui_draw(); SDL_GL_SwapWindow(w);
  printf("glass debug: fonte=%d chapados=%d vidro=%d fosco=%d qual=%d\n",
         gfx_vidro_com_fonte, gfx_vidro_chapados, ajustes_vidro(), ajustes_vidro_fosco(), ajustes_vidro_qualidade());
  assert(gfx_vidro_com_fonte > 0 && gfx_vidro_chapados == 0);
  capture(w, out, "onda2-match-open-saddle");

  /* Switch contours Lens (2097) / Canopy (2099) + 160 ms tab crossfade across all 4 tabs */
  focus = 2097; gv_event(SDLK_RETURN, 0); assert(gs_contour_mode == 0);
  focus = 2099; gv_event(SDLK_RETURN, 0); assert(gs_contour_mode == 2);
  focus = 2098; gv_event(SDLK_RETURN, 0); assert(gs_contour_mode == 1);

  gs_tab_definir(1); /* 0 -> 1 over 160 ms */
  assert(gs_tab == 1 && gs_tab_prev == 0 && gs_tab_t == 0.0f);
  gs_morph_avancar(0.080f);
  assert(fabsf(gs_tab_t - 0.5f) < 0.02f && gs_tab_prev == 0);
  gs_morph_avancar(0.085f);
  assert(gs_tab_t >= 0.999f && gs_tab_prev == -1);
  gs_tab_definir(2); gs_morph_avancar(0.200f); quadro();
  capture(w, out, "onda2-match-standings");

  /* 5. G3dV1s centered Where to Watch sheet (520, 220, 880, 640) */
  focus = 2095; gv_event(SDLK_RETURN, 0); quadro();
  assert(!strcmp(screen, "esportes-onde-assistir") && gs_watch_sheet_mode == 1);
  for (int i = 0; i < num_focus; i++) {
    assert(focus_rect[i].x >= 520.0f && focus_rect[i].x + focus_rect[i].w <= 520.0f + 880.0f);
    assert(focus_rect[i].y >= 220.0f && focus_rect[i].y + focus_rect[i].h <= 220.0f + 640.0f);
  }
  capture(w, out, "onda2-g3dv1s-sources");
  gv_event(SDLK_ESCAPE, 0); quadro();
  assert(!strcmp(screen, "esportes-evento") && focus == 2095);

  /* 6. Reduced motion (ajustes_animacoes_reduzidas()) snaps morph and tab immediately */
  dados_gravar("ajustes.txt", "idioma 0\nidiomaAutoLocal 0\nperformanceAutoVersaoLocal 1\nanimacoes 1\nselected_theme 2\nescalaTextoLocal 2\nescalaTextoVersaoLocal 1\n");
  ajustes_dir(getenv("NUVIO_DADOS"));
  assert(ajustes_animacoes_reduzidas() == 1);
  focus = 2094; gv_event(SDLK_RETURN, 0);
  assert(gs_morph_target == 0);
  gs_morph_avancar(0.001f);
  assert(gs_morph_val() == 0.0f);
  gs_tab_definir(3);
  assert(gs_tab == 3 && gs_tab_prev == -1 && gs_tab_t == 1.0f);
  ajustes_definir_vidro(0);

  puts("PASS Onda 2 Hub, Glass Morph, Overlays, Standings & Reduced Motion");
}

int main(int argc, char **argv) {
  const char *out = argc > 1 ? argv[1] : "/tmp/nuvio-onda2-shots";
  mkdir(out, 0755);
  assert(!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER));
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
#if defined(__APPLE__)
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#endif
  SDL_Window *w = SDL_CreateWindow("Sports Onda 2", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                   1920, 1080, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(w && SDL_GL_CreateContext(w));
  glViewport(0, 0, 1920, 1080);
  gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1));
  tex_iniciar(64);
  gfx_icones_dir("deploy/app/art");
  dados_iniciar(getenv("NUVIO_DADOS"));
  dados_gravar("ajustes.txt", "idioma 0\nidiomaAutoLocal 0\nanimacoes 0\nselected_theme 2\nescalaTextoLocal 2\nescalaTextoVersaoLocal 1\n");
  ajustes_dir(getenv("NUVIO_DADOS"));
  ajustes_definir_vidro(0);
  context();
  semear();
  fixture();

  test_resilient_channel_binding();
  test_standings_and_stats_parsers();
  test_cancelable_autotune();
  test_hub_morph_and_overlays(w, out);

  g5ui_close();
  puts("ALL ONDA 2 SPORTS TESTS PASSED");
  return 0;
}
