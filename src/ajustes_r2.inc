// AJUSTES · FLUXO 08, RODADA 2: o Palco em colunas fixas.
// Desenho: prancha "Fluxo 08 · Ajustes · Rodada 2"; medidas em spec/SPEC.md.
//
//   nivel 0  secoes | submenus da secao | inspetor
//   nivel 1  trilho | submenus | o que o submenu em foco abre | inspetor
//   nivel 2  trilho | grupos   | funcoes do grupo em foco     | inspetor
//   nivel 3  trilho | caminho  | funcoes                      | inspetor
//
// O estado (triIlha, triPai, triSubmenu, focoItem) e os eventos moram em
// ajustes_tri.inc. Aqui a coluna da direita e sempre o proximo passo, a 74%.
#define R2_VAO       24.0f
#define R2_LN_PASSO  66.0f
#define R2_LN_H      64.0f
#define R2_LN_INI    94.0f
#define R2_ESPERA    0.74f
enum { R2_VIVA = 0, R2_CAMINHO, R2_PREVIA };

static int r2Nivel(void) {
  if (triUtil) return 1;
  if (triIlha != TRI_LISTA) return 0;
  return triSubmenu >= 0 ? 3 : triPai >= 0 ? 2 : 1;
}
// As quatro colunas de um nivel. O inspetor fica com o que sobra; se sobrar
// pouco (texto grande, rail fixa), as colunas do meio cedem.
static void r2Colunas(int nivel, GfxRect c[4]) {
  float g = ajEscalaBase(), x = triX0(), xf = triXFim(), y = TRI_P_TOPO, h = TRI_P_H, vao = triPx(R2_VAO);
  float w0 = triPx((nivel ? 88.0f : 400.0f) * g), wa = nivel ? triPx(372.0f * g) : 0.0f;
  float wb = triPx((nivel ? 604.0f : 640.0f) * g), minimo = triPx(480.0f);
  float vaos = vao * (nivel ? 3.0f : 2.0f), sobra = xf - x - vaos - w0 - wa - wb;
  if (sobra < minimo) {
    float k = (xf - x - vaos - minimo - (nivel ? w0 : 0.0f)) / (wa + wb + (nivel ? 0.0f : w0));
    if (!nivel) w0 *= k;
    wa *= k; wb *= k;
  }
  c[0] = (GfxRect){ x, y, w0, h }; x += w0 + vao;
  c[1] = (GfxRect){ x, y, wa, h }; if (nivel) x += wa + vao;
  c[2] = (GfxRect){ x, y, wb, h }; x += wb + vao;
  c[3] = (GfxRect){ x, y, xf - x, h };
}
// Onde esta a lista com foco: e o retangulo que o nucleo mede e rola.
static GfxRect r2ListaIlha(void) {
  GfxRect c[4];
  int n = r2Nivel();
  r2Colunas(n, c);
  if (triUtil) return (GfxRect){ c[1].x, c[1].y, c[2].x + c[2].w - c[1].x, c[1].h };
  return n == 1 || n == 2 ? c[1] : c[2];
}

// --- MOVIMENTO -------------------------------------------------------------------
// Placa: mola critica, 95% em 119 ms. Colunas: 95% em 264 ms, 24 e 38 px.
static float r2Placa, r2PlacaV, r2PlacaAlvo;   // y da placa dentro da coluna, sem a rolagem
static int r2PlacaDono = -99;
static float r2Ent = 1.0f, r2EntV;
static int r2EntNivel = -1, r2Dir = 1;
static float r2SecaoY(int j, GfxRect ilha, float *alt);
static int r2AlvoPlaca(float *y, int *dono) {
  if (triIlha == TRI_CHIPS && !triUtil) return 0;
  if (triUtil) return 0;   // as rotas utilitarias desenham o proprio foco
  if (triIlha == TRI_SECOES) {
    GfxRect c[4];
    r2Colunas(0, c);
    *y = r2SecaoY(triSecFoco, c[0], NULL); *dono = -1;
    return 1;
  }
  *y = yDoItem(focoItem); *dono = triSubmenu >= 0 ? triSubmenu : triPai >= 0 ? triPai : -2 - secAtual;
  return 1;
}
// OK vale para a selecao, nunca para onde a placa esta: ela chega no mesmo quadro.
static void r2PlacaChegar(void) {
  int d;
  float y;
  if (r2AlvoPlaca(&y, &d)) { r2Placa = r2PlacaAlvo = y; r2PlacaV = 0; r2PlacaDono = d; }
}
static void r2Atualizar(float dt, int red) {
  float y;
  int d, n = r2Nivel() + (triUtil ? 10 : 0);
  if (r2AlvoPlaca(&y, &d)) {
    r2PlacaAlvo = y;
    if (red || d != r2PlacaDono) { r2Placa = y; r2PlacaV = 0; }
    else r2Placa = anim_mola2(&r2PlacaV, r2Placa, y, dt, NV_MOTION_AJ_FOCO_W);
    r2PlacaDono = d;
  } else r2PlacaDono = -99;
  if (n != r2EntNivel) {
    if (r2EntNivel >= 0) { r2Dir = n > r2EntNivel ? 1 : -1; r2Ent = 0; r2EntV = 0; }
    r2EntNivel = n;
  }
  if (red) r2Ent = fminf(1.0f, r2Ent + dt * 1000.0f / NV_MOTION_FADE_REDUCED_MS);
  else {
    r2Ent = anim_mola2(&r2EntV, r2Ent, 1.0f, dt, NV_MOTION_AJ_PAINEL_W);
    if (r2Ent > 0.999f) r2Ent = 1.0f;
  }
}
static void r2PlacaDesenhar(GfxRect r, float a) {
  float raio = 16.0f / r.h;
  if (a <= 0.004f) return;
  gfx_rect((GfxRect){ r.x - 10, r.y + 2, r.w + 20, r.h + 18 }, 0, GFX_SOMBRA, 1, 0, 0, 0.5f, 0, 0, 0, 0.28f * a);
  if (ajustes_foco_acento() && gfx_foco_placa(r, raio, 1.0f, a)) return;
  if (ajVid()) gfx_cor(r, raio, 1, 1, 1, 0.13f * a);
  else gfx_cor(r, raio, .205f, .223f, .265f, a);
  gfx_luz_canto(r, raio, r.w * 0.5f, -r.h * 0.4f, r.h * 1.5f, 1, 1, 1, 0.07f * a);
}

// --- TEXTO -----------------------------------------------------------------------
// Uma linha, ou duas quando nao cabe. Alinhada pelo centro da linha da lista.
static void r2Rotulo(const char *s, int forte, float x, float yc, float w, float a) {
  TxtEstilo e = forte ? TXT_G23B : TXT_AJ_ITEM;
  if (w < 20.0f) return;
  if ((float)txt_largura(AJ_TEXTO(e), s) <= w) {
    TxtLinha t = ajTxtC(e, s, w);
    txt_desenhar_alpha(t, x, yc - t.h * 0.5f, a);
  } else {
    TxtLinha t = ajTxt(e, "0");
    txt_bloco_corta(AJ_TEXTO(e), s, 243, 242, 239, x, yc - (25.0f + t.h) * 0.5f, w, 25.0f, a, 2);
  }
}
static void r2Titulo(GfxRect c, const char *s, float a) {
  const char *t = i18n(s);
  TxtEstilo e = (float)txt_largura(AJ_TEXTO(TXT_AJ_INSP), t) > c.w - 64.0f || SDL_utf8strlen(t) > 16 ? TXT_ILHA_NOME_L : TXT_AJ_INSP;
  TxtLinha l = ajTxtC(e, t, c.w - 64.0f);
  txt_desenhar_alpha(l, c.x + 32.0f, c.y + 48.0f - l.h * 0.5f, a);
}
static void r2Descricao(GfxRect c, const char *s, float a) {
  TxtLinha l;
  if (!s || !s[0]) return;
  l = ajTxtC(TXT_AJ_18, s, c.w - 64.0f);
  txt_desenhar_alpha(l, c.x + 32.0f, c.y + 72.0f, 0.66f * a);
}

// --- NIVEL 0: SECOES (e o trilho dos outros niveis) --------------------------------
static float r2SecaoY(int j, GfxRect ilha, float *alt) {
  float vaos = 2.0f * 30.0f, livre = ilha.h - 114.0f - 14.0f - vaos;
  float passo = fminf(56.0f, livre / (float)(nSecoes + 1));
  if (alt) *alt = passo - 2.0f;
  return 114.0f + passo * (float)j + 30.0f * (float)(triParental(j) ? 2 : triGrupo(j));
}
static void r2Secoes(GfxRect c, int trilho) {
  int j, g = -1;
  ajIlha(c, NV_R_ISLAND, 1, 0);
  if (!trilho && triIlha == TRI_SECOES && r2PlacaDono == -1) {
    float h;
    r2SecaoY(0, c, &h);
    r2PlacaDesenhar((GfxRect){ c.x + 12.0f, c.y + r2Placa, c.w - 24.0f, h }, 1);
  }
  if (!trilho) r2Titulo(c, "Ajustes", 1);
  for (j = 0; j <= nSecoes; j++) {
    int gj = triParental(j) ? 2 : triGrupo(j);
    int foco = !trilho && triIlha == TRI_SECOES && j == triSecFoco;
    int aberta = trilho ? (triUtil == TRI_U_PARENTAL ? triParental(j) : !triUtil && j == secAtual)
                        : triIlha != TRI_SECOES && j == triSecFoco;
    const char *nome = triParental(j) ? "Controle parental" : TELA[secIni[j]].titulo;
    const char *ic = triParental(j) ? "aj_shield" : TELA[secIni[j]].icone;
    float h, y = c.y + r2SecaoY(j, c, &h), yc = y + h * 0.5f, a = foco || aberta ? 1.0f : trilho ? 0.66f : 0.88f;
    GfxRect r = { c.x + 12.0f, y, c.w - 24.0f, h };
    if (gj != g) {
      g = gj;
      if (!trilho) {
        TxtLinha t = ajTxt(TXT_AJ_16B, triGrupoNome(g));
        txt_desenhar_alpha(t, c.x + 32.0f, y - 14.0f - t.h * 0.5f, 0.55f);
      }
    }
    if (triNavPonteiroLivre()) ponteiro_alvo(r.x, r.y, r.w, r.h, trilho ? NULL : triPontSecao, trilho ? triPontSecao : NULL, j, 0);
    if (trilho) {
      if (aberta) ajNeutro(r, 16.0f, 0.12f, AJ_CHIP_SOL, 1);
      ajIcone(ic, c.x + (c.w - 26.0f) * 0.5f, yc - 13.0f, 26.0f, a);
      continue;
    }
    if (aberta) ajNeutro(r, 16.0f, 0.06f, AJ_CHIP_SOL, 1);
    ajIcone(ic, r.x + 20.0f, yc - 13.0f, 26.0f, a);
    r2Rotulo(i18n(nome), foco, r.x + 62.0f, yc, r.w - 62.0f - (foco ? 48.0f : 16.0f), a);
    if (foco) ajIcone("aj_chevron-right", r.x + r.w - 40.0f, yc - 11.0f, 22.0f, 0.7f);
  }
}

#include "ajustes_r2_icones.inc"

// --- LINHAS ------------------------------------------------------------------------
static int r2Menu(int i) { return TELA[i].tipo == IT_ROT || TELA[i].tipo == IT_SUB; }
static int r2Editando(int op) { return uxEditor == 1 && uxOp == op; }
// O que vai a direita de uma funcao. Devolve a largura usada.
static float r2Valor(int op, float xd, float yc, float larg, int foco, float a) {
  int tipo = ajTipo(op), fv, ed = r2Editando(op);
  char vb[160];
  const char *v;
  float x = xd;
  if (tipo == AJL_TOG) {
    float on = anim_clamp(aj2PilulaOn(op, lig(op)), 0.0f, 1.0f);
    GfxRect r = { xd - 52.0f, yc - 15.0f, 52.0f, 30.0f };
    gfx_cor(r, 0.5f, 1, 1, 1, ((foco ? 0.24f : 0.14f) * (1.0f - on) + 0.38f * on) * a);
    gfx_cor((GfxRect){ r.x + 4.0f + 22.0f * on, yc - 11.0f, 22.0f, 22.0f }, 0.5f, .953f, .949f, .937f, (0.45f + 0.55f * on) * a);
    return 52.0f;
  }
  if (tipo == AJL_ACAO) {
    v = ajEstadoAcao(op);
    ajIcone("aj_arrow-up-right", x - 20.0f, yc - 10.0f, 20.0f, (foco ? 0.8f : 0.5f) * a);
    x -= 20.0f + 12.0f;
  } else {
    if (tipo == AJL_ESC) {
      ajIcone("aj_chevrons-up-down", x - 20.0f, yc - 10.0f, 20.0f, (foco ? 0.8f : 0.5f) * a);
      x -= 20.0f + 12.0f;
    }
    if (ed) { uxValorTexto(op, uxPendente, vb, sizeof vb); v = vb; } else v = textoValor(op);
  }
  if (!v || !v[0]) return xd - x;
  if (op == AJ_TEMA) {
    float r, g, b;
    ajustes_acento(&r, &g, &b);
    gfx_cor((GfxRect){ x - 20.0f, yc - 10.0f, 20.0f, 20.0f }, 0.5f, r, g, b, a);
    x -= 30.0f;
  }
  fv = marcaDoValor(op, v);
  if (fv >= 0) {
    float mw = marca_formato_largura((FormatoMarca)fv, 28.0f);
    marca_formato((FormatoMarca)fv, x - mw, yc - 14.0f, 28.0f, 1, 1, 1, (foco ? 1.0f : 0.66f) * a);
    return xd - x + mw;
  }
  { TxtLinha t = ajTxtC(TXT_AJ_ITEM, v, larg);
    txt_desenhar_alpha(t, x - t.w, yc - t.h * 0.5f, (foco ? 1.0f : 0.66f) * a);
    return xd - x + t.w; }
}
static void r2Linha(int i, GfxRect r, int foco, int aberta, float a) {
  float yc = r.y + r.h * 0.5f, xd = r.x + r.w - 20.0f, tx = r.x + 62.0f, ar, ag, ab, w;
  const Item *it = &TELA[i];
  if (r2Menu(i)) {
    ajIcone(it->icone, r.x + 20.0f, yc - 13.0f, 26.0f, (foco || aberta ? 1.0f : 0.72f) * a);
    if (aberta) {
      ajustes_acento_marca(&ar, &ag, &ab);
      gfx_icone((GfxRect){ xd - 20.0f, yc - 10.0f, 20.0f, 20.0f }, "aj_chevron-right", ar, ag, ab, a);
    } else ajIcone("aj_chevron-right", xd - 20.0f, yc - 10.0f, 20.0f, (foco ? 0.8f : 0.5f) * a);
    r2Rotulo(i18n(it->titulo), foco || aberta, tx, yc, xd - 32.0f - tx, a);
    return;
  }
  if (it->tipo == IT_MAIS) {
    char t[96];
    int n = maisContar(secDoItem[i], NULL, 0);
    if (n == 1) snprintf(t, sizeof t, "%s", i18n("Mais 1 opção"));
    else snprintf(t, sizeof t, i18n("Mais %d opções"), n);
    ajIcone("aj_sliders-horizontal", r.x + 20.0f, yc - 13.0f, 26.0f, (foco ? 1.0f : 0.6f) * a);
    ajIcone("aj_chevron-down", xd - 20.0f, yc - 10.0f, 20.0f, (foco ? 0.8f : 0.5f) * a);
    r2Rotulo(t, foco, tx, yc, xd - 32.0f - tx, (foco ? 1.0f : 0.8f) * a);
    return;
  }
  if (inativa(it->op) || ajLinhaAviso(i)) a *= 0.5f;
  { // O valor tem ate 216. Se o nome nao cabe ao lado, ele quebra em duas linhas
    // (uns 60% da largura) e o valor fica com o resto, nunca menos de 120.
    float nome = (float)txt_largura(AJ_TEXTO(TXT_G23B), i18n(rotuloOpcao(it->op))), larg = xd - 32.0f - 16.0f - tx - nome;
    if (larg < 216.0f && larg < (float)txt_largura(AJ_TEXTO(TXT_AJ_ITEM), textoValor(it->op))) larg += nome * 0.4f;
    if (larg < 120.0f) larg = 120.0f;
    if (larg > 216.0f && ajTipo(it->op) != AJL_LER) larg = 216.0f;
    w = r2Valor(it->op, xd, yc, larg, foco, a); }
  ajIcone(r2Icone(it->op), r.x + 20.0f, yc - 13.0f, 26.0f, (foco ? 1.0f : 0.72f) * a);
  r2Rotulo(i18n(rotuloOpcao(it->op)), foco, tx, yc, xd - w - 16.0f - tx, a);
}

// --- COLUNAS DE LISTA ---------------------------------------------------------------
// Um menu que nao e o do foco: o estado troca so durante o desenho.
typedef struct { int pai, sub; } R2Menu;
static R2Menu r2Abrir(int pai, int sub) { R2Menu m = { triPai, triSubmenu }; triPai = pai; triSubmenu = sub; return m; }
static void r2Fechar(R2Menu m) { triPai = m.pai; triSubmenu = m.sub; }

// Clique numa linha que ainda nao tem o foco: leva o foco ao menu dela.
static void r2PontIr(int i, int b) {
  (void)b;
  if (uxEditor || i < 0 || i >= AJ_N_TELA) return;
  triUtil = TRI_U_NADA; triIlha = TRI_LISTA; focoIndice = 0;
  triSubmenu = TELA[i].tipo == IT_OPC ? triDono(i) : TELA[i].tipo == IT_MAIS && r2Menu(focoItem) && TELA[focoItem].tipo == IT_ROT ? focoItem : -1;
  triPai = paiDoItem[i];
  focar(i); scrollY = velY = 0;
}
static void r2Lista(GfxRect c, int pai, int sub, int papel, int aberto, float a) {
  int i, sec = secAtual, cab = sub >= 0 ? sub : pai >= 0 ? pai : secIni[sec];
  float topo = c.y + R2_LN_INI, base = c.y + c.h - 12.0f, y, rol = 0.0f, g0 = gfx_opacidade_grupo;
  R2Menu m = r2Abrir(pai, sub);
  int toca = triNavPonteiroLivre() && r2Ent > 0.9f;
  ajIlha(c, NV_R_ISLAND, a, 0);
  gfx_opacidade_grupo = g0 * a * (papel == R2_PREVIA ? R2_ESPERA : 1.0f);
  r2Titulo(c, TELA[cab].titulo, 1);
  if (papel == R2_VIVA) rol = scrollY;
  else if (papel == R2_CAMINHO) rol = triRolSalva[pai >= 0];
#ifdef NV_TOUCH_UI
  if (papel == R2_VIVA && ajRolagemLivre() && ajPontLista) {
    float total = 0.0f;
    for (i = secIni[sec]; i < secFim(sec); i++) total += alturaItem(i);
    ajToqueRegistrar(AJT_LISTA, (GfxRect){ c.x, topo, c.w, base - topo }, &scrollY, total - (base - topo), scrollY, sec);
  }
#endif
  { GfxRecorteAnt ra = gfx_recorte_dentro(c.x, topo - 4.0f, c.w, base - topo + 8.0f);
    if (papel == R2_VIVA && triIlha == TRI_LISTA && r2PlacaDono != -99)
      r2PlacaDesenhar((GfxRect){ c.x + 12.0f, topo - rol + r2Placa, c.w - 24.0f, R2_LN_H }, 1);
    y = topo - rol;
    for (i = secIni[sec] + 1; i < secFim(sec); i++) {
      float h = ajAlturaItem(i);
      GfxRect r = { c.x + 12.0f, y, c.w - 24.0f, R2_LN_H };
      if (h <= 0.0f) continue;
      if (y + h >= topo && y <= base) {
        if (papel == R2_CAMINHO && i == aberto) ajNeutro(r, 16.0f, 0.07f, AJ_CHIP_SOL, 1);
        r2Linha(i, r, papel == R2_VIVA && i == focoItem, papel == R2_CAMINHO && i == aberto, 1);
        if (papel == R2_VIVA ? ajPontLista : toca)
          ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, topo, base, papel == R2_VIVA ? ajPonteiroItem : NULL,
                              papel == R2_VIVA ? NULL : r2PontIr, i, 0);
      }
      y += h;
    }
    gfx_recorte_voltar(ra); }
  gfx_opacidade_grupo = g0;
  r2Fechar(m);
}
// Nivel 0: os submenus da secao, com miniatura e uma frase.
static void r2Submenus(GfxRect c, float a) {
  float g0 = gfx_opacidade_grupo, y = c.y + 122.0f, passo = 82.0f;
  int i, n = 0, toca = triNavPonteiroLivre() && r2Ent > 0.9f;
  ajIlha(c, NV_R_ISLAND, a, 0);
  gfx_opacidade_grupo = g0 * a * (triIlha == TRI_CHIPS ? R2_ESPERA : 1.0f);
  if (triParental(triSecFoco)) {
    r2Titulo(c, "Controle parental", 1);
    r2Descricao(c, "O que este perfil pode ver, e por quanto tempo.", 1);
    for (i = 0; i < TRI_P_N; i++) {
      char tit[160], ap[240], val[96];
      const char *ic = NULL;
      int ligado = -1;
      if (!triParentalVisivel(i)) continue;
      tit[0] = ap[0] = val[0] = 0;
      triParentalLinha(i, tit, sizeof tit, ap, sizeof ap, val, sizeof val, &ic, &ligado);
      triLinhaUtil((GfxRect){ c.x + 12.0f, y - 14.0f, c.w - 24.0f, R2_LN_H }, 0, 0.9f, ic, tit, NULL, val, ligado < 0, ligado);
      y += R2_LN_PASSO;
    }
    gfx_opacidade_grupo = g0;
    return;
  }
  r2Titulo(c, TELA[secIni[secAtual]].titulo, 1);
  r2Descricao(c, SECAO_AJUDA[secAtual], 1);
  for (i = secIni[secAtual] + 1; i < secFim(secAtual); i++) if (triMostrar(i) && visivel(i)) n++;
  if (n * passo > c.h - 122.0f - 10.0f) passo = (c.h - 122.0f - 10.0f) / (float)n;
  for (i = secIni[secAtual] + 1; i < secFim(secAtual); i++) {
    GfxRect r = { c.x + 12.0f, y, c.w - 24.0f, passo - 8.0f };
    float yc = r.y + r.h * 0.5f, xd = r.x + r.w - 20.0f, mh = fminf(60.0f, r.h - 4.0f), tx = r.x + 20.0f + 96.0f + 16.0f;
    GfxRect q = { r.x + 20.0f, yc - mh * 0.5f, 96.0f, mh };
    if (!triMostrar(i) || !visivel(i)) continue;
    if (toca) ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, r2PontIr, i, 0);
    if (TELA[i].tipo == IT_MAIS) r2Linha(i, r, 0, 0, 1);
    else {
      TxtLinha t = ajTxtC(TXT_G23B, TELA[i].titulo, xd - 36.0f - tx), s = ajTxtC(TXT_AJ_18, TELA[i].sub, xd - 36.0f - tx);
      ajNeutro(q, 13.0f, 0.07f, AJ_CHIP_SOL, 1);
      ajIcone(TELA[i].icone, q.x + 34.0f, yc - 14.0f, 28.0f, 0.95f);
      txt_desenhar_alpha(t, tx, yc - 1.0f - t.h, 1.0f);
      txt_desenhar_alpha(s, tx, yc + 3.0f, 0.62f);
      ajIcone("aj_chevron-right", xd - 20.0f, yc - 10.0f, 20.0f, 0.5f);
    }
    y += passo;
  }
  gfx_opacidade_grupo = g0;
}

// --- INSPETOR ------------------------------------------------------------------------
// A cena do menu ou da funcao, com o canto arredondado. Vale ate as pecas do
// lote 4: a conta de tamanho (largura x 0,625) ja e a delas.
static float r2Peca(GfxRect c, int sec, int cop) {
  int red = ajustes_animacoes_reduzidas(), mini = !gfx_mini_ativo();
  float w = c.w - 56.0f, h = w * 9.0f / 16.0f, x = c.x + 28.0f, y = c.y + 28.0f, g0 = gfx_opacidade_grupo, f;
  triCenaEscolher(sec, cop, red);
  f = red ? 1.0f : triCenaF;
  if (mini) {
    float px = gfx_px_por_unidade() * ajustes_tamanho_ajustes();
    int mw = (int)(w * px + 0.5f), mh = (int)(h * px + 0.5f);
    if (!triPalcoMini.fbo || (r2Ent >= 1.0f && (mw != triPalcoMini.w || mh != triPalcoMini.h)))
      mini = mw > 8 && mh > 8 && gfx_mini_alvo(&triPalcoMini, mw, mh);
  }
  if (mini) {
    gfx_mini_comecar(&triPalcoMini, 0, 0, (float)triPalcoMini.w / w);
    gfx_opacidade_grupo = 1.0f;
    if (f < 1.0f && triCenaSec[1] != -2) triCenaPintar(triCenaSec[1], triCenaOp[1], 0, 0, w);
    gfx_opacidade_grupo = f;
    if (f > 0.0f) triCenaPintar(sec, cop, 0, 0, w);
    gfx_mini_terminar();
    gfx_opacidade_grupo = g0;
    gfx_mini_desenhar(&triPalcoMini, (GfxRect){ x, y, w, h }, 22.0f, g0);
  } else {
    GfxRecorteAnt ra = gfx_recorte_dentro(x, y, w, h);
    triCenaPintar(sec, cop, x, y, w);
    gfx_recorte_voltar(ra);
  }
  return y + h + 26.0f;
}
static float r2Fato(GfxRect c, float y, const char *rot, const char *val) {
  float x = c.x + 28.0f, w = c.w - 56.0f - 128.0f;
  TxtLinha l = ajTxtC(TXT_AJ_18, rot, 118.0f), v;
  int longo = (float)txt_largura(AJ_TEXTO(TXT_AJ_VALOR), val) > w;
  txt_desenhar_alpha(l, x, y + 14.0f - l.h * 0.5f, 0.6f);
  if (longo) return y + txt_bloco_corta(AJ_TEXTO(TXT_AJ_VALOR), val, 243, 242, 239, x + 128.0f, y, w, 27.0f, 1, 2) + 8.0f;
  v = ajTxtC(TXT_AJ_VALOR, val, w);
  txt_desenhar_alpha(v, x + 128.0f, y + 14.0f - v.h * 0.5f, 1);
  return y + 36.0f;
}
// "Como esta agora": ate cinco valores do primeiro menu.
static void r2ComoEsta(GfxRect c, float y, int menu) {
  int i = menu, n = 0;
  float x = c.x + 28.0f, w = c.w - 56.0f;
  while (i < secFim(secAtual) && !(TELA[i].tipo == IT_ROT && visivel(i))) i++;
  for (i++; i < secFim(secAtual) && TELA[i].tipo == IT_OPC && n < 5 && y + 80.0f < c.y + c.h; i++) {
    int op = TELA[i].op;
    TxtLinha l, v;
    if (!visivel(i) || OPCOES[op].tipo == OP_ACAO || inativa(op)) continue;
    if (!n) { l = ajTxt(TXT_AJ_16B, "Como está agora"); txt_desenhar_alpha(l, x, y, 0.55f); y += 32.0f; }
    else gfx_cor((GfxRect){ x, y - 1.0f, w, 1.0f }, 0, 1, 1, 1, 0.08f);
    v = ajTxtC(TXT_G21B, textoValor(op), w * 0.45f);
    l = ajTxtC(TXT_AJ_TEXTO, rotuloOpcao(op), w - v.w - 20.0f);
    txt_desenhar_alpha(l, x, y + 21.0f - l.h * 0.5f, 0.88f);
    txt_desenhar_alpha(v, x + w - v.w, y + 21.0f - v.h * 0.5f, 1);
    y += 42.0f; n++;
  }
}
static void r2Inspetor(GfxRect c, int nivel, float a) {
  float g0 = gfx_opacidade_grupo, x = c.x + 28.0f, w = c.w - 56.0f, y;
  int parental = nivel == 0 && triParental(triSecFoco), i = nivel ? focoItem : -1, op = -1, cop = -1;
  const char *tit, *aj;
  char resumo[400], v[160];
  ajIlha(c, NV_R_ISLAND, a, 0);
  gfx_opacidade_grupo = g0 * a;
  if (!nivel && !parental) for (i = secIni[secAtual] + 1; i < secFim(secAtual) && !(r2Menu(i) && triMostrar(i) && visivel(i)); i++) {}
  if (parental) { tit = "Controle parental"; aj = "Limites deste perfil: idade, horário, busca e filmes."; }
  else if (TELA[i].tipo == IT_OPC) { op = cop = TELA[i].op; tit = rotuloOpcao(op); aj = uxResumo(op); }
  else if (TELA[i].tipo == IT_MAIS) {
    tit = "Mais opções"; aj = resumo; resumo[0] = 0;
    maisContar(secAtual, resumo, sizeof resumo);
  } else {
    int r = i;
    while (TELA[r].tipo == IT_SUB && r + 1 < secFim(secAtual)) r++;
    tit = TELA[i].titulo; aj = TELA[i].sub; cop = -10 - r;
  }
  y = r2Peca(c, parental ? AJS_CONTAS : secAtual, cop);
  if (op == AJ_TEMA && r2Editando(op)) tit = V_TEMA[uxPendente];
  y += ajBloco(TXT_G30B, tit, x, y, w, 36.0f, 1, 2) + 8.0f;
  if (aj && aj[0]) y += (aj == resumo ? txt_bloco_corta_bruto : txt_bloco_corta)(AJ_TEXTO(TXT_AJ_TEXTO), aj, 243, 242, 239, x, y, w, 29.0f, 0.8f, 4) + 16.0f;
  if (op >= 0) {
    int tipo = ajTipo(op), req = inativa(op) || ajLinhaAviso(i) ? uxRequisito(op) : -1;
    if (tipo == AJL_ESC) {
      uxValorTexto(op, r2Editando(op) ? uxPendente : uxValorAtual(op), v, sizeof v);
      y = r2Fato(c, y, "Agora", v);
    } else if ((tipo == AJL_TOG || tipo == AJL_NUM) && uxTemPadrao(op)) {
      uxValorTexto(op, uxValorPadrao(op), v, sizeof v);
      y = r2Fato(c, y, "Padrão", v);
    }
    if (escopoDe(op) != ESC_NENHUM) y = r2Fato(c, y, "Vale para", i18n(uxEscopo(op)));
    if (req >= 0) {   // diz o que falta e o que o OK faz
      char dep[300];
      ajAvisoTexto(op, dep, sizeof dep);
      y += txt_bloco_corta_bruto(AJ_TEXTO(TXT_AJ_TEXTO), dep, 243, 242, 239, x, y + 6.0f, w, 29.0f, 1, 3) + 14.0f;
    }
    if (r2Editando(op) && ajEmLinha(op)) {
      TxtLinha t = ajTxtC(TXT_AJ_18, "← → Ajustar · OK Confirmar · Voltar Cancelar", w);
      txt_desenhar_alpha(t, x, y + 6.0f, 0.8f);
    } else if (triSegElegivel(op)) {
      TxtLinha t = ajTxtC(TXT_AJ_18, debIdx(op) >= 0 ? "OK: opções · Segure OK: testar chave" : "OK: gerenciar · Segure OK: desconectar", w);
      txt_desenhar_alpha(t, x, y + 6.0f, 0.66f);
    }
  } else if (!parental && i >= 0 && TELA[i].tipo != IT_MAIS && (nivel == 0 || TELA[i].tipo == IT_SUB)) r2ComoEsta(c, y, i);
  gfx_opacidade_grupo = g0;
}

// --- TOPO ----------------------------------------------------------------------------
static float r2TopoFim(void) {   // onde comeca a capsula do relogio
  float ix, iy, iw, ih, ui = gfx_escala_ui(), fim = triXFim();
  if (ui <= 0.0f) ui = 1.0f;
  if (ilha_rect(&ix, &iy, &iw, &ih) && (ix + iw) * ui > NV_LAYOUT_REAL_W * 0.5f) return triPx(ix * ui) - 16.0f;
  if (ajustes_relogio_ligado()) fim = triPx(NV_LAYOUT_REAL_W - 32.0f - ilha_relogio_largura() - 54.0f * ui) - 16.0f;
  return fim;
}
static void r2Botoes(float a) {
  static const char *const ic[] = { "aj_search", "aj_sliders-horizontal", "aj_wand-sparkles", "aj_rotate-ccw", "aj_sparkles" };
  static const char *const rot[] = { "Buscar ajuste", "Avançado", "Predefinições", "Diferentes do padrão", "O que o Nuvio faz?" };
  GfxRect c[4];
  float x, y = triPx(32.0f), h = triPx(52.0f), fim = r2TopoFim(), total = 0.0f, w[TRI_C_N];
  char t[TRI_C_N][200];
  int i, difs = uxContarDiferencas(), curto;
  r2Colunas(0, c);
  x = c[2].x - 10.0f;
  for (i = 0; i < TRI_C_N; i++) {
    if (i == TRI_C_AV && lig(AJ_AVANCADAS)) snprintf(t[i], sizeof t[i], "%s · %s", i18n(rot[i]), i18n("Ligado"));
    else if (i == TRI_C_DIF && difs) snprintf(t[i], sizeof t[i], "%s · %d", i18n(rot[i]), difs);
    else snprintf(t[i], sizeof t[i], "%s", i18n(rot[i]));
    w[i] = 14.0f + 22.0f + 10.0f + (float)txt_largura(AJ_TEXTO(TXT_AJ_VALOR), t[i]) + 14.0f;
    total += w[i];
  }
  // Nao cabe (idioma longo, texto grande): so o botao em foco mostra o nome.
  curto = x + total > fim;
  for (i = 0; i < TRI_C_N; i++) {
    float f = triChipF[i], ar, ag, ab;
    int nome = !curto || f > 0.5f;
    GfxRect r = { x, y, nome ? w[i] : 50.0f, h };
    if (triNavPonteiroLivre()) ponteiro_alvo(r.x, r.y, r.w, r.h, triPontChip, NULL, i, 0);
    if (f > 0.01f) {
      ajNeutro(r, h * 0.5f, 0.16f, AJ_CHIP_SOL, f * a);
      gfx_luz_canto(r, 0.5f, r.w * 0.5f, -r.h * 0.4f, r.h * 1.5f, 1, 1, 1, 0.07f * f * a);
    }
    if (i == TRI_C_AV && lig(AJ_AVANCADAS)) {
      ajustes_acento_marca(&ar, &ag, &ab);
      gfx_icone((GfxRect){ x + 14.0f, y + h * 0.5f - 11.0f, 22.0f, 22.0f }, ic[i], ar, ag, ab, a);
    } else ajIcone(ic[i], x + 14.0f, y + h * 0.5f - 11.0f, 22.0f, (0.8f + 0.2f * f) * a);
    if (nome) {
      TxtLinha l = txt_linha_corta_bruta(AJ_TEXTO(TXT_AJ_VALOR), t[i], AJ_TX, fmaxf(40.0f, fim - x - 46.0f));
      txt_desenhar_alpha(l, x + 46.0f, y + (h - l.h) * 0.5f, (0.88f + 0.12f * f) * a);
    }
    x += r.w;
  }
}
static void r2Caminho(float a) {
  const char *p[5];
  GfxRect c[4];
  float x, x0, yc = triPx(58.0f), fim = r2TopoFim();
  int n = 0, i;
  r2Colunas(1, c);
  x = x0 = c[1].x;
  p[n++] = "Ajustes";
  if (triUtil == TRI_U_DIF) p[n++] = "Diferentes do padrão";
  else if (triUtil == TRI_U_PRESETS) p[n++] = "Predefinições";
  else if (triUtil == TRI_U_REVISAO) {
    p[n++] = triUtilVolta == TRI_U_DIF ? "Diferentes do padrão" : "Predefinições";
    p[n++] = "Prévia da mudança";
  } else if (triUtil == TRI_U_PARENTAL) p[n++] = "Controle parental";
  else {
    p[n++] = TELA[secIni[secAtual]].titulo;
    if (triPai >= 0) p[n++] = TELA[triPai].titulo;
    if (triSubmenu >= 0) p[n++] = TELA[triSubmenu].titulo;
  }
  for (i = 0; i < n && x < fim - 40.0f; i++) {
    int ult = i == n - 1;
    TxtLinha t = ajTxtC(ult ? TXT_G23B : TXT_AJ_ITEM, p[i], fim - x);
    txt_desenhar_alpha(t, x, yc - t.h * 0.5f, (ult ? 1.0f : 0.66f) * a);
    x += t.w;
    if (!ult) { ajIcone("aj_chevron-right", x + 12.0f, yc - 9.0f, 18.0f, 0.5f * a); x += 42.0f; }
  }
  if (!triUtil && triNavPonteiroLivre()) ponteiro_alvo(x0, yc - 26.0f, x - x0, 52.0f, NULL, triPontSubVoltar, 0, 0);
}

// --- A TELA --------------------------------------------------------------------------
static void r2Utilitario(GfxRect c[4], int modal) {
  GfxRect m = r2ListaIlha();
  (void)modal;
  if (triUtil == TRI_U_DIF) {
    static const char *const rot[] = { "Restaurar tudo", "Desfazer" };
    static const char *const ic[] = { "aj_rotate-ccw", "aj_corner-up-left" };
    ajIlha(m, NV_R_ISLAND, 1, 0);
    triListaCabecalho(m, "Diferentes do padrão", uxNDifs ? "" : "Tudo está no padrão", 1);
    aj2DesenharDiferencas();
    triPilulas(m, rot, ic, 1 + (rvUndoN > 0), triAcao, 1);
  } else if (triUtil == TRI_U_PRESETS) triPresetsDesenhar();
  else if (triUtil == TRI_U_REVISAO) triRevisaoDesenhar();
  else triParentalDesenhar();
  if (ajPenParentEditor < 0) {
    ajIlha(c[3], NV_R_ISLAND, 1, 0);
    if (triUtil == TRI_U_DIF) aj2InspetorDiferencas(); else triUtilInspetor(triInspMiolo());
  }
}
static void r2Desenhar(int modal, float g0) {
  int n = r2Nivel(), red = ajustes_animacoes_reduzidas();
  int largo = uxEditor == 1 && uxOp >= 0 && triEditorLargo(uxOp), ed = triEditorBlade() || largo;
  GfxRect c[4];
  float e = r2Ent, a = 0.25f + 0.75f * e, d = red ? 0.0f : (1.0f - e) * (float)r2Dir;
  r2Colunas(n, c);
  gfx_opacidade_grupo = g0;
  if (!n) r2Botoes(1); else r2Caminho(1);
  r2Secoes(c[0], n > 0);
  if (triUtil) r2Utilitario(c, modal);
  else {
    GfxRect b = c[2], in = c[3];
    b.x += 24.0f * d; in.x += 38.0f * d;
    if (!n) r2Submenus(b, a);
    else if (n == 3) {
      r2Lista(c[1], triPai, -1, R2_CAMINHO, triSubmenu, 1);
      r2Lista(b, triPai, triSubmenu, R2_VIVA, -1, a);
    } else {
      r2Lista(c[1], triPai, -1, R2_VIVA, -1, 1);
      if (TELA[focoItem].tipo == IT_SUB) r2Lista(b, focoItem, -1, R2_PREVIA, -1, a);
      else if (TELA[focoItem].tipo == IT_ROT) r2Lista(b, triPai, focoItem, R2_PREVIA, -1, a);
    }
    if (!ed) r2Inspetor(in, n, a);
  }
  // O editor cobre o inspetor ate o popup (lote 3) sair da propria linha.
  if (ed || ajPenParentEditor >= 0) {
    GfxRect m = triInspR();
    float k = anim_suave(triEditorF);
    ponteiro_camada();
#ifdef NV_TOUCH_UI
    ajToqueCamada();
#endif
    if (ajPenParentEditor >= 0) { ajIlha(m, NV_R_ISLAND, 1, 0); triParentalEscolha(m); }
    else {
      gfx_opacidade_grupo = g0 * k;
      gfx_transformar(m.x, m.y, 1.0f, 0.0f, 16.0f * (1.0f - k));
      if (largo) aj2DesenharEditor();
      else if (ajPaleta(uxOp)) { ajIlha(m, NV_R_ISLAND, 1, 0); triPaletaBlade(m); }
      else triEditor(m);
      gfx_sem_transformar();
    }
  }
  gfx_opacidade_grupo = g0;
}
