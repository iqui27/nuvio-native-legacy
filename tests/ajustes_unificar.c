// Settings: one block per name in each category (no "Cores e vidro" twice),
// at most one "Mais opcoes" row per category (MAIS(), as tests/ajustes_secoes.py
// already enforces; Reproducao has one again since 2992878ec), and
// AJ_AVANCADAS toggles all advanced rows at once. The MAIS() row coexists with
// the global Avancado chip (a65ed83dd): visible with Avancadas Off when the
// category has advanced rows to reveal, hidden with Avancadas On.
#include "../src/ajustes.c"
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
  { AJ_P2P_LIMITE, "P2P" },
  { AJ_P2P_DESTINO, "P2P" },
  { AJ_P2P_PRAZO_META, "P2P" },
  { AJ_DIRECT_CACHE_USB, "P2P" },
  { AJ_CASA_USAR, "P2P" },
  { AJ_CASA_AJUDAR, "P2P" },
  { AJ_TMDB_IDIOMA, "Idiomas" },
  { AJ_AJUSTES_DO_PRINCIPAL, "Addons" },
  { AJ_LIVETV_FORMATO, "Se o canal não abre" },
  { AJ_LIVETV_MODO, "Se o canal não abre" },
  { AJ_LIVETV_PROXY, "Se o canal não abre" },
  { AJ_TIMESHIFT_LOCAL, "Se o canal não abre" },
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
  { AJ_TEX_MB, "Memória" }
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
  // 1. No category repeats a block name, and at most one IT_MAIS per category.
  for (s = 0; s < nSecoes; s++)
    for (i = secIni[s] + 1; i < secFim(s); i++) if (TELA[i].tipo == IT_ROT)
      for (j = i + 1; j < secFim(s); j++)
        if (TELA[j].tipo == IT_ROT && !strcmp(TELA[i].titulo, TELA[j].titulo)) {
          fprintf(stderr, "duplicate block: %s / %s\n", TELA[secIni[s]].titulo, TELA[i].titulo);
          n++;
        }
  assert(n == 0);
  for (s = 0; s < nSecoes; s++) {
    int k = 0;
    for (i = secIni[s] + 1; i < secFim(s); i++) if (TELA[i].tipo == IT_MAIS) k++;
    assert(k <= 1);
    assert(k == 0 ? maisItem[s] < 0 : TELA[maisItem[s]].tipo == IT_MAIS && secDoItem[maisItem[s]] == s);
  }
  for (i = 0; i < AJ_N_TELA; i++) {
    if (TELA[i].tipo == IT_OPC && TELA[i].op >= 0 && TELA[i].op < AJ_N)
      assert(uxAvancada(TELA[i].op) == !!TELA[i].avancada);
  }
  // 2. Explicit advanced items keep OPCA() and their block path.
  for (i = 0; i < N_AV; i++) {
    int op = AVANCADAS[i].op;
    if (naTela(op) < 0) continue;   // not in this build
    assert(uxAvancada(op));
    assert(!strcmp(uxBloco(op), AVANCADAS[i].bloco));
  }
  // 3. Global TRI_C_AV chip toggles AJ_AVANCADAS and flips visibility of all OPCA rows.
  valor[AJ_AVANCADAS] = 1;   // 1 = Off
  for (i = 0; i < N_AV; i++) {
    int op = AVANCADAS[i].op, it = naTela(op);
    if (it < 0 || !ajOpcaoDisponivel(op) || !ajIptvLinhaVisivel(op)) continue;
    assert(!visivel(it));
  }
  // 3a. Avancadas Off: each MAIS() row is the category's door (a65ed83dd) —
  // visible exactly when it has advanced rows to reveal; opening it reveals them.
  n = 0;
  for (s = 0; s < nSecoes; s++) {
    int m = maisItem[s];
    if (m < 0) continue;
    assert(visivelSemMais(m) == (maisContar(s, NULL, 0) > 0));
    n += visivel(m);
    for (i = m + 1; i < secFim(s); i++) {
      if (TELA[i].tipo != IT_OPC || !ajOpcaoDisponivel(TELA[i].op) || !visivelSemMais(i)) continue;
      assert(uxAvancada(TELA[i].op));
      assert(!visivel(i));
      maisAberto[s] = 1; assert(visivel(i)); maisAberto[s] = 0;
    }
  }
  assert(n > 0);   // Reproducao's MAIS() (2992878ec) is reachable with Avancadas Off
  triIniciar(); triIlha = TRI_CHIPS; triChip = TRI_C_AV; key(SDLK_RETURN);
  assert(lig(AJ_AVANCADAS));
  // 3b. Avancadas On: everything is already in view, so no MAIS() row shows.
  for (s = 0; s < nSecoes; s++) if (maisItem[s] >= 0) assert(!visivel(maisItem[s]));
  assert(visivel(naTela(AJ_TEX_MB)));
  focarOpcao(AJ_TEX_MB);
  assert(focoOp == AJ_TEX_MB && focoItem == naTela(AJ_TEX_MB));
  triIlha = TRI_CHIPS; triChip = TRI_C_AV; key(SDLK_RETURN);
  assert(!lig(AJ_AVANCADAS));
  assert(!visivel(naTela(AJ_TEX_MB)));
  puts("ajustes_unificar: OK");
  return 0;
}
