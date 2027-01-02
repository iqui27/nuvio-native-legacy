// UMA PESSOA DO ELENCO (Fluxo 11, 27/12/2026). Incluido por player_momentos_tv.inc: OK num rosto
// de Neste episodio abre quem interpreta e em que mais a pessoa esteve. Abrir um titulo ou o
// perfil sai do video, como nos relacionados do fim.
#define PTVP_MAX 12
static struct { int on, foco, n, idx[PTVP_MAX]; unsigned rev; NestePessoa p; FtvMola m[PTVP_MAX + 1]; float rol, vrol, troca; } pes1;
static struct { long tmdb; char nome[64], foto[200]; } pedPessoa;
int player_pediu_pessoa(long *id, const char **nome, const char **foto) {
  if (pedPessoa.tmdb <= 0) return 0;
  *id = pedPessoa.tmdb; *nome = pedPessoa.nome; *foto = pedPessoa.foto; pedPessoa.tmdb = 0;
  return 1;
}
static int pes1Pronta(void) { return pes1.p.tmdb > 0 && pessoa_id() == pes1.p.tmdb && pessoa_pronta(); }
// Os mais conhecidos primeiro, sem o titulo que esta tocando nem participacao como si mesmo.
static void pes1Montar(void) {
  const FmCredito *c = pessoa_creditos(); const CatItem *ct = item(); int n = pessoa_n_creditos();
  if (!pes1Pronta()) { pes1.n = 0; pes1.rev = 0; return; }
  if (pes1.rev == pessoa_revisao() + 1) return;
  pes1.rev = pessoa_revisao() + 1; pes1.n = 0;
  for (int i = 0; i < n; i++) {
    int k;
    if (c[i].ruido || !c[i].poster[0] || (ct && ct->tmdb > 0 && c[i].tmdb == ct->tmdb) || (ct && !strcasecmp(c[i].titulo, ct->titulo))) continue;
    for (k = pes1.n; k > 0 && c[pes1.idx[k - 1]].votos < c[i].votos; k--) if (k < PTVP_MAX) pes1.idx[k] = pes1.idx[k - 1];
    if (k < PTVP_MAX) { pes1.idx[k] = i; if (pes1.n < PTVP_MAX) pes1.n++; }
  }
}
static void pes1Abrir(const NestePessoa *p) {
  memset(&pes1, 0, sizeof pes1); pes1.p = *p; pes1.on = 1;
  if (p->tmdb > 0) pessoa_pedir(p->tmdb, p->nome, p->foto);
}
static void pes1Ok(void) {
  if (pes1.foco < pes1.n) {
    const FmCredito *c = pessoa_creditos() + pes1.idx[pes1.foco]; char ano[12] = "";
    if (c->ano > 0) snprintf(ano, sizeof ano, "%d", c->ano);
    desc_pedir_titulo_semente(c->imdb, c->imdb[0] ? 0 : c->tmdb, c->tv ? "series" : "movie", c->titulo, ano, c->poster);
    nesteAberto = 0; pes1.on = 0;
  } else if (pes1.p.tmdb > 0) {
    pedPessoa.tmdb = pes1.p.tmdb; snprintf(pedPessoa.nome, sizeof pedPessoa.nome, "%s", pes1.p.nome); snprintf(pedPessoa.foto, sizeof pedPessoa.foto, "%s", pes1.p.foto);
    nesteAberto = 0; pes1.on = 0;
  }
}
static int pes1Tecla(int k, int ok, int rep) {
  pes1Montar();
  if (k == SDLK_LEFT && pes1.foco > 0 && pes1.foco < pes1.n) pes1.foco--;
  else if (k == SDLK_RIGHT && pes1.foco + 1 < pes1.n) pes1.foco++;
  else if (k == SDLK_DOWN) pes1.foco = pes1.n;
  else if (k == SDLK_UP && pes1.foco == pes1.n && pes1.n) { pes1.foco = (int)(pes1.rol / 178.0f + .5f); if (pes1.foco >= pes1.n) pes1.foco = 0; }
  else if (ok && !rep) pes1Ok();
  return 1;
}
static float pes1Altura(void) { return pes1.p.tmdb <= 0 ? 12 + 188 + 24 : pes1Pronta() && !pes1.n ? 12 + 188 + 12 + 64 + 24 : 660.0f; }
static void pes1Focar(int i, int b) { (void)b; pes1.foco = i; }
static void pes1Ativar(int i, int b) { (void)b; pes1.foco = i; pes1Ok(); }
static void corpoPessoaTv(GfxRect c, float a, void *u) {
  float X = c.x + c.w - MTV_W, grupo = 0, alvo, e; GfxRect r = { X + 28, c.y + 12, 704, 188 }; int pt = nesteAberto && pes1.on && mtvAlvos(c, a); char b[120];
  (void)u; mtvPasso(); pes1Montar();
  if (pes1.foco > pes1.n) pes1.foco = pes1.n;
  pes1.troca = playerAnimReduzida() ? 1.0f : anim_mola(pes1.troca, 1.0f, mtv.dt, 13.0f); e = pes1.troca; a *= e;
  ftv_cartao(r, 24, 0, 0, a);
  { GfxRect f = { r.x + 14, r.y + 14, 128, 160 }; const char *foto = pes1.p.foto[0] ? pes1.p.foto : pes1Pronta() ? pessoa_foto() : ""; float x = r.x + 166;
    ftv_foto(f, 16, foto, a);
    ftv_texto(TXT_G22M, pes1.p.personagem[0] ? i18n("Interpretado por") : i18n("Elenco"), x, r.y + 36, 500, 0, 0, .66f, a);
    ftv_texto(TXT_PAPEL_DISPLAY, pes1.p.nome, x, r.y + 78, 510, 0, 0, 1, a);
    b[0] = 0;
    if (pes1Pronta()) { const char *n = pessoa_nascimento(), *m = pessoa_morte(); int an = atoi(n); if (an > 1800) { if (m && m[0]) snprintf(b, sizeof b, "%d \xe2\x80\x93 %d", an, atoi(m)); else snprintf(b, sizeof b, "%d", an); }
      if (pessoa_lugar()[0]) snprintf(b + strlen(b), sizeof b - strlen(b), "%s%.90s", b[0] ? "  \xc2\xb7  " : "", pessoa_lugar()); }
    ftv_texto(TXT_G22M, b[0] ? b : linhaEp, x, r.y + 122, 510, 0, 0, .66f, a); }
  if (pes1.p.tmdb <= 0) return;
  if (!pes1Pronta() || pes1.n) {
    float y = c.y + 270, k = playerAnimReduzida() ? .5f : .5f + .5f * sinf(SDL_GetTicks() / 420.0f);
    ftv_texto(TXT_G23B, i18n(pessoa_falhou() ? "Não foi possível carregar. Tente de novo mais tarde." : "Também em"), X + 36, c.y + 232, 680, 0, 0, 1, a);
    if (!pes1Pronta()) { if (!pessoa_falhou()) for (int i = 0; i < 4; i++) { gfx_cor((GfxRect){ X + 34 + i * 178, y + 6, 158, 237 }, 18.0f / 237, 1, 1, 1, a * (.05f + .05f * k) * (1 - .18f * i)); } }
    else {
      float max = pes1.n * 178.0f - 712.0f;
      alvo = pes1.rol;
      if (pes1.foco < pes1.n) { if (pes1.foco * 178.0f < alvo) alvo = pes1.foco * 178.0f; if (pes1.foco * 178.0f > alvo + 534) alvo = pes1.foco * 178.0f - 534; }
      if (alvo > max) alvo = max;
      if (alvo < 0) alvo = 0;
      alvo = roundf(alvo / 178.0f) * 178.0f;
      if (playerAnimReduzida()) { pes1.rol = alvo; pes1.vrol = 0; }
      else anim_mola_exata(&pes1.rol, &pes1.vrol, alvo, mtv.dt, 11.5f, 1.0f);
      for (int i = 0; i < pes1.n; i++) { ftv_foco(&pes1.m[i], i == pes1.foco, mtv.dt); if (pes1.m[i].x > grupo) grupo = pes1.m[i].x; }
      grupo = anim_clamp(grupo, 0, 1);
      { GfxRecorteAnt rec = gfx_recorte_dentro(c.x, y - 24, c.w, 300);
        for (int pass = 0; pass < 2; pass++) for (int i = 0; i < pes1.n; i++) {
          const FmCredito *q = pessoa_creditos() + pes1.idx[i]; float f = pes1.m[i].x, F = anim_clamp(f, 0, 1), s = 1 + .10f * f, x = X + 28 + i * 178.0f - pes1.rol, z = a * (1 - .30f * grupo * (1 - F)); GfxRect p = { x + 85 - 79 * s, y + 243 - 237 * s, 158 * s, 237 * s };
          if ((i == pes1.foco) != pass || x > c.x + c.w || x + 170 < c.x) continue;
          if (F > .01f) gfx_sombra_caixa(p, 18, 0, 16, 34, (unsigned)(.60f * F * a * 255));
          ftv_foto(p, 18, q->poster, z);
          ftv_texto((float)txt_largura(F > .5f ? TXT_G23B : TXT_G22M, q->titulo) > 170 ? TXT_G18M : F > .5f ? TXT_G23B : TXT_G22M, q->titulo, x + 85, y + 264 + 3 * f, 170, 2, 0, 1, z);
          if (pt) {
            float inicio = fmaxf(x, c.x), fim = fminf(x + 170, c.x + c.w);
            if (fim > inicio) ponteiro_alvo(inicio, y, fim - inicio, 286, pes1Focar, pes1Ativar, i, 0);
          }
        }
        gfx_recorte_voltar(rec); }
    }
  }
  { GfxRect q = { X + 28, c.y + c.h - 24 - 64, 704, 64 }; ftv_foco(&pes1.m[PTVP_MAX], pes1.foco >= pes1.n, mtv.dt);
    if (pt) ponteiro_alvo(q.x, q.y, q.w, q.h, pes1Focar, pes1Ativar, pes1.n, 0);
    mtvLinha(q, "aj_user", i18n("Ver perfil"), "", pes1.m[PTVP_MAX].x, a); }
}
