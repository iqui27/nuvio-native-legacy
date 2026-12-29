// Ambiente local das tres fixtures. As regras e o filtro de conteudo sao
// os de producao. A conta de teste e adulta, com audio em portugues e sem
// perfis adicionais assistindo juntos.
#include "sensepolitica.h"
#include "sensesofa.h"
#include "descoberta.h"
#include "linguas.h"
#include "perfilinfantil.h"

int perfil_infantil_ativo(void) { return 0; }
int perfil_infantil(int p) { (void)p; return 0; }
int perfil_ajustes_travados(int p) { (void)p; return 0; }
const char *desc_tmdb_idioma(void) { return "pt-BR"; }
const char *ling_audio(void) { return "pt"; }
const char *ling_audio_preferido(void) { return "pt"; }
void sensesofa_politica_copiar(SensePoliticaSnap *snap) {
  snap->pol.infantil = perfil_infantil_ativo();
  snap->pol.nPerfis = 0;
}

#ifndef NV_FAROLDICA_PURO
#include "gfx.h"
#include "ajustes.h"
#include "ctxmenu.h"
#include "extras.h"
#include "farolsinal.h"
#include "homem6.h"
#include "layout.h"
#include "sensefileira.h"
#include "trailer.h"
#include "trailerfonte.h"
#include "traileryt.h"
#include "trava.h"
#include "travaui.h"
// Home de TV, sem bloqueios, recusas ou fileiras personalizadas.
unsigned ajustes_amigos_estilo_rev(void) { return 0; }
int ajustes_fil_forma(void) { return 0; }
int ajustes_hero_cheio(void) { return 0; }
float ajustes_raio_poster_px(void) { return 0; }
float ajustes_rail_largura_fixa(void) { return 0; }
int trailer_tocando(void) { return 0; }
int trailerfonte_yt_local(void) { return 0; }
int traileryt_respondeu(const char *id) { (void)id; return 0; }
int extras_hero_trailer_obter(const char *id, char *dst, unsigned n) {
  (void)id; if (n) dst[0] = 0; return 0;
}
int ctx_estilo_rect(GfxRect *out) { (void)out; return 0; }
void ctx_ok_solto(void) {}
int layout_modo_mobile(void) { return 0; }
int continuar_trava_peso(const CatItem *ci, int idx) { (void)ci; (void)idx; return 0; }
unsigned trava_geracao(void) { return 0; }
unsigned trava_identidade_geracao(void) { return 0; }
int trava_n(void) { return 0; }
unsigned farolsinal_recusa_rev(void) { return 0; }
int farolsinal_recusado_imdb(const char *imdb) { (void)imdb; return 0; }
void sensefileira_atualizar_diario(void) {}
int sensefileira_eh(const char *chave) { (void)chave; return 0; }
#endif
