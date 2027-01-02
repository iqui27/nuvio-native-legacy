// AS LISTAS NA FOLHA DA TV (pranchas P-13 a P-16, I-81 e I-82): Ordenar e ativar
// fileiras, Filtros das fontes, as ordens e limites, os permitidos, os capitulos
// e os catalogos do destaque. O estado e as teclas sao os de sempre; aqui so a cena.

#include "folhatv_assist.h"
static float afFilOff; static int afFilPos;   // a fileira deslocada corre ate o lugar novo
static void afAtualizar(float dt) {
  tfChavesAtualizar(dt);
  if (afFilOff) {
    afFilOff = tfReduz() ? 0 : anim_mola(afFilOff, 0, dt, (float)NV_MOTION_FOCUS_K);
    if (fabsf(afFilOff) < 0.5f) afFilOff = 0;
    afSujo = 1;
  }
}
// Listas longas: so entram na cena as linhas da janela de hoje e da de chegada.
static Folha *afOnde = &ajFolha;   // a folha, ou a pagina de servico
static float afLarg;                // largura na pagina; 0 = a da folha
static void afPronta(float h) { if (afLarg > 0) tfPainelPronto(afOnde, h); else tfPronta(afOnde, h); }
static float afMaxH(void) { return afLarg > 0 ? psPagR().h - (AC_Y - TF_CORPO) : tfMaxH(&ajFolha); }
static float afJanDe, afJanAte, afJanDe2, afJanAte2;
static void afJanela(TfCena *c, float total, float jan) {
  float alvo;
  c->rolH = total; alvo = tfRolAlvo(c, afOnde->rol); c->rolH = -1;
  afJanDe = afOnde->rol - 160; afJanAte = afOnde->rol + jan + 160;
  afJanDe2 = alvo - 160; afJanAte2 = alvo + jan + 160;
  if (fabsf(alvo - afOnde->rol) > 1) afSujo = 1;
}
static int afNaJanela(float y, float h) { return (y + h > afJanDe && y < afJanAte) || (y + h > afJanDe2 && y < afJanAte2); }

// A linha de 72: numero ou nada, titulo, apoio e o valor a direita. `fim` e onde o texto acaba.
// Com botao na linha, o alvo dela entra ANTES do deles (o ultimo registrado ganha o ponteiro).
#define AF_L72  72.0f
#define AF_P72  74.0f
static GfxRect afR72(const TfCena *c, float y) { return (GfxRect){ 32, y, c->w - 64, AF_L72 }; }
static void afAlvo72(TfCena *c, float y, int i) { tfAlvo(c, afR72(c, y), afPontFocar, NULL, i, -1); }
static void afL72SemAlvo(TfCena *c, float y, int foco, int fixo, const char *num, const char *tit, const char *sub, float fim) {
  GfxRect r = afR72(c, y);
  float x = num ? 100 : 52;
  if (foco && fixo) tfRet(c, r, TF_R_LINHA, ajustes_vidro() ? NV_C_GLASS_ROW_FOCUS : NV_C_SOLID_ROW_FOCUS);
  if (num) tfTexto(c, TXT_VOD_22M, num, 59, y + 36, 0, AF_66, TF_CEN);
  if (sub && sub[0]) {
    tfTexto(c, TXT_VOD_22M, tit, x, y + 25, fim - x, AF_FG, TF_ESQ);
    tfTexto(c, TXT_VOD_16M, sub, x, y + 51, fim - x, AF_66, TF_ESQ);
  } else tfTexto(c, TXT_VOD_22M, tit, x, y + 36, fim - x, AF_FG, TF_ESQ);
}
static void afL72(TfCena *c, float y, int foco, int fixo, const char *num, const char *tit, const char *sub, float fim, int i) {
  afAlvo72(c, y, i);
  afL72SemAlvo(c, y, foco, fixo, num, tit, sub, fim);
}
// O botao da linha (seta, valor que se troca): pilula branca quando e a vez dele.
static float afCelula(TfCena *c, float xd, float yc, const char *t, const char *ic, int foco, int fraco, int i, int col) {
  float w = ic ? 48 : tfLargura(foco ? TXT_VOD_22B : TXT_VOD_22M, t) + 40;
  GfxRect r = { xd - w, yc - 24, w, 48 };
  unsigned cor = foco ? NV_C_OSK_FOCUS_INK : fraco ? AF_38 : AF_66;
  if (foco) tfFoco(c, TFF_BRANCO, r, 24);
  if (ic) tfIcone(c, ic, xd - 24, yc, 22, cor);
  else tfTexto(c, foco ? TXT_VOD_22B : TXT_VOD_22M, t, xd - w * 0.5f, yc, 0, cor, TF_CEN);
  tfAlvo(c, r, afPontFocar, NULL, i, col);
  return w;
}
static char afDito[400];   // na pagina, a explicacao vai para o cartao ao lado
static float afIntro(TfCena *c, const char *s) {
  if (afLarg > 0) { snprintf(afDito, sizeof afDito, "%s", s ? s : ""); return TF_CORPO; }
  int n = s && s[0] ? tfBloco(c, TXT_VOD_21R, s, 32, 97, c->w - 64, 25, AF_66, 3) : 0;
  return n ? 150 + (n - 2) * 25.0f : TF_CORPO;
}
static float afJan(float y, int n, float pe) { return fminf(n * AF_P72 - 2, fmaxf(3 * AF_P72 - 2, afMaxH() - y - pe)); }
// As teclas da folha, ao pe: a tecla em pastilha e o que ela faz.
static float afTecla(TfCena *c, float x, float yc, const char *k1, const char *k2, const char *txt) {
  float w = k2 ? 50 : tfLargura(TXT_VOD_16M, k1) + 24, lw = tfLargura(TXT_VOD_16M, txt);
  tfRet(c, (GfxRect){ x, yc - 15, w, 30 }, 15, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP);
  if (k2) { tfIcone(c, k1, x + 16, yc, 16, AF_FG); tfIcone(c, k2, x + 34, yc, 16, AF_FG); }
  else tfTexto(c, TXT_VOD_16M, k1, x + w * 0.5f, yc, 0, AF_FG, TF_CEN);
  tfTexto(c, TXT_VOD_16M, txt, x + w + 9, yc, lw + 2, AF_66, TF_ESQ);
  return x + w + 9 + lw + 20;
}

// --- ORDENAR E ATIVAR FILEIRAS ----------------------------------------------------------
#define AF_SEC 46.0f
static int afFilCab(int i) {
  if (filAba == 0) return filSep >= 0 && i == filSep;
  return filForaAgrupada && (i == 0 || strcasecmp(fil_linha_addon(filLista[i - 1]), fil_linha_addon(filLista[i])));
}
static void afFilEvento(SDL_Keycode k) {
  int antes = filFoco, pegou = filPegou, aba = filAba;
  filMontarLista();
  if (filNaBarra && !uxVoltar(k)) {
    if (filBarra >= 2) {
      if (k == SDLK_LEFT) filBarra = 2;
      else if (k == SDLK_RIGHT) filBarra = 3;
      else if (k == SDLK_UP) { if (filListaN) { filNaBarra = 0; filFoco = filListaN - 1; filCampo = 0; } else filBarra = filAba; }
      else if (uxOk(k) && filBarra == 2 && filAba == 0) { filForaAgrupada = 1; filTrocarAba(1); }
      else if (uxOk(k)) eventoFileiras(k);
      return;
    }
    if (k == SDLK_LEFT) { filBarra = 0; return; }
    if (k == SDLK_RIGHT) { filBarra = 1; return; }
    if (k == SDLK_DOWN && !filListaN) { filBarra = 2; return; }
  } else if (!filNaBarra && k == SDLK_DOWN && !filPegou && !(filAba == 1 && filCampo == FIL_CAMPO_REGUA) && filFoco >= filListaN - 1) {
    filNaBarra = 1; filBarra = 2; filCampo = 0; return;
  }
  eventoFileiras(k);
  if (pegou == 1 && filPegou == 1 && aba == filAba && filFoco != antes) { afFilPos = antes; afFilOff = (filFoco - antes) * AF_P72; }
}
static void afMontarFileiras(void) {
  TfCena *c;
  char t[200], s[260], nota[300] = "";
  int n, i, fNome = 0;
  float y, jan, total = 0, yFoco = 0, x;
  filMontarLista();
  n = filListaN;
  if (filFoco >= n) filFoco = n ? n - 1 : 0;
  c = tfMontar(&ajFolha, AF_FILEIRAS, filAba, TF_LISTA, i18n("Ordenar e ativar fileiras"), 0);
  // As abas: a aberta em negrito; o foco vira pilula.
  for (i = 0, x = 32; i < 2; i++) {
    int f = filNaBarra && filBarra == i;
    TxtEstilo e = i == filAba || f ? TXT_VOD_22B : TXT_VOD_22M;
    float w;
    snprintf(t, sizeof t, "%s · %d", i18n(i ? "Fora da Home" : "Na Home"), i ? fil_n() - fil_n_na_home() - fil_n_fila() : fil_n_na_home());
    w = tfLargura(e, t);
    if (f) tfFoco(c, TFF_BRANCO, (GfxRect){ x - 18, 73, w + 36, 48 }, 24);
    tfTexto(c, e, t, x, 97, 0, f ? NV_C_OSK_FOCUS_INK : i == filAba ? AF_FG : AF_66, TF_ESQ);
    tfAlvo(c, (GfxRect){ x - 12, 73, w + 24, 48 }, afPontFocar, NULL, -1 - i, 0);
    x += w + 25;
  }
  y = 131;
  for (i = 0; i < n; i++) { if (afFilCab(i)) total += AF_SEC; if (i == filFoco) yFoco = total; total += AF_P72; }
  total -= 2;
  { int idx = filIdx(filFoco);
    if (filAviso[0] && SDL_GetTicks() < filAvisoAte) snprintf(nota, sizeof nota, "%s", filAviso);
    else if (!filNaBarra && !filPegou && filAba == 0 && idx >= 0 && filCampo >= 2)
      snprintf(nota, sizeof nota, "%s", i18n(filCampo == 3 ? "O fator vale sobre a medida do tipo, então a proporção do card não muda."
               : !fil_aceita_tipo(idx) ? motivoFormaFixa(fil_chave(idx)) : aj_fil_forma_ajuda(fil_linha_tipo(idx))));
    else if (!filNaBarra && !filPegou && idx == AJ_FIL_DESTAQUE)
      snprintf(nota, sizeof nota, "%s", i18n("Automático usa os primeiros títulos do catálogo; o sorteio troca a cada abertura; uma fileira mostra os títulos dela."));
    else if (filNaBarra && filBarra == 3) snprintf(nota, sizeof nota, "%s", i18n("Sincroniza a conta e refaz a Home agora: addons, coleções e fileiras.")); }
  if (n < 1) {
    tfTexto(c, TXT_VOD_22M, i18n(filAba == 0 ? "Nenhuma fileira ligada" : "Tudo o que o app conhece já está na Home"), 52, y + 32, c->w - 104, AF_FG, TF_ESQ);
    i = tfBloco(c, TXT_VOD_21R, i18n(filAba == 0 ? "Vá para a aba \"Fora da Home\" (↑ e depois →) e aperte OK numa fileira para adicioná-la."
                : "As fileiras aparecem aqui depois que o app lê os catálogos dos seus addons. Abra a Home, espere o catálogo carregar e volte a esta tela."),
                52, y + 72, c->w - 104, 27, AF_66, 5);
    jan = 72 + i * 27;
  } else {
    jan = fminf(total, fminf(7 * AF_P72 - 2, tfMaxH(&ajFolha) - y - 150));
    tfRolaIni(c, y, y + jan);
    if (!filNaBarra) tfFoco(c, filPegou ? TFF_PEGO : TFF_LINHA, afR72(c, y + yFoco), TF_R_LINHA);
    afJanela(c, total, jan);
    for (i = 0, total = 0; i < n; i++, total += AF_P72) {
      int idx = filLista[i], foco = i == filFoco && !filNaBarra, pego = foco && filPegou;
      float yl, yc, fim = c->w - 53;
      if (afFilCab(i)) {
        if (afNaJanela(total, AF_SEC)) {
          if (filAba == 0) snprintf(t, sizeof t, "%s · %s", i18n("Na fila"), i18n("entram sozinhas quando abrir vaga"));
          else snprintf(t, sizeof t, "%s", fil_linha_addon(idx)[0] ? fil_linha_addon(idx) : i18n(fil_origem_rotulo(fil_linha_origem(idx))));
          tfTexto(c, TXT_VOD_16M, t, 52, y + total + 27, c->w - 104, AF_66, TF_ESQ);
        }
        total += AF_SEC;
      }
      if (!afNaJanela(total, AF_L72)) continue;
      yl = y + total + (afFilOff && i == afFilPos ? afFilOff : 0); yc = yl + 36;
      fNome = foco && filCampo > 0 && !filPegou;
      afAlvo72(c, yl, i);
      if (idx == AJ_FIL_DESTAQUE) {
        const char *v = heroFonteRotulo();
        float lv = fminf(tfLargura(TXT_VOD_22M, v), 280);
        tfIcone(c, "aj_panel-top", 59, yc, 24, AF_66);
        tfTexto(c, TXT_VOD_22M, i18n("Destaque do topo"), 100, yl + 25, fim - lv - 24 - 100, AF_FG, TF_ESQ);
        tfTexto(c, TXT_VOD_16M, i18n("O que aparece no destaque da Home"), 100, yl + 51, fim - lv - 24 - 100, AF_66, TF_ESQ);
        tfTexto(c, TXT_VOD_22M, v, fim, yc, lv + 2, AF_66, TF_DIR);
        continue;
      }
      if (filAba == 0) {
        int fila = filSep >= 0 && i >= filSep;
        const char *cel[4] = { NULL, i18n("Remover"), i18n(fil_aceita_tipo(idx) ? fil_linha_tipo_rotulo(idx) : "Fixo"), i18n(fil_tam_rotulo(fil_linha_tam(idx))) };
        snprintf(s, sizeof s, "%s · %s", cel[2], cel[3]);
        snprintf(t, sizeof t, "%d", i);
        if (fNome) for (int q = 3; q; q--) fim -= afCelula(c, fim + (q == 3 ? 12 : 0), yc, cel[q], NULL, filCampo == q, 0, i, q) + (q == 3 ? -12 : 0);
        else { float lv; const char *v = i18n(fila ? "Na fila" : "Na Home"); lv = tfLargura(TXT_VOD_22M, v); tfTexto(c, TXT_VOD_22M, v, fim, yc, 0, AF_66, TF_DIR); fim -= lv + 20; }
        if (pego) {
          tfTexto(c, TXT_VOD_22M, t, 59, yc, 0, AF_66, TF_CEN);
          tfIcone(c, "aj_arrow-up-down", 112, yc, 24, AF_FG);
          tfTexto(c, TXT_VOD_22M, fil_titulo(idx)[0] ? fil_titulo(idx) : fil_chave(idx), 140, yl + 25, fim - 140, AF_FG, TF_ESQ);
          tfTexto(c, TXT_VOD_16M, s, 140, yl + 51, fim - 140, AF_66, TF_ESQ);
        } else afL72SemAlvo(c, yl, foco, fNome, t, fil_titulo(idx)[0] ? fil_titulo(idx) : fil_chave(idx), s, fim);
      } else {
        int it = fil_linha_itens(idx);
        const char *cont = fil_linha_conteudo(idx), *base = cont && cont[0] ? i18n(cont) : i18n(fil_origem_rotulo(fil_linha_origem(idx)));
        if (it >= 0) snprintf(s, sizeof s, i18n(it == 1 ? "%s · %d título" : "%s · %d títulos"), base, it);
        else snprintf(s, sizeof s, "%s", base);
        if (!filForaAgrupada && fil_linha_addon(idx)[0]) { size_t u = strlen(s); snprintf(s + u, sizeof s - u, " · %s", fil_linha_addon(idx)); }
        if (foco && filCampo == FIL_CAMPO_REGUA) { t[0] = filLetra(idx); t[1] = 0; fim -= afCelula(c, fim + 12, yc, t, NULL, 1, 0, i, 2) + 8; }
        else if (foco) fim -= afCelula(c, fim + 12, yc, i18n("Adicionar à Home"), NULL, filCampo == 1, 0, i, 1) + 8;
        afL72SemAlvo(c, yl, foco, fNome, NULL, fil_titulo(idx)[0] ? fil_titulo(idx) : fil_chave(idx), s, fim);
      }
    }
    tfRolaFim(c, total - 2);
  }
  y += jan;
  if (nota[0]) y += 14 + 20.0f * tfBloco(c, TXT_VOD_16M, nota, 32, y + 24, c->w - 64, 20, AF_66, 2);
  if (filPegou) {
    x = afTecla(c, 32, y + 38, "aj_arrow-up", "aj_arrow-down", i18n("Mover"));
    x = afTecla(c, x, y + 38, "aj_arrow-left", "aj_arrow-right", i18n(filPegou == 2 ? "Só a fileira" : "Bloco do addon"));
    x = afTecla(c, x, y + 38, "OK", NULL, i18n("Soltar"));
    afTecla(c, x, y + 38, i18n("Voltar"), NULL, i18n("Cancelar"));
    tfPronta(&ajFolha, y + 76);
    return;
  }
  { float w = tfBotao(c, 32, y + 18, 0, TF_BOTAO_H, i18n(filAba == 1 && filForaAgrupada ? "Alfabética" : "Agrupar"), NULL, TFF_BRANCO, filNaBarra && filBarra == 2, 1, afPontFocar, NULL, -3, 0);
    tfBotao(c, 32 + w + 12, y + 18, 0, TF_BOTAO_H, i18n("Atualizar tudo"), "aj_refresh-cw", TFF_BRANCO, filNaBarra && filBarra == 3, 1, afPontFocar, NULL, -4, 0); }
  tfPronta(&ajFolha, y + 106);
}

// --- FILTROS DAS FONTES -------------------------------------------------------------------
static const char *afFfValor(int linha) {
  static char b[260];
  FonteFiltroConfig cfg;
  int cat, i, n = 0;
  size_t u = 0;
  fontefalha_filtro(&cfg);
  if (linha == 3 && !cfg.maxGB) return i18n("Sem limite");
  if (linha == 0 || linha == 3) return ffValor(linha);
  if (linha == 9) return cfg.grupos[0] ? ffValor(linha) : i18n("Nenhum");
  cat = FF_CATEGORIA[linha]; b[0] = 0;
  for (i = 0; i < fontefiltro_opcoes_n(cat) && u < sizeof b - 48; i++)
    if (cfg.excluir[cat] & fontefiltro_bit(cat, i)) u += (size_t)snprintf(b + u, sizeof b - u, "%s%s", n++ ? ", " : "", i18n(fontefiltro_opcao(cat, i)));
  return n ? b : i18n("Nenhum");
}
static void afMontarFiltros(void) {
  int cat = ffCategoria >= 0, n = cat ? ffOpcoesN() : FF_LINHAS, foco = cat ? ffValorFoco : ffFoco, i;
  TfCena *c = tfMontar(&ajFolha, AF_FILTROS, cat ? 1 + ffCategoria : 0, TF_LISTA, i18n(cat ? ffCategoriaNome() : "Filtros das fontes"), 0);
  FonteFiltroConfig cfg;
  float y = afIntro(c, ffCategoria == FF_CACHE ? ffCacheAjuda() : i18n(cat ? "Marcado = filtrado. OK ou toque marca/desmarca e salva na hora."
                       : "Marcado = filtrado. Os valores marcados saem das fontes antes dos limites de links; a mudança vale na hora, neste perfil.")), jan = afJan(y, n, 32);
  fontefalha_filtro(&cfg);
  tfRolaIni(c, y, y + jan);
  tfFoco(c, TFF_LINHA, afR72(c, y + foco * AF_P72), TF_R_LINHA);
  afJanela(c, n * AF_P72 - 2, jan);
  for (i = 0; i < n; i++) {
    float yl = y + i * AF_P72, fim = c->w - 53;
    if (!afNaJanela(i * AF_P72, AF_L72)) continue;
    if (cat) {
      int sim = ffCategoria == FF_CACHE ? (int)cfg.cache == i : (cfg.excluir[ffCategoria] & fontefiltro_bit(ffCategoria, i)) != 0;
      if (sim) tfIcone(c, "aj_check", fim - 12, yl + 36, 24, AF_FG);
      afL72(c, yl, 0, 0, NULL, i18n(ffOpcao(i)), "", fim - 44, i);
    } else {
      const char *v = afFfValor(i);
      float lv = fminf(tfLargura(TXT_VOD_22M, v), 300);
      tfTexto(c, TXT_VOD_22M, v, fim, yl + 36, lv + 2, AF_66, TF_DIR);
      afL72(c, yl, 0, 0, NULL, i == 0 ? ffCacheNome() : i18n(ffNome(i)), i == 0 ? ffCacheAjuda() : i18n(i == 3 ? "0 = sem limite" : i == 9 ? "Nomes digitados no teclado" : "Marcado = filtrado"),
            fim - lv - 20, i);
    }
  }
  tfRolaFim(c, n * AF_P72 - 2);
  tfPronta(&ajFolha, y + jan + 24);
}

// --- ORDEM E LIMITES (4 provedores, 5 add-ons, 8 contas de TV), ORDEM (3 add-ons, 7 notas) ---
static void afSetas(TfCena *c, float *fim, float yc, int foco, int col, int prim, int ult, int i) {
  *fim -= afCelula(c, *fim, yc, NULL, "aj_arrow-down", foco && col == 1, ult, i, 1) - 12;
  *fim -= afCelula(c, *fim, yc, NULL, "aj_arrow-up", foco && col == 0, prim, i, 0);
}
static void afMontarOrdem(void) {
  int fa = frAberta == 4 || frAberta == 5 || frAberta == 8, contas = frAberta == 8, n, i, foco;
  TfCena *c;
  float y, jan;
  char s[160];
  if (contas && !nv_perfil_sessao_atual(faIptvSessao)) { frAberta = 0; return; }
  if (fa) faMontar(); else frMontar();
  n = fa ? faN : frN + 1; foco = fa ? faFoco : frFoco;
  c = tfMontar(afOnde, AF_ORDEM, frAberta, (afLarg > 0 ? afLarg : TF_LISTA), i18n(contas ? "Contas de TV ao vivo" : frAberta == 4 ? "Ordem e limites dos provedores" : frAberta == 5 ? "Ordem e limites dos add-ons"
               : frAberta == 7 ? "Ordem das notas na linha do título" : "Ordem dos add-ons"), 0);
  y = afIntro(c, contas ? "" : i18n(frAberta == 4 ? "Os limites contam links distintos, incluindo o primeiro. O primeiro provedor tenta os links dele antes do próximo."
              : frAberta == 5 ? "Limites contam links distintos, incluindo o primeiro. Use as setas para ordenar e o número para ajustar."
              : frAberta == 7 ? "Esquerda e direita escolhem subir ou descer; OK move." : "Esquerda e direita escolhem subir ou descer; OK move. Quem está fora da ordem toca depois de todos."));
  if (!n) {
    tfTexto(c, TXT_VOD_22M, i18n(contas ? "Nenhuma" : "Nenhum add-on instalado."), 52, y + 30, c->w - 104, AF_88, TF_ESQ);
    tfBotao(c, 32, y + 68, 0, TF_BOTAO_H, i18n("Fechar"), NULL, TFF_BRANCO, 1, 1, afPontFocar, NULL, 0, 0);
    afPronta( y + 160);
    return;
  }
  jan = afJan(y, n, 32);
  tfRolaIni(c, y, y + jan);
  // A linha do foco fica por baixo da seta que vai mover; a janela acompanha a linha.
  c->ft = TFF_LINHA; c->f = afR72(c, y + foco * AF_P72); c->fRola = 1;
  afJanela(c, n * AF_P72 - 2, jan);
  c->ft = TFF_NADA;
  for (i = 0; i < n; i++) {
    float yl = y + i * AF_P72, yc = yl + 36, fim = c->w - 53;
    int f = i == foco;
    if (!afNaJanela(i * AF_P72, AF_L72)) continue;
    afAlvo72(c, yl, i);
    if (fa) {
      const char *ap = faItem[i].apoio;
      if (f) tfRet(c, afR72(c, yl), TF_R_LINHA, ajustes_vidro() ? NV_C_GLASS_ROW_FOCUS : NV_C_SOLID_ROW_FOCUS);
      if (!contas) { snprintf(s, sizeof s, i18n(faLimite(i) == 1 ? "%d link" : "%d links"), faLimite(i));
        fim -= afCelula(c, fim + 20, yc, s, NULL, f && faCol == 2, 0, i, 2) - 20 - 4; }
      afSetas(c, &fim, yc, f, faCol, i == 0, i + 1 == n, i);
      if (frAberta == 4 && !ap[0]) { if (i) snprintf(s, sizeof s, i18n("Depois do %s"), faItem[i - 1].nome); else snprintf(s, sizeof s, "%s", i18n("Tenta primeiro")); ap = s; }
      afL72SemAlvo(c, yl, 0, 0, NULL, faItem[i].nome, ap, fim - 12);
    } else if (i == 0) {
      if (f) tfFoco(c, TFF_LINHA, afR72(c, yl), TF_R_LINHA);
      afL72SemAlvo(c, yl, 0, 0, NULL, i18n(frAberta == 7 ? "Padrão" : "Sem ordem"), "", fim);
    } else {
      if (f) tfRet(c, afR72(c, yl), TF_R_LINHA, ajustes_vidro() ? NV_C_GLASS_ROW_FOCUS : NV_C_SOLID_ROW_FOCUS);
      afSetas(c, &fim, yc, f, frCol, i == 1, i == frN, i);
      snprintf(s, sizeof s, "%d", i);
      afL72SemAlvo(c, yl, 0, 0, s, frNome[i - 1], frApoio[i - 1][0] ? i18n(frApoio[i - 1]) : "", fim - 12);
    }
  }
  tfRolaFim(c, n * AF_P72 - 2);
  afPronta( y + jan + 24);
}

// --- PERMITIDOS (1 add-ons, 2 plugins) e CAPITULOS -----------------------------------------
static void afMontarPermitidos(void) {
  int cap = capFolha, plugin = frAberta == 2, n, i, foco, v = valor[AJ_CAPITULOS] & 7;
  TfCena *c;
  float y, jan;
  if (!cap) frMontar();
  n = cap ? 4 : frN + 1; foco = cap ? capFolhaFoco : frFoco;
  c = tfMontar(afOnde, AF_PERMITIDOS, cap ? 3 : frAberta, (afLarg > 0 ? afLarg : TF_LISTA), i18n(cap ? "Capítulos no player" : plugin ? "Plugins permitidos" : "Add-ons permitidos"), 0);
  y = afIntro(c, cap ? "" : i18n(ajustes_fonte_usar_outros() ? "Nenhum marcado = todos. Os marcados vêm primeiro; os outros só tocam se eles não tiverem fonte."
                                 : "Nenhum marcado = todos. Só os marcados tocam no automático; sem fonte neles, a lista abre."));
  jan = afJan(y, n, 32);
  tfRolaIni(c, y, y + jan);
  tfFoco(c, TFF_LINHA, afR72(c, y + foco * AF_P72), TF_R_LINHA);
  afJanela(c, n * AF_P72 - 2, jan);
  for (i = 0; i < n; i++) {
    float yl = y + i * AF_P72;
    const char *nome = cap ? i18n(i ? CAP_TIPO_NOME[i - 1] : "Desligado") : i ? frNome[i - 1] : i18n(plugin ? "Todos os plugins ligados" : "Todos os add-ons");
    int on = cap ? (i ? (v >> (i - 1)) & 1 : !v) : i ? fonteregra_contem(plugin, frNome[i - 1]) : fonteregra_n(plugin) == 0;
    if (!afNaJanela(i * AF_P72, AF_L72)) continue;
    tfChave(afOnde, c, c->w - 53, yl + 36, i, on);
    afL72(c, yl, 0, 0, NULL, nome, !cap && i && frApoio[i - 1][0] ? i18n(frApoio[i - 1]) : "", c->w - 53 - 72, i);
  }
  tfRolaFim(c, n * AF_P72 - 2);
  afPronta( y + jan + 24);
}

// --- CATALOGOS DO DESTAQUE ----------------------------------------------------------------
static void afMontarHeroCat(void) {
  TfCena *c = tfMontar(&ajFolha, AF_HEROCAT, 0, TF_LISTA, i18n("Catálogos do destaque"), 0);
  const char *atual = fil_hero_fonte();
  float y = afIntro(c, i18n("Escolha de onde vêm os títulos do destaque. Busque pelo nome do catálogo ou do addon.")), jan, total = 0, yFoco = 0;
  int i;
  char ap[200];
  hcMontar();
  tfCampo(c, (GfxRect){ 32, y, c->w - 64, 64 }, "aj_search", hcBusca, i18n("Buscar catálogo"), hcFoco == 0, TFF_LINHA);
  tfAlvo(c, (GfxRect){ 32, y, c->w - 64, 64 }, afPontFocar, NULL, 0, 0);
  y += 74;
  for (i = 1; i < hcN; i++) { if (i == hcFoco) yFoco = total; total += hcL[i].tipo == HC_CAB ? AF_SEC : AF_P72; }
  jan = fminf(total, fmaxf(3 * AF_P72, tfMaxH(&ajFolha) - y - 32));
  tfRolaIni(c, y, y + jan);
  if (hcFoco > 0) tfFoco(c, TFF_LINHA, afR72(c, y + yFoco), TF_R_LINHA);
  afJanela(c, total, jan);
  for (i = 1, total = 0; i < hcN; i++) {
    int t = hcL[i].tipo, ix = hcL[i].idx, sim;
    float h = t == HC_CAB ? AF_SEC : AF_P72, yl = y + total;
    int ve = afNaJanela(total, h);
    total += h;
    if (!ve) continue;
    if (t == HC_CAB) { tfTexto(c, TXT_VOD_16M, ix ? hcL[i].txt : i18n(hcL[i].txt), 52, yl + 27, c->w - 104, AF_66, TF_ESQ); continue; }
    if (t == HC_VAZIO) { tfTexto(c, TXT_VOD_22M, i18n(hcL[i].txt), 52, yl + 36, c->w - 104, AF_66, TF_ESQ); continue; }
    ap[0] = 0;
    if (t == HC_FIXA) sim = ix ? (atual[0] == '*' && !atual[1]) : !atual[0];
    else {
      sim = !strcmp(fil_chave(ix), atual);
      snprintf(ap, sizeof ap, "%s%s%s", fil_linha_addon(ix), fil_linha_addon(ix)[0] && fil_linha_conteudo(ix)[0] ? " · " : "", fil_linha_conteudo(ix)[0] ? i18n(fil_linha_conteudo(ix)) : "");
    }
    if (sim) tfIcone(c, "aj_check", c->w - 65, yl + 36, 24, AF_FG);
    afL72(c, yl, 0, 0, NULL, t == HC_FIXA ? i18n(hcL[i].txt) : fil_titulo(ix), ap, c->w - 97, i);
  }
  tfRolaFim(c, total);
  tfPronta(&ajFolha, y + jan + 24);
}

// --- O PERFIL: as acoes, a escolha de perfil, a copia, o infantil e as regras ------------
static int afPfPos(int indice) { int i; for (i = 0; i < perfis_n(); i++) { const ContaPerfil *p = perfis_item(i); if (p && p->indice == indice) return i; } return -1; }
static void afPontPf(int sim, int b) { PfLinha L[PF_MAX]; int n = pfMontarLinhas(L), i = !sim; (void)b; if (i < n) pfFocar(L, i); afSujo = 1; }
static void afPerfilPedir(void) {
  PfLinha L[PF_MAX];
  char kick[160], corpo[400];
  const char *tit[1] = { "" };
  int n = pfLinhas(L);
  if (pfTela != PF_CONFIRMA && pfTela != PF_BLOQUEIO) { ajFolhaPedir(AF_PERFIL, pfRegraAtual() ? 100 + pfChave.regra : pfTela); return; }
  if (n < 2) return;
  pfTextos(kick, sizeof kick, tit, corpo, sizeof corpo);
  ajFolhaPergunta(pfTela == PF_BLOQUEIO, tit[0], corpo, NULL, NULL, L[0].rot, L[1].rot, pfFoco == 0, afPontPf);
}
static void afRelogioDes(GfxRect r, int p, float a) { insParental(r, p, a); }
static void afSeloDes(GfxRect r, int p, float a) { insSelo(r, p, a); }
static void afMontarPerfil(void) {
  PfLinha L[PF_MAX];
  char tit[160], corpo[400] = "", kick[160];
  const char *t0[1] = { "" };
  int n = pfLinhas(L), regra = pfRegraAtual(), ed = ajustes_edicao_perfil(), i, vals = 0, bin = 0;
  const int *V = NULL;
  TfCena *c;
  float y, jan;
  if (regra) {
    int r = pfChave.regra;
    bin = r == PR_BUSCA_LIVRE || r == PR_COMPRAS; V = r == PR_TEMPO ? AJ_PEN_TIME : AJ_PEN_AGE;
    vals = bin ? 2 : r == PR_TEMPO ? 7 : 6;
    snprintf(tit, sizeof tit, "%s", n ? i18n(L[pfFoco].rot) : "");
    snprintf(corpo, sizeof corpo, "%s", pfNome(pfParentalTarget));
  } else if (pfTela == PF_MENU) { if (ed) pfRotuloChip(tit, sizeof tit); else snprintf(tit, sizeof tit, "%s", i18n("Perfil")); }
  else if (pfTela == PF_INFANTIL) snprintf(tit, sizeof tit, "%s", i18n("Perfil infantil"));
  else { pfTextos(kick, sizeof kick, t0, corpo, sizeof corpo); snprintf(tit, sizeof tit, "%s", t0[0]); }
  c = tfMontar(&ajFolha, AF_PERFIL, regra ? 100 + pfChave.regra : pfTela, TF_LISTA, tit, 0);
  y = afIntro(c, corpo);
  if (regra) n = vals;
  jan = afJan(y, n, 32);
  if (regra && pfChave.regra == PR_TEMPO) tfLivre(c, afRelogioDes, (GfxRect){ c->w - 236, y, 204, jan }, ajPenParentDraft);   // o relogio acompanha a linha em foco
  tfRolaIni(c, y, y + jan);
  for (i = 0; i < n; i++) {
    float yl = y + i * AF_P72;
    if (regra) {
      int tempo = pfChave.regra == PR_TEMPO, selo = V == AJ_PEN_AGE && !bin;
      GfxRect rl = { 32, yl, c->w - 64 - (tempo ? 216 : 0), AF_L72 };
      int v = bin ? i : V[i];
      char b[120];
      pfRegraValor(pfChave.regra, v, b, sizeof b);
      if (v == ajPenParentDraft) tfFoco(c, TFF_LINHA, rl, TF_R_LINHA);
      if (v == perfil_regra(pfParentalTarget, pfChave.regra)) tfIcone(c, "aj_check", rl.x + rl.w - 33, yl + 36, 24, AF_FG);
      if (selo) tfLivre(c, afSeloDes, (GfxRect){ 48, yl + 16, 52, 40 }, i);
      tfAlvo(c, rl, afPontFocar, NULL, i, -1);
      tfTexto(c, TXT_VOD_22M, b, selo ? 118 : 52, yl + 36, rl.w - (selo ? 150 : 84), AF_FG, TF_ESQ);
      continue;
    }
    { const PfLinha *l = &L[i];
      int bruto = l->id == PL_INFO || l->id == PL_PERFIL || l->id == PL_TERMINAR || l->id == PL_RESTAURAR_ED, av = l->id == PL_PERFIL || l->id == PL_INFO ? afPfPos(l->arg) : -1;
      const char *ap = l->id == PL_REGRA || l->id == PL_PERFIL ? l->apoio : i18n(l->apoio);
      if (l->id == PL_COPIAR_AGORA && !l->ativa) {   // sem perfil marcado: apagado, e diz por que
        if (i == pfFoco) tfFoco(c, TFF_LINHA, afR72(c, yl), TF_R_LINHA);
        tfAlvo(c, afR72(c, yl), afPontFocar, NULL, i, 0);
        tfTexto(c, TXT_VOD_22M, i18n(l->rot), 94, yl + 25, c->w - 160, AF_38, TF_ESQ);
        tfTexto(c, TXT_VOD_16M, ap, 94, yl + 51, c->w - 160, AF_66, TF_ESQ);
        continue;
      }
      if (l->ligado >= 0) tfChave(&ajFolha, c, c->w - 53, yl + 36, l->arg, l->ligado);
      if (pfTela == PF_COPIAR && l->marca) tfIcone(c, "aj_check", c->w - 65, yl + 36, 24, AF_FG);
      if (av >= 0) tfLivre(c, afAvatar, (GfxRect){ 45, yl + 16, 40, 40 }, av);
      afLinha(c, yl, AF_L72, i == pfFoco, av >= 0 ? NULL : l->icone ? l->icone : "aj_check", "", "", l->valor, l->ligado < 0 && pfTela != PF_COPIAR && l->id != PL_INFO && l->id != PL_TERMINAR && l->id != PL_REGRA, i);
      tfTexto(c, TXT_VOD_22M, bruto ? l->rot : i18n(l->rot), 94 + (av >= 0 ? 4 : 0), ap[0] ? yl + 25 : yl + 36, c->w - 94 - (l->valor[0] ? 270 : 130), AF_FG, TF_ESQ);
      if (ap[0]) tfTexto(c, TXT_VOD_16M, ap, 94 + (av >= 0 ? 4 : 0), yl + 51, c->w - 94 - (l->valor[0] ? 270 : 130), AF_66, TF_ESQ); }
  }
  tfRolaFim(c, n * AF_P72 - 2);
  tfPronta(&ajFolha, y + jan + 24);
}

// O ponteiro nas listas: a mesma variavel que as setas mexem.
static int afPontListas(int i, int b) {
  switch (psCenaTipo() == PC_LISTA ? frAberta > 2 ? AF_ORDEM : AF_PERMITIDOS : ajFolha.id) {
    case AF_FILEIRAS:
      if (filPegou) return 1;
      if (i < 0) { filNaBarra = 1; filBarra = -1 - i; filCampo = 0; }
      else { filNaBarra = 0; filFoco = i; filCampo = b < 0 ? 0 : b; }
      return 1;
    case AF_FILTROS: ffPont(i, ffCategoria); return 1;
    case AF_ORDEM:
      if (frAberta >= 4 && frAberta != 7) { faFoco = i; if (b >= 0) faCol = b; }
      else { frFoco = i; if (b >= 0) frCol = b; }
      return 1;
    case AF_PERMITIDOS: if (capFolha) capFolhaFoco = i; else frFoco = i; return 1;
    case AF_PERFIL: {
      PfLinha L[PF_MAX];
      if (pfRegraAtual()) ajPenParentDraft = pfChave.regra == PR_BUSCA_LIVRE || pfChave.regra == PR_COMPRAS ? i : (pfChave.regra == PR_TEMPO ? AJ_PEN_TIME : AJ_PEN_AGE)[i];
      else if (i < pfLinhas(L) && pfFocavel(&L[i])) pfFocar(L, i);
      return 1;
    }
    case AF_HEROCAT: if (hcFocavel(i)) hcFoco = i; return 1;
  }
  return 0;
}
