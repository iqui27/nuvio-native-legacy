// Fluxo 07 · RESENHAS DO AMIGO (prancha MZDRo). Incluido por src/amigoperfil.c.
// Uma resenha por vez: o cartaz ao lado e o texto em tamanho de leitura.
// Baixo passa para a proxima, que ja aparece anunciada no pe.
static int arMinhaNota(const DiarioEntrada *e, void *ctx) {
  if (e->nota10) { *(int *)ctx = e->nota10; return 0; }
  return 1;
}

static const char *arFrase(int i, int *spoiler) {
  *spoiler = 0;
  if (i >= perf.nResenhas) {
    const SvEnviada *env = &perf.mandou[i - perf.nResenhas];
    return env->resposta;
  }
  const SvResenha *rv = &perf.resenhas[i];
  *spoiler = rv->spoiler && !apSpoilerVisivel[i];
  return *spoiler ? "" : rv->texto;
}

static void arUma(int i, float dy, float a) {
  ApItem it;
  char tit[256], meta[192], linha[320], frase[2048];
  int spoiler, atual = i == apRevSel;
  const float x = 590, w = 1180;
  if (a <= .004f) return;
  apDestaqueIndicacao(&it, i);
  apResenhaTexto(i, &it, tit, sizeof tit, meta, sizeof meta);
  apPoster((GfxRect){96, 220 + dy, 420, 630}, &it, 20, 0, a);
  pessoas_avatar((GfxRect){x, 226 + dy, 56, 56}, perf.a.avatar, perf.a.nome, apCorAmigo(socialvis_amigo_indice(pessoa)), NV_PE_FONTE(BODY_L), a);
  snprintf(linha, sizeof linha, "%s%s%s", perf.a.nome, meta[0] ? " · " : "", meta);
  apTexto(TXT_VOD_26M, linha, NV_C_GLASS_FG, x + 74, 254 + dy, w - 74, a);
  apTexto(TXT_VOD_26B, tit, NV_C_GLASS_FG_66, x, 326 + dy, w, a);

  const char *t = arFrase(i, &spoiler);
  float y = 362 + dy, h;
  if (spoiler) {
    apTexto(TXT_VOD_40B, i18n("Contém spoiler"), NV_C_GLASS_FG, x, y + 34, w, a);
    h = 70;
  } else if (t[0]) {
    snprintf(frase, sizeof frase, "“%s”", t);
    size_t n = strlen(frase);        // curta em corpo grande; longa em corpo de leitura
    TxtEstilo est = n < 150 ? TXT_VOD_52B : n < 420 ? TXT_VOD_32M : TXT_VOD_26M;
    float lh = n < 150 ? 66 : n < 420 ? 44 : 35;
    h = txt_bloco_bruto(est, frase, GFX_TOK_BYTES(NV_C_GLASS_FG), x, y, w, lh, a, n < 150 ? 4 : n < 420 ? 6 : 8);
  } else {
    apTexto(TXT_VOD_32M, i >= perf.nResenhas ? i18n("Recomendações") : i18n("Avaliou sem comentário escrito"), NV_C_GLASS_FG_66, x, y + 26, w, a);
    h = 52;
  }
  y = fmaxf(560 + dy, y + h + 34);

  int minha = 0;
  DiarioFiltro q;
  memset(&q, 0, sizeof q);
  q.id = it.imdb;
  diario_percorrer(0, &q, arMinhaNota, &minha);
  if (minha) {
    snprintf(linha, sizeof linha, i18n("Sua nota foi %d"), minha);
    apTexto(TXT_VOD_26M, linha, NV_C_GLASS_FG_88, x, y + 14, w, a);
  }
  y += 52;

  const int salvo = salvos_tem(it.imdb);
  struct { const char *rot, *ic; int f, c; } b[3];
  int nb = 0;
  if (spoiler) { b[nb].rot = i18n("Ler mesmo assim"); b[nb].ic = "aj_eye"; b[nb].f = AP_R_SPOILER; b[nb++].c = 0; }
  b[nb].rot = salvo ? i18n("Salvo") : i18n("Salvar para depois"); b[nb].ic = salvo ? "aj_check" : "aj_bookmark"; b[nb].f = AP_R_ACOES; b[nb++].c = 0;
  b[nb].rot = i18n("Assistir Juntos"); b[nb].ic = "aj_users"; b[nb].f = AP_R_ACOES; b[nb++].c = 1;
  float bx = x;
  for (int k = 0; k < nb; k++) {
    float f = atual ? apFocoRev[b[k].f][b[k].c] : 0;
    GfxRect r = {bx, y, pessoas_botao_largura(b[k].rot, b[k].ic, f), NV_PESSOAS_CONTROLE_H};
    pessoas_botao(r, b[k].rot, b[k].ic, f, a);
    if (atual && apVisao && !apSuspenso) apAlvo(r, b[k].f, b[k].c);
    bx += r.w + 14;
  }
  y += NV_PESSOAS_CONTROLE_H + 44;

  if (i + 1 < apTotalResenhas() && y < 960) {
    ApItem p;
    int sp;
    apDestaqueIndicacao(&p, i + 1);
    snprintf(linha, sizeof linha, i18n("A seguir: %s"), p.titulo);
    apTexto(NV_PE_FONTE(BODY_L_STRONG), linha, NV_C_GLASS_FG, x, y + 12, w, a);
    const char *u = arFrase(i + 1, &sp);
    if (u[0]) {
      snprintf(frase, sizeof frase, "“%s”", u);
      apTexto(NV_PE_FONTE(BODY_L), frase, NV_C_GLASS_FG_66, x, y + 48, w, a);
    }
  }
}

static void apReviews(float dx, float a) {
  static F07Cena cena;
  static int de, para;
  static NvMola troca;
  (void)dx;
  if (!apTotalResenhas()) {
    apTexto(TXT_VOD_52B, i18n("Nenhuma indicação recente"), NV_C_GLASS_FG, 96, 156, 1400, a);
    pessoas_botao((GfxRect){96, 230, pessoas_botao_largura(i18n("Voltar"), "aj_arrow-left", 1), NV_PESSOAS_CONTROLE_H}, i18n("Voltar"), "aj_arrow-left", apFocoRev[AP_R_VOLTAR][0], a);
    return;
  }
  if (para != apRevSel) {
    de = para; para = apRevSel;
    troca = nv_mola(0, NV_MV_CHEGAR);
    nv_mola_vai(&troca, 1, NV_MV_CHEGAR);
  }
  if (!troca.w) troca = nv_mola(1, NV_MV_CHEGAR);
  nv_mola_anda(&troca, anim_dt_quadro, anim_politica_reduzida || anim_dt_quadro <= 0);
  ApItem it;
  apDestaqueIndicacao(&it, para);
  f07_cena_desenhar(&cena, it.arte, 1.15f, anim_dt_quadro, a);
  float k = anim_clamp(troca.x, 0, 1), d = para > de ? 1.f : -1.f;
  if (k < 1 && de != para && de < apTotalResenhas()) arUma(de, -d * 40 * k, a * anim_clamp(1 - k * 2.2f, 0, 1));
  arUma(para, d * 60 * (1 - k), a * anim_clamp((k - .25f) / .75f, 0, 1));
}
