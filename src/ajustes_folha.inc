// AS FOLHAS DOS AJUSTES NA TV (pranchas do Fluxo 08 de 22/12): Buscar,
// Predefinições, Aplicar, Diferentes do padrão, Vincular, Apoiar e as perguntas.
//
// O estado e o evento de cada uma continuam onde estavam; aqui so se monta a
// cena (folhatv.h) do que estiver aberto. Quem desenhava a modal antiga passa por
// ajFolhaPedir/ajFolhaPergunta: o ULTIMO pedido do quadro e a folha em cena, e um
// quadro sem pedido fecha a que estava aberta.
enum { AF_NADA = 0, AF_PERGUNTA, AF_ACOES, AF_BUSCA, AF_PRESETS, AF_DIF, AF_VINCULO, AF_APOIO, AF_TECLADO,
       AF_FILEIRAS, AF_FILTROS, AF_ORDEM, AF_PERMITIDOS, AF_HEROCAT, AF_PERFIL, AF_CONTAS, AF_GUIA };
#define AF_FG   NV_C_GLASS_FG
#define AF_88   NV_C_GLASS_FG_88
#define AF_66   NV_C_GLASS_FG_66
#define AF_38   NV_C_GLASS_FG_38
static int afPedido, afEtapa, afQuadro, afVista;
static void ajFolhaPedir(int id, int etapa) { afPedido = id; afEtapa = etapa; }
// Com a folha (daqui ou do assistente de servidores) a linha de tras perde a placa do foco.
static int ajFolhaVisivel(void) { return tfVisivel(&ajFolha) || (triBladeLayout() && ((srvsetup_aberto() && !srvsetup_na_pagina()) || addonguia_aberto())); }
// O OK so vale quando a folha ja chegou; a mesma regra vale para o ponteiro.
static int ajFolhaAbrindo(void) { return ajFolha.aberta && ajFolha.p5.estado == M21_ABRINDO && ajFolha.p5.p < 0.8f; }

// --- PECAS -----------------------------------------------------------------------------
static void afPontFocar(int i, int b);
// A linha da folha: icone, titulo, apoio, valor e o chevron. Nada tem fundo fora do foco.
static void afLinha(TfCena *c, float y, float h, int foco, const char *icone, const char *tit, const char *sub,
                    const char *val, int chev, int i) {
  float x = icone ? 94 : 52, fim = c->w - 53 - (chev ? 32 : 0), yc = y + h * 0.5f, lv = 0;
  if (foco) tfFoco(c, TFF_LINHA, (GfxRect){ 32, y, c->w - 64, h }, TF_R_LINHA);
  tfAlvo(c, (GfxRect){ 32, y, c->w - 64, h }, afPontFocar, NULL, i, 0);
  if (icone) tfIcone(c, icone, 65, yc, 24, AF_FG);
  if (chev) tfIcone(c, "aj_chevron-right", c->w - 63, yc, 20, AF_66);
  if (val && val[0]) { lv = fminf(tfLargura(TXT_VOD_22M, val), c->w * 0.4f); tfTexto(c, TXT_VOD_22M, val, fim, yc, lv + 1, AF_66, TF_DIR); lv += 20; }
  if (sub && sub[0]) {
    tfTexto(c, TXT_VOD_22M, tit, x, yc - 12, fim - lv - x, AF_FG, TF_ESQ);
    tfTexto(c, TXT_VOD_16M, sub, x, yc + 14, fim - lv - x, AF_66, TF_ESQ);
  } else tfTexto(c, TXT_VOD_22M, tit, x, yc, fim - lv - x, AF_FG, TF_ESQ);
}
static void afBotoes2(TfCena *c, float y, const char *a, const char *b, int foco) {
  float w = (c->w - 96 - 12) * 0.5f;
  tfBotao(c, 48, y, w, TF_BOTAO_H, a, NULL, TFF_BRANCO, foco == 0, 1, afPontFocar, NULL, 0, 0);
  tfBotao(c, 48 + w + 12, y, w, TF_BOTAO_H, b, NULL, TFF_BRANCO, foco == 1, 1, afPontFocar, NULL, 1, 0);
}

// --- A PERGUNTA (840) ------------------------------------------------------------------
static struct {
  char tit[220], txt[640], de[96], para[96], sim[96], nao[96], aviso[160];
  int alerta, temDe, foco, usb;
  PonteiroFn focar;
} afP;
static void ajFolhaPergunta(int alerta, const char *pergunta, const char *texto, const char *de, const char *para,
                            const char *sim, const char *nao, int focoSim, PonteiroFn focar) {
  int foco = nao ? !focoSim : 0;
  if (afP.foco != foco || strcmp(afP.tit, i18n(pergunta))) afSujo = 1;
  snprintf(afP.tit, sizeof afP.tit, "%s", i18n(pergunta));
  snprintf(afP.txt, sizeof afP.txt, "%s", i18n(texto ? texto : ""));
  snprintf(afP.de, sizeof afP.de, "%s", de ? i18n(de) : "");
  snprintf(afP.para, sizeof afP.para, "%s", para ? i18n(para) : "");
  snprintf(afP.sim, sizeof afP.sim, "%s", i18n(sim));
  snprintf(afP.nao, sizeof afP.nao, "%s", nao ? i18n(nao) : "");
  afP.alerta = alerta; afP.temDe = de != NULL; afP.foco = foco; afP.focar = focar; afP.usb = 0; afP.aviso[0] = 0;
  ajFolhaPedir(AF_PERGUNTA, (int)(pvMistura(2166136261u, afP.tit) & 0xffff));
}
static void afUsbDesenhar(GfxRect r, int p, float a) {
  float g = gfx_opacidade_grupo;
  (void)p;
  gfx_opacidade_grupo = g * a;
  ajUsbPainel(r.x, r.y, r.w, 1);
  gfx_opacidade_grupo = g;
}
static void afPontDep(int sim, int b) { (void)b; afDepFoco = !sim; afSujo = 1; }
static void ajFolhaAviso(const char *t) { snprintf(afP.aviso, sizeof afP.aviso, "%s", i18n(t)); }
static void ajFolhaDependencia(const AjModalSnap *s) {
  ajFolhaPergunta(0, s->titulo, s->depUsb ? "" : s->texto, NULL, NULL, s->depTemReq ? "Ver o ajuste necessário" : "Fechar",
                  s->depTemReq ? "Fechar" : NULL, !afDepFoco, afPontDep);
  afP.usb = s->depUsb;
}
static void afMontarPergunta(void) {
  TfCena *c = tfMontar(&ajFolha, AF_PERGUNTA, afEtapa, TF_PERGUNTA, afP.tit, 1);
  float y = 126;
  if (afP.usb) { float h = ajUsbPainel(0, 0, c->w - 96, 0); tfLivre(c, afUsbDesenhar, (GfxRect){ 48, 108, c->w - 96, h }, 0); y = 108 + h - 14; }
  else if (afP.txt[0]) {
    float x = 48;
    if (afP.alerta) { tfIcone(c, "aj_triangle-alert", 60, y, 24, NV_C_PRESSURE_WARN); x = 84; }
    y += 29.0f * (float)(tfBloco(c, TXT_VOD_21R, afP.txt, x, y, c->w - 48 - x, 29, AF_FG, 8) - 1);
  } else y = 68;
  if (afP.temDe) {
    float x = 48, lar = tfLargura(TXT_VOD_21R, afP.de);
    y += 52;
    if (lar > 330) lar = 330;
    tfTexto(c, TXT_VOD_21R, afP.de, x, y, lar + 1, AF_66, TF_ESQ); x += lar + 28;
    tfIcone(c, "aj_arrow-right", x, y, 20, AF_66); x += 24;
    tfTexto(c, TXT_VOD_21B, afP.para, x, y, c->w - 48 - x, AF_FG, TF_ESQ);
  }
  if (afP.aviso[0]) { y += 44; tfTexto(c, TXT_VOD_16M, afP.aviso, 48, y, c->w - 96, AF_66, TF_ESQ); }
  y += 53;
  if (afP.nao[0]) {
    float w = (c->w - 96 - 12) * 0.5f;
    tfBotao(c, 48, y, w, TF_BOTAO_H, afP.sim, NULL, TFF_BRANCO, afP.foco == 0, 1, afP.focar, NULL, 1, 0);
    tfBotao(c, 48 + w + 12, y, w, TF_BOTAO_H, afP.nao, NULL, TFF_BRANCO, afP.foco == 1, 1, afP.focar, NULL, 0, 0);
  } else tfBotao(c, 48, y, 0, TF_BOTAO_H, afP.sim, NULL, TFF_BRANCO, 1, 1, afP.focar, NULL, 1, 0);
  tfPronta(&ajFolha, y + TF_BOTAO_H + 43);
}

// --- AS ACOES DE UMA LINHA (chave, servidor) ---------------------------------------------
static struct { char tit[220], sub[512], rot[3][128], ico[3][40]; int n, foco; PonteiroFn focar; } afA;
static void ajFolhaAcoes(const AjModalSnap *s, PonteiroFn focar) {
  int i;
  if (afA.foco != s->sheetFoco || afA.n != s->sheetN) afSujo = 1;
  snprintf(afA.tit, sizeof afA.tit, "%s", i18n(s->titulo));
  snprintf(afA.sub, sizeof afA.sub, "%s", i18n(s->texto));
  for (i = 0; i < s->sheetN && i < 3; i++) { snprintf(afA.rot[i], 128, "%s", i18n(s->sheetRot[i])); snprintf(afA.ico[i], 40, "%s", s->sheetIco[i]); }
  afA.n = i; afA.foco = s->sheetFoco; afA.focar = focar;
  ajFolhaPedir(AF_ACOES, 0);
}
static void afMontarAcoes(void) {
  TfCena *c = tfMontar(&ajFolha, AF_ACOES, 0, TF_CURTA, afA.tit, 0);
  float y = TF_CORPO;
  int i;
  if (afA.sub[0]) { tfTexto(c, TXT_VOD_16M, afA.sub, 32, 90, c->w - 64, AF_66, TF_ESQ); y = 115; }
  for (i = 0; i < afA.n; i++, y += 74) {
    if (i == afA.foco) tfFoco(c, TFF_LINHA, (GfxRect){ 32, y, c->w - 64, 72 }, TF_R_LINHA);
    tfAlvo(c, (GfxRect){ 32, y, c->w - 64, 72 }, afA.focar, NULL, i, 0);
    tfIcone(c, afA.ico[i], 65, y + 36, 24, AF_FG);
    tfTexto(c, TXT_VOD_22M, afA.rot[i], 94, y + 36, c->w - 53 - 94, AF_FG, TF_ESQ);
  }
  tfPronta(&ajFolha, y + 24);
}

// --- PIN: de quem e --------------------------------------------------------------------
static void afAvatar(GfxRect r, int i, float a) {
  const ContaPerfil *p = perfis_item(i);
  unsigned cor = NV_C_AVATAR_VIOLET, rgb;
  char ini[8] = "";
  size_t n = 1;
  if (!p) return;
  if (p->avatarUrl[0]) {
    GLuint foto = tex_obter_larg(p->avatarUrl, r.w);
    if (foto) {
      float asp = gfx_tex_aspect_atual;
      gfx_tex_aspect_atual = tex_aspecto(p->avatarUrl);
      gfx_rect(r, foto, GFX_AVATAR, 0, 0, 0, 0, 1, 1, 1, a);
      gfx_tex_aspect_atual = asp;
      return;
    }
  }
  if (p->corHex[0] == '#' && sscanf(p->corHex + 1, "%6x", &rgb) == 1) cor = (rgb << 8) | 255u;
  gfx_cor(r, 0.5f, GFX_TOK_RGB(cor), a);
  while (n < sizeof ini - 1 && ((unsigned char)p->nome[n] & 192) == 128) n++;
  memcpy(ini, p->nome, n);
  if (n == 1) ini[0] = (char)toupper((unsigned char)ini[0]);
  { TxtLinha t = txt_linha_bruta(r.w > 100.0f ? TXT_VOD_52B : TXT_VOD_22B, ini, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255);
    txt_desenhar_alpha(t, r.x + (r.w - t.w) * 0.5f, r.y + (r.h - t.h) * 0.5f, a); }
}
static void ajPinDono(int indice) {
  int i;
  for (i = 0; i < perfis_n(); i++) { const ContaPerfil *p = perfis_item(i); if (p && p->indice == indice) { teclado_folha_dono(p->nome, afAvatar, i); return; } }
  teclado_folha_dono("", NULL, 0);
}

// --- BUSCAR (N-12, N-13) -----------------------------------------------------------------
// Mais buscados sao fixos: os quatro que a prancha mostra, com o valor de hoje so na busca.
static const int AF_COMUNS[4] = { AJ_LEG1_TAMANHO, AJ_QUALIDADE, AJ_TEMA, AJ_FIL_ORDEM };
enum { AF_BUSCA_MAX = 60 };
static AjusteBuscaResultado *afBR;
static int afBN, afBFoco, afBDigita;   // foco: 0 o campo, 1 o celular (vazio), depois as linhas
static char afBTxt[96];
static int afBuscaCelular(void) { return !afBTxt[0] && celb_digitar_disponivel(); }
static int afBuscaTotal(void) { return 1 + afBuscaCelular() + (afBTxt[0] ? afBN ? afBN : 1 : 4); }   // sem resultado: a linha do Sense
static void afBuscaRodar(void) {
  if (!afBR) afBR = calloc(AF_BUSCA_MAX, sizeof *afBR);
  afBN = afBR && afBTxt[0] ? ajustes_buscar(afBTxt, afBR, AF_BUSCA_MAX) : 0;
}
static void afBuscaAbrir(void) { afBTxt[0] = 0; afBFoco = 0; afBDigita = 0; afBuscaRodar(); triUtilAbrir(TRI_U_BUSCA); }
static void afBuscaVoltar(void) { int f = afBFoco; triUtilAbrir(TRI_U_BUSCA); afBuscaRodar(); afBFoco = f < afBuscaTotal() ? f : 0; }
#define AF_ALFA_FRASE "abcdefghijklmnopqrstuvwxyz0123456789 ?-"   // com espaco: aqui se escrevem palavras
static void afBuscaDigitar(int celular) {
  afBDigita = 1;
  teclado_abrir_com("Buscar ajuste", "Digite o nome de um ajuste", 40, AF_ALFA_FRASE, afBTxt);
  teclado_aceitar_utf8(1);
  teclado_permitir_vazio(1);
  if (celular) teclado_celular_abrir();
}
static int gtBuscaTeclado(int r), seTeclado(int r);
static void seVoltarAqui(void), sePerguntar(const char *s);
static void gtBuscaVoltar(void);
static int afBuscaTeclado(int r) {   // o que veio do teclado; 1 = era da busca
  if (gtBuscaTeclado(r) || seTeclado(r)) return 1;
  if (!afBDigita || r == TECLADO_NADA) return 0;
  afBDigita = 0;
  if (r == TECLADO_PRONTO) {
    snprintf(afBTxt, sizeof afBTxt, "%s", teclado_texto());
    afBuscaRodar();
    afBFoco = afBTxt[0] ? 1 : 0;
  }
  teclado_esquecer();
  return 1;
}
static void afIrPara(int op, int sub, int origem) {
  triUtil = TRI_U_NADA; triLinha = triAcao = 0;
  ajAbrirPedido(op, sub);
  uxVeioBusca = 1; uxBuscaLocal = origem;
}
static int triBuscaFolhaEvento(SDL_Keycode k) {
  int n = afBuscaTotal(), base = 1 + afBuscaCelular();
  if (uxVoltar(k)) { triUtilFechar(); return 1; }
  if (k == SDLK_UP) { if (afBFoco > 0) afBFoco--; return 1; }
  if (k == SDLK_DOWN) { if (afBFoco + 1 < n) afBFoco++; return 1; }
  if (!uxOk(k)) return 1;
  if (afBFoco == 0) afBuscaDigitar(0);
  else if (afBFoco < base) afBuscaDigitar(1);
  else if (afBTxt[0] && !afBN) { triUtil = TRI_U_NADA; tourAbrir(); sePerguntar(afBTxt); }
  else if (afBTxt[0]) { if (afBFoco - base < afBN) afIrPara(afBR[afBFoco - base].op, afBR[afBFoco - base].subacao, 1); }
  else afIrPara(AF_COMUNS[afBFoco - base], 0, 1);
  return 1;
}
static void afMontarBusca(void) {
  TfCena *c = tfMontar(&ajFolha, AF_BUSCA, afBTxt[0] != 0, TF_LISTA, i18n("Buscar ajuste"), 0);
  int base = 1 + afBuscaCelular(), n = afBTxt[0] ? afBN : 4, i;
  float y, jan, total;
  char t[340];
  tfCampo(c, (GfxRect){ 32, 84, c->w - 64, 64 }, "aj_search", afBTxt, i18n("Digite o nome de um ajuste"), afBFoco == 0, TFF_LINHA);
  tfAlvo(c, (GfxRect){ 32, 84, c->w - 64, 64 }, afPontFocar, NULL, 0, 0);
  if (afBTxt[0]) {
    if (n) { int vis = afBFoco > 5 ? afBFoco : n < 5 ? n : 5; snprintf(t, sizeof t, i18n(n == 1 ? "%d de %d resultado" : "%d de %d resultados"), vis, n); }
    else snprintf(t, sizeof t, "%s", i18n("Nenhum ajuste com esse nome."));
    tfTexto(c, TXT_VOD_16M, t, 32, 178, c->w - 64, AF_66, TF_ESQ);
    y = n ? 207 : 178 - 24;
  } else {
    y = 156;
    if (base > 1) { tfBotao(c, 32, 168, 0, TF_BOTAO_H, i18n("Digitar pelo celular"), "aj_smartphone", TFF_LINHA, afBFoco == 1, 1, afPontFocar, NULL, 1, 0); y = 236; }
    tfTexto(c, TXT_VOD_16M, i18n("Mais buscados"), 32, y + 22, c->w - 64, AF_66, TF_ESQ);
    y += 51;
  }
  total = n * 82 - 2; jan = fminf(total, 5 * 82 - 2);
  jan = fminf(jan, tfMaxH(&ajFolha) - y - 24);
  if (total < 0) total = 0;
  if (n) {
    tfRolaIni(c, y, y + jan);
    for (i = 0; i < n; i++) {
      const char *tit, *sub, *val = "";
      if (afBTxt[0]) {
        tit = afBR[i].titulo; sub = afBR[i].caminho; val = afBR[i].valor;
        if (afBR[i].avancado) { snprintf(t, sizeof t, "%s · %s", sub, i18n("avançada")); sub = t; }
      } else {
        int op = AF_COMUNS[i];
        const char *b = uxBloco(op);
        tit = i18n(op == AJ_LEG1_TAMANHO ? "Tamanho da legenda" : rotuloOpcao(op));
        snprintf(t, sizeof t, "%s%s%s", i18n(uxCaminho(op)), b[0] ? " › " : "", b[0] ? i18n(b) : ""); sub = t;
      }
      afLinha(c, y + i * 82, 80, afBFoco == base + i, "aj_corner-down-right", tit, sub, val, 0, base + i);
    }
    tfRolaFim(c, total);
  }
  if (afBTxt[0] && !n) { afLinha(c, y + 34, 80, afBFoco == base, "aj_sparkles", i18n("Pergunte ao Sense"), i18n("Entende frases, como “a legenda está pequena”"), "", 0, base); y += 108; }
  tfPronta(&ajFolha, y + (n ? jan : 24) + 22);
}

// --- PREDEFINICOES (N-14) e APLICAR (N-15) ---------------------------------------------------
static void afMontarPresets(void) {
  TfCena *c = tfMontar(&ajFolha, AF_PRESETS, 0, TF_LISTA, i18n("Predefinições"), 0);
  int i, n;
  float y = 123, jan, total;
  ajPenSavedLoad();
  n = ajPenSavedCount;
  total = 4 * 82 + 57 + (n ? n * 82 : 48);
  jan = fminf(total, tfMaxH(&ajFolha) - 123 - 90);
  tfTexto(c, TXT_VOD_16M, i18n("Prontas"), 32, 94, 400, AF_66, TF_ESQ);
  tfRolaIni(c, y, y + jan);
  for (i = 0; i < TRI_PRESET_N; i++, y += 82)
    afLinha(c, y, 80, triLinha == i, "aj_wand-sparkles", i18n(AJ_PEN_PRESET_NAMES[i]), i18n(TRI_PRESET_DESC[i]), triPresetCombina(i) ? i18n("em uso") : "", 1, i);
  tfTexto(c, TXT_VOD_16M, i18n("Suas predefinições"), 32, y + 28, 500, AF_66, TF_ESQ);
  y += 57;
  if (!n) { tfTexto(c, TXT_VOD_22M, i18n("Nenhuma salva neste perfil."), 52, y + 15, c->w - 104, AF_88, TF_ESQ); y += 63 + 16; }
  for (i = 0; i < n; i++, y += 82) {
    char lang[96], size[96], resumo[240];
    int audio = ajPenSavedValues[i][AJ_AUD_LINGUA], scale = ajPenSavedValues[i][AJ_LEG1_TAMANHO], f = triLinha == TRI_PRESET_N + i;
    uxValorTexto(AJ_AUD_LINGUA, audio >= 0 ? audio : uxValorAtual(AJ_AUD_LINGUA), lang, sizeof lang);
    uxValorTexto(AJ_LEG1_TAMANHO, scale >= 0 ? scale : uxValorAtual(AJ_LEG1_TAMANHO), size, sizeof size);
    snprintf(resumo, sizeof resumo, i18n("Áudio: %s · Legenda: %s"), lang, size);
    afLinha(c, y, 80, f, "aj_bookmark", ajPenSavedNames[i], resumo, "", !f, TRI_PRESET_N + i);
    if (f) {   // a linha em foco mostra o que a DIREITA alcanca
      GfxRect ex = { c->w - 32 - 16 - 48, y + 16, 48, 48 };
      if (triAcao) tfFoco(c, TFF_BRANCO, ex, 24);
      tfIcone(c, "aj_trash-2", ex.x + 24, y + 40, 22, triAcao ? NV_C_OSK_FOCUS_INK : AF_66);
      tfAlvo(c, ex, afPontFocar, NULL, TRI_PRESET_N + i, 1);
    }
  }
  tfRolaFim(c, total);
  y = 123 + jan + (n ? 6 : 0);
  tfBotao(c, 32, y, 0, TF_BOTAO_H, i18n("Salvar o estado atual"), "aj_plus", TFF_LINHA, triLinha == TRI_PRESET_N + n, 1, afPontFocar, NULL, TRI_PRESET_N + n, 0);
  tfPronta(&ajFolha, y + TF_BOTAO_H + 24);
}
static void afMontarRevisao(void) {
  char tit[160], t[200], antes[160], depois[160];
  TfCena *c;
  int i;
  float y, jan, passo = 35, total = rvN * passo, max;
  if (triUtilVolta == TRI_U_DIF) snprintf(tit, sizeof tit, "%s", i18n("Restaurar tudo?"));
  else if (triUtilLinhaVolta < TRI_PRESET_N) snprintf(tit, sizeof tit, i18n("Aplicar «%s»?"), i18n(AJ_PEN_PRESET_NAMES[triUtilLinhaVolta < 0 ? 0 : triUtilLinhaVolta]));
  else snprintf(tit, sizeof tit, i18n("Aplicar «%s»?"), triUtilLinhaVolta - TRI_PRESET_N < ajPenSavedCount ? ajPenSavedNames[triUtilLinhaVolta - TRI_PRESET_N] : "");
  c = tfMontar(&ajFolha, AF_PRESETS, 1, TF_PERGUNTA, tit, 1);
  snprintf(t, sizeof t, i18n(rvN == 1 ? "%d ajuste muda neste perfil. Os outros ficam como estão." : "%d ajustes mudam neste perfil. Os outros ficam como estão."), rvN);
  y = 126 + 29.0f * (float)(tfBloco(c, TXT_VOD_21R, t, 48, 126, c->w - 96, 29, AF_FG, 3) - 1) + 52 - passo * 0.5f;
  max = floorf((tfMaxH(&ajFolha) - y - 140) / passo) * passo;
  jan = fminf(total, fmaxf(passo * 4, max));
  tfRolaIni(c, y, y + jan);
  for (i = 0; i < rvN; i++) {
    float yc = y + passo * ((float)i + 0.5f);
    uxValorTexto(rvOps[i], rvAntes[i], antes, sizeof antes);
    uxValorTexto(rvOps[i], rvDepois[i], depois, sizeof depois);
    tfTexto(c, TXT_VOD_21R, i18n(rotuloOpcao(rvOps[i])), 48, yc, 340, AF_FG, TF_ESQ);
    tfTexto(c, TXT_VOD_21R, antes, 404, yc, 162, AF_66, TF_ESQ);
    tfIcone(c, "aj_arrow-right", 583, yc, 20, AF_66);
    tfTexto(c, TXT_VOD_21B, depois, 606, yc, c->w - 48 - 606, AF_FG, TF_ESQ);
    if (!triAcao && i == triLinha) tfFoco(c, TFF_LINHA, (GfxRect){ 36, yc - passo * 0.5f, c->w - 72, passo }, 10);
  }
  tfRolaFim(c, total);
  y += jan + 53 - passo * 0.5f;
  afBotoes2(c, y, i18n("Aplicar mudanças"), i18n("Manter como está"), triAcao == 2 ? 1 : triAcao == 1 ? 0 : -1);
  tfPronta(&ajFolha, y + TF_BOTAO_H + 43);
}

// --- DIFERENTES DO PADRAO (N-16) --------------------------------------------------------
static int triDifFolhaEvento(SDL_Keycode k) {
  int feito = !uxNDifs, acoes = feito ? 1 + (rvUndoN > 0) : 1 + (rvUndoN > 0);
  if (uxVoltar(k)) { triUtilFechar(); return 1; }
  if (feito && !triAcao) triAcao = 1;
  if (triAcao) {
    if (k == SDLK_UP && !feito) { triAcao = 0; return 1; }
    if (k == SDLK_LEFT && triAcao > 1) triAcao--;
    if (k == SDLK_RIGHT && triAcao < acoes) triAcao++;
    if (!uxOk(k)) return 1;
    if (triAcao == 2) { if (rvDesfazer()) { uxListarDiferencas(); uxDifFoco = 0; uxNotificar("Desfeito."); } triAcao = 0; }
    else if (feito) triUtilFechar();
    else if (rvPrepararReset()) { triUtilVolta = TRI_U_DIF; triUtilLinhaVolta = 0; triRevisaoEntrar(); }
    else uxNotificar("Tudo já está no padrão.");
    return 1;
  }
  if (k == SDLK_UP && uxDifFoco > 0) uxDifFoco--;
  if (k == SDLK_DOWN) { if (uxDifFoco + 1 < uxNDifs) uxDifFoco++; else triAcao = 1; }
  if (uxOk(k)) afIrPara(uxDifs[uxDifFoco], 0, 2);   // a linha leva a pagina dela; Voltar devolve a folha
  return 1;
}
static void afSenseMarca(GfxRect r, int p, float a) { (void)p; pgSenseIc(r.x + r.w * 0.5f, r.y + r.h * 0.5f, r.w, a); }
static void afMontarDif(void) {
  int feito = !uxNDifs, i;
  TfCena *c = tfMontar(&ajFolha, AF_DIF, feito, TF_LISTA, i18n("Diferentes do padrão"), 0);
  char t[260];
  float y = 115, jan;
  if (feito) {
    int n;
    tfTexto(c, TXT_VOD_28B, i18n("Tudo no padrão"), 52, 105, c->w - 104, AF_FG, TF_ESQ);
    if (!rvUndoN) snprintf(t, sizeof t, "%s", i18n("Nenhum ajuste deste perfil está diferente do padrão."));
    else if (rvSenseN == 1) snprintf(t, sizeof t, i18n("%d ajustes voltaram ao padrão, 1 deles mudado pelo Sense. Agora contam como edição sua."), rvVoltaram);
    else if (rvSenseN) snprintf(t, sizeof t, i18n("%d ajustes voltaram ao padrão, %d deles mudados pelo Sense. Agora contam como edição sua."), rvVoltaram, rvSenseN);
    else snprintf(t, sizeof t, i18n(rvVoltaram == 1 ? "%d ajuste voltou ao padrão. Agora conta como edição sua." : "%d ajustes voltaram ao padrão. Agora contam como edição sua."), rvVoltaram);
    n = tfBloco(c, TXT_VOD_21R, t, 52, 149, c->w - 104, 29, AF_88, 4);
    y = 187 + 29.0f * (float)(n - 1);
    { float w = tfBotao(c, 32, y, 0, TF_BOTAO_H, i18n("Fechar"), NULL, TFF_BRANCO, triAcao != 2, 1, afPontFocar, NULL, 0, 1);
      if (rvUndoN) tfBotao(c, 32 + w + 12, y, 0, TF_BOTAO_H, i18n("Desfazer"), "aj_undo-2", TFF_BRANCO, triAcao == 2, 1, afPontFocar, NULL, 0, 2); }
    tfPronta(&ajFolha, y + TF_BOTAO_H + 24);
    return;
  }
  snprintf(t, sizeof t, i18n(uxNDifs == 1 ? "%d ajuste diferente do padrão neste perfil" : "%d ajustes diferentes do padrão neste perfil"), uxNDifs);
  tfTexto(c, TXT_VOD_16M, t, 32, 91, c->w - 64, AF_66, TF_ESQ);
  jan = fminf(uxNDifs * 86 - 2, tfMaxH(&ajFolha) - 115 - 32 - 84);
  tfRolaIni(c, y, y + jan);
  for (i = 0; i < uxNDifs; i++) {
    int op = uxDifs[i], f = !triAcao && i == uxDifFoco;
    char de[160], para[160];
    float yl = y + i * 86, x = 52, fim = c->w - 91, w;
    if (f) tfFoco(c, TFF_LINHA, (GfxRect){ 32, yl, c->w - 64, 84 }, TF_R_LINHA);
    tfAlvo(c, (GfxRect){ 32, yl, c->w - 64, 84 }, afPontFocar, NULL, i, 0);
    tfIcone(c, "aj_chevron-right", c->w - 63, yl + 42, 20, AF_66);
    if (ajSenseMarcaValor(op) == 1) {
      const char *s = i18n("Nuvio Sense, Avaliar TV");
      w = tfLargura(TXT_VOD_16M, s);
      tfTexto(c, TXT_VOD_16M, s, fim, yl + 42, w + 1, AF_FG, TF_DIR);
      tfLivre(c, afSenseMarca, (GfxRect){ fim - w - 26, yl + 32, 18, 18 }, 0);
      fim -= w + 44;
    }
    uxValorTexto(op, uxValorPadrao(op), de, sizeof de);
    uxValorTexto(op, uxValorAtual(op), para, sizeof para);
    tfTexto(c, TXT_VOD_22M, i18n(rotuloOpcao(op)), x, yl + 30, fim - x, AF_FG, TF_ESQ);
    w = fminf(tfLargura(TXT_VOD_16M, de), 220);
    tfTexto(c, TXT_VOD_16M, de, x, yl + 58, w + 1, AF_66, TF_ESQ); x += w + 17;
    tfIcone(c, "aj_arrow-right", x, yl + 58, 14, AF_66); x += 16;
    tfTexto(c, TXT_VOD_16M, para, x, yl + 58, fim - x, AF_FG, TF_ESQ);
  }
  tfRolaFim(c, uxNDifs * 86 - 2);
  y += jan + 16;
  { float w = tfBotao(c, 32, y, 0, TF_BOTAO_H, i18n("Restaurar tudo"), "aj_rotate-ccw", TFF_LINHA, triAcao == 1, 1, afPontFocar, NULL, 0, 1);
    if (rvUndoN) tfBotao(c, 32 + w + 12, y, 0, TF_BOTAO_H, i18n("Desfazer"), "aj_undo-2", TFF_LINHA, triAcao == 2, 1, afPontFocar, NULL, 0, 2); }
  tfPronta(&ajFolha, y + TF_BOTAO_H + 24);
}

// --- VINCULAR (I-30, I-42, I-79, I-80) -------------------------------------------------------
static struct { char serv[60], cod[64], url[620], falha[200]; int espera; } afV;
static int afVFoco;
static void ajFolhaVinculo(const char *serv, const char *cod, const char *url, const char *falha, int espera) {
  int e = falha && falha[0] ? 2 : cod && cod[0] ? 1 : 0;
  if (cod && cod[0] ? strcmp(afV.cod, cod) : !e && afV.cod[0]) afSujo = 1;
  if ((e == 2) != (afV.falha[0] != 0)) { afSujo = 1; afVFoco = 0; }
  snprintf(afV.serv, sizeof afV.serv, "%s", serv);
  if (e == 1 || (cod && cod[0]) || !e) snprintf(afV.cod, sizeof afV.cod, "%s", cod ? cod : "");
  snprintf(afV.url, sizeof afV.url, "%s", url ? url : "");
  snprintf(afV.falha, sizeof afV.falha, "%s", !falha ? "" : !strcmp(falha, "o código expirou") ? "O código expirou." : falha);
  afV.espera = espera;
  ajFolhaPedir(AF_VINCULO, 0);
}
static void afMontarVinculo(void) {
  char t[200], e[200];
  TfCena *c;
  int erro = afV.falha[0] != 0, rest = -1, cheio = 0;
  const char *p = strstr(afV.url, "://");
  float dy = erro ? 10 : 0, k = 0;
  snprintf(t, sizeof t, i18n("Vincular %s"), i18n(!strcmp(afV.serv, "o Jellyfin") ? "Jellyfin" : !strcmp(afV.serv, "o Plex") ? "Plex" : afV.serv));
  c = tfMontar(&ajFolha, AF_VINCULO, 0, TF_CURTA, t, 0);
  tfQr(c, afV.url, 32, 84, 180, erro ? 0.3f : 1);
  snprintf(e, sizeof e, "%s", p ? p + 3 : afV.url);
  tfTexto(c, TXT_VOD_22M, e, 244, 107 + dy, 364, AF_88, TF_ESQ);
  if (afV.cod[0]) tfTexto(c, TXT_VOD_52B, afV.cod, 244, 163 + dy, 364, erro ? AF_38 : AF_FG, TF_ESQ);
  if (!strcmp(afV.serv, "Trakt")) rest = traktauth_restante_s(&cheio);
  else if (!strcmp(afV.serv, "Simkl")) { rest = simklauth_restante_s(); cheio = 900; }
  if (rest >= 0 && cheio > 0) k = anim_clamp((float)rest / (float)(cheio > rest ? cheio : rest), 0, 1);
  if (erro || (afV.cod[0] && rest >= 0)) {
    tfRet(c, (GfxRect){ 244, 204 + dy, 364, 2 }, 1, NV_C_GLASS_DIVIDER);
    if (!erro && k > 0) tfRet(c, (GfxRect){ 244, 204, 364 * k, 2 }, 1, AF_88);
  }
  if (erro) {
    tfPonto(c, 249, 235 + dy, AF_38);
    tfBloco(c, TXT_VOD_16M, i18n(afV.falha), 264, 235 + dy, 344, 20, AF_FG, 2);
  } else {
    tfPonto(c, 249, 235, NV_C_PRESSURE_WARN);
    tfTexto(c, TXT_VOD_16M, i18n(afV.cod[0] ? "Aguardando aprovação" : "Preparando o código…"), 264, rest >= 0 ? 226 : 235, 344, AF_FG, TF_ESQ);
    if (rest >= 0) {
      if (rest < 60) snprintf(t, sizeof t, i18n("O código vale por mais %d s"), rest);
      else snprintf(t, sizeof t, i18n("O código vale por mais %d min"), (rest + 59) / 60);
      tfTexto(c, TXT_VOD_16M, t, 264, 245, 344, AF_FG, TF_ESQ);
    }
  }
  { float w = 0;
    if (erro) w = 12 + tfBotao(c, 32, 284, 0, TF_BOTAO_H, i18n("Novo código"), NULL, TFF_BRANCO, afVFoco == 0, 1, afPontFocar, NULL, 0, 0);
    tfBotao(c, 32 + w, 284, 0, TF_BOTAO_H, i18n("Cancelar"), NULL, TFF_BRANCO, !erro || afVFoco == 1, 1, afPontFocar, NULL, 1, 0); }
  tfIcone(c, "aj_lock", 41, 374, 18, AF_66);
  tfTexto(c, TXT_VOD_16M, i18n("Código pessoal e temporário"), 60, 374, c->w - 92, AF_66, TF_ESQ);
  tfPronta(&ajFolha, 407);
}
// As teclas da folha de vinculo; devolve 1 = refazer, -1 = cancelar, 0 = nada.
static int afVinculoEvento(SDL_Keycode k, int erro) {
  if (uxVoltar(k)) return -1;
  if (erro && k == SDLK_LEFT) afVFoco = 0;
  if (erro && k == SDLK_RIGHT) afVFoco = 1;
  if (uxOk(k)) return erro && !afVFoco ? 1 : -1;
  return 0;
}

// --- APOIAR (S-12) ---------------------------------------------------------------------------
static void afApoioQr(GfxRect r, int p, float a) { apoio_qr(p, r.x, r.y, r.w, a); }
static void afMontarApoio(void) {
  TfCena *c = tfMontar(&ajFolha, AF_APOIO, 0, TF_CURTA, i18n("Apoiar o projeto"), 0);
  int n = apoio_n(), i, l;
  float lado = n > 2 ? 168 : 200, gap = n > 1 ? fminf(104, (576.0f - n * lado) / (n - 1)) : 0, x = (c->w - n * lado - (n - 1) * gap) * 0.5f, y;
  l = tfBloco(c, TXT_VOD_21R, i18n("O QR abre a página de apoio de quem faz o Nuvio."), 32, 99, c->w - 64, 29, AF_FG, 2);
  y = 133 + 29.0f * (float)(l - 1);
  for (i = 0; i < n; i++) {
    int q = apoio_qual(i);
    float qx = x + i * (lado + gap);
    tfLivre(c, afApoioQr, (GfxRect){ qx, y, lado, lado }, q);
    tfTexto(c, TXT_VOD_22M, apoio_nome(q), qx + lado * 0.5f, y + lado + 26, lado + gap, AF_FG, TF_CEN);
  }
  y += (n ? lado + 59 : 0);
  tfBotao(c, 32, y, 0, TF_BOTAO_H, i18n("Fechar"), NULL, TFF_BRANCO, 1, 1, afPontFocar, NULL, 0, 0);
  tfPronta(&ajFolha, y + TF_BOTAO_H + 24);
}

static void uxVoltarBusca(void) {
  uxVeioBusca = 0;
  if (uxBuscaLocal == 1) afBuscaVoltar();
  else if (uxBuscaLocal == 2) { int f = uxDifFoco; triUtilAbrir(TRI_U_DIF); uxDifFoco = f < uxNDifs ? f : 0; }
  else if (uxBuscaLocal == 3) gtBuscaVoltar();
  else if (uxBuscaLocal == 4) seVoltarAqui();
  else uxPediuBusca = 2;
  uxBuscaLocal = 0;
}

#include "ajustes_folha_listas.inc"
#include "ajustes_folha_contas.inc"
#include "ajustes_sense.inc"
#include "ajustes_guia_tv.inc"
#include "ajustes_r2_filtros.inc"
#include "ajustes_r2_conta.inc"

// --- O PONTEIRO ------------------------------------------------------------------------------
static void afPontFocar(int i, int b) {
  afSujo = 1;
  if (afCt.passo) { afCt.foco = i; return; }
  if (afPontListas(i, b)) return;
  switch (ajFolha.id) {
    case AF_BUSCA: afBFoco = i; break;
    case AF_PRESETS: if (triUtil == TRI_U_REVISAO) triAcao = i + 1; else { triLinha = i; triAcao = b; } break;
    case AF_DIF: triAcao = b; if (!b) uxDifFoco = i; break;
    case AF_VINCULO: afVFoco = i; break;
    case AF_GUIA: gtB.foco = i; break;
  }
}

// --- O QUADRO -----------------------------------------------------------------------------
// A PAGINA PARADA atras da folha aberta e pintada uma vez so: na C9 repintar tudo a cada quadro
// custava quase quatro telas, e correr pelo teclado caia para 46 quadros por segundo.
static int ajPisoMeu;
static unsigned ajPisoRev(void) {
  unsigned h = 2166136261u;
  const int extra[] = { triUtil, focoItem, triSubmenu, tourAberto, seOn, tourFoco, (int)ajFolha.p5.curRect.x, (int)ajFolha.p5.curRect.y, (int)ajFolha.p5.curRect.w, (int)ajFolha.p5.curRect.h, (int)NV_TELA_W, (int)NV_TELA_H, psCenaTipo(), (int)(triAvisoA * 255.0f) };
  for (int i = 0; i < AJ_N; i++) h = (h ^ (unsigned)valor[i]) * 16777619u;
  for (int i = 0; i < (int)(sizeof extra / sizeof *extra); i++) h = (h ^ (unsigned)extra[i]) * 16777619u;
  // O aviso do rodape mora na pagina de tras: aparecer, mudar e apagar pedem outra copia.
  for (const char *s = triRodapeAviso() ? uxAviso : ""; *s; s++) h = (h ^ (unsigned char)*s) * 16777619u;
  return h;
}
// 1 = a copia vale: a pagina de tras nao precisa ser desenhada neste quadro.
static int ajPisoPronto(void) {
  enum { PARA_MS = 120, REFAZ_MS = 1200 };   // cada copia custa um quadro longo: so com a caixa parada, e uma vez mais pela arte que chegou depois
  static unsigned rev;
  static Uint32 desde;
  static int refeitas;
  unsigned r = ajPisoRev();
  Uint32 t = SDL_GetTicks();
  int parada = ajFolha.p5.estado == M21_ABERTO && ajFolha.aberta && screenReveal >= 1.0f && !layout_desktop_ativo() && layout_tv_ativo() && !gfx_snap_ativo() && !gfx_mini_ativo();
  int meu = ajPisoMeu && ajFolha.piso && gfx_piso_geracao() == ajFolha.pisoGer;
  ajFolha.piso = 0;
  if (!parada) {
    if (ajPisoMeu) { if (gfx_piso_geracao() == ajFolha.pisoGer) gfx_piso_liberar(); ajPisoMeu = 0; }
    rev = 0; return 0;
  }
  if (r != rev) { rev = r; refeitas = 0; desde = t; return 0; }
  if (t - desde < PARA_MS) return 0;
  if (meu && gfx_piso_ok() && !(!refeitas && t - desde >= REFAZ_MS)) { ajFolha.piso = 2; return 1; }
  if (meu) refeitas++;
  ajFolha.piso = 1; ajPisoMeu = 1;
  return 0;
}
static void ajFolhaDesenhar(void) {
  int p = afPedido;
  ajFolha.escala = ajustes_tamanho_ajustes();
  if (teclado_folha()) p = AF_TECLADO;
  if (!p) { if (triUtil == TRI_U_BUSCA) p = AF_BUSCA; else if (triUtil == TRI_U_PRESETS) p = AF_PRESETS;
    else if (triUtil == TRI_U_REVISAO) p = AF_PRESETS; else if (triUtil == TRI_U_DIF) p = AF_DIF; }
  if ((p == AF_VINCULO || p == AF_CONTAS || p == AF_FILTROS || p == AF_ORDEM || p == AF_PERMITIDOS) && !afFora && psCenaTipo()) p = 0;   // a pagina de servico mostra no lugar dela
  if (!p) { tfFechar(&ajFolha); afVista = 0; }
  else if (afSujo || p != afVista || !ajFolha.montou || ++afQuadro % (ponteiro_ativo() ? 3 : 12) == 0) {
    afVista = p; afSujo = 0;
    switch (p) {
      case AF_PERGUNTA: afMontarPergunta(); break;
      case AF_ACOES: afMontarAcoes(); break;
      case AF_BUSCA: afMontarBusca(); break;
      case AF_PRESETS: if (triUtil == TRI_U_REVISAO) afMontarRevisao(); else afMontarPresets(); break;
      case AF_DIF: afMontarDif(); break;
      case AF_VINCULO: afMontarVinculo(); break;
      case AF_APOIO: afMontarApoio(); break;
      case AF_FILEIRAS: afMontarFileiras(); break;
      case AF_FILTROS: afMontarFiltros(); break;
      case AF_ORDEM: afMontarOrdem(); break;
      case AF_PERMITIDOS: afMontarPermitidos(); break;
      case AF_HEROCAT: afMontarHeroCat(); break;
      case AF_PERFIL: afMontarPerfil(); break;
      case AF_CONTAS: afMontarContas(); break;
      case AF_GUIA: afMontarGuia(); break;
      case AF_TECLADO: teclado_folha_montar(&ajFolha, AF_TECLADO); break;
    }
  }
  afPedido = AF_NADA;
  if (ajFolha.piso != 2 && !afFora) psCenaDesenhar();
  tfDesenhar(&ajFolha);
}
