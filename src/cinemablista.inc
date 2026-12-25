// AS LISTAS DO CINEMA B (CB-27 a CB-33, CF-22 a CF-28). Incluido por cinemab.inc.
//
// Estudo de 26/12, com as regras de lista da Apple (HIG, Lists and tables; Motion) e do
// Google TV (Lists; Immersive list; Navigation):
//
//   1. LINHAS IGUAIS. Andar nao muda o tamanho nem o lugar de nenhuma linha. Antes a linha
//      em foco crescia para 276 e cada tecla remontava a folha inteira.
//   2. O DETALHE MORA FORA DA LINHA. O item em foco aparece grande a esquerda, no cartao da
//      propria pagina, com o texto e as acoes. Nenhum botao dentro da linha.
//   3. O FOCO ACENDE NO LUGAR, branco, e diz o que o OK faz ("Continuar", "Ler resenha").
//   4. A LISTA SO ROLA QUANDO PRECISA, com uma linha de folga, e rola inteira.
//   5. CADA TECLA TEM UM PAPEL. ↑ ↓ a lista; ← as acoes do item; → volta; Voltar fecha.
//
// A folha cresce da Ilha; so a fila de cartoes da lugar a ela, e o resto da pagina fica.
#define CB_FO_X   1132.0f
#define CB_FO_Y   31.0f
#define CB_FO_W   740.0f
// Recuos: a linha a 12 da borda, a imagem a 24, o texto do cabecalho a 36.
#define CB_FO_TX  (CB_FO_X + 36.0f)
#define CB_FO_DIR (CB_FO_X + CB_FO_W - 36.0f)
#define CB_FO_D   (CB_FO_X + CB_FO_W - 24.0f)
#define CB_FO_TY  (CB_FO_Y + 12.5f)
#define CB_FO_AY  (CB_FO_Y + 80.0f)
#define CB_LI_TOPO 138.0f     // a primeira linha, contada do alto da folha
enum { FO_LINHAS = 0, FO_CABECA, FO_LADO };
static int   cbFoUlt, cbFoZona, cbFoAcao;
static float cbFoEV, cbFoAV, cbFoA, cbFoSai, cbFoT = 9.0f;
static float cbLiRol, cbLiRolV, cbLiAlvo;   // rolagem: onde esta e onde assenta
static int   cbLiNova = 1;                  // lista nova: nasce no lugar, sem correr
static float cbLiParado = 9.0f;             // segundos desde o ultimo passo
static float cbFoVis(void) { return anim_clamp(1.0f - 2.2f * cbFoE, 0.0f, 1.0f); }
static int cbFoLado(int acao) { return cbFo && cbFoZona == FO_LADO && cbFoAcao == acao; }
// Chegar em cascata: 34 ms entre linhas, 16 px, depois que a forma passou da metade.
static float cbFoCasc(int i) {
  float t = cbFoT - 0.034f * (float)(i < 0 ? 0 : i > 8 ? 8 : i);
  if (anim_politica_reduzida) return anim_clamp(cbFoT / 0.12f, 0, 1);
  return t <= 0.0f ? 0.0f : 1.0f - (1.0f + 15.0f * t) * expf(-15.0f * t);
}

// ---- o modo -----------------------------------------------------------------
// Escolher a lista uma vez vale para todas as paginas que tem lista, neste titulo e nos
// proximos. Voltar desfaz.
#define CB_MODO_ARQ "cinemab-lista.txt"
static int cbModoLista = -1;
static int cbModo(void) {
  if (cbModoLista < 0) { char *t = dados_ler(CB_MODO_ARQ); cbModoLista = t && t[0] == '1'; free(t); }
  return cbModoLista;
}
static void cbModoPor(int v) {
  if (cbModo() == v) return;
  cbModoLista = v; dados_gravar_leve(CB_MODO_ARQ, v ? "1" : "0");
}
static int cbFoElN(int aba);
static int cbFoN(int q) {
  const CatItem *ci = cat_item(idx);
  static MusAlbum al;
  switch (q) {
    case CB_FO_EPI:    return epVisiveis();
    case CB_FO_RESEN:  return extras_n_comentarios();
    case CB_FO_ELENCO: return cbFo == CB_FO_ELENCO ? cbFoElN(cbFoAba) : ci ? ci->nElenco : 0;
    case CB_FO_REL:    return cbRelN();
    case CB_FO_TRAIL:  return extras_n_trailers();
    case CB_FO_MUSICA: return cbMuAlbum(&al) ? al.n : 0;
    default:           return 0;
  }
}
static int cbFoDe(int s) {
  static const int DE[CB_NSEC] = { [CB_EPI] = CB_FO_EPI, [CB_RESEN] = CB_FO_RESEN, [CB_ELENCO] = CB_FO_ELENCO,
                                   [CB_REL] = CB_FO_REL, [CB_TRAIL] = CB_FO_TRAIL, [CB_MUSICA] = CB_FO_MUSICA };
  return s >= 0 && s < CB_NSEC ? DE[s] : 0;
}
static int cbFoTem(int s) { return cbFoDe(s) && s != CB_MUSICA && cbFoN(cbFoDe(s)) > 1; }
static int *cbFoCursor(int q) { return q == CB_FO_EPI ? &cbEpCol : q == CB_FO_RESEN ? &cbReFoco : q == CB_FO_REL ? &cbRelFoco : q == CB_FO_TRAIL ? &cbTrFoco : &cbFoCur; }
static void cbFoAbrir(int s) {
  int q = cbFoDe(s);
  if (!q) return;
  cbFo = cbFoUlt = q; cbFoZona = FO_LINHAS; cbFoAcao = cbFoQr = 0; cbAcZ = 0; cbFoT = 0.0f; cbLiNova = 1; cbLiParado = 9.0f;
  if (s != CB_MUSICA) cbModoPor(1);
  if (s == CB_ELENCO) { cbFoAba = 0; cbFoCur = cbElFoco; }
  if (s == CB_MUSICA) cbFoCur = cbMuFaixa;
  // O cartao do episodio e o mesmo: encolhe do lugar dele na fila para o da lista.
  if (s == CB_EPI && cbFoE <= 0.0f) {
    const CatEp *e = cbEp(cbEpCol);
    cbGd.r = (GfxRect){ 120.0f, 621.0f, 640.0f, 360.0f }; cbGd.v = (GfxRect){ 0, 0, 0, 0 };
    cbGd.vivo = 1; cbGd.a = cbGd.t = 1.0f; cbGd.ant[0] = 0;
    snprintf(cbGd.url, sizeof cbGd.url, "%s", e && e->thumb[0] ? cbUrlTam(e->thumb, "w780") : "");
  }
}
static void cbIrPara(int pos);
static void cbVoltarHero(void);
static void cbFoBate(float d) { anim_borda_bater(&cbBorda, d); if (d == 0.0f) cbBorda.alvo = 0.0f; }
static void cbFoFechar(void) {
  if (cbFo == CB_FO_EPI) cbEpNaTemp = 0;
  if (cbFo != CB_FO_MUSICA) cbModoPor(0);
  cbFo = 0;
}
// Da ponta da lista para a pagina vizinha, com a tecla solta: segurar ↓ para na ultima.
static void cbFoPagina(int d, int repete) {
  if (repete || cbAt + d > cbN) { cbFoBate(0.0f); return; }
  if (cbAt + d < 1) { cbFo = 0; cbVoltarHero(); } else cbIrPara(cbAt + d);
}

// ---- elenco e equipe ----------------------------------------------------------
static const char *const CB_EQ_NOME[EQ_N + 1] = { "Elenco", "Direção", "Roteiro", "Produção", "Música" };
static int cbFoElN(int aba) { const CatItem *ci = cat_item(idx); return aba ? equipe_n(aba - 1) : ci ? ci->nElenco : 0; }
// Os dados de uma pessoa do elenco ou da equipe.
static int cbFoElPessoa(int i, EquipePessoa *p, char *sub, size_t ns) {
  const CatItem *ci = cat_item(idx);
  char papel[64] = "", e[48] = "";
  if (cbFoAba) { if (!equipe_pessoa(cbFoAba - 1, i, p)) return 0; }
  else {
    if (!ci || i < 0 || i >= ci->nElenco) return 0;
    memset(p, 0, sizeof *p);
    snprintf(p->nome, sizeof p->nome, "%s", ci->elenco[i].nome); p->id = ci->elenco[i].tmdb;
    snprintf(p->foto, sizeof p->foto, "%s", ci->elenco[i].foto);
    cbPapel(ci->elenco[i].papel, papel, sizeof papel);
    p->eps = ehSerie() ? extras_elenco_eps(p->id, p->nome) : 0;
  }
  if (p->eps > 0) snprintf(e, sizeof e, i18n(p->eps == 1 ? "%d episódio" : "%d episódios"), p->eps);
  snprintf(sub, ns, "%s%s%s", papel, papel[0] && e[0] ? "  \xc2\xb7  " : "", e);
  return 1;
}

// ---- a linha --------------------------------------------------------------------
typedef struct {
  const char *img; float iw, ih, ir;      // a imagem; iw 0 = numero ou inicial
  char num[8];                            // sem imagem: o numero (faixa) ou a inicial (resenha)
  int inicial, visto, oculto, toca;
  float pct;                              // andamento, 0..1; < 0 = sem barra
  char t1[200], t2[200], fim[40];         // nome, apoio e o que fica na ponta
  char acao[64]; const char *ico;         // o que o OK faz, na ponta da linha em foco
} CbLi;
static float cbLiAlt(int q) { return q == CB_FO_MUSICA ? 64.0f : q == CB_FO_ELENCO ? 80.0f : 88.0f; }
static void cbLiDados(int q, int i, CbLi *l) {
  const CatItem *ci = cat_item(idx);
  memset(l, 0, sizeof *l);
  l->pct = -1.0f; l->ico = "aj_play"; l->ir = 12.0f;
  if (q == CB_FO_EPI) {
    const CatEp *e = cbEp(i);
    int pct, min;
    if (!e) return;
    pct = cbEpPct(e); min = minutosDe(e->duracao);
    l->img = e->thumb[0] ? cbUrlTam(e->thumb, "w300") : ""; l->iw = 128.0f; l->ih = 72.0f; l->oculto = epOculto(e);
    l->visto = cbEpVisto(e) && pct <= 0;
    if (pct > 0) l->pct = (float)pct / 100.0f;
    snprintf(l->t1, sizeof l->t1, "%d.  %s", e->episodio, l->oculto ? i18n("Sem spoilers") : e->nome);
    if (pct > 0 && min > 0) { char d[32]; cbDuracao((min * (100 - pct) + 99) / 100, d, sizeof d); snprintf(l->t2, sizeof l->t2, i18n("%s restantes"), d); }
    else if (min > 0) cbDuracao(min, l->t2, sizeof l->t2);
    snprintf(l->acao, sizeof l->acao, "%s", i18n(pct > 0 ? "Continuar" : l->visto ? "Reassistir" : "Assistir"));
    if (l->visto) l->ico = "aj_rotate-ccw";
  } else if (q == CB_FO_ELENCO) {
    static EquipePessoa p;
    if (!cbFoElPessoa(i, &p, l->t2, sizeof l->t2)) return;
    snprintf(l->t1, sizeof l->t1, "%s", p.nome);
    { static char foto[4][200]; static int k; char *f = foto[k++ & 3]; snprintf(f, sizeof foto[0], "%s", p.foto); l->img = f; }
    l->iw = l->ih = 60.0f; l->ir = 30.0f;
    if (p.id > 0 || !cbFoAba) snprintf(l->acao, sizeof l->acao, "%s", i18n("Ver filmografia"));
    l->ico = "aj_clapperboard";
  } else if (q == CB_FO_TRAIL) {
    const char *rot;
    int ano = extras_trailer_ano(i);
    cbTrTipo(i, &rot);
    l->img = extras_trailer_miniatura(i); l->iw = 128.0f; l->ih = 72.0f;
    snprintf(l->t1, sizeof l->t1, "%s", extras_trailer_nome(i) ? extras_trailer_nome(i) : "");
    if (ano > 0) snprintf(l->t2, sizeof l->t2, "%s  \xc2\xb7  %d", rot, ano); else snprintf(l->t2, sizeof l->t2, "%s", rot);
    snprintf(l->acao, sizeof l->acao, "%s", i18n("Assistir"));
  } else if (q == CB_FO_RESEN) {
    const char *u = extras_comentario_usuario(i);
    int nt = extras_comentario_nota(i);
    snprintf(l->t1, sizeof l->t1, "%s", u && u[0] ? u : "Trakt"); l->inicial = 1;
    if (extras_comentario_spoiler(0, i)) snprintf(l->t2, sizeof l->t2, "%s", i18n("Conta partes da história"));
    else { const char *t = extras_comentario_texto(i); size_t k = 0;   // a primeira linha do que a pessoa escreveu
      for (; t && *t && k + 2 < sizeof l->t2; t++) { char c = (unsigned char)*t <= ' ' ? ' ' : *t; if (c == ' ' && (!k || l->t2[k - 1] == ' ')) continue; l->t2[k++] = c; }
      l->t2[k] = 0; }
    if (nt > 0) snprintf(l->fim, sizeof l->fim, "%d/10", nt);
    snprintf(l->acao, sizeof l->acao, "%s", i18n("Ler")); l->ico = "aj_book-open";
  } else if (q == CB_FO_MUSICA) {
    static MusAlbum al;
    if (!cbMuAlbum(&al) || i >= al.n) return;
    l->toca = musicaui_previa_atual() == i;
    snprintf(l->num, sizeof l->num, "%d", i + 1); snprintf(l->t1, sizeof l->t1, "%s", al.faixa[i].titulo);
    if (al.faixa[i].dur > 0) snprintf(l->fim, sizeof l->fim, "%d:%02d", al.faixa[i].dur / 60, al.faixa[i].dur % 60);
    snprintf(l->acao, sizeof l->acao, "%s", i18n(l->toca && !musicaui_previa_pausada() ? "Pausar" : "Ouvir"));
    l->ico = l->toca && !musicaui_previa_pausada() ? "aj_pause" : "aj_play";
  }
  (void)ci;
}
static void cbLiTexto(TxtEstilo est, const char *s, float x, float y, float larg, float claro, float op, float a) {
  if (s && s[0] && a > 0.002f) txt_desenhar_tom(txt_linha_corta_bruta(est, s, 255, 255, 255, 255, larg), x, y, claro, claro, claro, a * op);
}
// Uma linha. `f` acende o foco; `cam` = o foco saiu da lista, e a linha fica marcada em cinza.
static void cbLiDesenhar(int q, int i, float y, float f, float cam, float a) {
  float h = cbLiAlt(q), x = CB_FO_X + 12.0f, w = CB_FO_W - 24.0f, tx, dir = x + w - 20.0f, k = anim_clamp(f, 0, 1), ci = anim_mistura(0.953f, 0.07f, anim_suave(anim_clamp(k * 1.4f - 0.2f, 0, 1)));
  const BtMola *m = bt_mola(f);
  GfxRect r = { x, y + 2.0f, w, h - 4.0f };
  GfxTransforma ant = gfx_transforma_ler();
  CbLi l;
  float s = anim_politica_reduzida ? 1.0f : 1.0f + 0.018f * m->x, wAcao, wFim, apaga;
  if (a <= 0.002f) return;
  cbLiDados(q, i, &l);
  if (m->alvo && !anim_politica_reduzida) s *= 1.0f - 0.03f * bt_toque;   // OK afunda
  if (fabsf(s - 1.0f) > 0.0003f) gfx_transformar_sobre(r.x + r.w * 0.5f, r.y + r.h * 0.5f, s, 0, 0);
  if (cam > 0.004f) gfx_cor(r, 20.0f / r.h, 1, 1, 1, 0.13f * cam * (1.0f - k) * a);
  if (k > 0.004f) {
    static const float pos[2] = { 0, 1 };
    unsigned cor[2] = { movfoco_cor(1, 1, 1, k * a), movfoco_cor(0.914f, 0.922f, 0.937f, k * a) };
    gfx_sombra_caixa(r, 20.0f, 0.0f, 12.0f, 28.0f, cbAlfa(NV_C_FLOW00_SHADOW, 0.8f * k * a));
    gfx_degrade(r, 20.0f, 0, 2, pos, cor);
  }
  apaga = l.visto ? anim_mistura(0.58f, 1.0f, k) : 1.0f;
  // A imagem, o numero ou a inicial.
  tx = x + 24.0f;
  if (l.iw > 0.0f) {
    GfxRect im = { x + (l.ir > 20.0f ? 14.0f : 12.0f), y + (h - l.ih) * 0.5f, l.iw, l.ih };
    if (q == CB_FO_EPI) { const char *u = l.img; GLuint t = u && u[0] && !tex_falhou(u) ? tex_obter(u) : 0;
      if (t && l.oculto) t = gfx_desfocado(t, u);
      if (t) gfx_arte_cover_pb(im, t, tex_aspecto(u), l.ir, 0, 0.0f, a); else gfx_cor(im, l.ir / im.h, 0.5f, 0.5f, 0.52f, 0.22f * a); }
    else cbRetrato(l.img, im, l.ir, a);
    if (q == CB_FO_ELENCO && !l.img[0]) gfx_icone((GfxRect){ im.x + 17.0f, im.y + 17.0f, 26.0f, 26.0f }, "aj_user", ci, ci, ci, 0.5f * a);
    if (l.visto && k < 1.0f) gfx_cor(im, l.ir / im.h, 0.03f, 0.03f, 0.035f, 0.55f * (1.0f - k) * a);
    if (l.pct >= 0.0f) {
      GfxRect b = { im.x + 8.0f, im.y + im.h - 11.0f, im.w - 16.0f, 4.0f };
      gfx_cor(b, 0.5f, 1, 1, 1, 0.38f * a); b.w = fmaxf(4.0f, b.w * l.pct); gfx_cor(b, 0.5f, 1, 1, 1, a);
    }
    tx = im.x + im.w + 20.0f;
  } else if (l.inicial) { cbInicial(l.t1, x + 14.0f, y + (h - 48.0f) * 0.5f, 48.0f, TXT_CB_22B, a); tx = x + 14.0f + 48.0f + 18.0f; }
  else {
    float cx = x + 32.0f, cy = y + h * 0.5f;
    if (l.toca) for (int b = 0; b < 3; b++) {   // a que toca: tres barras vivas no lugar do numero
      float bh = musicaui_previa_pausada() || anim_politica_reduzida ? 10.0f : 12.0f + 8.0f * sinf((float)SDL_GetTicks() * 0.009f + (float)b * 1.9f);
      gfx_cor((GfxRect){ cx - 10.0f + 8.0f * (float)b, cy - bh * 0.5f, 4.0f, bh }, 0.5f, ci, ci, ci, a);
    } else cbLiTexto(TXT_CB_20M, l.num, cx - cbTextoLarg(TXT_CB_20M, l.num) * 0.5f, cy - 12.0f, 60.0f, ci, 0.6f, a);
    tx = x + 68.0f;
  }
  // A ponta: em repouso a duracao, a nota ou o visto; em foco, o que o OK faz.
  wAcao = l.acao[0] ? 28.0f + cbTextoLarg(TXT_CB_20B, l.acao) : 0.0f; wFim = l.fim[0] ? cbTextoLarg(TXT_CB_20M, l.fim) : l.visto ? 22.0f : 0.0f;
  { float ar = a * anim_clamp(1.0f - 2.2f * k, 0, 1), af = a * anim_clamp(2.2f * k - 1.2f, 0, 1), cy = y + h * 0.5f, dx = anim_politica_reduzida ? 0.0f : 10.0f * (1.0f - anim_suave(anim_clamp(2.2f * k - 1.2f, 0, 1)));
    if (l.fim[0]) cbLiTexto(TXT_CB_20M, l.fim, dir - wFim, cy - 12.0f, 200.0f, 0.953f, 0.66f, ar);
    else if (l.visto) gfx_icone((GfxRect){ dir - 22.0f, cy - 11.0f, 22.0f, 22.0f }, "aj_check", 0.953f, 0.949f, 0.937f, 0.62f * ar);
    if (af > 0.002f && wAcao > 0.0f) {
      gfx_icone((GfxRect){ dir - wAcao + dx, cy - 10.0f, 20.0f, 20.0f }, l.ico, ci, ci, ci, af);
      cbLiTexto(TXT_CB_20B, l.acao, dir - wAcao + 28.0f + dx, cy - 12.0f, 260.0f, ci, 1.0f, af);
    } }
  // O texto reserva a ponta inteira: ele nunca muda de corte com o foco.
  { float larg = dir - fmaxf(wAcao, wFim) - 28.0f - tx, y1 = l.t2[0] ? y + h * 0.5f - 29.0f : y + h * 0.5f - 14.5f;
    cbLiTexto(TXT_CB_24B, l.t1, tx, y1, larg, ci, apaga, a);
    cbLiTexto(TXT_CB_19M, l.t2, tx, y1 + 33.0f, larg, ci, anim_mistura(0.62f, 0.70f, k) * (l.visto ? anim_mistura(0.8f, 1.0f, k) : 1.0f), a); }
  gfx_transforma_por(ant);
}
// Rolagem: a lista so anda quando o foco chega a uma linha da borda, e anda inteira.
static void cbLiRolar(float y0, float y1, float vista, float total, float folga) {
  float mx = fmaxf(0.0f, total - vista);
  if (cbLiNova) cbLiAlvo = y0 - vista * 0.35f;   // lista nova: o item no terco de cima, para ver o que vem
  if (y0 - folga < cbLiAlvo) cbLiAlvo = y0 - folga;
  if (y1 + folga > cbLiAlvo + vista) cbLiAlvo = y1 + folga - vista;
  cbLiAlvo = anim_clamp(cbLiAlvo, 0.0f, mx);
  if (cbLiNova || anim_politica_reduzida) { cbLiRol = cbLiAlvo; cbLiRolV = 0.0f; cbLiNova = 0; }
  else cbLiRol = anim_mola2(&cbLiRolV, cbLiRol, cbLiAlvo, cbDt, 16.0f);
}
static void cbLiTudo(int q, float topo, float fundo, float a) {
  static char dono, dCam;
  int n = cbFoN(q), cur = *cbFoCursor(q), i, passo;
  float h = cbLiAlt(q), vista = fundo - topo;
  GfxRecorteAnt cr;
  if (n < 1) return;
  cbLiRolar((float)cur * h, (float)(cur + 1) * h, vista, (float)n * h + 12.0f, h);
  cr = gfx_recorte_dentro(CB_FO_X, topo - 8.0f, CB_FO_W, fundo - topo + 8.0f);
  for (passo = 0; passo < 2; passo++) for (i = 0; i < n; i++) {   // a em foco por cima: a sombra cai nas vizinhas
    float y = topo + (float)i * h - cbLiRol, e, al, f, cam;
    if ((i == cur) != passo) continue;
    f = foco_vivo(&dono, q * 1000 + i, cbFo && cbFoZona == FO_LINHAS && i == cur);
    if (y > fundo || y + h < topo) continue;
    e = cbFoCasc((int)((y - topo) / h));
    al = a * e * anim_clamp((fundo - y) / h, 0, 1) * (y < topo ? anim_clamp((y + h - topo) / h, 0, 1) : 1.0f);
    cam = foco_vivo(&dCam, q * 1000 + i, i == cur && cbFoZona != FO_LINHAS);
    f = foco_vivo(&dono, q * 1000 + i, cbFo && cbFoZona == FO_LINHAS && i == cur);
    cbLiDesenhar(q, i, y + 16.0f * (1.0f - e), f, cam, al);
  }
  gfx_recorte_voltar(cr);
}
// Mais como este: a grade de cartazes. O em foco cresce no lugar; nome e ano a esquerda.
#define CB_RG_COL 4
#define CB_RG_PASSO 256.0f
static void cbLiGrade(float topo, float fundo, float a) {
  static char dono;
  int n = cbRelN(), i, passo;
  float vista = fundo - topo, l0 = (float)(cbRelFoco / CB_RG_COL) * CB_RG_PASSO;
  GfxRecorteAnt cr;
  cbLiRolar(l0, l0 + CB_RG_PASSO, vista, CB_RG_PASSO * (float)((n + CB_RG_COL - 1) / CB_RG_COL) + 12.0f, 40.0f);
  cr = gfx_recorte_dentro(CB_FO_X, topo - 14.0f, CB_FO_W, fundo - topo + 14.0f);
  for (passo = 0; passo < 2; passo++) for (i = 0; i < n; i++) {
    float f = foco_vivo(&dono, i, cbFo && cbFoZona == FO_LINHAS && i == cbRelFoco), y = topo + 6.0f + CB_RG_PASSO * (float)(i / CB_RG_COL) - cbLiRol, e = cbFoCasc(i % CB_RG_COL + 2 * (int)((y - topo) / CB_RG_PASSO)), s = 1.0f + (anim_politica_reduzida ? 0.0f : 0.07f * bt_mola(f)->x);
    GfxRect r = { CB_FO_X + 28.0f + 173.0f * (float)(i % CB_RG_COL), y + 16.0f * (1.0f - e), 159.0f, 238.0f };
    float al = a * e * anim_clamp((fundo + 60.0f - r.y - r.h * 0.5f) / 120.0f, 0, 1);
    if ((i == cbRelFoco) != passo || r.y > fundo || r.y + r.h < topo - 14.0f) continue;
    r = (GfxRect){ r.x - r.w * (s - 1.0f) * 0.5f, r.y - r.h * (s - 1.0f) * 0.5f, r.w * s, r.h * s };
    if (f > 0.01f) gfx_sombra_caixa(r, 16.0f, 0.0f, 14.0f, 34.0f, cbAlfa(NV_C_FLOW00_SHADOW, al * f));
    cbRetrato(extras_relacionado_poster(i), r, 16.0f, al);
    if (f > 0.01f) gfx_anel((GfxRect){ r.x - 5.0f, r.y - 5.0f, r.w + 10.0f, r.h + 10.0f }, 20.0f / (r.h + 10.0f), 3.0f, 1, 1, 1, al * f);
  }
  gfx_recorte_voltar(cr);
}

// ---- a folha ----------------------------------------------------------------------
static void cbFoQrDes(float a) {
  static GLuint tex;
  static char de[600];
  static MusAlbum al;
  const CatItem *ci = cat_item(idx);
  char u[600];
  if (!ci || !cbMuAlbum(&al)) return;
  mus_url_celular(u, sizeof u, ci->imdb, ci->titulo, atoi(ci->meta), cbMuTemp());
  if (strlen(u) > 134) mus_url_celular(u, sizeof u, ci->imdb, ".", atoi(ci->meta), cbMuTemp());
  if (strcmp(u, de)) { Qr q; if (qr_gerar(&q, u) && qr_textura_q_cor(&tex, &q, 0, NV_C_GLASS_FG >> 8)) snprintf(de, sizeof de, "%s", u); }
  if (tex) gfx_arte_cover((GfxRect){ CB_FO_X + 150.0f, CB_FO_Y + 112.0f, 440.0f, 440.0f }, tex, 1.0f, (float)NV_R_CARD, 0, a);
  { TxtLinha l = txt_linha_corta_bruta(TXT_CB_32B, al.titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 640.0f);
    const char *s = i18n("Aponte a câmera do celular para abrir e salvar o álbum");
    float w = cbTextoLarg(TXT_CB_22M, s), wb = bt_larg("aj_list-music", i18n("Voltar às faixas"), NULL, BT_ACAO);
    txt_desenhar_alpha(l, CB_FO_X + 370.0f - (float)l.w * 0.5f, CB_FO_Y + 588.0f, a);
    if (w <= 660.0f) cbTexto(TXT_CB_22M, s, NV_C_GLASS_FG_88, CB_FO_X + 370.0f - w * 0.5f, CB_FO_Y + 640.0f, a);
    else txt_bloco_corta_bruto(TXT_CB_22M, s, GFX_TOK_BYTES(NV_C_GLASS_FG_88), CB_FO_X + 60.0f, CB_FO_Y + 640.0f, 620.0f, 31.0f, a * GFX_TOK_A(NV_C_GLASS_FG_88), 2);
    bt(CB_FO_X + 370.0f - wb * 0.5f, CB_FO_Y + 734.0f, BT_ACAO, "aj_list-music", i18n("Voltar às faixas"), NULL, 0, NULL, 1.0f, BT_ILHA, a); }
}
static float cbFoAba1(float x, float y, const char *rot, const void *dAt, const void *dFo, int item, int at, int foco, float a) {
  float sel = foco_vivo(dAt, item, at), f = foco_vivo(dFo, item, at && foco);
  return bt(x, y, BT_FINO, NULL, rot, NULL, sel, NULL, f, BT_ILHA | BT_ABA, a);
}
static float cbFoChip(float dir, float y, const char *ico, const char *rot, float f, float a) {   // alinhado pela direita
  float w = bt_larg(ico, rot, NULL, BT_FINO);
  return bt(dir - w, y, BT_FINO, ico, rot, NULL, 0, NULL, f, BT_ILHA, a);
}
static float cbFoAltura(int q) {
  int n = cbFoN(q);
  if (q == CB_FO_MUSICA && cbFoQr) return 826.0f;
  if (q == CB_FO_REL) return fminf(1018.0f, CB_LI_TOPO - 40.0f + CB_RG_PASSO * (float)((n + CB_RG_COL - 1) / CB_RG_COL) + 12.0f);
  return fminf(1018.0f, CB_LI_TOPO - (q == CB_FO_RESEN || q == CB_FO_TRAIL ? 40.0f : 0.0f) + cbLiAlt(q) * (float)n + 14.0f);
}
static void cbFoCabeca(int q, float a) {
  static char dAba, dF, dC;
  const CatItem *ci = cat_item(idx);
  const char *tit = q == CB_FO_EPI ? i18n(CB_NOME[CB_EPI]) : q == CB_FO_RESEN ? i18n(CB_NOME[CB_RESEN]) : q == CB_FO_ELENCO ? i18n("Elenco e equipe") : q == CB_FO_REL ? i18n("Mais como este") : q == CB_FO_TRAIL ? i18n("Trailers") : i18n(cbFoQr ? "Apple Music" : "Faixas");
  float x = CB_FO_TX - 18.0f, y = CB_FO_AY;
  int i, z = cbFo && cbFoZona == FO_CABECA;
  cbTexto(TXT_CB_32B, tit, NV_C_GLASS_FG, CB_FO_TX, CB_FO_TY, a);
  if (q == CB_FO_EPI) {
    int nt = ci && ci->nTemporadas > 0 ? ci->nTemporadas : 1;
    for (i = temporada > 1 ? temporada - 1 : 0; i < nt; i++) {
      char nome[48];
      cbTemporadaNome(i, nome, sizeof nome);
      if (x + bt_larg(NULL, nome, NULL, BT_FINO) > CB_FO_D) break;
      x += cbFoAba1(x, y, nome, &dAba, &dF, i, i == temporada, z, a) + 2.0f;
    }
  } else if (q == CB_FO_ELENCO) {
    for (i = 0; i <= EQ_N; i++) if (cbFoElN(i) > 0) {
      const char *r = i18n(CB_EQ_NOME[i]);
      if (x + bt_larg(NULL, r, NULL, BT_FINO) > CB_FO_D) break;
      x += cbFoAba1(x, y, r, &dAba, &dF, 100 + i, i == cbFoAba, z, a) + 2.0f;
    }
  } else if (q == CB_FO_MUSICA && !cbFoQr) {
    float dir = CB_FO_D;
    char l[16];
    if (ehSerie() && ci) for (i = 0; i < ci->nTemporadas; i++) if (temporadaEm(i) > 0) {
      snprintf(l, sizeof l, i18n("T%d"), temporadaEm(i));
      if (x > CB_FO_X + 330.0f) break;
      x += cbFoAba1(x, y, l, &dAba, &dF, 200 + temporadaEm(i), temporadaEm(i) == cbMuTemp(), z && !cbFoAcao, a) + 2.0f;
    }
    dir -= cbFoChip(dir, y, "aj_qr-code", i18n("Apple Music"), foco_vivo(&dC, 2, z && cbFoAcao == 2), a) + 6.0f;
    cbFoChip(dir, y, "aj_shuffle", i18n("Aleatório"), foco_vivo(&dC, 1, z && cbFoAcao == 1), a);
  }
}
static void cbFoDesenhar(int s, float a) {
  float k, H, topo, ai;
  int q;
  GfxRect r;
  GfxRecorteAnt cr;
  if (cbFo && (cbFoDe(s) != cbFo || cbSecao() != s)) cbFo = 0;
  if (anim_politica_reduzida) { cbFoE = cbRampa(cbFoE, cbFo ? 1.0f : 0.0f, cbDt, 120.0f); cbFoEV = 0.0f; cbFoA = 1.0f; }
  else {   // largura e altura em molas proprias, como a Ilha
    float dt = fminf(cbDt, 0.05f);
    cbFoE = mov_mola_assenta(&cbFoEV, cbFoE, cbFo ? 1.0f : 0.0f, dt, cbFo ? 16.0f : 22.0f, cbFo ? 0.84f : 1.0f);
    cbFoA = mov_mola_assenta(&cbFoAV, cbFoA, cbFo ? 1.0f : 0.0f, dt, cbFo ? 16.0f : 22.0f, cbFo ? 0.86f : 1.0f);
  }
  cbLiParado += cbDt;
  if (cbFoE < 0.003f && !cbFo) { cbFoE = cbFoEV = cbFoA = cbFoAV = 0.0f; cbFoT = 0.0f; return; }
  // Quem sai vai junto e antes da forma; quem chega espera ela passar da metade.
  cbFoSai = cbRampa(cbFoSai, cbFo ? 1.0f : 0.0f, cbDt, cbFo ? 60.0f : 80.0f);
  if (cbFoE > 0.45f) cbFoT += cbDt;
  q = cbFoUlt;
  H = cbFoAltura(q);
  { static float hv, h0; h0 = cbFoE < 0.05f || anim_politica_reduzida ? H : anim_mola2(&hv, h0, H, cbDt, 15.0f); H = h0; }
  k = anim_politica_reduzida ? 1.0f : cbFoE;
  r = (GfxRect){ anim_mistura(1711.0f, CB_FO_X, k), CB_FO_Y, anim_mistura(161.0f, CB_FO_W, k), anim_mistura(64.0f, H, anim_politica_reduzida ? 1.0f : cbFoA) };
  a *= anim_politica_reduzida ? cbFoE : anim_clamp(cbFoE * 6.0f, 0, 1);
  plrui_material(r, anim_mistura(32.0f, 36.0f, k), 1, a);
  ilha_relogio_nu(a);
  ai = a * cbFoSai * anim_clamp(cbFoT / 0.10f, 0, 1);
  if (ai <= 0.002f) return;
  topo = CB_FO_Y + CB_LI_TOPO - (q == CB_FO_REL || q == CB_FO_RESEN || q == CB_FO_TRAIL ? 40.0f : 0.0f);   // sem abas, a lista sobe
  cr = gfx_recorte_dentro(r.x, r.y, r.w, r.h);
  cbFoCabeca(q, ai);
  if (q == CB_FO_MUSICA && cbFoQr) cbFoQrDes(ai);
  else if (q == CB_FO_REL) cbLiGrade(topo, CB_FO_Y + H, ai);
  else if (cbFoN(q) > 0) cbLiTudo(q, topo, CB_FO_Y + H, ai);
  else if (q == CB_FO_MUSICA) { const CatItem *ci = cat_item(idx);
    cbTexto(TXT_CB_22M, i18n(mus_estado(ci ? ci->imdb : "", cbMuTemp(), NULL) == MUS_NADA ? "Sem trilha nesta temporada" : "Carregando"), NV_C_GLASS_FG_66, CB_FO_TX, CB_FO_Y + 170.0f, ai); }
  gfx_recorte_voltar(cr);
}

// ---- teclas -------------------------------------------------------------------------
static int cbFoMuPasso(int d) {   // temporadas com trilha, na linha de cima da folha
  const CatItem *ci = cat_item(idx);
  int i, at = -1, n = ci ? ci->nTemporadas : 0;
  if (!ehSerie()) return 0;
  for (i = 0; i < n; i++) if (temporadaEm(i) == cbMuTemp()) at = i;
  if (at < 0 || at + d < 0 || at + d >= n || temporadaEm(at + d) <= 0) return 0;
  cbMuTempSel = temporadaEm(at + d); cbFoCur = 0; cbFoT = 0.0f; cbLiNova = 1; cbMuTentou = 1;
  mus_pedir(ci->imdb, ci->titulo, atoi(ci->meta), cbMuTempSel);
  return 1;
}
static int cbFoTemCabeca(int q) { return q == CB_FO_EPI || q == CB_FO_ELENCO || q == CB_FO_MUSICA; }
static int cbFoLadoN(int q) { return q == CB_FO_EPI || q == CB_FO_RESEN ? 3 : q == CB_FO_MUSICA ? 0 : 1; }
// O foco da lista anda: a pagina a esquerda troca com ele.
static void cbFoMudar(int q, int novo, int d) {
  cbLiParado = 0.0f;
  if (q == CB_FO_EPI) { cbEpTrocar(novo); cbCenaDx = 0.0f; cbCenaDy = (float)d; }
  else if (q == CB_FO_RESEN) { if (cbTrocaVai(&cbReTxt)) cbReDe = cbReFoco; cbReFoco = novo; cbReX = cbReXV = 0.0f; }
  else if (q == CB_FO_ELENCO) { if (!cbFoAba) { if (cbTrocaVai(&cbElTxt)) cbElDe = cbElFoco; cbElFoco = novo; } cbFoCur = novo; }
  else if (q == CB_FO_REL) { if (cbTrocaVai(&cbRelTxt)) cbRelDe = cbRelFoco; cbRelFoco = novo; }
  else if (q == CB_FO_TRAIL) {
    if (cbTrocaVai(&cbTrTxt)) cbTrTxtDe = cbTrFoco;
    cbTrFechar(); cbTrTempo = cbCenaT = 0.0f; cbTrTentou = 1; cbCenaDx = 0.0f; cbCenaDy = (float)d; cbTrFoco = novo;
  } else cbFoCur = novo;
}
static void cbFoOk(int q, int acao) {
  static EquipePessoa p;
  char sub[160];
  if (q == CB_FO_EPI) {
    const CatEp *ep = cbEp(cbEpCol);
    if (!ep) return;
    if (acao == 0) { detail_selecionar_episodio(ep->temporada, ep->episodio); pedReproduzir = 1; pedReproduzirExterno = 0; }
    else if (acao == 1) episodios_marcar_episodio(idx, ep->temporada, ep->episodio, !cbEpVisto(ep));
    else episodios_menu_visto(idx, ep->temporada, ep->episodio, epOculto(ep) ? "" : ep->nome);
  } else if (q == CB_FO_RESEN) {
    if (acao == 1) cbRwCurtir(cbReFoco); else { cbFo = 0; cbRwAbrir(acao ? CB_RW_ESCREVER : CB_RW_LER); }
  } else if (q == CB_FO_ELENCO) { if (cbFoElPessoa(cbFoCur, &p, sub, sizeof sub) && (p.id > 0 || !cbFoAba)) detail_mostrar_pessoa(p.id, p.nome, p.foto); }
  else if (q == CB_FO_REL) cbAbrirRelacionado(cbRelFoco);
  else if (q == CB_FO_TRAIL) (void)cbTrTecla(SDLK_RETURN, 2);
  else if (q == CB_FO_MUSICA) { cbMuTentou = 1; if (musicaui_previa_atual() == cbFoCur) cbMuPausar(); else cbMuTocar(cbFoCur); }
}
static int cbFoEvento(const SDL_Event *e) {
  SDL_Keycode k = e->key.keysym.sym;
  int rep = e->key.repeat != 0, ok = (k == SDLK_RETURN || k == SDLK_KP_ENTER) && !rep, v = k == SDLK_UP || k == SDLK_DOWN, h = k == SDLK_LEFT || k == SDLK_RIGHT, d = k == SDLK_DOWN || k == SDLK_RIGHT ? 1 : -1;
  int q = cbFo, n, cur, col = q == CB_FO_REL ? CB_RG_COL : 1;
  const CatItem *ci = cat_item(idx);
  if (e->type != SDL_KEYDOWN) return 1;
  if (cbVoltar(k, e)) { if (cbFoQr) cbFoQr = 0; else if (cbFoZona == FO_LADO) cbFoZona = FO_LINHAS; else cbFoFechar(); return 1; }
  if (q == CB_FO_MUSICA && cbFoQr) { if (ok) cbFoQr = 0; return 1; }
  n = cbFoN(q); cur = *cbFoCursor(q);
  if (cbFoZona == FO_CABECA) {
    if (v) { if (d > 0) { cbFoZona = FO_LINHAS; cbFoAcao = 0; } else cbFoPagina(-1, rep); }
    else if (h && q == CB_FO_EPI) {
      int nt = ci && ci->nTemporadas > 0 ? ci->nTemporadas : 1;
      if (temporada + d < 0 || temporada + d >= nt) cbFoBate((float)(d * NV_MOTION_SHAKE_PX));
      else { cbEpTemporadaIr(d); cbFoT = 0.0f; cbLiNova = 1; }
    } else if (h && q == CB_FO_ELENCO) {
      int i;
      for (i = cbFoAba + d; i >= 0 && i <= EQ_N && !cbFoElN(i); i += d) ;
      if (i < 0 || i > EQ_N) cbFoBate((float)(d * NV_MOTION_SHAKE_PX)); else { cbFoAba = i; cbFoCur = i ? 0 : cbElFoco; cbFoT = 0.0f; cbLiNova = 1; }
    } else if (h) {
      if (cbFoAcao) { if (cbFoAcao + d > 2) cbFoBate((float)NV_MOTION_SHAKE_PX); else if (cbFoAcao + d >= 1 || ehSerie()) cbFoAcao += d; else cbFoBate(-(float)NV_MOTION_SHAKE_PX); }
      else if (!cbFoMuPasso(d)) { if (d > 0) cbFoAcao = 1; else cbFoBate(-(float)NV_MOTION_SHAKE_PX); }
    } else if (ok) {
      if (q == CB_FO_MUSICA && cbFoAcao == 1 && n > 1) { cbMuTentou = 1; cbMuTocar((cbMuFaixa + 1 + (int)(SDL_GetTicks() % (unsigned)(n - 1))) % n); }
      else if (q == CB_FO_MUSICA && cbFoAcao == 2) cbFoQr = 1;
      else { cbFoZona = FO_LINHAS; cbFoAcao = 0; }
    }
    return 1;
  }
  if (cbFoZona == FO_LADO) {
    if (h) {
      if (d > 0 && cbFoAcao + 1 >= cbFoLadoN(q)) { cbFoZona = FO_LINHAS; cbFoAcao = 0; }
      else if (cbFoAcao + d < 0) cbFoBate(-(float)NV_MOTION_SHAKE_PX);
      else cbFoAcao += d;
      return 1;
    }
    if (ok) { cbFoOk(q, cbFoAcao); return 1; }
    if (!v) return 1;
    cbFoZona = FO_LINHAS; cbFoAcao = 0;   // ↑ ↓ sao sempre da lista
  }
  if (n < 1) { if (v) { if (d < 0 && cbFoTemCabeca(q)) cbFoZona = FO_CABECA; else cbFoPagina(d, rep); } return 1; }
  if (v) {
    int novo = cur + d * col;
    if (d > 0 && novo >= n && cur / col < (n - 1) / col) novo = n - 1;
    if (novo >= n) cbFoPagina(1, rep);
    else if (novo >= 0) cbFoMudar(q, novo, d);
    else if (cbFoTemCabeca(q)) { cbFoZona = FO_CABECA; cbFoAcao = q == CB_FO_MUSICA && !ehSerie(); }
    else cbFoPagina(-1, rep);
  } else if (h) {
    int c = cur % col + d;
    if (col > 1 && c >= 0 && c < col && cur + d < n) cbFoMudar(q, cur + d, d);
    else if (d < 0 && !rep && cbFoLadoN(q)) { cbFoZona = FO_LADO; cbFoAcao = 0; }
    else if (d < 0 && !rep && q == CB_FO_MUSICA) cbFoFechar();
    else cbFoBate((float)(d * NV_MOTION_SHAKE_PX));
  } else if (ok) cbFoOk(q, 0);
  return 1;
}
