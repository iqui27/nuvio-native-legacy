// TODAS AS LEGENDAS E BUSCAR, NA TV (Fluxo 11, 28/12/2026). Incluido por legendasui.c. Uma lista
// so, por idioma: a linha em foco cresce e diz de onde vem e o arquivo; a que toca mostra a fala
// de agora. Escolher segue sendo escolher(); o que muda e so o desenho e as teclas.
enum { LTV_NADA = 0, LTV_TODAS, LTV_SEGUNDA, LTV_BUSCA, LTV_IDIOMAS };
enum { LT_CAB, LT_NENHUMA, LT_MANTER, LT_CAND, LT_QUEIMA, LT_QOFF, LT_TBASE };
typedef struct { int tipo, i, n, versao, emUso; } LtvLinha;
#define LTV_MAX (LEGUI_MAX_CAND * 2 + 24)
#define LTV_JAN 812.0f
static struct {
  int modo, foco, n, aba, nAba; char id[24]; LtvLinha l[LTV_MAX]; float f[LTV_MAX], v[LTV_MAX], rol, vrol; int novo;
  Uint32 t; FtvMola fa; char abas[3][16]; int pediu;
} ltv;
static int ltvLigada(void) { return ltv.modo && aberto && player_osd_novo() && layout_tv_ativo(); }
static float ltvFechada(int i) { return ltv.l[i].tipo == LT_CAB ? 48.0f : 60.0f; }
static float ltvAberta(int i) { return ltv.l[i].tipo == LT_CAND || ltv.l[i].tipo == LT_TBASE ? 148.0f : 60.0f; }
static int ltvSlot(void) { return ltv.modo == LTV_SEGUNDA; }
static void ltvId(int i, char *b, size_t n) { const LtvLinha *l = &ltv.l[i]; if (l->tipo == LT_CAND) snprintf(b, n, "%s", cand[l->i].id); else if (l->tipo == LT_TBASE) snprintf(b, n, "tb%s", cand[l->i].id); else snprintf(b, n, "%d|%d", l->tipo, l->i); }
static void ltvPor(int tipo, int i, int n) { if (ltv.n < LTV_MAX) ltv.l[ltv.n++] = (LtvLinha){ tipo, i, n, 0, 0 }; }
static int ltvOrdenar(const char *cod, int soAddon, int *ord) {
  int n = 0, a0, topo = topoDoIdioma(cod, ltvSlot());
  if (topo >= 0 && (!soAddon || !cand[topo].embutida)) ord[n++] = topo; else topo = -1;
  if (!soAddon) for (int i = 0; i < nCand; i++) if (i != topo && cand[i].embutida && mesmoGrupo(cand[i].idioma, cod)) ord[n++] = i;
  a0 = n;
  for (int i = 0; i < nCand; i++) if (i != topo && !cand[i].embutida && mesmoGrupo(cand[i].idioma, cod)) ord[n++] = i;
  qsort(ord + a0, (size_t)(n - a0), sizeof *ord, cmpAddonOrdem);
  return n;
}
static void ltvFontesDo(const char *cod, int soAddon) {
  int ord[LEGUI_MAX_CAND], n = ltvOrdenar(cod, soAddon, ord);
  for (int i = 0; i < n; i++) ltvPor(LT_CAND, ord[i], 0);
}
// O cartao resume as mesmas fontes de Todas em uma linha por idioma. Se a
// preferencia filtra o idioma em uso, conserva essa faixa para a pessoa ve-la.
static int ltvAtual(void) {
  char id[24]; idPrimario(id);
  for (int i = 0; i < nCand; i++) if (!strcmp(cand[i].id, id)) return i;
  return -1;
}
static int ltvIdiomaAtivo(const char *cod, int atual) { return atual >= 0 && mesmoGrupo(cod, cand[atual].idioma); }
int legendasui_idiomas_tv(const LegUiCand **ativa) {
  int n = 0, atual;
  capturar(); agrupar(); atual = ltvAtual();
  if (ativa) *ativa = atual < 0 ? NULL : &cand[atual];
  for (int g = 0; g < nGruposV; g++) if (idiomaEmTodas(grupos[g].cod) || ltvIdiomaAtivo(grupos[g].cod, atual)) n++;
  return n;
}
static void ltvIdiomas(void) {
  int atual = ltvAtual(), ord[LEGUI_MAX_CAND];
  ltvPor(LT_NENHUMA, 0, 0);
  // A escolha da base da traducao tambem aparece na lista por idioma (#1538).
  if (baseTraducaoOferecivel()) {
    int idxB[6], nb = ialegtrad_base_listar(cand, nCand, idxB, 6);
    if (nb > 0) {
      ltvPor(LT_CAB, -2, nb);
      for (int z = 0; z < nb; z++) ltvPor(LT_TBASE, idxB[z], 0);
    }
  }
  for (int g = 0; g < nGruposV; g++) {
    const char *cod = grupos[g].cod;
    int n, pos = -1, emUso = 0;
    if (!idiomaEmTodas(cod)) {
      if (ltvIdiomaAtivo(cod, atual)) ltvPor(LT_CAND, atual, 1);
      continue;
    }
    n = ltvOrdenar(cod, 0, ord);
    if (!n) continue;
    for (int j = 0; j < n; j++) {
      if (!strcmp(ltv.id, cand[ord[j]].id)) pos = j;
      if (ord[j] == atual) emUso = j + 1;
    }
    if (pos < 0) pos = emUso ? emUso - 1 : 0;
    ltvPor(LT_CAND, ord[pos], n);
    ltv.l[ltv.n - 1].versao = pos;
    ltv.l[ltv.n - 1].emUso = emUso;
  }
}
int legendasui_total_todas(void) {
  capturar();
  agrupar();
  int n = 0;
  for (int g = 0; g < nGruposV; g++)
    if (idiomaEmTodas(grupos[g].cod)) n += grupos[g].n;
#ifdef NV_TB_QUEIMA
  if (queimarVisivel())
    for (int i = 0; i < nEmbVivo(); i++) if (queimaNaLista(i)) n++;
#endif
  return n;
}
static void ltvMontar(void) {
  int best = -1;
  capturar(); agrupar(); ltv.n = 0;
  if (ltv.modo == LTV_IDIOMAS) ltvIdiomas();
  else if (ltv.modo == LTV_BUSCA) {
    ltv.nAba = 0;
    for (int g = 0; g < nGruposV && ltv.nAba < 3; g++) if (grupos[g].nAdd > 0) snprintf(ltv.abas[ltv.nAba++], 16, "%s", grupos[g].cod);
    if (ltv.aba >= ltv.nAba) ltv.aba = ltv.nAba ? ltv.nAba - 1 : 0;
    if (ltv.nAba) ltvFontesDo(ltv.abas[ltv.aba], 1);
  } else {
    ltvPor(LT_NENHUMA, 0, 0);
    if (!ltvSlot() && faixas_legenda_temporaria_ativa()) ltvPor(LT_MANTER, 0, 0);
    // A escolha da base da traducao tambem e da TV (#1538): embutidas primeiro,
    // depois addons, como na folha — so com a traducao parada.
    if (!ltvSlot() && baseTraducaoOferecivel()) {
      int idxB[6], nb = ialegtrad_base_listar(cand, nCand, idxB, 6);
      if (nb > 0) {
        ltvPor(LT_CAB, -2, nb);
        for (int z = 0; z < nb; z++) ltvPor(LT_TBASE, idxB[z], 0);
      }
    }
    for (int g = 0; g < nGruposV; g++) {
      if (ltvSlot() ? bloqueadoNaSegunda(grupos[g].cod) : !idiomaEmTodas(grupos[g].cod)) continue;
      ltvPor(LT_CAB, g, grupos[g].n);
      ltvFontesDo(grupos[g].cod, 0);
    }
#ifdef NV_TB_QUEIMA
    if (!ltvSlot() && queimarVisivel()) {
      ltvPor(LT_CAB, -1, 0);
      ltvPor(LT_QOFF, 0, 0);
      for (int i = 0; i < nEmbVivo(); i++) if (queimaNaLista(i)) ltvPor(LT_QUEIMA, i, 0);
    }
#endif
  }
  // O foco segue a legenda, nao a posicao: resultados chegando tarde nao puxam a linha.
  for (int i = 0; i < ltv.n; i++) { char k[24]; ltvId(i, k, sizeof k); if (!strcmp(k, ltv.id) && (best < 0 || abs(i - ltv.foco) < abs(best - ltv.foco))) best = i; }
  if (best >= 0) ltv.foco = best;
  if (ltv.foco >= ltv.n) ltv.foco = ltv.n - 1;
  if (ltv.foco < 0) ltv.foco = 0;
  if (ltv.n && ltv.l[ltv.foco].tipo == LT_CAB) ltv.foco++;
  if (ltv.foco >= ltv.n) ltv.foco = ltv.n ? ltv.n - 1 : 0;
  if (ltv.n) ltvId(ltv.foco, ltv.id, sizeof ltv.id); else ltv.id[0] = 0;
}
static void ltvFocar(int i) { if (i < 0 || i >= ltv.n || ltv.l[i].tipo == LT_CAB) return; ltv.foco = i; ltvId(i, ltv.id, sizeof ltv.id); }
static void ltvAbrir(int modo) {
  legendasui_abrir();
  memset(&ltv, 0, sizeof ltv); ltv.modo = modo; ltv.novo = 1; alvo = modo == LTV_SEGUNDA;
  if (modo == LTV_BUSCA && addons_legendas_busca_manual(0) == 1) { addons_legendas_busca_manual(1); ltv.pediu = 1; }
  ltvMontar();
  for (int i = 0; i < ltv.n; i++) if (ltv.l[i].tipo == LT_CAND && ativoNoSlot(ltvSlot(), &cand[ltv.l[i].i])) { ltvFocar(i); break; }
}
void legendasui_abrir_todas_base(void) {
  int i;
  ltvAbrir(LTV_TODAS);
  // O desvio do hub deixa o foco no bloco de bases, visivel (#1538).
  for (i = 0; i < ltv.n; i++) if (ltv.l[i].tipo == LT_TBASE) { ltvFocar(i); break; }
}
void legendasui_abrir_todas(void) {
  if (player_osd_novo() && layout_tv_ativo()) { ltvAbrir(LTV_TODAS); return; }
  legendasui_abrir();
  mais = 1; alvo = 0; rolagemZerar(); focoChave[0] = 0; foco = 0;
  montarLinhas(); focar(0);
}
void legendasui_abrir_idiomas(int passo) {
  ltvAbrir(LTV_IDIOMAS);
  // O passo do cartao e so entre Desligada e os idiomas: cabecalhos e as
  // bases da traducao nao entram na rota de ESQUERDA/DIREITA (#1538).
  while (passo) {
    int i = ltv.foco, achei = -1, volta;
    for (volta = 0; volta < ltv.n; volta++) {
      i = (i + (passo > 0 ? 1 : -1) + ltv.n) % ltv.n;
      if (ltv.l[i].tipo == LT_NENHUMA || ltv.l[i].tipo == LT_CAND) { achei = i; break; }
    }
    if (achei < 0) break;
    ltvFocar(achei);
    passo += passo > 0 ? -1 : 1;
  }
}
void legendasui_abrir_busca(void) { if (tradCancelar) tradCancelar(); ltvAbrir(LTV_BUSCA); }
const char *legendasui_tv_titulo(void) { return ltvLigada() ? i18n(ltv.modo == LTV_IDIOMAS ? "Legendas" : ltv.modo == LTV_BUSCA ? "Buscar" : ltv.modo == LTV_SEGUNDA ? "Segunda legenda" : "Todas as legendas") : NULL; }
static void ltvVersao(int passo) {
  LtvLinha *l = &ltv.l[ltv.foco];
  int ord[LEGUI_MAX_CAND], n;
  if (l->tipo != LT_CAND || l->n < 2) return;
  n = ltvOrdenar(cand[l->i].idioma, 0, ord);
  if (n != l->n) return;
  l->versao = (l->versao + passo + n) % n;
  l->i = ord[l->versao];
  ltvFocar(ltv.foco);
}
static void ltvOk(void) {
  const LtvLinha *l = ltv.n ? &ltv.l[ltv.foco] : NULL;
  if (!l) { if (ltv.modo == LTV_BUSCA && addons_legendas_busca_manual(0) == 1) addons_legendas_busca_manual(1); return; }
  if (l->tipo == LT_NENHUMA) escolher(ltvSlot(), NULL);
  else if (l->tipo == LT_MANTER) faixas_legenda_temporaria_manter();
  else if (l->tipo == LT_CAND) escolher(ltvSlot(), &cand[l->i]);
  else if (l->tipo == LT_TBASE) { escolher(0, &cand[l->i]); if (tradAgendar) tradAgendar(); }
  else if (l->tipo == LT_QOFF) queimarLigar(0);
  else if (l->tipo == LT_QUEIMA) queimarFaixa(l->i);
}
static int ltvEvento(const SDL_Event *e) {
  SDL_Keycode k = e->key.keysym.sym; int i; char antes[sizeof ltv.id];
  if (e->type != SDL_KEYDOWN) return LEGUI_TRATADO;
  memcpy(antes, ltv.id, sizeof antes);
  ltvMontar();
  if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE) { if (e->key.repeat) return LEGUI_TRATADO; ltv.modo = 0; aberto = 0; return LEGUI_FECHAR; }
  if (k == SDLK_UP) { for (i = ltv.foco - 1; i >= 0 && ltv.l[i].tipo == LT_CAB; i--) {} ltvFocar(i); }
  else if (k == SDLK_DOWN) { for (i = ltv.foco + 1; i < ltv.n && ltv.l[i].tipo == LT_CAB; i++) {} ltvFocar(i); }
  else if ((k == SDLK_LEFT || k == SDLK_RIGHT) && ltv.modo == LTV_BUSCA && ltv.nAba > 1) { int a = ltv.aba + (k == SDLK_RIGHT ? 1 : -1); if (a >= 0 && a < ltv.nAba) { ltv.aba = a; ltv.foco = 0; ltv.id[0] = 0; ltv.novo = 1; ltvMontar(); } }
  else if ((k == SDLK_LEFT || k == SDLK_RIGHT) && ltv.modo == LTV_IDIOMAS) ltvVersao(k == SDLK_RIGHT ? 1 : -1);
  else if ((k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) && !e->key.repeat) {
    // Se uma busca retirou o arquivo entre o desenho e o OK, nao escolha o vizinho.
    if (ltv.modo == LTV_IDIOMAS) {
      if (strcmp(antes, ltv.id)) return LEGUI_TRATADO;
      const LtvLinha *l = &ltv.l[ltv.foco];
      // Na base da traducao a lista fica aberta: o pedido so vale com a
      // folha de legendas na tela, e fechar aqui o cancelaria na hora.
      if (l->tipo == LT_TBASE) { ltvOk(); return LEGUI_TRATADO; }
      if (l->tipo == LT_NENHUMA ? legendasui_slot_identidade(0)[0] != 0 : !ativoNoSlot(0, &cand[l->i])) ltvOk();
      ltv.modo = 0; aberto = 0;
      return LEGUI_FECHAR;
    }
    ltvOk();
  }
  return LEGUI_TRATADO;
}
static float ltvConteudo(void) { float h = 0; for (int i = 0; i < ltv.n; i++) h += (i ? 4 : 0) + ltvFechada(i); if (ltv.n) h += ltvAberta(ltv.foco) - ltvFechada(ltv.foco); return h; }
static float ltvJan(void) {
  float abas = ltv.modo == LTV_BUSCA && ltv.nAba ? 72.0f : 0;
  return fminf(ltvConteudo(), fminf(LTV_JAN, luLimiteFolha() - 36.0f) - abas);
}
static float ltvAltura(void) { ltvMontar(); return 12 + (ltv.modo == LTV_BUSCA && ltv.nAba ? 72 : 0) + (ltv.n ? ltvJan() : 230.0f) + 24; }
// "Combina com a sua fonte" / "Mesmo grupo": pelo nome do arquivo da legenda e o da fonte.
static const char *ltvCombina(const LegUiCand *c) {
  const Stream *s = stream_item(stream_atual()); const char *a = c->leg.arquivo[0] ? c->leg.arquivo : c->arquivo, *b; char x[200], y[200]; size_t n = 0, m = 0;
  if (!s || !a[0]) return NULL;
  b = s->arquivo[0] ? s->arquivo : s->rotulo;
  { const char *p = strrchr(a, '/'); if (p) a = p + 1; p = strrchr(b, '/'); if (p) b = p + 1; }
  for (; *a && n < sizeof x - 1; a++) if (isalnum((unsigned char)*a)) x[n++] = (char)tolower((unsigned char)*a); else if (*a == '-') x[n++] = '-';
  for (; *b && m < sizeof y - 1; b++) if (isalnum((unsigned char)*b)) y[m++] = (char)tolower((unsigned char)*b); else if (*b == '-') y[m++] = '-';
  x[n] = y[m] = 0;
  for (int k = 0; k < 2; k++) { char *z = k ? y : x; size_t t = strlen(z); if (t > 4 && (!strcmp(z + t - 3, "srt") || !strcmp(z + t - 3, "mkv") || !strcmp(z + t - 3, "mp4") || !strcmp(z + t - 3, "ass") || !strcmp(z + t - 3, "vtt"))) z[t - 3] = 0; }
  if (strlen(x) > 14 && (strstr(y, x) || strstr(x, y)) && y[0]) return i18n("Combina com a sua fonte");
  { const char *g = strrchr(x, '-'), *h = strrchr(y, '-'); if (g && h && strlen(g) > 2 && strlen(g) < 24 && !strcmp(g, h)) return i18n("Mesmo grupo"); }
  return NULL;
}
static void ltvPtFocar(int i, int b) { (void)b; if (ltvLigada()) ltvFocar(i); }
static void ltvPtOk(int i, int b) { (void)b; if (ltvLigada()) { ltvFocar(i); ltvOk(); } }
static void ltvPtVersao(int i, int passo) {
  if (ltvLigada() && ltv.modo == LTV_IDIOMAS && ltv.foco == i) ltvVersao(passo);
}
static void ltvPtAba(int i, int b) { (void)b; if (ltvLigada() && i < ltv.nAba) { ltv.aba = i; ltv.foco = 0; ltv.id[0] = 0; ltv.novo = 1; } }
static void ltvLinhaDes(int i, GfxRect r, float f, float a) {
  const LtvLinha *l = &ltv.l[i]; float cy = r.y + 30, cur, com; char nm[128], b[200] = "", c2[64];
  if (l->tipo == LT_CAB) {
    if (l->i == -2) { ftv_texto(TXT_V2_LN_B, i18n("Traduzir para português"), r.x + 22, r.y + 26, 500, 0, 0, 1, a); return; }
    if (l->i < 0) { ftv_texto(TXT_V2_LN_B, i18n("Queimar na imagem"), r.x + 22, r.y + 26, 500, 0, 0, 1, a); return; }
    { float w = ftv_texto(TXT_V2_LN_B, nomeGrupo(grupos[l->i].cod), r.x + 22, r.y + 26, 480, 0, 0, 1, a); snprintf(b, sizeof b, "%d", l->n); ftv_texto(TXT_G20M, b, r.x + 36 + w, r.y + 26, 80, 0, 0, .66f, a); } return;
  }
  if (l->tipo != LT_CAND && l->tipo != LT_TBASE) {
    int on = l->tipo == LT_NENHUMA ? (ltvSlot() ? !legenda2_identidade()[0] : !legendasui_slot_identidade(0)[0]) : l->tipo == LT_QOFF ? !queimarLigado() : l->tipo == LT_QUEIMA ? video_tpk_queimada_ou() == l->i : 0;
    const VideoFaixa *vf = l->tipo == LT_QUEIMA ? video_legenda(l->i) : NULL; const char *no = l->tipo == LT_NENHUMA ? i18n(ltvSlot() ? "Sem segunda legenda" : "Desligada") : l->tipo == LT_MANTER ? i18n("Manter ligada") : l->tipo == LT_QOFF ? i18n("Desligado") : vf ? vf->rotulo : "";
    ftv_item_ini(r, f); ftv_linha(r, 22, f, a); ftv_icone(l->tipo == LT_NENHUMA || l->tipo == LT_QOFF ? "pl_eye-off" : "pl_captions", r.x + 22, cy, 26, f, .92f, a); ftv_texto(TXT_V2_LN, no, r.x + 66, cy, 520, 0, f, 1, a); if (on) ftv_icone("pl_check", r.x + r.w - 46, cy, 24, f, 1, a); ftv_item_fim(); return;
  }
  { const LegUiCand *c = &cand[l->i]; const char *tp = legendasui_tipo_rotulo(c), *fmt = !strcmp(c->formato, "PGS") ? i18n("Imagem (PGS)") : c->formato, *de = c->embutida ? i18n("Embutida") : c->origem, *cb = c->embutida ? NULL : ltvCombina(c), *arq = c->leg.arquivo[0] ? c->leg.arquivo : c->arquivo;
    int s = ltvSlot(), at = ativoNoSlot(s, c) && (!s || legenda2_estado() == LEG2_ATIVA), nao = s && !legendasui_cand_secundaria_ok(c), nomeado = legendasui_titulo(cand, nCand, l->i, nm, sizeof nm); float dir = r.x + r.w - 22, q = nao ? a * .5f : a, fc;
    if (ltv.modo == LTV_IDIOMAS) {
      const char *idioma = nomeGrupo(c->idioma), *arquivo = arq[0] ? arq : nomeado ? nm : "";
      float x = r.x + 22;
      ftv_viva_textos(f, &cur, &com);
      ftv_item_ini(r, f); ftv_viva_luz(r, f, a);
      if (at) { ftv_icone("pl_check", dir - 24, cy, 24, f, 1, a); dir -= 36; }
      if (cur > .01f) {
        float w = ftv_texto(TXT_G22M, de, dir, cy, 270, 1, f, .66f, a * cur);
        ftv_texto(TXT_V2_LN, idioma, x, cy, dir - x - w - 16, 0, f, 1, a * cur);
      }
      if (com > .01f) {
        float k = a * com, y = r.y + 8 * (1 - com), largura = r.w - 44;
        if (at || l->emUso) {
          if (at) snprintf(b, sizeof b, "%s", i18n("Em uso"));
          else snprintf(b, sizeof b, "%s  %d", i18n("Em uso"), l->emUso);
          dir -= ftv_texto(TXT_G20M, b, dir, cy, 180, 1, f, .86f, k) + 14;
        }
        ftv_texto(TXT_G28B, idioma, x, cy, dir - x, 0, f, 1, k);
        snprintf(b, sizeof b, "%s%s%s%s%s", de, fmt[0] ? "  \xc2\xb7  " : "", fmt, tp ? "  \xc2\xb7  " : "", tp ? tp : "");
        ftv_texto(TXT_G22M, b, x, y + 70, largura, 0, f, .74f, k);
        k *= anim_clamp((r.h - 128) / 20, 0, 1);
        if (l->n > 1) {
          float dx = r.x + r.w - 112;
          snprintf(b, sizeof b, i18n("%d de %d"), l->versao + 1, l->n);
          ftv_icone("pl_chevron-left", dx - 90, y + 112, 24, f, .86f, k);
          ftv_texto(TXT_G20M, b, dx, y + 112, 128, 2, f, 1, k);
          ftv_icone("pl_chevron-right", dx + 66, y + 112, 24, f, .86f, k);
          largura -= 196;
        }
        ftv_texto(TXT_G20M, arquivo, x, y + 112, largura, 0, f, .66f, k);
      }
      ftv_item_fim(); return;
    }
    if (!nomeado) { const char *p = strrchr(nm, '('); snprintf(c2, sizeof c2, "%s", p && p > nm ? p : ""); snprintf(nm, sizeof nm, "%s%s%s", tp ? tp : c->tipo == 0 ? i18n("Legenda completa") : nomeGrupo(c->idioma), c2[0] ? " " : "", c2); }
    ftv_viva_textos(f, &cur, &com); fc = f > .5f ? 1.0f : 0.0f;
    ftv_viva_luz(r, f, a);
    if (cur > .01f) { float k = q * cur, w;
      if (at) { ftv_icone("pl_check", dir - 24, cy, 24, 0, 1, k); dir -= 38; }
      snprintf(b, sizeof b, "%s%s%s", ltv.modo == LTV_BUSCA && cb ? cb : fmt, (ltv.modo == LTV_BUSCA && cb ? cb : fmt)[0] && de[0] ? "  \xc2\xb7  " : "", de);
      w = ftv_texto(TXT_G22M, b, dir, cy, 330, 1, 0, .66f, k); ftv_texto(TXT_V2_LN, nm, r.x + 22, cy, dir - r.x - 44 - w, 0, 0, 1, k); }
    if (com > .01f) { float k = q * com, y = r.y + 8 * (1 - com); char fala[400] = ""; int arqJa = 0;
      snprintf(b, sizeof b, "%s%s%s%s%s%s%s", nomeGrupo(c->idioma), fmt[0] ? "  \xc2\xb7  " : "", fmt, de[0] ? "  \xc2\xb7  " : "", de, cb ? "  \xc2\xb7  " : "", cb ? cb : "");
      ftv_texto(TXT_G22M, b, r.x + 22, y + 28, r.w - 44 - (at ? 130 : 0), 0, fc, .66f, k);
      if (at) { float w = ftv_texto(TXT_G20M, i18n("Em uso"), r.x + r.w - 22, y + 28, 130, 1, fc, .86f, k); ftv_icone("pl_check", r.x + r.w - 22 - w - 28, y + 28, 22, fc, 1, k); }
      if (nomeado && arq[0] && !strncmp(nm, arq, 12)) { int cc = ftv_tinta(fc); GfxRecorteAnt rc = gfx_recorte_dentro(r.x, r.y, r.w, r.h); txt_addon_bloco(TXT_V2_LN_B, arq, r.x + 22, y + 48, r.w - 44, cc, k, NULL, y + 40, r.y + r.h - 4); gfx_recorte_voltar(rc); arqJa = 1; }   // o nome inteiro, em ate duas linhas
      else ftv_texto(TXT_G28B, nm, r.x + 22, y + 64, r.w - 44, 0, fc, 1, k);
      if (at) {
        if (s) {
          LegendaCue q2[1];
          double pos = legenda2_traduzida() ? player_posicao_legenda_efetiva() : player_posicao_filme_seg();
          if (legenda2_cues(pos, q2, 1) > 0) snprintf(fala, sizeof fala, "%.390s", q2[0].texto);
        } else if (!legenda_texto(player_posicao_legenda_efetiva(), 0, fala, sizeof fala)) fala[0] = 0;
        for (char *p = fala; *p; p++) if (*p == '\n') *p = ' ';
      }
      if (fala[0] && !arqJa) { GfxRect z = { r.x + 22, y + 92, r.w - 44, 40 }; gfx_cor(z, .3f, GFX_TOK_RGB(NV_C_GLASS_BG), k * .92f); ftv_texto(TXT_G22M, fala, z.x + z.w * .5f, z.y + 20, z.w - 28, 2, 0, 1, k); }
      else if (!arqJa || nao) ftv_texto(TXT_G20M, nao ? i18n(c->embutida ? "Embutida como secundária: indisponível" : "ASS como secundária: indisponível") : arq[0] ? arq : "", r.x + 22, y + 112, r.w - 44, 0, fc, .66f, k); } }
}
static void ltvCorpo(GfxRect c, float a) {
  Uint32 t = SDL_GetTicks(); float dt = ltv.t && t - ltv.t < 200 ? (t - ltv.t) / 1000.0f : .016f, X = c.x + c.w - 760, y = c.y + 12, jan, tot, alvoR, y0 = 0; int pt = aberto && a > .9f && ponteiro_ativo(), busca = addons_legendas_busca_manual(0) == 2, red = anim_politica_reduzida || ajustes_animacoes_reduzidas();
  ltv.t = t; if (dt > .05f) dt = .05f;
  ltvMontar();
  if (pt && ltv.modo == LTV_IDIOMAS) ponteiro_alvo(c.x, c.y, c.w, c.h, NULL, NULL, 0, 0);
  if (ltv.modo == LTV_BUSCA && ltv.nAba) { const char *rot[3]; for (int i = 0; i < ltv.nAba; i++) { float w = 704.0f / ltv.nAba; rot[i] = nomeGrupo(ltv.abas[i]); if (pt) ponteiro_alvo(X + 28 + i * w, y, w, 60, NULL, ltvPtAba, i, 0); }
    ftv_abas((GfxRect){ X + 28, y, 704, 60 }, rot, ltv.nAba, ltv.aba, &ltv.fa, 0, dt, a); y += 72; }
  if (!ltv.n) {
    if (busca) { for (int j = 0; j < 3; j++) { float k = red ? .7f : .35f + .65f * fmaxf(0, sinf(t / 260.0f - j * .8f)); gfx_cor((GfxRect){ X + 354 + j * 20, y + 74, 12, 12 }, .5f, 1, 1, 1, a * k); } }
    else ftv_icone("aj_search", X + 358, y + 80, 44, 0, .74f, a);
    ftv_texto(TXT_AJ_ITEM, i18n(busca ? "Procurando…" : "Nenhuma legenda encontrada"), X + 380, y + 146, 640, 2, 0, .92f, a);
    if (!busca) ftv_texto(TXT_G20M, i18n("Tentar de novo"), X + 380, y + 184, 640, 2, 0, .66f, a);
    return;
  }
  jan = ltvJan(); tot = ltvConteudo();
  for (int i = 0; i < ltv.n; i++) { int on = i == ltv.foco && ltv.l[i].tipo != LT_CAB; if (ltv.novo || red) { ltv.f[i] = (float)on; ltv.v[i] = 0; } else if (on || ltv.f[i] > 0 || ltv.v[i] != 0) anim_mola_exata(&ltv.f[i], &ltv.v[i], (float)on, dt, NV_MOTION_GLIDE_W, 1.0f); }
  for (int i = 0; i < ltv.foco; i++) y0 += ltvFechada(i) + 4;
  alvoR = ltv.rol; if (y0 - 112 < alvoR) alvoR = y0 - 112; if (y0 + ltvAberta(ltv.foco) + 64 > alvoR + jan) alvoR = y0 + ltvAberta(ltv.foco) + 64 - jan;
  if (alvoR > tot - jan) alvoR = tot - jan;
  if (alvoR < 0) alvoR = 0;
  if (ltv.novo || red) { ltv.rol = alvoR; ltv.vrol = 0; } else anim_mola_exata(&ltv.rol, &ltv.vrol, alvoR, dt, NV_MOTION_GLIDE_W, 1.0f);
  ltv.novo = 0;
  { GfxRecorteAnt rec = gfx_recorte_dentro(c.x, y - 6, c.w, jan + 12);
    for (int pass = 0; pass < 2; pass++) { float yy = y - ltv.rol;
      for (int i = 0; i < ltv.n; i++) { float h = ltvFechada(i) + (ltvAberta(i) - ltvFechada(i)) * ltv.f[i]; GfxRect r = { X + 28, yy, 704, h }; yy += h + 4;
        if ((i == ltv.foco) != pass || r.y + h < y - 8 || r.y > y + jan + 8) continue;
        if (pt && ltv.l[i].tipo != LT_CAB) {
          // No cartao, o OK sintetico do ponteiro tambem devolve o foco a folha.
          int cartao = ltv.modo == LTV_IDIOMAS;
          ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, y, y + jan, ltvPtFocar, cartao ? NULL : ltvPtOk, i, 0);
          if (cartao && i == ltv.foco && ltv.l[i].n > 1 && ltv.f[i] > .9f)
            for (int d = -1; d <= 1; d += 2)
              ponteiro_alvo_faixa(r.x + r.w - 112 + 78 * d - 32, r.y + 80, 64, 64, y, y + jan, NULL, ltvPtVersao, i, d);
        }
        ltvLinhaDes(i, r, ltv.f[i], ajustes_player_foco == 2 && ltv.modo != LTV_IDIOMAS && ltv.l[i].tipo == LT_CAND ? a * (.64f + .36f * anim_clamp(ltv.f[i], 0, 1)) : a); } }
    gfx_recorte_voltar(rec); }
  if (tot > jan + 1) { float th = fmaxf(40, jan * jan / tot); gfx_cor((GfxRect){ X + 742, y, 4, jan }, 2 / jan, 1, 1, 1, .08f * a); gfx_cor((GfxRect){ X + 742, y + (jan - th) * anim_clamp(ltv.rol / (tot - jan), 0, 1), 4, th }, 2 / th, 1, 1, 1, .38f * a); }
  if (aviso[0] && (Sint32)(avisoAte - t) > 0) { float w = fminf((float)txt_largura(TXT_G22M, aviso), 620) + 44; GfxRect z = { X + 380 - w * .5f, c.y + c.h - 72, w, 52 }; gfx_cor(z, .5f, GFX_TOK_RGB(NV_C_GLASS_FG), a); ftv_texto(TXT_G22M, aviso, X + 380, z.y + 26, 620, 2, ajustes_player_foco == 2 ? 0 : 1, 1, a); }
  else if (busca) for (int j = 0; j < 3; j++) { float k = red ? .7f : .35f + .65f * fmaxf(0, sinf(t / 260.0f - j * .8f)); gfx_cor((GfxRect){ X + 364 + j * 13, c.y + c.h - 16, 7, 7 }, .5f, 1, 1, 1, a * k); }
}
