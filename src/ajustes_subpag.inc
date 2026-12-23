// GERENCIAR ADD-ONS E PLUGINS NO ESQUELETO DA PAGINA (prancha de 22/12, TV deitada).
// Aqui so o que e dos Ajustes: o fundo, o trilho com a secao marcada, o caminho e
// as duas ilhas. O conteudo e de addonsui_tv.inc e pluginsui_tv.inc.

// Chamar com a escala dos Ajustes ja posta (gfx_escala_sair); as ilhas voltam nela.
// Um passo NULL no caminho e o nome da secao.
void ajustes_subpag_moldura(int plugins, const char *const *cam, int n, GfxRect *lista, GfxRect *insp) {
  static int quadros;
  int d0 = pgDest, i, sec;
  float p0 = pgP, l0 = pgListaA, x = pgDx() + triU(212), y = triU(63), fim = triPx(NV_LAYOUT_REAL_W - 260.0f), dx = pgDx();
  if (quadros++ % 30 == 0 || !nSecoes) montarTela();
  sec = uxSecaoDe(plugins ? AJ_PLUGINS : AJ_ADDONS);
  spAtiva = 1; pgDest = 1; pgP = pgListaA = 1;
  *lista = pgListaIlha(); *insp = pgInspIlha();
  pgBaseQuem = 0;
  if (!pgBaseUsar()) {
    ajFundo();
    pgIlhaMat(pgMenuR(), 36, 1); pgIlhaMat(*lista, 36, 1); pgIlhaMat(*insp, 36, 1);
    pgBaseGuardar();
  }
  pgIcCor("aj_sliders-horizontal", dx + triU(100), triU(188), 26, PG_FG, 0.66f);
  for (i = 0; i <= nSecoes && i < 12; i++)
    pgIcCor(i == nSecoes ? "aj_shield" : TELA[secIni[i]].icone, dx + triU(100), triU(PG_TRILHO_Y[i]), 26, PG_FG, i == sec ? 1.0f : 0.66f);
  spAtiva = 0; pgDest = d0; pgP = p0; pgListaA = l0;
  for (i = 0; i < n; i++) {
    int ult = i == n - 1;
    x += pgTx(TXT_VOD_22M, cam[i] ? cam[i] : pgSecNome(sec), x, y, PG_FG, ult ? fim - x : 420, ult ? 1 : 0.66f) + 12.0f;
    if (!ult) { pgIcCor("aj_chevron-right", x + 10, y, 20, PG_MUDO, 0.9f); x += 32.0f; }
  }
}
