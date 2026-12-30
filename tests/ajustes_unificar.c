// Settings: one block per name in each category, one local "Mais opções"
// shortcut in Playback (Wave 3), and a global Avançado chip for all sections.
#include "../src/ajustes.c"
#include "ajustes_mais_reproducao.h"
#include "nvtmp.h"
#include <assert.h>
#include <unistd.h>

// Representative advanced options from 2.0.3 + Wave 1/2 that must stay OPCA()
// in the same block and hide until Avancado is enabled.
static const struct { int op; const char *bloco; } AVANCADAS[] = {
  { AJ_FONTE_REGEX, "Escolha da fonte" },
  { AJ_FONTE_REGEX_PADRAO, "Escolha da fonte" },
  { AJ_FONTE_REGEX_MODELO, "Escolha da fonte" },
  { AJ_FONTE_ESCOPO, "Escolha da fonte" },
  { AJ_FONTE_ADDONS_PERM, "Escolha da fonte" },
  { AJ_FONTE_PLUGINS_PERM, "Escolha da fonte" },
  { AJ_FONTE_ORDEM, "Escolha da fonte" },
  { AJ_FONTE_ORDEM_USO, "Escolha da fonte" },
  { AJ_FONTE_OUTROS, "Escolha da fonte" },
  { AJ_FONTE_AUTO, "Escolha da fonte" },
  { AJ_FONTE_TOCAR_CONFERINDO, "Escolha da fonte" },
  { AJ_FONTE_AQUECER, "Escolha da fonte" },
  { AJ_FONTE_CONFERIR_VARIAS, "Escolha da fonte" },
  { AJ_FONTE_PREPARAR, "Escolha da fonte" },
  { AJ_FONTE_PRECARREGAR, "Escolha da fonte" },
  { AJ_FONTE_OCULTAR_DV, "Escolha da fonte" },
  { AJ_FONTE_OCULTAR_AUDIO, "Escolha da fonte" },
  { AJ_FONTE_OCULTAR_VIDEO, "Escolha da fonte" },
  { AJ_TAM_MIN, "Escolha da fonte" },
  { AJ_FONTE_TEXTO, "Escolha da fonte" },
  { AJ_FONTE_ORDEM_ADDON, "Escolha da fonte" },
  { AJ_SELOS_CORES, "Escolha da fonte" },
  { AJ_SOURCE_BADGE_POSITION, "Escolha da fonte" },
  { AJ_SELOS_PACOTE, "Escolha da fonte" },
  { AJ_SELOS_PACOTE_ADD, "Escolha da fonte" },
  { AJ_SELOS_PACOTE_REM, "Escolha da fonte" },
  { AJ_DTS_AC3, "Som e vídeo desta TV" },
  { AJ_MODO_NOITE, "Som e vídeo desta TV" },
  { AJ_EXT_AUDIO, "Som e vídeo desta TV" },
  { AJ_EXT_AUDIO_CACHE, "Som e vídeo desta TV" },
  { AJ_EXT_AUDIO_PASSO, "Som e vídeo desta TV" },
  { AJ_EXT_AUDIO_GRANDE, "Som e vídeo desta TV" },
  { AJ_EXT_AUDIO_MODO, "Som e vídeo desta TV" },
  { AJ_EXT_AUDIO_SERIE, "Som e vídeo desta TV" },
  { AJ_EXT_AUDIO_SEGUIR, "Som e vídeo desta TV" },
  { AJ_EXT_AUDIO_AVISO, "Som e vídeo desta TV" },
  { AJ_EXT_AUDIO_AUTO, "Som e vídeo desta TV" },
  { AJ_HDR10P_STRIP, "Som e vídeo desta TV" },
  { AJ_AFR, "Som e vídeo desta TV" },
  { AJ_TUNNELING, "Som e vídeo desta TV" },
  { AJ_DV_MKV, "Som e vídeo desta TV" },
  { AJ_DV_AUDIO, "Som e vídeo desta TV" },
  { AJ_DV7, "Som e vídeo desta TV" },
  { AJ_CACHE_SEEK, "Som e vídeo desta TV" },
  { AJ_MANTER_VIDEO, "Som e vídeo desta TV" },
  { AJ_RETOMADA_MORNA, "Som e vídeo desta TV" },
  { AJ_MANTER_PRAZO, "Som e vídeo desta TV" },
  { AJ_SEEKR_AJUSTE, "Miniatura ao avançar" },
  { AJ_BUFFER, "Som e vídeo desta TV" },
  { AJ_PLAYER_EXTERNO, "Som e vídeo desta TV" },
  { AJ_PLAYER_ANIME, "Som e vídeo desta TV" },
  { AJ_P2P_LIGADO, "P2P" },
  { AJ_P2P_URL, "P2P" },
  { AJ_P2P_TESTAR, "P2P" },
  { AJ_P2P_LIMITE, "Armazenamento" },
  { AJ_P2P_DESTINO, "Armazenamento" },
  { AJ_P2P_PRAZO_META, "P2P" },
  { AJ_DIRECT_CACHE_USB, "Armazenamento" },
  { AJ_CASA_USAR, "P2P" },
  { AJ_CASA_AJUDAR, "P2P" },
  { AJ_TMDB_IDIOMA, "Idioma e áudio" },
  { AJ_AJUSTES_DO_PRINCIPAL, "Add-ons" },
  { AJ_LIVETV_FORMATO, "Se o canal não abre" },
  { AJ_LIVETV_MODO, "Se o canal não abre" },
  { AJ_LIVETV_PROXY, "Se o canal não abre" },
  { AJ_TIMESHIFT_LOCAL, "Se o canal não abre" },
  { AJ_LIVETV_TURBO, "Se o canal não abre" },
  { AJ_HERO_TRANSICAO, "Estilo" },
  { AJ_HERO_LISTA, "Estilo" },
  { AJ_ROTULOS, "Fileiras" },
  { AJ_NOME_ADDON, "Fileiras" },
  { AJ_SUFIXO_TIPO, "Fileiras" },
  { AJ_CW_FURTHEST, "Continuar assistindo" },
  { AJ_RAIL_BLUR, "Barra lateral" },
  { AJ_MIC_BUSCA, "Barra lateral" },
  { AJ_VIDRO_OPAC, "Cores e vidro" },
  { AJ_VIDRO_FOSCO, "Cores e vidro" },
  { AJ_VIDRO_QUALIDADE, "Cores e vidro" },
  { AJ_MDB_LIGADO, "Notas" },
  { AJ_MDB_IMDB, "Notas" },
  { AJ_MDB_TRAKT, "Notas" },
  { AJ_MDB_TMDB, "Notas" },
  { AJ_MDB_TOMATES, "Notas" },
  { AJ_MDB_AUDIENCIA, "Notas" },
  { AJ_MDB_META, "Notas" },
  { AJ_MDB_LETTER, "Notas" },
  { AJ_MDB_MAL, "Notas" },
  { AJ_TMDB_ARTE, "Dados do título" },
  { AJ_TMDB_BASICO, "Dados do título" },
  { AJ_TMDB_FICHA, "Dados do título" },
  { AJ_TMDB_DATAS, "Dados do título" },
  { AJ_TMDB_ELENCO, "Dados do título" },
  { AJ_TMDB_PROD, "Dados do título" },
  { AJ_TMDB_REDES, "Dados do título" },
  { AJ_TMDB_EPS, "Dados do título" },
  { AJ_TMDB_TRAILERS, "Dados do título" },
  { AJ_TMDB_MAIS, "Dados do título" },
  { AJ_TMDB_COL, "Dados do título" },
  { AJ_TMDB_CW, "Dados do título" },
  { AJ_DET_META_EXT, "Dados do título" },
  { AJ_DET_SO_CINEMETA, "Dados do título" },
  { AJ_GRAD_CLASSICO, "Cartaz em foco" },
  { AJ_MURAL_TITULOS, "Cartaz em foco" },
  { AJ_PROF_BRILHO, "Forma" },
  { AJ_ADDON_POSTER, "De onde vem a arte" },
  { AJ_ADDON_FUNDO, "De onde vem a arte" },
  { AJ_ADDON_LOGO, "De onde vem a arte" },
  { AJ_COL_ARTE_CONTA, "De onde vem a arte" },
  { AJ_POSTER_INST, "De onde vem a arte" },
  { AJ_POSTER_TOKEN, "De onde vem a arte" },
  { AJ_POSTER_EXTRA, "De onde vem a arte" },
  { AJ_POSTER_CHAVE, "De onde vem a arte" },
  { AJ_POSTER_MODELO, "De onde vem a arte" },
  { AJ_POSTER_TESTAR, "De onde vem a arte" },
  { AJ_HERO_TRAILER_ESPERA, "Trailers" },
  { AJ_TRAILER_QUAL, "Trailers" },
  { AJ_TRAILER_ASPECTO, "Trailers" },
  { AJ_TEX_MB, "Diagnóstico e memória" }
};
#define N_AV (int)(sizeof AVANCADAS / sizeof *AVANCADAS)

static int naTela(int op) {
  for (int i = 0; i < AJ_N_TELA; i++) if (TELA[i].tipo == IT_OPC && TELA[i].op == op) return i;
  return -1;
}
static void key(SDL_Keycode k) {
  SDL_Event e = {0}; e.type = SDL_KEYDOWN; e.key.keysym.sym = k;
  ajustes_evento(&e);
}

int main(void) {
  char dir[1024];
  int i, j, s, n = 0;
  snprintf(dir, sizeof dir, "%s/nuvio-unificar-XXXXXX", nvt_dir());
  assert(mkdtemp(dir)); assert(setenv("NUVIO_DADOS", dir, 1) == 0);
  dados_iniciar(dir); snprintf(dirAjustes, sizeof dirAjustes, "%s", dir);
  SDL_Init(SDL_INIT_TIMER); ajustes_iniciar(); assert(gravar());
  // 1. No menu repeats a block name (two submenus may each have "Fundo e posição").
  for (s = 0; s < nSecoes; s++)
    for (i = secIni[s] + 1; i < secFim(s); i++) if (TELA[i].tipo == IT_ROT)
      for (j = i + 1; j < secFim(s) && TELA[j].tipo != IT_SUB; j++)
        if (TELA[j].tipo == IT_ROT && !strcmp(TELA[i].titulo, TELA[j].titulo)) {
          fprintf(stderr, "duplicate block: %s / %s\n", TELA[secIni[s]].titulo, TELA[i].titulo);
          n++;
        }
  assert(n == 0);
  int mais = conferirMaisReproducao();
  for (i = 0; i < AJ_N_TELA; i++) {
    if (TELA[i].tipo == IT_OPC && TELA[i].op >= 0 && TELA[i].op < AJ_N)
      assert(uxAvancada(TELA[i].op) == !!TELA[i].avancada);
  }
  // 2. Explicit advanced items keep OPCA() and their block path.
  for (i = 0; i < N_AV; i++) {
    int op = AVANCADAS[i].op;
    if (naTela(op) < 0) continue;   // not in this build
    assert(uxAvancada(op));
    int pai = paiDoItem[naTela(op)];   // the menu, or the submenu that holds its group
    assert(!strcmp(uxBloco(op), AVANCADAS[i].bloco) || (pai >= 0 && !strcmp(TELA[pai].titulo, AVANCADAS[i].bloco)));
  }
  // 3. Playback's local shortcut is reachable and doesn't enable the global chip.
  int noite = naTela(AJ_MODO_NOITE), memoria = naTela(AJ_TEX_MB);
  assert(noite >= 0 && secDoItem[noite] == secDoItem[mais]);
  assert(memoria >= 0 && secDoItem[memoria] != secDoItem[mais]);
  valor[AJ_AVANCADAS] = 1;   // 1 = Off
  triIniciar();
  triEntrar(secDoItem[mais]);
  for (i = 0; i < AJ_N_TELA && focoItem != mais; i++) key(SDLK_DOWN);
  assert(focoItem == mais && focavel(mais) && !visivel(noite) && !visivel(memoria));
  key(SDLK_RETURN);
  assert(visivel(noite) && !lig(AJ_AVANCADAS) && !visivel(memoria));
  // The marker leaves once opened: its rows are now in the menus, for the session.
  assert(!visivel(mais) && maisAberto[secDoItem[mais]]);
  maisAberto[secDoItem[mais]] = 0;
  assert(visivel(mais) && !visivel(noite) && !visivel(memoria));

  // 4. The global chip toggles advanced rows across categories.
  for (i = 0; i < N_AV; i++) {
    int op = AVANCADAS[i].op, it = naTela(op);
    if (it < 0 || !ajOpcaoDisponivel(op) || !ajIptvLinhaVisivel(op)) continue;
    assert(!visivel(it));
  }
  triIniciar(); triIlha = TRI_CHIPS; triChip = TRI_C_AV; key(SDLK_RETURN);
  assert(lig(AJ_AVANCADAS));
  assert(!visivel(mais) && visivel(noite) && visivel(memoria));
  focarOpcao(AJ_TEX_MB);
  assert(focoOp == AJ_TEX_MB && focoItem == memoria);
  triIlha = TRI_CHIPS; triChip = TRI_C_AV; key(SDLK_RETURN);
  assert(!lig(AJ_AVANCADAS));
  triIrSecoes(); triEntrar(secDoItem[mais]);   // the marker counts what the open menu hides
  assert(visivel(mais) && !visivel(noite) && !visivel(memoria));
  puts("ajustes_unificar: OK");
  return 0;
}
