// AJUSTES · RODADA 2: A VIAGEM ENTRE NIVEIS.
// Entre a raiz e o primeiro nivel (r2GeoRaiz):
//   Ajustes 400 -> trilho 88 | cartoes 640 -> lista 372 | (vao) -> coluna nova | inspetor
// Entre um menu e um grupo dele:
//   trilho | a lista antiga fecha | a coluna do meio desliza para o lugar dela | (vao) -> nova
// A coluna nova ocupa sempre o que sobra entre a vizinha e o inspetor: nada se
// cruza, nada aparece do nada. O texto ja nasce na largura final e a coluna o corta.
static GfxRect r2MistR(GfxRect a, GfxRect b, float p) {
  return (GfxRect){ anim_mistura(a.x, b.x, p), anim_mistura(a.y, b.y, p), anim_mistura(a.w, b.w, p), anim_mistura(a.h, b.h, p) };
}
static float r2TrechoA(float p, float de, float ate) { return pgSuave((p - de) / (ate - de)); }
static float r2IlhaA(GfxRect r) { return triClamp((r.w - 84.0f) / 120.0f, 0, 1); }   // estreita demais para ser uma ilha
static void r2IlhaViva(GfxRect r, float a) { if (a > 0.01f && r.w > 84.0f) ajIlha(r, NV_R_ISLAND, a, 0); }
// O emblema e o mesmo objeto no cartao (96 x 60) e na linha (48 x 30).
static void r2EmblemasViajam(GfxRect m, float p) {
  int i, k = 0, n = 0;
  float passo = 82.0f;
  for (i = secIni[secAtual] + 1; i < secFim(secAtual); i++) if (triMostrar(i) && visivel(i)) n++;
  if (n * passo > m.h - 132.0f) passo = (m.h - 132.0f) / (float)n;
  for (i = secIni[secAtual] + 1; i < secFim(secAtual); i++) {
    float yc, w = anim_mistura(96.0f, 48.0f, p);
    if (!triMostrar(i) || !visivel(i)) continue;
    yc = m.y + anim_mistura(122.0f + passo * (float)k + (passo - 8.0f) * 0.5f, R2_LN_INI + R2_LN_PASSO * (float)k + R2_LN_H * 0.5f, p); k++;
    if (r2Menu(i)) emDesenhar(emDoItem(i), (GfxRect){ m.x + 32.0f, yc - w * 0.3125f, w, w * 0.625f }, anim_mistura(13.0f, 7.0f, p), 1);
  }
}
static void r2Viagem(int n, float g0) {
  float p = r2Geo, vao = triPx(R2_VAO), gt = gfx_opacidade_grupo;
  int desce = r2GeoAlvo > 0.5f, ultimo = ajPalcoSemFundo;
  R2Est hi = desce ? (R2Est){ n, triPai, triSubmenu, focoItem, secAtual, triSecFoco, 0 } : r2Hi;
  GfxRect lo[4], hc[4], s, m, b, in, o = { 0 };
  GfxRecorteAnt ra;
  R2Menu mn;
  float am, ab;
  r2Colunas(r2GeoRaiz ? 0 : 1, lo);
  r2Colunas(1, hc);
  psEspalhar(&hc[2], &hc[3]);
  s = r2GeoRaiz ? r2MistR(lo[0], hc[0], p) : hc[0];
  m = r2MistR(lo[2], hc[1], p);              // a coluna que muda de lugar
  in = r2GeoRaiz ? r2MistR(lo[3], hc[3], p) : hc[3];
  b = hc[2]; b.x = m.x + m.w + vao; b.w = in.x - vao - b.x;
  if (!r2GeoRaiz) { o = hc[1]; o.w = m.x - vao - o.x; }
  ajFundo();
  ajIlha(s, NV_R_ISLAND, 1, 0);
  if (!r2GeoRaiz) r2IlhaViva(o, r2IlhaA(o));
  ajIlha(m, NV_R_ISLAND, 1, 0);
  r2IlhaViva(b, r2IlhaA(b));
  r2IlhaViva(in, r2IlhaA(in));
  ajPalcoSemFundo = 1;
  gfx_opacidade_grupo = g0;
  // O topo: os botoes da raiz dao lugar ao caminho.
  if (r2GeoRaiz) {
    float ba = 1 - r2TrechoA(p, 0, 0.4f), ca = r2TrechoA(p, 0.35f, 0.9f);
    if (ba > 0.004f) r2Botoes(ba);
    if (ca > 0.004f) { mn = r2Abrir(hi.pai, hi.sub); r2Caminho(ca); r2Fechar(mn); }
  } else r2Caminho(1);
  ra = gfx_recorte_dentro(s.x, s.y, s.w, s.h);
  if (r2GeoRaiz) r2SecoesEm(s, 0, 1 - r2TrechoA(p, 0, 0.45f), lo[0].w); else r2Secoes(s, 1);
  gfx_recorte_voltar(ra);
  // A lista antiga fecha contra o trilho.
  if (!r2GeoRaiz && o.w > 60.0f) {
    float oa = 1 - r2TrechoA(p, 0, 0.6f);
    ra = gfx_recorte_dentro(o.x, o.y, o.w, o.h);
    if (oa > 0.004f) r2Lista((GfxRect){ o.x - 48.0f * p, o.y, hc[1].w, o.h }, -1, -1, desce ? R2_CAMINHO : R2_VIVA, hi.pai, oa);
    gfx_recorte_voltar(ra);
  }
  // A coluna que viaja.
  ra = gfx_recorte_dentro(m.x, m.y, m.w, m.h);
  if (r2GeoRaiz) {
    float ca = 1 - r2TrechoA(p, 0.05f, 0.5f);
    r2MorfK = 1 - p;
    if (hi.pai < 0) { r2SemEmblema = 1; r2MorfX = 52.0f * (1 - p); }
    if (ca > 0.004f) r2Submenus((GfxRect){ m.x, m.y, lo[2].w, m.h }, ca);
    am = r2TrechoA(p, 0.18f, 0.62f);
  } else am = anim_mistura(R2_ESPERA, 1.0f, p);
  if (am > 0.004f) {
    GfxRect q = { m.x, m.y, r2GeoRaiz ? hc[1].w : m.w, m.h };
    if (desce && hi.nivel < 3) r2Lista(q, hi.pai, -1, R2_VIVA, -1, am);
    else r2Lista(q, hi.pai, -1, R2_CAMINHO, hi.nivel == 3 ? hi.sub : hi.foco, am);
  }
  r2MorfK = r2MorfX = 0;
  if (r2SemEmblema) { mn = r2Abrir(-1, -1); r2SemEmblema = 0; r2EmblemasViajam(m, p); r2Fechar(mn); }
  gfx_recorte_voltar(ra);
  // A coluna que nasce no vao, com as linhas em cascata.
  ab = r2TrechoA(p, 0.2f, 0.7f);
  if (b.w > 40.0f && ab > 0.004f && psL > 0.5f) {
    GfxRect q = { b.x, b.y, hc[2].w, b.h };
    ra = gfx_recorte_dentro(b.x, b.y, b.w, b.h);
    psDesenhar(q, r2Viva, ab);
    gfx_recorte_voltar(ra);
  } else if (b.w > 40.0f && ab > 0.004f) {
    GfxRect q = { b.x, b.y, hc[2].w, b.h };
    ra = gfx_recorte_dentro(b.x, b.y, b.w, b.h);
    r2CascE = r2Casc; r2CascDy = NV_MV_ENTRA_Y;   // o relogio da cascata segue depois que a coluna para
    if (hi.nivel == 3) r2Lista(q, hi.pai, hi.sub, desce ? R2_VIVA : R2_PREVIA, -1, ab);
    else if (TELA[hi.foco].tipo == IT_SUB) r2Lista(q, hi.foco, -1, R2_PREVIA, -1, ab);
    else if (TELA[hi.foco].tipo == IT_ROT) r2Lista(q, hi.pai, hi.foco, R2_PREVIA, -1, ab);
    r2CascE = 1; r2CascDy = 0;
    gfx_recorte_voltar(ra);
  }
  if (in.w > 40.0f) {
  if (r2GeoRaiz) r2ComoK = 1 - r2TrechoA(p, 0, 0.45f);
  if (psL <= 0) r2InspMorf = in;   // a previa acompanha a largura do inspetor
  ra = gfx_recorte_dentro(in.x, in.y, in.w, in.h);
  { GfxRect q = in; if (psL > 0) q.w = lo[3].w; r2Inspetor(q, n, g0, 1 - r2TrechoA(psL > 0 ? p : 0, 0, 0.5f)); }
  gfx_recorte_voltar(ra);
  }
  r2InspMorf = (GfxRect){ 0 }; r2ComoK = -1;
  ajPalcoSemFundo = ultimo;
  gfx_opacidade_grupo = gt;
}
