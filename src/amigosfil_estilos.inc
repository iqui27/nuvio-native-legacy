// FLUXO 01 · LOTE 4 — Fileira social M5 (B, C1, C2, vazio e carregando).
//
// Estilos M5 (ajustes_amigos_estilo):
//   0 = B  ("Em alta entre amigos" / "Trending with friends", padrao)
//   1 = C1 ("Diário por dia"       / "Friends' diary" agrupado por dia)
//   2 = C2 ("Diário por amigo"     / "Friends' diary" agrupado por amigo)
//
// Foco unico da Home (decisao do dono 29/11/2026):
//   - $focus-scale (1,06) a partir do slot fixo, sombra $flow00-shadow,
//     contorno 1 px $glass-row-focus ($glass-divider em repouso) e brilho
//     m6_brilho da arte desfocada ABAIXO dos vizinhos (sem aro $accent);
//   - anel $accent no rosto indica SOMENTE presenca ao vivo (SV_AGORA);
//   - o convite "Adicione amigos" e o vazio sem atividade recente nao tem arte
//     e nao desenham brilho.

#define AF_FEED_MAX (SV_AMIGOS_MAX * 3)
#define AF_B_AMIGOS_MAX 8

typedef struct {
  char imdb[24], titulo[160], tipo[8];
  char poster[NV_ARTE_URL_MAX], arte[512];
  int nAmigos, nGostou, temVivo, vivoIdx;
  int nRostos;
  char identidades[SV_AMIGOS_MAX][96];
  char gostaram[SV_AMIGOS_MAX];
  int amigoIdx[AF_B_AMIGOS_MAX];
  char nomes[AF_B_AMIGOS_MAX][64];
  char ids[AF_B_AMIGOS_MAX][96];
  char avatares[AF_B_AMIGOS_MAX][512];
  int aoVivo[AF_B_AMIGOS_MAX];
  int ultTemp, ultEp, vivoTemp, vivoEp, vivoPct, vivoMin;
  long long maisNovo, maisVelho;
  char ultPessoa[64], vivoPessoa[64];
  SvEvento repr;
} AfGrupoB;

static struct { int amigo, titulo; } afItens[AF_FEED_MAX];
static AfGrupoB afGrupos[AF_FEED_MAX];
static SvEvento afDiario[AF_FEED_MAX];
static int afDiarioAmigo[AF_FEED_MAX];
static int afN, afEstilo = -1;
static unsigned afRev = ~0u, afCatRev = ~0u, afBrutosRev = ~0u;
static unsigned afImdbHash[AF_FEED_MAX];   // do afGrupos[i].imdb, na montagem
static GfxRect afFoco, afAncoraTela, afBaseFocoUlt;
static int afTemAncora, afTemCartaoFocoUlt, afFocadaUlt, afColUlt;
static float afFocus[AF_FEED_MAX], afBriA[AF_FEED_MAX], afScrollTarget;
static float afForma[AF_FEED_MAX], afFormaV[AF_FEED_MAX];   // o tamanho; afFocus e a luz
#ifdef NV_AMIGOSFIL_TESTE
static GfxRect afUlt[AF_FEED_MAX];
#endif
static char afId[96], afImdb[24];
static int afCarregandoForcado = -1;
static char afCodigoForcado[48];
static int afPonteOk;

static float afCanal(unsigned c, int s) { return (float)((c >> s) & 255u) / 255.0f; }
static int   afCanalI(unsigned c, int s) { return (int)((c >> s) & 255u); }
static float afClamp01(float v) { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); }
static float afLerp(float a, float b, float t) { return a + (b - a) * t; }

static void afCorTok(GfxRect r, float raioPx, unsigned c, float a) {
  if (r.w <= 0.0f || r.h <= 0.0f || a <= 0.002f) return;
  float raio = raioPx > 0.0f ? raioPx / r.h : 0.0f;
  if (raio > 0.5f) raio = 0.5f;
  gfx_cor(r, raio, afCanal(c, 24), afCanal(c, 16), afCanal(c, 8), afCanal(c, 0) * a);
}

static void afAnelTok(GfxRect r, float raioPx, float esp, unsigned c, float a) {
  if (r.w <= 0.0f || r.h <= 0.0f || a <= 0.002f) return;
  float raio = raioPx > 0.0f ? raioPx / r.h : 0.0f;
  if (raio > 0.5f) raio = 0.5f;
  gfx_anel(r, raio, esp, afCanal(c, 24), afCanal(c, 16), afCanal(c, 8), afCanal(c, 0) * a);
}

static TxtLinha afTxt(TxtEstilo e, const char *s, unsigned c) {
  return txt_linha(e, s ? s : "", afCanalI(c, 24), afCanalI(c, 16), afCanalI(c, 8), afCanalI(c, 0));
}

static TxtLinha afTxtCorta(TxtEstilo e, const char *s, unsigned c, float maxW) {
  return txt_linha_corta(e, s ? s : "", afCanalI(c, 24), afCanalI(c, 16), afCanalI(c, 8), afCanalI(c, 0),
                         maxW > 8.0f ? maxW : 8.0f);
}

static void afTxtEm(TxtLinha l, float x, float y, float a) {
  if (l.tex && a > 0.002f) txt_desenhar_alpha(l, x, y, a);
}

static void afContorno(GfxRect r, float raioPx, float f, float a) {
  if (f < 1.0f) afAnelTok(r, raioPx, NV_BORDER_FLOW00_HAIRLINE, NV_C_GLASS_DIVIDER, a * (1.0f - f));
  if (f > 0.0f) afAnelTok(r, raioPx, NV_BORDER_FLOW00_HAIRLINE, NV_C_GLASS_ROW_FOCUS, a * f);
}

static void afPrimeiroNome(const char *nome, char *dst, size_t tam) {
  if (!dst || !tam) return;
  dst[0] = 0;
  if (!nome || !nome[0]) return;
  size_t k = 0;
  while (nome[k] && nome[k] != ' ' && k + 1 < tam) { dst[k] = nome[k]; k++; }
  dst[k] = 0;
}

static int afEventoElegivel(const SvEvento *e) {
  if (!e || !e->imdb[0]) return 0;
  switch (e->acao) {
    case SV_AGORA: case SV_INICIO: case SV_FIM:
    case SV_REACAO: case SV_AVALIOU: case SV_JUNTO:
      return 1;
    default:
      return 0;
  }
}

static int afEventoGostou(const SvEvento *e) {
  return e && (e->reacao == SV_REAC_GOSTOU || (e->acao == SV_AVALIOU && e->nota >= 70));
}

static int afCarregando(void) {
  if (afCarregandoForcado >= 0) return afCarregandoForcado;
  if (socialvis_n_amigos() > 0 || socialvis_n_eventos() > 0) return 0;
  return sessao_logada() && sync_estado() != SYNC_PRONTO && !sync_ultimo_ok();
}

void amigosfil_definir_carregando(int estado) {
  afCarregandoForcado = estado;
  afRev = ~0u;
}

void amigosfil_definir_codigo_proprio(const char *codigo) {
  snprintf(afCodigoForcado, sizeof afCodigoForcado, "%s", codigo ? codigo : "");
}

static void afMontar(void);

static int afSemAtividade(void) {
  if (afCarregando()) return 0;
  if (socialvis_n_amigos() <= 0) return 0;
  afMontar();
  return afN <= 0;
}

static const SvAmigo *afAmigo(int i) {
  int est = ajustes_amigos_estilo();
  if (i < 0 || i >= afN) return NULL;
  if (est == 0) {
    int ai = afGrupos[i].nRostos > 0 ? afGrupos[i].amigoIdx[0] : -1;
    return ai >= 0 ? socialvis_amigo(ai) : NULL;
  }
  if (est == 1) return afDiarioAmigo[i] >= 0 ? socialvis_amigo(afDiarioAmigo[i]) : NULL;
  return afItens[i].amigo >= 0 ? socialvis_amigo(afItens[i].amigo) : NULL;
}

static const SvEvento *afEvento(int i) {
  int est = ajustes_amigos_estilo();
  if (i < 0 || i >= afN) return NULL;
  if (est == 0) return &afGrupos[i].repr;
  if (est == 1) return &afDiario[i];
  const SvAmigo *a = afItens[i].amigo >= 0 ? socialvis_amigo(afItens[i].amigo) : NULL;
  return a && afItens[i].titulo >= 0 && afItens[i].titulo < a->nTit ? &a->tit[afItens[i].titulo] : NULL;
}

static int afAcharAmigoPorId(const char *pessoaId, const char *nome) {
  int n = socialvis_n_amigos();
  for (int i = 0; i < n; i++) {
    const SvAmigo *a = socialvis_amigo(i);
    if (!a) continue;
    if (pessoaId && pessoaId[0] && !strcmp(a->id, pessoaId)) return i;
  }
  for (int i = 0; i < n; i++) {
    const SvAmigo *a = socialvis_amigo(i);
    if (!a) continue;
    if (nome && nome[0] && !strcmp(a->nome, nome)) return i;
  }
  return -1;
}

static void afAcumularB(const SvEvento *e, int idxAmigoFallback) {
  if (!afEventoElegivel(e)) return;
  int g = -1;
  // Um grupo tem ~14 KB: sem o hash cada evento tocava o comeco de todos eles
  // (ate 64 x 48 falhas de cache; aparecia na pilha do quadro de 72 ms).
  unsigned h = 2166136261u;
  for (const char *s = e->imdb; *s; s++) h = (h ^ (unsigned char)*s) * 16777619u;
  for (int i = 0; i < afN; i++) {
    if (afImdbHash[i] == h && !strcmp(afGrupos[i].imdb, e->imdb)) { g = i; break; }
  }
  if (g < 0) {
    if (afN >= AF_FEED_MAX) return;
    g = afN++;
    afImdbHash[g] = h;
    memset(&afGrupos[g], 0, sizeof afGrupos[g]);
    afGrupos[g].vivoIdx = -1;
    snprintf(afGrupos[g].imdb, sizeof afGrupos[g].imdb, "%s", e->imdb);
    snprintf(afGrupos[g].titulo, sizeof afGrupos[g].titulo, "%s", e->titulo);
    snprintf(afGrupos[g].tipo, sizeof afGrupos[g].tipo, "%s", e->tipo);
    snprintf(afGrupos[g].poster, sizeof afGrupos[g].poster, "%s", e->poster);
    snprintf(afGrupos[g].arte, sizeof afGrupos[g].arte, "%s", e->arte);
    afGrupos[g].repr = *e;
  } else {
    if (!afGrupos[g].titulo[0] && e->titulo[0])
      snprintf(afGrupos[g].titulo, sizeof afGrupos[g].titulo, "%s", e->titulo);
    if (!afGrupos[g].poster[0] && e->poster[0])
      snprintf(afGrupos[g].poster, sizeof afGrupos[g].poster, "%s", e->poster);
    if (!afGrupos[g].arte[0] && e->arte[0])
      snprintf(afGrupos[g].arte, sizeof afGrupos[g].arte, "%s", e->arte);
  }
  AfGrupoB *b = &afGrupos[g];
  int ai = afAcharAmigoPorId(e->pessoaId, e->pessoaNome);
  if (ai < 0) ai = idxAmigoFallback;
  const SvAmigo *am = ai >= 0 ? socialvis_amigo(ai) : NULL;
  const char *pid = e->pessoaId[0] ? e->pessoaId : (am ? am->id : e->pessoaNome);
  const char *pnome = e->pessoaNome[0] ? e->pessoaNome : (am ? am->nome : "");
  const char *pavatar = e->pessoaAvatar[0] ? e->pessoaAvatar : (am ? am->avatar : "");

  // A contagem que ordena Em alta nao cabe nos oito rostos exibidos. O id e a
  // identidade primaria; o nome so entra porque `pid` ja cai nele quando nao
  // ha id nenhum. Assim dois amigos com o mesmo nome continuam separados, e a
  // segunda atividade da mesma pessoa nao vira um amigo a mais.
  int idIdx = -1;
  for (int k = 0; k < b->nAmigos; k++) {
    if (!strcmp(b->identidades[k], pid)) { idIdx = k; break; }
  }
  if (idIdx < 0 && b->nAmigos < SV_AMIGOS_MAX) {
    idIdx = b->nAmigos;
    snprintf(b->identidades[idIdx], sizeof b->identidades[idIdx], "%s", pid);
    b->nAmigos++;
  }
  if (idIdx >= 0 && afEventoGostou(e) && !b->gostaram[idIdx]) {
    b->gostaram[idIdx] = 1;
    b->nGostou++;
  }

  int ja = -1;
  for (int k = 0; k < b->nRostos && k < AF_B_AMIGOS_MAX; k++) {
    if (!strcmp(b->ids[k], pid)) { ja = k; break; }
  }
  if (ja < 0 && b->nRostos < AF_B_AMIGOS_MAX) {
    int k = b->nRostos++;
    b->amigoIdx[k] = ai;
    snprintf(b->ids[k], sizeof b->ids[k], "%s", pid);
    snprintf(b->nomes[k], sizeof b->nomes[k], "%s", pnome);
    snprintf(b->avatares[k], sizeof b->avatares[k], "%s", pavatar);
    b->aoVivo[k] = (e->acao == SV_AGORA);
    ja = k;
  } else if (ja >= 0 && e->acao == SV_AGORA) {
    b->aoVivo[ja] = 1;
  }

  if (e->acao == SV_AGORA && !b->temVivo) {
    b->temVivo = 1;
    b->vivoIdx = ja;
    b->vivoTemp = e->temporada;
    b->vivoEp = e->episodio;
    b->vivoPct = e->pct;
    b->vivoMin = e->restanteMin;
    afPrimeiroNome(pnome, b->vivoPessoa, sizeof b->vivoPessoa);
  }
  if (e->quando >= b->maisNovo) {
    if (e->quando > b->maisNovo || !b->ultPessoa[0]) {
      b->maisNovo = e->quando;
      b->ultTemp = e->temporada;
      b->ultEp = e->episodio;
      afPrimeiroNome(pnome, b->ultPessoa, sizeof b->ultPessoa);
      b->repr = *e;
    }
  }
  if (e->quando > 0 && (b->maisVelho == 0 || e->quando < b->maisVelho))
    b->maisVelho = e->quando;
}

static void afMontar(void) {
  int estilo = ajustes_amigos_estilo();
  if (estilo < 0 || estilo > 2) estilo = 0;
  unsigned rev = socialvis_revisao(), crev = cat_revisao();
  if (afRev == rev && afCatRev == crev && afEstilo == estilo) return;
  // SO O CATALOGO MUDOU: nada daqui le o catalogo, so as pessoas, o feed (rev)
  // e os eventos brutos. Na entrada da Home ele e publicado varias vezes, e
  // cada uma remontava grupos de ~14 KB para dar no mesmo.
  unsigned brev = socialvis_revisao_brutos();
  if (afRev == rev && afBrutosRev == brev && afEstilo == estilo) { afCatRev = crev; return; }
  int mudouEstilo = afEstilo != estilo;
  afRev = rev; afCatRev = crev; afBrutosRev = brev; afEstilo = estilo; afN = 0;
  if (mudouEstilo) {
    scroll = vScroll = afScrollTarget = 0.0f;
    memset(afFocus, 0, sizeof afFocus);
    memset(afForma, 0, sizeof afForma);
    memset(afFormaV, 0, sizeof afFormaV);
    memset(afBriA, 0, sizeof afBriA);
    dentro = -1; colAnt = -1; afId[0] = afImdb[0] = 0;
  }

  if (estilo == 0) {
    int nb = socialvis_n_brutos();
    if (nb > 0) {
      for (int i = 0; i < nb; i++) {
        const SvEvento *e = socialvis_bruto(i);
        if (e) afAcumularB(e, -1);
      }
    } else {
      for (int i = 0; i < socialvis_n_amigos(); i++) {
        const SvAmigo *a = socialvis_amigo(i);
        if (!a) continue;
        for (int j = 0; j < a->nTit; j++) afAcumularB(&a->tit[j], i);
      }
    }
    // Insercao sobre POSICOES: trocar os grupos a cada passo eram tres copias de
    // ~14 KB (a pilha do quadro de 28 ms parava nelas). Cada um anda uma vez.
    int pos[AF_FEED_MAX];
    for (int i = 0; i < afN; i++) {
      const AfGrupoB *a = &afGrupos[i];
      int j = i;
      for (; j > 0; j--) {
        const AfGrupoB *b = &afGrupos[pos[j - 1]];
        int sobe = a->nAmigos > b->nAmigos ||
                   (a->nAmigos == b->nAmigos && a->temVivo > b->temVivo) ||
                   (a->nAmigos == b->nAmigos && a->temVivo == b->temVivo && a->maisNovo > b->maisNovo);
        if (!sobe) break;
        pos[j] = pos[j - 1];
      }
      pos[j] = i;
    }
    for (int i = 0; i < afN; i++) {
      if (pos[i] == i) continue;
      AfGrupoB tmp = afGrupos[i];
      int j = i;
      while (pos[j] != i) {
        int de = pos[j];
        afGrupos[j] = afGrupos[de];
        pos[j] = j; j = de;
      }
      afGrupos[j] = tmp; pos[j] = j;
    }
    return;
  }

  if (estilo == 1) {
    int ne = socialvis_n_eventos();
    if (ne > 0) {
      for (int i = 0; i < ne && afN < AF_FEED_MAX; i++) {
        const SvEvento *e = socialvis_evento(i);
        if (!afEventoElegivel(e)) continue;
        afDiario[afN] = *e;
        afDiarioAmigo[afN] = afAcharAmigoPorId(e->pessoaId, e->pessoaNome);
        afN++;
      }
    } else {
      for (int i = 0; i < socialvis_n_amigos(); i++) {
        const SvAmigo *a = socialvis_amigo(i);
        if (!a) continue;
        for (int j = 0; j < a->nTit && afN < AF_FEED_MAX; j++) {
          if (!afEventoElegivel(&a->tit[j])) continue;
          afDiario[afN] = a->tit[j];
          if (!afDiario[afN].pessoaNome[0])
            snprintf(afDiario[afN].pessoaNome, sizeof afDiario[afN].pessoaNome, "%s", a->nome);
          if (!afDiario[afN].pessoaId[0])
            snprintf(afDiario[afN].pessoaId, sizeof afDiario[afN].pessoaId, "%s", a->id);
          if (!afDiario[afN].pessoaAvatar[0])
            snprintf(afDiario[afN].pessoaAvatar, sizeof afDiario[afN].pessoaAvatar, "%s", a->avatar);
          afDiarioAmigo[afN] = i;
          afN++;
        }
      }
      for (int i = 1; i < afN; i++) {
        for (int j = i; j > 0; j--) {
          const SvEvento *a = &afDiario[j], *b = &afDiario[j - 1];
          int la = a->acao == SV_AGORA, lb = b->acao == SV_AGORA;
          if (la < lb || (la == lb && a->quando <= b->quando)) break;
          SvEvento te = afDiario[j]; int ta = afDiarioAmigo[j];
          afDiario[j] = afDiario[j - 1]; afDiarioAmigo[j] = afDiarioAmigo[j - 1];
          afDiario[j - 1] = te; afDiarioAmigo[j - 1] = ta;
        }
      }
    }
    return;
  }

  for (int i = 0; i < socialvis_n_amigos() && afN < AF_FEED_MAX; i++) {
    const SvAmigo *a = socialvis_amigo(i);
    if (!a) continue;
    int t0 = -1;
    for (int j = 0; j < a->nTit; j++) {
      if (afEventoElegivel(&a->tit[j])) { t0 = j; break; }
    }
    if (t0 < 0) continue;
    afItens[afN].amigo = i;
    afItens[afN].titulo = t0;
    afN++;
  }
  for (int i = 1; i < afN; i++) {
    for (int j = i; j > 0; j--) {
      const SvAmigo *aa = socialvis_amigo(afItens[j].amigo);
      const SvAmigo *bb = socialvis_amigo(afItens[j - 1].amigo);
      const SvEvento *ea = aa ? &aa->tit[afItens[j].titulo] : NULL;
      const SvEvento *eb = bb ? &bb->tit[afItens[j - 1].titulo] : NULL;
      int la = (aa && aa->agora) || (ea && ea->acao == SV_AGORA);
      int lb = (bb && bb->agora) || (eb && eb->acao == SV_AGORA);
      long long qa = ea ? ea->quando : 0, qb = eb ? eb->quando : 0;
      if (la < lb || (la == lb && qa <= qb)) break;
      int am = afItens[j].amigo, ti = afItens[j].titulo;
      afItens[j] = afItens[j - 1];
      afItens[j - 1].amigo = am; afItens[j - 1].titulo = ti;
    }
  }
}

static int afNum(void) { afMontar(); return afN; }

static void afMedidas(int s, float *w, float *h, float *fw, float *fh, float *passo, float *dy) {
  if (afCarregando()) {
    if (s == 1) { *w = 360.0f; *h = 236.0f; *fw = 382.0f; *fh = 250.0f; *passo = 384.0f; *dy = 40.0f; return; }
    if (s == 2) { *w = 520.0f; *h = 236.0f; *fw = 551.0f; *fh = 250.0f; *passo = 544.0f; *dy = 0.0f; return; }
    *w = 420.0f; *h = 236.0f; *fw = 445.0f; *fh = 250.0f; *passo = 444.0f; *dy = 0.0f; return;
  }
  if (socialvis_n_amigos() == 0 || afSemAtividade()) {
    *w = 880.0f; *h = 236.0f; *fw = 933.0f; *fh = 250.0f; *passo = 904.0f; *dy = 0.0f; return;
  }
  if (s == 1) { *w = 360.0f; *h = 236.0f; *fw = 382.0f; *fh = 250.0f; *passo = 384.0f; *dy = 40.0f; return; }
  if (s == 2) { *w = 520.0f; *h = 236.0f; *fw = 551.0f; *fh = 250.0f; *passo = 544.0f; *dy = 0.0f; return; }
  *w = 420.0f; *h = 236.0f; *fw = 445.0f; *fh = 250.0f; *passo = 444.0f; *dy = 0.0f;
}

static GfxRect afRect(int i, float x0, float y) {
  float w, h, fw, fh, passo, dy;
  afMedidas(ajustes_amigos_estilo(), &w, &h, &fw, &fh, &passo, &dy);
  return (GfxRect){ x0 + (float)i * passo, y + dy, w, h };
}

static GfxRect afRectCrescido(GfxRect base, int s, float f) {
  float w, h, fw, fh, passo, dy, k = f < 0.0f ? 0.0f : f > 1.1f ? 1.1f : f;   // passa de 1 na chegada
  afMedidas(s, &w, &h, &fw, &fh, &passo, &dy);
  float cw = afLerp(w, fw, k), ch = afLerp(h, fh, k);
  return (GfxRect){ base.x + (base.w - cw) * 0.5f, base.y + (base.h - ch) * 0.5f, cw, ch };
}

static const char *afArteDeitada(const SvEvento *e) {
  if (!e) return "";
  int k = e->imdb[0] ? cat_indice_por_imdb(e->imdb) : -1;
  const CatItem *it = k >= 0 ? cat_item(k) : NULL;
  const char *u = it ? artehero_url_card_fonte(it, ajustes_hero_fonte(), ajustes_hero_arte_diferente()) : NULL;
  if (u && u[0]) return u;
  if (e->arte[0]) return e->arte;
  if (it && it->backdrop[0]) return it->backdrop;
  return e->poster;
}

static const char *afPosterUrl(const SvEvento *e) {
  if (!e) return "";
  if (e->poster[0]) return e->poster;
  int k = e->imdb[0] ? cat_indice_por_imdb(e->imdb) : -1;
  const CatItem *it = k >= 0 ? cat_item(k) : NULL;
  if (it && it->poster[0]) return it->poster;
  return e->arte;
}

static void afQuandoCurto(long long quando, char *dst, size_t tam) {
  static const char *const DIAS[7] = { "Dom", "Seg", "Ter", "Qua", "Qui", "Sex", "Sáb" };
  if (!dst || !tam) return;
  dst[0] = 0;
  if (quando <= 0) return;
  time_t agoraT = time(NULL), qT = (time_t)quando;
  long long d = (long long)agoraT - quando;
  if (d < 0) d = 0;
  if (d < 90) { snprintf(dst, tam, "%s", i18n("agora mesmo")); return; }
  if (d < 3600) {
    int m = (int)(d / 60);
    if (m < 1) m = 1;
    snprintf(dst, tam, i18n("há %d min"), m);
    return;
  }
  struct tm tq, tn;
  localtime_r(&qT, &tq);
  localtime_r(&agoraT, &tn);
  if ((tq.tm_year == tn.tm_year && tq.tm_yday == tn.tm_yday) || d < 18 * 3600) {
    int h = (int)((d + 1800) / 3600);
    if (h < 1) h = 1;
    snprintf(dst, tam, i18n("há %d h"), h);
    return;
  }
  long long diasCal = (long long)(agoraT / 86400) - (long long)(quando / 86400);
  if (diasCal <= 1 || d < 40 * 3600) {
    snprintf(dst, tam, "%s", i18n("ontem"));
    return;
  }
  if (d < 7 * 86400 && tq.tm_wday >= 0 && tq.tm_wday < 7) {
    snprintf(dst, tam, "%s", i18n(DIAS[tq.tm_wday]));
    return;
  }
  snprintf(dst, tam, "%02d/%02d", tq.tm_mday, tq.tm_mon + 1);
}

static int afDiaGrupo(const SvEvento *e, char *rot, size_t tam) {
  static const char *const DIAS[7] = { "Dom", "Seg", "Ter", "Qua", "Qui", "Sex", "Sáb" };
  if (rot && tam) rot[0] = 0;
  if (!e || e->quando <= 0) {
    if (rot && tam) snprintf(rot, tam, "%s", i18n("Recentes"));
    return 100;
  }
  time_t agoraT = time(NULL), qT = (time_t)e->quando;
  long long d = (long long)agoraT - e->quando;
  if (d < 0) d = 0;
  struct tm tq, tn;
  localtime_r(&qT, &tq);
  localtime_r(&agoraT, &tn);
  if (e->acao == SV_AGORA || (tq.tm_year == tn.tm_year && tq.tm_yday == tn.tm_yday) || d < 18 * 3600) {
    if (rot && tam) snprintf(rot, tam, "%s", i18n("Hoje"));
    return 0;
  }
  if (d < 44 * 3600) {
    if (rot && tam) snprintf(rot, tam, "%s", i18n("Ontem"));
    return 1;
  }
  if (d < 7 * 86400 && tq.tm_wday >= 0 && tq.tm_wday < 7) {
    if (rot && tam) snprintf(rot, tam, "%s", i18n(DIAS[tq.tm_wday]));
    return 2 + tq.tm_wday;
  }
  if (rot && tam) snprintf(rot, tam, "%02d/%02d", tq.tm_mday, tq.tm_mon + 1);
  return 20 + tq.tm_mon * 32 + tq.tm_mday;
}

static void afAvatarM5(GfxRect r, const char *url, const char *nome, const char *id, int aoVivo, float a) {
  GfxRect aroEscuro = { r.x - 2.0f, r.y - 2.0f, r.w + 4.0f, r.h + 4.0f };
  afCorTok(aroEscuro, NV_R_PILL, NV_C_BG_NEUTRAL, a);
  if (aoVivo) {
    float ar, ag, ab;
    ajustes_acento(&ar, &ag, &ab);
    GfxRect aroPres = { r.x - 5.0f, r.y - 5.0f, r.w + 10.0f, r.h + 10.0f };
    GfxRect apoio   = { r.x - 2.5f, r.y - 2.5f, r.w + 5.0f, r.h + 5.0f };
    gfx_cor(aroPres, 0.5f, ar, ag, ab, a);
    afCorTok(apoio, NV_R_PILL, NV_C_BG_NEUTRAL, a);
  }
  svd_avatar(r, url, nome, id, a);
}

static const char *afTituloFileiraPonte(void) {
  int s = ajustes_amigos_estilo();
  if (afCarregando()) {
    return (s == 1 || s == 2) ? i18n("Diário dos amigos") : i18n("Amigos assistindo");
  }
  if (socialvis_n_amigos() == 0 || afSemAtividade()) return i18n("Amigos assistindo");
  return s == 0 ? i18n("Em alta entre amigos") : i18n("Diário dos amigos");
}

static void afLinhaHeroPonte(char *dst, size_t tam) {
  if (!dst || !tam) return;
  dst[0] = 0;
  if (afCarregando()) return;
  if (socialvis_n_amigos() == 0 || afSemAtividade()) {
    snprintf(dst, tam, "%s", i18n("As escolhas dos seus amigos aparecem aqui"));
    return;
  }
  afMontar();
  int c = afColUlt >= 0 && afColUlt < afN ? afColUlt : 0;
  if (c >= afN) return;
  int s = ajustes_amigos_estilo();
  if (s == 0) {
    const AfGrupoB *b = &afGrupos[c];
    char p1[96], p2[96] = "";
    snprintf(p1, sizeof p1, b->nAmigos == 1 ? i18n("%d amigo assistiu") : i18n("%d amigos assistiram"),
             b->nAmigos);
    int k = b->imdb[0] ? cat_indice_por_imdb(b->imdb) : -1;
    const CatItem *ci = k >= 0 ? cat_item(k) : NULL;
    int visto = (ci && cat_visto(ci)) || socialvis_meu_estado(b->imdb, NULL, NULL, NULL) == 2;
    if (visto) {
      snprintf(p2, sizeof p2, "%s", i18n("você já assistiu"));
    } else if (b->ultTemp > 0 && b->ultEp > 0 && b->ultPessoa[0]) {
      char se[32];
      snprintf(se, sizeof se, i18n("T%dE%d"), b->ultTemp, b->ultEp);
      snprintf(p2, sizeof p2, i18n("último %s (%s)"), se, b->ultPessoa);
    } else if (b->nGostou > 0) {
      snprintf(p2, sizeof p2, b->nGostou == 1 ? i18n("%d curtiu") : i18n("%d curtiram"), b->nGostou);
    }
    if (p2[0]) snprintf(dst, tam, "%s \xc2\xb7 %s", p1, p2);
    else snprintf(dst, tam, "%s", p1);
    return;
  }
  if (s == 1) {
    const SvEvento *e = &afDiario[c];
    char nome[64], q[48];
    afPrimeiroNome(e->pessoaNome, nome, sizeof nome);
    afQuandoCurto(e->quando, q, sizeof q);
    const char *verbo = e->acao == SV_AGORA ? i18n("está vendo")
                      : e->acao == SV_INICIO ? i18n("começou") : i18n("terminou");
    char base[140];
    snprintf(base, sizeof base, "%s %s", nome, verbo);
    if (afEventoGostou(e) && q[0])
      snprintf(dst, tam, "%s \xc2\xb7 %s \xc2\xb7 %s", base, i18n("curtiu"), q);
    else if (afEventoGostou(e))
      snprintf(dst, tam, "%s \xc2\xb7 %s", base, i18n("curtiu"));
    else if (q[0])
      snprintf(dst, tam, "%s \xc2\xb7 %s", base, q);
    else
      snprintf(dst, tam, "%s", base);
    return;
  }
  {
    const SvAmigo *am = afAmigo(c);
    const SvEvento *e = afEvento(c);
    if (!am || !e) return;
    char nome[64], q[48], se[32] = "", ac[96];
    afPrimeiroNome(am->nome, nome, sizeof nome);
    afQuandoCurto(e->quando, q, sizeof q);
    if (e->temporada > 0 && e->episodio > 0)
      snprintf(se, sizeof se, i18n("T%dE%d"), e->temporada, e->episodio);
    const char *verbo = e->acao == SV_AGORA ? i18n("está vendo")
                      : e->acao == SV_INICIO ? i18n("começou") : i18n("terminou");
    if (se[0]) snprintf(ac, sizeof ac, "%s %s", verbo, se);
    else snprintf(ac, sizeof ac, "%s", verbo);
    if (q[0]) snprintf(dst, tam, "%s \xc2\xb7 %s \xc2\xb7 %s", nome, ac, q);
    else snprintf(dst, tam, "%s \xc2\xb7 %s", nome, ac);
  }
}

static float afAlturaTotalPonte(int dinamica) {
  if (dinamica && !afCarregando() && socialvis_n_amigos() > 0 && !afSemAtividade() &&
      ajustes_amigos_estilo() == 0) {
    for (int i = 0; i < afN; i++) if (afGrupos[i].temVivo) return 456.0f;
  }
  return 386.0f;
}

static int afAncoraFocoPonte(GfxRect *out) {
  if (!afTemAncora || !out) return 0;
  *out = afAncoraTela;
  return 1;
}

static const char *afArteFocoPonte(void) {
  if (afCarregando() || socialvis_n_amigos() == 0 || afSemAtividade()) return NULL;
  afMontar();
  int c = afColUlt >= 0 && afColUlt < afN ? afColUlt : 0;
  const SvEvento *e = afEvento(c);
  if (!e) return NULL;
  const char *u = afArteDeitada(e);
  return u && u[0] ? u : afPosterUrl(e);
}

static void afDesenharCartaoB(int i, GfxRect base, float f, int foco, float a);
static void afDesenharCartaoC1(int i, GfxRect base, float f, int foco, float a);
static void afDesenharCartaoC2(int i, GfxRect base, float f, int foco, float a);

static int afCartaoFocoPorCimaPonte(void) {
  if (!afTemCartaoFocoUlt || afCarregando() || socialvis_n_amigos() == 0 || afSemAtividade()) return 0;
  int cf = afColUlt;
  if (cf < 0 || cf >= afN) return 0;
  int s = ajustes_amigos_estilo();
  GfxTransforma ant = gfx_item_ini(afBaseFocoUlt, foco_vivo_toque(afFocus, cf, 1));
  if (s == 0) afDesenharCartaoB(cf, afBaseFocoUlt, afFocus[cf], 1, 1.0f);
  else if (s == 1) afDesenharCartaoC1(cf, afBaseFocoUlt, afFocus[cf], 1, 1.0f);
  else afDesenharCartaoC2(cf, afBaseFocoUlt, afFocus[cf], 1, 1.0f);
  gfx_transforma_por(ant);
  return 1;
}

static void afRegistrarPonte(void) {
  if (afPonteOk) return;
  static const M6SocialPonte P = {
    .carregando = afCarregando,
    .sem_atividade = afSemAtividade,
    .titulo_fileira = afTituloFileiraPonte,
    .linha_hero = afLinhaHeroPonte,
    .altura_total = afAlturaTotalPonte,
    .ancora_foco = afAncoraFocoPonte,
    .arte_foco = afArteFocoPonte,
    .cartao_foco_por_cima = afCartaoFocoPorCimaPonte,
  };
  m6_social_vincular(&P);
  afPonteOk = 1;
}

static void afLogoOuTituloB(const CatItem *ci, const char *titulo, GfxRect capa, float a) {
  // Logo 200x64 (contain, no canto) a 20 px da capa.
  const float pad = 20.0f, maxW = 200.0f, maxH = 64.0f;
  const char *u = ci && ci->logo[0] ? artehero_logo_sessao_larg(ci, 210.0f) : NULL;
  GLuint tl = u ? tex_obter_logo_larg(u, 210.0f) : 0;
  float asp = tl ? tex_aspecto(u) : 0.0f;
  if (tl && asp > 0.01f) {
    float w = maxW, h = w / asp;
    if (h > maxH) { h = maxH; w = h * asp; }
    GfxRect r = { capa.x + pad, capa.y + pad + (maxH - h) * 0.5f, w, h };
    if (tex_marca_escura(u) == 1) {
      gfx_tex_aspect_atual = 0.0f;
      gfx_rect(r, tl, GFX_MARCA, 0, 0, 0, 0.0f, 1, 1, 1, a);
    } else {
      gfx_logo(r, tl, a);
    }
    return;
  }
  const char *nome = titulo && titulo[0] ? titulo : (ci ? ci->titulo : "");
  if (nome && nome[0])
    txt_bloco(TXT_M6_TITULO, nome, afCanalI(NV_C_GLASS_FG, 24), afCanalI(NV_C_GLASS_FG, 16),
              afCanalI(NV_C_GLASS_FG, 8), capa.x + pad, capa.y + pad, fminf(capa.w, 445.0f) - pad * 2.0f - 110.0f,
              34.0f, a, 2);
}

static void afListaNomesB(const AfGrupoB *b, char *dst, size_t tam) {
  char n0[40] = "", n1[40] = "", n2[40] = "", base[160] = "";
  int q = b->nAmigos < AF_B_AMIGOS_MAX ? b->nAmigos : AF_B_AMIGOS_MAX;
  if (q > 0) afPrimeiroNome(b->nomes[0], n0, sizeof n0);
  if (q > 1) afPrimeiroNome(b->nomes[1], n1, sizeof n1);
  if (q > 2) afPrimeiroNome(b->nomes[2], n2, sizeof n2);
  if (b->nAmigos <= 1) snprintf(base, sizeof base, "%s", n0);
  else if (b->nAmigos == 2) snprintf(base, sizeof base, i18n("%s e %s"), n0, n1);
  else if (b->nAmigos == 3) {
    char par[96];
    snprintf(par, sizeof par, i18n("%s e %s"), n1, n2);
    snprintf(base, sizeof base, "%s, %s", n0, par);
  } else {
    snprintf(base, sizeof base, "%s, %s, %s +%d", n0, n1, n2, b->nAmigos - 3);
  }
  long long agoraS = (long long)time(NULL);
  if (b->maisNovo > 0 && agoraS - b->maisNovo < 7LL * 86400LL)
    snprintf(dst, tam, "%s \xc2\xb7 %s", base, i18n("esta semana"));
  else if (b->maisNovo > 0 && agoraS - b->maisNovo < 32LL * 86400LL)
    snprintf(dst, tam, "%s \xc2\xb7 %s", base, i18n("este mês"));
  else
    snprintf(dst, tam, "%s", base);
}

static void afDesenharCartaoB(int i, GfxRect base, float f, int foco, float a) {
  const AfGrupoB *b = &afGrupos[i];
  GfxRect capa = afRectCrescido(base, 0, afForma[i]);
#ifdef NV_AMIGOSFIL_TESTE
  afUlt[i] = capa;
#endif
  if (foco) { afFoco = capa; afAncoraTela = capa; afTemAncora = 1; }
  m6_sombra(capa, NV_R_CARD, f, a);

  int idxCat = b->imdb[0] ? cat_indice_por_imdb(b->imdb) : -1;
  const CatItem *ci = idxCat >= 0 ? cat_item(idxCat) : NULL;
  const char *u = afArteDeitada(&b->repr);
  GLuint tex = u && u[0] ? tex_obter_larg(u, base.w) : 0;
  // Os dois veus da prancha (topo 65 % ate 0,48; base de 0,36 ao pe) num degrade
  // so de quatro paradas, no mesmo fragmento da arte: 0,36 e 0,48 levam a soma
  // dos dois. Eram duas passadas a mais por cartao, e com cinco cartoes na tela
  // a Home caia de 60 para 40 fps na TCL (23/12).
  { const float pos[4] = { 0.0f, 0.36f, 0.48f, 1.0f };
    const unsigned topo = NV_C_FLOW00_HERO_SCRIM_65, pe = NV_C_FLOW00_TITLE_SCRIM;
    const unsigned cor[4] = {
      topo, (topo & ~255u) | (unsigned)((float)(topo & 255u) * (1.0f - 0.36f / 0.48f) + 0.5f),
      (pe & ~255u) | (unsigned)((float)(pe & 255u) * (0.12f / 0.64f) + 0.5f), pe };
    if (tex) gfx_arte_cover_veu(capa, tex, tex_aspecto(u), NV_R_CARD, a, 0.0f, capa.h, 4, pos, cor);
    else {
      afCorTok(capa, NV_R_CARD, NV_C_GLASS_SOLID, a);
      gfx_degrade(capa, NV_R_CARD, 0, 4, pos, cor);
    } }

  afLogoOuTituloB(ci, b->titulo, capa, a);

  int visto = (ci && cat_visto(ci)) || socialvis_meu_estado(b->imdb, NULL, NULL, NULL) == 2;
  if (visto) {
    TxtLinha lv = afTxt(TXT_M6_CAP_FORTE, i18n("Assistido"), NV_C_GLASS_FG_2);
    float pw = 10.0f + 14.0f + 4.0f + (float)lv.w + 10.0f;
    GfxRect p = { capa.x + capa.w - 16.0f - pw, capa.y + 16.0f, pw, 28.0f };
    afCorTok(p, NV_R_PILL, NV_C_GLASS_ISLAND, a);
    gfx_icone((GfxRect){ p.x + 10.0f, p.y + 7.0f, 14.0f, 14.0f }, "check",
              afCanal(NV_C_GLASS_FG_2, 24), afCanal(NV_C_GLASS_FG_2, 16), afCanal(NV_C_GLASS_FG_2, 8), a);
    afTxtEm(lv, p.x + 28.0f, p.y + (p.h - (float)lv.h) * 0.5f, a);
  }

  // Rostos de 44 num disco de 48 na cor do fundo, um a cada 32 px.
  int mostrar = b->nAmigos < 3 ? b->nAmigos : 3;
  float ay = capa.y + capa.h - 16.0f - 46.0f;
  for (int k = 0; k < mostrar; k++) {
    GfxRect av = { capa.x + 22.0f + (float)k * 32.0f, ay, 44.0f, 44.0f };
    afAvatarM5(av, b->avatares[k], b->nomes[k], b->ids[k], b->aoVivo[k], a);
  }
  if (b->nAmigos > 3) {
    char mais[16];
    snprintf(mais, sizeof mais, "+%d", b->nAmigos - 3);
    TxtLinha lm = afTxt(TXT_M6_CAP_FORTE, mais, NV_C_TEXT_PRIMARY);
    GfxRect pm = { capa.x + 20.0f + (float)mostrar * 32.0f + 14.0f, ay + 4.0f, (float)lm.w + 24.0f, 36.0f };
    afCorTok(pm, NV_R_PILL, NV_C_GLASS_SEG_ON, a);
    afTxtEm(lm, pm.x + 12.0f, pm.y + (pm.h - (float)lm.h) * 0.5f, a);
  }

  if (b->nGostou > 0) {
    char gost[48];
    snprintf(gost, sizeof gost, b->nGostou == 1 ? i18n("%d curtiu") : i18n("%d curtiram"), b->nGostou);
    TxtLinha lg = afTxt(TXT_M6_CAP_FORTE, gost, NV_C_TEXT_PRIMARY);
    float pw = 12.0f + 16.0f + 6.0f + (float)lg.w + 12.0f;
    GfxRect pg = { capa.x + capa.w - 20.0f - pw, ay + 8.0f, pw, 32.0f };
    float ar, ag, ab;
    ajustes_acento(&ar, &ag, &ab);
    afCorTok(pg, NV_R_PILL, NV_C_GLASS_ISLAND, a);
    gfx_icone((GfxRect){ pg.x + 12.0f, pg.y + 8.0f, 16.0f, 16.0f }, "aj_heart", ar, ag, ab, a);
    afTxtEm(lg, pg.x + 34.0f, pg.y + (pg.h - (float)lg.h) * 0.5f, a);
  }

  afContorno(capa, NV_R_CARD, f, a);

  // Tres linhas presas a capa, que cresce com o foco: contagem 12 px abaixo e
  // 12 px entre as linhas.
  const float tx = capa.x, tw = base.w;
  float ty = capa.y + capa.h + NV_SP_BUTTONS;
  char l1[96];
  snprintf(l1, sizeof l1, b->nAmigos == 1 ? i18n("%d amigo assistiu") : i18n("%d amigos assistiram"),
           b->nAmigos);
  TxtLinha t1 = afTxtCorta(TXT_PAPEL_BODY_L_STRONG, l1, NV_C_GLASS_FG_2, tw);
  if (f < 1.0f) afTxtEm(t1, tx, ty, a);
  if (f > 0.0f) afTxtEm(afTxtCorta(TXT_PAPEL_BODY_L_STRONG, l1, NV_C_TEXT_PRIMARY, tw), tx, ty, a * f);
  ty += (float)t1.h + NV_SP_BUTTONS;

  if (b->ultTemp > 0 && b->ultEp > 0) {
    char se[32], q[48], l2[192];
    snprintf(se, sizeof se, i18n("T%dE%d"), b->ultTemp, b->ultEp);
    afQuandoCurto(b->maisNovo, q, sizeof q);
    const char *epNome = (ci && ci->temporada == b->ultTemp && ci->episodio == b->ultEp && ci->nomeEpisodio[0])
                       ? ci->nomeEpisodio : b->repr.texto;
    if (epNome && epNome[0] && b->ultPessoa[0] && q[0])
      snprintf(l2, sizeof l2, "%s \xc2\xb7 %s \xc2\xb7 %s, %s", se, epNome, b->ultPessoa, q);
    else if (b->ultPessoa[0] && q[0])
      snprintf(l2, sizeof l2, "%s \xc2\xb7 %s, %s", se, b->ultPessoa, q);
    else
      snprintf(l2, sizeof l2, "%s", se);
    TxtLinha t2 = afTxtCorta(TXT_M6_CAP_FORTE, l2, NV_C_GLASS_FG_2, tw);
    afTxtEm(t2, tx, ty, a);
    ty += (float)t2.h + NV_SP_BUTTONS;
  }

  char l3[192];
  afListaNomesB(b, l3, sizeof l3);
  TxtLinha t3 = afTxtCorta(TXT_M6_CAP, l3, NV_C_GLASS_FG_5, tw);
  afTxtEm(t3, tx, ty, a);
  ty += (float)t3.h + NV_SP_BUTTONS;

  if (ajustes_home_layout() == HOME_LAYOUT_DINAMICA && b->temVivo && b->vivoPessoa[0]) {
    char se[32] = "", vendo[96], mins[48] = "", l4[192];
    if (b->vivoTemp > 0 && b->vivoEp > 0)
      snprintf(se, sizeof se, i18n("T%dE%d"), b->vivoTemp, b->vivoEp);
    if (se[0]) snprintf(vendo, sizeof vendo, i18n("assistindo %s agora"), se);
    else snprintf(vendo, sizeof vendo, "%s", i18n("está vendo"));
    int minVistos = b->vivoMin > 0 ? b->vivoMin : (b->vivoPct > 0 ? (b->vivoPct * 50) / 100 : 0);
    if (minVistos > 0) snprintf(mins, sizeof mins, i18n("%d min vistos"), minVistos);
    if (mins[0]) snprintf(l4, sizeof l4, "%s \xc2\xb7 %s \xc2\xb7 %s", b->vivoPessoa, vendo, mins);
    else snprintf(l4, sizeof l4, "%s \xc2\xb7 %s", b->vivoPessoa, vendo);
    TxtLinha t4 = afTxtCorta(TXT_M6_CAP_FORTE, l4, NV_C_GLASS_FG, tw);
    afTxtEm(t4, tx, ty, a);
    ty += (float)t4.h + 8.0f;
    float ar, ag, ab;
    ajustes_acento(&ar, &ag, &ab);
    float frac = b->vivoPct > 0 ? afClamp01((float)b->vivoPct / 100.0f) : 0.55f;
    afCorTok((GfxRect){ tx, ty, base.w, 4.0f }, NV_R_FLOW00_MICRO, NV_C_GLASS_FG_32, a);
    gfx_cor((GfxRect){ tx, ty, fmaxf(8.0f, base.w * frac), 4.0f }, NV_R_FLOW00_MICRO / 4.0f,
            ar, ag, ab, a);
  }
}

static void afDesenharTrilhoDiasC1(float x0, float y, int focada, int coluna, float a) {
  int i = 0;
  float ar, ag, ab;
  ajustes_acento(&ar, &ag, &ab);
  int focoGrupo = -1;
  if (afN > 0) {
    int cf = (focada && coluna >= 0 && coluna < afN) ? coluna : 0;
    focoGrupo = afDiaGrupo(&afDiario[cf], NULL, 0);
  }
  while (i < afN) {
    char rot[48];
    int g = afDiaGrupo(&afDiario[i], rot, sizeof rot);
    int fim = i;
    while (fim + 1 < afN && afDiaGrupo(&afDiario[fim + 1], NULL, 0) == g) fim++;
    float spanX = x0 - scroll + (float)i * 384.0f;
    float spanR = x0 - scroll + (float)fim * 384.0f + 360.0f;
    if (spanR > x0 + 24.0f && spanX < NV_TELA_W - 48.0f) {
      int ativo = (g == focoGrupo);
      TxtLinha l = afTxt(TXT_M6_CAP_FORTE, rot, ativo ? NV_C_GLASS_FG : NV_C_GLASS_FG_66);
      float lx = fmaxf(spanX, x0);
      float maxLx = spanR - (float)l.w - 28.0f;
      if (lx > maxLx) lx = maxLx;
      if (lx >= x0 - 40.0f && lx + 16.0f + (float)l.w <= NV_TELA_W - 48.0f) {
        if (ativo) gfx_cor((GfxRect){ lx, y + 10.0f, 8.0f, 8.0f }, 0.5f, ar, ag, ab, a);
        else afCorTok((GfxRect){ lx, y + 10.0f, 8.0f, 8.0f }, NV_R_PILL, NV_C_GLASS_FG_45, a);
        afTxtEm(l, lx + 16.0f, y + 4.0f, a);
        float rx0 = lx + 16.0f + (float)l.w + 14.0f;
        float rx1 = fminf(spanR, NV_TELA_W - 120.0f);
        if (rx1 > rx0 + 12.0f)
          afCorTok((GfxRect){ rx0, y + 14.0f, rx1 - rx0, 1.0f }, 0.0f, NV_C_GLASS_DIVIDER, a);
      }
    }
    i = fim + 1;
  }
}

// Superficie do Diario e do convite: no Vidro, $glass-row-focus em foco e
// $glass-seg em repouso, direto sobre a arte; no Solido, a folha opaca por baixo.
static void afSuperficie(GfxRect r, float f, float a) {
  if (!ajustes_vidro()) afCorTok(r, NV_R_CARD, NV_C_GLASS_SOLID, a);
  afCorTok(r, NV_R_CARD, NV_C_GLASS_SEG, a * (1.0f - f));
  afCorTok(r, NV_R_CARD, NV_C_GLASS_ROW_FOCUS, a * afClamp01(f));
}

static void afDesenharCartaoC1(int i, GfxRect base, float f, int foco, float a) {
  const SvEvento *e = &afDiario[i];
  const SvAmigo *am = afAmigo(i);
  GfxRect r = afRectCrescido(base, 1, afForma[i]);
#ifdef NV_AMIGOSFIL_TESTE
  afUlt[i] = r;
#endif
  if (foco) { afFoco = r; afAncoraTela = r; afTemAncora = 1; }
  float s = r.w / base.w;
  m6_sombra(r, NV_R_CARD, f, a);
  afSuperficie(r, f, a);

  (void)s;
  GfxRect pst = { r.x + 16.0f, r.y + 16.0f, 136.0f, 204.0f };
  pst.h = fminf(pst.h, r.h - 32.0f);
  const char *pu = afPosterUrl(e);
  GLuint pt = pu && pu[0] ? tex_obter_larg(pu, 140.0f) : 0;
  if (pt) gfx_arte_cover(pst, pt, tex_aspecto(pu), NV_R_COMPACT, 0, a);
  else afCorTok(pst, NV_R_COMPACT, NV_C_GLASS_SOLID, a);

  const char *pnome = e->pessoaNome[0] ? e->pessoaNome : (am ? am->nome : "");
  const char *pid   = e->pessoaId[0] ? e->pessoaId : (am ? am->id : pnome);
  const char *pav   = e->pessoaAvatar[0] ? e->pessoaAvatar : (am ? am->avatar : "");
  GfxRect av = { pst.x + 94.0f, pst.y + 162.0f, 44.0f, 44.0f };
  afAvatarM5(av, pav, pnome, pid, e->acao == SV_AGORA, a);

  const float fimTexto = r.y + r.h - 16.0f;
  float tx = r.x + 168.0f, tw = afRectCrescido(base, 1, f).w - 16.0f - 168.0f;   // a luz nao passa do ponto
  float ty = r.y + 16.0f;
  char curto[48], acao[128];
  afPrimeiroNome(pnome, curto, sizeof curto);
  const char *verbo = e->acao == SV_AGORA ? i18n("está vendo")
                    : e->acao == SV_INICIO ? i18n("começou") : i18n("terminou");
  snprintf(acao, sizeof acao, "%s %s", curto, verbo);
  TxtLinha t1 = afTxtCorta(TXT_PAPEL_BODY_L_STRONG, acao, NV_C_TEXT_PRIMARY, tw);
  afTxtEm(t1, tx, ty, a);
  ty += (float)t1.h + 6.0f;

  char tit[192];
  if (e->temporada > 0 && e->episodio > 0) {
    char se[32];
    snprintf(se, sizeof se, i18n("T%dE%d"), e->temporada, e->episodio);
    snprintf(tit, sizeof tit, "%s \xc2\xb7 %s", e->titulo, se);
  } else {
    snprintf(tit, sizeof tit, "%s", e->titulo);
  }
  { float hTit = 0.0f;
    for (int k = f >= 1.0f; k <= (f > 0.0f); k++) {
      const unsigned ct = k ? NV_C_TEXT_PRIMARY : NV_C_GLASS_FG_2;
      hTit = txt_bloco(TXT_PAPEL_BODY_L, tit, afCanalI(ct, 24), afCanalI(ct, 16), afCanalI(ct, 8),
                       tx, ty, tw, 27.0f, a * (k ? f : 1.0f) * afCanal(ct, 0), 2);
    }
    ty += hTit + 6.0f; }

  if (afEventoGostou(e)) {
    float ar, ag, ab;
    ajustes_acento(&ar, &ag, &ab);
    TxtLinha lg = afTxtCorta(TXT_M6_CAP, i18n("curtiu"), NV_C_GLASS_FG_2, tw - 22.0f);
    gfx_icone((GfxRect){ tx, ty + ((float)lg.h - 16.0f) * 0.5f, 16.0f, 16.0f }, "aj_heart", ar, ag, ab, a);
    afTxtEm(lg, tx + 22.0f, ty, a);
  }

  char q[48];
  afQuandoCurto(e->quando, q, sizeof q);
  if (q[0]) {
    TxtLinha tq = afTxtCorta(TXT_M6_CAP, q, NV_C_GLASS_FG_5, tw);
    afTxtEm(tq, tx, fimTexto - (float)tq.h, a);
  }

  afContorno(r, NV_R_CARD, f, a);
}

static void afDesenharCartaoC2(int i, GfxRect base, float f, int foco, float a) {
  const SvAmigo *am = afAmigo(i);
  const SvEvento *e = afEvento(i);
  GfxRect r = afRectCrescido(base, 2, afForma[i]);
#ifdef NV_AMIGOSFIL_TESTE
  afUlt[i] = r;
#endif
  if (foco) { afFoco = r; afAncoraTela = r; afTemAncora = 1; }
  if (!am || !e) return;
  float s = r.w / base.w;
  m6_sombra(r, NV_R_CARD, f, a);
  afSuperficie(r, f, a);

  (void)s;
  GfxRect av = { r.x + 22.0f, r.y + 22.0f, 44.0f, 44.0f };
  afAvatarM5(av, am->avatar, am->nome, am->id, am->agora || e->acao == SV_AGORA, a);

  float hx = r.x + 80.0f, hw = afRectCrescido(base, 2, f).w - 20.0f - 80.0f;
  TxtLinha tn = afTxtCorta(TXT_PAPEL_BODY_L_STRONG, am->nome, NV_C_TEXT_PRIMARY, hw);
  afTxtEm(tn, hx, r.y + 20.0f, a);

  char q[48], ult[96] = "";
  afQuandoCurto(e->quando, q, sizeof q);
  if (q[0]) snprintf(ult, sizeof ult, i18n("Última atividade %s"), q);
  if (ult[0]) {
    TxtLinha tu = afTxtCorta(TXT_M6_CAP, ult, NV_C_GLASS_FG_5, hw);
    afTxtEm(tu, hx, r.y + 49.0f, a);
  }

  GfxRect p0 = { r.x + 20.0f, r.y + 84.0f, 88.0f, 132.0f };
  const char *pu0 = afPosterUrl(e);
  GLuint pt0 = pu0 && pu0[0] ? tex_obter_larg(pu0, 100.0f) : 0;
  if (pt0) gfx_arte_cover(p0, pt0, tex_aspecto(pu0), NV_R_COMPACT, 0, a);
  else afCorTok(p0, NV_R_COMPACT, NV_C_GLASS_SOLID, a);
  afAnelTok(p0, NV_R_COMPACT, NV_BORDER_FLOW00_HAIRLINE, NV_C_GLASS_FG_3, a);

  // Ate duas capas de contexto, a 262 e 338 px da capa principal, a 70%.
  int ctxIdx[2] = { -1, -1 }, nCtx = 0;
  for (int j = 0; j < am->nTit && nCtx < 2; j++) {
    if (j == afItens[i].titulo || !afEventoElegivel(&am->tit[j])) continue;
    ctxIdx[nCtx++] = j;
  }
  for (int k = 0; k < nCtx; k++) {
    GfxRect pk = { p0.x + 262.0f + (float)k * 76.0f, p0.y, 64.0f, 96.0f };
    const char *puk = afPosterUrl(&am->tit[ctxIdx[k]]);
    GLuint ptk = puk && puk[0] ? tex_obter_larg(puk, 80.0f) : 0;
    if (ptk) gfx_arte_cover(pk, ptk, tex_aspecto(puk), NV_R_COMPACT, 0, 0.7f * a);
    else afCorTok(pk, NV_R_COMPACT, NV_C_GLASS_SOLID, 0.7f * a);
  }

  float tx = p0.x + 100.0f;
  float tw = nCtx ? 150.0f : hw - 40.0f;
  float ty = p0.y;
  ty += txt_bloco(TXT_PAPEL_BODY_L_STRONG, e->titulo, afCanalI(NV_C_TEXT_PRIMARY, 24), afCanalI(NV_C_TEXT_PRIMARY, 16),
                  afCanalI(NV_C_TEXT_PRIMARY, 8), tx, ty, tw, 27.0f, a, 2) + 4.0f;

  char st[128], se[32] = "";
  if (e->temporada > 0 && e->episodio > 0)
    snprintf(se, sizeof se, i18n("T%dE%d"), e->temporada, e->episodio);
  const char *verbo = e->acao == SV_AGORA ? i18n("está vendo")
                    : e->acao == SV_INICIO ? i18n("começou") : i18n("terminou");
  if (se[0] && afEventoGostou(e))
    snprintf(st, sizeof st, "%s \xc2\xb7 %s \xc2\xb7 %s", se, verbo, i18n("curtiu"));
  else if (se[0])
    snprintf(st, sizeof st, "%s \xc2\xb7 %s", se, verbo);
  else if (afEventoGostou(e))
    snprintf(st, sizeof st, "%s \xc2\xb7 %s", verbo, i18n("curtiu"));
  else
    snprintf(st, sizeof st, "%s", verbo);
  TxtLinha ts = afTxtCorta(TXT_M6_CAP, st, NV_C_GLASS_FG_2, tw);
  afTxtEm(ts, tx, ty, a);

  afContorno(r, NV_R_CARD, f, a);
}

static void afDesenharVazioM5(float x0, float y, int focada, int semAtiv, float a) {
  // O convite cresce PARA A DIREITA: a borda esquerda continua na coluna do
  // conteudo (IgzdA: 933x250 em x 120; p3X785: 880x236 no mesmo x).
  GfxRect base = { x0, y, 880.0f, 236.0f };
  float f = afFocus[0];
  GfxRect r = afRectCrescido(base, 0, afForma[0]);
  r.x = base.x; r.y = base.y;
#ifdef NV_AMIGOSFIL_TESTE
  afUlt[0] = r;
#endif
  if (focada) { afFoco = r; afAncoraTela = r; afTemAncora = 1; }
  m6_sombra(r, NV_R_CARD, f, a);
  afSuperficie(r, f, a);

  // Tres rostos fantasma de 80: $profile-1, $profile-3 e $profile-6.
  static const unsigned COR_FANTASMA[3] = { NV_C_PROFILE_1, NV_C_PROFILE_3, NV_C_PROFILE_6 };
  static const float OPAC[3] = { 0.35f, 0.5f, 0.65f }, DX[3] = { 0.0f, 60.0f, 120.0f },
                     DY[3] = { 20.0f, 0.0f, 20.0f };
  float cy = r.y + (r.h - 120.0f) * 0.5f;
  for (int k = 0; k < 3; k++) {
    GfxRect c = { r.x + 28.0f + DX[k], cy + DY[k], 80.0f, 80.0f };
    afCorTok(c, NV_R_PILL, COR_FANTASMA[k], OPAC[k] * a);
    afAnelTok(c, NV_R_PILL, NV_BORDER_FLOW00_FIELD, NV_C_BG_NEUTRAL, OPAC[k] * a);
    gfx_icone((GfxRect){ c.x + 23.0f, c.y + 23.0f, 34.0f, 34.0f }, "aj_user",
              afCanal(NV_C_TEXT_PRIMARY, 24), afCanal(NV_C_TEXT_PRIMARY, 16),
              afCanal(NV_C_TEXT_PRIMARY, 8), fminf(1.0f, OPAC[k] + 0.2f) * a);
  }

  // Titulo, frase (ate duas linhas), acao de 48 e codigo, com 8 px entre eles
  // e o bloco centrado na altura do cartao.
  float tx = r.x + 268.0f, tw = afRectCrescido(base, 0, f).w - 28.0f - 268.0f;
  const char *tit = semAtiv ? i18n("Sem atividade recente") : i18n("Adicione amigos");
  const char *sub = semAtiv ? i18n("Quando seus amigos assistirem algo, aparece aqui.")
                            : i18n("Veja o que eles estão assistindo e escolha o próximo título por eles.");
  const char *cta = semAtiv ? i18n("OK · ver amigos") : i18n("OK · adicionar um amigo");
  const char *cod = afCodigoForcado[0] ? afCodigoForcado : recomenda_meu_codigo();
  char c2[96] = "";
  if (!semAtiv && cod && cod[0]) snprintf(c2, sizeof c2, i18n("Seu código: %s"), cod);
  TxtLinha t1 = afTxtCorta(TXT_M6_TITULO, tit, NV_C_TEXT_PRIMARY, tw);
  // A quebra vale a largura do repouso: a frase nao muda de linha com o foco.
  const float wFrase = base.w - 268.0f - 28.0f;
  float hFrase = txt_bloco_corta(TXT_M6_CORPO, sub, 255, 255, 255, -1, 0, wFrase, 26.0f, 0.0f, 2);
  TxtLinha tc = c2[0] ? afTxtCorta(TXT_M6_CAP, c2, NV_C_GLASS_FG_5, tw) : (TxtLinha){ 0 };
  float total = (float)t1.h + 8.0f + hFrase + 8.0f + 48.0f + (c2[0] ? 8.0f + (float)tc.h : 0.0f);
  float ty = r.y + (r.h - total) * 0.5f;
  afTxtEm(t1, tx, ty, a);
  ty += (float)t1.h + 8.0f;
  txt_bloco_corta(TXT_M6_CORPO, sub, afCanalI(NV_C_GLASS_FG_2, 24), afCanalI(NV_C_GLASS_FG_2, 16),
                  afCanalI(NV_C_GLASS_FG_2, 8), tx, ty, wFrase, 26.0f, afCanal(NV_C_GLASS_FG_2, 0) * a, 2);
  ty += hFrase + 8.0f;

  // A pilula acende com a mola do cartao, e a tinta vira com ela.
  const float tinta = modal21_tinta(f);
  const unsigned sobre = (ajustes_tinta_sobre_acento() << 8) | 255u;
  TxtLinha tb = afTxt(TXT_PAPEL_LABEL_S, cta, NV_C_TEXT_PRIMARY), ts = tinta > 0.0f ? afTxt(TXT_PAPEL_LABEL_S, cta, sobre) : tb;
  GfxRect pil = { tx, ty, 20.0f + 20.0f + 8.0f + (float)tb.w + 20.0f, 48.0f };
  if (f < 1.0f) {
    afCorTok(pil, NV_R_PILL, NV_C_GLASS_CHIP, a * (1.0f - f));
    afAnelTok(pil, NV_R_PILL, NV_BORDER_FLOW00_HAIRLINE, NV_C_GLASS_DIVIDER, a * (1.0f - f));
  }
  if (f > 0.0f) {
    float ar, ag, ab;
    ajustes_acento(&ar, &ag, &ab);
    gfx_cor(pil, 0.5f, ar, ag, ab, a * f);
  }
  for (int k = 0; k < 2; k++) {
    const float ka = a * (k ? tinta : 1.0f - tinta);
    const unsigned c = k ? sobre : NV_C_TEXT_PRIMARY;
    if (ka <= 0.0f) continue;
    gfx_icone((GfxRect){ pil.x + 20.0f, pil.y + 14.0f, 20.0f, 20.0f }, semAtiv ? "aj_users" : "aj_user-plus",
              afCanal(c, 24), afCanal(c, 16), afCanal(c, 8), ka);
    afTxtEm(k ? ts : tb, pil.x + 48.0f, pil.y + (pil.h - (float)tb.h) * 0.5f, ka);
  }
  if (c2[0]) afTxtEm(tc, tx, ty + 48.0f + 8.0f, a);

  afContorno(r, NV_R_CARD, f, a);
}

static void afBarraEsq(GfxRect r, float raioPx, float a) {
  afCorTok(r, raioPx, NV_C_GLASS_CHIP, a);
}

static void afCartaoEsq(GfxRect r, float a) {
  float raio = NV_R_CARD / r.h;
  gfx_esqueleto(r, raio, afCanal(NV_C_GLASS_SOLID, 24), afCanal(NV_C_GLASS_SOLID, 16),
                afCanal(NV_C_GLASS_SOLID, 8), a);
  afAnelTok(r, NV_R_CARD, NV_BORDER_FLOW00_HAIRLINE, NV_C_GLASS_DIVIDER, a);
}

static void afDesenharCarregandoM5(float x0, float y, float a) {
  int s = ajustes_amigos_estilo();
  if (s == 1) {
    for (int k = 0; k < 5; k++) {
      float cx = x0 + (float)k * 384.0f;
      if (cx > NV_TELA_W) break;
      afBarraEsq((GfxRect){ cx, y + 10.0f, 108.0f, 6.0f }, NV_R_PILL, 0.7f * a);
      GfxRect r = { cx, y + 40.0f, 360.0f, 236.0f };
      afCartaoEsq(r, a);
      afBarraEsq((GfxRect){ r.x + 16.0f, r.y + 22.0f, 128.0f, 192.0f }, NV_R_COMPACT, 0.75f * a);
      afBarraEsq((GfxRect){ r.x + 162.0f, r.y + 28.0f, 136.0f, 16.0f }, NV_R_PILL, 0.85f * a);
      afBarraEsq((GfxRect){ r.x + 162.0f, r.y + 56.0f, 108.0f, 12.0f }, NV_R_PILL, 0.6f * a);
      afBarraEsq((GfxRect){ r.x + 162.0f, r.y + 196.0f, 64.0f, 12.0f }, NV_R_PILL, 0.5f * a);
    }
    return;
  }
  if (s == 2) {
    for (int k = 0; k < 4; k++) {
      float cx = x0 + (float)k * 544.0f;
      if (cx > NV_TELA_W) break;
      GfxRect r = { cx, y, 520.0f, 236.0f };
      afCartaoEsq(r, a);
      afBarraEsq((GfxRect){ r.x + 20.0f, r.y + 18.0f, 44.0f, 44.0f }, NV_R_PILL, 0.8f * a);
      afBarraEsq((GfxRect){ r.x + 78.0f, r.y + 22.0f, 112.0f, 16.0f }, NV_R_PILL, 0.85f * a);
      afBarraEsq((GfxRect){ r.x + 78.0f, r.y + 46.0f, 144.0f, 12.0f }, NV_R_PILL, 0.55f * a);
      afBarraEsq((GfxRect){ r.x + 20.0f, r.y + 84.0f, 88.0f, 132.0f }, NV_R_BADGE, 0.75f * a);
      afBarraEsq((GfxRect){ r.x + 122.0f, r.y + 96.0f, 124.0f, 16.0f }, NV_R_PILL, 0.8f * a);
      afBarraEsq((GfxRect){ r.x + 122.0f, r.y + 122.0f, 92.0f, 12.0f }, NV_R_PILL, 0.55f * a);
      afBarraEsq((GfxRect){ r.x + 360.0f, r.y + 98.0f, 64.0f, 96.0f }, NV_R_BADGE, 0.65f * a);
      afBarraEsq((GfxRect){ r.x + 436.0f, r.y + 98.0f, 64.0f, 96.0f }, NV_R_BADGE, 0.65f * a);
    }
    return;
  }
  for (int k = 0; k < 4; k++) {
    float cx = x0 + (float)k * 444.0f;
    if (cx > NV_TELA_W) break;
    GfxRect r = { cx, y, 420.0f, 236.0f };
    afCartaoEsq(r, a);
    for (int j = 0; j < 3; j++)
      afBarraEsq((GfxRect){ r.x + 18.0f + (float)j * 26.0f, r.y + 184.0f, 36.0f, 36.0f }, NV_R_PILL, 0.85f * a);
    afBarraEsq((GfxRect){ cx, y + 252.0f, 194.0f, 18.0f }, NV_R_PILL, 0.8f * a);
    afBarraEsq((GfxRect){ cx, y + 280.0f, 268.0f, 12.0f }, NV_R_PILL, 0.55f * a);
    afBarraEsq((GfxRect){ cx, y + 302.0f, 152.0f, 12.0f }, NV_R_PILL, 0.45f * a);
  }
}

static void afDesenharBrilhosM5(float x0, float y, float corte, int focada, int cf, float a) {
  int s = ajustes_amigos_estilo();
  int bc[4] = { -1, -1, -1, -1 };
  float bf[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
  for (int i = 0; i < afN && i < AF_FEED_MAX; i++) {
    float p = (focada && i == cf) ? 2.0f : afBriA[i];
    if (p <= 0.004f) continue;
    for (int k = 0; k < 4; k++) {
      if (p > bf[k]) {
        for (int m = 3; m > k; m--) { bc[m] = bc[m - 1]; bf[m] = bf[m - 1]; }
        bc[k] = i; bf[k] = p;
        break;
      }
    }
  }
  if (bc[0] < 0) return;
  if (focada) gfx_recorte(0.0f, 0.0f, NV_TELA_W, NV_TELA_H);
  for (int k = 3; k >= 0; k--) {
    int idx = bc[k];
    if (idx < 0) continue;
    float ba = afBriA[idx];
    if (ba <= 0.004f) continue;
    GfxRect base = afRect(idx, x0 - scroll, y);
    if (base.x > NV_TELA_W + 120.0f || base.x + base.w < -120.0f) continue;
    GfxRect capa = afRectCrescido(base, s, afForma[idx]);
    GfxRect capaFoco = afRectCrescido(base, s, 1.0f);
    const SvEvento *e = afEvento(idx);
    const char *u = s == 0 ? afArteDeitada(e) : afPosterUrl(e);
    if ((!u || !u[0]) && e) u = afArteDeitada(e);
    GLuint tex = u && u[0] ? tex_obter_larg(u, s == 0 ? base.w : 160.0f) : 0;
    if (tex) m6_brilho_estavel(capa, capaFoco, tex, tex_aspecto(u), ba * a);
  }
  if (focada) gfx_recorte(0.0f, corte, NV_TELA_W, NV_TELA_H - corte);
}

static void afAtualizar(float dt, int focada, int *colunaP) {
  afRegistrarPonte();
  int red = ajustes_animacoes_reduzidas();
  if (afCarregando()) {
    afFocadaUlt = 0; afColUlt = 0;
    if (colunaP) *colunaP = 0;
    return;
  }
  int changed = afRev != socialvis_revisao() && afEstilo == ajustes_amigos_estilo();
  afMontar();
  int c = colunaP ? *colunaP : 0;
  if (changed && (afId[0] || afImdb[0]) && colunaP) {
    for (int i = 0; i < afN; i++) {
      const SvAmigo *a = afAmigo(i);
      const SvEvento *e = afEvento(i);
      if (afEstilo == 0 && e && !strcmp(e->imdb, afImdb)) { c = i; break; }
      if (afEstilo == 2 && a && !strcmp(a->id, afId)) { c = i; break; }
      if (a && !strcmp(a->id, afId) && !strcmp(e ? e->imdb : "", afImdb)) { c = i; break; }
    }
  }
  int total = (socialvis_n_amigos() == 0 || afN <= 0) ? 1 : afN;
  int max = total > 0 ? total - 1 : 0;
  if (c < 0) c = 0;
  if (c > max) c = max;
  if (colunaP) *colunaP = c;
  dentro = -1;
  afFocadaUlt = focada;
  afColUlt = c;

  if (focada && c < afN) {
    const SvAmigo *a = afAmigo(c);
    const SvEvento *e = afEvento(c);
    snprintf(afId, sizeof afId, "%s", a ? a->id : "");
    snprintf(afImdb, sizeof afImdb, "%s", e ? e->imdb : "");
  } else if (focada) {
    afId[0] = afImdb[0] = 0;
  }

  for (int i = 0; i < total && i < AF_FEED_MAX; i++) {
    float target = (focada && i == c) ? 1.0f : 0.0f;
    afFocus[i] = red ? target : anim_mola(afFocus[i], target, dt, NV_MOTION_FOCUS_K);
    if (red) afForma[i] = afFormaV[i] = 0.0f;
    else afForma[i] = anim_foco_forma(&afFormaV[i], afForma[i], target > 0.0f, dt);
    if (red) {
      float passo = dt * 1000.0f / (float)NV_MOTION_FADE_REDUCED_MS;
      float d = target - afBriA[i];
      afBriA[i] += anim_clamp(d, -passo, passo);
    } else {
      afBriA[i] = afFocus[i];
    }
  }
  for (int i = total; i < AF_FEED_MAX; i++) afFocus[i] = afBriA[i] = afForma[i] = afFormaV[i] = 0.0f;

  if (ultX0 >= 0.0f && focada && afN > 0 && socialvis_n_amigos() > 0
#ifdef NV_TOUCH_UI
      && !toquerol_livre(&toque)
#endif
  ) {
    float w, h, fw, fh, passo, dy;
    afMedidas(ajustes_amigos_estilo(), &w, &h, &fw, &fh, &passo, &dy);
    GfxRect r = afRect(c, ultX0, 0.0f);
    float folga = (fw - w) * 0.5f;
    float dir = (m6_ativo() ? M6_X_DIR : amigosfilDireita()) - folga;
    float esq = ultX0 + folga;
    float alvo = afScrollTarget;
    if (r.x - alvo < esq) alvo = r.x - esq;
    if (r.x + r.w - alvo > dir) alvo = r.x + r.w - dir;
    if (alvo < 0.0f) alvo = 0.0f;
    afScrollTarget = alvo;
  } else if (socialvis_n_amigos() == 0 || afN <= 0) {
    afScrollTarget = 0.0f;
  }

#ifdef NV_TOUCH_UI
  if (!toquerol_livre(&toque))
#endif
    scroll = anim_mola2_reduzida(&vScroll, scroll, afScrollTarget, dt, NV_MOLA2_SCROLL, red);
}

static void afDesenhar(float x0, float y, float corte, int focada, int coluna, Uint32 agora) {
  (void)agora;
  afRegistrarPonte();
  afFoco = (GfxRect){ 0 };
  if (focada) { afTemAncora = 0; afTemCartaoFocoUlt = 0; }
  float alfa = gfx_opacidade_grupo;

  if (afCarregando()) {
    afDesenharCarregandoM5(x0, y, alfa);
    return;
  }

  afMontar();
  int vazio = (socialvis_n_amigos() == 0);
  int semAtiv = (!vazio && afN <= 0);

#ifdef NV_TOUCH_UI
  float toqueDir = m6_ativo() ? M6_X_DIR : amigosfilDireita();
  float maxX = 0.0f;
  for (int i = 0; i < afN; i++) {
    GfxRect r = afRect(i, x0, y);
    maxX = fmaxf(maxX, r.x + r.w - toqueDir);
  }
  float toqueTop = fmaxf(y, corte), toqueBase = fminf(y + ultAlt, NV_TELA_H);
  toquerol_vincular(&toque, (GfxRect){ x0, toqueTop, fmaxf(0.0f, toqueDir - x0), fmaxf(0.0f, toqueBase - toqueTop) },
                    gfx_escala(), 0.0f, (vazio || semAtiv) ? 0.0f : maxX, 0, &scroll);
  if (vazio || semAtiv)
    alvoToqueFixo((GfxRect){ x0, y, 880.0f, 236.0f }, corte, 0, -1);
#endif

  if (vazio || semAtiv) {
    afDesenharVazioM5(x0, y, focada, semAtiv, alfa);
    return;
  }

  int s = ajustes_amigos_estilo();
  int cf = (focada && coluna >= 0 && coluna < afN) ? coluna : -1;

  afDesenharBrilhosM5(x0, y, corte, focada, cf, alfa);
  if (s == 1) afDesenharTrilhoDiasC1(x0, y, focada, coluna, alfa);

  for (int i = 0; i < afN; i++) {
    if (i == cf) continue;
    GfxRect r = afRect(i, x0 - scroll, y);
    if (r.x + r.w < -40.0f || r.x > NV_TELA_W + 40.0f) continue;
#ifdef NV_TOUCH_UI
    alvoToque(r, corte, i, -1);
#endif
    if (s == 0) afDesenharCartaoB(i, r, afFocus[i], 0, 1.0f);
    else if (s == 1) afDesenharCartaoC1(i, r, afFocus[i], 0, 1.0f);
    else afDesenharCartaoC2(i, r, afFocus[i], 0, 1.0f);
  }

  if (cf >= 0 && cf < afN) {
    GfxRect rf = afRect(cf, x0 - scroll, y);
    afBaseFocoUlt = rf;
    afTemCartaoFocoUlt = 1;
#ifdef NV_TOUCH_UI
    alvoToque(rf, corte, cf, -1);
#endif
    // O OK afunda o cartao inteiro, como nos cartazes da Home.
    GfxTransforma ant = gfx_item_ini(rf, foco_vivo_toque(afFocus, cf, 1));
    if (s == 0) afDesenharCartaoB(cf, rf, afFocus[cf], 1, 1.0f);
    else if (s == 1) afDesenharCartaoC1(cf, rf, afFocus[cf], 1, 1.0f);
    else afDesenharCartaoC2(cf, rf, afFocus[cf], 1, 1.0f);
    gfx_transforma_por(ant);
  }
}

#ifdef NV_AMIGOSFIL_TESTE
#include <assert.h>
int amigosfil_teste_cartao(int i, GfxRect *r) {
  int total = (socialvis_n_amigos() == 0 || afN <= 0) ? 1 : afN;
  if (i < 0 || i >= total || afUlt[i].w <= 0.0f) return -1;
  *r = afUlt[i];
  return (socialvis_n_amigos() > 0 && afN > 0 && afEvento(i) != NULL) ? 1 : 0;
}
void amigosfil_teste_conferir(int w, int h) {
  if (afCarregando()) return;
  assert(afEstilo == ajustes_amigos_estilo());
  int total = (socialvis_n_amigos() == 0 || afN <= 0) ? 1 : afN;
  for (int i = 0; i < total; i++) {
    GfxRect r = afRect(i, ultX0, 0.0f);
    assert(r.w > 0.0f && r.w < (float)w && r.h > 0.0f && r.h < (float)h);
  }
  if (afFoco.w > 0.0f) {
    assert(afFoco.x >= 0.0f && afFoco.y >= 0.0f);
    assert(afFoco.x + afFoco.w <= (float)w && afFoco.y + afFoco.h <= (float)h);
  }
}
#endif
