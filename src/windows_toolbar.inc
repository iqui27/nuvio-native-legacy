#define NV_WIN_SIDEBAR_TOP (NV_SP_BUTTONS + NV_SP_COLUMNS)

static void windowsAlternarBarra(int destinoIgnorado, int itemIgnorado) {
  (void)destinoIgnorado;
  (void)itemIgnorado;
  menu_fechar();
  menu_desktop_alternar();
}

static void windowsControle(GfxRect area, const char *iconeNome, int busca) {
  float raio = NV_R_COMPACT / area.h;
  float lado = NV_SP_BLOCKS;
  float recuo = (area.h - lado) * .5f;
  int sobreControle = ponteiro_ativo() && ponteiro_x() >= area.x && ponteiro_x() < area.x + area.w &&
                      ponteiro_y() >= area.y && ponteiro_y() < area.y + area.h;
  gfx_chrome(area, raio, 1);
  if (sobreControle) gfx_cor(area, raio, GFX_TOK_RGBA(NV_C_GLASS_ROW_FOCUS));
  gfx_icone((GfxRect){area.x + recuo, area.y + recuo, lado, lado}, iconeNome, GFX_TOK_RGBA(NV_C_GLASS_FG));
  if (busca) {
    TxtLinha texto = txt_linha_corta_bruta(TXT_HERO_META, i18n("Buscar"), GFX_TOK_BYTES(NV_C_GLASS_FG),
                                           255, area.w - area.h - NV_SP_ITEMS);
    txt_desenhar_alpha(texto, area.x + area.h + NV_SP_ICON_LABEL, area.y + (area.h - texto.h) * .5f,
                       sobreControle ? 1 : GFX_TOK_A(NV_C_GLASS_FG_88));
  }
  ponteiro_alvo(area.x, area.y, area.w, area.h, NULL, busca ? desktopEscolher : windowsAlternarBarra,
                MENU_BUSCAR, 0);
}

static void windowsToolbar(void) {
  if ((destino != MENU_INICIO && destino != MENU_BUSCAR) || detail_aberto() || vertudo_aberta()) return;
  GfxRect alternar = {NV_SP_ITEMS, NV_SP_BUTTONS, NV_SP_COLUMNS, NV_SP_COLUMNS};
  windowsControle(alternar, "aj_layout-panel-left", 0);
  if (destino == MENU_INICIO) {
    float largura = NV_DESKTOP_SIDEBAR_W + NV_SP_COLUMNS + NV_SP_ITEMS;
    GfxRect buscar = {NV_TELA_W - largura - NV_SP_BLOCKS, alternar.y, largura, alternar.h};
    windowsControle(buscar, "mt_busca", 1);
  }
}
