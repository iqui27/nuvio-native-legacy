// A PECA DO SENSE NA DOCK (Fluxo 13, quadros 18 e 19). Incluido por salvospainel.c.
//
// Uma linha que responde, um apoio, uma peca e ate tres botoes. O conteudo vem
// pronto de sensepeca.h; aqui moram o desenho, o foco, a chegada e as acoes.
//
// A CHEGADA cabe em 460 ms e nada viaja: a altura parte da pose atual, a frase
// velha sai em 80 ms, a peca sobe 24 px a partir de 120 e os botoes fecham a conta.
// Uma tecla no meio acende o foco na hora; a chegada termina por baixo.
#define PC_Y0        264.0f
#define PC_GRADE_W   212.0f
#define PC_GRADE_H   318.0f
#define PC_GRADE_PASSO 242.0f
#define PC_LINHA_H   84.0f
#define PC_VAO       8.0f
#define PC_ENTRE     20.0f
#define PC_FRASE_SAI 80.0f
#define PC_FRASE_ENTRA 160.0f
#define PC_PECA_EM   120.0f
#define PC_PECA_MS   200.0f
#define PC_BOTAO_EM  260.0f
#define PC_FOCO_EM   320u
#define PC_CHEGA_MS  460u
#define PC_DEMORA_MS 3000u

enum { PZ_PAST = 0, PZ_ITEM, PZ_BOT, PZ_N };
static int      pcZona, pcCol[PZ_N], pcRitmo = 1, pcLugar, pcJa;
static float    pcRol, pcRolV, pcAntRol;
static Uint32   pcT;
static PecaResposta pcAnt;           // a peca que sai quando outra pergunta chega
static char     pcDepois[200];       // "Fica depois de Continuar assistindo."
static Uint32   pcDepoisEm;
static PecaItem pcItemPedido;
static int      pcAcaoPedida;

// ---- o que tem foco --------------------------------------------------------------
static int pcHoriz(const PecaResposta *p) { return p->tipo == PCT_CARTAZES || p->tipo == PCT_PESSOAS; }
static int pcNItens(const PecaResposta *p) {
  int teto = p->tipo == PCT_CENA ? 2 : p->tipo == PCT_PESSOA_TITULOS ? 3 : p->tipo == PCT_TEMPORADAS ? 1 : p->tipo == PCT_LINHAS ? 6 : PC_ITENS;
  return p->nItens < teto ? p->nItens : teto;
}
static int pcNBot(const PecaResposta *p) { return p == &respR.peca && pcLugar ? 3 : p->nBot; }
static int pcConta(int z) {
  const PecaResposta *p = &respR.peca;
  return z == PZ_PAST ? p->nPast : z == PZ_BOT ? pcNBot(p) : p->tipo == PCT_FILEIRA ? 0 : pcNItens(p);
}
// Na cena os botoes moram dentro da imagem, acima das linhas.
static int pcZonaEm(int k) {
  static const int N[3] = { PZ_PAST, PZ_ITEM, PZ_BOT }, C[3] = { PZ_PAST, PZ_BOT, PZ_ITEM };
  return (respR.peca.tipo == PCT_CENA ? C : N)[k];
}
static int pcVizinha(int dir) {
  int k = 0;
  while (k < 3 && pcZonaEm(k) != pcZona) k++;
  for (k += dir; k >= 0 && k < 3; k += dir) if (pcConta(pcZonaEm(k))) return pcZonaEm(k);
  return -1;
}
// O foco nasce na resposta, nao na pastilha: ela so corrige o pedido.
static int pcPrimeira(void) {
  for (int k = 1; k < 3; k++) if (pcConta(pcZonaEm(k))) return pcZonaEm(k);
  return PZ_PAST;
}
static int pcTemFoco(void) { return respEst == RESP_PECA && (pcConta(PZ_PAST) || pcConta(PZ_ITEM) || pcConta(PZ_BOT)); }
static int pcAceso(void) {
  return respEst == RESP_PECA && (pcJa || ajustes_animacoes_reduzidas() || SDL_GetTicks() - pcT >= PC_FOCO_EM);
}
static float pcPeso(int z, int i, int vivo) {
  static char dono;
  if (!vivo) return 0.0f;
  return foco_vivo(&dono, z * 32 + i, aberto && foco == 1 && pcAceso() && pcZona == z && pcCol[z] == i);
}
static void pcMarcaBotao(void) { respCol = pcZona == PZ_BOT && pcAceso() ? pcCol[PZ_BOT] : -1; }

// ---- medidas ---------------------------------------------------------------------
typedef struct { float past, peca, item, bot, fim; } PcGeo;
static PcGeo pcMedir(const PecaResposta *p) {
  PcGeo g = { PC_Y0, PC_Y0 + (p->nPast ? 68.0f : 0.0f), 0.0f, 0.0f, 0.0f };
  int n = pcNItens(p), nb = pcNBot(p);
  float h = 0.0f;
  g.item = g.peca;
  switch (p->tipo) {
    case PCT_CENA:
      g.bot = g.peca + 352.0f; g.item = g.peca + 456.0f;
      g.fim = n ? g.item + (float)n * (PC_LINHA_H + PC_VAO) - PC_VAO : g.peca + 436.0f;
      return g;
    case PCT_CARTAZES: case PCT_PESSOAS: h = 424.0f; break;
    case PCT_PESSOA_TITULOS: h = 328.0f; break;
    case PCT_FILEIRA: h = 312.0f; break;
    case PCT_TEMPORADAS: g.item = g.peca + 128.0f; h = n ? 128.0f + PC_LINHA_H : 108.0f; break;
    default: h = n ? (float)n * (PC_LINHA_H + PC_VAO) - PC_VAO : 0.0f; break;
  }
  g.bot = g.peca + h + (h > 0.0f ? PC_ENTRE : 0.0f);
  g.fim = nb ? g.bot + 56.0f : h > 0.0f ? g.peca + h : g.peca - PC_ENTRE;
  return g;
}
static float pcAltura(void) { return respEst == RESP_PECA ? pcMedir(&respR.peca).fim - PC_Y0 : 0.0f; }

// ---- pedir e chegar --------------------------------------------------------------
static void pcGuardarVelha(void) {
  if (respEst == RESP_PECA) { pcAnt = respR.peca; pcAntRol = pcRol; pcTemAnt = 1; }
  else if (!pcPens) { pcTemAnt = 0; pcCabSeco = 1; trocaCorpo(); }
}
// Chamado logo depois de pedir ao motor. 1 = quem responde e a peca, e a Dock ja mudou.
static PecaResposta pcBase;   // a resposta de onde a pessoa foi tocada
static int pcBaseTem, pcBaseCol;
static int pcPediu(void) {
  int s = senseacao_peca_pensando(&pcPed);
  pcBaseTem = 0;
  if (!s) { pcTemAnt = 0; return 0; }
  pcGuardarVelha();
  if (s == 2) { (void)senseacao_overlay_estado(&respR); pcChegou(); }
  else { senseRespMudar(RESP_PENSANDO); pcPens = 1; respCol = -1; }
  foco = 1;
  if (s == 1) pilRecolher();
  return 1;
}
static void pcPedir(const PecaPedido *q) {
  PecaPedido p = *q;
  int base = pcBaseTem && p.quer != PQ_FILEIRA;
  if (!p.frase[0] || !senseacao_pedir_peca(&p)) return;
  snprintf(respFrase, sizeof respFrase, "%s", p.frase);
  snprintf(respPedido, sizeof respPedido, "%s", p.frase);
  if (!pcPediu()) { senseRespMudar(RESP_PENSANDO); pilRecolher(); }
  pcBaseTem = base;
}
static void pcChegou(void) {
  int era = respEst == RESP_PENSANDO && !pcPens;
  if (era) { pcTemAnt = 0; pcCabSeco = 1; trocaCorpo(); }
  senseRespMudar(RESP_PECA);
  pcPens = 0; pcT = SDL_GetTicks(); pcJa = pcLugar = 0; pcRitmo = 1;
  memset(pcCol, 0, sizeof pcCol);
  pcZona = pcPrimeira();
  pcRol = pcRolV = 0.0f;
  pcDepois[0] = 0; pcDepoisEm = 0;
  respCol = -1;
  if (foco >= 1) foco = pcTemFoco() ? 1 : 0;
}
// O TMDB nao respondeu e outra resposta assumiu: a Dock volta ao cartao de sempre.
static void pcDesistir(void) {
  if (!pcPens) return;
  pcPens = pcTemAnt = 0;
  if (foco == 1) foco = 2;
  respCol = 0;
}

// ---- o texto de cima -------------------------------------------------------------
// Nome digitado em minusculas aparece como nome.
static void pcNome(char *d, size_t n, const char *s) {
  static const char *const FICA[] = { "a", "e", "o", "as", "os", "da", "de", "do", "das", "dos", "em", "of", "the", "and", "y", "la" };
  size_t k = 0;
  int ini = 1;
  while (*s && k + 1 < n) {
    if (ini && *s >= 'a' && *s <= 'z') {
      size_t t = strcspn(s, " "), i, fica = 0;
      for (i = 0; k && i < sizeof FICA / sizeof *FICA; i++) fica |= strlen(FICA[i]) == t && !strncmp(FICA[i], s, t);
      d[k++] = fica ? *s : (char)(*s - 32);
    } else d[k++] = *s;
    ini = *s++ == ' ';
  }
  d[k] = 0;
}
static void pcProcurando(char *h, size_t th, char *p, size_t tp) {
  static const char *const Q[] = { "Procurando", "Procurando a data", "Procurando a data", "Procurando o elenco", "Procurando o elenco",
    "Procurando quem fez", "Procurando filmes", "Montando a fileira", "Comparando os episódios", "Contando os episódios",
    "Procurando a ordem", "Procurando onde assistir", "Procurando a pessoa", "Procurando o título" };
  const char *k = Q[pcPed.quer >= 0 && pcPed.quer <= PQ_TITULO ? pcPed.quer : 0];
  char a[96], b[96];
  if (pcPed.quer == PQ_FILMES && pcPed.midia != PMID_FILME) k = pcPed.midia == PMID_SERIE ? "Procurando séries" : "Procurando títulos";
  if (SDL_GetTicks() - respT > PC_DEMORA_MS) k = "Ainda consultando";
  snprintf(h, th, "%s", i18n(k));
  pcNome(a, sizeof a, pcPed.pessoa[0] ? pcPed.pessoa : pcPed.obra);
  pcNome(b, sizeof b, pcPed.pessoa2);
  if (b[0]) snprintf(p, tp, i18n("%s e %s"), a, b); else snprintf(p, tp, "%s", a);
}
// A fileira que fica logo acima da nova, como a Home a mostra. A Home so conhece a
// chave depois de remontar: ate la o apoio fica vazio, nunca chutado.
static const char *pcFicaDepois(const char *chave) {
  Uint32 ag = SDL_GetTicks();
  int i;
  if (!chave[0]) return "";
  if (pcDepoisEm && ag - pcDepoisEm < 250u) return pcDepois;
  pcDepoisEm = ag ? ag : 1u;
  pcDepois[0] = 0;
  if ((i = homefil_indice(chave)) < 0) return pcDepois;
  while (--i >= 0 && (fil_linha_oculta(i) || !fil_titulo(i) || !fil_titulo(i)[0])) {}
  if (i < 0) snprintf(pcDepois, sizeof pcDepois, "%s", i18n("É a primeira da Home."));
  else snprintf(pcDepois, sizeof pcDepois, i18n("Fica depois de %s."), i18n(fil_titulo(i)));
  return pcDepois;
}
// Cada linha troca sozinha: quando so o apoio muda (o ritmo, o lugar), a de cima nao pisca.
static void pcCabecalho(const char *h, const char *p, float lx, float y0, float w, float a) {
  static char cur[2][320], ant[2][320];
  static Uint32 em[2];
  const char *novo[2] = { h, p };
  Uint32 ag = SDL_GetTicks();
  int red = ajustes_animacoes_reduzidas();
  for (int i = 0; i < 2; i++) {
    float sai, entra, t;
    if (strcmp(cur[i], novo[i])) {
      snprintf(ant[i], sizeof ant[i], "%s", pcCabSeco ? "" : cur[i]);
      snprintf(cur[i], sizeof cur[i], "%s", novo[i]);
      em[i] = ag;
    }
    t = (float)(ag - em[i]);
    if (red) { entra = anim_clamp(t / (float)NV_MOTION_FADE_REDUCED_MS, 0, 1); sai = 1.0f - entra; }
    else { sai = 1.0f - anim_clamp(t / PC_FRASE_SAI, 0, 1); entra = suave((t - PC_FRASE_SAI) / PC_FRASE_ENTRA); }
    if (pilPensa && !aberto) entra = 0.0f;   // encolhendo para a pilula: a frase nova ja e dela
    for (int k = 0; k < 2; k++) {
      const char *s = k ? cur[i] : ant[i];
      float al = a * (k ? entra : sai);
      if (!s[0] || al <= 0.004f) continue;
      if (!i) dkTitulo(28, 600, s, NV_C_GLASS_FG, lx, y0 + 98.0f, w, -0.7f, al);
      else dkTexto(20, 400, s, NV_C_GLASS_FG_88, lx, y0 + 136.0f, w, al);
    }
  }
  pcCabSeco = 0;
}

// ---- partes ----------------------------------------------------------------------
// O lugar da imagem existe em cinza desde o primeiro quadro; a foto que atrasa entra
// por fusao, e o painel nao muda.
static void pcArte(GfxRect r, const char *url, float raio, float larg, const char *semFoto, float a) {
  static struct { unsigned k; Uint32 em; int faltou; } v[64];
  unsigned h = 2166136261u;
  const char *s;
  GLuint tex = url[0] ? tex_obter_larg(url, larg) : 0;
  float k = 1.0f;
  int i;
  for (s = url; *s; s++) h = (h ^ (unsigned char)*s) * 16777619u;
  h ^= (unsigned)larg; i = (int)(h % 64u);
  if (v[i].k != h) { v[i].k = h; v[i].em = 0; v[i].faltou = 0; }
  if (!tex) { v[i].faltou = 1; v[i].em = 0; k = 0.0f; }
  else if (v[i].faltou) {
    if (!v[i].em) v[i].em = SDL_GetTicks();
    k = suave((float)(SDL_GetTicks() - v[i].em) / (ajustes_animacoes_reduzidas() ? (float)NV_MOTION_FADE_REDUCED_MS : 160.0f));
    if (k >= 1.0f) v[i].faltou = 0;
  }
  if (k < 1.0f) {
    gfx_cor(r, dkRaio(r, raio), NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, a * (1.0f - k));
    if (semFoto && !url[0]) {
      float t = fminf(56.0f, r.w * 0.5f);
      dkIcone(semFoto, r.x + (r.w - t) * 0.5f, r.y + (r.h - t) * 0.5f, t, NV_C_GLASS_FG_45, a);
    }
  }
  if (tex && k > 0.0f) gfx_arte_cover(r, tex, tex_aspecto(url), raio, 0, a * k);
}
static void pcAlvo(GfxRect r, int z, int i, int vivo) {
  if (vivo && spPont) ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, senseClipTopo, SP_LISTA_BASE, ponteiroSenseFoco, NULL, 1, z * 32 + i);
}
// 0..1 da entrada de uma parte; reduzido, tudo junto em 120 ms.
static float pcEntra(float t, float em, float dur) {
  if (ajustes_animacoes_reduzidas()) return anim_clamp(t / (float)NV_MOTION_FADE_REDUCED_MS, 0, 1);
  return suave((t - em) / dur);
}
static float pcEntraItem(float t, int i) { return pcEntra(t, PC_PECA_EM + (float)NV_MOTION_STAGGER_MS * (float)(i > 5 ? 5 : i), PC_PECA_MS); }
static float pcSobe(float e) { return ajustes_animacoes_reduzidas() ? 0.0f : (1.0f - e) * (float)NV_MOTION_ENTER_DY; }
static int pcTemPast(const PecaResposta *p, const char *rot) {
  for (int i = 0; i < p->nPast; i++) if (!strcmp(p->past[i].rot, rot)) return 1;
  return 0;
}
static void pcPastilhas(const PecaResposta *p, float lx, float y, float w, float t, int vivo, float a) {
  float x = lx;
  for (int i = 0; i < p->nPast; i++) {
    float f = pcPeso(PZ_PAST, i, vivo), v = focoVisual(f), al = a, tx, tw;
    GfxRect r = { x, y, 0.0f, 48.0f };
    int foto = p->past[i].foto[0] != 0;
    // A pastilha que continua valendo nao pisca: quem chega ja a encontra acesa.
    if (vivo && !(pcTemAnt && pcTemPast(&pcAnt, p->past[i].rot))) al *= pcEntra(t, PC_FRASE_SAI, PC_FRASE_ENTRA);
    if (!vivo && respEst == RESP_PECA && pcTemPast(&respR.peca, p->past[i].rot)) al = 0.0f;
    tx = foto ? 54.0f : 20.0f;
    tw = fminf(dkLargura(20, 600, p->past[i].rot), w * 0.5f);
    r.w = tx + tw + 10.0f + 16.0f + 18.0f;
    if (al > 0.004f) {
      pcAlvo(r, PZ_PAST, i, vivo);
      botaoSup(r, 0.5f, f, al);
      if (foto) pcArte((GfxRect){ r.x + 6.0f, r.y + 6.0f, 36.0f, 36.0f }, p->past[i].foto, 18.0f, 36.0f, NULL, al);
      dkTextoFoco(20, 600, p->past[i].rot, NV_C_GLASS_FG, r.x + tx, r.y, r.h, tw + 1.0f, v, al);
      dkIconeFoco("aj_x", r.x + r.w - 34.0f, r.y + 16.0f, 16.0f, NV_C_GLASS_FG_66, v, al);
    }
    x += r.w + 10.0f;
  }
}
static void pcCartaz(const PecaResposta *p, int i, GfxRect r, float v, int vivo, float a) {
  const PecaItem *e = &p->item[i];
  float d = dkCartazDesce(r.h, v);
  GfxRect g = dkCartazFoco(r, 16.0f, v, a);
  pcAlvo(r, PZ_ITEM, i, vivo);
  pcArte(g, e->img, 16.0f, r.w, e->tipo == PI_PESSOA ? "aj_user-round" : "aj_film", a);
  if (v > 0.001f && !ajustes_foco_branco()) spAroFoco(g, gfx_raio_px(g, 16.0f), 2.0f, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), v * a);
  dkTexto(21, 600, e->rot[0] ? e->rot : e->nome, NV_C_GLASS_FG, r.x + 4.0f, r.y + 342.0f + d, r.w - 8.0f, a);
  dkTexto(19, 500, e->sub, NV_C_GLASS_FG_66, r.x + 4.0f, r.y + 374.0f + d, r.w - 8.0f, a);
}
static void pcGrade(const PecaResposta *p, float lx, float y, float t, int vivo, float rol, float a) {
  int n = pcNItens(p), f = vivo && pcZona == PZ_ITEM ? pcCol[PZ_ITEM] : -1;
  // O que tem o foco sai por ultimo: ele cresce por cima dos vizinhos.
  for (int j = 0; j <= n; j++) {
    int i = j == n ? f : j;
    float x, e;
    if (i < 0 || (j < n && i == f)) continue;
    x = lx + (float)i * PC_GRADE_PASSO - rol;
    if (x > SP_X + SP_W || x + PC_GRADE_W < SP_X) continue;
    e = pcEntraItem(t, i);
    if (e > 0.004f) pcCartaz(p, i, (GfxRect){ x, y + 18.0f + pcSobe(e), PC_GRADE_W, PC_GRADE_H }, focoVisual(pcPeso(PZ_ITEM, i, vivo)), vivo, a * e);
  }
}
// Uma linha: pessoa (rosto), episodio (quadro), titulo (cartaz) ou servico (icone).
static void pcLinha(const PecaItem *e, GfxRect r, float f, float a) {
  float tx = r.x + 88.0f, meio = r.y + r.h * 0.5f, dirW = 0.0f;
  dkBranco(r, 20.0f, 0x0B, a * (1.0f - focoVisual(f)));
  superficieItem(r, 20.0f / r.h, f, a);
  if (e->dir[0]) {
    dirW = dkLargura(20, 500, e->dir) + 24.0f;
    dkTextoEm(20, 500, e->dir, NV_C_GLASS_FG_88, r.x + r.w - dirW, r.y, r.h, 0.0f, a);
  }
  if (e->tipo == PI_PESSOA) pcArte((GfxRect){ r.x + 20.0f, meio - 26.0f, 52.0f, 52.0f }, e->img, 26.0f, 52.0f, "aj_user-round", a);
  else if (e->tipo == PI_EPISODIO) { pcArte((GfxRect){ r.x + 18.0f, meio - 27.0f, 96.0f, 54.0f }, e->img, 8.0f, 96.0f, "aj_tv", a); tx = r.x + 132.0f; }
  else if (e->tipo == PI_SERVICO) { dkIcone(e->t ? "aj_tv-minimal" : "aj_shopping-bag", r.x + 20.0f, meio - 12.0f, 24.0f, NV_C_GLASS_FG_88, a); tx = r.x + 60.0f; }
  else pcArte((GfxRect){ r.x + 12.0f, meio - 40.5f, 57.0f, 81.0f }, e->img, 8.0f, 57.0f, "aj_film", a), tx = r.x + 86.0f;
  if (e->sub[0]) {
    dkTexto(21, 600, e->nome, NV_C_GLASS_FG, tx, meio - 27.0f, r.x + r.w - 20.0f - dirW - tx, a);
    dkTexto(19, 500, e->sub, NV_C_GLASS_FG_66, tx, meio + 3.0f, r.x + r.w - 20.0f - dirW - tx, a);
  } else dkTextoEm(21, 600, e->nome, NV_C_GLASS_FG, tx, r.y, r.h, r.x + r.w - 20.0f - dirW - tx, a);
  dkPapel = 0.0f;
}
static void pcLinhas(const PecaResposta *p, float x, float y, float w, float h, int de, float t, int vivo, float a) {
  for (int i = 0; i < pcNItens(p); i++) {
    float e = pcEntraItem(t, i + de);
    GfxRect r = { x, y + (float)i * (h + PC_VAO) + pcSobe(e), w, h };
    if (e <= 0.004f) continue;
    pcAlvo(r, PZ_ITEM, i, vivo);
    pcLinha(&p->item[i], r, pcPeso(PZ_ITEM, i, vivo), a * e);
  }
}
static int pcSalvoTodos(const PecaResposta *p) {
  int n = p->tipo == PCT_CARTAZES ? p->nItens : 1;
  for (int i = 0; i < n; i++) {
    const PecaItem *e = p->tipo == PCT_CARTAZES ? &p->item[i] : &p->cena;
    char id[32];
    if (e->imdb[0]) snprintf(id, sizeof id, "%s", e->imdb); else snprintf(id, sizeof id, "tmdb:%ld", e->tmdb);
    if (!salvos_tem(id)) return 0;
  }
  return n > 0;
}
static int pcAvisa(const PecaResposta *p) {
  return p->cena.tipo == PI_SERIE ? agenda_lembrete(p->cena.imdb) : agenda_filme_avisado(p->cena.imdb);
}
// O rotulo conta o estado de agora: ligado, salvo, o outro ritmo.
static const char *pcRotulo(const PecaResposta *p, int k, const char **ic) {
  *ic = p->bot[k].icone;
  switch (p->bot[k].acao) {
    case PCA_AVISAR: case PCA_AVISAR_SAIR: if (pcAvisa(p)) { *ic = "aj_bell-ring"; return i18n("Aviso ligado"); } break;
    case PCA_LEMBRAR: if (lembrete_diario_ativo(p->cena.imdb)) { *ic = "aj_bell-ring"; return i18n("Lembrete ligado"); } break;
    case PCA_SALVAR: if (pcSalvoTodos(p)) { *ic = "aj_check"; return i18n(p->tipo == PCT_CARTAZES ? "Salvos" : "Salvo"); } break;
    case PCA_RITMO: if (p == &respR.peca && pcRitmo > 1) return i18n("Um por dia"); break;
    default: break;
  }
  return p->bot[k].rot;
}
static void pcBotoes(const PecaResposta *p, float x, float y, float w, float t, int vivo, float a) {
  static const char *const LUG[3] = { "Para cima", "Para baixo", "Pronto" }, *const LUGI[3] = { "aj_arrow-up", "aj_arrow-down", "aj_check" };
  const char *rot[3], *ic[3];
  int n = pcNBot(p), k, mini, pont = spPont;
  float soma = -10.0f, e = pcEntra(t, PC_BOTAO_EM, PC_PECA_MS);
  if (!n || e <= 0.004f) return;
  for (k = 0; k < n; k++) {
    if (vivo && pcLugar) { rot[k] = i18n(LUG[k]); ic[k] = LUGI[k]; }
    else rot[k] = pcRotulo(p, k, &ic[k]);
    soma += 86.0f + dkLargura(22, 600, rot[k]);
  }
  // Numa lingua comprida os ultimos viram icone e dizem o nome no foco.
  for (mini = n; soma > w && mini > 1; ) { mini--; soma -= 30.0f + dkLargura(22, 600, rot[mini]); }
  if (!vivo) spPont = 0;
  acoesFaixa((GfxRect){ x, y, w, 56.0f }, rot, ic, n, mini, 0, vivo && foco == 1 && respCol >= 0, respCol, 2, a * e);
  spPont = pont;
}
static void pcCena(const PecaResposta *p, GfxRect c, float a) {
  const float pos[4] = { 0.0f, 0.38f, 0.68f, 1.0f };
  const unsigned cor[4] = { NV_C_HOME21_C_060A131F, NV_C_HOME21_C_060A1359, NV_C_HOME21_C_070B16C9, NV_C_HOME21_C_05080FF5 };
  float x = c.x + 28.0f, w = c.w - 56.0f;
  const char *url = p->cena.fundo[0] ? p->cena.fundo : p->cena.img;
  pcArte(c, url, 24.0f, c.w, p->cena.tipo == PI_PESSOA ? "aj_user-round" : "aj_film", a);
  dkDegrade(c, 24.0f, 0, 4, pos, cor, a);
  if (p->grande[0]) {
    float lw = dkTitulo(104, 700, p->grande, NV_C_GLASS_FG, x, c.y + 182.0f, 0.0f, -4.0f, a);
    dkTexto(26, 600, p->unidade, NV_C_GLASS_FG, x + lw + 10.0f, c.y + 254.0f, w - lw - 10.0f, a);
  } else dkTitulo(44, 600, p->fileira[0] ? p->fileira : p->cena.nome, NV_C_GLASS_FG, x, c.y + 242.0f, w, -1.0f, a);
  dkTexto(20, 500, p->dado, NV_C_GLASS_FG_88, x, c.y + 304.0f, w, a);
}
static void pcTemporadas(const PecaResposta *p, float lx, float y, float w, float a) {
  float x = lx, livre = w - PC_VAO * (float)(p->nTemp - 1), fimRot = 0.0f;
  int i, soma = 0;
  for (i = 0; i < p->nTemp; i++) soma += p->temp[i].n;
  for (i = 0; i < p->nTemp && soma; i++) {
    float tw = livre * (float)p->temp[i].n / (float)soma, v = (float)p->temp[i].vistos / (float)p->temp[i].n;
    char t[12], n[40];
    dkBranco((GfxRect){ x, y, tw, 12.0f }, 6.0f, 0x24, a);
    if (v > 0.0f) dkFundo((GfxRect){ x, y, fmaxf(tw * v, fminf(12.0f, tw)), 12.0f }, 6.0f, NV_C_GLASS_FG, a);
    snprintf(t, sizeof t, i18n("T%d"), p->temp[i].t);
    snprintf(n, sizeof n, i18n("%d de %d"), p->temp[i].vistos, p->temp[i].n);
    // Temporada estreita: o rotulo so entra se nao encostar no de antes.
    if (x >= fimRot) {
      float lt = dkTexto(20, 600, t, NV_C_GLASS_FG, x, y + 28.0f, 0.0f, a), ln = dkLargura(19, 500, n);
      fimRot = x + lt + 12.0f;
      if (ln <= tw + PC_VAO - 6.0f || i == p->nTemp - 1) { dkTexto(19, 500, n, NV_C_GLASS_FG_66, x, y + 60.0f, 0.0f, a); fimRot = x + fmaxf(lt, ln) + 12.0f; }
    }
    x += tw + PC_VAO;
  }
}
static void pcPrevia(const PecaResposta *p, GfxRect c, float t, float a) {
  GfxRecorteAnt q;
  float e = pcEntraItem(t, 0);
  c.y += pcSobe(e);
  dkBranco(c, 24.0f, 0x0B, a * e);
  dkTexto(29, 600, p->fileira, NV_C_GLASS_FG, c.x + 24.0f, c.y + 24.0f, c.w - 48.0f, a * e);
  q = gfx_recorte_dentro(c.x, c.y, c.w, c.h);
  for (int i = 0; i < p->nItens; i++) {
    float x = c.x + 24.0f + (float)i * 152.0f, k = pcEntraItem(t, i);
    if (x > c.x + c.w) break;
    if (k > 0.004f) pcArte((GfxRect){ x, c.y + 74.0f, 138.0f, 207.0f }, p->item[i].img, 12.0f, 138.0f, "aj_film", a * k);
  }
  gfx_recorte_voltar(q);
}
static void pcDesenhar(const PecaResposta *p, float lx, float y0, float w, float t, int vivo, float rol, float a) {
  PcGeo g = pcMedir(p);
  float e = pcEntraItem(t, 0), y = y0 + g.peca;
  pcPastilhas(p, lx, y0 + g.past, w, t, vivo, a);
  switch (p->tipo) {
    case PCT_CENA:
      if (e > 0.004f) pcCena(p, (GfxRect){ lx, y + pcSobe(e), w, 436.0f }, a * e);
      pcLinhas(p, lx, y0 + g.item, w, PC_LINHA_H, 1, t, vivo, a);
      break;
    case PCT_CARTAZES: case PCT_PESSOAS: pcGrade(p, lx, y, t, vivo, rol, a); break;
    case PCT_PESSOA_TITULOS:
      if (e > 0.004f) pcArte((GfxRect){ lx, y + pcSobe(e), 224.0f, 328.0f }, p->cena.img, 20.0f, 224.0f, "aj_user-round", a * e);
      pcLinhas(p, lx + 244.0f, y, w - 244.0f, 104.0f, 1, t, vivo, a);
      break;
    case PCT_FILEIRA: pcPrevia(p, (GfxRect){ lx, y, w, 312.0f }, t, a); break;
    case PCT_TEMPORADAS:
      if (e > 0.004f) pcTemporadas(p, lx, y + 14.0f + pcSobe(e), w, a * e);
      pcLinhas(p, lx, y0 + g.item, w, PC_LINHA_H, 1, t, vivo, a);
      break;
    default: pcLinhas(p, lx, y0 + g.item, w, PC_LINHA_H, 0, t, vivo, a); break;
  }
  pcBotoes(p, lx + (p->tipo == PCT_CENA ? 28.0f : 0.0f), y0 + g.bot, w - (p->tipo == PCT_CENA ? 56.0f : 0.0f), t, vivo, a);
}
static void desenhaSensePeca(float dx, float a) {
  float lx = SP_X + dx + 32.0f, w = SP_W - 64.0f, y0 = SP_Y - scrollY, t = (float)(SDL_GetTicks() - pcT), fim;
  char h[200], p[320];
  int pens = respEst == RESP_PENSANDO;
  const PecaResposta *r = &respR.peca;
  gfx_recorte(SP_X + dx, senseClipTopo, SP_W, SP_LISTA_BASE - senseClipTopo);
  if (pens) pcProcurando(h, sizeof h, p, sizeof p);
  else {
    snprintf(h, sizeof h, "%s", r->linha);
    snprintf(p, sizeof p, "%s", r->tipo == PCT_FILEIRA && r->chave[0] && !r->apoio[0] ? pcFicaDepois(r->chave) : r->apoio);
  }
  pcCabecalho(h, p, lx, y0, w, a);
  senseLinhaCampo((GfxRect){ lx, y0 + SENSE_CAMPO_Y, w, 64.0f }, a);
  // Outra pergunta: a peca de antes espera apagada no mesmo lugar e some por baixo da nova.
  if (pcTemAnt) {
    float k = pens ? 1.0f - 0.65f * suave((float)(SDL_GetTicks() - respT) / 160.0f) : 0.35f * (1.0f - anim_clamp(t / 160.0f, 0, 1));
    if (!pens && t > (float)PC_CHEGA_MS) pcTemAnt = 0;
    if (k > 0.004f) pcDesenhar(&pcAnt, lx, y0, w, 9999.0f, 0, pcAntRol, a * k);
  }
  if (!pens) pcDesenhar(r, lx, y0, w, t, 1, pcRol, a);
  fim = pens ? (pcTemAnt ? pcMedir(&pcAnt).fim : SENSE_CAMPO_Y + 64.0f) : pcMedir(r).fim;
  senseFim = SP_Y + fim + 12.0f;
  gfx_sem_recorte();
}

// ---- tecla, ponteiro e passo -----------------------------------------------------
static int pcTecla(SDL_Keycode k) {
  int d = k == SDLK_RIGHT || k == SDLK_DOWN ? 1 : -1, n = pcConta(pcZona), c = pcCol[pcZona];
  int lados = k == SDLK_LEFT || k == SDLK_RIGHT, deita = pcZona != PZ_ITEM || pcHoriz(&respR.peca), v;
  if (respEst != RESP_PECA) { if (lados) abaPelaBorda(d); return lados || k == SDLK_DOWN; }   // esperando: so Cima (o campo) e Voltar
  pcJa = 1;
  if (lados && !deita) { abaPelaBorda(d); return 1; }   // lista em pe: os lados passam de aba
  if (lados || !deita) {
    if (c + d >= 0 && c + d < n) { pcCol[pcZona] = c + d; pcMarcaBotao(); return 1; }
    if (lados) { abaPelaBorda(d); return 1; }
  }
  if ((v = pcVizinha(d)) >= 0) {
    // Numa lista em pe entra-se pela ponta de onde se veio.
    if (v == PZ_ITEM && !pcHoriz(&respR.peca)) pcCol[v] = d > 0 ? 0 : pcConta(v) - 1;
    pcZona = v; pcMarcaBotao();
    return 1;
  }
  if (d > 0) { focoPonta(1); return 1; }
  return 0;   // acima da primeira: o campo
}
static void pcPonteiro(int linha, int col) {
  int z = linha == 2 ? PZ_BOT : col / 32, i = linha == 2 ? col : col % 32;
  if (respEst != RESP_PECA || z < 0 || z >= PZ_N || i >= pcConta(z)) return;
  foco = 1; pcJa = 1; pcZona = z; pcCol[z] = i;
  pcMarcaBotao();
}
static void pcPasso(float dt) {
  float alvo = 0.0f;
  if (respEst != RESP_PECA) return;
  if (pcConta(pcZona) <= pcCol[pcZona]) { pcCol[pcZona] = 0; if (!pcConta(pcZona)) pcZona = pcPrimeira(); }
  pcMarcaBotao();
  if (!pcHoriz(&respR.peca)) { pcRol = pcRolV = 0.0f; return; }
  // Rola o minimo: a coluna do foco inteira, e o resto fica onde estava.
  alvo = pcRol;
  { static float destino;
    float c = (float)pcCol[PZ_ITEM] * PC_GRADE_PASSO, jan = SP_W - 64.0f;
    if (pcRol == 0.0f && pcRolV == 0.0f && !pcCol[PZ_ITEM]) destino = 0.0f;
    if (c < destino) destino = c;
    if (c + PC_GRADE_W > destino + jan) destino = c + PC_GRADE_W - jan;
    alvo = destino; }
  pcRol = anim_mola2_reduzida(&pcRolV, pcRol, alvo, dt, NV_MOLA2_SCROLL, ajustes_animacoes_reduzidas());
}

// ---- acoes -----------------------------------------------------------------------
int spainel_pediu_peca(PecaItem *item, const PecaResposta **r) {
  int v = pcAcaoPedida;
  pcAcaoPedida = PCA_NADA;
  if (v && item) *item = pcItemPedido;
  if (v && r) *r = &respR.peca;
  return v;
}
static void pcParaApp(int acao, const PecaItem *e, int fecha) {
  pcAcaoPedida = acao;
  pcItemPedido = *e;
  if (fecha) aberto = 0;
}
static void pcAvisar(int semData) {
  const PecaResposta *p = &respR.peca;
  const PecaItem *c = &p->cena;
  if (!c->imdb[0]) { focoPontaX(1); return; }
  if (c->tipo != PI_SERIE) { (void)agenda_filme_alternar(c->imdb, c->nome, c->img); return; }
  agenda_registrar(c->imdb, c->nome, c->img, p->status, p->proxT, p->proxE, "", p->dataProx, p->dataUlt);
  if (semData) (void)agenda_avisar_quando_sair(c->imdb); else (void)agenda_alternar_lembrete(c->imdb);
}
static void pcMover(int dir) {
  char antes[200];
  const char *chave = respR.peca.chave;
  // Uma fileira escondida no caminho nao conta como um passo: anda ate a Home mudar.
  pcDepoisEm = 0;
  snprintf(antes, sizeof antes, "%s", pcFicaDepois(chave));
  for (int k = 0; k < 64; k++) {
    if (!homefil_mover(chave, dir)) { focoPontaX(dir); break; }
    pcDepoisEm = 0;
    if (strcmp(antes, pcFicaDepois(chave))) break;
  }
}
static void pcOkBotao(int k) {
  PecaResposta *p = &respR.peca;
  PecaPedido q;
  char f[SENSE_FRASE_MAX];
  if (pcLugar) {
    if (k < 2) pcMover(k ? 1 : -1);
    else { pcLugar = 0; pcCol[PZ_BOT] = 1; pcMarcaBotao(); }
    return;
  }
  if (k < 0 || k >= p->nBot) return;
  switch (p->bot[k].acao) {
    case PCA_AVISAR: pcAvisar(0); return;
    case PCA_AVISAR_SAIR: pcAvisar(1); return;
    case PCA_RITMO:
      pcRitmo = pcRitmo > 1 ? 1 : 2;
      sensepeca_ritmo(p, pcRitmo, agenda_hoje());
      return;
    case PCA_LEMBRAR: (void)lembrete_diario_alternar(p->cena.imdb, p->cena.nome, (p->faltam + pcRitmo - 1) / pcRitmo, time(NULL)); return;
    case PCA_PARECIDAS:
      snprintf(f, sizeof f, i18n("Parecidas com %s"), p->cena.nome);
      senseRespPedir(f, f);
      return;
    case PCA_ORDEM:
      q = p->pedido;
      q.ordem = q.ordem == PORD_NOTA ? PORD_RECENTE : PORD_NOTA;
      pcPedir(&q);
      return;
    case PCA_FILEIRA:
      q = p->pedido;
      if (q.quer != PQ_FILEIRA) {
        char a[96];
        q.quer = PQ_FILEIRA; q.fraco = 0;
        pcNome(a, sizeof a, q.pessoa);
        snprintf(q.frase, sizeof q.frase, i18n("Fileira com %s"), a);
      }
      pcPedir(&q);
      return;
    case PCA_DESFAZER:
      if (senseacao_desfazer()) { (void)senseacao_overlay_estado(&respR); pcDepois[0] = 0; pcCol[PZ_BOT] = 0; pcMarcaBotao(); }
      return;
    case PCA_LUGAR: pcLugar = 1; pcCol[PZ_BOT] = 0; pcMarcaBotao(); return;
    case PCA_RENOMEAR:
      tecladoPara = TK_FILEIRA;
      teclado_abrir_com("Nome da fileira", "Como ela aparece na Home.", 48,
                        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 -'", p->fileira);
      teclado_aceitar_utf8(1);
      return;
    case PCA_ELENCO:   // o resto do elenco mora na mesma grade
      pcZona = PZ_ITEM; pcCol[PZ_ITEM] = pcNItens(p) > 3 ? 3 : 0; pcMarcaBotao();
      return;
    case PCA_DENOVO: q = p->pedido; pcPedir(&q); return;
    case PCA_SALVAR: pcParaApp(PCA_SALVAR, &p->cena, 0); return;
    case PCA_NADA: return;
    default: pcParaApp(p->bot[k].acao, &p->cena, 1); return;
  }
}
static void pcRenomear(const char *nome) {
  PecaResposta *p = &respR.peca;
  if (respEst != RESP_PECA || p->tipo != PCT_FILEIRA || !nome || !nome[0]) return;
  if (farol_fileira_usuario_renomear(p->chave, nome)) snprintf(p->fileira, sizeof p->fileira, "%s", nome);
}
static void pcOkItem(const PecaItem *e) {
  const PecaResposta *p = &respR.peca;
  PecaPedido q;
  if (e->tipo == PI_PESSOA) {
    if (p->tipo == PCT_LINHAS) q = p->pedido;   // "Qual Chris?": o mesmo pedido, agora com a pessoa certa
    else {
      memset(&q, 0, sizeof q);
      q.quer = PQ_FILMES;
      snprintf(q.frase, sizeof q.frase, i18n("Títulos com %s"), e->nome);
    }
    q.pessoaId = e->tmdb; q.fraco = 0;
    snprintf(q.pessoa, sizeof q.pessoa, "%s", e->nome);
    pcBase = *p; pcBaseCol = pcCol[PZ_ITEM]; pcBaseTem = 1;
    pcPedir(&q);
    return;
  }
  pcParaApp(e->tipo == PI_EPISODIO ? (p->tipo == PCT_TEMPORADAS ? PCA_TOCAR : PCA_EPISODIOS) : PCA_PAGINA, e, 1);
}
static void pcOk(void) {
  const PecaResposta *p = &respR.peca;
  int c = pcCol[pcZona];
  if (respEst != RESP_PECA || c >= pcConta(pcZona)) return;
  pcJa = 1;
  if (pcZona == PZ_BOT) { pcOkBotao(c); return; }
  if (pcZona == PZ_ITEM) { pcOkItem(&p->item[c]); return; }
  if (!p->past[c].sem[0]) { senseRespLimpar(0); foco = 0; return; }   // sem ela nao sobra pedido
  { char f[SENSE_FRASE_MAX];
    snprintf(f, sizeof f, "%s", p->past[c].sem);
    if (f[0] >= 'a' && f[0] <= 'z') f[0] = (char)(f[0] - 32);
    senseRespPedir(f, f); }
}
// Voltar desfaz uma camada: primeiro o "Mudar lugar", depois a resposta.
static int pcVoltar(void) {
  int pens = respEst == RESP_PENSANDO && pcBaseTem;   // a pessoa tocada ainda carregava
  if (respEst != RESP_PECA && !pens) return 0;
  if (pens || !pcLugar) {   // veio de tocar numa pessoa: volta a resposta onde ela estava, com o foco nela
    int c = pcBaseCol;
    if (!pcBaseTem || !senseacao_repor_peca(&pcBase)) return 0;
    snprintf(respFrase, sizeof respFrase, "%s", pcBase.pedido.frase);
    snprintf(respPedido, sizeof respPedido, "%s", respFrase);
    if (pcPediu()) { pcZona = PZ_ITEM; pcCol[PZ_ITEM] = c; pcJa = 1; }
    return 1;
  }
  pcLugar = 0; pcCol[PZ_BOT] = 1; pcMarcaBotao();
  return 1;
}
