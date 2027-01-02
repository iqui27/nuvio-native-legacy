// AJUSTES · RODADA 2: FILTROS DAS FONTES EM PAGINA. A esquerda os dez filtros, com emblema
// e o que esta valendo; a direita o que cada um faz e os valores. Aceso aparece, apagado
// fica escondido. A gravacao e a de sempre (ffEscolher); aqui so a vista e as setas.
#define FI_COL (ffFoco == 0 ? 1 : ffFoco == 9 ? 2 : 3)   // frases precisam de largura; siglas nao
static const int FI_GB[] = { 0, 5, 10, 20, 40, 80 };
static const char *const FI_EMB[FF_LINHAS] = { "fcache", "fres", "fquali", "ftam", "fvis", "fsom", "fcanais", "fcodec", "flingua", "fgrupo" };
static const char *const FI_NOME[FF_LINHAS] = { "Fontes prontas", "Resolução", "Origem da cópia", "Tamanho do arquivo", "Cor e formato", "Formato do som", "Caixas de som", "Compressão", "Idiomas", "Quem publicou" };
static const char *const FI_DIZ[FF_LINHAS] = {
  "O serviço de debrid já tem o arquivo pronto, ou ainda precisa baixar. As prontas abrem na hora.",
  "Quantos pontos a imagem tem. Quanto maior, mais nítida e mais pesada.",
  "De onde o vídeo foi copiado. É o que mais muda a qualidade.",
  "Arquivos muito grandes travam em internet lenta. Acima do limite, a fonte some da lista.",
  "Recursos de cor e formato. Esconda os que a sua TV não mostra.",
  "O formato do áudio. Esconda os que a TV ou o receiver não tocam.",
  "Quantas caixas o áudio usa. Em 2.0 o som sai só pelos dois lados.",
  "Como o vídeo foi comprimido. TVs antigas não abrem todos.",
  "Uma fonte só some se todos os idiomas dela estiverem escondidos.",
  "A equipe que publicou o arquivo. Fontes desses grupos nunca aparecem." };
static const char *const FI_V_CACHE[] = { "Mostra tudo que os add-ons encontrarem.", "Só o que abre na hora.", "Só o que ainda precisa baixar." };
static const char *const FI_V_RES[] = { "4K. Para TVs 4K e internet rápida.", "Entre Full HD e 4K. Pouco comum.", "Full HD. Boa na maioria das TVs.", "HD. Leve, boa em telas menores.", "Qualidade de DVD europeu.", "Qualidade de DVD.", "Muito baixa. Só para internet bem lenta.", "O add-on não informou." };
static const char *const FI_V_QUA[] = { "Cópia fiel do disco. A melhor e a mais pesada.", "Tirada do disco e comprimida. Ótima.", "Arquivo original do streaming. Muito boa.", "Gravada da tela do streaming. Boa.", "Cópia em HD de origem variada.", "Tem legenda fixa na imagem.", "Tirada de DVD.", "Gravada da TV. Pode ter logotipo do canal.", "Filmada no cinema. Imagem e som ruins.", "Filmada no cinema, com som direto.", "Copiada do rolo de filme.", "Cópia de imprensa, às vezes com aviso na tela.", "O add-on não informou." };
static const char *const FI_V_VIS[] = { "Toca em TVs HDR10 e nas com Dolby Vision.", "Sem Dolby Vision, as cores ficam verdes ou roxas.", "HDR comum, sem Dolby Vision.", "HDR que se ajusta a cada cena.", "O HDR mais comum.", "Dolby Vision. Precisa de TV compatível.", "Mais brilho e mais cor.", "HDR usado por canais de TV.", "Mais tons de cor. TVs antigas podem não abrir.", "Precisa de TV 3D e óculos.", "Imagem mais alta, menos faixa preta.", "Imagem aumentada por inteligência artificial.", "Cor comum. Abre em qualquer TV.", "3D com um olho em cima do outro.", "3D com um olho ao lado do outro.", "O add-on não informou." };
static const char *const FI_V_AUD[] = { "Som que vem de cima e em volta.", "Dolby Digital Plus. Abre em quase tudo.", "Dolby Digital. Abre em tudo.", "Som em volta da DTS. Precisa de receiver.", "DTS sem perda. Precisa de receiver.", "DTS de alta definição.", "DTS com caixas atrás.", "Muitas TVs novas não tocam.", "Dolby sem perda. Precisa de receiver.", "Leve e bom, comum em anime.", "Sem perda, comum em shows.", "Estéreo comum. Abre em tudo.", "O add-on não informou." };
static const char *const FI_V_CAN[] = { "Sete caixas e um subwoofer.", "Seis caixas e um subwoofer.", "Cinco caixas e um subwoofer.", "Estéreo, como o da própria TV.", "O add-on não informou." };
static const char *const FI_V_COD[] = { "O mais novo e leve. Só em TVs recentes.", "O padrão do 4K. TVs de 2016 em diante.", "Abre em qualquer TV.", "Antigo. Algumas TVs não abrem.", "Antigo. Algumas TVs não abrem.", "O add-on não informou." };
static int fiCat(void) { return FF_CATEGORIA[ffFoco]; }
static int fiN(void) {
  FonteFiltroConfig cfg;
  if (ffFoco == 0) return FONTEFILTRO_CACHE_N;
  if (ffFoco == 3) return (int)(sizeof FI_GB / sizeof *FI_GB) + 1;
  if (ffFoco == 9) { fontefalha_filtro(&cfg); return cfg.grupos[0] ? 2 : 1; }
  return fontefiltro_opcoes_n(fiCat());
}
static const char *fiValorDiz(int i) {
  switch (ffFoco) {
    case 0: return FI_V_CACHE[i]; case 1: return FI_V_RES[i]; case 2: return FI_V_QUA[i]; case 4: return FI_V_VIS[i];
    case 5: return FI_V_AUD[i]; case 6: return FI_V_CAN[i]; case 7: return FI_V_COD[i];
    case 3: return i == 0 ? "Mostra arquivos de qualquer tamanho." : i == 1 ? "Séries e filmes em Full HD." : i <= 3 ? "Filmes em Full HD de boa qualidade." : i < 6 ? "Filmes em 4K." : "Abre o ajuste fino, de 1 em 1 GB.";
    case 9: return i ? "Apaga a lista de grupos escondidos." : "Nomes separados por vírgula, como YTS, RARBG.";
    default: return i == fontefiltro_opcoes_n(fiCat()) - 1 ? "O add-on não informou." : "OK mostra ou esconde este idioma.";
  }
}
static void fiValorTexto(int i, char *b, size_t n) {
  if (ffFoco == 0) snprintf(b, n, "%s", i18n(i == 0 ? "Todas" : i == 1 ? "Só as prontas" : "Só as não prontas"));
  else if (ffFoco == 3) { if (!i) snprintf(b, n, "%s", i18n("Sem limite")); else if (i == 6) snprintf(b, n, "%s", i18n("Outro valor")); else snprintf(b, n, i18n("Até %d GB"), FI_GB[i]); }
  else if (ffFoco == 9) snprintf(b, n, "%s", i18n(i ? "Limpar" : "Digitar grupos"));
  else snprintf(b, n, "%s", i18n(fontefiltro_opcao(fiCat(), i)));
}
// 1 = escolhido (cache e tamanho) ou a vista (os demais).
static int fiVale(const FonteFiltroConfig *g, int i) {
  if (ffFoco == 0) return (int)g->cache == i;
  if (ffFoco == 3) { int k; if (i < 6) return (int)g->maxGB == FI_GB[i]; for (k = 0; k < 6; k++) if ((int)g->maxGB == FI_GB[k]) return 0; return 1; }
  if (ffFoco == 9) return 1;
  return !(g->excluir[fiCat()] & fontefiltro_bit(fiCat(), i));
}
static void fiEstado(int linha, const FonteFiltroConfig *g, char *b, size_t n) {
  int k = 0;
  if (linha == 0) snprintf(b, n, "%s", i18n(g->cache == 0 ? "Todas" : g->cache == 1 ? "Só as prontas" : "Só as não prontas"));
  else if (linha == 3) { if (g->maxGB) snprintf(b, n, i18n("Até %d GB"), (int)g->maxGB); else snprintf(b, n, "%s", i18n("Sem limite")); }
  else {
    if (linha == 9) { const char *p; if (g->grupos[0]) for (k = 1, p = g->grupos; *p; p++) k += *p == ','; }
    else k = ffBits(g->excluir[FF_CATEGORIA[linha]]);
    if (!k) snprintf(b, n, "%s", i18n("Mostra tudo")); else snprintf(b, n, i18n(k == 1 ? "%d escondido" : "%d escondidos"), k);
  }
}
static void fiPont(int i, int b) {
  if (b) { fiDir = 1; ffValorFoco = i; } else { fiDir = 0; ffFoco = i; }
  ffCategoria = -1;
}
static void fiEmbDes(GfxRect r, int p, float a) { emDesenhar(pcEmbNome(FI_EMB[p]), r, r.h * 0.24f, a); }
static void fiRiscoDes(GfxRect r, int p, float a) { (void)p; gfx_cor(r, 14.0f / r.h, 0, 0, 0, 0.36f * a); }
static void fiAcesoDes(GfxRect r, int p, float a) { (void)p; gfx_cor(r, 14.0f / r.h, 1, 1, 1, 0.13f * a); }
static void fiMontar(TfCena *c) {
  float wl = 520.0f * (c->w - 80) / 1236.0f, x2 = AC_PAD + wl + 28, w2 = c->w - AC_PAD - x2, h = c->h - AC_Y - AC_PAD, passo = h / (float)FF_LINHAS, y = AC_Y, x;
  FonteFiltroConfig g;
  int i, n = fiN(), escolha = ffFoco == 0 || ffFoco == 3 || ffFoco == 9;
  char s[300];
  fontefalha_filtro(&g);
  if (ffValorFoco >= n) ffValorFoco = n - 1;
  acCabeca(c, -1, i18n("Filtros das fontes"), i18n("Escolha o que não quer ver na lista de fontes. Vale na hora, só neste perfil."));
  acCartao(c, (GfxRect){ x2, AC_Y, w2, h }, AC_NEUTRO, 0);
  acFimFundo(c);
  for (i = 0; i < FF_LINHAS; i++, y += passo) {
    GfxRect r = { AC_PAD - 12, y, wl + 12, passo - 6 };
    float yc = y + r.h * 0.5f, lv;
    int f = ffFoco == i;
    if (f && !fiDir) tfFoco(c, TFF_PLACA, r, 18); else if (f) tfLivre(c, fiAcesoDes, r, 0);
    tfLivre(c, fiEmbDes, (GfxRect){ r.x + 16, yc - 17, 54, 34 }, i);
    fiEstado(i, &g, s, sizeof s);
    lv = fminf(tfLargura(TXT_AJ_18, s), 190);
    tfTexto(c, TXT_AJ_18, s, r.x + r.w - 20, yc, 200, strcmp(s, i18n("Mostra tudo")) && strcmp(s, i18n("Sem limite")) && strcmp(s, i18n("Todas")) ? AC_FG : AC_66, TF_DIR);
    tfTexto(c, f ? TXT_G23B : TXT_AJ_ITEM, i18n(FI_NOME[i]), r.x + 88, yc, r.w - 88 - 36 - lv, AC_FG, TF_ESQ);
    tfAlvo(c, r, fiPont, NULL, i, 0);
  }
  x = x2 + 30; y = AC_Y + 30;
  tfLivre(c, fiEmbDes, (GfxRect){ x, y, 112, 70 }, ffFoco);
  tfTexto(c, TXT_G30B, i18n(FI_NOME[ffFoco]), x + 136, y + 20, w2 - 196, AC_FG, TF_ESQ);
  tfBloco(c, TXT_AJ_SUB, i18n(FI_DIZ[ffFoco]), x + 136, y + 54, w2 - 196, 27, AC_88, 3);
  y = AC_Y + 152;
  { float cw = ffFoco == 0 ? 320.0f : (w2 - 60 - 12.0f * (float)(FI_COL - 1)) / (float)FI_COL, ch = n > 15 ? 58 : 62;
    for (i = 0; i < n; i++) {
      GfxRect r = { x + (cw + 12) * (float)(i % FI_COL), y + (ch + 10) * (float)(i / FI_COL), cw, ch };
      int f = fiDir && ffValorFoco == i, on = fiVale(&g, i);
      float ic = escolha ? on && ffFoco != 9 ? 34 : 0 : 34;
      fiValorTexto(i, s, sizeof s);
      tfLivre(c, on ? fiAcesoDes : fiRiscoDes, r, 0);
      if (f) { tfLivre(c, acPapelDes, r, 0); tfFoco(c, TFF_BRANCO, r, 14); }
      if (escolha && ic > 0) tfIcone(c, "aj_check", r.x + 28, r.y + ch * 0.5f, 20, AC_FG);
      else if (!escolha) tfIcone(c, on ? "aj_eye" : "aj_eye-off", r.x + 28, r.y + ch * 0.5f, 20, f ? AC_FG : on ? AC_88 : AC_38);
      tfTexto(c, tfLargura(TXT_G21B, s) > cw - 30 - ic ? TXT_AJ_16B : TXT_G21B, s, r.x + 18 + ic, r.y + ch * 0.5f, cw - 30 - ic, f || on ? AC_FG : AC_38, TF_ESQ);
      tfAlvo(c, r, fiPont, NULL, i, 1);
    }
    if (ffFoco == 9 && g.grupos[0]) {
      tfTexto(c, TXT_AJ_18, i18n("Escondidos agora"), x, y + ch + 48, w2 - 60, AC_66, TF_ESQ);
      tfBloco(c, TXT_AJ_TEXTO, g.grupos, x, y + ch + 82, w2 - 60, 31, AC_FG, 6);
    } }
  y = AC_Y + h - 40;
  if (fiDir) {
    fiValorTexto(ffValorFoco, s, sizeof s);
    tfTexto(c, TXT_G21B, s, x, y - 14, w2 - 60, AC_FG, TF_ESQ);
    tfTexto(c, TXT_AJ_SUB, i18n(fiValorDiz(ffValorFoco)), x, y + 16, w2 - 60, AC_88, TF_ESQ);
  } else {
    tfIcone(c, escolha ? "aj_check" : "aj_eye-off", x + 11, y + 4, 22, AC_66);
    tfTexto(c, TXT_AJ_SUB, i18n(escolha ? "OK entra nas opções." : "OK entra nas opções. O que ficar apagado some da lista."), x + 34, y + 4, w2 - 94, AC_66, TF_ESQ);
  }
}
static void fiEvento(SDL_Keycode k) {
  int n = fiN(), i = ffValorFoco;
  ffCategoria = -1;
  if (uxVoltar(k) || k == SDLK_DELETE) { if (fiDir) fiDir = 0; else ffVoltar(); return; }
  if (!fiDir) {
    if (k == SDLK_LEFT) { ffVoltar(); return; }
    if (k == SDLK_UP) { if (ffFoco > 0) { ffFoco--; ffValorFoco = 0; } else r2Bater(-1); }
    else if (k == SDLK_DOWN) { if (ffFoco + 1 < FF_LINHAS) { ffFoco++; ffValorFoco = 0; } else r2Bater(1); }
    else if (k == SDLK_RIGHT || uxOk(k)) {
      FonteFiltroConfig g;
      fontefalha_filtro(&g); fiDir = 1; ffValorFoco = 0;
      if (ffFoco == 0 || ffFoco == 3) for (i = 0; i < fiN(); i++) if (fiVale(&g, i)) ffValorFoco = i;
    }
    return;
  }
  if (k == SDLK_LEFT) { if (i % FI_COL) ffValorFoco--; else fiDir = 0; }
  else if (k == SDLK_RIGHT) { if (i % FI_COL < FI_COL - 1 && i + 1 < n) ffValorFoco++; }
  else if (k == SDLK_UP) { if (i >= FI_COL) ffValorFoco -= FI_COL; }
  else if (k == SDLK_DOWN) { if (i / FI_COL < (n - 1) / FI_COL) ffValorFoco = i + FI_COL < n ? i + FI_COL : n - 1; }
  else if (uxOk(k)) {
    if (ffFoco == 9 && i) { ffGruposDefinir(""); ffValorFoco = 0; }
    else if (ffFoco == 9 || (ffFoco == 3 && i == 6)) ffEscolher();
    else if (ffFoco == 3) {
      FonteFiltroConfig g;
      fontefalha_filtro(&g); g.maxGB = (unsigned)FI_GB[i];
      if (!fontefalha_filtro_definir(&g)) uxNotificar("Não foi possível salvar. O valor anterior foi mantido.");
      else { sync_proteger_ajustes_locais(); uxNotificar("Ajuste salvo nesta TV."); }
    } else { ffCategoria = fiCat(); ffEscolher(); ffCategoria = -1; }
  }
}
