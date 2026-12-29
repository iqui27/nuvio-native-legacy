// OS GRAFISMOS DAS LISTAS (prancha "Listas · folha do app", 29/12). Incluido por
// cinemab.inc. Com a lista aberta, o lado esquerdo deixa de ser so o cartao: cada lista
// ganha o que e dela (numero e capitulos, leque de filmes, fundo do titulo, pelicula,
// aspas). Tudo com dado que o app ja tem; o que falta nao e desenhado.
static void cbCorTom(int nivel, float *r, float *g, float *b) {
  static const float K[3] = { 0.0f, 0.30f, 0.62f }, D[3] = { 1.0f, 0.93f, 0.84f };
  float c[3], y;
  ajustes_acento_marca(&c[0], &c[1], &c[2]);
  y = 0.299f * c[0] + 0.587f * c[1] + 0.114f * c[2];
  *r = (c[0] + (y - c[0]) * K[nivel]) * D[nivel];
  *g = (c[1] + (y - c[1]) * K[nivel]) * D[nivel];
  *b = (c[2] + (y - c[2]) * K[nivel]) * D[nivel];
}
static void cbDataCurta(const char *iso, char *dst, size_t n);
// 0 com a lista fechada, 1 com ela assentada: os mesmos tempos do resto do lado esquerdo.
// Curvas do estudo movimento-listas, em segundos desde a abertura.
static float cbVitMola(float t, float w, float z) {
  if (anim_politica_reduzida || ajustes_animacoes_reduzidas() || t >= 1.2f) return 1.0f;
  if (t <= 0.0f) return 0.0f;
  float v = sqrtf(1.0f - z*z), p = w*v*t;
  return 1.0f - expf(-z*w*t) * (cosf(p) + z/v*sinf(p));
}
static float cbVitCasc(float t) {
  if (anim_politica_reduzida || ajustes_animacoes_reduzidas() || t >= 1.0f) return 1.0f;
  return t <= 0.0f ? 0.0f : 1.0f - (1.0f + 15.0f*t)*expf(-15.0f*t);
}
static float cbLfA(void) { return anim_clamp(2.2f * cbFoE - 1.2f, 0, 1); }
static float cbLfFechada(void) { return anim_clamp(1.0f - 2.2f * cbFoE, 0, 1); }
static unsigned cbLfRgba(int nivel) {
  float c[3];
  cbCorTom(nivel, &c[0], &c[1], &c[2]);
  return (unsigned)(anim_clamp(c[0], 0, 1) * 255.0f) << 24 | (unsigned)(anim_clamp(c[1], 0, 1) * 255.0f) << 16 |
         (unsigned)(anim_clamp(c[2], 0, 1) * 255.0f) << 8 | 0xFFu;
}
// Cinco estrelas para uma nota 0..10, com meia estrela.
static void cbLfEstrelas(float x, float y, float s, float nota, const float *c, const float *vazia, float a) {
  int i;
  if (a <= 0.002f) return;
  for (i = 0; i < 5; i++) {
    GfxRect r = { x + (float)i * (s + 3.0f), y, s, s };
    float v = nota * 0.5f - (float)i;
    gfx_icone(r, "pl_star-f", vazia[0], vazia[1], vazia[2], vazia[3] * a);
    if (v >= 0.75f) gfx_icone(r, "pl_star-f", c[0], c[1], c[2], a);
    else if (v >= 0.25f) {
      GfxRecorteAnt cr = gfx_recorte_dentro(r.x, r.y, r.w * 0.5f, r.h);
      gfx_icone(r, "pl_star-f", c[0], c[1], c[2], a);
      gfx_recorte_voltar(cr);
    }
  }
}
// Dias desde 1970 de "AAAA-MM-DD"; INT_MIN sem data.
static int cbLfDia(const char *iso) {
  int y = 0, m = 0, d = 0, era, yoe, doy, doe;
  if (!iso || sscanf(iso, "%d-%d-%d", &y, &m, &d) != 3 || y < 1900 || m < 1 || m > 12 || d < 1 || d > 31) return INT_MIN;
  y -= m <= 2;
  era = y / 400; yoe = y - era * 400;
  doy = (153 * (m > 2 ? m - 3 : m + 9) + 2) / 5 + d - 1;
  doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + doe - 719468;
}

// ---- Episodios --------------------------------------------------------------
// O numero grande, saindo de tras do cartao (o cartao e desenhado depois).
static void cbLfEpNumero(int num, float a) {
  char s[12];
  if (a <= 0.002f || num <= 0) return;
  snprintf(s, sizeof s, "%d", num);
  float m = cbVitMola(cbVitT - 0.30f, 12, 0.72f);
  cbTexto(TXT_CB_200B, s, cbLfRgba(0), 108.0f, 545.0f + 110*(1-m), a * fminf(1, 2*m));
}
// O pe do cartao em capitulos, quando o episodio ja tocou aqui e o arquivo os traz.
// ---- Elenco -----------------------------------------------------------------
// Episodios da serie (temporadas numeradas); ao menos o maximo do elenco.
static int cbLfTotalEps(void) {
  int temps[64], neps[64], i, t = 0, n = cat_temporadas_snapshot(idx, temps, 64, neps, NULL);
  const CatItem *ci = cat_item(idx);
  for (i = 0; i < n && i < 64; i++) if (temps[i] > 0) t += neps[i];
  for (i = 0; ci && i < ci->nElenco; i++) { int e = extras_elenco_eps(ci->elenco[i].tmdb, ci->elenco[i].nome); if (e > t) t = e; }
  return t;
}
// Em quantos episodios a pessoa esta. A contagem nao diz quais: a barra e uma so.
static void cbLfPresenca(float x, float y, int eps, int total, float a) {
  float c[3];
  if (eps <= 0 || total < eps || a <= 0.002f) return;
  cbCorTom(0, &c[0], &c[1], &c[2]);
  gfx_cor((GfxRect){ x, y, 430.0f, 8.0f }, 0.5f, 1, 1, 1, 0.22f * a);
  gfx_cor((GfxRect){ x, y, fmaxf(8.0f, 430.0f * (float)eps / (float)total), 8.0f }, 0.5f, c[0], c[1], c[2], a);
}
// "Tambem em": um leque com outros trabalhos de quem esta em foco. So depois do foco parar.
static void cbLfLeque(long pessoa, const char *nome, const char *foto, float a) {
  static const float POS[5][3] = { { 522, 656, -11 }, { 924, 656, 11 }, { 622, 642, -5.5f }, { 824, 642, 5.5f }, { 723, 636, 0 } };
  static long quem;
  static int pediu;
  static float parado, entra;
  const CatItem *ci = cat_item(idx);
  const char *url[5];
  int i, j, n = 0;
  if (pessoa != quem || cbVitT <= cbDt) { pediu = 0; quem = pessoa; parado = entra = 0.0f; }
  parado += cbDt;
  if (pessoa <= 0 || a <= 0.002f || parado < 0.6f) return;
  if (!pediu) { pessoa_pedir(pessoa, nome, foto); pediu = 1; }
  if (!pessoa_pronta() || pessoa_id() != pessoa) return;
  for (i = 0; i < pessoa_n_creditos() && n < 5; i++) {
    const char *u = pessoa_credito_poster(i), *id = pessoa_credito_imdb(i), *t = pessoa_credito_titulo(i);
    if (!u || !u[0] || (ci && id && id[0] && !strcmp(id, ci->imdb)) || (ci && t && !strcmp(t, ci->titulo))) continue;
    for (j = 0; j < n; j++) if (!strcmp(url[j], u)) break;
    if (j == n) url[n++] = u;
  }
  if (n < 2) return;
  entra += cbDt;
  a *= cbVitCasc(entra);
  cbTexto(TXT_CB_19M, i18n("Também em"), NV_C_GLASS_FG, 464.0f, 500.0f, a);
  for (i = 0; i < 5; i++) {
    // Os de fora primeiro, o do meio por cima.
    int k = n >= 5 ? i : i + (5 - n);
    float cx, cy;
    GfxRect r;
    if (k >= 5) continue;
    float m = cbVitMola(entra - 0.035f*i, 13, 0.78f);
    if (m <= 0) continue;
    cx = anim_mistura(723, POS[k][0], m); cy = POS[k][1] + 26*(1-m);
    r = (GfxRect){ cx - 62.0f, cy - 93.0f, 124.0f, 186.0f };
    gfx_girar(POS[k][2] * 0.0174533f, cx, cy);
    gfx_sombra_caixa(r, 12.0f, 0.0f, 10.0f, 22.0f, movfoco_cor(0, 0, 0, 0.6f * a));
    cbRetrato(url[n - 1 - i < 0 ? 0 : n - 1 - i], r, 12.0f, a);
    gfx_sem_girar();
  }
}

// ---- Mais como este ---------------------------------------------------------
static const char *cbLfGenero(int id) {
  switch (id) {
    case 28: return "Ação"; case 12: return "Aventura"; case 16: return "Animação"; case 35: return "Comédia"; case 80: return "Crime";
    case 99: return "Documentário"; case 18: return "Drama"; case 10751: return "Família"; case 14: return "Fantasia"; case 36: return "História";
    case 27: return "Terror"; case 10402: return "Música"; case 9648: return "Mistério"; case 10749: return "Romance"; case 878: return "Ficção científica";
    case 53: return "Thriller"; case 10752: return "Guerra"; case 37: return "Faroeste"; case 10759: return "Action & Adventure";
    case 10765: return "Sci-Fi & Fantasy"; case 10768: return "War & Politics"; case 10762: return "Kids"; case 10764: return "Reality";
    default: return NULL;
  }
}
// O fundo do titulo em foco toma a cena. Troca so com o foco parado e a imagem pronta.
static void cbLfRelFundo(float a) {
  static char cur[512], ant[512];
  static int origem = -1;
  static float t = 1.0f;
  const char *u = extras_relacionado_fundo(cbRelFoco);
  GLuint tx, ta;
  if (a <= 0.002f) return;
  if (origem != idx || !u || !u[0] || tex_falhou(u)) { origem = idx; cur[0] = ant[0] = 0; }
  if (u && u[0] && strcmp(u, cur) && cbLiParado > 0.3f && !tex_falhou(u) && tex_obter_hero(u)) {
    snprintf(ant, sizeof ant, "%s", cur); snprintf(cur, sizeof cur, "%s", u); t = 0.0f;
  }
  t = cbRampa(t, 1.0f, cbDt, 320.0f);
  ta = ant[0] && t < 1.0f ? tex_obter_hero(ant) : 0;
  tx = cur[0] ? tex_obter_hero(cur) : 0;
  if (ta) gfx_arte_cover((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, ta, tex_aspecto(ant), 0.0f, 0, a);
  if (tx) gfx_arte_cover((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, tx, tex_aspecto(cur), 0.0f, 0, a * t);
}
static void cbLfAnelNota(float x, float y, int nota, int nivel, const char *rot, int forte, float a) {
  GfxRect r = { x, y, 96.0f, 96.0f };
  float c[3];
  char n[8];
  cbCorTom(nivel, &c[0], &c[1], &c[2]);
  gfx_anel(r, 0.5f, 8.0f, 1, 1, 1, 0.18f * a);
  gfx_arco(r, 8.0f, 0.0f, (float)nota / 100.0f * cbVitCasc((cbVitT - 0.55f)*0.55f), c[0], c[1], c[2], a);
  badge_nota_texto(n, sizeof n, nota);
  cbTexto(TXT_CB_28B, n, NV_C_GLASS_FG, x + 48.0f - cbTextoLarg(TXT_CB_28B, n) * 0.5f, y + 31.0f, a);
  cbTexto(TXT_CB_19M, rot, forte ? NV_C_GLASS_FG : NV_C_GLASS_FG_66, x + 48.0f - cbTextoLarg(TXT_CB_19M, rot) * 0.5f, y + 108.0f, a);
}
static int cbLfNivel(int nota) { return nota > 82 ? 0 : nota >= 70 ? 1 : 2; }   // a cor do titulo; so o tom muda
static void cbLfRelLado(int i, int n, float a) {
  static CbTxt v1, v2, v3;
  const CatItem *ci = cat_item(idx);
  const char *sin = extras_relacionado_sinopse(i), *an = extras_relacionado_ano(i);
  char l[200], meta[120] = "", pos[32];
  float x = 120.0f;
  int k, nota = extras_relacionado_nota(i), minha = extras_nota(EX_TMDB), comuns = 0;
  if (a <= 0.002f) return;
  snprintf(pos, sizeof pos, i18n("%d de %d"), i + 1, n);
  snprintf(l, sizeof l, "%s  \xc2\xb7  %s", i18n("Mais como este"), pos);
  cbTexto(TXT_CB_24M, l, NV_C_GLASS_FG_66, x, 540.0f, a);
  cbTextoVivo(&v1, TXT_CB_52B, extras_relacionado_titulo(i), NV_C_GLASS_FG, x, 578.0f, 660.0f, 0, a);
  if (an) snprintf(meta, sizeof meta, "%s", an);
  for (k = 0; k < 3; k++) { const char *g = cbLfGenero(extras_relacionado_genero(i, k));
    if (g) snprintf(meta + strlen(meta), sizeof meta - strlen(meta), "%s%s", meta[0] ? "  \xc2\xb7  " : "", i18n(g)); }
  cbTextoVivo(&v2, TXT_CB_22B, meta, NV_C_GLASS_FG, x, 650.0f, 660.0f, 0, a);
  if (sin[0]) txt_bloco_corta_bruto(TXT_CB_22R, sin, GFX_TOK_BYTES(NV_C_GLASS_FG_88), x, 688.0f, 660.0f, 31.0f, a * GFX_TOK_A(NV_C_GLASS_FG_88), 3);
  // O que os dois tem em comum: os generos deste que o titulo da pagina tambem tem.
  for (k = 0; k < 4 && ci; k++) {
    const char *g = cbLfGenero(extras_relacionado_genero(i, k));
    float w, c[3];
    if (!g || (!strstr(ci->genero, g) && !strstr(ci->genero, i18n(g)))) continue;
    w = cbTextoLarg(TXT_CB_19M, i18n(g)) + 62.0f;
    if (x + w > 790.0f) break;
    if (!comuns) { snprintf(l, sizeof l, i18n("Em comum com %s"), ci->titulo); cbTextoVivo(&v3, TXT_CB_19M, l, NV_C_GLASS_FG_66, 120.0f, 808.0f, 660.0f, 0, a); }
    comuns++;
    cbCorTom(0, &c[0], &c[1], &c[2]);
    gfx_cor((GfxRect){ x, 840.0f, w, 44.0f }, 0.5f, 0.02f, 0.024f, 0.04f, 0.62f * a);
    gfx_icone((GfxRect){ x + 18.0f, 852.0f, 20.0f, 20.0f }, "aj_check", c[0], c[1], c[2], a);
    cbTexto(TXT_CB_19M, i18n(g), NV_C_GLASS_FG, x + 46.0f, 850.0f, a);
    x += w + 10.0f;
  }
  if (nota > 0 && minha > 0) {
    cbTexto(TXT_CB_19M, i18n("Nota do TMDB"), NV_C_GLASS_FG_66, 848.0f, 808.0f, a);
    cbLfAnelNota(848.0f, 842.0f, nota, cbLfNivel(nota), i18n("Este"), 1, a);
    cbLfAnelNota(968.0f, 842.0f, minha, cbLfNivel(minha), ci ? ci->titulo : "", 0, a);
  }
}

// ---- Trailers ---------------------------------------------------------------
// A pelicula: tres quadros que o YouTube tira do proprio video.
static void cbLfPelicula(int i, float a) {
  const char *yt = extras_trailer_yt(i);
  float c[3];
  int k;
  if (a <= 0.002f || !yt || !yt[0]) return;
  gfx_sombra_caixa((GfxRect){ 120.0f, 716.0f, 906.0f, 188.0f }, 14.0f, 0.0f, 14.0f, 32.0f, movfoco_cor(0, 0, 0, 0.55f * a));
  gfx_cor((GfxRect){ 120.0f, 716.0f, 906.0f, 188.0f }, 14.0f / 188.0f, 0.02f, 0.022f, 0.032f, 0.95f * a);
  for (k = 0; k < 26; k++) {
    gfx_cor((GfxRect){ 134.0f + (float)k * 34.4f, 726.0f, 16.0f, 16.0f }, 0.25f, 1, 1, 1, 0.25f * a);
    gfx_cor((GfxRect){ 134.0f + (float)k * 34.4f, 878.0f, 16.0f, 16.0f }, 0.25f, 1, 1, 1, 0.25f * a);
  }
  for (k = 0; k < 3; k++) {
    char u[128];
    GfxRect r = { 134.0f + (float)k * 296.0f, 750.0f, 286.0f, 120.0f };
    snprintf(u, sizeof u, "https://img.youtube.com/vi/%s/hq%d.jpg", yt, k + 1);
    cbRetrato(u, r, 6.0f, a);
  }
  cbCorTom(0, &c[0], &c[1], &c[2]);
  gfx_cor((GfxRect){ 120.0f + 906.0f * 0.5f - 1.5f, 720.0f, 3.0f, 180.0f }, 0.5f, c[0], c[1], c[2], a);
}

// ---- Resenhas ---------------------------------------------------------------
static void cbLfAspas(float y, float a) {
  if (a > 0.002f) cbTexto(TXT_CB_200B, "\xe2\x80\x9c", cbLfRgba(0), 114.0f, y, a);
}
