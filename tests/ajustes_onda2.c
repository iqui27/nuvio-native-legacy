// Wave A / TV Pro Settings & Router contract tests:
// 1. Append-only enums, frozen getters/setters, defaults, persistence, scope.
// 2. Per-profile Live TV toggle + kid-profile restriction + honest UI gating.
// 3. Global passthrough master -> per-codec bitstream dimming/gating.
// 4. OS-honest DVR SMB gating (webOS/Tizen disabled vs Android/Desktop enabled).
// 5. Settings TELA[] reachability & keyword search for every new option.
// 6. Real app.c startup screen, per-profile Live TV guards, and contextual color keys.
#include "../src/ajustes.c"
#include "app.h"
#include "catalogo.h"
#include "central.h"
#include "estatvivoui.h"
#include "faixas.h"
#include "guia.h"
#include "nvtmp.h"
#include "perfilinfantil.h"
#include "perfis.h"
#include "player.h"
#include "sessao.h"
#include "text.h"
#include "tex_cache.h"
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static void sendKeyAjustes(SDL_Keycode k) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = k;
  ajustes_evento(&e);
}

static void sendKeyApp(SDL_Keycode k, int sc) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = k;
  e.key.keysym.scancode = (SDL_Scancode)sc;
  app_evento(&e);
  e.type = SDL_KEYUP;
  app_evento(&e);
}

static int countInTela(int op) {
  int n = 0;
  for (int i = 0; i < AJ_N_TELA; i++)
    if (TELA[i].tipo == IT_OPC && TELA[i].op == op) n++;
  return n;
}

static int findSearch(const char *q, int op) {
  AjusteBuscaResultado res[AJ_N];
  int n = ajustes_buscar(q, res, AJ_N);
  for (int i = 0; i < n; i++)
    if (res[i].op == op) return i;
  return -1;
}

static void testEnumAndCatalog(void) {
  static const int NOVAS[] = {
    AJ_GUIA_NOMES_LIMPOS, AJ_GUIA_TRANSPARENTE, AJ_TELA_INICIAL, AJ_PERFIL_LIVETV,
    AJ_ESPORTES_SEM_SPOILER, AJ_ESPORTES_AUTOSINTONIA, AJ_AUDIO_PASSTHROUGH,
    AJ_BITSTREAM_TRUEHD, AJ_BITSTREAM_DTSHD, AJ_BITSTREAM_EAC3,
    AJ_COR_PLAYER_VERMELHA, AJ_COR_PLAYER_VERDE, AJ_COR_PLAYER_AMARELA, AJ_COR_PLAYER_AZUL,
    AJ_COR_GUIA_VERMELHA, AJ_COR_GUIA_VERDE, AJ_COR_GUIA_AMARELA, AJ_COR_GUIA_AZUL,
    AJ_DVR_SMB_ATIVO, AJ_DVR_SMB_HOST, AJ_DVR_SMB_SHARE,
    AJ_DVR_SMB_USER, AJ_DVR_SMB_PASS, AJ_DVR_SMB_TESTAR
  };
  assert(AJ_CASA_AJUDAR + 1 == AJ_GUIA_NOMES_LIMPOS);
  assert(AJ_DVR_SMB_TESTAR + 1 == AJ_N);

  for (unsigned i = 0; i < sizeof NOVAS / sizeof *NOVAS; i++) {
    int op = NOVAS[i];
    assert(ajOpcaoDisponivel(op));
    assert(!foraDestaPlataforma(op));
    assert(countInTela(op) == 1);
    assert(somenteDesteAparelho(op));
    assert(!ajustePortavel(op));
    assert(CHAVE[op] && CHAVE[op][0] && CHAVE[op][0] != '-');
    assert(!strcasestr(CHAVE[op], "token") && !strcasestr(CHAVE[op], "senha"));
  }

  for (int op = AJ_AUDIO_PASSTHROUGH; op <= AJ_BITSTREAM_EAC3; op++) {
    assert(soNaTv(op));
    assert(ajustes_escopo(op) == ESC_TV);
  }
  assert(soNaTv(AJ_DVR_SMB_ATIVO) && ajustes_escopo(AJ_DVR_SMB_ATIVO) == ESC_TV);
  for (int op = AJ_DVR_SMB_HOST; op <= AJ_DVR_SMB_TESTAR; op++) {
    assert(soNaTv(op) && ajustes_escopo(op) == ESC_NENHUM);
  }
  assert(!soNaTv(AJ_PERFIL_LIVETV) && ajustes_escopo(AJ_PERFIL_LIVETV) == ESC_PERFIL_LOCAL);
  assert(!soNaTv(AJ_GUIA_NOMES_LIMPOS) && ajustes_escopo(AJ_GUIA_NOMES_LIMPOS) == ESC_PERFIL_LOCAL);
  assert(!soNaTv(AJ_GUIA_TRANSPARENTE) && ajustes_escopo(AJ_GUIA_TRANSPARENTE) == ESC_PERFIL_LOCAL);
  assert(!soNaTv(AJ_TELA_INICIAL) && ajustes_escopo(AJ_TELA_INICIAL) == ESC_PERFIL_LOCAL);

  /* Keyword search must locate every new setting in Settings. */
  assert(findSearch("make beautiful", AJ_GUIA_NOMES_LIMPOS) >= 0);
  assert(findSearch("prefixos", AJ_GUIA_NOMES_LIMPOS) >= 0);
  assert(findSearch("transparente", AJ_GUIA_TRANSPARENTE) >= 0);
  assert(findSearch("tela inicial", AJ_TELA_INICIAL) >= 0);
  assert(findSearch("tv ao vivo neste perfil", AJ_PERFIL_LIVETV) >= 0);
  assert(findSearch("spoiler", AJ_ESPORTES_SEM_SPOILER) >= 0);
  assert(findSearch("autosintonia", AJ_ESPORTES_AUTOSINTONIA) >= 0);
  assert(findSearch("passthrough", AJ_AUDIO_PASSTHROUGH) >= 0);
  assert(findSearch("truehd", AJ_BITSTREAM_TRUEHD) >= 0);
  assert(findSearch("dtshd", AJ_BITSTREAM_DTSHD) >= 0);
  assert(findSearch("eac3", AJ_BITSTREAM_EAC3) >= 0);
  assert(findSearch("vermelha player", AJ_COR_PLAYER_VERMELHA) >= 0);
  assert(findSearch("azul guia", AJ_COR_GUIA_AZUL) >= 0);
  assert(findSearch("smb", AJ_DVR_SMB_ATIVO) >= 0);
  assert(findSearch("servidor nas", AJ_DVR_SMB_HOST) >= 0);
  assert(findSearch("compartilhamento", AJ_DVR_SMB_SHARE) >= 0);
  assert(findSearch("usuario", AJ_DVR_SMB_USER) >= 0);
  assert(findSearch("senha", AJ_DVR_SMB_PASS) >= 0);
  assert(findSearch("testar", AJ_DVR_SMB_TESTAR) >= 0);

  /* Every new option is reachable via UI section traversal. */
  unsigned char visto[AJ_N] = {0};
  for (int s = 0; s < nSecoes; s++) {
    triEntrar(s);
    maisAberto[s] = 1;
    focar(primeiroDaSecao(s));
    for (int step = 0; step <= AJ_N_TELA; step++) {
      int item = focoItem;
      if (focoOp >= 0) visto[focoOp] = 1;
      if (triTopico(item)) {
        sendKeyAjustes(SDLK_RETURN);
        for (int c = 0; c < AJ_N_TELA; c++) {
          int child = focoItem;
          if (focoOp >= 0) visto[focoOp] = 1;
          sendKeyAjustes(SDLK_DOWN);
          if (child == focoItem) break;
        }
        sendKeyAjustes(SDLK_ESCAPE);
      }
      sendKeyAjustes(SDLK_DOWN);
      if (focoItem == item) break;
    }
    sendKeyAjustes(SDLK_ESCAPE);
  }
  for (unsigned i = 0; i < sizeof NOVAS / sizeof *NOVAS; i++)
    assert(visto[NOVAS[i]]);
  puts("PASS: onda2 enum order, scope, search, and Palco reachability");
}

static void testDefaultsAndPersistence(const char *dir) {
  /* Defaults */
  assert(ajustes_guia_nomes_limpos() == 0);
  assert(ajustes_guia_transparente() == 1);
  assert(ajustes_tela_inicial() == AJ_TELA_HOME);
  assert(ajustes_perfil_livetv(1) == 1);
  assert(ajustes_esportes_sem_spoiler() == 0);
  assert(ajustes_esportes_autosintonia() == 0);
  assert(ajustes_audio_passthrough() == 1);
  assert(ajustes_bitstream_codec(AJ_BITSTREAM_C_TRUEHD) == 1);
  assert(ajustes_bitstream_codec(AJ_BITSTREAM_C_DTSHD) == 1);
  assert(ajustes_bitstream_codec(AJ_BITSTREAM_C_EAC3) == 1);
  assert(ajustes_bitstream_codec(-1) == 0 && ajustes_bitstream_codec(3) == 0);
  assert(ajustes_tecla_cor(AJ_COR_CTX_PLAYER, AJ_COR_VERMELHA) == AJ_COR_PLR_ESTAT);
  assert(ajustes_tecla_cor(AJ_COR_CTX_PLAYER, AJ_COR_VERDE) == AJ_COR_PLR_ASPECTO);
  assert(ajustes_tecla_cor(AJ_COR_CTX_PLAYER, AJ_COR_AMARELA) == AJ_COR_PLR_FAIXAS);
  assert(ajustes_tecla_cor(AJ_COR_CTX_PLAYER, AJ_COR_AZUL) == AJ_COR_PLR_MINI_GUIA);
  assert(ajustes_tecla_cor(AJ_COR_CTX_GUIA, AJ_COR_VERMELHA) == AJ_COR_GUIA_RECARREGAR);
  assert(ajustes_tecla_cor(AJ_COR_CTX_GUIA, AJ_COR_VERDE) == AJ_COR_GUIA_DIAG);
  assert(ajustes_tecla_cor(AJ_COR_CTX_GUIA, AJ_COR_AMARELA) == AJ_COR_GUIA_ESPORTES);
  assert(ajustes_tecla_cor(AJ_COR_CTX_GUIA, AJ_COR_AZUL) == AJ_COR_GUIA_FAVORITO);
  assert(ajustes_dvr_smb_ativo() == 0);

  /* Mutate & reload from disk */
  ajustes_definir_guia_nomes_limpos(1);
  ajustes_definir_guia_transparente(0);
  ajustes_definir_tela_inicial(AJ_TELA_GUIA_AO_VIVO);
  ajustes_definir_esportes_sem_spoiler(1);
  ajustes_definir_esportes_autosintonia(1);
  ajustes_definir_bitstream_codec(AJ_BITSTREAM_C_TRUEHD, 0);
  ajustes_definir_tecla_cor(AJ_COR_CTX_PLAYER, AJ_COR_VERDE, AJ_COR_PLR_CENTRAL);
  ajustes_definir_tecla_cor(AJ_COR_CTX_GUIA, AJ_COR_AZUL, AJ_COR_GUIA_MULTIVIEW);
  ajustes_dir(dir);
  ajustes_iniciar();

  assert(ajustes_guia_nomes_limpos() == 1);
  assert(ajustes_guia_transparente() == 0);
  assert(ajustes_tela_inicial() == AJ_TELA_GUIA_AO_VIVO);
  assert(ajustes_esportes_sem_spoiler() == 1);
  assert(ajustes_esportes_autosintonia() == 1);
  assert(ajustes_bitstream_codec(AJ_BITSTREAM_C_TRUEHD) == 0);
  assert(ajustes_bitstream_codec(AJ_BITSTREAM_C_DTSHD) == 1);
  assert(ajustes_bitstream_codec(AJ_BITSTREAM_C_EAC3) == 1);
  assert(ajustes_tecla_cor(AJ_COR_CTX_PLAYER, AJ_COR_VERDE) == AJ_COR_PLR_CENTRAL);
  assert(ajustes_tecla_cor(AJ_COR_CTX_GUIA, AJ_COR_AZUL) == AJ_COR_GUIA_MULTIVIEW);

  /* Restore cleanly */
  ajustes_definir_guia_nomes_limpos(0);
  ajustes_definir_guia_transparente(1);
  ajustes_definir_tela_inicial(AJ_TELA_HOME);
  ajustes_definir_esportes_sem_spoiler(0);
  ajustes_definir_esportes_autosintonia(0);
  ajustes_definir_bitstream_codec(AJ_BITSTREAM_C_TRUEHD, 1);
  ajustes_definir_tecla_cor(AJ_COR_CTX_PLAYER, AJ_COR_VERDE, AJ_COR_PLR_ASPECTO);
  ajustes_definir_tecla_cor(AJ_COR_CTX_GUIA, AJ_COR_AZUL, AJ_COR_GUIA_FAVORITO);
  puts("PASS: onda2 defaults and disk persistence");
}

static void testGatingAndProfiles(const char *dir) {
  /* 1. Global passthrough -> codec bitstream gating */
  assert(!inativa(AJ_BITSTREAM_TRUEHD) && !inativa(AJ_BITSTREAM_DTSHD) && !inativa(AJ_BITSTREAM_EAC3));
  ajustes_definir_audio_passthrough(0);
  assert(ajustes_audio_passthrough() == 0);
  assert(ajustes_bitstream_codec(AJ_BITSTREAM_C_TRUEHD) == 0);
  assert(ajustes_bitstream_codec(AJ_BITSTREAM_C_DTSHD) == 0);
  assert(ajustes_bitstream_codec(AJ_BITSTREAM_C_EAC3) == 0);
  assert(inativa(AJ_BITSTREAM_TRUEHD) && inativa(AJ_BITSTREAM_DTSHD) && inativa(AJ_BITSTREAM_EAC3));
  assert(uxRequisito(AJ_BITSTREAM_TRUEHD) == AJ_AUDIO_PASSTHROUGH);
  assert(uxRequisito(AJ_BITSTREAM_DTSHD) == AJ_AUDIO_PASSTHROUGH);
  assert(uxRequisito(AJ_BITSTREAM_EAC3) == AJ_AUDIO_PASSTHROUGH);
  assert(uxLigarRequisitos(AJ_BITSTREAM_DTSHD, 0) == 1);
  assert(!strcmp(textoValor(AJ_BITSTREAM_DTSHD), i18n("Desligado")));
  assert(strstr(ajudaOpcao(AJ_BITSTREAM_TRUEHD), "Passthrough"));
  /* OK on dimmed codec row turns global passthrough back ON */
  assert(uxLigarRequisitos(AJ_BITSTREAM_DTSHD, 1) == 1);
  assert(ajustes_audio_passthrough() == 1);
  assert(ajustes_bitstream_codec(AJ_BITSTREAM_C_DTSHD) == 1);

  /* 2. OS-specific DVR SMB gating */
#if defined(NV_WEBOS) || defined(NV_TPK) || defined(__EMSCRIPTEN__)
  assert(inativa(AJ_DVR_SMB_ATIVO) == 1);
  assert(uxRequisito(AJ_DVR_SMB_ATIVO) == -1);
  ajustes_definir_dvr_smb_ativo(1);
  assert(ajustes_dvr_smb_ativo() == 0);
  assert(!definirValorDireto(AJ_DVR_SMB_ATIVO, 0));
  assert(strstr(ajudaOpcao(AJ_DVR_SMB_ATIVO), "webOS") || strstr(ajudaOpcao(AJ_DVR_SMB_ATIVO), "Tizen"));
#else
  assert(inativa(AJ_DVR_SMB_ATIVO) == 0);
  assert(inativa(AJ_DVR_SMB_HOST) == 1 && uxRequisito(AJ_DVR_SMB_HOST) == AJ_DVR_SMB_ATIVO);
  assert(inativa(AJ_DVR_SMB_TESTAR) == 1 && uxRequisito(AJ_DVR_SMB_TESTAR) == AJ_DVR_SMB_ATIVO);
  ajustes_definir_dvr_smb_ativo(1);
  assert(ajustes_dvr_smb_ativo() == 1);
  assert(inativa(AJ_DVR_SMB_HOST) == 0 && inativa(AJ_DVR_SMB_SHARE) == 0);
  assert(inativa(AJ_DVR_SMB_USER) == 0 && inativa(AJ_DVR_SMB_PASS) == 0 && inativa(AJ_DVR_SMB_TESTAR) == 0);
  ajustes_dir(dir);
  ajustes_iniciar();
  assert(ajustes_dvr_smb_ativo() == 1);
  ajustes_definir_dvr_smb_ativo(0);
  assert(ajustes_dvr_smb_ativo() == 0);
#endif

  /* 3. Per-profile Live TV + kid profile gating */
  assert(ajustes_perfil_livetv(1) == 1);
  assert(ajustes_perfil_livetv(2) == 1);
  ajustes_definir_perfil_livetv(2, 0);
  assert(ajustes_perfil_livetv(2) == 0);
  assert(ajustes_perfil_livetv(1) == 1);
  ajustes_dir(dir);
  ajustes_iniciar();
  assert(ajustes_perfil_livetv(2) == 0 && ajustes_perfil_livetv(1) == 1);
  assert(inativa(AJ_TELA_INICIAL) == 0);

  /* Turning off active profile Live TV dims startup Live TV choice with uxRequisito */
  ajustes_definir_perfil_livetv(1, 0);
  assert(inativa(AJ_TELA_INICIAL) == 1);
  assert(uxRequisito(AJ_TELA_INICIAL) == AJ_PERFIL_LIVETV);
  assert(uxLigarRequisitos(AJ_TELA_INICIAL, 0) == 1);
  assert(!definirValorDireto(AJ_TELA_INICIAL, AJ_TELA_GUIA_AO_VIVO));
  ajustes_definir_perfil_livetv(1, 1);

  /* Kid profile restricts Live TV unconditionally */
  assert(perfil_infantil_definir(1, 1));
  assert(ajustes_perfil_livetv(1) == 0);
  ajustes_definir_perfil_livetv(1, 1);
  assert(ajustes_perfil_livetv(1) == 0);
  assert(inativa(AJ_PERFIL_LIVETV) == 1);
  assert(uxRequisito(AJ_PERFIL_LIVETV) == AJ_PERFIL_INFANTIL);
  assert(uxLigarRequisitos(AJ_PERFIL_LIVETV, 0) == 0);
  assert(!definirValorDireto(AJ_PERFIL_LIVETV, 0));
  assert(!strcmp(textoValor(AJ_PERFIL_LIVETV), i18n("Desligado")));
  assert(strstr(ajudaOpcao(AJ_PERFIL_LIVETV), "infantil"));
  assert(inativa(AJ_TELA_INICIAL) == 1 && uxRequisito(AJ_TELA_INICIAL) == AJ_PERFIL_INFANTIL);

  assert(perfil_infantil_definir(1, 0));
  ajustes_definir_perfil_livetv(1, 1);
  assert(ajustes_perfil_livetv(1) == 1);
  puts("PASS: onda2 honest gating (passthrough, OS SMB, per-profile Live TV, kid mode)");
}

static void testAppStartupAndRouting(const char *dir) {
  (void)dir;
  /* Fake JWT with sub+future exp so sessao_iniciar() unlocks logged-in startup without network. */
  assert(dados_gravar("sessao.txt",
    "eyJhbGciOiJub25lIn0.eyJzdWIiOiJ0ZXN0LXVzZXIiLCJleHAiOjQxMDI0NDQ4MDB9.sig\n"
    "refresh-tok\n"
    "0\n"));

  setvbuf(stdout, NULL, _IONBF, 0);
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
#ifdef __APPLE__
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
#endif
  SDL_Window *win = SDL_CreateWindow("onda2", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(win && SDL_GL_CreateContext(win));
  gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1));
  tex_iniciar(64);
  gfx_icones_dir("deploy/app/art");
  ajustes_recursos("deploy/app/art");

  /* Case A: startup goes to Guia ao vivo when tela_inicial == 1 and Live TV allowed. */
  sessao_iniciar();
  perfis_carregar_ativo();
  assert(sessao_logada());
  ajustes_definir_perfil_livetv(1, 1);
  ajustes_definir_tela_inicial(AJ_TELA_GUIA_AO_VIVO);
  assert(app_iniciar("deploy/app/art"));
  assert(!strcmp(app_tela_nome(), "guia"));

  /* In Guide context, F2 (Green default = Live TV Diagnostics) opens livetv-diag; ESC returns. */
  sendKeyApp(SDLK_F2, 0);
  assert(!strcmp(app_tela_nome(), "livetv-diag"));
  sendKeyApp(SDLK_ESCAPE, 0);
  app_atualizar(0.016f, SDL_GetTicks() + 50);
  assert(!strcmp(app_tela_nome(), "guia"));

  /* Case B: with Live TV disabled for profile 1, startup stays on Home and F10 is blocked. */
  ajustes_definir_perfil_livetv(1, 0);
  app_encerrar();
  assert(app_iniciar("deploy/app/art"));
  assert(!strcmp(app_tela_nome(), "home"));
  sendKeyApp(SDLK_F10, 0);
  assert(!strcmp(app_tela_nome(), "home"));

  /* Case C: re-enable Live TV -> F10 opens Guide cleanly. */
  ajustes_definir_perfil_livetv(1, 1);
  sendKeyApp(SDLK_F10, 0);
  assert(!strcmp(app_tela_nome(), "guia"));

  /* Case D: Player contextual color key routing (F1 stats, F2 aspect, F3 tracks). */
  CatItem vod = {0};
  snprintf(vod.imdb, sizeof vod.imdb, "tt0133093");
  snprintf(vod.tipo, sizeof vod.tipo, "movie");
  snprintf(vod.titulo, sizeof vod.titulo, "The Matrix");
  cat_definir_tudo(&vod, 1, NULL, 0);
  int idx = cat_indice_por_imdb(vod.imdb);
  assert(idx >= 0);
  player_abrir(idx, NULL);
  app_atualizar(0.016f, SDL_GetTicks() + 100);
  assert(player_visivel());

  /* Default Red (F1) toggles live stats */
  assert(!estatvivo_aberto());
  sendKeyApp(SDLK_F1, 0);
  assert(estatvivo_aberto());
  sendKeyApp(SDLK_ESCAPE, 0);
  assert(!estatvivo_aberto());

  /* Default Green (F2) cycles aspect ratio */
  int asp0 = player_aspecto();
  sendKeyApp(SDLK_F2, 0);
  assert(player_aspecto() != asp0);

  /* Remap Blue (F4) in Player to Aspect and verify contextual override takes effect */
  ajustes_definir_tecla_cor(AJ_COR_CTX_PLAYER, AJ_COR_AZUL, AJ_COR_PLR_ASPECTO);
  int asp1 = player_aspecto();
  sendKeyApp(SDLK_F4, 0);
  assert(player_aspecto() != asp1);

  /* Default Yellow (F3) opens audio/subtitles tracks sheet */
  assert(!faixas_aberta());
  sendKeyApp(SDLK_F3, 0);
  assert(faixas_aberta());

  app_encerrar();
  txt_encerrar();
  gfx_encerrar();
  SDL_DestroyWindow(win);
  SDL_Quit();
  puts("PASS: onda2 app startup, per-profile Live TV guard, and contextual color keys");
}

int main(void) {
  char dir[1024];
  snprintf(dir, sizeof dir, "%s/nuvio-onda2-XXXXXX", nvt_dir());
  assert(mkdtemp(dir));
  assert(setenv("NUVIO_DADOS", dir, 1) == 0);
  dados_iniciar(dir);
  snprintf(dirAjustes, sizeof dirAjustes, "%s", dir);
  player_dir(dir);
  fontefalha_dir(dir);
  ajustes_iniciar();
  assert(gravar());

  testEnumAndCatalog();
  testDefaultsAndPersistence(dir);
  testGatingAndProfiles(dir);
  testAppStartupAndRouting(dir);
  puts("PASS: ALL ajustes_onda2 checks passed");
  return 0;
}
