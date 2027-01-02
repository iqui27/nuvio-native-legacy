// SUBTITLE SELECTOR MODEL (src/legendasui.c): languages + origins filtered to
// the configured main/second languages, slot markers, None per slot, More
// options with real details only, focus by opaque identity across late
// arrivals (embedded discovery shifts indices, addon list replaced), second
// slot refusing embedded/ASS without touching the primary, independent
// offsets, and the AutoSync provider row (hidden when NULL).
#include "../src/legendasui.c"
#include "linguas.h"
#include "../src/legauto.c"

// Sem servico de traducao nesta bancada: as linhas de base nunca aparecem.
int ialegtrad_disponibilidade(void) { return IALEGTRAD_INDISPONIVEL; }
int ialegtrad_base_listar(const LegUiCand *f, int n, int *sai, int max) { (void)f; (void)n; (void)sai; (void)max; return 0; }

#include <assert.h>
static int tv;
int player_osd_novo(void) { return tv; }
int layout_modo_mobile(void) { return 0; }

// --- the world around the selector ------------------------------------------------
static VideoFaixa emb[8];
static int nEmb;
static Legenda add[LEG_MAX];
static int nAdd;
static uint64_t addVersao;
static char extId[24];
static int ativaEmb = -1;
static int escolhidaEmb = -99, escolhidasExt;
static char escolhidaExtUrl[600];
static char sec[128];
static int secEscolhas, secDesligar, secOffset;
static VideoLegendaEstilo estilo = { 120, 0, 0, 3, 1, 0, 0, 0, 0 };
static int caps = REDE_CAP_CORPO;
static int todas;
int ajustes_legendas_todas(void) { return todas; }
int ajustes_legenda_evitar_sdh(void) { return 0; }   // #743: desligado neste teste
int faixas_estilo_topo(void) { return 0; }

int video_n_legenda(void) { return nEmb; }
const VideoFaixa *video_legenda(int i) { return i >= 0 && i < nEmb ? &emb[i] : NULL; }
const char *player_id_canal(void) { return ""; }
// The real list bumps a counter on every change; the tests edit add[] in
// place, so the stub version is a fingerprint of what a copy would return
// (plus addVersao, bumped where the tests edit add[]).
static int copias;
int addons_legendas_busca_manual(int pedir) { (void)pedir; return 0; }
uint64_t addons_legendas_versao(void) {
  const unsigned char *b = (const unsigned char *)add;
  size_t k, n = (size_t)(nAdd > 0 ? nAdd : 0) * sizeof *add;
  uint64_t h = 2166136261u ^ (unsigned)nAdd ^ (addVersao << 32);
  for (k = 0; k < n; k++) h = (h ^ b[k]) * 16777619u;
  return h;
}
int addons_legendas_copiar(Legenda *d, int max, unsigned *g, int *p) {
  int i, n = nAdd < max ? nAdd : max;
  copias++;
  for (i = 0; i < n; i++) d[i] = add[i];
  if (g) *g = 1;
  if (p) *p = 1;
  return n;
}
const char *faixas_legenda_externa_id(void) { return extId; }
int faixas_legenda_ativa(void) { return ativaEmb; }
static int tempAtiva, manteveTemp;
int faixas_legenda_temporaria_ativa(void) { return tempAtiva; }
void faixas_legenda_temporaria_manter(void) { manteveTemp++; tempAtiva = 0; }
void faixas_escolher_embutida(int i) {
  escolhidaEmb = i; extId[0] = 0; ativaEmb = i;
}
void faixas_escolher_externa(const Legenda *l) {
  escolhidasExt++; snprintf(escolhidaExtUrl, sizeof escolhidaExtUrl, "%s", l->url);
  legendasui_id_addon(l, extId); ativaEmb = -1;
}
const char *faixas_legenda_marca(int i) { (void)i; return NULL; }
const char *i18n(const char *s) { return s; }
static const char *tocando = "https://h.invalid/Show.S01E01.WEB.mkv";
const char *video_url_atual(void) { return tocando; }
uint64_t legsync_hash_url(const char *u) { uint64_t h = 1469598103934665603ull; while (*u) h = (h ^ (unsigned char)*u++) * 1099511628211ull; return h; }
unsigned rede_pedido_capacidades(void) { return (unsigned)caps; }
VideoLegendaEstilo *player_leg_estilo(void) { return &estilo; }
void player_leg_estilo_mudou(void) {}
static Uint32 agoraMs = 1000;
Uint32 SDL_GetTicks(void) { return agoraMs; }
void plrui_decimal(char *s) { (void)s; }
// legenda2: record what the selector asks for (the loader has its own test).
void legenda2_reiniciar(void) { sec[0] = 0; secOffset = 0; }
unsigned legenda2_escolher(const char *id, const char *url, const char *i, const char *o) {
  (void)url; (void)i; (void)o; secEscolhas++; snprintf(sec, sizeof sec, "%s", id); return 1;
}
void legenda2_desligar(void) { secDesligar++; sec[0] = 0; }
Leg2Estado legenda2_estado(void) { return sec[0] ? LEG2_ATIVA : LEG2_NENHUMA; }
int legenda2_traduzida(void) { return 0; }
const char *legenda2_identidade(void) { return sec; }
int legenda2_offset_manual(void) { return secOffset; }
void legenda2_definir_offset_manual(int ms) { secOffset = ms; }

static void faixa(int i, int numero, const char *idioma, const char *rot, const char *codec, int letreiro) {
  memset(&emb[i], 0, sizeof emb[i]);
  emb[i].numero = numero; emb[i].letreiro = letreiro; emb[i].ordinalMkv = -1;
  snprintf(emb[i].idioma, sizeof emb[i].idioma, "%s", idioma);
  snprintf(emb[i].rotulo, sizeof emb[i].rotulo, "%s", rot);
  snprintf(emb[i].codec, sizeof emb[i].codec, "%s", codec);
}
static void addon(int i, const char *idioma, const char *prov, const char *arquivo, const char *url) {
  addVersao++;
  memset(&add[i], 0, sizeof add[i]);
  snprintf(add[i].idioma, sizeof add[i].idioma, "%s", idioma);
  snprintf(add[i].provedor, sizeof add[i].provedor, "%s", prov);
  snprintf(add[i].arquivo, sizeof add[i].arquivo, "%s", arquivo);
  snprintf(add[i].url, sizeof add[i].url, "%s", url);
  snprintf(add[i].rotulo, sizeof add[i].rotulo, "%s", idioma);
}

static int linhaDe(const char *chave) {
  int i;
  for (i = 0; i < nLinhasV; i++) if (!strcmp(linhas[i].chave, chave)) return i;
  return -1;
}
static int tecla(SDL_Keycode k) {
  SDL_Event e; memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN; e.key.keysym.sym = k;
  int r = legendasui_evento(&e);
  e.type = SDL_KEYUP; legendasui_evento(&e);
  return r;
}
// ctxmenu.c is not linked here: fixed island measures.
float ctx_menu_largura(const CtxLinha *l, int n) { (void)l; (void)n; return 420.0f; }
float ctx_menu_passo(void) { return 64.0f; }
float gfx_escala_ui(void) { return 1.0f; }
// Hold OK as the TV delivers it: separate KEYDOWNs (repeat=0), then the release.
static void segurar(void) {
  SDL_Event e = {0}; e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_RETURN;
  legendasui_evento(&e);
  agoraMs += 701; legendasui_evento(&e);
  e.type = SDL_KEYUP; legendasui_evento(&e);
}
static void focarChave(const char *k) {
  montarLinhas();
  assert(linhaDe(k) >= 0);
  focar(linhaDe(k));
}
static void subDe(const char *chave, char *sub, size_t n) {
  char nome[96]; const char *id, *ic; int at, ap;
  int i = linhaDe(chave);
  assert(i >= 0);
  textoLinha(&linhas[i], nome, sizeof nome, sub, n, &id, &ic, &at, &ap);
}

// AutoSync stand-in.
static int syncExec[2] = { -1, -1 };
static const char *syncEstado(int slot, void *u) { (void)u; return slot == 1 ? "Sincronizada (+1,2 s)" : "Pronta"; }
static int syncAcoes(int slot, const char **r, int max, void *u) {
  (void)slot; (void)u; (void)max;
  r[0] = "Sincronizar"; r[1] = "Desfazer"; r[2] = "Tentar outra referência";
  return 3;
}
static void syncRodar(int slot, int acao, void *u) { (void)u; syncExec[slot] = acao; }

static void conferirTodas(int pt, int en, int es, int fr) {
  int portugues = 0, ingles = 0, espanhol = 0, frances = 0;
  assert(ltvLigada() && ltv.modo == LTV_TODAS);
  assert(legendasui_total_todas() == pt + en + es + fr);
  for (int i = 0; i < ltv.n; i++) {
    if (ltv.l[i].tipo != LT_CAND) continue;
    const LegUiCand *c = &cand[ltv.l[i].i];
    if (ling_casa(c->idioma, "pt")) portugues++;
    else if (mesmoGrupo(c->idioma, "en")) ingles++;
    else if (mesmoGrupo(c->idioma, "es") && c->embutida) espanhol++;
    else if (mesmoGrupo(c->idioma, "fr") && !c->embutida) frances++;
    else assert(0);
  }
  assert(portugues == pt && ingles == en && espanhol == es && frances == fr);
}

static void testarIdiomasTv(void) {
  const LegUiCand *ativa;
  char id[24], outra[24];
  SDL_Event rep = {0};
  rep.type = SDL_KEYDOWN; rep.key.keysym.sym = SDLK_RETURN; rep.key.repeat = 1;
  tv = 1; ativaEmb = 2;   // espanhol em uso, embora Todas filtre a pt e en
  assert(legendasui_idiomas_tv(&ativa) == 3 && ativa && ativa->indice == 2);
  legendasui_abrir_idiomas(0);
  assert(ltvLigada() && ltv.modo == LTV_IDIOMAS && ltv.n == 4 && ltv.foco == 3);
  assert(!strcmp(ativa->id, ltv.id) && !strcmp(legendasui_tv_titulo(), "Legendas"));
  assert(legendasui_total_todas() == 5);   // a excecao vale so para o cartao
  assert(tecla(SDLK_RETURN) == LEGUI_FECHAR && escolhidaEmb == -99);
  legendasui_abrir_idiomas(-1);
  assert(ltv.foco == 2 && ltv.l[ltv.foco].n == 2);
  snprintf(id, sizeof id, "%s", ltv.id);
  tecla(SDLK_RIGHT);
  assert(strcmp(id, ltv.id) && ltv.foco == 2);
  agoraMs += 1700; legendasui_evento(&rep); ltvMontar();
  assert(ltvLigada() && ativaEmb == 2 && !escolhidasExt && escolhidaEmb == -99);
  assert(tecla(SDLK_AC_BACK) == LEGUI_FECHAR && ativaEmb == 2 && !escolhidasExt);
  legendasui_abrir_idiomas(0); tecla(SDLK_UP); tecla(SDLK_LEFT);
  snprintf(outra, sizeof outra, "%s", ltv.id);
  assert(strcmp(id, outra));
  faixa(3, 9, "en", "English", "S_TEXT/UTF8", 0); nEmb++;
  ltvMontar();
  assert(!strcmp(ltv.id, outra) && ltv.l[ltv.foco].n == 3);
  assert(tecla(SDLK_RETURN) == LEGUI_FECHAR && escolhidasExt == 1 && !strcmp(extId, outra));
  legendasui_abrir_idiomas(0);
  assert(ltv.foco == 2 && !strcmp(ltv.id, outra));
  tecla(SDLK_RIGHT); ltvMontar();
  assert(ltv.l[2].emUso && ltv.l[2].versao + 1 != ltv.l[2].emUso && !strcmp(extId, outra));
  tecla(SDLK_LEFT);
  assert(tecla(SDLK_KP_ENTER) == LEGUI_FECHAR && escolhidasExt == 1);
  legendasui_abrir_idiomas(0); tecla(SDLK_UP);
  assert(ltv.foco == 1 && ltv.l[1].n == 3 && cand[ltv.l[1].i].embutida);
  for (int j = 0; j < 3 && cand[ltv.l[1].i].embutida; j++) ltvPtVersao(1, 1);
  assert(!cand[ltv.l[1].i].embutida);
  addon(0, "pt", "OpenSubtitles", "Novo.srt", "https://h.invalid/novo");
  assert(tecla(SDLK_RETURN) == LEGUI_TRATADO && ltvLigada() && escolhidasExt == 1);
  assert(!strcmp(extId, outra) && escolhidaEmb == -99);
  tecla(SDLK_ESCAPE);
  legendasui_id_addon(&add[0], sec);
  legendasui_abrir_idiomas(0); tecla(SDLK_UP);
  assert(legenda2_estado() == LEG2_ATIVA && !secDesligar);
  assert(tecla(SDLK_RETURN) == LEGUI_FECHAR && escolhidaEmb == 0);
  assert(legenda2_estado() == LEG2_NENHUMA && secDesligar == 1);
  legendasui_abrir_idiomas(0); tecla(SDLK_UP);
  assert(!ltv.foco && tecla(SDLK_SPACE) == LEGUI_FECHAR && escolhidaEmb == -1);
  nEmb = nAdd = 0;
  assert(!legendasui_idiomas_tv(&ativa) && !ativa);
  legendasui_abrir_idiomas(0);
  assert(ltv.n == 1 && !ltv.foco && tecla(SDLK_BACKSPACE) == LEGUI_FECHAR);
  puts("legendasui_425: cartao OK");
}

int main(int argc, char **argv) {
  const char *caso = argc > 1 ? argv[1] : "lista";
  nEmb = 3; nAdd = 4;
  faixa(0, 3, "pt", "Português", "S_TEXT/UTF8", 0);
  faixa(1, 4, "pt", "Letreiros", "S_TEXT/ASS", 1);
  faixa(2, 5, "es", "Español", "S_TEXT/UTF8", 0);
  addon(0, "pt", "OpenSubtitles", "Show.S01E01.WEB.srt", "https://h.invalid/1");
  addon(1, "en", "OpenSubtitles", "Other.srt", "https://h.invalid/2");
  addon(2, "en", "OpenSubtitles", "Show.S01E01.WEB.srt", "https://h.invalid/3");
  addon(3, "fr", "SubDL", "Film.srt", "https://h.invalid/4");
  ling_local_legenda("pt"); ling_local_legenda2("en");
  if (!strcmp(caso, "cartao")) { testarIdiomasTv(); return 0; }
  if (!strcmp(caso, "todas")) {
    faixa(0, 3, "pob", "Português (BR)", "S_TEXT/UTF8", 0);
    addon(0, "pt-BR", "OpenSubtitles", "Show.S01E01.WEB.srt", "https://h.invalid/1");
    tv = 1;
    legendasui_abrir_todas();
    conferirTodas(3, 2, 0, 0);
    todas = 1;
    ltvMontar();
    conferirTodas(3, 2, 1, 1);
    todas = 0;
    ling_local_legenda("de"); ling_local_legenda2("");
    ltvMontar();
    conferirTodas(0, 0, 0, 0);
    assert(ltv.n == 1 && ltv.l[0].tipo == LT_NENHUMA);
    ling_local_legenda("*"); ling_local_legenda2("fr");
    ltvMontar();
    conferirTodas(0, 0, 0, 1);
    ling_local_legenda2("");
    ltvMontar();
    conferirTodas(3, 2, 1, 1);
    // A busca tem tres abas. Variantes de pt nao devem deslocar en.
    ling_local_legenda("pt"); ling_local_legenda2("en");
    addon(1, "pt", "OpenSubtitles", "Other.srt", "https://h.invalid/2");
    addon(3, "pt-PT", "SubDL", "Film.srt", "https://h.invalid/4");
    ltv.modo = LTV_BUSCA;
    ltvMontar();
    assert(ltv.nAba == 3 && mesmoGrupo(ltv.abas[0], "pt") && mesmoGrupo(ltv.abas[1], "en"));
    puts("legendasui_425: todas OK");
    return 0;
  }
  legendasui_abrir();
  // 06/11: Off + the pt GROUP + the en GROUP + All. OK on a group opens its
  // sources; picking happens there. Rows 2.. of a source list are the sources.
  if (!strcmp(caso, "lista")) {
    assert(nLinhasV == 10);
    assert(linhas[0].tipo == LR_NENHUMA && linhas[1].tipo == LR_IDIOMA && linhas[2].tipo == LR_IDIOMA &&
           linhas[3].tipo == LR_ATRASO && linhas[4].tipo == LR_SYNC &&
           linhas[5].tipo == LR_SEGUNDA && linhas[6].tipo == LR_BUSCAR &&
           linhas[7].tipo == LR_MAIS && linhas[8].tipo == LR_ESTILO &&
           linhas[9].tipo == LR_AUDIO);
    // 06/11: from Recommended the row decides the slot: no "Usar como",
    // only Delay above the sources (main language rows pick the main).
    focar(1); tecla(SDLK_RETURN);
    assert(ver && escolhidaEmb == -99 && nLinhasV == 1 + 3);            // pt: 2 embedded + 1 add-on
    assert(linhas[0].tipo == LR_ATRASO && linhaDe("v|alvo") < 0 && alvo == 0);
    assert(cand[linhas[1].cand].embutida && cand[linhas[1].cand].indice == 0);
    focar(1); tecla(SDLK_RETURN); assert(escolhidaEmb == 0 && ver);
    tecla(SDLK_ESCAPE); assert(!ver && foco == 1);
    // The Settings secondary language (en) is a MAIN row: it only orders lists.
    focar(2); tecla(SDLK_RETURN); assert(ver && alvo == 0 && nLinhasV == 1 + 2);   // en: two add-ons
    // The top source is the automatic pick (release name), listed once.
    assert(linhas[1].cand >= 0 && !strcmp(cand[linhas[1].cand].leg.url, add[2].url));
    focar(1); agoraMs += 1000; tecla(SDLK_RETURN);
    assert(escolhidasExt == 1 && !strcmp(escolhidaExtUrl, add[2].url));
    tecla(SDLK_ESCAPE); assert(!ver);
  } else if (!strcmp(caso, "direita")) {
    // Right goes to the Style tab, never to the actions menu.
    // Left on row 0 stays in the list (no jump to Style tab).
    focar(0); assert(tecla(SDLK_LEFT) == LEGUI_TRATADO);
    focar(1); assert(tecla(SDLK_RIGHT) == LEGUI_ESTILO && !menu);
    focar(0); assert(tecla(SDLK_RIGHT) == LEGUI_ESTILO && !menu);
    // Holding OK on a language opens its sources, never a menu.
    focar(2); segurar(); assert(!menu && ver);
    // Hold OK on a source opens the dropdown instead.
    focar(1); segurar(); assert(menu);
    tecla(SDLK_DOWN); tecla(SDLK_RETURN);
    assert(secEscolhas == 1 && escolhidaEmb == -99 && escolhidasExt == 0);
  } else if (!strcmp(caso, "segurar")) {
    SDL_Event e = {0}; e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_RETURN;
    focar(2); tecla(SDLK_RETURN); assert(ver);
    focar(1); legendasui_evento(&e);
    assert(escolhidaEmb == -99 && escolhidasExt == 0 && !menu);
    agoraMs += 701; legendasui_evento(&e); // TV repeat=0
    e.type = SDL_KEYUP; legendasui_evento(&e);
    assert(menu);
    {   // dropdown anchored BELOW the focused row, inside the panel's column
      GfxRect c = { 1000, 100, 800, 700 }, m = menuGeo(c);
      float linhaFim = c.y + LU_PAD_Y + LU_TIT_H + 14.0f + (foco - rolagem) * (LU_LN_H + LU_LN_VAO) + LU_LN_H;
      assert(m.y >= linhaFim && m.x >= c.x && m.x + m.w <= c.x + c.w);
    }
    tecla(SDLK_DOWN); tecla(SDLK_RETURN);
    assert(secEscolhas == 1 && escolhidaEmb == -99);
  } else if (!strcmp(caso, "voltar")) {
    // Back closes the dropdown first, then the source list, then the panel.
    focar(2); tecla(SDLK_RETURN); assert(ver);
    focar(1); segurar(); assert(menu);
    assert(tecla(SDLK_ESCAPE) == LEGUI_TRATADO && !menu && aberto && ver);
    assert(tecla(SDLK_ESCAPE) == LEGUI_TRATADO && !ver && aberto);
    assert(tecla(SDLK_ESCAPE) == LEGUI_FECHAR && !aberto);
  } else if (!strcmp(caso, "atraso")) {
    alvo = 0; mudarAtraso(15000); assert(estilo.atrasoMs == 15000);
    mudarAtraso(90000); assert(estilo.atrasoMs == 60000);
    mudarAtraso(-150000); assert(estilo.atrasoMs == -60000);
    alvo = 1; mudarAtraso(15000); assert(secOffset == 15000);
    mudarAtraso(90000); assert(secOffset == 60000);
    mudarAtraso(-150000); assert(secOffset == -60000);
  }
  if (!strcmp(caso, "ponteiro")) {
    // Same row-hover, chevron and menu activation callbacks registered for Magic Remote.
    ponteiroLinha(2, 0); assert(foco == 2);
    ponteiroMenuAbrir(2, 0); assert(!menu);              // a language row has no menu
    tecla(SDLK_RETURN); assert(ver);
    ponteiroLinha(2, 0); ponteiroMenuAbrir(2, 0); assert(menu);
    ponteiroMenu(1, 0); ponteiroMenuEscolher(1, 0);
    assert(!menu && secEscolhas == 1 && escolhidaEmb == -99 && !escolhidasExt);
    ponteiroMenuAbrir(2, 0); ponteiroMenuEscolher(2, 0);  // "see all of this language" does nothing in the list
    assert(ver && !menu && !strcmp(verGrupo, "g|Inglês"));
    tecla(SDLK_ESCAPE); assert(!ver);
  }
  if (!strcmp(caso, "lista")) {
    // 06/11: the second's language row (here en, so it stands in for the
    // Settings en row); opening it reloads neither slot.
    char id[24], s2[96]; legendasui_id_addon(&add[1], id);
    snprintf(s2, sizeof s2, "s|g|%s", chaveIdioma("en"));
    snprintf(sec, sizeof sec, "%s", id); montarLinhas();
    assert(nLinhasV == 10 && linhaDe(s2) >= 0);
    int before = escolhidasExt; focarChave(s2); tecla(SDLK_RETURN);
    assert(escolhidasExt == before && !strcmp(sec, id) && ver && alvo == 1);
    tecla(SDLK_ESCAPE);
    ativaEmb = -1; extId[0] = 0; montarLinhas();
    assert(linhaDe(s2) >= 0); // second slot remains visible with primary off
    sec[0] = 0; montarLinhas();
    // Pending short OK retains the chosen file across late addon replacements.
    focar(2); tecla(SDLK_RETURN); assert(ver);
    focar(1); SDL_Event ev = {0};
    ev.type = SDL_KEYDOWN; ev.key.keysym.sym = SDLK_RETURN; legendasui_evento(&ev);
    snprintf(add[2].url, sizeof add[2].url, "https://h.invalid/new");
    addVersao++;
    agoraMs += NV_HOLD_MS - 1; // short release, past the duplicate guard
    ev.type = SDL_KEYUP; legendasui_evento(&ev);
    assert(!strcmp(escolhidaExtUrl, "https://h.invalid/3"));

    // Temporary subtitle row ("Manter ligada"), PGS badge in language view, and addon SDH badge.
    tecla(SDLK_ESCAPE); assert(!ver);
    sec[0] = 0;
    tempAtiva = 1; manteveTemp = 0; montarLinhas();
    assert(linhaDe("temp|manter") == 1);
    focarChave("temp|manter"); tecla(SDLK_RETURN);
    assert(manteveTemp == 1 && !tempAtiva && linhaDe("temp|manter") < 0);

    faixa(0, 3, "pt", "Português", "S_HDMV/PGS", 0);
    addon(0, "en", "OpenSubtitles", "Show.S01E01.SDH.srt", "https://h.invalid/sdh");
    montarLinhas();
    { char sub[256], gk[96], vk[96];
      snprintf(gk, sizeof gk, "g|%s", chaveIdioma("pt"));
      focarChave(gk); tecla(SDLK_RETURN); assert(ver);
      snprintf(vk, sizeof vk, "v|%s", cand[0].id);
      assert(linhaDe(vk) >= 0);
      subDe(vk, sub, sizeof sub);
      assert(strstr(sub, "Imagem (PGS)") != NULL);
      assert(cand[nEmb + 0].tipo == LING_LEG_SDH);
      assert(!strcmp(legendasui_tipo_rotulo(&cand[nEmb + 0]), "SDH"));
      tecla(SDLK_ESCAPE); }
  }
  printf("legendasui_425: %s OK\n", caso);
  return 0;
}
