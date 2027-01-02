#include "ialegtrad_base.h"
#include "linguas.h"
#ifdef NV_ANDROID
#include "tbqueima.h"
#endif
#include <string.h>
#include <strings.h>

static int dialogoOriginal(const LegUiCand *f) {
  // Somente identidades de embutidas e add-ons. A segunda faixa publicada
  // pelo tradutor tem id iatrad-<sessao> e origem ia-traducao.
  if (f->id[0] != (f->embutida ? 'e' : 'a') || !strcmp(f->origem, "ia-traducao")) return 0;
  if (f->letreiro || f->tipo == LING_LEG_FORCADA || f->tipo == LING_LEG_LETREIROS) return 0;
  if (ling_letreiro(f->nome, 0) || ling_letreiro(f->rotulo, 0) || ling_letreiro(f->arquivo, 0))
    return 0;
#ifdef NV_ANDROID
  // No Android a embutida SRT/VTT toca pelo Media3 e nunca vira origem da
  // traducao — o colhedor so assume ASS (ou tudo, com o TorBox queimando):
  // oferecer seria promessa vazia.
  if (f->embutida && strcasecmp(f->formato, "ASS") && !tbq_ativo()) return 0;
#endif
  return !strcasecmp(f->formato, "SRT") || !strcasecmp(f->formato, "VTT") ||
         (f->embutida && !strcasecmp(f->formato, "ASS"));
}

const LegUiCand *ialegtrad_base(const LegUiCand *faixas, int n,
                              const char *id, const char *idioma) {
  int explicita = id && *id;
  if (!faixas) return NULL;
  if (!explicita && (!idioma || !*idioma)) idioma = "en";
  const LegUiCand *addon = NULL;
  for (int i = 0; i < n; i++) {
    const LegUiCand *f = &faixas[i];
    if (explicita && strcmp(id, f->id)) continue;
    if (!ling_tem_nome(f->idioma) || !ling_casa(f->idioma, idioma) || !dialogoOriginal(f)) continue;
    if (explicita || f->embutida) return f;
    if (!addon) addon = f;
  }
  return addon;
}

int ialegtrad_base_listar(const LegUiCand *faixas, int n, int *sai, int max) {
  int total = 0, i;
  if (!faixas || !sai || max <= 0) return 0;
  for (i = 0; i < n && total < max; i++) {
    const LegUiCand *f = &faixas[i];
    if (!f->embutida || !ling_tem_nome(f->idioma) || !ling_casa(f->idioma, "en") || !dialogoOriginal(f)) continue;
    sai[total++] = i;
  }
  { int a0 = total;
    for (i = 0; i < n && total < max; i++) {
      const LegUiCand *f = &faixas[i];
      if (f->embutida || !ling_tem_nome(f->idioma) || !ling_casa(f->idioma, "en") || !dialogoOriginal(f)) continue;
      sai[total++] = i;
    }
    (void)a0; }
  return total;
}

int ialegtrad_capturar_embutida(IaLegTradLote *lote, uint64_t sessao, unsigned geracao,
                               const LegUiCand *ativa, const char *id, const char *idioma) {
  if (!lote || !sessao || !geracao || !id || !*id) return 0;
  const LegUiCand *base = ialegtrad_base(ativa, 1, id, idioma);
  if (!base || !base->embutida) return 0;

  // O overlay pode conter apenas parte da faixa. Cada publicacao da
  // mesma geracao fornece uma nova captura cumulativa, nunca COMPLETO.
  LegendaDocumentoInfo info = {.sessao = sessao, .origem = "embutida"};
  strcpy(info.identidade, base->id);
  strcpy(info.idioma, base->idioma);
  LegendaDocumento *captura = legenda_documento_ativo(geracao, &info);
  if (!captura) return 0;
  int ok = ialegtrad_mesclar(lote, geracao, captura);
  legenda_documento_liberar(captura);
  return ok;
}
