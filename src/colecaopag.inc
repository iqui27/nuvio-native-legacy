// A PAGINA DA COLECAO NA TV (Fluxo 01, aprovada em 24/12/2026). Incluido por
// vertudo.c: usa a lista, o foco, a rolagem e a tabela de celulas de la.
//
// Uma pagina para as oito exibicoes: cabecalho, fileira de listas, a area da
// exibicao, o card do titulo (menos no Mural e na Vitrine) e a lateral de
// listas, que nasce da pilula "n listas". No Mural o cartaz vira e o verso dele
// e o mesmo card.
//
// MEDIDAS em pixels do Pencil (1920x1080): U(v) leva para o layout da vez.
static float cpE = 1.0f, cpDt;
#define U(v) ((v) * cpE)

enum { CP_PILULA, CP_TRILHO, CP_SEGUIR, CP_GENERO, CP_EXIB };          // cp.topo, com tabFocus = 1
enum { CP_PLAY, CP_TRAILER, CP_SALVAR, CP_DETALHES, CP_ACOES };        // panAcao
enum { CP_LAT_NAO, CP_LAT_LISTAS, CP_LAT_GENEROS };
enum { CP_NADA, CP_ABRE_LAT, CP_FECHA_LAT, CP_VIRA };                  // cp.pend: o aperto antes do gesto
enum { CP_AV_NADA, CP_AV_VAZIA, CP_AV_ERRO, CP_AV_ADDON, CP_AV_TMDB, CP_AV_SERVICO, CP_AV_MAIS };
#define CP_CARD_X  1320.0f
#define CP_CARD_W  552.0f
#define CP_CARD_H  892.0f
#define CP_EXIB_DIR (REL_MARGEM_D + REL_W + 16.0f)   // a pilula da exibicao termina 16 antes da capsula do relogio
#define CP_TOPO    140.0f
#define CP_LAT_W   400.0f
#define CP_LAT_ANDA 440.0f
#define CP_LAT_PASSO 72.0f
#define CP_PE      1032.0f
#define CP_CAPAS   3

typedef struct { float x, v; } CpM;   // uma mola: posicao e velocidade
typedef struct {
  char nome[180];
  int total, serie, estado;           // total -1 = nao se sabe; estado: 0 nada, 1 pedido, 2 pronto
  char capa[CP_CAPAS][NV_ARTE_URL_MAX];
  float w5, w7;                       // larguras do nome em 500 e em 700
} CpLista;
typedef struct {
  int refs, pronto, atual, lista;
  unsigned geracao;
  NvPerfilSessao sessao;
  ColSource fonte;
  char base[NV_ADDON_URL_MAX];
  DescColecaoResultado res;
  CatItem itens[2 * CP_CAPAS];
} CpPedido;
typedef struct {
  VtChave chave;
  unsigned serieN, progRev;
  float desde, lidoEm;
  int ok, serie, visto, salvo, prog, nota[4], nG, trailers, resta, dur;
  char ano[8], durTxt[48], fim[48], ep[32], idade[12], gen[3][64], pesRot[32], pes[160], foto[512], onde[64], ondeLogo[512], sin[1100];
  float ySin, ySinV;
} CpFicha;

static struct {
  int topo, seg, lat, latFoco, latAtual, latVolta, focoPend, previa, pend, nomeId, nomeVelho, nGen, gen[GEN_MAX + 2];
  float t, latEm, latSaiu, previaEm, pendEm;
  CpM pag, larg, alt, card, tri, rot, nome, latRol, triRol, bateY, bateX, toque, exib, vit;
  float btTr;                         // 1 = o card mostra o botao Trailer
  int latGenTem; char latGen[sizeof genOps[0]];   // o filtro de genero da lista em que a lateral abriu
  float latEntra[COL_SOURCE_MAX + GEN_MAX];   // cascata das linhas (as visiveis)
} cp;
static CpFicha cpF, cpFv;             // card da direita (ou Vitrine) e verso do cartaz
static CpLista *cpL;
static int cpLN;
static char cpLChave[160];
static float cpLEsc;
static unsigned cpGeracao;
static CpPedido *cpPed[2];
static float cpNomesEm;
static int cpMuralN, cpMuralFim;      // pecas montadas; a lista estava completa na montagem
static int pedAddons, pedAjustes;

// O cartaz que vira (Mural).
static struct {
  int on, i, abre, n;
  unsigned rev;                       // revisao da lista em que `i` vale
  float lado, em, saiu;
  CpM z, a, rec, bate, grupo[8], bt[CP_ACOES], bw[CP_ACOES], toque;
  CatItem item;
} cpV;

int vertudo_pediu_trailer(void) { int v = pedTrailer; pedTrailer = -1; return v; }
int vertudo_pediu_addons(void) { int v = pedAddons; pedAddons = 0; return v; }
int vertudo_pediu_ajustes(void) { int v = pedAjustes; pedAjustes = 0; return v; }

static int cpAtivo(void) {
  return collection && !vitTudo && !vtCb && !servidorAtivo && !vtTelefone() && layout_tv_ativo();
}
static int cpRed(void) { return anim_politica_reduzida || ajustes_animacoes_reduzidas(); }
static void cpMola(CpM *m, float alvo, float w, float z) { m->x = mov_mola_assenta(&m->v, m->x, alvo, cpDt, w, z); }
// Opacidade: com movimento reduzido ela ainda funde, em 120 ms.
static void cpLuz(CpM *m, float alvo, float w) {
  if (cpRed()) { m->x = vtRampa(m->x, alvo, (float)NV_MOTION_FADE_REDUCED_MS); m->v = 0.0f; }
  else cpMola(m, alvo, w, 1.0f);
}
static float cp01(float v) { return anim_clamp(v, 0.0f, 1.0f); }
static float cpDepois(float ms) { return cpRed() ? 0.0f : ms / 1000.0f; }

// ---- pecas de desenho -------------------------------------------------------
static float cpTexto(TxtEstilo est, const char *s, unsigned tok, float x, float y, float larg, float a) {
  TxtLinha l;
  if (!s || !s[0]) return 0.0f;
  l = larg > 0.0f ? txt_linha_corta_bruta(est, s, 255, 255, 255, 255, larg) : txt_linha_bruta(est, s, 255, 255, 255, 255);
  if (a > 0.003f) txt_desenhar_tom(l, x, y, GFX_TOK_RGB(tok), GFX_TOK_A(tok) * a);
  return (float)l.w;
}
// O mesmo, centrado na altura da caixa que comeca em y.
static float cpTextoC(TxtEstilo est, const char *s, unsigned tok, float x, float y, float h, float larg, float a) {
  TxtLinha l;
  if (!s || !s[0]) return 0.0f;
  l = larg > 0.0f ? txt_linha_corta_bruta(est, s, 255, 255, 255, 255, larg) : txt_linha_bruta(est, s, 255, 255, 255, 255);
  if (a > 0.003f) txt_desenhar_tom(l, x, y + (h - (float)l.h) * 0.5f, GFX_TOK_RGB(tok), GFX_TOK_A(tok) * a);
  return (float)l.w;
}
static void cpIcone(const char *nome, float x, float y, float d, unsigned tok, float a) {
  if (a > 0.003f) gfx_icone((GfxRect){ x, y, d, d }, nome, GFX_TOK_RGB(tok), GFX_TOK_A(tok) * a);
}
static void cpCaixa(GfxRect r, float raioPx, unsigned tok, float a) {
  if (a > 0.003f && r.h > 0.0f) gfx_cor(r, raioPx / r.h, GFX_TOK_RGB(tok), GFX_TOK_A(tok) * a);
}
static void cpPilula(GfxRect r, unsigned tok, float a) {
  if (a > 0.003f) gfx_cor(r, NV_RAIO_PILL, GFX_TOK_RGB(tok), GFX_TOK_A(tok) * a);
}
static void cpAcento(GfxRect r, float raioPx, float a) {
  float ar, ag, ab;
  if (a <= 0.003f) return;
  ajustes_acento(&ar, &ag, &ab);
  gfx_cor(r, raioPx > 0.0f ? raioPx / r.h : NV_RAIO_PILL, ar, ag, ab, a);
}
// A tinta que anda do repouso para a do acento.
static void cpTinta(unsigned tok, float f, float *r, float *g, float *b, float *a) {
  const float k = (float)ajustes_tinta_foco() / 255.0f;
  *r = anim_mistura(GFX_TOK_R(tok), k, f); *g = anim_mistura(GFX_TOK_G(tok), k, f);
  *b = anim_mistura(GFX_TOK_B(tok), k, f); *a = anim_mistura(GFX_TOK_A(tok), 1.0f, f);
}
static unsigned cpTintaTok(unsigned tok, float f) {
  float r, g, b, a;
  cpTinta(tok, f, &r, &g, &b, &a);
  return (unsigned)(r * 255.0f + 0.5f) << 24 | (unsigned)(g * 255.0f + 0.5f) << 16 | (unsigned)(b * 255.0f + 0.5f) << 8 |
         (unsigned)(a * 255.0f + 0.5f);
}
static void cpRampa(GfxRect r, float raioPx, int horizontal, unsigned de, unsigned ate) {
  static const float pos[2] = { 0.0f, 1.0f };
  const unsigned cor[2] = { de, ate };
  gfx_degrade(r, raioPx, horizontal, 2, pos, cor);
}
static void cpOsso(GfxRect r, float raioPx, float a) { cpCaixa(r, raioPx, NV_C_GLASS_SEG, a); }

static int cpTemTxt(const char *t, const char *busca) {
  size_t n = strlen(busca);
  for (; *t; t++) if (!strncasecmp(t, busca, n)) return 1;
  return 0;
}
// O icone que lembra a lista ou o genero, pelo nome.
static const char *cpIconeDe(const char *nome) {
  static const struct { const char *t, *i; } T[] = {
    { "Ficção", "aj_rocket" }, { "Sci-Fi", "aj_rocket" }, { "Science", "aj_rocket" },
    { "Anos 80", "aj_cassette-tape" }, { "80s", "aj_cassette-tape" }, { "1980", "aj_cassette-tape" },
    { "Anos 90", "aj_disc-3" }, { "90s", "aj_disc-3" }, { "1990", "aj_disc-3" },
    { "Anima", "aj_palette" }, { "Aventur", "aj_compass" }, { "Adventur", "aj_compass" },
    { "Terror", "aj_ghost" }, { "Horror", "aj_ghost" }, { "Comédia", "aj_laugh" }, { "Comed", "aj_laugh" },
    { "Suspense", "aj_eye" }, { "Thriller", "aj_eye" }, { "Mist", "aj_eye" }, { "Myster", "aj_eye" },
    { "Roman", "aj_heart" }, { "Drama", "aj_drama" }, { "Crim", "aj_siren" }, { "Polici", "aj_siren" },
    { "Faroeste", "aj_sun" }, { "Western", "aj_sun" }, { "Guerra", "aj_shield" }, { "War", "aj_shield" },
    { "Ação", "aj_zap" }, { "Action", "aj_zap" }, { "Fam", "aj_users" }, { "Kids", "aj_users" }, { "Infantil", "aj_users" },
    { "Votad", "aj_star" }, { "Popular", "aj_star" }, { "Top", "aj_star" }, { "Avaliad", "aj_star" }, { "Rated", "aj_star" },
    { "Lançamento", "aj_ticket" }, { "Estreia", "aj_ticket" }, { "New", "aj_ticket" }, { "Cinema", "aj_ticket" },
    { "Premi", "aj_trophy" }, { "Award", "aj_trophy" }, { "Oscar", "aj_trophy" },
    { "Clássic", "aj_popcorn" }, { "Classic", "aj_popcorn" }, { "Naciona", "aj_map-pin" }, { "Brasil", "aj_map-pin" },
    { "Document", "aj_clapperboard" }, { "Música", "aj_disc-3" }, { "Music", "aj_disc-3" },
    { "Série", "aj_tv" }, { "Serie", "aj_tv" }, { "TV", "aj_tv" }, { "Shows", "aj_tv" }, { "Filme", "aj_film" }, { "Movie", "aj_film" },
  };
  for (size_t i = 0; i < sizeof T / sizeof *T; i++) if (cpTemTxt(nome, T[i].t)) return T[i].i;
  return "aj_clapperboard";
}
static const char *cpIconeLay(int l) {
  static const char *const I[VT_LAY_N] = {
    "aj_sliders-horizontal", "aj_layout-grid", "aj_calendar-range", "aj_trophy", "aj_layers", "aj_calendar-days",
    "aj_layout-dashboard", "aj_gallery-vertical", "aj_gallery-horizontal-end"
  };
  return I[l >= 0 && l < VT_LAY_N ? l : VT_LAY_GRADE];
}

// ---- as listas ----------------------------------------------------------------
static int cpNL(void) { return cpL && collection->nSources > 1 ? cpLN : 0; }
static void cpPedidoSoltar(CpPedido *p) {
  if (p && __atomic_sub_fetch(&p->refs, 1, __ATOMIC_ACQ_REL) == 0) free(p);
}
static void cpListasSoltar(void) {
  cpGeracao++;
  for (int k = 0; k < 2; k++) { cpPedidoSoltar(cpPed[k]); cpPed[k] = NULL; }
  free(cpL); cpL = NULL; cpLN = 0; cpLChave[0] = 0;
}
static void cpListasNomes(void) {
  char (*rot)[180] = calloc((size_t)cpLN, sizeof *rot);
  if (!rot) return;
  rotulosAbas(rot);
  for (int i = 0; i < cpLN; i++) {
    if (cpL[i].w7 > 0.0f && cpLEsc == cpE && !strcmp(cpL[i].nome, rot[i])) continue;
    snprintf(cpL[i].nome, sizeof cpL[i].nome, "%s", rot[i]);
    cpL[i].w5 = (float)txt_largura(TXT_VOD_22M, rot[i]);
    cpL[i].w7 = (float)txt_largura(TXT_VOD_22B, rot[i]);
  }
  cpLEsc = cpE;
  free(rot);
}
static void cpListasPreparar(void) {
  char chave[160];
  int n = collection->nSources;
  col_chave_pasta(collection, chave, sizeof chave);
  if (n < 2) { if (cpL) cpListasSoltar(); return; }
  if (cpL && cpLN == n && !strcmp(chave, cpLChave)) {
    if (cp.t >= cpNomesEm || cpLEsc != cpE) { cpNomesEm = cp.t + 2.0f; cpListasNomes(); }
    return;
  }
  cpListasSoltar();
  cpL = calloc((size_t)n, sizeof *cpL);
  if (!cpL) return;
  cpLN = n;
  snprintf(cpLChave, sizeof cpLChave, "%s", chave);
  for (int i = 0; i < n; i++) { cpL[i].total = -1; cpL[i].serie = !strcmp(collection->sources[i].type, "series"); }
  cpNomesEm = cp.t + 2.0f;
  cpListasNomes();
}
static void *cpPedidoLer(void *u) {
  CpPedido *p = u;
  p->atual = desc_colecao_inicial(&p->fonte, p->base, p->sessao, p->itens, CP_CAPAS, &p->res);
  __atomic_store_n(&p->pronto, 1, __ATOMIC_RELEASE);
  cpPedidoSoltar(p);
  return NULL;
}
static void cpListaPedir(int vaga, int i) {
  pthread_t fio;
  const char *base = baseDaFonte(&collection->sources[i]);
  CpPedido *p;
  if (!collection->sources[i].prov[0] && !base[0]) return;   // o addon ainda nao respondeu: tenta de novo depois
  p = calloc(1, sizeof *p);
  if (!p) return;
  p->refs = 2; p->lista = i; p->geracao = cpGeracao; p->sessao = nv_perfil_sessao_ler();
  p->fonte = collection->sources[i];
  snprintf(p->base, sizeof p->base, "%s", base);
  if (pthread_create(&fio, NULL, cpPedidoLer, p)) { free(p); return; }
  pthread_detach(fio);
  cpL[i].estado = 1; cpPed[vaga] = p;
}
static void cpListaCapas(int i, int n, int (*ler)(int, const CatItem *, CatItem *), const CatItem *de) {
  CatItem it;
  for (int k = 0; k < CP_CAPAS; k++)
    snprintf(cpL[i].capa[k], sizeof cpL[i].capa[k], "%s", k < n && ler(k, de, &it) ? artePoster(&it) : "");
}
static int cpLerTela(int k, const CatItem *de, CatItem *out) { (void)de; return itemDaLista(k, out); }
static int cpLerPedido(int k, const CatItem *de, CatItem *out) { *out = de[k]; return 1; }
static int cpLinhaVe(int i);
// Contagem e capas das listas que estao a vista, duas por vez e so depois que a
// lista aberta terminou de chegar. Nenhum quadro espera por elas.
static void cpListasPasso(int n) {
  for (int k = 0; k < 2; k++) {
    CpPedido *p = cpPed[k];
    if (!p || !__atomic_load_n(&p->pronto, __ATOMIC_ACQUIRE)) continue;
    if (p->geracao == cpGeracao && p->lista < cpLN && nv_perfil_sessao_atual(p->sessao)) {
      CpLista *l = &cpL[p->lista];
      l->estado = 2;
      if (p->atual && !p->res.erro) {
        if (!p->res.mais) l->total = p->res.total;
        if (!l->capa[0][0]) cpListaCapas(p->lista, p->res.n < CP_CAPAS ? p->res.n : CP_CAPAS, cpLerPedido, p->itens);
      }
    }
    cpPed[k] = NULL;
    cpPedidoSoltar(p);
  }
  if (!cpNL()) return;
  if (source >= 0 && source < cpLN && !semFonte) {
    CpLista *l = &cpL[source];
    if (n > 0 && !l->capa[0][0]) cpListaCapas(source, n < CP_CAPAS ? n : CP_CAPAS, cpLerTela, NULL);
    if (desc_vertudo_fim() && !desc_vertudo_erro() && !desc_vertudo_carregando() && (!genAtivo || genSel == -1 || genSel == -2)) {
      l->total = nItens(); l->estado = 2;
    }
  }
  if (desc_vertudo_carregando()) return;
  for (int k = 0; k < 2; k++) {
    if (cpPed[k]) continue;
    for (int i = 0; i < cpLN; i++)
      if (i != source && !cpL[i].estado && cpLinhaVe(i)) { cpListaPedir(k, i); if (cpPed[k]) break; }
  }
}
static void cpListaResumo(int i, char *dst, size_t cap) {
  const CpLista *l = &cpL[i];
  if (l->total < 0) snprintf(dst, cap, "%s", i18n(l->serie ? "Séries" : "Filmes"));
  else if (l->serie) snprintf(dst, cap, i18n(l->total == 1 ? "%d série" : "%d séries"), l->total);
  else snprintf(dst, cap, i18n(l->total == 1 ? "%d filme" : "%d filmes"), l->total);
}

// ---- geometria ------------------------------------------------------------------
// Inicio do conteudo, em pixels do Pencil: 120, ou depois do menu fixo.
static float cpX0(void) {
  return ajustes_rail_largura_fixa() <= 0.5f ? 120.0f : fmaxf(120.0f, vtInicio() / cpE);
}
static float cpTelaW(void) { return NV_TELA_W / cpE; }
static float cpCardX(void) { return cpTelaW() - 48.0f - CP_CARD_W; }
static float cpLarg(void) { return cpCardX() - 40.0f - cpX0(); }       // 1160
static int cpFileira(void) { return cpNL() > 0 || listaDePessoa(); }
static float cpTopo(void) { return cpFileira() ? 236.0f : CP_TOPO; }
static int cpSemCard(void) { return lay == VT_LAY_MURAL || lay == VT_LAY_VITRINE; }
static float cpDirX(void) { return cp.pag.x * CP_LAT_ANDA; }            // quanto a lateral empurra
static int cpSeries(void) {   // a lista aberta e de series
  CatItem it;
  return nItens() > 0 && viewItem(0, &it) && !strcmp(it.tipo, "series");
}
static int cpCanal(void) {
  CatItem it;
  return nItens() > 0 && viewItem(0, &it) && (!strcmp(it.tipo, "tv") || !strcmp(it.tipo, "channel") ||
         !strcmp(it.tipo, "channels") || !strcmp(it.tipo, "live") || !strcmp(it.tipo, "iptv"));
}
// coluna, linha, largura, altura em casas; 1 = cartaz (sem o logo por cima).
static const signed char CP_MOLDE[15][5] = {
  { 0, 0, 4, 3, 0 }, { 4, 0, 2, 4, 1 }, { 6, 0, 2, 2, 0 }, { 6, 2, 2, 3, 0 }, { 0, 3, 1, 2, 1 },
  { 1, 3, 3, 2, 0 }, { 4, 4, 2, 2, 0 }, { 0, 5, 2, 4, 1 }, { 2, 5, 2, 2, 0 }, { 6, 5, 2, 2, 0 },
  { 4, 6, 2, 3, 0 }, { 2, 7, 1, 2, 1 }, { 3, 7, 1, 2, 1 }, { 6, 7, 1, 2, 1 }, { 7, 7, 1, 2, 1 },
};
static unsigned char cpCartaz[VT_UI_MAX];   // Mural: a peca usa o cartaz
static void cpPeca(int i, int c, int l, int w, int h, int cartaz) {
  const float un = (cpTelaW() - 48.0f - cpX0() + 16.0f) / 8.0f;   // 221 na largura cheia
  cpCartaz[i] = (unsigned char)cartaz;
  cel(i, U(c * un), U(l * 162.0f), U(w * un - 16.0f), U(h * 162.0f - 16.0f), l, c);
}
// As pecas do Mural: o molde de quinze e, depois dele, faixas de tres e de duas
// que sempre fecham a largura. Com a lista ainda chegando so entram as faixas
// que nao mudam mais: nada que apareceu muda de lugar.
static int cpMuralMontar(int n, int fim) {
  int i = 0, l = 0, tres, dois, um = 0, m, alto = 1, lado = 0;
  if (n < 15 && !fim) return 0;
  if (n >= 15) {
    for (; i < 15; i++) cpPeca(i, CP_MOLDE[i][0], CP_MOLDE[i][1], CP_MOLDE[i][2], CP_MOLDE[i][3], CP_MOLDE[i][4]);
    l = 9; alto = 0;
  }
  m = n - i;
  if (!fim) { tres = m > 2 ? (m - 2) / 3 : 0; dois = 0; }
  else if (m % 3 == 0) { tres = m / 3; dois = 0; }
  else if (m % 3 == 2) { tres = m / 3; dois = 1; }
  else if (m >= 4) { tres = m / 3 - 1; dois = 2; }
  else { tres = 0; dois = 0; um = m; }
  for (int k = 0; k < tres; k++, alto = !alto) {
    if (alto) { cpPeca(i++, 0, l, 4, 3, 0); cpPeca(i++, 4, l, 2, 3, 0); cpPeca(i++, 6, l, 2, 3, 0); l += 3; }
    else { cpPeca(i++, 0, l, 3, 2, 0); cpPeca(i++, 3, l, 2, 2, 0); cpPeca(i++, 5, l, 3, 2, 0); l += 2; }
  }
  for (int k = 0; k < dois; k++, lado = !lado) {
    cpPeca(i++, 0, l, lado ? 3 : 5, 3, 0); cpPeca(i++, lado ? 3 : 5, l, lado ? 5 : 3, 3, 0); l += 3;
  }
  if (um) { cpPeca(i++, 0, l, 8, 3, 0); }
  return i;
}
// A caixa do titulo i numa exibicao, relativa ao inicio do conteudo. Decadas
// depende do ano e o Mural do molde: os dois tem a sua montagem.
static void cpCelula(int i, int canal) {
  const float L = cpLarg();
  switch (lay) {
    case VT_LAY_FLUXO: cel(i, U(i * 145.0f), 0.0f, U(380.0f), U(570.0f), 0, i); break;
    case VT_LAY_SAGA: {
      const float px = (L + 25.0f) / 3.0f, w = px - 25.0f, h = w * 208.0f / 370.0f;
      cel(i, U(i % 3 * px), U(40.0f + i / 3 * (h + 108.0f)), U(w), U(h), i / 3, i % 3); break; }
    case VT_LAY_RANKING: {
      int c = (int)(L / 290.0f); if (c < 1) c = 1;
      cel(i, U(i % c * 290.0f + 84.0f), U(i / c * 396.0f), U(206.0f), U(309.0f), i / c, i % c); break; }
    case VT_LAY_LINHA: cel(i, U(73.0f), U(i * 220.0f), U(320.0f), U(180.0f), i, 0); break;
    case VT_LAY_VITRINE: cel(i, U(i * 232.0f), U(676.0f - cpTopo()), U(206.0f), U(309.0f), 0, i); break;
    default: {
      int c = (int)((L + 26.5f) / 232.0f);
      const float h = canal ? 116.0f : 309.0f, topo = lay == VT_LAY_DECADAS ? 46.0f : 0.0f;
      if (c < 1) c = 1;
      cel(i, U(i % c * 232.0f), U(topo + i / c * (h + (lay == VT_LAY_DECADAS ? 127.0f : 87.0f))), U(206.0f), U(h), i / c, i % c); }
  }
}
// Cena primeiro: a peca larga sem cena troca de vaga com o proximo cartaz do
// molde que tenha uma.
static void cpMuralTrocas(int n) {
  CatItem a, b;
  for (int i = 0; i < n; i++) order[i] = i;
  orderN = n;
  if (listaDePessoa())   // a obra de um diretor vem na ordem dos anos, tambem no Mural
    for (int i = 1; i < n; i++) {
      const int v = order[i], y = itemDaLista(v, &a) ? yearOf(&a) : 9999;
      int j = i;
      while (j > 0 && (itemDaLista(order[j - 1], &b) ? yearOf(&b) : 9999) > y) { order[j] = order[j - 1]; j--; }
      order[j] = v;
    }
  if (n < 15) return;
  for (int i = 0; i < 15; i++) {
    if (CP_MOLDE[i][4] || !itemDaLista(order[i], &a) || a.backdrop[0]) continue;
    for (int j = i + 1; j < 15; j++) {
      if (!CP_MOLDE[j][4] || !itemDaLista(order[j], &b) || !b.backdrop[0]) continue;
      int t = order[i]; order[i] = order[j]; order[j] = t;
      break;
    }
  }
}
static int cpNota(const CatItem *it) { return imdbnota_obter(it->imdb, it->nota, !strcmp(it->tipo, "series")); }
// Lista do Trakt ou do MDBList pedida na ordem do dono (rank): ela ja e a
// classificacao. Outra ordem pedida (added, title...) nao numera nada.
static int cpOrdemDoDono(void) {
  const ColSource *s = fonteAtual();
  return (!strcmp(s->prov, "trakt") || !strcmp(s->prov, "mdblist")) && (!s->ordenar[0] || !strcasecmp(s->ordenar, "rank"));
}
// Ranking de uma lista que nao e um ranking pronto: a ordem e a nota.
static int cpPorNota(void) { return cpAtivo() && lay == VT_LAY_RANKING && !ranked && !cpOrdemDoDono(); }
static int cpFim(void) { return desc_vertudo_fim() || desc_vertudo_erro(); }
static int cpMontarPrecisa(void) { return cpAtivo() && lay == VT_LAY_MURAL && cpMuralFim != cpFim(); }
// "A seguir" e o mais antigo que falta ver, qualquer que seja a ordem na tela.
static void cpContarVistos(int n) {
  int melhor = 10000;
  CatItem it;
  contarVistos(n);
  if (lay != VT_LAY_RANKING || !listaDePessoa()) return;
  for (int i = 0; i < n && i < VT_UI_MAX; i++)
    if (!celVisto[i] && viewItem(i, &it) && yearOf(&it) < melhor) { melhor = yearOf(&it); dirSeguinte = i; }
}
static void cpContarVistosAgora(int n) {
  cpContarVistos(n);
  vistosEm = SDL_GetTicks();
  vistosRev = cat_revisao_itens();
  vistosN = n;
}
static void cpMontar(int n) {
  const int canal = cpCanal();
  cpE = vtB8Esc();
  if (lay == VT_LAY_MURAL) {
    cpMuralTrocas(n);
    cpMuralFim = cpFim();
    cpMuralN = cpMuralMontar(n, cpMuralFim);
    if (foco >= cpMuralN && cpMuralN) foco = cpMuralN - 1;
  } else {
    for (int i = 0; i < n; i++) cpCelula(i, canal);
    if (lay == VT_LAY_FLUXO) fluxoPos = -1.0f;
    if (lay == VT_LAY_DECADAS)
      for (int i = 0; i < n; i++) {
        int d = decadaDe(i);
        if (!decN || decAno[decN - 1] != d) { if (decN == VT_DEC_MAX) break; decAno[decN] = d; decQtd[decN] = 0; decY[decN] = (float)i; decN++; }
        decQtd[decN - 1]++;
      }
  }
  cpContarVistosAgora(n);
}
static int cpNv(int n) { return lay == VT_LAY_MURAL && cpMuralN < n ? cpMuralN : n; }
static GfxRect cpCelulaRect(int i, const CatItem *it, const char **arte) {
  const float x = U(cpX0() + cpDirX()) + celX[i], y = U(cpTopo()) + celY[i] - scrollY;
  *arte = lay == VT_LAY_SAGA || lay == VT_LAY_LINHA || (lay == VT_LAY_MURAL && !cpCartaz[i]) ? arteDeitada(it) : artePoster(it);
  if (lay == VT_LAY_FLUXO) return (GfxRect){ U(cpX0() + cpDirX() + cpLarg() * 0.5f - 190.0f), U(cpTopo()), celW[i], celH[i] };
  if (lay == VT_LAY_VITRINE) return (GfxRect){ x - cp.vit.x, y, celW[i], celH[i] };
  return (GfxRect){ x, y, celW[i], celH[i] };
}

// ---- a ficha do titulo -------------------------------------------------------------
static int cpMinutos(const char *meta) {   // "2024 · 2 h 46 min", "2024 · 166 min", "2h46m"
  int total = 0, n = 0, tem = 0;
  const char *p = strstr(meta, "\xc2\xb7");
  for (p = p ? p + 2 : meta; *p; p++) {
    if (*p >= '0' && *p <= '9') { n = n * 10 + *p - '0'; tem = 1; }
    else if (tem && (*p == 'h' || *p == 'H')) { total += n * 60; n = tem = 0; }
    else if (tem && (*p == 'm' || *p == 'M')) { total += n; n = tem = 0; }
    else if (*p != ' ') n = tem = 0;
  }
  return total < 1000 ? total : 0;
}
static void cpHoras(int min, char *dst, size_t cap) {
  if (min >= 60 && min % 60) snprintf(dst, cap, "%dh %dmin", min / 60, min % 60);
  else if (min >= 60) snprintf(dst, cap, "%dh", min / 60);
  else snprintf(dst, cap, "%dmin", min);
}
static void cpFichaProgresso(CpFicha *f, const CatItem *it) {
  ProgRegistro *todos, r;
  char key[64];
  int achou = 0;
  f->ep[0] = 0; f->resta = 0; f->prog = it->progresso > 0 && it->progresso < 100 ? it->progresso : 0;
  if (it->restanteMin > 0) f->resta = it->restanteMin;
  if (it->temporada > 0 && it->episodio > 0) snprintf(f->ep, sizeof f->ep, "T%d E%d", it->temporada, it->episodio);
  if (!it->imdb[0]) return;
  if (!f->serie) { prog_chave(key, sizeof key, it->imdb, 0, 0); achou = prog_por_chave(key, &r); }
  else if ((todos = malloc(sizeof *todos * PROG_MAX))) {
    int n = prog_ler(todos, PROG_MAX), perfil = perfis_ativo();
    for (int i = 0; i < n; i++)
      if (todos[i].perfil == perfil && !strcmp(todos[i].contentId, it->imdb) && todos[i].durSeg > 0 &&
          (!achou || todos[i].lastWatchedMs > r.lastWatchedMs)) { r = todos[i]; achou = 1; }
    free(todos);
  }
  if (!achou || r.durSeg <= 0 || r.posSeg < 30 || r.posSeg > r.durSeg * 0.95) return;
  f->prog = (int)(r.posSeg * 100.0 / r.durSeg + 0.5);
  f->resta = (int)((r.durSeg - r.posSeg) / 60.0 + 0.5);
  if (f->serie && r.temporada > 0) snprintf(f->ep, sizeof f->ep, "T%d E%d", r.temporada, r.episodio);
}
static int cpGeneros(const CatItem *it, char gen[3][64]) {   // sem "Filme" e "Série", em portugues
  const char *p = it->genero;
  int nG = 0;
  while (*p && nG < 3) {
    const char *q = p;
    char g[64];
    while (*q && *q != ',' && *q != '/' && strncmp(q, "\xc2\xb7", 2)) q++;
    int ini = 0, fim = (int)(q - p);
    while (ini < fim && p[ini] == ' ') ini++;
    while (fim > ini && p[fim - 1] == ' ') fim--;
    snprintf(g, sizeof g, "%.*s", fim - ini, p + ini);
    if (g[0] && strcasecmp(g, "Filme") && strcasecmp(g, "Série") && !cpTemTxt(g, "Programa de TV")) {
      const char *pt = desc_genero_pt(g);
      snprintf(gen[nG++], 64, "%s", pt && pt[0] ? pt : g);
    }
    p = *q ? q + (*q == ',' || *q == '/' ? 1 : 2) : q;
  }
  return nG;
}
static void cpFichaLer(CpFicha *f, const CatItem *it) {
  static const int FONTE[4] = { EX_IMDB, EX_TOMATOES, EX_METACRITIC, EX_TMDB };
  VtChave k;
  ExResumo ex;
  char dir[128] = "";
  int novo, tem, min, resta;
  guardarChave(&k, it);
  novo = !f->ok || memcmp(&k, &f->chave, sizeof k);
  if (novo) {
    static unsigned serie;
    memset(f, 0, sizeof *f);
    f->chave = k; f->ok = 1; f->serieN = ++serie; f->desde = cp.t; f->trailers = -1; f->ySin = -1.0f;
  } else if (cp.t - f->lidoEm < 0.15f) { f->salvo = vtItemSalvo(it); return; }
  f->lidoEm = cp.t;
  f->serie = !strcmp(it->tipo, "series");
  f->visto = vistoItem(it);
  f->salvo = vtItemSalvo(it);
  if (novo || f->progRev != prog_revisao()) { f->progRev = prog_revisao(); cpFichaProgresso(f, it); }
  tem = it->imdb[0] && extras_resumo_obter(it->imdb, &ex);
  if (!tem) memset(&ex, 0, sizeof ex);
  { int a = nv_ano_meta(it->meta); f->ano[0] = 0; if (a > 0 && a < 9999) snprintf(f->ano, sizeof f->ano, "%d", a); }
  min = f->serie ? 0 : ex.duracao > 0 ? ex.duracao : cpMinutos(it->meta);
  f->dur = min; f->durTxt[0] = f->fim[0] = 0;
  if (f->serie) {
    const char *p = strstr(it->meta, "\xc2\xb7");   // "2022 · 3 temporadas"
    if (p) { p += 2; while (*p == ' ') p++; snprintf(f->durTxt, sizeof f->durTxt, "%s", p); }
  } else if (min > 0) cpHoras(min, f->durTxt, sizeof f->durTxt);
  resta = f->prog > 0 ? f->resta : 0;
  if (f->prog > 0 && resta < 1 && min > 0) resta = min - min * f->prog / 100;
  { char h[24]; int mais = f->prog > 0 ? resta : min;
    if (resta > 0) { cpHoras(resta, h, sizeof h); snprintf(f->durTxt, sizeof f->durTxt, i18n("faltam %s"), h); }
    if (!f->serie && mais > 0) { hora_tela_t(h, sizeof h, time(NULL) + (time_t)mais * 60); snprintf(f->fim, sizeof f->fim, i18n("acaba %s"), h); } }
  snprintf(f->idade, sizeof f->idade, "%s", it->classificacao[0] ? it->classificacao : ex.cert);
  f->nG = cpGeneros(it, f->gen);
  for (int i = 0; i < 4; i++) {
    int v = ex.cru[FONTE[i]];
    if (i == 0 && v <= 0) v = cpNota(it);
    f->nota[i] = ajustes_nota_titulo(FONTE[i]) && v > 0 ? v : 0;
  }
  f->trailers = !strncmp(it->imdb, "tt", 2) ? extras_hero_trailer_ficha(it->imdb, dir, sizeof dir) : -1;
  f->pes[0] = f->pesRot[0] = f->foto[0] = 0;
  if (it->direcao[0]) snprintf(dir, sizeof dir, "%s", it->direcao);
  if (dir[0] && !listaDePessoa()) {
    char um[128];
    const char *foto;
    snprintf(um, sizeof um, "%s", dir);
    um[strcspn(um, ",")] = 0;
    snprintf(f->pesRot, sizeof f->pesRot, "%s", i18n(f->serie ? "Criação" : "Direção"));
    snprintf(f->pes, sizeof f->pes, "%s", dir);
    if (cp.t - f->desde > 0.4f) diretor_pedir(um);
    foto = diretor_foto(um);
    if (foto) snprintf(f->foto, sizeof f->foto, "%s", foto);
  } else if (it->nElenco > 0) {
    snprintf(f->pesRot, sizeof f->pesRot, "%s", i18n("Elenco"));
    snprintf(f->pes, sizeof f->pes, "%s%s%s", it->elenco[0].nome, it->nElenco > 1 ? ", " : "", it->nElenco > 1 ? it->elenco[1].nome : "");
  }
  f->onde[0] = f->ondeLogo[0] = 0;
  { OndeVer o;
    int n = it->imdb[0] ? ondever_n(it->imdb) : 0;
    for (int i = 0; i < n && !f->onde[0]; i++) if (ondever_item(it->imdb, i, &o) && !o.gratis) snprintf(f->onde, sizeof f->onde, "%s", o.nome);
    if (!f->onde[0]) snprintf(f->onde, sizeof f->onde, "%s", it->provNome);
    if (f->onde[0]) { const MarcaStream *m = marca_stream(f->onde); const char *l = m ? marca_stream_logo(m) : NULL;
                      if (l) snprintf(f->ondeLogo, sizeof f->ondeLogo, "%s", l); } }
  snprintf(f->sin, sizeof f->sin, "%s", it->sinopse[0] ? it->sinopse : ex.sinopse[0] ? ex.sinopse : ex.sinopseEn);
}
// O que falta na ficha so e pedido com o foco parado: passar pela lista nao faz rede.
static void cpFichaPedir(CpFicha *f, const CatItem *it) {
  const float parado = cp.t - f->desde;
  if (!f->ok || !it->imdb[0] || parado < 0.25f) return;
  extras_resumo_pedir(it->imdb, f->serie, !it->sinopse[0]);
  if (parado < 0.4f) return;
  ondever_pedir(it->imdb, f->serie, it->tmdb);
  if (!strncmp(it->imdb, "tt", 2)) extras_hero_trailer_pedir(it->imdb, f->serie, it->tmdb);
}
static int cpTemTrailer(const CpFicha *f) { return f->ok && f->trailers != 0; }
// Um dado que chega depois acende no lugar; o que ja estava com o titulo nao pisca.
static float cpChega(const CpFicha *f, int k, int tem) { return foco_vivo_k(f, (int)(f->serieN * 32u) + k, tem, 15.0f); }

static float cpDado(const char *icone, const char *txt, float x, float y, float tam, TxtEstilo est, unsigned tok, float h, float a) {
  if (!txt[0]) return x;
  cpIcone(icone, x, y + (h - U(tam)) * 0.5f, U(tam), NV_C_GLASS_FG_66, a);
  return x + U(tam + 8.0f) + cpTextoC(est, txt, tok, x + U(tam + 8.0f), y, h, 0.0f, a);
}
static unsigned cpCorIdade(const char *s) {   // as cores da classificacao indicativa
  int n = atoi(s);
  return n == 10 ? 0x2F9BD6FFu : n == 12 ? 0xF5C518FFu : n == 14 || n == 16 ? 0xF2A33AFFu : n >= 18 ? NV_C_HOME21_C_E5484D : 0u;
}
static void cpLinhaDados(const CpFicha *f, float x, float y, float h, float larg, TxtEstilo est, float vao, float a) {
  const float fimX = x + larg, ic = 20.0f;
  { // Linha cheia: os vaos cedem antes de a idade sair.
    const char *q[4] = { f->ano, f->ep, f->durTxt, f->ep[0] ? "" : f->fim };
    float soma = 0.0f;
    int nd = 0;
    for (int k = 0; k < 4; k++) if (q[k][0]) { soma += U(ic + 8.0f) + (float)txt_largura(est, q[k]); nd++; }
    if (f->idade[0]) { soma += fmaxf((float)txt_largura(TXT_VOD_17B, f->idade) + U(18.0f), h); nd++; }
    if (nd > 1) vao = fmaxf(U(10.0f), fminf(vao, (larg - soma) / (float)(nd - 1)));
  }
  if (f->ano[0]) x = cpDado("aj_calendar", f->ano, x, y, ic, est, NV_C_GLASS_FG_88, h, a) + vao;
  if (f->ep[0]) x = cpDado("aj_layers", f->ep, x, y, ic, est, NV_C_GLASS_FG_88, h, a) + vao;
  if (f->durTxt[0]) x = cpDado(f->serie && !f->prog ? "aj_layers" : f->serie ? "aj_flag" : "aj_timer", f->durTxt, x, y, ic, est, NV_C_GLASS_FG_88, h, a) + vao;
  if (f->fim[0] && !f->ep[0]) x = cpDado("aj_flag", f->fim, x, y, ic, est, NV_C_GLASS_FG_88, h, a) + vao;
  if (f->idade[0]) {
    const unsigned cor = cpCorIdade(f->idade);
    const float tw = (float)txt_largura(TXT_VOD_17B, f->idade), w = fmaxf(tw + U(18.0f), h), sel = cpChega(f, 0, 1);
    if (x + w <= fimX + 1.0f) {
      GfxRect r = { x, y, w, h };
      cpCaixa(r, U(7.0f), cor ? cor : NV_C_GLASS_CHIP, a * sel);
      cpTextoC(TXT_VOD_17B, f->idade, cor ? NV_C_PANEL : NV_C_GLASS_FG, x + (w - tw) * 0.5f, y, h, 0.0f, a * sel);
    }
  }
}
static void cpLinhaGeneros(const CpFicha *f, float x, float y, float larg, TxtEstilo est, float a) {
  const float fimX = x + larg;
  for (int i = 0; i < f->nG; i++) {
    const float w = U(28.0f) + (float)txt_largura(est, f->gen[i]);
    if (i && x + w > fimX) return;
    x = cpDado(cpIconeDe(f->gen[i]), f->gen[i], x, y, 20.0f, est, NV_C_GLASS_FG_88, U(24.0f), a) + U(22.0f);
  }
}
static int cpNNotas(const CpFicha *f) { int n = 0; for (int i = 0; i < 4; i++) n += f->nota[i] > 0; return n; }
static void cpNotas(const CpFicha *f, float x, float y, float w, float h, unsigned chip, float a) {
  static const int FONTE[4] = { EX_IMDB, EX_TOMATOES, EX_METACRITIC, EX_TMDB };
  static const float MW[4] = { 44, 26, 26, 34 }, MH[4] = { 22, 26, 26, 24 };
  for (int i = 0; i < 4; i++) {
    const float e = cpChega(f, 1 + i, f->nota[i] > 0);
    const char *marca = extras_caminho_marca(FONTE[i]);
    char t[24];
    GLuint tex;
    float tw, mx;
    if (f->nota[i] <= 0) continue;
    if (i == 0 || i == 3) badge_nota_texto(t, sizeof t, f->nota[i]);
    else snprintf(t, sizeof t, i == 1 ? "%d%%" : "%d", f->nota[i] / 10);
    cpCaixa((GfxRect){ x, y, w, h }, U(16.0f), chip, a * e);
    tw = (float)txt_largura(TXT_VOD_22B, t);
    mx = x + (w - U(MW[i] + 9.0f) - tw) * 0.5f;
    tex = marca && marca[0] ? tex_obter_larg(marca, U(MW[i])) : 0;
    if (tex) {
      const float ap = tex_aspecto(marca);
      float mw = U(MW[i]), mh = ap > 0.0f ? mw / ap : U(MH[i]);
      if (mh > U(MH[i])) { mh = U(MH[i]); mw = mh * ap; }
      gfx_logo((GfxRect){ mx + (U(MW[i]) - mw) * 0.5f, y + (h - mh) * 0.5f, mw, mh }, tex, a * e);
    }
    cpTextoC(TXT_VOD_22B, t, NV_C_GLASS_FG, mx + U(MW[i] + 9.0f), y, h, 0.0f, a * e);
    x += w + U(10.0f);
  }
}
static void cpPessoa(const CpFicha *f, float x, float y, float larg, float a) {
  const float e = cpChega(f, 6, f->pes[0] != 0) * a, d = U(48.0f);
  if (!f->pes[0]) return;
  { GLuint t = f->foto[0] ? tex_obter_larg(f->foto, d) : 0;
    const float ft = cpChega(f, 7, t != 0);
    if (ft < 0.999f) {
      const int elenco = listaDePessoa() || !strcmp(f->pesRot, i18n("Elenco"));
      cpPilula((GfxRect){ x, y, d, d }, NV_C_GLASS_CHIP, e * (1.0f - ft));
      cpIcone(elenco ? "aj_users" : "aj_user", x + U(12.0f), y + U(12.0f), U(24.0f), NV_C_GLASS_FG_66, e * (1.0f - ft));
    }
    if (t) gfx_arte_cover((GfxRect){ x, y, d, d }, t, tex_aspecto(f->foto), d * 0.5f, 0, e * ft); }
  cpTexto(TXT_VOD_16M, f->pesRot, NV_C_GLASS_FG_66, x + U(60.0f), y + U(3.0f), 0.0f, e);
  cpTexto(TXT_VOD_20S, f->pes, NV_C_GLASS_FG, x + U(60.0f), y + U(23.0f), larg - U(60.0f), e);
}
// "Disponível em", com a borda direita em xd. Devolve a largura que tomou.
static float cpOnde(const CpFicha *f, float xd, float y, float a) {
  const float e = cpChega(f, 8, f->onde[0] != 0) * a;
  const char *rot = i18n("Disponível em");
  float w;
  GLuint t;
  if (!f->onde[0]) return 0.0f;
  w = fmaxf((float)txt_largura(TXT_VOD_16M, rot), U(104.0f));
  cpTexto(TXT_VOD_16M, rot, NV_C_GLASS_FG_66, xd - (float)txt_largura(TXT_VOD_16M, rot), y, 0.0f, e);
  t = f->ondeLogo[0] ? tex_obter_logo_larg(f->ondeLogo, U(84.0f)) : 0;
  if (t) {
    const float ap = tex_aspecto(f->ondeLogo);
    float mw = U(84.0f), mh = ap > 0.0f ? mw / ap : U(14.0f);
    if (mh > U(16.0f)) { mh = U(16.0f); mw = mh * ap; }
    GfxRect p = { xd - U(104.0f), y + U(22.0f), U(104.0f), U(24.0f) };
    gfx_cor(p, 6.0f / 24.0f, 1.0f, 1.0f, 1.0f, e);
    if (tex_luminancia(f->ondeLogo) > 200) { gfx_tex_aspect_atual = 0.0f;
      gfx_rect((GfxRect){ p.x + (p.w - mw) * 0.5f, p.y + (p.h - mh) * 0.5f, mw, mh }, t, GFX_MARCA, 0, 0, 0, 0.0f, GFX_TOK_RGB(NV_C_BG_NEUTRAL), e); }
    else gfx_logo((GfxRect){ p.x + (p.w - mw) * 0.5f, p.y + (p.h - mh) * 0.5f, mw, mh }, t, e);
  } else {
    TxtLinha l = txt_linha_corta_bruta(TXT_VOD_18S, f->onde, 255, 255, 255, 255, U(180.0f));
    txt_desenhar_tom(l, xd - (float)l.w, y + U(23.0f), GFX_TOK_RGB(NV_C_GLASS_FG), e);
    w = fmaxf(w, (float)l.w);
  }
  return w;
}
static const char *cpRotuloPlay(const CpFicha *f) {
  return i18n(f->visto ? "Ver de novo" : f->prog > 0 ? "Continuar" : "Reproduzir");
}
static const char *cpIconeAcao(const CpFicha *f, int k) {
  return k == CP_PLAY ? (f->visto ? "aj_rotate-ccw" : "aj_play") : k == CP_TRAILER ? "aj_clapperboard" :
         k == CP_SALVAR ? (f->salvo ? "aj_check" : "aj_plus") : "aj_info";
}
static void ponteiroCpAcao(int k, int b) {
  (void)b;
  if (!aberta || !cpAtivo()) return;
  if (cpV.on) { if (cpV.abre) panAcao = k; return; }
  if (cp.lat || nItens() < 1) return;
  tabFocus = 0; panAcaoFoco = 1; panAcao = k;
}
// O corpo do card, com a origem em (x, y): serve ao da direita e ao verso do
// cartaz. `g` sao as opacidades da cascata por grupo (NULL = tudo pronto).
static void cpFichaCorpo(CpFicha *f, const CatItem *it, int pos, int n, float x, float y, float a, const CpM *g, const int *sai, Uint32 agora) {
  const float X = x + U(40.0f), W = U(472.0f);
  float cy = 444.0f;
  char t[48];
#define CPG(k) (a * (g ? cp01(g[k].x) : 1.0f))
#define CPD(k) (g && !cpRed() ? U((1.0f - g[k].x) * (*sai ? -8.0f : 16.0f)) : 0.0f)
  if (n > 0) {
    snprintf(t, sizeof t, i18n("%d de %d"), pos + 1, n);
    const float tw = (float)txt_largura(TXT_VOD_18B, t);
    GfxRect r = { x + U(528.0f) - tw - U(40.0f), y + U(24.0f) + CPD(0), tw + U(40.0f), U(40.0f) };
    cpPilula(r, NV_C_GLASS_ISLAND, CPG(0));
    cpTextoC(TXT_VOD_18B, t, NV_C_GLASS_FG, r.x + U(20.0f), r.y, r.h, 0.0f, CPG(0));
  }
  vtB8DesenharPainelLogo((GfxRect){ X, y + U(336.0f) + CPD(1), U(400.0f), U(84.0f) }, it, CPG(1), agora);
  if (f->ano[0] || f->durTxt[0] || f->idade[0]) { cpLinhaDados(f, X, y + U(cy) + CPD(2), U(28.0f), W, TXT_VOD_20M, U(22.0f), CPG(2)); cy += 40.0f; }
  if (f->nG) { cpLinhaGeneros(f, X, y + U(cy) + CPD(3), W, TXT_VOD_20M, CPG(3)); cy += 40.0f; }
  if (cpNNotas(f)) { cpNotas(f, X, y + U(cy + 8.0f) + CPD(4), U(110.5f), U(60.0f), NV_C_GLASS_CHIP, CPG(4)); cy += 80.0f; }
  if (f->sin[0]) {
    const TxtEstilo est = sinopse_estilo(TXT_VOD_21R);
    const float ld = sinopse_entrelinha(est, U(28.98f)), e = cpChega(f, 9, 1);
    float al = cy + 8.0f;
    if (f->ySin < 0.0f || cpRed()) f->ySin = al;   // as notas chegaram: a sinopse desliza para a linha dela
    f->ySin = mov_mola_assenta(&f->ySinV, f->ySin, al, cpDt, 16.0f, 1.0f);
    int maxL = (int)(U(708.0f - al) / ld);
    txt_bloco_corta_bruto(est, f->sin, GFX_TOK_BYTES(NV_C_GLASS_FG), X, y + U(f->ySin) + CPD(5), W, ld,
                          GFX_TOK_A(NV_C_GLASS_FG_88) * CPG(5) * e, maxL > 3 ? 3 : maxL < 1 ? 1 : maxL);
  }
  { const float w = cpOnde(f, X + W, y + U(717.0f) + CPD(6), CPG(6));
    cpPessoa(f, X, y + U(716.0f) + CPD(6), W - (w > 0.0f ? w + U(16.0f) : 0.0f), CPG(6)); }
  if (f->prog > 0 && !f->visto) {
    GfxRect r = { X, y + U(776.0f) + CPD(7), W, U(4.0f) };
    gfx_cor(r, 0.5f, 1.0f, 1.0f, 1.0f, 0.2f * CPG(7));
    r.w *= f->prog / 100.0f;
    gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), CPG(7));
  }
}
// Os botoes do card da direita: um principal com nome e os redondos.
static void cpAcoes(const CpFicha *f, float x, float y, float a, int ativo) {
  const float tr = cp.btTr, H = U(64.0f), wp = U(anim_mistura(320.0f, 244.0f, tr));
  float bx = x;
  for (int k = 0; k < CP_ACOES; k++) {
    const float fo = foco_vivo(&panAcao, k, ativo && panAcaoFoco && panAcao == k), vis = k == CP_TRAILER ? tr : 1.0f;
    GfxRect b = { bx, y, k == CP_PLAY ? wp : H, H };
    if (vis < 0.01f) continue;
    if (ativo && !cp.lat) ponteiro_alvo(b.x, b.y, b.w, b.h, ponteiroCpAcao, NULL, k, 0);
    if (k == CP_PLAY) {
      const char *rot = cpRotuloPlay(f);
      const unsigned tk = cpTintaTok(NV_C_BG_NEUTRAL, fo);
      const float ic = U(24.0f), vao = U(12.0f), tw = fminf((float)txt_largura(TXT_VOD_24B, rot), b.w - ic - vao - U(24.0f));
      const float cx = b.x + (b.w - ic - vao - tw) * 0.5f;
      gfx_cor(b, NV_RAIO_PILL, 1.0f, 1.0f, 1.0f, fo < 0.995f ? a : 0.0f);
      cpAcento(b, 0.0f, a * fo);
      cpIcone(cpIconeAcao(f, k), cx, b.y + (H - ic) * 0.5f, ic, tk, a);
      cpTextoC(TXT_VOD_24B, rot, tk, cx + ic + vao, b.y, H, tw + 1.0f, a);
    } else {
      const float ic = U(26.0f);
      cpPilula(b, NV_C_GLASS_CHIP, a * vis * (1.0f - fo));
      cpAcento(b, 0.0f, a * vis * fo);
      cpIcone(cpIconeAcao(f, k), b.x + (H - ic) * 0.5f, b.y + (H - ic) * 0.5f, ic, cpTintaTok(NV_C_GLASS_FG, fo), a * vis);
    }
    bx += (b.w + U(12.0f)) * vis;
  }
}
// O pe da arte some no painel.
static void cpVeuCard(GfxRect arte, float raioPx, float a) {
  static const float pos[4] = { 0.0f, 0.36f, 0.74f, 0.97f };
  const unsigned base = NV_C_PANEL & ~0xFFu;
  const unsigned cor[4] = { base, base, base | (unsigned)(184.0f * a), base | (unsigned)(255.0f * a) };
  (void)raioPx;
  // Um pixel a mais em volta: a borda suavizada do degrade deixava um fio da arte.
  arte.x -= 1.0f; arte.w += 2.0f; arte.h += 1.5f;
  gfx_degrade(arte, 0.0f, 0, 4, pos, cor);
}
static void cpCardOssos(GfxRect r, float a) {   // o card enquanto a primeira pagina chega
  static const short O[][4] = {
    { 40, 336, 300, 64 }, { 40, 448, 380, 20 }, { 40, 488, 300, 20 }, { 40, 532, 110, 60 }, { 161, 532, 110, 60 }, { 281, 532, 110, 60 },
    { 402, 532, 110, 60 }, { 40, 618, 472, 16 }, { 40, 647, 440, 16 }, { 40, 676, 300, 16 }, { 40, 716, 48, 48 }, { 100, 721, 180, 16 },
    { 100, 745, 130, 16 }, { 40, 792, 244, 64 }, { 296, 792, 64, 64 }, { 372, 792, 64, 64 }, { 448, 792, 64, 64 } };
  cpRampa((GfxRect){ r.x, r.y, r.w, U(444.0f) }, U(28.0f), 0, vtCorAlfa(COR_BRANCO(0x0Fu), a), COR_BRANCO(0u));
  for (size_t i = 0; i < sizeof O / sizeof *O; i++) {
    const float h = U(O[i][3]);
    cpOsso((GfxRect){ r.x + U(O[i][0]), r.y + U(O[i][1]), U(O[i][2]), h }, O[i][3] == 60 ? U(16.0f) : h * 0.5f, a);
  }
}
static int cpCardVe(void) { return !cpSemCard(); }
static void cpCard(float a, int n, Uint32 agora) {
  GfxRect r = { U(cpCardX() + cpDirX()), U(CP_TOPO), U(CP_CARD_W), U(CP_CARD_H) }, arte = { r.x, r.y, r.w, U(444.0f) };
  const float raio = (float)NV_R_PANEL * cpE, ap = a * vtPanA;
  const CatItem *it;
  const int espera = !n && (desc_vertudo_carregando() || vtFonteACaminho());
  if (espera || (vtPanA > 0.01f && vtPanA < 0.99f)) {
    cpCaixa(r, raio, NV_C_PANEL, a);
    if (vtPanA < 0.99f) cpCardOssos(r, a * (1.0f - vtPanA) * cp.card.x);
  }
  if (!panB8.valido || vtPanA < 0.01f) return;
  vtPainelAmostra(agora, cpRed());
  it = &panB8.novoItem;
  cpCaixa(r, raio, NV_C_PANEL, ap);
  { const char *u = it->backdrop[0] ? it->backdrop : artePoster(it);
    if (!u[0]) {
      cpRampa(arte, raio, 0, vtCorAlfa(NV_C_SOLID_CHIP, ap), NV_C_PANEL & ~0xFFu);
      cpIcone("aj_clapperboard", r.x + U(228.0f), r.y + U(130.0f), U(96.0f), NV_C_GLASS_FG_32, ap);
    } }
  { GfxRecorteAnt ant = gfx_recorte_dentro(r.x, r.y, r.w, r.h);
    vtB8DesenharPainelArte(arte, it, ap, raio, agora);
    cpVeuCard(arte, raio, ap);
    gfx_recorte_voltar(ant); }
  if (cp.card.x < 0.01f) return;
  { const CatItem *ti = panB8.textoItem;
    const float at = ap * cp.card.x;
    if (!ti) return;
    cpFichaLer(&cpF, ti);
    if (mesmaChave(&panB8.novoChave, ti)) cpFichaPedir(&cpF, ti);
    cp.btTr = foco_vivo_k(&cp.btTr, 0, cpTemTrailer(&cpF), 18.0f);
    cpFichaCorpo(&cpF, ti, panB8.textoPos, n, r.x, r.y, at * panB8.amostra.alphaTexto, NULL, NULL, agora);
    cpAcoes(&cpF, r.x + U(40.0f), r.y + U(792.0f), at, 1); }
}

// ---- os cartazes ----------------------------------------------------------------------
static void cpSelo(GfxRect r, const CatItem *it, int i, float a) {
  if (celVisto[i] && ajustes_selo_visto()) {
    GfxRect d = { r.x + r.w - U(46.0f), r.y + U(14.0f), U(32.0f), U(32.0f) };
    cpPilula(d, NV_C_GLASS_FG, a);
    cpIcone("aj_check", d.x + U(7.0f), d.y + U(7.0f), U(18.0f), NV_C_BG_NEUTRAL, a);
  } else if (!celVisto[i] && it->progresso > 0 && it->progresso < 100) {
    const float m = fminf(U(16.0f), r.w * 0.08f);
    GfxRect b = { r.x + m, r.y + r.h - U(20.0f), r.w - 2.0f * m, U(5.0f) };
    gfx_cor(b, 0.5f, 1.0f, 1.0f, 1.0f, 0.34f * a);
    b.w *= it->progresso / 100.0f;
    gfx_cor(b, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), a);
  }
}
// A arte de um cartao com a chegada, a sombra e a luz do foco. `f` de 0 a 1.
static void cpArte(int i, const char *url, GfxRect r, float larg, float raioPx, float a, float f, Uint32 agora) {
  GLuint t = url[0] ? tex_obter_larg(url, larg) : 0;
  const float aa = revela_arte(&revArte[i], t != 0, agora), raio = raioPx / r.h;
  if (f > 0.01f && !gfx_efeitos_minimos()) {
    gfx_sombra_caixa(r, raioPx, 0.0f, U(30.0f), U(50.0f), vtCorAlfa(NV_C_BIBLIO_CONTACT, f * a * 0.88f));
    gfx_sombra_caixa(r, raioPx, 0.0f, 0.0f, U(44.0f), vtCorAlfa(COR_BRANCO(0x2Eu), f * a));
  }
  if (!t || aa < 0.999f) {
    float ic = 0.0f;
    gfx_cor(r, raio, GFX_TOK_RGB(NV_C_GLASS_SOLID), a);
    if (!t && !semArteEm[i]) semArteEm[i] = agora ? agora : 1u;
    if (!t) ic = !url[0] || tex_falhou(url) ? 1.0f : cp01(((float)(agora - semArteEm[i]) - 600.0f) / 160.0f);
    if (ic > 0.0f) cpIcone("aj_clapperboard", r.x + (r.w - U(44.0f)) * 0.5f, r.y + (r.h - U(44.0f)) * 0.5f, U(44.0f), NV_C_GLASS_FG_32, a * ic);
  }
  if (t) { semArteEm[i] = 0; gfx_arte_cover(r, t, tex_aspecto(url), raioPx, 0, a * aa); }
  if (f > 0.01f && !gfx_efeitos_minimos()) gfx_luz_canto(r, raio, r.w, 0.0f, fminf(r.w, r.h) * 1.3f, 1, 1, 1, 0.18f * f * a);
  if (f > 0.01f && cpRed()) {
    GfxRect an = { r.x - U(3.0f), r.y - U(3.0f), r.w + U(6.0f), r.h + U(6.0f) };
    gfx_anel(an, (raioPx + U(3.0f)) / an.h, U(3.0f), GFX_TOK_RGB(NV_C_GLASS_FG), 0.96f * f * a);
  }
}
static GfxRect cpCresce(GfxRect r, float dw, float f) {   // cresce dw pixels de largura em volta do centro
  float k;
  if (cpRed() || f <= 0.0001f) return r;
  k = 1.0f + U(dw) * f / r.w;
  return (GfxRect){ r.x - r.w * (k - 1.0f) * 0.5f, r.y - r.h * (k - 1.0f) * 0.5f, r.w * k, r.h * k };
}
// O nome sob o cartaz, do repouso ao foco sem reescrever a cada quadro.
static void cpNome(const char *s, float x, float y, float larg, float largF, float f, float a) {
  f = cp01(f);
  if (f < 0.995f) cpTexto(TXT_VOD_22M, s, NV_C_GLASS_FG_88, x, y, larg, a * (1.0f - f));
  if (f > 0.005f) cpTexto(TXT_VOD_22B, s, NV_C_GLASS_FG, x, y, largF, a * f);
}
static void cpNotaImdb(const CatItem *it, float x, float y, TxtEstilo est, float a) {
  const char *marca = extras_caminho_marca(EX_IMDB);
  const int n = ajustes_nota_titulo(EX_IMDB) ? cpNota(it) : 0;
  char t[16];
  GLuint tex;
  if (n <= 0) return;
  badge_nota_texto(t, sizeof t, n);
  tex = marca && marca[0] ? tex_obter_larg(marca, U(36.0f)) : 0;
  if (tex) gfx_logo((GfxRect){ x, y + U(3.0f), U(36.0f), U(18.0f) }, tex, a);
  cpTextoC(est, t, NV_C_GLASS_FG_88, x + U(44.0f), y, U(24.0f), 0.0f, a);
}
static void cpCartazGrade(int i, const CatItem *it, GfxRect r0, float a, float f, Uint32 agora) {
  GfxRect r = cpCresce(r0, 16.0f, f);
  cpArte(i, artePoster(it), r, r0.w, U(NV_R_TILE), a, f, agora);
  cpSelo(r, it, i, a);
  if (ranked && lay == VT_LAY_GRADE) {   // lista que ja vem numerada: o numero continua no cartaz
    char k[16];
    snprintf(k, sizeof k, "%d", it->ranking > 0 ? it->ranking : i + 1);
    cpTexto(TXT_RANK, k, NV_C_GLASS_FG, r.x + U(12.0f), r.y + r.h - U(66.0f), 0.0f, a);
  }
  cpNome(it->titulo, r.x, r.y + r.h + U(12.0f), r0.w, r0.w + U(16.0f), f, a);
}
static void cpCartazRanking(int i, const CatItem *it, GfxRect r0, float a, float f, Uint32 agora) {
  GfxRect r = cpCresce(r0, 16.0f, f);
  char k[16];
  TxtLinha l;
  float cr, cg, cb;
  snprintf(k, sizeof k, "%d", !cpPorNota() && it->ranking > 0 ? it->ranking : i + 1);
  l = txt_linha_bruta(TXT_CB_112B, k, 255, 255, 255, 255);
  cr = anim_mistura(GFX_TOK_R(NV_C_V3_FG3), GFX_TOK_R(NV_C_GLASS_FG), f); cg = anim_mistura(GFX_TOK_G(NV_C_V3_FG3), GFX_TOK_G(NV_C_GLASS_FG), f);
  cb = anim_mistura(GFX_TOK_B(NV_C_V3_FG3), GFX_TOK_B(NV_C_GLASS_FG), f);
  // O numero encosta no cartaz; a partir de 100 ele entra por baixo da arte.
  txt_desenhar_tom(l, fmaxf(r0.x - U(8.0f) - (float)l.w, r0.x - U(110.0f)), r0.y + r0.h - (float)l.h + U(28.0f), cr, cg, cb, a);
  cpArte(i, artePoster(it), r, r0.w, U(NV_R_TILE), a, f, agora);
  cpSelo(r, it, i, a);
  cpNome(it->titulo, r0.x, r0.y + r0.h + U(12.0f), r0.w, r0.w, f, a);   // nome e nota ficam no lugar
  cpNotaImdb(it, r0.x, r0.y + r0.h + U(43.0f), TXT_VOD_20S, a);
}
static void cpCartazSaga(int i, const CatItem *it, GfxRect r0, float a0, float f, int n, Uint32 agora) {
  const int visto = celVisto[i], prox = dirSeguinte < 0 ? n : dirSeguinte, depois = i > prox && !visto;
  const float a = a0, by = r0.y - U(45.0f);
  const float fim = celCol[i] == 2 || i + 1 >= n ? r0.x + r0.w : r0.x + r0.w + U(12.0f);
  GfxRect r = cpCresce(r0, 22.0f, f), b = { r0.x, by, U(32.0f), U(32.0f) };
  char k[16], ano[16];
  const int y = yearOf(it);
  snprintf(k, sizeof k, "%d", i + 1);
  snprintf(ano, sizeof ano, "%d", y);
  cpPilula(b, visto ? NV_C_GLASS_FG : NV_C_GLASS_CHIP, a);
  if (f > 0.01f && !visto) gfx_anel(b, 0.5f, U(2.0f), GFX_TOK_RGB(NV_C_GLASS_FG), a * f);
  { TxtLinha l = txt_linha_bruta(TXT_VOD_18B, k, 255, 255, 255, 255);
    const unsigned c = visto ? NV_C_BG_NEUTRAL : depois && f < 0.5f ? NV_C_GLASS_FG_66 : NV_C_GLASS_FG;
    txt_desenhar_tom(l, b.x + (b.w - (float)l.w) * 0.5f, b.y + (b.h - (float)l.h) * 0.5f, GFX_TOK_RGB(c), GFX_TOK_A(c) * a); }
  if (y != 9999) {
    if (f < 0.995f) cpTexto(TXT_VOD_20M, ano, depois ? NV_C_GLASS_FG_66 : NV_C_GLASS_FG_88, r0.x + U(44.0f), r0.y - U(41.0f), 0.0f, a * (1.0f - f));
    if (f > 0.005f) cpTexto(TXT_VOD_20B, ano, NV_C_GLASS_FG, r0.x + U(44.0f), r0.y - U(41.0f), 0.0f, a * f);
  }
  { GfxRect l = { r0.x + U(110.0f), r0.y - U(30.0f), fim - r0.x - U(110.0f), U(2.0f) };
    if (visto) cpCaixa(l, 0.0f, NV_C_GLASS_FG_66, a); else gfx_cor(l, 0.0f, 1, 1, 1, 0.2f * a); }
  cpArte(i, arteDeitada(it), r, r0.w, U(NV_R_TILE), a, f, agora);
  cpSelo(r, it, i, a);
  cpNome(it->titulo, r.x, r.y + r.h + U(10.0f), r0.w, r0.w + U(22.0f), f, a);
}
static void cpCartazLinha(int i, const CatItem *it, GfxRect r0, float a, float f, Uint32 agora) {
  const float x0 = r0.x - U(73.0f), cy = r0.y + r0.h * 0.5f, tx = x0 + U(436.0f);
  GfxRect r = cpCresce(r0, 22.0f, f);
  char ano[16], sub[200] = "";
  const int y = yearOf(it), min = cpMinutos(it->meta);
  const float d = U(anim_mistura(12.0f, 20.0f, cp01(f)));
  if (y != 9999) {
    snprintf(ano, sizeof ano, "%d", y);
    if (f < 0.995f) { TxtLinha l = txt_linha_bruta(TXT_VOD_26S, ano, 255, 255, 255, 255);
      txt_desenhar_tom(l, x0 - U(10.0f) - (float)l.w, cy - (float)l.h * 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG_66), GFX_TOK_A(NV_C_GLASS_FG_66) * a * (1.0f - f)); }
    if (f > 0.005f) { TxtLinha l = txt_linha_bruta(TXT_VOD_34B, ano, 255, 255, 255, 255);
      txt_desenhar_tom(l, x0 - U(10.0f) - (float)l.w, cy - (float)l.h * 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), a * f); }
  }
  { const float k = cp01(f);
    gfx_cor((GfxRect){ x0 + U(20.0f) - d * 0.5f, cy - d * 0.5f, d, d }, 0.5f, anim_mistura(GFX_TOK_R(NV_C_HOME21_C_8C919E), GFX_TOK_R(NV_C_GLASS_FG), k),
            anim_mistura(GFX_TOK_G(NV_C_HOME21_C_8C919E), GFX_TOK_G(NV_C_GLASS_FG), k), anim_mistura(GFX_TOK_B(NV_C_HOME21_C_8C919E), GFX_TOK_B(NV_C_GLASS_FG), k), a); }
  cpArte(i, arteDeitada(it), r, r0.w, U(NV_R_TILE), a, f, agora);
  cpSelo(r, it, i, a);
  { const float larg = U(cpX0() + cpLarg() + cpDirX()) - tx;
    if (f < 0.995f) cpTexto(TXT_VOD_30S, it->titulo, NV_C_GLASS_FG_88, tx, r0.y + U(38.0f), larg, a * (1.0f - f));
    if (f > 0.005f) cpTexto(TXT_VOD_30B, it->titulo, NV_C_GLASS_FG, tx, r0.y + U(38.0f), larg, a * f);
    if (min > 0) cpHoras(min, sub, sizeof sub);
    else { const char *p = strstr(it->meta, "\xc2\xb7");   // "2 temporadas"
      if (p) { p += 2; while (*p == ' ') p++; if (*p >= '0' && *p <= '9') snprintf(sub, sizeof sub, "%.*s", (int)strcspn(p, "\xc2"), p); } }
    { char gen[3][64];
      const int ng = cpGeneros(it, gen);
      for (int g = 0; g < ng; g++) { const size_t k = strlen(sub); snprintf(sub + k, sizeof sub - k, "%s%s", k ? " \xc2\xb7 " : "", gen[g]); } }
    cpTexto(TXT_VOD_21M, sub, NV_C_GLASS_FG_66, tx, r0.y + U(82.0f), larg, a); }
  cpNotaImdb(it, tx, r0.y + U(118.0f), TXT_VOD_21S, a);
}
static void cpPecaLogo(const CatItem *it, GfxRect r, int grande, float a) {
  static const float pos[2] = { 0.0f, 1.0f };
  const unsigned cor[2] = { NV_C_BG_NEUTRAL & ~0xFFu, vtCorAlfa(NV_C_BG_NEUTRAL, 0.78f * a) };
  const float mx = U(grande ? 32.0f : 22.0f), my = U(grande ? 30.0f : 20.0f), mw = fminf(r.w * 0.5f, U(380.0f)), mh = U(grande ? 84.0f : 58.0f);
  GLuint t = it->logo[0] ? tex_obter_logo_larg(it->logo, mw) : 0;
  const float ap = t ? tex_aspecto(it->logo) : 0.0f;
  gfx_degrade((GfxRect){ r.x, r.y + r.h * 0.38f, r.w, r.h * 0.62f }, U(NV_R_TILE), 0, 2, pos, cor);
  if (t && ap > 0.0f) {
    float w = mw, h = w / ap;
    if (h > mh) { h = mh; w = h * ap; }
    GfxRect l = { r.x + mx, r.y + r.h - my - h, w, h };
    if (tex_marca_escura(it->logo)) { gfx_tex_aspect_atual = 0.0f; gfx_rect(l, t, GFX_MARCA, 0, 0, 0, 0.0f, GFX_TOK_RGB(NV_C_GLASS_FG), a); }
    else gfx_logo(l, t, a);
  } else if (!it->logo[0] || tex_falhou(it->logo)) {
    TxtLinha l = txt_linha_corta_bruta(grande ? TXT_VOD_40B : TXT_VOD_24B, it->titulo, 255, 255, 255, 255, r.w - 2.0f * mx);
    txt_desenhar_tom(l, r.x + mx, r.y + r.h - my - (float)l.h, GFX_TOK_RGB(NV_C_GLASS_FG), a);
  }
}
static float cpMuralK(int i, float f) { return 1.0f + U(12.0f) * f / celW[i]; }
static void cpPecaMural(int i, const CatItem *it, GfxRect r0, float a, Uint32 agora, int sel) {
  // A peca salta um pouco e assenta: mola propria do Mural, por celula.
  static CpM m[VT_UI_MAX];
  static unsigned q[VT_UI_MAX];
  float f;
  if (anim_quadro_id - q[i] > 12u) m[i] = (CpM){ sel ? 1.0f : 0.0f, 0.0f };
  else if (q[i] != anim_quadro_id) cpMola(&m[i], sel ? 1.0f : 0.0f, 22.0f, sel ? 0.72f : 1.0f);
  q[i] = anim_quadro_id;
  f = m[i].x;
  { const float k = cpRed() ? 1.0f : cpMuralK(i, f) * (sel ? cp.toque.x : 1.0f);
    GfxRect r = { r0.x - r0.w * (k - 1.0f) * 0.5f, r0.y - r0.h * (k - 1.0f) * 0.5f - (cpRed() ? 0.0f : U(2.5f) * f), r0.w * k, r0.h * k };
    const int c = cpCartaz[i] || !it->backdrop[0];
    cpArte(i, c ? artePoster(it) : arteDeitada(it), r, r0.w, U(NV_R_TILE), a, cp01(f), agora);
    if (!c) cpPecaLogo(it, r, r0.w > U(700.0f), a);
    cpSelo(r, it, i, a); }
}

// ---- as exibicoes ------------------------------------------------------------------------
static int cpPtr(void) { return !cp.lat && !cpV.on; }
static void cpUma(int i, const CatItem *it, GfxRect r, float a, float f, int n, int sel, Uint32 agora) {
  switch (lay) {
    case VT_LAY_RANKING: cpCartazRanking(i, it, r, a, f, agora); break;
    case VT_LAY_SAGA:    cpCartazSaga(i, it, r, a, f, n, agora); break;
    case VT_LAY_LINHA:   cpCartazLinha(i, it, r, a, f, agora); break;
    case VT_LAY_MURAL:   cpPecaMural(i, it, r, a, agora, sel); break;
    default:             cpCartazGrade(i, it, r, a, f, agora);
  }
}
static void cpDecadas(float x0, float topo, float a, float corte) {
  int cols = 1;
  while (cols < celN && celLin[cols] == 0) cols++;
  for (int k = 0; k < decN; k++) {
    int i = (int)decY[k], fimI = i + decQtd[k];
    while (i < fimI && i < celN) {   // uma vez por linha em que a decada aparece
      int j = i;
      while (j + 1 < fimI && j + 1 < celN && celLin[j + 1] == celLin[i]) j++;
      const float y = topo + celY[i] - U(59.0f) - scrollY, x = x0 + celX[i], xf = x0 + celX[j] + celW[j];
      if (y < corte && y > -U(60.0f)) {
        char t[32], q[32];
        const float f = foco_vivo(decAno, i, !tabFocus && !panAcaoFoco && foco >= i && foco <= j);
        float px;
        if (decAno[k]) snprintf(t, sizeof t, i18n("Anos %d"), decAno[k]); else snprintf(t, sizeof t, "%s", i18n("Sem data"));
        snprintf(q, sizeof q, i18n(cpSeries() ? (decQtd[k] == 1 ? "%d série" : "%d séries") : decQtd[k] == 1 ? "%d filme" : "%d filmes"), decQtd[k]);
        px = x + cpTextoC(TXT_VOD_26B, t, NV_C_GLASS_FG_66, x, y, U(34.0f), 0.0f, a * (1.0f - f));
        if (f > 0.005f) cpTextoC(TXT_VOD_26B, t, NV_C_GLASS_FG, x, y, U(34.0f), 0.0f, a * f);
        if (j > i) px += U(14.0f) + cpTextoC(TXT_VOD_18M, q, NV_C_GLASS_FG_66, px + U(14.0f), y + U(1.0f), U(34.0f), 0.0f, a);
        px += U(18.0f);
        if (xf - px > U(12.0f)) gfx_cor((GfxRect){ px, y + U(16.0f), xf - px, U(2.0f) }, 0.0f, 1, 1, 1, anim_mistura(0.2f, 0.66f, f) * a);
      }
      i = j + 1;
    }
  }
}
static float cpFluxoEm(const float *t, float d) {   // d = distancia ao centro, 0..4
  int k = (int)d;
  if (k >= 4) return t[4];
  return anim_mistura(t[k], t[k + 1], d - (float)k);
}
static void cpFluxo(int n, float x0, float a, Uint32 agora) {
  static const float DX[5] = { 0, 253.5f, 357.5f, 451.5f, 520 }, W[5] = { 380, 333, 293, 257, 225 }, V[5] = { 0, .25f, .5f, .68f, 1 };
  const float p = fluxoPos < 0.0f ? (float)foco : fluxoPos, cx = x0 + U(cpLarg() * 0.5f), y0 = U(cpTopo());
  const int c = (int)floorf(p + 0.5f);
  CatItem it;
  for (int k = 4; k >= 0; k--)
    for (int s = 0; s < 2; s++) {
      const int i = s ? c + k : c - k;
      if (i < 0 || i >= n || (!k && s)) continue;
      const float d = (float)i - p, ad = fabsf(d);
      if (ad > 3.98f || !viewItem(i, &it)) continue;
      const float w = U(cpFluxoEm(W, ad)), h = w * 1.5f, some = ad > 3.0f ? 1.0f - (ad - 3.0f) : 1.0f, f = foco_vivo(celY, i, i == foco && !tabFocus && !panAcaoFoco);
      const float entra = ondaEm ? revela_entra(ondaEm, revela_onda_atraso(k, 0), agora) : 1.0f, ai = a * some * entra;
      GfxRect r = { cx + (d < 0 ? -1.0f : 1.0f) * U(cpFluxoEm(DX, ad)) - w * 0.5f, y0 + U(285.0f) - h * 0.5f + (1.0f - entra) * NV_ENTRA_DY, w, h };
      if (ai < 0.005f) continue;
      gfx_sombra_caixa(r, U(NV_R_TILE), 0.0f, U(10.0f), U(30.0f), vtCorAlfa(COR_PRETO(0xA6u), ai));
      cpArte(i, artePoster(&it), r, U(380.0f), U(NV_R_TILE), ai, f * cp01(1.0f - ad), agora);
      cpCaixa(r, U(NV_R_TILE), NV_C_BG_NEUTRAL, ai * cpFluxoEm(V, ad));
      if (ad < 1.0f) cpSelo(r, &it, i, ai * (1.0f - ad));
      if (cpPtr()) ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroCartaz, NULL, i, 0);
    }
  { const float ly = U(912.0f - 236.0f + cpTopo()), W2 = U(cpLarg());
    gfx_cor((GfxRect){ x0, ly, W2, U(2.0f) }, 0.0f, 1, 1, 1, 0.2f * a);
    for (int i = c - 5; i <= c + 5; i++) {
      const float d = (float)i - p, mx = cx + d * U(145.0f), b = cp01((U(580.0f) - fabsf(mx - cx)) / U(80.0f)), f = cp01(1.0f - fabsf(d)), D = U(anim_mistura(8.0f, 16.0f, f));
      char ano[16];
      TxtLinha l;
      if (i < 0 || i >= n || b <= 0.0f || !viewItem(i, &it)) continue;
      gfx_cor((GfxRect){ mx - D * 0.5f, ly + U(1.0f) - D * 0.5f, D, D }, 0.5f, anim_mistura(GFX_TOK_R(NV_C_HOME21_C_8C919E), 0.95f, f), anim_mistura(GFX_TOK_G(NV_C_HOME21_C_8C919E), 0.95f, f),
              anim_mistura(GFX_TOK_B(NV_C_HOME21_C_8C919E), 0.94f, f), a * b);
      if (yearOf(&it) != 9999) {
        snprintf(ano, sizeof ano, "%d", yearOf(&it));
        l = txt_linha_bruta(TXT_VOD_21M, ano, 255, 255, 255, 255);
        txt_desenhar_tom(l, mx - (float)l.w * 0.5f, ly + U(26.0f), GFX_TOK_RGB(NV_C_GLASS_FG_66), GFX_TOK_A(NV_C_GLASS_FG_66) * a * b * (1.0f - f));
        if (f > 0.01f) { l = txt_linha_bruta(TXT_VOD_28B, ano, 255, 255, 255, 255);
          txt_desenhar_tom(l, mx - (float)l.w * 0.5f, ly + U(22.0f), GFX_TOK_RGB(NV_C_GLASS_FG), a * b * f); }
      }
      if (f > 0.01f) { const float nf = cp01(f * 2.0f - 1.0f);   // um nome sai antes de o outro entrar
        l = txt_linha_corta_bruta(TXT_VOD_28B, it.titulo, 255, 255, 255, 255, U(900.0f));
        if (nf > 0.0f) txt_desenhar_tom(l, cx - (float)l.w * 0.5f, ly - U(86.0f), GFX_TOK_RGB(NV_C_GLASS_FG), a * nf); }
    } }
}
static void cpVitrineFundo(int n, float a, Uint32 agora) {
  const GfxRect tela = { 0.0f, 0.0f, NV_TELA_W, NV_TELA_H };
  if (n > 0 && panB8.valido) vtB8DesenharPainelArte(tela, &panB8.novoItem, a * vtPanA, 0.0f, agora);
  { static const float p1[2] = { 0, 1 }, p2[3] = { 0, .5f, 1 }, p3[4] = { 0, .42f, .8f, 1 };
    const unsigned b = NV_C_BG_NEUTRAL;
    const unsigned c1[2] = { vtCorAlfa(b, 0.65f * a), b & ~0xFFu }, c2[3] = { vtCorAlfa(b, 0.88f * a), vtCorAlfa(b, 0.65f * a), b & ~0xFFu };
    const unsigned c3[4] = { b & ~0xFFu, vtCorAlfa(b, 0.7f * a), vtCorAlfa(b, 0.95f * a), vtCorAlfa(b, a) };
    gfx_degrade((GfxRect){ 0, 0, NV_TELA_W, U(260.0f) }, 0.0f, 0, 2, p1, c1);
    gfx_degrade((GfxRect){ 0, 0, U(1150.0f + cpDirX()), NV_TELA_H }, 0.0f, 1, 3, p2, c2);
    gfx_degrade((GfxRect){ 0, U(430.0f), NV_TELA_W, NV_TELA_H - U(430.0f) }, 0.0f, 0, 4, p3, c3); }
}
static void cpVitrineFicha(int n, float x0, float a, Uint32 agora) {
  const CatItem *ti;
  const float dy = cpTopo() - 236.0f;   // sem fileira de listas o texto fica onde esta: a arte e a tela toda
  float at, y = 312.0f;
  (void)dy;
  if (!n || !panB8.valido || vtPanA < 0.01f) return;
  vtPainelAmostra(agora, cpRed());
  ti = panB8.textoItem;
  if (!ti) return;
  at = a * vtPanA * panB8.amostra.alphaTexto;
  cpFichaLer(&cpF, ti);
  if (mesmaChave(&panB8.novoChave, ti)) cpFichaPedir(&cpF, ti);
  vtB8DesenharPainelLogo((GfxRect){ x0, U(222.0f), U(400.0f), U(70.0f) }, ti, at, agora);
  if (cpF.ano[0] || cpF.durTxt[0] || cpF.idade[0]) { cpLinhaDados(&cpF, x0, U(y), U(30.0f), U(900.0f), TXT_VOD_22M, U(24.0f), at); y += 40.0f; }
  if (cpF.nG) { cpLinhaGeneros(&cpF, x0, U(y), U(900.0f), TXT_VOD_22M, at); y += 40.0f; }
  if (cpNNotas(&cpF)) { cpNotas(&cpF, x0, U(y + 10.0f), U(118.0f), U(56.0f), NV_C_GLASS_CHIP, at); y += 76.0f; }
  if (cpF.sin[0]) {
    const TxtEstilo est = sinopse_estilo(TXT_VOD_22R);
    const float al = y + 10.0f;
    if (cpF.ySin < 0.0f || cpRed()) cpF.ySin = al;
    cpF.ySin = mov_mola_assenta(&cpF.ySinV, cpF.ySin, al, cpDt, 16.0f, 1.0f);
    txt_bloco_corta_bruto(est, cpF.sin, GFX_TOK_BYTES(NV_C_GLASS_FG), x0, U(cpF.ySin), U(660.0f), sinopse_entrelinha(est, U(30.8f)), GFX_TOK_A(NV_C_GLASS_FG_88) * at, 2);
  }
  cpPessoa(&cpF, x0, U(566.0f), U(300.0f), at);
  cpOnde(&cpF, x0 + U(420.0f), U(566.0f), at);
  { char t[48];
    snprintf(t, sizeof t, i18n("%d de %d"), panB8.textoPos + 1, n);
    const float tw = (float)txt_largura(TXT_VOD_18B, t), w = fmaxf(tw + U(40.0f), U(128.0f)), al = a * vtPanA * (1.0f - cp01(cp.pag.x));
    GfxRect r = { NV_TELA_W - U(120.0f) - w, U(580.0f), w, U(40.0f) };
    cpPilula(r, NV_C_GLASS_ISLAND, al);
    cpTextoC(TXT_VOD_18B, t, NV_C_GLASS_FG, r.x + (w - tw) * 0.5f, r.y, r.h, 0.0f, al); }
}
// Enquanto a lista chega, a forma da exibicao em blocos que esmaecem.
static void cpEspera(float x0, float topo, float a) {
  static const float LG[5] = { 150, 120, 178, 110, 140 };
  const int guardaN = celN;
  int q = lay == VT_LAY_MURAL ? 15 : lay == VT_LAY_FLUXO ? 7 : lay == VT_LAY_LINHA ? 4 : lay == VT_LAY_RANKING ? 8 : lay == VT_LAY_SAGA ? 9 : lay == VT_LAY_VITRINE ? 8 : 10;
  if (nItens() > 0) return;
  if (lay != VT_LAY_VITRINE) gfx_recorte(0.0f, 0.0f, NV_TELA_W, U(CP_PE));
  if (lay == VT_LAY_MURAL) cpMuralMontar(15, 1);
  else for (int i = 0; i < q; i++) cpCelula(i, 0);
  for (int i = 0; i < q; i++) {
    const float o = lay == VT_LAY_MURAL ? 1.0f - 0.06f * i : lay == VT_LAY_LINHA ? 1.0f - 0.2f * i : 1.0f - 0.12f * (celCol[i] < 7 ? celCol[i] : 7);
    GfxRect r = { x0 + celX[i], topo + celY[i], celW[i], celH[i] };
    if (lay == VT_LAY_FLUXO) {
      static const float D[7] = { -451.5f, -357.5f, -253.5f, 0, 253.5f, 357.5f, 451.5f }, W[7] = { 257, 293, 333, 380, 333, 293, 257 };
      static const signed char O[7] = { 0, 6, 1, 5, 2, 4, 3 };
      const int k = O[i];
      r = (GfxRect){ x0 + U(cpLarg() * 0.5f + D[k] - W[k] * 0.5f), topo + U(285.0f - W[k] * 0.75f), U(W[k]), U(W[k] * 1.5f) };
      cpCaixa(r, U(NV_R_TILE), NV_C_BG_NEUTRAL, a);
      cpOsso(r, U(NV_R_TILE), a * (1.0f - 0.2f * fabsf((float)k - 3.0f)));
      continue;
    }
    cpOsso(r, U(NV_R_TILE), a * o);
    if (lay == VT_LAY_LINHA) { cpOsso((GfxRect){ x0 + U(436.0f), r.y + U(42.0f), U(300.0f), U(24.0f) }, U(12.0f), a * o);
                               cpOsso((GfxRect){ x0 + U(436.0f), r.y + U(84.0f), U(220.0f), U(18.0f) }, U(9.0f), a * o); }
    else if (lay != VT_LAY_MURAL) cpOsso((GfxRect){ r.x, r.y + r.h + U(17.0f), U(LG[i % 5]), U(18.0f) }, U(9.0f), a * o);
  }
  gfx_sem_recorte();
  celN = guardaN; celLay = -1;   // a tabela serviu de rascunho: a proxima lista monta a dela
}
static void cpExibicao(int n, float a, Uint32 agora) {
  const float x0 = U(cpX0() + cpDirX()), topo = U(cpTopo()), corte = U(CP_PE);
  const float corteTopo = scrollY > 0.5f ? topo - U(lay == VT_LAY_MURAL ? 20.0f : 32.0f) : 0.0f;
  const float corteW = cpSemCard() ? NV_TELA_W : U(cpCardX() - 20.0f + cpDirX());
  int lin0 = -1, nf = 0, idx[24], nv = cpNv(n);
  float pf[24], pa[24];
  GfxRect pr[24];
  CatItem it;
  gradePonteiroRevisao = gradeRevisao; gradePonteiroValido = 1;   // antes do Fluxo: os alvos dele sao os mesmos
  if (lay == VT_LAY_FLUXO) { cpFluxo(n, x0, a, agora); return; }
  if (lay != VT_LAY_VITRINE) gfx_recorte(0.0f, corteTopo, corteW, corte - corteTopo);
  if (lay == VT_LAY_LINHA && nv > 0) {   // a linha do tempo por baixo dos anos
    const float y0 = topo + celY[0] - scrollY, y1 = topo + celY[nv - 1] + celH[nv - 1] - scrollY;
    gfx_cor((GfxRect){ x0 + U(19.0f), fmaxf(y0, -U(40.0f)), U(2.0f), fminf(y1, corte) - fmaxf(y0, -U(40.0f)) }, 0.0f, 1, 1, 1, 0.2f * a);
  }
  if (lay == VT_LAY_DECADAS) cpDecadas(x0, topo, a, corte);
  for (int i = 0; i < nv; i++) {
    GfxRect r = { x0 + celX[i] - (lay == VT_LAY_VITRINE ? cp.vit.x : 0.0f), topo + celY[i] - scrollY, celW[i], celH[i] };
    const int sel = i == foco && !tabFocus && !panAcaoFoco && !cpV.on;
    float entra, ac, f;
    if (lay == VT_LAY_VITRINE) { if (r.x > NV_TELA_W + U(20.0f)) break; if (r.x + r.w < -U(20.0f)) continue; }
    else {
      if (r.y > corte + U(80.0f)) { if (lay == VT_LAY_MURAL) continue; break; }
      if (r.y + r.h + U(100.0f) < corteTopo) continue;
    }
    if (lin0 < 0) lin0 = celLin[i];
    entra = ondaEm ? revela_entra(ondaEm, revela_onda_atraso(celCol[i], celLin[i] - lin0), agora) : 1.0f;
    if (vtEsqueleto && entra < 1.0f) cpOsso(r, U(NV_R_TILE), a * (1.0f - entra));
    ac = a * entra;
    if (cpV.on && i == cpV.i && !cpRed()) continue;   // a peca esta no ar
    r.y += (1.0f - entra) * NV_ENTRA_DY;
    if (cpPtr()) ponteiro_alvo_faixa(r.x, r.y, r.w, r.h + (lay == VT_LAY_MURAL ? 0.0f : U(44.0f)), fmaxf(corteTopo, 0.0f), corte, ponteiroCartaz, NULL, i, 0);
    if (ac < 0.005f || !viewItem(i, &it)) continue;
    f = foco_vivo(celY, i, sel);
    if (vtSaiN < 24) {
      snprintf(vtSai[vtSaiN].url, sizeof vtSai[0].url, "%s", celW[i] > celH[i] ? arteDeitada(&it) : artePoster(&it));
      vtSai[vtSaiN++].r = r;
    }
    if ((sel || f > 0.01f) && nf < 24) { idx[nf] = i; pf[nf] = f; pa[nf] = ac; pr[nf++] = r; continue; }
    cpUma(i, &it, r, ac, f, n, 0, agora);
  }
  for (int passe = 0; passe < 2; passe++)   // quem tem foco por cima dos vizinhos
    for (int k = 0; k < nf; k++) {
      const int sel = idx[k] == foco && !tabFocus && !panAcaoFoco && !cpV.on;
      if (sel == passe && viewItem(idx[k], &it)) cpUma(idx[k], &it, pr[k], pa[k], pf[k], n, sel, agora);
    }
  if (lay != VT_LAY_VITRINE) {
    const float ini = U(lay == VT_LAY_MURAL ? 1000.0f : 972.0f);
    if (nv > 0 && (topo + celFim + (lay == VT_LAY_MURAL ? 0.0f : U(40.0f)) - scrollY > corte + 1.0f || !desc_vertudo_fim()))
      cpRampa((GfxRect){ 0.0f, ini, corteW, corte - ini }, 0.0f, 0, NV_C_BG_NEUTRAL & ~0xFFu, vtCorAlfa(NV_C_BG_NEUTRAL, a));
    if (corteTopo > 0.0f)
      cpRampa((GfxRect){ 0.0f, corteTopo, corteW, U(30.0f) }, 0.0f, 0, vtCorAlfa(NV_C_BG_NEUTRAL, a * cp01(scrollY / U(40.0f))), NV_C_BG_NEUTRAL & ~0xFFu);
    gfx_sem_recorte();
  }
}

// ---- cabecalho, listas e lateral -------------------------------------------------------------
static void ponteiroCpTopo(int topo, int seg) {
  if (!aberta || !cpAtivo() || !cpPtr()) return;
  tabFocus = 1; panAcaoFoco = 0; cp.topo = topo;
  if (topo == CP_TRILHO) cp.seg = seg;
}
static void ponteiroCpExib(int k, int b) { (void)b; if (exibAberta) { tabFocus = 1; cp.topo = CP_EXIB; exibCursor = k; } }
static void ponteiroCpAviso(int a, int b) { (void)a; (void)b; if (cpPtr()) { tabFocus = 0; panAcaoFoco = 0; } }
static float cpPilulaW(void) {
  char t[48];
  snprintf(t, sizeof t, i18n("%d listas"), cpNL());
  return U(43.0f) + (float)txt_largura(TXT_VOD_22S, t) + U(16.0f);
}
static float cpContaW(int i, int total) {
  char q[16];
  (void)i;
  if (total < 0) return 0.0f;
  snprintf(q, sizeof q, "%d", total);
  return U(10.0f) + (float)txt_largura(TXT_VOD_18M, q);
}
static float cpSegW(int i) { return U(44.0f) + (i == source ? cpL[i].w7 : cpL[i].w5) + cpContaW(i, cpL[i].total); }
static float cpSegX(int i) { float x = 0.0f; for (int k = 0; k < i; k++) x += cpSegW(k) + U(4.0f); return x; }
// Poucas listas: todas cabem, contando com a contagem que ainda vem, e a pilula sai.
static int cpCabem(void) {
  float x = U(4.0f);
  if (cpNL() > 12) return 0;
  for (int i = 0; i < cpNL(); i++) x += U(48.0f) + cpL[i].w7 + cpContaW(i, 88);
  return x <= U(cpLarg());
}
static GfxRect cpTrilhoRect(void) {
  const float x0 = U(cpX0()), p = cpCabem() ? 0.0f : cpPilulaW() + U(16.0f);
  const float w = cpCabem() ? cpSegX(cpNL()) + U(4.0f) : U(cpLarg()) - p;
  return (GfxRect){ x0 + p, U(CP_TOPO), w, U(56.0f) };
}
static float cpTrilhoAlvo(void) {
  const int i = cp.topo == CP_TRILHO && tabFocus == 1 ? cp.seg : cp.lat == CP_LAT_LISTAS ? cp.latFoco : source;
  const GfxRect t = cpTrilhoRect();
  const float max = cpSegX(cpNL()) + U(4.0f) - t.w, x = cpSegX(i), w = cpSegW(i);
  float r = cp.triRol.x;
  if (cpCabem() || max <= 0.0f) return 0.0f;
  if (x - r < U(40.0f)) r = x - U(60.0f);
  if (x + w - r > t.w - U(150.0f)) r = x + w - t.w + U(150.0f);
  return anim_clamp(r, 0.0f, max);
}
static int cpLinhaVe(int i) {   // a lista i aparece na lateral ou no trilho agora
  if (cp.lat == CP_LAT_LISTAS) { const float y = i * CP_LAT_PASSO - cp.latRol.x; return y > -CP_LAT_PASSO && y < 840.0f; }
  if (cpCabem()) return 1;
  { const GfxRect t = cpTrilhoRect(); const float x = cpSegX(i) - cp.triRol.x; return x + cpSegW(i) > 0.0f && x < t.w; }
}
static void cpTrilho(float a) {
  const GfxRect t = cpTrilhoRect();
  const int vit = lay == VT_LAY_VITRINE, cabem = cpCabem();
  const float max = cabem ? 0.0f : cpSegX(cpNL()) + U(4.0f) - t.w;
  float x = t.x + U(4.0f) - cp.triRol.x;
  GfxRecorteAnt ant;
  if (a < 0.01f) return;
  cpPilula(t, vit ? NV_C_GLASS_ISLAND : NV_C_GLASS_SEG, a);
  ant = gfx_recorte_dentro(t.x + U(2.0f), t.y - U(8.0f), t.w - U(4.0f), t.h + U(16.0f));
  for (int i = 0; i < cpNL(); i++) {
    const CpLista *l = &cpL[i];
    const float w = cpSegW(i), f = foco_vivo(&cp.seg, i, tabFocus == 1 && !focoFora && cp.topo == CP_TRILHO && cp.seg == i);
    GfxRect s = { x, t.y + U(4.0f), w, U(48.0f) };
    x += w + U(4.0f);
    if (s.x + s.w < t.x) continue;
    if (s.x > t.x + t.w) break;
    { const int sel = i == source;
      const float bd = cp01((s.x + s.w - t.x) / U(40.0f));
      char q[16];
      if (sel) cpPilula(s, NV_C_GLASS_SEG_ON, a * (1.0f - f) * bd);
      cpAcento(s, 0.0f, a * f * bd);
      if (cpPtr()) ponteiro_alvo(fmaxf(s.x, t.x), s.y, fminf(s.x + s.w, t.x + t.w) - fmaxf(s.x, t.x), s.h, ponteiroCpTopo, NULL, CP_TRILHO, i);
      cpTextoC(sel ? TXT_VOD_22B : TXT_VOD_22M, l->nome, cpTintaTok(sel ? NV_C_GLASS_FG : NV_C_GLASS_FG_66, f), s.x + U(22.0f), s.y, s.h, 0.0f, a * bd);
      if (l->total >= 0) {
        snprintf(q, sizeof q, "%d", l->total);
        cpTextoC(TXT_VOD_18M, q, cpTintaTok(sel ? NV_C_GLASS_FG_66 : NV_C_GLASS_FG_45, f), s.x + U(32.0f) + (sel ? l->w7 : l->w5), s.y + U(0.5f), s.h, 0.0f,
                 a * bd * foco_vivo_k(&cpL, i, 1, 15.0f) * anim_mistura(1.0f, 0.8f, f));
      } }
  }
  gfx_recorte_voltar(ant);
  if (max > 1.0f) {
    const float k = a * cp01((max - cp.triRol.x) / U(60.0f)), l = a * cp01(cp.triRol.x / U(60.0f));
    // A fusao tem a cor do trilho sobre o fundo, para a borda dele seguir inteira.
    const unsigned c = vit ? 0x14151900u : 0x16161700u;
    static const float pos[3] = { 0.0f, 0.8f, 1.0f };
    const unsigned d[3] = { c, c | (unsigned)(255.0f * k), c | (unsigned)(255.0f * k) }, e[3] = { c | (unsigned)(255.0f * l), c | (unsigned)(255.0f * l), c };
    static const float pe[3] = { 0.0f, 0.2f, 1.0f };
    if (k > 0.01f) gfx_degrade((GfxRect){ t.x + t.w - U(150.0f), t.y, U(150.0f), t.h }, U(28.0f), 1, 3, pos, d);
    if (l > 0.01f) gfx_degrade((GfxRect){ t.x, t.y, U(100.0f), t.h }, U(28.0f), 1, 3, pe, e);
    cpIcone("aj_chevron-right", t.x + t.w - U(38.0f), t.y + U(16.0f), U(24.0f), NV_C_GLASS_FG_66, k);
  }
}
static int cpLatN(void) { return cp.lat == CP_LAT_GENEROS ? cp.nGen : cpNL(); }
static float cpLatAlvo(int n) {
  const float y = cp.latFoco * CP_LAT_PASSO, max = n * CP_LAT_PASSO + 16.0f - 840.0f;
  float r = cp.latRol.x;
  if (y < r + CP_LAT_PASSO) r = y - CP_LAT_PASSO;
  if (y > r + 9.0f * CP_LAT_PASSO) r = y - 9.0f * CP_LAT_PASSO;
  return anim_clamp(r, 0.0f, fmaxf(0.0f, max));
}
static void ponteiroCpLinha(int i, int b) {
  (void)b;
  if (!cp.lat || i < 0 || i >= cpLatN() || i == cp.latFoco) return;
  cp.latFoco = i; cp.previa = 1; cp.previaEm = cp.t + 0.14f;
}
static int cpLatModo;   // o modo desenhado, que ainda vale enquanto ela fecha
static void cpLateral(float a) {
  const float abre = cp01(cp.alt.x), red = cpRed();
  const int gen = cpLatModo == CP_LAT_GENEROS, n = gen ? cp.nGen : cpNL(), pil = cpNL() && !cpCabem();
  const float pw = pil ? cpPilulaW() : U(220.0f), f = foco_vivo(&cp.topo, CP_PILULA, tabFocus == 1 && !focoFora && cp.topo == CP_PILULA);
  const float w = anim_mistura(pw, U(CP_LAT_W), cp.larg.x), h = anim_mistura(U(56.0f), U(CP_CARD_H), cp.alt.x), mat = cp01(cp.alt.x * 3.0f);
  const float k = red ? 1.0f : cp.toque.x;
  GfxRect r = { U(cpX0()), U(CP_TOPO), w, h };
  if (!pil && abre < 0.01f) return;
  if (!pil) a *= cp01(abre * 4.0f);
  if (k != 1.0f && abre < 0.05f && cp.topo == CP_PILULA) r = (GfxRect){ r.x + w * (1 - k) * 0.5f, r.y + h * (1 - k) * 0.5f, w * k, h * k };
  if (mat > 0.01f && !gfx_efeitos_minimos()) gfx_sombra_caixa(r, U(28.0f), 0.0f, U(16.0f), U(36.0f), vtCorAlfa(COR_PRETO(0x5Cu), a * mat));
  // Uma forma so: a pilula fica opaca por baixo e o material da lateral cobre.
  if (mat < 0.999f) {
    cpCaixa(r, U(28.0f), lay == VT_LAY_VITRINE ? NV_C_GLASS_ISLAND : NV_C_GLASS_SEG, a * (1.0f - f) * (1.0f - mat));
    cpAcento(r, U(28.0f), a * f * (1.0f - mat));
  }
  cpCaixa(r, U(28.0f), NV_C_GLASS_MODAL, a * mat);
  if (pil && cp.rot.x > 0.01f) {
    char t[48];
    const unsigned tk = cpTintaTok(NV_C_GLASS_FG, f * (1.0f - mat));
    const float ry = U(CP_TOPO) + (red ? 0.0f : U((1.0f - cp.rot.x) * -8.0f));
    snprintf(t, sizeof t, i18n("%d listas"), n > cpNL() || gen ? cpNL() : n);
    cpIcone("aj_list", r.x + U(16.0f), ry + U(18.5f), U(19.0f), tk, a * cp01(cp.rot.x));
    cpTextoC(TXT_VOD_22S, t, tk, r.x + U(43.0f), ry, U(56.0f), 0.0f, a * cp01(cp.rot.x));
    if (cpPtr()) ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroCpTopo, NULL, CP_PILULA, 0);
  }
  if (abre < 0.02f || n < 1) return;
  { GfxRecorteAnt ant = gfx_recorte_dentro(r.x, r.y, r.w, r.h);
    const int prim = (int)(cp.latRol.x / CP_LAT_PASSO);
    char t[24];
    float tw;
    const float ca = a * cp01(cp.latEntra[0]);
    tw = cpTextoC(TXT_VOD_22B, i18n(gen ? "Gêneros" : "Listas"), NV_C_GLASS_FG, r.x + U(32.0f), r.y + U(16.0f), U(36.0f), 0.0f, ca);
    snprintf(t, sizeof t, "%d", n);
    cpTextoC(TXT_VOD_18M, t, NV_C_GLASS_FG_66, r.x + U(42.0f) + tw, r.y + U(16.0f), U(36.0f), 0.0f, ca);
    gfx_recorte_dentro(r.x, r.y + U(50.0f), r.w, fmaxf(0.0f, r.h - U(50.0f)));
    for (int i = prim > 0 ? prim - 1 : 0; i < n && i < prim + 15; i++) {
      const int v = i - prim < 0 ? 0 : i - prim > 12 ? 12 : i - prim, at = i == cp.latAtual;
      const float o = cp.latEntra[v], fo = foco_vivo_k(&cp.latFoco, i + (gen ? 5000 : 0), cp.lat && i == cp.latFoco, 25.0f), al = a * cp01(o);
      const float y = r.y + U(56.0f + i * CP_LAT_PASSO - cp.latRol.x + cp.bateY.x) + (red ? 0.0f : U((1.0f - o) * (cp.lat ? 16.0f : -8.0f)));
      const float cy = red ? 1.0f : (0.965f + 0.035f * o) * (1.0f + 0.02f * fo);
      GfxRect l = { r.x + U(200.0f) - U(184.0f) * cy, y + U(34.0f) - U(34.0f) * cy, U(368.0f) * cy, U(68.0f) * cy };
      char sub[64] = "";
      const char *nome = gen ? vtGeneroRotuloDe(cp.gen[i]) : cpL[i].nome;
      const unsigned tk = fo > 0.5f || at ? NV_C_GLASS_FG : NV_C_GLASS_FG_88;
      if (al < 0.005f || y > r.y + r.h || y + U(70.0f) < r.y + U(50.0f)) continue;
      if (fo > 0.01f) {
        if (!gfx_efeitos_minimos()) gfx_sombra_caixa(l, U(NV_R_TILE), 0.0f, U(12.0f), U(28.0f), vtCorAlfa(COR_PRETO(0x88u), al * fo));
        focolinha_pintar(l, U(NV_R_TILE), al * fo);
      }
      if (cp.lat) ponteiro_alvo_faixa(l.x, l.y, l.w, l.h, r.y + U(50.0f), r.y + r.h, ponteiroCpLinha, NULL, i, 0);
      cpIcone(cpIconeDe(nome), l.x + U(16.0f), y + U(21.0f), U(26.0f), tk, al);
      if (gen) {
        cpTextoC(fo > 0.5f || at ? TXT_VOD_22B : TXT_VOD_22M, nome, tk, l.x + U(58.0f), y, U(68.0f), U(250.0f), al);
        if (at) cpIcone("aj_check", l.x + l.w - U(44.0f), y + U(23.0f), U(22.0f), tk, al);
        continue;
      }
      cpListaResumo(i, sub, sizeof sub);
      cpTexto(fo > 0.5f || at ? TXT_VOD_22B : TXT_VOD_22M, nome, tk, l.x + U(58.0f), y + U(9.5f), U(212.0f), al);
      if (at) cpIcone("aj_check", l.x + U(58.0f), y + U(41.0f), U(16.0f), NV_C_GLASS_FG_88, al);
      cpTexto(TXT_VOD_16M, sub, NV_C_GLASS_FG_66, l.x + U(at ? 80.0f : 58.0f), y + U(39.5f), U(190.0f), al);
      for (int c = CP_CAPAS - 1; c >= 0; c--) {
        static const float CX[3] = { 0, 22, 42 }, CY[3] = { 0, 2, 4.5f }, CW[3] = { 36, 33, 30 }, CH[3] = { 54, 50, 45 }, CA[3] = { 1, .8f, .55f };
        const char *u = cpL[i].capa[c];
        GLuint tx = u[0] ? tex_obter_larg(u, U(CW[c])) : 0;
        const float e = foco_vivo_k(cpL, i * 4 + c, tx != 0, 15.0f);
        if (tx) gfx_arte_cover((GfxRect){ l.x + U(282.0f + CX[c]), y + U(7.0f + CY[c]), U(CW[c]), U(CH[c]) }, tx, tex_aspecto(u), U(7.0f), 0, al * CA[c] * e);
      }
    }
    { const float max = n * CP_LAT_PASSO + 16.0f - 840.0f, fb = cp01((max - cp.latRol.x) / 90.0f), ft = cp01(cp.latRol.x / 46.0f);
      const unsigned m = 0x0D0E1100u;
      if (fb > 0.01f) cpRampa((GfxRect){ r.x, r.y + r.h - U(102.0f), r.w, U(102.0f) }, 0.0f, 0, m, m | (unsigned)(255.0f * fb * a));
      if (ft > 0.01f) cpRampa((GfxRect){ r.x, r.y + U(50.0f), r.w, U(46.0f) }, 0.0f, 0, m | (unsigned)(255.0f * ft * a), m); }
    gfx_recorte_voltar(ant); }
}
// A lista de um genero ou o nome da lista em previa, no lugar do trilho.
static void cpNomeAberto(float a, int n) {
  const float x = U(cpX0() + CP_LAT_ANDA), o = cp01(cp.nome.x);
  if (o < 0.01f) return;
  for (int s = 0; s < 2; s++) {
    const int id = s ? cp.nomeId : cp.nomeVelho;
    if (!s && cp.nomeVelho == cp.nomeId) continue;
    const float f = foco_vivo_k(&cp.nomeId, id, s, 18.0f);
    char q[96] = "", c[48];
    const char *nome = cpLatModo == CP_LAT_GENEROS ? (id >= 0 && id < cp.nGen ? vtGeneroRotuloDe(cp.gen[id]) : "") : id >= 0 && id < cpNL() ? cpL[id].nome : "";
    float w;
    if (f < 0.01f) continue;
    const float y = U(CP_TOPO) + (cpRed() ? 0.0f : U((1.0f - f) * (s ? 12.0f : -12.0f)));
    w = cpTextoC(TXT_VOD_28B, nome, NV_C_GLASS_FG, x, y, U(56.0f), U(600.0f), a * o * f);
    if (s && n > 0) {
      snprintf(q, sizeof q, i18n(n == 1 ? "%d título" : "%d títulos"), n);
      if (vcVistos > 0) { size_t k = strlen(q); snprintf(c, sizeof c, i18n(vcVistos == 1 ? "%d visto" : "%d vistos"), vcVistos); snprintf(q + k, sizeof q - k, " \xc2\xb7 %s", c); }
      cpTextoC(TXT_VOD_21R, q, NV_C_GLASS_FG_66, x + w + U(16.0f), y + U(1.0f), U(56.0f), 0.0f, a * o * f);
    }
  }
}
static void cpSeguir(float a, int n) {   // diretor com uma lista: o proximo que falta ver
  CatItem it;
  float x = U(cpX0());
  const char *m;
  if (dirSeguinte >= 0 && dirSeguinte < n && viewItem(dirSeguinte, &it)) {
    const float f = foco_vivo(&cp.topo, CP_SEGUIR, tabFocus == 1 && !focoFora && cp.topo == CP_SEGUIR);
    const char *rot = i18n("A seguir");
    const float rw = (float)txt_largura(TXT_VOD_22M, rot);
    TxtLinha l = txt_linha_corta_bruta(TXT_VOD_22B, it.titulo, 255, 255, 255, 255, U(420.0f));
    GfxRect r = { x, U(CP_TOPO), U(62.0f) + rw + (float)l.w + U(22.0f), U(56.0f) };
    const unsigned tk = cpTintaTok(NV_C_GLASS_FG, f);
    cpPilula(r, lay == VT_LAY_VITRINE ? NV_C_GLASS_ISLAND : NV_C_GLASS_SEG, a * (1.0f - f));
    cpAcento(r, 0.0f, a * f);
    if (cpPtr()) ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroCpTopo, NULL, CP_SEGUIR, 0);
    cpIcone("aj_play", x + U(22.0f), r.y + U(18.0f), U(20.0f), tk, a);
    cpTextoC(TXT_VOD_22M, rot, cpTintaTok(NV_C_GLASS_FG_66, f), x + U(52.0f), r.y, r.h, 0.0f, a);
    txt_desenhar_tom(l, x + U(62.0f) + rw, r.y + (r.h - (float)l.h) * 0.5f, GFX_TOK_RGB(tk), a);
    x = r.x + r.w + U(48.0f);
  }
  m = diretor_meta(collection->title);   // "Diretor · Nasceu em … · lugar": o cabecalho ja disse o papel
  { const char *q = m ? strstr(m, " \xc2\xb7 ") : NULL;
    if (q) cpTextoC(TXT_VOD_21R, q + 4, NV_C_GLASS_FG_66, x, U(CP_TOPO), U(56.0f), U(cpX0() + cpLarg()) - x, a * foco_vivo_k(&cp.seg, -7, 1, 15.0f)); }
}
static float cpExibX;   // onde comeca o bloco da direita, para o titulo parar antes
static void cpExib(float a) {
  const float xd = NV_TELA_W - U(CP_EXIB_DIR), y = U(33.0f), H = U(60.0f), ab = cp01(cp.exib.x), f = foco_vivo(&cp.topo, CP_EXIB, tabFocus == 1 && !focoFora && cp.topo == CP_EXIB);
  const char *nome = i18n(LAY_NOME[lay]);
  const float tw = (float)txt_largura(TXT_VOD_28B, nome), x = xd - tw - U(40.0f);
  cpExibX = x;
  if (ab < 0.99f) {
    const float al = a * (1.0f - ab);
    GfxRect r = { x - U(20.0f), y, tw + U(80.0f), H };
    // Em foco o bloco cresce para a esquerda: a direita e da ilha.
    r = (GfxRect){ x - U(18.0f) - U(12.0f) * f, y + U(2.0f), tw + U(40.0f) + U(30.0f) + U(12.0f) * f, U(56.0f) };
    const float dx = -U(12.0f) * f;
    cpAcento(r, 0.0f, al * f);
    cpIcone(cpIconeLay(lay), x + dx, y + U(16.0f), U(28.0f), cpTintaTok(NV_C_GLASS_FG, f), al);
    cpTextoC(TXT_VOD_28B, nome, cpTintaTok(NV_C_GLASS_FG, f), x + U(40.0f) + dx, y, H, 0.0f, al);
    if (cpPtr() && !exibAberta) ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroCpTopo, NULL, CP_EXIB, 0);
  }
  if (ab > 0.01f) {   // todas as exibicoes, em icones; a do foco diz o nome
    const int q = (int)sizeof LAY_CICLO;
    float w[sizeof LAY_CICLO], tot = U(8.0f), px;
    const float al = a * ab;
    for (int k = 0; k < q; k++) {
      const float fk = foco_vivo_k(&exibCursor, k, exibAberta && k == exibCursor, 18.0f);
      w[k] = U(56.0f) + fk * ((float)txt_largura(TXT_VOD_22B, i18n(LAY_NOME[LAY_CICLO[k]])) + U(22.0f));
      tot += w[k];
    }
    px = xd + U(12.0f) - tot;
    cpExibX = anim_mistura(cpExibX, px, ab);
    cpPilula((GfxRect){ px, y + U(2.0f), tot, U(56.0f) }, NV_C_GLASS_SOLID, al);
    px += U(4.0f);
    for (int k = 0; k < q; k++) {
      const float fk = foco_vivo_k(&exibCursor, k, exibAberta && k == exibCursor, 18.0f);
      GfxRect s = { px, y + U(6.0f), w[k], U(48.0f) };
      const int sel = LAY_CICLO[k] == lay;
      if (sel) cpPilula(s, NV_C_GLASS_SEG_ON, al * (1.0f - fk));
      cpAcento(s, 0.0f, al * fk);
      if (exibAberta) ponteiro_alvo(s.x, s.y, s.w, s.h, ponteiroCpExib, NULL, k, 0);
      cpIcone(cpIconeLay(LAY_CICLO[k]), s.x + U(16.0f), s.y + U(12.0f), U(24.0f), cpTintaTok(sel ? NV_C_GLASS_FG : NV_C_GLASS_FG_66, fk), al);
      cpTextoC(TXT_VOD_22B, i18n(LAY_NOME[LAY_CICLO[k]]), cpTintaTok(NV_C_GLASS_FG, 1.0f), s.x + U(50.0f), s.y, s.h, 0.0f, al * cp01((fk - 0.45f) / 0.4f));
      px += w[k];
    }
  } else if (genTem()) {   // o filtro de genero mora ao lado da exibicao
    const float fg = foco_vivo(&cp.topo, CP_GENERO, tabFocus == 1 && !focoFora && cp.topo == CP_GENERO);
    char g[96];
    snprintf(g, sizeof g, "%s", genSel == -1 || genEhTodos(genSel >= 0 ? genOps[genSel] : "x") ? i18n("Gêneros") : genRotulo());
    TxtLinha l = txt_linha_corta_bruta(TXT_VOD_22S, g, 255, 255, 255, 255, U(260.0f));
    GfxRect r = { cpExibX - U(40.0f) - U(74.0f) - (float)l.w, y + U(2.0f), U(74.0f) + (float)l.w, U(56.0f) };
    const unsigned tk = cpTintaTok(NV_C_GLASS_FG, fg);
    cpPilula(r, lay == VT_LAY_VITRINE ? NV_C_GLASS_ISLAND : NV_C_GLASS_SEG, a * (1.0f - fg));
    cpAcento(r, 0.0f, a * fg);
    if (cpPtr()) ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroCpTopo, NULL, CP_GENERO, 0);
    cpIcone("aj_list-filter", r.x + U(20.0f), r.y + U(17.0f), U(22.0f), tk, a);
    txt_desenhar_tom(l, r.x + U(52.0f), r.y + (r.h - (float)l.h) * 0.5f, GFX_TOK_RGB(tk), a);
    cpExibX = r.x;
  }
}
static int cpAviso(int n);
// Sem addon ou sem servico, e com uma lista so: nao ha o que exibir de outro jeito.
static int cpSemExib(int n) {
  const int av = cpNL() ? CP_AV_NADA : cpAviso(n);
  return av == CP_AV_ADDON || av == CP_AV_TMDB || av == CP_AV_SERVICO;
}
static void cpCabecalho(float a, int n) {
  const float y = U(33.0f), H = U(60.0f);
  float tx = U(88.0f), maxW;
  char sub[200] = "", c[64];
  TxtLinha s, t;
  if (cpSemExib(n)) cpExibX = NV_TELA_W - U(CP_EXIB_DIR); else cpExib(a);
  ponteiro_alvo(U(40.0f), y, U(44.0f), H, NULL, ponteiroVoltar, 0, 0);
  cpIcone("aj_chevron-left", U(48.0f), U(51.0f), U(24.0f), NV_C_GLASS_FG_66, a);
  if (listaDePessoa()) {
    const char *foto = diretor_foto(collection->title);
    GfxRect r = { U(88.0f), U(37.0f), U(52.0f), U(52.0f) };
    if (!foto || !foto[0]) foto = col_capa(collection);
    GLuint tex = foto && foto[0] ? tex_obter_larg(foto, r.w) : 0;
    const float e = foco_vivo_k(&cp.seg, -8, tex != 0, 15.0f);
    if (e < 0.999f) { cpPilula(r, NV_C_GLASS_CHIP, a * (1.0f - e)); cpIcone("aj_user", r.x + U(14.0f), r.y + U(14.0f), U(24.0f), NV_C_GLASS_FG_66, a * (1.0f - e)); }
    if (tex) gfx_arte_cover(r, tex, tex_aspecto(foto), r.w * 0.5f, 0, a * e);
    tx = U(156.0f);
    if (n > 0) {
      CatItem it;
      const int serie = viewItem(0, &it) && !strcmp(it.tipo, "series");
      snprintf(c, sizeof c, i18n(serie ? (n == 1 ? "%d série" : "%d séries") : n == 1 ? "%d filme" : "%d filmes"), n);
      snprintf(sub, sizeof sub, "%s \xc2\xb7 %s", i18n("Diretor"), c);
      if (vcVistos > 0) { size_t k = strlen(sub); snprintf(c, sizeof c, i18n(vcVistos == 1 ? "%d visto" : "%d vistos"), vcVistos); snprintf(sub + k, sizeof sub - k, " \xc2\xb7 %s", c); }
    }
  }
  if (!sub[0]) {
    if (!n && (desc_vertudo_carregando() || vtFonteACaminho())) snprintf(sub, sizeof sub, "%s", i18n("Carregando títulos…"));
    else if (cpSemExib(n)) snprintf(sub, sizeof sub, "%s", i18n(vtOrigemRotulo()));
    else {
      if (cpNL()) snprintf(c, sizeof c, i18n("%d listas"), cpNL());
      else snprintf(c, sizeof c, i18n(n == 1 ? "%d título" : "%d títulos"), n);
      snprintf(sub, sizeof sub, "%s \xc2\xb7 %s", i18n(vtOrigemRotulo()), c);
    }
  }
  s = txt_linha_corta_bruta(TXT_VOD_21R, sub, 255, 255, 255, 255, U(520.0f));
  maxW = cpExibX - tx - U(56.0f) - (float)s.w;
  if (maxW < U(200.0f)) maxW = fmaxf(U(120.0f), cpExibX - tx - U(40.0f));
  t = txt_linha_corta_bruta(TXT_VOD_40B, titulo, 255, 255, 255, 255, maxW);
  txt_desenhar_tom(t, tx, y + (H - (float)t.h) * 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), a);
  cabTt = (GfxRect){ tx, y + (H - (float)t.h) * 0.5f, (float)t.w, (float)t.h };
  { const float sx = tx + (float)t.w + U(16.0f), cabe = cpExibX - U(24.0f) - sx - (float)s.w, al = a * cp01(1.0f + cabe / U(40.0f));
    txt_desenhar_tom(s, sx, y + (H - (float)s.h) * 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG_66), GFX_TOK_A(NV_C_GLASS_FG_66) * al);
    cabEb = (GfxRect){ sx, y + (H - (float)s.h) * 0.5f, (float)s.w, (float)s.h }; }
}

// ---- estados -------------------------------------------------------------------------------------
static int cpAviso(int n) {
  if (n > 0) return CP_AV_NADA;
  if (semFonte) {
    const ColSource *s = fonteAtual();
    if (!strcmp(s->prov, "tmdb")) return CP_AV_TMDB;
    if (s->prov[0]) return CP_AV_SERVICO;
    if (vtFonteACaminho()) return CP_AV_NADA;
    return addons_identidade_estado(s->addonId) == ADD_IDENTIDADE_FALHOU ? CP_AV_ERRO : CP_AV_ADDON;
  }
  if (desc_vertudo_carregando()) return CP_AV_NADA;
  if (desc_vertudo_erro()) return CP_AV_ERRO;
  if (temMaisVistos()) return CP_AV_MAIS;
  return CP_AV_VAZIA;
}
static int cpAvisoBotao(int av) { return av && (av != CP_AV_VAZIA || cpNL()); }
static void cpLatAbrir(int modo);
static void cpAvisoOk(int av) {
  switch (av) {
    case CP_AV_VAZIA: if (cpNL()) cpLatAbrir(CP_LAT_LISTAS); break;
    case CP_AV_ERRO: if (semFonte) openSource(); else desc_vertudo_mais(); break;
    case CP_AV_ADDON: pedAddons = 1; break;
    case CP_AV_TMDB: pedAjustes = 1; break;
    case CP_AV_SERVICO: pedAjustes = strcmp(fonteAtual()->prov, "mdblist") ? 3 : 2; break;
    case CP_AV_MAIS: carregarMaisVistos(0, 0); break;
    default: break;
  }
}
static void cpAvisoDesenhar(int av, float a) {
  static const char *const IC[] = { "", "aj_inbox", "aj_cloud-off", "aj_puzzle", "aj_key", "aj_key", "aj_check-check" };
  static const char *const BI[] = { "", "aj_list", "aj_rotate-cw", "aj_puzzle", "aj_settings", "aj_settings", "aj_chevrons-down" };
  static const char *const BT[] = { "", "Ver outra lista", "Tentar de novo", "Abrir addons", "Abrir ajustes", "Abrir ajustes", "Carregar mais" };
  const char *lista = cpNL() && source < cpNL() ? cpL[source].nome : titulo;
  const float cx = NV_TELA_W * 0.5f + U(cpDirX() * 0.5f), y = U(cpNL() ? 430.0f : 380.0f);
  char t[300];
  const char *s = "";
  TxtLinha l;
  switch (av) {
    case CP_AV_VAZIA: snprintf(t, sizeof t, i18n("Nenhum título em %s"), lista); s = i18n("Quando a lista receber títulos, eles aparecem aqui."); break;
    case CP_AV_ERRO: snprintf(t, sizeof t, i18n("Não foi possível carregar %s"), lista);
      s = i18n(cpNL() ? "Confira a internet da TV e tente de novo. As outras listas continuam aqui." : "Confira a internet da TV e tente de novo."); break;
    case CP_AV_ADDON: snprintf(t, sizeof t, "%s", i18n("O addon desta coleção não está instalado")); s = i18n("Instale o addon nesta TV para ver os títulos."); break;
    case CP_AV_TMDB: snprintf(t, sizeof t, "%s", i18n("O TMDB não está configurado nesta TV")); s = i18n("Esta coleção usa o TMDB para buscar os títulos."); break;
    case CP_AV_SERVICO: snprintf(t, sizeof t, "%s", mensagemSemFonte(fonteAtual())); s = i18n("Esta coleção usa esse serviço para buscar os títulos."); break;
    case CP_AV_MAIS: snprintf(t, sizeof t, "%s", i18n("Você já viu os títulos que chegaram")); s = i18n("Os vistos estão ocultos. A lista ainda tem mais."); break;
    default: return;
  }
  cpPilula((GfxRect){ cx - U(52.0f), y, U(104.0f), U(104.0f) }, NV_C_GLASS_CHIP, a);
  cpIcone(IC[av], cx - U(22.0f), y + U(30.0f), U(44.0f), NV_C_GLASS_FG, a);
  l = txt_linha_corta_bruta(TXT_VOD_32B, t, 255, 255, 255, 255, U(1300.0f));
  txt_desenhar_tom(l, cx - (float)l.w * 0.5f, y + U(136.0f), GFX_TOK_RGB(NV_C_GLASS_FG), a);
  l = txt_linha_corta_bruta(TXT_VOD_22R, s, 255, 255, 255, 255, U(1300.0f));
  txt_desenhar_tom(l, cx - (float)l.w * 0.5f, y + U(187.0f), GFX_TOK_RGB(NV_C_GLASS_FG_66), GFX_TOK_A(NV_C_GLASS_FG_66) * a);
  if (cpAvisoBotao(av)) {
    const float f = foco_vivo(&cp.focoPend, av, !tabFocus && !cp.lat);
    l = txt_linha_bruta(TXT_VOD_24B, i18n(BT[av]), 255, 255, 255, 255);
    GfxRect b = { cx - ((float)l.w + U(96.0f)) * 0.5f, y + U(250.0f), (float)l.w + U(96.0f), U(64.0f) };
    const unsigned tk = cpTintaTok(NV_C_BG_NEUTRAL, f);
    gfx_cor(b, NV_RAIO_PILL, 1, 1, 1, f < 0.995f ? a : 0.0f);
    cpAcento(b, 0.0f, a * f);
    cpIcone(BI[av], b.x + U(30.0f), b.y + U(20.0f), U(24.0f), tk, a);
    txt_desenhar_tom(l, b.x + U(66.0f), b.y + (b.h - (float)l.h) * 0.5f, GFX_TOK_RGB(tk), a);
    if (cpPtr()) ponteiro_alvo(b.x, b.y, b.w, b.h, ponteiroCpAviso, NULL, 0, 0);
  }
}

// ---- a lateral abre e fecha -----------------------------------------------------------------------
static void cpLatAbrir(int modo) {
  int n;
  if (modo == CP_LAT_GENEROS) {
    cp.nGen = 0; cp.latAtual = 0;
    if (genTemCustom) cp.gen[cp.nGen++] = -2;
    if (!genObrigatorio) cp.gen[cp.nGen++] = -1;
    for (int i = 0; i < genN; i++) cp.gen[cp.nGen++] = i;
    for (int i = 0; i < cp.nGen; i++) if (cp.gen[i] == genSel) cp.latAtual = i;
  } else {
    cp.latAtual = source;
    cp.latGenTem = genAtivo;
    snprintf(cp.latGen, sizeof cp.latGen, "%s", genPedido());
  }
  cp.lat = cpLatModo = modo; n = cpLatN();
  if (n < 1) { cp.lat = CP_LAT_NAO; return; }
  cp.latEm = cp.t; cp.latFoco = cp.latAtual; cp.latVolta = foco; cp.previa = 0;
  cp.nomeId = cp.nomeVelho = cp.latAtual;
  cp.latRol.v = 0.0f; cp.latRol.x = anim_clamp((cp.latFoco - 4) * CP_LAT_PASSO, 0.0f, fmaxf(0.0f, n * CP_LAT_PASSO + 16.0f - 840.0f));
  memset(cp.latEntra, 0, sizeof cp.latEntra);
  tabFocus = 4; panAcaoFoco = 0; exibAberta = 0;
}
static void cpLatMostrar(int i) {   // a pagina passa a mostrar a linha i
  if (cp.nomeId == i) return;
  cp.nomeVelho = cp.nomeId; cp.nomeId = i;
  if (cp.lat == CP_LAT_GENEROS) genAplicar(cp.gen[i]);
  else { source = i; openSourceGenero(i == cp.latAtual && cp.latGenTem ? cp.latGen : NULL); }   // a de partida volta com o filtro dela
  tabFocus = 4;
}
static void cpLatFechar(int escolhe) {
  const int modo = cp.lat;
  cp.previa = 0;
  if (escolhe) { cpLatMostrar(cp.latFoco); cp.latAtual = cp.latFoco; }
  else if (cp.nomeId != cp.latAtual) { cpLatMostrar(cp.latAtual); cp.focoPend = cp.latVolta; }
  cp.lat = CP_LAT_NAO; cp.latSaiu = cp.t;
  cp.seg = source;
  tabFocus = escolhe ? 0 : 1;
  cp.topo = modo == CP_LAT_GENEROS ? CP_GENERO : cpCabem() ? CP_TRILHO : CP_PILULA;
}

// ---- o cartaz que vira -------------------------------------------------------------------------------
static void cpVirar(void) {
  CatItem it;
  if (cpV.on || lay != VT_LAY_MURAL || foco < 0 || foco >= cpMuralN || !viewItem(foco, &it)) return;
  memset(&cpV, 0, sizeof cpV);
  cpV.on = cpV.abre = 1; cpV.i = foco; cpV.item = it; cpV.em = cp.t; cpV.n = nItens(); cpV.rev = gradeRevisao;
  cpV.lado = U(cpX0()) + celX[foco] + celW[foco] * 0.5f < NV_TELA_W * 0.5f ? 1.0f : -1.0f;
  cpV.bw[0].x = 1.0f; cpV.toque.x = 1.0f;
  if (!cpRed()) cpV.a.x = 1.0f;
  cpFv.ok = 0;
  panAcao = CP_PLAY; panAcaoFoco = 0;
}
static void cpDesvirar(void) { if (cpV.on && cpV.abre) { cpV.abre = 0; cpV.saiu = cp.t; panAcao = CP_PLAY; } }
// A lista pode mudar com o card aberto (um visto que some, outra pagina que
// chega): a peca e procurada de novo pelo titulo, e o foco vai com ela. Se o
// titulo saiu da lista o card continua nele; so a vaga de volta e a antiga.
static void cpVirarAchar(int n, unsigned revisao) {
  VtChave chave;
  CatItem it;
  const int nv = cpNv(n);
  if (!cpV.on || cpV.rev == revisao) return;
  cpV.rev = revisao;
  guardarChave(&chave, &cpV.item);
  for (int k = -1; k < nv; k++) {   // primeiro onde ja estava
    const int i = k < 0 ? cpV.i : k;
    if (i >= nv || !viewItem(i, &it) || !mesmaChave(&chave, &it)) continue;
    cpV.i = i; cpV.item = it; cpV.n = n;
    if (cpV.abre) foco = i;
    return;
  }
  if (nv > 0 && cpV.i >= nv) cpV.i = nv - 1;
}
static void cpVirarPasso(void) {
  const float p = cp.t - cpV.em;
  if (!cpV.on) return;
  if (cpV.abre) cpMola(&cpV.z, 1.0f, 10.0f, 0.9f); else cpMola(&cpV.z, 0.0f, 20.0f, 1.0f);
  cpLuz(&cpV.a, cpRed() ? (float)cpV.abre : 1.0f, 30.0f);
  cpLuz(&cpV.rec, (float)cpV.abre, cpV.abre ? 13.0f : 26.0f);
  for (int k = 0; k < 8; k++) cpLuz(&cpV.grupo[k], cpV.abre && p >= cpDepois(210.0f + 34.0f * k), cpV.abre ? 15.0f : 30.0f);
  for (int k = 0; k < CP_ACOES; k++) {
    cpLuz(&cpV.bt[k], cpV.abre && p >= cpDepois(448.0f), cpV.abre ? 15.0f : 30.0f);
    cpMola(&cpV.bw[k], panAcao == k ? 1.0f : 0.0f, 18.0f, 0.9f);
  }
  cpMola(&cpV.bate, 0.0f, 20.0f, 0.86f);
  cpMola(&cpV.toque, 1.0f, 26.0f, 0.5f);
  if (!cpV.abre && (cpRed() ? cpV.a.x < 0.01f : cpV.z.x < 0.002f)) cpV.on = 0;
}
static void cpVerso(GfxRect r, float raio, float a, Uint32 agora) {
  const float s = r.h / U(CP_CARD_H);
  GfxRect arte = { r.x, r.y, r.w, r.h * 0.498f };
  const int sai = !cpV.abre;
  const CatItem *it = &cpV.item;
  const char *url = it->backdrop[0] ? it->backdrop : artePoster(it);
  GLuint t = url[0] ? tex_obter_hero(url) : 0;
  cpCaixa(r, raio, NV_C_PANEL, a);
  if (!t && url[0]) t = tex_obter_larg(url, celW[cpV.i]);
  if (t) gfx_arte_cover(arte, t, tex_aspecto(url), raio, 1, a);
  else if (!url[0]) cpRampa(arte, raio, 0, vtCorAlfa(NV_C_SOLID_CHIP, a), NV_C_PANEL & ~0xFFu);
  cpVeuCard(arte, raio, a);
  cpFichaLer(&cpFv, it);
  cpFichaPedir(&cpFv, it);
  // O texto nasce na medida do card e encolhe junto: nada se reescreve no giro.
  gfx_transformar(0.0f, 0.0f, s, r.x + (r.w - U(CP_CARD_W) * s) * 0.5f, r.y);
  cpFichaCorpo(&cpFv, it, cpV.i, cpV.n, 0.0f, 0.0f, a, cpV.grupo, &sai, agora);
  { const float tr = foco_vivo_k(&cpV.i, 0, cpTemTrailer(&cpFv), 18.0f);
    float bx = U(40.0f);
    static const char *const R[CP_ACOES] = { NULL, "Trailer", "Salvar", "Detalhes" };
    for (int k = 0; k < CP_ACOES; k++) {
      const float vis = k == CP_TRAILER ? tr : 1.0f, f = cp01(cpV.bw[k].x), o = a * cp01(cpV.bt[k].x) * vis;
      const char *rot = k == CP_PLAY ? cpRotuloPlay(&cpFv) : i18n(k == CP_SALVAR && cpFv.salvo ? "Salvo" : R[k]);
      const float w = U(64.0f + 180.0f * cpV.bw[k].x), H = U(64.0f), ic = U(26.0f), tw = fminf((float)txt_largura(TXT_VOD_24B, rot), U(180.0f));
      const float dy = cpRed() ? 0.0f : U((1.0f - cpV.bt[k].x) * (sai ? -8.0f : 16.0f)), q = panAcao == k && !cpRed() ? cpV.toque.x : 1.0f;
      GfxRect b = { bx + w * (1 - q) * 0.5f, U(792.0f) + dy + H * (1 - q) * 0.5f, w * q, H * q };
      const float lx = anim_mistura(U(19.0f), (w - ic - U(12.0f) - tw) * 0.5f, f);
      if (vis < 0.01f) continue;
      cpPilula(b, NV_C_GLASS_CHIP, o * (1.0f - f));
      gfx_cor(b, NV_RAIO_PILL, 1, 1, 1, o * f);
      cpIcone(cpIconeAcao(&cpFv, k), bx + lx, b.y + (b.h - ic) * 0.5f, ic, f > 0.5f ? NV_C_BG_NEUTRAL : NV_C_GLASS_FG, o);
      cpTextoC(TXT_VOD_24B, rot, f > 0.5f ? NV_C_BG_NEUTRAL : NV_C_GLASS_FG, bx + lx + ic + U(12.0f), b.y, b.h, U(181.0f), o * cp01((f - 0.45f) / 0.4f));
      bx += (w + U(12.0f)) * vis;
    } }
  gfx_sem_transformar();
  if (cpV.abre && cpV.z.x > 0.95f) {   // o ponteiro so vale com o card de frente
    float bx = r.x + U(40.0f);
    for (int k = 0; k < CP_ACOES; k++) {
      if (k == CP_TRAILER && !cpTemTrailer(&cpFv)) continue;
      const float w = U(64.0f + 180.0f * cpV.bw[k].x);
      ponteiro_alvo(bx, r.y + U(792.0f), w, U(64.0f), ponteiroCpAcao, NULL, k, 0);
      bx += w + U(12.0f);
    }
  }
}
static void cpVirarDesenhar(float a, Uint32 agora) {
  const int red = cpRed(), i = cpV.i;
  const float z = red ? 1.0f : cpV.z.x, k0 = cpMuralK(i, 1.0f), D = U(2200.0f);
  const GfxRect o = { U(cpX0() + cpDirX()) + celX[i], U(cpTopo()) + celY[i] - scrollY, celW[i], celH[i] };
  const GfxRect de = { o.x - o.w * (k0 - 1) * 0.5f, o.y - o.h * (k0 - 1) * 0.5f - U(2.5f), o.w * k0, o.h * k0 };
  const float ax = anim_clamp(o.x + o.w * 0.5f - U(CP_CARD_W * 0.5f), U(cpX0()), U(cpCardX()));
  const float se = red ? 0.0f : sinf((float)M_PI * cp01(z)), zoom = 1.0f / (1.0f - se * U(110.0f) / D);
  const float w = anim_mistura(de.w, U(CP_CARD_W), z), h = anim_mistura(de.h, U(CP_CARD_H), z);
  const float cx = anim_mistura(de.x, ax, z) + w * 0.5f + (red ? 0.0f : U(cpV.bate.x)), cy = anim_mistura(de.y, U(CP_TOPO), z) + h * 0.5f;
  const GfxRect r = { cx - w * zoom * 0.5f, cy - h * zoom * 0.5f, w * zoom, h * zoom };
  const float ang = (float)M_PI * z * cpV.lado, raio = U(anim_mistura(20.0f, 28.0f, cp01(z))) * zoom, al = a * cp01(cpV.a.x);
  const int atras = z > 0.5f;
  if (al < 0.005f) return;
  if (!red && z < 0.9995f) gfx_virar(atras ? ang - (float)M_PI * cpV.lado : ang, cx, cy, D);
  if (!gfx_efeitos_minimos()) gfx_sombra_caixa(r, raio, 0.0f, U(20.0f + 40.0f * se), U(50.0f + 50.0f * se), vtCorAlfa(COR_PRETO(0xFFu), (0.55f + 0.2f * se) * al));
  if (atras) cpVerso(r, raio, al, agora);
  else {
    const int c = cpCartaz[i] || !cpV.item.backdrop[0];
    const char *url = c ? artePoster(&cpV.item) : arteDeitada(&cpV.item);
    GLuint t = url[0] ? tex_obter_larg(url, celW[i]) : 0;
    cpCaixa(r, raio, NV_C_GLASS_SOLID, al);
    if (t) gfx_arte_cover(r, t, tex_aspecto(url), raio, 0, al);
    if (!c) cpPecaLogo(&cpV.item, r, celW[i] > U(700.0f), al);
    cpSelo(r, &cpV.item, i, al * (1.0f - cp01(z * 4.0f)));
  }
  if (se > 0.01f) gfx_cor(r, raio / r.h, 0, 0, 0, 0.55f * se * al);
  gfx_sem_virar();
}
// A pagina recua, escurece e perde o foco atras do card. A copia desfocada e
// tirada uma vez, no comeco do giro.
static int cpRecuoOpaco;
static void cpRecuo(float a) {
  const float r = cp01(cpV.rec.x);
  GLuint t;
  cpRecuoOpaco = 0;
  if (!cpV.on || r < 0.005f) { if (cpV.on && gfx_modal_blur_possivel()) (void)gfx_modal_blur_obter(); return; }
  t = gfx_modal_blur_possivel() ? gfx_modal_blur_manter() : 0;
  if (!t && gfx_modal_blur_possivel()) t = gfx_modal_blur_obter();   // uma arte nova derrubou a copia: a pagina acabou de ser desenhada
  if (!t || cpRed()) { gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f, GFX_TOK_RGB(NV_C_BG_NEUTRAL), 0.6f * r * a); return; }
  { const float k = 1.0f - 0.035f * r;
    gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f, GFX_TOK_RGB(NV_C_BG_NEUTRAL), r * a);
    gfx_mini_desenhar(&(GfxMini){ .tex = t, .w = gfx_modal_blur_w, .h = gfx_modal_blur_h },
                      (GfxRect){ NV_TELA_W * (1 - k) * 0.5f, NV_TELA_H * (1 - k) * 0.5f, NV_TELA_W * k, NV_TELA_H * k }, 0.0f, 0.4f * r * a);
    cpRecuoOpaco = r > 0.998f; }
}

// ---- entrada, passo e eventos ---------------------------------------------------------------------------
static void cpAbrir(void) {
  memset(&cp, 0, sizeof cp);
  memset(&cpV, 0, sizeof cpV);
  cpF.ok = cpFv.ok = 0;
  cpE = vtB8Esc();
  cp.card.x = cp.tri.x = cp.rot.x = cp.toque.x = 1.0f;
  cp.topo = CP_EXIB; cp.seg = source; cp.focoPend = -1;
  pedTrailer = -1; pedAddons = pedAjustes = 0;
  tabFocus = 0;
  cpListasPreparar();
  if (listaDePessoa()) diretor_pedir(collection->title);
}
static void cpFecharTudo(void) { cpListasSoltar(); cpV.on = 0; cp.lat = 0; }
static void cpTrocouExibicao(void) {   // a exibicao e outra: nada da anterior continua
  cpV.on = 0; cp.vit = (CpM){ 0 }; panAcaoFoco = 0; panAcao = 0; fluxoPos = -1.0f;
}
static void cpAperto(int gesto) { cp.pend = gesto; cp.pendEm = cp.t + cpDepois(130.0f); if (!cpRed()) { cp.toque.x = 0.93f; cp.toque.v = -0.6f; } }
static void cpTrailer(const CatItem *it) {
  int idx;
  if (!it->imdb[0]) return;
  vtLimparReproduzirPendente();
  if (!strncmp(it->imdb, "tmdb:", 5)) { pedirTituloTmdb(it, 1); return; }
  idx = cat_indice_por_imdb(it->imdb);
  if (idx < 0) idx = cat_acrescentar(it);
  if (idx >= 0) pedTrailer = idx;
}
static void cpAcao(int k) {
  CatItem it;
  // O card virado age no titulo que mostra, esteja ele ainda na lista ou nao.
  if (cpV.on && cpV.abre) it = cpV.item;
  else if (!viewItem(foco, &it)) return;
  if (k == CP_PLAY) reproduzirItem(&it);
  else if (k == CP_TRAILER) cpTrailer(&it);
  else if (k == CP_SALVAR) alternarSalvoItem(&it);
  else abrirItem(&it);
}
static void cpOk(void) { if (lay == VT_LAY_MURAL) cpAperto(CP_VIRA); else abrirFocado(); }
static int cpAceitaMenu(void) { return !cp.lat && !cpV.on && !cp.pend && foco < cpNv(nItens()); }
// O vizinho do Mural: o mais perto na direcao, com o desvio lateral pesando seis vezes.
static int cpVizinho(int n, int dx, int dy) {
  const float ax = celX[foco], ay = celY[foco], aw = celW[foco], ah = celH[foco];
  float melhor = 1e9f;
  int b = -1;
  for (int i = 0; i < n; i++) {
    const float x = celX[i], y = celY[i], w = celW[i], h = celH[i];
    float g, s, c, v;
    if (i == foco) continue;
    g = dx ? (dx > 0 ? x - (ax + aw) : ax - (x + w)) : (dy > 0 ? y - (ay + ah) : ay - (y + h));
    if (g < -1.0f) continue;
    s = dx ? fmaxf(0.0f, fmaxf(y - (ay + ah), ay - (y + h))) : fmaxf(0.0f, fmaxf(x - (ax + aw), ax - (x + w)));
    c = dx ? fabsf(y + h * 0.5f - ay - ah * 0.5f) : fabsf(x + w * 0.5f - ax - aw * 0.5f);
    v = g + s * 6.0f + (s > 0.0f ? U(4000.0f) : 0.0f) + c * 0.25f;
    if (v < melhor) { melhor = v; b = i; }
  }
  return b;
}
static void cpIrTopo(void) {
  tabFocus = 1; panAcaoFoco = 0;
  if (cpNL()) { cp.topo = CP_TRILHO; cp.seg = source; }
  else if (listaDePessoa() && dirSeguinte >= 0) cp.topo = CP_SEGUIR;
  else cp.topo = CP_EXIB;
}
static void cpIrRelogio(void) { if (ajustes_menu_topo()) pedMenu = 1; else pedRelogio = 1; }
static void cpTopoEvento(int k, int ok, int n) {
  const int temCorpo = n > 0 || cpAvisoBotao(cpAviso(n));
  if (exibAberta) {
    if (k == SDLK_RIGHT) { if (exibCursor + 1 < (int)sizeof LAY_CICLO) exibCursor++; return; }
    if (k == SDLK_LEFT) { if (exibCursor > 0) exibCursor--; return; }
    exibAberta = 0;
    if (ok) { const int antes = lay; escolherExibicao(LAY_CICLO[exibCursor]); if (lay != antes) cpTrocouExibicao(); return; }
  }
  switch (k) {
    case SDLK_LEFT:
      if (cp.topo == CP_TRILHO) { if (cp.seg > 0) cp.seg--; else if (!cpCabem()) cp.topo = CP_PILULA; else pedMenu = 1; }
      else if (cp.topo == CP_EXIB) { if (genTem()) cp.topo = CP_GENERO; }
      else if (cp.topo != CP_GENERO) pedMenu = 1;
      return;
    case SDLK_RIGHT:
      if (cp.topo == CP_PILULA) { cp.topo = CP_TRILHO; cp.seg = 0; }
      else if (cp.topo == CP_TRILHO) { if (cp.seg + 1 < cpNL()) cp.seg++; }
      else if (cp.topo == CP_GENERO) cp.topo = CP_EXIB;
      else if (cp.topo == CP_EXIB) pedRelogio = 1;
      return;
    case SDLK_UP:
      if (cp.topo == CP_EXIB || cp.topo == CP_GENERO) cpIrRelogio(); else cp.topo = CP_EXIB;
      return;
    case SDLK_DOWN:
      if (cp.topo == CP_EXIB || cp.topo == CP_GENERO) { cpIrTopo(); if (cp.topo != CP_EXIB) return; }
      if (temCorpo) tabFocus = 0;
      return;
    default: break;
  }
  if (!ok) return;
  if (cp.topo == CP_PILULA) cpAperto(CP_ABRE_LAT);
  else if (cp.topo == CP_GENERO) cpLatAbrir(CP_LAT_GENEROS);
  else if (cp.topo == CP_EXIB) abrirSeletor();
  else if (cp.topo == CP_SEGUIR) {
    CatItem it;
    // Se a marcacao de visto chegou depois da varredura, o OK recalcula uma
    // vez em vez de tocar outra vez o titulo concluido.
    if (dirSeguinte >= 0 && viewItem(dirSeguinte, &it) && vistoItem(&it)) cpContarVistosAgora(nItens());
    if (dirSeguinte >= 0 && viewItem(dirSeguinte, &it) && !vistoItem(&it)) reproduzirItem(&it);
  }
  else if (cp.seg != source) { source = cp.seg; openSource(); cpTrocouExibicao(); tabFocus = 0; }
  else if (desc_vertudo_erro() && !n) desc_vertudo_mais();
  else if (temCorpo) tabFocus = 0;
}
static void cpEvento(const SDL_Event *e, int n) {
  int k, ok, nv, antes = foco;
  switch (ctxhold_evento(&hold, e, celulaAceitaMenu())) {
    case CTXH_LONGO: if (!menuNoFocado()) abrirFocado(); return;
    case CTXH_CONSUMIDO: return;
    case CTXH_TOQUE: cpOk(); return;
    default: break;
  }
  if (e->type != SDL_KEYDOWN) return;
  k = e->key.keysym.sym;
  ok = (k == SDLK_RETURN || k == SDLK_KP_ENTER) && !e->key.repeat;
  if (cp.pend) return;
  nv = cpNv(n);
  if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE || e->key.keysym.scancode == NV_SCANCODE_BACK) {
    if (cpV.on) { cpDesvirar(); return; }
    if (cp.lat) { cpLatFechar(0); return; }
    if (exibAberta) { exibAberta = 0; return; }
    panAcaoFoco = 0; panAcao = 0;
    cpFecharTudo(); vitCancelar(); pastaFechar(); aberta = 0; vtLimparReproduzirPendente();
    return;
  }
  if (cpV.on && cpV.abre) {
    if (k == SDLK_LEFT || k == SDLK_RIGHT) {
      const int d = k == SDLK_RIGHT ? 1 : -1;
      int p = panAcao + d;
      if (p == CP_TRAILER && !cpTemTrailer(&cpFv)) p += d;
      if (p < 0 || p >= CP_ACOES) cpV.bate.v -= 190.0f * d; else panAcao = p;
    } else if (ok) { foco = cpV.i; if (!cpRed()) { cpV.toque.x = 0.93f; cpV.toque.v = -0.6f; } cpAcao(panAcao); }
    return;
  }
  if (cp.lat) {
    if (k == SDLK_UP || k == SDLK_DOWN) {
      const int p = cp.latFoco + (k == SDLK_DOWN ? 1 : -1);
      if (p < 0 || p >= cpLatN()) { if (!cpRed()) cp.bateY.v -= (k == SDLK_DOWN ? 190.0f : -190.0f); return; }
      cp.latFoco = p; cp.previa = 1; cp.previaEm = cp.t + 0.14f;
    } else if (ok) cpAperto(CP_FECHA_LAT);
    else if (k == SDLK_RIGHT) cpLatFechar(1);
    return;
  }
  if (tabFocus) { cpTopoEvento(k, ok, n); return; }
  if (panAcaoFoco) {
    if (n < 1) { panAcaoFoco = 0; return; }
    if (k == SDLK_LEFT) {
      int p = panAcao - 1;
      if (p == CP_TRAILER && !cpTemTrailer(&cpF)) p--;
      if (p < 0) panAcaoFoco = 0; else panAcao = p;
    } else if (k == SDLK_RIGHT) {
      int p = panAcao + 1;
      if (p == CP_TRAILER && !cpTemTrailer(&cpF)) p++;
      if (p < CP_ACOES) panAcao = p;
    } else if (k == SDLK_UP && lay == VT_LAY_FLUXO) panAcaoFoco = 0;
    else if (ok) cpAcao(panAcao);
    return;
  }
  if (nv < 1) {
    if (k == SDLK_UP) { if (cpSemExib(n)) cpIrRelogio(); else cpIrTopo(); }
    else if (k == SDLK_LEFT) pedMenu = 1;
    else if (ok) cpAvisoOk(cpAviso(n));
    return;
  }
  if (foco >= nv) foco = nv - 1;
  if (foco == nv - 1 && desc_vertudo_erro() && (k == SDLK_RIGHT || k == SDLK_DOWN)) { desc_vertudo_mais(); return; }
  if (lay == VT_LAY_MURAL) {
    const int dx = k == SDLK_RIGHT ? 1 : k == SDLK_LEFT ? -1 : 0, dy = k == SDLK_DOWN ? 1 : k == SDLK_UP ? -1 : 0;
    if (dx || dy) {
      const int v = cpVizinho(nv, dx, dy);
      if (v >= 0) foco = v;
      else if (dy < 0) cpIrTopo();
      else if (dx < 0) pedMenu = 1;
    }
  } else if (k == SDLK_RIGHT) {
    if (foco + 1 < nv && celLin[foco + 1] == celLin[foco]) foco++;
    else if (!cpSemCard()) { panAcaoFoco = 1; panAcao = CP_PLAY; }
  } else if (k == SDLK_LEFT) {
    if (foco > 0 && celLin[foco - 1] == celLin[foco]) foco--; else pedMenu = 1;
  } else if (k == SDLK_DOWN) {
    if (lay == VT_LAY_FLUXO) { panAcaoFoco = 1; panAcao = CP_PLAY; }
    else { const int v = vizinhoNaLinha(nv, celLin[foco] + 1); if (v >= 0) foco = v; }
  } else if (k == SDLK_UP) {
    const int v = vizinhoNaLinha(nv, celLin[foco] - 1);
    if (celLin[foco] > 0 && v >= 0) foco = v; else cpIrTopo();
  }
  if (foco != antes) { vtPainelInvalidarPedido(); lembrarFoco(); }
  if (!semFonte && vertudo_quer_mais(ordenaPorAno(), n, foco, 600, desc_vertudo_carregando(), desc_vertudo_fim(), desc_vertudo_erro())) desc_vertudo_mais();
}
static void cpRolar(int n) {
  const float topo = cpTopo();
  float alvo = 0.0f, maxY = topo + celFim / cpE + 56.0f - CP_PE, y, h;
  if (n > 0 && foco < celN && !tabFocus && lay != VT_LAY_FLUXO && lay != VT_LAY_VITRINE) {
    y = celY[foco] / cpE; h = celH[foco] / cpE;
    if (lay == VT_LAY_MURAL) {   // o Mural anda so o que precisa para a peca caber inteira
      const float jan = 1032.0f - topo;
      alvo = scrollY / cpE;
      maxY = celFim / cpE - jan;
      if (y < alvo + 14.0f) alvo = y - 14.0f;
      if (y + h > alvo + jan - 14.0f) alvo = y + h - jan + 14.0f;
      if (h > jan) alvo = y;
    } else if (celLin[foco] > 0)
      alvo = topo + y - (lay == VT_LAY_SAGA ? 360.0f : lay == VT_LAY_DECADAS ? 366.0f : lay == VT_LAY_LINHA ? 456.0f : 320.0f);
  } else if (n > 0 && tabFocus == 4) alvo = scrollY / cpE;
  alvo = anim_clamp(alvo, 0.0f, fmaxf(0.0f, maxY));
  scrollY = anim_mola2(&velY, scrollY, U(alvo), cpDt, NV_MOLA2_SCROLL);
  { const float max = n * 232.0f - 26.0f - (cpTelaW() - cpX0() - 120.0f);
    float x = lay == VT_LAY_VITRINE && n > 0 ? (foco - 4) * 232.0f : 0.0f;
    cp.vit.x = anim_mola2(&cp.vit.v, cp.vit.x, U(anim_clamp(x, 0.0f, fmaxf(0.0f, max))), cpDt, NV_MOLA2_SCROLL); }
}
static void cpAtualizar(float dt, Uint32 agora) {
  int n;
  cpE = vtB8Esc(); cpDt = dt; cp.t += dt;
  cpListasPreparar();
  n = atualizarGrade();
  if (tabFocus == 1 && cp.topo == CP_GENERO && !genTem()) cp.topo = CP_EXIB;
  if (tabFocus == 1 && cp.topo == CP_SEGUIR && dirSeguinte < 0 && n > 0) cp.topo = CP_EXIB;
  if (cp.seg >= cpNL()) cp.seg = 0;
  if (lay == VT_LAY_MURAL && n < 17 && !semFonte && vertudo_quer_mais(1, n, foco, VT_UI_MAX + 1, desc_vertudo_carregando(), desc_vertudo_fim(), desc_vertudo_erro()))
    desc_vertudo_mais();
  if (cp.focoPend >= 0 && n > cp.focoPend) { foco = cp.focoPend; cp.focoPend = -1; lembrarFoco(); }
  else if (cp.focoPend >= 0 && cpFim()) cp.focoPend = -1;
  cpListasPasso(n);
  if ((Sint32)(agora - vistosEm) > 1500) {
    // Listas grandes nao pagam uma varredura a cada 1,5 s, mas uma marca de
    // visto nova precisa mover o "A seguir". A revisao do catalogo sobe nessa
    // marca; sem checa-la, a colecao numero 201 em diante nunca atualizava.
    unsigned rev = cat_revisao_itens();
    if (n <= 200 || rev != vistosRev || n != vistosN) cpContarVistosAgora(n);
  }
  if (lay == VT_LAY_FLUXO && n > 0) fluxoPos = fluxoPos < 0.0f ? (float)foco : anim_mola(fluxoPos, (float)foco, dt, NV_MOLA_FOCO);
  if (cp.pend && cp.t >= cp.pendEm && !(cp.pend == CP_VIRA && cpV.on)) {
    const int g = cp.pend;
    cp.pend = CP_NADA;
    if (g == CP_ABRE_LAT) cpLatAbrir(CP_LAT_LISTAS);
    else if (g == CP_FECHA_LAT) { if (cp.lat) cpLatFechar(1); }
    else cpVirar();
  }
  if (cp.lat && cp.previa && cp.t >= cp.previaEm) { cp.previa = 0; cpLatMostrar(cp.latFoco); }
  { const float d = cp.t - cp.latEm, s = cp.t - cp.latSaiu;
    const int ab = cp.lat != 0, volta = !ab && s >= cpDepois(130.0f);
    if (ab) cpMola(&cp.pag, 1.0f, 16.0f, 0.86f); else if (s >= cpDepois(70.0f)) cpMola(&cp.pag, 0.0f, 16.0f, 0.86f);
    if (!ab || d >= cpDepois(40.0f)) cpMola(&cp.larg, ab, 16.0f, 0.84f);
    if (!ab || d >= cpDepois(70.0f)) cpMola(&cp.alt, ab, 16.0f, 0.86f);
    if (!ab || d >= cpDepois(130.0f)) cpLuz(&cp.nome, ab, ab ? 18.0f : 30.0f);
    if (ab) { cpLuz(&cp.tri, 0, 30); cpLuz(&cp.card, 0, 30); cpLuz(&cp.rot, 0, 30); }
    else if (volta) { cpLuz(&cp.tri, 1, 18); cpLuz(&cp.card, 1, 15); cpLuz(&cp.rot, 1, 18); }
    for (int v = 0; v < 13; v++) {
      CpM m = { cp.latEntra[v], 0.0f };
      const int on = ab && d >= cpDepois(130.0f + 34.0f * (v < 7 ? v : 7));
      if (cpRed()) m.x = vtRampa(m.x, on, (float)NV_MOTION_FADE_REDUCED_MS); else m.x = anim_mola(m.x, on, dt, on ? 12.0f : 26.0f);
      cp.latEntra[v] = m.x;
    }
    if (cp.lat) cpMola(&cp.latRol, cpLatAlvo(cpLatN()), 16.0f, 1.0f); }
  if (cpNL()) cp.triRol.x = anim_mola2(&cp.triRol.v, cp.triRol.x, cpTrilhoAlvo(), dt, NV_MOLA2_SCROLL);
  cpMola(&cp.bateY, 0.0f, 20.0f, 0.86f);
  cpMola(&cp.toque, 1.0f, 26.0f, 0.5f);
  if (exibAberta && !(tabFocus == 1 && cp.topo == CP_EXIB)) exibAberta = 0;
  cpLuz(&cp.exib, exibAberta, 18.0f);
  cpRolar(n);
  cpVirarPasso();
  vtPainelSincronizar(agora);
}
static void cpDesenhar(float a, Uint32 agora) {
  int n, av, espera;
  float x0;
  cpE = vtB8Esc();
  n = atualizarGrade();
  av = cpAviso(n); espera = cpNv(n) < 1 && !av;
  x0Atual = U(cpX0());
  if (ondaArmada && cpNv(n) > 0) { ondaEm = agora ? agora : 1u; ondaArmada = 0; }
  if (ondaEm && revela_onda_fim(ondaEm, agora)) { ondaEm = 0; vtEsqueleto = 0; }
  gfx_cor((GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, 0.0f, GFX_TOK_RGB(NV_C_BG_NEUTRAL), vtFundoOpac());
  vtPainelSincronizar(agora);
  vtB8TrocaPasso(n);
  if (n > 0) vtSaiN = 0;
  x0 = U(cpX0() + cpDirX());
  if (!(cpV.on && cpRecuoOpaco && gfx_modal_blur_possivel() && gfx_modal_blur_manter())) {
    if (lay == VT_LAY_VITRINE && !av) { cpVitrineFundo(n, a, agora); cpVitrineFicha(n, x0, a, agora); }
    if (espera) { cpEspera(x0, U(cpTopo()), a); vtB8Saindo(a); vtEsqueleto = 1; }
    else if (av) cpAvisoDesenhar(av, a);
    else cpExibicao(n, a, agora);
    if (cpNL()) { if (cp.tri.x > 0.01f) cpTrilho(a * cp01(cp.tri.x)); }
    else if (listaDePessoa()) cpSeguir(a * cp01(cp.tri.x), n);
    if (lay == VT_LAY_MURAL) cpLateral(a);
  }
  cpRecuo(a);
  if (cpCardVe() && !av) cpCard(a, n, agora);
  if (lay != VT_LAY_MURAL) cpLateral(a);
  cpNomeAberto(a, n);
  cpCabecalho(a, n);
  if (cpV.on) cpVirarDesenhar(a, agora);
}
