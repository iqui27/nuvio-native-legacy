static void iosDestaque(const CatItem *item, int principal, float centro, int estilo,
                        int cheio, float opacidade, float opacidadePontos) {
  float limite = fminf(homeLarguraUtil(), heroLogoMaxW(estilo, cheio));
  const char *logo = principal && !detail_aberto() && !player_aberto()
                   ? heroLogoObservar(item, limite) : artehero_logo_sessao(item);
  GLuint textura = logo ? tex_obter_logo_larg_qualquer(logo, limite) : 0;
  if (principal) {
    if (!heroTempo.id[0]) heroTempoInicio(heroAtual);
    if (!strcmp(heroTempo.id, item->imdb)) {
      titulo_tempo_logo(&heroTempo, "hero", logo, textura, opacidade > 0.05f);
      if (opacidade > 0.05f) titulo_tempo_info(&heroTempo, "hero", item, 0);
    }
    if (logo) corviva_definir_logo(logo, CORVIVA_HOME);
  }
  float fim = dinHeroY() + retPt(ios_home_fileira(ios_area));
  float base = fim - retPt(2 * NV_IOS_MARGEM_PT);
  if (textura && !heroNomeLogo(item, logo, 1, desc_tmdb_idioma())) {
    float aspecto = tex_aspecto(logo);
    if (aspecto <= 0) aspecto = 1;
    float altura = fminf(retPt(NV_IOS_LOGO_ALTURA_PT) * ajustes_hero_escala_logo(), limite / aspecto);
    float largura = altura * aspecto;
    gfx_tex_aspect_atual = 0;
    gfx_rect((GfxRect){centro - largura * 0.5f, base - altura, largura, altura}, textura,
             tex_marca_escura(logo) ? GFX_MARCA : GFX_TEXTO, 0, 0, 0, 0, 1, 1, 1, opacidade);
  } else if (item->titulo[0]) {
    float escala = gfx_escala();
    float fator = retEm(retFator(0.65f), escala);
    TxtLinha titulo = txt_linha_corta(TXT_TITULO2, item->titulo, 255, 255, 255, 255, homeLarguraUtil() * fator);
    txt_desenhar_alpha(titulo, centro * fator - titulo.w * 0.5f, base * fator - titulo.h, opacidade);
    gfx_escala_sair(escala);
  }
  int total = heroNLista();
  if (total <= 1 || opacidadePontos <= 0) return;
  int quantidade = total < NV_IOS_PAGINAS ? total : NV_IOS_PAGINAS;
  int atual = heroPosDe(heroIntencao());
  if (atual < 0) atual = 0;
  int inicio = (int)anim_clamp(atual - quantidade / 2, 0, total - quantidade);
  float diametro = retPt(NV_IOS_PONTO_PT);
  float topo = fim - retPt(NV_SP_BLOCKS) - diametro * 0.5f;
  for (int indice = 0; indice < quantidade; indice++) {
    float posicao = centro + (indice - (quantidade - 1) * 0.5f) * retPt(NV_IOS_PASSO_PT);
    float alfa = indice + inicio == atual ? 1 : GFX_TOK_A(NV_C_GLASS_FG_38);
    gfx_cor((GfxRect){posicao - diametro * 0.5f, topo, diametro, diametro}, 0.5f,
            GFX_TOK_RGB(NV_C_GLASS_FG), alfa * opacidadePontos);
  }
}
