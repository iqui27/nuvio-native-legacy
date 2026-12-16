#include <string.h>
// Pure Home navigation fixtures keep scale and remote library services inert.
#include "gfx.h"
#include "menu.h"
#include "farol.h"
#include "faroldica.h"
#include "homeassistiu.h"
#include "openseek.h"
static float scale = 1.0f;
__attribute__((weak)) float gfx_escala(void) { return scale; }
__attribute__((weak)) void gfx_escala_sair(float value) { scale = value; }
__attribute__((weak)) float gfx_escala_txt(void) { return 1.0f; }
__attribute__((weak)) float gfx_escala_tela_txt(void) { return 1.0f; }
__attribute__((weak)) float gfx_escala_txt_entrar(void) { return scale; }
__attribute__((weak)) float gfx_poster_k(void) { return 1.0f; }
__attribute__((weak)) int layout_modo_mobile(void) { return 0; }
__attribute__((weak)) int sensesofa_ativo(void) { return 0; }
__attribute__((weak)) unsigned addons_versao(void) { return 0; }
__attribute__((weak)) int contalib_tem_conta(void) { return 0; }
__attribute__((weak)) int trakt_ativo(void) { return 0; }
__attribute__((weak)) int openseek_pareado(void) { return 0; }
__attribute__((weak)) int simkl_ativo(void) { return 0; }
__attribute__((weak)) int gpun_efeito_ativo(int effect) { (void)effect; return 0; }
// home.c asks whether the top menu is mid-transition (22e53b627); idle here.
__attribute__((weak)) int menu_ocupado(Uint32 now) { (void)now; return 0; }
__attribute__((weak)) unsigned home_assistiu_passo(uint32_t agora) { (void)agora; return 0; }
__attribute__((weak)) int home_assistiu_itens(int saida[HOME_ASSISTIU_MAX]) { (void)saida; return 0; }
__attribute__((weak)) void home_assistiu_rotulo(char *saida, size_t tam) { if (tam) *saida = 0; }
__attribute__((weak)) int home_assistiu_sem_farol(int *recomendados, int n, const int *farol, int nFarol) {
  (void)recomendados; (void)farol; (void)nFarol; return n;
}
__attribute__((weak)) int farol_fileira(const char *chave) { (void)chave; return 0; }
__attribute__((weak)) unsigned farol_cena_geracao(void) { return 0; }
__attribute__((weak)) const char *farol_motivo(const char *chaveFil, int coluna, const char *imdb) {
  (void)chaveFil; (void)coluna; (void)imdb; return NULL;
}
__attribute__((weak)) unsigned faroldica_geracao(void) { return 0; }
__attribute__((weak)) int faroldica_dia_atual(void) { return 0; }
__attribute__((weak)) int faroldica_atual(FarolDica *out) { (void)out; return 0; }
__attribute__((weak)) int faroldica_focavel(const FarolDica *d) { (void)d; return 0; }
__attribute__((weak)) int faroldica_preparar(void) { return 0; }
__attribute__((weak)) int faroldica_dispensar(void) { return 0; }
__attribute__((weak)) FarolDicaExec faroldica_executar(const FarolDica *d) {
  (void)d;
  FarolDicaExec ex = { FD_EXEC_NADA, 0, -1, "" };
  return ex;
}
__attribute__((weak)) void faroldica_esquecer(void) {}
__attribute__((weak)) void faroldica_desenhar(const FarolDica *d, GfxRect r, float raio,
                                              float foco, float alpha, int reduzido, int salvo) {
  (void)d; (void)r; (void)raio; (void)foco; (void)alpha; (void)reduzido; (void)salvo;
}

#include "addons.h"
#include <stdio.h>
__attribute__((weak)) void addons_catalogo_chave(const char *id, const char *base,
    const char *type, const char *catalogue, char *dst, unsigned size) {
  (void)base; snprintf(dst, size, "%s_%s_%s", id, type, catalogue);
}

#include "proximo.h"
__attribute__((weak)) int prox_seguinte(const CatItem *ci, const CatEp *eps, int n, int pct, long long agora, ProxSugestao *out) {
  (void)ci; (void)eps; (void)n; (void)pct; (void)agora; (void)out; return 0;
}

// No Linux o --gc-sections nao poupa o que o -dead_strip do Darwin descarta:
// os Ajustes ainda citam as fontes de reserva e o OpenSeek.
#include "fontefalha.h"
#include "openseek.h"
__attribute__((weak)) int fontefalha_provedores(void) { return 0; }
__attribute__((weak)) int fontefalha_addons(void) { return 0; }
__attribute__((weak)) void fontefalha_filtro(FonteFiltroConfig *saida) { if (saida) memset(saida, 0, sizeof *saida); }
__attribute__((weak)) int fontefalha_provedor_limite(int servico) { (void)servico; return 0; }
__attribute__((weak)) int fontefalha_addon_limite(const char *chave) { (void)chave; return 0; }

// Fronteiras de cache/metadata e da trava de episodios que a Home consulta,
// mas que estes fixtures isolados nunca exercitam.
__attribute__((weak)) const char *sessao_usuario(void) { return ""; }
__attribute__((weak)) const char *dados_dir(void) { return ""; }
__attribute__((weak)) const char *desc_tmdb_idioma(void) { return "pt-BR"; }
__attribute__((weak)) const char *desc_genero_pt(const char *genero) { return genero; }
__attribute__((weak)) unsigned trava_geracao(void) { return 0; }
__attribute__((weak)) unsigned trava_identidade_geracao(void) { return 0; }
__attribute__((weak)) int trava_n(void) { return 0; }
__attribute__((weak)) int continuar_trava_peso(const CatItem *ci, int idx) {
  (void)ci; (void)idx; return 0;
}
__attribute__((weak)) int continuar_estreia(const CatItem *ci, int maiusc, char *out, size_t n) {
  (void)ci; (void)maiusc; (void)out; (void)n; return 0;
}

// O aviso de fim do M6 (m6SobeFim) pergunta pela tela vazia e pelos catalogos
// que a descoberta deixou de fora; o fixture tem catalogo e pediu todos.
__attribute__((weak)) int homevazio_ativo(int fileiras) { return fileiras <= 0; }
__attribute__((weak)) int desc_catalogos_fora(void) { return 0; }
// O OK da Home marca de onde o cartaz saiu (farolsinal.c, fora destes fixtures).
#include "farolsinal.h"
__attribute__((weak)) void farolsinal_origem(const CatItem *ci, int origem) { (void)ci; (void)origem; }

// Local YouTube trailer resolver boundary (traileryt.c / trailerfonte.c).
#include "traileryt.h"
__attribute__((weak)) int  trailerfonte_yt_local(void) { return 0; }
__attribute__((weak)) void traileryt_sondar(void) {}
__attribute__((weak)) void traileryt_pedir(const char *ytId, const char *lang, int maxHeight) {
  (void)ytId; (void)lang; (void)maxHeight;
}
__attribute__((weak)) const char *traileryt_url(const char *ytId, int *tipo) {
  (void)ytId; if (tipo) *tipo = TRYT_TIPO_DESCONHECIDO; return NULL;
}
__attribute__((weak)) int  traileryt_respondeu(const char *ytId) { (void)ytId; return 1; }
__attribute__((weak)) void traileryt_falhou_url(const char *url) { (void)url; }
__attribute__((weak)) void extras_trailer_audio_iso(char *dst) { if (dst) dst[0] = 0; }
__attribute__((weak)) void extras_hero_trailer_pedir(const char *imdb, int serie, long tmdbId) {
  (void)imdb; (void)serie; (void)tmdbId;
}
__attribute__((weak)) int  extras_hero_trailer_obter(const char *imdb, char *dst, unsigned cap) {
  (void)imdb; if (dst && cap) dst[0] = 0; return 0;
}
__attribute__((weak)) int  extras_hero_trailer_idioma_preferido(const char *imdb) { (void)imdb; return 0; }
