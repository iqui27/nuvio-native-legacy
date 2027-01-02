// Cinco folhas da Vitrine. Compartilham foco, rolagem, entrada e teclas
// com cinemablista.inc. Musica e Pagina corrida mantem o desenho anterior.
#define CB_VIT_W 760.0f
#define CB_VIT_X (NV_TELA_W - ANC(48.0f) - CB_VIT_W)   // 1112
#define CB_VIT_TX (CB_VIT_X + 32.0f)
#define CB_VIT_DIR (CB_VIT_X + CB_VIT_W - 32.0f)
static CbLiGeo cbVitGeo(int q) {
  switch (q) {
    case CB_FO_ELENCO: return (CbLiGeo){ 4, CB_VIT_TX, 178.0f, 262.0f };
    case CB_FO_REL:    return (CbLiGeo){ 4, CB_VIT_TX, 178.0f, 259.0f };
    case CB_FO_TRAIL:  return (CbLiGeo){ 1, CB_VIT_TX, 696.0f, 128.0f };
    case CB_FO_RESEN:  return (CbLiGeo){ 1, CB_VIT_TX, 696.0f, 104.0f };
    default:           return (CbLiGeo){ 1, CB_VIT_TX, 696.0f, 102.0f };
  }
}
// ---- os dados dos blocos do alto ------------------------------------------------
#define CB_GR_MAX 40
static int cbVitEpGrafico(void) {   // nota de pelo menos 3 episodios da temporada
  int i, n = epVisiveis(), com = 0;
  if (n < 3 || n > CB_GR_MAX) return 0;
  for (i = 0; i < n; i++) { const CatEp *e = cbEp(i); if (e && e->nota > 0) com++; }
  return com >= 3;
}
static int cbLiTrDatas(void) {
  int i, n = extras_n_trailers(), com = 0;
  for (i = 0; i < n; i++) if (cbLfDia(extras_trailer_data(i)) != INT_MIN) com++;
  return com >= 2;
}
static int cbLiNotadas(void) {
  int i, n = extras_n_comentarios(), com = 0;
  for (i = 0; i < n; i++) if (extras_comentario_nota(i) > 0) com++;
  return com;
}
static float cbVitTopo(int q) {
  switch (q) {
    case CB_FO_EPI:    return cbVitEpGrafico() ? 330.0f : 164.0f;
    case CB_FO_ELENCO: return 164.0f;
    case CB_FO_TRAIL:  return cbLiTrDatas() ? 258.0f : 92.0f;
    case CB_FO_RESEN:  return cbLiNotadas() >= 2 ? 288.0f : 92.0f;
    default:           return 92.0f;
  }
}
// A cor do titulo na linha: sobre o branco do foco, o tom mais fundo dela.
static void cbLiCor(float k, int nivel, float *c) {
  float e[3];
  int i;
  cbCorTom(nivel, &c[0], &c[1], &c[2]);
  cbCorTom(2, &e[0], &e[1], &e[2]);
  for (i = 0; i < 3; i++) c[i] = anim_mistura(c[i], e[i] * 0.62f, anim_clamp(k, 0, 1));
}
static void cbLiPlay(float cx, float cy, float k, float a) {
  if (k <= 0.004f) return;
  gfx_cor((GfxRect){ cx - 20.0f, cy - 20.0f, 40.0f, 40.0f }, 0.5f, 0, 0, 0, 0.62f * k * a);
  gfx_icone((GfxRect){ cx - 8.0f, cy - 9.0f, 18.0f, 18.0f }, "aj_play", 1, 1, 1, k * a);
}
static void cbVitEp(int i, GfxRect c, float f, float cam, float a) {
  const CatEp *e = cbEp(i);
  GfxRect r = { c.x, c.y + 2.0f, c.w, c.h - 4.0f }, im;
  const char *u;
  char t[200], d[80] = "", n[16];
  int pct, min, visto;
  float k = anim_clamp(f, 0, 1), ap, tx = c.x + 170.0f, dir = c.x + c.w - 20.0f, x, cor[3];
  GLuint tx0;
  BtAntes ant;
  if (!e) return;
  pct = cbEpPct(e); min = minutosDe(e->duracao); visto = cbEpVisto(e) && pct <= 0;
  u = e->thumb[0] ? cbUrlTam(e->thumb, "w300") : "";
  ant = bt_fundo(r, 16.0f, cam, f, BT_LINHA, a);
  cbLiEsc = f;
  im = (GfxRect){ c.x + 16.0f, r.y + (r.h - 76.0f) * 0.5f, 134.0f, 76.0f };
  tx0 = u[0] && !tex_falhou(u) ? tex_obter(u) : 0;
  if (tx0 && epOculto(e)) tx0 = gfx_desfocado(tx0, u);
  if (tx0) gfx_arte_cover_pb(im, tx0, tex_aspecto(u), 10.0f, 0, 0.0f, a); else gfx_cor(im, 10.0f / im.h, 1, 1, 1, 0.10f * a);
  if (visto && k < 1.0f) gfx_cor(im, 10.0f / im.h, GFX_TOK_RGB(NV_C_BG_NEUTRAL), 0.46f * (1.0f - k) * a);
  cbLiPlay(im.x + im.w * 0.5f, im.y + im.h * 0.5f, k, a);
  if (pct > 0) {
    GfxRect b = { im.x + 8.0f, im.y + im.h - 10.0f, im.w - 16.0f, 4.0f };
    cbCorTom(0, &cor[0], &cor[1], &cor[2]);
    gfx_cor(b, 0.5f, 1, 1, 1, 0.40f * a); b.w = fmaxf(4.0f, b.w * (float)pct / 100.0f); gfx_cor(b, 0.5f, cor[0], cor[1], cor[2], a);
  }
  ap = anim_mistura(visto ? 0.62f : 0.96f, 1.0f, k);
  snprintf(t, sizeof t, "%d.  %s", e->episodio, epOculto(e) ? i18n("Sem spoilers") : e->nome);
  cbLiTexto(TXT_CB_24B, t, tx, r.y + 19.0f, dir - (visto ? 44.0f : 0.0f) - tx, ap, a);
  if (pct > 0 && min > 0) { char q[32]; cbDuracao((min * (100 - pct) + 99) / 100, q, sizeof q); snprintf(d, sizeof d, i18n("%s restantes"), q); } else if (min > 0) cbDuracao(min, d, sizeof d);
  x = tx;
  if (e->nota > 0) {
    cbLiCor(k, 0, cor);
    gfx_icone((GfxRect){ x, r.y + 59.0f, 15.0f, 15.0f }, "pl_star-f", cor[0], cor[1], cor[2], a * ap);
    badge_nota_texto(n, sizeof n, e->nota);
    cbLiTexto(TXT_CB_19M, n, x + 22.0f, r.y + 55.0f, 80.0f, 0.72f * ap, a);
    x += 22.0f + cbTextoLarg(TXT_CB_19M, n);
    if (d[0]) { cbLiTexto(TXT_CB_19M, "\xc2\xb7", x + 10.0f, r.y + 55.0f, 20.0f, 0.5f * ap, a); x += 28.0f; }
  }
  cbLiTexto(TXT_CB_19M, d, x, r.y + 55.0f, 300.0f, 0.68f * ap, a);
  if (visto) {
    GfxRect o = { dir - 32.0f, r.y + (r.h - 32.0f) * 0.5f, 32.0f, 32.0f };
    cbLiCor(k, 0, cor);
    gfx_cor(o, 0.5f, cor[0], cor[1], cor[2], 0.18f * a);
    gfx_icone((GfxRect){ o.x + 7.0f, o.y + 7.0f, 18.0f, 18.0f }, "aj_check", cor[0], cor[1], cor[2], a);
  }
  cbLiEsc = 0.0f;
  bt_fim(ant);
}
// O retrato e o cartao: nome e papel sobre o pe da foto.
static void cbVitPessoa(int i, GfxRect c, float f, int total, float a) {
  static EquipePessoa p;
  static const float pos[2] = { 0, 1 };
  char sub[160], n[24];
  float k = anim_clamp(f, 0, 1);
  GfxRect r = { c.x, c.y + 4.0f, 162.0f, 252.0f };
  unsigned v[2];
  BtAntes ant;
  if (!cbFoElPessoa(i, &p, sub, sizeof sub)) return;
  { char *s = strstr(sub, "  \xc2\xb7  "); if (s) *s = 0; else if (!cbFoAba && p.eps > 0 && strstr(sub, "epis")) sub[0] = 0; }
  ant = bt_ergue(r, 16.0f, f, MOVF_CARTAZ, a);
  cbRetrato(p.foto, r, 16.0f, a);
  if (!p.foto[0]) gfx_icone((GfxRect){ r.x + 51.0f, r.y + 66.0f, 60.0f, 60.0f }, "aj_user", GFX_TOK_RGB(NV_C_GLASS_FG), a * anim_mistura(0.45f, 0.9f, k));
  v[0] = movfoco_cor(GFX_TOK_RGB(NV_C_BG_NEUTRAL), 0.0f); v[1] = movfoco_cor(GFX_TOK_RGB(NV_C_BG_NEUTRAL), 0.95f * a);
  gfx_degrade((GfxRect){ r.x, r.y + r.h - 118.0f, r.w, 118.0f }, 16.0f, 0, 2, pos, v);
  cbLiTexto(TXT_CB_20B, p.nome, r.x + 12.0f, r.y + r.h - 54.0f, r.w - 20.0f, anim_mistura(0.94f, 1.0f, k), a);
  cbLiTexto(TXT_CB_19M, sub, r.x + 12.0f, r.y + r.h - 30.0f, r.w - 20.0f, anim_mistura(0.64f, 0.90f, k), a);
  if (!cbFoAba && p.eps > 0 && total > p.eps) {   // so quem nao esta na serie inteira
    GfxRect o = { r.x + r.w - 72.0f, r.y + 10.0f, 62.0f, 28.0f };
    snprintf(n, sizeof n, i18n("%d ep."), p.eps);
    gfx_cor(o, 0.5f, GFX_TOK_RGB(NV_C_BG_NEUTRAL), 0.74f * a);
    cbTexto(TXT_CB_18S, n, NV_C_GLASS_FG, o.x + 31.0f - cbTextoLarg(TXT_CB_18S, n) * 0.5f, o.y + 3.0f, a);
  }
  bt_fio(r, 16.0f, f, a);
  bt_fim(ant);
}
// Uma linha por video: a miniatura, o nome, o tipo e a data.
static void cbVitTela(int i, GfxRect c, float f, float cam, float a) {
  float k = anim_clamp(f, 0, 1);
  GfxRect r = { c.x, c.y + 3.0f, c.w, c.h - 6.0f }, im = { c.x + 16.0f, r.y + (r.h - 108.0f) * 0.5f, 192.0f, 108.0f };
  const char *rot;
  char s[128], d[48];
  int ano = extras_trailer_ano(i);
  BtAntes ant = bt_fundo(r, 16.0f, cam, f, BT_LINHA, a);
  cbLiEsc = f;
  cbRetrato(extras_trailer_miniatura(i), im, 10.0f, a);
  cbLiPlay(im.x + im.w * 0.5f, im.y + im.h * 0.5f, k, a);
  cbTrTipo(i, &rot);
  cbDataCurta(extras_trailer_data(i), d, sizeof d);
  if (d[0]) snprintf(s, sizeof s, "%s  \xc2\xb7  %s", rot, d);
  else if (ano > 0) snprintf(s, sizeof s, "%s  \xc2\xb7  %d", rot, ano);
  else snprintf(s, sizeof s, "%s", rot);
  cbLiTexto(TXT_CB_24B, extras_trailer_nome(i), c.x + 228.0f, r.y + 32.0f, c.w - 248.0f, 1.0f, a);
  cbLiTexto(TXT_CB_19M, s, c.x + 228.0f, r.y + 68.0f, c.w - 248.0f, anim_mistura(0.58f, 0.70f, k), a);
  cbLiEsc = 0.0f;
  bt_fim(ant);
}
// O poster com o selo da nota; o tom do selo muda com a nota, a cor e a do titulo.
static void cbVitCartaz(int i, GfxRect c, float f, float a) {
  GfxRect r = { c.x, c.y + 4.0f, 162.0f, 243.0f };
  float k = anim_clamp(f, 0, 1), cor[3];
  int nota = extras_relacionado_nota(i);
  BtAntes ant = bt_ergue(r, 12.0f, f, MOVF_CARTAZ, a);
  cbRetrato(extras_relacionado_poster(i), r, 12.0f, a);
  if (nota > 0) {
    char n[16];
    GfxRect o = { r.x + 8.0f, r.y + r.h - 38.0f, 70.0f, 30.0f };
    float v = anim_mistura(0.03f, 0.95f, k);
    unsigned t = bt_tinta(f, BT_ILHA, 1.0f);
    badge_nota_texto(n, sizeof n, nota);
    gfx_cor(o, 0.5f, v, v, v, 0.90f * a);
    cbLiCor(k, cbLfNivel(nota), cor);
    gfx_icone((GfxRect){ o.x + 11.0f, o.y + 8.0f, 14.0f, 14.0f }, "pl_star-f", cor[0], cor[1], cor[2], a);
    linhaPintar(linhaTinta(TXT_CB_18S, n, t, 40.0f), t, o.x + 30.0f, o.y + 4.0f, a);
  }
  bt_fio(r, 12.0f, f, a);
  bt_fim(ant);
}
// Uma resenha: quem escreveu, duas linhas, as estrelas. A que conta a historia sai tarjada.
static void cbVitFala(int i, GfxRect c, float f, float cam, float a) {
  GfxRect r = { c.x, c.y + 3.0f, c.w, c.h - 6.0f }, o;
  const char *q = extras_comentario_usuario(i);
  int nt = extras_comentario_nota(i), spoiler = extras_comentario_spoiler(0, i);
  float k = anim_clamp(f, 0, 1), tx = c.x + 76.0f, x = tx, cor[3], vazia[4];
  char d[48], lin[200], ini[8] = "?";
  BtAntes ant = bt_fundo(r, 16.0f, cam, f, BT_LINHA, a);
  cbLiEsc = f;
  o = (GfxRect){ c.x + 16.0f, r.y + 14.0f, 44.0f, 44.0f };
  cbLiCor(k, cbLfNivel(nt * 10), cor);
  gfx_cor(o, 0.5f, cor[0], cor[1], cor[2], anim_mistura(0.26f, 1.0f, k) * a);
  if (spoiler) gfx_icone((GfxRect){ o.x + 12.0f, o.y + 12.0f, 20.0f, 20.0f }, "aj_eye-off", 1, 1, 1, 0.8f * a);
  else {
    if (q && q[0]) { int n = 1; while (n < 4 && ((unsigned char)q[n] & 0xC0) == 0x80) n++; memcpy(ini, q, (size_t)n); ini[n] = 0;
      if (n == 1 && ini[0] >= 'a' && ini[0] <= 'z') ini[0] -= 32; }
    cbTexto(TXT_CB_22B, ini, NV_C_GLASS_FG, o.x + 22.0f - cbTextoLarg(TXT_CB_22B, ini) * 0.5f, o.y + 9.0f, a);
  }
  if (spoiler) {
    float v = anim_mistura(1.0f, 0.08f, k);
    gfx_cor((GfxRect){ tx, r.y + 20.0f, 520.0f, 13.0f }, 0.5f, v, v, v, 0.17f * a);
    gfx_cor((GfxRect){ tx, r.y + 42.0f, 330.0f, 13.0f }, 0.5f, v, v, v, 0.11f * a);
  } else {
    FOCO_PASSOS(q2, k) {   // a tinta vira junto com a linha
      cbReEscura = q2; cbReTrecho(i, tx, r.y + 9.0f, TXT_CB_22M, c.x + c.w - 24.0f - tx, 28.0f, 0.0f, 2, focoPassoA(q2, k) * a); cbReEscura = 0;
    }
  }
  if (nt > 0) {
    cbLiCor(k, cbLfNivel(nt * 10), cor);
    vazia[0] = vazia[1] = vazia[2] = anim_mistura(1.0f, 0.08f, k); vazia[3] = 0.18f;
    cbLfEstrelas(x, r.y + r.h - 24.0f, 14.0f, (float)nt, cor, vazia, a);
    x += 5.0f * 17.0f + 14.0f;
  }
  cbDataCurta(extras_comentario_data(0, i), d, sizeof d);
  snprintf(lin, sizeof lin, "%s%s%s%s%s", spoiler ? i18n("Contém spoiler") : "", spoiler ? "  \xc2\xb7  " : "",
           q && q[0] ? q : "Trakt", d[0] ? "  \xc2\xb7  " : "", d);
  cbLiTexto(TXT_CB_19M, lin, x, r.y + r.h - 29.0f, c.x + c.w - 20.0f - x, anim_mistura(0.58f, 0.72f, k), a);
  cbLiEsc = 0.0f;
  bt_fim(ant);
}
// Os vizinhos da fileira atravessam o recorte da folha. As duas pontas
// se dissolvem nas imagens normais para preservar o foco e suas legendas.
static void cbVitVoos(int q, float topo, float fundo, float a) {
  if (anim_politica_reduzida || ajustes_animacoes_reduzidas() ||
      (q != CB_FO_EPI && q != CB_FO_ELENCO && q != CB_FO_REL) ||
      (q == CB_FO_ELENCO && cbFoAba) || cbLiParado < 0.5f) return;
  float m = cbFo ? cbVitMola(cbVitT, 15, 0.90f) : cbFoE;
  if (m <= 0.001f || m >= 0.999f) return;
  CbLiGeo g = cbVitGeo(q);
  int cur = *cbFoCursor(q), n = cbFoN(q);
  float rol = cbLiRol;
  if (cbLiNova) {
    float altura = ((n + g.col - 1) / g.col) * g.ch + 6;
    rol = anim_clamp((cur / g.col)*g.ch - (fundo-topo)*0.35f, 0, fmaxf(0, altura-fundo+topo));
  }
  a *= anim_clamp(2.2f*cbFoE, 0, 1) * anim_clamp((1-m)*8, 0, 1);
  for (int i = cur - 1; i < n && i <= cur + 8; i++) {
    if (i < 0) continue;
    int d = i-cur;
    GfxRect de, ate = { g.x0 + (i%g.col)*g.cw, topo + (i/g.col)*g.ch - rol + 4, 162, q == CB_FO_REL ? 243 : 252 };
    float raio, op = 1;
    const char *url;
    if (q == CB_FO_EPI) {
      const CatEp *e = cbEp(i);
      if (abs(d) != 1 || !e || !e->thumb[0] || epOculto(e)) continue;
      float grande;
      cbEpSlot((float)d, &de, &op, &grande);
      ate = (GfxRect){ ate.x+16, ate.y+9, 134, 76 };
      url = cbUrlTam(e->thumb, "w300"); raio = 10;
    } else {
      const CbFila *fila = q == CB_FO_REL ? &CB_F_REL : &CB_F_ELENCO;
      if (d < 0 || (!d && q == CB_FO_ELENCO)) continue;
      de = d ? fila->s : fila->g;
      if (d) de.x += (d-1)*fila->passo;
      if (de.x >= CB_XD(1800.0f)) continue;
      CbItem item = {0};
      if (q == CB_FO_REL) cbRelItem(i, &item); else cbElItem(i, &item);
      url = item.url; raio = q == CB_FO_REL ? 12 : 16;
    }
    if (!url || !url[0] || ate.y < topo || ate.y >= fundo) continue;
    GfxRect r = { anim_mistura(de.x,ate.x,m), anim_mistura(de.y,ate.y,m),
                  anim_mistura(de.w,ate.w,m), anim_mistura(de.h,ate.h,m) };
    cbRetrato(url, r, anim_mistura(20,raio,m), a * anim_mistura(op,1,m));
  }
}
static void cbVitTudo(int q, float topo, float fundo, float a) {
  static char dono, dCam;
  CbLiGeo g = cbVitGeo(q);
  int n = cbFoN(q), cur = *cbFoCursor(q), i, passo, lin, total;
  float vista = fundo - topo;
  GfxRecorteAnt cr;
  if (n < 1) return;
  lin = (n + g.col - 1) / g.col;
  total = q == CB_FO_ELENCO && ehSerie() ? cbLfTotalEps() : 0;
  cbLiRolar((float)(cur / g.col) * g.ch, (float)(cur / g.col + 1) * g.ch, vista, (float)lin * g.ch + 6.0f, g.col > 1 ? g.ch * 0.3f : g.ch * 0.8f);
  cr = gfx_recorte_dentro(CB_VIT_X, topo - (g.col > 1 ? 10.0f : 2.0f), CB_VIT_W, fundo - topo + 10.0f);
  // Os vizinhos abrem espaco para quem subiu: 8 px na fileira, 3 entre linhas.
  struct { int i; float x; } ab[6];
  int nab = 0;
  for (i = 0; i < n && !anim_politica_reduzida; i++) {
    float f = foco_vivo(&dono, q * 1000 + i, cbFo && cbFoZona == FO_LINHAS && i == cur), x = bt_mola(f)->x;
    if (fabsf(x) > 0.002f && nab < 6) { ab[nab].i = i; ab[nab++].x = x; }
  }
  for (passo = 0; passo < 2; passo++) for (i = 0; i < n; i++) {   // o em foco por cima: a luz cai nos vizinhos
    GfxRect c = { g.x0 + g.cw * (float)(i % g.col), topo + (float)(i / g.col) * g.ch - cbLiRol, g.cw, g.ch };
    float cam, f, e, al;
    int j;
    if ((i == cur) != passo) continue;
    cam = foco_vivo(&dCam, q * 1000 + i, i == cur && cbFoZona != FO_LINHAS);
    f = foco_vivo(&dono, q * 1000 + i, cbFo && cbFoZona == FO_LINHAS && i == cur);
    for (j = 0; j < nab; j++) if (ab[j].i != i) {
      if (g.col == 1) c.y += (i > ab[j].i ? 3.0f : -3.0f) * ab[j].x;
      else if (ab[j].i / g.col == i / g.col) c.x += (i > ab[j].i ? 6.0f : -6.0f) * ab[j].x;
    }
    if (c.y > fundo || c.y + c.h < topo - 10.0f) continue;
    e = cbFoCasc(i % g.col + (int)((c.y - topo) / g.ch) * (g.col > 1 ? 2 : 1));
    al = a * e * anim_clamp((fundo - c.y) / fminf(c.h, 110.0f), 0, 1) * (c.y < topo - 2.0f ? anim_clamp((c.y + c.h - topo) / c.h, 0, 1) : 1.0f);
    c.y += 16.0f * (1.0f - e);
    if (al <= 0.002f) continue;
    if (q == CB_FO_EPI) cbVitEp(i, c, f, cam, al);
    else if (q == CB_FO_ELENCO) cbVitPessoa(i, c, f, total, al);
    else if (q == CB_FO_TRAIL) cbVitTela(i, c, f, cam, al);
    else if (q == CB_FO_REL) cbVitCartaz(i, c, f, al);
    else if (q == CB_FO_RESEN) cbVitFala(i, c, f, cam, al);
  }
  gfx_recorte_voltar(cr);
  if ((float)lin * g.ch > vista + 8.0f) {   // onde se esta na lista
    float tot = (float)lin * g.ch, h = fmaxf(48.0f, vista * vista / tot), y = topo + (vista - h) * anim_clamp(cbLiRol / fmaxf(1.0f, tot + 6.0f - vista), 0, 1);
    gfx_cor((GfxRect){ CB_VIT_X + CB_VIT_W - 17.0f, y, 4.0f, h }, 2.0f / h, 1, 1, 1, 0.24f * a * cbFoCasc(2));
  }
}

// ---- os blocos do alto da folha -------------------------------------------------
static void cbLiDivisor(float y, float a) { gfx_cor((GfxRect){ CB_VIT_TX, y, 696.0f, 1.0f }, 0, 1, 1, 1, 0.09f * a); }
static void cbLiDireita(TxtEstilo est, const char *s, unsigned cor, float x, float y, float a) { cbTexto(est, s, cor, x - cbTextoLarg(est, s), y, a); }
static void cbLiCentro(TxtEstilo est, const char *s, unsigned cor, float x, float y, float a) { cbTexto(est, s, cor, x - cbTextoLarg(est, s) * 0.5f, y, a); }
// A nota de cada episodio da temporada: visto cheio, em foco branco, o que falta apagado.
static void cbLiGraficoEp(float a) {
  int i, n = epVisiveis(), mn = 100, mx = 0, vistos = 0, resta = 0;
  float c[3], pitch, w, base = CB_FO_Y + 282.0f;
  char l[96], t[40];
  if (!cbVitEpGrafico()) return;
  cbCorTom(0, &c[0], &c[1], &c[2]);
  for (i = 0; i < n; i++) {
    const CatEp *e = cbEp(i);
    int pct, visto;
    if (!e) continue;
    pct = cbEpPct(e); visto = cbEpVisto(e) && pct <= 0;
    if (visto) vistos++; else resta += minutosDe(e->duracao) * (100 - (pct > 0 ? pct : 0)) / 100;
    if (e->nota > 0) { if (e->nota < mn) mn = e->nota; if (e->nota > mx) mx = e->nota; }
  }
  mn -= 4; if (mx <= mn) mx = mn + 1;
  cbTexto(TXT_CB_22B, i18n("Nota do público por episódio"), NV_C_GLASS_FG, CB_VIT_TX, CB_FO_Y + 160.0f, a);
  l[0] = 0;
  if (vistos > 0) snprintf(l, sizeof l, i18n("%d vistos"), vistos);
  if (resta > 0) { char f[64]; cbDuracao(resta, t, sizeof t); snprintf(f, sizeof f, i18n("faltam %s"), t);
    snprintf(l + strlen(l), sizeof l - strlen(l), "%s%s", l[0] ? "  \xc2\xb7  " : "", f); }
  cbLiDireita(TXT_CB_19M, l, NV_C_GLASS_FG_66, CB_VIT_DIR, CB_FO_Y + 162.0f, a);
  pitch = 696.0f / (float)n; w = fminf(57.0f, fmaxf(4.0f, pitch - 7.0f));
  for (i = 0; i < n; i++) {
    const CatEp *e = cbEp(i);
    int sel = i == cbEpCol, visto = e && cbEpVisto(e) && cbEpPct(e) <= 0;
    float x = CB_VIT_TX + pitch * (float)i + (pitch - w) * 0.5f, h = e && e->nota > 0 ? 14.0f + (float)(e->nota - mn) / (float)(mx - mn) * 46.0f : 4.0f;
    h *= cbVitMola(cbVitT - 0.19f - 0.028f*i, 14, 0.82f);
    if (h < 0.1f) continue;
    GfxRect b = { x, base - h, w, h };
    float raio = fminf(8.0f, w * 0.3f) / h;
    if (!e) continue;
    if (sel) gfx_cor(b, raio, 1, 1, 1, a);
    else if (e->nota <= 0) gfx_cor(b, raio, 1, 1, 1, 0.12f * a);
    else gfx_cor(b, raio, c[0], c[1], c[2], (visto ? 1.0f : 0.28f) * a);
    if (e->nota > 0 && (pitch >= 40.0f || sel)) { badge_nota_texto(t, sizeof t, e->nota);
      cbLiCentro(TXT_CB_18S, t, sel ? NV_C_GLASS_FG : NV_C_GLASS_FG_62, x + w * 0.5f, base - h - 25.0f, a); }
    if (pitch >= 30.0f || sel) { snprintf(t, sizeof t, "%d", e->episodio);
      cbLiCentro(TXT_CB_18S, t, sel ? NV_C_GLASS_FG : NV_C_GLASS_FG_62, x + w * 0.5f, base + 6.0f, a); }
  }
  cbLiDivisor(CB_FO_Y + 318.0f, a);
}
// Os videos no calendario, com a estreia: o teaser, os trailers e o que veio depois.
static void cbLiLinhaTr(float a) {
  int i, n = extras_n_trailers(), lo = INT_MAX, hi = INT_MIN, pri = INT_MAX, prem = cbLfDia(extras_ficha_lancamento()), foco, pad;
  float c[3], y = CB_FO_Y + 200.0f;
  char l[96], d[48];
  if (!cbLiTrDatas()) return;
  cbCorTom(0, &c[0], &c[1], &c[2]);
  for (i = 0; i < n; i++) { int v = cbLfDia(extras_trailer_data(i)); if (v == INT_MIN) continue;
    if (v < lo) lo = v; if (v > hi) hi = v; if (v < pri) pri = v; }
  // Uma estreia anos antes dos videos (serie antiga) esmagaria o resto: fica de fora.
  if (prem != INT_MIN && (prem < lo - 400 || prem > hi + 400)) prem = INT_MIN;
  if (prem != INT_MIN) { if (prem < lo) lo = prem; if (prem > hi) hi = prem; }
  pad = (hi - lo) / 12 + 3; lo -= pad; hi += pad;
  #define CB_TRX(v) (CB_VIT_TX + 16.0f + (float)((v) - lo) / (float)(hi - lo) * 664.0f)
  cbTexto(TXT_CB_22B, i18n(prem != INT_MIN && pri < prem ? "Rumo à estreia" : "Quando saíram"), NV_C_GLASS_FG, CB_VIT_TX, CB_FO_Y + 90.0f, a);
  if (prem != INT_MIN && prem - pri > 1) { snprintf(l, sizeof l, i18n("%d dias de divulgação"), prem - pri);
    cbLiDireita(TXT_CB_19M, l, NV_C_GLASS_FG_66, CB_VIT_DIR, CB_FO_Y + 92.0f, a); }
  gfx_cor((GfxRect){ CB_VIT_TX + 16.0f, y - 2.0f, 664.0f, 4.0f }, 0.5f, 1, 1, 1, 0.14f * a);
  if (prem != INT_MIN && pri < prem) gfx_cor((GfxRect){ CB_TRX(pri), y - 2.0f, CB_TRX(prem) - CB_TRX(pri), 4.0f }, 0.5f, c[0], c[1], c[2], a);
  foco = cbTrFoco >= 0 && cbTrFoco < n ? cbLfDia(extras_trailer_data(cbTrFoco)) : INT_MIN;
  for (i = 0; i < n; i++) { int v = cbLfDia(extras_trailer_data(i)); if (v == INT_MIN) continue;
    gfx_cor((GfxRect){ CB_TRX(v) - 8.0f, y - 8.0f, 16.0f, 16.0f }, 0.5f, c[0], c[1], c[2], a); }
  if (prem != INT_MIN) {
    float x = CB_TRX(prem), w;
    cbDataCurta(extras_ficha_lancamento(), d, sizeof d);
    snprintf(l, sizeof l, i18n("Estreia %s"), d);
    w = cbTextoLarg(TXT_CB_18S, l) + 28.0f;
    { GfxRect p = { anim_clamp(x - w * 0.5f, CB_VIT_TX, CB_VIT_DIR - w), CB_FO_Y + 130.0f, w, 32.0f };
      gfx_cor(p, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), a);
      cbTexto(TXT_CB_18S, l, NV_C_HOME21_C_121316, p.x + 14.0f, p.y + 5.0f, a); }
    gfx_cor((GfxRect){ x - 1.5f, CB_FO_Y + 162.0f, 3.0f, y - CB_FO_Y - 148.0f }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), a);
  }
  if (foco != INT_MIN) {
    float x = CB_TRX(foco);
    gfx_cor((GfxRect){ x - 15.0f, y - 15.0f, 30.0f, 30.0f }, 0.5f, 1, 1, 1, 0.24f * a);
    gfx_cor((GfxRect){ x - 10.0f, y - 10.0f, 20.0f, 20.0f }, 0.5f, 1, 1, 1, a);
    cbDataCurta(extras_trailer_data(cbTrFoco), d, sizeof d);
    { float w = cbTextoLarg(TXT_CB_18S, d); cbTexto(TXT_CB_18S, d, NV_C_GLASS_FG, anim_clamp(x - w * 0.5f, CB_VIT_TX, CB_VIT_DIR - w), y + 18.0f, a); }
  }
  #undef CB_TRX
  cbLiDivisor(CB_FO_Y + 244.0f, a);
}
// O que o publico deu: a media entre os louros e quantas resenhas deram cada nota.
static void cbLiResumo(float a) {
  int i, n = extras_n_comentarios(), com = 0, soma = 0, sete = 0, q[11] = { 0 }, mx = 1, foco;
  float c[3], vazia[4] = { 1, 1, 1, 0.18f };
  char l[96];
  if (cbLiNotadas() < 2) return;
  for (i = 0; i < n; i++) { int v = extras_comentario_nota(i); if (v < 1 || v > 10) continue;
    com++; soma += v; if (v >= 7) sete++; if (++q[v] > mx) mx = q[v]; }
  if (com < 1) return;
  foco = cbReFoco >= 0 && cbReFoco < n ? extras_comentario_nota(cbReFoco) : 0;
  cbCorTom(0, &c[0], &c[1], &c[2]);
  { static const char *const LOURO[2] = { "louro_e", "louro_d" };
    for (i = 0; i < 2; i++) { const char *m = extras_caminho_marca_nome(LOURO[i]); GLuint t = m[0] ? tex_obter(m) : 0;
      if (t) { gfx_tex_aspect_atual = 0.0f; gfx_rect((GfxRect){ CB_VIT_TX + 4.0f + 152.0f * (float)i, CB_FO_Y + 100.0f, 80.0f, 140.0f }, t, GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, 0.92f * a); } } }
  badge_nota_texto(l, sizeof l, (soma * 10 + com / 2) / com);
  cbLiCentro(TXT_CB_52B, l, NV_C_GLASS_FG, CB_VIT_TX + 120.0f, CB_FO_Y + 122.0f, a);
  cbLfEstrelas(CB_VIT_TX + 120.0f - 46.0f, CB_FO_Y + 196.0f, 16.0f, (float)soma / (float)com, c, vazia, a);
  cbLiCentro(TXT_CB_19M, "Trakt", NV_C_GLASS_FG_66, CB_VIT_TX + 120.0f, CB_FO_Y + 226.0f, a);
  snprintf(l, sizeof l, i18n(sete == 1 ? "%d de %d deu 7 ou mais" : "%d de %d deram 7 ou mais"), sete, com);
  cbTexto(TXT_CB_22B, l, NV_C_GLASS_FG, CB_VIT_TX + 272.0f, CB_FO_Y + 96.0f, a);
  for (i = 1; i <= 10; i++) {
    float x = CB_VIT_TX + 272.0f + 43.0f * (float)(i - 1), h = q[i] ? 14.0f + 76.0f * (float)q[i] / (float)mx : 4.0f;
    GfxRect b = { x, CB_FO_Y + 228.0f - h, 30.0f, h };
    float tom[3];
    int sel = i == foco;
    cbCorTom(cbLfNivel(i * 10), &tom[0], &tom[1], &tom[2]);
    if (sel) gfx_cor(b, fminf(7.0f, h * 0.5f) / h, 1, 1, 1, a);
    else if (q[i]) gfx_cor(b, fminf(7.0f, h * 0.5f) / h, tom[0], tom[1], tom[2], a);
    else gfx_cor(b, 0.5f, 1, 1, 1, 0.12f * a);
    snprintf(l, sizeof l, "%d", i);
    cbLiCentro(TXT_CB_18S, l, sel ? NV_C_GLASS_FG : NV_C_GLASS_FG_62, x + 15.0f, CB_FO_Y + 235.0f, a);
  }
  cbLiDivisor(CB_FO_Y + 272.0f, a);
}
static float cbVitAltura(int q) {
  int n = cbFoN(q);
  return fminf(NV_TELA_H - ANC(80.0f) - CB_FO_Y, cbVitTopo(q) + cbVitGeo(q).ch * (float)((n + cbVitGeo(q).col - 1) / cbVitGeo(q).col) + 26.0f);
}
// Abas na largura da folha, como as do player. Com muitas temporadas, uma janela de 4.
static void cbLiAbas(float y, const char *const *rot, int n, int sel, FtvMola *m, int on, float a) {
  ftv_abas((GfxRect){ CB_VIT_TX, y, 696.0f, 52.0f }, rot, n, sel, m, on, cbDt, a);
}
static void cbVitCabeca(int q, float a) {
  static FtvMola mEp, mEl;
  static char nomes[4][48];
  const char *rot[EQ_N + 1];
  const CatItem *ci = cat_item(idx);
  const char *tit = q == CB_FO_EPI ? i18n(CB_NOME[CB_EPI]) : q == CB_FO_RESEN ? i18n(CB_NOME[CB_RESEN]) : q == CB_FO_ELENCO ? i18n("Elenco e equipe") : q == CB_FO_REL ? i18n("Mais como este") : q == CB_FO_TRAIL ? i18n("Trailers") : "";
  const char *nome = ci ? ci->titulo : "";
  char sub[200] = "", t[64];
  int i, n = 0, sel = 0, z = cbFo && cbFoZona == FO_CABECA;
  cbTexto(TXT_CB_32B, tit, NV_C_GLASS_FG, CB_VIT_TX, CB_FO_TY, a);
  if (q == CB_FO_EPI) { char s[48]; cbTemporadaNome(temporada, s, sizeof s); snprintf(t, sizeof t, i18n("%d episódios"), epVisiveis()); snprintf(sub, sizeof sub, "%s  \xc2\xb7  %s  \xc2\xb7  %s", nome, s, t); }
  else if (q == CB_FO_RESEN) { snprintf(t, sizeof t, i18n("%d resenhas do Trakt"), extras_n_comentarios()); snprintf(sub, sizeof sub, "%s  \xc2\xb7  %s", nome, t); }
  else if (q == CB_FO_REL) { char p[160]; snprintf(p, sizeof p, i18n("Parecidos com %s"), nome); snprintf(t, sizeof t, i18n("%d títulos"), cbRelN()); snprintf(sub, sizeof sub, "%s  \xc2\xb7  %s", p, t); }
  else if (q == CB_FO_TRAIL) { snprintf(t, sizeof t, i18n("%d vídeos"), extras_n_trailers()); snprintf(sub, sizeof sub, "%s  \xc2\xb7  %s  \xc2\xb7  YouTube", nome, t); }
  else snprintf(sub, sizeof sub, "%s", nome);
  { TxtLinha l = txt_linha_corta_bruta(TXT_CB_19M, sub, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 560.0f); txt_desenhar_alpha(l, CB_VIT_TX, CB_FO_Y + 52.0f, a * 0.62f); }
  if (q == CB_FO_EPI) {
    int nt = ci && ci->nTemporadas > 0 ? ci->nTemporadas : 1, de = temporada - 1;
    if (de > nt - 4) de = nt - 4;
    if (de < 0) de = 0;
    for (i = de; i < nt && n < 4; i++, n++) { cbTemporadaNome(i, nomes[n], sizeof nomes[n]); rot[n] = nomes[n]; if (i == temporada) sel = n; }
    cbLiAbas(CB_FO_Y + 92.0f, rot, n, sel, &mEp, z, a);
    cbLiGraficoEp(a);
  } else if (q == CB_FO_ELENCO) {
    for (i = 0; i <= EQ_N; i++) if (cbFoElN(i) > 0) { if (i == cbFoAba) sel = n; rot[n++] = i18n(CB_EQ_NOME[i]); }
    if (n) cbLiAbas(CB_FO_Y + 92.0f, rot, n, sel, &mEl, z, a);
  } else if (q == CB_FO_TRAIL) cbLiLinhaTr(a);
  else if (q == CB_FO_RESEN) cbLiResumo(a);
}
