// Fluxo 07 · NOTAS DO FILME (piloto g7w1uz). Incluido por src/jornada.inc.
//
// Abre sobre a jornada quando o filme tem nota aprovada: o cartaz viaja do lugar
// dele ate a esquerda e o texto chega em cascata. Tres leituras na mesma tela:
// uma frase sem spoiler, o que olhar e ouvir, e quem fez a musica e a imagem.
// Sem dado, a linha nao existe.
#define NT_DY     ((Q_H - 1080.0f) * .5f)      // a composicao segue centrada na altura
#define NT_X      (CQ_X + 464.0f)
#define NT_COL    (540.0f + CQ_SOBRA(1728.0f) * .5f)
#define NT_X2     (NT_X + NT_COL + 100.0f)
static GfxRect nt_cartaz(void) { return (GfxRect){CQ_X + 15, 194 + NT_DY, 390, 585}; }

static void notas_abrir(void) { jorNotas = 1; foco = B_NTVER; }
static void notas_fechar(void) { jorNotas = 0; foco = B_FILME0 + jorAtual; }

static const NotaFicha *nt_ficha(CacaFilme *f) {
  return jor_filme(jorAtual, f) ? nota_filme_ficha(f->imdb) : NULL;
}

static int notas_montar(Item *it) {
  CacaFilme f;
  const NotaFicha *c = nt_ficha(&f);
  int n = 0;
  float y = 534 + NT_DY;
  poe(it, &n, B_NTVER, (GfxRect){NT_X, 392 + NT_DY, pn_botao_w(i18n("Assistir"), "aj_play"), JOR_PE_H});
  if (c && c->musica[0]) { poe(it, &n, B_NTMUS, (GfxRect){NT_X2 - 24, y, CQ_DIR - NT_X2 + 24, 84}); y += 92; }
  if (c && c->fotografia[0]) poe(it, &n, B_NTFOT, (GfxRect){NT_X2 - 24, y, CQ_DIR - NT_X2 + 24, 84});
  return n;
}

static void notas_mover(int dx, int dy) {
  Item it[MAX_ITENS];
  int n = notas_montar(it), k = 0;
  while (k < n && it[k].id != foco) k++;
  int d = dy ? dy : k ? (dx < 0 ? -k : 0) : dx;      // Direita desce ao primeiro nome; Esquerda volta ao botao
  if (k + d >= 0 && k + d < n) foco = it[k + d].id;
}

// O nome leva a busca de pessoas ja preenchida, para abrir a jornada dela.
static void notas_pessoa(const char *nome, int papel) {
  int de = foco;
  jorNotas = 0;
  busca_abrir(V_JDET);
  pesNotas = de;
  pesNotasFilme = jorAtual;
  for (int i = 0; i < 12; i++) pesPapel[i] = papel;
  foco = ultimaTecla = B_TECLA0;
  digitar(nome, -1);
}

static void notas_ok(void) {
  CacaFilme f;
  const NotaFicha *c = nt_ficha(&f);
  if (foco == B_NTMUS && c) notas_pessoa(c->musica, 2);
  else if (foco == B_NTFOT && c) notas_pessoa(c->fotografia, 3);
  else if (jor_filme(jorAtual, &f)) {
    pediuFilme = f;
    snprintf(pediuImdb, sizeof pediuImdb, "%s", f.imdb);
    pediuTitulo = 1;
  }
}

// Alfa e subida do item `i` da cascata, dentro da abertura `v` (0..1).
static float nt_chega(float v, int i, float *dy) {
  float u = f07_c01(v * 1.5f - i * .09f);
  *dy = NV_MV_ENTRA_Y * (1 - u);
  return u;
}

static float nt_bloco(const char *titulo, const char *s, float y, float v, int i, float a) {
  float dy, u = nt_chega(v, i, &dy), h;
  if (!s) return y;
  texto(PAPEL(BODY_L_STRONG), i18n(titulo), NT_X, y + dy, NT_COL, PRI, a * u);
  float esc = escala_texto();
  TXT_INI();
  h = txt_bloco_corta(PAPEL(BODY), s, T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, NT_X / esc, (y + 36 + dy) / esc, NT_COL / esc, 32,
                      a * u * .88f, 4) * esc;
  TXT_FIM();
  return y + 36 + (h < 32 ? 32 : h) + 26;
}

static void nt_pessoa(Item it, const char *papel, const char *nome, const char *nome2, const char *dica, float v, int i, float a) {
  float dy, u = nt_chega(v, i, &dy), f = qf(it.id);
  char s[128];
  GfxRect r = it.r;
  r.y += dy;
  pn_foco(r, PN_CARTAO_R, pn_luz(f) * a * u);
  Tinta t = pn_tinta(PRI, f), t2 = pn_tinta2(SEC, f);
  snprintf(s, sizeof s, "%s%s%s", nome, nome2[0] ? ", " : "", nome2);
  texto(PN_VALOR, papel, r.x + 24, r.y + 28, 176, t2, a * u);
  texto(PN_NOME, s, r.x + 206, r.y + 11, r.w - 264, t, a * u);
  texto(PN_APOIO, dica, r.x + 206, r.y + 47, r.w - 264, t2, a * u);
  gfx_icone((GfxRect){r.x + r.w - 46, r.y + 30, 24, 24}, "aj_chevron-right", GFX_TOK_RGB(t), a * u);
}

static void notas_desenhar(float v, float a) {
  CacaInfo ci = {0};
  CqEntrada e = {0};
  CacaFilme f;
  const NotaFicha *c = nt_ficha(&f);
  char s[200] = "", dur[32] = "";
  float dy, u;
  Item it[MAX_ITENS];
  if (v < .01f || !c) return;
  dados_jornada(&ci, &e);
  u = nt_chega(v, 0, &dy);
  texto(PAPEL(HERO), f.titulo, NT_X, 176 + NT_DY + dy, 1240, PRI, a * u);
  if (c->minutos) {
    if (c->minutos % 60) snprintf(dur, sizeof dur, "%d h %d min", c->minutos / 60, c->minutos % 60);
    else snprintf(dur, sizeof dur, "%d h", c->minutos / 60);
  }
  long ano = f.data / 10000;
  if (ano > 0) snprintf(s, sizeof s, "%ld", ano);
  if (c->direcao[0]) snprintf(s + strlen(s), sizeof s - strlen(s), "%s%s", s[0] ? " · " : "", c->direcao);
  if (dur[0]) snprintf(s + strlen(s), sizeof s - strlen(s), "%s%s", s[0] ? " · " : "", dur);
  u = nt_chega(v, 1, &dy);
  texto(PAPEL(SECTION), s, NT_X, 254 + NT_DY + dy, 1240, SEC, a * u);
  u = nt_chega(v, 2, &dy);
  const char *antes = nota_filme(f.imdb, NOTA_ANTES);
  if (antes) texto(PAPEL(BODY_L), antes, NT_X, 316 + NT_DY + dy, 1240, PRI, a * u);

  int n = notas_montar(it);
  u = nt_chega(v, 3, &dy);
  { GfxRect r = it[0].r;
    r.y += dy;
    pn_botao(r, i18n("Assistir"), "aj_play", qf(B_NTVER), a * u);
    jor_premio(&ci, e.nivel, &f, s, sizeof s);
    texto(PAPEL(BODY_L), s, r.x + r.w + 24, r.y + 14, 500, SEC, a * u); }

  float y = nt_bloco("Repare em", nota_filme(f.imdb, NOTA_OLHE), 534 + NT_DY, v, 4, a);
  y = nt_bloco("Ouça", nota_filme(f.imdb, NOTA_OUCA), y, v, 5, a);
  if (y < 880 + 2 * NT_DY) nt_bloco("Bom saber", nota_filme(f.imdb, NOTA_CURIOSIDADE), y, v, 6, a);
  for (int i = 1; i < n; i++) {
    if (it[i].id == B_NTMUS) nt_pessoa(it[i], i18n("Música"), c->musica, c->musica2, i18n("Ver outras trilhas"), v, 4 + i, a);
    else nt_pessoa(it[i], i18n("Fotografia"), c->fotografia, "", i18n("Ver outros filmes"), v, 4 + i, a);
  }
}
