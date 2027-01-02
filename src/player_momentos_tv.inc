// CENAS MARCADAS, O QUE EU PERDI? E NESTE EPISODIO NA TV (Fluxo 11, 26/12/2026). Incluido por
// player.c. As duas primeiras sao a mesma folha: o trilho do video com os instantes, a lista em
// que a linha em foco cresce, e uma linha de acao embaixo. A terceira e a grade do elenco.
#define MTV_W 760.0f
#define MTV_JANELA 508.0f
static struct {
  FtvViva l; FtvMola luz, fim, ac[3], pes[NESTE_FIXO_MAX + NESTE_MAX];
  int sel, nM; PerdiMomento m[PERDI_MOMENTOS_MAX]; unsigned doId;   // O que eu perdi?
  int pes_; float rol, vrol;                                        // Neste episodio
  int origem;                                                       // item de Opcoes de onde veio + 1
  char pessoa[128];                                                 // foto escolhida na pausa
  float cobrePausa;
  int quadros;                                                      // pediu quadros ao Seekr: soltar ao fechar
  float marca, dt; Uint32 t;
} mtv = { .l = { .fechada = 60.0f, .aberta = 188.0f, .vao = 4.0f } };
static int mtvLigado(void) { return osdNovo(); }
static int mtvAberta(void) {
  return (nesteAberto || perdiAberto || cenasAberto) && mtvLigado();
}
static int mtvTecla(const SDL_Event *e);
static void mtvFora(int a, int b) {
  SDL_Event e = { .key = { .type = SDL_KEYDOWN, .keysym.sym = SDLK_ESCAPE } };
  (void)a; (void)b;
  if (mtvAberta()) mtvTecla(&e);
}
// A pausa fica montada enquanto a folha está aberta. Só a folha recebe
// cliques. Fora dela, recue a mesma camada que a tecla Voltar.
static int mtvAlvos(GfxRect c, float a) {
  if (!ponteiro_ativo() || !mtvAberta() || !aberto || saindo || a <= .5f) return 0;
  ponteiro_alvo(0, 0, NV_VTELA_W, NV_VTELA_H, NULL, mtvFora, 0, 0);
  ponteiro_alvo(c.x, c.y - 64, c.w, c.h + 64, NULL, NULL, 0, 0);
  return 1;
}

static void mtvPasso(void) {
  Uint32 t = SDL_GetTicks();
  mtv.dt = mtv.t && t - mtv.t < 200 ? (float)(t - mtv.t) / 1000.0f : 0.016f;
  if (mtv.dt > 0.05f) mtv.dt = 0.05f;
  mtv.t = t;
}
// O quadro do video naquele segundo, quando o Seekr tem um perto dele. Nunca o de outra cena.
static GLuint mtvQuadro(double seg) {
  GLuint t = 0; double cue = -1.0; int est;
  if (!ajustes_seekr_habilitado() || !seekr_tem_chave()) return 0;
  est = seekr_estado();
  if (est != SEEKR_PRONTO && est != SEEKR_BUSCANDO) return 0;
  mtv.quadros = 1;
  if (!seekr_quadro_lado(seg, &t, &cue) || cue < 0.0 || fabs(cue - seg) > 15.0) return 0;
  return t;
}
static void mtvSoltarQuadros(void) { if (mtv.quadros && !cenasAberto && !perdiAberto && !opcoesAberta()) { mtv.quadros = 0; seekr_ocioso(); } }
static const char *mtvCena(void) {
  const CatItem *c = item(); const CatEp *ep;
  if (epE > 0) for (int i = 0; i < cat_n_episodios(idxAtual()); i++) if ((ep = cat_episodio(idxAtual(), i)) && ep->temporada == epT && ep->episodio == epE) { if (ep->thumb[0] && !tex_falhou(ep->thumb)) return ep->thumb; break; }
  return c ? c->backdrop : "";
}
// A foto da linha: o quadro da cena; sem ele, um selo com icone ou numero que vira a foto do
// episodio quando a linha abre (a mesma foto repetida em toda linha nao diria nada).
static void mtvFoto(GfxRect r, float F, double seg, const char *ic, const char *txt, float luz, float a) {
  GfxRect p = ftv_mistura((GfxRect){ r.x + 10, r.y + 5, 89, 50 }, (GfxRect){ r.x + 14, r.y + 14, 284, 160 }, F);
  float raio = 10.0f + 6.0f * F; GLuint t = mtvQuadro(seg);
  if (t) { gfx_tex_aspect_atual = 16.0f / 9.0f; gfx_rect(p, t, GFX_CARD, 0, 0, 0, raio / p.h, 0, 0, 0, a); gfx_tex_aspect_atual = 0.0f; return; }
  (void)luz;
  if (F > 0.01f) ftv_foto(p, raio, mtvCena(), a * F);
  if (F < 0.99f) {
    gfx_cor(p, raio / p.h, 1, 1, 1, 0.09f * a * (1 - F));
    if (ic) gfx_icone((GfxRect){ p.x + p.w * .5f - 12, p.y + p.h * .5f - 12, 24, 24 }, ic, .95f, .95f, .94f, .86f * a * (1 - F));
    else ftv_texto(TXT_G22M, txt, p.x + p.w * .5f, p.y + p.h * .5f, 70, 2, 0, .86f, a * (1 - F));
  }
}
// O trilho do video com os instantes da folha. `sel` cresce e desliza de um para o outro.
static void mtvTrilho(float X, float y, const int *seg, int n, int sel, float a) {
  double off = 0.0, tot = 0.0; float k, x = X + 36.0f, w = 688.0f;
  if (!barraFilme(&off, &tot)) { off = 0.0; tot = duracaoSeg; }
  if (tot <= 1.0) return;
  k = anim_clamp((float)((off + posSeg) / tot), 0, 1);
  gfx_cor((GfxRect){ x, y, w, 5 }, .5f, 1, 1, 1, .20f * a);
  gfx_cor((GfxRect){ x, y, w * k, 5 }, .5f, 1, 1, 1, .52f * a);
  for (int i = 0; i < n; i++) gfx_cor((GfxRect){ x + w * anim_clamp((float)(seg[i] / tot), 0, 1) - 5, y - 2.5f, 10, 10 }, .5f, 1, 1, 1, .85f * a);
  gfx_cor((GfxRect){ x + w * k - 2, y - 8.5f, 4, 22 }, 2.0f / 22.0f, 1, 1, 1, a);
  if (sel >= 0 && sel < n) {
    float alvo = anim_clamp((float)(seg[sel] / tot), 0, 1);
    mtv.marca = mtv.marca < 0.0f || playerAnimReduzida() ? alvo : anim_mola(mtv.marca, alvo, mtv.dt, 14.0f);
    gfx_cor((GfxRect){ x + w * mtv.marca - 9, y - 6.5f, 18, 18 }, .5f, 1, 1, 1, a);
  }
}
// A linha de acao de baixo.
static void mtvLinha(GfxRect r, const char *ic, const char *nome, const char *val, float f, float a) {
  float cy = r.y + r.h * .5f, w;
  ftv_item_ini(r, f); ftv_linha(r, 24, f, a);
  ftv_icone(ic, r.x + 22, cy, 28, f, 1, a);
  w = ftv_texto(TXT_V2_LN, nome, r.x + 72, cy, 420, 0, f, 1, a);
  if (val) ftv_texto(TXT_G22M, val, r.x + r.w - 22, cy, r.w - 120 - w, 1, f, .66f, a);
  ftv_item_fim();
}
static float mtvJanela(int n) { float h = n > 0 ? ftv_viva_altura(&mtv.l, n) : 0.0f; return h < MTV_JANELA ? h : MTV_JANELA; }
// Discreto: enquanto a mao esta na lista, as outras linhas recuam.
static float mtvForca(float f) { return ajustes_player_foco == 2 ? 1.0f - 0.38f * anim_clamp(mtv.luz.x, 0, 1) * (1.0f - anim_clamp(f, 0, 1)) : 1.0f; }

// --- cenas marcadas ----------------------------------------------------------------
static int cenasTemNova(void) {
  const CatItem *c = item();
  return c && !cenas_tem_perto(c->imdb, epE > 0 ? epT : 0, epE > 0 ? epE : 0, (int)player_posicao_filme_seg());
}
static float cenasTvAltura(void) { int n = cenasDoTituloAtual(NULL, 0); return 60.0f + mtvJanela(n) + (cenasTemNova() || cenasSel >= n ? 72.0f : 0.0f) + 20.0f; }
// capituloNome pode devolver um ponteiro para a propria lista. Cada folha
// guarda a lista ate terminar o desenho e so a ordena no primeiro uso.
typedef struct { MkvCap v[MKV_MAX_CAPS]; int n; } MtvCapitulos;
static const char *mtvCapitulo(MtvCapitulos *caps, int seg, char *b, size_t t) {
  if (caps->n < 0) caps->n = capitulosDoArquivo(caps->v, MKV_MAX_CAPS);
  int i = capituloEm(caps->v, caps->n, seg);
  return i >= 0 ? capituloNome(caps->v, i, b, t) : "";
}
static void mtvTempoCapitulo(char *b, size_t t, const char *tm, const char *cap) {
  // Cabem os 15 bytes do tempo, separador e 63 bytes do nome. O limite
  // visual e aplicado em pixels por ftv_texto, sem partir o UTF-8 aqui.
  snprintf(b, t, "%s%s%s", tm, cap[0] ? " \xc2\xb7 " : "", cap);
}
static void cenasTvFocar(int i, int ac) { if (i != cenasSel) cenasAcao = 0; cenasSel = i; if (ac >= 0) cenasAcao = ac; }
static void cenasTvAtivar(int i, int ac) { cenasTvFocar(i, ac); pedCenasExec = 1; }
static void cenasTvMarcar(void) {
  MarcaCena m[MARCACENA_MAX]; int n, s = (int)player_posicao_filme_seg();
  cenas_tecla();
  n = cenasDoTituloAtual(m, MARCACENA_MAX);
  for (int i = 0; i < n; i++) if (abs(m[i].seg - s) <= MARCACENA_JUNTA_SEG) cenasSel = i;
  cenasAcao = 0;
}
static void corpoCenasTv(GfxRect c, float a, void *u) {
  static const char *const IC[3] = { "pl_play-f", "aj_send", "aj_trash-2" }, *const NM[3] = { "Ir para", "Enviar", "Remover" };
  MarcaCena m[MARCACENA_MAX]; int seg[MARCACENA_MAX], n = cenasDoTituloAtual(m, MARCACENA_MAX), i, nova = cenasTemNova(), pt = cenasAberto && mtvAlvos(c, a);
  float X = c.x + c.w - MTV_W, topo = c.y + 60.0f, jan = mtvJanela(n); char b[96], tm[16];
  MtvCapitulos caps;
  caps.n = -1;
  (void)u; mtvPasso();
  if (cenasSel > n || (cenasSel == n && !nova)) cenasSel = n - 1;
  if (cenasSel < 0) cenasSel = 0;
  for (i = 0; i < n; i++) seg[i] = m[i].seg;
  if (cenasSel < n) mtv.sel = cenasSel;
  if (mtv.sel >= n) mtv.sel = n - 1;
  ftv_foco(&mtv.luz, cenasSel < n, mtv.dt); ftv_foco(&mtv.fim, cenasSel >= n, mtv.dt);
  for (i = 0; i < 3; i++) ftv_foco(&mtv.ac[i], cenasAcao == i, mtv.dt);
  ftv_viva_passo(&mtv.l, 1 + epT * 1000 + epE, n, mtv.sel, jan);
  mtvTrilho(X, c.y + 28, seg, n, mtv.sel, a);
  { GfxRecorteAnt rec = gfx_recorte_dentro(c.x, topo - 2, c.w, jan + 4);
    for (int pass = 0; pass < 2; pass++) for (i = 0; i < n; i++) {
      float f = mtv.l.f[i], h, y, F, cur, com, q, L; GfxRect r;
      if ((f > .02f) != pass) continue;
      y = topo + ftv_viva_y(&mtv.l, i, &h); r = (GfxRect){ X + 28, y, 704, h };
      if (y + h < topo - 4 || y > topo + jan + 4) continue;
      float inicio = fmaxf(topo, y), fim = fminf(y + h, topo + jan);
      if (fim <= inicio) continue;
      if (pt) ponteiro_alvo(r.x, inicio, r.w, fim - inicio, cenasTvFocar, cenasTvAtivar, i, i == cenasSel ? cenasAcao : 0);
      L = anim_clamp(mtv.luz.x, 0, 1); F = anim_clamp(f, 0, 1); ftv_viva_luz(r, F * L, a); ftv_viva_textos(f, &cur, &com);
      q = a * mtvForca(f);
      mtvFoto(r, F, m[i].seg, "pl_bookmark", NULL, L, q);
      marcacena_tempo(m[i].seg, tm, sizeof tm);
      { const char *cap = mtvCapitulo(&caps, m[i].seg, b, sizeof b);
        if (cur > .01f) {
          float x = ftv_viva_texto_x(r, F);
          GfxRecorteAnt texto = gfx_recorte_dentro(r.x, y, r.w - 24, h);
          float w = ftv_texto(TXT_V2_LN, tm, x, y + 30, 120, 0, F * L, 1, q * cur);
          ftv_texto(TXT_G22M, cap, x + w + 18, y + 30, r.w - 160 - w, 0, F * L, .66f, q * cur);
          gfx_recorte_voltar(texto);
        }
        if (com > .01f) {
          float claro = F * L, x = r.x + 322, yb = y + 118 + 10 * (1 - com);
          int escuro = claro > .5f && ajustes_player_foco != 2;
          GfxRecorteAnt texto = gfx_recorte_dentro(r.x, y, r.w, h);
          ftv_texto(TXT_G22M, cap[0] ? cap : linhaEp, x, y + 30, 360, 0, claro, .66f, q * com);
          ftv_texto(TXT_PAPEL_DISPLAY, tm, x, y + 74, 360, 0, claro, 1, q * com);
          for (int k = 0; k < 3; k++) {   // a acao em foco abre o nome; as outras ficam no icone
            float g = anim_clamp(mtv.ac[k].x, 0, 1), lw = 72.0f + (float)txt_largura(TXT_G23B, i18n(NM[k])), w = 48.0f + (lw - 48.0f) * g, on = g * L, t;
            GfxRect p = { x, yb, w, 48 };
            if (escuro) { gfx_cor(p, .5f, GFX_TOK_RGB(NV_C_GLASS_BG), q * com * (.10f + .90f * on)); t = on > .5f ? .95f : .06f; }
            else { gfx_cor(p, .5f, 1, 1, 1, q * com * (.12f + .84f * on)); t = on > .5f ? .05f : .95f; }
            gfx_icone((GfxRect){ x + 12, yb + 12, 24, 24 }, IC[k], t, t, t, q * com);
            if (g > .4f) { int v = (int)(t * 255); TxtLinha l = txt_linha(TXT_G23B, i18n(NM[k]), v, v, v, 255); txt_desenhar_alpha(l, x + 46, yb + 24 - l.h * .5f, q * com * anim_clamp((g - .4f) / .6f, 0, 1)); }
            float t0 = fmaxf(inicio, p.y), t1 = fminf(fim, p.y + p.h);
            if (pt && i == cenasSel && t1 > t0) ponteiro_alvo(p.x, t0, p.w, t1 - t0, cenasTvFocar, cenasTvAtivar, i, k);
            x += w + 10.0f;
          }
          gfx_recorte_voltar(texto);
        } }
    }
    gfx_recorte_voltar(rec); }
  if (nova) {
    GfxRect r = { X + 28, topo + jan + 8, 704, 64 };
    if (pt) ponteiro_alvo(r.x, r.y, r.w, r.h, cenasTvFocar, cenasTvAtivar, n, 0);
    marcacena_tempo((int)player_posicao_filme_seg(), tm, sizeof tm);
    mtvLinha(r, "pl_star", i18n("Marcar cena"), tm, mtv.fim.x, a);
  }
}

// --- o que eu perdi? ------------------------------------------------------------------
// Texto corrido, espera e erro usam o mesmo corpo; so os momentos viram lista.
static const char *perdiTvTexto(int *pronto) {
  const char *t = perdiMensagem(pronto);
#ifdef NV_PLAYER_DEBUG
  if (getenv("NUVIO_TESTE_PERDI")) { t = getenv("NUVIO_TESTE_PERDI"); *pronto = 1; }
#endif
  if (!*pronto) { mtv.nM = 0; mtv.doId = 0; }
  else if (mtv.doId != perdiSessao + perdiId * 64u + 1u) { mtv.doId = perdiSessao + perdiId * 64u + 1u; mtv.nM = perdi_momentos(t, posSeg, mtv.m, PERDI_MOMENTOS_MAX); mtv.sel = 0; }
  return t;
}
static int perdiTvEspera(void) { PerdiResultado r; char b[8]; return perdiModo <= PERDI_MODO_PEDIR_HIST && perdifio_estado(perdiId, &r, b, sizeof b) == PERDIFIO_CARREGANDO; }
static float perdiTvAltura(void) {
  int p; const char *t = perdiTvTexto(&p); float h;
  if (mtv.nM) return 60.0f + mtvJanela(mtv.nM) + 72.0f + 58.0f;
  if (!p && perdiTvEspera()) h = 60.0f + 188.0f;
  else h = 28.0f + txt_bloco_bruto(TXT_AJ_ITEM, t, 0, 0, 0, 0, 0, 688, 34, 0, 14) + 12.0f;
  return h + 72.0f + (p ? 58.0f : 20.0f);
}
static void perdiTvIr(int seg) {
  MarcaCena m; double off = 0.0, tot;
  memset(&m, 0, sizeof m);
  if (barraFilme(&off, &tot)) seg += (int)off;
  m.seg = seg;
  perdiFechar(); cenasPular(&m);
  if (!tocando && !saindo) alternarTocando();
}
static void perdiTvOk(void) {
  if (mtv.sel < mtv.nM) { perdiTvIr(mtv.m[mtv.sel].seg); return; }
  perdiFechar(); pausao_dispensar();
  if (!tocando && !saindo) alternarTocando();
}
static int pedPerdiOk;
static void perdiTvFocar(int i, int b) { (void)b; mtv.sel = i; }
static void perdiTvAtivar(int i, int b) { (void)b; mtv.sel = i; pedPerdiOk = 1; }
static void corpoPerdiTv(GfxRect c, float a, void *u) {
  int pronto, seg[PERDI_MOMENTOS_MAX], n, i, pt = perdiAberto && mtvAlvos(c, a); const char *txt = perdiTvTexto(&pronto);
  float X = c.x + c.w - MTV_W, topo = c.y + 60.0f, y, jan; char tm[16], b[96];
  static int ult;
  MtvCapitulos caps;
  caps.n = -1;
  (void)u; mtvPasso();
  n = mtv.nM; jan = mtvJanela(n);
  if (mtv.sel > n) mtv.sel = n;
  if (mtv.sel < 0) mtv.sel = 0;
  if (mtv.sel < n) ult = mtv.sel;
  if (ult >= n) ult = n > 0 ? n - 1 : 0;
  ftv_foco(&mtv.luz, mtv.sel < n, mtv.dt); ftv_foco(&mtv.fim, mtv.sel >= n, mtv.dt);
  if (n) {
    for (i = 0; i < n; i++) seg[i] = mtv.m[i].seg;
    ftv_viva_passo(&mtv.l, -2 - (int)(perdiSessao % 100000u), n, ult, jan);
    mtvTrilho(X, c.y + 28, seg, n, ult, a);
    for (int pass = 0; pass < 2; pass++) for (i = 0; i < n; i++) {
      float f = mtv.l.f[i], h, F, cur, com, q, L = anim_clamp(mtv.luz.x, 0, 1); GfxRect r;
      if ((f > .02f) != pass) continue;
      y = topo + ftv_viva_y(&mtv.l, i, &h); r = (GfxRect){ X + 28, y, 704, h };
      if (pt) ponteiro_alvo(r.x, r.y, r.w, r.h, perdiTvFocar, perdiTvAtivar, i, 0);
      F = anim_clamp(f, 0, 1); ftv_viva_luz(r, F * L, a); ftv_viva_textos(f, &cur, &com); q = a * mtvForca(f);
      snprintf(b, sizeof b, "%d", i + 1); mtvFoto(r, F, mtv.m[i].seg, NULL, b, L, q);
      marcacena_tempo(mtv.m[i].seg, tm, sizeof tm);
      if (cur > .01f) {
        float w = ftv_texto(TXT_G22M, tm, r.x + r.w - 22, y + 30, 120, 1, F * L, .66f, q * cur);
        GfxRecorteAnt texto = gfx_recorte_dentro(r.x, y, r.w - 44 - w, h);
        ftv_texto(TXT_V2_LN, mtv.m[i].nome, ftv_viva_texto_x(r, F), y + 30, r.w - 160 - w, 0, F * L, 1, q * cur);
        gfx_recorte_voltar(texto);
      }
      if (com > .01f) {
        float claro = F * L > .5f ? 1.0f : 0.0f, x = r.x + 322, yy = y + 34 + 14 * (1 - com), hh; char bb[64]; int t = ftv_tinta(claro), s = claro > 0 && ajustes_player_foco != 2 ? 62 : 190;
        GfxRecorteAnt texto = gfx_recorte_dentro(r.x, y, r.w, h);
        const char *cap = mtvCapitulo(&caps, mtv.m[i].seg, bb, sizeof bb);
        mtvTempoCapitulo(b, sizeof b, tm, cap);
        ftv_texto(TXT_G22M, b, x, yy, 360, 0, claro, .66f, q * com);
        hh = txt_bloco_corta(TXT_G28B, mtv.m[i].nome, t, t, t, x, yy + 18, 360, 34, q * com, 2);
        txt_bloco_corta(TXT_G20M, mtv.m[i].frase, s, s, s, x, yy + 26 + hh, 360, 27, q * com, hh > 40 ? 2 : 3);
        gfx_recorte_voltar(texto);
      }
    }
    y = topo + jan + 8;
  } else if (!pronto && perdiTvEspera()) {   // tres linhas vazias que respiram, no lugar dos momentos
    float k = playerAnimReduzida() ? .5f : .5f + .5f * sinf(SDL_GetTicks() / 420.0f);
    for (i = 0; i < 3; i++) { float z = a * (.05f + .05f * k) * (1.0f - .25f * i); y = c.y + 60 + i * 64;
      gfx_cor((GfxRect){ X + 38, y + 5, 89, 50 }, .2f, 1, 1, 1, z); gfx_cor((GfxRect){ X + 144, y + 22, 300 - 60 * i, 16 }, .5f, 1, 1, 1, z); }
    ftv_icone("aj_sparkles", X + 36, c.y + 32, 24, 0, .9f, a); ftv_texto(TXT_AJ_ITEM, txt, X + 72, c.y + 32, 640, 0, 0, .9f, a);
    y = c.y + 60 + 188 + 8;
  } else y = c.y + 28 + txt_bloco_bruto(TXT_AJ_ITEM, txt, 236, 235, 232, X + 36, c.y + 28, 688, 34, a, 14) + 20;
  { GfxRect r = { X + 28, y, 704, 64 };
    if (pt) ponteiro_alvo(r.x, r.y, r.w, r.h, perdiTvFocar, perdiTvAtivar, n, 0);
    mtvLinha(r, "pl_play-f", i18n("Continuar assistindo"), marcacena_tempo((int)posSeg, tm, sizeof tm), mtv.fim.x, a); }
  if (pronto) ftv_texto(TXT_G18M, i18n("Feito pelo Gemini com a legenda até este ponto. Pode conter erros."), X + 36, y + 90, 688, 0, 0, .60f, a);
}

// --- neste episodio ---------------------------------------------------------------------
// O elenco da temporada (o do titulo, se o TMDB nao trouxe) e, depois, os convidados do episodio.
static int nesteTvLista(NestePessoa *v, int max) {
  NesteElenco el; const CatItem *c = item(); int n = 0;
  NesteEstado st = neste_estado(nesteImdb, nesteT, nesteE, &el);
  if (st != NESTE_PRONTO) memset(&el, 0, sizeof el);
  for (int i = 0; i < el.nf && n < max; i++) v[n++] = el.f[i];
  if (!el.nf && c) for (int i = 0; i < c->nElenco && n < max; i++) if (c->elenco[i].nome[0]) {
    snprintf(v[n].nome, sizeof v[n].nome, "%s", c->elenco[i].nome); snprintf(v[n].personagem, sizeof v[n].personagem, "%s", c->elenco[i].papel);
    snprintf(v[n].foto, sizeof v[n].foto, "%s", strlen(c->elenco[i].foto) < sizeof v[n].foto ? c->elenco[i].foto : ""); v[n].tmdb = c->elenco[i].tmdb; n++; }
  for (int i = 0; i < el.n && n < max; i++) {
    int ja = 0; for (int k = 0; k < n; k++) if (!strcmp(v[k].nome, el.p[i].nome)) ja = 1;
    if (!ja) v[n++] = el.p[i];
  }
  return n;
}
#define NTV_MAX (NESTE_FIXO_MAX + NESTE_MAX)
static float nesteTvAltura(void) { NestePessoa v[NTV_MAX]; int n = nesteTvLista(v, NTV_MAX); return n > 4 ? 588.0f : n ? 310.0f : 120.0f; }
#include "pessoa_tv.inc"
static void nesteTvFocar(int i, int b) { (void)b; mtv.pessoa[0] = 0; mtv.pes_ = i; }
static void nesteTvAtivar(int i, int b) {
  NestePessoa v[NTV_MAX]; int n = nesteTvLista(v, NTV_MAX);
  if (i >= 0 && i < n) { nesteTvFocar(i, b); pes1Abrir(&v[i]); }
}
static void nesteTvSelecionar(const NestePessoa *v, int n) {
  if (!mtv.pessoa[0]) return;
  for (int i = 0; i < n; i++) {
    if (!strcmp(v[i].nome, mtv.pessoa)) { mtv.pes_ = i; return; }
  }
}
static void corpoNesteTv(GfxRect c, float a, void *u) {
  NestePessoa v[NTV_MAX]; int n = nesteTvLista(v, NTV_MAX), lin, pt = nesteAberto && !pes1.on && mtvAlvos(c, a); float X = c.x + c.w - MTV_W, grupo = 0, alvo;
  (void)u; mtvPasso();
  if (!n) {
    NesteEstado st = neste_estado(nesteImdb, nesteT, nesteE, NULL);
    ftv_icone("pl_users", X + 36, c.y + 58, 28, 0, .66f, a);
    ftv_texto(TXT_AJ_ITEM, i18n(st == NESTE_ERRO ? "Não foi possível carregar. Tente de novo mais tarde." : st == NESTE_VAZIO ? "Sem elenco convidado listado." : "Carregando…"), X + 80, c.y + 58, 640, 0, 0, .86f, a);
    return;
  }
  nesteTvSelecionar(v, n);
  if (mtv.pes_ >= n) mtv.pes_ = n - 1;
  if (mtv.pes_ < 0) mtv.pes_ = 0;
  lin = mtv.pes_ / 4; alvo = lin > 1 ? (lin - 1) * 278.0f : 0.0f;
  // So rola quando sai da janela de duas fileiras.
  { float cima = lin * 278.0f, baixo = (lin - 1) * 278.0f; alvo = mtv.rol; if (alvo > cima) alvo = cima; if (alvo < baixo) alvo = baixo; if (alvo < 0) alvo = 0; alvo = roundf(alvo / 278.0f) * 278.0f; if (alvo > cima) alvo = cima; if (alvo < baixo) alvo = baixo; if (alvo < 0) alvo = 0; }
  if (playerAnimReduzida()) { mtv.rol = alvo; mtv.vrol = 0; }
  else anim_mola_exata(&mtv.rol, &mtv.vrol, alvo, mtv.dt, 11.5f, 1.0f);
  for (int i = 0; i < n; i++) { ftv_foco(&mtv.pes[i], i == mtv.pes_, mtv.dt); if (mtv.pes[i].x > grupo) grupo = mtv.pes[i].x; }
  grupo = anim_clamp(grupo, 0, 1);
  { GfxRecorteAnt rec = gfx_recorte_dentro(c.x, c.y + 2, c.w, n > 4 ? 564.0f : c.h - 2);
    for (int pass = 0; pass < 2; pass++) for (int i = 0; i < n; i++) {
      float f = mtv.pes[i].x, F = anim_clamp(f, 0, 1), s = 1.0f + .10f * f, x = X + 28 + (i % 4) * 178.0f, y = c.y + 22 + (i / 4) * 278.0f - mtv.rol, q = a * (1 - .30f * grupo * (1 - F));
      GfxRect p = { x + 85 - 79 * s, y + 196 - 190 * s, 158 * s, 190 * s }; const char *no = v[i].personagem[0] ? v[i].personagem : v[i].nome;
      if ((i == mtv.pes_) != pass || y > c.y + c.h || y + 262 < c.y) continue;
      if (F > .01f) gfx_sombra_caixa(p, 18, 0, 16, 34, (unsigned)(.60f * F * a * 255));
      if (v[i].foto[0] && !tex_falhou(v[i].foto)) ftv_foto(p, 18, v[i].foto, q);
      else { char ini[8] = ""; int k = 0; const char *z = v[i].nome; gfx_cor(p, 18 / p.h, GFX_TOK_RGB(NV_C_SOLID_ROW_FOCUS), q);
        do ini[k++] = *z++; while (k < 6 && ((unsigned char)*z & 0xC0) == 0x80);
        ini[k] = 0; ftv_texto(TXT_ILHA_TITULO, ini, p.x + p.w * .5f, p.y + p.h * .5f, 100, 2, 0, .72f, q); }
      ftv_texto(F > .5f ? TXT_G23B : TXT_G22M, no, x + 85, y + 218 + 3 * f, 170, 2, 0, 1, q);
      if (v[i].personagem[0]) ftv_texto(TXT_G18M, v[i].nome, x + 85, y + 248 + 2 * f, 174, 2, 0, .66f, q);
      if (pt) {
        float inicio = fmaxf(c.y + 2, y), fim = fminf(y + 262, c.y + c.h);
        if (fim > inicio) ponteiro_alvo(x, inicio, 170, fim - inicio, nesteTvFocar, nesteTvAtivar, i, 0);
      }
    }
    gfx_recorte_voltar(rec); }
}

// --- titulo, teclas e abertura --------------------------------------------------------------
static const char *mtvTitulo(const char *nome, const char *sub) {
  static char b[160]; snprintf(b, sizeof b, "%s%s%s", i18n(nome), sub && sub[0] ? "  \xc2\xb7  " : "", sub ? sub : ""); return b;
}
static void mtvPedido(PlrIlhaPedido *p, const char *tit, float h, PlrIlhaCorpo corpo) { p->icone = p->texto = NULL; p->direita = tit; p->cabFontes = 1; p->semFim = 1; p->w = MTV_W; p->h = h; p->corpo = corpo; }
static void mtvAbriu(void) {
  if (osdNovo()) { visivel = 0; mtv.origem = 0; }
  snprintf(mtv.pessoa, sizeof mtv.pessoa, "%s",
           nesteAberto && pausao_visivel() ? pausao_pessoa_focada() : "");
  pes1.on = 0; mtv.marca = -1.0f; mtv.sel = mtv.pes_ = 0;
  mtv.rol = mtv.vrol = 0.0f; mtv.doId = 0; mtv.l.t = 0;
  memset(mtv.pes, 0, sizeof mtv.pes); memset(mtv.ac, 0, sizeof mtv.ac);
  mtv.luz = mtv.fim = (FtvMola){ 0, 0 };
}
// Voltar devolve a Opcoes quando foi de la que a folha saiu.
static void mtvVoltar(void) { int o = mtv.origem; mtv.origem = 0; if (o) { visivel = 1; opcoesAbrir(0, o - 1); } }
static int mtvTecla(const SDL_Event *e) {
  int k = e->key.keysym.sym, ok = k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE, volta = nv_tecla_voltar(e);
  if (!mtvAberta()) return 0;
  if (volta) {
    if (e->key.repeat) return 1;
    if (nesteAberto && pes1.on) pes1.on = 0;
    else {
      if (perdiAberto) perdiFechar();
      nesteAberto = cenasAberto = 0;
      mtvVoltar();
    }
    return 1;
  }
  if (nesteAberto && pes1.on) return pes1Tecla(k, ok, e->key.repeat);
  if (nesteAberto) {
    NestePessoa v[NTV_MAX]; int n = nesteTvLista(v, NTV_MAX);
    nesteTvSelecionar(v, n);
    int c = mtv.pes_ % 4;
    if (k == SDLK_LEFT || k == SDLK_RIGHT || k == SDLK_UP || k == SDLK_DOWN) mtv.pessoa[0] = 0;
    if (k == SDLK_LEFT && c > 0) mtv.pes_--;
    else if (k == SDLK_RIGHT && c < 3 && mtv.pes_ + 1 < n) mtv.pes_++;
    else if (k == SDLK_UP && mtv.pes_ >= 4) mtv.pes_ -= 4;
    else if (k == SDLK_DOWN && mtv.pes_ / 4 < (n - 1) / 4) mtv.pes_ = mtv.pes_ + 4 < n ? mtv.pes_ + 4 : n - 1;
    else if (ok && !e->key.repeat && n > 0) nesteTvAtivar(mtv.pes_, 0);
    return 1;
  }
  if (perdiAberto) {
    if (k == SDLK_UP && mtv.sel > 0) mtv.sel--;
    else if (k == SDLK_DOWN && mtv.sel < mtv.nM) mtv.sel++;
    else if (ok && !e->key.repeat) perdiTvOk();
    return 1;
  }
  { int n = cenasDoTituloAtual(NULL, 0), max = n - 1 + cenasTemNova();
    if (k == SDLK_UP && cenasSel > 0) { cenasSel--; cenasAcao = 0; }
    else if (k == SDLK_DOWN && cenasSel < max) { cenasSel++; cenasAcao = 0; }
    else if (k == SDLK_LEFT && cenasSel < n && cenasAcao > 0) cenasAcao--;
    else if (k == SDLK_RIGHT && cenasSel < n && cenasAcao < 2) cenasAcao++;
    else if (ok && !e->key.repeat) { if (cenasSel >= n) cenasTvMarcar(); else cenasAcaoExecutar(cenasSel, cenasAcao); } }
  return 1;
}
