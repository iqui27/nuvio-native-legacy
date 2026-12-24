// PLUGINS NA TV DEITADA: a mesma ilha de lista e o mesmo inspetor de Gerenciar
// add-ons (ajustes_subpag.h). Os niveis, o foco e as acoes sao os de pluginsui.c.
#include "ajustes_subpag.h"
static Folha plL, plI, plT;   // lista, inspetor e a folha do teclado
static int plQuadro;   // plSujo: pluginsui.c
static unsigned plVi;

static const char *plEstado(int r) {
  int e = plugins_repo_estado(r);
  return e == 1 ? "manifesto conferido" : e == -1 ? "o manifesto não respondeu" : e == 2 ? "Extensões CloudStream: só no app Android" : "Conferindo o manifesto…";
}
static void plHost(const char *url, char *b, size_t n) {
  const char *p = strstr(url, "://");
  p = p ? p + 3 : url;
  snprintf(b, n, "%.*s", (int)strcspn(p, "/"), p);
}
// O nome do repositorio; sem manifesto lido, o endereco sem o caminho.
static const char *plNome(const PlugRepo *r) {
  static char h[160];
  if (r->nome[0]) return r->nome;
  plHost(r->url, h, sizeof h);
  return h;
}
static const char *plTipo(const PlugScraper *s) { return s->filme && s->serie ? "Filmes e séries" : s->filme ? "Filmes" : "Séries"; }
static void plZerar(void) { plSujo = 1; tfSumir(&plL); tfSumir(&plI); tfSumir(&plT); }
static void plPont(int i, int b) { pluginsui_ponteiro(i, b); plSujo = 1; }

static void plMontarLista(void) {
  int n = linhas(), i, i0 = foco - 12, i1 = foco + 13, disp = plugins_disponivel(), lig, tot;
  char nm[160], ap[160];
  PlugRepo rp;
  TfCena *c = tfMontar(&plL, 1, nivel, plL.cx.w, "", 0);
  memset(&rp, 0, sizeof rp);
  if (nivel == 1) plugins_repo(repo, &rp);
  spTitulo(c, nivel == 1 ? plNome(&rp) : i18n("Plugins"));
  if (i0 < 0) i0 = 0;
  if (i1 > n) i1 = n;
  tfRolaIni(c, 84, plL.cx.h - 16);
  for (i = i0; i < i1; i++) {
    const char *t = nm, *s = ap, *ic = "aj_plug", *v = NULL;
    int apag = 0, chev = 0;
    nm[0] = ap[0] = 0;
    if (!disp) { t = i18n("Plugins"); s = i18n("O motor de plugins não roda neste aparelho."); }
    else if (nivel == 0 && i == 0) { t = i18n("Plugins"); s = i18n("Scrapers dos repositórios Nuvio como mais uma fonte, ao lado dos add-ons"); v = i18n(plugins_ligado() ? "Ligado" : "Desligado"); }
    else if (nivel == 0 && i == 1) { t = i18n("Adicionar repositório"); s = i18n("Digite a URL do manifest.json"); ic = "aj_plus"; }
    else if (nivel == 0) {
      plugins_repo(i - 2, &rp);
      tot = plugins_repo_scrapers(i - 2, &lig);
      snprintf(nm, sizeof nm, "%s", plNome(&rp));
      if (plugins_repo_estado(i - 2) == 1) snprintf(ap, sizeof ap, i18n("%d scrapers · %d ligados"), tot, lig); else snprintf(ap, sizeof ap, "%s", i18n(plEstado(i - 2)));
      v = i18n(rp.ativo ? "Ligado" : "Desligado"); apag = !rp.ativo; chev = 1;
    } else if (i == 0) { t = i18n("Remover repositório"); s = i18n(armado ? "OK de novo remove o repositório" : "OK para remover"); ic = "aj_trash-2"; }
    else {
      PlugScraper sc;
      if (!plugins_scraper(repo, i - 1, &sc)) continue;
      snprintf(nm, sizeof nm, "%s", sc.nome); snprintf(ap, sizeof ap, "%s", i18n(plTipo(&sc)));
      v = i18n(sc.ativo ? "Ligado" : "Desligado"); apag = !sc.ativo;
    }
    spLinha(c, SP_LIN_Y + SP_LIN_P * (float)i, t, s, v, ic, NULL, i == foco, apag, 0, chev, plPont, i);
  }
  tfRolaFim(c, SP_LIN_Y + SP_LIN_P * (float)n - 84);
  tfPainelPronto(&plL, plL.cx.h);
}
static void plMontarInsp(void) {
  TfCena *c = tfMontar(&plI, 2, nivel * 1000 + foco, plI.cx.w, "", 0);
  char h[160], l[160];
  PlugRepo rp;
  PlugScraper sc;
  int disp = plugins_disponivel(), lig, tot;
  float y;
  if (disp && nivel == 0 && foco >= 2 && plugins_repo(foco - 2, &rp)) {
    plHost(rp.url, h, sizeof h);
    tot = plugins_repo_scrapers(foco - 2, &lig);
    snprintf(l, sizeof l, i18n("%d scrapers · %d ligados"), tot, lig);
    y = spCabeca(c, plNome(&rp), i18n("OK liga ou desliga o repositório. A direita abre a lista de scrapers.")) + 52;
    y = spFato(c, y, i18n("Estado"), i18n(plEstado(foco - 2)));
    y = spFato(c, y, i18n("Scrapers"), l);
    spFato(c, y, i18n("Endereço"), h);
  } else if (disp && nivel == 1 && foco >= 1 && plugins_scraper(repo, foco - 1, &sc)) {
    y = spCabeca(c, sc.nome, NULL) + 38;
    y = spFato(c, y, i18n("Nesta TV"), i18n(sc.ativo ? "Ligado" : "Desligado"));
    spFato(c, y, i18n("Tipo"), i18n(plTipo(&sc)));
  } else if (disp && nivel == 1) spCabeca(c, i18n("Remover repositório"), i18n("Remove o repositório desta TV e da sua conta. Remover o último deixa a lista vazia também na conta."));
  else if (disp && foco == 1) spCabeca(c, i18n("Adicionar repositório"), i18n("A URL do manifest.json. Ex.: raw.githubusercontent.com/usuario/repo/main"));
  else {
    y = spCabeca(c, i18n("Plugins"), i18n(disp ? "Scrapers em JavaScript dos repositórios de plugins do Nuvio, como mais uma fonte na lista, ao lado dos add-ons. Os repositórios vêm da sua conta. Desligado por padrão."
                                               : "O motor de plugins não roda neste aparelho.")) + 52;
    if (disp) {
      int q, ns = 0, nr = plugins_n_repos();
      for (q = 0; q < nr; q++) ns += plugins_repo_scrapers(q, NULL);
      snprintf(l, sizeof l, i18n("%d repositórios · %d scrapers"), nr, ns);
      y = spFato(c, y, i18n("Nesta TV"), i18n(plugins_ligado() ? "Ligado" : "Desligado"));
      spFato(c, y, i18n("Agora"), l);
    }
  }
  if (aviso[0]) tfTexto(c, TXT_VOD_22M, i18n(aviso), SP_X, c->w > 0 ? plI.cx.h - 48 : 0, c->w - 72, NV_C_GLASS_FG_88, TF_ESQ);
  tfPainelPronto(&plI, plI.cx.h);
}
// A URL do repositorio, na folha do teclado. Fechou: a cena fica e sai com a folha.
static void plTeclado(void) {
  plT.escala = ajustes_tamanho_ajustes();
  if (teclado_folha()) teclado_folha_montar(&plT, 1);
  else tfFechar(&plT);
  tfDesenhar(&plT);
}
static void plDesenhar(void) {
  const char *cam[4];
  int n = 0;
  float ant = gfx_escala();
  PlugRepo rp;
  GfxRect l, i;
  unsigned v = (unsigned)(foco + nivel * 1009 + repo * 7919 + armado * 20011 + (int)strlen(aviso) * 30011 + plugins_ligado() * 40009 + plugins_n_repos() * 50021);
  gfx_escala_sair(ajustes_tamanho_ajustes());
  cam[n++] = i18n("Ajustes"); cam[n++] = NULL; cam[n++] = i18n("Plugins");
  if (nivel == 1 && plugins_repo(repo, &rp)) cam[n++] = plNome(&rp);
  ajustes_subpag_moldura(1, cam, n, &l, &i);
  if (plL.cx.w != l.w || plL.cx.h != l.h || plI.cx.w != i.w) { plL.cx = l; plI.cx = i; plSujo = 1; }
  if (plSujo || v != plVi || ++plQuadro % (ponteiro_ativo() ? 6 : 30) == 0) { plSujo = 0; plVi = v; plMontarLista(); plMontarInsp(); }
  tfPainelDesenhar(&plL, l, 1, 1);
  tfPainelDesenhar(&plI, i, 1, 1);
  gfx_escala_sair(ant);
}
