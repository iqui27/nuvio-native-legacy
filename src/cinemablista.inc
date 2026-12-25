// AS LISTAS DO CINEMA B (CB-27 a CB-33, CF-22 a CF-28). Incluido por cinemab.inc.
//
// Estudo de 26/12, com as regras de lista da Apple (HIG, Lists and tables; Motion) e do
// Google TV (Lists; Immersive list; Navigation):
//
//   1. NADA MUDA DE LUGAR. Andar nao muda o tamanho nem a posicao dos outros itens.
//   2. O DETALHE MORA FORA DA LISTA: o item em foco aparece grande a esquerda, no cartao da
//      propria pagina, com o texto e as acoes. Nenhum botao dentro da linha.
//   3. CADA LISTA DESENHA O SEU ASSUNTO. Episodios, uma pelicula; elenco, o holofote; trailers,
//      a tela que ilumina a sala; mais como este, a prateleira; resenhas, baloes; faixas, o
//      disco. O item em foco acende com a cor da propria imagem, e os outros recuam.
//   4. A LISTA SO ROLA QUANDO PRECISA, e rola inteira.
//   5. CADA TECLA TEM UM PAPEL. ↑ ↓ (e ← → nas grades) a lista; OK a acao acesa a esquerda;
//      ← na ponta, as outras acoes; Voltar fecha.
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
// O botao aceso a esquerda e o que o OK faz: com o foco na lista, o principal; com o foco
// nas acoes, a escolhida.
static int cbFoLado(int acao) { return cbFo && (cbFoZona == FO_LINHAS ? acao == 0 : cbFoZona == FO_LADO && cbFoAcao == acao); }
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

// ---- a forma de cada lista ----------------------------------------------------------
// A navegacao e uma so; a forma e a luz sao de cada conteudo. Em todas, quem acende e o
// proprio item, com a luz da imagem dele, e os outros recuam um pouco.
typedef struct { int col; float x0, cw, ch; } CbLiGeo;
static CbLiGeo cbLiGeo(int q) {
  switch (q) {
    case CB_FO_ELENCO: return (CbLiGeo){ 3, CB_FO_X + 22.0f, 232.0f, 238.0f };   // rostos no palco
    case CB_FO_TRAIL:  return (CbLiGeo){ 2, CB_FO_X + 26.0f, 348.0f, 268.0f };   // parede de telas
    case CB_FO_REL:    return (CbLiGeo){ 4, CB_FO_X + 24.0f, 173.0f, 272.0f };   // a prateleira
    case CB_FO_RESEN:  return (CbLiGeo){ 1, CB_FO_X + 20.0f, 700.0f, 178.0f };   // baloes de fala
    case CB_FO_MUSICA: return (CbLiGeo){ 1, CB_FO_X + 12.0f, 716.0f, 64.0f };
    default:           return (CbLiGeo){ 1, CB_FO_X + 12.0f, 716.0f, 86.0f };    // a pelicula
  }
}
static float cbLiTopo(int q) { return q == CB_FO_REL || q == CB_FO_RESEN || q == CB_FO_TRAIL ? CB_LI_TOPO - 38.0f : CB_LI_TOPO; }   // sem abas, a lista sobe
static void cbLiTexto(TxtEstilo est, const char *s, float x, float y, float larg, float op, float a) {
  if (s && s[0] && a * op > 0.002f) txt_desenhar_alpha(txt_linha_corta_bruta(est, s, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, larg), x, y, a * op);
}
static void cbLiMeio(TxtEstilo est, const char *s, float cx, float y, float larg, float op, float a) {
  TxtLinha l;
  if (!s || !s[0] || a * op <= 0.002f) return;
  l = txt_linha_corta_bruta(est, s, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, larg);
  txt_desenhar_alpha(l, cx - (float)l.w * 0.5f, y, a * op);
}
// A cor que manda numa imagem, para a luz que ela espalha. 0 = ainda nao ha.
static int cbLiCor(const char *u, float *c) {
  static struct { unsigned h; float c[3]; } mem[24];
  static int vez;
  static unsigned char px[16 * 16 * 4];
  unsigned h = 2166136261u;
  const char *p;
  float s[3] = { 0, 0, 0 }, tot = 0, mx;
  int i, k;
  if (!u || !u[0]) return 0;
  for (p = u; *p; p++) h = (h ^ (unsigned char)*p) * 16777619u;
  for (i = 0; i < 24; i++) if (mem[i].h == h) { memcpy(c, mem[i].c, sizeof mem[i].c); return 1; }
  if (!tex_cores(u, px)) return 0;
  for (i = 0; i < 256; i++) {   // as cores vivas pesam mais que o cinza
    float r = px[i * 4] / 255.0f, g = px[i * 4 + 1] / 255.0f, b = px[i * 4 + 2] / 255.0f, hi = fmaxf(r, fmaxf(g, b)), lo = fminf(r, fminf(g, b)), w = 0.02f + (hi - lo) * hi * hi;
    s[0] += r * w; s[1] += g * w; s[2] += b * w; tot += w;
  }
  for (k = 0; k < 3; k++) s[k] /= tot;
  mx = fmaxf(0.05f, fmaxf(s[0], fmaxf(s[1], s[2])));
  for (k = 0; k < 3; k++) mem[vez].c[k] = c[k] = s[k] / mx;
  mem[vez].h = h; vez = (vez + 1) % 24;
  return 1;
}
// A luz que a peca espalha em volta, na cor da propria imagem.
static void cbLiBrilho(const char *u, GfxRect r, float raio, float dy, float blur, float a) {
  float c[3] = { 1, 1, 1 };
  if (a <= 0.004f) return;
  cbLiCor(u, c);
  gfx_sombra_caixa(r, raio, 0.0f, dy, blur, movfoco_cor(c[0], c[1], c[2], a));
}
// A placa de um episodio em foco: a luz da cena, escura o bastante para o texto.
static void cbLiPlaca(const char *u, GfxRect r, float raio, float k, float a) {
  float c[3] = { 0.55f, 0.58f, 0.64f };
  static const float pos[2] = { 0, 1 };
  unsigned cor[2];
  if (k * a <= 0.004f) return;
  cbLiCor(u, c);
  cor[0] = movfoco_cor(c[0], c[1], c[2], 0.40f * k * a); cor[1] = movfoco_cor(c[0], c[1], c[2], 0.10f * k * a);
  gfx_sombra_caixa(r, raio, 0.0f, 14.0f, 34.0f, cbAlfa(NV_C_FLOW00_SHADOW, 0.9f * k * a));
  gfx_cor(r, raio / r.h, 0.085f, 0.09f, 0.105f, k * a);
  gfx_degrade(r, raio, 1, 2, pos, cor);
  gfx_anel(r, raio / r.h, 1.5f, 1, 1, 1, 0.20f * k * a);
}
// A PELICULA: a tira escura atras das cenas e as perfuracoes, que rolam com a lista. Na
// linha em foco a luz do projetor passa por elas.
static void cbLiPelicula(float y0, float y1, float fase, float luz, float a) {
  float y, x0 = CB_FO_X + 15.0f;
  gfx_cor((GfxRect){ x0, y0, 158.0f, y1 - y0 }, 0, 0.012f, 0.013f, 0.016f, 0.86f * a);
  for (y = y0 + fmodf(fase - y0, 21.5f) - 21.5f; y < y1; y += 21.5f) {
    float o = anim_mistura(0.13f, 0.86f, luz) * a;
    if (y + 10.0f < y0) continue;
    gfx_cor((GfxRect){ x0 + 4.0f, y + 5.0f, 7.0f, 11.0f }, 2.5f / 11.0f, 1, 1, 1, o);
    gfx_cor((GfxRect){ x0 + 147.0f, y + 5.0f, 7.0f, 11.0f }, 2.5f / 11.0f, 1, 1, 1, o);
  }
}
static void cbLiEp(int i, GfxRect c, float k, float m, float cam, float a) {
  const CatEp *e = cbEp(i);
  GfxRect r = { c.x, c.y + 2.0f, c.w, c.h - 4.0f }, im;
  const char *u;
  char t[200], d[40] = "";
  int pct, min, visto;
  float z = 1.0f + 0.035f * m, ap, tx, dir = c.x + c.w - 24.0f, w = 0.0f;
  GLuint tx0;
  if (!e) return;
  pct = cbEpPct(e); min = minutosDe(e->duracao); visto = cbEpVisto(e) && pct <= 0;
  u = e->thumb[0] ? cbUrlTam(e->thumb, "w300") : "";
  cbLiPlaca(u, r, 20.0f, k, a);
  if (cam > 0.004f) gfx_cor(r, 20.0f / r.h, 1, 1, 1, 0.12f * cam * (1.0f - k) * a);
  if (k > 0.004f) cbLiPelicula(r.y, r.y + r.h, c.y, 1.0f, k * a);
  im = (GfxRect){ c.x + 82.0f - 64.0f * z, c.y + c.h * 0.5f - 36.0f * z, 128.0f * z, 72.0f * z };
  if (k > 0.01f) cbLiBrilho(u, im, 6.0f, 0.0f, 26.0f, 0.75f * k * a);
  tx0 = u[0] && !tex_falhou(u) ? tex_obter(u) : 0;
  if (tx0 && epOculto(e)) tx0 = gfx_desfocado(tx0, u);
  if (tx0) gfx_arte_cover_pb(im, tx0, tex_aspecto(u), 6.0f, 0, 0.0f, a); else gfx_cor(im, 6.0f / im.h, 1, 1, 1, 0.10f * a);
  if (visto && k < 1.0f) gfx_cor(im, 6.0f / im.h, 0.03f, 0.03f, 0.035f, 0.58f * (1.0f - k) * a);
  if (pct > 0) {
    GfxRect b = { im.x + 10.0f, im.y + im.h - 12.0f, im.w - 20.0f, 4.0f };
    gfx_cor(b, 0.5f, 1, 1, 1, 0.38f * a); b.w = fmaxf(4.0f, b.w * (float)pct / 100.0f); gfx_cor(b, 0.5f, 1, 1, 1, a);
  }
  ap = visto ? 0.56f : 0.92f; ap = anim_mistura(ap, 1.0f, k); tx = c.x + 182.0f;
  if (visto) { w = 22.0f; gfx_icone((GfxRect){ dir - 22.0f, c.y + c.h * 0.5f - 11.0f, 22.0f, 22.0f }, "aj_check", GFX_TOK_RGB(NV_C_GLASS_FG), a * anim_mistura(0.6f, 0.95f, k)); }
  snprintf(t, sizeof t, "%d.  %s", e->episodio, epOculto(e) ? i18n("Sem spoilers") : e->nome);
  if (pct > 0 && min > 0) { char q[32]; cbDuracao((min * (100 - pct) + 99) / 100, q, sizeof q); snprintf(d, sizeof d, i18n("%s restantes"), q); } else if (min > 0) cbDuracao(min, d, sizeof d);
  cbLiTexto(TXT_CB_24B, t, tx, c.y + c.h * 0.5f - (d[0] ? 29.0f : 14.5f), dir - w - 20.0f - tx, ap, a);
  cbLiTexto(TXT_CB_19M, d, tx, c.y + c.h * 0.5f + 4.0f, 400.0f, 0.68f * ap + 0.12f * k, a);
}
// O ROSTO CRESCE, com sombra e um halo da propria foto; o nome acende (a regra das pessoas).
static void cbLiPessoa(int i, GfxRect c, float k, float m, float a) {
  static EquipePessoa p;
  char sub[160];
  float cx = c.x + c.w * 0.5f, z = 1.0f + 0.16f * m, d = 146.0f * z, cy = c.y + 87.0f;
  GfxRect r = { cx - d * 0.5f, cy - d * 0.5f, d, d };
  if (!cbFoElPessoa(i, &p, sub, sizeof sub)) return;
  if (k > 0.004f) {
    // O HOLOFOTE: um facho que desce do alto e abre no rosto, e a luz dele no chao.
    static const float pos[3] = { 0.0f, 0.55f, 1.0f };
    unsigned f1[3] = { movfoco_cor(1.0f, 0.95f, 0.86f, 0.62f * k * a), movfoco_cor(1.0f, 0.95f, 0.86f, 0.24f * k * a), movfoco_cor(1.0f, 0.95f, 0.86f, 0.0f) };
    unsigned f2[3] = { movfoco_cor(1.0f, 0.96f, 0.90f, 0.42f * k * a), movfoco_cor(1.0f, 0.96f, 0.90f, 0.14f * k * a), movfoco_cor(1.0f, 0.96f, 0.90f, 0.0f) };
    gfx_degrade_radial((GfxRect){ cx - 128.0f, c.y - 12.0f, 256.0f, 230.0f }, 0.5f, 0.42f, 0.50f, 0.42f, 3, pos, f1);
    gfx_degrade_radial((GfxRect){ cx - 116.0f, c.y + 150.0f, 232.0f, 84.0f }, 0.5f, 0.5f, 0.5f, 0.5f, 3, pos, f2);
    cbLiBrilho(p.foto, r, d * 0.5f, 0.0f, 34.0f, 0.55f * k * a);
    gfx_sombra_caixa(r, d * 0.5f, 0.0f, 14.0f, 30.0f, cbAlfa(NV_C_FLOW00_SHADOW, k * a));
  }
  cbRetrato(p.foto, r, d * 0.5f, a * anim_mistura(0.80f, 1.0f, k));
  if (!p.foto[0]) gfx_icone((GfxRect){ cx - d * 0.18f, cy - d * 0.18f, d * 0.36f, d * 0.36f }, "aj_user", GFX_TOK_RGB(NV_C_GLASS_FG), a * anim_mistura(0.45f, 0.9f, k));
  cbLiMeio(TXT_CB_20B, p.nome, cx, c.y + 172.0f + 5.0f * k, c.w - 10.0f, anim_mistura(0.78f, 1.0f, k), a);
  { char *s = strstr(sub, "  \xc2\xb7  "); if (s) *s = 0; }   // so o papel; os episodios ja estao a esquerda
  cbLiMeio(TXT_CB_19M, sub, cx, c.y + 198.0f + 5.0f * k, c.w - 10.0f, anim_mistura(0.50f, 0.78f, k), a);
}
// A TELA ACENDE: cresce com a luz do quadro em volta, e o play aparece nela.
static void cbLiTela(int i, GfxRect c, float k, float m, float a) {
  float z = 1.0f + 0.05f * m, w = 332.0f * z, h = 187.0f * z, cx = c.x + c.w * 0.5f, cy = c.y + 12.0f + 93.5f;
  GfxRect r = { cx - w * 0.5f, cy - h * 0.5f, w, h };
  const char *u = extras_trailer_miniatura(i), *rot;
  char s[64];
  int ano = extras_trailer_ano(i);
  if (k > 0.004f) {
    cbLiBrilho(u, (GfxRect){ r.x + 10.0f, r.y + 10.0f, r.w - 20.0f, r.h - 10.0f }, 16.0f, 14.0f, 64.0f, 0.95f * k * a);   // a tela derrama luz na sala
    cbLiBrilho(u, r, 16.0f, 0.0f, 14.0f, 0.60f * k * a);
  }
  cbRetrato(u, r, 16.0f, a * anim_mistura(0.74f, 1.0f, k));
  if (k > 0.004f) {
    float g = anim_politica_reduzida ? 1.0f : 0.7f + 0.3f * m, d = 58.0f * g;
    gfx_cor((GfxRect){ cx - d * 0.5f, cy - d * 0.5f, d, d }, 0.5f, 0.03f, 0.03f, 0.035f, 0.50f * k * a);
    gfx_icone((GfxRect){ cx - 12.0f * g + 2.0f, cy - 13.0f * g, 26.0f * g, 26.0f * g }, "aj_play", 1, 1, 1, k * a);
  }
  cbTrTipo(i, &rot);
  if (ano > 0) snprintf(s, sizeof s, "%s  \xc2\xb7  %d", rot, ano); else snprintf(s, sizeof s, "%s", rot);
  cbLiTexto(TXT_CB_20B, extras_trailer_nome(i), cx - 166.0f, c.y + 208.0f + 4.0f * k, 332.0f, anim_mistura(0.78f, 1.0f, k), a);
  cbLiTexto(TXT_CB_19M, s, cx - 166.0f, c.y + 233.0f + 4.0f * k, 332.0f, anim_mistura(0.50f, 0.74f, k), a);
}
// O CARTAZ SAI DA PRATELEIRA, na propria cor.
static void cbLiCartaz(int i, GfxRect c, float k, float m, float a) {
  float z = 1.0f + 0.09f * m, w = 160.0f * z, h = 240.0f * z, cx = c.x + c.w * 0.5f, cy = c.y + 136.0f - 11.0f * m;
  GfxRect r = { cx - w * 0.5f, cy - h * 0.5f, w, h };
  const char *u = extras_relacionado_poster(i);
  if (k > 0.004f) {
    cbLiBrilho(u, r, 10.0f, 0.0f, 36.0f, 0.80f * k * a);
    gfx_sombra_caixa(r, 10.0f, 0.0f, 18.0f, 30.0f, cbAlfa(NV_C_FLOW00_SHADOW, k * a));
  }
  cbRetrato(u, r, 10.0f, a * anim_mistura(0.72f, 1.0f, k));
}
static void cbLiPrateleira(float y, float a) {   // a borda da prateleira pega a luz de cima
  static const float pos[2] = { 0, 1 };
  unsigned c1[2] = { movfoco_cor(1, 1, 1, 0.26f * a), movfoco_cor(1, 1, 1, 0.07f * a) }, c2[2] = { movfoco_cor(0, 0, 0, 0.42f * a), movfoco_cor(0, 0, 0, 0) };
  gfx_degrade((GfxRect){ CB_FO_X + 20.0f, y, CB_FO_W - 40.0f, 7.0f }, 2.0f, 0, 2, pos, c1);
  gfx_degrade((GfxRect){ CB_FO_X + 20.0f, y + 7.0f, CB_FO_W - 40.0f, 20.0f }, 0, 0, 2, pos, c2);
}
// UM BALAO DE FALA: a frase manda; as aspas grandes atras; a nota, num anel que enche.
static void cbLiFala(int i, GfxRect c, float k, float cam, float a) {
  const Acetinado *ac = cbAcet();
  GfxRect r = { c.x, c.y + 4.0f, c.w, 146.0f };
  const char *q = extras_comentario_usuario(i);
  int nt = extras_comentario_nota(i);
  float x = c.x + 26.0f, dir = c.x + c.w - 24.0f, larg = c.w - 52.0f - (nt > 0 ? 78.0f : 0.0f), v = 0.118f + 0.03f * cam, z;
  char n[8];
  // O rabicho sai do balao para quem falou.
  { float cx = c.x + 47.0f, cy = r.y + r.h - 3.0f;
    GfxRect b = { cx - 11.0f, cy - 11.0f, 22.0f, 22.0f };
    float y0 = r.y + r.h - 1.0f;
    GfxRecorteAnt cr = gfx_recorte_dentro(CB_FO_X, y0, CB_FO_W, 40.0f);
    gfx_girar(0.7853982f, cx, cy);
    gfx_cor(b, 4.0f / 22.0f, anim_mistura(v, ac->baixo[0], 0.72f * k), anim_mistura(v, ac->baixo[1], 0.72f * k), anim_mistura(v + 0.01f, ac->baixo[2], 0.72f * k), a);
    gfx_sem_girar();
    gfx_recorte_voltar(cr); }
  if (k > 0.004f) gfx_sombra_caixa(r, 26.0f, 0.0f, 14.0f, 34.0f, cbAlfa(NV_C_FLOW00_SHADOW, 0.8f * k * a));
  gfx_cor(r, 26.0f / r.h, v, v, v + 0.01f, a);
  if (k > 0.004f) {
    static const float pos[2] = { 0, 1 };
    unsigned cor[2] = { movfoco_cor(ac->cima[0], ac->cima[1], ac->cima[2], 0.80f * k * a), movfoco_cor(ac->baixo[0], ac->baixo[1], ac->baixo[2], 0.72f * k * a) };
    gfx_degrade(r, 26.0f, 0, 2, pos, cor);
  }
  { GfxRecorteAnt cr = gfx_recorte_dentro(r.x, r.y, r.w, r.h);
    cbLiTexto(TXT_CB_112B, "\xe2\x80\x9d", r.x + r.w - (nt > 0 ? 170.0f : 96.0f), r.y + 62.0f, 120.0f, 0.06f + 0.10f * k, a);
    gfx_recorte_voltar(cr); }
  cbReTrecho(i, x, r.y + 22.0f, TXT_CB_24M, larg, 34.0f, 0.0f, 3, a * anim_mistura(0.72f, 1.0f, k));
  if (nt > 0) {
    GfxRect an = { dir - 58.0f, r.y + 24.0f, 58.0f, 58.0f };
    z = anim_politica_reduzida ? 1.0f : anim_saida(anim_clamp((cbFoT - 0.15f) / 0.6f, 0, 1));
    gfx_anel(an, 0.5f, 4.5f, 1, 1, 1, 0.16f * a);
    gfx_arco(an, 4.5f, 0.0f, (float)nt / 10.0f * z, 1, 1, 1, a * anim_mistura(0.72f, 1.0f, k));
    snprintf(n, sizeof n, "%d", nt);
    cbLiMeio(TXT_CB_24X, n, an.x + 29.0f, an.y + 14.0f, 50.0f, anim_mistura(0.85f, 1.0f, k), a);
  }
  cbLiTexto(TXT_CB_19M, q && q[0] ? q : "Trakt", c.x + 70.0f, c.y + 154.0f, 420.0f, anim_mistura(0.58f, 0.95f, k), a);
}
// O DISCO: sai da borda da folha, com um sulco por faixa na largura da duracao. O da faixa em
// foco acende, o da que toca enche no tempo da previa, e o selo (a capa) gira com ela.
static float cbDiAng, cbDiGira;
static void cbLiDisco(float cy, float a) {
  static MusAlbum al;
  static int dur[MUS_FAIXAS_MAX];
  static char dono;
  const Acetinado *ac = cbAcet();
  float R = 396.0f, cx = CB_FO_X + CB_FO_W + 40.0f, c[3], f, g;
  int i, toca = musicaui_previa_atual(), anda;
  GLuint t;
  if (!cbMuAlbum(&al) || al.n < 1) return;
  for (i = 0; i < al.n; i++) dur[i] = al.faixa[i].dur;
  anda = toca >= 0 && !musicaui_previa_pausada() && !anim_politica_reduzida;
  cbDiGira = cbRampa(cbDiGira, (float)anda, cbDt, 900.0f);   // pega embalo e freia como um prato
  cbDiAng = fmodf(cbDiAng + cbDt * 1.6f * anim_suave(cbDiGira), 6.2831853f);
  if ((t = vinil_tex(dur, al.n)) != 0) { gfx_tex_aspect_atual = 0.0f; gfx_rect((GfxRect){ cx - R, cy - R, 2 * R, 2 * R }, t, GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, a); }
  for (i = 0; i < 3; i++) c[i] = 0.35f + 0.65f * ac->cima[i];
  for (i = 0; i < al.n; i++) {
    float k = foco_vivo(&dono, i, i == cbFoCur && cbFoZona == FO_LINHAS && cbFo);
    if (k <= 0.004f && i != toca) continue;
    vinil_sulco(dur, al.n, i, &f, &g); f = f * R - 1.5f; g = g * R + 1.5f;
    { GfxRect s = { cx - f, cy - f, 2 * f, 2 * f };
      gfx_anel(s, 0.5f, fmaxf(3.0f, f - g), c[0], c[1], c[2], a * fmaxf(0.42f * k, i == toca ? 0.20f : 0.0f));
      if (i == toca) gfx_arco(s, fmaxf(3.0f, f - g), 0.5f, 0.5f * anim_clamp((float)(musicaui_previa_pos() / 30.0), 0.0f, 1.0f), c[0], c[1], c[2], a); }
  }
  { float q = R * 0.340f;   // o selo
    GfxRect s = { cx - q, cy - q, 2 * q, 2 * q };
    GLuint tc = al.capa[0] ? tex_obter(al.capa) : 0;
    gfx_sombra_caixa(s, q, 0.0f, 0.0f, 16.0f, movfoco_cor(0, 0, 0, 0.6f * a));
    gfx_girar(cbDiAng, cx, cy);
    if (tc) gfx_arte_cover(s, tc, tex_aspecto(al.capa), q, 0, a); else gfx_cor(s, 0.5f, ac->baixo[0], ac->baixo[1], ac->baixo[2], a);
    gfx_sem_girar();
    gfx_anel(s, 0.5f, 2.0f, 0, 0, 0, 0.5f * a);
    gfx_cor((GfxRect){ cx - 9.0f, cy - 9.0f, 18.0f, 18.0f }, 0.5f, 0.03f, 0.03f, 0.035f, a); }
}
static void cbLiFaixa(int i, GfxRect c, float k, float m, float cam, float a) {
  static MusAlbum al;
  const Acetinado *ac = cbAcet();
  GfxRect r = { c.x, c.y + 3.0f, 470.0f, c.h - 6.0f };
  float cx = c.x + 34.0f, cy = c.y + c.h * 0.5f, op, w;
  int toca = musicaui_previa_atual() == i, pausa = toca && musicaui_previa_pausada(), b;
  char n[16], d[24] = "";
  if (!cbMuAlbum(&al) || i >= al.n) return;
  if (k > 0.004f || cam > 0.004f) {   // a luz sai do titulo e vai ao sulco dela no disco
    static const float pos[2] = { 0.0f, 1.0f };
    float q = fmaxf(k, 0.35f * cam);
    unsigned cor[2] = { movfoco_cor(ac->cima[0], ac->cima[1], ac->cima[2], 0.92f * q * a), movfoco_cor(ac->baixo[0], ac->baixo[1], ac->baixo[2], 0.0f) };
    gfx_degrade(r, r.h * 0.5f, 1, 2, pos, cor);
  }
  op = toca ? 1.0f : anim_mistura(0.84f, 1.0f, k);
  if (toca && !pausa) for (b = 0; b < 3; b++) {
    float h = anim_politica_reduzida ? 12.0f : 13.0f + 9.0f * sinf((float)SDL_GetTicks() * 0.009f + (float)b * 1.9f);
    gfx_cor((GfxRect){ cx - 10.0f + 8.0f * (float)b, cy - h * 0.5f, 4.0f, h }, 0.5f, 1, 1, 1, a);
  } else {   // o numero vira o play
    float z = 0.7f + 0.3f * m;
    snprintf(n, sizeof n, "%d", i + 1);
    cbLiMeio(TXT_CB_20M, n, cx, cy - 12.0f, 60.0f, 0.55f * (pausa ? 0.0f : anim_clamp(1.0f - 2.0f * k, 0, 1)), a);
    gfx_icone((GfxRect){ cx - 11.0f * z, cy - 11.0f * z, 22.0f * z, 22.0f * z }, "aj_play", 1, 1, 1, a * (pausa ? 1.0f : anim_clamp(2.0f * k - 1.0f, 0, 1)));
  }
  if (al.faixa[i].dur > 0) snprintf(d, sizeof d, "%d:%02d", al.faixa[i].dur / 60, al.faixa[i].dur % 60);
  w = fminf(cbTextoLarg(TXT_CB_24B, al.faixa[i].titulo), 400.0f);
  cbLiTexto(TXT_CB_24B, al.faixa[i].titulo, c.x + 70.0f, cy - 14.5f, 400.0f, op, a);
  cbLiTexto(TXT_CB_19M, d, c.x + 70.0f + w + 14.0f, cy - 9.5f, 90.0f, anim_mistura(0.55f, 0.85f, fmaxf(k, (float)toca)), a);
}
// Rolagem: a lista so anda quando o foco chega perto da borda, e anda inteira.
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
  CbLiGeo g = cbLiGeo(q);
  int n = cbFoN(q), cur = *cbFoCursor(q), i, passo, lin;
  float vista = fundo - topo;
  GfxRecorteAnt cr;
  if (n < 1) return;
  lin = (n + g.col - 1) / g.col;
  cbLiRolar((float)(cur / g.col) * g.ch, (float)(cur / g.col + 1) * g.ch, vista, (float)lin * g.ch + 14.0f, g.col > 1 ? g.ch * 0.3f : g.ch * 0.8f);
  cr = gfx_recorte_dentro(CB_FO_X, topo - (g.col > 1 ? 16.0f : 4.0f), CB_FO_W, fundo - topo + 16.0f);
  if (q == CB_FO_EPI) cbLiPelicula(fmaxf(topo, topo - cbLiRol), fminf(fundo, topo - cbLiRol + (float)n * g.ch), topo - cbLiRol, 0.0f, a * cbFoCasc(0));
  if (q == CB_FO_MUSICA) cbLiDisco(topo + vista * 0.5f - 6.0f, a * cbFoCasc(2));
  if (q == CB_FO_REL) for (i = 0; i < lin; i++) { float y = topo + (float)i * g.ch - cbLiRol + 256.0f; if (y > topo && y < fundo) cbLiPrateleira(y, a * cbFoCasc(2 * i)); }
  for (passo = 0; passo < 2; passo++) for (i = 0; i < n; i++) {   // o em foco por cima: a luz cai nos vizinhos
    GfxRect c = { g.x0 + g.cw * (float)(i % g.col), topo + (float)(i / g.col) * g.ch - cbLiRol, g.cw, g.ch };
    float cam, f, e, al, m;
    if ((i == cur) != passo) continue;
    cam = foco_vivo(&dCam, q * 1000 + i, i == cur && cbFoZona != FO_LINHAS);
    f = foco_vivo(&dono, q * 1000 + i, cbFo && cbFoZona == FO_LINHAS && i == cur);
    m = anim_politica_reduzida ? 0.0f : bt_mola(f)->x;
    if (i == cur && cbFoZona == FO_LINHAS && !anim_politica_reduzida) m -= 0.6f * bt_toque;   // OK afunda
    if (c.y > fundo || c.y + c.h < topo - 16.0f) continue;
    e = cbFoCasc(i % g.col + (int)((c.y - topo) / g.ch) * (g.col > 1 ? 2 : 1));
    al = a * e * anim_clamp((fundo - c.y) / fminf(c.h, 110.0f), 0, 1) * (c.y < topo - 2.0f ? anim_clamp((c.y + c.h - topo) / c.h, 0, 1) : 1.0f);
    c.y += 16.0f * (1.0f - e);
    if (al <= 0.002f) continue;
    if (q == CB_FO_EPI) cbLiEp(i, c, f, m, cam, al);
    else if (q == CB_FO_ELENCO) cbLiPessoa(i, c, f, m, al);
    else if (q == CB_FO_TRAIL) cbLiTela(i, c, f, m, al);
    else if (q == CB_FO_REL) cbLiCartaz(i, c, f, m, al);
    else if (q == CB_FO_RESEN) cbLiFala(i, c, f, cam, al);
    else cbLiFaixa(i, c, f, m, cam, al);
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
  return fminf(1018.0f, cbLiTopo(q) + cbLiGeo(q).ch * (float)((n + cbLiGeo(q).col - 1) / cbLiGeo(q).col) + 16.0f);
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
  topo = CB_FO_Y + cbLiTopo(q);
  cr = gfx_recorte_dentro(r.x, r.y, r.w, r.h);
  cbFoCabeca(q, ai);
  if (q == CB_FO_MUSICA && cbFoQr) cbFoQrDes(ai);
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
  int q = cbFo, n, cur, col = cbLiGeo(q).col;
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
    else if (d < 0 && !rep && cbFoLadoN(q) > 1) { cbFoZona = FO_LADO; cbFoAcao = 1; }   // a principal ja e o OK: ← vai a segunda
    else if (d < 0 && !rep && q == CB_FO_MUSICA) cbFoFechar();
    else cbFoBate((float)(d * NV_MOTION_SHAKE_PX));
  } else if (ok) cbFoOk(q, 0);
  return 1;
}
