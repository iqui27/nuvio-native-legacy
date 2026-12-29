// LISTA DE CANAIS DO PLAYER (canallista.c, pranchas O-13 a O-27): o que ela
// precisa ler do guia. Incluido no fim de guia.c, so usa o fio de desenho.

unsigned guia_lista_revisao(void) { return estado == G_PRONTO && nCanais > 0 ? canaisRevisao + 1u : 0u; }

static int listaMostra(int i) {
  const GCanal *c = &canais[i];
  return varianteVisivel(i) && fonteAtiva(c->fonte) && fonteVisivel(c->fonte) && !categoriaOculta(c->cat) &&
         !g5ui_channel_hidden(c->id, c->nome, c->cat >= 0 ? cats[c->cat].nome : "", c->base);
}
// Os indices dos canais de uma categoria, na ordem do guia. O bloqueado entra:
// a lista mostra o cadeado e o OK pede o PIN (O-25).
int guia_lista_canais(int cat, int *out, int max) {
  int i, n = 0;
  if (!guia_lista_revisao() || !out) return 0;
  if (cat == GUIA_LISTA_FAVORITOS) {
    if (!favLido) { favLer(); favAplicar(); }
    for (i = 0; i < nFavOrd && n < max; i++) if (listaMostra(favOrd[i])) out[n++] = favOrd[i];
    return n;
  }
  if (cat >= nCats) return 0;
  for (i = cat < 0 ? 0 : catIni[cat]; i < (cat < 0 ? nCanais : catIni[cat] + catN[cat]) && n < max; i++)
    if (listaMostra(i)) out[n++] = i;
  return n;
}
int guia_lista_total(void) { return guia_lista_revisao() ? nCanais : 0; }
int guia_lista_categorias(int *out, int max) {
  int i, j, n = 0;
  if (!guia_lista_revisao()) return 0;
  for (i = 0; i < nCats && n < max; i++)
    for (j = catIni[i]; j < catIni[i] + catN[i]; j++) if (listaMostra(j)) { out[n++] = i; break; }
  return n;
}
const char *guia_lista_categoria_nome(int cat) { return cat >= 0 && cat < nCats ? cats[cat].nome : ""; }
int guia_lista_canal(int i, GuiaListaCanal *o) {
  const char *l;
  if (!o || !guia_lista_revisao() || i < 0 || i >= nCanais) return 0;
  l = logoDe(&canais[i]);
  o->id = canais[i].id; o->nome = canalNome(&canais[i]); o->base = canais[i].base; o->logo = l ? l : "";
  o->numero = canais[i].numero; o->favorito = canais[i].fav; o->bloqueado = !gLiberado(&canais[i]);
  return 1;
}
// Prepara o canal para tocar (a mesma origem que o zap grava).
int guia_lista_item(int i, CatItem *it) {
  if (!it || !guia_lista_revisao() || i < 0 || i >= nCanais) return 0;
  canalParaItem(&canais[i], it);
  snprintf(pedidoBase, sizeof pedidoBase, "%s", canais[i].base);
  snprintf(pedidoTipo, sizeof pedidoTipo, "%s", canais[i].tipo);
  return 1;
}

// --- RECENTES -------------------------------------------------------------------
// Ate tres canais fixos no comeco (O-22, O-23), por perfil.
static char recFixo[GUIA_REC_FIXOS][80];
static int nRecFixo, recFixoPerfil = -999;
static void recFixoLer(void) {
  int p = perfis_ativo();
  char nome[48], *t, *s;
  if (recFixoPerfil == p) return;
  recFixoPerfil = p; nRecFixo = 0;
  arquivoPerfil("recfixos", nome, sizeof nome);
  t = dados_ler(nome);
  for (s = t; s && *s && nRecFixo < GUIA_REC_FIXOS;) {
    size_t k = strcspn(s, "\n");
    if (k && k < sizeof recFixo[0]) { memcpy(recFixo[nRecFixo], s, k); recFixo[nRecFixo++][k] = 0; }
    s += k; if (*s) s++;
  }
  free(t);
}
static int recFixoAchar(const char *id) {
  int i;
  recFixoLer();
  id = guia_canal_grupo_id(id ? id : "");
  for (i = 0; i < nRecFixo; i++) if (!strcmp(recFixo[i], id)) return i;
  return -1;
}
int guia_recente_fixo(const char *id) { return recFixoAchar(id) >= 0; }
// 0 = ja ha tres fixos.
int guia_recente_fixar(const char *id, int fixar) {
  int i = recFixoAchar(id);
  char nome[48], buf[sizeof recFixo + 8];
  size_t n = 0;
  if ((i >= 0) == !!fixar) return 1;
  if (fixar) {
    if (nRecFixo >= GUIA_REC_FIXOS) return 0;
    snprintf(recFixo[nRecFixo++], sizeof recFixo[0], "%s", guia_canal_grupo_id(id));
  } else {
    memmove(recFixo[i], recFixo[i + 1], (size_t)(nRecFixo - i - 1) * sizeof recFixo[0]);
    nRecFixo--;
  }
  buf[0] = 0;
  for (i = 0; i < nRecFixo; i++) n += (size_t)snprintf(buf + n, sizeof buf - n, "%s\n", recFixo[i]);
  arquivoPerfil("recfixos", nome, sizeof nome);
  dados_gravar(nome, buf);
  return 1;
}
static int histDoCanal(const char *id) {
  GCanal *c;
  int i;
  histLer();
  id = guia_canal_grupo_id(id ? id : "");
  c = canalPorId(id);
  i = histAcharIdx(id, c ? chaveDo(c) : "");
  return i;
}
time_t guia_recente_quando(const char *id) { int i = histDoCanal(id); return i >= 0 ? (time_t)gHist[i].quando : 0; }
void guia_recente_tirar(const char *id) {
  int i = histDoCanal(id);
  guia_recente_fixar(id, 0);
  if (i < 0) return;
  memmove(&gHist[i], &gHist[i + 1], (size_t)(nHist - i - 1) * sizeof gHist[0]);
  nHist--;
  histGravar();
}
// Ficou no ar tempo bastante para ser lembrado. O que ja e o mais recente so
// renova a hora, sem contar outra visita (guia_sugerir_fixar conta visitas).
void guia_registrar_visto(const char *id) {
  int i = histDoCanal(id);
  if (!id || !id[0]) return;
  if (i != 0) { guia_registrar_reproducao(id); return; }
  gHist[0].quando = (long long)time(NULL);
  histGravar();
}
