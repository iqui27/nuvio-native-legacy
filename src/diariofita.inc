// Fluxo 07 · O DIARIO (pranchas p0JDW, ZIiBV, BKDtz, W0UWj, jbsIz e RW7XS).
// Incluido por src/diarioui.c, que guarda as regras (nota, tags, data, sono,
// envio, cofre). Aqui moram a fita do mes e as tres paginas que saem do cartaz.
#include "f07_fita.h"
#include "notasfilmes.h"

// O teste isolado do Diario nao liga o catalogo nem as notas.
__attribute__((weak)) int cat_copiar_por_id(const char *id, const char *tipo, CatItem *d) { (void)id; (void)tipo; (void)d; return 0; }
__attribute__((weak)) const NotaFicha *nota_filme_ficha(const char *imdb) { (void)imdb; return 0; }

#define DF_CHIP_Y    140.0f
#define DF_CHIP_H     PN_FINO_H
#define DF_BTN_Y     582.0f
#define DF_BTN_H      PN_ACAO_H
#define DF_BTN_N       4
#define DF_CHIPS  (DF_N + 1)              // os filtros e a Sincronizacao
#define DF_NOTA_X    531.0f
#define DF_CARTAZ_W  360.0f
#define DF_CARTAZ_Y  226.0f

enum { BT_VER = 0, BT_NOTA, BT_DETALHES, BT_OPCOES };

typedef struct { NvMola cx, w, foco, chega; float espera; } FitaVivo;

static struct {
  Fita f;
  unsigned char fora[FITA_MAX];           // o filtro tirou
  int nFiltro[DF_N];                      // cartazes, nao episodios
  int sel, filtro;
  FitaVivo v[FITA_MAX];
  int vivos;                              // quantos ja tem posicao
  NvMola rol, limite, texto, folha;
  int vis;                                // o titulo cujo texto esta na tela
  F07Cena cena;
  char cenaUrl[NV_ARTE_URL_MAX], logo[512], cenaId[DIARIO_ID_MAX];
  int vizAno[2], vizMes[2], vizN[2];      // o mes com algo antes e depois
  float dt;
  int doPerfil;                           // os cartazes partem da fita do Perfil
  int pediuBusca;
  int dia;                                // o dia em foco no calendario
  unsigned ger;                           // geracao do Diario ja lida
} D;

static int dfTem(void) { return D.f.n > 0 && D.sel >= 0 && D.sel < D.f.n; }

static int dfCasa(const FitaItem *t, int f) {
  DiarioEntrada e = t->e;
  e.flags = (unsigned short)t->flags;
  e.nota10 = (unsigned char)t->nota;
  return filtroCasa(&e, f);
}

// As vezes do mesmo titulo no mesmo dia moram num cartaz so. `qual` conta em
// ordem: 1 = a primeira do dia. S.itens vem da mais nova para a mais velha.
static int dfVezes(const DiarioEntrada *e, int *qual) {
  int n = 0, dia = fita_dia(e->quando), depois = -1;
  for (int i = 0; i < S.nItens; i++) {
    if (strcmp(S.itens[i].id, e->id) || fita_dia(S.itens[i].quando) != dia) continue;
    if (mesmoRegistro(&S.itens[i], e)) depois = n;
    n++;
  }
  if (qual) *qual = depois < 0 ? n : n - depois;
  return n;
}

// As acoes passam para outra vez do mesmo cartaz: d > 0 = a seguinte no dia.
static void dfVezTrocar(int d, int volta) {
  int q, n = dfVezes(&S.folhaEnt, &q), alvo = q + d, k = 0, dia = fita_dia(S.folhaEnt.quando);
  if (volta) alvo = (alvo + n - 1) % (n ? n : 1) + 1;
  if (alvo < 1 || alvo > n) return;
  for (int i = S.nItens - 1; i >= 0; i--) {
    if (strcmp(S.itens[i].id, S.folhaEnt.id) || fita_dia(S.itens[i].quando) != dia || ++k != alvo) continue;
    S.muralSel = i;
    S.folhaEnt = S.itens[i];
    return;
  }
}

// A folha e as acoes trabalham com a vez escolhida; sem folha, a mais recente do cartaz.
static void dfAlinhar(void) {
  if (!dfTem()) return;
  if (S.folha == FOLHA_NOTA || S.folha == FOLHA_ACOES)
    for (int i = 0; i < S.nItens; i++)
      if (mesmoRegistro(&S.itens[i], &S.folhaEnt)) { S.muralSel = i; return; }
  for (int i = 0; i < S.nItens; i++)
    if (mesmoRegistro(&S.itens[i], &D.f.v[D.sel].e)) { S.muralSel = i; return; }
}

static int dfPerto(int i, int dir) {      // o cartaz valido mais perto, andando em dir
  for (; i >= 0 && i < D.f.n; i += dir) if (!D.fora[i]) return i;
  return -1;
}

static void dfFiltrar(int f) {
  D.filtro = f;
  for (int i = 0; i < D.f.n; i++) D.fora[i] = !dfCasa(&D.f.v[i], f);
  if (dfTem() && D.fora[D.sel]) {
    int a = dfPerto(D.sel, -1), b = dfPerto(D.sel, 1);
    D.sel = a < 0 ? b : b < 0 ? a : D.sel - a <= b - D.sel ? a : b;
  }
  dfAlinhar();
}

// O mes vazio aponta para onde ha algo: um para tras, um para a frente.
static void dfVizinhos(void) {
  memset(D.vizN, 0, sizeof D.vizN);
  if (D.f.n) return;
  for (int lado = 0; lado < 2; lado++)
    for (int k = 1, a = S.ano, m = S.mes; k <= 36 && !D.vizN[lado]; k++) {
      m += lado ? 1 : -1;
      if (m < 1) { m = 12; a--; } else if (m > 12) { m = 1; a++; }
      if (lado && (a > S.anoAtual || (a == S.anoAtual && m > S.mesAtual))) break;
      D.vizN[lado] = diario_por_periodo(0, fita_inicio(a, m), fita_inicio(a, m + 1), NULL, 0);
      D.vizAno[lado] = a; D.vizMes[lado] = m;
    }
}

// `manter`: os dados mudaram com a tela aberta; o cartaz escolhido continua.
static void dfRecarregar(int manter) {
  DiarioEntrada antes;
  int tinha = manter && dfTem(), nAntes = D.f.n;
  int onde = D.sel;
  if (tinha) antes = S.folha != FOLHA_NADA && S.folha != FOLHA_SYNC ? S.folhaEnt : D.f.v[D.sel].e;
  D.ger = S.ultGeracao;
  fita_carregar(&D.f, S.ano, S.mes);
  if (D.f.n != nAntes || !manter) D.vivos = 0;
  D.sel = tinha && onde < D.f.n ? onde : D.f.n - 1;
  if (tinha)
    for (int i = D.f.n - 1; i >= 0; i--) {
      FitaItem *t = &D.f.v[i];
      if (strcmp(t->e.id, antes.id)) continue;
      D.sel = i;
      if (t->dia == fita_dia(antes.quando)) break;
    }
  memset(D.nFiltro, 0, sizeof D.nFiltro);
  for (int i = 0; i < D.f.n; i++)
    for (int k = 0; k < DF_N; k++) D.nFiltro[k] += dfCasa(&D.f.v[i], k);
  if (!manter || !D.nFiltro[D.filtro]) D.filtro = DF_TUDO;
  dfFiltrar(D.filtro);
  dfVizinhos();
  if (!manter) D.vis = D.sel;
  D.cenaId[0] = 0;
}

static void dfMes(int ano, int mes, int noFim) {
  if (ano < 1970 || ano > S.anoAtual || (ano == S.anoAtual && mes > S.mesAtual)) return;
  S.ano = ano; S.mes = mes;
  S.filtro = DF_TUDO;
  S.muralSel = 0;
  recarregar(0);
  dfRecarregar(0);
  if (!noFim && D.f.n) { D.sel = D.vis = 0; dfAlinhar(); }
  D.doPerfil = 0;
  if (S.zona != Z_CAB || !D.f.n) { S.zona = Z_MURAL; S.focoIdx = 0; }
  ponteiro_ocultar();
}

static void dfMesPasso(int delta) {
  int a = S.ano, m = S.mes + delta;
  if (m < 1) { m = 12; a--; } else if (m > 12) { m = 1; a++; }
  dfMes(a, m, delta < 0);
}

// ----------------------------------------------------------------- controles
// Os filtros sem nada no mes nao aparecem; o ultimo chip e a Sincronizacao.
static int dfChips(int *ids) {
  int n = 0;
  for (int i = 0; i < DF_N; i++) if (i == DF_TUDO || D.nFiltro[i]) ids[n++] = i;
  ids[n++] = DF_N;
  return n;
}

static float dfChipLarg(int id, char *num, size_t tam) {
  num[0] = 0;
  if (id == DF_N) return 63.0f + (float)txt_largura_familia(papelRotulo(), i18n("Sincronização"), txt_fonte_interface());
  snprintf(num, tam, "%d", D.nFiltro[id]);
  return 44.0f + 28.0f * foco_vivo(&D.nFiltro, id, id == D.filtro) + (float)txt_largura_familia(papelRotulo(), i18n(FILTRO_ROT[id]), txt_fonte_interface()) +
         (float)txt_largura_familia(papelBodyL(), num, txt_fonte_interface());
}

static void dfBotao(int i, const DiarioEntrada *e, const char **rot, const char **ico) {
  int dorme = e->dormiuSeg > 0 && (e->flags & (DIARIO_F_DORMIU | DIARIO_F_DORMIU_SUS));
  if (i == BT_VER) { *rot = i18n(dorme ? "Retomar de onde dormiu" : "Assistir de novo"); *ico = "aj_play"; }
  else if (i == BT_NOTA) { *rot = i18n(e->nota10 ? "Nota e tags" : "Avaliar"); *ico = "aj_star"; }
  else if (i == BT_DETALHES) { *rot = i18n("Detalhes"); *ico = "aj_info"; }
  else { *rot = i18n("Opções"); *ico = "aj_ellipsis"; }
}

static void dfAcao(int i) {
  dfAlinhar();
  const DiarioEntrada *e = entradaFoco();
  if (!e) return;
  S.zona = Z_ACOES;
  S.focoIdx = i;
  if (i == BT_NOTA) abrirFolha(FOLHA_NOTA);
  else if (i == BT_OPCOES) abrirFolha(FOLHA_ACOES);
  else if (i == BT_DETALHES) pedirDetalhes(e);
  else if (e->dormiuSeg > 0 && (e->flags & (DIARIO_F_DORMIU | DIARIO_F_DORMIU_SUS))) pedirRetomar(e);
  else pedirTocar(e);
}

static int dfVazios(int *ids) {           // botoes do mes sem nada
  int n = 0;
  if (D.vizN[0]) ids[n++] = 0;
  if (D.vizN[1]) ids[n++] = 1;
  ids[n++] = 2;
  return n;
}
static void dfVazioAgir(int id) {
  if (id == 2) D.pediuBusca = 1;
  else dfMes(D.vizAno[id], D.vizMes[id], !id);
}
int diarioui_pediu_busca(void) { int v = D.pediuBusca; D.pediuBusca = 0; return v; }

static void ptrDfItem(int z, int i) {
  (void)z;
  if (i == D.sel && S.zona == Z_MURAL) { dfAcao(BT_DETALHES); return; }
  S.zona = Z_MURAL; D.sel = i; dfAlinhar();
}
static void ptrDfAcao(int z, int i) { (void)z; dfAcao(i); }
static void ptrDfVazio(int z, int id) { (void)z; dfVazioAgir(id); }
static void ptrDfMes(int z, int d) { (void)z; S.zona = Z_CAB; dfMesPasso(d); }
static void ptrDfChip(int z, int i) {
  int ids[DF_CHIPS], n = dfChips(ids);
  (void)z;
  if (i >= n) return;
  S.zona = Z_FILTROS; S.focoIdx = i;
  if (ids[i] == DF_N) abrirFolha(FOLHA_SYNC); else dfFiltrar(ids[i]);
}

static void dfLimite(int dx) {
  if (!D.limite.w) D.limite = nv_mola(0, NV_MV_LIMITE);
  nv_mola_impulso(&D.limite, -(float)dx * NV_MV_LIMITE_V);
}

// `solta` = apertou agora (nao e repeticao): so assim a fita passa de mes.
static void eventoDiario(SDL_Keycode k, int ok, int voltar, int menu, int solta) {
  int dx = k == SDLK_RIGHT ? 1 : k == SDLK_LEFT ? -1 : 0;
  int ids[DF_CHIPS], n;
  if (voltar) { S.querSair = 1; return; }
  if (menu && dfTem()) { dfAcao(BT_OPCOES); return; }
  if (k == SDLK_PAGEUP) { dfMesPasso(-1); return; }
  if (k == SDLK_PAGEDOWN) { dfMesPasso(1); return; }

  if (S.zona == Z_CAB) {
    if (dx) { if (dx > 0 && noMesAtual()) dfLimite(1); else dfMesPasso(dx); S.zona = Z_CAB; }
    else if (k == SDLK_UP) { if (ajustes_menu_topo()) S.querSair = 1; else S.pediuRelogio = 1; }
    else if (ok && D.f.n) { D.dia = D.f.v[D.sel].dia; abrirFolha(FOLHA_DIAS); }
    else if (k == SDLK_DOWN || ok) { S.zona = D.f.n ? Z_FILTROS : Z_MURAL; S.focoIdx = 0; }
    return;
  }
  if (S.zona == Z_FILTROS) {
    n = dfChips(ids);
    if (S.focoIdx >= n) S.focoIdx = n - 1;
    if (dx) {
      if (S.focoIdx + dx < 0 || S.focoIdx + dx >= n) { dfLimite(dx); return; }
      S.focoIdx += dx;
      dfFiltrar(ids[S.focoIdx] == DF_N ? DF_TUDO : ids[S.focoIdx]);   // o foco ja filtra: nada a confirmar
    } else if (k == SDLK_UP) S.zona = Z_CAB;
    else if (k == SDLK_DOWN || ok) {
      if (ok && ids[S.focoIdx] == DF_N) { abrirFolha(FOLHA_SYNC); return; }
      S.zona = Z_MURAL; S.focoIdx = 0;
    }
    return;
  }
  if (!D.f.n) {
    n = dfVazios(ids);
    if (S.focoIdx >= n) S.focoIdx = n - 1;
    if (dx) { if (S.focoIdx + dx >= 0 && S.focoIdx + dx < n) S.focoIdx += dx; else dfLimite(dx); }
    else if (k == SDLK_UP) S.zona = Z_CAB;
    else if (ok) dfVazioAgir(ids[S.focoIdx]);
    return;
  }
  if (S.zona == Z_ACOES) {
    if (dx) { if (S.focoIdx + dx >= 0 && S.focoIdx + dx < DF_BTN_N) S.focoIdx += dx; }
    else if (k == SDLK_DOWN) { S.zona = Z_MURAL; S.focoIdx = 0; }
    else if (k == SDLK_UP) {
      S.zona = Z_FILTROS;
      n = dfChips(ids);
      for (S.focoIdx = 0; S.focoIdx < n - 1 && ids[S.focoIdx] != D.filtro; S.focoIdx++) { }
    } else if (ok) dfAcao(S.focoIdx);
    return;
  }
  if (dx) {
    int novo = dfPerto(D.sel + dx, dx);
    if (novo >= 0) { D.sel = novo; dfAlinhar(); }
    else if (!solta || (dx > 0 && noMesAtual())) dfLimite(dx);
    else dfMesPasso(dx);                                     // a fita continua no mes vizinho
  } else if (k == SDLK_UP || ok) { S.zona = Z_ACOES; S.focoIdx = 0; }
}

// ------------------------------------------------------------------ movimento
static void dfPasso(float dt, int red) {
  FitaPos alvo[FITA_MAX], hub[FITA_MAX];
  float riscos[31], rol;
  int nr;
  D.dt = dt;
  if (!D.texto.w) { D.texto = nv_mola(1, NV_MV_TEXTO); D.folha = nv_mola(0, NV_MV_CHEGAR); D.limite = nv_mola(0, NV_MV_LIMITE); }
  if (D.f.n) {
    rol = fita_diario(&D.f, D.fora, D.sel, alvo, riscos, &nr);
    if (D.vivos != D.f.n) {
      if (D.doPerfil) fita_hub(&D.f, hub, riscos, &nr);
      D.rol = nv_mola(D.doPerfil ? 0 : rol, NV_MV_VIZINHO);
      for (int i = 0; i < D.f.n; i++) {
        int d = i > D.sel ? i - D.sel : D.sel - i;
        D.v[i].cx = nv_mola(D.doPerfil ? hub[i].cx : alvo[i].cx, NV_MV_VIZINHO);
        D.v[i].w = nv_mola(D.doPerfil ? hub[i].w : alvo[i].w, NV_MV_VIZINHO);
        D.v[i].foco = nv_mola(0, NV_MV_FOCO);
        D.v[i].chega = nv_mola(D.doPerfil ? 1 : 0, NV_MV_CHEGAR);
        D.v[i].espera = (float)nv_cascata_ms(d);
      }
      D.vivos = D.f.n;
    }
    for (int i = 0; i < D.f.n; i++) {
      FitaVivo *v = &D.v[i];
      int focado = i == D.sel && S.zona == Z_MURAL && !paginaCoberta();
      NvCurva c = i == D.sel ? NV_MV_FOCO : NV_MV_VIZINHO;
      nv_mola_vai(&v->cx, alvo[i].cx, c); nv_mola_vai(&v->w, alvo[i].w, c);
      nv_mola_vai(&v->foco, focado, focado ? NV_MV_FOCO : NV_MV_DESFOCO);
      if ((v->espera -= dt * 1000) <= 0 || red) nv_mola_vai(&v->chega, 1, NV_MV_CHEGAR);
      nv_mola_anda(&v->cx, dt, red); nv_mola_anda(&v->w, dt, red);
      nv_mola_anda(&v->foco, dt, red); nv_mola_anda(&v->chega, dt, red);
    }
    nv_mola_vai(&D.rol, rol, NV_MV_VIZINHO);
    nv_mola_anda(&D.rol, dt, red);
  }
  nv_mola_anda(&D.limite, dt, red);
  // O texto velho sai, o novo entra: nunca os dois ao mesmo tempo.
  if (D.vis != D.sel) {
    nv_mola_vai(&D.texto, 0, (NvCurva){40, 1});
    if (D.texto.x < .06f || red) { D.vis = D.sel; }
  }
  if (D.vis == D.sel) nv_mola_vai(&D.texto, 1, NV_MV_TEXTO);
  nv_mola_anda(&D.texto, dt, red);
  nv_mola_vai(&D.folha, S.folha != FOLHA_NADA, S.folha != FOLHA_NADA ? NV_MV_VOO : (NvCurva){20, 1});
  nv_mola_anda(&D.folha, dt, red);
  if (S.folha == FOLHA_NADA && D.folha.x < .004f) S.folhaVisivel = FOLHA_NADA;
  if (dfTem() && strcmp(D.cenaId, D.f.v[D.vis].e.id)) {
    snprintf(D.cenaId, sizeof D.cenaId, "%s", D.f.v[D.vis].e.id);
    f07_cena_achar(D.cenaId, D.f.v[D.vis].poster, D.cenaUrl, sizeof D.cenaUrl, D.logo, sizeof D.logo);
  } else if (!D.f.n) D.cenaUrl[0] = D.logo[0] = 0;
}

// -------------------------------------------------------------------- desenho
static float dfK(float v, int ordem) {    // cascata das paginas, a partir de 0..1
  return anim_clamp((v - .46f - .08f * (float)ordem) / (.54f - .08f * (float)ordem), 0.0f, 1.0f);
}

static void dfTopo(float a, int ptr) {
  char per[48], num[12];
  int ids[DF_CHIPS], n = dfChips(ids);
  float x = FITA_X, y = 58.0f, w, f = pn_vivo(&S.ano, 0, focoNaZona(Z_CAB));
  w = escreverTokBruta(papelDisplay(), i18n("Diário"), NV_C_GLASS_FG, x, y, 600.0f, a);
  idioma_mes_ano(ajustes_idioma(), i18n(MESES[S.mes - 1]), S.ano, per, sizeof per);
  float pw = (float)txt_largura_familia(papelBodyL(), per, txt_fonte_interface());
  GfxRect r = { x + w + 14.0f, 54.0f, pw + 96.0f, 56.0f };
  // Em foco o mes vira um seletor; em repouso e so o texto.
  pn_foco(r, r.h, a * pn_luz(f));
  escreverFoco(papelBodyL(), per, NV_C_GLASS_FG_66, f, r.x + 48.0f * f + 8.0f * (1 - f), r.y + 15.0f, pw + 16.0f, a);
  if (f > .005f) {
    float t = (float)pn_tinta255() / 255.0f;
    gfx_icone((GfxRect){ r.x + 14.0f, r.y + 16.0f, 24.0f, 24.0f }, "pl_chevron-left", t, t, t, a * f);
    gfx_icone((GfxRect){ r.x + r.w - 38.0f, r.y + 16.0f, 24.0f, 24.0f }, "pl_chevron-right", t, t, t, a * f * (noMesAtual() ? .3f : 1.0f));
  }
  if (ptr) {
    ponteiro_alvo(r.x, r.y, r.w * .5f, r.h, NULL, ptrDfMes, 0, -1);
    ponteiro_alvo(r.x + r.w * .5f, r.y, r.w * .5f, r.h, NULL, ptrDfMes, 0, 1);
  }
  if (!D.f.n) return;
  for (int i = 0; i < n; i++) {
    int em = focoNaZona(Z_FILTROS) && S.focoIdx == i, ligado = ids[i] == D.filtro;
    float fc = pn_vivo(&D.filtro, ids[i], em), cw = dfChipLarg(ids[i], num, sizeof num);
    GfxRect c = { x, DF_CHIP_Y, cw, DF_CHIP_H };
    float lx = c.x + 18.0f, ty = c.y + (c.h - 28.0f) * .5f;
    pn_aba(pn_maior(c, 2, 2, fc), ligado, fc, a);
    if (ids[i] == DF_N) {
      unsigned sinal = pn_sinal(NV_C_GLASS_FG, fc);
      gfx_icone((GfxRect){ lx, c.y + 12.0f, 19.0f, 19.0f }, "aj_refresh-cw", GFX_TOK_RGB(sinal), a);
      escreverFoco(papelRotulo(), i18n("Sincronização"), NV_C_GLASS_FG_88, fc, lx + 27.0f, ty, 0, a);
    } else {                               // o certo diz a escolha; o branco, o foco
      float on = foco_vivo(&D.nFiltro, ids[i], ligado);
      unsigned tinta = pn_tinta(NV_C_GLASS_FG, fc);
      if (on > .01f) gfx_icone((GfxRect){ lx, c.y + 12.0f, 20.0f, 20.0f }, "aj_check", GFX_TOK_RGB(tinta), a * on);
      lx += 28.0f * on;
      escreverFoco(papelRotulo(), i18n(FILTRO_ROT[ids[i]]), ligado ? NV_C_GLASS_FG : NV_C_GLASS_FG_88, fc, lx, ty, 0, a);
      escreverFoco(papelBodyL(), num, NV_C_GLASS_FG_66, fc, lx + 8.0f + (float)txt_largura_familia(papelRotulo(), i18n(FILTRO_ROT[ids[i]]), txt_fonte_interface()), ty, 0, a);
    }
    if (ptr) ponteiro_alvo(c.x, c.y, c.w, c.h, NULL, ptrDfChip, 0, i);
    x += cw + 8.0f;
  }
}

static void dfTitulo(const FitaItem *t, char *nome, size_t tn, char *ep, size_t te) {
  nomeParaUi(&t->e, nome, tn, NULL, 0);
  ep[0] = 0;
  if (t->e.tipo != DIARIO_SERIE || !t->e.episodio) return;
  if (t->n > 1) {
    if (t->epDe && t->epAte - t->epDe + 1 == t->n) snprintf(ep, te, "S%d · E%d–E%d", t->e.temporada, t->epDe, t->epAte);
    else snprintf(ep, te, i18n("%d episódios"), t->n);
  } else snprintf(ep, te, "S%d · E%d", t->e.temporada, t->e.episodio);
}

static void dfData(long long quando, char *s, size_t tam) {
  int ano, mes, dia, sem;
  char d[48];
  dataDeEpoch(quando, &ano, &mes, &dia);
  diaSemanaEpoch(ano, mes, dia, &sem);
  idioma_data_curta(ajustes_idioma(), dia, idioma_mes_curto(ajustes_idioma(), mes - 1), 0, d, sizeof d);
  snprintf(s, tam, "%s, %s", i18n(DIAS_SEM[sem]), d);
}

static void dfQuando(long long quando, int aprox, char *s, size_t tam) {
  if (aprox) snprintf(s, tam, "%s", i18n("data aprox."));
  else dfData(quando, s, tam);
}

// Tres linhas: quando foi; duracao e nota; a musica e o que ficou.
static void dfTexto(float a) {
  const FitaItem *t = &D.f.v[D.vis];
  char nome[160], ep[64], s[320], dur[40] = "";
  float k = D.texto.x, x = FITA_X, y = 446.0f;
  a *= k;
  if (a <= .002f) return;
  dfTitulo(t, nome, sizeof nome, ep, sizeof ep);
  GLuint lt = D.logo[0] && !strcmp(D.cenaId, t->e.id) ? tex_obter_logo_larg_qualquer(D.logo, 520.0f) : 0;
  float asp = lt ? tex_aspecto(D.logo) : 0;
  if (asp > .05f) {
    float h = fminf(130.0f, 520.0f / asp);
    gfx_tex_aspect_atual = 0;              // logotipo tem transparencia; o escuro vira branco
    gfx_rect((GfxRect){ x, 412.0f - h, h * asp, h }, lt, tex_marca_escura(D.logo) ? GFX_MARCA : GFX_TEXTO, 0, 0, 0, 0, 1, 1, 1, a);
  } else escreverTokBruta(F00_TXT(HERO), nome, NV_C_GLASS_FG, x, 346.0f, 1100.0f, a);

  dfQuando(t->e.quando, fita_aprox(t), s, sizeof s);
  if (ep[0]) snprintf(s + strlen(s), sizeof s - strlen(s), " · %s", ep);
  escreverTokBruta(papelTitle(), s, NV_C_GLASS_FG_88, x, y, 1100.0f, a);

  y += 42.0f;
  int seg = t->e.durSeg > 0 ? t->e.durSeg : t->e.seg;
  if (seg >= 60 && t->n == 1) formatarDuracaoCol(seg / 60, dur, sizeof dur);
  float cx = x;
  if (dur[0]) cx += escreverTokBruta(papelBodyL(), dur, NV_C_GLASS_FG_88, cx, y, 400.0f, a) + 20.0f;
  if (t->nota) {
    gfx_icone((GfxRect){ cx, y + 1.0f, 24.0f, 24.0f }, "aj_star", GFX_TOK_RGB(NV_C_STATUS_YELLOW), a);
    snprintf(s, sizeof s, "%s: %d", i18n("Sua nota"), t->nota);
    cx += 34.0f + escreverTokBruta(papelBodyL(), s, NV_C_STATUS_YELLOW, cx + 34.0f, y, 400.0f, a) + 20.0f;
  }
  if (t->flags & DIARIO_F_CORACAO) gfx_icone((GfxRect){ cx, y + 1.0f, 24.0f, 24.0f }, "aj_heart", GFX_TOK_RGB(NV_C_STATUS_RED), a);

  const NotaFicha *c = nota_filme_ficha(t->e.id);
  s[0] = 0;
  if (t->e.dormiuSeg > 0 && (t->flags & (DIARIO_F_DORMIU | DIARIO_F_DORMIU_SUS))) {
    char m[24];
    dormiu_rotulo(t->e.dormiuSeg, m, sizeof m);
    snprintf(s, sizeof s, i18n("dormiu em %s"), m);
  } else if (c && c->musica[0]) snprintf(s, sizeof s, "%s: %s", i18n("Música"), c->musica);
  for (int i = 0, q = 0; i < DIARIO_TAG_N && q < 3; i++)
    if (t->e.tags & (1u << i)) snprintf(s + strlen(s), sizeof s - strlen(s), "%s%s", q++ ? ", " : s[0] ? " · " : "", i18n(TAG_ROT[i]));
  escreverTokBruta(papelBodyL(), s, NV_C_GLASS_FG_66, x, dur[0] || t->nota || (t->flags & DIARIO_F_CORACAO) ? 526.0f : 488.0f, 1100.0f, a);
}

static void dfBotoes(float a, int ptr) {
  float x = FITA_X;
  const DiarioEntrada *e = &D.f.v[D.sel].e;
  for (int i = 0; i < DF_BTN_N; i++) {
    const char *rot, *ico;
    dfBotao(i, e, &rot, &ico);
    GfxRect r = { x, DF_BTN_Y, largChip(rot, ico), DF_BTN_H };
    if (i == BT_OPCOES && focoAcoesNaTrava()) {
      S.focoTravaPendente = 1;
      S.focoTravaQuadro = gfx_quadro_n;
      S.focoTravaRect = r;
    } else {
      int foco = focoNaZona(Z_ACOES) ? S.focoIdx : -1;
      float f = pn_vivo(&D.sel, i, foco == i);
      pn_pose(r, pn_lado(&D.sel, 0, DF_BTN_N, i, foco), f);
      desenharChip(r, rot, ico, f, 0, a);
      gfx_sem_transformar();
    }
    if (ptr) ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, ptrDfAcao, 0, i);
    x += r.w + 14.0f;
  }
}

static GfxRect dfRect(int i) {
  const FitaVivo *v = &D.v[i];
  float c = anim_clamp(v->chega.x, 0, 1), w = v->w.x * (NV_MV_ENTRA_ESC + (1 - NV_MV_ENTRA_ESC) * c), h = w * 1.5f;
  return (GfxRect){ v->cx.x - D.rol.x + D.limite.x - w * .5f,
                    FITA_DIA_Y - h + NV_MV_ENTRA_Y * (1 - c) - NV_MV_FOCO_LIFT * v->foco.x, w, h };
}

static void dfFita(float a, int ptr) {
  FitaPos p[FITA_MAX];
  float riscos[31];
  int nr;
  char s[12];
  fita_diario(&D.f, D.fora, D.sel, p, riscos, &nr);
  for (int i = 0; i < nr; i++) fita_risco(riscos[i] - D.rol.x + D.limite.x, FITA_DIA_Y, a);
  for (int k = 0; k <= D.f.n; k++) {
    int i = k == D.f.n ? D.sel : k;
    if (k < D.f.n && i == D.sel) continue;
    GfxRect r = dfRect(i);
    float f = D.v[i].foco.x, c = anim_clamp(D.v[i].chega.x, 0, 1);
    if (r.x > NV_TELA_W || r.x + r.w < 0) continue;
    // O cartaz aberto viaja para a pagina: ali quem desenha e dfPagina.
    if (i == D.sel && D.folha.x > .002f && S.folhaVisivel != FOLHA_SYNC && S.folhaVisivel != FOLHA_DIAS) continue;
    fita_cartaz(r, D.f.v[i].poster, D.fora[i] ? .45f : i == D.sel ? 1 : .82f - (.82f - PN_VIZINHO) * anim_clamp(D.v[D.sel].foco.x, 0, 1), f, a * c);
    if (ptr) ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, ptrDfItem, 0, i);
    if (D.fora[i] || (i && D.f.v[i - 1].dia == D.f.v[i].dia && !D.fora[i - 1] && i != D.sel && r.w < 60)) continue;
    snprintf(s, sizeof s, fita_aprox(&D.f.v[i]) ? "~%d" : "%d", D.f.v[i].dia);
    TxtEstilo e = i == D.sel ? papelTitle() : papelBody();
    float w = (float)txt_largura_familia(e, s, txt_fonte_interface());
    escreverTokBruta(e, s, i == D.sel ? NV_C_GLASS_FG : NV_C_GLASS_FG_45, r.x + (r.w - w) * .5f, FITA_DIA_Y + (i == D.sel ? 14 : 20), 0, a * c);
  }
}

static void dfVazioDesenhar(float a, int ptr) {
  int ids[3], n = dfVazios(ids), hoje = 0, nada = diario_n(0) <= 0;
  float x = FITA_X;
  if (noMesAtual()) dataDeEpoch(agoraParede(), NULL, NULL, &hoje);
  escreverTokBruta(F00_TXT(METRIC), i18n(MESES[S.mes - 1]), NV_C_GLASS_FG, x - 4.0f, 158.0f, 1500.0f, a);
  escreverTokBruta(papelTitle(), i18n(nada ? "Filmes e episódios assistidos aparecem aqui automaticamente." : "Um mês quieto."),
                   NV_C_GLASS_FG_88, x, 282.0f, 1500.0f, a);
  float vao = 12.0f, w = (FITA_W - vao * (float)(D.f.dias - 1)) / (float)D.f.dias;
  for (int d = 1; d <= D.f.dias; d++, x += w + vao) {
    int h = d == hoje;
    corTok((GfxRect){ x - (h ? 6 : 0), 380.0f - (h ? 18 : 0), w + (h ? 12 : 0), 112.0f + (h ? 18 : 0) }, 8.0f / (112.0f + (h ? 18 : 0)),
           h ? (ajustes_vidro() ? NV_C_GLASS_SEG_ON : NV_C_SOLID_SEG_ON) : ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, a);
  }
  x = FITA_X;
  for (int i = 0; i < n; i++) {
    char rot[96];
    if (ids[i] == 2) snprintf(rot, sizeof rot, "%s", i18n("Adicionar algo que vi"));
    else snprintf(rot, sizeof rot, i18n("Ir para %s"), i18n(MESES[D.vizMes[ids[i]] - 1]));
    const char *ico = ids[i] == 0 ? "pl_chevron-left" : ids[i] == 1 ? "pl_chevron-right" : "aj_plus";
    GfxRect r = { x, 560.0f, largChip(rot, ico), DF_BTN_H };
    float f = pn_vivo(&D.vizN, ids[i], focoNaZona(Z_MURAL) && S.focoIdx == i);
    pn_pose(r, 0, f);
    desenharChip(r, rot, ico, f, 0, a);
    gfx_sem_transformar();
    if (ptr) ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, ptrDfVazio, 0, ids[i]);
    x += r.w + 14.0f;
  }
}

// ------------------------------------------------- as paginas que saem do cartaz
static void dfNota(float v, float a, int ptr) {
  char nome[160], ep[64], s[240], dur[40] = "", num[8];
  FitaItem t = { .e = S.folhaEnt, .n = 1, .epDe = S.folhaEnt.episodio, .epAte = S.folhaEnt.episodio };
  float x = DF_NOTA_X, y, k = dfK(v, 0) * a;
  dfTitulo(&t, nome, sizeof nome, ep, sizeof ep);
  escreverTokBruta(F00_TXT(HERO), nome, NV_C_GLASS_FG, x, 228.0f, 1290.0f, k);
  dfQuando(t.e.quando, t.e.flags & DIARIO_F_DATA_APROX, s, sizeof s);
  if (t.e.durSeg >= 60) formatarDuracaoCol(t.e.durSeg / 60, dur, sizeof dur);
  if (ep[0]) snprintf(s + strlen(s), sizeof s - strlen(s), " · %s", ep);
  if (dur[0]) snprintf(s + strlen(s), sizeof s - strlen(s), " · %s", dur);
  escreverTokBruta(papelTitle(), s, NV_C_GLASS_FG_66, x, 304.0f, 1290.0f, k);

  // A nota e uma escada de luz: cada degrau sobe um pouco, ate onde ela chega.
  k = dfK(v, 1) * a;
  for (int n = 0; n <= 10; n++) {
    int em = S.notaLinha == 0 && S.notaCol == n, topo = S.notaLinha == 0 ? S.notaCol : S.folhaEnt.nota10;
    float f = pn_vivo(&S.notaLinha, n, em), h = 24.0f + 6.4f * (float)n;
    h += (96.0f - h) * f;
    GfxRect r = { x + 84.0f * (float)n, 472.0f - h, 72.0f, h };
    float raio = 12.0f / r.h;
    if (raio > .5f) raio = .5f;
    if (n < topo || (n && n == topo && S.notaLinha)) gfx_cor(r, raio, GFX_TOK_RGB(NV_C_STATUS_YELLOW), (.42f + .05f * (float)n) * k * (1 - f));
    else corTok(r, raio, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, k * (1 - f));
    pn_foco(r, PN_CARTAZ_R, k * pn_luz(f));
    if (n == topo || em || !n || n == 10) {
      snprintf(num, sizeof num, "%d", n);
      TxtEstilo e = em ? papelDisplay() : papelBodyL();
      float w = (float)txt_largura_familia(e, num, txt_fonte_interface());
      if (em) escreverTokBruta(e, num, tintaSobreFoco(), r.x + (72.0f - w) * .5f, 402.0f, 0, k * f);
      else if (n == topo) escreverTokBruta(e, num, NV_C_GLASS_FG, r.x + (72.0f - w) * .5f, r.y - 34.0f, 0, k);
      else escreverTokBruta(papelCap(), num, NV_C_GLASS_FG_45, r.x + (72.0f - w) * .5f, 484.0f, 0, k);
    }
    if (ptr) ponteiro_alvo(r.x, 376.0f, 84.0f, 100.0f, NULL, clickNota, n, 0);
  }

  k = dfK(v, 2) * a;
  float tw = escreverTokBruta(papelTitle(), i18n("O que ficou com você?"), NV_C_GLASS_FG, x, 560.0f, 0, k);
  snprintf(s, sizeof s, i18n("Tags %d de %d"), contarTags(S.folhaEnt.tags), TAG_LIMITE);
  escreverTokBruta(papelBody(), s, NV_C_GLASS_FG_66, x + tw + 24.0f, 566.0f, 0, k);
  y = 618.0f;
  for (int l = 0; l < DIARIO_TAG_N / TAG_COLS; l++, y += 70.0f) {
    float cx = x;
    for (int c = 0; c < TAG_COLS; c++) {
      int g = l * TAG_COLS + c, on = (S.folhaEnt.tags & (1u << g)) != 0;
      const char *rot = i18n(TAG_ROT[g]);
      float f = pn_vivo(&S.notaLinha, 200 + g, S.notaLinha == 1 + l && S.notaCol == c);
      GfxRect r = { cx, y, 36.0f + (on ? 28.0f : 0) + (float)txt_largura_familia(papelRotulo(), rot, txt_fonte_interface()), PN_FINO_H };
      unsigned tinta = pn_tinta(NV_C_GLASS_FG, f);
      pn_aba(pn_maior(r, 2, 2, f), on, f, k);
      if (on) gfx_icone((GfxRect){ r.x + 18.0f, r.y + 12.0f, 20.0f, 20.0f }, "aj_check", GFX_TOK_RGB(tinta), k);
      escreverFoco(papelRotulo(), rot, on ? NV_C_GLASS_FG : NV_C_GLASS_FG_88, f, r.x + 18.0f + (on ? 28.0f : 0), r.y + 8.0f, 0, k);
      if (ptr) ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, clickTag, g, 0);
      cx += r.w + 8.0f;
    }
  }
  k = dfK(v, 3) * a;
  { int on = (S.folhaEnt.flags & DIARIO_F_CORACAO) != 0;
    const char *rs = i18n("Salvar"), *rc = i18n(on ? "Nos favoritos" : "Adicionar aos favoritos");
    GfxRect b0 = { x, 858.0f, largChip(rs, NULL), DF_BTN_H }, b1 = { b0.x + b0.w + 14.0f, 858.0f, largChip(rc, "aj_heart"), DF_BTN_H };
    desenharChip(b0, rs, NULL, pn_vivo(&S.notaLinha, 300, S.notaLinha == 4 && S.notaCol == 0), 0, k);
    desenharChip(b1, rc, "aj_heart", pn_vivo(&S.notaLinha, 301, S.notaLinha == 4 && S.notaCol == 1), 0, k);
    if (ptr) {
      ponteiro_alvo(b0.x, b0.y, b0.w, b0.h, NULL, ptrFecharFolha, 0, 0);
      ponteiro_alvo(b1.x, b1.y, b1.w, b1.h, NULL, clickCoracao, 0, 0);
    } }
}

static void dfAcoes(float v, float a, int ptr) {
  ListaAcoes la;
  char nome[160], ep[64], s[240], m[24];
  FitaItem t = { .e = S.folhaEnt, .n = 1, .epDe = S.folhaEnt.episodio, .epAte = S.folhaEnt.episodio };
  float x = DF_NOTA_X, y = 380.0f, k = dfK(v, 0) * a;
  int qual, vezes = dfVezes(&S.folhaEnt, &qual);
  montarAcoesFolha(&S.folhaEnt, &la);
  dfTitulo(&t, nome, sizeof nome, ep, sizeof ep);
  escreverTokBruta(F00_TXT(HERO), nome, NV_C_GLASS_FG, x, 228.0f, 1290.0f, k);
  dfQuando(t.e.quando, t.e.flags & DIARIO_F_DATA_APROX, s, sizeof s);
  if (ep[0]) snprintf(s + strlen(s), sizeof s - strlen(s), " · %s", ep);
  if (t.e.dormiuSeg > 0 && (t.e.flags & (DIARIO_F_DORMIU | DIARIO_F_DORMIU_SUS))) {
    char d[80];
    dormiu_rotulo(t.e.dormiuSeg, m, sizeof m);
    snprintf(d, sizeof d, i18n("dormiu em %s"), m);
    snprintf(s + strlen(s), sizeof s - strlen(s), " · %s", d);
  }
  escreverTokBruta(papelTitle(), s, NV_C_GLASS_FG_66, x, 304.0f, 1290.0f, k);
  if (S.envioAberto) { desenharConfirmarEnvio(x, y, 780.0f, k, ptr); return; }
  for (int i = 0; i < la.n; i++) {
    int id = la.ids[i], apagar = id == ACT_APAGAR;
    const char *ico = "aj_calendar", *rot = "", *desc = "";
    char dsc[160] = "";
    // Duas linhas ate caber; com muitas acoes, uma linha so e o valor a direita.
    int curta = la.n > 7;
    float passo = curta ? PN_LINHA1 + 4 : PN_LINHA2 + 4;
    GfxRect r = { x - 20.0f, y + passo * (float)i, 780.0f, curta ? PN_LINHA1 : PN_LINHA2 };
    float f = pn_vivo(&S.acaoLinha, 100 + id, i == S.acaoLinha), ks = dfK(v, 1 + i / 2) * a;
    if (id == ACT_EPISODIO) {               // filme visto duas vezes no dia: so a hora separa
      if (S.folhaEnt.episodio) snprintf(dsc, sizeof dsc, "S%d · E%d · ", S.folhaEnt.temporada, S.folhaEnt.episodio);
      else if (!(S.folhaEnt.flags & DIARIO_F_DATA_APROX)) {
        char hora[16];
        hora_tela_t(hora, sizeof hora, (time_t)S.folhaEnt.quando);
        snprintf(dsc, sizeof dsc, "%s · ", hora);
      }
      snprintf(dsc + strlen(dsc), sizeof dsc - strlen(dsc), i18n("%d de %d"), qual, vezes);
      ico = S.folhaEnt.episodio ? "aj_list-video" : "aj_film"; rot = i18n(S.folhaEnt.episodio ? "Episódio" : "Sessão"); desc = dsc;
    } else if (id == ACT_RETOMAR) {
      dormiu_rotulo(S.folhaEnt.dormiuSeg, m, sizeof m);
      snprintf(dsc, sizeof dsc, i18n("de %s"), m);
      ico = "aj_play"; rot = i18n("Retomar de onde dormiu"); desc = dsc;
    } else if (id == ACT_NAO_DORMI) { ico = "aj_moon"; rot = i18n("Não dormi"); desc = i18n("remove a marca de sono"); }
    else if (id == ACT_DATA) { rot = i18n("Data"); dfQuando(S.folhaEnt.quando, S.folhaEnt.flags & DIARIO_F_DATA_APROX, dsc, sizeof dsc); desc = dsc; }
    else if (id == ACT_NOTA) {
      ico = "aj_star"; rot = i18n("Nota e tags");
      if (S.folhaEnt.nota10) { snprintf(dsc, sizeof dsc, "%s: %d", i18n("Sua nota"), S.folhaEnt.nota10); desc = dsc; }
      else desc = i18n("Sem nota");
    } else if (id == ACT_DETALHES) { ico = "aj_info"; rot = i18n("Detalhes"); }
    else if (apagar) { ico = "aj_trash-2"; rot = i18n("Apagar do Diário"); desc = i18n("Seus cristais ficam"); }
    else { ico = "aj_send"; rot = i18n("Enviar"); desc = provedorEnvio(id == ACT_ENVIAR_SIMKL); }
    if (f > .005f) {
      pn_foco(r, PN_CARTAO_R, ks * pn_luz(f));
    }
    uint32_t tc = apagar ? NV_C_STATUS_RED : NV_C_GLASS_FG;
    float ir, ig, ib, ia, t2 = (float)pn_tinta255() / 255.0f, tx = r.x + 76.0f, ty = desc[0] && !curta ? r.y + 11.0f : r.y + (r.h - 33.0f) * .5f;
    tokRgba(tc, &ir, &ig, &ib, &ia);
    gfx_icone((GfxRect){ r.x + 24.0f, r.y + (r.h - 28.0f) * .5f, 28.0f, 28.0f }, ico,
              anim_mistura(ir, t2, f), anim_mistura(ig, t2, f), anim_mistura(ib, t2, f), ia * ks);
    float setas = id == ACT_DATA || id == ACT_EPISODIO ? 104.0f : 24.0f;
    float dw = curta && desc[0] ? fminf(320.0f, (float)txt_largura_familia(PN_VALOR, desc, txt_fonte_interface())) : 0;
    escreverFoco(PN_NOME, rot, tc, f, tx, ty, r.w - 76.0f - setas - (dw > 0 ? dw + 20.0f : 0), ks);
    if (dw > 0) escreverFoco(PN_VALOR, desc, NV_C_GLASS_FG_66, f, r.x + r.w - setas - dw, r.y + 18.0f, dw + 2.0f, ks);
    else if (desc[0]) escreverFoco(PN_APOIO, desc, NV_C_GLASS_FG_66, f, tx, ty + 36.0f, 560.0f, ks);
    if ((id == ACT_DATA || id == ACT_EPISODIO) && f > .005f) {   // ← → andam um dia, ou uma vez do dia: as setas so aparecem quando valem
      int antes = id == ACT_DATA || qual > 1, depois = id == ACT_DATA ? podeMudarDataMais(&S.folhaEnt) : qual < vezes;
      gfx_icone((GfxRect){ r.x + r.w - 92.0f, r.y + r.h * .5f - 13.0f, 26.0f, 26.0f }, "pl_chevron-left", t2, t2, t2, ks * f * (antes ? 1 : .3f));
      gfx_icone((GfxRect){ r.x + r.w - 52.0f, r.y + r.h * .5f - 13.0f, 26.0f, 26.0f }, "pl_chevron-right", t2, t2, t2,
                ks * f * (depois ? 1 : .3f));
    }
    if (ptr) ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, clickAcaoItem, id, 0);
  }
}

static void dfSync(float v, float a, int ptr) {
  static const char *const ICO[3] = { "aj_shield-check", "aj_refresh-cw", "aj_refresh-cw" };
  DiarioNuvemStatus st;
  char msg[3][128], s[200];
  int err[3], semConn, semConta, lugares, off;
  float x = FITA_X, y = 284.0f, k = dfK(v, 0) * a;
  consultarSync(&st, msg[0], sizeof msg[0], msg[1], sizeof msg[1], msg[2], sizeof msg[2],
                &err[0], &err[1], &err[2], &semConn, &semConta);
  off = syncSemRede(semConn);
  int ligado[3] = { st.disponivel && st.ligado, !strcmp(msg[1], i18n("Conectado")), !strcmp(msg[2], i18n("Conectado")) };
  lugares = (ligado[0] && !err[0]) + (ligado[1] && !err[1]) + (ligado[2] && !err[2]);
  escreverTokBruta(papelDisplay(), i18n("Sincronização do Diário"), NV_C_GLASS_FG_66, x, 58.0f, 1200.0f, k);
  if (off) snprintf(s, sizeof s, "%s", i18n("Sem conexão"));
  else if (lugares > 1) snprintf(s, sizeof s, i18n("Tudo salvo em %d lugares"), lugares);
  else if (lugares) snprintf(s, sizeof s, "%s", ligado[0] && !err[0] ? msg[0] : i18n("Conectado"));
  else snprintf(s, sizeof s, "%s", i18n("Só nesta TV"));
  escreverTokBruta(F00_TXT(HERO), s, NV_C_GLASS_FG, x, 124.0f, 1500.0f, k);
  s[0] = 0;
  if (st.ultimaSync > 0) {
    char hora[16];
    hora_tela_t(hora, sizeof hora, (time_t)st.ultimaSync);
    if (agoraParede() - st.ultimaSync < 20 * 3600)
      { snprintf(s, sizeof s, i18n("Última sincronização hoje às %s"), hora); }
  }
  escreverTokBruta(papelTitle(), s, NV_C_GLASS_FG_66, x, 200.0f, 1300.0f, k);

  for (int i = 0; i < 3; i++, y += 140.0f) {
    GfxRect r = { x, y, 1130.0f, 124.0f };
    float ks = dfK(v, 1 + i) * a, f = !i ? pn_vivo(&S.syncFoco, 0, !semConta && !off && st.disponivel && (semConn || S.syncFoco == 1)) : 0;
    unsigned cor = err[i] ? NV_C_STATUS_YELLOW : ligado[i] ? NV_C_STATUS_GREEN : NV_C_GLASS_FG_45;
    const char *est = i18n(err[i] ? "Esperando" : ligado[i] ? "Ligado" : "Desligado");
    pn_placa(r, PN_CARTAO_R, 0, f, ks);
    float ti = anim_mistura(243.0f, (float)pn_tinta255(), f) / 255.0f;
    gfx_icone((GfxRect){ r.x + 36.0f, r.y + 45.0f, 34.0f, 34.0f }, ICO[i], ti, ti, ti, ks);
    escreverFoco(papelTitle(), i == 0 ? i18n("Cofre") : i == 1 ? "Trakt" : "Simkl", NV_C_GLASS_FG, f, r.x + 104.0f, r.y + 27.0f, 700.0f, ks);
    escreverFoco(papelBodyL(), msg[i], NV_C_GLASS_FG_66, f, r.x + 104.0f, r.y + 68.0f, 780.0f, ks);
    float w = (float)txt_largura_familia(papelBodyL(), est, txt_fonte_interface());
    escreverFoco(papelBodyL(), est, NV_C_GLASS_FG_88, f, r.x + r.w - 40.0f - w, r.y + 48.0f, 0, ks);
    gfx_cor((GfxRect){ r.x + r.w - 64.0f - w, r.y + 56.0f, 12.0f, 12.0f }, .5f, GFX_TOK_RGB(cor), ks);
    if (ptr && !i && st.disponivel && !semConta && !off) ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, clickCofreSwitch, 0, 0);
  }
  k = dfK(v, 3) * a;
  escreverTokBruta(papelTitle(), i18n("O que o Cofre guarda"), NV_C_GLASS_FG, 1320.0f, 290.0f, 504.0f, k);
  txt_bloco_corta_bruto(papelBodyL(), i18n("Títulos, datas, notas e tags. Se esta TV quebrar, seu Diário volta na próxima."),
                        GFX_TOK_BYTES(NV_C_GLASS_FG), 1320.0f, 336.0f, 504.0f, 32.0f, k * GFX_TOK_A(NV_C_GLASS_FG_66), 5);
  if (off) corpoSemRede(1320.0f, 520.0f, 504.0f, k);

  const char *rot = i18n(off ? "Fechar" : semConta ? "Entrar" : "Sincronizar agora");
  const char *ico = off ? NULL : semConta ? "aj_log-in" : "aj_refresh-cw";
  GfxRect b = { x, 736.0f, largChip(rot, ico), DF_BTN_H };
  int pode = off || semConta || (!semConn && !st.sincronizando);
  desenharChip(b, rot, ico, pn_vivo(&S.syncFoco, 1, off || semConta || (!semConn && S.syncFoco == 0)), 0, k * (pode ? 1 : .4f));
  if (ptr && pode) ponteiro_alvo(b.x, b.y, b.w, b.h, NULL, off ? ptrFecharFolha : clickSyncBtn, semConta, 0);
}

// O mes em calendario (prancha rAY2o): a capa do dia em cada casa, e ao lado o
// que foi visto no dia em foco. OK volta a fita, parada nesse dia.
static int dfDoDia(int dia) {
  for (int i = D.f.n - 1; i >= 0; i--) if (D.f.v[i].dia == dia) return i;
  return -1;
}
static void dfDiasAbrir(int dia) {
  int i = dfDoDia(dia);
  D.dia = dia;
  if (i < 0) return;
  dfFiltrar(DF_TUDO);
  D.sel = i;
  dfAlinhar();
  S.zona = Z_MURAL;
  S.focoIdx = 0;
  fecharFolha();
}
static void dfDiasEvento(SDL_Keycode k, int ok) {
  int d = D.dia + (k == SDLK_RIGHT) - (k == SDLK_LEFT) + 7 * ((k == SDLK_DOWN) - (k == SDLK_UP));
  if (ok) dfDiasAbrir(D.dia);
  else if (d >= 1 && d <= D.f.dias) D.dia = d;
}
static void ptrDfDia(int z, int d) { (void)z; if (D.dia == d) dfDiasAbrir(d); else D.dia = d; }

static void dfDias(float v, float a, int ptr) {
  int sem, idi = ajustes_idioma(), i = dfDoDia(D.dia), qtd = 0, eps = 0, seg = 0;
  char s[240], e[64];
  float k = dfK(v, 0) * a, x = 1320.0f;
  diaSemanaEpoch(S.ano, S.mes, 1, &sem);
  escreverTokBruta(papelDisplay(), i18n("Diário"), NV_C_GLASS_FG_66, FITA_X, 58.0f, 600.0f, k);
  s[0] = 0;                               // so datas aproximadas: nenhum dia a contar
  if (D.f.diasAtivos) snprintf(s, sizeof s, D.f.diasAtivos == 1 ? i18n("1 dia") : i18n("%d dias"), D.f.diasAtivos);
  idioma_mes_ano(idi, i18n(MESES[S.mes - 1]), S.ano, e, sizeof e);
  snprintf(s + strlen(s), sizeof s - strlen(s), "%s%s", s[0] ? " · " : "", e);
  escreverTokBruta(F00_TXT(HERO), s, NV_C_GLASS_FG, FITA_X, 124.0f, 1500.0f, k);
  for (int d = 0; d < 7; d++) {
    static const char *const CURTO[7] = { "Dom", "Seg", "Ter", "Qua", "Qui", "Sex", "Sáb" };
    escreverTokBruta(papelBody(), i18n(CURTO[d]), NV_C_GLASS_FG_66, FITA_X + 162.0f * (float)d, 222.0f, 140.0f, k);
  }
  for (int passe = 0; passe < 2; passe++)
    for (int d = 1; d <= D.f.dias; d++) {
      if ((d == D.dia) != passe) continue;
      int casa = sem + d - 1, q = dfDoDia(d);
      float f = pn_vivo(&D.dia, d, d == D.dia && S.folha == FOLHA_DIAS), kd = dfK(v, 1 + casa / 14) * a, g = 1 + .14f * f;
      GfxRect r = { FITA_X + 162.0f * (float)(casa % 7), 262.0f + 122.0f * (float)(casa / 7), 150.0f, 112.0f };
      r = (GfxRect){ r.x - r.w * (g - 1) * .5f, r.y - r.h * (g - 1) * .5f, r.w * g, r.h * g };
      GLuint t = q >= 0 && D.f.v[q].poster[0] ? tex_obter_larg(D.f.v[q].poster, 170.0f) : 0;
      if (f > .01f) gfx_sombra_caixa_sob(r, 16.0f, 0, 12, 28, NV_C_FLOW00_SHADOW, kd * f);
      corTok(r, 16.0f / r.h, q >= 0 ? NV_C_SOLID_INFO : ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, kd);
      if (q < 0 && f > .01f) corTok(r, 16.0f / r.h, ajustes_vidro() ? NV_C_GLASS_SEG_ON : NV_C_SOLID_SEG_ON, kd * f);
      if (t) {
        gfx_tex_aspect_atual = tex_aspecto(D.f.v[q].poster);
        gfx_rect(r, t, GFX_VITRINE, 0, .35f, 0, 16.0f / r.h, 0, 0, 0, kd * (.78f + .22f * f));
        gfx_tex_aspect_atual = 0;
      }
      snprintf(s, sizeof s, "%d", d);
      float nw = (float)txt_largura_familia(papelBodyL(), s, txt_fonte_interface());
      GfxRect p = { r.x + 10.0f, r.y + r.h - 44.0f, nw + 24.0f, 34.0f };
      pn_foco(p, p.h, kd * pn_luz(f));
      escreverFoco(papelBodyL(), s, q >= 0 ? NV_C_GLASS_FG : NV_C_GLASS_FG_45, f, p.x + 12.0f, p.y + 3.0f, 0, kd);
      if (ptr) ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, ptrDfDia, 0, d);
    }
  // Ao lado, o dia em foco.
  k = dfK(v, 3) * a;
  { struct tm m;
    memset(&m, 0, sizeof m);
    m.tm_year = S.ano - 1900; m.tm_mon = S.mes - 1; m.tm_mday = D.dia; m.tm_hour = 12; m.tm_isdst = -1;
    dfData((long long)mktime(&m), s, sizeof s); }
  escreverTokBruta(papelDisplay(), s, NV_C_GLASS_FG, x, 262.0f, 504.0f, k);
  for (int j = 0; j < D.f.n; j++)
    if (D.f.v[j].dia == D.dia) { qtd++; eps += D.f.v[j].e.episodio ? D.f.v[j].n : 0; seg += D.f.v[j].e.durSeg * D.f.v[j].n; }
  if (i < 0) { escreverTokBruta(papelTitle(), i18n("Nada por aqui ainda"), NV_C_GLASS_FG_66, x, 318.0f, 504.0f, k); return; }
  s[0] = 0;
  if (seg >= 60) formatarDuracaoCol(seg / 60, s, sizeof s);
  if (eps > 1) { snprintf(e, sizeof e, i18n("%d episódios"), eps); snprintf(s + strlen(s), sizeof s - strlen(s), "%s%s", s[0] ? " · " : "", e); }
  escreverTokBruta(papelTitle(), s, NV_C_GLASS_FG_66, x, 318.0f, 504.0f, k);
  float y = 384.0f;
  for (int j = D.f.n - 1, n = 0; j >= 0 && n < 3; j--) {
    if (D.f.v[j].dia != D.dia) continue;
    char nome[160], ep[64];
    dfTitulo(&D.f.v[j], nome, sizeof nome, ep, sizeof ep);
    fita_cartaz((GfxRect){ x, y, 112.0f, 168.0f }, D.f.v[j].poster, 1, .4f, k);
    escreverTokBruta(papelTitle(), nome, NV_C_GLASS_FG, x + 136.0f, y + 36.0f, 368.0f, k);
    if (D.f.v[j].nota) snprintf(s, sizeof s, "%s%s%s: %d", ep, ep[0] ? " · " : "", i18n("Sua nota"), D.f.v[j].nota);
    else snprintf(s, sizeof s, "%s", ep);
    if (fita_aprox(&D.f.v[j])) snprintf(s + strlen(s), sizeof s - strlen(s), "%s%s", s[0] ? " · " : "", i18n("data aprox."));
    escreverTokBruta(papelBodyL(), s, NV_C_GLASS_FG_66, x + 136.0f, y + 78.0f, 368.0f, k);
    y += 190.0f; n++;
  }
  (void)qtd;
}

static void dfPagina(float a) {
  float v = anim_clamp(D.folha.x, 0, 1);
  int qual = S.folha != FOLHA_NADA ? S.folha : S.folhaVisivel, ptr = S.folha != FOLHA_NADA && v > .6f;
  if (v <= .002f || qual == FOLHA_NADA) return;
  if (ptr) ponteiro_camada();
  if (qual == FOLHA_SYNC) { dfSync(v, a, ptr); return; }
  if (qual == FOLHA_DIAS) { dfDias(v, a, ptr); return; }
  // O cartaz sai da fita e cresce ate virar a pagina.
  GfxRect r = dfTem() ? dfRect(D.sel) : (GfxRect){ FITA_X, DF_CARTAZ_Y, DF_CARTAZ_W, DF_CARTAZ_W * 1.5f };
  float u = D.folha.x;
  r.x += (FITA_X - r.x) * u; r.y += (DF_CARTAZ_Y - r.y) * u;
  r.w += (DF_CARTAZ_W - r.w) * u; r.h = r.w * 1.5f;
  if (dfTem()) fita_cartaz(r, D.f.v[D.sel].poster, 1, 1, a);
  if (qual == FOLHA_NOTA) dfNota(v, a, ptr);
  else dfAcoes(v, a, ptr);
}

static void dfDesenhar(float a, int ptr) {
  float v = anim_clamp(D.folha.x, 0, 1), resto = a * (1 - anim_clamp(v * 1.8f, 0, 1));
  S.focoTravaPendente = 0;
  f07_social_fundo_hub(a);
  // Na pagina a cena continua, mais escura: o titulo e o mesmo.
  f07_cena_desenhar(&D.cena, (S.folhaVisivel == FOLHA_SYNC || S.folhaVisivel == FOLHA_DIAS) && v > .3f ? "" : D.cenaUrl, 1.0f + .35f * v, D.dt, a);
  if (resto > .002f) {
    dfTopo(resto, ptr);
    if (D.f.n) { dfTexto(resto); dfBotoes(resto, ptr); }
    else dfVazioDesenhar(resto, ptr);
  }
  if (D.f.n) {
    // A fita desce e apaga; o cartaz aberto fica.
    if (v > .002f) gfx_transformar(0, 0, 1, 0, 60.0f * v);
    if (resto > .002f) dfFita(resto, ptr);
    if (v > .002f) gfx_sem_transformar();
  }
  dfPagina(a);
}
