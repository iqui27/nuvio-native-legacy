// A SEMANA: as sete noites do Diario. Cada uma diz o que ficou em aberto e oferece o proximo
// passo; o fio liga a hora em que cada noite comecou, e a barra e o tempo assistido.
typedef struct { int tem, min, ini, acao, T, E; Tit t; char frase[160]; const char *bt, *ic; } Noite;   // ini: minutos desde a meia-noite
static struct { Noite d[7]; int f, n, total, antes, pico, melhor, base; char topo[200]; Mola w[7], y[7], o[7], ab[7], ap[7]; } E7;
enum { SA_ABRIR, SA_TOCAR };
static long long inicioDia(int atras) { time_t t = time(NULL); struct tm tm; localtime_r(&t, &tm); if (tm.tm_hour < 5) atras++; tm.tm_hour = 5; tm.tm_min = tm.tm_sec = 0; tm.tm_mday -= atras; tm.tm_isdst = -1; return (long long)mktime(&tm); }
static int seNoites(int pf) {
  static DiarioEntrada e[80]; int r = 0;
  for (int i = 1; i <= 6; i++) { const int n = diario_por_periodo(pf, inicioDia(i), inicioDia(i - 1), e, 80); int ok = 0; for (int k = 0; k < n; k++) ok |= !(e[k].flags & (DIARIO_F_IMPORTADO | DIARIO_F_DATA_APROX)); r += ok; }
  return r;
}
static void seMontar(int pf) {
  static DiarioEntrada e[80]; static ProgRegistro pr[64]; const int np = prog_ler(pr, 64); int falta = 0; char nomeFalta[160] = "";
  memset(&E7, 0, sizeof E7); E7.melhor = -1;
  for (int c = 0; c < 6; c++) {
    Noite *d = &E7.d[c]; const long long de = inicioDia(6 - c); const int n = diario_por_periodo(pf, de, de + 86400, e, 80); int maior = -1; long long cedo = 0;
    for (int i = 0; i < n; i++) {
      long long ini; int m;
      if (e[i].flags & (DIARIO_F_IMPORTADO | DIARIO_F_DATA_APROX)) continue;
      m = (e[i].seg > 0 ? e[i].seg : e[i].durSeg) / 60; if (m <= 0) m = e[i].tipo == DIARIO_SERIE ? 40 : 110;
      ini = e[i].quando - m * 60; if (!cedo || ini < cedo) cedo = ini; d->min += m;
      if (maior < 0 || e[i].quando >= e[maior].quando) maior = i;    // o ultimo da noite e o que a pessoa lembra
    }
    if (maior < 0) continue;
    { const DiarioEntrada *x = &e[maior]; DiarioTitulo dt; struct tm tm; time_t t = (time_t)cedo; int eps = 0, r = -1; localtime_r(&t, &tm);
      d->tem = 1; d->ini = tm.tm_hour * 60 + tm.tm_min; if (d->ini < 5 * 60) d->ini += 1440; deId(&d->t, x->id, x->tipo == DIARIO_SERIE); E7.n++; E7.total += d->min;
      for (int i = 0; i < n; i++) if (!strcmp(e[i].id, x->id)) eps++;
      for (int i = 0; i < np; i++) if (!strcmp(pr[i].contentId, x->id) && pr[i].durSeg > 60 && pr[i].posSeg > 60 && pr[i].posSeg < pr[i].durSeg * .9) { r = i; break; }
      if (r >= 0) { const int m = (int)((pr[r].durSeg - pr[r].posSeg) / 60) + 1; char ep[32] = ""; if (pr[r].episodio > 0) snprintf(ep, sizeof ep, i18n("T%d E%d"), pr[r].temporada, pr[r].episodio); if (ep[0]) snprintf(d->frase, sizeof d->frase, "%s · ", ep); { const size_t L = strlen(d->frase); snprintf(d->frase + L, sizeof d->frase - L, i18n("%d min restantes"), m); } d->bt = "Retomar"; d->ic = "aj_play"; d->acao = SA_TOCAR; d->T = pr[r].temporada; d->E = pr[r].episodio; if (!falta || m < falta) { falta = m; snprintf(nomeFalta, sizeof nomeFalta, "%s", d->t.nome); } }
      else if (x->tipo == DIARIO_SERIE) { snprintf(d->frase, sizeof d->frase, i18n(eps == 1 ? "%d episódio" : "%d episódios"), eps); SenseFato sf; if (sensefatos_de(pf, x->id, &sf)) { d->bt = "Próximo episódio"; d->ic = "aj_play"; d->acao = SA_TOCAR; d->T = sf.temporada; d->E = sf.episodio; } else { d->bt = "Detalhes"; d->ic = "aj_info"; } }
      else if (diario_titulo(pf, x->id, &dt) && dt.nota10 > 0) { snprintf(d->frase, sizeof d->frase, i18n("Você deu nota %d"), dt.nota10); d->bt = "Detalhes"; d->ic = "aj_info"; }
      else { snprintf(d->frase, sizeof d->frase, "%s", i18n("Você terminou. O que achou?")); d->bt = "Detalhes"; d->ic = "aj_star"; } }
    if (E7.melhor < 0 || d->min > E7.d[E7.melhor].min) E7.melhor = c;
  }
  { long long soma = 0; const int n = diario_por_periodo(pf, inicioDia(13), inicioDia(6), e, 80); for (int i = 0; i < n; i++) soma += e[i].seg > 0 ? e[i].seg : e[i].durSeg; E7.antes = (int)(soma / 60); }
  { int s = 0, k = 0; for (int c = 0; c < 6; c++) if (E7.d[c].tem) { s += E7.d[c].ini; k++; } E7.pico = k ? s / k : 21 * 60 + 30; }
  // Hoje: a primeira sugestao do Sense ainda nao vista.
  for (int f = 0; f < cat_n_fileiras() && !E7.d[6].tem; f++) { const CatFileira *q = cat_fileira(f); if (!q || !farol_fileira(q->chave)) continue;
    for (int i = 0; i < q->n; i++) { const CatItem *c = cat_item(q->ini + i); Noite *d = &E7.d[6]; if (!c || strcmp(c->tipo, "movie") || cat_visto(c) || !faroldica_permitido(c->imdb, c->tipo)) continue;
      time_t t = time(NULL); struct tm tm; char h[8]; localtime_r(&t, &tm); d->tem = 1; deItem(&d->t, c); d->min = d->t.min > 0 ? d->t.min : 110; d->ini = tm.tm_hour * 60 + tm.tm_min; if (d->ini < 300) d->ini += 1440; hora(h, sizeof h, (long long)t + d->min * 60); snprintf(d->frase, sizeof d->frase, i18n("Comece agora e termina às %s"), h); d->bt = "Reproduzir"; d->ic = "aj_play"; d->acao = SA_TOCAR; break; } }
  E7.base = 20 * 60; for (int c = 0; c < 7; c++) if (E7.d[c].tem && E7.d[c].ini / 60 * 60 < E7.base) E7.base = E7.d[c].ini / 60 * 60;
  if (falta && nomeFalta[0]) snprintf(E7.topo, sizeof E7.topo, i18n("Faltam %d min para acabar %s"), falta, nomeFalta); else snprintf(E7.topo, sizeof E7.topo, "%s", i18n("O que ficou em aberto, noite por noite"));
}
static int seAbrir(void) { seMontar(perfil()); if (E7.n < 2) return 0; E7.f = E7.d[6].tem ? 6 : 5; while (E7.f > 0 && !E7.d[E7.f].tem) E7.f--; for (int i = 0; i < 7; i++) { E7.w[i].x = 160; E7.y[i].x = 90; } return 1; }
static void seFoco(int l, int c) { (void)l; if (c >= 0 && c < 7 && E7.d[c].tem) E7.f = c; }
static void seAtiva(int l, int c) { const Noite *d; seFoco(l, c); d = &E7.d[E7.f]; pedir(d->t.imdb, d->t.tipo, d->t.nome, d->t.poster, d->T, d->E, d->acao == SA_TOCAR); }
static void seTecla(int t) { int i = E7.f; if (t == 'o') { seAtiva(0, i); return; } if (t != 'e' && t != 'd') return; do i += t == 'd' ? 1 : -1; while (i >= 0 && i < 7 && !E7.d[i].tem); if (i >= 0 && i < 7) E7.f = i; }
// O eixo tem cinco horas e comeca na hora cheia do dia que comecou mais cedo.
static float seY(int min) { return 262.0f + anim_clamp((float)(min - E7.base) / 300.0f, 0.0f, 1.12f) * 118.0f; }
static void seDesenhar(float a) {
  static const char *const DS[7] = { "Dom", "Seg", "Ter", "Qua", "Qui", "Sex", "Sáb" }; char b[80]; time_t ag = time(NULL); struct tm tm; int vaz = 0; float x = 120, px[7]; localtime_r(&ag, &tm); if (tm.tm_hour < 5) tm.tm_wday = (tm.tm_wday + 6) % 7;
  fundo(NULL, a); cabecalho(i18n("Sua semana"), E7.topo, a);
  { const char *v[3]; char t0[24], t1[8], t2[40], s0[60]; const int m = (E7.total - E7.antes); const Noite *mb = E7.melhor >= 0 ? &E7.d[E7.melhor] : NULL; duracao(t0, sizeof t0, E7.total); snprintf(t1, sizeof t1, "%02d:%02d", E7.pico / 60 % 24, E7.pico % 60); snprintf(t2, sizeof t2, "%s", i18n(DS[(tm.tm_wday + 1 + (mb ? E7.melhor : 0)) % 7]));
    (void)m; duracao(b, sizeof b, E7.antes); if (E7.antes > 0) snprintf(s0, sizeof s0, i18n("%s na semana anterior"), b); else snprintf(s0, sizeof s0, "%s", i18n("Esta semana")); v[0] = t0; v[1] = t1; v[2] = t2; const char *q[3] = { s0, i18n("quando você começa"), i18n("a noite mais longa") };
    for (int i = 0; i < 3; i++) { const float dx = 1800 - (float)(2 - i) * 270; tx(TXT_CB_32B, v[i], dx, 172, EM_DIR, 250, NV_C_GLASS_FG, a); tx(TXT_G18M, q[i], dx, 206, EM_DIR, 262, NV_C_GLASS_FG_66, a); } }
  for (int i = 0; i < 3; i++) { const int q = E7.base + i * 120; const float y = seY(q); snprintf(b, sizeof b, "%02d:00", q / 60 % 24); tx(TXT_G16B, b, 120, y, EM_ESQ, 60, NV_C_GLASS_FG_66, a); cor((GfxRect){ 180, y, 1620, 1 }, 0, NV_C_SENSE_BRANCO_14, a); }
  for (int i = 0; i < 7; i++) vaz += !E7.d[i].tem;
  const float r = (1680.0f - 72.0f - 620.0f - 56.0f * (float)vaz) / (float)(6 - vaz > 0 ? 6 - vaz : 1);
  for (int i = 0; i < 7; i++) {
    const Noite *d = &E7.d[i]; const int f = i == E7.f, on = P.t > (float)i * 0.055f || red(); const float w = ate(&E7.w[i], !d->tem ? 56.0f : f ? 620.0f : r, W0), y = 404 + ate(&E7.y[i], on ? 0.0f : 90.0f, 9), o = a * ate(&E7.o[i], on ? 1.0f : 0.0f, 9), ab = ate(&E7.ab[i], f ? 1.0f : 0.0f, 13), ap = ate(&E7.ap[i], f ? 0.0f : 0.42f, 13); const GfxRect q = { x, y, w, 500 }; GLuint t; float p; px[i] = x + w * .5f;
    if (o > 0.004f) {
      if (d->tem && arte(d->t.fundo, 890, &t, &p)) { const float pos[3] = { 0, .34f, .92f }; const unsigned c[3] = { NV_C_SENSE_NOITE_19, NV_C_SENSE_NOITE_04, NV_C_SENSE_NOITE_92 }; gfx_arte_cover_veu(q, t, p, 26, o, 0, 500, 3, pos, c); if (ap > .01f) cor(q, 26, NV_C_SENSE_NOITE, o * ap); } else cor(q, 26, NV_C_SENSE_BLOCO, o);
      if (!d->tem) gfx_icone((GfxRect){ x + w * .5f - 14, y + 236, 28, 28 }, "aj_moon", .8f, .8f, .8f, .6f * o);
      else { duracao(b, sizeof b, d->min); if (ab < .34f) tx(TXT_G18M, b, x + w * .5f, y + 464, EM_MEIO, w, NV_C_GLASS_FG_88, o * (1 - ab * 3));
        if (ab > .6f) { const float k = o * (ab - .6f) / .4f, s = (1 - ab) * 18; titulo(d->t.logo, d->t.nome, x + 34, y + 356 + s, 260, 64, k); tx(TXT_G23B, d->frase, x + 34, y + 384 + s, EM_ESQ, 550, NV_C_GLASS_FG, k); botao(d->ic, i18n(d->bt), x + 34, y + 412 + s, 58, 1, k, 0, i, seFoco, seAtiva); } }
      if (ab > .01f) gfx_sense_aro(q, 26, 3, o * ab); if (d->tem) ponteiro_alvo(x, y, w, 500, seFoco, seAtiva, 0, i);
      tx(TXT_G21S, i == 6 ? i18n("Hoje") : i18n(DS[(tm.tm_wday + 1 + i) % 7]), x + w * .5f, 930, EM_MEIO, 200, f ? NV_C_GLASS_FG : NV_C_GLASS_FG_66, o);
    }
    x += w + 12;
  }
  // O ritmo: um fio so, ligando os comecos. Anda junto com as colunas.
  { static float o[GFX_FIO_MAX * 2]; int n = 0, ant = -1, nT = 7 - vaz, k = 0; const float p = red() ? 1 : suave((P.t - .35f) / 1.0f); const int q = nT > 1 ? (GFX_FIO_MAX - 2) / (nT - 1) : 1;
    for (int i = 0; i < 7; i++) { const Noite *d = &E7.d[i]; if (!d->tem) continue; const int f = i == E7.f; const float y = seY(d->ini), z = lim((p * (float)(nT - 1) - (float)k + .35f) / .35f), h = fmaxf((seY(d->ini + d->min) - y) * z, 2), w = f ? 16 : 11; k++; if (z <= 0) continue; if (f) luz((GfxRect){ px[i] - w * .5f, y, w, h }, w * .5f, 0, a); else cor((GfxRect){ px[i] - w * .5f, y, w, h }, w * .5f, NV_C_SENSE_DURACAO, a); }
    for (int i = 0; i < 7; i++) if (E7.d[i].tem) { if (ant >= 0) { const float m = (px[ant] + px[i]) * .5f; cub(o, &n, px[ant], seY(E7.d[ant].ini), m, seY(E7.d[ant].ini), m, seY(E7.d[i].ini), px[i], seY(E7.d[i].ini), q > 28 ? 28 : q); } ant = i; }
    if (n > 1) gfx_sense_fio(o, n, 2.6f, 2.8f, p, p, p < 1 ? .9f : 0, a);
    k = 0; for (int i = 0; i < 7; i++) if (E7.d[i].tem) { const float z = i == E7.f ? 7 : 4.5f, y = seY(E7.d[i].ini); if (p * (float)(nT - 1) >= (float)k - .02f) cor((GfxRect){ px[i] - z, y - z, z * 2, z * 2 }, z, 0xFFFFFFFFu, a); k++; } }
}
