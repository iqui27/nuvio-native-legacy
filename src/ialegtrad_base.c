#include "ialegtrad_base.h"
#include "linguas.h"
#include <string.h>
#include <strings.h>

static int dialogoOriginal(const LegUiCand *f) {
  // Somente identidades de embutidas e add-ons. A segunda faixa publicada
  // pelo tradutor tem id iatrad-<sessao> e origem ia-traducao.
  if (f->id[0] != (f->embutida ? 'e' : 'a') || !strcmp(f->origem, "ia-traducao")) return 0;
  if (f->letreiro || f->tipo == LING_LEG_FORCADA || f->tipo == LING_LEG_LETREIROS) return 0;
  if (ling_letreiro(f->nome, 0) || ling_letreiro(f->rotulo, 0) || ling_letreiro(f->arquivo, 0))
    return 0;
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
