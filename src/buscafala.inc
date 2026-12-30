#include "localizarfala.h"
// Só vive na sessão que abriu a partir da citação. Não liga nem troca legendas.
static struct { char texto[320]; int idx; Uint32 inicio, consulta, intervalo; } buscaFala;
static void falaAoAbrir(const char *texto) {
  buscaFala.inicio = 0;
  buscaFala.idx = player_indice();
  snprintf(buscaFala.texto, sizeof buscaFala.texto, "%s", texto ? texto : "");
}
static void atualizarBuscaFala(void) {
  if (!buscaFala.texto[0]) return;
  if (!player_aberto() || player_indice() != buscaFala.idx || player_eh_canal()) {
    buscaFala.texto[0] = 0; return;
  }
  if (!player_com_video()) return;
  Uint32 agora = SDL_GetTicks();
  if (!buscaFala.inicio) {
    buscaFala.inicio = buscaFala.consulta = agora;
    buscaFala.intervalo = 250u;
    player_toast_ex(i18n("Procurando a fala nas legendas"), 3000, "aj_search", PLR_TOM_INFO);
  }
  if (agora - buscaFala.inicio < 12000u) {
    if (agora - buscaFala.consulta < buscaFala.intervalo || player_buscando()) return;
    buscaFala.consulta = agora;
    LegendaDocumentoInfo info = {0};
    LegendaDocumento *doc = legenda_documento_ativo(legenda_geracao(), &info);
    if (!doc) return;
    int n = 0;
    const LegendaCue *v = legenda_documento_dados(doc, &n);
    double seg = localizarFala(buscaFala.texto, v, n);
    legenda_documento_liberar(doc);
    if (seg >= 0 && (player_duracao_seg() <= 0 || seg < player_duracao_seg())) {
      buscaFala.texto[0] = 0;
      player_toast_apagar_se(i18n("Procurando a fala nas legendas"));
      player_buscar_para(seg > 2 ? seg - 2 : 0.01);
    }
    // A faixa pode crescer em lotes. Limite as copias do documento ativo.
    buscaFala.intervalo = 2000u;
    return;
  }
  buscaFala.texto[0] = 0;
  player_toast_ex(i18n("Não foi possível localizar a fala nas legendas"), 4500, "aj_triangle-alert", PLR_TOM_FALHA);
}
